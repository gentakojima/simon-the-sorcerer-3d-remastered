"""Activate Sordid's eyes and restore the shared laugh in the tower.

The suit gets its textures from another model via CopyTextures. Keep
that shared helmet intact and animate three independent NetImmerse
planes in the stationary shot. The game removes them before the camera
dollies out. The script clock drives the effect, including on a skip.
"""
import math
import struct
from functools import lru_cache
from pathlib import Path

_END = b"\x0b\0\0\0End Of File"
_ROOT = b"\x12\0\0\0Ni3dsAnimationNode\xe0\x7e\xd8\0\x0a\0\0\0Scene_Root"
# The existing seven children include the wake camera at index 1.
_CHILDREN = (0xdb2270, 0x894e00, 0x8c3930, 0x8de2c0, 0xd6a140, 0xd65f30, 0x851440)
_SHADE, _FLASH, _GLOW = 0x7d210000, 0x7d220000, 0x7d230000


def _p(fmt, *items):
    return struct.pack("<" + fmt, *items)


def _record(kind, key, payload):
    return _p("I", len(kind)) + kind + _p("I", key) + payload


def _av(name, position):
    # NiAVObject with identity rotation, unit scale and no velocity.
    return (_p("I", len(name)) + name + bytes(5)
            + _p("13f", *position, 1,0,0, 0,1,0, 0,0,1, 1) + bytes(12))


@lru_cache(maxsize=3)
def _rays(key):
    """RGBA falloffs for the closed sockets, the flare and the lit irises."""
    pixels = bytearray()
    for j in range(128):
        y = 2*j - 127
        for i in range(512):
            x = 2*i - 511
            side = 1 if x > 0 else -1
            u, v = x - side*171, y - side*3
            if key == _FLASH:
                glow = math.exp(-((u/45)**2 + (v/44)**2))
                # Join the two reflections along the line through both pupils.
                seam = y - x*3/171
                slit = math.exp(-((u/188)**2 + (seam/3.3)**2))
                slit *= min(1., (511-abs(x))/85)
                spike = math.exp(-((u/2.5)**2 + (v/48)**2))
                core = math.exp(-((u/13)**2 + (v/13)**2))
                power = min(1., .86*glow+slit+.77*spike+core)
                heat = min(1.,core*1.6+.64*slit+.42*spike)
                pixels += bytes((255, int(145+heat*110), int(20+heat*235), int(255*power)))
            else:
                along = .76*u - .65*v*side
                across = .65*u*side + .76*v
                if key == _SHADE:
                    d = (along/115)**2 + (across/30)**2
                    pixels += bytes((2,2,8, int(251*min(1., max(0.,2.-d*2.)))))
                else:
                    d = (along/79)**2 + (across/13)**2
                    light = max(0., 1.-d)*(.92-.68*math.exp(-(along/11)**2))
                    pixels += bytes((255,211,12,int(light*231)))
    return bytes(pixels)


def _plane(key, name, depth):
    flash = key != _SHADE
    # At the head of the shot the lens faces +X with +Z up and -Y right.
    # The 1080-unit reference height is constant for all aspect ratios.
    unit = depth*.8208/1080
    position = (-63.0531+depth, 70.2762-123*unit, 3545.545-139*unit)
    w, h = 512*unit, 128*unit
    node = _av(name, position) + _p("5IB3I", 0,2,0,2,0, 1,1,key+1,0)
    # A two-triangle quad. NiTriShape stores explicit positions, normals,
    # bounds, UVW, triangle planes and indices. Array IDs must be nonzero.
    mesh = _av(b"", (0,0,0))
    mesh += _p("6I", 5, key+2, key+3, key+4, key+5, key+6)
    mesh += _p("IIHI", 2,0,4,key+10)
    mesh += _p("12f", 0,w,-h, 0,-w,-h, 0,-w,h, 0,w,h)
    mesh += _p("I",key+11) + _p("3f",-1,0,0)*4
    mesh += _p("4fHHI",0,0,0,math.hypot(w,h),2,1,key+12)
    mesh += _p("12f",0,1,1, 1,1,1, 1,0,1, 0,0,1)
    mesh += _p("II",0,key+13) + _p("4f",-1,0,0,0)*2
    mesh += _p("6H",0,1,2,2,3,0)
    material = _p("I",len(name))+name+bytes(5)
    material += _p("14f", 1,1,1, 1,1,1, 0,0,0, 1,1,1, .25, 0 if flash else 1)
    # Darken with src-alpha/inv-src-alpha. Add light with src-alpha/one.
    # Test against the scene depth but never write it from transparent texels.
    return b"".join((
        _record(b"NiNode", key,node),
        _record(b"NiTriShape", key+1, mesh),
        _record(b"NiTextureModeProperty",key+2,bytes(9)+_p("3I",3,2,3)),
        _record(b"NiTextureProperty",key+3,bytes(13)+_p("II",1,key+7)),
        _record(b"NiAlphaProperty",key+4,bytes(9)+_p("BII",1,6,0 if flash else 7)),
        _record(b"NiMaterialProperty",key+5,material),
        _record(b"NiZBufferProperty",key+6,bytes(9)+_p("BB",1,0)),
        _record(b"NiImage",key+7,bytes(9)+_p("II",key+8,7)),
        _record(b"NiRawImageData",key+8,_p("5I",0,0,512,128,2)+_rays(key)),
    ))


def model(data):
    """Add the planes after any camera resampling or texture replacement."""
    if data.count(_ROOT) != 1 or not data.endswith(_END):
        raise ValueError("Unexpected awakening model")
    offset = data.index(_ROOT) + len(_ROOT) + 90
    old = _p("8I", len(_CHILDREN), *_CHILDREN)
    if not data.startswith(old, offset):
        raise ValueError("Unexpected awakening scene children")
    children = _p("11I", 10, *_CHILDREN, _SHADE, _FLASH, _GLOW)
    return b"".join((
        data[:offset], children, data[offset+len(old):-len(_END)],
        _plane(_SHADE, b"Dim", 12), _plane(_FLASH, b"Ray", 10),
        _plane(_GLOW, b"Lit", 11), _END,
    ))


# Keep the original three seconds (90 script frames). Runt's question
# starts half a second before the cut and ends before the pulse.
_CUE = b"""waitframes 72
animatealphas open3_Dim 1 0 0.1
animatealphas open3_Ray 0 1 0.1
animatealphas open3_Lit 0 1 0.1
waitframes 4
animatealphas open3_Ray 1 0 0.3
waitframes 6
animatealphas open3_Lit 1 0 0.25
waitframes 8
detach open3_Dim
detach open3_Ray
detach open3_Lit
"""
_SIM = bytes(255-i if i > 32 else i for i in range(256))


def script(data):
    """Reuse the sound cue comments' space and preserve procedure offsets."""
    start = b"switchtocamera open2_introcam2\r\n".translate(_SIM)
    hold = b"waittime 3\r\nanimate openpart1part3 0 185".translate(_SIM)
    if data.count(start) != 1 or data.count(hold) != 1:
        raise ValueError("Unexpected awakening cues")
    a = data.index(start)
    b = data.index(hold, a)
    end = b + len(b"waittime 3\r\n")
    lines = data[a:b].split(b"\r\n")
    for i, line in enumerate(lines):
        if line.translate(_SIM).lower().startswith((b"playsfx ", b"loopsfx ", b"stopsfx ")):
            lines[i] = line.partition(b"//".translate(_SIM))[0].rstrip(b" \t")
    new = b"\r\n".join(lines) + _CUE.replace(b"\n", b"\r\n").translate(_SIM)
    if len(new) > end-a:
        raise ValueError("Not enough space for wake-up cue")
    return data[:a] + new.ljust(end-a) + data[end:]


def laughter(data, game, files):
    """Keep Runt's take playing across Sordid's second speech cue."""
    start = b"animate openpart1part3 560 620\r\n".translate(_SIM)
    cut = b"switchtocamera open3_SCARECAM\r\n".translate(_SIM)
    if data.count(start) != 1 or data.count(cut) != 1:
        return data
    a = data.index(start) + len(start)
    b = data.index(cut)
    lines = data[a:b].split(b"\r\n")
    cues = [line.translate(_SIM).lower() for line in lines]
    runt = b'" 1302 open2_runtbod27 0 3'
    if (len(cues) != 11 or not cues[0].startswith(b'messagenowait "')
            or not cues[0].endswith(runt)
            or cues[1:5] != [b"waitframes 80", b"animate openpart1part3 620 660",
                             b"playsfx 0904 0 0", b"animatetexture open2_runtbod27 loop 0 3"]
            or not cues[5].startswith(b'messagenowait "')
            or not cues[5].endswith(b'" 1301 open3_sorsordybod01 0 0')
            or cues[6:] != [b"waitframes 30", b"waitframes 10",
                            b"animate openpart1part3 660 720", b"waitframes 40", b""]):
        return data

    # Never substitute a different recording for a localized voice.
    voice, effect = game/"Voice/Intro/X1302.mp3", game/"SFX/X0904.mp3"
    if (not voice.is_file() or not effect.is_file() or not voice.stat().st_size
            or voice.read_bytes() != effect.read_bytes()):
        return data

    # MessageNoWait interrupts the previous voice. Start 0904 once on the
    # effects channel and time Runt's caption and lips with silent speech.
    # Nine 313 ms clips cover the 80 frames until Sordid takes over.
    quiet = Path(__file__).parent/"recursos/carga-capitulo/silence.mp3"
    files["Voice/Intro/X9998.mp3"] = quiet.read_bytes() * 9
    caption, wait80, turn, play, _, reply, _, _, recoil, wait40, _ = lines
    caption = caption[:-len(runt)] + runt.replace(b"1302", b"9998").translate(_SIM)

    # The original AnimateTexture lacks a rate and consumes MessageNoWait
    # as its last argument. Start the remaining mouth cycle after the speaker
    # switch resets Runt's face. Frame 4 returns to his resting expression.
    # Combining the 30 + 10 frame waits leaves room to stop 0904 on a skip.
    new = b"\r\n".join((
        play, caption, wait80, turn, reply,
        b"animatetexture open2_runtbod27 0 4 3".translate(_SIM),
        wait40, recoil, wait40, b"stopsfx 0904".translate(_SIM), b"",
    ))
    return data[:a] + new.ljust(b-a) + data[b:]
