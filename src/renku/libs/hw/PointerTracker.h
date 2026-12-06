#pragma once

namespace renku {

// Accumulated cursor, clamped to the screen. Pure: no device access.
class PointerTracker {
public:
	PointerTracker() : x_(0), y_(0), w_(0), h_(0) {}

	void SetScreen(int width, int height) {
		w_ = width;
		h_ = height;
		Clamp();
	}

	void Place(int x, int y) {
		x_ = x;
		y_ = y;
		Clamp();
	}

	void Move(int dx, int dy) {
		x_ += dx;
		y_ += dy;
		Clamp();
	}

	void SetAbs(float x, float y) {
		x_ = (int)(x >= 0.f ? x + 0.5f : x - 0.5f);
		y_ = (int)(y >= 0.f ? y + 0.5f : y - 0.5f);
		Clamp();
	}

	int X() const { return x_; }
	int Y() const { return y_; }
	int Width() const { return w_; }
	int Height() const { return h_; }

private:
	void Clamp() {
		if (w_ <= 0 || h_ <= 0) {
			x_ = 0;
			y_ = 0;
			return;
		}
		if (x_ < 0)
			x_ = 0;
		if (y_ < 0)
			y_ = 0;
		if (x_ > w_ - 1)
			x_ = w_ - 1;
		if (y_ > h_ - 1)
			y_ = h_ - 1;
	}

	int x_;
	int y_;
	int w_;
	int h_;
};

}  // namespace renku
