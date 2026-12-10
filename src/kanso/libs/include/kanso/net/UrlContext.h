/*
 * Copyright 2010-2015 Haiku Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 *
 * Proxy and one identity. No cookie jar and no certificate exceptions.
 */
#ifndef _B_URL_CONTEXT_H_
#define _B_URL_CONTEXT_H_


#include <HttpAuthentication.h>
#include <Referenceable.h>
#include <String.h>


class BUrl;


namespace BPrivate {

namespace Network {


class BUrlContext : public BReferenceable {
public:
								BUrlContext();
								~BUrlContext();

			void				AddAuthentication(const BUrl& url,
									const BHttpAuthentication& authentication);
			void				SetProxy(BString host, uint16 port);

			BHttpAuthentication& GetAuthentication(const BUrl& url);
			bool				UseProxy() const;
			BString				GetProxyHost() const;
			uint16				GetProxyPort() const;

private:
			BHttpAuthentication	fAuthentication;
			BString				fProxyHost;
			uint16				fProxyPort;
};


} // namespace Network

} // namespace BPrivate

#endif
