from datetime import datetime
import sys
import os

# Adds the parent directory (PC_app) to the Python path (two levels up)
sys.path.append(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from api.device import Device
from config.F4_config import SERIAL_PORT, BAUD_RATE


DATE_TIME_FORMAT = "%Y-%m-%d %H:%M:%S"
DATE_TIME_PROMPT = (
    'Provide the desired date in format "2026-12-06 14:30:00" '
    'or "now" to set a current date and time: '
)


def main() -> int:
    user_input = input(DATE_TIME_PROMPT).strip()
    if user_input.lower() == "now":
        date_time = datetime.now()
    else:
        try:
            date_time = datetime.strptime(user_input, DATE_TIME_FORMAT)
        except ValueError:
            print(
                'Invalid date/time. Use "YYYY-MM-DD HH:MM:SS" or "now".',
                file=sys.stderr,
            )
            return 2

    device = Device(SERIAL_PORT, BAUD_RATE)
    if not device.clock.set_time_date(date_time):
        print("Date/time update failed", file=sys.stderr)
        return 1

    print(f"Date/time set to {date_time.strftime(DATE_TIME_FORMAT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
