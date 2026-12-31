# Native Xcode Combine build preflight (2026-12-31)

Scope: Xcode 26.6 (17F113), Apple Swift 6.3.3 (swiftlang-6.3.3.1.3),
Intel x86_64, SDK 26.5. PureDarwin source baseline
`d24bd316e3d27f0270c80d1a91bad4111542bf79`; Combine source tree
`41c8db0ad8025bd0864399118a292f821e993d4b` (unchanged).
Reference libraries were extracted read-only from a historical
PureDarwin 25.5.0 root image, not from the current booted system.

## Results

- Importing the archived binary Combine.swiftmodule into Apple Swift failed:
  "compiled module was created by an older version of the compiler".
  Matching the 6.3.3 version string is insufficient for serialized modules.
- Compiled all 13 Combine source files with Xcode swiftc, without running a
  Nix build. Rebuilt the module and emitted public and private text interfaces.
- Compiled a typed consumer returning `Just<Int>` against the rebuilt module.
  Linked the consumer against the archived PureDarwin Combine and Swift runtime.
- Compiled the entire implementation into a native Mach-O object and linked it
  using archived PureDarwin library providers (no Apple runtime binaries).
  The resulting dylib has the original install name and compatibility version
  1.0.0. Public global defined symbol sets: archive 1684, candidate 1684,
  intersection 1684, removed 0, added 0.
- Host-only behavior test: 16/16 checks passed, using the same implementation
  object re-linked under a distinct local install name against the normal host
  runtime. Covered publishers, subjects, operator composition, ObservableObject
  and Published order, demand, and two layout checks. No system replacement.
- SwiftUI's archived interface still fails using native SDK headers: differences
  in CGFloat and CoreGraphics constants, FoundationEssentials visibility, and
  TaskExecutor availability. Build actual PureDarwin Clang modules and Swift
  overlays before attempting the full SwiftUI library.

Target-link SHA256:
- Combine-native.dylib: b6aded6eb0067b528201ef69fc3b8e3f05f2246099f0d173ff2b8186f2fa6629
- CombineProbe.dylib: 157f68a68e66471cbf4dcb11670cb146403039cc8817f5ad61da75e9bce5d6fe

## Limits

This is a native build and link preflight, not a target runtime test,
complete ABI compatibility proof or a new installed framework. Symbol
identity is necessary but not sufficient. No archive binaries, proprietary
SDK contents, application data or credentials are distributed. The next
stage is a target-header/module sysroot and target-only behavioral tests.

## Reproduction

Run `native-combine-preflight.py SOURCE_TREE ARCHIVE_ROOT PROVIDERS OUTPUT` on
a Mac with Xcode. ARCHIVE_ROOT contains the extracted target
`usr/lib/swift` and `System/Library/Frameworks/Combine.framework/Versions/A/Combine`;
PROVIDERS contains the matching target libSystem, libobjc and their
transitive dylibs. Use only an authorized target image; the script does not
install anything. It emits a local candidate, typed consumer, module files
and symbol-set comparison.

An initial Clang module test with 657 extracted PureDarwin headers also
identified the expected CoreGraphics → Foundation → CoreGraphics include
cycle. Applying the existing upstream sysroot recipe's CFCGTypes include
and NSGeometry cycle-breaking adjustments to the isolated header copies
made a CoreGraphics CGRect constructor syntax test pass with Xcode Clang.
This validates the header preparation step, not the full Swift overlay.
