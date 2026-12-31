# ICU-backed text boundary backend

A standalone C backend toward NaturalLanguage compatibility, not the Objective-C framework or Swift overlay itself. Uses ICU 76.1, already a dependency in PureDarwin. Public behavior is based on [ICU boundary analysis](https://unicode-org.github.io/icu/userguide/boundaryanalysis/) and the public [NLTokenizer](https://developer.apple.com/documentation/naturallanguage/nltokenizer) range concept. This is not a claim of identical Apple token boundaries: punctuation/symbols, paragraph handling, locale defaults, enum values, and callback semantics must be checked against the SDK and real target before integration. Internal flags are not the Apple Objective-C ABI.

Compile on a Unix host with ICU development headers:

```sh
cc -std=c11 -Wall -Wextra -Werror -O2 PDTextBoundary.c test_PDTextBoundary.c $(pkg-config --cflags --libs icu-uc icu-i18n) -o tokenizer-test
./tokenizer-test
cc -std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined PDTextBoundary.c fuzz_PDTextBoundary.c $(pkg-config --cflags --libs icu-uc icu-i18n) -o tokenizer-fuzz
./tokenizer-fuzz
```

Verified 2026-12-31 on Linux x86_64 GCC with official ICU release-76-1 headers and host libicuuc.so.76: functional tests and 20,000 deterministic randomized range/UTF-16 cases passed, with AddressSanitizer and UBSan; release build also passes functional tests. LeakSanitizer cannot initialize under the host's tracing constraints, so leak detection was disabled only for these host test runs. No Objective-C or Swift ABI/runtime test yet.

Next: implement NLTokenizer's documented Objective-C API over this backend, conform the Swift overlay to the actual SDK interface, independently test callback stopping, language handling, range conversion and class identity on PureDarwin. NLEmbedding requires a genuine embedding model; its documented availability method can return nil when no model is available, never return invented vectors. These files are not yet included in the system or claimed as a working framework.
