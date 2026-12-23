#!/usr/bin/env python3
"""Real AmiSSL HTTPS tests in vamos, using temporary private certificates.
Never disables verification. No external network or GitHub Actions required.
"""
import argparse
import pathlib
import shutil
import socket
import ssl
import subprocess
import tempfile
import threading

parser = argparse.ArgumentParser()
parser.add_argument("--vamos", default="vamos")
parser.add_argument("--amissl-runtime", required=True, type=pathlib.Path,
                    help="AmiSSL directory extracted from the official OS3 runtime")
args = parser.parse_args()
root = pathlib.Path(__file__).resolve().parent.parent
runtime = args.amissl_runtime.resolve()
binary = root / "build-gcc/ALynx"


def openssl(*command):
    subprocess.run(["openssl", *map(str, command)], check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)


with tempfile.TemporaryDirectory() as work:
    work = pathlib.Path(work)
    libs = work / "Libs"
    (libs / "AmiSSL").mkdir(parents=True)
    source = runtime / "Libs/AmigaOS3"
    shutil.copyfile(source / "amisslmaster.library", libs / "amisslmaster.library")
    cpu_libs = list((source / "AmiSSL/68020-40").glob("amissl_v*.library"))
    if not cpu_libs:
        raise SystemExit("Cannot find the runtime's 68020-40 AmiSSL library")
    for library in cpu_libs:
        shutil.copyfile(library, libs / "AmiSSL" / library.name)
    shutil.copyfile(root / "src_alynx/distr/ALynx/lynx.cfg", work / "lynx.cfg")

    def ca(name):
        key, pem = work / f"{name}.key", work / f"{name}.pem"
        openssl("req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", key,
                "-out", pem, "-days", "2", "-subj", f"/CN=ALynx smoke {name}",
                "-addext", "basicConstraints=critical,CA:TRUE",
                "-addext", "keyUsage=critical,keyCertSign,cRLSign")
        return key, pem

    cakey, capem = ca("trusted")
    _, otherpem = ca("untrusted")
    key, csr = work / "server.key", work / "server.csr"
    openssl("req", "-newkey", "rsa:2048", "-nodes", "-keyout", key,
            "-out", csr, "-subj", "/CN=localhost")

    def certificate(name, san):
        ext, pem = work / f"{name}.ext", work / f"{name}.pem"
        ext.write_text(f"subjectAltName={san}\nextendedKeyUsage=serverAuth\n"
                       "basicConstraints=CA:FALSE\n"
                       "keyUsage=digitalSignature,keyEncipherment\n", encoding="ascii")
        openssl("x509", "-req", "-in", csr, "-CA", capem, "-CAkey", cakey,
                "-CAcreateserial", "-out", pem, "-days", "1", "-extfile", ext)
        return pem

    both = certificate("server-both", "DNS:localhost,IP:127.0.0.1")
    dns_only = certificate("server-dns", "DNS:localhost")
    base = [args.vamos, "-C", "68020", "-m", "8192", "-s", "4",
            "-V", f"AMISSL:{runtime}", "-V", f"SSLTEST:{work}",
            "-a", "LIBS:SSLTEST:Libs"]

    def trial(label, certificate, host, trust, success, trace=True, chunked=False):
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(certificate, key)
        context.minimum_version = ssl.TLSVersion.TLSv1_2
        names, requests, errors, versions = [], [], [], []
        context.set_servername_callback(lambda conn, name, ctx: names.append(name))
        body = (b"<html><head><title>TLS smoke</title></head><body>"
                b"<h1>Native AmiSSL HTTPS success</h1><p>" + b"word " * 600 +
                b"</p><p>Verified body end</p></body></html>")
        with socket.socket() as listener:
            listener.bind(("127.0.0.1", 0))
            listener.listen(1)
            listener.settimeout(20)
            port = listener.getsockname()[1]

            def serve():
                try:
                    with listener.accept()[0] as raw:
                        raw.settimeout(20)
                        with context.wrap_socket(raw, server_side=True) as conn:
                            versions.append(conn.version())
                            request = b""
                            while b"\r\n\r\n" not in request:
                                block = conn.recv(4096)
                                if not block:
                                    break
                                request += block
                            if request:
                                requests.append(request)
                            if not request:
                                return
                            header = b"HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
                            if chunked:
                                chunks = (body[i:i + 213] for i in range(0, len(body), 213))
                                conn.sendall(header + b"Transfer-Encoding: chunked\r\n\r\n" +
                                             b"".join(f"{len(chunk):x}\r\n".encode() + chunk + b"\r\n"
                                                      for chunk in chunks) + b"0\r\n\r\n")
                            else:
                                conn.sendall(header + b"Content-Length: " +
                                             str(len(body)).encode() + b"\r\n\r\n" + body)
                            conn.unwrap()
                except (OSError, ssl.SSLError) as error:
                    errors.append(str(error))

            thread = threading.Thread(target=serve, daemon=True)
            thread.start()
            url = f"https://{host}:{port}/"
            cmd = base + ["--set-var", f"ALYNX_CA_FILE=SSLTEST:{trust.name}",
                          "--", str(binary), "-cfg=SSLTEST:lynx.cfg",
                          ] + (["-trace"] if trace else []) + ["-dump", "-nolist", url]
            result = subprocess.run(cmd, stdout=subprocess.PIPE,
                                    stderr=subprocess.PIPE, timeout=60)
            thread.join(timeout=25)
            rendered = result.stdout.decode("latin1")
            output = result.stderr.decode("latin1") + rendered
            if success:
                expected_host = f"Host: {host}:{port}\r\n".encode()
                ok = (result.returncode == 0 and not errors and len(requests) == 1
                      and requests[0].startswith(b"GET / HTTP/1.1\r\n")
                      and expected_host in requests[0]
                      and (not trace or "AmiSSL: verified TLS connection" in output)
                      and "Native AmiSSL HTTPS success\n" in rendered
                      and "Verified body end\n" in rendered
                      and (trace or ("<html>" not in rendered and "</html>" not in rendered))
                      and names == ([host] if host == "localhost" else [None]))
            else:
                ok = (result.returncode == 255 and not requests
                      and "certificate verification failed" in output
                      and "AmiSSL: verified TLS connection" not in output)
            if not ok:
                print(output)
                raise SystemExit(f"FAIL {label}: exit={result.returncode}, "
                                 f"server={errors}, SNI={names}")
            print(f"PASS: {label}" + (f" ({versions[0]})" if success else ""))

    trial("trusted DNS certificate + SNI + full body", both, "localhost", capem, True)
    trial("trusted IP SAN certificate + full body", both, "127.0.0.1", capem, True)
    trial("UTF-8 Content-Type renders HTML without trace", both, "localhost", capem, True, trace=False)
    trial("chunked HTTPS response", both, "localhost", capem, True, chunked=True)
    trial("untrusted CA rejected before HTTP", both, "localhost", otherpem, False)
    trial("wrong certificate hostname/IP rejected before HTTP", dns_only,
          "127.0.0.1", capem, False)
