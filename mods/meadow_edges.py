"""104. Carry the grass across the seams between forest terrain meshes."""
import hashlib
import struct

import acre_floor


# Check the entire model, including the parent transforms. For the mod 101
# variant, stop just before the two appended materials and their RGB data.
_MODELS = {
    "L": acre_floor.MODEL,
    "U": "a086e895393defecf65b205f1c7716a0781f9aee81aff673cbb23fb683596549",
    "T": "248e0a47c9fbb683bfca241577eeede6bfc5a15d7965f50ba5950db835256751",
}
_ACRE_SIZE = 24450409
_ACRE_PREFIX = "a1001d8278d606c37606a7765be807976765b4257ea687d862edf91190d64f36"

# Lower forest and Temple Grounds duplicate the jetty and the lake shore.
# All of these shapes use the same local XY frame. Include the two triangles
# closing the gnome hole, whose original UVs repeat 49 by 74 times.
_CROSSROADS = (0x082fa940, 0x00d11ba0, 0x083d2220, 0x08273400)
_LOWER = _CROSSROADS + (0x00d19470, 0x083d2150, 0x0827a550, 0x08396960)
_JETTY = (0x06ab9390, 0x05fd59d0)
_RIM = (0x06b5cd90, 0x06beaee0, 0x0826e4b0, 0x08270c60, 0x082714a0)
_PLAIN = (0x06a4f2b0, 0x06a56240, 0x06a56100, 0x06769460, 0x06a50730)


def _mesh(data, key):
    start = acre_floor.shape(data, key)
    pos = start + 103 + data[start]  # optional "Editable Mesh" name
    count = struct.unpack_from("<H", data, pos-6)[0]
    return pos, count, pos+24*count+28


def _signposts(key, u, v):
    """Keep both worn spots under their original posts on the way to the jetty."""
    # Offsets from the common projection to the original UVs at SIGN2
    # (GROUNDL1) and SIGN (GROUNDJETTY), modulo whole tiles. Spread the
    # difference across the road between them, including both copies of
    # the jetty. Fade to zero where L1 meets the unchanged L3 sign.
    east = min(1., max(0., (u-.9)/2.3))
    weight = min(1., max(0., (-v-.43)/.86)) if key == 0x082fa940 else 1.
    du = (1-east)*.24359593 - east*.18741213
    dv = (1-east)*.02966517 - east*.38941474
    return u+weight*du, v+weight*dv


def _project(data, keys, temple=False, vertices=None):
    for key in keys:
        pos, count, tex = _mesh(data, key)
        for i in range(count) if vertices is None else vertices:
            x, y = struct.unpack_from("<2f", data, pos+12*i)
            if temple:
                # The five plain grass patches use a smaller tile. Keep all
                # painted path, step and end pieces on their original UVs.
                x, y = x-31000, y+7000
                u = (.930417538*x - .366501302*y)/400
                v = (-.366501302*x - .930417538*y)/400
            else:
                # Original GROUNDL3 projection, also used by the gnome fields
                # with a different origin. Anchor at L3 to meet mod 101.
                u = .000224161763*x - .000088299540*y - 4.078027772
                v = -.000089328694*x - .000226774413*y - 3.647409775
                if key in _CROSSROADS or key in _JETTY:
                    u, v = _signposts(key, u, v)
            struct.pack_into("<2f", data, tex+12*i, u, v)


def _stitch(data, left, right, pairs, du=0, dv=0):
    """Match split vertices, retaining each patch's whole-tile offset."""
    a, b = _mesh(data, left)[2], _mesh(data, right)[2]
    for i, j in pairs:
        u, v = struct.unpack_from("<2f", data, b+12*j)
        struct.pack_into("<2f", data, a+12*i, u+du, v+dv)


def align_ground(source: bytes, zone: str) -> bytes:
    """Run after optional acre_floor.apply and before other model edits."""
    acre = zone == "L" and len(source) == _ACRE_SIZE
    if acre:
        digest = hashlib.sha256(memoryview(source)[:5575801-len(acre_floor.END)]).hexdigest()
        expected = _ACRE_PREFIX
    else:
        digest = hashlib.sha256(source).hexdigest()
        expected = _MODELS.get(zone)
    if digest != expected:
        raise ValueError(f"Unrecognized forest terrain {zone!r}")
    data = bytearray(source)
    if zone == "T":
        _project(data, _JETTY)
        _project(data, _PLAIN, temple=True)
        # Some split vertices differ by a few hundredths of a world unit.
        _stitch(data, 0x06769460, 0x06a56240, [(4, 94), (5, 140)])
    elif zone == "U":
        # U4 has one displaced corner on its border with U3.
        _stitch(data, 0x0727b180, 0x098df300, [(20, 71)])
    else:
        _project(data, _LOWER)
        _stitch(data, 0x00d11ba0, 0x083d2220, [(0, 54), (4, 55), (6, 56)])
        if acre:
            # Keep the mapping baked into the firing range and all its
            # borders. Only the far ends of the adjacent fields need work.
            l3, l4, l7, l8, l11 = _RIM
            _stitch(data, l4, l3, [(67, 79)])
            _stitch(data, l7, l11, [(12, 2), (13, 1)], 2, -2)
            _stitch(data, l8, l11, [(2, 14)], -2, 6)
            # L8's last shared edge belongs to a detached triangle. Map
            # all three vertices together to avoid stretching its tip.
            _project(data, (l8,), vertices=(62, 63, 64))
        else:
            _project(data, _RIM + tuple(key for key, _ in acre_floor.MEADOW))
            _stitch(data, 0x0826d2b0, 0x06b3c5a0, [(19, 1)])
    return bytes(data)
