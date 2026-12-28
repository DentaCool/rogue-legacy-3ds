# meta/app.rsf for an old 3DS: 96 MB, 268 MHz, and a title id of its own (never
# change it), so that both can be installed on the same console
s/: 64MB/: 96MB/
s/: 124MB/: Legacy/
s/: 804MHz/: 268MHz/
s/L2Cache  *: true/L2Cache : false/
s/Core2  *: true/Core2 : false/
s/0xFB4C1/0xFB4C2/
s/RogueLeg\b/RogueOld/
s/H-RLEG/H-RLEO/
