"""114. Let the high priest spring forward before Simon reacts."""
import struct


_CODE = bytes(255 - v if v > 32 else v for v in range(256))
_ENTRY = struct.Struct("<I50s")
_PROCEDURE = b"z2sub2highpriestwelcome.txt"


def welcome(source):
    """Re-cut one procedure in a private copy of the active language archive.

    The index stores absolute byte offsets, including one last end marker.
    Localized voice lines stay byte-for-byte intact. Avoid re-encoding
    accented characters when copying them into the new shot.
    """
    count = int.from_bytes(source[:4], "little")
    if not 2 <= count <= (len(source) - 4) // _ENTRY.size:
        raise ValueError("Unexpected forest script directory")
    entries = [_ENTRY.unpack_from(source, 4 + i * _ENTRY.size) for i in range(count)]
    matches = [i for i, (_, name) in enumerate(entries)
               if name.split(b"\0", 1)[0].lower() == _PROCEDURE]
    if len(matches) != 1 or matches[0] + 1 == count:
        raise ValueError("Expected one high priest welcome")
    i = matches[0]
    start, end = entries[i][0], entries[i+1][0]
    if not 4 + count * _ENTRY.size <= start < end <= len(source):
        raise ValueError("Unexpected high priest procedure extent")
    lines = source[start:end].split(b"\n")
    cues = [line.translate(_CODE).split(b"//", 1)[0].strip().lower() for line in lines]
    first = b"animate z2templehighpriest startloop 1 14 50"
    if cues.count(first) != 1:
        raise ValueError("Unexpected high priest entrance")
    a = cues.index(first)
    if (a < 1 or a + 12 >= len(cues) or
            cues[a-1] != b"switchtocamera z2highpriestsimcam" or
            cues[a+1] != b"animate z2simonspecific startloop 130 143 179" or
            not cues[a+2].startswith(b'message "') or not cues[a+2].endswith(b'" 1004 simon 25 28') or
            cues[a+3] != b"textbaroff" or not cues[a+4].startswith(b'messagenowait "') or
            not cues[a+4].endswith(b'" 1005 c3hed01 0 3') or cues[a+5] != b"waitframes 60" or
            cues[a+6] != b"animate z2templehighpriest 51 75" or
            cues[a+12] != b"switchtocamera z2highpriestcam"):
        raise ValueError("Unexpected high priest reaction")

    def command(text):
        return (text + "\r").encode("ascii").translate(_CODE)

    # The priest reaches Simon on frame 14. Show the lunge over Simon's
    # shoulder first, then reverse to see him recoil and shout. Borrow
    # the half second from the following pause, leaving the exit intact.
    # From the normal angle the headdress hides Simon's recoil. Move the
    # reverse shot sideways, restoring its original spot on the next cut.
    lines[a+13:a+13] = [command("MoveTo Z2HIGHPRIESTSIMCAM -2065 3933 520")]
    lines[a-1:a+6] = [
        command("SwitchToCamera Z2HIGHPRIESTCAM"),
        command("Animate Z2SIMONSPECIFIC 130 130"),
        lines[a], lines[a+3], lines[a+4], command("WaitFrames 15"),
        command("MoveTo Z2HIGHPRIESTSIMCAM -1996 4035 440"),
        lines[a-1], lines[a+1], lines[a+2], command("WaitFrames 45"),
    ]
    body = b"\n".join(lines)
    delta = len(body) - (end - start)
    archive = bytearray(source)
    archive[start:end] = body
    for j in range(i + 1, count):
        struct.pack_into("<I", archive, 4 + j * _ENTRY.size, entries[j][0] + delta)
    return bytes(archive)
