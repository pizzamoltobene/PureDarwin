#include "PDUSBEndpointQuery.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <random>
#include <algorithm>
static void header(std::vector<unsigned char>& v) {
    v[2]=v.size()&255;v[3]=v.size()>>8;
}
int main() {
    std::vector<unsigned char> v={9,2,0,0,2,1,0,0x80,50,
      9,4,0,0,1,0,0,0,0,7,5,0x81,3,8,0,10,
      9,4,0,1,1,0,0,0,0,7,5,0x81,1,0x00,0x14,1,
      9,4,1,0,1,0,0,0,0,7,5,0x01,2,64,0,0};
    header(v);PDEndpointInfo e{};
    assert(pdUSBFindEndpoint(v.data(),v.size(),0,0,1,1,&e)==PDEndpointOK&&e.transferType==3&&e.maxPacketSize==8&&e.interval==10);
    assert(pdUSBFindEndpoint(v.data(),v.size(),0,1,1,1,&e)==PDEndpointOK&&e.transferType==1&&e.maxPacketSize==0x1400&&e.interval==1);
    assert(pdUSBFindEndpoint(v.data(),v.size(),1,0,1,0,&e)==PDEndpointOK&&e.transferType==2&&e.maxPacketSize==64);
    auto prev=e;assert(pdUSBFindEndpoint(v.data(),v.size(),0,0,1,0,&e)==PDEndpointNotFound);
    assert(e.maxPacketSize==prev.maxPacketSize&&e.transferType==prev.transferType&&e.interval==prev.interval);
    assert(pdUSBFindEndpoint(v.data(),v.size(),0,2,1,1,&e)==PDEndpointNotFound);
    assert(pdUSBFindEndpoint(v.data(),v.size(),0,0,16,1,&e)==PDEndpointMalformed);
    assert(pdUSBFindEndpoint(v.data(),v.size(),0,0,1,2,&e)==PDEndpointMalformed);
    assert(pdUSBFindEndpoint(nullptr,0,0,0,1,1,&e)==PDEndpointMalformed);
    assert(pdUSBFindEndpoint(v.data(),v.size(),0,0,1,1,nullptr)==PDEndpointMalformed);
    for(size_t n=0;n<v.size();n++)assert(pdUSBFindEndpoint(v.data(),n,0,0,1,1,&e)==PDEndpointMalformed);
    auto bad=v;bad[18]=0;assert(pdUSBFindEndpoint(bad.data(),bad.size(),0,0,1,1,&e)==PDEndpointMalformed);
    bad=v;bad[18]=6;assert(pdUSBFindEndpoint(bad.data(),bad.size(),0,0,1,1,&e)==PDEndpointMalformed);
    bad=v;bad.insert(bad.begin()+25,{7,5,0x81,3,8,0,10});header(bad);assert(pdUSBFindEndpoint(bad.data(),bad.size(),0,0,1,1,&e)==PDEndpointMalformed);
    std::mt19937 gen(123456);
    for(int i=0;i<20000;i++){
        std::vector<unsigned char> f(gen()%300);
        std::generate(f.begin(),f.end(),[&]{return gen()&255;});
        if(f.size()>=9){f[0]=9;f[1]=2;header(f);}
        pdUSBFindEndpoint(f.data(),f.size(),0,0,1,1,&e);
    }
    std::puts("PASS descriptor properties, alternate settings, direction, output preservation, malformed/truncated/duplicate descriptors, 20000 randomized inputs");
}
