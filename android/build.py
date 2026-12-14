"""Assemble a side-by-side EZ Android build from a supported local Android player.
Only development signing is supported here. Keep the generated key outside the repo.
"""
from pathlib import Path
import argparse, hashlib, os, platform, secrets, subprocess, sys, zipfile
sys.dont_write_bytecode=True
import frame
root=Path(__file__).resolve().parent
BASE='c241cf7fea091c64f07e581845fd9d2c3900cfa6f2c0a0aeef65f62fa3120da5'
ARM64='b0d07c70898860326f233108baea4aee31d2c2b5a4636f3ec19f0aa567511aa2'
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('apk',type=Path)
p.add_argument('--out',type=Path,default=root/'out')
p.add_argument('--key-dir',type=Path,default=Path.home()/'.dynamite-ez')
p.add_argument('--java-only',action='store_true',help='Reuse the existing native build during UI development')
args=p.parse_args()
digest=hashlib.sha256(args.apk.read_bytes()).hexdigest()
if digest not in (BASE,ARM64):sys.exit('Unsupported base APK. See README.md for required hashes.')
abi,arch=('arm64-v8a','aarch64') if digest==ARM64 else ('armeabi-v7a','armv7a')
native=args.out.resolve()/f'libez-{abi}.so'
out=args.out.resolve()
out.mkdir(exist_ok=True,parents=True)
sdk=Path(os.environ['ANDROID_HOME'])
ndk=Path(os.environ.get('ANDROID_NDK_HOME',sdk/'ndk/27.2.12479018'))
host={'Windows':'windows','Linux':'linux','Darwin':'darwin'}[platform.system()]+'-x86_64'
ext='.exe' if host.startswith('windows') else ''
bt=sdk/'build-tools/35.0.0'
jar=sdk/'platforms/android-35/android.jar'
java=Path(os.environ['JAVA_HOME'])/'bin'
def run(*a,env=None):
    if subprocess.run([str(v) for v in a],env=env,cwd=out).returncode:sys.exit(f'{a[0]} failed')
def j(name,*a,env=None):run(java/(name+ext),*a,env=env)
def aapt(*a):run(bt/('aapt2'+ext),*a)
def archive(path,files):
    with zipfile.ZipFile(path,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for name,b in files.items():z.writestr(name,b)
import tempfile, shutil
# Take the six original icon densities from the supplied player at build time.
with tempfile.TemporaryDirectory(dir=out) as td,zipfile.ZipFile(args.apk) as source:
    res=Path(td)/'res'
    shutil.copytree(root/'res',res)
    for dpi,short in zip(('ldpi','mdpi','hdpi','xhdpi','xxhdpi','xxxhdpi'),('Ut','W5','YA','l4','Iw','oj')):
        name=f'res/{short}.png' if digest==ARM64 else f'res/mipmap-{dpi}-v4/app_icon.png'
        target=res/('mipmap-'+dpi)/'app_icon.png'
        target.parent.mkdir(exist_ok=True)
        target.write_bytes(source.read(name))
    aapt('compile','--no-crunch','--dir',res,'-o','res.zip')
aapt('link','-I',jar,'--manifest',root/'AndroidManifest.xml','-o','shell.apk','res.zip')
with tempfile.TemporaryDirectory(dir=out) as td:
    dest=Path(td)
    j('javac','-encoding','UTF-8','--release','8','-classpath',jar,'-d',dest,
      *sorted(root.glob('stubs/**/*.java')),*sorted(root.glob('java/**/*.java')))
    for package,path in [('overlay','org'),('stub','com')]:
        archive(out/(package+'.jar'),{p.relative_to(dest).as_posix():p.read_bytes() for p in sorted((dest/path).rglob('*.class'))})
j('java','-cp',bt/'lib/d8.jar','com.android.tools.r8.D8','--min-api','26','--lib',jar,'--classpath','stub.jar','--output','dex.zip','overlay.jar')
if not args.java_only:
    clang=ndk/'toolchains/llvm/prebuilt'/host/'bin'/('clang++'+ext)
    run(clang,'--target='+arch+'-linux-android'+('eabi' if digest==BASE else '')+'26','-Wl,-z,max-page-size=16384','-std=c++17','-O2','-fPIC','-shared','-fvisibility=hidden',
        '-ffunction-sections','-fdata-sections','-Wl,--gc-sections,-z,relro,-z,now,--no-undefined,-soname,libez.so',
        '-Wl,--build-id=sha1','-static-libstdc++','-Wall','-Werror=return-type','-I',root.parent,
        *sorted(root.glob('native/*.cpp')),'-ldl','-llog','-lm','-s','-o',native)
frame_code=frame.assemble(out,ndk/'toolchains/llvm/prebuilt'/host/'bin',ext) if digest==ARM64 else None
with zipfile.ZipFile(args.apk) as base,zipfile.ZipFile(out/'shell.apk') as shell,zipfile.ZipFile(out/'dex.zip') as dex,zipfile.ZipFile(out/'ez.raw','w') as dst:
    for z in (base,shell):
        for ent in z.infolist():
            name=ent.filename
            if z is base and name!='classes.dex' and not name.startswith(('assets/','lib/')):continue
            data=z.read(ent)
            if frame_code is not None and z is base and name=='lib/arm64-v8a/libil2cpp.so':
                data=frame.optimize(data,frame_code)
            dst.writestr(name,data,compress_type=ent.compress_type)
    dst.writestr('classes2.dex',dex.read('classes.dex'),zipfile.ZIP_DEFLATED)
    dst.write(native,'lib/'+abi+'/libez.so',zipfile.ZIP_DEFLATED)
    dst.write(root.parent/'catalog.json','assets/ez-catalog.json',zipfile.ZIP_DEFLATED)
run(bt/('zipalign'+ext),'-f','-P','16','4','ez.raw','aligned.apk')
folder=args.key_dir.resolve()
folder.mkdir(parents=True,exist_ok=True,mode=0o700)
ks=folder/'android-dev.p12'
pw=folder/'android-dev.pass'
if not ks.exists():
    if pw.exists():sys.exit('Signing key missing. Restore it or choose a fresh --key-dir.')
    with os.fdopen(os.open(pw,os.O_CREAT|os.O_EXCL|os.O_WRONLY,0o600),'w') as f:f.write(secrets.token_hex(24))
    j('keytool','-genkeypair','-keystore',ks,'-storetype','PKCS12','-alias','ezdev','-keyalg','RSA','-keysize','3072',
      '-validity','10000','-dname','CN=Dynamite EZ Android Dev','-storepass:file',pw)
def sign(*args):j('java','-jar',bt/'lib/apksigner.jar',*args)
app=out/'Dynamite-EZ-Android.apk'
sign('sign','--ks',ks,'--ks-pass','file:'+str(pw),'--v4-signing-enabled','false','--out',app,'aligned.apk')
sign('verify',app)
run(bt/('zipalign'+ext),'-c','-P','16','4',app)
print(app,hashlib.sha256(app.read_bytes()).hexdigest())
