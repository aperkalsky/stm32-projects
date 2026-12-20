# SD card-related API commands

from typing import Optional, Tuple

from payloads.payload import (
    SdCardInfoOut,
    SdFileDataIn,
    SdFileDataOut,
    SdFileInfoIn,
    SdFileInfoOut,
)
from protocol.commands import (
    CMD_GET_SD_CARD_INFO,
    CMD_GET_SD_FILE_DATA,
    CMD_GET_SD_FILE_INFO,
)
from protocol.status import TlvStatus


class SdApi:

    def __init__(self, device):
        self.device = device

    def get_card_info(self) -> Tuple[TlvStatus, Optional[SdCardInfoOut]]:
        response = self.device.execute(CMD_GET_SD_CARD_INFO, b"")
        if response.status == TlvStatus.TLV_STAT_OK:
            return response.status, SdCardInfoOut.from_bytes(response.payload)
        return response.status, None

    def get_file_info(
        self, file_index: int
    ) -> Tuple[TlvStatus, Optional[SdFileInfoOut]]:
        payload = SdFileInfoIn.pack(file_index)
        response = self.device.execute(CMD_GET_SD_FILE_INFO, payload)
        if response.status == TlvStatus.TLV_STAT_OK:
            return response.status, SdFileInfoOut.from_bytes(response.payload)
        return response.status, None

    def read_file_data(
        self, file_name: str, offset: int, num_bytes: int
    ) -> Tuple[TlvStatus, Optional[bytes]]:
        payload = SdFileDataIn.pack(file_name, offset, num_bytes)
        response = self.device.execute(CMD_GET_SD_FILE_DATA, payload)
        if response.status == TlvStatus.TLV_STAT_OK:
            result = SdFileDataOut.from_bytes(response.payload)
            return response.status, result.data[:num_bytes]
        return response.status, None
