/* Host measurement for MEDIA-001 question 2.
 *
 * Two processes, one 48 kHz stereo float stream, paced to the buffer period.
 * The payload is written into a memfd. What changes is how the consumer is
 * told that a buffer is ready:
 *
 *   msg      Haiku BUFFER_RECEIVED shape: one SOCK_SEQPACKET message per
 *            buffer (the steady state of SendToPort on a cached connection).
 *            The message carries a slot index, not the samples.
 *   eventfd  SPSC slot ring in the same memfd. Release/acquire indices,
 *            eventfd(EFD_SEMAPHORE) doorbell.
 *   futex    Same ring. FUTEX_WAKE on a shared word instead of eventfd.
 *   poll     AOS codec-worker wait: nanosleep 1 ms while the ring is empty
 *            (mp3_worker.c). Indices are still atomics here; the AOS ABI
 *            uses plain uint64 stores and has no doorbell. See --copy byte
 *            for that ABI's byte-at-a-time payload copy.
 *
 * Latency is CLOCK_MONOTONIC at the consumer immediately after the wait,
 * minus the stamp taken immediately before the publish. Jitter is the
 * inter-arrival interval minus the nominal period. SCHED_OTHER, no mlock,
 * no CPU pinning. This is not QEMU.
 */

#include <atomic>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/futex.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

using std::memory_order_acquire;
using std::memory_order_relaxed;
using std::memory_order_release;

enum Path {
	PATH_MSG = 1,
	PATH_EVENTFD,
	PATH_FUTEX,
	PATH_POLL
};

enum CopyMode {
	COPY_MEMCPY = 0,
	COPY_BYTE
};

static const uint32_t kSlots = 8;
static const uint32_t kSampleRate = 48000;
static const uint64_t kPollNs = 1000000ull; /* mp3_worker empty-ring sleep */
static const uint32_t kWarmup = 32;

struct Slot {
	uint64_t stamp_ns;
	uint64_t seq;
	uint32_t frames;
	uint32_t flags;
	float samples[];
};

struct Shared {
	alignas(64) std::atomic<uint64_t> write_pos;
	alignas(64) std::atomic<uint64_t> read_pos;
	alignas(64) std::atomic<uint32_t> cons_futex;
	alignas(64) std::atomic<uint32_t> prod_futex;
	alignas(64) std::atomic<uint32_t> slot_state[kSlots];
	alignas(64) std::atomic<uint64_t> start_ns;
	std::atomic<uint32_t> producer_done;
	uint32_t frames;
	uint32_t slots;
	uint32_t stride;
	uint32_t slots_off;
	uint64_t period_ns;
	uint64_t duration_ns;
	int path;
	int copy_mode;
	int consumer_cpu;
	int producer_cpu;
};

struct Note {
	uint32_t index;
	uint32_t end;
};

struct CpuSample {
	uint64_t busy;
	uint64_t total;
};

static uint64_t
now_ns(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static void
sleep_until(uint64_t deadline)
{
	struct timespec ts;
	ts.tv_sec = (time_t)(deadline / 1000000000ull);
	ts.tv_nsec = (long)(deadline % 1000000000ull);
	while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) != 0) {
		if (errno != EINTR)
			break;
	}
}

static int
futex_wait(std::atomic<uint32_t>* word, uint32_t expected, uint32_t rel_ms)
{
	struct timespec ts;
	ts.tv_sec = rel_ms / 1000u;
	ts.tv_nsec = (long)(rel_ms % 1000u) * 1000000L;
	return (int)syscall(SYS_futex, reinterpret_cast<uint32_t*>(word),
		FUTEX_WAIT, expected, &ts, NULL, 0);
}

static int
futex_wake(std::atomic<uint32_t>* word)
{
	return (int)syscall(SYS_futex, reinterpret_cast<uint32_t*>(word),
		FUTEX_WAKE, 1, NULL, NULL, 0);
}

static Slot*
slot_at(Shared* sh, uint32_t index)
{
	return reinterpret_cast<Slot*>(
		reinterpret_cast<char*>(sh) + sh->slots_off
		+ (size_t)index * sh->stride);
}

static void
fill_slot(Shared* sh, Slot* slot, uint64_t seq)
{
	uint32_t n = sh->frames * 2u;
	slot->frames = sh->frames;
	slot->seq = seq;
	if (sh->copy_mode == COPY_BYTE) {
		/* AOS cr_write_record writes the payload one byte at a time. */
		const uint8_t* src = reinterpret_cast<const uint8_t*>(&seq);
		uint8_t* dst = reinterpret_cast<uint8_t*>(slot->samples);
		size_t bytes = (size_t)n * sizeof(float);
		for (size_t i = 0; i < bytes; i++)
			dst[i] = src[i & 7u];
	} else {
		for (uint32_t i = 0; i < n; i++)
			slot->samples[i] = (float)((seq + i) & 0xffffu);
	}
}

static uint64_t
touch_slot(Shared* sh, Slot* slot)
{
	uint32_t n = sh->frames * 2u;
	if (sh->copy_mode == COPY_BYTE) {
		const uint8_t* p = reinterpret_cast<const uint8_t*>(slot->samples);
		size_t bytes = (size_t)n * sizeof(float);
		uint64_t sum = 0;
		for (size_t i = 0; i < bytes; i += 64)
			sum += p[i];
		sum += p[bytes - 1];
		return sum;
	}
	return (uint64_t)slot->samples[0] + (uint64_t)slot->samples[n - 1];
}

static void
publish_stamp(Slot* slot)
{
	/* After the payload, immediately before the doorbell. */
	slot->stamp_ns = now_ns();
	std::atomic_thread_fence(memory_order_release);
}

static int
cmp_u64(const void* a, const void* b)
{
	uint64_t x = *static_cast<const uint64_t*>(a);
	uint64_t y = *static_cast<const uint64_t*>(b);
	return (x > y) - (x < y);
}

static uint64_t
percentile(uint64_t* v, size_t n, int p)
{
	if (n == 0)
		return 0;
	size_t i = (n - 1) * (size_t)p / 100u;
	return v[i];
}

static double
timeval_sec(const struct timeval* tv)
{
	return (double)tv->tv_sec + (double)tv->tv_usec / 1000000.0;
}

static long
status_counter(const char* key)
{
	FILE* file = fopen("/proc/self/status", "r");
	if (file == NULL)
		return -1;
	char line[256];
	long value = -1;
	size_t keyLen = strlen(key);
	while (fgets(line, sizeof(line), file) != NULL) {
		if (strncmp(line, key, keyLen) == 0 && line[keyLen] == ':') {
			value = strtol(line + keyLen + 1, NULL, 10);
			break;
		}
	}
	fclose(file);
	return value;
}

static int
read_cpu(CpuSample* out)
{
	FILE* file = fopen("/proc/stat", "r");
	if (file == NULL)
		return -1;
	char line[512];
	if (fgets(line, sizeof(line), file) == NULL) {
		fclose(file);
		return -1;
	}
	fclose(file);
	/* cpu user nice system idle iowait irq softirq steal */
	unsigned long long user = 0, nice = 0, system = 0, idle = 0;
	unsigned long long iowait = 0, irq = 0, soft = 0, steal = 0;
	if (sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
			&user, &nice, &system, &idle, &iowait, &irq, &soft, &steal) < 4)
		return -1;
	unsigned long long total = user + nice + system + idle + iowait + irq
		+ soft + steal;
	out->total = total;
	out->busy = total - idle - iowait;
	return 0;
}

static void
record_sample(uint64_t* latency, uint64_t* arrival, size_t* count,
	size_t capacity, uint64_t stamp, uint64_t seen, uint64_t* sink,
	uint64_t touched)
{
	if (*count >= capacity)
		return;
	if (seen < stamp)
		latency[*count] = 0;
	else
		latency[*count] = seen - stamp;
	arrival[*count] = seen;
	*sink += touched;
	(*count)++;
}

static void
consumer_finish(int reportFd, uint64_t* latency, uint64_t* arrival,
	size_t count, uint64_t sink, uint64_t gaps, const struct rusage* before,
	const struct rusage* after, long vol0, long vol1, long invol0,
	long invol1, uint64_t wall0, int cpu, uint64_t period)
{
	struct rusage delta = *after;
	delta.ru_utime.tv_sec -= before->ru_utime.tv_sec;
	delta.ru_utime.tv_usec -= before->ru_utime.tv_usec;
	delta.ru_stime.tv_sec -= before->ru_stime.tv_sec;
	delta.ru_stime.tv_usec -= before->ru_stime.tv_usec;

	size_t usable = count > kWarmup ? count - kWarmup : 0;
	uint64_t* lat = latency + (count > kWarmup ? kWarmup : count);
	uint64_t* arr = arrival + (count > kWarmup ? kWarmup : count);

	uint64_t* jitter = NULL;
	size_t jn = 0;
	if (usable > 1) {
		jitter = static_cast<uint64_t*>(calloc(usable - 1, sizeof(uint64_t)));
		if (jitter != NULL) {
			for (size_t i = 1; i < usable; i++) {
				uint64_t dt = arr[i] - arr[i - 1];
				uint64_t err = dt > period ? dt - period : period - dt;
				jitter[jn++] = err;
			}
			qsort(jitter, jn, sizeof(uint64_t), cmp_u64);
		}
	}
	uint64_t* sorted = NULL;
	if (usable > 0) {
		sorted = static_cast<uint64_t*>(malloc(usable * sizeof(uint64_t)));
		if (sorted != NULL) {
			memcpy(sorted, lat, usable * sizeof(uint64_t));
			qsort(sorted, usable, sizeof(uint64_t), cmp_u64);
		}
	}

	uint64_t sum = 0;
	uint64_t maxLate = 0;
	if (usable > 1) {
		for (size_t i = 1; i < usable; i++) {
			uint64_t dt = arr[i] - arr[i - 1];
			if (dt > period && dt - period > maxLate)
				maxLate = dt - period;
		}
	}
	uint64_t latMax = 0, latMin = 0;
	if (sorted != NULL && usable > 0) {
		latMin = sorted[0];
		latMax = sorted[usable - 1];
		for (size_t i = 0; i < usable; i++)
			sum += lat[i];
	}

	/* Coarse latency histogram, microseconds, over the same window. */
	static const uint64_t kEdgesUs[] = {5, 10, 20, 50, 100, 200, 500, 1000};
	uint64_t buckets[9];
	memset(buckets, 0, sizeof(buckets));
	for (size_t i = 0; i < usable; i++) {
		uint64_t us = lat[i] / 1000ull;
		size_t b = 0;
		while (b < 8 && us >= kEdgesUs[b])
			b++;
		buckets[b]++;
	}

	dprintf(reportFd,
		"consumer_samples=%zu\n"
		"consumer_usable=%zu\n"
		"consumer_gaps=%" PRIu64 "\n"
		"consumer_sink=%" PRIu64 "\n"
		"consumer_cpu=%d\n"
		"consumer_wall_ns=%" PRIu64 "\n"
		"consumer_utime_s=%.6f\n"
		"consumer_stime_s=%.6f\n"
		"consumer_vol_ctxt=%ld\n"
		"consumer_invol_ctxt=%ld\n"
		"latency_min_ns=%" PRIu64 "\n"
		"latency_p50_ns=%" PRIu64 "\n"
		"latency_p99_ns=%" PRIu64 "\n"
		"latency_max_ns=%" PRIu64 "\n"
		"latency_mean_ns=%" PRIu64 "\n"
		"jitter_abs_p50_ns=%" PRIu64 "\n"
		"jitter_abs_p99_ns=%" PRIu64 "\n"
		"jitter_abs_max_ns=%" PRIu64 "\n"
		"jitter_late_max_ns=%" PRIu64 "\n"
		"hist_lt5us=%" PRIu64 "\n"
		"hist_lt10us=%" PRIu64 "\n"
		"hist_lt20us=%" PRIu64 "\n"
		"hist_lt50us=%" PRIu64 "\n"
		"hist_lt100us=%" PRIu64 "\n"
		"hist_lt200us=%" PRIu64 "\n"
		"hist_lt500us=%" PRIu64 "\n"
		"hist_lt1000us=%" PRIu64 "\n"
		"hist_ge1000us=%" PRIu64 "\n",
		count, usable, gaps, sink, cpu, now_ns() - wall0,
		timeval_sec(&delta.ru_utime), timeval_sec(&delta.ru_stime),
		vol1 - vol0, invol1 - invol0,
		latMin,
		sorted ? percentile(sorted, usable, 50) : 0,
		sorted ? percentile(sorted, usable, 99) : 0,
		latMax,
		usable ? sum / usable : 0,
		jitter ? percentile(jitter, jn, 50) : 0,
		jitter ? percentile(jitter, jn, 99) : 0,
		(jitter && jn) ? jitter[jn - 1] : 0,
		maxLate,
		buckets[0], buckets[1], buckets[2], buckets[3], buckets[4],
		buckets[5], buckets[6], buckets[7], buckets[8]);

	free(sorted);
	free(jitter);
}

static void
run_consumer(Shared* sh, int sock, int efd, int reportFd, size_t capacity)
{
	uint64_t* latency = static_cast<uint64_t*>(
		calloc(capacity, sizeof(uint64_t)));
	uint64_t* arrival = static_cast<uint64_t*>(
		calloc(capacity, sizeof(uint64_t)));
	if (latency == NULL || arrival == NULL)
		_exit(2);

	while (sh->start_ns.load(memory_order_acquire) == 0)
		;
	sleep_until(sh->start_ns.load(memory_order_acquire));

	sh->consumer_cpu = sched_getcpu();
	struct rusage before;
	getrusage(RUSAGE_SELF, &before);
	long vol0 = status_counter("voluntary_ctxt_switches");
	long invol0 = status_counter("nonvoluntary_ctxt_switches");
	uint64_t wall0 = now_ns();

	size_t count = 0;
	uint64_t sink = 0;
	uint64_t gaps = 0;
	uint64_t expect = 0;
	uint64_t rp = 0;
	/* Outlive a producer that is blocked on a full ring until the
	 * stream end, then sends the end marker. */
	const uint64_t end = sh->start_ns.load(memory_order_relaxed)
		+ sh->duration_ns + 3000000000ull;

	while (now_ns() < end) {
		if (sh->path == PATH_MSG) {
			Note note;
			ssize_t n = recv(sock, &note, sizeof(note), 0);
			if (n < 0) {
				if (errno == EINTR)
					continue;
				break;
			}
			uint64_t seen = now_ns();
			if (n != (ssize_t)sizeof(note))
				break;
			if (note.end)
				break;
			Slot* slot = slot_at(sh, note.index);
			std::atomic_thread_fence(memory_order_acquire);
			if (slot->seq != expect)
				gaps++;
			expect = slot->seq + 1;
			record_sample(latency, arrival, &count, capacity, slot->stamp_ns,
				seen, &sink, touch_slot(sh, slot));
			sh->slot_state[note.index].store(0, memory_order_release);
			sh->prod_futex.fetch_add(1, memory_order_release);
			futex_wake(&sh->prod_futex);
			continue;
		}

		uint64_t wp = sh->write_pos.load(memory_order_acquire);
		if (wp == rp) {
			if (sh->producer_done.load(memory_order_acquire))
				break;
			if (sh->path == PATH_POLL) {
				struct timespec ts;
				ts.tv_sec = 0;
				ts.tv_nsec = (long)kPollNs;
				nanosleep(&ts, NULL);
			} else if (sh->path == PATH_EVENTFD) {
				uint64_t value = 0;
				ssize_t n = read(efd, &value, sizeof(value));
				if (n < 0 && errno == EINTR)
					continue;
			} else {
				uint32_t ticket = sh->cons_futex.load(memory_order_acquire);
				wp = sh->write_pos.load(memory_order_acquire);
				if (wp == rp)
					futex_wait(&sh->cons_futex, ticket, 50);
			}
			continue;
		}

		uint64_t seen = now_ns();
		while (rp < wp && count < capacity) {
			Slot* slot = slot_at(sh, (uint32_t)(rp % kSlots));
			if (slot->seq != expect)
				gaps++;
			expect = slot->seq + 1;
			record_sample(latency, arrival, &count, capacity, slot->stamp_ns,
				seen, &sink, touch_slot(sh, slot));
			/* Later slots in this wake were already queued. Stamp them
			 * as observed at the same wake; the next loop iteration
			 * measures the following doorbell. */
			rp++;
			seen = now_ns();
		}
		sh->read_pos.store(rp, memory_order_release);
		sh->prod_futex.fetch_add(1, memory_order_release);
		futex_wake(&sh->prod_futex);
	}

	struct rusage after;
	getrusage(RUSAGE_SELF, &after);
	long vol1 = status_counter("voluntary_ctxt_switches");
	long invol1 = status_counter("nonvoluntary_ctxt_switches");
	consumer_finish(reportFd, latency, arrival, count, sink, gaps, &before,
		&after, vol0, vol1, invol0, invol1, wall0, sh->consumer_cpu,
		sh->period_ns);
	free(latency);
	free(arrival);
	_exit(0);
}

/* give_up is absolute CLOCK_MONOTONIC. Returns -1 if the ring stays full. */
static int
claim_slot(Shared* sh, uint32_t* index, uint64_t give_up)
{
	for (;;) {
		for (uint32_t i = 0; i < kSlots; i++) {
			uint32_t expected = 0;
			if (sh->slot_state[i].compare_exchange_strong(expected, 1,
					memory_order_acquire, memory_order_relaxed)) {
				*index = i;
				return 0;
			}
		}
		if (now_ns() >= give_up)
			return -1;
		uint32_t ticket = sh->prod_futex.load(memory_order_acquire);
		int full = 1;
		for (uint32_t i = 0; i < kSlots; i++) {
			if (sh->slot_state[i].load(memory_order_acquire) == 0) {
				full = 0;
				break;
			}
		}
		if (!full)
			continue;
		futex_wait(&sh->prod_futex, ticket, 20);
	}
}

static int
wait_for_space(Shared* sh, uint64_t wp, uint64_t give_up)
{
	for (;;) {
		uint64_t rp = sh->read_pos.load(memory_order_acquire);
		if (wp - rp < kSlots)
			return 0;
		if (now_ns() >= give_up)
			return -1;
		if (sh->path == PATH_POLL) {
			struct timespec ts;
			ts.tv_sec = 0;
			ts.tv_nsec = 500000; /* demux_worker full-ring sleep */
			nanosleep(&ts, NULL);
			continue;
		}
		uint32_t ticket = sh->prod_futex.load(memory_order_acquire);
		rp = sh->read_pos.load(memory_order_acquire);
		if (wp - rp < kSlots)
			return 0;
		futex_wait(&sh->prod_futex, ticket, 20);
	}
}

struct ProducerStats {
	uint64_t samples;
	uint64_t wall_ns;
	double utime_s;
	double stime_s;
	long vol_ctxt;
	long invol_ctxt;
	int cpu;
};

static void
run_producer(Shared* sh, int sock, int efd, ProducerStats* stats)
{
	memset(stats, 0, sizeof(*stats));
	while (sh->start_ns.load(memory_order_acquire) == 0)
		;
	uint64_t origin = sh->start_ns.load(memory_order_acquire);
	sleep_until(origin);
	sh->producer_cpu = sched_getcpu();
	stats->cpu = sh->producer_cpu;

	struct rusage before;
	getrusage(RUSAGE_SELF, &before);
	long vol0 = status_counter("voluntary_ctxt_switches");
	long invol0 = status_counter("nonvoluntary_ctxt_switches");
	uint64_t wall0 = now_ns();

	uint64_t produced = 0;
	uint64_t wp = 0;
	const uint64_t end = origin + sh->duration_ns;
	/* Backpressure may block, but not past the stream. The consumer
	 * stays up longer than this and reads the end marker. */
	const uint64_t give_up = end + 1000000000ull;
	for (uint64_t i = 0;; i++) {
		uint64_t deadline = origin + i * sh->period_ns;
		if (deadline >= end)
			break;
		sleep_until(deadline);
		if (now_ns() >= give_up)
			break;

		if (sh->path == PATH_MSG) {
			uint32_t index = 0;
			if (claim_slot(sh, &index, give_up) != 0)
				break;
			Slot* slot = slot_at(sh, index);
			fill_slot(sh, slot, produced);
			publish_stamp(slot);
			Note note;
			note.index = index;
			note.end = 0;
			ssize_t n = send(sock, &note, sizeof(note), MSG_NOSIGNAL);
			if (n != (ssize_t)sizeof(note))
				break;
		} else {
			if (wait_for_space(sh, wp, give_up) != 0)
				break;
			Slot* slot = slot_at(sh, (uint32_t)(wp % kSlots));
			fill_slot(sh, slot, produced);
			publish_stamp(slot);
			wp++;
			sh->write_pos.store(wp, memory_order_release);
			if (sh->path == PATH_EVENTFD) {
				uint64_t one = 1;
				ssize_t n = write(efd, &one, sizeof(one));
				if (n != (ssize_t)sizeof(one))
					break;
			} else if (sh->path == PATH_FUTEX) {
				sh->cons_futex.fetch_add(1, memory_order_release);
				futex_wake(&sh->cons_futex);
			}
		}
		produced++;
	}

	struct rusage after;
	getrusage(RUSAGE_SELF, &after);
	long vol1 = status_counter("voluntary_ctxt_switches");
	long invol1 = status_counter("nonvoluntary_ctxt_switches");
	stats->samples = produced;
	stats->wall_ns = now_ns() - wall0;
	stats->utime_s = timeval_sec(&after.ru_utime) - timeval_sec(&before.ru_utime);
	stats->stime_s = timeval_sec(&after.ru_stime) - timeval_sec(&before.ru_stime);
	stats->vol_ctxt = vol1 - vol0;
	stats->invol_ctxt = invol1 - invol0;

	if (sh->path == PATH_MSG) {
		Note note;
		note.index = 0;
		note.end = 1;
		ssize_t n = send(sock, &note, sizeof(note), MSG_NOSIGNAL);
		(void)n;
	} else {
		sh->producer_done.store(1, memory_order_release);
		if (sh->path == PATH_EVENTFD) {
			uint64_t one = 1;
			ssize_t n = write(efd, &one, sizeof(one));
			(void)n;
		} else if (sh->path == PATH_FUTEX) {
			sh->cons_futex.fetch_add(1, memory_order_release);
			futex_wake(&sh->cons_futex);
		}
	}
}

static int
generate_load_tree(const char* dir)
{
	if (mkdir(dir, 0755) != 0 && errno != EEXIST)
		return -1;
	char path[512];
	snprintf(path, sizeof(path), "%s/Makefile", dir);
	FILE* mk = fopen(path, "w");
	if (mk == NULL)
		return -1;
	fputs("CC=gcc\nCFLAGS=-O2\n"
		"OBJS=t0.o t1.o t2.o t3.o t4.o t5.o t6.o t7.o "
		"t8.o t9.o t10.o t11.o t12.o t13.o t14.o t15.o\n"
		"all: $(OBJS)\n"
		"%.o: %.c\n"
		"\t$(CC) $(CFLAGS) -c $< -o $@\n"
		"clean:\n"
		"\trm -f $(OBJS)\n", mk);
	fclose(mk);
	for (int file = 0; file < 16; file++) {
		snprintf(path, sizeof(path), "%s/t%d.c", dir, file);
		if (access(path, R_OK) == 0)
			continue;
		FILE* out = fopen(path, "w");
		if (out == NULL)
			return -1;
		for (int fn = 0; fn < 4000; fn++) {
			fprintf(out,
				"int t%d_%d(int x){return x*%d+%d;}\n",
				file, fn, (fn % 97) + 3, file + fn);
		}
		fclose(out);
	}
	return 0;
}

static pid_t
start_load(const char* dir)
{
	if (generate_load_tree(dir) != 0)
		return -1;
	pid_t pid = fork();
	if (pid < 0)
		return -1;
	if (pid == 0) {
		setpgid(0, 0);
		char command[640];
		snprintf(command, sizeof(command),
			"while true; do make -j%d -C '%s' clean all "
			">'%s/build.log' 2>&1 || exit 1; done",
			(int)sysconf(_SC_NPROCESSORS_ONLN), dir, dir);
		execl("/bin/sh", "sh", "-c", command, (char*)NULL);
		_exit(127);
	}
	setpgid(pid, pid);
	return pid;
}

static void
stop_load(pid_t pid)
{
	if (pid <= 0)
		return;
	kill(-pid, SIGTERM);
	int status = 0;
	for (int i = 0; i < 50; i++) {
		pid_t got = waitpid(-pid, &status, WNOHANG);
		if (got < 0)
			break;
		if (got == 0) {
			struct timespec ts = {0, 20000000};
			nanosleep(&ts, NULL);
			continue;
		}
	}
	kill(-pid, SIGKILL);
	while (waitpid(-pid, &status, WNOHANG) > 0)
		;
}

static const char*
path_name(int path)
{
	switch (path) {
		case PATH_MSG: return "msg";
		case PATH_EVENTFD: return "eventfd";
		case PATH_FUTEX: return "futex";
		case PATH_POLL: return "poll";
		default: return "unknown";
	}
}

static void
usage(void)
{
	fprintf(stderr,
		"usage: buffer_bench --path msg|eventfd|futex|poll "
		"--frames 256|1024 --seconds N [--load] [--copy byte]\n");
}

int
main(int argc, char** argv)
{
	int path = 0;
	uint32_t frames = 0;
	uint32_t seconds = 0;
	int load = 0;
	int copyMode = COPY_MEMCPY;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--path") == 0 && i + 1 < argc) {
			const char* name = argv[++i];
			if (strcmp(name, "msg") == 0)
				path = PATH_MSG;
			else if (strcmp(name, "eventfd") == 0)
				path = PATH_EVENTFD;
			else if (strcmp(name, "futex") == 0)
				path = PATH_FUTEX;
			else if (strcmp(name, "poll") == 0)
				path = PATH_POLL;
		} else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
			frames = (uint32_t)atoi(argv[++i]);
		} else if (strcmp(argv[i], "--seconds") == 0 && i + 1 < argc) {
			seconds = (uint32_t)atoi(argv[++i]);
		} else if (strcmp(argv[i], "--load") == 0) {
			load = 1;
		} else if (strcmp(argv[i], "--copy") == 0 && i + 1 < argc) {
			if (strcmp(argv[++i], "byte") == 0)
				copyMode = COPY_BYTE;
		} else {
			usage();
			return 2;
		}
	}
	if (path == 0 || (frames != 256 && frames != 1024) || seconds < 1) {
		usage();
		return 2;
	}

	uint32_t stride = (uint32_t)((sizeof(Slot) + (size_t)frames * 2u
		* sizeof(float) + 63u) & ~63u);
	uint32_t slotsOff = 4096;
	size_t bytes = (size_t)slotsOff + (size_t)kSlots * stride;

	int memfd = memfd_create("media-proto", MFD_CLOEXEC);
	if (memfd < 0) {
		perror("memfd_create");
		return 1;
	}
	if (ftruncate(memfd, (off_t)bytes) != 0) {
		perror("ftruncate");
		return 1;
	}
	void* map = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, memfd, 0);
	if (map == MAP_FAILED) {
		perror("mmap");
		return 1;
	}
	memset(map, 0, bytes);
	Shared* sh = static_cast<Shared*>(map);
	new (&sh->write_pos) std::atomic<uint64_t>(0);
	new (&sh->read_pos) std::atomic<uint64_t>(0);
	new (&sh->cons_futex) std::atomic<uint32_t>(0);
	new (&sh->prod_futex) std::atomic<uint32_t>(0);
	for (uint32_t i = 0; i < kSlots; i++)
		new (&sh->slot_state[i]) std::atomic<uint32_t>(0);
	new (&sh->start_ns) std::atomic<uint64_t>(0);
	new (&sh->producer_done) std::atomic<uint32_t>(0);
	sh->frames = frames;
	sh->slots = kSlots;
	sh->stride = stride;
	sh->slots_off = slotsOff;
	sh->period_ns = (uint64_t)frames * 1000000000ull / kSampleRate;
	sh->duration_ns = (uint64_t)seconds * 1000000000ull;
	sh->path = path;
	sh->copy_mode = copyMode;

	int socks[2] = {-1, -1};
	if (path == PATH_MSG) {
		if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, socks) != 0) {
			perror("socketpair");
			return 1;
		}
	}
	int efd = -1;
	if (path == PATH_EVENTFD) {
		/* Counter mode: one read clears every pending doorbell. */
		efd = eventfd(0, EFD_CLOEXEC);
		if (efd < 0) {
			perror("eventfd");
			return 1;
		}
	}

	pid_t loadPid = -1;
	if (load) {
		loadPid = start_load("/tmp/renku-media-proto-load");
		if (loadPid < 0) {
			fprintf(stderr, "load failed to start\n");
			return 1;
		}
		/* Let the compiler get going before the timed window. */
		struct timespec ts = {0, 300000000};
		nanosleep(&ts, NULL);
	}

	/* Created after the load child has exec'd. CLOEXEC so a later
	 * exec cannot hold the write end open and stall the report read. */
	int report[2];
	if (pipe2(report, O_CLOEXEC) != 0) {
		perror("pipe");
		stop_load(loadPid);
		return 1;
	}

	CpuSample cpu0;
	if (read_cpu(&cpu0) != 0) {
		cpu0.busy = 0;
		cpu0.total = 0;
	}

	pid_t child = fork();
	if (child < 0) {
		perror("fork");
		stop_load(loadPid);
		return 1;
	}
	if (child == 0) {
		close(report[0]);
		if (socks[0] >= 0)
			close(socks[0]);
		size_t capacity = (size_t)seconds * kSampleRate / frames + 128;
		run_consumer(sh, socks[1], efd, report[1], capacity);
	}
	close(report[1]);
	if (socks[1] >= 0)
		close(socks[1]);

	sh->start_ns.store(now_ns() + 50000000ull, memory_order_release);
	ProducerStats produced;
	run_producer(sh, socks[0], efd, &produced);

	char reportBuf[4096];
	size_t got = 0;
	while (got + 1 < sizeof(reportBuf)) {
		ssize_t n = read(report[0], reportBuf + got, sizeof(reportBuf) - 1 - got);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n == 0)
			break;
		got += (size_t)n;
	}
	reportBuf[got] = '\0';
	int status = 0;
	waitpid(child, &status, 0);

	CpuSample cpu1;
	if (read_cpu(&cpu1) != 0) {
		cpu1 = cpu0;
	}
	double busyPct = 0;
	if (cpu1.total > cpu0.total) {
		busyPct = 100.0 * (double)(cpu1.busy - cpu0.busy)
			/ (double)(cpu1.total - cpu0.total);
	}
	int loadAlive = 0;
	if (loadPid > 0) {
		int loadStatus = 0;
		pid_t done = waitpid(loadPid, &loadStatus, WNOHANG);
		loadAlive = done == 0;
	}
	stop_load(loadPid);

	double loadavg[3] = {0, 0, 0};
	getloadavg(loadavg, 3);
	struct rlimit rtprio;
	struct rlimit memlock;
	getrlimit(RLIMIT_RTPRIO, &rtprio);
	getrlimit(RLIMIT_MEMLOCK, &memlock);

	char host[128];
	if (gethostname(host, sizeof(host)) != 0)
		snprintf(host, sizeof(host), "unknown");

	printf("bench=media-proto\n");
	printf("host=%s\n", host);
	printf("path=%s\n", path_name(path));
	printf("copy=%s\n", copyMode == COPY_BYTE ? "byte" : "memcpy");
	printf("frames=%u\n", frames);
	printf("rate=%u\n", kSampleRate);
	printf("channels=2\n");
	printf("format=float32\n");
	printf("seconds=%u\n", seconds);
	printf("load=%d\n", load);
	printf("load_alive_at_end=%d\n", loadAlive);
	printf("period_ns=%" PRIu64 "\n", sh->period_ns);
	printf("slots=%u\n", kSlots);
	printf("sched=%d\n", sched_getscheduler(0));
	printf("rlimit_rtprio=%llu\n",
		(unsigned long long)rtprio.rlim_cur);
	printf("rlimit_memlock_kb=%llu\n",
		(unsigned long long)(memlock.rlim_cur / 1024ull));
	printf("nproc=%ld\n", sysconf(_SC_NPROCESSORS_ONLN));
	printf("loadavg_1=%.2f\n", loadavg[0]);
	printf("machine_busy_pct=%.2f\n", busyPct);
	printf("child_status=%d\n", status);
	printf("producer_samples=%" PRIu64 "\n", produced.samples);
	printf("producer_cpu=%d\n", produced.cpu);
	printf("producer_wall_ns=%" PRIu64 "\n", produced.wall_ns);
	printf("producer_utime_s=%.6f\n", produced.utime_s);
	printf("producer_stime_s=%.6f\n", produced.stime_s);
	printf("producer_vol_ctxt=%ld\n", produced.vol_ctxt);
	printf("producer_invol_ctxt=%ld\n", produced.invol_ctxt);
	fputs(reportBuf, stdout);
	printf("warmup_skipped=%u\n", kWarmup);
	printf("clock=CLOCK_MONOTONIC\n");
	printf("guest=none\n");
	return status == 0 ? 0 : 1;
}
