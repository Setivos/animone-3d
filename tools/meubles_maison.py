#!/usr/bin/env python3
"""Les meubles de la maison à agrandir (idées 11 à 15, steve 2026-12-23 ; style cosy et chibi), dans contenu/meubles3d.json :
  - les quatre ensembles cottage, forêt, mer et hiver : lit, table, chaise, armoire, lampe, tapis (des « variantes » des meubles) ;
  - le jardin : clôtures, muret et haie qui se relient (« relier »), chemins (« plat »), fontaine, banc, lampion, arche, balançoire… ;
  - la maison : escaliers, échelle du grenier, escabeau du chantier, livre d'or, verrière de la véranda.

  python3 tools/meubles_maison.py          tout
  python3 tools/meubles_maison.py lit …    seulement ces sortes

Même façon de faire que tools/meubles3d.py (dos vers -z, face vers +z, une case). Tout reste modifiable : admin → Modèles 3D → Meubles."""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from batiments3d import Modele, RACINE, CREME, BOIS, BOIS2, FONCE, PIERRE
from meubles3d import bois, pieds, plante, coussin, battant, MIEL, OR, ROSE, MENTHE, CIEL, BEURRE, CORAIL, LILAS
VARIANTES, NEUFS = {}, {}
def var(sorte, style):
    def d(f): VARIANTES[(sorte, style)] = f; return f
    return d
def neuf(sorte, nom, **k):
    def d(f): NEUFS[sorte] = (nom, f, k); return f
    return d
BLANC, NEIGE, MOUSSE, BLEU, GLACE = '#fffaf2', '#f6fbff', '#7fae62', '#5f9fd0', '#bfe2f4'
def fleur(m, x, y, z, r, c, **k):
    m.boule(x, y, z, r, r * .8, r, c, seg=7, lat=4, **k); m.boule(x, y + r * .55, z + r * .35, r * .4, r * .4, r * .4, '#fff0a8', seg=6, lat=4, **k)
def champi(m, x, y, z, r, c='#e0604e'):
    m.tube(x, y + r * .5, z, r * .38, r, CREME, seg=8, bas=1.15, haut=.9); m.boule(x, y + r * 1.05, z, r, r * .62, r, c, seg=10, lat=6)
    for i in range(4): a = 1.57 * i + .5; m.boule(x + r * .62 * math.sin(a), y + r * 1.38, z + r * .62 * math.cos(a), r * .17, r * .13, r * .17, BLANC, seg=6, lat=4)
def flocon(m, x, y, z, r, c=BLANC):
    for a in (0, 60, 120): m.boite(x, y, z, r, r * .13, .006, c, rot=(0, 0, a), lum=.3)
def coquille(m, x, y, z, r, c=ROSE):
    m.boule(x, y, z, r, r * .85, r * .35, c, seg=10, lat=6); [m.boite(x + r * .5 * s, y + r * .1, z + r * .3, r * .06, r * .5, r * .05, BLANC, rot=(0, 0, -24 * s)) for s in (-1, 0, 1)]
def literie(m, l, drap, couv, tex, rep=2):
    m.boite(0, .265, 0, l - .015, .06, .43, '#fffaf0', tex='matelas', rep=2); m.boite(0, .3, .13, l + .012, .062, .31, couv, tex=tex, rep=rep)
    m.tube(0, .335, -.18, .04, 2 * l + .03, drap, seg=8, rot=(0, 0, 90)); m.boule(0, .37, -.31, .2, .085, .11, '#ffffff', seg=10, lat=6)

# ------------------------------------------------------------------------------------------------ cottage : bois blanc, fleurs, petits cœurs
@var('lit', 'cottage')
def _(m):
    for s in (-1, 1): m.tube(s * .35, .42, -.45, .035, .84, BLANC, seg=8); m.boule(s * .35, .86, -.45, .055, .055, .055, ROSE, seg=8, lat=5); m.tube(s * .35, .2, .46, .035, .4, BLANC, seg=8); m.boule(s * .35, .42, .46, .05, .05, .05, ROSE, seg=8, lat=5)
    bois(m, 0, .46, -.46, .35, .2, .022, BLANC, tex='bardage'); m.tube(0, .66, -.46, .24, .045, BLANC, seg=16, rot=(90, 0, 0)); m.coeur(0, .6, -.425, .075, ROSE); bois(m, 0, .22, .46, .34, .11, .022, BLANC); bois(m, 0, .17, 0, .35, .06, .45, BLANC)
    literie(m, .33, '#ffd9e0', '#ffffff', 'papier-fleurs', 1.6); coussin(m, .1, .43, -.22, .09, ROSE, rot=(-35, 0, 12))
    for i in range(5): a = math.radians(-60 + 30 * i); fleur(m, .3 * math.sin(a), .6 + .27 * math.cos(a), -.42, .04, (ROSE, BLANC, BEURRE)[i % 3])
@var('table', 'cottage')
def _(m):
    m.tube(0, .2, 0, .07, .38, BLANC, seg=10, bas=1.3, haut=.9); m.tube(0, .03, 0, .2, .05, BLANC, seg=12); m.tube(0, .4, 0, .43, .05, BLANC, seg=20); m.tube(0, .435, 0, .445, .02, '#ffffff', seg=20, tex='papier-fleurs', rep=1.4); m.tube(0, .4, 0, .45, .07, '#ffdfe5', seg=20, bas=1.04)
    m.tube(0, .5, 0, .055, .11, CIEL, seg=10, haut=1.2); [fleur(m, .06 * math.sin(2.1 * i), .6 + .02 * (i % 2), .06 * math.cos(2.1 * i), .045, c) for i, c in enumerate((ROSE, BLANC, BEURRE))]
    m.tube(.22, .46, .12, .07, .015, '#fff6ea', seg=12); m.tube(.22, .49, .12, .04, .06, ROSE, seg=10, haut=1.2)
@var('chaise', 'cottage')
def _(m):
    pieds(m, .16, .15, .3, BLANC); bois(m, 0, .32, 0, .2, .025, .19, BLANC); m.boule(0, .365, .01, .18, .035, .17, '#ffffff', seg=12, lat=5, tex='papier-fleurs', rep=2)
    for s in (-1, 1): m.tube(s * .17, .53, -.17, .026, .42, BLANC, seg=8); m.tube(s * .06, .5, -.17, .016, .32, BLANC, seg=6)
    m.tube(0, .72, -.17, .19, .04, BLANC, seg=14, rot=(90, 0, 0), rz=.09); m.coeur(0, .72, -.14, .05, ROSE)
@var('armoire', 'cottage')
def _(m):
    bois(m, 0, .72, -.14, .42, .64, .23, BLANC); m.boite(0, .72, .092, .39, .6, .004, '#b98a72'); [m.boite(x, .72, .098, .07, .3, .006, c, tex='tricot', rep=2) for x, c in ((-.24, ROSE), (-.06, BEURRE), (.12, MENTHE), (.28, CIEL))]
    for s in (-1, 1): battant(m, s, .41, .72, .6, .1, '#fff1e2', coeur='#ffdfe5', tex='bardage'); [m.boule(s * .36, .05, z, .05, .05, .05, ROSE, seg=8, lat=5) for z in (.02, -.3)]
    bois(m, 0, 1.38, -.13, .46, .03, .26, BLANC); m.tube(0, 1.38, .1, .24, .05, BLANC, seg=16, rot=(90, 0, 0)); m.coeur(0, 1.5, .13, .06, ROSE); [fleur(m, s * .3, 1.45, .05, .055, c) for s, c in ((-1, ROSE), (1, BEURRE))]
@var('lampe', 'cottage')
def _(m):
    m.tube(0, .03, 0, .16, .06, BLANC, seg=14, haut=.85); m.tube(0, .5, 0, .025, .95, BLANC, seg=8); [fleur(m, .035 * math.sin(2 * i), .2 + .17 * i, .035 * math.cos(2 * i), .035, (ROSE, BEURRE)[i % 2]) for i in range(4)]
    m.tube(0, 1.08, 0, .24, .26, '#ffe9ee', seg=16, haut=.62, lum=.75); m.tube(0, .95, 0, .245, .03, ROSE, seg=16); [m.boule(.235 * math.sin(.785 * i), .925, .235 * math.cos(.785 * i), .024, .024, .024, BLANC, seg=6, lat=4) for i in range(8)]
@var('tapis', 'cottage')
def _(m):
    m.tube(0, .01, 0, .48, .02, ROSE, seg=24); m.tube(0, .016, 0, .43, .02, '#fffaf2', seg=24, tex='papier-fleurs', rep=1.2)
    for i in range(12): a = .5236 * i; m.boule(.46 * math.sin(a), .016, .46 * math.cos(a), .055, .012, .055, '#ffd0da', seg=8, lat=4)

# ------------------------------------------------------------------------------------------------ forêt : rondins, mousse, champignons
def rondin(m, x, y, z, r, l, rot=(0, 0, 0)): return m.tube(x, y, z, r, l, '#b98a5c', seg=9, rot=rot, tex='ecorce', rep=2)
@var('lit', 'foret')
def _(m):
    for s in (-1, 1): rondin(m, s * .36, .36, -.45, .055, .72); rondin(m, s * .36, .2, .45, .055, .4); rondin(m, s * .36, .2, 0, .05, .86, (90, 0, 0)); m.boule(s * .36, .74, -.45, .075, .05, .075, MOUSSE, seg=8, lat=5); m.boule(s * .36, .41, .45, .07, .045, .07, MOUSSE, seg=8, lat=5)
    for y in (.3, .41, .52, .63): rondin(m, 0, y, -.45, .055, .7, (0, 0, 90))
    rondin(m, 0, .3, .45, .05, .7, (0, 0, 90)); bois(m, 0, .16, 0, .33, .05, .42, BOIS2)
    literie(m, .31, '#dfeec2', '#8fc070', 'feuilles', 1.4); champi(m, .24, .66, -.42, .1); champi(m, .06, .68, -.42, .065, '#f0a04e'); m.boule(-.2, .7, -.43, .1, .05, .06, MOUSSE, seg=8, lat=5)
@var('table', 'foret')
def _(m):
    m.tube(0, .19, 0, .24, .38, '#a87848', seg=14, bas=1.25, haut=.95, tex='ecorce', rep=2); m.tube(0, .41, 0, .42, .07, '#a87848', seg=18, tex='ecorce', rep=2); m.tube(0, .425, 0, .385, .05, '#f0d2a0', seg=18, tex='bois-doux', rep=1.6)
    for r in (.29, .18, .08): m.tube(0, .4505, 0, r, .004, '#d8ac70', seg=18); m.tube(0, .4515, 0, r - .02, .004, '#f0d2a0', seg=18)
    [m.boule(.3 * math.sin(a), .03, .3 * math.cos(a), .1, .06, .1, MOUSSE, seg=8, lat=5) for a in (.4, 2.4, 4.5)]; champi(m, .33, .02, .16, .07)
    m.tube(-.12, .49, .06, .05, .08, CREME, seg=10); m.boule(-.12, .53, .06, .045, .02, .045, '#a86a3e', seg=8, lat=4); [m.boule(.12 + .05 * x, .475, -.05 + .05 * z, .03, .03, .03, '#8a4a30', seg=7, lat=5) for x, z in ((0, 0), (1, .4), (.4, 1))]
@var('chaise', 'foret')
def _(m):
    m.tube(0, .17, 0, .19, .34, '#a87848', seg=12, bas=1.15, tex='ecorce', rep=2); m.tube(0, .345, 0, .175, .02, '#f0d2a0', seg=12); m.boule(0, .37, .01, .17, .035, .16, MOUSSE, seg=12, lat=5, tex='tricot', rep=2)
    for s in (-1, 1): m.boule(s * .085, .6, -.16, .095, .22, .035, ('#8fc46f', '#7fb45f')[s > 0], seg=8, lat=7, rot=(0, 0, -s * 18)); m.tube(s * .12, .42, -.16, .03, .22, '#a87848', seg=7, tex='ecorce', rep=2)
    m.boule(0, .7, -.15, .09, .2, .035, '#a5d680', seg=8, lat=7)
@var('armoire', 'foret')
def _(m):
    m.tube(0, .68, -.13, .44, 1.32, '#a87848', seg=16, tex='ecorce', rep=1.6, rz=.24, bas=1.06); m.boite(0, .7, .1, .37, .56, .02, '#5a3a28'); [m.boite(x, .72, .125, .07, .28, .004, c, tex='tricot', rep=2) for x, c in ((-.24, '#8fc46f'), (-.06, CORAIL), (.12, BEURRE), (.27, '#b98ad0'))]
    for s in (-1, 1): battant(m, s, .38, .7, .55, .13, '#c99a66', tex='planches', coeur='#d9ae7a')
    m.boule(0, 1.38, -.13, .52, .2, .32, MOUSSE, seg=14, lat=7); m.boule(-.28, 1.48, -.05, .2, .13, .18, '#93c274', seg=10, lat=6); champi(m, .2, 1.5, -.02, .12); champi(m, .36, .02, .2, .07, '#f0a04e'); [m.boule(x, 1.34, .17, .05, .03, .04, '#a5d680', seg=7, lat=4) for x in (-.38, -.12, .3)]
@var('lampe', 'foret')
def _(m):
    m.boule(0, .03, 0, .2, .06, .2, MOUSSE, seg=12, lat=5); m.tube(0, .5, 0, .07, .92, CREME, seg=10, bas=1.35, haut=.8); m.tube(0, .82, 0, .12, .03, '#fff6e0', seg=12, bas=1.3)
    m.boule(0, .98, 0, .33, .2, .33, '#ff9a5e', seg=16, lat=8, lum=.72); [m.boule(.23 * math.sin(1.05 * i), 1.115, .23 * math.cos(1.05 * i), .05, .035, .05, BLANC, seg=7, lat=4, lum=.6) for i in range(6)]; m.boule(0, 1.17, 0, .06, .03, .06, BLANC, seg=7, lat=4, lum=.6); champi(m, .15, .04, .1, .06)
@var('tapis', 'foret')
def _(m):
    m.boule(0, .008, 0, .48, .014, .4, '#8fc070', seg=20, lat=4, tex='moquette', rep=2)
    for i in range(9): a = .698 * i; m.boule(.4 * math.sin(a), .014, .33 * math.cos(a), .11, .012, .06, ('#a5d680', '#7fae62', '#c4d46a')[i % 3], seg=8, lat=4, rot=(0, math.degrees(a), 0))
    for x, z, c in ((-.12, .08, BLANC), (.14, -.06, BEURRE), (.02, .2, ROSE), (-.2, -.14, BLANC)): m.boule(x, .02, z, .035, .012, .035, c, seg=7, lat=4)

# ------------------------------------------------------------------------------------------------ mer : barque, coquillages, rayures
@var('lit', 'mer')
def _(m):
    bois(m, 0, .17, -.02, .3, .13, .36, '#7fb4dc', tex='bardage'); [m.boite(s * .335, .25, -.03, .025, .14, .4, BLANC, tex='bardage', rep=2, rot=(0, 0, -s * 8)) for s in (-1, 1)]; m.boite(0, .25, .47, .33, .13, .02, BLANC, tex='bardage', rep=2)
    bois(m, 0, .42, -.45, .34, .3, .025, BLANC, tex='bardage'); [m.tube(s * .35, .36, -.02, .025, .84, '#e8c48a', seg=8, rot=(90, 0, 0)) for s in (-1, 1)]
    m.tube(0, .74, -.43, .12, .05, CORAIL, seg=16, rot=(90, 0, 0)); m.tube(0, .74, -.4, .06, .02, BLANC, seg=14, rot=(90, 0, 0)); [m.boite(.09 * math.sin(a), .74 + .09 * math.cos(a), -.401, .02, .03, .006, BLANC, rot=(0, 0, -math.degrees(a))) for a in (.785, 2.356, 3.927, 5.498)]
    literie(m, .29, '#ffffff', '#ffffff', 'tricot', 2); [m.boite(0, .3, -.1 + .155 * i, .305, .065, .04, BLEU, tex='tricot', rep=2) for i in range(4)]; coussin(m, .08, .43, -.22, .085, CORAIL, rot=(-35, 0, 12)); coquille(m, 0, .27, .49, .08)
@var('table', 'mer')
def _(m):
    m.tube(0, .2, 0, .19, .4, '#c99a66', seg=14, tex='planches', rep=2); [m.tube(0, y, 0, .2, .03, '#7a8fa0', seg=14) for y in (.08, .32)]; m.tube(0, .425, 0, .43, .05, '#9fd0ee', seg=20, tex='bois-doux', rep=1.4); m.tube(0, .455, 0, .3, .012, BLANC, seg=20); m.tube(0, .458, 0, .26, .012, '#9fd0ee', seg=20)
    m.tube(0, .4, 0, .45, .03, '#f0dcb0', seg=20); coquille(m, .24, .5, .12, .06); m.boule(-.2, .475, .1, .07, .02, .07, '#ffb84e', seg=5, lat=4); m.tube(-.02, .52, -.08, .04, .13, CIEL, seg=10, haut=.6); m.boule(-.02, .6, -.08, .02, .02, .02, '#c99a66', seg=6, lat=4)
@var('chaise', 'mer')
def _(m):
    pieds(m, .16, .15, .3, BLANC); bois(m, 0, .32, 0, .2, .025, .19, '#9fd0ee'); m.boule(0, .365, .01, .18, .035, .17, '#ffffff', seg=12, lat=5, tex='tricot', rep=2); m.boule(0, .39, .01, .06, .018, .06, '#ffb84e', seg=5, lat=4); [m.tube(s * .13, .42, -.17, .025, .2, BLANC, seg=8) for s in (-1, 1)]
    m.tube(0, .6, -.17, .19, .06, CORAIL, seg=18, rot=(90, 0, 0)); m.tube(0, .6, -.135, .1, .02, '#9fd0ee', seg=16, rot=(90, 0, 0)); [m.boite(.145 * math.sin(a), .6 + .145 * math.cos(a), -.137, .035, .05, .006, BLANC, rot=(0, 0, -math.degrees(a))) for a in (.785, 2.356, 3.927, 5.498)]
@var('armoire', 'mer')
def _(m):
    bois(m, 0, .72, -.14, .42, .64, .23, BLANC, tex='bardage'); m.boite(0, .72, .092, .39, .6, .004, '#4a6a86'); [m.boite(x, .72, .098, .07, .3, .006, c, tex='tricot', rep=2) for x, c in ((-.24, CIEL), (-.06, '#ffffff'), (.12, CORAIL), (.28, BEURRE))]
    for s in (-1, 1): battant(m, s, .41, .72, .6, .1, '#7fb4dc', coeur='#a9d4f0', tex='bardage'); m.tube(s * .2, 1.02, .145, .09, .012, OR, seg=16, rot=(90, 0, 0), anim='ouvre', pivot=(s * .41, .72, .1), axe='y', angle=105 * s, rayon=1.2); m.tube(s * .2, 1.02, .153, .07, .012, '#d4f0fa', seg=16, rot=(90, 0, 0), lum=.3, anim='ouvre', pivot=(s * .41, .72, .1), axe='y', angle=105 * s, rayon=1.2)
    bois(m, 0, 1.38, -.13, .46, .03, .26, '#e8c48a'); coquille(m, 0, 1.49, .06, .12); m.boule(-.28, 1.43, 0, .1, .03, .1, '#ffb84e', seg=5, lat=4); m.boule(.28, 1.46, -.05, .07, .07, .07, CIEL, seg=10, lat=6, lum=.2); [m.boule(s * .36, .05, z, .05, .05, .05, '#e8c48a', seg=8, lat=5) for s in (-1, 1) for z in (.02, -.3)]
@var('lampe', 'mer')
def _(m):
    m.tube(0, .05, 0, .2, .1, PIERRE, seg=12, tex='pierres-rondes', rep=2); [m.tube(0, .2 + .18 * i, 0, .13 - .012 * i, .18, (BLANC, CORAIL)[i % 2], seg=12, haut=.92) for i in range(4)]; m.tube(0, .85, 0, .15, .03, '#5f86a8', seg=12)
    m.tube(0, .96, 0, .1, .2, '#ffeaa0', seg=12, lum=.85); [m.tube(.105 * math.sin(1.57 * i), .96, .105 * math.cos(1.57 * i), .01, .2, '#5f86a8', seg=5) for i in range(4)]; m.cone(0, 1.13, 0, .15, .14, CORAIL, seg=12); m.boule(0, 1.21, 0, .025, .025, .025, OR, seg=6, lat=4)
@var('tapis', 'mer')
def _(m):
    m.boite(0, .012, 0, .47, .012, .36, BLEU); m.boite(0, .018, 0, .43, .012, .32, '#ffffff', tex='tricot', rep=2); [m.boite(-.344 + .172 * i, .02, 0, .043, .012, .32, '#8fc4ec', tex='tricot', rep=2) for i in range(5)]; m.boule(0, .034, 0, .13, .012, .13, '#ffd88a', seg=5, lat=4); m.boule(0, .042, 0, .05, .012, .05, CORAIL, seg=8, lat=4)
    [m.boule(s * .47, .014, z, .04, .02, .04, BLANC, seg=7, lat=4) for s in (-1, 1) for z in (-.27, -.09, .09, .27)]

# ------------------------------------------------------------------------------------------------ hiver : fourrure, neige, flocons, laine
@var('lit', 'hiver')
def _(m):
    for s in (-1, 1): m.tube(s * .35, .34, -.45, .045, .68, '#a8c8dc', seg=8); m.boule(s * .35, .7, -.45, .075, .07, .075, NEIGE, seg=9, lat=6); m.tube(s * .35, .2, .46, .045, .4, '#a8c8dc', seg=8); m.boule(s * .35, .42, .46, .07, .06, .07, NEIGE, seg=9, lat=6)
    bois(m, 0, .42, -.46, .34, .17, .025, '#c8e0ee'); m.tube(0, .59, -.46, .22, .05, '#c8e0ee', seg=16, rot=(90, 0, 0)); [m.boule(x, .62 + .15 * math.cos(x * 5.5), -.455, .1, .05, .05, NEIGE, seg=8, lat=5) for x in (-.18, 0, .18)]; flocon(m, 0, .6, -.425, .09)
    bois(m, 0, .22, .46, .34, .1, .025, '#c8e0ee'); bois(m, 0, .16, 0, .35, .06, .45, '#a8c8dc'); literie(m, .33, NEIGE, '#8fb4dc', 'plaid', 2); m.boule(0, .36, -.1, .36, .05, .09, NEIGE, seg=12, lat=6, tex='tricot', rep=3); coussin(m, .1, .44, -.24, .09, '#e0604e', rot=(-35, 0, 12))
@var('table', 'hiver')
def _(m):
    m.tube(0, .2, 0, .07, .38, '#a8c8dc', seg=10, bas=1.4, haut=.9); m.boule(0, .03, 0, .22, .05, .22, NEIGE, seg=12, lat=5); m.tube(0, .42, 0, .43, .055, '#c8e0ee', seg=20, tex='bois-doux', rep=1.4); m.tube(0, .45, 0, .3, .012, '#ffffff', seg=20, tex='plaid', rep=2)
    [m.boule(.42 * math.sin(.785 * i), .41, .42 * math.cos(.785 * i), .055, .035, .055, NEIGE, seg=7, lat=4) for i in range(8)]
    for x, z, c in ((-.14, .06, '#e0604e'), (.16, -.02, '#5f9fd0')): m.tube(x, .51, z, .055, .11, c, seg=10); m.boule(x, .565, z, .05, .025, .05, '#fffaf0', seg=8, lat=4); m.boule(x, .6, z, .05, .04, .05, '#ffffff', anim='fumee', vitesse=1)
    m.tube(0, .5, -.17, .03, .1, CREME, seg=8); m.cone(0, .59, -.17, .022, .07, '#ffb84e', seg=7, lum=.9, anim='flamme')
@var('chaise', 'hiver')
def _(m):
    pieds(m, .16, .15, .3, '#a8c8dc'); bois(m, 0, .32, 0, .2, .025, .19, '#c8e0ee'); m.boule(0, .37, .01, .2, .05, .19, NEIGE, seg=12, lat=6, tex='tricot', rep=3)
    for s in (-1, 1): m.tube(s * .17, .52, -.17, .028, .4, '#a8c8dc', seg=8); m.boule(s * .17, .74, -.17, .05, .045, .05, NEIGE, seg=8, lat=5)
    m.boite(0, .56, -.16, .15, .14, .02, '#e0604e', tex='plaid', rep=2.4); m.tube(0, .71, -.16, .045, .34, NEIGE, seg=8, rot=(0, 0, 90), tex='tricot', rep=3); flocon(m, 0, .57, -.135, .06)
@var('armoire', 'hiver')
def _(m):
    bois(m, 0, .72, -.14, .42, .64, .23, '#a8c8dc'); m.boite(0, .72, .092, .39, .6, .004, '#3f5a72'); [m.boite(x, .72, .098, .07, .3, .006, c, tex='tricot', rep=2) for x, c in ((-.24, '#e0604e'), (-.06, '#ffffff'), (.12, '#5f9fd0'), (.28, MENTHE))]
    for s in (-1, 1):
        battant(m, s, .41, .72, .6, .1, '#c8e0ee', coeur='#dff0fa'); A = dict(anim='ouvre', pivot=(s * .41, .72, .1), axe='y', angle=105 * s, rayon=1.2)
        for a in (0, 60, 120): m.boite(s * .2, .85, .143, .09, .012, .005, BLANC, rot=(0, 0, a), lum=.3, **A)
        [m.boule(s * .36, .05, z, .05, .05, .05, NEIGE, seg=8, lat=5) for z in (.02, -.3)]
    m.boule(0, 1.39, -.13, .48, .07, .28, NEIGE, seg=14, lat=6); m.boule(-.2, 1.45, -.08, .18, .08, .16, NEIGE, seg=10, lat=6); [m.cone(x, 1.29, .13, .025, .13, GLACE, seg=6, rot=(180, 0, 0), lum=.3) for x in (-.36, -.27, .3, .38)]
    m.boule(.22, 1.52, -.05, .1, .09, .1, NEIGE, seg=10, lat=6); m.boule(.22, 1.65, -.05, .07, .07, .07, NEIGE, seg=10, lat=6); m.cone(.22, 1.65, .03, .015, .06, '#ff9a4e', seg=6, rot=(90, 0, 0)); [m.boule(.22 + s * .028, 1.67, .015, .01, .012, .008, FONCE, seg=6, lat=4) for s in (-1, 1)]
@var('lampe', 'hiver')
def _(m):
    m.boule(0, .03, 0, .2, .06, .2, NEIGE, seg=12, lat=5); m.tube(0, .42, 0, .035, .8, '#5f86a8', seg=8); m.tube(0, .82, 0, .1, .03, '#5f86a8', seg=6); m.tube(0, .97, 0, .12, .26, '#ffe6a8', seg=6, lum=.85, bas=.85); [m.tube(.115 * math.sin(1.047 * i), .97, .115 * math.cos(1.047 * i), .012, .27, '#5f86a8', seg=5) for i in range(6)]
    m.cone(0, 1.17, 0, .17, .14, '#5f86a8', seg=6); m.boule(0, 1.2, 0, .13, .06, .13, NEIGE, seg=10, lat=5); m.boule(0, 1.26, 0, .03, .03, .03, OR, seg=6, lat=4); m.boite(0, .72, .04, .05, .07, .015, '#e0604e', rot=(0, 0, 8)); m.tube(0, .76, 0, .06, .05, '#e0604e', seg=10, tex='tricot', rep=3)
@var('tapis', 'hiver')
def _(m):
    m.boule(0, .012, 0, .48, .025, .4, NEIGE, seg=18, lat=5, tex='tricot', rep=3)
    for i in range(10): a = .628 * i; m.boule(.44 * math.sin(a), .014, .36 * math.cos(a), .1, .024, .1, NEIGE, seg=8, lat=4)
    for a in (0, 60, 120): m.boite(0, .037, 0, .22, .004, .022, '#9fc8e4', rot=(0, a, 0))
    for i in range(6): a = 1.047 * i; m.boule(.22 * math.sin(a + 1.57), .037, .22 * math.cos(a + 1.57), .035, .006, .035, '#9fc8e4', seg=7, lat=4)

# ------------------------------------------------------------------------------------------------ le jardin
B = dict(lien='bras')
@neuf('cloture', 'Clôture en bois', jardin=True, relier=True)
def _(m):
    m.tube(0, .27, 0, .055, .54, BOIS, seg=8, tex='bois-doux', rep=2); m.boule(0, .56, 0, .07, .06, .07, MIEL, seg=8, lat=5)
    for y in (.2, .4): m.tube(.25, y, 0, .035, .5, MIEL, seg=7, rot=(0, 0, 90), **B)
@neuf('cloture-blanche', 'Petite barrière blanche', jardin=True, relier=True)
def _(m):
    m.boite(0, .27, 0, .05, .27, .05, BLANC); m.boule(0, .58, 0, .06, .06, .06, ROSE, seg=8, lat=5)
    for y in (.18, .38): m.boite(.25, y, 0, .25, .025, .015, BLANC, **B)
    for x in (.17, .33): m.boite(x, .26, .018, .055, .24, .012, BLANC, **B); m.tube(x, .5, .018, .055, .024, BLANC, seg=10, rot=(90, 0, 0), **B); m.boule(x, .5, .034, .02, .02, .01, ROSE, seg=6, lat=4, **B)
@neuf('muret', 'Muret de pierres', jardin=True, relier=True)
def _(m):
    m.tube(0, .18, 0, .17, .36, PIERRE, seg=10, tex='pierres-rondes', rep=1.6); m.boule(0, .37, 0, .19, .06, .19, '#d8cdb8', seg=10, lat=5); m.boule(.03, .42, .04, .07, .03, .06, MOUSSE, seg=7, lat=4)
    m.boite(.3, .15, 0, .2, .15, .12, PIERRE, tex='pierres-rondes', rep=1.6, **B); m.tube(.3, .31, 0, .13, .42, '#d8cdb8', seg=8, rot=(0, 0, 90), rz=.05, **B)
@neuf('haie-taillee', 'Haie fleurie', jardin=True, relier=True)
def _(m):
    m.boule(0, .3, 0, .25, .32, .25, '#7fb865', seg=10, lat=7, tex='feuillage', rep=2); [fleur(m, .19 * math.sin(a), .42, .19 * math.cos(a), .045, c) for a, c in ((.6, ROSE), (2.6, BLANC), (4.4, BEURRE))]
    m.boule(.34, .28, 0, .23, .3, .23, '#74ae5c', seg=9, lat=6, tex='feuillage', rep=2, **B)
@neuf('chemin-pierre', 'Chemin de pierres', jardin=True, plat=True)
def _(m): [m.tube(x, .012, z, r, .03, c, seg=9, haut=.9, tex='pierre-taille', rep=2) for x, z, r, c in ((-.24, -.24, .21, '#e2d9c8'), (.23, -.27, .19, '#d4cab8'), (-.02, .06, .17, '#e8dfd0'), (-.3, .26, .17, '#d8cebc'), (.27, .22, .22, '#e2d9c8'), (.02, -.4, .09, '#cfc5b2'), (-.03, .38, .1, '#d4cab8'))]
@neuf('chemin-bois', 'Chemin de planches', jardin=True, plat=True)
def _(m):
    for i in range(4): bois(m, .012 * (-1) ** i, .02, -.375 + .25 * i, .44, .02, .105, (MIEL, '#c98a52')[i % 2], rot=(0, (2, -2, 1, -1)[i], 0)); [m.boule(s * .36, .042, -.375 + .25 * i, .015, .006, .015, FONCE, seg=6, lat=3) for s in (-1, 1)]
@neuf('chemin-gravier', 'Chemin de gravier', jardin=True, plat=True)
def _(m):
    m.boite(0, .006, 0, .5, .008, .5, '#eadfc8', tex='sable', rep=1); [m.boule(.45 * math.sin(i * 2.4) * ((i % 5) + 1) / 5, .016, .45 * math.cos(i * 2.4) * ((i % 5) + 1) / 5, .035, .014, .03, ('#d4c8b0', '#f4ecdc', '#c8bca8')[i % 3], seg=6, lat=3) for i in range(16)]
@neuf('fontaine', 'Fontaine', jardin=True)
def _(m):
    m.tube(0, .13, 0, .46, .26, PIERRE, seg=16, tex='pierres-rondes', rep=1.4); m.tube(0, .27, 0, .48, .05, '#e8dfd0', seg=16); m.tube(0, .285, 0, .4, .03, '#8fdcf0', seg=16, lum=.25); [m.tube(0, .301, 0, r, .004, c, seg=16, lum=.3) for r, c in ((.32, '#b4ecf8'), (.29, '#8fdcf0'), (.2, '#b4ecf8'), (.17, '#8fdcf0'))]
    m.tube(0, .48, 0, .07, .44, PIERRE, seg=10, bas=1.4); m.tube(0, .72, 0, .24, .1, '#e8dfd0', seg=14, bas=.45); m.tube(0, .775, 0, .21, .02, '#a4e6f4', seg=14, lum=.3); m.tube(0, .85, 0, .035, .16, PIERRE, seg=8); m.boule(0, .95, 0, .06, .06, .06, '#d8f6fc', seg=8, lat=5, lum=.4)
    [m.boule(.23 * math.sin(1.57 * i + .6), .53, .23 * math.cos(1.57 * i + .6), .025, .22, .025, '#b8ecf8', seg=6, lat=5, lum=.3, anim='flamme', vitesse=.6) for i in range(4)]; m.boule(0, .93, 0, .05, .045, .05, '#c4f0fa', anim='etincelles', vitesse=.8); m.boule(.3, .3, .1, .07, .015, .07, MOUSSE, seg=8, lat=4); fleur(m, .3, .32, .1, .04, ROSE)
@neuf('banc-jardin', 'Banc de jardin', jardin=True)
def _(m):
    for s in (-1, 1): m.boite(s * .36, .15, 0, .04, .15, .17, BLANC); m.boite(s * .36, .45, -.16, .03, .2, .03, BLANC, rot=(-10, 0, 0)); m.tube(s * .38, .43, 0, .03, .34, BLANC, seg=8, rot=(90, 0, 0))
    for z in (-.1, .02, .14): bois(m, 0, .31, z, .45, .02, .05, MIEL)
    for y in (.45, .58): bois(m, 0, y, -.17 - (y - .45) * .17, .45, .05, .018, MIEL, rot=(-10, 0, 0))
    coussin(m, -.24, .42, -.06, .1, ROSE, rot=(-15, 0, 10)); m.coeur(0, .58, -.165, .045, CORAIL)
@neuf('lampion', 'Lampions', jardin=True)
def _(m):
    m.tube(0, .62, -.1, .03, 1.24, BOIS, seg=8, tex='bois-doux', rep=2); m.tube(0, .03, -.1, .1, .06, PIERRE, seg=10); m.tube(0, 1.22, 0, .022, .5, BOIS, seg=7, rot=(90, 0, 0)); m.boule(0, 1.26, -.1, .045, .045, .045, MIEL, seg=8, lat=5)
    for z, y, r, c in ((.16, .98, .13, '#ffb06a'), (-.1 + .32, .7, .001, '#ffb06a')):
        if r < .01: continue
        A = dict(anim='balance', axe='x', pivot=(0, 1.22, z), angle=6, vitesse=.7); m.tube(0, 1.16, z, .006, .12, FONCE, seg=5, **A); m.boule(0, y, z, r, r * 1.05, r, c, seg=12, lat=8, lum=.85, **A); [m.tube(0, y + s * r, z, r * .45, .03, '#c8553d', seg=10, **A) for s in (-1, 1)]; m.tube(0, y - r - .07, z, .02, .1, '#ffd45e', seg=6, bas=1.6, **A)
@neuf('arche-fleurie', 'Arche fleurie', jardin=True, plat=True)
def _(m):
    for s in (-1, 1): [m.tube(s * .43, .7, z, .025, 1.4, BLANC, seg=7) for z in (-.12, .12)]; [m.boite(s * .43, y, 0, .012, .012, .12, BLANC) for y in (.3, .6, .9, 1.2)]; m.boule(s * .43, .14, 0, .1, .16, .17, '#74ae5c', seg=8, lat=6, tex='feuillage', rep=2)
    for i in range(9):
        a = math.radians(-90 + 22.5 * i); x, y = .43 * math.sin(a), 1.4 + .36 * math.cos(a); m.boule(x, y, 0, .12, .11, .17, ('#7fb865', '#74ae5c')[i % 2], seg=8, lat=6, tex='feuillage', rep=2); fleur(m, x * 1.06, y + .06, .13, .055, (ROSE, BLANC, BEURRE)[i % 3]); fleur(m, x * 1.06, y + .05, -.13, .05, (BLANC, ROSE, LILAS)[i % 3])
    for s in (-1, 1): [fleur(m, s * .45, y, .13, .045, c) for y, c in ((.35, ROSE), (.75, BLANC), (1.1, BEURRE))]; m.boule(s * .43, .85, 0, .06, .3, .13, '#8fc46f', seg=7, lat=6)
@neuf('balancoire', 'Balançoire', jardin=True)
def _(m):
    for s in (-1, 1): [m.tube(s * .42, .62, z * .5, .032, 1.28, BOIS, seg=8, rot=(z * 26, 0, 0), tex='bois-doux', rep=2) for z in (-.28, .28)]
    m.tube(0, 1.2, 0, .035, .96, MIEL, seg=8, rot=(0, 0, 90)); [m.boule(s * .48, 1.2, 0, .05, .05, .05, CORAIL, seg=8, lat=5) for s in (-1, 1)]; A = dict(anim='balance', axe='x', pivot=(0, 1.2, 0), angle=13, vitesse=.7)
    [m.tube(s * .2, .78, 0, .01, .82, '#e8c48a', seg=5, **A) for s in (-1, 1)]; bois(m, 0, .36, 0, .24, .022, .12, CORAIL, **A); m.boule(0, .39, 0, .2, .025, .1, BEURRE, seg=10, lat=5, tex='tricot', rep=3, **A); [fleur(m, s * .2, .95, .012, .035, ROSE, **A) for s in (-1, 1)]
@neuf('massif-fleuri', 'Massif de fleurs', jardin=True)
def _(m):
    [m.boule(.4 * math.sin(.628 * i), .04, .4 * math.cos(.628 * i), .1, .07, .09, ('#e2d9c8', '#cfc5b2')[i % 2], seg=7, lat=5) for i in range(10)]; m.boule(0, .04, 0, .38, .08, .38, '#8a5f42', seg=14, lat=5); m.boule(0, .15, 0, .28, .13, .28, '#7fb865', seg=10, lat=6, tex='feuillage', rep=2)
    for i in range(11): a = 2.4 * i; r = .06 + .025 * i; y = .34 - r * .5; m.tube(r * math.sin(a), y - .06, r * math.cos(a), .01, .14, '#6fa858', seg=5); fleur(m, r * math.sin(a), y + .02, r * math.cos(a), .055, (ROSE, BEURRE, BLANC, LILAS, CORAIL)[i % 5])
@neuf('parasol', 'Table au parasol', jardin=True)
def _(m):
    m.tube(0, .04, 0, .16, .08, PIERRE, seg=12); m.tube(0, .75, 0, .025, 1.45, BLANC, seg=8); m.tube(0, .4, 0, .34, .04, BLANC, seg=18); m.tube(0, .42, 0, .3, .012, MENTHE, seg=18)
    m.cone(0, 1.4, 0, .62, .3, CORAIL, seg=12); m.tube(0, 1.24, 0, .62, .03, BLANC, seg=12); [m.boite(.31 * math.sin(a), 1.408, .31 * math.cos(a), .05, .004, .3, BLANC, rot=(26, math.degrees(a), 0)) for a in [1.047 * i for i in range(6)]]; m.boule(0, 1.58, 0, .04, .04, .04, BEURRE, seg=8, lat=5)
    m.tube(.15, .47, .1, .04, .09, '#ffd45e', seg=10, haut=1.2, lum=.15); m.tube(.16, .54, .1, .006, .1, CORAIL, seg=5, rot=(0, 0, -14)); m.tube(-.14, .435, .08, .08, .015, BLANC, seg=12); m.boule(-.14, .46, .08, .05, .03, .05, '#c98a52', seg=8, lat=5)
@neuf('mare', 'Petite mare', jardin=True)
def _(m):
    [m.boule(.4 * math.sin(.524 * i), .05, .38 * math.cos(.524 * i), .11, .08, .1, ('#e2d9c8', '#cfc5b2', '#d8cebc')[i % 3], seg=7, lat=5) for i in range(12)]; m.tube(0, .03, 0, .37, .04, '#7fd0ea', seg=16, lum=.2); m.tube(.05, .0505, .05, .26, .003, '#a8e4f4', seg=16, lum=.25); m.tube(.05, .0515, .05, .235, .003, '#7fd0ea', seg=16, lum=.2)
    for x, z, r in ((-.14, .06, .09), (.13, -.12, .075), (.1, .16, .06)): m.tube(x, .055, z, r, .012, '#7fc46a', seg=10)
    fleur(m, -.14, .08, .06, .045, ROSE); [m.tube(.26 + .04 * i, .3, -.24 - .03 * i, .012, .5 - .08 * i, '#7fae62', seg=5) for i in range(3)]; [m.boule(.26 + .04 * i, .56 - .04 * i, -.24 - .03 * i, .025, .07, .025, '#8a5a3a', seg=7, lat=5) for i in range(2)]
    m.boule(.11, .1, .16, .05, .04, .05, '#8fd06a', seg=9, lat=6); [m.boule(.11 + s * .025, .14, .175, .018, .018, .018, BLANC, seg=7, lat=5) for s in (-1, 1)]; [m.boule(.11 + s * .025, .143, .19, .008, .009, .006, FONCE, seg=6, lat=4) for s in (-1, 1)]
@neuf('nichoir', 'Nichoir', jardin=True)
def _(m):
    m.tube(0, .45, 0, .035, .9, BOIS, seg=8, tex='bois-doux', rep=2); m.boite(0, 1.02, 0, .15, .14, .13, '#fff0d8', tex='bardage', rep=2); m.prisme(0, 1.24, 0, .22, .1, .18, CORAIL, tex='tuiles-rondes', rep=2); m.tube(0, 1.03, .13, .055, .015, FONCE, seg=12, rot=(90, 0, 0)); m.tube(0, .93, .17, .012, .1, MIEL, seg=6, rot=(90, 0, 0))
    A = dict(anim='balance', axe='y', pivot=(0, .96, .19), angle=14, vitesse=.8); m.boule(0, .995, .19, .05, .045, .055, '#7fc0e8', seg=9, lat=6, **A); m.boule(0, 1.045, .215, .035, .035, .035, '#7fc0e8', seg=9, lat=6, **A); m.cone(0, 1.04, .255, .01, .03, '#ffb84e', seg=5, rot=(90, 0, 0), **A); [m.boule(s * .018, 1.052, .242, .006, .007, .005, FONCE, seg=5, lat=3, **A) for s in (-1, 1)]
    m.boule(.05, .05, .03, .1, .08, .09, '#74ae5c', seg=8, lat=5); fleur(m, .08, .14, .06, .035, BEURRE)

# ------------------------------------------------------------------------------------------------ la maison : escaliers, chantier, livre d'or, verrière
@neuf('escalier-monte', "Escalier de la maison", carte=True)
def _(m):
    for i in range(5): bois(m, 0, .185 + .2 * i, .36 - .19 * i, .4, .018, .11, MIEL); bois(m, 0, (.17 + .2 * i) / 2, .36 - .19 * i, .38, (.17 + .2 * i) / 2, .095, (BLANC, '#fff1e2')[i % 2], tex='bardage')
    m.boite(0, .5, .02, .16, .004, .5, CORAIL, rot=(46.5, 0, 0), tex='tricot', rep=2)
    for s in (-1, 1): [m.tube(s * .42, .42 + .2 * i, .36 - .19 * i, .02, .62, BLANC, seg=7) for i in range(0, 5, 2)]; m.tube(s * .42, 1.12, -.02, .032, 1.12, MIEL, seg=8, rot=(-43.5, 0, 0)); m.boule(s * .42, .76, .36, .05, .05, .05, OR, seg=8, lat=5)
@neuf('escalier-descend', 'Trappe et escalier', carte=True)
def _(m):
    m.boite(0, .008, 0, .42, .01, .42, '#3a2a22')
    for i in range(4): bois(m, 0, .02, .27 - .18 * i, .36, .008 - .001 * i, .075, ('#d49a5f', '#b98450', '#946840', '#6e4c30')[i])
    for s in (-1, 1): bois(m, s * .43, .05, 0, .035, .05, .47, MIEL)
    bois(m, 0, .05, -.44, .46, .05, .03, MIEL); [m.tube(s * .43, .36, -.44, .03, .72, BLANC, seg=8) for s in (-1, 1)]; [m.boule(s * .43, .74, -.44, .05, .05, .05, OR, seg=8, lat=5) for s in (-1, 1)]; m.tube(0, .66, -.44, .025, .86, MIEL, seg=8, rot=(0, 0, 90)); [m.tube(x, .38, -.44, .015, .56, BLANC, seg=6) for x in (-.2, 0, .2)]
@neuf('echelle-grenier', 'Échelle du grenier', carte=True)
def _(m):
    for s in (-1, 1): m.tube(s * .22, .95, -.12, .035, 1.96, MIEL, seg=8, rot=(-14, 0, 0), tex='bois-doux', rep=2)
    for i in range(7): m.tube(0, .2 + .26 * i, .065 - .065 * i, .025, .44, BOIS, seg=7, rot=(0, 0, 90))
    m.tube(0, .01, .1, .36, .02, '#f29a8a', seg=16, tex='tricot', rep=2); m.boite(.3, .5, .02, .004, .5, .004, '#e8c48a')
@neuf('escabeau-chantier', "Escabeau de l'architecte", carte=True)
def _(m):
    for s in (-1, 1): m.tube(s * .19, .4, .13, .025, .84, MIEL, seg=7, rot=(-15, 0, 0)); m.tube(s * .17, .4, -.14, .022, .84, BOIS, seg=7, rot=(15, 0, 0))
    for i in range(3): bois(m, 0, .2 + .22 * i, .19 - .06 * i, .2, .018, .06, BOIS)
    bois(m, 0, .82, 0, .22, .02, .1, MIEL); m.tube(.06, .9, 0, .07, .13, CIEL, seg=10); m.tube(.06, .965, 0, .06, .01, CORAIL, seg=10); m.boite(-.1, .86, .02, .02, .012, .1, BOIS); m.boite(-.1, .86, .12, .04, .02, .04, CREME)
    [bois(m, .38, .03 + .045 * i, -.05, .07, .02, .34, ('#e0ae74', MIEL)[i % 2], rot=(0, 4 * i - 4, 0)) for i in range(3)]; m.boite(.38, .165, .05, .02, .02, .12, BOIS); m.boite(.38, .165, .16, .06, .03, .03, '#9ab0bc')
@neuf('livre-or', "Livre d'or", carte=True)
def _(m):
    m.tube(0, .03, 0, .19, .06, BOIS2, seg=12); m.tube(0, .33, 0, .05, .6, BOIS, seg=10, bas=1.4); m.boule(0, .36, 0, .075, .06, .075, MIEL, seg=10, lat=6); bois(m, 0, .68, .02, .27, .02, .2, MIEL, rot=(24, 0, 0)); bois(m, 0, .615, .2, .27, .035, .018, BOIS, rot=(24, 0, 0))
    m.boite(0, .705, .02, .235, .012, .165, CORAIL, rot=(24, 0, 0))
    for s in (-1, 1): m.boite(s * .11, .73, .025, .105, .014, .145, '#fffaf0', rot=(24, 0, s * 5)); [m.boite(s * .11, .752 - .026 * i, -.045 + .058 * i, .07, .002, .005, '#b8a89a', rot=(24, 0, s * 5)) for i in range(4)]
    m.boite(.03, .68, .19, .015, .05, .004, OR, rot=(24, 0, 0)); m.coeur(-.11, .74, .06, .03, ROSE); m.tube(.3, .78, -.06, .05, .08, CIEL, seg=10); m.boule(.33, .9, -.07, .02, .13, .045, BLANC, seg=7, lat=6, rot=(0, 0, -18))
def verriere(m, nuit):
    v = '#4a5f96' if nuit else '#cdefff'; m.boite(0, 1.24, .03, .44, .76, .012, v, lum=.25 if nuit else .75)
    for x in (-.45, -.15, .15, .45): m.boite(x, 1.24, .05, .022, .8, .03, BLANC)
    for y in (.46, 1.0, 1.54, 2.02): m.boite(0, y, .05, .47, .022, .03, BLANC)
    bois(m, 0, .42, .1, .48, .025, .1, MIEL)
    if nuit: [m.boule(x, y, .045, .012, .012, .006, '#fff6c8', seg=5, lat=3, lum=.9) for x, y in ((-.3, 1.75), (.05, 1.4), (.28, 1.85), (-.05, 1.8), (.3, 1.2))]
    else: m.boule(.02, .62, .044, .2, .12, .004, '#a8d888', seg=10, lat=5); m.boule(-.3, .6, .044, .14, .1, .004, '#94cc78', seg=10, lat=5)
    plante(m, -.27, .44, .11, .06, CORAIL, (ROSE, BEURRE)); plante(m, .27, .44, .11, .055, CIEL, (BLANC, LILAS)); m.boule(0, 2.0, .08, .3, .05, .05, '#7fb865', seg=9, lat=5); [m.boule(x, 1.9 - .05 * (i % 2), .09, .035, .11, .03, '#8fc46f', seg=6, lat=5) for i, x in enumerate((-.24, -.1, .08, .22))]
@neuf('verriere', 'Verrière (murs)', mur=True)
def _(m): verriere(m, False)
@neuf('verriere-nuit', 'Verrière, la nuit (murs)', mur=True)
def _(m): verriere(m, True)


def ecrire(noms):
    from modeles_ecrire import poser, ecrire_json, lire_json
    ch = os.path.join(RACINE, 'contenu', 'meubles3d.json'); j = lire_json(ch); n = 0; sortes = {m['sorte']: m for m in j['meubles']}
    for (sorte, style), f in VARIANTES.items():
        if noms and sorte not in noms: continue
        m = Modele(); f(m); n += 1; v = sortes[sorte].setdefault('variantes', []); v[:] = [x for x in v if x.get('id') != style] + [{'id': style, 'formes': m.formes}]
    for sorte, (nom, f, k) in NEUFS.items():
        if noms and sorte not in noms: continue
        m = Modele(); f(m); n += 1; poser(j, 'meubles', 'sorte', {'sorte': sorte, 'nom': nom, 'seulJSON': True, **k, 'formes': m.formes})
    ecrire_json(ch, j); print(n, 'modèle(s) écrit(s)')


if __name__ == '__main__':
    ecrire(sys.argv[1:])
