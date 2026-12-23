#!/usr/bin/env python3
"""Les meubles du jeu, en version cosy et chibi, garnis et animés (demande de steve, 2026-12-22 : intérieurs chaleureux, étagères garnies,
portes et coffres qui s'ouvrent, horloge, cheminée qui crépite).

  python3 tools/meubles3d.py            redessine les meubles dans contenu/meubles3d.json (sauf les petits objets)
  python3 tools/meubles3d.py lit …      seulement ceux-là

Un meuble = une fonction @meuble(sorte, nom) qui ajoute des formes à un Modele (tools/batiments3d.py). Le dos est vers -z, la face vers +z, dans
une case (x et z de -.5 à .5). « dessus » (les petits objets posés) garde ses hauteurs. Les modèles des murs (fenetre, cadre-mur…, posés par
source/interieurs.h) ont leur origine au pied du mur, face à la pièce. Tout reste modifiable dans l'admin → Modèles 3D → Meubles."""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from batiments3d import Modele, RACINE, CREME, BOIS, BOIS2, FONCE, PIERRE, VITRE
MIEL, OR, ROSE, MENTHE, CIEL, BEURRE, CORAIL, LILAS = '#d49a5f', '#f2c14e', '#f5a3b0', '#9fd4b4', '#a3cdec', '#ffe08f', '#ef8a72', '#c5b0e6'
MEUBLES = {}
def meuble(sorte, nom, **k):
    def d(f): MEUBLES[sorte] = (nom, f, k); return f
    return d
def bois(m, x, y, z, a, b, c, col=BOIS, **k): return m.boite(x, y, z, a, b, c, col, tex=k.pop('tex', 'bois-doux'), rep=k.pop('rep', 2), **k)
def pieds(m, lx, lz, h, col=BOIS2, r=.035):
    for sx in (-1, 1):
        for sz in (-1, 1): m.tube(sx * lx, h / 2, sz * lz, r, h, col, seg=8, bas=.75, haut=1.1)
def livres(m, x, y, z, w, h=.11, p=.07): m.boite(x, y + h, z, w, h, p, '#ffffff', tex='livres', rep=2.2)
def pots(m, x, y, z, w, h=.1): m.boite(x, y + h, z, w, h, .004, '#ffffff', tex='pots-epices', rep=2.2)
def plante(m, x, y, z, r=.14, pot=CORAIL, fleurs=None, feuille='#7fb865'):
    m.tube(x, y + r * .5, z, r * .72, r, pot, seg=10, bas=.75, haut=1.05); m.tube(x, y + r, z, r * .8, r * .2, pot, seg=10)
    m.boule(x, y + r * 1.75, z, r, r * .95, r, feuille, seg=8, lat=5); m.boule(x + r * .55, y + r * 1.4, z + r * .3, r * .6, r * .55, r * .6, '#6fa858', seg=7, lat=4)
    for i, c in enumerate(fleurs or ()): a = 2.1 * i; m.boule(x + r * .75 * math.sin(a), y + r * (1.9 + .35 * (i % 2)), z + r * .75 * math.cos(a), r * .27, r * .25, r * .27, c, seg=6, lat=4)
def coussin(m, x, y, z, a, col, tex='tricot', rot=(0, 0, 0), c=None): m.boule(x, y, z, a, a * .95, c or a * .42, col, seg=10, lat=7, rot=rot, tex=tex, rep=3)
def feu(m, y, z, e=1, sol=True):
    """des bûches, la braise, trois flammes qui vacillent et des étincelles"""
    for s in (-1, 1): m.tube(0, y + .035 * e, z + .02 * s, .035 * e, .3 * e, FONCE, seg=7, rot=(0, 24 * s, 90))
    m.boite(0, y + .02 * e, z, .14 * e, .02 * e, .07 * e, '#ff8a3a', tex='braises', rep=4, lum=.8)
    for x, h, r, c, l in ((0, .24, .075, '#ff9a3a', .9), (-.075, .16, .05, '#ff7a2e', .85), (.075, .18, .052, '#ff7a2e', .85), (0, .14, .042, '#ffe27a', 1)):
        m.cone(x * e, y + .05 * e + h * e / 2, z + (.03 if c == '#ffe27a' else 0) * e, r * e, h * e, c, seg=7, lum=l, anim='flamme')
    m.boule(0, y + .1 * e, z + .02, .03 * e, .035 * e, .03 * e, '#ffd06a', anim='etincelles')
def tiroir(m, x, y, z, a, b, col, prof=16, rayon=1.2, bouton=OR):
    A = dict(anim='coulisse', axe='z', angle=prof, rayon=rayon)
    bois(m, x, y, z - .1, a - .02, b - .02, .1, '#e8c79a', **A); bois(m, x, y, z + .012, a, b, .016, col, **A)
    for s in ((-1, 1) if a > .2 else (0,)): m.boule(x + s * a * .5, y, z + .04, .022, .022, .022, bouton, seg=8, lat=5, **A)
def battant(m, s, w, y, h, z, col, rayon=1.2, tex='bois-doux', angle=105, coeur=None, bouton=OR):
    """la moitié gauche (s = -1) ou droite (1) d'un meuble à deux portes"""
    A = dict(anim='ouvre', pivot=(s * w, y, z), axe='y', angle=angle * s, rayon=rayon)
    m.boite(s * w / 2, y, z + .012, w / 2 - .008, h, .016, col, tex=tex, rep=2, **A); m.boite(s * w / 2, y, z + .03, w / 2 - .055, h - .06, .006, coeur or col, tex=tex, rep=2, **A)
    m.boule(s * .045, y, z + .05, .024, .024, .024, bouton, seg=8, lat=5, **A)

# ------------------------------------------------------------------------------------------------ dormir, s'asseoir
def lit(m, l, col, col2):
    for s in (-1, 1): m.tube(s * l, .3, -.46, .045, .6, BOIS, seg=8); m.boule(s * l, .63, -.46, .06, .06, .06, MIEL, seg=8, lat=5); m.tube(s * l, .17, .46, .045, .34, BOIS, seg=8); m.boule(s * l, .37, .46, .055, .055, .055, MIEL, seg=8, lat=5)
    bois(m, 0, .4, -.46, l, .16, .025, MIEL); m.tube(0, .56, -.46, l * .62, .05, MIEL, seg=14, rot=(90, 0, 0)); m.coeur(0, .52, -.43, .07, ROSE); bois(m, 0, .2, .46, l, .1, .025, MIEL); bois(m, 0, .16, 0, l, .06, .44, BOIS)
    m.boite(0, .265, 0, l - .015, .06, .43, '#fffaf0', tex='matelas', rep=2); m.boite(0, .3, .13, l + .012, .062, .31, col, tex='plaid', rep=2); m.tube(0, .335, -.18, .038, 2 * l + .03, col2, seg=8, rot=(0, 0, 90));
    for x in ((0,) if l < .4 else (-.2, .2)): m.boule(x, .37, -.31, .2 if l < .4 else .17, .085, .11, '#ffffff', seg=10, lat=6)
@meuble('lit', 'Lit douillet')
def _(m): lit(m, .33, '#f5a3b0', '#fff0e6'); coussin(m, .12, .42, -.22, .085, BEURRE, rot=(-35, 0, 12))
@meuble('lit-double', 'Grand lit')
def _(m): lit(m, .45, '#a3cdec', '#fff6ea'); coussin(m, 0, .44, -.2, .1, ROSE, rot=(-35, 0, 0)); m.coeur(0, .39, .22, .06, '#ffffff')
def assise(m, L, col, col2, n):
    """canapé, fauteuil : tout en boudins"""
    m.boite(0, .2, .04, L - .06, .1, .27, col, tex='tricot', rep=2); 
    for i in range(n): w = (L - .1) / n; m.boule(-L + .1 + w + i * 2 * w, .31, .08, w * .99, .085, .25, col2, seg=12, lat=6, tex='tricot', rep=2); m.boule(-L + .1 + w + i * 2 * w, .5, -.18, w * .97, .2, .1, col2, seg=12, lat=7, tex='tricot', rep=2, rot=(-8, 0, 0))
    m.boite(0, .4, -.27, L - .06, .24, .07, col, tex='tricot', rep=2); m.tube(0, .64, -.27, .07, 2 * L - .12, col, seg=10, rot=(0, 0, 90), tex='tricot', rep=2)
    for s in (-1, 1): m.tube(s * (L - .07), .4, .02, .085, .62, col, seg=10, rot=(90, 0, 0), tex='tricot', rep=2); m.boite(s * (L - .07), .24, .02, .075, .14, .3, col, tex='tricot', rep=2); m.boule(s * (L - .07), .4, .33, .085, .085, .05, col2, seg=10, lat=5); [m.tube(s * (L - .1), .05, z, .035, .1, BOIS2, seg=7) for z in (-.22, .24)]
@meuble('canape', 'Canapé')
def _(m): assise(m, .48, '#7fa8d4', '#9cc0e6', 2); coussin(m, -.27, .47, -.02, .12, BEURRE, rot=(-20, 0, 14)); coussin(m, .27, .47, -.02, .11, ROSE, rot=(-20, 0, -12))
@meuble('fauteuil', 'Fauteuil')
def _(m): assise(m, .38, '#e89a7e', '#f5b49a', 1); coussin(m, 0, .46, 0, .11, CREME, rot=(-20, 0, 8))
@meuble('pouf', 'Pouf')
def _(m): m.boule(0, .17, 0, .28, .19, .28, LILAS, seg=14, lat=8, tex='tricot', rep=2); m.boule(0, .355, 0, .045, .02, .045, CREME, seg=8, lat=4)
@meuble('trone', 'Trône')
def _(m):
    m.boite(0, .06, .02, .4, .06, .4, '#d8584a', tex='tricot', rep=2); m.boite(0, .28, .03, .27, .14, .25, OR); m.boule(0, .43, .05, .25, .07, .23, '#e0604e', seg=12, lat=6, tex='matelas', rep=3)
    m.boite(0, .78, -.24, .27, .36, .05, OR); m.boite(0, .76, -.19, .2, .29, .03, '#e0604e', tex='matelas', rep=3); m.tube(0, 1.12, -.24, .27, .1, OR, seg=16, rot=(90, 0, 0)); m.coeur(0, 1.16, -.18, .1, '#ff8a9c')
    for s in (-1, 1): m.tube(s * .3, .5, .02, .06, .5, OR, seg=10, rot=(90, 0, 0)); m.boule(s * .3, .5, .28, .08, .08, .08, '#fff0b0', seg=10, lat=6); m.boule(s * .27, 1.17, -.24, .07, .09, .07, OR, seg=8, lat=5); m.tube(s * .3, .3, .2, .04, .36, OR, seg=8)
@meuble('chaise', 'Chaise')
def _(m):
    pieds(m, .16, .15, .3, BOIS); bois(m, 0, .32, 0, .2, .025, .19, MIEL); m.boule(0, .365, .01, .18, .035, .17, CORAIL, seg=12, lat=5, tex='plaid', rep=3)
    for s in (-1, 1): m.tube(s * .17, .52, -.17, .028, .4, BOIS, seg=8); m.boule(s * .17, .73, -.17, .038, .038, .038, MIEL, seg=8, lat=5)
    bois(m, 0, .63, -.17, .17, .07, .018, MIEL); m.coeur(0, .64, -.145, .045, CORAIL)
@meuble('tabouret', 'Tabouret')
def _(m):
    for i in range(3): a = 2.094 * i + .5; m.tube(.13 * math.sin(a), .17, .13 * math.cos(a), .03, .34, BOIS2, seg=8, rot=(8 * math.cos(a), 0, -8 * math.sin(a)))
    m.tube(0, .36, 0, .19, .05, MIEL, seg=14, tex='bois-doux', rep=2); m.tube(0, .39, 0, .165, .02, MENTHE, seg=14, tex='tricot', rep=3)
@meuble('coussin', 'Coussin')
def _(m): m.boule(0, .1, 0, .27, .11, .27, '#f29a8a', seg=12, lat=7, tex='tricot', rep=2); m.boule(0, .205, 0, .035, .02, .035, CREME, seg=8, lat=4); [m.boule(.24 * math.sin(a), .1, .24 * math.cos(a), .035, .035, .035, BEURRE, seg=6, lat=4) for a in (.785, 2.356, 3.927, 5.498)]
# ------------------------------------------------------------------------------------------------ tables
@meuble('table', 'Table ronde')
def _(m):
    m.tube(0, .2, 0, .07, .38, BOIS, seg=10, bas=1.2, haut=.9); m.tube(0, .03, 0, .2, .05, BOIS2, seg=12); m.tube(0, .42, 0, .43, .055, MIEL, seg=20, tex='bois-doux', rep=1.4); m.tube(0, .447, 0, .3, .012, '#ffffff', seg=20, tex='plaid', rep=2); m.tube(0, .405, 0, .435, .02, BOIS, seg=20)
    m.tube(.12, .465, .02, .1, .03, CREME, seg=12, bas=.7); [m.boule(.12 + x, .5, .02 + z, .042, .04, .042, c, seg=8, lat=5) for x, z, c in ((-.04, .02, '#ef6f5e'), (.04, .03, '#ffd45e'), (0, -.04, '#8fc46f'))]
@meuble('table-basse', 'Table basse')
def _(m): pieds(m, .3, .2, .2); bois(m, 0, .225, 0, .4, .025, .28, MIEL, rep=1.4); m.boite(0, .252, 0, .2, .004, .28, '#ffffff', tex='tricot', rep=2)
@meuble('bureau', 'Bureau')
def _(m):
    bois(m, 0, .425, 0, .44, .025, .3, MIEL, rep=1.4); bois(m, .29, .2, 0, .14, .2, .26, BOIS); [m.tube(-.38, .2, z, .035, .4, BOIS2, seg=8) for z in (-.24, .24)]
    for y in (.31, .13): tiroir(m, .29, y, .26, .12, .075, MIEL, 14)
    m.tube(-.3, .47, -.18, .06, .02, OR, seg=10); m.tube(-.3, .57, -.18, .012, .2, OR, seg=6); m.cone(-.27, .69, -.15, .085, .1, MENTHE, seg=10, rot=(18, 0, -18)); m.boule(-.26, .65, -.14, .035, .035, .035, '#fff0b0', seg=8, lat=5, lum=.9); m.boite(.3, .465, -.18, .1, .015, .07, CORAIL, rot=(0, 14, 0)); m.boite(.29, .492, -.18, .085, .013, .06, CIEL, rot=(0, -8, 0))
@meuble('chevet', 'Table de chevet')
def _(m): pieds(m, .15, .14, .12); bois(m, 0, .26, -.05, .2, .15, .19, BOIS); bois(m, 0, .42, -.05, .22, .02, .21, MIEL); tiroir(m, 0, .32, .14, .16, .06, MIEL, 12); m.tube(-.09, .45, -.12, .06, .02, OR, seg=10); m.tube(-.09, .5, -.12, .014, .1, OR, seg=6); m.tube(-.09, .59, -.12, .1, .13, '#fff0c0', seg=12, bas=1.1, haut=.6, lum=.75)
@meuble('comptoir', 'Comptoir')
def _(m):
    bois(m, 0, .38, 0, .47, .38, .3, BOIS, tex='planches', rep=1.4); bois(m, 0, .785, .01, .5, .025, .34, MIEL, rep=1.4); m.boite(0, .06, .01, .49, .06, .31, BOIS2)
    for x in (-.24, .24): bois(m, x, .42, .305, .19, .24, .012, MIEL); m.coeur(x, .44, .322, .06, CORAIL)
    m.boite(0, .73, .33, .5, .03, .02, CREME)
@meuble('plan', 'Plan de travail')
def _(m):
    bois(m, 0, .38, -.04, .47, .38, .34, '#fff0d8', tex='bois-doux'); m.boite(0, .785, -.02, .5, .025, .38, '#f4e6d0', tex='marbre'); tiroir(m, 0, .64, .3, .42, .075, MENTHE, 14)
    for s in (-1, 1): battant(m, s, .43, .3, .22, .3, MENTHE)
    m.boite(-.25, .82, -.05, .13, .012, .1, MIEL, tex='bois-doux', rep=3); m.boule(-.28, .86, -.04, .045, .04, .045, '#ef6f5e', seg=8, lat=5); m.boule(-.2, .855, -.08, .06, .03, .035, '#e8b870', seg=8, lat=5)
# ------------------------------------------------------------------------------------------------ ranger
def rayonnages(m, H, contenu, l=.43, col=BOIS, fond='#f2d6ac', p=.15, z=-.3):
    """un meuble à étagères garnies ; contenu = une fonction par rayon"""
    m.boite(0, H / 2, z - p + .015, l, H / 2, .015, fond, tex='planches', rep=2); [bois(m, s * l, H / 2, z, .03, H / 2, p, col) for s in (-1, 1)]
    n = len(contenu); e = (H - .1) / n
    for i, f in enumerate(contenu): y = .06 + i * e; bois(m, 0, y, z, l, .02, p, MIEL); f(y + .02)
    bois(m, 0, H - .025, z, l + .03, .025, p + .02, MIEL)
    for s in (-1, 1): m.boule(s * (l + .01), H + .02, z + p - .02, .04, .04, .04, MIEL, seg=8, lat=5)
def biblio(m, haut=False):
    a = lambda y: (livres(m, -.18, y, -.29, .22), m.boule(.2, y + .07, -.26, .07, .07, .07, CIEL, seg=10, lat=6), m.tube(.2, y + .01, -.26, .05, .02, OR, seg=8), livres(m, .355, y, -.29, .045, .1))
    b = lambda y: (livres(m, .16, y, -.29, .24), plante(m, -.27, y, -.26, .07, CREME, None), m.boite(-.12, y + .03, -.27, .05, .03, .07, ROSE))
    c = lambda y: (livres(m, -.24, y, -.29, .16, .1), m.boite(.05, y + .09, -.28, .08, .09, .012, MIEL, rot=(-8, 0, 0)), m.boite(.05, y + .09, -.265, .06, .07, .006, '#ffffff', tex='papier-fleurs', rep=3, rot=(-8, 0, 0)), livres(m, .29, y, -.29, .11))
    rayonnages(m, 1.18, [a, b, c])
@meuble('bibliotheque', 'Bibliothèque')
def _(m): biblio(m)
@meuble('bibliotheque-meuble', 'Grande bibliothèque')
def _(m): biblio(m); m.tube(.36, .55, -.05, .02, 1.06, BOIS2, seg=6, rot=(14, 0, 0)); m.tube(.14, .55, -.05, .02, 1.06, BOIS2, seg=6, rot=(14, 0, 0)); [m.tube(.25, y, -.05 + (.55 - y) * .25 * -1, .016, .22, MIEL, seg=6, rot=(0, 0, 90)) for y in (.2, .42, .64, .86)]
def potiches(m):
    P = lambda y, l: [((m.tube(x, y + h / 2, -.27, r, h, c, seg=10, bas=.8, haut=1), m.boule(x, y + h, -.27, r * .9, r * .35, r * .9, CREME, seg=8, lat=4)) if k else plante(m, x, y, -.26, r, c, fl)) for x, r, h, c, k, fl in l]
    rayonnages(m, 1.18, [lambda y: P(y, [(-.28, .085, .17, CORAIL, 1, None), (-.04, .09, .14, CIEL, 1, None), (.23, .11, 0, MENTHE, 0, ('#ff8fa8', '#ffd45e'))]), lambda y: (pots(m, -.14, y, -.23, .22, .1), P(y, [(.24, .085, .19, LILAS, 1, None)])), lambda y: P(y, [(-.26, .095, 0, BEURRE, 0, ('#ffffff', '#ff8fa8')), (0, .075, .18, ROSE, 1, None), (.25, .08, .13, MENTHE, 1, None)])], p=.17)
@meuble('etagere', 'Étagère à pots')
def _(m): potiches(m)
@meuble('etagere-pots', 'Étagère à pots')
def _(m): potiches(m)
@meuble('armoire', 'Armoire')
def _(m):
    bois(m, 0, .74, -.14, .42, .66, .23, BOIS); m.boite(0, .74, .092, .39, .62, .004, '#4a2f22'); [m.boite(x, .72, .098, .07, .3, .006, c, tex='tricot', rep=2) for x, c in ((-.24, ROSE), (-.08, CIEL), (.08, BEURRE), (.24, MENTHE))]; m.tube(0, 1.08, .1, .012, .74, OR, seg=6, rot=(0, 0, 90))
    for s in (-1, 1): battant(m, s, .41, .74, .62, .1, MIEL, coeur='#e8b67c'); m.boule(s * .36, .05, .02, .05, .05, .05, BOIS2, seg=8, lat=5); m.boule(s * .36, .05, -.3, .05, .05, .05, BOIS2, seg=8, lat=5)
    bois(m, 0, 1.42, -.13, .46, .03, .26, MIEL); m.tube(0, 1.42, .1, .22, .05, MIEL, seg=16, rot=(90, 0, 0)); m.coeur(0, 1.52, .13, .06, ROSE); m.boite(.22, 1.5, -.15, .16, .06, .12, '#f2d6ac', tex='osier', rep=3)
@meuble('commode', 'Commode')
def _(m):
    bois(m, 0, .4, -.15, .42, .34, .24, BOIS); bois(m, 0, .775, -.15, .45, .025, .27, MIEL); [m.boule(s * .36, .04, z, .045, .045, .045, BOIS2, seg=8, lat=5) for s in (-1, 1) for z in (-.33, .04)]
    for i, y in enumerate((.64, .41, .18)): tiroir(m, 0, y, .09, .38, .1, (MIEL, '#e8b67c', MIEL)[i], 14 - 3 * i)
@meuble('panier', 'Panier')
def _(m):
    m.tube(0, .15, 0, .27, .28, '#d9a866', seg=14, bas=.8, haut=1.05, tex='osier', rep=2); m.tube(0, .29, 0, .295, .045, '#c08a4e', seg=14); m.tube(0, .3, 0, .25, .02, '#8d5b36', seg=14)
    for x, z, c in ((-.1, .06, '#ef6f5e'), (.1, .08, '#ffd45e'), (.02, -.1, '#8fc46f'), (-.14, -.09, '#ff9a5e'), (.15, -.06, '#ef6f5e'), (0, .02, '#ffb84e')): m.boule(x, .345, z, .085, .08, .085, c, seg=8, lat=6)
@meuble('sacs-farine', 'Sacs de farine')
def _(m):
    for x, z, e, a in ((-.17, -.06, 1, 0), (.19, -.1, .92, 20), (.04, .17, .8, -15)):
        m.boule(x, .2 * e, z, .19 * e, .23 * e, .17 * e, '#f2e2c4', seg=10, lat=7, tex='tricot', rep=2, rot=(0, a, 0)); m.tube(x, .42 * e, z, .06 * e, .07 * e, '#d8b888', seg=8, bas=.8, haut=1.5); m.boite(x, .2 * e, z + .165 * e, .07, .06, .01, CORAIL, rot=(0, a, 0))
@meuble('coffre', 'Coffre')
def _(m): coffre(m, BOIS, MIEL, OR, .06)
def coffre(m, col, col2, ferr, y0=0, tresor=False, rayon=1.2, h=.24):
    bois(m, 0, y0 + h / 2, 0, .36, h / 2, .24, col, tex='planches', rep=2); m.boite(0, y0 + h, 0, .33, .006, .21, '#4a2f22')
    if tresor: m.boule(0, y0 + h - .03, 0, .3, .1, .18, OR, seg=12, lat=6, lum=.35); [m.tube(x, y0 + h + .05, z, .04, .012, '#ffe08f', seg=10, rot=(q, q, 0), lum=.4) for x, z, q in ((-.14, .04, 20), (.05, .08, -25), (.16, -.02, 30))]; m.boule(-.02, y0 + h + .06, -.05, .045, .045, .045, '#ff8a9c', seg=6, lat=4, lum=.4)
    A = dict(anim='ouvre', pivot=(0, y0 + h, -.24), axe='x', angle=-108, rayon=rayon)
    for i, (yy, w) in enumerate(((.035, .24), (.095, .215), (.145, .165), (.175, .095))): bois(m, 0, y0 + h + yy, 0, .365, .035, w, col2 if i % 2 == 0 else col, tex='planches', **A)
    for s in (-1, 1):
        m.boite(s * .24, y0 + h / 2, 0, .035, h / 2 + .004, .25, ferr); [m.boite(s * .24, y0 + h + yy, 0, .036, .036, w + .012, ferr, **A) for yy, w in ((.035, .24), (.095, .215), (.147, .165), (.18, .095))]
        for z in (-.2, .2): m.boule(s * .32, y0 + .01, z, .04, .04, .04, FONCE, seg=7, lat=4)
    m.boite(0, y0 + h + .0, .255, .06, .06, .018, ferr, **A); m.boule(0, y0 + h - .01, .278, .022, .026, .01, FONCE, seg=8, lat=5, **A)
@meuble('coffre-tresor', 'Coffre au trésor')
def _(m): coffre(m, '#a8563e', '#c96f4a', OR, .03, True)
@meuble('coffre-carte', 'Coffre des cartes', carte=True)
def _(m): coffre(m, BOIS, '#c98a52', OR, .02, True, h=.26)
# ------------------------------------------------------------------------------------------------ se chauffer, cuisiner
@meuble('cheminee', 'Cheminée')
def _(m):
    z = -.18
    for s in (-1, 1): m.boite(s * .34, .42, z, .11, .42, .22, '#e0a58a', tex='briques-douces', rep=1.6)
    m.boite(0, .74, z, .24, .16, .22, '#e0a58a', tex='briques-douces', rep=1.6); m.tube(0, .55, z + .19, .235, .07, '#f0dcc4', seg=16, rot=(90, 0, 0)); m.boite(0, .3, -.36, .24, .3, .03, '#3a2a28');
    m.tube(0, .52, z + .195, .185, .075, '#3a2a28', seg=16, rot=(90, 0, 0)); m.boite(0, .27, z + .2, .185, .26, .034, '#3a2a28'); m.boite(0, .035, .1, .46, .035, .2, PIERRE, tex='pierres-rondes', rep=2); bois(m, 0, .97, -.16, .48, .045, .27, MIEL)
    feu(m, .07, .1, 1.15); [m.boite(x, .13, .235, .012, .08, .012, FONCE) for x in (-.2, -.1, 0, .1, .2)]; m.boite(0, .2, .235, .23, .014, .014, OR)
    m.boite(0, 1.5, -.28, .27, .52, .12, '#e0a58a', tex='briques-douces', rep=1.6); [m.boule(s * .36, .9, .09, .05, .08, .03, (CORAIL, MENTHE)[s > 0], seg=8, lat=5) for s in (-1, 1)]
@meuble('poele', 'Poêle à bois')
def _(m):
    [m.tube(s * .17, .05, z, .03, .12, FONCE, seg=6) for s in (-1, 1) for z in (-.14, .14)]; m.tube(0, .35, 0, .27, .5, '#5f7f86', seg=14, bas=.92, haut=1); m.tube(0, .61, 0, .3, .05, OR, seg=14); m.tube(0, .11, 0, .28, .04, OR, seg=14); m.boule(0, .62, 0, .27, .14, .27, '#5f7f86', seg=14, lat=6); m.tube(0, 1.3, -.06, .075, 1.3, '#4f6a70', seg=10); m.tube(0, .82, -.06, .095, .04, OR, seg=10)
    m.tube(0, .36, .245, .15, .06, OR, seg=14, rot=(90, 0, 0)); m.tube(0, .36, .262, .12, .05, '#ff9a3a', seg=14, rot=(90, 0, 0), tex='braises', rep=4, lum=.85); [m.cone(x, .36, .295, .035, .12, c, seg=6, lum=1, anim='flamme', rz=.012) for x, c in ((-.04, '#ffb84e'), (.045, '#ffb84e'), (0, '#ffe27a'))]; m.boule(0, .4, .3, .022, .03, .02, '#ffd06a', anim='etincelles')
    m.boule(.1, .8, .06, .1, .085, .1, CORAIL, seg=10, lat=6); m.tube(.1, .88, .06, .04, .03, CREME, seg=8)
@meuble('cuisiniere', 'Cuisinière')
def _(m):
    m.boite(0, .4, -.05, .4, .38, .33, '#fff0d8'); m.boite(0, .795, -.05, .42, .02, .35, '#5a5560'); m.boite(0, .02, -.05, .38, .02, .3, FONCE); m.boite(0, .92, -.37, .42, .12, .03, '#fff0d8', tex='carrelage', rep=2)
    m.boite(0, .38, .285, .3, .2, .006, '#3a2a28'); m.boite(0, .26, .29, .24, .03, .006, '#ff9a3a', tex='braises', rep=4, lum=.6); A = dict(anim='ouvre', pivot=(0, .16, .29), axe='x', angle=82, rayon=1.0)
    m.boite(0, .38, .305, .32, .22, .018, CORAIL, **A); m.boite(0, .37, .326, .22, .12, .006, '#ffc46a', lum=.55, **A); m.tube(0, .555, .35, .018, .5, CREME, seg=8, rot=(0, 0, 90), **A)
    for i in range(4): m.tube(-.27 + i * .18, .7, .29, .035, .04, (CORAIL, CREME)[i % 2], seg=10, rot=(90, 0, 0))
    for x, z in ((-.2, .1), (.2, .1), (-.2, -.2), (.2, -.2)): m.tube(x, .82, z, .1, .015, FONCE, seg=12)
    m.tube(-.2, .9, -.1, .12, .15, CIEL, seg=12); m.tube(-.2, .985, -.1, .125, .025, CREME, seg=12); m.boule(-.2, 1.01, -.1, .03, .03, .03, OR, seg=8, lat=5); m.boule(-.2, 1.0, -.08, .05, .04, .05, '#ffffff', anim='fumee', vitesse=1.6); m.tube(.2, .845, .1, .11, .035, '#6a6470', seg=12); m.boite(.2, .85, .28, .018, .012, .1, BOIS); m.boule(.18, .868, .1, .05, .014, .05, '#ffffff', seg=8, lat=4); m.boule(.18, .88, .1, .022, .014, .022, '#ffc23e', seg=6, lat=4)
@meuble('frigo', 'Frigo')
def _(m):
    m.boite(0, .68, -.1, .33, .62, .27, MENTHE); m.boule(0, 1.29, -.1, .33, .07, .27, MENTHE, seg=12, lat=5); m.boite(0, .5, .172, .29, .38, .004, '#fffaf0', lum=.4)
    for y in (.32, .58): m.boite(0, y, .176, .28, .012, .006, '#d4e4dc'); [m.boule(x, y + .06, .178, .05, .05, .01, c, seg=8, lat=5) for x, c in ((-.18, '#ef6f5e'), (-.05, '#ffd45e'), (.1, '#8fc46f'), (.21, '#ff9a5e'))]
    A = dict(anim='ouvre', pivot=(-.32, .5, .18), axe='y', angle=-105, rayon=1.2); m.boite(0, .5, .205, .325, .42, .028, '#b4e2c6', **A); m.boite(0, 1.12, .205, .325, .15, .028, '#b4e2c6'); m.tube(.24, .66, .25, .016, .22, CREME, seg=8, **A); m.tube(.24, 1.1, .25, .016, .14, CREME, seg=8)
    m.coeur(-.12, .7, .24, .04, CORAIL); m.formes[-1].update(A); m.formes[-2].update(A); m.formes[-3].update(A)
    for f in m.formes[-3:]: f['pivot'] = [-.32, .5, .18]; f['angle'] = -105
    m.boite(.02, 1.14, .236, .05, .06, .004, BEURRE, rot=(0, 0, 8)); [m.boule(s * .24, .04, z, .04, .05, .04, FONCE, seg=7, lat=4) for s in (-1, 1) for z in (-.28, .1)]
@meuble('evier', 'Évier')
def _(m):
    bois(m, 0, .38, -.04, .45, .38, .32, '#fff0d8'); m.boite(0, .785, -.02, .48, .025, .36, '#f4e6d0', tex='marbre'); m.boite(.05, .79, .02, .26, .026, .2, '#d8e2e6'); m.boite(.05, .8, .02, .22, .018, .16, '#8fd0ee', lum=.2)
    for s in (-1, 1): battant(m, s, .42, .37, .3, .28, CIEL)
    m.tube(.05, .9, -.24, .022, .2, OR, seg=8); m.tube(.05, 1.0, -.16, .022, .18, OR, seg=8, rot=(90, 0, 0)); m.tube(.05, .97, -.07, .024, .06, OR, seg=8); m.boule(-.33, .86, -.1, .06, .06, .06, ROSE, seg=8, lat=5); m.boite(0, .93, -.37, .48, .12, .015, '#fffaf0', tex='carrelage', rep=2)
@meuble('machine', 'Machine')
def _(m):
    m.boite(0, .4, -.05, .38, .38, .3, '#c4d4dc', tex='tole', rep=2); m.boule(0, .78, -.05, .38, .12, .3, '#dce8ee', seg=14, lat=6); m.tube(0, .46, .25, .2, .05, OR, seg=16, rot=(90, 0, 0)); m.tube(0, .46, .265, .16, .05, '#8fe0d4', seg=16, rot=(90, 0, 0), lum=.6)
    A = dict(anim='tourne', axe='z', pivot=(0, .46, .3), vitesse=60); [m.boite(0, .46, .3, .13, .02, .008, CREME, rot=(0, 0, a), **A) for a in (0, 60, 120)]; [m.boule(x, .16, .26, .035, .035, .02, c, seg=8, lat=5, lum=.6) for x, c in ((-.2, '#ff8a7a'), (0, '#ffe08f'), (.2, '#8fe08a'))]
    m.tube(.22, .98, -.1, .05, .3, '#9ab0bc', seg=8); m.boule(.22, 1.16, -.1, .055, .06, .055, '#ffffff', anim='fumee', vitesse=1.4); m.tube(-.2, .95, -.1, .015, .2, FONCE, seg=6); m.boule(-.2, 1.07, -.1, .045, .045, .045, '#ff8a7a', seg=8, lat=5, lum=.8)
@meuble('atelier-cuisine', 'Coin cuisine des cartes', carte=True)
def _(m):
    """une grosse cuisinière en émail, toute ronde : four qui rougeoie, marmite qui fume, bouilloire, hotte et ustensiles (steve, 2026-12-23)"""
    EMAIL, EMAIL2 = '#8fcdb4', '#a9dcc6'
    [m.tube(s * .36, .05, z, .045, .1, OR, seg=8, haut=.8) for s in (-1, 1) for z in (-.3, .2)]
    m.boite(0, .38, -.05, .38, .29, .3, EMAIL); [m.tube(s * .38, .38, z, .07, .58, EMAIL2, seg=10) for s in (-1, 1) for z in (-.29, .2)]; m.boite(0, .38, -.05, .44, .26, .24, EMAIL)
    m.boite(0, .7, -.05, .47, .03, .33, '#fff6e4'); m.tube(0, .7, .28, .03, .94, '#fff6e4', seg=8, rot=(0, 0, 90)); m.tube(0, .59, .29, .014, .7, OR, seg=6, rot=(0, 0, 90))
    m.boite(-.1, .34, .255, .25, .17, .016, '#fff6e4'); m.tube(-.1, .36, .275, .2, .03, '#fff6e4', seg=16, rot=(90, 0, 0), rz=.15); m.tube(-.1, .36, .285, .165, .03, '#5a3428', seg=16, rot=(90, 0, 0), rz=.115); m.boule(-.1, .32, .295, .12, .05, .012, '#ff9a3a', seg=10, lat=5, lum=.85)
    [m.cone(-.1 + x, .36, .305, .035, h, c, seg=6, lum=.9, anim='flamme') for x, h, c in ((-.06, .1, '#ffb84e'), (0, .14, '#ffd46a'), (.06, .09, '#ff9a3a'))]; m.tube(-.1, .505, .3, .014, .3, OR, seg=6, rot=(0, 0, 90))
    m.boite(.29, .42, .255, .09, .07, .014, '#fff6e4'); m.boite(.29, .25, .255, .09, .07, .014, '#fff6e4'); m.coeur(.29, .42, .272, .035, CORAIL); m.boule(.29, .27, .28, .02, .02, .02, OR, seg=8, lat=5); [m.boule(x, .65, .285, .028, .028, .02, c, seg=8, lat=5) for x, c in ((-.32, CORAIL), (-.2, BEURRE), (-.08, CORAIL), (.04, BEURRE))]
    m.tube(-.2, .74, -.02, .15, .02, FONCE, seg=14); m.tube(.22, .74, -.02, .13, .02, FONCE, seg=14)
    m.tube(-.2, .84, -.02, .16, .2, CORAIL, seg=14, bas=.88, haut=1.04); m.tube(-.2, .94, -.02, .17, .025, '#fff6e4', seg=14); m.tube(-.2, .945, -.02, .14, .025, '#f2b45e', seg=14, lum=.2); [m.boule(-.2 + x, .955, -.02 + z, .03, .022, .03, c, seg=6, lat=4) for x, z, c in ((-.06, .03, '#ef6f5e'), (.05, .05, '#8fc46f'), (.02, -.06, '#ffe08f'))]; [m.tube(-.2 + s * .18, .88, -.02, .03, .03, '#fff6e4', seg=8, rot=(90, 0, 0)) for s in (-1, 1)]
    m.boule(-.2, 1.0, -.02, .065, .055, .065, '#ffffff', anim='fumee', vitesse=1.3); m.tube(-.13, 1.06, -.02, .012, .26, MIEL, seg=6, rot=(0, 0, -24), anim='balance', axe='y', pivot=(-.2, .95, -.02), angle=35, vitesse=.8)
    m.boule(.22, .84, -.02, .115, .1, .115, CIEL, seg=12, lat=8); m.boule(.22, .945, -.02, .025, .025, .025, OR, seg=8, lat=5); m.tube(.33, .87, -.02, .025, .13, CIEL, seg=8, rot=(0, 0, -50), haut=.7); m.boite(.22, 1.0, -.02, .07, .012, .014, BOIS); [m.boite(.22 + s * .07, .95, -.02, .01, .05, .012, BOIS) for s in (-1, 1)]
    m.boite(0, 1.02, -.36, .44, .3, .02, '#fff6e4', tex='carrelage', rep=2); m.tube(0, 1.2, -.32, .012, .8, OR, seg=6, rot=(0, 0, 90)); [m.tube(x, 1.1, -.31, .009, .18, BOIS, seg=5) for x in (-.02, .08)]; m.boule(-.02, 1.0, -.31, .035, .04, .014, MIEL, seg=8, lat=5); m.tube(.08, 1.0, -.31, .035, .02, '#b4c4cc', seg=10, rot=(90, 0, 0)); coussin(m, .34, 1.08, -.31, .05, ROSE)
    m.tube(0, 1.42, -.2, .44, .22, EMAIL2, seg=16, haut=.5, rz=.26); m.tube(0, 1.31, -.2, .455, .04, OR, seg=16, rz=.275); m.tube(0, 1.68, -.24, .13, .34, EMAIL, seg=12); m.tube(0, 1.54, -.24, .15, .03, OR, seg=12); m.coeur(0, 1.42, .0, .05, '#fff6e4')
@meuble('atelier-etabli', 'Établi des cartes', carte=True)
def _(m):
    bois(m, 0, .56, 0, .47, .035, .27, MIEL, rep=1.4); [bois(m, s * .38, .26, 0, .05, .27, .2, BOIS) for s in (-1, 1)]; bois(m, 0, .16, 0, .36, .02, .2, BOIS); m.boite(-.14, .25, 0, .15, .07, .13, '#d9a866', tex='osier', rep=2); [m.tube(.2, .22 + .06 * i, .02, .035, .26, '#c98a52', seg=7, rot=(90, 0, 0)) for i in (0, 1)]
    bois(m, 0, .9, -.25, .46, .3, .02, '#f2d6ac', tex='planches'); m.boite(-.28, .98, -.21, .02, .12, .015, BOIS); m.boite(-.28, 1.1, -.2, .08, .035, .03, '#9ab0bc'); m.tube(-.05, .98, -.21, .012, .2, OR, seg=6); m.tube(-.05, 1.1, -.21, .045, .02, OR, seg=8, rot=(90, 0, 0)); m.boite(.2, 1.0, -.21, .11, .06, .008, '#c4d4dc', rot=(0, 0, 14)); bois(m, .09, .97, -.2, .035, .05, .018, CORAIL)
    m.tube(.24, .625, .06, .07, .06, CORAIL, seg=10); m.boule(-.24, .64, .05, .075, .06, .075, ROSE, seg=10, lat=6, tex='tricot', rep=3); m.boite(.02, .605, .08, .12, .008, .09, CIEL, rot=(0, 12, 0)); m.tube(.4, .76, -.12, .012, .32, FONCE, seg=6); m.cone(.36, .93, -.08, .08, .1, MENTHE, seg=10); m.boule(.36, .88, -.08, .035, .035, .035, '#fff0b0', seg=8, lat=5, lum=.9)
@meuble('atelier-couture', 'Machine à coudre des cartes', carte=True)
def _(m):
    bois(m, 0, .54, 0, .46, .03, .28, MIEL, rep=1.4); bois(m, .3, .28, 0, .14, .25, .24, '#fff1e2', tex='bardage'); [m.boite(.3, y, .245, .115, .065, .012, c) for y, c in ((.42, ROSE), (.26, MENTHE), (.1, BEURRE))]; [m.boule(.3, y, .265, .02, .02, .02, OR, seg=8, lat=5) for y in (.42, .26, .1)]
    [m.tube(-.38, .27, z, .03, .52, BOIS, seg=8) for z in (-.2, .2)]; m.boite(-.12, .08, .06, .16, .015, .1, BOIS2, rot=(12, 0, 0))
    m.boite(-.08, .59, -.02, .24, .025, .1, '#5f86a8'); m.tube(.09, .7, -.02, .055, .22, CIEL, seg=10); m.tube(-.04, .81, -.02, .05, .3, CIEL, seg=10, rot=(0, 0, 90)); m.boule(-.2, .8, -.02, .06, .07, .06, CIEL, seg=10, lat=6); m.boule(.1, .82, -.02, .058, .055, .058, CIEL, seg=10, lat=6)
    m.tube(-.2, .69, -.02, .01, .14, '#b4c4cc', seg=6, anim='balance', axe='x', pivot=(-.2, 1.2, -.02), angle=1.5, vitesse=4); m.tube(.165, .8, -.02, .07, .02, OR, seg=14, rot=(0, 0, 90)); m.tube(.0, .9, -.02, .035, .07, CORAIL, seg=10); m.coeur(-.05, .81, .035, .028, '#ffffff')
    m.boite(-.2, .585, .12, .14, .006, .16, '#ffffff', tex='papier-fleurs', rep=2); m.boite(-.2, .47, .285, .14, .11, .006, '#ffffff', tex='papier-fleurs', rep=2)
    bois(m, 0, .92, -.27, .44, .3, .02, '#f6dcb4', tex='planches')
    for r in range(2): [(m.tube(-.32 + .16 * i, 1.03 - .22 * r, -.21, .04, .1, (CORAIL, BEURRE, MENTHE, CIEL, LILAS)[(i + 2 * r) % 5], seg=10), m.tube(-.32 + .16 * i, 1.09 - .22 * r, -.21, .03, .015, CREME, seg=8)) for i in range(5)]
    m.tube(0, 1.22, -.25, .06, .84, ROSE, seg=10, rot=(0, 0, 90), tex='tricot', rep=2); m.boule(.34, .62, .14, .06, .055, .06, CORAIL, seg=10, lat=6); [m.boule(.34 + .03 * math.sin(2 * i), .68, .14 + .03 * math.cos(2 * i), .01, .01, .01, c, seg=6, lat=4) for i, c in enumerate((BEURRE, CIEL, '#ffffff'))]
# ------------------------------------------------------------------------------------------------ la salle de bains
@meuble('lavabo', 'Lavabo')
def _(m): m.tube(0, .32, -.18, .1, .62, '#fffaf0', seg=12, bas=1.3, haut=.9); m.boule(0, .68, -.12, .3, .13, .24, '#fffaf0', seg=14, lat=7); m.tube(0, .765, -.1, .22, .02, '#9adcf0', seg=14, rz=.165, lum=.2); m.tube(0, .84, -.29, .022, .16, OR, seg=8); m.tube(0, .92, -.23, .02, .14, OR, seg=8, rot=(90, 0, 0)); [m.boule(s * .11, .8, -.28, .035, .03, .035, OR, seg=8, lat=5) for s in (-1, 1)]; m.boule(.22, .81, -.14, .05, .03, .035, ROSE, seg=8, lat=5)
@meuble('baignoire', 'Baignoire')
def _(m):
    m.tube(0, .25, 0, .46, .32, '#fffaf0', seg=18, bas=.72, haut=1, rz=.325); m.tube(0, .4, 0, .47, .07, '#ffffff', seg=18, rz=.335); m.tube(0, .43, 0, .41, .03, '#9adcf0', seg=18, rz=.275, lum=.2); [m.boule(x, .46, z, r, r * .8, r, '#ffffff', seg=8, lat=5) for x, z, r in ((-.22, .05, .09), (-.08, -.1, .1), (.08, .1, .08), (-.3, -.08, .07), (.2, -.06, .07))]
    [m.boule(s * .3, .06, z, .05, .07, .05, OR, seg=8, lat=5) for s in (-1, 1) for z in (-.17, .17)]; m.boule(.18, .5, .1, .07, .055, .055, '#ffd84e', seg=8, lat=6); m.boule(.23, .57, .1, .042, .042, .042, '#ffd84e', seg=8, lat=5); m.cone(.275, .565, .1, .018, .04, '#ff8a3e', seg=6, rot=(0, 0, -90)); m.tube(.4, .56, 0, .022, .26, OR, seg=8); m.tube(.35, .69, 0, .02, .12, OR, seg=8, rot=(0, 0, 90))
@meuble('douche', 'Douche')
def _(m): m.boite(0, .05, 0, .42, .05, .42, '#fffaf0', tex='carrelage', rep=2); m.boite(0, .82, -.4, .42, .76, .02, '#dff2fa', tex='carrelage', rep=2); m.tube(.25, .9, -.35, .018, 1.2, OR, seg=8); m.tube(.25, 1.5, -.22, .018, .26, OR, seg=8, rot=(90, 0, 0)); m.cone(.25, 1.44, -.1, .1, .09, OR, seg=12); m.tube(0, 1.58, .38, .016, .84, OR, seg=8, rot=(0, 0, 90)); [m.boite(-.3 + i * .1, .86, .38 + .015 * (i % 2), .055, .7, .012, '#ffffff', tex='rideau-pois', rep=2) for i in range(4)]; m.boule(-.25, .14, -.2, .06, .05, .05, '#ffd84e', seg=8, lat=5)
@meuble('toilettes', 'Toilettes')
def _(m): m.tube(0, .15, .02, .14, .3, '#fffaf0', seg=12, bas=1.1, haut=.95); m.boule(0, .32, .06, .21, .1, .26, '#fffaf0', seg=14, lat=6); m.tube(0, .4, .06, .21, .035, ROSE, seg=16, rz=.25, tex='tricot', rep=3); m.boite(0, .5, -.28, .21, .2, .09, '#fffaf0'); m.boite(0, .715, -.28, .23, .025, .11, '#ffffff'); m.boule(0, .755, -.28, .03, .025, .03, OR, seg=8, lat=5); m.tube(.32, .1, -.2, .07, .2, CREME, seg=10)
@meuble('miroir', 'Miroir')
def _(m): m.tube(0, .72, -.05, .3, .06, OR, seg=20, rot=(82, 0, 0), rz=.52); m.tube(0, .72, -.025, .25, .05, '#d4f0fa', seg=20, rot=(82, 0, 0), rz=.46, lum=.3); m.boite(-.06, .85, .02, .02, .16, .004, '#ffffff', rot=(-8, 0, -24), lum=.4); [bois(m, s * .27, .14, .02, .03, .14, .12, MIEL) for s in (-1, 1)]; bois(m, 0, .16, -.02, .26, .03, .03, MIEL); m.coeur(0, 1.26, -.1, .06, ROSE)
# ------------------------------------------------------------------------------------------------ plantes, lampes, décorations
@meuble('plante', 'Plante verte')
def _(m):
    m.tube(0, .13, 0, .18, .26, CORAIL, seg=12, bas=.75, haut=1); m.tube(0, .26, 0, .2, .05, '#f5a88f', seg=12); m.tube(0, .275, 0, .16, .03, '#6b4229', seg=12)
    for i in range(8): a = .785 * i; q = 26 + 20 * (i % 2); m.boule(.17 * math.sin(a), .5 + .1 * (i % 2 == 0), .17 * math.cos(a), .075, .24, .03, ('#7fbf6a', '#6fae5c')[i % 2], seg=8, lat=6, rot=(q, math.degrees(a), 0))
    m.boule(0, .62, 0, .07, .26, .07, '#8fcf78', seg=8, lat=6)
@meuble('plante-en-pot', 'Plante en pot')
def _(m): plante(m, 0, 0, 0, .23, CIEL, ('#ff8fa8', '#ffd45e', '#ffffff', '#ff8fa8', '#ffd45e'))
@meuble('bonsai', 'Bonsaï')
def _(m): pieds(m, .2, .12, .1); bois(m, 0, .11, 0, .27, .02, .18, BOIS2); m.boite(0, .19, 0, .2, .06, .12, '#5f86a8'); m.boite(0, .25, 0, .22, .015, .14, '#7fa8c8'); m.boite(0, .262, 0, .19, .008, .11, '#8fb86a'); m.tube(-.02, .36, 0, .035, .22, BOIS2, seg=7, rot=(0, 0, 16)); m.tube(.03, .52, 0, .028, .2, BOIS2, seg=7, rot=(0, 0, -28)); [m.boule(x, y, z, r, r * .55, r * .85, c, seg=9, lat=5) for x, y, z, r, c in ((-.1, .5, .02, .13, '#6fae5c'), (.12, .62, 0, .16, '#7fbf6a'), (0, .73, -.02, .12, '#8fcf78'))]
@meuble('bac-plantes', 'Bac à fleurs')
def _(m): bois(m, 0, .15, 0, .44, .13, .2, MIEL, tex='planches'); bois(m, 0, .28, 0, .47, .02, .23, BOIS); m.boite(0, .295, 0, .42, .01, .18, '#6b4229'); [(m.boule(x, .4, z, .11, .12, .1, ('#7fb865', '#6fa858')[i % 2], seg=8, lat=5), m.tube(x, .5, z, .012, .12, '#6fa858', seg=5), m.boule(x, .57, z, .055, .05, .055, c, seg=8, lat=5), m.boule(x, .58, z + .04, .024, .024, .02, OR, seg=6, lat=4)) for i, (x, z, c) in enumerate(((-.31, .03, '#ff8fa8'), (-.1, -.05, '#ffd45e'), (.11, .04, '#ffffff'), (.32, -.03, '#c79aff')))]
@meuble('lampe', 'Lampe')
def _(m): m.tube(0, .03, 0, .16, .06, BOIS2, seg=14, haut=.85); m.tube(0, .5, 0, .025, .95, BOIS, seg=8); m.boule(0, .52, 0, .045, .045, .045, OR, seg=8, lat=5); m.tube(0, 1.06, 0, .22, .26, '#ffeab4', seg=16, bas=1.05, haut=.58, lum=.8, tex='rideau', rep=2); m.tube(0, .93, 0, .235, .025, CORAIL, seg=16); m.tube(0, 1.195, 0, .135, .022, CORAIL, seg=16); m.tube(.13, .84, 0, .006, .14, OR, seg=5, anim='balance', axe='z', pivot=(.13, .92, 0), angle=8); m.boule(.13, .76, 0, .02, .02, .02, OR, seg=6, lat=4, anim='balance', axe='z', pivot=(.13, .92, 0), angle=8)
@meuble('lanterne-papier', 'Lanterne en papier')
def _(m): m.tube(0, .03, 0, .17, .06, FONCE, seg=10); m.tube(0, .1, 0, .13, .08, FONCE, seg=10); m.boule(0, .36, 0, .23, .26, .23, '#ffe6b8', seg=14, lat=9, lum=.75); [m.tube(0, .36 + y, 0, r, .012, '#e8b878', seg=14) for y, r in ((-.13, .2), (0, .235), (.13, .2))]; m.tube(0, .62, 0, .12, .05, FONCE, seg=10)
@meuble('paravent', 'Paravent')
def _(m):
    for i, a in ((-1, 24), (0, -24), (1, 24)):
        with m.lieu(i * .3, 0, 0, a): m.boite(0, .6, 0, .165, .56, .012, '#fff6e4', tex='papier-fleurs', rep=1.4); [bois(m, s * .16, .6, 0, .016, .6, .022, BOIS2) for s in (-1, 1)]; [bois(m, 0, y, 0, .16, .018, .02, BOIS2) for y in (.05, .62, 1.18)]
@meuble('tapis', 'Tapis')
def _(m): m.boite(0, .012, 0, .47, .012, .36, CORAIL); m.boite(0, .018, 0, .43, .012, .32, '#ffffff', tex='tapis-losanges', rep=1); [m.boite(s * .5, .01, 0, .33, .004, .04, '#ffffff', rot=(0, 90, 0), tex='frange', rep=1) for s in (-1, 1)]
@meuble('deco', 'Vase fleuri')
def _(m): m.tube(0, .04, 0, .13, .08, CIEL, seg=12, bas=.8); m.boule(0, .22, 0, .19, .19, .19, CIEL, seg=14, lat=8); m.tube(0, .4, 0, .1, .1, CIEL, seg=12, haut=1.3); m.tube(0, .24, 0, .194, .04, CREME, seg=14); [(m.tube(.1 * math.sin(a), .54, .1 * math.cos(a), .012, .24, '#6fa858', seg=5, rot=(20 * math.cos(a), 0, -20 * math.sin(a))), m.boule(.16 * math.sin(a), .67 + .05 * (i % 2), .16 * math.cos(a), .075, .07, .075, c, seg=8, lat=5)) for i, (a, c) in enumerate(((.2, '#ff8fa8'), (1.4, '#ffd45e'), (2.7, '#ffffff'), (4.0, '#c79aff'), (5.2, '#ff9a6a')))]; m.boule(0, .76, 0, .085, .08, .085, '#ff8fa8', seg=8, lat=5); m.boule(0, .56, 0, .14, .09, .14, '#7fb865', seg=8, lat=5)
@meuble('tableau', 'Tableau')
def _(m): [m.tube(s * .24, .5, -.02 + .02, .025, 1.0, BOIS, seg=7, rot=(-6, 0, -s * 8)) for s in (-1, 1)]; m.tube(0, .5, -.18, .022, 1.0, BOIS2, seg=7, rot=(14, 0, 0)); bois(m, 0, .42, .06, .3, .025, .05, MIEL); m.boite(0, .72, .04, .33, .27, .018, OR, rot=(-6, 0, 0)); m.boite(0, .72, .06, .28, .22, .01, '#a8dcf4', rot=(-6, 0, 0)); m.boule(.0, .57, .084, .26, .08, .008, '#8fd07a', seg=12, lat=6); m.boule(.14, .82, .062, .05, .05, .008, '#ffe07a', seg=10, lat=6, lum=.3); m.boule(-.11, .69, .072, .07, .08, .008, '#f5a3b0', seg=10, lat=6); m.boite(-.11, .6, .072, .012, .05, .004, BOIS2)
@meuble('horloge', 'Horloge')
def _(m):
    bois(m, 0, .08, -.12, .23, .08, .17, BOIS2); bois(m, 0, .52, -.12, .17, .4, .12, BOIS); m.boite(0, .5, .003, .11, .3, .006, '#4a2f22'); bois(m, 0, 1.12, -.12, .24, .22, .16, BOIS); m.tube(0, 1.3, -.12, .24, .32, MIEL, seg=16, rot=(90, 0, 0)); m.boule(0, 1.56, -.05, .05, .06, .05, OR, seg=8, lat=5)
    m.tube(0, 1.16, .045, .19, .04, OR, seg=20, rot=(90, 0, 0)); m.tube(0, 1.16, .055, .165, .04, '#fffaf0', seg=20, rot=(90, 0, 0), lum=.3)
    for i in range(12): a = math.radians(30 * i); m.boite(.135 * math.sin(a), 1.16 + .135 * math.cos(a), .078, .008, .012 if i % 3 else .022, .003, FONCE, rot=(0, 0, -30 * i))
    m.boite(0, 1.195, .084, .012, .045, .004, FONCE, anim='heures', axe='z', pivot=(0, 1.16, .084)); m.boite(0, 1.215, .092, .008, .068, .004, CORAIL, anim='minutes', axe='z', pivot=(0, 1.16, .09)); m.boule(0, 1.16, .096, .016, .016, .008, OR, seg=8, lat=4)
    A = dict(anim='balance', axe='z', pivot=(0, .82, .02), angle=11, vitesse=1.2); m.boite(0, .6, .02, .01, .2, .005, OR, **A); m.tube(0, .38, .022, .06, .016, OR, seg=14, rot=(90, 0, 0), lum=.2, **A)
    for s in (-1, 1): m.tube(s * .14, .52, .01, .022, .72, MIEL, seg=8)
@meuble('piano', 'Piano')
def _(m):
    bois(m, 0, .5, -.24, .45, .48, .17, '#8a5038'); bois(m, 0, .98, -.22, .48, .02, .2, '#a8644a'); bois(m, 0, .56, .04, .45, .03, .16, '#8a5038'); m.boite(0, .6, .06, .4, .012, .11, '#fffaf0'); [m.boite(-.35 + i * .1, .615, .025, .02, .014, .07, '#3a2a30') for i in (0, 1, 3, 4, 5, 7)]; [m.tube(s * .4, .27, .14, .035, .54, '#a8644a', seg=8, bas=.8, haut=1.2) for s in (-1, 1)]
    m.boite(0, .78, -.05, .17, .1, .008, '#fffaf0', rot=(-12, 0, 0)); [m.boite(0, .74 + .035 * i, -.043 - .007 * i, .13, .003, .003, FONCE) for i in range(3)]; [m.boite(x, .08, -.02, .03, .012, .05, OR) for x in (-.06, .06)]; m.coeur(-.32, .8, -.06, .05, ROSE); m.coeur(.32, .8, -.06, .05, ROSE)
@meuble('aquarium', 'Aquarium')
def _(m):
    bois(m, 0, .2, 0, .4, .2, .24, MIEL, tex='planches'); m.boite(0, .62, 0, .38, .2, .22, '#8fdcf0', lum=.45); m.boite(0, .45, 0, .385, .04, .225, '#f4dcaa'); m.boite(0, .84, 0, .4, .025, .24, CREME); [m.boite(s * .385, .62, sz * .22, .015, .2, .015, CREME) for s in (-1, 1) for sz in (-1, 1)]
    for x, y, c, v in ((-.12, .66, '#ff9a5e', .5), (.16, .58, '#ffd84e', .7)): A = dict(anim='balance', axe='y', pivot=(x, y, -.3), angle=16, vitesse=v); m.boule(x, y, .235, .065, .045, .015, c, seg=10, lat=6, **A); m.cone(x - .08, y, .235, .04, .05, c, seg=6, rot=(0, 0, -90), rz=.012, **A); m.boule(x + .035, y + .01, .25, .01, .01, .006, FONCE, seg=6, lat=4, **A)
    for x in (-.28, .28): [m.boule(x + .03 * i, .55 + .03 * i, .23, .022, .09, .012, '#6fbf7a', seg=6, lat=5, anim='balance', axe='z', pivot=(x, .47, .23), angle=9, vitesse=.6) for i in (-1, 0, 1)]
    m.boule(.05, .5, .235, .07, .05, .02, '#c8a0e0', seg=8, lat=5)
@meuble('armure', 'Armure')
def _(m): m.tube(0, .05, 0, .24, .1, BOIS2, seg=12); [m.tube(s * .09, .27, 0, .065, .36, '#b4c4cc', seg=10) for s in (-1, 1)]; [m.boule(s * .09, .12, .04, .075, .05, .11, '#9ab0bc', seg=8, lat=5) for s in (-1, 1)]; m.boule(0, .62, 0, .21, .22, .16, '#c4d4dc', seg=12, lat=8); m.tube(0, .47, 0, .19, .05, OR, seg=12); [m.boule(s * .23, .73, 0, .095, .09, .095, '#b4c4cc', seg=10, lat=6) for s in (-1, 1)]; [m.tube(s * .25, .54, .03, .05, .28, '#b4c4cc', seg=8) for s in (-1, 1)]; m.boule(0, .97, 0, .18, .18, .17, '#c4d4dc', seg=12, lat=8); m.boite(0, .97, .155, .12, .02, .03, '#3a3a48'); m.boule(0, 1.2, -.03, .05, .12, .1, CORAIL, seg=8, lat=6); m.coeur(0, .66, .15, .06, CORAIL)
@meuble('longue-vue', 'Longue-vue')
def _(m): [m.tube(.15 * math.sin(a), .32, .15 * math.cos(a), .025, .68, BOIS, seg=7, rot=(-24 * math.cos(a), 0, 24 * math.sin(a))) for a in (0, 2.094, 4.189)]; m.boule(0, .66, 0, .07, .07, .07, OR, seg=10, lat=6); m.tube(0, .78, .06, .085, .4, CIEL, seg=12, rot=(58, 0, 0)); m.tube(0, .9, .25, .1, .14, CIEL, seg=12, rot=(58, 0, 0)); m.tube(0, .94, .315, .108, .03, OR, seg=12, rot=(58, 0, 0)); m.tube(0, .945, .325, .085, .03, '#d8f4ff', seg=12, rot=(58, 0, 0), lum=.4); m.tube(0, .66, -.14, .06, .12, OR, seg=10, rot=(58, 0, 0))
@meuble('cordages', 'Cordages')
def _(m): [m.tube(0, .045 + .075 * i, 0, .3 - .035 * i, .085, ('#e0c08a', '#d4ae74')[i % 2], seg=16, haut=.95, tex='tricot', rep=3) for i in range(4)]; m.tube(0, .3, 0, .11, .04, FONCE, seg=12); m.tube(.3, .04, .22, .035, .3, '#e0c08a', seg=7, rot=(90, 40, 0)); m.boule(-.05, .33, .08, .09, .03, .06, CORAIL, seg=8, lat=4)
@meuble('meule', 'Meule')
def _(m): m.tube(0, .15, 0, .38, .3, PIERRE, seg=16, tex='pierre-taille', rep=2); A = dict(anim='tourne', axe='y', pivot=(0, .4, 0), vitesse=24); m.tube(0, .4, 0, .33, .16, '#e6dccb', seg=16, tex='pierre-taille', rep=2, **A); m.tube(0, .5, 0, .1, .06, FONCE, seg=12, **A); m.tube(.24, .58, 0, .03, .22, BOIS, seg=8, **A); m.boule(.24, .7, 0, .042, .042, .042, MIEL, seg=8, lat=5, **A); m.boite(0, .32, .36, .1, .02, .1, BOIS); m.boule(0, .33, .44, .1, .05, .06, '#fffaf0', seg=8, lat=5)
@meuble('statue-chat', 'Statue de chat')
def _(m):
    m.boite(0, .07, 0, .26, .07, .22, '#d8584a'); m.boite(0, .15, 0, .23, .015, .19, OR); m.boule(0, .38, 0, .2, .24, .17, '#fffaf0', seg=12, lat=8); m.boule(0, .7, .02, .2, .17, .17, '#fffaf0', seg=12, lat=8)
    for s in (-1, 1): m.cone(s * .12, .87, 0, .07, .13, '#fffaf0', seg=6, rot=(0, 0, -s * 14)); m.cone(s * .12, .86, .025, .04, .09, ROSE, seg=6, rot=(0, 0, -s * 14)); m.boule(s * .075, .72, .175, .022, .03, .014, '#3a2a30', seg=8, lat=5); m.boule(s * .12, .67, .165, .03, .018, .012, ROSE, seg=8, lat=4); m.boule(s * .1, .18, .14, .07, .045, .08, '#fffaf0', seg=8, lat=5)
    m.boule(0, .68, .19, .016, .012, .01, '#ff8a9c', seg=6, lat=4); m.tube(0, .55, .02, .165, .045, '#d8584a', seg=14); m.boule(0, .53, .17, .04, .04, .035, OR, seg=8, lat=5); m.boule(.0, .37, .15, .075, .1, .04, OR, seg=10, lat=6)
    A = dict(anim='balance', axe='x', pivot=(.2, .5, .02), angle=16, vitesse=.8); m.boule(.22, .62, .04, .055, .13, .06, '#fffaf0', seg=8, lat=6, **A); m.boule(.22, .74, .06, .065, .06, .065, '#fffaf0', seg=8, lat=5, **A); m.boule(.0, .82, .14, .06, .035, .03, '#ffb35e', seg=8, lat=5)
@meuble('colonne-int', 'Colonne')
def _(m): m.boite(0, .06, 0, .27, .06, .27, PIERRE, tex='pierre-taille', rep=2); m.tube(0, .16, 0, .24, .08, '#fff6e6', seg=14); m.tube(0, .98, 0, .18, 1.6, '#fff6e6', seg=14, bas=1.08, haut=.94, tex='marbre'); m.tube(0, 1.8, 0, .24, .08, OR, seg=14, bas=.8); m.boite(0, 1.88, 0, .27, .05, .27, '#fff6e6'); [m.boule(.19 * math.sin(a), .3 + .19 * i, .19 * math.cos(a), .06, .045, .06, ('#7fb865', '#6fa858')[i % 2], seg=6, lat=4) for i, a in enumerate([.6 * k for k in range(8)])]
@meuble('autel', 'Autel')
def _(m): m.boite(0, .06, -.05, .36, .06, .3, PIERRE, tex='pierre-taille', rep=2); m.boite(0, .33, -.08, .28, .22, .2, '#fff6e6', tex='pierre-taille', rep=2); m.boite(0, .575, -.08, .34, .025, .25, MIEL); m.boite(0, .37, .125, .15, .18, .006, '#ffffff', tex='tapis-fleurs', rep=2); [(m.tube(s * .26, .64, -.1, .03, .09, CREME, seg=8), m.cone(s * .26, .715, -.1, .018, .05, '#ffb84e', seg=6, lum=1, anim='flamme')) for s in (-1, 1)]; m.coeur(0, .34, .135, .07, OR)

# ------------------------------------------------------------------------------------------------ les murs des intérieurs (source/interieurs.h) : origine au pied du mur
def fenetre(m, nuit):
    y, w, h = 1.36, .29, .33; V = '#53639c' if nuit else '#bfe8fb'; L = .3 if nuit else .7
    bois(m, 0, y, .015, w + .06, h + .06, .03, CREME); m.boite(0, y, .03, w, h, .025, V, lum=L)
    if nuit: m.boule(.12, y + .16, .056, .06, .06, .006, '#fff0b8', seg=12, lat=7, lum=.9); [m.boite(x, y + q, .057, .01, .01, .002, '#fff6d8', lum=.9, rot=(0, 0, 45)) for x, q in ((-.18, .2), (-.06, .08), (-.2, -.06), (.05, -.12), (.2, -.02))]
    else: [m.boule(x, y + q, .054, r, r * .5, .006, '#ffffff', seg=10, lat=5, lum=.8) for x, q, r in ((-.12, .13, .09), (-.05, .17, .07), (.15, .02, .08))]; m.boule(-.05, y - .33, .05, .3, .13, .008, '#9ad884', seg=12, lat=6, lum=.6)
    m.boite(0, y, .06, .014, h, .01, CREME); m.boite(0, y, .06, w, .014, .01, CREME); bois(m, 0, y - h - .08, .07, w + .12, .025, .09, MIEL)
    m.tube(0, y + h + .13, .1, .018, 2 * w + .34, OR, seg=8, rot=(0, 0, 90)); [m.boule(s * (w + .18), y + h + .13, .1, .035, .035, .035, OR, seg=8, lat=5) for s in (-1, 1)]
    for s in (-1, 1):
        A = dict(anim='balance', axe='z', pivot=(s * (w + .04), y + h + .12, .1), angle=1.6 * s, vitesse=.5)
        for i in range(3): m.boite(s * (w - .06 + .07 * i), y + .12, .095 + .014 * (i % 2), .042, .33, .012, '#fff2e2', tex='rideau-pois', rep=2, lum=.22, **A); m.boite(s * (w + .02 + .045 * i), y - .32, .095 + .014 * (i % 2), .034, .14, .012, '#fff2e2', tex='rideau-pois', rep=2, lum=.22, **A)
        m.tube(s * (w + .05), y - .19, .1, .1, .035, CORAIL, seg=10, rz=.035, **A)
    m.boite(0, y + h + .06, .115, w + .1, .06, .012, '#fff2e2', tex='rideau-pois', rep=2, lum=.22)
    plante(m, .14, y - h - .055, .08, .06, CORAIL, ('#ff8fa8', '#ffd45e', '#ffffff'))
@meuble('fenetre', 'Fenêtre à rideaux (murs)', mur=True)
def _(m): fenetre(m, False)
@meuble('fenetre-nuit', 'Fenêtre à rideaux, la nuit (murs)', mur=True)
def _(m): fenetre(m, True)
@meuble('porte-interieur', 'Porte des intérieurs (murs)', mur=True)
def _(m):
    for s in (-1, 1): bois(m, s * .46, .73, -.08, .05, .77, .15, CREME)
    bois(m, 0, 1.46, -.08, .5, .05, .15, CREME); m.coeur(0, 1.6, .02, .07, CORAIL); A = dict(anim='ouvre', pivot=(-.41, .7, -.1), axe='y', angle=100, rayon=1.5)
    m.boite(0, .7, -.1, .405, .69, .025, '#d98a5a', tex='planches', rep=1.4, **A); [m.boite(0, y, -.07, .34, .03, .01, BOIS2, **A) for y in (.2, 1.02)]; m.tube(0, 1.18, -.075, .12, .03, VITRE, seg=14, rot=(90, 0, 0), lum=.6, **A); m.boule(.32, .68, -.05, .045, .045, .045, OR, seg=8, lat=5, **A)
@meuble('cadre-mur', 'Cadre (murs)', mur=True)
def _(m):
    for x, y, a, b, c, d in ((-.16, 1.42, .15, .18, '#a8dcf4', 0), (.2, 1.5, .12, .11, '#ffe2c4', 1), (.19, 1.2, .1, .1, '#d8ecc8', 2)):
        bois(m, x, y, .015, a + .03, b + .03, .02, MIEL); m.boite(x, y, .03, a, b, .01, c)
        if d == 0: m.boule(x, y - .12, .04, a * .95, .08, .006, '#8fd07a', seg=10, lat=5); m.boule(x + .05, y + .08, .04, .04, .04, .006, '#ffe07a', seg=8, lat=5); m.boule(x - .05, y - .02, .044, .045, .055, .006, ROSE, seg=8, lat=5)
        elif d == 1: m.coeur(x, y, .042, .055, '#ff8a9c')
        else: m.boule(x, y - .02, .042, .045, .04, .006, '#ffffff', seg=8, lat=5); m.boule(x + .03, y + .03, .044, .03, .03, .006, '#ffffff', seg=8, lat=5)
@meuble('etagere-mur', 'Étagère garnie (murs)', mur=True)
def _(m):
    for y in (1.18, 1.52): bois(m, 0, y, .09, .4, .018, .09, MIEL); [bois(m, s * .3, y - .05, .05, .015, .05, .045, BOIS) for s in (-1, 1)]
    livres(m, -.2, 1.2, .09, .16, .09, .06); plante(m, .1, 1.2, .1, .065, CIEL, ('#ff8fa8',)); m.tube(.28, 1.26, .1, .05, .12, CORAIL, seg=10); m.boule(.28, 1.33, .1, .045, .025, .045, CREME, seg=8, lat=4)
    plante(m, -.27, 1.54, .1, .06, CORAIL, None); livres(m, .14, 1.54, .09, .2, .08, .06); m.boule(-.1, 1.6, .1, .055, .06, .05, BEURRE, seg=10, lat=6); [m.boule(-.1 + s * .035, 1.66, .1, .02, .022, .018, BEURRE, seg=6, lat=4) for s in (-1, 1)]
@meuble('guirlande-mur', 'Guirlande (murs)', mur=True)
def _(m):
    C = (CORAIL, BEURRE, MENTHE, CIEL, ROSE, LILAS)
    for i in range(7):
        x = -.45 + .15 * i; y = 1.72 - .14 * (1 - (x / .45) ** 2); m.boule(x, y, .03, .012, .012, .012, FONCE, seg=5, lat=3); m.cone(x, y - .09, .03, .06, .15, C[i % 6], seg=4, rot=(180, 45, 0), rz=.06, anim='balance', axe='z', pivot=(x, y, .03), angle=5, vitesse=.6)
        if i < 6: x2 = x + .15; y2 = 1.72 - .14 * (1 - (x2 / .45) ** 2); m.boite((x + x2) / 2, (y + y2) / 2, .03, .078, .006, .006, FONCE, rot=(0, 0, math.degrees(math.atan2(y2 - y, .15))))
@meuble('banniere-mur', 'Bannière (murs)', mur=True)
def _(m):
    m.tube(0, 1.88, .06, .022, .62, OR, seg=8, rot=(0, 0, 90)); [m.boule(s * .32, 1.88, .06, .04, .04, .04, OR, seg=8, lat=5) for s in (-1, 1)]; A = dict(anim='balance', axe='x', pivot=(0, 1.88, .06), angle=2, vitesse=.4)
    m.boite(0, 1.48, .06, .24, .4, .01, '#e0604e', tex='tricot', rep=2, **A); [m.boite(s * .22, 1.48, .066, .02, .4, .01, OR, **A) for s in (-1, 1)]; [m.cone(s * .12, 1.03, .06, .12, .12, '#e0604e', seg=4, rot=(180, 0, 0), rz=.012, **A) for s in (-1, 1)]; m.tube(0, 1.52, .07, .13, .02, OR, seg=16, rot=(90, 0, 0), **A); m.tube(0, 1.52, .08, .09, .02, CREME, seg=16, rot=(90, 0, 0), **A)


def ecrire(noms):
    from modeles_ecrire import poser, ecrire_json, lire_json
    ch = os.path.join(RACINE, 'contenu', 'meubles3d.json'); j = lire_json(ch); n = 0
    for sorte, (nom, f, k) in MEUBLES.items():
        if noms and sorte not in noms: continue
        m = Modele(); f(m); n += 1; print('%-20s %3d formes' % (sorte, len(m.formes)))
        poser(j, 'meubles', 'sorte', {'sorte': sorte, 'nom': nom, 'seulJSON': True, **k, 'formes': m.formes})
    ecrire_json(ch, j); print(n, 'meuble(s) écrit(s)')


if __name__ == '__main__':
    ecrire(sys.argv[1:])
