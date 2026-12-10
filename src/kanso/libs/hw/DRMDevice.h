#pragma once

#include <stddef.h>
#include <stdint.h>

#include <pthread.h>

namespace kanso {

// One connector mode, copied out of libdrm so callers do not include it.
struct DRMDisplayMode {
	uint32_t clock_khz;
	uint16_t h_display;
	uint16_t h_sync_start;
	uint16_t h_sync_end;
	uint16_t h_total;
	uint16_t v_display;
	uint16_t v_sync_start;
	uint16_t v_sync_end;
	uint16_t v_total;
	uint32_t flags;
	bool preferred;
};

// Userspace DRM/KMS on one primary node. Two XRGB8888 dumb buffers.
// Open does not take master and does not modeset: the caller switches the
// VT to KD_GRAPHICS first, then calls SetMaster and Modeset.
class DRMDevice {
public:
	DRMDevice();
	~DRMDevice();

	DRMDevice(const DRMDevice&) = delete;
	DRMDevice& operator=(const DRMDevice&) = delete;

	// 0 or -errno. Closes any fd this object already holds.
	int Open(const char* path);
	void Close();
	bool IsOpen() const { return fd_ >= 0; }

	int SetMaster();
	// Program the CRTC that is already driving a connected output, or the
	// first connected connector's preferred mode. Keeps that mode.
	int Modeset();
	// A listed mode. On failure the previous CRTC programming stays.
	int SetMode(uint16_t width, uint16_t height, uint32_t clockKhz);

	int Width() const { return width_; }
	int Height() const { return height_; }
	int Stride() const { return stride_; }
	const char* Driver() const { return driver_; }
	// Index in drmModeRes.crtcs, for vblank flags.
	int CrtcIndex() const { return crtcIndex_; }

	void* Displayed() const;
	// Buffer the next frame is copied into. The displayed buffer when the
	// driver rejected page flips.
	void* Target() const;

	bool PageFlipSupported() const { return flipSupported_; }
	bool FlipPending() const { return flipPending_; }
	// The primary node, for a thread that waits for flip-complete events.
	int Fd() const { return fd_; }
	// Read a flip-complete event if one is queued. timeoutMs 0 does not block.
	void DrainFlip(int timeoutMs);

	// Tell the driver the pixels in Target() changed, then page-flip when
	// the driver accepts it. x,y,right,bottom are inclusive. Returns 0 or
	// -errno. -EBUSY means this request was not queued: the caller keeps
	// the damage and flips it after the flip already in flight. ENOSYS and
	// EOPNOTSUPP from drmModeDirtyFB are remembered and not retried.
	int Publish(int x, int y, int right, int bottom);

	int WaitVBlank();

	// Kanso DPMS bits (B_DPMS_ON and the rest). -ENOTSUP when the connector
	// has no DPMS property.
	int SetDPMS(uint32_t kansoBits);
	uint32_t DPMS() const { return dpms_; }
	uint32_t DPMSCaps() const { return dpmsCaps_; }

	int ModeCount() const { return modeCount_; }
	bool ModeAt(int index, DRMDisplayMode* out) const;
	// The mode last programmed onto the CRTC.
	bool CurrentMode(DRMDisplayMode* out) const;

private:
	struct Buf {
		uint32_t handle;
		uint32_t fb;
		uint32_t pitch;
		uint64_t size;
		void* map;
	};

	int ApplyMode(const DRMDisplayMode& mode, bool probeFlip);
	void DestroyBuffers();
	int CreateBuffers(uint32_t width, uint32_t height);
	void MarkDirty(int which, int x, int y, int right, int bottom);
	void CopyBuffer(int from, int to);
	void OnFlip();
	static void FlipThunk(int fd, unsigned int sequence, unsigned int tvSec,
		unsigned int tvUsec, void* data);

	int fd_;
	int width_;
	int height_;
	int stride_;
	int crtcIndex_;
	int displayed_;
	int target_;
	int modeCount_;
	uint32_t crtcId_;
	uint32_t connId_;
	uint32_t dpmsProp_;
	uint32_t dpms_;
	uint32_t dpmsCaps_;
	bool master_;
	bool flipSupported_;
	bool flipPending_;
	bool flipIgnore_;
	bool dirtyUnsupported_;
	bool dirtyInvalidLogged_;
	bool flipLogged_;
	// Serializes DrainFlip. The drawing thread and the flip watch both see
	// POLLIN for one event; a blocking read in the loser never returns and
	// holds the hardware lock, so the desktop stops updating.
	pthread_mutex_t flipLock_;
	char driver_[32];
	Buf buf_[2];
	uint32_t crtcIds_[16];
	int crtcIdCount_;
	DRMDisplayMode current_;
	DRMDisplayMode modes_[64];
};

}
