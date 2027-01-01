"""Loads an installed Klavish like a music app would, plays a note and checks that it sounds: python installed.py <path to Klavish.vst3 or .component>"""
import sys, time
import numpy as np
from mido import Message
from pedalboard import load_plugin
plugin = load_plugin(sys.argv[1])
for attempt in range(30):      # the recordings load in the background
    peak = float(np.abs(plugin([Message("note_on", note=60, velocity=100), Message("note_off", note=60, time=.5)], duration=1, sample_rate=48000)).max())
    if peak > .01: break
    time.sleep(1)
print(f"{plugin.name} {plugin.version}: peak {peak:.3f} after {attempt} tries"); sys.exit(peak <= .01)
