"""Run the compiled chart positioning method through its first Unity speed write."""
from itertools import product
import math
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

import lief
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (
    UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2,
    UC_ARM64_REG_PC, UC_ARM64_REG_SP,
)

if not __debug__:
    raise RuntimeError("Keep assertions enabled")
path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name("build.ipa")
with ZipFile(path) as ipa:
    module = lief.MachO.parse(ipa.read("Payload/dynamite.app/Frameworks/ChartLab.dylib"))
image = module.at(0)
symbols = {s.name: s.value for s in image.symbols}
cpu = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
for seg in image.segments:
    if seg.name == "__LINKEDIT":
        continue
    cpu.mem_map(seg.virtual_address, seg.virtual_size)
    cpu.mem_write(seg.virtual_address, bytes(seg.content))

# Give the method one dummy note. Mock only Unity's field/list accessors.
obj, stubs, stack = 0x200000, 0x201000, 0x210000
cpu.mem_map(obj, stack - obj)
def write(address, fmt, *values):
    cpu.mem_write(address, struct.pack("<" + fmt, *values))

def ivar(name):
    slot = symbols["_OBJC_IVAR_$_DTLab." + name]
    return obj + struct.unpack("<I", cpu.mem_read(slot, 4))[0]

functions = ["class_get_field_from_name", "field_static_get_value", "object_get_class",
             "field_get_value", "array_length", "gchandle_get_target", "field_static_set_value"]
for i, name in enumerate(functions):
    write(symbols["_" + name], "Q", stubs + i*4)
    write(stubs + i*4, "I", 0xd65f03c0)  # ret
write(symbols["_notesClass"], "Q", 1)
write(symbols["_flowField"], "Q", 77)
write(ivar("count"), "i", 1)
write(ivar("hNotes"), "I", 1)

def unity(uc, address, size, data):
    name = functions[(address - stubs)//4]
    if name == "field_static_get_value":
        write(uc.reg_read(UC_ARM64_REG_X1), "Q", 1)
    elif name == "field_get_value":
        write(uc.reg_read(UC_ARM64_REG_X2), "Q", 1)
    else:
        uc.reg_write(UC_ARM64_REG_X0, 1)

stop = stubs + functions.index("field_static_set_value")*4
cpu.hook_add(UC_HOOK_CODE, unity, begin=stubs, end=stop-1)
cases = 0
for custom, base, rate, flow, window in product(
        (1, 0), (1.30, 0.75, 1.0, 1.15), (1., .5, 2.), (1., .25, 1.25, 4.), (1., .25, .9, 2.)):
    write(ivar("customRun"), "B", custom)
    write(ivar("baseSpeed"), "f", base)
    write(ivar("settings"), "dddiii", rate, window, flow, 1, 1, 0)
    cpu.reg_write(UC_ARM64_REG_SP, stack)
    cpu.reg_write(UC_ARM64_REG_X0, obj)
    cpu.reg_write(UC_ARM64_REG_X2, 0)
    cpu.emu_start(symbols["-[DTLab positionChart:preview:]"], stop, count=1000)
    assert cpu.reg_read(UC_ARM64_REG_PC) == stop and cpu.reg_read(UC_ARM64_REG_X0) == 77
    speed, = struct.unpack("<f", cpu.mem_read(cpu.reg_read(UC_ARM64_REG_X1), 4))
    scale, = struct.unpack("<d", cpu.mem_read(ivar("map"), 8))
    effective = speed * scale * rate
    assert math.isclose(effective, base * flow, rel_tol=1e-6), (
        "Custom" if custom else "Practice", base, rate, flow, window, effective)
    cases += 1
print("PASS", cases, "ARM64 Custom and Practice scroll checks")
