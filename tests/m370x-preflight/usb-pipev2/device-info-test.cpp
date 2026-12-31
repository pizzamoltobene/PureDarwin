#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <map>
#include <string>
using UInt32=unsigned;using IOReturn=int;
enum{kIOReturnBadArgument=1,kIOReturnNotAttached=2,kIOReturnUnsupported=3,kIOReturnSuccess=0};
struct OSObject{virtual ~OSObject(){}};
struct OSNumber:OSObject{unsigned long long v;explicit OSNumber(unsigned long long x):v(x){} unsigned long long unsigned64BitValue(){return v;}};
struct OSString:OSObject{std::string v;explicit OSString(const char*x):v(x){}bool isEqualTo(const char*x){return v==x;}};
struct OSDictionary:OSObject{std::map<std::string,OSObject*>m;OSObject*getObject(const char*k){auto i=m.find(k);return i==m.end()?nullptr:i->second;}};
struct OSArray:OSObject{std::vector<OSObject*>v;unsigned getCount(){return v.size();}OSObject*getObject(unsigned i){return v.at(i);}};
#define OSDynamicCast(T,x) dynamic_cast<T*>(x)
#define kUSBDevicePropertyLocationID "locationID"
struct IOPlatformExpert{bool valid=true;bool getModelName(char* name,int n){if(!valid)return false;std::strncpy(name,"MacBookPro11,5",n);return true;}};
struct IOUSBHubPolicyMaker{int ret=0;unsigned calls=0;IOReturn GetPortInformation(unsigned port,UInt32*out){assert(port==3);++calls;*out=0x18;return ret;}};
struct Expansion{IOUSBHubPolicyMaker *_hubPolicyMaker=nullptr;unsigned _portNumber=0;};
struct IOUSBDevice{
 int *_controller=nullptr;Expansion *_expansionData=nullptr;std::map<std::string,OSObject*>props;IOPlatformExpert *platform=nullptr;
 OSObject*getProperty(const char*k){auto i=props.find(k);return i==props.end()?nullptr:i->second;}
 IOPlatformExpert*getPlatform(){return platform;}
 IOReturn GetDeviceInformation(UInt32*);bool DoLocationOverrideAndModelMatch();
};
#include "device-info-methods.inc"
int main(){
 IOUSBDevice d;Expansion exp;IOUSBHubPolicyMaker hub;IOPlatformExpert platform;int ctl=1;unsigned flags=77;
 assert(d.GetDeviceInformation(nullptr)==1);assert(d.GetDeviceInformation(&flags)==2&&flags==77);
 d._controller=&ctl;d._expansionData=&exp;assert(d.GetDeviceInformation(&flags)==3&&flags==77);
 exp._hubPolicyMaker=&hub;exp._portNumber=3;assert(d.GetDeviceInformation(&flags)==0&&flags==0x18);
 hub.ret=91;flags=99;assert(d.GetDeviceInformation(&flags)==91&&flags==99);
 assert(d.DoLocationOverrideAndModelMatch());
 OSArray list;d.props["OverrideIfAtLocationID"]=&list;assert(!d.DoLocationOverrideAndModelMatch());
 OSNumber actual(0x12340000),other(0x12350000);OSString model("MacBookPro11,5"),wrong("MacBookPro11,4");d.platform=&platform;d.props["locationID"]=&actual;d.props["MacModel"]=&model;list.v={&other};assert(!d.DoLocationOverrideAndModelMatch());
 list.v={&actual};assert(d.DoLocationOverrideAndModelMatch());d.props["MacModel"]=&wrong;assert(!d.DoLocationOverrideAndModelMatch());
 OSDictionary dict;dict.m["locationID"]=&actual;dict.m["MacModel"]=&model;list.v={&dict};assert(d.DoLocationOverrideAndModelMatch());
 dict.m["locationID"]=&other;assert(!d.DoLocationOverrideAndModelMatch());
 dict.m["locationID"]=&actual;platform.valid=false;assert(!d.DoLocationOverrideAndModelMatch());
 puts("PASS device information delegates actual hub status and preserves output on failure; strict no-override/exact location/model policy");
}
