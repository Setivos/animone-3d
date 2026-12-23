#!/usr/bin/env python3
"""Les transports (idée 7 choisie par steve, 2026-12-23 ; style cosy et chibi) : les selles, la barque, le petit train, les gares, et leurs cartes.

  python3 tools/transports3d.py            écrit les modèles (contenu/decors3d.json) et les cartes qui manquent (grand-lac, trajet-vallee, trajet-brumefer)
  python3 tools/transports3d.py --cartes   refait aussi ces trois cartes (les changements faits dans l'éditeur sont perdus)

Les réglages (vitesses, selles, gares, lignes, embarcadères) sont à part, dans contenu/transports.json (atelier → Transports). Tout ce qui roule, flotte
ou se porte regarde vers +z. Les gares et les barques ne sont pas dans les fichiers des cartes : le jeu les ajoute à la lecture (source/transports.h)."""
import json, math, os, random, sys
from batiments3d import Modele, CREME, BOIS, BOIS2, FONCE, PIERRE, LUEUR, VITRE
from modeles_ecrire import RACINE, lire_json, ecrire_json, poser
CORAIL, JAUNE, MENTHE, CIEL, LILAS, OR, ROSE, NUIT = '#f47a62', '#ffd45e', '#8fd0a8', '#8fc8ee', '#b89ae0', '#f2b63a', '#ff9fb8', '#4a5a8a'
DEC = {}
def ecrire(chemin, j):
    with open(chemin, 'w', encoding='utf-8') as f: f.write(json.dumps(j, ensure_ascii=False, indent=1))
def decor(nom, titre, **k):
    def d(f): DEC[nom] = (titre, f, k); return f
    return d


# ------------------------------------------------------------------------------------------------ les selles : l'assise est en y = 0, 1 = la largeur du dos
def selle(m, cuir, tapis, bord, tex='matelas', plus=None):
    m.boule(0, -.05, -.02, .4, .13, .42, tapis, seg=12, lat=6, tex=tex, rep=1.5)
    for s in (-1, 1): m.boite(s * .35, -.17, -.02, .035, .15, .25, tapis, rot=(0, 0, s * 20), tex=tex, rep=1.5); m.boite(s * .405, -.31, -.02, .03, .02, .26, bord, rot=(0, 0, s * 20))
    m.boule(0, .03, 0, .25, .085, .29, cuir, seg=12, lat=6); m.boule(0, .1, -.25, .24, .13, .08, cuir, seg=10, lat=6); m.boule(0, .1, .25, .12, .1, .07, cuir, seg=8, lat=5)
    m.boule(0, .2, .27, .055, .055, .055, bord, seg=8, lat=5)
    for s in (-1, 1): m.tube(s * .43, -.33, .06, .07, .03, OR, seg=10, rot=(0, 0, 90))
    if plus: plus(m)
@decor('selle-promenade', 'Selle de promenade', traversable=True)
def _(m): selle(m, '#a8683c', '#fff0d6', CORAIL, 'plaid')
@decor('selle-trefle', 'Selle Trèfle', traversable=True)
def _(m):
    def p(m):
        for s in (-1, 1):
            for a, b in ((.0, .05), (.05, -.03), (-.05, -.03)): m.boule(s * .42, -.15 + b, a - .02, .02, .045, .045, '#4fa04a', seg=7, lat=4)
    selle(m, '#6b9a4a', '#dff0c0', '#4fa04a', 'matelas', p)
@decor('selle-nuage', 'Selle Nuage', traversable=True)
def _(m):
    for i in range(9):
        a = math.radians(i * 40); m.boule(math.sin(a) * .3, -.05 + (i % 2) * .03, math.cos(a) * .32, .15, .13, .15, '#ffffff', seg=8, lat=5)
    m.boule(0, .02, 0, .3, .1, .32, '#eef6ff', seg=12, lat=6); m.boule(0, .13, -.28, .22, .15, .1, '#ffffff', seg=9, lat=6)
@decor('selle-etoiles', 'Selle Nuit étoilée', traversable=True)
def _(m):
    def p(m):
        for s in (-1, 1):
            for y, z in ((-.1, .1), (-.2, -.08), (-.12, -.18)): m.boule(s * .42, y, z, .02, .035, .035, '#ffe98a', seg=5, lat=4, lum=.4)
    selle(m, NUIT, '#5a6ab0', OR, 'matelas', p)
@decor('selle-fraise', 'Selle Fraise', traversable=True)
def _(m):
    def p(m):
        for i in range(8): a = math.radians(i * 45 + 20); m.boule(math.sin(a) * .2, .085, math.cos(a) * .2, .018, .012, .026, '#ffe9a8', seg=5, lat=3)
        for i in range(5): a = math.radians(i * 72); m.boule(math.sin(a) * .07, .2, -.3 + math.cos(a) * .05, .06, .02, .05, '#5fae52', seg=6, lat=4)
    selle(m, '#f2596a', '#ffd9e0', '#5fae52', 'tricot', p)
@decor('selle-royale', 'Selle Royale', traversable=True)
def _(m):
    def p(m):
        for i in (-1, 0, 1): m.cone(i * .12, .27, -.28, .045, .13, OR, seg=6); m.boule(i * .12, .35, -.28, .025, .025, .025, '#ff6f8f', seg=6, lat=4)
        for s in (-1, 1):
            for k in range(5): m.boule(s * .44, -.35, -.22 + k * .1, .025, .04, .025, OR, seg=6, lat=4)
    selle(m, '#b23a5a', '#7a3a8a', OR, 'matelas', p)


# ------------------------------------------------------------------------------------------------ la barque
@decor('barque', 'Barque', traversable=True)
def _(m):
    pts = [(.3, -1.0), (.42, -.8), (.48, -.4), (.49, 0), (.45, .4), (.34, .72), (.18, .94), (0, 1.04)]
    m.boule(0, .09, -.02, .47, .05, 1.02, BOIS, seg=14, lat=4, tex='planches', rep=1); m.boite(0, .1, -.6, .38, .035, .38, BOIS, tex='planches', rep=1)
    for s in (-1, 1):                                                           # les bords suivent la forme de la coque, un liseré clair dessus
        for (x1, z1), (x2, z2) in zip(pts, pts[1:]):
            x, z, l, a = s * (x1 + x2) / 2, (z1 + z2) / 2, math.hypot(x2 - x1, z2 - z1) / 2, math.degrees(math.atan2(s * (x2 - x1), z2 - z1))
            m.boite(x, .16, z, .035, .16, l + .02, BOIS, rot=(0, a, 0), tex='planches', rep=1); m.boite(x * 1.02, .33, z * 1.01, .055, .032, l + .035, CREME, rot=(0, a, 0)); m.boite(x * 1.03, .21, z * 1.01, .035, .05, l + .025, CORAIL, rot=(0, a, 0))
        m.tube(s * .5, .4, .12, .03, .12, FONCE, seg=6)
    m.boite(0, .17, -1.0, .31, .17, .04, BOIS2, tex='planches', rep=1); m.boite(0, .34, -1.0, .33, .032, .055, CREME); m.boule(0, .4, 1.04, .085, .085, .085, CREME, seg=8, lat=5)
    m.boite(0, .22, -.12, .42, .025, .15, '#c98f55', tex='planches', rep=1); m.boule(0, .26, -.12, .27, .05, .15, ROSE, seg=10, lat=5, tex='matelas', rep=1.5)
    m.boule(0, .16, .55, .24, .06, .22, MENTHE, seg=10, lat=5, tex='plaid', rep=1.5)                       # le coussin de l'Animone
    m.tube(0, .62, 1.02, .018, .44, BOIS2, seg=6); m.boite(0, .84, 1.1, .015, .015, .1, BOIS2); m.boule(0, .72, 1.18, .075, .085, .075, '#ffcf7a', seg=8, lat=6, lum=.7); m.tube(0, .81, 1.18, .05, .03, CORAIL, seg=8)
    m.tube(.2, .13, -.72, .13, .2, '#c9a06a', seg=9, tex='osier', rep=1.5); m.boule(.2, .24, -.72, .12, .05, .12, CREME, seg=8, lat=4)
@decor('barque-rame', 'Rame (la barque)', traversable=True)
def _(m):
    m.tube(.42, 0, 0, .022, 1.5, '#d8a468', seg=6, rot=(0, 0, 90)); m.boite(1.24, 0, 0, .17, .085, .014, CORAIL); m.boite(1.4, 0, 0, .04, .085, .016, CREME); m.boule(-.34, 0, 0, .05, .035, .035, FONCE, seg=6, lat=4)
@decor('cloche-barque', 'Cloche de l\'embarcadère', traversable=True)
def _(m):
    m.tube(0, .02, 0, .16, .04, PIERRE, seg=10); m.tube(0, .62, 0, .04, 1.2, BOIS2, seg=7, tex='bois-doux', rep=1); m.boite(.14, 1.18, 0, .2, .03, .03, BOIS2)
    A = dict(anim='balance', axe='z', pivot=(.28, 1.18, 0), angle=8, vitesse=.8)
    m.cone(.28, 1.0, 0, .12, .24, OR, seg=10, **A); m.boule(.28, .9, 0, .125, .05, .125, OR, seg=10, lat=4, **A); m.boule(.28, .86, 0, .03, .04, .03, FONCE, seg=6, lat=4, **A)
    m.boite(-.02, .74, .05, .26, .15, .02, CREME, tex='planches', rep=1); m.boule(-.02, .7, .075, .15, .05, .012, CORAIL, seg=8, lat=4); m.boite(-.02, .8, .075, .01, .07, .008, FONCE)
    m.tube(0, .3, 0, .07, .12, CIEL, seg=8); m.tube(0, .3, 0, .075, .03, CREME, seg=8)


# ------------------------------------------------------------------------------------------------ le petit train (l'avant vers +z, les rails en y = 0)
def bas(m, l, col):
    m.boite(0, .27, 0, .43, .05, l, FONCE); m.boite(0, .34, 0, .47, .03, l + .02, col)
    for s in (-1, 1): m.tube(0, .3, s * (l + .06), .05, .16, FONCE, seg=6, rot=(90, 0, 0))
@decor('train-loco', 'Petit train : la locomotive', traversable=True)
def _(m):
    bas(m, .98, CREME)
    m.tube(0, .72, .36, .36, 1.12, CORAIL, seg=14, rot=(90, 0, 0)); m.tube(0, .72, .94, .39, .1, CREME, seg=14, rot=(90, 0, 0)); m.boule(0, .72, .97, .33, .33, .13, '#ffb8a0', seg=14, lat=8)
    for z in (.1, .5): m.tube(0, .72, z, .375, .06, OR, seg=14, rot=(90, 0, 0))
    for s in (-1, 1):                                                           # un visage tout doux
        m.boule(s * .13, .78, 1.09, .042, .058, .025, '#3a2a30', seg=8, lat=6); m.boule(s * .12, .8, 1.11, .014, .018, .01, '#ffffff', seg=5, lat=4); m.boule(s * .21, .67, 1.07, .055, .034, .02, '#ff7f8f', seg=7, lat=4)
        m.boite(s * .3, .42, .98, .1, .06, .05, FONCE)
    m.boule(0, .67, 1.105, .04, .02, .012, '#3a2a30', seg=7, lat=4)
    m.tube(0, 1.2, .66, .1, .3, FONCE, seg=10, bas=.8, haut=1.25); m.tube(0, 1.37, .66, .17, .07, OR, seg=10)
    m.boule(0, 1.1, .22, .15, .13, .15, OR, seg=10, lat=6)
    m.boule(0, 1.13, .95, .09, .09, .07, '#fff3b0', seg=8, lat=6, lum=.7)
    m.boite(0, .78, -.56, .45, .42, .4, CORAIL, tex='planches', rep=1); m.boite(0, .72, -.56, .465, .05, .415, CREME)
    for s in (-1, 1): m.boite(s * .44, .98, -.56, .025, .14, .22, VITRE, lum=.5); m.boite(s * .455, .98, -.56, .02, .15, .015, CREME)
    m.boite(0, .98, -.15, .28, .12, .02, VITRE, lum=.5)
    m.boule(0, 1.22, -.56, .56, .16, .52, NUIT, seg=12, lat=6, tex='ardoises', rep=1); m.boule(0, 1.38, -.56, .06, .06, .06, OR, seg=7, lat=5)
def wagon(m, col, bande):
    bas(m, .8, CREME); m.boite(0, .4, 0, .43, .03, .76, BOIS, tex='planches', rep=1)
    for s in (-1, 1): m.boite(s * .44, .56, 0, .03, .17, .78, col, tex='planches', rep=1); m.boite(s * .46, .56, 0, .025, .045, .78, bande); m.boite(s * .445, .745, 0, .05, .025, .82, CREME)
    for s in (-1, 1): m.boite(0, .56, s * .77, .43, .17, .03, col, tex='planches', rep=1); m.boite(0, .745, s * .77, .47, .025, .05, CREME)
@decor('train-wagon', 'Petit train : le wagon découvert', traversable=True)
def _(m):
    wagon(m, MENTHE, CREME)
    m.boite(0, .5, -.3, .38, .09, .17, BOIS2, tex='planches', rep=1); m.boule(0, .6, -.3, .36, .05, .17, ROSE, seg=10, lat=5, tex='matelas', rep=1.5); m.boule(0, .8, -.5, .36, .15, .06, ROSE, seg=10, lat=5, tex='matelas', rep=1.5)
    m.boule(0, .46, .36, .3, .06, .26, JAUNE, seg=10, lat=5, tex='plaid', rep=1.5)
    for s in (-1, 1): m.boule(s * .3, .8, .78, .09, .08, .08, '#6cbb45', seg=7, lat=5); m.boule(s * .3, .87, .8, .04, .04, .04, CORAIL, seg=6, lat=4)
@decor('train-voiture', 'Petit train : la voiture au toit rayé', traversable=True)
def _(m):
    wagon(m, CIEL, CREME)
    for s in (-1, 1):
        for z in (-.7, .7): m.tube(s * .4, 1.0, z, .025, .55, BOIS2, seg=6)
        m.boite(s * .2, .5, 0, .16, .09, .6, BOIS2, tex='planches', rep=1)
    for i in range(7): m.boite(0, 1.3, -.75 + i * .25, .52, .035, .125, CORAIL if i % 2 else CREME)
    for i in range(7):
        for s in (-1, 1): m.boule(s * .52, 1.24, -.75 + i * .25, .02, .07, .115, CORAIL if i % 2 else CREME, seg=7, lat=4)
    m.boule(0, 1.36, 0, .5, .09, .86, CREME, seg=12, lat=4)
    for x, z, c in ((-.18, -.3, '#c9885a'), (.17, .1, LILAS), (-.17, .35, JAUNE)): m.boite(x, .72, z, .13, .13, .16, c); m.boite(x, .72, z, .135, .02, .165, CREME)
@decor('train-roues', 'Petit train : un essieu (il tourne en roulant)', traversable=True)
def _(m):
    m.tube(0, 0, 0, .025, .7, FONCE, seg=6, rot=(0, 0, 90))
    for s in (-1, 1):
        m.tube(s * .36, 0, 0, .18, .06, FONCE, seg=12, rot=(0, 0, 90)); m.tube(s * .395, 0, 0, .13, .02, CORAIL, seg=12, rot=(0, 0, 90)); m.boule(s * .41, 0, 0, .04, .04, .04, OR, seg=6, lat=4)
        m.boite(s * .405, 0, 0, .012, .12, .02, CREME); m.boite(s * .405, 0, 0, .012, .02, .12, CREME)
@decor('train-tunnel', 'Petit train : la colline au tunnel (l\'entrée vers +z)', traversable=True)
def _(m):
    m.boule(0, .2, -2.75, 2.3, 2.5, 2.5, '#7fbf57', seg=14, lat=8, tex='herbe', rep=1.6); m.boule(-1.5, .0, -1.7, 1.4, 1.5, 1.6, '#72b24c', seg=11, lat=7, tex='herbe', rep=1.4); m.boule(1.6, .0, -2.3, 1.4, 1.3, 1.6, '#8bc862', seg=11, lat=7, tex='herbe', rep=1.4)
    m.tube(0, .95, -.35, .78, 1.1, '#2a2438', seg=16, rot=(90, 0, 0)); m.boite(0, .45, -.35, .78, .5, .55, '#2a2438')
    for i in range(9):
        a = math.radians(i * 22.5); m.boite(math.cos(a) * .9, .95 + math.sin(a) * .9, .2, .17, .15, .16, PIERRE if i % 2 else '#e6dcc8', rot=(0, 0, math.degrees(a) + 90), tex='pierre-taille', rep=1)
    for s in (-1, 1):
        for y in (.15, .48, .78): m.boite(s * .92, y, .2, .16, .155, .17, PIERRE if y != .48 else '#e6dcc8', tex='pierre-taille', rep=1)
    for x, y, z in ((-1.2, 1.55, -.7), (1.3, 1.25, -1.1), (.5, 2.55, -1.5)): m.boule(x, y, z, .3, .25, .3, '#5fae52', seg=7, lat=5, tex='feuilles', rep=1)
    m.tube(0, 2.1, .12, .14, .06, OR, seg=10, rot=(90, 0, 0))
@decor('gare-abri', 'Petite gare : l\'abri')
def _(m):
    """deux cases de large, une de profondeur ; ouvert vers +z"""
    m.boite(0, .05, 0, .98, .05, .46, PIERRE, tex='pierre-taille', rep=1); m.boite(0, .7, -.36, .9, .62, .05, CREME, tex='bardage', rep=1)
    for s in (-1, 1): m.tube(s * .86, .75, .36, .045, 1.4, BOIS2, seg=7, tex='bois-doux', rep=1); m.boite(s * .9, .55, -.05, .035, .45, .3, CREME, tex='bardage', rep=1)
    m.fenetre(-.45, .85, -.31, .2, .2); m.fenetre(.45, .85, -.31, .2, .2)
    m.toit(1.08, .62, 1.42, '#5f8fc0', pentes=(38, 26), pas=.36, tex='tuiles-rondes', pignon=(CREME, 'bardage', .4, .16), guirlande=True)
    m.boite(0, .34, -.18, .6, .04, .16, BOIS, tex='planches', rep=1)
    for s in (-1, 1): m.boite(s * .48, .2, -.18, .04, .12, .13, BOIS2)
    m.boite(0, 1.4, .68, .5, .13, .03, CORAIL); m.boite(0, 1.4, .7, .46, .095, .02, CREME)
    m.boite(-.06, 1.4, .725, .16, .05, .012, CORAIL); m.tube(.1, 1.42, .725, .05, .024, CORAIL, seg=8, rot=(90, 0, 0)); m.boite(-.16, 1.45, .725, .06, .07, .012, CORAIL)
    for x in (-.14, 0, .1): m.tube(x, 1.345, .73, .03, .02, FONCE, seg=8, rot=(90, 0, 0))
@decor('gare-horloge', 'Petite gare : l\'horloge')
def _(m):
    m.tube(0, .06, 0, .16, .12, FONCE, seg=10); m.tube(0, .85, 0, .04, 1.5, NUIT, seg=8, bas=1.3); m.tube(0, 1.72, 0, .24, .16, NUIT, seg=16, rot=(90, 0, 0))
    for s in (-1, 1):
        m.tube(0, 1.72, s * .075, .195, .03, CREME, seg=16, rot=(90, 0, 0), lum=.35)
        for i in range(4): a = math.radians(i * 90); m.boule(math.sin(a) * .15, 1.72 + math.cos(a) * .15, s * .095, .016, .016, .008, FONCE, seg=5, lat=3)
    m.boite(0, 1.77, .1, .012, .055, .008, FONCE, anim='heures', axe='z', pivot=(0, 1.72, .1)); m.boite(0, 1.79, .108, .009, .08, .008, CORAIL, anim='minutes', axe='z', pivot=(0, 1.72, .108))
    m.boule(0, 2.0, 0, .06, .07, .06, OR, seg=8, lat=5); m.boite(0, 1.25, 0, .22, .015, .015, NUIT)
    for s in (-1, 1): m.boule(s * .22, 1.14, 0, .06, .08, .06, '#ffcf7a', seg=8, lat=5, lum=.7)
@decor('gare-valises', 'Petite gare : les valises')
def _(m):
    m.boite(0, .15, 0, .26, .13, .14, '#c9885a'); m.boite(0, .15, 0, .265, .02, .145, CREME); m.boite(-.03, .38, .01, .2, .1, .12, CIEL); m.boite(-.03, .38, .01, .205, .02, .125, CREME)
    m.tube(0, .3, 0, .05, .02, FONCE, seg=8, rot=(90, 0, 0)); m.boule(.16, .34, .06, .09, .08, .08, CORAIL, seg=8, lat=5)


# ------------------------------------------------------------------------------------------------ les cartes
BLOQ = {'arbre', 'sapin', 'cerisier', 'arbre-fleuri', 'buisson', 'buisson-fleuri', 'saule', 'rocher', 'arbre-mort'}
def ecrire_carte(id, nom, L, H, sol, niv, dec, **plus):
    j = {'nom': nom, 'largeur': L, 'hauteur': H, 'sol': [''.join(l) for l in sol], 'hauteurs': [''.join(l) for l in niv],
         'decor': [v for _, v in sorted(dec.items(), key=lambda k: (k[0][1], k[0][0]))], 'decors': {t: {'bloque': 1} for t in sorted({v['type'] for v in dec.values()} & BLOQ)}, 'maisons': [], 'entrees': [], 'habitants': [], 'passages': [], 'ambiance': 'jour', 'taux': 0, 'rencontres': []}
    j['decors'].update({t: {'herbe': 1} for t in sorted({v['type'] for v in dec.values()}) if t.startswith('hautes-herbes')}); j.update(plus)
    ecrire(os.path.join(RACINE, 'contenu', 'cartes', id + '.json'), j); print('carte', id, L, 'x', H)

def grand_lac():
    """le Grand Lac des Nénuphars : la gare au nord, un ponton, quatre îlots où l'on n'arrive qu'en barque"""
    L, H, r = 50, 40, random.Random(7); sol = [['.'] * L for _ in range(H)]; niv = [['1'] * L for _ in range(H)]; dec = {}
    ILES = ((12.5, 18.5, 2.6, 2.3), (25.5, 24.5, 4.2, 3.4), (38.5, 17.5, 2.9, 2.5), (37.5, 30.5, 2.5, 2.2))
    def onde(x, y): return .06 * math.sin(math.atan2(y - 23.5, x - 25) * 5 + 1) + .04 * math.sin(math.atan2(y - 23.5, x - 25) * 9)
    for y in range(H):
        for x in range(L):
            X, Y = x + .5, y + .5
            if x in (0, L - 1) or y in (0, H - 1): niv[y][x] = '2'
            if math.hypot((X - 25) / 20.5, (Y - 23.5) / 13.2) < 1 + onde(X, Y) and not any(math.hypot((X - a) / c, (Y - b) / d) < 1 for a, b, c, d in ILES): sol[y][x] = '~'; niv[y][x] = '0'
    for y in range(1, 11): sol[y][25] = '='; sol[y][24] = '='
    for x in range(8, 42): sol[6][x] = '=' if sol[6][x] == '.' else sol[6][x]
    for y in range(8, 16):                                                      # le ponton
        for x in (24, 25): sol[y][x] = 'p'; niv[y][x] = '1'
    for y in range(6, 34):                                                      # le sentier du tour
        for x in (3, 46):
            if sol[y][x] == '.': sol[y][x] = '='
    for x in range(3, 9): sol[6][x] = '='
    for x in range(41, 47): sol[6][x] = '='
    def pose(t, x, y, **k): dec[(x, y)] = dict(type=t, x=x, y=y, **k)
    for x in range(L):
        for y in (0, H - 1): pose(r.choice(('arbre', 'arbre', 'arbre-fleuri', 'buisson')), x, y)
    for y in range(1, H - 1):
        for x in (0, L - 1): pose(r.choice(('arbre', 'arbre', 'cerisier', 'buisson')), x, y)
    pose('cerisier', 25, 23); pose('banc', 23, 25, angle=0); pose('fleurs-roses', 24, 23); pose('fleurs-jaunes', 27, 25); pose('buisson-fleuri', 28, 24); pose('lampadaire', 26, 26)
    pose('saule', 12, 18); pose('fleurs-roses', 11, 19); pose('sapin', 39, 17); pose('rocher', 38, 16); pose('arbre-fleuri', 38, 30)
    for x, y in ((22, 7), (28, 7), (22, 3), (28, 3)): pose('lampadaire', x, y)
    for x, y, a in ((20, 7, 0), (30, 7, 0)): pose('banc', x, y, angle=a)
    ile = lambda x, y: any(math.hypot((x + .5 - a) / c, (y + .5 - b) / d) < 1.25 for a, b, c, d in ILES)
    bord = lambda x, y, n: any(sol[min(H - 1, max(0, y + j))][min(L - 1, max(0, x + i))] == '~' for i in range(-n, n + 1) for j in range(-n, n + 1))
    for y in range(1, H - 1):
        for x in range(1, L - 1):
            if (x, y) in dec: continue
            h = r.random()
            if sol[y][x] == '~':
                if bord(x, y, 0) and not bord(x, y, 0) or h < .035 and not (20 < x < 29 and y < 19): pose('nenuphar', x, y)
                continue
            if sol[y][x] != '.' or ile(x, y) or (19 < x < 31 and y < 9): continue
            if bord(x, y, 1):
                if h < .28: pose('roseaux', x, y, traversable=True)
            elif min(x, y - 0, L - 1 - x, H - 1 - y) <= 2 and h < .3: pose(r.choice(('arbre', 'arbre-fleuri', 'buisson', 'cerisier')), x, y)
            elif h < .06: pose('arbre', x, y)
            elif h < .17: pose('fleurs-roses' if h < .12 else 'fleurs-jaunes', x, y)
            elif h < .27: pose('hautes-herbes', x, y)
            elif h < .33: sol[y][x] = ','
    hab = [dict(nom='Nénette', x=26, y=8, id=1, cheveux='#c96a3c', habit='#f47a62', angle=-30, action='regarde', texte=['Bienvenue au Grand Lac ! Ma barque est au bout du ponton : approche-toi et monte, c\'est moi qui régale.',
                'Il y a quatre îlots, et on y cache toujours un petit quelque chose. Si la barque est loin, sonne la cloche !']),
           dict(nom='Papi Roseau', x=17, y=7, id=2, cheveux='#ece6dc', habit='#5a8aa8', angle=0, action='regarde', texte=['On pêche très bien depuis la barque : au milieu du lac, il suffit de regarder l\'eau.', 'Le train ? Il passe derrière le quai, là-haut. Il siffle si fort que les poissons dansent.']),
           dict(nom='Ondine', x=24, y=24, id=3, cheveux='#8fc8ee', habit='#b89ae0', angle=0, action='hasard', rayon=2, texte=['Tu as ramé jusqu\'ici ? Quel courage ! Repose-toi sous le cerisier.'], cadeau='grande-baie', cadeauNombre=3),
           dict(nom='coffre', x=37, y=17, id=4, coffre=True, donne='hyper-bulle:2', argent=400, texte=['Un coffre, bien caché sur son îlot !']),
           dict(nom='coffre', x=37, y=31, id=5, coffre=True, donne='pierre-soleil:1', argent=0, texte=['Il brille au soleil, au bout du lac...']),
           dict(nom='arbuste', x=13, y=19, id=6, arbuste=True, donne='baie-douce:3', texte=['Un arbuste chargé de baies !']),
           dict(nom='Panneau', x=23, y=7, id=7, panneau=True, texte=['Grand Lac des Nénuphars.', 'Au bout du ponton : la barque. Au nord : la gare du petit train. Au sud-est, le sentier mène au Lac Miroir.'])]
    ecrire_carte('grand-lac', 'Grand Lac des Nénuphars', L, H, sol, niv, dec, habitants=hab, passages=[dict(x=46, y=39, carte='lac-miroir', vx=4, vy=18)], depart=[25, 6], taux=10, region=1, ambiance='jour', meteo='beau:60, pluie:15, brume:15, neige:5',
                 rencontres=[dict(animone=a, min=n, max=n + 3, poids=p, **({'moment': 'eau'} if e else {})) for a, n, p, e in (('trefflin', 14, 20, 0), ('mouettine', 15, 25, 0), ('champichou', 14, 15, 0), ('goutelette', 14, 30, 1), ('anguillo', 15, 20, 1), ('bulloutre', 15, 20, 1), ('nacremon', 16, 8, 1))],
                 promeneurs=['trefflin', 'mouettine', 'goutelette', 'bulloutre'])
    j = lire_json(os.path.join(RACINE, 'contenu', 'cartes', 'grand-lac.json'))       # la sortie : une trouée dans les arbres du bas, et le sentier jusque-là
    j['decor'] = [d for d in j['decor'] if not (d['x'] in (45, 46, 47) and d['y'] >= 34 or d['x'] == 46)]
    for y in range(6, 40): l = list(j['sol'][y]); l[46] = '='; j['sol'][y] = ''.join(l)
    j['hauteurs'][39] = j['hauteurs'][39][:46] + '1' + j['hauteurs'][39][47:]; ecrire(os.path.join(RACINE, 'contenu', 'cartes', 'grand-lac.json'), j)

def trajet(id, nom, region, base, chemin, arbres, buissons, fleurs, herbe, lampe, eau, graine, **plus):
    """le paysage qui défile par la fenêtre : une bande de 96 cases ; la voie (transports.json → lignes → voie) passe au milieu, un étang à traverser, un hameau"""
    L, H, r = 96, 26, random.Random(graine); sol = [[base] * L for _ in range(H)]; niv = [['1'] * L for _ in range(H)]; dec = {}
    voie = lambda x: 13 + 1.7 * math.sin(x * .085)
    for y in range(H):
        for x in range(L):
            if math.hypot((x - 46) / 9.5, (y - 13 + math.sin(x * .7)) / 9) < 1: sol[y][x] = eau; niv[y][x] = '0'
            if (y == 0 or y > H - 2): niv[y][x] = '2'
    for x in range(L): 
        for y in range(H):
            if abs(y + .5 - voie(x + .5)) < 1.25 and sol[y][x] == eau: sol[y][x] = 'p'; niv[y][x] = '1'
    def pose(t, x, y, **k): dec[(x, y)] = dict(type=t, x=x, y=y, **k)
    maisons = [dict(type=t, x=x, y=y) for t, x, y in plus.pop('hameau')]
    pris = {(m['x'] + i, m['y'] + j) for m in maisons for i in (-2, -1, 0, 1, 2) for j in (-2, -1, 0, 1, 2)}
    for m in maisons:
        for y in range(m['y'] + 2, 11): sol[y][m['x']] = chemin if sol[y][m['x']] == base else sol[y][m['x']]
    for x in range(66, 84): sol[9][x] = chemin if sol[9][x] == base else sol[9][x]
    for x in range(1, L - 1):
        for y in range(H):
            d = y + .5 - voie(x + .5); h = r.random(); foret = .9 if x < 30 or x > 86 else .26
            if (x, y) in pris or sol[y][x] not in base: 
                if sol[y][x] == eau and h < .06: pose('nenuphar', x, y)
                continue
            if abs(d) < 2: 
                if h < .1: pose(r.choice(fleurs), x, y)
                continue
            if d < 0 and h < .30 * foret or d > 6 and h < .16 * foret: pose(r.choice(arbres), x, y)
            elif d > 5 and h < .26: pose(r.choice(buissons), x, y)
            elif h < .37: pose(r.choice(fleurs), x, y)
            elif h < .43: pose(herbe, x, y)
    for x in (66, 72, 78, 84): pose(lampe, x, 10)
    ecrire_carte(id, nom, L, H, sol, niv, dec, maisons=maisons, region=region, depart=[4, 13], **plus)


def principal():
    p = os.path.join(RACINE, 'contenu', 'decors3d.json'); j = lire_json(p)
    for nom, (titre, f, k) in DEC.items():
        m = Modele(); f(m); poser(j, 'decors', 'nom', {'nom': nom, 'titre': titre, 'seulJSON': True, **k, **m.plus, 'formes': m.formes})
    ecrire_json(p, j); print(len(DEC), 'modèles')
    C = lambda i: os.path.join(RACINE, 'contenu', 'cartes', i + '.json'); tout = '--cartes' in sys.argv
    if tout or not os.path.exists(C('grand-lac')): grand_lac()
    if tout or not os.path.exists(C('trajet-vallee')):
        trajet('trajet-vallee', 'En train dans la Vallée', 1, '.', '=', ('arbre', 'arbre', 'arbre-fleuri', 'cerisier'), ('buisson', 'buisson-fleuri'), ('fleurs-roses', 'fleurs-jaunes'), 'herbes', 'lampadaire', '~', 3,
               hameau=[('maison', 68, 6), ('maison-verte', 74, 5), ('moulin', 81, 6)], promeneurs=['trefflin', 'mimouton', 'pioupette', 'zapinou', 'lucioly', 'chatonnet'])
    if tout or not os.path.exists(C('trajet-brumefer')):
        trajet('trajet-brumefer', 'En train dans Brumefer', 2, 'k', 'P', ('sapin', 'sapin', 'arbre-mort'), ('buisson', 'rocher'), ('fleurs-roses', 'champignons'), 'herbes', 'lampadaire', '~', 5,
               hameau=[('maison', 68, 6), ('maison', 74, 5), ('moulin', 81, 6)], ambiance='brumefer', promeneurs=['corbrume', 'spectrou'])
    p = C('liste'); l = lire_json(p); vus = {c['id'] for c in l}
    for i in ('grand-lac', 'trajet-vallee', 'trajet-brumefer'):
        if i not in vus: l.append({'id': i, 'nom': lire_json(C(i))['nom'], 'interieur': False})
    ecrire(p, l)
    p = os.path.join(RACINE, 'contenu', 'monde.json'); w = lire_json(p)
    if not any(z['carte'] == 'grand-lac' for z in w['zones']):
        w['zones'].append({'carte': 'grand-lac', 'x': 695, 'y': -300, 'icone': 'lac', 'couleur': '#cfeaff', 'region': 1, 'info': 'Un grand lac et ses îlots. On y vient en petit train, on s\'y promène en barque.'})
    ecrire(p, w)


if __name__ == '__main__': principal()
