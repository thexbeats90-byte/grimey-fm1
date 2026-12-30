# SPDX-License-Identifier: MPL-2.0
"""The records: which bars of which recording (seconds; found by dig.py, sources in SOUNDS.md), their harmony by half bars, and how they went to tape: hi, lo: the band in Hz; drive; choir: (voices, about which
note, how loud); slow: semitones it is slowed down by; room: how much hall; trem: an amplifier's tremolo, waves a record; back: backwards."""
Q = {"m": (0, 3, 7), "dim": (0, 3, 6, 9), "M": (0, 4, 7), "m7": (0, 3, 7, 10), "hd": (0, 3, 6, 10), "D7": (0, 4, 7, 10)}
PC = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5, "F#": 6, "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}
def chord(s):                                              # "F#dim": its pitch classes, the root first
    r = s[:2] if s[1:2] == "#" else s[:1]
    return [(PC[r] + i) % 12 for i in Q[s[len(r):]]]
def rec(name, file, start, end, har, tune=0, **how):
    har = har.split(); assert len(har) == 4
    how = dict(dict(hi=8200, lo=140, drive=1.4, choir=None, slow=0, room=0, trem=0, back=0, tune=tune), **how)
    h = [[(q - how["slow"]) % 12 for q in chord(c)] for c in har]
    return name, file, start, end, len(har) // 2, h[::-1] if how["back"] else h, how
REC = [
 # QUEENS: one instrument, close
 rec("SPANISH KEY", "granvals", 153.14, 156.90, "Bm Bm G#hd G#dim", 16, slow=5, room=.35, hi=6500),
 rec("VIGIL", "kolnidrei", 355.40, 361.09, "Bm Bm F#m C#hd", 10, hi=5200),
 rec("SAX MAN", "sax", 9.31, 12.93, "DM Gm7 Gm FD7", 4, slow=5, room=.7, hi=4600),
 rec("BLACK GLOVES", "anitra", 142.66, 148.07, "Ddim G#dim Ddim Fhd", 16),
 rec("STASH", "mend6", 406.00, 411.04, "Chd A#m7 A#m7 A#m", 20, hi=3600, drive=2.2),
 # BUFFALO: voices
 rec("CANTINA", "ayayay", 76.44, 80.64, "G#m7 C#m7 F#m7 G#m7", -14, slow=3, hi=3800, lo=220),
 rec("LOUNGE", "america", 49.13, 55.94, "Gm7 Gm7 F#m7 Cm7", 12, hi=7000),
 rec("CHURCH", "liftev", 134.68, 139.60, "Gm7 Gm7 Fhd Fm7", -4, slow=3, room=.5),
 rec("REVIVAL", "grace22", 62.35, 66.59, "Gm7 Gm Gm7 Chd", 28, slow=7, room=.8, hi=2200, lo=200),
 rec("ALONE", "hobbs", 48.72, 53.10, "FM Cm Dm7 Dm7", 0, slow=5, room=.9, hi=5600),
 # LOOP: big rooms
 rec("PENTHOUSE", "sacree", 232.78, 237.08, "Gm Edim Gm Am", 8, slow=3),
 rec("WIDOW", "aase", 55.36, 60.42, "F#m F#m G#hd G#hd", 8, hi=4200),
 rec("OPERA", "rusalka", 349.07, 354.22, "F#dim Ahd D#dim D#dim", 6),
 rec("COURTROOM", "brahms4", 605.07, 609.87, "Bm7 G#hd G#hd G#dim", 14, trem=8, hi=5600),
 rec("HYMN", "suk", 322.27, 327.52, "Am Adim BD7 Dm", 22, back=1, room=.5),
 # BRUTAL: from far away
 rec("DESERT", "duduk", 117.47, 122.21, "F#m F#m F#m D#dim", 28, slow=3, room=.4),
 rec("GARDEN", "koto", 16.23, 20.71, "FD7 Cm7 Cdim Fm7", -10, slow=5, room=.3),
 rec("KINGPIN", "vltava", 468.07, 473.76, "D#m D#m D#m D#m", 14),
 rec("BACK ROOM", "entrerriano", 95.53, 99.52, "G#m7 Fhd A#m G#m7", -6, slow=5, hi=3000, lo=260, drive=2.4),
 rec("ORGAN", "toccata", 113.27, 119.51, "A#dim A#dim Ehd Gdim", -6, hi=6000),
]
