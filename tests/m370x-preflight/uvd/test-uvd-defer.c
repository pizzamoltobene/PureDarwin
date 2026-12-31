#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <limits.h>
static bool pd_m370x_defer_uvd(uint16_t vendor, uint16_t device,
    uint16_t subvendor, uint16_t subdevice, long opt)
{
	return opt == 1 && vendor == 0x1002 && device == 0x6821 &&
	    subvendor == 0x106b && subdevice == 0x0149;
}
int main(void) {
 const uint16_t vendors[]={0x1002,0x8086};
 const uint16_t devices[]={0x6821,0x6820};
 const uint16_t subvendors[]={0x106b,0x1002};
 const uint16_t subdevices[]={0x0149,0x0148};
 const long opts[]={LONG_MIN,-1,0,1,2,LONG_MAX};
 for (int a=0;a<2;a++) for (int b=0;b<2;b++)
 for (int c=0;c<2;c++) for (int d=0;d<2;d++)
 for (int e=0;e<6;e++)
  assert(pd_m370x_defer_uvd(vendors[a],devices[b],subvendors[c],subdevices[d],opts[e]) ==
    (a==0 && b==0 && c==0 && d==0 && e==3));
}
