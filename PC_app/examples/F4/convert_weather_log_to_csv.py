#!/usr/bin/env python3

import argparse
import csv
import glob
import re
import struct
import sys
from datetime import datetime
from pathlib import Path


LOG_ENTRY_FORMAT = "<BBBBIII"
LOG_ENTRY_SIZE = struct.calcsize(LOG_ENTRY_FORMAT)
MONTHLY_LOG_NAME = re.compile(r"(?P<year>\d{4})_(?P<month>\d{2})\.log", re.IGNORECASE)
CSV_FIELDS = ["timestamp", "temperature", "pressure", "humidity"]


def parse_log_filename(log_path: Path) -> tuple[int, int]:
    match = MONTHLY_LOG_NAME.fullmatch(log_path.name)
    if match is None:
        raise ValueError(f"{log_path.name!r} must have the format YYYY_MM.log")

    year = int(match.group("year"))
    month = int(match.group("month"))
    if not 1 <= month <= 12:
        raise ValueError(f"Month in {log_path.name!r} must be in range 01..12")
    return year, month


def convert_log_file(log_path: Path) -> Path:
    year, month = parse_log_filename(log_path)
    raw_data = log_path.read_bytes()
    if len(raw_data) % LOG_ENTRY_SIZE != 0:
        raise ValueError(
            f"{log_path} contains {len(raw_data)} bytes, not a multiple "
            f"of the {LOG_ENTRY_SIZE}-byte record size"
        )

    output_path = log_path.with_suffix(".csv")
    with output_path.open("w", newline="", encoding="utf-8") as csv_file:
        writer = csv.DictWriter(csv_file, fieldnames=CSV_FIELDS)
        writer.writeheader()

        for offset in range(0, len(raw_data), LOG_ENTRY_SIZE):
            date, hours, minutes, seconds, temperature, humidity, pressure = (
                struct.unpack_from(LOG_ENTRY_FORMAT, raw_data, offset)
            )
            timestamp = datetime(year, month, date, hours, minutes, seconds)
            writer.writerow(
                {
                    "timestamp": timestamp.strftime("%Y-%m-%d %H:%M:%S"),
                    "temperature": f"{temperature / 100:.2f}",
                    "pressure": f"{pressure / 100:.2f}",
                    "humidity": f"{humidity / 100:.2f}",
                }
            )

    return output_path


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Convert downloaded monthly binary weather logs to CSV."
    )
    parser.add_argument(
        "log_files",
        nargs="*",
        help="one or more YYYY_MM.log files or wildcard patterns; "
        "defaults to matching files in the current directory",
    )
    args = parser.parse_args()

    if args.log_files:
        log_paths = []
        for pattern in args.log_files:
            matches = glob.glob(pattern)
            if matches:
                log_paths.extend(Path(match) for match in matches)
            else:
                log_paths.append(Path(pattern))
    else:
        log_paths = sorted(Path.cwd().glob("????_??.log"))

    if not log_paths:
        print("No monthly .log files found.", file=sys.stderr)
        return 1

    exit_code = 0
    for log_path in log_paths:
        try:
            output_path = convert_log_file(log_path)
        except (OSError, ValueError) as error:
            print(f"Could not convert {log_path}: {error}", file=sys.stderr)
            exit_code = 1
            continue

        print(f"Converted {log_path} -> {output_path}")

    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())
