#include "PDUSBDescriptorValidation.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <random>
#include <algorithm>
static void setTotal(std::vector<unsigned char>& v){v[2]=v.size()&255;v[3]=v.size()>>8;}
int main(){
    unsigned char device[18]={18,1};device[17]=1;
    assert(pdUSBValidDeviceDescriptor(device,18));
    for(size_t i=0;i<18;i++)assert(!pdUSBValidDeviceDescriptor(device,i));
    assert(!pdUSBValidDeviceDescriptor(device,19));
    device[17]=0;assert(!pdUSBValidDeviceDescriptor(device,18));
    device[17]=1;device[1]=2;assert(!pdUSBValidDeviceDescriptor(device,18));
    std::vector<unsigned char> v={9,2,0,0,1,1,0,0x80,50,9,4,0,0,1,0,0,0,0,7,5,0x81,3,8,0,10};
    setTotal(v);unsigned char first[9];std::copy(v.begin(),v.begin()+9,first);
    assert(pdUSBConfigTotal(first,9)==v.size());
    assert(pdUSBValidConfigBlob(v.data(),v.size(),first,9));
    for(size_t i=0;i<v.size();i++)assert(!pdUSBValidConfigBlob(v.data(),i,first,9));
    auto bad=v;bad[3]=1;assert(!pdUSBValidConfigBlob(bad.data(),bad.size(),first,9));
    bad=v;bad[5]=2;assert(!pdUSBValidConfigBlob(bad.data(),bad.size(),first,9));
    bad=v;bad[9]=0;assert(!pdUSBValidConfigBlob(bad.data(),bad.size(),first,9));
    bad=v;bad[18]=6;assert(!pdUSBValidConfigBlob(bad.data(),bad.size(),first,9));
    bad=v;bad.push_back(0);setTotal(bad);unsigned char next[9];std::copy(bad.begin(),bad.begin()+9,next);
    assert(!pdUSBValidConfigBlob(bad.data(),bad.size(),next,9));
    std::mt19937 g(911);
    for(int i=0;i<20000;i++){
      std::vector<unsigned char> f(g()%300);
      std::generate(f.begin(),f.end(),[&]{return g()&255;});
      if(f.size()>=9){f[0]=9;f[1]=2;setTotal(f);std::copy(f.begin(),f.begin()+9,next);}
      pdUSBValidConfigBlob(f.data(),f.size(),next,9);
    }
    std::puts("PASS exact descriptor request lengths, stable header, malformed/truncated descriptor validation and 20000 randomized cases");
}
