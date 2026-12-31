# MacBookPro11,5 real hardware preflight

2026-12-31, observed while running macOS (not PureDarwin). Read only:
system profiler and IORegistry. Both GPUs are present: Iris Pro
8086:0d26 and Radeon 1002:6821 rev83, Apple subsystem 106b:0149.
The internal 2880x1800 Retina display was reported online and attached
to the AMD GPU in this snapshot. This is not proof of PureDarwin routing.

IOACPIPlane contains PEG0/GFX0 and LCD, IGPU, and GMUX. GMUX has
ACPI identity APP000B, compatible gmux, _STA 11; AppleMuxControl is
matched in macOS. Do not infer current PureDarwin behavior from this.

GFX0's IODeviceTree properties include ATY,bin_image (65,536 bytes).
The existing property passed in-memory, read-only checks: ROM signature
55AA, ATOM/MOTA header at offset 0x204, valid PCI ROM data structure
with vendor/device 1002:6821. No ROM content was saved or distributed.
Its origin and availability in PureDarwin must be tested. If inherited
by the PureDarwin boot environment, prefer a properly validated
firmware-provided property to probing, resizing or programming a live
PCI ROM BAR. The existing vga_pci_map_bios implementation sizes and can
move the ROM BAR, stores single global size/BAR state, and needs special
care on a dual-GPU machine. No hardware register changes in this audit.

The source Apple GMUX detection helper currently returns false; the
Linux KPI ACPI namespace bridge returns NULL/AE_NOT_FOUND even though
table access is implemented. This makes GMUX/ACPI a real integration
requirement, not an assumption that generic PC KMS will work.

`sh pd-gpu-readonly-preflight.sh --mac-reference` was run successfully
on the native Mac. On next PureDarwin boot, run without the flag:
inventory selected PCI and ACPI nodes, report presence and length of
the ROM property without dumping its contents, and hash the actual
readable installed BootKC/AuxKC. Missing tools/paths are explicitly
reported. No network, writes, mounts, power changes, mux switching,
or driver loading. Use the actual output to select the next hardware
experiment. Do not deploy a candidate without a verified independent
fallback, explicit owner approval, and agreement on the test scope.
