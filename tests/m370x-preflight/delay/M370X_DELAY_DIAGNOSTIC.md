# Apple Radeon M370X: delayed diagnostic attach

Experimental bring-up for PCI 1002:6821, subsystem 106b:0149 only.

The first physical attach initialized VRAM, GART, MSI, firmware and hardware
rings, but the display went black. The subsequent VCE-deferred physical test
also showed a black screen; its only fresh persisted log ended before Radeon
attach, so it does **not** establish whether VCE was the culprit or even reached.
A filesystem journal/bitmap inconsistency after the forced power-off was
repaired and the previously validated boot pair was restored.

## Change

- Introduce a separate opt-in pdm370x_delay=30..120 (seconds), in conjunction
  with the existing pdm370x=1 opt-in. Zero preserves immediate attach.
- Reject out-of-range values and generic pddrm_delay on this exact Apple card.
  Other device IDs are not affected.
- The countdown does not call the explicit PCI bus-master/memory/I/O enable
  methods or the Linux attach path. If a worker cannot be allocated, do not
  silently fall back to immediate attach.
- Hold a retained worker and serialize delayed attach against stop/shutdown;
  cancellation while waiting prevents entry into the PCI enable/attach path.
  The existing driver still does not support runtime GPU detach.
- GOP expects Radeon on the exact same gated policy and retains its existing
  framebuffer during the countdown; the existing bounded checks apply once
  attachment begins. A displayed desktop or successful handoff is not assured.
- Existing VCE-defer behavior remains separate, and is not a production fix.

The delay gives launchd, the log saver and networking a chance to initialize
before GPU register changes. It cannot guarantee recovery of the final
messages in a hard lockup. If the machine remains reachable, use the local
network or graceful shutdown rather than forced power-off. No NVRAM writes
or changes to security settings are added here.

## Evidence

- Native AppleClang Radeon and GOP kext builds completed.
- Existing 13 preflight and 77 routing assertions, plus 176 preflight and
  1056 routing combinations and boundary checks, passed under ASan/UBSan.
- The paired BootKC/AuxKC historical-input test retained 16 auxiliary kexts,
  zero non-binder unresolved symbols, and 53,715 chained pointers with no
  unresolvable pointers.
- This is not proof of actual GPU initialization. A VM without PCI passthrough
  can only validate a compatible kernel boot, not this device's worker path.

Do not install a new boot pair without a known rollback pair and a clean
offline filesystem check. Do not interpret the absence of a new log as a
specific hardware failure.
