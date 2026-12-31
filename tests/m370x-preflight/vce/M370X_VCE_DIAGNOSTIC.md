# M370X: isolate video encoding after first physical opt-in

The first physical Radeon opt-in produced a black display; the saved
kernel log nevertheless established successful hardware initialization:
local VBIOS validated, PCI ROM BAR untouched; 2048 MiB VRAM/GTT,
requested SI firmware, DPM, GART and MSI/IRQ initialized. Ring tests
0–7 passed, UVD and VCE hardware initialization succeeded, and IB tests
0–5 passed. The last recorded line is IB ring 5 (UVD) succeeded.
The captured journal has no subsequent result for VCE IB rings 6/7
or modeset. This is a hypothesis about the next stage, not proof of
a specific deadlock or a complete acceleration/display success.

The known-good physical GOP baseline was restored and byte-verified
from macOS; its firmware files remain present. No macOS EFI change.

A separate diagnostic flag, pdm370x_vce_defer=1, for exactly
1002:6821/106b:0149 defers optional VCE hardware encoding **before**
VCE BO/ring creation. This uses the existing SI VCE unavailable path:
has_vce is false, the VCE start, resume and fini paths skip it, and
userspace's VCE ring readiness remains false. No claim that rings 6/7
passed; GFX/compute/DMA/UVD paths are unmodified. Other devices and
the default without the flag retain normal behavior. Additional
M370X-only breadcrumbs identify each IB begin/return/unavailable
and entry/exit of modeset initialization.

- 7 exact-device and explicit-flag host tests passed under ASan/UBSan.
- New hunks apply to exact pinned drm-kmod source; resulting files match
  native build inputs.
- Native PDDRMradeon rebuilt; no new undefined names.
- Paired KC 16 aux entries, 53713 chained pointers, zero unresolved
  non-binder records and zero unresolvable pointers.
- BootKC remains identical to physical baseline:
  f8e3c42549d65aaed00107070115bd787d7aeb1f9ac9b15dc056d31d064810f9.
- Diagnostic AuxKC:
  de48e03dcdb739988fa2c45d7ac5dfcf1c002e503a5a6a7f6af6668d19a1a881.

The additional flag is solely for diagnosis and does not constitute
a production VCE fix. Confirm next physical attach/modeset and hardware
renderer separately; retain known-good fallback. No protected local
VBIOS payload, full machine logs, or private data are published.

Disposable VirtualBox boot with both flags reached root, matching loaded
KC UUID and GOP Wayland, with no panic signatures in the captured serial
log. The VM has no target GPU, so this verifies the boot envelope only.
