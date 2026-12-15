/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0 */
/*
 * rdseed_mask_toggle.c - show that the Zen 5 RDSEED CPUID mask is software.
 *
 * Linux's Zen 5 RDSEED fix (commit 607b9fb2ce24, init_amd_zen5()) hides
 * RDSEED by clearing bit 18 of MSR_AMD64_CPUID_FN_7 (0xC0011002), the AMD
 * override for CPUID.(EAX=7,ECX=0):EBX.  This tool reads, sets or clears
 * that bit on every online CPU and reports the raw CPUID bit afterwards,
 * so one can watch RDSEED reappear in CPUID with no reboot or microcode
 * change.
 *
 * usage: rdseed_mask_toggle [show|set|clear]   (default show)
 *
 * Needs root and the msr module (/dev/cpu/N/msr).  Setting the bit leaves
 * the kernel's own feature list (/proc/cpuinfo) unchanged; clear it again,
 * or reboot, to restore the kernel's mask.
 */
#define _GNU_SOURCE
#include <cpuid.h>
#include <fcntl.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define MSR_AMD64_CPUID_FN_7	0xC0011002
#define RDSEED_BIT		(1ULL << 18)

int main(int argc, char **argv)
{
	const char *op = argc > 1 ? argv[1] : "show";
	long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
	int rc = 0;

	if (strcmp(op, "show") && strcmp(op, "set") && strcmp(op, "clear")) {
		fprintf(stderr, "usage: %s [show|set|clear]\n", argv[0]);
		return 2;
	}

	for (long c = 0; c < ncpu; c++) {
		cpu_set_t s;
		char path[64];
		uint64_t before, want, after = 0;
		unsigned int a, b, cx, d;
		int fd;

		/* pin so CPUID and the MSR access both hit CPU c */
		CPU_ZERO(&s);
		CPU_SET(c, &s);
		if (sched_setaffinity(0, sizeof s, &s)) {
			perror("sched_setaffinity");
			return 1;
		}
		snprintf(path, sizeof path, "/dev/cpu/%ld/msr", c);
		fd = open(path, strcmp(op, "show") ? O_RDWR : O_RDONLY);
		if (fd < 0 || pread(fd, &before, 8, MSR_AMD64_CPUID_FN_7) != 8) {
			perror(path);
			return 1;
		}
		want = before;
		if (!strcmp(op, "set"))
			want |= RDSEED_BIT;
		else if (!strcmp(op, "clear"))
			want &= ~RDSEED_BIT;
		if (want != before &&
		    pwrite(fd, &want, 8, MSR_AMD64_CPUID_FN_7) != 8) {
			perror("wrmsr");
			rc = 1;
		}
		if (pread(fd, &after, 8, MSR_AMD64_CPUID_FN_7) != 8)
			rc = 1;
		close(fd);

		__cpuid_count(7, 0, a, b, cx, d);
		printf("cpu%-3ld msr before=%016llx after=%016llx "
		       "cpuid7.eax=%08x ebx=%08x rdseed=%u\n", c,
		       (unsigned long long)before, (unsigned long long)after,
		       a, b, (b >> 18) & 1);
	}
	return rc;
}
