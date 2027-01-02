"""Asset checks and camera interpolation tests, with optional local scene data."""
from pathlib import Path
import math
import struct
import tempfile
import unittest
import zlib

import camera_tracks as tracks
import model_images
import plus
import prologue as story


class CameraMotion(unittest.TestCase):
    def test_linear_camera_records_have_no_cached_tangents(self):
        rotation = struct.pack("<II22f",2,1,0,0,1,0,0,1,0,0,0,0,0,
                               2,-math.pi,0,1,0,0,0,-1,0,0,0)
        position = struct.pack("<II8f",2,1,0,1,2,3,2,4,5,6)
        data = rotation + position
        rot,offset = tracks.channel(data,0,True)
        self.assertEqual(offset,len(rotation))
        pos,end = tracks.channel(data,offset,False)
        self.assertEqual(end,len(data))
        self.assertEqual(rot,[(0,(1,0,0,0)),(2,(0,0,-1,0))])
        self.assertEqual(pos,[(0,(1,2,3)),(2,(4,5,6))])

    def test_xyz_camera_with_static_orientation_and_separate_translation(self):
        xyz = struct.pack("<II46x",1,4) + struct.pack("<IIff",1,1,0,.4)*3
        self.assertEqual(tracks.channel(xyz,0,True),([],len(xyz)))
        with self.assertRaisesRegex(ValueError,"XYZ"):
            tracks.channel(xyz[:-16]+struct.pack("<II",2,1),0,True)

    def test_linear_run_eases_and_hits_the_original_mark_on_time(self):
        keys = [(17,(1,0,0)),(23,(31,0,0))]
        out = tracks.sample(keys)
        self.assertEqual((out[0],out[-1]),tuple(keys))
        self.assertGreater(len(out),10)
        speeds = [(b[0]-a[0])/(t1-t0) for (t0,a),(t1,b) in zip(out,out[1:])]
        self.assertTrue(all(v > 0 for v in speeds))
        self.assertLess(max(speeds[0],speeds[-1]),.05)
        self.assertLess(max(speeds),6.1)
        self.assertAlmostEqual(out[len(out)//2][1][0],16)

    def test_round_a_corner_without_stopping_or_blending_across_a_cut(self):
        route = [(0,(0,0,0)), (2,(2,0,0)), (6,(2,6,0))]
        curve = tracks.sample(route)
        i = curve.index(route[1])
        a,b = curve[i-1],curve[i+1]
        left = tuple((3*x-4*y+z)/(2*(2-a[0]))
                     for x,y,z in zip(route[1][1],a[1],curve[i-2][1]))
        right = tuple((4*y-3*x-z)/(2*(b[0]-2))
                      for x,y,z in zip(route[1][1],b[1],curve[i+2][1]))
        self.assertGreater(min(*left[:2],*right[:2]),.4)
        self.assertLess(math.dist(left,right),.1)
        split = tracks.sample(route,{60})
        self.assertTrue(all(x <= 2 and y >= 0 for _,(x,y,_) in split))
        self.assertLess(math.dist(split[i-1][1],split[i][1]),.004)

    def test_hold_and_single_frame_change_do_not_turn_into_a_pan(self):
        keys = [(0,(1,2,3)),(36,(1,2,3)),(37,(1,2,4)),(37+1/30,(20,40,50))]
        out = tracks.sample(keys)
        self.assertEqual(out[:2],keys[:2])
        self.assertEqual(out[-2:],keys[-2:])
        packed = tracks.position_keys(out)
        self.assertEqual(tracks.channel(packed,0,False)[1],len(packed))
        # No movement can leak into the hold through cached coefficients.
        self.assertEqual(struct.unpack_from("<12f",packed,24),(0.,)*12)

    def test_rotation_follows_short_arc_across_quaternion_sign_change(self):
        a,b = (1,0,0,0),(-.8,0,0,-.6)
        result = tracks.sample([(0,a),(1,b)],rotation=True)
        self.assertTrue(all(abs(tracks.dot(q,q)-1) < 1e-6 for _,q in result))
        self.assertTrue(all(tracks.dot(q0,q1) > .98 for (_,q0),(_,q1) in zip(result,result[1:])))
        self.assertAlmostEqual(abs(tracks.dot(result[-1][1],b)),1)
        encoded = tracks.rotation_keys(result)
        decoded,end = tracks.channel(encoded,0,True)
        self.assertEqual(end,len(encoded))
        for (t,q),(t2,q2) in zip(result,decoded):
            self.assertAlmostEqual(t,t2,places=5)
            self.assertAlmostEqual(tracks.dot(q,q2),1,places=5)

    def test_camera_cues_use_script_commands_and_ignore_dialogue(self):
        raw = (b'SwitchToCamera TEST_PAN\r\nAnimate scene 150 280 // zoom\r\n'
               b'animate test_Bip01 180 190\r\nMessage "switchtocamera other" 1\r\n'
               b'switchtocamera still\r\nAnimate scene loop 1 4\r\n')
        script = bytes(255-c if c>32 else c for c in raw)
        self.assertEqual(tracks.shots(script),{b"pan":{150,280},b"still":set()})


class OpeningAssets(unittest.TestCase):
    def test_effective_switches(self):
        cfg = plus.validar_opciones({"journal":True})
        self.assertTrue(all(cfg[plus.CLAVES[n]] for n in range(97,101)))
        low = plus.scene_options(dict(cfg,hd_textures=False))
        self.assertTrue(low["intro_cameras"])
        for n in (97,98,99):
            self.assertFalse(low[plus.CLAVES[n]])
        self.assertFalse(plus.validar_opciones(dict(cfg,intro_cameras=False))["intro_cameras"])

    def test_four_distinct_recap_planes_per_language(self):
        unique = [set() for _ in range(4)]
        for lang in plus.LANGUAGES:
            name,w,h,slots = story.recap_planes(lang)[0]
            self.assertEqual(len(slots),4)
            self.assertEqual(tuple(s[0] for s in slots),(1,0,11,6))
            data = plus.texture_bytes(name,2)
            self.assertEqual(len(data),4*w*h*4)
            self.assertEqual(data[:3],bytes((255,226,36)))
            for n,limit in enumerate((721,962,1024,1024)):
                plane = data[n*w*h*4+3:(n+1)*w*h*4:4]
                unique[n].add(zlib.crc32(plane))
                self.assertEqual(max(plane),255)
                self.assertFalse(any(plane[:12*w]) or any(plane[(limit-12)*w:]))
                self.assertFalse(any(plane[::w]) or any(plane[w-1::w]))
        self.assertEqual([len(s) for s in unique],[len(plus.LANGUAGES)]*4)

    def test_invalid_or_incomplete_recap_cannot_be_installed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/"prologue").mkdir()
            for data in (b"bad",zlib.compress(b"small"),zlib.compress(bytes(4*1024**2))+b"extra"):
                (root/"prologue/Recap.en.a8z").write_bytes(data)
                with self.assertRaises(ValueError):
                    story.recap_pixels(root,"en",2)

    def test_mouth_shapes_and_blinks_are_distinct(self):
        for name,w,h,frames in story.WORKSHOP+story.CEREMONY:
            if name.split("/")[-1] in ("RuntFace","Priest","Sage","Adept","Companion"):
                raw = plus.texture_bytes(name,1)
                size = w*h*3
                self.assertEqual(len(raw),size*len(frames))
                poses = [raw[i:i+size] for i in range(0,len(raw),size)]
                self.assertEqual(len(set(poses)),len(poses))
                self.assertEqual(len({p[:size//8] for p in poses}),1)

    def test_flames_have_transparency_and_keep_the_loop_length(self):
        for loop in (story.CANDLES,story.FIRE):
            self.assertEqual([key[-1] for key in loop],list(range(11)))
            _,_,_,name,w,h,_ = loop[0]
            alpha = plus.texture_bytes(name,2)[3::4]
            frames = [alpha[i:i+w*h] for i in range(0,len(alpha),w*h)]
            self.assertEqual(len(alpha),11*w*h)
            self.assertEqual(len(set(frames)),11)
            for mask in frames:
                self.assertLess(min(mask),4)
                self.assertGreater(max(mask),220)
                self.assertLess(max(mask[:w]),35)
                self.assertGreater(max(mask[-8*w:]),100)


DATA = plus.JUEGO/"Data"
INTRO = DATA/"OpeningScene"


@unittest.skipUnless((INTRO/"OpeningScene.sim").is_file(),"Local game required")
class OpeningModels(unittest.TestCase):
    def assert_camera_keys_preserved(self, source, updated):
        prev = list(tracks.cameras(source))
        after = list(tracks.cameras(updated))
        self.assertEqual([c.name for c in prev],[c.name for c in after])
        i = j = 0
        for old,new in zip(prev,after):
            self.assertEqual(source[i:old.start],updated[j:new.start])
            i,j = old.end,new.end
            for key in ("positions","rotations"):
                points = getattr(new,key)
                converted = dict(points)
                self.assertEqual(len(converted),len(points))
                for time,vector in getattr(old,key):
                    value = converted[time]
                    if key == "positions":
                        self.assertEqual(vector,value)
                    else:
                        self.assertAlmostEqual(abs(tracks.dot(vector,value)),1,places=5)
        self.assertEqual(source[i:],updated[j:])
        return sum(a.positions!=b.positions or a.rotations!=b.rotations
                   for a,b in zip(prev,after))

    def test_smoothing_only_changes_the_active_camera_channels(self):
        script = (INTRO/"OpeningScene.sim").read_bytes()
        cuts = tracks.shots(script)
        for model,count in ((story.PICTURE,1),(story.TOWER,5),(story.AWAKENING,2),(story.TEMPLE,3)):
            source = (INTRO/model).read_bytes()
            updated = story.scene(source,model,(),None,clips=cuts)
            self.assertEqual(self.assert_camera_keys_preserved(source,updated),count)

    def test_wide_pullback_clears_the_candle_and_eases_the_turn(self):
        source = (INTRO/story.PICTURE).read_bytes()
        cuts = tracks.shots((INTRO/"OpeningScene.sim").read_bytes())
        normal = story.scene(source,story.PICTURE,(),None,4/3,cuts)
        wide = story.scene(source,story.PICTURE,(),None,21/9,cuts)
        self.assertEqual(normal,tracks.smooth(source,cuts))
        self.assertEqual(wide,story.scene(source,story.PICTURE,(),None,16/9,cuts))
        self.assertEqual(source,story.scene(source,story.PICTURE,(),None,21/9))

        def camera(data):
            return next(t for t in tracks.cameras(data) if t.name == b"introcam1")

        def clearance(data):
            # World bounds of the wax in the separately loaded workshop.
            low,high = (295.49,176.69,3456.32),(310.69,192.67,3486.24)
            track = camera(data)
            handles = tracks.bezier_handles(data,track)
            path,_ = tracks.clip_anchors(data,track,range(1180,1390),handles,False)
            return min(math.sqrt(sum(max(l-x,x-h,0)**2 for x,l,h in zip(p,low,high)))
                       for _,p in path)

        self.assertEqual(clearance(normal),0)
        self.assertGreater(clearance(wide),15)
        old,new = camera(normal),camera(wide)
        for a,b in ((old.positions,new.positions),(old.rotations,new.rotations)):
            self.assertEqual([t for t,_ in a],[t for t,_ in b])
            self.assertEqual(a[:2]+a[-2:],b[:2]+b[-2:])
        for (t,p),(s,q) in zip(new.rotations,new.rotations[1:]):
            cosine = abs(tracks.dot(tracks.unit(p),tracks.unit(q)))
            angle = 2*math.degrees(math.acos(min(1.,cosine)))
            self.assertLess(angle/(s-t),24)

    def test_camera_interpolation_across_the_game_in_memory(self):
        # Exercise all supported key formats on the local game. This test
        # bypasses script selection and never installs the resulting files.
        changed = models = 0
        for path in DATA.rglob("*"):
            if (path.suffix.lower() != ".nif" or path.stem.lower().endswith("hd")
                    or path.parent.name in ("OpeningStory","Openingfolio","CameraMoves","NatureHD")):
                continue
            source = path.read_bytes()
            if b"NiCamera" not in source:
                continue
            clips = {track.name:set() for track in tracks.cameras(source)}
            if clips:
                with self.subTest(model=path.relative_to(DATA)):
                    updated = tracks.smooth(source,clips)
                    n = self.assert_camera_keys_preserved(source,updated)
                    changed += n
                    models += bool(n)
        self.assertGreaterEqual(models,102)
        self.assertGreaterEqual(changed,179)

    def test_camera_edits_and_artwork_preserve_one_another(self):
        source = (INTRO/story.PICTURE).read_bytes()
        cuts = tracks.shots((INTRO/"OpeningScene.sim").read_bytes())
        art = story.scene(source,story.PICTURE,story.PORTRAIT,plus.texture_bytes)
        both = story.scene(source,story.PICTURE,story.PORTRAIT,plus.texture_bytes,clips=cuts)
        self.assertEqual(tracks.smooth(art,cuts),both)
        self.assertEqual([im.width for im in model_images.images(both)],[256,2048])
        with self.assertRaisesRegex(ValueError,"Unrecognized"):
            story.scene(source[:-2],story.PICTURE,story.PORTRAIT,plus.texture_bytes)

    def test_title_and_text_cannot_obscure_each_other(self):
        source = (INTRO/story.CRAWL).read_bytes()
        for aspect in (4/3,16/9,64/27):
            data = story.fit_crawl(source,aspect)
            last = math.inf
            for node,mesh,_,_ in story.PLANES:
                z = struct.unpack_from("<f",data,node+27)[0]
                edges = [z+struct.unpack_from("<f",data,mesh+128+12*j)[0] for j in range(4)]
                self.assertGreater(last-max(edges),.09)
                last = min(edges)
            self.assertAlmostEqual(struct.unpack_from("<f",data,story.PLANES[0][1]+252)[0],
                                   .705,places=5)

    def test_script_texture_index_and_default_slot_show_the_same_recap(self):
        source = (INTRO/story.CRAWL).read_bytes()
        for lang in plus.LANGUAGES:
            groups = story.recap_planes(lang)
            data = story.scene(source,story.CRAWL,groups,plus.texture_bytes,aspect=16/9)
            frames = list(model_images.images(data))
            for slot,default in enumerate((1,0,11,6)):
                a = frames[default]
                self.assertEqual((a.width,a.height,a.kind),(1024,1024,2))
                if lang in ("fr","it"):
                    slots = (2,4,5,7) if lang=="fr" else (10,3,8,9)
                    b = frames[slots[slot]]
                    self.assertEqual(data[a.start:a.end],data[b.start:b.end])

    def test_pyramid_stair_quads_only_change_the_uv_pairs(self):
        source = (INTRO/story.TEMPLE).read_bytes()
        result = story.temple_steps(source)
        restored = bytearray(result)
        for start,(count,) in story.surfaces(source,story.STAIRS,"test"):
            for i in range(4):
                offset = start+227+i*12
                u,v = struct.unpack_from("<ff",result,offset)
                self.assertIn(round(u,3),(.075,.925))
                self.assertIn(v,(0.,count/4))
                restored[offset:offset+8] = source[offset:offset+8]
        self.assertEqual(source,restored)

    def test_shared_flame_stacks_in_local_models(self):
        for folder,name,target,loop in story.SHARED_FIRES:
            source = (plus.JUEGO/folder/name).read_bytes()
            self.assertNotEqual(name.lower(),target.lower())
            result = plus.model_textures(source,loop)
            self.assertEqual(len(result)-len(source),sum((a*b-w*h)*4 for w,h,_,_,a,b,_ in loop))
