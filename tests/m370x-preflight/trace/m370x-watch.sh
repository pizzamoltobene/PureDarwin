#!/bin/sh
# Diagnostic only. Run manually as root, immediately after the experimental boot.
# Keep this file separate from pd-dmesg-save's two rotating boot snapshots.
set -eu
umask 077
[ "$(id -u)" = 0 ] || { echo 'Run with sudo'; exit 1; }
log=/var/log/m370x-watch-guard.txt
case "${1:-}" in
  '') count=120; poweroff=1 ;;
  --check) count=2; poweroff=0 ;;
  *) echo 'Usage: sudo sh /m370x-watch.sh [--check]'; exit 2 ;;
esac
printf '\n===== M370X WATCH START =====\n' >> "$log"
date >> "$log"
date > /var/log/gpualive7-start
sync
echo "M370X watcher started, $count samples, 2-second interval."
i=0
while [ "$i" -lt "$count" ]; do
    { printf '\n----- sample %s -----\n' "$i"; date; dmesg | grep -Ei 'M370X|radeon|drm|ATOM|firmware' | tail -100 || true; } >> "$log"
    sync
    sleep 2
    i=$((i+1))
done
if [ "$poweroff" = 1 ]; then
    date > /var/log/gpualive7
    sync
    shutdown -h
fi
