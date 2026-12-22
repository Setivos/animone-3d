"""La garde-robe saisonnière (idée choisie par steve, 2026-12-22) : des tenues de Noël, de printemps, d'été et de la Nuit des Lanternes, en
vente dans les boutiques entre les dates de leur saison (« saisons » d'apparence3d.json : les dates, l'état et la remise se règlent dans
l'admin → Modèles 3D → Personnages). Achetée, une pièce reste dans la garde-robe toute l'année.
« saison » : l'identifiant de la saison ; « conseil » : la couleur mise à l'essayage et à l'achat (on la change ensuite comme les autres).
Lu par tools/personnages3d.py (les morceaux communs y sont) : python3 tools/personnages3d.py"""
import math
from detail3d import Boule, plus
import personnages3d
from personnages3d import (T, TS, TC, TV, PEAU, ENCRE, BLANC, CREME, CUIR, OR, GRIS, SEMELLE, autour, buste, bassin, bras, manches, avantbras_nu, ourlet_manche,
                           jambes, rebord, ceinture, semelle)
from personnages3d_base import ACIER, MARRON, ANNEAU, DOME, sin, cos, col, jupon, bretelles, cordons

SAISONS = {
    'noel': {'nom': 'Noël', 'du': '12-01', 'au': '01-06', 'etat': 'auto', 'remise': 20, 'texte': 'Les tenues de Noël sont arrivées dans les boutiques !'},
    'printemps': {'nom': 'Printemps', 'du': '03-20', 'au': '05-31', 'etat': 'auto', 'remise': 20, 'texte': 'Les tenues de printemps fleurissent dans les boutiques !'},
    'ete': {'nom': 'Été', 'du': '06-15', 'au': '09-10', 'etat': 'auto', 'remise': 20, 'texte': 'Les tenues d\'été sont arrivées dans les boutiques : direction la plage !'},
    'lanternes': {'nom': 'Nuit des Lanternes', 'du': '10-10', 'au': '11-10', 'etat': 'auto', 'remise': 20, 'texte': 'Les tenues de la Nuit des Lanternes sont dans les boutiques. Bouh !'}}
ROUGE, SAPIN, NEIGE, NEIGE2, FEUILLE, NUIT, ORANGE = '#e5544b', '#3fa37a', '#ffffff', '#eef3fa', '#5fae52', '#2b2140', '#ff8a3a'


def piece(saison, id, partie, nom, prix, conseil, **k): return personnages3d.piece(id, partie, nom, verrou=True, prix=prix, saison=saison, conseil=conseil, **k)
def fourrure(p, y, r, h, n=16, rz=None, incl=0):
    """un tour de fourrure blanche : un anneau, et des touffes dessus"""
    rz = rz or r; p.tour((0, y, 0), (r, h, rz), NEIGE, [[-1, .95], [-.5, 1.03], [.5, 1.03], [1, .95]], [incl, 0, 0] if incl else None, seg=20)
    for i in range(n):
        a = 360 * i / n; q = autour(a, r, y + h * .25 * (1 if i % 2 else -1) - rz * cos(a) * sin(incl), rz); p.boule(q, (h * 1.15, h * .95, h * .7), NEIGE2 if i % 2 else NEIGE, [0, a, 0], seg=7, lat=4)
def pompon(p, c, r): B = Boule(c, (r * .8,) * 3, 'tete'); p.boule(c, r, NEIGE, seg=10, lat=7); [p.boule(B.vers(i * 137.5, math.degrees(math.asin(1 - 2 * (i + .5) / 14)))[0], r * .46, (NEIGE, NEIGE2)[i % 2], seg=6, lat=4) for i in range(14)]
def poignets(p, c, r=.058): p.bras = True; p.fuseau((.2215, .482, 0), (.2265, .45, .002), r, r, c, True, seg=10); p.bras = None
def houx(p, q, r=.05, n=(0, 0, 1)):
    for s in (1, -1): p.lame(q, (s, .35, 0), r * 1.5, r * .42, SAPIN, n, .012, profil=[[-1, .2], [-.5, .9], [-.2, .6], [.2, 1], [.5, .6], [1, 0]], seg=6)
    [p.boule(plus(q, (x * r, y * r, .014)), r * .22, ROUGE, seg=7, lat=5) for x, y in ((-.16, -.05), (.18, 0), (0, .24))]
def flocon(p, q, r, c=NEIGE):
    for i in range(3): a = i * 60; p.boite(q, (r * .1, r, .004), c, [0, 0, a])
    [p.boite(plus(q, (-sin(i * 60) * r * .68, cos(i * 60) * r * .68, .001)), (r * .3, r * .09, .004), c, [0, 0, i * 60]) for i in range(6)]


# ================================================================ Noël
@piece('noel', 'bonnet-pere-noel', 'chapeau', 'Bonnet du Père Givre', 700, '#e5544b', couvre=1.08)
def _(p):
    p.tour((0, 1.2, -.02), (.33, .13, .32), T, DOME, [-4, 0, 0], seg=20); fourrure(p, 1.095, .34, .042, 18, .33, -4)
    P = [(.02, 1.3, -.03), (.08, 1.36, -.045), (.15, 1.385, -.065), (.22, 1.37, -.085), (.28, 1.325, -.1), (.325, 1.26, -.11), (.355, 1.19, -.115), (.37, 1.12, -.115)]; R = (.2, .165, .137, .115, .096, .08, .064, .05)      # la pointe retombe sur le côté
    [p.boule(P[i], R[i], T, seg=12, lat=8) for i in range(8)]; pompon(p, (.374, 1.06, -.115), .062)
@piece('noel', 'bois-de-renne', 'chapeau', 'Bois de renne', 500, '#d9c08a')
def _(p):
    A = [(sin(a) * .345, 1.02 + cos(a) * .32, .03) for a in range(-98, 99, 14)]; [p.fuseau(A[i], A[i + 1], .017, .017, MARRON, seg=6, bouts=i in (0, 13)) for i in range(14)]
    for s in (1, -1):
        L = [(s * .13, 1.32, .03), (s * .19, 1.43, .02), (s * .27, 1.51, 0), (s * .3, 1.62, 0)]; [p.fuseau(L[i], L[i + 1], (.026, .023, .019)[i], (.023, .019, .012)[i], T, seg=8) for i in range(3)]
        p.fuseau(L[1], (s * .13, 1.54, .035), .02, .011, TV, seg=8); p.fuseau(L[2], (s * .37, 1.54, .01), .018, .01, TV, seg=8); p.fuseau((s * .16, 1.38, .025), (s * .25, 1.38, .05), .018, .01, T, seg=8)
        d = (s, .12, .1); p.lame((s * .24, 1.27, .03), d, .15, .05, MARRON, (0, -.2, 1), .024); p.lame((s * .245, 1.27, .045), d, .11, .028, '#ffb8c8', (0, -.2, 1), .016); p.boule((s * .13, 1.32, .035), (.034, .02, .034), TS, seg=9, lat=5)
    houx(p, (0, 1.36, .05), .055)
@piece('noel', 'manteau-noel', 'haut', 'Manteau du Père Givre', 1800, '#e5544b', couvre=.25)
def _(p):
    buste(p, T, 1.14, .5, .2); p.tour((0, .305, 0), (.245, .1, .228), T, [[-1, 1], [-.2, .92], [.5, .84], [1, .78]], seg=20); fourrure(p, .218, .246, .032, 18, .229); manches(p, T, 1.36, T); poignets(p, NEIGE, .063)
    p.boite((0, .53, .182), (.034, .15, .012), NEIGE, [3, 0, 0]); p.boite((0, .31, .208), (.034, .075, .014), NEIGE, [-12, 0, 0]); [p.boule((0, y, z), (.036, .024, .012), NEIGE2, seg=8, lat=4) for y, z in ((.62, .186), (.55, .192), (.48, .19), (.33, .215), (.27, .225))]
    p.bandeau(.4, .219, .05, ENCRE, .2, 18); p.boite((0, .4, .204), (.042, .033, .008), OR); p.boite((0, .4, .209), (.026, .018, .007), ENCRE); p.boite((.008, .4, .214), (.018, .004, .004), OR); [p.bouton(0, y, z, OR, .013) for y, z in ((.6, .205), (.5, .206))]
    p.tour((0, .725, -.004), (.15, .036, .142), NEIGE, [[-1, .95], [0, 1.06], [1, .85]], seg=16); [p.boule(autour(a, .148, .722 + .01 * (i % 2), .142), (.036, .03, .024), (NEIGE, NEIGE2)[i % 2], [0, a, 0], seg=7, lat=4) for i, a in enumerate(range(0, 360, 30))]
@piece('noel', 'pull-noel', 'haut', 'Pull de Noël', 900, '#5fc46a')
def _(p):
    p.tour((0, .49, 0), (.21, .2, .188), T, [[-1, .86], [-.82, .97], [-.3, 1.02], [.2, .98], [.55, .92], [.82, .73], [1, .5]], seg=20); p.bandeau(.305, .188, .044, TS, .168); manches(p, T, 1.38, TS, True, .054); p.tour((0, .735, -.004), (.112, .034, .108), TS, [[-1, 1.08], [0, 1.1], [1, .95]], seg=16)
    p.bandeau(.375, .211, .012, CREME, .189, 20); p.bandeau(.62, .204, .012, CREME, .182, 20)
    [p.lame((sin(a) * .214, .392, cos(a) * .192), (0, 1, 0), .034, .015, CREME, (sin(a), 0, cos(a)), .006, seg=5, profil=[[-1, 1], [1, 0]]) for a in range(0, 360, 20)]
    p.boule((0, .505, .192), (.052, .044, .012), CUIR, seg=12); p.boule((0, .485, .203), (.03, .022, .01), '#d9b088', seg=10, lat=5); p.boule((0, .497, .214), .013, ROUGE, seg=8, lat=5, lum=.3); [p.boule((s * .022, .52, .203), (.007, .009, .004), ENCRE, seg=6, lat=4) for s in (1, -1)]           # un renne sur le ventre
    for s in (1, -1): p.fuseau((s * .025, .54, .194), (s * .045, .59, .186), .006, .005, MARRON, seg=5); p.fuseau((s * .037, .567, .19), (s * .066, .58, .183), .005, .004, MARRON, seg=5); p.lame((s * .045, .528, .19), (s, .3, 0), .036, .012, CUIR, ep=.008, seg=5)
    [flocon(p, (s * .118, .5, .162), .026) for s in (1, -1)]; [flocon(p, (x, .5, -.187), .04) for x in (0,)]
@piece('noel', 'bottes-fourrees', 'chaussures', 'Bottes fourrées', 600, '#2f3a4a')
def _(p):
    p.jambe = True; p.tour((0, -.215, -.002), (.087, .095, .089), T, [[-1, .98], [-.4, .92], [.4, .97], [1, 1.03]]); fourrure(p, -.118, .092, .02, 10); p.boule((0, -.299, .034), (.079, .046, .117), T, seg=12); p.boule((0, -.306, .108), (.061, .036, .048), TV, seg=10); semelle(p, MARRON, -.337, .015, (.082, .126))
    p.tour((0, -.255, 0), (.087, .011, .089), OR, [[-1, 1], [1, 1]]); [p.boule((x, -.15, .097), .013, OR, seg=7, lat=5) for x in (-.02, .02)]; p.jambe = False
@piece('noel', 'hotte-cadeaux', 'accessoire', 'Hotte à cadeaux', 1000, '#e5544b')
def _(p):
    p.bras = False; p.tour((0, .48, -.265), (.155, .17, .115), T, [[-1, .72], [-.75, .97], [-.2, 1.04], [.4, .94], [.8, .82], [1, .86]], seg=16); p.tour((0, .655, -.265), (.14, .02, .106), NEIGE, [[-1, .95], [0, 1.08], [1, .95]], seg=16); p.boule((.05, .42, -.365), (.05, .05, .022), TS, [0, -14, 0], seg=9, lat=5); bretelles(p, CUIR)
    for (x, y, z), t, r, c, d in (((-.065, .725, -.27), .058, (4, 20, 12), SAPIN, OR), ((.06, .715, -.245), .048, (-6, -15, -14), '#4f8fe8', NEIGE), ((.01, .77, -.3), .045, (0, 40, 4), '#ffd23f', ROUGE)):
        p.boite((x, y, z), (t, t, t), c, r); p.boite((x, y, z), (t * 1.03, t * 1.03, t * .2), d, r); p.boite((x, y, z), (t * .2, t * 1.03, t * 1.03), d, r); [p.boule((x + s * t * .35, y + t * 1.15, z), (t * .36, t * .2, t * .16), d, [0, 0, s * 25], seg=7, lat=4) for s in (1, -1)]
    p.fuseau((.115, .64, -.24), (.125, .79, -.235), .012, .012, NEIGE, seg=7); p.fuseau((.125, .79, -.235), (.16, .815, -.235), .012, .012, ROUGE, seg=7); p.fuseau((.16, .815, -.235), (.185, .785, -.235), .012, .012, NEIGE, seg=7); [p.fuseau((.117 + .002 * k, .67 + .04 * k, -.24), (.118 + .002 * k, .686 + .04 * k, -.24), .0135, .0135, ROUGE, seg=7, bouts=False) for k in range(3)]; p.bras = None

# ================================================================ le printemps
@piece('printemps', 'couronne-fleurs', 'chapeau', 'Couronne de fleurs', 600, '#ff8fb8')
def _(p):
    B = [autour(a, .33, 1.14 + .03 * cos(a), .32) for a in range(0, 361, 24)]; [p.fuseau(plus(B[i], (0, 0, -.03)), plus(B[i + 1], (0, 0, -.03)), .016, .016, FEUILLE, seg=6, bouts=False) for i in range(15)]
    for i, a in enumerate(range(0, 360, 30)):
        q = autour(a, .345, 1.145 + .03 * cos(a), .335); q = plus(q, (0, 0, -.03)); n = (sin(a), .4, cos(a)); p.fleur(q, (.066, .046)[i % 2], (T, BLANC, TC, '#ffd86b')[i % 4], OR if i % 4 != 3 else '#ff8a3a', n)
        b = plus(autour(a + 15, .34, 1.14, .33), (0, 0, -.03)); [p.lame(b, (cos(a) * s, .55, -sin(a) * s), .07, .022, FEUILLE, (sin(a), 0, cos(a)), .01, seg=5) for s in (1, -1)]
@piece('printemps', 'robe-petales', 'haut', 'Robe pétales', 1600, '#ff8fb8', couvre=.19)
def _(p):
    buste(p, T, 1.07); p.tour((0, .29, 0), (.22, .12, .205), TS, [[-1, 1], [-.2, .9], [.45, .8], [1, .72]], seg=20)
    for n, y, l, r, c, d in ((9, .405, .275, .16, TS, 0), (9, .41, .235, .172, T, 20), (9, .415, .17, .18, TC, 0)):                              # trois rangs de pétales
        for i in range(n): a = d + 360 * i / n; p.lame(autour(a, r * .86, y, r * .78), (sin(a) * .62, -1, cos(a) * .6), l, .068, c, (sin(a), .5, cos(a)), .016, profil=[[-1, .45], [-.5, .72], [.2, 1], [.65, .85], [.9, .42], [1, .1]], seg=8)
    p.bandeau(.42, .176, .03, FEUILLE, .154); [p.lame(autour(a, .172, .425, .15), (sin(a) * .5, -1, cos(a) * .5), .06, .02, FEUILLE, (sin(a), .3, cos(a)), .008, seg=5) for a in range(10, 370, 40)]
    p.bras = True; p.boule((.2, .635, 0), (.082, .064, .078), TC, mir=True, seg=12); [p.lame((.222, .69, z), (.32, -1, z * 4), .135, .058, c, (1, .4, z * 6), .014, mir=True, profil=[[-1, .6], [0, 1], [.7, .7], [1, .1]]) for z, c in ((-.035, T), (.035, T), (0, TC))]; p.bras = None; avantbras_nu(p, True); [p.boule(autour(a, .1, .712, .104), (.03, .012, .024), TC, [0, a, 0], seg=7, lat=4) for a in range(0, 360, 40)]; p.fleur((.075, .6, .172), .042, BLANC, OR, (.35, .1, 1))
@piece('printemps', 'cire-pluie', 'haut', 'Ciré de pluie', 1200, '#ffb347', couvre=.24)
def _(p):
    buste(p, T, 1.13, .5, .2); p.tour((0, .31, 0), (.24, .1, .222), T, [[-1, 1], [-.2, .93], [.5, .85], [1, .79]], seg=20); p.tour((0, .212, 0), (.243, .008, .225), TS, [[-1, 1], [1, 1]], seg=20); manches(p, T, 1.38, TS, True, .056)
    p.boule((0, .765, -.12), (.165, .08, .1), T, seg=14, lat=8); p.boule((0, .79, -.108), (.12, .055, .07), '#4f8fe8', seg=12, lat=6); p.tour((0, .73, 0), (.138, .034, .132), TC, [[-1, 1.02], [0, 1.08], [1, .86]], seg=16)
    p.boite((.02, .53, .186), (.032, .165, .008), TC, [3, 0, 0]); [(p.bouton(.02, y, z, BLANC, .015), p.bouton(.02, y, z + .006, TS, .006)) for y, z in ((.65, .186), (.56, .197), (.47, .194), (.38, .19))]; p.boite((.02, .29, .214), (.032, .075, .008), TC, [-11, 0, 0])
    [(p.boite((s * .125, .345, .168), (.044, .036, .01), TC, [-8, s * 33, 0], bras=False), p.boite((s * .127, .376, .172), (.047, .01, .011), TS, [-8, s * 33, 0], bras=False)) for s in (1, -1)]
    [(p.boule((s * .03, .56, -.192), (.03, .042, .006), '#4f8fe8', seg=9, lat=5), p.lame((s * .03, .585, -.192), (0, 1, 0), .04, .02, '#4f8fe8', ep=.006, profil=[[-1, 1], [1, 0]], seg=6)) for s in (0,)]
@piece('printemps', 'bottes-pluie', 'chaussures', 'Bottes de pluie', 500, '#e5544b')
def _(p):
    p.jambe = True; p.tour((0, -.2, -.002), (.088, .11, .089), T, [[-1, .98], [-.4, .93], [.4, .99], [1, 1.06]], seg=14); p.tour((0, -.096, -.002), (.095, .012, .096), TS, ANNEAU, seg=14); p.boule((0, -.299, .034), (.078, .046, .116), T, seg=14, lat=8); semelle(p, TS, -.336, .016, (.081, .125)); p.boule((-.03, -.275, .1), (.018, .01, .024), BLANC, [30, 0, 0], seg=7, lat=4)
    [p.boule((sin(a) * r, y, cos(a) * r), .019, BLANC, [0, a, 0], seg=7, lat=4) for a, y, r in ((25, -.135, .083), (100, -.17, .079), (165, -.14, .082), (230, -.18, .078), (300, -.15, .081), (345, -.195, .078), (65, -.225, .078))]; p.jambe = False
@piece('printemps', 'panier-fleuri', 'accessoire', 'Panier fleuri', 700, '#ff8fb8')
def _(p):
    p.bras = False; O, F = '#d9b47a', '#b98d50'; x0 = (.29, .29, .03); p.tour(x0, (.085, .058, .1), O, [[-1, .74], [-.6, .86], [.4, .98], [1, 1.02]], seg=14); [p.tour(plus(x0, (0, y, 0)), (.085 * k, .008, .1 * k), F, [[-1, 1], [0, 1.05], [1, 1]], seg=14) for y, k in ((-.05, .8), (-.018, .91), (.018, .97), (.055, 1.04))]
    L = [(.29, .345 + .115 * sin(a), .03 - .095 * cos(a)) for a in range(0, 181, 20)]; [p.fuseau(L[i], L[i + 1], .009, .009, F, seg=6, bouts=False) for i in range(9)]
    for i, (x, z, c, r) in enumerate(((-.035, -.05, T, .042), (.03, -.045, BLANC, .036), (-.03, .02, '#ffd86b', .038), (.035, .02, T, .042), (0, .075, '#b49bff', .038), (-.04, .08, BLANC, .03))): p.fleur(plus(x0, (x, .075 + .012 * (i % 2), z)), r, c, OR, (x * 3, 1, z * 2)); p.lame(plus(x0, (x, .06, z)), (x * 8, .5, z * 6), .055, .018, FEUILLE, (0, 1, 0), .008, seg=5)
    p.lame(plus(x0, (.092, 0, 0)), (0, .4, 1), .07, .024, T, (1, 0, 0), .01); p.lame(plus(x0, (.092, 0, 0)), (0, .4, -1), .07, .024, T, (1, 0, 0), .01); p.boule(plus(x0, (.095, 0, 0)), .014, TS, seg=7, lat=5); p.bras = None

# ================================================================ l'été
@piece('ete', 'chapeau-soleil', 'chapeau', 'Capeline de plage', 600, '#f4f1ee', couvre=1.1)
def _(p):
    p.tour((0, 1.125, -.02), (.6, .045, .57), T, [[-1, .98], [-.8, 1.0], [-.3, .84], [.2, .62], [.5, .56]], [-6, 0, 0], seg=28); [p.tour((0, y, -.02), (r, .005, r * .95), TS, [[-1, 1], [1, 1]], [-6, 0, 0], seg=28) for y, r in ((1.124, .5), (1.14, .42))]; p.tour((0, 1.235, -.03), (.33, .125, .318), T, DOME, [-5, 0, 0], seg=20); p.tour((0, 1.172, -.026), (.342, .034, .33), '#ff8fb8', ANNEAU, [-5, 0, 0], seg=20)
    p.fleur((.23, 1.19, .245), .085, '#ff6f61', OR, (.65, .15, .8)); p.fleur((.3, 1.165, .15), .052, '#ffd86b', '#ff8a3a', (.9, .15, .5)); [p.lame((.2, 1.17, .26), d, .1, .034, FEUILLE, (.6, 0, .8), .012) for d in ((-1, .25, .5), (-.8, -.35, .4))]; [p.lame((0, 1.15, -.36), (s * .35, -1, -.45), .22, .036, '#ff8fb8', (0, .3, -1), .012, profil=[[-1, .5], [.8, 1], [1, .7]]) for s in (1, -1)]
@piece('ete', 'masque-tuba', 'chapeau', 'Masque et tuba', 500, '#3fbf9f')
def _(p):
    p.tour((0, 1.135, -.03), (.325, .017, .315), ENCRE, [[-1, 1.0], [0, 1.012], [1, .99]], [-14, 0, 0], seg=22); [(p.boule((s * .078, 1.215, .258), (.092, .075, .04), T, [-32, s * 12, 0], seg=14), p.boule((s * .08, 1.224, .279), (.07, .055, .034), '#8fdcff', [-32, s * 12, 0], seg=12), p.boule((s * .08 - .025, 1.25, .294), (.02, .012, .012), BLANC, [-32, 0, 25], seg=6, lat=4)) for s in (1, -1)]; p.boule((0, 1.175, .295), (.034, .034, .03), T, [-20, 0, 0], seg=9)
    L = [(-.33, .93, .16), (-.355, 1.0, .1), (-.36, 1.15, .03), (-.36, 1.4, -.03), (-.345, 1.5, -.06)]; [p.fuseau(L[i], L[i + 1], .022, .022, T if i < 3 else ORANGE, seg=9) for i in range(4)]; p.fuseau((-.33, .93, .16), (-.27, .885, .22), .02, .024, ENCRE, seg=8); p.boite((-.342, 1.13, .03), (.014, .026, .03), ENCRE)
@piece('ete', 'chemise-fleurie', 'haut', 'Chemise à fleurs', 900, '#4f8fe8')
def _(p):
    buste(p, T, 1.13, .505, .2); p.boule((0, .52, .135), (.062, .19, .07), CREME, seg=12, lat=8); bras(p, T, 1.38, True, False); ourlet_manche(p, TS, .075, .575); avantbras_nu(p); p.bandeau(.318, .2, .02, TS, .178, 18); [p.boite((s * .062, .5, .178), (.007, .17, .006), TS, [0, s * 20, 0]) for s in (1, -1)]
    [p.lame((s * .05, .725, .112), (s * .42, -1, .3), .13, .044, TV, (s * .3, .1, 1), .014, profil=[[-1, .6], [-.1, 1], [1, .1]]) for s in (1, -1)]; p.tour((0, .728, -.014), (.118, .026, .112), TV, [[-1, 1.05], [1, .95]], seg=16)
    B = Boule((0, .5, 0), (.213, 9, .188), 'corps')
    for a, y, r, c in ((42, .6, .036, BLANC), (62, .45, .042, '#ffd86b'), (-40, .48, .042, BLANC), (-60, .6, .034, '#ff8fb8'), (38, .37, .032, '#ff8fb8'), (-42, .37, .034, '#ffd86b'), (150, .58, .042, BLANC), (-160, .47, .046, '#ff8fb8'), (165, .38, .036, '#ffd86b'), (-140, .62, .034, '#ffd86b'), (128, .46, .036, '#ff8fb8')): p.fleur(autour(a, .205 * (1 if y < .62 else .97), y, .182 * (1 if y < .62 else .97)), r, c, OR if c != '#ffd86b' else ORANGE, (sin(a), 0, cos(a)))
    p.bras = True; [p.fleur((s * .277, .62, z), .026, BLANC, OR, (s, .3, z * 4)) for s in (1, -1) for z in (0,)]; p.bras = None
@piece('ete', 'short-plage', 'bas', 'Short de plage', 500, '#3fa37a')
def _(p):
    bassin(p, T, 1.05); p.bandeau(.372, .188, .036, BLANC, .168, 16); [(p.fuseau((s * .01, .37, .174), (s * .034, .3, .186), .006, .006, BLANC, seg=6), p.boule((s * .034, .296, .187), .009, OR, seg=6, lat=4)) for s in (1, -1)]; jambes(p, T, .02, -.13, .094, .098); rebord(p, BLANC, -.128, .1, .02); p.jambe = True
    L = [(sin(a) * .1, -.075 + .014 * (1 if (a // 24) % 2 else -1), cos(a) * .1) for a in range(0, 361, 24)]; [p.fuseau(L[i], L[i + 1], .008, .008, TC, seg=5, bouts=False) for i in range(15)]; p.jambe = False; p.boite((.08, .325, -.155), (.036, .032, .007), TS, [0, -25, 0])
@piece('ete', 'tongs', 'chaussures', 'Tongs', 300, '#4f8fe8')
def _(p):
    p.jambe = True; p.boule((0, -.313, .032), (.054, .028, .09), PEAU, seg=11); [p.boule((x, -.321, z), (r, .012, .015), PEAU, seg=7, lat=4) for x, z, r in ((-.034, .117, .016), (-.01, .122, .011), (.01, .119, .01), (.026, .112, .01), (.039, .102, .009))]
    p.tour((0, -.336, .034), (.068, .011, .118), T, SEMELLE, seg=16); p.tour((0, -.345, .034), (.069, .004, .119), BLANC, SEMELLE, seg=16); q = (-.022, -.305, .098); [p.fuseau(q, (x, -.29, .055), .009, .011, TV, seg=7) for x in (-.04, .03)]; [p.fuseau((x, -.29, .055), (y, -.322, -.0), .011, .009, TV, seg=7) for x, y in ((-.04, -.058), (.03, .058))]; p.fleur(plus(q, (0, .008, -.008)), .024, '#ffd86b', ORANGE, (0, 1, .4)); p.jambe = False
@piece('ete', 'bouee-canard', 'accessoire', 'Bouée canard', 900, '#ffd23f')
def _(p):
    p.bras = False; n = 16; r = .245
    for i in range(n): a = i * 360 / n; p.fuseau(autour(a - 2, r, .37, r * .93), autour(a + 360 / n + 2, r, .37, r * .93), .068, .068, T if i % 4 else TC, seg=11, bouts=False)
    p.fuseau((0, .41, .27), (0, .53, .315), .05, .045, T, seg=11); p.boule((0, .575, .325), (.072, .068, .072), T, seg=13, lat=9); p.tour((0, .562, .405), (.036, .014, .036), ORANGE, [[-1, .7], [-.3, 1], [.4, .96], [1, .55]], seg=10); p.boule((0, .552, .4), (.028, .01, .03), '#e06a20', seg=9, lat=5)
    [(p.boule((s * .04, .597, .378), (.013, .016, .01), ENCRE, seg=8, lat=5), p.boule((s * .037, .603, .387), .005, BLANC, seg=5, lat=3)) for s in (1, -1)]; [p.lame((s * .02 * k, .64, .32), (s * .3 * k, 1, -.3), .05, .014, ORANGE, ep=.012, seg=5) for s in (1, -1) for k in (0, 1)]
    [p.lame((s * .29, .4, .06), (s * .25, .35, -1), .15, .055, TC, (s, .2, 0), .024) for s in (1, -1)]; p.lame((0, .41, -.27), (0, .8, -1), .1, .05, TC, (0, 1, .6), .026); p.bras = None

# ================================================================ la Nuit des Lanternes (l'automne)
@piece('lanternes', 'chapeau-sorciere', 'chapeau', 'Chapeau de sorcière', 900, '#4a3550', couvre=1.12)
def _(p):
    p.tour((0, 1.135, -.02), (.54, .03, .51), T, [[-1, .64], [-.6, .87], [-.4, .99], [0, 1], [.2, .95], [.4, .62]], [-6, 0, 0], seg=26); P = [(0, 1.13, -.025), (0, 1.26, -.04), (-.01, 1.39, -.055), (-.05, 1.51, -.07), (-.13, 1.58, -.085), (-.22, 1.57, -.09), (-.27, 1.52, -.09)]; R = (.33, .265, .195, .135, .09, .055, .015)
    [p.fuseau(P[i], P[i + 1], R[i], R[i + 1], T, seg=16 if i < 3 else 10, bouts=i > 2) for i in range(6)]; [p.boule(P[i], (R[i] * 1.04, .018, R[i] * 1.04), TS, [-8, 0, 0], seg=16, lat=5) for i in (2, 3)]; p.tour((0, 1.19, -.028), (.32, .038, .315), ORANGE, [[-1, 1.03], [1, .94]], [-5, 0, 0], seg=18)
    p.boite((0, 1.19, .295), (.05, .04, .012), OR, [-15, 0, 0]); p.boite((0, 1.19, .302), (.032, .024, .012), T, [-15, 0, 0]); p.fuseau((-.27, 1.52, -.09), (-.27, 1.45, -.09), .003, .003, GRIS, seg=5); p.etoile((-.27, 1.42, -.09), .034, OR, .01)
    q = (.2, 1.17, .26); p.boule(q, (.05, .042, .045), ORANGE, seg=10); [p.boule(plus(q, (.026 * s, 0, .006)), (.026, .04, .044), '#ff7a2a', seg=9, lat=6) for s in (1, -1)]; p.fuseau(plus(q, (0, .035, 0)), plus(q, (.012, .07, 0)), .01, .007, FEUILLE, seg=6)
@piece('lanternes', 'tete-citrouille', 'chapeau', 'Chapeau citrouille', 800, '#4a3550', couvre=1.08)
def _(p):
    O, O2 = '#ff8a3a', '#f0762a'; c = (0, 1.2, -.03); p.boule(c, (.3, .185, .29), O2, seg=16, lat=10)
    for i in range(12): a = i * 30; p.boule((sin(a) * .2, 1.205, cos(a) * .195 - .03), (.108, .165, .165), O if i % 2 else O2, [0, a, 0], seg=10, lat=8)
    [p.lame((s * .1, 1.195, .33), (0, 1, -.2), .095, .05, '#ffe27a', (s * .25, .1, 1), .022, profil=[[-1, 1], [1, 0]], seg=6) for s in (1, -1)]; [p.boite((x, 1.15 + abs(x) * .18, .325 - abs(x) * .22), (.022, .018, .022), '#ffe27a', [0, x * 200, x * 220]) for x in (-.11, -.075, -.038, 0, .038, .075, .11)]
    L = [(0, 1.34, -.03), (.01, 1.42, -.04), (.05, 1.47, -.05)]; [p.fuseau(L[i], L[i + 1], .034 - .008 * i, .026 - .006 * i, FEUILLE, seg=8) for i in range(2)]; p.lame((.02, 1.37, -.02), (1, .1, .4), .13, .052, FEUILLE, (0, 1, 0), .014); p.lame((-.01, 1.37, -.03), (-1, .15, .1), .1, .04, FEUILLE, (0, 1, 0), .012)
    p.tour((0, 1.09, -.02), (.335, .024, .325), T, ANNEAU, [-3, 0, 0], seg=20)
@piece('lanternes', 'cape-nuit', 'haut', 'Cape de la nuit', 1700, '#b49bff')
def _(p):
    buste(p, NUIT, 1.09); manches(p, NUIT, 1.22, T); p.boule((0, .56, .13), (.07, .14, .05), T, seg=12, lat=8); [p.bouton(0, y, z, OR, .01) for y, z in ((.63, .17), (.57, .184), (.51, .184), (.45, .172))]; p.bandeau(.35, .19, .034, TS, .168, 18); p.boite((0, .35, .172), (.024, .019, .006), OR)
    p.bras = False; [p.lame((s * x, .705, -.125), (s * x * 1.5, -1, -.27), .57, .09, c, (s * .2, .25, -1), .022, profil=[[-1, .55], [-.7, .8], [0, .98], [.86, 1.05], [.94, .7], [1, 0]], seg=8) for x, c in ((0, NUIT), (.075, NUIT), (.145, NUIT), (.19, NUIT)) for s in ((1, -1) if x else (1,))]
    [p.lame((s * .185, .7, -.07), (s * .32, -1, -.32), .5, .045, T, (s, 0, .3), .016, profil=[[-1, .5], [0, 1], [.9, .9], [1, 0]], seg=6) for s in (1, -1)]; [p.etoile((x, y, z), r, OR, .008) for x, y, z, r in ((-.09, .5, -.215, .035), (.08, .4, -.245, .042), (-.05, .3, -.265, .03), (.1, .57, -.19, .024))]
    [p.lame((s * .1, .71, -.03), (s * .75, 1, -.15), .15, .062, T if k else NUIT, (-s * .4, -.1, 1) if k else (-s * .4, -.1, 1), .012 if k else .02, profil=[[-1, 1], [-.2, .9], [.5, .55], [1, 0]]) for s in (1, -1) for k in (0,)]; [p.lame((s * .097, .715, -.012), (s * .72, 1, -.15), .115, .044, T, (-s * .4, -.1, 1), .012, profil=[[-1, 1], [-.2, .9], [.5, .55], [1, 0]]) for s in (1, -1)]
    p.boule((0, .7, .125), (.026, .03, .014), ORANGE, seg=10, lum=.4); [p.fuseau((s * .025, .7, .128), (s * .12, .712, .06), .008, .008, OR, seg=6) for s in (1, -1)]; p.bras = None
@piece('lanternes', 'bottines-nuit', 'chaussures', 'Bottines pointues', 600, '#8a6de0')
def _(p):
    p.jambe = True; p.tour((0, -.225, -.002), (.083, .085, .085), T, [[-1, 1], [-.3, .92], [.6, .98], [1, 1.05]]); [p.lame((.085 * sin(a), -.155, .087 * cos(a)), (sin(a) * .7, 1, cos(a) * .7), .05, .025, TV, (sin(a), 0, cos(a)), .009, seg=5, profil=[[-1, 1], [1, 0]]) for a in range(0, 360, 45)]
    p.boule((0, -.3, .03), (.073, .044, .108), T, seg=12); p.fuseau((0, -.312, .1), (0, -.3, .165), .046, .024, T, seg=9); p.fuseau((0, -.3, .165), (0, -.262, .185), .024, .011, T, seg=8); p.boule((0, -.252, .185), .017, OR, seg=8, lat=6); semelle(p, NUIT, -.338, .013, (.075, .118)); p.boite((0, -.338, -.055), (.05, .014, .03), NUIT)
    p.tour((0, -.262, 0), (.083, .012, .085), ORANGE, [[-1, 1], [1, 1]]); p.boite((0, -.262, .087), (.017, .017, .006), OR); p.jambe = False
@piece('lanternes', 'lanterne-papier', 'accessoire', 'Lanterne de papier', 800, '#ffd23f')
def _(p):
    p.bras = True; h = (.235, .405, .03); e = (.255, .42, .24); p.fuseau((.22, .4, -.05), e, .009, .008, CUIR, seg=6); p.fuseau(e, plus(e, (0, -.055, 0)), .003, .003, ENCRE, seg=5); c = plus(e, (0, -.135, 0))
    p.tour(c, (.072, .072, .072), T, [[-1, .5], [-.8, .75], [-.4, .96], [0, 1], [.4, .96], [.8, .75], [1, .5]], seg=14, lum=.75); [p.tour(plus(c, (0, y, 0)), (r, .004, r), TS, [[-1, 1], [1, 1]], seg=14) for y, r in ((-.045, .066), (-.018, .073), (.018, .073), (.045, .066))]; [p.tour(plus(c, (0, s * .074, 0)), (.04, .009, .04), MARRON, [[-1, 1], [1, 1]], seg=12) for s in (1, -1)]
    p.fuseau(plus(c, (0, -.08, 0)), plus(c, (0, -.14, 0)), .012, .016, ROUGE, seg=7); p.boule(plus(c, (0, -.085, 0)), .014, OR, seg=7, lat=5); p.lame(plus(c, (0, -.03, .073)), (0, 1, 0), .06, .02, BLANC, ep=.006, profil=[[-1, .4], [-.3, 1], [1, 0]], seg=6); p.bras = None
