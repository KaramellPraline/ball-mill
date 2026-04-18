#!/usr/bin/env python3
"""Ball Mill ESP32 debug tool.

Provides a simple Tkinter UI for manual IP entry, HTTP control, runtime updates,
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
from tkinter import Tk, Frame, Label, Entry, Button, StringVar, IntVar, Text, Scrollbar, END, DISABLED, NORMAL, OptionMenu, Spinbox, BooleanVar
from queue import Queue, Empty

try:
    import websocket
except ImportError:
    websocket = None

CONFIG_PATH = Path(__file__).with_name("ball_mill_debug_config.json")
DEFAULT_PORT = 80

PRESETS = [
    {
        "name": "Fine Grind",
        "mode": "time",
        "value": 45 * 60,
        "rpm": 60,
        "drum": "B",
        "weight": 250,
        "material": "Quartz"
    },
    {
        "name": "Coarse Mix",
        "mode": "rotations",
        "value": 1200,
        "rpm": 40,
        "drum": "A",
        "weight": 300,
        "material": "Steel"
    }
]


class BallMillDebugTool:
    def __init__(self):
        self.root = Tk()
        self.root.title("Ball Mill Debug Tool")
        self.root.geometry("900x680")

        self.ip_var = StringVar()
        self.port_var = IntVar(value=DEFAULT_PORT)
        self.status_var = StringVar(value="Disconnected")
        self.telemetry_var = StringVar(value="No telemetry yet")
        self.log_queue = Queue()
        self.ws_thread = None
        self.ws_app = None
        self.ws_stop_event = threading.Event()

        self.mode_var = StringVar(value="time")
        self.drum_var = StringVar(value="A")
        self.rpm_var = IntVar(value=60)
        self.value_var = IntVar(value=0)
        self.hours_var = IntVar(value=0)
        self.minutes_var = IntVar(value=0)
        self.weight_var = IntVar(value=0)
        self.material_var = StringVar(value="")

        self.runtime_rpm_var = IntVar(value=60)
        self.runtime_value_var = IntVar(value=0)
        self.led_state_var = BooleanVar(value=False)
        self.led_brightness_var = IntVar(value=255)

        self.load_config()
        self.create_widgets()
        self.root.after(100, self.process_log_queue)

    def load_config(self):
        if CONFIG_PATH.exists():
            try:
                data = json.loads(CONFIG_PATH.read_text(encoding="utf-8"))
                self.ip_var.set(data.get("ip", ""))
                self.port_var.set(data.get("port", DEFAULT_PORT))
            except Exception:
                pass

    def save_config(self):
        data = {
            "ip": self.ip_var.get().strip(),
            "port": self.port_var.get(),
        }
        CONFIG_PATH.write_text(json.dumps(data, indent=2), encoding="utf-8")

    def get_base_url(self):
        ip = self.ip_var.get().strip()
        if not ip:
            raise ValueError("IP address is required")
        port = self.port_var.get()
        return f"http://{ip}:{port}" if port and port != 80 else f"http://{ip}"

    def build_url(self, path):
        return urllib.parse.urljoin(self.get_base_url(), path)

    def send_request(self, path, method="GET", body=None):
        url = self.build_url(path)
        headers = {"Content-Type": "application/json"}
        data = None
        if body is not None:
            data = json.dumps(body).encode("utf-8")
        req = urllib.request.Request(url, data=data, headers=headers, method=method)
        try:
            with urllib.request.urlopen(req, timeout=8) as resp:
                payload = resp.read().decode("utf-8")
                try:
                    return json.loads(payload)
                except Exception:
                    return {"raw": payload}
        except urllib.error.HTTPError as err:
            payload = err.read().decode("utf-8")
            raise RuntimeError(f"HTTP {err.code}: {payload}")
        except Exception as err:
            raise RuntimeError(str(err))

    def create_widgets(self):
        top_frame = Frame(self.root)
        top_frame.pack(fill="x", padx=8, pady=8)

        Label(top_frame, text="ESP IP:").grid(row=0, column=0, sticky="w")
        Entry(top_frame, textvariable=self.ip_var, width=20).grid(row=0, column=1, sticky="w")
        Label(top_frame, text="Port:").grid(row=0, column=2, sticky="w", padx=(12, 0))
        Spinbox(top_frame, from_=1, to=65535, textvariable=self.port_var, width=8).grid(row=0, column=3, sticky="w")
        Button(top_frame, text="Save IP", command=self.on_save_ip).grid(row=0, column=4, padx=8)
        Button(top_frame, text="Test /status", command=self.on_get_status).grid(row=0, column=5, padx=8)
        Button(top_frame, text="Connect WS", command=self.on_connect_ws).grid(row=0, column=6, padx=8)
        Button(top_frame, text="Disconnect WS", command=self.on_disconnect_ws).grid(row=0, column=7, padx=8)

        status_frame = Frame(self.root)
        status_frame.pack(fill="x", padx=8)
        Label(status_frame, text="Connection:").pack(side="left")
        Label(status_frame, textvariable=self.status_var, fg="blue").pack(side="left", padx=(4, 0))

        controls_frame = Frame(self.root, bd=1, relief="groove")
        controls_frame.pack(fill="x", padx=8, pady=6)
        self.build_control_section(controls_frame)

        runtime_frame = Frame(self.root, bd=1, relief="groove")
        runtime_frame.pack(fill="x", padx=8, pady=6)
        self.build_runtime_section(runtime_frame)

        led_frame = Frame(self.root, bd=1, relief="groove")
        led_frame.pack(fill="x", padx=8, pady=6)
        self.build_led_section(led_frame)

        presets_frame = Frame(self.root, bd=1, relief="groove")
        presets_frame.pack(fill="x", padx=8, pady=6)
        self.build_presets_section(presets_frame)

        log_frame = Frame(self.root, bd=1, relief="groove")
        log_frame.pack(fill="both", expand=True, padx=8, pady=6)
        self.build_log_section(log_frame)

    def build_control_section(self, parent):
        Label(parent, text="Control / Config").grid(row=0, column=0, columnspan=6, sticky="w", padx=4, pady=4)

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

        Button(parent, text="Send Config", command=self.on_send_config, width=14).grid(row=4, column=0, columnspan=2, pady=8)
        Button(parent, text="START", command=self.on_start, bg="#4caf50", fg="white", width=10).grid(row=4, column=2, pady=8)
        Button(parent, text="PAUSE", command=self.on_pause, bg="#ff9800", fg="white", width=10).grid(row=4, column=3, pady=8)
        Button(parent, text="STOP", command=self.on_stop, bg="#f44336", fg="white", width=10).grid(row=4, column=4, pady=8)

    def build_runtime_section(self, parent):
        Label(parent, text="Runtime Adjustment").grid(row=0, column=0, columnspan=6, sticky="w", padx=4, pady=4)
        Label(parent, text="RPM:").grid(row=1, column=0, sticky="w", padx=4)
        Spinbox(parent, from_=1, to=200, textvariable=self.runtime_rpm_var, width=6).grid(row=1, column=1, sticky="w")
        Label(parent, text="Value:").grid(row=1, column=2, sticky="w", padx=4)
        Spinbox(parent, from_=0, to=100000, textvariable=self.runtime_value_var, width=10).grid(row=1, column=3, sticky="w")
        Button(parent, text="Send Runtime Update", command=self.on_runtime_update, width=18).grid(row=1, column=4, columnspan=2, padx=4)

    def build_led_section(self, parent):
        Label(parent, text="LED Control").grid(row=0, column=0, columnspan=6, sticky="w", padx=4, pady=4)
        Button(parent, text="ON", command=lambda: self.on_led(True), width=10).grid(row=1, column=0, pady=4, padx=4)
        Button(parent, text="OFF", command=lambda: self.on_led(False), width=10).grid(row=1, column=1, pady=4, padx=4)
        Label(parent, text="Brightness:").grid(row=1, column=2, sticky="w", padx=4)
        Spinbox(parent, from_=0, to=255, textvariable=self.led_brightness_var, width=8).grid(row=1, column=3, sticky="w")
        Button(parent, text="Send LED", command=lambda: self.on_led(self.led_state_var.get()), width=12).grid(row=1, column=4, pady=4, padx=4)
        self.led_state_var.set(False)

    def build_presets_section(self, parent):
        Label(parent, text="Presets").grid(row=0, column=0, columnspan=5, sticky="w", padx=4, pady=4)
        for index, preset in enumerate(PRESETS):
            row = index + 1
            label = f"{preset['name']} ({preset['mode']})"
            Button(parent, text=label, command=lambda p=preset: self.load_preset(p), width=24).grid(row=row, column=0, columnspan=2, sticky="w", padx=4, pady=2)
            Label(parent, text=f"RPM {preset['rpm']}, {preset['drum']}, {preset['value']}").grid(row=row, column=2, columnspan=3, sticky="w", padx=4)

    def build_log_section(self, parent):
        Label(parent, text="Telemetry / Log").pack(anchor="w", padx=4, pady=4)
        text_area = Text(parent, wrap="word", height=18)
        text_area.pack(fill="both", expand=True, padx=4, pady=(0, 4))
        scrollbar = Scrollbar(parent, command=text_area.yview)
        scrollbar.pack(side="right", fill="y")
        text_area.configure(yscrollcommand=scrollbar.set)
        self.log_text = text_area

    def append_log(self, message):
        timestamp = time.strftime("%H:%M:%S")
        self.log_text.configure(state=NORMAL)
        self.log_text.insert(END, f"[{timestamp}] {message}\n")
        self.log_text.see(END)
        self.log_text.configure(state=DISABLED)

    def process_log_queue(self):
        while True:
            try:
                message = self.log_queue.get_nowait()
            except Empty:
                break
            self.append_log(message)
        self.root.after(100, self.process_log_queue)

    def on_save_ip(self):
        try:
            self.save_config()
            self.status_var.set("IP saved")
            self.log_queue.put("Saved IP/port settings")
        except Exception as err:
            self.status_var.set("Save failed")
            self.log_queue.put(f"Save error: {err}")

    def on_send_config(self):
        try:
            self.send_config()
            self.log_queue.put("Config sent")
        except Exception as err:
            self.log_queue.put(f"Config error: {err}")

    def on_start(self):
        try:
            self.send_config()
            self.send_request("/control/start", method="POST")
            self.log_queue.put("Config sent and START command sent")
        except Exception as err:
            self.log_queue.put(f"Start error: {err}")

    def on_pause(self):
        try:
            self.send_request("/control/pause", method="POST")
            self.log_queue.put("PAUSE command sent")
        except Exception as err:
            self.log_queue.put(f"Pause error: {err}")

    def on_stop(self):
        try:
            self.send_request("/control/stop", method="POST")
            self.log_queue.put("STOP command sent")
        except Exception as err:
            self.log_queue.put(f"Stop error: {err}")

    def on_runtime_update(self):
        try:
            payload = {
                "rpm": int(self.runtime_rpm_var.get()),
                "value": int(self.runtime_value_var.get()),
            }
            self.send_request("/control/runtime_update", method="POST", body=payload)
            self.log_queue.put(f"Runtime update sent: {payload}")
        except Exception as err:
            self.log_queue.put(f"Runtime update error: {err}")

    def on_led(self, state):
        try:
            body = {
                "state": "on" if state else "off",
                "brightness": int(self.led_brightness_var.get()),
            }
            self.send_request("/control/led", method="POST", body=body)
            self.led_state_var.set(state)
            self.log_queue.put(f"LED command sent: {body}")
        except Exception as err:
            self.log_queue.put(f"LED error: {err}")

    def on_get_status(self):
        try:
            data = self.send_request("/status", method="GET")
            self.status_var.set("Status OK")
            self.log_queue.put(f"Status: {json.dumps(data)}")
        except Exception as err:
            self.status_var.set("Status failed")
            self.log_queue.put(f"Status error: {err}")

    def on_connect_ws(self):
        if websocket is None:
            self.log_queue.put("WebSocket client library not installed. Install websocket-client.")
            return
        if self.ws_thread and self.ws_thread.is_alive():
            self.log_queue.put("WebSocket already connected")
            return
        self.ws_stop_event.clear()
        self.ws_thread = threading.Thread(target=self.run_ws_loop, daemon=True)
        self.ws_thread.start()
        self.status_var.set("WebSocket connecting...")

    def on_disconnect_ws(self):
        if self.ws_app:
            self.ws_stop_event.set()
            try:
                self.ws_app.close()
            except Exception:
                pass
            self.ws_app = None
        self.status_var.set("WebSocket disconnected")
        self.log_queue.put("WebSocket disconnected")

    def run_ws_loop(self):
        try:
            url = self.build_ws_url()
        except Exception as err:
            self.log_queue.put(f"WS URL error: {err}")
            self.status_var.set("WebSocket error")
            return

        def on_open(ws):
            self.log_queue.put(f"WebSocket opened to {url}")
            self.status_var.set("WebSocket connected")

        def on_message(ws, message):
            self.log_queue.put(f"Telemetry: {message}")

        def on_error(ws, error):
            self.log_queue.put(f"WebSocket error: {error}")
            self.status_var.set("WebSocket error")

        def on_close(ws, close_status_code, close_msg):
            self.log_queue.put("WebSocket closed")
            self.status_var.set("WebSocket disconnected")

        self.ws_app = websocket.WebSocketApp(
            self.build_ws_url(),
            on_open=on_open,
            on_message=on_message,
            on_error=on_error,
            on_close=on_close,
        )
        try:
            # Disable automatic ping/pong if the ESP server does not respond.
            self.ws_app.run_forever(ping_interval=0)
        except Exception as err:
            self.log_queue.put(f"WebSocket loop error: {err}")
            self.status_var.set("WebSocket error")
        finally:
            self.ws_app = None

    def build_ws_url(self):
        ip = self.ip_var.get().strip()
        if not ip:
            raise ValueError("IP address is required")
        port = self.port_var.get()
        if port and port != 80:
            return f"ws://{ip}:{port}/ws"
        return f"ws://{ip}/ws"

    def send_config(self):
        mode = self.mode_var.get()
        value = int(self.value_var.get())
        if mode == "time":
            value = int(self.hours_var.get()) * 3600 + int(self.minutes_var.get()) * 60
        payload = {
            "mode": mode,
            "value": value,
            "rpm": int(self.rpm_var.get()),
            "drum": self.drum_var.get(),
            "weight": int(self.weight_var.get()),
            "material": self.material_var.get().strip(),
        }
        self.send_request("/control/config", method="POST", body=payload)
        self.log_queue.put(f"Config payload: {json.dumps(payload)}")

    def load_preset(self, preset):
        self.mode_var.set(preset["mode"])
        self.rpm_var.set(preset["rpm"])
        self.drum_var.set(preset["drum"])
        self.value_var.set(preset["value"])
        self.weight_var.set(preset["weight"])
        self.material_var.set(preset["material"])
        self.hours_var.set(preset["value"] // 3600 if preset["mode"] == "time" else 0)
        self.minutes_var.set((preset["value"] % 3600) // 60 if preset["mode"] == "time" else 0)
        self.log_queue.put(f"Loaded preset: {preset['name']}")

    def run(self):
        self.append_log("Ball Mill Debug Tool started")
        if websocket is None:
            self.append_log("Install websocket-client for live WS telemetry: pip install websocket-client")
        self.root.mainloop()


if __name__ == "__main__":
    app = BallMillDebugTool()
    app.run()
