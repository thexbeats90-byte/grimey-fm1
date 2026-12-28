# SPDX-License-Identifier: MPL-2.0
"""The records' scores: one bar (two harmonies) or two (four), our own. Few notes: a motif, room round it, and the same again with another end.
(name, bpm, root, the harmony of each half bar, the note the arpeggio plays (instrument, MIDI), how it was recorded,
[(instrument, [(beat, beats, MIDI note or notes, velocity)])]). What they borrow from is in docs/ANALISIS.md.
Recorded: room 0..1; dig: played so many semitones higher and slowed back down; hi, lo: its band in Hz; drive: the tape's."""
Q = {"m": (0, 3, 7), "dim": (0, 3, 6, 9), "M": (0, 4, 7), "m7": (0, 3, 7, 10), "m9": (0, 2, 3, 7), "hd": (0, 3, 6, 10), "tri": (0, 3, 6)}
PC = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5, "F#": 6, "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}
def chord(s):                                              # "F#dim": its pitch classes
    r = s[:2] if s[1:2] == "#" else s[:1]
    return [(PC[r] + i) % 12 for i in Q[s[len(r):]]]
def rec(name, bpm, har, tone, how, *parts):
    har = har.split(); r = har[0][:2] if har[0][1:2] == "#" else har[0][:1]
    parts = [(i, [(b, d, n if isinstance(n, list) else [n], v) for b, d, n, v in ev]) for i, ev in parts]
    return name, bpm, PC[r], [chord(h) for h in har], tone, dict(dict(room=.5, dig=3, hi=8200, lo=135, drive=1.4), **how), parts
REC = [
 # ---- keys
 rec("CELESTE", 88, "Bm Bm F#M F#M", ("knight", 66), dict(room=.6), ("glock", [(0, 2, 78, .8), (2, 1, 74, .6), (3, 1, 73, .55), (4, 2, 78, .8), (6, 2, 70, .7)]), ("knight", [(0, 3.5, [59, 62], .6), (4, 3.5, [58, 61], .55)])),
 rec("DON", 84, "Dm Dm AM AM", ("knight", 65), dict(room=.35, dig=4, hi=7000), ("knight", [(0, .9, [57, 65], .7), (1, .45, 69, .55), (1.5, 2, 68, .6), (4, .9, [57, 64], .7), (5, .45, 67, .5), (5.5, 2, 61, .6)])),
 rec("GALLOWS", 90, "Gm F#dim", ("upright", 62), dict(room=.2, dig=2, drive=2.2), ("upright", [(0, .5, [55, 62], .95), (1.5, .8, 58, .6), (2.5, 1.4, [54, 60], .85)])),
 rec("SHADOWS", 94, "F#m F#m D#m D#m", ("upright", 66), dict(room=.45, dig=5, hi=6500), ("upright", [(t + b, d, [n + k for n in ns], v) for b, k in ((0, 0), (4, -3)) for t, d, ns, v in [(0, .7, [66], .85), (.75, .7, [69], .7), (1.5, .9, [68], .7), (2.5, 1.4, [61, 66], .8)]])),
 rec("GIALLO", 92, "Dm Dm Dm C#dim", ("harpsi", 65), dict(room=.55, dig=2), ("harpsi", [(0, .5, 62, .85), (.5, .5, 69, .6), (1.5, 1.4, 65, .7), (4, .5, 62, .85), (4.5, .5, 69, .6), (5.5, 1.9, 64, .7)]), ("violins", [(2, 1.9, 74, .4), (6, 1.9, 73, .45)])),
 rec("SMOKE", 80, "F#m F#m DM C#M", ("wurli", 66), dict(room=.25, drive=2.0), ("wurli", [(0, 1.8, [61, 66, 69], .7), (2.5, 1.2, 68, .5), (4, 1.8, [62, 66, 69], .7), (6.5, 1.3, 65, .55)])),
 rec("MIRAGE", 78, "A#m7 Cdim", ("rhodes", 65), dict(room=.4, hi=6800), ("rhodes", [(0, 1.8, [61, 65, 68], .65), (2, 1.8, [60, 66, 69], .65)]), ("mutehorn", [(1, .9, 70, .45)])),
 rec("PIANETA", 86, "Gm DM", ("pianet", 62), dict(room=.2, dig=0, drive=2.4), ("pianet", [(0, .8, [58, 62], .75), (1.5, .4, 67, .5), (2.5, 1.2, 66, .6)])),
 rec("VESPERS", 76, "C#m Cdim", ("renorgan", 64), dict(room=.9), ("renorgan", [(0, 1.9, [61, 68], .7), (2, 1.9, [60, 69], .7)]), ("tubular", [(0, 3, 73, .45)])),
 rec("WARD 9", 84, "Bm Cdim", ("chimes", 71), dict(room=.7, dig=5), ("chimes", [(0, .9, 78, .7), (1, .9, 74, .6), (2, .9, 72, .65), (3, .9, 69, .55)])),
 # ---- strings plucked
 rec("DUEL", 86, "Em Em CM Em", ("twang", 64), dict(room=.7), ("twang", [(0, 1.2, 64, .8), (1.5, .5, 67, .6), (2, 1.8, 66, .75), (4, 1.2, 64, .8), (5.5, .5, 60, .6), (6, 1.8, 59, .8)])),
 rec("VELVET", 80, "Fm Edim", ("jazzgtr", 65), dict(room=.3, hi=6000), ("jazzgtr", [(0, 1.4, [60, 68], .75), (1.5, .45, 67, .5), (2, 1.8, [58, 64], .7)])),
 rec("ROMA", 88, "Am Am EM EM", ("nylon", 64), dict(room=.45), ("nylon", [(0, .9, 57, .8), (.5, .9, 64, .55), (1, 1.9, 72, .75), (3, .9, 71, .5), (4, .9, 56, .8), (4.5, .9, 64, .55), (5, 2.8, 71, .75)])),
 rec("NARCO", 84, "Em Em FM Em", ("nylon", 64), dict(room=.3, dig=5, drive=2.0), ("nylon", [(0, 1.4, [59, 64], .8), (1.5, .4, 65, .6), (2, 1.9, 64, .7), (4, 1.4, [60, 65], .8), (5.5, .4, 67, .5), (6, 1.9, 64, .7)])),
 rec("ACID", 90, "Em BM", ("fuzz", 64), dict(room=.35, drive=1.8), ("fuzz", [(0, 1.4, 64, .7), (1.5, .4, 67, .6), (2, 1.6, 63, .7)]), ("organ", [(0, 3.8, 59, .4)])),
 rec("OPIUM", 78, "Gm F#dim", ("zither", 67), dict(room=.6), ("zithertrem", [(0, .9, 67, .8), (1, .9, 70, .7), (2, 1.9, 66, .75)]), ("celli", [(0, 1.9, 62, .35), (2, 1.9, 60, .35)])),
 rec("STILETTO", 94, "Em Edim", ("vpizz", 67), dict(room=.4, dig=2), ("vpizz", [(0, .4, 64, .9), (.5, .4, 67, .6), (1.5, .4, 71, .7), (2.5, .4, 70, .8)])),
 rec("BROWNSTONE", 82, "Am EM", ("marimba", 69), dict(room=.5, dig=4), ("marimba", [(0, .7, 69, .8), (.75, .9, 72, .6), (2, 1.5, 68, .75)]), ("vibes", [(2, 1.9, 64, .4)])),
 # ---- strings bowed
 rec("WIDOW", 82, "Cm Cm Bdim Bdim", ("violas", 67), dict(room=.6, dig=4), ("violin", [(0, 3.4, 79, .6), (4, 1.9, 80, .65), (6, 1.9, 74, .6)]), ("violas", [(0, 3.9, [60, 63], .55), (4, 3.9, [59, 65], .55)])),
 rec("TREMOR", 86, "Gm F#dim", ("knight", 67), dict(room=.7), ("trem", [(0, 1.9, [67, 70], .6), (2, 1.9, [66, 72], .6)]), ("knight", [(1, .9, 79, .7), (3, .9, 78, .7)])),
 rec("HUSTLER", 90, "G#m G#m EM Gdim", ("violins", 71), dict(room=.45, dig=5), ("violins", [(0, 1.4, 75, .65), (1.5, .45, 78, .5), (2, 1.9, 75, .65), (4, 1.9, 71, .6), (6, 1.9, 70, .65)]), ("rhodes", [(0, 1.5, [63, 68], .6), (6, 1.5, [61, 67], .55)])),
 rec("FURS", 84, "Fm Edim", ("harp", 65), dict(room=.55, dig=4), ("violins", [(0, 1.9, 72, .6), (2, 1.9, 70, .6)]), ("harp", [(0, 1.8, [60, 68], .6), (2, 1.8, [61, 64], .55)])),
 rec("MORGUE", 80, "C#m AM", ("upright", 61), dict(room=.9, dig=0), ("bowed", [(0, 1.9, 68, .6), (2, 1.9, 69, .6)]), ("upright", [(0, 1, 61, .75), (3, .9, 64, .45)])),
 rec("COLD WAR", 86, "Bm F#M", ("psaltery", 74), dict(room=.7, hi=7000), ("psaltery", [(0, 1.9, 74, .6), (2, 1.9, 73, .6)]), ("knight", [(0, .6, 59, .75), (1.5, .4, 59, .5), (2, .9, 58, .75)])),
 # ---- wind
 rec("NOIR", 86, "Fm Fm C#M C#M", ("trumpet", 68), dict(room=.6, dig=2), ("trumpet", [(.5, 1, 72, .75), (1.75, .4, 75, .55), (2.25, 1.7, 71, .75), (6, 1.8, 68, .7)]), ("knight", [(0, 1.5, [56, 60], .6), (4, 1.5, [56, 61], .6)])),
 rec("CONSIGLIERE", 88, "Cm Bdim", ("mutehorn", 63), dict(room=.35, dig=2, drive=1.9), ("mutehorn", [(0, .4, [63, 67], .85), (.75, .4, [63, 67], .6), (2.5, 1.3, [62, 68], .8)])),
 rec("SICARIO", 88, "Gm F#dim", ("trombone", 58), dict(room=.4, drive=2.0), ("trombone", [(0, .9, 58, .8), (1.5, .45, 57, .6), (2, 1.8, 54, .8)]), ("glock", [(3.5, 1, 84, .35)])),
 rec("CORNICHE", 84, "Dm Dm Dm C#dim", ("bassoon", 62), dict(room=.35, dig=2), ("bassoon", [(0, .4, 62, .8), (.75, .4, 62, .6), (1.5, 1.6, 65, .75), (4, .4, 62, .8), (4.75, .4, 62, .6), (5.5, 1.9, 61, .75)]), ("pizz", [(3.5, .5, 69, .6), (7.5, .5, 67, .6)])),
 rec("SOLITAIRE", 80, "Cm Cm G#M G#M", ("clarinet", 67), dict(room=.65), ("clarinet", [(0, 2.8, 67, .65), (3, .9, 68, .5), (4, 3.5, 63, .65)]), ("folkharp", [(1, 2.5, [60, 67], .6), (5, 2.5, [60, 68], .55)])),
 rec("FOG", 88, "Em9 Em9 F#hd F#hd", ("vibes", 67), dict(room=.7), ("vibes", [(0, 3, [55, 66], .7), (4, 3, [57, 64], .7)]), ("flute", [(2.5, 1.4, 71, .55), (6.5, 1.4, 69, .55)])),
 rec("DUST BOWL", 82, "Dm Dm G#dim G#dim", ("harmonica", 69), dict(room=.5), ("harmonica", [(0, 1.4, 69, .7), (1.5, .45, 72, .55), (2, 1.9, 69, .7), (6, 1.8, 68, .7)]), ("twang", [(0, 2.4, [57, 62], .6), (4, 2.4, [56, 62], .6)])),
 rec("LAST CALL", 78, "Fm Fm CM CM", ("sax", 65), dict(room=.4, dig=2, hi=7000), ("sax", [(0, 1.9, 72, .6), (2, .9, 70, .5), (3, .9, 68, .5), (4, 3.4, 67, .6)]), ("upright", [(0, 1.8, [56, 60], .6), (4, 1.8, [55, 64], .55)])),
 rec("TENEMENT", 82, "Dm A#M Dm Dm", ("oboe", 65), dict(room=.6, dig=4), ("oboe", [(0, 1.9, 69, .6), (2, 1.8, 70, .6), (4, 2.8, 65, .65)]), ("folkharp", [(3, .9, 62, .5), (7, .9, [62, 69], .5)])),
]
assert all(b < 2 * len(r[3]) for r in REC for _, e in r[6] for b, *_ in e)
if __name__ == "__main__":                                 # python scores.py: how full each is, and notes that are not in the harmony
    for name, bpm, root, har, tone, how, parts in REC:
        ev = [(b, n) for _, e in parts for b, _, ns, _ in e for n in ns]
        print("%-12s %2d notes, %2d moments  out: %s" % (name, len(ev), len({b for b, _ in ev}), [(b, n) for b, n in ev if n % 12 not in har[int(b // 2)]]))
