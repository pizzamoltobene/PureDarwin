# Native build on the 2026.12.1 hardware baseline

Source base: `111aea1a549e8a7df05f2bad6e38790393281016` (PureDarwin 2026.12.1). Separately adapted from draft PR #2 because the live development checkout has newer graphics code and local Wi-Fi changes. This branch contains **only GPU changes**, no Wi-Fi driver changes, firmware binaries or system installation.

## Verified on the Intel MacBookPro11,5

Read-only macOS IODeviceTree: AMD 1002:6821, subsystem 106b:0149. BAR0 assigned 64-bit prefetchable 256 MiB VRAM aperture; BAR2 256 KiB MMIO; not a claim that PureDarwin receives the same assignments. GPU table in cached drm-kmod contains CHIP_VERDE|RADEON_IS_MOBILITY|RADEON_NEW_MEMMAP. No device reset or register writes.

- 13 eligibility + 10 scanout-bound tests passed using Apple Clang; Info.plist lint passed.
- Native isolated CMake/Ninja/AppleClang 21.0, PureDarwin OSS SDK 26.5 and previously generated matching XNU headers: `PDDRMradeon.kext` and `PDFreeBSDKPI.kext` each compiled and linked for x86_64 MH_BUNDLE. Build-slice configuration reused the existing local DRM source and libSystem link stub; not a full Nix build or target KC link.
- First Radeon build exposed an absent implementation for the declared optional `IOFramebuffer::diagnoseReport`. Radeon subclass overrides it to explicitly return `kIOReturnUnsupported` in the experimental build; no fake successful diagnostics. Rebuild passed.
- Radeon: 828 undefined symbol names, 827 found in archived original boot providers and rebuilt shared KPI, sole remainder `dyld_stub_binder`. Shared KPI: 174 imports, 173 found, same remainder. The existing KC builder treats the special binder separately; actual relocations still need offline verification. Both native links warn about packed `_kmod_info` alignment; this is not a verified loadable KC.
- PDFreeBSDKPI old and new global defined symbol sets are identical (865 names). Archived Wi-Fi binary imports 131 symbols supplied by old FreeBSD KPI; all 131 remain available. Symbol surface equality is NOT proof of ABI or Wi-Fi runtime stability; original Wi-Fi checkout and boot collections were unmodified.

## Next gates

1. Verify the exact firmware names and licensed packaging on a case-sensitive target, including upper/lowercase Cape Verde variants. No firmware copied into this branch.
2. Offline KC link against the actual installed boot and auxiliary baseline, including existing Wi-Fi V4; reject unresolved functional imports or invalid relocations. Verify original boot and aux backup and rollback independently before proposing installation.
3. First hardware boot only with explicit consent and opt-in, verify logs, fallback and safe recovery; then KMS, DMA/fence/ring, Mesa, real hardware renderer and Wi-Fi regression checks. No installation or runtime success claimed.
