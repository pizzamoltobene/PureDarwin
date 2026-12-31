"""Offline historical-input diagnostic only; never mounts, installs or activates."""
from pathlib import Path
import hashlib, subprocess, plistlib, re, collections
lab=Path(__file__).resolve().parent
old=Path.home()/'Developer/PureDarwin/WiFi-Driver/fast-native/kc-validation'
build=lab/'native-build/src/Kernel/Extensions'
bwfm=old.parent/'kext-build/src/Kernel/Extensions/PDFBSDbwfm/PDFBSDbwfm.kext'
boot=[old/x for x in (old/'original-boot.kc.paths').read_text().splitlines() if x]
boot += [old/'boot-kexts'/f'{x}.kext' for x in ('IOAudioFamily','RavynHDAudio','PDEventFD')]
aux=[old/x for x in (old/'original-aux.kc.paths').read_text().splitlines() if x]
gpus=[build/x/f'{x}.kext' for x in ('PDDRMamdgpu','PDDRMi915','PDDRMnouveau','PDDRMradeon','PDDRMvirtio')]
aux=aux[:1]+gpus+aux[1:]+[bwfm]
new=build/'PDFreeBSDKPI/PDFreeBSDKPI.kext'
codeless=sorted((old/'codeless').glob('*.kext'))
assert len(aux)==16 and all(p.exists() for p in boot+aux+[new]+codeless)
def entries(p):
    return re.findall(r'entry_id (\S+) \(offset',subprocess.check_output(['otool','-l',str(p)],text=True))
def get_id(p):
    path=p/'Contents/Info.plist'
    if not path.exists():path=p/'Info.plist'
    with path.open('rb') as f:return plistlib.load(f)['CFBundleIdentifier']
expected=entries(old/'combined-hardware-aux.kc')
assert expected==[get_id(p) for p in aux], (expected,[get_id(p) for p in aux])
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
name='graphics-fully-resolved'
if True:
    # Both use the rebuilt GPU modules, so this isolates the boot-provider diff;
    # it does not reproduce the archived original GPU binaries.
    cmd=[str(lab/'forward-kpi-lab/kc-builder-forward'),'-pd-kpi-forward-test','-kernel',str(old/'providers/kernel')]
    for f in boot:cmd+=['-kext',str(new if f.name=='PDFreeBSDKPI.kext' else lab/'diagnose-build/src/Kernel/Extensions/IOGraphicsFamily/IOGraphicsFamily.kext' if f.name=='IOGraphicsFamily.kext' else lab/'usb-abi-build/src/Kernel/Extensions/IOUSBFamily/IOUSBFamily.kext' if f.name=='IOUSBFamily.kext' else f)]
    for f in codeless:cmd+=['-codeless',str(f)]
    for f in aux:cmd+=['-aux-kext',str(lab/'iwl-affinity-build/src/Kernel/Extensions/PDFBSDiwlwifi/PDFBSDiwlwifi.kext' if f.name=='PDFBSDiwlwifi.kext' else f)]
    a=lab/f'complete-{name}-aux-test.kc';b=lab/f'complete-{name}-boot-test.kc'
    log=lab/f'complete-{name}-kc-test.log'
    with log.open('w') as f:subprocess.run(cmd+['-o',str(b),'-aux-o',str(a)],stdout=f,stderr=subprocess.STDOUT,check=True)
    assert entries(a)==expected
    print(name,'boot SHA256',sha(b),'aux SHA256',sha(a),flush=True)
    assert len(entries(a))==16
    print('AuxKC entries',len(entries(a)))
    # Preserve all unresolved records; do not treat a zero exit as success at runtime.
    lines=log.read_text().splitlines()
    counts=collections.Counter(l.strip() for l in lines if 'UNRESOLVED' in l and 'dyld_stub_binder' not in l)
    baseline=collections.Counter(l.strip() for l in (lab/'complete-graphics-usbinformation-kc-test.log').read_text().splitlines() if 'UNRESOLVED' in l and 'dyld_stub_binder' not in l)
    if True:
        print('Additional unresolved occurrences:',counts-baseline)
        print('Removed unresolved occurrences:',baseline-counts)
        if counts-baseline:raise SystemExit('New unresolved records; do not activate.')
    print('Non-binder unresolved occurrences:',sum(counts.values()))
    print('\n'.join(l for l in lines if 'pointers chained' in l))
print('Historical input-only validation; no install; not actual-device evidence.')
