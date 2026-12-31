# Spot public ABI baseline: 2026-12-31

Read-only inspection of the installed x86_64 executable's undefined-symbol list and the original archived PureDarwin 2026.12.1 ext4 image. No application state, tokens, permissions, app contents beyond imports, or kernel settings modified. No Apple or archive provider binaries are published.

121 provider paths inspected, 0 unparsed import lines. Direct export trie addresses plus recursively traversed whole-library LC_REEXPORT_DYLIB paths, not a dyld execution. Per-symbol reexport alias records are not counted unless address-backed/whole-library-resolved; therefore not-found is a candidate gap, not definitive missing runtime symbol. This is the archived baseline, not a newly installed or live image.

| binding | found | not found | incomplete provider | total |
| --- | ---: | ---: | ---: | ---: |
| Strong | 5436 | 405 | 40 | 5881 |
| Weak | 79 | 9 | 9 | 97 |

Biggest strong candidate gaps in present providers: SwiftUI 178, Foundation 125, Network 24, CoreGraphics 21, AppKit 11, ApplicationServices 7. Missing providers include earlier 40 strong imports; isolated compatibility candidates have not been installed in this baseline. This result materially changes the scale: existence of a framework file does not establish API/ABI coverage. Verify specific export aliases, exact live target, and actual public API behavior before building. Do not treat a symbol stub as working API or authorization. A complete Spot startup and registration have not been demonstrated.

See [summary.tsv](summary.tsv) and [audit_spot_exports.py](audit_spot_exports.py). Paths are inputs to a read-only debugfs pipeline, no mount or write. Full symbol detail is retained locally; only aggregate counts/source published. The standalone NaturalLanguage v2 smoke is available in the adjacent tokenizer/embedding-availability folder and performs no installation.
