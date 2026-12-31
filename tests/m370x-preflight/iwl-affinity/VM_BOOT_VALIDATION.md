# Historical paired KC: disposable VM boot validation

2026-12-31. VirtualBox 7.2.20, Intel x86_64, 2 CPUs, 2048 MiB RAM,
EFI64, ICH9/SATA AHCI, VMSVGA, USB and networking disabled.

The known bootable PureDarwin 2026.12.1 disk image was copied to a new lab.
The test BootKC replaced only EFI/BOOT/kernel on the cloned FAT image.
The test AuxKC replaced only /Library/KernelCollections/AuxiliaryKernelExtensions.kc
on the cloned ext4 image; byte-for-byte roundtrip and e2fsck -fn passed.
Both partitions were inserted at verified original GPT offsets into a cloned raw
disk, converted to a new VDI, then booted in a separately registered VM.
The original VM and physical disks were not changed.

- BootKC SHA-256 ab1975225a17c684e90009c2f7150aa1ca7768245ed0c76cda43c0a0edafd82d, 38387712 bytes.
- AuxKC SHA-256 bb47add839b13956e7ee0bdd9dfabbf811298882b3f0dd96d8ccb7abff28e361, 46030848 bytes.
- Serial: loader reported kernel size 38387712 bytes.
- Darwin Kernel Version 25.5.0; BSD root disk0s2; launchd started.
- KextLog: Loading Aux KC from file /Library/KernelCollections/AuxiliaryKernelExtensions.kc.
- KextLog: Collection UUID matches with loaded KCs.
- neuswc opened IOGOPFramebuffer and drew the graphical first-login screen;
  serial shell prompt appeared. No panic signatures in captured log.
- Screenshot and serial log retained locally; VM saved at first-login prompt.

This is a real boot of the diagnostic pair in a disposable VM, not physical GPU
attachment. GOP framebuffer presentation is not accelerated Radeon/DRM/Mesa.
The default boot configuration/VM does not reproduce the MacBookPro11,5 GMUX,
Apple-specific ACPI, PCI BARs, display routing or the real ext4 installation.
Before an actual test, compare live image identities, establish independent
rollback, and verify PCI/GMUX/VBIOS with read-only checks.
