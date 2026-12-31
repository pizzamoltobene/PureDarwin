# Bounded USB endpoint lookup and GET_STATUS

2026-12-31, native AppleClang/Xcode, historical KC input set only.
Two missing functional virtual methods are implemented:
GetEndpointProperties and GetInterfaceStatus.

GetEndpointProperties examines the device-owned configuration buffer,
using its allocated length and checking descriptor wTotalLength. It
selects the exact interface and alternate setting, matches endpoint
number and direction, validates descriptor sizes, rejects ambiguous
duplicate endpoints and returns raw little-endian wMaxPacketSize,
transfer type, interval. The caller's output is not modified on failure.
The missing endpoint error uses the same value as Apple's public
IOKit USB header (0xe0004057).

GetInterfaceStatus issues the standard IN interface GET_STATUS request,
with wValue=0, wIndex=interface number, length two. It propagates device
errors, rejects any transfer length different from two and updates
the caller's result only on success, decoding little-endian bytes.

## Verification

`bash run-host-tests.sh PUREDARWIN_SOURCE_ROOT` runs the exact header
parser and a host-only request test of the actual extracted method body
with a controlled device test double. AppleClang ASan/UBSan: both PASS;
valid alternate settings, direction, no output modification, duplicate
and malformed descriptors, every truncated prefix, 20,000 seeded random
inputs; exact USB request, endian decoding, null/detached, transport
error, short and oversized reply. These are not physical USB tests.

Native CMake/Ninja IOUSBFamily build exit 0; 427 exports, all 411 historical
exports preserved. SHA-256:
d49cbaadff4bd1a8e92f68833474a75539b4f0ba61f51fe315732947f31f7e21.

Historical KC reconstruction using the opt-in forward KPI diagnostic:
40 -> 36 non-binder unresolved log occurrences, 20 -> 18 panic bindings,
no new unresolved entries. All 16 AuxKC entries; 53,716 auxiliary chained
pointers, zero unresolvable. Actual embedded KC pointers for both
functional virtual slots target the exact exported methods; all 13
previous reserved-slot checks and composite trace-data pointer checks
still pass with verify-usb-endpoint-kc.py.

BootKC SHA-256 f8b5c4285258f9fb5b85f0a7dbfeb8b41fe2c32efd0733223c3bbe885a2f3cef
AuxKC SHA-256 de2e44d75eca4fa9edc9774d4d4edb464da5bb24ee91eec660f511db4877948d

## Outstanding constraints

The current PureDarwin USB.h abbreviated IOUSBEndpointProperties
layout swaps endpoint/direction and usage/sync fields, places interval
after wMaxPacketSize, while the installed Xcode SDK public header
defines direction, endpoint, transfer, usage, sync, interval, then
wMaxPacketSize and SuperSpeed fields. V3 must be corrected and compared
against public ABI version 3 before implementing it. Reference:
https://developer.apple.com/documentation/iokit/iousbendpointproperties.
Also harden initial descriptor acquisition against short transfers and
a changing second wTotalLength before general hardware testing; allocated
bounds alone do not prove initialized content. No installation or
actual keyboard/USB traffic validation.
