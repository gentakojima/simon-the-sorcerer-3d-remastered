"""Game-wide camera compilation on small, synthetic NetImmerse tracks."""
import math
import struct
import unittest

import camera_tracks as tracks
import plus


def script(plain):
    return bytes(255-x if x > 32 else x for x in plain)


def record(kind, payload):
    return struct.pack("<I",len(kind))+kind+payload


def rig(position, rotation=bytes(4), name=b"FlyCam", extra=False):
    """Make only the camera hierarchy, plus a non-camera animation."""
    parent = bytearray(106)
    struct.pack_into("<I",parent,0,20)
    struct.pack_into("<II",parent,98,1,30)
    node = bytearray(142+len(name))
    struct.pack_into("<II",node,0,10,len(name))
    node[8:8+len(name)] = name
    struct.pack_into("<II",node,len(name)+98,2 if extra else 1,20)
    actor = bytearray(146)
    struct.pack_into("<II4s",actor,0,40,4,b"Head")
    struct.pack_into("<II",actor,102,1,50)
    return (record(b"Ni3dsAnimationNode",actor+bytes(36))+
            record(b"Ni3dsAnimationNode",node+rotation+position)+
            record(b"NiNode",parent)+record(b"NiCamera",struct.pack("<I",30)))


def linear(points):
    return struct.pack("<II",len(points),1)+b"".join(
        struct.pack("<4f",t,*pos) for t,pos in points)


class CameraTracks(unittest.TestCase):
    def test_controller_cues_are_local_to_each_model(self):
        sim = script(b"PrependNodeNames Tower A_\n"
                     b"PrependNodeNames Castle B_\n"
                     b"Animate Tower 5 80\n"
                     b"Animate A_Camera01Parent JoinTo 20 50 // stop\n"
                     b"Animate B_Camera01Parent 7 11\n"
                     b"Animate A_Bip01 loop 9 23\n"
                     b"Animate A_Hint_Cam 25 40\n"
                     b'Message "Animate Camera01Parent 15 20"\n')
        names = [b"camera01",b"hint_cam"]
        clips,direct = tracks.model_cues(names,sim,"Data/TOWER.nif")
        self.assertEqual(clips,{b"camera01":{5,20,50,80}, b"hint_cam":{5,25,40,80}})
        self.assertEqual(direct,{b"camera01":{20,50}, b"hint_cam":{25,40}})

    def test_without_a_script_only_isolated_moving_cameras_change(self):
        static = rig(linear([(0,(0,0,0)),(6,(0,0,0))]))
        self.assertIs(tracks.smooth_all(static),static)
        camera = linear([(0,(0,0,0)),(6,(0,6,0))])
        shared = rig(camera,extra=True)
        self.assertIs(tracks.smooth_all(shared),shared)
        source = rig(camera)
        result = tracks.smooth_all(source)
        before, = tracks.cameras(source)
        after, = tracks.cameras(result)
        self.assertEqual(source[:before.position_start],result[:after.position_start])
        self.assertEqual(source[before.end:],result[after.end:])
        self.assertGreater(len(after.positions),2)
        self.assertEqual([after.positions[0],after.positions[-1]],before.positions)

    def test_flyby_controller_preserves_visible_start_and_stop_between_keys(self):
        position = linear([(0,(0,0,0)),(10,(300,0,0))])
        rotation = tracks.rotation_keys([(0,(1,0,0,0)),(10,(0,0,0,1))])
        data = rig(position,rotation)
        sim = script(b"Animate openfly_FlyCamParent 30 270\n")
        result = tracks.smooth_all(data,sim,model="openfly.nif")
        camera, = tracks.cameras(result)
        for t in (1,9):
            self.assertEqual(dict(camera.positions)[t],(30*t,0,0))
            angle = t*math.pi/20
            self.assertAlmostEqual(dict(camera.rotations)[t][3],math.sin(angle),places=6)
        start = next(i for i,(t,p) in enumerate(camera.positions) if t==1)
        self.assertLess(camera.positions[start+1][1][0]-30,.03)

    def test_authored_curve_is_preserved_through_a_narrow_turn(self):
        # A two-key arch, with an explicit halfway pause set by the script.
        position = struct.pack("<II32f",2,2,
            0,0,0,0, 0,0,0, 4,4,0, 0,-4,0, 0,0,0,
            2,4,0,0, 4,-4,0, 0,0,0, 0,0,0, 0,0,0)
        data = rig(position)
        camera, = tracks.cameras(tracks.smooth_all(data))
        self.assertGreater(dict(camera.positions)[1][1],.8)
        sim = script(b"Animate FlyCamParent 0 30\nAnimate FlyCamParent 30 60\n")
        camera, = tracks.cameras(tracks.smooth_all(data,sim))
        self.assertEqual(dict(camera.positions)[1],(2,1,0))

    def test_single_frame_cut_between_dollies_keeps_its_coefficients(self):
        keys = [(0,(0,1,2)),(1,(2,2,2)),(1+1/30,(20,40,10)),(3,(21,40,10))]
        for payload in (linear(keys),tracks.position_keys(keys)):
            data = rig(payload)
            updated = tracks.smooth_all(data)
            camera, = tracks.cameras(updated)
            i = camera.positions.index(keys[1])
            self.assertEqual(camera.positions[i+1][1],keys[2][1])
            offset = camera.position_start+8+64*i
            # The neighbouring shots must stop on their own side of the cut.
            self.assertEqual(updated[offset+16:offset+28],bytes(12))
            self.assertEqual(updated[offset+92:offset+104],bytes(12))
            if tracks.integer(payload,4)==2:
                self.assertEqual(updated[offset+28:offset+64],payload[100:136])
                self.assertEqual(updated[offset+80:offset+92],payload[152:164])
            else:
                self.assertEqual(struct.unpack_from("<9f",updated,offset+28),
                                 (18,38,8,0,0,0,0,0,0))

    def test_short_move_spends_more_time_ramping_while_hitting_the_marks(self):
        keys = [(0,(0,0,0)),(2,(2,0,0))]
        out = tracks.sample(keys)
        self.assertEqual((out[0],out[-1]),tuple(keys))
        self.assertAlmostEqual(dict(out)[1][0],1)
        # At a quarter of the duration the new ramp covers about 13.7%.
        self.assertAlmostEqual(dict(out)[.5][0]/2,
                               tracks.ramp(.25,.32)/.68)
        self.assertLess(dict(out)[.5][0]/2,.14)


DATA = plus.JUEGO/"Data"


@unittest.skipUnless((DATA/"Openingflyby/openfly.nif").is_file(),"Local game required")
class InstalledCameras(unittest.TestCase):
    def test_all_moving_rigs_outside_the_opening_scene(self):
        models = moving = 0
        for sim in DATA.glob("*/*.sim"):
            if sim.parent.name in ("OpeningScene","OpeningStory","Openingfolio"):
                continue
            commands = sim.read_bytes()
            for model in sim.parent.iterdir():
                if model.suffix.lower()!=".nif" or model.stem.lower().endswith("hd"):
                    continue
                source = model.read_bytes()
                result = tracks.smooth_all(source,commands,model=model.name)
                if result is source:
                    continue
                with self.subTest(model=model.name):
                    before,after = list(tracks.cameras(source)),list(tracks.cameras(result))
                    self.assertEqual([t.name for t in before],[t.name for t in after])
                    i = j = 0
                    for a,b in zip(before,after):
                        self.assertEqual(source[i:a.start],result[j:b.start])
                        i,j = a.end,b.end
                        moving += a.rotations!=b.rotations or a.positions!=b.positions
                        for old,new in ((a.rotations,b.rotations),(a.positions,b.positions)):
                            poses = dict(new)
                            self.assertEqual(len(new),len(poses))
                            for time,p in old:
                                if len(p)==4:
                                    self.assertAlmostEqual(abs(tracks.dot(p,poses[time])),1,places=5)
                                else:
                                    self.assertEqual(p,poses[time])
                    self.assertEqual(source[i:],result[j:])
                    models += 1
        self.assertEqual((models,moving),(98,167))
