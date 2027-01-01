"""Run a trusted vlink WarpOS unit binary at C main, with only stdout emulated.

This small loader supports the EHF subset produced by kit.warpos. There is
no AmigaOS runtime. Tests must supply their own fakes for OS dependencies.
"""
from pathlib import Path
import re
import struct
import sys

from unicorn import Uc, UC_ARCH_PPC, UC_MODE_PPC32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import ppc_const as ppc


def word(value):
    return struct.pack(">I", value)


def load(cpu, exe):
    data = exe.read_bytes()
    offset = 0

    def take():
        nonlocal offset
        value = struct.unpack_from(">I", data, offset)[0]
        offset += 4
        return value

    if (take(), take()) != (1011, 0):
        raise ValueError("Expected an Amiga HUNK_HEADER")
    count = take()
    if not 3 <= count <= 128 or (take(), take()) != (0, count - 1):
        raise ValueError("Unexpected hunk range")
    sizes = [4 * (take() & 0x3fffffff) for _ in range(count)]
    address = 0x100000
    bases = []
    for size in sizes:
        bases.append(address)
        address += (size + 4095) & ~4095
    if address >= 0x1800000:
        raise ValueError("Test image exceeds the emulator memory budget")
    for base, capacity in zip(bases, sizes):
        kind = take() & 0xffff
        size = 4 * take()
        if kind not in (1001, 1002, 1003, 1257) or size > capacity:
            raise ValueError(f"Unexpected segment {kind}")
        image = bytearray(capacity)
        if kind != 1003:  # BSS
            image[:size] = data[offset:offset+size]
            offset += size
        while (tag := take()) != 1010:  # HUNK_END
            if tag != 1004:
                raise ValueError(f"Unsupported relocation {tag}")
            while (items := take()):
                target = bases[take()]
                for _ in range(items):
                    at = take()
                    addend = struct.unpack_from(">I", image, at)[0]
                    struct.pack_into(">I", image, at, (target + addend) & 0xffffffff)
        if capacity:
            cpu.mem_write(base, bytes(image))
    if offset != len(data):
        raise ValueError("Trailing EHF data")

    # vlink omits symbol tables for sections with no named symbols.
    # Get the complete hunk order from its section mapping instead.
    mapping = exe.with_suffix(".map").read_text(encoding="latin-1")
    # vlink omits ", allocated ..." for sections without padding.
    entries = re.findall(r"^  00000000 (\S+) +\(size ([0-9a-f]+)[,)]", mapping, re.M)
    sections = {name: base for (name, _), base in zip(entries, bases)}
    if (len(entries) != count or len(sections) != count or
            [int(size, 16) for _, size in entries] != sizes):
        raise ValueError("Map and executable disagree")
    symbols = {}
    for line in mapping.splitlines():
        if line.startswith("Symbols of "):
            base = sections[line[len("Symbols of "):-1]]
        m = re.match(r"  0x([0-9a-f]+) (.*?): global reloc", line)
        if m:
            symbols[m[2]] = base + int(m[1], 16)
    return symbols, sections[".tocd"] + 0x7ffe  # vlink -mrel small-data base


def run(exe, args):
    cpu = Uc(UC_ARCH_PPC, UC_MODE_PPC32 | UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(ppc.UC_CPU_PPC32_604E_V2_4)
    cpu.mem_map(0x10000, 0x2000000)
    symbols, toc = load(cpu, exe)
    output = bytearray()

    def output_call(machine, address, size, unused):
        if address == symbols["__putbuf"]:
            output.append(machine.reg_read(ppc.UC_PPC_REG_3) & 255)
        else:
            machine.reg_write(ppc.UC_PPC_REG_3, 0)
        machine.reg_write(ppc.UC_PPC_REG_PC, machine.reg_read(ppc.UC_PPC_REG_LR))

    # vbcc putchar expands inline. An empty FILE routes every byte to _putbuf.
    cpu.mem_write(symbols["_stdout"], word(0x40000))
    for name in ("__putbuf", "_fflush"):
        addr = symbols[name]
        cpu.hook_add(UC_HOOK_CODE, output_call, begin=addr, end=addr)

    argv, strings, end = 0x50000, 0x60000, 0x20000
    for i, arg in enumerate([exe.name, *args]):
        buf = arg.encode("ascii") + b"\0"
        cpu.mem_write(argv + 4*i, word(strings))
        cpu.mem_write(strings, buf)
        strings += len(buf)
    cpu.reg_write(ppc.UC_PPC_REG_1, 0x1f00000)
    cpu.reg_write(ppc.UC_PPC_REG_2, toc)
    cpu.reg_write(ppc.UC_PPC_REG_3, len(args) + 1)
    cpu.reg_write(ppc.UC_PPC_REG_4, argv)
    cpu.reg_write(ppc.UC_PPC_REG_MSR, 0x2000)
    cpu.reg_write(ppc.UC_PPC_REG_LR, end)
    try:
        cpu.emu_start(symbols["_main"], end, count=90000000)
        if cpu.reg_read(ppc.UC_PPC_REG_PC) != end:
            raise RuntimeError("Test exceeded PPC instruction limit")
    finally:
        sys.stdout.buffer.write(output)
    return int(cpu.reg_read(ppc.UC_PPC_REG_3) != 0)


if __name__ == "__main__":
    sys.exit(run(Path(sys.argv[1]), sys.argv[2:]))
