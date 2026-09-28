"""Read BSA filename tables only; no sound data is extracted or redistributed.

Creates heuristic category mappings. Names cannot establish live actor state.
Run with the Skyrim Data directory and desired output TSV as arguments.
"""
import argparse
import struct
import re
from pathlib import Path

CATEGORIES = ['Unknown', 'Speech', 'Creature', 'Dragon', 'Weapon', 'Bow', 'Spell',
              'Shout', 'Trap', 'Fire', 'Footstep', 'Hoof', 'Cart', 'Door',
              'Machinery', 'Water', 'Splash', 'Ignored',
              'Undead', 'Daedra', 'Humanoid', 'Giant', 'Nature', 'Spirit', 'Construct']

def creature_category(p):
    # Identity comes from dedicated asset paths, never guessed from actor allegiance.
    tokens=set(re.split(r'[^a-z]+',p))
    if tokens & {'draugr','crdraugrvoice','skeleton','dragonpriest','vampirelord','mistman','boneman','wrathman'}:
        return 'Undead'
    if tokens & {'atronachflame','atronachfrost','atronachstorm','dremora','maledremora','femaledremora','seeker','lurker'}:
        return 'Daedra'
    if tokens & {'falmer','crfalmer','hagraven','crhagraven'}:
        return 'Humanoid'
    if tokens & {'giant','crgiantvoice'} and 'spiderfrostbite' not in tokens:
        return 'Giant'
    if 'spriggan' in tokens:
        return 'Nature'
    if tokens & {'wisp','wispmother','witchlight'}:
        return 'Spirit'
    if tokens & {'dwarvenspider','dwarvensphere','dwarvencenturion','ballista'}:
        return 'Construct'
    return 'Creature'

def filenames(path):
    with path.open('rb') as stream:
        magic, version, offset, flags, folders, files, folder_bytes, name_bytes, types = struct.unpack('<4s8I', stream.read(36))
        if magic != b'BSA\0' or version not in (104, 105) or flags & 3 != 3:
            return []
        if not types & 24:
            return []
        if folders > 100000 or files > 1000000 or name_bytes > 64000000:
            raise ValueError(f'Invalid archive counts: {path.name}')
        stream.seek(offset)
        records = [struct.unpack('<QIIQ' if version == 105 else '<QII', stream.read(24 if version == 105 else 16)) for _ in range(folders)]
        prefixes = []
        for record in records:
            size = stream.read(1)[0]
            folder = stream.read(size).rstrip(b'\0').decode('utf-8')
            stream.seek(16 * record[1], 1)
            prefixes.extend([folder] * record[1])
        names = stream.read(name_bytes).split(b'\0')
        if len(prefixes) != files or len(names) != files + 1 or names[-1]:
            raise ValueError(f'Invalid filename table: {path.name}')
        return [folder + '\\' + name.decode('utf-8') for folder, name in zip(prefixes, names)]

def classify(path):
    p = path.lower().replace('/', '\\')
    has = lambda *tokens: any(token in p for token in tokens)
    words=set(re.split(r'[^a-z]+',p))
    if not p.startswith('sound\\'):
        return 'Unknown', False
    # Player footsteps have separate assets, including jump/landing variants.
    if has('\\fst\\', 'footstep') and (has('\\player\\', 'fst_player_', 'footstep_player')):
        return 'Ignored', False
    if '\\voice\\' in p:
        family=creature_category(p)
        if family!='Creature':
            return family, has('combat', 'taunt', 'attack', 'detect', 'search')
        return 'Speech', has('combat', 'taunt', 'attack', 'detect', 'search')
    if has('shout', 'thu_um', 'thuum'):
        return 'Shout', True
    if has('dragon') and not has('dragonfly', 'dragonpriest') and has('roar', 'wing', 'flyby'):
        return 'Dragon', True
    if has('trap') and has('fire', 'flame'):
        return 'Fire', True
    if has('pressureplate', 'pressure_plate') or (has('trap') and has('click', 'trigger')):
        return 'Trap', True
    if has('splash'):
        return 'Splash', False
    if has('horse') and has('foot', 'hoof', 'walk', 'run'):
        return 'Hoof', False
    if has('\\fst\\', '_foot_', '\\foot\\', 'footstep'):
        return 'Footstep', False
    if has('\\wpn\\') and has('bow', 'arrow'):
        if words & {'equip','unequip','sheathe','unsheathe','idle','aim','ready','holster'}:
            return 'Ignored', False
        if words & {'draw','pull','nock','fire','release','shoot','projectile','impact'}:
            return 'Bow', True
        return 'Ignored', False
    if has('\\wpn\\') and has('swing', 'impact', 'clash', 'bash'):
        return 'Weapon', True
    if has('\\mag\\') and not has('drawsheathe', 'enchantedunsheathe', '_ready_') and has('charge', 'cast', 'fire', 'projectile', 'impact', 'explosion', 'release', 'wallnode', 'concentration_bolt', 'cloak_active', 'cloakfrost', 'cloakshock'):
        return 'Spell', True
    if has('cart', 'wagon'):
        return 'Cart', False
    if (words & {'door','doors','lever'} or has('\\drs\\')) and words & {'open','close','lock','unlock','handle','lever','activate'} and not words & {'wind','ambient','ambience','loop','lp'}:
        return 'Door', False
    if has('dwarven', 'dwarve', 'dwemer') and has('machine', 'gear', 'mechanism', 'steam'):
        return 'Machinery', False
    if has('campfire', 'brazier', 'firepit', 'fireplace'):
        return 'Fire', False
    if has('river', 'waterfall', 'stream_lp'):
        return 'Water', False
    # Actual stock draugr/skeever/spider assets use these names rather than growl/idle.
    if '\\npc\\' in p and has('idle', 'growl', 'roar', 'bark', 'howl', 'attack', 'alert', 'search', 'combat', 'aware', 'conscious', 'breathe', 'injured', 'death', 'alcoveexit', 'holeexit', 'spit'):
        return creature_category(p), has('attack', 'alert', 'search', 'combat', 'aware', 'injured', 'alcoveexit', 'holeexit', 'spit')
    return 'Unknown', False

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    paths = set()
    for archive in sorted(args.data.glob('*.bsa')):
        paths.update(name for name in filenames(archive) if name.lower().endswith(('.wav', '.xwm', '.fuz')))
    rows = []
    counts = {}
    for path in sorted(paths):
        category, urgent = classify(path)
        if category != 'Unknown':
            rows.append(f'{CATEGORIES.index(category)}\t{int(urgent)}\t{path}')
            counts[category] = counts.get(category, 0) + 1
    args.output.write_text('# Category ID\tUrgent\tResource path; filename heuristics, not live actor state\n' + '\n'.join(rows) + '\n', encoding='utf-8')
    print(f'Indexed {len(rows)} of {len(paths)} audio filenames: {counts}')

if __name__ == '__main__':
    main()
