from pathlib import Path
import hashlib
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import mip_runtime_patch
import title


class PrivateMipRenderer(unittest.TestCase):
    @unittest.skipUnless(os.name == 'nt', 'Uses the pinned Windows toolchain')
    def test_unfiltered_rgba_rows_preserve_alpha_and_next_row_predictor(self):
        # The second row uses PNG's Up filter and depends on the fast first row.
        first = bytes((7, 19, 31, 0, 203, 128, 47, 250))
        second = bytes((200, 2, 75, 255, 13, 128, 255, 99))
        filtered = bytes((new-old) % 256 for old,new in zip(first,second))
        def chunk(tag, payload):
            return struct.pack('>I', len(payload)) + tag + payload + struct.pack('>I', zlib.crc32(tag + payload))
        header = struct.pack('>IIBBBBB', 2, 2, 8, 6, 0, 0, 0)
        def image(payload):
            return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) +
                    chunk(b'IDAT', payload) + chunk(b'IEND', b''))
        compressed = zlib.compress(b'\0'+first+b'\x02'+filtered)
        png = image(compressed)
        bad_adler = image(compressed[:-1]+bytes([compressed[-1]^1]))
        extra = image(compressed+b'\0')
        with tempfile.TemporaryDirectory(dir=ROOT/'private') as tmp:
            folder = Path(tmp)
            source = folder/'texrepl.c'
            mip_runtime_patch.prepare_texture_reader(title.FRAMEWORK, source)
            harness = folder/'verify.c'
            harness.write_text('''
#include "texrepl.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
static const unsigned char png[] = {''' + ','.join(map(str, png)) + '''};
static const unsigned char expected[] = {''' + ','.join(map(str, first+second)) + '''};
static const unsigned char bad_adler[] = {''' + ','.join(map(str, bad_adler)) + '''};
static const unsigned char trailing[] = {''' + ','.join(map(str, extra)) + '''};
int main(void) {
    uint32_t *pixels = NULL;
    int w=0, h=0;
    assert(!nk_texrepl_decode_png(bad_adler, sizeof(bad_adler), 16, &pixels, &w, &h, NULL, 0));
    assert(!nk_texrepl_decode_png(trailing, sizeof(trailing), 16, &pixels, &w, &h, NULL, 0));
    assert(!nk_texrepl_decode_png(png, sizeof(png), 15, &pixels, &w, &h, NULL, 0));
    assert(nk_texrepl_decode_png(png, sizeof(png), 16, &pixels, &w, &h, NULL, 0));
    assert(w == 2 && h == 2 && !memcmp(pixels, expected, sizeof(expected)));
    free(pixels);
    return 0;
}
''')
            core = title.FRAMEWORK/'src/core'
            rt = title.FRAMEWORK/'src/rt'
            codec = title.FRAMEWORK/'third_party/libchdr/deps/miniz-3.1.2'
            helpers = [str(core/(name+'.c')) for name in ('nk_zip','nk_psp_inflate','nk_platform_win32','nk_shared_helpers')]
            exe = folder/'verify.exe'
            subprocess.run([str(title.SDK/'bin/gcc.exe'), '-O2', '-I'+str(core), '-I'+str(rt),
                            '-I'+str(codec), '-DMINIZ_NO_ARCHIVE_APIS', '-DMINIZ_NO_ZLIB_APIS',
                            '-DMINIZ_NO_STDIO','-DMINIZ_NO_DEFLATE_APIS', str(codec/'miniz.c'),
                            str(harness), str(source), *helpers, '-lshell32','-lole32','-luuid','-o',str(exe)],
                           env=title.environment(), check=True)
            subprocess.run([str(exe)], check=True, timeout=10)

    def test_refuses_an_unknown_framework_before_creating_output(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            source=root/'framework/src/rt/gpu_sdl3vk/ge_gpu.c'
            source.parent.mkdir(parents=True)
            source.write_text('unrecognized runtime source')
            output=root/'prototype.c'
            with self.assertRaisesRegex(ValueError,'source hash mismatch'):
                mip_runtime_patch.prepare(root/'framework',output)
            self.assertFalse(output.exists())
            self.assertEqual(source.read_text(),'unrecognized runtime source')

    def test_pinned_copy_is_repeatable_and_leaves_upstream_unchanged(self):
        framework=ROOT/'external/nakagawa-recomp'
        source=framework/'src/rt/gpu_sdl3vk/ge_gpu.c'
        before=source.read_bytes()
        with tempfile.TemporaryDirectory() as folder:
            first=Path(folder)/'first.c';second=Path(folder)/'second.c'
            report=mip_runtime_patch.prepare(framework,first)
            again=mip_runtime_patch.prepare(framework,second)
            self.assertEqual(report,again)
            self.assertEqual(first.read_bytes(),second.read_bytes())
            self.assertEqual(report['upstream_sha256'],hashlib.sha256(before).hexdigest())
            self.assertEqual(report['generated_sha256'],hashlib.sha256(first.read_bytes()).hexdigest())
            self.assertIn('live_textures.h',report['extension_sha256'])
            self.assertIn('live_settings.h',report['extension_sha256'])
        self.assertEqual(source.read_bytes(),before)
