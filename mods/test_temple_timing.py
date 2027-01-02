"""Verify the high priest's first encounter in the current game language."""
import struct
import unittest

import plus
import temple_timing


_FOREST = plus.JUEGO / "Data/Zone2Forest/Zone2Forest.sim"


def directory(data):
    count, = struct.unpack_from("<I", data)
    return list(struct.iter_unpack("<I50s", data[4:4+count*54]))


def sample():
    # A short stand-in for the welcome, with non-ASCII text and another
    # procedure after the cut. No scene assets are needed for this test.
    body = b"\r\n".join((
        b"SwitchToCamera Z2HIGHPRIESTSIMCAM",
        b"Animate Z2TEMPLEHIGHPRIEST startloop 1 14 50",
        b"Animate Z2SIMONSPECIFIC startloop 130 143 179",
        b'Message "Qu\x16?" 1004 simon 25 28',
        b"TextBarOff", b'MessageNoWait " " 1005 c3hed01 0 3',
        b"WaitFrames 60", b"Animate Z2TEMPLEHIGHPRIEST 51 75",
        b"Animate Z2SIMONSPECIFIC 179 190", b"WaitFrames 24",
        b"Animate Z2TEMPLEHIGHPRIEST loop 226 266",
        b"Animate Z2SIMONSPECIFIC 190 235",
        b'Message "Again?" 1006 simon 9 12',
        b"SwitchToCamera Z2HIGHPRIESTCAM", b"Done", b"",
    )).translate(temple_timing._CODE)
    start = 4 + 3*54
    return (struct.pack("<II50sI50sI50s", 3, start, b"Z2SUB2HIGHPRIESTWELCOME.txt",
                        start+len(body), b"Later.txt", start+len(body)+5, b"") +
            body + b"later")


class TempleTiming(unittest.TestCase):
    def check_archive(self, original):
        edited = temple_timing.welcome(original)
        before, after = directory(original), directory(edited)
        index = [name.split(b"\0", 1)[0].lower() for _, name in before].index(
            b"z2sub2highpriestwelcome.txt")
        self.assertEqual(before[:index+1], after[:index+1])
        delta = len(edited)-len(original)
        self.assertEqual([(pos+delta, name) for pos, name in before[index+1:]], after[index+1:])
        start, end = before[index][0], before[index+1][0]
        self.assertEqual(edited[4+54*len(after):start], original[4+54*len(before):start])
        self.assertEqual(edited[end+delta:], original[end:])
        old = original[start:end].translate(temple_timing._CODE).lower()
        new = edited[start:end+delta].translate(temple_timing._CODE).lower()
        self.assertCountEqual([line for line in old.split(b"\n") if b'message' in line],
                              [line for line in new.split(b"\n") if b'message' in line])
        cues = [b"switchtocamera z2highpriestcam", b"startloop 1 14 50", b"1005 c3hed01",
                b"waitframes 15", b"switchtocamera z2highpriestsimcam", b"startloop 130 143 179",
                b"1004 simon", b"waitframes 45", b"1006 simon", b"switchtocamera z2highpriestcam",
                b"moveto z2highpriestsimcam -2065 3933 520"]
        end = 0
        for cue in cues:
            end = new.index(cue, end)+len(cue)

    def test_localized_lines_and_following_procedures(self):
        self.check_archive(sample())

    @unittest.skipUnless(_FOREST.is_file(), "Local forest script required")
    def test_installed_high_priest_welcome(self):
        self.check_archive(_FOREST.read_bytes())

    def test_unknown_edits_cannot_reorder_a_different_voice(self):
        cue = b"1004 simon".translate(temple_timing._CODE)
        changed = sample().replace(cue, b"x"+cue[1:])
        for archive in (b"", sample()[:170], changed):
            with self.assertRaises(ValueError):
                temple_timing.welcome(archive)
