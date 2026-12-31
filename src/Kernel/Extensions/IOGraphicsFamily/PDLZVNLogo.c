// SPDX-License-Identifier: MIT
// Decode the fixed raw LZVN boot-logo streams with the vendored BSD decoder.
// Keep decoder state private to avoid colliding with other kernel providers.
#define lzvn_decode pd_lzvn_decode_state
#include "lzvn_decode_base.c"
#undef lzvn_decode

size_t pd_lzvn_decode_logo(void *dst, size_t dst_size,
    const void *src, size_t src_size)
{
    if (!dst || !src || !dst_size || !src_size)
        return 0;
    lzvn_decoder_state state = {0};
    state.src = (const unsigned char *)src;
    state.src_end = state.src + src_size;
    state.dst = state.dst_begin = state.dst_current = (unsigned char *)dst;
    state.dst_end = state.dst + dst_size;
    pd_lzvn_decode_state(&state);
    if (!state.end_of_stream || state.src != state.src_end ||
        state.L || state.M || state.dst != state.dst_end)
        return 0;
    return dst_size;
}
