"""Mod 104. Exercise the artist's material list and both model loaders."""
from pathlib import Path
import tempfile
import unittest

import model_images
import nature
import plus


ASSETS = plus.RECURSOS/"nature"
DATA = plus.JUEGO/"Data"


class NatureTests(unittest.TestCase):
    def test_packed_materials(self):
        used = set()
        for model, records in nature.materials(plus.RECURSOS).items():
            self.assertLess(len("Data/"+model),96)
            for digest, tile, w, h in records.values():
                self.assertEqual(len(bytes.fromhex(digest)),32)
                if tile=="Meadow":
                    self.assertEqual((w,h),(2048,2048))
                    continue
                rgb = ASSETS/(tile+".rgb")
                if rgb.is_file():
                    self.assertEqual(rgb.stat().st_size,w*h*3)
                else:
                    rgb = ASSETS/(tile+".rgba")
                    self.assertEqual(rgb.stat().st_size,w*h*4)
                    if rgb not in used:
                        alpha = rgb.read_bytes()[3::4]
                        self.assertEqual(min(alpha),0)
                        self.assertGreater(max(alpha),240)
                used.add(rgb)
        self.assertEqual(used,set(ASSETS.glob("*.rgb*")))

    def test_bank_wrap_has_no_vertical_line(self):
        tile = (ASSETS/"Bank.rgb").read_bytes()
        def delta(i,j):
            return sum(abs(tile[p+3*i+c]-tile[p+3*j+c])
                       for p in range(0,len(tile),512*3) for c in range(3))
        interior = sum(delta(i,i+1) for i in range(0,511,16))/32
        self.assertLess(delta(511,0),interior*1.5)
        self.assertGreater(interior,0)

    def test_texture_switch_survives_upgrade(self):
        cfg = plus.validar_opciones({"journal":True, "hd_textures":False})
        self.assertTrue(cfg["nature"])
        self.assertFalse(plus.scene_options(cfg)["nature"])
        self.assertFalse(plus.validar_opciones({})["nature"])
        self.assertFalse(plus.validar_opciones({"journal":True, "nature":False})["nature"])

    @unittest.skipUnless((DATA/"TREE1.nif").is_file(),"Local game required")
    def test_each_record_keeps_its_id_format_and_neighbours(self):
        for model, records in nature.materials(plus.RECURSOS).items():
            with self.subTest(model=model):
                source = (DATA/model).read_bytes()
                result = nature.paint(source,records,model,plus.texture_bytes)
                a = b = 0
                for index,(old,new) in enumerate(zip(model_images.images(source),
                                                     model_images.images(result),strict=True)):
                    self.assertEqual((old.address,old.kind),(new.address,new.kind))
                    if index in records:
                        self.assertTrue(source[a:old.start]==result[b:new.start])
                        self.assertEqual((new.width,new.height),records[index][2:])
                        a,b = old.end,new.end
                self.assertTrue(source[a:]==result[b:])

    @unittest.skipUnless((DATA/"TREE1.nif").is_file(),"Local game required")
    def test_rejects_mismatched_images(self):
        source = (DATA/"TREE1.nif").read_bytes()
        records = nature.materials(plus.RECURSOS)["TREE1.nif"]
        index = min(records)
        data = bytearray(source)
        data[list(model_images.images(source))[index].end-1] ^= 1
        with self.assertRaisesRegex(ValueError,"Unrecognized nature material"):
            nature.paint(data,records,"tree",plus.texture_bytes)

    @unittest.skipUnless((DATA/"TREE1.nif").is_file(),"Local game required")
    def test_existing_aliases_share_their_copy(self):
        # The launcher has already staged private copies for the intro,
        # selected trees and flame models. Only the remaining models
        # belong in the extra index, and their paths must stay unambiguous.
        with tempfile.TemporaryDirectory() as tmp:
            game = Path(tmp)
            (game/"Data").mkdir()
            models = nature.materials(plus.RECURSOS)
            files,aliases = {},{}
            for model in models:
                src = DATA/model
                if model=="TREE1.nif":
                    (game/"Data"/model).write_bytes(src.read_bytes())
                    continue
                if model=="OpeningScene/opening.nif":
                    alias = "Data/OpeningStory/opening.nif"
                else:
                    alias = "Data/test"+str(len(aliases))+".nif"
                    aliases["Data/"+model] = alias
                files[alias] = src.read_bytes()
            nature.prepare(game,plus.RECURSOS,files,aliases,plus.texture_bytes)
            self.assertEqual(files["Data/NatureHD/index.txt"],b"Data\\TREE1.nif\n")
            self.assertEqual(aliases["Data/TREE1.nif"],"Data/NatureHD/000.nif")
            self.assertEqual(len(files),len(models)+1)
            self.assertTrue((game/"Data/TREE1.nif").read_bytes()==(DATA/"TREE1.nif").read_bytes())
