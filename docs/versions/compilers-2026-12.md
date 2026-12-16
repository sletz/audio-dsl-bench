# Compilateurs de novembre et de décembre 2026

Session `compilers-2026-12`, 16 décembre 2026, Apple M5, mêmes portages des deux côtés
(`sources/2026-11`, le `dsp/` du commit 02140ee). Les rapports ci-dessous sont donc **l'effet
des compilateurs seuls**. Page de comparaison :
[`report/versions/compilers-2026-12/`](../../report/versions/compilers-2026-12/2026-11@2026-11-vs-2026-12@2026-11.html).

| | novembre (`toolchains/2026-11.env`) | décembre (`toolchains/2026-12.env`) |
| --- | --- | --- |
| Faust, moteurs `cpp-*` et `llvm-*` | master-dev `0b21bae83` (2.95.3) | master-dev `bbf112ac0` (2.97.0) |
| Faust, moteurs `ocpp*` et `best*` | certification-7 `7db73ba19` (2.94.1) | master-dev `bbf112ac0` (2.97.0) |
| Onda | 0.9.2 | 0.9.4 |
| YUP (YDSP) | `a25ec06f` | `8a33443f` (3.0.0) |
| Cmajor, clang, faustlibraries, LLVM de libfaust | 1.0.3209, Apple clang 21, `cd7555d`, LLVM 21.1.8 | inchangés |

Rapport temps(décembre) / temps(novembre) ; en dessous de 1, décembre est plus rapide.
Moyenne géométrique sur 38 programmes, puis le nombre de programmes plus rapides / à 5 % près /
plus lents :

| langage | meilleur moteur | meilleur strict (IEEE) | meilleur fast-math |
| --- | --- | --- | --- |
| Faust | **0,961** (5 / 23 / 10) | 0,930 (4 / 29 / 5) | 0,962 (5 / 23 / 10) |
| Onda | **0,998** (0 / 38 / 0) | 0,999 | 0,998 |
| YDSP | **0,820** (25 / 5 / 8) | 0,833 (24 / 11 / 3) | 0,816 (25 / 5 / 8) |
| Cmajor (témoin) | 0,998 (0 / 38 / 0) | 1,001 | 1,000 |
| C++ (témoin) | 1,001 (0 / 38 / 0) | 1,002 | 1,000 |

Cmajor et le C++ écrit à la main, dont rien n'a changé, restent à ±0,2 % : les écarts
ci-dessous sont des effets des compilateurs, pas du bruit. La session `onda-pr2`, mesurée une
heure plus tard, redonne les mêmes chiffres pour Faust (0,961) et YDSP (0,816).

![Faust](../../report/versions/compilers-2026-12/2026-11@2026-11-vs-2026-12@2026-11-faust.svg)

![YDSP](../../report/versions/compilers-2026-12/2026-11@2026-11-vs-2026-12@2026-11-ydsp.svg)

## Faust : de 2.95.3 et cert-7 à 2.97.0

### Ce qui a changé dans le compilateur

L'historique (466 commits de `0b21bae83` à `bbf112ac0`) se lit en deux parties :

1. **Le travail de certification-7 est intégré à master-dev** (rebasé : ses commits y ont
   d'autres hashes ; la pointe rebasée de cert-7 est `5d087780b`). Il apporte la forme normale
   n-aire (`9c375ee04`), les intervalles certifiés, et les réécritures de la forme de calcul,
   chacune avec un interrupteur : sommes partagées (`-shs`), sommes longues en sommes
   partielles (`-sl`), petits poids exacts (`-xw`), réciproques (`-rcp`), prises tardives
   (`-lt`), arithmétique entière (`-in`), puis, pour le C, le C++ et ocpp, le *settled regime*
   (`-st`), le mémo d'appel (`-mc`) et les gardes de sélection (`-gt`).
   **En novembre, les moteurs `ocpp*` et `best*` avaient déjà tout cela** (cert-7) ; les moteurs
   `cpp-*` et `llvm-*` (2.95.3) n'en avaient rien.
2. **76 commits après cert-7**, dont deux nouveaux interrupteurs actifs par défaut :
   - `-im` (*inline math*, `2720873ff`, `f131b3c41`) : en simple précision, `sinf`, `cosf`
     et `tanhf` sont remplacés par des polynômes écrits par Faust (au plus 2 ulp), en C, C++
     et ocpp, scalaire et `-vec` ; avec `-im`, les familles de termes d'ocpp passent par une
     « boucle de termes » vectorisable (`3f8c0f15b`, `213bbb88a`) ;
   - `-sip` (`df07c84c8`) : une puissance de deux entrée dans une puissance (oscillateurs DPW) ;
   - et des réécritures de la forme normale sans interrupteur : sommes affines écrites autour de
     leur racine (`c56216217`, `582e45661`, `821ac9928`, `03db94115`), puissance d'un monôme lue
     comme le monôme répété (`5f8190bd9`), puissances entières en produits (`6d50b8464`,
     `b9ef3fc15`).

Les options des moteurs `best-fm` ont été réélues avec 2.97 (`results/elections/2026-12/`).
Le détail des commits, avec leurs effets annoncés, est dans l'analyse de l'historique résumée
ici ; aucun ne change la contraction FMA (pas de pragma) ni `-ftz` (toujours 0).

### Ce que la mesure en montre

Rapport décembre / novembre par moteur, moyenne géométrique sur les 42 programmes :

| `cpp-scal` IEEE | `cpp-vec` IEEE | `ocpp` IEEE | `cpp-scal` fm | `cpp-vec` fm | `cpp-vec-acc` | `llvm-scal` | `llvm-vec` | `ocpp` fm | `best-fm` |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0,731 | 0,827 | 0,940 | 0,721 | 0,819 | 0,873 | 0,973 | 0,947 | 0,937 | 0,922 |

- **Le backend `-lang cpp` gagne 27 %** : il reçoit d'un coup toute la certification. Les plus
  grands gains sont ceux du *settled regime* et du mémo d'appel, à paramètres fixes (le cas
  favorable, voir `docs/param-motion.md`) : `hoa_octo` ×0,04 à ×0,06, `pitch_shifter` ×0,16,
  `flute` ×0,26, `virtual_analog` ×0,52, `dattorro` ×0,61.
- **Le meilleur moteur Faust ne gagne que 4 %**, parce que les moteurs cert-7 de novembre
  avaient déjà ces gains. Ce qui est nouveau pour eux vient de `-im` et de la boucle de termes :
  `additive64` ×0,15 (`best-fm` 81,9 → 24,1 ns ; strict ×0,18), `tanh_drive` ×0,30,
  `fm_pad` ×0,31, `sine` ×0,83.
- **Régressions** (moteur le plus rapide de chaque mois) :
  - `autopan` ×1,28 (ocpp ×1,48 à ×1,61) : **`-im`**. Le `tanh` et les `sin`/`cos` inline sont
    plus lents que la libm d'Apple ici ; avec `-noim`, ocpp revient de 5,18 à 3,30 ns (banc
    flash de fcautotool, même machine).
  - `exciter` ×1,16 (ocpp ×1,37 à ×1,44) : aucun interrupteur ne le rattrape (tous à 7,19 ns,
    cert-7 : 5,38 ns). En partie `5f8190bd9` (puissance d'un monôme) : le cube de la
    saturation, `(g·x)³`, devient `g³·x³` avec deux `faustpower<3>` dans la boucle ; ocpp passe
    de 6,52 à 7,20 ns sur ce seul commit. Le reste, 5,4 → 6,8 ns, est antérieur au 10 décembre
    (avant `c56216217`), non attribué.
  - `diode_ladder` ×1,13 (`ocpp-fm` ×1,23) : en partie les sommes partagées, `-noshs` ramène
    ocpp de 14,2 à 13,0 ns (cert-7 : 11,4 ns) ; le reste n'est pas attribué.
  - `moog_vcf` ×1,34, `noise_gate` ×1,25, `crybaby` : moteurs LLVM (`llvm-scal` ×1,34, ×1,29,
    ×1,45), non attribué.
  - `diffuser32` en `-vec` : `cpp-vec` ×1,54 à ×1,89, `llvm-vec` ×2,55 ; le code vectoriel
    passe de 66 à 176 boucles (chaque allpass découpé en plus de boucles, sans doute les nœuds
    IIR de la forme normale et `29e7accc3`) ; hypothèse non vérifiée.
- **`-vec` et Accelerate** : `cpp-vec-acc` ne gagne que ×0,873 ; avec `-im`, `sinf`/`cosf`/`tanhf`
  ne sont plus des appels que `-fveclib=Accelerate` peut remplacer par ses versions vectorielles.

### Justesse

- **La LLVM de 2.97 calcule faux sur `flute` et `virtual_analog`** : écart relatif aux
  autres moteurs de 0,26 et 0,83 (novembre : 4e-4 et 0), pour `llvm-scal`, `llvm-vec` et
  `llvm48`. Les moteurs C++ et ocpp de 2.97 s'accordent entre eux et avec les portages.
- **`virtual_analog` a changé de valeur.** En novembre, `cpp-scal` (2.95.3) coïncidait
  exactement avec les quatre portages indépendants (Onda, Cmajor, C++, YDSP) et cert-7 s'en
  écartait de 0,75 % ; en décembre, `cpp-scal` et `ocpp` (2.97) s'accordent, à 0,75 % des
  quatre portages. La forme normale de cert-7, gardée en 2.97, change ce que calcule ce
  programme : reste à savoir laquelle des deux sorties est juste.
- La référence `cpp-scal` elle-même a changé (forme normale, lisseurs en simple précision écrits
  par leur erreur `727996a11`, `-im`) : les écarts des portages à `flute` passent de 2e-5 à
  1,5e-3. Le harness compare chaque run à la `cpp-scal` de son propre toolchain.

## Onda : de 0.9.2 à 0.9.4

Aucun effet mesurable : ×0,998, aucun programme hors de ±5 %, et la même chose (×0,999) sur
les portages réécrits de la PR #2 (session `onda-pr2`).

Le changement visible de 0.9.3 est le **mode flottant par défaut** : la réassociation, la
contraction FMA et l'oubli du signe de zéro sont désormais permis sans `--fast-math`
(`--strict-math` pour l'arithmétique stricte, l'ancien défaut). `build.sh` passe
`--strict-math` au moteur `onda` quand le compilateur le connaît ; sans cela, la comparaison
aurait mêlé un changement de contrat à celui du compilateur. Les autres changements touchent le
langage et la bibliothèque standard (latence déclarée, `onda fmt`, enveloppes, lisseurs),
que les portages n'utilisent pas, et deux passes MIR (masques des compteurs qui bouclent sur
une puissance de deux, réductions ordonnées) sans effet ici.

## YDSP : de YUP `a25ec06f` à 3.0.0

×0,820 : le compilateur qui progresse le plus sur cette période. Le gros du changement est
« YDSP improvements » (#271, `2fc64276`, 25 novembre) : vectoriseur SLP, distribution de la
boucle d'échantillons, forme SSA, ordonnancement, promotion des tableaux d'état en registres,
passes fast-math, et une version révisée du correctif asmjit des déplacements de pile AArch64
(x16 n'est plus réservé que si la pile dépasse la portée des offsets). #308 ne concerne que
x86-64 ; #309 ajoute un backend C sans changer le JIT asmjit mesuré ici.

- Gains : `additive64` ×0,19 (173,6 → 32,5 ns), `hoa_decoder` ×0,40, `fir32c` ×0,49,
  `violin` ×0,52, `hoa_octo` ×0,57, `clarinet` ×0,57, `dattorro` ×0,60, `biquad8` ×0,63,
  `zita_rev` ×0,72.
- Régressions : `svf_mod` ×1,46, `filter_bank` ×1,42, `exciter` ×1,38, `distortion` ×1,26,
  `freeverb` ×1,12, `autopan` ×1,10, non attribuées.

YUP 3.0.0 renvoie le graphe compilé dans un `std::unique_ptr` et `yup_dsp_jit` dépend de
`yup_yaml` et `yup_audio_mpe` : `tools/ydsp/` s'adapte aux deux versions.

## Cmajor et C++

Inchangés (Cmajor 1.0.3209, Apple clang 21) : ce sont les témoins de la session.

## Limites

- Les élections fcautotool se font à paramètres fixes, avec un jury qui ignore les
  interrupteurs de 2.97 : voir la branche `fcautotool-faust-2.97` de faustcompilerbenchtool
  (candidats `noim`, `nosl`, `nofam`, `noshs`, et `--motion`).
- Tout est mesuré à paramètres fixes : les gains du *settled regime* et du mémo d'appel sont
  ceux du meilleur cas.
- La libfaust de novembre avait été construite avec un LLVM non noté. Le toolchain 2026-11 la
  reconstruit avec LLVM 21.1.8 : ses moteurs `llvm-*` diffèrent des chiffres commités le
  25 novembre (`flute`, `llvm-scal` : 37,4 ns commité, 26,8 ns reconstruit).
