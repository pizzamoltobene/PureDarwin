# Apple M370X routing after physical preflight (2026-12-31)

Physical PureDarwin confirmed PCI IOPCIDevice 1002:6821 with Apple subsystem
vendor 106b and VGA class 0300; its GOP drives the built-in screen.
Firmware resources reported in the physical boot log: prefetchable
0x80000000:0x10000000, memory 0xb0c00000:0x40000 and
0xb0c40000:0x20000, I/O 0x3000:0x100. These are preserved resource windows,
not proof of register mapping or VBIOS access. GOP waits for AMDGPU and
AMDGPU probes the device on the original installed system.

The existing Radeon personality exact device match/score 7000 outranks
generic AMDGPU score 6000, but a competing probe can still occur.
Reserve only the validated Apple 1002:6821/106b:0149 device for Radeon:
AMDGPU declines before touching hardware or writing shared probe status.
GOP waits for Radeon only when pdm370x=1, pdradeon is not zero,
pddrm_only is unset or 6821, and pddrm_delay is 0. Otherwise it retains
firmware display. Other AMD devices keep original AMDGPU behavior.
Existing handoff requires a published DRM framebuffer on the same PCI
provider; this change does not claim modeset or acceleration.

- 77 host policy assertions with ASan/UBSan passed.
- Native AMDGPU and GOP kexts built; AMDGPU has no new undefined names.
- Paired historical collection: 16 aux entries, 53713 pointer chains,
  zero unresolvable and zero non-binder unresolved records.
- Boot SHA256 f8e3c42549d65aaed00107070115bd787d7aeb1f9ac9b15dc056d31d064810f9.
- Aux SHA256 75532f2a18fa5a48f28215c6ca45a001d64fbad6c2a0d3f54c942bd54936884e.
- Disposable VM boot: XNU, ext4, launchd, matching KC UUID and GOP Wayland
  login reached, zero panic signatures in captured serial log.
- Physical current BootKC/AuxKC read-only acquisition verified the AuxKC
  hash independently against the physical command output. All 65 boot and
  16 aux embedded identifiers/order match; 61/65 boot and 10/16 aux embedded
  UUIDs match, including the existing Broadcom Wi-Fi driver UUID.
- Byte-exact old/new/old rollback rehearsed in isolated FAT/ext4 images,
  e2fsck -fn passes each time; source and candidate images retained.
  Physical disk remains unchanged. This is not a proof of physical restore.

First physical boot of the routed candidate must retain pdm370x disabled
(default); confirm normal GUI, Wi-Fi, keyboard and logs before opt-in.
No physical GPU initialization or GMUX/VBIOS availability has yet been
validated. Never alter macOS/OCLP ESP or the Mac's default startup device.
