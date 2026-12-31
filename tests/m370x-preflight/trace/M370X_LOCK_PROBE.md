# M370X: isolate the shared driver serialization path

In the 120-second physical trace, both fresh disk logs reached PCI I/O
enable completion (132.418598 s). The newer log reached Linux
compatibility init return (135.419626 s) and GOP reported that it was
retaining its framebuffer (135.561295 s). The next marker would follow
the driver record and shared attach-lock entry after a 3-second pause;
it was not persisted. The delayed userspace shutdown did not finish and
no fresh gpualive file was found by read-only lookup. A dirty journal and
asynchronous log writes make this inconclusive: do not claim the shared
lock itself is confirmed deadlocked or that the whole kernel froze.

Add explicit pdm370x_lock_probe=1, only within the existing exact Apple
target's validated delayed path, rejecting the probe flag without a
valid nonzero delay. Preserve the observed PCI enable order and the prior
trace checkpoints. In the probe-only worker path:
- P1: compatibility initialization returned
- P2: driver record constructed, before shared lock entry
- P3: shared record entered (no new sleep under the shared lock)
- P4: balanced leave returned; no PCI driver attach was attempted
- P5: PCI provider ownership closed; firmware framebuffer remains the
  intended fallback, no DRM device or acceleration reported

The real Linux driver is deliberately not invoked, and fDevice remains
NULL. The existing delayed attach cancellation and per-device lock
serialization remain. If this probe completes and userspace stays
responsive, the PCI enable sequence and shared lock path can succeed
under this tested configuration; next inspect actual pd_fbsd_attach_pci_device
initialization, SYSINIT and the Giant-locked probe/attach. If it stalls
before P4, distinguish record construction, shared lock, and log
persistence; the missing timestamp alone is not proof.

Native AppleClang kext built; historical KC audit: 16 aux entries,
53715 chained pointers, zero non-binder unresolved or unresolvable.
BootKC is unchanged. Source ordering assertions confirm balanced
enter/leave and no actual attach in the probe-only routine. Not tested
on physical GPU. Keep the verified baseline and restore after testing;
do not treat a probe-only pass as hardware acceleration.
