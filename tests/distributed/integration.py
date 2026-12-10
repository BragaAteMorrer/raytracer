"""Independent TCP peer tests. No network except loopback; no external packages."""
import base64
import hashlib
import json
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import time
import zlib

CONTROLLER, WORKER, COMPARE = map(str, map(Path, sys.argv[1:4]))

def require(condition, message):
    if not condition:
        raise AssertionError(message)

def scene(width=130, height=65):
    return {"image": {"width": width, "height": height},
            "camera": {"eye": {"x": 0, "y": 0, "z": -1},
                       "screenCentre": {"x": 0, "y": 0, "z": 0}, "screenWidth": 1},
            "reflections": 0, "ambient": 0.1,
            "background": {"r": 0.5, "g": 0.25, "b": 0.75},
            "sun": {"direction": {"x": 1, "y": -1.5, "z": 0.8}}, "objects": []}

def wire(message):
    data = json.dumps(message, separators=(",", ":")).encode()
    return struct.pack(">I", len(data)) + data

def send(sock, message, fragment=False):
    data = wire(message)
    if fragment:
        sock.sendall(data[:2])
        sock.sendall(data[2:7])
        sock.sendall(data[7:])
    else:
        sock.sendall(data)

def read_exact(sock, n):
    out = bytearray()
    while len(out) < n:
        part = sock.recv(n - len(out))
        if not part:
            raise EOFError("connection closed")
        out.extend(part)
    return bytes(out)

def receive(sock):
    n = struct.unpack(">I", read_exact(sock, 4))[0]
    require(0 < n <= 64 * 1024 * 1024, "invalid frame length")
    return json.loads(read_exact(sock, n))

def listener():
    s = socket.socket()
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("127.0.0.1", 0))
    s.listen()
    s.settimeout(10)
    return s

def connect(port):
    for _ in range(100):
        try:
            s = socket.create_connection(("127.0.0.1", port), timeout=0.2)
            s.settimeout(25)
            return s
        except OSError:
            time.sleep(0.05)
    raise RuntimeError("controller never listened")

def stop(p):
    if p.poll() is None:
        p.terminate()
        try:
            p.wait(timeout=3)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()

def hello(sock, name):
    send(sock, {"type": "hello", "version": 1, "group": "independent", "login": name}, True)
    welcome = receive(sock)
    require(welcome["type"] == "welcome", str(welcome))
    require(receive(sock)["type"] == "scene", "missing scene")
    return welcome["id"]

def expected_png(path, width, height):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    data = b"\x00" + bytes([127, 63, 191]) * width
    path.write_bytes(b"\x89PNG\r\n\x1a\n" +
                     chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) +
                     chunk(b"IDAT", zlib.compress(data * height)) + chunk(b"IEND", b""))

def test_worker_against_independent_controller(root):
    with listener() as server:
        port = server.getsockname()[1]
        process = subprocess.Popen([WORKER, f"127.0.0.1:{port}", "group", "alice"],
                                   cwd=root, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            conn, _ = server.accept()
            with conn:
                conn.settimeout(10)
                hello_message = receive(conn)
                require(hello_message == {"type": "hello", "version": 1, "group": "group", "login": "alice"}, str(hello_message))
                # Simulate the gateway keeping the worker before a controller appears.
                time.sleep(1.2)
                send(conn, {"type": "welcome", "id": "test"}, True)
                send(conn, {"type": "scene", "scene": scene(3, 2), "files": []})
                require(receive(conn)["type"] == "ready", "worker did not request task")
                send(conn, {"type": "task", "id": "bad", "x": 9, "y": 0, "width": 1, "height": 1})
                err = receive(conn)
                require(err["type"] == "task-error" and err["id"] == "bad", str(err))
                require(receive(conn)["type"] == "ready", "worker did not recover")
                send(conn, {"type": "task", "id": "t-0001", "x": 1, "y": 0, "width": 2, "height": 2})
                result = receive(conn)
                require(result["type"] == "result" and result["id"] == "t-0001", str(result))
                require(base64.b64decode(result["pixels"]) == bytes([127, 63, 191]) * 4, "incorrect tile bytes")
                require(receive(conn)["type"] == "ready", "worker did not request next task")
                send(conn, {"type": "done"})
                ended = time.monotonic()
            conn, _ = server.accept()
            with conn:
                require(time.monotonic() - ended >= 0.9, "worker reconnected too quickly")
                require(receive(conn)["type"] == "hello", "worker did not reconnect")
        finally:
            stop(process)

def test_controller_recovery(root):
    root.mkdir()
    raw = json.dumps(scene()).encode()
    scene_path = root / "set.json"
    scene_path.write_bytes(raw)
    expected = root / "expected.png"
    expected_png(expected, 130, 65)
    with listener() as reserved:
        port = reserved.getsockname()[1]
    ctl = subprocess.Popen([CONTROLLER, str(scene_path), str(port)], cwd=root,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    worker = None
    silent = None
    try:
        # Worker 1 has a real connection and is assigned a task, then stalls
        # halfway through a frame: a partial message MUST NOT reset the timer.
        silent = connect(port)
        worker_id = hello(silent, "silent")
        send(silent, {"type": "ready"})
        lost = receive(silent)
        require(lost["type"] == "task", str(lost))
        # Healthy real C++ worker runs from a separate empty directory.
        worker_dir = root / "worker"
        worker_dir.mkdir()
        worker = subprocess.Popen([WORKER, f"127.0.0.1:{port}", "healthy", "bob"], cwd=worker_dir,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        # A partial frame arriving late must not extend the 15 s deadline.
        time.sleep(11)
        silent.sendall(struct.pack(">I", 120))
        out, err = ctl.communicate(timeout=31)
        require(ctl.returncode == 0, out + err)
        reports = list((root / "runs").glob("*/report.json"))
        require(len(reports) == 1, "missing report")
        report = json.loads(reports[0].read_text())
        require(report["status"] == "partial", str(report))
        require(report["totals"]["lost"] == 1 and report["totals"]["kept"] == 6, str(report["totals"]))
        require(report["scene"]["sha256"] == hashlib.sha256(raw).hexdigest(), "wrong scene hash")
        task = next(t for t in report["tasks"] if t["id"] == lost["id"])
        require([a["outcome"] for a in task["attempts"]] == ["lost", "kept"], str(task))
        require(task["attempts"][0]["worker_id"] == worker_id, "wrong lost worker")
        require(task["attempts"][0]["ended_ms"] - task["attempts"][0]["sent_ms"] <= 18000,
                "partial frame incorrectly refreshed the silence timer")
        require(task["attempts"][1]["sent_ms"] - task["attempts"][0]["sent_ms"] <= 30000,
                "reassignment exceeded 30 seconds")
        require(any(w["id"] == worker_id and w["left_reason"] == "timeout" for w in report["workers"]),
                "partial frame reset timeout")
        subprocess.run([COMPARE, str(expected), str(reports[0].parent / "image.png"), "--exact"], check=True)
    finally:
        if silent:
            silent.close()
        if worker:
            stop(worker)
        stop(ctl)

def test_controller_protocol_and_output_failure(root):
    root.mkdir()
    scene_path = root / "set.json"
    scene_path.write_text(json.dumps(scene(2, 1)))
    with listener() as reserved:
        port = reserved.getsockname()[1]
    ctl = subprocess.Popen([CONTROLLER, str(scene_path), str(port)], cwd=root,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    peer = None
    try:
        # Invalid version must yield a protocol error before closing.
        with connect(port) as bad:
            send(bad, {"type": "hello", "version": 2, "group": "test", "login": "bad"})
            require(receive(bad)["type"] == "error", "missing hello error")
        peer = connect(port)
        hello(peer, "valid")
        send(peer, {"type": "ready"})
        task = receive(peer)
        require(task["type"] == "task", str(task))
        # A duplicate ready must never allocate another task while this task is outstanding.
        send(peer, {"type": "ready"})
        # Force PNG rename failure without preventing report.json from being written.
        folder, = (root / "runs").iterdir()
        (folder / "image.png").mkdir()
        send(peer, {"type": "result", "id": task["id"], "width": 2, "height": 1,
                    "pixels": base64.b64encode(bytes([127, 63, 191])*2).decode()})
        out, err = ctl.communicate(timeout=10)
        require(ctl.returncode != 0, "output failure reported success")
        report = json.loads((folder / "report.json").read_text())
        require(report["status"] == "failed", str(report))
        require(report["totals"]["kept"] == 1 and report["totals"]["attempts"] == 1, str(report))
        require("error image" in err, err)
    finally:
        if peer:
            peer.close()
        stop(ctl)

def test_invalid_scene(root):
    root.mkdir()
    path = root / "bad.json"
    path.write_text('{"image":{"width":1,"width":2}}')
    p = subprocess.run([CONTROLLER, str(path), "24600"], cwd=root, capture_output=True, text=True, timeout=5)
    require(p.returncode != 0 and p.stdout.startswith("error scene "), p.stdout+p.stderr)
    require(not (root / "runs").exists(), "invalid scene created report")

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        test_worker_against_independent_controller(root)
        test_invalid_scene(root / "invalid")
        test_controller_protocol_and_output_failure(root / "output-failure")
        test_controller_recovery(root / "recovery")
    print("Independent peer, reconnect, task-error, partial-frame timeout, reassignment, report and exact PNG OK")
