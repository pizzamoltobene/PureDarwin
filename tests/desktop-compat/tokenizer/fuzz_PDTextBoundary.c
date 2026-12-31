// SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
#include "PDTextBoundary.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
struct bounds { size_t n, start, end, last, count; };
static int check(size_t s,size_t n,unsigned flags,void *arg) {
    struct bounds *b=arg;
    assert(n && s>=b->last && s<=b->n && n<=b->n-s);
    assert(s<b->end && s+n>b->start && !(flags & ~7u));
    b->last=s+n; b->count++;
    return 0;
}
static uint32_t seed=0xac17b63du;
static uint32_t rng(void) { seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return seed; }
int main(void) {
    const uint16_t atoms[]={0x20,0x0d,0x0a,0x2029,'a','1','.',0x430,0x4e2d,0x20ac,0xd83d,0xde00,0xd800};
    uint16_t text[128];
    for (unsigned k=0;k<5000;++k) {
        size_t n=rng()%128;
        for(size_t i=0;i<n;++i) text[i]=atoms[rng()%(sizeof atoms/sizeof atoms[0])];
        size_t start=rng()%(n+1),len=rng()%(n-start+1);
        for(int u=0;u<=3;++u){
            struct bounds b={n,start,start+len,0,0};
            int rc=pd_enumerate_tokens(text,n,(PDTextUnit)u,start,len,"en",check,&b);
            assert(rc==PD_OK || rc==PD_INVALID);
            if (rc!=PD_OK || !len) assert(b.count==0);
        }
    }
    puts("PASS: 20,000 deterministic randomized range/UTF-16 cases.");
}
