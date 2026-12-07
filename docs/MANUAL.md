# ECTO DS — Illustrated User Manual

Native **Nintendo DSi / DSi XL** synthesizer homebrew developed by **Level Beat**, built for wavetable sound design, multi-note arpeggiation, and portable polyphonic sequencing with a retro tactile interface.

> 🌐 **Language:** English | [🇧🇷 Versão em Português (MANUAL.pt-BR.md)](MANUAL.pt-BR.md) · [Back to README](../README.md)
> 💡 To print in A4/PDF or view with editorial layout in your browser, open **[docs/MANUAL.html](MANUAL.html)**.

![ECTO DS User Manual Cover](manual/fig_00_cover.png)

---

## Table of Contents

- [01.0 Hardware & Physical Controls](#010-hardware--physical-controls)
- [02.0 Retro Synthesizer & Keyboard](#020-retro-synthesizer--keyboard)
- [03.0 Isomorphic Pads 8x6 (`SELECT`)](#030-isomorphic-pads-8x6-select)
- [04.0 Sequencer `SEQ64` & Long Notes](#040-sequencer-seq64--long-notes)
- [05.0 Recipes: Ambient Music & Multi-Note Arp](#050-recipes-ambient-music--multi-note-arp)
- [06.0 Complete 12-Mode Reference](#060-complete-12-mode-reference)

---

## 01.0 Hardware & Physical Controls

![Physical hardware map of Nintendo DSi XL with numbered arrows](manual/fig_01_overview.png)

| # | Control | Primary Function | Tips & Combos |
| :---: | :--- | :--- | :--- |
| **01** | **Top IPS Display** | Displays knobs, categories, 30 FPS waveform LCD, and 64-step monitor | Dial active knob with `L` / `R` |
| **02** | **L / R (Bumpers)** | Decreases (`L`) or increases (`R`) the selected knob | Hold `SELECT + L/R` for fast jump (`±8` or `±1` octave in `SEQ64`) |
| **03** | **D-Pad (Left)** | Selects the 4 left-column knobs (`VOLUME`, `PAGE`, `PRESET`, `ALGO`) | In `SEQ64`, moves the step cursor across 64 steps |
| **04** | **POWER Button** | Powers console on/off | To return to TWiLight Menu++ cleanly, use `SELECT + START` |
| **05** | **Mic & Status LEDs** | Power, charge, and Wi-Fi indicators above the hinge | — |
| **06** | **Y / X / A / B** | Select the 4 contextual right knobs at the bottom of the LCD | In `SEQ64`: `A` adds, `Y` deletes, `X` cycles long duration, `B` accent |
| **07** | **Touchscreen** | 12 modes, 27-key piano, **8×6 Isomorphic Pads**, and **`SEQ64` Drum Machine** | Single-touch resistive panel (use `CHORD`/`HOLD`/`SEQ64` for polyphony) |
| **08** | **START & SELECT** | `START`: Sequencer Play/Stop · `SELECT` (tap): toggles **8×6 Pads** | `SELECT + START`: safe exit back to TWiLight Menu++ |

---

## 02.0 Retro Synthesizer & Keyboard

![Diagram of the retro synthesizer interface and 27-key piano](manual/fig_02_synth_deck.png)

- **Categories (`vALGO`):** `LEAD` (12), `BASS` (12), `PAD` (24), `PLUCK` (12), `PIANO` (12), and `SEQ` (24 presets pre-configured with the **multi-note Arpeggiator** enabled).
- **12 Mode Buttons:** `FX`, `SEL`, `ENV`, `LFO`, `EDIT`, `GLO`, `HOME`, `SAVE`, `ARP`, `SEQ`, `PLAY`, and `REC`.
- **Strip 3 (`OCT-` / `HOLD` / `SEQ64` / `OCT+`):**
  - `OCT-` / `OCT+`: shifts keyboard range from `-3` to `+3` octaves.
  - `HOLD`: keeps notes latched after releasing the stylus/finger; with `ARP` on, stacks **up to 8 notes** in sequence.
  - `SEQ64`: immediately opens the 64-step tactile drum-machine sequencer screen.

---

## 03.0 Isomorphic Pads 8x6 (`SELECT`)

![Diagram of the 8x6 isomorphic pad grid on DSi XL](manual/fig_03_isomorphic_pads.png)

1. Give **`SELECT` a quick tap** to replace the bottom screen with **48 rounded pads (8×6)**.
2. **Isomorphic fourths layout:** each column to the right steps **+1 semitone** (`CHROM`) or **+1 scale degree**; each row upward jumps **+5 semitones** (or **+3 scale degrees**), giving **3+ octaves** on one screen.
3. **Scale Selector (`SCALE`):** tap to cycle `CHROM`, `MAJOR`, `MINOR`, `DORIAN`, `PNT MAJ`, `PNT MIN`, and `BLUES`.
4. **`HOLD` on 8×6 Pads:** tap `HOLD` (`HLD*`) and stack up to 8 amber pads into the Arpeggiator.
5. **Exit (`KEYS`):** tap `KEYS` or quickly tap `SELECT` again.

---

## 04.0 Sequencer `SEQ64` & Long Notes

![Diagram of the SEQ64 drum-machine touch screen](manual/fig_04_seq64_drum.png)

- **4 Pages of 16 Steps (`01-16`, `17-32`, `33-48`, `49-64`):** a cyan LED highlights whichever page the playhead is currently playing.
- **Drum-Machine Hardware Editing:**
  - **`D-Pad`**: moves the amber cursor across all **64 steps** and flips pages automatically.
  - **`A`**: adds/activates the selected step (plays a short preview and expands loop length if needed).
  - **`Y`**: deletes/clears the selected step (`active = 0`, resets accent/chord/duration).
  - **`X`**: cycles **long note duration** (`1 → 2 → 4 → 8 → 16 → 32` steps). Sustained steps display an `X4` badge and cyan `===` bar.
  - **`B`**: toggles step **Accent**.
  - **`L` / `R`**: shifts step pitch by **semitone** (hold **`SELECT + L/R`** for **±1 octave**).
- **Top touch toolbar:** `PLAY/STOP`, `REC`, `L:16..64` (loop length), `D:1S..32S` (long note duration), `CHD` (chord trigger), and `KEYS` (return to keyboard).

---

## 05.0 Recipes: Ambient Music & Multi-Note Arp

### 1. Creating Long Ambient Soundscapes (Without Cutoffs)
1. Pick a **`PAD`** preset (e.g. `P25 LUSH PAD`, `P27 CS80 BLAD`, or `P40 CATHEDRAL`).
2. In **`ENV`**, set a soft attack (`ATK1 ~ 45`) and a long release (`REL1 ~ 105–120`).
3. Tap **`SEQ64`** and set loop length to **`L:64`** on the top bar.
4. On Step `01`, press **`X`** until `X8` or `X16` appears, set pitch with `L`/`R`, and optionally toggle **`CHD`** for open chords.
5. Move to page `17-32` with the D-Pad and add another long note (`X8`/`X16`).
6. Press **`START`**: each voice manages its own gate timer, so **new steps never choke the long release tail of previous notes.**

### 2. Multi-Note Arpeggiator with 8-Note Latch
1. Select any `SEQ` preset (`P73–P96`) or tap **`ARP`** twice to turn on its amber LED.
2. Enable **`HOLD`** (or `HLD*` in 8×6 Isomorphic Pads mode).
3. Tap 2 to 8 notes one after another — all latched keys light up in amber and loop across `UP`, `DOWN`, `UP/DN`, `RAND`, or `ORDER`.

---

## 06.0 Complete 12-Mode Reference

| Button | Pages | Knob `Y` | Knob `X` | Knob `A` | Knob `B` |
| :--- | :---: | :--- | :--- | :--- | :--- |
| **HOME** | 2 | `CUTOF` / `FLT` | `RESO` / `DRIVE` | `WTPOS` / `ENV2` | `DELAY` / `MACRO` |
| **EDIT** | 3 | `WT1` / `WT2` / `SUB` | `POS1` / `POS2` / `SUBLV` | `WARP` / `SEMI2` / `NOISE` | `W.AMT` / `LVL2` / `NSELV` |
| **ENV** | 2 | `ATK1` / `ATK2` | `DEC1` / `DEC2` | `SUS1` / `E2DST` | `REL1` / `E2AMT` |
| **LFO** | 1 | `SHAPE` | `RATE` | `DEPTH` | `DEST` |
| **FX** | 2 | `DRIVE` / `DLY.M` | `CRUSH` / `DLY.F` | `CHR.M` / `DLY.T` | `CHR.R` / `F.DRV` |
| **SEL** | 1 | `SCALE` | `ROOT` | `CHORD` | `VOICE (POLY/MONO)` |
| **ARP** | 2 | `ARP` / `CHORD` | `MODE` / `GATE` | `DIV` / `BPM` | `OCT` / `SCALE` |
| **SEQ** | 2 | `STEP` / `BPM` | `ON/OF` / `LEN (1..64)` | `NOTE` / `GATE (TIE)` | `NLEN (1S..64S)` / `FLAG` |
| **GLO** | 1 | `BPM` | `POLY/MONO` | `GLIDE` | `DET2` |
| **SAVE** | 1 | `SLOT` | `R → SAVE SD` | `R → COPY PRESET` | `R → FACTORY RESET` |

- **SD Card Saving:** tap **`SAVE`** (or `SAVE` → `X + R`) to write all 96 presets and 24 64-step sequences atomically to `sd:/ecto_ds/bank.bin`.
