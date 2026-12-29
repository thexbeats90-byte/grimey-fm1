# SPDX-License-Identifier: MPL-2.0
"""The records: which bars of which recording (seconds; found by dig.py, sources in SOUNDS.md), their harmony by half bars, what
the arpeggio plays with them, and how they went to tape: hi, lo: the band in Hz; drive; choir: (voices, about which note, how loud)."""
Q = {"m": (0, 3, 7), "dim": (0, 3, 6, 9), "M": (0, 4, 7), "m7": (0, 3, 7, 10), "hd": (0, 3, 6, 10), "D7": (0, 4, 7, 10)}
PC = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5, "F#": 6, "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}
def chord(s):                                              # "F#dim": its pitch classes, the root first
    r = s[:2] if s[1:2] == "#" else s[:1]
    return [(PC[r] + i) % 12 for i in Q[s[len(r):]]]
def rec(name, file, start, end, har, tone, tune=0, **how):
    har = har.split(); assert len(har) in (2, 4)
    return name, file, start, end, len(har) // 2, [chord(h) for h in har], tone, dict(dict(hi=8200, lo=140, drive=1.4, choir=None, tune=tune), **how)
REC = [
 # voices
 rec("OPERA", "rusalka", 191.03, 194.00, "D#m Chd", "HARP", 6),
 rec("CURTAIN", "rusalka", 335.55, 338.22, "D#m Chd", "PIANO", 6),
 rec("LAST ARIA", "rusalka", 349.07, 353.66, "Ahd F#dim Adim D#dim", "RHODES", 6),
 rec("OLD SINGER", "america", 93.25, 95.99, "A#m7 Cm7", "PIANO", 12),
 rec("LOUNGE", "america", 49.13, 53.71, "Gm7 Gm7 A#M F#m7", "GUITAR", 12),
 rec("TESTIMONY", "liftev", 99.66, 102.38, "Fm7 Gm", "RHODES", -4),
 rec("CHURCH", "liftev", 141.11, 144.20, "Gm7 Fm7", "OOH", -4),
 # harp and strings
 rec("PENTHOUSE", "sacree", 38.43, 43.86, "Dm7 Gm Ehd Am7", "HARP", 8),
 rec("MARBLE", "sacree", 62.30, 65.39, "Am Em", "CELESTE", 8),
 rec("SMOKE RING", "sacree", 232.78, 235.06, "Gm Ehd", "HARP", 8),
 # strings and orchestra
 rec("CZARDAS", "army", 7.34, 10.49, "Dm Gm", "PIANO", 2),
 rec("BLACK GLOVES", "army", 19.90, 22.15, "Adim Dm7", "HARP", 2),
 rec("MONTANA", "american", .35, 2.79, "Dm Dm7", "GUITAR", 22),
 rec("LACKAWANNA", "american", 86.94, 92.83, "Gm Ehd Gm7 Ehd", "PIANO", 22, choir=("ooh", 67, .35)),
 rec("PELHAM", "borodin1", 345.35, 348.44, "F#m F#m", "VIOLIN", 12),
 rec("WIRETAP", "borodin1", 351.60, 354.36, "Bm G#hd", "RHODES", 12),
 rec("STASH", "mend6", 193.91, 199.23, "Fm Fm A#m7 A#m", "PIANO", 20),
 rec("INDICTMENT", "mend6", 266.63, 269.24, "Gdim A#m", "HARP", 20),
 rec("LONG WAY", "notturno", 85.54, 88.28, "Bm Bm7", "GUITAR", 10, choir=("ahh", 66, .4)),
 rec("PIZZERIA", "anitra", 45.16, 47.81, "G#m Bm", "CELESTE", 16),
 rec("CONSIGLIERE", "anitra", 142.66, 145.75, "Ddim G#dim", "HARP", 16),
 rec("FUNERAL", "aase", 12.24, 15.19, "F#m Bm", "CHOIR", 8),
 rec("WIDOW", "aase", 55.36, 60.42, "F#m F#m G#hd G#hd", "PIANO", 8),
 rec("COURTROOM", "brahms4", 581.13, 584.05, "C#m7 F#m", "RHODES", 14),
 rec("EAST SIDE", "italian", 9.27, 14.49, "Am7 Dm Dm7 Dm7", "PIANO", 8),
 rec("GREASE", "k421", 427.13, 430.10, "Dm Gm", "CELESTE", 22),
 rec("SCALES", "k421", 85.52, 88.31, "Am Gm7", "RHODES", 22),
 rec("SIX SHOTS", "mend6b", 256.53, 258.95, "Gm7 Ghd", "PIANO", 22),
 rec("HITMAN", "mend6b", 89.65, 95.46, "Cm Dhd Cdim F#dim", "VIOLIN", 22),
 rec("SUNDAY", "scottish", 147.07, 149.88, "Em7 Em", "CHOIR", 10, choir=("ahh", 67, .4)),
 rec("PRAYER", "suk", 298.17, 304.67, "Am7 Dm7 Bhd Dm7", "OOH", 22),
 rec("KINGPIN", "vltava", 655.08, 660.33, "G#m G#m7 C#m7 C#m7", "PIANO", 14),
]
