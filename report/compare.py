"""Compares two measured runs (TOOLCHAIN@SOURCES) of one session: OUT/A-vs-B.html, OUT/A-vs-B.json and
one SVG per language, OUT/A-vs-B-LANG.svg (the best engine of each language, all contracts).

    python3 report/compare.py . A B --results results/sessions/SESSION [--out report/versions/SESSION]

reads RESULTS/A and RESULTS/B (results.tsv, results_nocontract.tsv and manifest.txt, written by
TOOLCHAINS="A B" ./run_all.sh). For each program, the ratio is time(B) / time(A) of the same
selection of engines: below 1x, B is faster. The bars use a log scale symmetric around 1x; the
right column gives the ratio and the engine that is the fastest in B. Variants are left out."""
import collections, html, json, math, os, sys

B = sys.argv[1]
A_NAME, B_NAME = sys.argv[2], sys.argv[3]
RES = sys.argv[sys.argv.index('--results') + 1]
RES = RES if os.path.isabs(RES) else os.path.join(B, RES)
OUT = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else os.path.join('report', 'versions', os.path.basename(RES.rstrip('/')))
OUT = OUT if os.path.isabs(OUT) else os.path.join(B, OUT)
os.makedirs(OUT, exist_ok=True)
TIE = 0.05   # "within 5 percent"


def load(path):
    R = collections.defaultdict(dict)
    if os.path.exists(path):
        for l in open(path):
            f = l.rstrip('\n').split('\t')
            if len(f) > 2:
                R[f[0]][f[1]] = float(f[2])
    return R


def results(name):
    d = os.path.join(RES, name)
    R = load(f"{d}/results.tsv")
    for n, r in load(f"{d}/results_nocontract.tsv").items():
        for k in ('cpp-scal', 'cpp-vec', 'ocpp', 'ocpp48', 'cmaj-cpp', 'cxx', 'flow'):
            if k in r:
                R[n][k + '-ieee'] = r[k]
    man = open(f"{d}/manifest.txt").read() if os.path.exists(f"{d}/manifest.txt") else ''
    return R, man


RA, MAN_A = results(A_NAME)
RB, MAN_B = results(B_NAME)


def fields(man):
    """manifest.txt -> {key: value}: 'faust-ref   0b21bae83  FAUST Version 2.95.3', 'src-onda    7fa7df8d5  files 09cbaa8837df  (...)'."""
    out = {}
    for l in man.splitlines():
        k, _, v = l.partition(' ')
        out[k] = v.strip()
    return out


FA, FB = fields(MAN_A), fields(MAN_B)
# the toolchain lines that compile each language (clang compiles every C++ output), and its ports
TOOLS = {'faust': ['faust-ref', 'faust-cert', 'libfaust', 'faustlib', 'fcautotool', 'clang'], 'onda': ['onda'],
         'ydsp': ['yup'], 'cmaj': ['cmaj', 'clang'], 'cxx': ['clang'], 'flow': ['flow', 'clang']}


def ports_id(f, lang):
    v = f.get(f'src-{lang}')
    if v:
        return v.split('files ')[1].split()[0] if 'files ' in v else v
    return f.get('sources', '?')   # a run on dsp/ of the working tree


def axis(lang):
    """What a ratio of this language measures, from the two manifests."""
    # the bench and the machine, when both manifests record them (since December 2026)
    around = [k for k, same in (('bench', lambda v: v.split('files ')[-1].split(',')[0]), ('machine', str))
              if k in FA and k in FB and same(FA[k]) != same(FB[k])]
    if around:
        return 'mixed', ' and '.join(around) + ' changed between the runs: not separable'
    tools = [k for k in TOOLS[lang] if FA.get(k) != FB.get(k)]
    ports = ports_id(FA, lang) != ports_id(FB, lang)
    if tools and ports:
        return 'mixed', 'compilers and ports both changed: not separable'
    if tools:
        return 'compiler', 'compiler effect (same ports): ' + ', '.join(tools)
    if ports:
        return 'ports', 'port effect (same compilers)'
    return 'control', 'nothing changed: measurement noise'

# programs in report order; the variants stay out, as in the means of the main report
PROGS = ['sine', 'fm_pad', 'additive64', 'noise', 'bubble', 'virtual_analog', 'tanh_drive', 'distortion', 'compressor',
         'noise_gate', 'exciter', 'biquad8', 'peq10', 'svf_mod', 'fir32c', 'crybaby', 'moog_vcf', 'diode_ladder',
         'filter_bank', 'phaser', 'flanger', 'pitch_shifter', 'autopan', 'hoa_decoder_x', 'mixer16_x', 'hoa_octo',
         'freeverb', 'fdn8', 'diffuser32', 'zita_rev', 'dattorro', 'greyhole', 'tapiir', 'clarinet', 'violin',
         'frenchbell', 'karplus', 'flute']
# languages: (key, label, strict engines, fast-math engines); C++ and Cmajor are controls when their compiler is unchanged;
# a language measured in neither run (Flow before its ports) is left out
LANGS = [('faust', 'Faust', ['cpp-scal-ieee', 'cpp-vec-ieee', 'ocpp-ieee', 'ocpp48-ieee'],
          ['cpp-scal-fm', 'cpp-vec-fm', 'cpp-vec-acc', 'llvm-scal', 'llvm-vec', 'llvm48', 'ocpp-fm', 'best-fm', 'best48-fm']),
         ('onda', 'Onda', ['onda'], ['onda-fm']),
         ('ydsp', 'YDSP', ['ydsp'], ['ydsp-fm']),
         ('cmaj', 'Cmajor', ['cmaj-cpp-ieee', 'cmaj-jit'], ['cmaj-cpp-fm', 'cmaj-jit-fm']),
         ('cxx', 'C++', ['cxx-ieee'], ['cxx-fm']),
         ('flow', 'Flow', ['flow-ieee'], ['flow-fm'])]
MODES = [('best', 'best engine'), ('strict', 'best strict (IEEE) engine'), ('fast', 'best fast-math engine')]


def pick(r, keys):
    have = [(r[k], k) for k in keys if k in r]
    return min(have) if have else (None, None)


def rows_for(keys):
    """[(program, ratio B/A, best engine in B, best engine in A, ns in A, ns in B)] for one selection of engines."""
    out = []
    for n in PROGS:
        if n not in RA or n not in RB:
            continue
        ta, ka = pick(RA[n], keys)
        tb, kb = pick(RB[n], keys)
        if ta and tb:
            out.append((n, tb / ta, kb, ka, ta, tb))
    return out


def geo(rows):
    return math.exp(sum(math.log(r[1]) for r in rows) / len(rows)) if rows else float('nan')


def verdict(x):
    return 'tie' if abs(x - 1) <= TIE else ('faster' if x < 1 else 'slower')


def fmt_ratio(x):
    return f"{x:.3f}×"


SVG_STYLE = """
.bg{fill:#ffffff}.ink{fill:#1f2328}.ink2{fill:#59636e}.axis{stroke:#59636e}.grid{stroke:#d1d9e0}
.faster{fill:#2a78d6}.tie{fill:#8c959f}.slower{fill:#d1453b}
@media (prefers-color-scheme: dark){.bg{fill:#1a1a1a}.ink{fill:#f0f6fc}.ink2{fill:#9198a1}.axis{stroke:#9198a1}
.grid{stroke:#3d444d}.faster{fill:#4a8ae6}.tie{fill:#6e7681}.slower{fill:#e5675d}}
text{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Helvetica,Arial,sans-serif;font-size:13px}
"""


def svg_chart(rows, title, standalone=False):
    """The chart of the reference image: one bar per program from 1x, sorted from the slowest down to the
    fastest, log scale symmetric around 1x, ratio and best engine of B on the right."""
    rows = sorted(rows, key=lambda r: -r[1])
    W, ROW, TOP = 960, 24, 78
    NAMEX, PL, PR, VX = 12, 190, 640, 730
    cx = (PL + PR) / 2
    m = max([abs(math.log(r[1])) for r in rows] + [math.log(1.25)])
    xof = lambda x: cx + math.log(x) / m * (PR - PL) / 2
    H = TOP + ROW * len(rows) + 40
    e = html.escape
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" role="img" aria-label="{e(title)}">']
    s.append(f'<style>{SVG_STYLE}</style>')
    s.append(f'<rect class="bg" x="0" y="0" width="{W}" height="{H}" rx="6"/>')
    s.append(f'<text class="ink" x="{NAMEX}" y="24" style="font-weight:600;font-size:15px">{e(title)}</text>')
    lx = NAMEX
    for cls, lab in (('faster', f'{B_NAME} is faster'), ('tie', f'within {int(TIE * 100)} percent'), ('slower', f'{B_NAME} is slower')):
        s.append(f'<rect class="{cls}" x="{lx}" y="40" width="12" height="12" rx="2"/>'
                 f'<text class="ink2" x="{lx + 18}" y="51">{e(lab)}</text>')
        lx += 30 + 7.4 * len(lab)
    g = geo(rows)
    nf = sum(verdict(r[1]) == 'faster' for r in rows); ns = sum(verdict(r[1]) == 'slower' for r in rows)
    s.append(f'<text class="ink2" x="{W - 12}" y="51" text-anchor="end">geometric mean {fmt_ratio(g)} · '
             f'{nf} faster, {len(rows) - nf - ns} within {int(TIE * 100)}%, {ns} slower</text>')
    y0, y1 = TOP - 8, TOP + ROW * len(rows)
    s.append(f'<line class="axis" x1="{cx}" y1="{y0}" x2="{cx}" y2="{y1}" stroke-width="1.5"/>')
    for i, (n, x, kb, ka, ta, tb) in enumerate(rows):
        y = TOP + i * ROW
        cls = verdict(x)
        x0, x1 = sorted((cx, xof(x)))
        w = max(x1 - x0, 3)
        if x1 - x0 < 3:
            x0 = cx - 1.5
        tip = f'{n}: {fmt_ratio(x)}  ({A_NAME} {ka} {ta:.3f} ns → {B_NAME} {kb} {tb:.3f} ns)'
        s.append(f'<g><title>{e(tip)}</title>'
                 f'<text class="ink" x="{NAMEX}" y="{y + 13}">{e(n)}</text>'
                 f'<rect class="{cls}" x="{x0:.1f}" y="{y + 2}" width="{w:.1f}" height="14" rx="3"/>'
                 f'<text class="ink" x="{VX}" y="{y + 13}" text-anchor="end">{fmt_ratio(x)}</text>'
                 f'<text class="ink2" x="{VX + 10}" y="{y + 13}">{e(kb)}</text></g>')
    for t in (math.exp(-m), 1.0, math.exp(m)):
        s.append(f'<text class="ink2" x="{xof(t):.1f}" y="{y1 + 24}" text-anchor="middle">{fmt_ratio(t) if t != 1 else "1×"}</text>')
    s.append('</svg>')
    return '\n'.join(s)


# every chart: per language, the three modes and each engine on its own
charts = []   # (id, language label, selection label, rows)
for key, label, strict, fast in LANGS:
    for mode, mlabel in MODES:
        keys = {'best': strict + fast, 'strict': strict, 'fast': fast}[mode]
        charts.append((f'{key}-{mode}', label, mlabel, rows_for(keys)))
    for k in strict + fast:
        charts.append((f'{key}-{k}', label, f'engine {k}', rows_for([k])))
charts = [c for c in charts if c[3]]
LANGS = [l for l in LANGS if any(c[1] == l[1] for c in charts)]

prefix = f"{A_NAME}-vs-{B_NAME}"
for key, label, *_ in LANGS:
    c = next((c for c in charts if c[0] == f'{key}-best'), None)
    if c:
        open(f"{OUT}/{prefix}-{key}.svg", 'w').write(svg_chart(c[3], f'{label}: {B_NAME} / {A_NAME}, {c[2]} ({axis(key)[0]})') + '\n')

# summary: geometric mean and counts per language and mode
summary = []
for key, label, *_ in LANGS:
    cells = []
    for mode, _ in MODES:
        c = next((c for c in charts if c[0] == f'{key}-{mode}'), None)
        if not c:
            cells.append(None); continue
        rows = c[3]
        cells.append((geo(rows), sum(verdict(r[1]) == 'faster' for r in rows), sum(verdict(r[1]) == 'tie' for r in rows),
                      sum(verdict(r[1]) == 'slower' for r in rows), min(rows, key=lambda r: r[1]), max(rows, key=lambda r: r[1])))
    summary.append((key, label, cells))
json.dump({'a': A_NAME, 'b': B_NAME, 'axis': {k: axis(k) for k, *_ in LANGS}, 'summary': {k: {m: c[:4] if c else None for (m, _), c in zip(MODES, cells)} for k, _, cells in summary},
           'charts': {cid: [{'program': n, 'ratio': round(x, 4), 'best_b': kb, 'best_a': ka, 'ns_a': ta, 'ns_b': tb}
                            for n, x, kb, ka, ta, tb in rows] for cid, _, _, rows in charts}},
          open(f"{OUT}/{prefix}.json", 'w'), indent=1)

e = html.escape
def cls_of(x):
    return {'faster': 'f', 'tie': 't', 'slower': 's'}[verdict(x)]


summ_rows = []
for key, label, cells in summary:
    tds = []
    for c in cells:
        if not c:
            tds.append('<td>–</td>'); continue
        g, nf, nt, ns, lo, hi = c
        tds.append(f'<td><b class="{cls_of(g)}">{fmt_ratio(g)}</b><br><small>{nf} / {nt} / {ns}<br>'
                   f'{e(lo[0])} {fmt_ratio(lo[1])} … {e(hi[0])} {fmt_ratio(hi[1])}</small></td>')
    ax = axis(key)
    summ_rows.append(f'<tr><th>{e(label)}<br><small class="ax-{ax[0]}">{e(ax[1])}</small></th>{"".join(tds)}</tr>')

options = []
for key, label, *_ in LANGS:
    opts = ''.join(f'<option value="{cid}">{e(sel)}</option>' for cid, l, sel, _ in charts if l == label)
    if opts:
        options.append(f'<optgroup label="{e(label)}">{opts}</optgroup>')
LKEY = {label: key for key, label, *_ in LANGS}
panels = ''.join(f'<div class="panel" id="p-{cid}" hidden><p class="muted">{e(axis(LKEY[l])[1])}</p>'
                 f'{svg_chart(rows, f"{l}: {B_NAME} / {A_NAME}, {sel} ({axis(LKEY[l])[0]})")}</div>'
                 for cid, l, sel, rows in charts)

# every engine, every program: B/A
all_eng = [k for _, _, s_, f_ in LANGS for k in s_ + f_]
eng = [k for k in all_eng if any(k in RA.get(n, {}) and k in RB.get(n, {}) for n in PROGS)]
head = ''.join(f'<th class="v">{e(k)}</th>' for k in eng)
body = []
for n in PROGS:
    if n not in RA or n not in RB:
        continue
    tds = []
    for k in eng:
        if k in RA[n] and k in RB[n]:
            x = RB[n][k] / RA[n][k]
            tds.append(f'<td class="{cls_of(x)}" title="{RA[n][k]:.3f} → {RB[n][k]:.3f} ns">{x:.2f}</td>')
        else:
            tds.append('<td></td>')
    body.append(f'<tr><th>{e(n)}</th>{"".join(tds)}</tr>')

page = f"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>audio-dsl-bench: {e(B_NAME)} against {e(A_NAME)}</title>
<style>
:root{{--bg:#f7f8f7;--surface:#fff;--fg:#1d2421;--muted:#5d6763;--rule:#d9dedb;--f:#2a78d6;--t:#8c959f;--s:#d1453b;
--fbg:#dcebfb;--sbg:#f9dedb;color-scheme:light dark}}
@media (prefers-color-scheme: dark){{:root{{--bg:#141917;--surface:#1b2220;--fg:#e3e8e5;--muted:#9aa5a0;--rule:#2e3835;
--f:#4a8ae6;--t:#6e7681;--s:#e5675d;--fbg:#1c3350;--sbg:#4a2421}}}}
body{{margin:0;background:var(--bg);color:var(--fg);font:15px/1.5 -apple-system,BlinkMacSystemFont,'Segoe UI',Helvetica,Arial,sans-serif}}
main{{max-width:1000px;margin:0 auto;padding:24px}}
h1{{font-size:24px;margin:0 0 4px}} h2{{font-size:18px;margin:32px 0 8px}} p{{max-width:72ch}}
.muted,small{{color:var(--muted)}}
.man{{display:grid;grid-template-columns:1fr 1fr;gap:12px}}
pre{{background:var(--surface);border:1px solid var(--rule);border-radius:6px;padding:10px;font-size:11.5px;overflow:auto;margin:0}}
table{{border-collapse:collapse;background:var(--surface)}} td,th{{border:1px solid var(--rule);padding:4px 8px;text-align:center}}
th{{text-align:left;font-weight:600}} b.f{{color:var(--f)}} b.s{{color:var(--s)}} b.t{{color:var(--muted)}}
.all td{{font:12px ui-monospace,Menlo,monospace;padding:2px 4px}} .all td.f{{background:var(--fbg)}} .all td.s{{background:var(--sbg)}}
.all th.v{{writing-mode:vertical-rl;transform:rotate(180deg);font:12px ui-monospace,Menlo,monospace;padding:4px 2px}}
.ax-mixed{{color:var(--s);font-weight:600}} .scroll{{overflow-x:auto}} select{{font:inherit;padding:4px 8px;margin:8px 0}} svg{{max-width:100%;height:auto}}
</style></head><body><main>
<h1>{e(B_NAME)} against {e(A_NAME)}</h1>
<p class="muted">Ratio time({e(B_NAME)}) / time({e(A_NAME)}) per program, median ns per sample of the same selection of
engines in both runs: below 1×, {e(B_NAME)} is faster. The two toolchains ran one after the other for each program
(<code>TOOLCHAINS="{e(A_NAME)} {e(B_NAME)}" ./run_all.sh</code>), so that they share the state of the machine. Engines of a
language whose compiler did not change (see the manifests) show the noise of the measurement.</p>
<div class="man"><pre>{e(MAN_A)}</pre><pre>{e(MAN_B)}</pre></div>
<h2>Summary</h2>
<p class="muted">Geometric mean of the ratios over {len(PROGS)} programs; then faster / within {int(TIE * 100)}% / slower, and the
extreme programs.</p>
<p class="muted">Under each language, what its ratios measure, read from the manifests: the <b>compiler
effect</b> needs the same ports in both runs, the <b>port effect</b> the same compilers. When both changed, the
ratio mixes them and says nothing about either.</p>
<table><tr><th></th>{''.join(f'<th>{e(m)}</th>' for _, m in MODES)}</tr>{''.join(summ_rows)}</table>
<h2>Per program</h2>
<select id="sel">{''.join(options)}</select>
{panels}
<h2>Every engine</h2>
<p class="muted">Ratio {e(B_NAME)} / {e(A_NAME)} of each engine; blue faster, red slower by more than {int(TIE * 100)}%.</p>
<div class="scroll"><table class="all"><tr><th></th>{head}</tr>{''.join(body)}</table></div>
</main>
<script>
const sel=document.getElementById('sel');
function show(){{document.querySelectorAll('.panel').forEach(p=>p.hidden=p.id!=='p-'+sel.value);location.hash=sel.value}}
if(location.hash&&document.getElementById('p-'+location.hash.slice(1)))sel.value=location.hash.slice(1);
sel.onchange=show;show();
</script></body></html>
"""
open(f"{OUT}/{prefix}.html", 'w').write(page)
print(os.path.relpath(f"{OUT}/{prefix}.html", B))
for key, label, cells in summary:
    print(f"  {label:7s} [{axis(key)[0]}] " + '  '.join(f"{m}: {fmt_ratio(c[0])} ({c[1]}/{c[2]}/{c[3]})" if c else f"{m}: -" for (m, _), c in zip(MODES, cells)))
