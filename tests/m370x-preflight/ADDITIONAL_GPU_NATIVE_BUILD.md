# Supplemental AuxKC GPU providers — 2026-12-31 UTC

The archived AuxKC contains five standalone GPU kexts which were absent as unlinked bundles. Rebuilding them is necessary to avoid making a normal update from an incomplete AuxKC. This is native isolated build evidence, not hardware testing or an install.

- PDDRMvirtio: AppleClang21/Ninja build exit 0, SHA-256 b79494397a4b94f85e078e696537245de42eb6889985d578ac84dee938913c8d.
- PDDRMi915: initial build failed at intel_guc_ct.c:871 because this compiler cannot apply typeof to a counted_by annotated flexible member. Applied local isolated [patch](i915-clang21-counted-by.patch) using overflow-checked size_add/size_mul and explicit SIZE_MAX fail; retained counted_by annotation, did not turn off compiler checks globally. After correcting an isolated build directory include path, native build exit 0; SHA-256 19c4debe1dc64196cdf4b09c5dd27569064a4301c881b44cbd23a5e4edf14933. Linker warns about unaligned pointer atoms in firmware metadata; this is not runtime validation.
- PDDRMnouveau: initial build failed at nvkm/subdev/gsp/r535.c:1263, same counted_by/typeof compiler limitation, no output bundle. Follow-up source compatibility and size validation required.
- PDDRMamdgpu still pending.

Patch above is a record of the exact isolated source experiment against pinned drm-kmod source; not wired into the Nix source derivation. No modifications to existing WiFi checkout or installed OS. Follow-up: rebuild remaining providers; inspect all provider imports and relocations, full AuxKC build with archived and then verified current inputs. Keep WiFi and rollback. No driver activation until physical validation gates and user approval.
