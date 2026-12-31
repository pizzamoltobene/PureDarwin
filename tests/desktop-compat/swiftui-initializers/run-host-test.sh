#!/bin/sh
# SPDX-License-Identifier: APSL-2.0
# Host-only regression. Rendering adapter types are test scaffolding, not shipped.
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=${SOURCE_ROOT:-$(git -C "$here" rev-parse --show-toplevel)}
lab=$(mktemp -d "${TMPDIR:-/tmp}/pd-swiftui-host.XXXXXX")
echo "Lab: $lab"
python3 - "$root" "$lab" <<'PY'
import pathlib,sys
src=pathlib.Path(sys.argv[1])/'src/Frameworks/SwiftUI'; out=pathlib.Path(sys.argv[2])
out.joinpath('Storage.swift').write_text(src.joinpath('Storage.swift').read_text())
for fn,begin,end,target in [
 ('ViewsExtra.swift','public struct ProgressView<','public struct ViewThatFits<','ProgressView-extracted.swift'),
 ('Controls.swift','public struct TextField<','public struct Slider<','TextField-extracted.swift')]:
 s=src.joinpath(fn).read_text()
 out.joinpath(target).write_text('import Foundation\n'+s[s.index(begin):s.index(end)])
PY
cd "$lab"
mkdir module-cache
export CLANG_MODULE_CACHE_PATH="$lab/module-cache"
swiftc_path=${SWIFTC:-swiftc}
"$swiftc_path" -module-cache-path "$lab/module-cache" -swift-version 5 -module-name SwiftUI -enable-library-evolution -O "$here/HostTestSupport.swift" Storage.swift ProgressView-extracted.swift TextField-extracted.swift "$here/main.swift" -o host-test
./host-test
if [ "$(uname -s)" = Darwin ]; then
 "$swiftc_path" -module-cache-path "$lab/module-cache" -swift-version 5 -module-name SwiftUI -enable-library-evolution -parse-as-library -O -emit-library -o libSwiftUI-harness.dylib "$here/HostTestSupport.swift" Storage.swift ProgressView-extracted.swift TextField-extracted.swift
 nm -gUj libSwiftUI-harness.dylib >exports
 for symbol in '_$s7SwiftUI10AppStorageV12wrappedValue_5storeACySbGSb_SSSo14NSUserDefaultsCSgtcSbRszlufC' '_$s7SwiftUI12ProgressViewVA2A05EmptyD0VRs_rlEyACyAA4TextVAEGAA18LocalizedStringKeyVcAGRszrlufC' '_$s7SwiftUI9TextFieldVA2A0C0VRszrlE_4text6promptACyAEGAA18LocalizedStringKeyV_AA7BindingVySSGAESgtcfC'; do
   grep -Fx "$symbol" exports
 done
 echo 'PASS: three exact native Mach-O exports'
else
 echo 'Host behavior only; Darwin ABI check requires macOS.'
fi
