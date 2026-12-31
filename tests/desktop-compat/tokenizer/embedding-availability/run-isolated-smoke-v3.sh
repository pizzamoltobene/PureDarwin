#!/bin/sh
# Isolated NaturalLanguage smoke: use the raw binary archive, no base64 needed.
set -eu
lab=$(mktemp -d "${TMPDIR:-/tmp}/pd-nl-smoke.XXXXXX")
printf 'Lab: %s\n' "$lab"
curl -fL 'https://raw.githubusercontent.com/pizzamoltobene/PureDarwin/9158b4bc589d850101d67e340066c015ba730146/tests/desktop-compat/tokenizer/embedding-availability/pd-natural-language-smoke-v2.tar.gz' -o "$lab/package.tar.gz"
expected=895b762d26fde37e1a8d60396746ee23a9ab7f1b6d3197a57640441d09ccbdec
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
./smoke-archive-link "$lab/NaturalLanguage-archive-link.dylib" NLTokenizer "$lab/libswiftNaturalLanguage-archive-link.dylib"
printf 'PASS: isolated smoke; nothing installed.\n'
