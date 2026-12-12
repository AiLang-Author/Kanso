/*
 * Copyright 2001-2005, Haiku.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Pahtz <pahtz@yahoo.com.au>
 *		Axel Dörfler, axeld@pinc-software.de
 */

/** Class for low-overhead port-based messaging */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <new>

#include <errno.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "port/Port.h"

#include <Gradient.h>
#include <GradientLinear.h>
#include <GradientRadial.h>
#include <GradientRadialFocus.h>
#include <GradientDiamond.h>
#include <GradientConic.h>
#include <Region.h>
#include <Shape.h>
#include <ShapePrivate.h>

#include <ServerProtocol.h>
#include <LinkSender.h>

#include "link_message.h"

#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
#endif
#ifndef MFD_ALLOW_SEALING
#define MFD_ALLOW_SEALING 0x0002U
#endif
#ifndef F_ADD_SEALS
#define F_ADD_SEALS 1033
#endif
#ifndef F_SEAL_SHRINK
#define F_SEAL_SHRINK 0x0002
#endif
#ifndef F_SEAL_GROW
#define F_SEAL_GROW 0x0004
#endif
#ifndef F_SEAL_WRITE
#define F_SEAL_WRITE 0x0008
#endif

//#define DEBUG_BPORTLINK
#ifdef DEBUG_BPORTLINK
#	include <stdio.h>
#	define STRACE(x) printf x
#else
#	define STRACE(x) ;
#endif

//#define TRACE_SERVER_LINK_GRADIENTS
#ifdef TRACE_SERVER_LINK_GRADIENTS
#	include <OS.h>
#	define GTRACE(x) debug_printf x
#else
#	define GTRACE(x) ;
#endif

static const size_t kMaxStringSize = 4096;
static const size_t kWatermark = kInitialBufferSize - 24;
	// if a message is started after this mark, the buffer is flushed automatically


static status_t
MakeSealedMemfd(const void* data, size_t size, int* out)
{
	int fd = static_cast<int>(::syscall(SYS_memfd_create, "LinkSenderArea",
		MFD_CLOEXEC | MFD_ALLOW_SEALING));
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (::ftruncate(fd, static_cast<off_t>(size)) != 0) {
		status_t status = B_FROM_POSIX_ERROR(errno);
		::close(fd);
		return status;
	}
	const uint8* bytes = static_cast<const uint8*>(data);
	size_t wrote = 0;
	while (wrote < size) {
		ssize_t n = ::pwrite(fd, bytes + wrote, size - wrote,
			static_cast<off_t>(wrote));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			status_t status = B_FROM_POSIX_ERROR(errno);
			::close(fd);
			return status;
		}
		if (n == 0) {
			::close(fd);
			return B_ERROR;
		}
		wrote += static_cast<size_t>(n);
	}
	if (::fcntl(fd, F_ADD_SEALS,
			F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_WRITE) != 0) {
		status_t status = B_FROM_POSIX_ERROR(errno);
		::close(fd);
		return status;
	}
	*out = fd;
	return B_OK;
}


namespace BPrivate {

LinkSender::LinkSender(port_id port)
	:
	fPort(port),
	fTargetTeam(-1),
	fBuffer(NULL),
	fBufferSize(0),

	fCurrentEnd(0),
	fCurrentStart(0),
	fCurrentStatus(B_OK),
	fFdCount(0),
	fFdMark(0)
{
	for (size_t i = 0; i < kMaxQueuedFds; i++)
		fFds[i] = -1;
}


LinkSender::~LinkSender()
{
	for (size_t i = 0; i < fFdCount; i++) {
		if (fFds[i] >= 0)
			::close(fFds[i]);
	}
	free(fBuffer);
}


void
LinkSender::SetPort(port_id port)
{
	fPort = port;
}


status_t
LinkSender::StartMessage(int32 code, size_t minSize)
{
	// end previous message
	if (EndMessage() < B_OK)
		CancelMessage();

	if (minSize > kMaxBufferSize - sizeof(message_header)) {
		// The payload travels as a sealed memfd and occupies no buffer bytes.
		minSize = 0;
	}

	fFdMark = fFdCount;

	minSize += sizeof(message_header);

	// Eventually flush buffer to make space for the new message.
	// Note, we do not take the actual buffer size into account to not
	// delay the time between buffer flushes too much.
	if (fBufferSize > 0 && (minSize > SpaceLeft() || fCurrentStart >= kWatermark)) {
		status_t status = Flush();
		if (status < B_OK)
			return status;
	}

	if (minSize > fBufferSize) {
		if (AdjustBuffer(minSize) != B_OK)
			return fCurrentStatus = B_NO_MEMORY;
	}

	message_header *header = (message_header *)(fBuffer + fCurrentStart);
	header->size = 0;
		// will be set later
	header->code = code;
	header->flags = 0;

	STRACE(("info: LinkSender buffered header %ld (%lx) [%lu %lu %lu].\n",
		code, code, header->size, header->code, header->flags));

	fCurrentEnd += sizeof(message_header);
	return B_OK;
}


status_t
LinkSender::EndMessage(bool needsReply)
{
	if (fCurrentEnd == fCurrentStart || fCurrentStatus < B_OK)
		return fCurrentStatus;

	// record the size of the message
	message_header *header = (message_header *)(fBuffer + fCurrentStart);
	header->size = CurrentMessageSize();
	if (needsReply)
		header->flags |= needsReply;

	STRACE(("info: LinkSender EndMessage() of size %ld.\n", header->size));

	// bump to start of next message
	fCurrentStart = fCurrentEnd;
	return B_OK;
}


void
LinkSender::CancelMessage()
{
	fCurrentEnd = fCurrentStart;
	fCurrentStatus = B_OK;
	while (fFdCount > fFdMark) {
		fFdCount--;
		if (fFds[fFdCount] >= 0)
			::close(fFds[fFdCount]);
		fFds[fFdCount] = -1;
	}
}


status_t
LinkSender::Attach(const void *passedData, size_t passedSize)
{
	size_t size = passedSize;
	const void* data = passedData;

	if (fCurrentStatus < B_OK)
		return fCurrentStatus;

	if (size == 0)
		return fCurrentStatus = B_BAD_VALUE;

	if (fCurrentEnd == fCurrentStart)
		return B_NO_INIT;	// need to call StartMessage() first

	if (size >= kMaxBufferSize) {
		// Zero buffer bytes. The receiver takes the next fd and does not
		// advance its read position, so both sides stay aligned.
		int fd = -1;
		status_t status = MakeSealedMemfd(passedData, passedSize, &fd);
		if (status != B_OK)
			return fCurrentStatus = status;
		return QueueFd(fd);
	}

	if (SpaceLeft() < size) {
		// we have to make space for the data

		status_t status = FlushCompleted(size + CurrentMessageSize());
		if (status < B_OK)
			return fCurrentStatus = status;
	}

	memcpy(fBuffer + fCurrentEnd, data, size);
	fCurrentEnd += size;

	return B_OK;
}


status_t
LinkSender::AttachFile(int fd)
{
	if (fCurrentStatus < B_OK)
		return fCurrentStatus;
	if (fCurrentEnd == fCurrentStart)
		return B_NO_INIT;
	if (fd < 0)
		return fCurrentStatus = B_BAD_VALUE;

	int duped = ::fcntl(fd, F_DUPFD_CLOEXEC, 0);
	if (duped < 0)
		return fCurrentStatus = B_FROM_POSIX_ERROR(errno);
	return QueueFd(duped);
}


status_t
LinkSender::QueueFd(int fd)
{
	if (fd < 0)
		return fCurrentStatus = B_BAD_VALUE;
	if (fFdCount >= kMaxQueuedFds) {
		::close(fd);
		return fCurrentStatus = B_BAD_VALUE;
	}
	fFds[fFdCount++] = fd;
	return B_OK;
}


void
LinkSender::CloseQueuedFds()
{
	for (size_t i = 0; i < fFdCount; i++) {
		if (fFds[i] >= 0)
			::close(fFds[i]);
		fFds[i] = -1;
	}
	fFdCount = 0;
	fFdMark = 0;
}


status_t
LinkSender::AttachString(const char *string, ssize_t length)
{
	if (string == NULL)
		string = "";

	size_t maxLength = strlen(string);
	if (length < 0) {
		// Negative means the whole string. The link refuses one past 4 KB.
		if (maxLength > kMaxStringSize)
			length = 0;
		else
			length = (ssize_t)maxLength;
	} else if ((size_t)length > maxLength)
		length = (ssize_t)maxLength;

	status_t status = Attach<int32>((int32)length);
	if (status < B_OK)
		return status;

	if (length > 0) {
		status = Attach(string, length);
		if (status < B_OK)
			fCurrentEnd -= sizeof(int32);	// rewind the transaction
	}

	return status;
}


status_t
LinkSender::AttachRegion(const BRegion& region)
{
	Attach(&region.fCount, sizeof(int32));
	if (region.fCount > 0) {
		Attach(&region.fBounds, sizeof(clipping_rect));
		return Attach(region.fData,
			region.fCount * sizeof(clipping_rect));
	}

	return Attach(&region.fBounds, sizeof(clipping_rect));
}


status_t
LinkSender::AttachShape(BShape& shape)
{
	int32 opCount, ptCount;
	uint32* opList;
	BPoint* ptList;

	BShape::Private(shape).GetData(&opCount, &ptCount, &opList, &ptList);

	Attach(&opCount, sizeof(int32));
	Attach(&ptCount, sizeof(int32));
	if (opCount > 0)
		Attach(opList, opCount * sizeof(uint32));
	if (ptCount > 0)
		Attach(ptList, ptCount * sizeof(BPoint));
	return B_OK;
}


status_t
LinkSender::AttachGradient(const BGradient& gradient)
{
	GTRACE(("ServerLink::AttachGradient\n"));
	BGradient::Type gradientType = gradient.GetType();
	int32 stopCount = gradient.CountColorStops();
	GTRACE(("ServerLink::AttachGradient> color stop count == %d\n",
		(int)stopCount));
	Attach(&gradientType, sizeof(BGradient::Type));
	Attach(&stopCount, sizeof(int32));
	if (stopCount > 0) {
		for (int i = 0; i < stopCount; i++) {
			Attach(gradient.ColorStopAtFast(i),
				sizeof(BGradient::ColorStop));
		}
	}

	switch (gradientType) {
		case BGradient::TYPE_LINEAR:
		{
			GTRACE(("ServerLink::AttachGradient> type == TYPE_LINEAR\n"));
			const BGradientLinear* linear = (BGradientLinear*)&gradient;
			Attach(linear->Start());
			Attach(linear->End());
			break;
		}
		case BGradient::TYPE_RADIAL:
		{
			GTRACE(("ServerLink::AttachGradient> type == TYPE_RADIAL\n"));
			const BGradientRadial* radial = (BGradientRadial*)&gradient;
			BPoint center = radial->Center();
			float radius = radial->Radius();
			Attach(&center, sizeof(BPoint));
			Attach(&radius, sizeof(float));
			break;
		}
		case BGradient::TYPE_RADIAL_FOCUS:
		{
			GTRACE(("ServerLink::AttachGradient> type == TYPE_RADIAL_FOCUS\n"));
			const BGradientRadialFocus* radialFocus
				= (BGradientRadialFocus*)&gradient;
			BPoint center = radialFocus->Center();
			BPoint focal = radialFocus->Focal();
			float radius = radialFocus->Radius();
			Attach(&center, sizeof(BPoint));
			Attach(&focal, sizeof(BPoint));
			Attach(&radius, sizeof(float));
			break;
		}
		case BGradient::TYPE_DIAMOND:
		{
			GTRACE(("ServerLink::AttachGradient> type == TYPE_DIAMOND\n"));
			const BGradientDiamond* diamond = (BGradientDiamond*)&gradient;
			BPoint center = diamond->Center();
			Attach(&center, sizeof(BPoint));
			break;
		}
		case BGradient::TYPE_CONIC:
		{
			GTRACE(("ServerLink::AttachGradient> type == TYPE_CONIC\n"));
			const BGradientConic* conic = (BGradientConic*)&gradient;
			BPoint center = conic->Center();
			float angle = conic->Angle();
			Attach(&center, sizeof(BPoint));
			Attach(&angle, sizeof(float));
			break;
		}
		case BGradient::TYPE_NONE:
		{
			GTRACE(("ServerLink::AttachGradient> type == TYPE_NONE\n"));
			break;
		}
	}
	return B_OK;
}


status_t
LinkSender::AdjustBuffer(size_t newSize, char **_oldBuffer)
{
	// make sure the new size is within bounds
	if (newSize <= kInitialBufferSize)
		newSize = kInitialBufferSize;
	else if (newSize > kMaxBufferSize)
		return B_BUFFER_OVERFLOW;
	else if (newSize > kInitialBufferSize)
		newSize = (newSize + B_PAGE_SIZE - 1) & ~(B_PAGE_SIZE - 1);

	if (newSize == fBufferSize) {
		// keep existing buffer
		if (_oldBuffer)
			*_oldBuffer = fBuffer;
		return B_OK;
	}

	// create new larger buffer
	char *buffer = (char *)malloc(newSize);
	if (buffer == NULL)
		return B_NO_MEMORY;

	if (_oldBuffer)
		*_oldBuffer = fBuffer;
	else
		free(fBuffer);

	fBuffer = buffer;
	fBufferSize = newSize;
	return B_OK;
}


status_t
LinkSender::FlushCompleted(size_t newBufferSize)
{
	// we need to hide the incomplete message so that it's not flushed
	int32 end = fCurrentEnd;
	int32 start = fCurrentStart;
	fCurrentEnd = fCurrentStart;

	// Fds queued for the incomplete message stay here. Flush sends only the
	// completed messages' fds.
	size_t pending = fFdCount;
	size_t mark = fFdMark;
	fFdCount = mark;

	status_t status = Flush();
	if (status < B_OK) {
		fCurrentEnd = end;
		fFdCount = pending;
		return status;
	}

	size_t keep = pending - mark;
	for (size_t i = 0; i < keep; i++)
		fFds[i] = fFds[mark + i];
	for (size_t i = keep; i < kMaxQueuedFds; i++)
		fFds[i] = -1;
	fFdCount = keep;
	fFdMark = 0;

	char *oldBuffer = NULL;
	status = AdjustBuffer(newBufferSize, &oldBuffer);
	if (status != B_OK)
		return status;

	// move the incomplete message to the start of the buffer
	fCurrentEnd = end - start;
	if (oldBuffer != fBuffer) {
		memcpy(fBuffer, oldBuffer + start, fCurrentEnd);
		free(oldBuffer);
	} else
		memmove(fBuffer, fBuffer + start, fCurrentEnd);

	return B_OK;
}


status_t
LinkSender::Flush(bigtime_t timeout, bool needsReply)
{
	if (fCurrentStatus < B_OK)
		return fCurrentStatus;

	EndMessage(needsReply);
	if (fCurrentStart == 0)
		return B_OK;

	STRACE(("info: LinkSender Flush() waiting to send messages of %ld bytes on port %ld.\n",
		fCurrentEnd, fPort));

	uint32 flags = 0;
	bigtime_t wait = 0;
	if (timeout != B_INFINITE_TIMEOUT) {
		flags = B_RELATIVE_TIMEOUT;
		wait = timeout;
	}

	const void* data = fCurrentEnd > 0 ? fBuffer : NULL;
	status_t err;
	do {
		err = kanso::ipc::SendToPort(fTargetTeam, fPort, kLinkCode, data,
			fCurrentEnd, flags, wait, fFdCount > 0 ? fFds : NULL, fFdCount);
	} while (err == B_INTERRUPTED);

	if (err < B_OK) {
		STRACE(("error info: LinkSender Flush() failed for %ld bytes (%s) on port %ld.\n",
			fCurrentEnd, strerror(err), fPort));
		return err;
	}

	STRACE(("info: LinkSender Flush() messages total of %ld bytes on port %ld.\n",
		fCurrentEnd, fPort));

	CloseQueuedFds();
	fCurrentEnd = 0;
	fCurrentStart = 0;

	return B_OK;
}

}	// namespace BPrivate
