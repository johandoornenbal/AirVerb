# AirVerb Studio

A studio interface for **Airwindows kRockstar2 (default), kRockstar, kCyberCity,
VerbThic, kWoodRoom, MV2, VerbSevens, kStation, kGuitarHall2, kCathedral5,
kBeyond, kPlate140, kPlate240, Echojam, ClearCoat and WoodenChest**, following
[AirEq](https://github.com/johandoornenbal/AirEq) and
[AirComp](https://github.com/johandoornenbal/AirComp): cream, charcoal and brass,
analogue output meters, linked trims and learned LUFS compensation.

Native **VST3 for Apple Silicon Macs, M2 and later**, macOS 11+. Original DSP by
Chris Johnson / Airwindows. All seventeen native algorithms retain their audio calculations,
including the reverb feedback, room tone, downsampling, distance and dry/wet mixing.

![kRockstar2 editor](docs/ui-krockstar2.png)

[kRockstar editor](docs/ui-krockstar.png) · [kCyberCity editor](docs/ui-kcybercity.png) ·
[VerbThic](docs/ui-verbthic.png) · [kWoodRoom](docs/ui-kwoodroom.png) ·
[MV2](docs/ui-mv2.png) · [VerbSevens](docs/ui-verbsevens.png) · [kStation](docs/ui-kstation.png) ·
[kGuitarHall2](docs/ui-kguitarhall2.png) · [kCathedral5](docs/ui-kcathedral5.png) ·
[kBeyond](docs/ui-kbeyond.png) · [kPlate140](docs/ui-kplate140.png) · [kPlate240](docs/ui-kplate240.png)

[Echojam](docs/ui-echojam.png) · [ClearCoat](docs/ui-clearcoat.png) · [Srsly3 stage](docs/ui-echojam.png)

## Controls

| Algorithm | Controls, left to right | Native defaults |
| --- | --- | --- |
| kRockstar2 | Regen, Position, DownRez, Distance, Dry/Wet | 50%, 75%, 100%, 25%, 50% |
| kRockstar | Regen, Position, DownRez, Dry/Wet | 50%, 100%, 100%, 50% |
| kCyberCity | Regen, Position, Dry/Wet | 50%, 100%, 50% |
| VerbThic | Replace, Derez, Filter, Wider, Dry/Wet | 50%, 100%, 100%, 0%, 100% |
| kWoodRoom | Regen, Derez, Filter, Early RF, Position, Dry/Wet | 50%, 50%, 25%, 50%, 75%, 50% |
| MV2 | Depth, Bright, Regen, Output, Dry/Wet | 50%, 50%, 50%, 100%, 100% |
| VerbSevens | Feedback | 0% |
| kStation | Regen, Derez, Filter, Early RF, Position, Dry/Wet | 50%, 50%, 50%, 50%, 90%, 50% |
| kGuitarHall2 | Regen, Derez, Filter, Early RF, Position, Dry/Wet | All 50% |
| kCathedral5 | Regen, Derez, Filter, Early RF, Position, Dry/Wet | Filter 24%; others 50% |
| kBeyond | Regen, Derez, Filter, Early RF, Pre-delay, Dry/Wet | 50%, 100%, 50%, 50%, 0%, 50% |
| kPlate140 | Input, Regen, DeRez, Pre-delay, Wetness | 100%, 50%, 100%, 0%, 25% |
| kPlate240 | Input, Regen, DeRez, Pre-delay, Wetness | 100%, 50%, 100%, 0%, 25% |
| Echojam | Select, Regen, Speed, Dry/Wet | All 50% |
| ClearCoat | Select, Dry/Wet | 50%, 100% |
| WoodenChest | Model, Resonance, Depth | 0, 50%, 50% |
| Srsly3 | Center, Space, Level, Q, Nonlin, Dry/Wet | 50%, 50%, 100%, 50%, 50%, 100% |

WoodenChest Model has 17 discrete steps numbered 0–16. LUFS matching and Original A/B work with WoodenChest, including when Srsly3 is enabled.

Echojam and ClearCoat retain the original continuous Select mapping to 17
patterns (0–16), displayed on the normalized percentage scale. Echojam Speed is
its native normalized control, without added tempo sync or time conversion.
ClearCoat defaults to fully wet. The original feedback, tails and dry/wet laws
are unchanged. Each model has independent trims, linking, LUFS matching and A/B.
The two new ports can be regenerated with `scripts/port-echojam.py` and
`scripts/port-clearcoat.py`.

Srsly3 is a separate optional second stage after **every** reverb choice; it is
not in the reverb menu. **Reverb defaults ON; Srsly3 defaults OFF**, so new
instances have no added widening. Each stage has its own automatable on/off
switch and a 10 ms wrapper crossfade; the Airwindows DSP is unchanged. Srsly3's
six native controls are shared across reverb choices and saved with the session.
Reset Srsly3 resets only those six controls; Reset to Default affects only the
selected reverb and its trims. `scripts/port-srsly3.py` reproduces its adapter.

The chain is **Input trim → Reverb → Srsly3 → Output trim → LUFS matching →
Original/Processed comparison**. Disabled stages pass audio through. Both engines
continue running behind their stage switches and Original A/B. LUFS learning
measures the complete enabled chain, and compensation follows both stages.
Relearn matching after changing either stage's controls or switches. Learned
matches remain per reverb model; Srsly3's stage settings are shared. Srsly3 Level
is the original native control, separate from wrapper Output trim.

VerbSevens Feedback returns a percentage of each channel’s reverb output to its
input on the next sample. At the default of 0% you hear the original fixed
VerbSevens. The return is bounded to full scale before applying the percentage.
LUFS matching measures the resulting signal with feedback active, so relearn the
match after adjusting Feedback. MV2 Output is its original gain, independent of
the wrapper Output trim.

The plates retain their original Input pad and Wetness law. Native Input is
independent of wrapper Input trim. Wetness at 0% is dry, 50% is full dry plus
full wet, and 100% is wet only; its default is 25%. Pre-delay remains normalized,
not a millisecond readout.

Position, Distance, Pre-delay and Early RF expand the original abbreviated labels. All native
parameters retain their 0–1 mappings, displayed as percentages. Regen is not a
seconds readout and DownRez is not a Hz readout. Double-click a knob to reset it,
or type a percentage below it. Dry/Wet at 100% suits a send/return effect.

Each algorithm has an independent automatable bank, input/output trims,
Link Input / Output, learned match, Match ON/OFF and Original/Processed setting.
The DAW session saves these plus the selected algorithm and UI size.
Choose Small (75%), Medium (100%) or Large (125%). Reset to Default restores
only the selected model's native controls, trims and link; Reset Match clears
only its learned compensation. Existing reverb history is reset on entering an
algorithm or preparing playback; switch at a quiet point to avoid abrupt tail changes.

## Trims and meters

Input and Output trims are wrapper gains from −24 to +24 dB. They default to
0 dB and use short ramps. Optional linking preserves the sum of trim gains in dB
during editor gestures, with balanced host automation gestures. It does not
change native reverb parameters. Double-click trims for unity.

The meters show final left/right sample peaks in dBFS, after reverb, output trim,
LUFS matching and A/B. They have a damped needle with an approximately 120 ms
response and return to rest when audio stops. These are output meters, appropriate
for the reverb signal. They are not gain-reduction meters or calibrated VU meters.
No limiter or extra gain normalization is added.

## LUFS comparison and compensation

1. Play a representative section, allowing the reverb to settle.
2. Click **Learn Match**, then **Finish Learning** after at least three seconds
   of accepted audio. Learning completes automatically at fifteen accepted seconds.
3. **Match ON** applies the learned fixed compensation; **Match OFF** disables it.
4. Compare **Listen: Original** with **Listen: Processed** using the short crossfade.

The applied adjustment is displayed in dB, with measured input and processed LUFS
underneath. Analysis uses stereo BS.1770 K-weighting, 400 ms windows, 100 ms
steps and integrated absolute/relative gating. Silent input does not count toward
learning. Compensation is bounded to ±24 dB; the UI reports when limited. Failed,
silent or canceled learning preserves the last successful match.

Analysis compares original input before wrapper Input trim with the native output
after Output trim, before compensation and A/B. Compensation is applied once to
the processed path, with a short ramp. Relearning measures uncompensated output.
The adjustment remains fixed until you learn again; it is not automatic gain riding.
Relearn after changing controls, trims or source material. For a send, learn with
representative audio reaching that send; a wet return and the dry source have
different envelopes, so judge the resulting balance by ear.

Original A/B returns untouched input and keeps the reverb running internally, so
returning to Processed retains its current tail. Host bypass returns untouched
input and suspends native processing and learning. No algorithm reports a
fixed latency. Native room-tone generation and regeneration have no fixed silence
cutoff, so the VST3 reports an unlimited tail; choose the desired tail duration
when exporting offline. Delay-buffer history is not serialized in sessions.

## Settings A/B and blind comparison

Set up a sound and learn its LUFS match if desired, then click **Save A**.
Repeat for **Save B**. Click **A** or **B** to switch between the snapshots.
Each snapshot includes the selected reverb model, the reverb and Srsly3
settings and enable switches, and each model's learned LUFS compensation and
Match ON/OFF state.
Saving to an occupied slot replaces that snapshot.

With both slots saved, **Blind Compare** randomly assigns A and B to buttons
**1** and **2** with equal odds for either assignment, then starts playback of
slot **1**. The assignment stays fixed while you switch between the two
numbered buttons. Only **1**, **2**, and **Reveal** are visible. **Reveal**
restores the interface, highlights the active A/B slot, and keeps it playing.
Each new blind session draws a fresh assignment.

The DAW project saves both snapshots. Projects reopen in the normal view.

## Existing sessions

All 128 parameter IDs and indices from the thirteen-model release are unchanged.
Two-, three-, eight- and thirteen-model sessions retain their controls and learned matches;
missing banks start at native defaults with no learned match. The model selector
now has sixteen choices, so automation of
that selector may need updating for the expanded range.

## One-command Mac build and install

Install Xcode Command Line Tools and CMake 3.22+, then run from a native Apple
Silicon terminal:

```sh
git clone https://github.com/johandoornenbal/AirVerb.git
cd AirVerb
bash scripts/build-sign-install-mac.sh
```

The script configures arm64 Release, builds the VST3, runs tests, stages and
ad-hoc signs the bundle, verifies it, then installs to:

```text
~/Library/Audio/Plug-Ins/VST3/AirVerb Studio.vst3
```

Close your DAW before installing; reopen or rescan afterwards. The existing installation is preserved until signing and verification succeed,
then backed up during replacement with rollback if replacement fails.
`AIRVERB_BUILD_DIR` and `AIRVERB_INSTALL_DIR` override the directories. Extra CMake
configure arguments can follow the script command, for example
`-DJUCE_PATH=/path/to/JUCE`. JUCE 8.0.12 is fetched at a pinned commit by default.

To install an already-built bundle:

```sh
bash scripts/build-sign-install-mac.sh --install-only '/path/to/AirVerb Studio.vst3'
```

GitHub Actions uses the same arm64 build/test/sign pattern and archives
`AirVerb-Studio-macOS-arm64.zip`. Ad-hoc signing is local signing, not Apple
notarization. Mac playback and native signing need validation on the target Mac.

## Development checks

Standalone DSP and loudness checks:

```sh
cmake -S . -B build-dsp -DAIRVERB_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-dsp --parallel 3
ctest --test-dir build-dsp --output-on-failure
```

For the prepared managed Linux environment, source `scripts/cloud-env.sh` and
configure with `-DJUCE_PATH=/workspace/deps/JUCE`. `scripts/setup-cloud.sh` sets up
the rootless Debian tools and development dependencies if needed. Linux builds
are for development; release support targets Apple Silicon Macs.

The seventeen native reference suites compare float/double output exactly against the
untouched upstream VST2 sources with matched seeds: 96 scenarios per existing algorithm
and 160 each for Echojam, ClearCoat and WoodenChest (including all 17 selector patterns),
44.1–192 kHz, silence, parameter extremes and automation, variable blocks,
reverb tails and reset. Loudness tests compare with independent libebur128.
Plugin checks cover exact routing, defaults, trims/link gestures, bypass, metering,
all three editor sizes, typed/reset controls and session recall. LUFS integration
checks cover learning, fixed compensation placement, relearning, per-model isolation,
Original A/B, reset, cancellation, silent input and automatic completion.

Linux Release VST3 compilation and all twenty test suites passed, including
1,824 exact upstream comparisons (maximum absolute error 0). Two-stage checks
cover both precisions, every reverb followed by Srsly3, independent stage switches,
legacy state defaults and LUFS measurement/compensation after the complete chain.
Native macOS signing and DAW playback were not run in this Linux workspace.
All sixteen reverb editors with the separate Srsly3 panel rendered at all three sizes. The installer passed shell syntax and
simulated success, signing failure and replacement-failure rollback checks.

## Licensing

Airwindows DSP and wrapper/UI: MIT. JUCE is separately licensed under AGPLv3 or
commercial terms; this wrapper license does not relicense JUCE. See
[THIRD_PARTY.md](THIRD_PARTY.md) for source pins and attribution.
