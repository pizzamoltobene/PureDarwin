#include <cassert>
#include <cstdio>
using UInt8=unsigned char; using UInt16=unsigned short; using USBStatus=UInt16; using IOReturn=int;
enum {kIOReturnSuccess=0,kIOReturnBadArgument=1,kIOReturnNotAttached=2,kIOReturnUnsupported=3,kIOReturnOverrun=4,
 kUSBOut=0,kUSBStandard=0,kUSBInterface=1,kUSBRqSetFeature=3,kUSBFeatureFunctionSuspend=0,kUSBDeviceSpeedSuper=3,
 kUSBLowPowerSuspendStateBit=0,kUSBFunctionRemoteWakeEnableBit=1,kUSBFunctionRemoteWakeCapableBit=0,kUSBFunctionRemoteWakeupBit=1};
#define USBmakebmRequestType(d,t,r) (((d)<<7)|((t)<<5)|(r))
struct IOUSBDevRequest {UInt8 bmRequestType,bRequest;UInt16 wValue,wIndex,wLength;void *pData;unsigned wLenDone;};
struct Device {
 UInt8 speed=3; int result=0,calls=0; unsigned actual=0; UInt8 expect=0;
 UInt8 GetSpeed(){return speed;}
 IOReturn DeviceRequest(IOUSBDevRequest *r){
  ++calls;assert(r->bmRequestType==0x01&&r->bRequest==3&&r->wValue==0&&r->wIndex==(7|(expect<<8))&&r->wLength==0&&r->pData==nullptr&&r->wLenDone==0);
  r->wLenDone=actual;return result;
 }
};
struct IOUSBInterface{
 Device *_device=nullptr;UInt8 _bInterfaceNumber=7;USBStatus status=0;IOReturn statusResult=0;int statusCalls=0;
 IOReturn SetFunctionSuspendFeature(UInt8 options);
 IOReturn EnableRemoteWake(bool enable);
 IOReturn GetInterfaceStatus(USBStatus *s){++statusCalls;if(statusResult==0)*s=status;return statusResult;}
};
#include "control-methods.inc"
int main(){
 IOUSBInterface i;Device d;
 assert(i.SetFunctionSuspendFeature(0)==kIOReturnNotAttached);
 assert(i.EnableRemoteWake(true)==kIOReturnNotAttached);
 i._device=&d;
 d.speed=2; assert(i.SetFunctionSuspendFeature(0)==kIOReturnUnsupported);
 assert(i.EnableRemoteWake(false)==kIOReturnUnsupported&&i.statusCalls==0);
 d.speed=3;
 for(unsigned k=0;k<256;k++){d.expect=k;auto result=i.SetFunctionSuspendFeature(k);assert(result==(k<4?kIOReturnSuccess:kIOReturnBadArgument));}
 assert(d.calls==4);
 d.expect=0;d.result=77;assert(i.SetFunctionSuspendFeature(0)==77);
 d.result=0;d.actual=1;assert(i.SetFunctionSuspendFeature(0)==kIOReturnOverrun);d.actual=0;
 i.statusResult=88;assert(i.EnableRemoteWake(true)==88);
 i.statusResult=0;i.status=0;assert(i.EnableRemoteWake(true)==kIOReturnUnsupported);
 int before=d.calls;assert(i.EnableRemoteWake(false)==0&&d.calls==before);
 i.status=1;d.expect=2;assert(i.EnableRemoteWake(true)==0&&d.calls==before+1);
 i.status=3;before=d.calls;assert(i.EnableRemoteWake(true)==0&&d.calls==before);
 d.expect=0;assert(i.EnableRemoteWake(false)==0&&d.calls==before+1);
 std::puts("PASS all 256 option encodings, USB3 control request, unsupported speed, detached, transport/length errors, remote wake capability and idempotence");
}
