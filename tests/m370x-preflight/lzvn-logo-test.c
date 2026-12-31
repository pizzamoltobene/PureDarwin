#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "AppleLogo.h"
#include "AppleLogo2X.h"
size_t pd_lzvn_decode_logo(void *,size_t,const void *,size_t);
size_t apfsrw_lzvn_decode(void *,size_t,const void *,size_t);
static void check(const unsigned char *src,size_t s,size_t n,size_t colors) {
 unsigned char *out=malloc(n+1);
 assert(pd_lzvn_decode_logo(out,n,src,s)==n);
 unsigned char *ref=malloc(n);assert(apfsrw_lzvn_decode(ref,n,src,s)==n);assert(memcmp(out,ref,n)==0);free(ref);
 for(size_t i=0;i<n;i++) assert(out[i]<colors);
 for(size_t i=0;i<s;i++) assert(pd_lzvn_decode_logo(out,n,src,i)==0);
 assert(pd_lzvn_decode_logo(out,n-1,src,s)==0);
 assert(pd_lzvn_decode_logo(out,n+1,src,s)==0);
 unsigned char *extra=malloc(s+1); memcpy(extra,src,s);extra[s]=0;
 assert(pd_lzvn_decode_logo(out,n,extra,s+1)==0);
 free(out);free(extra);
}
#define CHECK(x,w,h) check(x##Packed,sizeof(x##Packed),(w)*(h),sizeof(x##Clut)/3)
int main(void) {
 CHECK(gAppleLogo,kAppleLogoWidth,kAppleLogoHeight);
 CHECK(gAppleLogoBlack,kAppleLogoWidth,kAppleLogoHeight);
 CHECK(gAppleLogo2X,kAppleLogo2XWidth,kAppleLogo2XHeight);
 CHECK(gAppleLogoBlack2X,kAppleLogo2XWidth,kAppleLogo2XHeight);
 assert(!pd_lzvn_decode_logo(NULL,1,"x",1));
 assert(!pd_lzvn_decode_logo((char[1]){0},1,NULL,1));
 uint32_t seed=123;unsigned char src[256],dst[256];
 for(unsigned i=0;i<20000;i++) {
   for(size_t j=0;j<sizeof src;j++){seed=seed*1664525u+1013904223u;src[j]=seed>>24;}
   size_t sn=(seed&255)+1,dn=((seed>>8)&255)+1;
   size_t r=pd_lzvn_decode_logo(dst,dn,src,sn);assert(!r||r==dn);
 }
 puts("PASS four actual logos, all truncated prefixes, wrong capacities, trailing bytes, NULL, 20000 malformed inputs");
}
