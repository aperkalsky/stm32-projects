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
SD_DIRECTORY_FILE = Path(__file__).with_name("sd_dir.txt")


def read_num_files() -> int:
    try:
        info = json.loads(SD_INFO_FILE.read_text(encoding="utf-8"))
    except FileNotFoundError as error:
        raise ValueError(
            f"{SD_INFO_FILE} does not exist; run F4_get_sd_card_info.py first"
        ) from error
    except (OSError, json.JSONDecodeError) as error:
        raise ValueError(f"Could not read {SD_INFO_FILE}: {error}") from error

    if not isinstance(info, dict):
        raise ValueError(f"Invalid SD card info in {SD_INFO_FILE}")

    num_files = info.get("num_files")
    if isinstance(num_files, bool) or not isinstance(num_files, int) or not 0 <= num_files <= 256:
        raise ValueError(f"Invalid number of files in {SD_INFO_FILE}")
    return num_files


def main() -> int:
    try:
        num_files = read_num_files()
    except ValueError as error:
        print(error, file=sys.stderr)
        return 1

    device = Device(SERIAL_PORT, BAUD_RATE)
    directory = {}
    for file_index in range(num_files):
        status, info = device.sd.get_file_info(file_index)
        print(
            f"File index {file_index} status: "
            f"{status.name} (0x{status.value:04X})"
        )
        if status != TlvStatus.TLV_STAT_OK or info is None:
            print(f"Could not retrieve file index {file_index}", file=sys.stderr)
            return 1

        print(f"File name: {info.file_name}")
        print(f"File size: {info.file_size} bytes")
        directory[str(file_index)] = {
            "file_name": info.file_name,
            "file_size": info.file_size,
        }

    try:
        SD_DIRECTORY_FILE.write_text(
            json.dumps(directory, indent=2, sort_keys=True) + "\n",
            encoding="utf-8",
        )
    except OSError as error:
        print(f"Could not save file list to {SD_DIRECTORY_FILE}: {error}", file=sys.stderr)
        return 1

    print(f"Saved {num_files} file entries to {SD_DIRECTORY_FILE}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())