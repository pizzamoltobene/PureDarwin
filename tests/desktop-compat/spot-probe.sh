#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Read-only diagnostic for an installed desktop client on PureDarwin.
# No sudo, no changes to the application, no credentials, no network or upload.
set -u
printf '%s\n' '=== PureDarwin desktop compatibility probe v1 ==='
uname -sr
printf '\n%s\n' '=== Known dependency candidates ==='
check() {
    if [ -f "$2" ] && [ -r "$2" ]; then
        printf 'PRESENT %s %s\n' "$1" "$2"
    elif [ -e "$2" ]; then
        printf 'CHECK %s %s\n' "$1" "$2"
    else
        printf 'MISSING %s %s\n' "$1" "$2"
    fi
}
for f in EventKit NaturalLanguage OSLog Symbols _AVKit_SwiftUI _LocationEssentials; do
    check required "/System/Library/Frameworks/$f.framework/Versions/A/$f"
done
for f in AppleArchive NaturalLanguage _DarwinFoundation1 _DarwinFoundation2 _DarwinFoundation3; do
    check required "/usr/lib/swift/libswift$f.dylib"
done
for f in Accelerate Compression CoreLocation Intents MetricKit QuickLookUI Spatial; do
    check weak "/usr/lib/swift/libswift$f.dylib"
done
printf '\n%s\n' '=== Installed desktop helper ==='
# Optional explicit bundle path; otherwise locate Spot.app under usual app dirs.
spot=""
if [ "$#" -gt 0 ]; then
    spot=$1
else
    for p in /Applications/ChatGPT.app/Contents/Resources/Spot.app "$HOME/Applications/ChatGPT.app/Contents/Resources/Spot.app"; do
        if [ -d "$p" ]; then spot=$p; break; fi
    done
    if [ -z "$spot" ]; then
        spot=$(find "$HOME" /Applications -name Spot.app -type d -prune -print 2>/dev/null | head -n 1)
    fi
fi
if [ -n "$spot" ] && [ -d "$spot" ]; then
    printf 'Found %s\n' "$spot"
    b="$spot/Contents/MacOS/ChatGPT Dot"
    if [ ! -f "$b" ]; then b="$spot/Contents/MacOS/Spot"; fi
    if [ -f "$b" ]; then
        if command -v file >/dev/null 2>&1; then file "$b"; fi
        if command -v otool >/dev/null 2>&1; then
            printf '\n%s\n' '=== Actual required and weak Mach-O dependencies ==='
            otool -l "$b" 2>/dev/null | awk '
                $1 == "cmd" { cmd = $2 }
                $1 == "name" && (cmd == "LC_LOAD_DYLIB" || cmd == "LC_LOAD_WEAK_DYLIB" || cmd == "LC_REEXPORT_DYLIB") {
                    sub(/^[[:space:]]*name[[:space:]]+/, "")
                    sub(/[[:space:]]+\(offset [0-9]+\)$/, "")
                    print cmd "|" $0
                }' | while IFS='|' read -r kind name; do
                    case "$name" in
                        /*) check "$kind" "$name" ;;
                        *) printf 'RELATIVE %s %s\n' "$kind" "$name" ;;
                    esac
                done
        else
            printf '%s\n' 'otool unavailable: only the known candidates were checked.'
        fi
    else
        printf '%s\n' 'Helper executable not found in bundle.'
    fi
else
    printf '%s\n' 'Spot.app not found. Locate the existing desktop bundle first.'
fi
printf '\n%s\n' '=== Currently running desktop processes (names only) ==='
if command -v ps >/dev/null 2>&1; then
    ps -ax -o comm= 2>/dev/null | grep -E 'ChatGPT|Spot\.app|/codex$' || :
fi
printf '\n%s\n' 'Done. Presence is not evidence of ABI compatibility. No app started or modified.'
