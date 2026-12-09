import json,os,re,subprocess,sys,tempfile,unittest
from pathlib import Path
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import title,graphics_settings,audio_settings,settings_bridge,online_config,online_session,ui_software_patch

class AudioPreferences(unittest.TestCase):
    def test_volume_save_reload_and_invalid_request_preserves_previous_preferences(self):
        with tempfile.TemporaryDirectory() as temp:
            folder=Path(temp);bridge=settings_bridge.Bridge(folder,folder/'graphics.json')
            self.assertEqual(bridge.environment(graphics_settings.DEFAULTS)['LOA_MASTER_VOLUME'],'100')
            for seq,volume,ok in ((1,35,True),(2,True,False),(3,101,False),(4,0,True),(5,100,True)):
                (folder/'audio-request.json').write_text(json.dumps(dict(sequence=seq,volume=volume)))
                bridge.poll()
                self.assertEqual(json.loads((folder/'audio-ack.json').read_text()),dict(sequence=seq,ok=ok))
                self.assertEqual(audio_settings.load(folder/'audio.json'),volume if ok else 35)
            self.assertFalse((folder/'graphics.json').exists())
            self.assertEqual(bridge.environment(graphics_settings.DEFAULTS)['LOA_MASTER_VOLUME'],'100')
            before=(folder/'audio.json').read_bytes()
            (folder/'audio-request.json').write_text(json.dumps(dict(sequence=1,volume=0)));bridge.poll()
            self.assertEqual((folder/'audio.json').read_bytes(),before)

    def test_malformed_saved_audio_fails_explicitly(self):
        with tempfile.TemporaryDirectory() as temp:
            path=Path(temp)/'audio.json';path.write_text('{"schema":1,"volume":-1}')
            with self.assertRaises(ValueError):audio_settings.load(path)
            before=path.read_bytes()
            with self.assertRaises(ValueError):audio_settings.save(101,path)
            self.assertEqual(path.read_bytes(),before)

    def test_fresh_player_network_provider_is_steam(self):
        self.assertEqual(online_config.validate({})['backend'],'steam')
        # The normal session ignores a previously saved room-service selection.
        with tempfile.TemporaryDirectory(dir=ROOT/'private') as temp:
            session=online_session.Session(Path(temp),dict(mac='02:00:00:00:00:01',nickname='Test'))
            with patch('online_config.load',return_value=dict(backend='rooms',url='http://127.0.0.1:8741')),patch('online_session.subprocess.Popen',side_effect=RuntimeError('capture command')) as child:
                with self.assertRaisesRegex(RuntimeError,'capture command'):session.__enter__()
            command=child.call_args.args[0]
            self.assertEqual(command[command.index('--backend')+1],'steam')
            self.assertNotIn('--service',command)

class MenuReview(unittest.TestCase):
    def test_renderer_adapter_requires_the_pinned_upstream_source(self):
        with self.assertRaisesRegex(ValueError,'hash mismatch'):ui_software_patch.render(b'different renderer')
    @unittest.skipUnless(os.name=='nt','Windows native UI runtime')
    def test_native_pages_arrows_persistence_actions_and_layout(self):
        build=title.build_directory('release')
        if not (build/'loa_host_audio.o').exists():self.skipTest('Build release runtime first')
        with tempfile.TemporaryDirectory(prefix='menu-ui-',dir=ROOT/'private') as folder:
            work=Path(folder);exe=work/'check.exe'
            wraps=list(dict.fromkeys(re.findall(r'-Wl,--wrap=[\w_]+',(build/'build-plan.log').read_text())))
            command=[str(title.SDK/'bin/gcc.exe'),'-O2',
                *['-I'+str(p) for p in (ROOT/'tools',title.FRAMEWORK/'src/rt',title.FRAMEWORK/'src/core',title.FRAMEWORK/'src/ui',title.SDK/'include')],
                str(ROOT/'tests/test_in_game_menu.c'),'@'+str(build/'link-objects.rsp'),*wraps,'-Wl,--wrap=main','-Wl,--wrap=nk_ui_end','-Wl,--wrap=nk_ui_sdlr_render','-Wl,--wrap=loa_live_capabilities','-Wl,--wrap=loa_live_apply',
                '-L'+str(title.SDK/'lib'),'-lSDL3','-lvulkan-1','-lmfplat','-lgdi32','-lole32','-lshell32','-luuid','-lwinmm','-lws2_32','-lcrypt32','-o',str(exe)]
            result=subprocess.run(command,cwd=title.FRAMEWORK,env=title.environment(),capture_output=True,text=True,timeout=120)
            self.assertEqual(result.returncode,0,result.stdout+result.stderr)
            env=title.environment();env.update(SDL_VIDEO_DRIVER='dummy',SDL_AUDIO_DRIVER='dummy',LOA_SETTINGS_DIR=str(work),SR_UI_ROOT=str(title.FRAMEWORK),LOA_MASTER_VOLUME='100',
                LOA_SETTINGS_CODES='0 1 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0')
            for name in ('LOA_ONLINE_PORT','LOA_ONLINE_TOKEN'):env.pop(name,None)
            out=ROOT/'private/f1-menu-review';out.mkdir(exist_ok=True)
            result=subprocess.run([str(exe),str(work),str(out)],cwd=work,env=env,capture_output=True,text=True,timeout=90)
            (out/'native-ui.log').write_text(result.stdout+result.stderr)
            # Compact only our owned preview BMPs; keep PNGs for the user to review.
            convert=work/'convert.ps1'
            convert.write_text("param([string]$Folder)\nAdd-Type -AssemblyName System.Drawing\nGet-ChildItem -LiteralPath $Folder -Filter *.bmp -File | ForEach-Object { $p=$_.FullName; $b=[Drawing.Bitmap]::FromFile($p); try { $b.Save([IO.Path]::ChangeExtension($p,'.png'),[Drawing.Imaging.ImageFormat]::Png) } finally { $b.Dispose() }; Remove-Item -LiteralPath $p }\n")
            converted=subprocess.run(['powershell.exe','-NoProfile','-ExecutionPolicy','Bypass','-File',str(convert),'-Folder',str(out)],capture_output=True,text=True,timeout=45)
            self.assertEqual(converted.returncode,0,converted.stderr)
            self.assertEqual(result.returncode,0,(result.stdout+result.stderr)[-5000:])
            self.assertIn('PASS: all menu pages',result.stdout)
            print(result.stdout)

if __name__=='__main__':unittest.main()
