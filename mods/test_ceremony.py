"""Control-flow and camera checks for the retimed pyramid ceremony."""
import struct
import unittest

import camera_tracks
import ceremony
import plus


INTRO = plus.JUEGO / "Data/OpeningScene"


@unittest.skipUnless((INTRO/"OpeningScene.sim").is_file(), "Local opening scene required")
class Ceremony(unittest.TestCase):
    def setUp(self):
        self.script = (INTRO/"OpeningScene.sim").read_bytes()
        self.edited = ceremony.pace(self.script)

    def test_only_the_second_procedure_changes_and_keeps_each_voice(self):
        self.assertEqual(len(self.script), len(self.edited))
        part = struct.unpack_from("<I", self.script, 112)[0]
        self.assertEqual(self.script[:part], self.edited[:part])
        before, after = [list(camera_tracks.commands(data)) for data in (self.script, self.edited)]
        for lang in (b"ifenglish", b"ifgerman", b"iffrench", b"ifitalian"):
            def recordings(commands):
                return {tuple(row[-4:]) for row in commands
                        if row[0] == lang and row[1:2] == [b"messagenowait"]}
            self.assertEqual(recordings(before), recordings(after))
        cleanup = [b"detach", b"open_soulgreen"]
        self.assertEqual(before[before.index(cleanup):], after[after.index(cleanup):])

    def test_kept_shots_and_effects_play_at_the_original_rate(self):
        rows = list(camera_tracks.commands(self.edited))
        for start, end in (*ceremony.ENTRY, (606, 760), (2140, 2350), (2682, 2844), (3136, 3232)):
            i = rows.index([b"animate", b"opening", str(start).encode(), str(end).encode()])
            waits = 0
            for line in rows[i+1:]:
                if line[0] == b"switchtocamera" or line[:2] == [b"animate", b"opening"]:
                    break
                if line[0] == b"waitframes":
                    waits += int(line[1])
            self.assertEqual(waits, end-start)
        self.assertIn([b"ifgerman", b"waitframes", b"50"], rows)
        self.assertEqual(rows.count([b"playsfx", b"446", b"0", b"0"]), 6)
        self.assertIn([b"killallanimations", b"opening_sparks"], rows)

    def test_unrecognized_cues_cannot_remove_a_different_voice_or_effect(self):
        for needle in (b"1316 OPEN_c3hed01", b"playsfx 446", b"waitframes 200\r\ndetach OPEN_newSuperSpray01"):
            cue = needle.translate(ceremony._CODE)
            self.assertIn(cue, self.script)
            with self.assertRaises(ValueError):
                ceremony.pace(self.script.replace(cue, b"x"+cue[1:], 1))

    def test_only_lenses_change_and_smoothing_keeps_the_revised_priest_shot(self):
        original = (INTRO/"opening.nif").read_bytes()
        shots = camera_tracks.shots(self.edited)
        for aspect in (4/3, 16/9, 21/9):
            edited = ceremony.frame(original, aspect)
            restored = bytearray(edited)
            for base, offsets, length in ((0x7a18f, (21, 362, 426), 12),
                                          (0x5196d7, (21,), 48), (0x6f6685, (21,), 48)):
                for offset in offsets:
                    region = slice(base + offset, base + offset + length)
                    restored[region] = original[region]
            self.assertEqual(restored, original)
            compiled = camera_tracks.smooth(edited, shots)
            camera = next(t for t in camera_tracks.cameras(compiled) if t.name == b"camera04")
            rest = struct.unpack_from("<3f", edited, 0x7a18f + 21)
            self.assertEqual({p for _, p in camera.positions}, {rest})
            self.assertGreater(rest[1], 9150)
