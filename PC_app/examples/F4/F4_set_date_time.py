import argparse
from datetime import datetime
import sys
import os

# Adds the parent directory (PC_app) to the Python path (two levels up)
sys.path.append(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from api.device import Device
from config.F4_config import SERIAL_PORT, BAUD_RATE


DATE_TIME_FORMAT = "%Y-%m-%d %H:%M:%S"


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Set the device date and time."
    )
    parser.add_argument(
        "date_time",
        help='date and time in the format "2026-12-06 14:30:00"',
    )
    args = parser.parse_args()

    try:
        date_time = datetime.strptime(args.date_time, DATE_TIME_FORMAT)
    except ValueError as error:
        parser.error(str(error))

    device = Device(SERIAL_PORT, BAUD_RATE)
    if not device.clock.set_time_date(date_time):
        print("Date/time update failed", file=sys.stderr)
        return 1

    print(f"Date/time set to {date_time.strftime(DATE_TIME_FORMAT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
