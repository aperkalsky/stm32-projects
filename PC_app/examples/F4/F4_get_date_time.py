import sys
import os

# Adds the parent directory (PC_app) to the Python path (two levels up)
sys.path.append(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from api.device import Device
from config.F4_config import SERIAL_PORT, BAUD_RATE


def main() -> int:
    device = Device(SERIAL_PORT, BAUD_RATE)
    result = device.clock.get_time_date()
    if result is None:
        print("Date/time reading failed", file=sys.stderr)
        return 1

    print(result.date_time.strftime("%Y-%m-%d %H:%M:%S"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
