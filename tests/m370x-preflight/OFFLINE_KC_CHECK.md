# Offline KC comparison — 2026.12.1

This is a non-installing reconstruction from archived boot and aux inputs and the archived PDFBSDbwfm module. It is **not** proof that the currently installed V4 collections are identical, or that the new collection boots. The archived lists are incomplete relative to the full original collections.

| Check | Reference | Candidate |
|---|---:|---:|
| KC builder exit | 0 | 0 |
| Auxiliary kext count | 11 | 12 |
| Chained pointers | 10,036 | 14,136 |
| Unresolvable chained pointers (builder report) | 0 | 0 |
| Unique unresolved symbol names | 39 | 39 |
| Non-binder unresolved occurrences | 86 | 86 |

No new functional unresolved symbol names or occurrences; the Radeon section has only the special `dyld_stub_binder` name. Existing archive issues remain, including `_pd_lkpi_platform_attach` and `_pd_lkpi_platform_bsddev` in the shared KPI. The builder can substitute a panic trampoline for unresolved functions; successful exit alone is not a loadability test. Do not install these test KCs.

## Firmware
The pinned Nixpkgs package uses linux-firmware tag [20260622](https://gitlab.com/kernel-firmware/linux-firmware/-/tree/20260622). Its [WHENCE](https://gitlab.com/kernel-firmware/linux-firmware/-/blob/20260622/WHENCE) lists all 17 Cape Verde/legacy/media entries from the branch. The actual PCI revision 0x83 selects the `verde_k_smc.bin` path in the cached driver. Lowercase common-header firmware and uppercase raw firmware are distinct, not aliases. The existing macOS Nix volume is case-insensitive, so an ordinary unpack/copy there can silently overwrite case-distinct files. Stage separately and validate names/hashes, then build on a case-sensitive filesystem or create a case-preserving archive for the ext4 target. This branch contains no firmware binaries. Full payload/license/packaging verification remains in progress.

## Next
Confirm exact installed boot/aux contents and independent rollback before any real test. Fix or prove harmless baseline unresolved functions and validate every relevant relocation, current Wi-Fi stability, firmware and display fallback. No disk, boot or driver setting was altered.
