// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#ifndef PD_TEXT_BOUNDARY_H
#define PD_TEXT_BOUNDARY_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { PD_WORD, PD_SENTENCE, PD_PARAGRAPH, PD_DOCUMENT } PDTextUnit;
enum { PD_NUMERIC = 1, PD_SYMBOLIC = 2, PD_EMOJI = 4 };
enum { PD_OK = 0, PD_INVALID = -1, PD_ICU_FAILURE = -2 };
// Internal flags, not a claim about the numeric ABI of Apple's framework.
// Ranges are UTF-16, include the complete token if it intersects [start,end).
// A nonzero callback return stops enumeration successfully.
typedef int (*PDTokenCallback)(size_t start, size_t length, unsigned flags, void *ctx);
int pd_enumerate_tokens(const uint16_t *text, size_t text_length, PDTextUnit unit,
                        size_t start, size_t length, const char *locale,
                        PDTokenCallback callback, void *ctx);
#ifdef __cplusplus
}
#endif
#endif
