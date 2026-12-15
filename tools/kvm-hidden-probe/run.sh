#!/bin/sh
# Build the probe, run it natively, then in KVM guests with RDRAND/RDSEED
# hidden from CPUID.  No changes to the host beyond ~/cpuid-probe.
set -e
cd ~/cpuid-probe
gcc -O2 -static -o cpuid_free_probe cpuid_free_probe.c
gcc -O2 -static -o init init.c
rm -rf rootfs && mkdir rootfs && cp init cpuid_free_probe rootfs/
(cd rootfs && find . | cpio -o -H newc --quiet | gzip) > initrd.gz
K=/boot/vmlinuz-$(uname -r)
echo "##### host: $(hostname) $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2) ucode $(grep -m1 microcode /proc/cpuinfo | cut -d: -f2)"
echo "##### NATIVE"
./cpuid_free_probe
for CPU in host host,-rdseed host,-rdrand,-rdseed; do
  echo "##### KVM guest -cpu $CPU"
  sudo timeout 300 qemu-system-x86_64 -enable-kvm -cpu $CPU -m 512 -smp 1 \
    -kernel $K -initrd initrd.gz -append "console=ttyS0 quiet panic=-1" \
    -nographic -no-reboot -nic none 2>&1 | tr -d '\r' | grep -v '^\s*$' | grep -vE '^\[ *[0-9.]+\]'
done
