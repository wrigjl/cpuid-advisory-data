#!/bin/sh
# Bare-metal AMD: hide RDSEED via MSR 0xC0011002 bit 18, probe, restore.
cd ~/cpuid-probe
gcc -O2 -o rdseed_mask_toggle rdseed_mask_toggle.c || exit 1
LOADED=0; lsmod | grep -q '^msr ' || { sudo modprobe msr && LOADED=1; }
restore() { echo "##### RESTORE (set)"; sudo ./rdseed_mask_toggle set; \
  [ $LOADED = 1 ] && sudo modprobe -r msr; }
trap restore EXIT
echo "##### host: $(hostname) $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2) ucode $(grep -m1 microcode /proc/cpuinfo | cut -d: -f2) kernel $(uname -r)"
echo "##### BEFORE (show)"; sudo ./rdseed_mask_toggle show
echo "##### CLEAR"; sudo ./rdseed_mask_toggle clear || exit 1
echo "##### PROBE with bit hidden (unprivileged)"; ./cpuid_free_probe
echo "##### /proc/cpuinfo rdseed flag: $(grep -c -w rdseed /proc/cpuinfo) CPUs"
trap - EXIT; restore
echo "##### AFTER (show)"; sudo ./rdseed_mask_toggle show
echo "##### PROBE after restore"; ./cpuid_free_probe | head -3
echo "##### dmesg msr lines"; sudo dmesg | grep -i 'msr' | tail -3
