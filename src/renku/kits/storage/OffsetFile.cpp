//----------------------------------------------------------------------
//  This software is part of the Haiku distribution and is covered
//  by the MIT License.
//---------------------------------------------------------------------
/*!
	\file OffsetFile.cpp
	OffsetFile implementation.
*/

#include <stdio.h>

#include "OffsetFile.h"

namespace BPrivate {
namespace Storage {

// constructor
OffsetFile::OffsetFile()
	: fFile(NULL),
	  fOffset(0),
	  fSize(-1),
	  fCurrentPosition(0)
{
}

// constructor
OffsetFile::OffsetFile(BFile *file, off_t offset, off_t size)
	: fFile(NULL),
	  fOffset(0),
	  fSize(-1),
	  fCurrentPosition(0)
{
	SetTo(file, offset, size);
}

// destructor
OffsetFile::~OffsetFile()
{
}

// SetTo
status_t
OffsetFile::SetTo(BFile *file, off_t offset, off_t size)
{
	Unset();
	if (size < -1)
		return B_BAD_VALUE;
	fFile = file;
	fOffset = offset;
	fSize = size;
	return fFile->InitCheck();
}

// Unset
void
OffsetFile::Unset()
{
	fFile = NULL;
	fOffset = 0;
	fSize = -1;
	fCurrentPosition = 0;
}

// InitCheck
status_t
OffsetFile::InitCheck() const
{
	return (fFile ? fFile->InitCheck() : B_NO_INIT);
}

// File
BFile *
OffsetFile::File() const
{
	return fFile;
}

// ReadAt
ssize_t
OffsetFile::ReadAt(off_t pos, void *buffer, size_t size)
{
	status_t error = InitCheck();
	if (error != B_OK)
		return error;
	if (pos < 0)
		return B_BAD_VALUE;
	if (fSize >= 0) {
		if (pos >= fSize)
			return 0;
		off_t remain = fSize - pos;
		if ((off_t)size > remain)
			size = (size_t)remain;
	}
	return fFile->ReadAt(pos + fOffset, buffer, size);
}

// WriteAt
ssize_t
OffsetFile::WriteAt(off_t pos, const void *buffer, size_t size)
{
	status_t error = InitCheck();
	if (error != B_OK)
		return error;
	// A bounded view is an ELF section. Do not extend the file.
	if (fSize >= 0)
		return B_NOT_SUPPORTED;
	return fFile->WriteAt(pos + fOffset, buffer, size);
}

// Seek
off_t
OffsetFile::Seek(off_t position, uint32 seekMode)
{
	off_t result = B_BAD_VALUE;
	status_t error = InitCheck();
	if (error == B_OK) {
		switch (seekMode) {
			case SEEK_SET:
				if (position >= 0)
					result = fCurrentPosition = position;
				break;
			case SEEK_END:
			{
				off_t size;
				error = GetSize(&size);
				if (error == B_OK) {
					if (size + position >= 0)
						result = fCurrentPosition = size + position;
				}
				break;
			}
			case SEEK_CUR:
				if (fCurrentPosition + position >= 0)
					result = fCurrentPosition += position;
				break;
			default:
				break;
		}
	}
	return (error == B_OK ? result : error);
}

// Position
off_t
OffsetFile::Position() const
{
	return fCurrentPosition;
}

// SetSize
status_t
OffsetFile::SetSize(off_t size)
{
	if (size < 0)
		return B_BAD_VALUE;
	status_t error = InitCheck();
	if (error != B_OK)
		return error;
	// A bounded view is an ELF section. Do not truncate the file.
	if (fSize >= 0)
		return B_NOT_SUPPORTED;
	return fFile->SetSize(size + fOffset);
}

// GetSize
status_t
OffsetFile::GetSize(off_t *size) const
{
	status_t error = (size ? B_OK : B_BAD_VALUE );
	if (error == B_OK)
		error = InitCheck();
	if (error != B_OK)
		return error;
	if (fSize >= 0) {
		*size = fSize;
		return B_OK;
	}
	error = fFile->GetSize(size);
	if (error == B_OK) {
		*size -= fOffset;
		if (*size < 0)
			*size = 0;
	}
	return error;
}

// Offset
off_t
OffsetFile::Offset() const
{
	return fOffset;
}

};	// namespace Storage
};	// namespace BPrivate
