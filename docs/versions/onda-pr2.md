# Portages Onda de la PR #2

Session `onda-pr2`, 16 décembre 2026, Apple M5. La
[PR #2](https://github.com/sletz/audio-dsl-bench/pull/2) (vitreo12, « Improve Onda code and
record Linux benchmarks », tête `7fa7df8d5`, tag `sources/onda-pr2`) réécrit les 42 portages
Onda, ajoute `dsp/common/` et dix variantes `*_explicit_loops.onda`, et aligne `fdn8` sur le
mélange Hadamard dense de Faust (`ef54662`). Elle a été mesurée par son auteur avec Onda 0.9.3
sur x86-64. Elle ne touche aucun autre langage.

Trois runs, alternés programme par programme :

| run | compilateurs | portages Onda |
| --- | --- | --- |
| `2026-12@2026-11` | décembre (Onda 0.9.4) | novembre |
| `2026-11@onda-pr2` | novembre (Onda 0.9.2) | PR #2 |
| `2026-12@onda-pr2` | décembre (Onda 0.9.4) | PR #2 |

Comparaisons :
[effet des portages](../../report/versions/onda-pr2/2026-12@2026-11-vs-2026-12@onda-pr2.html),
[effet du compilateur sur les nouveaux portages](../../report/versions/onda-pr2/2026-11@onda-pr2-vs-2026-12@onda-pr2.html).

## Résultat

| | meilleur moteur Onda | `onda` (strict) | `onda-fm` |
| --- | --- | --- | --- |
| **effet des portages** (compilateur fixe, Onda 0.9.4) | **0,792** (21 / 14 / 3) | 0,780 | 0,771 |
| **effet du compilateur** 0.9.2 → 0.9.4 (portages de la PR) | **0,999** (1 / 37 / 0) | 1,003 | 1,001 |
| effet du compilateur 0.9.2 → 0.9.4 (portages de novembre, session `compilers-2026-12`) | 0,998 (0 / 38 / 0) | 0,999 | 0,998 |

Tout le progrès d'Onda sur cette période vient de la réécriture des portages ; le compilateur
n'en apporte aucun, sur les anciens comme sur les nouveaux portages. Les autres langages, dont
rien ne change dans la comparaison des portages, restent à ±0,3 % (témoins).

![Onda, effet des portages](../../report/versions/onda-pr2/2026-12@2026-11-vs-2026-12@onda-pr2-onda.svg)

Les écarts à la référence `cpp-scal` ne bougent pas (`fdn8` 3,9e-7, `clarinet` 6,8e-6,
`additive64` 7,3e-4) : les nouveaux portages calculent la même chose.

## Ce que font les réécritures

Rapport PR / novembre, `onda` strict et `onda-fm` :

- **Le travail d'un compilateur, fait à la main dans le portage.**
  - `autopan` (×0,29 / ×0,14) : le portage teste si la phase lissée est posée
    (`phase_settled`) et sort `cos`/`sin` de la boucle, ce que Faust 2.97 fait seul avec son
    *settled regime* et son mémo d'appel ; il saute aussi le `tanh` quand `shape` vaut 0, sa
    valeur par défaut.
  - `pitch_shifter` (×0,19 / ×0,15) : le `fmod` de la ligne de lecture devient au plus deux
    soustractions, comme le `faustfmod` de Faust 2.97 (`a70ba72ac`).
  - `fdn8` (×0,32 / ×0,37) : les signes de la matrice de Hadamard sont calculés à la
    compilation (`const def`) et les lignes rangées dans un seul tableau.
- Ensuite : `frenchbell` ×0,47, `zita_rev` ×0,51 / ×0,49, `flute` ×0,54 / ×0,50, `fir32c`
  ×0,56, `hoa_decoder` ×0,61, `hoa_octo` ×0,88 / ×0,55, `noise_gate` ×0,90 / ×0,56.
- Plus lents : `clarinet` ×1,75 / ×1,55, `additive64` ×1,24 / ×1,61 (les 64 partiels rangés
  dans un tableau avant d'être sommés), `violin` en fast-math ×1,10.

## Ce que cela veut dire pour la comparaison des langages

Une partie de ces gains ne vient pas d'une meilleure écriture du même algorithme, mais d'un
travail que le compilateur Faust fait seul et que le portage Onda reproduit à la main (*settled
regime*, mémo d'appel, `fmod` sans appel), et une partie exploite les valeurs par défaut des
paramètres, fixes pendant toute la mesure (`autopan`). Mesurés à paramètres fixes, les deux
donnent le meilleur cas. C'est un argument pour mesurer aussi avec des paramètres qui bougent
(`docs/param-motion.md`), pour tous les langages : c'est là que se sépare ce que sait faire un
compilateur de ce qu'un portage suppose de ses entrées.

Les variantes `*_explicit_loops.onda` (moteur `onda-block` de la PR) ne sont pas mesurées ici :
le harness de `main` ne connaît que `onda` et `onda-fm`.
