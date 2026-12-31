#!/usr/bin/env python3
"""Verify USB data and reserved/functional vtable bindings of two historical KCs."""
import argparse, struct, subprocess, re
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
for x in ('reference','candidate','old_usb','new_usb','composite','kernel'):
    p.add_argument(x,type=Path)
a=p.parse_args()
def parse(d):
    assert struct.unpack_from("<I",d,0)[0]==0xfeedfacf
    n=struct.unpack_from("<I",d,16)[0];pos=32;segments=[];entries={}
    for _ in range(n):
        cmd,size=struct.unpack_from("<II",d,pos)
        assert size>=8 and pos+size<=len(d)
        if cmd==0x19:
            vm,vs,off,fs=struct.unpack_from("<QQQQ",d,pos+24)
            segments.append((vm,off,fs))
        if cmd==0x80000035:
            vm,off,nm=struct.unpack_from("<QQI",d,pos+8)
            entries[d[pos+nm:pos+size].split(b"\0")[0].decode()]=vm
        pos+=size
    return segments,entries
def symbols(f):
    lines=subprocess.check_output(["nm","-gU",str(f)],text=True).splitlines()
    return {l.split()[-1]:int(l.split()[0],16) for l in lines if len(l.split())==3}
def slots(f):
    s=subprocess.check_output(["xcrun","llvm-objdump","--macho","--bind","--lazy-bind",str(f)],text=True)
    out={}
    for line in s.splitlines():
        m=re.search(r"\b(0x[0-9A-Fa-f]+)\s+pointer\s+0\s+flat-namespace\s+(\S+)",line)
        if m: out[m[2]]=int(m[1],16)
    return out
def read(d,segs,vm,width):
    m=[off+vm-start for start,off,fs in segs if start<=vm and vm+width<=start+fs]
    assert len(m)==1,(hex(vm),m)
    return int.from_bytes(d[m[0]:m[0]+width],"little")
ref,new=a.reference.read_bytes(),a.candidate.read_bytes()
sr,er=parse(ref);sn,en=parse(new)
base_old=er["org.puredarwin.iokit.IOUSBFamily"]
base_new=en["org.puredarwin.iokit.IOUSBFamily"]
oldsyms,newsyms=symbols(a.old_usb),symbols(a.new_usb)
panic=symbols(a.kernel)["_panic"]
oldslots=slots(a.old_usb)
count=0
for sym,slot in sorted(oldslots.items()):
    if "_RESERVEDIOUSBDevice" in sym or sym in ("__ZN11IOUSBDevice10SetAddressEt", "__ZN11IOUSBDevice16ReturnExtraPowerEjj", "__ZN11IOUSBDevice17RequestExtraPowerEjj", "__ZN11IOUSBDevice22GetExtraPowerAllocatedEj", "__ZN11IOUSBDevice8MakePipeEPK23IOUSBEndpointDescriptorP42IOUSBSuperSpeedEndpointCompanionDescriptorP14IOUSBInterface", "__ZN11IOUSBDevice20GetDeviceInformationEPj", "__ZN11IOUSBDevice28OpenOrCloseAllInterfacePipesEb", "__ZN11IOUSBDevice31DoLocationOverrideAndModelMatchEv"): table="__ZTV11IOUSBDevice"
    elif "_RESERVEDIOUSBInterface" in sym or sym in ("__ZN14IOUSBInterface18GetInterfaceStatusEPt", "__ZN14IOUSBInterface21GetEndpointPropertiesEhhhPhPtS0_", "__ZN14IOUSBInterface23GetEndpointPropertiesV3EP23IOUSBEndpointProperties", "__ZN14IOUSBInterface16EnableRemoteWakeEb", "__ZN14IOUSBInterface25SetFunctionSuspendFeatureEh", "__ZN14IOUSBInterface11ReopenPipesEv", "__ZN14IOUSBInterface11UnlinkPipesEv", "__ZN14IOUSBInterface15RecreateStreamsEv", "__ZN14IOUSBInterface15RememberStreamsEv"): table="__ZTV14IOUSBInterface"
    else: continue
    if sym not in newsyms:continue
    relative=slot-oldsyms[table]
    oldvalue=read(ref,sr,base_old+slot,8)
    newvalue=read(new,sn,base_new+newsyms[table]+relative,8)
    expected=base_new+newsyms[sym]
    assert oldvalue==panic and newvalue==expected,(sym,hex(oldvalue),hex(newvalue),hex(expected))
    print("PASS",sym,hex(relative),hex(oldvalue),"->",hex(newvalue))
    count+=1
assert count==30,count
gs="_gUSBStackDebugFlags"
comp="org.puredarwin.driver.IOUSBCompositeDriver"
s=slots(a.composite)[gs]
oldvalue=read(ref,sr,er[comp]+s,8)
newvalue=read(new,sn,en[comp]+s,8)
target=base_new+newsyms[gs]
assert oldvalue==panic and newvalue==target
assert read(new,sn,target,4)==0
print("PASS composite GOT",hex(oldvalue),"->",hex(newvalue),"data UInt32=0")
print("PASS 13 reserved and 17 functional or policy-bound vtable slots and one real shared trace flags datum")

meta=base_new+newsyms["__ZN11IOUSBPipeV29metaClassE"]
gmeta=base_new+newsyms["__ZN11IOUSBPipeV210gMetaClassE"]
superp=base_new+newsyms["__ZN11IOUSBPipeV210superClassE"]
baseg=base_new+newsyms["__ZN9IOUSBPipe10gMetaClassE"]
assert read(new,sn,meta,8)==gmeta and read(new,sn,superp,8)==baseg and gmeta!=baseg
print("PASS distinct PipeV2 metaclass and real superclass",hex(gmeta),hex(baseg))
