"""Integration run harness (docs/INTEGRATION.md): `videlicet serve` behind a recording proxy on the controller's port.

    client (replay driver or a real RenderController)  --TCP <port>-->  recording proxy  --TCP <serve port>-->  videlicet serve
    videlicet serve  --UDP FEEDBACK (the port the client registers with FEEDBACK*CLIENT ADD)-->  client

Every message the client sends and every answer is written to <out>/transcript.jsonl in the replay transcript format
(">" raw client message, "<" raw answer, "pair" {"c": command, "a": answer}), so tests/recon/stack_commands.py and
i2_replay_tally.py read an integration run as they read a replay. serve's own log is <out>/serve.log.

The pool is a plain scratch copy of the unit's viz data folder (never the unit's folder, never a junction overlay): the
controller writes runtime scenes into it and serve deletes them (--delete-runtime-scenes). --copy-from makes or refreshes
the copy (files that are missing or differ in size / time are copied; nothing in the source is written).

Stop: Ctrl+C, or create <out>/STOP, or --run-seconds; serve is stopped with the harness.

usage:
  py -3 -I integration_run.py --pool G:/OS2-stage/scratch/stackpool/data [--copy-from "I:/Program Files (x86)/vizrt/viz/data"]
      --out <dir> [--port 6100] [--serve-port 6151] [--run-seconds N]
      [--driver replay --playlist <id> [--docs ...] [--twc-root ...]]   # without --driver: wait for a real controller
"""
import argparse
import json
import os
import shutil
import socket
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
UNIT_TWC = "I:/Program Files (x86)/TWC/i2"


class Transcript:
    def __init__(self, path):
        self.f = open(path, "a", encoding="utf-8")
        self.lock = threading.Lock()

    def write(self, kind, x, conn):
        with self.lock:
            self.f.write(json.dumps({"t": round(time.time(), 3), "k": kind, "conn": conn, "x": x}) + "\n")
            self.f.flush()


def split_messages(buf):
    """Viz messages are NUL-terminated; returns (complete messages, rest)."""
    parts = buf.split(b"\0")
    return parts[:-1], parts[-1]


def relay(client, serve_port, log, conn):
    server = socket.create_connection(("127.0.0.1", serve_port))
    pending = []  # answered commands in send order (viz answers in order); "-1 ..." gets no answer
    lock = threading.Lock()

    def up():
        buf = b""
        try:
            while True:
                data = client.recv(65536)
                if not data:
                    break
                server.sendall(data)
                msgs, buf = split_messages(buf + data)
                for m in msgs:
                    text = m.decode("latin-1")
                    log.write(">", text + "\0", conn)
                    number, _, rest = text.partition(" ")
                    if number == "-1":
                        continue
                    with lock:
                        pending.append(rest if number.isdigit() else text)
        except OSError:
            pass
        finally:
            try:
                server.shutdown(socket.SHUT_WR)
            except OSError:
                pass

    def down():
        buf = b""
        try:
            while True:
                data = server.recv(65536)
                if not data:
                    break
                client.sendall(data)
                msgs, buf = split_messages(buf + data)
                for m in msgs:
                    text = m.decode("latin-1")
                    log.write("<", text, conn)
                    with lock:
                        cmd = pending.pop(0) if pending else None
                    if cmd is not None:
                        number, _, answer = text.partition(" ")
                        log.write("pair", {"c": cmd, "a": answer if number.isdigit() else text}, conn)
        except OSError:
            pass
        finally:
            try:
                client.shutdown(socket.SHUT_WR)
            except OSError:
                pass

    threads = [threading.Thread(target=up, daemon=True), threading.Thread(target=down, daemon=True)]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    client.close()
    server.close()
    log.write("ctl-log", "connection closed", conn)


def copy_pool(source, target):
    """Plain file copy (no links): copies what is missing or differs in size / modification time."""
    copied = 0
    for root, dirs, files in os.walk(source):
        rel = os.path.relpath(root, source)
        dest = os.path.join(target, rel)
        os.makedirs(dest, exist_ok=True)
        for name in files:
            s, d = os.path.join(root, name), os.path.join(dest, name)
            st = os.stat(s)
            if os.path.exists(d):
                dt = os.stat(d)
                if dt.st_size == st.st_size and int(dt.st_mtime) == int(st.st_mtime):
                    continue
            shutil.copy2(s, d)
            copied += 1
    return copied


def is_link_or_junction(path):
    p = os.path.abspath(path)
    while True:
        if os.path.islink(p) or (hasattr(os.path, "isjunction") and os.path.isjunction(p)):
            return True
        parent = os.path.dirname(p)
        if parent == p:
            return False
        p = parent


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--pool", required=True, help="scratch copy of the unit's viz data folder")
    ap.add_argument("--copy-from", help="the unit's viz data folder (read only) to make / refresh the copy")
    ap.add_argument("--out", required=True)
    ap.add_argument("--exe", default="G:/OS2-stage/build/videlicet/videlicet.exe")
    ap.add_argument("--port", type=int, default=6100, help="the controller's port (VizConnection.port 6100)")
    ap.add_argument("--serve-port", type=int, default=6151)
    ap.add_argument("--twc-root", default=UNIT_TWC, help="the unit's TWC\\i2 folder (read only): path aliases, replay documents")
    ap.add_argument("--maps", default="K:/TWC/I2/Maps")
    ap.add_argument("--video", nargs=4, default=["1920", "1080", "1.777778", "0"])
    ap.add_argument("--run-seconds", type=float)
    ap.add_argument("--driver", choices=["replay"], help="drive with i2_rendercontrol_replay.py; without: wait for a real controller")
    ap.add_argument("--playlist")
    ap.add_argument("--docs", help="RenderControlDocs folder (default <twc-root>/Volatile/RenderControlDocs)")
    ap.add_argument("--udp-port", type=int, default=7150, help="the replay driver's feedback port (a real controller registers its own)")
    ap.add_argument("driver_args", nargs=argparse.REMAINDER, help="after --: more replay driver arguments")
    args = ap.parse_args()

    pool = os.path.abspath(args.pool)
    if is_link_or_junction(pool):
        sys.exit(f"{pool}: the pool must be a plain copy, not a link or junction")
    if args.copy_from:
        src = os.path.abspath(args.copy_from)
        if os.path.normcase(src) == os.path.normcase(pool) or os.path.normcase(pool).startswith(os.path.normcase(src) + os.sep):
            sys.exit("the scratch pool must not be the unit's folder or inside it")
        print(f"copying {src} -> {pool} ...", flush=True)
        print(f"{copy_pool(src, pool)} files copied", flush=True)
    if not os.path.isdir(os.path.join(pool, "scene")):
        sys.exit(f"{pool} has no scene folder")
    if args.driver == "replay" and not args.playlist:
        sys.exit("--driver replay needs --playlist")

    os.makedirs(args.out, exist_ok=True)
    stop_file = os.path.join(args.out, "STOP")
    if os.path.exists(stop_file):
        os.remove(stop_file)
    log = Transcript(os.path.join(args.out, "transcript.jsonl"))
    twc = args.twc_root
    serve_cmd = [args.exe, "serve", pool, "--port", str(args.serve_port), "--bind-localhost", "--verbose",
                 "--delete-runtime-scenes", "--video", *args.video, "--maps", args.maps,
                 "--path-alias", f"C:\\Program Files\\TWC\\i2={twc}",
                 "--path-alias", f"C:\\Program Files (x86)\\TWC\\i2={twc}",
                 "--path-alias", f"C:\\Program Files\\vizrt\\viz\\data={pool}",
                 "--path-alias", f"D:\\TWC\\I2\\Maps={args.maps}"]
    log.write("ctl-log", "serve: " + subprocess.list2cmdline(serve_cmd), 0)
    env = dict(os.environ)
    env["PATH"] = "S:\\msys64\\ucrt64\\bin;" + env.get("PATH", "")
    serve = subprocess.Popen(serve_cmd, stdout=open(os.path.join(args.out, "serve.out"), "w"),
                             stderr=open(os.path.join(args.out, "serve.log"), "w"), env=env)
    deadline = time.time() + 60
    while True:
        try:
            socket.create_connection(("127.0.0.1", args.serve_port), timeout=1).close()
            break
        except OSError:
            if serve.poll() is not None or time.time() > deadline:
                sys.exit("serve did not start; see serve.log")
            time.sleep(0.5)

    listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    listener.bind(("127.0.0.1", args.port))
    listener.listen(8)
    listener.settimeout(0.5)
    print(f"recording proxy on 127.0.0.1:{args.port} -> serve :{args.serve_port}; transcript {args.out}", flush=True)

    driver = None
    if args.driver == "replay":
        extra = [a for a in args.driver_args if a != "--"]
        driver_cmd = [sys.executable, "-I", os.path.join(HERE, "i2_rendercontrol_replay.py"),
                      "--docs", args.docs or f"{twc}/Volatile/RenderControlDocs", "--pool", pool, "--twc-root", twc,
                      "--playlist", args.playlist, "--out", os.path.join(args.out, "driver"),
                      "--port", str(args.port), "--udp-port", str(args.udp_port), *extra]
        driver = subprocess.Popen(driver_cmd, stdout=open(os.path.join(args.out, "driver.out"), "w"),
                                  stderr=subprocess.STDOUT, cwd=REPO, env=env)

    started, conn = time.time(), 0
    try:
        while True:
            if os.path.exists(stop_file):
                print("STOP file found", flush=True)
                break
            if args.run_seconds and time.time() - started > args.run_seconds:
                break
            if driver is not None and driver.poll() is not None:
                print(f"driver finished (rc {driver.returncode})", flush=True)
                break
            if serve.poll() is not None:
                print(f"serve exited (rc {serve.returncode})", flush=True)
                break
            try:
                client, addr = listener.accept()
            except socket.timeout:
                continue
            conn += 1
            log.write("ctl-log", f"connection {conn} from {addr[0]}:{addr[1]}", conn)
            threading.Thread(target=relay, args=(client, args.serve_port, log, conn), daemon=True).start()
    except KeyboardInterrupt:
        print("interrupted", flush=True)
    finally:
        listener.close()
        if driver is not None and driver.poll() is None:
            driver.terminate()
        serve.terminate()
        try:
            serve.wait(10)
        except subprocess.TimeoutExpired:
            serve.kill()
        log.write("ctl-log", "harness stopped", 0)
    print(f"transcript: {os.path.join(args.out, 'transcript.jsonl')}", flush=True)


if __name__ == "__main__":
    main()
