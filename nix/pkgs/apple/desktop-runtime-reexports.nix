# SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
# Optional x86_64 runtime reexports. Not added to the default system image.
# The reference implementations and exact seven addresses were verified on
# PureDarwin 25.5.0. This derivation must still be built and image-tested.
{ stdenv
, lib
, darwinCrossToolchain
, nativeLd
, appleSdk
, libSystem
, swiftRuntime
, appFrameworks
, targetTriple ? "x86_64-apple-darwin20.4"
}:

assert lib.hasPrefix "x86_64-" targetTriple;

stdenv.mkDerivation {
  pname = "puredarwin-desktop-runtime-reexports";
  version = "0.1";
  dontUnpack = true;
  dontFixup = true;
  nativeBuildInputs = [ darwinCrossToolchain nativeLd ];

  buildPhase = ''
    runHook preBuild
    CC=${darwinCrossToolchain}/bin/${targetTriple}-clang
    NM=${darwinCrossToolchain}/bin/${targetTriple}-nm
    OTOOL=${darwinCrossToolchain}/bin/${targetTriple}-otool
    LD=${nativeLd}/bin/ld
    SDK=${appleSdk}/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk
    SWIFT=${swiftRuntime}/usr/lib/swift/libswiftDarwin.dylib
    LOCATION=${appFrameworks}/System/Library/Frameworks/CoreLocation.framework/Versions/A/CoreLocation

    mkdir -p stage/usr/lib/swift stage/System/Library/Frameworks/_LocationEssentials.framework/Versions/A
    printf '%s\n' '/* re-export only; no new implementation */' > empty.c
    "$CC" -isysroot "$SDK" -mmacosx-version-min=26.5 -c empty.c -o empty.o

    build_reexport() {
      provider=$1
      expected_install=$2
      alias_install=$3
      target=$4
      shift 4

      # Fail closed if the exact validated import symbols aren't provided by
      # this build of the dependency; do not substitute empty functions.
      "$NM" -g --defined-only "$provider" | awk '{ print $NF }' > provider.exports
      for symbol in "$@"; do
        if ! grep -Fxq -- "$symbol" provider.exports; then
          echo "Provider missing $symbol: $provider" >&2
          return 1
        fi
      done

      "$LD" -dylib -arch x86_64 -platform_version macos 26.5 26.5 \
        -syslibroot "$SDK" -install_name "$alias_install" \
        -reexport_library "$provider" empty.o \
        -L${libSystem}/usr/lib -lSystem \
        -dylib_file /usr/lib/system/libdyld.dylib:${libSystem}/usr/lib/system/libdyld.dylib \
        -o "$target"

      # Verify the load command has the target-system path, not a Nix store path.
      "$OTOOL" -l "$target" | awk -v expected="$expected_install" '
          $1=="cmd" { c=$2 }
          c=="LC_REEXPORT_DYLIB" && $1=="name" {
            sub(/^[[:space:]]*name[[:space:]]+/, "")
            sub(/[[:space:]]+\(offset [0-9]+\)$/, "")
            if ($0==expected) found=1
          }
          END { exit !found }'
    }

    build_reexport "$SWIFT" /usr/lib/swift/libswiftDarwin.dylib \
      /usr/lib/swift/libswift_DarwinFoundation1.dylib \
      stage/usr/lib/swift/libswift_DarwinFoundation1.dylib \
      '_$s6Darwin14POSIXErrorCodeO8rawValueACSgs5Int32V_tcfC' \
      '_$s6Darwin14POSIXErrorCodeO8rawValues5Int32Vvg' \
      '_$s6Darwin5errnos5Int32Vvg'
    build_reexport "$SWIFT" /usr/lib/swift/libswiftDarwin.dylib \
      /usr/lib/swift/libswift_DarwinFoundation2.dylib \
      stage/usr/lib/swift/libswift_DarwinFoundation2.dylib \
      '_$s6Darwin6stderrSpySo7__sFILEVGvg' \
      '_$s6Darwin6stdoutSpySo7__sFILEVGvg'
    build_reexport "$SWIFT" /usr/lib/swift/libswiftDarwin.dylib \
      /usr/lib/swift/libswift_DarwinFoundation3.dylib \
      stage/usr/lib/swift/libswift_DarwinFoundation3.dylib \
      '_$s6Darwin7SIG_IGNyys5Int32VXCvg'
    build_reexport "$LOCATION" /System/Library/Frameworks/CoreLocation.framework/Versions/A/CoreLocation \
      /System/Library/Frameworks/_LocationEssentials.framework/Versions/A/_LocationEssentials \
      stage/System/Library/Frameworks/_LocationEssentials.framework/Versions/A/_LocationEssentials \
      '_OBJC_CLASS_$_CLLocation'

    F=stage/System/Library/Frameworks/_LocationEssentials.framework
    ln -s A "$F/Versions/Current"
    ln -s Versions/Current/_LocationEssentials "$F/_LocationEssentials"
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall
    mkdir -p "$out"
    cp -a stage/. "$out/"
    runHook postInstall
  '';

  meta = {
    description = "Isolated compatibility reexports for split Darwin Swift and location runtime libraries";
    platforms = lib.platforms.unix;
  };
}
