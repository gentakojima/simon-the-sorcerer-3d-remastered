"""Independent camera routing, installation and native glide timing tests."""
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import camera_models
import plus


class CameraModels(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.data = self.root/"Data"
        self.data.mkdir()

    def test_isolated_models_and_existing_artwork(self):
        for folder in ("OpeningScene","OpeningStory","Openingflyby","Openingfolio",
                       "CameraMoves","Z1Temple","Zone2Forest","OutTro","Map"):
            zone = self.data/folder
            zone.mkdir()
            (zone/"shared.NIF").write_bytes(b"scene")
            (zone/"static.nif").write_bytes(b"still")
            (zone/"previousHD.nif").write_bytes(b"old")
            (zone/(folder+".sim")).write_bytes(folder.encode())

        def bake(source, cues, *, model):
            if model=="static.nif":
                return source
            self.assertEqual(model,"shared.NIF")
            return source+b":"+cues

        alias = "Data/Z1Temple/altarHD.nif"
        assets = {alias:b"HD"}
        with patch.object(camera_models.camera_tracks,"smooth_all",side_effect=bake):
            camera_models.prepare(self.root,assets,{"Data/Z1Temple/shared.nif":alias})
        self.assertEqual(assets.pop(alias),b"HD:Z1Temple")
        index = assets.pop("Data/CameraMoves/index.txt").decode().splitlines()
        zones = ("Map","Openingflyby","OutTro","Zone2Forest")
        self.assertEqual(index,["Data\\"+name+"\\shared.NIF" for name in zones])
        self.assertEqual(assets,{f"Data/CameraMoves/{i:03}.nif":b"scene:"+name.encode()
                                 for i,name in enumerate(zones)})
        self.assertEqual((self.data/"Z1Temple/shared.NIF").read_bytes(),b"scene")

    def test_refuse_links_to_another_installation(self):
        target = self.data/"CameraMoves"
        try:
            target.symlink_to(self.root,target_is_directory=True)
        except OSError:
            self.skipTest("Cannot create symlinks on this system")
        with self.assertRaises(ValueError):
            camera_models.prepare(self.root,{},{})

    def test_reject_incompatible_glide_layout_without_changes(self):
        exe = bytearray(0x1ba000)
        struct.pack_into("<I",exe,0x278,0xc7460)
        for site in (0x6928e,0x6df7b):
            struct.pack_into("<Bi",exe,site,0xe8,0xa240-site-5)
        for offset in (0x278,0x6928e,0x6df7c,0x1b9fa0,0x1b9faf):
            damaged = exe.copy()
            damaged[offset] ^= 0x80
            before = damaged.copy()
            with self.assertRaises(ValueError):
                plus.camera_glides(damaged)
            self.assertTrue(damaged==before)
        plus.camera_glides(exe)
        # When the adapter is absent the stub jumps to the native updater.
        self.assertEqual(0x1b9fb0+struct.unpack_from("<i",exe,0x1b9fac)[0],0xa240)

    @unittest.skipUnless(shutil.which("cc"),"No native C compiler")
    def test_glide_timing(self):
        test = Path(__file__).with_name("test_camera_glide.c")
        binary = self.root/"test_camera_glide"
        subprocess.run(["cc","-std=c11","-O2","-Wall","-Wextra","-Werror",
                        test,"-o",binary,"-lm"],check=True)
        subprocess.run([binary],check=True)
