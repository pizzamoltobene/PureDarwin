#include "PDUSBEndpointQuery.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <random>
#include <algorithm>
static std::vector<unsigned char> fixture(unsigned char attr,unsigned short packet,
    unsigned char cls=0,unsigned char proto=0, bool ss=false,unsigned char burst=0,
    unsigned char companionAttr=0,unsigned short intervalBytes=0) {
    std::vector<unsigned char> v={9,2,0,0,1,1,0,0x80,50,
      9,4,0,0,1,cls,0,proto,0,7,5,0x81,attr,(unsigned char)packet,(unsigned char)(packet>>8),1};
    if(ss)v.insert(v.end(),{6,48,burst,companionAttr,(unsigned char)intervalBytes,(unsigned char)(intervalBytes>>8)});
    v[2]=v.size()&255;v[3]=v.size()>>8;return v;
}
static PDEndpointResult conv(const std::vector<unsigned char>& v,unsigned char speed,PDEndpointV3* out){
    PDEndpointInfo info={};auto r=pdUSBFindEndpoint(v.data(),v.size(),0,0,1,1,&info);
    return r==PDEndpointOK?pdUSBEndpointV3(info,speed,out):r;
}
int main(){
    PDEndpointV3 v={};auto hs=fixture(0x15,0x1400);
    assert(conv(hs,2,&v)==PDEndpointOK&&v.transferType==1&&v.usageType==1&&v.syncType==1&&v.maxPacketSize==1024&&v.mult==2&&v.bytesPerInterval==3072);
    auto hi=fixture(3,0x0c00);assert(conv(hi,2,&v)==PDEndpointOK&&v.mult==1&&v.maxPacketSize==1024&&v.bytesPerInterval==0);
    auto ss=fixture(2,1024,0,0,true,7,4,0);assert(conv(ss,3,&v)==PDEndpointOK&&v.maxBurst==7&&v.maxStreams==4&&v.maxPacketSize==1024&&v.bytesPerInterval==0);
    auto si=fixture(0x19,1024,0,0,true,3,2,4096);assert(conv(si,3,&v)==PDEndpointOK&&v.maxBurst==3&&v.mult==2&&v.bytesPerInterval==4096&&v.usageType==1&&v.syncType==2);
    auto intr=fixture(0x13,64,0,0,true,2,0,192);assert(conv(intr,3,&v)==PDEndpointOK&&v.maxBurst==2&&v.bytesPerInterval==192&&v.usageType==1&&v.maxStreams==0);
    auto fs=fixture(3,64);assert(conv(fs,1,&v)==PDEndpointOK&&v.maxPacketSize==64&&v.maxBurst==0&&v.mult==0);
    const auto prev=v;
    assert(conv(fs,3,&v)==PDEndpointMalformed&&v.maxPacketSize==prev.maxPacketSize);
    assert(conv(fixture(1,0x1c00),2,&v)==PDEndpointMalformed);
    assert(conv(fixture(2,1024,0,0,true,16,0,0),3,&v)==PDEndpointMalformed);
    assert(conv(fixture(2,1024,0,0,true,1,17,0),3,&v)==PDEndpointMalformed);
    assert(conv(fixture(1,1024,0,0,true,1,3,0),3,&v)==PDEndpointMalformed);
    assert(conv(fixture(1,1024,0,0,true,1,0x80,0),3,&v)==PDEndpointUnsupported);
    assert(conv(fixture(2,1024,8,0x62,true,1,2,0),3,&v)==PDEndpointUnsupported);
    assert(conv(fs,4,&v)==PDEndpointUnsupported);
    ss[25]=5;assert(conv(ss,3,&v)==PDEndpointMalformed);
    std::mt19937 g(54321);
    for(int i=0;i<20000;i++){
        auto f=fixture(g()&255,g()&65535,0,0,true,g()&255,g()&255,g()&65535);
        pdUSBFindEndpoint(f.data(),f.size(),0,0,1,1,nullptr);
        conv(f,g()%5,&v);
    }
    std::puts("PASS V3 full/high/SuperSpeed descriptor data, base size, mult/streams/burst, invalid properties, 20000 randomized cases");
}
