#include "EventAssembler.h"

#include "Bits.h"

#include <cerrno>
#include <cstring>

namespace kanso {
namespace {

bool IsButton(int code) {
	return code == BTN_LEFT || code == BTN_RIGHT || code == BTN_MIDDLE;
}

uint32_t ButtonBit(int code) {
	if (code == BTN_LEFT)
		return kButtonLeft;
	if (code == BTN_RIGHT)
		return kButtonRight;
	if (code == BTN_MIDDLE)
		return kButtonMiddle;
	return 0;
}

const InputEvent kEmptyEvent = {};

}  // namespace

EventAssembler::EventAssembler()
	: keys_(nullptr),
	  screenW_(0),
	  screenH_(0),
	  mtOnly_(false),
	  buttons_(0),
	  queueCount_(0),
	  dropping_(false),
	  overflow_(false),
	  frameCount_(0) {
	absMin_[0] = absMin_[1] = 0;
	absMax_[0] = absMax_[1] = 0;
	absValue_[0] = absValue_[1] = 0;
	memset(down_, 0, sizeof(down_));
	memset(queue_, 0, sizeof(queue_));
	memset(frame_, 0, sizeof(frame_));
}

void EventAssembler::SetScreen(int width, int height) {
	screenW_ = width;
	screenH_ = height;
}

void EventAssembler::SetAbsRange(int axis, int min, int max) {
	if (axis != 0 && axis != 1)
		return;
	absMin_[axis] = min;
	absMax_[axis] = max;
}

void EventAssembler::Reset() {
	queueCount_ = 0;
	frameCount_ = 0;
	dropping_ = false;
	overflow_ = false;
	buttons_ = 0;
	absValue_[0] = absValue_[1] = 0;
	absMin_[0] = absMax_[0] = 0;
	absMin_[1] = absMax_[1] = 0;
	mtOnly_ = false;
	memset(down_, 0, sizeof(down_));
}

const InputEvent& EventAssembler::FrameAt(int index) const {
	if (index < 0 || index >= frameCount_)
		return kEmptyEvent;
	return frame_[index];
}

uint64_t EventAssembler::TimeOf(const input_event& ev) const {
	if (ev.time.tv_sec < 0 || ev.time.tv_usec < 0)
		return 0;
	return (uint64_t)ev.time.tv_sec * 1000000ull + (uint64_t)ev.time.tv_usec;
}

void EventAssembler::PushFrame(const InputEvent& ev) {
	if (frameCount_ >= kMaxFrame)
		return;
	frame_[frameCount_++] = ev;
}

bool EventAssembler::AcceptAbsX(int code) const {
	if (mtOnly_)
		return code == ABS_MT_POSITION_X;
	return code == ABS_X;
}

bool EventAssembler::AcceptAbsY(int code) const {
	if (mtOnly_)
		return code == ABS_MT_POSITION_Y;
	return code == ABS_Y;
}

float EventAssembler::Scale(int value, int axis) const {
	int screen = axis == 0 ? screenW_ : screenH_;
	int min = absMin_[axis];
	int max = absMax_[axis];
	if (screen <= 1 || max <= min)
		return 0.f;
	if (value < min)
		value = min;
	if (value > max)
		value = max;
	double t = (double)(value - min) / (double)(max - min);
	return (float)(t * (double)(screen - 1));
}

void EventAssembler::EmitKey(const input_event& ev) {
	if (ev.code < kKeyBytes * 8)
		SetBit(down_, ev.code, ev.value != 0);
	if (keys_ == nullptr)
		return;
	KeyMap::Result result = keys_->Apply((uint16_t)ev.code, ev.value);
	if (result.kansoKey == 0)
		return;
	InputEvent out;
	memset(&out, 0, sizeof(out));
	out.type = ev.value != 0 ? InputEvent::KeyDown : InputEvent::KeyUp;
	out.timeUs = TimeOf(ev);
	out.kansoKey = result.kansoKey;
	out.modifiers = result.modifiers;
	out.buttons = buttons_;
	PushFrame(out);
}

void EventAssembler::EmitButton(const input_event& ev) {
	uint32_t bit = ButtonBit(ev.code);
	if (bit == 0)
		return;
	if (ev.code < kKeyBytes * 8)
		SetBit(down_, ev.code, ev.value != 0);
	uint32_t next = buttons_;
	if (ev.value != 0)
		next |= bit;
	else
		next &= ~bit;
	if (next == buttons_)
		return;
	buttons_ = next;
	InputEvent out;
	memset(&out, 0, sizeof(out));
	out.type = InputEvent::MouseButton;
	out.timeUs = TimeOf(ev);
	out.modifiers = keys_ != nullptr ? keys_->Modifiers() : 0;
	out.buttons = buttons_;
	// Same position as the last absolute sample. Commit() overwrites this
	// if this frame also carries ABS_X/ABS_Y after the button.
	out.absX = Scale(absValue_[0], 0);
	out.absY = Scale(absValue_[1], 1);
	PushFrame(out);
}

void EventAssembler::Commit() {
	frameCount_ = 0;
	int dx = 0;
	int dy = 0;
	bool rel = false;
	uint64_t relTime = 0;
	// Low-resolution notches and the kernel's 120-units-per-notch axis are
	// remembered apart. A frame that carries both describes one motion.
	int lowX = 0;
	int lowY = 0;
	int hiX = 0;
	int hiY = 0;
	bool sawLowX = false;
	bool sawLowY = false;
	bool sawHiX = false;
	bool sawHiY = false;
	bool wheel = false;
	uint64_t wheelTime = 0;
	bool abs = false;
	uint64_t absTime = 0;
	int ax = absValue_[0];
	int ay = absValue_[1];

	for (int i = 0; i < queueCount_; i++) {
		const input_event& ev = queue_[i];
		if (ev.type == EV_KEY) {
			if (IsButton(ev.code))
				EmitButton(ev);
			else
				EmitKey(ev);
		} else if (ev.type == EV_REL) {
			if (ev.code == REL_X) {
				dx += ev.value;
				rel = true;
				relTime = TimeOf(ev);
			} else if (ev.code == REL_Y) {
				dy += ev.value;
				rel = true;
				relTime = TimeOf(ev);
			} else if (ev.code == REL_WHEEL) {
				lowY += ev.value;
				sawLowY = true;
				wheel = true;
				wheelTime = TimeOf(ev);
			} else if (ev.code == REL_HWHEEL) {
				lowX += ev.value;
				sawLowX = true;
				wheel = true;
				wheelTime = TimeOf(ev);
			} else if (ev.code == REL_WHEEL_HI_RES) {
				hiY += ev.value;
				sawHiY = true;
				wheel = true;
				wheelTime = TimeOf(ev);
			} else if (ev.code == REL_HWHEEL_HI_RES) {
				hiX += ev.value;
				sawHiX = true;
				wheel = true;
				wheelTime = TimeOf(ev);
			}
		} else if (ev.type == EV_ABS) {
			if (AcceptAbsX(ev.code)) {
				ax = ev.value;
				absValue_[0] = ax;
				abs = true;
				absTime = TimeOf(ev);
			} else if (AcceptAbsY(ev.code)) {
				ay = ev.value;
				absValue_[1] = ay;
				abs = true;
				absTime = TimeOf(ev);
			}
		}
	}

	if (rel && (dx != 0 || dy != 0)) {
		InputEvent out;
		memset(&out, 0, sizeof(out));
		out.type = InputEvent::MouseMove;
		out.timeUs = relTime;
		out.modifiers = keys_ != nullptr ? keys_->Modifiers() : 0;
		out.dx = dx;
		out.dy = dy;
		out.buttons = buttons_;
		PushFrame(out);
	}
	if (abs) {
		InputEvent out;
		memset(&out, 0, sizeof(out));
		out.type = InputEvent::MouseAbs;
		out.timeUs = absTime;
		out.modifiers = keys_ != nullptr ? keys_->Modifiers() : 0;
		out.absX = Scale(ax, 0);
		out.absY = Scale(ay, 1);
		out.buttons = buttons_;
		PushFrame(out);
	}
	// Linux REL_WHEEL is positive for a turn away from the user. Kanso's
	// mouse driver stores the opposite (wheel_ydelta = -wheel), and widgets
	// add be:wheel_delta_y to the scroll value, so wheel-up has to be
	// negative. Horizontal is not negated. When the high-resolution axis is
	// in the frame it is the whole motion (120 units per notch); adding the
	// low-resolution notch as well would scroll twice. A device that only
	// sends REL_WHEEL still produces a notch.
	float wx = 0.f;
	float wy = 0.f;
	if (sawHiX)
		wx = (float)hiX / 120.f;
	else if (sawLowX)
		wx = (float)lowX;
	if (sawHiY)
		wy = -((float)hiY / 120.f);
	else if (sawLowY)
		wy = -((float)lowY);
	if (wheel && (wx != 0.f || wy != 0.f)) {
		InputEvent out;
		memset(&out, 0, sizeof(out));
		out.type = InputEvent::Wheel;
		out.timeUs = wheelTime;
		out.modifiers = keys_ != nullptr ? keys_->Modifiers() : 0;
		out.buttons = buttons_;
		out.wheelX = wx;
		out.wheelY = wy;
		PushFrame(out);
	}
	// A button event is emitted mid-frame, before a later ABS sample in the
	// same report is folded into ax/ay. The click belongs at that position,
	// not at (0, 0).
	for (int i = 0; i < frameCount_; i++) {
		if (frame_[i].type != InputEvent::MouseButton)
			continue;
		frame_[i].absX = Scale(ax, 0);
		frame_[i].absY = Scale(ay, 1);
	}
}

int EventAssembler::Push(const input_event& ev) {
	if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
		dropping_ = true;
		queueCount_ = 0;
		frameCount_ = 0;
		return Pending;
	}
	if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
		if (dropping_ || overflow_) {
			dropping_ = false;
			overflow_ = false;
			queueCount_ = 0;
			frameCount_ = 0;
			return NeedResync;
		}
		Commit();
		queueCount_ = 0;
		return Frame;
	}
	if (dropping_)
		return Pending;
	if (queueCount_ >= kMaxQueued) {
		overflow_ = true;
		queueCount_ = 0;
		return Pending;
	}
	queue_[queueCount_++] = ev;
	return Pending;
}

void EventAssembler::SyncButton(int code, uint32_t bit, const uint8_t* bits,
	int len) {
	bool now = TestBit(bits, len, code);
	if (code < kKeyBytes * 8)
		SetBit(down_, code, now);
	bool was = (buttons_ & bit) != 0;
	if (now == was)
		return;
	if (now)
		buttons_ |= bit;
	else
		buttons_ &= ~bit;
	InputEvent out;
	memset(&out, 0, sizeof(out));
	out.type = InputEvent::MouseButton;
	out.modifiers = keys_ != nullptr ? keys_->Modifiers() : 0;
	out.buttons = buttons_;
	PushFrame(out);
}

int EventAssembler::ApplyResync(const uint8_t* bits, int len) {
	if (bits == nullptr || len < 0)
		return -EINVAL;
	frameCount_ = 0;
	int limit = KEY_MAX;
	if (limit >= kKeyBytes * 8)
		limit = kKeyBytes * 8 - 1;
	for (int code = 0; code <= limit; code++) {
		if (IsButton(code))
			continue;
		bool now = TestBit(bits, len, code);
		bool was = TestBit(down_, kKeyBytes, code);
		if (now == was)
			continue;
		SetBit(down_, code, now);
		if (keys_ == nullptr)
			continue;
		KeyMap::Result result = keys_->Apply((uint16_t)code, now ? 1 : 0);
		if (result.kansoKey == 0)
			continue;
		InputEvent out;
		memset(&out, 0, sizeof(out));
		out.type = now ? InputEvent::KeyDown : InputEvent::KeyUp;
		out.kansoKey = result.kansoKey;
		out.modifiers = result.modifiers;
		out.buttons = buttons_;
		PushFrame(out);
	}
	SyncButton(BTN_LEFT, kButtonLeft, bits, len);
	SyncButton(BTN_RIGHT, kButtonRight, bits, len);
	SyncButton(BTN_MIDDLE, kButtonMiddle, bits, len);
	return frameCount_;
}

}  // namespace kanso
