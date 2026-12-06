// RT-004 acceptance: fixed-width Haiku types on x86-64 Linux.
#include <stdio.h>
#include <string.h>

#include <OS.h>
#include <SupportDefs.h>

static_assert(sizeof(int8) == 1, "int8");
static_assert(sizeof(uint8) == 1, "uint8");
static_assert(sizeof(int16) == 2, "int16");
static_assert(sizeof(uint16) == 2, "uint16");
static_assert(sizeof(int32) == 4, "int32");
static_assert(sizeof(uint32) == 4, "uint32");
static_assert(sizeof(int64) == 8, "int64");
static_assert(sizeof(uint64) == 8, "uint64");

static_assert(sizeof(status_t) == 4, "status_t");
static_assert(sizeof(bigtime_t) == 8, "bigtime_t");
static_assert(sizeof(nanotime_t) == 8, "nanotime_t");

static_assert(sizeof(addr_t) == sizeof(void*), "addr_t");
static_assert(sizeof(phys_addr_t) == 8, "phys_addr_t");

static_assert(sizeof(area_id) == 4, "area_id");
static_assert(sizeof(port_id) == 4, "port_id");
static_assert(sizeof(sem_id) == 4, "sem_id");
static_assert(sizeof(thread_id) == 4, "thread_id");
static_assert(sizeof(team_id) == 4, "team_id");
static_assert(sizeof(area_id) == sizeof(port_id), "id types");
static_assert(sizeof(port_id) == sizeof(sem_id), "id types");
static_assert(sizeof(sem_id) == sizeof(thread_id), "id types");
static_assert(sizeof(thread_id) == sizeof(team_id), "id types");

static_assert(sizeof(off_t) == 8, "off_t");
// posix/sys/types.h overlay: dev_t is __haiku_int32, ino_t is __haiku_int64.
static_assert(sizeof(dev_t) == sizeof(__haiku_int32), "dev_t");
static_assert(sizeof(ino_t) == sizeof(__haiku_int64), "ino_t");
static_assert(sizeof(dev_t) == 4, "dev_t width");
static_assert(sizeof(ino_t) == 8, "ino_t width");

#ifndef B_HAIKU_64_BIT
#error B_HAIKU_64_BIT must be defined
#endif
static_assert(B_HAIKU_64_BIT == 1, "B_HAIKU_64_BIT");
static_assert(__HAIKU_ARCH_64_BIT == 1, "__HAIKU_ARCH_64_BIT");

static int failures = 0;

#define CHECK(cond) \
	do { \
		if (!(cond)) { \
			fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++; \
		} \
	} while (0)

int
main()
{
	// B_PRId64 is "ld" here (int64 is signed long). A value past 32 bits
	// distinguishes that from a plain "d".
	const int64 value = (int64)1099511627777LL;
	char buf[64];
	CHECK(snprintf(buf, sizeof(buf), "%" B_PRId64, value) > 0);
	CHECK(strcmp(buf, "1099511627777") == 0);

	int64 round = 0;
	CHECK(sscanf(buf, "%" B_SCNd64, &round) == 1);
	CHECK(round == value);

	const int64 negative = (int64)-9223372036854775807LL;
	CHECK(snprintf(buf, sizeof(buf), "%" B_PRId64, negative) > 0);
	CHECK(strcmp(buf, "-9223372036854775807") == 0);
	CHECK(sscanf(buf, "%" B_SCNd64, &round) == 1);
	CHECK(round == negative);

	if (failures == 0)
		printf("types_test: all checks passed\n");
	return failures == 0 ? 0 : 1;
}
