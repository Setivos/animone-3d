#!/usr/bin/env python3
"""Les événements en ligne (idée 5 choisie par steve, 2026-12-23 ; style cosy et chibi) : ce qu'on cherche sur les cartes, les meubles de l'échoppe, les objets.

  python3 tools/evenements3d.py      écrit les modèles (contenu/decors3d.json, contenu/meubles3d.json) et les objets (contenu/objets.json)

Les réglages (dates, cartes, cadeaux, échoppe, amis) sont à part, dans contenu/evenements3d.json (atelier → Événements en ligne) ; les tenues dans
tools/personnages3d_evenements.py. Ensuite : node tools/icones_objets.js (les icônes des objets). Tout reste modifiable dans l'admin → Modèles 3D."""
import json, math, os
from batiments3d import Modele, CREME, BOIS, FONCE, LUEUR
from modeles_ecrire import RACINE, lire_json, ecrire_json, poser
from jeux3d import etoile
ROSE, CORAIL, JAUNE, MENTHE, CIEL, LILAS, OR, ENCRE = '#ff9fb8', '#f47a62', '#ffd45e', '#8fd0a8', '#8fc8ee', '#b89ae0', '#f2b63a', '#4a3530'
ORANGE, ROUGE, SAPIN = '#f58a3a', '#e0525a', '#5da06a'
DEC, MEU = {}, {}
def decor(nom, titre, **k):
    def d(f): DEC[nom] = (titre, f, k); return f
    return d
def meuble(sorte, nom, desc, **k):
    def d(f): MEU[sorte] = (nom, desc, f, k); return f
    return d


# ------------------------------------------------------------------------------------------------ des morceaux
def frimousse(m, y, z, e=1.0, col=ENCRE):
    """deux yeux ronds, leur reflet, deux joues roses"""
    for s in (-1, 1):
        m.boule(s * .062 * e, y, z, .021 * e, .028 * e, .012 * e, col, seg=7, lat=5); m.boule(s * .056 * e, y + .012 * e, z + .01 * e, .007 * e, .009 * e, .005 * e, '#ffffff', seg=5, lat=3)
        m.boule(s * .108 * e, y - .035 * e, z - .018 * e, .022 * e, .014 * e, .01 * e, '#ff9f9f', seg=6, lat=4)
def oeuf(m, x, y, z, r, col, bande, pois=CREME, lum=0):
    """un œuf peint : ventre rond, pointe douce, une ceinture et des pois"""
    m.boule(x, y + r * 1.1, z, r, r * 1.12, r, col, seg=12, lat=8, lum=lum); m.boule(x, y + r * 1.55, z, r * .74, r * .95, r * .74, col, seg=10, lat=7, lum=lum)
    m.tube(x, y + r * 1.0, z, r * 1.02, r * .34, bande, seg=14, bas=.985, haut=1)
    for i in range(6):
        a = math.radians(i * 60 + 15); m.boule(x + math.sin(a) * r * 1.0, y + r * 1.0, z + math.cos(a) * r * 1.0, r * .12, r * .12, r * .12, pois, seg=6, lat=4)
        a += .5; m.boule(x + math.sin(a) * r * .8, y + r * 1.72, z + math.cos(a) * r * .8, r * .1, r * .1, r * .1, bande, seg=5, lat=4)
def nid(m, r, col='#d9b46a'):
    m.tube(0, .035, 0, r, .07, col, seg=10, bas=.86, tex='osier', rep=2)
    for i in range(5): a = math.radians(i * 72 + 20); m.boite(math.sin(a) * r, .05, math.cos(a) * r, .05, .012, .012, '#c79a4e', rot=(0, i * 72, 25))
def citrouille(m, x, y, z, r, col=ORANGE, lum=0, tige=SAPIN):
    m.boule(x, y + r * .78, z, r * .8, r * .78, r * .8, col, seg=10, lat=7, lum=lum)
    for i in range(6): a = math.radians(i * 60 + 30); m.boule(x + math.sin(a) * r * .46, y + r * .76, z + math.cos(a) * r * .46, r * .56, r * .76, r * .56, col, seg=8, lat=6, lum=lum)
    m.tube(x, y + r * 1.6, z, r * .14, r * .4, tige, seg=6, bas=1.4, haut=.8, rot=(0, 0, 12)); m.boule(x + r * .3, y + r * 1.5, z, r * .28, r * .07, r * .17, tige, seg=6, lat=4, rot=(0, 0, -15))
def sourire_citrouille(m, y, z, e=1.0):
    for s in (-1, 1): m.cone(s * .075 * e, y, z, .036 * e, .062 * e, LUEUR, seg=3, rz=.022 * e, lum=.8)
    for x, d in ((-.07, .012), (-.035, -.004), (0, -.01), (.035, -.004), (.07, .012)): m.boule(x * e, y - .085 * e + d * e, z, .022 * e, .018 * e, .016 * e, LUEUR, seg=5, lat=4, lum=.8)
def paquet(m, x, y, z, w, col, ruban, h=None):
    h = h or w * .9; m.boite(x, y + h, z, w, h, w, col); m.boite(x, y + h * 1.86, z, w * 1.1, h * .2, w * 1.1, col)
    m.boite(x, y + h * 1.04, z, w * .2, h * 1.05, w * 1.03, ruban); m.boite(x, y + h * 1.04, z, w * 1.03, h * 1.05, w * .2, ruban)
    for s in (-1, 1): m.boule(x + s * w * .42, y + h * 2.3, z, w * .42, w * .22, w * .2, ruban, seg=8, lat=5, rot=(0, 0, s * 28))
    m.boule(x, y + h * 2.18, z, w * .17, w * .17, w * .17, ruban, seg=6, lat=5)
def coeur(m, x, y, z, r, col, ep=.45, lum=0, **k):
    """un cœur bien dodu : deux boules penchées et la pointe"""
    for s in (-1, 1): m.boule(x + s * r * .4, y + r * .28, z, r * .56, r * .78, r * ep, col, seg=10, lat=7, rot=(0, 0, -s * 38), lum=lum, **k)


# ------------------------------------------------------------------------------------------------ ce qu'on cherche
for _n, _c, _b in (('rose', ROSE, JAUNE), ('ciel', CIEL, CORAIL), ('menthe', MENTHE, LILAS)):
    def _f(m, c=_c, b=_b): nid(m, .17); oeuf(m, 0, .03, 0, .13, c, b)
    decor('chasse-oeuf-' + _n, 'Chasse : œuf ' + _n, traversable=True)(_f)
@decor('chasse-oeuf-or', 'Chasse : l\'œuf doré', traversable=True)
def _(m): nid(m, .2, '#f3d58a'); oeuf(m, 0, .03, 0, .155, OR, CREME, '#fff3c0', lum=.25); etoile(m, 0, .2, .165, .06, '#fff3c0', .02, lum=.4)
@decor('chasse-citrouille', 'Chasse : petite citrouille', traversable=True)
def _(m): citrouille(m, 0, 0, 0, .18); frimousse(m, .17, .185, 1.05)
@decor('chasse-citrouille-verte', 'Chasse : citrouille vert tendre', traversable=True)
def _(m): citrouille(m, 0, 0, 0, .17, '#a9cf7a'); frimousse(m, .16, .176, 1)
@decor('chasse-fantome', 'Chasse : fantôme timide', traversable=True)
def _(m):
    m.boule(0, .26, 0, .15, .17, .14, '#fbf6ff', seg=12, lat=8); m.tube(0, .15, 0, .15, .2, '#fbf6ff', seg=12, bas=1.12)
    for i in range(6): a = math.radians(i * 60); m.boule(math.sin(a) * .13, .06, math.cos(a) * .13, .05, .05, .05, '#efe6fa', seg=6, lat=4)
    for s in (-1, 1): m.boule(s * .15, .2, .04, .04, .06, .04, '#fbf6ff', seg=6, lat=5, rot=(0, 0, s * 35))
    frimousse(m, .28, .135, 1.05); m.boule(0, .225, .14, .014, .018, .008, ENCRE, seg=6, lat=4)
@decor('chasse-citrouille-or', 'Chasse : la citrouille dorée', traversable=True)
def _(m): citrouille(m, 0, 0, 0, .22, OR, lum=.25); frimousse(m, .21, .226, 1.25)
for _n, _c, _b in (('rouge', ROUGE, CREME), ('sapin', SAPIN, JAUNE), ('ciel', CIEL, '#ffffff')):
    def _f(m, c=_c, b=_b): paquet(m, 0, 0, 0, .13, c, b); m.boule(.2, .035, .08, .05, .035, .05, '#ffffff', seg=6, lat=4)
    decor('chasse-paquet-' + _n, 'Chasse : petit paquet ' + _n, traversable=True)(_f)
@decor('chasse-paquet-or', 'Chasse : le paquet doré', traversable=True)
def _(m): paquet(m, 0, 0, 0, .155, OR, ROUGE); etoile(m, 0, .16, .175, .07, '#fff3c0', .02, lum=.4)
for _n, _c in (('jaune', '#ffe07a'), ('rose', '#ffb3cf'), ('bleue', '#a8d8ff')):
    def _f(m, c=_c):
        etoile(m, 0, .22, 0, .19, c, .1, lum=.45); frimousse(m, .23, .055, .85)
        for i in range(3): m.boule(-.1 - i * .07, .07 - i * .018, -.03, .035 - i * .008, .035 - i * .008, .035 - i * .008, '#fff6d8', seg=6, lat=4, lum=.4)
    decor('chasse-etoile-' + _n, 'Chasse : étoile tombée ' + _n, traversable=True)(_f)
@decor('chasse-etoile-or', 'Chasse : l\'étoile des vœux', traversable=True)
def _(m):
    etoile(m, 0, .27, 0, .24, OR, .12, lum=.6); frimousse(m, .28, .066, 1.05)
    for i in range(4): a = math.radians(45 + i * 90); etoile(m, math.cos(a) * .3, .27 + math.sin(a) * .22, 0, .045, '#fff3c0', .025, lum=.6)
for _n, _c in (('rose', '#ff8fb0'), ('rouge', '#ee5d6c'), ('lilas', '#c79ae8')):
    def _f(m, c=_c):
        coeur(m, 0, .17, 0, .2, c); frimousse(m, .22, .095, .85); m.boule(-.1, .3, .07, .028, .018, .015, '#ffffff', seg=6, lat=4, rot=(0, 0, 35))
    decor('chasse-coeur-' + _n, 'Chasse : cœur ' + _n, traversable=True)(_f)
@decor('chasse-coeur-or', 'Chasse : le cœur doré', traversable=True)
def _(m):
    coeur(m, 0, .24, 0, .24, OR, lum=.3); frimousse(m, .3, .115, 1)
    for s in (-1, 1):
        for i in range(3): m.boule(s * (.27 + i * .035), .34 + i * .035, -.02, .085 - i * .016, .032, .03, '#fffaf0', seg=7, lat=4, rot=(0, 0, s * (12 + i * 18)))
# ------------------------------------------------------------------------------------------------ ce qu'on cache pour les autres, l'étal de la fête
@decor('chasse-surprise', 'Chasse : la surprise d\'un ami', traversable=True)
def _(m):
    m.tube(0, .1, 0, .16, .2, '#e8b878', seg=12, bas=.82, tex='osier', rep=2); m.tube(0, .205, 0, .172, .04, '#d79a5a', seg=12)
    for i in range(5): a = math.radians(i * 72); m.boule(math.sin(a) * .08, .24, math.cos(a) * .08, .06, .06, .06, (ROSE, JAUNE, MENTHE, CIEL, LILAS)[i], seg=8, lat=6)
    for i in range(9): a = math.radians(i * 22.5); m.boite(math.cos(a) * .15, .22 + math.sin(a) * .22, 0, .034, .016, .02, '#d79a5a', rot=(0, 0, math.degrees(a) + 90))
    coeur(m, 0, .1, .15, .055, CORAIL)
@decor('etal-fete', 'Étal des événements', traversable=False)
def _(m):
    m.boite(0, .36, 0, .8, .36, .34, '#f2d3a4', tex='planches', rep=1); m.boite(0, .75, .03, .9, .045, .44, CREME, tex='bois-doux', rep=1)
    for i in range(7): m.cone(-.72 + i * .24, .62, .46, .1, .2, (CORAIL, JAUNE, MENTHE, CIEL, LILAS)[i % 5], seg=4, rz=.014, rot=(180, 0, 0))
    for s in (-1, 1): m.tube(s * .8, 1.15, -.28, .045, 1.5, BOIS, seg=7, tex='bois-doux', rep=1); m.tube(s * .8, 1.05, .36, .04, .6, BOIS, seg=7, tex='bois-doux', rep=1)
    for i in range(6): m.boite(-.8 + i * .32, 1.72, .06, .162, .035, .56, CORAIL if i % 2 else CREME, rot=(24, 0, 0)); m.tube(-.8 + i * .32, 1.5, .58, .162, .07, CORAIL if i % 2 else CREME, seg=10, rot=(90, 0, 0))
    etoile(m, 0, 1.98, .1, .2, OR, .07, lum=.4); paquet(m, -.52, .79, .06, .12, CIEL, CREME); oeuf(m, .1, .78, .1, .09, ROSE, JAUNE); citrouille(m, .5, .79, .08, .13)


# ------------------------------------------------------------------------------------------------ les meubles de l'échoppe
@meuble('panier-geant', 'Panier de Pâques géant', 'Un grand panier rempli d\'œufs peints, avec un lapin en chocolat qui dépasse.')
def _(m):
    m.tube(0, .24, 0, .42, .48, '#e8b878', seg=16, bas=.8, tex='osier', rep=2); m.tube(0, .49, 0, .45, .07, '#d79a5a', seg=16)
    for i, c in enumerate((ROSE, CIEL, MENTHE, LILAS, JAUNE, CORAIL)): a = math.radians(i * 60); oeuf(m, math.sin(a) * .24, .42, math.cos(a) * .24, .12, c, CREME)
    for i in range(13): a = math.radians(i * 15); m.boite(math.cos(a) * .42, .5 + math.sin(a) * .62, 0, .06, .025, .035, '#d79a5a', rot=(0, 0, math.degrees(a) + 90))
    m.boule(0, .68, 0, .14, .15, .13, '#a8714a', seg=10, lat=7); [m.boule(s * .07, .92, 0, .04, .13, .03, '#a8714a', seg=7, lat=6, rot=(0, 0, -s * 8)) for s in (-1, 1)]; frimousse(m, .7, .125, 1)
    coeur(m, 0, .27, .4, .1, CORAIL)
@meuble('lampe-oeuf', 'Veilleuse œuf', 'Un œuf fêlé d\'où sort une douce lumière. Elle s\'allume le soir.')
def _(m):
    nid(m, .24); m.boule(0, .25, 0, .19, .2, .19, ROSE, seg=14, lat=8); m.tube(0, .33, 0, .195, .06, JAUNE, seg=14)
    for i in range(8): a = math.radians(i * 45); m.cone(math.sin(a) * .17, .41, math.cos(a) * .17, .065, .11, ROSE, seg=4)
    m.boule(0, .42, 0, .15, .16, .15, '#fff0b8', seg=12, lat=8, lum=.9); frimousse(m, .45, .145, 1)
@meuble('fauteuil-citrouille', 'Fauteuil citrouille', 'Un gros fauteuil dodu en forme de citrouille. On s\'y enfonce avec un bol de bonbons.')
def _(m):
    for s in (-1, 0, 1): m.boule(s * .21, .23, .2, .17, .22, .16, ORANGE, seg=9, lat=6); m.boule(s * .2, .3, -.2, .19, .3, .19, ORANGE, seg=9, lat=6)
    for s in (-1, 1): m.boule(s * .4, .34, .02, .13, .3, .27, ORANGE, seg=9, lat=7)
    for s in (-1, 0, 1): m.boule(s * .2, .62, -.27, .17, .36, .15, ORANGE, seg=9, lat=7)
    m.boule(0, .42, .1, .31, .11, .27, '#ffd9a0', seg=12, lat=7); m.tube(0, .99, -.27, .05, .16, SAPIN, seg=7, bas=1.4, rot=(0, 0, 14)); m.boule(.11, .96, -.27, .11, .03, .07, SAPIN, seg=7, lat=4, rot=(0, 0, -18))
    sourire_citrouille(m, .76, -.115, 1.4)
@meuble('lanterne-fantome', 'Lanterne fantôme', 'Un petit fantôme lumineux qui se balance au bout de sa branche. Il n\'effraie personne.')
def _(m):
    m.tube(0, .05, 0, .22, .1, '#7a6a90', seg=12, bas=1.1); m.tube(-.02, .55, 0, .035, 1.0, BOIS, seg=7, tex='bois-doux', rep=1); m.tube(.14, 1.04, 0, .028, .36, BOIS, seg=6, rot=(0, 0, 80))
    k = dict(anim='balance', axe='z', pivot=(.3, 1.06, 0), angle=9, vitesse=.7); m.tube(.3, .98, 0, .008, .18, FONCE, seg=4, **k)
    m.boule(.3, .76, 0, .15, .17, .14, '#fff3d0', seg=12, lat=8, lum=.9, **k); m.tube(.3, .66, 0, .15, .16, '#fff3d0', seg=12, bas=1.12, lum=.9, **k)
    for s in (-1, 1): m.boule(.3 + s * .055, .78, .135, .02, .028, .01, ENCRE, seg=7, lat=5, **k); m.boule(.3 + s * .1, .74, .12, .022, .014, .01, '#ffa0a0', seg=6, lat=4, **k)
    citrouille(m, -.14, .1, .1, .1)
@meuble('maison-epices', 'Maison en pain d\'épices', 'Des murs croustillants, un toit de sucre glace et une lumière au chaud derrière la fenêtre.')
def _(m):
    m.boite(0, .03, 0, .5, .03, .42, '#ffffff'); m.boite(0, .27, 0, .3, .22, .24, '#c8854e', tex='crepi', rep=1); m.prisme(0, .6, 0, .3, .13, .24, '#c8854e')
    for s in (-1, 1):
        m.boite(s * .19, .61, 0, .245, .03, .3, '#ffffff', rot=(0, 0, -s * 41))
        for i in range(4): m.boule(s * .36, .455, -.24 + i * .16, .04, .04, .04, (ROUGE, MENTHE)[i % 2], seg=7, lat=5)
        m.tube(s * .28, .26, .25, .028, .42, '#ffffff', seg=7); [m.tube(s * .28, .1 + j * .1, .25, .03, .035, ROUGE, seg=7) for j in range(4)]
        m.boule(s * .15, .33, .24, .05, .055, .02, LUEUR, seg=10, lat=6, lum=.8); m.cone(s * .4, .2, .3, .1, .3, SAPIN, seg=8); m.cone(s * .4, .33, .3, .07, .2, '#eaf6ee', seg=8)
    m.boite(0, .16, .245, .06, .11, .015, '#8a5232'); m.tube(0, .27, .245, .06, .03, '#8a5232', seg=12, rot=(90, 0, 0)); m.boule(.03, .16, .265, .012, .012, .008, OR, seg=6, lat=4)
    m.boite(.14, .76, -.08, .05, .1, .05, '#c8854e'); m.boule(.14, .87, -.08, .07, .035, .07, '#ffffff', seg=8, lat=4); coeur(m, 0, .57, .245, .06, ROUGE, .25)
@meuble('sapin-peluche', 'Sapin en peluche', 'Un petit sapin tout doux, avec ses paquets et son étoile qui brille le soir.')
def _(m):
    m.tube(0, .1, 0, .15, .2, '#c98a5a', seg=10, bas=.85, tex='osier', rep=2)
    for i, (r, h, y) in enumerate(((.4, .42, .38), (.32, .38, .64), (.22, .34, .9))): m.cone(0, y, 0, r, h, ('#6db27a', '#79bd85', '#86c890')[i], seg=14); m.tube(0, y - h / 2 + .015, 0, r * 1.02, .035, '#ffffff', seg=14)
    for i in range(10): a = math.radians(i * 137); y = .32 + i * .062; r = .33 - i * .024; m.boule(math.sin(a) * r, y, math.cos(a) * r, .042, .042, .042, (ROUGE, JAUNE, CIEL, ROSE)[i % 4], seg=7, lat=5, lum=.6 if i % 3 == 0 else 0)
    etoile(m, 0, 1.14, 0, .12, OR, .06, lum=.7); frimousse(m, .62, .27, 1.3); paquet(m, .34, 0, .22, .1, ROUGE, CREME); paquet(m, -.34, 0, .24, .085, CIEL, JAUNE)
@meuble('lampe-etoile', 'Lampe étoile filante', 'Une étoile tombée du ciel le soir du Nouvel An. Elle éclaire encore.')
def _(m):
    m.tube(0, .04, 0, .22, .08, LILAS, seg=14, bas=1.08)
    for i in range(7): m.boule(-.02 + math.sin(i * .5) * .1, .12 + i * .1, 0, .075 - i * .005, .07, .075 - i * .005, ('#fff6d8', '#ffe9b0')[i % 2], seg=8, lat=6, lum=.5)
    etoile(m, .02, .98, 0, .3, '#ffe07a', .14, lum=.9); frimousse(m, 1.0, .08, 1.35)
@meuble('horloge-minuit', 'Horloge de minuit', 'Elle marque l\'heure pour de vrai, avec des confettis tout autour du cadran.')
def _(m):
    m.boite(0, .06, 0, .3, .06, .2, '#6a5a9a', tex='bois-doux', rep=1); m.boite(0, .6, 0, .22, .5, .15, '#8674b8', tex='bois-doux', rep=1); m.tube(0, 1.22, 0, .34, .2, '#8674b8', seg=18, rot=(90, 0, 0)); m.tube(0, 1.22, .1, .29, .03, OR, seg=18, rot=(90, 0, 0)); m.tube(0, 1.22, .115, .26, .02, CREME, seg=18, rot=(90, 0, 0))
    for i in range(12): a = math.radians(i * 30); m.boule(math.sin(a) * .215, 1.22 + math.cos(a) * .215, .13, .018, .018, .008, (CORAIL, CIEL, MENTHE, OR)[i % 4], seg=5, lat=4)
    m.boite(0, 1.29, .135, .014, .075, .006, ENCRE, anim='heures', pivot=(0, 1.22, .135), axe='z'); m.boite(0, 1.31, .142, .009, .1, .005, CORAIL, anim='minutes', pivot=(0, 1.22, .142), axe='z'); m.boule(0, 1.22, .145, .022, .022, .01, OR, seg=8, lat=5)
    for s in (-1, 1): etoile(m, s * .24, 1.52, 0, .08, OR, .05, lum=.4)
    m.boite(0, .6, .152, .14, .34, .01, '#3e3560'); k = dict(anim='balance', axe='z', pivot=(0, .95, .165), angle=11, vitesse=1); m.tube(0, .72, .168, .01, .42, OR, seg=5, **k); m.boule(0, .48, .172, .075, .075, .018, OR, seg=12, lat=6, **k)
@meuble('fauteuil-coeur', 'Fauteuil cœur', 'Un fauteuil tout rond en forme de cœur, assez large pour deux petits Animones.')
def _(m):
    for s in (-1, 1): m.boule(s * .2, .66, -.2, .27, .36, .13, '#ff8fb0', seg=12, lat=8, rot=(0, 0, -s * 26)); m.boule(s * .38, .36, .06, .11, .13, .27, '#ff7ba2', seg=9, lat=7); m.tube(s * .28, .06, .2, .05, .12, BOIS, seg=7); m.tube(s * .28, .06, -.16, .05, .12, BOIS, seg=7)
    m.boule(0, .26, .04, .4, .17, .34, '#ff7ba2', seg=14, lat=7); m.boule(0, .37, .08, .29, .08, .25, '#ffd3e0', seg=12, lat=6); coeur(m, 0, .62, -.075, .12, '#ffffff', .22)
@meuble('boite-chocolats', 'Boîte de chocolats', 'Une boîte en forme de cœur, à poser sur une table et à partager.', petit=True)
def _(m):
    for s in (-1, 1): m.tube(s * .1, .04, -.03, .15, .08, ROUGE, seg=14); m.tube(s * .1, .083, -.03, .135, .012, '#fff0e4', seg=14)
    m.boite(0, .04, .07, .15, .039, .15, ROUGE, rot=(0, 45, 0)); m.boite(0, .083, .07, .136, .006, .136, '#fff0e4', rot=(0, 45, 0))
    for i, (x, z) in enumerate(((-.12, -.06), (0, -.03), (.12, -.06), (-.06, .06), (.06, .06), (0, .16))): m.boule(x, .105, z, .042, .03, .042, ('#7a4a30', '#a8714a', '#f3dcc0')[i % 3], seg=8, lat=5); m.boule(x, .134, z, .014, .01, .014, (ROSE, CREME, CORAIL)[i % 3], seg=5, lat=4)


# ce qu'on ramasse (la monnaie de chaque événement) : id, nom, description
MONNAIES = [('oeuf-peint', 'Œuf peint', 'Trouvé pendant la chasse aux œufs de Pâques. À échanger à l\'étal des événements, ou à offrir à un ami dans un panier.'),
            ('bonbon-citrouille', 'Bonbon citrouille', 'Récolté pendant la nuit des citrouilles. À échanger à l\'étal des événements, ou à offrir à un ami dans un panier.'),
            ('petit-paquet', 'Petit paquet', 'Trouvé pendant la tournée des paquets de Noël. À échanger à l\'étal des événements, ou à offrir à un ami dans un panier.'),
            ('eclat-etoile', 'Éclat d\'étoile', 'Tombé du ciel au Nouvel An. À échanger à l\'étal des événements, ou à offrir à un ami dans un panier.'),
            ('coeur-sucre', 'Cœur en sucre', 'Ramassé pendant la semaine des cœurs. À échanger à l\'étal des événements, ou à offrir à un ami dans un panier.')]


def principal():
    c = os.path.join(RACINE, 'contenu'); d3, m3 = (lire_json(os.path.join(c, f)) for f in ('decors3d.json', 'meubles3d.json')); t = 0
    for nom, (titre, f, k) in DEC.items():
        m = Modele(); f(m); t += len(m.formes); poser(d3, 'decors', 'nom', {'nom': nom, 'titre': titre, 'seulJSON': True, **k, 'formes': m.formes})
    for s, (nom, desc, f, k) in MEU.items():
        m = Modele(); f(m); t += len(m.formes); poser(m3, 'meubles', 'sorte', {'sorte': s, 'nom': nom, 'seulJSON': True, **k, 'formes': m.formes})
    ecrire_json(os.path.join(c, 'decors3d.json'), d3); ecrire_json(os.path.join(c, 'meubles3d.json'), m3)
    ob = os.path.join(c, 'objets.json'); o = lire_json(ob); la = {x['id'] for x in o['objets']}
    for x in [{'id': i, 'nom': n, 'type': 'cle', 'prix': 0, 'description': d, 'seul3d': True} for i, n, d in MONNAIES] \
            + [{'id': 'meuble-' + s, 'nom': nom, 'type': 'meuble', 'prix': 0, 'description': desc, 'seul3d': True} for s, (nom, desc, _, _) in MEU.items()]:
        if x['id'] not in la: o['objets'].append(x)
    with open(ob, 'w', encoding='utf-8') as f: f.write(json.dumps(o, ensure_ascii=False, indent=1))
    print('%d décors, %d meubles, %d formes' % (len(DEC), len(MEU), t))


if __name__ == '__main__': principal()
