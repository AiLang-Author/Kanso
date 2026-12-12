#include "Accounts.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
#include <vector>


namespace {

const char* kDefaultBin = "/usr/lib/kanso/kanso-accounts";


void
Wipe(std::string* text)
{
	if (text == nullptr || text->empty()) {
		if (text != nullptr)
			text->clear();
		return;
	}
	volatile char* bytes = &(*text)[0];
	size_t n = text->size();
	for (size_t i = 0; i < n; i++)
		bytes[i] = 0;
	text->clear();
}


struct RawReply {
	bool						ok;
	std::vector<std::string>	lines;
};


RawReply
Call(std::string body)
{
	RawReply reply;
	reply.ok = false;

	const char* path = getenv("KANSO_ACCOUNTS_BIN");
	if (path == nullptr || path[0] == '\0')
		path = kDefaultBin;

	int inPipe[2];
	int outPipe[2];
	if (pipe(inPipe) != 0) {
		Wipe(&body);
		return reply;
	}
	if (pipe(outPipe) != 0) {
		close(inPipe[0]);
		close(inPipe[1]);
		Wipe(&body);
		return reply;
	}

	pid_t pid = fork();
	if (pid < 0) {
		close(inPipe[0]);
		close(inPipe[1]);
		close(outPipe[0]);
		close(outPipe[1]);
		Wipe(&body);
		return reply;
	}
	if (pid == 0) {
		if (dup2(inPipe[0], STDIN_FILENO) < 0)
			_exit(127);
		if (dup2(outPipe[1], STDOUT_FILENO) < 0)
			_exit(127);
		close(inPipe[0]);
		close(inPipe[1]);
		close(outPipe[0]);
		close(outPipe[1]);
		char* argv[] = {const_cast<char*>(path), nullptr};
		execv(path, argv);
		_exit(127);
	}

	close(inPipe[0]);
	close(outPipe[1]);

	const char* data = body.data();
	size_t left = body.size();
	while (left > 0) {
		ssize_t wrote = write(inPipe[1], data, left);
		if (wrote < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		data += wrote;
		left -= static_cast<size_t>(wrote);
	}
	close(inPipe[1]);
	Wipe(&body);

	std::string out;
	char buf[256];
	while (out.size() < 8192) {
		ssize_t n = read(outPipe[0], buf, sizeof(buf));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n == 0)
			break;
		out.append(buf, static_cast<size_t>(n));
	}
	close(outPipe[0]);

	int status = 0;
	while (waitpid(pid, &status, 0) < 0) {
		if (errno != EINTR)
			break;
	}

	size_t start = 0;
	while (start < out.size()) {
		size_t nl = out.find('\n', start);
		std::string line = nl == std::string::npos
			? out.substr(start) : out.substr(start, nl - start);
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		if (nl == std::string::npos) {
			if (!line.empty())
				reply.lines.push_back(line);
			break;
		}
		reply.lines.push_back(line);
		start = nl + 1;
	}
	reply.ok = !reply.lines.empty() && reply.lines[0] == "ok";
	return reply;
}


std::string
Three(const char* command, const char* a, const char* b)
{
	std::string body;
	if (command != nullptr)
		body.append(command);
	body.push_back('\n');
	if (a != nullptr)
		body.append(a);
	body.push_back('\n');
	if (b != nullptr)
		body.append(b);
	body.push_back('\n');
	return body;
}

}  // namespace


AccountStatus
Accounts::Status()
{
	AccountStatus status;
	status.ok = false;
	status.admin = false;
	status.setup = false;
	RawReply reply = Call("status\n");
	if (!reply.ok || reply.lines.size() < 4)
		return status;
	status.ok = true;
	status.name = reply.lines[1];
	status.admin = reply.lines[2] == "1";
	status.setup = reply.lines[3] == "1";
	return status;
}


bool
Accounts::List(std::vector<AccountRow>* rows)
{
	if (rows == nullptr)
		return false;
	rows->clear();
	RawReply reply = Call("list\n");
	if (!reply.ok)
		return false;
	for (size_t i = 1; i < reply.lines.size(); i++) {
		const std::string& line = reply.lines[i];
		if (line.empty())
			continue;
		size_t sp = line.rfind(' ');
		if (sp == std::string::npos || sp == 0)
			continue;
		AccountRow row;
		row.name = line.substr(0, sp);
		row.admin = line.substr(sp + 1) == "1";
		rows->push_back(row);
	}
	return true;
}


bool
Accounts::Add(const char* name, const char* password)
{
	return Call(Three("add", name, password)).ok;
}


bool
Accounts::Remove(const char* name)
{
	return Call(Three("remove", name, nullptr)).ok;
}


bool
Accounts::SetLower(const char* name, const char* password)
{
	return Call(Three("lower", name, password)).ok;
}


bool
Accounts::SetOwn(const char* current, const char* password)
{
	return Call(Three("own", current, password)).ok;
}


bool
Accounts::Finish(const char* name, const char* password)
{
	return Call(Three("setup", name, password)).ok;
}
