# USB Endpoint Properties V3 ABI and descriptor acquisition

2026-12-31, native Xcode 26.6 AppleClang/CMake. Historical KC only.

The abbreviated PureDarwin IOUSBEndpointProperties declaration had the
same total size as the public SDK but different field offsets. Corrected
version 3 to the public packed 15-byte layout, including direction/number,
usage/sync, interval and packet size. All 14 field offsets, version and
size are asserted against Xcode public SDK and in the actual native
IOUSBInterface compilation. Documentation:
https://developer.apple.com/documentation/iokit/iousbendpointproperties
and the SDK's IOUSBLib.h GetEndpointPropertiesV3 contract (base raw packet
size before burst/mult multiplication).

Implemented actual GetEndpointPropertiesV3 from bounded endpoint lookup
and the immediate associated SuperSpeed companion descriptor, preserving
caller inputs, filling outputs on success. Handles full/high/SuperSpeed
base packet size, usage and synchronization type, high-speed mult and
isochronous bytes, SuperSpeed burst, streams exponent, mult and
bytes-per-interval. Unknown speed, UAS bulk pipe-ID semantics, and
extended SuperSpeedPlus isochronous companion features return unsupported.
This does not implement streaming I/O or UAS.

Hardened IOUSBController::CreateAndConfigureDevice: initialize each
request length result, require completed device and configuration header
transfers, validate actual allocated length, initialize buffer, require
exact full response and unchanged configuration header, validate every
descriptor's length before publishing. Reject malformed or truncated
buffers, rather than parsing uninitialized bytes. Existing XHCI/EHCI/OHCI
request implementations return wLenDone; actual-device regression still
required, particularly devices with quirks.

## Validation

`bash run-v3-host-tests.sh PUREDARWIN_SOURCE_ROOT`:
- SDK ABI compile PASS; exact same offset assertions in native compilation.
- V3 semantic helper: full/high/SuperSpeed, base size, burst/mult/streams,
  errors and unsupported types, 20,000 randomized inputs under ASan/UBSan.
- Descriptor validation helper: exact device/config lengths, stable header,
  malformed and truncated blobs, 20,000 randomized inputs under ASan/UBSan.
- Previous endpoint/status regression runner still PASS (20,000 prior
  randomized inputs and controlled GET_STATUS request test).

Native IOUSBFamily build after V3 and acquisition changes exit 0.
428 global defined symbols; all 411 historical exports retained.
Final binary SHA-256
2db093a2e47ad044ba566a86a0523d226f7c770323efab752c3129db5d0cc3b2.

Historical paired KC reconstruction exit 0 using scoped forward KPI
diagnostic; 36 -> 34 non-binder unresolved records, 18 -> 17 panic
bindings, no added unresolved records; auxiliary 16 entries and 53,716
chained pointers, zero unresolvable. Acquisition hardening creates no
new unresolved records. Actual KC vtable pointers for all 13 reserved
and 3 functional methods and shared trace-flags data all verified again
against the original unlinked symbols. Use
`verify-usbv3-kc.py REFERENCE_BOOT CANDIDATE_BOOT OLD_USB NEW_USB COMPOSITE KERNEL`.

Final BootKC SHA256 b136a23837b2db4ebe2b7d4b079d0c94615f72f18184d6f93e025d184faa8b4c
AuxKC SHA256 1b054dc44e2d2fd2c8e24e0a24db67a4ebd16dad7946392b792dcedeb61cb7e1

No system, bootloader or hardware state changed. The final 17 unresolved
bindings are 15 remaining real USB methods/class metadata and two KPI
cpuset/interrupt functions. No hardware success claimed.
