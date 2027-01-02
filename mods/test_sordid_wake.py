"""Check the robot's wake-up layers and the timing of the tower scene."""
from pathlib import Path
import tempfile
import unittest

import camera_tracks
import model_images
import plus
import sordid_wake as wake


class SordidWake(unittest.TestCase):
    def test_shared_laugh_uses_one_take_and_keeps_both_captions(self):
        start = b"animate openpart1part3 560 620\r\n"
        cut = b"switchtocamera open3_SCARECAM\r\n"
        raw = start + b"\r\n".join((
            b'MessageNoWait "\xa1Je!" 1302 open2_runtbod27 0 3',
            b"waitframes 80", b"animate openpart1part3 620 660", b"playsfx 0904 0 0",
            b"animatetexture open2_runtbod27 loop 0 3",
            b'MessageNoWait "\xa1Ja!" 1301 open3_sorsordybod01 0 0',
            b"waitframes 30", b"waitframes 10", b"animate openpart1part3 660 720",
            b"waitframes 40", cut,
        ))
        source = raw.translate(wake._SIM)
        with tempfile.TemporaryDirectory() as folder:
            game = Path(folder)
            voice, effect = game/"Voice/Intro/X1302.mp3", game/"SFX/X0904.mp3"
            voice.parent.mkdir(parents=True)
            effect.parent.mkdir()
            voice.write_bytes(b"take")
            files = {}
            self.assertEqual(wake.laughter(source, game, files), source)
            effect.write_bytes(b"another take")
            self.assertEqual(wake.laughter(source, game, files), source)
            effect.write_bytes(voice.read_bytes())
            unknown = raw.replace(b"waitframes 80", b"waitframes 90").translate(wake._SIM)
            self.assertEqual(wake.laughter(unknown, game, files), unknown)
            self.assertEqual(files, {})
            result = wake.laughter(source, game, files)
            self.assertEqual(wake.laughter(result, game, {}), result)
            self.assertEqual(voice.read_bytes(), b"take")
        silence = (plus.RECURSOS.parent/"carga-capitulo/silence.mp3").read_bytes()
        self.assertEqual(files, {"Voice/Intro/X9998.mp3": silence * 9})
        changed = result.translate(wake._SIM)
        self.assertEqual(len(changed), len(raw))
        self.assertTrue(changed.endswith(cut))
        self.assertNotIn(b"1302", changed)
        self.assertEqual(changed.count(b"playsfx 0904"), 1)
        self.assertIn(start + b'playsfx 0904 0 0\r\nMessageNoWait "\xa1Je!" 9998 ', changed)
        self.assertIn(b'waitframes 80\r\nanimate openpart1part3 620 660\r\n'
                      b'MessageNoWait "\xa1Ja!" 1301 open3_sorsordybod01 0 0\r\n'
                      b'animatetexture open2_runtbod27 0 4 3\r\n', changed)
        self.assertIn(b"waitframes 40\r\nanimate openpart1part3 660 720\r\n"
                      b"waitframes 40\r\nstopsfx 0904\r\n", changed)

    def test_pulse_uses_the_existing_hold_and_preserves_localized_speech(self):
        intro = b"switchtocamera open2_introcam2\r\n"
        sounds = b"Playsfx 0011 0 0\t// " + b"comment"*45 + b"\r\n"
        voice = b'messagenowait "Master // ?" 1683 open2_runtbod27 0 3\r\n'
        shot = b"switchtocamera open3_sordidwakecam\r\n"
        motion = b"animate openpart1part3 0 185\r\n"
        raw = intro + sounds + voice + shot + b"waittime 3\r\n" + motion
        changed = wake.script(raw.translate(wake._SIM)).translate(wake._SIM)
        self.assertEqual(len(changed), len(raw))
        self.assertIn(voice + shot, changed)
        self.assertTrue(changed.endswith(motion))
        actions = changed.split(shot)[1].splitlines()
        waits = [int(x.split()[1]) for x in actions if x.startswith(b"waitframes")]
        self.assertEqual((waits[0], sum(waits)), (72, 90))
        self.assertEqual(sum(x.startswith(b"detach open3_") for x in actions), 3)
        with self.assertRaises(ValueError):
            wake.script(changed.translate(wake._SIM))

    def test_unrelated_assets_are_rejected(self):
        with self.assertRaises(ValueError):
            wake.model(b"opening.nif")
        with self.assertRaises(ValueError):
            wake.script(b"OpeningScene.sim")

    @unittest.skipUnless((plus.JUEGO/"Data/OpeningScene/openpart1part3.nif").is_file(),
                         "Local opening scene required")
    def test_scene_keeps_actor_textures_and_camera_keys(self):
        folder = plus.JUEGO/"Data/OpeningScene"
        original = (folder/"openpart1part3.nif").read_bytes()
        script = (folder/"OpeningScene.sim").read_bytes()
        clips = camera_tracks.shots(script)
        self.assertEqual(camera_tracks.shots(wake.script(script)), clips)
        if (plus.JUEGO/"Voice/Intro/X1302.mp3").is_file() and (plus.JUEGO/"SFX/X0904.mp3").is_file():
            revised = wake.laughter(wake.script(script), plus.JUEGO, {})
            self.assertNotEqual(revised, wake.script(script))
            self.assertEqual(camera_tracks.shots(revised), clips)
        for data in (original, camera_tracks.smooth(original, clips)):
            result = wake.model(data)
            self.assertEqual([c.positions for c in camera_tracks.cameras(result)],
                             [c.positions for c in camera_tracks.cameras(data)])
            old = list(model_images.images(data))
            images = list(model_images.images(result))
            self.assertEqual(len(images), len(old)+3)
            for a, b in zip(old, images):
                self.assertEqual(data[a.start:a.end], result[b.start:b.end])
            for layer in images[-3:]:
                self.assertEqual((layer.width, layer.height, layer.kind), (512,128,2))
                alpha = result[layer.start+15:layer.end:4]
                self.assertEqual(alpha[0], 0)
                self.assertGreater(max(alpha), 100)
            with self.assertRaises(ValueError):
                wake.model(result)
