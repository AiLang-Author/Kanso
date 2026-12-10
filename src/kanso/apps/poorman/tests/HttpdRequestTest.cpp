#include "libhttpd/libhttpd.h"

#include <GraphicsDefs.h>

#include <gtest/gtest.h>

#include <cstring>
#include <pthread.h>


static pthread_rwlock_t gWebDirLock = PTHREAD_RWLOCK_INITIALIZER;
static pthread_rwlock_t gIndexNameLock = PTHREAD_RWLOCK_INITIALIZER;

extern "C" pthread_rwlock_t*
get_web_dir_lock()
{
	return &gWebDirLock;
}

extern "C" pthread_rwlock_t*
get_index_name_lock()
{
	return &gIndexNameLock;
}


extern "C" void
poorman_log(const char* msg, bool needTimeHeader, httpd_sockaddr* addr,
	rgb_color color)
{
	(void)msg;
	(void)needTimeHeader;
	(void)addr;
	(void)color;
}

extern const rgb_color BLACK = {0, 0, 0, 255};
extern const rgb_color RED = {255, 0, 0, 255};


namespace {

void
init_conn(httpd_conn* hc, httpd_server* hs)
{
	std::memset(hc, 0, sizeof(*hc));
	hc->hs = hs;
	hc->conn_fd = -1;
	httpd_realloc_str(&hc->read_buf, &hc->read_size, 500);
	httpd_realloc_str(&hc->decodedurl, &hc->maxdecodedurl, 1);
	httpd_realloc_str(&hc->origfilename, &hc->maxorigfilename, 1);
	httpd_realloc_str(&hc->expnfilename, &hc->maxexpnfilename, 0);
	httpd_realloc_str(&hc->encodings, &hc->maxencodings, 0);
	httpd_realloc_str(&hc->pathinfo, &hc->maxpathinfo, 0);
	httpd_realloc_str(&hc->query, &hc->maxquery, 0);
	httpd_realloc_str(&hc->accept, &hc->maxaccept, 0);
	httpd_realloc_str(&hc->accepte, &hc->maxaccepte, 0);
	httpd_realloc_str(&hc->reqhost, &hc->maxreqhost, 0);
	httpd_realloc_str(&hc->hostdir, &hc->maxhostdir, 0);
	httpd_realloc_str(&hc->remoteuser, &hc->maxremoteuser, 0);
	httpd_realloc_str(&hc->response, &hc->maxresponse, 0);
	hc->initialized = 1;
	hc->method = METHOD_UNKNOWN;
	hc->status = 0;
	hc->if_modified_since = (time_t)-1;
	hc->range_if = (time_t)-1;
	hc->contentlength = (size_t)-1;
	hc->mime_flag = 1;
	hc->one_one = 0;
	hc->last_byte_index = -1;
	hc->checked_state = CHST_FIRSTWORD;
	hc->protocol = const_cast<char*>("UNKNOWN");
	hc->encodedurl = const_cast<char*>("");
	hc->referrer = const_cast<char*>("");
	hc->useragent = const_cast<char*>("");
	hc->acceptl = const_cast<char*>("");
	hc->cookie = const_cast<char*>("");
	hc->contenttype = const_cast<char*>("");
	hc->hdrhost = const_cast<char*>("");
	hc->authorization = const_cast<char*>("");
	hc->type = const_cast<char*>("");
}

void
feed(httpd_conn* hc, const char* request)
{
	size_t length = std::strlen(request);
	httpd_realloc_str(&hc->read_buf, &hc->read_size, length + 1);
	std::memcpy(hc->read_buf, request, length);
	hc->read_buf[length] = '\0';
	hc->read_idx = length;
	hc->checked_idx = 0;
	hc->checked_state = CHST_FIRSTWORD;
}

}  // namespace


TEST(APPS2_PoorMan, GotRequestNeedsABlankLine)
{
	httpd_server hs;
	std::memset(&hs, 0, sizeof(hs));
	hs.cwd = const_cast<char*>(".");
	httpd_conn hc;
	init_conn(&hc, &hs);

	feed(&hc, "GET /hello.txt HTTP/1.0\r\nHost: localhost\r\n");
	EXPECT_EQ(httpd_got_request(&hc), GR_NO_REQUEST);

	feed(&hc, "GET /hello.txt HTTP/1.0\r\nHost: localhost\r\n\r\n");
	EXPECT_EQ(httpd_got_request(&hc), GR_GOT_REQUEST);

	feed(&hc, "GET /hello.txt HTTP/1.0 oops\r\n");
	EXPECT_EQ(httpd_got_request(&hc), GR_BAD_REQUEST);

	httpd_destroy_conn(&hc);
}


TEST(APPS2_PoorMan, ParseRequestReadsMethodAndUrl)
{
	httpd_server hs;
	std::memset(&hs, 0, sizeof(hs));
	hs.cwd = const_cast<char*>(".");
	hs.vhost = 0;
	hs.no_symlink_check = 1;

	httpd_conn hc;
	init_conn(&hc, &hs);
	feed(&hc, "GET /hello.txt HTTP/1.0\r\nHost: localhost\r\n\r\n");
	ASSERT_EQ(httpd_got_request(&hc), GR_GOT_REQUEST);
	EXPECT_EQ(httpd_parse_request(&hc), 0);
	EXPECT_EQ(hc.method, METHOD_GET);
	EXPECT_STREQ(hc.decodedurl, "/hello.txt");
	EXPECT_STREQ(hc.origfilename, "hello.txt");

	httpd_destroy_conn(&hc);
}
