/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0 */
/*
 * rrmon.h - shared helpers for the x86 RDRAND/RDSEED correctness tests.
 *
 * These tests exercise layers 1 and 2 of the three-layer stack (the KVM
 * host patch and the rr_entropy_monitor guest module) WITHOUT rr.  A
 * monitored process that executes RDRAND/RDSEED receives a KVM-injected
 * #UD, which the kernel delivers as SIGILL.  The tests verify completeness
 * of that interception and the native architectural behaviour the eventual
 * rr substitution must reproduce.
 *
 * Provided here:
 *   rrmon_register()/rrmon_deregister() - ioctl control on the
 *       /dev/rr-entropy-monitor device (ptrace-attach permission; a
 *       process registering itself always suffices).
 *   cpu_has_rdrand()/cpu_has_rdseed()    - CPUID feature probes.
 *   A SIGILL/siglongjmp harness keyed on a per-thread escape buffer, so a
 *   single trapping instruction unwinds back to the test without killing
 *   the process.
 */
#ifndef RRMON_H
#define RRMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <setjmp.h>
#include <stdint.h>
#include <cpuid.h>
#include <sys/ioctl.h>

#include "rr_entropy_monitor.h"

/* CPUID.01H:ECX.RDRAND[bit 30], CPUID.07H:EBX.RDSEED[bit 18]. */
static inline int cpu_has_rdrand(void)
{
	unsigned int a, b, c, d;
	if (!__get_cpuid(1, &a, &b, &c, &d))
		return 0;
	return (c & (1u << 30)) != 0;
}

static inline int cpu_has_rdseed(void)
{
	unsigned int a, b, c, d;
	if (__get_cpuid_count(7, 0, &a, &b, &c, &d) == 0)
		return 0;
	return (b & (1u << 18)) != 0;
}

static inline int rrmon_ioctl_pid(unsigned long cmd, pid_t pid)
{
	int32_t arg = (int32_t)pid;
	int fd, ret = 0;

	fd = open(RRMON_DEVICE_PATH, O_RDWR);
	if (fd < 0) {
		fprintf(stderr, "open %s: %s\n", RRMON_DEVICE_PATH,
			strerror(errno));
		return -1;
	}
	if (ioctl(fd, cmd, &arg) < 0) {
		fprintf(stderr, "ioctl %s(%d): %s\n",
			cmd == RRMON_IOC_REGISTER ? "register" : "deregister",
			(int)pid, strerror(errno));
		ret = -1;
	}
	close(fd);
	return ret;
}

static inline int rrmon_register(pid_t pid)
{
	return rrmon_ioctl_pid(RRMON_IOC_REGISTER, pid);
}

static inline int rrmon_deregister(pid_t pid)
{
	return rrmon_ioctl_pid(RRMON_IOC_DEREGISTER, pid);
}

/*
 * SIGILL harness.
 *
 * rrmon_escape is per-thread: a synchronous SIGILL is delivered to the
 * thread that executed the trapping instruction, so each thread unwinds
 * into its own sigsetjmp frame.  rrmon_trapped is incremented once per
 * delivered SIGILL so callers can both detect the trap (via the
 * siglongjmp return value) and count occurrences.
 */
static __thread sigjmp_buf rrmon_escape;
static __thread volatile int rrmon_escape_armed;
static volatile sig_atomic_t rrmon_trapped;

static inline void rrmon_sigill_handler(int sig)
{
	(void)sig;
	rrmon_trapped++;
	if (rrmon_escape_armed) {
		rrmon_escape_armed = 0;
		siglongjmp(rrmon_escape, 1);
	}
	/* No escape armed: restore default and die loudly. */
	signal(SIGILL, SIG_DFL);
	raise(SIGILL);
}

static inline void rrmon_install_sigill(void)
{
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = rrmon_sigill_handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = SA_NODEFER;
	sigaction(SIGILL, &sa, NULL);
}

/*
 * Execute a single RDRAND / RDSEED once with the escape armed; return 1 if it
 * trapped (SIGILL delivered), 0 if it ran to completion.
 *
 * These live in their own (noinline) frame on purpose: keeping the sigsetjmp
 * out of the caller's frame means the caller's loop counters and accumulators
 * cannot be clobbered by the siglongjmp (the -Wclobbered hazard).  The unused
 * attribute suppresses -Wunused-function in TUs that do not call them.
 */
static __attribute__((noinline, unused)) int rrmon_rdrand_traps(void)
{
	uint64_t v = 0;
	int trapped;

	rrmon_escape_armed = 1;
	if (sigsetjmp(rrmon_escape, 1) == 0) {
		asm volatile("rdrand %0" : "=r"(v) : : "cc");
		trapped = 0;
	} else {
		trapped = 1;
	}
	rrmon_escape_armed = 0;
	return trapped;
}

static __attribute__((noinline, unused)) int rrmon_rdseed_traps(void)
{
	uint64_t v = 0;
	int trapped;

	rrmon_escape_armed = 1;
	if (sigsetjmp(rrmon_escape, 1) == 0) {
		asm volatile("rdseed %0" : "=r"(v) : : "cc");
		trapped = 0;
	} else {
		trapped = 1;
	}
	rrmon_escape_armed = 0;
	return trapped;
}

#endif /* RRMON_H */
