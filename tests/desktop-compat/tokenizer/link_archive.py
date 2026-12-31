# SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
# Read-only link against locally extracted archived target providers; no Apple binaries distributed.
import pathlib,subprocess
p=pathlib.Path('archived-providers').resolve(); maps=[]
for x in p.iterdir():
 if not x.is_file():continue
 r=subprocess.run(['otool','-D',str(x)],capture_output=True,text=True); lines=r.stdout.splitlines()
 if len(lines)>1 and lines[1].startswith('/'):maps+=['-dylib_file',lines[1]+':'+str(x)]
for name,objects,dylibs,install in [('NaturalLanguage-archive-link.dylib',['PDNLTokenizer-target.o','PDTextBoundary-target.o'],['Foundation','CoreFoundation','libicucore.A.dylib','libobjc.A.dylib','libSystem.B.dylib'],'/System/Library/Frameworks/NaturalLanguage.framework/Versions/A/NaturalLanguage'),('libswiftNaturalLanguage-archive-link.dylib',['TokenizerOverlay-target.o'],['Foundation','libswiftCore.dylib','libswiftObjectiveC.dylib','libobjc.A.dylib','libSystem.B.dylib'],'/usr/lib/swift/libswiftNaturalLanguage.dylib')]:
 args=['xcrun','ld','-dylib','-arch','x86_64','-platform_version','macos','26.5','26.5','-install_name',install,'-o',name]+objects+maps+[str(p/n) for n in dylibs]
 if 'swift' in name:
  for n in ['libswiftCoreFoundation.dylib','libswiftDispatch.dylib','libswiftIOKit.dylib','libswiftXPC.dylib','libswift_Builtin_float.dylib']:
   if (p/n).exists(): args+=['-weak_library',str(p/n)]
 r=subprocess.run(args,capture_output=True,text=True); print(name,'exit',r.returncode,r.stderr)
 if not r.returncode:subprocess.run(['otool','-L',name]);subprocess.run(['nm','-gU',name]);
