# i915 hang-dump marker compatibility (2026-12-31)

The sole `_strstr` import in PDDRMi915 came from `pd_i915_hangdump.c.o`, not a DRM hardware operation. XNU has no provider for this import in the historical kernel collection. [Source fix](https://github.com/pizzamoltobene/PureDarwin/commit/69307b8b7722365d2e2bfa1b913842c0233a2f74) replaces the substring lookup with an explicitly bounded search, stops at the first NUL and preserves marker matching. No substitute global libc export or panic trampoline.

Native Intel AppleClang build of isolated PDDRMi915 succeeded; original system and source checkout untouched. Source blob `85ed4ee1be7b7d18a6ada1bd671f362e1f1d5cc9` matches tested copy. Extracted exact function tested with ASan/UBSan against standard libc strstr: every prefix of ten fixed strings, embedded NUL, and 50,000 deterministic generated strings (half with marker injection where room permits). PASS. The rebuilt binary no longer imports `_strstr`.

| Artifact | SHA-256 |
|--|--|
| PDDRMi915 | `80a8c1232e5c66ba7c7723367cdc9614ea32c7831e0286d5089826e8739d68b8` |
| Historical-input BootKC | `ded75c4b60c7db714de40affb2f1e0886f986a22dce80d19c7d239661a066559` |
| Historical-input AuxKC | `0754ffd1fddb9b1ec7e6cc346ad0abd54a8817665e14729c789d7366d510f948` |

Collection retains 16 AuxKC entries in original order, 53,716 chained pointers, 0 unresolvable chained pointers. Compared with original 94 non-binder unresolved records, graphics base change removed 14 and marker change removed 2 (one symbol and one panic bind). 78 remain, including 40 panic binds. No additional unresolved records versus the earlier baseline. **Not safe to install**: historical inputs, not current installed V4, no QEMU or physical GPU evidence. No device, security, boot or EFI changes.
