# Boot logo LZVN decoder (2026-12-31)

The only missing `_lzvn_decode` reference was the fixed boot-logo path in IOGraphicsFamily. Use the existing BSD-3-Clause Apple raw LZVN decoder, scoped to IOGraphicsFamily, with strict output length, complete source consumption and EOS checks. The shared decoder's three unsigned negative index expressions caused UBSan pointer-overflow diagnostics; use a validated backwards pointer before indexing forward. Kernel builds use a small header containing only the decoder's memory and bitfield primitives, not userspace malloc declarations. Preserve the original licence.

Native AppleClang 21 IOGraphicsFamily.kext build PASS. ASan/UBSan tests: all four actual logo arrays, exact decoded pixels against the userspace APFS decoder, every truncated prefix, wrong destination lengths, trailing bytes, NULL, 20,000 generated malformed inputs. Full userspace libapfsrw and CLI build PASS; no APFS filesystem image or kernel boot tested.

| Artifact | SHA-256 |
|--|--|
| IOGraphicsFamily | `129a89d59ce19f69e1e3195d5d329ae2660ec942a8e6ba049167c6508773defb` |
| Historical-input BootKC | `8e6150cfc5261de52ec709fff84d9c6b857fe333397f68fd265671867f5cea8c` |
| Historical-input AuxKC | `149d162267c515e496211d1e1536b4fc18d411f3e8c89a91cb2263fcd4a35b96` |

16 original AuxKC entries, 53,716 chained pointers, zero unresolvable chained pointers. Residual non-binder unresolved records 78 → 76 (one `_lzvn_decode` import and one panic bind removed), 39 panic binds remain. No new unresolved records. Historical inputs only; not current installed V4 and not a safe release. No system installation or device changes.
