#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <fstream>
#include <string>
#include <vector>

#include <AppFileInfo.h>
#include <Entry.h>
#include <File.h>
#include <Message.h>
#include <NodeInfo.h>
#include <OS.h>
#include <Path.h>
#include <RegistrarDefs.h>
#include <Roster.h>
#include <RosterPrivate.h>
#include <StorageDefs.h>

#include <gtest/gtest.h>


namespace {

std::vector<pid_t> gTeams;


std::string
read_file(const std::string& path)
{
	std::ifstream in(path.c_str());
	std::string data;
	std::string line;
	while (std::getline(in, line)) {
		data += line;
		data += '\n';
	}
	return data;
}


bool
wait_for(const std::string& path, const char* needle)
{
	bigtime_t deadline = system_time() + 5000000;
	while (system_time() < deadline) {
		if (read_file(path).find(needle) != std::string::npos)
			return true;
		snooze(20000);
	}
	return false;
}


struct Cmd {
	int status;
	std::string out;
	std::string err;
};


Cmd
run_tool(const std::string& dir, const std::string& bin,
	const std::vector<std::string>& args)
{
	std::string outPath = dir + "/cmd.out";
	std::string errPath = dir + "/cmd.err";
	pid_t pid = fork();
	EXPECT_GE(pid, 0);
	if (pid == 0) {
		int out = open(outPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		int err = open(errPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if (out >= 0)
			dup2(out, STDOUT_FILENO);
		if (err >= 0)
			dup2(err, STDERR_FILENO);
		std::vector<char*> argv;
		argv.push_back(const_cast<char*>(bin.c_str()));
		for (const std::string& arg : args)
			argv.push_back(const_cast<char*>(arg.c_str()));
		argv.push_back(NULL);
		execv(bin.c_str(), argv.data());
		_exit(127);
	}
	int status = 1;
	waitpid(pid, &status, 0);
	Cmd cmd;
	cmd.status = WIFEXITED(status) ? WEXITSTATUS(status) : status;
	cmd.out = read_file(outPath);
	cmd.err = read_file(errPath);
	return cmd;
}


std::string
copy_app(const std::string& dir, const char* source, const char* name)
{
	std::string dest = dir + "/" + name;
	std::ifstream in(source, std::ios::binary);
	std::ofstream out(dest.c_str(), std::ios::binary);
	out << in.rdbuf();
	out.close();
	chmod(dest.c_str(), 0755);
	BNode node(dest.c_str());
	BNodeInfo info(&node);
	EXPECT_EQ(info.SetType(B_APP_MIME_TYPE), B_OK);
	// create_app_meta_mime reads BEOS:APP_SIG. Without it the type is never
	// installed, GetAppHint stays empty, and open falls through to a query
	// that this volume cannot answer.
	BFile file(dest.c_str(), B_READ_WRITE);
	EXPECT_EQ(file.InitCheck(), B_OK);
	BAppFileInfo appInfo(&file);
	EXPECT_EQ(appInfo.InitCheck(), B_OK);
	EXPECT_EQ(appInfo.SetSignature("application/x-vnd.renku-bin-script"), B_OK);
	return dest;
}


class BinScript : public ::testing::Test {
protected:
	void SetUp() override
	{
		ASSERT_LT(find_port(B_REGISTRAR_PORT_NAME), 0)
			<< "a registrar is already running";

		char pattern[] = "/tmp/bin-script-XXXXXX";
		char* made = mkdtemp(pattern);
		ASSERT_NE(made, nullptr);
		fDir = made;

		fRegistrar = fork();
		ASSERT_GE(fRegistrar, 0);
		if (fRegistrar == 0) {
			int devnull = open("/dev/null", O_RDONLY);
			if (devnull >= 0)
				dup2(devnull, STDIN_FILENO);
			execl(ROSTER_REGISTRAR, "registrar", (char*)NULL);
			_exit(127);
		}

		bigtime_t deadline = system_time() + 5000000;
		port_id port = -1;
		while (system_time() < deadline) {
			port = find_port(B_REGISTRAR_PORT_NAME);
			if (port >= 0)
				break;
			snooze(20000);
		}
		ASSERT_GE(port, 0);

		BRoster::Private::DeleteBeRoster();
		BRoster::Private::InitBeRoster();
		ASSERT_TRUE(BRoster::Private().IsMessengerValid(false));

		setenv("ROSTER_LAUNCH_LOG", (fDir + "/log").c_str(), 1);
		unlink((fDir + "/log").c_str());
	}

	void TearDown() override
	{
		for (pid_t team : gTeams) {
			kill(team, SIGKILL);
			waitpid(team, NULL, 0);
		}
		gTeams.clear();
		if (fRegistrar > 0) {
			kill(fRegistrar, SIGKILL);
			waitpid(fRegistrar, NULL, 0);
			fRegistrar = -1;
		}
		BRoster::Private::DeleteBeRoster();
		BRoster::Private::InitBeRoster();
	}

	std::string Log() const
	{
		return read_file(fDir + "/log");
	}

	Cmd Tool(const char* name, const std::vector<std::string>& args)
	{
		return run_tool(fDir, std::string(BIN_DIR) + "/" + name, args);
	}

	std::string fDir;
	pid_t fRegistrar = -1;
};


}  // namespace


TEST_F(BinScript, HeyRosterOpenAndMessage)
{
	const char* signature = "application/x-vnd.renku-bin-script";
	std::string app = copy_app(fDir, BIN_SCRIPT_APP, "ScriptApp");
	entry_ref ref;
	BEntry entry(app.c_str());
	ASSERT_EQ(entry.GetRef(&ref), B_OK);
	team_id team = -1;
	ASSERT_EQ(be_roster->Launch(&ref, 0, NULL, &team), B_OK);
	ASSERT_GT(team, 0);
	gTeams.push_back(team);
	ASSERT_TRUE(wait_for(fDir + "/log", "ready ")) << Log();

	Cmd hey = Tool("hey", {"-o", signature, "get", "Name"});
	EXPECT_EQ(hey.status, 0) << hey.out << hey.err;
	EXPECT_NE(hey.out.find("ScriptApp"), std::string::npos) << hey.out << hey.err;

	Cmd roster = Tool("roster", {});
	EXPECT_EQ(roster.status, 0) << roster.err;
	EXPECT_NE(roster.out.find(signature), std::string::npos) << roster.out;

	std::string doc = fDir + "/Note.txt";
	FILE* note = fopen(doc.c_str(), "w");
	ASSERT_NE(note, nullptr);
	fputs("note\n", note);
	fclose(note);
	Cmd typed = Tool("settype", {"-t", "text/plain", "-preferredAppSig",
		signature, doc});
	ASSERT_EQ(typed.status, 0) << typed.err;

	Cmd opened = Tool("open", {doc});
	EXPECT_EQ(opened.status, 0) << opened.out << opened.err;
	EXPECT_TRUE(wait_for(fDir + "/log", "ref Note.txt"))
		<< Log() << opened.out << opened.err;

	std::string flat = fDir + "/msg";
	{
		BMessage message('TEST');
		ASSERT_EQ(message.AddString("marker", "bin-message-marker"), B_OK);
		BFile file(flat.c_str(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
		ASSERT_EQ(file.InitCheck(), B_OK);
		ASSERT_EQ(message.Flatten(&file), B_OK);
	}
	Cmd dumped = Tool("message", {flat});
	EXPECT_EQ(dumped.status, 0) << dumped.out << dumped.err;
	EXPECT_NE(dumped.out.find("bin-message-marker"), std::string::npos)
		<< dumped.out;

	Cmd usage = Tool("quit", {});
	EXPECT_EQ(usage.status, 1) << usage.out;

	Cmd quit = Tool("quit", {signature});
	EXPECT_EQ(quit.status, 0) << quit.out << quit.err;
}
