"""115. The High Priest, his dais and three models of Calypso's letter."""
import hashlib
import struct

import model_images

# Z2CHIEFCHAIR in the outdoor temple. Its stair treads, posts and carved
# railings are already shared with the steps to the peach tree.
DAIS = (
    (128, 128, "30e65b37e8c25f48a7159fd48855fafaa0a01552741231204616bbba8922fc2e",
     "throne/Dais", 512, 512, 0),
    (128, 128, "3c71cd738f7450f851988788bfbeecff98c26c7c06f0f0b5cdac1c676f0a8597",
     "throne/Dais", 512, 512, 1),
    (128, 128, "74678ec5b39453f99e284c18662324c446600c9f660eba239fabb42078b97056",
     "throne/Dais", 512, 512, 2),
    (128, 64, "fe42b3ddf959bd8a62a2652314f4d627f16e90ffd904a8cf4686c64e7bee3c9f",
     "throne/Rim", 512, 256, 0),
    (128, 64, "95d3405fec89f7ff0ef76fd9b6048b31a438636a82b3ebe6709adaf9acf407ae",
     "throne/Rim", 512, 256, 1),
    (64, 128, "9c5f70b5eda5b484d232ef2b672aa7c9d3464a01423381afb8540b5da7c905c9",
     "throne/Columns", 512, 1024, 0),
    (64, 128, "728623535648dd0218dd2e93a1adc2d74f2d1cd829facb6c1fd4f86b91f115eb",
     "throne/Columns", 512, 1024, 1),
    (32, 32, "8023b38248b825b8d34398c8626c4796c01949c00b353c536b43c304892ffcb3",
     "throne/Plinths", 256, 256, 0),
    (32, 32, "57652e44276230a17b16b73dff3098839d02cfd580fcc96913a72d655b6b0495",
     "throne/Plinths", 256, 256, 1),
    (32, 64, "96f0887b51452d0aecfbf9b57a84e3fa5eb20c0a1a5afa49d90cc44508fcf94a",
     "throne/Seat", 256, 512, 0),
    (32, 64, "c807c76474536e115d22723d4f2f361182338182dd82dbecdba09f5a48a603a1",
     "throne/Seat", 256, 512, 1),
    (32, 64, "878a5ccaa1d2e195a28ceb0502e8e6e657c36663e8c3edefd754165654dbccf1",
     "throne/Seat", 256, 512, 2),
    (32, 64, "a6314b94b7e50fb8ff65431ee7b9782e26639991e26f1e3c5ff434ca369055a4",
     "throne/Seat", 256, 512, 3),
)

# These are image ordinals in the playable model. Keep the nine expressions
# in the same order as the strip from the opening ritual, including duplicates.
PRIEST = (
    ("prologue/Priest", 512, 256, ((5, 24), 11, 33, 36, 28, (18, 22), 29, (4, 16), 17)),
    ("prologue/PriestTrim", 256, 256, (0, 14, 39, 32, 2, 10)),
    ("prologue/Vests", 256, 512, (8, 20, 3)),
    ("prologue/Hat", 256, 256, (12, 31)),
    ("prologue/SageGear", 256, 256, (None, None, None, 15)),
    ("summit/RingerDetails", 256, 128, (7, 9, 38, None)),
    ("summit/RingerTrim", 256, 256, (35, 42, 21, None)),
    ("trader/Fabric", 256, 256, (None, None, None, None, None, 40)),
    ("trader/Hands", 128, 128, (25, 23, 27, 26, 6, 37)),
    ("trader/Profile", 256, 128, (19, None, 13)),
    ("throne/Details", 256, 256, (34, 41)),
)
CLOSEUP = (
    ("prologue/Apprentice", 256, 256, (5, 1, 6, 0, 7, 8, None, None, None)),
    ("SimonShoes", 512, 512, (9,)),
    ("throne/Rim", 512, 256, (None, 10)),
)
HANDOFF = (
    ("trader/Hands", 128, 128, (2, 14, 12, 15, 11, 6)),
    ("trader/Fabric", 256, 256, (8, 7, None, 0, None, 17)),
    ("trader/Robe", 256, 512, (18, 10, 16)),
)

# Fingerprints omit the two language-dependent pixel arrays only.
FOREST = "Data/Zone2Forest/"
MODELS = (
    (FOREST+"Z2SUB2HIGHPRIEST1.nif", FOREST+"priestHD.nif", PRIEST, (30, 1),
     "968726b21e2434c1ec3fbcbc1f6d61334b837a4b5637416d7c45d8a9a59d46ab"),
    (FOREST+"Z2SUB2CUTSCENE2B.nif", FOREST+"handoffHD.nif", HANDOFF, (),
     "60be4cfc4f1cf4797612ddd59d4f8d8dae7793c5b2a10b081465e2a5e74903ac"),
    (FOREST+"Z2CSCENE2CLETTER.nif", FOREST+"letterHD.nif", CLOSEUP, (4, 2),
     "ca40e9cd7a970c317484cb302e9eb892bd7d77bbb2756598c519690677800fe6"),
    ("Icons/HighPriestLetter.NIF", "Icons/CalypsoHD.nif", (), (0, 1),
     "27adecce2d84292414410cb64f2b0a1e520f1d867865634d1e52ba706f9ffb11"),
)


def light_letter(data):
    """Keep the ink legible when Simon turns the page away from the sun."""
    out = bytearray(data)
    # Only the two front faces of the folding page use these materials.
    # Scripted lighting still controls the hands, the back and the dais.
    for record in (0x84e170, 0x85cf40):
        tag = b"NiMaterialProperty" + struct.pack("<I", record)
        start = data.find(tag) + len(tag)
        if (data.count(tag) != 1 or data[start+4:start+15] != b"Material #1"
                or data[start+56:start+68] != bytes(12)):
            raise ValueError("Unexpected letter material")
        struct.pack_into("<3f", out, start+56, .51, .49, .46)
    return bytes(out)


def prepare(game, lang, resources, replacements, pixels):
    for source, target, groups, letter, expected in MODELS:
        path = game/source
        if path.is_symlink() or path.parent.is_symlink():
            raise ValueError(f"Unexpected link at {path}")
        data = path.read_bytes()
        frames = list(model_images.images(data))
        signature = hashlib.sha256()
        start = 0
        for index in sorted(letter):
            if index >= len(frames):
                raise ValueError(f"Missing letter in {source}")
            frame = frames[index]
            signature.update(data[start:frame.start+12])
            start = frame.end
        signature.update(data[start:])
        if signature.hexdigest() != expected:
            raise ValueError(f"Unrecognized model for the High Priest scene in {source}")
        if groups is CLOSEUP:
            data = light_letter(data)
        if letter:
            groups += ((f"throne/Letter.{lang}", 512, 1024, (letter[0],)),
                       (f"throne/Back.{lang}", 256, 512, (letter[1],)))
        resources[target] = model_images.replace_groups(data, frames, source, groups, pixels)
        replacements[source] = target
