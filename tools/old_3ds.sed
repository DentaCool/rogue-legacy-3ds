# meta/app.rsf for an old 3DS: 80 MB, 268 MHz, and a title id of its own (never
# change it), so that both can be installed on the same console. Not 96 MB: that
# leaves the system 12, and the HOME menu of a real old 3DS crashes for want of 13
s/: 64MB/: 80MB/
s/: 124MB/: Legacy/
s/: 804MHz/: 268MHz/
s/L2Cache  *: true/L2Cache : false/
s/Core2  *: true/Core2 : false/
s/0xFB4C1/0xFB4C2/
s/RogueLeg\b/RogueOld/
s/H-RLEG/H-RLEO/
