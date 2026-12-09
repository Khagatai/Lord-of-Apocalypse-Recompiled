import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import title


class PlayerNameLayout(unittest.TestCase):
    def test_render_only_in_standalone_and_dialogue_name_fields(self):
        cc = title.SDK / 'bin/gcc.exe'
        if not cc.is_file():
            self.skipTest('Local C compiler unavailable')
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            (folder / 'recomp.h').write_text('''
#include <stdint.h>
typedef struct { uint32_t r[32]; float f[32]; } CpuState;
extern uint16_t memory[256];
#define MEM_R16(addr) (memory[(addr)/2])
static int sr_guest_span_readable(uint32_t addr, unsigned size) {
    return addr < 512 && size <= 512 - addr && !(addr & 1);
}
''')
            source = folder / 'check.c'
            source.write_text('''
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "player_name_layout.c"
uint16_t memory[256];
int main(void) {
    unsigned dst=64, src=128;
    uint16_t text[]={0x155,0x171,0x16a,0x17c,0x167,0x175,0xffff};
    uint16_t unicode[]={0xff2d,0xff4f,0xff48,0xff5a,0xff45,0xff53,0};
    memcpy(memory+dst/2,text,sizeof(text)); memcpy(memory+src/2,unicode,sizeof(unicode));
    uint16_t original[256]; memcpy(original,memory,sizeof memory);
    _putenv_s("LOA_ENGLISH_NAME_LAYOUT","0");
    loa_remember_player_name(dst,src,6); assert(!loa_player_name_advance(dst));
    _putenv_s("LOA_ENGLISH_NAME_LAYOUT","1");
    loa_remember_player_name(dst,src,6);
    const int advances[]={12,8,8,6,8,6};
    for(unsigned i=0;i<6;i++) assert(loa_player_name_advance(dst+i*2)*0.75f==advances[i]);
    assert(!memcmp(original,memory,sizeof memory));
    memcpy(memory+100,text,sizeof(text)); memory[99]=0; memory[106]=','-32;
    assert(loa_player_name_advance(202)*0.75f==8);
    memory[99]='X'-32; assert(!loa_player_name_advance(202));
    memory[99]=0; memory[103]++; assert(!loa_player_name_advance(202));
    CpuState s={0}; s.r[16]=dst; s.r[8]=text[0]; s.r[6]=50;
    s.f[12]=s.f[13]=0.75f; loa_player_name_draw(&s);
    assert(s.r[8]==text[0] && s.f[13]>0.75f && s.r[6]==49);
    assert(!memcmp(original+dst/2,memory+dst/2,sizeof(text)));
}
''')
            exe = folder / 'check.exe'
            subprocess.run([str(cc), '-std=c11', '-O2', '-I', str(folder), '-I',
                            str(ROOT / 'tools'), str(source), '-o', str(exe)],
                           check=True, env=title.environment(), capture_output=True)
            subprocess.run([str(exe)], check=True, timeout=10)
