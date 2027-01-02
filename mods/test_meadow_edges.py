"""Grass continuity and byte preservation for mod 104."""
from collections import defaultdict
import math
import struct
import unittest

import acre_floor
import meadow_edges as grass
import plus


FOREST = plus.JUEGO / "Data/Zone2Forest"
LOWER = FOREST / "Z2LOWERLAND.NIF"
UPPER = FOREST / "Z2UPPERLAND.NIF"
TEMPLE = FOREST / "Z2SUB2TEMPLEGROUNDS.nif"


class MeadowEdges(unittest.TestCase):
    def test_bad_source_rejected(self):
        for zone in ("L", "U", "T", "?"):
            with self.assertRaises(ValueError):
                grass.align_ground(b"unknown terrain", zone)

    def verify(self, source, zone, keys, expected, protected=()):
        """Walk triangle indices and compare both ends of each shared edge."""
        result = grass.align_ground(source, zone)
        restored = bytearray(result)
        points = []
        edges = defaultdict(list)

        def vertex(xy):
            # The temple overlap is slightly raised. Only XY must agree.
            for index, p in enumerate(points):
                if math.dist(xy, p) < .04:
                    return index
            points.append(xy)
            return len(points)-1

        for key in keys:
            start = acre_floor.shape(source, key)
            pos = start + 103 + source[start]
            count = struct.unpack_from("<H", source, pos-6)[0]
            tex = pos+24*count+28
            triangles = struct.unpack_from("<H", source, tex-8)[0]
            faces = tex+12*count+8+16*triangles
            vertices = []
            for i in range(count):
                xy = struct.unpack_from("<2f", result, pos+12*i)
                uv = struct.unpack_from("<2f", result, tex+12*i)
                self.assertTrue(all(map(math.isfinite, uv)))
                vertices.append((vertex(xy), uv))
                if key not in protected:
                    pair = slice(tex+12*i, tex+12*i+8)
                    restored[pair] = source[pair]
            for t in range(triangles):
                a, b, c = struct.unpack_from("<3H", result, faces+6*t)
                for i, j in ((a, b), (b, c), (c, a)):
                    (p, u), (q, v) = sorted((vertices[i], vertices[j]))
                    edges[p, q].append((key, u+v))

        self.assertTrue(restored == source)
        self.assertTrue(result != source)
        shared = 0
        for pair in edges.values():
            if len(pair) != 2 or pair[0][0] == pair[1][0]:
                continue
            (_, a), (_, b) = pair
            shared += 1
            shift = tuple(round(x-y) for x, y in zip(a[:2], b[:2]))
            for x, y, d in zip(a, b, shift*2):
                self.assertAlmostEqual(x-y, d, delta=1e-6)
        self.assertEqual(shared, expected)
        return result

    @unittest.skipUnless(LOWER.is_file(), "Local lower forest required")
    def test_lower_with_and_without_acre_gap(self):
        original = LOWER.read_bytes()
        acre = tuple(key for key, _ in acre_floor.MEADOW)
        keys = grass._LOWER + grass._RIM + acre
        for enabled in (False, True):
            with self.subTest(acre=enabled):
                data = acre_floor.apply(original, plus.RECURSOS) if enabled else original
                result = self.verify(data, "L", keys, 132, acre if enabled else ())
                _, count, tex = grass._mesh(result, 0x083d2150)
                uv = [struct.unpack_from("<2f", result, tex+12*i) for i in range(count)]
                for axis in zip(*uv):
                    self.assertTrue(.01 < max(axis)-min(axis) < .1)

    @unittest.skipUnless(LOWER.is_file(), "Local lower forest required")
    def test_signposts_keep_their_worn_ground(self):
        # Triangle indices and barycentric coordinates of each signpost base.
        posts = (
            (0x083d2220, (33, 34, 42), (.43828415, .26437211, .29734374)),
            (0x082fa940, (26, 27, 36), (.29072308, .19360421, .51567271)),
            (0x06b5cd90, (19, 20, 33), (.50585488, .03243966, .46170546)),
        )
        original = LOWER.read_bytes()
        for data in (original, acre_floor.apply(original, plus.RECURSOS)):
            result = grass.align_ground(data, "L")
            for key, vertices, weights in posts:
                tex = grass._mesh(original, key)[2]
                for axis in (0, 4):
                    delta = 0.
                    for i, weight in zip(vertices, weights):
                        pos = tex+12*i+axis
                        a = struct.unpack_from("<f", original, pos)[0]
                        b = struct.unpack_from("<f", result, pos)[0]
                        delta += weight*(b-a)
                    self.assertAlmostEqual(delta, round(delta), delta=1e-6)

    @unittest.skipUnless(UPPER.is_file(), "Local upper forest required")
    def test_upper(self):
        keys = (0x0727b180, 0x098df300, 0x072ea860, 0x098eae20)
        self.verify(UPPER.read_bytes(), "U", keys, 13, keys[1:])

    @unittest.skipUnless(TEMPLE.is_file(), "Local temple grounds required")
    def test_temple(self):
        self.verify(TEMPLE.read_bytes(), "T", grass._JETTY + grass._PLAIN, 15)

    @unittest.skipUnless(LOWER.is_file() and TEMPLE.is_file(), "Local forest required")
    def test_jetty_reuses_the_same_mapping(self):
        lower = grass.align_ground(LOWER.read_bytes(), "L")
        temple = grass.align_ground(TEMPLE.read_bytes(), "T")
        _, n, a = grass._mesh(lower, 0x083d2220)
        _, m, b = grass._mesh(temple, 0x06ab9390)
        self.assertEqual(n, m)
        self.assertEqual(lower[a:a+12*n], temple[b:b+12*m])
