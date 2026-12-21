import json
import os
import sys
from pathlib import Path

# Adds the parent directory (PC_app) to the Python path (three levels up)
sys.path.append(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from api.device import Device
from config.F4_config import BAUD_RATE, SERIAL_PORT
from protocol.status import TlvStatus


SD_INFO_FILE = Path(__file__).with_name("sd_info.txt")


def main() -> int:
    device = Device(SERIAL_PORT, BAUD_RATE)
    status, info = device.sd.get_card_info()
    print(f"Status: {status.name} (0x{status.value:04X})")

    if status != TlvStatus.TLV_STAT_OK or info is None:
        return 1

    print(f"Free bytes: {info.free_bytes}")
    print(f"Used bytes: {info.used_bytes}")
    print(f"Number of files: {info.num_files}")

    try:
        SD_INFO_FILE.write_text(
            json.dumps(
                {
                    "free_bytes": info.free_bytes,
                    "used_bytes": info.used_bytes,
                    "num_files": info.num_files,
                },
                indent=2,
                sort_keys=True,
            )
            + "\n",
            encoding="utf-8",
        )
    except OSError as error:
        print(f"Could not save SD card info to {SD_INFO_FILE}: {error}", file=sys.stderr)
        return 1

    print(f"Saved SD card info to {SD_INFO_FILE}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())