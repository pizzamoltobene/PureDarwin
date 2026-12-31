#!/bin/sh
# Read-only live Spot import audit. No launch/installation/permissions changes.
set -eu
export LC_ALL=C
b="$HOME/ChatGPT-extracted/ChatGPT.app/Contents/Resources/Spot.app/Contents/MacOS/ChatGPT Dot"
[ -f "$b" ] || { echo 'Spot executable not found at expected location'; exit 2; }
for tool in nm otool awk sort mktemp sed grep cat head touch; do
  command -v "$tool" >/dev/null || { echo "Missing tool: $tool"; exit 2; }
done
d=$(mktemp -d "${TMPDIR:-/tmp}/pd-spot-audit.XXXXXX")
printf 'Audit: %s\n' "$d"
uname -r
nm -m -u "$b" >"$d/nm-imports" 2>"$d/nm-errors" || { cat "$d/nm-errors"; exit 3; }
otool -l "$b" >"$d/load-commands"
awk '
/cmd LC_(LOAD_DYLIB|LOAD_WEAK_DYLIB|REEXPORT_DYLIB|LOAD_UPWARD_DYLIB|LAZY_LOAD_DYLIB)$/ { active=1; next }
active && /name / { x=$0; sub(/^.*name /,"",x); sub(/ \(offset.*$/,"",x); p=x; sub(/^.*\//,"",p); sub(/(\.[0-9]+|\.[A-Z])?\.dylib$/,"",p); print p "\t" x; active=0 }
' "$d/load-commands" >"$d/providers.tsv"
awk '
/\(undefined\).*external .*\(from / {
  p=$0; sub(/^.*\(from /,"",p); sub(/\).*$/,"",p)
  s=$0; sub(/^.*external /,"",s); sub(/ .*/,"",s)
  print p "\t" ($0 ~ /weak external/ ? "weak" : "strong") "\t" s
}
' "$d/nm-imports" >"$d/imports.tsv"
awk 'END {print "Parsed imports:",NR}' "$d/imports.tsv"
[ -s "$d/imports.tsv" ] || { echo "Import parser produced no records"; exit 3; }
mkdir "$d/cache"
# Cache per absolute provider path; use numeric ID instead of external hash tools.
: >"$d/cache.tsv"
: >"$d/summary"
: >"$d/details"
tab=$(printf '\t')
while IFS="$tab" read -r provider path; do
  [ -n "$provider" ] || continue
  # Check named imports only; do not confuse identically named libraries.
  awk -F '\t' -v p="$provider" '$1==p' "$d/imports.tsv" >"$d/current"
  [ -s "$d/current" ] || continue
  n=$(awk -F '\t' -v p="$provider" '$1==p {n++} END{print n+0}' "$d/providers.tsv")
  if [ "$n" -ne 1 ]; then continue; fi
  printf '%s\n' "$path" >"$d/queue"
  : >"$d/visited"
  : >"$d/exports"
  incomplete=0
  i=1
  while :; do
    q=$(sed -n "${i}p" "$d/queue"); [ -n "$q" ] || break
    i=$((i+1))
    if grep -F -x -q "$q" "$d/visited"; then continue; fi
    printf '%s\n' "$q" >>"$d/visited"
    case "$q" in /*) ;; *) incomplete=1; continue;; esac
    if [ ! -f "$q" ]; then incomplete=1; continue; fi
    id=$(awk -F '\t' -v p="$q" '$1==p {print $2; exit}' "$d/cache.tsv")
    if [ -z "$id" ]; then
      id=$(awk 'END{print NR+1}' "$d/cache.tsv")
      printf '%s\t%s\n' "$q" "$id" >>"$d/cache.tsv"
      if command -v dyld_info >/dev/null 2>&1 && dyld_info -exports "$q" >"$d/cache/$id.trie" 2>/dev/null; then
        awk '$1 ~ /^0x[0-9a-fA-F]+$/ {print $2}' "$d/cache/$id.trie" >"$d/cache/$id.sym"
      elif ! nm -gUj "$q" >"$d/cache/$id.sym" 2>"$d/cache/$id.err"; then
        touch "$d/cache/$id.bad"
      fi
      if otool -l "$q" >"$d/cache/$id.load" 2>/dev/null; then
        awk '/cmd LC_REEXPORT_DYLIB$/ { active=1; next } active && /name / {x=$0; sub(/^.*name /,"",x); sub(/ \(offset.*$/,"",x); print x; active=0}' "$d/cache/$id.load" >"$d/cache/$id.deps"
      else
        touch "$d/cache/$id.bad"; : >"$d/cache/$id.deps"
      fi
    fi
    if [ -f "$d/cache/$id.bad" ]; then incomplete=1; fi
    cat "$d/cache/$id.sym" >>"$d/exports"
    cat "$d/cache/$id.deps" >>"$d/queue"
  done
  sort -u "$d/exports" >"$d/sorted"
  awk -F '\t' -v p="$provider" -v bad="$incomplete" -v details="$d/details" '
  FILENAME==ARGV[1] { if(length($0)) found[$0]=1; next }
  { status=($3 in found)?"found":(bad?"incomplete":"not_found");
    count[$2 "\t" status]++; print $1 "\t" $2 "\t" status "\t" $3 >>details }
  END {for(k in count) print p "\t" k "\t" count[k]}' "$d/sorted" "$d/current" >>"$d/summary"
done <"$d/providers.tsv"
awk -F '\t' 'FILENAME==ARGV[1] { providers[$1]++; next } providers[$1]!=1 { n[$1 "\t" $2]++ } END { for(k in n) print k "\tambiguous_or_unknown\t" n[k] }' "$d/providers.tsv" "$d/imports.tsv" >>"$d/summary"
echo '=== TOTAL MATCHES (candidate only, not dyld proof) ==='
awk -F '\t' '{sum[$2 " " $3]+=$4} END {for(k in sum) print k,sum[k]}' "$d/summary" | sort
echo '=== Largest strong candidate gaps ==='
awk -F '\t' '$2=="strong" && $3!="found" {n[$1]+=$4} END{for(p in n) print n[p],p}' "$d/summary" | sort -nr | head -20
echo "Full counts: $d/summary"
echo "Exact symbols: $d/details"
echo 'Nothing installed.'
