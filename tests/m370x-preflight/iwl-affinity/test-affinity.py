"""Compile and test the actual inline PureDarwin affinity function, in isolation."""
from pathlib import Path
import re, subprocess, tempfile, sys
root=Path(sys.argv[1])
header=root/'src/Kernel/fbsdkpi/freebsd/linuxkpi/common/include/linux/interrupt.h'
function=re.search(r'static inline int\s+irq_set_affinity_hint\(.*?\n\}',header.read_text(),re.S).group()
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)
    (p/'test.c').write_text('#include <assert.h>\n#include <stddef.h>\n#include <errno.h>\n#define __PUREDARWIN__ 1\ntypedef unsigned int cpumask_t;\n'+function+'\nint main(void){cpumask_t m=1;assert(irq_set_affinity_hint(1,&m)==-EOPNOTSUPP);assert(irq_set_affinity_hint(1,NULL)==0);return 0;}\n')
    subprocess.run(['clang','-Wall','-Werror','-fsanitize=address,undefined',str(p/'test.c'),'-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)
print('PASS: non-null hint rejected; clearing absent hint succeeds.')
