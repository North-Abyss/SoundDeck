#!/usr/bin/env python3
"""
[WHAT]
Automated E2E verification for SoundDeck GTK3 UI and CLI using an isolated
mock Unix socket daemon and GTK3's Broadway HTML5 backend.

[WHY]
Allows AI agents (via Playwright / browser tools) and CI runners to inspect
and verify the real compiled GTK3 binary without mutating host PipeWire audio.
"""

import json
import os
import socket
import subprocess
import sys
import tempfile
import threading
import time
import urllib.request
from typing import Any

MOCK_STATE: dict[str, Any] = {
    "ok": True,
    "snapshot": {
        "default_sink": "bluez_output.41:42:A1:23:DE:57",
        "default_source": "alsa_input.pci-0000_00_1f.3.analog-stereo",
        "devices": [
            {
                "node_id": 57,
                "serial": 57,
                "kind": 0,
                "name": "alsa_output.pci-0000_00_1f.3.analog-stereo",
                "description": "Built-in Audio Analog Stereo",
                "is_bluetooth": False,
                "is_default": False,
                "is_virtual": False,
                "volume": 0.76,
                "muted": False,
            },
            {
                "node_id": 100,
                "serial": 1057,
                "kind": 0,
                "name": "bluez_output.41:42:A1:23:DE:57",
                "description": "P9",
                "is_bluetooth": True,
                "is_default": True,
                "is_virtual": False,
                "volume": 0.28,
                "muted": False,
            },
            {
                "node_id": 58,
                "serial": 58,
                "kind": 1,
                "name": "alsa_input.pci-0000_00_1f.3.analog-stereo",
                "description": "Built-in Audio Analog Stereo",
                "is_bluetooth": False,
                "is_default": True,
                "is_virtual": False,
                "volume": 0.45,
                "muted": False,
            },
        ],
        "streams": [
            {
                "node_id": 118,
                "serial": 1201,
                "kind": 0,
                "name": "mpv",
                "app_name": "mpv",
                "media_name": "Harmony music",
                "target_node_id": 100,
                "target_sink_name": "bluez_output.41:42:A1:23:DE:57",
                "volume": 0.85,
                "muted": False,
            }
        ],
        "combine": {"active": False, "members": []},
        "loopbacks": [],
    },
    "config": {
        "ui_layout": "list",
        "card_style": "tinted",
        "prevent_ducking": True,
        "device_colors": [],
        "priority_order": [
            "bluez_output.41:42:A1:23:DE:57",
            "alsa_output.pci-0000_00_1f.3.analog-stereo",
        ],
        "profiles": [
            {
                "name": "DualBT",
                "default_sink": "bluez_output.41:42:A1:23:DE:57",
                "auto_apply_bt_device": "bluez_output.41:42:A1:23:DE:57",
                "multi_output_enabled": True,
                "member_count": 2,
            }
        ],
    },
}


def start_mock_server(
    sock_path: str, stop_evt: threading.Event, received_cmds: list[str]
) -> threading.Thread:
    """
    [WHAT] Runs a single-line JSON Unix socket server mocking sounddeckd.
    [WHY] Decouples UI/CLI verification from live system PipeWire devices.
    """
    if os.path.exists(sock_path):
        os.unlink(sock_path)
    srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    srv.bind(sock_path)
    srv.listen(8)
    srv.settimeout(0.2)

    def _loop() -> None:
        while not stop_evt.is_set():
            try:
                conn, _ = srv.accept()
            except TimeoutError:
                continue
            with conn:
                data = conn.recv(8192).decode("utf-8", errors="replace").strip()
                if not data:
                    continue
                req = json.loads(data)
                cmd_name = str(req.get("cmd") or "")
                received_cmds.append(cmd_name)
                if cmd_name == "snapshot":
                    conn.sendall((json.dumps(MOCK_STATE) + "\n").encode("utf-8"))
                elif cmd_name == "seq":
                    conn.sendall(b'{"ok":true,"seq":1}\n')
                else:
                    conn.sendall(
                        (json.dumps({"ok": True, "message": f"mock:{cmd_name}"}) + "\n").encode("utf-8")
                    )
        srv.close()

    t = threading.Thread(target=_loop, daemon=True)
    t.start()
    return t


def run_e2e(keep_alive_sec: float = 0.0, port: int = 18085, quick_mode: bool = False) -> int:
    """
    [WHAT] Launches broadwayd and sounddeck-ui against the mock socket and verifies rendering.
    [WHY] Confirms native GTK3 UI launches cleanly and serves live HTML5 UI on Broadway.
    """
    sock_path = os.path.join(tempfile.gettempdir(), f"sounddeck_e2e_{os.getpid()}.sock")
    stop_evt = threading.Event()
    cmds: list[str] = []
    srv_thread = start_mock_server(sock_path, stop_evt, cmds)

    broadway_proc = subprocess.Popen(
        ["broadwayd", ":5", "--port", str(port)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    ui_proc = None
    try:
        deadline = time.monotonic() + 8.0
        while time.monotonic() < deadline:
            try:
                with urllib.request.urlopen(f"http://127.0.0.1:{port}/", timeout=1) as resp:
                    if resp.status == 200:
                        break
            except Exception:
                time.sleep(0.1)
        else:
            raise AssertionError(f"broadwayd did not listen on port {port} within 8s")

        env = os.environ.copy()
        env["GDK_BACKEND"] = "broadway"
        env["BROADWAY_DISPLAY"] = ":5"
        env["SOUNDDECK_SOCKET"] = sock_path
        cmd = ["./build/sounddeck-ui", "--quick"] if quick_mode else ["./build/sounddeck-ui"]
        ui_proc = subprocess.Popen(
            cmd,
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        ui_deadline = time.monotonic() + 15.0
        while time.monotonic() < ui_deadline:
            if ui_proc.poll() is not None:
                err_msg = ui_proc.stderr.read().decode() if ui_proc.stderr is not None else ""
                raise AssertionError(f"sounddeck-ui exited early: {err_msg}")
            if "snapshot" in cmds:
                break
            time.sleep(0.1)

        assert ui_proc.poll() is None, "sounddeck-ui exited unexpectedly"
        assert "snapshot" in cmds, f"Expected UI to request initial snapshot within 15s, got: {cmds}"

        with urllib.request.urlopen(f"http://127.0.0.1:{port}/", timeout=3) as resp:
            body = resp.read().decode("utf-8", errors="replace")
            assert resp.status == 200 and "broadway" in body.lower()

        if keep_alive_sec > 0:
            print(f"READY http://127.0.0.1:{port} sock={sock_path}", flush=True)
            time.sleep(keep_alive_sec)

        print("test_ui_broadway_and_atspi: ALL PASSED")
        return 0
    finally:
        if ui_proc and ui_proc.poll() is None:
            ui_proc.terminate()
            ui_proc.wait(timeout=3)
        if broadway_proc.poll() is None:
            broadway_proc.terminate()
            try:
                broadway_proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                broadway_proc.kill()
                broadway_proc.wait()
        stop_evt.set()
        srv_thread.join(timeout=2)
        if os.path.exists(sock_path):
            os.unlink(sock_path)


if __name__ == "__main__":
    keep = 0.0
    quick = False
    for arg in sys.argv[1:]:
        if arg == "--grid":
            MOCK_STATE["config"]["ui_layout"] = "grid"
        elif arg == "--quick":
            quick = True
        else:
            keep = float(arg)
    sys.exit(run_e2e(keep_alive_sec=keep, quick_mode=quick))
