"""Check the robot's wake-up layers and the timing of the fixed shot."""
import unittest

import camera_tracks
import model_images
import plus
import sordid_wake as wake


class SordidWake(unittest.TestCase):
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
