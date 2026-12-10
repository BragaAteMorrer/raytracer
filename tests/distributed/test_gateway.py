"""Exercise the actual client gateway against our controller and real worker.

Usage: python3 test_gateway.py CONTROLLER WORKER COMPARE path/to/gateway.ts
Requires Node 24, and only local loopback networking.
"""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from integration import (CONTROLLER, WORKER, COMPARE, connect, expected_png,
                         hello, listener, receive, require, scene, send, stop)

GATEWAY = Path(sys.argv[4]).resolve()

def run(root):
    # Reserve distinct ports simultaneously, then release them for the processes.
    reservations = [listener() for _ in range(5)]
    ports = [s.getsockname()[1] for s in reservations]
    for s in reservations:
        s.close()
    ctl_port, *worker_ports = ports
    scene_path = root / "set.json"
    scene_path.write_text(json.dumps(scene(192, 128)))
    expected = root / "expected.png"
    expected_png(expected, 192, 128)
    logs = root / "gateway.log"
    with logs.open("w") as log:
        gateway = subprocess.Popen(
            ["node", str(GATEWAY), "--controller", f"127.0.0.1:{ctl_port}",
             "--host", "127.0.0.1", "--ports", ",".join(map(str, worker_ports))],
            cwd=root, stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT, text=True)
        ctl = healthy = None
        peers = []
        try:
            for _ in range(100):
                if "Listening for workers" in logs.read_text():
                    break
                require(gateway.poll() is None, logs.read_text())
                time.sleep(0.1)
            else:
                raise RuntimeError("gateway did not listen: " + logs.read_text())

            # The first peer arrives at the gateway before our controller.
            early = connect(worker_ports[0])
            peers.append(early)
            send(early, {"type": "hello", "version": 1, "group": "test", "login": "crash"}, True)
            time.sleep(1.2)
            ctl = subprocess.Popen([CONTROLLER, str(scene_path), str(ctl_port)], cwd=root,
                                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            welcome = receive(early)
            require(welcome["type"] == "welcome", str(welcome))
            require(receive(early)["type"] == "scene", "missing early peer scene")
            send(early, {"type": "ready"})
            first = receive(early)
            require(first["type"] == "task", str(first))
            lost_ids = [first["id"]]
            for i, name in [(1, "freeze"), (2, "cut")]:
                peer = connect(worker_ports[i])
                peers.append(peer)
                hello(peer, name)
                send(peer, {"type": "ready"})
                assignment = receive(peer)
                require(assignment["type"] == "task", str(assignment))
                lost_ids.append(assignment["id"])
            require(len(set(lost_ids)) == 3, "assigned the same task twice")

            # Real gateway commands, not a local emulation.
            for command, port, seconds in zip(("crash", "freeze", "cut"), worker_ports, (2, 20, 20)):
                gateway.stdin.write(f"{command} {port} {seconds}\n")
            gateway.stdin.flush()
            time.sleep(0.3)

            worker_dir = root / "worker"
            worker_dir.mkdir()
            healthy = subprocess.Popen([WORKER, f"127.0.0.1:{worker_ports[3]}", "healthy", "real"],
                                       cwd=worker_dir, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            out, err = ctl.communicate(timeout=50)
            require(ctl.returncode == 0, out + err + logs.read_text())
            report_path, = (root / "runs").glob("*/report.json")
            report = json.loads(report_path.read_text())
            require(report["status"] == "partial", str(report))
            require(report["totals"]["lost"] == 3 and report["totals"]["kept"] == 6, str(report["totals"]))
            workers = {w["login"]: w for w in report["workers"]}
            require(workers["crash"]["left_reason"] == "disconnect", str(workers))
            for name in ("freeze", "cut"):
                require(workers[name]["left_reason"] == "timeout", str(workers))
            for t in report["tasks"]:
                if t["id"] in lost_ids:
                    attempts = t["attempts"]
                    require([a["outcome"] for a in attempts] == ["lost", "kept"], str(t))
                    require(attempts[1]["sent_ms"] - attempts[0]["sent_ms"] <= 30000,
                            "reassignment exceeded 30 seconds")
            subprocess.run([COMPARE, str(expected), str(report_path.parent / "image.png"), "--exact"], check=True)
            print("Actual client gateway: early worker, crash, freeze, cut, reassignment, exact image OK")
        finally:
            for peer in peers:
                peer.close()
            if healthy:
                stop(healthy)
            if ctl:
                stop(ctl)
            stop(gateway)

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp))
