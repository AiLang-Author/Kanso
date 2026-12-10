// Device clock. Performance time is frames the device has consumed.
// Clients in other teams import the page from service timesource-<id>.
#ifndef RENKU_DEVICE_TIME_SOURCE_H
#define RENKU_DEVICE_TIME_SOURCE_H

#include <MediaEventLooper.h>
#include <TimeSource.h>


namespace renku {
namespace media {

class DeviceTimeSource : public BTimeSource, public BMediaEventLooper {
public:
								DeviceTimeSource();

			// Skips a publish whose performance time or real time did not
			// move, so PublishTime is not asked to record a zero drift.
			void				Publish(bigtime_t performance,
									bigtime_t real);

	// BMediaNode is a virtual base of both parents. These are the
	// unique final overriders. HandleMessage stays empty because
	// WaitForMessage already dispatched to BTimeSource.
	virtual	BMediaAddOn*		AddOn(int32* internalID) const;
	virtual	void				SetRunMode(run_mode mode);
	virtual	status_t			HandleMessage(int32 message,
									const void* data, size_t size);

protected:
	virtual	void				NodeRegistered();
	virtual	status_t			TimeSourceOp(const time_source_op_info& op,
									void* reserved);
	virtual	void				HandleEvent(const media_timed_event* event,
									bigtime_t lateness, bool realTimeEvent);

private:
	static	void*				Serve(void* self);
			void				ServeArea();

			bigtime_t			fLastPerformance;
			bigtime_t			fLastReal;
};

}  // namespace media
}  // namespace renku

#endif
