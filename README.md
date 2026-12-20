# QATSI

A chord sequencer for the original OP-1. Play a chord with one key, turn it into a picking pattern, then let a progression take over without breaking the pulse.

**Based on Hundekraft’s Chords model.** QATSI is an independent Kennel plugin by Nicolas Franck Pauly. Its sequencer integration adapts Hundekraft’s `c64arp` and `peal` examples.

[Download qatsi.knl](https://github.com/nicolasfpauly/qatsi/raw/refs/heads/main/qatsi.knl) · [Listen to the demo](https://github.com/nicolasfpauly/qatsi/raw/refs/heads/main/QATSI.mp3) · [Checksum](SHA256SUMS)

![Six QATSI views rendered from the plugin drawing code](QATSI.png)

## 0.4.1 beta · KeyVel

With Hundekraft’s KeyVel enabled, play the same chord softly and then firmly. The notes follow your touch across Main, Strum and Prog. Picking patterns keep their accents, and HOLD remembers the strength of your last strike until you trigger a new chord. USB MIDI and keyboards with KeyVel switched off retain the previous dynamics.

## Try it

1. Start the sequencer clock. On **Main**, play a key to hear the default major seventh chord.
2. Press blue to open **Strum**. Hold Shift and turn blue to 1/16 and green to GLASS. Press blue with Shift until you see HOLD. Tap a key and listen for the 3 + 3 + 2 accents.
3. Press blue to open **Prog**. Select ROYAL, choose HOLD with Shift + blue press and play a key. The progression takes over on the next local beat.
4. Return to Strum and switch GLASS to ADD with Shift + green. Each group grows by one note.

**Shift + red press stops all QATSI notes and pending changes on any page.** Your settings stay intact.

The audio demo uses a synthetic plucked sound driven by QATSI events. Listen for ROYAL at 0:04 and ADD at 0:12.

## Controls

Press blue to cycle Main → Strum → Prog → Main. Main and Strum both edit the chord without Shift. Hold Shift for Voicing on Main or timing and articulation on Strum. Prog always edits its right-hand controls and has an independent tonic. The selected progression is shared with Step.

Blue page changes leave the music running. Listen remembers keyboard notes only. It cannot record audio. Changing pages ends an unfinished chord capture. Red click changes Free, Degree or Step and stops playback.

White resets the focused controls and stops playback. Free returns to Fmaj7, Degree to C major, Step to its first step with default tonic, inversion and bass. Shift + white on Main resets Voicing and returns to Free. Shift + white on Strum clears strum settings and Hold. On Prog, white returns to C, Royal, first step, ONCE and 2 bars.

| View | Blue | Green | White | Red |
| --- | --- | --- | --- | --- |
| Free | Transposition | Quality | Extension | Alteration |
| Shift on Main | Inversion / spread | Bass voices | Auto leading | Mode |
| Degree | Tonic | Scale | Colour | Black-key rule |
| Step | Tonic | Voicing | Bass voices | Step |
| Shift on Strum | Spread in time | Pattern | Timing variation | Contour |
| Prog | Tonic | Family | Progression | Step |

On Free, press green to arm Listen. Hold a chord, release all notes, then play from middle C to transpose it. Press green again to leave Listen.

**Shift + blue press** cycles ONCE → LOOP → HOLD independently on Strum and Prog. ONCE plays a single gesture or progression step. LOOP runs while you hold the key. HOLD keeps playing after release. Tap the latched key again to stop.

On Prog, turn white to browse 69 presets without disturbing playback. Shift + red turn sets the length of each chord to 1 or 2 beats or 1, 2 or 4 bars. A new launch during playback follows the local quarter-note pulse. Timing assumes 96 ticks per quarter.

## Patterns

For four voices in ascending pitch order 1 2 3 4, after UP, DOWN and RANDOM

| Pattern | Order | Sound |
| --- | --- | --- |
| BOUNCE | 1234321 | Up and back |
| SKIP | 1324 | Every other note, then the rest |
| IN | 1423 | Outside to centre |
| OUT | 3241 | Centre to outside |
| PICK | 132423 | Six picked notes |
| TRAVIS | 13241423 | Alternating low notes with quieter treble |
| GLASS | 123 123 12 | Accented groups of 3 + 3 + 2 |
| ADD | 12 123 1234 12345 | Growing phrase |
| SUB | 12345 1234 123 12 | Shrinking phrase |
| PHASE | 1234 → 2341 → 3412 → 4123 | Rotating start |
| OSTIN | 121314 | Low pedal |
| MIRROR | 12344321 | Both endpoints repeated across cycles |

The two guitar patterns use the two lowest and two highest pitches for larger chords. Triads and dyads have shorter-range fingerings. Repeated notes retrigger. Each strike is separated by at least one clock tick for the new patterns, so very fast spreads may extend slightly. Render a synthetic comparison with python3 cells_demo.py PATH_TO_HOST_TEST demo.wav.

## Installation and compatibility

Version 0.4.1 targets the original OP-1 with Hundekraft Kennel. Transfer `qatsi.knl` as a sequencer plugin using a compatible [Workshop](https://hundekraft.github.io/op1-workshop/) or Kennel transfer tool. The download contains no firmware. Back up your instrument before testing.

Built with the 3.3.2 SDK and Blackfin GCC 13.3.0. Packaging and host tests pass. KeyVel response was tested on an original OP-1. The Kennel core must export `op1_key_velocity`, even if KeyVel is switched off.

## Scope
Last-key priority. Six voices maximum including extra bass notes, so dense voicings may limit the bass setting. The two-octave display folds distant notes into range and shows the chord before auto leading. Four scales, simplified leading and borrowed chords, 69 factory progressions. Listen is temporary and recognises a subset of root-position chords. Unrecognised shapes keep their intervals with a simplified label. No user bank or persistent storage. No drum processing.

## Rebuild
Run sh build.sh /absolute/path/to/ext/kennel with the matching SDK, bfin-elf-gcc, Python 3 and a host compiler with AddressSanitizer and UBSan. REGEN=1 regenerates art.h from art/source.json using Cairo. Without it the supplied coverage data is used. DEMO=1 renders a synthetic audio example. verify.py checks packaging against test addresses, not a running device. test.c runs the host tests and accepts major, voice, degree, strum, prog, step, minor, listen or off to output a PPM screenshot.

See LICENSE and NOTICE for the SDK terms and attribution.

GPL-3.0-or-later with the additional OP-1 permission in [NOTICE](NOTICE). See [LICENSE](LICENSE).
