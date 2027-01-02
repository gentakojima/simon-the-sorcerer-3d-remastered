"""The Gnome Firing Contest at Acre Gap, mod 096."""
import struct

from localization import LANGUAGES
from surfaces import surfaces


# Original dimensions and pixel digest, HD sheet, size and frame.
# The numbered frames match the script's TextureIndex values.
ACRE_GAP = (
    # Entrance, pickets and perimeter fence
    (32, 32, "6c72c30815cbd05a6943bc76c389d7a245323989be2cc2ee8f7f9b47f717bad7", "acre/Pickets", 512, 512, 0),
    (64, 64, "9b122972cef8118b7502eba0a24eeb35554e645208ec89feba42defa9040a0d2", "acre/Boundary", 1024, 1024, 0),
    (32, 16, "037402be3bef1c23f722ea8fd5480a7af2a30b1c0c0b85bab19faa059372a272", "acre/Bunting", 512, 256, 0),
    (32, 64, "b9ae1098070e9e86e74b6540036f79fba29f1d4b74c1c5a51077e8f8043624b7", "acre/WhitePost", 256, 512, 0),
    (64, 32, "5110232ed86e2ee9a119d626ae223d991f3990a6b6e7263aa13dbeefd89c40a7", "acre/WhiteBoard", 512, 256, 0),
    # The two banners share one image. The target has a separate back.
    (64, 32, "fe62f8949d3857215dfe4038b71e06594ad381cc816d171d98dc68131446a9c7", "acre/Banner", 1024, 1024, 0),
    (32, 32, "68657504f4d36f83cc8d0dcd5cd3e640694cca2a071c78bf84ce74321e783d2a", "acre/Bullseye", 512, 512, 0),
    (32, 32, "8f0d09552a16c60f27987cee5fac4ed358dc1b2387475cc177a7bfb1a395bc03", "acre/Bullseye", 512, 512, 1),
    # Judge's stand, scores and loudspeaker
    (32, 32, "7d67f8fb25be8b522ca454fbc161a1ecdd1e52722e0454fe48a3de56e968ddcd", "acre/Scores", 512, 256, 0),
    (128, 64, "995f635dd4a56b4bec5bf9af30d2d8f387ea64623b89bc05f9b49a95e3b60535", "acre/Standings", 1024, 512, 0),
    (128, 64, "01b9b4119646d2be17964d219d6b5aeb80b06f70654899eecb64dda166780b69", "acre/Standings", 1024, 512, 1),
    (128, 64, "4737a11a44e386fa8f8b050a5ef8914ad38de78cb6c8cea9253680cd83755512", "acre/Standings", 1024, 512, 2),
    (128, 64, "335fb9c94d949af10c49f2685575271ba2fa40f3ec5623a822ab438932a6eb6a", "acre/Standings", 1024, 512, 3),
    (128, 64, "7e608d3fba00e61029e0d85eedff25c7cd166c97257f078c5044cc09a5c42d51", "acre/Standings", 1024, 512, 4),
    (32, 32, "20493aa3ba4edc8dba35b7ecf3177965b7234cb1bdd2a611a05bdb694460964e", "acre/Frame", 256, 256, 0),
    (32, 16, "c672937a427525b9577fd3c37f74210f23c796ab0f5e9492d54ff91aa2f0c27f", "acre/Seat", 256, 128, 0),
    (32, 32, "62533b87e05705c0ac6093ddc83692b2f4ab638837fa4e6fa6516563d2e75745", "acre/Judge", 256, 256, 0),
    (32, 32, "6c6ad5142db429564ddb71fe42a32cedab7101f17b3d2b1344cf50ceee759da0", "acre/Judge", 256, 256, 1),
    (16, 16, "9bb6ea1e5163d1d13ad883b16c2cb50d4ac78846afda534e315932112d414065", "acre/Judge", 256, 256, 2),
    (16, 32, "6ce4639dd379a1fba4fae2ece4852da5b1544ec65f90b738b7222ca7d312306c", "acre/Horn", 128, 256, 0),
    # Tent poles, guy ropes and stakes
    (16, 16, "297f1495c8b7cf0b5c220ab78b033bbef81de2c352c98dae077936493cda9eff", "acre/Stake", 128, 128, 0),
    (8, 8, "ceac564227d5e0d1298779e66effc4e0d4a89a93567c5b16eb11c78553eac14f", "acre/Stake", 128, 128, 1),
    (16, 32, "428114f575bf3b8086a48351f699718605d157407241a31fa1084d268070b7f0", "acre/Post", 256, 512, 0),
    (8, 32, "4e2b7b33e1042242093e590398bbdfce5ab99e2b9db6bbfd35aa088efad192f9", "acre/Rope", 64, 256, 0),
    # Lord Fnah's ivory tent and the Fragmaster's field tent
    (64, 64, "3843572f9d87f40501c9016cc138f7f23e2dde0ef721693e257b8914bdc3416b", "acre/IvoryTent", 512, 512, 0),
    (64, 64, "6376a653c18538740e5c9430177ec058440d3bb59d482e2b1504db0dde997cc1", "acre/IvoryTent", 512, 512, 1),
    (64, 64, "dff95aa2206c7dd4e492e9822f06638efcf48422fd4e443606567fa8ff61e7c9", "acre/IvoryTent", 512, 512, 2),
    (64, 64, "a0cdf766ea03f40bcfccfe2ba428501df3149cdf0a31ef80cfbd62e137903fd9", "acre/IvoryTent", 512, 512, 3),
    (64, 32, "77cce690853a68b9fc3c42c87d5ac356300f8ddb921a0ef5e32fdafc249673c0", "acre/IvoryCanvas", 512, 256, 0),
    (32, 64, "36fd1194db3dc2d21db035f60dd1b7225ab427a011f601eb41cfae4f173100fb", "acre/Awning", 256, 512, 0),
    (64, 32, "c53b6f5242d06a4e8f3e54a25b72de1b18e32db2b488d1bc2e310f656b72e28d", "acre/FieldTent", 1024, 512, 0),
    (64, 32, "8723b1a6cc4a5e20575623f9ff4e7f58b050412c9556989c040d3b3d4db532f3", "acre/FieldTent", 1024, 512, 1),
    (32, 32, "bff259b7856f8610e63cd280dc274bd7121f8cbaff4141d032caf12782b801aa", "acre/Vent", 512, 512, 0),
    # Trophy pavilion
    (128, 64, "316a0ec7337246d3f13efccb53ce11ce346fe9151089b3851d04ed81ee6fe9a9", "acre/Pavilion", 1024, 512, 0),
    (128, 64, "079c6b4b2b4c65eeff7b044205c9c87210e6e6e1678991b7f40da27f28740dc1", "acre/Pavilion", 1024, 512, 1),
    (64, 64, "666744bcd9399282de85a68100adc5c8834612880ec3c11646cf11c7d8488b95", "acre/Canopy", 512, 512, 0),
    (64, 64, "d1145021dc311baaa363902e2493ff0ae6beffcc7e099311fd0eb26c259fbfc9", "acre/Canopy", 512, 512, 1),
    (64, 64, "3decd0d3f4a20f7d8a02282805ff7e334176b4c2ea184013b1367ed69ecb6fa1", "acre/Canopy", 512, 512, 2),
    (64, 64, "bc7abda04c454ba63b50638048f1de62ef27e8bd1d7422e711a62eb24ac9d7e9", "acre/Canopy", 512, 512, 3),
    (64, 32, "2937cf67f39c2719daf15746a2f2c92d62024b75a1869c9f81f41783327798cb", "acre/Canvas", 512, 256, 0),
    (64, 16, "9ccc34db2d7a71f61170890da0c50ac3cb23b2b0c57b1dc87f340e3f2555f429", "acre/Valance", 512, 128, 0),
    # The clerk's desk and the prizes inside the pavilion
    (32, 32, "060ba3aa517aa33a3313c69cb1c44793426d3c95de941b3f10ceab44ff05ae34", "acre/Crate", 512, 512, 0),
    (32, 32, "87bb68be088ccff0d1a98640d620a7750d2d8d7da73eacaf5de041eea2134711", "acre/Counter", 256, 256, 0),
    (16, 16, "3d4e739185e90071fb6c2e113ffa86f67fd80ee02af0cc73c6e1e600ffa60e7e", "acre/Counter", 256, 256, 1),
    (32, 64, "26e60ae56e2383c789ea707bb83ab4d08baad41d12530c02036ee58fe6e0939b", "acre/Planks", 256, 512, 0),
    (32, 64, "51a292bb7292751efcf3187085495495db107d94b70d50c0811353ecfc7e926b", "acre/Plinth", 256, 512, 0),
    (32, 64, "18f34ce0e456b940cec255cdf971e239950e2b4d7f8a28194db9018b1758cd25", "acre/Plinth", 256, 512, 1),
    (64, 64, "21ffabf2d81ba6f8430d7f7b76cc96901fe9cd9c09e8945e8056bcf0e10da2b1", "acre/Trophy", 512, 512, 0),
    (32, 64, "375b2f0b9ad66631459898bbb4dfeaf803d03efdd86b5e9bf54072c282a90e0a", "summit/SummitTimber", 256, 512, 1),
    (64, 64, "5aedd6edda15528e73758204175669ae5dde82c770396b509fe759e8cff4ddae", "acre/Register", 256, 256, 0),
    (16, 16, "b1ca39b07216f831d5a20d523d1c04337915bb756fafe82b63a1892651155de4", "acre/Register", 256, 256, 1),
    (8, 8, "69d796655385caf42999cdf1b65aab9b3d25dd7204fd9ca26700e9447fc46939", "acre/Ink", 128, 128, 0),
    (8, 8, "2dbeedaa92a2704f7e73c5e8ecb72dbe34f1c1a50a09fb3514cfeb56d7d899c0", "acre/Ink", 128, 128, 1),
    (8, 8, "2ae09ee78f3f09d007657fe2ab7746d7dcb806a8eb7f12b4f640803d5c566ae7", "acre/Ink", 128, 128, 2),
    (4, 4, "aa236283df49f0fbe6054edb21cab3d1eb16b68a8ae4fe54752a18ec46ca375e", "acre/Ink", 128, 128, 3),
)

ACRE_LETTERING = ("acre/Banner", "acre/Scores", "acre/Standings")

# A spoon in the booth and the telescope on the jetty have identical wood.
# Select just the spoon. The jetty is outside the contest grounds.
ACRE_IMAGES = {("summit/SummitTimber", 1): 0x081f5100}

# The two signs share an image but face opposite ways. Use one half of
# the sheet for each so the bullseye leaves the text legible.
# Payload length, first vertex on the back, atlas row and SHA-256.
BANNERS = {
    0x081fab10: (704, 4, 0, "80a13c8aa5c5298b94ee33a9436a0a77341d9b70499ee36e2713930493690aaa"),
    0x0821d960: (704, 0, 1, "ef560a256c13d5e15f9da3dbbd6b237b0d3c1141908c8dd2d2e66af5fb01464b"),
}


def banner_lettering(source):
    """Keep the lettering readable on both sides of each contest sign."""
    data = bytearray(source)
    for start, (back, row) in surfaces(source, BANNERS, "Acre Gap banner"):
        for i in range(8):
            # The verified payload starts after the four-byte shape ID.
            pos = start + 336 + 12*i
            u, v = struct.unpack_from("<ff", source, pos)
            if back <= i < back+4:
                u = 1-u
            struct.pack_into("<ff", data, pos, u, (v+row)/2)
    return bytes(data)


def standings(folder, lang, kind, *, spanish_revision=False):
    """Reconstruct five boards. Only the third line changes on registration."""
    if lang not in LANGUAGES or kind != 1:
        raise ValueError("Unexpected contest scoreboard format")
    base = (folder / "acre/Standings.rgb").read_bytes()
    answer = (folder / f"acre/Standings.{lang}.band.rgb").read_bytes()
    names = (folder / "acre/Entrants.rgb").read_bytes()
    stride = 1024 * 3
    offset, size = 312 * stride, 112 * stride
    if len(base) != 512 * stride or len(answer) != size or len(names) != 3 * size:
        raise ValueError("Invalid contest scoreboard size")
    if lang == "es" and spanish_revision:
        alias = (folder / "acre/Alias.es.rgb").read_bytes()
        if len(alias) != size:
            raise ValueError("Invalid contest alias size")
        names = names[:size] + alias + names[2*size:]
    lines = answer + names
    result = bytearray(base * 5)
    for i in range(4):
        start = (i+1) * len(base) + offset
        result[start:start+size] = lines[i*size:(i+1)*size]
    return bytes(result)
