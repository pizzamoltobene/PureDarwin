# Physical test: shutdown guard + persistent watcher (2026-12-31)

Target MacBookPro11,5, Apple M370X 1002:6821 / 106b:0149. Installed exact guarded pair, delay 120s, UVD/VCE deferred. Watcher started 23:40:05 UTC. User reported black screen and no automatic shutdown after >7 minutes, returned to macOS without a further PD boot. Read-only capture after return: 565607-byte append-only log, 66 samples (0..65), last 23:42:20 UTC; no completion marker, no panic variable, ext4 needs_recovery. Persistent log and rolling log independently include same latest marker.

- H1–H5, A1–A7: exact PCI selection, Giant acquired, device_probe=20, LinuxKPI common PCI/DMA/hierarchy and callback completed.
- B1–B6: aperture conflict handling, DRM allocation, PCI enable call, KMS load entry; validated local VBIOS, 2048 MiB VRAM and GART, MSI IRQ init, five active ring tests succeeded.
- D4 ASIC init returned. IB0–4 returned 0, IB5–7 explicitly skipped (video defer). D7/D8 complete.
- 155.082361s: R2 radeon_device_init returned 0, accel_working=1. Seen in consecutive samples at 23:42:18 and 23:42:20 UTC. No R3, R4, or K markers. No observed modeset, display output, full DRM attach, or userspace GPU rendering. Driver's internal accel_working flag is not end-to-end acceleration proof.

Source immediately after R2 invokes pdos_sleep_us(3000000) then checks r=0, executes DRM_INFO then R3 and calls radeon_modeset_init. Therefore the final persisted marker does not establish that KMS itself hung. Candidate controls: eliminate only R2 diagnostic delay, use console-independent targeted pre/post markers (verify logging semantics), compare with existing persistent watcher. Consider asynchronous IRQ/scheduler/Giant interactions if failure precedes R3 repeatedly, but no unverified register changes or broad MSI disable. Keep recovery pair and physical opt-in. The watcher stopping does not distinguish whole-machine freeze from a blocked sample or sync; avoid claiming a panic.

No user/private ROMs, network data or full raw logs should be published.

## R2 no-pause candidate

The only hardware-path change removes the three-second diagnostic wait after R2. Added R2A just after R2, R2B before the pre-modeset DRM_INFO and R2C after it. Existing R3/R4/K markers and the after-R4 delay remain unchanged. No new hardware policy, no UVD/VCE policy changes. Native Xcode/AppleClang incremental build and complete KC assembly passed: 16 Aux entries, 53,719 chained pointers, no unresolved nonbinder records and zero unresolvable pointers. BootKC is byte-identical to the shutdown-guard candidate. This is a candidate control, not physical success.
