"""Offline ARM64 check for the score policy used by Lab build 59. Needs unicorn."""
import hashlib, os
import struct
from pathlib import Path
from zipfile import ZipFile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM
from unicorn.arm64_const import UC_ARM64_REG_PC,UC_ARM64_REG_LR,UC_ARM64_REG_SP,UC_ARM64_REG_X0,UC_ARM64_REG_NZCV
from score_policy import ENTRIES,PRACTICE,protect_scores,JUDGE,FIRST,WINDOWS

unity='Payload/dynamite.app/Frameworks/UnityFramework.framework/UnityFramework'
with ZipFile(Path(os.getenv('DYNAMITE_DIR',Path.cwd()))/'Dynamite-SilentLogo.ipa') as z:
    original=z.read(unity)
with ZipFile(Path(__file__).with_name('build.ipa')) as z:
    binary=z.read(unity)
assert binary==protect_scores(original)
changed=bytearray(original)
changed[0]=0
try:protect_scores(changed)
except ValueError: pass
else:raise AssertionError('Unrecognized game was accepted')
for name,start,*_ in ENTRIES:
    for slide in [0,0x103808000]:
        for practice in [True,False]:
            cpu=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
            cpu.mem_map(slide,0x1a10000)
            cpu.mem_write(slide+0x6720,binary[0x6720:0x6780])
            cpu.mem_write(slide+start,binary[start:start+4])
            sp=slide+0x1a00000
            cpu.reg_write(UC_ARM64_REG_SP,sp)
            cpu.reg_write(UC_ARM64_REG_LR,slide+0x1000)
            for i in range(8):cpu.reg_write(UC_ARM64_REG_X0+i,500+i)
            cpu.mem_write(slide+PRACTICE,bytes([practice]))
            stop=slide+(0x1000 if practice else start+4)
            cpu.emu_start(slide+start,stop,count=12)
            assert cpu.reg_read(UC_ARM64_REG_PC)==stop
            assert cpu.reg_read(UC_ARM64_REG_SP)==sp-(0 if practice else 96 if name=='MarkStorage.UpdateHigh' else 128)
            assert all(cpu.reg_read(UC_ARM64_REG_X0+i)==500+i for i in range(8))
    print('PASS',name,'blocked in practice, original entry in normal play at both load addresses')

for slide in [0,0x103808000]:
    cpu=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
    cpu.mem_map(slide,0x1a10000)
    cpu.mem_write(slide+FIRST,binary[FIRST:0x6780])
    for entry,op,slot in JUDGE:
        cpu.mem_write(slide+entry,binary[entry:entry+4])
        for thresholds in [(0,0,0),(59,152,234),(78,250,313),(125,250,313),(67,174,268)]:
            cpu.mem_write(slide+WINDOWS,struct.pack('<3I',*thresholds))
            expected=thresholds[slot] or (65,165,250)[slot]
            source=(op>>5)&31
            dest=op&31
            for value in (expected-1,expected,expected+1,9999):
                cpu.reg_write(UC_ARM64_REG_X0+source,value)
                cpu.reg_write(UC_ARM64_REG_NZCV,0x90000000)
                cpu.emu_start(slide+entry,slide+entry+4,count=10)
                assert cpu.reg_read(UC_ARM64_REG_PC)==slide+entry+4
                flags=cpu.reg_read(UC_ARM64_REG_NZCV)
                if dest==31:
                    assert flags==(0x80000000 if value<expected else 0x60000000 if value==expected else 0x20000000)
                else:
                    assert flags==0x90000000
                    assert cpu.reg_read(UC_ARM64_REG_X0+dest)==(value+(-expected if op&0x40000000 else expected))&0xffffffff
print('PASS Dynamite and Dynamix press, hold and queue boundaries at both load addresses')

from score_policy import FADE_GATE, NEXT_ORDER, MISS_FADE, RETIRE_RIBBON, DIM_FIELDS
for slide in [0,0x103808000]:
    cpu=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
    cpu.mem_map(slide,0x1a10000)
    cpu.mem_write(slide+FADE_GATE,binary[FADE_GATE:0x6780])
    for site in (NEXT_ORDER,MISS_FADE):
        cpu.mem_write(slide+site,binary[site:site+4])
    for mode in (0,1):
        cpu.mem_write(slide+PRACTICE,bytes([1,mode,1,0]))
        for n in range(50):
            sp=slide+0x1a00000
            cpu.reg_write(UC_ARM64_REG_SP,sp)
            cpu.reg_write(UC_ARM64_REG_LR,slide+0x1000)
            stop=slide+(0x1000 if mode and n else NEXT_ORDER+4)
            cpu.emu_start(slide+NEXT_ORDER,stop,count=12)
            assert cpu.reg_read(UC_ARM64_REG_PC)==stop
            assert cpu.reg_read(UC_ARM64_REG_SP)==sp-(0 if mode and n else 48)
            assert cpu.mem_read(slide+PRACTICE,4)==bytes([1,3 if mode else 0,1,0])
        cpu.mem_write(slide+PRACTICE+2,bytes([mode]))
        stop=slide+(RETIRE_RIBBON if mode else MISS_FADE+4)
        cpu.emu_start(slide+MISS_FADE,stop,count=10)
        assert cpu.reg_read(UC_ARM64_REG_PC)==stop
    for compare,maximum in DIM_FIELDS:
        cpu.mem_write(slide+compare,binary[compare:maximum+4])
        for value in range(25,121):
            cpu.reg_write(UC_ARM64_REG_X0+8,value)
            cpu.emu_start(slide+compare,slide+compare+8,count=2)
            assert cpu.reg_read(UC_ARM64_REG_PC)==slide+(maximum if value>100 else compare+8)
        cpu.emu_start(slide+maximum,slide+maximum+4,count=1)
        assert cpu.reg_read(UC_ARM64_REG_X0+1)==100
print('PASS both dim panels, rapid Sort By, and Practice-only hold retirement')
