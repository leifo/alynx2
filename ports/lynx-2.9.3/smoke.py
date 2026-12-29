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
        elif self.path == "/":
            self.send_response(302)
            self.send_header("Location", "/fixture")
            self.send_header("Content-Length", "0")
            self.end_headers()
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
        invoke(cmd, "-dump", "-nolist", url, error="HTTPS requires AmiSSL.")
        invoke(cmd_tls, "-dump", "-nolist", url, error="certificate verification")
        shutil.copyfile(cert, private_runtime / "Certs" / f"{subject_hash}.0")
        render(cmd_tls, url)
        render(cmd_tls, f"{url}/form", post=True)
        invoke(cmd_tls, "-dump", "-nolist", f"https://localhost:{port}",
               error="certificate verification")
    print("PASS: verified HTTPS GET and POST, untrusted certificate and wrong hostname rejected")
    print("PASS: missing AmiSSL reports an error")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("--vamos", default="vamos")
    parser.add_argument("--amissl-runtime", type=Path, help="directory with Libs/ and Certs/")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        work = Path(work)
        for name in ("ALynx", "lynx.cfg"):
            shutil.copyfile(args.package / name, work / name)
        for name in ("TestGuide", "Test.doc", "TestDisplay.html"):
            shutil.copyfile(args.package / name, work / name)
        (work / "fixture.html").write_bytes(PAGE)
        (work / "test #100%.html").write_bytes(PAGE)
        (work / "local.cfg").write_text(
            "STARTFILE:file://localhost/PKG/TestDisplay.html\n"
            "HOMEPAGE:file://localhost/PKG/fixture.html\n"
            "CHARACTER_SET:iso-8859-1\n", encoding="ascii")
        cmd = [
            args.vamos, "-C", "68020", "-m", "8192", "-s", "4",
            "-V", f"PKG:{work}", "-a", "PROGDIR:PKG:", "-a", "T:PKG:", "--", "PKG:ALynx",
        ]

        if "Lynx Version 2.9.3" not in invoke(cmd, "-version"):
            raise SystemExit("Incorrect Lynx version")
        print("PASS: Lynx 2.9.3 startup with a 4 KiB shell stack")
        local_url = "file://localhost/PKG/fixture.html"
        render(cmd, local_url)
        render(cmd, "PKG:test #100%.html")
        print("PASS: local HTML, UTF-8 input, link text, and script omission")
        command = ["-dump", "-cfg=PROGDIR:local.cfg"]
        if HEADING not in invoke(cmd, *command):
            raise SystemExit("Local homepage was not used")
        if "Display Test" not in invoke(cmd, *command, "PKG:TestDisplay.html"):
            raise SystemExit("Explicit DOS file did not override the homepage")
        guide = invoke(cmd, "-dump", "PROGDIR:TestGuide")
        if "TestGuide?node=chapter" not in guide or "Selected chapter" in guide:
            raise SystemExit("Guide detection or node isolation failed")
        if "Selected chapter" not in invoke(cmd, "-dump", "file://localhost/PKG/TestGuide?node=chapter"):
            raise SystemExit("Guide node selection failed")
        doc = invoke(cmd, "-dump", "PKG:Test.doc")
        if doc.count("#autodoc-1") != 2 or doc.count("#autodoc-2") != 1:
            raise SystemExit("AutoDoc cross-references failed")
        print("PASS: PROGDIR, AmigaDOS paths, homepage, AmigaGuide nodes and AutoDoc links")

        with serve() as port:
            render(cmd, f"http://127.0.0.1:{port}/")
            render(cmd, f"http://127.0.0.1:{port}/form", post=True)
        print("PASS: HTTP/1.1 GET and POST via bsdsocket.library, redirect, and MIME charset")
        if args.amissl_runtime:
            test_tls(cmd, work, args.amissl_runtime)


if __name__ == "__main__":
    main()
