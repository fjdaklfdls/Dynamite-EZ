"""Build the renderer optimization only for the byte-verified ARM64 player."""
import hashlib
from pathlib import Path
import subprocess

PLAYER='5bfb849bda43bbdf756cd6862f228a21e0214a234436f03342015958a885ddbf'
FRAME='79c6ac61fa2cfa413e9c42e6b1bdb4ba9d090f6777ad51814fff959c4f1f05e6'
BASE=0x14ff944
TEXT_DELTA=0x4000
SPANS=((0x14ff944,0x14ff964),(0x14ff984,0x14ffa08),
       (0x14fff10,0x14fff58),(0x14fff6c,0x14fff70),(0x14fffa0,0x14fffa4),
       (0x14fffd0,0x14fffd4),(0x15002e0,0x15002f8))

def assemble(folder,bin_dir,ext):
    obj=folder/'frame.o'
    raw=folder/'frame.bin'
    source=Path(__file__).resolve().parent/'native/frame.S'
    subprocess.run([bin_dir/('clang'+ext),'--target=aarch64-linux-android26','-c',source,'-o',obj],check=True)
    subprocess.run([bin_dir/('llvm-objcopy'+ext),'-O','binary','--only-section=.text',obj,raw],check=True)
    block=raw.read_bytes()
    if hashlib.sha256(block).hexdigest()!=FRAME:
        raise ValueError('Unexpected renderer instructions. Check frame.S and the NDK version.')
    return block

def optimize(original,block):
    if hashlib.sha256(original).hexdigest()!=PLAYER or hashlib.sha256(block).hexdigest()!=FRAME:
        raise ValueError('Unknown player or frame code')
    data=bytearray(original)
    for start,end in SPANS:
        data[start-TEXT_DELTA:end-TEXT_DELTA]=block[start-BASE:end-BASE]
    if len(data)!=len(original):raise ValueError('Renderer span length mismatch')
    from engine import extend
    return extend(data)
