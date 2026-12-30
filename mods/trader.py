"""Tomb Trader materials in the outdoor Temple of Life scene, mod 094."""
import hashlib
import re
import struct

from localization import LANGUAGES

# Source dimensions and SHA-256, replacement texture, output dimensions and
# index in the packed file. One carved relief occurs in two image records.
# Register order follows the original NiTextureProperty animation sequence.
TOMB_TRADER = (
    (64, 32, "b8fc937e71f422a0790863100ef0299532bcbd131917cd9dd502472b3629f479", "trader/Entry", 1024, 512, 0),
    (64, 64, "434784ca614fc8aed8d200ae3c21eda548d8e03e3a3f0fb5d7f068ab16c97984", "trader/Wall", 512, 512, 0),
    (32, 64, "21492705ab21b204a25f5553aa54b18d729683bc211baaa1fc84c12058e1a911", "trader/Jamb", 512, 1024, 0),
    (64, 32, "13f34ad0373379e51a0b51268f4b4137e503f8786cfedd14239a1b97df32c070", "trader/Relief", 512, 256, 0),
    (16, 32, "fc8f50b353e11d51b85d2f36c0e1649e845cbf9c42b7c290bf2662ca45c5fde3", "trader/Easel", 128, 256, 0),
    (64, 128, "b39fedb534ffbd24529381e37809daa16378680bbba1872922123b0e804ce615", "trader/Board", 512, 1024, 0),
    (64, 128, "cb019958c3c40188475cf30fee20803dcd7d3cfbeacb41de0ad20c4e24834869", "trader/Board", 512, 1024, 1),
    (64, 16, "08e3b82cb21830d812124f7cdf649216b68e2aa57b5b7a74b26cfccd9c3a469e", "trader/Name", 512, 128, 0),
    (128, 32, "43c4ce84aa86b8283891d976b4a4c7d47a32cac90e2ac7adbfacbaa6ec48b3a8", "trader/Plaque", 1024, 256, 0),
    (64, 64, "5765a65c321b72b0e5f2c05f83a1e6b8110ab2f654d02c9a06f1a0dd5471548f", "trader/Timber", 512, 512, 0),
    (64, 64, "b9c5d8105dcfea5d85bc36d144169e60d66874b8be3b3374be22a0c8045f34ed", "trader/Timber", 512, 512, 1),
    (64, 64, "4d5ff2766eccece2776a13931a8962c10d2fd62d7b9f70067e89e98d3d7f7b20", "trader/Timber", 512, 512, 2),
    (32, 64, "82ecf15a97bb8f42627c42a29f9e4d61c78887ff3dff9d0103602bd1a2f3d977", "trader/Brace", 256, 512, 0),
    (64, 32, "a43c79660d2d1d929f3365ab754ecc41feff40b1cbd081bacc043fc7942bcc1d", "trader/Gable", 512, 256, 0),
    (64, 64, "77b70190b868678541e8a409a323dc7ba83d00eb311aaf50a192880336ec0859", "trader/Door", 1024, 512, 0),
    (64, 64, "a2e30b5197c6f841905d934cd684cb069415bb85efbd9286c73d19ac005358ee", "trader/Furniture", 256, 256, 0),
    (32, 32, "2a5df21154359827de9643984ad06df17d3542ac7338f33d7346c31219f238b0", "trader/Furniture", 256, 256, 1),
    (32, 32, "c7196ccb00162df15949f67e7f4f5887d3e2c758d0e8a08d30b9965d765defaa", "trader/Furniture", 256, 256, 2),
    (32, 32, "c3b7603345e8ca52da2c3b425dbd96732c432732efe1301253f546355a3f9dfd", "trader/Furniture", 256, 256, 3),
    (32, 32, "a6f0f3772aac0869aa3692cc6132a3b183ae95eb97c3e6c9ef3b785bccc25e57", "trader/Furniture", 256, 256, 4),
    (32, 32, "04feed8df2d65ae241bb18cabafe69d5d178341ee4a29154682c142668dd06f9", "trader/Furniture", 256, 256, 5),
    (64, 32, "249ab083757bd8f388ea3a618ecee28d47f979bcb162a9802b8d88293975730d", "trader/Freezer", 512, 256, 0),
    (16, 16, "b0b3a2563be2a463eea872b3670f23aafbc82bd6f96afef4cf1786dfda12bdcf", "trader/Enamel", 128, 128, 0),
    (8, 32, "459cdd75af72d1467d95743aff87bcbe93a625bb1e27934a421bbd6a6bc19123", "trader/Grille", 64, 256, 0),
    (32, 64, "1479cc31eaf065c82b166382f83ea67e441bd5dacc285519e58a13df0185173c", "trader/IceCream", 256, 512, 0),
    (32, 16, "47d8f48d4bd49c48e42e1a8e4973d8c74690a467c7a013bb1b99df450d5a210e", "trader/Pennants", 512, 256, 0),
    (64, 32, "22189c5e5b95fe24df5c925593761f0d8ef4777a4f5e41a8be478ce5670e69d2", "trader/Bins", 512, 256, 0),
    (64, 32, "1b1cd6ad7d69cf4386e956dfaf27778c51604231030491f893f9dacb5625148f", "trader/Bins", 512, 256, 1),
    (64, 128, "5f5e820c2c70ebfd2e75e25db3dde7fed6948284efe5a7aa2817097b5a7f9947", "trader/Metal", 128, 256, 0),
    (64, 128, "c4f9ab01e383410037dcb6a19f1c6d95e3ad386375333fd48e97ec8bb947b950", "trader/BinFront", 128, 256, 0),
    (64, 64, "0260af7cd65c030cc6c505c55eeb12bc7ba541501f1a27432947b51dc9fb0633", "trader/BinTop", 256, 256, 0),
    (64, 64, "52ac021fc4fd4aae510fa51a97b4c699335c8a308453f7bc65df286ac13b4e7a", "trader/Posters", 512, 512, 0),
    (16, 64, "7580fea8a557e8c0fe117c359ec9295a636fda60d68f55d4e085908134927725", "trader/Spine", 128, 512, 0),
    (64, 128, "bb41512ac8659a7c66cecbd555da1312485ee8c83e39e50f28be15b50870d7eb", "trader/Cards", 1024, 1024, 0),
    (64, 32, "2404cd3aed146517892fcfd586d44d976d331ce467604143a5c39c138de3aefc", "trader/Gifts", 256, 128, 0),
    (64, 32, "bb06b298a3bca4bac5938ea964a82e151b3b13f5e1b17105bf29c191693f0d89", "trader/Gifts", 256, 128, 1),
    (32, 16, "564d855233b2ab69a6bb37a8b5321203d80ececb08dfcae8a319156a46d73767", "trader/Gifts", 256, 128, 2),
    (32, 16, "db8f19987c274af9abcec57057c0d40ad16f543aebda7cc47115bbfbce9b2e35", "trader/Cone", 512, 256, 0),
    (32, 32, "65c7ef07a232af7fb302ea1ff857b4119c695d884fd531401cc0dd54640fd69c", "trader/Toys", 256, 256, 0),
    (32, 32, "3f86737e3282b0e8aacbaae78387b6d6d4fc19d7153caa64bb0809f091eac99f", "trader/Pyramids", 256, 256, 0),
    (32, 32, "99334bc3d19f853d4d2f6801eef3ac1c0333be39c81e2c4212ae12e5ffd2f351", "trader/Pyramids", 256, 256, 1),
    (32, 32, "a6b07bb625daa8145158f2518edf96b7be09ea99c9dffd929f5e57b13c169544", "trader/Pyramids", 256, 256, 2),
    (32, 32, "6bb751737a3b0717ed6e2d2ee8719b62a74f16b4158ac31a645de940452952b2", "trader/Drink", 512, 512, 0),
    (16, 16, "344b819de6c0346c37204951e311c61042a5ec3566fb3d4e181ecd72ae5a734c", "trader/Tab", 256, 256, 0),
    (64, 16, "6ebee627475a582d382460a9ec611f90324cc2ce23a07b33f553d90a2829d891", "trader/Bars", 512, 128, 0),
    (64, 16, "07bc86ef4216ea9d003eb85255450f4e8e353cbdd1708456eb8252863d66770b", "trader/Bars", 512, 128, 1),
    (64, 64, "32112ff912395fba78b7e801e9b5d38773ade3c4f857bb98986d55b77f836de7", "trader/Chocolates", 256, 256, 0),
    (64, 64, "6e389bf871f2c57ca13e35a3fe5c967e1848f9d1e1d75c69e645425715cffc56", "trader/Chocolates", 256, 256, 1),
    (64, 64, "312fd5f221bde88bd7740f8bd5c710f5be6aa74d4526848181e3e3e04726b53f", "trader/Packets", 256, 256, 0),
    (64, 64, "e3e806f96528b101147f48f6439450f8a53328d3124d0e746a434a86d4fc15c3", "trader/Packets", 256, 256, 1),
    (64, 64, "345b3a713f29e2b156641737a861513ea8bb97a93909bb4883b3b2c669077fcb", "trader/Packets", 256, 256, 2),
    (64, 32, "9958955e2b14ee54dd1e0f757e60806aa1b75168750175df1a057d54566b8aff", "trader/Snacks", 256, 128, 0),
    (64, 32, "d7982e52ba14df3a672056c7259b7e8e04f501fe9dee95e124dc8486a8f6c5ab", "trader/Snacks", 256, 128, 1),
    (64, 32, "94025ff09b4144d1a7894348c88c2ffabd8fe3401005ee2a122d7cc4089fcdc5", "trader/Snacks", 256, 128, 2),
    (64, 64, "c634c8e81736af2068a3b427c11521f5a441066a300ec7e55e266ce8b686e586", "trader/Register", 256, 256, 0),
    (64, 64, "95f8caa5561a5293670c374cd125741a5fb2d2d1748c48e3e3c9468cddc730b5", "trader/Register", 256, 256, 1),
    (64, 64, "48a388b3b3d71f10d00556ecd58fd31a87a34e65e51421da37cda135812f0091", "trader/Register", 256, 256, 2),
    (64, 64, "e33778eec63225e618e24cc40d087d0d94adb44ed6228404a67be3bd01e3fec8", "trader/Register", 256, 256, 3),
    (64, 64, "b6915505d3f609c1a5d36edd346e996e8bb9f7f582eceb15bf91645a305dec8e", "trader/Register", 256, 256, 4),
    (64, 64, "a1c120bb9cda3dcc8447a3d548b9a18619338e1a22852100346081bead2a0768", "trader/Register", 256, 256, 5),
    (64, 64, "d4ef4d2d61169308a8b8d59c7b9392f1b4eb11316ed1816ffeff488f666611c1", "trader/Register", 256, 256, 6),
    (64, 64, "3efb95cc850ac41667e5f681374edb84c8959beff1c6392daa449dbbb412952d", "trader/Register", 256, 256, 7),
    (64, 64, "fa242182c630ebaa30250c9640811519c563a2b414bae793d1330c37aa25e7d8", "trader/Register", 256, 256, 8),
    (64, 64, "230a931b12a9a112bfe5d51f366606d2f7269d02a47c745c96bc60389d8d35ad", "trader/Register", 256, 256, 9),
    (64, 64, "e793f7ae3498c0af4ed608a291dd29d696095bd65a391ac3f8926a5f3f34deca", "trader/Register", 256, 256, 10),
    (64, 64, "b3e661e73a0630e09570295ac707504d3af0ee7e24151d45efbc2c683763a130", "trader/Register", 256, 256, 11),
    (64, 64, "8aff4b9c28855df6a0f1dbe97e2bc329dc8bde2b43f9ac02b1db203ac4dfdacf", "trader/Register", 256, 256, 12),
    (64, 64, "df304f3831f5dfd5fb879919b7d347d996caf3b04f099003872deda138df7b38", "trader/Register", 256, 256, 13),
    (64, 64, "2cf3a551cfc7b52bd1a1ad209d1e5fba548c5453e1e12a28e26eea9159c33d00", "trader/Register", 256, 256, 14),
    (64, 64, "4bd453fe03eb5c2cc517fbddc1e22005dcda0a3f6164621d736b626633d2e9b0", "trader/Register", 256, 256, 15),
    (64, 64, "2d7c1d7e54b4022a9c48576b9a87fe14ffca4d938b34e5fc601daeb662bc4281", "trader/Register", 256, 256, 16),
    (64, 64, "4460b4e67e604e5bb295bd4e93a35704b1927fe276eebb1b767aa8042826d74b", "trader/Register", 256, 256, 17),
    (64, 64, "971380fb49a86241cc764483d7cf45df4530ad3fe70d96f3f99725c546a28a16", "trader/Register", 256, 256, 18),
    (64, 64, "cc3e49840edfaad189a4e6d4e748cbafb1b782f4ed2e44ffe38753caa04421f1", "trader/Register", 256, 256, 19),
    (64, 64, "7039651960b5f55db26ed786117cca02eb24a9a805f3e82d47e18bf4de0c0287", "trader/Register", 256, 256, 20),
    (64, 64, "4063325b51057096699a1bd703bb94485863fe0ce82a7fee56b2985a5be773eb", "trader/Register", 256, 256, 21),
)
TRADER_COPIES = {"21492705ab21b204a25f5553aa54b18d729683bc211baaa1fc84c12058e1a911": 2}

# The vendor has a separate model, including the can passed to Simon.
# His eight speech and blink frames use six distinct image records.
SHOPKEEPER = (
    (128, 64, "bed206edd3e035c1a0e9d4251943c0261069f5818ba31b57868b8c67db3f733d", "trader/Vendor", 512, 256, 0),
    (128, 64, "3cc8722370947a03f538a8b294898bbc5bdd805f803cde31e2ce1a9668e0449f", "trader/Vendor", 512, 256, 1),
    (128, 64, "4bb3d5a6db032dcc0eff0e2f160b6461f8d54891411f6629d6181e307d5e548b", "trader/Vendor", 512, 256, 2),
    (128, 64, "e331835678060059a6b1e3d1ea9ce9f42befb92a33977499b67d27a7c02a4c13", "trader/Vendor", 512, 256, 3),
    (128, 64, "89338482b54c4459aef027af791a34f184eb540087ecf3a0ea2c5bd0263c3d67", "trader/Vendor", 512, 256, 4),
    (128, 64, "1116e0a69f83c252525eb70c227e4ec3ccc566ba6031a1b74c00c8beb4bb60f4", "trader/Vendor", 512, 256, 5),
    (64, 128, "ebcb0c89ea4b6f7854028795be98de32c061edc9e3081be57f5697f5bb1c5670", "trader/Robe", 256, 512, 0),
    (64, 128, "75b7b765e3b4439d2c62c380bd1b29d7148748f64366404517504b84ecb2cb36", "trader/Robe", 256, 512, 1),
    (64, 128, "643d53b30f0429bf8a0d8644234b63c7d6f24648dbc314b17690ecaf643038f9", "trader/Robe", 256, 512, 2),
    (64, 64, "79414cc5319065dfed83a3e7e02bd6640f87165de79e1666d169b7d2634e4bf3", "trader/Fabric", 256, 256, 0),
    (64, 64, "038948a929cfc4e715226607142e7aff8c3761231ac1a86a7bbb2e8b7f1d051c", "trader/Fabric", 256, 256, 1),
    (64, 64, "88d731a8bf100a470cc0d9f90ca5d4d87d26b62116f74f8af375e21589e4e56d", "trader/Fabric", 256, 256, 2),
    (64, 64, "669ca1dcb25c8a9d1261aaf672aaa16d4497d3f687fcc0550e421f7ddb5345c1", "trader/Fabric", 256, 256, 3),
    (64, 64, "7562621c7a990ef815082a58d222b905b80a1d770eaaf733c31736198efb6bc5", "trader/Fabric", 256, 256, 4),
    (64, 64, "a1d4cde3ca9e62e228c463a5c9ee8d9197bf9b48973974fc3bb4a09cef84cc5d", "trader/Fabric", 256, 256, 5),
    (32, 32, "1f73c63a72116aafcf304a0af504b1aaf3dd704258cb2b1ddb6f624cf4321c45", "trader/Hands", 128, 128, 0),
    (32, 32, "f36fd54370c215a1e988a59f59b1feadaa1a1038af6d476c7496aac036c571dd", "trader/Hands", 128, 128, 1),
    (32, 32, "e299c33514f5b97008642e614f1233dcf7b01114472fadfd2aa91c52042229d4", "trader/Hands", 128, 128, 2),
    (32, 32, "34de607c06cceb462d17cb0e11df972077674e428736366449b87c676de6e5cd", "trader/Hands", 128, 128, 3),
    (32, 32, "2ac274f892883b1d5f14463a86ff4ea3798cf0eca23dc737a1af673d319c812d", "trader/Hands", 128, 128, 4),
    (32, 32, "1c754afdc4832db0d1d01958ecac88bba2d2aeddf1d0474a2ac6cd01bfb62368", "trader/Hands", 128, 128, 5),
    (64, 32, "5135d5c1f65f064a0708859dab8e8c428b7609e349892134ed4f16af7d719df9", "trader/Profile", 256, 128, 0),
    (64, 32, "c64fcde453de7ec7bf7253900d077103e2e50f40271befb4c56902fb1de1a38e", "trader/Profile", 256, 128, 1),
    (64, 32, "ee0afe6cf5b2376a7e1e9e32263f9fbc4c16323ef4532b0290e6fd1b97a5a0f5", "trader/Profile", 256, 128, 2),
    (32, 32, "c715e4f31dae6acbe3e5548969a37c5d1d006200c9046a73c742edb48c7e583f", "trader/Tab", 256, 256, 0),
    (64, 64, "e01dc2b4c9381deebd05944f59f84cf3eb0ff509069ac44c3ab52ae44c1e774e", "trader/Drink", 512, 512, 0),
)
SHOPKEEPER_COPIES = {SHOPKEEPER[index][2]: 2 for index in (1, 4)}

TRADER_LETTERING = (
    "trader/Board", "trader/Door", "trader/BinFront", "trader/BinTop",
    "trader/Posters", "trader/Spine", "trader/Cards", "trader/Gifts",
    "trader/Cone", "trader/Toys", "trader/Packets", "trader/Snacks", "trader/Register",
)

# Only the printed bands vary. The two faces of the folding board point
# opposite ways but share one caption. The 22 LED frames share one housing.
# Width, height, channels, first row, row count, base images, captions.
TRADER_BANDS = {
    "trader/Board": (512, 1024, 3, 400, 304, 2, 1),
    "trader/Cards": (1024, 1024, 4, 0, 80, 1, 1),
    "trader/Register": (256, 256, 3, 44, 32, 1, 22),
    "trader/Door": (1024, 512, 3, 164, 88, 1, 1),
    "trader/Packets": (256, 256, 3, 190, 66, 3, 3),
    "trader/Snacks": (256, 128, 3, 68, 46, 3, 3),
}


def trader_pixels(folder, name, lang, kind):
    """Assemble complete NetImmerse images without installing a font or image library."""
    width, height, channels, y, rows, images, captions = TRADER_BANDS[name]
    if lang not in LANGUAGES or kind + 2 != channels:
        raise ValueError(f"Unexpected Tomb Trader texture {name}.{lang}")
    ext = "rgba" if kind == 2 else "rgb"
    base = (folder / f"{name}.{ext}").read_bytes()
    text = (folder / f"{name}.{lang}.band.{ext}").read_bytes()
    stride = width * channels
    size, offset, length = height * stride, y * stride, rows * stride
    if len(base) != size * images or len(text) != length * captions:
        raise ValueError(f"Invalid Tomb Trader texture size in {name}.{lang}")
    result = bytearray(base * (max(images, captions) // images))
    for i in range(max(images, captions)):
        start = i * size + offset
        band = (i % captions) * length
        result[start:start+length] = text[band:band+length]
    return bytes(result)


# Both editions have these same NiTriShape records. The lettering on a
# double-sided surface otherwise reads backwards through the back of the
# mesh. Record ID -> payload length, first UV, vertices, mapping, SHA-256.
SHOP_UVS = {
    # Door and the three sides of the postcard carousel.
    0x06990370: (528, 336, 8, "split", "5030ed8e75d111b55195002e4fdaad0947131b383d76f83acc2f284f2280e46a"),
    0x0699beb0: (532, 340, 8, "split", "c62dce1d50ef396db9a0e72bf545faae563b06798c907ab822844a3c6c63bd51"),
    0x00f5ed70: (532, 340, 8, "split", "320fdb730c6cc18c60c419288080ff31246d036f73616f8dd29853946ca860ff"),
    0x069a94b0: (532, 340, 8, "split", "f60de0179ca905d83c67487153546e0a8d01cd9d4e343f3965198e133a88840e"),
    # Inward-facing wood visible through the two gaps in the folding stand.
    0x05d81ec0: (528, 384, 4, "wood", "95922a218f6500902a2cb9e10d052d4108a7825262b24b192b81bfb9efee6f4f"),
    0x05d774d0: (528, 384, 4, "wood", "843443eced05db2046720297366b177f958faca71a15e0a30c633de1b6ee94df"),
    # Shop name, poster display, crisps and two discarded ice cream boxes.
    0x0698ab10: (1280, 720, 4, "flip", "26cd4476a3a6d435bfa9c044645c7eb2b75cb2ff71716d714377f1f51dd4f2e6"),
    0x069a1220: (904, 624, 8, "flip", "cef1f4945310c48ea3557ce9fa913e170d51f78f9c1eea107d03ccfbd0ceab04"),
    0x069a16a0: (904, 624, 8, "flip", "4ac26eaaf101ee1b95d9f3ca76bf73a406c03e248c033d64bf1c6da9f808d673"),
    0x069a72c0: (716, 432, 12, "flip", "756d3b47e7fd79539495969f61b66fe5430ef88f0a91dde9beeda2cb133243e7"),
    0x069956a0: (344, 244, 4, "flip", "953503c54fea24cf85ac52700ed285f17363ad256e97f5f6eeb6355193dcfd5a"),
    0x06983cf0: (344, 244, 4, "flip", "2c529b321f802bd629fa4dd9d0cb4f016656f69148730e3e6a20e10c2382a26c"),
}


def shop_lettering(source):
    """Remap just the printed faces. Keep positions, normals and indices intact."""
    data = bytearray(source)
    remaining = set(SHOP_UVS)
    for record in re.finditer(rb"\x0a\0\0\0NiTriShape(.{4})", source, re.DOTALL):
        key = int.from_bytes(record[1], "little")
        if key not in SHOP_UVS:
            continue
        start = record.end()
        length, offset, count, mapping, digest = SHOP_UVS[key]
        if key not in remaining or hashlib.sha256(source[start:start+length]).hexdigest() != digest:
            raise ValueError(f"Unrecognized Tomb Trader surface {key:08x}")
        remaining.remove(key)
        for i in range(count):
            # Each texture coordinate occupies three floats in this NIF.
            pos = start + offset + i*12
            u, v = struct.unpack_from("<ff", source, pos)
            if mapping == "split":
                # The equal halves differ only in the orientation of the text.
                u = (u + i//4) / 2
            elif mapping == "wood":
                v = 0.02 + 0.09*v  # Unprinted margin above the logo.
            else:
                u = 1 - u
            struct.pack_into("<ff", data, pos, u, v)
    if remaining:
        raise ValueError("Missing Tomb Trader surfaces")
    return bytes(data)
