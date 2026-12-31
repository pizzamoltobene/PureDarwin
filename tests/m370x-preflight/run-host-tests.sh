#!/bin/sh
# SPDX-License-Identifier: MIT
# Host-only tests of two pure arithmetic/eligibility helpers; no GPU or kernel calls.
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH='' cd -- "$here/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$root/src/Kernel/fbsdkpi/xnu" "$here/test_preflight.cpp" -o "$work/test_preflight"
"$work/test_preflight"
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$root/src/Kernel/fbsdkpi/drm/src" "$here/test_scanout.c" -o "$work/test_scanout"
"$work/test_scanout"
printf '%s\n' 'PASS 13 eligibility checks + 10 scanout bounds checks (host-only)'
