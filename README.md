> 🎛️ Part of the [TizWildin Plugin Ecosystem](https://garebear99.github.io/TizWildinEntertainmentHUB/) — 19 free audio plugins with a live update dashboard.
>
> [FreeEQ8](https://github.com/GareBear99/FreeEQ8) · [XyloCore](https://github.com/GareBear99/XyloCore) · [Instrudio](https://github.com/GareBear99/Instrudio) · [Therum](https://github.com/GareBear99/Therum_JUCE-Plugin) · [BassMaid](https://github.com/GareBear99/BassMaid) · [SpaceMaid](https://github.com/GareBear99/SpaceMaid) · [GlueMaid](https://github.com/GareBear99/GlueMaid) · [MixMaid](https://github.com/GareBear99/MixMaid) · [MultiMaid](https://github.com/GareBear99/MultiMaid) · [MeterMaid](https://github.com/GareBear99/MeterMaid) · [ChainMaid](https://github.com/GareBear99/ChainMaid) · [PaintMask](https://github.com/GareBear99/PaintMask_Free-JUCE-Plugin) · [WURP](https://github.com/GareBear99/WURP_Toxic-Motion-Engine_JUCE) · [AETHER](https://github.com/GareBear99/AETHER_Choir-Atmosphere-Designer) · [WhisperGate](https://github.com/GareBear99/WhisperGate_Free-JUCE-Plugin) · [RiftWave](https://github.com/GareBear99/RiftWaveSuite_RiftSynth_WaveForm_Lite) · [FreeSampler](https://github.com/GareBear99/FreeSampler_v0.3) · [VF-PlexLab](https://github.com/GareBear99/VF-PlexLab) · [PAP-Forge-Audio](https://github.com/GareBear99/PAP-Forge-Audio)
>
> 🎁 [Free Packs & Samples](#tizwildin-free-sample-packs) — jump to free packs & samples
>
> 🎵 [Awesome Audio](https://github.com/GareBear99/awesome-audio-plugins-dev) — (FREE) Awesome Audio Dev List

# GlueMaid

GlueMaid is a stereo-linked, program-dependent bus glue compressor from
TizWildin Entertainment's Maid Audio suite. One macro control — Glue —
moves threshold, ratio and knee together while the detector reads the
program's crest factor and sets attack and release from the material
itself, so a mix bus, drum bus or instrument bus sits together tighter,
smoother and more cohesive without a page of compressor controls.

![GlueMaid editor](assets/editor.png)

The editor is a clean white marble panel with balanced gold gloss trim
and knob bezels, a boxed MAID wordmark and a cyber-angle toggle box. It
opens at 960x625 and resizes from 800x521 to 1440x938. Metering reaches
the editor through a triple-buffered atomic snapshot plus an SPSC
gain-reduction queue, so the audio thread never locks or waits on the UI.

Design, DSP mathematics, literature and measurements:
[docs/PAPER.md](docs/PAPER.md) · [docs/MEASUREMENTS.md](docs/MEASUREMENTS.md)

## Controls

| Control | Range | Default | What it does |
|---|---|---|---|
| Glue | 0–100 % | 40 % | Macro: threshold −8 → −30 dB (plus up to −4 dB more on sustained material), ratio 1.4:1 → 4:1, knee 4 → 8 dB |
| Punch | on/off | on | Slower attack so transients pass, detector high-pass raised 30 Hz to protect low end |
| Soft | on/off | off | Wider knee (10–16 dB), ratio × 0.75, slower timing — gentler, vintage-leaning |
| SC HP | 20–250 Hz | 90 Hz | Sidechain high-pass: bass weight does not pump the detector |
| Mix | 0–100 % | 100 % | Parallel dry/wet blend (New York style glue when pulled back) |
| Output | −24…+24 dB | 0 dB | Output trim |
| Clip | on/off | on | Zero-latency ADAA tanh ceiling at 0 dBFS, unity gain on quiet material. The plugin reports and measures 0 samples of latency |
| Bypass | on/off | off | True bypass (host bypass parameter) |

Automatic makeup gain adds up to +6 dB from Glue amount plus a quarter of
the average gain reduction. Gain reduction is stereo-linked (one detector,
one gain for both channels), so the stereo image cannot shift. Mono tracks
are supported as mono-in/mono-out.

## Factory presets

Init · Gentle Cohesion · Mix Bus Glue · Drum Bus Tight · Dark / Heavy Bus ·
Parallel Smash · Soft Vintage — selectable in the editor or from the host's
program list.

## Formats

VST3 and Standalone on macOS (universal arm64 + x86_64), Windows and Linux;
AU on macOS. macOS 11.0 or later.

## Install

Download the zip for your platform from the
[Releases](https://github.com/GareBear99/GlueMaid/releases) page, then:

- **macOS VST3:** copy `GlueMaid.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
- **macOS AU:** copy `GlueMaid.component` to `~/Library/Audio/Plug-Ins/Components/`
- **Windows VST3:** copy `GlueMaid.vst3` to `C:\Program Files\Common Files\VST3\`
- **Linux VST3:** copy `GlueMaid.vst3` to `~/.vst3/`

Rescan plugins in your DAW. Note: macOS builds are not yet code-signed or
notarized, so Gatekeeper may require right-click → Open on first use.

## Build from source

JUCE 8.0.0 is pinned and fetched automatically; a local JUCE checkout can
be supplied instead with `-DJUCE_PATH=/path/to/JUCE`.

```sh
cmake -S GlueMaidJUCE -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target GlueMaid_VST3
```

Linux build dependencies: `libasound2-dev libx11-dev libxext-dev
libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev
libfreetype-dev libfontconfig1-dev`.

Measurement harness (renders the built VST3 through pedalboard and checks
every control, the static curve, timing, clip THD/aliasing and block-size
invariance):

```sh
python3 tools/measure_gluemaid.py build/GlueMaid_artefacts/Release/VST3/GlueMaid.vst3
```

## Position in the Maid Audio Lineup

GlueMaid is part of the Maid Audio suite, anchored by FreeEQ8:

- **FreeEQ8** — flagship 8-band parametric EQ (anchors the suite) · [https://github.com/GareBear99/FreeEQ8](https://github.com/GareBear99/FreeEQ8)
- **BassMaid** — low-end enhancement, sub reinforcement, tightening · [https://github.com/GareBear99/BassMaid](https://github.com/GareBear99/BassMaid)
- **SpaceMaid** — depth, width, ambience, spatial design · [https://github.com/GareBear99/SpaceMaid](https://github.com/GareBear99/SpaceMaid)
- **GlueMaid** — mix-bus glue and cohesion · [https://github.com/GareBear99/GlueMaid](https://github.com/GareBear99/GlueMaid) ← *you are here*
- **MixMaid** — real-time spectral balance and mix correction · [https://github.com/GareBear99/MixMaid](https://github.com/GareBear99/MixMaid)
- **MultiMaid** — focused multiband dynamics, non-overlapping with the rest · [https://github.com/GareBear99/MultiMaid](https://github.com/GareBear99/MultiMaid)
- **MeterMaid** — ITU-R BS.1770-4 / EBU R128 mastering + metering suite with an octagonal target radar · [https://github.com/GareBear99/MeterMaid](https://github.com/GareBear99/MeterMaid)
- **ChainMaid** — sidechain ducking, pumping, and trigger routing · [https://github.com/GareBear99/ChainMaid](https://github.com/GareBear99/ChainMaid)

Together, the Maid Audio suite is a complete, practical mixing + mastering toolkit:
FreeEQ8 shapes tone, BassMaid owns the low end, SpaceMaid places sources in space, GlueMaid bonds the bus, MixMaid corrects spectral balance, MultiMaid tames multiband dynamics, MeterMaid verifies the result against broadcast and streaming targets, and ChainMaid routes the dynamic interaction between tracks.

## Status

0.2.0-beta.1. The render path, DSP behaviour and editor are measured and
documented in [docs/PAPER.md](docs/PAPER.md); remaining release gates
(host verification in Live/Reaper/Logic, signing/notarization, and the
first green CI run for the macOS and Windows builds) are tracked in
[docs/RELEASE_GATES.md](docs/RELEASE_GATES.md). Packaged builds are not
yet code-signed or notarized, and pricing is still an open decision.

## Pricing

To be decided. GlueMaid's source is MIT-licensed (below); whether packaged
builds are free, paid, or part of a Maid Audio bundle is an open decision
and is not settled by this README.

## License

MIT — see [LICENSE](LICENSE). Copyright Gary Richard Doman /
TizWildin Entertainment.

## TizWildin FREE sample packs

| Pack | Description |
|------|-------------|
| [**TizWildin-Aurora**](https://github.com/GareBear99/TizWildin-Aurora) | 3-segment original synth melody pack with loops, stems, demo renders, and neon/cinematic phrasing |
| [**TizWildin-Obsidian**](https://github.com/GareBear99/TizWildin-Obsidian) | Dark cinematic sample pack with choir textures, menu loops, transitions, bass, atmosphere, drums, and electric-banjo extensions |
| [**TizWildin-Skyline**](https://github.com/GareBear99/TizWildin-Skyline) | 30 BPM-tagged synthwave and darkwave loops with generator snapshot and dark neon additions |
| [**TizWildin-Chroma**](https://github.com/GareBear99/TizWildin-Chroma) | Multi-segment game synthwave loop sample pack from TizWildin Entertainment |
| [**TizWildin-Chime**](https://github.com/GareBear99/TizWildin-Chime) | Multi-part 88 BPM chime collection spanning glass, void, halo, reed, and neon synthwave lanes |
| [**Free Violin Synth Sample Kit**](https://github.com/GareBear99/Free-Violin-Synth-Sample-Kit) | Physical-model violin sample kit rendered from the Instrudio violin instrument |
| [**Free Dark Piano Sound Kit**](https://github.com/GareBear99/Free-Dark-Piano-Sound-Kit) | 88 piano notes + dark/cinematic loops and MIDI |
| [**Free 808 Producer Kit**](https://github.com/GareBear99/Free-808-Producer-Kit) | 94 hand-crafted 808 bass samples tuned to every chromatic key |
| [**Free Riser Producer Kit**](https://github.com/GareBear99/Free-Riser-Producer-Kit) | 115+ risers and 63 downlifters - noise, synth, drum, FX, cinematic |
| [**Phonk Producer Toolkit**](https://github.com/GareBear99/Phonk_Producer_Toolkit) | Drift phonk starter kit - 808s, cowbells, drums, MIDI, templates |
| [**Free Future Bass Producer Kit**](https://github.com/GareBear99/Free-Future-Bass-Producer-Kit) | Loops, fills, drums, bass, synths, pads, and FX |

### Related audio projects
- [**VF-PlexLab**](https://github.com/GareBear99/VF-PlexLab) - VocalForge PersonaPlex Lab starter repo for a JUCE plugin + local backend + HTML tester around NVIDIA PersonaPlex.
- [**PAP-Forge-Audio**](https://github.com/GareBear99/PAP-Forge-Audio) - Procedural Autonomous Plugins runtime for generating, branching, validating, and restoring plugin projects from natural-language sound intent.
