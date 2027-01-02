"""Read the embedded RGB/RGBA records used by the two NetImmerse 2.3 builds."""
from typing import NamedTuple
import re
import struct


class Image(NamedTuple):
    address: int
    start: int  # First byte of width, before height, kind and pixel array.
    end: int
    width: int
    height: int
    kind: int


def images(source):
    if not source.startswith(b"NetImmerse File Format, Version 2.3\n"):
        raise ValueError("Unexpected scene model format")
    for record in re.finditer(rb"\x0e\0\0\0NiRawImageData",source):
        offset = record.end()
        if offset+24 > len(source):
            raise ValueError("Truncated model texture")
        obj,flags,links,w,h,kind = struct.unpack_from("<6I",source,offset)
        if flags or links or kind not in (1,2):
            continue
        end = offset+24+w*h*(kind+2)
        if not w or not h or end > len(source):
            raise ValueError("Truncated model texture")
        yield Image(obj,offset+12,end,w,h,kind)


def replace(source, ranges, pixels):
    """Write top-down frames. Model links reference object IDs, not byte offsets."""
    output = []
    src = memoryview(source)
    files = {}
    last = 0
    for image,name,w,h,i,count in ranges:
        if image.start < last:
            raise ValueError("Overlapping model textures")
        size = w*h*(image.kind+2)
        if name not in files:
            files[name] = memoryview(pixels(name,image.kind))
        if len(files[name]) != size*count:
            raise ValueError(f"Invalid texture size in {name}")
        if not 0 <= i < count:
            raise ValueError(f"Invalid frame in {name}")
        output.extend((src[last:image.start],struct.pack("<3I",w,h,image.kind),
                       files[name][i*size:(i+1)*size]))
        last = image.end
    output.append(src[last:])
    return b"".join(output)


def replace_groups(source, frames, model, groups, pixels):
    """Map packed sheets to image ordinals, including repeated animation frames."""
    ranges = {}
    for name,w,h,strip in groups:
        for i,records in enumerate(strip):
            if records is None:
                continue
            for n in (records if isinstance(records,tuple) else (records,)):
                if n in ranges or not 0 <= n < len(frames):
                    raise ValueError(f"Invalid frame assignment in {model}")
                ranges[n] = (frames[n],name,w,h,i,len(strip))
    return replace(source, (ranges[n] for n in sorted(ranges)), pixels)
