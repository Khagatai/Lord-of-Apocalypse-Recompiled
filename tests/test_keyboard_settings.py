import json,sys,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import keyboard_settings as keys,controller_settings as controls
class KeyboardSettings(unittest.TestCase):
    def test_defaults_and_side_buttons_roundtrip_preserve_controller(self):
        with tempfile.TemporaryDirectory() as temp:
            folder=Path(temp);prefs=folder/'keyboard.json';profile=folder/'profile.json'
            codes=keys.assign(keys.defaults(),0,515);codes=keys.assign(codes,2,516)
            before=controls.profile(controls.defaults())['psp_bindings']
            with patch.object(controls,'load',return_value=controls.defaults()):keys.save(codes,prefs,profile)
            self.assertEqual(keys.load(prefs),codes)
            value=json.loads(profile.read_text());self.assertEqual(value['psp_bindings'],before)
            self.assertEqual(value['keyboard_bindings'][0]['primary'],'mouse:x1')
            self.assertEqual(value['keyboard_bindings'][1]['primary'],'mouse:x2')
            with patch.object(keys,'load',return_value=codes):
                self.assertEqual(controls.profile(controls.defaults())['keyboard_bindings'],value['keyboard_bindings'])
            self.assertNotIn('aim',value)
    def test_reassign_moves_key_and_reserved_key_is_refused(self):
        codes=keys.assign(keys.defaults(),0,26)
        self.assertEqual(codes[0],26);self.assertEqual(codes[10],0)
        for source in (41,58,999,True):
            with self.assertRaises(ValueError):keys.assign(codes,0,source)
    def test_each_editor_preserves_the_other_device_in_the_active_profile(self):
        with tempfile.TemporaryDirectory() as temp:
            folder=Path(temp);profile=folder/'profile.json'
            pads=controls.assign(controls.defaults(),0,7)
            profile.write_text(json.dumps(controls.profile(pads)))
            before=json.loads(profile.read_text())['psp_bindings']
            kb=keys.assign(keys.defaults(),0,515);keys.save(kb,folder/'keyboard.json',profile)
            value=json.loads(profile.read_text());self.assertEqual(value['psp_bindings'],before)
            keyboard_before=value['keyboard_bindings']
            controls.save(controls.defaults(),folder/'controller.json',profile)
            self.assertEqual(json.loads(profile.read_text())['keyboard_bindings'],keyboard_before)
    def test_supervisor_ack_failure_preserves_previous_profile(self):
        with tempfile.TemporaryDirectory() as temp:
            folder=Path(temp);prefs=folder/'keyboard.json';profile=folder/'profile.json';bridge=keys.Bridge(folder,prefs,profile)
            codes=keys.assign(keys.defaults(),0,515)
            (folder/'keyboard-request.json').write_text(json.dumps(dict(sequence=1,codes=codes)));bridge.poll()
            before=profile.read_bytes();self.assertEqual(json.loads((folder/'keyboard-ack.json').read_text()),dict(sequence=1,ok=True))
            codes[0]=999
            (folder/'keyboard-request.json').write_text(json.dumps(dict(sequence=2,codes=codes)));bridge.poll()
            self.assertEqual(profile.read_bytes(),before)
            self.assertEqual(json.loads((folder/'keyboard-ack.json').read_text()),dict(sequence=2,ok=False))
if __name__=='__main__':unittest.main()
