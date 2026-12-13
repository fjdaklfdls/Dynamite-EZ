"""Build the local iPad add-on. Supply Dynamite_filesharing.ipa or the checked SilentLogo variant."""
import os, shutil, sys, subprocess, re, struct, copy, plistlib, zipfile, hashlib, zlib
from pathlib import Path
import lief
from score_policy import protect_scores
if not __debug__: raise RuntimeError('Run the builder without Python optimization so all checks are active.')
here=Path(__file__).resolve().parent
base=Path(os.getenv('DYNAMITE_DIR',Path.cwd())).resolve()
ipa=base/'Dynamite-SilentLogo.ipa'
if not ipa.is_file():
    from silent_logo import patch
    patch(base/'Dynamite_filesharing.ipa',ipa)
linker=os.getenv('LD64_LLD') or shutil.which('ld64.lld')
if not linker or not Path(linker).is_file():raise FileNotFoundError('Set LD64_LLD to the ld64.lld executable.')
linker=str(Path(linker).resolve())
prefix='Payload/dynamite.app/'
assert hashlib.sha256(ipa.read_bytes()).hexdigest()=='f6534a64dcef6dc42b2dd232766363ffcdfaabd14ab04f77ea531e0be09777c2'
def run(*args):
    subprocess.run(args,cwd=here,check=True)
def read(file):
    return (here/file).read_text(encoding='utf-8-sig').strip()
# Pinned public metadata and SHA-256 digests only. No chart or media payloads.
catalog=(here/'catalog.json').read_bytes()
assert hashlib.sha256(catalog).hexdigest()=='190981ad3d42e5d86d7c24e2f50f6a6793b8434479a2a9e0c541440aa77390ea'
compressed=zlib.compress(catalog,9)
with (here/'generated_catalog.h').open('w',encoding='ascii') as header:
    print('enum { catalogSize = %d }; static const Byte catalogBytes[]={'%len(catalog),file=header)
    for i in range(0,len(compressed),80):
        print(','.join(map(str,compressed[i:i+80]))+',',file=header)
    print('};',file=header)
run(sys.executable,'-m','ziglang','cc','-target','aarch64-ios.14.0','-O2','-fobjc-arc','-fblocks','-Werror','-c','Practice.m','-o','Practice.o')
objfile=lief.MachO.parse(str(here/'Practice.o'));obj=objfile.at(0)
syms=[s.name for s in obj.symbols if s.type.name=='UNDEFINED']
if '___NSArray0__' in syms:raise RuntimeError('Use a constructed empty array with this SDK-free toolchain.')
libs={'System':['dyld_stub_binder'],'objc':[],'UIKit':[],'QuartzCore':[],'AVFoundation':[],'Foundation':[],'CoreFoundation':[],'ImageIO':[],'z':[]}
libs['UniformTypeIdentifiers']=[]
for s in syms:
    key='System'
    if s.startswith(('_inflate','_zlibVersion','_crc32','_uncompress')):key='z'
    elif s.startswith(('_objc','__objc','___objc')) or s.endswith('$_NSObject'):key='objc'
    elif '$_UTType' in s:key='UniformTypeIdentifiers'
    elif '$_UI' in s or s.startswith('_UI'):key='UIKit'
    elif '$_CA' in s:key='QuartzCore'
    elif '$_AV' in s:key='AVFoundation'
    elif '$_NS' in s or s.startswith('_NS'):key='Foundation'
    elif 'CFConstant' in s or s=='_CFRelease':key='CoreFoundation'
    elif s.startswith(('_CGImageSource','_kCGImageSource')):key='ImageIO'
    libs[key].append(s)
stubs=[]
for key,names in libs.items():
    if not names:continue
    install={'System':'/usr/lib/libSystem.B.dylib','objc':'/usr/lib/libobjc.A.dylib','z':'/usr/lib/libz.1.dylib'}.get(key,f'/System/Library/Frameworks/{key}.framework/{key}')
    stub=here/(key+'.tbd')
    stub.write_text(f"""--- !tapi-tbd-v3
archs: [ arm64 ]
platform: ios
install-name: '{install}'
exports:
  - archs: [ arm64 ]
    symbols: [ {', '.join(names)} ]
...
""",encoding='ascii',newline='\n')
    stubs.append(str(stub))
lib='@rpath/ChartLab.dylib'
run(linker,'-arch','arm64','-dylib','-platform_version','ios','14.0','17.0','-no_fixup_chains','-S','-adhoc_codesign','-install_name',lib,'-o','ChartLab.dylib','Practice.o',*stubs)
plugin=(here/'ChartLab.dylib').read_bytes()
assert not re.search(rb'(?i)[a-z]:[\\/]users[\\/]|/Users/',plugin)
modfile=lief.MachO.parse(plugin);mod=modfile.at(0)
assert struct.unpack_from('<I',bytes(mod.get_section('__objc_ivar').content))[0]==8, 'NSObject header must be preserved'
assert mod.has_section('__mod_init_func') or mod.has_section('__init_offsets')
assert all(b.library is not None for b in mod.bindings)
assert any(b.symbol.name=='_UIImagePNGRepresentation' and b.library.name.endswith('/UIKit.framework/UIKit') for b in mod.bindings)
assert all(not b.symbol.name.startswith('_UI') for b in mod.bindings if b.library.name.endswith('/libSystem.B.dylib'))
out=base/'Dynamite-EZ.ipa'
out.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(ipa) as src,zipfile.ZipFile(here/'build.ipa','w',compression=zipfile.ZIP_DEFLATED) as dst:
    unity=src.read(prefix+'Frameworks/UnityFramework.framework/UnityFramework')
    unityfile=lief.MachO.parse(unity);exports={s.name for s in unityfile.at(0).exported_symbols}
    for api in re.findall(r'X\([^,]+,([a-z_]+),',read('runtime.h')):
        assert '_il2cpp_'+api in exports,api
    for info in src.infolist():
        data=src.read(info);key=info.filename
        if key==prefix+'Frameworks/UnityFramework.framework/UnityFramework':
            data=protect_scores(unity)
        elif key==prefix+'Info.plist':
            plist=plistlib.loads(data)
            plist['CADisableMinimumFrameDuration']=True
            plist['CADisableMinimumFrameDurationOnPhone']=True
            plist.update(CFBundleDisplayName='Dynamite EZ',CFBundleName='Dynamite EZ',CFBundleIdentifier='com.tunergames.dynamite.practice',MinimumOSVersion='14.0',UIFileSharingEnabled=True)
            data=plistlib.dumps(plist,fmt=plistlib.FMT_BINARY)
        elif key==prefix+'dynamite':
            data=bytearray(data)
            count,size=struct.unpack_from('<II',data,16)
            entry=lib.encode()+b'\x00'
            length=(24+len(entry)+7)&~7
            pos=32+size
            assert not any(data[pos:pos+length])
            struct.pack_into('<6I',data,pos,12,length,24,2,0x10000,0x10000)
            data[pos+24:pos+24+len(entry)]=entry
            struct.pack_into('<II',data,16,count+1,size+length)
            binfile=lief.MachO.parse(bytes(data));binary=binfile.at(0)
            assert any(l.name==lib for l in binary.libraries)
        dst.writestr(copy.copy(info),data)
    entry=zipfile.ZipInfo(prefix+'Frameworks/ChartLab.dylib',(2026,1,1,0,0,0))
    entry.create_system=3
    entry.external_attr=0o100755<<16
    dst.writestr(entry,plugin,compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(here/'build.ipa') as z:
    assert not z.testzip()
    assert z.read(prefix+'Frameworks/UnityFramework.framework/UnityFramework')==protect_scores(unity)
tmp=out.with_suffix('.ipa.tmp')
tmp.write_bytes((here/'build.ipa').read_bytes())
tmp.replace(out)
print(out, out.stat().st_size, 'bytes', len(syms),'native imports')



