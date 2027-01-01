"""Run two PPC draw commands in a single real 68k callback with mock graphics."""
from emu import *
from unicorn.m68k_const import *

m = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
m.ctl_set_cpu_model(4)  # See startup.py for Unicorn's 68060 index.
m.mem_map(0, 0x800000)
m.mem_write(base[0], bytes(segs[0]))
gfx, power, rp = 0x56000, 0x38000, 0x60000
for name, value in [('_GfxBase', gfx), ('_PowerPCBase', power), ('_RPort', rp)]:
    wr(sym[name], p(value))
wr(power - 298, p(0x33000))
rects = []
transfers = []


def graphics(cpu68, addr, size, data):
    assert cpu68.reg_read(UC_M68K_REG_A1) == rp
    if addr == gfx - 306:  # RectFill
        rects.append(tuple(cpu68.reg_read(UC_M68K_REG_D0 + i) for i in range(4)))


for offset in (342, 354, 306):
    addr = gfx - offset
    m.mem_write(addr, b'\x4e\x75')
    m.hook_add(UC_HOOK_CODE, graphics, begin=addr, end=addr)


def run68k(lib, pp):
    code = u(rd(pp, 4))
    count, data = u(rd(pp + 20, 4)), u(rd(pp + 52, 4))
    assert lib == power and code == sym['_Paint68']
    assert count == 2 and data == u(rd(pp + 24, 4))
    transfers.append(count)
    m.mem_write(data, rd(data, 32 + 32 * count))
    m.reg_write(UC_M68K_REG_D0, count)
    m.reg_write(UC_M68K_REG_D1, data)
    m.reg_write(UC_M68K_REG_A0, data)
    m.reg_write(UC_M68K_REG_A7, 0x7f0000)
    m.mem_write(0x7f0000, p(end))
    m.emu_start(code, end, count=1000)
    assert m.reg_read(UC_M68K_REG_PC) == end
    ack = m.reg_read(UC_M68K_REG_D0)
    assert ack == 0x414c5932
    wr(pp + 20, p(ack))
    return 0


hook(0x33000, run68k, 2)
expected = [(0, 4, 639, 12), (5, 20, 40, 35)]
for rect in expected:
    call('_PaintClear', 2, *rect)
assert not transfers
call('_PaintEnd')
assert transfers == [2] and rects == expected
assert u(rd(sym['_paint_direct'], 4)) == 0
print("PASS ALynxPPC two rectangles in one 68k callback")
