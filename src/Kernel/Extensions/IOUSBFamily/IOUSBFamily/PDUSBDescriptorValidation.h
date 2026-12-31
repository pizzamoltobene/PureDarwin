/* SPDX-License-Identifier: APSL-2.0 */
#pragma once
#include <stddef.h>

// USB standard device and configuration descriptor lengths are 18 and 9.
static inline bool pdUSBValidDeviceDescriptor(const unsigned char *p, size_t n)
{
    return p && n == 18 && p[0] == 18 && p[1] == 1 && p[17] != 0;
}
static inline size_t pdUSBConfigTotal(const unsigned char *p, size_t n)
{
    if (!p || n < 9 || p[0] < 9 || p[1] != 2) return 0;
    size_t total = (size_t)p[2] | ((size_t)p[3] << 8);
    return total >= p[0] ? total : 0;
}
static inline bool pdUSBValidConfigBlob(const unsigned char *p, size_t n,
                                       const unsigned char *first, size_t firstSize)
{
    if (firstSize != 9 || !p || !first || n < 9 ||
        pdUSBConfigTotal(p, n) != n || pdUSBConfigTotal(first, firstSize) != n)
        return false;
    for (size_t i = 0; i < firstSize; ++i)
        if (p[i] != first[i]) return false;
    for (size_t off = p[0]; off < n;) {
        if (n - off < 2 || p[off] < 2 || p[off] > n - off) return false;
        if ((p[off+1] == 4 && p[off] < 9) ||
            (p[off+1] == 5 && p[off] < 7) ||
            (p[off+1] == 48 && p[off] < 6)) return false;
        off += p[off];
    }
    return true;
}
