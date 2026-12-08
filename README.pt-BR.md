# ECTO DS — Sintetizador Polifônico Wavetable + Multi-Note Arp | Level Beat

> 🌐 **Idioma / Language:** Português (Brasil) | [🇺🇸 Read in English (README.md)](README.md)

**E se o seu Nintendo DSi virasse um sintetizador wavetable de bolso de verdade?**

O **ECTO DS** nasceu da vontade de misturar a magia dos consoles portáteis com o prazer tátil de fazer música eletrônica, chiptune e paisagens *ambient* em qualquer lugar. Criado por **Level Beat** rodando nativamente no hardware do **Nintendo DSi / DSi XL**, ele foi pensado desde a tela de abertura retrô em massinha e o ícone animado no menu até o último filtro para dar vontade de abrir o console, plugar o fone e sair criando.

Por baixo do visual retrô cheio de personalidade, o ECTO DS entrega um motor de síntese limpo e responsivo com **96 presets**, **arpeggiator multi-nota** (com trava de até 8 notas no `HOLD`), **pads isomórficos 8×6** na ponta do botão `SELECT` e um **sequenciador polifônico de 64 steps (`SEQ64`)** feito tanto para grooves rápidos quanto para notas longas cheias de *release* e atmosfera.

> 📖 **Manual de Instruções Ilustrado:** confira o **[Manual Ilustrado (docs/MANUAL.pt-BR.md)](docs/MANUAL.pt-BR.md)** ou abra a **[Versão Editorial / Imprimível (docs/MANUAL.pt-BR.html)](docs/MANUAL.pt-BR.html)** com diagramas detalhados de cada tela e função!

![Mapa Físico do Manual ECTO DS](docs/manual/pt-BR/fig_01_overview.png)

---

## Galeria / Screenshots

| Splash Superior (Level Beat) | Splash Inferior (ECTO DS Massinha) | Ícone Animado (`32×32`) |
| :---: | :---: | :---: |
| ![Splash Level Beat](docs/screenshots/splash_top.png) | ![Splash ECTO DS](docs/screenshots/splash_bot.png) | ![Icone DSi](docs/screenshots/icon_preview.png) |

| Sintetizador Retrô (Tela Superior) | Deck Principal + Teclado (Tela Inferior) | Pads Isomórficos 8×6 (`SELECT`) | Sequenciador `SEQ64` |
| :---: | :---: | :---: | :---: |
| ![Tela Superior Home](docs/screenshots/top_home.png) | ![Tela Inferior Home](docs/screenshots/bot_home.png) | ![Pads Isomorficos 8x6](docs/screenshots/bot_pads.png) | ![Sequenciador SEQ64](docs/screenshots/bot_seq64.png) |

Visor superior do sequenciador de 64 steps com destaque de notas longas (`===` / barra ciano):

![Visor Superior 64 Steps](docs/screenshots/top_seq64.png)

---

## Instalação no Nintendo DSi / TWiLight Menu++

1. Baixe o arquivo **`ecto_ds.nds`** na aba **Releases** (ou compile a partir do código-fonte abaixo).
2. Copie `ecto_ds.nds` para o cartão SD do seu Nintendo DSi / DSi XL (ex.: `sd:/roms/dsiware/` ou `sd:/_nds/`).
3. Abra pelo **TWiLight Menu++** em modo DSi (TWL).
4. **Salvar presets no SD:** os bancos modificados são gravados em `sd:/ecto_ds/bank.bin` (compatível também com leitura automática de migração caso exista um `bank.bin` anterior no SD).
5. **Sair com segurança:** pressione **`SELECT + START`** para encerrar o áudio/DMA e retornar ao TWiLight Menu++ sem erros.

---

## Destaques

1. **Abertura Dupla (Level Beat + ECTO DS em Massinha) & Ícone Animado:**
   - **Tela superior:** logo circular **Level Beat** (`120×120`, 32 cores em `BGR555` gerado por [tools/gen_assets.py](tools/gen_assets.py) a partir de [assets/levelbeat_logo.png](assets/levelbeat_logo.png) em [source/ui/levelbeat_logo.h](source/ui/levelbeat_logo.h)) com *fade-in*, *LEVEL BEAT PRESENTS* / *CHIPTUNE & AUDIO LAB* e *skip* por botão ou toque.
   - **Tela inferior:** arte **ECTO DS** em massinha de modelar (`256×192`, paleta quantizada de 128 cores em `BGR555` em [source/ui/ecto_splash_bot.h](source/ui/ecto_splash_bot.h) a partir de [assets/ecto_clay_3.jpg](assets/ecto_clay_3.jpg)) com barra compacta de carregamento do DSP na borda inferior (`y = 179..187`).
   - Ícone **32×32 animado em 4 quadros (16 cores)** ([icon.gif](icon.gif)) embutido no banner estendido (`0x23C0`) para exibição na lista de jogos do DSi / TWiLight Menu++.

2. **Arpeggiator Multi-Nota Real + Sequenciador Polifônico de 64 Steps (`SEQ64`):**
   - Em [sequencer.c](source/synth/sequencer.c), **todos os 24 presets da categoria `SEQ`** ligam `arp_on = 1` automaticamente com combinações dedicadas de acordes (`TRIAD`, `7TH`, `SUS2`, `5TH`, `OCT`), escalas, divisões (`1/8`–`1/32`), oitavas (`1–3`) e `arp_gate`.
   - **Latch Multi-Nota com `HOLD`:** ative `HOLD` e toque até **8 notas** no teclado tátil para arpejar acordes ou linhas livres nos 5 modos (`UP`, `DOWN`, `UP/DN`, `RAND`, `ORDER`), com destaque em âmbar das teclas travadas.
   - **Expansão Inteligente (1 dedo):** mesmo ligando `ARP` em qualquer preset comum sem acorde, o motor expande tônica + quinta + oitava para nunca pulsar uma nota única travada.
   - **Sequenciador Polifônico de 64 Steps + Notas Longas Ambient:** até **64 steps** (`4` páginas `01-16`, `17-32`, `33-48`, `49-64`), duração individual por step (`1..64` steps / `TIE`) e *gates* independentes por voz que preservam *sustains* longos e caudas altas de *release* sem cortar notas anteriores.
   - **Tela Tátil Drum Machine (`SEQ64`):** toque em **`SEQ64`** (ao lado de `HOLD`) para abrir a grade tátil 4×4 com edição estilo *drum machine*: **D-Pad** navega nos 64 steps, **`A`** adiciona step, **`Y`** apaga, **`X`** alterna duração longa (`1/2/4/8/16/32`), **`B`** alterna *accent* e **`L`/`R`** (ou **`SELECT + L/R`**) muda a nota/oitava.

3. **Pads Isomórficos 8×6 via `SELECT`:**
   - Um toque rápido em **`SELECT`** (sem segurar `START` ou `L`/`R`) substitui a tela tátil pelos **48 pads arredondados (8×6)** no visual retrô com barra compacta (`OCT-`, `OCT+`, `HOLD`, `SCALE`, `KEYS`).
   - **Layout de Quartas (`+1` semitom horizontal / `+5` vertical):** em modo `CHROM` destaca tônica em *teal* (com LED âmbar), naturais em *cream* e sustenidos em *slate* (`C2–G#4`); nos modos de escala (`MAJOR`, `MINOR`, `DORIAN`, `PNT.MJ`, `PNT.MN`, `BLUES`) exibe apenas notas da escala em 3+ oitavas sem chance de nota errada.
   - Mantém intactos os combos `SELECT + L/R` (passo rápido `±8`) e `SELECT + START` (saída limpa para o TWiLight Menu++).

4. **Áudio Limpo sem Estalos / Ruído de Processamento:**
   - Cache dos 2 frames ativos da wavetable em **DTCM** zero-wait-state a cada sub-bloco de 64 amostras (`g_wt1_cur` / `g_wt2_cur` em [dsp.arm.c](source/synth/dsp.arm.c)), cortando leituras na RAM principal em 8×.
   - **SVF de 1 passada incondicionalmente estável** (`f_q14` `260..12800`), **de-clicker exponencial no voice-steal** (`declick_l/r`), **DC blocker de 13,7 Hz sem viés**, **Chorus estéreo com LFO interpolado**, **bypass de Chorus/Delay ociosos** e saturador suave `C1`.
   - **Main loop orientado a áudio:** `mmStreamUpdate()` em modo manual (`2048` amostras) chamado **antes e depois** da renderização, `chrome` superior por *dirty-flag*, LCD interno a **30 FPS** e cópia assíncrona via `dmaCopyWordsAsynch`.

---

## Auditoria & Testes Automatizados

- **Suíte detalhada ([tests/test_host.c](tests/test_host.c)):**
  - 96 presets validados quanto a `RMS > 30.0`, `Peak <= 32767` e offset DC próximo de `0`.
  - Todos os 24 presets `CAT_SEQ` (`P73–P96`) validados gerando de `3` a `12` notas distintas por tecla.
  - Teste exaustivo dos 5 modos de Arp, *latch* de 8 notas no `HOLD`, expansão automática, sequenciador de **64 steps** com preservação de cauda *ambient* em `P25 LUSH PAD`, modo **`SEQ64`**, varredura extrema dos 5 filtros (`reso=127`, `drive=100`), suavidade do Chorus, *voice-steal* sem estalo, *benchmark* de CPU e modo **Pads Isomórficos 8×6**.
- **Métricas do Binário ARM9/TWL:**
  - `dsp.arm.c.o`: **0 símbolos** de divisão em software (`__aeabi_*div*`) ou ponto flutuante (`__aeabi_f*`/`__aeabi_d*`).
  - `.itcm`: `11.632 bytes` (limite `32 KB`) | `.sbss` (DTCM): `5.432 bytes` (limite `16 KB`).
  - `ecto_ds.nds`: `357.376 bytes`, `Banner CRC 0..3 (OK)`, `Logo CRC (OK)`, `Header CRC (OK)`, `TWL flags 0x01`.

---

## Como Recompilar e Rodar os Testes

- **Pré-requisitos:** [BlocksDS / Wonderful Toolchain](https://blocksds.skylyrac.net/docs/setup/options/) para compilar a ROM `.nds`; qualquer compilador **GCC** (Linux, macOS ou Windows MSYS2 UCRT64) para a suíte de testes no host.
- **Nota para Windows / MSYS2:** GNU Make no BlocksDS não aceita espaços no caminho da pasta do projeto. Clone ou acesse o repositório por um caminho sem espaços (ou use caminho curto 8.3 no MSYS2).

```bash
# 1. Compilar a ROM NDS/DSi (BlocksDS)
source /opt/wonderful/bin/wf-env -a
make clean && make
# Gera ecto_ds.nds pronto para o cartão SD / TWiLight Menu++

# 2. Compilar e rodar a suíte completa de testes no host
mkdir -p tests/bin
gcc -O2 -Wall -Wextra -Werror -Isource tests/test_host.c source/synth/presets.c source/synth/wavetables.c source/synth/dsp.arm.c source/synth/sequencer.c source/ui/controls.c source/ui/render.arm.c -lm -o tests/bin/test_host
./tests/bin/test_host tests/bin

# 3. Regenerar headers/assets ou pranchas do manual (opcional — requer Pillow + NumPy)
python tools/gen_assets.py --all
python tools/build_manual_graphics.py
```

---

## Licença

Distribuído sob a licença **MIT**. Consulte o arquivo [LICENSE](LICENSE) para mais detalhes.
