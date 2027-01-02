# Klavish

> a piano that shuts up when you tell it to

![The Klavish window, moving with the music](docs/window.gif)

Most piano plugins want to be a concert hall. Klavish wants to be **short**. You let go of the key, the note is gone, and the silence lands right on the beat. That's the piano in half of all Vocaloid songs, and it's the whole reason this thing exists.

The name is *klaviš*, Latvian slang for a piano. The eye is there because a piano with an eye is better than a piano without one. It follows what you play. You get used to it.

**[Get it for Mac, Windows or Linux](#install)**. It's free.

## Hear it

Press a picture to see and hear that piano play. Each one got its own little tune. If GitHub gets shy and only shows *View raw*, press that and you get the file.

| | |
|:---:|:---:|
| [![Grand](docs/grand.png)](docs/video/grand.mp4) | [![Regular](docs/regular.png)](docs/video/regular.mp4) |
| **Grand**<br>A clean Yamaha C5. Here it's sprinting at 175 bpm with Tight on, which is what it was born for.<br>[video](docs/video/grand.mp4) · [mp3](docs/audio/grand.mp3) | **Regular**<br>A Steinway B, for when you just want a piano. Takes its time. Has feelings.<br>[video](docs/video/regular.mp4) · [mp3](docs/audio/regular.mp3) |
| [![Bright](docs/bright.png)](docs/video/bright.mp4) | [![Digital bell](docs/digital-bell.png)](docs/video/digital-bell.mp4) |
| **Bright**<br>The Yamaha with its elbows out. Cuts through a busy mix and doesn't say sorry.<br>[video](docs/video/bright.mp4) · [mp3](docs/audio/bright.mp3) | **Digital bell**<br>The Yamaha with 90s glass on top. Smells faintly of a minidisc.<br>[video](docs/video/digital-bell.mp4) · [mp3](docs/audio/digital-bell.mp3) |

Everything you hear is Klavish alone. No reverb, no effects, only the volume matched.

## The whole point: how a note stops

![The same riff with the Natural, Tight and Soft endings. Natural rings on between the notes, Tight stops almost at once, Soft fades a little slower](docs/endings.png)

Hear all three in a row: [the same riff with Natural, then Tight, then Soft](docs/audio/three-endings.mp3).

| Ending | What it does |
|---|---|
| **Natural** | Fades like on a real piano. The Release knob sets how long. |
| **Tight** | Gone when your finger is, like in a sampler. |
| **Soft** | Also gone, but it closes the door quietly. |

There are three knobs: **Release**, **Bright** and **Volume**. Double-click one to reset it. That's the manual.

**Where's the reverb?** There isn't one. This is a dry plugin. You want reverb, you put a reverb after it. You're an adult with a plugin folder.

## Who is responsible for this

Dāvis, who knows nothing about coding and barely anything about vibe-coding. Dāvis could not tell you what a pointer is, and at this point is afraid to ask. Claude, an AI, typed the code.

So is it slop? We tried very hard for it not to be. Genuine thought was attempted, in places even achieved. Dāvis's half of the job was listening to take after take and saying no:

| What died | Cause of death |
|---|---|
| [A stop in 3 milliseconds](sketches/preview-2/2-sampler-stop.mp3) | Technically perfect. Sounded like the plugin was broken. Tight takes 28 now, and that's on purpose. |
| [The haunted Steinway](sketches/preview-4/sound-3-steinway-clean.flac) | Lovely piano, with a little *tick* at the start of every note. It was the hammer. The hammer has been spoken to. |
| [A nice roomy stop](sketches/preview-4/stop-B4-more-room.flac) | Reverb wearing a fake moustache. |
| [The wide rave piano](sketches/preview-7/3-europop-wide-rave.flac) | Just awful. Go on, listen. |

The tidy, sensible window designs died too. The one that won was the one with all the nonsense in it.

What we didn't joke about is the testing. Every release gets installed, poked, played and updated by machines on all three systems [before it goes out](#what-has-been-tested).

## Install

| | Mac | Windows | Linux |
|---|---|---|---|
| Download | [Klavish-Mac.pkg](../../releases/latest/download/Klavish-Mac.pkg) | [Klavish-Windows.exe](../../releases/latest/download/Klavish-Windows.exe) | [Klavish-Linux.tar.gz](../../releases/latest/download/Klavish-Linux.tar.gz) |
| Format | Audio Unit and VST®3 | VST®3 | VST®3 |
| Works in | Music apps that load either format, such as Logic Pro, Ableton Live, Cubase and Bitwig Studio | 64-bit music apps that load VST3, such as Cubase, Ableton Live and Reason | 64-bit music apps that load VST3, such as REAPER, Bitwig Studio and Ardour |
| Needs | macOS 11 or later, Apple silicon or Intel | 64-bit Windows 10 or 11 | A 64-bit Intel or AMD computer and glibc 2.35 or later, such as Ubuntu 22.04, Debian 12 or Fedora 36 |

<img src="docs/vst-compatible-logo.png" alt="VST Compatible" width="110">

The Mac and Windows installers are not signed, because signing costs money and Klavish doesn't. Your computer will be dramatic about it the first time.

- **Mac:** close your music app and open the `.pkg`. If macOS blocks it, go to System Settings > Privacy & Security and choose Open Anyway. In Logic, Klavish is then under AU Instruments > internetadraugi.
- **Windows:** close your music app and open the `.exe`. If Windows says it protected your PC, choose More info, then Run anyway.
- **Linux:** close your music app and unpack the download. In a terminal in that folder, run `./install.sh`. It puts Klavish in `~/.vst3` and needs no administrator rights. `./install.sh remove` takes it out again.

Updating? Just install the new version. It replaces the old one, also a copy in your own plugin folder, and your songs and settings stay. Klavish is listed under **internetadraugi** since 0.2.1; before that it was under Dāvis or Davis. You can check your download against `SHA256SUMS.txt` under [Releases](../../releases).

## New versions

When a newer Klavish is out, a small notice in the corner of its window says so, with a link to the Releases page. To check, Klavish asks GitHub for the newest version number, at most once a day and only when you open its window. It sends nothing about you or your music, and never downloads or installs anything by itself. Click the name in the window to turn it off.

## What has been tested

Every release is built and tested on Mac, Windows and Linux [by GitHub](../../actions). That includes Klavish's own tests, Apple's `auval` for the Audio Unit, pluginval at its strictest level, and playing a note through the installed plugin. Each run also installs 0.2.0, updates it, checks that only the new version is left, and opens REAPER projects made with 0.2.0. Apart from REAPER, the music apps in the table are not part of these tests. If Klavish misbehaves in yours, please [open an issue](../../issues). "It makes a weird noise" is a fine bug report. It's how this plugin was made.

## Build

For the people who do know what a pointer is. You need CMake 3.22 or newer, a C++20 compiler and an internet connection the first time, since JUCE is downloaded.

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
| `sketches/` | The sound experiments that led here, survivors and casualties |
| `docs/` | Pictures, videos and tunes for this page |

## Licence

Klavish is free to use, change and share. Music you make with it is yours.

- **Code:** [GNU AGPL v3](LICENSE), the open licence of [JUCE](https://juce.com), which Klavish is built with. If you share a changed version, share its code too.
- **Recordings:** they keep their own terms, listed in [SOUNDS.md](SOUNDS.md). The Yamaha is the [Salamander Grand Piano V3](https://github.com/sfzinstruments/SalamanderGrandPiano) by Alexander Holm, [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), edited here. The Steinway is from the [Versilian Community Sample Library](https://github.com/sgossner/VCSL), CC0.
- **Typeface:** Dela Gothic One, under the [SIL Open Font License](assets/OFL.txt).
- **The VST Compatible logo** belongs to Steinberg.

VST is a registered trademark of Steinberg Media Technologies GmbH. Klavish is not affiliated with or endorsed by Apple, Steinberg, Microsoft, Yamaha, Steinway or the makers of Vocaloid and the music apps named here.
