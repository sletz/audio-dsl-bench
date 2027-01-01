"""Builds report/audio-dsl-bench.html (onda, Faust, Cmajor, YUP YDSP, hand-written C++ and Flow) from results/results.tsv (default clang contract)
and results/results_nocontract.tsv (C++ strict variants at -ffp-contract=off)."""
import collections, html, json, math, os, re, sys

B = sys.argv[1]


def load(path):
    R = collections.defaultdict(dict)
    for l in open(path):
        f = l.rstrip('\n').split('\t')
        if len(f) > 2:
            R[f[0]][f[1]] = float(f[2])
    return R


R = load(f"{B}/results/results.tsv")
for n, r in load(f"{B}/results/results_nocontract.tsv").items():
    for k in ('cpp-scal', 'cpp-vec', 'ocpp', 'ocpp48', 'cmaj-cpp', 'cxx', 'flow'):
        if k in r:
            R[n][k + '-ieee'] = r[k]
json.dump(R, open(f"{B}/results/results.json", 'w'), indent=1)

# programs by DSP category; variants (other ways of writing the same program in onda) stay out of the means
CATS = [
    ('Oscillators and sources', [('sine', 'phasor + sin'), ('fm_pad', '2 FM voices + tanh'), ('additive64', '64 sine partials'),
                                 ('noise', 'LCG + one-pole lowpass'), ('bubble', 'gameaudio/bubble: one drop + freeverb'),
                                 ('virtual_analog', 'generator/virtualAnalog: VA oscillators')]),
    ('Nonlinearities and dynamics', [('tanh_drive', 'tanh saturation'), ('distortion', 'dynamic/distortion: ef.cubicnl_nodc'),
                                     ('compressor', 'dynamic/compressor: co.compressor_stereo'),
                                     ('noise_gate', 'dynamic/noiseGate: stereo gate'),
                                     ('exciter', 'psychoacoustic/harmonicExciter')]),
    ('Filters', [('biquad8', '8 RBJ biquads in series'), ('peq10', '10-band parametric EQ'),
                 ('svf_mod', 'TPT SVF, cutoff modulated per sample'), ('fir32c', '32-tap FIR (const def)'),
                 ('fir32', 'variant: taps computed at init'), ('crybaby', 'filtering/cryBaby: ve.crybaby wah'),
                 ('moog_vcf', 'filtering/moogVCF: ve.moog_vcf'),
                 ('diode_ladder', 'filtering/diodeLadder: ve.diodeLadder on a saw'),
                 ('filter_bank', 'filtering/filterBank: octave filter bank')]),
    ('Modulation and pitch', [('phaser', 'phasing/phaser: pf.phaser2_stereo'), ('flanger', 'phasing/flanger: pf.flanger_stereo'),
                              ('pitch_shifter', 'pitchShifting/pitchShifter: ef.transpose'),
                              ('autopan', 'misc/autopan: LFO stereo panner')]),
    ('Spatialization and mixing', [('hoa_decoder_x', '2D HOA decoder, order 3, 7→8'),
                            ('hoa_decoder', 'variant: dynamic ins/outs views'),
                            ('mixer16_x', '16-channel mixer, dB gain + pan'),
                            ('mixer16', 'variant: all in sample, ins view'),
                            ('hoa_octo', 'ambisonics/fourSourcesToOcto: 4 sources, order 3, 8 speakers')]),
    ('Delays and reverbs', [('freeverb', '8 combs + 4 allpasses'), ('fdn8', '8-line FDN, dense Hadamard'),
                                  ('diffuser32', '32 allpasses in series'), ('zita_rev', 're.zita_rev1_stereo'),
                                  ('dattorro', 'reverb/dattorro: re.dattorro_rev'),
                                  ('greyhole', 'reverb/greyhole: re.greyhole'),
                                  ('tapiir', 'delayEcho/tapiir: 6-tap feedback delay matrix')]),
    ('Physical models', [('clarinet', 'pm.clarinet_ui_MIDI, gate held'), ('violin', 'pm.violin_ui_MIDI, gate held'),
                         ('frenchbell', 'pm.frenchBell_ui, 50 modes, struck once'),
                         ('frenchbell_x', 'variant: mode sum in 4 partial sums'),
                         ('karplus', 'physicalModeling/karplus: pm.ks_ui_MIDI, plucked once'),
                         ('flute', 'physicalModeling/flute: pm.flute_ui, gate held')]),
]
# sixty-two programs added in January 2027, by the same categories and one more
ADDED = [
    ('Oscillators and sources', [('saw_blep', 'PolyBLEP sawtooth + one-pole lowpass'),
        ('supersaw', '7 detuned PolyBLEP sawtooths'),
        ('wavetable', '2 tables of 2048 points, interpolated, morphed'),
        ('dx_stack6', '6-operator phase modulation, DX7 algorithm 1'),
        ('pink_noise', 'LCG + no.pink_noise filter'),
        ('velvet_noise', 'no.velvet_noise: one signed impulse per period'),
        ('sync_saw', 'hard-synced sawtooth, PolyBLEP'),
        ('pwm_blamp', 'pulse with moving width + PolyBLAMP triangle'),
        ('kick808', 'sy.kick, retriggered'),
        ('hihat6', '6 square waves, band-pass, high-pass, envelope'),
        ('poly8', '8 voices: sawtooth, SVF, ADSR'),
        ('formant5', '5 parallel formants, after Klatt 1980'),
        ('lorenz', 'Lorenz system, Euler steps')]),
    ('Nonlinearities and dynamics', [('cubic_os2', 'cubic clipper, 2x oversampled'),
        ('limiter', 'stereo lookahead limiter'),
        ('expander', 'downward expander with hold'),
        ('deesser', 'compressor driven by a sibilance band'),
        ('multiband3', '3-band compressor'),
        ('transient_shaper', 'gain from a fast and a slow envelope'),
        ('agc_rms', 'automatic gain, sliding RMS window'),
        ('tube_stage', '12AX7 stage: table from Koren, DC blocker'),
        ('wavefolder', '4 cells of a Buchla 259 folder'),
        ('bitcrusher', 'sample-rate and word-length reduction'),
        ('diode_newton', 'implicit diode clipper, Newton steps'),
        ('tape_hysteresis', 'Jiles-Atherton equation, Runge-Kutta 4')]),
    ('Filters', [('lattice8', '8th-order lattice-ladder'),
        ('oberheim', 've.oberheim, 4 outputs'),
        ('korg35', 've.korg35LPF'),
        ('ladder_zdf', 've.moogLadder'),
        ('tonestack', 'Fender Bassman tone stack, 3rd order'),
        ('elliptic6', 'fi.lowpass6e'),
        ('crossover3', 'fi.crossover3LR4'),
        ('fir256', 'direct 256-tap FIR'),
        ('allpass64', '64 first-order allpasses in series'),
        ('hum_notch8', '8 SVF notches in series'),
        ('geq31', '31-band third-octave equaliser')]),
    ('Modulation and pitch', [('chorus3', '3-tap stereo chorus'),
        ('freq_shifter', 'single-sideband frequency shifter'),
        ('vocoder16', '16-band channel vocoder'),
        ('leslie', 'rotary speaker: crossover, Doppler delays'),
        ('vibrato_lagrange', 'de.fdelay3 moved by a sine'),
        ('granular8', '8 overlapping grains from a live buffer'),
        ('ring_mod', 'ring modulator, sine carrier')]),
    ('Spatialization and mixing', [('foa_rotate', 'first-order ambisonics: encoder, 3-axis rotation, 4 speakers')]),
    ('Delays and reverbs', [('tape_echo', 'wavering delay, lowpass and tanh in the loop'),
        ('pingpong', 'stereo cross-fed delay'),
        ('early24', '24 early reflections, after Moorer 1979'),
        ('jcrev', 're.jcrev'),
        ('spring', 'dispersive allpasses in a feedback delay'),
        ('fdn16', '16-line FDN, Householder matrix'),
        ('conv1k', 'direct 1024-point convolution')]),
    ('Physical models', [('modal32', '32 resonators, struck bar'),
        ('mesh8', '8x8 finite-difference membrane'),
        ('stiff_string', '64-point finite-difference string'),
        ('vocal_tract', '44-section Kelly-Lochbaum tube'),
        ('marimba', 'bar of 50 modes + tube, retriggered')]),
    ('Measures and networks', [('lufs', 'K-weighting + sliding mean square, BS.1770'),
        ('sdft32', 'sliding DFT, 32 bins'),
        ('autocorr64', 'running autocorrelation, 64 lags'),
        ('lms32', '32-tap normalised LMS echo canceller'),
        ('gru8', 'GRU amplifier model, 8 units'),
        ('tcn8', '4 dilated causal convolutions, 8 channels')]),
]
CATS = [(c, ps + dict(ADDED).get(c, [])) for c, ps in CATS] + [a for a in ADDED if a[0] not in dict(CATS)]
# a program enters the report once results/ holds its times
CATS = [(c, m) for c, ps in CATS if (m := [p for p in ps if p[0] in R])]
VARIANTS = {'fir32', 'hoa_decoder', 'mixer16', 'frenchbell_x'}
# the "all engines" table: columns grouped by language
GROUPS = [('Faust, C++ and LLVM', 'g-faust', [('cpp-scal-ieee', 'C++ IEEE'), ('cpp-scal-fm', 'C++ fast-math'), ('cpp-vec-fm', 'C++ -vec fast-math'),
                                      ('cpp-vec-acc', 'C++ -vec + Accelerate'), ('llvm-scal', 'LLVM'), ('llvm48', 'LLVM, fixed SR')]),
          ('Faust, ocpp', 'g-faust', [('ocpp-ieee', 'ocpp IEEE'), ('ocpp48-ieee', 'ocpp IEEE, fixed SR'), ('ocpp-fm', 'ocpp fast-math'),
                                      ('best-fm', 'fcautotool pick'), ('best48-fm', 'pick, fixed SR')]),
          ('Onda', 'g-onda', [('onda', 'strict'), ('onda-fm', '--fast-math')]),
          ('Cmajor', 'g-cmaj', [('cmaj-cpp-ieee', 'C++ IEEE'), ('cmaj-cpp-fm', 'C++ fast-math'), ('cmaj-jit', 'JIT -O3'), ('cmaj-jit-fm', 'JIT -O4')]),
          ('YDSP', 'g-ydsp', [('ydsp', 'strict'), ('ydsp-fm', 'fastMath')]),
          ('C++', 'g-cxx', [('cxx-ieee', 'IEEE'), ('cxx-fm', 'fast-math')]),
          ('Flow', 'g-flow', [('flow-ieee', 'IEEE'), ('flow-fm', 'fast-math')])]
cols = [c for _, _, cs in GROUPS for c in cs]
CMAJ_S, CMAJ_F = ['cmaj-cpp-ieee', 'cmaj-jit'], ['cmaj-cpp-fm', 'cmaj-jit-fm']
YDSP_S, YDSP_F = ['ydsp'], ['ydsp-fm']
NEW = {'crybaby', 'moog_vcf', 'compressor', 'distortion', 'phaser', 'flanger', 'pitch_shifter', 'dattorro', 'karplus', 'bubble',
       'virtual_analog', 'diode_ladder', 'filter_bank', 'noise_gate', 'exciter', 'autopan', 'greyhole', 'tapiir', 'hoa_octo', 'flute'}
IEEE = ['cpp-scal-ieee', 'cpp-vec-ieee', 'ocpp-ieee', 'ocpp48-ieee']
FAST = ['cpp-scal-fm', 'cpp-vec-fm', 'cpp-vec-acc', 'llvm-scal', 'llvm-vec', 'llvm48', 'ocpp-fm', 'best-fm', 'best48-fm']
IEEE_CPP = ['cpp-scal-ieee', 'cpp-vec-ieee']                                   # Faust without its ocpp backend


def best(r, keys):
    return min(r[k] for k in keys if k in r)


def num(v):
    return f'{v:.2f}' if v < 100 else f'{v:.1f}'


def rat(x):
    c = 'win' if x >= 1.05 else ('loss' if x <= 0.95 else 'tie')
    return f'<td class="ratio {c}">×{x:.2f}</td>'


g = lambda a: math.exp(sum(map(math.log, a)) / len(a))

# all engines, grouped by language
rows = []
ncols = len(cols) + 1
for cat, progs in CATS:
    rows.append(f'<tr class="cat"><th colspan="{ncols}" scope="rowgroup">{html.escape(cat)}</th></tr>')
    for n, lab in progs:
        r = R[n]
        lo = min(r[c] for c, _ in cols if c in r)
        cells = ''.join(('<td class="best">' if r.get(c) == lo else '<td>') + (num(r[c]) if c in r else '—') + '</td>' for c, _ in cols)
        cls = ' class="variant"' if n in VARIANTS else ''
        rows.append(f'<tr{cls}><th scope="row"><code>{n}</code><span class="lab">{html.escape(lab)}</span></th>{cells}</tr>')
head = ('<tr class="groups"><th></th>' + ''.join(f'<th colspan="{len(cs)}" class="{cl}">{html.escape(gname)}</th>' for gname, cl, cs in GROUPS)
        + '</tr>\n<tr><th scope="col" style="text-align:left">Program</th>'
        + ''.join(f'<th scope="col" class="{cl}">{html.escape(t)}</th>' for _, cl, cs in GROUPS for _, t in cs) + '</tr>')

# best engine of each language per contract, the ratios to the best Faust build, the fastest language per program
LANG_S = {'faust': IEEE, 'onda': ['onda'], 'cmaj': CMAJ_S, 'ydsp': YDSP_S, 'cxx': ['cxx-ieee'], 'flow': ['flow-ieee']}
LANG_F = {'faust': FAST, 'onda': ['onda-fm'], 'cmaj': CMAJ_F, 'ydsp': YDSP_F, 'cxx': ['cxx-fm'], 'flow': ['flow-fm']}
drows, st = [], []
wins_s, wins_f = {k: 0 for k in LANG_S}, {k: 0 for k in LANG_S}
def cell(v, lo):
    return ('<td class="best">' if v == lo else '<td>') + num(v) + '</td>'
for cat, progs in CATS:
    drows.append(f'<tr class="cat"><th colspan="18" scope="rowgroup">{html.escape(cat)}</th></tr>')
    for n, lab in progs:
        if n in VARIANTS:
            continue
        r = R[n]
        bs = {k: best(r, ks) for k, ks in LANG_S.items()}
        bf = {k: best(r, ks) for k, ks in LANG_F.items()}
        los, lof = min(bs.values()), min(bf.values())
        wins_s[min(bs, key=bs.get)] += 1
        wins_f[min(bf, key=bf.get)] += 1
        drows.append(f'<tr><th scope="row"><code>{n}</code><span class="lab">{html.escape(lab)}</span></th>'
                     + ''.join(cell(bs[k], los) for k in LANG_S) + ''.join(cell(bf[k], lof) for k in LANG_F)
                     + ''.join(rat(bs['faust'] / bs[k]) for k in ('onda', 'cmaj', 'ydsp', 'cxx', 'flow')) + '</tr>')
        st.append({'n': n, 'os': bs['faust'] / bs['onda'], 'of': bf['faust'] / bf['onda'], 'cs': bs['faust'] / bs['cmaj'],
                   'cf': bf['faust'] / bf['cmaj'], 'ys': bs['faust'] / bs['ydsp'], 'yf': bf['faust'] / bf['ydsp'],
                   'ls': bs['faust'] / bs['flow'], 'lf': bf['faust'] / bf['flow'],
                   'xs': bs['faust'] / bs['cxx'], 'xf': bf['faust'] / bf['cxx'],
                   'lcxx': r['cxx-ieee'] / r['flow-ieee'], 'lcxxf': r['cxx-fm'] / r['flow-fm'],
                   'xcpp': r['cpp-scal-ieee'] / r['cxx-ieee'], 'xcmaj': r['cmaj-cpp-ieee'] / r['cxx-ieee'],
                   'oso': best(r, IEEE_CPP) / r['onda'], 'jit': r['cmaj-jit'] / r['cmaj-cpp-ieee']})
G = lambda k, sel=lambda x: True: g([x[k] for x in st if sel(x)])
ocpp_gain = g([R[n]['cpp-scal-ieee'] / R[n]['ocpp-ieee'] for _, p in CATS for n, _ in p if n not in VARIANTS and 'ocpp-ieee' in R[n]])
best_gain = g([R[n]['cpp-scal-fm'] / R[n]['best-fm'] for _, p in CATS for n, _ in p if n not in VARIANTS and 'best-fm' in R[n]])

# the fastest engine of all per program (the best measured so far), and the machine floor of the sample loops
LABEL = {'cpp-scal-ieee': 'Faust C++', 'cpp-vec-ieee': 'Faust C++ -vec', 'ocpp-ieee': 'Faust ocpp',
         'ocpp48-ieee': 'Faust ocpp, fixed SR', 'onda': 'onda', 'cmaj-cpp-ieee': 'Cmajor C++', 'cmaj-jit': 'Cmajor JIT',
         'ydsp': 'YDSP', 'flow-ieee': 'Flow', 'cxx-ieee': 'C++', 'cpp-scal-fm': 'Faust C++', 'cpp-vec-fm': 'Faust C++ -vec',
         'cpp-vec-acc': 'Faust -vec + Accelerate', 'llvm-scal': 'Faust LLVM', 'llvm-vec': 'Faust LLVM -vec',
         'llvm48': 'Faust LLVM, fixed SR', 'ocpp-fm': 'Faust ocpp', 'best-fm': 'Faust fcautotool pick',
         'best48-fm': 'Faust pick, fixed SR', 'onda-fm': 'onda', 'cmaj-cpp-fm': 'Cmajor C++', 'cmaj-jit-fm': 'Cmajor JIT',
         'ydsp-fm': 'YDSP', 'flow-fm': 'Flow', 'cxx-fm': 'C++'}
ALL_S = IEEE + ['onda'] + CMAJ_S + YDSP_S + ['cxx-ieee', 'flow-ieee']
ALL_F = FAST + ['onda-fm'] + CMAJ_F + YDSP_F + ['cxx-fm', 'flow-fm']
BD = json.load(open(f"{B}/results/bound.json")) if os.path.exists(f"{B}/results/bound.json") else {}
GHZ = BD.get('_machine', {}).get('ghz', 0)
vrows, frows, vb = [], [], {'s': [], 'f': []}
nonfaust = {'s': 0, 'f': 0}
fl_ratio = {'s': [], 'f': []}
nbound = 0
for cat, progs in CATS:
    vrows.append(f'<tr class="cat"><th colspan="9" scope="rowgroup">{html.escape(cat)}</th></tr>')
    for n, lab in progs:
        if n in VARIANTS:
            continue
        r, cells, fcells, has = R[n], '', '', False
        for c, E, F in (('s', ALL_S, IEEE), ('f', ALL_F, FAST)):
            k = min((e for e in E if e in r), key=lambda e: r[e])
            gap = best(r, F) / r[k]
            vb[c].append(gap)
            nonfaust[c] += k not in F
            cells += (f'<td style="text-align:left">{html.escape(LABEL[k])}</td><td>{num(r[k])}</td><td>{num(best(r, F))}</td>'
                      + rat(gap))
            ok = {e: v for e, v in BD.get(n, {}).items() if v['status'] == 'ok' and e in E}
            if ok:
                has = True
                e = min(ok, key=lambda e: ok[e]['bound_cycles'])
                t = r[k] * GHZ
                fl_ratio[c].append(t / ok[e]['bound_cycles'])
                fcells += (f'<td>{ok[e]["bound_cycles"]:.1f}</td><td style="text-align:left">{html.escape(LABEL[e])}, '
                           f'{ok[e]["limit"]}</td><td>{t:.1f}</td><td class="ratio">×{t / ok[e]["bound_cycles"]:.2f}</td>')
            else:
                fcells += '<td>—</td><td></td><td></td><td></td>'
        vrows.append(f'<tr><th scope="row"><code>{n}</code></th>{cells}</tr>')
        if has:
            nbound += 1
            frows.append(f'<tr><th scope="row"><code>{n}</code></th>{fcells}</tr>')
med = lambda a: sorted(a)[len(a) // 2] if a else 0
near = lambda a: sum(1 for x in a if 0.9 <= x <= 1.15)
# options elected by fcautotool
erows = []
for _, progs in CATS:
    for n, _ in progs:
        f = f"{B}/results/autotool/{n}.txt"
        if n.endswith('_x') or not os.path.exists(f):
            continue
        t = open(f).read()
        m = re.search(r'winner (\S+) \(([0-9.]+) ns/frame.*?-- (.*?)  \[', t)
        cpp = re.search(r'^\s+cpp\s+([0-9.]+) ns', t, re.M)
        if m and cpp:
            erows.append(f'<tr><th scope="row"><code>{n}</code></th><td style="text-align:left"><code>{html.escape(m.group(3))}</code></td>'
                         f'<td>{float(m.group(2)):.2f}</td><td>{float(cpp.group(1)):.2f}</td>'
                         f'<td class="ratio">×{float(cpp.group(1)) / float(m.group(2)):.2f}</td></tr>')

src = []
for cat, progs in CATS:
    for n, lab in progs:
        figs = ''
        for lang, ext in (('Faust', 'dsp'), ('Onda', 'onda'), ('Cmajor', 'cmajor'), ('YDSP', 'ydsp'), ('C++', 'cpp'), ('Flow', 'flow')):
            if os.path.exists(f"{B}/dsp/{n}.{ext}"):
                code = html.escape(open(f"{B}/dsp/{n}.{ext}").read())
                figs += f'<figure><figcaption>{lang} · {n}.{ext}</figcaption><pre><code>{code}</code></pre></figure>\n'
        op = ' open' if n == 'zita_rev' else ''
        src.append(f'''<details{op}><summary><code>{n}</code> — {html.escape(lab)}</summary><div class="pair">
{figs}</div></details>''')

# program by program: each language against the best Faust build of the same contract, the data of the bar chart
# drawn in the page (section "Program by program"). Per chart: [program, Faust time, Faust engine, time, engine].
# 'fixed' is the main tables (strict: the IEEE pass); 'static' and 'moving' the motion pass, added below.
PBP_LANGS = ['onda', 'cmaj', 'ydsp', 'cxx', 'flow']
eng = lambda k: k[:-5] if k.endswith('-ieee') else k
def pick(r, ks):
    k = min((k for k in ks if k in r), key=lambda k: r[k])
    return k, r[k]
PBP = {'fixed': {}}
for c, LSET in (('s', LANG_S), ('f', LANG_F)):
    for l in PBP_LANGS:
        rs = []
        for _, progs in CATS:
            for n, _ in progs:
                r = R[n]
                if n in VARIANTS or not any(k in r for k in LSET[l]):
                    continue
                fk, ft = pick(r, LSET['faust'])
                lk, lt = pick(r, LSET[l])
                rs.append([n, round(ft, 4), eng(fk), round(lt, 4), eng(lk)])
        PBP['fixed'][l + c] = rs

# parameters in motion (results/results_motion.tsv, run_all.sh pass 3): every engine and ocpp-nost (faust
# -lang ocpp -nost -nomc) under the static, steps and moving scenarios of harness.cpp; strict builds at -ffp-contract=off.
# Line: scenario tag engine median min mad maxabs relrms finite refrms witness_maxabs witness_relrms controls
MOTION, MLINE = '', ''
if os.path.exists(f"{B}/results/results_motion.tsv"):
    M = collections.defaultdict(lambda: collections.defaultdict(dict))
    for l in open(f"{B}/results/results_motion.tsv"):
        f = l.rstrip('\n').split('\t')
        if len(f) >= 13:
            M[f[0]][f[1]][f[2]] = {'t': float(f[3]), 'rel': float(f[7]), 'finite': f[8] == 'finite', 'refrms': float(f[9]),
                                   'wrel': float(f[11]) if f[11] != '-' else None, 'controls': int(f[12])}
    SC = ('static', 'steps', 'moving')
    t = lambda sc, n, e: M[sc][n][e]['t']
    MF = [e for e in FAST if not e.endswith('-ieee')]        # the fast-math Faust builds of the main tables
    bestf = lambda sc, n: min(M[sc][n][e]['t'] for e in MF if e in M[sc][n])
    progs = [n for _, p in CATS for n, _ in p if n not in VARIANTS and all('ocpp-nost' in M[sc][n] for sc in SC)]
    # a program moves when the trajectory has a control to move
    moves = lambda n: M['steps'][n]['cpp-scal']['controls'] > 0
    mv = [n for n in progs if moves(n)]
    still = [n for n in progs if not moves(n)]
    reg = {sc: {n: t(sc, n, 'ocpp-nost') / t(sc, n, 'ocpp') for n in mv} for sc in SC}
    wit = {n: max(M[sc][n]['ocpp']['wrel'] for sc in ('steps', 'moving')) for n in mv}
    nonfinite = sorted({(sc, n, e) for sc in SC for n in progs for e, v in M[sc][n].items() if not v['finite']})
    mrows = []
    for cat, ps in CATS:
        ps = [(n, lab) for n, lab in ps if n in mv]
        if not ps:
            continue
        mrows.append(f'<tr class="cat"><th colspan="12" scope="rowgroup">{html.escape(cat)}</th></tr>')
        for n, lab in ps:
            mrows.append(f'<tr><th scope="row"><code>{n}</code></th>'
                         + ''.join(f'<td>{num(t(sc, n, "ocpp"))}</td>' for sc in SC)
                         + ''.join(f'<td>{num(t(sc, n, "ocpp-nost"))}</td>' for sc in ('static', 'moving'))
                         + ''.join(rat(reg[sc][n]) for sc in SC)
                         + ''.join(f'<td>{num(bestf(sc, n))}</td>' for sc in ('static', 'moving'))
                         + f'<td>{wit[n]:.1e}</td></tr>')
    worst = min(mv, key=lambda n: reg['moving'][n])
    wmax = max(mv, key=lambda n: wit[n])
    slow = sorted((n for n in mv if reg['moving'][n] < 0.95), key=lambda n: reg['moving'][n])
    gm = lambda d: g(list(d.values()))
    bms = g([bestf('moving', n) / bestf('static', n) for n in mv])
    cms = g([t('moving', n, 'cpp-scal') / t('static', n, 'cpp-scal') for n in mv])
    oms = g([t('moving', n, 'ocpp') / t('static', n, 'ocpp') for n in mv])
    big = sorted((n for n in mv if reg['static'][n] >= 1.5), key=lambda n: -reg['static'][n])
    fx = lambda x: f'{x:.2f}'
    lst = lambda ns, d: ', '.join(f'{n} ×{d[n]:.2f}' for n in ns)
    HOA = (f'''On hoa_octo (×{fx(reg['moving']['hoa_octo'])}), the cost is the call memo: memoized one by one, the <code>cosf</code> and <code>sinf</code> of the same smoothed angle can no longer be fused by clang into one <code>__sincosf_stret</code>, so that while the angles move each sample makes 12 calls to <code>cosf</code> and 12 to <code>sinf</code> where the witness makes 12 to <code>__sincosf_stret</code>. The memo of autopan splits its sine and cosine the same way, but still gains there.''' if 'hoa_octo' in mv else '')
    # ocpp slower than the witness with nothing moving, but at its time under steps: the same code at two speeds
    placed = sorted((n for n in mv if reg['static'][n] < 0.8 and reg['steps'][n] >= 0.95), key=lambda n: reg['static'][n])
    PLACED = (' With fixed controls, ocpp is slower than the witness on ' + ', '.join(f"{n} (×{reg['static'][n]:.2f}, {t('static', n, 'ocpp'):.2f} ns, against {t('steps', n, 'ocpp'):.2f} ns under steps)" for n in placed)
              + ': the same object runs at two speeds depending on its address in memory, which changes from one process to the next (see Limits).') if placed else ''
    # the other languages: their best engine per mode against the best Faust build of the same mode and scenario
    MS = ['cpp-scal', 'cpp-vec', 'ocpp', 'ocpp48']               # the strict Faust builds of the pass (IEEE)
    MLANG = [('Onda', 'onda', ['onda'], ['onda-fm']), ('Cmajor', 'cmaj', ['cmaj-cpp', 'cmaj-jit'], ['cmaj-cpp-fm', 'cmaj-jit-fm']),
             ('YDSP', 'ydsp', ['ydsp'], ['ydsp-fm']), ('C++', 'cxx', ['cxx'], ['cxx-fm']), ('Flow', 'flow', ['flow'], ['flow-fm'])]
    has = lambda n, ks: all(any(k in M[sc][n] for k in ks) for sc in SC)
    lt = lambda sc, n, ks: min(M[sc][n][k]['t'] for k in ks if k in M[sc][n])
    lrows, LSUM = [], {}
    for lang, cl, ks, kf in MLANG:
        cells = ''
        for keys, fa in ((ks, MS), (kf, MF)):
            ps = [n for n in mv if has(n, keys)]
            for sc in SC:
                sp = [lt(sc, n, fa) / lt(sc, n, keys) for n in ps]
                cells += rat(g(sp)) if sp else '<td>—</td>'
                LSUM[lang, keys is kf, sc] = (g(sp), sum(x >= 1.05 for x in sp), len(sp)) if sp else None
        ps = [n for n in mv if has(n, ks)]
        # how far the strict engines of the language stay from cpp-scal (moved the same way) while the
        # controls move
        dev = max((M[sc][n][k]['rel'] for sc in ('steps', 'moving') for n in ps for k in ks if k in M[sc][n]), default=None)
        mvs = g([lt('moving', n, kf) / lt('static', n, kf) for n in mv if has(n, kf)]) if any(has(n, kf) for n in mv) else None
        lrows.append(f'<tr><th scope="row" class="g-{cl}">{lang}</th>{cells}<td>{len(ps)}</td>'
                     + (f'<td>×{mvs:.2f}</td>' if mvs else '<td>—</td>') + (f'<td>{dev:.1e}</td>' if dev is not None else '<td>—</td>') + '</tr>')
    bfs = g([bestf('moving', n) / bestf('static', n) for n in mv])
    for sc in ('static', 'moving'):
        PBP[sc] = {}
        for (lang, cl, ks, kf), l in zip(MLANG, PBP_LANGS):
            for c, keys, fa in (('s', ks, MS), ('f', kf, MF)):
                rs = []
                for n in mv:
                    r = {e: v['t'] for e, v in M[sc][n].items()}
                    if any(k in r for k in keys) and any(k in r for k in fa):
                        fk, ft = pick(r, fa)
                        lk, lt = pick(r, keys)
                        rs.append([n, round(ft, 4), fk, round(lt, 4), lk])
                PBP[sc][l + c] = rs
    MOTION = f'''<section>
  <h2>Parameters in motion</h2>
  <p class="prose">The tables above keep every control at its default value: after the first block the smoothers have reached their target, and the settled regime and the call memo of Faust are in their best case. A third pass runs every engine again under three scenarios, the same trajectory for every engine: <strong>static</strong>, nothing moves; <strong>steps</strong>, every slider and numerical entry moves by 5 % of its range for 1 s, then back, every 2 s; <strong>moving</strong>, it follows a raised cosine of the same amplitude with a 2 s period, updated before every block, so that the smoothers never settle. Buttons and check boxes stay at their default value. A witness, <code>ocpp-nost</code>, is <code>faust -lang ocpp -nost -nomc</code>: the same code without the settled regime and the call memo. {len(mv)} of the {len(progs)} programs have controls to move. The other languages run the same trajectory: their ports receive, before each block, the controls whose value changed (onda in its parameter block, Cmajor as input events, YDSP as parameters, the C++ and Flow ports through assignments followed by one call of their <code>update()</code>), from the list of <code>dsp/NAME.params</code>; this control-rate work is timed with the block, as Faust's is.</p>
  <div class="kpis">
    <div class="kpi f"><span class="lang">Controls fixed</span><b>×{fx(gm(reg['static']))}</b><span>ocpp IEEE against the witness without the settled regime and the call memo, geometric mean over {len(mv)} programs; ×{fx(gm(reg['steps']))} with steps</span></div>
    <div class="kpi o"><span class="lang">Controls moving</span><b>×{fx(gm(reg['moving']))}</b><span>the same ratio when the smoothers never settle; {worst} ×{fx(reg['moving'][worst])}</span></div>
    <div class="kpi x"><span class="lang">Moving / static</span><b>×{fx(bms)}</b><span>time of the best Faust fast-math build; ocpp IEEE ×{fx(oms)}, <code>-lang cpp</code> IEEE ×{fx(cms)}</span></div>
  </div>
  <p class="prose">With fixed controls the settled regime and the call memo make ocpp faster than the witness on {sum(1 for n in mv if reg['static'][n] >= 1.05)} programs, most on {lst(big, reg['static'])}. Moving controls take that gain back: ocpp is then at ×{fx(gm(reg['moving']))} of the witness on average, slower on {len(slow)} programs{(': ' + lst(slow, reg['moving'])) if slow else ''}. {HOA}{PLACED}</p>
  <p class="prose">Under the steps and moving trajectories, ocpp stays within {wit[wmax]:.1e} relative RMS of the witness ({wmax}), in IEEE: the settled regime and the memo do not change the output beyond float rounding while controls move, leave and regain their target.{(' Non-finite output: ' + ', '.join(f'{e} on {n} ({sc})' for sc, n, e in nonfinite) + '.') if nonfinite else ' Every output is finite.'}</p>
  <div class="scroll">
    <table>
      <thead>
        <tr class="groups"><th></th><th colspan="3">ocpp IEEE (ns)</th><th colspan="2">ocpp-nost IEEE (ns)</th><th colspan="3">ocpp-nost / ocpp</th><th colspan="2">best Faust fast-math (ns)</th><th></th></tr>
        <tr><th scope="col" style="text-align:left">Program</th><th scope="col">static</th><th scope="col">steps</th><th scope="col">moving</th><th scope="col">static</th><th scope="col">moving</th><th scope="col">static</th><th scope="col">steps</th><th scope="col">moving</th><th scope="col">static</th><th scope="col">moving</th><th scope="col">ocpp / witness, rel. RMS</th></tr>
      </thead>
      <tbody>
{chr(10).join(mrows)}
      </tbody>
    </table>
  </div>
  <p class="note">Median time in ns per sample, as many rounds per scenario as in the main passes, measured program by program in the order static, steps, moving; strict builds at <code>-ffp-contract=off</code>. A ratio above 1 means that ocpp is faster than its witness. Best Faust fast-math: the fastest of the fast-math builds of the main tables, LLVM included. Last column: the larger relative RMS difference between ocpp and the witness under steps and moving. Programs without a slider or numerical entry: {', '.join(still) or 'none'}. Measured by <code>run_all.sh</code> (pass 3, <code>results/results_motion.tsv</code>).</p>
  <h3>The other languages, controls moving</h3>
  <p class="prose">Each language against the best Faust build, in the same mode and under the same scenario, as in the main tables: above ×1 the language is faster. When the controls move, the best Faust fast-math build takes ×{fx(bfs)} its static time; the ratios below show whether the other languages lose as much.</p>
  <div class="scroll">
    <table>
      <thead>
        <tr class="groups"><th></th><th colspan="3">strict, against the best Faust IEEE</th><th colspan="3">fast-math, against the best Faust fast-math</th><th colspan="3"></th></tr>
        <tr><th scope="col" style="text-align:left">Language</th><th scope="col">static</th><th scope="col">steps</th><th scope="col">moving</th><th scope="col">static</th><th scope="col">steps</th><th scope="col">moving</th><th scope="col">programs</th><th scope="col">fast-math moving / static</th><th scope="col">strict / cpp-scal, rel. RMS</th></tr>
      </thead>
      <tbody>
{chr(10).join(lrows)}
      </tbody>
    </table>
  </div>
  <p class="note">Geometric mean over the programs with controls that the language ports; best engine of the language in each mode (Cmajor: its generated C++ or its JIT). Best Faust IEEE: <code>-lang cpp</code> scalar and vector, ocpp and ocpp at a fixed rate, built at <code>-ffp-contract=off</code>. Fast-math moving / static: the time of the language's best fast-math engine when the controls never settle, against fixed controls (×{fx(bfs)} for the best Faust build). Last column: the larger relative RMS difference between the language's strict engines and <code>faust -lang cpp</code>, moved the same way, under steps and moving: it shows that the port follows the controls. The largest is virtual_analog for every language: there Faust 2.98.3 itself departs by 7.6·10⁻³ from what the ports and Faust 2.95.3 compute. The fast-math ocpp builds leave the other engines on two physical models while the controls move: by 0.15 on the clarinet and 0.13 on the violin under steps, 0.05 and 0.04 under moving, relative RMS; the strict ocpp does not, and the cause is not known. On these two programs the best Faust fast-math build is one of them.</p>
</section>'''
    MLINE = (f"; motion on {len(mv)} programs: ocpp-nost/ocpp static {fx(gm(reg['static']))} steps {fx(gm(reg['steps']))} "
             f"moving {fx(gm(reg['moving']))} (worst {worst} {fx(reg['moving'][worst])}), best Faust moving/static {fx(bms)}, "
             f"witness max rel {wit[wmax]:.1e} ({wmax}), nonfinite {len(nonfinite)}; languages moving/static "
             + ', '.join(f"{lang} {'fm' if fm else 'strict'} {sc} {v[0]:.2f} ({v[1]}/{v[2]})" for (lang, fm, sc), v in LSUM.items()
                         if v and sc != 'steps'))

fr = lambda x: f'{x:.2f}'
sub = {'PBP': json.dumps(PBP, separators=(',', ':')), 'MOTION': MOTION, 'ROWS': '\n'.join(rows), 'HEAD': head, 'SOURCES': '\n'.join(src), 'EROWS': '\n'.join(erows), 'DROWS': '\n'.join(drows),
       'NPROG': str(len(st)), 'GS': fr(G('os')), 'GF': fr(G('of')), 'GSO': fr(G('oso')), 'CS': fr(G('cs')), 'CF': fr(G('cf')),
       'YS': fr(G('ys')), 'YF': fr(G('yf')), 'LS': fr(G('ls')), 'LF': fr(G('lf')), 'XS': fr(G('xs')), 'XF': fr(G('xf')), 'ONEW': fr(G('os', lambda x: x['n'] in NEW)), 'JITCPP': fr(G('jit')),
       'OCPPGAIN': fr(ocpp_gain), 'BESTGAIN': fr(best_gain),
       'CXXCPP': fr(G('xcpp')), 'CXXCMAJ': fr(G('xcmaj')), 'FLOWCXX': fr(G('lcxx')), 'FLOWCXXF': fr(G('lcxxf')),
       'FWINS': str(wins_s['faust']), 'OWINS': str(wins_s['onda']), 'CWINS': str(wins_s['cmaj']), 'YWINS': str(wins_s['ydsp']), 'LWINS': str(wins_s['flow']), 'XWINS': str(wins_s['cxx']),
       'VROWS': '\n'.join(vrows), 'FROWS': '\n'.join(frows), 'VBS': fr(g(vb['s'])), 'VBF': fr(g(vb['f'])),
       'NVS': str(nonfaust['s']), 'NVF': str(nonfaust['f']), 'NBOUND': str(nbound), 'GHZ': f'{GHZ:.2f}',
       'NFS': str(len(fl_ratio['s'])), 'NFF': str(len(fl_ratio['f'])), 'MEDS': fr(med(fl_ratio['s'])), 'MEDF': fr(med(fl_ratio['f'])),
       'NEARS': str(near(fl_ratio['s'])), 'NEARF': str(near(fl_ratio['f'])),
       'FFWINS': str(wins_f['faust']), 'OFWINS': str(wins_f['onda']), 'CFWINS': str(wins_f['cmaj']), 'YFWINS': str(wins_f['ydsp']), 'LFWINS': str(wins_f['flow']), 'XFWINS': str(wins_f['cxx'])}
out = open(f"{B}/report/template.html").read()
for k, v in sub.items():
    out = out.replace(f'%%{k}%%', v)
assert not re.findall(r'%%[A-Z]+%%', out), re.findall(r'%%[A-Z]+%%', out)
open(f"{B}/report/audio-dsl-bench.html", 'w').write(out)
print(f"{sub['NPROG']} programs; best Faust / onda {sub['GS']} {sub['GF']}, Cmajor {sub['CS']} {sub['CF']}, YDSP {sub['YS']} {sub['YF']}, C++ {sub['XS']} {sub['XF']}, Flow {sub['LS']} {sub['LF']}; "
      f"fastest strict F/O/C/Y/X/L {sub['FWINS']}/{sub['OWINS']}/{sub['CWINS']}/{sub['YWINS']}/{sub['XWINS']}/{sub['LWINS']}, "
      f"fast {sub['FFWINS']}/{sub['OFWINS']}/{sub['CFWINS']}/{sub['YFWINS']}/{sub['XFWINS']}/{sub['LFWINS']}; "
      f"best engine per program / best Faust {sub['VBS']} {sub['VBF']} (Faust not fastest on {sub['NVS']} {sub['NVF']}); "
      f"floors on {sub['NBOUND']} programs, fastest/floor median {sub['MEDS']} ({sub['NEARS']}/{sub['NFS']} within 0.9-1.15) "
      f"{sub['MEDF']} ({sub['NEARF']}/{sub['NFF']})" + MLINE)
