#!/bin/sh
# Isolated UTType smoke: use the raw binary archive, no base64 needed.
set -eu
lab=$(mktemp -d "${TMPDIR:-/tmp}/pd-uti-smoke.XXXXXX")
printf 'Lab: %s\n' "$lab"
curl -fL 'https://raw.githubusercontent.com/pizzamoltobene/PureDarwin/4d1420cb07d40ca50767ff40df4cb8675a676286/tests/desktop-compat/uti/pd-uti-smoke.tar.gz' -o "$lab/package.tar.gz"
expected=32597a1fb5e61d78e7b05b4e9505fa40cd7e2b8cc5642a72663a56d0c4287aea
if command -v shasum >/dev/null 2>&1; then
  actual=$(shasum -a 256 "$lab/package.tar.gz" | awk '{print $1}')
elif command -v sha256sum >/dev/null 2>&1; then
  actual=$(sha256sum "$lab/package.tar.gz" | awk '{print $1}')
elif command -v openssl >/dev/null 2>&1; then
  actual=$(openssl dgst -sha256 "$lab/package.tar.gz" | awk '{print $NF}')
elif command -v python3 >/dev/null 2>&1; then
  actual=$(python3 -c 'import hashlib,sys; print(hashlib.sha256(open(sys.argv[1],"rb").read()).hexdigest())' "$lab/package.tar.gz")
else
  echo 'No SHA256 utility found; stopping.' >&2; exit 2
fi
[ "$actual" = "$expected" ] || { echo 'Package checksum mismatch; stopping.' >&2; exit 3; }
tar -xzf "$lab/package.tar.gz" -C "$lab"
printf 'PASS: package SHA256 %s\n' "$actual"
if [ "${1:-}" = "--verify-only" ]; then exit 0; fi
cd "$lab"
./uti-smoke
printf 'PASS: isolated smoke; nothing installed.\n'
