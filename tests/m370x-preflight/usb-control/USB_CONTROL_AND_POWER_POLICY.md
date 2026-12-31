# USB function-suspend, remote wake, address and extra-power policy

2026-12-31 native AppleClang/Xcode, isolated historical KC only.

* SetFunctionSuspendFeature uses standard OUT/interface SET_FEATURE
  FUNCTION_SUSPEND, interface number in the low index byte and the
  two defined suspend/remote-wake bits in the upper byte. Only SuperSpeed
  is supported; propagate controller errors and reject unexpected transfer
  length. This is a real request, not a simulated status.
* EnableRemoteWake reads the actual GET_STATUS result, checks the device
  capability and current enable state, then issues the feature request
  only if necessary. It does not request low-power suspend implicitly.
* SetAddress updates the device nub's cached address during initial
  enumeration, without issuing a second bus transaction. Invalid or
  active endpoint re-addressing is refused until an actual UIM
  re-enumeration implementation exists.
* Extra-power allocation is **not supported** by the present simple
  root-port stack. The documented RequestExtraPower result may be zero
  (refused); GetExtraPowerAllocated reads the existing expansion fields.
  ReturnExtraPower refuses nonzero releases of unreserved power and
  unsupported hub-wide messages. It never invents an extra power grant.
  This is a fail-closed API policy, not full hub power management.

Host-only tests extract the actual six method bodies:
`bash run-control-host-tests.sh PUREDARWIN_SOURCE_ROOT`.
Both ASan/UBSan checks passed: every 256 option value, request encoding,
speed and capability checks, detached, transport/length errors,
idempotent status, invalid/live address guard, conservative power
denial and query/return behavior. No physical USB commands were sent.
Reference public Xcode USB.h USBPowerRequestTypes values and surviving
project USBSpec.h definitions.

Build exit 0 using native CMake target IOUSBFamily; 434 exports,
all 411 historical exports retained. Final binary SHA-256
3d635ac61e46820a47d0ac18512d025962acbc7cb56ff7594a0164dda1ab48a3.

Historical complete paired KC build using prior opt-in forward KPI
diagnostic: 34 -> 22 non-binder unresolved records; 17 -> 11 panic
bindings; no new unresolved records. 16 AuxKC entries, 53,716 chained
pointers, zero unresolvable auxiliary pointers. Independent
verify-usbpolicy-kc.py checks all 13 reserved, 9 functional/policy
slots and shared trace-data pointer in finished historical KC, PASS.

Boot SHA-256 f05c0039faf68e70804566312fb24a0ff293eced4533772319597f5942f83d25
Aux SHA-256 2e6482fc20562be3c4279d724c38c1fed7286d8bd3d2ab0b57a9a939870cba1f

Remaining 9 USB bindings: GetDeviceInformation, model/location match,
open/close all interface pipes, SS MakePipe, real IOUSBPipeV2 metadata,
reopen/unlink pipes, remember/recreate streams; plus 2 KPI cpuset/IRQ
bindings. The absent IOUSBPipeV2 metaclass is particularly important
because even base IOUSBPipe Read/Write/Abort performs a dynamic cast.
A real class and supported controller paths are needed, not metadata
aliasing. No device, boot, OS or hardware state changed.
