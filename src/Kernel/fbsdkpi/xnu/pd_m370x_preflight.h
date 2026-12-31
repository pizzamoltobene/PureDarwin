// SPDX-License-Identifier: MIT
#ifndef PD_M370X_PREFLIGHT_H
#define PD_M370X_PREFLIGHT_H

#include <stdint.h>
#include "../../Extensions/IOGOPFramebuffer/pd_m370x_policy.h"

// A null return permits only this explicitly gated attach attempt.
// It does not certify GPU health or the runtime correctness of DRM/DMA.
static inline const char *
pd_m370x_preflight(uint16_t subvendor, uint16_t subdevice,
    int enabled, int delay, int target_delay, uint32_t bar0, uint32_t bar2,
    uint64_t vram_len, uint64_t mmio_len)
{
    if (subvendor != 0x106b || subdevice != 0x0149)
        return "M370X: unvalidated PCI subsystem";
    if (enabled != 1)
        return "M370X: experimental attach requires pdm370x=1";
    if (delay != 0 || !pd_m370x_delay_valid(target_delay))
        return "M370X: use pdm370x_delay=30..120 (or zero); generic delay not supported";
    // Both windows must be memory BARs. Reject absent descriptors rather
    // than let the compatibility layer probe them by changing decoding.
    if (bar0 == UINT32_MAX || (bar0 & 1u) || vram_len == 0)
        return "M370X: invalid/missing VRAM BAR0";
    if (bar2 == UINT32_MAX || (bar2 & 1u) || mmio_len == 0)
        return "M370X: invalid/missing register BAR2";
    return 0;
}
#endif
