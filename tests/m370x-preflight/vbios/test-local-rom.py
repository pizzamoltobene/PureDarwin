"""Test exact Radeon validator, with synthetic fixtures; optional private ROM input."""
import re, sys, subprocess, tempfile
from pathlib import Path
src=Path(sys.argv[1]).read_text()
a=src.index('static uint16_t pd_m370x_rom_u16')
b=src.index('static bool pd_m370x_local_bios',a)
fn=src[a:b]
harness=r'''
#include <assert.h>
#include <stdio.h>
static void put16(uint8_t *p, uint16_t v) { p[0]=v; p[1]=v>>8; }
static void checksum(uint8_t *b) {
    unsigned v=0; b[65535]=0;
    for(size_t i=0;i<65536;i++) v+=b[i];
    b[65535]=(uint8_t)(-v);
}
static void fixture(uint8_t *b) {
    memset(b,0,65536); b[0]=0x55;b[1]=0xaa;b[2]=128;
    put16(b+0x18,0x100); memcpy(b+0x100,"PCIR",4);
    put16(b+0x104,0x1002); put16(b+0x106,0x6821);
    put16(b+0x10a,0x18); put16(b+0x110,128); b[0x115]=0x80;
    put16(b+0x48,0x200); put16(b+0x200,0x24); memcpy(b+0x204,"ATOM",4);
    put16(b+0x21e,0x300); put16(b+0x220,0x400);
    put16(b+0x300,4); put16(b+0x400,4); checksum(b);
}
int main(int argc,char **argv) {
    static uint8_t b[65536];
    assert(!pd_m370x_rom_valid(NULL,65536));
    fixture(b); assert(pd_m370x_rom_valid(b,sizeof b));
    assert(!pd_m370x_rom_valid(b,65535));
    b[0]=0; assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); b[2]=0; assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x18,0xffff); checksum(b); assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x106,0x6820);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x10a,0xffff);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x110,127);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); b[0x114]=3;checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); b[0x115]=0;checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); b[0x1000]^=1;assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x48,0xffff);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x200,0xffff);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); memcpy(b+0x204,"FAIL",4);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x21e,0xffff);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    fixture(b); put16(b+0x400,0xffff);checksum(b);assert(!pd_m370x_rom_valid(b,sizeof b));
    if(argc==2){ FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(b,1,sizeof b,f)==sizeof b);assert(fgetc(f)==EOF);fclose(f);assert(pd_m370x_rom_valid(b,sizeof b));}
    return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
    f=Path(t)/'test.c';f.write_text('#include <stdint.h>\n#include <stdbool.h>\n#include <stddef.h>\n#include <string.h>\n'+fn+harness)
    subprocess.run(['clang','-std=c11','-Werror','-Wall','-Wextra','-fsanitize=address,undefined',str(f),'-o',str(Path(t)/'test')],check=True)
    subprocess.run([str(Path(t)/'test'),*sys.argv[2:]],check=True)
print('PASS: 17 synthetic cases'+(' + local ROM' if len(sys.argv)>2 else ''))
