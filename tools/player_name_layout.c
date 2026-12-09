/* SPDX-License-Identifier: GPL-3.0-or-later
 * English display metrics for player names. The PSP owns both the font and
 * the name buffers. Keep the identity, savedata and network representations
 * intact, including full-width Latin letters entered on a PSP. */
#include "recomp.h"
#include <stdlib.h>
#include <string.h>

enum { MAX_NAMES = 3, MAX_LETTERS = 8, GLYPHS = 2357 };
struct player_name {
    uint32_t source;
    unsigned length;
    unsigned has_wide_letter;
    uint16_t letters[MAX_LETTERS], unicode[MAX_LETTERS];
    unsigned char advances[MAX_LETTERS];
};
static struct player_name names[MAX_NAMES];
static unsigned next_slot;
static unsigned char named_glyph[GLYPHS];

/* Advances at the load screen's 0.75 scale, measured in PSP pixels.
 * The same widths apply to the full-width Latin forms used by the OSK. */
static unsigned advance_for(uint16_t code) {
    static const unsigned char latin[] = {
        4,4,5,8,7,11,9,3,5,5,6,8,4,5,4,6,
        7,7,7,7,7,7,7,7,7,7,4,4,8,8,8,7,
        10,10,8,10,9,7,6,11,9,4,6,8,6,12,10,11,
        7,11,8,7,6,8,9,12,9,8,7,4,8,4,8,7,
        5,9,9,8,9,8,4,9,8,3,3,8,3,12,8,8,
        9,9,5,6,4,8,7,11,8,8,6,5,8,5,8
    };
    if (code >= 0xff01 && code <= 0xff5e) code -= 0xfee0;
    return code >= 32 && code <= 126 ? latin[code - 32] : 16;
}

void loa_remember_player_name(uint32_t dest, uint32_t unicode, unsigned count) {
    const char *enabled = getenv("LOA_ENGLISH_NAME_LAYOUT");
    if (!enabled || strcmp(enabled, "1") || !count || count > MAX_LETTERS ||
        !sr_guest_span_readable(dest, count * 2) ||
        !sr_guest_span_readable(unicode, count * 2)) return;
    struct player_name name = {.source = dest, .length = count};
    for (unsigned i = 0; i < count; ++i) {
        name.letters[i] = MEM_R16(dest + i * 2);
        if (name.letters[i] >= GLYPHS) return;
        uint16_t code = MEM_R16(unicode + i * 2);
        name.unicode[i] = code;
        name.advances[i] = advance_for(code);
        if (code >= 0x3000) name.has_wide_letter = 1;
    }
    unsigned slot = 0;
    while (slot < MAX_NAMES && names[slot].source != dest) ++slot;
    if (slot == MAX_NAMES) slot = next_slot++ % MAX_NAMES;
    names[slot] = name;
    memset(named_glyph, 0, sizeof(named_glyph));
    for (unsigned n = 0; n < MAX_NAMES; ++n)
        for (unsigned i = 0; i < names[n].length; ++i)
            named_glyph[names[n].letters[i]] = 1;
}

/* In English MES, printable ASCII starts at glyph zero (space). The title
 * also inserts the OSK spelling into dialogue such as "Mr. <name>, ...". */
static int word_boundary(unsigned glyph) {
    if (glyph == 0xffff || glyph == 0xfffe) return 1;
    if (glyph > 94) return 0;
    unsigned c = glyph + 32;
    return !(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z') &&
           !(c >= '0' && c <= '9');
}

/* Measurement and drawing use the same complete-name comparison, including
 * for copies made by the text engine. Save and network buffers are read-only. */
static const struct player_name *find_name(uint32_t cursor, unsigned *index) {
    unsigned glyph = MEM_R16(cursor);
    if (glyph >= GLYPHS || !named_glyph[glyph]) return 0;
    for (unsigned n = 0; n < MAX_NAMES; ++n) {
        const struct player_name *name = &names[n];
        for (unsigned i = 0; i < name->length; ++i) {
            if (glyph != name->letters[i] || cursor < i * 2) continue;
            uint32_t start = cursor - i * 2;
            if (!sr_guest_span_readable(start, (name->length + 1) * 2)) continue;
            unsigned end = MEM_R16(start + name->length * 2);
            if (end != 0xffff && end != 0xfffe &&
                !(name->has_wide_letter && word_boundary(end))) continue;
            if (start != name->source) {
                if (!sr_guest_span_readable(start - 2, 2)) continue;
                unsigned prev = MEM_R16(start - 2);
                if (prev && prev != name->length + 1 && prev != 0xffff && prev != 0xfffe &&
                    !(name->has_wide_letter && word_boundary(prev))) continue;
            }
            unsigned j = 0;
            while (j < name->length && MEM_R16(start + j * 2) == name->letters[j]) ++j;
            if (j == name->length) {
                *index = i;
                return name;
            }
        }
    }
    return 0;
}

float loa_player_name_advance(uint32_t cursor) {
    unsigned i;
    const struct player_name *name = find_name(cursor, &i);
    return name ? name->advances[i] / 0.75f : 0;
}

/* Horizontal ink bounds at the name widget's normal size. These describe
 * bearings and extents only. The game's existing glyph supplies every pixel. */
struct ink_bounds { unsigned char left, width, reference_left, reference_width; };
static const struct ink_bounds wide_latin_ink[95] = {
    {0,0,0,0}, {5,1,1,2}, {0,0,0,0}, {2,7,0,7}, {2,7,1,6}, {1,9,0,11}, {1,8,1,7}, {0,0,0,0},  /* ASCII 32..39 */
    {7,3,1,3}, {1,3,1,3}, {2,6,1,4}, {2,7,1,6}, {1,1,1,2}, {2,7,1,3}, {1,1,1,2}, {1,9,0,6},  /* ASCII 40..47 */
    {2,7,0,7}, {3,4,1,4}, {2,7,0,7}, {2,7,0,7}, {1,8,0,7}, {2,7,0,7}, {2,7,1,6}, {2,7,1,6},  /* ASCII 48..55 */
    {2,7,0,7}, {2,7,1,6}, {5,1,1,2}, {5,1,1,2}, {2,6,1,6}, {2,7,1,6}, {2,6,1,6}, {1,9,1,6},  /* ASCII 56..63 */
    {1,9,0,10}, {1,9,0,9}, {2,8,1,6}, {1,9,1,8}, {2,8,1,8}, {2,7,1,5}, {2,7,1,5}, {1,9,1,9},  /* ASCII 64..71 */
    {2,7,1,7}, {5,1,1,2}, {2,7,0,5}, {2,7,1,7}, {2,7,1,5}, {1,9,0,11}, {2,7,1,8}, {1,9,1,9},  /* ASCII 72..79 */
    {2,8,1,6}, {1,9,1,9}, {2,8,1,6}, {2,7,1,5}, {2,7,0,5}, {1,8,1,6}, {1,8,1,8}, {0,11,0,11},  /* ASCII 80..87 */
    {2,7,1,7}, {2,7,1,6}, {2,7,0,6}, {7,3,1,3}, {1,9,2,5}, {1,3,0,3}, {4,3,1,6}, {0,0,0,0},  /* ASCII 88..95 */
    {5,1,1,3}, {2,6,1,7}, {2,7,1,7}, {2,7,1,6}, {2,6,1,7}, {2,7,1,7}, {3,5,0,4}, {2,7,1,7},  /* ASCII 96..103 */
    {2,6,1,6}, {5,1,1,2}, {4,3,0,3}, {3,5,1,6}, {5,1,1,2}, {1,9,1,11}, {2,6,1,6}, {2,7,1,7},  /* ASCII 104..111 */
    {2,7,1,7}, {2,6,1,7}, {3,5,0,4}, {2,6,1,4}, {3,5,0,4}, {2,6,1,6}, {2,7,0,7}, {1,9,0,10},  /* ASCII 112..119 */
    {2,6,0,7}, {3,6,0,7}, {2,6,0,6}, {8,2,0,5}, {5,1,3,1}, {1,2,0,4}, {1,9,1,6},  /* ASCII 120..126 */
};

static int pixel_offset(float distance) {
    return (int)(distance < 0 ? distance - 0.5f : distance + 0.5f);
}

void loa_player_name_draw(CpuState *s) {
    unsigned i;
    const struct player_name *name = find_name(s->r[16], &i);
    if (!name) return;
    uint16_t code = name->unicode[i];
    float relative_x = s->f[12] / 0.75f;
    float relative_y = s->f[13] / 0.75f;
    if (code >= 0xff01 && code <= 0xff5e) {
        const struct ink_bounds *ink = &wide_latin_ink[code - 0xff01 + 1];
        if (ink->width) {
            float zoom = (float)ink->reference_width / ink->width;
            /* Keep single-pixel stems legible at PSP resolution. */
            if (zoom > 1.5f) zoom = 1.5f;
            s->r[5] += pixel_offset((ink->reference_left - ink->left * zoom) * relative_x);
            s->f[12] *= zoom;
        }
        s->f[13] *= 1.166667f;
    } else if (code >= 32 && code <= 126) {
        s->f[12] *= name->advances[i] / 6.0f;
        s->f[13] *= 1.166667f;
    } else {
        s->f[12] /= 0.75f;
        s->f[13] /= 0.75f;
    }
    s->r[6] -= pixel_offset(relative_y);
}
