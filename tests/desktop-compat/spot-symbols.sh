#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Read-only inventory of imports from missing direct dependency providers.
set -u
b="$HOME/ChatGPT-extracted/ChatGPT.app/Contents/Resources/Spot.app/Contents/MacOS/ChatGPT Dot"
if [ "$#" -gt 0 ]; then b=$1; fi
if [ ! -f "$b" ]; then
    printf '%s\n' 'Spot executable not found; provide its path.'
    exit 1
fi
if ! command -v nm >/dev/null 2>&1; then
    printf '%s\n' 'nm not available; no imports checked.'
    exit 1
fi
if ! nm -um "$b" > /tmp/spot-undefined.txt 2>/dev/null; then
    printf '%s\n' 'nm does not support the requested Mach-O import format.'
    exit 1
fi
# Only filter the providers identified by the read-only live dependency probe.
awk '/\(from (EventKit|NaturalLanguage|OSLog|Symbols|_AVKit_SwiftUI|_LocationEssentials|libswiftAppleArchive|libswiftNaturalLanguage|libswift_DarwinFoundation[123])\)$/ {
    sub(/^[[:space:]]+/, "")
    print
}' /tmp/spot-undefined.txt > /tmp/spot-missing-imports.txt
printf '%s\n' '== Imports from missing required providers =='
if command -v swift-demangle >/dev/null 2>&1; then
    swift-demangle < /tmp/spot-missing-imports.txt
else
    cat /tmp/spot-missing-imports.txt
fi
printf '\n%s\n' '== Count =='
wc -l /tmp/spot-missing-imports.txt
printf '%s\n' 'Exact symbol list: /tmp/spot-missing-imports.txt'
