#!/usr/bin/env python3
"""Build the PureDarwin Combine sources with Xcode and link archived target libraries."""
import argparse
from pathlib import Path
import subprocess

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("source_tree", type=Path)
p.add_argument("archive_root", type=Path, help="extracted target Swift dylibs and Combine framework")
p.add_argument("providers", type=Path, help="extracted target transitive dylibs")
p.add_argument("output", type=Path)
a = p.parse_args()
source, root, provider_dir, out = [v.resolve() for v in
    (a.source_tree, a.archive_root, a.providers, a.output)]
out.mkdir(parents=True, exist_ok=True)
def run(args):
    subprocess.run([str(x) for x in args], cwd=out, check=True)
def read(args):
    return subprocess.check_output([str(x) for x in args], cwd=out, text=True)
sdk = read(["xcrun", "--show-sdk-path"]).strip()
swift = root / "usr/lib/swift"
reference = root / "System/Library/Frameworks/Combine.framework/Versions/A/Combine"
sources = sorted((source / "src/Frameworks/Combine").glob("*.swift"))
if not sources or not reference.is_file():
    raise SystemExit("Missing target Combine reference or source files")
modules = out / "modules"
mod = modules / "Combine.swiftmodule"
mod.mkdir(parents=True, exist_ok=True)
common = ["xcrun", "swiftc", "-target", "x86_64-apple-macosx13.0",
    "-sdk", sdk, "-module-name", "Combine", "-parse-as-library",
    "-enable-library-evolution", "-swift-version", "5",
    "-module-cache-path", out / "cache",
    "-Xfrontend", "-disable-objc-attr-requires-foundation-module",
    "-Xfrontend", "-disable-availability-checking"]
run(common + ["-no-verify-emitted-module-interface", "-emit-module",
    "-emit-module-path", mod / "x86_64-apple-macos.swiftmodule",
    "-emit-module-interface-path", mod / "x86_64-apple-macos.swiftinterface"] + sources)
run(common + ["-O", "-whole-module-optimization", "-emit-object",
    "-o", "Combine-native.o"] + sources)
(out / "CombineProbe.swift").write_text(
    "import Combine\npublic func pdCombineProbe(_ n: Int) -> Just<Int> { Just(n) }\n")
run(["xcrun", "swiftc", "-target", "x86_64-apple-macosx26.5", "-sdk", sdk,
    "-I", modules, "-module-cache-path", out / "cache", "-emit-object",
    "-parse-as-library", "CombineProbe.swift", "-o", "CombineProbe.o"])
providers = {x.name:x for x in provider_dir.iterdir() if x.is_file()}
providers.update({x.name:x for x in swift.iterdir() if x.is_file()})
providers["Combine"] = reference
maps = []
for x in sorted(providers.values()):
    r = subprocess.run(["otool", "-D", str(x)], capture_output=True, text=True)
    lines = r.stdout.splitlines()
    if len(lines) > 1 and lines[1].startswith("/"):
        maps += ["-dylib_file", lines[1]+":"+str(x)]
base = ["xcrun", "ld", "-dylib", "-arch", "x86_64",
        "-platform_version", "macos", "26.5", "26.5"]
required = ["libSystem.B.dylib", "libobjc.A.dylib",
            "libswiftCore.dylib", "libswift_Concurrency.dylib"]
weak = ["libswiftObjectiveC.dylib", "libswiftDarwin.dylib",
        "libswift_Builtin_float.dylib", "libswift_StringProcessing.dylib"]
for name, install, obj, extra in [
    ("Combine-native.dylib", "/System/Library/Frameworks/Combine.framework/Versions/A/Combine",
        "Combine-native.o", ["-compatibility_version", "1.0.0"]),
    ("CombineProbe.dylib", "@rpath/CombineProbe.dylib", "CombineProbe.o", [])]:
    direct = required + (["Combine"] if obj == "CombineProbe.o" else [])
    args = base + ["-install_name", install, "-o", name, obj] + maps + extra
    args += [str(providers[x]) for x in direct]
    for x in weak:
        if x in providers:
            args += ["-weak_library", str(providers[x])]
    run(args)
    run(["otool", "-L", name])
def exports(path):
    return {line.split()[-1] for line in read(["nm", "-gU", path]).splitlines() if line.strip()}
old, new = exports(reference), exports(out / "Combine-native.dylib")
removed, added = old-new, new-old
(out / "removed-symbols.txt").write_text("\n".join(sorted(removed)))
(out / "added-symbols.txt").write_text("\n".join(sorted(added)))
print(f"Reference {len(old)}; candidate {len(new)}; shared {len(old&new)}; removed {len(removed)}; added {len(added)}", flush=True)
if removed or added:
    raise SystemExit("Export-set mismatch: review before any deployment")
print("PASS: native build, archived target link, exact symbol-set comparison. No target runtime test.")
