#!/usr/bin/env python3
"""La Place des Jeux (idées 1 à 6 choisies par steve, 2026-12-23 ; style cosy et chibi) : ses modèles 3D, sa carte, ses objets.

  python3 tools/jeux3d.py            écrit les modèles (contenu/decors3d.json, contenu/meubles3d.json), les objets et la carte si elle manque
  python3 tools/jeux3d.py --carte    refait aussi la carte contenu/cartes/place-des-jeux.json (les changements faits dans l'éditeur sont perdus)

Les réglages des jeux (circuit, recettes, poissons, cachettes, musiques, tickets, échoppe) sont à part, dans contenu/jeux3d.json
(atelier → Place des Jeux). Tout reste modifiable : les modèles dans l'admin → Modèles 3D, la carte dans l'atelier → Cartes."""
import json, math, os, sys
from batiments3d import Modele, CREME, BOIS, BOIS2, FONCE, PIERRE, LUEUR
from modeles_ecrire import RACINE, lire_json, ecrire_json, poser
ROSE, CORAIL, JAUNE, MENTHE, CIEL, LILAS, OR = '#ff9fb8', '#f47a62', '#ffd45e', '#8fd0a8', '#8fc8ee', '#b89ae0', '#f2b63a'
FANIONS = (CORAIL, JAUNE, MENTHE, CIEL, LILAS)
DEC, MEU = {}, {}
def decor(nom, titre, **k):
    def d(f): DEC[nom] = (titre, f, k); return f
    return d
def meuble(sorte, nom, prix, desc, **k):
    def d(f): MEU[sorte] = (nom, prix, desc, f, k); return f
    return d


# ------------------------------------------------------------------------------------------------ des morceaux
def fanions(m, x0, x1, y, z, creux=.22, n=9, r=.11):
    """une guirlande de fanions entre deux poteaux"""
    P = [(x0 + (x1 - x0) * i / n, y - creux * (1 - (2 * i / n - 1) ** 2)) for i in range(n + 1)]
    for i in range(n):
        (a, b), (c, d) = P[i], P[i + 1]
        m.tube((a + c) / 2, (b + d) / 2, z, .012, math.hypot(c - a, d - b), FONCE, seg=4, rot=(0, 0, 90 + math.degrees(math.atan2(d - b, c - a))))
        m.cone((a + c) / 2, (b + d) / 2 - r * .9, z, r * .62, r * 1.7, FANIONS[i % 5], seg=4, rz=.012, rot=(180, 0, 0))
def etoile(m, x, y, z, r, col=OR, ep=.05, lum=0):
    """une étoile bien ronde, à cinq branches"""
    m.tube(x, y, z, r * .62, ep, col, seg=10, rot=(90, 0, 0), lum=lum)
    for i in range(5):
        a = math.radians(90 + i * 72); m.boule(x + math.cos(a) * r * .62, y + math.sin(a) * r * .62, z, r * .42, r * .25, ep * .55, col, seg=8, lat=5, rot=(0, 0, math.degrees(a)), lum=lum)
def ticket(m, x, y, z, w, col=JAUNE, a=0):
    """un ticket cranté, avec son étoile"""
    with m.lieu(x, y, z):
        m.boite(0, 0, 0, w, w * .52, .02, col, rot=(0, 0, a)); m.boite(0, 0, .018, w * .8, w * .38, .008, CREME, rot=(0, 0, a))
        for s in (-1, 1): m.boule(s * w * math.cos(math.radians(a)), s * w * math.sin(math.radians(a)), .01, w * .16, w * .16, .03, col, seg=8, lat=4)
        etoile(m, 0, 0, .035, w * .3, CORAIL, .02)
def ballon(m, x, y, z, col, h=1.0):
    m.tube(x, y - h / 2, z, .008, h, CREME, seg=4); m.boule(x, y + .16, z, .17, .2, .17, col, seg=10, lat=7, anim='balance', axe='z', pivot=(x, y - h, z), angle=5, vitesse=.8)
    m.boule(x - .06, y + .25, z + .12, .035, .045, .02, '#ffffff', seg=6, lat=4, anim='balance', axe='z', pivot=(x, y - h, z), angle=5, vitesse=.8)
def poteau(m, x, z, h, col=CREME, r=.06, boule=CORAIL):
    m.tube(x, h / 2, z, r, h, col, seg=8, bas=1.25, haut=.95, tex='bois-doux', rep=1); m.tube(x, .06, z, r * 2, .12, PIERRE, seg=8); m.boule(x, h + .05, z, r * 1.7, r * 1.7, r * 1.7, boule, seg=8, lat=6)
    for i in range(3): m.tube(x, h * (.25 + i * .22), z, r * 1.12, .05, FANIONS[i], seg=8)


# ------------------------------------------------------------------------------------------------ la place
@decor('arche-fete', 'Arche de la Place des Jeux', traversable=True)
def _(m):
    for s in (-1, 1):
        poteau(m, s * 1.25, 0, 2.3); m.buisson(s * 1.25, .32, .17); ballon(m, s * 1.52, 2.1, .1, ROSE if s < 0 else CIEL, 1.5); m.lanterne(s * 1.02, 1.7, 0)
    for i in range(9):
        a = math.radians(20 + i * 17.5); m.boite(math.cos(a) * 1.32, 2.0 + math.sin(a) * .66, 0, .2, .13, .07, CREME if i % 2 else CORAIL, rot=(0, 0, math.degrees(a) + 90), tex='planches', rep=1)
    m.tube(0, 2.68, .1, .33, .08, CREME, seg=16, rot=(90, 0, 0)); etoile(m, 0, 2.68, .16, .27, OR, .07, lum=.3)
    fanions(m, -1.2, 1.2, 2.12, .02, .24, 9)
@decor('arche-depart', 'Arche de départ de la course', traversable=True)
def _(m):
    for s in (-1, 1): poteau(m, s * 2.35, 0, 2.5, r=.075); m.boule(s * 2.35, .17, .3, .2, .17, .2, '#e8c06a', tex='chaume', rep=1); m.boule(s * 2.35, .17, -.3, .2, .17, .2, '#e8c06a', tex='chaume', rep=1)
    m.boite(0, 2.42, 0, 2.3, .2, .05, CREME, tex='planches', rep=1)
    for i in range(22):
        for k in range(2):
            if (i + k) % 2: m.boite(-2.2 + i * .2095, 2.33 + k * .18, .055, .1, .085, .01, FONCE); m.boite(-2.2 + i * .2095, 2.33 + k * .18, -.055, .1, .085, .01, FONCE)
    for z in (.1, -.1): etoile(m, 0, 2.72, z, .3, OR, .06, lum=.25)
    fanions(m, -2.3, 2.3, 2.2, .02, .16, 15, .1)
@decor('mat-fanions', 'Mât à fanions')
def _(m):
    poteau(m, 0, 0, 2.6, boule=OR)
    for a in range(0, 360, 90):
        with m.lieu(a=a):
            for i in range(5): m.cone(.16 + i * .19, 2.42 - i * .3, 0, .07, .18, FANIONS[(i + a // 90) % 5], seg=4, rz=.012, rot=(180, 0, 0))
            m.tube(.52, 1.86, 0, .01, 1.42, FONCE, seg=4, rot=(0, 0, 32))
@decor('lampion-fete', 'Lampion de la fête')
def _(m):
    m.tube(0, .75, 0, .035, 1.5, BOIS2, seg=7, bas=1.4); m.tube(0, .05, 0, .13, .1, PIERRE, seg=9); m.boite(.14, 1.48, 0, .17, .02, .02, BOIS2)
    A = dict(anim='balance', axe='z', pivot=(.28, 1.48, 0), angle=6, vitesse=.7)
    m.tube(.28, 1.4, 0, .008, .14, FONCE, seg=4, **A); m.boule(.28, 1.2, 0, .16, .15, .16, '#ffcf7a', seg=12, lat=8, lum=.7, **A)
    for y in (1.33, 1.07): m.tube(.28, y, 0, .07, .03, CORAIL, seg=10, **A)
    m.cone(.28, .99, 0, .035, .1, CORAIL, seg=6, rot=(180, 0, 0), **A)
@decor('fanion-course', 'Petit fanion de la course', traversable=True)
def _(m):
    m.tube(0, .3, 0, .018, .6, CREME, seg=5); m.boule(0, .61, 0, .03, .03, .03, OR, seg=6, lat=4); m.cone(.13, .5, 0, .085, .24, CORAIL, seg=4, rz=.012, rot=(0, 0, -90), anim='balance', axe='y', pivot=(0, 0, 0), angle=18, vitesse=1.4)
@decor('botte-paille', 'Botte de paille')
def _(m):
    m.tube(0, .24, 0, .25, .62, '#e8c06a', seg=14, rot=(0, 0, 90), tex='chaume', rep=1.4)
    for s in (-1, 1): m.tube(s * .17, .24, 0, .258, .05, CORAIL, seg=14, rot=(0, 0, 90)); m.tube(s * .312, .24, 0, .16, .012, '#f4d58a', seg=12, rot=(0, 0, 90))
@decor('rideau-scene', 'Rideau de scène')
def _(m):
    m.boite(0, 1.2, -.3, .5, 1.2, .03, '#8a4a78')
    for i in range(6): m.tube(-.42 + i * .168, 1.22, -.24, .095, 2.4, '#e06a88' if i % 2 else '#ee829c', seg=8, rz=.07, tex='tissu', rep=1.5)
    m.boite(0, 2.42, -.24, .52, .09, .12, OR); m.tube(0, .05, -.24, .5, .06, OR, seg=8, rz=.1)
    for i in range(4): m.boule(-.375 + i * .25, 2.29, -.14, .13, .09, .035, '#ffe0a0', seg=8, lat=5)
@decor('etoile-scene', 'Rideau de scène avec son étoile')
def _(m):
    DEC['rideau-scene'][1](m); etoile(m, 0, 2.75, -.16, .4, OR, .08, lum=.55); m.tube(0, 2.75, -.22, .47, .05, CREME, seg=18, rot=(90, 0, 0))
@decor('haut-parleur', 'Haut-parleur')
def _(m):
    m.boite(0, .5, 0, .28, .5, .22, '#7a5a9a', tex='bois-doux', rep=1); m.boite(0, 1.02, 0, .3, .03, .24, OR)
    for y, r in ((.34, .2), (.77, .12)): m.tube(0, y, .225, r, .04, CREME, seg=14, rot=(90, 0, 0)); m.tube(0, y, .245, r * .78, .03, '#4a3a60', seg=14, rot=(90, 0, 0)); m.boule(0, y, .25, r * .3, r * .3, .05, ROSE, seg=8, lat=5)
    for s in (-1, 1): m.boule(s * .18, .02, .1, .06, .05, .06, OR, seg=6, lat=4)
@decor('bord-scene', 'Bord de scène', traversable=True)
def _(m):
    m.boite(0, .02, 0, .5, .02, .5, '#d9a26a', tex='planches', rep=2); m.boite(0, -.14, .47, .5, .15, .035, CREME, tex='bois-doux', rep=1)
    for i in range(3): m.boule(-.333 + i * .333, -.1, .51, .055, .055, .03, '#ffe59a', seg=8, lat=5, lum=.65)
@decor('plancher-scene', 'Plancher de scène', traversable=True)
def _(m): m.boite(0, .02, 0, .5, .02, .5, '#d9a26a', tex='planches', rep=2)
@decor('ponton-fete', 'Ponton de la mare', traversable=True)
def _(m):
    for i in range(4): m.boite(-.375 + i * .25, .035, 0, .115, .035, .56, '#c9955e' if i % 2 else BOIS, tex='planches', rep=2)
    for s in (-1, 1): m.tube(-.42, .12, s * .52, .055, .5, BOIS2, seg=7); m.tube(-.42, .3, s * .52, .065, .06, CORAIL, seg=8)

# ------------------------------------------------------------------------------------------------ la cuisine et l'échoppe
@decor('comptoir-fete', 'Comptoir de la cuisine rapide')
def _(m):
    m.boite(0, .33, 0, .5, .33, .3, '#ffe3c0', tex='planches', rep=1.5); m.boite(0, .7, 0, .52, .04, .38, BOIS, tex='bois-doux', rep=1); m.boite(0, .05, .01, .5, .05, .33, BOIS2)
    for s in (-1, 1): m.boite(s * .25, .36, .31, .2, .2, .015, MENTHE if s < 0 else ROSE, tex='bois-doux', rep=1); m.boule(s * .25, .36, .33, .035, .035, .02, OR, seg=7, lat=4)
@decor('poteau-cuisine', 'Poteau de la cuisine rapide')
def _(m):
    poteau(m, 0, 0, 2.05); m.tube(0, 2.4, 0, .26, .06, CREME, seg=14, rot=(90, 0, 0))
    for z in (.05, -.05): m.boule(0, 2.36, z, .13, .1, .03, CORAIL, seg=9, lat=5); [m.boule(s * .06, 2.5, z, .055, .05, .025, '#ffffff', seg=7, lat=4) for s in (-1, 0, 1)]
@decor('marmite-fete', 'Marmite de la cuisine rapide')
def _(m):
    m.tube(0, .1, 0, .3, .2, PIERRE, seg=9, tex='pierres-rondes', rep=1); m.boule(0, .16, 0, .2, .13, .2, '#ff9a4a', seg=8, lat=5, lum=.6, anim='flamme')
    m.boule(0, .5, 0, .33, .3, .33, '#6a6a80', seg=14, lat=8); m.tube(0, .72, 0, .3, .07, '#80809a', seg=14, haut=1.04); m.tube(0, .755, 0, .26, .02, '#ffb45e', seg=14, lum=.15)
    for s in (-1, 1): m.tube(s * .33, .62, 0, .05, .04, OR, seg=8, rot=(0, 0, 90))
    m.boule(.05, .8, 0, .1, .1, .1, '#fff4e8', anim='fumee'); m.tube(-.12, .95, .02, .02, .5, BOIS, seg=6, rot=(0, 0, 18))
@decor('echoppe-fete', 'Échoppe aux tickets (bâtiment)', batiment=True)
def _(m):
    m.tube(0, .08, 0, 1.3, .16, PIERRE, seg=16, tex='pierres-rondes', rep=1); m.tube(0, .45, 0, 1.12, .62, '#ffe3c0', seg=16, tex='planches', rep=1.5); m.tube(0, .8, 0, 1.2, .08, BOIS, seg=16, tex='bois-doux', rep=1)
    for i in range(6):
        a = math.radians(30 + i * 60); m.tube(math.cos(a) * 1.02, 1.3, math.sin(a) * 1.02, .055, 1.0, CREME, seg=7)
    m.tube(0, 1.25, -.55, .72, .95, '#e8b8c8', seg=14, tex='tissu', rep=1); m.toitrond([(1.5, 1.72), (1.12, 2.1), (.62, 2.42), (.1, 2.85)], CORAIL, boule=OR, rep=.9)
    for i in range(16):
        a = math.radians(i * 22.5); m.boule(math.cos(a) * 1.46, 1.68, math.sin(a) * 1.46, .17, .11, .17, CREME if i % 2 else JAUNE, seg=7, lat=4)
    ticket(m, 0, 2.2, 1.18, .42, JAUNE, 9)
    for x, c in ((-.62, ROSE), (-.3, MENTHE), (.32, CIEL), (.64, LILAS)): m.boite(x, .93, .82 - abs(x) * .3, .11, .1, .11, c); m.boite(x, .94, .82 - abs(x) * .3, .115, .1, .025, CREME); m.boule(x, 1.06, .82 - abs(x) * .3, .05, .035, .035, CREME, seg=6, lat=4)
    m.boule(0, .96, .9, .1, .12, .09, '#d8a070', seg=9, lat=6); m.boule(0, 1.13, .91, .09, .085, .08, '#e0ac7c', seg=9, lat=6); [m.boule(s * .06, 1.21, .9, .035, .04, .025, '#d8a070', seg=6, lat=4) for s in (-1, 1)]
    for s in (-1, 1): m.buisson(s * 1.22, .75, .16); m.lanterne(s * 1.0, 1.5, .62)
@decor('stand-cache', 'Buisson du cache-cache')
def _(m):
    m.boule(0, .34, 0, .44, .38, .36, '#7fb865', seg=10, lat=7); m.boule(-.3, .24, .08, .26, .25, .26, '#6fa858', seg=8, lat=5); m.boule(.3, .26, .06, .27, .26, .26, '#8fc874', seg=8, lat=5)
    for s in (-1, 1): m.boule(s * .11, .46, .33, .075, .09, .04, '#ffffff', seg=9, lat=6); m.boule(s * .11, .45, .365, .04, .055, .02, '#3a2c3a', seg=8, lat=5); m.boule(s * .125, .48, .383, .014, .016, .008, '#ffffff', seg=5, lat=3); m.cone(s * .17, .77, .02, .09, .24, '#e0a060', seg=8, rot=(0, 0, -s * 14))
    for i, c in enumerate((ROSE, JAUNE, '#ffffff', ROSE)): m.boule((-.36, .38, .14, -.12)[i], (.38, .42, .7, .68)[i], (.27, .24, .16, .18)[i], .05, .05, .04, c, seg=6, lat=4)
    m.tube(.62, .4, .1, .03, .8, BOIS2, seg=6); m.boite(.62, .82, .12, .24, .16, .025, CREME, tex='planches', rep=2); m.tube(.6, .84, .15, .075, .02, CIEL, seg=12, rot=(90, 0, 0)); m.boite(.68, .75, .15, .015, .05, .01, FONCE, rot=(0, 0, 40))

# ------------------------------------------------------------------------------------------------ les obstacles de la course
@decor('course-haie', 'Course : la haie à sauter', traversable=True)
def _(m):
    for i in range(4): m.boule(-.39 + i * .26, .2, 0, .19, .21 + .02 * (i % 2), .17, '#7fb865' if i % 2 else '#6fa858', seg=8, lat=5)
    for i, c in enumerate((ROSE, '#ffffff', JAUNE, ROSE, '#ffffff')): m.boule(-.42 + i * .21, .33 + .05 * (i % 2), .13, .045, .045, .035, c, seg=6, lat=4)
    for s in (-1, 1): m.tube(s * .56, .28, 0, .035, .56, CREME, seg=6); m.boule(s * .56, .58, 0, .05, .05, .05, CORAIL, seg=7, lat=5)
@decor('course-souche', 'Course : la souche', traversable=True)
def _(m):
    m.tube(0, .2, 0, .3, .4, '#a8744a', seg=11, bas=1.2, tex='ecorce', rep=1); m.tube(0, .405, 0, .28, .02, '#f0cf9a', seg=11); m.tube(0, .417, 0, .16, .006, '#d9a86a', seg=10); m.boule(.2, .43, .1, .07, .05, .07, CORAIL, seg=7, lat=4)
    for s in (-1, 1): m.boule(s * .3, .06, .12, .13, .07, .12, '#8fc874', seg=7, lat=4)
@decor('course-tapis', 'Course : le tapis qui propulse', traversable=True)
def _(m):
    m.boite(0, .02, 0, .5, .02, .55, '#ffb45e')
    for i in range(3):
        for s in (-1, 1): m.boite(s * .16, .045, -.32 + i * .3, .2, .008, .055, '#fff6d8', rot=(0, s * 38, 0), lum=.4)
@decor('course-flaque', 'Course : la flaque', traversable=True)
def _(m):
    m.boule(0, .012, 0, .55, .012, .42, '#6fc0ee', seg=14, lat=4); m.boule(.34, .014, .2, .26, .012, .2, '#6fc0ee', seg=10, lat=4); m.boule(-.12, .022, -.08, .22, .008, .12, '#c8ecff', seg=10, lat=4)
@decor('course-baie', 'Course : la baie d\'élan', traversable=True)
def _(m):
    m.boule(0, .16, 0, .14, .145, .14, '#e8508a', seg=10, lat=7); m.boule(-.05, .22, .1, .035, .04, .02, '#ffd8e8', seg=6, lat=4)
    for a in (0, 120, 240): m.boule(math.sin(math.radians(a)) * .06, .3, math.cos(math.radians(a)) * .06, .07, .018, .035, '#6fb865', seg=6, lat=3, rot=(0, a + 90, 0))

# ------------------------------------------------------------------------------------------------ les ingrédients (cuisine rapide), posés sur y = 0, ronds et gourmands
@decor('miam-assiette', 'Cuisine : l\'assiette', traversable=True)
def _(m): m.tube(0, .012, 0, .2, .024, '#ffffff', seg=16, bas=.7); m.tube(0, .026, 0, .15, .006, '#ffe3ea', seg=16)
@decor('miam-pain', 'Cuisine : le pain', traversable=True)
def _(m):
    m.boule(0, .06, 0, .16, .075, .13, '#e8a85e', seg=12, lat=7)
    for i in (-1, 0, 1): m.boule(i * .07, .125, .0, .014, .014, .07, '#fff0cf', seg=6, lat=4, rot=(0, 24, 0))
@decor('miam-tomate', 'Cuisine : la tomate', traversable=True)
def _(m):
    m.boule(0, .1, 0, .125, .105, .125, '#f0604e', seg=12, lat=8); m.boule(-.04, .16, .08, .03, .03, .015, '#ffc0b0', seg=6, lat=4)
    for a in range(0, 360, 72): m.boule(math.sin(math.radians(a)) * .05, .202, math.cos(math.radians(a)) * .05, .045, .012, .02, '#6fae5c', seg=6, lat=3, rot=(0, a + 90, 0))
@decor('miam-salade', 'Cuisine : la salade', traversable=True)
def _(m):
    m.boule(0, .09, 0, .12, .1, .12, '#b8e08a', seg=9, lat=6)
    for a in range(0, 360, 60): m.boule(math.sin(math.radians(a)) * .085, .075, math.cos(math.radians(a)) * .085, .075, .07, .04, '#8fc864' if a % 120 else '#a2d676', seg=7, lat=5, rot=(-22, a, 0))
@decor('miam-fromage', 'Cuisine : le fromage', traversable=True)
def _(m):
    m.prisme(0, .075, 0, .15, .075, .1, '#ffd45e'); [m.boule(x, y, .1, r, r, .012, '#f0b83e', seg=7, lat=4) for x, y, r in ((-.03, .05, .024), (.05, .035, .017), (0, .1, .015))]
@decor('miam-champignon', 'Cuisine : le champignon', traversable=True)
def _(m):
    m.tube(0, .06, 0, .05, .12, '#fff3dc', seg=9, bas=1.25); m.boule(0, .135, 0, .13, .085, .13, '#e88a6a', seg=12, lat=7); [m.boule(math.sin(a) * .08, .185, math.cos(a) * .08, .025, .016, .025, '#fff6e8', seg=6, lat=4) for a in (0, 2.1, 4.2)]
@decor('miam-carotte', 'Cuisine : la carotte', traversable=True)
def _(m):
    m.cone(.02, .07, 0, .065, .27, '#ff9a4a', seg=9, rot=(0, 0, 100)); m.boule(-.11, .085, 0, .06, .06, .06, '#ff9a4a', seg=9, lat=6); [m.boule(-.19, .1 + s * .03, s * .025, .07, .02, .02, '#6fae5c', seg=6, lat=3, rot=(0, 0, s * 24)) for s in (-1, 0, 1)]
@decor('miam-oeuf', 'Cuisine : l\'œuf', traversable=True)
def _(m): m.tube(0, .02, 0, .14, .03, '#ffffff', seg=12, haut=.9, rz=.12); m.boule(.07, .018, .05, .07, .018, .07, '#ffffff', seg=8, lat=4); m.boule(0, .045, 0, .062, .045, .062, '#ffb83e', seg=10, lat=6); m.boule(-.02, .08, .025, .014, .01, .012, '#fff3cf', seg=5, lat=3)
@decor('miam-fraise', 'Cuisine : la fraise', traversable=True)
def _(m):
    m.boule(0, .11, 0, .1, .09, .1, '#f0506a', seg=10, lat=7); m.cone(0, .05, 0, .09, .11, '#f0506a', seg=10, rot=(180, 0, 0)); [m.boule(math.sin(a) * .09, y, math.cos(a) * .09, .01, .014, .01, '#ffe08a', seg=5, lat=3) for a, y in ((0, .12), (.8, .08), (-.8, .08), (1.6, .13), (-1.6, .13))]
    for a in range(0, 360, 72): m.boule(math.sin(math.radians(a)) * .045, .195, math.cos(math.radians(a)) * .045, .042, .012, .02, '#6fae5c', seg=6, lat=3, rot=(0, a + 90, 0))
@decor('miam-riz', 'Cuisine : la boule de riz', traversable=True)
def _(m): m.boule(0, .1, 0, .12, .1, .09, '#fffaf0', seg=11, lat=7); m.boule(0, .17, 0, .07, .06, .07, '#fffaf0', seg=9, lat=6); m.boite(0, .055, .075, .05, .055, .02, '#4a5a4a')

# ------------------------------------------------------------------------------------------------ les lots de l'échoppe
@meuble('trophee-fete', 'Trophée de la fête', 0, 'La grande coupe étoilée de la Place des Jeux. Elle brille un peu le soir.')
def _(m):
    m.boite(0, .06, 0, .22, .06, .22, BOIS2, tex='bois-doux', rep=1); m.boite(0, .15, 0, .17, .04, .17, BOIS, tex='bois-doux', rep=1); m.boite(0, .15, .175, .09, .025, .01, OR)
    m.tube(0, .25, 0, .09, .12, OR, seg=12, bas=1.2, haut=.5); m.tube(0, .4, 0, .045, .2, OR, seg=10); m.tube(0, .62, 0, .2, .28, '#ffd45e', seg=16, bas=.5, haut=1); m.tube(0, .77, 0, .215, .035, OR, seg=16); m.tube(0, .785, 0, .18, .01, '#c98a2e', seg=16)
    for s in (-1, 1):
        for i in range(6): a = math.radians(-70 + i * 28); m.boule(s * (.19 + math.cos(a) * .1), .63 + math.sin(a) * .1, 0, .03, .03, .025, OR, seg=6, lat=4)
    etoile(m, 0, .63, .19, .11, CORAIL, .04); m.boule(0, .92, 0, .05, .05, .05, OR, seg=8, lat=6); etoile(m, 0, 1.03, 0, .15, '#ffe07a', .06, lum=.6)
@meuble('peluche-fete', 'Peluche géante', 0, 'Une énorme peluche à câliner, gagnée à la Place des Jeux.')
def _(m):
    F, G = '#e8b98a', '#fff0dc'
    m.boule(0, .33, 0, .3, .32, .26, F, seg=14, lat=9, tex='tricot', rep=1.5); m.boule(0, .3, .1, .2, .23, .18, G, seg=12, lat=7); m.boule(0, .78, .02, .29, .26, .25, F, seg=14, lat=9, tex='tricot', rep=1.5); m.boule(0, .7, .2, .12, .09, .08, G, seg=10, lat=6)
    m.boule(0, .745, .275, .035, .026, .02, '#6b4229', seg=7, lat=5); m.boite(0, .69, .278, .006, .03, .004, '#6b4229')
    for s in (-1, 1):
        m.boule(s * .21, 1.0, 0, .1, .11, .06, F, seg=9, lat=6); m.boule(s * .21, 1.0, .04, .06, .065, .03, ROSE, seg=8, lat=5); m.boule(s * .11, .82, .235, .035, .042, .02, '#3a2c3a', seg=8, lat=5); m.boule(s * .12, .84, .254, .012, .012, .006, '#ffffff', seg=5, lat=3); m.boule(s * .18, .72, .19, .045, .028, .02, ROSE, seg=7, lat=4)
        m.boule(s * .28, .42, .1, .09, .17, .09, F, seg=9, lat=6, rot=(-30, 0, s * 30)); m.boule(s * .19, .1, .2, .11, .1, .17, F, seg=10, lat=6); m.boule(s * .19, .11, .355, .07, .07, .025, G, seg=8, lat=5)
        m.boule(s * .09, .55, .24, .085, .055, .03, CORAIL, seg=8, lat=5, rot=(0, 0, s * 18))
    m.boule(0, .55, .26, .035, .035, .025, JAUNE, seg=7, lat=5)
@meuble('lampion-geant', 'Lampion de fête', 0, 'Un gros lampion doré qui se balance doucement et éclaire la nuit.')
def _(m): DEC['lampion-fete'][1](m); m.buisson(-.12, .06, .12)
@meuble('borne-fete', 'Petite borne de jeu', 0, 'Une borne arrondie aux couleurs de la fête, pour décorer le salon.')
def _(m):
    m.boite(0, .4, -.04, .29, .4, .24, '#8fd0a8', tex='bois-doux', rep=1); m.tube(0, .98, -.04, .29, .48, '#8fd0a8', seg=16, rot=(90, 0, 0)); m.boite(0, .9, -.04, .29, .12, .24, '#8fd0a8'); m.tube(0, .98, .21, .24, .03, CREME, seg=16, rot=(90, 0, 0))
    m.boite(0, .98, .225, .17, .13, .01, '#bfe8ff', lum=.7); m.boule(-.05, .95, .238, .045, .045, .01, ROSE, seg=8, lat=5, lum=.6); etoile(m, .07, 1.02, .24, .05, JAUNE, .015, lum=.6)
    m.boite(0, .72, .26, .25, .03, .12, CREME, rot=(18, 0, 0)); m.tube(-.13, .82, .26, .012, .14, FONCE, seg=5); m.boule(-.13, .9, .265, .04, .04, .04, CORAIL, seg=8, lat=6)
    for i, c in enumerate((JAUNE, CIEL, ROSE)): m.boule(.02 + i * .085, .76, .27, .032, .025, .032, c, seg=8, lat=5, lum=.3)
    ticket(m, 0, .38, .215, .15, JAUNE, 8); etoile(m, 0, 1.33, -.04, .11, OR, .05, lum=.4)
@meuble('barbe-a-papa', 'Machine à barbe à papa', 0, 'Elle sent bon le sucre chaud. Un nuage rose tourne dans la cuve.')
def _(m):
    m.boite(0, .32, 0, .3, .24, .22, ROSE, tex='bois-doux', rep=1); m.boite(0, .58, 0, .33, .03, .25, CREME)
    for s in (-1, 1): m.tube(s * .2, .1, .235, .1, .04, CREME, seg=12, rot=(90, 0, 0)); m.tube(s * .2, .1, .26, .035, .02, OR, seg=8, rot=(90, 0, 0)); m.tube(s * .27, .95, -.17, .02, .72, CREME, seg=6)
    m.tube(0, .68, 0, .23, .16, '#d8e8f0', seg=16, bas=.75, haut=1.05); m.boule(0, .77, 0, .18, .1, .18, '#ffc0dc', seg=12, lat=7, anim='tourne', axe='y', pivot=(0, .7, 0), vitesse=.6); m.boule(.07, .82, .03, .1, .07, .1, '#ffd4e8', seg=9, lat=6, anim='tourne', axe='y', pivot=(0, .7, 0), vitesse=.6)
    m.auvent(0, -.22, 1.36, .36, .42, CORAIL); m.tube(.2, .72, .2, .012, .24, CREME, seg=5, rot=(20, 0, 0)); m.boule(.2, .9, .235, .09, .1, .09, '#ffc0dc', seg=9, lat=6)


# ------------------------------------------------------------------------------------------------ la carte
L, H = 46, 36
def courbe(points, n=16):
    """la même boucle que le jeu (Catmull-Rom fermé, jeux_course.h : courseCourbe)"""
    P, out = points, []
    for i in range(len(P)):
        a, b, c, d = P[i - 1], P[i], P[(i + 1) % len(P)], P[(i + 2) % len(P)]
        for k in range(n):
            t = k / n; out.append(tuple(.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3) for j in (0, 1)))
    return out
def carte(jx):
    """la Place des Jeux : le circuit tout autour, la mare à gauche, la scène au fond, la cuisine à droite, l'échoppe et le cache-cache devant"""
    P = jx['course']['circuit']['points']; R = jx['course']['circuit']['largeur'] / 2; C = courbe(P)
    dist = lambda x, z: min(math.hypot(a - x, b - z) for a, b in C)
    sol = [['.'] * L for _ in range(H)]; niv = [['1'] * L for _ in range(H)]; dec = {}
    for y in range(H):
        for x in range(L):
            X, Z = x + .5, y + .5
            if x in (0, L - 1) or y in (0, H - 1): niv[y][x] = '2'
            if dist(X, Z) < R + .1: sol[y][x] = '='
    for y in range(10, 26):                                                     # la place pavée, arrondie
        for x in range(18, 29):
            if ((x + .5 - 23.5) / 5.4) ** 2 + ((y + .5 - 18) / 7.6) ** 2 < 1 and sol[y][x] == '.': sol[y][x] = 'P'
    for y in range(25, H):                                                      # l'entrée, au sud
        for x in (22, 23, 24):
            if sol[y][x] == '.' and (x != 24 or y < 30): sol[y][x] = 'P' if y < 30 else '='
    for y in range(H):                                                          # la mare
        for x in range(L):
            if ((x + .5 - 13.2) / 4.3) ** 2 + ((y + .5 - 17) / 3.4) ** 2 < 1: sol[y][x] = '~'; niv[y][x] = '0'
    for x in range(17, 20): sol[17][x] = 'P' if sol[17][x] == '.' else sol[17][x]
    for y in range(12, 18):                                                     # la cuisine
        for x in range(29, 37):
            if sol[y][x] == '.': sol[y][x] = 'P'
    for x in range(28, 31): sol[16][x] = sol[17][x] = 'P'
    def pose(t, x, y, **k): dec[(x, y)] = dict(type=t, x=x, y=y, **k)
    for y in (9, 10, 11):                                                       # la scène : 5 cases sur 3, une marche plus haut
        for x in range(21, 26): niv[y][x] = '2'; sol[y][x] = 'P'; pose('bord-scene' if y == 11 else 'plancher-scene', x, y)
    for x in range(21, 26): pose('etoile-scene' if x == 23 else 'rideau-scene', x, 8); niv[8][x] = '2'
    pose('haut-parleur', 20, 11, angle=20); pose('haut-parleur', 26, 11, angle=-20)
    for x in range(31, 36): pose('comptoir-fete', x, 14)
    pose('poteau-cuisine', 30, 14); pose('poteau-cuisine', 36, 14); pose('marmite-fete', 29, 12)
    for x, y in ((17, 17),): pose('ponton-fete', x, y)
    for x, y in ((18, 13), (28, 15), (18, 23), (28, 23)): pose('mat-fanions', x, y)
    for x, y in ((20, 26), (26, 26), (21, 29), (25, 29), (18, 19), (29, 19), (29, 10), (12, 12), (12, 22), (34, 19)): pose('lampion-fete', x, y)
    pose('fontaine', 23, 17); pose('stand-cache', 15, 24, angle=15)
    for x, y, a in ((20, 20, 60), (26, 20, -60), (20, 15, 110), (26, 15, -110), (31, 18, 180), (35, 18, 180)): pose('banc', x, y, angle=a)
    for x, y in ((8, 14), (9, 20), (17, 20), (12, 13), (16, 14)): pose('roseaux', x, y) if sol[y][x] == '.' else None
    for x, y in ((11, 16), (12, 18), (14, 15), (10, 18)): pose('nenuphar', x, y)
    for x, y in ((33, 11), (34, 11), (32, 11)): pose('caisse' if x == 33 else 'tonneau', x, y)
    alea = 7
    def h(n):
        nonlocal alea
        alea = (alea * 1103515245 + 12345) & 0x7fffffff; return (alea >> 8) % n
    for i, (x, z) in enumerate(C[::9]):                                         # des fanions et des bottes de paille au bord de la piste
        n = (i * 9 + 1) % len(C); tx, tz = C[n][0] - x, C[n][1] - z; l = math.hypot(tx, tz) or 1
        for s in ((1, -1) if i % 2 else (-1, 1)):
            X, Y = int(x - tz / l * s * (R + .75)), int(z + tx / l * s * (R + .75))
            if 0 < X < L - 1 and 0 < Y < H - 1 and (X, Y) not in dec and sol[Y][X] == '.': pose('botte-paille' if i % 3 == 0 and s > 0 else 'fanion-course', X, Y, **({'angle': int(math.degrees(math.atan2(tx, tz))) + 90} if i % 3 == 0 and s > 0 else {})); break
    libre = lambda x, y: (x, y) not in dec and sol[y][x] == '.' and not (28 <= x <= 33 and 21 <= y <= 27) and not (14 <= x <= 17 and 23 <= y <= 27)
    for y in range(H):
        for x in range(L):
            if not libre(x, y) or 21 <= x <= 25 and y > 27: continue
            bord = min(x, y, L - 1 - x, H - 1 - y); d = dist(x + .5, y + .5)
            if bord == 0: pose(('cerisier', 'arbre', 'cerisier', 'arbre-fleuri')[h(4)] if (x + y) % 2 == 0 else 'buisson', x, y)       # un arbre sur deux : le budget de triangles
            elif d > R + 1.4 and h(100) < 9: pose(('fleurs-roses', 'fleurs-jaunes', 'fleurs-bleues', 'touffe-de-fleurs', 'buisson-fleuri', 'fleurs-roses')[h(6)], x, y)
            elif d > R + 2.4 and h(100) < 3 and not (9 < x < 38 and 8 < y < 28): pose(('arbre', 'cerisier')[h(2)], x, y)
            elif h(100) < 10: sol[y][x] = ','
    def hab(i, nom, x, y, role, angle, *texte, **k): return dict({'nom': nom, 'x': x, 'y': y, 'id': i, 'texte': list(texte), 'angle': angle}, **({'role': role} if role else {}), **k)
    H_ = [hab(1, 'Praline', 23, 27, 'fete-accueil', 0, 'Bienvenue à la Place des Jeux !'),
          hab(2, 'Félix', 26, 28, 'fete-course', 0, 'Prêts ? Partez !'), hab(3, 'Barnabé', 18, 13, 'fete-peche', 200, 'Chut... les poissons écoutent.'),
          hab(4, 'Chef Basile', 37, 16, 'fete-cuisine', 0, 'En cuisine !'), hab(5, 'Noisette', 16, 25, 'fete-cache', 20, 'Un, deux, trois...'),
          hab(6, 'Mélodie', 27, 13, 'fete-danse', 0, 'Et cinq, six, sept, huit !'), hab(7, 'Ticko', 30, 26, 'fete-echoppe', 0, 'De beaux lots contre tes tickets !'),
          hab(8, 'Anouk', 20, 22, '', 90, "J'ai gagné une peluche géante à l'échoppe !|Il m'a fallu plein de tickets.", action='regarde'), hab(9, 'Tom', 28, 21, '', 180, "Les Animones qui volent passent par-dessus les haies.|Mais les tapis ne les propulsent presque pas !", action='hasard', rayon=2)]
    props = {t: {'bloque': 1} for t in ('arbre', 'cerisier', 'arbre-fleuri', 'buisson-fleuri', 'buisson')}
    return {'nom': 'Place des Jeux', 'largeur': L, 'hauteur': H, 'sol': [''.join(r) for r in sol], 'hauteurs': [''.join(r) for r in niv], 'decor': [dec[k] for k in sorted(dec, key=lambda c: (c[1], c[0]))],
            'decors': props, 'maisons': [{'type': 'echoppe-fete', 'x': 30, 'y': 23}], 'entrees': [], 'habitants': H_, 'passages': [{'x': x, 'y': 35, 'carte': jx['entree']['carte'], 'vx': jx['entree']['x'], 'vy': jx['entree']['y'] - 1} for x in (22, 23)],
            'ambiance': 'jour', 'taux': 0, 'rencontres': [], 'depart': [23, 33], 'region': 1, 'promeneurs': ['trefflin', 'pioupette', 'mimouton', 'lucioly', 'goutelette']}


def principal():
    c = os.path.join(RACINE, 'contenu'); d3, m3 = (lire_json(os.path.join(c, f)) for f in ('decors3d.json', 'meubles3d.json')); t = 0
    for nom, (titre, f, k) in DEC.items():
        m = Modele(); f(m); t += len(m.formes); poser(d3, 'decors', 'nom', {'nom': nom, 'titre': titre, 'seulJSON': True, **k, **m.plus, 'formes': m.formes})
    for s, (nom, prix, desc, f, k) in MEU.items():
        m = Modele(); f(m); t += len(m.formes); poser(m3, 'meubles', 'sorte', {'sorte': s, 'nom': nom, 'seulJSON': True, **k, 'formes': m.formes})
    ecrire_json(os.path.join(c, 'decors3d.json'), d3); ecrire_json(os.path.join(c, 'meubles3d.json'), m3)
    ob = os.path.join(c, 'objets.json'); o = lire_json(ob); la = {x['id'] for x in o['objets']}
    for x in [{'id': 'ticket-fete', 'nom': 'Ticket de la fête', 'type': 'cle', 'prix': 0, 'description': "Gagné aux jeux de la Place des Jeux. À échanger à l'échoppe de Ticko.", 'seul3d': True}] \
            + [{'id': 'meuble-' + s, 'nom': nom, 'type': 'meuble', 'prix': prix, 'description': desc, 'seul3d': True} for s, (nom, prix, desc, _, _) in MEU.items()]:
        if x['id'] not in la: o['objets'].append(x)
    with open(ob, 'w', encoding='utf-8') as f: f.write(json.dumps(o, ensure_ascii=False, indent=1))
    pc = os.path.join(c, 'cartes', 'place-des-jeux.json')
    if '--carte' in sys.argv or not os.path.exists(pc):
        with open(pc, 'w', encoding='utf-8') as f: f.write(json.dumps(carte(lire_json(os.path.join(c, 'jeux3d.json'))), ensure_ascii=False, indent=1))
        lp = os.path.join(c, 'cartes', 'liste.json'); l = lire_json(lp)
        if not any(x['id'] == 'place-des-jeux' for x in l):
            l.append({'id': 'place-des-jeux', 'nom': 'Place des Jeux', 'interieur': False})
            with open(lp, 'w', encoding='utf-8') as f: f.write(json.dumps(l, ensure_ascii=False, indent=1))
    print('%d décors, %d meubles, %d formes' % (len(DEC), len(MEU), t))


if __name__ == '__main__': principal()
