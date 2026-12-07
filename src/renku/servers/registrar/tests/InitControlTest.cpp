#include "InitControl.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <thread>

#include <sys/socket.h>

#include <gtest/gtest.h>

namespace {

class FakeInit {
public:
	FakeInit()
		:
		fListen(-1),
		fStop(false)
	{
	}

	~FakeInit()
	{
		Stop();
	}

	bool Start()
	{
		fListen = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
		if (fListen < 0)
			return false;
		struct sockaddr_un address;
		socklen_t length = renku_init_control_address(&address);
		if (bind(fListen, (struct sockaddr*)&address, length) < 0) {
			close(fListen);
			fListen = -1;
			return false;
		}
		if (listen(fListen, 2) < 0) {
			close(fListen);
			fListen = -1;
			return false;
		}
		fThread = std::thread(&FakeInit::Loop, this);
		return true;
	}

	void Stop()
	{
		fStop = true;
		if (fListen >= 0) {
			shutdown(fListen, SHUT_RDWR);
			close(fListen);
			fListen = -1;
		}
		if (fThread.joinable())
			fThread.join();
	}

	const std::string& Request(int index) const
	{
		return fRequests[index];
	}

private:
	void Loop()
	{
		for (int n = 0; n < 2 && !fStop; n++) {
			int client = accept(fListen, NULL, NULL);
			if (client < 0)
				return;
			char buffer[64];
			size_t got = 0;
			while (got + 1 < sizeof(buffer)) {
				ssize_t readBytes = recv(client, buffer + got,
					sizeof(buffer) - 1 - got, 0);
				if (readBytes <= 0)
					break;
				got += (size_t)readBytes;
				buffer[got] = '\0';
				if (memchr(buffer, '\n', got) != NULL)
					break;
			}
			buffer[got] = '\0';
			fRequests[n] = buffer;
			const char* reply = n == 0 ? "OK\n" : "ERR denied\n";
			ssize_t wrote = send(client, reply, strlen(reply), MSG_NOSIGNAL);
			(void)wrote;
			close(client);
		}
	}

	int fListen;
	bool fStop;
	std::thread fThread;
	std::string fRequests[2];
};

}  // namespace


TEST(SRV_Init, MissingSocketIsAnError)
{
	char error[128];
	strcpy(error, "stale");
	status_t status = renku_ask_init(false, error, sizeof(error));
	EXPECT_NE(status, B_OK);
	EXPECT_LT(status, 0);
}


TEST(SRV_Init, OkAndErr)
{
	FakeInit server;
	ASSERT_TRUE(server.Start());

	char error[128];
	memset(error, 0, sizeof(error));
	status_t status = renku_ask_init(true, error, sizeof(error));
	EXPECT_EQ(status, B_OK);
	EXPECT_STREQ(error, "");
	EXPECT_EQ(server.Request(0), "REBOOT\n");

	memset(error, 0, sizeof(error));
	status = renku_ask_init(false, error, sizeof(error));
	EXPECT_NE(status, B_OK);
	EXPECT_NE(strstr(error, "denied"), nullptr);

	server.Stop();
}
