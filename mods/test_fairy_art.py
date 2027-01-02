"""Check the fairy actor and the separate temple flight and speech tracks."""
import runpy
import struct
import unittest

import fairy_art
import model_images
import plus


class FairyArt(unittest.TestCase):
    def test_faces_keep_all_sixteen_animation_slots(self):
        sim = runpy.run_path(str(plus.MODS / "005_inicio_directo.py"))["sim"]
        seq = (plus.RECURSOS/"fairy/Faces.bmpseq").read_bytes()
        names = [f"FairAnimFrame{i:02}.bmp" for i in range(1,17)]
        src = sim("\n".join(f"LoadImage faces\\{name}" for name in names))
        files = {}
        edited = fairy_art.expressions(src, seq, files, sim)
        self.assertEqual(len(src), len(edited))
        self.assertEqual(edited, src.replace(sim("faces\\"), sim("FayHD\\")))
        self.assertEqual(len(set(files.values())), 16)
        for name in names:
            frame = files["FayHD/"+name]
            self.assertEqual(struct.unpack_from("<I", frame, 2)[0], len(frame))
        for bad in (seq[1:], bytes(len(seq))):
            with self.assertRaises(ValueError):
                fairy_art.expressions(src, bad, {}, sim)

    def test_transparent_textures_and_master_switch(self):
        maps = plus.texture_bytes("fairy/WingsAndMagic", 2)
        size = 256*256*4
        self.assertEqual(len(maps), size*4)
        for i in range(3):
            alpha = maps[i*size+3:(i+1)*size:4]
            self.assertEqual((min(alpha), max(alpha)), (0, 255))
            self.assertGreater(len(set(alpha)), 12)
        cfg = plus.validar_opciones({"journal":True, "hd_textures":False})
        self.assertTrue(cfg["fairy_hd"])
        self.assertFalse(plus.scene_options(cfg)["fairy_hd"])
        self.assertTrue(plus.scene_options(cfg)["intro_edit"])
        self.assertEqual(plus.CLAVES[111], "fairy_hd")

    @unittest.skipUnless((plus.JUEGO/"Data/fairy.nif").is_file(), "Local fairy model required")
    def test_actor_and_arrival_keep_the_animation_and_use_identical_wings(self):
        def prepared(path, layout):
            src = (plus.JUEGO/"Data"/path).read_bytes()
            data = fairy_art.paint(src, layout, plus.texture_bytes)
            with self.assertRaises(ValueError):
                fairy_art.paint(src[:-1], layout, plus.texture_bytes)
            old, new, result = 0, 0, []
            for a,b in zip(model_images.images(src),model_images.images(data),strict=True):
                self.assertEqual((b.width,b.height,b.kind),(256,256,a.kind))
                self.assertEqual(src[old:a.start],data[new:b.start])
                result.append(data[b.start+12:b.end])
                old, new = a.end,b.end
            self.assertEqual(src[old:], data[new:])
            return result
        actor = prepared("fairy.nif", fairy_art.ACTOR)
        arrival = prepared("Z1Temple/TombFairy.nif", fairy_art.ARRIVAL)
        self.assertEqual(arrival, [actor[i] for i in (6,7,5,8)])
