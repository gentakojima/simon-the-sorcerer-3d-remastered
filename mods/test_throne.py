"""Verify the letter, priest and dais in the player's own model files."""
import unittest

import model_images
import plus
import throne


class HighPriest(unittest.TestCase):
    def test_letter_languages(self):
        labels = (plus.RECURSOS/"throne/letters.tsv").read_text(encoding="utf-8").splitlines()
        self.assertEqual([row.split("\t")[0] for row in labels], list(plus.LANGUAGES))
        for row in labels:
            self.assertEqual(len(row.split("\t")), 9)
            self.assertIn("20 ", row)
        fronts = set()
        for lang in plus.LANGUAGES:
            front = plus.texture_bytes("throne/Letter."+lang, 1)
            back = plus.texture_bytes("throne/Back."+lang, 1)
            self.assertEqual(len(front), 512*1024*3)
            self.assertEqual(len(back), 256*512*3)
            fronts.add(front)
        self.assertEqual(len(fronts), len(labels))

    def test_master_switch(self):
        cfg = plus.validar_opciones({"journal": True, "hd_textures": False})
        active = plus.scene_options(cfg)
        self.assertTrue(cfg["throne"])
        self.assertFalse(active["throne"])
        self.assertTrue(active["pickup_flight"])
        self.assertTrue(active["temple_timing"])

    @unittest.skipUnless((plus.JUEGO/throne.MODELS[0][0]).is_file(), "Local GOG models required")
    def test_all_letter_props_and_duplicate_faces(self):
        resources, paths = {}, {}
        throne.prepare(plus.JUEGO, "es", resources, paths, plus.texture_bytes)
        for source, target, groups, letter, _ in throne.MODELS:
            self.assertEqual(paths[source], target)
            original = (plus.JUEGO/source).read_bytes()
            updated = resources[target]
            old = list(model_images.images(original))
            new = list(model_images.images(updated))
            self.assertEqual([i.address for i in old], [i.address for i in new])
            if groups is throne.CLOSEUP:
                lit = throne.light_letter(original)
                self.assertEqual(len(lit), len(original))
                self.assertLessEqual(sum(a!=b for a,b in zip(lit,original)), 24)
                self.assertNotEqual(lit, original)
                with self.assertRaises(ValueError):
                    throne.light_letter(lit)
            if letter:
                for index, name in zip(letter, ("Letter", "Back")):
                    image = new[index]
                    self.assertEqual(updated[image.start+12:image.end],
                                     plus.texture_bytes("throne/"+name+".es", 1))
            if groups is throne.PRIEST:
                self.assertEqual(len(new), 43)
                self.assertTrue(all(b.width > a.width for a, b in zip(old, new)))
                faces = plus.texture_bytes("prologue/Priest", 1)
                stride = 512*256*3
                for index, frame in ((5, 0), (24, 0), (16, 7), (4, 7), (17, 8)):
                    image = new[index]
                    self.assertEqual(updated[image.start+12:image.end], faces[frame*stride:(frame+1)*stride])

    @unittest.skipUnless((plus.JUEGO/throne.FOREST/"Z2SUB2TEMPLEGROUNDS.nif").is_file(), "Local GOG temple required")
    def test_dais_and_shared_coping(self):
        data = (plus.JUEGO/throne.FOREST/"Z2SUB2TEMPLEGROUNDS.nif").read_bytes()
        updated = plus.model_textures(data, throne.DAIS + plus.TREE_FLOOR + plus.TREE_STAIRS + plus.TEMPLE_GROUNDS)
        old = list(model_images.images(data))
        new = list(model_images.images(updated))
        self.assertEqual([i.address for i in old], [i.address for i in new])
        for index in (24, 86, 110, 121, 128, 150, 156, 176, 213, 228, 253, 260, 305, 314, 330, 336, 342, 353, 365):
            self.assertGreater(new[index].width, old[index].width)
