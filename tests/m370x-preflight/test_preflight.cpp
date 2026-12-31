#include <cassert>
#include <cstring>
#include "pd_m370x_preflight.h"
int main() {
    const uint16_t a = 0x106b, d = 0x0149;
    const uint32_t v = 0xc000000c, m = 0xb0000000;
    const uint64_t vs = 256ull<<20, ms = 256ull<<10;
    assert(!pd_m370x_preflight(a,d,1,0,0,v,m,vs,ms));
    assert(!pd_m370x_preflight(a,d,1,0,0,v,m,1ull<<32,ms));
    assert(pd_m370x_preflight(a,d,0,0,0,v,m,vs,ms));
    assert(pd_m370x_preflight(a,d,2,0,0,v,m,vs,ms));
    assert(pd_m370x_preflight(a,d,1,2,0,v,m,vs,ms));
    assert(pd_m370x_preflight(a,0x0148,1,0,0,v,m,vs,ms));
    assert(pd_m370x_preflight(0x1002,d,1,0,0,v,m,vs,ms));
    assert(pd_m370x_preflight(a,d,1,0,0,v,m,0,ms));
    assert(pd_m370x_preflight(a,d,1,0,0,v,m,vs,0));
    assert(pd_m370x_preflight(a,d,1,0,0,v|1,m,vs,ms));
    assert(pd_m370x_preflight(a,d,1,0,0,v,m|1,vs,ms));
    assert(pd_m370x_preflight(a,d,1,0,0,UINT32_MAX,m,vs,ms));
    assert(pd_m370x_preflight(a,d,1,0,0,v,UINT32_MAX,vs,ms));
}
