#!/usr/bin/env python3
"""Verify four historical x86_64 boot-KC pointer slots; never modify input."""
import argparse, struct, subprocess, hashlib
from pathlib import Path
p = argparse.ArgumentParser(description=__doc__)
p.add_argument("reference", type=Path)
p.add_argument("candidate", type=Path)
p.add_argument("kernel", type=Path)
p.add_argument("provider", type=Path, help="original unlinked PDLinuxKPI Mach-O")
a = p.parse_args()
def parse(d):
    assert struct.unpack_from("<I", d, 0)[0] == 0xfeedfacf
    ncmd = struct.unpack_from("<I", d, 16)[0]
    pos = 32; segs = []; entries = {}
    for _ in range(ncmd):
        cmd, size = struct.unpack_from("<II", d, pos)
        assert size >= 8 and pos + size <= len(d)
        if cmd == 0x19:
            vm, vs, off, fs = struct.unpack_from("<QQQQ", d, pos+24)
            segs.append((vm, off, fs))
        if cmd == 0x80000035:
            vm, off, name_off = struct.unpack_from("<QQI", d, pos+8)
            name = d[pos+name_off:pos+size].split(b"\0")[0].decode()
            entries[name] = (vm, off)
        pos += size
    return segs, entries
def symbol(binary, name):
    lines = subprocess.check_output(["nm", "-gU", str(binary)], text=True).splitlines()
    hits = [line.split() for line in lines if line.split()[-1:] == [name]]
    assert len(hits) == 1 and hits[0][1] == "T", (name, hits)
    return int(hits[0][0], 16)
def pointer(d, segs, vm):
    locations = [off + vm-start for start,off,size in segs if start <= vm and vm+8 <= start+size]
    assert len(locations) == 1
    off = locations[0]
    return off, struct.unpack_from("<Q", d, off)[0]
ref, new = a.reference.read_bytes(), a.candidate.read_bytes()
sr, er = parse(ref); sn, en = parse(new)
assert sr == sn and er == en and len(ref) == len(new)
consumer = en["org.puredarwin.kpi.freebsd"][0]
provider = en["org.puredarwin.kpi.linux"][0]
panic = symbol(a.kernel, "_panic")
for name, offset in [("_pd_lkpi_platform_attach",0x34058),("_pd_lkpi_platform_bsddev",0x34060),
                     ("_pd_lkpi_platform_attach",0x35288),("_pd_lkpi_platform_bsddev",0x35290)]:
    old_off, old = pointer(ref, sr, consumer+offset)
    off, val = pointer(new, sn, consumer+offset)
    target = provider+symbol(a.provider,name)
    assert old_off == off and old == panic and val == target, (hex(old), hex(val), hex(target))
    print(f"PASS {name} slot {offset:#x}: {old:#x} -> {val:#x}")
print("Reference",hashlib.sha256(ref).hexdigest())
print("Candidate",hashlib.sha256(new).hexdigest())
print("PASS: four exact historical absolute pointer values, unchanged layout; no hardware validation")
