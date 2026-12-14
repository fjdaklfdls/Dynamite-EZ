"""Build-81 ARM64 extensions. frame.optimize validates the full input SHA first.
All instructions are fixed at build time. Runtime writes only the 3 data words.
"""
import struct
CODE=0x2df32d0
DATA=0x337dbd0
MARKER=b'EZRATE04'
CUTS=((0x14836d4,2,'sub',20,24),(0x1483788,2,'add',20,20),
      (0x148d974,0,'cmp',21,31),(0x148d9b8,1,'cmp',21,31),
      (0x148d9c8,1,'sub',22,8),(0x148d9e0,2,'sub',22,8),
      (0x14821a4,0,'cmp',26,31),(0x14821fc,1,'cmp',26,31))
# All have a void return type. Keep normal score handling byte-for-byte
# after executing the relocated prologue. A single data flag protects
# Practice, Custom, native results and retries until the selection scene.
SCORE_GATES=(0x14a2f8c,0x14a2698,0x149b1a0,0x149ba88,0x14dd2d8)
# Behaviour.isActiveAndEnabled, GameObject.SetActive, activeSelf, activeInHierarchy
WRAPPERS=((0x2add72c,0x9f4,0xa08),(0x2ae0d0c,0xa65,0xac8),
          (0x2ae0dc8,0xa66,0xad0),(0x2ae0e74,0xa67,0xad8))

def branch(pc,target,link=False):
    delta=target-pc
    assert -(1<<27)<=delta<1<<27 and delta%4==0
    return (0x94000000 if link else 0x14000000)|((delta//4)&0x3ffffff)

def page(pc,dst,reg):
    off=(dst>>12)-(pc>>12)
    return 0x90000000|reg|((off&3)<<29)|(((off>>2)&0x7ffff)<<5)

def extend(data):
    def read(pc):return struct.unpack_from('<I',data,pc-0x4000)[0]
    def patch(pc,x):struct.pack_into('<I',data,pc-0x4000,x)
    def get(at):return struct.unpack_from('<Q',data,at)[0]
    def put(at,x):struct.pack_into('<Q',data,at,x)
    # UI1SettingsPanel.AddBGDim slider and its upper clamp, in percent.
    assert read(0x14ee5c0)==0x71016d1f and read(0x14ee604)==0x52800b41
    patch(0x14ee5c0,read(0x14ee5c0)+(10<<10))
    patch(0x14ee604,read(0x14ee604)+(10<<5))
    code=bytearray(MARKER)
    def emit(*words):code.extend(struct.pack('<%dI'%len(words),*words))
    def here():return CODE+len(code)
    for site,k,op,src,dest in CUTS:
        # Zero means original timing, including ordinary and AUTO play.
        # x16 is dead at each site. Keep all original conditional branches.
        val=(65,165,250)[k]
        tail=(src<<5)|dest
        assert read(site)==({'cmp':0x71000000,'sub':0x51000000,'add':0x11000000}[op]|(val<<10)|tail)
        patch(site,branch(site,here()))
        emit(page(here(),DATA,16),0xb9400210|(((DATA&4095)//4+k)<<10),
             0x35000050,0x52800010|(val<<5),
             {'cmp':0x6b100000,'sub':0x4b100000,'add':0x0b100000}[op]|tail)
        emit(branch(here(),site+4))
    for site in SCORE_GATES:
        orig=read(site)
        assert orig in (0xa9ba7bfd,0xd101c3ff,0xd10203ff,0xd10283ff)
        patch(site,branch(site,here()))
        emit(page(here(),DATA,16),0xb9400210|((((DATA&4095)+12)//4)<<10),
             0x34000050,0xd65f03c0,orig)             # cbz w16,original / ret
        emit(branch(here(),site+4))
    for site,flag,slot in WRAPPERS:
        # Leave the entire original slow path intact for first use, null /
        # destroyed objects and unavailable icalls. No object cache.
        setter=site==0x2ae0d0c
        orig=read(site)
        patch(site,branch(site,here()))
        slow=here()+4*(10+int(setter))
        def cbz(reg):return 0xb4000000|(((slow-here())//4)<<5)|reg
        emit(cbz(0),0xf9400810)                     # ldr x16,[x0,#16]
        emit(cbz(16))
        emit(page(here(),0x3162000,17),0x39400228|(flag<<10))
        emit(0x36000008|(((slow-here())//4)<<5))   # tbz w8,0,slow
        emit(0xf9400231|((slot//8)<<10))           # resolved icall
        emit(cbz(17),0xaa1003e0)
        if setter:emit(0x12000021)                  # and w1,w1,#1
        emit(0xd61f0220)                           # br x17
        assert here()==slow
        emit(orig,branch(here()+4,site+4))
    # Keep the already validated Transform only between reading and writing
    # this note's position. No SetActive or hierarchy change in this range.
    # w19 holds a known constant outside this block. Restore it at the join.
    assert read(0x14ffa78)==branch(0x14ffa78,0x2aeb4c4,True)
    assert read(0x14ffcb0)==branch(0x14ffcb0,0x2adde6c,True)
    patch(0x14ffa78,branch(0x14ffa78,here(),True))
    emit(0xaa0003f3,branch(here()+4,0x2aeb4c4))      # mov x19,x0
    patch(0x14ffca8,0xaa1303e0)                    # mov x0,x19
    patch(0x14ffcac,read(0x14ff938))
    patch(0x14ffcb0,branch(0x14ffcb0,0x14ffcb8))
    # Preserve all existing virtual addresses, alignment and file mappings.
    # Append RX code before the next segment, extend only the zeroed RW tail.
    insert=CODE-0x4000
    stride=0x4000
    ph=64
    assert len(code)<0x1000-(CODE&4095)
    assert get(ph+2*56+16)+get(ph+2*56+32)==CODE
    assert get(ph+4*56+16)+get(ph+4*56+40)==DATA
    assert get(ph+3*56+8)==insert
    for i in range(10):
        p=ph+56*i
        if get(p+8)>=insert:put(p+8,get(p+8)+stride)
        if i==2:
            for at in (p+32,p+40):put(at,get(at)+len(code))
        if i==4:put(p+40,get(p+40)+16)
    sh=get(40)
    for p in range(sh,sh+29*64,64):
        if get(p+24)>=insert:put(p+24,get(p+24)+stride)
        if get(p+16)+get(p+32)==DATA:put(p+32,get(p+32)+16)
    put(40,sh+stride)
    data[insert:insert]=code.ljust(stride,b'\0')
    return data
