/* SPDX-License-Identifier: APSL-2.0
 * Bounded descriptor lookup for IOUSBInterface, independent of pipe state.
 */
#pragma once
#include <stddef.h>

enum PDEndpointResult { PDEndpointOK, PDEndpointNotFound, PDEndpointMalformed };
struct PDEndpointInfo {
    unsigned char transferType, interval;
    unsigned short maxPacketSize;
};

static inline PDEndpointResult
pdUSBFindEndpoint(const unsigned char *data, size_t length,
                  unsigned char iface, unsigned char alt,
                  unsigned char endpoint, unsigned char direction,
                  PDEndpointInfo *out)
{
    if (!data || !out || length < 9 || data[0] < 9 || data[1] != 2 ||
        endpoint > 15 || direction > 1)
        return PDEndpointMalformed;
    size_t total = (size_t)data[2] | ((size_t)data[3] << 8);
    if (total > length || total < data[0])
        return PDEndpointMalformed;
    bool selected = false, found = false;
    PDEndpointInfo candidate = {};
    const unsigned char wanted = endpoint | (direction ? 0x80 : 0);
    for (size_t off = data[0]; off < total;) {
        if (total - off < 2 || data[off] < 2 || data[off] > total - off)
            return PDEndpointMalformed;
        size_t n = data[off];
        unsigned char type = data[off + 1];
        if (type == 4) {
            if (n < 9) return PDEndpointMalformed;
            selected = data[off + 2] == iface && data[off + 3] == alt;
        } else if (type == 5) {
            if (n < 7) return PDEndpointMalformed;
            if (selected && data[off + 2] == wanted) {
                if (found) return PDEndpointMalformed;
                candidate.transferType = data[off + 3] & 3;
                candidate.maxPacketSize = (unsigned short)data[off + 4] |
                                           ((unsigned short)data[off + 5] << 8);
                candidate.interval = data[off + 6];
                found = true;
            }
        }
        off += n;
    }
    if (!found) return PDEndpointNotFound;
    *out = candidate;
    return PDEndpointOK;
}
