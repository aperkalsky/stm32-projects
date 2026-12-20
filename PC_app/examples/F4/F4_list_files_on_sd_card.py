import argparse
import json
import os
import sys
from pathlib import Path

# Adds the parent directory (PC_app) to the Python path (three levels up)
sys.path.append(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from api.device import Device
from config.F4_config import BAUD_RATE, SERIAL_PORT
from protocol.status import TlvStatus


SD_DIRECTORY_FILE = Path(__file__).with_name("sd_dir.txt")


def main() -> int:
    parser = argparse.ArgumentParser(description="Read one SD card file entry.")
    parser.add_argument("file_index", type=int, help="zero-based SD directory index (0..255)")
    args = parser.parse_args()

    if not 0 <= args.file_index <= 255:
        parser.error("file_index must be in range 0..255")

    device = Device(SERIAL_PORT, BAUD_RATE)
    status, info = device.sd.get_file_info(args.file_index)
    print(f"Status: {status.name} (0x{status.value:04X})")
    if status != TlvStatus.TLV_STAT_OK or info is None:
        return 1

    print(f"File index: {args.file_index}")
    print(f"File name: {info.file_name}")
    print(f"File size: {info.file_size} bytes")

    directory = {}
    if SD_DIRECTORY_FILE.exists():
        try:
            directory = json.loads(SD_DIRECTORY_FILE.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as error:
            print(f"Could not read {SD_DIRECTORY_FILE}: {error}", file=sys.stderr)
            return 1
        if not isinstance(directory, dict):
            print(f"Invalid directory data in {SD_DIRECTORY_FILE}", file=sys.stderr)
            return 1

    directory[str(args.file_index)] = {
        "file_name": info.file_name,
        "file_size": info.file_size,
    }
    try:
        SD_DIRECTORY_FILE.write_text(
            json.dumps(directory, indent=2, sort_keys=True) + "\n",
            encoding="utf-8",
        )
    except OSError as error:
        print(f"Could not update {SD_DIRECTORY_FILE}: {error}", file=sys.stderr)
        return 1

    print(f"Saved file entry to {SD_DIRECTORY_FILE}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())