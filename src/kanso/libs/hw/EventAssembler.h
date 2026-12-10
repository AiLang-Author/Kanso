#pragma once

#include "InputEvent.h"
#include "KeyMap.h"

#include <linux/input.h>

#include <cstdint>

namespace kanso {

// Turns a stream of input_event into InputEvent frames.
// A frame ends at SYN_REPORT. SYN_DROPPED discards through the next
// SYN_REPORT and asks the caller to ApplyResync from EVIOCGKEY.
// No ioctls here, so tests can feed a synthetic stream.
class EventAssembler {
public:
	enum PushResult {
		Pending = 0,
		Frame = 1,
		NeedResync = 2
	};

	EventAssembler();

	void SetKeyMap(KeyMap* keys) { keys_ = keys; }
	void SetScreen(int width, int height);
	void SetAbsRange(int axis, int min, int max);
	// When the device has no ABS_X/ABS_Y, position comes from ABS_MT_POSITION_*.
	void SetMtOnly(bool mtOnly) { mtOnly_ = mtOnly; }
	void Reset();

	int Push(const input_event& ev);

	int FrameCount() const { return frameCount_; }
	const InputEvent& FrameAt(int index) const;

	// bits is the EVIOCGKEY bitmap. Emits KeyUp/KeyDown for the diff,
	// including the three mouse buttons. Returns the number of events,
	// or -EINVAL.
	int ApplyResync(const uint8_t* bits, int len);

private:
	static constexpr int kMaxQueued = 64;
	static constexpr int kMaxFrame = 64;
	static constexpr int kKeyBytes = 128;

	void Commit();
	void PushFrame(const InputEvent& ev);
	void EmitKey(const input_event& ev);
	void EmitButton(const input_event& ev);
	bool AcceptAbsX(int code) const;
	bool AcceptAbsY(int code) const;
	float Scale(int value, int axis) const;
	uint64_t TimeOf(const input_event& ev) const;
	void SyncButton(int code, uint32_t bit, const uint8_t* bits, int len);

	KeyMap* keys_;
	int screenW_;
	int screenH_;
	int absMin_[2];
	int absMax_[2];
	int absValue_[2];
	bool mtOnly_;
	uint32_t buttons_;
	uint8_t down_[kKeyBytes];

	input_event queue_[kMaxQueued];
	int queueCount_;
	bool dropping_;
	bool overflow_;

	InputEvent frame_[kMaxFrame];
	int frameCount_;
};

}  // namespace kanso
