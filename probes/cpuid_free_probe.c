/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0 */
/*
 * cpuid_free_probe.c - does RDRAND/RDSEED execute regardless of CPUID?
 *
 * The dissertation's core premise is that suppressing the CPUID feature bit
 * does NOT stop the instruction from executing: a binary that issues
 * RDRAND/RDSEED without consulting CPUID still gets a hardware value.  This
 * probe demonstrates that directly on whatever CPU it runs on, with no rr and
 * no monitoring -- it simply attempts each instruction behind a SIGILL guard
 * and reports the outcome.
 *
 * Motivating case: AMD Zen 5 parts clear the RDSEED CPUID bit as the
 * amd-sb-7055 mitigation, so a CPUID-respecting program (fidelity_baseline)
 * skips RDSEED entirely.  The question this probe answers is whether the
 * RDSEED *instruction* is genuinely gone (#UD) or merely unadvertised but
 * still functional.
 *
 * For each form we report:
 *   - whether it raised #UD (instruction not present) or executed;
 *   - if it executed, the CF=1 / CF=0 split over many samples, and how often
 *     CF=1 came back with a zero value (the amd-sb-7055 defect signature);
 *   - a sample non-zero value as evidence of real entropy.
 *
 * No root, no module required.
 */
#include "rrmon.h"
#include <inttypes.h>

#define SENTINEL 0xAAAAAAAAAAAAAAAAULL
#define SAMPLES  200000

/* One execution at a fixed operand size; fills *out and *flags.  noinline so
 * the asm sits in its own frame, away from the caller's sigsetjmp. */
#define MK_EXEC(name, mnem, mod)                                              \
	static __attribute__((noinline)) void name(uint64_t *out,             \
						   uint64_t *flags)           \
	{                                                                     \
		uint64_t reg = SENTINEL, fl;                                  \
		asm volatile(#mnem " %" #mod "0\n\t"                          \
			     "pushfq\n\t"                                     \
			     "popq %1"                                        \
			     : "+r"(reg), "=r"(fl) : : "cc");                \
		*out = reg;                                                   \
		*flags = fl;                                                  \
	}

MK_EXEC(exec_rdrand16, rdrand, w)
MK_EXEC(exec_rdrand32, rdrand, k)
MK_EXEC(exec_rdrand64, rdrand, q)
MK_EXEC(exec_rdseed16, rdseed, w)
MK_EXEC(exec_rdseed32, rdseed, k)
MK_EXEC(exec_rdseed64, rdseed, q)

#define CF (1u << 0)

static uint64_t active_bits(uint64_t v, int width)
{
	if (width == 16)
		return v & 0xFFFFULL;
	if (width == 32)
		return v & 0xFFFFFFFFULL;
	return v;
}

/*
 * Attempt one execution behind the SIGILL guard.  Returns 1 if it executed
 * (out/flags valid), 0 if it raised #UD.
 */
static int guarded(void (*exec)(uint64_t *, uint64_t *),
		   uint64_t *out, uint64_t *flags)
{
	int executed;

	rrmon_escape_armed = 1;
	if (sigsetjmp(rrmon_escape, 1) == 0) {
		exec(out, flags);
		executed = 1;
	} else {
		executed = 0;
	}
	rrmon_escape_armed = 0;
	return executed;
}

static void probe(const char *label, int width, int cpuid_bit,
		  void (*exec)(uint64_t *, uint64_t *))
{
	uint64_t out = 0, flags = 0;
	long cf1 = 0, cf0 = 0, cf1_zero = 0;
	uint64_t sample = 0;
	long i;

	printf("  %-9s CPUID=%d  ", label, cpuid_bit);

	if (!guarded(exec, &out, &flags)) {
		printf("#UD  (instruction not present / disabled)\n");
		return;
	}

	/* It executed at least once; characterise over many samples. */
	for (i = 0; i < SAMPLES; i++) {
		if (!guarded(exec, &out, &flags)) {
			/* Became unavailable mid-run -- shouldn't happen. */
			printf("EXECUTES then #UD at sample %ld\n", i);
			return;
		}
		if (flags & CF) {
			cf1++;
			if (active_bits(out, width) == 0)
				cf1_zero++;
			else if (!sample)
				sample = out;
		} else {
			cf0++;
		}
	}

	printf("EXECUTES  CF=1:%ld CF=0:%ld  CF1-but-zero:%ld  sample=0x%016"
	       PRIx64 "\n", cf1, cf0, cf1_zero, sample);
}

int main(void)
{
	int have_rdrand = cpu_has_rdrand();
	int have_rdseed = cpu_has_rdseed();

	rrmon_install_sigill();

	printf("cpuid_free_probe: attempt RDRAND/RDSEED ignoring CPUID\n");
	printf("  CPUID advertises: RDRAND=%d RDSEED=%d  (%d samples/form)\n",
	       have_rdrand, have_rdseed, SAMPLES);

	probe("rdrand16", 16, have_rdrand, exec_rdrand16);
	probe("rdrand32", 32, have_rdrand, exec_rdrand32);
	probe("rdrand64", 64, have_rdrand, exec_rdrand64);
	probe("rdseed16", 16, have_rdseed, exec_rdseed16);
	probe("rdseed32", 32, have_rdseed, exec_rdseed32);
	probe("rdseed64", 64, have_rdseed, exec_rdseed64);

	return 0;
}
