import os,re,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import title,live_settings_patch,runtime_assets
class LiveSettings(unittest.TestCase):
    def test_unknown_sources_are_rejected(self):
        for name in live_settings_patch.PINS:
            with self.assertRaisesRegex(ValueError,'hash mismatch'):live_settings_patch.render(name,b'unknown')
    @unittest.skipUnless(os.name=='nt','Windows Vulkan integration')
    def test_real_renderer_live_transitions(self):
        build=title.build_directory('release')
        if not (build/'loa_live_present.o').exists():self.skipTest('Build release runtime first')
        with tempfile.TemporaryDirectory(prefix='live-settings-',dir=ROOT/'private') as temp:
            work=Path(temp);env=title.environment();runtime_assets.configure_fonts(env,build)
            includes=['-I'+str(p) for p in (ROOT/'tools',title.FRAMEWORK/'src/rt',title.FRAMEWORK/'src/core',title.FRAMEWORK/'src/ui',title.FRAMEWORK/'src/rt/gpu_sdl3vk',title.SDK/'include')]
            source=work/'ge_gpu.c';source.write_bytes(b'#define LOA_LIVE_REBUILD_TEST 1\n'+(build/'hd-renderer/ge_gpu.c').read_bytes()+b'\n#include "'+str(ROOT/'tests/live_settings_gpu.h').replace('\\','/').encode()+b'"\n')
            obj=work/'ge.o';compiler=str(title.SDK/'bin/gcc.exe')
            result=subprocess.run([compiler,'-O2',*includes,'-c',str(source),'-o',str(obj)],env=env,capture_output=True,text=True,timeout=90)
            self.assertEqual(result.returncode,0,result.stderr)
            # Keep every production object except the GE object carrying test seams.
            tokens=re.findall(r'"[^"]*"|\S+', (build/'link-objects.rsp').read_text())
            tokens=[('"'+obj.as_posix()+'"') if token.strip('"').endswith('/loa_ge_gpu.o') else token for token in tokens]
            rsp=work/'objects.rsp';rsp.write_text('\n'.join(tokens))
            wraps=list(dict.fromkeys(re.findall(r'-Wl,--wrap=[\w_]+',(build/'build-plan.log').read_text())))
            exe=work/'check.exe'
            result=subprocess.run([compiler,'-O2',*includes,str(ROOT/'tests/test_live_settings.c'),'@'+str(rsp),*wraps,'-Wl,--wrap=main','-L'+str(title.SDK/'lib'),'-lSDL3','-lvulkan-1','-lmfplat','-lgdi32','-lole32','-lshell32','-luuid','-lwinmm','-lws2_32','-lcrypt32','-o',str(exe)],cwd=title.FRAMEWORK,env=env,capture_output=True,text=True,timeout=90)
            self.assertEqual(result.returncode,0,result.stderr)
            env.update(SR_VIDEO='vulkan',SR_GPU_GE='1',SR_ACE='off',SR_VSYNC='0',SR_TEX_SCALE='off',SR_TEX_REPLACE='',SR_GPU_SCALE='1',LOA_MASTER_VOLUME='100',SR_UI_ROOT=str(title.FRAMEWORK))
            for key in ('SR_WINDOW_HIDDEN','LOA_ONLINE_PORT','LOA_ONLINE_TOKEN'):env.pop(key,None)
            out=ROOT/'private/live-settings-review';out.mkdir(exist_ok=True)
            for pack in (False,True):
                if pack:
                    folder=work/'synthetic-pack';folder.mkdir();(folder/'textures.ini').write_text('[options]\nhash = quick\n')
                    env.update(SR_ACE='v1;tier=enhanced;af=0;text=off;readout=off;notice=off;wide=off;smooth=off;sas=off;tess=off;twin=off;texpack=on',SR_TEX_REPLACE=str(folder))
                result=subprocess.run([str(exe)],env=env,cwd=work,capture_output=True,text=True,timeout=60)
                (out/('native-pack.log' if pack else 'native.log')).write_text(result.stdout+result.stderr)
                self.assertEqual(result.returncode,0,(result.stdout+result.stderr)[-5000:])
                if pack:self.assertIn('loaded synthetic pack switches',result.stdout)
                print(result.stdout)
if __name__=='__main__':unittest.main()
