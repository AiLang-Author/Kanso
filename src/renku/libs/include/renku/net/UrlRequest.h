/*
 * Copyright 2010-2014 Haiku Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef _B_URL_REQUEST_H_
#define _B_URL_REQUEST_H_


#include <atomic>

#include <OS.h>
#include <Referenceable.h>
#include <Url.h>
#include <UrlContext.h>
#include <UrlProtocolListener.h>
#include <UrlResult.h>


namespace BPrivate {

namespace Network {


class BUrlRequest {
public:
								BUrlRequest(const BUrl& url, BDataIO* output,
									BUrlProtocolListener* listener,
									BUrlContext* context,
									const char* threadName,
									const char* protocolName);
	virtual						~BUrlRequest();

	virtual	thread_id			Run();
	virtual	status_t			Stop();
	virtual	void				SetTimeout(bigtime_t timeout) {}

			status_t			SetUrl(const BUrl& url);
			status_t			SetContext(BUrlContext* context);
			status_t			SetListener(BUrlProtocolListener* listener);
			status_t			SetOutput(BDataIO* output);

			const BUrl&			Url() const;
			BUrlContext*		Context() const;
			BUrlProtocolListener* Listener() const;
			const BString&		Protocol() const;
			BDataIO*			Output() const;

			bool				IsRunning() const;
			status_t			Status() const;
	virtual	const BUrlResult&	Result() const = 0;

protected:
	static	status_t			_ThreadEntry(void* arg);
	virtual	void				_ProtocolSetup() {}
	virtual	status_t			_ProtocolLoop() = 0;
			void				_EmitDebug(BUrlProtocolDebugMessage type,
									const char* format, ...);

			BUrl				fUrl;
			BReference<BUrlContext> fContext;
			BUrlProtocolListener* fListener;
			BDataIO*			fOutput;

			std::atomic<bool>	fQuit;
			std::atomic<bool>	fRunning;
			std::atomic<status_t> fThreadStatus;
			thread_id			fThreadId;
			BString				fThreadName;
			BString				fProtocol;
};


} // namespace Network

} // namespace BPrivate

#endif
