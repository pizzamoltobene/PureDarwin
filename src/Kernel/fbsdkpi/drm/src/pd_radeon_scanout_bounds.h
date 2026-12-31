// SPDX-License-Identifier: MIT
#ifndef PD_RADEON_SCANOUT_BOUNDS_H
#define PD_RADEON_SCANOUT_BOUNDS_H
#include <stdint.h>

// The GPU and CPU address spaces differ. Guard subtraction and both additions.
static inline int pd_radeon_scanout_bounds(uint64_t gpu, uint64_t vram_start,
    uint64_t visible, uint64_t aperture_base, uint32_t pitch, uint32_t height,
    uint64_t *offset, uint64_t *phys)
{
    const uint64_t bytes = (uint64_t)pitch * height;
    if (!bytes || gpu < vram_start)
        return 0;
    const uint64_t off = gpu - vram_start;
    if (off > visible || bytes > visible - off ||
        off > UINT64_MAX - aperture_base ||
        bytes - 1 > UINT64_MAX - (aperture_base + off))
        return 0;
    *offset = off;
    *phys = aperture_base + off;
    return 1;
}
#endif
