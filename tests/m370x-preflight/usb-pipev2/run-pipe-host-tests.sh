#!/bin/bash
set -euo pipefail
[ "$#" -eq 1 ] || { echo "usage: $0 PUREDARWIN_SOURCE_ROOT" >&2; exit 2; }
SRC="$(cd "$1" && pwd)/src/Kernel/Extensions/IOUSBFamily/IOUSBFamily"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cp "$HERE/pipev2-test.cpp" "$HERE/lifecycle-test.cpp" "$HERE/device-info-test.cpp" "$WORK"/
python3 - "$SRC" "$WORK" <<'PY'
from pathlib import Path
import sys,re
u=Path(sys.argv[1]);w=Path(sys.argv[2])
for cls,names,output in [
 ("IOUSBPipeV2",["Abort","Read","Write","SupportsStreams","CreateStreams","GetConfiguredStreams","GetMaxBurst","GetMult","GetBytesPerInterval"],"pipev2-methods.inc"),
 ("IOUSBInterface",["ClosePipesGated","ReopenPipesGated","RememberStreams","RecreateStreams","UnlinkPipes","ReopenPipes","ClosePipes"],"lifecycle-methods.inc"),
 ("IOUSBDevice",["GetDeviceInformation","DoLocationOverrideAndModelMatch"],"device-info-methods.inc")]:
 s=(u/(cls+".cpp")).read_text();out=[]
 for name in names:
  a=re.search(r"(?m)^\w+ "+cls+r"::"+name+r"\(",s).start()
  b=s.index("{",a);depth=0
  for i in range(b,len(s)):
   if s[i]=="{":depth+=1
   elif s[i]=="}":
    depth-=1
    if not depth:out.append(s[a:i+1]);break
  else:raise SystemExit("missing method body")
 (w/output).write_text("\n\n".join(out)+"\n")
PY
for n in pipev2-test lifecycle-test device-info-test; do
 xcrun clang++ -std=c++11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all "$WORK/$n.cpp" -o "$WORK/$n"
 "$WORK/$n"
done
