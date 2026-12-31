// SPDX-License-Identifier: MIT
// radeon registers its pci driver through linuxkpi at sysinit time

#include <sys/bus.h>

void pd_lkpi_init_hardware(void);
extern int (*pd_driver_vsnprintf)(char *, size_t, const char *, va_list);
int pd_drm_vsnprintf(char *, size_t, const char *, va_list);

HAIKU_FBSD_DRIVERS_GLUE(radeonkms);
HAIKU_DRIVER_REQUIREMENTS(FBSD_TASKQUEUES);
NO_HAIKU_FBSD_MII_DRIVER();
NO_HAIKU_REENABLE_INTERRUPTS();

// linuxkpi handlers run on haiku's interrupt thread, radeon uses one msi
int
HAIKU_CHECK_DISABLE_INTERRUPTS(device_t dev)
{
	return 1;
}

int printf(const char *, ...);
int pdos_bootarg_int(const char *name, int def);

// Only set by the exact M370X delayed diagnostic worker while the shared
// attach lock is held. Default registration and hardware path unchanged.
static int sM370XSysinitProbe;
static int sM370XSysinitReached;

void
pd_m370x_set_sysinit_probe(int enabled)
{
    sM370XSysinitProbe = enabled == 1;
    if (sM370XSysinitProbe)
        sM370XSysinitReached = 0;
}

int
pd_m370x_sysinit_probe_reached(void)
{
    return sM370XSysinitReached;
}

void
__haiku_init_hardware()
{
    // pd_fbsd_attach_pci_device reaches this hook only after pd_fbsd_init
    // returns zero. Do not start the real PCI driver during this test.
    if (sM370XSysinitProbe) {
        sM370XSysinitReached = 1;
        printf("M370X TRACE: S4 SYSINIT completed; returning before LinuxKPI PCI probe\n");
        return;
    }
	// boot-arg drm_debug=N sets drm's debug categories (0x2 driver, 0x4 kms) before radeon probes
	{
		extern unsigned long __drm_debug;

		__drm_debug = (unsigned long)pdos_bootarg_int("drm_debug", (int)__drm_debug);
	}
	// device_printf (dev_err, dev_info) learns %pV and the other linux %p forms
	pd_driver_vsnprintf = pd_drm_vsnprintf;
	// shows the aux KC got this far, matching comes after
	printf("PDDRMradeon: kext loaded, matching evergreen and northern islands radeons\n");
	pd_lkpi_init_hardware();
}

// no network interface comes out of this driver
void pdos_net_input(void *ifp_cookie, const void *frame, size_t len) { }
void pdos_net_input_chain(void *ifp_cookie, void *fbsd_mbuf) { }
void pdos_net_link(void *ifp_cookie, int up, uint64_t baudrate) { }
