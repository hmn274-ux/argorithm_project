#!/usr/bin/env python3
import csv
import html
import math
import statistics
import sys
from collections import defaultdict

METHODS = ("gaussian", "jacobi", "gauss_seidel")
COLORS = ("#2563eb", "#dc2626", "#16a34a")
WIDTH, HEIGHT = 1200, 650


def read_data(path):
    samples = defaultdict(list)
    with open(path, newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            elapsed = float(row["time_ms"])
            if row["status"] == "solved" and elapsed > 0:
                samples[(int(row["n"]), float(row["alpha"]), row["method"])].append(elapsed)
    labels = sorted({key[:2] for key in samples})
    values = {
        (n, alpha, method): statistics.median(samples[(n, alpha, method)])
        for n, alpha in labels for method in METHODS
        if samples[(n, alpha, method)]
    }
    if not values:
        raise ValueError("CSV contains no successful positive-duration measurements")
    return labels, values


def render(source, destination):
    labels, values = read_data(source)
    left, right, top, bottom = 90, 1160, 70, 535
    positive = list(values.values())
    low, high = math.log10(min(positive)), math.log10(max(positive))
    if low == high:
        low -= 1
        high += 1

    def y_position(value):
        return bottom - (math.log10(value) - low) / (high - low) * (bottom - top)

    spacing = (right - left) / max(1, len(labels) - 1)
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{HEIGHT}" '
        f'viewBox="0 0 {WIDTH} {HEIGHT}">',
        '<rect width="100%" height="100%" fill="white"/>',
        '<text x="600" y="34" text-anchor="middle" font-size="22" '
        'font-family="sans-serif">Median solve time by matrix size and alpha</text>',
    ]
    for tick in range(math.floor(low), math.ceil(high) + 1):
        y = y_position(10 ** tick)
        if top <= y <= bottom:
            parts.append(f'<path d="M {left} {y:.1f} H {right}" stroke="#ddd"/>')
            parts.append(f'<text x="{left - 10}" y="{y + 5:.1f}" text-anchor="end" '
                         f'font-size="12" font-family="sans-serif">10^{tick} ms</text>')
    parts.append(f'<path d="M {left} {top} V {bottom} H {right}" fill="none" stroke="#333"/>')
    for index, (n, alpha) in enumerate(labels):
        x = left + index * spacing
        parts.append(f'<text x="{x:.1f}" y="{bottom + 24}" text-anchor="middle" '
                     f'font-size="11" font-family="sans-serif">n={n}, α={alpha:g}</text>')
    for method, color in zip(METHODS, COLORS):
        points = []
        for index, label in enumerate(labels):
            value = values.get((*label, method))
            if value is not None:
                points.append((left + index * spacing, y_position(value)))
        if points:
            point_list = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
            parts.append(f'<polyline points="{point_list}" fill="none" stroke="{color}" '
                         'stroke-width="2"/>')
            for x, y in points:
                parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4" fill="{color}"/>')
    for index, (method, color) in enumerate(zip(METHODS, COLORS)):
        x = 420 + index * 150
        parts.append(f'<path d="M {x} 590 h 28" stroke="{color}" stroke-width="3"/>')
        parts.append(f'<text x="{x + 36}" y="595" font-size="13" '
                     f'font-family="sans-serif">{html.escape(method)}</text>')
    parts.extend([
        '<text x="625" y="635" text-anchor="middle" font-size="13" '
        'font-family="sans-serif">n and α (median of successful measurements; logarithmic y-axis)</text>',
        '</svg>',
    ])
    with open(destination, "w", encoding="utf-8") as target:
        target.write("\n".join(parts) + "\n")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(f"Usage: {sys.argv[0]} input.csv output.svg")
    render(sys.argv[1], sys.argv[2])
