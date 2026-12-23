#!/usr/bin/env python3
"""Le Val d'Aquarelle (idée 3 choisie par steve, 2026-12-23 : une zone avec son champion, des quêtes et une fin de chapitre ; style cosy et chibi).
Un pays dans un tableau, qui a perdu ses couleurs : ses modèles, ses cartes, son badge, sa région, les variantes de couleur de ses Animones, ses quêtes.

  python3 tools/aquarelle3d.py            écrit les modèles, et ajoute ce qui manque (cartes, badge, variantes, quêtes…)
  python3 tools/aquarelle3d.py --carte    refait aussi les cartes (les changements faits dans l'éditeur sont perdus)
  python3 tools/aquarelle3d.py --tout     refait aussi les quêtes de contenu/quetes3d.json (celles de tools/quetes3d.py comprises)

Tout se change ensuite dans l'atelier : Quêtes 3D, Cartes, Habitants, Modèles 3D → Décors, Variantes rares, Badges."""
import json, math, os, sys
from batiments3d import Modele, CREME, BOIS, BOIS2, FONCE, PIERRE
from modeles_ecrire import RACINE, lire_json, ecrire_json, poser
import quetes3d
from quetes3d import parler, aller, chercher, faire, objet, attraper, bon, non
ROUGE, ORANGE, JAUNE, VERT, BLEU, VIOLET, ROSE = '#ff8f8a', '#ffb878', '#ffe07a', '#9adba0', '#8fc8f0', '#bda0ec', '#ffadcb'
ARC = (ROUGE, ORANGE, JAUNE, VERT, BLEU, VIOLET); PAPIER, ENCRE, GRIS = '#fdf6e8', '#4a4660', '#cfc9d6'
DEC, C = {}, os.path.join(RACINE, 'contenu')
def decor(nom, titre, **k):
    def d(f): DEC[nom] = (titre, f, k); return f
    return d


# ------------------------------------------------------------------------------------------------ les modèles : ce qu'on trouve
def tache(m, x, y, z, r, col, n=5):
    """une tache de peinture bien ronde, avec ses gouttes"""
    m.tube(x, y, z, r, .02, col, seg=12)
    for i in range(n): a = i * 6.2832 / n + .4; m.boule(x + math.cos(a) * r * .95, y, z + math.sin(a) * r * .95, r * .34, .014, r * .34, col, seg=7, lat=4)
def pinceau(m, x, y, z, h, col, r=.05, rot=(0, 0, 0)):
    """un pinceau debout, les poils en haut"""
    m.f('cylindre', (x, y + h * .36, z), (r, h * .72, r), BOIS, rot, 'bois-doux', 1, seg=8, bas=.6); m.f('cylindre', (x, y + h * .76, z), (r * 1.15, h * .1, r * 1.15), '#f2c14e', rot, seg=8)
    m.f('sphere', (x, y + h * .87, z), (r * 1.35, h * .11, r * 1.35), CREME, rot, seg=8, lat=5); m.f('cone', (x, y + h * .98, z), (r * 1.05, h * .14, r * 1.05), col, rot, seg=8)
def pot(m, x, y, z, r, h, col, tex=None):
    m.tube(x, y + h / 2, z, r, h, '#f6f2ea', seg=12, bas=.94, tex=tex); m.tube(x, y + h, z, r * 1.06, h * .09, GRIS, seg=12); m.tube(x, y + h * 1.03, z, r * .92, h * .06, col, seg=12)
    m.boite(x, y + h * .5, z + r * .93, r * .55, h * .2, .012, col); m.boule(x + r * .8, y + h * .8, z + r * .5, r * .17, h * .24, r * .12, col, seg=6, lat=4)
@decor('page-envolee', 'Page envolée', traversable=True)
def _(m):
    A = dict(anim='balance', axe='x', pivot=(0, .06, 0), angle=9, vitesse=.8)
    m.boite(0, .1, 0, .17, .012, .22, PAPIER, rot=(12, 24, 6), **A)
    for i in range(4): m.boite(-.01, .118 + i * .001, -.12 + i * .075, .11, .004, .012, '#b0a6c0', rot=(12, 24, 6), **A)
@decor('bout-de-lanterne', 'Morceau de lanterne', traversable=True)
def _(m): m.tube(0, .1, 0, .1, .03, '#8a6a3a', seg=8, rot=(0, 0, 24)); m.boule(0, .17, 0, .08, .1, .08, '#ffe9a0', seg=8, lat=5, lum=.8); m.tube(.05, .28, 0, .06, .04, '#8a6a3a', seg=8, rot=(0, 0, 24))
@decor('note-de-musique', 'Note de musique', traversable=True)
def _(m):
    A = dict(anim='balance', axe='z', pivot=(0, .1, 0), angle=12, vitesse=1.1)
    for s, c in ((-1, VIOLET), (1, BLEU)): m.boule(s * .11, .22, 0, .09, .07, .06, c, seg=9, lat=6, lum=.35, rot=(0, 0, 18), **A); m.tube(s * .11 + .07, .42, 0, .016, .4, c, seg=5, lum=.3, **A)
    m.boite(.07, .6, 0, .125, .035, .02, BLEU, lum=.3, **A)
@decor('etoile-tombee', 'Étoile tombée', traversable=True)
def _(m):
    A = dict(anim='balance', axe='z', pivot=(0, 0, 0), angle=8, vitesse=.7)
    m.boule(0, .22, 0, .13, .13, .08, '#ffe27a', seg=10, lat=6, lum=1, **A)
    for i in range(5): a = math.radians(90 + i * 72); m.boule(math.cos(a) * .15, .22 + math.sin(a) * .15, 0, .09, .055, .05, '#ffe27a', seg=7, lat=4, rot=(0, 0, math.degrees(a)), lum=1, **A)
    for s in (-1, 1): m.boule(s * .045, .24, .075, .016, .022, .01, FONCE, seg=5, lat=4, **A)
@decor('bouteille-message', 'Bouteille à la mer', traversable=True)
def _(m):
    m.boule(0, .11, 0, .1, .1, .17, '#a8e0d0', seg=10, lat=6, rot=(0, 30, 0)); m.f('cylindre', (.11, .12, .19), (.04, .14, .04), '#a8e0d0', (90, 30, 0), seg=8); m.f('cylindre', (.155, .12, .27), (.045, .06, .045), '#c89a62', (90, 30, 0), seg=8)
    m.boite(-.01, .19, -.01, .05, .02, .1, PAPIER, rot=(0, 30, 0)); m.boite(-.01, .2, -.01, .052, .02, .02, ROUGE, rot=(0, 30, 0))
@decor('goutte-de-couleur', 'Goutte de couleur', traversable=True)
def _(m):
    A = dict(anim='balance', axe='z', pivot=(0, .5, 0), angle=7, vitesse=.8)
    m.boule(0, .2, 0, .13, .13, .13, ROSE, seg=10, lat=7, lum=.45, **A); m.cone(0, .37, 0, .1, .18, ROSE, seg=10, lum=.45, **A); m.boule(-.045, .25, .1, .03, .04, .02, '#ffffff', seg=6, lat=4, lum=.5, **A); tache(m, 0, .012, 0, .13, ROSE, 4)
@decor('papillon-papier', 'Papillon de papier', traversable=True)
def _(m):
    for s in (-1, 1):
        A = dict(anim='balance', axe='z', pivot=(0, .32, 0), angle=26, vitesse=3)
        m.boule(s * .12, .36, .05, .12, .018, .1, BLEU if s < 0 else ROSE, seg=8, lat=4, rot=(0, 0, s * 22), **A); m.boule(s * .1, .34, -.08, .08, .016, .07, JAUNE, seg=7, lat=4, rot=(0, 0, s * 22), **A)
    m.boule(0, .32, 0, .022, .022, .11, ENCRE, seg=6, lat=4); m.tube(0, .15, 0, .006, .3, GRIS, seg=4)
@decor('coeur-lumiere', 'Cœur de couleur', traversable=True)
def _(m): m.coeur(0, .34, 0, .16, '#ff8fb0', lum=.8); m.tube(0, .02, 0, .17, .02, '#ffe0ea', seg=12, lum=.3)

# ------------------------------------------------------------------------------------------------ les modèles : le pays
@decor('chevalet-geant', 'Chevalet géant (le Val d\'Aquarelle)')
def _(m):
    for s in (-1, 1): m.tube(s * .62, 1.05, -.02, .06, 2.2, BOIS, seg=8, rot=(-6, 0, s * 9), tex='bois-doux', rep=1)
    m.tube(0, 1.0, -.42, .055, 2.1, BOIS2, seg=8, rot=(14, 0, 0)); m.boite(0, .5, .13, .86, .045, .1, BOIS, tex='planches', rep=1); m.boite(0, 2.18, -.06, .2, .07, .05, BOIS)
    m.boite(0, 1.3, .06, .84, .72, .035, CREME, tex='planches', rep=1); m.boite(0, 1.3, .092, .74, .62, .012, '#cfe9f6', lum=.25)      # la toile : un paysage qui luit un peu
    m.boite(0, .86, .1, .74, .18, .01, '#bfe6c0', lum=.2); m.boule(-.38, 1.03, .1, .36, .16, .008, '#a8dcb4', seg=12, lat=6, lum=.2); m.boule(.36, 1.0, .102, .4, .2, .008, '#c8ecc4', seg=12, lat=6, lum=.2)
    for i, c in enumerate(ARC):                                                                                                          # l'arc-en-ciel, à moitié effacé
        r = .5 - i * .042
        for k in range(8): a = math.radians(24 + k * 19); m.boite(math.cos(a) * r, 1.02 + math.sin(a) * r, .106, .085, .021, .004, c if k < 5 else '#e4e2e8', rot=(0, 0, math.degrees(a) + 90), lum=.3)
    m.boule(.5, 1.7, .1, .1, .1, .01, '#fff3b0', seg=10, lat=6, lum=.5); m.boite(.06, .94, .112, .05, .1, .004, '#f4dcb8', lum=.2)
    for i, c in enumerate((ROUGE, JAUNE, BLEU)): pot(m, -.5 + i * .2, .54, .17, .07, .13, c)
    pinceau(m, .42, .55, .17, .46, VIOLET, .024, (0, 0, -14)); tache(m, .55, .012, .5, .16, BLEU); tache(m, -.6, .012, .46, .12, ROSE, 4)
@decor('arbre-pastel', 'Arbre pastel')
def _(m): arbre_pastel(m, ROSE, '#ffc8dc', '#f79abc')
def arbre_pastel(m, a, b, c):
    m.tube(0, .4, 0, .1, .8, '#d8b48c', seg=7, bas=1.35, tex='bois-doux', rep=1); m.boule(0, 1.12, 0, .52, .47, .52, a, seg=9, lat=6, tex='feuillage-doux' if FEUIL else None, rep=1)
    m.boule(.3, .95, .16, .3, .27, .3, b, seg=8, lat=5); m.boule(-.3, 1.0, -.08, .32, .29, .32, c, seg=8, lat=5); m.boule(.02, 1.45, .04, .3, .25, .3, b, seg=8, lat=5)
@decor('arbre-crayon', 'Arbre-crayon')
def _(m): arbre_crayon(m, ROUGE)
def arbre_crayon(m, c):
    m.tube(0, .72, 0, .2, 1.36, c, seg=6); m.tube(0, .08, 0, .23, .16, ROSE, seg=8); m.tube(0, .2, 0, .215, .1, '#f2c14e', seg=8); m.cone(0, 1.58, 0, .2, .36, '#f4d8ae', seg=6); m.cone(0, 1.71, 0, .075, .13, c, seg=6)
    m.boule(.2, .62, .1, .13, .1, .12, VERT, seg=7, lat=4); m.boule(-.19, .92, .05, .11, .09, .1, '#b4e8b4', seg=7, lat=4)
@decor('arbre-encre', 'Arbre d\'encre')
def _(m):
    m.tube(0, .42, 0, .1, .85, ENCRE, seg=7, bas=1.5); m.tube(.18, .92, 0, .04, .46, ENCRE, seg=5, rot=(0, 0, -48))
    m.boule(0, 1.2, 0, .5, .44, .5, '#6a668a', seg=9, lat=6); m.boule(.32, 1.05, .1, .27, .24, .27, '#837fa6', seg=8, lat=5); m.boule(-.28, 1.35, -.06, .28, .24, .28, '#5a5678', seg=8, lat=5)
    for x, y, z in ((.3, .66, .22), (-.32, .72, .16)): m.boule(x, y, z, .035, .06, .035, ENCRE, seg=6, lat=4, anim='balance', axe='z', pivot=(x, y + .4, z), angle=6, vitesse=.6)
@decor('buisson-pastel', 'Buisson pastel')
def _(m): m.boule(0, .2, 0, .34, .24, .3, '#b8ecc0', seg=9, lat=5); m.boule(.2, .17, .12, .2, .16, .18, '#a0dcb0', seg=7, lat=4); [m.boule(x, y, z, .05, .045, .05, c, seg=6, lat=4) for x, y, z, c in ((-.16, .34, .16, ROSE), (.1, .4, .1, JAUNE), (.22, .3, .2, VIOLET))]
def massif(nom, titre, col, coeur='#fff6d8'):
    @decor(nom, titre, traversable=True)
    def _(m):
        for i, (x, z, h) in enumerate(((-.28, -.24, .3), (.06, -.3, .36), (.3, -.1, .3), (-.1, .04, .38), (-.32, .2, .3), (.22, .24, .34))):
            m.tube(x, h / 2, z, .014, h, '#86c890', seg=4); m.boule(x, h, z, .1, .06, .1, col, seg=7, lat=4); m.boule(x, h + .045, z, .04, .03, .04, coeur, seg=5, lat=3)
for _n, _t, _c in (('rouges', 'rouges', ROUGE), ('oranges', 'orange', ORANGE), ('dorees', 'dorées', JAUNE), ('vertes', 'vertes', VERT), ('azur', 'azur', BLEU), ('violettes', 'violettes', VIOLET)): massif('massif-' + _n, 'Massif de fleurs ' + _t, _c)
@decor('pot-de-peinture', 'Pot de peinture')
def _(m): pot(m, 0, 0, 0, .28, .5, ROUGE); pinceau(m, .1, .3, -.05, .62, ROUGE, .035, (0, 0, -16)); tache(m, .32, .012, .26, .12, ROUGE, 4)
def pot_de(c):
    m = Modele(); pot(m, 0, 0, 0, .28, .5, c); pinceau(m, .1, .3, -.05, .62, c, .035, (0, 0, -16)); tache(m, .32, .012, .26, .12, c, 4); return m.formes
@decor('tache-de-peinture', 'Tache de peinture', traversable=True)
def _(m): tache(m, 0, .012, 0, .3, ROSE, 6); m.boule(.38, .012, .3, .07, .014, .07, ROSE, seg=7, lat=4)
def tache_de(c): m = Modele(); tache(m, .05, .012, 0, .27, c, 6); return m.formes
@decor('lampadaire-pinceau', 'Lampadaire pinceau')
def _(m):
    m.tube(0, .05, 0, .15, .1, PIERRE, seg=10); m.tube(0, .72, 0, .045, 1.35, '#f0dcc0', seg=8, bas=1.4, tex='bois-doux', rep=1); m.tube(0, 1.44, 0, .075, .14, '#f2c14e', seg=8); m.boule(0, 1.62, 0, .13, .17, .13, '#ffe6b0', seg=10, lat=7, lum=.7); m.cone(0, 1.83, 0, .07, .16, ROSE, seg=8, lum=.4)
@decor('cadre-perdu', 'Tableau sur chevalet')
def _(m):
    for s in (-1, 1): m.tube(s * .26, .5, 0, .028, 1.0, BOIS2, seg=6, rot=(-5, 0, s * 8))
    m.tube(0, .48, -.2, .025, .98, BOIS2, seg=6, rot=(14, 0, 0)); m.boite(0, .7, .05, .34, .28, .025, '#f2c14e'); m.boite(0, .7, .072, .28, .22, .01, '#d8ecf8'); m.boule(0, .56, .08, .24, .08, .006, VERT, seg=9, lat=5); m.boule(.13, .8, .08, .05, .05, .006, JAUNE, seg=8, lat=5); m.coeur(-.08, .7, .082, .05, ROUGE)
@decor('statue-palette', 'La grande palette')
def _(m):
    m.tube(0, .12, 0, .78, .24, PIERRE, seg=16, tex='pierres-rondes'); m.tube(0, .3, 0, .56, .14, CREME, seg=16)
    m.f('cylindre', (0, 1.12, 0), (.72, .1, .6), '#e8c08a', (90, 0, 0), 'bois-doux', 1, seg=20); m.f('cylindre', (.32, .86, .01), (.13, .13, .11), '#fff6e4', (90, 0, 0), seg=10)
    for i, c in enumerate(ARC): a = math.radians(20 + i * 33); m.boule(math.cos(a) * .5, 1.14 + math.sin(a) * .4, .07, .11, .1, .05, c, seg=9, lat=6, lum=.15)
    pinceau(m, -.5, .3, .12, 1.7, ROSE, .06, (0, 0, -18))
    for s in (-1, 1): m.buisson(s * .62, .42, .15)
@decor('fontaine-arc', 'Fontaine arc-en-ciel')
def _(m):
    m.tube(0, .16, 0, .92, .32, '#f4ece0', seg=18, tex='pierre-taille'); m.tube(0, .3, 0, .78, .06, '#a8e0f4', seg=18, lum=.15); m.tube(0, .5, 0, .13, .5, '#f4ece0', seg=10); m.tube(0, .78, 0, .42, .1, '#f4ece0', seg=14, bas=.6); m.tube(0, .84, 0, .36, .03, '#bfeaf8', seg=14, lum=.2); m.boule(0, .98, 0, .12, .15, .12, '#ffffff', seg=8, lat=6)
    for i, c in enumerate(ARC): a = math.radians(i * 60 + 15); m.tube(math.cos(a) * .42, .57, math.sin(a) * .42, .035, .46, c, seg=6, haut=.6, lum=.3); m.boule(math.cos(a) * .43, .345, math.sin(a) * .43, .1, .03, .1, c, seg=8, lat=4, lum=.2)
@decor('feuille-dessin', 'Grande feuille à dessin', traversable=True)
def _(m): m.boite(0, .012, 0, .36, .008, .44, PAPIER, rot=(0, 14, 0)); m.boule(-.06, .024, -.06, .12, .004, .12, GRIS, seg=10, lat=4); m.boite(.04, .024, .2, .2, .004, .012, GRIS, rot=(0, 20, 0)); m.boite(0, .024, .28, .16, .004, .012, GRIS, rot=(0, 8, 0))
@decor('encrier', 'Encrier géant')
def _(m): m.tube(0, .24, 0, .34, .46, '#8a90c8', seg=10, haut=.8); m.tube(0, .5, 0, .2, .1, '#6a70a8', seg=10); m.tube(0, .56, 0, .17, .04, ENCRE, seg=10); m.boite(0, .24, .3, .14, .1, .02, PAPIER); m.f('cone', (.12, .95, 0), (.07, .8, .02), PAPIER, (0, 0, -14), seg=6); m.boule(.38, .012, .22, .13, .014, .11, ENCRE, seg=8, lat=4)
@decor('cristal-pigment', 'Cristal de pigment')
def _(m): cristal(m, ROUGE)
def cristal(m, c):
    m.tube(0, .05, 0, .3, .1, '#8a8498', seg=8)
    for x, z, h, r, a in ((0, 0, .85, .15, 0), (.2, .08, .5, .1, -20), (-.19, .05, .58, .11, 18), (.02, .2, .36, .09, 0)): m.tube(x, h / 2 + .04, z, r, h, c, seg=6, haut=.8, rot=(0, 0, a), lum=.4); k = math.radians(a); m.cone(x - math.sin(k) * (h / 2 + .08), .04 + h / 2 + math.cos(k) * (h / 2 + .07), z, r * .8, .15, '#ffffff', seg=6, rot=(0, 0, a), lum=.4)
def variantes(f, l): 
    r = []
    for i, c in enumerate(l): m = Modele(); f(m, *(c if isinstance(c, tuple) else (c,))); r.append({'id': f'couleur-{i + 2}', 'formes': m.formes})
    return r
FEUIL = os.path.exists(os.path.join(C, 'textures', 'feuillage-doux.png'))
VARIANTES = {'arbre-pastel': lambda: variantes(arbre_pastel, [(BLEU, '#b8e0f8', '#7ab8e8'), (JAUNE, '#fff0b0', '#ffd060'), (VIOLET, '#d8c8f8', '#a88ae0'), ('#a8e6b4', '#c8f2cc', '#88d49a')]),
             'arbre-crayon': lambda: variantes(arbre_crayon, [BLEU, JAUNE, VIOLET, VERT]), 'cristal-pigment': lambda: variantes(cristal, [BLEU, JAUNE, VIOLET]),
             'pot-de-peinture': lambda: [{'id': f'couleur-{i + 2}', 'formes': pot_de(c)} for i, c in enumerate((BLEU, JAUNE, VERT, VIOLET))], 'tache-de-peinture': lambda: [{'id': f'couleur-{i + 2}', 'formes': tache_de(c)} for i, c in enumerate((BLEU, JAUNE, VERT, VIOLET))]}

# ------------------------------------------------------------------------------------------------ les bâtiments
def maison_pot(m, col, fonce, porte):
    """une maison dans un pot de peinture : le couvercle fait le toit, la peinture coule sur les murs"""
    m.tube(0, .1, 0, 1.36, .2, PIERRE, seg=16, tex='pierres-rondes'); m.tube(0, .95, 0, 1.12, 1.6, '#fbf4e6', seg=18, bas=1.0, haut=1.04, tex='crepi'); m.tube(0, .3, 0, 1.15, .1, col, seg=18); m.tube(0, 1.76, 0, 1.24, .13, GRIS, seg=18)
    m.toitrond([(1.18, 1.82), (.9, 2.1), (.5, 2.34), (.04, 2.46)], col, tex='crepi', boule=None, seg=18, rep=1)
    for i in range(9):                                  # les coulures
        a = math.radians(40 * i + 20); h = (.5, .28, .62, .34, .46, .3, .56, .38, .3)[i]
        if abs(math.sin(a)) > .42 or math.cos(a) < 0: m.boule(1.15 * math.sin(a), 1.72 - h / 2, 1.15 * math.cos(a), .17, h / 1.7, .07, col, seg=8, lat=6, rot=(0, math.degrees(a), 0))
    pinceau(m, .42, 1.9, -.2, 1.5, fonce, .1, (0, 0, -20)); m.cheminee(-.55, -.3, 2.0, 2.65, .12)
    m.porte(0, .2, 1.13, col=porte); m.fenetre(0, 1.42, 1.13, .14, .14, ronde=True)
    for a in (-56, 56): t = math.radians(a); m.fenetre(1.13 * math.sin(t), .86, 1.13 * math.cos(t), .18, .2, a=a, fleurs=(fonce, JAUNE))
    m.buisson(-1.16, 1.0); m.buisson(1.16, 1.0, .15); m.lanterne(-.5, .95, 1.1); m.enseigne(0, 1.78, 1.24); m.plus['guirlande'] = [[-.95, 1.72, .84, 0, 1.72, 1.27], [0, 1.72, 1.27, .95, 1.72, .84]]
@decor('maison-pot-rose', 'Maison pot de peinture rose (bâtiment)', batiment=True)
def _(m): maison_pot(m, '#ff9fc0', '#f0709c', '#7fb8d8')
@decor('maison-pot-bleue', 'Maison pot de peinture bleue (bâtiment)', batiment=True)
def _(m): maison_pot(m, '#8fc8f0', '#4f98d0', '#f0a870')
@decor('maison-pot-jaune', 'Maison pot de peinture jaune (bâtiment)', batiment=True)
def _(m): maison_pot(m, '#ffdc78', '#f0a83c', '#8fc89a')
@decor('maison-crayons', 'Maison des crayons (bâtiment)', batiment=True)
def _(m):
    m.boite(0, .1, 0, 1.36, .1, 1.16, PIERRE, tex='pierres-rondes'); m.murs(1.16, .96, .18, 1.2, '#fff4de', tex='crepi', coin=CREME)
    for i in range(9):                                  # une palissade de crayons fait la façade, deux tours de crayon les coins
        x = -1.2 + i * .3; h = 1.5 + .16 * (i % 3)
        if abs(x) > .45: m.tube(x, h / 2 + .16, .99, .13, h, ARC[i % 6], seg=6); m.cone(x, h + .28, .99, .13, .24, '#f4d8ae', seg=6); m.cone(x, h + .37, .99, .05, .09, ARC[i % 6], seg=6)
    m.toit(1.4, 1.2, 1.16, '#b8a0e4', tex='tuiles-rondes', pignon=('#fff4de', 'crepi', .96, .18)); m.porte(0, .18, 1.0, col='#f0a870', h=.92); m.porche(0, 1.0, 1.24, .5, .32, '#b8a0e4', pignon=('#fff4de', 'crepi'))
    for s in (-1, 1): m.fenetre(s * 1.16, .74, -.1, .2, .2, a=s * 90, volet=BLEU)
    m.enseigne(0, 1.95, 1.1); m.buisson(-1.2, 1.24); m.buisson(1.2, 1.24, .15)
@decor('grand-atelier', 'Le grand atelier (bâtiment)', batiment=True)
def _(m):
    m.boite(0, .12, 0, 1.44, .12, 1.24, PIERRE, tex='pierres-rondes'); m.murs(1.24, 1.02, .2, 1.4, '#f8ecdc', tex='crepi', coin='#e8b44e'); m.boite(0, 1.46, 0, 1.32, .06, 1.1, CREME)
    m.boite(0, 1.78, -.3, 1.2, .3, .72, '#f8ecdc', tex='crepi'); m.f('boite', (0, 1.82, .62), (1.12, .03, .5), '#cdeaf6', (32, 0, 0), lum=.3)      # la verrière
    for i in range(5): m.f('boite', (-1.1 + i * .55, 1.85, .62), (.03, .035, .5), CREME, (32, 0, 0))
    m.f('boite', (0, 2.12, -.34), (1.3, .05, .82), '#8fb8dc', (-4, 0, 0), 'ardoises', 1, role='toit')
    m.porte(0, .22, 1.06, col='#8f7ac8', w=.36, h=.94)
    for s in (-1, 1): m.boite(s * .82, .86, 1.05, .26, .34, .03, '#f2c14e'); m.boite(s * .82, .86, 1.07, .2, .28, .02, '#d8ecf8'); m.boule(s * .82, .72, 1.09, .17, .1, .01, VERT if s < 0 else ROSE, seg=9, lat=5); m.boule(s * .82 + .07, .98, 1.09, .05, .05, .01, JAUNE, seg=8, lat=5)
    for i, c in enumerate(ARC): m.boule(-.5 + i * .2, 1.46, 1.13, .075, .075, .05, c, seg=8, lat=5)
    m.enseigne(0, 1.68, 1.16); m.buisson(-1.26, 1.3); m.buisson(1.26, 1.3, .15); m.lanterne(.52, .95, 1.04)
@decor('tour-croquis', 'La tour du Croquis (bâtiment)', batiment=True)
def _(m):
    m.tube(0, .12, 0, 1.3, .24, '#d8d4de', seg=14)
    for i in range(4):                                  # des feuilles empilées, un peu de travers
        y = .24 + i * .72; r = 1.04 - i * .1; m.tube(.05 * (-1) ** i, y + .36, 0, r, .72, ('#f6f2ea', '#eae6e2')[i % 2], seg=8, haut=.94, rot=(0, i * 17, 0)); m.tube(0, y + .7, 0, r + .06, .05, ENCRE, seg=8, rot=(0, i * 17, 0))
        for k in range(3): a = math.radians(k * 120 + i * 40); m.boule(math.sin(a) * r * .97, y + .38, math.cos(a) * r * .97, .13, .02, .02, ENCRE, seg=6, lat=4, rot=(0, math.degrees(a), 24))
    m.toitrond([(.96, 3.1), (.6, 3.6), (.03, 4.4)], '#a8a4b4', tex='ardoises', boule=ENCRE, seg=8)
    m.porte(0, .2, 1.0, col='#8a86a0', cadre='#c8c4d0'); m.fenetre(0, 1.34, .92, .15, .18, ronde=True); m.fenetre(.1, 2.06, .82, .13, .15, ronde=True)
    for x, y, z in ((-1.2, 2.3, .4), (1.15, 1.6, .6), (.9, 3.0, .7)): m.boite(x, y, z, .16, .012, .2, PAPIER, rot=(24, 30, 14), anim='balance', axe='z', pivot=(x * .7, y + .6, z), angle=16, vitesse=.5)
    m.enseigne(0, 1.7, 1.04)


# ------------------------------------------------------------------------------------------------ les cartes
class Carte:
    def __init__(self, nom, L, H, sol='X', region=4, **k):
        self.L, self.H, self.nom = L, H, nom; self.sol = [[sol] * L for _ in range(H)]; self.niv = [['2' if x in (0, L - 1) or y in (0, H - 1) else '1' for x in range(L)] for y in range(H)]
        self.base, self.dec, self.maisons, self.hab, self.pas, self.k, self.g, self.reserve = sol, {}, [], [], [], {'region': region, **k}, sum(map(ord, nom)), set()
    def h(self, n): self.g = (self.g * 1103515245 + 12345) & 0x7fffffff; return (self.g >> 8) % n
    def ellipse(self, cx, cy, rx, ry, s, niv=None, bruit=.12):
        for y in range(self.H):
            for x in range(self.L):
                a = math.atan2(y + .5 - cy, x + .5 - cx); r = 1 + bruit * math.sin(a * 3 + cx) + bruit * .6 * math.sin(a * 5 + cy)
                if ((x + .5 - cx) / rx) ** 2 + ((y + .5 - cy) / ry) ** 2 < r * r: self.sol[y][x] = s; self.niv[y][x] = niv or self.niv[y][x]
    def rect(self, x0, y0, x1, y1, s=None, niv=None):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                if s: self.sol[y][x] = s
                if niv: self.niv[y][x] = niv
    def route(self, pts, s='=', l=2):
        """un chemin de points en points, l cases de large"""
        for (a, b), (c, d) in zip(pts, pts[1:]):
            n = int(max(abs(c - a), abs(d - b)) * 2) or 1
            for i in range(n + 1):
                x, y = a + (c - a) * i / n, b + (d - b) * i / n
                for u in range(l):
                    for v in range(l):
                        X, Y = int(x) + u, int(y) + v
                        if 0 <= X < self.L and 0 <= Y < self.H: self.sol[Y][X] = 'p' if self.sol[Y][X] in '~p' and s == '=' else s; self.niv[Y][X] = '1' if self.sol[Y][X] != 'p' or 0 < X < self.L - 1 else '1'
    def pose(self, t, x, y, **k): self.dec[(x, y)] = dict(type=t, x=x, y=y, **k)
    def maison(self, t, x, y, vers=None, vx=0, vy=0):
        self.maisons.append({'type': t, 'x': x, 'y': y})
        for a in range(x - 2, x + 3):
            for b in range(y - 2, y + 4): self.reserve.add((a, b))
        if vers: self.passage(x, y + 2, vers, vx, vy)
    def passage(self, x, y, carte, vx, vy, **k): self.pas.append({'x': x, 'y': y, 'carte': carte, 'vx': vx, 'vy': vy, **k}); self.reserve |= {(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1)}
    def qui(self, nom, x, y, texte, **k):
        self.hab.append({'nom': nom, 'x': x, 'y': y, 'id': len(self.hab) + 1, 'texte': texte if isinstance(texte, list) else [texte], **k}); self.reserve |= {(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1)}
    def combat(self, nom, x, y, texte, equipe, vaincu, regard='', vue=2, argent=1100, **k):
        self.qui(nom, x, y, texte, dresseur=True, equipe=equipe, argent=argent, vaincu=[vaincu], vue=vue, **({'regard': regard} if regard else {}), **k)
    def libre(self, x, y): return (x, y) not in self.dec and (x, y) not in self.reserve and self.sol[y][x] == self.base
    def herbes(self, cx, cy, rx, ry, t='hautes-herbes'):
        for y in range(1, self.H - 1):
            for x in range(1, self.L - 1):
                if ((x + .5 - cx) / rx) ** 2 + ((y + .5 - cy) / ry) ** 2 < 1 and self.libre(x, y): self.pose(t, x, y)
    def garnir(self, bord, dedans, taux=9):
        for y in range(self.H):
            for x in range(self.L):
                if not self.libre(x, y): continue
                b = min(x, y, self.L - 1 - x, self.H - 1 - y)
                if b == 0: self.pose(bord[self.h(len(bord))] if (x + y) % 2 == 0 else 'buisson-pastel' if bord[0] != 'arbre-encre' else 'encrier' if self.h(4) == 0 else 'buisson', x, y)
                elif self.h(100) < taux: self.pose(dedans[self.h(len(dedans))], x, y)
                elif self.h(100) < 12 and self.base == 'X': self.sol[y][x] = ','
    def fini(self):
        bl = {'arbre-pastel', 'arbre-crayon', 'arbre-encre', 'buisson-pastel', 'buisson', 'pot-de-peinture', 'lampadaire-pinceau', 'cadre-perdu', 'statue-palette', 'fontaine-arc', 'encrier', 'cristal-pigment', 'banc', 'tonneau', 'caisse', 'panneau', 'stalagmite', 'rocher', 'arche-fleurie'} - {'arche-fleurie'}
        props = {t: {**({'bloque': 1} if t in bl else {}), **({'herbe': 1} if t.startswith('hautes-herbes') else {}), **({'lumiere': 1} if 'lampadaire' in t or 'cristal' in t else {})} for t in sorted({d['type'] for d in self.dec.values()})}
        return {'nom': self.nom, 'largeur': self.L, 'hauteur': self.H, 'sol': [''.join(r) for r in self.sol], 'hauteurs': [''.join(r) for r in self.niv], 'decor': [self.dec[k] for k in sorted(self.dec, key=lambda c: (c[1], c[0]))],
                'decors': props, 'maisons': self.maisons, 'entrees': self.k.pop('entrees', []), 'habitants': self.hab, 'passages': self.pas, 'ambiance': self.k.pop('ambiance', 'jour'), 'taux': self.k.pop('taux', 0), 'rencontres': self.k.pop('rencontres', []), **self.k}
def renc(*l): return [dict(animone=a, min=n, max=m, poids=p, **({'moment': q[0]} if q else {})) for a, n, m, p, *q in l]
def nuances(*l, chance=45): return {'chance': chance, 'liste': [dict(id=i, poids=p, **({'si': s[0]} if s else {})) for i, p, *s in l]}

def sentier():
    c = Carte('Sentier des Pinceaux', 28, 22, musique='route-1' if 0 else '', taux=11, meteo='beau:80, pluie:20', depart=[14, 19], promeneurs=['papillonette', 'fleurette', 'pissenlune'],
              rencontres=renc(('fleurette', 26, 29, 28), ('papillonette', 26, 29, 24), ('bobinou', 26, 29, 20), ('pissenlune', 27, 30, 16, 'nuit'), ('cameleaf', 27, 30, 14), ('arcenciou', 29, 31, 4, 'rare')), variantes=nuances(('pastel', 30), ('menthe', 26), ('lavis', 26), ('arcenciel', 2)))
    c.route([(13, 21), (13, 16), (8, 14), (8, 9), (14, 7), (14, 0)]); c.route([(8, 11), (19, 13), (22, 9)], l=1); c.ellipse(21, 8, 3.4, 2.6, '~', '0'); c.ellipse(14, 17, 3, 2.2, '%')
    c.route([(13, 21), (13, 17)])
    for x in (13, 14): c.passage(x, 21, 'bourg-trefle', 17, 9)
    for x in (14, 15): c.passage(x, 0, 'bourg-pastel', 17, 26)
    c.qui('Panneau', 12, 19, ['Val d\'Aquarelle.', 'Un pays peint à la main. Attention, peinture fraîche !'], panneau=True)
    c.combat('Peintre du dimanche Gaspard', 9, 10, "On n'est pas dimanche ? Tant pis, je peins quand même. En garde !", 'bobinou:28:lavis, fleurette:28:pastel', "J'ai fait une tache. Une très grosse tache.", 'x+', 2)
    c.combat('Apprentie Mine', 18, 5, "Chut, je dessine le lac... Oh ! Un modèle ! Ne bouge plus !", 'papillonette:28:menthe, cameleaf:29:couchant', "Tu as bougé. C'est flou.", 'x-', 3)
    c.qui('objet', 23, 13, [], objet=True, donne='bulle-lumiere:2'); c.qui('coffre', 4, 5, [], coffre=True, donne='bonbon-dore:1')
    for x, y in ((11, 18), (16, 18), (11, 7), (17, 2)): c.pose('pot-de-peinture', x, y)
    for x, y in ((10, 13), (16, 9), (12, 3)): c.pose('lampadaire-pinceau', x, y)
    for x, y in ((19, 11), (22, 6), (20, 9)): c.pose('nenuphar', x, y) if c.sol[y][x] == '~' else None
    c.pose('cadre-perdu', 24, 11, angle=-30); c.herbes(5, 17.5, 3.2, 2.6); c.herbes(22, 17, 4, 2.6); c.herbes(3.5, 9, 2, 2.4)
    c.garnir(['arbre-pastel', 'arbre-pastel', 'arbre-crayon'], ['massif-rouges', 'massif-azur', 'massif-dorees', 'tache-de-peinture', 'buisson-pastel', 'arbre-pastel', 'massif-violettes']); return c.fini()

def bourg():
    c = Carte('Bourg-Pastel', 34, 28, depart=[17, 24], meteo='beau:85, pluie:15', promeneurs=['bobinou', 'patissou', 'chatonnet', 'fleurette'], variantes=nuances(('pastel', 1), chance=100))
    c.ellipse(17, 14, 5.6, 4.6, '%', bruit=.03); c.route([(16, 27), (16, 0)]); c.route([(0, 13), (33, 13)]); c.ellipse(17, 14, 5.2, 4.2, '%', bruit=.02)
    c.rect(4, 7, 29, 7, '='); c.rect(4, 21, 29, 21, '=')
    for x in (16, 17): c.passage(x, 27, 'sentier-des-pinceaux', 14, 1); c.passage(x, 0, 'foret-d-encre', 14, 24, si='badge-palette', refus="Une grosse vague d'encre barre le chemin.|Seul quelqu'un qui porte le Badge Palette peut la faire sécher.")
    for y in (13, 14): c.passage(0, y, 'champs-arc-en-ciel', 28, 12); c.passage(33, y, 'lac-des-reflets', 1, 12)
    c.maison('maison-pot-rose', 6, 4, 'nid-pastel', 3, 6); c.maison('maison-pot-jaune', 11, 4, 'boutique-pastel', 4, 5); c.maison('arene', 23, 4, 'arene-bourg-pastel', 4, 11); c.maison('maison-crayons', 28, 4)
    c.maison('grand-atelier', 6, 18, 'galerie-pastel', 4, 6); c.maison('maison-pot-bleue', 11, 18, 'maison-de-la-mairesse', 3, 5); c.maison('maison-pot-rose', 23, 18); c.maison('maison-pot-jaune', 28, 18)
    c.pose('fontaine-arc', 17, 14); c.reserve |= {(x, y) for x in range(15, 20) for y in range(12, 17)}; c.pose('statue-palette', 25, 10)
    for x, y in ((13, 11), (20, 11), (13, 17), (20, 17), (4, 12), (29, 12), (15, 24), (18, 24), (15, 3), (18, 3)): c.pose('lampadaire-pinceau', x, y)
    for x, y, a in ((14, 10, 0), (20, 16, -90), (13, 15, 90)): c.pose('banc', x, y, angle=a)
    for x, y in ((9, 11), (8, 24), (26, 23), (21, 8)): c.pose('pot-de-peinture', x, y)
    for x, y, a in ((9, 17, 20), (30, 11, -20), (14, 25, 15)): c.pose('cadre-perdu', x, y, angle=a)
    for x, y in ((14, 16), (20, 13), (18, 10), (15, 17), (12, 14), (21, 15), (7, 9), (27, 20)): c.pose('tache-de-peinture', x, y)
    c.qui('Mairesse Sanguine', 19, 12, 'Bienvenue à Bourg-Pastel. Il était plus joli hier, je te le promets.'); c.qui('Papi Fusain', 14, 11, "De mon temps, on dessinait au charbon. C'était gris, mais on riait bien.")
    c.qui('Tisserande Lavis', 9, 9, "Chaque tissu a sa nuance. Comme les gens !"); c.qui('Petite Craie', 21, 20, "J'ai dessiné une marelle ! Tu veux sauter ?", action='hasard', rayon=2); c.qui('Pâtissière Meringue', 13, 8, "Un gâteau sans couleurs, c'est un gâteau triste.")
    c.qui('Encadreur Onésime', 8, 21, "Un beau cadre, c'est déjà la moitié du tableau."); c.qui('Aquarelliste Bruine', 24, 13, "Un peu d'eau, un peu de couleur, et beaucoup de hasard."); c.qui('Grand-mère Sépia', 27, 9, "Je me souviens de toutes les couleurs. Même de celles qui n'ont pas de nom.")
    c.garnir(['arbre-pastel', 'arbre-crayon'], ['massif-rouges', 'massif-azur', 'massif-dorees', 'massif-violettes', 'buisson-pastel', 'massif-oranges'], 10); return c.fini()

def champs():
    c = Carte('Champs Arc-en-ciel', 30, 24, taux=12, depart=[27, 12], meteo='beau:85, pluie:15', promeneurs=['tournesouris', 'fleurette', 'abeillette'], vent=2,
              rencontres=renc(('tournesouris', 27, 30, 26), ('fleurette', 27, 30, 22), ('abeillette', 27, 30, 22), ('patissou', 28, 30, 14), ('arcenciou', 29, 31, 8), ('bouquetine', 31, 33, 5, 'rare'), ('lucioly', 27, 30, 18, 'nuit')), variantes=nuances(('pastel', 26), ('couchant', 34), ('menthe', 16), ('arcenciel', 2)))
    c.route([(29, 11), (24, 11), (20, 14), (4, 14), (4, 5), (12, 3), (22, 4), (24, 11)]); c.route([(13, 3), (13, 21)], l=1); c.route([(4, 14), (6, 20), (20, 20), (20, 14)], l=1)
    for y in (11, 12): c.passage(29, y, 'bourg-pastel', 1, 13)
    noms = ('rouges', 'oranges', 'dorees', 'vertes', 'azur', 'violettes')
    c.combat('Jardinière Pétale', 10, 9, "Ces fleurs ont perdu leur couleur... mais pas leurs épines !", 'bouquetine:29:pastel, tournesouris:30:couchant', "Tu as la main verte. Et le reste aussi.", 'x+', 3, si='pigment-jaune | !quete:les-trois-pigments')
    c.combat('Botaniste Pollen', 19, 17, "Atchoum ! Pardon. Combat ?", 'abeillor:30, pissenlux:31:menthe', "Atchoum ! C'est... atchoum ! Bien joué.", 'x-', 3); c.combat('Gomette', 6, 11, "[clin] Hop ! Une tache de moins ! Le jaune, c'est démodé.|On efface, on efface... Toi aussi, tu veux être effacé ?", 'serrinou:29:croquis, matoudoux:30:croquis, moufflor:31:croquis', "[pleure] Aïe ! Bon, bon... Reprends-le, ton jaune.|De toute façon, il me faisait éternuer.", argent=1400, vue=0, si='quete:les-trois-pigments & !pigment-jaune', drapeau='pigment-jaune')
    c.qui('Fermier Ocre', 22, 9, "Mes fleurs poussent par couleur. Tout bien rangé, comme mes chaussettes."); c.qui('objet', 3, 21, [], objet=True, donne='graine-calin:3'); c.qui('coffre', 27, 20, [], coffre=True, donne='super-bulle:3'); c.qui('Petit Cousin Pastel', 16, 5, "Un, deux, trois, sept papillons !", action='hasard', rayon=2)
    for y in range(5, 20):
        for x in range(6, 24):
            if c.libre(x, y) and y not in (12, 13, 16) and (x + y // 3) % 7 != 0: c.pose('massif-' + noms[((y - 5) // 2) % 6], x, y)
    c.herbes(26, 6, 3, 3.4); c.herbes(25, 18, 3.4, 3); c.herbes(2.6, 11, 1.6, 6)
    for x, y in ((3, 4), (23, 13), (12, 21)): c.pose('lampadaire-pinceau', x, y)
    c.garnir(['arbre-pastel', 'arbre-crayon'], ['massif-dorees', 'buisson-pastel', 'tache-de-peinture'], 6); return c.fini()

def lac():
    c = Carte('Lac des Reflets', 30, 24, taux=12, depart=[2, 12], meteo='brume:20, beau:70, pluie:10', promeneurs=['miroitin', 'goutelette', 'dauphinou'],
              rencontres=renc(('goutelette', 28, 31, 24), ('mouettine', 28, 31, 20), ('miroitin', 29, 32, 18), ('sorbetin', 28, 31, 14), ('paonbelle', 31, 33, 5, 'rare'), ('koinou', 28, 32, 30, 'eau'), ('perlinou', 28, 32, 20, 'eau'), ('aubelin', 29, 31, 12, 'matin') if 0 else ('aubelin', 29, 31, 10)), variantes=nuances(('lavis', 34), ('pastel', 18), ('menthe', 22), ('arcenciel', 2)))
    c.ellipse(15, 12.5, 9.4, 6.6, '~', '0', .06); c.ellipse(15, 12.5, 2.7, 2.1, 'X', '1', 0)
    c.route([(0, 11), (4, 11), (4, 18), (10, 20), (20, 20), (26, 17), (26, 6), (20, 3), (15, 3), (15, 0)]); c.route([(4, 11), (4, 5), (10, 3), (15, 3)], l=1)
    for y in range(3, 11): 
        if c.sol[y][15] == '~': c.sol[y][15] = 'p'; c.niv[y][15] = '1'
    for y in (11, 12): c.passage(0, y, 'bourg-pastel', 32, 13)
    for x in (15, 16): c.passage(x, 0, 'grotte-des-pigments', 12, 20)
    c.combat('Nageuse Turquoise', 9, 20, "L'eau est bonne ! Enfin, elle est grise. Mais bonne !", 'perlinou:30:lavis, dauphinou:31:lavis', "Plouf.", 'y-', 2); c.combat('Rêveur Azurin', 26, 10, "Je regardais mon reflet. C'est lui qui a commencé.", 'miroitin:31, sorbetin:31:lavis, paonbelle:32:lavis', "Mon reflet dit que tu as gagné.", 'x-', 2)
    c.combat('Gommard', 16, 12, "Halte ! Le bleu, c'est à nous maintenant. On en fait des boulettes.|Et je te préviens : je suis le plus costaud des Gommes !", 'mimouton:31:croquis, tortuplage:31:croquis, clouchaton:32:croquis', "[surprise] Mais... tu m'as tout ramolli !|Tiens, ton bleu. J'en ai plein les doigts.", argent=1500, vue=0, si='quete:les-trois-pigments & pigment-jaune & !pigment-bleu', drapeau='pigment-bleu')
    c.qui('Pêcheur Cobalt', 5, 15, "Ici, on ne pêche pas le poisson. On pêche son reflet."); c.qui('coffre', 24, 21, [], coffre=True, donne='super-soin:3'); c.qui('objet', 14, 14, [], objet=True, donne='perle-sirene:1')
    for x, y in ((9, 9), (20, 9), (21, 15), (10, 16), (12, 8), (19, 17), (8, 13)): c.pose('nenuphar', x, y) if c.sol[y][x] == '~' else None
    for x, y in ((3, 10), (3, 18), (25, 5), (14, 4)): c.pose('lampadaire-pinceau', x, y)
    c.pose('cadre-perdu', 13, 12, angle=30); c.pose('arbre-pastel', 13, 11); c.herbes(26, 21, 3, 2); c.herbes(3, 3, 2.4, 2.4); c.herbes(23, 2.6, 4, 1.8); c.herbes(2.6, 20.6, 2, 2.2)
    c.garnir(['arbre-pastel'], ['massif-azur', 'massif-violettes', 'buisson-pastel', 'roseaux', 'massif-azur'], 12); return c.fini()

def grotte():
    c = Carte('Grotte des Pigments', 24, 22, sol='c', ambiance='grotte', taux=11, depart=[12, 19], promeneurs=['cristalin', 'prismalion'], entrees=[{'type': 'sortie', 'x': 12, 'y': 21}],
              rencontres=renc(('cristalin', 30, 33, 26), ('taupinox', 30, 33, 22), ('chocomou', 30, 33, 18), ('chauvillon', 30, 33, 18), ('verrelet', 31, 33, 12), ('gemmarok', 33, 35, 4, 'rare')), variantes=nuances(('couchant', 24), ('lavis', 18), ('encre', 20), ('arcenciel', 3)))
    c.rect(0, 0, 23, 21, 'g', '3'); c.base = 'c'
    for e in ((12, 18, 4.6, 3), (5, 13, 3.8, 3.4), (18.5, 13, 4, 3.4), (12, 5, 5.4, 3.6)): c.ellipse(*e, 'c', '1', .05)
    c.route([(12, 18), (6, 13)], 'c'); c.route([(12, 18), (18, 13)], 'c'); c.route([(11, 13), (11, 6)], 'c'); c.route([(5, 13), (18, 13)], 'c'); c.route([(12, 21), (12, 17)], 'c', 1)
    c.passage(12, 21, 'lac-des-reflets', 15, 1)
    for x in (11, 12): c.qui('barriere', x, 10, ["Un rideau de cristal ferme le passage. Trois dalles brillent quelque part dans la grotte..."] if 0 else ["Un rideau de cristal ferme le passage. Deux dalles brillent dans la grotte, une de chaque côté..."], barriere=True, drapeau='pigment-dalle-1 & pigment-dalle-2' if 0 else 'pigment-rideau')
    c.qui('rocher', 5, 13, [], rocher=True); c.qui('plaque', 3, 13, [], plaque=True, drapeau='pigment-dalle-1'); c.qui('rocher', 19, 12, [], rocher=True); c.qui('plaque', 19, 10, [], plaque=True, drapeau='pigment-dalle-2')
    c.qui('interrupteur', 14, 17, ["Les deux dalles brillent. Le levier tourne tout seul, clic, clic, clic !|Au nord, le rideau de cristal se met à fondre..."], interrupteur=True, drapeau='pigment-rideau', si='pigment-dalle-1 & pigment-dalle-2')
    c.qui('Levier endormi', 14, 17, ["Un vieux levier, bien coincé.", "Dessous, un petit dessin : deux rochers, deux dalles... et un sourire."], panneau=True, si='!pigment-dalle-1 | !pigment-dalle-2')
    c.qui('Prismalion', 12, 4, ["Un grand fauve de cristal dort sur le dernier pigment, le rouge.|Il ouvre un œil. L'encre lui coule du museau : il a l'air perdu..."], animone='prismalion', niveau=36, variante='encre', gardien=True, drapeau='pigment-rouge', donne='bonbon-dore:2', argent=3000, si='quete:les-trois-pigments & pigment-bleu')
    c.combat('Mineur Vermillon', 17, 14, "Je cherche le rouge depuis trente ans. Trente ans ! En garde !", 'cristalin:32:couchant, taupiforet:33:couchant', "Bah. Trente ans et un jour.", 'x-', 2); c.qui('coffre', 15, 4, [], coffre=True, donne='eclat-cristal:5'); c.qui('objet', 3, 15, [], objet=True, donne='quartz-rose:1')
    for x, y in ((8, 16), (16, 19), (2, 12), (21, 14), (8, 4), (16, 6), (15, 2), (9, 2), (21, 11), (7, 11)): c.pose('cristal-pigment', x, y) if c.sol[y][x] == 'c' and c.niv[y][x] == '1' and (x, y) not in c.reserve else None
    for x, y, k in ((8, 5, '#ff9f9a'), (16, 5, '#ff9f9a'), (4, 11, '#ffe08a'), (20, 13, '#8fd0ff'), (12, 17, '#e0c0ff')): c.hab.append({'nom': 'lumiere', 'x': x, 'y': y, 'lumiere': k, 'rayon': 220, 'vacille': False, 'id': len(c.hab) + 1})
    for y in range(22):
        for x in range(24):
            if c.niv[y][x] == '3' and c.h(9) == 0 and (x, y) not in c.reserve: c.pose('cristal-pigment' if c.h(3) == 0 else 'stalagmite', x, y)
            elif c.libre(x, y) and c.niv[y][x] == '1' and c.h(16) == 0: c.pose('tache-de-peinture', x, y)
    return c.fini()

def foret():
    c = Carte("Forêt d'Encre", 28, 26, sol='k', ambiance='foret', taux=13, depart=[14, 23], meteo='brume:50, pluie:20, beau:30', promeneurs=['hiboulune', 'fantochat', 'corbouille'],
              rencontres=renc(('hiboulune', 32, 35, 24), ('araignette', 32, 35, 22), ('fantochat', 32, 35, 20), ('corbouille', 32, 35, 18), ('marionnuit', 34, 36, 6, 'rare'), ('spectrou', 32, 35, 16, 'nuit')), variantes=nuances(('encre', 40), ('croquis', 20, '!quete:les-couleurs-envolees:finie'), ('arcenciel', 3), ('pastel', 24, 'quete:les-couleurs-envolees:finie')))
    c.route([(13, 25), (13, 20), (5, 19), (5, 12), (11, 11), (11, 6), (20, 5), (14, 6)], '='); c.route([(13, 20), (22, 19), (22, 12), (16, 13)], '=', 1); c.route([(20, 5), (24, 8), (22, 12)], '=', 1); c.ellipse(18, 15.5, 2.6, 1.8, 'W', '0'); c.ellipse(6, 5, 3, 2.4, 'W', '0')
    for x in (13, 14): c.passage(x, 25, 'bourg-pastel', 17, 1)
    c.maison('tour-croquis', 14, 3); c.passage(14, 5, 'tour-du-croquis', 6, 13, si='quete:les-couleurs-envolees | quete:les-couleurs-envolees:finie', refus="Une tour de papier se dresse derrière les arbres, mais la porte n'est qu'un dessin...|Quelqu'un à Bourg-Pastel sait peut-être comment l'ouvrir.")
    c.combat('Calligraphe Plumbago', 6, 16, "Une goutte d'encre, un combat. Une phrase complète.", 'corbouille:34:encre, fantochat:34:encre', "Point final.", 'x+', 2); c.combat('Poétesse Indigo', 20, 6, "« Forêt d'encre, forêt sombre... » Tu connais la suite ? Non ? En garde !", 'hiboulune:35:encre, marionnuit:35:encre, spectrou:35', "« ... où même les ombres font de l'ombre. » Voilà la suite.", 'x-', 2)
    c.qui('Gommard', 15, 22, ["[gene] Moi, je garde la forêt. Mais discrètement.|Gribouille est là-haut, dans la tour. Sois gentil avec lui, hein ?"], si='badge-palette & !quete:les-couleurs-envolees:finie'); c.qui('coffre', 25, 17, [], coffre=True, donne='hyper-bulle:2'); c.qui('coffre', 3, 9, [], coffre=True, donne='bonbon-dore:2'); c.qui('source', 9, 21, ["Une source d'encre claire. On y voit les étoiles, même en plein jour.", "Tes Animones trempent une patte : les voilà en pleine forme !"], source=True)
    for x, y in ((12, 22), (15, 19), (4, 14), (10, 9), (21, 4), (11, 5), (17, 4)): c.pose('lampadaire-pinceau', x, y)
    for x, y in ((8, 15), (17, 9), (24, 14), (15, 7)): c.pose('feuille-dessin', x, y)
    c.herbes(9, 15.5, 3, 2.2, 'hautes-herbes-foret'); c.herbes(18, 9.5, 3.4, 2, 'hautes-herbes-foret'); c.herbes(24, 22, 3, 2, 'hautes-herbes-foret'); c.herbes(19, 22, 3, 2, 'hautes-herbes-foret')
    c.garnir(['arbre-encre'], ['arbre-encre', 'arbre-encre', 'encrier', 'feuille-dessin', 'arbre-encre', 'champignons'], 20); return c.fini()

def dedans(nom, L, H, sol, mur, porte, retour, decs, habs, props=None, tapis=None, **k):
    s = [[sol] * L for _ in range(H)]
    if tapis:
        x0, y0, x1, y1, t = tapis
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): s[y][x] = t
    s[porte[1]][porte[0]] = 'B'; dec = [dict(type=t, x=x, y=y) for t, x, y in decs]
    return {'nom': nom, 'largeur': L, 'hauteur': H, 'sol': [''.join(r) for r in s], 'hauteurs': ['1' * L] * H, 'decor': dec, 'decors': {t: {'bloque': 1, **({'lumiere': 1} if t in ('lampe', 'cheminee') else {})} for t in sorted({d['type'] for d in dec}) if t not in ('feuille-dessin', 'tache-de-peinture')},
            'maisons': [], 'entrees': [], 'habitants': [{**h, 'id': i + 1} for i, h in enumerate(habs)], 'passages': [{'x': porte[0], 'y': porte[1], 'carte': retour[0], 'vx': retour[1], 'vy': retour[2], 'porte': 'y+'}], 'ambiance': 'interieur', 'taux': 0, 'rencontres': [], 'interieur': True, 'mur': mur, 'region': 4, **k}
def pnj(nom, x, y, texte, **k): return {'nom': nom, 'x': x, 'y': y, 'texte': texte if isinstance(texte, list) else [texte], **k}
def app(nom, x, y, t, eq, v, r): return pnj(nom, x, y, t, dresseur=True, equipe=eq, argent=1300, vaincu=[v], regard=r, vue=2)

CARTES = {
    'sentier-des-pinceaux': sentier, 'bourg-pastel': bourg, 'champs-arc-en-ciel': champs, 'lac-des-reflets': lac, 'grotte-des-pigments': grotte, 'foret-d-encre': foret,
    'nid-pastel': lambda: dedans('Nid de Bourg-Pastel', 8, 7, 'b', '#ffe6ef', (3, 6), ('bourg-pastel', 6, 6), [('panier', 0, 0), ('panier', 1, 0), ('panier', 6, 0), ('cheminee', 7, 0), ('comptoir', 2, 1), ('comptoir', 4, 1), ('plante', 0, 4), ('canape', 7, 4), ('plante', 7, 6)],
        [pnj('Infirmière Guimauve', 3, 1, "Bienvenue au Nid de Bourg-Pastel ! Un câlin, une couverture, et ça repart.", soigne=True), pnj('Modèle Camée', 6, 4, "Je pose pour les peintres. C'est fatigant de ne rien faire, tu sais !")], tapis=(2, 3, 4, 4, 's')),
    'boutique-pastel': lambda: dedans('Boutique des Couleurs', 8, 6, 'j', '#fff2d0', (4, 5), ('bourg-pastel', 11, 6), [('etagere-pots', x, 0) for x in (0, 1, 2, 5, 6)] + [('plante', 7, 0), ('comptoir', 3, 2), ('comptoir', 5, 2), ('plante', 0, 4), ('lampe', 7, 4)],
        [pnj('Marchand Gouache', 4, 1, "Rouge, bleu, jaune ! Enfin, en ce moment, c'est surtout gris.", vend=['super-bulle', 'hyper-bulle', 'super-soin', 'grande-baie', 'bonbon-calin', 'nectar', 'etoile-reveil', 'bulle-lumiere', 'repulsif', 'plume-retour', 'meuble-chevalet', 'meuble-palette', 'meuble-pot-crayons', 'meuble-tapis-arc'])]),
    'arene-bourg-pastel': lambda: dedans('Arène de la Palette', 9, 12, 'H', '#f4e6ff', (4, 11), ('bourg-pastel', 23, 6), [('colonne-int', 0, 0), ('colonne-int', 8, 0), ('cadre-perdu', 2, 0), ('cadre-perdu', 6, 0), ('pot-de-peinture', 0, 2), ('pot-de-peinture', 8, 2), ('colonne-int', 0, 4), ('colonne-int', 8, 4), ('lampe', 0, 6), ('lampe', 8, 6), ('pot-de-peinture', 0, 8), ('pot-de-peinture', 8, 8)] + [('tache-de-peinture', x, y) for x, y in ((2, 3), (6, 5), (3, 8), (6, 9), (2, 6))],
        [pnj('Championne Iris', 4, 1, ["[clin] Bienvenue dans mon atelier ! Ici, chaque combat est un tableau.|Mes Animones changent de couleur comme je change d'humeur. Montre-moi ta palette !"], dresseur=True, equipe='cameleclat:34:couchant, bouquetine:34:pastel, paonbelle:35:lavis, patissoleil:35:menthe, arcensoleil:37:arcenciel', argent=6000, vaincu=["[joie] Quelle composition ! Quel sens du contraste !|Le Badge Palette est à toi. Porte-le de travers, c'est plus artistique."], drapeau='badge-palette', revanche='cameleclat:52:couchant, prismalion:53:lavis, paonstellaire:54:pastel, patissoleil:53:menthe, bouquetine:54:pastel, arcensoleil:56:arcenciel', revancheSi='quete:les-couleurs-envolees:finie'),
         app('Apprenti Carmin', 2, 7, "Première couche : le rouge !", 'braisou:32:couchant, tisonnet:32, chocomou:33:couchant', "Ça a bavé. Va voir la championne !", 'x+'), app('Apprentie Cyane', 6, 4, "Deuxième couche : le bleu !", 'goutelette:32:lavis, miroitin:33, sorbetin:33:lavis', "Je suis toute diluée...", 'x-'),
         pnj('Guide de l\'arène', 2, 10, ["La championne Iris mélange les types comme des couleurs.", "Un conseil : emmène une équipe variée. Et des Super Soins."])], tapis=(4, 1, 4, 10, 's')),
    'galerie-pastel': lambda: dedans('La Galerie', 9, 7, 'H', '#e8f4fb', (4, 6), ('bourg-pastel', 6, 20), [('cadre-perdu', x, 0) for x in (1, 3, 5, 7)] + [('plante', 0, 0), ('plante', 8, 0), ('statue-chat', 0, 4), ('canape', 8, 3), ('lampe', 0, 6), ('lampe', 8, 6)],
        [pnj('Conservateur Vernis', 4, 2, "On ne touche pas. On ne souffle pas. On peut soupirer, mais loin des toiles."), pnj('Tableau du nord', 1, 1, ["« Le bourg sous la neige ».", "Sous la peinture, quelqu'un a gratté un petit mot : « Cherche là où l'eau dort debout. »"], panneau=True), pnj('Tableau du sud', 7, 1, ["« Autoportrait d'un inconnu ».", "Il n'y a qu'un contour, sans couleur. Une larme est dessinée au crayon."], panneau=True)], tapis=(3, 3, 5, 5, 'y')),
    'maison-de-la-mairesse': lambda: dedans('Maison de la mairesse', 8, 6, 'a', '#ffe8d8', (3, 5), ('bourg-pastel', 11, 20), [('bibliotheque', 0, 0), ('bibliotheque', 1, 0), ('cheminee', 4, 0), ('plante', 7, 0), ('table', 5, 3), ('lampe', 0, 4), ('plante', 7, 5)], [pnj('Petit Siena', 2, 3, "Maman est mairesse. Moi, je suis chef des crayons. C'est plus important.")], tapis=(2, 2, 4, 3, 's')),
    'tour-du-croquis': lambda: dedans('La Tour du Croquis', 13, 14, 'Z', '#eeeaf2', (6, 13), ('foret-d-encre', 14, 5), [('encrier', 0, 0), ('encrier', 12, 0), ('arbre-encre', 1, 3), ('arbre-encre', 11, 3), ('cadre-perdu', 3, 0), ('cadre-perdu', 9, 0), ('lampe', 0, 7), ('lampe', 12, 7), ('encrier', 0, 11), ('encrier', 12, 11)] + [('feuille-dessin', x, y) for x, y in ((3, 4), (9, 5), (2, 9), (10, 10), (5, 11), (8, 2))],
        [pnj('Gribouille', 6, 3, "[triste] ...", si='!quete:les-couleurs-envolees:finie'), pnj('Gomette', 3, 7, "[gene] On voulait juste qu'il arrête de pleurer. Alors on a tout effacé, pour que tout le monde soit pareil.", si='!quete:les-couleurs-envolees:finie'), pnj('Vieux carnet', 6, 3, ["Un carnet de croquis, ouvert à la dernière page.", "« Merci. Signé : moi, en couleurs. »"], panneau=True, si='quete:les-couleurs-envolees:finie')]),
}
TENUES = {'Mairesse Sanguine': 'yeux:grands-cils:6a3a2a,cheveux:chignon:b8503a,haut:cape:d8604a,bas:jupe-plissee:8a3a3a,chaussures:babies:6b4426,chapeau:haut-de-forme:d8604a,accessoire:medaillon:f2c14e', 'Papi Fusain': 'yeux:endormis:4a4a4a,cheveux:degarni:c8c8d0,barbe:barbe-longue:d8d8e0,haut:gilet-capuche:6a6a78,bas:pantalon:4a4a58,chaussures:bottes:3a3a44',
    'Tisserande Lavis': 'yeux:grands:4a7a9a,cheveux:longs:8ab8d8,haut:robe-petales:9ac8e8,bas:collants:e8f0f8,chaussures:babies:6a98b8,accessoire:echarpe:c8b0f0', 'Petite Craie': 'yeux:petillants:6a5a9a,cheveux:couettes:f4d88a,haut:salopette:ffadcb,bas:short:ffadcb,chaussures:baskets:ffffff,chapeau:noeud:8fc8f0,taille:82',
    'Pâtissière Meringue': 'yeux:grands:7a4a3a,cheveux:boucles:f4c8d8,haut:tablier-chef:fff4f8,bas:jupe:ffb8d0,chaussures:babies:d88aa8,chapeau:toque-chef:ffffff', 'Encadreur Onésime': 'yeux:fins:4a3a2a,cheveux:raie:5a4030,barbe:moustache:5a4030,haut:chemise-carreaux:c8904a,bas:pantalon:5a4a3a,chaussures:bottes:4a3424,accessoire:lunettes:2b2236',
    'Aquarelliste Bruine': 'yeux:grands:3a6a8a,cheveux:carre-frange:6a8ab0,haut:cire-pluie:8fc8f0,bas:jean:5a7aa0,chaussures:bottes-pluie:f2c14e,accessoire:sacoche:c89a62', 'Grand-mère Sépia': 'yeux:endormis:6a4a3a,cheveux:chignon:e8e0d8,haut:robe:c8a078,bas:collants:e8d8c8,chaussures:babies:8a6a4a,accessoire:lunettes:8a6a4a',
    'Championne Iris': 'yeux:grands-cils:8a5ac8,cheveux:vagues:b088e8,haut:champion:ffadcb,bas:pantalon-large:8fc8f0,chaussures:bottes-champion:f2c14e,chapeau:serre-tete:ffe07a,accessoire:echarpe:ff8f8a', 'Apprenti Carmin': 'yeux:malins:8a2a2a,cheveux:petard:d8403a,haut:teddy:e85a4a,bas:jean:5a3a4a,chaussures:montantes:ffffff', 'Apprentie Cyane': 'yeux:petillants:2a6a9a,cheveux:queue-haute:4ab8e0,haut:sweat:6ac8f0,bas:short-jean:4a7ab0,chaussures:baskets:ffffff',
    'Gribouille': 'peau::e6e4ea,yeux:petits:4a4660,cheveux:bataille:b8b4c4,haut:sweat:cfccd8,bas:pantalon:b4b0c0,chaussures:chaussures:9a96a8,taille:86', 'Gomette': 'peau::f4e8ec,yeux:malins:4a4660,cheveux:macarons:f0c0cc,haut:robe-volants:f6d4dc,bas:collants:ffffff,chaussures:babies:8fb0d8,chapeau:bandeau:8fb0d8,taille:90', 'Gommard': 'peau::e8ecf4,yeux:ronds:4a4660,cheveux:rase:a8b8d8,haut:salopette:a8c0e4,bas:pantalon:a8c0e4,chaussures:bottes:f0c0cc,taille:112',
    'Infirmière Guimauve': 'yeux:grands:7a5a8a,cheveux:carre:ffc8dc,haut:robe:ffffff,bas:collants:ffe4ee,chaussures:babies:ff9fc0,chapeau:serre-tete:ff9fc0', 'Marchand Gouache': 'yeux:ronds:3a4a2a,cheveux:afro:5a3a2a,haut:chemise-fleurie:f2a83c,bas:pantalon:4a7a6a,chaussures:sandales:8a5a34', 'Conservateur Vernis': 'yeux:fins:3a3a4a,cheveux:raie:3a3040,barbe:bouc:3a3040,haut:champion:3a4a7a,bas:pantalon:2a3050,chaussures:chaussures:2b2236,accessoire:papillon:d8604a',
    'Fermier Ocre': 'yeux:ronds:5a3a1a,cheveux:courts:c88a3a,haut:chemise-carreaux:d8a03c,bas:pantalon:6a5a3a,chaussures:bottes:5a4024,chapeau:paille:f0d078', 'Pêcheur Cobalt': 'yeux:endormis:2a4a8a,cheveux:milongs:4a5a7a,barbe:collier:4a5a7a,haut:mariniere:3a6ac0,bas:bermuda-cargo:c8b890,chaussures:sandales:6a4a2a,chapeau:explorateur:3a6ac0', 'Petit Siena': 'yeux:grands:6a3a1a,cheveux:bataille:a8502a,haut:tshirt:ffb878,bas:short:6a8ab0,chaussures:baskets:ffffff,taille:82',
    'Petit Cousin Pastel': 'yeux:grands:4a7a5a,cheveux:boucles:f8e0a0,haut:sweat-chat:b8ecc0,bas:short:8fc8f0,chaussures:baskets:ffadcb,taille:80', 'Modèle Camée': 'yeux:grands-cils:5a4a3a,cheveux:vagues:d8a878,haut:robe-patineuse:e8d0c0,bas:collants:f8ece0,chaussures:babies:c89a82,chapeau:couronne-fleurs:ffadcb', 'Mineur Vermillon': 'yeux:petits:4a2a1a,cheveux:courts:8a3a2a,barbe:barbe-courte:8a3a2a,haut:salopette:c8503a,bas:pantalon:6a4a3a,chaussures:bottes:4a3424,chapeau:casque:f2c14e',
    'Calligraphe Plumbago': 'yeux:fins:2a2a3a,cheveux:samourai:2a2a3a,haut:kimono:4a4660,bas:pantalon-large:3a3650,chaussures:sandales:2b2236', 'Poétesse Indigo': 'yeux:grands-cils:4a3a8a,cheveux:longs:3a3a6a,haut:cape-nuit:4a4a9a,bas:jupe:3a3a7a,chaussures:bottines-nuit:2b2236', 'Nageuse Turquoise': 'yeux:petillants:2a8a8a,cheveux:queue:3aa8a8,haut:tshirt:6ad8d0,bas:short-plage:ffadcb,chaussures:tongs:ffe07a,chapeau:masque-tuba:ffe07a,accessoire:bouee-canard:ffe07a', 'Rêveur Azurin': 'yeux:endormis:4a7ac8,cheveux:meche:8ab8f0,haut:gilet-capuche:a8c8f4,bas:jean:5a7ab0,chaussures:skate:ffffff',
    'Jardinière Pétale': 'yeux:grands:5a8a4a,cheveux:couettes:f0a0b8,haut:salopette:8fd0a8,bas:pantalon:8fd0a8,chaussures:bottes:c86a8a,chapeau:chapeau-soleil:ffe8b0', 'Botaniste Pollen': 'yeux:ronds:6a5a1a,cheveux:brosse:d8b84a,haut:blouson-aventure:c8c06a,bas:pantalon-cargo:7a7a4a,chaussures:randonnee:5a4a2a,accessoire:lunettes:4a4a2a', 'Peintre du dimanche Gaspard': 'yeux:ronds:4a3a2a,cheveux:boucles:7a5030,barbe:favoris:7a5030,haut:chemise-carreaux:8fc8f0,bas:pantalon:c8b088,chaussures:chaussures:6b4426,chapeau:paille:f0d8a0', 'Apprentie Mine': 'yeux:petits:3a3a4a,cheveux:carre:5a5a6a,haut:tshirt:e8e4dc,bas:jupe-plissee:6a6a8a,chaussures:babies:2b2236,chapeau:bandeau:ff8f8a'}

# ------------------------------------------------------------------------------------------------ les variantes de couleur du val
VARI = [{'id': 'pastel', 'nom': 'Pastel', 'poids': 0, 'commune': True, 'saturation': .72, 'clarte': 1.16, 'teinte': '#ffe6f2', 'rotation': -14}, {'id': 'menthe', 'nom': 'Menthe', 'poids': 0, 'commune': True, 'rotation': 104, 'saturation': .8, 'clarte': 1.08, 'teinte': '#e4fff0'},
        {'id': 'lavis', 'nom': 'Lavis bleu', 'poids': 0, 'commune': True, 'rotation': 196, 'saturation': .85, 'clarte': 1.05, 'teinte': '#dceeff'}, {'id': 'couchant', 'nom': 'Couchant', 'poids': 0, 'commune': True, 'rotation': -48, 'saturation': 1.15, 'teinte': '#ffdcc0'},
        {'id': 'encre', 'nom': 'Encre', 'poids': 0, 'commune': True, 'rotation': 236, 'saturation': .5, 'clarte': .72, 'teinte': '#c4bcf4'}, {'id': 'croquis', 'nom': 'Croquis', 'poids': 0, 'commune': True, 'saturation': .04, 'clarte': 1.12, 'teinte': '#f8f4ff'},
        {'id': 'arcenciel', 'nom': 'Arc-en-ciel', 'poids': 1, 'rotation': 40, 'saturation': 1.35, 'clarte': 1.08, 'formes': []}]
def arc_accessoire():
    """un petit arc-en-ciel au-dessus de la tête, posé sur deux nuages"""
    f = []
    for i, c in enumerate(ARC):
        r = .72 - i * .075
        for k in range(7): a = math.radians(12 + k * 26); f.append({'forme': 'boite', 'pos': [round(math.cos(a) * r, 3), round(.1 + math.sin(a) * r, 3), 0], 'taille': [round(r * .235, 3), .038, .06], 'rot': [0, 0, round(math.degrees(a) + 90, 1)], 'couleur': c, 'lum': .35, 'detail': 'petit'})
    for s in (-1, 1): f.append({'forme': 'sphere', 'pos': [s * .55, .1, 0], 'taille': [.24, .16, .17], 'couleur': '#ffffff', 'detail': 'petit'}); f.append({'forme': 'sphere', 'pos': [s * .7, .06, .05], 'taille': [.15, .11, .12], 'couleur': '#f4f8ff', 'detail': 'petit'})
    return f

# ------------------------------------------------------------------------------------------------ les meubles et objets du val
def meubles():
    M = {}
    m = Modele(); DEC['cadre-perdu'][1](m); M['chevalet'] = ('Chevalet du val', 1800, "Un petit tableau du Val d'Aquarelle, sur son chevalet.", m, {})
    m = Modele(); m.f('cylindre', (0, .9, -.4), (.42, .05, .34), '#e8c08a', (90, 0, 0), 'bois-doux', 1, seg=18); [m.boule(math.cos(math.radians(20 + i * 33)) * .28, .92 + math.sin(math.radians(20 + i * 33)) * .22, -.36, .07, .06, .03, c, seg=8, lat=5) for i, c in enumerate(ARC)]; m.tube(0, .35, -.42, .05, .7, BOIS, seg=8); m.tube(0, .03, -.4, .24, .06, BOIS2, seg=12); M['palette'] = ('Grande palette', 2200, "La palette de Bourg-Pastel, en décoration. Les couleurs ne sèchent jamais.", m, {})
    m = Modele(); m.tube(0, .1, 0, .09, .2, '#ffadcb', seg=10); [m.tube(x, .25, z, .018, .26, c, seg=5, rot=(z * 90, 0, -x * 130)) for x, z, c in ((-.04, 0, ROUGE), (.04, .02, BLEU), (0, -.04, JAUNE), (.01, .045, VERT), (-.03, .035, VIOLET))]; M['pot-crayons'] = ('Pot à crayons', 700, "Cinq crayons de couleur, toujours bien taillés.", m, {'petit': True})
    m = Modele(); [m.tube(0, .008 + i * .0035, 0, .92 - i * .14, .014, c, seg=20) for i, c in enumerate(ARC)]; M['tapis-arc'] = ('Tapis arc-en-ciel', 1600, "Un tapis tout rond, avec toutes les couleurs du val.", m, {'plat': True})
    return M
OBJETS = [{'id': 'nuancier', 'nom': 'Nuancier', 'type': 'cle', 'prix': 0, 'description': "Un éventail de couleurs offert par Lavis. On y note chaque nuance d'Animone rencontrée au Val d'Aquarelle."}, {'id': 'plume-de-gribouille', 'nom': 'Plume de Gribouille', 'type': 'cle', 'prix': 0, 'description': "La première chose que Gribouille a dessinée en couleurs. Il te l'a donnée."}]

# ------------------------------------------------------------------------------------------------ les quêtes du val
Q = quetes3d.NOUVELLES; _n = len(Q); _a = len(quetes3d.ACTEURS); quete, acteur = quetes3d.quete, quetes3d.acteur
acteur('bourg-trefle', 18, 9, 'Peintre Lavande', 'yeux:grands-cils:7a5ab0,cheveux:chignon:9a7ad0,haut:tablier-chef:fdf6e8,bas:jupe:b8a0e4,chaussures:babies:6a4a8a,chapeau:bandeau:ffadcb,accessoire:sacoche:c89a62', ['Un bon tableau, on a envie d\'y entrer.', 'Au sens propre, je veux dire.'], si='badges-r1-1')
P1, P2, P3, P4 = 'le-tableau-pale', 'les-trois-pigments', 'le-badge-palette', 'les-couleurs-envolees'
quete(P1, 'Le tableau pâle', ('bourg-trefle', 'Peintre Lavande'), "Le grand tableau de Lavande perd ses couleurs, un peu plus chaque jour. Elle en est sûre : quelque chose ne va pas DEDANS.",
      "[triste] Regarde mon tableau. Hier encore, il y avait un arc-en-ciel entier.|Je crois que quelqu'un vole ses couleurs... de l'intérieur.", "[surprise] Des Gommes ? Et un inconnu tout gris ?|Alors c'est vrai, ce que racontait ma grand-mère : dans les tableaux, il y a des gens.",
      [aller('sentier-des-pinceaux', "Entrer dans le tableau géant de Bourg-Trèfle", "[surprise] Ça sent la peinture fraîche... Tu es DANS le tableau !|Mais tout est si pâle. L'herbe, les arbres, le ciel...", lieu=True), chercher('sentier-des-pinceaux', 4, 'Ramasser les gouttes de couleur tombées sur le sentier', "Une goutte de couleur ! Elle tremble un peu.", modele='goutte-de-couleur'),
       parler('bourg-pastel', 'Mairesse Sanguine', 'Parler à la mairesse de Bourg-Pastel', "[surprise] Quelqu'un du dehors ? Avec de la VRAIE couleur sur les joues ?!|Nos couleurs s'envolent, une par une. Des petites Gommes les effacent la nuit.|Et derrière elles, il y a quelqu'un. Tout gris. On l'appelle Gribouille.")],
      {'argent': 1200, 'objets': ['bulle-lumiere:3']}, genre='histoire', si='badges-r1-1', question='Tu veux bien aller voir ?', oui="J'y vais !", merci="Merci ! Pose la main sur la toile, et... respire un grand coup.")
quete(P2, 'Les trois pigments', ('bourg-pastel', 'Mairesse Sanguine'), "Trois pigments tiennent toutes les couleurs du val : le jaune des champs, le bleu du lac et le rouge de la grotte. Les Gommes les ont pris.",
      "Avec trois pigments, on fait toutes les couleurs du monde. Le jaune, le bleu, le rouge.|Les Gommes les ont volés tous les trois. Sans eux, le val va s'effacer pour de bon.", "[pleure] Regarde... Regarde le village !|Mes murs sont roses. J'avais oublié que mes murs étaient roses.",
      [{'type': 'drapeau', 'drapeau': 'pigment-jaune', 'texte': 'Reprendre le jaune à Gomette (Champs Arc-en-ciel, à l\'ouest)', 'carte': 'champs-arc-en-ciel'}, {'type': 'drapeau', 'drapeau': 'pigment-bleu', 'texte': "Reprendre le bleu à Gommard (l'île du Lac des Reflets, à l'est)", 'carte': 'lac-des-reflets'},
       {'type': 'drapeau', 'drapeau': 'pigment-rouge', 'texte': 'Trouver le rouge au fond de la Grotte des Pigments (au nord du lac)', 'carte': 'grotte-des-pigments'}],
      {'argent': 2500, 'objets': ['super-soin:3', 'bonbon-dore:1']}, genre='histoire', apres=P1)
quete(P3, 'La championne aux mille couleurs', ('bourg-pastel', 'Papi Fusain'), "Une vague d'encre barre la route du nord. Seule la championne Iris sait la faire sécher, et elle ne donne son secret qu'à ceux qui la battent.",
      "Le Gribouille se cache au nord, derrière la vague d'encre.|Pour passer, il faut le Badge Palette. Et pour l'avoir... il faut battre ma petite-fille. Bon courage !", "[rire] Elle a perdu ? Elle ?! Oh, qu'elle va bouder !|Le chemin du nord est ouvert. Et entre nous : Gribouille n'est pas méchant. Il est seul.",
      [parler('galerie-pastel', 'Conservateur Vernis', "Se renseigner sur Gribouille à la Galerie", "Gribouille ? Regardez cette toile : « Autoportrait d'un inconnu ». Un contour, sans couleur.|Le peintre est parti avant de le finir. C'est lui, je crois. Il a vu tous les autres recevoir leurs couleurs.|Sauf lui."), {'type': 'drapeau', 'drapeau': 'badge-palette', 'texte': 'Battre la championne Iris (arène de Bourg-Pastel)', 'carte': 'arene-bourg-pastel'}],
      {'argent': 2000, 'objets': ['hyper-bulle:2']}, genre='histoire', apres=P2)
quete(P4, 'Les Couleurs envolées', ('bourg-pastel', 'Mairesse Sanguine'), "Au bout de la Forêt d'Encre, il y a une tour de papier. Gribouille y vit, tout seul, avec les couleurs des autres. Il est temps d'aller lui parler.",
      "Papi Fusain t'a raconté ? Un dessin jamais fini...|Va le voir, je t'en prie. Pas pour le punir. Pour le ramener.", "[joie] Écoutez tous ! Ce soir, on dresse la grande table !|Et la première chaise, c'est pour Gribouille.",
      [chercher('foret-d-encre', 3, "Rassembler 3 cœurs de couleur dans la Forêt d'Encre", "Un cœur de couleur ! Il est tout chaud.", modele='coeur-lumiere', textes=["Un mot est accroché : « Personne ne m'a colorié. »", "Un mot est accroché : « Si tout est gris, je serai comme tout le monde. »", "Un mot est accroché : « Pardon pour le rose. »"]),
       parler('tour-du-croquis', 'Gribouille', 'Parler à Gribouille, en haut de la tour', "[colere] Va-t'en ! Toi, tu es plein de couleurs ! Tu ne peux pas comprendre !|On m'a dessiné, et puis on m'a oublié. Alors j'ai effacé les autres. Comme ça, on est pareils !", equipe='chauvombre:36:croquis, laindoux:36:croquis, prismalion:37:croquis, dragonneau:38:croquis', argent=4000),
       faire('geste:coeur', 1, 'Envoyer un cœur à Gribouille (la roue des gestes)', 'tour-du-croquis', pres='Gribouille'),
       parler('tour-du-croquis', 'Gribouille', 'Donner enfin une couleur à Gribouille', "[pleure] Tu... tu n'es pas fâché ?|Personne ne m'avait jamais demandé ça. Une couleur... rien que pour moi ?", question='Quelle couleur pour Gribouille ?',
              reponses=[bon('Le rouge du courage', "[joie] Rouge... Je suis ROUGE ! Je me sens grand !", actions=[{'type': 'drapeau', 'drapeau': 'gribouille-rouge'}]), bon('Le bleu du rêve', "[joie] Bleu... Comme le ciel quand il est content !", actions=[{'type': 'drapeau', 'drapeau': 'gribouille-bleu'}]), bon('Le jaune du rire', "[rire] Jaune ! Ha ha ! Ça chatouille !", actions=[{'type': 'drapeau', 'drapeau': 'gribouille-jaune'}])]),
       objet('gateau-etoile', 1, 'bourg-pastel', 'Apporter un Gâteau Étoilé pour la fête (cuisine, boutiques)'), faire('photo', 1, 'Prendre la photo de la fête, à Bourg-Pastel', 'bourg-pastel')],
      {'argent': 8000, 'objets': ['plume-de-gribouille:1', 'bonbon-dore:3'], 'drapeaux': ['titre:Coloriste du val'], 'animone': {'espece': 'arcanciel', 'variante': 'arcenciel'}, 'dit': "[clin] Oh, et quelqu'un t'attendait derrière la fontaine. Je crois qu'il veut partir avec toi."}, genre='histoire', apres=P3, prendre=True)
for _c, _h in (('rouge', 'ff6a5a'), ('bleu', '5aa8f0'), ('jaune', 'ffd040')):
    acteur('bourg-pastel', 20, 14, 'Gribouille', f'peau::ffdcc4,yeux:grands:4a4660,cheveux:bataille:{_h},haut:sweat:{_h},bas:pantalon:8a86a8,chaussures:baskets:ffffff,accessoire:echarpe:{_h},taille:86', ['[joie] Hier, on m\'a dit « bonjour ». Trois fois !', 'Je dessine tout le monde. En couleurs, cette fois.'], si=f'quete:{P4}:finie & gribouille-{_c}')
acteur('bourg-pastel', 22, 11, 'Gomette', TENUES['Gomette'], ["[gene] Je n'efface plus que les fautes d'orthographe. Promis.", "Et les moustaches que Gommard dessine sur les affiches."], si=f'quete:{P4}:finie')

V = 'bourg-pastel'
quete('papillons-de-papier', 'Les papillons de papier', (V, 'Petite Craie'), "Craie a plié cent papillons en papier... et ils se sont envolés pour de vrai ! Elle voudrait bien revoir ses préférés.",
      "J'ai fait des papillons en papier. Et ils ont VOLÉ ! Tout seuls !|Il y en a plein les Champs Arc-en-ciel. Tu peux ramener mes préférés ?", "[joie] Celui-là c'est Pliou, celui-là c'est Plia, et celui-là... c'est toi !|Je lui donne ton nom. Il vole un peu de travers, lui aussi.",
      [chercher('champs-arc-en-ciel', 6, 'Rattraper 6 papillons de papier (Champs Arc-en-ciel)', "Frrt ! Le papillon se pose sur ton doigt.", modele='papillon-papier'), faire('geste:saluer', 1, 'Dire au revoir aux papillons, avec Craie', V, pres='Petite Craie')], {'argent': 1200, 'objets': ['plume-legere:3', 'bonbon-calin:3']}, apres=P1)
quete('aquarelliste-etourdie', "L'aquarelliste étourdie", (V, 'Aquarelliste Bruine'), "Bruine perd tout : ses pinceaux, son chapeau, le nom des gens. Cette fois, elle a semé ses pinceaux tout le long du sentier.",
      "Bonjour, euh... toi ! Tu n'aurais pas vu mes pinceaux ?|Je les ai posés sur le Sentier. Ou au Lac. Ou les deux.", "Mes pinceaux ! Et il y en a même un que je n'avais pas perdu !|[rire] Tiens, prends ça. Je ne sais plus ce que c'est, mais c'est joli.",
      [chercher('sentier-des-pinceaux', 3, 'Retrouver 3 pinceaux sur le Sentier', "Un pinceau, encore mouillé.", modele='pinceau-perdu'), chercher('lac-des-reflets', 2, 'Retrouver 2 pinceaux au Lac des Reflets', "Un pinceau, tout sec cette fois.", modele='pinceau-perdu'),
       parler(V, 'Aquarelliste Bruine', 'Lui rappeler où est son chapeau', "Parfait ! Il ne me manque plus que mon chapeau. Où est-il passé ?", question='Où est son chapeau ?', reponses=[non('Au lac', "J'y suis allée hier. Ou demain. Non, pas là."), non('Chez Gouache', "Il me l'aurait revendu !"), bon('Sur votre tête', "[surprise] ... [rire] Depuis ce matin ?! Personne ne me l'a dit !")])], {'argent': 1500, 'objets': ['quartz-rose:1', 'super-bulle:3']}, apres=P1)
quete('gateau-arc-en-ciel', 'Le gâteau arc-en-ciel', (V, 'Pâtissière Meringue'), "Six couches, six couleurs, et une cerise. Meringue rêve de ce gâteau depuis que les couleurs sont parties.",
      "Six étages. Une couleur par étage. Et quand on coupe, on fait un vœu.|Mais il me faut des ingrédients... et un goûteur courageux.", "[joie] Il tient debout ! Il TIENT DEBOUT !|Coupe la première part, vite, avant que je pleure dans la crème.",
      [objet('fraise', 3, V, 'Trouver 3 Fraises pour le rose'), chercher('champs-arc-en-ciel', 3, 'Cueillir 3 fleurs à sucre (Champs Arc-en-ciel)', "Une fleur à sucre ! Elle colle aux doigts.", modele='massif-dorees'), faire('cuisiner', 1, "Cuisiner un plat, pour s'échauffer"),
       parler(V, 'Pâtissière Meringue', 'Goûter la crème', "Goûte. Sois honnête. Enfin, pas trop.", question='Elle est comment, la crème ?', reponses=[bon('Parfaite', "[amour] Tu le penses ? Je vais l'écrire sur la vitrine !"), bon('Encore un peu de sucre', "[surprise] Exactement ce que je me disais ! Tu as un palais de chef !"), bon('Je peux finir le bol ?', "[rire] C'est la meilleure réponse qu'on m'ait jamais faite.")])], {'argent': 1800, 'objets': ['gateau-etoile:3', 'gaufre-fleurie:2']}, apres=P2)
quete('collection-de-nuances', 'La collection de nuances', (V, 'Tisserande Lavis'), "Au Val d'Aquarelle, les Animones changent de couleur. Lavis voudrait tisser une étoffe avec toutes leurs nuances.",
      "Tu as remarqué ? Ici, les Animones n'ont pas la même couleur que chez toi.|Pastel, Menthe, Lavis, Couchant, Encre... Je voudrais les voir toutes !", "Rose, vert d'eau, bleu, orange, violet...|[pleure] C'est la plus belle étoffe de ma vie. Garde ce nuancier. Et trouve l'arc-en-ciel, un jour.",
      [faire('attraper', 1, 'Attraper un Animone de couleur Pastel', variante='pastel'), faire('attraper', 1, 'Attraper un Animone de couleur Menthe', variante='menthe'), faire('attraper', 1, 'Attraper un Animone de couleur Lavis', variante='lavis'), faire('attraper', 1, 'Attraper un Animone de couleur Couchant', variante='couchant'), faire('attraper', 1, 'Attraper un Animone de couleur Encre', variante='encre'),
       parler(V, 'Tisserande Lavis', 'Montrer un Animone coloré à Lavis', "Laisse-moi le regarder à la lumière... Tourne un peu... Oh, cette nuance !", avec='variante:toutes', sans="Viens avec un de tes Animones colorés dans l'équipe, que je le voie de près !")], {'argent': 3500, 'objets': ['nuancier:1', 'tissu-etoile:3'], 'drapeaux': ['titre:Collectionneur de nuances']}, genre='defi', apres=P1)
quete('portrait-de-famille', 'Le portrait de famille', (V, 'Grand-mère Sépia'), "Sépia n'a qu'une vieille photo grise de sa jeunesse. Elle voudrait revoir, en couleurs, les endroits où elle dansait avec son mari.",
      "Tu as un appareil photo, toi ? Moi, je n'ai que des souvenirs gris.|Nous dansions au Lac, aux Champs... et devant la fontaine, le soir.", "[pleure] Oui... c'est là. C'est exactement là.|[joie] Il me marchait toujours sur les pieds, tu sais. Merci.",
      [faire('photo', 1, 'Photographier le Lac des Reflets', 'lac-des-reflets'), faire('photo', 1, 'Photographier les Champs Arc-en-ciel', 'champs-arc-en-ciel'), faire('photo', 1, 'Photographier Bourg-Pastel, le soir ou la nuit', V, moment='nuit'), faire('geste:danser', 1, 'Danser avec Sépia', V, pres='Grand-mère Sépia')], {'argent': 2000, 'objets': ['fleur-arc-en-ciel:2', 'opale-arc:1']}, apres=P2)
quete('nuit-des-lucioles', 'La nuit des lucioles', ('champs-arc-en-ciel', 'Fermier Ocre'), "La nuit, des lumières dansent dans les champs d'Ocre. Il n'ose pas aller voir. Il dit que c'est à cause de ses genoux.",
      "La nuit, ça brille dans mes fleurs. Moi, je n'ai pas peur ! C'est mes genoux qui ont peur.|Tu irais voir, toi ?", "Des Lucioly ? Rien que des petits Lucioly ?|[gene] Et moi qui dormais sous le lit depuis un mois...",
      [chercher('champs-arc-en-ciel', 4, 'Suivre les lumières des Champs, la nuit', "Une lumière te frôle... et rit !", moment='nuit', modele='goutte-de-couleur'), attraper('lucioly', '', 'Avoir un Lucioly'), parler('champs-arc-en-ciel', 'Fermier Ocre', 'Présenter un Lucioly à Ocre', "Oh. Il est tout petit. Et tout rond.|[amour] On peut le garder un peu ? Juste pour la nuit ?", avec='lucioly', sans="Un Lucioly ? Fais voir ! Mets-le dans ton équipe et reviens.")], {'argent': 1600, 'objets': ['luciole-doree:2', 'graine-calin:4']}, apres=P1)
quete('gomme-repentie', 'La Gomme repentie', (V, 'Gomette'), "Gomette veut réparer ses bêtises. Mais personne ne lui fait encore confiance. Et si tu l'aidais ?",
      "Dis... J'ai effacé beaucoup de choses. Des vraies, des belles.|Je voudrais dire pardon. Mais je ne sais pas par qui commencer.", "[pleure] Ils ont tous dit oui. TOUS.|Même Onésime, et j'avais effacé son plus beau cadre ! Merci.",
      [parler(V, 'Encadreur Onésime', "Demander pardon à Onésime pour le cadre effacé", "Mon cadre doré... Bah. Il était un peu tarabiscoté.|Dis-lui que je lui apprendrai à en faire un. Avec des vrais clous."), parler('galerie-pastel', 'Conservateur Vernis', 'Demander pardon au conservateur Vernis', "Elle a effacé trois chefs-d'œuvre. TROIS.|... Mais elle a laissé un mot d'excuse dans chaque cadre. C'est très émouvant, de près."),
       parler('champs-arc-en-ciel', 'Fermier Ocre', 'Demander pardon au fermier Ocre', "La petite Gomme ? Elle peut venir arroser quand elle veut.|Les fleurs ne sont pas rancunières. Moi non plus."), parler(V, 'Gomette', 'Un combat pour oublier', "[joie] Ils sont d'accord ? Alors j'ai une dernière demande.|Un combat ! Un vrai, en couleurs, cette fois !", equipe='serrinou:40:pastel, matoudoux:41:menthe, moufflor:41:lavis, sorbetoile:42:couchant', argent=2500)], {'argent': 3000, 'objets': ['hyper-bulle:3', 'fil-soie:3'], 'drapeaux': ['titre:Ami des Gommes']}, apres=P4)
quete('defi-palette', 'Le défi de la palette', (V, 'Encadreur Onésime'), "Onésime encadre les victoires. Pour avoir la sienne au mur de la Galerie, il faut en remporter cinq au Val d'Aquarelle.",
      "J'ai un cadre vide. Un beau. Il attend une victoire. Non : cinq victoires !|Bats cinq dresseurs du val, et je t'accroche au mur.", "Cinq ! Ne bouge plus... un peu à gauche... Voilà.|Tu es accroché. Enfin, ton portrait.",
      [faire('dresseur', 5, "Battre 5 dresseurs au Val d'Aquarelle", region=4), faire('vaincre', 6, "Battre 6 Animones sauvages au Val d'Aquarelle", region=4), faire('photo', 1, 'Se prendre en photo devant la Galerie', V)], {'argent': 3500, 'objets': ['bonbon-dore:1', 'super-soin:3'], 'drapeaux': ['titre:Encadré']}, genre='defi', apres=P1)
quete('le-tableau-cache', 'Le tableau caché', ('galerie-pastel', 'Conservateur Vernis'), "Une énigme est cachée sous la peinture d'un tableau de la Galerie. Vernis cherche depuis vingt ans. Il a surtout cherché assis.",
      "Entre nous... il y a un trésor. Un tableau caché, quelque part dans le val.|L'indice est ici, à la Galerie, sur le tableau du nord. Moi, je ne vois plus d'assez près.", "[surprise] « Le premier jour du val »... Le tout premier tableau !|Il sera au milieu de la Galerie. Avec ton nom dessous, en doré.",
      [parler('galerie-pastel', 'Conservateur Vernis', "Lire le tableau du nord, puis résoudre l'énigme", "« Cherche là où l'eau dort debout. » Une eau qui dort debout... Qu'est-ce que ça peut être ?", question="Où l'eau dort-elle debout ?", reponses=[non('Dans la fontaine', "Elle court, l'eau de la fontaine ! Elle ne dort jamais."), bon('Au lac, comme un miroir', "[surprise] Un miroir ! Une eau debout ! Le Lac des Reflets, bien sûr !"), non('Dans un verre', "J'ai soif, maintenant. Mais non.")]),
       chercher('lac-des-reflets', 1, 'Fouiller le bord du Lac des Reflets', "Une boîte de peinture rouillée. Dedans, un mot !", modele='pot-de-peinture', textes=["« Bravo. Maintenant, va là où les pierres ont des couleurs. »"]), chercher('grotte-des-pigments', 1, 'Fouiller la Grotte des Pigments', "Un rouleau de toile, bien caché derrière un cristal !", modele='page-envolee', textes=["« Dernier indice : ce que tu cherches, tu le tiens. »"])],
      {'argent': 4500, 'objets': ['opale-arc:1', 'eclat-cristal:5'], 'drapeaux': ['titre:Œil de lynx']}, apres=P2)

@decor('pinceau-perdu', 'Pinceau perdu', traversable=True)
def _(m): m.f('cylindre', (-.05, .05, 0), (.03, .4, .03), BOIS, (0, 0, 82), 'bois-doux', 1, seg=6); m.f('cylindre', (.17, .08, 0), (.038, .07, .038), '#f2c14e', (0, 0, 82), seg=7); m.f('sphere', (.26, .095, 0), (.09, .045, .045), BLEU, (0, 0, -8), seg=8, lat=5); tache(m, .36, .012, .04, .08, BLEU, 4)
CHAP = [{'id': 'aquarelle', 'quete': P4, 'numero': 'Chapitre à part', 'titre': 'Les Couleurs envolées', 'texte': ["Ce soir-là, à Bourg-Pastel, on a dansé jusqu'à ce que les lanternes s'éteignent.", "Et sur le mur de la Galerie, « Autoportrait d'un inconnu » a changé de nom.", "Il s'appelle maintenant : « Gribouille, en couleurs »."], 'suite': 'La suite : des quêtes nouvelles au Val d\'Aquarelle, et la revanche d\'Iris.'}]
ACCES = [{'carte': 'bourg-trefle', 'x': 17, 'y': 7, 'decor': 'chevalet-geant', 'vers': 'sentier-des-pinceaux', 'vx': 14, 'vy': 19, 'si': 'badges-r1-1', 'refus': "Un tableau géant, posé là par une peintre. Il est joli, mais un peu pâle...|La toile est encore humide. Reviens avec un premier badge !"}]
COUL = {'actif': True, 'region': 4, 'jaune': 'pigment-jaune', 'bleu': 'pigment-bleu', 'rouge': 'pigment-rouge', 'reste': .12}
NIV = {'actif': True, 'region': 4, 'base': 30, 'ecart': -2, 'min': 8, 'max': 85}
BADGE = {'id': 'palette', 'nom': 'Badge Palette', 'region': 4, 'ville': 'Bourg-Pastel', 'champion': 'Championne Iris', 'type': 'lumiere', 'couleur': '#ffadcb', 'couleur2': '#fff6d8', 'forme': 'etoile', 'seul3d': True}
def zone(carte, x, y, ico='nature', **k): return {'carte': carte, 'x': x, 'y': y, 'icone': ico, 'region': 4, 'seul3d': True, **k}
ZONES = [zone('sentier-des-pinceaux', 0, 260, info="On y arrive en traversant un tableau. Attention, peinture fraîche !"), zone(V, 0, 0, 'village', couleur='#ffd6e8', voyage=True, arrivee=[17, 24], arene='palette', info="Un bourg de pots de peinture et de crayons, au cœur du Val d'Aquarelle."), zone('champs-arc-en-ciel', -300, 0, info="Des fleurs rangées par couleur, à perte de vue."), zone('lac-des-reflets', 300, 0, info="Un lac si calme qu'on y voit le ciel deux fois."),
         zone('grotte-des-pigments', 300, -240, 'grotte', info="C'est ici que naissent les couleurs."), zone('foret-d-encre', 0, -260, info="Une forêt dessinée à la plume, une nuit sans lune."), zone('tour-du-croquis', 0, -480, 'tour', info="Une tour de papier, tout au nord. Quelqu'un y habite.")] + [zone(c, 0, 0, 'maison', parent=V) for c in ('nid-pastel', 'boutique-pastel', 'arene-bourg-pastel', 'galerie-pastel', 'maison-de-la-mairesse')]
SOLS = {'herbe aquarelle': {'lettres': 'X', 'texture': 'terrain-herbe-aquarelle', 'metres': 3, 'couleur': '', 'niveau': 16}, 'papier': {'lettres': 'Z', 'texture': 'terrain-papier', 'metres': 3, 'couleur': '', 'niveau': 3}, 'carreaux de couleur': {'lettres': '%', 'texture': 'terrain-carreaux-de-couleur', 'metres': 3, 'couleur': '', 'niveau': 4}}


def ecrire(chemin, j):
    with open(chemin, 'w', encoding='utf-8') as f: f.write(json.dumps(j, ensure_ascii=False, indent=1))
def principal():
    p = lambda *a: os.path.join(C, *a); d3, m3 = lire_json(p('decors3d.json')), lire_json(p('meubles3d.json')); M = meubles()
    for nom, (titre, f, k) in DEC.items():
        m = Modele(); f(m); poser(d3, 'decors', 'nom', {'nom': nom, 'titre': titre, 'seulJSON': True, **k, **m.plus, **({'variantes': VARIANTES[nom]()} if nom in VARIANTES else {}), 'formes': m.formes})
    for s, (nom, prix, desc, m, k) in M.items(): poser(m3, 'meubles', 'sorte', {'sorte': s, 'nom': nom, 'seulJSON': True, **k, 'formes': m.formes})
    ecrire_json(p('decors3d.json'), d3); ecrire_json(p('meubles3d.json'), m3)
    def plus(f, cle, neufs, ident, ecr=ecrire):
        j = lire_json(p(f)); l = j[cle] if cle else j; la = {ident(x) for x in l}; a = [x for x in neufs if ident(x) not in la]
        if a: l += a; ecr(p(f), j)
    plus('objets.json', 'objets', [{**o, 'seul3d': True} for o in OBJETS] + [{'id': 'meuble-' + s, 'nom': n, 'type': 'meuble', 'prix': x, 'description': d, 'seul3d': True} for s, (n, x, d, _, _) in M.items()], lambda o: o['id'])
    VARI[-1]['formes'] = arc_accessoire(); plus('variantes_rares.json', 'variantes', VARI, lambda v: v['id']); plus('badges.json', 'badges', [BADGE], lambda b: b['id'])
    plus('monde.json', 'regions', [{'id': 4, 'nom': "Val d'Aquarelle", 'couleur': '#ffd6e8', 'seul3d': True}], lambda r: r['id']); plus('monde.json', 'zones', ZONES, lambda z: z['carte'])
    s = lire_json(p('sols3d.json'))
    if any(k not in s['sols'] for k in SOLS): s['sols'].update({k: v for k, v in SOLS.items() if k not in s['sols']}); ecrire(p('sols3d.json'), s)
    pn = lire_json(p('pnj3d.json')); liste = lire_json(p('cartes', 'liste.json'))
    for id, f in CARTES.items():
        ch = p('cartes', id + '.json')
        if os.path.exists(ch) and '--carte' not in sys.argv: continue
        c = f(); ecrire(ch, {k: v for k, v in c.items() if v != ''})
        if not any(x['id'] == id for x in liste): liste.append({'id': id, 'nom': c['nom'], 'interieur': bool(c.get('interieur'))})
        for h in c['habitants']:
            if h['nom'] in TENUES: pn['habitants'][f"{id}:{h['id']}"] = TENUES[h['nom']]
    ecrire(p('cartes', 'liste.json'), liste); ecrire(p('pnj3d.json'), pn)
    qa, aa = Q[_n:_n + 99], quetes3d.ACTEURS[_a:]; del Q[_n:]; del quetes3d.ACTEURS[_a:]
    quetes3d.ecrire({'quetes': qa, 'acteurs': aa, 'chapitres': CHAP, 'acces': ACCES, 'couleurs': COUL, 'niveaux': NIV})
    print(f'{len(DEC)} décors, {len(M)} meubles, {len(CARTES)} cartes')


if __name__ == '__main__': principal()
