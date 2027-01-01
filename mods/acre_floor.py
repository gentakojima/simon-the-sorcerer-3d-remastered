"""101. Give the Acre Gap grounds their own materials in the Lower Forest."""
import hashlib
import struct


MODEL = "673ff503d3afe1fc1a4075175ed2bbab060f30ac17320841a3d0f343c1f7b874"
# NiTriShape id, vertex count. Order matches the pairs in Meadow.uv.
MEADOW = ((0x06b3c5a0,87), (0x06b43450,86), (0x0826d2b0,65))
# Three corners continue into adjacent meshes. Only the UV pairs at these
# vertices change. Keep the existing texture, faces and all other vertices.
# Shape ID, start of the UV array, vertex indices.
RIM = ((0x06beaee0,1800,(0,1,4,6)),
       (0x08270c60,2040,(17,16,18,19,10,1)),
       (0x0826e4b0,491,(14,)))
LAWN = (0x082241f0,6)
END = b"\x0b\0\0\0End Of File"


def check(source):
    # GOG and Steam share this model. Check the original before any other
    # HD replacements, including the parent transforms and the object IDs.
    if hashlib.sha256(source).hexdigest() != MODEL:
        raise ValueError("Unrecognized Acre Gap terrain")


def shape(source, address):
    return source.index(b"\x0a\0\0\0NiTriShape"+struct.pack("<I",address))+18


def lawn_uv(x,y):
    # One continuous 2240 x 4480 world-unit rectangle with padding on all
    # sides. The offline baker uses this transform for the underlying turf.
    return (x+4838)/2240, (-22200-y)/4480


def lawn_points(source):
    start = shape(source,LAWN[0])+116
    for i in range(LAWN[1]):
        x,y = struct.unpack_from("<ff",source,start+12*i)
        yield x-3671.13525390625,y-24406.10546875


def material(key, width, height, rgb):
    """Make a private NiTextureProperty -> NiImage -> NiRawImageData chain."""
    if len(rgb)!=width*height*3:
        raise ValueError("Invalid Acre Gap texture size")
    def record(kind,address):
        return struct.pack("<I",len(kind))+kind+struct.pack("<I",address)
    prop = record(b"NiTextureProperty",key)+struct.pack("<13xII",1,key+1)
    image = record(b"NiImage",key+1)+struct.pack("<9xII",key+2,7)
    raw = record(b"NiRawImageData",key+2)+struct.pack("<8xIII",width,height,1)
    return prop+image+raw+rgb


def apply(source,folder):
    check(source)
    folder = folder/"meadow"
    uv = (folder/"Meadow.uv").read_bytes()
    count = sum(n for _,n in MEADOW)+sum(len(indices) for _,_,indices in RIM)
    if len(uv) != count*8:
        raise ValueError("Invalid Acre Gap terrain coordinates")
    points = iter(struct.iter_unpack("<ff",uv))
    data = bytearray(memoryview(source)[:-len(END)])

    def redirect(address,count,key,coords):
        start = shape(source,address)
        struct.pack_into("<I",data,start+94,key)
        # Preserve the third component, normals, faces and collision data.
        first = start+144+24*count
        for i in range(count):
            struct.pack_into("<ff",data,first+12*i,*next(coords))

    turf,grass = 0x7f001000,0x7f001010
    for address,count in MEADOW:
        redirect(address,count,turf,points)
    for address,offset,indices in RIM:
        start = shape(source,address)+offset
        for i in indices:
            struct.pack_into("<ff",data,start+12*i,*next(points))
    redirect(*LAWN,grass,(lawn_uv(x,y) for x,y in lawn_points(source)))
    # The original materials are still used by 21 other ground meshes and
    # a separate field. Both must remain available to the scene loader.
    data += material(turf,2048,2048,(folder/"Meadow.rgb").read_bytes())
    data += material(grass,1024,2048,(folder/"Lawn.rgb").read_bytes())
    data += END
    return bytes(data)
