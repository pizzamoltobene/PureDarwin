# Objective-C tokenizer and archive link, 2026-12-31 UTC

This independently written candidate implements public tokenizer methods over the tested ICU backend. It deliberately does NOT implement the NLEmbedding model or the private registration service. No Apple binary or data is included.

## Native differential result (Intel macOS, Darwin 25.6.0)
- Plain C backend using native ICU: 19/24 complete range cases, 12/24 ranges plus flags, 20/24 subranges.
- Prefixed PDNLTokenizer Objective-C adapter: 23/24 full range/flag cases, 23/24 subranges. 24/24 stop checks and 55 index round trips; invalid range and union assertions passed.
- Remaining known reference mismatch: paragraph handling of mixed CRLF/empty paragraphs. Native Foundation paragraph boundaries group some delimiters differently from Apple's NLTokenizer. No claim of universal identical linguistic output.
- Objective-C target-name build exports _OBJC_CLASS_$_NLTokenizer and _NLLanguageEnglish. The class is built explicitly with PD_NL_TARGET_NAMES. Native test uses prefixed class to avoid collision.
- The native test executable dlopened the prefixed candidate, correctly tokenized mixed Cyrillic/English/numeric text, and exercised early-stop/end-of-string. Native Swift dylib loaded and its two strong/one compiler-generated force-load symbols resolved, not an embedding runtime test.

Native ICU build used Apple SDK's public Unicode headers and the missing ubrk.h, uloc.h, uenum.h from Unicode ICU release-76-1, without shipping SDK headers. Target ICU 76.1 archive has unversioned ICU exports; native macOS ICU was 78.1. A true target differential run is still required.

## Offline target linking
Read-only archive: original PureDarwin 2026.12.1 pre-WiFi ext4 root copy, NOT the current installed target. Verified candidate imported strong names: Objective-C 33/33 (including CoreFoundation/Foundation reexports and 24 recursive libSystem providers), Swift 39/39; seven weak Swift imports not counted as strong. Re-linked both dylibs and the test executable against archive providers with native ld, min/platform SDK 26.5, exits 0, no missing indirect library warning in the final two-library link. This checks imports and library compatibility versions, not the behavior of the target runtime.

Original compiled artifacts saved locally, not published or installed:
- NaturalLanguage-archive-link.dylib SHA256 d082d1ddeda60826c1eca46c71c49505fd8c994f188d8be112f96db4e99d29c1
- libswiftNaturalLanguage-archive-link.dylib SHA256 6ef9807e096cfe92a01157603494d8f5ff0d42d41fb363e4dab47c02515856f1
- smoke-archive-link SHA256 87bf2c18f173a98354bfaab1c14ae15775980d92b784314951f3649fc9c32b3e
- package SHA256 1e358e4f9c714ca797e667747ef6baa8207434cf73a7924a607f368b097fd2d3; contains only project binaries, hashes, README.

Run the smoke in a temporary directory on real PureDarwin, with explicit paths:
```sh
./smoke-archive-link "$PWD/NaturalLanguage-archive-link.dylib" NLTokenizer "$PWD/libswiftNaturalLanguage-archive-link.dylib"
```
The command loads the experimental libraries in this test process only, not system-wide. A pass does not mean Spot can run; NLEmbedding, other required providers, and all authentication/permission flows remain pending. Do not install or overwrite system files. 
