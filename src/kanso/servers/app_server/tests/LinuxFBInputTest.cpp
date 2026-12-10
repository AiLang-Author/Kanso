#include "HwInputEventStream.h"
#include "InputProtocolEventStream.h"
#include "LinuxFBHWInterface.h"

#include "../../libs/hw/FBDevice.h"

#include <kanso/input/InputProtocol.h>

#include <MessagePrivate.h>

#include <gtest/gtest.h>

#include <string.h>
#include <vector>

#include <sys/socket.h>
#include <unistd.h>


namespace {

// libbe's constructor (InitTerminateLibBe.cpp) is not pulled into this link,
// so BMessage::operator new still sees a null block cache. Same call the
// port tests make.
void EnsureMessageCache()
{
	static bool ready = false;
	if (ready)
		return;
	BMessage::Private::StaticInit();
	ready = true;
}


kanso::NativePixelFormat Format32()
{
	kanso::NativePixelFormat fmt;
	memset(&fmt, 0, sizeof(fmt));
	fmt.bitsPerPixel = 32;
	fmt.blue.offset = 0;
	fmt.blue.length = 8;
	fmt.green.offset = 8;
	fmt.green.length = 8;
	fmt.red.offset = 16;
	fmt.red.length = 8;
	fmt.alpha.offset = 24;
	fmt.alpha.length = 8;
	return fmt;
}


kanso::NativePixelFormat Format24()
{
	kanso::NativePixelFormat fmt;
	memset(&fmt, 0, sizeof(fmt));
	fmt.bitsPerPixel = 24;
	fmt.blue.offset = 0;
	fmt.blue.length = 8;
	fmt.green.offset = 8;
	fmt.green.length = 8;
	fmt.red.offset = 16;
	fmt.red.length = 8;
	return fmt;
}


kanso::NativePixelFormat Format16()
{
	kanso::NativePixelFormat fmt;
	memset(&fmt, 0, sizeof(fmt));
	fmt.bitsPerPixel = 16;
	fmt.blue.offset = 0;
	fmt.blue.length = 5;
	fmt.green.offset = 5;
	fmt.green.length = 6;
	fmt.red.offset = 11;
	fmt.red.length = 5;
	return fmt;
}


void ExpectPixel(const uint8_t* front, int line, int x, int y, int bpp,
	const uint8_t* expect)
{
	const uint8_t* pixel = front + y * line + x * bpp;
	EXPECT_EQ(0, memcmp(pixel, expect, (size_t)bpp));
}


void DrawRedAndCopy(const kanso::NativePixelFormat& fmt, int bpp,
	const uint8_t* expect)
{
	const int width = 4;
	const int height = 3;
	const int line = width * bpp;
	std::vector<uint8_t> front((size_t)line * height, 0x11);
	kanso::FBDevice device;
	ASSERT_EQ(0, device.AttachMemory(front.data(), front.size(), width, height,
		fmt, line));

	LinuxFBHWInterface hw(&device);
	ASSERT_EQ(B_OK, hw.Initialize());
	ASSERT_NE(hw.BackBuffer(), nullptr);
	uint32_t* back = device.BackBuffer();
	back[1 * width + 2] = 0xFFFF0000u;

	ASSERT_EQ(B_OK, hw.CopyBackToFront(BRect(2, 1, 2, 1)));

	ExpectPixel(front.data(), line, 2, 1, bpp, expect);
	uint8_t untouched[4] = {0x11, 0x11, 0x11, 0x11};
	ExpectPixel(front.data(), line, 0, 0, bpp, untouched);
	ExpectPixel(front.data(), line, 1, 1, bpp, untouched);
}


}  // namespace


TEST(LinuxFBHWInterface, CopyBackToFront32)
{
	const uint8_t expect[] = {0x00, 0x00, 0xFF, 0xFF};
	DrawRedAndCopy(Format32(), 4, expect);
}


TEST(LinuxFBHWInterface, CopyBackToFront24)
{
	const uint8_t expect[] = {0x00, 0x00, 0xFF};
	DrawRedAndCopy(Format24(), 3, expect);
}


TEST(LinuxFBHWInterface, CopyBackToFront16)
{
	const uint8_t expect[] = {0x00, 0xF8};
	DrawRedAndCopy(Format16(), 2, expect);
}


TEST(HwInputEventStream, KeyAndMouse)
{
	EnsureMessageCache();
	HwInputEventStream stream(NULL);

	kanso::InputEvent key;
	memset(&key, 0, sizeof(key));
	key.type = kanso::InputEvent::KeyDown;
	key.timeUs = 42;
	key.kansoKey = 0x27;
	key.modifiers = 1;
	stream.HandleInput(key);

	kanso::InputEvent move;
	memset(&move, 0, sizeof(move));
	move.type = kanso::InputEvent::MouseMove;
	move.timeUs = 43;
	move.dx = 3;
	move.dy = -2;
	move.absX = 10;
	move.absY = 20;
	move.buttons = 1;
	stream.HandleInput(move);

	kanso::InputEvent button;
	memset(&button, 0, sizeof(button));
	button.type = kanso::InputEvent::MouseButton;
	button.timeUs = 44;
	button.absX = 10;
	button.absY = 20;
	button.buttons = 0;
	stream.HandleInput(button);

	BMessage* event = NULL;
	ASSERT_TRUE(stream.GetNextEvent(&event));
	ASSERT_EQ(event->what, (uint32)B_KEY_DOWN);
	int64 when = 0;
	int32 keyCode = 0;
	int32 modifiers = 0;
	ASSERT_EQ(B_OK, event->FindInt64("when", &when));
	ASSERT_EQ(B_OK, event->FindInt32("key", &keyCode));
	ASSERT_EQ(B_OK, event->FindInt32("modifiers", &modifiers));
	EXPECT_EQ(when, (int64)42);
	EXPECT_EQ(keyCode, (int32)0x27);
	EXPECT_EQ(modifiers, (int32)1);
	delete event;

	ASSERT_TRUE(stream.GetNextEvent(&event));
	ASSERT_EQ(event->what, (uint32)B_MOUSE_MOVED);
	BPoint where;
	int32 dx = 0;
	int32 dy = 0;
	int32 buttons = 0;
	ASSERT_EQ(B_OK, event->FindPoint("where", &where));
	ASSERT_EQ(B_OK, event->FindInt32("be:delta_x", &dx));
	ASSERT_EQ(B_OK, event->FindInt32("be:delta_y", &dy));
	ASSERT_EQ(B_OK, event->FindInt32("buttons", &buttons));
	EXPECT_FLOAT_EQ(where.x, 10.f);
	EXPECT_FLOAT_EQ(where.y, 20.f);
	EXPECT_EQ(dx, (int32)3);
	EXPECT_EQ(dy, (int32)-2);
	EXPECT_EQ(buttons, (int32)1);
	delete event;

	ASSERT_TRUE(stream.GetNextEvent(&event));
	ASSERT_EQ(event->what, (uint32)B_MOUSE_UP);
	ASSERT_EQ(B_OK, event->FindInt32("buttons", &buttons));
	EXPECT_EQ(buttons, (int32)0);
	delete event;

	EXPECT_FALSE(stream.GetNextEvent(&event));
}


TEST(InputProtocolEventStream, BatchBecomesMessages)
{
	EnsureMessageCache();
	int fds[2];
	ASSERT_EQ(0, socketpair(AF_UNIX, SOCK_SEQPACKET, 0, fds));

	kanso_input_event raw;
	memset(&raw, 0, sizeof(raw));
	raw.what = B_KEY_DOWN;
	raw.when_us = 99;
	raw.modifiers = 2;
	raw.key = 0x12;
	raw.raw_char = 'A';
	raw.key_repeat = 0;
	raw.bytes_len = 1;
	raw.bytes[0] = 'A';
	raw.states[1] = 0x4;

	uint8_t packet[sizeof(kanso_input_batch_header) + sizeof(kanso_input_event)];
	kanso_input_batch_header header;
	memset(&header, 0, sizeof(header));
	header.magic = KANSO_INPUT_BATCH_MAGIC;
	header.version = KANSO_INPUT_VERSION;
	header.count = 1;
	memcpy(packet, &header, sizeof(header));
	memcpy(packet + sizeof(header), &raw, sizeof(raw));
	ASSERT_EQ((ssize_t)sizeof(packet),
		send(fds[0], packet, sizeof(packet), 0));

	InputProtocolEventStream stream(fds[1]);
	BMessage* event = NULL;
	ASSERT_TRUE(stream.GetNextEvent(&event));
	ASSERT_EQ(event->what, (uint32)B_KEY_DOWN);
	int32 keyCode = 0;
	int32 rawChar = 0;
	ASSERT_EQ(B_OK, event->FindInt32("key", &keyCode));
	ASSERT_EQ(B_OK, event->FindInt32("raw_char", &rawChar));
	EXPECT_EQ(keyCode, (int32)0x12);
	EXPECT_EQ(rawChar, (int32)'A');
	const void* bytes = NULL;
	ssize_t bytesLen = 0;
	ASSERT_EQ(B_OK, event->FindData("bytes", B_STRING_TYPE, &bytes, &bytesLen));
	EXPECT_EQ(bytesLen, (ssize_t)2);
	EXPECT_STREQ((const char*)bytes, "A");
	delete event;
	close(fds[0]);
}
