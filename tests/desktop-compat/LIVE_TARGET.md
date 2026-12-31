# Desktop compatibility: live target results

## Evidence

On an Intel PureDarwin 25.5.0 installation, two read-only diagnostics confirmed that the installed desktop helper is an x86_64 Mach-O executable. 11 mandatory direct library paths and 7 weak library paths were absent. The helper import table contains 42 imports from the 11 absent mandatory providers (40 strong, 2 weak). A running Codex process does not establish that the desktop helper is running or that a computer has been registered. No installation or changes to the boot image were made.

| Provider | Strong imports | Scope |
|---|---:|---|
| libswiftAppleArchive | 15 | Archive byte streams, compression, stream encoder and directory contents, types/metadata/protocol conformances |
| Symbols | 6 | SwiftUI symbol effects and configuration |
| _AVKit_SwiftUI | 3 | VideoPlayer and View conformance |
| libswift_DarwinFoundation1 | 3 | POSIXErrorCode rawValue initializer/accessor and errno |
| libswift_DarwinFoundation2 | 2 | stderr and stdout |
| libswift_DarwinFoundation3 | 1 | SIG_IGN |
| NaturalLanguage | 3 | NLEmbedding, NLTokenizer and NLLanguageEnglish |
| libswiftNaturalLanguage | 2 | Swift overlays for embeddings and token enumeration |
| OSLog | 3 | OSLogEntryLog, OSLogMessageComponent, OSLogStore |
| EventKit | 1 | EKEventStore |
| _LocationEssentials | 1 | CLLocation |

The 2 weak imports are Swift force-load symbols in AppleArchive and NaturalLanguage. This is not yet a complete ABI closure, and existing libraries may lack exports or behavior.

## First implementation candidate

The existing PureDarwin Swift package builds a Darwin overlay from upstream Swift 5.9 sources. See [Platform.swift](https://github.com/swiftlang/swift/blob/swift-5.9-RELEASE/stdlib/public/Platform/Platform.swift) and [POSIXError.swift](https://github.com/swiftlang/swift/blob/swift-5.9-RELEASE/stdlib/public/Platform/POSIXError.swift). These implement real POSIX error, standard IO and signal interfaces. The current target binary expects DarwinFoundation split providers. Verify exact mangled symbol exports first: the nullable pointer ABI and Swift metadata cannot be assumed equivalent based on names alone. Check CoreLocation for the CLLocation class as a separate candidate. Only after proving compatible exports and behavior, design re-exports or ABI-correct implementations in an isolated test bundle, then test the same public API semantics independently.

AppleArchive is not equivalent to tar/ZIP; the listed types and archive format must implement documented behavior or fail explicitly where unsupported. Do not introduce empty stubs merely to advance the loader. Preserve normal application signature, credentials and consent. No proprietary binaries are included. The application must connect via its own official desktop permission flow.

## Reproduction

- `spot-probe.sh`: path and process inventory (verified on real target).
- `spot-symbols.sh`: exact missing-provider imports (verified: 42 on target).
- `spot-providers.sh`: verify direct exports from candidate libraries and toolchain availability (shell syntax verified; target pending).

Current goal: implement a reproducible compatible runtime and test on a separate image. The acceptance test is a normal desktop launch and user-granted access, not a successful dynamic link alone.
