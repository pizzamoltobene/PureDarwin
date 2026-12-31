#include <assert.h>
#include "pd_radeon_scanout_bounds.h"
int main(void) {
    uint64_t o = 0, p = 0;
    assert(pd_radeon_scanout_bounds(0x1000,0x1000,4096,0x2000,64,64,&o,&p) && o==0 && p==0x2000);
    assert(pd_radeon_scanout_bounds(0x1800,0x1000,4096,0x2000,32,64,&o,&p) && o==2048 && p==0x2800);
    assert(!pd_radeon_scanout_bounds(0xfff,0x1000,4096,0x2000,64,64,&o,&p));
    assert(!pd_radeon_scanout_bounds(0x1801,0x1000,4096,0x2000,32,64,&o,&p));
    assert(!pd_radeon_scanout_bounds(UINT64_MAX,0,4096,0x2000,64,64,&o,&p));
    assert(!pd_radeon_scanout_bounds(1,0,4096,UINT64_MAX,1,1,&o,&p));
    assert(!pd_radeon_scanout_bounds(0,0,4096,UINT64_MAX,2,1,&o,&p));
    assert(!pd_radeon_scanout_bounds(0,0,4096,0,0,1,&o,&p));
    assert(!pd_radeon_scanout_bounds(0,0,4096,0,UINT32_MAX,UINT32_MAX,&o,&p));
    assert(pd_radeon_scanout_bounds(0,0,1,UINT64_MAX,1,1,&o,&p));
}
