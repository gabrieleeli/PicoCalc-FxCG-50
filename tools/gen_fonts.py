#!/usr/bin/env python3
"""Generate the embedded bitmap fonts used by the PicoCalc FX firmware.

Sources (both licence-compatible with this GPL-3.0 project):
  * Spleen 6x12 (BSD-2-Clause, Frederic Cambus)  -> font::Small
  * GNU Unifont 8x16 (GPL-2.0-or-later)           -> font::Medium

Usage: python3 tools/gen_fonts.py SPLEEN_6x12.bdf UNIFONT.otf > src/font_data.cpp
       python3 tools/gen_fonts.py --from-cpp src/font_data.cpp > font_data.new.cpp
Glyphs are stored row-major, one byte per row, MSB = leftmost pixel.

v1.22.1: i glifi di PLUS_ONLY (CONVERSION e costanti fisiche, solo Pimoroni Pico
Plus 2 W) sono emessi dentro `#if FXAI_BOARD_PICO_PLUS_2W`: sul Raspberry Pi
Pico 2 W congelato le tabelle restano byte per byte quelle della v1.16.0.
--from-cpp rigenera il sorgente dai glifi gia' incorporati in font_data.cpp
(quando i font BDF/OTF non sono disponibili) piu' MANUAL_GLYPHS.
"""
import sys

# Glifi disegnati dal progetto (righe dall'alto, MSB = pixel a sinistra), usati al
# posto di quelli dei font: U+231F (⌟, frazioni della modalita' Line, v1.11.0).
MANUAL_GLYPHS = {
    'small': {0x231F: [0x00, 0x00, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0xF8, 0x00, 0x00, 0x00],
              # v1.12.0: ◢ (comando di visualizzazione), ʳ ᵍ (suffissi angolari), ′ ″ (DMS),
              # ŷ, x̂ (U+E000), Å (unita' di CONVERT)
              0x25E2: [0, 0, 0, 0x04, 0x0C, 0x1C, 0x3C, 0x7C, 0xFC, 0, 0, 0],
              0x02B3: [0, 0xB0, 0xC0, 0x80, 0x80, 0, 0, 0, 0, 0, 0, 0],
              0x1D4D: [0, 0x70, 0x90, 0x70, 0x10, 0x60, 0, 0, 0, 0, 0, 0],
              0x2032: [0, 0x20, 0x20, 0x40, 0, 0, 0, 0, 0, 0, 0, 0],
              0x2033: [0, 0x50, 0x50, 0xA0, 0, 0, 0, 0, 0, 0, 0, 0],
              0x0177: [32, 80, 0, 136, 136, 136, 136, 136, 120, 8, 8, 240],
              0xE000: [32, 80, 0, 136, 136, 112, 112, 136, 136, 0, 0, 0],
              0x00C5: [32, 112, 136, 136, 136, 248, 136, 136, 136, 0, 0, 0],
              # x̄ e ȳ (U+E001, U+E002) per VARS STAT e Statistics
              0xE001: [0, 248, 0, 136, 136, 112, 112, 136, 136, 0, 0, 0],
              0xE002: [0, 248, 0, 136, 136, 136, 136, 136, 120, 8, 8, 240],
              # v1.22.1 (solo Plus, PLUS_ONLY): ø ħ ‰ ⇄ (CONVERSION); ₕ ₖ ₘ ₙ ₚ ⊕ ☉ (costanti fisiche)
              0x00F8: [0, 0, 0, 116, 152, 168, 168, 200, 240, 128, 0, 0],
              0x0127: [0, 128, 224, 128, 240, 136, 136, 136, 136, 0, 0, 0],
              0x2030: [0, 136, 144, 16, 32, 32, 64, 168, 40, 0, 0, 0],
              0x21C4: [0, 0, 16, 248, 16, 0, 64, 248, 64, 0, 0, 0],
              0x2095: [0, 0, 0, 0, 0, 0x40, 0x40, 0x70, 0x48, 0x48, 0, 0],
              0x2096: [0, 0, 0, 0, 0, 0x40, 0x50, 0x60, 0x50, 0x48, 0, 0],
              0x2098: [0, 0, 0, 0, 0, 0, 0xF0, 0xA8, 0xA8, 0xA8, 0, 0],
              0x2099: [0, 0, 0, 0, 0, 0, 0x70, 0x48, 0x48, 0x48, 0, 0],
              0x209A: [0, 0, 0, 0, 0, 0, 0x70, 0x48, 0x70, 0x40, 0x40, 0],
              0x2295: [0, 0, 0, 0x70, 0xA8, 0xF8, 0xA8, 0x70, 0, 0, 0, 0],
              0x2609: [0, 0, 0, 0x70, 0x88, 0xA8, 0x88, 0x70, 0, 0, 0, 0]},
    'medium': {0x231F: [0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0xFC, 0x00, 0x00, 0x00],
               0x25E2: [0, 0, 0, 0, 0, 1, 3, 7, 15, 31, 63, 127, 255, 0, 0, 0],
               0x02B3: [0, 0, 88, 96, 64, 64, 64, 0, 0, 0, 0, 0, 0, 0, 0, 0],
               0x1D4D: [0, 0, 56, 72, 72, 56, 8, 48, 0, 0, 0, 0, 0, 0, 0, 0],
               0x2032: [0, 0, 16, 16, 32, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
               0x2033: [0, 0, 36, 36, 72, 72, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
               0x0177: [0, 0, 0, 16, 40, 0, 66, 66, 66, 66, 66, 38, 26, 2, 2, 60],
               0xE000: [0, 0, 0, 16, 40, 0, 66, 66, 36, 24, 24, 36, 66, 66, 0, 0],
               0x00C5: [0, 16, 40, 16, 24, 36, 36, 66, 66, 126, 66, 66, 66, 66, 0, 0],
               0xE001: [0, 0, 0, 0, 126, 0, 66, 66, 36, 24, 24, 36, 66, 66, 0, 0],
               0xE002: [0, 0, 0, 0, 126, 0, 66, 66, 66, 66, 66, 38, 26, 2, 2, 60],
               # v1.22.1 (solo Plus, PLUS_ONLY): ø ħ ‰ ⇄ (CONVERSION); ₕ ₖ ₘ ₙ ₚ ⊕ ☉ (costanti fisiche)
               0x00F8: [0, 0, 0, 0, 0, 2, 60, 70, 74, 74, 82, 82, 98, 60, 64, 0],
               0x0127: [0, 0, 0, 64, 240, 64, 92, 98, 66, 66, 66, 66, 66, 66, 0, 0],
               0x2030: [0, 0, 0, 0, 97, 146, 100, 8, 16, 32, 64, 128, 0, 72, 180, 72],
               0x21C4: [0, 0, 0, 0, 2, 1, 255, 1, 2, 0, 64, 128, 255, 128, 64, 0],
               0x2095: [0, 0, 0, 0, 0, 0, 0, 0, 0x40, 0x40, 0x78, 0x44, 0x44, 0x44, 0x44, 0],
               0x2096: [0, 0, 0, 0, 0, 0, 0, 0, 0x40, 0x40, 0x48, 0x50, 0x60, 0x50, 0x48, 0],
               0x2098: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x78, 0x54, 0x54, 0x54, 0x54, 0],
               0x2099: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x78, 0x44, 0x44, 0x44, 0x44, 0],
               0x209A: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x78, 0x44, 0x44, 0x78, 0x40, 0x40],
               0x2295: [0, 0, 0, 0, 0, 0x1C, 0x2A, 0x49, 0x7F, 0x49, 0x2A, 0x1C, 0, 0, 0, 0],
               0x2609: [0, 0, 0, 0, 0x3C, 0x42, 0x81, 0x99, 0x99, 0x81, 0x42, 0x3C, 0, 0, 0, 0]},
}
# v1.22.1: glifi solo della Pimoroni Pico Plus 2 W (dai branch di CONVERSION e delle
# costanti fisiche della v1.14.0, uniti senza doppioni: ħ e' quello di CONVERSION,
# allineato alla h di Spleen nella faccia piccola; nella media i due branch coincidevano).
PLUS_ONLY = {0x00F8, 0x0127, 0x2030, 0x21C4, 0x2095, 0x2096, 0x2098, 0x2099, 0x209A, 0x2295, 0x2609}

# Code points required by the UI and the math renderer.
def wanted():
    cps = list(range(0x20, 0x7F))
    cps += [0xB0, 0xB1, 0xB2, 0xB3, 0xB5, 0xB7, 0xB9, 0xBC, 0xBD, 0xBE, 0xD7, 0xF7,
            0xE0, 0xE8, 0xE9, 0xEC, 0xF2, 0xF9, 0xC0, 0xC8, 0xC9, 0xAC, 0xAB, 0xBB]
    cps += list(range(0x391, 0x3A2)) + list(range(0x3A3, 0x3AA))      # Greek capitals
    cps += list(range(0x3B1, 0x3CA))                                  # Greek small
    cps += [0x2070, 0x207F, 0x2074, 0x2075, 0x2076, 0x2077, 0x2078, 0x2079, 0x207A, 0x207B,
            0x2080, 0x2081, 0x2082, 0x2083, 0x2084, 0x2085, 0x2086, 0x2087, 0x2088,
            0x2089, 0x2090, 0x2091]                                   # super/subscripts
    cps += [0x2190, 0x2191, 0x2192, 0x2193, 0x2194, 0x21D2, 0x21D4,   # arrows
            0x2202, 0x2206, 0x2207, 0x2208, 0x2211, 0x2212, 0x221A, 0x221B, 0x221C,
            0x221E, 0x2220, 0x2229, 0x222A, 0x222B, 0x2248, 0x2260, 0x2264, 0x2265,
            0x2205, 0x2026, 0x2022, 0x2713, 0x2717, 0x2102, 0x211D, 0x2115, 0x2124,
            0x25A0, 0x25A1, 0x25B2, 0x25B6, 0x25BC, 0x25C0, 0x25CF, 0x25CB, 0x2588,
            0x2592, 0x2500, 0x2502, 0x250C, 0x2510, 0x2514, 0x2518, 0x23CE, 0x231F,
            0x25E2, 0x02B3, 0x1D4D, 0x2032, 0x2033, 0x0177, 0xE000, 0x00C5, 0xE001, 0xE002]
    cps += sorted(PLUS_ONLY)                                          # v1.22.1, solo Plus
    return sorted(set(cps))

def parse_bdf(path):
    glyphs, cur, bitmap, in_bitmap = {}, None, [], False
    width = height = 0; ascent = 0
    for line in open(path, encoding='latin-1'):
        p = line.split()
        if not p: continue
        if p[0] == 'FONTBOUNDINGBOX': width, height = int(p[1]), int(p[2])
        elif p[0] == 'FONT_ASCENT': ascent = int(p[1])
        elif p[0] == 'ENCODING': cur = int(p[1])
        elif p[0] == 'BITMAP': in_bitmap, bitmap = True, []
        elif p[0] == 'ENDCHAR':
            if cur is not None and cur >= 0:
                glyphs[cur] = [int(r, 16) for r in bitmap]
            in_bitmap = False; cur = None
        elif in_bitmap: bitmap.append(p[0])
    # Spleen 6x12 stores each row as a single hex byte (MSB = leftmost pixel).
    return width, height, ascent, glyphs

def render_unifont(path, cps):
    from PIL import Image, ImageDraw, ImageFont
    f = ImageFont.truetype(path, 16)
    out = {}
    for cp in cps:
        ch = chr(cp)
        if f.getlength(ch) != 8: continue           # keep single-width glyphs only
        img = Image.new('1', (8, 16), 0)
        d = ImageDraw.Draw(img); d.fontmode = '1'
        d.text((0, 0), ch, font=f, fill=1)
        rows = []
        for y in range(16):
            v = 0
            for x in range(8):
                if img.getpixel((x, y)): v |= 0x80 >> x
            rows.append(v)
        if cp != 0x20 and not any(rows): continue    # glyph missing in font
        out[cp] = rows
    return out

def downscale(rows16):
    """Area-resample an 8x16 Unifont glyph to 6x12, mapping the Unifont baseline
    (row 14) onto the Spleen 6x12 baseline (row 9)."""
    out = []
    for ty in range(12):
        y0 = ty * 16 / 12 + 2.0
        y1 = (ty + 1) * 16 / 12 + 2.0
        v = 0
        for tx in range(6):
            x0, x1 = tx * 8 / 6, (tx + 1) * 8 / 6
            cov = area = 0.0
            sy = int(y0)
            while sy < y1:
                hy = min(y1, sy + 1) - max(y0, sy)
                sx = int(x0)
                while sx < x1:
                    hx = min(x1, sx + 1) - max(x0, sx)
                    on = 0 <= sy < 16 and (rows16[sy] >> (7 - sx)) & 1
                    cov += hx * hy * on; area += hx * hy
                    sx += 1
                sy += 1
            if area and cov / area >= 0.34:
                v |= 0x80 >> tx
        out.append(v)
    return out

def emit(name, width, height, baseline, glyphs, cps):
    cps = [c for c in cps if c in glyphs]
    base = [c for c in cps if c not in PLUS_ONLY]
    plus = [c for c in cps if c in PLUS_ONLY]
    guard_on, guard_off = '#if FXAI_BOARD_PICO_PLUS_2W', '#endif'
    lines = [f'static const std::uint8_t {name}Bits[] = {{']
    for c in cps:
        rows = glyphs[c]
        rows = (rows + [0] * height)[:height]
        row = '    ' + ','.join(f'0x{r:02X}' for r in rows) + f',  // U+{c:04X}'
        lines += [guard_on, row, guard_off] if c in PLUS_ONLY else [row]
    lines.append('};')
    lines.append(f'static const std::uint32_t {name}Codepoints[] = {{')
    # Le righe da 10 dei codici della base restano quelle di sempre; i codici solo
    # Plus si inseriscono al loro posto (ordine crescente, ricerca binaria).
    pending = list(plus)
    def flush(part):
        if part: lines.append('    ' + ','.join(f'0x{c:04X}' for c in part) + ',')
    for i in range(0, len(base), 10):
        part = []
        for c in base[i:i + 10]:
            while pending and pending[0] < c:
                flush(part); part = []
                lines += [guard_on, f'    0x{pending.pop(0):04X},', guard_off]
            part.append(c)
        flush(part)
    for c in pending:
        lines += [guard_on, f'    0x{c:04X},', guard_off]
    lines.append('};')
    # Blocchi solo Plus consecutivi in un solo #if.
    merged = []
    for l in lines:
        if l == guard_on and merged and merged[-1] == guard_off: merged.pop()
        else: merged.append(l)
    lines = merged
    count = f'sizeof({name}Codepoints) / sizeof({name}Codepoints[0])' if plus else str(len(cps))
    lines.append(f'const BitmapFont {name}{{{width},{height},{baseline},{name}Codepoints,{name}Bits,{count}}};')
    return '\n'.join(lines), cps

def parse_cpp(path):
    """Glifi gia' incorporati in font_data.cpp (righe '0x..,  // U+XXXX' delle due facce)."""
    import re
    faces, cur = {'small': {}, 'medium': {}}, None
    for line in open(path, encoding='utf-8'):
        if 'kSmallBits[]' in line: cur = 'small'
        elif 'kMediumBits[]' in line: cur = 'medium'
        elif line.startswith('};'): cur = None
        elif cur:
            m = re.match(r'\s*((?:0x[0-9A-F]{2},)+)\s*// U\+([0-9A-F]{4,5})', line)
            if m: faces[cur][int(m.group(2), 16)] = [int(x, 16) for x in m.group(1).rstrip(',').split(',')]
    return faces['small'], faces['medium']

def write_source(small, medium, cps, w=6, h=12, ascent=9):
    s_src, s_cps = emit('kSmall', w, h, ascent, small, cps)
    m_src, m_cps = emit('kMedium', 8, 16, 14, medium, cps)
    print('// Generated by tools/gen_fonts.py - do not edit by hand.')
    print('// Small: Spleen 6x12 (BSD-2-Clause, (c) Frederic Cambus); symbols missing from Spleen')
    print('//        are area-resampled from GNU Unifont.')
    print('// Medium: GNU Unifont 8x16 (GPL-2.0-or-later, (c) Roman Czyborra, Paul Hardy et al.).')
    print("// U+231F (⌟, frazioni della modalita' Line, v1.11.0) e' disegnato dal progetto (MANUAL_GLYPHS).")
    print('// v1.12.0: U+25E2 ◢, U+02B3 ʳ, U+1D4D ᵍ, U+2032 ′, U+2033 ″, U+0177 ŷ, U+00C5 Å, U+E000 (x̂), U+E001 (x̄), U+E002 (ȳ)')
    print('//          disegnati dal progetto (MANUAL_GLYPHS).')
    print('// v1.22.1 (solo Pimoroni Pico Plus 2 W, PLUS_ONLY): U+00F8 ø, U+0127 ħ, U+2030 ‰, U+21C4 ⇄ (CONVERSION),')
    print('//          U+2095 ₕ, U+2096 ₖ, U+2098 ₘ, U+2099 ₙ, U+209A ₚ, U+2295 ⊕, U+2609 ☉ (costanti fisiche)')
    print('//          disegnati dal progetto (MANUAL_GLYPHS).')
    print('#include "font_renderer.hpp"')
    print('#include <cstdint>')
    print('namespace font {')
    print(s_src); print(m_src)
    print('} // namespace font')
    missing_s = [hex(c) for c in cps if c not in s_cps]
    missing_m = [hex(c) for c in cps if c not in m_cps]
    print(f'small: {len(s_cps)} glyphs, missing {len(missing_s)}', file=sys.stderr)
    print(f'medium: {len(m_cps)} glyphs, missing {missing_m}', file=sys.stderr)

def main():
    cps = wanted()
    if sys.argv[1] == '--from-cpp':
        small, medium = parse_cpp(sys.argv[2])
        # Solo i codici gia' incorporati o disegnati dal progetto.
        cps = [c for c in cps if c in small or c in medium or c in MANUAL_GLYPHS['small']]
        small.update(MANUAL_GLYPHS['small'])
        medium.update(MANUAL_GLYPHS['medium'])
        write_source(small, medium, cps)
        return
    bdf, otf = sys.argv[1], sys.argv[2]
    w, h, ascent, small = parse_bdf(bdf)
    # Spleen 6x12 rows are 8-bit wide already (one hex byte per row).
    medium = render_unifont(otf, cps)
    # Fill symbols missing from Spleen 6x12 with resampled Unifont glyphs.
    for c in cps:
        if c not in small and c in medium and c > 0x7E:
            small[c] = downscale(medium[c])
    small.update(MANUAL_GLYPHS['small'])
    medium.update(MANUAL_GLYPHS['medium'])
    write_source(small, medium, cps, w, h, ascent)

if __name__ == '__main__':
    main()
