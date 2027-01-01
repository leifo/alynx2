#!/usr/bin/env python3
"""Exercise the Amiga build with amitools vamos and loopback HTTP servers."""

import argparse
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import shutil
import ssl
import subprocess
import tempfile
import threading

CPU_ERROR = "HTTPS requires a 68020"
HEADING = "Lynx 2.9.3 on Amiga"
PAGE = (
    '<!doctype html><html lang="de"><head><meta charset="utf-8">'
    f'<title>Lynx smoke test</title></head><body><h1>{HEADING}</h1>'
    '<p>Oppermänner und Überblick.</p>'
    '<script type="application/json">{"text":"Invisible script"}</script>'
    '<a href="next.html">Normal link</a></body></html>'
).encode()


class Handler(BaseHTTPRequestHandler):
    def send_page(self):
        self.send_response(200)
        self.send_header("Content-Type", "Text/HTML; charset=UTF-8")
        self.send_header("Content-Length", str(len(PAGE)))
        self.end_headers()
        self.wfile.write(PAGE)

    def do_GET(self):
        if self.request_version != "HTTP/1.1":
            self.send_error(505, "HTTP/1.1 required")
        elif self.path in ("/", "/secure"):
            self.send_response(302)
            self.send_header("Location", "/fixture" if self.path == "/" else "https://127.0.0.1:1/")
            self.send_header("Content-Length", "0")
            self.end_headers()
        elif self.path in ("/manual", "/manual.md?test=1"):
            body = b"# Manual\n\nRead the [next page](next.md).\n"
            self.send_response(200)
            mime = "text/markdown" if self.path == "/manual" else "text/plain"
            self.send_header("Content-Type", mime + "; charset=UTF-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path in ("/agent", "/override"):
            expected = ("ALynx/2.1 (AmigaOS 3; m68k) Lynx/2.9.3"
                        if self.path == "/agent" else "CustomAgent/1.0")
            if self.headers.get("User-Agent") != expected:
                self.send_error(400, "Unexpected User-Agent")
            else:
                self.send_page()
        elif self.path == "/quality":
            media = ",".join(self.headers.get_all("Accept", []))
            if ("application/x-regression;q=0.375;mxb=16384" not in media or
                    "application/x-small;q=0.001" not in media):
                self.send_error(400, "Incorrect MIME quality or size")
            else:
                self.send_page()
        elif self.path == "/fixture":
            self.send_page()
        else:
            self.send_error(404)

    def do_POST(self):
        body = self.rfile.read(int(self.headers.get("Content-Length", "0")))
        if self.path == "/form" and body == b"q=amiga":
            self.send_page()
        else:
            self.send_error(400)

    def log_message(self, fmt, *args):
        pass


@contextmanager
def serve(ssl_context=None):
    with HTTPServer(("127.0.0.1", 0), Handler) as server:
        if ssl_context:
            server.socket = ssl_context.wrap_socket(server.socket, server_side=True)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            yield server.server_port
        finally:
            server.shutdown()
            thread.join()


def invoke(cmd, *params, input_bytes=None, error=None):
    result = subprocess.run(cmd + list(params), input=input_bytes, capture_output=True, timeout=30)
    if b"open_lib: 'amissl" in result.stderr and "68000" in cmd:
        raise SystemExit("AmiSSL was opened on a 68000")
    if "bsdsocket.library=mode:off" in cmd:
        opened = b"open_lib: 'bsdsocket.library'" in result.stderr
        if error == "requires bsdsocket.library" and not opened:
            raise SystemExit("No socket open in the offline network control test")
        if opened and error != "requires bsdsocket.library":
            raise SystemExit("A local operation attempted to open bsdsocket.library")
    # The vamos console converts Amiga Latin-1 output to UTF-8.
    output = result.stdout.decode("utf-8", errors="replace")
    if error is not None:
        if not result.returncode or error not in output or HEADING in output:
            raise SystemExit(f"Expected {error!r}, got:\n{output}")
    elif result.returncode:
        raise SystemExit(output + result.stderr.decode("utf-8", errors="replace"))
    return output


def render(cmd, url, post=False):
    params = ("-post_data", url) if post else (url,)
    post_data = b"q=amiga\n---\n" if post else None
    output = invoke(cmd, "-dump", "-nolist", *params, input_bytes=post_data)
    if ("Oppermänner und Überblick." not in output or "Normal link" not in output
            or "Invisible script" in output):
        raise SystemExit(f"Unexpected dump for {url}: {output!r}")


def test_tls(cmd, work, runtime):
    key, cert = work / "loopback-key.pem", work / "loopback-cert.pem"
    subprocess.run([
        "openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "2",
        "-subj", "/CN=Lynx Loopback Test", "-addext", "subjectAltName=IP:127.0.0.1",
        "-keyout", str(key), "-out", str(cert),
    ], check=True, capture_output=True)
    subject_hash = subprocess.check_output(
        ["openssl", "x509", "-in", str(cert), "-subject_hash", "-noout"], text=True
    ).strip()
    tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls.load_cert_chain(cert, key)

    # Work in a disposable copy so the test root never modifies an installation.
    private_runtime = work / "AmiSSL"
    shutil.copytree(runtime, private_runtime)
    libs = private_runtime / "Libs"
    src = libs / "AmigaOS3"
    if src.is_dir():
        (libs / "AmiSSL").mkdir(exist_ok=True)
        shutil.copyfile(src / "amisslmaster.library", libs / "amisslmaster.library")
        for library in (src / "AmiSSL/68020-40").glob("amissl_v*.library"):
            shutil.copyfile(library, libs / "AmiSSL" / library.name)
    cmd_tls = cmd[:-2] + [
        "-V", f"AMISSL:{private_runtime}", "-a", "LIBS:AMISSL:Libs", *cmd[-2:],
    ]
    with serve(tls) as port:
        url = f"https://127.0.0.1:{port}"
        low_cpu = cmd_tls.copy()
        low_cpu[low_cpu.index("-C") + 1] = "68000"
        low_cpu[1:1] = ["-l", "libmgr:info"]
        invoke(low_cpu, "-dump", url, error=CPU_ERROR)
        print("PASS: installed AmiSSL remains unopened on 68000")
        invoke(cmd_tls, "-dump", "-nolist", url, error="certificate verification")
        shutil.copyfile(cert, private_runtime / "Certs" / f"{subject_hash}.0")
        render(cmd_tls, url)
        render(cmd_tls, f"{url}/form", post=True)
        invoke(cmd_tls, "-dump", "-nolist", f"https://localhost:{port}",
               error="certificate verification")
    print("PASS: verified HTTPS GET and POST, untrusted certificate and wrong hostname rejected")


def pp20(data):
    """Wrap a small fixture in a single literal-only PowerPacker block."""
    count = len(data) - 1
    bits = "0" + "11" * (count // 3) + format(count % 3, "02b")
    bits += "".join(format(c, "08b") for c in reversed(data))
    padding = -len(bits) % 32
    body = int(bits[::-1] + "0" * padding, 2).to_bytes((len(bits) + padding) // 8, "big")
    return b"PP20" + bytes([9, 10, 12, 13]) + body + len(data).to_bytes(3, "big") + bytes([padding])


def test_xfd(offline, work, library):
    libs = work / "libs"
    libs.mkdir()
    shutil.copyfile(library, libs / "xfdmaster.library")
    cmd = offline[:-2] + ["-a", "LIBS:PKG:libs", *offline[-2:]]
    samples = {
        "packed guide": (work / "TestGuide").read_bytes(),
        "packed.guide": (work / "latin-1.guide").read_bytes(),
        "packed.doc": (work / "Test.doc").read_bytes(),
        "packed.html": PAGE,
        "packed.md": (work / "TestMarkdown.md").read_bytes(),
        "packed.txt": b"Ordinary compressed text.\n",
        "binary.txt": b"FORM\0\0\0\x04ILBM",
    }
    for name, data in samples.items():
        (work / name).write_bytes(pp20(data))
    # A packed guide and HTML page must retain the original local base URL.
    html = invoke(cmd, "-dump", "PKG:packed.html")
    if "file:///PKG/next.html" not in html.replace("file://localhost/", "file:///"):
        raise SystemExit(f"Wrong relative link in packed HTML: {html!r}")
    render(cmd, "PKG:packed.html")
    render(cmd, "PKG:fixture.html")
    if "Ordinary compressed text." not in invoke(cmd, "-dump", "PKG:packed.txt"):
        raise SystemExit("Packed text missing")
    if "#autodoc-1" not in invoke(cmd, "-dump", "PKG:packed.doc"):
        raise SystemExit("Packed AutoDoc did not render")
    if "packed.md#code" not in invoke(cmd, "-dump", "PKG:packed.md"):
        raise SystemExit("Packed Markdown anchors failed")
    if "für Lösung häufiger Probleme" not in invoke(cmd, "-dump", "PKG:packed.guide"):
        raise SystemExit("Packed Latin-1 Guide lost accented characters")
    guide = invoke(cmd, "-dump", "PKG:packed guide")
    if "guide?node=chapter" not in guide or "Selected chapter" in guide:
        raise SystemExit(f"Packed Guide index failed: {guide!r}")
    url = "file://localhost/PKG/packed%20guide?node=chapter"
    if "Selected chapter" not in invoke(cmd, "-dump", url):
        raise SystemExit("Packed Guide chapter failed")
    invoke(cmd, "-dump", "PKG:binary.txt", error="not a text document")
    for name, data in samples.items():
        if (work / name).read_bytes() != pp20(data):
            raise SystemExit(f"Input modified: {name}")
    print("PASS: native XFD, packed text, HTML, Guide, AutoDoc, binary rejection, unchanged files")


def check_manual_and_bookmarks(cmd, package, work):
    user_list = work / "lynx_bookmarks.html"
    if (package / user_list.name).exists():
        raise SystemExit("Distribution would overwrite personal bookmarks")
    for name in ("DefaultBookmarks.html", "ALynx.guide", "ALynx-Guide.html"):
        shutil.copyfile(package / name, work / name)
    for url in ("file://localhost/PKG/ALynx.guide?node=BOOKMARKS", "PKG:ALynx-Guide.html"):
        if "Your first list" not in invoke(cmd, "-dump", "-nolist", url):
            raise SystemExit(f"Bookmark chapter missing from {url}")
    if user_list.exists():
        raise SystemExit("Reading local documents in dump mode created a bookmark file")

    def read_list():
        return invoke(cmd, "-dump", "-book", "-nolist")

    listing = read_list()
    seed = (work / "DefaultBookmarks.html").read_bytes()
    if user_list.read_bytes() != seed:
        raise SystemExit("Initial bookmark copy differs from template")
    for label in ("DuckDuckGo Lite", "amigascne.org", "Die freie Enzyklopädie",
                  "Aminet - Latest packages", "Amiga Hardware Database",
                  "Herzlich Willkommen auf www.a1k.org"):
        if listing.count(label) != 1:
            raise SystemExit(f"Missing or duplicate title in -book output: {label}")
    personal = b'<html><body><ol>\n<li><a href="https://example.org/">My own list</a></li>\n</ol></body></html>\n'
    user_list.write_bytes(personal)
    if "My own list" not in read_list() or user_list.read_bytes() != personal:
        raise SystemExit("Existing bookmarks were replaced")
    if (work / "DefaultBookmarks.html").read_bytes() != seed:
        raise SystemExit("Template modified")
    print("PASS: both manuals, offline -book, six starter titles and personal bookmarks")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("--vamos", default="vamos")
    parser.add_argument("--amissl-runtime", type=Path, help="directory with Libs/ and Certs/")
    parser.add_argument("--xfd-library", type=Path, help="native 68k xfdmaster.library")
    args = parser.parse_args()
    # AmigaDOS Version scans the stripped binary independently of -version.
    if b"\0$VER: ALynx " not in (args.package / "ALynx").read_bytes():
        raise SystemExit("Missing AmigaDOS $VER tag in ALynx")
    print("PASS: AmigaDOS $VER tag in the packaged executable")
    info = (args.package / "BUILD.txt").read_text() if (args.package / "BUILD.txt").exists() else ""
    # vamos supports 040 emulation for the soft-float 060 build.
    cpus = ("68040",) if "CPU 68060" in info else (("68020", "68040") if "CPU 68020" in info else ("68000", "68020"))
    for cpu in cpus:
        print(f"Testing the same ALynx executable on {cpu}")
        test_cpu(args, cpu)


def test_cpu(args, cpu):
    with tempfile.TemporaryDirectory() as work:
        work = Path(work)
        for name in ("ALynx", "lynx.cfg"):
            shutil.copyfile(args.package / name, work / name)
        for name in ("TestGuide", "Test.doc", "TestDisplay.html", "TestMarkdown.md"):
            shutil.copyfile(args.package / name, work / name)
        (work / "fixture.html").write_bytes(PAGE)
        (work / "test #100%.html").write_bytes(PAGE)
        (work / "local.cfg").write_text(
            "STARTFILE:file://localhost/PKG/TestDisplay.html\n"
            "HOMEPAGE:file://localhost/PKG/fixture.html\n"
            "CHARACTER_SET:iso-8859-1\n", encoding="ascii")
        cmd = [
            args.vamos, "-C", cpu, "-m", "8192", "-s", "4",
            "-V", f"PKG:{work}", "-a", "PROGDIR:PKG:", "-a", "T:PKG:", "--", "PKG:ALynx",
        ]

        # The installed OS3 AmiSSL runtime opens its own IEEE libraries.
        # Disable them for the browser-only checks, including plain HTTP.
        tls_cmd = cmd.copy()
        info = args.package / "BUILD.txt"
        if info.exists() and ", integer," in info.read_text():
            image = (work / "ALynx").read_bytes().lower()
            for lib in ("mathieeesingbas", "mathieeedoubbas", "mathieeedoubtrans"):
                if (lib + ".library").encode() in image:
                    raise SystemExit(f"Integer binary still imports {lib}")
                cmd[1:1] = ["-O", lib + ".library=mode:off"]
            print("PASS: integer executable has no IEEE library imports")
        online = cmd
        cmd = online[:-2] + ["-O", "bsdsocket.library=mode:off", "-l", "libmgr:info",
                             *online[-2:]]
        if "ALynx 2.1 RC1 / Lynx Version 2.9.3" not in invoke(cmd, "-version"):
            raise SystemExit("Incorrect Lynx version")
        print("PASS: Lynx 2.9.3 startup with a 4 KiB shell stack")
        check_manual_and_bookmarks(cmd, args.package, work)
        local_url = "file://localhost/PKG/fixture.html"
        render(cmd, local_url)
        render(cmd, "PKG:test #100%.html")
        print("PASS: local HTML, UTF-8 input, link text, and script omission")
        command = ["-dump", "-cfg=PROGDIR:local.cfg"]
        if HEADING not in invoke(cmd, *command):
            raise SystemExit("Local homepage was not used")
        if "Display Test" not in invoke(cmd, *command, "PKG:TestDisplay.html"):
            raise SystemExit("Explicit DOS file did not override the homepage")
        # Cross two refills. Check DOS calls, not just the fread size.
        line = b"1234567890" * 6 + b"\n"
        (work / "buffered.txt").write_bytes(line * 550 + b"tail-ok\n")
        traced = cmd[:-2] + ["-l", "dos:info", *cmd[-2:]]
        traced += ["-dump", "-nolist", "PKG:buffered.txt"]
        result = subprocess.run(traced, capture_output=True, timeout=30, check=True)
        reads = [r for r in result.stderr.splitlines() if b"Read(" in r and b"buffered.txt" in r]
        if sum(b", 16384)" in r for r in reads) < 3:
            raise SystemExit(f"Expected 16 KiB DOS reads, got {reads[:4]}")
        if result.stdout.count(line.rstrip()) != 550 or b"tail-ok" not in result.stdout:
            raise SystemExit("Data missing across 16 KiB refills")
        print("PASS: 16 KiB DOS refills, complete text and short final block")

        (work / "numeric.cfg").write_text(
            "HTTP_PROTOCOL:1.1\nCHARACTER_SET:iso-8859-1\nGLOBAL_MAILCAP:/PKG/test.cap\nPREFERRED_MEDIA_TYPES:all\n"
            "SUFFIX:.tst:text/html:8bit:0.75\n", encoding="ascii")
        (work / "test.cap").write_text(
            "application/x-regression; echo %s; q=0.375; mxb=16384\n"
            "application/x-small; echo %s; q=0.00001\n", encoding="ascii")
        (work / "sample.tst").write_bytes(b"<p>abc<b>def</b>ghi</p>")
        numeric = ["-cfg=PROGDIR:numeric.cfg"]
        if "abcdefghi" not in invoke(cmd, *numeric, "-dump", "PKG:sample.tst"):
            raise SystemExit("Custom suffix with fractional quality was not applied")
        for value, expected in (("1.234", "1.234"), ("2.57e-1", "0.257")):
            help_text = invoke(cmd, "-delay=" + value, "-help")
            if not any("-delay=NNN" in ln and "(" + expected + ")" in ln
                       for ln in help_text.splitlines()):
                raise SystemExit(f"Incorrect delay for {value}")
        print("PASS: decimal delays, exponent notation and SUFFIX quality")
        guide = invoke(cmd, "-dump", "PROGDIR:TestGuide")
        if "TestGuide?node=chapter" not in guide or "Selected chapter" in guide:
            raise SystemExit("Guide detection or node isolation failed")
        if "Selected chapter" not in invoke(cmd, "-dump", "file://localhost/PKG/TestGuide?node=chapter"):
            raise SystemExit("Guide node selection failed")
        sample = (
            '@database "Guide"\r\n@title "Lösungen"\r\n'
            '@node MAIN "Übersicht"\r\nfür Lösung häufiger Probleme\r\n'
            '@{"Über den Programmierer" LINK programmer}\r\n'
            'äöü ÄÖÜ ß é ñ ç å\r\n@endnode\r\n'
            '@node programmer "Über den Programmierer"\r\nGroße Grüße\r\n@endnode\r\n'
        )
        for encoding in ("latin-1", "utf-8"):
            name = encoding + ".guide"
            (work / name).write_bytes(sample.encode(encoding))
            text = invoke(cmd, "-dump", "PKG:" + name)
            for value in ("Übersicht", "für Lösung häufiger Probleme", "Über den Programmierer",
                          "äöü ÄÖÜ ß é ñ ç å", name + "?node=programmer"):
                if value not in text:
                    raise SystemExit(f"{encoding} Guide missing {value!r} in {text!r}")
            node = invoke(cmd, "-dump", f"file://localhost/PKG/{name}?node=programmer")
            if "Große Grüße" not in node:
                raise SystemExit(f"Wrong Guide node or charset: {node!r}")
        # Exercise the CR lookahead rewind and a node beyond several refills.
        data = (b'@database "Large"\r@node MAIN "Index"\r' + b"body\r" * 7000 +
                b'@endnode\r@node final "Last"\rSelected tail node\r@endnode')
        (work / "large.guide").write_bytes(data)
        node = invoke(cmd, "-dump", "file://localhost/PKG/large.guide?node=final")
        if "Selected tail node" not in node or "body" in node:
            raise SystemExit("CR-only Guide position drift")
        print("PASS: Latin-1 and UTF-8 AmigaGuide headings, body, labels and linked nodes")
        doc = invoke(cmd, "-dump", "PKG:Test.doc")
        if doc.count("#autodoc-1") != 2 or doc.count("#autodoc-2") != 1:
            raise SystemExit("AutoDoc cross-references failed")
        print("PASS: PROGDIR, AmigaDOS paths, homepage, AmigaGuide nodes and AutoDoc links")

        md = invoke(cmd, "-dump", "PKG:TestMarkdown.md")
        for value in ("Contents", "TestMarkdown.md#type-and-colour",
                      "/PKG/TestDisplay.html", "/PKG/TestGuide?node=chapter",
                      "Grüße", "<b> & **stars**", "<b>This is not bold.</b>",
                      "Right Amiga + 3"):
            if value not in md:
                raise SystemExit(f"Markdown missing {value!r} in {md!r}")
        if md.count("TestMarkdown.md#code") != 2 or "**bold text**" in md:
            raise SystemExit("Markdown headings, fragments or emphasis failed")
        if "**bold text**" not in invoke(cmd, "-source", "PKG:TestMarkdown.md"):
            raise SystemExit("Markdown source was lost")
        sample = "# One\n\n## One\n\n**word**\n"
        (work / "duplicate.MARKDOWN").write_text(sample, encoding="ascii")
        (work / "unchanged.txt").write_text(sample, encoding="ascii")
        if "#one-1" not in invoke(cmd, "-dump", "PKG:duplicate.MARKDOWN"):
            raise SystemExit("Duplicate Markdown headings or uppercase suffix failed")
        if "**word**" not in invoke(cmd, "-dump", "PKG:unchanged.txt"):
            raise SystemExit("Unexpected Markdown detection in plain text")
        print("PASS: Markdown, local links, headings, literal code, raw HTML and original source")

        invoke(cmd, "-dump", "http://127.0.0.1:1/", error="requires bsdsocket.library")
        offline_error = CPU_ERROR if cpu == "68000" else "requires bsdsocket.library"
        invoke(cmd, "-dump", "https://127.0.0.1:1/", error=offline_error)
        if cpu == "68000":
            shutil.copytree(args.package / "lynx_help", work / "lynx_help")
            if "Lynx help files" not in invoke(cmd, "-dump"):
                raise SystemExit("The local start page did not replace the HTTPS homepage")
            print("PASS: default local startup and HTTPS rejection before socket or AmiSSL open")
        else:
            startup = invoke(cmd, "-dump", error="requires bsdsocket.library")
            if "https://lite.duckduckgo.com/lite/" not in startup:
                raise SystemExit("Default startup did not request DuckDuckGo Lite")
            print("PASS: default startup requests DuckDuckGo Lite")
        print("PASS: no socket open for local files, clear error on an offline network request")
        if args.xfd_library:
            test_xfd(cmd, work, args.xfd_library)

        cmd = online
        with serve() as port:
            base = f"http://127.0.0.1:{port}/"
            render(cmd + numeric, base + "quality")
            print("PASS: HTTP Accept with fractional q, minimum q and maxbytes")
            for path in ("manual", "manual.md?test=1"):
                if base + "next.md" not in invoke(cmd, "-dump", base + path):
                    raise SystemExit(f"HTTP Markdown failed for {path}")
            print("PASS: HTTP text/markdown and .md served as text/plain")
            if cpu == "68000":
                invoke(cmd, "-dump", base + "secure", error=CPU_ERROR)
                print("PASS: HTTP redirect to HTTPS refused on 68000")
            else:
                invoke(cmd, "-dump", base.replace("http:", "https:"), error="HTTPS requires AmiSSL.")
                print(f"PASS: missing AmiSSL reports an error on {cpu}")
            render(cmd, base + "agent")
            render(cmd + ["-useragent=CustomAgent/1.0"], base + "override")
            print("PASS: ALynx User-Agent and command-line override")
            render(cmd, base)
            render(cmd, f"http://127.0.0.1:{port}/form", post=True)
        print("PASS: HTTP/1.1 GET and POST via bsdsocket.library, redirect, and MIME charset")
        if args.amissl_runtime and cpu == "68020":
            test_tls(tls_cmd, work, args.amissl_runtime)


if __name__ == "__main__":
    main()
