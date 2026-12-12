// RT-004 acceptance: fixed-width Kanso types on x86-64 Linux.
#include <stdio.h>
#include <string.h>

#include <Narrow.h>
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
// dev_t and ino_t are glibc's native types. The B_REF_TYPE wire form is
// int32 + int64 (fs/compat_types.h), not these widths.
static_assert(sizeof(dev_t) == 8, "dev_t width");
static_assert(sizeof(ino_t) == 8, "ino_t width");

#ifndef B_KANSO_64_BIT
#error B_KANSO_64_BIT must be defined
#endif
static_assert(B_KANSO_64_BIT == 1, "B_KANSO_64_BIT");
static_assert(__KANSO_ARCH_64_BIT == 1, "__KANSO_ARCH_64_BIT");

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

	// 0x100000001 truncated to int32 is 1. The narrow must refuse it
	// and leave the destination unchanged.
	int32 narrowed = 7;
	CHECK(!BPrivate::Int32FromSize((size_t)0x100000001ULL, &narrowed));
	CHECK(narrowed == 7);
	CHECK(BPrivate::Int32FromSize((size_t)INT32_MAX, &narrowed));
	CHECK(narrowed == INT32_MAX);
	CHECK(BPrivate::Int32FromSize(0, &narrowed));
	CHECK(narrowed == 0);

	int32 signedNarrow = 3;
	CHECK(!BPrivate::Int32FromInt64((int64)-1, &signedNarrow));
	CHECK(signedNarrow == 3);
	CHECK(!BPrivate::Int32FromInt64((int64)INT32_MAX + 1, &signedNarrow));
	CHECK(signedNarrow == 3);
	CHECK(BPrivate::Int32FromInt64((int64)INT32_MAX, &signedNarrow));
	CHECK(signedNarrow == INT32_MAX);

	uint32 unsignedNarrow = 9;
	CHECK(!BPrivate::Uint32FromSize((size_t)UINT32_MAX + 1, &unsignedNarrow));
	CHECK(unsignedNarrow == 9);
	CHECK(BPrivate::Uint32FromSize((size_t)UINT32_MAX, &unsignedNarrow));
	CHECK(unsignedNarrow == UINT32_MAX);
	CHECK(!BPrivate::Uint32FromPtrdiff((ptrdiff_t)-1, &unsignedNarrow));
	CHECK(unsignedNarrow == UINT32_MAX);
	CHECK(BPrivate::Uint32FromPtrdiff((ptrdiff_t)4, &unsignedNarrow));
	CHECK(unsignedNarrow == 4);

	narrowed = 7;
	CHECK(!BPrivate::Int32FromUint32(UINT32_MAX, &narrowed));
	CHECK(narrowed == 7);
	CHECK(BPrivate::Int32FromUint32((uint32)INT32_MAX, &narrowed));
	CHECK(narrowed == INT32_MAX);

	char byte = 'Z';
	CHECK(!BPrivate::CharFromByte(-1, &byte));
	CHECK(byte == 'Z');
	CHECK(!BPrivate::CharFromByte(256, &byte));
	CHECK(byte == 'Z');
	CHECK(BPrivate::CharFromByte(255, &byte));
	CHECK((unsigned char)byte == 255);
	CHECK(BPrivate::CharFromByte('a', &byte));
	CHECK(byte == 'a');

	int32 wide = 4;
	CHECK(BPrivate::Int32FromWide((int64)-1, &wide));
	CHECK(wide == -1);
	CHECK(!BPrivate::Int32FromWide((int64)INT32_MIN - 1, &wide));
	CHECK(wide == -1);
	CHECK(BPrivate::Int32FromWide((int64)INT32_MIN, &wide));
	CHECK(wide == INT32_MIN);

	int16 small16 = 9;
	CHECK(!BPrivate::Int16FromInt32((int32)INT16_MAX + 1, &small16));
	CHECK(small16 == 9);
	CHECK(BPrivate::Int16FromInt32((int32)INT16_MIN, &small16));
	CHECK(small16 == (int16)INT16_MIN);

	int8 small8 = 9;
	CHECK(!BPrivate::Int8FromInt32(128, &small8));
	CHECK(small8 == 9);
	CHECK(BPrivate::Int8FromInt32(-2, &small8));
	CHECK(small8 == -2);

	uint16 smallU16 = 9;
	CHECK(!BPrivate::Uint16FromSize((size_t)UINT16_MAX + 1, &smallU16));
	CHECK(smallU16 == 9);
	CHECK(BPrivate::Uint16FromSize((size_t)UINT16_MAX, &smallU16));
	CHECK(smallU16 == (uint16)UINT16_MAX);

	if (failures == 0)
		printf("types_test: all checks passed\n");
	return failures == 0 ? 0 : 1;
}
