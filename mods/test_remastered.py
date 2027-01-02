"""Isolated round-trip and binary compatibility tests for mods 008–115."""
from pathlib import Path
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import acre_gap
import camera_tracks
import configurar
import localization
import plus
import prologue
import remastered
import summit
import trader


@unittest.skipUnless((plus.MODS.parent/"originales/001_sin_snafu/Simon3D.exe").is_file(),
                     "Local GOG executable required")
class Remastered(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name) / "juego"
        shutil.copytree(plus.MODS.parent / "originales/001_sin_snafu", self.juego)
        (self.juego / "Data").mkdir()
        (self.juego / "settings.txt").write_bytes(b"Primary Display Driver\r\n1024 * 768 * 32\r\n")
        self.base = (self.juego / "Simon3D.exe").read_bytes()
        self.cfg = {**plus.INICIAL, "adaptador": False}

    def test_opciones_independientes(self):
        for n in plus.CLAVES:
            plus.instalar(self.juego, n, "aplicar")
            plus.instalar(self.juego, n, "aplicar")
            self.assertTrue(plus.leer(self.juego)[plus.CLAVES[n]])
        for n in reversed(plus.CLAVES):
            plus.instalar(self.juego, n, "revertir")
            self.assertFalse(plus.leer(self.juego)[plus.CLAVES[n]])
        self.assertFalse((self.juego/plus.ARCHIVO).exists())
        with self.assertRaisesRegex(ValueError, "retired"):
            plus.instalar(self.juego, 13, "aplicar")
        for name in ("Settings.sh", "Configurar.sh", "Preview-HD.sh", "Probar-HD.sh", "Play.sh"):
            self.assertFalse(os.path.lexists(self.juego/name))
        self.assertEqual((self.juego/"Simon3D.exe").read_bytes(), self.base)

    def test_remastered_upgrade_and_individual_mods(self):
        self.assertEqual(len(remastered.NAMES),max(plus.CLAVES))
        old=plus.validar_opciones({"journal":True, "fps":False})
        self.assertEqual(old["fps_limit"],60)
        self.assertFalse(old["fps"])
        for number in range(36,len(remastered.NAMES)+1):
            key=plus.CLAVES[number]
            self.assertTrue(old[key])
            self.assertFalse(plus.validar_opciones({"journal":True,key:False})[key])
            self.assertFalse(plus.validar_opciones({})[key])
            mod=configurar.mod(number)
            mod["ejecutar"](self.juego,"aplicar")
            self.assertTrue(plus.leer(self.juego)[key])
            mod["ejecutar"](self.juego,"revertir")
            self.assertEqual(plus.leer(self.juego),plus.INICIAL)

    def test_fairy_guide_can_drive_simon_without_other_control_mods(self):
        site=0x2c7b1
        plus.preparar(self.juego,"1280x720",dict(self.cfg,fairy_guide=True))
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertIn(b"s3dfx.dll",exe)
        self.assertEqual(exe[site:site+6],b"\xe8"+struct.pack("<i",0x1b9fc0-site-5)+b"\x90")
        self.assertFalse((self.juego/"Data/fairy.nif").exists())
        plus.preparar(self.juego,"1280x720",self.cfg)
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertEqual(exe[site:site+6],self.base[site:site+6])

    def test_fairy_hints_can_run_without_guided_movement(self):
        plus.preparar(self.juego,"1280x720",dict(self.cfg,fairy_hints=True))
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertIn(b"s3dfx.dll",exe)
        self.assertEqual(exe[0x2c7b1:0x2c7b7],self.base[0x2c7b1:0x2c7b7])
        self.assertEqual(list((self.juego/"Data").iterdir()),[])

    def test_inventory_atlases_follow_language_without_changing_original_icons(self):
        self.check_icon_install("inventory_hd", "Inventory", "Butter.rgba")

    def test_world_atlases_follow_language_without_changing_original_icons(self):
        self.check_icon_install("world_icons", "World", "la_wantedposter.rgba")
        self.assertFalse(list(self.juego.glob("Inventory*")))

    def check_icon_install(self, option, prefix, original):
        source = plus.RECURSOS/prefix.lower()
        icons = self.juego/"Icons"
        icons.mkdir()
        (icons/original).write_bytes(b"original")
        self.cfg[option] = True
        plus.preparar(self.juego,"1280x720",dict(self.cfg,hd_textures=False))
        self.assertNotIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())
        self.assertFalse(list(self.juego.glob(prefix+"*")))
        for lang in (None, *plus.LANGUAGES):
            with self.subTest(language=lang or "GOG"):
                if lang:
                    data = ("Steam "+lang).encode()
                    (self.juego/"Data/Data.sim").write_bytes(data)
                    (self.juego/".steam-edition.json").write_text(json.dumps(
                        {"language":lang,"data":hashlib.sha256(data).hexdigest()}))
                plus.preparar(self.juego,"1280x720",self.cfg)
                self.assertIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())
                for name in ("HD.png","HD.txt","Text.txt","Text.png"):
                    asset = f"Text.{lang or 'en'}.png" if name=="Text.png" else name
                    self.assertEqual((self.juego/(prefix+name)).read_bytes(),(source/(prefix+asset)).read_bytes())
        self.assertEqual(len(list(self.juego.glob(prefix+"*"))),4)
        self.assertEqual(list(icons.iterdir()),[icons/original])
        self.assertEqual((icons/original).read_bytes(),b"original")
        self.assertEqual((self.juego/"Simon3D.exe").read_bytes(),self.base)

    def test_hud_assets_and_original_icons(self):
        self.assertEqual(len(plus.HUD_TEXTURES),13)
        self.cfg.update(hud_hd=True,adaptador=True)
        plus.preparar(self.juego,"3440x1440",self.cfg)
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertEqual(len(exe),len(self.base))
        for stem in plus.HUD_TEXTURES:
            path=f"{stem}.rgba"
            original=("icons//"+path+"\0").encode()
            self.assertIn(original,self.base)
            self.assertNotIn(original,exe)
            self.assertIn(("HUD-HD/"+path+"\0").encode(),exe)
            data=(self.juego/"HUD-HD"/path).read_bytes()
            n=128 if stem.startswith("num") else 512
            self.assertEqual(struct.unpack_from(">6H",data),(474,1,3,n,n,4))
            self.assertEqual(len(data),512+n*n*4)
            alpha=data[-n*n:]
            self.assertEqual(min(alpha),0)
            self.assertGreaterEqual(max(alpha),250)
            if n==512:
                self.assertEqual(alpha[n*n//2+n//2],0)
        self.cfg.update(hud_hd=False)
        plus.preparar(self.juego,"1024x768",self.cfg)
        self.assertNotIn(b"HUD-HD/",(self.juego/"SimonPlus.exe").read_bytes())
        self.assertEqual(self.base,(self.juego/"Simon3D.exe").read_bytes())

    def test_action_menu_has_its_own_hud_art(self):
        self.cfg.update(compact_actions=True, hud_hd=False, hd_textures=False)
        plus.preparar(self.juego,"1280x720",self.cfg)
        for src, dst, size in (("Hud.png", "ActionHud.png", (1774,887)),
                               ("ActionInlay.png", "ActionInlay.png", (2172,724))):
            image=(self.juego/dst).read_bytes()
            self.assertEqual(image,(plus.RECURSOS/src).read_bytes())
            self.assertEqual(struct.unpack_from(">II",image,16),size)
        self.assertIn("fairy",(plus.RECURSOS/"world/WorldHD.txt").read_text().splitlines())
        self.assertFalse((self.juego/"HUD-HD").exists())
        self.assertEqual(self.base,(self.juego/"Simon3D.exe").read_bytes())

    def test_silent_loading_only_for_silent_mode(self):
        chapter=configurar.mod(6)["transformar"](self.base,True)
        (self.juego/"Simon3D.exe").write_bytes(chapter)
        (self.juego/"Music").mkdir()
        self.cfg.update(load_silence=True,silencio=True,adaptador=True)
        plus.preparar(self.juego,"1920x1080",self.cfg)
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertEqual(exe[0x44a3d:0x44a3f],b"\x90\x90")
        self.assertEqual(exe[0x47241:0x47250],b"music\\silence\0\0")
        self.assertEqual((self.juego/"Simon3D.exe").read_bytes(),chapter)
        self.assertEqual((self.juego/"Music/silence.mp3").read_bytes(),
                         (plus.RECURSOS.parent/"carga-capitulo/silence.mp3").read_bytes())
        self.cfg.update(silencio=False)
        normal=plus.variante(chapter,"1920x1080",self.cfg,False)
        self.assertEqual(normal[0x44a3d:0x44a3f],b"\x73\x10")
        self.assertEqual(normal[0x47241:0x47250],b"music\\capitulo\0")
        self.assertNotIn(b"music\\silence",plus.variante(self.base,"1920x1080",self.cfg,False))

    def test_short_loading_and_silent_override(self):
        self.assertTrue(plus.validar_opciones({"journal":True})["short_loading"])
        self.assertFalse(plus.validar_opciones({"journal":True,"silencio":True})["short_loading"])
        self.cfg.update(short_loading=True,load_silence=True)
        (self.juego/"Music").mkdir()
        plus.preparar(self.juego,"1280x720",self.cfg)
        short=self.juego/"Music/s3dshort.mp3"
        self.assertEqual(short.read_bytes(),(plus.RECURSOS.parent/"carga-capitulo/short.mp3").read_bytes())
        if shutil.which("ffmpeg"):
            pcm=subprocess.check_output(["ffmpeg","-v","error","-nostdin","-i",short,
                                         "-ar","44100","-ac","2","-f","s16le","-"])
            self.assertTrue(1.2<len(pcm)/176400<1.4 and any(pcm))
        for original in (self.base,configurar.mod(6)["transformar"](self.base,True)):
            audio=plus.variante(original,"1280x720",self.cfg,False)
            self.assertEqual(audio[0x47241:0x47250],b"music\\s3dshort\0")
            # Only the bootstrap (zone and chapter both zero) skips the
            # clip. The subsequent flyby and restoring a save both play it.
            self.assertEqual(audio[0x43fa5:0x43fb5],
                             bytes.fromhex("8a 85 a4 0d 00 00 88 45 74 0a 85 18 10 00 00 c3"))
            self.assertEqual(audio[0x44a3d:0x44a3f],b"\x74\x10")
            muted=plus.variante(original,"1280x720",dict(self.cfg,silencio=True),False)
            self.assertNotIn(b"music\\s3dshort",muted)

    def test_chapter_matches_installed_menu_language(self):
        self.cfg.update(chapter_one=True,chapter_cards=True,menu_hd=True)
        artwork=set()
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                data=("Steam "+lang).encode()
                (self.juego/"Data/Data.sim").write_bytes(data)
                (self.juego/".steam-edition.json").write_text(json.dumps(
                    {"language":lang,"data":hashlib.sha256(data).hexdigest()}))
                plus.preparar(self.juego,"3440x1440",self.cfg)
                suffix="" if lang=="en" else "."+lang
                for stem in ("Chapter1","Chapter2","Chapter3","Chapter4","Chapter5","Chapter6","Menu"):
                    image=(self.juego/f"{stem}HD.png").read_bytes()
                    self.assertEqual(image,(plus.RECURSOS/f"{stem}{suffix}.png").read_bytes())
                    if stem.startswith("Chapter"):
                        size=(2608,1086) if stem=="Chapter1" else (1024,1024)
                        self.assertEqual(struct.unpack_from(">II",image,16),size)
                        artwork.add(hashlib.sha256(image).digest())
                self.assertEqual((self.juego/"Data/Data.sim").read_bytes(),data)
        self.assertEqual(len(artwork),6*len(plus.LANGUAGES))
        (self.juego/".steam-edition.json").unlink()
        (self.juego/"Data/Data.sim").unlink()
        plus.preparar(self.juego,"1280x720",self.cfg)
        self.assertEqual((self.juego/"Chapter1HD.png").read_bytes(),
                         (plus.RECURSOS/"Chapter1.png").read_bytes())

    def test_contest_poster_without_other_scene_mods(self):
        forest=self.juego/"Data/Zone2Forest"
        forest.mkdir()
        name="Z2LOWERLAND.NIF"
        source=(plus.JUEGO/"Data/Zone2Forest"/name).read_bytes()
        (forest/name).write_bytes(source)
        self.cfg["contest_poster"]=True
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                data=("Steam "+lang).encode()
                (self.juego/"Data/Data.sim").write_bytes(data)
                (self.juego/".steam-edition.json").write_text(json.dumps(
                    {"language":lang,"data":hashlib.sha256(data).hexdigest()}))
                plus.preparar(self.juego,"1280x720",self.cfg)
                patched=(forest/"lowerHD.nif").read_bytes()
                poster=(plus.RECURSOS/f"Contest.{lang}.rgb").read_bytes()
                self.assertEqual(len(patched),len(source)-64*128*3+len(poster))
                self.assertEqual(patched.count(poster),1)
                self.assertIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())
                self.assertFalse((forest/"groundsHD.nif").exists())
        self.assertEqual((forest/name).read_bytes(),source)
        self.cfg["hd_textures"]=False
        plus.preparar(self.juego,"1280x720",self.cfg)
        self.assertNotIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())

    def test_tomb_trader_without_other_scene_mods(self):
        forest=self.juego/"Data/Zone2Forest"
        forest.mkdir()
        names=("Z2SUB2TEMPLEGROUNDS.nif","Z2SUB2SOUVENIRPRIEST.nif")
        for name in names:
            shutil.copyfile(plus.JUEGO/"Data/Zone2Forest"/name,forest/name)
        self.cfg["tomb_trader"]=True
        drink=plus.texture_bytes("trader/Drink",1)
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                # The first pass has no Steam marker and should use English.
                if lang!="en":
                    data=("Steam "+lang).encode()
                    (self.juego/"Data/Data.sim").write_bytes(data)
                    (self.juego/".steam-edition.json").write_text(json.dumps(
                        {"language":lang,"data":hashlib.sha256(data).hexdigest()}))
                plus.preparar(self.juego,"1280x720",self.cfg)
                grounds=(forest/"groundsHD.nif").read_bytes()
                board=plus.texture_bytes("trader/Board."+lang,1)
                size=512*1024*3
                self.assertEqual(grounds.count(board[:size]),1)
                self.assertEqual(grounds.count(board[size:]),1)
                self.assertEqual(grounds.count(plus.texture_bytes("trader/Jamb",1)),1)
                self.assertIn(plus.texture_bytes("trader/Cards."+lang,2),grounds)
                self.assertEqual(grounds.count(drink),1)
                self.assertEqual((forest/"vendorHD.nif").read_bytes().count(drink),1)
                self.assertFalse((forest/"lowerHD.nif").exists())
                self.assertIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())
        self.cfg["hd_textures"]=False
        plus.preparar(self.juego,"1280x720",self.cfg)
        self.assertNotIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())
        for name in names:
            self.assertTrue((forest/name).read_bytes()==(plus.JUEGO/"Data/Zone2Forest"/name).read_bytes())

    def test_summit_and_shop_keep_independent_door_materials(self):
        zone=Path("Data/Zone2Forest")
        forest=self.juego/zone
        forest.mkdir()
        names=("Z2SUB2TEMPLEGROUNDS.nif","Z2SUB2BELLPRIEST.nif","Z2SUB2SOUVENIRPRIEST.nif")
        for name in names:
            shutil.copyfile(plus.JUEGO/zone/name,forest/name)
        self.cfg["temple_summit"]=True
        for vendor in (False,True):
            with self.subTest(vendor=vendor):
                self.cfg.update(tomb_trader=vendor,tree_stairs=vendor)
                plus.preparar(self.juego,"1280x720",self.cfg)
                grounds=(forest/"groundsHD.nif").read_bytes()
                ringer=(forest/"ringerHD.nif").read_bytes()
                self.assertEqual((forest/"vendorHD.nif").exists(),vendor)
                self.assertEqual(grounds.count(plus.texture_bytes("TreeStair",1)),1+vendor)
                self.assertTrue(plus.texture_bytes("summit/MalletGrip",1) in ringer)
                self.assertTrue(plus.texture_bytes("summit/SummitPaving",1) in grounds)
                for (sheet,index),image in plus.GROUND_IMAGES.items():
                    # The stock jamb appears twice under two distinct IDs.
                    marker=b"NiRawImageData"+struct.pack("<I",image)
                    start=grounds.index(marker)+len(marker)+8
                    if sheet=="trader/Jamb" and not vendor:
                        self.assertEqual(struct.unpack_from("<3I",grounds,start),(32,64,1))
                        continue
                    self.assertEqual(struct.unpack_from("<3I",grounds,start),(512,1024,1))
                    size=512*1024*3
                    pixels=plus.texture_bytes(sheet,1)
                    self.assertTrue(grounds[start+12:start+12+size]==pixels[index*size:(index+1)*size])
        for name in names:
            self.assertTrue((forest/name).read_bytes()==(plus.JUEGO/zone/name).read_bytes())

    def test_summit_and_contest_change_only_selected_texture_coordinates(self):
        zone=plus.JUEGO/"Data/Zone2Forest"
        for filename,shapes,apply in (
                ("Z2SUB2TEMPLEGROUNDS.nif",summit.FLIGHTS,summit.summit_mapping),
                ("Z2LOWERLAND.NIF",acre_gap.BANNERS,acre_gap.banner_lettering)):
            with self.subTest(model=filename):
                source=(zone/filename).read_bytes()
                mapped=apply(source)
                restored=bytearray(mapped)
                for shape,(_, *parameters, _) in shapes.items():
                    marker=b"NiTriShape"+struct.pack("<I",shape)
                    start=source.index(marker)+len(marker)
                    stairs=shapes is summit.FLIGHTS
                    for i in range(4 if stairs else 8):
                        pos=start+(240 if stairs else 336)+12*i
                        u,v=struct.unpack_from("<ff",source,pos)
                        x,y=struct.unpack_from("<ff",mapped,pos)
                        if stairs:
                            self.assertAlmostEqual(x,.075 if u<.5 else .925)
                            self.assertEqual(4*y,0 if v<0 else parameters[0])
                        else:
                            back,row=parameters
                            self.assertAlmostEqual(abs(u-.5),.4995,places=4)
                            self.assertAlmostEqual(abs(v-.5),.4995,places=4)
                            self.assertAlmostEqual(x,1-u if back<=i<back+4 else u)
                            self.assertAlmostEqual(2*y-row,v,places=6)
                        restored[pos:pos+8]=source[pos:pos+8]
                    if not stairs:
                        # Both outward-facing triangles must read left to
                        # right and sample a single, complete banner.
                        for face in (0,4):
                            off=start+336+12*face
                            (a,b),(c,d),(e,f)=[struct.unpack_from("<ff",mapped,off+12*i)
                                               for i in range(3)]
                            self.assertLess((c-a)*(f-b)-(e-a)*(d-b),-.49)
                            self.assertTrue(all(row/2 <= v <= (row+1)/2 for v in (b,d,f)))
                self.assertTrue(restored==source)
                for invalid in (source[:128], mapped, source+source):
                    with self.assertRaises(ValueError):
                        apply(invalid)

    def test_cliff_mapping_keeps_the_rest_of_the_ravine_intact(self):
        source=(plus.JUEGO/"Data/Zone2Forest/Z2SUB2TEMPLEGROUNDS.nif").read_bytes()
        stairs=summit.summit_mapping(source)
        mapped=summit.summit_mapping(source,cliff=True)
        restored=bytearray(mapped)
        marker=b"NiTriShape"+struct.pack("<I",0x05d84150)
        base=source.index(marker)+len(marker)+3624
        self.assertEqual(len({i for i,_,_ in summit.CLIFF_UV}),18)
        for i,u,v in summit.CLIFF_UV:
            p=base+12*i
            self.assertEqual(mapped[p:p+8],struct.pack("<ff",u,v))
            restored[p:p+8]=source[p:p+8]
        self.assertEqual(restored,stairs)
        # Both pinched faces need more texture area without reversing them.
        def area(data,vertices):
            (x,y),(a,b),(c,d)=[struct.unpack_from("<ff",data,base+12*i) for i in vertices]
            return (a-x)*(d-y)-(c-x)*(b-y)
        for face in ((66,67,77),(92,89,93)):
            self.assertGreater(area(mapped,face),2*area(source,face))
        invalid=bytearray(source)
        invalid[base]^=1
        with self.assertRaises(ValueError):
            summit.summit_mapping(invalid,cliff=True)

    def test_acre_gap_keeps_the_poster_and_the_jetty_independent(self):
        forest=self.juego/"Data/Zone2Forest"
        forest.mkdir()
        original=plus.JUEGO/"Data/Zone2Forest/Z2LOWERLAND.NIF"
        shutil.copyfile(original,forest/original.name)
        original_bytes=original.read_bytes()
        self.cfg["acre_gap"]=True
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                data=("Steam "+lang).encode()
                (self.juego/"Data/Data.sim").write_bytes(data)
                (self.juego/".steam-edition.json").write_text(json.dumps(
                    {"language":lang,"data":hashlib.sha256(data).hexdigest()}))
                self.cfg["contest_poster"]=lang!="en"
                plus.preparar(self.juego,"1280x720",self.cfg)
                lower=(forest/"lowerHD.nif").read_bytes()
                self.assertTrue(plus.texture_bytes("acre/Banner."+lang,1) in lower)
                self.assertTrue(plus.texture_bytes("acre/Scores."+lang,1) in lower)
                self.assertEqual(plus.texture_bytes("Contest."+lang,1) in lower,lang!="en")
                # The NIF contains two identical pieces of wood. The telescope
                # on the jetty must keep the original even with 096 enabled.
                marker=b"NiRawImageData"+struct.pack("<I",0x081b4b50)
                a,b=original_bytes.index(marker),lower.index(marker)
                size=len(marker)+20+32*64*3
                self.assertTrue(original_bytes[a:a+size]==lower[b:b+size])
                self.assertFalse((forest/"groundsHD.nif").exists())
        self.assertTrue((forest/original.name).read_bytes()==original_bytes)

    def test_shop_lettering_changes_only_selected_uvs(self):
        source=(plus.JUEGO/"Data/Zone2Forest/Z2SUB2TEMPLEGROUNDS.nif").read_bytes()
        mapped=trader.shop_lettering(source)
        restored=bytearray(mapped)
        for shape,(_,offset,count,kind,_) in trader.SHOP_UVS.items():
            marker=b"\x0a\0\0\0NiTriShape"+struct.pack("<I",shape)
            base=source.index(marker)+len(marker)+offset
            for i in range(count):
                pos=base+12*i+(4 if kind=="wood" else 0)
                old=struct.unpack_from("<f",source,pos)[0]
                new=struct.unpack_from("<f",mapped,pos)[0]
                if kind=="split":
                    self.assertAlmostEqual(new*2-i//4,old,places=6)
                elif kind=="wood":
                    self.assertTrue(0<new<.12)
                else:
                    self.assertAlmostEqual(new+old,1,places=6)
                restored[pos:pos+4]=source[pos:pos+4]
        self.assertTrue(restored==source)
        with self.assertRaises(ValueError):
            trader.shop_lettering(mapped)
        with self.assertRaises(ValueError):
            trader.shop_lettering(source[:128])

    def test_temple_interior_is_independent_and_uses_the_installed_language(self):
        temple=self.juego/"Data/Z1Temple"
        temple.mkdir()
        source=(plus.JUEGO/"Data/Z1Temple/tomb.nif").read_bytes()
        (temple/"tomb.nif").write_bytes(source)
        self.cfg["temple_interiors"]=True
        for lang,walls,revision,rebirth in (("en",False,False,None), ("de",True,True,"Sanctum.de"),
                                           ("es",True,True,"Sanctum.es.109"), ("es",True,False,"Sanctum.es")):
            with self.subTest(lang=lang, revision=revision):
                data=("Steam "+lang).encode()
                (self.juego/"Data/Data.sim").write_bytes(data)
                (self.juego/".steam-edition.json").write_text(json.dumps(
                    {"language":lang,"data":hashlib.sha256(data).hexdigest()}))
                self.cfg.update(temple_walls=walls,chamber_es=walls,spanish_revision=revision)
                plus.preparar(self.juego,"1280x720",self.cfg)
                result=(temple/"altarHD.nif").read_bytes()
                for name in ("TempleFaith","TempleDeath","TempleWisdom"):
                    self.assertEqual(result.count(plus.texture_bytes(name+"."+lang,1)),1)
                self.assertEqual(result.count(plus.texture_bytes("RebirthFloor",1)),1)
                self.assertEqual(result.count(plus.texture_bytes("RoomWall",1)),int(walls))
                if rebirth:
                    self.assertEqual(result.count(plus.texture_bytes(rebirth,1)),1)
                self.assertIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())
        self.assertTrue((temple/"tomb.nif").read_bytes()==source)
        self.cfg["hd_textures"]=False
        plus.preparar(self.juego,"1280x720",self.cfg)
        self.assertNotIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())

    def test_arches_alone_redirect_the_flyby(self):
        data=self.juego/"Data"
        fly=data/"Openingflyby"
        fly.mkdir()
        for name in ("Openingflyby.sim","openfly.nif"):
            shutil.copy(plus.JUEGO/"Data/Openingflyby"/name,fly)
        shutil.copy(plus.JUEGO/"Data/Data.sim",data)
        self.cfg["flyby_arches"]=True
        plus.preparar(self.juego,"1280x720",self.cfg)
        patched=(data/"Openingfolio/openfly.nif").read_bytes()
        self.assertEqual(patched,plus.model_textures((fly/"openfly.nif").read_bytes(),
                                                    plus.FLYBY_ARCHES,plus.FLYBY_COPIES))
        self.assertFalse((data/"Z1Temple/altarHD.nif").exists())
        self.assertTrue((fly/"openfly.nif").read_bytes()==(plus.JUEGO/"Data/Openingflyby/openfly.nif").read_bytes())

    def test_camera_only_install_with_art_disabled_and_reverted(self):
        data = self.juego/"Data"
        intro = data/"OpeningScene"
        story = data/"OpeningStory"
        shutil.copytree(plus.JUEGO/"Data"/intro.name,intro)
        temple = data/"Z1Temple"
        temple.mkdir()
        for name in ("Z1Temple.sim","TombFairy.nif"):
            shutil.copy(plus.JUEGO/"Data/Z1Temple"/name,temple)
        shutil.copy(plus.JUEGO/"Data/Data.sim",data)
        script = (intro/"OpeningScene.sim").read_bytes()
        cfg = dict(self.cfg,intro_cameras=True,prologue=True,ceremony=True,
                   flames=True,hd_textures=False)
        plus.preparar(self.juego,"1280x720",cfg)
        exe = (self.juego/"SimonPlus.exe").read_bytes()
        self.assertIn(b"data\\plus.sim",exe)
        self.assertIn(b"s3dfx.dll",exe)
        self.assertEqual(struct.unpack_from("<I",exe,0x278)[0],0xc7480)
        index = data/"CameraMoves/index.txt"
        self.assertEqual(index.read_bytes(),b"Data\\Z1Temple\\TombFairy.nif\n")
        model = (temple/"TombFairy.nif").read_bytes()
        updated = (index.parent/"000.nif").read_bytes()
        self.assertTrue(model!=updated)
        self.assertTrue(updated==camera_tracks.smooth_all(
            model,(temple/"Z1Temple.sim").read_bytes(),model="TombFairy.nif"))
        self.assertEqual((story/"OpeningStory.sim").read_bytes(),script)
        self.assertEqual((story/prologue.CRAWL).read_bytes(),(intro/prologue.CRAWL).read_bytes())
        self.assertFalse((data/"Openingfolio").exists())
        for name in (prologue.PICTURE,prologue.TOWER,prologue.AWAKENING,prologue.TEMPLE):
            source = (intro/name).read_bytes()
            self.assertEqual((story/name).read_bytes(),
                             camera_tracks.smooth(source,camera_tracks.shots(script)))
            self.assertEqual(source,(plus.JUEGO/"Data"/intro.name/name).read_bytes())
        plus.preparar(self.juego,"2560x1080",dict(cfg,camera_clip=True))
        picture = (intro/prologue.PICTURE).read_bytes()
        self.assertEqual((story/prologue.PICTURE).read_bytes(),
                         prologue.scene(picture,prologue.PICTURE,(),None,64/27,
                                        camera_tracks.shots(script)))
        cfg["intro_cameras"] = False
        plus.preparar(self.juego,"1280x720",cfg)
        self.assertEqual((temple/"TombFairy.nif").read_bytes(),model)
        self.assertNotIn(b"s3dfx.dll",(self.juego/"SimonPlus.exe").read_bytes())
        self.assertNotIn(b"data\\plus.sim",(self.juego/"SimonPlus.exe").read_bytes())
        self.assertEqual((data/"Data.sim").read_bytes(),(plus.JUEGO/"Data/Data.sim").read_bytes())

    def test_temple_letters_fit_their_shared_wall_in_every_language(self):
        for wall,row in plus.MURAL_ROWS.items():
            original=(plus.RECURSOS/(wall+".rgb")).read_bytes()
            variants=set()
            for lang in plus.LANGUAGES:
                if wall=="Sanctum" and lang in ("en","es"):
                    continue
                with self.subTest(wall=wall,language=lang):
                    name=wall+"."+lang
                    band=(plus.RECURSOS/(name+".band.rgb")).read_bytes()
                    result=plus.texture_bytes(name,1)
                    start=row*1024*3
                    self.assertEqual(len(result),len(original))
                    self.assertEqual(len(band),128*1024*3)
                    self.assertTrue(result==original[:start]+band+original[start+len(band):])
                    self.assertNotEqual(hashlib.sha256(result).digest(),hashlib.sha256(original).digest())
                    digest=hashlib.sha256(band).digest()
                    self.assertNotIn(digest,variants)
                    variants.add(digest)

    def test_temple_and_gate_only_replace_selected_image_records(self):
        cases=(("Openingflyby/openfly.nif",plus.GATE+plus.GARDEN+plus.PYRAMID+plus.TOWER_SKY+
                plus.CHURCH+plus.RAVINE+plus.FLYBY_ARCHES+plus.directions(plus.INTRO_SIGNS,"de")),
               ("Z1Temple/tomb.nif",plus.ALTAR+plus.TEMPLE_WALLS+plus.directions(plus.TEMPLE_INTERIORS,"es")),
               ("Zone2Forest/Z2LOWERLAND.NIF",plus.RAVINE[:4]+
                plus.directions(plus.FOREST_SIGNS+plus.WELCOME+plus.CONTEST_POSTER+acre_gap.ACRE_GAP,"es")),
               ("Zone2Forest/Z2UPPERLAND.NIF",plus.RAVINE),
               ("simon.nif",plus.SIMON_FACES+plus.SIMON_OUTFIT),
               ("Zone2Forest/Z2SUB2BELLPRIEST.nif",plus.BELL_PRIEST+plus.MALLET),
               ("Zone2Forest/Z2SUB2SOUVENIRPRIEST.nif",plus.SHOPKEEPER),
               ("Zone2Forest/Z2SUB2TEMPLEGROUNDS.nif",
                plus.TREE_FLOOR+plus.TEMPLE_GROUNDS+plus.TREE_STAIRS+plus.JUDAS_HUT+plus.VILLAGE_HUTS+
                plus.RAVINE[1:3]+plus.directions(plus.FOREST_SIGNS+plus.TOMB_TRADER,"ru")))
        for path,changes in cases:
            with self.subTest(path=path):
                source=(plus.JUEGO/"Data"/path).read_bytes()
                self.assertEqual(source,plus.model_textures(source,()))
                repeats={"Z2LOWERLAND.NIF":plus.LOWER_COPIES,"openfly.nif":plus.FLYBY_COPIES,
                         "Z2SUB2BELLPRIEST.nif":plus.BELL_COPIES,
                         "Z2SUB2SOUVENIRPRIEST.nif":plus.SHOPKEEPER_COPIES,
                         "tomb.nif":plus.TEMPLE_COPIES}.get(Path(path).name,{})
                ids={"Z2SUB2TEMPLEGROUNDS.nif":plus.GROUND_IMAGES,
                     "Z2LOWERLAND.NIF":acre_gap.ACRE_IMAGES}.get(Path(path).name,{})
                output=plus.model_textures(source,changes,repeats,ids)
                expected={sha:(a,b,name,index) for _,_,sha,name,a,b,index in changes}
                remaining={sha:repeats.get(sha,plus.FRAME_COPIES.get(sha,1)) for sha in expected}
                pos=other=0
                for block in re.finditer(rb"\x0e\0\0\0NiRawImageData",source):
                    begin=block.end()+12
                    w,h,kind=struct.unpack_from("<3I",source,begin)
                    if kind not in (1,2): continue
                    end=begin+12+w*h*(kind+2)
                    sha=hashlib.sha256(source[begin+12:end]).hexdigest()
                    if sha not in expected: continue
                    a,b,name,index=expected[sha]
                    if (name,index) in ids and struct.unpack_from("<I",source,block.end())[0]!=ids[name,index]:
                        continue
                    remaining[sha]-=1
                    stop=other+begin-pos
                    self.assertTrue(output[other:stop]==source[pos:begin])
                    self.assertEqual(struct.unpack_from("<3I",output,stop),(a,b,kind))
                    size=a*b*(kind+2)
                    rgb=plus.texture_bytes(name,kind)
                    self.assertTrue(output[stop+12:stop+12+size]==rgb[index*size:(index+1)*size])
                    pos,other=end,stop+12+size
                self.assertFalse(any(remaining.values()))
                self.assertTrue(output[other:]==source[pos:])
                with self.assertRaises(ValueError):
                    plus.model_textures(output,changes,repeats,ids)

    def test_mod_012(self):
        data = self.juego / "Data"
        shutil.copy(plus.JUEGO / "Data/Data.sim", data)
        (data / "SaveGames.txt").write_bytes(b"1. Prueba\r\n2. Empty slot\r\n")
        (data / "SimonSaveGame1.sim").write_bytes(b"test")
        self.assertFalse(plus.guardados(self.juego))
        (data / "SimonSaveGame1.esd").write_bytes(b"datos")
        self.assertEqual(plus.guardados(self.juego), [1])
        previo = {p:p.read_bytes() for p in data.iterdir()}
        self.cfg.update(partidas=True)
        args = plus.preparar(self.juego, "1024x768", self.cfg)
        self.assertIn("-snafu", args)
        self.assertEqual(previo, {p:p.read_bytes() for p in previo})
        datos = (data / "plus.sim").read_bytes()
        n = struct.unpack_from("<I", datos)[0]
        offsets = [struct.unpack_from("<I", datos, 4+i*54)[0] for i in range(n)]
        self.assertEqual(offsets, sorted(offsets))
        self.assertEqual(len(datos), offsets[-1])
        self.assertIn(b"data\\plus.sim", (self.juego / "SimonPlus.exe").read_bytes())
        self.assertIn(b"data\\data.sim", plus.variante(self.base, "1024x768", self.cfg, False))

    def test_versiones_y_parches(self):
        for snafu in (False, True):
            if snafu:
                configurar.mod(1)["ejecutar"](self.juego, "aplicar")
            original = (self.juego / "Simon3D.exe").read_bytes()
            for exe in (original, configurar.mod(6)["transformar"](original, True)):
                self.cfg.update(rapido=True, salir=True, raton=True, adaptador=True, silencio=True)
                datos = plus.variante(exe, "1920x1080", self.cfg, False)
                self.assertEqual(len(datos), len(exe))
                self.assertEqual(datos[0x5bc38], 4)
                self.assertIn(b"s3dfx.dll", datos)
                self.assertEqual(datos[0x27851:0x27858], exe[0x27851:0x27858])
                self.assertEqual(datos[0x27858:0x27860], bytes.fromhex("6a 00 ff 15 90 a4 5b 00"))
                self.assertEqual(datos[0x6f087:0x6f089], bytes.fromhex("d9 ee"))
                if exe!=original:
                    self.assertEqual(datos[0x44a3d], 0xeb)
                self.assertEqual(datos, plus.variante(exe, "1920x1080", self.cfg, False))

    def test_ajustes_y_sonido(self):
        for item in (3, 5):
            carpeta = next((plus.MODS.parent / "originales").glob(f"{item:03}_*"))
            shutil.copytree(carpeta, self.juego, dirs_exist_ok=True)
        for escena, carga in (("directo", "capitulo"), ("templo", "silencio"),
                              ("original", "vaso"), ("original", "original")):
            configurar.guardar(self.juego, plus.leer(self.juego), escena, carga)
            cfg, intro, sonido = configurar.detectar(self.juego)
            self.assertEqual((intro, sonido), (escena, carga))
        self.assertEqual(self.base, (self.juego / "Simon3D.exe").read_bytes())

    def test_conservar_ajenos(self):
        with self.assertRaises(ValueError):
            plus.variante(b"modificado", "1024x768", self.cfg, False)
        ajeno = self.juego / plus.ARCHIVO
        ajeno.write_bytes(b'{"opcion":1}')
        with self.assertRaises(ValueError):
            plus.instalar(self.juego, 11, "aplicar")
        self.assertEqual(ajeno.read_bytes(), b'{"opcion":1}')

    def test_lanzamiento(self):
        plus.instalar(self.juego, 8, "aplicar", medida="2560x1080")
        antes = (self.juego/"settings.txt").read_bytes()
        with patch("os.execvp") as ejecutar, patch("os.chdir"), patch.dict("os.environ", WINEPREFIX="/tmp/test/wine"), \
             patch.object(plus, "virtual_mode", side_effect=AssertionError("unexpected registry access")), \
             patch("subprocess.call",side_effect=AssertionError("unexpected subprocess")):
            plus.lanzar(self.juego, "1024x768")
            self.assertEqual(os.environ["SIMON_WINDOW_SIZE"],"2560x1080")
        self.assertEqual(ejecutar.call_args.args[1],["wine","SimonPlus.exe","-snafu"])
        self.assertEqual((self.juego/"settings.txt").read_bytes(), antes)
        self.assertEqual((self.juego/"SimonMod.txt").read_bytes().splitlines()[1], b"2560 * 1080 * 32")
        self.assertEqual((self.juego/"Simon3D.exe").read_bytes(), self.base)

    def test_windowed_windows_launch_with_controller(self):
        plus.instalar(self.juego, 8, "aplicar", medida="3840x2160")
        (self.juego/"SimonMando.exe").touch()
        with patch.object(plus,"WINDOWS",True), patch.dict(os.environ,SIMON_MANDO="1"), \
             patch("subprocess.call",return_value=0) as run:
            plus.lanzar(self.juego,"1024x768")
            self.assertEqual(os.environ["SIMON_WINDOW_SIZE"],"3840x2160")
            run.assert_called_once_with([str(self.juego/"SimonPadPlus.exe"),"SimonPlus.exe","-snafu"],
                                        cwd=self.juego)

    def test_fullscreen_launch_owns_its_window(self):
        plus.instalar(self.juego, 9, "aplicar")
        for enabled in (False, True):
            with self.subTest(controller=enabled), patch("os.execvp") as execute, patch("os.chdir"), \
                 patch.dict(os.environ, WINEPREFIX="/tmp/test/wine", SIMON_MANDO=str(int(enabled))), \
                 patch.object(plus, "monitor", return_value="3440x1440"), \
                 patch.object(plus, "virtual_mode", side_effect=AssertionError("unexpected registry access")):
                (self.juego/"SimonMando.exe").touch()
                plus.lanzar(self.juego, "1024x768")
                self.assertEqual(os.environ["SIMON_WINDOW_SIZE"],"")
                args=execute.call_args.args[1]
                self.assertEqual(args[0], "wine")
                self.assertEqual(args[1], "SimonPadPlus.exe" if enabled else "SimonPlus.exe")
                self.assertIn("SimonPlus.exe", args)
                self.assertNotIn("explorer", args)
                self.assertEqual((self.juego/"SimonMod.txt").read_bytes().splitlines()[1], b"3440 * 1440 * 32")

    def test_monitor_change_uses_a_temporary_window_only_when_needed(self):
        plus.opciones(self.juego,dict(plus.INICIAL,completa=True,resolucion="1600x900",hd=True))
        saved = (self.juego/plus.ARCHIVO).read_bytes()
        for desktop,window in (("3440x1440",""), ("3840x2400",""), ("5120x1440","1600x900"),
                               (None,"1600x900"), ("3440x1440","")):
            with self.subTest(desktop=desktop), patch.dict(os.environ,clear=True), \
                 patch.object(plus,"monitor",return_value=desktop), patch("os.chdir"), \
                 patch("os.execvp"), patch("sys.stderr") as err:
                plus.lanzar(self.juego,"1024x768")
                self.assertEqual(os.environ["SIMON_WINDOW_SIZE"],window)
                self.assertEqual(err.write.called,bool(window))
                line = (window or desktop).replace("x"," * ")+" * 32"
                self.assertEqual((self.juego/"SimonMod.txt").read_text().splitlines()[1],line)
                self.assertEqual((self.juego/plus.ARCHIVO).read_bytes(),saved)

    def test_book_changes_survive_restart(self):
        for item in (3, 5):
            folder = next((plus.MODS.parent / "originales").glob(f"{item:03}_*"))
            shutil.copytree(folder, self.juego, dirs_exist_ok=True)
        plus.instalar(self.juego, 8, "aplicar", medida="1920x1080")
        for item in (16, 17, 18, 19, 20, 21, 108):
            plus.instalar(self.juego, item, "aplicar")
        cfg = plus.leer(self.juego)
        encoded = plus.codificar_libro(self.juego, cfg)
        self.assertEqual(len(encoded), 22)
        self.assertEqual(encoded[14:16], "12")
        pending = self.juego / plus.PENDIENTES
        pending.write_text("--0-----------23--")
        plus.importar_libro(self.juego)
        self.assertFalse(pending.exists())
        cfg = plus.leer(self.juego)
        self.assertEqual(cfg["resolucion"], "1920x1080")
        self.assertFalse(cfg["subtitulos"])
        self.assertTrue(cfg["choices"])
        self.assertEqual((cfg["subtitle_size"], cfg["subtitle_background"]), ("extra", "solid"))
        pending.write_text("--1-----------")  # previous book format
        plus.importar_libro(self.juego)
        self.assertTrue(plus.leer(self.juego)["subtitulos"])
        self.assertEqual(plus.leer(self.juego)["subtitle_size"], "extra")
        for index,value in enumerate((30,45,60,100,230,0)):
            pending.write_text("-"*18+str(index))
            plus.importar_libro(self.juego)
            saved=plus.leer(self.juego)
            self.assertEqual(saved["fps_limit"],value)
            self.assertFalse(saved["fps"])
            self.assertEqual(plus.codificar_libro(self.juego,saved)[18],str(index))
        pending.write_text("-"*17+"1")  # older counter-only book
        plus.importar_libro(self.juego)
        self.assertEqual(plus.leer(self.juego)["fps_limit"],0)
        self.assertTrue(plus.leer(self.juego)["fps"])
        pending.write_text("-"*19+"1")
        plus.importar_libro(self.juego)
        self.assertTrue(plus.leer(self.juego)["run_on_click"])
        self.assertFalse(plus.leer(self.juego)["camera_controls"])
        pending.write_text("-"*20+"1")
        plus.importar_libro(self.juego)
        self.assertEqual(plus.codificar_libro(self.juego,plus.leer(self.juego))[19:],"111")
        pending.write_text("-"*21+"0")
        plus.importar_libro(self.juego)
        self.assertFalse(plus.leer(self.juego)["hd_textures"])
        self.assertFalse(plus.scene_options(plus.leer(self.juego))["inventory_hd"])
        pending.write_text("-"*20+"0")
        plus.importar_libro(self.juego)
        self.assertFalse(plus.leer(self.juego)["hd_textures"])
        pending.write_text("-"*21+"1")
        plus.importar_libro(self.juego)
        self.assertTrue(plus.scene_options(plus.leer(self.juego))["inventory_hd"])
        pending.write_text("-"*18+"6")
        with self.assertRaises(ValueError):
            plus.importar_libro(self.juego)
        self.assertEqual(plus.leer(self.juego)["fps_limit"],0)
        pending.write_text("--------------93--")
        with self.assertRaises(ValueError):
            plus.importar_libro(self.juego)
        self.assertTrue(pending.exists())
        self.assertEqual(plus.leer(self.juego)["subtitle_size"], "extra")

    def test_conversation_routes(self):
        for sub in (False, True):
            for choices in (False, True):
                cfg = dict(self.cfg, subtitulos=sub, choices=choices, adaptador=True)
                exe = plus.variante(self.base, "1920x1080", cfg, False)
                self.assertEqual(len(exe), len(self.base))
                for alloc, init, on in ((0x4295e,0x429c1,sub),(0x42b6d,0x42bb8,sub),
                                        (0x70859,0x708d0,sub),(0x4f3ba,0x4f3fc,choices)):
                    for site, target in ((alloc,0x1b9e00 if on else 0x10efee),
                                         (init,0x1b9e10 if on else 0x32370)):
                        self.assertEqual(site+5+struct.unpack_from("<i",exe,site+1)[0], target)
                self.assertEqual(exe[0x69586]==0xeb, sub)
                self.assertEqual(exe[0x69672]==0xeb, choices)

    def test_credits_and_escape(self):
        for mode, base in (("1280x720",800), ("1920x1080",1024), ("3440x1440",1024)):
            w,h = map(int, mode.split("x"))
            exe = plus.variante(self.base, mode, dict(self.cfg, creditos=True,esc=True),False)
            for pos, dimension in ((0x69661,w),(0x6965b,h)):
                self.assertAlmostEqual(struct.unpack_from("<I",exe,pos)[0]*base/640,dimension/2,delta=1)
            self.assertEqual(exe[0x6b4d4:0x6b4d9],bytes.fromhex("e9 3b 01 00 00"))

    def test_unknown_generated_files_are_preserved(self):
        plus.preparar(self.juego, "1280x720", self.cfg)
        generated = self.juego / "SimonPlus.exe"
        generated.write_bytes(b"custom")
        with self.assertRaises(ValueError):
            plus.preparar(self.juego, "1920x1080", self.cfg)
        self.assertEqual(generated.read_bytes(), b"custom")
        self.assertIn(b"1280 * 720", (self.juego / "SimonMod.txt").read_bytes())


    def test_fast_load_keeps_both_intro_branches(self):
        mod=configurar.mod(5)
        source=(plus.MODS.parent/"originales/005_inicio_directo"/mod["MENU"]).read_bytes()
        for data in (source,mod["modificar"](mod["MENU"],source)):
            quick=plus.fast_load_menu(data)
            self.assertEqual(len(data),len(quick))
            self.assertEqual(sum(a!=b for a,b in zip(data,quick)),1)
            self.assertEqual(quick.count(mod["sim"]("WaitTime 2\n")),1)
            self.assertEqual(plus.fast_load_menu(quick),quick)
            self.assertIn(mod["sim"]("WaitProcedure OpeningStart"),quick)

    def test_journal_preserves_unrelated_scripts(self):
        original=(plus.JUEGO/"Data/Data.sim").read_bytes()
        revised=plus.journal_script(original)
        self.assertNotEqual(original,revised)
        self.assertEqual(len(revised),len(original))
        self.assertEqual(plus.journal_script(revised),revised)
        count=struct.unpack_from("<I",original)[0]
        self.assertEqual(revised[:4+54*count],original[:4+54*count])
        changed=[]
        for i in range(count-1):
            pos=4+i*54
            name=original[pos+4:pos+54].split(b"\0",1)[0].lower()
            a,b=(struct.unpack_from("<I",original,j)[0] for j in (pos,pos+54))
            if original[a:b]!=revised[a:b]:
                changed.append(name)
        self.assertCountEqual(changed,[b"startinterface.txt",b"endinterface.txt"])

    def test_camera_clip_preserves_native_view_and_refuses_unexpected_code(self):
        on=plus.variante(self.base,"3440x1440",dict(self.cfg,camera_clip=True,adaptador=True),False)
        off=plus.variante(self.base,"3440x1440",dict(self.cfg,camera_clip=False,adaptador=True),False)
        self.assertEqual(len(on),len(off))
        self.assertEqual(0xa6924+struct.unpack_from("<i",on,0xa6920)[0],0x1b9e38)
        self.assertEqual(0x1b9e4b+struct.unpack_from("<i",on,0x1b9e47)[0],0xa6ac0)
        self.assertEqual(off[0xa691f:0xa6924],self.base[0xa691f:0xa6924])
        for offset in (0xa691f,0x1b9e38,0x278):
            bad=bytearray(self.base)
            bad[offset]=0xff
            with self.assertRaises(ValueError):
                plus.camera_clipping(bad)

    def test_chakara_only_uses_the_view_callback(self):
        on=plus.variante(self.base,"1920x1080",dict(self.cfg,chakara=True,adaptador=True),False)
        view=plus.variante(self.base,"1920x1080",dict(self.cfg,camera_clip=True,adaptador=True),False)
        self.assertEqual(on,view)
        self.assertEqual(on[0x28520:0x29c00],self.base[0x28520:0x29c00])

    def test_map_input_preserves_game_navigation_and_travel_scripts(self):
        on=plus.variante(self.base,"3440x1440",dict(self.cfg,travel_map=True,adaptador=True),False)
        off=plus.variante(self.base,"3440x1440",dict(self.cfg,adaptador=True),False)
        self.assertEqual(len(on),len(off))
        for i,dest in ((0x6f1ae,0x1b9eb4),(0x6f3dc,0x1b9eb4),(0x2bad9,0x1b9fe1)):
            self.assertEqual(i+5+struct.unpack_from("<i",on,i+1)[0],dest)
            self.assertEqual(off[i:i+5],self.base[i:i+5])
            for offset in (i,dest,0x278):
                bad=bytearray(self.base)
                bad[offset]=0xff
                with self.assertRaises(ValueError):
                    plus.travel_input(bad)
        self.assertEqual(on[0x30a00:0x31d60],off[0x30a00:0x31d60])
        self.assertEqual(on[0x2bae1:0x2bc92],off[0x2bae1:0x2bc92])

    def test_chakara_sight_is_visual_only(self):
        cfg=dict(self.cfg,chakara_sight=True)
        plus.preparar(self.juego,"1280x720",cfg)
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertIn(b"s3dfx.dll",exe)
        self.assertEqual(exe[0x68f56:0x68f5b],self.base[0x68f56:0x68f5b])
        self.assertEqual(exe[0x288c0:0x297b0],self.base[0x288c0:0x297b0])

    def test_detector_signal_does_not_change_the_throw_or_require_gameplay_mods(self):
        cfg=dict(self.cfg,detector_signal=True)
        plus.preparar(self.juego,"1280x720",cfg)
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertIn(b"s3dfx.dll",exe)
        self.assertEqual(exe,plus.variante(self.base,"1280x720",dict(self.cfg,adaptador=True),False))

    def test_detector_throw_without_other_mods(self):
        cfg=dict(self.cfg,detector_aim=True)
        plus.preparar(self.juego,"1280x720",cfg)
        exe=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertIn(b"s3dfx.dll",exe)
        self.assertEqual(struct.unpack_from("<I",exe,0x278)[0],0xc7484)
        self.assertEqual(0x68f5b+struct.unpack_from("<i",exe,0x68f57)[0],0x1b9fb0)
        self.assertEqual(0x1b9fc0+struct.unpack_from("<i",exe,0x1b9fbc)[0],0x288c0)
        self.assertEqual(exe[0x288c0:0x297b0],self.base[0x288c0:0x297b0])
        for offset in (0x68f56,0x1b9fb0,0x1b9fbf,0x278):
            bad=bytearray(self.base)
            bad[offset]^=0x80
            before=bad.copy()
            with self.assertRaises(ValueError):
                plus.detector_throw(bad)
            self.assertEqual(bad,before)
        cfg.update(detector_aim=False)
        plus.preparar(self.juego,"1280x720",cfg)
        plain=(self.juego/"SimonPlus.exe").read_bytes()
        self.assertEqual(plain[0x68f56:0x68f5b],self.base[0x68f56:0x68f5b])

    def test_all_menu_languages_history_and_authors(self):
        book=plus.MODS.parent/"originales/005_inicio_directo/Data/Openingflyby/Openingflyby.sim"
        source=book.read_bytes()
        cfg={**self.cfg,**dict.fromkeys(plus.CLAVES.values(),True),"adaptador":True}
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                atlas=plus.RECURSOS/("Menu"+("" if lang=="en" else "."+lang)+".png")
                self.assertEqual(struct.unpack_from(">II",atlas.read_bytes(),16),(1024,1536))
                exe=plus.variante(self.base,"3440x1440",dict(cfg,lang=lang),True)
                self.assertEqual(len(exe),len(self.base))
                self.assertEqual(struct.unpack_from("<I",exe,0x278)[0],0xc7484)
                self.assertEqual(0x68f5b+struct.unpack_from("<i",exe,0x68f57)[0],0x1b9fb0)
                for site in (0x6928e,0x6df7b):
                    self.assertEqual(site+5+struct.unpack_from("<i",exe,site+1)[0],0x1b9fa0)
                self.assertEqual(0x43add+struct.unpack_from("<i",exe,0x43ad9)[0],0x1b9ff0)
                self.assertEqual(0x2c7b6+struct.unpack_from("<i",exe,0x2c7b2)[0],0x1b9fc0)
                self.assertEqual(0x42730+struct.unpack_from("<i",exe,0x4272c)[0],0x1b9ee0)
                data=plus.credit_script(source,lang)
                n=struct.unpack_from("<I",data)[0]
                offsets=[struct.unpack_from("<I",data,4+i*54)[0] for i in range(n)]
                self.assertEqual(offsets,sorted(offsets))
                self.assertEqual(offsets[-1],len(data))
                plain=bytes(255-c if c>32 else c for c in data)
                self.assertEqual(plain.lower().count(b"robotnick"),int(lang=="es"))
                self.assertIn(b"GPT Astra 6.3",plain)
                if lang in ("en","es"):
                    # The encoded accented letter is 0x1e, so test the bytes
                    # directly instead of guessing which bytes are controls.
                    name="Jorge Suárez de Lis".encode("cp1252")
                    expected=bytes(255-c if c>32 else c for c in name)
                    self.assertEqual(data.count(expected),1)
        self.assertEqual(book.read_bytes(),source)
        self.assertEqual(struct.unpack_from(">II",(plus.RECURSOS/"Journal.png").read_bytes(),16),(1672,941))


class Standalone(unittest.TestCase):
    def check_lettering(self, prefix):
        source = plus.RECURSOS/prefix.lower()
        header, *lines = (source/"labels.tsv").read_text(encoding="utf-8").splitlines()
        self.assertEqual(header.split("\t"), ["key", *plus.LANGUAGES])
        lettering = {}
        for line in lines:
            key, *values = line.split("\t")
            self.assertNotIn(key, lettering)
            self.assertEqual(len(values), len(plus.LANGUAGES))
            self.assertTrue(all(v.strip() for v in values))
            lettering[key] = dict(zip(plus.LANGUAGES, values))
        original = (source/(prefix+"HD.txt")).read_text(encoding="ascii").splitlines()
        printed = (source/(prefix+"Text.txt")).read_text(encoding="ascii").splitlines()
        self.assertTrue(lettering)
        self.assertTrue(set(printed) <= set(original))
        return lettering, printed

    def test_inventory_lettering(self):
        lettering, printed = self.check_lettering("Inventory")
        self.assertIn("Nunmag", printed)
        self.assertEqual(lettering["cover"]["es"], "MONJAS")
        self.assertEqual(lettering["cover"]["en"], "NUNS")

    def test_world_lettering(self):
        lettering, printed = self.check_lettering("World")
        self.assertLessEqual({"la_wantedposter", "la_privatedoor", "rebirthmural", "la_swampposter"}, set(printed))
        self.assertEqual(lettering["rebirthmural"]["es"], "CÁMARA DEL RENACER")
        self.assertTrue({"la_telephone", "la_gnomesign", "la_dwarf-sign"}.isdisjoint(printed))

    @unittest.skipUnless((plus.JUEGO/"Data/Z3City/Z3City.sim").is_file(), "Local GOG scripts required")
    def test_all_world_focus_icons_resolve(self):
        code = bytes(255-i if i > 32 else i for i in range(256))
        names = set()
        data = plus.JUEGO/"Data"
        for script in (data/"Data.sim", *data.glob("Z*/*.sim")):
            plain = re.sub(rb"//[^\n]*", b"", script.read_bytes().translate(code).lower())
            names.update(match.decode("ascii") for match in
                         re.findall(rb"\bctrlnode\s+icon\s+\S+\s+(\S+)", plain))
        self.assertEqual(len(names), 247)
        # Six focus IDs are aliases of inventory drawings, tested in test_inventory_icons.c.
        aliases = {"la_hedgehog": "fathhboy", "feeblefiles": "feeblecd", "la_gemblue": "gemblue",
                   "la_gemgreen": "gemgreen", "la_gemred": "gemred", "la_gemyellow": "gemyellow"}
        inventory = (plus.RECURSOS/"inventory/InventoryHD.txt").read_text(encoding="ascii").lower().splitlines()
        world = (plus.RECURSOS/"world/WorldHD.txt").read_text(encoding="ascii").lower().splitlines()
        self.assertIn("la_warehousedoor", world)
        resolved = {aliases.get(name, name) for name in names}
        self.assertEqual(resolved.difference(inventory, world), set())

    def test_inventory_atlases_and_indexes(self):
        self.check_atlases("Inventory", (12, 14), (5, 4))

    def test_world_atlases_and_indexes(self):
        self.check_atlases("World", (16, 15), (6, 4))

    def check_atlases(self, prefix, art_size, text_size):
        source = plus.RECURSOS/prefix.lower()
        languages = tuple("."+lang for lang in plus.LANGUAGES)
        for stem, (columns, rows), suffixes in (
                (prefix+"HD", art_size, ("",)), (prefix+"Text", text_size, languages)):
            index = (source/(stem+".txt")).read_bytes()
            self.assertNotIn(b"\r", index)
            names = index.decode("ascii").splitlines()
            self.assertTrue(names)
            self.assertLessEqual(len(names), columns*rows)
            self.assertEqual(len(names), len({name.lower() for name in names}))
            self.assertTrue(all(name.strip() and "." not in name for name in names))
            variants = set()
            for suffix in suffixes:
                sheet = source/(stem+suffix+".png")
                with self.subTest(sheet=sheet.name), sheet.open("rb") as stream:
                    header = stream.read(26)
                    self.assertEqual(header[:8], b"\x89PNG\r\n\x1a\n")
                    self.assertEqual(struct.unpack_from(">IIBB", header, 16), (256*columns, 256*rows, 8, 6))
                    variants.add(hashlib.sha256(stream.read()).digest())
            self.assertEqual(len(variants), len(suffixes))

    def test_inventory_labels_have_translations(self):
        catalog=localization.read_table()
        source=(plus.RECURSOS/"journal_items.h").read_text(encoding="utf-8")
        for line in source.splitlines():
            if re.search(r"\b(?:localized|ink|journalHeading|journalLink|journalPager)\(",line):
                for label in re.findall(r'"([^"]+)"',line):
                    with self.subTest(label=label):
                        self.assertIn(label,catalog)
        self.assertEqual(localization.translator("es")("Combine with"),"Combinar con")

    def test_all_fairy_objectives_and_replies_have_translations(self):
        catalog=localization.read_table()
        for header in ("fairy_hints.h","guide_topics.h","guide_choices.h","guide_stops.h","guide_dialogue.h"):
            source=(plus.RECURSOS/header).read_text(encoding="utf-8")
            # Inventory IDs and transcript speaker keys are internal names.
            player_text=re.sub(r'^#include .*|L"[^"]+"',"",source,flags=re.MULTILINE)
            player_text=re.sub(r'hintOwn\("[^"]+"\)',"",player_text)
            player_text=re.sub(r'guideRemember\("[^"]+",',"",player_text)
            for line in re.findall(r'"([^"]+)"',player_text):
                with self.subTest(header=header,line=line):
                    self.assertIn(line,catalog)
                    self.assertEqual(len(catalog[line]),len(plus.LANGUAGES))

    def test_translation_credit_follows_the_installed_language(self):
        # A minimal credits procedure and its end marker need no game files.
        def encoded(text):
            return bytes(255-c if c>32 else c for c in text.encode("cp1252"))

        def script(existing=""):
            body=encoded("OnKey Press Any MenuSetup\r\n"+existing+"WaitTime 1\r\n")
            start=4+2*54
            return struct.pack("<II50sI50s",2,start,b"credits.txt",start+len(body),b"")+body

        name=encoded("Robotnick")
        title=encoded("Traducción original al español")
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                result=plus.credit_script(script(),lang)
                self.assertEqual(result.count(name),int(lang=="es"))
                self.assertEqual(result.count(title),int(lang=="es"))
                self.assertEqual(result.count(encoded("GPT Astra 6.3")),1)
        existing=script('Credit "Robotnick" 6\r\n')
        self.assertEqual(plus.credit_script(existing,"es").count(name),1)

    def test_eye_light_works_independently_of_textures_and_camera_recovery(self):
        self.assertEqual(plus.CLAVES[93],"eye_light")
        self.assertFalse(plus.validar_opciones({})["eye_light"])
        existing={"journal":True,"hd_textures":False,"eye_camera":False}
        self.assertTrue(plus.scene_options(plus.validar_opciones(existing))["eye_light"])
        existing["eye_light"]=False
        self.assertFalse(plus.validar_opciones(existing)["eye_light"])

    def test_controller_upgrades_keep_manual_preferences(self):
        cfg=plus.validar_opciones({"journal":True,"camera_controls":False})
        self.assertFalse(cfg["camera_controls"])
        features=("free_camera","analog_movement","fast_booths","wall_slide","smooth_routes",
                  "mouse_camera","object_actions","mouse_look")
        self.assertTrue(all(cfg[k] for k in features))
        cfg=plus.validar_opciones({"journal":True,**dict.fromkeys(features,False)})
        self.assertFalse(any(cfg[k] for k in features))
        self.assertFalse(any(plus.INICIAL[k] for k in features))

    def test_analog_callback_fits_between_book_labels_and_travel_input(self):
        for analog in (False,True):
            exe=bytearray(0x1ba000)
            struct.pack_into("<I",exe,0x278,0xc746c)
            original=bytes.fromhex("8b 85 2c 07 00 00")
            exe[0x2c7b1:0x2c7b7]=original
            exe[0x1b9fbf]=exe[0x1b9fe1]=0x55
            plus.movement_input(exe,analog)
            hook=exe[0x1b9fc0:0x1b9fe1]
            self.assertEqual(len(exe),0x1ba000)
            self.assertEqual(exe[0x1b9fbf],0x55)
            self.assertEqual(exe[0x1b9fe1],0x55)
            self.assertTrue(hook.endswith(b"\x61"+original+b"\xc3"))
            if analog:
                # The null callback jumps to POPAD. The third argument
                # points at saved EBX, 0xa4 bytes before the input buffer.
                self.assertEqual(10+hook[9],25)
                self.assertEqual(hook[10:25],bytes.fromhex("8d54241052558d92a400000052ffd0"))
            else:
                self.assertEqual(9+hook[8],26)
            with self.assertRaises(ValueError):
                plus.movement_input(exe,analog)

    def test_travel_maps(self):
        for name,size in (("TravelCity",(1448,1086)),("TravelForest",(1448,1086)),
                          ("TravelDesk",(1914,822))):
            image=plus.RECURSOS/(name+".png")
            self.assertEqual(struct.unpack_from(">II",image.read_bytes(),16),size)
        cfg=plus.scene_options(dict(plus.INICIAL,hd_textures=False,travel_map=True,
                                    depth_buffer=True,sprint=True))
        self.assertTrue(all(cfg[k] for k in ("travel_map","depth_buffer","sprint")))

    def test_church_translucent_glass_with_opaque_masonry(self):
        for _,_,_,name,w,h,i in plus.CHURCH+plus.RAVINE:
            glass=name in ("Glass","GlassKnots")
            raw=(plus.RECURSOS/(name+(".rgba" if glass else ".rgb"))).read_bytes()
            self.assertEqual(len(raw),w*h*(4 if glass else 3), name)
            if glass:
                alpha=raw[3::4]
                self.assertGreater(alpha.count(255),w*h//2)
                self.assertLess(min(alpha),200)
                self.assertGreater(min(alpha),135)

    def test_all_chapter_paintings_are_distinct_and_localized(self):
        spread=(plus.RECURSOS/"ChapterSpread.png").read_bytes()
        self.assertEqual(struct.unpack_from(">II",spread,16),(2608,1086))
        for n in range(1,7):
            unique=set()
            for lang in plus.LANGUAGES:
                suffix="" if lang=="en" else "."+lang
                data=(plus.RECURSOS/f"Chapter{n}{suffix}.png").read_bytes()
                self.assertEqual(struct.unpack_from(">II",data,16),(2608,1086) if n==1 else (1024,1024))
                if n>1:
                    self.assertEqual(data[25],6)  # RGBA
                unique.add(hashlib.sha256(data).digest())
            self.assertEqual(len(unique),len(plus.LANGUAGES))

    def test_contest_languages_and_hd_switch(self):
        distinct=set()
        for lang in plus.LANGUAGES:
            records=plus.directions(plus.CONTEST_POSTER,lang)
            self.assertEqual(len(records),1)
            w,h,_,name,a,b,i=records[0]
            self.assertEqual((w,h,name,a,b,i),(64,128,"Contest."+lang,512,1024,0))
            raw=(plus.RECURSOS/(name+".rgb")).read_bytes()
            self.assertEqual(len(raw),a*b*3)
            distinct.add(hashlib.sha256(raw).digest())
        self.assertEqual(len(distinct),len(plus.LANGUAGES))
        cfg=plus.validar_opciones({"journal":True,"way_signs":False,"hd_textures":False})
        self.assertTrue(cfg["contest_poster"])
        self.assertFalse(plus.scene_options(cfg)["contest_poster"])
        cfg["hd_textures"]=True
        self.assertTrue(plus.scene_options(cfg)["contest_poster"])
        self.assertFalse(plus.scene_options(cfg)["way_signs"])

    def test_contest_sheets_match_all_five_enrollment_states(self):
        boards,answers=set(),set()
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                maps=plus.directions(acre_gap.ACRE_GAP,lang)
                self.assertEqual(len(maps),len({t[2] for t in maps}))
                self.assertEqual(len(maps),55)
                for sheet in {t[3] for t in maps}:
                    frames=[t for t in maps if t[3]==sheet]
                    width,height=frames[0][4:6]
                    kind=2 if sheet in ("acre/Pickets","acre/Boundary","acre/Bunting","acre/Crate") else 1
                    pixels=plus.texture_bytes(sheet,kind)
                    size=width*height*(kind+2)
                    self.assertEqual(len(pixels),size*plus.SHARED_FRAMES.get(sheet,len(frames)),sheet)
                    if kind==2:
                        self.assertTrue({0,255}<=set(pixels[3::4]),sheet)
                    if sheet=="acre/Banner."+lang:
                        self.assertTrue(pixels[:size//2]!=pixels[size//2:])
                        boards.add(hashlib.sha256(pixels).digest())
                    if sheet=="acre/Standings."+lang:
                        self.assertEqual([t[-1] for t in frames],list(range(5)))
                        images=[pixels[i*size:(i+1)*size] for i in range(5)]
                        self.assertEqual(len(set(images)),5)
                        self.assertEqual(len({f[:312*width*3]+f[424*width*3:] for f in images}),1)
                        answers.add(hashlib.sha256(images[1]).digest())
        self.assertEqual(len(boards),len(plus.LANGUAGES))
        self.assertEqual(len(answers),len(plus.LANGUAGES))
        for lang,kind in (("en",2),("xx",1)):
            with self.assertRaises(ValueError):
                acre_gap.standings(plus.RECURSOS,lang,kind)

    def test_bell_ringer_animation_and_summit_inscriptions(self):
        self.assertEqual(len(summit.FLIGHTS),6)
        self.assertEqual(len(summit.BELL_PRIEST+summit.MALLET),40)
        data=plus.texture_bytes("summit/RingerFace",1)
        size=512*256*3
        faces=[data[pos:pos+size] for pos in range(0,len(data),size)]
        self.assertEqual(len(set(faces)),11)
        self.assertEqual(len(faces)+len(summit.BELL_COPIES),16)
        self.assertEqual(len({f[:60*512*3] for f in faces}),1)
        for lang in plus.LANGUAGES:
            name="Sanctum" if lang=="en" else "Sanctum."+lang
            self.assertIn(name,[t[3] for t in plus.summit_textures(lang)])
            self.assertEqual(len(plus.texture_bytes(name,1)),1024*1024*3)

    def test_tomb_trader_localized_art_and_animation(self):
        self.assertEqual(plus.CLAVES[94],"tomb_trader")
        cfg=plus.validar_opciones({"journal":True,"hd_textures":False})
        self.assertTrue(cfg["tomb_trader"])
        self.assertFalse(plus.scene_options(cfg)["tomb_trader"])
        self.assertFalse(plus.validar_opciones({"journal":True,"tomb_trader":False})["tomb_trader"])
        distinct={name:set() for name in ("Board","Cards","Register")}
        for lang in plus.LANGUAGES:
            with self.subTest(lang=lang):
                for records in (plus.directions(plus.TOMB_TRADER,lang),plus.SHOPKEEPER):
                    for name in {item[3] for item in records}:
                        tiles=[r for r in records if r[3]==name]
                        self.assertEqual([r[-1] for r in tiles],list(range(len(tiles))))
                        stem=name.partition(".")[0].split("/")[1]
                        kind=2 if stem in ("Name","Pennants","Easel","Cards") else 1
                        w,h=tiles[0][4:6]
                        data=plus.texture_bytes(name,kind)
                        length=w*h*(kind+2)
                        self.assertEqual(len(data),length*len(tiles),name)
                        if kind==2:
                            self.assertTrue({0,255}<=set(data[3::4]),name)
                        if stem in distinct:
                            distinct[stem].add(hashlib.sha256(data).digest())
                        if stem=="Board":
                            # Same caption, different pointing hands.
                            split=w*704*3
                            self.assertTrue(data[:split]==data[length:length+split])
                            self.assertTrue(data[split:length]!=data[length+split:])
                        if stem=="Register":
                            frames=[data[i*length:(i+1)*length] for i in range(len(tiles))]
                            self.assertEqual(len(set(frames)),22)
                            self.assertEqual(len({f[:44*w*3]+f[76*w*3:] for f in frames}),1)
        for name,versions in distinct.items():
            self.assertEqual(len(versions),len(plus.LANGUAGES),name)
        for name,kind in (("Cards.es",1),("Board.de",2),("Register.xx",1)):
            with self.assertRaises(ValueError):
                plus.texture_bytes("trader/"+name,kind)

    def test_sign_language_and_gnomic_clue(self):
        clues=set()
        names=set()
        for lang in plus.LANGUAGES:
            src=plus.directions(plus.FOREST_SIGNS+plus.WELCOME,lang)
            self.assertEqual(src[:len(plus.FOREST_SIGNS)],plus.directions(plus.FOREST_SIGNS,lang))
            ways=(plus.RECURSOS/f"Ways.{lang}.rgb").read_bytes()
            size=512*256*3
            self.assertEqual(len(ways),5*size)
            self.assertEqual((plus.RECURSOS/f"Welcome.{lang}.rgb").stat().st_size,size)
            clues.add(ways[3*size:4*size])
            names.add(ways[size:2*size])
        self.assertEqual(len(clues),1)
        self.assertGreaterEqual(len(names),6)
        with self.assertRaises(ValueError):
            plus.directions(plus.INTRO_SIGNS,"unknown")

    def test_facial_frames_and_duplicate_checks(self):
        faces=[t for t in plus.SIMON_FACES if t[3]=="SimonFaces"]
        self.assertEqual(sum(plus.FRAME_COPIES.get(t[2],1) for t in faces),28)
        frames=(plus.RECURSOS/"SimonFaces.rgb").read_bytes()
        size=512*256*3
        self.assertEqual(len(frames),size*len(faces))
        self.assertEqual(len({frames[i:i+size] for i in range(0,len(frames),size)}),21)
        rgb=b"rgb"
        image=b"\x0e\0\0\0NiRawImageData"+struct.pack("<6I",1,0,0,1,1,1)+rgb
        scene=b"NetImmerse File Format, Version 2.3\n"+image+image
        with self.assertRaisesRegex(ValueError,"Duplicate"):
            plus.model_textures(scene,[(1,1,hashlib.sha256(rgb).hexdigest(),"fixture",1,1,0)])

    """These checks also run in a checkout with no game or backups."""
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name)

    def test_dimensiones(self):
        for modo in plus.RESOLUCIONES:
            self.assertEqual(plus.validar(modo), modo)
        for modo in ("1920x0", "8000x4000", "800x600 -otro", "X", "600x900", "5120x2400"):
            with self.assertRaises(ValueError):
                plus.validar(modo)
        with patch("subprocess.check_output", return_value="DP-1 connected primary 3440x1440+0+0"):
            self.assertEqual(plus.monitor(), "3440x1440")
        with patch("subprocess.check_output", side_effect=FileNotFoundError):
            self.assertIsNone(plus.monitor())

    def test_book_display_codes_match_the_adapter_and_round_trip(self):
        header = (plus.RECURSOS/"libro.h").read_text(encoding="utf-8")
        modes = re.findall(r'"(\d+) × (\d+)"',header)
        self.assertEqual(tuple("x".join(m) for m in modes),plus.RESOLUCIONES)
        pending = self.juego/plus.PENDIENTES
        cfg = plus.INICIAL.copy()
        with patch("configurar.detectar",return_value=(cfg,"original","corto")), \
             patch("configurar.guardar") as save:
            for index,size in enumerate(plus.RESOLUCIONES):
                settings = plus.codificar_libro(self.juego,dict(cfg,resolucion=size))
                self.assertEqual(len(settings),len(plus.PAGINAS))
                self.assertEqual(settings[0],format(index,"X"))
                pending.write_text(settings[0]+"0"+"-"*(len(settings)-2))
                plus.importar_libro(self.juego)
                self.assertEqual(save.call_args.args[1]["resolucion"],size)
                self.assertFalse(pending.exists())
            for text in ("G0","0A"):
                pending.write_text(text+"-"*20)
                with self.assertRaises(ValueError):
                    plus.importar_libro(self.juego)

    def test_fps_session_override(self):
        plus.opciones(self.juego,dict(plus.INICIAL,frame_limiter=True,fps_limit=45))
        for arg,value in zip(("30","45","60","100","230","unlimited"),(30,45,60,100,230,0)):
            with patch.dict(os.environ,{"SIMON_LIMIT_OVERRIDE":arg},clear=True):
                cfg=plus.session_config(self.juego)
            self.assertEqual(cfg["fps_limit"],value)
            self.assertFalse(cfg["fps"])
            self.assertEqual(plus.leer(self.juego)["fps_limit"],45)
        for invalid in (-1,1,29,59,61,120,240,True,60.0,"60",None):
            with self.assertRaises(ValueError):
                plus.validar_opciones({"fps_limit":invalid})
        with patch.dict(os.environ,{"SIMON_LIMIT_OVERRIDE":"120"}):
            with self.assertRaises(ValueError):
                plus.session_config(self.juego)

    @unittest.skipUnless(shutil.which("ffmpeg"),"No MP3 decoder")
    def test_silence_decodes_to_at_least_300_ms(self):
        clip=plus.RECURSOS.parent/"carga-capitulo/silence.mp3"
        pcm=subprocess.check_output(["ffmpeg","-v","error","-nostdin","-i",clip,
                                     "-ar","44100","-ac","2","-f","s16le","-"])
        self.assertGreaterEqual(len(pcm)/176400,.300)
        self.assertLess(len(pcm)/176400,.330)
        self.assertFalse(any(pcm))

    def test_faith_torchlight_stays_on_the_carving(self):
        atlas = plus.texture_bytes("TempleTorches",1)
        stride = 512*3
        size = 1024*stride
        self.assertEqual(len(atlas),3*size)
        bright, medium, dim = (atlas[i:i+size] for i in range(0,len(atlas),size))
        # The middle level occurs twice in the four-frame NiFlipTextures.
        levels = [plus.TEMPLE_COPIES.get(sha,1) for _,_,sha,name,_,_,_ in plus.TEMPLE_INTERIORS
                  if name=="TempleTorches"]
        self.assertEqual(levels,[1,2,1])
        for high,low in ((bright,medium),(medium,dim)):
            self.assertGreater(sum(high[:248*stride]),sum(low[:248*stride]))
            self.assertGreater(sum(high[256*stride:560*stride]),sum(low[256*stride:560*stride]))
            self.assertEqual(high[560*stride:],low[560*stride:])

    def test_temple_panels_wrap_without_dark_vertical_lines(self):
        # A wrap should be a smooth transition with no dip darker than
        # the clean columns on either side. None marks a separate panel
        # or a joint in the original masonry.
        for name,edges in (
                ("TempleDado",[(7,7),(7,7),(3,3),(7,7)]),
                ("TempleBands",[(6,12),(4,8),(4,8),None]),
                ("TempleChambers",[(5,7)]*4),
                ("TempleTrim",[(5,6),(5,6),None,None]),
                ("TempleFrieze",[None,None,(4,6)]),
                ("TempleLintels",[None,None,None,(2,2)]),
                ("TemplePlinths",[(5,5),None,None,None]),
                ("TempleTorches",[(5,5)]*3),
                ("TempleBrazier",[(5,5),None]),
                ("TempleCorners",[(3,3),None,(3,3),None])):
            sizes={(w,h) for _,_,_,sheet,w,h,_ in plus.TEMPLE_INTERIORS if sheet==name}
            (width,height),=sizes
            stride=width*3
            data=plus.texture_bytes(name,1)
            self.assertEqual(len(data),len(edges)*height*stride)
            for panel,margins in enumerate(edges):
                if margins is None:
                    continue
                with self.subTest(sheet=name,panel=panel):
                    self.check_panel_wrap(data,panel*height,height,stride,*margins)

    def check_panel_wrap(self,data,offset,height,stride,left,right):
        for y in range(offset,offset+height):
            start=y*stride
            row=data[start:start+stride]
            seam=row[-3*(right+1):]+row[:3*(left+1)]
            for c in range(3):
                values=seam[c::3]
                self.assertEqual(min(values),min(values[0],values[-1]),(y,c))
                step=abs(values[0]-values[-1])//(len(values)-1)
                self.assertLessEqual(max(abs(a-b) for a,b in zip(values,values[1:])),step+2,(y,c))

    def test_hd_textures_toggle_preserves_individual_choices(self):
        cfg = plus.validar_opciones({"journal":True,"altar_mask":False})
        self.assertTrue(cfg["hd_textures"])
        self.assertTrue(cfg["temple_walls"])
        self.assertTrue(cfg["inventory_hd"])
        cfg.update(hd_textures=False,subtitulos=True)
        effective = plus.scene_options(cfg)
        self.assertFalse(any(effective[k] for k in plus.SCENE_TEXTURES))
        self.assertTrue(all(effective[k] for k in ("chapter_one","hud_hd","subtitulos","journal")))
        cfg["hd_textures"]=True
        self.assertTrue(plus.scene_options(cfg)["temple_walls"])
        self.assertTrue(plus.scene_options(cfg)["inventory_hd"])
        self.assertFalse(plus.scene_options(cfg)["altar_mask"])

    def test_virtual_desktop_does_not_replace_a_concurrent_change(self):
        import subprocess
        key=r"HKCU\Software\Wine\Explorer\Desktops"
        def result(value):
            if not value:
                return subprocess.CompletedProcess([],1,b"")
            return subprocess.CompletedProcess([],0,b"   Default    REG_SZ    "+value.encode()+b"\r\n")
        with patch.dict("os.environ",WINEPREFIX=str(self.juego/"wine")):
            for initial,after in [("","2560x1080"),("800x600","2560x1080"),("1024x768","1280x720")]:
                with patch("subprocess.run",side_effect=[result(initial),None,result(after),None]) as run:
                    with plus.virtual_mode("2560x1080") as enabled:
                        self.assertTrue(enabled)
                    calls=[c.args[0] for c in run.call_args_list]
                    self.assertEqual(calls[1],["wine","reg","add",key,"/v","Default",
                                               "/t","REG_SZ","/d","2560x1080","/f"])
                    if after!="2560x1080":
                        self.assertEqual(len(calls),3)
                    elif initial:
                        self.assertEqual(calls[-1][-2],initial)
                    else:
                        self.assertEqual(calls[-1][2],"delete")
            with patch("subprocess.run",side_effect=AssertionError("unexpected registry write")):
                with plus.virtual_mode("1920x1080") as enabled:
                    self.assertFalse(enabled)
        with patch.dict("os.environ",WINEPREFIX=""),patch("subprocess.run") as run:
            with plus.virtual_mode("3440x1440") as enabled:
                self.assertFalse(enabled)
            run.assert_not_called()

    @unittest.skipUnless(shutil.which("cc"),"No native C compiler")
    def test_geometry_picking_navigation_and_hud(self):
        for test in ("test_picking","test_navigation","test_hud","test_camera_motion","test_boulder",
                     "test_depth","test_travel","test_chakara","test_actions","test_orbit","test_wall_slide",
                     "test_window","test_eye_light","test_guide_actor","test_guide_places","test_guide_path",
                     "test_guide_depth","test_hint_state","test_hints","test_guide_topics","test_pad_shortcut",
                     "test_detector_signal","test_journal_pair","test_inventory_icons"):
            with self.subTest(test=test):
                binary=self.juego/test
                subprocess.run(["cc","-std=c11","-O2","-Wall","-Wextra","-Werror",
                                plus.MODS/(test+".c"),"-lm","-o",binary],check=True)
                args=[binary]
                fairy=plus.JUEGO/"Data/fairy.nif"
                if test=="test_guide_actor" and fairy.is_file():
                    hd=self.juego/"fairyHD.nif"
                    hd.write_bytes(plus.fairy_art.paint(fairy.read_bytes(),plus.fairy_art.ACTOR,plus.texture_bytes))
                    args.extend([fairy,hd])
                subprocess.run(args,check=True)


if __name__ == "__main__":
    unittest.main()
