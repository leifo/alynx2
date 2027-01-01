"""Run VBPPC's NativeOpen and inspect GadTools tags at the 68k boundary."""
from collections import Counter
from emu import alloc, buf, call, hook, p, pack, rd, sym, u, wr, cstr

screen, window, font, info, visual, menu = [alloc(1024) for _ in range(6)]
wr(screen + 12, pack(">HH", 640, 256))
wr(screen + 30, b"\x0a")
wr(window + 8, pack(">HH", 640, 245))
wr(window + 50, p(alloc(256)))
wr(font + 20, pack(">HHHH", 8, 0, 8, 6))
pens = buf(pack(">12H", 0, 1, 1, 2, 1, 3, 1, 0, 3, 1, 2, 1))
wr(info, pack(">HHIIH", 2, 12, pens, font, 3))
wr(sym["_benchRuns"], p(5))
wr(sym["_PowerPCBase"], p(0x38000))
wr(0x38000 - 0x12a, p(0x33000))
for name in """OpenDevice ModeNotAvailable GetDisplayInfoData GetRGB32 LoadRGB32
    GetRGB4 SetFont SetBPen SetAPen SetDrMd GetAPen GetDrMd RectFill AddGList
    RefreshGList GT_RefreshWindow ItemAddress LYCanGoForward ScreenToFront Lock FreeAslRequest""".split():
    hook("_" + name, lambda: 0)
for name, value in dict(AllocAslRequest=alloc(256), OpenLibrary=0x50000, OpenFont=font, OpenScreenTags=screen,
                        OpenWindowTags=window, GetScreenDrawInfo=info, SetMenuStrip=1).items():
    hook("_" + name, lambda value=value: value)

def context(ptr):
    head = alloc(64)
    wr(ptr, p(head))
    return head

hook("_CreateContext", context, 1)
disabled = []
hook("_OffMenu", lambda w, item: disabled.append(item & 0xffff), 2)
seen = Counter()
buttons = []
titles = []

def run68k(power, block):
    def word(offset):
        return u(rd(block + offset, 4))
    def tags(offset, *expected):
        actual = rd(word(offset), 4 * (len(expected) + 1))
        assert actual == b"".join(p(v) for v in (*expected, 0)), (lvo, actual.hex())
    lvo = -word(4) & 0xffffffff
    seen[lvo] += 1
    result = 1
    if lvo == 126:  # GetVisualInfo
        tags(56)
        result = visual
    elif lvo == 30:  # CreateGadget
        tags(60, 0x80080040, ord("_"))
        buttons.append(cstr(u(rd(word(56) + 8, 4))))
        result = alloc(64)
    elif lvo == 48:  # CreateMenus
        tags(56)
        for i in range(80):
            entry = rd(word(52) + i * 20, 20)
            if not entry[0]:
                break
            if entry[0] == 1:
                assert not (entry[11] & 1)
                titles.append(cstr(u(entry, 2)))
        result = menu
    elif lvo == 66:  # LayoutMenus
        assert word(52) == menu and word(56) == visual
        tags(60, 0x80080043, 1)
    elif lvo == 42:  # GT_SetGadgetAttrs disables Next initially
        tags(64, 0x8003000e, 1)
    elif lvo == 60:  # AslRequestTags, cancel Open File
        t = word(56)
        assert rd(t, 16) == pack(">4I", 0x80080002, window, 0x8008002b, 1)
        assert cstr(u(rd(t + 20, 4))) == b"Open File"
        result = 0
    elif lvo == 120:  # DrawBevelBox
        tags(56, 0x80080034, visual, 0x80080033, 0)
    else:
        raise AssertionError(lvo)
    wr(block + 20, p(result))
    return 0

hook(0x33000, run68k, 2)
assert call("_NativeOpen", buf("screen")) == 1
call("_NativeUpdateScroll", 0, 200, 27)
assert call("_NativeOpenPath", alloc(1024), 1024) == 0
assert titles == [b"Project", b"Navigate", b"Settings"], titles
assert len(buttons) == 7 and buttons[:2] == [b"_Back", b"_Next"], buttons
assert disabled == [0xf821], disabled
assert seen == {126: 1, 30: 7, 48: 1, 66: 1, 42: 1, 120: 2, 60: 1}, seen
print("PASS VBPPC GadTools/ASL tags, menu titles, Next state, seven buttons and both arrow bevels")
