# USB PipeV2, endpoint lifecycle and authoritative device information

2026-12-31, native Xcode AppleClang/CMake, historical KC validation only.

## Source work

- Actual IOUSBPipeV2 subclass and distinct libkern metaclass with the
  existing reserved vtable declarations implemented via standard XNU
  macros. No aliasing to the base class. The ordinary read/write/abort
  paths now have nonvirtual stream-zero helpers, preserving the previous
  transfer implementation and avoiding recursive dynamic-cast dispatch.
  The V2 path rejects unsupported nonzero stream IDs; no streams are
  allocated by the existing UIM. The SuperSpeed MakePipe overload
  constructs the real class, checks the companion inside the validated
  device-owned configuration and hands the supported descriptor fields
  to the actual controller OpenPipe. No fabricated transfer success.
- Shared pipe initialization no longer reads an unbounded adjacent
  companion. Companion lookup is bounded by the owned configuration;
  reject SuperSpeed isoc without a valid companion. Pipe open state is
  stored at the end of the privately allocated expansion data (no base
  vtable or existing field offset changes); closing and reopening
  perform the underlying UIM operation and update state only on success.
- IOUSBInterface creation validates configuration bounds, does not
  overwrite existing pipes or duplicate endpoint slots, uses V2 for
  SuperSpeed endpoints, reports failures; startup logs partial failures
  without pretending they succeeded. Close/unlink aborts then closes;
  unlink retains the pipe object; reopen does not duplicate open pipes.
  Stream-restore returns unsupported if actual streams were configured;
  none are supported by this controller. Device opens/closes attached
  interface pipes via the iterator.
- GetDeviceInformation queries real hub policy GetPortInformation,
  preserving the caller output on error. If no authoritative policy
  or port number is available, return unsupported rather than invent
  connected/internal/suspended flags.
- Location/model override implements the documented no-override match
  and strict exact match for the recognized numeric location array with
  device MacModel, or dictionary with locationID/MacModel. Unknown forms
  fail closed. Not a claim of supporting all legacy Apple override schemas.

## Evidence

`bash run-pipe-host-tests.sh PUREDARWIN_SOURCE_ROOT` extracts exact
method bodies from source and uses controlled test doubles only in the
host tests. ASan/UBSan PASS: stream-zero forwarding, all-stream abort,
unsupported stream IDs, descriptor getters, no fake stream creation;
unlink preserves references, reopen idempotence, close/release order,
failure propagation; hub information and strict location/model decisions.

Native IOUSBFamily build exit 0. All 411 historical exports preserved,
510 candidate exports. Actual candidate SHA-256
24f217b6e5d9b99c0ce65e4b5faa49c6f6be51d69bd440e4419ded723e2916f9.

Historical paired KC reconstruction with opt-in KPI forward diagnostic
exit 0, same 16 auxiliary entries and 53,716 chained pointers, zero
unresolvable auxiliary pointers. Nonbinder unresolved records 22 -> 4,
panic-fallback records 11 -> 2. No new unresolved records. All USB
undefined functional bindings handled by real supported operations or
documented unsupported/fail-closed behavior. The actual kernel
collection inspection verifies 13 reserved and 17 functional/policy
vtable slots, shared trace-data and distinct IOUSBPipeV2 metaclass with
the actual IOUSBPipe superclass. `verify-usbcomplete-kc.py` accepts
the previous forward-KPI BootKC, final BootKC, old/new USB binaries,
composite binary and kernel as arguments.

BootKC SHA-256 ab1975225a17c684e90009c2f7150aa1ca7768245ed0c76cda43c0a0edafd82d
AuxKC SHA-256 2152fb45acc3938afe38b204d40a1682db43616fd611c4a856219be9d57d8143

**Limits:** No actual USB transactions or hardware boot tested.
Physical I/O, concurrent close/reopen, controller tear-down failures,
SuperSpeed bandwidth quirks, unsupported stream hardware and real hub
policy integration still require device testing. The only remaining
historical unresolved symbols are cpuset_root and intr_setaffinity in
the Intel iwlwifi driver, not the Broadcom driver. No system changes.
