# Klavish

> piano that shuts up when you tell it to

A dry piano plugin whose notes can stop the moment you let go, made for Vocaloid-style music and J-pop. *Klavish* is read *klaviš*, Latvian slang for "piano".

![The Klavish window, moving with the music](docs/window.gif)

- **Four pianos:** Grand, Regular, Bright and Digital bell. Click a name to switch.
- **Three endings:** choose how every note stops.
- **Dry on purpose:** there is no reverb inside. Want some? Add your own after it.
- **Three knobs:** Release, Bright and Volume. Double-click one to reset it.
- **It's watching you:** the eye follows what you play.

**Listen:** [Grand, Tight](docs/audio/grand-tight.mp3) · [Grand, Soft](docs/audio/grand-soft.mp3) · [Bright](docs/audio/bright.mp3) · [Digital bell](docs/audio/digital-bell.mp3)

| Piano | What it is |
|---|---|
| **Grand** | A clean Yamaha C5 |
| **Regular** | A Steinway B, for when you just want a piano |
| **Bright** | The Yamaha, sharp enough for a busy mix |
| **Digital bell** | The Yamaha with 90s glass on top |

| Ending | What it does |
|---|---|
| **Natural** | Notes fade like on a real piano. Release sets how long. |
| **Tight** | Notes stop with your finger, like in a sampler |
| **Soft** | They stop too, a bit gentler |

## Install

| | Mac | Windows | Linux |
|---|---|---|---|
| Download | [Klavish-Mac.pkg](../../releases/latest/download/Klavish-Mac.pkg) | [Klavish-Windows.exe](../../releases/latest/download/Klavish-Windows.exe) | [Klavish-Linux.tar.gz](../../releases/latest/download/Klavish-Linux.tar.gz) |
| Format | Audio Unit and VST®3 | VST®3 | VST®3 |
| Works in | Music apps that load either format, such as Logic Pro, Ableton Live, Cubase and Bitwig Studio | 64-bit music apps that load VST3, such as Cubase, Ableton Live and Reason | 64-bit music apps that load VST3, such as REAPER, Bitwig Studio and Ardour |
| Needs | macOS 11 or later, Apple silicon or Intel | 64-bit Windows 10 or 11 | A 64-bit Intel or AMD computer and glibc 2.35 or later, such as Ubuntu 22.04, Debian 12 or Fedora 36 |

<img src="docs/vst-compatible-logo.png" alt="VST Compatible" width="110">

The Mac and Windows installers are not signed, so your computer will warn you the first time.

- **Mac:** close your music app and open the `.pkg`. If macOS blocks it, go to System Settings > Privacy & Security and choose Open Anyway. In Logic, Klavish is then under AU Instruments > internetadraugi.
- **Windows:** close your music app and open the `.exe`. If Windows says it protected your PC, choose More info, then Run anyway.
- **Linux:** close your music app and unpack the download. In a terminal in that folder, run `./install.sh`. It puts Klavish in `~/.vst3` and needs no administrator rights. `./install.sh remove` takes it out again.

Updating? Just install the new version. It replaces the old one, also a copy in your own plugin folder, and your songs and settings stay. Klavish is listed under **internetadraugi** since 0.2.1; before that it was under Dāvis or Davis. You can check your download against `SHA256SUMS.txt` under [Releases](../../releases).

## New versions

When a newer Klavish is out, a small notice in the corner of its window says so, with a link to the Releases page. To check, Klavish asks GitHub for the newest version number, at most once a day and only when you open its window. It sends nothing about you or your music, and never downloads or installs anything. Click the name in the window to turn it off.

## What has been tested

Every release is built and tested on Mac, Windows and Linux [by GitHub](../../actions). That includes Klavish's own tests, Apple's `auval` for the Audio Unit, pluginval at its strictest level, and playing a note through the installed plugin. Each run also installs 0.2.0, updates it, checks that only the new version is left, and opens REAPER projects made with 0.2.0. Apart from REAPER, the music apps in the table are not part of these tests. If Klavish misbehaves in yours, please [open an issue](../../issues).

## Build

You need CMake 3.22 or newer, a C++20 compiler and an internet connection the first time, since JUCE is downloaded.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

The Mac installer is made by `installer/build-mac.sh`, the Windows one from `installer/windows.iss`, and the Linux download by `installer/build-linux.sh`. For the tests, configure with `-DBUILD_TESTS=ON`, build `Tests`, set `KLAVISH_SAMPLES` to the full path of `assets/samples`, and run it with a folder for its pictures of the window.

**New release:** raise the version in `CMakeLists.txt`, write what changed in `installer/release-notes.md` and push. Then run the Release workflow. It tests the installers and puts them in a draft under Releases. Nothing is public until a person publishes the draft.

## Where things are

| Folder | What is in it |
|---|---|
| `Source/` | `Samples`: loads the recordings. `Engine`: everything that makes sound. `Processor`: parameters and saving. `Editor`: the window |
| `assets/` | The recordings and the typeface |
| `installer/` | Mac, Windows and Linux installer files, and the release notes |
| `tests/` | The test programs |
| `tools/` | The script that packs the recordings |
| `sketches/` | The sound experiments that led here |
| `docs/` | Pictures and sound examples for this page |

## Licence

Klavish is free to use, change and share. Music you make with it is yours.

- **Code:** [GNU AGPL v3](LICENSE), the open licence of [JUCE](https://juce.com), which Klavish is built with. If you share a changed version, share its code too.
- **Recordings:** they keep their own terms, listed in [SOUNDS.md](SOUNDS.md). The Yamaha is the [Salamander Grand Piano V3](https://github.com/sfzinstruments/SalamanderGrandPiano) by Alexander Holm, [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), edited here. The Steinway is from the [Versilian Community Sample Library](https://github.com/sgossner/VCSL), CC0.
- **Typeface:** Dela Gothic One, under the [SIL Open Font License](assets/OFL.txt).
- **The VST Compatible logo** belongs to Steinberg.

VST is a registered trademark of Steinberg Media Technologies GmbH. Klavish is not affiliated with or endorsed by Apple, Steinberg, Microsoft, Yamaha, Steinway or the makers of Vocaloid and the music apps named here.
