# Klavish

A dry piano plugin whose notes can stop the moment you let go, made for Vocaloid-style music, J-pop and eurodance. *Klavish* is read *klaviš*, Latvian slang for piano.

![The Klavish window](assets/window.png)

**[Download for Mac, Windows and Linux](https://github.com/graavis/klavish/releases/latest)**

- **Four pianos:** Grand (Yamaha C5), Regular (Steinway B), Bright, Digital bell
- **Three note endings:** Natural (with a Release knob), Tight (28 ms) and Soft (85 ms)
- **Dry on purpose:** no reverb inside, add your own
- **Update notice:** asks GitHub for the newest version at most once a day, only when its window opens. Click the name in the window to turn it off.

## Build
CMake 3.22 or newer and a C++20 compiler. JUCE is downloaded the first time.

    cmake -S . -B build -DBUILD_TESTS=ON
    cmake --build build
    KLAVISH_SAMPLES=$PWD/assets/samples <the Tests program in build> test-out

`installer/build-mac.sh`, `installer/build-linux.sh` and `installer/windows.iss` make the installers. The `Release` workflow on GitHub runs all three, tests the installed plugins and puts the result up as a draft release.

The plugin looks for `yamaha.piano` and `steinway.piano` in `KLAVISH_SAMPLES`, in a shared `Klavish` folder (on a Mac `/Library/Application Support/Klavish`) and in its own `Resources` folder.

| Folder | What |
|---|---|
| `Source` | The plugin |
| `assets/samples` | The recordings, made by `tools/pack.py` |
| `tests` | Tests, and `Tests render in.mid out.wav <piano 0-3> <ending 0-2>` |
| `sketches` | The sound previews that led here, with the scripts that made them |

Code: AGPL-3.0. Recordings: see [SOUNDS.md](SOUNDS.md).
