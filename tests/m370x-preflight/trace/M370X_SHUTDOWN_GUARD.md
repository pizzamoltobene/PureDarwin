# M370X shutdown guard and persistent experiment watcher

Physical hardware-trace attempt blanked the screen. A repeat/reboot
produced a photographed console showing the root filesystem unmounted,
MACH Reboot and PM waiting on PDDRMradeon while the delayed worker
continued through A7, B6, D3. Both rolling disk log snapshots were
subsequently overwritten by the repeat boot and ended at 38–42 seconds;
the gpualive4 marker was from the previous successful diagnostic, not
this attempt. Offline ext4 was clean. This establishes a shutdown/attach
race, not the final root cause of the original black display.

XNU sets get_system_inshutdown() at the start of reboot_kernel, before
process exit and filesystem unmount. It is exported by the target kernel.
The delayed M370X worker now checks that flag before PCI enable steps,
after its diagnostic pauses, and before taking the Linux PCI path; the
shared and LinuxKPI phases check again before the actual GPU callback.
The existing lock still serializes with stop/shutdown. Do not interrupt
or release a GPU that has already entered hardware init. A race after
the final gate is still possible; these guards do not constitute an
atomic shutdown/attach transaction.

The standalone m370x-watch.sh records timestamped samples of relevant
kernel messages into a different, append-only per-experiment journal
and syncs each sample; boot-log rotation cannot erase its previous
samples. Use sudo sh /m370x-watch.sh immediately after booting the
experimental image. Default 120 samples / 2-second sleep then sync
and shutdown -h (wall time includes sampling and writes). --check runs
two samples and does not power off. The watcher is manually invoked only.

Local Xcode build generated the paired kernel collections with 16 Aux
entries, 53,719 chained pointers, no new non-binder unresolved or
unresolvable entries. The experimental boot image enables actual
hardware attach and can still blank/freeze the laptop. The rollback
target is the proven PCI-probe-only pair, not the failed previous
hardware-trace pair. Generic VM does not exercise Apple Radeon.
