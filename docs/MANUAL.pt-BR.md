# ECTO DS — Manual de Instruções Ilustrado

Homebrew nativo de **Nintendo DSi / DSi XL** desenvolvido pela **Level Beat**, voltado para síntese wavetable, arpeggiator multi-nota e sequenciamento polifônico portátil com interface visual retrô.

> 🌐 **Idioma / Language:** Português (Brasil) | [🇺🇸 Read in English (MANUAL.md)](MANUAL.md) · [Voltar ao README PT-BR](../README.pt-BR.md)
> 💡 Para imprimir em A4/PDF ou visualizar no navegador com diagramação editorial, abra também **[docs/MANUAL.pt-BR.html](MANUAL.pt-BR.html)**.

![Capa do Manual ECTO DS](manual/pt-BR/fig_00_cover.png)

---

## Índice

- [01.0 Hardware & Controles Físicos](#010-hardware--controles-físicos)
- [02.0 Sintetizador Retrô & Teclado](#020-sintetizador-retrô--teclado)
- [03.0 Pads Isomórficos 8×6 (`SELECT`)](#030-pads-isomórficos-86-select)
- [04.0 Sequenciador `SEQ64` & Notas Longas](#040-sequenciador-seq64--notas-longas)
- [05.0 Receitas: Música Ambient & Multi-Note Arp](#050-receitas-música-ambient--multi-note-arp)
- [06.0 Referência Completa dos 12 Modos](#060-referência-completa-dos-12-modos)

---

## 01.0 Hardware & Controles Físicos

![Mapa físico do Nintendo DSi XL com setas numeradas](manual/pt-BR/fig_01_overview.png)

| # | Controle | Função Principal | Dicas / Combos |
| :---: | :--- | :--- | :--- |
| **01** | **Tela Superior IPS** | Visor de knobs, categorias, osciloscópio 30 FPS e monitor de 64 steps | Atualiza knobs com `L` / `R` |
| **02** | **L / R (Bumpers)** | Diminui (`L`) ou aumenta (`R`) o knob selecionado | Segure `SELECT + L/R` para salto rápido (`±8` ou `±1` oitava no `SEQ64`) |
| **03** | **D-Pad (Esquerda)** | Seleciona os 4 knobs da coluna esquerda (`VOLUME`, `PAGE`, `PRESET`, `ALGO`) | No `SEQ64`, navega o cursor entre os 64 steps |
| **04** | **Botão POWER** | Liga/desliga o DSi XL | Para voltar ao menu sem travar, use `SELECT + START` |
| **05** | **Microfone & LEDs** | Indicadores de energia, carga e Wi-Fi na dobradiça | — |
| **06** | **Y / X / A / B** | Selecionam os 4 knobs da página atual na base do visor | No `SEQ64`: `A` adiciona, `Y` apaga, `X` duração longa, `B` accent |
| **07** | **Tela Tátil** | 12 modos, piano 27 teclas, grade **Pads Isomórficos 8×6** e **Drum Machine `SEQ64`** | Tela resistiva de 1 toque por vez (use `CHORD`/`HOLD`/`SEQ64` para polifonia) |
| **08** | **START & SELECT** | `START`: Play/Stop do sequenciador · `SELECT` (toque): alterna **Pads 8×6** | `SELECT + START`: saída limpa para o TWiLight Menu++ |

---

## 02.0 Sintetizador Retrô & Teclado

![Diagrama do sintetizador retrô e teclado piano](manual/pt-BR/fig_02_synth_deck.png)

- **Categorias (`vALGO`):** `LEAD` (12), `BASS` (12), `PAD` (24), `PLUCK` (12), `PIANO` (12) e `SEQ` (24 presets já configurados com **Arpeggiator multi-nota**).
- **12 Botões de Modo:** `FX`, `SEL`, `ENV`, `LFO`, `EDIT`, `GLO`, `HOME`, `SAVE`, `ARP`, `SEQ`, `PLAY` e `REC`.
- **Faixa 3 (`OCT-` / `HOLD` / `SEQ64` / `OCT+`):**
  - `OCT-` / `OCT+`: muda o teclado entre `-3` e `+3` oitavas.
  - `HOLD`: trava notas sem precisar segurar a tela; com `ARP` ativo, empilha **até 8 notas** em sequência.
  - `SEQ64`: abre imediatamente a tela tátil do sequenciador de 64 steps.

---

## 03.0 Pads Isomórficos 8×6 (`SELECT`)

![Diagrama dos pads isomórficos 8x6 no DSi XL](manual/pt-BR/fig_03_isomorphic_pads.png)

1. Dê um **toque rápido em `SELECT`** para substituir a tela tátil pelos **48 pads arredondados (8×6)**.
2. **Intervalos isomórficos em quartas:** cada coluna para a direita sobe **+1 semitom** (`CHROM`) ou **+1 grau da escala**; cada linha para cima sobe **+5 semitons** (ou **+3 graus da escala**), alcançando **3+ oitavas** numa única tela.
3. **Seletor de Escala (`SCALE`):** toque para alternar entre `CHROM`, `MAJOR`, `MINOR`, `DORIAN`, `PNT MAJ`, `PNT MIN` e `BLUES`.
4. **`HOLD` nos Pads 8×6:** toque para ativar `HLD*` e travar até 8 pads em âmbar no Arpeggiator.
5. **Voltar (`KEYS`):** toque em `KEYS` ou dê outro toque rápido em `SELECT`.

---

## 04.0 Sequenciador `SEQ64` & Notas Longas

![Diagrama da tela tatil SEQ64 estilo drum machine](manual/pt-BR/fig_04_seq64_drum.png)

- **4 Páginas de 16 Steps (`01-16`, `17-32`, `33-48`, `49-64`):** um LED ciano mostra em qual página o *playhead* está tocando.
- **Edição rápida estilo Drum Machine (botões físicos):**
  - **`D-Pad`**: move o cursor âmbar pelos **64 steps**.
  - **`A`**: adiciona/ativa o step (toca preview e amplia o tamanho do loop se necessário).
  - **`Y`**: apaga o step selecionado (`active = 0`, limpa accent/acorde/duração).
  - **`X`**: cicla a **duração longa da nota** (`1 → 2 → 4 → 8 → 16 → 32` steps). Passos sustentados aparecem com etiqueta `X4` e faixa ciano `===`.
  - **`B`**: liga/desliga **Accent** no step.
  - **`L` / `R`**: ajusta a nota do step por **semitom** (segure **`SELECT + L/R`** para mudar **±1 oitava**).
- **Barra superior tátil:** `PLAY/STOP`, `REC`, `L:16..64` (tamanho do loop), `D:1S..32S` (duração longa), `CHD` (tocar acorde no step) e `KEYS` (voltar).

---

## 05.0 Receitas: Música Ambient & Multi-Note Arp

### 1. Como criar composições Ambient com caudas longas (sem cortes)
1. Escolha um preset de **`PAD`** (ex.: `P25 LUSH PAD`, `P27 CS80 BLAD` ou `P40 CATHEDRAL`).
2. Em **`ENV`**, deixe ataque suave (`ATK1 ~ 45`) e *release* longo (`REL1 ~ 105–120`).
3. Toque em **`SEQ64`** e coloque **`L:64`** na barra superior.
4. No Step `01`, pressione **`X`** até marcar `X8` ou `X16`, escolha a nota com `L`/`R` e, se quiser acordes abertos, toque em **`CHD`**.
5. Avance com o D-Pad até a página `17-32` e adicione outra nota longa (`X8`/`X16`).
6. Aperte **`START`**: cada voz controla seu próprio *gate* — notas novas **não cortam** o *release* longo da nota anterior.

### 2. Arpeggiator Multi-Nota com 8 notas travadas
1. Escolha qualquer preset `SEQ` (`P73–P96`) ou toque duas vezes em **`ARP`** para ativar o LED âmbar.
2. Ligue **`HOLD`** (ou `HLD*` nos Pads Isomórficos 8×6).
3. Toque de 2 a 8 notas uma após a outra — todas ficam destacadas em âmbar e o arpeggiator toca todas em loop nos modos `UP`, `DOWN`, `UP/DN`, `RAND` ou `ORDER`.

---

## 06.0 Referência Completa dos 12 Modos

| Botão | Páginas | Knob `Y` | Knob `X` | Knob `A` | Knob `B` |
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

- **Salvamento no SD:** pressione **`SAVE`** (ou `SAVE` → `X + R`) para gravar todos os 96 presets e 24 sequências de 64 steps em `sd:/ecto_ds/bank.bin`.
