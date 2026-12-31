"""Temple arcades, pyramid and roof furnishings in the outdoor scene and flyby."""
import struct

from surfaces import surfaces
from trader import SHOPKEEPER


# Original width, height and pixel digest, then HD asset, dimensions and
# frame in the packed file. Identical images in both releases share an entry.
SUMMIT = (
    # Arcade supports and carved lintels
    (32, 64, "57588b470b1a86dd1a3fcf4591728e3bd93897b761f42dc51af9c62c7464a75b", "summit/ArcadeColumns", 512, 1024, 0),
    (32, 64, "e804ffddbdfc6366af17e069fba56c6b63290db5e98b61599f2dbd64117c0e93", "summit/ArcadeColumns", 512, 1024, 1),
    (128, 32, "ade40634dc6bb759dce32a0eaa5e4841acdc6eae0a86a70de5a05b8a9b964959", "summit/ArcadeBeam", 1024, 256, 0),
    (32, 128, "08ef8f78f4637991f7b4fa1b2630c87c44a6201c9c404f577197ac0f0bddd13a", "summit/ArcadeCeiling", 256, 1024, 0),
    (64, 32, "664da968d41097056c81b331f99c4ebc2fd459767cb505c214297eedf4bc1d4d", "summit/ArcadeFrieze", 1024, 512, 0),
    (64, 32, "44eb7c0d640e2efeea0247df98df930f4f3436920929bbc2e9103c921cddada0", "summit/ArcadeFrieze", 1024, 512, 1),
    (32, 64, "876922b2254c8f4b55a8310463cc4b57b33a5c66dcd98b9270b7b90cb724efb7", "summit/ArcadeDoor", 512, 1024, 0),
    (32, 64, "21492705ab21b204a25f5553aa54b18d729683bc211baaa1fc84c12058e1a911", "summit/ArcadeDoor", 512, 1024, 1),
    # Pyramid masonry and summit paving
    (64, 32, "db28dffb1afa41ae97be4eac17215eebadbf4555cc58006fcfd4f1cf77b9e424", "summit/PyramidLedges", 1024, 512, 0),
    (64, 32, "a3e268c61bc110e0def1b30e6698f1df90e4bcd543df692408cce51dfed54df5", "summit/PyramidLedges", 1024, 512, 1),
    (256, 256, "aeb6fd36b03d9cd68dfb521bd7e61d4aaaa71edbbe0970636168b6ef7f984840", "summit/PyramidFace", 1024, 1024, 0),
    (64, 64, "816b82cfcb30bd9d3ff6b733f50eebaf8dcd3bbc674c8f9a4e3b775585b823a8", "summit/SummitPaving", 1024, 1024, 0),
    (64, 64, "8ef886bf33e1fe7b3d0af9b4756747ec04c9ee6117b10840a8d06b9ac7fa1f99", "summit/SummitLanding", 1024, 1024, 0),
    # Bell, telescope and shaft lining
    (32, 32, "938bfd8b7710a48d1fb7440e1c5242c193eeb736b55763cd81faa2dff16ba1df", "summit/SummitBell", 512, 512, 0),
    (32, 32, "715dd1228e417c05c6d63f33a004865173072695147d6169a9b6e2cd985d42ae", "summit/BellCarving", 512, 512, 0),
    (64, 64, "c58424929ca48428475e3783f8a5a390c3557dafc785c9c198733d139353b3d4", "summit/BellCarving", 512, 512, 1),
    (32, 32, "12ac95657adce66ffdce22dc78cb24b76cc6c4d7709c1aaf620ffe7b104c38df", "summit/ScopeMetal", 512, 512, 0),
    (32, 32, "e52d3011fbce4872e35d4b4b80fcd795f6919b80c91de4c125e663bc96803f75", "summit/ScopeMetal", 512, 512, 1),
    (128, 128, "0e863c7af631816ac4dadec974334805db5b9b0a55b06a0afb449d9224276224", "summit/ScopeLens", 512, 512, 0),
    (32, 64, "09441581490ee7902650f581fbf5455bbee3d4987467ee10333be78f980bf425", "summit/SummitTimber", 256, 512, 0),
    (32, 64, "375b2f0b9ad66631459898bbb4dfeaf803d03efdd86b5e9bf54072c282a90e0a", "summit/SummitTimber", 256, 512, 1),
    # The chamber seen through the skylight
    (16, 32, "b8d3e022babd6100fa678b95394705ecde384d0cb8d688ad741982fc5ce20e13", "summit/Lever", 128, 256, 0),
    (32, 16, "cfe1d44c0c35451974e06e25101fe3f44ddc84046faa2d3ed170515c4dc746e9", "summit/Socket", 256, 128, 0),
    (64, 128, "43d1373fdf0af62d9817c6da01ff30d8c89c4473becea912b552c8ff06b75829", "summit/ShaftGrille", 256, 512, 0),
    (64, 32, "402dd596e9aba6d7e5237afa5ee597892c8cf5f5d337ab0a575c9ebe2172edbc", "Lintel", 1024, 512, 0),
    (32, 64, "1b768416e78d8eb5bbfc918f70d28ea0f5b552d0b82fb1ac9d2a43a0a138b6b0", "JambTrim", 512, 1024, 0),
    (32, 64, "83fca176ac2be120c934b61a7bf165dca791054e289eda5e5c425a36ec419fc0", "Jamb", 512, 1024, 0),
    (32, 64, "27eb90f772c8ac9258db4062b6c3e10b302311470339e7876eed7b594f2d6b59", "Sandstone", 512, 1024, 0),
    (32, 32, "e9f04654a1b456961db8e8e2a0217398bb6ced49358f93c2b478b5440542d040", "AltarMask", 1024, 1024, 0),
)


# Both the separate bell-ringer and the figure on the roof use the same
# face keys, cloth, hands and sandals. The vendor wears the same sleeves.
BELL_PRIEST = (
    (128, 64, "41599d5afe7dea26ade5720f0daf23e9cc3fbb2457ad89357eafa222721f0157", "summit/RingerFace", 512, 256, 0),
    (128, 64, "4990c08ec63a84ee5a75ae3ab63eee24b60344674216dad2f5c86a757f9cbff3", "summit/RingerFace", 512, 256, 1),
    (128, 64, "0af78fead7cdf8fa2e060dbf58f0c2f3aa587d677ddae309e288dd4f3f220191", "summit/RingerFace", 512, 256, 2),
    (128, 64, "6d6a5da74d8b5a34330a1b10cc4ed33893cebea7b9977c1c7b873685877dcc9d", "summit/RingerFace", 512, 256, 3),
    (128, 64, "0c6f81344e11c48a3a1228795b3bc91c4651766e24d6d29bb83ff36fb37e83d9", "summit/RingerFace", 512, 256, 4),
    (128, 64, "7e5c9f52d54e1099b62a16c24be484472a6baa0932e99330d7c2b415dbc9b027", "summit/RingerFace", 512, 256, 5),
    (128, 64, "87f0caff2388e5786df18824725cc109c6bf10600a7ba6062c8b101cdd7d4888", "summit/RingerFace", 512, 256, 6),
    (128, 64, "ea33377bacc67fbc51e22b963eaca9c8458f534dd9ea31355ff1c0d6890f06a2", "summit/RingerFace", 512, 256, 7),
    (128, 64, "20e5584d22a86f4b122d91b458a59e9e4c75d47ebb3cf85919b142aa6da87aed", "summit/RingerFace", 512, 256, 8),
    (128, 64, "0a88bcc677bdeed682e2bf31c4b3b5804a0a3bd3da89437cf5208d79b21ed5b4", "summit/RingerFace", 512, 256, 9),
    (128, 64, "1699760c6cdbd186dc8ae3e5b88437b24b2f0cd5b8c71dd9ee9ff01a9f7ab1e1", "summit/RingerFace", 512, 256, 10),
    (64, 128, "ebe6ebb173af69006eea33b99f50f60aee36ad5bdbae6b48611f3a0d54e5634c", "summit/RingerRobe", 256, 512, 0),
    (64, 128, "17c42fc79f554bf5f650041c74eb18247f95651c9bb08f8d07a670051c6e35a8", "summit/RingerRobe", 256, 512, 1),
    (64, 128, "8780657289db3d6ed2d096743ead3b41ed1f6aaa44c1d1adc002caaf3bf0ebb4", "summit/RingerRobe", 256, 512, 2),
    (64, 64, "92144d24522238c69b481c926cf59963e1163d50c0978739b4a241e345c1b2bc", "summit/RingerTrim", 256, 256, 0),
    (64, 64, "572df43ecea7593e2f5ee477ab77d2633e17b9d17de9ae5bfb301704af98150b", "summit/RingerTrim", 256, 256, 1),
    (64, 64, "bab222c6c055d1ecfba9cd77bf3ab0642817eabbb532f7f7952f94317c1d6670", "summit/RingerTrim", 256, 256, 2),
    (64, 64, "eb853634e5c8e2b42b1c10029af7780f413a79164f26ea930443269004b2118d", "summit/RingerTrim", 256, 256, 3),
    (64, 32, "5aba20b0474f6d0ceb7dd1383c2503fecd4d00888235cf8a530b7b7368642b98", "summit/RingerDetails", 256, 128, 0),
    (64, 32, "bb4358813daff87359a2d5c75d53c6ce87d03c15581d16756435c6dee26f672a", "summit/RingerDetails", 256, 128, 1),
    (64, 32, "fc18c1dfd5ae754441d9f5e6fa712d00637be0fdb7e2f47c17d8c56492c384b8", "summit/RingerDetails", 256, 128, 2),
    (64, 32, "cdec1f5ff7b3c945ea8eab8124d771a0aede269718ef7aa0ea3751bf519d0956", "summit/RingerDetails", 256, 128, 3),
) + tuple(t for t in SHOPKEEPER if t[3] == "trader/Hands"
          or (t[3] == "trader/Fabric" and t[6] < 5)
          or (t[3] == "trader/Profile" and t[6] < 2))

BELL_COPIES = {BELL_PRIEST[i][2]: 2 for i in (0, 1, 3, 6, 10)}

# Only the animated model carries the mallet and the moving bell.
MALLET = (
    (64, 64, "e677358d695a25905802751d8eaa5856216d38cc78193836f6cf1b0f8b27a366", "summit/SummitBell", 512, 512, 0),
    (64, 64, "458495d0907c8379002a5c0578c73c2a6ef95185f0959bee68abf96f0fb2a14f", "summit/MalletHead", 512, 512, 0),
    (64, 64, "a41addcdcbc351d4be193a85d65d6490af209c79b5ef40b3d84cc6195891a224", "summit/MalletHead", 512, 512, 1),
    (64, 128, "83f3fc3f6aa6edc1dbc2b2a866cfff6a6246d1425e73f69e05c36675eb08080d", "summit/MalletGrip", 256, 512, 0),
    (64, 128, "0c25f47be342804c10af0e1a1c762be9db2b0acf51f2827e5377b09b74ac9714", "summit/SummitTimber", 256, 512, 1),
)


# Each slope is a single quad with 4 three-float texture coordinates.
# Record ID, payload length, number of treads and SHA-256.
# Both lower pairs are much wider than the two upper flights. Use one tread
# per ~34 world units along the slope, as on the stairs to the peach tree.
FLIGHTS = {
    0x05d95de0: (340, 26, "e01de2bbadb7e9288fe01b41fbbc4487f5e3409b71b11023c78435d74e1ead58"),
    0x05d924a0: (340, 26, "9f4883d03f66b4ab0ebc0f68a23a4fd653b00522be41805bcfb351ef25fdd13b"),
    0x05d9ed60: (340, 23, "6a57caf9945ca9d70517abb00feeea2476f3288bb4c3cf9e1bea7b12f0aafc70"),
    0x06a4a940: (340, 15, "85ce03506dcd5fc4f2494919d27968edac73e717dc5295563872ab5c4b567fc4"),
    0x00c88f20: (340, 38, "45b9bc19a915483df1919ed7feacd33d1ec5c486afff9b5ffddb72d38e183b53"),
    0x05d99900: (340, 23, "2053128b6a770a17b4f9cf2d1396e7db0d8ea5bd69e115f768e464240110133e"),
}


# The flyby uses the same six slopes in a separate model. The entries
# correspond to FLIGHTS above, but each mesh omits the 13-byte name.
FLYBY_FLIGHTS = {
    0x011e0d50: (327, 26, "4314b7ec4535e3d560647323998365ff79b5745a4abb2427e9f1d106feb1bb36"),
    0x00ea70e8: (327, 26, "eca112e8c3ceab797998a26913874ee51406ba294d2a25a7ac816721f175740b"),
    0x01432188: (327, 23, "f8467e476dab24f1b569b974bed35fa55314d82c406c8bcd57758d4bdc17467a"),
    0x01012230: (327, 15, "747d64c47aab53c2dfde634496b4feb85b62aaa2f1693ce50fd79f62218d9d6c"),
    0x00f43400: (327, 38, "349770e65f8660eb1daf27d9c129f1e8dfe81c8887052b0b03cc0a2e1b229022"),
    0x00e8d910: (327, 23, "95ce4fc5980cd3caadf8ae0baad32ce8222c38d2d75b9194f0ba5511ebecbb24"),
}


# The cliff facing the telescope turns twice in a very narrow strip.
# The original projection flattens two triangles nearly to a line. Spread
# the rock over those corners along the arc seen from the bell platform.
# The opposite side of the second corner uses separate vertices 92 and 93.
CLIFF = {
    0x05d84150: (8650, 3624, "3f85248bc4e1282075db3df1226b517736473e611ad89ad47ce63721910d69f4"),
}
CLIFF_UV = (
    (61, -6.58, .585), (62, -7.02, .920), (63, -7.15, .823),
    (64, -6.44, .706), (65, -6.08, .940), (66, -6.54, .545),
    (67, -7.94, .584), (68, -4.58, .910), (70, -6.29, .650),
    (76, -5.05, .311), (77, -6.66, .470), (78, -6.12, .291),
    (80, -6.95, .285), (82, -5.18, .000), (84, -6.22, .000),
    (85, -6.94, .000), (92,   .58, .650), (93,  2.28, .577),
)


def _map_steps(source, flights, offset, label):
    data = bytearray(source)
    # Each vertex has U, V and a third float that must survive the edit. On every
    # flight the vertices with negative V form the high end of the ramp.
    for start, (count,) in surfaces(source, flights, label):
        for i in range(4):
            pos = start + offset + 12*i
            u, v = struct.unpack_from("<ff", source, pos)
            # The pyramid already has separate rails. Sample only the
            # treads between the two curbs painted on TreeStair.
            u = 0.075 if u < 0.5 else 0.925
            v = 0.0 if v < 0.0 else count / 4.0
            struct.pack_into("<ff", data, pos, u, v)
    return data


def flyby_steps(source):
    """Fit the playable temple's treads between the flyby's existing rails."""
    return bytes(_map_steps(source, FLYBY_FLIGHTS, 227, "flyby stair"))


def summit_mapping(source, *, cliff=False):
    """Map the pyramid steps and optional HD cliff without moving geometry."""
    data = _map_steps(source, FLIGHTS, 240, "temple stair")
    if cliff:
        for start, (offset,) in surfaces(source, CLIFF, "temple cliff"):
            for i, u, v in CLIFF_UV:
                struct.pack_into("<ff", data, start + offset + 12*i, u, v)
    return bytes(data)
