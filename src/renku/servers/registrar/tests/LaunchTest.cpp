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
#include <thread>
#include <vector>

#include <Entry.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <OS.h>
#include <Path.h>
#include <RegistrarDefs.h>
#include <Roster.h>
#include <RosterPrivate.h>
#include <StorageDefs.h>

#include <gtest/gtest.h>


extern char** environ;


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


bool
team_gone(team_id team)
{
	bigtime_t deadline = system_time() + 5000000;
	while (system_time() < deadline) {
		app_info info;
		if (be_roster->GetRunningAppInfo(team, &info) != B_OK)
			return true;
		snooze(20000);
	}
	return false;
}


entry_ref
ref_for(const std::string& path)
{
	entry_ref ref;
	BEntry entry(path.c_str());
	EXPECT_EQ(entry.GetRef(&ref), B_OK);
	return ref;
}


void
mark_application(const std::string& path)
{
	BNode node(path.c_str());
	BNodeInfo info(&node);
	EXPECT_EQ(info.SetType(B_APP_MIME_TYPE), B_OK);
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
	mark_application(dest);
	return dest;
}


status_t
launch_ref(const entry_ref& ref, int argc, const char* const* args,
	team_id* team)
{
	status_t error = be_roster->Launch(&ref, argc, args, team);
	if (error == B_OK && team != NULL && *team > 0)
		gTeams.push_back(*team);
	return error;
}


class RosterLaunch : public ::testing::Test {
protected:
	void SetUp() override
	{
		ASSERT_LT(find_port(B_REGISTRAR_PORT_NAME), 0)
			<< "a registrar is already running";

		char pattern[] = "/tmp/roster-launch-XXXXXX";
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

	std::string fDir;
	pid_t fRegistrar = -1;
};


}  // namespace


TEST_F(RosterLaunch, LaunchReturnsTeamAndArgv)
{
	std::string app = copy_app(fDir, ROSTER_LAUNCH_MULTI, "Multi");
	entry_ref ref = ref_for(app);
	const char* args[] = {"alpha", "beta"};
	team_id team = -1;
	ASSERT_EQ(launch_ref(ref, 2, args, &team), B_OK);
	EXPECT_GT(team, 0);
	ASSERT_TRUE(wait_for(fDir + "/log", "ready "));
	std::string log = Log();
	EXPECT_NE(log.find("argv "), std::string::npos);
	EXPECT_NE(log.find("alpha"), std::string::npos);
	EXPECT_NE(log.find("beta"), std::string::npos);
	EXPECT_NE(log.find("ready " + std::to_string(team)), std::string::npos);
}


TEST_F(RosterLaunch, LaunchWithRefSendsRefsReceived)
{
	std::string app = copy_app(fDir, ROSTER_LAUNCH_MULTI, "Multi");
	std::string docPath = fDir + "/Note";
	FILE* doc = fopen(docPath.c_str(), "w");
	ASSERT_NE(doc, nullptr);
	fputs("note", doc);
	fclose(doc);

	entry_ref appRef = ref_for(app);
	entry_ref docRef = ref_for(docPath);
	BMessage refs(B_REFS_RECEIVED);
	ASSERT_EQ(refs.AddRef("refs", &docRef), B_OK);
	team_id team = -1;
	ASSERT_EQ(be_roster->Launch(&appRef, &refs, &team), B_OK);
	ASSERT_GT(team, 0);
	gTeams.push_back(team);
	ASSERT_TRUE(wait_for(fDir + "/log", "ref Note"));
	EXPECT_NE(Log().find("ready "), std::string::npos);
}


TEST_F(RosterLaunch, ExitBeforeRegisterClearsEntry)
{
	std::string app = copy_app(fDir, ROSTER_LAUNCH_MULTI, "Multi");
	entry_ref ref = ref_for(app);
	const char* args[] = {"--die"};
	team_id team = -1;
	status_t error = launch_ref(ref, 1, args, &team);
	EXPECT_TRUE(error == B_OK || error == B_BAD_TEAM_ID);
	if (team > 0)
		EXPECT_TRUE(team_gone(team));

	unlink((fDir + "/log").c_str());
	team_id second = -1;
	ASSERT_EQ(launch_ref(ref, 0, NULL, &second), B_OK);
	EXPECT_GT(second, 0);
	ASSERT_TRUE(wait_for(fDir + "/log", "ready "));
}


TEST_F(RosterLaunch, SingleLaunchSecondSendReachesRunningApp)
{
	std::string app = copy_app(fDir, ROSTER_LAUNCH_SINGLE, "Single");
	entry_ref ref = ref_for(app);
	team_id team = -1;
	ASSERT_EQ(launch_ref(ref, 0, NULL, &team), B_OK);
	ASSERT_TRUE(wait_for(fDir + "/log", "ready "));

	const char* args[] = {"second"};
	team_id ignored = -1;
	EXPECT_EQ(be_roster->Launch(&ref, 1, args, &ignored), B_ALREADY_RUNNING);
	ASSERT_TRUE(wait_for(fDir + "/log", "second"));
	std::string log = Log();
	EXPECT_EQ(log.find("ready "), log.rfind("ready "))
		<< log;
}


TEST_F(RosterLaunch, ExclusiveLaunchStartsOneProcess)
{
	std::string app = copy_app(fDir, ROSTER_LAUNCH_EXCLUSIVE, "Exclusive");
	entry_ref ref = ref_for(app);
	status_t first = B_ERROR;
	status_t second = B_ERROR;
	team_id teamA = -1;
	team_id teamB = -1;
	std::thread left([&]() {
		const char* args[] = {"left"};
		first = be_roster->Launch(&ref, 1, args, &teamA);
	});
	std::thread right([&]() {
		const char* args[] = {"right"};
		second = be_roster->Launch(&ref, 1, args, &teamB);
	});
	left.join();
	right.join();

	status_t ok = first == B_OK ? first : second;
	status_t other = first == B_OK ? second : first;
	EXPECT_EQ(ok, B_OK);
	EXPECT_EQ(other, B_ALREADY_RUNNING);
	team_id team = first == B_OK ? teamA : teamB;
	if (team > 0)
		gTeams.push_back(team);
	ASSERT_TRUE(wait_for(fDir + "/log", "ready "));
	std::string log = Log();
	EXPECT_EQ(log.find("ready "), log.rfind("ready ")) << log;
	EXPECT_NE(log.find("left"), std::string::npos) << log;
	EXPECT_NE(log.find("right"), std::string::npos) << log;
}


TEST_F(RosterLaunch, LaunchSuspendedDoesNotRunUntilResume)
{
	std::string app = copy_app(fDir, ROSTER_LAUNCH_MULTI, "Multi");
	entry_ref ref = ref_for(app);
	thread_id thread = -1;
	team_id team = -1;
	status_t error = BRoster::Private().Launch(NULL, &ref, NULL, 0, NULL,
		(const char**)environ, &team, &thread, NULL, NULL, true);
	ASSERT_EQ(error, B_OK);
	ASSERT_GT(thread, 0);
	if (team > 0)
		gTeams.push_back(team);
	EXPECT_EQ(access((fDir + "/log").c_str(), F_OK), -1);
	ASSERT_EQ(resume_thread(thread), B_OK);
	ASSERT_TRUE(wait_for(fDir + "/log", "started"));
	ASSERT_TRUE(wait_for(fDir + "/log", "ready "));
}


TEST_F(RosterLaunch, SymlinkInUnseenDirectoryLaunches)
{
	std::string app = copy_app(fDir, ROSTER_LAUNCH_MULTI, "Multi");
	std::string unseen = fDir + "/unseen";
	ASSERT_EQ(mkdir(unseen.c_str(), 0755), 0);
	std::string link = unseen + "/LinkApp";
	ASSERT_EQ(symlink(app.c_str(), link.c_str()), 0);
	entry_ref ref = ref_for(link);
	team_id team = -1;
	ASSERT_EQ(launch_ref(ref, 0, NULL, &team), B_OK);
	EXPECT_GT(team, 0);
	ASSERT_TRUE(wait_for(fDir + "/log", "ready "));
}
