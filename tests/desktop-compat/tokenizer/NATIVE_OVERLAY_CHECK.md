# Native Swift overlay verification — x86_64

This is an independently implemented Swift bridge over the public Objective-C NaturalLanguage API, NOT a replacement for the Objective-C framework itself. The test builds against the installed macOS SDK. No system files are changed.

## Build and compare

From this directory on a Mac with Xcode Swift 6.3.3:

```sh
xcrun swiftc -O NativeTokenizerProbe.swift -o /tmp/pd-nl-reference
/tmp/pd-nl-reference > reference.json
xcrun swiftc -module-name NaturalLanguage -import-underlying-module \
  -parse-as-library -O -emit-library -enable-library-evolution \
  -module-link-name swiftNaturalLanguage -Xfrontend -autolink-force-load \
  TokenizerOverlay.swift -o /tmp/libswiftNaturalLanguage-test.dylib
nm -gU /tmp/libswiftNaturalLanguage-test.dylib
xcrun swiftc -module-name NaturalLanguage -import-underlying-module \
  -O TokenizerOverlay.swift OverlayTest.swift -framework NaturalLanguage \
  -o /tmp/pd-nl-overlay-test
/tmp/pd-nl-overlay-test
```

Observed on Intel macOS Darwin 25.6.0 on 2026-12-31 UTC, Apple Swift 6.3.3:
- SDK unit raw values word=0, sentence=1, paragraph=2, document=3; numeric=1, symbolic=2, emoji=4.
- All 24 native token/stop cases matched.
- English embedding had 300 elements for the test word and the bridge returned the exact same values as the native ObjC method.
- Both needed strong Swift exports and the compiler-generated weak force-load export were present:
  - `_$sSo11NLEmbeddingC15NaturalLanguageE6vector3forSaySdGSgSS_tF`
  - `_$sSo11NLTokenizerC15NaturalLanguageE15enumerateTokens2in5usingySnySS5IndexVG_SbAI_So0A10AttributesVtXEtF`
  - `__swift_FORCE_LOAD_$_swiftNaturalLanguage`

This validates the overlay on native macOS, not Apple model availability, Objective-C implementation, or runtime dependencies on PureDarwin. A real tokenizer implementation based on the ICU backend and an honest embedding availability implementation are still required. Do not copy Apple framework binaries or model data, and do not treat forwarding on native macOS as a complete PureDarwin provider. Next: build against PureDarwin-compatible ObjC declarations and matching Swift runtime, compare ICU ranges/attributes with the native reference, and verify on the target in an isolated test directory.

Public API: [NLTokenizer](https://developer.apple.com/documentation/naturallanguage/nltokenizer) and [NLEmbedding](https://developer.apple.com/documentation/naturallanguage/nlembedding).
