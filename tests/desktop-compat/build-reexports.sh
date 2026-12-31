#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Build isolated re-export libraries & compare dlsym addresses. No app or OS modification.
set -eu
input=/tmp/spot-missing-imports.txt
if [ ! -r "$input" ]; then echo 'Run spot-symbols.sh first.'; exit 1; fi
for c in clang ld nm otool; do command -v "$c" >/dev/null || { echo "Missing build tool: $c"; exit 1; }; done
lab=$(mktemp -d /tmp/pd-spot-reexports.XXXXXX)
echo "Lab: $lab"
mkdir -p "$lab/swift" "$lab/frameworks/_LocationEssentials.framework/Versions/A"
echo 'Stage 1: compile empty object'
printf '/* no implementation; real symbols are re-exported */\n' > "$lab/empty.c"
if ! clang -c "$lab/empty.c" -o "$lab/empty.o"; then
    clang -### -c "$lab/empty.c" -o "$lab/empty.o" 2>&1 || :
    exit 1
fi
ls -l "$lab/empty.o"
cat > "$lab/probe.c" <<'EOF'
#include <dlfcn.h>
#include <stdio.h>
int main(int argc, char **argv) {
    if (argc < 4) return 64;
    void *ref = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!ref) { fprintf(stderr, "Provider dlopen failed: %s\n", dlerror()); return 2; }
    void *alias = dlopen(argv[2], RTLD_NOW | RTLD_LOCAL);
    if (!alias) { fprintf(stderr, "Reexport dlopen failed: %s\n", dlerror()); return 3; }
    int fail = 0;
    for (int i=3; i<argc; ++i) {
        const char *name=argv[i];
        if (name[0]=='_') name++;
        dlerror();
        void *a=dlsym(ref,name);
        const char *e=dlerror();
        if (e || !a) { fprintf(stderr,"FAIL provider %s: %s\n",name,e?e:"null"); fail++; continue; }
        dlerror();
        void *b=dlsym(alias,name);
        e=dlerror();
        if (e || !b || a!=b) { fprintf(stderr,"FAIL reexport %s: %s\n",name,e?e:"not the provider address"); fail++; continue; }
        printf("PASS %s\n",name);
    }
    return fail?1:0;
}
EOF
echo "Stage 2: compile probe object"
if ! clang -c "$lab/probe.c" -o "$lab/probe.o"; then
    clang -### -c "$lab/probe.c" -o "$lab/probe.o" 2>&1 || :
    exit 1
fi
echo "Stage 3: direct linker $(command -v ld)"
ld -arch x86_64 -platform_version macos 26.5 26.5 -o "$lab/probe" "$lab/probe.o" -L/usr/lib -lSystem
ls -l "$lab/probe"
build() {
    missing=$1
    provider=$2
    install=$3
    target=$4
    expected=$5
    list="$lab/$missing.imports"
    awk -v p="$missing" 'index($0,"(from " p ")") && !index($0,"weak external") {
        for(i=1;i<=NF;i++) if ($i=="external") { print $(i+1); break }
    }' "$input" | sort -u > "$list"
    count=$(wc -l < "$list" | tr -d ' ')
    if [ "$count" != "$expected" ]; then echo "Unexpected imports for $missing: $count (expected $expected)"; return 1; fi
    nm -gU "$provider" | awk '{print $NF}' > "$lab/provider.exports"
    while IFS= read -r sym; do
        if ! grep -Fxq -- "$sym" "$lab/provider.exports"; then echo "Missing provider symbol: $sym"; return 1; fi
    done < "$list"
    ld -dylib -arch x86_64 -platform_version macos 26.5 26.5 \
        -install_name "$install" -reexport_library "$provider" \
        "$lab/empty.o" -L/usr/lib -lSystem -o "$target"
    # Confirm LC_REEXPORT_DYLIB records the original provider.
    if ! otool -l "$target" | awk -v expected="$provider" '
        $1=="cmd" {c=$2}
        c=="LC_REEXPORT_DYLIB" && $1=="name" {
            sub(/^[[:space:]]*name[[:space:]]+/,"")
            sub(/[[:space:]]+\(offset [0-9]+\)$/,"")
            if ($0==expected) found=1
        }
        END {exit !found}
    '; then echo "Missing expected LC_REEXPORT_DYLIB: $missing"; return 1; fi
    printf '\n== %s; %s imports ==\n' "$missing" "$count"
    # Import names contain no whitespace; disable glob expansion before word splitting.
    set -f
    "$lab/probe" "$provider" "$target" $(cat "$list")
}
d=/usr/lib/swift/libswiftDarwin.dylib
for n in 1 2 3; do
    case "$n" in 1) count=3;; 2) count=2;; 3) count=1;; esac
    name="libswift_DarwinFoundation$n"
    build "$name" "$d" "/usr/lib/swift/$name.dylib" "$lab/swift/$name.dylib" "$count"
done
build _LocationEssentials "/System/Library/Frameworks/CoreLocation.framework/Versions/A/CoreLocation" \
    "/System/Library/Frameworks/_LocationEssentials.framework/Versions/A/_LocationEssentials" \
    "$lab/frameworks/_LocationEssentials.framework/Versions/A/_LocationEssentials" 1
echo 'PASS: 4 isolated libraries, 7 exact symbols resolve to the same addresses.'
echo 'Not an app launch or ABI-behavior test. Nothing installed.'
