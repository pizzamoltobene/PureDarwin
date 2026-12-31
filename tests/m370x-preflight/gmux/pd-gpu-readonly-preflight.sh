#!/bin/sh
# Read-only GPU/ACPI inventory. No PCI config writes, mux operations, mounts,
# driver reloads, firmware extraction or network access.
set -u
printf '=== System ===\n'
uname -srm
printf '\n=== Graphics device tree (selected properties) ===\n'
if command -v ioreg >/dev/null 2>&1; then
    for node in GFX0 IGPU PEGP DGPU GMUX; do
        printf '\n--- %s ---\n' "$node"
        ioreg -p IODeviceTree -n "$node" -r -d 1 -l -w0 2>/dev/null |
        awk '
          /"ATY,bin_image"[[:space:]]*=/ {
            s=$0; sub(/^.*=[[:space:]]*</,"",s); sub(/>.*$/,"",s);
            gsub(/[[:space:]]/,"",s)
            if (s ~ /^[0-9a-fA-F]+$/ && length(s)%2==0) {
              printf "ATY,bin_image present; %d bytes; ROM signature %s\n",length(s)/2,(tolower(substr(s,1,4))=="55aa"?"55AA":"not 55AA")
            } else print "ATY,bin_image present; encoding unrecognized"
            next
          }
          /"vendor-id"|"device-id"|"revision-id"|"subsystem-vendor-id"|"subsystem-id"|"class-code"|"assigned-addresses"|"acpi-path"|"compatible"|"ATY,EFIEnabledMode"|"ATY,EFIFBOffset"|"ATY,EFIFBSize"|"ATY,EFILinebytes"/ {print}
        '
    done
    printf '\n=== ACPI nodes ===\n'
    ioreg -p IOACPIPlane -w0 2>/dev/null |
      grep -Ei 'GMUX|GFX0|IGPU|PEGP|PEG0|LCD|APP000B|DGPU' || true
    printf '\n=== GMUX identity (no methods called) ===\n'
    ioreg -p IOACPIPlane -r -n GMUX -d 1 -l -w0 2>/dev/null |
      awk '/"compatible"|"name"|"acpi-path"|"acpi-wake-gpe"|"_STA"/ {print}'
    printf '\n=== Display service names ===\n'
    ioreg -p IOService -w0 2>/dev/null |
      grep -Ei 'AppleMuxControl|AGDCMuxClientControl|AppleBacklightDisplay|PDDRMradeon|PDDRMi915|Radeon.*Framebuffer|Intel.*Framebuffer' || true
else
    echo "ioreg unavailable"
fi
if command -v lspci >/dev/null 2>&1; then
    printf '\n=== PCI display controllers ===\n'
    lspci -nn 2>/dev/null | grep -Ei 'VGA|display|3D controller|1002:6821|8086:0d26' || true
fi
if [ "${1:-}" = "--mac-reference" ]; then
    echo "macOS reference only: skipped kernel collection hashes"
    exit 0
fi
printf '\n=== Installed kernel collections (read-only) ===\n'
for f in /System/Library/KernelCollections/BootKernelExtensions.kc /Library/KernelCollections/AuxiliaryKernelExtensions.kc; do
    if [ -r "$f" ]; then
        printf '%s\n' "$f"
        wc -c < "$f"
        if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$f"
        elif command -v sha256sum >/dev/null 2>&1; then sha256sum "$f"
        elif command -v openssl >/dev/null 2>&1; then openssl dgst -sha256 "$f"
        else echo 'SHA-256 tool unavailable'; fi
    else
        echo "not readable: $f"
    fi
done
printf '\nDone. No installation or system changes.\n'
