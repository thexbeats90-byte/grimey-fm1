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
 # QUEENS: Havoc and The Alchemist: slowed-down piano, vibes, a guitar in the dark
 rec("STAIRWELL", "doxentzsigmondmellowpiano64", 86.65, 91.32, "D#m7 D#m7 Chd Cdim", 0, slow=2, room=.35, hi=5200, drive=2),
 rec("THE BRIDGE", "backbaylounge41", 73.50, 79.33, "Am7 Fhd G#hd C#hd", -2, slow=2, room=.35, hi=5600, drive=2),
 rec("NIGHT SHIFT", "nightinvenice10", 36.63, 40.55, "Dm7 Gm Am GM", 0, slow=3, room=.4, hi=6000, drive=1.8),
 rec("NUMBERS", "lobbytime0", 23.95, 28.11, "Bm Cm F#hd F#hd", 8, slow=2, room=.45, hi=6000, drive=1.8),
 rec("SNAKE EYES", "satiateonlystrings74", 97.51, 102.30, "D#dim D#dim D#dim D#m", -2, slow=3, room=.2, hi=5600, drive=1.8),
 # BUFFALO: Daringer: soul jazz: a sax, brass, a Hammond, voices off old records
 rec("LATE SHOW", "onholdforyou19", 45.94, 50.21, "Am Em7 Em7 Dm", 0, slow=1, room=.45, hi=5200, drive=2),
 rec("FUNERAL", "funeralmarchforbrass47", 63.19, 67.27, "Gm Fm7 Cm FM", 0, slow=2, room=.35, hi=4600, drive=1.8),
 rec("GREASE", "leopardprintelevator9", 49.23, 52.83, "Am7 Am Dm7 Dm7", 0, slow=3, room=.35, hi=5000, drive=2.4),
 rec("CHURCH", "liftev", 134.68, 139.60, "Gm7 Gm7 Fhd Fm7", -4, slow=1, room=.5),
 rec("CHOIR LOFT", "america", 49.13, 55.94, "Gm7 Gm7 F#m7 Cm7", 12, hi=7000),
 # LOOP: library music: crime films and hotel lounges, left alone
 rec("DETECTIVE", "spygroove40", 62.08, 66.03, "D#m7 D#m D#m Cdim", 2, slow=3, room=.4, hi=5600, drive=1.9),
 rec("MIDNIGHT", "nightvigil40", 75.46, 79.89, "Am7 Am7 Ahd Cm", 2, slow=1, room=.2, hi=6000, drive=1.6),
 rec("PARIS", "asifigure20", 46.53, 51.08, "Bm7 Em7 Em Em", 2, slow=2, room=.4, hi=5600, drive=1.8, trem=16),
 rec("HOTEL", "latenightradio30", 62.03, 66.90, "Em Am Am Am", 2, slow=1, room=.5, hi=5600, drive=1.8),
 rec("SUNDAY", "studyandrelax34", 61.71, 66.77, "Am Bm7 Em7 Bdim", 2, slow=2, room=.35, hi=5400, drive=2),
 # BRUTAL: prog and soundtracks: an organ, a violin, a flute, low brass, an acoustic guitar
 rec("CATHEDRAL", "tybedourtybedoursongmoon006238", 60.22, 65.32, "Ehd Dm7 Dm7 Am7", -22, slow=2, room=.3, hi=5200, drive=2),
 rec("COLD WAR", "trioforpianoviolinandviola15", 15.63, 19.67, "Fm Dhd GM Cm", 0, slow=3, room=.5, hi=5000, drive=1.9),
 rec("SMOKE", "leopardprintelevator57", 96.93, 101.27, "Bhd Em7 Am Am", 0, slow=2, room=.45, hi=5400, drive=1.8),
 rec("KNUCKLES", "privateeye26", 26.26, 29.93, "Dm7 Am7 Am7 DM", 2, slow=3, room=.35, hi=5000, drive=2.1),
 rec("THE WOODS", "midnighttale2", 21.43, 26.80, "Em7 Em Em7 Am", 4, slow=1, room=.35, hi=5200, drive=1.8),
]
