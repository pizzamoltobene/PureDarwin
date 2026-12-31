#!/usr/bin/env python3
"""Read-only baseline analysis: paths, actual export trie and re-export closure.
Never accesses application state or credentials, never writes to disk image.
"""
import argparse,csv,hashlib,pathlib,posixpath,re,subprocess,collections
parser=argparse.ArgumentParser()
parser.add_argument('--binary',required=True);parser.add_argument('--image',required=True)
parser.add_argument('--inventory',required=True);parser.add_argument('--out',required=True)
parser.add_argument('--debugfs',default='/usr/local/opt/e2fsprogs/sbin/debugfs')
a=parser.parse_args()
out=pathlib.Path(a.out).resolve();out.mkdir(parents=True,exist_ok=True)
cache=out/'providers';cache.mkdir(exist_ok=True)
def run(args):
 r=subprocess.run(args,capture_output=True,text=True)
 return r.returncode,r.stdout,r.stderr
def e2(cmd):
 return run([a.debugfs,'-R',cmd,a.image])
def key(path):
 return re.sub(r'(?:\.(?:\d+|[A-Z]))*\.dylib$','',posixpath.basename(path))
rows=list(csv.DictReader(open(a.inventory),delimiter='\t'))
paths=collections.defaultdict(list)
for row in rows: paths[key(row['install_name'])].append(row['install_name'])
memo={}; notices={}
def inspect(path,chain=()):
 if path in memo:return memo[path]
 if path in chain:raise RuntimeError('reexport or symlink cycle: '+path)
 result=set(); missing=set()
 if not path.startswith('/') or any(c.isspace() for c in path):
  return set(),{path}
 _,st,err=e2('stat '+path)
 if 'Inode:' not in st or 'Type:' not in st:
  notices[path]='absent/unreadable'; memo[path]=(result,{path});return memo[path]
 if 'Type: symlink' in st:
  link=re.search(r'Fast link dest: "([^"]+)"',st)
  if not link:
   notices[path]='unresolved symlink';memo[path]=(result,{path});return memo[path]
  target=posixpath.normpath(posixpath.join(posixpath.dirname(path),link.group(1)))
  result,missing=inspect(target,chain+(path,));memo[path]=(result,missing);return memo[path]
 local=cache/(hashlib.sha256(path.encode()).hexdigest()[:20]+'-'+posixpath.basename(path))
 if not local.exists():
  rc,_,err=e2('dump '+path+' '+str(local))
  if rc or not local.exists():
   notices[path]='dump failed';memo[path]=(set(),{path});return memo[path]
 rc,ex,err=run(['xcrun','dyld_info','-exports',str(local)])
 if rc:
  notices[path]='export tool failed';memo[path]=(set(),{path});return memo[path]
 for line in ex.splitlines():
  m=re.match(r'\s+0x[0-9A-Fa-f]+\s+(\S+)',line)
  if m:result.add(m.group(1))
  # Re-exported individual symbols require separate alias/target validation.
  # Only count address-backed direct exports and LC_REEXPORT_DYLIB closures.
 rc,ld,err=run(['otool','-l',str(local)])
 if rc:missing.add(path)
 else:
  for m in re.finditer(r'cmd LC_REEXPORT_DYLIB\s+cmdsize \d+\s+name (.*?) \(offset',ld):
   dep=m.group(1)
   v,miss=inspect(dep,chain+(path,));result.update(v);missing.update(miss)
 memo[path]=(result,missing)
 return memo[path]
rc,imports,err=run(['nm','-m','-u',a.binary])
if rc:raise SystemExit(err)
count=collections.Counter(); unknown=0
with (out/'imports.tsv').open('w') as f:
 w=csv.writer(f,delimiter='\t');w.writerow(['provider','binding','symbol','status','install_name','incomplete_paths'])
 for line in imports.splitlines():
  m=re.search(r'\(undefined\) (weak )?external (\S+) \(from ([^)]+)\)',line)
  if not m:
   unknown+=1;continue
  weak,sym,provider=m.groups();binding='weak' if weak else 'strong'
  names=paths.get(provider,[])
  if len(names)!=1:
   status='ambiguous_provider';p='';missing=set()
  else:
   p=names[0];exp,missing=inspect(p)
   status='found' if sym in exp else ('incomplete' if missing else 'not_found')
  count[(provider,binding,status)]+=1
  w.writerow([provider,binding,sym,status,p,';'.join(sorted(missing))])
with (out/'summary.tsv').open('w') as f:
 w=csv.writer(f,delimiter='\t');w.writerow(['provider','binding','status','count'])
 for (p,b,s),n in sorted(count.items()):w.writerow([p,b,s,n])
print('providers inspected',len(memo),'unparsed import lines',unknown)
print('totals',dict(collections.Counter({(b,s):sum(n for (p,bb,ss),n in count.items() if (bb,ss)==(b,s)) for _,b,s in count})))
print('provider resolution notices',notices)
for p,n in collections.Counter({p:sum(v for (pp,b,s),v in count.items() if pp==p and b=='strong' and s!='found') for p,b,s in count}).most_common(20):
 print(p,n)
