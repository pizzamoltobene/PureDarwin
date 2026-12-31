# Full historical-input KC: unresolved import audit

2026-12-31 UTC; historical inputs only. No installation or hardware activation.

The complete reference and candidate builds (16 AuxKC modules) have identical unresolved records even when keyed by **consumer + symbol + record kind**, not just by symbol count. There are 39 unique names, 46 consumer-symbol pairs (44 strong, 2 weak), 46 UNRESOLVED symbol-table messages and 48 BIND UNRESOLVED panic-trampoline messages. The 94 total messages are not 94 separate missing symbols. Both reports exclude dyld_stub_binder. Exact standalone x86_64 input Mach-O symbol tables were inspected with nm -m -g, using the rebuilt shared KPI for the candidate, and direct named external definitions were searched across all supplied code-bearing boot/aux binaries and kernel.

- 44 strong consumer-symbol pairs have no exact external definition in the supplied binaries. This is **not a fully linked safe runtime**. The 31 USB pairs are existing IOUSBFamily/IOUSBCompositeDriver imports, not newly caused by the Radeon patch; do not remove USB drivers or assume keyboard safety.
- The seven strong diagnoseReport imports across graphics modules are historical ABI gaps: IOFramebuffer.h declares the virtual diagnostic method, but IOFramebuffer.cpp has no implementation. The Radeon-specific override explicitly returns kIOReturnUnsupported and exports no fabricated diagnostic data. AMDGPU, i915, Nouveau and several non-DRM framebuffer classes still reference the base method. A source-level base implementation that truthfully reports unsupported is a candidate for separate build and ABI testing; not a release fix yet. Do not modify IOGraphicsFamily in place.
- i915 also has a strong missing strstr; existing IOGraphicsFamily references lzvn_decode; iwlwifi imports cpuset_root and intr_setaffinity. Each needs its actual API contract, not an arbitrary replacement.
- The two weak platform imports have exact exports in PDLinuxKPI, but the builder consumes PDFreeBSDKPI first. The linker's resolve_import maps unresolved names to the panic trampoline regardless of weak status. Weak checks in source therefore do not establish runtime safety. Both calls occur on the device-tree platform path; the Radeon PCI path is distinct. Fixups require separate weak/forward-reference tests and an explicit provider policy, not global masking.
- PDDRMradeon, PDDRMvirtio and archived PDFBSDbwfm had no non-binder unresolved messages. This is strictly link-time evidence; no device attach, firmware load, DMA/interrupts, scanout, Wi-Fi traffic, or keyboard fallback was tested.
- The originally installed boot/aux hashes are still unknown. Even an identical count cannot authorize replacing the system.

## Exact consumer-symbol pairs

| Consumer | Symbol | Table | Panic bind | Import | Direct provider |
|---|---|---:|---:|---|---|
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice10SetAddressEt` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice16ReturnExtraPowerEjj` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice17RequestExtraPowerEjj` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice20GetDeviceInformationEPj` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice22GetExtraPowerAllocatedEj` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice22_RESERVEDIOUSBDevice17Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice22_RESERVEDIOUSBDevice18Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice22_RESERVEDIOUSBDevice19Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice28OpenOrCloseAllInterfacePipesEb` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice31DoLocationOverrideAndModelMatchEv` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBDevice8MakePipeEPK23IOUSBEndpointDescriptorP42IOUSBSuperSpeedEndpointCompanionDescriptorP14IOUSBInterface` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN11IOUSBPipeV29metaClassE` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface11ReopenPipesEv` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface11UnlinkPipesEv` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface15RecreateStreamsEv` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface15RememberStreamsEv` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface16EnableRemoteWakeEb` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface18GetInterfaceStatusEPt` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface21GetEndpointPropertiesEhhhPhPtS0_` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface23GetEndpointPropertiesV3EP23IOUSBEndpointProperties` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25SetFunctionSuspendFeatureEh` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface10Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface11Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface12Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface13Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface14Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface15Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface16Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface17Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface18Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `__ZN14IOUSBInterface25_RESERVEDIOUSBInterface19Ev` | 1 | 1 | strong | NONE |
| org.puredarwin.iokit.IOUSBFamily | `_gUSBStackDebugFlags` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.IOUSBCompositeDriver | `_gUSBStackDebugFlags` | 1 | 1 | strong | NONE |
| com.apple.iokit.IOGraphicsFamily | `__ZN13IOFramebuffer14diagnoseReportEPvS0_S0_S0_` | 1 | 1 | strong | NONE |
| com.apple.iokit.IOGraphicsFamily | `_lzvn_decode` | 1 | 1 | strong | NONE |
| com.ravynos.iokit.IOGOPFramebuffer | `__ZN13IOFramebuffer14diagnoseReportEPvS0_S0_S0_` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.IOVirtIOGPU | `__ZN13IOFramebuffer14diagnoseReportEPvS0_S0_S0_` | 1 | 1 | strong | NONE |
| org.puredarwin.kpi.freebsd | `_pd_lkpi_platform_attach` | 1 | 2 | weak | org.puredarwin.kpi.linux |
| org.puredarwin.kpi.freebsd | `_pd_lkpi_platform_bsddev` | 1 | 2 | weak | org.puredarwin.kpi.linux |
| org.puredarwin.driver.PDDRMamdgpu | `__ZN13IOFramebuffer14diagnoseReportEPvS0_S0_S0_` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.PDDRMi915 | `__ZN13IOFramebuffer14diagnoseReportEPvS0_S0_S0_` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.PDDRMi915 | `_strstr` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.PDDRMnouveau | `__ZN13IOFramebuffer14diagnoseReportEPvS0_S0_S0_` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.PDFBSDiwlwifi | `_cpuset_root` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.PDFBSDiwlwifi | `_intr_setaffinity` | 1 | 1 | strong | NONE |
| org.puredarwin.driver.PDMS9133 | `__ZN13IOFramebuffer14diagnoseReportEPvS0_S0_S0_` | 1 | 1 | strong | NONE |
