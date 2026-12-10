/*
 * Copyright 2010 Haiku Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef _B_HTTP_HEADERS_H_
#define _B_HTTP_HEADERS_H_


#include <vector>

#include <String.h>


namespace BPrivate {

namespace Network {


class BHttpHeader {
public:
								BHttpHeader();
								BHttpHeader(const char* string);
								BHttpHeader(const char* name, const char* value);
								BHttpHeader(const BHttpHeader& copy);

			void				SetName(const char* name);
			void				SetValue(const char* value);
			bool				SetHeader(const char* string);

			const char*			Name() const;
			const char*			Value() const;
			const char*			Header() const;

			bool				NameIs(const char* name) const;

			BHttpHeader&		operator=(const BHttpHeader& other);

private:
			BString				fName;
			BString				fValue;
	mutable	BString				fRawHeader;
	mutable	bool				fRawHeaderValid;
};


class BHttpHeaders {
public:
								BHttpHeaders();
								BHttpHeaders(const BHttpHeaders& other);
								~BHttpHeaders();

			const char*			HeaderValue(const char* name) const;
			BHttpHeader&		HeaderAt(int32 index) const;

			int32				CountHeaders() const;
			int32				HasHeader(const char* name) const;

			bool				AddHeader(const char* line);
			bool				AddHeader(const char* name, const char* value);
			bool				AddHeader(const char* name, int32 value);

			void				Clear();

			BHttpHeaders&		operator=(const BHttpHeaders& other);
			BHttpHeader&		operator[](int32 index) const;
			const char*			operator[](const char* name) const;

private:
	mutable	std::vector<BHttpHeader> fHeaders;
};


} // namespace Network

} // namespace BPrivate

#endif
