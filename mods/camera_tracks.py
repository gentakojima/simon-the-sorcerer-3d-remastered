"""Compile eased camera tracks for NetImmerse 2.3.

Read the script's shot boundaries, then follow the camera links in a
verified model. The same interpolator handles travel and rotation. Baking
the result into the private model lets the engine seek, pause or skip
normally and leaves all animation controllers on their original clock.
"""
from functools import lru_cache
import math
import struct
from typing import NamedTuple


def commands(script):
    # The script directory precedes the first command. Only ASCII commands
    # are relevant here, irrespective of how a depot encodes its dialogue.
    decoded = script.translate(bytes(255-c if c > 32 else c for c in range(256)))
    for line in decoded.lower().splitlines():
        fields = line.split(b"//", 1)[0].split()
        if fields:
            yield fields


def shots(script):
    """Return local camera names and clip boundaries in 30 Hz script frames."""
    current = None
    cuts = {}
    for fields in commands(script):
        if len(fields) == 2 and fields[0] == b"switchtocamera":
            name = fields[1].partition(b"_")[2] or fields[1]
            current = cuts.setdefault(name, set())
        elif (current is not None and len(fields) == 4 and fields[0] == b"animate"
              and b"_" not in fields[1] and fields[2].isdigit() and fields[3].isdigit()):
            # Ignore animation on individual actors, e.g. open2_Bip01.
            current.update((int(fields[2]), int(fields[3])))
    return cuts


@lru_cache(maxsize=2)
def animation_cues(script):
    """Index the zone once, including cameras driven without SwitchToCamera."""
    prefixes, frames = {}, {}
    for fields in commands(script):
        if len(fields) == 3 and fields[0] == b"prependnodenames":
            prefixes.setdefault(fields[1],set()).add(fields[2])
        elif len(fields) >= 4 and fields[0] == b"animate":
            # Loop, StartLoop and JoinTo can precede the frame numbers.
            times = [int(f) for f in fields[2:] if len(f) <= 8 and f.isdigit()]
            if len(times) >= 2:
                frames.setdefault(fields[1],set()).update(times)
    return prefixes, frames


def model_cues(names, script, model):
    """Match only the model and its own camera controllers to Animate cues.

    Many zones reuse names like Camera01. Prefixes added by the script
    are distinct from underscores already present in native node names.
    """
    clips = {name:set() for name in names}
    direct = {name:set() for name in clips}
    if not script:
        return clips, direct
    prefixes, frames = animation_cues(bytes(script))
    if isinstance(model,str):
        model = model.encode()
    root = (model or b"").lower().replace(b"\\",b"/").rsplit(b"/",1)[-1]
    if root.endswith(b".nif"):
        root = root[:-4]
    inferred = {} if root else shots(script)
    for name,cuts in clips.items():
        cuts.update(frames.get(root,()))
        cuts.update(inferred.get(name,()))
        # The menu sets its prefix in Data.sim and runs the camera
        # separately in Openingflyby.sim as openfly_flycamParent.
        aliases = {name,root+b"_"+name}
        aliases.update(prefix+name for prefix in prefixes.get(root,()))
        for node in aliases:
            direct[name].update(frames.get(node,()))
            direct[name].update(frames.get(node+b"parent",()))
        cuts.update(direct[name])
    return clips, direct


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


def sample(keys, cuts=(), rotation=False, handles=None):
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

    def tangent(i, end):
        """Share velocity at each bend, including on unequal time spans."""
        j = i+end
        v = delta[i] if stops[j] else velocity(delta[j-1],delta[j])
        if not handles:
            return v
        # Preserve the authored arc through tight spaces. Cubic tracks
        # store separate incoming and outgoing *displacements*. Average
        # the velocities, keeping a little of the new rounded path.
        if stops[j]:
            guide = handles[i][end]
            limit = dot(v,v)
        else:
            guide = velocity(handles[j-1][1],handles[j][0])
            limit = min(dot(delta[j-1],delta[j-1]),dot(delta[j],delta[j]))
        # Some unused lead-ins have tangents many times longer than
        # the entire move. Avoid a loop or a jump near an almost-hold.
        if not 0 < dot(guide,guide) <= 4*limit:
            return v
        return tuple(.85*a+.15*b for a,b in zip(guide,v))

    out = [(times[0],points[0])]
    for i, dt in enumerate(durations):
        p, q = points[i:i+2]
        if not moving[i]:
            out.append((times[i+1],q))
            continue
        a,b = tangent(i,0),tangent(i,1)
        # Ease only at the two ends of a continuous shot. Keep the middle
        # of long takes close to the camera operator's cruising speed.
        length = min(.32, 1.05/dt)
        lead = length if stops[i] else 0
        tail = length if stops[i+1] else 0
        span = 1-(lead+tail)/2
        # Ease changes local time. Scale handles at shared knots so the
        # world velocity there remains identical on both sides.
        scale_a = dt if stops[i] else dt*span
        scale_b = dt if stops[i+1] else dt*span
        # Rotation records use spherical interpolation between samples.
        # Resolve the changing angular speed at the game's 30 Hz cadence.
        steps = min(720, max(12,math.ceil(dt*(30 if rotation else 12))))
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


def position_keys(keys, stops=()):
    """Serialize Bezier tangents and both cached polynomial coefficients."""
    data = bytearray(struct.pack("<II",len(keys),2))
    zero = (0.,)*3
    slopes = [tuple((y-x)/(t1-t0) for x,y in zip(p,q))
              for (t0,p),(t1,q) in zip(keys,keys[1:])]
    v = [zero]
    for (time,_),a,b in zip(keys[1:-1],slopes,slopes[1:]):
        v.append(zero if time in stops else velocity(a,b))
    v.append(zero)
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


def bezier_handles(source, track):
    """Read each camera segment's two handles as world units per second."""
    keys, start = track.positions, track.position_start
    if len(keys) < 2 or integer(source,start+4) != 2:
        return None
    offsets = start+8
    curves = []
    for i,((t,_),(future,_)) in enumerate(zip(keys,keys[1:])):
        dt = future-t
        if dt <= 0:
            raise ValueError("Invalid camera key times")
        # Current outgoing tangent, then following incoming tangent.
        pair = struct.unpack_from("<3f40x3f",source,offsets+i*64+28)
        curves.append((tuple(x/dt for x in pair[:3]),tuple(x/dt for x in pair[3:])))
    return curves


def slerp(p,q,t):
    p,q = unit(p),unit(q)
    if dot(p,q) < 0:
        q = tuple(-x for x in q)
    angle = math.acos(min(1.,dot(p,q)))
    if angle < 1e-8:
        return p
    a,b = math.sin((1-t)*angle),math.sin(t*angle)
    return unit(tuple(x*a+y*b for x,y in zip(p,q)))


def clip_anchors(source, track, frames, handles, rotation):
    """Split at explicit controller stops that lie between authored keys.

    The flyby plays frames 1–1919 of a 1938-frame animation. Anchor the
    first and last *visible* pose before easing the move. Only do this for
    commands addressed to the camera. Whole-scene clips can target actors
    while a different camera is active.
    """
    keys = track.rotations if rotation else track.positions
    if not frames or len(keys) < 2:
        return keys,handles
    out = [keys[0]]
    guides = [] if handles else None
    for i,((start,p),(end,q)) in enumerate(zip(keys,keys[1:])):
        a = handles[i][0] if handles else None
        for frame in sorted(f for f in frames if round(start*30)<f<round(end*30)):
            if p==q:
                continue
            t = frame/30
            u = (t-start)/(end-start)
            if rotation:
                v = slerp(p,q,u)
                if integer(source,track.start+4) == 3:
                    offset = track.start+8+96*i
                    left = struct.unpack_from("<4f",source,offset+72)
                    right = struct.unpack_from("<4f",source,offset+96+56)
                    v = slerp(v,slerp(left,right,u),2*u*(1-u))
            elif handles:
                # Evaluate the cached cubic and divide its derivative
                # by the segment duration to keep velocities in seconds.
                coeff = struct.unpack_from("<9f",source,track.position_start+8+64*i+28)
                axes = list(zip(coeff[:3],coeff[3:6],coeff[6:]))
                v = tuple(x+u*(b+u*(c+u*d)) for x,(b,c,d) in zip(p,axes))
                slope = tuple((b+u*(2*c+3*u*d))/(end-start) for b,c,d in axes)
                guides.append((a,slope))
                a = slope
            else:
                v = tuple(x+u*(y-x) for x,y in zip(p,q))
            out.append((t,v))
        if handles:
            guides.append((a,handles[i][1]))
        out.append((end,q))
    return out,guides


def keep_cuts(source, track, positions, packed):
    """Preserve the exact subframe trajectory within an authored hard cut."""
    keys, start = track.positions, track.position_start
    index = {t:i for i,(t,p) in enumerate(positions)}
    for i,((t,p),(future,q)) in enumerate(zip(keys,keys[1:])):
        if future-t > 1.01/30:
            continue
        offset = 8+64*index[t]
        if integer(source,start+4) == 2:
            # Only the outgoing handle and polynomial of the current
            # key and incoming handle of the next belong to this cut.
            raw = start+8+64*i
            packed[offset+28:offset+64] = source[raw+28:raw+64]
            packed[offset+80:offset+92] = source[raw+80:raw+92]
        else:
            line = struct.pack("<3f",*(b-a for a,b in zip(p,q)))
            packed[offset+28:offset+64] = line+bytes(24)
            packed[offset+80:offset+92] = line


def smooth(source, clips, *, refine=None):
    """Rewrite only changing channels of cameras actually used by the intro."""
    return compile_tracks(source,cameras(source),clips,refine=refine)


def smooth_all(source, script=None, *, model=None):
    """Smooth isolated camera rigs in a model, leaving all other data intact.

    The optional encoded zone script and model filename provide additional
    stops on the original timeline. Some cameras are switched by triggers,
    restored by the engine or selected by a different script altogether.
    """
    if b"NiCamera" not in source:
        return source
    tracks = list(cameras(source))
    if not tracks:
        return source
    clips,direct = model_cues((track.name for track in tracks),script,model)
    return compile_tracks(source,tracks,clips,direct)


def compile_tracks(source, tracks, clips, direct=None, *, refine=None):
    last = 0
    result = []
    for track in tracks:
        if track.name not in clips:
            continue
        rotations,positions = track.rotations,track.positions
        handles = None
        if direct is not None:
            frames = direct[track.name]
            rotations,_ = clip_anchors(source,track,frames,None,True)
            positions,handles = clip_anchors(source,track,frames,bezier_handles(source,track),False)
        rot = sample(rotations,clips[track.name],True)
        pos = sample(positions,clips[track.name],handles=handles)
        if rot is rotations and pos is positions:
            continue
        if refine is not None:
            pos,rot = refine(track,pos,rot)
        mid = track.position_start
        result.append(memoryview(source)[last:track.start])
        result.append(rotation_keys(rot) if rot is not rotations else source[track.start:mid])
        if pos is positions:
            result.append(source[mid:track.end])
        else:
            # A cut can span a great distance in one frame. Do not feed
            # its velocity back into the last or first visible sample.
            stops = {t for t,_ in positions if round(t*30) in clips[track.name]}
            for (a,_),(b,_) in zip(positions,positions[1:]):
                if b-a <= 1.01/30:
                    stops.update((a,b))
            encoded = position_keys(pos,stops)
            keep_cuts(source,track,pos,encoded)
            result.append(encoded)
        last = track.end
    if not result:
        return source
    result.append(memoryview(source)[last:])
    return b"".join(result)
