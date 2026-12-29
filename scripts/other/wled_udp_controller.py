import socket
from typing import Tuple, Optional, List

from wled_controller_base import WLEDControllerBase


class WLEDController(WLEDControllerBase):
    """
    Class for controlling WLED devices via UDP protocol

    WLED UDP Protocol Description:
    -----------------------------
    Byte[0] = Protocol Type:
        1 = WARLS (max 255 LEDs)
        2 = DRGB (max 490 LEDs)
        3 = DRGBW (max 367 LEDs)
        4 = DNRGB (max 489/packet)  <- We use this

    Byte[1] = Timeout value (seconds):
        1-2 = Recommended for normal use (quick return to normal mode)
        255 = Stay in UDP mode until explicitly changed

    For DNRGB Protocol:
    -----------------
    Byte[2] = Start index high byte
    Byte[3] = Start index low byte
    Then RGB values for each LED sequentially:
    LED n: Byte[4+n*3]=Red, Byte[5+n*3]=Green, Byte[6+n*3]=Blue
    """

    PROTOCOL_DNRGB = 0x04
    MAX_LEDS_PER_PACKET = 489  # Maximum LEDs per _single_ UDP packet

    # Timeout values
    TIMEOUT_DEFAULT = 1  # Quick return to normal mode
    TIMEOUT_PERSISTENT = 255  # Stay in UDP mode

    def __init__(self, ip: str, num_leds: int, port: int = 21324, timeout: int = TIMEOUT_DEFAULT,
                 gamma_r: float = 2.6, gamma_g: float = 2.6, gamma_b: float = 2.6):
        """
        Initialize WLED controller
        Args:
            ip: IP address of WLED device
            port: UDP port (default: 21324)
            num_leds: Number of LEDs (no strict limit due to packet splitting)
            timeout: Seconds before returning to normal mode:
                    1-2 recommended, 255 for persistent mode
            gamma_r: Red channel gamma correction value (default: 2.6)
            gamma_g: Green channel gamma correction value (default: 2.6)
            gamma_b: Blue channel gamma correction value (default: 2.6)
        """
        if not 0 <= timeout <= 255:
            raise ValueError('Timeout must be between 0 and 255 seconds')

        super().__init__(num_leds=num_leds, gamma_r=gamma_r, gamma_g=gamma_g, gamma_b=gamma_b)

        self.ip = ip
        self.port = port
        self.timeout = timeout
        self.sock: Optional[socket.socket] = None

    def _create_socket(self) -> None:
        """Create UDP socket"""
        if not self.sock:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    def _close_socket(self) -> None:
        """Close UDP socket if it exists"""
        if self.sock:
            self.sock.close()
            self.sock = None

    def _prepare_dnrgb_packet(self, colors: List[Tuple[int, int, int]], start_index: int) -> bytes:
        """
        Prepare DNRGB protocol packet for a segment of LEDs
        Args:
            colors: List of RGB tuples [(r,g,b), ...] for LEDs in this packet
            start_index: Starting LED index for this packet
        """
        protocol_byte = bytes([self.PROTOCOL_DNRGB])
        timeout_byte = bytes([self.timeout])
        index_bytes = bytes([start_index >> 8, start_index & 0xFF])
        # Apply gamma correction to each color
        gamma_corrected_colors = [self._apply_gamma(color) for color in colors]
        rgb_data = bytes([val for color in gamma_corrected_colors for val in color])
        return protocol_byte + timeout_byte + index_bytes + rgb_data

    def set_multiple_colors(self, colors: List[Tuple[int, int, int]]) -> None:
        """
        Set multiple LED colors using DNRGB protocol
        Args:
            colors: List of RGB tuples [(r,g,b), ...] for each LED
        """
        if len(colors) > self.num_leds:
            colors = colors[:self.num_leds]

        try:
            self._create_socket()

            # Split colors into packets of MAX_LEDS_PER_PACKET
            for i in range(0, len(colors), self.MAX_LEDS_PER_PACKET):
                packet_colors = colors[i:i + self.MAX_LEDS_PER_PACKET]
                data = self._prepare_dnrgb_packet(packet_colors, start_index=i)
                self.sock.sendto(data, (self.ip, self.port))

        finally:
            self._close_socket()
