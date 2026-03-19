#!/usr/bin/env python3
import argparse
import csv
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def save_plot(output_dir: Path, name: str) -> None:
    plt.tight_layout()
    plt.savefig(output_dir / f"{name}.png", dpi=220)
    plt.close()


def metric_plot(
    serial_by_n: dict,
    impl_by_n: dict,
    impl_name: str,
    metric_col: str,
    metric_label: str,
    output_dir: Path,
) -> None:
    matrix_sizes = sorted(impl_by_n.keys())

    plt.figure(figsize=(8, 6))
    for n in matrix_sizes:
        threads = np.array([row["Threads"] for row in impl_by_n[n]], dtype=float)
        vals = np.array([row[metric_col] for row in impl_by_n[n]], dtype=float)
        plt.plot(threads, vals, marker="o", label=f"N={n}")
    plt.xscale("log", base=2)
    plt.xlabel("Threads")
    plt.ylabel(metric_label)
    plt.title(f"{impl_name} {metric_label} vs Threads")
    plt.grid(True)
    plt.legend()
    save_plot(output_dir, f"{impl_name.lower()}_{metric_col.lower()}_time")

    plt.figure(figsize=(8, 6))
    all_threads = sorted({row["Threads"] for rows in impl_by_n.values() for row in rows})
    for n in matrix_sizes:
        serial_value = serial_by_n[n][metric_col]
        threads = np.array([row["Threads"] for row in impl_by_n[n]], dtype=float)
        vals = np.array([row[metric_col] for row in impl_by_n[n]], dtype=float)
        speedup = serial_value / vals
        plt.plot(threads, speedup, marker="o", label=f"N={n}")
    p_vals = np.array(all_threads, dtype=float)
    plt.plot(p_vals, p_vals, "k--", label="Ideal")
    plt.xscale("log", base=2)
    plt.xlabel("Threads")
    plt.ylabel("Speedup")
    plt.title(f"{impl_name} {metric_label} Speedup")
    plt.grid(True)
    plt.legend()
    save_plot(output_dir, f"{impl_name.lower()}_{metric_col.lower()}_speedup")

    plt.figure(figsize=(8, 6))
    for n in matrix_sizes:
        serial_value = serial_by_n[n][metric_col]
        threads = np.array([row["Threads"] for row in impl_by_n[n]], dtype=float)
        vals = np.array([row[metric_col] for row in impl_by_n[n]], dtype=float)
        speedup = serial_value / vals
        efficiency = speedup / threads
        plt.plot(threads, efficiency, marker="o", label=f"N={n}")
    plt.xscale("log", base=2)
    plt.xlabel("Threads")
    plt.ylabel("Efficiency")
    plt.title(f"{impl_name} {metric_label} Efficiency")
    plt.grid(True)
    plt.legend()
    save_plot(output_dir, f"{impl_name.lower()}_{metric_col.lower()}_efficiency")


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate HW4 matrix-matrix performance plots.")
    parser.add_argument("--input", default="results.csv", help="Input CSV (default: results.csv)")
    parser.add_argument("--output-dir", default="output", help="Output plot directory")
    args = parser.parse_args()

    input_path = Path(args.input)
    if not input_path.exists():
        raise FileNotFoundError(f"Input file not found: {input_path}")

    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)

    required = {
        "Implementation",
        "N",
        "Threads",
        "Overall_Time",
        "Compute_Time",
        "IO_Time",
    }
    serial_by_n = {}
    threads_by_n = {}
    openmp_by_n = {}

    with input_path.open("r", newline="") as f:
        reader = csv.DictReader(f)
        missing = required.difference(set(reader.fieldnames or []))
        if missing:
            raise ValueError(f"Missing columns in CSV: {sorted(missing)}")

        for row in reader:
            parsed = {
                "N": int(row["N"]),
                "Threads": int(row["Threads"]),
                "Overall_Time": float(row["Overall_Time"]),
                "Compute_Time": float(row["Compute_Time"]),
                "IO_Time": float(row["IO_Time"]),
            }

            impl = row["Implementation"].strip().lower()
            if impl == "serial":
                serial_by_n[parsed["N"]] = parsed
            elif impl == "threads":
                threads_by_n.setdefault(parsed["N"], []).append(parsed)
            elif impl == "openmp":
                openmp_by_n.setdefault(parsed["N"], []).append(parsed)

    for n in threads_by_n:
        threads_by_n[n].sort(key=lambda r: r["Threads"])
    for n in openmp_by_n:
        openmp_by_n[n].sort(key=lambda r: r["Threads"])

    if not serial_by_n:
        raise ValueError("No serial baseline rows found in CSV")
    if not threads_by_n:
        raise ValueError("No pthread rows found in CSV")
    if not openmp_by_n:
        raise ValueError("No openmp rows found in CSV")

    serial_ns = sorted(serial_by_n.keys())
    thread_ns = sorted(threads_by_n.keys())
    openmp_ns = sorted(openmp_by_n.keys())
    common_ns = sorted(set(serial_ns) & set(thread_ns) & set(openmp_ns))

    if len(common_ns) < 4:
        print(
            "WARNING: Fewer than 4 common matrix sizes found across serial, pthreads, and openmp: "
            f"{common_ns}"
        )
    else:
        print(f"INFO: Using common matrix sizes: {common_ns}")

    metrics = [
        ("Overall_Time", "Overall Time (s)"),
        ("Compute_Time", "Work Time (s)"),
        ("IO_Time", "I/O Time (s)"),
    ]

    for col, label in metrics:
        metric_plot(serial_by_n, threads_by_n, "Pthreads", col, label, output_dir)
        metric_plot(serial_by_n, openmp_by_n, "OpenMP", col, label, output_dir)

    print(f"Generated plots in {output_dir}")


if __name__ == "__main__":
    main()
