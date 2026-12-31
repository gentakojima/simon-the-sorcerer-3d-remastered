"""Verify the pyramid flights shared by the menu and playable temple."""
import hashlib
import struct
import unittest
from unittest.mock import patch

import plus
import summit
from surfaces import surfaces


class FlybySteps(unittest.TestCase):
    def test_pyramid_uses_shared_treads_and_separate_rails(self):
        rail, steps = plus.PYRAMID
        self.assertEqual(steps[3:], plus.TREE_STAIRS[0][3:])
        self.assertEqual(rail[3], "PyramidRail")

    def test_treads_follow_vertex_order_and_keep_the_existing_rails(self):
        prefix = struct.pack("<I10sI", 10, b"NiTriShape", 123)
        # Two of the six ramps use a different vertex order from the others.
        original = ((-.05, 2.5, 1), (1.05, -1.4, .25), (-.05, -1.4, .25), (1.05, 2.5, 1))
        expected = ((.075, 3.75, 1), (.925, 0, .25), (.075, 0, .25), (.925, 3.75, 1))

        def payload(coords):
            return bytes(227) + b"".join(struct.pack("<3f", *uv) for uv in coords) + bytes(52)

        source = prefix + payload(original)
        digest = hashlib.sha256(payload(original)).hexdigest()
        with patch.object(summit, "FLYBY_FLIGHTS", {123: (327, 15, digest)}):
            mapped = summit.flyby_steps(source)
            self.assertEqual(mapped, prefix + payload(expected))
            for damaged in (source[:12], source[:-1], source + source, mapped):
                with self.assertRaisesRegex(ValueError, "flyby stair"):
                    summit.flyby_steps(damaged)

    def test_flyby_matches_every_flight_on_the_playable_pyramid(self):
        flyby = plus.JUEGO / "Data/Openingflyby/openfly.nif"
        temple = plus.JUEGO / "Data/Zone2Forest/Z2SUB2TEMPLEGROUNDS.nif"
        if not (flyby.is_file() and temple.is_file()):
            self.skipTest("Local game required")

        def coordinates(source, mapped, flights, offset):
            # The original UVs uniquely identify corresponding quads in
            # these two models even though their serialized IDs differ.
            pairs = {}
            restored = bytearray(mapped)
            for start, _ in surfaces(source, flights, "stair"):
                base = start + offset
                pairs[source[base:base+48]] = mapped[base:base+48]
                for pos in range(base, base+48, 12):
                    restored[pos:pos+8] = source[pos:pos+8]
            self.assertTrue(restored == source)
            self.assertEqual(len(pairs), 6)
            return pairs

        menu, room = flyby.read_bytes(), temple.read_bytes()
        mapped = summit.flyby_steps(menu)
        self.assertEqual(coordinates(menu, mapped, summit.FLYBY_FLIGHTS, 227),
                         coordinates(room, summit.summit_mapping(room), summit.FLIGHTS, 240))
        textured = plus.model_textures(mapped, plus.PYRAMID)
        for material in ("TreeStair", "PyramidRail"):
            self.assertEqual(textured.count(plus.texture_bytes(material, 1)), 1)
