import os,re,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import title,runtime_assets
class InputRuntime(unittest.TestCase):
    @unittest.skipUnless(os.name=='nt','Windows native SDL integration')
    def test_binding_capture_and_mouse_camera(self):
        build=title.build_directory('release')
        with tempfile.TemporaryDirectory(prefix='input-runtime-',dir=ROOT/'private') as temp:
            work=Path(temp);exe=work/'check.exe';env=title.environment();runtime_assets.configure_fonts(env,build)
            includes=['-I'+str(p) for p in (ROOT/'tools',title.FRAMEWORK/'src/rt',title.FRAMEWORK/'src/core',title.FRAMEWORK/'src/ui',title.SDK/'include')]
            wraps=list(dict.fromkeys(re.findall(r'-Wl,--wrap=[\w_]+',(build/'build-plan.log').read_text())))
            cmd=[str(title.SDK/'bin/gcc.exe'),'-O2',*includes,str(ROOT/'tests/test_input_runtime.c'),'@'+str(build/'link-objects.rsp'),*wraps,'-Wl,--wrap=main','-Wl,--wrap=loa_camera_mouse_context','-L'+str(title.SDK/'lib'),'-lSDL3','-lvulkan-1','-lmfplat','-lgdi32','-lole32','-lshell32','-luuid','-lwinmm','-lws2_32','-lcrypt32','-o',str(exe)]
            result=subprocess.run(cmd,cwd=title.FRAMEWORK,env=env,capture_output=True,text=True,timeout=90);self.assertEqual(result.returncode,0,result.stderr)
            env.update(SR_ACE='off',SR_VSYNC='0',SR_WINDOW_HIDDEN='1',NK_INPUT_PROFILE=str(ROOT/'config/controller-camera.json'))
            result=subprocess.run([str(exe)],cwd=work,env=env,capture_output=True,text=True,timeout=30)
            out=ROOT/'private/live-settings-review';out.mkdir(exist_ok=True);(out/'input-runtime.log').write_text(result.stdout+result.stderr)
            self.assertEqual(result.returncode,0,(result.stdout+result.stderr)[-3500:]);print(result.stdout)
if __name__=='__main__':unittest.main()
