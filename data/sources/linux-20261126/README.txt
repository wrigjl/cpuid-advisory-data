Linux sources for the masking and KVM claims, retrieved 2026-11-26.
master = torvalds/linux 9437ee8b6cf607e883b36e44bd755968daaebd48
(2026-11-26); v6.12.118 = gregkh/linux tag (kernel on moira/kiriko KVM hosts).

MSR
- arch/x86/include/asm/msr-index.h: MSR_AMD64_CPUID_FN_7 = 0xc0011002.
- master-amd.c: init_amd_zen2 clears bit 18 on Cyan Skillfish (model 47h
  stepping 0); init_amd_zen5 clears X86_FEATURE_RDSEED and bit 18 when
  x86_match_min_microcode_rev(zen5_rdseed_microcode) fails, printing
  "RDSEED32 is broken. Disabling the corresponding CPUID bit."
- zen5_rdseed_microcode (master), family 1Ah model/stepping -> min rev:
  02/1 0b00215a, 08/1 0b008121, 11/0 0b101054, 24/0 0b204037,
  44/0 0b404035, 44/1 0b404108, 60/0 0b600037, 68/0 0b608038, 70/0 0b700037.
  History: 607b9fb2ce24 (2025-10-28, 02/1 and 11/0 only);
  f1fdffe0afea (2025-11-04, missing terminator);
  e1a97a627cd0 (2025-11-14, Limonciello: the other seven models, citing
  AMD-SB-7055 and linux-firmware 6167e5566900). No later change to the list.
  v6.12.118-amd.c carries the same nine revisions as a switch in
  check_rdseed_microcode(). ilari (44/0, ucode 0xb404024) < 0b404035: masked.

KVM (identical in master and v6.12.118)
- vmx.c vmx_secondary_exec_control():
    vmx_adjust_sec_exec_exiting(vmx, &exec_control, rdrand, RDRAND);
    vmx_adjust_sec_exec_exiting(vmx, &exec_control, rdseed, RDSEED);
  vmx_adjust_secondary_exec_control() keeps an exiting control set when
  the feature is NOT exposed to the guest ("enabled == exiting" clears it).
- vmx.c exit handlers: [EXIT_REASON_RDRAND] and [EXIT_REASON_RDSEED] =
  kvm_handle_invalid_op, which (x86.c) is kvm_queue_exception(vcpu, UD_VECTOR).
  So hiding the bit from a VMX guest makes every execution #UD.
- svm/svm.c (v6.12.118): no reference to rdrand/rdseed at all.
