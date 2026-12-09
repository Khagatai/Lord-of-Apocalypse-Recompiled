import json,os,re,shlex,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import title,mip_runtime_patch,runtime_assets,custom_textures,texture_pack
class TextureTransitions(unittest.TestCase):
    @unittest.skipUnless(os.name=='nt','Windows Vulkan integration')
    def test_real_vulkan_mip_transitions(self):
        build=title.build_directory('release')
        if not (build/'loa_ge_gpu.o').exists():self.skipTest('Build release runtime first')
        mip_runtime_patch.prepare(title.FRAMEWORK,build/'hd-renderer/ge_gpu.c')
        with tempfile.TemporaryDirectory(prefix='mip-transitions-',dir=ROOT/'private') as temp:
            work=Path(temp);env=title.environment();runtime_assets.configure_fonts(env,build)
            includes=['-I'+str(p) for p in (ROOT/'tools',build/'hd-renderer',title.FRAMEWORK/'src/rt',title.FRAMEWORK/'src/core',title.FRAMEWORK/'src/ui',title.FRAMEWORK/'src/rt/gpu_sdl3vk',title.SDK/'include')]
            source=work/'ge_gpu.c';source.write_bytes(b'#define SR_SELFTEST_BUILD_ROOT "."\n#define SR_GPU_COHERENCE_SELFTEST 1\n#define SR_GPU_TEXSCALE_SELFTEST 1\n'+(build/'hd-renderer/ge_gpu.c').read_bytes()+b'\n#include "'+str(ROOT/'tests/texture_transitions_gpu.h').replace('\\','/').encode()+b'"\n')
            obj=work/'ge.o';compiler=str(title.SDK/'bin/gcc.exe')
            entries=json.loads((build/'runtime_profile.json').read_text())['sections']['runtime']['entries'];flags=next(v.removeprefix('CFLAGS=') for v in entries if v.startswith('CFLAGS='))
            result=subprocess.run([compiler,*shlex.split(flags),*includes,'-c',str(source),'-o',str(obj)],cwd=title.FRAMEWORK,env=env,capture_output=True,text=True,timeout=120);self.assertEqual(result.returncode,0,result.stderr)
            tokens=re.findall(r'"[^"]*"|\S+', (build/'link-objects.rsp').read_text());tokens=[('"'+obj.as_posix()+'"') if token.strip('"').endswith('/loa_ge_gpu.o') else token for token in tokens]
            rsp=work/'objects.rsp';rsp.write_text('\n'.join(tokens));wraps=list(dict.fromkeys(re.findall(r'-Wl,--wrap=[\w_]+',(build/'build-plan.log').read_text())))
            driver=work/'main.c';driver.write_text('#include "recomp.h"\n#include "ace.h"\n#include <stdlib.h>\nint loa_texture_transitions_check(void);int loa_custom_texture_check(void);int __wrap_main(int argc,char **argv){sr_mem_init();ace_init_from_env();gui_init("Mip transition check");int ok=getenv("LOA_TEST_CUSTOM_PACK")?loa_custom_texture_check():loa_texture_transitions_check();gui_shutdown();return ok?0:1;}\n')
            exe=work/'check.exe';result=subprocess.run([compiler,'-O2',*includes,str(driver),'@'+str(rsp),*wraps,'-Wl,--wrap=main','-L'+str(title.SDK/'lib'),'-lSDL3','-lvulkan-1','-lmfplat','-lgdi32','-lole32','-lshell32','-luuid','-lwinmm','-lws2_32','-lcrypt32','-o',str(exe)],cwd=title.FRAMEWORK,env=env,capture_output=True,text=True,timeout=90);self.assertEqual(result.returncode,0,result.stderr)
            env.update(SR_VIDEO='vulkan',SR_GPU_GE='1',SR_ACE='off',SR_VSYNC='0',SR_TEX_SCALE='off',SR_TEX_REPLACE='',SR_WINDOW_HIDDEN='1',SR_HEADLESS='1',SR_GPU_SCALE='1',SR_UI_ROOT=str(title.FRAMEWORK),LOA_ORIGINAL_UI='1')
            out=ROOT/'private/feedback-easy-review';out.mkdir(exist_ok=True)
            for scale in (1,4,8):
                env['SR_GPU_SCALE']=str(scale)
                result=subprocess.run([str(exe)],env=env,cwd=work,capture_output=True,text=True,timeout=60)
                (out/f'mip-vulkan-{scale}x.log').write_text(result.stdout+result.stderr)
                self.assertEqual(result.returncode,0,(result.stdout+result.stderr)[-4000:]);self.assertIn('PASS: actual Vulkan',result.stdout)
            env['SR_GPU_SCALE']='1'
            pack=work/'custom';pack.mkdir();env.update(LOA_TEST_CUSTOM_PACK=str(pack),LOA_TEST_CUSTOM_PREPARE='1')
            result=subprocess.run([str(exe)],env=env,cwd=work,capture_output=True,text=True,timeout=60);self.assertEqual(result.returncode,0,result.stdout+result.stderr);env.pop('LOA_TEST_CUSTOM_PREPARE')
            cache=work/'custom-cache.json';self.assertEqual(custom_textures.verify(pack,cache)['validated'],1)
            texture_pack.enable(env,pack);env['SR_DISC_ID']='NPJH50503'
            for colour in ('ff0000ff','ff00ff00'):
                if colour=='ff00ff00':
                    import struct,zlib
                    def chunk(k,d):return struct.pack('>I',len(d))+k+d+struct.pack('>I',zlib.crc32(k+d)&0xffffffff)
                    png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',32,32,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+b'\0\xff\0\xff'*32)*32))+chunk(b'IEND',b'')
                    (pack/'editable.png').write_bytes(png);self.assertEqual(custom_textures.verify(pack,cache)['validated'],1)
                env['LOA_TEST_CUSTOM_COLOUR']=colour
                result=subprocess.run([str(exe)],env=env,cwd=work,capture_output=True,text=True,timeout=60);(out/('custom-'+colour+'.log')).write_text(result.stdout+result.stderr)
                self.assertEqual(result.returncode,0,result.stdout+result.stderr);self.assertIn('PASS: editable custom',result.stdout)
if __name__=='__main__':unittest.main()
