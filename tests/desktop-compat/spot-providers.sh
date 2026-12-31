#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Verify existing symbol providers, without linking or modifying the OS.
set -u
input=/tmp/spot-missing-imports.txt
if [ ! -r "$input" ]; then printf '%s\n' 'Run spot-symbols.sh first.'; exit 1; fi
printf '%s\n' '=== Toolchain ==='
for c in nm otool clang ld swiftc swift-demangle; do
    if command -v "$c" >/dev/null 2>&1; then printf 'YES %s\n' "$c"; else printf 'NO %s\n' "$c"; fi
done
printf '\n%s\n' '=== Exact export matches in alternative providers ==='
for d in /usr/lib/swift/libswiftDarwin.dylib /usr/lib/swift/libswift_errno.dylib /usr/lib/swift/libswift_stdio.dylib /usr/lib/swift/libswift_signal.dylib /usr/lib/swift/libswiftFoundation.dylib /System/Library/Frameworks/CoreLocation.framework/Versions/A/CoreLocation; do
    [ -r "$d" ] || continue
    printf 'Provider %s\n' "$(basename "$d")"
    # -gU: defined external symbols only. If unsupported, do not infer a missing symbol.
    if nm -gU "$d" > /tmp/spot-provider-exports.txt 2>/dev/null; then
        awk 'NR == FNR { for (i=1;i<=NF;i++) if ($i=="external") { s[$(i+1)]=1; break }; next }
             ($NF in s) { print "MATCH", $NF; found++ }
             END { if (!found) print "No exact match in this symbol table." }' "$input" /tmp/spot-provider-exports.txt
    else
        printf '%s\n' 'Export inventory unavailable for this file.'
    fi
done
printf '\n%s\n' '=== Done; direct exports only, not proof of API behavior ==='
