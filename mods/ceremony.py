"""Edit the pyramid ceremony on its own 30 Hz timeline."""
import math
import struct


_CODE = bytes(255 - v if v > 32 else v for v in range(256))
# Separate angles within Camera09's orbit. Keep the lift, glide and fall.
ENTRY = ((800, 942), (1044, 1214), (1426, 1550))


def pace(script):
    """Cut only the second procedure, preserving speech and directory offsets.

    Identify commands on a decoded copy. Keep the raw localized bytes for
    every retained line, including characters outside the ASCII alphabet.
    """
    field = 4 + 2 * 54
    if len(script) < 220 or script[field+4:field+26].lower() != b"opensequencepart2.txt\0":
        raise ValueError("Unexpected ceremony directory")
    start = struct.unpack_from("<I", script, field)[0]
    lines = script[start:].split(b"\n")
    cues = [line.translate(_CODE).split(b"//", 1)[0].strip().lower() for line in lines]

    def find(cue, following=0):
        if cues.count(cue) != 1:
            raise ValueError(f"Unexpected ceremony cue {cue!r}")
        index = cues.index(cue)
        if index + following >= len(cues):
            raise ValueError(f"Truncated ceremony after {cue!r}")
        return index

    def put(index, *commands):
        lines[index] = ("\r\n".join(commands) + "\r").encode("ascii").translate(_CODE)

    # Keep a short overhead hold before the original tilt up to the altar.
    i = find(b"animate opening 553 760", 1)
    if cues[i+1] != b"waitframes 207":
        raise ValueError("Unexpected overhead shot")
    put(i, "Animate OPENING 606 760")
    put(i+1, "WaitFrames 154")

    i = find(b"animate opening 800 1550", 1)
    if cues[i+1] != b"waitframes 750":
        raise ValueError("Unexpected chamber entry")
    put(i, *(f"Animate OPENING {a} {b}\r\nWaitFrames {b-a}" for a,b in ENTRY))
    lines[i+1] = None

    # The second invocation plays the very same recording. The German
    # track instead has an extra pause for its longer first line. Keep it.
    i = find(b"animate opening 2140 2500", 15)
    if (cues[i+5] != b"waitframes 150" or cues[i+7] != b"ifgerman waitframes 50"
            or cues[i+10] != b"waitframes 150" or cues[i+15] != b"waitframes 60"):
        raise ValueError("Unexpected chant timing")
    for language, first, repeat in ((b"ifenglish", 1, 6), (b"iffrench", 3, 8), (b"ifitalian", 4, 9)):
        a, b = cues[i+first].split(), cues[i+repeat].split()
        if a[:2] != [language, b"messagenowait"] or a[:2] != b[:2] or a[-4:] != b[-4:]:
            raise ValueError("Unexpected chant recording")
        lines[i+repeat] = None
    lines[i+10] = None
    put(i, "Animate OPENING 2140 2350")

    # The particle path ends at frame 2820. Cut after it disappears,
    # before the long hold on the motionless second priest.
    i = find(b"animate opening 2682 2945")
    if cues[i+1:i+5] != [b"waitframes 63", b"playsfx 662 0 0", b"waitframes 200",
                         b"detach open_newsuperspray01"]:
        raise ValueError("Unexpected soul effect")
    put(i, "Animate OPENING 2682 2844")
    put(i+3, "WaitFrames 99")

    # Keep two 38-frame electrical cycles, the 20-frame trailing hold and
    # the complete teardown of both the soul and the looping sparks.
    i = find(b"animate opening 3136 3346", 1)
    if cues[i+1] != b"animate opening_sparks loop 3136 3174":
        raise ValueError("Unexpected lightning loop")
    end = find(b"detach open_soulgreen", 3)
    elapsed = 0
    for j in range(i+2, end):
        cue = cues[j]
        if elapsed >= 76:
            lines[j] = None
        if cue.startswith(b"waitframes "):
            duration = int(cue.split()[1])
            if elapsed < 76 < elapsed + duration:
                put(j, f"WaitFrames {76-elapsed}")
            elapsed += duration
        elif cue not in (b"playsfx 446 0 0", b"textbaroff", b'messagenowait " " 1685 simon 1 1'):
            raise ValueError("Unexpected lightning effect")
    if elapsed != 190 or cues[end+3] != b"waitframes 20":
        raise ValueError("Unexpected lightning timing")
    put(i, "Animate OPENING 3136 3232")

    # The last directory entry is an end offset. Leave it and all other
    # procedures untouched, padding this one with short blank lines.
    body = b"\n".join(line for line in lines if line is not None)
    pad = len(script) - start - len(body)
    if pad < 0:
        raise ValueError("Ceremony no longer fits its script")
    return script[:start] + body + (b" " * 62 + b"\r\n") * (pad // 64) + b" " * (pad % 64)


def frame(source, aspect):
    """Reframe three cameras in the verified opening.nif before smoothing."""
    priest, response, soul = 0x7a18f, 0x5196d7, 0x6f6685
    for node, name in ((priest, b"Camera04"), (response, b"Camera11"), (soul, b"Camera12")):
        if source[node+8:node+16] != name:
            raise ValueError("Unexpected ceremony cameras")
    model = bytearray(source)
    # Camera04 looks along +Y. Move beyond the two foreground faces
    # and raise the lens for the priest's headdress. Keep both hands in
    # frame at 4:3. Both constant position keys must match the rest pose.
    position = (1590., 9172., 2625.) if aspect > 4/3 else (1590., 9158., 2619.)
    for offset in (21, 362, 426):
        struct.pack_into("<3f", model, priest + offset, *position)

    # Show both priests as the second one joins in. The wider field
    # would otherwise show just half the high priest's face on the left.
    if aspect > 4/3:
        angle = math.radians(57)
        c, s = math.cos(angle), math.sin(angle)
        back = max(0., 270 * (2.1 / aspect - 1))
        struct.pack_into("<12f", model, response+21, 1539.-back*c, 9074.-back*s, 2591.,
                         s, 0., -c, -c, 0., -s, 0., 1., 0.)

    # Camera12 is a fixed NiNode. Look down at the spiral from above
    # the opening, with the mouth of the jar in the upper left.
    angle = math.radians(10)
    c, s = math.cos(angle), math.sin(angle)
    struct.pack_into("<12f", model, soul+21, 1554., 9124., 2695.,
                     1., 0., 0., 0., c, -s, 0., s, c)
    return bytes(model)
