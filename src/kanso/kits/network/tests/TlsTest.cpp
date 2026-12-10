#include <string>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include <SecureSocket.h>
#include <NetworkAddress.h>

#include <gtest/gtest.h>


TEST(NET_Tls, ConnectsToLocalServer)
{
	if (access("/usr/bin/openssl", X_OK) != 0)
		GTEST_SKIP() << "openssl binary is missing";

	char directory[] = "/tmp/kanso-tls-XXXXXX";
	ASSERT_NE(mkdtemp(directory), nullptr);
	std::string cert = std::string(directory) + "/cert.pem";
	std::string key = std::string(directory) + "/key.pem";

	pid_t generated = fork();
	ASSERT_GE(generated, 0);
	if (generated == 0) {
		execl("/usr/bin/openssl", "openssl", "req", "-x509", "-newkey",
			"rsa:2048", "-nodes", "-subj", "/CN=127.0.0.1",
			"-addext", "subjectAltName=IP:127.0.0.1",
			"-keyout", key.c_str(), "-out", cert.c_str(), "-days", "1",
			(char*)NULL);
		_exit(127);
	}
	int status = 0;
	ASSERT_EQ(waitpid(generated, &status, 0), generated);
	ASSERT_TRUE(WIFEXITED(status) && WEXITSTATUS(status) == 0);

	int probe = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
	ASSERT_GE(probe, 0);
	sockaddr_in bound;
	memset(&bound, 0, sizeof(bound));
	bound.sin_family = AF_INET;
	bound.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	bound.sin_port = 0;
	ASSERT_EQ(bind(probe, (sockaddr*)&bound, sizeof(bound)), 0);
	socklen_t length = sizeof(bound);
	ASSERT_EQ(getsockname(probe, (sockaddr*)&bound, &length), 0);
	int port = ntohs(bound.sin_port);
	close(probe);

	char portText[16];
	snprintf(portText, sizeof(portText), "127.0.0.1:%d", port);
	pid_t server = fork();
	ASSERT_GE(server, 0);
	if (server == 0) {
		execl("/usr/bin/openssl", "openssl", "s_server", "-accept", portText,
			"-cert", cert.c_str(), "-key", key.c_str(), "-www", "-naccept",
			"1", (char*)NULL);
		_exit(127);
	}

	ASSERT_EQ(setenv("SSL_CERT_FILE", cert.c_str(), 1), 0);
	bool connected = false;
	for (int attempt = 0; attempt < 50 && !connected; attempt++) {
		usleep(50 * 1000);
		BNetworkAddress peer;
		peer.SetTo(htonl(INADDR_LOOPBACK), port);
		BSecureSocket socket;
		status_t result = socket.Connect(peer, 2 * 1000000LL);
		if (result == B_OK) {
			const char* request = "GET / HTTP/1.0\r\n\r\n";
			ssize_t wrote = socket.Write(request, strlen(request));
			EXPECT_GT(wrote, 0);
			char buffer[64];
			ssize_t read = socket.Read(buffer, sizeof(buffer));
			EXPECT_GT(read, 0);
			connected = true;
			socket.Disconnect();
		}
	}
	EXPECT_TRUE(connected);

	kill(server, SIGTERM);
	waitpid(server, &status, 0);
	unlink(cert.c_str());
	unlink(key.c_str());
	rmdir(directory);
}
