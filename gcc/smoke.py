#!/usr/bin/env python3
"""Headless native executable smoke tests using amitools vamos."""
import argparse
import pathlib
import re
import subprocess
import tempfile
import shutil
import socket
import threading

parser = argparse.ArgumentParser()
parser.add_argument("--vamos", default="vamos")
args = parser.parse_args()
root = pathlib.Path(__file__).resolve().parent.parent
binary = root / "build-gcc/ALynx"
tags = re.findall(rb"\0\$VER: ALynx (\d+\.\d+) \(\d{2}\.\d{2}\.\d{4}\)\0",
                  binary.read_bytes())
if len(tags) != 1:
    raise SystemExit("Expected one AmigaDOS $VER tag in ALynx")
release_line = b"ALynx " + tags[0]
with tempfile.TemporaryDirectory() as temp:
    temp = pathlib.Path(temp)
    shipped_cfg = (root / "src_alynx/distr/ALynx/lynx.cfg").read_text(encoding="latin-1")
    local_cfg = re.sub(r"(?m)^HOMEPAGE:.*$", "HOMEPAGE:", shipped_cfg)
    (temp / "lynx.cfg").write_text(local_cfg, encoding="latin-1")
    (temp / "test.html").write_text(
        '<html><head><title>ALynx smoke test</title></head>'
        '<body><h1>ALynx GCC</h1><p>Native build smoke OK</p>'
        '<a href="example.html">Link</a></body></html>\n', encoding="ascii")
    (temp / "utf8.html").write_text(
        '<html><head><meta charset="UTF-8"><title>UTF-8 test</title></head>'
        '<body><p>Oppermänner Überblick Südstrand Straße – fertig</p>'
        '<script type="application/json">{ "hidden": "<a href=ignored>INVISIBLE</a> &nbsp;" }'
        '</SCRIPT ><p>Visible after script</p>'
        '<script>UNTERMINATED', encoding="utf-8")
    (temp / "entities.html").write_text(
        '<html><body><p>Names: &Auml; &Ouml; &Uuml; &szlig;.</p>'
        '<p>Punctuation: left &mdash; right &ndash; end.</p>'
        '<p>Aliases: &die; &macr;.</p></body></html>', encoding="ascii")
    (temp / "page #100%.html").write_text(
        '<html><body><p>Local file with an escaped name.</p>'
        '<a href="./test.html">Sibling document</a></body></html>\n', encoding="ascii")
    (temp / "Manual test.guide").write_text(
        '@database "Manual test"\n@title "Test Guide"\n'
        '@node Main "Guide contents"\n'
        '@{"Open the chapter" LINK chapter}\n'
        '@{"Read the next guide" LINK Other.guide/top}\n'
        '@endnode\n@node CHAPTER "Original node title"\n'
        '@title "Chapter heading"\nChapter-only body & <angle brackets>.\n'
        '@endnode\n', encoding="ascii")
    (temp / "Other.guide").write_text(
        '@database "Other"\n@node Main "Other contents"\n@endnode\n'
        '@node TOP "Other chapter"\nCross-guide destination.\n@endnode\n',
        encoding="ascii")
    (temp / "Guide notes").write_bytes(
        b'\r\n@DaTaBaSe "Guide notes"\r\n'
        b'@node Main "Detected guide"\r\n'
        b'@{"Jump within the guide" LINK chapter}\r\n'
        b'@{"Open another guide" LINK "Another guide.txt/top"}\r\n'
        b'@endnode\r\n'
        b'@node chapter "Detected chapter"\r\n'
        b'Selected node in a guide without an extension.\r\n@endnode\r\n')
    (temp / "Another guide.txt").write_text(
        '@database "Another guide"\n@node Main "Another guide contents"\n@endnode\n'
        '@node top "Cross-guide chapter"\nGuide with a text extension.\n@endnode\n',
        encoding="ascii")
    (temp / "Database notes").write_text(
        '@database example\nThis is the header of an ordinary note.\n',
        encoding="ascii")
    (temp / "sample.doc").write_bytes(
        b"TABLE OF CONTENTS\r\n\r\nsample.library/Open\r\nsample.library/Close\r\n"
        b"\fsample.library/Open                 sample.library/Open\r\n"
        b"    SYNOPSIS\r\n\tOpen(<file>) & Close()\r\n"
        b"\fsample.library/Close                sample.library/Close\r\n"
        b"    SEE ALSO\r\n    Open(), other.library/Open(), Missing()")
    (temp / "plain.txt").write_bytes(
        b"TABLE OF CONTENTS AND NOTES\nsample.library/Open\n<plain text>\n")
    cmd = [args.vamos, "-C", "68020", "-m", "8192", "-s", "4",
           "-V", f"TEST:{temp}", "--", str(binary)]
    # Verify both automatic growth and the already-large-stack startup path.
    large_stack_cmd = cmd.copy()
    large_stack_cmd[large_stack_cmd.index("-s") + 1] = "512"
    result = subprocess.run(large_stack_cmd + ["-version"], cwd=root,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=30)
    if result.returncode or release_line not in result.stdout:
        raise SystemExit(f"Large-stack startup failed: {result.stdout!r}")
    print("PASS: startup with 512 KiB caller stack")
    print("Testing remaining paths with 4 KiB caller stack")
    # Emulate AmigaOS's built-in PROGDIR: assignment for the executable volume.
    default_cfg_cmd = cmd[:cmd.index("--")] + ["-a", "PROGDIR:TEST:"] + cmd[cmd.index("--"):]
    local_page = ["-dump", "-nolist", "file://localhost/TEST:test.html"]
    result = subprocess.run(default_cfg_cmd + local_page, cwd=root,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=30)
    if result.returncode or b"Native build smoke OK" not in result.stdout:
        raise SystemExit(f"Default PROGDIR config failed: {result.stdout!r}")
    result = subprocess.run(default_cfg_cmd + ["-cfg=TEST:missing.cfg"] + local_page,
                            cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=30)
    if result.returncode != 1 or b"Configuration file TEST:missing.cfg" not in result.stdout:
        raise SystemExit(f"Missing explicit config was not reported: {result.stdout!r}")
    print("PASS: default PROGDIR config, missing explicit config reported")

    (temp / "homepage.html").write_text(
        "<html><body>Saved homepage marker</body></html>\n", encoding="ascii")
    startup_cfg = local_cfg.replace(
        "STARTFILE:file://localhost/PROGDIR:lynx_help/lynx_help_main.html",
        "STARTFILE:file://localhost/TEST:test.html")
    for home_setting, extra_args, expected in [
        ("HOMEPAGE:file://localhost/TEST:homepage.html", [],
         b"Saved homepage marker"),
        ("HOMEPAGE:file://localhost/TEST:homepage.html", ["TEST:test.html"],
         b"Native build smoke OK"),
        ("HOMEPAGE:", [], b"Native build smoke OK"),
        ("HOMEPAGE: \t", [], b"Native build smoke OK"),
        ("# No homepage configured", [], b"Native build smoke OK"),
    ]:
        (temp / "startup.cfg").write_text(
            startup_cfg.replace("\nHOMEPAGE:\n", "\n" + home_setting + "\n"),
            encoding="latin-1")
        result = subprocess.run(
            default_cfg_cmd + ["-cfg=TEST:startup.cfg", "-dump", "-nolist"] + extra_args,
            cwd=root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30)
        if result.returncode or expected not in result.stdout:
            raise SystemExit(f"Startup homepage failed ({home_setting!r}, {extra_args!r}): "
                             f"{result.stdout!r}")
    print("PASS: saved homepage, explicit startup URL, and empty or missing homepage fallback")

    docs = temp / "Docs"
    docs.mkdir()
    (docs / "page #100%.html").write_text(
        '<html><body>HTML in the current drawer <a href="notes.txt">Notes</a></body></html>',
        encoding="ascii")
    (docs / "notes.txt").write_text("Plain text in the current drawer\n", encoding="ascii")
    shutil.copyfile(temp / "Manual test.guide", docs / "Manual test.guide")
    split = default_cfg_cmd.index("--")
    for drawer, path, expected in [
        ("TEST:Docs", "page #100%.html",
         [b"HTML in the current drawer", b"file://localhost/TEST%3A/Docs/notes.txt"]),
        ("TEST:Docs", "notes.txt", [b"Plain text in the current drawer"]),
        ("TEST:", "Docs/notes.txt", [b"Plain text in the current drawer"]),
        ("TEST:", "TEST:Docs/notes.txt", [b"Plain text in the current drawer"]),
        ("TEST:Docs", "Manual test.guide", [b"Guide contents", b"Open the chapter"]),
        ("TEST:", "PROGDIR:Docs/Manual test.guide", [b"Guide contents", b"Open the chapter"]),
    ]:
        command = default_cfg_cmd[:split] + ["--cwd", drawer] + default_cfg_cmd[split:]
        result = subprocess.run(command + ["-dump", path], cwd=root,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                timeout=30)
        if result.returncode or not all(item in result.stdout for item in expected):
            raise SystemExit(f"Startup path {path!r} in {drawer} failed: {result.stdout!r}")
        print(f"PASS: startup path {path!r} in {drawer}")

    bookmark_file = temp / "bookmarks #100%.lst"
    bookmark_cfg = (temp / "lynx.cfg").read_text(encoding="latin-1").replace(
        "DEFAULT_BOOKMARK_FILE:lynx_bookmarks.html",
        f"DEFAULT_BOOKMARK_FILE:TEST:{bookmark_file.name}")
    (temp / "bookmark.cfg").write_text(bookmark_cfg, encoding="latin-1")
    bookmark_cmd = cmd + ["-cfg=TEST:bookmark.cfg", "-book"] + local_page
    for content, expected in [
        (None, b"Native build smoke OK"),
        (" \n\t", b"Native build smoke OK"),
        ('<html><body><a href="test.html">Saved bookmark</a></body></html>',
         b"Saved bookmark"),
    ]:
        if content is not None:
            bookmark_file.write_text(content, encoding="ascii")
        result = subprocess.run(bookmark_cmd, cwd=root,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                timeout=30)
        if result.returncode or expected not in result.stdout:
            raise SystemExit(f"Bookmark startup failed: {result.stdout!r}")
    print("PASS: -book opens the configured bookmark and falls back for missing or blank files")

    cmd.append("-cfg=TEST:lynx.cfg")

    for flags, expected in [
        (["-version"], [release_line.decode("ascii"), "Based on Lynx 2.4-FM",
                        "ALynx 1.33, Amiga port by Peter Marquardt"]),
        (["-dump", "-nolist", "file://localhost/TEST:test.html"],
         ["ALynx GCC", "Native build smoke OK", "Link"]),
        (["-dump", "-nolist", "file://localhost/TEST:utf8.html"],
         ["Oppermänner Überblick Südstrand Straße - fertig", "Visible after script"]),
        (["-dump", "-nolist", "file://localhost/TEST:entities.html"],
         ["Names: Ä Ö Ü ß.", "Punctuation: left - right - end.", "Aliases: ¨ ¯."]),
        (["-dump", "file://localhost/TEST%3A/page%20%23100%25.html"],
         ["Local file with an escaped name.", "file://localhost/TEST%3A/test.html"]),
        (["-dump", "-nolist", "file://localhost/TEST%3A/test.html"],
         ["Native build smoke OK"]),
        (["-dump", "file://localhost/TEST%3A/Manual%20test.guide"],
         ["Guide contents", "Open the chapter", "Manual%20test.guide?node=chapter",
          "Other.guide?node=top"]),
        (["-dump", "-nolist", "file://localhost/TEST%3A/Manual%20test.guide?node=chapter"],
         ["Chapter heading", "Chapter-only body & <angle brackets>.", "Contents"]),
        (["-dump", "-nolist", "file://localhost/TEST%3A/Other.guide?node=top"],
         ["Other chapter", "Cross-guide destination."]),
        (["-dump", "file://localhost/TEST%3A/Guide%20notes"],
         ["Detected guide", "Jump within the guide", "Guide%20notes?node=chapter",
          "Another%20guide.txt?node=top"]),
        (["-dump", "-nolist", "file://localhost/TEST%3A/Guide%20notes?node=chapter"],
         ["Detected chapter", "Selected node in a guide without an extension.", "Contents"]),
        (["-dump", "-nolist", "file://localhost/TEST%3A/Another%20guide.txt?node=top"],
         ["Cross-guide chapter", "Guide with a text extension."]),
        (["-dump", "-nolist", "file://localhost/TEST%3A/Database%20notes"],
         ["@database example", "This is the header of an ordinary note."])
    ]:
        result = subprocess.run(cmd + flags, cwd=root, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=30)
        output = result.stdout.decode("utf-8")
        print(output, end="")
        if (result.returncode or not all(item in output for item in expected)
                or (flags[-1].endswith("Manual%20test.guide") and "Chapter-only body" in output)
                or (flags[-1].endswith("Guide%20notes") and "Selected node" in output)
                or any(item in output for item in ("INVISIBLE", "UNTERMINATED"))):
            raise SystemExit(f"Smoke test failed: {flags}, code {result.returncode}")
        print("PASS:", " ".join(flags))

    autodoc = "file://localhost/TEST:sample.doc"
    result = subprocess.run(cmd + ["-dump", autodoc], cwd=root,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
    output = result.stdout.decode("utf-8")
    if (result.returncode or output.count("#autodoc-1") != 2
            or output.count("#autodoc-2") != 1
            or "[3]Open(), other.library/Open(), Missing()" not in output
            or "Open(<file>) & Close()" not in output):
        raise SystemExit(f"AutoDoc links failed: {output!r} {result.stderr!r}")
    result = subprocess.run(cmd + ["-trace", "-dump", "-nolist", autodoc + "#autodoc-1"],
                            cwd=root, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
    if result.returncode or b"HText: Selecting anchor" not in result.stdout:
        raise SystemExit(f"AutoDoc anchor failed: {result.stdout[-2000:]!r} {result.stderr!r}")
    result = subprocess.run(cmd + ["-dump", "file://localhost/TEST:plain.txt"], cwd=root,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
    if (result.returncode or b"#autodoc-" in result.stdout
            or b"<plain text>" not in result.stdout):
        raise SystemExit(f"Plain text detection failed: {result.stdout!r}")
    print("PASS: AutoDoc contents, SEE ALSO, fragment navigation and plain text fallback")

    # Send a genuine HTTP response on loopback; verify both the original request
    # bytes and text rendered by ALynx using the native socket interface.
    for host, mime, html, framing in [
        ("127.0.0.1", "text/html", True, "length"),
        ("localhost", "text/html", True, "length"),
        ("localhost", "text/html; charset=utf-8", True, "length"),
        ("localhost", "text/html;charset=UTF-8", True, "length"),
        ("localhost", 'Text/HTML ; other="x;y"; CHARSET = "UTF-8"', True, "length"),
        ("localhost", "text/html; charset=iso-8859-1", True, "length"),
        ("localhost", "text/html; unknown=1", True, "length"),
        ("localhost", "text/plain; charset=utf-8", False, "length"),
        ("localhost", "text/html; charset=utf-8", True, "chunked"),
        ("localhost", "text/html; charset=utf-8", True, "truncated"),
    ]:
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
            listener.bind(("127.0.0.1", 0))
            listener.listen(1)
            listener.settimeout(10)
            port = listener.getsockname()[1]
            requests = []
            errors = []

            def serve():
                try:
                    with listener.accept()[0] as connection:
                        connection.settimeout(5)
                        request = b""
                        while b"\r\n\r\n" not in request:
                            block = connection.recv(4096)
                            if not block:
                                break
                            request += block
                        requests.append(request)
                        # Emulate name-based virtual hosting: a missing/wrong Host
                        # must yield the default site instead of our test page.
                        host_header = f"Host: {host}:{port}".encode("ascii")
                        headers = request.split(b"\r\n\r\n", 1)[0].split(b"\r\n")[1:]
                        if headers.count(host_header) != 1:
                            connection.sendall(
                                b"HTTP/1.0 200 OK\r\nContent-Type: text/html\r\n"
                                b"\r\n<html><body>Default virtual host</body></html>")
                            return
                        body = (b"<html><head><title>Socket test</title></head>"
                                b"<body><h1>Native HTTP smoke OK</h1></body></html>")
                        header = b"HTTP/1.1 200 OK\r\nContent-Type: " + mime.encode("ascii")
                        if framing == "chunked":
                            body = body.replace(b"</body>", '<p>Überblick ß – fertig</p></body>'.encode("utf-8"))
                            chunks = [body[i:i + 1] for i in range(len(body))]
                            connection.sendall(
                                b"HTTP/1.1 103 Early Hints\r\nLink: <ignored>\r\n\r\n"
                                + header + b"\r\nTransfer-Encoding: Chunked\r\n\r\n"
                                + b"".join(b"1;x=1\r\n" + chunk + b"\r\n" for chunk in chunks)
                                + b"0\r\nX-Test: invisible-trailer\r\n\r\n")
                            # A framed response must finish before the server closes.
                            if connection.recv(1):
                                raise OSError("Unexpected request after completing the response")
                        else:
                            length = len(body) + (5 if framing == "truncated" else 0)
                            connection.sendall(header + b"\r\nContent-Length: " +
                                               str(length).encode("ascii") + b"\r\n\r\n" + body)
                            if framing == "length" and connection.recv(1):
                                raise OSError("Unexpected request after Content-Length")
                except OSError as error:
                    errors.append(str(error))

            thread = threading.Thread(target=serve, daemon=True)
            thread.start()
            url = f"http://{host}:{port}/"
            result = subprocess.run(
                cmd + ["-dump", "-nolist", url],
                cwd=root, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                timeout=20)
            thread.join(timeout=12)
            output = result.stdout.decode("utf-8")
            trace = result.stderr.decode("latin1")
            if framing == "truncated":
                if result.returncode != 255 or errors or "Native HTTP smoke OK" in output:
                    raise SystemExit(f"Truncated response accepted: {trace + output} {errors}")
                print("PASS: Rejects truncated Content-Length")
                continue
            if (result.returncode or errors or len(requests) != 1
                    or not requests[0].startswith(b"GET / HTTP/1.1\r\n")
                    or requests[0].split(b"\r\n").count(f"Host: {host}:{port}".encode("ascii")) != 1
                    or b"\r\nConnection: close\r\n" not in requests[0]
                    or b"\r\n\r\n" not in requests[0]
                    or (framing == "chunked" and
                        ("Überblick ß - fertig" not in output or "invisible-trailer" in output))
                    or "Native HTTP smoke OK" not in output
                    or ("<h1>" in output) == html
                    or ("</html>" in output) == html):
                print(trace + output)
                raise SystemExit(f"HTTP smoke failed: {url}: {mime}: {errors}")
            print(f"PASS: HTTP GET {url} ({mime}, {framing})")

    # A refused connection must fail promptly rather than crashing/hanging.
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as closed_port:
        closed_port.bind(("127.0.0.1", 0))
        url = f"http://127.0.0.1:{closed_port.getsockname()[1]}/"
        result = subprocess.run(cmd + ["-dump", "-nolist", url],
                                cwd=root, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=15)
        if result.returncode != 255 or b"Can't access start file" not in result.stdout:
            raise SystemExit(f"Refused connection test failed: {result.stdout!r}")
        print("PASS: connection refused")

    offline = [cmd[0], "-O", "bsdsocket.library=mode:off"] + cmd[1:]
    result = subprocess.run(offline + ["-dump", "-nolist",
                            "file://localhost/TEST:test.html"], cwd=root,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=15)
    if result.returncode or b"Native build smoke OK" not in result.stdout:
        raise SystemExit(f"Offline HTML test failed: {result.stdout!r}")
    print("PASS: local HTML without bsdsocket.library")
    result = subprocess.run(offline + ["-dump", "-nolist",
                            "http://127.0.0.1/"], cwd=root,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=15)
    if result.returncode != 255 or b"Can't access start file" not in result.stdout:
        raise SystemExit(f"No-stack HTTP test failed: {result.stdout!r}")
    print("PASS: HTTP failure without bsdsocket.library")
