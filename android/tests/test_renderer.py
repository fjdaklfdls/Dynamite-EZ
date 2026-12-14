"""Compare the two real ARM64 rendering loops on synthetic note states.

Usage: python android/tests/test_renderer.py INPUT.apk OUTPUT.apk
Requires the external Python package unicorn. No device or embedded game code.
"""
from pathlib import Path
import sys
import itertools
import struct
import zipfile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import frame

PLAYER=0x100000
STATIC=PLAYER+0x400
NOTE=PLAYER+0x800
ARRAY=PLAYER+0x1000
STACK=PLAYER+0x2000
CLASS=0x2f7cb50
MATH=0x2f7ccb8
FIRST=0x14ff918
SECOND=0x14fff10
SIDE=0x14ffa28
# Compare decisions at entry to each unchanged terminal block. The hooks
# stop before transforms, score updates, particle effects and callback code.
STOPS=(SIDE,0x15006f4,0x1500444,0x150032c,0x15002c4,0x14fffd4,
       0x1500024,0x1500078,0x1500154,0x1500264)
class Passes:
    def __init__(self,lib):
        u=self.u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
        for address,n in [(PLAYER,0x3000),(0x73f000,0x1000),(0x14ff000,0x2000),(0x2f7c000,0x1000),(0x2add000,0x1000)]:
            u.mem_map(address,n)
        u.mem_write(0x14ff000,lib[0x14ff000-frame.TEXT_DELTA:0x1501000-frame.TEXT_DELTA])
        u.mem_write(0x73f000,lib[0x73f000:0x740000])
        # Read a fixed isActiveAndEnabled value from w15. It cannot change
        # before the second read since there is no intervening mutation.
        u.mem_write(0x2add72c,struct.pack('<II',0x2a0f03e0,0xd65f03c0))
        for p,obj in ((CLASS,PLAYER),(MATH,CLASS),(PLAYER+0xb8,STATIC),
                      (ARRAY,ARRAY+0x100),(NOTE+0x28,NOTE+0x200)):
            u.mem_write(p,struct.pack('<Q',obj))
        u.mem_write(PLAYER+0xe4,struct.pack('<I',1))
        u.mem_write(ARRAY+0x118,struct.pack('<Q2Q',2,NOTE,NOTE))
        u.reg_write(UC_ARM64_REG_SP,STACK)
        for stop in STOPS:
            u.hook_add(UC_HOOK_CODE,lambda emu,*_:emu.emu_stop(),None,stop,stop)
    def check(self,first,speed,now,diff,direction,tail,hold,active,seen,judge,auto):
        u=self.u
        write,reg=u.reg_write,u.reg_read
        u.mem_write(STATIC+8,struct.pack('<f',speed))
        u.mem_write(STATIC+1,bytes([auto]))
        u.mem_write(NOTE+0x38,struct.pack('<BBBxI',tail,hold,seen,judge))
        u.mem_write(NOTE+0x4c,struct.pack('<ii',now+diff,direction))
        u.mem_write(NOTE+0x24c,struct.pack('<i',now+diff+1000))
        for r,v in [(UC_ARM64_REG_X0,PLAYER),(UC_ARM64_REG_W21,now),
                    (UC_ARM64_REG_X23,CLASS),(UC_ARM64_REG_X27,ARRAY),
                    (UC_ARM64_REG_S12,0x4400c000),(UC_ARM64_REG_W20,0)]:
            write(r,v)
        if not first:
            write(UC_ARM64_REG_X25,1)
            write(UC_ARM64_REG_X27,0x7f800000)
            write(UC_ARM64_REG_X29,ARRAY)
            write(UC_ARM64_REG_X19,0x80000000)
        u.emu_start(FIRST if first else 0x14ff964,0,count=160)
        assert reg(UC_ARM64_REG_PC)==SIDE
        # State used by the side-lane mask and the position/visibility test.
        first_effect=tuple(reg(x) for x in (UC_ARM64_REG_W8,UC_ARM64_REG_W9,UC_ARM64_REG_W20,UC_ARM64_REG_W21,
              UC_ARM64_REG_W23,UC_ARM64_REG_W26,UC_ARM64_REG_W28,UC_ARM64_REG_S11,UC_ARM64_REG_S12))
        for r,v in ((UC_ARM64_REG_X23,CLASS),(UC_ARM64_REG_W15,active),
                    (UC_ARM64_REG_W20,0x80000000),(UC_ARM64_REG_W25,0x7f800000),(UC_ARM64_REG_W26,0x441a0000)):
            write(r,v)
        u.emu_start(SECOND,0,count=160)
        dest=reg(UC_ARM64_REG_PC)
        assert dest in STOPS[1:],hex(dest)
        return first_effect,dest,bytes(u.mem_read(STACK+8,8))
def library(apk):
    with zipfile.ZipFile(apk) as z:return z.read('lib/arm64-v8a/libil2cpp.so')
def main():
    orig=library(sys.argv[1])
    modified=library(sys.argv[2])
    block=bytearray(frame.SPANS[-1][1]-frame.BASE)
    for lo,hi in frame.SPANS:
        block[lo-frame.BASE:hi-frame.BASE]=modified[lo-frame.TEXT_DELTA:hi-frame.TEXT_DELTA]
    if frame.optimize(orig,block)!=modified:raise ValueError('Unexpected player modifications')
    a,b=Passes(orig),Passes(modified)
    total=0;seen=set()
    for speed in (0.0,0.0625,0.25,0.5,0.95,1.,1.15,1.5,2.,3.,5.75,12.):
        deltas={0,-1,1,123456,-123456,299,-299,300,-300}
        if speed:
            for radius in (515/speed,616/speed,1000+515/speed):
                for dt in (-1,0,1):
                    deltas.add(int(radius)+dt);deltas.add(-int(radius)-dt)
        for first,direction in itertools.product([True,False],[-1,0,1]):
            for n,dt in enumerate(sorted(deltas)):
                for kind,(tail,hold) in enumerate([(0,0),(1,0),(0,1)]):
                    for auto,active in itertools.product([0,1],repeat=2):
                        case=(first and n==0 and not kind and not auto and not active,
                              speed,[299,300,10234][(n+kind)%3],dt,direction,
                              tail,hold,active,(n+auto+kind)%2,[0,0,0,1,2,3][(n+kind+active)%6],auto)
                        e1=a.check(*case);e2=b.check(*case)
                        assert e1==e2,(case,e1,e2)
                        total+=1;seen.add(e1[1])
    print(f'{total} original and optimized decisions matched, {len(seen)} terminal paths')
if __name__=='__main__':main()
