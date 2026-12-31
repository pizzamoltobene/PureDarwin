#!/bin/bash
set -euo pipefail
[ "$#" -eq 1 ] || { echo "usage: $0 PUREDARWIN_SOURCE_ROOT" >&2; exit 2; }
SRC="$(cd "$1" && pwd)/src/Kernel/Extensions/IOUSBFamily/IOUSBFamily"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
xcrun clang++ -std=c++11 -fsyntax-only -isysroot "$(xcrun --show-sdk-path)" "$HERE/endpoint-abi-reference.cpp"
for n in endpoint-v3-test descriptor-validation-test; do
    xcrun clang++ -std=c++11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I "$SRC" "$HERE/$n.cpp" -o "$WORK/$n"
    "$WORK/$n"
done
