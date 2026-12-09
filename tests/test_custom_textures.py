import hashlib,json,pathlib,struct,sys,tempfile,unittest,zlib
ROOT=pathlib.Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import custom_textures,texture_pack,graphics_settings as graphics

def png(color=b'\xff\0\0\xff'):
    def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',2,2,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+color*2)*2))+chunk(b'IEND',b'')

class CustomTextures(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup);self.root=pathlib.Path(self.temp.name);self.pack=self.root/'pack';self.pack.mkdir();self.cache=self.root/'cache.json'
        (self.pack/'edit.png').write_bytes(png());self.ini='[options]\nhash=quick\n[games]\nNPJH50503=textures.ini\n[hashes]\n040000000000000012345678=edit.png\n';(self.pack/'textures.ini').write_text(self.ini)
    def verify(self):return custom_textures.verify(self.pack,self.cache)
    def test_user_edits_are_validated_and_reused_without_immutable_hash_errors(self):
        first=self.verify();self.assertEqual((first['validated'],first['reused']),(1,0));self.assertEqual(self.verify()['reused'],1)
        before=json.loads(self.cache.read_text())['files']['edit.png']['sha256'];(self.pack/'edit.png').write_bytes(png(b'\0\xff\0\xff'))
        changed=self.verify();self.assertEqual((changed['validated'],changed['reused']),(1,0));self.assertNotEqual(json.loads(self.cache.read_text())['files']['edit.png']['sha256'],before)
    def test_primary_generated_manifest_still_rejects_modified_files(self):
        report=dict(scope='verified-ui-texture-pack',textures=[dict(file='ui-001.png',width=2,height=2,sha256=hashlib.sha256(png()).hexdigest())],ini_sha256=hashlib.sha256((self.pack/'textures.ini').read_bytes()).hexdigest())
        (self.pack/'sample.json').write_text(json.dumps(report));(self.pack/'ui-001.png').write_bytes(png(b'\0\0\xff\xff'))
        with self.assertRaisesRegex(ValueError,'hash mismatch'):texture_pack.verify_sample(self.pack,private_root=self.root)
    def test_traversal_missing_files_and_bad_png_do_not_launch(self):
        for name in ('../escape.png','C:/secret.png','missing.png','edit.png:stream','/absolute.png'):
            with self.subTest(name=name):
                (self.pack/'textures.ini').write_text(self.ini.replace('edit.png',name))
                with self.assertRaises(ValueError):self.verify()
        (self.pack/'textures.ini').write_text(self.ini);(self.pack/'edit.png').write_bytes(png()[:-8])
        with self.assertRaisesRegex(ValueError,'PNG'):self.verify()
    def test_corrupt_compression_and_crc_are_rejected(self):
        data=bytearray(png());data[45]^=1;(self.pack/'edit.png').write_bytes(data)
        with self.assertRaisesRegex(ValueError,'CRC'):self.verify()
    def test_malformed_cache_is_discarded_and_files_are_rechecked(self):
        for saved in ([],dict(version=1,folder=str(self.pack),files=[]),dict(version=1,folder=str(self.pack),files={'edit.png':[]})):
            self.cache.write_text(json.dumps(saved));self.assertEqual(self.verify()['validated'],1)
    def test_folder_selection_needs_replacements_but_never_selects_the_generated_pack(self):
        value=dict(graphics.DEFAULTS,texture_source='custom',hd_ui=False);self.assertIsNone(texture_pack.selected_folder(value,'vulkan','english-text-test'))
        value['hd_ui']=True;self.assertEqual(texture_pack.selected_folder(value,'vulkan','japanese'),graphics.ROOT/'private/custom-textures')
    def test_legacy_preferences_keep_choices_and_gain_the_new_defaults(self):
        old=dict(schema=1,**graphics.DEFAULTS);old.pop('texture_source');old.pop('mip_filter');path=self.root/'graphics.json';path.write_text(json.dumps(old));before=path.read_bytes();loaded=graphics.load(path)
        self.assertEqual(loaded['texture_source'],'generated');self.assertEqual(loaded['mip_filter'],'smooth');self.assertEqual(path.read_bytes(),before)
        for key,value in old.items():
            if key!='schema':self.assertEqual(loaded[key],value)

if __name__=='__main__':unittest.main()
