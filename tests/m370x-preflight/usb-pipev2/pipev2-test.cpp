#include <cassert>
#include <cstdio>
using UInt8=unsigned char;using UInt16=unsigned short;using UInt32=unsigned;using IOByteCount=unsigned long;using IOReturn=int;
struct IOMemoryDescriptor{};struct IOUSBCompletion{};
enum { kIOReturnSuccess=0,kIOReturnUnsupported=1 };
const UInt32 kUSBAllStreams=0xffffffffu;
struct IOUSBPipeV2{
 unsigned _configuredStreams=0,_maxBurst=7,_mult=2,_bytesPerInterval=3072;
 int r=0,w=0,a=0;
 IOReturn ReadWithoutStreams(IOMemoryDescriptor*,UInt32 nd,UInt32 ct,IOByteCount count,IOUSBCompletion*,IOByteCount *bytes){++r;assert(nd==50&&ct==70&&count==32);if(bytes)*bytes=11;return 99;}
 IOReturn WriteWithoutStreams(IOMemoryDescriptor*,UInt32 nd,UInt32 ct,IOByteCount count,IOUSBCompletion*){++w;assert(nd==50&&ct==70&&count==32);return 98;}
 IOReturn AbortWithoutStreams(){++a;return 97;}
 IOReturn Abort(UInt32); IOReturn Read(UInt32,IOMemoryDescriptor*,UInt32,UInt32,IOByteCount,IOUSBCompletion*,IOByteCount*); IOReturn Write(UInt32,IOMemoryDescriptor*,UInt32,UInt32,IOByteCount,IOUSBCompletion*);
 UInt32 SupportsStreams();IOReturn CreateStreams(UInt32);UInt32 GetConfiguredStreams();UInt8 GetMaxBurst();UInt8 GetMult();UInt16 GetBytesPerInterval();
};
#include "pipev2-methods.inc"
int main(){
 IOUSBPipeV2 p;IOMemoryDescriptor b;IOByteCount done=0;
 assert(p.Read(0,&b,50,70,32,nullptr,&done)==99&&p.r==1&&done==11);
 assert(p.Read(1,&b,50,70,32,nullptr,&done)==1&&p.r==1);
 assert(p.Write(0,&b,50,70,32,nullptr)==98&&p.w==1);
 assert(p.Write(5,&b,50,70,32,nullptr)==1&&p.w==1);
 assert(p.Abort(0)==97&&p.Abort(kUSBAllStreams)==97&&p.a==2);
 assert(p.Abort(2)==1&&p.a==2);
 assert(p.SupportsStreams()==0&&p.GetConfiguredStreams()==0&&p.CreateStreams(0)==0&&p.CreateStreams(1)==1);
 assert(p.GetMaxBurst()==7&&p.GetMult()==2&&p.GetBytesPerInterval()==3072);
 puts("PASS stream-zero read/write, abort-all forwarding, unsupported stream IDs, no fake allocations, actual descriptor fields");
}
