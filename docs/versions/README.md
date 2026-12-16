# Comparer des versions : compilateurs et portages

Le bench mesure deux choses qui évoluent séparément :

- **les compilateurs** : Faust, Onda, YDSP (YUP), Cmajor, et clang pour tout le C++ ;
- **les portages** : le code des programmes DSP dans chaque langage (`dsp/*.dsp`, `*.onda`,
  `*.cmajor`, `*.ydsp`, `*.cpp`).

Un gain peut venir de l'un ou de l'autre. Un compilateur qui progresse accélère le même code
source ; un portage réécrit accélère le programme avec le même compilateur. Pour savoir si un
compilateur progresse, il faut donc mesurer ses deux versions **sur les mêmes portages**.

## Les deux axes

Une mesure est un **run** `TOOLCHAIN@SOURCES` :

| | fichier versionné | contenu | construit par |
| --- | --- | --- | --- |
| toolchain | `toolchains/NOM.env` | révision de chaque compilateur, LLVM de libfaust, faustlibraries | `tools/toolchain.sh NOM` → `toolchains/NOM/` |
| sources | `sources/NOM.env` | révision git des portages de chaque langage | `tools/sources.sh NOM` → `build/sources/NOM/dsp/` |

Chaque révision citée dans `sources/` est sur `main` ou sous un tag `sources/...` (le tag
garde accessible le commit d'une pull request, même si elle est squashée ou abandonnée). Un
manifeste n'est plus modifié une fois que des résultats mesurés avec lui sont commités : un
nouvel état est un nouveau fichier.

Deux runs ne se comparent que sur un axe à la fois :

- **effet compilateur** : mêmes sources, toolchains différents
  (`2026-11@2026-11` contre `2026-12@2026-11`) ;
- **effet portage** : même toolchain, sources différentes
  (`2026-12@2026-11` contre `2026-12@onda-pr2`).

`report/compare.py` lit les deux manifestes et dit, pour chaque langage, ce que mesurent ses
rapports : `compiler`, `ports`, `control` (rien n'a changé : le bruit de mesure) ou `mixed`
(compilateur et portages ont changé ensemble : le rapport ne dit rien de l'un ni de l'autre).

## Sessions

Une **session** est un appel de `run_all.sh` qui mesure plusieurs runs en les alternant
programme par programme, pour qu'ils partagent l'état de la machine :

```bash
SESSION=compilers-2026-12 RUNS="2026-11@2026-11 2026-12@2026-11" ./run_all.sh
```

Les résultats vont dans `results/sessions/SESSION/RUN/` (avec `manifest.txt`), les
comparaisons dans `report/versions/SESSION/`. On ne compare que des runs d'une même session.
Les moteurs dont rien n'a changé (Cmajor et C++ quand seul Faust bouge, par exemple) donnent
le bruit de la session : ±0,3 % en moyenne géométrique dans les sessions ci-dessous.

Le moteur `best-fm` dépend d'une élection fcautotool faite avec la faust du toolchain :
`TOOLCHAIN=NOM tools/autotune_all.sh` écrit `results/elections/NOM/`.

## Sessions mesurées

| session | comparaison | page |
| --- | --- | --- |
| `compilers-2026-12` | compilateurs de novembre et de décembre 2026, portages de novembre | [compilers-2026-12.md](compilers-2026-12.md) |
| `onda-pr2` | portages Onda de la PR #2, avec les deux toolchains | [onda-pr2.md](onda-pr2.md) |
