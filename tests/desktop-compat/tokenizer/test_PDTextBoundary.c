// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#include "PDTextBoundary.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unicode/ustring.h>
struct range { size_t start,len; unsigned flags; };
struct found { struct range r[32]; size_t n; int stop; };
static int capture(size_t start,size_t n,unsigned flags,void *ctx) {
    struct found *f=ctx;
    assert(f->n<32);
    f->r[f->n++]=(struct range){start,n,flags};
    return f->stop;
}
static size_t utf16(const char *src, uint16_t *dst) {
    UErrorCode e=U_ZERO_ERROR;
    int32_t n;
    u_strFromUTF8((UChar *)dst,256,&n,src,-1,&e);
    assert(U_SUCCESS(e));
    return (size_t)n;
}
static struct found run(const char *s,PDTextUnit unit,const char *locale) {
    uint16_t text[256]; size_t n=utf16(s,text);
    struct found f={0};
    assert(pd_enumerate_tokens(text,n,unit,0,n,locale,capture,&f)==PD_OK);
    return f;
}
int main(void) {
    struct found f=run("Hello, world 123!",PD_WORD,"en");
    assert(f.n==3 && f.r[0].start==0 && f.r[0].len==5 && f.r[1].start==7 && f.r[1].len==5);
    assert(f.r[2].start==13 && f.r[2].len==3 && (f.r[2].flags&PD_NUMERIC));
    f=run("Привет мир",PD_WORD,"ru");
    assert(f.n==2 && f.r[0].len==6 && f.r[1].start==7 && f.r[1].len==3);
    f=run("你好世界",PD_WORD,"zh");
    assert(f.n>=1 && f.r[0].start==0 && f.r[f.n-1].start+f.r[f.n-1].len==4);
    f=run("a😀b",PD_WORD,"en");
    assert(f.n==3 && f.r[1].start==1 && f.r[1].len==2 && (f.r[1].flags&PD_EMOJI));
    f=run("one. Two!",PD_SENTENCE,"en");
    assert(f.n==2 && f.r[0].start==0 && f.r[1].start==5);
    f=run("a\r\nb\n\nc",PD_PARAGRAPH,"en");
    assert(f.n==3 && f.r[0].len==1 && f.r[1].start==3 && f.r[2].start==6);
    f=run("a\nb",PD_DOCUMENT,"en");
    assert(f.n==1 && f.r[0].len==3);
    uint16_t text[256]; size_t n=utf16("one two",text);
    f=(struct found){0};
    assert(pd_enumerate_tokens(text,n,PD_WORD,1,1,"en",capture,&f)==PD_OK);
    assert(f.n==1 && f.r[0].start==0 && f.r[0].len==3);
    f=(struct found){.stop=1};
    assert(pd_enumerate_tokens(text,n,PD_WORD,0,n,"en",capture,&f)==PD_OK && f.n==1);
    f=(struct found){0};
    assert(pd_enumerate_tokens(text,n,PD_WORD,n,0,"en",capture,&f)==PD_OK && !f.n);
    assert(pd_enumerate_tokens(text,n,PD_WORD,n,1,"en",capture,&f)==PD_INVALID);
    uint16_t bad[]={0xd800};
    assert(pd_enumerate_tokens(bad,1,PD_WORD,0,1,"en",capture,&f)==PD_INVALID);
    assert(pd_enumerate_tokens(NULL,0,PD_WORD,0,0,"en",capture,&f)==PD_OK);
    assert(pd_enumerate_tokens(NULL,2,PD_WORD,0,2,"en",capture,&f)==PD_INVALID);
    puts("PASS: UTF-16 word, Cyrillic, Chinese, emoji, numeric, sentence, paragraph, document, partial range, stop, bounds, malformed UTF-16 and empty/null inputs.");
}
