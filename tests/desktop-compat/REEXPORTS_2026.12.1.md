# Runtime reexports: Intel target milestone

Release source baseline: `111aea1a549e8a7df05f2bad6e38790393281016` (PureDarwin 2026.12.1). This source branch is intentionally separate from the source-only diagnostic [draft PR #3](https://github.com/pizzamoltobene/PureDarwin/pull/3), whose main-branch base differs from the deployed target.

## Verified on real hardware, 2026-12-31 UTC

- PureDarwin 25.5.0: native x86_64 helper depends on 11 absent mandatory library paths and seven weak paths. The eleven mandatory providers have 40 strong and two weak imports.
- Exact live exports from libswiftDarwin resolve all six DarwinFoundation imports, and CoreLocation exports the CLLocation Objective-C class. Clang, ld, nm and otool available; swiftc and swift-demangle absent.
- Initial driver-level executable link failed with clang's `posix_spawn: No such file or directory`. Explicit two-step compilation and direct `/usr/bin/ld` succeeded.
- [Build harness v2](https://github.com/pizzamoltobene/PureDarwin/blob/8159302c4f5d133671e15aaed50157b1f78c8a37/tests/desktop-compat/build-reexports.sh) successfully compiled four **isolated** re-export dylibs and a test executable. Seven individual `dlopen`/`dlsym` checks PASS, resolving to exactly the same addresses as existing implementations. LC_REEXPORT_DYLIB validated. No writes to system paths or existing application. This proves symbol resolution, not every API behavior or app launch.

| Alias | Symbol checks |
|---|---:|
| libswift_DarwinFoundation1 | 3/3 |
| libswift_DarwinFoundation2 | 2/2 |
| libswift_DarwinFoundation3 | 1/1 |
| _LocationEssentials | 1/1 |

The optional Nix derivation `nix/pkgs/apple/desktop-runtime-reexports.nix` translates the verified linking strategy to the release build system and checks exact exports before producing files. It is **not wired into the image and has not been built using Nix**; verify compiler, link, install names, dependency closure, functional API tests and standalone image before integrating.

## Remaining mandatory dependencies

Seven absent providers, 33 strong imports and two weak imports in those providers: EventKit, NaturalLanguage, libswiftNaturalLanguage, OSLog, Symbols, _AVKit_SwiftUI, libswiftAppleArchive. Swift ABI metadata, calling conventions, value layouts and public API semantics need individual implementation/testing. No fake success for unsupported services, no modification of signing/permissions/identity. The official desktop client must register the computer using normal account consent. No proprietary binaries or private data are included.
