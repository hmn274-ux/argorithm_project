#!/usr/bin/env python3
import csv
import math
import os
import statistics
import sys
from collections import defaultdict

SIZES = (50, 100, 300, 1000)
ALPHAS = (1.1, 2.0, 5.0)
SEEDS = (1, 2, 3, 4, 5)
REPEATS = (1, 2, 3)
METHODS = ("gaussian", "jacobi", "gauss_seidel")
ITERATIVE = ("jacobi", "gauss_seidel")
COLORS = {"gaussian": "#2563eb", "jacobi": "#dc2626", "gauss_seidel": "#16a34a"}
WIDTH, HEIGHT = 1400, 680


def load_rows(path):
    expected_header = [
        "n", "alpha", "seed", "repeat", "method", "time_ms", "status",
        "iterations", "relative_error", "relative_residual",
    ]
    with open(path, newline="", encoding="utf-8") as source:
        reader = csv.DictReader(source)
        if reader.fieldnames != expected_header:
            raise ValueError(f"Unexpected CSV columns: {reader.fieldnames}")
        rows = list(reader)
    expected = {
        (n, alpha, seed, repeat, method)
        for n in SIZES for alpha in ALPHAS for seed in SEEDS
        for repeat in REPEATS for method in METHODS
    }
    found = set()
    for row in rows:
        key = (int(row["n"]), float(row["alpha"]), int(row["seed"]),
               int(row["repeat"]), row["method"])
        if key in found:
            raise ValueError(f"Duplicate measurement: {key}")
        found.add(key)
        if key not in expected:
            raise ValueError(f"Unexpected measurement: {key}")
        if row["status"] not in ("solved", "zero_pivot", "iteration_limit",
                                 "numeric_error", "no_memory"):
            raise ValueError(f"Unknown status in {key}: {row['status']}")
        elapsed = float(row["time_ms"])
        if not math.isfinite(elapsed) or elapsed < 0:
            raise ValueError(f"Invalid time in {key}: {row['time_ms']}")
        if row["method"] == "gaussian" and row["iterations"]:
            raise ValueError(f"Direct method has iterations in {key}")
        if row["status"] == "solved":
            for name in ("relative_error", "relative_residual"):
                if not math.isfinite(float(row[name])):
                    raise ValueError(f"Invalid {name} in {key}")
            if row["method"] in ITERATIVE and not row["iterations"]:
                raise ValueError(f"Missing iterations in {key}")
        elif row["relative_error"] or row["relative_residual"]:
            raise ValueError(f"Failed solve has error metrics in {key}")
    missing = expected - found
    if missing:
        raise ValueError(f"Missing {len(missing)} measurements: {sorted(missing)[:5]}")
    return rows


def seed_median(rows, metric, successes_only=False):
    by_seed = defaultdict(list)
    for row in rows:
        if successes_only and row["status"] != "solved":
            continue
        value = row[metric]
        if value != "":
            by_seed[int(row["seed"])].append(float(value))
    medians = [statistics.median(values) for values in by_seed.values()]
    return (statistics.median(medians), len(medians)) if medians else ("", 0)


def summarize(rows):
    groups = defaultdict(list)
    for row in rows:
        groups[(row["method"], int(row["n"]), float(row["alpha"]))].append(row)
    result = {}
    for key, group in groups.items():
        times, time_seeds = seed_median(group, "time_ms")
        iterations, iteration_seeds = seed_median(
            group, "iterations", successes_only=True
        )
        errors, error_seeds = seed_median(
            group, "relative_error", successes_only=True
        )
        residuals, residual_seeds = seed_median(
            group, "relative_residual", successes_only=True
        )
        solved = sum(row["status"] == "solved" for row in group)
        result[key] = {
            "repeats": len(REPEATS),
            "seed_count": len(SEEDS),
            "successes": solved,
            "failures": len(group) - solved,
            "median_time_ms": times,
            "time_seed_count": time_seeds,
            "median_iterations": iterations,
            "iteration_seed_count": iteration_seeds,
            "median_relative_error": errors,
            "error_seed_count": error_seeds,
            "median_relative_residual": residuals,
            "residual_seed_count": residual_seeds,
        }
    return result


def write_summary(path, summary):
    fields = [
        "method", "n", "alpha", "repeats", "seed_count", "successes",
        "failures", "time_seed_count", "median_time_ms",
        "iteration_seed_count", "median_iterations", "error_seed_count",
        "median_relative_error", "residual_seed_count", "median_relative_residual",
    ]
    with open(path, "w", newline="", encoding="utf-8") as target:
        writer = csv.DictWriter(target, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for method in METHODS:
            for n in SIZES:
                for alpha in ALPHAS:
                    values = summary[(method, n, alpha)]
                    writer.writerow({
                        "method": method, "n": n, "alpha": f"{alpha:g}", **values,
                    })


def svg_text(x, y, text, size=12, anchor="middle"):
    return (f'<text x="{x:.1f}" y="{y:.1f}" text-anchor="{anchor}" '
            f'font-size="{size}" font-family="sans-serif">{text}</text>')


def time_graph(path, summary):
    left, top, bottom = 75, 110, 510
    panel_width, panel_gap = 410, 35
    all_times = [
        summary[(method, n, alpha)]["median_time_ms"]
        for method in METHODS for n in SIZES for alpha in ALPHAS
        if summary[(method, n, alpha)]["median_time_ms"] > 0
    ]
    if not all_times:
        raise ValueError("No positive solve times are available for the time graph")
    low, high = math.log10(min(all_times)), math.log10(max(all_times))
    if low == high:
        low -= 1
        high += 1
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{HEIGHT}" '
        f'viewBox="0 0 {WIDTH} {HEIGHT}">',
        '<rect width="100%" height="100%" fill="white"/>',
        svg_text(WIDTH / 2, 34, "Solve time by matrix size and diagonal strength", 22),
        svg_text(WIDTH / 2, 655,
                 "Median of 3 repeats per seed, then median of 5 seeds; failures included (time in ms)",
                 13),
    ]
    for panel, alpha in enumerate(ALPHAS):
        x0 = left + panel * (panel_width + panel_gap)
        x1 = x0 + panel_width
        chart_left, chart_right = x0 + 55, x1 - 10
        parts.append(svg_text((chart_left + chart_right) / 2, 80, f"α = {alpha:g}", 16))
        for tick in range(math.floor(low), math.ceil(high) + 1):
            y = bottom - (tick - low) / (high - low) * (bottom - top)
            if top <= y <= bottom:
                parts.append(f'<path d="M {chart_left} {y:.1f} H {chart_right}" stroke="#ddd"/>')
                parts.append(svg_text(chart_left - 7, y + 4, f"10^{tick}", 11, "end"))
        parts.append(f'<path d="M {chart_left} {top} V {bottom} H {chart_right}" '
                     'fill="none" stroke="#333"/>')
        for index, n in enumerate(SIZES):
            x = chart_left + index * (chart_right - chart_left) / (len(SIZES) - 1)
            parts.append(svg_text(x, bottom + 20, str(n), 11))
        for method in METHODS:
            points = []
            for index, n in enumerate(SIZES):
                value = summary[(method, n, alpha)]["median_time_ms"]
                if value > 0:
                    x = chart_left + index * (chart_right - chart_left) / (len(SIZES) - 1)
                    y = bottom - (math.log10(value) - low) / (high - low) * (bottom - top)
                    points.append((x, y))
            if points:
                coords = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
                color = COLORS[method]
                parts.append(f'<polyline points="{coords}" fill="none" stroke="{color}" '
                             'stroke-width="2"/>')
                for x, y in points:
                    parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4" fill="{color}"/>')
    for index, method in enumerate(METHODS):
        x = 485 + index * 160
        color = COLORS[method]
        parts.append(f'<path d="M {x} 580 h 28" stroke="{color}" stroke-width="3"/>')
        parts.append(svg_text(x + 36, 585, method, 13, "start"))
    parts.append('</svg>')
    with open(path, "w", encoding="utf-8") as target:
        target.write("\n".join(parts) + "\n")


def iteration_graph(path, summary):
    width, height = 1500, 660
    panel_width, left, top, bottom, gap = 345, 55, 125, 515, 20
    iteration_values = [
        summary[(method, n, alpha)]["median_iterations"]
        for method in ITERATIVE for n in SIZES for alpha in ALPHAS
        if summary[(method, n, alpha)]["median_iterations"] != ""
    ]
    maximum = max(iteration_values, default=0)
    y_max = max(1, maximum * 1.1)
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
        f'viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="white"/>',
        svg_text(width / 2, 34, "Converged iteration count by diagonal strength", 22),
        svg_text(width / 2, 638,
                 "Median of successful runs: 3 repeats per seed, then median of available seed medians",
                 13),
    ]
    if not iteration_values:
        parts.append(svg_text(width / 2, height / 2,
                              "No successful iterative runs", 18))
    for panel, n in enumerate(SIZES):
        x0 = left + panel * (panel_width + gap)
        chart_left, chart_right = x0 + 48, x0 + panel_width - 8
        parts.append(svg_text((chart_left + chart_right) / 2, 80, f"n = {n}", 16))
        for tick in range(5):
            value = y_max * tick / 4
            y = bottom - (value / y_max) * (bottom - top)
            parts.append(f'<path d="M {chart_left} {y:.1f} H {chart_right}" stroke="#ddd"/>')
            parts.append(svg_text(chart_left - 6, y + 4, f"{value:.0f}", 10, "end"))
        parts.append(f'<path d="M {chart_left} {top} V {bottom} H {chart_right}" '
                     'fill="none" stroke="#333"/>')
        for index, alpha in enumerate(ALPHAS):
            x = chart_left + index * (chart_right - chart_left) / (len(ALPHAS) - 1)
            parts.append(svg_text(x, bottom + 20, f"{alpha:g}", 11))
        for method in ITERATIVE:
            points = []
            for index, alpha in enumerate(ALPHAS):
                value = summary[(method, n, alpha)]["median_iterations"]
                if value != "":
                    x = chart_left + index * (chart_right - chart_left) / (len(ALPHAS) - 1)
                    y = bottom - (value / y_max) * (bottom - top)
                    points.append((x, y))
            if points:
                coords = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
                color = COLORS[method]
                parts.append(f'<polyline points="{coords}" fill="none" stroke="{color}" '
                             'stroke-width="2"/>')
                for x, y in points:
                    parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4" fill="{color}"/>')
    for index, method in enumerate(ITERATIVE):
        x = 570 + index * 180
        color = COLORS[method]
        parts.append(f'<path d="M {x} 580 h 28" stroke="{color}" stroke-width="3"/>')
        parts.append(svg_text(x + 36, 585, method, 13, "start"))
    parts.append('</svg>')
    with open(path, "w", encoding="utf-8") as target:
        target.write("\n".join(parts) + "\n")


def main(source, output_dir):
    rows = load_rows(source)
    summary = summarize(rows)
    os.makedirs(output_dir, exist_ok=True)
    write_summary(os.path.join(output_dir, "summary.csv"), summary)
    time_graph(os.path.join(output_dir, "benchmark.svg"), summary)
    iteration_graph(os.path.join(output_dir, "iterations_by_alpha.svg"), summary)
    failures = sum(row["status"] != "solved" for row in rows)
    print(f"Validated {len(rows)} unique rows; {failures} failures.")
    print("Wrote summary.csv, benchmark.svg, and iterations_by_alpha.svg.")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(f"Usage: {sys.argv[0]} input.csv output-directory")
    main(sys.argv[1], sys.argv[2])
