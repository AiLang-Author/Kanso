/*
 * Copyright 2006-2007, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT license.
 *
 * Author:
 *		DarkWyrm, bpmagic@columbus.rr.com
 */


#include "CDAudioDevice.h"

#include <String.h>

#include <errno.h>
#include <fcntl.h>
#include <linux/cdrom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>


static int32
cddb_sum(int n)
{
	char buf[12];
	int32 ret = 0;
	
	sprintf(buf, "%u", n);
	for (const char *p = buf; *p != '\0'; p++)
		ret += (*p - '0');
	return ret;
}


//	#pragma mark -


CDAudioData::CDAudioData(const int32 &id, const int32 &count,
	const int32 &discLength)
	:
	fDiscId(id),
	fTrackCount(count),
	fLength(discLength)
{
}


CDAudioData::CDAudioData(const CDAudioData &from)
	:
	fDiscId(from.fDiscId),
	fTrackCount(from.fTrackCount),
	fLength(from.fLength)
{
}


CDAudioData &
CDAudioData::operator=(const CDAudioData &from)
{
	fDiscId = from.fDiscId;
	fTrackCount = from.fTrackCount;
	fLength = from.fLength;
	fFrameOffsets = from.fFrameOffsets;
	return *this;
}


//	#pragma mark -


CDAudioTime::CDAudioTime(const int32 min,const int32 &sec)
	:
	fMinutes(min),
	fSeconds(sec)
{
}


CDAudioTime::CDAudioTime(const CDAudioTime &from)
	:
	fMinutes(from.fMinutes),
	fSeconds(from.fSeconds)
{
}


CDAudioTime &
CDAudioTime::operator=(const CDAudioTime &from)
{
	fMinutes = from.fMinutes;
	fSeconds = from.fSeconds;
	return *this;
}


CDAudioTime
CDAudioTime::operator+(const CDAudioTime &from)
{
	CDAudioTime time;

	time.fMinutes = fMinutes + from.fMinutes;
	time.fSeconds = fSeconds + from.fSeconds;

	while (time.fSeconds > 59) {
		time.fMinutes++;
		time.fSeconds -= 60;
	}
	return time;
}


CDAudioTime
CDAudioTime::operator-(const CDAudioTime &from)
{
	CDAudioTime time;

	int32 tsec = ((fMinutes * 60) + fSeconds) - ((from.fMinutes * 60)
		+ from.fSeconds);
	if (tsec < 0) {
		time.fMinutes = 0;
		time.fSeconds = 0;
		return time;
	}

	time.fMinutes = tsec / 60;
	time.fSeconds = tsec % 60;

	return time;
}


//	#pragma mark -


static bool
HasDisc(int fd)
{
	return ioctl(fd, CDROM_DRIVE_STATUS, CDSL_CURRENT) == CDS_DISC_OK;
}


static bool
ReadPosition(int fd, struct cdrom_subchnl *sub)
{
	memset(sub, 0, sizeof(*sub));
	sub->cdsc_format = CDROM_MSF;
	return ioctl(fd, CDROMSUBCHNL, sub) == 0;
}


// Same audio-status test the player used on the raw subchannel byte.
static bool
AudioStopped(const struct cdrom_subchnl &sub)
{
	uint8 status = sub.cdsc_audiostatus;
	return status == CDROM_AUDIO_INVALID || status >= CDROM_AUDIO_COMPLETED
		|| (status == CDROM_AUDIO_PAUSED && sub.cdsc_trk == 0);
}


// direction < 0 rewinds, > 0 scans forward, 0 resumes play from here.
// Linux has no scan ioctl. The drive command is GPCMD_SCAN, sent with
// CDROM_SEND_PACKET. Stopping the scan is CDROMPLAYMSF to the end.
static bool
ScanAudio(int fd, int direction)
{
	struct cdrom_subchnl sub;
	if (!ReadPosition(fd, &sub))
		return false;

	if (direction == 0) {
		struct cdrom_msf msf;
		msf.cdmsf_min0 = sub.cdsc_absaddr.msf.minute;
		msf.cdmsf_sec0 = sub.cdsc_absaddr.msf.second;
		msf.cdmsf_frame0 = sub.cdsc_absaddr.msf.frame;
		msf.cdmsf_min1 = 99;
		msf.cdmsf_sec1 = 59;
		msf.cdmsf_frame1 = 24;
		return ioctl(fd, CDROMPLAYMSF, &msf) == 0;
	}

	struct cdrom_generic_command command;
	memset(&command, 0, sizeof(command));
	command.cmd[0] = GPCMD_SCAN;
	command.cmd[1] = direction < 0 ? 0x10 : 0x00;
	command.cmd[3] = sub.cdsc_absaddr.msf.minute;
	command.cmd[4] = sub.cdsc_absaddr.msf.second;
	command.cmd[5] = sub.cdsc_absaddr.msf.frame;
	command.cmd[9] = 0x40;
	command.data_direction = CGC_DATA_NONE;
	command.timeout = 500;
	return ioctl(fd, CDROM_SEND_PACKET, &command) == 0;
}


bool
ReadCdToc(int fd, CdToc *toc)
{
	struct cdrom_tochdr header;
	if (ioctl(fd, CDROMREADTOCHDR, &header) != 0)
		return false;

	int32 count = (int32)header.cdth_trk1 - (int32)header.cdth_trk0 + 1;
	if (count < 0 || count > 99)
		return false;

	memset(toc, 0, sizeof(*toc));
	toc->first = header.cdth_trk0;
	toc->last = header.cdth_trk1;
	toc->count = count;

	for (int32 i = 0; i < count; i++) {
		struct cdrom_tocentry entry;
		memset(&entry, 0, sizeof(entry));
		entry.cdte_track = header.cdth_trk0 + i;
		entry.cdte_format = CDROM_MSF;
		if (ioctl(fd, CDROMREADTOCENTRY, &entry) != 0)
			return false;
		toc->track[i].control = entry.cdte_ctrl;
		toc->track[i].min = entry.cdte_addr.msf.minute;
		toc->track[i].sec = entry.cdte_addr.msf.second;
		toc->track[i].frame = entry.cdte_addr.msf.frame;
	}

	struct cdrom_tocentry leadout;
	memset(&leadout, 0, sizeof(leadout));
	leadout.cdte_track = CDROM_LEADOUT;
	leadout.cdte_format = CDROM_MSF;
	if (ioctl(fd, CDROMREADTOCENTRY, &leadout) != 0)
		return false;
	toc->track[count].min = leadout.cdte_addr.msf.minute;
	toc->track[count].sec = leadout.cdte_addr.msf.second;
	toc->track[count].frame = leadout.cdte_addr.msf.frame;
	return true;
}


CDAudioDevice::CDAudioDevice()
	:
	fFileHandle(-1),
	fDrivePath(NULL),
	fDriveIndex(-1)
{
	_FindDrives();
	if (CountDrives() > 0)
		SetDrive(0);
}


CDAudioDevice::~CDAudioDevice()
{
	if (fFileHandle >= 0)
		close(fFileHandle);
	for (int32 i = 0; i < fDriveList.CountItems(); i++)
		delete (BString*) fDriveList.ItemAt(i);
}



//!	This plays only one track - the track specified
bool
CDAudioDevice::Play(const int16 &track)
{
	if (GetState() == kNoCD) {
		// no CD available, bail out
		ioctl(fFileHandle, CDROMCLOSETRAY);
		return false;
	}

	struct cdrom_ti playtrack;
	playtrack.cdti_trk0 = track;
	playtrack.cdti_ind0 = 1;
	playtrack.cdti_trk1 = track;
	playtrack.cdti_ind1 = 1;

	status_t result = ioctl(fFileHandle, CDROMPLAYTRKIND, &playtrack);
	if (result != B_OK) {
		printf("Couldn't play track: %s\n", strerror(errno));
		return false;
	}
	
	return true;
}


bool
CDAudioDevice::Pause()
{
	status_t result = ioctl(fFileHandle, CDROMPAUSE);
	if (result != B_OK) {
		printf("Couldn't pause track: %s\n", strerror(errno));
		return false;
	}
	return true;
}


bool
CDAudioDevice::Resume()
{
	CDState state = GetState();
	if (state == kNoCD) {
		// no CD available, bail out
		ioctl(fFileHandle, CDROMCLOSETRAY);
		return false;
	} else {
		if (state == kStopped)
			return Play(0);
	}

	status_t result = ioctl(fFileHandle, CDROMRESUME);
	if (result != B_OK) {
		printf("Couldn't resume track: %s\n", strerror(errno));
		return false;
	}
	return true;
}


bool
CDAudioDevice::Stop()
{
	status_t result = ioctl(fFileHandle, CDROMSTOP);
	if (result != B_OK) {
		printf("Couldn't stop CD: %s\n", strerror(errno));
		return false;
	}
	return true;
}


//!	Open or close the CD tray
bool
CDAudioDevice::Eject()
{
	int mediaStatus = ioctl(fFileHandle, CDROM_DRIVE_STATUS, CDSL_CURRENT);

	// if door open, load the media, else eject the CD
	status_t result = ioctl(fFileHandle,
		mediaStatus == CDS_TRAY_OPEN ? CDROMCLOSETRAY : CDROMEJECT);

	if (result != B_OK) {
		printf("Couldn't eject CD: %s\n", strerror(errno));
		return false;
	}
	return true;
}


bool
CDAudioDevice::StartFastFwd()
{
	if (!ScanAudio(fFileHandle, 1)) {
		printf("Couldn't fast forward: %s\n", strerror(errno));
		return false;
	}
	return true;
}


bool
CDAudioDevice::StopFastFwd()
{
	if (!ScanAudio(fFileHandle, 0)) {
		printf("Couldn't stop fast forwarding: %s\n", strerror(errno));
		return false;
	}
	return true;
}


bool
CDAudioDevice::StartRewind()
{
	if (!ScanAudio(fFileHandle, -1)) {
		printf("Couldn't rewind: %s\n", strerror(errno));
		return false;
	}
	return true;
}


bool
CDAudioDevice::StopRewind()
{
	if (!ScanAudio(fFileHandle, 0)) {
		printf("Couldn't stop rewinding: %s\n", strerror(errno));
		return false;
	}
	return true;
}


bool
CDAudioDevice::SetVolume(uint8 value)
{
	struct cdrom_volctrl vol;
	if (ioctl(fFileHandle, CDROMVOLREAD, &vol) != 0)
		memset(&vol, 0, sizeof(vol));

	// change only channel 0
	vol.channel0 = value;

	status_t result = ioctl(fFileHandle, CDROMVOLCTRL, &vol);
	if (result != B_OK)	{
		printf("Couldn't set volume: %s\n", strerror(errno));
		return false;
	}
	return true;
}


uint8
CDAudioDevice::GetVolume()
{
	struct cdrom_volctrl vol;
	memset(&vol, 0, sizeof(vol));
	ioctl(fFileHandle, CDROMVOLREAD, &vol);
	return vol.channel0;
}


//! Check the current CD play state
CDState
CDAudioDevice::GetState()
{
	if (!HasDisc(fFileHandle))
		return kNoCD;

	struct cdrom_subchnl pos;
	if (!ReadPosition(fFileHandle, &pos))
		return kNoCD;
	if (AudioStopped(pos))
		return kStopped;
	if (pos.cdsc_audiostatus == CDROM_AUDIO_PLAY)
		return kPlaying;
	return kPaused;
}


int16
CDAudioDevice::CountTracks()
{
	CdToc toc;
	if (!ReadCdToc(fFileHandle, &toc))
		return -1;

	return toc.last;
}


//! Get the 0-based index of the current track
int16
CDAudioDevice::GetTrack()
{
	if (!HasDisc(fFileHandle))
		return -1;

	struct cdrom_subchnl pos;
	if (!ReadPosition(fFileHandle, &pos))
		return -1;

	if (AudioStopped(pos))
		return 0;
	return pos.cdsc_trk;
}


uint8
CDAudioDevice::CountDrives()
{
	return fDriveList.CountItems();
}


bool
CDAudioDevice::SetDrive(const int32 &drive)
{
	BString *path = (BString*) fDriveList.ItemAt(drive);

	if (!path)
		return false;

	int device = open(path->String(), O_RDONLY | O_NONBLOCK);
	if (device >= 0) {
		if (fFileHandle >= 0)
			close(fFileHandle);
		fFileHandle = device;
		fDrivePath = path;
		fDriveIndex = drive;
		return true;
	}
	
	return false;
}


const char *
CDAudioDevice::GetDrivePath() const
{
	if (!fDrivePath)
		return NULL;

	return fDrivePath->String();
}


int32
CDAudioDevice::_FindDrives()
{
	for (int n = 0; n < 16; n++) {
		char name[32];
		snprintf(name, sizeof(name), "/dev/sr%d", n);
		if (access(name, F_OK) == 0)
			fDriveList.AddItem(new BString(name));
	}
	return fDriveList.CountItems();
}


bool
CDAudioDevice::GetTime(CDAudioTime &track, CDAudioTime &disc)
{
	if (!HasDisc(fFileHandle))
		return false;

	struct cdrom_subchnl pos;
	if (!ReadPosition(fFileHandle, &pos))
		return false;

	if (AudioStopped(pos)) {
		// This indicates that we have a CD, but we are stopped.
		return false;
	}

	disc.SetMinutes(pos.cdsc_absaddr.msf.minute);
	disc.SetSeconds(pos.cdsc_absaddr.msf.second);
	track.SetMinutes(pos.cdsc_reladdr.msf.minute);
	track.SetSeconds(pos.cdsc_reladdr.msf.second);
	return true;
}


bool
CDAudioDevice::GetTimeForTrack(const int16 &index, CDAudioTime &track)
{
	CdToc toc;
	if (!ReadCdToc(fFileHandle, &toc))
		return false;

	if (index < 1 || index > toc.count)
		return false;

	int32 tracktime = (toc.track[index].min * 60) + toc.track[index].sec;
	tracktime -= (toc.track[index - 1].min * 60) + toc.track[index - 1].sec;
	track.SetMinutes(tracktime / 60);
	track.SetSeconds(tracktime % 60);

	return true;
}


bool
CDAudioDevice::GetTimeForDisc(CDAudioTime &disc)
{
	CdToc toc;
	if (!ReadCdToc(fFileHandle, &toc))
		return false;

	disc.SetMinutes(toc.track[toc.count].min);
	disc.SetSeconds(toc.track[toc.count].sec);

	return true;
}


int32
CDAudioDevice::GetDiscID()
{
	CdToc toc;
	if (!ReadCdToc(fFileHandle, &toc))
		return -1;

	int32 sum1 = 0;
	int32 sum2 = 0;
	for (int index = 0; index < toc.count; index++) {
		sum1 += cddb_sum((toc.track[index].min * 60) + toc.track[index].sec);
		sum2 += (toc.track[index + 1].min * 60 + toc.track[index + 1].sec)
			- (toc.track[index].min * 60 + toc.track[index].sec);
	}
	return ((sum1 % 0xff) << 24) + (sum2 << 8) + toc.count;
}


bool
CDAudioDevice::IsDataTrack(const int16 &track)
{
	CdToc toc;
	if (!ReadCdToc(fFileHandle, &toc))
		return false;

	if (track < toc.first || track > toc.last)
		return false;

	// Data tracks have the data bit set in the control nibble.
	if (toc.track[track - toc.first].control & CDROM_DATA_TRACK)
		return true;

	return false;
}
