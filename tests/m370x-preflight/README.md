# PureDarwin Radeon R9 M370X — V0 bring-up candidate
Status: draft source candidate, not built as a kext, not installed, not tested on hardware. Hardware PCI device ID 1002:6821 corroborated on a real MacBookPro11,5 in macOS; Apple subsystem and BAR windows remain unverified under PureDarwin.

Base: pizzamoltobene/PureDarwin commit 0e59641d2b3c676192195c5d7a1b332f41ff1288.
Hardware expected: MacBookPro11,5 Apple Radeon R9 M370X, PCI 1002:6821 / subsystem 106b:0149, Cape Verde (GCN1). Confirm on the actual Mac before activation.

## Findings and scope
- Existing PDDRMradeon primary match excludes 6821. The pinned FreeBSD drm-kmod source c16de0f9fa84f70b9551f69fde837a7f3a73c0e9 includes the device as CHIP_VERDE; PureDarwin's Radeon source list already includes si.c, si_dma.c, si_dpm.c and si_smc.c.
- PDDRMamdgpu is compiled with DRM_AMDGPU_CIK but not DRM_AMDGPU_SI, so merely changing its PCI match will not enable Cape Verde. RADV needs amdgpu (not the older radeon DRM). This V0 is the shorter kernel/display bring-up route; a full accelerated desktop and Vulkan require separate validation and possibly a proper amdgpu SI port.
- Existing radeon firmware build only ships BARTS/TURKS/CAICOS and companion files. The V0 firmware list adds 17 Verde and common media firmware names, including revised-SMC and MC variants, all verified against upstream linux-firmware WHENCE. Nix package contents/build are still unverified.
- PCI resources: upstream radeon_device.c selects BAR2 for SI registers; BAR0 is its VRAM window. A BAR aperture is not total VRAM. Never fill in missing lengths from a guess.
- The existing PureDarwin shared KPI fallback sizes missing BARs by writing all ones with decoding off. For this particular dual-GPU Mac that is undesirable during display bring-up.
- Existing Radeon scanout code subtracts and adds unsigned addresses without guarding underflow/overflow.

## Candidate patches
1. M370X-V0.patch: exact PCI primary match, opt-in preflight for Apple subsystem, reject delayed attach and absent VRAM/MMIO descriptors before the driver opens the device; add firmware list. Normal existing Radeon IDs unchanged. The explicit 'pdm370x=1' boot argument is a design gate, NOT an instruction to enable it now.
2. M370X-safety-review.patch: separately review against the current local source because it touches shared PCI KPI (especially the Wi-Fi adaptation). For the exact M370X subsystem only, avoid sizing missing BARs by writing PCI config; correctly consume an unassigned 64-bit BAR pair. Also guard Radeon scanout address arithmetic. No changes to stock macOS or the installed PureDarwin image. Do not blindly replace the shared KPI/BootKC.

## Offline checks performed
- Both patches apply in dry-run against the pinned base inputs.
- 13 host C++ cases for eligibility/PCI resource checks; 10 host C cases for scanout arithmetic. All passed with -Wall -Wextra -Werror.
- 17 firmware names verified against upstream WHENCE-current; PCI ID verified in the pinned drm-kmod header.
- These checks do NOT compile the target kext, validate the runtime ABI, or prove graphics acceleration. No Nix/target SDK/toolchain in this cloud environment.

## Next gates before a first physical load
1. Match the local PureDarwin source branch, SDK, build tools, BootKC/AuxKC and previous Wi-Fi changes; keep all components and verified rollback. Compare the safety patch to the user's local PCI wrapper before building.
2. Collect read-only actual hardware: PCI IDs and assigned BAR descriptors, PCI config, GPU power state, selected display adapter, firmware/VBIOS availability, current DRM nodes and display pipeline. Check the Apple-specific GPU posting/VRAM-zero issue in upstream Linux discussion without blindly porting reset logic; no GMUX or power changes before evidence.
3. On a suitable build host: apply candidate patches to a separate worktree (no production modification), validate the full kext/firmware package (upstream flake attributes drm-radeon and radeon-firmware), inspect unresolved imports, shared KPI ABI, executable architecture, firmware payload and AuxKC dependencies.
4. Before enabling: take a verified independent backup and agree on a rollback boot path and one controlled boot. Do not disable devices or modify boot arguments without user approval.
5. Physical gates in order: synchronous attach and valid BARs → VBIOS/firmware → VRAM/GART+DMA mapping and mask → IRQ/fences → one ring command and verified completion → GEM buffer allocation/map/unmap → framebuffer/scanout and correct pixels → Wayland/Mesa OpenGL renderer (not llvmpipe) → repeated modeset/resize and prolonged load. Check error cleanup, suspend/resume, GPU temperature and Wi-Fi stability before claiming success. Keep the fallback display intact; user must be present for boot.
6. Only after KMS is stable plan amdgpu SI support for RADV/Vulkan, including full SI IP source list, firmware packaging, DRM ABI and device-specific posting behavior.

## Source references
- https://github.com/pizzamoltobene/PureDarwin/tree/0e59641d2b3c676192195c5d7a1b332f41ff1288
- https://github.com/freebsd/drm-kmod/tree/c16de0f9fa84f70b9551f69fde837a7f3a73c0e9
- https://gitlab.com/kernel-firmware/linux-firmware/-/blob/main/WHENCE
- https://docs.kernel.org/6.14/gpu/amdgpu/module-parameters.html
- https://docs.mesa3d.org/drivers/radv.html

The candidate is experimental and retains the upstream port's licenses and attribution.
