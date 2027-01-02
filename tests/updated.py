"""Checks an update. Before it: updated.py save <plugin> <file>. After it: updated.py check <plugin> <file> <version>.
Saves the settings with the old version, loads them in the new one, and reads the maker's name and the version that music apps see."""
import sys
from pedalboard import load_plugin
what, path, file = sys.argv[1:4]; p = load_plugin(path); values = lambda: {k: str(getattr(p, k)) for k in p.parameters}
if what == "save":
    for name, x in dict(sound=2 / 3, note_ending=1, release=.4, brightness=.65, volume=.55).items(): p.parameters[next(k for k in p.parameters if k.startswith(name))].raw_value = x
    open(file, "wb").write(p.raw_state); open(file + ".txt", "w").write(repr(values())); print("saved with", p.version, p.manufacturer_name, p.identifier, values()); sys.exit()
before = values(); p.raw_state = open(file, "rb").read(); after = values(); print(p.version, p.manufacturer_name, p.identifier, after)
bad = [m for ok, m in ((after == eval(open(file + ".txt").read()), "the settings changed"), (after != before, "nothing was loaded"), (p.version == sys.argv[4], "wrong version"), (p.manufacturer_name == "internetadraugi", "wrong maker")) if not ok]
print("FAIL " + ", ".join(bad) if bad else "ok: the old settings load in the new version, and the maker is internetadraugi"); sys.exit(bool(bad))
