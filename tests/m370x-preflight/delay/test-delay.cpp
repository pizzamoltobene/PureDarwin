#include "pd_m370x_preflight.h"
#include <cassert>
#include <initializer_list>
#include <climits>
int main() {
  const int tested[]={INT_MIN,-1,0,1,29,30,45,60,120,121,INT_MAX};
  for (int t: tested)
    for (int enabled: {0,1,2,-1})
      for (int general: {0,1,30,-1}) {
        bool valid= t==0 || (t>=30 && t<=120);
        assert(pd_m370x_delay_valid(t)==valid);
        auto why=pd_m370x_preflight(0x106b,0x0149,enabled,general,t,0x80000000,0xb0c00000,0x10000000,0x40000);
        assert((why==nullptr)==(enabled==1 && general==0 && valid));
        for (int radeon: {0,1})
          for (int only: {0,0x6821,0x0d26})
            assert(pd_m370x_wait_for_radeon(enabled,radeon,only,general,t)==
                (enabled==1 && radeon!=0 && general==0 && valid && (only==0 || only==0x6821)));
      }
  assert(pd_m370x_target(0x1002,0x6821,0x106b,0x0149));
  assert(!pd_m370x_target(0x1002,0x6821,0x106b,0x0148));
  assert(!pd_m370x_target(0x8086,0x6821,0x106b,0x0149));
  assert(pd_m370x_preflight(0x106b,0x0149,1,0,45,0x80000001,0xb0c00000,0x10000000,0x40000));
  assert(pd_m370x_preflight(0x106b,0x0149,1,0,45,0x80000000,0xb0c00000,0x10000000,0));
}
