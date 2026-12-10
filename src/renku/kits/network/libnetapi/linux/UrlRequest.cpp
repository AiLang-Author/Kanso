/*
 * Copyright 2026 RenkuLin. Distributed under the terms of the MIT License.
 *
 * Haiku's URL-request calls. libcurl moves the bytes. There is no HTTP
 * parser, cookie jar, multipart encoder, or gopher client here.
 */

#include <HttpAuthentication.h>
#include <HttpRequest.h>
#include <UrlContext.h>
#include <UrlRequest.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include <new>
#include <mutex>
#include <vector>

#include <curl/curl.h>


using namespace BPrivate::Network;


static void
EnsureCurl()
{
	static std::once_flag once;
	std::call_once(once, curl_global_init, (long)CURL_GLOBAL_DEFAULT);
}


static bool
SameThread(thread_id thread)
{
	return thread >= B_OK && find_thread(NULL) == thread;
}


// #pragma mark - BUrlResult


BUrlResult::BUrlResult()
	:
	fContentType(),
	fLength(0)
{
}


BUrlResult::~BUrlResult()
{
}


void
BUrlResult::SetContentType(BString contentType)
{
	fContentType = contentType;
}


void
BUrlResult::SetLength(off_t length)
{
	fLength = length;
}


BString
BUrlResult::ContentType() const
{
	return fContentType;
}


off_t
BUrlResult::Length() const
{
	return fLength;
}


// #pragma mark - BHttpAuthentication


BHttpAuthentication::BHttpAuthentication()
	:
	fMethod(B_HTTP_AUTHENTICATION_NONE)
{
}


BHttpAuthentication::BHttpAuthentication(const BString& username,
	const BString& password)
	:
	fMethod(B_HTTP_AUTHENTICATION_BASIC),
	fUserName(username),
	fPassword(password)
{
}


BHttpAuthentication::BHttpAuthentication(const BHttpAuthentication& other)
	:
	fMethod(other.fMethod),
	fUserName(other.fUserName),
	fPassword(other.fPassword)
{
}


BHttpAuthentication&
BHttpAuthentication::operator=(const BHttpAuthentication& other)
{
	if (this != &other) {
		fMethod = other.fMethod;
		fUserName = other.fUserName;
		fPassword = other.fPassword;
	}
	return *this;
}


void
BHttpAuthentication::SetUserName(const BString& username)
{
	fUserName = username;
}


void
BHttpAuthentication::SetPassword(const BString& password)
{
	fPassword = password;
}


void
BHttpAuthentication::SetMethod(BHttpAuthenticationMethod type)
{
	fMethod = type;
}


const BString&
BHttpAuthentication::UserName() const
{
	return fUserName;
}


const BString&
BHttpAuthentication::Password() const
{
	return fPassword;
}


BHttpAuthenticationMethod
BHttpAuthentication::Method() const
{
	return fMethod;
}


// #pragma mark - BUrlContext


BUrlContext::BUrlContext()
	:
	fProxyPort(0)
{
}


BUrlContext::~BUrlContext()
{
}


void
BUrlContext::AddAuthentication(const BUrl&,
	const BHttpAuthentication& authentication)
{
	fAuthentication = authentication;
}


void
BUrlContext::SetProxy(BString host, uint16 port)
{
	fProxyHost = host;
	fProxyPort = port;
}


BHttpAuthentication&
BUrlContext::GetAuthentication(const BUrl&)
{
	return fAuthentication;
}


bool
BUrlContext::UseProxy() const
{
	return fProxyHost.Length() > 0;
}


BString
BUrlContext::GetProxyHost() const
{
	return fProxyHost;
}


uint16
BUrlContext::GetProxyPort() const
{
	return fProxyPort;
}


// #pragma mark - BHttpHeader


BHttpHeader::BHttpHeader()
	:
	fRawHeaderValid(true)
{
}


BHttpHeader::BHttpHeader(const char* string)
	:
	fRawHeaderValid(true)
{
	SetHeader(string);
}


BHttpHeader::BHttpHeader(const char* name, const char* value)
	:
	fRawHeaderValid(false)
{
	SetName(name);
	SetValue(value);
}


BHttpHeader::BHttpHeader(const BHttpHeader& copy)
	:
	fName(copy.fName),
	fValue(copy.fValue),
	fRawHeaderValid(false)
{
}


void
BHttpHeader::SetName(const char* name)
{
	fRawHeaderValid = false;
	fName = name;
	fName.Trim().CapitalizeEachWord();
}


void
BHttpHeader::SetValue(const char* value)
{
	fRawHeaderValid = false;
	fValue = value;
	fValue.Trim();
}


bool
BHttpHeader::SetHeader(const char* string)
{
	fRawHeaderValid = false;
	fName.Truncate(0);
	fValue.Truncate(0);
	if (string == NULL)
		return false;

	const char* separator = strchr(string, ':');
	if (separator == NULL)
		return false;

	fName.SetTo(string, separator - string);
	fName.Trim().CapitalizeEachWord();
	SetValue(separator + 1);
	return fName.Length() > 0;
}


const char*
BHttpHeader::Name() const
{
	return fName.String();
}


const char*
BHttpHeader::Value() const
{
	return fValue.String();
}


const char*
BHttpHeader::Header() const
{
	if (!fRawHeaderValid) {
		fRawHeader.Truncate(0);
		fRawHeader << fName << ": " << fValue;
		fRawHeaderValid = true;
	}
	return fRawHeader.String();
}


bool
BHttpHeader::NameIs(const char* name) const
{
	return fName == BString(name).Trim().CapitalizeEachWord();
}


BHttpHeader&
BHttpHeader::operator=(const BHttpHeader& other)
{
	fName = other.fName;
	fValue = other.fValue;
	fRawHeaderValid = false;
	return *this;
}


// #pragma mark - BHttpHeaders


BHttpHeaders::BHttpHeaders()
{
}


BHttpHeaders::BHttpHeaders(const BHttpHeaders& other)
	:
	fHeaders(other.fHeaders)
{
}


BHttpHeaders::~BHttpHeaders()
{
}


const char*
BHttpHeaders::HeaderValue(const char* name) const
{
	int32 index = HasHeader(name);
	if (index < 0)
		return NULL;
	return fHeaders[(size_t)index].Value();
}


BHttpHeader&
BHttpHeaders::HeaderAt(int32 index) const
{
	return fHeaders[(size_t)index];
}


int32
BHttpHeaders::CountHeaders() const
{
	return (int32)fHeaders.size();
}


int32
BHttpHeaders::HasHeader(const char* name) const
{
	for (int32 i = 0; i < CountHeaders(); i++) {
		if (fHeaders[(size_t)i].NameIs(name))
			return i;
	}
	return -1;
}


bool
BHttpHeaders::AddHeader(const char* line)
{
	BHttpHeader header;
	if (!header.SetHeader(line))
		return false;
	fHeaders.push_back(header);
	return true;
}


bool
BHttpHeaders::AddHeader(const char* name, const char* value)
{
	if (name == NULL || name[0] == '\0')
		return false;
	fHeaders.push_back(BHttpHeader(name, value));
	return true;
}


bool
BHttpHeaders::AddHeader(const char* name, int32 value)
{
	BString text;
	text << value;
	return AddHeader(name, text.String());
}


void
BHttpHeaders::Clear()
{
	fHeaders.clear();
}


BHttpHeaders&
BHttpHeaders::operator=(const BHttpHeaders& other)
{
	if (this != &other)
		fHeaders = other.fHeaders;
	return *this;
}


BHttpHeader&
BHttpHeaders::operator[](int32 index) const
{
	return HeaderAt(index);
}


const char*
BHttpHeaders::operator[](const char* name) const
{
	return HeaderValue(name);
}


// #pragma mark - BHttpResult


BHttpResult::BHttpResult(const BUrl& url)
	:
	fUrl(url),
	fStatusCode(0)
{
}


BHttpResult::BHttpResult(const BHttpResult& other)
	:
	fUrl(other.fUrl),
	fHeaders(other.fHeaders),
	fStatusCode(other.fStatusCode),
	fStatusString(other.fStatusString)
{
}


BHttpResult::~BHttpResult()
{
}


void
BHttpResult::SetUrl(const BUrl& url)
{
	fUrl = url;
}


const BUrl&
BHttpResult::Url() const
{
	return fUrl;
}


BString
BHttpResult::ContentType() const
{
	return fHeaders["Content-Type"];
}


off_t
BHttpResult::Length() const
{
	const char* length = fHeaders["Content-Length"];
	if (length == NULL || length[0] == '-' || length[0] == '+')
		return 0;

	errno = 0;
	char* end = NULL;
	unsigned long long value = strtoull(length, &end, 10);
	if (errno != 0 || end == length || *end != '\0')
		return 0;
	return (off_t)value;
}


const BHttpHeaders&
BHttpResult::Headers() const
{
	return fHeaders;
}


const BString&
BHttpResult::StatusText() const
{
	return fStatusString;
}


int32
BHttpResult::StatusCode() const
{
	return fStatusCode;
}


bool
BHttpResult::HasHeaders() const
{
	return fHeaders.CountHeaders() > 0;
}


BHttpResult&
BHttpResult::operator=(const BHttpResult& other)
{
	if (this != &other) {
		fUrl = other.fUrl;
		fHeaders = other.fHeaders;
		fStatusCode = other.fStatusCode;
		fStatusString = other.fStatusString;
	}
	return *this;
}


// #pragma mark - BUrlRequest


BUrlRequest::BUrlRequest(const BUrl& url, BDataIO* output,
	BUrlProtocolListener* listener, BUrlContext* context,
	const char* threadName, const char* protocolName)
	:
	fUrl(url),
	fContext(context),
	fListener(listener),
	fOutput(output),
	fQuit(false),
	fRunning(false),
	fThreadStatus(B_OK),
	fThreadId(-1),
	fThreadName(threadName != NULL ? threadName : "url request"),
	fProtocol(protocolName != NULL ? protocolName : "")
{
}


BUrlRequest::~BUrlRequest()
{
	if (fThreadId < B_OK || SameThread(fThreadId))
		return;

	fQuit.store(true);
	status_t status;
	wait_for_thread(fThreadId, &status);
}


thread_id
BUrlRequest::Run()
{
	if (fRunning.load())
		return fThreadId;

	fQuit.store(false);
	fThreadStatus = B_OK;
	fThreadId = spawn_thread(_ThreadEntry, fThreadName.String(),
		B_NORMAL_PRIORITY, this);
	if (fThreadId < B_OK)
		return fThreadId;

	fRunning.store(true);
	status_t error = resume_thread(fThreadId);
	if (error < B_OK) {
		fRunning.store(false);
		kill_thread(fThreadId);
		return error;
	}
	return fThreadId;
}


status_t
BUrlRequest::Stop()
{
	if (!fRunning.load())
		return B_ERROR;

	fQuit.store(true);
	if (SameThread(fThreadId))
		return B_OK;

	status_t status = B_OK;
	status_t wait = wait_for_thread(fThreadId, &status);
	if (wait != B_OK)
		return wait;
	return status;
}


status_t
BUrlRequest::SetUrl(const BUrl& url)
{
	if (IsRunning())
		return B_ERROR;
	fUrl = url;
	return B_OK;
}


status_t
BUrlRequest::SetContext(BUrlContext* context)
{
	if (IsRunning())
		return B_ERROR;
	fContext.SetTo(context);
	return B_OK;
}


status_t
BUrlRequest::SetListener(BUrlProtocolListener* listener)
{
	if (IsRunning())
		return B_ERROR;
	fListener = listener;
	return B_OK;
}


status_t
BUrlRequest::SetOutput(BDataIO* output)
{
	if (IsRunning())
		return B_ERROR;
	fOutput = output;
	return B_OK;
}


const BUrl&
BUrlRequest::Url() const
{
	return fUrl;
}


BUrlContext*
BUrlRequest::Context() const
{
	return fContext.Get();
}


BUrlProtocolListener*
BUrlRequest::Listener() const
{
	return fListener;
}


const BString&
BUrlRequest::Protocol() const
{
	return fProtocol;
}


BDataIO*
BUrlRequest::Output() const
{
	return fOutput;
}


bool
BUrlRequest::IsRunning() const
{
	return fRunning.load();
}


status_t
BUrlRequest::Status() const
{
	return fThreadStatus.load();
}


status_t
BUrlRequest::_ThreadEntry(void* arg)
{
	BUrlRequest* request = static_cast<BUrlRequest*>(arg);
	request->fThreadStatus = B_BUSY;
	request->_ProtocolSetup();
	status_t status = request->_ProtocolLoop();
	request->fThreadStatus = status;
	request->fRunning.store(false);
	if (request->fListener != NULL)
		request->fListener->RequestCompleted(request, status == B_OK);
	return B_OK;
}


void
BUrlRequest::_EmitDebug(BUrlProtocolDebugMessage type, const char* format, ...)
{
	if (fListener == NULL || format == NULL)
		return;

	va_list arguments;
	va_start(arguments, format);
	char text[1024];
	vsnprintf(text, sizeof(text), format, arguments);
	va_end(arguments);
	fListener->DebugMessage(this, type, text);
}


// #pragma mark - BHttpRequest


namespace BPrivate {
namespace Network {

struct HttpCurlHooks {
	static size_t Write(char* data, size_t size, size_t nmemb, void* user)
	{
		return static_cast<BHttpRequest*>(user)->_WriteBody(data, size * nmemb);
	}

	static size_t Header(char* data, size_t size, size_t nmemb, void* user)
	{
		size_t length = size * nmemb;
		static_cast<BHttpRequest*>(user)->_ApplyHeaderLine(data, length);
		return length;
	}

	static int Progress(void* user, curl_off_t downTotal, curl_off_t downNow,
		curl_off_t upTotal, curl_off_t upNow)
	{
		return static_cast<BHttpRequest*>(user)->_Progress((int64)downTotal,
			(int64)downNow, (int64)upTotal, (int64)upNow);
	}
};

}
}


BHttpRequest::BHttpRequest(const BUrl& url, BDataIO* output, bool,
	const char* protocolName, BUrlProtocolListener* listener,
	BUrlContext* context)
	:
	BUrlRequest(url, output, listener, context, "url request", protocolName),
	fMethod(B_HTTP_GET),
	fMaxRedirs(8),
	fUserAgent("Renku"),
	fInput(NULL),
	fInputSize(-1),
	fRangeStart(-1),
	fRangeEnd(-1),
	fTimeout(0),
	fBytesSent(0),
	fFollowLocation(true),
	fDiscardData(false),
	fDisableListener(false),
	fAutoReferrer(true),
	fStopOnError(false),
	fHeadersSent(false),
	fResult(url)
{
}


BHttpRequest::~BHttpRequest()
{
	Stop();
	delete fInput;
	fInput = NULL;
}


void
BHttpRequest::SetMethod(const char* const method)
{
	fMethod.SetTo(method != NULL ? method : B_HTTP_GET);
}


void
BHttpRequest::SetFollowLocation(bool follow)
{
	fFollowLocation = follow;
}


void
BHttpRequest::SetMaxRedirections(int8 maxRedirections)
{
	fMaxRedirs = maxRedirections;
}


void
BHttpRequest::SetReferrer(const BString& referrer)
{
	fReferrer = referrer;
}


void
BHttpRequest::SetUserAgent(const BString& agent)
{
	fUserAgent = agent;
}


void
BHttpRequest::SetDiscardData(bool discard)
{
	fDiscardData = discard;
}


void
BHttpRequest::SetDisableListener(bool disable)
{
	fDisableListener = disable;
}


void
BHttpRequest::SetAutoReferrer(bool enable)
{
	fAutoReferrer = enable;
}


void
BHttpRequest::SetStopOnError(bool stop)
{
	fStopOnError = stop;
}


void
BHttpRequest::SetUserName(const BString& name)
{
	fUserName = name;
}


void
BHttpRequest::SetPassword(const BString& password)
{
	fPassword = password;
}


void
BHttpRequest::SetRangeStart(off_t position)
{
	fRangeStart = position;
}


void
BHttpRequest::SetRangeEnd(off_t position)
{
	fRangeEnd = position;
}


void
BHttpRequest::SetTimeout(bigtime_t timeout)
{
	fTimeout = timeout;
}


void
BHttpRequest::SetHeaders(const BHttpHeaders& headers)
{
	fOptHeaders = headers;
}


void
BHttpRequest::AdoptHeaders(BHttpHeaders* const headers)
{
	if (headers == NULL)
		return;
	fOptHeaders = *headers;
	delete headers;
}


void
BHttpRequest::AdoptInputData(BDataIO* const data, const ssize_t size)
{
	delete fInput;
	fInput = data;
	fInputSize = size;
}


status_t
BHttpRequest::Stop()
{
	return BUrlRequest::Stop();
}


const BUrlResult&
BHttpRequest::Result() const
{
	return fResult;
}


bool
BHttpRequest::IsInformationalStatusCode(int16 code)
{
	return code >= B_HTTP_STATUS__INFORMATIONAL_BASE
		&& code < B_HTTP_STATUS__INFORMATIONAL_END;
}


bool
BHttpRequest::IsSuccessStatusCode(int16 code)
{
	return code >= B_HTTP_STATUS__SUCCESS_BASE
		&& code < B_HTTP_STATUS__SUCCESS_END;
}


bool
BHttpRequest::IsRedirectionStatusCode(int16 code)
{
	return code >= B_HTTP_STATUS__REDIRECTION_BASE
		&& code < B_HTTP_STATUS__REDIRECTION_END;
}


bool
BHttpRequest::IsClientErrorStatusCode(int16 code)
{
	return code >= B_HTTP_STATUS__CLIENT_ERROR_BASE
		&& code < B_HTTP_STATUS__CLIENT_ERROR_END;
}


bool
BHttpRequest::IsServerErrorStatusCode(int16 code)
{
	return code >= B_HTTP_STATUS__SERVER_ERROR_BASE
		&& code < B_HTTP_STATUS__SERVER_ERROR_END;
}


int16
BHttpRequest::StatusCodeClass(int16 code)
{
	if (IsInformationalStatusCode(code))
		return B_HTTP_STATUS_CLASS_INFORMATIONAL;
	if (IsSuccessStatusCode(code))
		return B_HTTP_STATUS_CLASS_SUCCESS;
	if (IsRedirectionStatusCode(code))
		return B_HTTP_STATUS_CLASS_REDIRECTION;
	if (IsClientErrorStatusCode(code))
		return B_HTTP_STATUS_CLASS_CLIENT_ERROR;
	if (IsServerErrorStatusCode(code))
		return B_HTTP_STATUS_CLASS_SERVER_ERROR;
	return B_HTTP_STATUS_CLASS_INVALID;
}


status_t
BHttpRequest::_ReadInput(std::vector<char>& body)
{
	if (fInput == NULL || fInputSize == 0)
		return B_OK;

	if (fInputSize > 0) {
		body.resize((size_t)fInputSize);
		size_t got = 0;
		while (got < body.size()) {
			if (fQuit.load())
				return B_INTERRUPTED;
			ssize_t n = fInput->Read(body.data() + got, body.size() - got);
			if (n < 0)
				return B_ERROR;
			if (n == 0)
				break;
			got += (size_t)n;
		}
		body.resize(got);
		return B_OK;
	}

	char buffer[8192];
	for (;;) {
		if (fQuit.load())
			return B_INTERRUPTED;
		ssize_t n = fInput->Read(buffer, sizeof(buffer));
		if (n < 0)
			return B_ERROR;
		if (n == 0)
			break;
		body.insert(body.end(), buffer, buffer + n);
	}
	return B_OK;
}


void
BHttpRequest::_ApplyHeaderLine(const char* data, size_t length)
{
	while (length > 0
		&& (data[length - 1] == '\n' || data[length - 1] == '\r'))
		length--;

	if (length == 0) {
		if (!fHeadersSent && fListener != NULL && !fDisableListener)
			fListener->HeadersReceived(this);
		fHeadersSent = true;
		return;
	}

	BString line(data, (int32)length);
	if (strncmp(line.String(), "HTTP/", 5) == 0) {
		fResult.fHeaders.Clear();
		fHeadersSent = false;
		fResult.fStatusCode = 0;
		fResult.fStatusString.Truncate(0);
		const char* space = strchr(line.String(), ' ');
		if (space != NULL) {
			fResult.fStatusCode = atoi(space + 1);
			const char* text = strchr(space + 1, ' ');
			if (text != NULL)
				fResult.fStatusString.SetTo(text + 1);
		}
		return;
	}

	fResult.fHeaders.AddHeader(line.String());
}


size_t
BHttpRequest::_WriteBody(const char* data, size_t length)
{
	if (fQuit.load())
		return 0;
	if (fDiscardData || fOutput == NULL)
		return length;

	ssize_t wrote = fOutput->Write(data, length);
	if (wrote < 0 || (size_t)wrote != length)
		return 0;
	return length;
}


int
BHttpRequest::_Progress(int64 downTotal, int64 downNow, int64 upTotal,
	int64 upNow)
{
	if (fQuit.load())
		return 1;
	if (fListener == NULL || fDisableListener)
		return 0;

	fListener->DownloadProgress(this, (off_t)downNow, (off_t)downTotal);
	fListener->UploadProgress(this, (off_t)upNow, (off_t)upTotal);
	if (upNow > fBytesSent) {
		fListener->BytesWritten(this, (size_t)(upNow - fBytesSent));
		fBytesSent = (off_t)upNow;
	}
	return 0;
}


status_t
BHttpRequest::_ProtocolLoop()
{
	EnsureCurl();
	fHeadersSent = false;
	fBytesSent = 0;
	fResult = BHttpResult(fUrl);

	std::vector<char> body;
	if (fMethod.ICompare(B_HTTP_HEAD) != 0) {
		status_t read = _ReadInput(body);
		if (read != B_OK)
			return read;
	}

	CURL* easy = curl_easy_init();
	if (easy == NULL)
		return B_NO_MEMORY;
	CURLM* multi = curl_multi_init();
	if (multi == NULL) {
		curl_easy_cleanup(easy);
		return B_NO_MEMORY;
	}

	curl_slist* headerList = NULL;
	for (int32 i = 0; i < fOptHeaders.CountHeaders(); i++)
		headerList = curl_slist_append(headerList, fOptHeaders[i].Header());

	char error[CURL_ERROR_SIZE];
	error[0] = '\0';
	curl_easy_setopt(easy, CURLOPT_ERRORBUFFER, error);
	curl_easy_setopt(easy, CURLOPT_NOSIGNAL, 1L);
	curl_easy_setopt(easy, CURLOPT_URL, fUrl.UrlString().String());
	curl_easy_setopt(easy, CURLOPT_FOLLOWLOCATION, fFollowLocation ? 1L : 0L);
	curl_easy_setopt(easy, CURLOPT_MAXREDIRS, (long)fMaxRedirs);
	curl_easy_setopt(easy, CURLOPT_AUTOREFERER, fAutoReferrer ? 1L : 0L);
	curl_easy_setopt(easy, CURLOPT_USERAGENT, fUserAgent.String());
	curl_easy_setopt(easy, CURLOPT_FAILONERROR, fStopOnError ? 1L : 0L);
	curl_easy_setopt(easy, CURLOPT_WRITEFUNCTION, &HttpCurlHooks::Write);
	curl_easy_setopt(easy, CURLOPT_WRITEDATA, this);
	curl_easy_setopt(easy, CURLOPT_HEADERFUNCTION, &HttpCurlHooks::Header);
	curl_easy_setopt(easy, CURLOPT_HEADERDATA, this);
	curl_easy_setopt(easy, CURLOPT_XFERINFOFUNCTION, &HttpCurlHooks::Progress);
	curl_easy_setopt(easy, CURLOPT_XFERINFODATA, this);
	curl_easy_setopt(easy, CURLOPT_NOPROGRESS, 0L);

	if (fReferrer.Length() > 0)
		curl_easy_setopt(easy, CURLOPT_REFERER, fReferrer.String());
	if (headerList != NULL)
		curl_easy_setopt(easy, CURLOPT_HTTPHEADER, headerList);
	if (fMethod.ICompare(B_HTTP_HEAD) == 0)
		curl_easy_setopt(easy, CURLOPT_NOBODY, 1L);
	if (fTimeout > 0) {
		long milliseconds = (long)((fTimeout + 999) / 1000);
		if (milliseconds < 1)
			milliseconds = 1;
		curl_easy_setopt(easy, CURLOPT_TIMEOUT_MS, milliseconds);
	}

	if (fRangeStart >= 0 || fRangeEnd >= 0) {
		BString range;
		if (fRangeStart >= 0 && fRangeEnd >= 0) {
			range.SetToFormat("%lld-%lld", (long long)fRangeStart,
				(long long)fRangeEnd);
		} else if (fRangeStart >= 0) {
			range.SetToFormat("%lld-", (long long)fRangeStart);
		} else {
			range.SetToFormat("-%lld", (long long)fRangeEnd);
		}
		curl_easy_setopt(easy, CURLOPT_RANGE, range.String());
	}

	BString user = fUserName;
	BString password = fPassword;
	BHttpAuthenticationMethod authMethod = B_HTTP_AUTHENTICATION_BASIC;
	if (user.Length() == 0 && fContext.IsSet()) {
		BHttpAuthentication& auth = fContext->GetAuthentication(fUrl);
		user = auth.UserName();
		password = auth.Password();
		authMethod = auth.Method();
	}
	if (user.Length() > 0 && authMethod != B_HTTP_AUTHENTICATION_NONE
		&& authMethod != B_HTTP_AUTHENTICATION_BEARER) {
		long curlAuth = CURLAUTH_BASIC;
		if (authMethod == B_HTTP_AUTHENTICATION_DIGEST
			|| authMethod == B_HTTP_AUTHENTICATION_IE_DIGEST)
			curlAuth = CURLAUTH_DIGEST;
		curl_easy_setopt(easy, CURLOPT_HTTPAUTH, curlAuth);
		curl_easy_setopt(easy, CURLOPT_USERNAME, user.String());
		curl_easy_setopt(easy, CURLOPT_PASSWORD, password.String());
	}

	bool sendBody = !body.empty() || fMethod.ICompare(B_HTTP_POST) == 0
		|| fMethod.ICompare(B_HTTP_PUT) == 0;
	if (sendBody && fMethod.ICompare(B_HTTP_HEAD) != 0) {
		curl_easy_setopt(easy, CURLOPT_POSTFIELDS,
			body.empty() ? "" : body.data());
		curl_easy_setopt(easy, CURLOPT_POSTFIELDSIZE_LARGE,
			(curl_off_t)body.size());
	}
	if (fMethod.ICompare(B_HTTP_GET) != 0)
		curl_easy_setopt(easy, CURLOPT_CUSTOMREQUEST, fMethod.String());

	if (fContext.IsSet() && fContext->UseProxy()) {
		BString proxy;
		proxy.SetToFormat("%s:%u", fContext->GetProxyHost().String(),
			(unsigned)fContext->GetProxyPort());
		curl_easy_setopt(easy, CURLOPT_PROXY, proxy.String());
	}

	if (fListener != NULL && !fDisableListener) {
		fListener->ConnectionOpened(this);
		fListener->ResponseStarted(this);
	}

	curl_multi_add_handle(multi, easy);
	int still = 1;
	CURLMcode multiError = CURLM_OK;
	while (still != 0 && multiError == CURLM_OK) {
		if (fQuit.load())
			break;
		multiError = curl_multi_perform(multi, &still);
		if (still != 0 && multiError == CURLM_OK)
			curl_multi_wait(multi, NULL, 0, 100, NULL);
	}

	CURLcode code = CURLE_OK;
	if (fQuit.load()) {
		code = CURLE_ABORTED_BY_CALLBACK;
	} else if (multiError != CURLM_OK) {
		code = CURLE_FAILED_INIT;
	} else {
		int remaining = 0;
		while (CURLMsg* message = curl_multi_info_read(multi, &remaining)) {
			if (message->msg == CURLMSG_DONE && message->easy_handle == easy)
				code = message->data.result;
		}
	}

	long statusCode = 0;
	if (curl_easy_getinfo(easy, CURLINFO_RESPONSE_CODE, &statusCode) == CURLE_OK
		&& statusCode > 0)
		fResult.fStatusCode = (int32)statusCode;

	char* effective = NULL;
	if (curl_easy_getinfo(easy, CURLINFO_EFFECTIVE_URL, &effective) == CURLE_OK
		&& effective != NULL && effective[0] != '\0')
		fResult.fUrl.SetUrlString(BString(effective), false);

	if (!fHeadersSent && fResult.HasHeaders() && fListener != NULL
		&& !fDisableListener)
		fListener->HeadersReceived(this);

	char* ip = NULL;
	if (fListener != NULL && !fDisableListener
		&& curl_easy_getinfo(easy, CURLINFO_PRIMARY_IP, &ip) == CURLE_OK
		&& ip != NULL && ip[0] != '\0')
		fListener->HostnameResolved(this, ip);

	curl_multi_remove_handle(multi, easy);
	curl_slist_free_all(headerList);
	curl_multi_cleanup(multi);
	curl_easy_cleanup(easy);

	if (fQuit.load() || code == CURLE_ABORTED_BY_CALLBACK)
		return B_INTERRUPTED;
	if (code == CURLE_OPERATION_TIMEDOUT)
		return B_TIMED_OUT;
	if (code != CURLE_OK) {
		const char* text = error[0] != '\0' ? error : curl_easy_strerror(code);
		_EmitDebug(B_URL_PROTOCOL_DEBUG_ERROR, "%s", text);
		return B_ERROR;
	}
	if (fResult.StatusCode() >= 400)
		return B_ERROR;
	return B_OK;
}


// #pragma mark - file request


namespace {

class FileRequest : public BUrlRequest {
public:
								FileRequest(const BUrl& url, BDataIO* output,
									BUrlProtocolListener* listener,
									BUrlContext* context);
	virtual						~FileRequest();
	virtual	const BUrlResult&	Result() const;

protected:
	virtual	status_t			_ProtocolLoop();

private:
			BUrlResult			fResult;
};


FileRequest::FileRequest(const BUrl& url, BDataIO* output,
	BUrlProtocolListener* listener, BUrlContext* context)
	:
	BUrlRequest(url, output, listener, context, "file request", "file")
{
}


FileRequest::~FileRequest()
{
	Stop();
}


const BUrlResult&
FileRequest::Result() const
{
	return fResult;
}


status_t
FileRequest::_ProtocolLoop()
{
	BString path(fUrl.Path());
	if (path.FindFirst('%') >= 0)
		path = BUrl::UrlDecode(path);
	if (path.Length() == 0 || path.ByteAt(0) != '/')
		return B_BAD_VALUE;

	if (fListener != NULL)
		fListener->ResponseStarted(this);

	int fd = open(path.String(), O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	off_t total = 0;
	struct stat info;
	if (fstat(fd, &info) == 0 && S_ISREG(info.st_mode))
		total = info.st_size;
	fResult.SetLength(total);

	char buffer[8192];
	off_t got = 0;
	status_t result = B_OK;
	while (!fQuit.load()) {
		ssize_t n = read(fd, buffer, sizeof(buffer));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			result = B_FROM_POSIX_ERROR(errno);
			break;
		}
		if (n == 0)
			break;
		if (fOutput != NULL) {
			ssize_t wrote = fOutput->Write(buffer, (size_t)n);
			if (wrote < 0 || wrote != n) {
				result = B_ERROR;
				break;
			}
		}
		got += n;
		if (fListener != NULL)
			fListener->DownloadProgress(this, got, total);
	}
	close(fd);
	fResult.SetLength(got);
	if (fQuit.load())
		return B_INTERRUPTED;
	return result;
}

} // namespace


// #pragma mark - roster


BUrlRequest*
BUrlProtocolRoster::MakeRequest(const BUrl& url, BDataIO* output,
	BUrlProtocolListener* listener, BUrlContext* context)
{
	if (url.Protocol().ICompare("http") == 0) {
		return new(std::nothrow) BHttpRequest(url, output, false, "HTTP",
			listener, context);
	}
	if (url.Protocol().ICompare("https") == 0) {
		return new(std::nothrow) BHttpRequest(url, output, true, "HTTPS",
			listener, context);
	}
	if (url.Protocol().ICompare("file") == 0) {
		return new(std::nothrow) FileRequest(url, output, listener, context);
	}
	return NULL;
}
