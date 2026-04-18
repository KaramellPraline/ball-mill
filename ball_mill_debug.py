#!/usr/bin/env python3
"""Ball Mill ESP32 debug tool.

Provides a Tkinter UI for hostname/IP entry, HTTP control, runtime updates,
LED control, presets, and live telemetry via WebSocket.

Dependencies:
  - Python 3.8+
  - Optional: websocket-client for live WS telemetry
      pip install websocket-client
"""

import json
import threading
import time
import urllib.request
import urllib.error
import urllib.parse
from pathlib import Path
from tkinter import (
    Tk, Frame, Label, Entry, Button, StringVar, IntVar,
    Text, Scrollbar, END, DISABLED, NORMAL, OptionMenu, Spinbox, BooleanVar
)
from queue import Queue, Empty

try:
    import websocket
except ImportError:
    websocket = None

CONFIG_PATH  = Path(__file__).with_name("ball_mill_debug_config.json")
DEFAULT_HOST = "my-ball-mill.local"
DEFAULT_PORT = 80

PRESETS = [
    {"name": "Fine Grind",  "mode": "time",      "value": 45 * 60, "rpm": 60, "drum": "B", "weight": 250, "material": "Quartz"},
    {"name": "Coarse Mix",  "mode": "rotations",  "value": 1200,    "rpm": 40, "drum": "A", "weight": 300, "material": "Steel"},
]

# ── Telemetry pretty-printer ──────────────────────────────────────────────────

def _fmt_telemetry(raw: str) -> str:
    try:
        d = json.loads(raw)
    except Exception:
        return raw
    parts = []
    if "status" in d:
        parts.append(f"status={d['status']}")
    if "rpm" in d:
        parts.append(f"rpm={d['rpm']:.1f}" if isinstance(d["rpm"], float) else f"rpm={d['rpm']}")
    if "revolutions" in d:
        parts.append(f"rev={d['revolutions']}")
    if "elapsed_s" in d:
        parts.append(f"t={d['elapsed_s']}s")
    if "power_w" in d and d["power_w"]:
        parts.append(f"P={d['power_w']:.1f}W")
    if "voltage" in d and d["voltage"]:
        parts.append(f"V={d['voltage']:.2f}V")
    if "current" in d and d["current"]:
        parts.append(f"I={d['current']:.2f}A")
    summary = "  ".join(parts) if parts else raw
    return f"{summary}\n    raw: {raw}"


class BallMillDebugTool:
    def __init__(self):
        self.root = Tk()
        self.root.title("Ball Mill Debug Tool")
        self.root.geometry("960x720")

        self.host_var    = StringVar()
        self.port_var    = IntVar(value=DEFAULT_PORT)
        self.status_var  = StringVar(value="Disconnected")
        self.log_queue   = Queue()
        self.ws_thread   = None
        self.ws_app      = None
        self.ws_stop_event = threading.Event()

        self.mode_var     = StringVar(value="time")
        self.drum_var     = StringVar(value="A")
        self.rpm_var      = IntVar(value=60)
        self.value_var    = IntVar(value=0)
        self.hours_var    = IntVar(value=0)
        self.minutes_var  = IntVar(value=0)
        self.weight_var   = IntVar(value=0)
        self.material_var = StringVar(value="")

        self.runtime_rpm_var   = IntVar(value=60)
        self.runtime_value_var = IntVar(value=0)
        self.led_state_var     = BooleanVar(value=False)
        self.led_brightness_var = IntVar(value=255)

        self.load_config()
        self.create_widgets()
        self.root.after(100, self.process_log_queue)
        # Auto-test connectivity on startup
        self.root.after(400, self._auto_connect)

    # ── Config ────────────────────────────────────────────────────────────────

    def load_config(self):
        if CONFIG_PATH.exists():
            try:
                data = json.loads(CONFIG_PATH.read_text(encoding="utf-8"))
                self.host_var.set(data.get("ip", DEFAULT_HOST))
                self.port_var.set(data.get("port", DEFAULT_PORT))
                return
            except Exception:
                pass
        self.host_var.set(DEFAULT_HOST)

    def save_config(self):
        data = {"ip": self.host_var.get().strip(), "port": self.port_var.get()}
        CONFIG_PATH.write_text(json.dumps(data, indent=2), encoding="utf-8")

    # ── URL helpers ───────────────────────────────────────────────────────────

    def get_base_url(self):
        host = self.host_var.get().strip()
        if not host:
            raise ValueError("Host / IP required")
        port = self.port_var.get()
        return f"http://{host}:{port}" if port and port != 80 else f"http://{host}"

    def build_ws_url(self):
        host = self.host_var.get().strip()
        if not host:
            raise ValueError("Host / IP required")
        port = self.port_var.get()
        return f"ws://{host}:{port}/ws" if port and port != 80 else f"ws://{host}/ws"

    # ── HTTP ──────────────────────────────────────────────────────────────────

    def send_request(self, path, method="GET", body=None):
        url = urllib.parse.urljoin(self.get_base_url(), path)
        headers = {"Content-Type": "application/json"}
        data = json.dumps(body).encode() if body is not None else None
        req = urllib.request.Request(url, data=data, headers=headers, method=method)
        try:
            with urllib.request.urlopen(req, timeout=8) as resp:
                payload = resp.read().decode("utf-8")
                try:
                    return json.loads(payload)
                except Exception:
                    return {"raw": payload}
        except urllib.error.HTTPError as err:
            raise RuntimeError(f"HTTP {err.code}: {err.read().decode()}")
        except Exception as err:
            msg = str(err)
            if "getaddrinfo failed" in msg and ".local" in self.host_var.get():
                raise RuntimeError(
                    f"{msg}\n  Hint: .local mDNS does not resolve on Windows without Bonjour.\n"
                    "  Use the direct IP address instead."
                )
            raise RuntimeError(msg)

    # ── UI ────────────────────────────────────────────────────────────────────

    def create_widgets(self):
        top = Frame(self.root)
        top.pack(fill="x", padx=8, pady=8)

        Label(top, text="Host / IP:").grid(row=0, column=0, sticky="w")
        Entry(top, textvariable=self.host_var, width=24).grid(row=0, column=1, sticky="w")
        Label(top, text="Port:").grid(row=0, column=2, sticky="w", padx=(12, 0))
        Spinbox(top, from_=1, to=65535, textvariable=self.port_var, width=8).grid(row=0, column=3, sticky="w")
        Button(top, text="Save",           command=self.on_save).grid(row=0, column=4, padx=6)
        Button(top, text="Test /status",   command=self.on_get_status).grid(row=0, column=5, padx=6)
        Button(top, text="Connect WS",     command=self.on_connect_ws).grid(row=0, column=6, padx=6)
        Button(top, text="Disconnect WS",  command=self.on_disconnect_ws).grid(row=0, column=7, padx=6)

        sf = Frame(self.root)
        sf.pack(fill="x", padx=8)
        Label(sf, text="Connection:").pack(side="left")
        self.status_label = Label(sf, textvariable=self.status_var, fg="gray")
        self.status_label.pack(side="left", padx=(4, 0))

        for builder in [
            self.build_control_section,
            self.build_runtime_section,
            self.build_led_section,
            self.build_presets_section,
        ]:
            f = Frame(self.root, bd=1, relief="groove")
            f.pack(fill="x", padx=8, pady=4)
            builder(f)

        log_frame = Frame(self.root, bd=1, relief="groove")
        log_frame.pack(fill="both", expand=True, padx=8, pady=4)
        self.build_log_section(log_frame)

    def build_control_section(self, parent):
        Label(parent, text="Control / Config", font=("", 9, "bold")).grid(
            row=0, column=0, columnspan=6, sticky="w", padx=4, pady=2)

        Label(parent, text="Mode:").grid(row=1, column=0, sticky="w", padx=4)
        OptionMenu(parent, self.mode_var, "time", "rotations", "manual").grid(row=1, column=1, sticky="w")
        Label(parent, text="RPM:").grid(row=1, column=2, sticky="w", padx=4)
        Spinbox(parent, from_=1, to=200, textvariable=self.rpm_var, width=6).grid(row=1, column=3, sticky="w")
        Label(parent, text="Drum:").grid(row=1, column=4, sticky="w", padx=4)
        OptionMenu(parent, self.drum_var, "A", "B", "C").grid(row=1, column=5, sticky="w")

        Label(parent, text="Hours:").grid(row=2, column=0, sticky="w", padx=4, pady=4)
        Spinbox(parent, from_=0, to=99, textvariable=self.hours_var, width=6).grid(row=2, column=1, sticky="w")
        Label(parent, text="Minutes:").grid(row=2, column=2, sticky="w", padx=4)
        Spinbox(parent, from_=0, to=59, textvariable=self.minutes_var, width=6).grid(row=2, column=3, sticky="w")
        Label(parent, text="Value:").grid(row=2, column=4, sticky="w", padx=4)
        Spinbox(parent, from_=0, to=100000, textvariable=self.value_var, width=10).grid(row=2, column=5, sticky="w")

        Label(parent, text="Weight (g):").grid(row=3, column=0, sticky="w", padx=4, pady=4)
        Spinbox(parent, from_=0, to=2000, textvariable=self.weight_var, width=8).grid(row=3, column=1, sticky="w")
        Label(parent, text="Material:").grid(row=3, column=2, sticky="w", padx=4)
        Entry(parent, textvariable=self.material_var, width=16).grid(row=3, column=3, columnspan=2, sticky="w")

        Button(parent, text="Send Config", command=self.on_send_config, width=14).grid(row=4, column=0, columnspan=2, pady=6)
        Button(parent, text="START", command=self.on_start,  bg="#4caf50", fg="white", width=10).grid(row=4, column=2, pady=6)
        Button(parent, text="PAUSE", command=self.on_pause,  bg="#ff9800", fg="white", width=10).grid(row=4, column=3, pady=6)
        Button(parent, text="STOP",  command=self.on_stop,   bg="#f44336", fg="white", width=10).grid(row=4, column=4, pady=6)

    def build_runtime_section(self, parent):
        Label(parent, text="Runtime Adjustment", font=("", 9, "bold")).grid(
            row=0, column=0, columnspan=6, sticky="w", padx=4, pady=2)
        Label(parent, text="RPM:").grid(row=1, column=0, sticky="w", padx=4)
        Spinbox(parent, from_=1, to=200, textvariable=self.runtime_rpm_var, width=6).grid(row=1, column=1, sticky="w")
        Label(parent, text="Value:").grid(row=1, column=2, sticky="w", padx=4)
        Spinbox(parent, from_=0, to=100000, textvariable=self.runtime_value_var, width=10).grid(row=1, column=3, sticky="w")
        Button(parent, text="Send Runtime Update", command=self.on_runtime_update, width=18).grid(row=1, column=4, columnspan=2, padx=4)

    def build_led_section(self, parent):
        Label(parent, text="LED Control", font=("", 9, "bold")).grid(
            row=0, column=0, columnspan=6, sticky="w", padx=4, pady=2)
        Button(parent, text="LED ON",  command=lambda: self.on_led(True),  width=10, bg="#fffde7").grid(row=1, column=0, pady=4, padx=4)
        Button(parent, text="LED OFF", command=lambda: self.on_led(False), width=10).grid(row=1, column=1, pady=4, padx=4)
        Label(parent, text="Brightness:").grid(row=1, column=2, sticky="w", padx=4)
        Spinbox(parent, from_=0, to=255, textvariable=self.led_brightness_var, width=8).grid(row=1, column=3, sticky="w")

    def build_presets_section(self, parent):
        Label(parent, text="Presets", font=("", 9, "bold")).grid(
            row=0, column=0, columnspan=5, sticky="w", padx=4, pady=2)
        for i, p in enumerate(PRESETS):
            label = f"{p['name']} ({p['mode']})"
            Button(parent, text=label, command=lambda pr=p: self.load_preset(pr), width=24).grid(
                row=i + 1, column=0, columnspan=2, sticky="w", padx=4, pady=2)
            Label(parent, text=f"RPM {p['rpm']}, drum {p['drum']}, val {p['value']}").grid(
                row=i + 1, column=2, columnspan=3, sticky="w", padx=4)

    def build_log_section(self, parent):
        Label(parent, text="Telemetry / Log", font=("", 9, "bold")).pack(anchor="w", padx=4, pady=2)
        self.log_text = Text(parent, wrap="word", height=16, font=("Courier", 9))
        sb = Scrollbar(parent, command=self.log_text.yview)
        sb.pack(side="right", fill="y")
        self.log_text.configure(yscrollcommand=sb.set)
        self.log_text.pack(fill="both", expand=True, padx=4, pady=(0, 4))

    # ── Log helpers ───────────────────────────────────────────────────────────

    def _set_status(self, text, color="gray"):
        self.status_var.set(text)
        self.status_label.configure(fg=color)

    def append_log(self, message):
        ts = time.strftime("%H:%M:%S")
        self.log_text.configure(state=NORMAL)
        self.log_text.insert(END, f"[{ts}] {message}\n")
        self.log_text.see(END)
        self.log_text.configure(state=DISABLED)

    def process_log_queue(self):
        while True:
            try:
                msg = self.log_queue.get_nowait()
            except Empty:
                break
            self.append_log(msg)
        self.root.after(100, self.process_log_queue)

    # ── Event handlers ────────────────────────────────────────────────────────

    def on_save(self):
        try:
            self.save_config()
            self.log_queue.put(f"Saved: {self.host_var.get().strip()}:{self.port_var.get()}")
        except Exception as err:
            self.log_queue.put(f"Save error: {err}")

    def on_get_status(self):
        def _run():
            try:
                data = self.send_request("/status")
                self.log_queue.put(f"Status OK: {json.dumps(data)}")
                self.root.after(0, lambda: self._set_status("Reachable ✓", "green"))
            except Exception as err:
                self.log_queue.put(f"Status error: {err}")
                self.root.after(0, lambda: self._set_status("Unreachable ✗", "red"))
        threading.Thread(target=_run, daemon=True).start()

    def on_send_config(self):
        try:
            self.send_config()
            self.log_queue.put("Config sent")
        except Exception as err:
            self.log_queue.put(f"Config error: {err}")

    def on_start(self):
        def _run():
            try:
                self.send_config()
                self.send_request("/control/start", method="POST")
                self.log_queue.put("Config + START sent")
                self.root.after(0, lambda: self._set_status("Running", "green"))
            except Exception as err:
                self.log_queue.put(f"Start error: {err}")
        threading.Thread(target=_run, daemon=True).start()

    def on_pause(self):
        def _run():
            try:
                self.send_request("/control/pause", method="POST")
                self.log_queue.put("PAUSE sent")
                self.root.after(0, lambda: self._set_status("Paused", "#ff9800"))
            except Exception as err:
                self.log_queue.put(f"Pause error: {err}")
        threading.Thread(target=_run, daemon=True).start()

    def on_stop(self):
        def _run():
            try:
                self.send_request("/control/stop", method="POST")
                self.log_queue.put("STOP sent")
                self.root.after(0, lambda: self._set_status("Stopped", "gray"))
            except Exception as err:
                self.log_queue.put(f"Stop error: {err}")
        threading.Thread(target=_run, daemon=True).start()

    def on_runtime_update(self):
        def _run():
            try:
                payload = {"rpm": int(self.runtime_rpm_var.get()), "value": int(self.runtime_value_var.get())}
                self.send_request("/control/runtime_update", method="POST", body=payload)
                self.log_queue.put(f"Runtime update: {payload}")
            except Exception as err:
                self.log_queue.put(f"Runtime update error: {err}")
        threading.Thread(target=_run, daemon=True).start()

    def on_led(self, state: bool):
        def _run():
            try:
                body = {"state": "on" if state else "off", "brightness": int(self.led_brightness_var.get())}
                self.send_request("/control/led", method="POST", body=body)
                self.led_state_var.set(state)
                self.log_queue.put(f"LED: {body}")
            except Exception as err:
                self.log_queue.put(f"LED error: {err}")
        threading.Thread(target=_run, daemon=True).start()

    def on_connect_ws(self):
        if websocket is None:
            self.log_queue.put("Install websocket-client:  pip install websocket-client")
            return
        if self.ws_thread and self.ws_thread.is_alive():
            self.log_queue.put("WebSocket already connected")
            return
        self.ws_stop_event.clear()
        self.ws_thread = threading.Thread(target=self._ws_loop, daemon=True)
        self.ws_thread.start()
        self._set_status("WebSocket connecting…", "blue")

    def on_disconnect_ws(self):
        self.ws_stop_event.set()
        if self.ws_app:
            try:
                self.ws_app.close()
            except Exception:
                pass
            self.ws_app = None
        self._set_status("Disconnected", "gray")
        self.log_queue.put("WebSocket disconnected")

    # ── WebSocket loop ────────────────────────────────────────────────────────

    def _ws_loop(self):
        try:
            url = self.build_ws_url()
        except Exception as err:
            self.log_queue.put(f"WS URL error: {err}")
            return

        def on_open(*_):
            self.log_queue.put(f"WebSocket connected → {url}")
            self.root.after(0, lambda: self._set_status("WS connected", "green"))

        def on_message(_, message):
            self.log_queue.put(f"Telemetry: {_fmt_telemetry(message)}")

        def on_error(_, error):
            self.log_queue.put(f"WS error: {error}")
            self.root.after(0, lambda: self._set_status("WS error", "red"))

        def on_close(*_):
            self.log_queue.put("WS closed")
            self.root.after(0, lambda: self._set_status("WS disconnected", "gray"))

        self.ws_app = websocket.WebSocketApp(
            url, on_open=on_open, on_message=on_message,
            on_error=on_error, on_close=on_close,
        )
        try:
            self.ws_app.run_forever(ping_interval=0)
        except Exception as err:
            self.log_queue.put(f"WS loop error: {err}")
        finally:
            self.ws_app = None

    # ── Helpers ───────────────────────────────────────────────────────────────

    def send_config(self):
        mode  = self.mode_var.get()
        value = int(self.value_var.get())
        if mode == "time":
            value = int(self.hours_var.get()) * 3600 + int(self.minutes_var.get()) * 60
        payload = {
            "mode":     mode,
            "value":    value,
            "rpm":      int(self.rpm_var.get()),
            "drum":     self.drum_var.get(),
            "weight":   int(self.weight_var.get()),
            "material": self.material_var.get().strip(),
        }
        self.send_request("/control/config", method="POST", body=payload)
        self.log_queue.put(f"Config: {json.dumps(payload)}")

    def load_preset(self, p):
        self.mode_var.set(p["mode"])
        self.rpm_var.set(p["rpm"])
        self.drum_var.set(p["drum"])
        self.value_var.set(p["value"])
        self.weight_var.set(p["weight"])
        self.material_var.set(p["material"])
        self.hours_var.set(p["value"] // 3600   if p["mode"] == "time" else 0)
        self.minutes_var.set((p["value"] % 3600) // 60 if p["mode"] == "time" else 0)
        self.log_queue.put(f"Preset loaded: {p['name']}")

    def _auto_connect(self):
        self.log_queue.put(f"Auto-testing {self.host_var.get().strip()} …")
        self.on_get_status()

    def run(self):
        self.append_log(f"Ball Mill Debug Tool — host: {self.host_var.get().strip()}")
        if websocket is None:
            self.append_log("Tip: pip install websocket-client  (for live telemetry)")
        self.root.mainloop()


if __name__ == "__main__":
    BallMillDebugTool().run()
