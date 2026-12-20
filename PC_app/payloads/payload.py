# Payload definitions per TLV command (either Set or Get or both)

"""
                      format specifiers
+--------+--------------------+-------------+---------------+
| Format | C Type             | Python Type | Standard Size |
+--------+--------------------+-------------+---------------+
| x      | Pad byte           | No value    | 1 byte        |
| c      | char               | bytes (len1)| 1 byte        |
| b      | signed char        | int         | 1 byte        |
| B      | unsigned char      | int         | 1 byte        |
| ?      | _Bool              | bool        | 1 byte        |
| h      | short              | int         | 2 bytes       |
| H      | unsigned short     | int         | 2 bytes       |
| i      | int                | int         | 4 bytes       |
| I      | unsigned int       | int         | 4 bytes       |
| l      | long               | int         | 4 bytes       |
| L      | unsigned long      | int         | 4 bytes       |
| q      | long long          | int         | 8 bytes       |
| Q      | unsigned long long | int         | 8 bytes       |
| f      | float              | float       | 4 bytes       |
| d      | double             | float       | 8 bytes       |
| s      | char[]             | bytes       | Fixed size    |
+--------+--------------------+-------------+---------------+
"""

import struct
from dataclasses import dataclass
from datetime import datetime
from struct import calcsize
from config.F4_config import FLASH_PAGE_SIZE


def _to_bcd(value: int) -> int:
    return (value // 10 << 4) | (value % 10)


def _from_bcd(value: int) -> int:
    tens, units = divmod(value, 16)
    if tens > 9 or units > 9:
        raise ValueError(f"invalid BCD value: 0x{value:02X}")
    return tens * 10 + units


#--------------------------------------------
# direction IN - from the host to the board
# direction OUT - from the board to the host
#--------------------------------------------

UInt16 = int
UInt32 = int

class SerializablePayload:
    FORMAT = ""

    @classmethod
    def size(cls):
        return calcsize(cls.FORMAT)

@dataclass
class GetFwVersionOut(SerializablePayload):

    FORMAT = "<BB"

    major: int
    minor: int

    @classmethod
    def from_bytes(cls, payload):
        major, minor = struct.unpack(cls.FORMAT, payload)
        return cls(major, minor)

@dataclass
class GetFlashIdOut(SerializablePayload):

    FORMAT = "<I"

    id: int

    @classmethod
    def from_bytes(cls, payload):
        id = struct.unpack(cls.FORMAT, payload)
        return cls(id)

@dataclass
class ReadFlashIn(SerializablePayload):

    FORMAT = "<IH"   # address:uint32, size:uint16

    address: int
    size: int

    @classmethod
    def pack(cls, address: int, size: int) -> bytes:
        return struct.pack(cls.FORMAT, address, size)

@dataclass
class ReadFlashOut(SerializablePayload):

    data: bytes

    @classmethod
    def from_bytes(cls, payload: bytes):
        return cls(payload)

@dataclass
class WriteFlashIn(SerializablePayload):

    HEADER_FORMAT = "<IH"      # address:uint32, size (calculated internally):uint16

    address: int
    data: bytes

    @classmethod
    def pack(cls, address: int, data: bytes) -> bytes:
        size = len(data)

        if not (1 <= size <= FLASH_PAGE_SIZE):
            raise ValueError(
                f"data length must be between 1 and {FLASH_PAGE_SIZE} bytes"
            )

        return struct.pack(cls.HEADER_FORMAT, address, size) + data

@dataclass
class PwmLedCtlIn(SerializablePayload):

    FORMAT = "<BH"   # mode: uint8, param:uint16

    address: int
    size: int

    @classmethod
    def pack(cls, mode: int, param: int) -> bytes:
        return struct.pack(cls.FORMAT, mode, param)

@dataclass
class GetTemperatureOut(SerializablePayload):

    FORMAT = "<i"   # temperature: int32_t

    temperature: int

    @classmethod
    def from_bytes(cls, payload):
        temperature = struct.unpack(cls.FORMAT, payload)
        return cls(temperature)

@dataclass
class SayIn(SerializablePayload):

    FORMAT = "<64s"

    phrase: str

    @classmethod
    def pack(cls, phrase: str) -> bytes:
        encoded_phrase = phrase.encode("utf-8")
        max_phrase_size = calcsize(cls.FORMAT) - 1

        if len(encoded_phrase) > max_phrase_size:
            raise ValueError(
                f"phrase must be at most {max_phrase_size} UTF-8 bytes"
            )

        return struct.pack(cls.FORMAT, encoded_phrase)

@dataclass
class GetWeatherOut(SerializablePayload):

    FORMAT = "<fff"

    temperature: float
    humidity: float
    pressure: float

    @classmethod
    def from_bytes(cls, payload):
        temperature, humidity, pressure = struct.unpack(cls.FORMAT, payload)
        return cls(temperature, humidity, pressure)

@dataclass
class GetDateTimeOut(SerializablePayload):
    FORMAT = "<7B"

    date_time: datetime

    @classmethod
    def from_bytes(cls, payload: bytes):
        hours, minutes, seconds, _, month, day, year = struct.unpack(
            cls.FORMAT, payload
        )
        return cls(datetime(
            2000 + _from_bcd(year),
            _from_bcd(month),
            _from_bcd(day),
            _from_bcd(hours),
            _from_bcd(minutes),
            _from_bcd(seconds),
        ))

@dataclass
class SetDateTimeIn(SerializablePayload):
    FORMAT = "<7B"

    date_time: datetime

    @classmethod
    def pack(cls, date_time: datetime) -> bytes:
        if not 2000 <= date_time.year <= 2099:
            raise ValueError("date_time year must be between 2000 and 2099")

        return struct.pack(
            cls.FORMAT,
            _to_bcd(date_time.hour),
            _to_bcd(date_time.minute),
            _to_bcd(date_time.second),
            0,  # TimeFormat is unused in the device's 24-hour RTC mode.
            _to_bcd(date_time.month),
            _to_bcd(date_time.day),
            _to_bcd(date_time.year % 100),
        )


@dataclass
class SdCardInfoOut(SerializablePayload):
    FORMAT = "<IIH"

    free_bytes: int
    used_bytes: int
    num_files: int

    @classmethod
    def from_bytes(cls, payload: bytes):
        if len(payload) != cls.size():
            raise ValueError(f"SD card info payload must be {cls.size()} bytes")
        return cls(*struct.unpack(cls.FORMAT, payload))


@dataclass
class SdFileInfoIn(SerializablePayload):
    FORMAT = "<B"

    file_index: int

    @classmethod
    def pack(cls, file_index: int) -> bytes:
        if not 0 <= file_index <= 0xFF:
            raise ValueError("file index must be in range 0..255")
        return struct.pack(cls.FORMAT, file_index)


@dataclass
class SdFileInfoOut(SerializablePayload):
    FORMAT = "<14sI"

    file_name: str
    file_size: int

    @classmethod
    def from_bytes(cls, payload: bytes):
        if len(payload) != cls.size():
            raise ValueError(f"SD file info payload must be {cls.size()} bytes")
        file_name, file_size = struct.unpack(cls.FORMAT, payload)
        return cls(file_name.split(b"\0", 1)[0].decode("ascii"), file_size)


@dataclass
class SdFileDataIn(SerializablePayload):
    FORMAT = "<14sIH"

    file_name: str
    offset: int
    num_bytes: int

    @classmethod
    def pack(cls, file_name: str, offset: int, num_bytes: int) -> bytes:
        encoded_name = file_name.encode("ascii")
        if not encoded_name or len(encoded_name) >= 14:
            raise ValueError("file name must contain 1..13 ASCII bytes")
        if not 0 <= offset <= 0xFFFFFFFF:
            raise ValueError("file offset must be in range 0..4294967295")
        if not 1 <= num_bytes <= 256:
            raise ValueError("number of bytes must be in range 1..256")
        return struct.pack(cls.FORMAT, encoded_name, offset, num_bytes)


@dataclass
class SdFileDataOut(SerializablePayload):
    FORMAT = "<256s"

    data: bytes

    @classmethod
    def from_bytes(cls, payload: bytes):
        if len(payload) != cls.size():
            raise ValueError(f"SD file data payload must be {cls.size()} bytes")
        return cls(struct.unpack(cls.FORMAT, payload)[0])

