#!/bin/bash
set -euo pipefail
[ "$#" -eq 1 ] || { echo "usage: $0 PUREDARWIN_SOURCE_ROOT" >&2; exit 2; }
SOURCE="$(cd "$1" && pwd)/src/Kernel/Extensions/IOUSBFamily/IOUSBFamily"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cp "$HERE/endpoint-test.cpp" "$HERE/status-test.cpp" "$WORK"/
python3 - "$SOURCE/IOUSBInterface.cpp" "$WORK/status-method.inc" <<'PY'
import sys
from pathlib import Path
s=Path(sys.argv[1]).read_text()
a=s.index("IOReturn IOUSBInterface::GetInterfaceStatus(USBStatus *status)")
start=s.index("{",a)
depth=0
for k in range(start,len(s)):
    if s[k]=="{":depth+=1
    elif s[k]=="}":
        depth-=1
        if depth==0:
            Path(sys.argv[2]).write_text(s[a:k+1]+"\n")
            break
else: raise SystemExit("method body not found")
PY
cd "$WORK"
xcrun clang++ -std=c++11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -I "$SOURCE" endpoint-test.cpp -o endpoint-test
xcrun clang++ -std=c++11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all status-test.cpp -o status-test
./endpoint-test
./status-test
