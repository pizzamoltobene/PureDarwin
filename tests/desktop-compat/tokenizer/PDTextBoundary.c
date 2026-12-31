// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#include "PDTextBoundary.h"
#include <limits.h>
#include <unicode/ubrk.h>
#include <unicode/uchar.h>
#include <unicode/utf16.h>

static int valid_utf16(const uint16_t *s, size_t n) {
    for (size_t i=0; i<n; ++i) {
        if (U16_IS_LEAD(s[i])) {
            if (++i == n || !U16_IS_TRAIL(s[i])) return 0;
        } else if (U16_IS_TRAIL(s[i])) return 0;
    }
    return 1;
}

static unsigned attributes(const UChar *s, int32_t start, int32_t end) {
    unsigned f=0;
    for (int32_t i=start; i<end;) {
        UChar32 cp;
        U16_NEXT(s,i,end,cp);
        int8_t type=u_charType(cp);
        if (u_isdigit(cp)) f|=PD_NUMERIC;
        if (type==U_MATH_SYMBOL || type==U_CURRENCY_SYMBOL ||
            type==U_MODIFIER_SYMBOL || type==U_OTHER_SYMBOL) f|=PD_SYMBOLIC;
        if (u_hasBinaryProperty(cp,UCHAR_EXTENDED_PICTOGRAPHIC) ||
            u_hasBinaryProperty(cp,UCHAR_EMOJI_PRESENTATION) || cp==0x20e3)
            f|=PD_EMOJI;
    }
    return f;
}

static int emit(const UChar *s, int32_t a, int32_t b, size_t start, size_t end,
                PDTokenCallback fn, void *ctx, unsigned flags) {
    if (b<=a || (size_t)b<=start || (size_t)a>=end) return 0;
    return fn((size_t)a,(size_t)(b-a),flags|attributes(s,a,b),ctx);
}

static int separator(UChar c) {
    return c=='\n' || c=='\r' || c==0x85 || c==0x2028 || c==0x2029;
}

int pd_enumerate_tokens(const uint16_t *text, size_t text_length, PDTextUnit unit,
                        size_t start, size_t length, const char *locale,
                        PDTokenCallback callback, void *ctx) {
    if (!callback || (text_length && !text) || text_length>INT32_MAX ||
        start>text_length || length>text_length-start || unit<PD_WORD ||
        unit>PD_DOCUMENT || !valid_utf16(text,text_length)) return PD_INVALID;
    if (!length) return PD_OK;
    const UChar *s=(const UChar *)text;
    const size_t end=start+length;
    int32_t n=(int32_t)text_length;
    if (unit==PD_DOCUMENT) {
        emit(s,0,n,start,end,callback,ctx,0);
        return PD_OK;
    }
    if (unit==PD_PARAGRAPH) {
        int32_t a=0;
        for (int32_t i=0;i<n;++i) {
            if (!separator(s[i])) continue;
            if (emit(s,a,i,start,end,callback,ctx,0)) return PD_OK;
            if (s[i]=='\r' && i+1<n && s[i+1]=='\n') ++i;
            a=i+1;
        }
        emit(s,a,n,start,end,callback,ctx,0);
        return PD_OK;
    }
    UErrorCode error=U_ZERO_ERROR;
    UBreakIterator *it=ubrk_open(unit==PD_WORD?UBRK_WORD:UBRK_SENTENCE,
                                locale,s,n,&error);
    if (U_FAILURE(error) || !it) {
        if (it) ubrk_close(it);
        return PD_ICU_FAILURE;
    }
    int32_t a=ubrk_first(it);
    for (int32_t b=ubrk_next(it);b!=UBRK_DONE;a=b,b=ubrk_next(it)) {
        if (a<0 || b<=a || b>n) { ubrk_close(it); return PD_ICU_FAILURE; }
        unsigned f=attributes(s,a,b);
        int32_t status=ubrk_getRuleStatus(it);
        if (unit==PD_WORD && status>=UBRK_WORD_NONE && status<UBRK_WORD_NONE_LIMIT &&
            !(f&(PD_SYMBOLIC|PD_EMOJI))) continue;
        if (emit(s,a,b,start,end,callback,ctx,f)) break;
    }
    ubrk_close(it);
    return PD_OK;
}
