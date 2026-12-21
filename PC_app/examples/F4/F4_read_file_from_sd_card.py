# Usage:
#   Run without arguments or pass "all" to read every file listed in sd_dir.txt.
#   Pass a zero-based file index (0..255) to read only that file.
# Run F4_list_files_on_sd_card.py first to create/update sd_dir.txt.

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


def load_directory():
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

    return directory


def load_file_info(directory, file_index: int):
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


def read_file(device: Device, file_index: int, file_name: str, file_size: int) -> bool:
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
            offset = 0

            while offset < file_size:
                num_bytes = min(CHUNK_SIZE, file_size - offset)
                status, data = device.sd.read_file_data(file_name, offset, num_bytes)
                print(
                    f"File {file_index}, offset {offset}: {status.name} "
                    f"(0x{status.value:04X})"
                )
                if status != TlvStatus.TLV_STAT_OK or data is None:
                    return False
                if len(data) != num_bytes:
                    print(
                        f"Unexpected response length at offset {offset}: "
                        f"{len(data)} instead of {num_bytes}",
                        file=sys.stderr,
                    )
                    return False

                output_file.write(data)
                offset += num_bytes

        temporary_path.replace(output_path)
        temporary_path = None
    except OSError as error:
        print(f"Could not save {output_path}: {error}", file=sys.stderr)
        return False
    finally:
        if temporary_path is not None:
            try:
                temporary_path.unlink(missing_ok=True)
            except OSError as error:
                print(
                    f"Could not remove temporary file {temporary_path}: {error}",
                    file=sys.stderr,
                )

    print(f"Saved {file_size} bytes to {output_path}")
    return True


def main() -> int:
    parser = argparse.ArgumentParser(description="Read an SD card file to the current directory.")
    parser.add_argument(
        "file_index",
        nargs="?",
        default="all",
        help='zero-based SD directory index (0..255), or "all" (default)',
    )
    args = parser.parse_args()

    if args.file_index.lower() == "all":
        requested_index = None
    else:
        try:
            requested_index = int(args.file_index, 10)
        except ValueError:
            parser.error('file_index must be an integer from 0 to 255 or "all"')
        if not 0 <= requested_index <= 255:
            parser.error("file_index must be in range 0..255")

    try:
        directory = load_directory()
        if requested_index is None:
            indexes = sorted(int(key) for key in directory)
            if indexes != list(range(len(indexes))) or len(indexes) > 256:
                raise ValueError(f"Invalid file indexes in {SD_DIRECTORY_FILE}")
        else:
            indexes = [requested_index]

        files = [
            (file_index, *load_file_info(directory, file_index))
            for file_index in indexes
        ]
    except ValueError as error:
        print(error, file=sys.stderr)
        return 1

    if not files:
        print("No files are listed in sd_dir.txt")
        return 0

    device = Device(SERIAL_PORT, BAUD_RATE)
    for file_index, file_name, file_size in files:
        if not read_file(device, file_index, file_name, file_size):
            return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())