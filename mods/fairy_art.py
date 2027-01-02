"""111. The temple entrance, the speaking actor and the forest guide."""
import hashlib
import struct

import model_images


# Indices into Costume.rgb or WingsAndMagic.rgba in the order of the embedded
# images. The first shot of the wand uses a separate animated model.
ACTOR = ("8c0afcfc107e526b818f5491a785d591571aca0125fa71e2f52f2b6d91afaea2",
         (0, 1, 2, 3, 0, 4, 1, 2, 3, 5, 6, 7, 8))
ARRIVAL = ("83e23ec632bffd5a5ec9f3c8da27b06c6757c3eb32346c2c3f707ed5fab799ef",
           (1, 2, 4, 3))
FRAME_SIZE = 1078 + 256 * 256


def paint(source, layout, pixels):
    digest, indices = layout
    if hashlib.sha256(source).hexdigest() != digest:
        raise ValueError("Unrecognized Fairy Godmother model")
    frames = list(model_images.images(source))
    return model_images.replace(source, (
        (frame, "fairy/WingsAndMagic" if frame.kind == 2 else "fairy/Costume",
         256, 256, i, 4 if frame.kind == 2 else 9)
        for frame, i in zip(frames, indices, strict=True)
    ), pixels)


def expressions(data, sequence, resources, sim):
    """Keep the original image names for AttachTexture and the speech tracks."""
    if len(sequence) != 16 * FRAME_SIZE:
        raise ValueError("Incomplete fairy animation")
    for i in range(16):
        name = f"FairAnimFrame{i+1:02}.bmp"
        old = sim("LoadImage faces\\" + name)
        new = sim("LoadImage FayHD\\" + name)
        frame = sequence[i*FRAME_SIZE:(i+1)*FRAME_SIZE]
        if (data.count(old) != 1 or frame[:2] != b"BM" or
                struct.unpack_from("<IIHH", frame, 18) != (256, 256, 1, 8)):
            raise ValueError(f"Unexpected fairy pose {name}")
        data = data.replace(old, new)
        resources["FayHD/"+name] = frame
    return data


def prepare(game, root, data, resources, replacements, sim, pixels):
    for src, dst, layout in (
            ("Data/fairy.nif", "Data/fairyHD.nif", ACTOR),
            ("Data/Z1Temple/TombFairy.nif", "Data/Z1Temple/TombFairyHD.nif", ARRIVAL)):
        path = game/src
        if path.is_symlink() or path.parent.is_symlink() or (game/"Data").is_symlink():
            raise ValueError(f"Unexpected link at {path}")
        resources[dst] = paint(path.read_bytes(), layout, pixels)
        replacements[src] = dst
    folder = game/"FayHD"
    if folder.is_symlink():
        raise ValueError(f"Unexpected link at {folder}")
    folder.mkdir(exist_ok=True)
    return expressions(data, (root/"fairy/Faces.bmpseq").read_bytes(), resources, sim)
