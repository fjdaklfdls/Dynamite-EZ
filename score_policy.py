"""Build 59 only. Apply the Lab no-record condition to the game's three
void Single Play record functions before signing. Never change saved scores.
"""
from hashlib import sha256
import struct

ORIGINAL='8478535d3103e47e158bd5eaf70a204a02567b17c20c3107c26c2116cb0d4b01'
PRACTICE=0x19b7218
# Reserve the score gates and hit comparisons immediately before __text
# and 16 zero-initialized bytes at the end of __common. Both
# fit inside the existing mappings. No new permissions or runtime code edits.
# Each entry tests the same practice flag, returning before even reading
# the player's records. Otherwise it runs the original first instruction
# and continues at the next instruction, with arguments unchanged.
# adrp x16, practice@page / ldrb w16,[x16,#0x218] / cbz w16,normal / ret
CHECK=bytes.fromhex('90cd00b0 10624839 50000034 c0035fd6')
ENTRIES=(
    ('MarkStorage.UpdateHigh', 0x976834, 0x17da3fbb, 'fc6fbaa9 41c02514'),
    ('MarkUpload.UploadAsync', 0x976a08, 0x17da3f4e, 'ff0302d1 aec02514'),
    ('NewMarkUpload.AfterPlayUploadAsync',0x97c958,0x17da2782,'ff0302d1 7ad82514'),
)

# The build-59 V2 judge inlines its three constants in both touch paths
# and in the early/late queue bounds. Keep the original operation for zero
# overrides. Only active, score-protected Dynamix rounds set nonzero values.
WINDOWS=PRACTICE+4
JUDGE=(
    (0x970c14,0x5103eab7,2), # queue lower bound
    (0x970cb0,0x1103eab5,2), # queue upper bound
    (0x9711d0,0x7101041f,0), # press perfect
    (0x9711fc,0x7102941f,1), # press good
    (0x971204,0x510296c8,1), # late good boundary
    (0x971208,0x5103eac9,2), # late miss boundary
    (0x971cb0,0x7101041f,0), # hold perfect
    (0x971cec,0x7102941f,1), # hold good
)
FIRST=0x6720-32*len(JUDGE)
NEXT_ORDER=0x9a194c
ORDER_GATE=FIRST-48
FADE_GATE=ORDER_GATE-32
MISS_FADE=0x96b100
RETIRE_RIBBON=0x96a7d8
DIM_FIELDS=((0x990054,0x990094),(0x9aa194,0x9aa1d4))

def selection_controls(data):
    # Both settings panels clamp a percentage. Keep the normal min and default.
    for compare,maximum in DIM_FIELDS:
        for addr,old,new in [(compare,0x71016d1f,0x7101951f),(maximum,0x52800b41,0x52800c81)]:
            if struct.unpack_from('<I',data,addr)[0]!=old:
                raise ValueError('Unexpected background dim setting')
            struct.pack_into('<I',data,addr,new)
    # NextOrder destroys and reconstructs the whole list, then starts a
    # selection coroutine. Use the spare byte next to the independent score
    # flag. Off (0) always passes, ready (1) consumes one tap, busy (3)
    # declines more until the display loop has seen the new layout settle.
    op=struct.unpack_from('<I',data,NEXT_ORDER)[0]
    if op!=0xd100c3ff: raise ValueError('Unexpected NextOrder entry')
    struct.pack_into('<9I',data,ORDER_GATE,0xb000cd90,0x39486611,
                     0x36000091,0x370800b1,0x52800071,0x39086611,
                     op,branch(ORDER_GATE+28,NEXT_ORDER+4),0xd65f03c0)
    struct.pack_into('<I',data,NEXT_ORDER,branch(NEXT_ORDER,ORDER_GATE))
    # HoldNScaling.LateUpdate has already judged the end here. In Practice
    # remove the separate ribbon immediately via the native cleanup block.
    # The normal 19-step miss animation repositions a detached cap relative
    # to a clock that can be retimed or moved by a seek. Hits never come here.
    op=struct.unpack_from('<I',data,MISS_FADE)[0]
    if op!=0xaa1303e0: raise ValueError('Unexpected missed hold animation')
    struct.pack_into('<6I',data,FADE_GATE,0xb000cd90,0x39486a11,0x34000051,
                     branch(FADE_GATE+12,RETIRE_RIBBON),op,branch(FADE_GATE+20,MISS_FADE+4))
    struct.pack_into('<I',data,MISS_FADE,branch(MISS_FADE,FADE_GATE))

def branch(source,target):
    delta=target-source
    assert not delta%4 and -(1<<27)<=delta<(1<<27)
    return 0x14000000 | ((delta//4)&0x3ffffff)

def add_windows(data):
    for i,(entry,op,slot) in enumerate(JUDGE):
        if struct.unpack_from('<I',data,entry)[0]!=op:
            raise ValueError('Unexpected timing instruction')
        assert (op>>10)&4095==(65,165,250)[slot]
        # x16 is unused across these sites. The register form preserves
        # the original source, destination and flags behavior.
        pos=FIRST+i*32
        assert pos>>12==0x6720>>12 and (WINDOWS+slot*4)>>12==PRACTICE>>12
        load=0xb9400000|(((WINDOWS+4*slot)&4095)//4<<10)|(16<<5)|16
        register_op=(op&0xe00003ff)|0x0b100000
        struct.pack_into('<7I',data,pos,0xb000cd90,load,0x34000070,register_op,
                         branch(pos+16,entry+4),op,branch(pos+24,entry+4))
        struct.pack_into('<I',data,entry,branch(entry,pos))

def protect_scores(original):
    if sha256(original).hexdigest()!=ORIGINAL:
        raise ValueError('Unsupported Unity player. Refusing to build without score protection.')
    data=bytearray(original)
    text=32+72+32
    common=1064+72+18*80+32
    start,size,offset=struct.unpack_from('<QQI',data,text)
    addr,length=struct.unpack_from('<QQ',data,common)
    if start!=offset or start!=0x6780 or any(data[FADE_GATE:start]) or addr+length!=PRACTICE:
        raise ValueError('Unexpected score policy layout')
    seg,size_data=struct.unpack_from('<QQ',data,1064+24)
    assert addr+length+16<=seg+size_data
    struct.pack_into('<QQI',data,text,FADE_GATE,size+start-FADE_GATE,FADE_GATE)
    struct.pack_into('<Q',data,common+8,length+16)
    add_windows(data)
    selection_controls(data)
    for i,(name,entry,branch,normal) in enumerate(ENTRIES):
        pos=0x6720+32*i
        code=CHECK+bytes.fromhex(normal)
        if data[entry:entry+4]!=code[16:20]:
            raise ValueError('Unexpected function signature for '+name)
        data[pos:pos+len(code)]=code
        struct.pack_into('<I',data,entry,branch)
    return bytes(data)
