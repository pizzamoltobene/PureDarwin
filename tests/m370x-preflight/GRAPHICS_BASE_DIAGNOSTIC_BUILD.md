# IOGraphicsFamily optional diagnostic: isolated native build

2026-12-31 UTC. Source change: 96a83dae6708b3684cd82e848dd09a20ef291769.
This is a source and offline KC validation, not a runtime release.

The audited 7 strong consumer-symbol pairs for IOFramebuffer::diagnoseReport share one missing definition. A generic framebuffer has no vendor-specific diagnostic to provide; the existing declared virtual method now explicitly returns kIOReturnUnsupported without reading or modifying the opaque arguments. No ABI declaration or vtable slot was changed. The M370X-specific override remains unchanged.

A separate native tree and build directory (AppleClang 21.0.0, x86_64, pinned 26.5 SDK, existing XNU headers) built IOGraphicsFamily.kext: 15/15 tasks, successful. Binary SHA-256: 7add0ad9b71c84411628c69d6ac73d215295e29f942d625c6b41490d0004e83e. The linker still warns about packed kmod_info pointer alignment. The new method has an exact external text definition and disassembly returns 0xe00002c7 (kIOReturnUnsupported). All 1,017 former direct exports are retained; exactly one export added. One direct import added (__ZdlPv); three removed (__ZdlPvm, ___cxa_atexit, and the diagnostic method itself); this comparison against archived binary includes toolchain differences.

Rebuilt the complete 16-module historical-input AuxKC with this changed IOGraphicsFamily (all other candidate inputs unchanged):
- BootKC SHA-256 ded75c4b60c7db714de40affb2f1e0886f986a22dce80d19c7d239661a066559
- AuxKC SHA-256 a1f45d8fd3c80c9fb2c5e5db94c41478e3c44926629da0d28a248e2272b4f72c
- 53,717 chained pointers: 40,846 into AuxKC, 12,871 into BootKC, zero unresolvable chained pointers.
- 94 → 80 non-binder unresolved log occurrences (7 missing import records + 7 panic binds removed). No additional records or increases, including when keyed by consumer, symbol and log-kind. The previous 48 panic-bind messages become 41. Remaining USB, weak forward-binding, lzvn_decode, strstr and iwlwifi issues are not fixed by this change.

Actual installed hashes remain unknown. No boot, loading, hardware testing, system files, original checkout, boot options, keyboard, Wi-Fi or deployed services changed. Do not install this image as a tested release.