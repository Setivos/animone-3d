#!/usr/bin/env python3
"""Pêche, insectes et musée (idée 4 choisie par steve, 2026-12-23 ; style cosy et chibi) : modèles, objets, réglages de départ et cartes.

  python3 tools/musee3d.py            tout : modèles (decors3d.json), objets (objets.json), réglages (musee3d.json), cartes (musee, musee-aquarium, musee-serre)
  python3 tools/musee3d.py modeles    seulement les modèles

Les réglages et les cartes ne sont écrits que s'ils n'existent pas encore (l'atelier les change) ; « --neuf » les refait.
Une espèce = une ligne de POISSONS ou d'INSECTES : son modèle est une famille (« faune-<famille> », la tête vers +z), recolorée par le jeu :
blanc = sa 1re couleur, #cccccc = la 2e, #999999 = la 3e. « -queue » bat de gauche à droite, « -aile » (la droite) est aussi dessinée en miroir."""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from batiments3d import Modele, CREME, BOIS, BOIS2, FONCE, PIERRE
from modeles_ecrire import poser, ecrire_json, lire_json, RACINE
CONTENU = os.path.join(RACINE, 'contenu')
A, B, C, NOIR = '#ffffff', '#cccccc', '#999999', '#2e2430'
MOD = {}


def mod(nom, titre, **k):
    def d(f): MOD[nom] = (titre, f, k); return f
    return d


def yeux(m, x, y, z, r=.028):
    """de grands yeux ronds avec leur reflet : tout mignon"""
    for s in (-1, 1): m.boule(s * x, y, z, r, r * 1.15, r, NOIR, seg=7, lat=5); m.boule(s * (x + r * .55), y + r * .55, z + r * .6, r * .36, r * .36, r * .36, '#fdfdf6', seg=5, lat=3)
def patte(m, x0, y0, z0, x1, z1, col=NOIR, r=.011):
    """une patte pliée, du corps jusqu'au sol, et sa jumelle de l'autre côté"""
    import math
    for s in (-1, 1):
        mx, my, mz = (x0 + x1) / 2 + .02, y0 + .05, (z0 + z1) / 2
        for (a, b, c), (d, e, f) in (((x0, y0, z0), (mx, my, mz)), ((mx, my, mz), (x1, .005, z1))):
            vx, vy, vz = (d - a) * s, e - b, f - c; l = math.sqrt(vx * vx + vy * vy + vz * vz)
            m.tube((a + d) / 2 * s, (b + e) / 2, (c + f) / 2, r, l, col, seg=4, rot=(math.degrees(math.asin(max(-1, min(1, vz / l)))), 0, math.degrees(math.atan2(-vx, vy)))) if l > .001 else None
def antennes(m, y, z, h=.12, e=.05, bout=True, col=NOIR):
    for s in (-1, 1):
        m.tube(s * e, y + h / 2, z + .02, .007, h, col, seg=4, rot=(18, 0, -s * 22))
        if bout: m.boule(s * (e + h * .22), y + h * .96, z + .055, .018, .018, .018, col, seg=5, lat=3)


# ------------------------------------------------------------------------------------------------ les poissons (environ 50 cm de long, au centre)
@mod('faune-fin', 'Poisson fin')
def _(m):
    m.boule(0, 0, .02, .07, .095, .24, A, seg=10, lat=8); m.boule(0, -.035, .03, .062, .07, .21, B, seg=9, lat=6); m.boule(0, .01, .03, .073, .02, .19, C, seg=9, lat=4)
    m.prisme(0, .115, -.01, .1, .045, .009, C, rot=(0, 90, 0)); yeux(m, .055, .03, .17); m.boule(0, -.02, .25, .022, .012, .012, '#ff9fa8', seg=6, lat=3)
    for s in (-1, 1): m.boule(s * .085, -.035, .07, .045, .008, .03, C, rot=(0, s * 25, -s * 25), seg=6, lat=4)
@mod('faune-fin-queue', 'Poisson fin (la queue)')
def _(m):
    for s in (-1, 1): m.boule(0, s * .05, -.07, .009, .035, .085, C, rot=(s * 38, 0, 0), seg=6, lat=4)
@mod('faune-rond', 'Poisson rond')
def _(m):
    m.boule(0, 0, .02, .105, .15, .21, A, seg=11, lat=8); m.boule(0, -.06, .03, .092, .1, .18, B, seg=10, lat=6)
    for z in (.06, -.03): m.boule(0, .03, z, .108 if z > 0 else .102, .1, .018, C, seg=10, lat=6)
    m.boule(0, .15, -.02, .012, .06, .11, C, seg=6, lat=4); yeux(m, .085, .035, .145, .032); m.boule(0, -.02, .228, .03, .018, .016, '#ff9fa8', seg=6, lat=3)
    for s in (-1, 1): m.boule(s * .125, -.04, .05, .055, .01, .035, C, rot=(0, s * 25, -s * 28), seg=6, lat=4)
@mod('faune-rond-queue', 'Poisson rond (la queue)')
def _(m):
    for s in (-1, 1): m.boule(0, s * .055, -.07, .011, .05, .085, C, rot=(s * 36, 0, 0), seg=6, lat=4)
@mod('faune-voile', 'Poisson à voiles')
def _(m):
    m.boule(0, 0, .03, .055, .1, .15, A, seg=10, lat=8); m.boule(0, .16, -.02, .008, .13, .09, C, rot=(-28, 0, 0), seg=7, lat=5); m.boule(0, -.15, -.02, .008, .12, .085, C, rot=(28, 0, 0), seg=7, lat=5)
    m.boule(0, .13, .02, .01, .06, .055, B, rot=(-28, 0, 0), seg=6, lat=4); m.boule(0, -.12, .02, .01, .055, .05, B, rot=(28, 0, 0), seg=6, lat=4)
    m.boule(0, 0, -.02, .058, .085, .02, B, seg=9, lat=6); yeux(m, .044, .025, .13, .026)
@mod('faune-voile-queue', 'Poisson à voiles (la queue)')
def _(m):
    m.boule(0, 0, -.1, .008, .12, .12, C, seg=8, lat=6); m.boule(0, 0, -.07, .011, .06, .08, B, seg=7, lat=5)
@mod('faune-long', 'Anguille')
def _(m):
    for i in range(8): z = .27 - i * .075; m.boule(.035 * (1, .4, -.6, -1, -.6, .4, 1, .6)[i], 0, z, .052 - .002 * i, .056 - .003 * i, .058, A if i % 2 == 0 or i < 2 else B, seg=8, lat=6)
    m.boule(0, .055, -.02, .008, .035, .24, C, seg=6, lat=4); yeux(m, .055, .025, .3, .022); m.boule(.035, -.012, .335, .02, .01, .01, '#ff9fa8', seg=5, lat=3)
@mod('faune-long-queue', 'Anguille (la queue)')
def _(m): m.boule(0, 0, -.18, .022, .035, .11, C, seg=7, lat=5)
@mod('faune-plat', 'Raie')
def _(m):
    m.boule(0, 0, .02, .2, .035, .16, A, seg=12, lat=6); m.boule(0, .012, .03, .1, .035, .12, B, seg=9, lat=6)
    for s in (-1, 1): m.boule(s * .19, .0, -.02, .1, .014, .07, A, rot=(0, s * 35, 0), seg=8, lat=4); m.boule(s * .11, .035, -.03, .02, .008, .02, C, seg=6, lat=3); m.boule(s * .06, .042, -.06, .016, .008, .016, C, seg=6, lat=3)
    yeux(m, .05, .05, .13, .024)
@mod('faune-plat-queue', 'Raie (la queue)')
def _(m): m.tube(0, 0, -.13, .012, .28, C, seg=5, rot=(90, 0, 0), bas=.4, haut=1)
@mod('faune-requin', 'Requin')
def _(m):
    m.boule(0, 0, .04, .1, .105, .27, A, seg=11, lat=8); m.boule(0, -.045, .05, .088, .075, .245, B, seg=10, lat=6); m.prisme(0, .15, .0, .075, .075, .012, A, rot=(0, 90, 0))
    for s in (-1, 1): m.boule(s * .14, -.045, .06, .095, .012, .042, A, rot=(0, s * 32, -s * 22), seg=7, lat=4)
    for k in (0, 1, 2): m.boule(0, .01, .115 - k * .028, .101, .035, .006, C, seg=9, lat=4)
    yeux(m, .073, .035, .215, .025)
@mod('faune-requin-queue', 'Requin (la queue)')
def _(m): m.boule(0, .09, -.09, .012, .04, .13, A, rot=(48, 0, 0), seg=7, lat=4); m.boule(0, -.045, -.07, .012, .03, .08, A, rot=(-42, 0, 0), seg=6, lat=4)
@mod('faune-ballon', 'Poisson ballon')
def _(m):
    m.boule(0, 0, 0, .165, .16, .17, A, seg=12, lat=9); m.boule(0, -.05, .015, .152, .12, .16, B, seg=11, lat=7)
    for i in range(14):
        import math
        a = i * 2.4; y = .85 - 1.5 * i / 14; r = math.sqrt(max(0, 1 - y * y)); m.cone(.17 * r * math.cos(a), .165 * y, .17 * r * math.sin(a) - .01, .014, .05, C, seg=4, rot=(math.degrees(math.asin(max(-1, min(1, r * math.sin(a))))), 0, math.degrees(math.atan2(-r * math.cos(a), y))))
    yeux(m, .1, .045, .125, .034); m.boule(0, -.02, .175, .028, .02, .016, '#ff9fa8', seg=6, lat=3)
    for s in (-1, 1): m.boule(s * .185, -.01, .02, .045, .012, .035, C, rot=(0, s * 20, 0), seg=6, lat=4)
@mod('faune-ballon-queue', 'Poisson ballon (la queue)')
def _(m): m.boule(0, 0, -.09, .01, .045, .06, C, seg=6, lat=4)
@mod('faune-crustace', 'Crustacé')
def _(m):
    m.boule(0, .08, 0, .15, .085, .115, A, seg=11, lat=7); m.boule(0, .055, .01, .14, .06, .11, B, seg=10, lat=5)
    for s in (-1, 1):
        m.tube(s * .055, .175, .085, .01, .07, A, seg=5); m.boule(s * .055, .215, .09, .024, .026, .024, NOIR, seg=7, lat=5); m.boule(s * .066, .226, .108, .008, .008, .008, '#fdfdf6', seg=4, lat=3)
        m.boule(s * .17, .1, .13, .035, .03, .05, A, rot=(0, s * -25, 0), seg=7, lat=5); m.boule(s * .165, .115, .2, .045, .035, .055, C, seg=8, lat=5); m.boule(s * .14, .12, .25, .014, .014, .035, C, seg=5, lat=3); m.boule(s * .19, .12, .25, .014, .014, .035, C, seg=5, lat=3)
    for z in (-.07, -.01, .05): patte(m, .12, .07, z, .235, z * 1.6, C, .013)
@mod('faune-etoile', 'Étoile de mer')
def _(m):
    import math
    m.boule(0, .03, 0, .085, .045, .085, A, seg=9, lat=5)
    for i in range(5): a = i * 72; m.boule(.115 * math.sin(math.radians(a)), .025, .115 * math.cos(math.radians(a)), .05, .032, .105, A, rot=(0, a, 0), seg=8, lat=5); m.boule(.13 * math.sin(math.radians(a)), .052, .13 * math.cos(math.radians(a)), .016, .012, .016, B, seg=5, lat=3)
    yeux(m, .032, .075, .03, .018)
@mod('faune-meduse', 'Méduse')
def _(m):
    m.boule(0, .08, 0, .15, .125, .15, A, seg=12, lat=8, lum=.35); m.tube(0, .035, 0, .15, .03, B, seg=12); m.boule(.05, .15, .06, .03, .015, .03, B, seg=6, lat=4); yeux(m, .055, .06, .137, .022)
@mod('faune-meduse-queue', 'Méduse (les tentacules)')
def _(m):
    import math
    for i in range(7): a = i * .9; m.tube(.085 * math.cos(a), -.08 - .02 * (i % 3), .085 * math.sin(a), .013, .2 + .04 * (i % 3), C, seg=5, bas=.4)
@mod('faune-hippocampe', 'Hippocampe')
def _(m):
    m.boule(0, .02, 0, .055, .1, .055, A, seg=9, lat=7); m.boule(0, .015, .028, .042, .08, .04, B, seg=8, lat=6); m.boule(0, .155, .02, .05, .05, .055, A, seg=9, lat=6); m.tube(0, .145, .1, .02, .09, A, seg=7, rot=(90, 0, 0))
    for y, z, r in ((-.09, .005, .036), (-.14, .02, .028), (-.17, .055, .022), (-.155, .088, .018)): m.boule(0, y, z, r, r, r, A, seg=7, lat=5)
    for y in (.2, .17, .13, .08): m.boule(0, y, -.04, .012, .02, .03, C, seg=5, lat=3)
    yeux(m, .042, .165, .045, .02)


# ------------------------------------------------------------------------------------------------ les insectes et petites bêtes (posés en y = 0, environ 30 cm)
def ailes_corps(m, y=.0, poil=False):
    m.boule(0, y, 0, .028, .028, .1, C if not poil else B, seg=7, lat=6); m.boule(0, y + .008, .1, .036, .034, .034, C if not poil else B, seg=8, lat=6); yeux(m, .026, y + .016, .122, .014)
@mod('faune-papillon', 'Papillon')
def _(m): ailes_corps(m); antennes(m, .02, .12, .1, .016)
@mod('faune-papillon-aile', 'Papillon (l\'aile droite)')
def _(m):
    m.boule(.12, 0, .05, .11, .006, .085, A, rot=(0, -22, 0), seg=10, lat=4); m.boule(.09, -.002, -.075, .078, .006, .07, B, rot=(0, 25, 0), seg=9, lat=4)
    m.boule(.15, .003, .065, .035, .006, .03, C, seg=7, lat=3); m.boule(.1, .003, -.08, .025, .006, .024, C, seg=7, lat=3)
@mod('faune-phalene', 'Papillon de nuit')
def _(m):
    ailes_corps(m, 0, True); m.boule(0, .005, .06, .046, .04, .045, A, seg=8, lat=6)
    for s in (-1, 1): m.boule(s * .035, .05, .14, .012, .006, .045, C, rot=(-30, s * 28, 0), seg=6, lat=3)
@mod('faune-phalene-aile', 'Papillon de nuit (l\'aile droite)')
def _(m):
    m.boule(.12, 0, -.0, .12, .007, .095, A, rot=(0, 24, 0), seg=10, lat=4); m.boule(.075, -.003, -.1, .06, .007, .07, B, seg=8, lat=4)
    m.boule(.135, .005, .0, .036, .006, .036, C, seg=8, lat=3); m.boule(.135, .009, .0, .018, .006, .018, NOIR, seg=6, lat=3)
@mod('faune-libellule', 'Libellule')
def _(m):
    for i in range(6): m.boule(0, 0, .0 - i * .042, .02 - .001 * i, .02 - .001 * i, .026, A if i % 2 else B, seg=7, lat=5)
    m.boule(0, .006, .055, .036, .038, .05, A, seg=8, lat=6); m.boule(0, .01, .11, .032, .03, .028, B, seg=8, lat=5)
    for s in (-1, 1): m.boule(s * .03, .022, .12, .026, .028, .024, NOIR, seg=7, lat=5); m.boule(s * .04, .036, .134, .008, .008, .008, '#fdfdf6', seg=4, lat=3)
@mod('faune-libellule-aile', 'Libellule (l\'aile droite)')
def _(m):
    for z, a in ((.075, -10), (.03, 12)): m.boule(.125, .02, z + (a * -.0012), .12, .005, .024, C, rot=(0, a, 0), seg=9, lat=4)
@mod('faune-abeille', 'Abeille')
def _(m):
    m.boule(0, 0, -.06, .068, .066, .085, A, seg=10, lat=7)
    for z, r in ((-.035, .069), (-.09, .061)): m.boule(0, 0, z, r, r - .002, .014, NOIR, seg=10, lat=6)
    m.boule(0, .012, .035, .056, .054, .05, B, seg=9, lat=6); m.boule(0, .01, .095, .05, .048, .045, A, seg=9, lat=6); yeux(m, .036, .022, .125, .017); antennes(m, .05, .105, .07, .02)
    m.cone(0, 0, -.155, .014, .04, NOIR, seg=5, rot=(-90, 0, 0))
@mod('faune-abeille-aile', 'Abeille (l\'aile droite)')
def _(m): m.boule(.085, .055, .0, .085, .006, .045, C, rot=(0, 28, 18), seg=8, lat=4); m.boule(.06, .05, -.04, .055, .006, .032, C, rot=(0, 45, 18), seg=7, lat=4)
@mod('faune-coccinelle', 'Coccinelle')
def _(m):
    m.boule(0, .06, -.01, .105, .09, .12, A, seg=12, lat=8); m.boule(0, .05, .095, .06, .05, .045, NOIR, seg=9, lat=6); m.boule(0, .065, -.01, .006, .088, .122, NOIR, seg=6, lat=8)
    for x, y, z in ((.06, .115, .03), (.078, .09, -.05), (.035, .137, -.045)):
        for s in (-1, 1): m.boule(s * x, y, z, .021, .017, .021, C, seg=7, lat=4)
    for s in (-1, 1): m.boule(s * .03, .072, .128, .016, .018, .012, '#fdfdf6', seg=6, lat=4); m.boule(s * .03, .073, .137, .009, .011, .008, NOIR, seg=5, lat=3)
    antennes(m, .085, .11, .06, .02)
    for z in (-.05, .0, .05): patte(m, .08, .03, z, .14, z * 1.5)
@mod('faune-scarabee', 'Scarabée')
def _(m):
    m.boule(0, .065, -.03, .1, .075, .125, A, seg=12, lat=8); m.boule(0, .068, -.03, .006, .076, .127, C, seg=6, lat=8); m.boule(0, .063, .075, .085, .06, .05, B, seg=10, lat=6); m.boule(0, .05, .13, .048, .04, .035, C, seg=8, lat=5)
    m.tube(0, .1, .175, .015, .12, C, seg=6, rot=(38, 0, 0), haut=.5); yeux(m, .035, .065, .148, .015)
    for z in (-.08, -.01, .06): patte(m, .08, .035, z, .16, z * 1.5, C)
@mod('faune-lucane', 'Lucane')
def _(m):
    m.boule(0, .06, -.04, .088, .065, .13, A, seg=11, lat=7); m.boule(0, .062, -.04, .006, .066, .132, C, seg=6, lat=8); m.boule(0, .06, .07, .082, .055, .045, B, seg=10, lat=6); m.boule(0, .055, .12, .065, .042, .035, B, seg=9, lat=5); yeux(m, .055, .07, .135, .015)
    for s in (-1, 1):
        m.tube(s * .055, .065, .185, .016, .09, C, seg=6, rot=(90, s * 28, 0)); m.tube(s * .058, .068, .25, .012, .08, C, seg=6, rot=(90, -s * 26, 0), haut=.5); m.cone(s * .05, .067, .215, .009, .035, C, seg=5, rot=(0, 0, s * 90))
    for z in (-.09, -.02, .06): patte(m, .075, .035, z, .16, z * 1.5, C)
@mod('faune-sauterelle', 'Sauterelle')
def _(m):
    m.boule(0, .08, -.04, .045, .045, .14, A, rot=(-6, 0, 0), seg=9, lat=7); m.boule(0, .1, -.06, .036, .034, .13, B, rot=(-8, 0, 0), seg=8, lat=6); m.boule(0, .095, .1, .048, .055, .045, A, seg=9, lat=6); yeux(m, .042, .115, .115, .02)
    for s in (-1, 1):
        m.boule(s * .06, .12, -.07, .016, .02, .085, A, rot=(35, 0, 0), seg=6, lat=5); m.tube(s * .07, .085, -.155, .009, .17, C, seg=5, rot=(-22, 0, 0)); m.tube(s * .03, .19, .17, .005, .17, C, seg=4, rot=(40, 0, -s * 15))
    for z in (.04, .08): patte(m, .035, .06, z, .1, z + .03, C)
@mod('faune-luciole', 'Luciole')
def _(m):
    m.boule(0, 0, -.075, .052, .05, .07, A, seg=9, lat=7, lum=1); m.boule(0, .006, .01, .046, .042, .05, C, seg=9, lat=6); m.boule(0, .006, .07, .042, .04, .038, B, seg=8, lat=6); yeux(m, .03, .016, .095, .015); antennes(m, .035, .08, .07, .018)
@mod('faune-luciole-aile', 'Luciole (l\'aile droite)')
def _(m): m.boule(.06, .05, -.01, .07, .008, .035, C, rot=(0, 35, 25), seg=7, lat=4)
@mod('faune-escargot', 'Escargot')
def _(m):
    m.boule(0, .028, .02, .045, .03, .17, B, seg=9, lat=6); m.boule(0, .06, .15, .04, .05, .04, B, seg=8, lat=6)
    m.boule(0, .12, -.02, .055, .1, .1, A, seg=11, lat=8); m.boule(0, .12, -.02, .064, .062, .062, C, seg=10, lat=6); m.boule(0, .12, -.02, .072, .028, .028, A, seg=8, lat=5)
    for s in (-1, 1): m.tube(s * .022, .13, .165, .008, .08, B, seg=5, rot=(10, 0, -s * 10)); m.boule(s * .029, .172, .172, .017, .017, .017, NOIR, seg=6, lat=4); m.boule(s * .033, .18, .184, .006, .006, .006, '#fdfdf6', seg=4, lat=3)
@mod('faune-chenille', 'Chenille')
def _(m):
    for i in range(6): m.boule(0, .05 + (.02 if i in (2, 3) else 0), -.16 + i * .058, .05, .05, .04, A if i % 2 else B, seg=9, lat=6); m.tube(0, .02, -.16 + i * .058, .04, .03, C, seg=6)
    m.boule(0, .075, .185, .06, .06, .052, A, seg=10, lat=7); yeux(m, .034, .09, .222, .02); antennes(m, .12, .18, .08, .022, True, C)
@mod('faune-araignee', 'Araignée')
def _(m):
    m.boule(0, .1, -.07, .085, .08, .095, A, seg=11, lat=8); m.boule(0, .14, -.075, .036, .045, .05, B, seg=8, lat=5); m.boule(0, .08, .055, .058, .052, .055, C, seg=9, lat=6); yeux(m, .03, .1, .092, .022)
    for z, w in ((.09, .15), (.03, .2), (-.02, .2), (-.07, .16)): patte(m, .04, .07, z * .6 + .03, w, z * 2.2, C, .01)
@mod('faune-mante', 'Mante')
def _(m):
    m.boule(0, .075, -.09, .04, .036, .13, A, rot=(6, 0, 0), seg=9, lat=6); m.boule(0, .1, -.11, .034, .02, .13, B, rot=(6, 0, 0), seg=8, lat=5); m.tube(0, .14, .055, .02, .16, A, seg=7, rot=(24, 0, 0)); m.boule(0, .235, .1, .05, .036, .036, A, seg=9, lat=6); yeux(m, .046, .25, .112, .021); antennes(m, .26, .1, .1, .014, False, C)
    for s in (-1, 1): m.tube(s * .035, .19, .13, .013, .1, B, seg=6, rot=(62, 0, 0)); m.boule(s * .035, .165, .17, .012, .06, .018, C, rot=(-12, 0, 0), seg=6, lat=4)
    for z in (-.05, .01): patte(m, .03, .07, z, .13, z * 2, C, .009)


# ------------------------------------------------------------------------------------------------ le filet, le musée, ses meubles
@mod('outil-filet', 'Outil : filet à insectes')
def _(m):
    import math
    m.tube(0, .3, 0, .018, .8, '#c98d55', seg=7)
    for i in range(12): a = i * 30; m.tube(0, .88 + .17 * math.sin(math.radians(a)), .17 * math.cos(math.radians(a)), .016, .1, '#ff9f6a', seg=5, rot=(-a, 0, 0))
    for k, (r, x) in enumerate(((.155, .03), (.13, .08), (.09, .13), (.045, .17))): m.tube(x, .88, 0, r, .012, '#fdf6e6', seg=10, rot=(0, 0, 90))
    for i in range(6): a = math.radians(i * 60); m.tube(.09, .88 + .1 * math.sin(a), .1 * math.cos(a), .006, .2, '#fdf6e6', seg=4, rot=(0, 0, 90))
@mod('musee', 'Musée du village (bâtiment)', batiment=True)
def _(m):
    P, T = '#fbf0e0', '#7fb3b8'; W, D = 1.36, 1.0
    m.socle(W, D, .2, '#d9cdbb', 'pierre-taille'); m.murs(W, D, .18, 1.75, P, rep=1, coin='#e6d3b8'); m.boite(0, .32, 0, W + .02, .07, D + .02, '#d8b48c', tex='pierre-taille', rep=1)
    m.toit(W + .14, D + .16, 1.76, T, pentes=(46, 36, 26), pas=.5, sens='x', guirlande=True)
    # la façade : quatre colonnes rondes, un fronton avec un poisson et un papillon
    for x in (-.86, -.46, .46, .86):
        m.tube(x, .9, D + .2, .07, 1.36, '#fffaf0', seg=10, bas=1.1, haut=.95); m.boite(x, .24, D + .2, .11, .04, .11, '#e6d3b8'); m.boite(x, 1.6, D + .2, .11, .04, .11, '#e6d3b8')
    m.boite(0, 1.71, D + .13, 1.06, .075, .2, '#fffaf0'); m.prisme(0, 2.0, D + .13, 1.1, .23, .19, '#fffaf0'); m.prisme(0, 1.98, D + .15, .84, .16, .19, '#a9d8d6')
    m.boule(-.17, 1.95, D + .36, .11, .065, .03, '#ff9f6a', seg=9, lat=6); m.prisme(-.3, 1.95, D + .36, .05, .05, .02, '#ff9f6a', rot=(0, 0, -90)); m.boule(-.11, 1.97, D + .392, .014, .014, .01, NOIR, seg=5, lat=3)
    for s in (-1, 1): m.boule(.2 + s * .055, 1.975, D + .36, .055, .05, .015, '#ffd35c', rot=(0, 0, s * 25), seg=7, lat=4); m.boule(.2 + s * .042, 1.91, D + .36, .036, .032, .015, '#ffb3c8', seg=6, lat=4)
    m.boule(.2, 1.945, D + .37, .013, .06, .015, FONCE, seg=6, lat=4)
    m.boite(0, .09, D + .3, 1.06, .09, .2, '#e6d3b8', tex='pierre-taille', rep=1)
    m.porte(0, .18, D, w=.3, h=.98, col='#6aa39a', cadre='#fffaf0'); m.fenetre(-.68, 1.02, D + .01, .13, .26, fleurs=('#ff9fb8', '#fff3dc')); m.fenetre(.68, 1.02, D + .01, .13, .26, fleurs=('#ff9fb8', '#fff3dc'))
    m.fenetre(W + .01, 1.02, 0, .24, .26, a=90); m.fenetre(-W - .01, 1.02, 0, .24, .26, a=-90)
    # la verrière au milieu du toit
    m.tube(0, 2.42, 0, .42, .3, '#fffaf0', seg=12); m.boule(0, 2.55, 0, .4, .3, .4, '#bfe8f0', seg=12, lat=8, lum=.35); m.boule(0, 2.87, 0, .06, .07, .06, '#f2c14e', seg=8, lat=5)
    m.lanterne(-.24 - .3, 1.3, D + .02); m.lanterne(.54, 1.3, D + .02); m.buisson(-1.2, 1.32, .16); m.buisson(1.2, 1.32, .16, ('#ffd35c', '#fff3dc'))
@mod('musee-comptoir', 'Comptoir du musée')
def _(m):
    m.boite(0, .36, 0, .5, .36, .26, '#b9814e', tex='planches', rep=1); m.boite(0, .75, 0, .54, .035, .3, '#fbf0e0', tex='bois-doux', rep=1); m.boite(0, .4, .27, .36, .2, .012, '#7fb3b8'); m.boule(0, .4, .285, .1, .06, .012, '#fffaf0', seg=8, lat=5)
    m.boite(-.28, .8, .02, .12, .02, .16, '#ff9f6a', rot=(0, 12, 0)); m.boite(-.28, .83, .02, .11, .012, .15, '#fffaf0', rot=(0, 6, 0)); m.tube(.28, .86, 0, .06, .16, '#bfe8f0', seg=8); m.boule(.28, .97, 0, .08, .06, .08, '#6fbf6a', seg=7, lat=5); m.boule(.3, 1.03, .03, .03, .03, .03, '#ffd35c', seg=5, lat=3)
@mod('musee-statue', 'Statue du grand poisson')
def _(m):
    m.tube(0, .12, 0, .42, .24, '#d9cdbb', seg=14, tex='pierre-taille', rep=1); m.tube(0, .34, 0, .32, .2, '#fbf0e0', seg=14, tex='pierre-taille', rep=1)
    D = '#f2c96a'; m.boule(0, .82, .02, .19, .22, .34, D, rot=(-28, 0, 0), seg=12, lat=9); m.boule(0, 1.04, -.04, .02, .13, .18, '#e0ab42', rot=(-28, 0, 0), seg=8, lat=5); m.tube(0, .52, -.05, .05, .2, '#e0ab42', seg=8)
    for s in (-1, 1): m.boule(0, .64 + s * .09, -.36, .02, .08, .15, '#e0ab42', rot=(s * 38 - 28, 0, 0), seg=7, lat=5); m.boule(s * .2, .78, .06, .11, .02, .07, '#e0ab42', rot=(0, s * 25, -s * 25), seg=7, lat=4)
    yeux(m, .13, .98, .22, .04)
    with m.lieu(0, .36, .33): m.boite(0, 0, 0, .16, .06, .012, '#b9814e')


# les bassins de l'aquarium et les jardins de la serre : 3 cases sur 2, au centre ; le jeu y ajoute l'eau, la vitre et les animaux offerts
def bac(m, bois, fond, tex):
    m.boite(0, .16, 0, 1.46, .16, .96, bois, tex='planches', rep=1); m.boite(0, .335, 0, 1.4, .02, .9, fond, tex=tex, rep=1)
    for z in (-.95, .95): m.boite(0, .36, z, 1.5, .05, .05, '#fbf0e0', tex='bois-doux', rep=1)
    for x in (-1.45, 1.45): m.boite(x, .36, 0, .05, .05, 1.0, '#fbf0e0', tex='bois-doux', rep=1)
def cadre_verre(m):
    for x in (-1.45, 1.45):
        for z in (-.95, .95): m.tube(x, .98, z, .045, 1.24, '#fbf0e0', seg=8)
    for z in (-.95, .95): m.boite(0, 1.62, z, 1.5, .05, .05, '#fbf0e0', tex='bois-doux', rep=1)
    for x in (-1.45, 1.45): m.boite(x, 1.62, 0, .05, .05, 1.0, '#fbf0e0', tex='bois-doux', rep=1)
def algue(m, x, z, h, col):
    for i in range(3): m.boule(x + .03 * (-1) ** i, .36 + h * (i + .5) / 3, z, .045, h / 5, .02, col, seg=6, lat=4)
def caillou(m, x, z, r, col='#b8b2ac'): m.boule(x, .36 + r * .4, z, r, r * .75, r * .9, col, seg=8, lat=5)
@mod('musee-bac-riviere', 'Musée : le bassin de la rivière')
def _(m):
    bac(m, '#a5764a', '#d8c49a', 'crepi'); cadre_verre(m)
    for x, z, r in ((-1.1, -.5, .2), (-.85, -.65, .13), (.9, -.55, .24), (1.2, -.3, .14), (.2, .5, .1)): caillou(m, x, z, r)
    for x, z, h in ((-1.25, .1, .6), (-.5, -.7, .75), (-.4, -.6, .5), (.45, -.7, .65), (1.25, .4, .45)): algue(m, x, z, h, '#6fae5c')
    m.tube(.2, .45, -.45, .09, .8, '#a5703f', seg=8, rot=(0, 20, 86))
@mod('musee-bac-lac', 'Musée : le bassin du lac')
def _(m):
    bac(m, '#8d5b36', '#c4b08a', 'crepi'); cadre_verre(m)
    for x, z, r in ((-1.2, -.6, .18), (1.1, -.6, .2), (0, -.6, .14)): caillou(m, x, z, r, '#a8b0a4')
    for x, z, h in ((-.9, -.6, .9), (-.75, -.7, .7), (.7, -.7, .95), (.85, -.55, .7), (1.25, .1, .5), (-1.3, .3, .5)): algue(m, x, z, h, '#4f9f6a')
    for x, z in ((-.5, .2), (.35, -.35), (.8, .35)): m.tube(x, 1.5, z, .17, .015, '#7fc46a', seg=10); m.boule(x + .04, 1.53, z, .05, .035, .05, '#ffb3d0', seg=7, lat=4)
@mod('musee-bac-mer', 'Musée : le bassin de la mer')
def _(m):
    bac(m, '#7a9ab8', '#f6e2b4', 'crepi'); cadre_verre(m)
    for x, z, h, c in ((-1.2, -.6, .4, '#ff8f9a'), (-1.0, -.65, .55, '#ff8f9a'), (-1.1, -.45, .3, '#ffb0a0'), (.95, -.6, .5, '#c49af0'), (1.15, -.5, .35, '#d8b4ff'), (.1, -.7, .4, '#ffc45a')): m.tube(x, .36 + h / 2, z, .06, h, c, seg=7, haut=.6); m.boule(x, .36 + h, z, .085, .075, .085, c, seg=7, lat=5)
    for x, z, h in ((-.5, -.7, .8), (.5, -.65, .7), (1.3, .2, .5)): algue(m, x, z, h, '#5ab48a')
    caillou(m, .55, .5, .12, '#e8d4c4'); m.boite(-.35, .45, -.35, .16, .09, .11, '#a5703f', tex='planches', rep=2, rot=(0, 20, 0)); m.tube(-.35, .54, -.35, .11, .3, '#b9814e', seg=8, rot=(0, 20, 90)); m.boule(-.33, .5, -.23, .03, .035, .02, '#f2c14e', seg=6, lat=4)
def fleur(m, x, z, h, col, coeur='#ffd35c'):
    import math
    m.tube(x, .36 + h / 2, z, .013, h, '#5fa84a', seg=5)
    for i in range(5): a = math.radians(i * 72); m.boule(x + .06 * math.cos(a), .36 + h, z + .06 * math.sin(a), .042, .018, .042, col, seg=6, lat=3)
    m.boule(x, .375 + h, z, .032, .024, .032, coeur, seg=6, lat=3)
@mod('musee-bac-fleur', 'Musée : le jardin fleuri')
def _(m):
    bac(m, '#b9814e', '#7fbf62', 'crepi'); C = ('#ff9fb8', '#ffe27a', '#c4a4f4', '#ff8f6a', '#ffffff', '#8fc4ff')
    for i, (x, z, h) in enumerate(((-1.2, -.6, .5), (-.95, -.3, .32), (-.7, -.65, .62), (-.4, -.35, .4), (-.1, -.65, .55), (.2, -.4, .35), (.5, -.65, .6), (.8, -.35, .42), (1.15, -.6, .55), (1.2, -.05, .3), (-1.25, .2, .28), (-.6, .45, .22), (.65, .5, .24))): fleur(m, x, z, h, C[i % 6])
    m.tube(.1, .375, .25, .34, .03, '#cfc3b0', seg=14); m.tube(.1, .385, .25, .28, .03, '#8fd4ee', seg=14); m.boule(.2, .4, .25, .07, .012, .07, '#6fbf6a', seg=7, lat=3)
@mod('musee-bac-arbre', 'Musée : le sous-bois')
def _(m):
    bac(m, '#8d5b36', '#6fa858', 'crepi')
    for x, z, h, r in ((-.75, -.25, 1.25, .15), (.75, -.25, 1.35, .16)):
        m.tube(x, .36 + h / 2, z, r, h, '#9a6a44', seg=10, bas=1.2, haut=.9)
        for a, b, c, q in ((0, 0, 0, .42), (-.3, -.1, .05, .3), (.3, -.08, 0, .3)): m.boule(x + a, .45 + h + b, z + c, q, q * .75, q, '#7cc264' if a else '#8fd074', seg=9, lat=6)
    m.tube(0, .5, .35, .13, .7, '#a5703f', seg=9, rot=(0, 12, 90)); m.tube(.36, .5, .28, .115, .02, '#f0cf9a', seg=9, rot=(0, 12, 90))
    for x, z, c in ((-1.2, .4, '#f0604a'), (-1.05, .55, '#f0604a'), (1.2, .45, '#ffc45a')): m.tube(x, .42, z, .03, .12, '#fff3dc', seg=6); m.boule(x, .49, z, .085, .055, .085, c, seg=8, lat=5)
@mod('musee-bac-sol', 'Musée : le petit monde du sol')
def _(m):
    bac(m, '#a5764a', '#a8d07a', 'crepi')
    for x, z, r in ((-1.15, -.55, .22), (-.85, -.7, .14), (1.1, -.6, .24)): caillou(m, x, z, r)
    for i, (x, z) in enumerate(((-.4, -.7), (-.2, -.6), (.3, -.7), (.5, -.6), (.75, -.7), (1.3, .2), (-1.3, .1))):
        for k in (-1, 0, 1): m.boule(x + k * .035, .36 + .13, z, .014, .14 + .02 * (i % 3), .02, '#5fa84a' if k else '#7cc264', rot=(0, 0, -k * 14), seg=5, lat=4)
    m.tube(0, .44, -.2, .1, .5, '#a5703f', seg=8, rot=(0, -20, 90)); m.boule(-.7, .37, .45, .2, .02, .14, '#8fc46a', seg=8, lat=3); fleur(m, 1.0, .5, .2, '#ffffff'); fleur(m, -.95, -.2, .24, '#ffe27a')


# ------------------------------------------------------------------------------------------------ les espèces
T = list(range(1, 13)); PR, ET, AU, HI = [3, 4, 5], [6, 7, 8], [9, 10, 11], [12, 1, 2]
JOUR, NUIT, MATIN, SOIR, TOUT = [[8, 18]], [[20, 6]], [[5, 11]], [[16, 22]], []
RI, LA, ME = 'riviere', 'lac', 'mer'
def P(id, nom, ou, mois, heures, rar, cm, fam, c, texte, **k): return dict(id='poisson-' + id, sorte='poisson', nom=nom, texte=texte, eaux=ou.split(), mois=mois, heures=heures, rarete=rar, taille=cm, modele='faune-' + fam, couleurs=c.split(), **k)
def I(id, nom, lieu, mil, mois, heures, rar, cm, fam, c, texte, **k): return dict(id='insecte-' + id, sorte='insecte', nom=nom, texte=texte, lieu=lieu, milieux=mil.split(), mois=mois, heures=heures, rarete=rar, taille=cm, modele='faune-' + fam, couleurs=c.split(), **k)
POISSONS = [
    P('goujon', 'Goujon', 'riviere lac', T, TOUT, 1, [8, 16], 'fin', '#c9b08a #f3e6c8 #8a6f4a', 'Petit, curieux et toujours affamé. Le premier ami du pêcheur.'),
    P('vairon', 'Vairon', 'riviere', PR + ET, JOUR, 1, [5, 10], 'fin', '#8fb86a #ffd9c0 #4f7a48', 'Il se promène en bande, jamais seul.'),
    P('gardon', 'Gardon', 'riviere lac', T, JOUR, 1, [12, 28], 'fin', '#b8ccd6 #f4f7f2 #f0785a', 'Ses nageoires rouges le font repérer de loin.'),
    P('ablette', 'Ablette', 'lac', PR + ET + AU, JOUR, 1, [8, 15], 'fin', '#d6e6ee #ffffff #8fb4c8', 'Une petite étincelle d\'argent dans l\'eau claire.'),
    P('carpe', 'Carpe', 'lac', PR + ET + AU, TOUT, 2, [35, 85], 'rond', '#c89a4e #f0d9a0 #8f6a32', 'Tranquille et gourmande, elle fouille la vase toute la journée.'),
    P('carpe-koi', 'Carpe koï', 'lac', PR + ET, JOUR, 4, [40, 80], 'rond', '#fff6ee #ffffff #f2603c', 'On dit qu\'elle porte bonheur à celui qui la regarde passer.'),
    P('truite', 'Truite arc-en-ciel', 'riviere', PR + AU, [[5, 11], [16, 21]], 2, [25, 60], 'fin', '#8fc4b0 #f7ead8 #f08a9a', 'Elle remonte le courant sans jamais se fatiguer.'),
    P('saumon', 'Saumon', 'riviere', [9, 10], TOUT, 3, [60, 110], 'fin', '#f08a72 #fbdcc8 #a85a5a', 'Il revient toujours là où il est né.'),
    P('perche', 'Perche', 'riviere lac', AU + HI, JOUR, 2, [18, 40], 'rond', '#9ab45a #f3ecc0 #4f6a34', 'Elle porte son pyjama rayé toute l\'année.'),
    P('brochet', 'Brochet', 'riviere lac', AU + HI, JOUR, 3, [50, 120], 'fin', '#7a9a5a #e8ecc4 #4f6f3f', 'Un grand sourire plein de dents. Il adore faire peur.'),
    P('anguille', 'Anguille', 'riviere', ET + [9], NUIT, 3, [40, 100], 'long', '#6a7a5a #8f9a72 #4a5644', 'Elle glisse des mains comme un savon.'),
    P('silure', 'Silure', 'lac', PR[2:] + ET, SOIR + [[22, 4]], 4, [90, 220], 'long', '#6f6a7a #a8a0b0 #4a4654', 'Le plus vieux habitant du lac. Ses moustaches ont tout vu.'),
    P('rouge', 'Poisson rouge', 'lac', T, JOUR, 2, [6, 18], 'voile', '#ff9a4a #ffd9a0 #ff7a3a', 'Il s\'est échappé d\'une fête foraine, et il ne regrette rien.'),
    P('combattant', 'Combattant', 'lac', ET, JOUR, 3, [5, 9], 'voile', '#6a8af0 #b0c4ff #e0508a', 'Il est tout petit, mais il se prend pour un dragon.'),
    P('ecrevisse', 'Écrevisse', 'riviere lac', [4, 5, 6, 7, 8, 9], NUIT, 2, [8, 16], 'crustace', '#c8573f #f0a07a #8f3a30', 'Elle marche à reculons pour mieux voir d\'où elle vient.'),
    P('eperlan', 'Éperlan de glace', 'lac riviere', HI, JOUR, 2, [8, 15], 'fin', '#cfeaf6 #ffffff #8fc4e6', 'Transparent comme un glaçon. Il brille sous la glace.'),
    P('poisson-lune', 'Poisson-lune', 'mer', ET + [9], TOUT, 4, [100, 250], 'ballon', '#a8b8d6 #eef2fa #7a8fb8', 'Il se laisse flotter au soleil comme une grosse bouée.'),
    P('etoile-lac', 'Poisson étoile', 'lac', T, [[22, 4]], 5, [20, 35], 'voile', '#4a4a9a #ffe28a #8f7ae0', 'Une nuit, une étoile filante est tombée dans le lac. Depuis, il y nage.', meteo='beau'),
    P('dore', 'Truite dorée', 'riviere', [4, 5, 6], MATIN, 5, [40, 70], 'fin', '#ffd35c #fff3c0 #f0a53a', 'Une légende des rivières. Elle ne sort qu\'à l\'aube, au printemps.'),
    P('pluie', 'Poisson parapluie', 'riviere lac', PR + ET + AU, TOUT, 3, [15, 30], 'ballon', '#7ab4e6 #e4f2fc #4a86c4', 'Il n\'aime que la pluie. Le reste du temps, il boude au fond.', meteo='pluie'),
    P('sardine', 'Sardine', 'mer', T, TOUT, 1, [10, 22], 'fin', '#8fb4d6 #f6fafc #4a78a8', 'Toujours serrée contre ses copines.'),
    P('maquereau', 'Maquereau', 'mer', PR + ET, JOUR, 1, [25, 45], 'fin', '#4a9aa8 #f2f7f4 #2f5f78', 'Il a des vagues dessinées sur le dos.'),
    P('daurade', 'Daurade', 'mer', T, JOUR, 2, [25, 55], 'rond', '#c4ccd6 #f6f4ee #e6b84a', 'Un trait d\'or entre les yeux : la reine de la baie.'),
    P('rouget', 'Rouget', 'mer', PR + AU, JOUR, 2, [15, 35], 'fin', '#f0705f #ffd6c4 #d04a4a', 'Il rougit dès qu\'on le regarde.'),
    P('sole', 'Sole', 'mer', AU + HI, TOUT, 2, [20, 45], 'plat', '#c4a47a #dcc49a #8f7250', 'Elle joue à cache-cache dans le sable. Elle gagne toujours.'),
    P('raie', 'Raie', 'mer', [8, 9, 10], SOIR, 3, [60, 150], 'plat', '#7a8fb0 #a8bcd4 #4f6284', 'Elle vole sous l\'eau.'),
    P('clown', 'Poisson-clown', 'mer', PR + ET, JOUR, 2, [6, 11], 'rond', '#ff8a3a #ffb06a #fff8ee', 'Il fait rire toutes les anémones du récif.'),
    P('chirurgien', 'Poisson-chirurgien', 'mer', ET, JOUR, 2, [12, 25], 'rond', '#3f7ae0 #6fa4f4 #ffd84a', 'Il oublie souvent où il a rangé ses affaires.'),
    P('fugu', 'Poisson-ballon', 'mer', AU + ET, NUIT, 3, [15, 40], 'ballon', '#e6c878 #fff8e6 #a8843f', 'Il se gonfle quand il est surpris. Ne le fais pas sursauter !'),
    P('crabe', 'Crabe', 'mer', PR + ET + AU, TOUT, 1, [8, 20], 'crustace', '#f0734a #ffb48a #d0502f', 'Il marche de travers, mais il va toujours tout droit au but.'),
    P('homard', 'Homard bleu', 'mer', HI + [3], NUIT, 4, [30, 60], 'crustace', '#4a6ac4 #8fa8e6 #30478f', 'Un sur deux millions, paraît-il. Garde-le bien !'),
    P('etoile', 'Étoile de mer', 'mer', T, TOUT, 1, [8, 25], 'etoile', '#ff9f7a #ffe0c4 #f0785a', 'Elle fait des câlins aux rochers.'),
    P('meduse', 'Méduse lune', 'mer', [7, 8, 9], NUIT, 3, [15, 40], 'meduse', '#d6c4f6 #f4ecff #b49ae6', 'Une petite lampe qui danse dans la nuit.'),
    P('hippocampe', 'Hippocampe', 'mer', [4, 5, 6, 7, 8, 9], JOUR, 3, [6, 15], 'hippocampe', '#ffc44a #ffe9a8 #f08a3a', 'Le plus petit cheval du monde. Il galope très lentement.'),
    P('requin', 'Requin-bouée', 'mer', ET + [9], SOIR + [[22, 5]], 5, [150, 400], 'requin', '#8fa4b8 #f4f7fa #5f7488', 'Il veut seulement jouer. Le dire aux autres est plus difficile.'),
    P('thon', 'Thon', 'mer', AU + HI, JOUR, 4, [80, 200], 'requin', '#3f62a0 #dfe8f2 #e6c04a', 'Une vraie torpille ! Il faut des bras solides.')]
INSECTES = [
    I('citron', 'Papillon citron', 'fleur', 'village route foret', PR + ET, JOUR, 1, [4, 6], 'papillon', '#ffe45c #fff3a8 #f0b83a', 'Le premier à se réveiller au printemps.'),
    I('blanc', 'Papillon blanc', 'fleur', 'village route', PR + ET + [9], JOUR, 1, [4, 6], 'papillon', '#fbfbf6 #eef2e6 #8a8a9a', 'Il cherche des choux, et il en trouve.'),
    I('monarque', 'Monarque', 'fleur', 'route foret montagne', [8, 9, 10], JOUR, 3, [8, 11], 'papillon', '#ff8f2e #ffb45c #3a2a30', 'Le grand voyageur : il traverse le monde sur ses ailes.'),
    I('paon', 'Paon du jour', 'fleur', 'foret route lac', ET, JOUR, 2, [5, 7], 'papillon', '#d0503a #e88a5a #5a78d0', 'Quatre grands yeux pour regarder partout à la fois.'),
    I('morpho', 'Morpho azur', 'fleur', 'foret plage', ET, MATIN, 4, [12, 18], 'papillon', '#3f8af4 #7ab8ff #1f3f8a', 'Un bout de ciel qui s\'est mis à voler.'),
    I('cerisier', 'Papillon des cerisiers', 'fleur', 'village lac', [3, 4], JOUR, 3, [4, 7], 'papillon', '#ffc4dc #ffe4ee #f078a8', 'On le prend souvent pour un pétale.'),
    I('neige', 'Papillon des neiges', 'fleur', 'montagne village route', HI, JOUR, 4, [5, 8], 'papillon', '#dff2ff #ffffff #8fc4f0', 'Il ne sort que quand tout est blanc.'),
    I('phalene', 'Phalène brune', 'vole', 'village foret route', PR + ET + AU, NUIT, 1, [3, 6], 'phalene', '#b8946a #d8bc94 #7a5a3f', 'Elle tourne autour des lampes en faisant des cercles parfaits.'),
    I('lune', 'Papillon lune', 'vole', 'foret lac', [5, 6, 7], [[21, 4]], 4, [10, 16], 'phalene', '#b4f0c4 #dffae4 #8f7ad0', 'Il ne vit que quelques nuits, et ce sont les plus belles.'),
    I('sphinx', 'Sphinx violet', 'vole', 'route montagne', ET + [9], SOIR + [[22, 2]], 3, [7, 12], 'phalene', '#a884d6 #e0a8c8 #5f4a94', 'Il pose une devinette avant de s\'envoler.'),
    I('libellule', 'Libellule', 'eau', 'village route lac foret', ET + [5, 9], JOUR, 1, [5, 8], 'libellule', '#5ac4a8 #3f8f94 #d6f2f6', 'Elle fait du sur-place comme un petit hélicoptère.'),
    I('libellule-rouge', 'Libellule rouge', 'eau', 'route lac montagne', [9, 10], JOUR, 2, [4, 6], 'libellule', '#ee5a4a #c43f4a #ffe4dc', 'Quand elle arrive, l\'automne n\'est pas loin.'),
    I('demoiselle', 'Demoiselle bleue', 'eau', 'lac foret', [5, 6, 7], MATIN, 3, [3, 5], 'libellule', '#4a7af0 #7ab4ff #cfe0ff', 'Fine et élégante. Elle ne sort jamais sans ses bijoux.'),
    I('abeille', 'Abeille', 'fleur', 'village route foret', PR + ET, JOUR, 1, [1, 2], 'abeille', '#ffcf4a #f0a83a #eef6fa', 'Toujours pressée : le miel n\'attend pas.'),
    I('bourdon', 'Bourdon', 'fleur', 'village route montagne', PR + ET + [9], JOUR, 2, [2, 4], 'abeille', '#f6b43a #fff3dc #e4ecf2', 'Trop gros pour voler, dit-on. Personne ne le lui a répété.'),
    I('coccinelle', 'Coccinelle', 'sol', 'village route foret', PR + ET + [9, 10], JOUR, 1, [1, 2], 'coccinelle', '#f04a3a #ffffff #2e2430', 'Fais un vœu avant qu\'elle s\'envole.'),
    I('coccinelle-or', 'Coccinelle dorée', 'sol', 'route foret', [5, 6], JOUR, 4, [1, 2], 'coccinelle', '#ffcf3a #ffffff #a8602e', 'Deux vœux pour le prix d\'un !'),
    I('scarabee', 'Scarabée vert', 'arbre', 'foret village route', ET, JOUR, 2, [2, 4], 'scarabee', '#4fae5a #7fd07a #2f5a3a', 'Sa carapace change de couleur au soleil.'),
    I('rhinoceros', 'Scarabée rhinocéros', 'arbre', 'foret', [7, 8], NUIT, 3, [4, 8], 'scarabee', '#8a5236 #a86a44 #4a2c24', 'Le champion de lutte du sous-bois.'),
    I('hercule', 'Scarabée hercule', 'arbre', 'foret plage', [7, 8], [[22, 5]], 5, [10, 17], 'scarabee', '#d8c44a #5a4a3a #2e2430', 'Le plus fort du monde : il porte cent fois son poids.'),
    I('lucane', 'Lucane', 'arbre', 'foret montagne', ET, SOIR + [[22, 6]], 3, [4, 8], 'lucane', '#5a3a34 #7a4f40 #3a2628', 'Un petit cerf qui aurait rétréci au lavage.'),
    I('lucane-or', 'Lucane doré', 'arbre', 'foret', [7, 8], [[23, 5]], 5, [6, 9], 'lucane', '#f0c040 #ffe08a #a8702e', 'Les collectionneurs en rêvent la nuit. Lui aussi sort la nuit.'),
    I('cigale', 'Cigale', 'arbre', 'village plage route', ET, JOUR, 2, [3, 6], 'scarabee', '#a8b06a #d6dca0 #6a6a3f', 'Elle chante tout l\'été, et personne ne lui a demandé d\'arrêter.'),
    I('sauterelle', 'Sauterelle', 'sol', 'route village lac', ET + [9], JOUR, 1, [3, 6], 'sauterelle', '#8fce5a #b8e07a #5a8f3f', 'Un saut, deux sauts... et hop, elle est chez le voisin.'),
    I('grillon', 'Grillon', 'sol', 'village route foret', [8, 9, 10, 11], NUIT, 1, [2, 4], 'sauterelle', '#6a4a3a #8f6a50 #4a3028', 'Le violoniste du soir. Il joue sans partition.'),
    I('criquet', 'Criquet des sables', 'sol', 'plage montagne', ET + AU, JOUR, 2, [4, 8], 'sauterelle', '#e0b878 #f0d6a4 #a8804a', 'Il est de la couleur de sa plage préférée.'),
    I('luciole', 'Luciole', 'vole', 'foret lac village', [6, 7], [[20, 3]], 2, [1, 2], 'luciole', '#f0ff8a #f07a5a #4a3a44', 'Une petite lanterne qui sait voler.'),
    I('luciole-bleue', 'Luciole bleue', 'vole', 'foret lac grotte', [6, 7, 8], [[22, 3]], 4, [1, 2], 'luciole', '#8ae4ff #a88af0 #3a3a5a', 'Elle éclaire le chemin de ceux qui se sont perdus.'),
    I('escargot', 'Escargot', 'sol', 'village route foret lac', T, TOUT, 1, [3, 7], 'escargot', '#d8955a #f3dcb4 #a8643a', 'Il est toujours chez lui, où qu\'il aille.', meteo='pluie'),
    I('escargot-rose', 'Escargot bonbon', 'sol', 'foret lac plage', PR + ET + AU, TOUT, 3, [4, 8], 'escargot', '#ffa8c8 #fff0e6 #c88af0', 'Sa coquille sent la fraise. Il ne faut pas la goûter.', meteo='pluie'),
    I('chenille', 'Chenille verte', 'sol', 'village foret route', [3, 4, 5, 9], TOUT, 1, [3, 6], 'chenille', '#a4d85a #c8ec8a #6f9a44', 'Elle a un grand projet, mais c\'est une surprise.'),
    I('chenille-neige', 'Chenille en laine', 'sol', 'montagne village', HI, TOUT, 3, [4, 7], 'chenille', '#f4eee6 #dfe8f2 #c4a8a0', 'Elle a tricoté son manteau toute seule.'),
    I('araignee', 'Araignée', 'arbre', 'foret village grotte', AU + ET, NUIT, 1, [2, 5], 'araignee', '#8a7a9a #c4b4d4 #4f4460', 'Elle est très timide, et très douée en dentelle.'),
    I('araignee-cristal', 'Araignée de cristal', 'sol', 'grotte montagne', T, TOUT, 4, [4, 9], 'araignee', '#a4d8f4 #e6f6ff #6a8fc4', 'Au fond des grottes, sa toile brille comme un lustre.'),
    I('mante', 'Mante', 'sol', 'route foret lac', [8, 9, 10], JOUR, 2, [6, 10], 'mante', '#8fcc6a #b8e494 #5f8f44', 'Elle est très polie : elle joint toujours les mains.'),
    I('mante-orchidee', 'Mante orchidée', 'fleur', 'foret plage', [5, 6, 7, 8, 9], JOUR, 5, [5, 8], 'mante', '#ffd0e4 #fff0f6 #e88ab8', 'Une fleur ? Non, regarde mieux.')]
QUEUE = {'fin': -.19, 'rond': -.16, 'voile': -.09, 'long': -.24, 'plat': -.08, 'requin': -.2, 'ballon': -.14}
PRIX = {1: 60, 2: 150, 3: 400, 4: 1200, 5: 4000}


def modeles(noms=()):
    ch = os.path.join(CONTENU, 'decors3d.json'); j = lire_json(ch)
    for nom, (titre, f, k) in MOD.items():
        if noms and nom not in noms: continue
        m = Modele(); f(m)
        if nom.endswith('-queue'):                  # la queue à sa place, derrière le corps (le jeu la fait tourner autour de son bord avant)
            for q in m.formes: q['pos'][2] = round(q['pos'][2] + QUEUE.get(nom[6:-6], 0), 3)
        t = sum({'boite': 12, 'prisme': 8, 'cone': 2 * q.get('seg', 8), 'cylindre': 4 * q.get('seg', 8), 'sphere': 2 * q.get('seg', 8) * (q.get('lat', 5) - 1)}[q['forme']] for q in m.formes); print('%-26s %3d formes %5d triangles' % (nom, len(m.formes), t))
        poser(j, 'decors', 'nom', {'nom': nom, 'titre': titre, **k, **({'traversable': True} if nom.startswith('faune-') else {}), 'seulJSON': True, **m.plus, 'formes': m.formes})
    ecrire_json(ch, j)


def ecrire(ch, j, indent=1):
    with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(j, ensure_ascii=False, indent=indent) + '\n')


def objets():
    ch = os.path.join(CONTENU, 'objets.json'); j = lire_json(ch); ids = {o['id'] for o in j['objets']}; n = 0
    for e in POISSONS + INSECTES:
        if e['id'] in ids: continue
        j['objets'].append({'id': e['id'], 'nom': e['nom'], 'type': 'faune', 'prix': PRIX[e['rarete']], 'description': e['texte'] + ' Le musée du village sera ravi de l\'accueillir.', 'seul3d': True}); n += 1
    if 'filet-insectes' not in ids: j['objets'].append({'id': 'filet-insectes', 'nom': 'Filet à insectes', 'type': 'cle', 'prix': 0, 'description': 'Un grand filet tout léger. Approche-toi doucement d\'un insecte, puis A !', 'seul3d': True}); n += 1
    ecrire(ch, j); print(n, 'objets ajoutés')


def reglages():
    ch = os.path.join(CONTENU, 'musee3d.json')
    if os.path.exists(ch) and '--neuf' not in sys.argv: return
    r = {'_aide': 'Pêche, insectes et musée (source/faune.h, source/musee.h) : tout se règle dans l\'atelier → Musée. Une espèce de plus : une ligne de « especes » et son objet du même id dans objets.json.',
         'actif': True, 'indices': True,
         'musee': {'nom': 'Musée du village', 'carte': 'bourg-trefle', 'x': 16, 'y': 8, 'batiment': 'musee', 'conservateur': 'Célestin'},
         'peche': {'chancePoisson': 65, 'mer': ['recif-corail', 'lagon-turquoise', 'epaves-englouties', 'abysses', 'grotte-marine', 'plage-coquillages', 'plage-des-marees', 'port-bleu', 'port-maree', 'cote-du-phare', 'banquise'], 'sauf': []},
         'insectes': {'nombre': 5, 'cadence': 5, 'mefiance': 100, 'portee': 100, 'objet': 'filet-insectes', 'sauf': ['ligue-des-amis']},
         'raretes': [100, 45, 18, 7, 2.5], 'vente': 100, 'pieces': 20,
         'paliers': [{'nombre': 5, 'argent': 500, 'objet': 'super-bulle', 'quantite': 5, 'texte': 'Les premières vitrines sont remplies !'},
                     {'nombre': 15, 'argent': 1500, 'objet': 'rappel-max', 'quantite': 2, 'texte': 'On vient déjà de loin pour voir ta collection.'},
                     {'nombre': 30, 'argent': 3000, 'objet': 'bonbon-dore', 'quantite': 3, 'texte': 'Le musée est plein de vie grâce à toi !'},
                     {'nombre': 50, 'argent': 6000, 'objet': 'bulle-maitre', 'quantite': 1, 'texte': 'Une collection dont on parle dans toutes les régions !'},
                     {'nombre': 72, 'argent': 15000, 'objet': 'bonbon-dore', 'quantite': 10, 'texte': 'Complet ! Tu es la plus belle étoile de ce musée.'}],
         'especes': POISSONS + INSECTES}
    ids = {o['id'] for o in lire_json(os.path.join(CONTENU, 'objets.json'))['objets']}; assert all(p['objet'] in ids for p in r['paliers']), [p['objet'] for p in r['paliers'] if p['objet'] not in ids]
    c = lambda o: json.dumps(o, ensure_ascii=False); o = ['{']
    for i, (k, v) in enumerate(r.items()):
        f = ',' if i < len(r) - 1 else ''
        if k in ('especes', 'paliers'): o.append(' %s: [' % c(k)); o += ['  ' + c(x) + (',' if x is not v[-1] else '') for x in v]; o.append(' ]' + f)
        else: o.append(' %s: %s%s' % (c(k), c(v), f))
    t = '\n'.join(o + ['}']) + '\n'; assert json.loads(t) == r
    with open(ch, 'w', encoding='utf-8') as f: f.write(t)
    print('musee3d.json écrit :', len(POISSONS), 'poissons,', len(INSECTES), 'insectes')


# ------------------------------------------------------------------------------------------------ les cartes : le hall, l'aquarium, la serre
def salle(id, nom, L, H, sol, tapis, mur, dec, hab, passages, porte=None):
    ch = os.path.join(CONTENU, 'cartes', id + '.json')
    if os.path.exists(ch) and '--neuf' not in sys.argv: return
    s = [[sol] * L for _ in range(H)]
    for x0, y0, x1, y1, c in tapis:
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): s[y][x] = c
    if porte: s[porte[1]][porte[0]] = 'B'
    ecrire(ch, {'nom': nom, 'largeur': L, 'hauteur': H, 'sol': [''.join(r) for r in s], 'hauteurs': ['1' * L] * H, 'decor': [{'type': t, 'x': x, 'y': y} for t, x, y in dec],
                'decors': {t: ({'bloque': 1, 'lumiere': 1} if t in ('lampe',) else {'bloque': 1}) for t in sorted({d[0] for d in dec})}, 'maisons': [], 'entrees': [], 'habitants': hab, 'passages': passages,
                'ambiance': 'interieur', 'taux': 0, 'rencontres': [], 'interieur': True, 'mur': mur, 'seul3d': True}); print('cartes/%s.json écrite' % id)


def cartes():
    bac = lambda nom, x, y, role, id: {'nom': nom, 'x': x, 'y': y, 'musee': role, 'id': id}
    vit = lambda nom, x, y, role, id: {'nom': nom, 'x': x, 'y': y, 'vitrine': role, 'id': id}
    pan = lambda x, y, *t, id=1: {'nom': 'Panneau', 'x': x, 'y': y, 'panneau': True, 'texte': list(t), 'id': id}
    salle('musee', 'Musée du village', 13, 9, 'a', [(6, 2, 6, 7, 'A'), (1, 4, 11, 4, 'A')], '#e3f0ec',
          [('musee-comptoir', 6, 1), ('musee-statue', 9, 6), ('plante', 0, 0), ('plante', 12, 0), ('plante', 0, 8), ('plante', 12, 8), ('lampe', 4, 0), ('lampe', 8, 0), ('fauteuil', 2, 7), ('bibliotheque', 1, 0), ('bibliotheque', 11, 0)],
          [{'nom': 'Célestin', 'x': 6, 'y': 0, 'cheveux': '#d8d2cc', 'habit': '#6aa39a', 'id': 10, 'regard': 'y+', 'role': 'conservateur', 'texte': ['Bienvenue au musée !']},
           pan(4, 7, 'À gauche : l\'aquarium. À droite : la serre des insectes.', 'Dans le hall : les trouvailles des points brillants.'),
           vit('Vitrine des pierres', 3, 2, 'pierres', 20), vit('Vitrine des coquillages', 4, 2, 'coquillages', 21), vit('Vitrine des fossiles', 8, 2, 'fossiles', 22), vit('Vitrine des fleurs', 9, 2, 'fleurs', 23), vit('Vitrine des insectes trouvés', 3, 6, 'insectes', 24)],
          [{'x': 6, 'y': 8, 'carte': 'bourg-trefle', 'vx': 16, 'vy': 10, 'porte': 'y+'}, {'x': 0, 'y': 4, 'carte': 'musee-aquarium', 'vx': 11, 'vy': 7, 'porte': 'x-'}, {'x': 12, 'y': 4, 'carte': 'musee-serre', 'vx': 1, 'vy': 7, 'porte': 'x+'}], (6, 8))
    salle('musee-aquarium', 'Musée — l\'aquarium', 13, 9, 'q', [(0, 6, 12, 7, 'y')], '#cfe4f2',
          [('plante', 0, 0), ('lampe', 6, 0), ('plante', 12, 0), ('fauteuil', 3, 8), ('fauteuil', 9, 8)],
          [bac('Bassin de la rivière', 2, 3, 'riviere', 10), bac('Bassin du lac', 6, 3, 'lac', 11), bac('Bassin de la mer', 10, 3, 'mer', 12), pan(6, 8, 'L\'aquarium du village', 'Chaque poisson offert au musée nage ici. A devant un bassin : la liste.')],
          [{'x': 12, 'y': 7, 'carte': 'musee', 'vx': 1, 'vy': 4, 'porte': 'x+'}])
    salle('musee-serre', 'Musée — la serre des insectes', 13, 9, 'D', [(0, 6, 12, 7, 'A')], '#e6f2d8',
          [('plante', 0, 0), ('plante', 4, 0), ('plante', 8, 0), ('plante', 12, 0), ('lampe', 6, 0), ('plante', 12, 8)],
          [bac('Le jardin fleuri', 2, 3, 'fleur', 10), bac('Le sous-bois', 6, 3, 'arbre', 11), bac('Le petit monde du sol', 10, 3, 'sol', 12), pan(6, 8, 'La serre des insectes', 'Chaque insecte offert au musée vit ici, bien au chaud. A devant un jardin : la liste.')],
          [{'x': 0, 'y': 7, 'carte': 'musee', 'vx': 11, 'vy': 4, 'porte': 'x-'}])


def listes():
    ch = os.path.join(CONTENU, 'cartes', 'liste.json'); l = lire_json(ch)
    for id, nom in (('musee', 'Musée du village'), ('musee-aquarium', 'Musée — l\'aquarium'), ('musee-serre', 'Musée — la serre des insectes')):
        if not any(c['id'] == id for c in l): l.insert(next((i for i, c in enumerate(l) if c['id'] > id), len(l)), {'id': id, 'nom': nom, 'interieur': True})
    with open(ch, 'w', encoding='utf-8') as f: f.write(json.dumps(l, ensure_ascii=False, indent=1))
    ch = os.path.join(CONTENU, 'pnj3d.json'); p = lire_json(ch)
    if 'musee:10' not in p['habitants']: p['habitants']['musee:10'] = 'peau::ffdcc4,cheveux:courts:d8d2cc,haut:veste:6aa39a,bas:pantalon:5a5a72,chaussures:chaussures:8d5b36,accessoire:papillon:ff9f6a,barbe:moustache:'; ecrire(ch, p)


if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if a and a[0] != 'modeles': modeles(a)
    else:
        modeles()
        if not a: objets(); reglages(); cartes(); listes()
