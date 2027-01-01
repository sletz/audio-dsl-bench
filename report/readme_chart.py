"""Draws report/languages-light.svg and report/languages-dark.svg, the README chart, from
results/results.json (written by report/gen.py). For each program, five columns give the speed of
onda, of the best Cmajor engine, of YDSP, of the hand-written C++ port and of the Flow port relative
to the best Faust build: one panel per language, one row per program, a bar from x1 coloured by who is faster.
Strict IEEE above, fast-math below."""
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
# the sixty-two of January 2027; a program enters the chart once results/ holds its times
ADDED = [('Oscillators and sources', ['saw_blep', 'supersaw', 'wavetable', 'dx_stack6', 'pink_noise', 'velvet_noise', 'sync_saw',
             'pwm_blamp', 'kick808', 'hihat6', 'poly8', 'formant5', 'lorenz']),
         ('Nonlinearities and dynamics', ['cubic_os2', 'limiter', 'expander', 'deesser', 'multiband3', 'transient_shaper', 'agc_rms',
             'tube_stage', 'wavefolder', 'bitcrusher', 'diode_newton', 'tape_hysteresis']),
         ('Filters', ['lattice8', 'oberheim', 'korg35', 'ladder_zdf', 'tonestack', 'elliptic6', 'crossover3', 'fir256',
             'allpass64', 'hum_notch8', 'geq31']),
         ('Modulation and pitch', ['chorus3', 'freq_shifter', 'vocoder16', 'leslie', 'vibrato_lagrange', 'granular8', 'ring_mod']),
         ('Spatialization and mixing', ['foa_rotate']),
         ('Delays and reverbs', ['tape_echo', 'pingpong', 'early24', 'jcrev', 'spring', 'fdn16', 'conv1k']),
         ('Physical models', ['modal32', 'mesh8', 'stiff_string', 'vocal_tract', 'marimba']),
         ('Measures and networks', ['lufs', 'sdft32', 'autocorr64', 'lms32', 'gru8', 'tcn8'])]
CATS = [(c, ps + dict(ADDED).get(c, [])) for c, ps in CATS] + [a for a in ADDED if a[0] not in dict(CATS)]
CATS = [(c, m) for c, ps in CATS if (m := [n for n in ps if n in R])]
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
L_LO, L_HI = math.log(0.1), math.log(4.5)   # shared log axis of every panel; bars past it are cut and labelled
L_TICKS = [(0.125, '⅛'), (0.25, '¼'), (0.5, '½'), (1, '×1'), (2, '2'), (4, '4')]
# small multiples: one panel per language, one row per program (categories in the order of the tables), strict IEEE
# then fast-math; a bar goes from x1 to the language's speed, coloured by direction (the panel says which language)
DIR = {'light': dict(win='#0f7a6c', tie='#8c959f', loss='#b23a2a'), 'dark': dict(win='#4cc3b0', tie='#7d8590', loss='#f07a68')}
L_W, NAMEW, PGAP = 1100, 128, 18          # width, program-name column, gap between panels
RH, CATH, BLKGAP = 16, 22, 34             # row height, category header height, gap between the two contracts
HEAD = 104                                # title, subtitle and legend


def svg_languages(theme):
    t = dict(L_THEMES[theme], **DIR[theme])
    pw = (L_W - 24 - NAMEW - PGAP * (len(LANGS) - 1)) / len(LANGS)
    px = [24 + NAMEW + i * (pw + PGAP) for i in range(len(LANGS))]
    X = lambda i, v: px[i] + 6 + (math.log(v) - L_LO) / (L_HI - L_LO) * (pw - 12)
    blk = 30 + len(CATS) * CATH + (len(progs) + 1) * RH + 22     # contract title, rows, mean row, axis labels
    H = HEAD + 2 * blk + BLKGAP + 44
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {L_W} {H}" width="{L_W}" height="{H}" font-family="{FONT}">',
           f'<rect width="{L_W}" height="{H}" fill="{t["bg"]}"/>',
           f'<text x="24" y="34" font-size="19" font-weight="600" fill="{t["ink"]}">onda, Cmajor, YDSP, C++ and Flow against the best Faust build</text>',
           f'<text x="24" y="56" font-size="13" fill="{t["ink2"]}">Speed relative to the fastest Faust build of the same contract, program by program. Each bar starts at ×1; log scale.</text>']
    lx = 24
    for k, label in (('win', 'the language is faster by more than 5 %'), ('tie', 'within 5 %'), ('loss', 'Faust is faster by more than 5 %')):
        out.append(f'<rect x="{lx}" y="70" width="12" height="12" rx="2" fill="{t[k]}"/>')
        out.append(f'<text x="{lx + 18}" y="80" font-size="12.5" fill="{t["ink"]}">{label}</text>')
        lx += 18 + len(label) * 6.6 + 26
    y = HEAD
    for key, title in (('s', 'Strict IEEE'), ('f', 'fast-math')):
        out.append(f'<text x="24" y="{y + 16}" font-size="15" font-weight="600" fill="{t["ink"]}">{title}</text>')
        hy = y + 16
        for i, (k, lname) in enumerate(LANGS):     # panel headers: the language, its colour, its geometric mean
            out.append(f'<rect x="{px[i]:.1f}" y="{hy - 10}" width="10" height="10" rx="2" fill="{t[k]}"/>')
            out.append(f'<text x="{px[i] + 15:.1f}" y="{hy}" font-size="13" font-weight="600" fill="{t["ink"]}">{lname}'
                       f'<tspan dx="6" font-weight="400" fill="{t["ink2"]}">mean ×{LGEO[key][k]:.2f}</tspan></text>')
        top = y + 30
        rows, ry = [], top
        for cat, ns in CATS:
            rows.append(('|cat', cat, ry)); ry += CATH
            for n in ns:
                rows.append((n, None, ry)); ry += RH
        rows.append(('|geo', None, ry)); ry += RH
        bot = ry
        for i in range(len(LANGS)):                 # grid and the x1 line of each panel
            for v, lab in L_TICKS:
                gx = X(i, v)
                dash = '' if v == 1 else ' stroke-dasharray="2 3"'
                out.append(f'<line x1="{gx:.1f}" x2="{gx:.1f}" y1="{top}" y2="{bot}" stroke="{t["grid"] if v != 1 else t["one"]}" '
                           f'stroke-width="{1.4 if v == 1 else 1}"{dash}/>')
                out.append(f'<text x="{gx:.1f}" y="{bot + 14}" font-size="10.5" text-anchor="middle" fill="{t["ink2"]}">{lab}</text>')
        for n, cat, ry in rows:
            if n == '|cat':
                out.append(f'<text x="24" y="{ry + 15}" font-size="10" font-weight="600" letter-spacing="0.6" fill="{t["ink2"]}">{cat.upper()}</text>')
                continue
            if n == '|geo':
                out.append(f'<rect x="20" y="{ry}" width="{L_W - 40}" height="{RH}" rx="3" fill="{t["band"]}"/>')
                vals, label, wt = LGEO[key], 'geometric mean', '600'
            else:
                vals, label, wt = LD[n][key], NAMES.get(n, n), '400'
            out.append(f'<text x="{24 + NAMEW - 10}" y="{ry + RH - 4}" font-size="12" font-weight="{wt}" text-anchor="end" fill="{t["ink"]}">{label}</text>')
            for i, (k, lname) in enumerate(LANGS):
                v = vals[k]
                d = 'win' if v >= 1.05 else ('loss' if v <= 0.95 else 'tie')
                vc = min(max(v, 0.1), 4.5)
                a, b = sorted((X(i, 1), X(i, vc)))
                out.append(f'<rect x="{a:.1f}" y="{ry + 3}" width="{max(2, b - a):.1f}" height="{RH - 6}" rx="2" fill="{t[d]}">'
                           f'<title>{label}, {lname}: ×{v:.2f}</title></rect>')
                if v != vc:                         # cut at the axis: say how far it goes
                    tx, anc = (px[i] + 2, 'start') if v < vc else (px[i] + pw - 2, 'end')
                    out.append(f'<text x="{tx:.1f}" y="{ry - 1}" font-size="9.5" text-anchor="{anc}" fill="{t["ink2"]}">×{v:.2f}</text>')
        y = bot + 22 + BLKGAP
    out.append(f'<text x="24" y="{H - 24}" font-size="11.5" fill="{t["ink2"]}">Cmajor: the faster of its generated C++ and its LLVM JIT. YDSP: YUP\'s JIT. C++: hand-written port, clang. Flow: flowc to C, clang. Apple M5,</text>')
    out.append(f'<text x="24" y="{H - 8}" font-size="11.5" fill="{t["ink2"]}">f32, 48 kHz, 256-frame blocks; means over {len(progs)} programs. Bars past ×⅛ or ×4 are cut at the axis, with their value above them.</text>')
    out.append('</svg>')
    return '\n'.join(out)


for theme in L_THEMES:
    open(f"{B}/report/languages-{theme}.svg", 'w').write(svg_languages(theme))
print('languages', {c: {k: round(v, 2) for k, v in g.items()} for c, g in LGEO.items()})
