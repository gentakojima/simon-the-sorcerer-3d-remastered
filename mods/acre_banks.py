"""Join the Acre Gap banks, the upper forest meadow and the temple paths."""
import hashlib
import re
import struct

from acre_floor import shape
from surfaces import surfaces


# Z2ROCKCLIFF in walking order on each side. Each entry contains the shape
# length, one distance per vertex and the SHA-256 of the original shape.
# Distances follow the base of each bank in the XY plane, in world units.
# Negative entries mark the crest. Project the overhang onto the local
# tangent at each bend so the texture stays upright on sloping faces.
# Both copies of an edge use exactly the same two distances.
BANKS = {
    # West bank, from the end of the lane towards the entrance
    0x08263df0: (282, (748, -657, 0), "98e571c8af508f5315e7197f3851d1ef773354905b76778178849223dbbe31b2"),
    0x082616c0: (340, (-657, 748, 1931, -1714), "26fb0a0999dd19bfe46b3d68b3f2591722d2c105508c600e91b1996e2745b3ef"),
    0x08261df0: (340, (-1714, 1931, 3094, -2964), "633ca125c228b3c6bc015a8f2751a248b8ee1f027f879f77b5d28864e8ef8e4b"),
    0x082622c0: (282, (-2964, 3094, 4532), "f6323b337a01704b43a304508fa9510a8a9664e7db0c16969355511b5fc726ef"),
    # East bank, from the entrance towards the end of the lane
    0x082629e0: (282, (1211, -1214, 0), "f2bdcc2df64afa8473bec256a140a9e956fff7fe8d37a905029f6801daff5260"),
    0x08262ab0: (340, (1913, -2000, -1214, 1211), "ae191b8791b2c1c8f59874be67bd7b994e5781a616f79f43ecbe79f45d1bea8f"),
    0x082636b0: (340, (3696, -3786, -2000, 1913), "6e82ef72c7c6e906749e9a1de5e3fdb646ea43f0ff10ad9f210933fb25a03550"),
    0x08260e40: (282, (-3786, 3696, 4526), "2f20cf7d81e866332b8c165f4085cd227ac952f93d438bfcfae656c0ee410b31"),
}


def align_banks(data: bytes) -> bytes:
    """Keep the grass strip at the foot of both banks and wrap only across."""
    result = bytearray(data)
    for start, (distances,) in surfaces(data, BANKS, "Acre Gap bank"):
        first = start + 144 + 24*len(distances)
        for i, distance in enumerate(distances):
            # One repeat per 255 units. Inset the top and bottom by two
            # texels so filtering cannot carry grass onto the crest.
            u = abs(distance)/255
            v = .002 if distance < 0 else .998
            struct.pack_into("<ff", result, first + 12*i, u, v)
    return bytes(result)


def align_shrub(data: bytes) -> bytes:
    """Close the middle of the seven crossed shrubs in the lower forest."""
    # The same material appears on two flat billboards. Select only the
    # eight-vertex cards, then verify every ID, mesh and normal together.
    texture = struct.pack("<I", 0x083905c0)
    cards = []
    for record in re.finditer(rb"\x0a\0\0\0NiTriShape", data):
        p = record.end()+4
        if data[p+98:p+102] == texture and data[p+114:p+116] == b"\x08\0":
            cards.append(p)
    shapes = b"".join(data[p-4:p+532] for p in cards)
    if hashlib.sha256(shapes).hexdigest() != "4413eb9986e40d621e64d3c708d044812488278f1c1f08de705a7f5fd2a22720":
        raise ValueError("Unrecognized lower forest shrubs")
    result = bytearray(data)
    for start in cards:
        # Local Y flips between the halves. The first vertex of the
        # positive half lies at X=0, the other at the outer edge.
        up = 1 if abs(struct.unpack_from("<f", data, start+120)[0]) < 1 else -1
        # The inner vertices stop 0.300–0.302 units short of the axis.
        # Cross it just enough to tolerate rounding in the node transforms.
        for i in ((0,3,6,7) if up > 0 else (2,3,4,7)):
            struct.pack_into("<f", result, start+120+12*i, -.31*up)
            struct.pack_into("<3f", result, start+220+12*i, 0, up, 0)
    return bytes(result)


def align_upper_edge(data: bytes) -> bytes:
    """Continue GROUNDU4 across its last triangle, including both shared edges."""
    # This face alone used a separate texture. Its three positions also exist
    # in the adjacent shape, so reuse that material and the final meadow UVs.
    triangle = {0x0727d950: (269, "5f2e9b96af6374da11bdb57b42b8ec36d9fc2454cee7811e1fdda1c1e70ee767")}
    (tip, _), = surfaces(data, triangle, "upper forest edge")
    field = shape(data, 0x0727b180)
    if (struct.unpack_from("<H", data, field+97)[0] != 64 or
            struct.unpack_from("<I", data, field+81)[0] != 0x071ffb30):
        raise ValueError("Unrecognized upper forest meadow")
    result = bytearray(data)
    result[tip+81:tip+85] = data[field+81:field+85]
    for i, j in enumerate((35,31,30)):
        if data[tip+103+12*i:tip+115+12*i] != data[field+103+12*j:field+115+12*j]:
            raise ValueError("Unexpected upper forest edge position")
        dest, src = tip+203+12*i, field+1667+12*j
        result[dest:dest+8] = data[src:src+8]
    return bytes(result)


def align_path_end(data: bytes) -> bytes:
    """Keep the temple path ends from wrapping into the road at the opposite edge."""
    # Only two shapes cross the vertical seam. Horizontal wrap is intentional.
    # The second shape meets all four sides of the scorched patch.
    ends = {
        0x06a4fe20: (559, 323, 8, "8694233d7c70e2131fd8aa8523f5292bd3464f92e1be50624b2ef45270aa5760"),
        0x06a542b0: (1007, 563, 18, "2a4276131887c82214b895081691435b36295155a64795c5e68e4ae9f8360152"),
    }
    result = bytearray(data)
    for start, (uv, count) in surfaces(data, ends, "temple path end"):
        for i in range(count):
            pos = start + uv + 12*i + 4
            v, = struct.unpack_from("<f", data, pos)
            struct.pack_into("<f", result, pos, max(.004, min(.996, v)))
    return bytes(result)
