#include <Joystick.h>

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <linux/input.h>

#include <sys/ioctl.h>


static bool
Bit(const uint8_t* bits, int bit)
{
	return (bits[bit / 8] & (uint8_t)(1u << (bit % 8))) != 0;
}


static bool
IsStick(int fd)
{
	uint8_t key[(KEY_MAX + 7) / 8 + 1];
	uint8_t absb[(ABS_MAX + 7) / 8 + 1];
	uint8_t rel[(REL_MAX + 7) / 8 + 1];
	memset(key, 0, sizeof(key));
	memset(absb, 0, sizeof(absb));
	memset(rel, 0, sizeof(rel));
	ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key)), key);
	ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absb)), absb);
	ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel)), rel);

	bool joy = Bit(key, BTN_JOYSTICK) || Bit(key, BTN_GAMEPAD)
		|| Bit(key, BTN_SOUTH);
	bool axes = Bit(absb, ABS_X) && Bit(absb, ABS_Y);
	bool mouse = Bit(rel, REL_X) && Bit(rel, REL_Y) && Bit(key, BTN_LEFT);
	bool pad = Bit(absb, ABS_MT_POSITION_X);
	if (joy)
		return true;
	return axes && !mouse && !pad;
}


// paths[] entries are "/dev/input/eventN", sorted, at most maxN of them.
static int32
Collect(char paths[][64], int32 maxN)
{
	DIR* dir = opendir("/dev/input");
	if (dir == NULL)
		return 0;

	int32 count = 0;
	while (count < maxN) {
		dirent* ent = readdir(dir);
		if (ent == NULL)
			break;
		if (strncmp(ent->d_name, "event", 5) != 0)
			continue;
		char path[64];
		snprintf(path, sizeof(path), "/dev/input/%s", ent->d_name);
		int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (fd < 0)
			continue;
		bool stick = IsStick(fd);
		close(fd);
		if (!stick)
			continue;
		snprintf(paths[count], 64, "%s", path);
		count++;
	}
	closedir(dir);

	for (int32 i = 1; i < count; i++) {
		char tmp[64];
		snprintf(tmp, sizeof(tmp), "%s", paths[i]);
		int32 j = i;
		while (j > 0 && strcmp(paths[j - 1], tmp) > 0) {
			snprintf(paths[j], 64, "%s", paths[j - 1]);
			j--;
		}
		snprintf(paths[j], 64, "%s", tmp);
	}
	return count;
}


static int16
Scale(int value, int lo, int hi)
{
	if (hi <= lo)
		return 2048;
	if (value < lo)
		value = lo;
	if (value > hi)
		value = hi;
	return (int16)(((int64)(value - lo) * 4096) / (hi - lo));
}


BJoystick::BJoystick()
	:
	timestamp(0),
	horizontal(2048),
	vertical(2048),
	button1(false),
	button2(false),
	fFd(-1),
	fMinX(0),
	fMaxX(0),
	fMinY(0),
	fMaxY(0),
	fButtons(0),
	fButtonCount(0)
{
	memset(fButtonCode, 0, sizeof(fButtonCode));
}


BJoystick::~BJoystick()
{
	Close();
}


status_t
BJoystick::Open(const char* portName)
{
	Close();
	if (portName == NULL)
		return B_ERROR;

	char paths[32][64];
	int32 count = Collect(paths, 32);
	for (int32 i = 0; i < count; i++) {
		char name[B_OS_NAME_LENGTH];
		snprintf(name, sizeof(name), "joystick%" B_PRId32, i + 1);
		if (strcmp(name, portName) != 0)
			continue;

		int fd = open(paths[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (fd < 0)
			return B_ERROR;

		struct input_absinfo info;
		memset(&info, 0, sizeof(info));
		if (ioctl(fd, EVIOCGABS(ABS_X), &info) == 0) {
			fMinX = info.minimum;
			fMaxX = info.maximum;
		}
		memset(&info, 0, sizeof(info));
		if (ioctl(fd, EVIOCGABS(ABS_Y), &info) == 0) {
			fMinY = info.minimum;
			fMaxY = info.maximum;
		}

		uint8_t key[(KEY_MAX + 7) / 8 + 1];
		memset(key, 0, sizeof(key));
		ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key)), key);
		fButtonCount = 0;
		for (int code = BTN_JOYSTICK; code < BTN_DEAD && fButtonCount < 32; code++) {
			if (Bit(key, code))
				fButtonCode[fButtonCount++] = (uint16)code;
		}
		for (int code = BTN_SOUTH; code <= BTN_THUMBR && fButtonCount < 32; code++) {
			if (Bit(key, code))
				fButtonCode[fButtonCount++] = (uint16)code;
		}

		fFd = fd;
		fButtons = 0;
		horizontal = 2048;
		vertical = 2048;
		button1 = false;
		button2 = false;
		return B_OK;
	}
	return B_ERROR;
}


void
BJoystick::Close()
{
	if (fFd >= 0)
		close(fFd);
	fFd = -1;
	fButtons = 0;
	fButtonCount = 0;
}


status_t
BJoystick::Update()
{
	if (fFd < 0)
		return B_ERROR;

	for (;;) {
		struct input_event ev;
		ssize_t n = read(fFd, &ev, sizeof(ev));
		if (n < 0) {
			if (errno == EAGAIN || errno == EINTR)
				break;
			return B_ERROR;
		}
		if (n != (ssize_t)sizeof(ev))
			break;

		if (ev.type == EV_ABS && ev.code == ABS_X)
			horizontal = Scale(ev.value, fMinX, fMaxX);
		else if (ev.type == EV_ABS && ev.code == ABS_Y)
			vertical = Scale(ev.value, fMinY, fMaxY);
		else if (ev.type == EV_KEY) {
			for (int32 i = 0; i < fButtonCount; i++) {
				if (fButtonCode[i] != ev.code)
					continue;
				uint32 bit = 1u << i;
				if (ev.value)
					fButtons |= bit;
				else
					fButtons &= ~bit;
			}
		}
		timestamp = (bigtime_t)ev.time.tv_sec * 1000000
			+ ev.time.tv_usec;
	}

	button1 = (fButtons & 1) != 0;
	button2 = (fButtons & 2) != 0;
	return B_OK;
}


int32
BJoystick::CountDevices()
{
	char paths[32][64];
	return Collect(paths, 32);
}


status_t
BJoystick::GetDeviceName(int32 index, char* name, size_t bufSize)
{
	if (name == NULL || bufSize == 0)
		return B_BAD_VALUE;
	char paths[32][64];
	int32 count = Collect(paths, 32);
	if (index < 0 || index >= count)
		return B_BAD_INDEX;
	snprintf(name, bufSize, "joystick%" B_PRId32, index + 1);
	return B_OK;
}


int32
BJoystick::CountButtons()
{
	return fButtonCount;
}


uint32
BJoystick::ButtonValues(int32 /* forStick */)
{
	return fButtons;
}
