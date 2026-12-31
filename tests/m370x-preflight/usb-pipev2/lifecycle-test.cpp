#include <cassert>
#include <cstdio>
using IOReturn=int;
enum{kIOReturnSuccess=0,kIOReturnUnsupported=1,kUSBMaxPipes=32};
unsigned logs=0;void IOLog(const char*){++logs;}
struct IOUSBPipe {
 bool open=true;int aborts=0, closes=0, reopens=0,releases=0;
 int abortResult=0,closeResult=0,reopenResult=0;
 virtual ~IOUSBPipe(){}
 bool IsEndpointOpen(){return open;}
 IOReturn Abort(){++aborts;return abortResult;}
 IOReturn ClosePipe(){++closes;if(!closeResult)open=false;return closeResult;}
 IOReturn ReopenEndpoint(){if(open)return 0;++reopens;if(!reopenResult)open=true;return reopenResult;}
 void release(){++releases;}
};
struct IOUSBPipeV2:IOUSBPipe{unsigned streams=0;unsigned GetConfiguredStreams(){return streams;}};
#define OSDynamicCast(T,x) dynamic_cast<T*>(x)
struct IOUSBInterface {
 IOUSBPipe *_pipeList[kUSBMaxPipes]={};int creates=0,createResult=0;
 IOReturn CreatePipes(){++creates;return createResult;}
 IOReturn ClosePipesGated(bool);IOReturn ReopenPipesGated();
 IOReturn RememberStreams();IOReturn RecreateStreams();void UnlinkPipes();void ReopenPipes();void ClosePipes();
};
#include "lifecycle-methods.inc"
int main(){
 IOUSBInterface i;IOUSBPipe a;IOUSBPipeV2 b;
 i._pipeList[1]=&a;i._pipeList[3]=&b;
 i.UnlinkPipes();assert(!a.open&&!b.open&&a.closes==1&&b.closes==1&&a.aborts==1&&b.aborts==1&&a.releases==0&&i._pipeList[1]==&a);
 i.UnlinkPipes();assert(a.closes==1&&a.aborts==1);
 i.ReopenPipes();assert(a.open&&b.open&&a.reopens==1&&b.reopens==1&&i.creates==0);
 i.ReopenPipes();assert(a.reopens==1&&b.reopens==1);
 assert(i.RememberStreams()==0&&i.RecreateStreams()==0);
 b.streams=4;assert(i.RememberStreams()==1&&i.RecreateStreams()==1);b.streams=0;
 a.closeResult=23;assert(i.ClosePipesGated(true)==23&&a.open&&a.releases==0&&i._pipeList[1]==&a&&b.releases==1&&!i._pipeList[3]);
 a.closeResult=0;assert(i.ClosePipesGated(true)==0&&a.releases==1&&!i._pipeList[1]);
 i.createResult=44;assert(i.ReopenPipesGated()==44&&i.creates==1);
 IOUSBPipe c; c.abortResult=33;i._pipeList[5]=&c; assert(i.ClosePipesGated(false)==33&&!c.open&&c.releases==0); c.reopenResult=96;assert(i.ReopenPipesGated()==96&&!c.open);
 i.ClosePipes();assert(c.releases==1&&!i._pipeList[5]);
 puts("PASS unlink retains, reopen no duplicates, real close/release ordering, error propagation and unsupported stream restoration");
}
