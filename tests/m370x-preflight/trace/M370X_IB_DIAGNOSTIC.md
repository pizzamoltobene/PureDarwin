# M370X IB diagnostic — 2027-01-01
Target: MacBookPro11,5, AMD PCI 1002:6821, Apple subsystem 106b:0149.

Physical test (previous commit 3fb852c4): 2 GiB VRAM, GART, MSI, primary rings 0–4, IB rings 0–3 passed. Last trace IB4 begin at uptime 152.986582; no IB4 return. The begin marker preceded artificial 2-second diagnostic sleep, so this is not proof of a DMA hang. Previous test reached R2 with accel_working=1. Treat both as intermediate observations, not graphics acceleration proof.

Next candidate removes only the artificial 2-second sleep in the exact-target traced IB loop. Adds marker directly before radeon_ib_test; actual test, error handling, firmware policy, video rings deferred, R2 behavior unchanged. No faked fence completion or IRQ disable. Native AppleClang build succeeded; one existing _kmod_info alignment warning. Historical-input KC build: 16 Aux entries, 53,719 chained pointers, zero non-binder unresolved records. Boot KC unchanged from previous test. File-only installation/rollback fixture passed both directions with exact hashes and clean ext4. No live installation or physical acceleration test yet.

Previous black-screen recovery: reconstructed metadata image omitted six zero-link orphan extent-tree blocks; verified actual extents and copied only into disposable clone first. Clone journal replay, preen and read-only check passed. Authorized physical journal replay/preen completed clean; verified safe PCI-probe pair restored. No macOS changes.

Next physical trial: boot with previous experimental flags unchanged (120s delay, hardware tracing, UVD/VCE deferred), run existing watcher; observe IB0–4 begin/call/return, D7/D8, R2(A/B/C), modeset stages. If black screen persists, distinguish independent system heartbeat vs kernel stall before changing IRQ handling. No repeated blind reboots; return to verified safe pair after test. Hardware acceleration still unproven.
