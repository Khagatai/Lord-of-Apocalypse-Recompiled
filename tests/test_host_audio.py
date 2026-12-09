import os,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import title
class HostAudio(unittest.TestCase):
    @unittest.skipUnless(os.name=='nt','Windows SDL audio integration')
    def test_real_sdl_devices_and_streams_keep_master_gain(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'private',prefix='host-audio-') as temp:
            exe=Path(temp)/'check.exe';env=title.environment();env.update(SDL_AUDIO_DRIVER='dummy',LOA_MASTER_VOLUME='35',LOA_AUDIO_DIAGNOSTICS='1')
            result=subprocess.run([str(title.SDK/'bin/gcc.exe'),'-O2','-I'+str(title.SDK/'include'),'-I'+str(ROOT/'tools'),str(ROOT/'tests/test_host_audio.c'),str(ROOT/'tools/host_audio.c'),'-L'+str(title.SDK/'lib'),'-lSDL3','-Wl,--wrap=SDL_OpenAudioDevice','-Wl,--wrap=SDL_CloseAudioDevice','-o',str(exe)],env=env,capture_output=True,text=True,timeout=30)
            self.assertEqual(result.returncode,0,result.stderr)
            result=subprocess.run([str(exe)],env=env,capture_output=True,text=True,timeout=15)
            self.assertEqual(result.returncode,0,result.stdout+result.stderr);self.assertIn('PASS: real SDL',result.stdout)
if __name__=='__main__':unittest.main()
