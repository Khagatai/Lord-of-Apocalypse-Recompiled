"""Bound the measured quest-start roster-name conversion, including old saves.

Only the call returning to 0884b4d8 has the measured 18-byte output buffer.
Other callers keep the original conversion. No PSP imports are intercepted.
"""
FUNCTION = 0x08c0b414
PARTY_RETURN = 0x0884b4d8
BUFFER_BYTES = 18


def rewrite(lines, start):
    # The original renderer measures and draws through separate virtual calls.
    # Interior entry points can contain the same MIPS instructions, so instrument
    # every generated copy rather than only the outer function.
    if 0x08bf9840 <= start <= 0x08bfa354:
        text = '\n'.join(lines)
        sites = {
            'sr_begin(s, 0x08bf9ae8u, 0x46140302u);':
                '{ float w = loa_player_name_advance(s->r[16] - 2u); if (w) s->f[0] = w; }',
            'sr_begin(s, 0x08bfa2e0u, 0x0120f809u);':
                'loa_player_name_draw(s);',
            'sr_begin(s, 0x08bfa2ecu, 0x4600b580u);':
                '{ float w = loa_player_name_advance(s->r[16]); if (w) s->f[0] = w * s->f[24]; }',
        }
        for token, hook in sites.items():
            address = token.split(', ')[1]
            if 'sr_begin(s, ' + address + ',' in text and token not in text:
                raise ValueError('Player-name renderer instruction changed at ' + address)
            text = text.replace(token, hook + '\n    ' + token)
        if 'loa_player_name_' in text:
            result = text.split('\n')
            result.insert(1, '    extern float loa_player_name_advance(uint32_t); extern void loa_player_name_draw(CpuState *);')
            return result
        return lines
    if start != FUNCTION:
        return lines
    text = '\n'.join(lines)
    for token in ('sr_begin(s, 0x08c0b414u, 0x27bdffe0u);',
                  'sr_begin(s, 0x08c0b474u, 0xa6240000u);',
                  'sr_begin(s, 0x08c0b48cu, 0xa6240000u);'):
        if text.count(token) != 1:
            raise ValueError('Companion name conversion instruction identity changed')
    entry = '    uint32_t _sp_entry = s->r[29]; (void)_sp_entry;'
    loop = '  L_08c0b448: ;'
    if text.count(entry) != 1 or text.count(loop) != 1:
        raise ValueError('Companion name conversion emitter contract changed')
    text = text.replace(entry, entry + '\n'
        '    extern void loa_remember_player_name(uint32_t, uint32_t, unsigned);\n'
        '    const uint32_t _loa_unicode_name = s->r[7];\n'
        '    const int _loa_save_slot_name = s->r[31] == 0x08915a98u;\n'
        '    const uint32_t _loa_name_base = s->r[6];\n'
        f'    const int _loa_party_name = s->r[31] == 0x{PARTY_RETURN:08x}u;')
    text = text.replace(loop, loop + '\n'
        '    if (_loa_party_name && (uint32_t)(s->r[17] - _loa_name_base) >= 16u) {\n'
        '        s->r[17] = _loa_name_base + 16u;\n'
        '        goto L_08c0b488; /* original FFFF terminator, within the 18-byte field */\n'
        '    }')
    token = 'sr_begin(s, 0x08c0b48cu, 0xa6240000u);'
    text = text.replace(token, 'if (_loa_save_slot_name) loa_remember_player_name('
                        '_loa_name_base, _loa_unicode_name, (s->r[17] - _loa_name_base) / 2u);\n    ' + token)
    return text.split('\n')


def install(codegen):
    original = codegen.emit_function
    def emit(elf, start, *args, **kwargs):
        result = original(elf, start, *args, **kwargs)
        return result if codegen.ADDRESS_SPACE.runtime_module else rewrite(result, start)
    codegen.emit_function = emit
