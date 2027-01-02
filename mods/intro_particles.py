"""Depth-correct transparent effects for the two opening cinematics."""
import struct

from camera_tracks import integer, records


# SuperSpray06, 07 and 08 share ten billboard geometries, one for each
# phase of the spiral around Simon. Use object IDs to survive HD repacking.
SPIRAL = (0x00ea7f30, 0x00ed6450, 0x00845300, 0x00852a30, 0x00f6de20,
          0x01182230, 0x010a33b0, 0x00d20a50, 0x00874e80, 0x00dbe8b0)
RAIN = 0x01f5e300
DEPTH = 0x53445031
END = b"\x0b\0\0\0End Of File"


def apply(source, model):
    """Keep depth tests against solid scenery, without writing a sprite's
    transparent corners to the depth buffer ahead of fire or tinted glass.
    """
    if model == "openpart1part2.nif":
        kind, targets, name = b"NiTriShape", SPIRAL, b""
    elif model == "opening.nif":
        kind, targets, name = b"Ni3dsParticleSystem", (RAIN,), b"Spray"
    else:
        return source
    if not source.endswith(END):
        raise ValueError("Incomplete opening model")
    counts = {}
    for pos in records(source, kind):
        obj = integer(source, pos)
        if obj not in targets:
            continue
        # NiAVObject property list follows the name, transform and velocity.
        count = pos + 77 + len(name)
        if (obj in counts or count + 20 > len(source) or integer(source, pos+4) != len(name)
                or source[pos+8:pos+8+len(name)] != name
                or integer(source, count) != 4):
            raise ValueError("Unexpected particle material")
        counts[obj] = count
    if len(counts) != len(targets):
        raise ValueError("Unexpected particle count")

    # NetImmerse 2.3 links objects by ID. One new property is enough for
    # all the affected materials. The scene's shared Z state stays intact.
    depth = struct.pack("<I17sI9xBB", 17, b"NiZBufferProperty", DEPTH, 1, 0)
    view = memoryview(source)
    parts = []
    last = 0
    for pos in counts.values():
        parts.extend((view[last:pos], struct.pack("<II", 5, DEPTH)))
        last = pos+4
    parts.extend((view[last:-len(END)], depth, END))
    return b"".join(parts)
