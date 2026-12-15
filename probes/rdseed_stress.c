/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0 */
/*
 * rdseed_stress.c - try to trigger the AMD-SB-7055 defect
 * (16/32-bit RDSEED returning 0 with CF=1) under load.
 *
 * Follows the reported reproducer: per physical core, one thread
 * hammers RDSEED and its SMT sibling hammers a share of ~90% of RAM.
 * Ignores CPUID.  Each phase runs one instruction form on all
 * hammer threads for a fixed time and counts CF=1 results whose
 * active bits are zero.
 *
 * usage: rdseed_stress [mem_fraction [TAG,FORM,SECS[,mem] ...]]
 *   mem_fraction defaults to 0.90 of MemTotal; FORM is rdseed16,
 *   rdseed32, rdseed64 or rdrand32.
 */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

enum form { RDSEED16, RDSEED32, RDSEED64, RDRAND32 };
static const char *form_name[] = { "rdseed16", "rdseed32", "rdseed64",
				   "rdrand32" };

#define MAXCPU 256
static int ncores, sibling[MAXCPU];
static atomic_int phase_form = -1, phase_gen, quit_all, mem_on;
static atomic_long ready;

struct hstat { long tries, cf1, cf1zero; } __attribute__((aligned(64)));
static struct hstat hs[MAXCPU];

static inline int exec_form(int f, uint64_t *v)
{
	uint8_t cf;
	uint64_t r = 0;
	switch (f) {
	case RDSEED16: { uint16_t x; asm volatile("rdseed %0; setc %1"
			 : "=r"(x), "=qm"(cf) :: "cc"); r = x; break; }
	case RDSEED32: { uint32_t x; asm volatile("rdseed %0; setc %1"
			 : "=r"(x), "=qm"(cf) :: "cc"); r = x; break; }
	case RDSEED64: { asm volatile("rdseed %0; setc %1"
			 : "=r"(r), "=qm"(cf) :: "cc"); break; }
	default:       { uint32_t x; asm volatile("rdrand %0; setc %1"
			 : "=r"(x), "=qm"(cf) :: "cc"); r = x; break; }
	}
	*v = r;
	return cf;
}

static void pin(int cpu)
{
	cpu_set_t s;
	CPU_ZERO(&s);
	CPU_SET(cpu, &s);
	if (pthread_setaffinity_np(pthread_self(), sizeof s, &s)) {
		perror("affinity");
		exit(1);
	}
}

static void *hammer(void *arg)
{
	int cpu = (int)(long)arg, gen = 0;
	pin(cpu);
	while (!atomic_load(&quit_all)) {
		while (atomic_load(&phase_gen) == gen && !atomic_load(&quit_all))
			usleep(1000);
		if (atomic_load(&quit_all))
			break;
		gen = atomic_load(&phase_gen);
		int f = atomic_load(&phase_form);
		struct hstat s = { 0 };
		while (atomic_load_explicit(&phase_form, memory_order_relaxed)
		       == f) {
			uint64_t v;
			for (int i = 0; i < 1024; i++) {
				s.tries++;
				if (exec_form(f, &v)) {
					s.cf1++;
					if (v == 0)
						s.cf1zero++;
				}
			}
		}
		hs[cpu] = s;
		atomic_fetch_add(&ready, 1);
	}
	return NULL;
}

static size_t mem_share;

static void *eater(void *arg)
{
	int cpu = (int)(long)arg;
	pin(cpu);
	uint8_t *p = mmap(NULL, mem_share, PROT_READ | PROT_WRITE,
			  MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
	if (p == MAP_FAILED) {
		perror("mmap");
		exit(1);
	}
	memset(p, 0x5a, mem_share);
	atomic_fetch_add(&ready, 1);
	uint64_t x = 0x9e3779b97f4a7c15ULL ^ (uint64_t)cpu;
	size_t lines = mem_share / 64;
	while (!atomic_load_explicit(&quit_all, memory_order_relaxed)) {
		if (!atomic_load_explicit(&mem_on, memory_order_relaxed)) {
			usleep(1000);
			continue;
		}
		for (int i = 0; i < 4096; i++) {
			x ^= x << 13; x ^= x >> 7; x ^= x << 17;
			p[(x % lines) * 64] += 1;
		}
	}
	munmap(p, mem_share);
	return NULL;
}

static void run_phase(const char *tag, int f, int secs)
{
	memset(hs, 0, sizeof hs);
	atomic_store(&ready, 0);
	atomic_store(&phase_form, f);
	atomic_fetch_add(&phase_gen, 1);
	sleep(secs);
	atomic_store(&phase_form, -1);
	while (atomic_load(&ready) < ncores)
		usleep(1000);
	long t = 0, c = 0, z = 0;
	for (int i = 0; i < ncores; i++) {
		t += hs[i].tries; c += hs[i].cf1; z += hs[i].cf1zero;
	}
	double exp = f == RDSEED16 ? c / 65536.0 : c / 4294967296.0;
	printf("%-3s %-8s mem=%-3s %3ds tries=%ld cf1=%ld (%.1f%%) "
	       "cf1zero=%ld (%.4f%% of cf1; chance ~%.2f)\n",
	       tag, form_name[f], atomic_load(&mem_on) ? "on" : "off", secs,
	       t, c, 100.0 * c / (t ? t : 1), z, 100.0 * z / (c ? c : 1), exp);
	for (int i = 0; i < ncores; i++)
		if (hs[i].cf1zero && f != RDSEED16)
			printf("      cpu%d cf1zero=%ld of cf1=%ld\n", i,
			       hs[i].cf1zero, hs[i].cf1);
	fflush(stdout);
}

static int parse_form(const char *s)
{
	for (int f = 0; f < 4; f++)
		if (!strcmp(s, form_name[f]))
			return f;
	fprintf(stderr, "unknown form %s\n", s);
	exit(2);
}

int main(int argc, char **argv)
{
	double frac = argc > 1 ? atof(argv[1]) : 0.90;
	long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
	/* remaining args: TAG,FORM,SECS[,mem]; memory pressure starts at
	 * the first phase marked "mem" and stays on. */
	static const char *dflt[] = { "A0,rdseed32,30", "B1,rdseed32,60,mem",
		"B2,rdseed16,60,mem", "B3,rdseed64,60,mem",
		"B4,rdrand32,30,mem" };
	const char **sched = argc > 2 ? (const char **)argv + 2 : dflt;
	int nsched = argc > 2 ? argc - 2 : 5;
	long budget = 0;
	for (int i = 0; i < nsched; i++) {
		const char *c = strchr(sched[i], ',');
		c = c ? strchr(c + 1, ',') : NULL;
		budget += c ? atol(c + 1) : 0;
	}
	alarm(budget + 600);

	/* hammer on the lower sibling of each core, eater on the other */
	for (long c = 0; c < ncpu; c++) {
		char path[128];
		int a, b;
		snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%ld"
			 "/topology/thread_siblings_list", c);
		FILE *fp = fopen(path, "r");
		if (!fp || fscanf(fp, "%d%*[,-]%d", &a, &b) != 2) {
			fprintf(stderr, "no SMT sibling for cpu%ld\n", c);
			return 1;
		}
		fclose(fp);
		if (a == c)
			sibling[ncores++] = b;
	}
	size_t total = (size_t)sysconf(_SC_PHYS_PAGES) * sysconf(_SC_PAGESIZE);
	mem_share = (size_t)(total * frac) / ncores & ~(size_t)4095;
	printf("rdseed_stress: %d cores, %ld cpus, eaters %.1f GiB total "
	       "(%.0f%% of %.1f GiB), %d phases, %ld s\n", ncores, ncpu,
	       mem_share * (double)ncores / (1 << 30), frac * 100,
	       total / (double)(1 << 30), nsched, budget);
	fflush(stdout);

	pthread_t th[2 * MAXCPU];
	int neat = 0;
	for (int i = 0; i < ncores; i++)
		pthread_create(&th[i], NULL, hammer, (void *)(long)i);

	for (int i = 0; i < nsched; i++) {
		char tag[16], form[16], mem[8] = "";
		int secs;
		if (sscanf(sched[i], "%15[^,],%15[^,],%d,%7s", tag, form, &secs,
			   mem) < 3) {
			fprintf(stderr, "bad phase %s\n", sched[i]);
			return 2;
		}
		if (!strcmp(mem, "mem") && !neat) {
			atomic_store(&ready, 0);
			for (int j = 0; j < ncores; j++)
				pthread_create(&th[ncores + j], NULL, eater,
					       (void *)(long)sibling[j]);
			neat = ncores;
			while (atomic_load(&ready) < ncores)
				usleep(10000);
			atomic_store(&mem_on, 1);
			printf("    memory populated\n");
			fflush(stdout);
		}
		time_t now = time(NULL);
		char ts[16];
		strftime(ts, sizeof ts, "%H:%M:%S", localtime(&now));
		printf("%s ", ts);
		run_phase(tag, parse_form(form), secs);
	}

	atomic_store(&quit_all, 1);
	for (int i = 0; i < ncores + neat; i++)
		pthread_join(th[i], NULL);
	return 0;
}
