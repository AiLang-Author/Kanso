/*
 * BSerialPort on a Linux tty. Haiku's device kit talks to /dev/ports;
 * here the port name is a tty path such as /dev/ttyUSB0.
 */

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include <SerialPort.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <dirent.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>

#include <List.h>
#include <String.h>


namespace {

speed_t
RateToSpeed(data_rate rate, bool* known)
{
	*known = true;
	switch (rate) {
		case B_0_BPS: return B0;
		case B_50_BPS: return B50;
		case B_75_BPS: return B75;
		case B_110_BPS: return B110;
		case B_134_BPS: return B134;
		case B_150_BPS: return B150;
		case B_200_BPS: return B200;
		case B_300_BPS: return B300;
		case B_600_BPS: return B600;
		case B_1200_BPS: return B1200;
		case B_1800_BPS: return B1800;
		case B_2400_BPS: return B2400;
		case B_4800_BPS: return B4800;
		case B_9600_BPS: return B9600;
		case B_19200_BPS: return B19200;
		case B_38400_BPS: return B38400;
		case B_57600_BPS: return B57600;
		case B_115200_BPS: return B115200;
		case B_230400_BPS: return B230400;
		default:
			break;
	}
	*known = false;
	return B0;
}


void
CollectPorts(BList* list, const char* directory, const char* prefix)
{
	DIR* dir = opendir(directory);
	if (dir == NULL)
		return;

	while (dirent* entry = readdir(dir)) {
		if (strncmp(entry->d_name, prefix, strlen(prefix)) != 0)
			continue;
		// ttyS* only. A bare "tty" prefix would also match consoles.
		BString* name = new BString();
		name->SetToFormat("%s/%s", directory, entry->d_name);
		list->AddItem(name);
	}
	closedir(dir);
}

}  // namespace


BSerialPort::BSerialPort()
	:
	ffd(-1),
	fBaudRate(B_19200_BPS),
	fDataBits(B_DATA_BITS_8),
	fStopBits(B_STOP_BITS_1),
	fParityMode(B_NO_PARITY),
	fFlow(B_NOFLOW_CONTROL),
	fTimeout(B_INFINITE_TIMEOUT),
	fBlocking(true),
	fDevices(NULL)
{
	fReserved[0] = fReserved[1] = fReserved[2] = 0;
}


BSerialPort::~BSerialPort()
{
	Close();
	if (fDevices != NULL) {
		for (int32 i = 0; i < fDevices->CountItems(); i++)
			delete static_cast<BString*>(fDevices->ItemAt(i));
		delete fDevices;
	}
}


void
BSerialPort::_ScanDevices()
{
	if (fDevices == NULL)
		fDevices = new BList();
	for (int32 i = 0; i < fDevices->CountItems(); i++)
		delete static_cast<BString*>(fDevices->ItemAt(i));
	fDevices->MakeEmpty();

	CollectPorts(fDevices, "/dev", "ttyUSB");
	CollectPorts(fDevices, "/dev", "ttyACM");
	CollectPorts(fDevices, "/dev", "ttyS");
}


int
BSerialPort::_DriverControl()
{
	return ffd;
}


void
BSerialPort::_ReservedSerialPort1() {}
void
BSerialPort::_ReservedSerialPort2() {}
void
BSerialPort::_ReservedSerialPort3() {}
void
BSerialPort::_ReservedSerialPort4() {}


static status_t
ApplyPort(int fd, data_rate rate, data_bits bits, stop_bits stop,
	parity_mode parity, uint32 flow)
{
	bool known = false;
	const speed_t speed = RateToSpeed(rate, &known);
	if (!known)
		return B_BAD_VALUE;

	struct termios tty;
	if (tcgetattr(fd, &tty) != 0)
		return B_FROM_POSIX_ERROR(errno);

	cfmakeraw(&tty);
	tty.c_cflag |= CLOCAL | CREAD;
	tty.c_cflag &= ~CSIZE;
	tty.c_cflag |= bits == B_DATA_BITS_7 ? CS7 : CS8;
	if (stop == B_STOP_BITS_2)
		tty.c_cflag |= CSTOPB;
	else
		tty.c_cflag &= ~CSTOPB;
	if (parity == B_NO_PARITY) {
		tty.c_cflag &= ~PARENB;
	} else {
		tty.c_cflag |= PARENB;
		if (parity == B_ODD_PARITY)
			tty.c_cflag |= PARODD;
		else
			tty.c_cflag &= ~PARODD;
	}
	if ((flow & B_HARDWARE_CONTROL) != 0)
		tty.c_cflag |= CRTSCTS;
	else
		tty.c_cflag &= ~CRTSCTS;
	if ((flow & B_SOFTWARE_CONTROL) != 0)
		tty.c_iflag |= IXON | IXOFF;
	else
		tty.c_iflag &= ~(IXON | IXOFF);

	if (cfsetspeed(&tty, speed) != 0)
		return B_FROM_POSIX_ERROR(errno);
	if (tcsetattr(fd, TCSANOW, &tty) != 0)
		return B_FROM_POSIX_ERROR(errno);
	return B_OK;
}


status_t
BSerialPort::Open(const char* portName)
{
	if (portName == NULL || portName[0] == '\0')
		return B_BAD_VALUE;
	Close();

	const int fd = open(portName, O_RDWR | O_NOCTTY | O_CLOEXEC);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	const status_t applied = ApplyPort(fd, fBaudRate, fDataBits, fStopBits,
		fParityMode, fFlow);
	if (applied != B_OK) {
		close(fd);
		return applied;
	}
	ffd = fd;
	SetBlocking(fBlocking);
	return B_OK;
}


void
BSerialPort::Close()
{
	if (ffd >= 0) {
		close(ffd);
		ffd = -1;
	}
}


ssize_t
BSerialPort::Read(void* buf, size_t count)
{
	if (ffd < 0)
		return B_NO_INIT;
	if (buf == NULL)
		return B_BAD_VALUE;

	pollfd wait;
	wait.fd = ffd;
	wait.events = POLLIN;
	wait.revents = 0;
	int timeout = -1;
	if (!fBlocking)
		timeout = 0;
	else if (fTimeout >= 0 && fTimeout / 1000 <= 0x7fffffffLL)
		timeout = static_cast<int>(fTimeout / 1000);

	const int ready = poll(&wait, 1, timeout);
	if (ready < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (ready == 0)
		return fBlocking ? B_TIMED_OUT : 0;

	const ssize_t got = ::read(ffd, buf, count);
	if (got < 0)
		return B_FROM_POSIX_ERROR(errno);
	return got;
}


ssize_t
BSerialPort::Write(const void* buf, size_t count)
{
	if (ffd < 0)
		return B_NO_INIT;
	if (buf == NULL)
		return B_BAD_VALUE;
	const ssize_t wrote = ::write(ffd, buf, count);
	if (wrote < 0)
		return B_FROM_POSIX_ERROR(errno);
	return wrote;
}


void
BSerialPort::SetBlocking(bool blocking)
{
	fBlocking = blocking;
	if (ffd < 0)
		return;
	int flags = fcntl(ffd, F_GETFL);
	if (flags < 0)
		return;
	if (blocking)
		flags &= ~O_NONBLOCK;
	else
		flags |= O_NONBLOCK;
	fcntl(ffd, F_SETFL, flags);
}


status_t
BSerialPort::SetTimeout(bigtime_t microSeconds)
{
	if (microSeconds < 0)
		return B_BAD_VALUE;
	fTimeout = microSeconds;
	return B_OK;
}


status_t
BSerialPort::SetDataRate(data_rate bitsPerSecond)
{
	bool known = false;
	RateToSpeed(bitsPerSecond, &known);
	if (!known)
		return B_BAD_VALUE;
	const data_rate previous = fBaudRate;
	fBaudRate = bitsPerSecond;
	if (ffd < 0)
		return B_OK;
	const status_t applied = ApplyPort(ffd, fBaudRate, fDataBits, fStopBits,
		fParityMode, fFlow);
	if (applied != B_OK)
		fBaudRate = previous;
	return applied;
}


data_rate
BSerialPort::DataRate()
{
	return fBaudRate;
}


void
BSerialPort::SetDataBits(data_bits numBits)
{
	const data_bits previous = fDataBits;
	fDataBits = numBits;
	if (ffd >= 0 && ApplyPort(ffd, fBaudRate, fDataBits, fStopBits,
			fParityMode, fFlow) != B_OK) {
		fDataBits = previous;
	}
}


data_bits
BSerialPort::DataBits()
{
	return fDataBits;
}


void
BSerialPort::SetStopBits(stop_bits numBits)
{
	const stop_bits previous = fStopBits;
	fStopBits = numBits;
	if (ffd >= 0 && ApplyPort(ffd, fBaudRate, fDataBits, fStopBits,
			fParityMode, fFlow) != B_OK) {
		fStopBits = previous;
	}
}


stop_bits
BSerialPort::StopBits()
{
	return fStopBits;
}


void
BSerialPort::SetParityMode(parity_mode which)
{
	const parity_mode previous = fParityMode;
	fParityMode = which;
	if (ffd >= 0 && ApplyPort(ffd, fBaudRate, fDataBits, fStopBits,
			fParityMode, fFlow) != B_OK) {
		fParityMode = previous;
	}
}


parity_mode
BSerialPort::ParityMode()
{
	return fParityMode;
}


void
BSerialPort::ClearInput()
{
	if (ffd >= 0)
		tcflush(ffd, TCIFLUSH);
}


void
BSerialPort::ClearOutput()
{
	if (ffd >= 0)
		tcflush(ffd, TCOFLUSH);
}


void
BSerialPort::SetFlowControl(uint32 method)
{
	const uint32 previous = fFlow;
	fFlow = method;
	if (ffd >= 0 && ApplyPort(ffd, fBaudRate, fDataBits, fStopBits,
			fParityMode, fFlow) != B_OK) {
		fFlow = previous;
	}
}


uint32
BSerialPort::FlowControl()
{
	return fFlow;
}


status_t
BSerialPort::SetDTR(bool asserted)
{
	if (ffd < 0)
		return B_NO_INIT;
	int bits = 0;
	if (ioctl(ffd, TIOCMGET, &bits) < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (asserted)
		bits |= TIOCM_DTR;
	else
		bits &= ~TIOCM_DTR;
	if (ioctl(ffd, TIOCMSET, &bits) < 0)
		return B_FROM_POSIX_ERROR(errno);
	return B_OK;
}


status_t
BSerialPort::SetRTS(bool asserted)
{
	if (ffd < 0)
		return B_NO_INIT;
	int bits = 0;
	if (ioctl(ffd, TIOCMGET, &bits) < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (asserted)
		bits |= TIOCM_RTS;
	else
		bits &= ~TIOCM_RTS;
	if (ioctl(ffd, TIOCMSET, &bits) < 0)
		return B_FROM_POSIX_ERROR(errno);
	return B_OK;
}


status_t
BSerialPort::NumCharsAvailable(int32* waitThisMany)
{
	if (waitThisMany == NULL)
		return B_BAD_VALUE;
	if (ffd < 0)
		return B_NO_INIT;
	int available = 0;
	if (ioctl(ffd, FIONREAD, &available) < 0)
		return B_FROM_POSIX_ERROR(errno);
	*waitThisMany = available;
	return B_OK;
}


static bool
ModemBit(int fd, int mask)
{
	if (fd < 0)
		return false;
	int bits = 0;
	if (ioctl(fd, TIOCMGET, &bits) < 0)
		return false;
	return (bits & mask) != 0;
}


bool
BSerialPort::IsCTS()
{
	return ModemBit(ffd, TIOCM_CTS);
}


bool
BSerialPort::IsDSR()
{
	return ModemBit(ffd, TIOCM_DSR);
}


bool
BSerialPort::IsRI()
{
	return ModemBit(ffd, TIOCM_RI);
}


bool
BSerialPort::IsDCD()
{
	return ModemBit(ffd, TIOCM_CAR);
}


ssize_t
BSerialPort::WaitForInput()
{
	if (ffd < 0)
		return B_NO_INIT;
	pollfd wait;
	wait.fd = ffd;
	wait.events = POLLIN;
	wait.revents = 0;
	int timeout = -1;
	if (fTimeout >= 0 && fTimeout / 1000 <= 0x7fffffffLL)
		timeout = static_cast<int>(fTimeout / 1000);
	const int ready = poll(&wait, 1, timeout);
	if (ready < 0)
		return B_FROM_POSIX_ERROR(errno);
	if (ready == 0)
		return B_TIMED_OUT;
	int32 available = 0;
	const status_t status = NumCharsAvailable(&available);
	if (status != B_OK)
		return status;
	return available;
}


int32
BSerialPort::CountDevices()
{
	_ScanDevices();
	return fDevices != NULL ? fDevices->CountItems() : 0;
}


status_t
BSerialPort::GetDeviceName(int32 index, char* name, size_t bufSize)
{
	if (name == NULL || bufSize == 0)
		return B_BAD_VALUE;
	if (fDevices == NULL)
		_ScanDevices();
	if (fDevices == NULL || index < 0 || index >= fDevices->CountItems())
		return B_BAD_INDEX;
	const BString* item = static_cast<const BString*>(fDevices->ItemAt(index));
	if (static_cast<size_t>(item->Length()) + 1 > bufSize)
		return B_NAME_TOO_LONG;
	strlcpy(name, item->String(), bufSize);
	return B_OK;
}
