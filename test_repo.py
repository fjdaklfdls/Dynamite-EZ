"""Exercise the exact iOS ZIP64 parser. Optional argument: a local full catalog ZIP."""
import ctypes as C, hashlib, io, json, os, struct, subprocess, sys, tempfile, unicodedata, zipfile, zlib
from pathlib import Path
from contextlib import contextmanager
here=Path(__file__).resolve().parent
Q,D,P=C.c_uint64,C.c_uint32,C.c_void_p
class Dir(C.Structure):_fields_=[('start',Q),('size',D),('count',D),('cursor',D)]
class Item(C.Structure):_fields_=[('name',P),('data',P),('length',D),('size',D),('packed',D),('method',D),('crc',D),('utf',D),('offset',Q),('flags',D)]
Callback=C.CFUNCTYPE(C.c_int,P,Q,P,D)
def key(p):return unicodedata.normalize('NFC',p).lower()
def parse(stream,full=False):
 stream.seek(0,2);size=stream.tell()
 @Callback
 def read(ctx,where,target,count):
  stream.seek(where);data=stream.read(count)
  if len(data)!=count:return 0
  C.memmove(target,data,count);return 1
 d=Dir()
 assert lib.directory(C.byref(d),Q(size),read,C.create_string_buffer(65557)), 'footer'
 stream.seek(d.start);raw=stream.read(d.size);items={}
 while d.count:
  a=Item()
  assert lib.entry(C.byref(d),raw,C.byref(a)),'directory'
  name=C.string_at(a.name,a.length).decode()
  if name.endswith('/'):continue
  assert '..' not in name.split('/') and not name.startswith('/')
  assert key(name) not in items
  items[key(name)]=a
 if full:
  idx,=[k for k in items if k.split('/')[-1]=='__rena_index_2']
  base=idx[:-len('__rena_index_2')]
  files=json.loads((here/'catalog.json').read_text('utf8'))['files']
  work=[(items[base+key(name)],ref) for name,ref in files.items()]
 else:work=[(a,None) for a in items.values()]
 total=0
 for a,ref in work:
  assert not ref or a.size==ref[0]
  buf=C.create_string_buffer(a.packed)
  assert lib.payload(C.byref(a),Q(d.start),read,buf),'local header'
  value=zlib.decompress(buf.raw,-15) if a.method else buf.raw
  assert len(value)==a.size and zlib.crc32(value)==a.crc,'payload'
  assert not ref or hashlib.sha256(value).hexdigest()==ref[1],'catalog hash'
  total+=len(value)
 if full:
  assert len(work)==6666 and total==8408046256
  print('Full catalog verified',len(work),'assets',total,'bytes',sum(a.offset>=2**32 for a,_ in work),'past 4 GiB')
def reject(data):
 try:parse(io.BytesIO(data))
 except (AssertionError,UnicodeError,zlib.error):return
 raise RuntimeError('Accepted damaged archive')
def run():
 b=io.BytesIO();limit=zipfile.ZIP64_LIMIT
 try:
  zipfile.ZIP64_LIMIT=48
  with zipfile.ZipFile(b,'w') as z:
   z.writestr('folder/测试.xml',b'chart'*63)
   z.writestr('media/song.mp3',b'audio'*120,zipfile.ZIP_DEFLATED)
   z.comment=b'with comment'
 finally:zipfile.ZIP64_LIMIT=limit
 parse(b)
 source=b.getvalue()
 for signature,pos,damaged in [(b'PK\x06\x06',40,b'\xff'*8),(b'PK\x06\x07',8,b'\xff'*8),(b'PK\x01\x02',8,b'\x01'),(b'PK\x01\x02',40,b'\x00\xa0'),(b'PK\x01\x02',30,b'\xff\xff'),(b'PK\x03\x04',30,b'x'),(b'PK\x03\x04',28,b'\xff\xff'),(b'chart',0,b'z')]:
  loc=source.index(signature)+pos
  reject(source[:loc]+damaged+source[loc+len(damaged):])
 reject(source[:-1]);reject(b'')
 print('ZIP64 stored, deflated, UTF-8, comment and 10 rejection checks passed')
if __name__=='__main__':
 if not __debug__:raise RuntimeError('Enable assertions')
 with tempfile.TemporaryDirectory() as tmp:
  exe=Path(tmp)/('read.dll' if os.name=='nt' else 'read.so')
  subprocess.run([sys.executable,'-m','ziglang','cc','-shared','-O2',here/'repo_test.c','-o',exe],check=True)
  lib=C.CDLL(str(exe))
  try:
   run()
   if len(sys.argv)>1:
    with open(sys.argv[1],'rb') as f:parse(f,True)
  finally:
   if os.name=='nt':
    import _ctypes
    _ctypes.FreeLibrary(lib._handle)
