/* SPDX-License-Identifier: APSL-2.0
 * Bounded descriptor lookup for IOUSBInterface, independent of pipe state.
 */
#pragma once
#include <stddef.h>

enum PDEndpointResult { PDEndpointOK, PDEndpointNotFound, PDEndpointMalformed, PDEndpointUnsupported };
struct PDEndpointInfo {
    unsigned char transferType, interval;
    unsigned short maxPacketSize;
    unsigned char attributes, interfaceClass, interfaceProtocol;
    bool hasCompanion;
    unsigned char companionBurst, companionAttributes;
    unsigned short companionBytes;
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
    bool selected = false, found = false, previousMatched = false;
    unsigned char ifaceClass = 0, ifaceProtocol = 0;
    PDEndpointInfo candidate = {};
    const unsigned char wanted = endpoint | (direction ? 0x80 : 0);
    for (size_t off = data[0]; off < total;) {
        if (total - off < 2 || data[off] < 2 || data[off] > total - off)
            return PDEndpointMalformed;
        size_t n = data[off];
        unsigned char type = data[off + 1];
        bool matchedThis = false;
        if (type == 4) {
            if (n < 9) return PDEndpointMalformed;
            selected = data[off + 2] == iface && data[off + 3] == alt;
            ifaceClass = data[off + 5];
            ifaceProtocol = data[off + 7];
        } else if (type == 5) {
            if (n < 7) return PDEndpointMalformed;
            if (selected && data[off + 2] == wanted) {
                if (found) return PDEndpointMalformed;
                candidate.attributes = data[off + 3];
                candidate.interfaceClass = ifaceClass;
                candidate.interfaceProtocol = ifaceProtocol;
                candidate.transferType = data[off + 3] & 3;
                candidate.maxPacketSize = (unsigned short)data[off + 4] |
                                           ((unsigned short)data[off + 5] << 8);
                candidate.interval = data[off + 6];
                found = true;
                matchedThis = true;
            }
        } else if (type == 48 && previousMatched) {
            if (n < 6) return PDEndpointMalformed;
            candidate.hasCompanion = true;
            candidate.companionBurst = data[off + 2];
            candidate.companionAttributes = data[off + 3];
            candidate.companionBytes = (unsigned short)data[off + 4] |
                                       ((unsigned short)data[off + 5] << 8);
        }
        previousMatched = matchedThis;
        off += n;
    }
    if (!found) return PDEndpointNotFound;
    *out = candidate;
    return PDEndpointOK;
}

// Convert raw endpoint data to the documented V3 meanings. The caller only
// commits the result after validation. USB 3.1 extended companions and UAS
// pipe IDs are deliberately unsupported, never fabricated.
struct PDEndpointV3 {
    unsigned char transferType, usageType, syncType, interval;
    unsigned short maxPacketSize;
    unsigned char maxBurst, maxStreams, mult;
    unsigned short bytesPerInterval;
};
static inline PDEndpointResult
pdUSBEndpointV3(const PDEndpointInfo &info, unsigned char speed, PDEndpointV3 *out)
{
    if (!out || speed > 3) return PDEndpointUnsupported;
    if (info.interfaceClass == 8 && info.interfaceProtocol == 0x62 &&
        info.transferType == 2) return PDEndpointUnsupported;
    PDEndpointV3 v = {};
    v.transferType = info.transferType;
    v.interval = info.interval;
    v.maxPacketSize = info.maxPacketSize & 0x7ff;
    if (!v.maxPacketSize || (info.maxPacketSize & 0xe000))
        return PDEndpointMalformed;
    if (info.transferType == 1) v.syncType = (info.attributes >> 2) & 3;
    if (info.transferType == 1 || info.transferType == 3)
        v.usageType = (info.attributes >> 4) & 3;
    if (speed == 3) {
        if (!info.hasCompanion || info.companionBurst > 15 ||
            (info.maxPacketSize & 0x1800)) return PDEndpointMalformed;
        v.maxBurst = info.companionBurst;
        if (info.transferType == 2) {
            v.maxStreams = info.companionAttributes & 0x1f;
            if (v.maxStreams > 16 || (info.companionAttributes & 0xe0))
                return PDEndpointMalformed;
        } else if (info.transferType == 1) {
            if (info.companionAttributes & 0x80) return PDEndpointUnsupported;
            v.mult = info.companionAttributes & 3;
            if (v.mult == 3 || (info.companionAttributes & 0xfc))
                return PDEndpointMalformed;
        }
        if (info.transferType == 1 || info.transferType == 3)
            v.bytesPerInterval = info.companionBytes;
    } else if (speed == 2 && (info.transferType == 1 || info.transferType == 3)) {
        v.mult = (info.maxPacketSize >> 11) & 3;
        if (v.mult == 3) return PDEndpointMalformed;
        if (info.transferType == 1)
            v.bytesPerInterval = v.maxPacketSize * (v.mult + 1);
    } else if (info.maxPacketSize & 0x1800) {
        return PDEndpointMalformed;
    }
    *out = v;
    return PDEndpointOK;
}
