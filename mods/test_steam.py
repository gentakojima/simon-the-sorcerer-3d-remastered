"""Offline Steam fixtures. No client, live registry, game launch or network."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import plus
import steam
import steam_runtime as runtime


class SteamTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.steam = self.root/"Steam home"
        self.apps = self.steam/"steamapps"
        self.library = self.root/"Other library"/"steamapps"
        self.apps.mkdir(parents=True)
        self.manifest = self.library/f"appmanifest_{steam.APP}.acf"
        self.source = self.library/"common/SimonTheSorcerer3D"
        (self.source/"Data").mkdir(parents=True)
        (self.source/"Data/Data.sim").write_bytes(b"fixture")
        (self.source/"Simon3D.exe").touch()
        (self.apps/"libraryfolders.vdf").write_text(f'"path" "{self.library.parent}"')
        self.base = self.root/"Remastered"
        self.gog = self.root/"GOG"
        self.gog.mkdir()
        self.game = self.base/"versions/es/Game"
        self.game.mkdir(parents=True)
        (self.game/steam.MARKER).write_text("{}")
        for ctx in (patch.object(steam,"BASE",self.base),patch.object(plus,"JUEGO",self.gog),
                    patch.dict(os.environ,{"SIMON_STEAM_APPS":str(self.apps),
                        "SIMON_STEAM_HOME":str(self.steam),"XDG_DATA_HOME":str(self.root/"data")},clear=True)):
            ctx.start()
            self.addCleanup(ctx.stop)
        self.write_manifest()

    def write_manifest(self, language="spanish", depot="1417955", state="4", extra=""):
        self.manifest.write_text(f'''"AppState"
        {{
            "appid" "{steam.APP}"
            "installdir" "SimonTheSorcerer3D"
            "StateFlags" "{state}"
            "buildid" "5678"
            "InstalledDepots" {{ "{depot}" {{ "manifest" "1234" }} }}
            "UserConfig" {{ "language" "{language}" }}
            {extra}
        }}''')

    def test_edition_rebuilds_temple_grounds_and_priests(self):
        source=["Z2SUB2TEMPLEGROUNDS.nif","Z2SUB2SOUVENIRPRIEST.nif","Z2SUB2BELLPRIEST.nif"]
        private=["groundsHD.nif","VendorHD.NIF","ringerHD.nif"]
        self.assertEqual(steam.ignore("Zone2Forest",source+private),private)

    def test_edition_rebuilds_opening_and_shared_flames(self):
        names = ["openingstory","CameraMoves","NatureHD","fairyHD.nif","TombFairyHD.nif"] + [
            entry[2] for entry in plus.prologue.SHARED_FIRES]
        self.assertEqual(steam.ignore("Data",["OpeningScene","flames.NIF"]+names),names)

    def test_selects_installed_depot(self):
        self.assertEqual(steam.manifest(),self.manifest)
        for name,(depot,code) in steam.DEPOTS.items():
            with self.subTest(name=name):
                self.write_manifest(name,depot)
                source,info=steam.ready(0)
                self.assertEqual(source,self.source)
                self.assertEqual(info["language"],code)
                self.assertEqual(info["manifest"],"1234")
                self.assertEqual(steam.game_for(info),self.base/"versions"/code/"Game")
        self.write_manifest("unsupported")
        with self.assertRaises(ValueError):
            steam.ready(0)

    def test_queued_language_is_never_copied(self):
        self.write_manifest(state="1026")
        self.assertIsNone(steam.current(self.manifest))
        self.write_manifest(extra='"MountedConfig" { "language" "english" }')
        self.assertIsNone(steam.current(self.manifest))
        self.write_manifest(depot="1417951",
            extra='"StagedDepots" { "1417955" { "manifest" "4321" } }')
        self.assertIsNone(steam.current(self.manifest))
        with self.assertRaises(ValueError):
            steam.ready(0)

    def test_active_game_checks_metadata_and_local_data(self):
        source,info=steam.ready(0)
        with self.assertRaises(ValueError):
            steam.active_game()
        (self.game/steam.MARKER).write_text(json.dumps(info))
        (self.game/"Data").mkdir()
        path=self.game/"Data/Data.sim"
        path.write_bytes((source/"Data/Data.sim").read_bytes())
        self.assertEqual(steam.active_game(),self.game)
        path.write_bytes(b"modified")
        with self.assertRaises(ValueError):
            steam.active_game()
        with patch.object(steam,"BASE",self.root/"Not installed"):
            self.assertEqual(steam.active_game(),self.gog)

    def test_aliases_are_idempotent_and_preserve_custom_scripts(self):
        (self.gog/".remastered-huellas.json").write_text("{}")
        for name in ("steam.sh","gog.sh"):
            (self.root/name).write_bytes(b"launcher")
        for folder in (self.game,self.gog):
            (folder/"Jugar.sh").write_bytes(b"local original")
            (folder/"Play.sh").symlink_to("Jugar.sh")
            (folder/"Settings.sh").write_bytes(b"custom")
            (folder/"Preview-HD.sh").symlink_to("custom-file")
            (folder/"Configurar.sh").write_bytes(b"custom")
            (folder/"Probar-HD.sh").write_bytes(b"custom")
        for _ in range(2):
            steam.ensure_launchers(self.game)
            for folder,name in ((self.game,"steam.sh"), (self.gog,"gog.sh")):
                self.assertEqual((folder/"Jugar.sh").read_bytes(),b"local original")
                self.assertFalse(os.path.lexists(folder/"Play.sh"))
                self.assertEqual((folder/name).resolve(),self.root/name)
                self.assertEqual((self.base/name).resolve(),self.root/name)
                self.assertEqual((folder/"Settings.sh").read_bytes(),b"custom")
                self.assertEqual(os.readlink(folder/"Preview-HD.sh"),"custom-file")
                self.assertEqual((folder/"Configurar.sh").read_bytes(),b"custom")
                self.assertEqual((folder/"Probar-HD.sh").read_bytes(),b"custom")
        (self.base/"steam.sh").unlink()
        (self.base/"steam.sh").write_bytes(b"custom")
        steam.ensure_launchers(self.game)
        self.assertEqual((self.base/"steam.sh").read_bytes(),b"custom")

    def test_existing_shortcuts_are_retired_on_upgrade(self):
        (self.gog/".remastered-huellas.json").write_text("{}")
        other=self.base/"versions/it/Game"
        other.mkdir(parents=True)
        (other/steam.MARKER).write_text("{}")
        original=self.game/"Remastered.json"
        original.write_bytes(b'{"fps_limit":45}')
        for name,action in (("Play.sh","play"), ("Settings.sh","settings"), ("Preview-HD.sh","preview")):
            path=self.base/name
            path.write_text('#!/bin/sh\nset -eu\ncd -- "$(dirname -- "$(readlink -f -- "$0")")"\n'
                            f'exec python3 -B ../mods/steam.py {action} "$@"\n')
            for folder in (self.root,self.game,self.gog,other):
                (folder/name).symlink_to(os.path.relpath(path,folder))
        (self.game/"Configurar.sh").write_text('#!/bin/sh\nset -eu\ncd -- "$(dirname -- "$0")"\n'
                                              'exec python3 -B ../mods/013_configurador.py abrir --juego "$PWD"\n')
        (self.root/"steam.sh").write_bytes(b"launcher")
        steam.ensure_launchers(self.game)
        for folder in (self.root,self.base,self.game,self.gog,other):
            for name in ("Play.sh","Settings.sh","Preview-HD.sh","Configurar.sh","Probar-HD.sh"):
                self.assertFalse(os.path.lexists(folder/name),folder/name)
        self.assertEqual(original.read_bytes(),b'{"fps_limit":45}')
        self.assertEqual((self.game/"steam.sh").resolve(),self.root/"steam.sh")
        self.assertEqual((other/"steam.sh").resolve(),self.root/"steam.sh")

    def test_shortcuts_leave_an_unmanaged_original_alone(self):
        (self.root/"gog.sh").write_bytes(b"launcher")
        (self.gog/"Play.sh").symlink_to("Jugar.sh")
        steam.ensure_launchers(self.game)
        self.assertEqual(list(self.gog.iterdir()),[self.gog/"Play.sh"])
        self.assertEqual(os.readlink(self.gog/"Play.sh"),"Jugar.sh")

    def test_edition_launchers_forward_arguments_from_other_directories(self):
        if os.name!="posix" or not shutil.which("readlink"):
            self.skipTest("Linux launchers")
        root=self.root/"Project with spaces"
        (root/"mods").mkdir(parents=True)
        (root/"mods/steam.py").write_text("import json,sys\nprint(json.dumps(sys.argv[1:]))\n")
        for name,args,flags in (("steam.sh",["preview","--status"],[]),
                                ("gog.sh",["/a path/with spaces","--install-only"],["play","--gog"])):
            script=root/name
            shutil.copy(plus.MODS.parent/name,script)
            script.chmod(0o755)
            alias=self.game/name
            alias.symlink_to(os.path.relpath(script,self.game))
            output=subprocess.check_output([alias,*args],cwd=self.gog)
            self.assertEqual(json.loads(output),flags+args)

    def test_decoder_repair_never_overwrites_or_follows_a_link(self):
        rel=Path("Redist/win32")
        src,dest=self.source/rel,self.game/rel
        src.mkdir(parents=True)
        (src/"Mp3dec.asi").write_bytes(b"decoder")
        (src/"other.dll").write_bytes(b"default")
        steam.ensure_audio(self.source,self.game)
        self.assertEqual((dest/"Mp3dec.asi").read_bytes(),b"decoder")
        (dest/"Mp3dec.asi").unlink()
        (dest/"other.dll").write_bytes(b"local")
        steam.ensure_audio(self.source,self.game)
        self.assertEqual((dest/"other.dll").read_bytes(),b"local")
        (dest/"Mp3dec.asi").unlink()
        (dest/"Mp3dec.asi").symlink_to(self.root/"elsewhere")
        with self.assertRaises(ValueError):
            steam.ensure_audio(self.source,self.game)
        self.assertFalse((self.root/"elsewhere").exists())

    def tools(self):
        compat=self.library/"compatdata"/steam.APP
        compat.mkdir(parents=True)
        for name in ("Selected Proton","Proton - Experimental"):
            tool=self.apps/"common"/name
            tool.mkdir(parents=True)
            (tool/"proton").touch(mode=0o755)
            (tool/"toolmanifest.vdf").write_text('"require_tool_appid" "42"')
        selected=self.apps/"common"/"Selected Proton"
        (compat/"config_info").write_text("1\n"+str(selected)+"/files/share/fonts/\n")
        (self.library/"appmanifest_42.acf").write_text('"StateFlags" "4"\n"installdir" "SLR"')
        entry=self.library/"common/SLR/_v2-entry-point"
        entry.parent.mkdir(parents=True)
        entry.touch(mode=0o755)
        return selected/"proton",entry

    def test_proton_default_runtime_private_prefix_and_renderer(self):
        proton,entry=self.tools()
        (self.game/"ddraw.dll").write_bytes(b"optional renderer")
        os.environ.update(WINEDLLOVERRIDES="ddraw=n,b;test=b;ddraw.dll=n",WINEPREFIX="old")
        os.environ["SIMON_WINDOW_SIZE"]="3440x1440"
        args=["wine","SimonPadPlus.exe","SimonPlus.exe"]
        cmd=runtime.command(self.game,args)
        self.assertEqual(cmd,[str(entry),"--verb=waitforexitandrun","--",str(proton),
                              "waitforexitandrun",*args[1:]])
        self.assertNotIn("WINEPREFIX",os.environ)
        self.assertEqual(os.environ["SIMON_WINDOW_SIZE"],"3440x1440")
        self.assertEqual(os.environ["WINEDLLOVERRIDES"],"ddraw=b;test=b")
        self.assertEqual(os.environ["STEAM_COMPAT_DATA_PATH"],str(self.root/"data/simon3d-remastered/proton"))
        self.assertEqual(os.environ["STEAM_COMPAT_INSTALL_PATH"],str(self.game))
        self.assertEqual(os.environ["SteamAppId"],steam.APP)
        self.assertFalse((self.library/"compatdata"/steam.APP/"pfx").exists())
        self.assertFalse("DXVK_CONFIG" in os.environ)
        os.environ["SIMON_RENDERER"]="d7vk"
        runtime.command(self.game,args)
        self.assertEqual(os.environ["WINEDLLOVERRIDES"],"ddraw=n,b;test=b")
        self.assertEqual((self.game/"ddraw.dll").read_bytes(),b"optional renderer")
        self.assertIn("d3d9.maxFrameRate",os.environ["DXVK_CONFIG"])

    def test_proton_fullscreen_passes_the_executable_and_arguments_directly(self):
        proton,entry=self.tools()
        for game in (["SimonPlus.exe","-snafu"],["SimonPadPlus.exe","SimonPlus.exe"]):
            with self.subTest(command=game):
                cmd=runtime.command(self.game,["wine",*game])
                self.assertEqual(cmd,[str(entry),"--verb=waitforexitandrun","--",str(proton),
                                      "waitforexitandrun",*game])

    def test_status_predicts_renderer_without_writing(self):
        self.tools()
        (self.game/"ddraw.dll").touch()
        env=os.environ.copy()
        self.assertEqual(runtime.describe(self.game),{
            "runtime":"Selected Proton","steam_linux_runtime":"SLR","renderer":"DirectDraw (built-in)"})
        self.assertEqual(os.environ.copy(),env)
        self.assertFalse((self.root/"data").exists())
        os.environ["SIMON_RENDERER"]="d7vk"
        self.assertEqual(runtime.describe(self.game)["renderer"],"D7VK")
        os.environ.update(SIMON_RUNTIME="wine",SIMON_RENDERER="builtin")
        self.assertEqual(runtime.describe(self.game)["runtime"],"Wine")

    def test_adapter_timing_replaces_d7vk_default_only(self):
        (self.game/"ddraw.dll").touch()
        os.environ.update(SIMON_RENDERER="d7vk",SIMON_FRAME_LIMITER="1")
        runtime.renderer(self.game, True)
        self.assertIn("d3d9.maxFrameRate = 0",os.environ["DXVK_CONFIG"])
        custom="d3d9.maxFrameRate = 75"
        os.environ["DXVK_CONFIG"]=custom
        runtime.renderer(self.game, True)
        self.assertEqual(os.environ["DXVK_CONFIG"],custom)
        del os.environ["DXVK_CONFIG"]
        os.environ["SIMON_FRAME_LIMITER"]="0"
        runtime.renderer(self.game, True)
        self.assertIn("d3d9.maxFrameRate = 60",os.environ["DXVK_CONFIG"])

    def test_wow64_on_supported_proton_only(self):
        proton,_=self.tools()
        args=["wine","explorer","SimonPlus.exe"]
        os.environ["SIMON_FRAME_LIMITER"]="1"
        with patch("os.uname") as info:
            info.return_value.machine="x86_64"
            self.assertFalse(runtime.describe(self.game, True)["proton_wow64"])
            proton.write_text("PROTON_USE_WOW64")
            self.assertTrue(runtime.describe(self.game, True)["proton_wow64"])
            self.assertNotIn("PROTON_USE_WOW64",os.environ)
            self.assertFalse(runtime.use_wow64(proton,"D7VK",True))
            self.assertFalse(runtime.use_wow64(proton,"DirectDraw (built-in)",False))
            runtime.command(self.game,args)
            self.assertEqual(os.environ["PROTON_USE_WOW64"],"1")
            os.environ["PROTON_USE_WOW64"]="0"
            runtime.command(self.game,args)
            self.assertFalse(runtime.describe(self.game, True)["proton_wow64"])
            self.assertEqual(os.environ["PROTON_USE_WOW64"],"0")

    def test_status_and_limit_only_for_current_run(self):
        import io
        self.tools()
        plus.opciones(self.game,dict(plus.INICIAL,frame_limiter=True,fps_limit=45))
        before=(self.game/plus.ARCHIVO).read_bytes()
        for value,expected in [(None,45),("230",230),("unlimited","unlimited")]:
            buf=io.StringIO()
            args=["steam.py","play","--status","--proton"]
            if value:
                args+=["--fps-limit",value]
            with patch.dict(os.environ), patch("sys.argv",args), patch("sys.stdout",buf):
                self.assertEqual(steam.main(),0)
            self.assertEqual(json.loads(buf.getvalue())["fps_limit"],expected)
        self.assertEqual((self.game/plus.ARCHIVO).read_bytes(),before)

    def test_preview_status_is_windowed_and_keeps_settings(self):
        import io
        self.tools()
        plus.opciones(self.game,dict(plus.INICIAL,completa=True,resolucion="3840x1600",hd=True))
        before=(self.game/plus.ARCHIVO).read_bytes()
        for action,size,full in [("play","3440x1440",True),("preview","1920x1080",False)]:
            buf=io.StringIO()
            with patch("sys.argv",["steam.py",action,"--proton","--status"]),patch(
                    "sys.stdout",buf),patch.object(plus,"monitor",return_value="3440x1440"):
                self.assertEqual(steam.main(),0)
            result=json.loads(buf.getvalue())
            self.assertEqual((result["resolution"],result["fullscreen"]),(size,full))
        self.assertEqual((self.game/plus.ARCHIVO).read_bytes(),before)

    def test_display_recovery_and_overrides_are_visible_in_status(self):
        import io
        self.tools()
        plus.opciones(self.game,dict(plus.INICIAL,completa=True,resolucion="1600x900",
                                   hd=True,libro=True))
        before=(self.game/plus.ARCHIVO).read_bytes()
        for desktop,args,size,full,notice in (
                ("3840x2400",[],"3840x2400",True,False),
                ("3840x2400",["--windowed"],"1600x900",False,False),
                ("3840x2400",["--windowed","1920x1200"],"1920x1200",False,False),
                ("5120x1440",[],"1600x900",False,True),
                (None,[],"1600x900",False,True)):
            buf=io.StringIO()
            with self.subTest(desktop=desktop,args=args),patch.dict(os.environ), \
                 patch("sys.argv",["steam.py","--status",*args]),patch("sys.stdout",buf), \
                 patch.object(plus,"monitor",return_value=desktop):
                self.assertEqual(steam.main(),0)
                result=json.loads(buf.getvalue())
                self.assertEqual((result["resolution"],result["fullscreen"]),(size,full))
                self.assertEqual("display_notice" in result,notice)
                if notice:
                    self.assertIn("F2",result["display_notice"])
                    self.assertIn(size,result["display_notice"])
                self.assertEqual((self.game/plus.ARCHIVO).read_bytes(),before)

    def test_explicit_and_unavailable_runtimes(self):
        args=["wine","SimonPlus.exe"]
        os.environ["SIMON_RUNTIME"]="proton"
        with self.assertRaisesRegex(ValueError,"not installed"):
            runtime.command(self.game,args)
        self.assertEqual(runtime.command(self.gog,args),args)
        self.tools()
        os.environ["SIMON_RUNTIME"]="wine"
        os.environ["SIMON_RENDERER"]="d7vk"
        with self.assertRaisesRegex(ValueError,"002"):
            runtime.command(self.game,args)
        (self.game/"ddraw.dll").touch()
        self.assertEqual(runtime.command(self.game,args),args)
        os.environ["SIMON_RENDERER"]="builtin"
        self.assertEqual(runtime.command(self.game,args),args)
        self.assertEqual(os.environ["WINEDLLOVERRIDES"],"ddraw=b")
        os.environ["SIMON_RUNTIME"]="unknown"
        with self.assertRaises(ValueError):
            runtime.command(self.game,args)

    def test_game_entry_does_not_depend_on_legacy_d7vk_script(self):
        (self.game/"settings.txt").write_bytes(b"device\r\n1024 * 768 * 32\r\n")
        with patch("subprocess.call",return_value=0) as call:
            for action,tail in (("play",["1024x768","--jugar"]),("preview",["1920x1080"])):
                self.assertEqual(steam.run_edition(self.game,action),0)
                self.assertEqual(call.call_args.args[0][2:],[str(plus.MODS/"plus.py"),*tail])
                self.assertEqual(call.call_args.kwargs["cwd"],self.game)
                env=call.call_args.kwargs["env"]
                self.assertNotIn("ddraw=n",env["WINEDLLOVERRIDES"])
                self.assertTrue(env["WINEPREFIX"].endswith("/simon3d-remastered/wine"))


if __name__=="__main__":
    unittest.main()
