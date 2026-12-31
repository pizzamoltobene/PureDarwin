# M370X: separate the optional UVD decoder from GFX/KMS bring-up

The delayed physical attach produced two fresh boot logs. GOP display and
networking were available before the Radeon attach. The 45-second diagnostic
countdown completed; the Radeon local VBIOS loaded successfully and the
explicit VCE-defer flag was honored. Hardware ring tests 0–5 passed; UVD
initialization succeeded. IB tests 0–4 passed. The last persisted entry
was the beginning of the ring 5 (UVD) IB test, with no later result or
modeset entry. The screen went black. The earlier immediate physical test
had recorded successful UVD IB completion, so the last log entry does
not prove a particular deadlock.

The UVD IB test changes UVD clocks, submits create/destroy messages, waits
on a fence, and resets the UVD clocks. We isolate that optional engine with
a new explicit pdm370x_uvd_defer=1 boot argument on exactly PCI
1002:6821/106b:0149. At the start of SI initialization, before BIOS/BO/clock
setup, this sets has_uvd false, using the existing unsupported-UVD path.
UVD resources are not initialized; start/resume/fini, clock-gating and ring
setup check has_uvd. Userspace reports UVD ring readiness false, not a
fabricated pass. VCE-defer and the delay remain separate flags. GFX,
compute and DMA paths are not altered, and ordinary behavior is unchanged
without the new flag or on another device.

The physical baseline was restored after each test. The Ext4 journal was
dirty after the forced reboot; repaired metadata and rollback were separately
verified. Do not use dirty filesystems for boot collection replacement.

Validation:
- 96 exact-device and independent opt-in policy combinations under ASan/UBSan.
- The new hunk applied to the exact previous SI source and matched the
  compiled input byte-for-byte.
- Native Radeon build completed, historical paired KC check has 16 aux
  entries, 53,715 chained pointers, zero non-binder unresolved entries,
  zero unresolvable pointers.
- BootKC identical to the delayed-test candidate; only AuxKC changes.
- This build has not yet been exercised on the physical GPU; the other
  tests are not proof of acceleration, successful modesetting, or a
  production-quality media capability.

Next test: explicitly activate both media-defer flags and retain the delayed
attach. Look for skipped rings 5–7 followed by modeset entry/return and a
real display handoff. Verify hardware renderer separately.
