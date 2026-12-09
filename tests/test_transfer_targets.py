import os,re,subprocess,sys,tempfile,unittest,shlex,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import title,runtime_assets,mip_runtime_patch

class TransferTargets(unittest.TestCase):
    @unittest.skipUnless(os.name=='nt','Windows Vulkan integration')
    def test_real_gpu_cold_transfer_and_alias_guards(self):
        build=title.build_directory('release')
        if not (build/'hd-renderer/transfer_targets.h').exists():self.skipTest('Build candidate renderer first')
        mip_runtime_patch.prepare(title.FRAMEWORK,build/'hd-renderer/ge_gpu.c')
        with tempfile.TemporaryDirectory(prefix='transfer-',dir=ROOT/'private') as temp:
            work=Path(temp);env=title.environment();runtime_assets.configure_fonts(env,build)
            includes=['-I'+str(p) for p in (ROOT/'tools',build/'hd-renderer',title.FRAMEWORK/'src/rt',title.FRAMEWORK/'src/core',title.FRAMEWORK/'src/ui',title.FRAMEWORK/'src/rt/gpu_sdl3vk',title.SDK/'include')]
            source=work/'ge_gpu.c';source.write_bytes(b'#define SR_GPU_COHERENCE_SELFTEST 1\n'+(build/'hd-renderer/ge_gpu.c').read_bytes()+b'\n#include "'+str(ROOT/'tests/transfer_gpu.h').replace('\\','/').encode()+b'"\n')
            obj=work/'ge.o';compiler=str(title.SDK/'bin/gcc.exe')
            # This manifest records the actual production flags even after an
            # incremental build whose dry run has no GE compilation command.
            profile=json.loads((build/'runtime_profile.json').read_text())['sections']['runtime']
            flags=next(v.removeprefix('CFLAGS=') for v in profile['entries'] if v.startswith('CFLAGS='))
            args=[compiler,*shlex.split(flags),*includes,'-c',str(source),'-o',str(obj)]
            result=subprocess.run(args,cwd=title.FRAMEWORK,env=env,capture_output=True,text=True,timeout=120)
            self.assertEqual(result.returncode,0,result.stderr)
            tokens=re.findall(r'"[^"]*"|\S+', (build/'link-objects.rsp').read_text());tokens=[('"'+obj.as_posix()+'"') if token.strip('"').endswith('/loa_ge_gpu.o') else token for token in tokens]
            rsp=work/'objects.rsp';rsp.write_text('\n'.join(tokens));wraps=list(dict.fromkeys(re.findall(r'-Wl,--wrap=[\w_]+',(build/'build-plan.log').read_text())))
            driver=work/'main.c';driver.write_text('#include "recomp.h"\n#include "ace.h"\n#include <stdio.h>\nint loa_transfer_gpu_check(void);\nint __wrap_main(int argc,char **argv){(void)argc;(void)argv;sr_mem_init();ace_init_from_env();gui_init("Transfer check");int ok=loa_transfer_gpu_check();gui_shutdown();return ok?0:1;}\n')
            exe=work/'check.exe';result=subprocess.run([compiler,'-O2',*includes,str(driver),'@'+str(rsp),*wraps,'-Wl,--wrap=main','-L'+str(title.SDK/'lib'),'-lSDL3','-lvulkan-1','-lmfplat','-lgdi32','-lole32','-lshell32','-luuid','-lwinmm','-lws2_32','-lcrypt32','-o',str(exe)],cwd=title.FRAMEWORK,env=env,capture_output=True,text=True,timeout=90)
            self.assertEqual(result.returncode,0,result.stderr)
            env.update(SR_VIDEO='vulkan',SR_GPU_GE='1',SR_ACE='off',SR_VSYNC='0',SR_TEX_SCALE='off',SR_TEX_REPLACE='',SR_WINDOW_HIDDEN='1',SR_HEADLESS='1',SR_GPU_SCALE='1',SR_UI_ROOT=str(title.FRAMEWORK),LOA_GPU_COLD_COPY='0')
            before=subprocess.run([str(exe)],env=env,cwd=work,capture_output=True,text=True,timeout=60);self.assertEqual(before.returncode,1,before.stdout+before.stderr)
            env['LOA_GPU_COLD_COPY']='1'
            for scale,twin,ssaa in [('1','off',1),('4','off',1),('8','off',1),('1','1',1),('4','1',1),('8','1',2)]:
                env.update(SR_GPU_SCALE=scale,SR_GPU_TWIN_COLOR=twin,SR_ACE='off' if twin=='off' else 'v1;tier=enhanced;text=off;notice=off;twin=on;ssaa='+str(ssaa))
                run=subprocess.run([str(exe)],env=env,cwd=work,capture_output=True,text=True,timeout=90)
                self.assertEqual(run.returncode,0,run.stdout+run.stderr);self.assertIn('PASS: cold GPU transfers',run.stdout)
            env.pop('LOA_GPU_COLD_COPY');env.update(SR_GPU_SCALE='1',SR_GPU_TWIN_COLOR='off',SR_ACE='off')
            run=subprocess.run([str(exe)],env=env,cwd=work,capture_output=True,text=True,timeout=60)
            self.assertEqual(run.returncode,0,run.stdout+run.stderr)

if __name__=='__main__':unittest.main()
