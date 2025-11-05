#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os
import struct
import select
import time
import datetime as dt
import threading
from tkinter import Tk, Canvas, Entry
from matplotlib.figure import Figure
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg

DEVICE = "/dev/nxp_simtemp"
SYSFS_PATH = "/sys/class/nxp_simtemp/nxp_simtemp"

BG_COLOR = "#010E29"
FG_COLOR = "white"

def write_sysfs(attr, value):
    path = f"{SYSFS_PATH}/{attr}"
    try:
        with open(path, "w") as f:
            f.write(str(value))
    except Exception as e:
        print(f"[ERROR] Write Failed {path}: {e}")


def read_sysfs(attr):
    path = f"{SYSFS_PATH}/{attr}"
    try:
        with open(path, "r") as f:
            return f.read().strip()
    except Exception as e:
        print(f"[ERROR] Read Failed {path}: {e}")
        return "N/A"

class SimTempApp:
    def __init__(self, window: Tk):
        
        self.window = window
        window.title("NXP SIMTEMP GUI")
        window.geometry("1100x460")
        window.configure(bg=BG_COLOR)
        window.resizable(False, False)

        self.running = False
        self.alpha = 0.5
        self.filtered_val = None
        self.times, self.temps, self.filtered = [], [], []

        
        self._setup_plot()
        self._setup_left_panel()
        self._setup_right_panel()

    def _setup_plot(self):
        self.fig = Figure(figsize=(5.5, 3.5), dpi=100)
        self.fig.patch.set_facecolor(BG_COLOR)
        self.ax = self.fig.add_subplot(111)
        self._configure_axes()

        (self.line_raw,) = self.ax.plot([], [], lw=2, color="#4DD0E1", label="Raw")
        (self.line_filt,) = self.ax.plot([], [], lw=2, color="#FFA726", label="Filtered")
        self._configure_legend()

        self.plot_widget = FigureCanvasTkAgg(self.fig, master=self.window)
        plot_widget = self.plot_widget.get_tk_widget()
        plot_widget.configure(bg=BG_COLOR, highlightthickness=0, bd=0)
        plot_widget.place(x=20, y=40)

    def _configure_axes(self):
        self.ax.set_facecolor(BG_COLOR)
        self.ax.set_title("Temperature (°C)", color=FG_COLOR)
        self.ax.set_xlabel("Time (s)", color=FG_COLOR)
        self.ax.set_ylabel("°C", color=FG_COLOR)
        self.ax.tick_params(colors=FG_COLOR)
        for spine in self.ax.spines.values():
            spine.set_color(FG_COLOR)
        self.ax.grid(True, alpha=0.25, color=FG_COLOR)
        self.ax.set_ylim(35, 50)

    def _configure_legend(self):
        leg = self.ax.legend()
        for txt in leg.get_texts():
            txt.set_color(FG_COLOR)
        leg.get_frame().set_alpha(0.0)

    def _setup_left_panel(self):
        self.canvas_fig = Canvas(self.window, bg=BG_COLOR, height=460, width=200, bd=0, highlightthickness=0)
        self.canvas_fig.place(x=580, y=0)

        self.temp_text = self.canvas_fig.create_text(
            70, 100, text="--.- °C", fill=FG_COLOR, anchor="w", font=("Arial", 24, "bold")
        )
        self.circle = self.canvas_fig.create_oval(70, 200, 130, 260, fill=FG_COLOR, outline="")
        self.triangle = self.canvas_fig.create_polygon(75, 330, 145, 360, 75, 390, fill=FG_COLOR, outline="")
        self.canvas_fig.tag_bind(self.triangle, "<Button-1>", self.on_play_click)

    def _setup_right_panel(self):
        self.canvas_txt = Canvas(self.window, bg=BG_COLOR, height=456, width=300, bd=0, highlightthickness=0)
        self.canvas_txt.place(x=780, y=0)

        labels = [("Sampling", 33), ("Threshold", 167), ("Mode", 301)]
        for text, y in labels:
            self.canvas_txt.create_text(80, y, anchor="nw", text=text, fill=FG_COLOR, font=("Inter Light", 28 * -1))

        defaults = [("1000", 89), ("35000", 223), ("0", 355)]
        self.entries = []
        for default, y in defaults:
            entry = Entry(bd=0, bg=FG_COLOR, fg="#000716", highlightthickness=0)
            entry.place(x=850, y=y, width=168, height=42)
            entry.insert(0, default)
            self.entries.append(entry)

    def on_play_click(self, _event=None):
        if self.running:
            self.stop()
        else:
            self.start()

    def start(self):
        self.running = True
        self.canvas_fig.itemconfig(self.triangle, fill="#7CFC00")

        
        write_sysfs("sampling", self.entries[0].get())
        write_sysfs("threshold", self.entries[1].get())
        write_sysfs("mode", self.entries[2].get())

        
        threading.Thread(target=self._loop_read, daemon=True).start()

    def stop(self):
        self.running = False
        self.canvas_fig.itemconfig(self.triangle, fill=FG_COLOR)

    def exp_filter(self, new_val: float) -> float:
        if self.filtered_val is None:
            self.filtered_val = new_val
        else:
            self.filtered_val = self.alpha * new_val + (1 - self.alpha) * self.filtered_val
        return self.filtered_val

    def _loop_read(self):
        try:
            fd = os.open(DEVICE, os.O_RDONLY)
        except Exception as e:
            print(f"[ERROR] CANT OPEN {DEVICE}: {e}")
            self.stop()
            return

        while self.running:
            try:
                r, _, _ = select.select([fd], [], [], 1)
                if not r:
                    continue
                data = os.read(fd, 16)
                if len(data) != 16:
                    continue
                ts, temp_mC, flags = struct.unpack("Q i I", data)
                temp_C = temp_mC / 1000.0
                alert = 1 if (flags & 2) else 0

                filt = self.exp_filter(temp_C)
                self.times.append(dt.datetime.now())
                self.temps.append(temp_C)
                self.filtered.append(filt)

                if len(self.times) > 300:
                    self.times = self.times[-300:]
                    self.temps = self.temps[-300:]
                    self.filtered = self.filtered[-300:]

                self._update_widgets(temp_C, alert)
                self._update_plot()
                time.sleep(0.1)
            except Exception as e:
                print(f"[WARN] Reading Device Failed {e}")
                break

        os.close(fd)
        print("[INFO] Reading Stopped")

    def _update_widgets(self, temp: float, alert: bool):
        self.canvas_fig.itemconfig(self.temp_text, text=f"{temp:.1f} °C")
        self.canvas_fig.itemconfig(self.circle, fill="#FF0000" if alert else "#7CFC00")

    def _update_plot(self):
        if len(self.times) < 2:
            return
        x = [(t - self.times[0]).total_seconds() for t in self.times]
        self.line_raw.set_data(x, self.temps)
        self.line_filt.set_data(x, self.filtered)
        self.ax.set_xlim(0, max(10, x[-1]))
        self.plot_widget.draw_idle()

if __name__ == "__main__":
    root = Tk()
    app = SimTempApp(root)
    root.mainloop()
