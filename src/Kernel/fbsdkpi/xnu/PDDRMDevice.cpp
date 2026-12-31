// SPDX-License-Identifier: MIT
// the iokit face of a drm-kmod gpu driver: it owns the IOPCIDevice and runs
// the linux driver's probe and attach through the fbsdkpi layer

#include <IOKit/IOLib.h>
#include <IOKit/IOService.h>
#include <IOKit/pci/IOPCIDevice.h>
#include <pexpert/pexpert.h>
#include <kern/thread_call.h>
#include <kern/thread.h>
#include <string.h>

#include "pd_fbsd_os.h"
#include "pd_fbsd_attach.h"
#include "pd_fbsd_driver.h"
#include "pd_fbsd_xnu.h"
#include "pd_drm_fb.h"
#ifdef PDDRM_M370X_BRINGUP
#include "pd_m370x_preflight.h"
extern "C" int get_system_inshutdown(void);
extern "C" void pd_m370x_set_sysinit_probe(int);
extern "C" int pd_m370x_sysinit_probe_reached(void);
#endif
#ifdef PDDRM_AMD_PSP
#include "../../Extensions/IOGOPFramebuffer/pd_m370x_policy.h"
#endif

extern "C" const char *pd_driver_last_error(void);

// why the driver let go of the gpu, for IOGOPFramebuffer to show when it keeps the display
static void
pd_drm_note_status(IOService *gpu, const char *why)
{
	char line[224];
	const char *last = pd_driver_last_error();

	snprintf(line, sizeof(line), "%s%s%s", why, last[0] != '\0' ? ": " : "", last);
	gpu->setProperty("PDDRMStatus", line);
}

#define PDDRM_STR2(x)	#x
#define PDDRM_STR(x)	PDDRM_STR2(x)

// key bring-up lines go to serial too, the console moves to the screen partway through boot
// with debug=0x8 kprintf alone reaches serial, screen and log, IOLog too would print twice
static bool
pd_pddrm_log_kprintf(void)
{
	int debug = 0;
	return PE_parse_boot_argn("debug", &debug, sizeof(debug)) && (debug & 0x8) != 0;
}
#define PDDRM_LOG(fmt, ...) do { if (pd_pddrm_log_kprintf()) kprintf(fmt, ##__VA_ARGS__); else IOLog(fmt, ##__VA_ARGS__); } while (0)

class PDFBSD_CLASS : public IOService
{
	OSDeclareDefaultStructors(PDFBSD_CLASS);

public:
#if defined(PDDRM_OPT_IN_BOOTARG) || defined(PDDRM_OPT_OUT_BOOTARG)
	IOService *probe(IOService *provider, SInt32 *score) override;
#endif
	bool start(IOService *provider) override;
	void stop(IOService *provider) override;
	void systemWillShutdown(IOOptionBits specifier) override;
#ifdef PDDRM_M370X_BRINGUP
	void free() override;
#endif

private:
	bool attachLinux(void);
	static void attachLater(void *self, wait_result_t);

	IOPCIDevice *fPCI;
	void *fDevice;
	int fDelay;
#ifdef PDDRM_M370X_BRINGUP
	// Only the exact Apple target's dedicated diagnostic delay uses this
	// lock. Its retained worker can outlive stop, but never the object.
	IOLock *fM370XAttachLock = NULL;
	bool fM370XCancelled = false;
	bool fM370XTrace = false;
	bool fM370XLockProbe = false;
	bool fM370XSysinitProbe = false;
	void m370xProbeSysinit(void);
	void m370xProbeSharedAttachLock(void);
	void m370xCheckpoint(const char *stage);
	bool m370xMayAttach(void);
	void m370xCancelUnattached(void);
	static void attachM370XLater(void *self, wait_result_t);
#endif
};

OSDefineMetaClassAndStructors(PDFBSD_CLASS, IOService);


// an unclean stop leaves the PSP ring behind and the next create fails, so destroy rings
// through MP0 C2PMSG_64 first. False when the PSP does not answer, then the gpu is left alone.
#ifdef PDDRM_AMD_PSP
static bool
pd_amd_psp_ready(IOPCIDevice *pci)
{
	const IOByteCount mp0 = 0x16000 * 4;
	const IOByteCount msg64 = mp0 + 0x80 * 4, msg81 = mp0 + 0x91 * 4;
	IOMemoryMap *map = pci->mapDeviceMemoryWithRegister(kIOPCIConfigBaseAddress5,
		kIOMapInhibitCache);
	if (map == NULL)
		return false;
	// gpus before vega (polaris and older) have no psp, their register bar ends before mp0
	if (map->getLength() < msg81 + 4) {
		IOLog(PDDRM_STR(PDFBSD_CLASS) ": register bar of 0x%llx bytes ends before the psp, none to reset\n",
			(unsigned long long)map->getLength());
		map->release();
		return true;
	}
	volatile uint32_t *c64 = (volatile uint32_t *)(map->getVirtualAddress() + msg64);
	volatile uint32_t *c81 = (volatile uint32_t *)(map->getVirtualAddress() + msg81);
	uint32_t sos = *c81, before = *c64;
	bool ok = false;

	// a discrete gpu's secure os is not running at cold boot, the driver loads it
	if (sos == 0)
		ok = true;
	// the secure os reports its version in C2PMSG_81 once it runs
	else if (sos != 0xffffffff) {
		*c64 = 0x30000;
		for (int i = 0; i < 200 && (*c64 & 0x80000000) == 0; i++)
			IOSleep(10);
		ok = (*c64 & 0x80000000) != 0;
	}
	IOLog(PDDRM_STR(PDFBSD_CLASS) ": psp sos 0x%08x, destroy rings C2PMSG_64 0x%08x -> 0x%08x, %s\n",
		sos, before, *c64, sos == 0 ? "not started, the driver loads it" : ok ? "ready" : "NOT ANSWERING, leaving the gpu alone");
	map->release();
	return ok;
}
#endif

#if defined(PDDRM_OPT_IN_BOOTARG) || defined(PDDRM_OPT_OUT_BOOTARG)
// an opt-in driver stays out of the way unless its boot-arg asks for it, an opt-out one
// attaches unless its boot-arg is 0
#ifdef PDDRM_OPT_IN_BOOTARG
#define PDDRM_GATE_BOOTARG PDDRM_OPT_IN_BOOTARG
#define PDDRM_GATE_DEFAULT 0
#else
#define PDDRM_GATE_BOOTARG PDDRM_OPT_OUT_BOOTARG
#define PDDRM_GATE_DEFAULT 1
#endif
IOService *
PDFBSD_CLASS::probe(IOService *provider, SInt32 *score)
{
	int on = PDDRM_GATE_DEFAULT;
	IOPCIDevice *pci = OSDynamicCast(IOPCIDevice, provider);

#ifdef PDDRM_AMD_PSP
	// The Apple Cape Verde target uses legacy Radeon, not AMDGPU/PSP.
	// Decline before touching hardware or overwriting Radeon probe status.
	if (pci != NULL && pd_m370x_target(
	    pci->configRead16(kIOPCIConfigVendorID), pci->configRead16(kIOPCIConfigDeviceID),
	    pci->configRead16((UInt8)0x2c), pci->configRead16((UInt8)0x2e))) {
		PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": Apple M370X reserved for radeon; skipping AMDGPU\n");
		return NULL;
	}
#endif
	PE_parse_boot_argn(PDDRM_GATE_BOOTARG, &on, sizeof(on));
	// boot-arg pddrm_only=0xDDDD attaches only to that pci device id, to test one gpu of several
	int only = 0;
	if (pci != NULL && PE_parse_boot_argn("pddrm_only", &only, sizeof(only)) && only != 0 &&
	    pci->configRead16(kIOPCIConfigDeviceID) != (uint16_t)only) {
		PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": pddrm_only=0x%x, not attaching %04x\n", only,
		    pci->configRead16(kIOPCIConfigDeviceID));
		pci->setProperty("PDDRMStatus", "probe declined by the boot-arg pddrm_only");
		return NULL;
	}
	PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": probing %04x:%04x, %s=%d\n",
		pci != NULL ? pci->configRead16(kIOPCIConfigVendorID) : 0,
		pci != NULL ? pci->configRead16(kIOPCIConfigDeviceID) : 0, PDDRM_GATE_BOOTARG, on);
	if (on == 0) {
		PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": not attaching, %s=%d\n", PDDRM_GATE_BOOTARG, on);
		if (pci != NULL)
			pci->setProperty("PDDRMStatus", "probe declined by the boot-arg " PDDRM_GATE_BOOTARG);
		return NULL;
	}
#ifdef PDDRM_M370X_BRINGUP
	// Cape Verde is not part of the original TeraScale matching range.
	// This first bring-up is deliberately opt-in, and never writes PCI BARs
	// to determine their size. Preserve the existing display fallback.
	if (pci != NULL && pci->configRead16(kIOPCIConfigVendorID) == 0x1002 &&
	    pci->configRead16(kIOPCIConfigDeviceID) == 0x6821) {
		int enabled = 0, delay = 0, targetDelay = 0, lockProbe = 0, sysinitProbe = 0;
		PE_parse_boot_argn("pdm370x", &enabled, sizeof(enabled));
		PE_parse_boot_argn("pddrm_delay", &delay, sizeof(delay));
		PE_parse_boot_argn("pdm370x_delay", &targetDelay, sizeof(targetDelay));
		PE_parse_boot_argn("pdm370x_lock_probe", &lockProbe, sizeof(lockProbe));
		PE_parse_boot_argn("pdm370x_sysinit_probe", &sysinitProbe, sizeof(sysinitProbe));
		int pciProbe = 0;
		PE_parse_boot_argn("pdm370x_pci_probe", &pciProbe, sizeof(pciProbe));
		int hwTrace = 0;
		PE_parse_boot_argn("pdm370x_hw_trace", &hwTrace, sizeof(hwTrace));
		const uint16_t subvendor = pci->configRead16((UInt8)0x2c);
		const uint16_t subdevice = pci->configRead16((UInt8)0x2e);
		IODeviceMemory *vram = pci->getDeviceMemoryWithRegister(kIOPCIConfigBaseAddress0);
		IODeviceMemory *mmio = pci->getDeviceMemoryWithRegister(kIOPCIConfigBaseAddress2);
		const uint64_t vramLen = vram != NULL ? vram->getLength() : 0;
		const uint64_t mmioLen = mmio != NULL ? mmio->getLength() : 0;
		const uint32_t bar0 = pci->configRead32(kIOPCIConfigBaseAddress0);
		const uint32_t bar2 = pci->configRead32(kIOPCIConfigBaseAddress2);
		const char *why = pd_m370x_preflight(subvendor, subdevice, enabled, delay, targetDelay,
		    bar0, bar2, vramLen, mmioLen);
		if (why == NULL && ((lockProbe != 0 && lockProbe != 1) ||
		    (sysinitProbe != 0 && sysinitProbe != 1) ||
		    (pciProbe != 0 && pciProbe != 1) ||
		    (hwTrace != 0 && hwTrace != 1) ||
		    (lockProbe + sysinitProbe + pciProbe + hwTrace > 1) ||
		    ((lockProbe == 1 || sysinitProbe == 1 || pciProbe == 1 || hwTrace == 1) && targetDelay == 0)))
			why = "M370X: select one diagnostic probe with a nonzero target delay";
		PDDRM_LOG("PDDRMradeon: M370X %04x:%04x BAR0 len 0x%llx BAR2 len 0x%llx: %s\n",
		    subvendor, subdevice, (unsigned long long)vramLen,
		    (unsigned long long)mmioLen, why == NULL ? "preflight passed" : why);
		if (why != NULL) {
			pci->setProperty("PDDRMStatus", why);
			return NULL;
		}
	}
#endif
	return IOService::probe(provider, score);
}
#endif

#ifdef PDDRM_INTEL_STOLEN
extern "C" void pd_i915_set_stolen(uint64_t base, uint64_t size);

// the gpu's stolen memory as the bios set it up, i915 reads it from the resource it gets
static void
pd_intel_stolen(IOPCIDevice *pci)
{
	uint64_t base = pci->configRead32(0x5c) & 0xfff00000u, size;
	uint16_t ggc = pci->configRead16(0x50);
	uint32_t gms;

	// gen11 and later keep the base in the 64 bit bdsm
	if (base == 0)
		base = ((uint64_t)pci->configRead32(0xc4) << 32) | (pci->configRead32(0xc0) & 0xfff00000u);
	// gen6 and gen7 (device ids below 0x1000): gms in ggc bits 7:3, 32 MB units.
	// gen8 and later: bits 15:8, 32 MB units below 0xf0 and 4 MB units from there
	if (pci->configRead16(kIOPCIConfigDeviceID) < 0x1000) {
		gms = (ggc >> 3) & 0x1f;
		size = (uint64_t)gms << 25;
	} else {
		gms = (ggc >> 8) & 0xff;
		size = gms < 0xf0 ? (uint64_t)gms << 25 : (uint64_t)(gms - 0xf0 + 1) << 22;
	}
	// a passed-through igd in a vm (qemu's upt mode) has no stolen memory behind it,
	// i915 then runs without stolen objects
	if (base == 0)
		size = 0;
	PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": stolen memory 0x%llx size 0x%llx (gms 0x%x)\n",
		base, size, gms);
	pd_i915_set_stolen(base, size);
}
#endif

bool
PDFBSD_CLASS::start(IOService *provider)
{
	if (!IOService::start(provider))
		return false;
	fPCI = OSDynamicCast(IOPCIDevice, provider);
	if (fPCI == NULL)
		return false;
	fPCI->retain();
#ifdef PDDRM_M370X_BRINGUP
	int targetDelay = 0;
	if (pd_m370x_target(fPCI->configRead16(kIOPCIConfigVendorID),
	    fPCI->configRead16(kIOPCIConfigDeviceID), fPCI->configRead16((UInt8)0x2c),
	    fPCI->configRead16((UInt8)0x2e))) {
		PE_parse_boot_argn("pdm370x_delay", &targetDelay, sizeof(targetDelay));
		if (!pd_m370x_delay_valid(targetDelay)) {
			OSSafeReleaseNULL(fPCI);
			return false;
		}
		if (targetDelay != 0) {
			fM370XAttachLock = IOLockAlloc();
			if (fM370XAttachLock == NULL) {
				fPCI->setProperty("PDDRMStatus", "M370X delayed attach lock allocation failed");
				OSSafeReleaseNULL(fPCI);
				return false;
			}
		}
	}
#endif

	// on the power plane, so the system shutdown reaches systemWillShutdown
	static IOPMPowerState states[2] = {
		{ kIOPMPowerStateVersion1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ kIOPMPowerStateVersion1, kIOPMPowerOn, kIOPMPowerOn, kIOPMPowerOn,
		  0, 0, 0, 0, 0, 0, 0, 0 },
	};
	PMinit();
	provider->joinPMtree(this);
	registerPowerDriver(this, states, 2);

	if (!fPCI->open(this)) {
		PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": cannot open the pci device\n");
		fPCI->setProperty("PDDRMStatus", "probe failed: the pci device is held by another driver");
		return false;
	}
#ifdef PDDRM_M370X_BRINGUP
	if (targetDelay != 0) {
		// No PCI decoding/bus mastering changes before the countdown.
		// Keep the provider acquired; fail closed if the worker cannot start.
		thread_t worker;
		fDelay = targetDelay;
		int trace = 0;
		PE_parse_boot_argn("pdm370x_trace", &trace, sizeof(trace));
		int lockProbe = 0, sysinitProbe = 0;
		PE_parse_boot_argn("pdm370x_lock_probe", &lockProbe, sizeof(lockProbe));
		PE_parse_boot_argn("pdm370x_sysinit_probe", &sysinitProbe, sizeof(sysinitProbe));
		fM370XLockProbe = lockProbe == 1;
		fM370XSysinitProbe = sysinitProbe == 1;
		fM370XTrace = trace == 1 || fM370XLockProbe || fM370XSysinitProbe;
		fPCI->setProperty("PDDRMStatus", "attach delayed by pddrm_delay");
		PDDRM_LOG("M370X: diagnostic countdown %d seconds, no PCI enable writes yet\n", targetDelay);
		retain();
		if (kernel_thread_start(&PDFBSD_CLASS::attachM370XLater, this, &worker) != KERN_SUCCESS) {
			release();
			fPCI->setProperty("PDDRMStatus", "M370X diagnostic worker start failed");
			fPCI->close(this);
			PMstop();
			OSSafeReleaseNULL(fPCI);
			return false;
		}
		thread_deallocate(worker);
		return true;
	}
#endif
	fPCI->setBusMasterEnable(true);
	fPCI->setMemoryEnable(true);
	fPCI->setIOEnable(true);

#ifdef PDDRM_AMD_PSP
	if (fPCI->configRead16(kIOPCIConfigVendorID) == 0x1002 && !pd_amd_psp_ready(fPCI)) {
		fPCI->setProperty("PDDRMStatus", "probe failed: the PSP does not answer");
		fPCI->close(this);
		return false;
	}
#endif

#ifdef PDDRM_INTEL_STOLEN
	if (fPCI->configRead16(kIOPCIConfigVendorID) == 0x8086)
		pd_intel_stolen(fPCI);
#endif

	// boot-arg pddrm_delay=N attaches the linux driver N seconds later, so networking and the log
	// saver are up before a gpu that can take the machine down
	int delay = 0;
	if (PE_parse_boot_argn("pddrm_delay", &delay, sizeof(delay)) && delay > 0) {
		thread_t thread;

		fDelay = delay;
		retain();
		// its own thread like a driver start, a thread call worker is meant for short callbacks
		if (kernel_thread_start(&PDFBSD_CLASS::attachLater, this, &thread) == KERN_SUCCESS) {
			PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": pddrm_delay=%d, attaching in %d s\n", delay, delay);
			fPCI->setProperty("PDDRMStatus", "attach delayed by pddrm_delay");
			thread_deallocate(thread);
			return true;
		}
		release();
	}
	return attachLinux();
}

void
PDFBSD_CLASS::attachLater(void *self, wait_result_t)
{
	PDFBSD_CLASS *dev = (PDFBSD_CLASS *)self;

	IOSleep((unsigned)dev->fDelay * 1000);
	if (!dev->attachLinux())
		PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": delayed attach failed\n");
	dev->release();
	thread_terminate(current_thread());
}

#ifdef PDDRM_M370X_BRINGUP
// Only the explicitly opted-in, exact Apple target's retained worker reaches
// these checkpoints. Sleep in thread context, never inside the shared Linux
// attach lock, so the existing log saver can persist each next-step marker.
void
PDFBSD_CLASS::m370xCheckpoint(const char *stage)
{
	if (!fM370XTrace)
		return;
	PDDRM_LOG("M370X TRACE: %s\n", stage);
	IOSleep(3000);
}

// The XNU shutdown flag is set before root unmount and before the
// late per-driver systemWillShutdown callback.
bool
PDFBSD_CLASS::m370xMayAttach(void)
{
	return !fM370XCancelled && fPCI != NULL && !isInactive() &&
	    get_system_inshutdown() == 0;
}

void
PDFBSD_CLASS::m370xCancelUnattached(void)
{
	fM370XCancelled = true;
	PDDRM_LOG("M370X TRACE: Z1 cancelled delayed attach before hardware callback (shutdown or stop)\n");
	if (fPCI != NULL) {
		fPCI->setProperty("PDDRMStatus", "M370X delayed attach cancelled before hardware callback");
		if (fPCI->isOpen(this))
			fPCI->close(this);
	}
}

void
PDFBSD_CLASS::attachM370XLater(void *self, wait_result_t)
{
	PDFBSD_CLASS *dev = (PDFBSD_CLASS *)self;
	IOSleep((unsigned)dev->fDelay * 1000);

	// Serialize the attach with stop/shutdown. In particular, a stop while
	// the worker is sleeping cancels the attach before it can touch PCI.
	IOLockLock(dev->fM370XAttachLock);
	if (dev->m370xMayAttach()) {
		dev->fPCI->setProperty("PDDRMStatus", "M370X diagnostic attach in progress");
		PDDRM_LOG("M370X: countdown complete, enabling PCI and entering attach\n");
		dev->m370xCheckpoint("01 before PCI bus mastering");
		if (!dev->m370xMayAttach())
			goto cancelled;
		dev->fPCI->setBusMasterEnable(true);
		dev->m370xCheckpoint("02 bus mastering returned; before memory enable");
		if (!dev->m370xMayAttach())
			goto cancelled;
		dev->fPCI->setMemoryEnable(true);
		dev->m370xCheckpoint("03 memory enable returned; before I/O enable");
		if (!dev->m370xMayAttach())
			goto cancelled;
		dev->fPCI->setIOEnable(true);
		dev->m370xCheckpoint("04 I/O enable returned; before Linux compatibility init");
		if (!dev->m370xMayAttach())
			goto cancelled;
		if (dev->fM370XLockProbe) {
			dev->m370xProbeSharedAttachLock();
		} else if (dev->fM370XSysinitProbe) {
			dev->m370xProbeSysinit();
		} else {
			if (!dev->attachLinux())
				PDDRM_LOG("M370X: diagnostic delayed attach failed\n");
			dev->m370xCheckpoint("08 attachLinux returned");
		}
	} else {
cancelled:
		dev->m370xCancelUnattached();
	}
	IOLockUnlock(dev->fM370XAttachLock);
	dev->release();
	thread_terminate(current_thread());
}

// Probe the same serialization path after the same PCI-enable sequence, but
// deliberately never run the Linux device attach. Keep the existing GOP
// fallback and release PCI ownership after the balanced lock operation.
void
PDFBSD_CLASS::m370xProbeSharedAttachLock(void)
{
	fDevice = NULL;
	pdos_xnu_init();
	m370xCheckpoint("P1 compatibility init returned; before driver record");
	if (!m370xMayAttach()) { m370xCancelUnattached(); return; }
	struct pd_fbsd_driver *record = pd_fbsd_driver_record();
	m370xCheckpoint("P2 driver record returned; before shared driver enter");
	if (!m370xMayAttach()) { m370xCancelUnattached(); return; }
	pd_fbsd_driver_enter(record);
	if (!m370xMayAttach()) { pd_fbsd_driver_leave(); m370xCancelUnattached(); return; }
	PDDRM_LOG("M370X TRACE: P3 shared driver entered\n");
	pd_fbsd_driver_leave();
	m370xCheckpoint("P4 shared driver left; no Linux PCI attach attempted");
	fPCI->setProperty("PDDRMStatus", "M370X lock probe complete, PCI attach not attempted");
	fPCI->close(this);
	m370xCheckpoint("P5 PCI provider closed; GOP fallback retained");
}

// SYSINIT registers the Linux driver and its prerequisites. The Radeon glue
 // hook detects this explicit diagnostic context and returns before actual
 // LinuxKPI PCI probe. Use the original shared API and balance the lock,
 // with no BootKC or ABI changes.
void
PDFBSD_CLASS::m370xProbeSysinit(void)
{
	fDevice = NULL;
	pdos_xnu_init();
	m370xCheckpoint("S1 compatibility init returned; before driver record");
	if (!m370xMayAttach()) { m370xCancelUnattached(); return; }
	struct pd_fbsd_driver *record = pd_fbsd_driver_record();
	m370xCheckpoint("S2 record returned; before shared driver enter");
	if (!m370xMayAttach()) { m370xCancelUnattached(); return; }
	pd_fbsd_driver_enter(record);
	pd_m370x_set_sysinit_probe(1);
	// The layer uses a sleepable attach mutex; this diagnostic-only pause
	// lets the log saver persist the boundary. No spinlock is held here.
	PDDRM_LOG("M370X TRACE: S3 shared driver entered; before SYSINIT path\n");
	IOSleep(3000);
	if (!m370xMayAttach()) {
		pd_m370x_set_sysinit_probe(0);
		pd_fbsd_driver_leave();
		m370xCancelUnattached();
		return;
	}
	fDevice = pd_fbsd_attach_pci_device(fPCI);
	int reached = pd_m370x_sysinit_probe_reached();
	pd_m370x_set_sysinit_probe(0);
	pd_fbsd_driver_leave();
	if (fDevice != NULL) {
		// Unexpected: preserve ownership for the existing shutdown path,
		// do not publish a framebuffer or claim successful control.
		fPCI->setProperty("PDDRMStatus", "M370X SYSINIT probe returned unexpected device");
		m370xCheckpoint("S5 unexpected non-null device; inspect before further tests");
		return;
	}
	m370xCheckpoint(reached ? "S5 SYSINIT path returned; real PCI probe was skipped" :
	    "S5 SYSINIT path returned without reaching hardware hook");
	fPCI->setProperty("PDDRMStatus", reached ? "M370X SYSINIT probe complete, no PCI attach" :
	    "M370X SYSINIT probe did not reach hardware hook");
	fPCI->close(this);
	m370xCheckpoint("S6 PCI provider closed; GOP fallback retained");
}

void
PDFBSD_CLASS::free()
{
	if (fM370XAttachLock != NULL)
		IOLockFree(fM370XAttachLock);
	IOService::free();
}
#endif

bool
PDFBSD_CLASS::attachLinux(void)
{
	pdos_xnu_init();
#ifdef PDDRM_M370X_BRINGUP
	m370xCheckpoint("05 Linux compatibility init returned; before shared driver enter");
	if (fM370XAttachLock != NULL && !m370xMayAttach()) {
		m370xCancelUnattached();
		return false;
	}
#endif

	PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": attaching the linux driver\n");
	// one attach at a time across every driver on the shared layer
	pd_fbsd_driver_enter(pd_fbsd_driver_record());
#ifdef PDDRM_M370X_BRINGUP
	if (fM370XAttachLock != NULL && !m370xMayAttach()) {
		pd_fbsd_driver_leave();
		m370xCancelUnattached();
		return false;
	}
	if (fM370XTrace)
		PDDRM_LOG("M370X TRACE: 06 shared driver entered; calling PCI attach\n");
#endif
	fDevice = pd_fbsd_attach_pci_device(fPCI);
	pd_fbsd_driver_leave();
#ifdef PDDRM_M370X_BRINGUP
	m370xCheckpoint("07 PCI attach returned and shared driver left");
#endif
	if (fDevice == NULL) {
		PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": the linux driver did not attach\n");
		const char *last = pd_driver_last_error();
		bool bios = strnstr(last, "bios", 224) != NULL || strnstr(last, "BIOS", 224) != NULL;
		pd_drm_note_status(fPCI, bios ? "VBIOS read failed" : "probe failed");
		fPCI->close(this);
		return false;
	}
	PDDRM_LOG(PDDRM_STR(PDFBSD_CLASS) ": attached\n");
	fPCI->setProperty("PDDRMStatus", "attached, no display lit yet");
	registerService();
	return true;
}

// the linux driver's shutdown leaves the gpu firmware ready for the next boot
void
PDFBSD_CLASS::systemWillShutdown(IOOptionBits specifier)
{
#ifdef PDDRM_M370X_BRINGUP
	if (fM370XAttachLock != NULL) {
		IOLockLock(fM370XAttachLock);
		fM370XCancelled = true;
	}
#endif
	if (fDevice != NULL) {
		// the scanout buffer goes before the driver puts the gpu to rest
		if (pd_drm_fb != NULL)
			pd_drm_fb->release();
		IOLog(PDDRM_STR(PDFBSD_CLASS) ": shutting the gpu down\n");
		pd_fbsd_shutdown_device(fDevice);
		IOLog(PDDRM_STR(PDFBSD_CLASS) ": gpu shut down\n");
	}
#ifdef PDDRM_M370X_BRINGUP
	if (fM370XAttachLock != NULL)
		IOLockUnlock(fM370XAttachLock);
#endif
	IOService::systemWillShutdown(specifier);
}

void
PDFBSD_CLASS::stop(IOService *provider)
{
	// Detaching an attached GPU is not supported yet. Only cancel an
	// outstanding diagnostic countdown/serialize against its attach.
#ifdef PDDRM_M370X_BRINGUP
	if (fM370XAttachLock != NULL) {
		IOLockLock(fM370XAttachLock);
		fM370XCancelled = true;
	}
#endif
	if (fPCI != NULL) {
#ifdef PDDRM_M370X_BRINGUP
		if (fM370XAttachLock == NULL || fPCI->isOpen(this))
#endif
			fPCI->close(this);
		OSSafeReleaseNULL(fPCI);
	}
#ifdef PDDRM_M370X_BRINGUP
	if (fM370XAttachLock != NULL)
		IOLockUnlock(fM370XAttachLock);
#endif
	IOService::stop(provider);
}
