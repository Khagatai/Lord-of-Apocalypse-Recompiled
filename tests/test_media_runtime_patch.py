import hashlib,os,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import media_runtime_patch as patch
import title

class MediaRuntimePatch(unittest.TestCase):
    @unittest.skipUnless(os.name == 'nt', 'Uses the pinned Windows toolchain')
    def test_decoded_picture_clock_with_sparse_and_discontinuous_stamps(self):
        source = patch.render((title.FRAMEWORK/'src/rt/mpeg.c').read_bytes())
        end = source.index('} pictureClock;') + len('} pictureClock;')
        fields = source[source.rindex('    struct {', 0, end):end]
        start = source.index('static int64_t loa_movie_picture_pts(')
        helper = source[start:source.index('\n}', start) + 2]
        fixture = '''
#include <assert.h>
#include <stdint.h>
#include <string.h>
static const int videoTimestampStep = 3003;
typedef struct { int h264Frames;
''' + fields + '\n} Mpeg;\n' + helper + '''
static int64_t decoded(Mpeg *m, int frame, int64_t decoder, int64_t input) {
    m->h264Frames = frame;
    int64_t start = loa_movie_picture_pts(m, decoder >= 0, decoder, input);
    return start + m->pictureClock.duration;
}
int main(void) {
    Mpeg m = {0};
    assert(decoded(&m, 1, 90000, -1) == 90000);
    for (int f = 2; f <= 16; f++)
        assert(decoded(&m, f, -1, -1) == 90000 + (f-1)*3003);
    assert(decoded(&m, 17, 138048, -1) == 141051);
    assert(decoded(&m, 18, -1, -1) == 144054);
    assert(decoded(&m, 19, 5000, -1) == 5000);
    assert(decoded(&m, 22, -1, 100) == 100);
    assert(decoded(&m, 23, -1, -1) == -1);
    return 0;
}
'''
        with tempfile.TemporaryDirectory(dir=ROOT/'private') as temporary:
            folder = Path(temporary)
            probe = folder/'picture.c'
            probe.write_text(fixture)
            exe = folder/'picture.exe'
            subprocess.run([str(title.SDK/'bin/gcc.exe'), '-O2', str(probe), '-o', str(exe)],
                           env=title.environment(), check=True)
            subprocess.run([str(exe)], check=True, timeout=10)

    @unittest.skipUnless(os.name == 'nt', 'Uses the pinned Windows toolchain')
    def test_native_movie_packet_boundaries_and_retry(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'private') as temporary:
            folder = Path(temporary)
            patch.prepare_movie_support(title.FRAMEWORK, folder)
            exe = folder/'clock.exe'
            subprocess.run([str(title.SDK/'bin/gcc.exe'), '-O2', '-I'+str(folder),
                            '-I'+str(title.FRAMEWORK/'src/rt'), str(ROOT/'tests/test_movie_packet_clock.c'),
                            '-o', str(exe)], env=title.environment(), check=True)
            subprocess.run([str(exe)], check=True, timeout=10)

    def test_unknown_source_refused(self):
        with self.assertRaisesRegex(ValueError,'hash mismatch'):patch.render(b'unknown source')
        with self.assertRaisesRegex(ValueError,'hash mismatch'):patch.render_audio(b'unknown source')

    def test_audio_private_copy_preserves_pinned_source(self):
        framework=ROOT/'external/nakagawa-recomp';source=framework/'src/rt/hle_audio.c';before=source.read_bytes()
        with tempfile.TemporaryDirectory() as temporary:
            path=Path(temporary)/'hle_audio.c';report=patch.prepare_audio(framework,path)
            self.assertEqual(report['generated_sha256'],hashlib.sha256(path.read_bytes()).hexdigest())
            self.assertIn('(uint32_t)q > n)',path.read_text())
            self.assertIn('AUDIO_LATE_WAKE_FRAMES',path.read_text())
        self.assertEqual(before,source.read_bytes())

    def test_only_paired_packet_clock_is_used_in_normal_builds(self):
        source=(ROOT/'external/nakagawa-recomp/src/rt/mpeg.c').read_bytes()
        self.assertIn('ctx->audioDemux = loa_movie_audio_demux();',patch.render(source))
        self.assertIn('ctx->audioDemux = sr_psmf_producer_open_stream(0);',patch.render(source,experimental_audio_clock=True))

    def test_repeatable_private_copy_preserves_pinned_source(self):
        framework=ROOT/'external/nakagawa-recomp';source=framework/'src/rt/mpeg.c';before=source.read_bytes()
        with tempfile.TemporaryDirectory() as temporary:
            path=Path(temporary)/'mpeg.c';first=patch.prepare(framework,path);content=path.read_bytes()
            self.assertEqual(first,patch.prepare(framework,path));self.assertEqual(content,path.read_bytes())
            self.assertIn('MEM_R8(a+5)',path.read_text())
            self.assertEqual(first['generated_sha256'],hashlib.sha256(content).hexdigest())
        self.assertEqual(before,source.read_bytes())

if __name__=='__main__':unittest.main()
