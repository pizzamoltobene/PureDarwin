# Intel Mac daily-driver roadmap

This is a fork-specific development plan for PureDarwin on MacBookPro11,5.
PureDarwin and its upstream components retain their original attribution and
licenses (see [NOTICE](NOTICE)). The goal is a reproducible, reliable system,
not merely a successful boot or a screenshot.

## Baseline and acceptance

| Component | Observed | Required before stable release |
| --- | --- | --- |
| Boot, keyboard, storage | Real-device boot demonstrated | Repeated cold/warm boots, tested recovery and unchanged host macOS |
| BCM43602 Wi-Fi | Scan, associate, HTTPS demonstrated; later RX allocation panic | Reconnect, reboot persistence, sustained traffic, RX allocation and failure-path regression tests |
| Radeon R9 M370X | Preflight candidate: 23 isolated host tests passed | Build, match physical PCI and subsystem IDs, verify BARs, firmware, DMA, interrupts, ring/fence, scanout and hardware-rendered workload |
| Desktop | Desktop session runs | Input, screen modes, brightness, application stability |
| Codex | CLI execution and remote pairing demonstrated | Repeatable login/reconnect, desktop compatibility and separate remote-computer registration |
| Audio and power | Not yet validated for this baseline | Playback/recording, battery, thermal limits, sleep/wake |
| Updates | Experimental manual iteration | Pinned source, reproducible build, image and collection hashes, tested rollback |

## Development phases

1. **Establish the reproducible baseline.** Record source commit, toolchain,
   hardware IDs, build recipe, kernel collection/image hashes and sanitized
   diagnostic summaries. Preserve a known-good image before every hardware
   test. Keep locally generated artifacts and credentials out of git.
2. **Make Wi-Fi stable.** Reproduce the receive path panic and inspect buffer
   allocation, ownership, capacity, alignment, refill and error cleanup.
   Prove the fix with isolated allocation tests and sustained real-device
   traffic; boot and HTTPS alone do not establish stability.
3. **Bring up Radeon acceleration.** Reuse the existing open-source
   PDDRMradeon/FreeBSD DRM implementation rather than inventing a second
   driver. Validate the exact device and subsystem, BAR lengths, firmware
   provenance and reset behavior. Advance from read-only preflight through
   ring/fence and scanout to acceleration. Explicitly identify the renderer;
   software rendering is not an acceleration pass. Validate the Wi-Fi path
   after shared compatibility-layer changes.
4. **Complete platform integration.** Verify audio, input, display, storage,
   thermal behavior and power management individually. Fix application
   compatibility using standalone reproductions and narrowly scoped source
   patches; do not disable application protections.
5. **Ship repeatable updates.** Use the repository's supported Nix build
   workflow, pin revisions, publish candidate manifests and checksums, and
   document installation and rollback. Promote a candidate only after
   applicable automated and hardware tests pass.

## Change workflow

- Keep `main` as the baseline; use one focused branch and draft pull request
  per change. Track failures and progress as issues when enabled, otherwise
  in this checklist and PRs.
- Read [CONTRIBUTING.md](CONTRIBUTING.md), [CODING_STYLE.md](CODING_STYLE.md)
  and file-level licenses. Use documented open-source references; do not
  publish proprietary code, extracted Apple binaries, private logs or keys.
- Each PR records problem, expected behavior, affected hardware, source
  provenance, tests run and results, unverified cases, and rollback steps.
  A simulated or host test is not a real-device test.
- Keep unsafe experiments opt-in and separate from stable releases. Kernel
  collection, EFI, partition and firmware activation require a verified
  recovery path and explicit operator approval.
- Do not disable input, networking, thermal protections or other working
  services to make an experimental change appear successful.
- No force pushes, arbitrary upstream submissions, or unverified claims.

## Initial backlog

- [ ] Baseline manifest and recovery runbook
- [ ] Wi-Fi RX allocator panic reproduction and repair
- [ ] M370X V0 preflight build and review
- [ ] M370X hardware bring-up and renderer verification
- [ ] Hardware regression matrix
- [ ] Application compatibility and remote access
- [ ] Candidate release pipeline and update/rollback documentation

Status: development plan; no new hardware or release validation performed
by this documentation change.
