"""Mod 100. Compile eased camera tracks for NetImmerse 2.3.

Read the script's shot boundaries, then follow the camera links in a
verified model. The same interpolator handles travel and rotation. Baking
the result into the private model lets the engine seek, pause or skip
normally and leaves all animation controllers on their original clock.
"""
import math
import re
import struct
from typing import NamedTuple


def shots(script):
    """Return local camera names and clip boundaries in 30 Hz script frames."""
    # The script directory precedes the first command. Only ASCII commands
    # are relevant here, irrespective of how a depot encodes its dialogue.
    decoded = script.translate(bytes(255-c if c > 32 else c for c in range(256)))
    current = None
    cuts = {}
    for line in decoded.lower().splitlines():
        fields = line.split(b"//", 1)[0].split()
        if len(fields) == 2 and fields[0] == b"switchtocamera":
            name = fields[1].partition(b"_")[2] or fields[1]
            current = cuts.setdefault(name, set())
        elif (current is not None and len(fields) == 4 and fields[0] == b"animate"
              and b"_" not in fields[1] and fields[2].isdigit() and fields[3].isdigit()):
            # Ignore animation on individual actors, e.g. open2_Bip01.
            current.update((int(fields[2]), int(fields[3])))
    return cuts


def dot(a, b):
    return sum(x*y for x,y in zip(a,b))


def unit(v):
    length = math.sqrt(dot(v,v))
    if length < 1e-8:
        raise ValueError("Invalid camera quaternion")
    return tuple(c/length for c in v)


def velocity(left, right):
    """Bisect two directions, weighting speed by the harmonic mean.

    A long slow dolly adjoining a fast pan must not inherit the speed
    of the pan. A reversal should come to rest before changing direction.
    """
    a, b = math.sqrt(dot(left,left)), math.sqrt(dot(right,right))
    if min(a,b) < 1e-8:
        return (0.,)*len(left)
    return tuple((b*x + a*y)/(a+b) for x,y in zip(left,right))


def ramp(t, length):
    """Integral of smoothstep. The speed and acceleration start at zero."""
    u = t/length
    return length*u**3*(1-.5*u)


def sample(keys, cuts=(), rotation=False):
    """Cubic Hermite path through timed anchors with eased starts and stops.

    Work in seconds, using a distinct handle length for either side of an
    anchor. A repeated pose is a deliberate hold. Leave single-frame cuts
    alone. Choose the near quaternion hemisphere before interpolating.
    """
    if len(keys) < 2:
        return keys
    points = []
    for t, value in keys:
        if rotation:
            value = unit(value)
            if points and dot(points[-1],value) < 0:
                value = tuple(-x for x in value)
        points.append(value)
    times = [k[0] for k in keys]
    durations = [b-a for a,b in zip(times,times[1:])]
    if any(dt <= 0 or dt > 600 for dt in durations):
        raise ValueError("Invalid camera key times")
    delta = [tuple((y-x)/dt for x,y in zip(a,b))
             for a,b,dt in zip(points,points[1:],durations)]
    moving = [dt > 1.01/30 and dot(v,v)*dt*dt > 1e-12
              for dt,v in zip(durations,delta)]
    if not any(moving):
        return keys
    stops = [True]
    for i in range(1,len(points)-1):
        stops.append(not moving[i-1] or not moving[i] or round(times[i]*30) in cuts)
    stops.append(True)

    out = [(times[0],points[0])]
    for i, dt in enumerate(durations):
        p, q = points[i:i+2]
        if not moving[i]:
            out.append((times[i+1],q))
            continue
        a = delta[i] if stops[i] else velocity(delta[i-1],delta[i])
        b = delta[i] if stops[i+1] else velocity(delta[i],delta[i+1])
        # Ease only at the two ends of a continuous shot. Keep the middle
        # of long takes close to the camera operator's cruising speed.
        length = min(.26, .95/dt)
        lead = length if stops[i] else 0
        tail = length if stops[i+1] else 0
        span = 1-(lead+tail)/2
        # Ease changes local time. Scale handles at shared knots so the
        # world velocity there remains identical on both sides.
        scale_a = dt if stops[i] else dt*span
        scale_b = dt if stops[i+1] else dt*span
        steps = min(360, max(12,math.ceil(dt*12)))
        for j in range(1,steps):
            t = j/steps
            if t < lead:
                s = ramp(t,lead)
            elif t > 1-tail:
                s = span-ramp(1-t,tail)
            else:
                s = t-lead/2
            u = s/span
            mix = u*u*(3-2*u)
            point = tuple(x+(y-x)*mix + u*(1-u)*((1-u)*v*scale_a-u*w*scale_b)
                          for x,y,v,w in zip(p,q,a,b))
            out.append((times[i]+dt*t, unit(point) if rotation else point))
        out.append((times[i+1],q))
    return out


class Track(NamedTuple):
    name: bytes
    start: int
    position_start: int
    end: int
    rotations: list
    positions: list


def integer(data, offset):
    return struct.unpack_from("<I",data,offset)[0]


def records(data, kind):
    marker = struct.pack("<I",len(kind))+kind
    start = 0
    while True:
        i = data.find(marker,start)
        if i < 0:
            return
        start = i+len(marker)
        yield start


def channel(source, start, rotation):
    count = integer(source,start)
    if not count:
        return [], start+4
    kind = integer(source,start+4)
    if rotation and kind == 4 and count == 1:
        # A few carnival rigs use a fixed XYZ orientation with a single
        # key per axis. Preserve the whole block, including its padding.
        offset = start+54
        for _ in range(3):
            if struct.unpack_from("<II",source,offset) != (1,1):
                raise ValueError("Unexpected XYZ camera track")
            offset += 16
        return [], offset
    # Linear rotation and translation records have no cached tangents.
    formats = {1:"<11f",3:"<24f"} if rotation else {1:"<4f",2:"<16f"}
    if count > 8192 or kind not in formats:
        raise ValueError("Unexpected camera key format")
    fmt = struct.Struct(formats[kind])
    offset = start+8
    keys = []
    for _ in range(count):
        raw = fmt.unpack_from(source,offset)
        value = raw[5:9] if rotation else raw[1:4]
        if not all(math.isfinite(x) for x in (raw[0],*value)):
            raise ValueError("Invalid camera pose")
        keys.append((raw[0],value))
        offset += fmt.size
    return keys, offset


def cameras(source):
    """Recognize the controller -> single child -> NiCamera topology.
    Animated lights, cloth, faces and actor bones use the very same record
    type. Only property-free camera parents have this layout.
    """
    lenses = {integer(source,p) for p in records(source,b"NiCamera")}
    parents = set()
    for p in records(source,b"NiNode"):
        n = integer(source,p+4)
        if (n == 0 and integer(source,p+77) == 0 and integer(source,p+98) == 1
                and integer(source,p+102) in lenses):
            parents.add(integer(source,p))
    for p in records(source,b"Ni3dsAnimationNode"):
        n = integer(source,p+4)
        if not 0 < n <= 96:
            continue
        header = p+n
        if (integer(source,header+77) or integer(source,header+98) != 1
                or integer(source,header+102) not in parents):
            continue
        start = header+142
        rotations, offset = channel(source,start,True)
        positions, end = channel(source,offset,False)
        yield Track(source[p+8:p+8+n].lower(),start,offset,end,rotations,positions)


def rotation_keys(keys):
    """Quaternion, matching axis/angle and local spherical controls."""
    data = bytearray(struct.pack("<II",len(keys),3))
    for t,q in keys:
        sine = math.sqrt(dot(q[1:],q[1:]))
        angle = -2*math.atan2(sine,q[0])
        axis = tuple(-x/sine for x in q[1:]) if sine else (1,0,0)
        data += struct.pack("<24f",t,angle,*axis,*q,0,0,0,0,0,*q,*q,angle,angle)
    return data


def position_keys(keys):
    """Serialize Bezier tangents and both cached polynomial coefficients."""
    data = bytearray(struct.pack("<II",len(keys),2))
    zero = (0.,)*3
    slopes = [tuple((y-x)/(t1-t0) for x,y in zip(p,q))
              for (t0,p),(t1,q) in zip(keys,keys[1:])]
    v = [zero] + [velocity(a,b) for a,b in zip(slopes,slopes[1:])] + [zero]
    for i,(t,p) in enumerate(keys):
        left = tuple(x*(t-keys[i-1][0]) for x in v[i]) if i else zero
        right = c2 = c3 = zero
        if i+1 < len(keys):
            future, q = keys[i+1]
            dt = future-t
            right = tuple(x*dt for x in v[i])
            other = tuple(x*dt for x in v[i+1])
            c2 = tuple(3*(y-x)-2*a-b for x,y,a,b in zip(p,q,right,other))
            c3 = tuple(2*(x-y)+a+b for x,y,a,b in zip(p,q,right,other))
        data += struct.pack("<16f",t,*p,*left,*right,*c2,*c3)
    return data


def smooth(source, clips):
    """Rewrite only changing channels of cameras actually used by the script."""
    last = 0
    result = []
    for track in cameras(source):
        if track.name not in clips:
            continue
        rot = sample(track.rotations,clips[track.name],True)
        pos = sample(track.positions,clips[track.name])
        if rot is track.rotations and pos is track.positions:
            continue
        mid = track.position_start
        result.append(memoryview(source)[last:track.start])
        result.append(rotation_keys(rot) if rot is not track.rotations else source[track.start:mid])
        result.append(position_keys(pos) if pos is not track.positions else source[mid:track.end])
        last = track.end
    if not result:
        return source
    result.append(memoryview(source)[last:])
    return b"".join(result)
