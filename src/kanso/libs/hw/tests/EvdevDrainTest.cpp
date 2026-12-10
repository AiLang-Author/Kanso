#include "EvdevDevice.h"

#include <cstring>

#include <fcntl.h>
#include <gtest/gtest.h>
#include <linux/input.h>
#include <unistd.h>

namespace {

struct Sink {
	kanso::InputEvent ev;
	int n;
};

void OnEvent(const kanso::InputEvent& ev, void* user) {
	Sink* sink = static_cast<Sink*>(user);
	sink->ev = ev;
	sink->n++;
}

}  // namespace

TEST(EvdevDrain, PipeFeedsKeyUntilEagain) {
	int fds[2];
	ASSERT_EQ(pipe(fds), 0);

	kanso::KeyMap map;
	kanso::EvdevDevice dev;
	dev.SetKeyMap(&map);
	ASSERT_EQ(dev.Adopt(fds[0]), 0);
	EXPECT_EQ(dev.Kind(), kanso::DeviceKind::Other);

	input_event evs[2];
	memset(evs, 0, sizeof(evs));
	evs[0].type = EV_KEY;
	evs[0].code = KEY_ESC;
	evs[0].value = 1;
	evs[0].time.tv_sec = 5;
	evs[0].time.tv_usec = 250;
	evs[1].type = EV_SYN;
	evs[1].code = SYN_REPORT;
	ASSERT_EQ(::write(fds[1], evs, sizeof(evs)), (ssize_t)sizeof(evs));

	Sink sink;
	memset(&sink, 0, sizeof(sink));
	ASSERT_EQ(dev.Drain(&OnEvent, &sink), 0);
	EXPECT_EQ(sink.n, 1);
	EXPECT_EQ(sink.ev.type, kanso::InputEvent::KeyDown);
	EXPECT_EQ(sink.ev.kansoKey, 0x01u);
	EXPECT_EQ(sink.ev.timeUs, 5000250ull);

	// A second drain hits EAGAIN and stays quiet.
	sink.n = 0;
	ASSERT_EQ(dev.Drain(&OnEvent, &sink), 0);
	EXPECT_EQ(sink.n, 0);

	::close(fds[1]);
}
