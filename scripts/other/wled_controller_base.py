import math
from abc import ABC, abstractmethod
from typing import Tuple, List


class WLEDControllerBase(ABC):
    """
    Abstract base class for WLED controllers.

    Provides shared gamma correction and convenience methods that rely on
    set_multiple_colors(). Concrete subclasses implement the transport
    (UDP, Serial, etc.).
    """

    def __init__(self, num_leds: int,
                 gamma_r: float = 2.6, gamma_g: float = 2.6, gamma_b: float = 2.6):
        """
        Initialize shared WLED controller state
        Args:
            num_leds: Number of LEDs
            gamma_r: Red channel gamma correction value (default: 2.6)
            gamma_g: Green channel gamma correction value (default: 2.6)
            gamma_b: Blue channel gamma correction value (default: 2.6)
        """
        self.num_leds = num_leds

        # Generate gamma correction tables for each color channel
        self.gamma_table_r = self._generate_gamma_table(gamma_r)
        self.gamma_table_g = self._generate_gamma_table(gamma_g)
        self.gamma_table_b = self._generate_gamma_table(gamma_b)

    @staticmethod
    def _generate_gamma_table(gamma: float, num_values: int = 256,
                            value_min: float = 0.0, value_max: float = 255.0) -> List[int]:
        """
        Generate gamma correction lookup table
        Args:
            gamma: Gamma correction value
            num_values: Number of values in the table (default: 256)
            value_min: Minimum input/output value (default: 0.0)
            value_max: Maximum input/output value (default: 255.0)
        Returns:
            List of gamma-corrected values
        """
        return [
            int(math.pow(
                (x - value_min) / (value_max - value_min),  # normalize to 0-1
                gamma
            ) * (value_max - value_min) + value_min + 0.5)  # scale back to min-max
            for x in range(num_values)
        ]

    def _apply_gamma(self, color: Tuple[int, int, int]) -> Tuple[int, int, int]:
        """
        Apply gamma correction to RGB color
        Args:
            color: Original RGB tuple
        Returns:
            Gamma-corrected RGB tuple
        """
        r, g, b = color
        return (
            self.gamma_table_r[r],
            self.gamma_table_g[g],
            self.gamma_table_b[b]
        )

    @abstractmethod
    def set_multiple_colors(self, colors: List[Tuple[int, int, int]]) -> None:
        """
        Set multiple LED colors
        Args:
            colors: List of RGB tuples [(r,g,b), ...] for each LED
        """
        raise NotImplementedError

    def set_all_color(self, rgb: Tuple[int, int, int]) -> None:
        """
        Set all LEDs to the same color
        Args:
            rgb: Single RGB tuple (r,g,b) to apply to all LEDs
        """
        colors = [rgb] * self.num_leds
        self.set_multiple_colors(colors)

    def set_gradient(self, start_rgb: Tuple[int, int, int], end_rgb: Tuple[int, int, int]) -> None:
        """
        Set a gradient across all LEDs
        Args:
            start_rgb: Starting RGB color
            end_rgb: Ending RGB color
        """
        colors = []
        for i in range(self.num_leds):
            # Calculate interpolation factor
            factor = i / (self.num_leds - 1)
            # Linear interpolation between colors
            r = int(start_rgb[0] + (end_rgb[0] - start_rgb[0]) * factor)
            g = int(start_rgb[1] + (end_rgb[1] - start_rgb[1]) * factor)
            b = int(start_rgb[2] + (end_rgb[2] - start_rgb[2]) * factor)
            colors.append((r, g, b))

        self.set_multiple_colors(colors)

    def set_all_black(self) -> None:
        """Set all LEDs to black (disable LEDs)"""
        self.set_all_color((0, 0, 0))
