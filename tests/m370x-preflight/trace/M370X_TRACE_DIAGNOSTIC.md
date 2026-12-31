# M370X: persisted PCI/attach checkpoints

The fourth hardware trial (both optional video engines deferred, 45 s
delay) again blacked the screen. Its fresh alternating log files end at
38.9 s and 43.4 s, before the expected ~48 s attach. There is no evidence
that the UVD/VCE-deferred path itself was reached. Do not infer a ring or
display-specific failure from absent records.

Use the exact Apple PCI 1002:6821 / subsystem 106b:0149 and the existing
pdm370x opt-in, with pdm370x_delay=120 and pdm370x_trace=1. The previous
UVD/VCE-defer flags remain unchanged. The retained worker logs markers
01–08 at the PCI bus-master, memory and I/O enable boundaries, before
compatibility init, before shared driver entry, immediately before the
actual Linux attach, after the shared driver lock is released, and after
attachLinux returns. Seven checkpoints sleep 3 s in worker context outside
the shared Linux attach lock; marker 06 only logs with no added sleep.
No additional GPU register writes, device matches, security changes,
NVRAM writes or fake success conditions. Default behavior unchanged.
The original per-device lock still serializes shutdown against attach;
the diagnostic pauses add up to 21 s while holding that per-device lock.

The existing 2 s log saver may persist preceding checkpoints; persistence
is not guaranteed under a global lockup. In the physical session, after
GOP desktop appears, schedule a delayed graceful shutdown and a timestamp
marker on the local filesystem so a display-only blackout can be
distinguished from OS-wide loss of progress. Observe when the display
changes; do not blindly type if the screen is black.
Example, entered visibly before the countdown ends:
    sudo sh -c 'sleep 180; date >/var/log/gpualive; sync; shutdown -h now'
A valid new timestamp is evidence of userspace liveness, not proof the
shutdown completed or the graphics driver works. If missing it is not
conclusive (command could have failed). Do not expose SSH on public Wi-Fi.

Native AppleClang build and historical-input KC audit: 16 auxiliary kexts,
53,715 chained pointers, 0 non-binder unresolved, 0 unresolvable pointers;
BootKC identical to previous delayed diagnostic. Prior host policy tests
passed again. Source-order assertions checked the stage order and no new
sleep while holding shared attach lock. No hardware result yet.

Scratch-image install and rollback round trip passed with exact pair and all 19 firmware/ROM readbacks. The physical GPU has not yet run the trace build.
