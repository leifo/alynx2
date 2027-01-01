"""Offline check and summary for ALynx 0.3. Python 3, no dependencies."""
import csv
import sys
import zlib
from collections import defaultdict
from pathlib import Path

DOCS = Path(__file__).resolve().parents[1] / "Docs"
FILES = dict(HTML="UserGuide.html", AmigaGuide="ALynx.guide",
             Text="Changes293.txt", Markdown="CommonMark.md", AutoDocs="Warp3D.doc")
NAV = dict(HTML="page_down page_up link_next scrollbar_jump",
           AmigaGuide="next_node crossref back", Text="line_down line_up search end_home",
           Markdown="page_down page_up chapter", AutoDocs="entry see_also back")


def check(ok, detail):
    if not ok:
        raise ValueError(str(detail))


def report(path):
    with open(path, newline='', encoding='ascii') as f:
        rows = list(csv.DictReader(f))
    check(rows, "empty CSV")
    first = rows[0]
    target = first["target"]
    builds = {"PPC": ("GCC16-O2", "GCC16-O2-LTO", "GCC16-Os-LTO", "Storm295-O1", "vbcc-mix"),
              "SASC": ("SASC658-68000-IEEE",)}
    for cpu in ("68000", "68020", "68060"):
        builds[cpu] = ("GCC16-INT", "GCC16-FLOAT")
    builds["68000"] += ("vbcc-mix-INT",)
    check(first["build"] in builds.get(target, ()), ("target/build", target, first["build"]))
    check(first["display"] == "PAL640x256x3" and first["clock"] == "ReadEClock", "profile")
    n = int(first["runs"])
    check(n in (1, 5), "run count")
    docs = {key: (DOCS / file).read_bytes() for key, file in FILES.items()}
    groups = defaultdict(list)
    orders = defaultdict(dict)
    buffers = set()
    for r in rows:
        check(None not in r and len(r) == 36 and None not in r.values(), "CSV columns")
        check(r["version"] == "0.3", "version")
        for field in ("runs", "target", "exec", "attn_flags", "display", "cols", "rows",
                      "view_rows", "clock", "clock_hz", "build", "elapsed_us", "overhead_ticks"):
            check(r[field] == first[field], field)
        t, p, m = r["test"], r["profile"], r["metric"]
        key = (t, p, m)
        run = int(r["run"])
        doc = docs[t]
        check(FILES[t] == r["file"] and int(r["bytes"]) == len(doc)
              and int(r["crc32"], 16) == zlib.crc32(doc), key)
        groups[key].append(r)
        if not run:
            continue
        hz, ticks = int(r["clock_hz"]), int(r["ticks"])
        check(hz > 0 and int(r["us"]) == (1000000*ticks + hz//2)//hz, (key, "clock"))
        if r["target"] == "PPC" and m == "first_paint":
            check(int(r["batches"]) > 0, (key, "missing paint batch"))
        if m == "load_layout":
            idx = int(r["order"])
            check(idx not in orders[run], (key, "order"))
            orders[run][idx] = (t, p)
        if t == "AmigaGuide":
            check(p in ("ftell", "local") and r["guide_mode"] == p and not r["buffer_kib"], key)
            tells = {"load_layout": 617, "next_node": 3108}.get(m, 0)
            seeks = {"load_layout": 1, "next_node": 5}.get(m, 0)
            check(int(r["tell_calls"]) == tells and int(r["seek_calls"]) == seeks, key)
            check(int(r["ftell_calls"]) == (tells if p == "ftell" else 0), key)
        else:
            kib = int(r["buffer_kib"])
            buffers.add(kib)
            check(kib in (4, 16, 32) and p == str(kib)+"K" and not r["guide_mode"], key)
            amount = len(doc) if m == "load_layout" else 0
            check(int(r["read_bytes"]) == amount, (key, "bytes"))
            check(int(r["parser_blocks"]) == (amount+4095)//4096, (key, "blocks"))
            reads = int(r["read_calls"])
            check(reads == ((amount-1)//(kib*1024)+2 if amount else 0), (key, "RAM reads"))
    check(len(buffers) in (1, 3), "buffer set")
    expected = set()
    for t in FILES:
        for p in (["ftell", "local"] if t=="AmigaGuide" else [str(k)+"K" for k in buffers]):
            names = ["load_layout", "first_paint"]
            if t=="Markdown":
                names.append("md4c_subset")
            if t=="AmigaGuide" or p=="4K" or len(buffers)==1:
                names += NAV[t].split()
            expected.update((t, p, m) for m in names)
    check(set(groups) == expected, ("missing or extra groups", expected ^ set(groups)))
    for run in range(1, n+1):
        check(sorted(orders[run]) == list(range(1, 3+4*len(buffers))), "order")
        expected_order = []
        for j, t in enumerate(("HTML", "AmigaGuide", "Text", "Markdown", "AutoDocs")):
            if t == "AmigaGuide":
                options = ["ftell", "local"]
                offset = run-1
            else:
                options = [str(x)+"K" for x in sorted(buffers)]
                offset = run-1+j
            for q in range(len(options)):
                expected_order.append((t, options[(offset+q) % len(options)]))
        check([orders[run][i+1] for i in range(len(expected_order))] == expected_order,
              ("profile rotation", run))
    shape = {}
    for key, sample in groups.items():
        check([int(r["run"]) for r in sample] == ([1] if n==1 else [1,2,3,4,5,0]), key)
        t, p, m = key
        for r in sample:
            value = (int(r["actions"]), int(r["lines"]))
            check(value == shape.setdefault((t, m), value), (key, "layout/actions"))
        if n == 1:
            check(sample[0]["sample"] == "quick", key)
        else:
            check(sorted(r["sample"] for r in sample) ==
                  ["best","keep","keep","keep","trimmed_mean","worst"], key)
            lo = min(range(5), key=lambda i: int(sample[i]["ticks"]))
            hi = max(range(5), key=lambda i: (int(sample[i]["ticks"]), i))
            check(sample[lo]["sample"] == "best" and sample[hi]["sample"] == "worst", key)
            vals = sorted(int(r["us"]) for r in sample[:5])
            check(sorted(int(r["us"]) for r in sample if r["sample"]=="keep") == vals[1:4], key)
            check(int(sample[-1]["us"]) == (sum(vals[1:4])+1)//3, (key,"mean"))
    print(path, first["target"], first["build"], n, "run(s)", len(groups), "groups OK")
    print("  %-12s %-7s %12s %12s" % ("test","profile","load ms","Read calls"))
    for t in FILES:
        for p in (["ftell","local"] if t=="AmigaGuide" else [str(k)+"K" for k in sorted(buffers)]):
            group = groups[t,p,"load_layout"]
            print("  %-12s %-7s %12.3f %12s" % (t,p,int(group[-1]["us"])/1000,group[0]["read_calls"] or "-"))
            if t=="AmigaGuide":
                print("    5 nodes, ms %.3f" % (int(groups[t,p,"next_node"][-1]["us"])/1000))
    return shape


if __name__ == "__main__":
    if len(sys.argv)<2:
        sys.exit("python3 CheckCSV.py results.csv [more.csv ...]")
    baseline = {}
    for name in sys.argv[1:]:
        try:
            for key, value in report(name).items():
                check(value == baseline.setdefault(key, value), (key, "layout/actions differ across builds"))
        except (ValueError, TypeError, KeyError, OSError, csv.Error) as exc:
            sys.exit("%s failed, %s" % (name, exc))
