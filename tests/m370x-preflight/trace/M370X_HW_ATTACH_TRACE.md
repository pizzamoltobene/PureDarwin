# M370X actual hardware attach trace

The preceding physical control independently verified L6 exact Radeon
registration, L9 positive device_probe result 20, and L10 cleanup status 0,
with GOP still responsive. Offline ext4 verification was clean, no panic
record. Thus the known-good PCI-only pair is the immediate rollback target.

This is an explicitly opted-in hardware test, **not** the safe probe-only
control. Set pdm370x=1, pdm370x_delay=120, pdm370x_trace=1,
pdm370x_hw_trace=1. Do not set the PCI-only, SYSINIT or lock probe arguments.
The test preserves the earlier separately opt-in UVD and VCE deferrals.
It may blank/freeze the machine; do not activate without a verified rollback.

H1-H7 trace shared root/probe/attach and Giant; A1-A11 trace the LinuxKPI
common PCI initialization, DMA, bridge hierarchy and the real driver callback.
B1-B13 trace Radeon PCI probe, aperture, DRM allocation and registration,
client and framebuffer registration. R1-R7 trace the KMS load boundary,
D1-D8 ASIC setup/hardware init, audio and IB calls; IB begin/result logs
each actual-ready ring; K1-K14 trace mode configuration, I2C, CRTC,
encoder/connector, ATOM encoder and PLL, hotplug, audio, polling and power
management. The exact target registration pointer and PCI/subsystem ID
gate the trace; the shared active flag is set only while the delayed
worker executes device_attach. No diagnostic trace/delay on normal
runtime resumes. Targeted messages use unconditional kernel logging.
Short pauses before Giant, before ready IB tests and between completed
device init and modeset, plus after modeset, are for persistence of
diagnostic boundaries, not performance estimates. No spinlock is held
at these explicit sleep points.

Native Xcode/AppleClang paired build resolved all 16 AuxKC entries and
53,718 chained pointers (zero new unresolved/nonbinder/unresolvable).
The drm-kmod patch tail and new patch were applied in an isolated
source fixture and all resulting traced Radeon sources compared byte for
byte with the native overlays. The generic VM smoke test does not emulate
1002:6821. No physical acceleration or display result is claimed before
the actual laptop test.
