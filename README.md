# ECTO DS — Wavetable Poly Synth + Multi-Note Arp | Level Beat

> 🌐 **Language:** English | [🇧🇷 Leia em Português (README.pt-BR.md)](README.pt-BR.md)

**What if your Nintendo DSi turned into a real pocket wavetable synthesizer?**

**ECTO DS** grew out of the desire to blend the magic of handheld consoles with the hands-on joy of making electronic music, chiptune, and lush *ambient* soundscapes anywhere. Created by **Level Beat** and running natively on **Nintendo DSi / DSi XL** hardware, every piece of it — from the retro sculpted-clay startup screen and animated home menu icon down to the last filter — was built to make you want to flip open your console, plug in headphones, and start creating.

Beneath its playful retro look, ECTO DS packs a clean, responsive DSP engine with **96 presets**, a **multi-note arpeggiator** (with up to an 8-note latch on `HOLD`), **8×6 isomorphic pads** one tap away on `SELECT`, and a **64-step polyphonic sequencer (`SEQ64`)** crafted equally for punchy grooves and long, breathing notes full of release tail.

> 📖 **Illustrated User Manual:** check out the **[Illustrated Manual (docs/MANUAL.md)](docs/MANUAL.md)** or open the **[Printable Editorial Edition (docs/MANUAL.html)](docs/MANUAL.html)** with detailed diagrams of every screen and control! ([Versão em Português](docs/MANUAL.pt-BR.md))

![ECTO DS Physical Controls Overview](docs/manual/fig_01_overview.png)

---

## Gallery / Screenshots

| Top Splash (Level Beat) | Bottom Splash (ECTO DS Clay) | Animated Icon (`32×32`) |
| :---: | :---: | :---: |
| ![Level Beat Splash](docs/screenshots/splash_top.png) | ![ECTO DS Splash](docs/screenshots/splash_bot.png) | ![DSi Animated Icon](docs/screenshots/icon_preview.png) |

| Retro Synth (Top Screen) | Main Deck + Keys (Bottom Screen) | Isomorphic Pads 8×6 (`SELECT`) | `SEQ64` Sequencer |
| :---: | :---: | :---: | :---: |
| ![Top Screen Home](docs/screenshots/top_home.png) | ![Bottom Screen Home](docs/screenshots/bot_home.png) | ![Isomorphic Pads 8x6](docs/screenshots/bot_pads.png) | ![SEQ64 Sequencer](docs/screenshots/bot_seq64.png) |

Top LCD view of the 64-step sequencer highlighting long sustained notes (`===` / cyan bar):

![Top 64-Step Sequencer View](docs/screenshots/top_seq64.png)

---

## Installing on Nintendo DSi / TWiLight Menu++

1. Download **`ecto_ds.nds`** from the **Releases** tab (or compile from source below).
2. Copy `ecto_ds.nds` to your Nintendo DSi / DSi XL SD card (e.g. `sd:/roms/dsiware/` or `sd:/_nds/`).
3. Launch via **TWiLight Menu++** in DSi (TWL) mode.
4. **Saving presets to SD:** edited banks are saved atomically to `sd:/ecto_ds/bank.bin` (with automatic fallback migration if an earlier `bank.bin` exists on the card).
5. **Safe exit:** hold **`SELECT`** and press **`START`** to cleanly shut down ARM7 audio/DMA and return to TWiLight Menu++ without freezing.

---

## Highlights

1. **Dual Boot Splash (Level Beat + Sculpted Clay ECTO DS) & Animated Icon:**
   - **Top screen:** **Level Beat** circular studio emblem (`120×120`, 32-color `BGR555` generated via [tools/gen_assets.py](tools/gen_assets.py) from [assets/levelbeat_logo.png](assets/levelbeat_logo.png) into [source/ui/levelbeat_logo.h](source/ui/levelbeat_logo.h)) with fade-in, *LEVEL BEAT PRESENTS* / *CHIPTUNE & AUDIO LAB*, and button/touch skip.
   - **Bottom screen:** sculpted clay **ECTO DS** artwork (`256×192`, 128-color quantized `BGR555` in [source/ui/ecto_splash_bot.h](source/ui/ecto_splash_bot.h) from [assets/ecto_clay_3.jpg](assets/ecto_clay_3.jpg)) with a slim DSP loading bar along the bottom edge (`y = 179..187`).
   - **4-frame animated 32×32 icon (16 colors)** ([icon.gif](icon.gif)) embedded in the extended banner (`0x23C0`) for the DSi / TWiLight Menu++ game browser.

2. **True Multi-Note Arpeggiator + 64-Step Polyphonic Sequencer (`SEQ64`):**
   - In [sequencer.c](source/synth/sequencer.c), **all 24 `SEQ` category presets** automatically enable `arp_on = 1` with curated combinations of chords (`TRIAD`, `7TH`, `SUS2`, `5TH`, `OCT`), scales, clock divisions (`1/8`–`1/32`), octaves (`1–3`), and `arp_gate`.
   - **Multi-Note Latch with `HOLD`:** enable `HOLD` and tap up to **8 notes** on the keys to arpeggiate custom chords across 5 modes (`UP`, `DOWN`, `UP/DN`, `RAND`, `ORDER`), with latched notes highlighted in amber.
   - **Smart Single-Key Expansion:** even when enabling `ARP` on a regular single-note patch, the engine expands root + fifth + octave so single key presses always groove.
   - **64-Step Polyphonic Sequencer + Long Ambient Notes:** up to **64 steps** (`4` pages: `01-16`, `17-32`, `33-48`, `49-64`), per-step duration (`1..64` steps / `TIE`), and independent per-voice gate timers that preserve long sustains and high-release tails without cutting earlier notes off.
   - **Drum-Machine Touch Deck (`SEQ64`):** tap **`SEQ64`** next to `HOLD` to open the 4×4 step pad matrix with direct hardware editing: **D-Pad** navigates all 64 steps, **`A`** adds/activates a step, **`Y`** deletes, **`X`** cycles long duration (`1/2/4/8/16/32`), **`B`** toggles *accent*, and **`L`/`R`** (or **`SELECT + L/R`**) shifts note pitch/octave.

3. **8×6 Isomorphic Pads via `SELECT`:**
   - A quick tap on **`SELECT`** (without holding `START` or `L`/`R`) replaces the bottom deck with **48 rounded pads (8×6)** and a compact toolbar (`OCT-`, `OCT+`, `HOLD`, `SCALE`, `KEYS`).
   - **Layout in Fourths (`+1` semitone right / `+5` up):** in `CHROM` mode, root notes light up in teal with an amber LED, naturals in cream, and sharps in dark slate (`C2–G#4`); in scale modes (`MAJOR`, `MINOR`, `DORIAN`, `PNT.MJ`, `PNT.MN`, `BLUES`), all 48 pads map exclusively to scale degrees spanning 3+ octaves with zero wrong notes.
   - Preserves `SELECT + L/R` (fast `±8` knob jump) and `SELECT + START` (clean exit to TWiLight Menu++).

4. **Clean DSP Audio Free of Crackles or Steal Pops:**
   - Active wavetable frames cached in zero-wait-state **DTCM** every 64-sample sub-block (`g_wt1_cur` / `g_wt2_cur` in [dsp.arm.c](source/synth/dsp.arm.c)), cutting main RAM reads by 8×.
   - **Unconditionally stable 1-pass SVF** (`f_q14` `260..12800`), **exponential voice-steal de-clicker** (`declick_l/r`), **bias-free 13.7 Hz DC blocker**, **linearly interpolated stereo Chorus LFO**, **idle Chorus/Delay bypass**, and smooth `C1` master soft-saturator.
   - **Audio-first main loop:** manual-mode `mmStreamUpdate()` (`2048` samples) serviced **before and after** rendering, dirty-flagged top chrome, **30 FPS** internal scope LCD, and asynchronous `dmaCopyWordsAsynch` transfers.

---

## Automated Tests & Binary Audit

- **Detailed host test suite ([tests/test_host.c](tests/test_host.c)):**
  - All 96 presets verified for `RMS > 30.0`, `Peak <= 32767`, and near-zero DC offset.
  - All 24 `CAT_SEQ` (`P73–P96`) presets verified generating `3` to `12` distinct arpeggiated notes from a single key hold.
  - Exhaustive checks across all 5 Arp modes, 8-note `HOLD` latch, smart expansion, **64-step sequencer** ambient release-tail preservation on `P25 LUSH PAD`, **`SEQ64`** drum-machine controls, extreme filter sweeps (`reso=127`, `drive=100`), Chorus smoothness, de-clicked rapid voice-stealing, CPU benchmark, and **8×6 Isomorphic Pads**.
- **ARM9/TWL Binary Metrics:**
  - `dsp.arm.c.o`: **0** software division (`__aeabi_*div*`) or floating-point (`__aeabi_f*`/`__aeabi_d*`) symbols.
  - `.itcm`: `11,632 bytes` (`32 KB` limit) | `.sbss` (DTCM): `5,432 bytes` (`16 KB` limit).
  - `ecto_ds.nds`: `358,400 bytes`, `Banner CRC 0..3 (OK)`, `Logo CRC (OK)`, `Header CRC (OK)`, `TWL flags 0x01`.

---

## Rebuilding & Running Tests

- **Prerequisites:** [BlocksDS / Wonderful Toolchain](https://blocksds.skylyrac.net/docs/setup/options/) to build the `.nds` ROM; any standard **GCC** compiler (Linux, macOS, or Windows MSYS2 UCRT64) for the host test suite.
- **Windows / MSYS2 Note:** GNU Make inside BlocksDS fails on folder paths containing spaces. Clone or access the repository from a space-free path (or an 8.3 short path inside MSYS2).

```bash
# 1. Build the NDS/DSi ROM (BlocksDS)
source /opt/wonderful/bin/wf-env -a
make clean && make
# Outputs ecto_ds.nds ready for SD card / TWiLight Menu++

# 2. Compile and run the full host test suite
mkdir -p tests/bin
gcc -O2 -Wall -Wextra -Werror -Isource tests/test_host.c source/synth/presets.c source/synth/wavetables.c source/synth/dsp.arm.c source/synth/sequencer.c source/ui/controls.c source/ui/render.arm.c -lm -o tests/bin/test_host
./tests/bin/test_host tests/bin

# 3. Regenerate graphic headers or illustrated manual plates (optional — requires Pillow + NumPy)
python tools/gen_assets.py --all
python tools/build_manual_graphics.py --all-langs
```

---

## License

Released under the **MIT** license. See [LICENSE](LICENSE) for full details.
