/*
 * Copyright 2010-2017 Haiku Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef _B_URL_PROTOCOL_LISTENER_H_
#define _B_URL_PROTOCOL_LISTENER_H_


#include <stddef.h>

#include <UrlResult.h>


class BCertificate;


namespace BPrivate {

namespace Network {


class BUrlRequest;


enum BUrlProtocolDebugMessage {
	B_URL_PROTOCOL_DEBUG_TEXT,
	B_URL_PROTOCOL_DEBUG_ERROR,
	B_URL_PROTOCOL_DEBUG_HEADER_IN,
	B_URL_PROTOCOL_DEBUG_HEADER_OUT,
	B_URL_PROTOCOL_DEBUG_TRANSFER_IN,
	B_URL_PROTOCOL_DEBUG_TRANSFER_OUT
};


class BUrlProtocolListener {
public:
	virtual						~BUrlProtocolListener() {}

	virtual	void				ConnectionOpened(BUrlRequest*) {}
	virtual	void				HostnameResolved(BUrlRequest*, const char*) {}
	virtual	void				ResponseStarted(BUrlRequest*) {}
	virtual	void				HeadersReceived(BUrlRequest*) {}
	virtual	void				BytesWritten(BUrlRequest*, size_t) {}
	virtual	void				DownloadProgress(BUrlRequest*, off_t, off_t) {}
	virtual	void				UploadProgress(BUrlRequest*, off_t, off_t) {}
	virtual	void				RequestCompleted(BUrlRequest*, bool) {}
	virtual	void				DebugMessage(BUrlRequest*,
									BUrlProtocolDebugMessage, const char*) {}
	virtual	bool				CertificateVerificationFailed(BUrlRequest*,
									BCertificate&, const char*)
									{ return false; }
};


} // namespace Network

} // namespace BPrivate

#endif
