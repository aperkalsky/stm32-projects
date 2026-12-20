import argparse
import json
import os
import sys
import tempfile
from pathlib import Path

# Adds the parent directory (PC_app) to the Python path (three levels up)
sys.path.append(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from api.device import Device
from config.F4_config import BAUD_RATE, SERIAL_PORT
from protocol.status import TlvStatus


CHUNK_SIZE = 256
SD_DIRECTORY_FILE = Path(__file__).with_name("sd_dir.txt")
INVALID_FILENAME_CHARACTERS = '<>:"/\\|?*'


def load_file_info(file_index: int):
    try:
        directory = json.loads(SD_DIRECTORY_FILE.read_text(encoding="utf-8"))
    except FileNotFoundError:
        raise ValueError(
            f"{SD_DIRECTORY_FILE} does not exist; run F4_list_files_on_sd_card.py first"
        )
    except (OSError, json.JSONDecodeError) as error:
        raise ValueError(f"Could not read {SD_DIRECTORY_FILE}: {error}") from error

    if not isinstance(directory, dict):
        raise ValueError(f"Invalid directory data in {SD_DIRECTORY_FILE}")

    info = directory.get(str(file_index))
    if not isinstance(info, dict):
        raise ValueError(f"No file index {file_index} in {SD_DIRECTORY_FILE}")

    file_name = info.get("file_name")
    file_size = info.get("file_size")
    if not isinstance(file_name, str) or not file_name:
        raise ValueError(f"Invalid filename for index {file_index}")
    if (
        Path(file_name).name != file_name
        or any(character in file_name for character in INVALID_FILENAME_CHARACTERS)
        or any(ord(character) < 32 for character in file_name)
    ):
        raise ValueError(f"Unsafe SD filename: {file_name!r}")
    if not isinstance(file_size, int) or not 0 <= file_size <= 0xFFFFFFFF:
        raise ValueError(f"Invalid file size for index {file_index}")

    return file_name, file_size


def main() -> int:
    parser = argparse.ArgumentParser(description="Read an SD card file to the current directory.")
    parser.add_argument("file_index", type=int, help="zero-based SD directory index (0..255)")
    args = parser.parse_args()

    if not 0 <= args.file_index <= 255:
        parser.error("file_index must be in range 0..255")

    try:
        file_name, file_size = load_file_info(args.file_index)
    except ValueError as error:
        print(error, file=sys.stderr)
        return 1

    output_path = Path.cwd() / file_name
    temporary_path = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="wb",
            prefix=f".{file_name}.",
            suffix=".part",
            dir=Path.cwd(),
            delete=False,
        ) as output_file:
            temporary_path = Path(output_file.name)
            device = Device(SERIAL_PORT, BAUD_RATE)
            offset = 0

            while offset < file_size:
                num_bytes = min(CHUNK_SIZE, file_size - offset)
                status, data = device.sd.read_file_data(file_name, offset, num_bytes)
                print(
                    f"Read offset {offset}: {status.name} "
                    f"(0x{status.value:04X})"
                )
                if status != TlvStatus.TLV_STAT_OK or data is None:
                    return 1
                if len(data) != num_bytes:
                    print(
                        f"Unexpected response length at offset {offset}: "
                        f"{len(data)} instead of {num_bytes}",
                        file=sys.stderr,
                    )
                    return 1

                output_file.write(data)
                offset += num_bytes

        temporary_path.replace(output_path)
        temporary_path = None
    except OSError as error:
        print(f"Could not save {output_path}: {error}", file=sys.stderr)
        return 1
    finally:
        if temporary_path is not None:
            try:
                temporary_path.unlink(missing_ok=True)
            except OSError as error:
                print(f"Could not remove temporary file {temporary_path}: {error}", file=sys.stderr)

    print(f"Saved {file_size} bytes to {output_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())