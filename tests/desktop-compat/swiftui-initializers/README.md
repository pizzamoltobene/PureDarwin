# SwiftUI initializer compatibility

Three source changes reuse real existing implementation:
- AppStorage<Bool> initializer inside the primary public struct, with method-level `where Value == Bool`, forwards to the existing Bool UserDefaults read/write functions and storage box.
- ProgressView localized title initializer in the CurrentValueLabel == EmptyView extension, with method-level `where Label == Text`, creates actual Text(title).
- TextField localized title with optional prompt forwards to existing single-line field implementation, preserving empty explicit prompts, using the prompt text runs otherwise the existing title.

The generic/extension placement is intentional: the first attempt with superficially equivalent specialized extensions did not generate the same native symbols. Revised source compiled on native Intel macOS; exact three strongly imported Swift symbols from Spot's audit now exported by the isolated Mach-O harness:
```
_$s7SwiftUI10AppStorageV12wrappedValue_5storeACySbGSb_SSSo14NSUserDefaultsCSgtcSbRszlufC
_$s7SwiftUI12ProgressViewVA2A05EmptyD0VRs_rlEyACyAA4TextVAEGAA18LocalizedStringKeyVcAGRszrlufC
_$s7SwiftUI9TextFieldVA2A0C0VRszrlE_4text6promptACyAEGAA18LocalizedStringKeyV_AA7BindingVySSGAESgtcfC
```

15 behavior assertions passed with Swift 6.4.4 on Debian 13 using real Foundation.UserDefaults and extracted source (initial version of two initializers). Final native Intel macOS run: 21 assertions passed, including separate defaults suites, absent/read/write/zero/fallback, binding path, localized title overload, determinate progress regression, explicit/empty/nil prompts, control-spec text/prompt/key/enabled state, binding updates and submit callback. Three exact exported symbols confirmed using native x86_64 swiftc with library evolution and nm.

The host harness deliberately substitutes minimal UI graph/rendering adapter types: it tests actual storage and the original/extracted initializer code against real defaults, but not actual AppKit rendering, localization, accessibility, or the full SwiftUI ABI. Never ship the harness or count its exports as production framework exports. Full target SwiftUI rebuild and target test are still required. No system installation, no changes to credentials/permissions, and no Spot launch. Run `sh tests/desktop-compat/swiftui-initializers/run-host-test.sh` on an isolated checkout; Linux host verifies behavior only, macOS also checks exact Mach-O names.
