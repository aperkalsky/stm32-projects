import os
import sys

# Adds the parent directory (PC_app) to the Python path (three levels up)
sys.path.append(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from api.device import Device
from config.F4_config import BAUD_RATE, SERIAL_PORT
from protocol.status import TlvStatus


def main() -> int:
    device = Device(SERIAL_PORT, BAUD_RATE)
    status, info = device.sd.get_card_info()
    print(f"Status: {status.name} (0x{status.value:04X})")

    if status != TlvStatus.TLV_STAT_OK or info is None:
        return 1

    print(f"Free bytes: {info.free_bytes}")
    print(f"Used bytes: {info.used_bytes}")
    print(f"Number of files: {info.num_files}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())