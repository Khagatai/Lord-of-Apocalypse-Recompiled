"""Fit English descriptions to the same panels used by the equipment menus."""
import hashlib
import json
from functools import lru_cache
from pathlib import Path

from item_description_layout import replace, width, wrap
from mes_codec import Bundle, Message
from mes_tokens import TAG, message_template


# Nominal ink-cell widths for printable ASCII measured from the current game
# font. At the equipment panel scale its draw routine advances by 1 + 39/80
# of this width. Keep the six-/twelve-pixel budget as an additional guard.
_ASCII_CELLS = (
    8,4,6,10,12,14,13,4,6,6,8,10,4,7,4,8,
    12,6,12,12,12,12,12,12,12,12,4,4,10,11,10,12,
    14,13,12,12,12,12,12,12,13,4,10,12,12,14,13,12,
    12,12,13,12,12,12,12,16,13,12,12,6,7,6,8,8,
    5,10,10,10,10,10,8,12,10,4,4,10,4,14,10,10,
    10,11,9,10,8,10,10,14,10,10,10,5,4,4,8,
)


def equipment_width(line):
    units = sum(80 + 39 * _ASCII_CELLS[ord(c) - 32] if 32 <= ord(c) < 127 else 960
                for c in TAG.sub('', line))
    return max(width(line), units / 80)


# The mana gauge leaves only three lines. Match the complete old wording
# before shortening it so future translations cannot silently lose effects.
CARD_WORDING = {
    20: ('Inflict all enemies with paralysis. More effective on smaller foes.',
         'Paralyzes all foes. More effective on smaller foes.'),
    25: ('Damages and inflicts SLOW on all enemies. More effective on smaller foes.',
         'Damages and slows all foes. More effective on smaller foes.'),
    26: ('Deals continous damage to all enemies. Effective regardless of size.',
         'Deals lasting damage to all foes of any size.'),
    28: ('Makes easier for all players to knock down enemies and destroy body parts.',
         'Helps all players knock foes down and break body parts.'),
    35: ('Deals continous damage to all enemies. Effective on smaller foes.',
         'Deals lasting damage to all foes. Especially effective on small foes.'),
}


@lru_cache(maxsize=1)
def reflow_profiles():
    path = Path(__file__).resolve().parents[1] / 'config/text-panel-layout.json'
    by_resource = {}
    for profile in json.loads(path.read_text(encoding='utf-8'))['profiles']:
        if profile.get('reflow'):
            by_resource.setdefault(int(profile['resource_id'], 16), []).append(profile)
    return by_resource


@lru_cache(maxsize=None)
def panel_wording(filename):
    path = Path(__file__).resolve().parents[1] / 'config' / filename
    return json.loads(path.read_text(encoding='utf-8'))


def encoded_panel_words(message):
    # Each MES row has a length prefix; its payload includes the line ending
    # and any colour operands. Include even the first prefix in the budget.
    return sum(1 + len(line) for line in message.lines)


def fit_equipment_details(raw, table, resource_id):
    profiles = reflow_profiles().get(resource_id)
    if not profiles:
        return raw
    bundle = Bundle.parse(raw)
    if len(bundle.offsets) != len(bundle.blocks):
        raise ValueError('Equipment descriptions share an unmeasured message pointer')
    replacements = {}
    for profile in profiles:
        for first, last in profile['ranges']:
            for index in range(first, last + 1):
                block = bundle.offsets[index]
                message = Message.parse(bundle.blocks[block])
                lines, commands = message_template(message, table)
                icon_width = profile.get('icon_width', 0)
                def measure(line):
                    return equipment_width(line) + icon_width * sum(
                        commands[int(tag[1])][0] == 0xfff4 for tag in TAG.finditer(line))
                wording = CARD_WORDING.get(index) if resource_id == 0x40da1 else None
                wording_table = panel_wording(profile['wording_file']) if 'wording_file' in profile else {}
                entry = wording_table.get(f'{resource_id:08x}:{index}', wording_table.get(str(index)))
                limit = profile.get('encoded_word_limit')
                if entry:
                    original = ' '.join(' '.join(lines).split())
                    if (original != entry['text'] and
                            hashlib.sha256(original.encode('utf-8')).hexdigest() != entry['source_sha256']):
                        raise ValueError(f'{profile["name"]} {index} wording changed')
                    source = [entry['text']]
                elif wording:
                    if ' '.join(' '.join(lines).split()) not in wording:
                        raise ValueError(f'Ultimate Card {index} wording changed')
                    source = [wording[1]]
                elif (max(map(measure, lines)) <= profile['width'] and len(lines) <= profile['rows']
                      and (limit is None or encoded_panel_words(message) <= limit)):
                    continue
                else:
                    source = lines
                fitted = wrap(source, max_width=profile['width'], measure=measure,
                              normalize_controls=not profile.get('preserve_tag_spacing', False))
                if fitted != lines:
                    updated = replace(
                        message, fitted, table, max_rows=profile['rows'],
                        max_width=profile['width'], preserve_words=not (wording or entry),
                        allow_icons=bool(icon_width))
                    if limit is not None and encoded_panel_words(updated) > limit:
                        raise ValueError(f'{profile["name"]} {index} exceeds the active quest text buffer')
                    replacements[block] = updated
    return bundle.build(replacements) if replacements else raw
