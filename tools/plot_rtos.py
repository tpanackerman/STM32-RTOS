#!/usr/bin/env python3
"""Plot the STM32 RTOS demo's raw and filtered CSV telemetry."""

import argparse
from collections import deque
import os
import re
import select
import sys


BAUD_RATE = 115200
DEFAULT_PORT = "/tmp/stm32_uart"
SAMPLE_RATE_HZ = 100
WINDOW_SECONDS = 5
READ_SIZE = 4096
CSV_ROW = re.compile(rb"(-?[0-9]{1,5}),(-?[0-9]{1,5})\r?")


def read_stdin(size):
    fd = sys.stdin.fileno()
    if not select.select([fd], [], [], 0)[0]:
        return b""
    return os.read(fd, size) or None


def plot_stream(read_chunk):
    from matplotlib import pyplot as plt

    figure, axes = plt.subplots(layout="constrained")
    (raw_line,) = axes.plot([], [], label="raw", color="#e58686")
    (filtered_line,) = axes.plot([], [], label="filtered", color="#174987", linewidth=2)
    axes.set(xlabel="Time (s)", ylabel="Amplitude", xlim=(0, WINDOW_SECONDS), ylim=(-1300, 1300))
    axes.grid(alpha=0.25)
    axes.legend(loc="upper right")

    history = deque(maxlen=SAMPLE_RATE_HZ * WINDOW_SECONDS)
    buffer = b""
    total = 0
    status = 0

    def update():
        nonlocal buffer, total, status
        try:
            chunk = read_chunk(READ_SIZE)
        except OSError as error:
            print(f"Telemetry read failed: {error}", file=sys.stderr)
            status = 1
            return False
        if chunk is None:
            return False
        if not chunk:
            return

        *rows, buffer = (buffer + chunk).split(b"\n")
        if len(buffer) > 14:
            # Mark the rest of an overlong row invalid until its newline arrives.
            buffer = b"\0"

        previous_total = total
        for row in rows:
            match = CSV_ROW.fullmatch(row)
            if match:
                history.append(tuple(map(int, match.groups())))
                total += 1
        if total == previous_total:
            return

        timestamps = [i / SAMPLE_RATE_HZ for i in range(total - len(history), total)]
        raw, filtered = zip(*history)
        raw_line.set_data(timestamps, raw)
        filtered_line.set_data(timestamps, filtered)
        right = max(WINDOW_SECONDS, total / SAMPLE_RATE_HZ)
        axes.set_xlim(right - WINDOW_SECONDS, right)
        figure.canvas.draw_idle()

    timer = figure.canvas.new_timer(interval=50)
    timer.add_callback(update)
    timer.start()
    try:
        plt.show()
    finally:
        timer.stop()
    return status


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--port", default=DEFAULT_PORT, help=f"serial port (default: {DEFAULT_PORT})")
    source.add_argument("--stdin", action="store_true", help="read CSV from standard input")
    args = parser.parse_args()

    try:
        if args.stdin:
            return plot_stream(read_stdin)

        import serial

        with serial.Serial(args.port, baudrate=BAUD_RATE, timeout=0) as port:
            return plot_stream(port.read)
    except (ImportError, OSError) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")


if __name__ == "__main__":
    sys.exit(main())
