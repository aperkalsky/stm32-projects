
#!/usr/bin/env python3

import sys
import argparse
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.dates as mdates


def main():
    parser = argparse.ArgumentParser(
        description="Analyze and plot weather sensor CSV data"
    )
    parser.add_argument("csv_file", help="Input CSV filename")
    args = parser.parse_args()

    # Read CSV
    try:
        df = pd.read_csv(args.csv_file)
    except Exception as e:
        print(f"Error reading CSV file: {e}")
        sys.exit(1)

    # Validate required columns
    required = ["timestamp", "temperature", "humidity", "pressure"]

    missing = [col for col in required if col not in df.columns]
    if missing:
        print(f"Missing CSV columns: {', '.join(missing)}")
        sys.exit(1)

    # Parse timestamps
    df["timestamp"] = pd.to_datetime(
        df["timestamp"],
        format="%Y-%m-%d--%H-%M-%S",
        errors="coerce"
    )

    # Convert measurements to numeric values
    for col in ["temperature", "humidity", "pressure"]:
        df[col] = pd.to_numeric(df[col], errors="coerce")

    # Remove invalid rows
    df = df.dropna(subset=required)
    df = df.sort_values("timestamp")

    if df.empty:
        print("No valid measurements found.")
        sys.exit(1)

    # Create three vertically stacked graphs
    fig, axes = plt.subplots(
        3, 1,
        figsize=(12, 9),
        sharex=True
    )

    # Temperature
    axes[0].plot(
        df["timestamp"], df["temperature"],
        marker=".", markersize=3
    )
    axes[0].set_ylabel("Temperature (°C)")
    axes[0].set_title("Temperature")
    axes[0].grid(True)

    # Humidity
    axes[1].plot(
        df["timestamp"], df["humidity"],
        marker=".", markersize=3
    )
    axes[1].set_ylabel("Humidity (%)")
    axes[1].set_title("Relative Humidity")
    axes[1].grid(True)

    # Pressure
    axes[2].plot(
        df["timestamp"], df["pressure"],
        marker=".", markersize=3
    )
    axes[2].set_ylabel("Pressure (hPa)")
    axes[2].set_title("Atmospheric Pressure")
    axes[2].set_xlabel("Time")
    axes[2].grid(True)

    # Format time axis
    axes[2].xaxis.set_major_formatter(
        mdates.DateFormatter("%Y-%m-%d %H:%M")
    )
    axes[2].xaxis.set_major_locator(
        mdates.AutoDateLocator()
    )

    fig.autofmt_xdate()
    fig.suptitle("Weather Sensor Data Analysis", fontsize=14)

    plt.tight_layout()
    plt.show()


if __name__ == "__main__":
    main()
