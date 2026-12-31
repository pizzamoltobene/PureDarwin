# x86_64 KPI forward binding diagnostic

2026-12-31, Xcode 26.6 native Clang build. This is a deliberately narrow
offline diagnostic, not a general linker implementation or deployable kernel
collection. Tested on **historical inputs**, not the installed PureDarwin V4.

The full reconstruction placed `org.puredarwin.kpi.freebsd` at
0xffffff8001c23000 and its immediate successor `org.puredarwin.kpi.linux` at
0xffffff8001d64000. The first module weakly imports
`_pd_lkpi_platform_attach` and `_pd_lkpi_platform_bsddev`; the second
exports both as external text symbols at offsets 0x3c110 and 0x3c870.
The single-pass kc-builder merges each provider only after linking it,
so the earlier consumer resolved both GOT and lazy pointers to panic.
Reordering the modules is not a sound fix when dependencies are circular.

## Scoped experiment

Apply `kc-builder-forward-diagnostic.patch` to the public BSD-3-Clause
kc-tools source at commit `05e5ed6a42533cfc4330559484e74b6dedeae51e`
(https://github.com/PureDarwin/kc-tools). The original license is included.
Build using Xcode Clang:
```sh
xcrun clang -std=c11 -D_DARWIN_C_SOURCE -O2 -Iinclude \
  src/kc_builder.c src/fileset.c src/auxkc.c lib/linker.c \
  lib/macho_view.c lib/plist.c lib/prelink.c -o kc-builder-forward
```

Use the exact historical input list from the preceding full reconstruction
with the additional flag `-pd-kpi-forward-test`. The experiment creates a
temporary symbol-table view only for the FreeBSD KPI consumer, computes the
adjacent Linux KPI's expected mapped address from the consumer's VM extent,
and inserts only the two known forward references. It checks x86_64, exact
adjacent bundle identities, unique provider definitions, no existing
symbol collision, and verifies the actual linked provider addresses
before emitting a collection. It neither suppresses other unresolved
symbols nor changes the global symbol table. The flag is opt-in; it
must not become an unconditional hard-coded production workaround.

## Evidence

- Flag off: output BootKC and AuxKC byte-identical to previous historical
  LZVN build.
- Flag on: full historical build exit 0, same 16 auxiliary entries and
  53,716 chained pointers (zero unresolvable in auxiliary chain check).
- Nonbinder unresolved log occurrences: 76 -> 70. Four panic-target
  binding records removed (39 -> 35), two undefined-symbol records removed.
  No new unresolved records.
- Missing adjacent provider: exit 1, no output file.
- `verify-forward-targets.py REFERENCE_BOOT CANDIDATE_BOOT KERNEL PDLINUXKPI_BINARY`
  independently checked the four exact GOT/lazy-slot absolute pointer values
  using the historical fileset and raw provider symbols. Both old pointers
  per symbol were 0xffffff8000acc4ee (panic); attach now points to
  0xffffff8001da0110, bsddev to 0xffffff8001da0870.
- BootKC differs in only 38 bytes: four pointer slots and the XML collection
  identifier; AuxKC differs in only 60 bytes, all UUID metadata. Neither
  layout nor other pointer values changed.
- Candidate BootKC SHA-256
  aa071051862648f5c9c32257aec5a8796aad65c9403ea6235dc89d151a5c0f1f;
  AuxKC SHA-256
  066e4d2d2598f2c37b829478123923df09740b48762a24d65dcbdcf103cf431c.

Remaining work: design a deterministic general multi-pass linker with
defined weak semantics, duplicate-symbol and provider/dependency checks;
investigate the remaining USB and cpuset/interrupt imports by their actual
API contracts. Verify exact installed-image inputs and recovery before
hardware testing. This experiment does not prove boot-time fixup processing,
device attachment, graphics acceleration, Wi-Fi or keyboard stability.
No system files or boot configuration changed.
