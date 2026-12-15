# SPDX-License-Identifier: BSD-2-Clause
# Probes for "CPUID Is Advisory". x86-64 Linux, GCC.
#   ./cpuid_free_probe                     # unprivileged
#   ./rdseed_stress [frac [TAG,FORM,SECS[,mem] ...]]
#   sudo ./rdseed_mask_toggle [show|set|clear]   # AMD MSR 0xC0011002[18]
CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra -std=gnu11
LDFLAGS ?= -static

PROGS := cpuid_free_probe rdseed_stress rdseed_mask_toggle

all: $(PROGS)

cpuid_free_probe: cpuid_free_probe.c rrmon.h rr_entropy_monitor.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

rdseed_stress: rdseed_stress.c
	$(CC) $(CFLAGS) -pthread -o $@ $< $(LDFLAGS)

rdseed_mask_toggle: rdseed_mask_toggle.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(PROGS)

.PHONY: all clean
