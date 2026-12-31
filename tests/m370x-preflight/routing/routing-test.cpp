#include <initializer_list>

#include "pd_m370x_policy.h"
#include <cassert>
int main() {
    assert(pd_m370x_target(0x1002, 0x6821, 0x106b, 0x0149));
    assert(!pd_m370x_target(0x1002, 0x6821, 0x106b, 0x9999));
    assert(!pd_m370x_target(0x1002, 0x6821, 0x1234, 0x0149));
    assert(!pd_m370x_target(0x1002, 0x6820, 0x106b, 0x0149));
    assert(!pd_m370x_target(0x8086, 0x6821, 0x106b, 0x0149));
    for (int enabled : {0, 1, 2, -1})
        for (int radeon : {0, 1})
            for (int only : {0, 0x6821, 0x0d26})
                for (int delay : {0, 1, -1})
                    assert(pd_m370x_wait_for_radeon(enabled,radeon,only,delay,0) ==
                        (enabled==1 && radeon!=0 && delay==0 && (only==0 || only==0x6821)));
}
