# M-1010 Music Workstation (v1.0)

A Korg M1-style workstation as a **VST3 instrument and standalone Windows app** (JUCE / C++), built the same way as JNO-600, DR-1010, ESQ-1010 and CA-2020.

## What is in it

| Area | M-1010 |
|---|---|
| Synthesis | M1-style AI path: multisound oscillator(s) -> VDF (non-resonant 12 dB low-pass + 9-stage EG) -> VDA (6-stage EG), pitch EG, vibrato MG, VDF MG |
| Oscillator modes | SINGLE (1 osc), DOUBLE (2 osc, interval/detune), DRUMS (drum kit) |
| Multisounds | 67 synthesised multisounds named after the M1 set (pianos, EPs, organs, strings, brass, winds, choirs, bells, mallets, basses, synth waves, Lore, hits) plus 24 drum sounds |
| Polyphony | 16 oscillators like the original (DOUBLE = 8 notes); 32 or 64 under GLOBAL |
| Effects | 2 multi-effects, serial or parallel, 30 M1 effect types (halls, rooms, plates, early reflections, delays, chorus, ensemble, flanger, exciter, enhancer, distortion, overdrive, phaser, rotary) |
| Modes | COMBI / EDIT COMB / PROG / EDIT PROG / SEQ / GLOBAL, INT and CARD banks |
| Memory | 100 programs + 100 combinations in INT, another 100 + 100 in CARD, 4 drum kits x 30 slots |
| Combinations | 8 timbres: program, level, pan, transpose, detune, key window, velocity window, MIDI channel; SINGLE / LAYER / SPLIT / VEL-SW / MULTI |
| Sequencer | 8-track loop sequencer, record with quantise, internal or host tempo, mute, track channels, MIDI-file import/export |
| Data | Import M1 SysEx (.syx, zip of .syx, hex text); export program, combination, all programs, all combinations, all data; built-in library |
| Factory sounds | 50 programs and 20 combinations in the style of the M1 bank (original sounds, not copies) |

## Build (GitHub, same as before)

1. Create a new **private** repository, for example `M-1010`.
2. Unzip the package and drag **everything inside** into GitHub's upload page, then commit.
   Check that `.github/workflows/build.yml` arrived. If it didn't, create it with **Add file -> Create new file** and paste the content.
3. **Actions** -> "Build M-1010 v1.0" runs by itself (about 15-25 minutes).
4. Download the artifact **M-1010-Windows**. It contains `M-1010-1.0.0-Windows-Setup.exe`.
5. Optional release: create a tag `v1.0.0` (Releases -> Draft a new release -> choose a tag -> type `v1.0.0` -> Create new tag -> Publish). The installer is attached automatically.

If the build stops, send the lines containing `error C`.

## Playing and programming

- **PROG / COMBI**: pick sounds with the number keys (two digits), UP/DOWN, the VALUE slider, or double-click the name in the display for a list. The second display line is the M1-style quick edit: O octave, F cutoff, E filter EG, A attack, R release, V vibrato, 1/2 effect balance.
- **EDIT PROG / EDIT COMB / SEQ / GLOBAL**: number keys jump to pages (1 = page 1 ... 0 = page 10), PAGE +/- step through them, cursor keys A-H choose a parameter, VALUE, UP/DOWN, dragging or the mouse wheel in the display change it. The amber line above the display shows the full parameter name and value.
- **INT / CARD** switches the bank for the current mode.
- **Joystick**: left/right = pitch bend, up = vibrato (also mod wheel CC1), down = VDF sweep (CC2).
- **SEQ**: START/STOP and REC. Set the record track, quantise, loop length and track MIDI channels under SEQ. With the "Multi Song" combination (I05), tracks 1-7 play timbres 1-7 and track 8 plays the drums on channel 10.

## Import / export

Click the **PROG/SEQ DATA** card slot or **UTIL**:
- Import `.syx`, `.zip` (all .syx inside), `.mid` (into the sequencer) or a hex `.txt` dump. Drag-and-drop onto the panel works too.
  Data goes into the bank that is active (INT or CARD). A single program goes into the current slot; a full dump fills the whole bank.
- Export the current program or combination, all programs, all combinations, or all data as M1-format `.syx`, and the sequence as `.mid`.
- **Write current program/combination to** any slot, **Rename**, **Restore factory sounds**.
- **Library**: every `.syx` file you put in the repository's `library/` folder is built into the plug-in and listed here. Keep the repository private if the files aren't free to share.

## Honest limits in v1.0

- **Sounds**: the M1's 4 MB of Korg PCM samples can't be included. The multisounds are synthesised approximations, so they are close in character rather than identical.
- **SysEx byte map**: messages, 7-bit packing and record alignment follow the M1 format and are tested for safe round trips. The position of each parameter *inside* a program/combination record still needs to be checked against a real M1 file. Until then, imported names and banks are right, but some imported settings may sound different from the hardware.
- Not included: the M1's waveform-level PCM card sounds, song mode with pattern chaining, and per-step sequencer editing.

## Files

```
CMakeLists.txt              JUCE 8 project (VST3 + Standalone), downloads JUCE as a zip
.github/workflows/build.yml Windows build + Inno Setup installer + release on v* tag
installer/M1010.iss         installer script
Source/PluginProcessor.*    audio/MIDI, sequencer clock, state, import/export
Source/PluginEditor.*       M1-style panel, LCD pages, menus
Source/m1/                  engine (no JUCE): types, multisounds, effects, voices, SysEx, factory bank
test/                       offline engine tests and demo renderer (g++ -O2 -std=c++17 -I../Source)
library/                    put .syx files here to build them in
```
