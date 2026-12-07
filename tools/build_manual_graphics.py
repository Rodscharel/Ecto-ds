import os
import sys
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CUTOUT_PATH = os.path.join(ROOT, "assets", "dsi_xl_cutout.png")
SHOTS_DIR = os.path.join(ROOT, "docs", "screenshots")
OUT_DIR_EN = os.path.join(ROOT, "docs", "manual")
OUT_DIR_PT = os.path.join(ROOT, "docs", "manual", "pt-BR")

# Retro Editorial Field Manual Palette
PAPER_BG = (244, 243, 239)   # #F4F3EF Warm Off-White
INK = (20, 20, 20)           # #141414 Jet Black
INK_MUTED = (52, 52, 50)     # #343432 High-Contrast Dark Graphite
ACCENT_ORANGE = (240, 90, 40) # #F05A28 Retro Signal Orange
RULE_GRAY = (196, 194, 188)  # #C4C2BC Subtle Grid Rule

# Measured pixel boxes inside assets/dsi_xl_cutout.png (896 x 1200)
RAW_W, RAW_H = 896, 1200
CROP_Y0, CROP_Y1 = 135, 1085
RAW_TOP_SCR = (239, 224, 656, 544)   # inner matte glass (w=417, h=320)
RAW_BOT_SCR = (239, 668, 656, 981)   # inner matte glass (w=417, h=313)

# Outer hardware target anchors (touching outer edges of buttons/bezels cleanly)
HW_RAW = {
    "TOP_SCR_FRAME_L": (228, 300),
    "L_BUMPER": (52, 634),
    "R_BUMPER": (844, 634),
    "DPAD_L": (88, 768),
    "POWER_L": (166, 958),
    "BTN_X_T": (759, 698),
    "BTN_Y_L": (698, 757),
    "BTN_A_R": (820, 758),
    "BTN_B_R": (780, 798),
    "ABXY_R": (820, 758),
    "START_R": (722, 916),
    "SELECT_R": (722, 959),
    "HINGE_MIC": (495, 578),
}

PLATE_W, PLATE_H = 1800, 1260


def load_font(candidates, size):
    for path in candidates:
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


WIN_FONTS = os.path.join(os.environ.get("WINDIR", ""), "Fonts") if os.environ.get("WINDIR") else ""
FONT_DIRS = [d for d in (WIN_FONTS, "/usr/share/fonts/truetype/dejavu", "/System/Library/Fonts/Supplemental") if d]


def _font_paths(names):
    return [os.path.join(d, n) for d in FONT_DIRS for n in names]


F_H1 = load_font(_font_paths(["segoeuib.ttf", "arialbd.ttf", "DejaVuSans-Bold.ttf"]), 38)
F_COVER_TITLE = load_font(_font_paths(["segoeuib.ttf", "arialbd.ttf", "DejaVuSans-Bold.ttf"]), 72)
F_COVER_SUB = load_font(_font_paths(["consolab.ttf", "arialbd.ttf", "DejaVuSansMono-Bold.ttf"]), 23)
F_CALL_TITLE = load_font(_font_paths(["segoeuib.ttf", "arialbd.ttf", "DejaVuSans-Bold.ttf"]), 22)
F_CALL_BODY = load_font(_font_paths(["segoeui.ttf", "arial.ttf", "DejaVuSans.ttf"]), 18)
F_BADGE = load_font(_font_paths(["consolab.ttf", "arialbd.ttf", "DejaVuSansMono-Bold.ttf"]), 20)
F_MONO = load_font(_font_paths(["consolab.ttf", "consola.ttf", "DejaVuSansMono.ttf"]), 18)
F_MONO_SM = load_font(_font_paths(["consola.ttf", "arial.ttf", "DejaVuSansMono.ttf"]), 15)


def prepare_clean_cutout():
    """Normalize outer cutout paper background cleanly into #F4F3EF and crop tight vertically."""
    raw = Image.open(CUTOUT_PATH).convert("RGB")
    arr = np.array(raw, dtype=np.float32)

    corner = arr[6, 6]
    diff = np.abs(arr - corner).max(axis=2)
    sat = arr.max(axis=2) - arr.min(axis=2)
    lum = arr.mean(axis=2)

    paper_mask = np.clip((30.0 - diff) / 20.0, 0.0, 1.0) * np.clip((18.0 - sat) / 10.0, 0.0, 1.0)
    paper_mask *= (lum > 205.0).astype(np.float32)

    target = np.array(PAPER_BG, dtype=np.float32)
    arr = arr * (1.0 - paper_mask[..., None]) + target[None, None, :] * paper_mask[..., None]

    h, w, _ = arr.shape
    yy, xx = np.mgrid[0:h, 0:w]
    edge_dist = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy))
    border_blend = np.clip((36.0 - edge_dist) / 28.0, 0.0, 1.0)
    arr = arr * (1.0 - border_blend[..., None]) + target[None, None, :] * border_blend[..., None]

    clean = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), mode="RGB")
    return clean.crop((0, CROP_Y0, RAW_W, CROP_Y1))


class PlateBuilder:
    def __init__(self, cutout_img, scale=1.08, center_x=PLATE_W // 2, top_y=124):
        self.scale = scale
        cw, ch = cutout_img.size
        self.pw = int(round(cw * scale))
        self.ph = int(round(ch * scale))
        self.ox = center_x - self.pw // 2
        self.oy = top_y
        self.console_base = cutout_img.resize((self.pw, self.ph), Image.Resampling.LANCZOS)

        def map_box(b):
            x0, y0, x1, y1 = b
            return (
                int(round(self.ox + x0 * scale)),
                int(round(self.oy + (y0 - CROP_Y0) * scale)),
                int(round(self.ox + x1 * scale)),
                int(round(self.oy + (y1 - CROP_Y0) * scale)),
            )

        self.top_box = map_box(RAW_TOP_SCR)
        self.bot_box = map_box(RAW_BOT_SCR)

    def hw_pt(self, name):
        rx, ry = HW_RAW[name]
        return (
            int(round(self.ox + rx * self.scale)),
            int(round(self.oy + (ry - CROP_Y0) * self.scale)),
        )

    def ui_pt(self, which, ux, uy):
        x0, y0, x1, y1 = self.top_box if which == "top" else self.bot_box
        return (
            int(round(x0 + (ux / 256.0) * (x1 - x0))),
            int(round(y0 + (uy / 192.0) * (y1 - y0))),
        )

    def render_base(self, chapter_num, title, subtitle_tag, top_shot, bot_shot):
        canvas = Image.new("RGB", (PLATE_W, PLATE_H), PAPER_BG)
        canvas.paste(self.console_base, (self.ox, self.oy))

        for box, shot_name in ((self.top_box, top_shot), (self.bot_box, bot_shot)):
            x0, y0, x1, y1 = box
            draw = ImageDraw.Draw(canvas)
            draw.rectangle([x0 - 2, y0 - 2, x1 + 2, y1 + 2], fill=(10, 10, 10))
            shot = Image.open(os.path.join(SHOTS_DIR, shot_name)).convert("RGB")
            shot_fit = shot.resize((x1 - x0, y1 - y0), Image.Resampling.LANCZOS)
            canvas.paste(shot_fit, (x0, y0))

        draw = ImageDraw.Draw(canvas)
        draw.line([(48, 86), (PLATE_W - 48, 86)], fill=INK, width=2)
        draw.line([(48, PLATE_H - 54), (PLATE_W - 48, PLATE_H - 54)], fill=INK, width=2)

        for cx, cy in ((48, 86), (PLATE_W - 48, 86), (48, PLATE_H - 54), (PLATE_W - 48, PLATE_H - 54)):
            draw.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=INK)

        if chapter_num:
            draw.rectangle([48, 32, 134, 72], fill=ACCENT_ORANGE)
            draw.text((91, 52), chapter_num, font=F_BADGE, fill=(255, 255, 255), anchor="mm")
            draw.text((152, 51), title, font=F_H1, fill=INK, anchor="lm")
        else:
            draw.text((48, 51), title, font=F_H1, fill=INK, anchor="lm")

        draw.text((PLATE_W - 48, 52), subtitle_tag, font=F_MONO, fill=INK_MUTED, anchor="rm")
        draw.text((48, PLATE_H - 30), "ECTO DS // LEVEL BEAT AUDIO LAB // RETRO SYNTH INTERFACE", font=F_MONO_SM, fill=INK_MUTED, anchor="lm")
        draw.text((PLATE_W - 48, PLATE_H - 30), "NINTENDO DSi XL (TWL) FIELD MANUAL", font=F_MONO_SM, fill=INK_MUTED, anchor="rm")

        return canvas


def draw_callout(draw, num_str, title, lines, badge_x, badge_y, side, target_pt,
                 elbow_x=None, approach="horiz", lane_y=None, orange=False):
    """
    Draw editorial numbered callout with clean non-overlapping leader arrows and bounds check.
    """
    tx, ty = target_pt
    badge_size = 34
    badge_col = ACCENT_ORANGE if orange else INK

    draw.rectangle([badge_x, badge_y, badge_x + badge_size, badge_y + badge_size], fill=badge_col)
    draw.text((badge_x + badge_size // 2, badge_y + badge_size // 2), num_str,
              font=F_BADGE, fill=(255, 255, 255), anchor="mm")

    text_x = badge_x + badge_size + 14
    draw.text((text_x, badge_y + 16), title, font=F_CALL_TITLE, fill=INK, anchor="lm")
    title_bbox = draw.textbbox((text_x, badge_y + 16), title, font=F_CALL_TITLE, anchor="lm")
    if side == "right" and title_bbox[2] > PLATE_W - 36:
        raise ValueError(f"Right-side title overflow ({title_bbox[2]}px): {title}")
    if side == "left" and title_bbox[2] > 445:
        raise ValueError(f"Left-side title too wide ({title_bbox[2]}px): {title}")

    for idx, ln in enumerate(lines):
        ly = badge_y + 42 + idx * 22
        draw.text((text_x, ly), ln, font=F_CALL_BODY, fill=INK_MUTED, anchor="lm")
        lb = draw.textbbox((text_x, ly), ln, font=F_CALL_BODY, anchor="lm")
        if side == "right" and lb[2] > PLATE_W - 36:
            raise ValueError(f"Right-side body overflow ({lb[2]}px): {ln}")

    if side == "left":
        sx = min(444, title_bbox[2] + 14)
        ex = elbow_x if elbow_x is not None else 468
    else:
        sx = badge_x - 14
        ex = elbow_x if elbow_x is not None else (badge_x - 42)
    sy = badge_y + 17

    if approach == "vert_lane" and lane_y is not None:
        pts = [(sx, sy), (ex, sy), (ex, lane_y), (tx, lane_y), (tx, ty)]
        prev_pt = (tx, lane_y)
    else:
        pts = [(sx, sy), (ex, sy), (ex, ty), (tx, ty)]
        prev_pt = (ex, ty)

    draw.line(pts, fill=PAPER_BG, width=6, joint="curve")
    draw.line(pts, fill=INK, width=2)

    ang = math.atan2(ty - prev_pt[1], tx - prev_pt[0])
    ah_len = 13.0
    ah_w = 5.8
    tip = (tx, ty)
    p1 = (tx - ah_len * math.cos(ang) + ah_w * math.sin(ang), ty - ah_len * math.sin(ang) - ah_w * math.cos(ang))
    p2 = (tx - ah_len * math.cos(ang) - ah_w * math.sin(ang), ty - ah_len * math.sin(ang) + ah_w * math.cos(ang))
    draw.ellipse([tx - 5, ty - 5, tx + 5, ty + 5], fill=PAPER_BG, outline=INK, width=2)
    draw.polygon([tip, p1, p2], fill=INK)


COPY = {
    "en": {
        "cov_title": "INSTRUCTION MANUAL // V1.0",
        "cov_tag": "ECTO DS // POLYSYNTH",
        "cov_sub1": "WAVETABLE POLYSYNTH",
        "cov_sub2": "+ 64-STEP AMBIENT SEQUENCER",
        "cov_specs": [
            ("DSP ENGINE", "DUAL WAVETABLE + SUB + 5-MODE SVF"),
            ("POLYPHONY", "4 VOICES POLY / MONO · 22.05 KHZ"),
            ("PRESETS", "96 PATCHES (LEAD/BASS/PAD/PLK/PNO/SEQ)"),
            ("ARPEGGIATOR", "MULTI-NOTE + 8-NOTE HOLD LATCH"),
            ("SEQUENCER", "64 STEPS · LONG DURATION · AMBIENT"),
            ("CONTROLS", "ISOMORPHIC PADS 8x6 (SELECT) · SEQ64"),
            ("PLATFORM", "NINTENDO DSi / DSi XL (TWL MODE)"),
            ("SAFE EXIT", "HOLD [SELECT] + PRESS [START]"),
        ],
        "cov_orange_key": "SAFE EXIT",
        "f1_title": "HARDWARE & CONTROLS",
        "f1_tag": "DSi XL CHASSIS // PHYSICAL MAP",
        "f1_01": ("TOP IPS DISPLAY", ["Shows knobs, category,", "live waveform LCD, and", "64-step view in real time."]),
        "f1_02": ("L / R (BUMPERS)", ["Turns the selected knob.", "Hold [SELECT] + L/R to", "jump +/-8 or +/-1 octave."]),
        "f1_03": ("D-PAD (LEFT)", ["Selects the 4 left knobs.", "In SEQ64: moves cursor", "across 64 steps (4 pages)."]),
        "f1_04": ("POWER BUTTON", ["Turns console on or off.", "For a clean menu exit,", "press [SELECT] + [START]."]),
        "f1_05": ("MIC & STATUS LEDS", ["Wi-Fi, charge, and power", "indicators above the hinge."]),
        "f1_06": ("Y / X / A / B (RIGHT)", ["Select the 4 right knobs.", "In SEQ64: A=Add, Y=Del,", "X=Note len, B=Accent."]),
        "f1_07": ("TOUCHSCREEN (STYLUS)", ["12 synth modes, 27 keys,", "isomorphic pads 8x6, and", "SEQ64 drum machine."]),
        "f1_08": ("START & SELECT", ["START: Instant Play/Stop.", "SELECT (tap): Pads 8x6.", "SELECT + START: Exit app."]),
        "f2_title": "RETRO SYNTHESIZER",
        "f2_tag": "12 MODES // 96 PRESETS // PIANO",
        "f2_01": ("6 CATEGORIES (ALGO)", ["LEAD, BASS, PAD, PLUCK,", "PIANO, and SEQ (24 PAD &", "24 SEQ with Arpeggiator)."]),
        "f2_02": ("4 LEFT KNOBS", ["D-Pad selects: VOLUME,", "PAGE, PRESET, and ALGO.", "Use L / R to dial values."]),
        "f2_03": ("12 MODE BUTTONS", ["FX, SEL, ENV, LFO, EDIT,", "GLO, HOME, SAVE, ARP, SEQ,", "PLAY, and REC on touch."]),
        "f2_04": ("HOLD (8-NOTE LATCH)", ["Latches Arp notes: tap up", "to 8 notes in sequence.", "OCT- / OCT+ shifts octave."]),
        "f2_05": ("LIVE LCD DISPLAY", ["Shows preset, active mode,", "BPM, and 30 FPS scope", "or envelope modulation."]),
        "f2_06": ("4 RIGHT KNOBS", ["Current page parameters", "(Cutoff, Reso, Env, FX).", "Select with Y / X / A / B."]),
        "f2_07": ("SEQ64 BUTTON", ["Opens the tactile 64-step", "drum-machine sequencer", "for long ambient notes."]),
        "f2_08": ("27-KEY PIANO", ["Tap or slide glissando.", "REC writes notes; during", "PLAY transposes pattern."]),
        "f3_title": "ISOMORPHIC PADS 8x6",
        "f3_tag": "PRESS [SELECT] // 48 PADS",
        "f3_01": ("OCT- / OCT+ BAR", ["Shifts the entire pad grid", "by octaves (+/-3) for", "deep bass or high leads."]),
        "f3_02": ("HOLD (LATCH CHORDS)", ["With ARP on, stack up to", "8 amber pads to play rich", "polyphonic arpeggios."]),
        "f3_03": ("48 PADS IN FOURTHS", ["+1 semitone going right;", "+5 semitones going up.", "Teal + LED = Scale root."]),
        "f3_04": ("SCALE SELECTOR", ["Cycles: CHROM, MAJOR, MIN,", "DORIAN, PNT.MJ, PNT.MN,", "and BLUES (no wrong notes)."]),
        "f3_05": ("KEYS BUTTON (BACK)", ["Exits Pads 8x6 and restores", "the standard piano deck", "with all 12 mode keys."]),
        "f3_06": ("QUICK TAP SELECT", ["Instantly toggles between", "the standard keyboard and", "the 48-pad 8x6 grid."]),
        "f4_title": "SEQ64 SEQUENCER",
        "f4_tag": "DRUM MACHINE // AMBIENT TAILS",
        "f4_01": ("64-STEP LCD (TOP)", ["Shows page (P1/4..P4/4),", "BPM, loop L, and active", "step duration (e.g. L04)."]),
        "f4_02": ("TABS 01-16 .. 49-64", ["4 pages totaling 64 steps.", "Cyan LED tracks which", "page is playing live."]),
        "f4_03": ("LONG NOTES & TAILS", ["X4 + cyan bar (===) holds", "polyphonic sustain with", "zero ambient release cut."]),
        "f4_04": ("D-PAD (STEP CURSOR)", ["Moves amber cursor across", "64 steps, switching pages", "automatically at edges."]),
        "f4_05": ("SEQ64 TOP BAR", ["PLAY/STOP, REC, L:32 loop,", "D:4S length, CHD chord,", "and KEYS to exit grid."]),
        "f4_06": ("L / R: NOTE PITCH", ["Shifts note by semitone.", "Hold [SELECT] + L/R to", "transpose +/-1 octave."]),
        "f4_07": ("[A] ADD  /  [Y] DELETE", ["Drum-machine editing: A", "activates + previews note;", "Y clears the step clean."]),
        "f4_08": ("[X] LENGTH / [B] ACCENT", ["X cycles 1/2/4/8/16/32 len", "for long notes; B toggles", "step accent intensity."]),
    },
    "pt": {
        "cov_title": "MANUAL DE INSTRUÇÕES // V1.0",
        "cov_tag": "ECTO DS // POLYSYNTH",
        "cov_sub1": "WAVETABLE POLYSYNTH",
        "cov_sub2": "+ 64-STEP AMBIENT SEQUENCER",
        "cov_specs": [
            ("MOTOR DSP", "DUAL WAVETABLE + SUB + 5-MODE SVF"),
            ("POLIFONIA", "4 VOZES POLY / MONO · 22.05 KHZ"),
            ("PRESETS", "96 PATCHES (LEAD/BASS/PAD/PLK/PNO/SEQ)"),
            ("ARPEGGIATOR", "MULTI-NOTA + HOLD LATCH 8 NOTAS"),
            ("SEQUENCER", "64 STEPS · DURAÇÃO LONGA · AMBIENT"),
            ("CONTROLES", "PADS ISOMÓRFICOS 8x6 (SELECT) · SEQ64"),
            ("PLATAFORMA", "NINTENDO DSi / DSi XL (MODO TWL)"),
            ("SAÍDA SEGURA", "SEGURE [SELECT] + APERTE [START]"),
        ],
        "cov_orange_key": "SAÍDA SEGURA",
        "f1_title": "HARDWARE & CONTROLES",
        "f1_tag": "DSi XL CHASSIS // MAPA FÍSICO",
        "f1_01": ("TELA SUPERIOR IPS", ["Exibe knobs, categoria,", "LCD de formas de onda e", "visor 64-step em tempo real."]),
        "f1_02": ("L / R (BUMPERS)", ["Gira o knob selecionado.", "Segure [SELECT] + L/R para", "saltar +/-8 ou +/-1 oitava."]),
        "f1_03": ("D-PAD (ESQUERDA)", ["Seleciona os 4 knobs esq.", "No SEQ64: navega o cursor", "pelos 64 steps (4 páginas)."]),
        "f1_04": ("BOTÃO POWER", ["Liga e desliga o console.", "Para sair ao menu sem erro,", "use [SELECT] + [START]."]),
        "f1_05": ("MICROFONE & LEDS", ["Indicadores Wi-Fi, carga", "e energia acima da dobradiça."]),
        "f1_06": ("Y / X / A / B (DIREITA)", ["Selecionam os 4 knobs dir.", "No SEQ64: A=Add, Y=Apaga,", "X=Duração longa, B=Accent."]),
        "f1_07": ("TELA TÁTIL (STYLUS)", ["12 modos, piano 27 teclas,", "pads isomórficos 8x6 e", "drum machine SEQ64."]),
        "f1_08": ("START & SELECT", ["START: Play/Stop imediato.", "SELECT (toque): Pads 8x6.", "SELECT + START: Sai do app."]),
        "f2_title": "SINTETIZADOR RETRÔ",
        "f2_tag": "12 MODOS // 96 PRESETS // PIANO",
        "f2_01": ("6 CATEGORIAS (ALGO)", ["LEAD, BASS, PAD, PLUCK,", "PIANO e SEQ (24 cada PAD", "e SEQ com Arpeggiator)."]),
        "f2_02": ("4 KNOBS ESQUERDA", ["D-Pad escolhe: VOLUME,", "PAGE, PRESET e ALGO.", "L / R ajusta o valor."]),
        "f2_03": ("12 BOTÕES DE MODO", ["FX, SEL, ENV, LFO, EDIT,", "GLO, HOME, SAVE, ARP, SEQ,", "PLAY e REC na tela tátil."]),
        "f2_04": ("HOLD (LATCH 8 NOTAS)", ["Trava acorde no Arp: toque", "até 8 notas em sequência.", "OCT- / OCT+ muda oitava."]),
        "f2_05": ("VISOR LCD AO VIVO", ["Nome do preset, modo ativo,", "BPM e osciloscópio 30 FPS", "ou matriz de envelopes."]),
        "f2_06": ("4 KNOBS DIREITA", ["Parâmetros da página atual", "(Cutoff, Reso, Env, FX).", "Escolha com Y / X / A / B."]),
        "f2_07": ("BOTÃO SEQ64", ["Abre a tela tátil estilo", "drum machine de 64 steps", "com notas longas ambient."]),
        "f2_08": ("PIANO DE 27 TECLAS", ["Toque e deslize glissando.", "Em REC grava notas; durante", "PLAY transpõe a sequência."]),
        "f3_title": "PADS ISOMÓRFICOS 8x6",
        "f3_tag": "APERTE [SELECT] // 48 PADS",
        "f3_01": ("BARRA OCT- / OCT+", ["Desloca toda a grade em", "oitavas (+/-3) exibindo", "notas graves ou agudas."]),
        "f3_02": ("HOLD (TRAVAR ACORDES)", ["Com ARP ligado, empilhe até", "8 pads em âmbar para criar", "arpejos polifônicos longos."]),
        "f3_03": ("48 PADS EM QUARTAS", ["+1 semitom para direita;", "+5 semitons para cima.", "Teal+LED = Tônica da escala."]),
        "f3_04": ("SELETOR DE ESCALA", ["Cicla: CHROM, MAJOR, MINOR,", "DORIAN, PNT.MJ, PNT.MN e", "BLUES (sem nota errada)."]),
        "f3_05": ("BOTÃO KEYS (VOLTAR)", ["Sai dos Pads 8x6 e restaura", "o teclado piano com os", "12 botões de modo."]),
        "f3_06": ("TOQUE RÁPIDO SELECT", ["Alterna instantaneamente", "entre o piano normal e os", "48 pads isomórficos 8x6."]),
        "f4_title": "SEQUENCIADOR SEQ64",
        "f4_tag": "DRUM MACHINE // AMBIENT TAILS",
        "f4_01": ("VISOR 64-STEP (TOPO)", ["Exibe página (P1/4..P4/4),", "BPM, tamanho L e duração", "do step selecionado (L04)."]),
        "f4_02": ("ABAS 01-16 .. 49-64", ["4 páginas somando 64 steps.", "O LED ciano mostra em qual", "página o playhead toca."]),
        "f4_03": ("NOTAS LONGAS & TAILS", ["X4 + faixa ciano (===) cria", "sustentação polifônica sem", "cortar o release ambient!"]),
        "f4_04": ("D-PAD (NAVEGAR STEPS)", ["Move o cursor âmbar pelos", "64 steps e troca de página", "automaticamente nas bordas."]),
        "f4_05": ("BARRA SEQ64 (TOPO)", ["PLAY/STOP, REC, L:32 loop,", "D:4S duração, CHD acorde", "e KEYS para sair da grade."]),
        "f4_06": ("L / R: ALTURA DA NOTA", ["Muda nota por semitom.", "Segure [SELECT] + L/R para", "subir/descer +/-1 oitava."]),
        "f4_07": ("[A] ADD  /  [Y] APAGAR", ["Edição direta como drum", "machine: A ativa + toca", "preview; Y limpa o step."]),
        "f4_08": ("[X] DURAÇÃO / [B] ACCENT", ["X cicla 1/2/4/8/16/32 steps", "para notas longas; B liga ou", "desliga acento do step."]),
    },
}


def build_lang(lang, out_dir, cutout):
    c = COPY[lang]
    os.makedirs(out_dir, exist_ok=True)
    pb = PlateBuilder(cutout, scale=1.08, center_x=PLATE_W // 2, top_y=124)

    # FIG 00: COVER PLATE
    pb_cov = PlateBuilder(cutout, scale=1.10, center_x=1230, top_y=114)
    img0 = pb_cov.render_base("", c["cov_title"], c["cov_tag"], "splash_top.png", "splash_bot.png")
    d0 = ImageDraw.Draw(img0)
    d0.rectangle([52, 210, 206, 250], fill=ACCENT_ORANGE)
    d0.text((129, 230), "LEVEL BEAT", font=F_BADGE, fill=(255, 255, 255), anchor="mm")
    d0.text((48, 325), "ECTO DS", font=F_COVER_TITLE, fill=INK, anchor="lm")
    d0.text((52, 392), c["cov_sub1"], font=F_COVER_SUB, fill=INK, anchor="lm")
    d0.text((52, 426), c["cov_sub2"], font=F_COVER_SUB, fill=INK_MUTED, anchor="lm")
    d0.line([(52, 470), (660, 470)], fill=INK, width=3)

    sy = 515
    for k, v in c["cov_specs"]:
        d0.line([(52, sy + 36), (660, sy + 36)], fill=RULE_GRAY, width=1)
        d0.text((52, sy + 16), k, font=F_BADGE, fill=ACCENT_ORANGE if k == c["cov_orange_key"] else INK, anchor="lm")
        d0.text((238, sy + 16), v, font=F_MONO, fill=INK_MUTED, anchor="lm")
        sy += 48
    img0.save(os.path.join(out_dir, "fig_00_cover.png"))

    # FIG 01: HARDWARE & PHYSICAL CONTROLS
    img1 = pb.render_base("01.0", c["f1_title"], c["f1_tag"], "top_home.png", "bot_home.png")
    d1 = ImageDraw.Draw(img1)
    draw_callout(d1, "01", *c["f1_01"], 48, 220, "left", pb.hw_pt("TOP_SCR_FRAME_L"), elbow_x=500)
    draw_callout(d1, "02", *c["f1_02"], 48, 430, "left", pb.hw_pt("L_BUMPER"), elbow_x=435, orange=True)
    draw_callout(d1, "03", *c["f1_03"], 48, 650, "left", pb.hw_pt("DPAD_L"), elbow_x=442)
    draw_callout(d1, "04", *c["f1_04"], 48, 880, "left", pb.hw_pt("POWER_L"), elbow_x=462)

    draw_callout(d1, "05", *c["f1_05"], 1330, 220, "right", pb.hw_pt("HINGE_MIC"), elbow_x=1140)
    draw_callout(d1, "06", *c["f1_06"], 1330, 450, "right", pb.hw_pt("ABXY_R"), elbow_x=1305, orange=True)
    draw_callout(d1, "07", *c["f1_07"], 1330, 695, "right", pb.ui_pt("bot", 224, 152),
                 elbow_x=1225, approach="vert_lane", lane_y=pb.ui_pt("bot", 224, 182)[1])
    draw_callout(d1, "08", *c["f1_08"], 1330, 915, "right", pb.hw_pt("SELECT_R"), elbow_x=1260, orange=True)
    img1.save(os.path.join(out_dir, "fig_01_overview.png"))

    # FIG 02: RETRO SYNTH DECK & KEYBOARD
    img2 = pb.render_base("02.0", c["f2_title"], c["f2_tag"], "top_home.png", "bot_home.png")
    d2 = ImageDraw.Draw(img2)
    draw_callout(d2, "01", *c["f2_01"], 48, 175, "left", pb.ui_pt("top", 22, 2),
                 elbow_x=520, approach="vert_lane", lane_y=pb.top_box[1] - 12)
    draw_callout(d2, "02", *c["f2_02"], 48, 370, "left", pb.ui_pt("top", 3, 102), elbow_x=535)
    draw_callout(d2, "03", *c["f2_03"], 48, 635, "left", pb.ui_pt("bot", 3, 48), elbow_x=520, orange=True)
    draw_callout(d2, "04", *c["f2_04"], 48, 860, "left", pb.ui_pt("bot", 95, 92),
                 elbow_x=515, approach="vert_lane", lane_y=pb.ui_pt("bot", 95, 95)[1])

    draw_callout(d2, "05", *c["f2_05"], 1330, 175, "right", pb.ui_pt("top", 252, 82), elbow_x=1265)
    draw_callout(d2, "06", *c["f2_06"], 1330, 395, "right", pb.ui_pt("top", 252, 168), elbow_x=1275, orange=True)
    draw_callout(d2, "07", *c["f2_07"], 1330, 650, "right", pb.ui_pt("bot", 160, 92),
                 elbow_x=1245, approach="vert_lane", lane_y=pb.ui_pt("bot", 160, 95)[1], orange=True)
    draw_callout(d2, "08", *c["f2_08"], 1330, 875, "right", pb.ui_pt("bot", 225, 160), elbow_x=1260)
    img2.save(os.path.join(out_dir, "fig_02_synth_deck.png"))

    # FIG 03: ISOMORPHIC 8x6 PAD GRID
    img3 = pb.render_base("03.0", c["f3_title"], c["f3_tag"], "top_home.png", "bot_pads.png")
    d3 = ImageDraw.Draw(img3)
    draw_callout(d3, "01", *c["f3_01"], 48, 225, "left", pb.ui_pt("bot", 22, 2),
                 elbow_x=520, approach="vert_lane", lane_y=pb.bot_box[1] - 14)
    draw_callout(d3, "02", *c["f3_02"], 48, 480, "left", pb.ui_pt("bot", 97, 2),
                 elbow_x=500, approach="vert_lane", lane_y=pb.bot_box[1] - 26, orange=True)
    draw_callout(d3, "03", *c["f3_03"], 48, 745, "left", pb.ui_pt("bot", 6, 108), elbow_x=515, orange=True)

    draw_callout(d3, "04", *c["f3_04"], 1330, 225, "right", pb.ui_pt("bot", 160, 2),
                 elbow_x=1255, approach="vert_lane", lane_y=pb.bot_box[1] - 26, orange=True)
    draw_callout(d3, "05", *c["f3_05"], 1330, 480, "right", pb.ui_pt("bot", 228, 2),
                 elbow_x=1275, approach="vert_lane", lane_y=pb.bot_box[1] - 14)
    draw_callout(d3, "06", *c["f3_06"], 1330, 770, "right", pb.hw_pt("SELECT_R"), elbow_x=1260, orange=True)
    img3.save(os.path.join(out_dir, "fig_03_isomorphic_pads.png"))

    # FIG 04: SEQ64 DRUM MACHINE & AMBIENT LONG NOTES
    img4 = pb.render_base("04.0", c["f4_title"], c["f4_tag"], "top_seq64.png", "bot_seq64.png")
    d4 = ImageDraw.Draw(img4)
    draw_callout(d4, "01", *c["f4_01"], 48, 175, "left", pb.ui_pt("top", 66, 36), elbow_x=520)
    draw_callout(d4, "02", *c["f4_02"], 48, 415, "left", pb.ui_pt("bot", 3, 32), elbow_x=535)
    draw_callout(d4, "03", *c["f4_03"], 48, 650, "left", pb.ui_pt("bot", 90, 71),
                 elbow_x=505, approach="vert_lane", lane_y=pb.ui_pt("bot", 90, 73)[1], orange=True)
    draw_callout(d4, "04", *c["f4_04"], 48, 880, "left", pb.hw_pt("DPAD_L"), elbow_x=470)

    draw_callout(d4, "05", *c["f4_05"], 1375, 175, "right", pb.ui_pt("bot", 148, 2),
                 elbow_x=1210, approach="vert_lane", lane_y=pb.bot_box[1] - 14)
    draw_callout(d4, "06", *c["f4_06"], 1375, 430, "right", pb.hw_pt("R_BUMPER"), elbow_x=1344)
    draw_callout(d4, "07", *c["f4_07"], 1375, 665, "right", pb.hw_pt("BTN_A_R"), elbow_x=1326, orange=True)
    draw_callout(d4, "08", *c["f4_08"], 1375, 885, "right", pb.hw_pt("BTN_B_R"), elbow_x=1286, orange=True)
    img4.save(os.path.join(out_dir, "fig_04_seq64_drum.png"))

    print(f"Generated 5 illustrated manual plates [{lang}] in {out_dir}")


def build_all():
    cutout = prepare_clean_cutout()
    build_lang("en", OUT_DIR_EN, cutout)
    if "--all-langs" in sys.argv or "--pt" in sys.argv:
        build_lang("pt", OUT_DIR_PT, cutout)


if __name__ == "__main__":
    build_all()
