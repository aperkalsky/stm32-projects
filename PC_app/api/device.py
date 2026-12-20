# this class represents the target device as an instance that executes commands
from api.clock import ClockApi
from api.firmware import FirmwareApi
from api.flash import FlashApi
from api.common import CommonApi
from api.pwm_led import PwmLedApi
from api.adc import AdcApi
from api.speech import SpeechApi
from api.sd import SdApi
from api.weather import WeatherApi
from protocol.tlv import TlvResponse, TlvRequest, build_request, parse_response
from protocol.transport import CdcTransport

DISPLAY_REQUEST = False
DISPLAY_RESPONSE = False

class Device:

    def __init__(self, port, baud_rate):

        self.transport = CdcTransport(port, baud_rate)

        self.firmware = FirmwareApi(self)
        self.flash = FlashApi(self)
        self.common = CommonApi(self)
        self.pwm = PwmLedApi(self)
        self.adc = AdcApi(self)
        self.speech = SpeechApi(self)
        self.sd = SdApi(self)
        self.weather = WeatherApi(self)
        self.clock = ClockApi(self)

        self._seq = 0

    def execute(self, cmd, payload) -> TlvResponse:

        request = TlvRequest(cmd, self._seq, payload)
        self._seq += 1

        request_raw = build_request(request)

        if DISPLAY_REQUEST:
            print("Request: ")
            for byte in request_raw: print(" %02X " % byte)

        self.transport.send(request_raw)
        response_raw = self.transport.receive()

        if DISPLAY_RESPONSE:
            print("Response: ")
            for byte in response_raw: print(" %02X " % byte)
            
        return  parse_response(response_raw)
