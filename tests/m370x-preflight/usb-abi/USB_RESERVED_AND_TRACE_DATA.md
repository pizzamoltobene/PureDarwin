# IOUSBFamily reserved ABI and trace data provider

2026-12-31, native Xcode 26.6 AppleClang build, isolated source/build tree.
Historical PureDarwin KC inputs only, not the installed system.

The historical IOUSBFamily imported fourteen of its own missing declarations:
13 reserved C++ vtable functions (IOUSBDevice 17–19 and IOUSBInterface
10–19), and the shared UInt32 gUSBStackDebugFlags. IOUSBCompositeDriver
also imported the flags. The original KC builder substituted the address
of panic even for the data import. This is not merely an optional code
path: reading a data variable via a function address is incorrect.

## Source changes

- Use the existing XNU OSMetaClassDefineReservedUnused macro for each
  matching reserved declaration; no class/header/vtable order changes.
  These reserved slots intentionally call reservedCalled if invoked, as
  specified by XNU. They are **not** implementations of functional USB
  methods and this does not make a call to a reserved slot safe.
- Define the existing C-linkage trace flag variable in IOUSBController.cpp,
  using its declared UInt32 type and the default zero (tracepoints off).
  This establishes real storage. It does not implement additional
  boot-argument/sysctl plumbing.

## Build and validation

Native CMake/Ninja target IOUSBFamily with AppleClang, existing matching
PureDarwin headers; exit 0. Historical exported global symbol set: 411;
candidate: 425; removed: 0, added: 14. New __bzero import resolved by
the historical kernel; old ___cxa_atexit import removed. The fourteen
target imports were removed. Candidate binary SHA-256:
6817f0913fb52601c8ff0e7bd6c858979f52f51718f899c820b7f5d9ea44fae3.

Historical paired KC reconstruction using the earlier opt-in KPI forward
diagnostic succeeds, same 16 AuxKC entries, 53,716 chained pointers,
zero unresolvable auxiliary pointers. Nonbinder unresolved log records
70 -> 40; panic-fallback binding records 35 -> 20. No additional
unresolved records. The 13 intentionally reserved class slots now point
to their proper implementations; two trace flag fallback records
are gone. No claim of working USB I/O is made.

Independent `verify-usb-abi.py REFERENCE_BOOT CANDIDATE_BOOT OLD_USB_BINARY
NEW_USB_BINARY COMPOSITE_BINARY KERNEL` checks 13 exact slots relative
to the previous vtable layout and the composite driver's data pointer.
All 14 checks passed. The composite GOT now points to real UInt32
storage (zero), not panic. Both pre-existing KPI forward targets
were verified again after layout changed.

BootKC SHA-256 aee70e0df2ad913598d6a354258e8bb24b4f5f9b1c5c0b26dc77cd146aa15951
AuxKC SHA-256 9470a246c9c513ec05c0232e5a09bb9581d945b11aedb052609510cf4329049b

Remaining: 18 actual USB functional/class bindings and 2 cpuset/interrupt
bindings. Implement actual endpoint descriptors, USB requests, pipe
lifecycle and power accounting from the surviving public headers and
driver contracts. Do not alias IOUSBPipeV2 metadata to a different class,
silently report success for unsupported operations, or invoke reserved
slots. No system files changed; no actual boot, keyboard or USB traffic
tested. Preserve the currently installed fallback and verify it before
any hardware test.
