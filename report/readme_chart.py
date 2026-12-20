"""Draws report/languages-light.svg and report/languages-dark.svg, the README chart, from
results/results.json (written by report/gen.py). For each program, five columns give the speed of
onda, of the best Cmajor engine, of YDSP, of the hand-written C++ port and of the Flow port relative
to the best Faust build (the x1 baseline): up, faster than Faust; down, slower. Strict IEEE above, fast-math below."""
import json, math, sys

B = sys.argv[1]
R = json.load(open(f"{B}/results/results.json"))

CATS = [('Oscillators and sources', ['sine', 'fm_pad', 'additive64', 'noise', 'bubble', 'virtual_analog']),
        ('Nonlinearities and dynamics', ['tanh_drive', 'distortion', 'compressor', 'noise_gate', 'exciter']),
        ('Filters', ['biquad8', 'peq10', 'svf_mod', 'fir32c', 'crybaby', 'moog_vcf', 'diode_ladder', 'filter_bank']),
        ('Modulation and pitch', ['phaser', 'flanger', 'pitch_shifter', 'autopan']),
        ('Spatialization and mixing', ['hoa_decoder_x', 'mixer16_x', 'hoa_octo']),
        ('Delays and reverbs', ['freeverb', 'fdn8', 'diffuser32', 'zita_rev', 'dattorro', 'greyhole', 'tapiir']),
        ('Physical models', ['clarinet', 'violin', 'frenchbell', 'karplus', 'flute'])]
NAMES = {'hoa_decoder_x': 'hoa_decoder', 'mixer16_x': 'mixer16'}
IEEE = ['cpp-scal-ieee', 'cpp-vec-ieee', 'ocpp-ieee', 'ocpp48-ieee']
FAST = ['cpp-scal-fm', 'cpp-vec-fm', 'cpp-vec-acc', 'llvm-scal', 'llvm-vec', 'llvm48', 'ocpp-fm', 'best-fm', 'best48-fm']
best = lambda r, ks: min(r[k] for k in ks if k in r)
progs = [n for _, ns in CATS for n in ns]
FONT = "-apple-system, BlinkMacSystemFont, 'Segoe UI', Helvetica, Arial, sans-serif"

CMAJ_S, CMAJ_F = ['cmaj-cpp-ieee', 'cmaj-jit'], ['cmaj-cpp-fm', 'cmaj-jit-fm']
LANGS = [('onda', 'onda'), ('cmaj', 'Cmajor'), ('ydsp', 'YDSP'), ('cxx', 'C++'), ('flow', 'Flow')]   # fixed order, left to right in each group
L_THEMES = {  # categorical slots 1-5 of the dataviz reference palette, validated on adjacent pairs (fixed column order) in both modes
    'light': dict(bg='#ffffff', ink='#1f2328', ink2='#59636e', grid='#d1d9e0', one='#59636e', band='#f6f8fa',
                  onda='#2a78d6', cmaj='#eb6834', ydsp='#1baf7a', cxx='#eda100', flow='#ee7fac'),
    'dark': dict(bg='#0d1117', ink='#f0f6fc', ink2='#9198a1', grid='#3d444d', one='#9198a1', band='#161b22',
                 onda='#3987e5', cmaj='#d95926', ydsp='#199e70', cxx='#c98500', flow='#e24d8b'),
}


def lang_ratios(n):
    r = R[n]
    return {'s': {'onda': best(r, IEEE) / r['onda'], 'cmaj': best(r, IEEE) / best(r, CMAJ_S), 'ydsp': best(r, IEEE) / r['ydsp'], 'cxx': best(r, IEEE) / r['cxx-ieee'],
                  'flow': best(r, IEEE) / r['flow-ieee']},
            'f': {'onda': best(r, FAST) / r['onda-fm'], 'cmaj': best(r, FAST) / best(r, CMAJ_F), 'ydsp': best(r, FAST) / r['ydsp-fm'], 'cxx': best(r, FAST) / r['cxx-fm'],
                  'flow': best(r, FAST) / r['flow-fm']}}


LD = {n: lang_ratios(n) for n in progs}
LGEO = {c: {k: math.exp(sum(math.log(LD[n][c][k]) for n in progs) / len(progs)) for k, _ in LANGS} for c in ('s', 'f')}
L_LO, L_HI = math.log(0.1), math.log(4.5)
L_TICKS = [(0.125, '×⅛'), (0.25, '×¼'), (0.5, '×½'), (1, '×1'), (2, '×2'), (4, '×4')]
CAT_SHORT = {'Oscillators and sources': 'SOURCES', 'Nonlinearities and dynamics': 'DYNAMICS', 'Filters': 'FILTERS',
             'Modulation and pitch': 'MODULATION', 'Spatialization and mixing': 'SPATIAL', 'Delays and reverbs': 'REVERBS',
             'Physical models': 'PHYSICAL MODELS'}
L_W, L_PLOTL, L_PLOTR = 1100, 64, 1076      # plot area, left axis labels before it
L_PH, L_LABH, L_TOP = 190, 96, 128       # panel height, room for the rotated program names, first panel top
BAR, BGAP, CATGAP = 7, 1, 14              # column width, gap between the columns of a group, gap between categories
ROWS = [[0, 1, 2], [3, 4, 5, 6]]          # categories on each panel row of a contract; the mean ends the last row


def layout(cats, with_geo, slot, gw):
    """x positions of the groups of one panel row: categories, then the geometric mean if asked."""
    groups, x = [], L_PLOTL + 10
    for cat, ns in cats:
        x0 = x
        for n in ns:
            groups.append((n, x + (slot - gw) / 2)); x += slot
        groups.append(('|cat', (x0, x, cat))); x += CATGAP
    if with_geo:
        groups.append(('|geo', x + (slot - gw) / 2))
    return groups


def svg_languages(theme):
    t = L_THEMES[theme]
    gw = len(LANGS) * BAR + (len(LANGS) - 1) * BGAP
    rows_cats = [[CATS[i] for i in r] for r in ROWS]
    last = len(rows_cats) - 1
    # one column width for every row, set by the fullest row (its programs, categories and the mean)
    slot = min((L_PLOTR - L_PLOTL - 20 - CATGAP * len(c) - gw * (i == last)) / (sum(len(ns) for _, ns in c) + (i == last))
               for i, c in enumerate(rows_cats))
    panels = [(key, title, i) for key, title in (('s', 'Strict IEEE'), ('f', 'fast-math')) for i in range(len(rows_cats))]
    H = L_TOP + len(panels) * (L_PH + L_LABH) + 40
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {L_W} {H}" width="{L_W}" height="{H}" font-family="{FONT}">',
           f'<rect width="{L_W}" height="{H}" fill="{t["bg"]}"/>',
           f'<text x="24" y="34" font-size="19" font-weight="600" fill="{t["ink"]}">onda, Cmajor, YDSP, C++ and Flow against the best Faust build</text>',
           f'<text x="24" y="56" font-size="13" fill="{t["ink2"]}">Speed relative to the fastest Faust build of the same contract (the ×1 line): up, faster than Faust; down, slower. Log scale.</text>']
    lx = 24
    for k, label in LANGS:
        out.append(f'<rect x="{lx}" y="70" width="12" height="12" rx="2" fill="{t[k]}"/>')
        out.append(f'<text x="{lx + 18}" y="80" font-size="12.5" fill="{t["ink"]}">{label}</text>')
        lx += 18 + len(label) * 7.5 + 22
    out.append(f'<line x1="{lx}" x2="{lx + 16}" y1="76" y2="76" stroke="{t["one"]}" stroke-width="1.5"/>')
    out.append(f'<text x="{lx + 24}" y="80" font-size="12.5" fill="{t["ink"]}">Faust: best of 13 builds (×1)</text>')
    for p, (key, title, row) in enumerate(panels):
        top = L_TOP + p * (L_PH + L_LABH)
        groups = layout(rows_cats[row], row == last, slot, gw)
        Y = lambda v: top + L_PH - (math.log(min(max(v, 0.1), 4.5)) - L_LO) / (L_HI - L_LO) * L_PH
        g = LGEO[key]
        if row > 0:
            out.append(f'<text x="{L_PLOTL}" y="{top - 10}" font-size="12" fill="{t["ink2"]}">{title}, continued</text>')
        if row == 0:
            means = ' · '.join(f'{lname} ×{g[k]:.2f}' for k, lname in LANGS)
            out.append(f'<text x="{L_PLOTL}" y="{top - 10}" font-size="14" font-weight="600" fill="{t["ink"]}">{title}'
                       f'<tspan dx="12" font-size="12" font-weight="400" fill="{t["ink2"]}">geometric means: {means}</tspan></text>')
        for v, lab in L_TICKS:
            out.append(f'<line x1="{L_PLOTL}" x2="{L_PLOTR}" y1="{Y(v):.1f}" y2="{Y(v):.1f}" stroke="{t["grid"]}" stroke-width="1"/>')
            out.append(f'<text x="{L_PLOTL - 8}" y="{Y(v) + 4:.1f}" font-size="11.5" text-anchor="end" fill="{t["ink2"]}">{lab}</text>')
        for name, gx in groups:
            if name == '|cat':
                x0, x1, cat = gx
                out.append(f'<text x="{(x0 + x1) / 2:.1f}" y="{top + 12}" font-size="10" font-weight="600" letter-spacing="0.5" '
                           f'text-anchor="middle" fill="{t["ink2"]}">{CAT_SHORT[cat]}</text>')
                continue
            if name == '|geo':
                vals, label = g, 'mean'
                out.append(f'<rect x="{gx - 6:.1f}" y="{top}" width="{gw + 12}" height="{L_PH}" rx="4" fill="{t["band"]}"/>')
            else:
                vals, label = LD[name][key], NAMES.get(name, name)
            for i, (k, lname) in enumerate(LANGS):
                bx = gx + i * (BAR + BGAP)
                y0, y1 = sorted((Y(1), Y(vals[k])))
                out.append(f'<rect x="{bx:.1f}" y="{y0:.1f}" width="{BAR}" height="{max(1.5, y1 - y0):.1f}" rx="2" fill="{t[k]}">'
                           f'<title>{label}, {lname}: ×{vals[k]:.2f}</title></rect>')
            weight = '600' if name == '|geo' else '400'
            cx, ly = gx + gw / 2, top + L_PH + 14
            out.append(f'<text x="{cx:.1f}" y="{ly}" font-size="11.5" font-weight="{weight}" text-anchor="end" '
                       f'transform="rotate(-40 {cx:.1f} {ly})" fill="{t["ink"]}">{label}</text>')
        out.append(f'<line x1="{L_PLOTL}" x2="{L_PLOTR}" y1="{Y(1):.1f}" y2="{Y(1):.1f}" stroke="{t["one"]}" stroke-width="1.5"/>')
        cats = [gx for name, gx in groups if name == '|cat']
        for x0, x1, cat in cats[:-1]:     # dashed separators between categories
            sx = x1 + CATGAP / 2
            out.append(f'<line x1="{sx:.1f}" x2="{sx:.1f}" y1="{top}" y2="{top + L_PH}" stroke="{t["grid"]}" stroke-width="1" stroke-dasharray="3 3"/>')
    out.append(f'<text x="24" y="{H - 24}" font-size="11.5" fill="{t["ink2"]}">Cmajor: the faster of its generated C++ and its LLVM JIT. YDSP: YUP\'s JIT. C++: hand-written port, clang. Flow: flowc to C, clang. Apple M5,</text>')
    out.append(f'<text x="24" y="{H - 8}" font-size="11.5" fill="{t["ink2"]}">f32, 48 kHz, 256-frame blocks; means over {len(progs)} programs. Programs grouped by category; columns past ×⅛ are cut at the axis.</text>')
    out.append('</svg>')
    return '\n'.join(out)


for theme in L_THEMES:
    open(f"{B}/report/languages-{theme}.svg", 'w').write(svg_languages(theme))
print('languages', {c: {k: round(v, 2) for k, v in g.items()} for c, g in LGEO.items()})
