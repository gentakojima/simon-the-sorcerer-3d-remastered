"""Check the material across the rear and brim seams of simhat02."""
import unittest

import plus


class SimonHat(unittest.TestCase):
    def test_hat_wraps_without_dark_borders(self):
        data = plus.texture_bytes("SimonHat", 1)
        size = 512
        self.assertEqual(len(data), size * size * 3)
        for channel in range(3):
            plane = data[channel::3]
            for index in range(size):
                row = plane[index * size:(index + 1) * size]
                column = plane[index::size]
                for axis, line in (("U", row), ("V", column)):
                    where = (axis, index, channel)
                    # The 1-, 2- and 4-texel footprints at the wrap must agree.
                    for width in (1, 2, 4):
                        self.assertEqual(sum(line[-width:]), sum(line[:width]), where)
                    # Matching black borders would still paint a stripe.
                    seam = line[-7:] + line[:7]
                    self.assertEqual(min(seam), min(seam[0], seam[-1]), where)
