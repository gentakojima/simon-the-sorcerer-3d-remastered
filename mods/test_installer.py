"""Installation and native launch checks with small synthetic game trees."""
import contextlib
import io
import json
import os
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import configurar
import plus
import remastered
import steam
import steam_runtime


class InstallationTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.base = root/"Project"/plus.TITULO
        self.source = root/"GOG originals"
        for folder in steam.FOLDERS:
            (self.source/folder).mkdir(parents=True)
        for name in steam.FILES:
            if name != "settings.txt":
                (self.source/name).write_bytes(name.encode())
        (self.source/"Redist/win32").mkdir()
        (self.source/"Redist/win32/Mp3dec.asi").write_bytes(b"codec")
        (self.source/"__support/app").mkdir(parents=True)
        (self.source/"__support/app/settings.txt").write_bytes(b"driver\r\n800 * 600 * 32\r\n")
        (self.source/"Data/Data.sim").write_bytes(b"data")
        for name in ("SaveGames.txt","Data/SaveGames.txt","Data/SimonSaveGame5.sim",
                     "Data/SimonSaveGame5.esd","Data/steam_autocloud.vdf"):
            (self.source/name).write_bytes(b"private")
        exe = steam.digest(self.source/"Simon3D.exe")
        data = steam.digest(self.source/"Data/Data.sim")
        for ctx in (patch.object(steam, "BASE", self.base),
                    patch.object(steam, "GOG_DATA", data),
                    patch.object(plus, "HUELLAS", ((exe, "patched"),)),
                    patch.object(plus, "DATA_HASHES", {data:"en"}),
                    patch.dict(os.environ, {}, clear=True)):
            ctx.start()
            self.addCleanup(ctx.stop)

    def source_bytes(self):
        return {p.relative_to(self.source):p.read_bytes() for p in self.source.rglob("*") if p.is_file()}

    def test_require_clean_source_and_keep_foreign_folders(self):
        with self.assertRaisesRegex(ValueError, "first use"):
            steam.gog_edition("")
        source, info = steam.gog_edition(self.source)
        preserved = steam.game_for(info)
        preserved.mkdir(parents=True)
        (preserved/"mine").write_text("mine")
        with self.assertRaisesRegex(ValueError, "Preserved"):
            steam.install(self.source)
        self.assertEqual(list(preserved.iterdir()), [preserved/"mine"])
        (source/"Simon3D.exe").write_bytes(b"other version")
        with self.assertRaisesRegex(ValueError, "unmodified"):
            steam.gog_edition(source)

    def test_failed_copy_is_concise_and_leaves_no_partial_installation(self):
        original=self.source_bytes()
        failures=[(f"part-{i}.nif","dst","No space left on device") for i in range(500)]
        with patch.object(steam.shutil,"copytree",side_effect=steam.shutil.Error(failures)):
            with self.assertRaisesRegex(OSError,"500 copy errors") as failure:
                steam.install(self.source)
        self.assertIn("part-0.nif",str(failure.exception))
        self.assertLess(len(str(failure.exception)),250)
        self.assertEqual(list((self.base/"versions").iterdir()),[])
        self.assertEqual(self.source_bytes(),original)

    def test_native_copy_is_private_repeatable_and_keeps_saves(self):
        original = self.source_bytes()
        steps = []
        def fake_mod(n):
            return {"ejecutar": lambda game, action: steps.append((n,action))}
        # Exercise the Windows copy path without a Windows kernel lock.
        with patch.object(steam, "WINDOWS", True), patch.object(steam, "install_lock",
                contextlib.nullcontext), patch.object(configurar, "mod", side_effect=fake_mod), \
                patch.object(plus, "preparar") as prepare:
            game = steam.install(self.source)
            self.assertEqual(steps, [(n,"aplicar") for n in (1,3,4,6)])
            self.assertEqual(prepare.call_args.args[1], "1280x720")
            self.assertEqual(game,self.base/"versions/gog/Game")
            self.assertTrue((game/steam.GOG_MARKER).is_file())
            self.assertFalse((game/steam.MARKER).exists())
            self.assertFalse(any(p.is_symlink() or p.suffix==".sh" for p in game.parent.rglob("*")))
            self.assertFalse(any((game/"Data").glob("SimonSaveGame*")))
            self.assertFalse((game/"Data/steam_autocloud.vdf").exists())
            self.assertFalse((game/"SaveGames.txt").exists())
            slots = game/"Data/SaveGames.txt"
            self.assertEqual(len(slots.read_bytes().splitlines()),42)
            self.assertNotIn(b"private",slots.read_bytes())
            self.assertEqual((game/"settings.txt").read_bytes(),
                             (self.source/"__support/app/settings.txt").read_bytes())
            self.assertTrue(plus.leer(game)["hd_textures"])
            self.assertTrue(plus.leer(game)["inventory_hd"])
            self.assertTrue(plus.leer(game)["world_icons"])
            self.assertTrue(plus.leer(game)["pickup_flight"])
            self.assertTrue(plus.leer(game)["temple_timing"])
            self.assertTrue(plus.leer(game)["throne"])
            slots.write_bytes(b"1. My own save\r\n")
            self.assertEqual(game,steam.install(""))
            self.assertEqual(slots.read_bytes(),b"1. My own save\r\n")
            prepare.assert_called_once()
            (game/"Data/Data.sim").write_bytes(b"unknown")
            with self.assertRaises(ValueError):
                steam.install("")
        self.assertEqual(self.source_bytes(),original)

    def test_failed_install_keeps_original_and_cleans_incomplete_copy(self):
        original = self.source_bytes()
        with patch.object(configurar,"mod",side_effect=ValueError("incompatible")):
            with self.assertRaisesRegex(ValueError,"incompatible"):
                steam.install(self.source)
        self.assertEqual(list((self.base/"versions").iterdir()),[])
        self.assertEqual(self.source_bytes(),original)

    def test_no_copy_inside_the_source(self):
        with patch.object(steam,"BASE",self.source/"remastered"):
            with self.assertRaisesRegex(ValueError,"outside"):
                steam.install(self.source)
            self.assertFalse(steam.BASE.exists())

    def test_native_launch_uses_only_windows_commands_and_reads_book_on_exit(self):
        game=self.base/"Game"
        game.mkdir(parents=True)
        plus.opciones(game,dict(plus.INICIAL,journal=True,temple_walls=True,
                                temple_interiors=True,flyby_arches=True,
                                altar_mask=True,inventory_hd=True,world_icons=True,hd_textures=False,eye_camera=True,
                                spanish_revision=True))
        with patch.object(plus,"WINDOWS",True), patch.object(plus,"codificar_libro",return_value="1"), \
                patch.object(plus,"importar_libro") as read_book, \
                patch.object(plus,"preparar",return_value=["SimonPadPlus.exe","SimonPlus.exe"]) as prep, \
                patch("subprocess.call",return_value=0) as call:
            plus.lanzar(game,"800x600")
            call.assert_called_once_with([str(game/"SimonPadPlus.exe"),"SimonPlus.exe"],cwd=game)
            self.assertEqual(read_book.call_count,2)
            self.assertEqual(os.environ["SIMON_TEMPLE_WALLS"],"0")
            self.assertEqual(os.environ["SIMON_TEMPLE_INTERIORS"],"0")
            self.assertEqual(os.environ["SIMON_FLYBY_ARCHES"],"0")
            self.assertEqual(os.environ["SIMON_ALTAR_MASK"],"0")
            self.assertEqual(os.environ["SIMON_INVENTORY_HD"],"0")
            self.assertEqual(os.environ["SIMON_WORLD_ICONS"],"0")
            self.assertEqual(os.environ["SIMON_SPANISH_REVISION"],"1")
            self.assertEqual(os.environ["SIMON_EYE_CAMERA"],"1")
            self.assertTrue(plus.leer(game)["temple_walls"])
            self.assertFalse(prep.call_args.args[2]["temple_walls"])
            plus.opciones(game,dict(plus.leer(game),hd_textures=True))
            plus.lanzar(game,"800x600")
            self.assertTrue(prep.call_args.args[2]["inventory_hd"])
            self.assertEqual(os.environ["SIMON_INVENTORY_HD"],"1")
            self.assertEqual(os.environ["SIMON_WORLD_ICONS"],"1")

    def test_control_guide_follows_the_journal_even_without_hd_textures(self):
        game=self.base/"Game"
        (game/"Data").mkdir(parents=True)
        (game/"Data/Data.sim").write_bytes(b"data")
        (game/"Simon3D.exe").write_bytes(b"original")
        (game/"settings.txt").write_bytes(b"driver\r\n800 * 600 * 32\r\n")
        cfg=dict(plus.INICIAL,adaptador=True,hd_textures=False)
        guide=game/"GuideBook.png"
        art=(plus.RECURSOS/"GuideBook.png").read_bytes()
        self.assertEqual(struct.unpack_from(">II",art,16),(1944,809))
        with patch.object(plus,"variante",return_value=b"patched"), \
                patch.object(plus,"journal_script",return_value=b"journal"):
            plus.preparar(game,"1280x720",cfg)
            self.assertFalse(guide.exists())
            for wide,size in ((False,"1280x720"),(True,"2560x1080")):
                with self.subTest(wide=wide):
                    plus.preparar(game,size,dict(cfg,journal=True,wide_journal=wide))
                    self.assertEqual(guide.read_bytes(),art)
                    self.assertEqual((game/"JournalWide.png").is_file(),wide)
                    guide.unlink()  # An existing install may lack the new book.

    def test_retired_input_switches_cannot_disable_devices_on_upgrade(self):
        game=self.base/"Game"
        game.mkdir(parents=True)
        settings=game/plus.ARCHIVO
        pending=game/plus.PENDIENTES
        settings.write_text(json.dumps(dict(journal=True,raton=False,mando=False,perfil="xbox")))
        with patch.object(plus,"WINDOWS",True), \
                patch.object(configurar,"detectar",side_effect=lambda p:(plus.leer(p),"original","corto")), \
                patch.object(plus,"preparar",return_value=["SimonPadPlus.exe","SimonPlus.exe"]) as prep, \
                patch("subprocess.call",return_value=0):
            plus.lanzar(game,"800x600")
            self.assertTrue(prep.call_args.args[2]["raton"])
            self.assertNotEqual(os.environ.get("SIMON_MANDO"),"0")
            self.assertEqual(os.environ["SIMON_PAD"],"1")
            self.assertEqual(os.environ["SIMON_RATON"],"1")
            self.assertEqual(os.environ["SIMON_PAGINAS"][4:7],"111")
            # A pending old book must still update the adjacent layout field.
            pending.write_text("----002-------")
            plus.importar_libro(game)
            self.assertFalse(pending.exists())
            saved=json.loads(settings.read_text())
            self.assertTrue(saved["raton"])
            self.assertNotIn("mando",saved)
            self.assertEqual(saved["perfil"],"playstation")

    def test_mouse_mod_remains_independent_of_the_retired_gamepad_setting(self):
        self.assertTrue(plus.validar_opciones({"journal":True})["raton"])
        self.assertFalse(plus.validar_opciones({"mando":False,"raton":False})["raton"])
        with self.assertRaises(ValueError):
            plus.validar_opciones({"mando":"no"})

    def test_new_steam_language_inherits_layout_but_not_disabled_devices(self):
        previous=self.base/"versions/es/Game"
        previous.mkdir(parents=True)
        (previous/steam.MARKER).write_text("{}")
        (previous/plus.ARCHIVO).write_text('{"raton":false,"mando":false,"perfil":"playstation"}')
        (self.source/"settings.txt").write_bytes(b"fixture")
        info=dict(app=steam.APP,language="en",data=steam.GOG_DATA)
        folder=steam.game_for(info).parent
        folder.mkdir()
        with patch.object(steam,"WINDOWS",True), patch.object(plus,"HUELLAS",plus.HUELLAS*3), \
                patch.object(configurar,"mod",return_value={"ejecutar":lambda *_:None}), \
                patch.object(plus,"preparar") as prepare:
            steam.build(self.source,info,folder)
        cfg=prepare.call_args.args[2]
        self.assertTrue(cfg["raton"])
        self.assertNotIn("mando",cfg)
        self.assertEqual(cfg["perfil"],"playstation")

    def test_portable_gog_uses_its_own_wine_prefix_and_renderer(self):
        game=self.base/"Game"
        game.mkdir(parents=True)
        (game/steam.GOG_MARKER).write_text("{}")
        (game/"ddraw.dll").write_bytes(b"optional")
        with patch.object(steam,"WINDOWS",False), patch("subprocess.call",return_value=0) as call:
            steam.run_edition(game,"play")
            env=call.call_args.kwargs["env"]
            self.assertTrue(env["WINEPREFIX"].endswith("simon3d-remastered-gog/wine"))
            for renderer,override in [("builtin","ddraw=b"),("d7vk","ddraw=n,b")]:
                os.environ["SIMON_RENDERER"]=renderer
                self.assertEqual(steam_runtime.command(game,["wine"]),["wine"])
                self.assertTrue(os.environ["WINEDLLOVERRIDES"].startswith(override))

    def test_no_desktop_settings_entry_points_or_renumbering(self):
        self.assertFalse(hasattr(configurar,"ventana"))
        self.assertFalse(list(plus.MODS.glob("013_*.py")))
        for n,name in enumerate(remastered.NAMES,1):
            self.assertEqual(bool(name),n!=13)
            if name:
                self.assertEqual(len(list(plus.MODS.glob(f"{n:03}_*.py"))),1)
        self.assertEqual(remastered.NAMES[13],"Point and click")
        for main, args in ((steam.main,["settings"]), (remastered.main,["013","status"]),
                           (remastered.main,["013","open"])):
            with patch("sys.argv",["launcher",*args]), contextlib.redirect_stderr(io.StringIO()), \
                    self.assertRaises(SystemExit) as result:
                main()
            self.assertEqual(result.exception.code,2)

    def test_windows_steam_library_with_escaped_backslashes_and_unicode(self):
        home=self.source/"Steam"
        library=self.source/"Otras bibliotecas á"
        (home/"steamapps").mkdir(parents=True)
        target=library/"steamapps"/("appmanifest_"+steam.APP+".acf")
        target.parent.mkdir(parents=True)
        target.touch()
        (home/"steamapps/libraryfolders.vdf").write_text(
            '"path" '+json.dumps(str(library),ensure_ascii=False),encoding="utf-8-sig")
        with patch.object(steam,"WINDOWS",True), patch.object(steam,"windows_roots",return_value=[home]):
            self.assertEqual(steam.manifest(),target)


if __name__=="__main__":
    unittest.main()
