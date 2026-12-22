#!/usr/bin/env python3

import struct
import sys
import time
from pathlib import Path

import numpy as np
import serial
import matplotlib.pyplot as plt
from matplotlib.patches import Patch
from matplotlib.ticker import NullFormatter

PORT = "COM6"
SAVE_PNG = True
SAVE_CSV = True
IMAGE_FOLDER = Path(__file__).resolve().parent / "img"
DATA_FOLDER = Path(__file__).resolve().parent / "data"
CHECK_MAX_AVERAGES = 100

SAMPLE_RATE = 48000.0
COHERENCE_MIN = 0.5
BANDS_PER_OCTAVE = 3
MAX_BOOST_DB = 5.0
MAX_CUT_DB = 12.0
CORRECTION_LOW_HZ = 45.0
CORRECTION_HIGH_HZ = 16000.0

MAGIC = b"DFST"
HEADER = struct.Struct("<4sHHII")
FRAME_SPECTRA = 1
FRAME_BANDS = 4
FRAME_FILTERS = 5


class FrameReader:
    def __init__(self, port):
        self.port = port
        self.buffer = b""

    def read_frame(self):
        waiting = self.port.in_waiting
        if waiting > 0:
            self.buffer += self.port.read(waiting)

        magic_position = self.buffer.find(MAGIC)

        if magic_position < 0:
            partial_magic = 0
            for length in (3, 2, 1):
                if self.buffer.endswith(MAGIC[:length]):
                    partial_magic = length
                    break
            text_end = len(self.buffer) - partial_magic
            if text_end > 0:
                self.print_text(self.buffer[:text_end])
                self.buffer = self.buffer[text_end:]
            return None

        if magic_position > 0:
            self.print_text(self.buffer[:magic_position])
            self.buffer = self.buffer[magic_position:]

        if len(self.buffer) < HEADER.size:
            return None

        _, frame_type, size, info, value_count = HEADER.unpack_from(self.buffer)
        frame_length = HEADER.size + 4 * value_count
        if len(self.buffer) < frame_length:
            return None

        values = np.frombuffer(self.buffer[HEADER.size:frame_length], dtype="<f4").copy()
        self.buffer = self.buffer[frame_length:]
        return frame_type, size, info, values

    def print_text(self, raw):
        sys.stdout.write(raw.decode(errors="replace"))
        sys.stdout.flush()


def h1_and_coherence(nfft, values):
    bins = nfft // 2 + 1
    pxx = values[0 * bins:1 * bins]
    pyy = values[1 * bins:2 * bins]
    pxy = values[2 * bins:3 * bins] + 1j * values[3 * bins:4 * bins]
    tiny = 1e-30
    h1 = pxy / (pxx + tiny)
    coherence = np.abs(pxy) ** 2 / (pxx * pyy + tiny)
    return h1, coherence


def peaking_filter_db(f0, q, gain_db, frequencies):
    f0 = float(f0)
    q = float(q)
    gain_db = float(gain_db)
    A = 10 ** (gain_db / 40)
    w0 = 2 * np.pi * f0 / SAMPLE_RATE
    alpha = np.sin(w0) / (2 * q)
    b0, b1, b2 = 1 + alpha * A, -2 * np.cos(w0), 1 - alpha * A
    a0, a1, a2 = 1 + alpha / A, -2 * np.cos(w0), 1 - alpha / A
    w = 2 * np.pi * np.asarray(frequencies, dtype=float) / SAMPLE_RATE
    num = b0*b0 + b1*b1 + b2*b2 + 2*(b0*b1 + b1*b2)*np.cos(w) + 2*b0*b2*np.cos(2*w)
    den = a0*a0 + a1*a1 + a2*a2 + 2*(a0*a1 + a1*a2)*np.cos(w) + 2*a0*a2*np.cos(2*w)
    return 10 * np.log10(num / den)


def all_filters_db(filters, frequencies):
    total = np.zeros(np.size(frequencies))
    for f0, q, gain_db in filters:
        total += peaking_filter_db(f0, q, gain_db, frequencies)
    return total


OCTAVES = [31.5, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000]
THIRD_OCTAVES = [1000 * 2 ** (k / 3) for k in range(-17, 15)]


def octave_label(frequency):
    if frequency >= 1000:
        return f"{frequency / 1000:g}k"
    return f"{frequency:g}".replace(".", ",")


def setup_frequency_axis(ax):
    ax.set_xscale("log")
    ax.set_xlim(20, SAMPLE_RATE / 2)
    ax.set_xticks(OCTAVES)
    ax.set_xticklabels([octave_label(f) for f in OCTAVES])
    ax.set_xticks(THIRD_OCTAVES, minor=True)
    ax.xaxis.set_minor_formatter(NullFormatter())
    ax.grid(True, which="major", alpha=0.4)
    ax.grid(True, which="minor", alpha=0.15)


def legend_outside(ax, handles):
    ax.legend(handles=handles, loc="upper left", bbox_to_anchor=(1.01, 1), fontsize=8)


class AutoEqWindow:
    def __init__(self):
        self.fig = None
        self.nfft = None

    def is_open(self):
        return self.fig is not None and plt.fignum_exists(self.fig.number)

    def process_events(self):
        if self.is_open():
            self.fig.canvas.flush_events()

    def create(self, nfft):
        self.fig = plt.figure("AutoEQ", figsize=(11, 8.5), layout="constrained")
        self.fig.clf()
        self.ax_h1, self.ax_correction, self.ax_coherence = self.fig.subplots(
            3, 1, sharex=True, gridspec_kw={"height_ratios": [3, 2, 2]})
        self.frequencies = (np.arange(nfft // 2 + 1) * SAMPLE_RATE / nfft)[1:]
        self.level_bars = None
        self.correction_bars = None

        (self.h1_line,) = self.ax_h1.semilogx(self.frequencies, np.zeros(self.frequencies.size),
                                              label="|H1|")
        (self.target_line,) = self.ax_h1.semilogx([], [], "k--", lw=1.5, label="target")
        legend_outside(self.ax_h1, [
            self.h1_line,
            self.target_line,
            Patch(color="C1", alpha=0.5, label="band (kehtiv)"),
            Patch(color="r", alpha=0.5, label=f"1/3 band (γ² < {COHERENCE_MIN})"),
        ])
        self.ax_h1.set_ylabel("|H1| [dB]")
        setup_frequency_axis(self.ax_h1)

        self.ax_correction.axhline(0, color="k", lw=0.8)
        self.ax_correction.axhline(MAX_BOOST_DB, color="0.5", ls=":", lw=1)
        self.ax_correction.axhline(-MAX_CUT_DB, color="0.5", ls=":", lw=1)
        self.ax_correction.set_ylim(-MAX_CUT_DB - 1, MAX_BOOST_DB + 1)
        self.ax_correction.set_ylabel("parandus [dB]")
        (self.filter_line,) = self.ax_correction.semilogx([], [], color="k", lw=1.8,
                                                          label="filtrid kokku")
        legend_outside(self.ax_correction, [
            Patch(color="C0", alpha=0.6, label="viga"),
            self.filter_line,
        ])
        setup_frequency_axis(self.ax_correction)

        (self.coherence_line,) = self.ax_coherence.semilogx(
            self.frequencies, np.zeros(self.frequencies.size), label="γ²")
        threshold_line = self.ax_coherence.axhline(COHERENCE_MIN, color="r", ls="--", lw=1,
                                                   label="lävend 0,5")
        self.ax_coherence.set_ylim(0, 1.05)
        self.ax_coherence.set_ylabel("γ²")
        self.ax_coherence.set_xlabel("sagedus [Hz]")
        legend_outside(self.ax_coherence, [self.coherence_line, threshold_line])
        setup_frequency_axis(self.ax_coherence)

        self.nfft = nfft
        self.fig.show()

    def show_spectra(self, nfft, h1, coherence, title):
        if not self.is_open() or nfft != self.nfft:
            self.create(nfft)
        self.clear_bands()
        if not self.is_open() or nfft != self.nfft:
            self.create(nfft)
        h1_db = 20 * np.log10(np.abs(h1[1:]) + 1e-12)
        self.h1_line.set_ydata(h1_db)
        audible = (self.frequencies > 20) & (self.frequencies < 20000)
        self.ax_h1.set_ylim(np.min(h1_db[audible]) - 3, np.max(h1_db[audible]) + 3)
        self.ax_h1.set_title(title)
        self.coherence_line.set_ydata(coherence[1:])
        self.fig.canvas.draw_idle()

    def show_bands(self, centers, levels, coherence, targets, errors):
        if not self.is_open():
            return
        self.clear_bands()

        half_band = 2 ** (1 / (2 * BANDS_PER_OCTAVE))
        band_start = centers / half_band
        band_width = centers * half_band - centers / half_band

        self.correction_bars = self.ax_correction.bar(
            band_start, errors, width=band_width, align="edge",
            color="C0", alpha=0.6, edgecolor="k", lw=0.5)
        self.ax_correction.set_ylim(-MAX_CUT_DB - 1, MAX_BOOST_DB + 1)
        self.fit_correction_axis(errors)

        colors = []
        for band_coherence in coherence:
            if band_coherence >= COHERENCE_MIN:
                colors.append("C1")
            else:
                colors.append("r")
        bottom = self.ax_h1.get_ylim()[0]
        heights = np.where(coherence > 0.0, levels - bottom, 0.0)
        self.level_bars = self.ax_h1.bar(
            band_start, heights, width=band_width, bottom=bottom, align="edge",
            color=colors, alpha=0.5, edgecolor="k", lw=0.5, zorder=1)

        self.target_line.set_data(centers, targets)
        self.target_line.set_zorder(3)
        self.filter_line.set_data([], [])
        self.fig.canvas.draw_idle()

    def show_filters(self, filters):
        if not self.is_open():
            return
        filters_db = all_filters_db(filters, self.frequencies)
        self.filter_line.set_data(self.frequencies, filters_db)
        self.fit_correction_axis(filters_db)
        self.fig.canvas.draw_idle()

    def fit_correction_axis(self, values):
        low, high = self.ax_correction.get_ylim()
        low = min(low, np.min(values) - 1)
        high = max(high, np.max(values) + 1)
        self.ax_correction.set_ylim(low, high)
    def clear_bands(self):
        if self.level_bars is not None:
            self.level_bars.remove()
            self.level_bars = None
        if self.correction_bars is not None:
            self.correction_bars.remove()
            self.correction_bars = None
        self.target_line.set_data([], [])
        self.filter_line.set_data([], [])
        self.ax_correction.set_ylim(-MAX_CUT_DB - 1, MAX_BOOST_DB + 1)
    def save(self, file_name):
        if not SAVE_PNG or not self.is_open():
            return
        IMAGE_FOLDER.mkdir(exist_ok=True)
        path = IMAGE_FOLDER / file_name
        self.fig.savefig(path, dpi=120)
        print(f"  pilt salvestatud: {path}")


last_bands = {}
measurement = {"filters_received": False, "file_label": "enne", "stamp": time.strftime("%Y%m%d_%H%M%S")}


def file_prefix():
    return f"aeq_{measurement['stamp']}_{measurement['file_label']}"


def save_csv(file_name, columns, data, info):
    if not SAVE_CSV:
        return
    DATA_FOLDER.mkdir(exist_ok=True)
    path = DATA_FOLDER / file_name
    with open(path, "w", encoding="utf-8", newline="") as file:
        file.write(",".join(columns) + "\n")
        file.write(f"# {info}\n")
        np.savetxt(file, np.column_stack(data), delimiter=",", fmt="%.9g")
    print(f"  andmed salvestatud: {path}")


def handle_spectra(window, nfft, average_count, values):
    measurement["stamp"] = time.strftime("%Y%m%d_%H%M%S")
    is_check = average_count < CHECK_MAX_AVERAGES
    is_after_filters = (not is_check) and measurement["filters_received"]

    if is_check:
        title = "Kontroll"
        measurement["file_label"] = "kontroll"
    elif is_after_filters:
        title = "Pärast filtreid"
        measurement["file_label"] = "parast"
    else:
        title = "Enne filtreid"
        measurement["file_label"] = "enne"

    if is_check or is_after_filters:
        measurement["filters_received"] = False

    h1, coherence = h1_and_coherence(nfft, values)
    frequencies = np.arange(nfft // 2 + 1) * SAMPLE_RATE / nfft
    audible = (frequencies > 50) & (frequencies < 15000)
    print(f"[SPECTRA] {title}: γ² mediaan 50 Hz…15 kHz: {np.median(coherence[audible]):.3f}")
    window.show_spectra(nfft, h1, coherence, title)

    bins = nfft // 2 + 1
    h1_db = 20 * np.log10(np.abs(h1) + 1e-12)
    save_csv(f"{file_prefix()}_spectra.csv",
             ["frequency_hz", "pxx", "pyy", "pxy_re", "pxy_im", "h1_db", "coherence"],
             [frequencies, values[0:bins], values[bins:2 * bins], values[2 * bins:3 * bins],
              values[3 * bins:4 * bins], h1_db, coherence],
             f"title={title}, nfft={nfft}, averages={average_count}")


def handle_bands(window, band_count, valid_bands, values):
    parts = [values[k * band_count:(k + 1) * band_count] for k in range(5)]
    centers, levels, coherence, targets, errors = parts

    print(f"[BANDS] {band_count} riba, kehtivaid {valid_bands}")
    print("     fc [Hz]   tase [dB]  target [dB]  parandus [dB]     γ²")
    for i in range(band_count):
        if coherence[i] < COHERENCE_MIN:
            note = "   <- kehtetu"
        else:
            note = ""
        print(f"  {centers[i]:9.1f}   {levels[i]:9.2f}   {targets[i]:10.2f}   "
              f"{errors[i]:+12.2f}   {coherence[i]:5.3f}{note}")

    last_bands["centers"] = centers
    last_bands["levels"] = levels
    last_bands["targets"] = targets
    last_bands["coherence"] = coherence
    window.show_bands(centers, levels, coherence, targets, errors)
    window.save(f"{file_prefix()}.png")
    save_csv(f"{file_prefix()}_bands.csv",
             ["fc_hz", "level_db", "target_db", "error_db", "coherence"],
             [centers, levels, targets, errors, coherence],
             f"bands={band_count}, valid_bands={valid_bands}")


def handle_filters(window, filter_count, values):
    measurement["filters_received"] = True
    filters = values[:3 * filter_count].reshape(filter_count, 3)

    print(f"[FILTERS] {filter_count} filtrit")
    print("     f0 [Hz]       Q   gain [dB]")
    for f0, q, gain_db in filters:
        print(f"  {f0:9.1f}   {q:5.2f}   {gain_db:+9.2f}")

    window.show_filters(filters)
    window.save(f"{file_prefix()}_filtritega.png")
    save_csv(f"{file_prefix()}_filters.csv",
             ["f0_hz", "q", "gain_db"],
             [filters[:, 0], filters[:, 1], filters[:, 2]],
             f"filters={filter_count}")


def handle_frame(window, frame):
    frame_type, size, info, values = frame
    if frame_type == FRAME_SPECTRA:
        handle_spectra(window, size, info, values)
    elif frame_type == FRAME_BANDS:
        handle_bands(window, size, info, values)
    elif frame_type == FRAME_FILTERS:
        handle_filters(window, size, values)
    else:
        print(f"[tundmatu kaadri tüüp {frame_type}]")


def main():
    plt.ion()
    window = AutoEqWindow()
    port = serial.Serial(PORT, timeout=0)
    port.reset_input_buffer()
    reader = FrameReader(port)
    print(f"Kuulan {PORT} … (Ctrl+C lõpetab)")
    try:
        while True:
            frame = reader.read_frame()
            if frame is not None:
                handle_frame(window, frame)
            window.process_events()
            time.sleep(0.01)
    except KeyboardInterrupt:
        print()
    finally:
        port.close()


if __name__ == "__main__":
    main()