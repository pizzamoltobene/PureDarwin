#include <cassert>
#include <cstdio>
using USBDeviceAddress=unsigned short; using UInt32=unsigned; using IOReturn=int;
enum {kIOReturnSuccess=0,kIOReturnUnsupported=1,kIOReturnNotPermitted=2,
 kUSBPowerDuringSleep=0,kUSBPowerDuringWake=1,kUSBPowerDuringWakeRevocable=6,kUSBPowerDuringWakeUSB3=7};
int logs=0;void IOLog(const char*){++logs;}
struct Expansion {UInt32 _sleepPowerAllocated=0,_wakePowerAllocated=0,_wakeRevocablePowerAllocated=0,_wakeUSB3PowerAllocated=0;};
struct IOUSBDevice{
 USBDeviceAddress _address=0;unsigned _currentConfigValue=0;void *_pipeZero=nullptr;Expansion *_expansionData=nullptr;
 void SetAddress(USBDeviceAddress);
 UInt32 RequestExtraPower(UInt32,UInt32);
 UInt32 GetExtraPowerAllocated(UInt32);
 IOReturn ReturnExtraPower(UInt32,UInt32);
};
#include "device-methods.inc"
int main(){
 IOUSBDevice d;Expansion e;
 d.SetAddress(5);assert(d._address==5&&logs==0);
 d.SetAddress(128);assert(d._address==5&&logs==1);
 d._currentConfigValue=1;d.SetAddress(6);assert(d._address==5&&logs==2);
 d._currentConfigValue=0;d._pipeZero=&e;d.SetAddress(6);assert(d._address==5&&logs==3);
 d.SetAddress(5);assert(logs==3);
 d._pipeZero=nullptr;d.SetAddress(127);assert(d._address==127);
 for(unsigned k=0;k<10;k++){
  assert(d.RequestExtraPower(k,500)==0);
  assert(d.GetExtraPowerAllocated(k)==0);
  const bool valid=k==0||k==1||k==6||k==7;
  assert(d.ReturnExtraPower(k,1)==(valid?kIOReturnNotPermitted:kIOReturnUnsupported));
  assert(d.ReturnExtraPower(k,0)==(valid?kIOReturnSuccess:kIOReturnUnsupported));
 }
 d._expansionData=&e;e._sleepPowerAllocated=5;e._wakePowerAllocated=10;e._wakeRevocablePowerAllocated=15;e._wakeUSB3PowerAllocated=20;
 assert(d.GetExtraPowerAllocated(0)==5&&d.GetExtraPowerAllocated(1)==10&&d.GetExtraPowerAllocated(6)==15&&d.GetExtraPowerAllocated(7)==20);
 assert(d.RequestExtraPower(1,800)==0&&d.GetExtraPowerAllocated(1)==10);
 assert(d.ReturnExtraPower(1,10)==kIOReturnNotPermitted&&d.GetExtraPowerAllocated(1)==10);
 puts("PASS initial address assignment, rejection of invalid/live addresses, conservative power denial, allocation queries and invalid returns");
}
