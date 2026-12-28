#!/usr/bin/env python3
"""Copies a few sprites of a big converted sheet into a small sheet, so a
screen that needs four images does not load a 16 MB texture. Run after
convert_assets.py (stdlib only):

    python3 tools/make_subsheet.py assets

Writes assets/manorExtraSpritesheet and assets/uiExtraSpritesheet (.tex/.spr), the latter from miscSpritesheet (the
dialogue box, the choice highlight, the stat plate, the talk bubbles, the
death screen spotlight and ghost, the minimap frame, the get item
screen), getItemScreen and
language sheets (the options screen). Same sprite and character names as
the original sheets, so the code just loads the small sheet instead.
"""
import os
import struct
import sys

SHEETS = {'uiExtraSpritesheet': {
    'miscSpritesheet': ['DialogBox_Sprite', 'DialogueChoiceHighlight_Sprite', 'GameOverStatPlate_Sprite',
                        'ContinueTextIcon_Sprite', 'EndTextIcon_Sprite', 'UpArrowBubble_Sprite', 'ExclamationSquare_Sprite',
                        'GameOverSpotlight_Sprite', 'PlayerGhost_Sprite', 'MinimapBG_Sprite',
                        'BlueprintFoundBG_Sprite', 'LevelUpParticleFX_Sprite', 'Heart_Sprite', 'ManaCrystal_Sprite',
                        'Sword_Sprite', 'MagicBook_Sprite', 'Shield_Sprite', 'Backpack_Sprite'],
    'getItemScreenSpritesheet': ['OptionsScreenVolumeBar_Sprite', 'OptionsScreenVolumeBG_Sprite',
                                 'OptionsBar_Sprite', 'SkillUnlockPlate_Sprite',
                                 'BlueprintIcon_Sprite', 'RuneIcon_Sprite',
                                 'CompassBG_Sprite', 'Compass_Sprite'],
    'blacksmithUISpritesheet': ['King_Sprite'],   # GameOverBossScreen
    'languageSpritesheet': ['OptionsScreenTitle_Sprite_FR', 'BlueprintFoundText_Sprite_FR'],
    'language2Spritesheet': ['RuneFoundText_Sprite_FR', 'StatFoundText_Sprite_FR'],
}, 'manorExtraSpritesheet': {   # SkillScreen's sky, clouds and title
    '@TraitsBG_Sprite': ['TraitsBG_Sprite', 'TraitsCloud1_Sprite', 'TraitsCloud2_Sprite', 'TraitsCloud3_Sprite',
                         'TraitsCloud4_Sprite', 'TraitsCloud5_Sprite'],
    '@ManorTitleText_Sprite': ['ManorTitleText_Sprite'],
}, 'titlesSpritesheet': {   # the English titles (the other languages: languageSpritesheet)
    'getItemScreenSpritesheet': ['OptionsScreenTitle_Sprite', 'BlueprintFoundText_Sprite', 'RuneFoundText_Sprite',
                                 'SpellFoundText_Sprite', 'ItemFoundText_Sprite', 'StatFoundText_Sprite',
                                 'DeathDefyText_Sprite', 'SkillUnlockTitlePlate_Sprite'],
    'parallaxBGSpritesheet': ['DiaryEntryTitleText_Sprite'],   # the journal, and its translated titles
    'language3Spritesheet': [n + l for n in ('DiaryEntryTitleText_Sprite_', 'CriticalText_Sprite_') for l in ('FR', 'DE', 'SP', 'BR', 'PO', 'RU', 'ZH')],
    'blacksmithUISpritesheet': ['CriticalText_Sprite'],
}, 'hudSpritesheet': {   # the 3DS's bottom screen: full size, under other names (+ _Full)
    'mapSpritesheetBig': ['HPBarLeft_Sprite', 'HPBarMid_Sprite', 'HPBarRight_Sprite', 'HPBar_Sprite',
                          'MPBarLeft_Sprite', 'MPBarMid_Sprite', 'MPBarRight_Sprite', 'MPBar_Sprite',
                          'PlayerHUDLvlText_Sprite', 'PlayerUICoin_Sprite'],
}, 'cardSpritesheet': {   # ProfileCardScreen: the hero's picture
    '@CardCastleBG_Sprite': ['CardCastleBG_Sprite', 'CardGardenBG_Sprite', 'CardDungeonBG_Sprite', 'CardTowerBG_Sprite'],
}, 'courtSpritesheet': {   # the courtyard's mountains, off the title screen's sheet (+ _Full)
    'titleScreen3Spritesheet': ['StartRoomMountains_Sprite'],
}}
CORPSE = 'EnemyFairyGhostBoss%s'   # the garden boss stays in its room, grey (FairyBossRoom.Draw)
FULL = {'hudSpritesheet', 'courtSpritesheet'}   # their sprites get other names
WIDTHS = {'hudSpritesheet': 512, 'titlesSpritesheet': 1024, 'courtSpritesheet': 1024, 'cardSpritesheet': 1024}
CHARACTERS = ['DialogBox_Character', 'GameOverStatPlate_Character', 'SkillUnlockPlate_Character']
WIDTH = 2048   # halved in memory: at most 1024 for the 3DS


def read_tex(path):
    with open(path, 'rb') as f:
        magic, w, h = struct.unpack('<4sII', f.read(12))
        assert magic == b'RLT1', path
        return w, h, f.read(w * h * 4)


def main():
    assets = sys.argv[1] if len(sys.argv) > 1 else 'assets'
    for out, sources in SHEETS.items():
        make(assets, out, sources)
    make_corpse(assets)


def sheet_with(assets, sprite):
    """The converted sheet that holds this sprite"""
    for name in sorted(os.listdir(assets)):
        if name.endswith('.spr') and name[:-4] not in SHEETS and name != 'corpseSpritesheet.spr':
            with open(os.path.join(assets, name), encoding='utf-8') as f:
                if any(line.startswith('I\t%s\t' % sprite) for line in f):
                    return name[:-4]
    sys.exit('no sheet has ' + sprite)


def make(assets, OUT, sources):
    WIDTH = WIDTHS.get(OUT, globals()['WIDTH'])
    frames = []   # (source pixels, source width, fields of the I line)
    keep = []     # A/R lines of the kept sprites, C lines of the kept characters
    for source, sprites in sources.items():
        if source[0] == '@':
            source = sheet_with(assets, source[1:])
        sw, sh, px = read_tex(os.path.join(assets, source + '.tex'))
        last = None
        for line in open(os.path.join(assets, source + '.spr'), encoding='utf-8').read().splitlines():
            f = line.split('\t')
            if f[0] == 'I' and f[1] in sprites:
                frames.append((px, sw, f))
            elif f[0] == 'A':
                last = f[1]
                if last in sprites:
                    keep.append(line)
            elif f[0] == 'R' and last in sprites:
                keep.append(line)
            elif f[0] == 'C' and f[1] in CHARACTERS:
                keep.append(line)
    # shelf packing, tallest first, 1 px apart
    order = sorted(range(len(frames)), key=lambda i: -int(frames[i][2][6]))
    x = y = shelf = 0
    place = {}
    for i in order:
        w, h = int(frames[i][2][5]), int(frames[i][2][6])
        if x + w > WIDTH:
            x, y, shelf = 0, y + shelf + 1, 0
        place[i] = (x, y)
        x += w + 1
        shelf = max(shelf, h)
    height = y + shelf
    out = bytearray(WIDTH * height * 4)
    spr = []
    for i, (px, sw, f) in enumerate(frames):
        fx, fy, w, h = int(f[3]), int(f[4]), int(f[5]), int(f[6])
        ox, oy = place[i]
        for row in range(h):
            s = ((fy + row) * sw + fx) * 4
            d = ((oy + row) * WIDTH + ox) * 4
            out[d:d + w * 4] = px[s:s + w * 4]
        spr.append('\t'.join([f[0], f[1], f[2], str(ox), str(oy)] + f[5:]))
    if OUT in FULL:
        spr = [l.replace('_Sprite\t', '_Sprite_Full\t') for l in spr]
        keep = [l.replace('_Sprite\t', '_Sprite_Full\t') for l in keep]
    with open(os.path.join(assets, OUT + '.tex'), 'wb') as f:
        f.write(struct.pack('<4sII', b'RLT1', WIDTH, height))
        f.write(out)
    with open(os.path.join(assets, OUT + '.spr'), 'w', encoding='utf-8') as f:
        f.write('\n'.join(spr + keep) + '\n')
    print('%s: %d frames, %dx%d' % (OUT, len(frames), WIDTH, height))


def make_corpse(assets):
    """One frame of the dead skull with no saturation: corpseSpritesheet"""
    sheet = sheet_with(assets, CORPSE % 'Shoot_Sprite')
    sw, _, px = read_tex(os.path.join(assets, sheet + '.tex'))
    lines = [l.split('\t') for l in open(os.path.join(assets, sheet + '.spr'), encoding='utf-8').read().splitlines()]
    f = next(l for l in lines if l[:3] == ['I', CORPSE % 'Shoot_Sprite', '4'])
    c = next(l for l in lines if l[:2] == ['C', CORPSE % 'Shoot_Character'])
    fx, fy, w, h = map(int, f[3:7])
    W = 512
    out = bytearray(W * h * 4)
    for y in range(h):
        for x in range(w):
            s, d = ((fy + y) * sw + fx + x) * 4, (y * W + x) * 4
            b, g, r, a = px[s:s + 4]
            out[d:d + 4] = bytes([(r * 77 + g * 150 + b * 29) >> 8] * 3 + [a])
    with open(os.path.join(assets, 'corpseSpritesheet.tex'), 'wb') as t:
        t.write(struct.pack('<4sII', b'RLT1', W, h))
        t.write(out)
    name = CORPSE % 'Corpse_Sprite'
    with open(os.path.join(assets, 'corpseSpritesheet.spr'), 'w', encoding='utf-8') as t:
        t.write('\t'.join(['I', name, '0', '0', '0'] + f[5:]) + '\n')
        t.write('\t'.join(['A', name, '1', '0', '1', '']) + '\n')
        t.write('\t'.join(['C', CORPSE % 'Corpse_Character', name] + c[3:]) + '\n')
    print('corpseSpritesheet: %dx%d' % (W, h))


if __name__ == '__main__':
    main()
