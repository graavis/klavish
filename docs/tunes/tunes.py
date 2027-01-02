# The tunes on the front page, one for each piano: python tunes.py <folder>
import mido, sys, os
B = 480
def save(name, bpm, notes):
    ev = []
    for b, d, p, v in notes: ev += [(round(b * B), 1, p, v), (round((b + d) * B), 0, p, 0)]
    m = mido.MidiFile(ticks_per_beat=B); t = mido.MidiTrack(); m.tracks.append(t); t.append(mido.MetaMessage('set_tempo', tempo=mido.bpm2tempo(bpm))); last = 0
    for a, on, p, v in sorted(ev): t.append(mido.Message('note_on' if on else 'note_off', note=p, velocity=v, time=a - last)); last = a
    m.save(os.path.join(sys.argv[1], name + '.mid'))

# Regular: a slow one in C, Fmaj7 G7 Em7 Am7 and home. The notes of a bar are held, as with the pedal
n = []
for bar, (left, tune) in enumerate([
    ((41, 48, 57, 60, 64, 60), [(0, 1.5, 76), (1.5, .5, 77), (2, 1, 76), (3, 1, 72)]), ((43, 50, 59, 62, 65, 62), [(0, 1.5, 74), (1.5, .5, 76), (2, 2, 79)]),
    ((40, 47, 55, 59, 62, 59), [(0, 1.5, 79), (1.5, .5, 81), (2, 1, 79), (3, 1, 74)]), ((45, 52, 55, 60, 64, 60), [(0, 1, 76), (1, 1, 72), (2, 2, 72)]),
    ((41, 48, 57, 60, 64, 60), [(0, 1, 81), (1, .5, 79), (1.5, .5, 77), (2, 1, 76), (3, 1, 77)]), ((43, 50, 53, 59, 62, 59), [(0, 1.5, 79), (1.5, .5, 77), (2, 1, 74), (3, 1, 71)]),
    ((36, 43, 52, 55, 59, 64), [(0, 4, 72)])]):
    for i, p in enumerate(left): n.append((bar * 4 + i * .5, 4 - i * .5, p, 58 if i else 70))
    for k, (s, d, p) in enumerate(tune): n.append((bar * 4 + s, d, p, 88 if k == 0 else 78))
save('regular', 88, n)

# Bright: 132 bpm in A minor, Am F C G, stabs between the beats, like the 90s never left
n = []
for bar in range(8):
    low, chord = [(45, (64, 69, 72)), (41, (65, 69, 72)), (48, (64, 67, 72)), (43, (62, 67, 71))][bar % 4]
    for s in (0, .75, 1.5, 2.25, 3, 3.5): n += [(bar * 4 + s, .28, p, 112 if s in (0, 1.5, 3) else 92) for p in chord]
    for s in (.5, 1.5, 2.5, 3.5): n.append((bar * 4 + s, .3, low, 104))
    if bar >= 4:
        for s, p in zip((0, .5, .75, 1.5, 2, 2.5, 3.25), [(88, 84, 81, 84, 88, 91, 88), (89, 84, 81, 84, 89, 91, 89), (88, 84, 79, 84, 88, 91, 88), (86, 83, 79, 83, 86, 88, 86)][bar - 4]): n.append((bar * 4 + s, .24, p, 104))
n += [(32, 1, p, 112) for p in (45, 57, 64, 69, 72, 81)]
save('bright', 132, n)

# Digital bell: 100 bpm in D, Gmaj7 A F#m7 Bm7, for 2 a.m.
n = []
for bar in range(6):
    low, chord, tune = [(43, (59, 62, 66), [(0, 1, 78), (1, .5, 81), (1.5, 1.5, 86), (3.5, .5, 85)]), (45, (57, 61, 64), [(0, 1, 85), (1, .5, 81), (1.5, 1.5, 76), (3.5, .5, 78)]),
                        (42, (57, 61, 64), [(0, 1, 81), (1, .5, 78), (1.5, 1.5, 73), (3.5, .5, 76)]), (47, (57, 62, 66), [(0, 1, 78), (1, .5, 74), (1.5, 2, 74)]),
                        (43, (59, 62, 66), [(0, .5, 78), (.5, .5, 81), (1, .5, 86), (1.5, 1, 90), (2.5, 1, 88)]), (50, (57, 61, 66), [(0, 3, 86)])][bar]
    n.append((bar * 4, 3.6, low, 82)); n += [(bar * 4 + s, 1.3, p, 70) for s in (0, 1.5) for p in chord]; n += [(bar * 4 + 3, .8, p, 62) for p in chord]
    n += [(bar * 4 + s, d, p, 100 if s == 0 else 90) for s, d, p in tune]
save('digital-bell', 100, n)

# Endings: one bar of stabs, played with each ending to hear the gaps
n = []
for s, d in ((0, .4), (.75, .2), (1.5, .4), (2.25, .2), (3, .3)): n += [(s, d, p, 108) for p in (44, 60, 63, 67, 72)]
save('endings', 120, n)
