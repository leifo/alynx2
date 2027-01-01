"""WarpOS status line regression with a simulated Amiga locale.library."""
from emu import alloc, buf, call, cstr, hook, p, rd, sym, u, wr


def install(separator):
    # libraries/locale.h, 32-bit pointers, two-byte packing. Offer the OS
    # preference only at the library boundary. Never stub the C runtime's
    # setlocale() or force its decimal point from the test.
    assert separator in (".", ",")
    locale = alloc(256)
    empty = buf("")
    wr(locale, p(buf("test.locale")) + p(buf("english.language")))
    for offset in range(72, 136, 4):
        wr(locale + offset, p(empty))
    for offset in (96, 116):  # loc_DecimalPoint, loc_MonDecimalPoint
        wr(locale + offset, p(buf(separator)))
    if "_OpenLocale" in sym:
        hook("_OpenLocale", lambda: locale)
        hook("_CloseLocale", lambda: 0)


def verify(separator):
    # Check before formatting. On affected builds even a short URL can
    # cause a bogus allocation when the precision is misinterpreted.
    point = cstr(u(rd(call("_localeconv"), 4)))
    assert point == b".", (separator, "unexpected runtime decimal point", point)
    rows = []
    hook("_statusline", lambda s: rows.append(cstr(s)), 1)
    # Exercise Lynx user_message -> HTSprintf0 -> vbcc's actual formatter.
    # Only the final display write is intercepted. Dump alone skips it.
    for url in (b"file://localhost/PROGDIR:TestMarkdown.md",
                b"http://example.test/" + b"a" * 47,
                b"http://example.test/" + b"b" * 90):
        rows.clear()
        call("_user_message", buf("-more- %.67s"), buf(url))
        assert rows == [b"-more- " + url[:67]], (separator, rows)
    print("PASS WarpOS status line, OS decimal point", repr(separator))
