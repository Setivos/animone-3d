#!/usr/bin/env python3
"""La ferme (demande de steve, 2026-12-23, idées 1 à 5 ; style cosy et chibi) : modèles, objets, réglages de départ et carte.

  python3 tools/ferme3d.py            tout : modèles (decors3d.json), objets (objets.json), réglages (ferme3d.json), carte (cartes/ferme.json)
  python3 tools/ferme3d.py modeles    seulement les modèles

Les réglages et la carte ne sont écrits que s'ils n'existent pas encore (l'atelier les change) ; « --neuf » les refait.
Modèles : culture-<plante> (la plante mûre ; le jeu la montre plus petite et plus verte pendant qu'elle pousse), animal-<sorte>,
verger-<arbre> (l'arbre sans fruits) et fruit-<arbre> (ses fruits), ferme-… (les objets de la ferme), batiments « grange » et « poulailler »."""
import json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from batiments3d import Modele, CREME, BOIS, BOIS2, FONCE, PIERRE, maisonnette
from modeles_ecrire import poser, ecrire_json, lire_json, RACINE
CONTENU = os.path.join(RACINE, 'contenu')
V1, V2, V3 = '#6cbf52', '#4f9f42', '#8fd46a'       # les verts des feuilles
MOD = {}


def mod(nom, titre, **k):
    def d(f): MOD[nom] = (titre, f, k); return f
    return d


def tour(n, r, a0=0):
    """n points sur un cercle : (x, z, angle en degrés)"""
    return [(r * math.sin(math.radians(a0 + 360 * i / n)), r * math.cos(math.radians(a0 + 360 * i / n)), a0 + 360 * i / n) for i in range(n)]


def feuilles(m, n, y, r, long, larg, col, pente=35, a0=0, ep=.022):
    """une rosette de feuilles rondes qui partent du centre"""
    for x, z, a in tour(n, r + long * .6, a0):
        m.f('sphere', (x, y + long * math.sin(math.radians(pente)) * .6, z), (larg, ep, long), col, rot=(-pente, a, 0), seg=6, lat=4)


def tige(m, x, z, h, col=V2, r=.016): m.tube(x, h / 2, z, r, h, col, seg=5)


def visage(m, y, z, e=.05, r=.017):
    """deux petits yeux et des joues : tout mignon"""
    for s in (-1, 1): m.boule(s * e, y, z, r, r * 1.25, r * .6, '#3a2a26', seg=6, lat=4); m.boule(s * e * 1.75, y - r * 1.5, z - .012, r * 1.1, r * .7, r * .5, '#ff9fb0', seg=6, lat=3)


# ------------------------------------------------------------------------------------------------ les cultures (une case, moins de 90 cm)
def buisson(m, fruit, n=6, r=.06, vert=V2, forme=None):
    m.tube(0, .06, 0, .035, .12, '#7a5636', seg=6)
    m.boule(0, .3, 0, .27, .24, .27, vert, seg=9, lat=6); m.boule(.1, .43, -.05, .18, .16, .18, V1, seg=8, lat=5); m.boule(-.13, .38, .07, .15, .13, .15, V1, seg=7, lat=5)
    for i, (x, z, a) in enumerate(tour(n, .25, 20)):
        y = .24 + .13 * (i % 3)
        if forme: forme(m, x, y, z)
        else: m.boule(x * (1.02 if i % 3 < 2 else .8), y, z * (1.02 if i % 3 < 2 else .8), r, r, r, fruit, seg=7, lat=5)
@mod('culture-baie', 'Plant de baies')
def _(m): buisson(m, '#e8506a')
@mod('culture-grande-baie', 'Plant de grandes baies')
def _(m): buisson(m, '#ff7a45', 5, .085)
@mod('culture-tomate', 'Plant de tomates')
def _(m):
    tige(m, 0, -.12, .8, BOIS, .02); buisson(m, '#ee4a3c', 6, .078)
    for x, z, _a in tour(6, .25, 20)[::2]: m.f('cone', (x * 1.02, .33, z * 1.02), (.035, .025, .035), V3, seg=5)
@mod('culture-piment', 'Piments')
def _(m): buisson(m, '', 7, forme=lambda m, x, y, z: (m.f('cone', (x * 1.08, y - .03, z * 1.08), (.034, .16, .034), '#ea3b32', rot=(180, 0, 0), seg=6), m.boule(x * 1.08, y + .05, z * 1.08, .03, .02, .03, V3, seg=5, lat=3)))
@mod('culture-coton', 'Cotonnier')
def _(m): buisson(m, '#ffffff', 6, .085, '#7a9a5a')
@mod('culture-the', 'Théier')
def _(m):
    m.boule(0, .22, 0, .32, .21, .32, V2, seg=9, lat=5); m.boule(0, .32, 0, .24, .15, .24, V1, seg=8, lat=5)
    for x, z, a in tour(6, .2): m.f('sphere', (x, .44, z), (.035, .018, .07), '#b8e87a', rot=(-50, a, 0), seg=5, lat=3)
@mod('culture-aubergine', 'Aubergines')
def _(m): buisson(m, '', 4, forme=lambda m, x, y, z: (m.boule(x * 1.15, y - .02, z * 1.15, .062, .115, .062, '#6b3f8f', seg=8, lat=6), m.boule(x * 1.15, y + .08, z * 1.15, .045, .025, .045, V3, seg=6, lat=3)))
@mod('culture-petit-pois', 'Petits pois')
def _(m):
    for s in (-1, 0, 1): m.tube(s * .2, .36, 0, .014, .72, BOIS, seg=5)
    m.boite(0, .62, 0, .24, .012, .012, BOIS)
    for i in range(7): m.boule(-.2 + .4 * (i * .37 % 1), .14 + .075 * i, .03 * (1 if i % 2 else -1), .1, .07, .07, V1 if i % 2 else V2, seg=6, lat=4)
    for i, (x, y) in enumerate(((-.16, .3), (.12, .42), (-.03, .55), (.2, .22))):
        m.f('sphere', (x, y, .11), (.03, .085, .028), '#a6e27a', rot=(0, 0, 18 if i % 2 else -18), seg=6, lat=5)
def epis(m, n, col, tete, h=.62, r=.17):
    for i in range(n):
        a = i * 2.399; q = r * math.sqrt((i + .5) / n); x, z = q * math.cos(a), q * math.sin(a); k = h * (.88 + .12 * (i % 3) / 2)
        m.tube(x * 1.2, k * .45, z * 1.2, .012, k * .9, col, seg=4, rot=(z * 30, 0, -x * 30)); m.boule(x * 1.55, k, z * 1.55, .034, .095, .034, tete, seg=6, lat=4)
@mod('culture-ble', 'Blé')
def _(m): epis(m, 11, '#d9b45a', '#f4cf6a', r=.22)
@mod('culture-ble-dore', 'Blé doré')
def _(m): epis(m, 11, '#e8b43a', '#ffd84a', r=.22); m.boule(0, .74, 0, .03, .03, .03, '#fff3b0', seg=6, lat=4, lum=.6)
@mod('culture-riz', 'Riz')
def _(m):
    m.tube(0, .05, 0, .4, .02, '#8fc8e0', seg=12); epis(m, 9, '#8fc05a', '#f2e6b8', .5, .22)
@mod('culture-mais', 'Maïs')
def _(m):
    for x, z, h in ((-.15, .05, .8), (.16, -.04, .72)):
        tige(m, x, z, h, V2, .022)
        for i in range(4): m.f('sphere', (x + (.09 if i % 2 else -.09), .2 + i * .13, z), (.13, .02, .035), V1, rot=(0, 0, 40 if i % 2 else -40), seg=6, lat=3)
        m.boule(x + .03, h * .62, z + .06, .055, .12, .055, '#ffd84a', seg=8, lat=6); m.f('cone', (x + .03, h * .5, z + .06), (.07, .12, .07), V3, rot=(180, 0, 0), seg=7); m.boule(x, h, z, .03, .07, .03, '#f0dc9a', seg=5, lat=4)
def racine(m, x, z, col, r=.075, vert=V1, n=4, h=.24, bout=None):
    m.boule(x, .07, z, r, r * .9, r, col, seg=8, lat=5)
    if bout: m.boule(x, .11, z, r * .6, r * .45, r * .6, bout, seg=7, lat=4)
    for i in range(n):
        a = math.radians(360 * i / n + 30); m.f('sphere', (x + .035 * math.sin(a), .12 + h * .5, z + .035 * math.cos(a)), (.028, h * .55, .02), vert, rot=(math.cos(a) * 22, 0, -math.sin(a) * 22), seg=5, lat=4)
def quatre(f):
    for x, z in ((-.18, .16), (.18, .18), (-.16, -.17), (.17, -.15)): f(x, z)
@mod('culture-carotte', 'Carottes')
def _(m): quatre(lambda x, z: racine(m, x, z, '#ff8f3f', h=.3, vert=V3))
@mod('culture-radis', 'Radis')
def _(m): quatre(lambda x, z: racine(m, x, z, '#f0507a', .085, h=.24))
@mod('culture-oignon', 'Oignons')
def _(m): quatre(lambda x, z: racine(m, x, z, '#e0a860', .095, '#7fc06a', 3, .34, '#f0cf94'))
@mod('culture-poireau', 'Poireaux')
def _(m):
    def p(x, z):
        m.tube(x, .13, z, .042, .26, '#f4f6e4', seg=8)
        for s in (-1, 0, 1): m.f('sphere', (x + s * .06, .4, z), (.03, .17, .014), '#5fa86a' if s else '#7fc58a', rot=(0, 0, -s * 24), seg=5, lat=4)
    quatre(p)
@mod('culture-pomme-de-terre', 'Pommes de terre')
def _(m):
    m.boule(0, .22, 0, .25, .17, .25, V2, seg=9, lat=5); m.boule(.08, .31, .03, .15, .11, .15, V1, seg=7, lat=4)
    for x, z in ((-.1, .1), (.12, .02), (.02, -.12)): m.boule(x, .4, z, .035, .025, .035, '#ffffff', seg=6, lat=3); m.boule(x, .425, z, .014, .012, .014, '#ffd45e', seg=5, lat=3)
    for x, z in ((-.24, .2), (.27, .16), (.1, .3)): m.boule(x, .065, z, .08, .06, .065, '#d0a46c', seg=8, lat=5)
def pomme_feuilles(m, col, col2, r=.27, coeur=None):
    """une salade, un chou : des feuilles rondes autour d'un cœur"""
    for n, y, q, c, a0 in ((6, .1, 1, col, 0), (5, .17, .74, col2, 30)):
        for x, z, a in tour(n, r * q * .72, a0): m.f('sphere', (x, y + .05, z), (.13 * q + .02, .14 * q, .035), c, rot=(28, a, 0), seg=7, lat=5)
    m.boule(0, .2, 0, r * .56, r * .56, r * .56, coeur or col2, seg=9, lat=6)
@mod('culture-salade', 'Salade')
def _(m): pomme_feuilles(m, '#7ccb52', '#a6e272', coeur='#c6f090')
@mod('culture-chou-givre', 'Chou givré')
def _(m):
    pomme_feuilles(m, '#8fd0d8', '#b8e8ee', coeur='#e2f8fb')
    for x, z, _a in tour(5, .22, 15): m.boule(x, .27, z, .018, .018, .018, '#ffffff', seg=5, lat=3, lum=.4)
def courge(m, x, z, r, col, col2, n=8, plat=.8):
    for q, zz, a in tour(n, r * .42): m.boule(x + q, r * plat, z + zz, r * .62, r * plat, r * .62, col if round(a / (360 / n)) % 2 else col2, seg=7, lat=6)
    m.tube(x, r * plat * 1.95, z, .028, .1, '#6a8a3a', seg=6, haut=.6, rot=(0, 0, 14))
@mod('culture-citrouille', 'Citrouille')
def _(m):
    courge(m, 0, 0, .27, '#ff9a3f', '#f58a2f')
    for x, z, a in tour(3, .34, 40): m.f('sphere', (x, .07, z), (.1, .02, .1), V2, rot=(-15, a, 0), seg=7, lat=3)
@mod('culture-pasteque', 'Pastèque')
def _(m):
    for i in range(8): m.f('sphere', (0, .22, 0), (.3, .225, .075), '#3f9a4a' if i % 2 else '#8fd46a', rot=(0, i * 22.5, 0), seg=10, lat=7)
    m.tube(0, .46, 0, .02, .07, '#6a8a3a', seg=5)
    for x, z, a in tour(3, .34, 40): m.f('sphere', (x, .07, z), (.1, .02, .1), V2, rot=(-15, a, 0), seg=7, lat=3)
@mod('culture-fraise', 'Fraisier')
def _(m):
    feuilles(m, 6, .06, .03, .15, .095, V2, 25); feuilles(m, 5, .13, .0, .12, .08, V1, 40, 30)
    for i, (x, z, a) in enumerate(tour(5, .25, 25)):
        m.f('cone', (x, .1, z), (.062, .11, .062), '#ff4a5a', rot=(180, 0, 0), seg=8); m.boule(x, .15, z, .06, .035, .06, '#ff5a68', seg=8, lat=4); m.boule(x, .18, z, .045, .012, .045, V3, seg=5, lat=3)
    m.boule(.03, .27, .02, .04, .02, .04, '#ffffff', seg=6, lat=3); m.boule(.03, .285, .02, .016, .012, .016, '#ffd45e', seg=5, lat=3)
@mod('culture-champignon', 'Champignons')
def _(m):
    m.tube(0, .06, 0, .36, .1, BOIS2, seg=10, tex='ecorce', rep=1)
    for x, z, r, h in ((0, .03, .16, .34), (-.2, .1, .1, .22), (.2, -.06, .115, .26), (.08, .24, .075, .18)):
        m.tube(x, h * .5, z, r * .36, h, '#f6ead4', seg=7); m.boule(x, h, z, r, r * .72, r, '#c9855a', seg=9, lat=6)
        for q, zz, _a in tour(3, r * .55, 20): m.boule(x + q, h + r * .56, z + zz, r * .15, r * .1, r * .15, '#fff3dc', seg=5, lat=3)
@mod('culture-tournesol', 'Tournesol')
def _(m):
    tige(m, 0, 0, .66, V2, .028); 
    for s in (-1, 1): m.f('sphere', (s * .13, .3, 0), (.13, .02, .07), V1, rot=(0, 0, s * 28), seg=7, lat=4)
    for i in range(12):
        a = math.radians(30 * i); m.f('sphere', (.17 * math.cos(a), .7 + .17 * math.sin(a), .05), (.09, .038, .02), '#ffd23f' if i % 2 else '#ffbf2e', rot=(0, 0, 30 * i), seg=6, lat=4)
    m.boule(0, .7, .06, .125, .125, .055, '#8a5532', seg=10, lat=6); visage(m, .71, .112, .045, .016)
def fleur(m, x, y, z, r, cols, coeur='#ffe27a', n=6, lum=0):
    for i in range(n):
        a = 360 * i / n; t = math.radians(a); m.f('sphere', (x + r * .62 * math.sin(t), y, z + r * .62 * math.cos(t)), (r * .34, r * .13, r * .52), cols[i % len(cols)], rot=(-18, a, 0), seg=6, lat=4, lum=lum)
    m.boule(x, y + r * .08, z, r * .3, r * .2, r * .3, coeur, seg=7, lat=4, lum=lum)
@mod('culture-fleur-caline', 'Fleurs câlines')
def _(m):
    feuilles(m, 5, .05, .02, .16, .06, V1, 25)
    for x, z, h in ((0, 0, .46), (-.19, .1, .3), (.18, .12, .34)): tige(m, x, z, h); fleur(m, x, h + .02, z, .13, ['#ff9ccf', '#ffb8dc'])
    m.coeur(0, .6, 0, .055, '#ff6fa0', lum=.3)
@mod('culture-fruit-etoile', 'Plante à étoiles')
def _(m):
    m.boule(0, .26, 0, .22, .18, .22, '#4f8fa0', seg=9, lat=5); m.boule(-.06, .38, .02, .15, .12, .15, '#6fb0b8', seg=8, lat=5)
    for x, y, z in ((-.2, .32, .16), (.22, .28, .12), (.02, .56, .06), (.1, .2, .26)):
        for i in range(5): t = math.radians(72 * i); m.f('cone', (x + .05 * math.sin(t), y + .05 * math.cos(t), z), (.036, .08, .024), '#ffe05a', rot=(0, 0, -72 * i), seg=5, lum=.75)
        m.boule(x, y, z, .042, .042, .03, '#fff0a0', seg=6, lat=4, lum=.75)
@mod('culture-fruit-lune', 'Plante de lune')
def _(m):
    feuilles(m, 6, .06, .02, .2, .07, '#6a78b8', 32)
    for x, z, h in ((-.14, .05, .5), (.16, .08, .4), (.02, -.14, .62)):
        tige(m, x, z, h, '#56649c')
        for i in range(5): t = math.radians(-60 + 30 * i); m.boule(x + .055 - .085 * math.cos(t), h + .085 * math.sin(t), z, .03 if abs(i - 2) < 2 else .018, .03 if abs(i - 2) < 2 else .02, .03 if abs(i - 2) < 2 else .02, '#e6ecff', seg=6, lat=4, lum=.7)
@mod('culture-fleur-arc-en-ciel', 'Fleur arc-en-ciel')
def _(m):
    feuilles(m, 6, .05, .02, .2, .07, V1, 25); tige(m, 0, 0, .52, V2, .026)
    fleur(m, 0, .54, 0, .27, ['#ff7a8a', '#ffb45a', '#ffe66a', '#8fe07a', '#7ac8ff', '#c79aff'], '#ffffff', 6, .3); fleur(m, 0, .6, 0, .16, ['#ffb8c4', '#ffe6a8', '#c8f0b8', '#b8e4ff', '#e2ccff'], '#fff6c8', 5, .3)


# ------------------------------------------------------------------------------------------------ l'élevage
def pattes(m, dx, dz, h, r, col, sabot=None):
    for x in (-dx, dx):
        for z in (-dz, dz): m.tube(x, h / 2, z, r, h, col, seg=7); m.tube(x, .025, z, r * 1.12, .05, sabot or col, seg=7)
@mod('animal-poule', 'Poule', traversable=True)
def _(m):
    m.boule(0, .2, 0, .15, .14, .17, '#fffaf0', seg=10, lat=7); m.boule(0, .34, .1, .095, .095, .09, '#fffaf0', seg=9, lat=6)
    for x, z, h in ((0, .12, .045), (0, .06, .04)): m.boule(x, .435, z, .022, h, .03, '#f0504a', seg=6, lat=4)
    m.f('cone', (0, .33, .205), (.028, .05, .022), '#ffb03a', rot=(90, 0, 0), seg=6); m.boule(0, .285, .175, .018, .028, .014, '#f0504a', seg=5, lat=4); visage(m, .355, .18, .04, .014)
    for s in (-1, 1): m.f('sphere', (s * .145, .2, -.01), (.03, .075, .1), '#f3e4cc', rot=(12, 0, 0), seg=7, lat=5); m.tube(s * .055, .035, .02, .012, .07, '#ffb03a', seg=5); m.boite(s * .055, .008, .04, .03, .008, .035, '#ffb03a')
    for i in (-1, 0, 1): m.f('sphere', (i * .035, .28, -.17), (.03, .085, .03), '#f3e4cc', rot=(-35, 0, 0), seg=6, lat=4)
@mod('animal-mouton', 'Mouton', traversable=True)
def _(m):
    pattes(m, .1, .13, .16, .035, '#5a4840')
    m.boule(0, .3, 0, .19, .17, .24, '#fff6e8', seg=10, lat=7)
    for x, z, a in tour(7, .17): m.boule(x, .31, z * 1.25, .1, .1, .1, '#fffaf0', seg=7, lat=5)
    for x, z, a in tour(4, .09, 45): m.boule(x, .43, z * 1.3, .09, .075, .09, '#fffaf0', seg=7, lat=5)
    m.boule(0, .37, .28, .1, .105, .1, '#6a564c', seg=9, lat=6); m.boule(0, .465, .25, .085, .05, .07, '#fffaf0', seg=8, lat=5)
    for s in (-1, 1): m.f('sphere', (s * .12, .385, .25), (.055, .025, .035), '#5a4840', rot=(0, 0, -s * 18), seg=6, lat=4); m.boule(s * .042, .385, .37, .022, .026, .014, '#ffffff', seg=6, lat=4); m.boule(s * .042, .385, .38, .012, .016, .01, '#2a2020', seg=5, lat=4)
    m.boule(0, .335, .375, .02, .013, .01, '#ff9fb0', seg=5, lat=3); m.boule(0, .32, -.29, .045, .05, .045, '#fffaf0', seg=6, lat=4)
@mod('animal-vache', 'Vache', traversable=True)
def _(m):
    pattes(m, .13, .18, .2, .05, '#fffaf0', '#6a564c')
    m.boule(0, .38, 0, .22, .2, .32, '#fffaf0', seg=11, lat=8)
    for x, y, z, r in ((.15, .44, .05, .11), (-.16, .4, -.12, .12), (.06, .5, -.18, .1)): m.boule(x, y, z, r * .85, r, r, '#7a5a48', seg=8, lat=5)
    m.boule(0, .54, .32, .15, .14, .135, '#fffaf0', seg=10, lat=7); m.boule(.07, .59, .33, .085, .09, .09, '#7a5a48', seg=8, lat=5); m.boule(0, .49, .42, .105, .07, .06, '#ffc0b8', seg=9, lat=5)
    for s in (-1, 1):
        m.f('sphere', (s * .175, .57, .29), (.065, .03, .04), '#7a5a48', rot=(0, 0, -s * 15), seg=6, lat=4); m.f('cone', (s * .08, .69, .29), (.026, .07, .026), '#f4e2c0', seg=6); m.boule(s * .035, .495, .475, .011, .014, .008, '#c97a78', seg=5, lat=3)
        m.boule(s * .06, .575, .445, .018, .024, .012, '#3a2a26', seg=6, lat=4)
    m.boule(0, .2, -.1, .07, .05, .08, '#ffb8b8', seg=7, lat=4); m.f('cylindre', (0, .4, -.33), (.014, .26, .014), '#fffaf0', rot=(14, 0, 0), seg=5); m.boule(0, .27, -.365, .032, .045, .032, '#7a5a48', seg=6, lat=4)
    m.boite(0, .43, .3, .1, .014, .1, '#e0533d'); m.boule(0, .39, .4, .034, .036, .034, '#f2c14e', seg=7, lat=5)
@mod('animal-chevre', 'Chèvre', traversable=True)
def _(m):
    pattes(m, .09, .13, .2, .032, '#e8d4b8', '#5a4840'); m.boule(0, .32, 0, .15, .15, .23, '#f2e2c8', seg=10, lat=7); m.boule(0, .36, -.02, .12, .13, .18, '#c99a6a', seg=9, lat=6)
    m.boule(0, .49, .24, .1, .11, .11, '#f2e2c8', seg=9, lat=6); m.boule(0, .45, .33, .06, .05, .05, '#fff6e8', seg=7, lat=5); m.f('cone', (0, .37, .32), (.03, .08, .02), '#fff6e8', rot=(180, 0, 0), seg=6)
    for s in (-1, 1): m.f('cone', (s * .05, .62, .2), (.024, .13, .024), '#8a7a6a', rot=(-25, 0, 0), seg=6); m.f('sphere', (s * .12, .5, .22), (.055, .02, .032), '#c99a6a', rot=(0, 0, -s * 25), seg=6, lat=4); m.boule(s * .045, .515, .335, .014, .02, .01, '#3a2a26', seg=6, lat=4)
    m.f('cone', (0, .44, -.24), (.03, .09, .03), '#f2e2c8', rot=(-35, 0, 0), seg=6)
@mod('animal-lapin', 'Lapin', traversable=True)
def _(m):
    m.boule(0, .15, -.02, .12, .13, .15, '#f0dcc4', seg=9, lat=6); m.boule(0, .29, .08, .1, .095, .095, '#f0dcc4', seg=9, lat=6); m.boule(0, .16, -.17, .05, .05, .05, '#ffffff', seg=7, lat=5); visage(m, .305, .163, .04, .015); m.boule(0, .28, .175, .013, .01, .008, '#ff8fa0', seg=5, lat=3)
    for s in (-1, 1): m.f('sphere', (s * .045, .45, .05), (.03, .1, .02), '#f0dcc4', rot=(0, 0, -s * 10), seg=7, lat=5); m.f('sphere', (s * .046, .45, .064), (.016, .07, .012), '#ffc0c8', rot=(0, 0, -s * 10), seg=6, lat=4); m.boule(s * .07, .03, .07, .035, .03, .055, '#fff3e4', seg=6, lat=4)


# ------------------------------------------------------------------------------------------------ le verger (fruits à part : le jeu les montre quand ils sont mûrs)
def arbre(m, vert, vert2, tronc='#9a6b45', h=.75, r=.5):
    m.tube(0, h / 2, 0, .1, h, tronc, seg=8, bas=1.35, haut=.8, tex='ecorce', rep=1)
    for x, z, a in tour(3, .13, 20): m.boule(x, .04, z, .08, .05, .08, tronc, seg=6, lat=4)
    y = h + r * .62; m.boule(0, y, 0, r, r * .84, r, vert, seg=11, lat=8)
    for i, (x, z, a) in enumerate(tour(5, r * .62, 15)): m.boule(x, y - .06 + .07 * (i % 2), z, r * .56, r * .5, r * .56, vert2 if i % 2 else vert, seg=9, lat=6)
    m.boule(.05, y + r * .55, -.03, r * .62, r * .5, r * .62, vert2, seg=9, lat=6)
def fruits(m, f, n=9, h=.75, r=.5):
    for i in range(n):
        a = math.radians(i * 137.5); v = -.35 + 1.05 * (i + .5) / n; q = r * 1.04 * math.sqrt(max(.1, 1 - v * v * .8)); f(q * math.sin(a), h + r * .62 + v * r * .72, q * math.cos(a), i)
FRUITIERS = {'pommier': ('Pommier', '#6cbf52', '#8ad466', '#9a6b45'), 'cerisier': ('Cerisier à fruits', '#7cc06a', '#a2d884', '#8a5548'), 'citronnier': ('Citronnier', '#4fa85a', '#74c46a', '#a87c50'), 'noisetier': ('Noisetier', '#8fae4a', '#aec862', '#8a6a48')}
for _id, (_n, _a, _b, _t) in FRUITIERS.items(): MOD['verger-' + _id] = (_n, (lambda a, b, t: lambda m: arbre(m, a, b, t))(_a, _b, _t), {})
@mod('fruit-pommier', 'Pommes (sur le pommier)', traversable=True)
def _(m): fruits(m, lambda x, y, z, i: (m.boule(x, y, z, .075, .07, .075, '#f0504a' if i % 3 else '#ff7a5a', seg=8, lat=5), m.tube(x, y + .075, z, .01, .04, FONCE, seg=4)))
@mod('fruit-cerisier', 'Cerises (sur le cerisier)', traversable=True)
def _(m): fruits(m, lambda x, y, z, i: [m.boule(x + s * .035, y, z, .045, .045, .045, '#d8304a', seg=7, lat=5) for s in (-1, 1)], 10)
@mod('fruit-citronnier', 'Citrons (sur le citronnier)', traversable=True)
def _(m): fruits(m, lambda x, y, z, i: m.boule(x, y, z, .06, .08, .06, '#ffe04a', seg=8, lat=6))
@mod('fruit-noisetier', 'Noisettes (sur le noisetier)', traversable=True)
def _(m): fruits(m, lambda x, y, z, i: (m.boule(x, y, z, .05, .055, .05, '#b8794a', seg=7, lat=5), m.boule(x, y + .03, z, .058, .035, .058, '#a6cc6a', seg=6, lat=4)), 11)
@mod('verger-trou', 'Trou pour un arbre fruitier', traversable=True)
def _(m):
    for x, z, a in tour(9, .36): m.boule(x, .04, z, .085, .055, .07, '#e2d5c0' if int(a) % 80 else '#cfc3b0', seg=6, lat=4)
    m.tube(0, .025, 0, .33, .05, '#7a5232', seg=12)
@mod('verger-jeune', 'Jeune arbre fruitier')
def _(m):
    m.tube(0, .025, 0, .33, .05, '#7a5232', seg=12); m.tube(.13, .3, 0, .02, .6, BOIS, seg=5); m.tube(0, .22, 0, .028, .44, '#9a6b45', seg=6)
    m.boule(0, .52, 0, .18, .16, .18, V1, seg=8, lat=6); m.boule(.07, .63, .02, .12, .11, .12, V3, seg=7, lat=5); m.boite(.065, .3, 0, .07, .015, .03, '#ff9fb8')


# ------------------------------------------------------------------------------------------------ les objets de la ferme
@mod('ferme-ruche', 'Ruche (ferme)')
def _(m):
    for x in (-.2, .2):
        for z in (-.15, .15): m.tube(x, .08, z, .035, .16, BOIS2, seg=6)
    m.boite(0, .18, 0, .3, .03, .24, BOIS, tex='planches')
    for i, (r, y) in enumerate(((.26, .28), (.27, .4), (.235, .51), (.17, .61), (.09, .68))): m.boule(0, y, 0, r, .085, r, '#f4c65a' if i % 2 else '#eab54a', seg=11, lat=5)
    m.tube(0, .33, .23, .055, .06, FONCE, seg=9, rot=(80, 0, 0)); visage(m, .47, .25, .06, .018)
@mod('ferme-abeille', 'Abeille (ferme)', traversable=True)
def _(m):
    m.boule(0, 0, 0, .035, .034, .05, '#ffd23f', seg=7, lat=5); m.boule(0, 0, -.012, .037, .036, .012, '#4a3428', seg=7, lat=4); m.boule(0, .002, .045, .024, .024, .02, '#4a3428', seg=6, lat=4)
    for s in (-1, 1): m.f('sphere', (s * .035, .038, 0), (.034, .006, .02), '#eaf6ff', rot=(0, 0, s * 25), seg=6, lat=3)
@mod('ferme-epouvantail', 'Épouvantail')
def _(m):
    m.tube(0, .45, 0, .035, .9, BOIS, seg=6); m.tube(0, .72, 0, .028, .95, BOIS, seg=6, rot=(0, 0, 90))
    m.boule(0, .58, 0, .17, .2, .13, '#6f9ad0', seg=9, lat=6, tex='plaid', rep=1); m.boite(.05, .5, .125, .05, .05, .012, '#ffd45e')
    for s in (-1, 1):
        m.tube(s * .27, .72, 0, .07, .26, '#6f9ad0', seg=8, rot=(0, 0, 90), tex='plaid', rep=1)
        for k in (-1, 0, 1): m.tube(s * .45, .72 + k * .03, 0, .013, .12, '#f0cf6a', seg=4, rot=(0, 0, 90 + k * 14))
    m.boule(0, .97, 0, .16, .15, .15, '#f2dcae', seg=10, lat=7, tex='tissu', rep=1); visage(m, .985, .145, .06, .02); m.boite(0, .92, .148, .035, .007, .006, FONCE)
    m.tube(0, 1.08, 0, .26, .03, '#e8c064', seg=12); m.f('cone', (0, 1.2, 0), (.15, .24, .15), '#e8c064', seg=10); m.tube(0, 1.11, 0, .155, .04, '#e0533d', seg=10)
    m.boule(0, .8, .06, .12, .05, .09, '#e0533d', seg=8, lat=4)
@mod('outil-houe', 'Outil : houe', traversable=True)
def _(m):
    m.tube(0, .28, 0, .026, .86, BOIS, seg=7, bas=1, tex='bois', rep=1); m.boule(0, -.16, 0, .034, .03, .034, '#e8642c', seg=7, lat=4); m.boite(0, .69, .01, .034, .045, .045, '#e8642c')
    m.boite(0, .7, .085, .02, .022, .06, '#cfd8e2'); m.boite(0, .635, .15, .085, .075, .014, '#cfd8e2', rot=(-12, 0, 0)); m.boite(0, .555, .166, .088, .016, .01, '#eef4fa', rot=(-12, 0, 0))
@mod('ferme-panier', 'Panier de récolte')
def _(m):
    m.tube(0, .15, 0, .26, .28, '#d8a868', seg=12, bas=.82, tex='osier', rep=2); m.tube(0, .29, 0, .285, .045, '#b9814e', seg=12); 
    for i in range(7): t = math.radians(-78 + 26 * i); m.boule(.25 * math.sin(t), .3 + .22 * math.cos(t), 0, .035, .035, .03, '#b9814e', seg=6, lat=4)
@mod('ferme-panier-plein', 'Légumes du panier', traversable=True)
def _(m):
    for x, y, z, r, c in ((-.1, .32, .06, .09, '#ee4a3c'), (.1, .33, .08, .085, '#ff9a3f'), (0, .34, -.1, .1, '#a6e272'), (.12, .32, -.08, .075, '#6b3f8f'), (-.12, .33, -.08, .07, '#ffd84a')): m.boule(x, y, z, r, r, r, c, seg=8, lat=5)
@mod('ferme-mangeoire', 'Mangeoire')
def _(m):
    for s in (-1, 1): m.boite(s * .36, .12, 0, .03, .12, .18, BOIS2, tex='planches')
    m.boite(0, .18, .17, .38, .08, .02, BOIS, tex='planches'); m.boite(0, .18, -.17, .38, .08, .02, BOIS, tex='planches'); m.boite(0, .12, 0, .38, .02, .17, BOIS)
@mod('ferme-foin', 'Foin de la mangeoire', traversable=True)
def _(m):
    for i in range(6): m.boule(-.28 + i * .112, .24, .04 * (1 if i % 2 else -1), .09, .07, .1, '#ecc75e' if i % 2 else '#f6d97a', seg=7, lat=4)
@mod('ferme-tableau', 'Tableau de la ferme')
def _(m):
    for s in (-1, 1): m.tube(s * .38, .45, 0, .045, .9, BOIS2, seg=7, tex='bois-doux')
    m.boite(0, .66, 0, .42, .25, .03, BOIS, tex='planches', rep=1); m.boite(0, .66, .035, .36, .2, .008, '#fff3dc')
    m.toit(.5, .16, .95, '#e8795a', pentes=(38,), pas=.2, nez=False, ep=.025, rive=CREME, epf=.03)
    for x, y, c in ((-.2, .74, '#ff8f3f'), (0, .72, '#6cbf52'), (.2, .74, '#f0507a'), (-.12, .57, '#ffd84a'), (.12, .57, '#6b3f8f')): m.boule(x, y, .045, .045, .045, .012, c, seg=8, lat=4)
@mod('ferme-concours', 'Stand du concours')
def _(m):
    for s in (-1, 1):
        for z in (-.25, .25): m.tube(s * .42, .6, z, .03, 1.2, CREME, seg=6)
    m.boite(0, .3, .05, .44, .26, .28, BOIS, tex='planches', rep=1); m.boite(0, .58, .05, .5, .03, .33, CREME, tex='bois-doux'); m.auvent(0, -.25, 1.24, .5, .55, '#ff8fa0')
    courge(m, -.22, .1, .1, '#ff9a3f', '#f58a2f', 7); m.formes[-8:] = [dict(f, pos=[f['pos'][0], round(f['pos'][1] + .6, 3), f['pos'][2]]) for f in m.formes[-8:]]
    m.tube(.2, .68, .1, .05, .12, '#f2c14e', seg=8, bas=.6); m.boule(.2, .77, .1, .075, .07, .075, '#f7cf5e', seg=9, lat=6); m.tube(0, .4, .34, .11, .02, '#5a9ae0', seg=12, rot=(90, 0, 0)); m.tube(0, .4, .355, .07, .02, '#fff3dc', seg=12, rot=(90, 0, 0))
    for s in (-1, 1): m.boite(s * .05, .27, .345, .035, .08, .008, '#5a9ae0', rot=(0, 0, s * 14))
@mod('ferme-niche', 'Cabane des aidants')
def _(m):
    m.boite(0, .06, 0, .46, .06, .42, PIERRE, tex='pierres-rondes'); m.murs(.4, .34, .1, .56, '#ffe6d0', tex='planches'); m.toit(.52, .48, .55, '#6fae7c', pentes=(44, 34), pas=.33, nez=False, ep=.035, pignon=('#ffe6d0', 'planches', .34, .1), epf=.05)
    m.tube(0, .3, .335, .17, .04, FONCE, seg=14, rot=(90, 0, 0)); m.boite(0, .2, .34, .17, .1, .02, FONCE); m.coeur(0, .62, .36, .06, '#ff8fa8')
@mod('ferme-nuisible', 'Petit nuisible (chenille gourmande)', traversable=True)
def _(m):
    for i in range(4): m.boule(-.02, .05 + .015 * math.sin(i * 1.6), -.16 + i * .09, .05, .05, .05, '#b8d84a' if i % 2 else '#9ac23a', seg=7, lat=5)
    m.boule(0, .085, .19, .068, .068, .064, '#c6e25a', seg=8, lat=6); visage(m, .1, .245, .032, .015)
    for s in (-1, 1): m.tube(s * .03, .165, .19, .007, .06, '#5a7a2a', seg=4, rot=(0, 0, -s * 15)); m.boule(s * .038, .2, .19, .015, .015, .015, '#ff8f5a', seg=5, lat=4)
@mod('ferme-serre', 'Cloche de chaleur (serre)', traversable=True)
def _(m):
    for s in (-1, 1): m.boite(0, .03, s * .44, .46, .03, .02, CREME); m.boite(s * .44, .03, 0, .02, .03, .46, CREME)
    for k in (-1, 1):
        q = [(-.42 * math.cos(math.radians(30 * i)), .04 + .62 * math.sin(math.radians(30 * i))) for i in range(7)]
        for (x0, y0), (x1, y1) in zip(q, q[1:]): m.boite((x0 + x1) / 2, (y0 + y1) / 2, k * .4, math.hypot(x1 - x0, y1 - y0) / 2 + .012, .022, .022, '#fff8ea', rot=(0, 0, math.degrees(math.atan2(y1 - y0, x1 - x0))))
    for x, y in ((0, .66), (-.36, .35), (.36, .35)): m.boite(x, y, 0, .02, .02, .4, '#fff8ea')
    m.boule(0, .7, .4, .05, .05, .04, '#ff9f5a', seg=7, lat=5, lum=.6)


@mod('grange', 'Grange (bâtiment)', batiment=True)
def _(m):
    W, D = 1.2, 1.05; m.socle(W, D, .16); m.murs(W, D, .14, 1.35, '#e0705a', tex='planches', rep=1, coin=CREME); m.colombages(W, D, .14, 1.35, CREME)
    m.toit(W + .16, 1.42, 1.3, '#7a6a78', pentes=(56, 40, 26), pas=.6, sens='z', pignon=('#e0705a', 'planches', W, .2), guirlande=True)
    m.porte(0, .14, D, w=.46, h=.98, col='#fff3dc', cadre=BOIS2, ronde=False, verre=False)
    for s in (-1, 1): m.boite(0, .62, D + .155, .035, .5, .012, '#e0705a', rot=(0, 0, s * 42), anim='ouvre', pivot=(-.46, 0, D + .12), axe='y', angle=-105, rayon=2.2)
    m.fenetre(0, 1.78, D + .02, .2, .2, ronde=True); m.enseigne(.85, 1.7, D + .1)
    for x, z in ((-1.18, 1.22), (-.98, 1.36)): m.tube(x, .15, z, .15, .26, '#f0cf6a', seg=10, rot=(90, 0, 0)); m.tube(x, .15, z, .155, .03, '#c98a4a', seg=10, rot=(90, 0, 0))
    m.tonneau(1.18, 1.28)


def modeles(noms=()):
    ch = os.path.join(CONTENU, 'decors3d.json'); j = lire_json(ch); tri = 0
    for nom, (titre, f, k) in MOD.items():
        if noms and nom not in noms: continue
        m = Modele(); f(m)
        t = sum({'boite': 12, 'prisme': 8, 'cone': 2 * q.get('seg', 8), 'cylindre': 4 * q.get('seg', 8), 'sphere': 2 * q.get('seg', 8) * (q.get('lat', 5) - 1)}[q['forme']] for q in m.formes); print('%-26s %3d formes %5d triangles' % (nom, len(m.formes), t)); tri += t
        poser(j, 'decors', 'nom', {'nom': nom, 'titre': titre, **k, 'seulJSON': True, **m.plus, 'formes': m.formes})
    ecrire_json(ch, j)


# ------------------------------------------------------------------------------------------------ les objets
def _pl(id, nom, minutes, prixg, prix, q, saisons, couleur, texte, nomg=None, **k): return dict(id=id, nom=nom, minutes=minutes, prixg=prixg, prix=prix, q=q, saisons=saisons, couleur=couleur, texte=texte, nomg=nomg or 'Graines : ' + nom.lower(), **k)
PLANTES = [
    _pl('ble', 'Blé', 25, 40, 25, 4, ['printemps', 'ete', 'automne'], '#f4cf6a', 'Des épis bien mûrs, prêts pour le moulin.', aussi='foin'),
    _pl('salade', 'Salade', 15, 45, 30, 2, ['printemps', 'ete'], '#a6e272', 'Une salade croquante et toute fraîche.'),
    _pl('radis', 'Radis', 12, 35, 22, 4, ['printemps', 'automne'], '#f0507a', 'De petits radis roses qui croquent.'),
    _pl('oignon', 'Oignon', 30, 45, 25, 3, ['printemps', 'ete', 'automne'], '#e0a860', 'Un oignon doré. Il fait un peu pleurer.'),
    _pl('petit-pois', 'Petits pois', 28, 50, 28, 4, ['printemps'], '#a6e27a', 'Des petits pois sucrés dans leur cosse.'),
    _pl('aubergine', 'Aubergine', 40, 70, 40, 3, ['ete', 'automne'], '#6b3f8f', 'Une aubergine brillante et joufflue.'),
    _pl('poireau', 'Poireau', 45, 60, 35, 3, ['automne', 'hiver'], '#7fc58a', 'Un grand poireau, parfait pour la soupe.'),
    _pl('tournesol', 'Tournesol', 45, 80, 45, 2, ['ete'], '#ffd23f', 'Une grande fleur souriante. Les abeilles l\'adorent.'),
    _pl('fruit-etoile', 'Fruit étoile', 90, 0, 300, 1, [], '#ffe05a', 'Un fruit rare en forme d\'étoile, qui brille la nuit.', nomg='Graine étoilée', rare=True),
    _pl('fruit-lune', 'Fruit de lune', 100, 0, 350, 1, ['automne', 'hiver'], '#e6ecff', 'Un fruit rare en croissant de lune, doux et frais.', nomg='Graine de lune', rare=True),
    _pl('fleur-arc-en-ciel', 'Fleur arc-en-ciel', 120, 0, 500, 1, ['printemps', 'ete'], '#ff9ccf', 'Une fleur très rare : chaque pétale a sa couleur.', nomg='Graine arc-en-ciel', rare=True)]
ARBRES = [  # id, nom, fruit, nom du fruit, prix du plant, prix du fruit, quantité, heures de pousse, heures entre deux récoltes, saisons
    ('pommier', 'Pommier', 'pomme', 'Pomme', 600, 30, 4, 24, 12, ['ete', 'automne'], 'Une pomme rouge et brillante.'),
    ('cerisier', 'Cerisier', 'cerise', 'Cerises', 700, 35, 5, 24, 12, ['printemps', 'ete'], 'Des cerises sucrées, toujours par deux.'),
    ('citronnier', 'Citronnier', 'citron', 'Citron', 800, 35, 3, 30, 12, ['hiver', 'printemps'], 'Un citron plein de soleil.'),
    ('noisetier', 'Noisetier', 'noisette', 'Noisettes', 650, 35, 5, 24, 14, ['automne', 'hiver'], 'Une poignée de noisettes à croquer.')]
SN = {'printemps': 'printemps', 'ete': 'été', 'automne': 'automne', 'hiver': 'hiver'}


def objets():
    ch = os.path.join(CONTENU, 'objets.json'); j = lire_json(ch); L = []
    a = lambda id, nom, type, prix, d: L.append({'id': id, 'nom': nom, 'type': type, 'prix': prix, 'description': d, 'seul3d': True})
    for p in PLANTES:
        a('graine-' + p['id'], p['nomg'], 'graine', p['prixg'], ('Une graine rare, trouvée en explorant ou après un combat. ' if p.get('rare') else '') + 'À planter au potager (%s) : donne %s.' % (', '.join(SN[s] for s in p['saisons']) or 'toute l\'année', p['nom'].lower()))
        a(p['id'], p['nom'], 'ingredient', p['prix'], p['texte'])
    for id, nom, f, nf, pp, pf, *_x, d in ARBRES:
        a('plant-' + id, 'Jeune ' + nom.lower(), 'graine', pp, 'Un petit arbre à planter au verger de la ferme : il donne %s, saison après saison.' % nf.lower()); a(f, nf, 'ingredient', pf, d)
    a('lait', 'Lait frais', 'ingredient', 45, 'Du lait tout frais de la ferme.'); a('foin', 'Foin', 'ingredient', 10, 'Le repas préféré des animaux de la ferme : à mettre dans la mangeoire.')
    a('legume-dore', 'Légume doré', 'ingredient', 400, 'Une récolte rarissime, toute dorée ! Le jury du concours du village va adorer.'); a('legume-geant', 'Légume géant', 'ingredient', 250, 'Si gros qu\'il faut les deux bras ! Parfait pour le concours du village.')
    ids = {o['id'] for o in L}; vieux = {o['id']: o for o in j['objets'] if o['id'] in ids}; j['objets'] = [o for o in j['objets'] if o['id'] not in ids]
    i = [o['id'] for o in j['objets']].index('cerise-givree') + 1; j['objets'][i:i] = [vieux.get(o['id'], o) for o in L]
    with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(j, ensure_ascii=False, indent=1) + '\n')
    print(len(L), 'objets de la ferme')


# ------------------------------------------------------------------------------------------------ les réglages (atelier → Ferme)
def reglages():
    r = {'_aide': 'La ferme (source/ferme.h) : tout se règle dans l\'atelier → Ferme. Les plantes du départ viennent de jardin.json ; celles d\'ici s\'y ajoutent (même id : elles la remplacent).',
        'actif': True, 'vitesse': 100, 'vente': 100,
        'acces': {'carte': 'ranch', 'x': 12, 'y': 11, 'arriveeX': 13, 'arriveeY': 1},
        'potager': {'parcellesDepart': 6, 'parcellesParLot': 6, 'parcellesMax': 30, 'prix': [1500, 4000, 9000, 18000], 'labourer': True, 'geante': 4, 'doree': 3, 'geanteFois': 4},
        'plantes': [{k: v for k, v in dict(id=p['id'], aussi=p.get('aussi'), nom=p['nom'], graine='graine-' + p['id'], recolte=p['id'], quantite=p['q'], minutes=p['minutes'], couleur=p['couleur'], saisons=p['saisons'], rare=p.get('rare', False))  .items() if v or k not in ('rare', 'aussi')} for p in PLANTES] + [
            # deux plantes de jardin.json (copie d'Animone 2D) qui donnent plus à la ferme : sinon la récolte vaut moins que la graine
            dict(id='citrouille', nom='Citrouille', graine='graine-citrouille', recolte='citrouille', quantite=2, minutes=60, couleur='#ff9a3a', saisons=['automne']),
            dict(id='pasteque', nom='Pastèque', graine='graine-pasteque', recolte='pasteque', quantite=2, minutes=55, couleur='#3f9a42', saisons=['ete'])],
        'nuisibles': {'actif': True, 'chance': 12}, 'epouvantail': {'prix': 1200, 'protege': 80},
        'aides': {'places': 6, 'casesParAide': 6, 'pousse': 25, 'roles': [{'type': 'onde', 'role': 'arrose'}, {'type': 'givre', 'role': 'arrose'}, {'type': 'flamme', 'role': 'chauffe'}, {'type': 'lumiere', 'role': 'chauffe'}, {'type': 'feuille', 'role': 'pousse'}, {'type': 'brise', 'role': 'chasse'}, {'type': 'ombre', 'role': 'chasse'}, {'type': 'etincelle', 'role': 'chasse'}, {'type': 'caillou', 'role': 'laboure'}, {'type': 'metal', 'role': 'laboure'}, {'type': 'douceur', 'role': 'recolte'}]},
        'verger': {'arbres': [dict(id=a[0], nom=a[1], plant='plant-' + a[0], fruit=a[2], quantite=a[6], heuresPousse=a[7], heuresFruits=a[8], modele='verger-' + a[0], fruits='fruit-' + a[0], saisons=a[9]) for a in ARBRES]},
        'ruches': {'prix': 900, 'objet': 'miel-dore', 'heures': 6, 'plafond': 4, 'fleurs': 50},
        'elevage': {'places': 8, 'nourriture': 'foin', 'heuresRepas': 24, 'animaux': [
            dict(id='poule', nom='Poule', noms=['Cocotte', 'Plumette', 'Noisette', 'Caramel'], prix=500, donne='oeuf-moelleux', quantite=1, heures=4, taille=100, cri='Cot cot !'),
            dict(id='mouton', nom='Mouton', noms=['Bouclette', 'Nuage', 'Flocon', 'Guimauve'], prix=1500, donne='laine-douce', quantite=1, heures=8, taille=100, cri='Bêêê !'),
            dict(id='vache', nom='Vache', noms=['Marguerite', 'Pâquerette', 'Biscotte', 'Violette'], prix=2500, donne='lait', quantite=2, heures=8, taille=100, cri='Meuh !'),
            dict(id='chevre', nom='Chèvre', noms=['Biquette', 'Cabriole', 'Pirouette', 'Câline'], prix=1800, donne='lait', quantite=1, heures=6, taille=100, cri='Mêêê !')]},
        'grainesRares': [{'graine': 'graine-fruit-etoile', 'combat': 2, 'exploration': 8}, {'graine': 'graine-fruit-lune', 'combat': 1.5, 'exploration': 6}, {'graine': 'graine-fleur-arc-en-ciel', 'combat': 1, 'exploration': 3}],
        'concours': {'jours': 7, 'jury': ['Mamie Lilas', 'Oncle Théo', 'Capucine'], 'candidats': ['Gaspard', 'Rosalie', 'Marcelin', 'Odette', 'Barnabé', 'Clémentine'],
            'prix': [{'argent': 2000, 'objet': 'graine-fleur-arc-en-ciel', 'nombre': 1}, {'argent': 1000, 'objet': 'graine-fruit-lune', 'nombre': 1}, {'argent': 500, 'objet': 'graine-fruit-etoile', 'nombre': 1}], 'participation': 100}}
    ch = os.path.join(CONTENU, 'ferme3d.json')
    if os.path.exists(ch) and '--neuf' not in sys.argv: return
    with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(r, ensure_ascii=False, indent=1) + '\n')
    print('ferme3d.json écrit')


# ------------------------------------------------------------------------------------------------ la carte
def carte():
    ch = os.path.join(CONTENU, 'cartes', 'ferme.json')
    if os.path.exists(ch) and '--neuf' not in sys.argv: return
    L, H = 26, 20; sol = [['.'] * L for _ in range(H)]; dec = {}
    def s(x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): sol[y][x] = c
    def d(t, *cases):
        for x, y in cases: dec[(x, y)] = t
    d('arbre', *[(x, y) for x in range(L) for y in range(H) if (x in (0, L - 1) or y in (0, H - 1)) and (x, y) != (13, 0)])
    s(13, 0, 13, 13, '='); s(5, 6, 20, 6, '='); s(6, 5, 6, 6, '='); s(19, 5, 19, 6, '='); s(3, 10, 13, 10, '='); s(13, 13, 14, 13, '=')
    s(3, 15, 6, 17, '~'); sol[15][3] = sol[17][6] = '.'
    for x, y in ((8, 15), (9, 16), (10, 15), (8, 17), (2, 13), (3, 13), (21, 6), (22, 6), (23, 11), (17, 13)): sol[y][x] = ','
    haies = [(14, y) for y in range(14, 19)] + [(x, 14) for x in range(15, 25)] + [(24, y) for y in range(15, 19)] + [(x, 18) for x in range(15, 24)]
    d('barriere-blanche', *[p for p in haies if p != (14, 16)])
    d('buisson', (3, 5), (9, 5), (22, 5), (1, 8), (1, 12)); d('fleurs-roses', (4, 6), (8, 5), (2, 9), (12, 5)); d('fleurs-jaunes', (9, 14), (11, 17), (16, 6), (2, 14)); d('fleurs-bleues', (7, 16), (12, 14), (23, 6))
    d('charrette', (22, 3)); d('puits', (11, 4)); d('nenuphar', (5, 16))
    parc = []; n = 0
    for x0, y0 in ((4, 8), (7, 8), (10, 8), (4, 11), (7, 11)):
        for y in (y0, y0 + 1):
            for x in range(x0, x0 + 3): n += 1; parc.append({'id': n, 'x': x, 'y': y, 'terrain': 0, 'rang': n})
    o = lambda nom, x, y, role, id: {'nom': nom, 'x': x, 'y': y, 'ferme': role, 'id': id}
    hab = [{'nom': 'Panneau', 'x': 12, 'y': 1, 'panneau': True, 'texte': ['La ferme du Trèfle', 'Ici, on laboure, on sème, on arrose et on récolte !']},
        {'nom': 'Léonie', 'x': 15, 'y': 5, 'cheveux': '#c9713a', 'habit': '#6fae5c', 'id': 10, 'regard': 'y+', 'role': 'fermiere',
         'texte': ['Bonjour ! Je vends des graines, des jeunes arbres et du foin.', 'Regarde bien la saison : chaque légume a la sienne. Le tableau de la ferme te les montre toutes.'],
         'vend': ['graine-%s' % p['id'] for p in PLANTES if not p.get('rare')] + ['graine-carotte', 'graine-tomate', 'graine-fraise', 'graine-citrouille', 'graine-mais', 'graine-pomme-de-terre', 'graine-chou-givre'] + ['plant-' + a[0] for a in ARBRES] + ['foin']},
        o('Tableau de la ferme', 11, 7, 'tableau', 11), o('Cabane des aidants', 9, 7, 'aides', 12), o('Panier de récolte', 12, 11, 'panier', 13), o('Stand du concours', 16, 5, 'concours', 14),
        o('Épouvantail', 3, 7, 'epouvantail', 15), o('Mangeoire', 16, 16, 'mangeoire', 16)]
    k = 20
    for x, y in ((16, 9), (18, 9), (20, 9), (16, 12), (18, 12), (20, 12)): hab.append(o('Verger', x, y, 'arbre', k)); k += 1
    for x, y in ((23, 8), (23, 10), (23, 12)): hab.append(o('Ruche', x, y, 'ruche', k)); k += 1
    j = {'nom': 'La ferme du Trèfle', 'largeur': L, 'hauteur': H, 'sol': [''.join(r) for r in sol],
         'hauteurs': [''.join('0' if sol[y][x] == '~' else '2' if x in (0, L - 1) or y in (0, H - 1) and x != 13 else '1' for x in range(L)) for y in range(H)],
         'decor': [{'type': t, 'x': x, 'y': y} for (x, y), t in sorted(dec.items(), key=lambda q: (q[0][1], q[0][0]))],
         'decors': {'arbre': {'bloque': 1}, 'buisson': {'bloque': 1}, 'barriere-blanche': {'bloque': 1}, 'charrette': {'bloque': 1}, 'puits': {'bloque': 1}, 'nenuphar': {}, 'fleurs-roses': {}, 'fleurs-jaunes': {}, 'fleurs-bleues': {}},
         'maisons': [{'type': 'chaumiere', 'x': 6, 'y': 3}, {'type': 'grange', 'x': 19, 'y': 3}], 'entrees': [], 'habitants': hab,
         'passages': [{'x': 13, 'y': 0, 'carte': 'ranch', 'vx': 12, 'vy': 10}, {'x': 6, 'y': 5, 'carte': 'ma-maison', 'vx': 3, 'vy': 5}],
         'ambiance': 'jour', 'taux': 0, 'rencontres': [], 'depart': [13, 2], 'meteo': 'beau:65, pluie:35', 'parcelles': parc,
         'enclos': [{'id': 40, 'x': 14, 'y': 16, 'terrain': 0, 'x0': 15, 'y0': 15, 'x1': 23, 'y1': 17}], 'seul3d': True}
    with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(j, ensure_ascii=False, indent=1) + '\n')
    print('cartes/ferme.json écrite')


def tenue():
    """Léonie la maraîchère (atelier → Habitants)"""
    ch = os.path.join(CONTENU, 'pnj3d.json'); p = lire_json(ch)
    p['habitants'].setdefault('ferme:10', 'peau::ffdcc4,cheveux:couettes:c9713a,haut:chemise-carreaux:e0705a,bas:jean:5a7ab0,chaussures:bottes-pluie:f2c14e,chapeau:paille:,accessoire:panier-fleuri:')
    with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(p, ensure_ascii=False, indent=1) + '\n')


def listes():
    """la ferme dans la liste des cartes et sur la carte du monde (à côté du ranch)"""
    ch = os.path.join(CONTENU, 'cartes', 'liste.json'); l = lire_json(ch)
    if not any(c['id'] == 'ferme' for c in l):
        l.insert(next(i for i, c in enumerate(l) if c['id'] > 'ferme'), {'id': 'ferme', 'nom': 'La ferme du Trèfle', 'interieur': False})
        with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(l, ensure_ascii=False, indent=1))
    ch = os.path.join(CONTENU, 'monde.json'); m = lire_json(ch)
    if not any(z['carte'] == 'ferme' for z in m['zones']):
        i = [z['carte'] for z in m['zones']].index('ranch') + 1; m['zones'].insert(i, dict(m['zones'][i - 1], carte='ferme'))
        with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(m, ensure_ascii=False, indent=1))


if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if a and a[0] != 'modeles': modeles(a)
    else:
        modeles()
        if not a: objets(); reglages(); carte(); listes(); tenue()
