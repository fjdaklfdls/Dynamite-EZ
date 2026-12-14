"""Count real build-81 ARM64 operations in repeatable, dense two-pass scenes.

Usage: python tests/dense.py base.apk updated.apk notes.json [...]
Optional --previous old.apk and --sweep. Plain CMap XML and JSON work.
Input JSON is one array per song,
sorted by time, with time (integer ms), direction (-1/0/1), head and tail
(bool), sub (paired endpoint index for a head, otherwise -1), chain (bool).
The chart is not distributed. This is an instruction model, not a CPU test.
"""
import sys,struct,json,zipfile,argparse
from pathlib import Path
from collections import Counter
import xml.etree.ElementTree as ET
from types import SimpleNamespace
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE,UcError
from unicorn.arm64_const import *
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from engine import CODE
from test_renderer import library

def bits(f):return struct.unpack('<I',struct.pack('<f',f))[0]
def load_notes(path):
    if path.suffix.lower()=='.json':
        return [SimpleNamespace(**row) for row in json.loads(path.read_text())]
    if path.suffix.lower()!='.xml':raise ValueError('Use a plain CMap XML or JSON fixture')
    def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
    root=ET.parse(path).getroot()
    bpm=f32(float(root.findtext('m_barPerMin'))*4)
    events=[]
    for name,side in (('m_notes',0),('m_notesLeft',-1),('m_notesRight',1)):
        for node in root.findall(name+'/m_notes/CMapNoteAsset'):
            time=int(f32(f32(f32(float(node.findtext('m_time')))*240000)/bpm))
            kind=node.findtext('m_type')
            events.append((time,side,int(node.findtext('m_id')),kind,int(node.findtext('m_subId','-1'))))
    events.sort(key=lambda item:item[0])
    ids={(side,index):i for i,(_,side,index,_,_) in enumerate(events)}
    assert len(events)==len(ids)
    return [SimpleNamespace(time=t,direction=side,head=k=='HOLD',tail=k=='SUB',chain=k=='CHAIN',
                    sub=ids[side,sub] if k=='HOLD' else -1) for t,side,index,k,sub in events]

def scene(notes,speed):
    spans=[]
    for n in notes:
        r=int((515 if n.direction else 616)/speed)
        spans.append((n.time-r,n.time+r))
    for i,n in enumerate(notes):
        if n.head:
            assert notes[n.sub].tail
            spans[i]=spans[n.sub]=spans[i][0],spans[n.sub][1]
    events=Counter()
    for l,r in spans:events[l]+=1;events[r+1]-=1
    active=peak=at=0
    for t,v in sorted(events.items()):
        active+=v
        if active>peak:peak=active;at=t
    return spans,at,peak
P,S,ARR,SP,NOTES=0x100000,0x100400,0x101000,0x10f000,0x110000
REF,COMPONENT,SPRITES,OBJ,DUMMY=0x100100,0x100800,0x100900,0x100a00,0x100b00
START,END=0x14ff918,0x1500700
IC=0x1800000
# Warm IL2CPP paths run down to the Unity native-call boundary.
GET_ACTIVE,TRANSFORM,GAME_OBJECT,SET_ACTIVE,POS_GET,POS_SET,COLOR=[IC+i*4 for i in range(7)]
class Bench:
    def __init__(self,lib):
        u=self.u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
        for base,size in [(P,0x100000),(0x73f000,4096),(0x14ff000,8192),
               (0x2aa0000,0x60000),(CODE&~4095,4096),(0x2f7c000,0x6000),
               (0x2fb0000,4096),(0x315b000,4096),(0x3161000,8192),(IC,4096)]:
            u.mem_map(base,size)
            if 0x14ff000<=base<0x2df4000 and base!=IC:
                u.mem_write(base,lib[base-16384:base-16384+size])
        u.mem_write(0x73f000,lib[0x73f000:0x740000])
        u.mem_write(IC,struct.pack('<I',0xd65f03c0)*16)
        self.put=lambda a,v:u.mem_write(a,struct.pack('<Q',v))
        self.put(REF,P);self.put(P+0xb8,S);self.put(P+0xe4,1)
        for region in [0x2f7c000,0x2f81000,0x2fb0000]:u.mem_write(region,struct.pack('<Q',REF)*512)
        u.mem_write(0x315b000,b'\1'*4096)
        u.mem_write(0x3161000,b'\1'*8192)
        for offset,target in [(0xa08,GET_ACTIVE),(0xa20,TRANSFORM),(0xa28,GAME_OBJECT),(0xac8,SET_ACTIVE),
                              (0xf18,POS_GET),(0xf20,POS_SET),(-0x308,COLOR)]:self.put(0x3162000+offset,target)
        self.put(COMPONENT+0x28,SPRITES);self.put(COMPONENT+0x30,SPRITES)
        self.put(SPRITES+0x18,1);self.put(SPRITES+0x20,OBJ);self.put(OBJ+16,OBJ)
        self.put(ARR,ARR+0x100)
        for off in range(0,0x80,8):self.put(DUMMY+off,OBJ)
        self.calls={GET_ACTIVE,TRANSFORM,GAME_OBJECT,SET_ACTIVE,POS_GET,POS_SET,COLOR,0x2aab968,
            0x2ae0868,0x2ae5520,0x14a71fc,0x14a72d8,0x2ae8e68,0x14fd12c,0x14fcddc,0x23218fc,
            0x148003c,0x2ae0adc,0x2aebffc,0x2aec0d0,0x173d728,0x1689c14,0x16617f8,0x1388a18}
        for fn in self.calls:
            if not IC<=fn<IC+1024 and not 0x2aa0000<=fn<0x2b00000 and not 0x14ff000<=fn<0x1501000:
                try:u.mem_map(fn&~4095,4096)
                except UcError:pass
                u.mem_write(fn,struct.pack('<I',0xd65f03c0))
        u.hook_add(UC_HOOK_CODE,self.dispatch)
    def dispatch(self,u,pc,size,_):
        if pc not in self.calls:
            self.total+=1
            if START<=pc<END:self.loop+=1
            elif not (0x2aa0000<=pc<0x2b00000 or CODE<=pc<CODE+0x800):raise AssertionError(hex(pc))
            return
        self.count[pc]+=1
        r,w=u.reg_read,u.reg_write
        x,y=r(UC_ARM64_REG_X0),r(UC_ARM64_REG_X1)
        if pc==GET_ACTIVE:w(UC_ARM64_REG_X0,self.active[x])
        elif pc==SET_ACTIVE:
            self.active[x]=bool(y);self.actions.append(('show',x,y))
        elif pc==POS_GET:u.mem_write(y,struct.pack('<fff',13.,21.,5.))
        elif pc==POS_SET or pc==COLOR:self.actions.append((pc,x,bytes(u.mem_read(y,12 if pc==POS_SET else 16))))
        elif pc==0x2ae8e68:w(UC_ARM64_REG_S0,bits(1/self.hz))
        elif pc==0x2ae0868:w(UC_ARM64_REG_X0,int(x!=y))
        elif pc==0x2ae5520:w(UC_ARM64_REG_X0,int(x==y))
        elif pc in (0x14fd12c,0x14fcddc):
            # Static Score setters each accept one int. x1 is caller scratch.
            self.actions.append((pc,x));self.put(S+(0x28 if pc==0x14fcddc else 0x30),x)
        elif pc in (0x14a71fc,0x14a72d8,0x148003c):self.actions.append((pc,x,y))
        elif pc==0x23218fc:w(UC_ARM64_REG_X0,int(x==0))
        elif pc in (0x173d728,0x1689c14,0x16617f8,0x2ae0adc):w(UC_ARM64_REG_X0,OBJ)
        elif pc==0x2aebffc:
            for reg in (UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2):w(reg,0)
        u.reg_write(UC_ARM64_REG_PC,r(UC_ARM64_REG_LR))
    def run(self,notes,spans,t,auto,hz=120,speed=1):
        u=self.u;self.hz=hz;self.active={};self.actions=[];self.total=self.loop=0;self.count=Counter()
        u.mem_write(S,bytes(0x100));self.put(S+8,bits(speed))
        # Model command and hints as distinct static field blocks.
        self.put(0x2f7cb48,REF+8);self.put(REF+8,P+0x200)
        self.put(P+0x2b8,S+0x200);self.put(P+0x2e4,1)
        self.put(S+0x200,DUMMY)
        u.mem_write(S+1,bytes([auto]))
        self.put(ARR+0x118,len(notes))
        mem=bytearray(len(notes)*128)
        for i,(n,(l,h)) in enumerate(zip(notes,spans)):
            address=NOTES+i*128
            self.put(ARR+0x120+8*i,address)
            self.active[address]=l<=t<=h
            struct.pack_into('<Q8xQQQBBBxI',mem,i*128+16,address,OBJ if n.chain else 0,
                             NOTES+n.sub*128 if n.head else 0,COMPONENT,n.tail,n.head,l<=t<=h,h<t)
            struct.pack_into('<ii',mem,i*128+0x4c,n.time,n.direction)
        u.mem_write(NOTES,bytes(mem));u.mem_write(SP-0x100,bytes(0x200))
        for reg,value in ((UC_ARM64_REG_SP,SP),(UC_ARM64_REG_X0,P),(UC_ARM64_REG_W21,t),
                          (UC_ARM64_REG_X23,REF),(UC_ARM64_REG_X27,ARR),(UC_ARM64_REG_X24,len(notes)),
                          (UC_ARM64_REG_S12,bits(515.))):u.reg_write(reg,value)
        try:u.emu_start(START,END,count=3000000)
        except Exception:
            print('PC',hex(u.reg_read(UC_ARM64_REG_PC)),'LR',hex(u.reg_read(UC_ARM64_REG_LR)),'events',self.count)
            raise
        assert u.reg_read(UC_ARM64_REG_PC)==END
        self.stats=dict(loop=self.loop,ins=self.total,position=self.count[POS_SET],
                        color=self.count[COLOR],transform=self.count[TRANSFORM],active=self.count[GET_ACTIVE])
        return self.actions,self.active,bytes(u.mem_read(NOTES,len(mem)))
def main():
    p=argparse.ArgumentParser()
    p.add_argument('base');p.add_argument('updated');p.add_argument('fixtures',nargs='+')
    p.add_argument('--previous');p.add_argument('--sweep',action='store_true')
    args=p.parse_args()
    players=[Bench(library(apk)) for apk in (args.base,args.previous,args.updated) if apk]
    checks=0
    for path in args.fixtures:
        notes=load_notes(Path(path))
        if not 0<len(notes)<=7600:raise ValueError('Fixture requires 1..7600 notes')
        print(Path(path).stem,len(notes),flush=True)
        for hz,speed in ([(120,1),(60,.5),(90,1),(120,2)] if args.sweep else [(120,1)]):
            spans,t,peak=scene(notes,speed)
            for delta in ([-4,-1,0,1,4] if (hz,speed)!=(120,1) else [0]):
                for auto in (0,1):
                    result=[b.run(notes,spans,t+round(delta*1000/hz),auto,hz,speed) for b in players]
                    if (hz,speed)==(120,1):print(' AUTO' if auto else ' manual',t,peak,[b.stats for b in players],flush=True)
                    for j,(events,visibility,mem) in enumerate(result[1:]):
                        before,active,snap=result[0]
                        if events!=before or active!=visibility or snap!=mem:
                            print(j,len(events),len(before),'active diff',len(set(visibility.items())^set(active.items())))
                            print('event',next(((i,x,y) for i,(x,y) in enumerate(zip(events,before)) if x!=y),None))
                            print('bytes',[(i//128,i%128,x,y) for i,(x,y) in enumerate(zip(mem,snap)) if x!=y][:8])
                            raise AssertionError('different frame')
                    if delta==0:assert players[0].count[POS_SET]==peak
                    checks+=1
    print('Matched complete frame comparisons',checks)
if __name__=='__main__':main()
