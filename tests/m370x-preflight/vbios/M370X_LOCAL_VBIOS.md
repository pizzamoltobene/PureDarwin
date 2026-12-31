# M370X: local, validated VBIOS without PCI ROM BAR probing

The installed baseline booted on the physical MacBookPro11,5: Radeon
1002:6821/106b:0149, BAR0 256 MiB, BAR2 256 KiB, AMDGPU skipped the exact
target and GOP remained functional. Keyboard and HTTPS (200) confirmed.
The physical root had no /Library/Firmware/radeon directory.

The same machine's firmware exposed a 64 KiB ATY,bin_image in macOS
IODeviceTree. Its declared x86 image is 61952 bytes with a valid checksum,
PCIR vendor/device, code type, final-image flag and bounded ATOM master
tables. This device-specific ROM is **not included in this repository**
and must never be substituted with an arbitrary online ROM.

The Radeon patch uses the existing request_firmware path only for the
validated Apple PCI identity, as radeon/AppleM370X-106b0149.rom. The kernel
checks the ROM bounds, header, IDs, format, checksum and master table
headers before copying. Missing/invalid firmware fails closed; no ATRM,
VRAM/platform/PCI ROM reader or ROM BAR relocation fallback is attempted
on that target. Other devices retain the normal Radeon BIOS search.
Firmware must be staged locally before enabling pdm370x=1.

- 17 synthetic validator cases and the actual private ROM passed ASan/UBSan.
- New hunk dry-run/applies to pinned drm-kmod Radeon source and exact
  compiled source matches. Native PDDRMradeon built and introduces no
  undefined symbol names relative to previous binary.
- Paired KC: 16 Aux entries, 53713 pointer chains, zero unresolvable and
  zero non-binder unresolved records.
- BootKC byte-identical to real working baseline:
  f8e3c42549d65aaed00107070115bd787d7aeb1f9ac9b15dc056d31d064810f9.
- AuxKC: 2598ca2b7d13ddf9b8e09387bb5cfa2f6f03fe4c576c9c1a598b59bf4f98400a.
- Isolated ext4 clone verified 19/19 exact case-sensitive readbacks:
  17 redistributable microcode files from pinned linux-firmware, license,
  same-machine private ROM. No payloads published. e2fsck -fn passed.
- Disposable VirtualBox smoke: pdm370x=1 reached XNU, root ext4, launchd,
  matching AuxKC UUID, GOP Wayland, zero panic signatures. VM does not
  contain an Apple Radeon; this is not a functional GPU attach test.

Physical opt-in is a separate test with the known-good GOP baseline
pair retained for recovery from macOS. Verify current disk identity,
hashes, offline ext4 consistency, firmware bytes and new pair before
reboot. Do not alter macOS EFI. No GPU acceleration claimed yet.
