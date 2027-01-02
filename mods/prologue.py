"""The opening recap, Sordid's tower and the ceremony on the pyramid."""
import hashlib
import math
import struct
import zlib

import camera_tracks
import ceremony
import intro_particles
import model_images
import sordid_wake
from localization import LANGUAGES, chamber_wall
from surfaces import surfaces

# Each entry maps one packed texture to the matching NiRawImageData records
# in the original file. Tuples within a strip are copies of one expression.
# The same material often occurs several times in a NiFlipTextures cycle.
CRAWL = "openpart1part1a.nif"
PICTURE = "openpart1part1b.nif"
TOWER = "openpart1part2.nif"
AWAKENING = "openpart1part3.nif"
TEMPLE = "opening.nif"

# Fingerprint everything except the localized pixel payloads. This also
# fixes the offsets of the transforms, materials and animation keys.
LAYOUT = {
    CRAWL: "146f5cb1aa0fa400113de2b1672b34ca62708a6fd7b75f0e3ed1f1032334aefa",
    PICTURE: "9ead92993ca320c9401a668fb1e1549bee7e741d1be7b4571ec218f9e05f8d77",
    TOWER: "42aa8db05ad72786e73dec141e8e1685ab6e00dba165736de2e255bb8db52f0a",
    AWAKENING: "ac793b78d97598c0316889751214873aadeeaff79479c33594b5254687ede000",
    TEMPLE: "1c9c503581b47870322c1a62fe56a5d868c308e7b19db485cc2c404f7daed37e",
}

PORTRAIT = (
    ("prologue/Portrait", 2048, 2048, (1,)),
    ("prologue/Frame", 256, 256, (0,)),
)
WORKSHOP = (
    ("prologue/Pennant", 512, 1024, (104,)),
    ("prologue/Drapery", 1024, 1024, (87,)),
    ("prologue/Gilt", 512, 512, (0, 12, 25, 28, 75)),
    ("prologue/Wax", 256, 256, (19, 45, 49)),
    ("prologue/Taper", 256, 512, (77,)),
    ("prologue/Tower", 512, 512, (80, 30, 83)),
    ("prologue/Rim", 512, 256, (76,)),
    ("prologue/Cupboard", 512, 512, (92, 101, 107, 110)),
    ("prologue/Workshop", 256, 512, (33, 60, 44, 5)),
    ("prologue/Rigging", 256, 512, (108, 79, 89, 42)),
    ("prologue/Steel", 256, 256, (16, 17, 34, 90, 84, 4)),
    ("prologue/SordidShell", 1024, 1024, (63,)),
    ("prologue/SordidPlate", 512, 512, (61, 40)),
    ("prologue/RuntFace", 1024, 512, ((32, 36, 43, 52, 53, 59, 71), 66, 105, 91,
                                     68, 27, (7, 65), (31, 50), 95, 103)),
    ("prologue/RuntCoat", 256, 512, (21, 24, 51)),
    ("prologue/RuntSleeve", 256, 256, (10, 74)),
    ("prologue/RuntDetails", 256, 256, (56, 11, 48, 67)),
    ("prologue/Apprentice", 256, 256, (1, 14, 23, 70, 72, 112, 2, 96, 97)),
)
RAFTERS = (
    ("prologue/Rigging", 256, 512, (0, 2, None, None)),
    ("prologue/Steel", 256, 256, (None, None, None, 1, None, None)),
)
CEREMONY = (
    ("prologue/Priest", 512, 256, ((25, 163), 103, 200, 136, 76, (0, 297), 244,
                                 (164, 263), 186)),
    ("prologue/Adept", 512, 256, ((64, 69), (253, 291), 51, (67, 169), 30)),
    ("prologue/Sage", 512, 256, ((123, 138, 283), (193, 308), 147, 55, 289, 6)),
    ("prologue/Companion", 512, 256, ((261, 273, 295), (148, 207), 94, 112,
                                     (205, 303), 130, 128, 241)),
    ("prologue/Vests", 256, 512, (258, 222, 238)),
    ("prologue/Hat", 256, 256, (87, 218)),
    ("prologue/PriestTrim", 256, 256, (114, 181, 125, 203, 299, 171)),
    ("prologue/SageDress", 256, 256, (85, 84, 252, 50, 211, 124)),
    ("prologue/SageSleeves", 256, 512, (96, 113, 70, 314)),
    ("prologue/SageGear", 256, 256, (117, 178, 190, 144)),
    ("prologue/Adventurer", 256, 256, (20, 268, 236, 281)),
    ("prologue/AdventurerDetails", 256, 512, (12, 213, 251, 304)),
    ("prologue/Bracers", 256, 512, (37, 212, 36, 104)),
    ("prologue/Gear", 256, 256, (168, 301, 111, 86, 184, 106, 27, 216, 274)),
    ("prologue/TempleTrim", 256, 512, (53, 81, 237)),
    ("prologue/Hatch", 1024, 1024, (151,)),
    ("prologue/Apprentice", 256, 256, (250, (29, 172), 82, 223, 31, 32, None, 227, None)),
    ("summit/PyramidFace", 1024, 1024, (176,)),
    ("summit/PyramidLedges", 1024, 512, (152, None)),
    ("summit/SummitPaving", 1024, 1024, (109,)),
    ("summit/BellCarving", 512, 512, (286, 293)),
    ("RavineLedge", 512, 1024, (294,)),
    ("summit/SummitBell", 512, 512, (229,)),
    ("summit/SummitLanding", 1024, 1024, (194,)),
    ("summit/SummitTimber", 256, 512, (None, 49)),
    ("summit/RingerDetails", 256, 128, (80, 220, 22, 7)),
    ("summit/RingerTrim", 256, 256, (157, 310, 266, None)),
    ("trader/Fabric", 256, 256, (179, 185, 101, 255, 77, 35)),
    ("trader/Hands", 128, 128, (239, 259, 264, 309, 288, 242)),
    ("trader/Profile", 256, 128, (4, 140, 292)),
    ("trader/Robe", 256, 512, (199, 215, 285)),
    ("TreeBand", 512, 256, (59,)),
    ("TreePost", 512, 512, (45, 115)),
    ("PyramidRail", 1024, 256, (107,)),
    ("TreeStair", 1024, 512, (307,)),
    ("JambTrim", 512, 1024, (60,)),
    ("Jamb", 512, 1024, (192,)),
    ("Sandstone", 512, 1024, (95,)),
    ("Lintel", 1024, 512, (162,)),
    ("RoomWall", 1024, 1024, (139,)),
    ("AltarMask", 1024, 1024, (3,)),
)

# The cinematic has its own four stair meshes. Use the same tread spacing
# and inner texture region as the playable pyramid in mod 095.
STAIRS = {
    0x01e9fd70: (327, 38, "916b80c315d60ad1bd4d69289b8014421ac502e277091133e1f99d60a0627e5f"),
    0x0162e5c0: (327, 26, "2abb3069127c7d5d8036d87c748c49039506b067497ebd1d76dc2d8839d4003a"),
    0x00925a00: (327, 26, "5597a9eb3fea8eca5b969a17d4ea5e73cd9d326e32ee08d3814c9340d567d406"),
    0x008fdf30: (327, 15, "c0d54e2134d4f3ac2198add4b36ed8ec90d46f6234e8d7c3eb9403276680a09c"),
}


def temple_steps(source):
    data = bytearray(source)
    for start, (count,) in surfaces(source, STAIRS, "ceremony stair"):
        for i in range(4):
            pos = start + 227 + 12*i
            u, v = struct.unpack_from("<ff", source, pos)
            struct.pack_into("<ff", data, pos, .075 if u < .5 else .925,
                             0 if v < 0 else count / 4)
    return bytes(data)

# Original frame order from stickflame1 and flameside05. The flyby and
# later areas store the same sequences in a different order on disk.
CANDLES = tuple((32, 32, sha, "prologue/Flicker", 128, 128, i) for i, sha in enumerate((
    "81017d675f80eee2bb7d21640a77d3a4f083e050ebc3dad7b987e8ca0931b7ae",
    "1cd5ae76f590af7f7e0cb7ba2554289c50a05ea794f61042bcf25aca8152d9e8",
    "e946801ae92f8e953ec01670afa171d4a8a151dc5f4c5b85630aa33756bb01ac",
    "6e1783b382022defeb02bb6bd60cc94c040bbfc626f0ae6ec4082f9c96e0839b",
    "7b135c85d491c55b1764cc31b8046fe745e6aed561da3e6986e70b41a92edb9d",
    "20707b8846eb6d067a274f1abfcbfc24d1985fee4c40be9ea8eed7ad5faf128a",
    "dd35625cfcb1fef9b6d87da3cc47f867633dbe90cbb827bbe3ac4d7f6dd91e9f",
    "21573b12148506147b76b473040c887da43d167f16121baaafde700a32d7b631",
    "fa0576a5ea5ce3147a333266b12188a83bd2d8e5aa08c15d55b728c3a5e8d416",
    "de9e0bd0038e4aa1451ff7948dd1e0c41a2ec03dd877d77eeb5803a84ee6d5f2",
    "ea7d0870648813480dad80fa63b03d19dcfa50881749b03f8ad742bb70ba30d9",
)))

FIRE = tuple((128, 64, sha, "prologue/Bonfire", 512, 256, i) for i, sha in enumerate((
    "3a24a4c264c6f34a8f951bcd2f93ee4777fc15058f66c119990f0a9a042b264e",
    "e826d881a339ca75a77140ed8807944e43a999a5e3f59c59d716fd89641a07ba",
    "ba2afe48ddc8e0eb7b3ce0547d0ae1f2a661ff22b2b007292ed3d37b5ff67f34",
    "30d0ab46be1ccb6ae6fb09d589254288872535e8974718ac82abad8b13a62939",
    "2c242685f406a1f15054af4039e8e91018b9ab4f53a6282b221919b845b2e062",
    "e0e543118286f85c8c4d8ce6d49b514e12df23740be05dff86ea1f37ec21b8a6",
    "53cf8a4754ca2bfeb9520e45ab52fb5b0504d656e5af07cb823bbe2a883a7778",
    "1fe30c714af2dbb6e3b36deaadb6f12c33eca2c8fcb9f67e1b5739389c3cd383",
    "640fc958d0a2ab67369e0011c14c05dcc1ba37b68709511c350036f6c74b9ff4",
    "e0dd1ba1852a1ef1edda4e7268e939c99413c4d6390084a873d2e4405b5e0506",
    "65cf0c26105188701747512e823c63abdcde4a9480626424b06b2f7b2b6c21fd",
)))

# Models that carry a complete copy of either loop outside the cinematics.
SHARED_FIRES = (
    ("Data/Z1Temple", "flames.NIF", "candleHD.nif", CANDLES),
    ("Data/Z3Carnival", "carnival.nif", "carnivalHD.nif", CANDLES),
    ("Data/Z3Carnival", "flames.NIF", "fireHD.nif", FIRE),
    ("Data/Z3City", "city.NIF", "cityHD.nif", CANDLES),
    ("Data/Z9Nexus", "fade_city.NIF", "fadeHD.nif", CANDLES),
    ("Data/Zone7Fortress", "newcamp.NIF", "campHD.nif", CANDLES),
)


def recap_pixels(root, lang, kind):
    """Expand only the active language, with yellow RGB under transparent edges."""
    if lang not in LANGUAGES or kind != 2:
        raise ValueError("Unexpected recap format")
    packed = (root / f"prologue/Recap.{lang}.a8z").read_bytes()
    size = 4*1024*1024
    reader = zlib.decompressobj()
    try:
        alpha = reader.decompress(packed, size+1)
    except zlib.error as exc:
        raise ValueError("Invalid recap data") from exc
    if len(alpha) != size or not reader.eof or reader.unused_data:
        raise ValueError("Invalid recap size")
    pixels = bytearray(b"\xff\xe2\x24\0")*size
    pixels[3::4] = alpha
    return pixels


def recap_planes(lang):
    # The Steam translations can use the default slot. Original French
    # and Italian scripts can also set TextureIndex to 1 or 2 respectively.
    slots = [(1, 0, 11, 6)]
    if lang == "fr":
        slots.append((2, 4, 5, 7))
    if lang == "it":
        slots.append((10, 3, 8, 9))
    return ((f"prologue/Recap.{lang}", 1024, 1024, tuple(zip(*slots))),)


# NiNode, NiTriShape, NiMaterialProperty and the new local Z.
PLANES = ((0x28087e, 0x1c0385, 0x302b17, 8.546),
          (0x0c01cf, 0x2c09c4, 0x0c014a, 4.42),
          (0x30308d, 0x302d89, 0x2c0964, -1.05),
          (0x28062c, 0x2806ce, 0x302f2d, -6.76))


def fit_crawl(source, aspect):
    """Space the four cards on a single receding plane without overlap."""
    data = bytearray(source)
    for i, (node, mesh, material, z) in enumerate(PLANES):
        # Local Y is depth. INTRO4 has its own mesh translation of -5.6.
        struct.pack_into("<3f", data, node+19, 0, 0 if i == 3 else 5.6, z)
        # Even the transparent margin under the title can write depth and
        # flicker over the first line. Trim the vertices and UVs together.
        if i == 0:
            for j in (0,1):
                struct.pack_into("<f", data, mesh+128+12*j, -1.15)
                struct.pack_into("<f", data, mesh+252+12*j, .705)
        width = 3.34 if i else 2.8
        for j, x in enumerate((-width, width, width, -width)):
            struct.pack_into("<f", data, mesh+124+12*j, x)
        bottom,top = (struct.unpack_from("<f",data,mesh+offset)[0] for offset in (128,152))
        struct.pack_into("<f", data, mesh+228, (top+bottom)/2)
        struct.pack_into("<f", data, mesh+236, math.hypot(width,(top-bottom)/2))
        struct.pack_into("<3f", data, material+62, .83, .83, .83)

    # The tighter lens would leave the sky empty for four extra seconds.
    # Move the start along the same linear spline. Retain the last position,
    # key times, fades and the camera's cue to reveal the frame.
    lead = min(.10, .20*(1 - (4/3)/aspect))
    if lead <= 0:
        return bytes(data)
    node = 0x2c0bba  # INTROTEXTALL
    for axis in (0, 8):  # X and Z in the two Ni3dsAnimationNode position keys.
        first = struct.unpack_from("<f", source, node+182+axis)[0]
        last = struct.unpack_from("<f", source, node+246+axis)[0]
        start = first + lead*(last-first)
        for offset in (25, 182):  # Initial transform and first key.
            struct.pack_into("<f", data, node+offset+axis, start)
        for offset in (206, 258):  # Outgoing and incoming tangent.
            struct.pack_into("<f", data, node+offset+axis, last-start)
    return bytes(data)


def portrait_motion(track, pos, rot):
    """Steer around the tall left candle during the portrait pullback.

    Only used with the checked opening model. Its 30 Hz scene clock starts
    430 frames after the text begins. The wick is near (302, 184, 3486).
    Moving towards the altar's centre leaves room for the brass tray too.
    """
    if track.name != b"introcam1":
        return pos,rot

    def ease(t):
        t = min(1.,max(0.,t))
        return t*t*t*(10 + t*(6*t-15))

    # Ease in and out with zero velocity and acceleration at both joins.
    # Keep the full offset while the lens passes the rim of the candle.
    path = []
    for t,p in pos:
        frame = t*30
        slide = ease((frame-1180)/96)*ease((1390-frame)/99)
        path.append((t,tuple(x+slide*d for x,d in zip(p,(-10.,-26.,-6.)))))

    # The camera reverses its tilt over just 37 frames. Blend nearby
    # orientations through that turn, fading back to the unmodified
    # shot before the final view. sample() has aligned quaternion signs.
    turns = []
    for t,q in rot:
        frame = t*30
        amount = ease((frame-1170)/50)*ease((1390-frame)/50)
        if not amount:
            turns.append((t,q))
            continue
        nearby = [(math.exp(-.5*((s-t)/.4)**2),v) for s,v in rot if abs(s-t)<=1.2]
        avg = camera_tracks.unit(tuple(sum(w*v[i] for w,v in nearby) for i in range(4)))
        turns.append((t,camera_tracks.slerp(q,avg,amount)))
    return path,turns


def scene(source, model, groups, pixels, aspect=4/3, clips=None, *, edit=False):
    frames = list(model_images.images(source))
    signature = hashlib.sha256()
    data = memoryview(source)
    last = 0
    for ordinal, image in enumerate(frames):
        if model != CRAWL and not (model == TEMPLE and ordinal in (139,176,278)):
            continue
        signature.update(data[last:image.start+12])
        last = image.end
    signature.update(data[last:])
    if signature.hexdigest() != LAYOUT[model]:
        raise ValueError(f"Unrecognized opening model {model}")
    if groups and model == CRAWL:
        source = fit_crawl(source, aspect)
    elif groups and model == TEMPLE:
        source = temple_steps(source)
    if edit and model == TEMPLE:
        source = ceremony.frame(source, aspect)
    if clips and model != CRAWL:
        refine = portrait_motion if model == PICTURE and aspect > 4/3 else None
        source = camera_tracks.smooth(source, clips, refine=refine)
        # Track length changes. Image ordinals and object IDs stay fixed.
        frames = list(model_images.images(source))
    ranges = {}
    for name,w,h,strip in groups:
        for i,records in enumerate(strip):
            if records is None:
                continue
            for n in (records if isinstance(records,tuple) else (records,)):
                if n in ranges or not 0 <= n < len(frames):
                    raise ValueError(f"Invalid frame assignment in {model}")
                ranges[n] = (frames[n],name,w,h,i,len(strip))
    return model_images.replace(source, (ranges[n] for n in sorted(ranges)), pixels)


def story_files(game, data, config, aspect, sim, pixels, textures):
    """Use one directory for LoadNif and the asynchronous StreamNif loader.
    The latter bypasses the file reader used by normal scenes and saves.
    """
    art, temple, flames = (config.get(key) for key in ("prologue","ceremony","flames"))
    edit = config.get("intro_edit", False)
    old = sim("ChangeDataDirectory Data\\OpeningScene\\")
    new = sim("ChangeDataDirectory Data\\OpeningStory\\")
    if len(old) != len(new) or data.count(old) != 2:
        raise ValueError("Unexpected intro directory")
    folder = game/"Data/OpeningScene"
    target = game/"Data/OpeningStory"
    if folder.is_symlink() or folder.parent.is_symlink() or target.is_symlink():
        raise ValueError("Unexpected link in intro directory")
    groups = {}
    if art:
        groups.update({CRAWL: recap_planes(config["lang"]), PICTURE: PORTRAIT,
                       TOWER: WORKSHOP, AWAKENING: RAFTERS})
    if temple:
        wall = chamber_wall(config["lang"], spanish_revision=config.get("spanish_revision", False))
        groups[TEMPLE] = CEREMONY + ((wall, 1024, 1024, (278,)),)
    files = {}
    clips = None
    for name in ("OpeningScene.sim", CRAWL, PICTURE, TOWER, AWAKENING, TEMPLE,
                 "opening_sparks.nif"):
        path = folder/name
        if path.is_symlink():
            raise ValueError(f"Unexpected link at {path}")
        model = path.read_bytes()
        if name == "OpeningScene.sim":
            if edit:
                model = sordid_wake.script(ceremony.pace(model))
                model = sordid_wake.laughter(model, game, files)
            if config.get("intro_cameras"):
                clips = camera_tracks.shots(model)
                if not clips:
                    raise ValueError("No opening camera cues")
        if (name in groups or (clips and name in (PICTURE,TOWER,AWAKENING,TEMPLE))
                or (edit and name in (TOWER,AWAKENING,TEMPLE))):
            model = scene(model, name, groups.get(name,()), pixels, aspect, clips, edit=edit)
        if flames and name in (TOWER,TEMPLE):
            model = textures(model, CANDLES+FIRE if name == TOWER else CANDLES)
        if edit and name in (TOWER,TEMPLE):
            model = intro_particles.apply(model, name)
        if edit and name == AWAKENING:
            model = sordid_wake.model(model)
        dest = "OpeningStory.sim" if name.endswith(".sim") else name
        files["Data/OpeningStory/"+dest] = model
    target.mkdir(exist_ok=True)
    return data.replace(old,new), files
