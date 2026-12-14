"""Exercise the shipping ARM64 thresholds, score gates, dim and hot calls.
Run python android/tests/test_engine.py original.apk EZ.apk with Unicorn.
"""
import struct,sys
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM
from unicorn.arm64_const import *
from test_renderer import library
from engine import CODE,MARKER,DATA,CUTS,SCORE_GATES,WRAPPERS

def at(lib,pc,n=4):return lib[pc-0x4000:pc-0x4000+n]
def main():
    old,new=map(library,sys.argv[1:3])
    assert at(new,CODE,8)==MARKER
    # Check PT_LOAD coverage on 16 KiB pages and the two non-overlapping
    # permissions. Build 81 does not need writable executable pages.
    segments=[]
    for i in range(10):
        typ,flags,off,va,_,filesz,memsz,align=struct.unpack_from('<II6Q',new,64+56*i)
        if typ!=1:continue
        assert (off-va)%align==0 and align==16384 and filesz<=memsz and flags!=7
        assert not segments or (segments[-1][1]+16383)//16384<=va//16384
        segments.append((va,va+memsz,flags))
    assert any(lo<=CODE<hi and flags==5 for lo,hi,flags in segments)
    assert any(lo<=DATA and DATA+16<=hi and flags==6 for lo,hi,flags in segments)
    for slide in (0,0x72b8020000):
        u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
        obj,sp,stop=0x100000,0x101000,0x101100
        u.mem_map(obj,0x2000)
        def put(p,v):u.mem_write(p,struct.pack('<Q',v))
        sites=[site[0] for site in CUTS+WRAPPERS]+list(SCORE_GATES)+[CODE,0x14ee5c0,0x14ee604]
        for page in {x&~4095 for x in sites}:
            u.mem_map(slide+page,4096)
            u.mem_write(slide+page,at(new,page,4096))
        for page in (DATA&~4095,0x3162000):u.mem_map(slide+page,4096)
        read,write=u.reg_read,u.reg_write
        def run(pc,end):
            u.emu_start(slide+pc,end,count=28)
            assert read(UC_ARM64_REG_PC)==end,(hex(pc),hex(read(UC_ARM64_REG_PC)))
        for flag in [0,1,0]:
            put(slide+DATA+12,flag)
            for site in SCORE_GATES:
                write(UC_ARM64_REG_SP,sp);write(UC_ARM64_REG_LR,stop)
                for i in range(8):write(UC_ARM64_REG_X0+i,100+i)
                run(site,stop if flag else slide+site+4)
                growth={0x14a2f8c:96,0x14a2698:112,0x149ba88:160}.get(site,128)
                assert read(UC_ARM64_REG_SP)==sp-(0 if flag else growth)
                assert all(read(UC_ARM64_REG_X0+i)==100+i for i in range(8))
        for limits in [(0,0,0),(59,152,234),(125,250,313),(78,250,313),(0,0,0)]:
            u.mem_write(slide+DATA,struct.pack('<III',*limits))
            for site,k,op,source,dest in CUTS:
                lim=limits[k] or [65,165,250][k]
                for x in (0,lim-1,lim,lim+1,200000):
                    write(UC_ARM64_REG_W0+source,x)
                    run(site,slide+site+4)
                    if op=='cmp':
                        flags=read(UC_ARM64_REG_NZCV)
                        assert bool(flags&(1<<30))==(x==lim)
                        assert bool(flags&(1<<31))==(x<lim)
                    else:assert read(UC_ARM64_REG_W0+dest)==(x+(lim if op=='add' else -lim))&0xffffffff
        # Null and cold paths must still execute the game's first instruction
        # and forward all arguments. Warm calls must pass the native object.
        for site,flag,slot in WRAPPERS:
            for ptr,native,initialized,resolved in [(0,1,1,1),(1,0,1,1),(1,1,0,1),(1,1,1,0),(1,1,1,1)]:
                put(obj+16,obj+128 if native else 0)
                put(slide+0x3162000+slot,stop if resolved else 0)
                u.mem_write(slide+0x3162000+flag,bytes([initialized]))
                write(UC_ARM64_REG_X0,obj if ptr else 0);write(UC_ARM64_REG_X1,3)
                write(UC_ARM64_REG_SP,sp)
                warm=all((ptr,native,initialized,resolved))
                run(site,stop if warm else slide+site+4)
                assert read(UC_ARM64_REG_SP)==(sp if warm else sp-32)
                assert read(UC_ARM64_REG_X0)==(obj+128 if warm else obj if ptr else 0)
                if site==0x2ae0d0c:assert read(UC_ARM64_REG_X1)==(1 if warm else 3)
        for x in (90,100,110):
            write(UC_ARM64_REG_W8,x);run(0x14ee5c0,slide+0x14ee5c4)
            assert bool(read(UC_ARM64_REG_NZCV)&(1<<31))==(x<=100)
        run(0x14ee604,slide+0x14ee608)
        assert read(UC_ARM64_REG_W1)==100
    print('PASS 8 timing sites, 5 save/upload guards, 4 engine calls and 100% dim at two load addresses')
if __name__=='__main__':main()
