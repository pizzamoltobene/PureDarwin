# Historical paired kernel collection: zero unresolved functional bindings

Native AppleClang/CMake build, without installation or changes to the active system.
The XNU LinuxKPI adapter has no working IRQ-affinity backend. Reject non-null
affinity hints with EOPNOTSUPP, rather than reporting false success; clearing a
hint that was never installed succeeds. The FreeBSD implementation is unchanged.
The Intel Wi-Fi driver logs a failed optional hint and continues. This is an
explicit unsupported capability, not implemented affinity or a hardware test.

AppleClang cannot evaluate typeof on the counted_by flexible survey arrays.
Both Intel scan paths retain their counted_by annotations and checked allocation
sizes, with explicit count assignment after allocation.

- Native PDFBSDiwlwifi SHA-256: b1ef44a5861164a5a48059eafff1e2b5483ce9833284459db52590b432a7bcc2
- Removed imports: _cpuset_root and _intr_setaffinity.
- Host test: actual inline function extracted and compiled with ASan and UBSan.
- BootKC SHA-256: ab1975225a17c684e90009c2f7150aa1ca7768245ed0c76cda43c0a0edafd82d
- AuxKC SHA-256: bb47add839b13956e7ee0bdd9dfabbf811298882b3f0dd96d8ccb7abff28e361
- 16 identical auxiliary module identifiers; 53713 chained pointers, 40846
  within AuxKC and 12867 into BootKC; zero unresolvable pointers.
- Zero non-binder unresolved records; zero newly introduced unresolved records.
- The historical 39 functional bindings have been resolved through staged
  provider repairs. dyld_stub_binder artifacts are counted separately.

The isolated builder's opt-in forward-binding diagnostic is not a production
kernel collection builder. This comparison uses archived input modules and a
rebuilt set of GPU modules. It does not prove runtime ABI, boot slide/KASLR,
actual hardware attachment, graphics acceleration, or safe installation.
The physical machine and its EFI, installed kernels, and macOS were not modified.
Before a physical boot, verify current image provenance and independent rollback,
plus actual PCI/GMUX/ACPI state. Never overwrite the known-good boot path.
