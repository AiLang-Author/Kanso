/*
 * Copyright 2010-2023 Haiku Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 *
 * Credentials only. Digest math, base64, and the WWW-Authenticate parser
 * are not part of this kit; libcurl applies the password.
 */
#ifndef _B_HTTP_AUTHENTICATION_H_
#define _B_HTTP_AUTHENTICATION_H_


#include <String.h>


namespace BPrivate {

namespace Network {


enum BHttpAuthenticationMethod {
	B_HTTP_AUTHENTICATION_NONE = 0,
	B_HTTP_AUTHENTICATION_BASIC = 1,
	B_HTTP_AUTHENTICATION_DIGEST = 2,
	B_HTTP_AUTHENTICATION_IE_DIGEST = 4,
	B_HTTP_AUTHENTICATION_BEARER = 5
};


class BHttpAuthentication {
public:
								BHttpAuthentication();
								BHttpAuthentication(const BString& username,
									const BString& password);
								BHttpAuthentication(
									const BHttpAuthentication& other);
			BHttpAuthentication& operator=(
									const BHttpAuthentication& other);

			void				SetUserName(const BString& username);
			void				SetPassword(const BString& password);
			void				SetMethod(BHttpAuthenticationMethod type);

			const BString&		UserName() const;
			const BString&		Password() const;
			BHttpAuthenticationMethod Method() const;

private:
			BHttpAuthenticationMethod fMethod;
			BString				fUserName;
			BString				fPassword;
};


} // namespace Network

} // namespace BPrivate

#endif
