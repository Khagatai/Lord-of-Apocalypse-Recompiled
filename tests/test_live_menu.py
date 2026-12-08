import os,re,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import title,runtime_assets
class LiveMenu(unittest.TestCase):
    @unittest.skipUnless(os.name=='nt','Native Windows SDL/Vulkan integration')
    def test_running_presenter_and_input_claim_at_30_and_60(self):
        build=title.build_directory('release')
        with tempfile.TemporaryDirectory(prefix='live-menu-',dir=ROOT/'private') as temp:
            work=Path(temp);env=title.environment();runtime_assets.configure_fonts(env,build)
            includes=['-I'+str(p) for p in (ROOT/'tools',title.FRAMEWORK/'src/rt',title.FRAMEWORK/'src/core',title.FRAMEWORK/'src/ui',title.FRAMEWORK/'src/rt/gpu_sdl3vk',title.SDK/'include')]
            wraps=list(dict.fromkeys(re.findall(r'-Wl,--wrap=[\w_]+',(build/'build-plan.log').read_text())))
            exe=work/'check.exe'
            cmd=[str(title.SDK/'bin/gcc.exe'),'-O2',*includes,str(ROOT/'tests/test_live_menu.c'),'@'+str(build/'link-objects.rsp'),*wraps,'-Wl,--wrap=main','-Wl,--wrap=sched_pause_request','-Wl,--wrap=SDL_GetGamepads','-Wl,--wrap=SDL_OpenGamepad','-L'+str(title.SDK/'lib'),'-lSDL3','-lvulkan-1','-lmfplat','-lgdi32','-lole32','-lshell32','-luuid','-lwinmm','-lws2_32','-lcrypt32','-o',str(exe)]
            result=subprocess.run(cmd,cwd=title.FRAMEWORK,env=env,capture_output=True,text=True,timeout=90)
            self.assertEqual(result.returncode,0,result.stderr)
            env.update(SR_VIDEO='vulkan',SR_GPU_GE='1',SR_ACE='off',SR_VSYNC='0',SR_WINDOW_HIDDEN='0',SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS='1',
                       SR_AUDIO='null',SR_UI_ROOT=str(title.FRAMEWORK),LOA_SETTINGS_DIR=str(work),NK_INPUT_PROFILE=str(ROOT/'config/controller-camera.json'))
            for key in ('SR_HEADLESS','SR_NOINPUT','SR_PADSCRIPT','LOA_ONLINE_PORT','LOA_ONLINE_TOKEN'):env.pop(key,None)
            out=ROOT/'private/live-settings-review';out.mkdir(exist_ok=True)
            for fps in (30,60):
                result=subprocess.run([str(exe),str(fps)],cwd=work,env=env,capture_output=True,text=True,timeout=40)
                (out/f'live-menu-{fps}.log').write_text(result.stdout+result.stderr)
                self.assertEqual(result.returncode,0,(result.stdout+result.stderr)[-4000:])
                self.assertIn(f'PASS: live F1 at {fps} FPS',result.stdout)
                self.assertNotIn('Vulkan menu draw failed',result.stderr)
                print(result.stdout)
if __name__=='__main__':unittest.main()
