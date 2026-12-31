// SPDX-License-Identifier: MIT
#ifndef PD_M370X_ROUTING_POLICY_H
#define PD_M370X_ROUTING_POLICY_H
#include <stdint.h>
#include <stdbool.h>

// Only the measured MacBookPro11,5 Apple subsystem is reserved for Radeon.
// Do not change matching or GOP handoff for other AMD devices.
static inline bool
pd_m370x_target(uint16_t vendor, uint16_t device,
    uint16_t subvendor, uint16_t subdevice)
{
    return vendor == 0x1002 && device == 0x6821 &&
        subvendor == 0x106b && subdevice == 0x0149;
}

static inline bool
pd_m370x_wait_for_radeon(int enabled, int radeon, int only, int delay)
{
    return enabled == 1 && radeon != 0 && delay == 0 &&
        (only == 0 || (uint16_t)only == 0x6821);
}
#endif
