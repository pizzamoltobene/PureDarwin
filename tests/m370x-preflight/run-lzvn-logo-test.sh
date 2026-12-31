#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
p="$root/projects/libapfsrw/third_party/lzfse"
g="$root/src/Kernel/Extensions/IOGraphicsFamily"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cc=${CC:-clang}
flags="-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all"
"$cc" $flags -I"$p" -c "$p/lzvn_decode_base.c" -o "$scratch/usermode.o"
"$cc" $flags -I"$p" -I"$root/projects/libapfsrw/src" -c "$root/projects/libapfsrw/src/apfsrw_lzvn.c" -o "$scratch/apfs-wrapper.o"
"$cc" $flags -DPD_LZVN_KERNEL_COMPAT -I"$p" -c "$g/PDLZVNLogo.c" -o "$scratch/logo-wrapper.o"
"$cc" $flags -I"$g" "$root/tests/m370x-preflight/lzvn-logo-test.c" "$scratch/usermode.o" "$scratch/apfs-wrapper.o" "$scratch/logo-wrapper.o" -o "$scratch/test"
"$scratch/test"
