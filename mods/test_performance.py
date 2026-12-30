"""Benchmarks only measure contiguous, foreground portions of each scene."""
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import performance


class FrameTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root=Path(tmp.name)
        self.path=self.root/"frames.bin"

    def test_split_pause_and_separate_devices(self):
        def sample(mode,n,us):
            return struct.pack("<II",mode,0)+n*struct.pack("<II",mode,us)
        self.path.write_bytes(sample(1,120,25000)+sample(2,20,25000)+sample(3,120,50000)
                              +sample(1,120,25000)+sample(7,60,50000)+b"\0")
        rows=list(performance.results(self.path))
        self.assertEqual(len(rows),3)
        self.assertEqual(rows[0],("Menu",182,40.,25.,25.))
        self.assertEqual(rows[1],("Play · Mouse · hints on",105,20.,50.,50.))
        self.assertEqual(rows[2],("Play · Controller · hints off",45,20.,50.,50.))

    def test_dialogue_and_percentile(self):
        self.path.write_bytes(struct.pack("<II",8,25000)*100+struct.pack("<II",9,50000)*100)
        rows=list(performance.results(self.path))
        self.assertEqual(rows[0][0],"Dialogue choices")
        self.assertEqual(rows[1][0],"Speech")
        self.assertEqual(rows[1][-1],50.)

    def test_absence_and_short_scenes(self):
        self.assertEqual(list(performance.results(self.path)),[])
        self.path.write_bytes(struct.pack("<II",3,25000)*22)
        self.assertEqual(list(performance.results(self.path)),[])

    @unittest.skipUnless(shutil.which("cc"),"No native C compiler")
    def test_frame_limits_and_driver_fallback(self):
        test = Path(__file__).with_name("test_frame_limit.c")
        binary = self.root/"test_frame_limit"
        subprocess.run(["cc","-std=c11","-O2","-Wall","-Wextra","-Werror",
                        test,"-o",binary],check=True)
        subprocess.run([binary],check=True)

    def test_temporary_file_removed_even_on_error(self):
        def fail(name):
            path=self.root/name/"frames.bin"
            path.touch()
            raise RuntimeError("cancelled")
        with self.assertRaises(RuntimeError):
            performance.benchmark(self.root,fail)
        self.assertEqual(list(self.root.iterdir()),[])
        with patch("builtins.print"):
            self.assertEqual(performance.benchmark(self.root,lambda _:7),7)
        self.assertEqual(list(self.root.iterdir()),[])
