#!/usr/bin/env python3

import csv
import math
from pathlib import Path

import matplotlib

# Save figures without opening a graphical desktop.
matplotlib.use("Agg")

import matplotlib.pyplot as plt


PROJECT_ROOT = Path(__file__).resolve().parents[1]
RESULTS_DIR = PROJECT_ROOT / "results"

SCENARIOS = {
    "approaching": "Approaching Target",
    "radar_loss": "Radar Loss and Recovery",
    "camera_loss": "Camera Loss and Recovery",
    "confidence_change": "Camera Confidence Change",
}

ALARM_VALUES = {
    "INVALID": -1,
    "SAFE": 0,
    "CAUTION": 1,
    "CRITICAL": 2,
}

REQUIRED_COLUMNS = {
    "time_ms",
    "filtered_distance_m",
    "ttc_s",
    "camera_confidence",
    "alarm_level",
}


def read_history(csv_path):
    """Read one FCW history CSV into plotting arrays."""
    history = {
        "time_s": [],
        "distance_m": [],
        "ttc_s": [],
        "confidence": [],
        "alarm": [],
    }

    with csv_path.open("r", encoding="utf-8", newline="") as csv_file:
        reader = csv.DictReader(csv_file)
        fieldnames = set(reader.fieldnames or [])
        missing_columns = REQUIRED_COLUMNS - fieldnames

        if missing_columns:
            missing = ", ".join(sorted(missing_columns))
            raise ValueError(f"{csv_path}: missing columns: {missing}")

        for line_number, row in enumerate(reader, start=2):
            try:
                ttc_text = row["ttc_s"].strip()

                history["time_s"].append(float(row["time_ms"]) / 1000.0)
                history["distance_m"].append(
                    float(row["filtered_distance_m"])
                )

                # Empty TTC becomes NaN, which creates a gap in the curve.
                history["ttc_s"].append(
                    float(ttc_text) if ttc_text else math.nan
                )
                history["confidence"].append(
                    float(row["camera_confidence"])
                )
                history["alarm"].append(
                    ALARM_VALUES[row["alarm_level"]]
                )
            except (KeyError, TypeError, ValueError) as error:
                raise ValueError(
                    f"{csv_path}:{line_number}: invalid CSV row"
                ) from error

    if not history["time_s"]:
        raise ValueError(f"{csv_path}: no data rows")

    return history


def plot_scenario(scenario_key, scenario_title):
    """Generate one four-panel figure for a scenario."""
    csv_path = RESULTS_DIR / f"{scenario_key}.csv"
    image_path = RESULTS_DIR / f"{scenario_key}.png"

    if not csv_path.is_file():
        raise FileNotFoundError(f"CSV file not found: {csv_path}")

    history = read_history(csv_path)
    time_s = history["time_s"]

    figure, axes = plt.subplots(
        4,
        1,
        figsize=(12, 12),
        sharex=True,
    )

    figure.suptitle(
        f"FCW Simulation - {scenario_title}",
        fontsize=16,
    )

    axes[0].plot(
        time_s,
        history["distance_m"],
        color="tab:blue",
        linewidth=1.8,
    )
    axes[0].set_ylabel("Distance (m)")
    axes[0].set_title("Filtered Radar Distance")

    axes[1].plot(
        time_s,
        history["ttc_s"],
        color="tab:purple",
        linewidth=1.8,
        label="TTC",
    )
    axes[1].axhline(
        4.0,
        color="tab:orange",
        linestyle="--",
        linewidth=1.2,
        label="Caution threshold: 4.0 s",
    )
    axes[1].axhline(
        2.0,
        color="tab:red",
        linestyle="--",
        linewidth=1.2,
        label="Critical threshold: 2.0 s",
    )
    axes[1].set_ylabel("TTC (s)")
    axes[1].set_title("Time To Collision")
    axes[1].legend(loc="best")

    axes[2].plot(
        time_s,
        history["confidence"],
        color="tab:green",
        linewidth=1.8,
        label="Camera confidence",
    )
    axes[2].axhline(
        30.0,
        color="tab:red",
        linestyle="--",
        linewidth=1.2,
        label="Low-confidence threshold: 30",
    )
    axes[2].set_ylabel("Confidence")
    axes[2].set_ylim(-5, 105)
    axes[2].set_title("Camera Confidence")
    axes[2].legend(loc="best")

    axes[3].step(
        time_s,
        history["alarm"],
        where="post",
        color="tab:red",
        linewidth=1.8,
    )
    axes[3].set_yticks(
        [-1, 0, 1, 2],
        ["INVALID", "SAFE", "CAUTION", "CRITICAL"],
    )
    axes[3].set_ylim(-1.3, 2.3)
    axes[3].set_ylabel("Alarm level")
    axes[3].set_xlabel("Time (s)")
    axes[3].set_title("FCW Alarm State")

    for axis in axes:
        axis.grid(True, linestyle=":", alpha=0.6)

    figure.tight_layout(rect=(0, 0, 1, 0.97))
    figure.savefig(image_path, dpi=160)
    plt.close(figure)

    print(f"Plot saved: {image_path}")


def main():
    for scenario_key, scenario_title in SCENARIOS.items():
        plot_scenario(scenario_key, scenario_title)


if __name__ == "__main__":
    main()