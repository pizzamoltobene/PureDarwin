# Radeon M370X LinuxKPI PCI probe-only diagnostic

Hardware: MacBookPro11,5, AMD 1002:6821, Apple subsystem 106b:0149.
The preceding control on the actual laptop reached S4/S5/S6, including driver
SYSINIT, and preserved the firmware framebuffer and responsive terminal. The
shutdown marker was persisted and the offline ext4 check exited zero. That
control did not invoke LinuxKPI PCI probing or hardware attach.

This probe runs with `pdm370x=1 pdm370x_delay=120 pdm370x_trace=1
pdm370x_pci_probe=1`, exclusive with the lock and SYSINIT-only probes. All
other GPUs and network drivers retain the normal attach path. The new branch
also checks the exact PCI and subsystem IDs, driver-record identity and delay.
A rejected M370X diagnostic never falls through to hardware attachment.

L1-L7 record the real init_pci, root allocation, registration, prepared PCI
resources, driver selection, and child setup. FreeBSD calls several Linux
DRM drivers "drmn"; identify Radeon by the exact driver registration pointer
recorded during its SYSINIT, not the common name. L8-L9 obtain Giant and
invoke the real newbus device_probe, then release Giant. No device_attach
or hardware driver probe occurs in this experiment. L10 reports cleanup and
status. The temporary LinuxKPI ivars are released via a registered callback
from the provider; only the diagnostic path uses that cleanup. Diagnostic
pauses are in the dedicated delayed worker outside Giant.

Success requires L6 (exact Radeon registration), L9 nonnegative result and
L10 status 0, with the original GOP image still usable. A continued black
screen or lost log is not a successful result. Passing is not evidence of
hardware initialization, KMS, modesetting, or accelerated rendering.

Built locally with AppleClang/Xcode (native CMake/Ninja) from the 2026.12.1
baseline: PDFreeBSDKPI, PDLinuxKPI, PDDRMradeon. The rebuilt LinuxKPI library
retained all original external exported symbols. Offline paired collection
validation reported 16 AuxKC entries, 53,715 chained pointers, and zero new
non-binder unresolved/unresolvable records. The VM smoke check uses a generic
VirtualBox display device; it does not emulate the target Radeon.
