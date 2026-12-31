"""Asset and geometry checks for the opening cinematics."""
from pathlib import Path
import math
import struct
import tempfile
import unittest
import zlib

import model_images
import plus
import prologue as story


class OpeningAssets(unittest.TestCase):
    def test_effective_switches(self):
        cfg = plus.validar_opciones({"journal":True})
        self.assertTrue(all(cfg[plus.CLAVES[n]] for n in range(97,100)))
        low = plus.scene_options(dict(cfg,hd_textures=False))
        for n in (97,98,99):
            self.assertFalse(low[plus.CLAVES[n]])

    def test_four_distinct_recap_planes_per_language(self):
        unique = [set() for _ in range(4)]
        for lang in plus.LANGUAGES:
            name,w,h,slots = story.recap_planes(lang)[0]
            self.assertEqual(len(slots),4)
            self.assertEqual(tuple(s[0] for s in slots),(1,0,11,6))
            data = plus.texture_bytes(name,2)
            self.assertEqual(len(data),4*w*h*4)
            self.assertEqual(data[:3],bytes((255,226,36)))
            for n,limit in enumerate((721,962,1024,1024)):
                plane = data[n*w*h*4+3:(n+1)*w*h*4:4]
                unique[n].add(zlib.crc32(plane))
                self.assertEqual(max(plane),255)
                self.assertFalse(any(plane[:12*w]) or any(plane[(limit-12)*w:]))
                self.assertFalse(any(plane[::w]) or any(plane[w-1::w]))
        self.assertEqual([len(s) for s in unique],[len(plus.LANGUAGES)]*4)

    def test_invalid_or_incomplete_recap_cannot_be_installed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/"prologue").mkdir()
            for data in (b"bad",zlib.compress(b"small"),zlib.compress(bytes(4*1024**2))+b"extra"):
                (root/"prologue/Recap.en.a8z").write_bytes(data)
                with self.assertRaises(ValueError):
                    story.recap_pixels(root,"en",2)

    def test_mouth_shapes_and_blinks_are_distinct(self):
        for name,w,h,frames in story.WORKSHOP+story.CEREMONY:
            if name.split("/")[-1] in ("RuntFace","Priest","Sage","Adept","Companion"):
                raw = plus.texture_bytes(name,1)
                size = w*h*3
                self.assertEqual(len(raw),size*len(frames))
                poses = [raw[i:i+size] for i in range(0,len(raw),size)]
                self.assertEqual(len(set(poses)),len(poses))
                self.assertEqual(len({p[:size//8] for p in poses}),1)

    def test_flames_have_transparency_and_keep_the_loop_length(self):
        for loop in (story.CANDLES,story.FIRE):
            self.assertEqual([key[-1] for key in loop],list(range(11)))
            _,_,_,name,w,h,_ = loop[0]
            alpha = plus.texture_bytes(name,2)[3::4]
            frames = [alpha[i:i+w*h] for i in range(0,len(alpha),w*h)]
            self.assertEqual(len(alpha),11*w*h)
            self.assertEqual(len(set(frames)),11)
            for mask in frames:
                self.assertLess(min(mask),4)
                self.assertGreater(max(mask),220)
                self.assertLess(max(mask[:w]),35)
                self.assertGreater(max(mask[-8*w:]),100)


DATA = plus.JUEGO/"Data"
INTRO = DATA/"OpeningScene"


@unittest.skipUnless((INTRO/"OpeningScene.sim").is_file(),"Local game required")
class OpeningModels(unittest.TestCase):
    def test_title_and_text_cannot_obscure_each_other(self):
        source = (INTRO/story.CRAWL).read_bytes()
        for aspect in (4/3,16/9,64/27):
            data = story.fit_crawl(source,aspect)
            last = math.inf
            for node,mesh,_,_ in story.PLANES:
                z = struct.unpack_from("<f",data,node+27)[0]
                edges = [z+struct.unpack_from("<f",data,mesh+128+12*j)[0] for j in range(4)]
                self.assertGreater(last-max(edges),.09)
                last = min(edges)
            self.assertAlmostEqual(struct.unpack_from("<f",data,story.PLANES[0][1]+252)[0],
                                   .705,places=5)

    def test_script_texture_index_and_default_slot_show_the_same_recap(self):
        source = (INTRO/story.CRAWL).read_bytes()
        for lang in plus.LANGUAGES:
            groups = story.recap_planes(lang)
            data = story.scene(source,story.CRAWL,groups,plus.texture_bytes,aspect=16/9)
            frames = list(model_images.images(data))
            for slot,default in enumerate((1,0,11,6)):
                a = frames[default]
                self.assertEqual((a.width,a.height,a.kind),(1024,1024,2))
                if lang in ("fr","it"):
                    slots = (2,4,5,7) if lang=="fr" else (10,3,8,9)
                    b = frames[slots[slot]]
                    self.assertEqual(data[a.start:a.end],data[b.start:b.end])

    def test_pyramid_stair_quads_only_change_the_uv_pairs(self):
        source = (INTRO/story.TEMPLE).read_bytes()
        result = story.temple_steps(source)
        restored = bytearray(result)
        for start,(count,) in story.surfaces(source,story.STAIRS,"test"):
            for i in range(4):
                offset = start+227+i*12
                u,v = struct.unpack_from("<ff",result,offset)
                self.assertIn(round(u,3),(.075,.925))
                self.assertIn(v,(0.,count/4))
                restored[offset:offset+8] = source[offset:offset+8]
        self.assertEqual(source,restored)

    def test_shared_flame_stacks_in_local_models(self):
        for folder,name,target,loop in story.SHARED_FIRES:
            source = (plus.JUEGO/folder/name).read_bytes()
            self.assertNotEqual(name.lower(),target.lower())
            result = plus.model_textures(source,loop)
            self.assertEqual(len(result)-len(source),sum((a*b-w*h)*4 for w,h,_,_,a,b,_ in loop))
