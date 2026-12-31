# Live hardware baseline result

2026-12-31 12:18 UTC: the owner's terminal photograph confirms the read-only live export audit on PureDarwin Darwin 25.5.0 completed successfully. The script parsed all 5978 imports and did not install or launch anything.

| Binding | Found | Not found | Incomplete provider | Total |
|---|---:|---:|---:|---:|
| Strong | 5436 | 405 | 40 | 5881 |
| Weak | 79 | 9 | 9 | 97 |

This exactly matches every category in the archived 2026.12.1 baseline audit; it does not imply actual target binary hashes equal the archive. Top strong candidate gaps: SwiftUI 178, Foundation 125, Network 24, CoreGraphics 21, libswiftAppleArchive 15, AppKit 11, ApplicationServices 7, Symbols 6, libswiftCoreMedia 5, CoreServices 5. The native test provider artifacts were only loaded in the isolated smoke process; this audit intentionally measures the installed baseline, not the candidate.

445 strong imports need confirmation of an export alias/alternate provider or a true implementation. 303/445 are SwiftUI and Foundation. These are not a proof of missing dyld binds (individual reexport alias coverage may differ), nor proof that found functions behave compatibly. Preserve authorization and user permissions, don't fabricate results. This is not an application startup test. See [previous archived audit](README.md) and [script](live-spot-exports.sh). The live counts and native smoke together make it possible to plan the next actual implementation rather than trial-and-error launch.
