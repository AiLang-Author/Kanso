/*
 * Audio file walk used when the volume cannot run a BQuery.
 * No Kanso headers: the host test links this alone.
 */
#ifndef AUDIO_WALK_H
#define AUDIO_WALK_H

#include <string>
#include <sys/types.h>
#include <vector>

struct AudioFile {
	std::string path;
	std::string name;
};

// Files under root whose user.kanso.BEOS:TYPE payload begins with "audio/".
// Symlinks are not followed. Entries whose st_dev differs from rootDev are
// not descended into. An empty query keeps every audio file. Otherwise the
// leaf name or an Audio:Title / Audio:Album / Audio:Artist value must
// contain the query, case-insensitively.
std::vector<AudioFile> list_audio_files(const std::string& root, dev_t rootDev,
	const std::string& query);

#endif
