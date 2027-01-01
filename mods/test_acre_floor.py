"""Mod 101 must not repaint the other fields in the lower forest."""
from pathlib import Path
from collections import defaultdict
import math
import shutil
import struct
import tempfile
import unittest

import acre_floor
import model_images
import plus


MODEL = plus.JUEGO / "Data/Zone2Forest/Z2LOWERLAND.NIF"
EOF = b"\x0b\0\0\0End Of File"
# Shape ID, UV offset after ID, vertex count. The last mesh is the firing range.
FIELDS = ((0x06b3c5a0,2232,87), (0x06b43450,2208,86), (0x0826d2b0,1704,65),
          (0x082241f0,288,6))


def payload(data, kind, key):
    marker = struct.pack("<I",len(kind))+kind+struct.pack("<I",key)
    return data.index(marker)+len(marker)


class AcreFloor(unittest.TestCase):
    def test_painted_meadow_wraps_in_both_axes(self):
        tile = (plus.RECURSOS/"meadow/Meadow.rgb").read_bytes()
        self.assertEqual(len(tile),2048*2048*3)
        # Compare grass and dirt across a wrap with adjacent texel pairs.
        for step,stride in ((3,6144),(6144,3)):
            def change(a,b):
                return sum(abs(tile[p+step*a+c]-tile[p+step*b+c])
                           for p in range(0,stride*2048,stride) for c in range(3))
            interior = sum(change(i,i+1) for i in range(0,2047,128))/16
            self.assertGreater(interior,0)
            self.assertLess(change(2047,0),1.25*interior)

    @unittest.skipUnless(MODEL.is_file(),"Local lower forest required")
    def test_shared_edges_use_the_same_mapping(self):
        changed = acre_floor.apply(MODEL.read_bytes(),plus.RECURSOS)
        edges = defaultdict(list)
        positions = []
        def vertex(p):
            for i,q in enumerate(positions):
                if math.dist(p,q)<.04:
                    return i
            positions.append(p)
            return len(positions)-1
        inside = {key for key,_,_ in FIELDS[:3]}
        neighbors = {0x06b5cd90,0x06beaee0,0x0826e4b0,0x08270c60,0x082714a0}
        for key in sorted(inside|neighbors):
            start = payload(changed,b"NiTriShape",key)
            pos = start+103+changed[start]
            n = struct.unpack_from("<H",changed,pos-6)[0]
            tex = pos+24*n+28
            count = struct.unpack_from("<H",changed,tex-8)[0]
            faces = tex+12*n+8+16*count
            points = [vertex(struct.unpack_from("<3f",changed,pos+12*i)) for i in range(n)]
            uv = [struct.unpack_from("<2f",changed,tex+12*i) for i in range(n)]
            for t in range(count):
                a,b,c = struct.unpack_from("<3H",changed,faces+6*t)
                for i,j in ((a,b),(b,c),(c,a)):
                    if points[i]>points[j]:
                        i,j = j,i
                    edges[points[i],points[j]].append((key,uv[i]+uv[j]))
        totals = [0,0]
        for pair in edges.values():
            if len(pair)!=2:
                continue
            (a,u),(b,v) = pair
            if a==b or not {a,b}&inside:
                continue
            outer = a not in inside or b not in inside
            totals[outer] += 1
            # Neighbors wrap by whole tiles. Both ends need the same offset.
            shift = tuple(round(x-y) for x,y in zip(u[:2],v[:2])) if outer else (0,0)
            for x,y,s in zip(u,v,shift*2):
                self.assertAlmostEqual(x-y,s,delta=1e-6 if outer else 0)
        self.assertEqual(totals,[51,33])

    def test_unknown_model_is_rejected(self):
        with self.assertRaises(ValueError):
            acre_floor.apply(b"not a forest",plus.RECURSOS)

    def test_truncated_rgb_cannot_be_embedded(self):
        with self.assertRaises(ValueError):
            acre_floor.material(1,2,2,bytes(11))

    @unittest.skipUnless(MODEL.is_file(),"Local lower forest required")
    def test_only_local_texture_links_and_uvs_change(self):
        source = MODEL.read_bytes()
        changed = acre_floor.apply(source,plus.RECURSOS)
        self.assertTrue(changed.endswith(EOF))
        end = len(source)-len(EOF)
        restored = bytearray(changed[:end])
        added = changed[end:-len(EOF)]
        images = list(model_images.images(changed))
        self.assertEqual(images[:-2],list(model_images.images(source)))
        # Exclude the property's own ID when counting its surviving users.
        for key,users in ((0x06b427e0,21),(0x08224880,1)):
            self.assertEqual(restored.count(struct.pack("<I",key))-1,users)
        links = []
        for key,uv,count in FIELDS:
            start = payload(source,b"NiTriShape",key)
            pos = start+94
            links.append(struct.unpack_from("<I",changed,pos)[0])
            restored[pos:pos+4] = source[pos:pos+4]
            coords = slice(start+uv,start+uv+12*count)
            self.assertNotEqual(changed[coords],source[coords])
            for i in range(count):
                pos = start+uv+12*i
                self.assertTrue(all(map(math.isfinite,struct.unpack_from("<2f",changed,pos))))
                restored[pos:pos+8] = source[pos:pos+8]
        for key,uv,indices in acre_floor.RIM:
            start = payload(source,b"NiTriShape",key)+uv
            for index in indices:
                pos = start+index*12
                restored[pos:pos+8] = source[pos:pos+8]
        self.assertTrue(restored == source[:end])
        self.assertEqual(links[:3],[links[0]]*3)
        sizes = {i.address:(i.width,i.height,i.kind) for i in images[-2:]}
        for key,width in ((links[0],2048),(links[3],1024)):
            prop = payload(added,b"NiTextureProperty",key)
            image = payload(added,b"NiImage",struct.unpack_from("<I",added,prop+17)[0])
            raw = struct.unpack_from("<I",added,image+9)[0]
            self.assertEqual(sizes[raw],(width,2048,1))

    @unittest.skipUnless(MODEL.is_file(),"Local lower forest required")
    def test_modified_shape_is_rejected(self):
        source = bytearray(MODEL.read_bytes())
        source[payload(source,b"NiTriShape",FIELDS[0][0])+94] ^= 1
        with self.assertRaises(ValueError):
            acre_floor.apply(bytes(source),plus.RECURSOS)

    @unittest.skipUnless(MODEL.is_file() and (plus.JUEGO/"Simon3D.exe").is_file(),"Local game required")
    def test_floor_alone_with_contest_and_with_hd_disabled(self):
        with tempfile.TemporaryDirectory() as tmp:
            game = Path(tmp)
            zone = game/"Data/Zone2Forest"
            zone.mkdir(parents=True)
            shutil.copyfile(MODEL,zone/MODEL.name)
            shutil.copyfile(plus.JUEGO/"Simon3D.exe",game/"Simon3D.exe")
            (game/"settings.txt").write_bytes(b"Primary Display Driver\r\n1024 * 768 * 32\r\n")
            cfg = dict(plus.INICIAL,adaptador=False,acre_floor=True)
            target = zone/"lowerHD.nif"
            plus.preparar(game,"1280x720",dict(cfg,hd_textures=False))
            self.assertFalse(target.exists())
            for contest in (False,True):
                plus.preparar(game,"1280x720",dict(cfg,acre_gap=contest))
                lower = target.read_bytes()
                self.assertEqual(len(list(model_images.images(lower))),401)
                self.assertEqual(plus.texture_bytes("acre/Banner.en",1) in lower,contest)
                self.assertTrue((game/"s3dfx.dll").is_file())
            self.assertTrue((zone/MODEL.name).read_bytes() == MODEL.read_bytes())
