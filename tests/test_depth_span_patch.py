import hashlib,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import depth_span_patch as patch
import title

DRIVER=r'''
static int check(uint32_t base,uint32_t stride) {
    uint32_t low=0,high=0;uint64_t expected_low=UINT64_MAX,expected_high=0;
    for(uint32_t pixel=0;pixel<stride*272u;pixel++){
        uint64_t address=((uint64_t)base+pixel*2u)^0x2040u;
        if(address<expected_low)expected_low=address;
        if(address+2u>expected_high)expected_high=address+2u;
    }
    int valid=ge_zbuf_guest_span_bounds_uncached(base,stride,&low,&high);
    int expected=expected_low<=UINT32_MAX && expected_high<=UINT32_MAX;
    if(valid!=expected || (valid && (low!=expected_low || high!=expected_high))){
        fprintf(stderr,"span mismatch base=%08x stride=%u got=%08x..%08x expected=%llx..%llx\n",
                base,stride,low,high,(unsigned long long)expected_low,(unsigned long long)expected_high);return 1;
    }
    return 0;
}
int main(void) {
    /* Captured weather case: the adjacent texture starts at 0x040cc000. */
    if(check(0x04088000u,512u))return 1;
    uint32_t low,high;ge_zbuf_guest_span_bounds_uncached(0x04088000u,512u,&low,&high);
    if(high!=0x040cc000u || (0x040cc000u<high && low<0x040cc000u+960u))return 2;
    /* Every supported stride, uneven alignments, and placements near address overflow. */
    for(uint32_t stride=1;stride<=512;stride++)
        for(uint32_t alignment=0;alignment<128;alignment+=17)
            if(check(0x04088000u+alignment,stride))return 3;
    for(uint32_t stride=1;stride<=512;stride+=7)
        if(check(0x040ce000u,stride)||check(0xffff0000u,stride))return 4;
    puts("depth span: exact halfword bounds and adjacent-texture isolation PASS");return 0;
}
'''


class DepthSpanPatch(unittest.TestCase):
    def test_unknown_source_is_refused_before_output(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);source=root/'src/rt/ge.c';source.parent.mkdir(parents=True);source.write_bytes(b'unknown GE')
            output=root/'private/ge.c'
            with self.assertRaisesRegex(ValueError,'hash mismatch'):patch.prepare(root,output)
            self.assertFalse(output.exists())

    def test_prepare_is_repeatable_and_keeps_upstream_exact(self):
        source=title.FRAMEWORK/'src/rt/ge.c';before=source.read_bytes()
        with tempfile.TemporaryDirectory() as tmp:
            output=Path(tmp)/'ge.c';first=patch.prepare(title.FRAMEWORK,output)
            self.assertEqual(first,patch.prepare(title.FRAMEWORK,output))
            self.assertEqual(output.read_text(encoding='utf-8').replace(patch.AFTER,patch.BEFORE),before.decode('utf-8'))
        self.assertEqual(hashlib.sha256(source.read_bytes()).hexdigest(),patch.PINNED_GE_SHA256)

    def test_native_bounds_match_enumerated_depth_addresses_and_fail_before_fix(self):
        if not (title.SDK/'bin/gcc.exe').is_file():self.skipTest('Local C compiler unavailable')
        original=(title.FRAMEWORK/'src/rt/ge.c').read_bytes()
        with tempfile.TemporaryDirectory() as tmp:
            work=Path(tmp)
            for name,text,expected in [('before',original.decode(),1),('after',patch.render(original),0)]:
                start=text.index('static void ge_xor_range_extremes(')
                end=text.index('/* Every CPU load and store that reaches VRAM',start)
                source=work/(name+'.c');exe=work/(name+'.exe')
                source.write_text('#include <stdint.h>\n#include <stdio.h>\n'+text[start:end]+DRIVER)
                build=subprocess.run([str(title.SDK/'bin/gcc.exe'),'-O2','-Wall','-Wextra',str(source),'-o',str(exe)],env=title.environment(),capture_output=True,text=True)
                self.assertEqual(build.returncode,0,build.stderr)
                run=subprocess.run([str(exe)],env=title.environment(),capture_output=True,text=True,timeout=40)
                self.assertEqual(run.returncode,expected,run.stdout+run.stderr)
                if expected:self.assertIn('span mismatch',run.stderr)
                else:self.assertIn('PASS',run.stdout)

if __name__=='__main__':unittest.main()
