# M370X PCI probe log visibility correction

Physical test of the preceding probe-only build: the existing persisted
outer checkpoints recorded 06 at 138.410867 seconds, 07 at 162.418274 seconds,
and 08 at 165.418403 seconds. GOP remained usable, the shutdown marker
persisted, no panic variable was present, and the offline filesystem check
returned zero. The 24-second interval is consistent with the eight 3-second
diagnostic pauses, but the exact L9 return and L10 status were not recorded.

Root cause of absent log lines: the compatibility layer's printf calls
dprintf, which returns immediately absent fbsdkpi_debug. Change only the
eight M370X trace calls to the already existing unconditional kprintf
wrapper (pdos_log/IOLog). No global debug option, no change to probe logic,
sleep timing, cleanup, firmware, or hardware attach eligibility.

AppleClang/Xcode native compilation and offline paired KC validation passed:
16 AuxKC entries, 53,715 chained pointers, zero new non-binder unresolved
and zero unresolvable. Generic VirtualBox fixture booted to the GUI shell;
image-only forward and rollback hashes verified. This does not substitute
for a physical Radeon L9/L10 result.
