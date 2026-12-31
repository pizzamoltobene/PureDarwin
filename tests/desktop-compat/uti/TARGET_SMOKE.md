# Isolated target smoke

The native-tested target module was emitted under actual UniformTypeIdentifiers module name, target Swift test compiled against it, its object contains all three exact required getter imports. Both archive-linked candidate dylibs were copied; isolated copies use @loader_path/PDUTI.dylib and @loader_path/PDUTISwift.dylib, with only their own install names and candidate-to-candidate load changed, ad-hoc signed; original candidates and system untouched. The test executable links to both siblings and archived runtime providers. Link succeeded without unresolved imports. This is an executable target smoke, not a verified target run.

Package 47,930 bytes, SHA256 32597a1fb5e61d78e7b05b4e9505fa40cd7e2b8cc5642a72663a56d0c4287aea, pinned archive commit 4d1420cb07d40ca50767ff40df4cb8675a676286. Public package contains only project-built test files, no Apple system binaries or data. Raw downloader https://is.gd/pFp5rm was tested on native Mac with --verify-only; archive checksum and unpacking passed. Target command:

```sh
curl -fL -m 30 https://is.gd/pFp5rm -o /tmp/u && sh /tmp/u
```

Do not run this target-name smoke on native macOS (duplicate ObjC type name with Apple's framework); use PureDarwin. It loads only sibling test libraries, does not install or launch Spot. Expected: PASS Swift: spreadsheet/presentation/WebP, conformance, lookup and Codable. Actual target result pending.
