"""Replay the current IPA's ARM64 layout methods in Unicorn.
UIKit view setters record point rectangles. No device, UIKit or game state changes.
"""
from pathlib import Path
import struct, hashlib, sys, zipfile, math
import lief
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *
here=Path(__file__).resolve().parent
ipa=here/'build.ipa'
fingerprint=hashlib.sha256(ipa.read_bytes()).hexdigest()
with zipfile.ZipFile(ipa) as package:
    data=package.read('Payload/dynamite.app/Frameworks/ChartLab.dylib')
lib=lief.MachO.parse(data);mod=lib.at(0)
symbols={s.name:s.value for s in mod.symbols}
stub=mod.get_section('__stubs')
la=mod.get_section('__la_symbol_ptr')
stubs={stub.virtual_address+12*((s.address-la.virtual_address)//8):s.symbol.name for s in mod.bindings if la.virtual_address<=s.address<la.virtual_address+la.size}
ivars={n.split('.')[-1]:struct.unpack_from('<I',data,v)[0] for n,v in symbols.items() if n.startswith('_OBJC_IVAR_$_DTLab.')}
def double(bits):return struct.unpack('<d',struct.pack('<Q',bits))[0]
def bits(x):return struct.unpack('<Q',struct.pack('<d',x))[0]
def cstr(p):
    if 0<p<len(data):return data[p:data.find(b'\0',p,p+190)].decode(errors='replace')
    return ''
cf=mod.get_section('__cfstring')
def string(p):
    if cf.virtual_address<=p<cf.virtual_address+cf.size:
        ptr,length=struct.unpack_from('<QQ',data,p+16)
        if length<160:
            if struct.unpack_from('<I',data,p+8)[0]&16:
                return data[ptr:ptr+length*2].decode('utf-16le',errors='ignore')
            t=data[ptr:ptr+length].decode(errors='ignore')
            if '\0' not in t:return t
            return data[ptr:ptr+2*length].decode('utf-16le',errors='ignore')
    return ''
SELF=0x200000;WIN=0x210000;STOP=0x300000
class Replay:
    def __init__(self,w,h,side=0,bottom=0,top=0,right=None):
        self.safe=(top,side,bottom,side if right is None else right)
        self.W=w;self.H=h;self.views={};self.handles={};self.events=[]
        self.counts={};self.tile=None
        cpu=self.c=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
        for seg in mod.segments:
            if seg.name=='__LINKEDIT':continue
            cpu.mem_map(seg.virtual_address,seg.virtual_size);cpu.mem_write(seg.virtual_address,bytes(seg.content))
        cpu.mem_map(SELF,0x110000)
        self.iv('window',WIN);self.iv('wasSelecting',1,'B');self.iv('customLoaded',1,'B')
        self.put(symbols['_class_from_name'],0x201040);self.put(symbols['_mapClass'],0x201080)
        self.put(symbols['_settingsClass'],0x201090)
        self.hooks={symbols['_findScene']:'find',symbols['_song']:'song',0x201040:'class'}
        for a in self.hooks:cpu.hook_add(UC_HOOK_CODE,self.dispatch,begin=a,end=a)
        cpu.hook_add(UC_HOOK_CODE,self.dispatch,begin=stub.virtual_address,end=stub.virtual_address+stub.size-1)
        self.new('window',(0,0,w,h))
    def put(self,p,v,f='Q'):self.c.mem_write(p,struct.pack('<'+f,v))
    def iv(self,name,v,f='Q'):self.put(SELF+ivars[name],v,f)
    def readiv(self,name):return struct.unpack('<Q',self.c.mem_read(SELF+ivars[name],8))[0]
    def new(self,k='view',r=(0,0,0,0),parent=0,title=''):
        p=WIN+len(self.views)*128
        self.views[p]=dict(kind=k,rect=list(r),parent=parent,title=title,hidden=False,scale=1.0)
        return p
    def obj(self,name):
        v=self.readiv(name)
        return self.views[v]
    def floatargs(self,n=4):
        return [double(self.c.reg_read(UC_ARM64_REG_D0+i)) for i in range(n)]
    def retfloat(self,v):
        for i,t in enumerate(v):self.c.reg_write(UC_ARM64_REG_D0+i,bits(t))
    def dispatch(self,c,pc,size,_):
        q=self.hooks.get(pc) or stubs[pc]
        a,b,d,e,f=(c.reg_read(UC_ARM64_REG_X0+i) for i in range(5))
        ret=a
        if q=='_memset':c.mem_write(a,bytes([b&255])*d)
        elif q=='_memcpy':c.mem_write(a,bytes(c.mem_read(b,d)))
        elif q=='find':ret=0 if a==0x201090 else 0x201110
        elif q in ('class','song'):ret=0x2010a0
        elif q=='_objc_alloc':ret=self.new()
        elif q=='_objc_storeStrong':self.put(a,b)
        elif q=='_objc_msgSend':
            sel=cstr(b)
            v=self.views.get(a)
            if a==SELF and sel in ('layoutGrid','layoutTransfer','presentCustom:','hideSelection','showSelection','openTools:','closeTools:','libraryControls','showPause','positionTrack:','closeGridMenu:','orderGrid:'):
                c.reg_write(UC_ARM64_REG_PC,symbols['-[DTLab '+sel+']']);return
            if sel=='bounds':self.retfloat([0,0,self.W,self.H] if a==WIN else [0,0,*v['rect'][2:]])
            elif sel=='safeAreaInsets':self.retfloat(self.safe)
            elif sel=='contentSize':self.retfloat((self.W-60,3412.))
            elif sel=='contentOffset':self.retfloat(v.get('offset',(0,500)))
            elif sel=='setContentOffset:':v['offset']=self.floatargs(2)
            elif sel=='removeFromSuperview':
                if v:v['parent']=0
            elif sel=='initWithFrame:collectionViewLayout:':
                # A new collection starts with a fresh flow layout, even if
                # the screen and data are identical to the previous visit.
                v['rect']=self.floatargs();v['layout']=d
                self.tile=[50.,50.]
            elif sel=='collectionViewLayout':ret=v['layout']
            elif sel=='initWithFrame:' or sel=='setFrame:':
                v['rect']=self.floatargs()
            elif sel=='setBounds:':
                x,y,w,h=v['rect'];_,_,ww,hh=self.floatargs()
                v['rect']=[x+(w-ww)/2,y+(h-hh)/2,ww,hh]
            elif sel=='setTransform:':
                T=struct.unpack('<6d',c.mem_read(d,48))
                if T[0]==T[3] and T[1]==T[2]==0:v['scale']=T[0]
                else:raise ValueError(T)
            elif sel=='setCenter:':
                x,y=self.floatargs(2);w,h=v['rect'][2:];v['rect']=[x-w/2,y-h/2,w,h]
            elif sel=='addSubview:':self.views[d]['parent']=a
            elif sel=='setItemSize:':
                assert a and a==self.obj('tiles')['layout']
                self.tile=self.floatargs(2)
            elif sel=='setHidden:':
                if v:v['hidden']=bool(d)
            elif sel=='setTag:':v['tag']=d
            elif sel=='tag':ret=v.get('tag',0)
            elif sel=='isHidden':ret=int(v['hidden']) if v else 0
            elif sel=='setText:' or sel=='setTitle:forState:':
                if v and string(d):v['title']=string(d)
            elif sel=='button:on:rect:action:':
                ret=self.new('button',self.floatargs(),e,string(d) or cstr(f))
            elif sel=='slider:rect:low:high:action:':
                ret=self.new('slider',self.floatargs(),d,cstr(e))
            elif sel=='listSlider:length:action:':
                ret=self.new('vertical slider',[0,0,self.floatargs(1)[0],44],d,cstr(e))
            elif sel=='setBackgroundColor:' or sel=='setTextColor:':pass
            elif sel=='superview':ret=v['parent'] if v else 0
            elif sel in ('rootViewController','viewIfLoaded','window','keyWindow'):ret=WIN
            elif sel=='sheetVisible':ret=0
            elif sel=='readCatalog:':ret=1
            elif sel=='isTracking':ret=0
            elif sel=='isUserInteractionEnabled':ret=v.get('interactive',1)
            elif sel=='setUserInteractionEnabled:' and v:v['interactive']=bool(d)
            elif sel=='isEqualToString:':ret=0
            elif sel=='rebuildGrid:':self.events.append('rebuild')
            elif sel=='refresh':self.events.append('refresh')
            elif sel.startswith(('initWith','set','add','remove','bring','endEditing','hide','remember','update','close','register','layout','writeToFile','performSelector')):pass
            else:
                self.events.append(sel)
                ret=0x202000
        elif q in ['_objc_retain','_objc_retainAutoreleasedReturnValue','_objc_autoreleaseReturnValue','_objc_release','_objc_unsafeClaimAutoreleasedReturnValue']:pass
        elif q=='_NSHomeDirectory':ret=0x202000
        else:raise AssertionError(q)
        c.reg_write(UC_ARM64_REG_X0,ret);c.reg_write(UC_ARM64_REG_PC,c.reg_read(UC_ARM64_REG_LR))
    def run(self,method,arg=0):
        cpu=self.c
        for i in range(9):cpu.reg_write(UC_ARM64_REG_X0+i,0)
        cpu.reg_write(UC_ARM64_REG_X0,SELF);cpu.reg_write(UC_ARM64_REG_X2,arg);cpu.reg_write(UC_ARM64_REG_SP,STOP-0x100)
        cpu.reg_write(UC_ARM64_REG_LR,STOP)
        try:cpu.emu_start(symbols['-[DTLab '+method+']'],STOP,count=30000)
        except Exception:
            print('Failure',method,hex(cpu.reg_read(UC_ARM64_REG_PC)),self.events[-6:]);raise
        assert cpu.reg_read(UC_ARM64_REG_PC)==STOP,method
    def layout(self,mode):
        if mode in ('Selection','More'):
            for name in ('toggle','sort','browse','importButton','scanButton','customButton','moreButton','navigation'):
                self.iv(name,self.new('button',parent=WIN,title=name))
                self.obj(name)['hidden']=True
            self.obj('navigation')['kind']='vertical slider'
            self.run('showSelection')
            if mode=='More':self.run('openTools:')
        if mode=='Practice':
            self.run('showPause')
            self.c.mem_write(SELF+ivars['range'],struct.pack('<4d',20.,84.,55.,100.))
            self.run('updateTime')
        if mode=='Custom':self.run('openCustom:')
        if mode=='Results':self.run('updateResult')
        if mode=='Import':self.run('showImportProgress:')
        if mode in ('Browse','Store','Export'):
            self.run('openBrowser:')
            self.iv('inStore',int(mode=='Store'),'B')
            if mode=='Export':self.iv('selections',0x202000)
            self.run('libraryControls')
        return self.snapshot()
    def snapshot(self):
        ids={self.readiv(name):name for name in ivars if self.readiv(name) in self.views}
        rows={}
        for p,v in self.views.items():
            if p==WIN or not v['parent'] or v['hidden']:continue
            name=ids.get(p) or v['title'] or 'box'+str((p-WIN)//128)
            if name in rows:name+=str((p-WIN)//128)
            x,y,w,h=v['rect']
            if v['kind']=='vertical slider':x,y,w,h=x+(w-h)/2,y+(h-w)/2,h,w
            wrapper=p
            while wrapper!=WIN:
                parent=self.views[wrapper];l,t,pw,ph=parent['rect'];s=parent['scale']
                if wrapper!=p:x+=l;y+=t
                x=l+pw/2+(x-l-pw/2)*s;y=t+ph/2+(y-t-ph/2)*s;w*=s;h*=s
                wrapper=parent['parent']
                if wrapper==0:break
            if wrapper!=WIN:continue
            rows[name]={'r':[round(k,4) for k in (x,y,w,h)],'kind':v['kind'],'text':v['title']}
        return rows
modes=('Selection','Practice','Custom','Browse','Store','Export','Results','Import')
if __name__=='__main__':
 for mode in modes:
    print(mode)
    probe=Replay(852,393,59,21)
    frames=probe.layout(mode)
    print('calls',sorted(set(probe.events))[:24])
    print('tile',probe.tile)
    print([(k,','.join(str(round(x,1)) for x in v['r'])) for k,v in frames.items() if (v['r'][2]>0)])
