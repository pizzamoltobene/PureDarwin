#include <cassert>
#include <cstdio>
using UInt8=unsigned char;using USBStatus=unsigned short;using IOReturn=int;
enum {kIOReturnSuccess=0,kIOReturnBadArgument=1,kIOReturnNotAttached=2,kIOReturnUnderrun=3,
 kUSBIn=1,kUSBStandard=0,kUSBInterface=1,kUSBRqGetStatus=0};
#define USBmakebmRequestType(d,t,r) (((d)<<7)|((t)<<5)|(r))
struct IOUSBDevRequest {UInt8 bmRequestType,bRequest;unsigned short wValue,wIndex,wLength;void *pData;unsigned wLenDone;};
struct Device {
 int result=0;unsigned actual=2;int n=0;
 IOReturn DeviceRequest(IOUSBDevRequest *r) {
   ++n; assert(r->bmRequestType==0x81&&r->bRequest==0&&r->wValue==0&&r->wIndex==7&&r->wLength==2&&r->wLenDone==0);
   static_cast<UInt8*>(r->pData)[0]=0x34;static_cast<UInt8*>(r->pData)[1]=0x12;r->wLenDone=actual;return result;
 }
};
struct IOUSBInterface {Device *_device=nullptr;unsigned _bInterfaceNumber=7;IOReturn GetInterfaceStatus(USBStatus *status);};
#include "status-method.inc"
int main() {
 IOUSBInterface i;Device d;USBStatus s=0xaaaa;
 assert(i.GetInterfaceStatus(nullptr)==kIOReturnBadArgument);
 assert(i.GetInterfaceStatus(&s)==kIOReturnNotAttached&&s==0xaaaa);
 i._device=&d;
 assert(i.GetInterfaceStatus(&s)==0&&s==0x1234);
 d.result=99;s=0xbbbb;assert(i.GetInterfaceStatus(&s)==99&&s==0xbbbb);
 d.result=0;d.actual=1;assert(i.GetInterfaceStatus(&s)==kIOReturnUnderrun&&s==0xbbbb);
 d.actual=3;assert(i.GetInterfaceStatus(&s)==kIOReturnUnderrun&&s==0xbbbb);
 assert(d.n==4);std::puts("PASS exact GET_STATUS implementation: request encoding, endian, null/detached, error and short/oversized transfer");
}
