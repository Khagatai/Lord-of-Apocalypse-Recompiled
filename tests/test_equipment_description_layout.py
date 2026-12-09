import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from equipment_description_layout import CARD_WORDING, equipment_width, fit_equipment_details, reflow_profiles
from item_description_layout import width
from mes_codec import Bundle, GlyphTable, Message
from mes_tokens import message_template


class EquipmentDescriptions(unittest.TestCase):
    table = GlyphTable(tuple(range(128)))

    def test_wide_letters_can_exceed_the_old_ascii_budget(self):
        line = 'mmmm ' * 4
        self.assertLess(width(line), 144)
        self.assertGreater(equipment_width(line), 144)

    def test_instruction_page_reserves_button_width_and_preserves_its_operand(self):
        prefix = 'a' * 29
        words = self.table.encode(prefix + ' ') + (0xfff4, 7) + self.table.encode('go') + (0xffff,)
        message = Message((0xffff, 0, 0, 0), (words,))
        raw = Bundle(1, (0,), b'', (message.build(),)).build()
        page = next(p for p in reflow_profiles()[0x410cc] if p['name'] == 'instruction-page')
        with patch('equipment_description_layout.reflow_profiles',
                   return_value={0x410cc: [dict(page, ranges=[[0, 0]])]}):
            fixed = fit_equipment_details(raw, self.table, 0x410cc)
            self.assertEqual(fixed, fit_equipment_details(fixed, self.table, 0x410cc))
        lines, commands = message_template(Message.parse(Bundle.parse(fixed).blocks[0]), self.table)
        self.assertEqual(lines, [prefix, '<cmd:0>go'])
        self.assertEqual(commands, ((0xfff4, 7),))

    def bundle(self, count, values):
        blocks = []
        for index in range(count):
            text = values.get(index, 'Name')
            line = self.table.encode(text) + (0xffff,)
            blocks.append(Message((0xffff, 0, 0, 0), (line,)).build())
        return Bundle(1, tuple(range(count)), b'', tuple(blocks)).build()

    def test_standard_and_charged_magic_keep_all_words_and_leave_names_alone(self):
        text = 'Launch an element that deals more damage after charging.'
        before = self.bundle(683, {526: text, 527: text, 541: text})
        after = fit_equipment_details(before, self.table, 0x40da0)
        previous, current = Bundle.parse(before), Bundle.parse(after)
        self.assertEqual([i for i in range(683) if previous.blocks[i] != current.blocks[i]], [527, 541])
        for i in (527, 541):
            lines, _ = message_template(Message.parse(current.blocks[i]), self.table)
            self.assertEqual(' '.join(lines), text)
            self.assertLessEqual(max(map(width, lines)), 144)
        self.assertEqual(after, fit_equipment_details(after, self.table, 0x40da0))

    def test_card_wording_fits_above_gauge_and_rejects_unreviewed_effect_changes(self):
        entries = {i: wording[0] for i, wording in CARD_WORDING.items()}
        raw = self.bundle(36, entries)
        fixed = fit_equipment_details(raw, self.table, 0x40da1)
        for i in entries:
            lines, _ = message_template(Message.parse(Bundle.parse(fixed).blocks[i]), self.table)
            self.assertEqual(' '.join(lines), CARD_WORDING[i][1])
            self.assertLessEqual(len(lines), 3)
            self.assertLessEqual(max(map(width, lines)), 144)
        entries[35] += ' Heals allies.'
        with self.assertRaisesRegex(ValueError, 'wording changed'):
            fit_equipment_details(self.bundle(36, entries), self.table, 0x40da1)
