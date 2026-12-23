#!/usr/bin/env python3
"""Exercise the Amiga ANSI curses UI using a real pseudo-terminal in vamos."""
import argparse
import http.server
import os
import pathlib
import pty
import select
import shutil
import ssl
import subprocess
import tempfile
import threading
import time
import urllib.parse
import errno

parser = argparse.ArgumentParser()
parser.add_argument("--vamos", default="vamos")
parser.add_argument("--amissl-runtime", type=pathlib.Path,
                    help="Optional official AmiSSL OS3 runtime for the HTTPS test")
args = parser.parse_args()
root = pathlib.Path(__file__).resolve().parent.parent
binary = root / "build-gcc/ALynx"

def exercise(base, url, label, submit_form=False, follow_mail_link=False):
    master, slave = pty.openpty()
    process = subprocess.Popen(base + [url], cwd=root, stdin=slave,
                               stdout=slave, stderr=slave)
    os.close(slave)
    output = bytearray()

    def await_text(expected, seconds=30):
        end = time.monotonic() + seconds
        start = len(output)
        while time.monotonic() < end:
            if select.select([master], [], [], 0.1)[0]:
                try:
                    chunk = os.read(master, 8192)
                except OSError as exc:
                    if exc.errno == errno.EIO:
                        break
                    raise
                if not chunk:
                    break
                output.extend(chunk)
                if expected in output[start:]:
                    return
            if process.poll() is not None:
                break
        raise AssertionError(f"Missing {expected!r}; returncode={process.poll()}")

    def send(key):
        os.write(master, key)

    try:
        await_text(b"ORIGINAL")
        if submit_form:
            send(b"amiga demo\t")
        send(b"\r")
        await_text(b"DESTINATION")
        if follow_mail_link:
            send(b"\r")
            await_text(b"Mail link: archive@example.invalid")
        if not submit_form or follow_mail_link:
            # Browser history/back command (Amiga RAW CSI cursor-left).
            send(b"\x9bD")
            await_text(b"ORIGINAL")
        send(b"q")
        await_text(b"quit? [Y]")
        send(b"y")
        if process.wait(timeout=10) != 0:
            raise AssertionError("Nonzero exit")
        if follow_mail_link:
            steps = "submit form, show mail address, back, quit"
        else:
            steps = "submit form, render response, quit" if submit_form else "render, follow, back, quit"
        print(f"PASS: interactive {label}: {steps}")
    except Exception:
        print(output.decode("latin1"))
        raise
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()
        os.close(master)

def page(title, link=None):
    anchor = f'<p><a href="{link}">Open second page</a></p>' if link else ''
    return f'<html><head><title>{title}</title></head><body><h1>{title}</h1>{anchor}</body></html>'

with tempfile.TemporaryDirectory() as temp_dir:
    temp = pathlib.Path(temp_dir)
    shutil.copyfile(root / "src_alynx/distr/ALynx/lynx.cfg", temp / "lynx.cfg")
    (temp / "first.html").write_text(page("ORIGINAL VIEW", "file://localhost/TEST:second.html"))
    (temp / "second.html").write_text(page("DESTINATION VIEW"))
    base = [args.vamos, "-C", "68020", "-m", "8192", "-s", "4", "--raw-console",
            "-V", f"TEST:{temp}", "--", str(binary), "-cfg=TEST:lynx.cfg",
            "-term=ansi"]
    exercise(base, "file://localhost/TEST:first.html", "local HTML")

    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path == "/":
                body = page("ORIGINAL VIEW", "/second.html").encode("ascii")
            elif self.path in ("/form", "/form-redirect", "/form-mail"):
                action = self.path.replace("/form", "/search", 1)
                body = page("ORIGINAL VIEW").replace(
                    "</body>",
                    f'<form method="post" action="{action}">'
                    '<input type="text" name="q" size="24">'
                    '<input type="submit" value="Search"></form></body>'
                ).encode("ascii")
            elif self.path == "/second.html":
                body = page("DESTINATION VIEW").encode("ascii")
            else:
                self.send_error(404)
                return
            self.send_page(body)

        def do_POST(self):
            if self.path not in ("/search", "/search-redirect", "/search-mail"):
                self.send_error(404)
                return
            length = int(self.headers["Content-Length"])
            body = self.rfile.read(length)
            fields = urllib.parse.parse_qsl(body.decode("ascii"), strict_parsing=True)
            if (self.headers.get_content_type() != "application/x-www-form-urlencoded"
                    or len(body) != length or fields != [("q", "amiga demo")]):
                self.send_error(400, "Incorrect form type or body")
                return

            # Catch bytes after Content-Length, including a stray CRLF.
            previous_timeout = self.connection.gettimeout()
            self.connection.settimeout(0.1)
            try:
                extra = self.rfile.peek(1)
            except TimeoutError:
                extra = b""
            finally:
                self.connection.settimeout(previous_timeout)
            if extra:
                self.send_error(400, "Unexpected bytes after the form body")
                return

            if self.path == "/search-redirect":
                self.send_response(303)
                self.send_header("Location", "/second.html")
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            link = "mailto:archive@example.invalid?subject=Test" if self.path == "/search-mail" else None
            self.send_page(page("DESTINATION VIEW", link).encode("ascii"))

        def send_page(self, body):
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        def log_message(self, fmt, *values):
            pass

    with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            http_origin = f"http://127.0.0.1:{server.server_port}"
            exercise(base, http_origin + "/", "HTTP")
            exercise(base, http_origin + "/form", "HTTP POST", submit_form=True)
            exercise(base, http_origin + "/form-mail", "mail link in HTTP POST results",
                     submit_form=True, follow_mail_link=True)
        finally:
            server.shutdown()
            thread.join()

    if args.amissl_runtime:
        runtime = args.amissl_runtime.resolve()
        source = runtime / "Libs/AmigaOS3"
        libs = temp / "Libs"
        (libs / "AmiSSL").mkdir(parents=True)
        shutil.copyfile(source / "amisslmaster.library", libs / "amisslmaster.library")
        cpu_libs = list((source / "AmiSSL/68020-40").glob("amissl_v*.library"))
        if not cpu_libs:
            raise SystemExit("Cannot find AmiSSL's 68020-40 runtime")
        for library in cpu_libs:
            shutil.copyfile(library, libs / "AmiSSL" / library.name)

        def openssl(*command):
            subprocess.run(["openssl", *map(str, command)], check=True,
                           stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)

        cakey, capem = temp / "ca.key", temp / "ca.pem"
        openssl("req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", cakey,
                "-out", capem, "-days", "2", "-subj", "/CN=ALynx interactive CA",
                "-addext", "basicConstraints=critical,CA:TRUE",
                "-addext", "keyUsage=critical,keyCertSign,cRLSign")
        key, csr, pem, ext = (temp / n for n in ("server.key", "server.csr", "server.pem", "server.ext"))
        openssl("req", "-newkey", "rsa:2048", "-nodes", "-keyout", key,
                "-out", csr, "-subj", "/CN=localhost")
        ext.write_text("subjectAltName=DNS:localhost\nextendedKeyUsage=serverAuth\n"
                       "basicConstraints=CA:FALSE\nkeyUsage=digitalSignature,keyEncipherment\n")
        openssl("x509", "-req", "-in", csr, "-CA", capem, "-CAkey", cakey,
                "-CAcreateserial", "-out", pem, "-days", "1", "-extfile", ext)
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(pem, key)
        context.minimum_version = ssl.TLSVersion.TLSv1_2
        # HTTPServer normally closes the socket directly. Send TLS close_notify.
        class TLSHTTPServer(http.server.ThreadingHTTPServer):
            def get_request(self):
                raw, address = super().get_request()
                raw.settimeout(15)
                try:
                    return context.wrap_socket(raw, server_side=True), address
                except Exception:
                    raw.close()
                    raise
            def shutdown_request(self, request):
                try:
                    raw = request.unwrap()
                except OSError:
                    request.close()
                else:
                    raw.close()

        tls_base = base[:base.index("--")] + [
            "-V", f"AMISSL:{runtime}", "-a", "LIBS:TEST:Libs",
            "--set-var", "ALYNX_CA_FILE=TEST:ca.pem"] + base[base.index("--"):]
        with TLSHTTPServer(("127.0.0.1", 0), Handler) as server:
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                https_origin = f"https://localhost:{server.server_port}"
                exercise(tls_base, https_origin + "/", "verified HTTPS")
                exercise(tls_base, https_origin + "/form", "HTTPS POST", submit_form=True)
                exercise(tls_base, https_origin + "/form-redirect",
                         "HTTPS POST followed by 303 redirect", submit_form=True)
            finally:
                server.shutdown()
                thread.join()
