# M370X: SYSINIT-only control

The physical lock-only test completed P1–P5, including balanced shared
driver entry and exit at ~141 s and closing PCI ownership at ~144 s.
The firmware framebuffer and terminal remained responsive, recorded a
fresh userspace timestamp and the offline ext4 read-only fsck returned
zero after normal shutdown. This establishes the tested lock sequence
can complete without invoking Linux PCI attach; it does not rule out
intermittent contention.

FreeBSD documents ordered SYSINIT subsystem and order keys and
distinguishes driver registration from device detection/attach:
https://docs.freebsd.org/en/books/arch-handbook/sysinit/
PureDarwin documents its shared compatibility layer:
https://puredarwin.org/handbook/drivers/fbsdkpi.html
Native Linux PCI registration can probe matching devices immediately
(https://docs.kernel.org/PCI/pci.html), whereas the pinned PureDarwin
PD_LINUXKPI branch of linux_pci.c calls pd_lkpi_pci_driver_add, which
appends the driver to a list and sets a preparation callback. The actual
PCI probe is invoked later by pd_lkpi_init_hardware in the Radeon glue.
The shared pd_fbsd_attach_pci_device first calls pd_fbsd_init, then
invokes __haiku_init_hardware only on successful initialization.

New exclusive opt-in pdm370x_sysinit_probe=1 requires the existing exact
Apple target, experimental enable and nonzero delay. It cannot be
combined with pdm370x_lock_probe=1. The test acquires the existing shared
driver mutex, temporarily sets a diagnostic flag confined to the Radeon
kext, logs S3 and pauses for 3 seconds while that sleepable mutex is
held, then calls the original pd_fbsd_attach_pci_device API. The Radeon
hardware hook logs S4 and returns before pd_lkpi_init_hardware. The
test resets the flag, releases the shared lock and records S5/S6; an
unexpected non-null device is reported and not published. All normal
paths retain their previous behavior. No shared BootKC or ABI change.

S4/S5/S6 with a responsive system would establish the shared/driver
initialization reaches and exits the hook on this run; the later real
PCI probe/attach becomes the next differential test. If S4 is absent,
the shared source has a disabled TRACE_SYSINIT facility in
haiku/freebsd_network/sysinit.c which could be instrumented narrowly in
a follow-up build. Logs may still be lost in a global stall.

Native AppleClang Radeon build and previous host policy tests passed;
source ordering assertions checked the mutually exclusive gate, early
return and balanced lock. Paired KC audit: 16 auxiliary entries, 53715
chained pointers, zero non-binder unresolved and zero unresolvable.
BootKC unchanged. No physical SYSINIT-only result yet. This is not a
working hardware-accelerated driver.
