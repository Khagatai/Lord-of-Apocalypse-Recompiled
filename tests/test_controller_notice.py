import os, subprocess, sys, tempfile, time, unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]; sys.path.insert(0, str(ROOT/'tools'))
import title, controller_notice_patch, runtime_assets

class ControllerNotice(unittest.TestCase):
    def test_adapter_rejects_a_different_framework_source(self):
        with self.assertRaisesRegex(ValueError, 'hash mismatch'):
            controller_notice_patch.render(b'changed upstream source')

    @unittest.skipUnless(os.name == 'nt', 'Windows SDL/Vulkan native runtime')
    def test_built_runtime_disconnect_and_notice(self):
        build = title.build_directory('release')
        if not (build/'loa_controller_notice.o').is_file():
            self.skipTest('Build the release native runtime before the controller integration test')
        with tempfile.TemporaryDirectory(prefix='controller-notice-', dir=ROOT/'private') as folder:
            work = Path(folder); exe = work/'check.exe'
            # Use the exact production runtime, wrappers and link inventory, replacing
            # only the entry point. This never starts the guest or opens an ISO/save.
            source = (build/'build-plan.log').read_text()
            import re
            wraps = list(dict.fromkeys(re.findall(r'-Wl,--wrap=[\w_]+', source)))
            command = [str(title.SDK/'bin/gcc.exe'), '-O2', '-I'+str(ROOT/'tools'),
                '-I'+str(title.FRAMEWORK/'src/rt'), '-I'+str(title.FRAMEWORK/'src/core'),
                '-I'+str(title.FRAMEWORK/'src/ui'), '-I'+str(title.FRAMEWORK/'src/rt/gpu_sdl3vk'),
                '-I'+str(title.SDK/'include'), str(ROOT/'tests/test_controller_notice.c'),
                '@'+str(build/'link-objects.rsp'), *wraps, '-Wl,--wrap=main',
                '-L'+str(title.SDK/'lib'), '-lSDL3', '-lvulkan-1', '-lmfplat', '-lgdi32',
                '-lole32', '-lshell32', '-luuid', '-lwinmm', '-lws2_32', '-lcrypt32', '-o', str(exe)]
            result = subprocess.run(command, cwd=title.FRAMEWORK, env=title.environment(), capture_output=True, text=True, timeout=120)
            self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
            env = title.environment(); runtime_assets.configure_fonts(env, build)
            env.update(NK_INPUT_PROFILE=str(ROOT/'config/controller-camera.json'), SR_UI_ROOT=str(title.FRAMEWORK), SR_INLOG='1', SR_VSYNC='0', SR_WINDOW_HIDDEN='0', SR_ACE='off', SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS='1')
            review = ROOT/'private/controller-notice-review'; review.mkdir(exist_ok=True)
            for fps in (30, 60):
                (work/'window.txt').unlink(missing_ok=True)
                with (review/f'runtime-{fps}.log').open('w') as log:
                    process = subprocess.Popen([str(exe), str(work), str(fps)], cwd=work, env=env, stdout=log, stderr=subprocess.STDOUT)
                    try:
                        deadline = time.monotonic()+40
                        while not (work/'window.txt').exists() and process.poll() is None and time.monotonic()<deadline:
                            time.sleep(.1)
                        if (work/'window.txt').exists():
                            capture = subprocess.run(['powershell.exe','-NoProfile','-ExecutionPolicy','Bypass','-File',str(ROOT/'tools/capture-owned-window.ps1'),
                                '-Window',(work/'window.txt').read_text(),'-Owner',str(process.pid),'-Output',str(review/f'disconnected-{fps}.png')], capture_output=True,text=True,timeout=20)
                            self.assertEqual(capture.returncode,0,capture.stderr)
                        process.wait(timeout=40)
                    finally:
                        if process.poll() is None: process.kill(); process.wait()
                text = (review/f'runtime-{fps}.log').read_text()
                if process.returncode == 77:
                    self.skipTest('Disconnect physical controllers before the synthetic presenter integration test')
                self.assertEqual(process.returncode,0,text[-6000:])
                self.assertIn(f'PASS: real SDL/Vulkan {fps} FPS',text)
                self.assertNotIn('notification unavailable',text)
                print('\n'.join(line for line in text.splitlines() if line.startswith('PASS:')))

if __name__ == '__main__': unittest.main()
