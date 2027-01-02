"""Verify the intro's local depth state without requiring any original assets."""
import struct
import unittest

import intro_particles as fx


def emitter(kind, obj, name, properties):
    # NiAVObject with a name, transform, velocity and four material links.
    return (struct.pack("<I", len(kind)) + kind + struct.pack("<II", obj, len(name))
            + name + bytes(69) + struct.pack("<I", len(properties))
            + struct.pack(f"<{len(properties)}I", *properties))


class IntroParticles(unittest.TestCase):
    def test_only_the_shared_spiral_and_rain_get_read_only_depth(self):
        state = struct.pack("<I17sI9xBB", 17, b"NiZBufferProperty", fx.DEPTH, 1, 0)
        original = (11, 12, 13, 14)
        other = emitter(b"NiTriShape", 123, b"", original)
        for model, kind, ids, name in (
                ("openpart1part2.nif", b"NiTriShape", fx.SPIRAL, b""),
                ("opening.nif", b"Ni3dsParticleSystem", (fx.RAIN,), b"Spray")):
            with self.subTest(model=model):
                def scene(props):
                    return other + b"".join(emitter(kind, obj, name, props) for obj in reversed(ids))
                source = scene(original) + fx.END
                result = fx.apply(source, model)
                self.assertEqual(result, scene((fx.DEPTH, *original)) + state + fx.END)
                self.assertIs(fx.apply(source, "opening_sparks.nif"), source)
                for bad in (result, source[:-1], other + fx.END, scene(original[:3]) + fx.END):
                    with self.assertRaises(ValueError):
                        fx.apply(bad, model)
