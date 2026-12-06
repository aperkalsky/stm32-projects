# ADC-related API commands

from payloads.payload import GetDateTimeOut, SetDateTimeIn
from protocol.commands import CMD_GET_TIME_DATE, CMD_SET_TIME_DATE
from protocol.status import TlvStatus
from datetime import datetime

class ClockApi:

    def __init__(self, device):
        self.device = device

    def get_time_date(self):

        response = self.device.execute(CMD_GET_TIME_DATE, b'')

        if response.status == TlvStatus.TLV_STAT_OK:
            return GetDateTimeOut.from_bytes(
                response.payload
            )

        return None

    def set_time_date(self, time_date: datetime):
        payload = SetDateTimeIn.pack(time_date)
        response = self.device.execute(CMD_SET_TIME_DATE, payload)

        if response.status == TlvStatus.TLV_STAT_OK:
            return True
        else:
            return False

