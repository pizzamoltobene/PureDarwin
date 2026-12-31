# Supplemental AuxKC GPU providers — 2026-12-31 UTC

The archived AuxKC contains five standalone GPU kexts which were absent as unlinked bundles. All five have now been rebuilt for isolated historical-input testing. This is not hardware testing or an install.

- PDDRMradeon: earlier native build and 23 host preflight tests passed.
- PDDRMvirtio: AppleClang21/Ninja build exit 0, SHA-256 b79494397a4b94f85e078e696537245de42eb6889985d578ac84dee938913c8d.
- PDDRMi915: initial build failed at intel_guc_ct.c:871 because this compiler cannot apply typeof to a counted_by annotated flexible member. Applied local isolated [patch](i915-clang21-counted-by.patch) using overflow-checked size_add/size_mul and explicit SIZE_MAX fail; retained counted_by annotation, did not turn off compiler checks globally. After correcting an isolated build directory include path, native build exit 0; SHA-256 19c4debe1dc64196cdf4b09c5dd27569064a4301c881b44cbd23a5e4edf14933. Linker warns about unaligned pointer atoms in firmware metadata.
- PDDRMnouveau: initial build failed at nvkm/subdev/gsp/r535.c:1263, same counted_by/typeof compiler limitation. The [isolated patch](nouveau-clang21-counted-by.patch) retains the annotated array, computes the explicit element size with saturation, checks allocation and accumulation before allocation, and reserves header/alignment space before narrowing to the 32-bit RPC length. Native incremental build 498 tasks, exit 0; Mach-O x86_64 kext SHA-256 1f187c545d2fdcd1e8041d1627c7924d08ff5e30e965c462c9efab0ed865bce0. Existing kmod_info alignment warning. No GSP protocol, hardware or runtime validation.
- PDDRMamdgpu: [isolated compatibility patch](amdgpu-clang21-counted-by.patch) resolves compile errors in amdgpu_bo_list, amdgpu_discovery, smu10_hwmgr and legacy PowerPlay header. Retains counted_by, uses saturated sizes and explicit count checks where applicable. The pp_debug.h local override was tested only with process_pptables_v1_0.c, not wholesale with all consumers. Last incremental native build 115 tasks, exit 0; SHA-256 003edea29b19801a732168f669ea8b2119a9302c631e8552d0f7013eb99dea67. Existing kmod_info alignment warning. No GPU runtime validation.

## Complete historical-input collection comparison

Both reference and candidate contain the same five freshly rebuilt GPU binaries, shared archived DRM provider, and original order of 16 AuxKC fileset entries (including the archived Wi-Fi binary). Reference uses the archived PDFreeBSDKPI; candidate substitutes the rebuilt PDFreeBSDKPI. Both build exit 0; 53,717 chained pointers each (40,846 within AuxKC, 12,871 into BootKC), zero unresolvable chained pointers. Both retain **94 non-binder unresolved log occurrences**, no difference in occurrence counts. Thus this is not proof that unresolved runtime imports are safe. The reference BootKC matches the archived original byte-for-byte. Neither AuxKC is the original archived prelinked binary, and actual installed inputs have not been verified.

| Artifact | SHA-256 |
|---|---|
| reference BootKC | 6eee79e468fec1010e32126db9677571c6f75b942374cb487691506008d66792 |
| reference AuxKC | 2480469a027af723e35d27f15d6aeef0225d6799cc0f6cd33b9882e6bf65d90f |
| candidate BootKC | 961a638f5e692c0e1c861a92425803fb751902630640e295464f02e8da398113 |
| candidate AuxKC | 41ecda7c5ead13f5aafd25c151eb97d9efd77149d86be5fa23812ac45e6a4a50 |

Patches above record exact isolated source experiments against pinned drm-kmod source; not wired into the Nix source derivation. No modifications to existing WiFi checkout or installed OS. Next: analyze unresolved references by provider and compare current live hashes, then candidate image/boot smoke, hardware fallback and actual opt-in testing. No driver activation until physical validation gates and user approval.
