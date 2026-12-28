# GRAVEDRIFT

Nola Drift's dungeon synth for the M-VAVE FM-1: a cathedral hall reverb, tape and crush, a hurdy-gurdy engine, choirs,
organs and recorded psaltery and harp, an old-RPG screen with wall torches. With Roland P-6 inspired sequencing: 64
patterns in 4 banks of 16, switched while the music plays, from the keys or over MIDI.

**It is made from [GHOULBOX](https://github.com/jasonpersinger/ghoulbox-fm1-dungeon-synth) by Jason Persinger**, and that
description of its sounds is his. GRAVEDRIFT adds the pattern banks, two sounds of Nola Drift's own and in-scale keys. It
was called "GHOULBOX: Nola Drift edition" until 27 December 2026. It is unofficial: not affiliated with or endorsed by
him, Roland or M-VAVE.

> **Tested on a real FM-1.** Edition 2, with the new sounds and keys, is installed and working on Nola Drift's own (one
> unit, December 2026), and it passes its tests on a computer. Yours may differ, and it is still unofficial custom firmware.
> Save a backup first, and install it at your own risk.

- **[Install it](https://sammibabe666.github.io/gravedrift/webapp/installer/)** (Chrome or Edge on a computer, with a USB data cable)
- **[Try it in your browser](https://sammibabe666.github.io/gravedrift/webapp/emu/)** first, nothing to install

## What it adds

- **SEQ › BANKS.** Tap SEQ slowly until BANKS shows. The first 4 black keys pick bank A to D, the 16 white keys pick a
  pattern. While playing, the new pattern comes in when the loop ends; press the key again for the next step.
- **Saving.** Stop, press an empty pattern's key, press OCT+. It asks before it writes over another pattern.
- **A safety net.** Hold SAVE on BANKS to bring back steps you switched away from without saving.
- **HOME › ORACLE** *(edition 3)*. Any key draws one of the 22 major tarot cards. The card picks the mood, the tempo and four
  sounds, and a new piece plays from it. Some land reversed: slower, sparser, darker. KNOB 1 goes back over the last eight
  readings, note for note. Save a PROJECT to keep the sounds and the steps, or a pattern to keep the steps.
- **All 64 patterns in the backup** *(edition 3)*. The editor's *Save backup* and *Restore backup* include them. Older backups
  still work and leave your patterns alone.
- **Long notes in one turn** *(edition 3)*. On SEQ › STEP, the PRESETS knob makes the note longer or shorter, up to the next
  note. KNOB 1 moves along the steps.
- **It starts with its own sequence** *(edition 3)*, made from Nola Drift's *A Mirror Without a Face*. It is also pattern A01
  until you save something there. GHOULBOX's DUNGEON is still on HOME › SCENES.
- **Program changes.** Numbers 0 to 63 are A01 to D16, the same range the Roland P-6 uses for its 64 patterns. The
  channel is MENU › MIDI › PATTERN CH: 9 to begin with, 1 to 16, or OFF.
- **Sounds carry on.** A long note in a playing sequence keeps sounding when you change the track's sound. Before, it
  went silent until the loop came round.

- **Two sounds recorded by Nola Drift** (edition 2), under SAMPLE: **SCALE PIANO** and **MUSIC BOX**.
- **In-scale keys** (edition 2). On the SCL page set QNT to INKEY and pick a scale: the white keys climb the scale from
  the far-left one, the black keys play its chords. Any sound, and in step entry too.

A pattern holds all four tracks' steps, lengths, timing and automation. It does not hold the sounds: save a project
for those.

## What it takes away

The three user sample slots (USR1 to USR3): the patterns live in their space. Samples uploaded there are lost once
you save patterns. The web editor's backup does not include the 64 patterns.

**Coming from another firmware?** Save a backup with that firmware's own editor first. Saving patterns writes to the
FM-1's memory from 0xA0000 to 0xDBFFF: samples or other work kept there are overwritten, and what another firmware
saved may not load here.

## Its ID

An FM-1 running GRAVEDRIFT answers as **FM-1_66614402** (the last two digits are the edition). Until 27 December 2026
it used GHOULBOX's number, FM-1_914.

## Going back

Use [GHOULBOX's own installer](https://ghoulbox.messy.quest/webapp/installer/). Your projects and sounds stay; the 64
patterns do not work there.

## Building

As GHOULBOX: see [BUILDING.md](BUILDING.md). GitHub builds the firmware and the site on every push to `main`
([build.yml](.github/workflows/build.yml)). The code of the banks: `firmware/src/banks.c`, `bank_store.c`,
`bank_ui.c`; its test: `tests/banks_test.c`. INKEY: `kb_map` in `seq.c`, `key_chrd` in `chord.c`. The recordings:
`assets/nola-drift/samples/`.

## Credits and licence

GHOULBOX is by **Jason Persinger**, built on **Felucca** by **Leo Kuroshita / Hügelton Instruments**. Please support
the originals: [GHOULBOX on Ko-fi](https://ko-fi.com/ghoulbox), [Felucca](https://github.com/hugelton/Felucca). Based on
GHOULBOX 2.4.1 (commit 3b61f24); changed by Nola Drift, December 2026. Report problems with this edition here, not to
them. The original readme is in [docs/GHOULBOX-README.md](docs/GHOULBOX-README.md).

GPL-3.0-only, see [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md). The two recordings are by Nola Drift, GPL-3.0-only with the rest. The Nola Drift logo is not covered by that
licence: please don't use it for your own version. M-VAVE and FM-1 are trademarks of their owners; this project is
not affiliated with or endorsed by them.
