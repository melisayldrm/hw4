#!/usr/bin/env python3
import argparse
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd


def save_plot(output_dir: Path, name: str) -> None:
    plt.tight_layout()
    plt.savefig(output_dir / f"{name}.png", dpi=220)
    plt.savefig(output_dir / f"{name}.pdf")
    plt.close()


def metric_plot(
    df_serial: pd.DataFrame,
    df_impl: pd.DataFrame,
    impl_name: str,
    metric_col: str,
    metric_label: str,
    output_dir: Path,
) -> None:
    matrix_sizes = sorted(df_impl["N"].unique())

    plt.figure(figsize=(8, 6))
    for n in matrix_sizes:
        s = df_impl[df_impl["N"] == n].sort_values("Threads")
        plt.plot(s["Threads"], s[metric_col], marker="o", label=f"N={n}")
    plt.xscale("log", base=2)
    plt.xlabel("Threads")
    plt.ylabel(metric_label)
    plt.title(f"{impl_name} {metric_label} vs Threads")
    plt.grid(True)
    plt.legend()
    save_plot(output_dir, f"{impl_name.lower()}_{metric_col.lower()}_time")

    plt.figure(figsize=(8, 6))
    for n in matrix_sizes:
        serial_value = df_serial[df_serial["N"] == n][metric_col].values[0]
        s = df_impl[df_impl["N"] == n].sort_values("Threads")
        speedup = serial_value / s[metric_col]
        plt.plot(s["Threads"], speedup, marker="o", label=f"N={n}")
    p_vals = sorted(df_impl["Threads"].unique())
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
        serial_value = df_serial[df_serial["N"] == n][metric_col].values[0]
        s = df_impl[df_impl["N"] == n].sort_values("Threads")
        speedup = serial_value / s[metric_col]
        efficiency = speedup / s["Threads"]
        plt.plot(s["Threads"], efficiency, marker="o", label=f"N={n}")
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

    df = pd.read_csv(input_path)
    required = {
        "Implementation",
        "N",
        "Threads",
        "Overall_Time",
        "Compute_Time",
        "IO_Time",
    }
    missing = required.difference(df.columns)
    if missing:
        raise ValueError(f"Missing columns in CSV: {sorted(missing)}")

    df["N"] = df["N"].astype(int)
    df["Threads"] = df["Threads"].astype(int)

    df_serial = df[df["Implementation"] == "serial"].copy()
    df_threads = df[df["Implementation"] == "threads"].copy()
    df_openmp = df[df["Implementation"] == "openmp"].copy()

    if df_serial.empty:
        raise ValueError("No serial baseline rows found in CSV")
    if df_threads.empty:
        raise ValueError("No pthread rows found in CSV")
    if df_openmp.empty:
        raise ValueError("No openmp rows found in CSV")

    metrics = [
        ("Overall_Time", "Overall Time (s)"),
        ("Compute_Time", "Work Time (s)"),
        ("IO_Time", "I/O Time (s)"),
    ]

    for col, label in metrics:
        metric_plot(df_serial, df_threads, "Pthreads", col, label, output_dir)
        metric_plot(df_serial, df_openmp, "OpenMP", col, label, output_dir)

    print(f"Generated plots in {output_dir}")


if __name__ == "__main__":
    main()
