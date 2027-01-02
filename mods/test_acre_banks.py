"""Verify the six joins and the two tapered ends of each Acre Gap bank."""
from collections import defaultdict
import math
import re
import struct
import unittest

import acre_banks
import acre_floor
import plus


MODEL = plus.JUEGO / "Data/Zone2Forest/Z2LOWERLAND.NIF"
UPPER = MODEL.with_name("Z2UPPERLAND.NIF")
TEMPLE = MODEL.with_name("Z2SUB2TEMPLEGROUNDS.nif")


class AcreBanks(unittest.TestCase):
    @unittest.skipUnless(MODEL.is_file(), "Local lower forest required")
    def test_only_the_inner_shrub_edges_change(self):
        source = acre_banks.align_banks(MODEL.read_bytes())
        result = bytearray(acre_banks.align_shrub(source))
        total = 0
        for record in re.finditer(rb"\x0a\0\0\0NiTriShape", source):
            start = record.end()+4
            if struct.unpack_from("<I", source, start+98)[0] != 0x083905c0:
                continue
            if struct.unpack_from("<H", source, start+114)[0] != 8:
                continue
            for i in range(8):
                u,v = struct.unpack_from("<ff", source, start+340+12*i)
                if abs(u-.5) > .02:
                    continue
                total += 1
                vertex, normal = start+120+12*i, start+220+12*i
                x,y = struct.unpack_from("<ff", result, vertex)
                # The texture top (low V) points up in all eight local frames.
                up = 1 if y*(.5-v) > 0 else -1
                self.assertEqual(struct.unpack_from("<3f", result, normal), (0,up,0))
                self.assertGreater(-x*up, .302)
                self.assertLess(-x*up, .32)
                result[vertex:vertex+4] = source[vertex:vertex+4]
                result[normal:normal+12] = source[normal:normal+12]
        self.assertEqual(total, 7*8*4)
        self.assertTrue(result == source)

    @unittest.skipUnless(MODEL.is_file(), "Local lower forest required")
    def test_signpost_shrub_layout_is_verified(self):
        source = bytearray(MODEL.read_bytes())
        source[acre_floor.shape(source, 0x084062b0) + 220] ^= 1
        with self.assertRaises(ValueError):
            acre_banks.align_shrub(bytes(source))

    @unittest.skipUnless(TEMPLE.is_file(), "Local temple grounds required")
    def test_path_ends_stay_on_grass(self):
        source = TEMPLE.read_bytes()
        result = bytearray(acre_banks.align_path_end(source))
        for key, n in ((0x06a4fe20, 8), (0x06a542b0, 18)):
            start = acre_floor.shape(source, key)
            for i in range(n):
                offset = start + 131 + 24*n + 12*i + 4
                old, = struct.unpack_from("<f", source, offset)
                new, = struct.unpack_from("<f", result, offset)
                self.assertAlmostEqual(new, max(.004, min(.996, old)))
                result[offset:offset+4] = source[offset:offset+4]
        self.assertTrue(result == source)

    @unittest.skipUnless(UPPER.is_file(), "Local upper forest required")
    def test_triangle_uses_the_adjoining_meadow(self):
        source = UPPER.read_bytes()
        result = bytearray(acre_banks.align_upper_edge(source))
        tip = acre_floor.shape(source, 0x0727d950)
        field = acre_floor.shape(source, 0x0727b180)
        self.assertEqual(result[tip+81:tip+85], source[field+81:field+85])
        result[tip+81:tip+85] = source[tip+81:tip+85]
        for i,j in enumerate((35,31,30)):
            a,b = tip+203+12*i,field+1667+12*j
            self.assertEqual(result[a:a+8], source[b:b+8])
            result[a:a+8] = source[a:a+8]
        self.assertTrue(result == source)

    def test_missing_banks_are_rejected(self):
        with self.assertRaises(ValueError):
            acre_banks.align_banks(b"")

    @unittest.skipUnless(MODEL.is_file(), "Local lower forest required")
    def test_modified_bank_is_rejected(self):
        data = bytearray(MODEL.read_bytes())
        data[acre_floor.shape(data, 0x082629e0) + 110] ^= 1
        with self.assertRaises(ValueError):
            acre_banks.align_banks(bytes(data))

    @unittest.skipUnless(MODEL.is_file(), "Local lower forest required")
    def test_only_bank_uvs_change_with_or_without_the_meadow(self):
        original = MODEL.read_bytes()
        for source in (original, acre_floor.apply(original, plus.RECURSOS)):
            restored = bytearray(acre_banks.align_banks(source))
            for key in acre_banks.BANKS:
                start = acre_floor.shape(source, key)
                n = struct.unpack_from("<H", source, start+110)[0]
                for i in range(n):
                    offset = start + 144 + 24*n + 12*i
                    pair = slice(offset, offset+8)
                    self.assertNotEqual(restored[pair], source[pair])
                    restored[pair] = source[pair]
            self.assertTrue(restored == source)

    @unittest.skipUnless(MODEL.is_file(), "Local lower forest required")
    def test_equal_scale_and_continuous_edges(self):
        data = acre_banks.align_banks(MODEL.read_bytes())
        points = []
        edges = defaultdict(list)
        for key in acre_banks.BANKS:
            start = acre_floor.shape(data, key)
            n = struct.unpack_from("<H", data, start+110)[0]
            tex = start + 144 + 24*n
            coords = []
            for i in range(n):
                p = struct.unpack_from("<3f", data, start + 116 + 12*i)
                uv = struct.unpack_from("<2f", data, tex + 12*i)
                # The last pair of shapes disagree by .035 world units.
                index = next((j for j,q in enumerate(points) if math.dist(p,q)<.04), len(points))
                if index == len(points):
                    points.append(p)
                self.assertAlmostEqual(uv[1], .998 if p[2] < 6600 else .002)
                coords.append((index,uv))
            # The vertices follow the perimeter of each triangle or quad.
            bottom = [(points[i][:2],u) for i,(u,v) in coords if v > .5]
            (a,u),(b,v) = bottom
            self.assertAlmostEqual(math.dist(a,b), abs(u-v)*255, delta=1)
            for a,b in zip(coords, coords[1:]+coords[:1]):
                (i,p),(j,q) = sorted((a,b))
                edges[i,j].append((p,q))
        shared = [pairs for pairs in edges.values() if len(pairs) == 2]
        self.assertEqual(len(shared), 6)
        for a,b in shared:
            self.assertEqual(a,b)
