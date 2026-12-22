"""La garde-robe de départ (visages, coiffures, tenues… d'avant décembre 2026) refaite au niveau de détail des six modèles
(demande de steve, 2026-12-22 : « ce niveau de détails, mais en adaptable : changer vêtements, cheveux, accessoires »).
Les mêmes identifiants qu'avant : les parties et les habitants qui portent une pièce gardent la leur, en plus belle.
Lu par tools/personnages3d.py (les morceaux communs y sont) : python3 tools/personnages3d.py"""
import math
from detail3d import Boule, norme, plus, orienter
from personnages3d import (T, TS, TC, TV, PEAU, CHEV, ENCRE, BLANC, CREME, CUIR, OR, GRIS, TETE, CRANE, LAME, OEUF, CARRE, GALET, TUBE, SEMELLE, piece, autour, figure,
                           oeil, calotte, buste, bassin, bras, manches, avantbras_nu, ourlet_manche, capuche, jambes, rebord, ceinture, semelle)

ACIER, MARRON = '#c4ccd8', '#3a2c24'
sin = lambda a: math.sin(math.radians(a))
cos = lambda a: math.cos(math.radians(a))
ANNEAU = [[-1, .97], [-.5, 1.02], [.5, 1.02], [1, .97]]

# ================================================================ les visages
ROND = [[-1, 0], [-.965, .27], [-.88, .5], [-.7, .74], [-.42, .92], [-.08, 1], [.3, .97], [.62, .8], [.86, .52], [.97, .24], [1, 0]]
JOUFFLU = [[-1, 0], [-.97, .34], [-.88, .6], [-.7, .84], [-.42, .97], [-.08, 1], [.3, .95], [.62, .78], [.86, .5], [.97, .23], [1, 0]]
POINTU = [[-1.0, 0], [-.985, .13], [-.92, .3], [-.76, .56], [-.45, .86], [-.08, 1], [.3, .97], [.62, .8], [.86, .52], [.97, .24], [1, 0]]
@piece('rond', 'visage', 'Rond')
def _(p): figure(p, ROND, 1, .042, .02, (7, .0095, .052)); p.disque(TETE, 0, -.19, (.014, .01), '#e8a08a', .003, False, seg=7)
@piece('ovale', 'visage', 'Ovale')
def _(p): figure(p, OEUF, .95, .04, .012, (12, .009, .056)); p.boule((0, .925, .285), (.014, .02, .014), PEAU, seg=8, lat=5)
@piece('large', 'visage', 'Large')
def _(p): figure(p, JOUFFLU, 1.05, .058, .024, (4, .013, .058)); p.boule((0, .925, .286), (.026, .018, .014), PEAU, seg=8, lat=5)
@piece('visage-carre', 'visage', 'Carré')
def _(p): figure(p, CARRE, 1.03, .05, .004, (-6, .016, .066)); p.boule((0, .77, .185), (.05, .028, .04), PEAU, seg=9, lat=5); p.boule((0, .925, .286), (.02, .024, .016), PEAU, seg=8, lat=5)
@piece('menton', 'visage', 'Menton pointu')
def _(p): figure(p, POINTU, .99, .034, .016, (14, .008, .055)); p.disque(TETE, 0, -.18, (.011, .009), '#e8a08a', .003, False, seg=7)

# ================================================================ les yeux
def pose(p, u, v, r, c, k=1, dx=0, dy=0, rot=0, **o): p.disque(TETE, u, v, r, c, .001 + .0035 * k, dx=dx, dy=dy, tourne=rot, **o)
def trait(p, L, r, c, h=.005):
    """un trait courbe sur la figure, et son reflet ; L : des (u, v)"""
    Q = [plus(*TETE.point(u, v), h) for u, v in L]; n = len(Q) - 1
    for i in range(n): p.fuseau(Q[i], Q[i + 1], r, r, c, True, seg=5, bouts=i in (0, n - 1))
@piece('ronds', 'yeux', 'Ronds')
def _(p):
    pose(p, .365, -.05, (.05, .067), T, 1); pose(p, .365, -.05, (.036, .026), TC, 2, dy=-.03, seg=10); pose(p, .365, -.05, (.034, .034), T, 3, dy=-.006, seg=10)
    pose(p, .365, -.05, (.0155, .0185), BLANC, 4, dx=.012, dy=.026, seg=8); pose(p, .365, -.05, (.0075, .008), BLANC, 4, dx=-.016, dy=-.026, seg=6); trait(p, [(.2, .13), (.29, .205), (.4, .21), (.52, .135)], .0055, ENCRE)
@piece('grands', 'yeux', 'Grands yeux')
def _(p): oeil(p, .072, 1.22)
@piece('petits', 'yeux', 'Petits')
def _(p): pose(p, .35, -.03, (.031, .04), T, 1, seg=10); pose(p, .35, -.03, (.0105, .012), BLANC, 2, dx=.008, dy=.014, seg=7); trait(p, [(.24, .1), (.35, .15), (.46, .1)], .0045, ENCRE)
@piece('fins', 'yeux', 'Fins (souriants)')
def _(p): trait(p, [(.2, -.1), (.27, .0), (.37, .045), (.47, .0), (.54, -.1)], .0095, T); trait(p, [(.54, -.08), (.6, -.03)], .005, T); trait(p, [(.52, -.02), (.59, .05)], .005, T)
@piece('endormis', 'yeux', 'Endormis')
def _(p): trait(p, [(.2, .0), (.28, -.08), (.37, -.105), (.46, -.08), (.54, .0)], .0085, T); [trait(p, [(u, v), (u * 1.08, v - .075)], .0045, T) for u, v in ((.3, -.09), (.39, -.1), (.48, -.07))]
@piece('sourcils', 'yeux', 'Ronds et sourcils')
def _(p):
    pose(p, .365, -.06, (.047, .062), T, 1); pose(p, .365, -.06, (.033, .023), TC, 2, dy=-.028, seg=10); pose(p, .365, -.06, (.031, .031), T, 3, dy=-.006, seg=10); pose(p, .365, -.06, (.0145, .017), BLANC, 4, dx=.011, dy=.024, seg=8)
    q, n = TETE.point(.38, .33); p.boule(plus(q, n, .009), (.064, .019, .014), CHEV, orienter(n, 5), True, seg=10, lat=5)

# ================================================================ le nez, les joues
@piece('nez-petit', 'nez', 'Petit')
def _(p): p.boule((0, .92, .284), (.022, .017, .017), T, seg=9, lat=6); p.boule((.013, .914, .28), (.012, .011, .013), T, mir=True, seg=7, lat=4)
@piece('nez-rond', 'nez', 'Rond')
def _(p): p.boule((0, .917, .292), (.036, .031, .03), T, seg=12, lat=8); p.boule((.026, .908, .28), (.018, .016, .018), T, mir=True, seg=8, lat=5); p.boule((-.01, .93, .316), (.008, .006, .004), TC, seg=6, lat=4)
@piece('nez-pointu', 'nez', 'Pointu')
def _(p): p.tour((0, .93, .285), (.024, .045, .038), T, [[-1, .25], [-.8, .8], [-.5, 1], [0, .62], [.6, .32], [1, .12]], [-14, 0, 0], seg=9); p.boule((.016, .904, .28), (.012, .01, .014), T, mir=True, seg=7, lat=4)
@piece('nez-trompette', 'nez', 'En trompette')
def _(p): p.fuseau((0, .955, .275), (0, .925, .312), .014, .022, T, seg=9); p.boule((0, .928, .312), (.022, .02, .014), T, seg=9, lat=6); p.boule((.014, .912, .29), (.012, .01, .014), T, mir=True, seg=7, lat=4)
@piece('roses', 'joues', 'Rougeurs')
def _(p): pose(p, .6, -.3, (.04, .026), T, 0, seg=12); pose(p, .6, -.3, (.013, .008), TC, 1, dx=.008, dy=.009, seg=8)
@piece('grandes', 'joues', 'Grosses rougeurs')
def _(p): pose(p, .62, -.31, (.058, .038), T, 0, seg=14); pose(p, .62, -.31, (.017, .01), TC, 1, dx=.013, dy=.015, seg=8); [trait(p, [(u, -.27), (u - .035, -.37)], .0032, TS, .009) for u in (.55, .62)]
@piece('rousseur', 'joues', 'Taches de rousseur')
def _(p): [pose(p, u, v, (r, r * .85), T, 0, seg=7) for u, v, r in ((.42, -.23, .008), (.5, -.29, .0095), (.58, -.22, .008), (.64, -.3, .009), (.53, -.36, .007), (.7, -.23, .007), (.44, -.33, .0065))]; pose(p, .04, -.1, (.006, .005), T, 0, seg=6)
@piece('traits', 'joues', 'Petits traits')
def _(p): [trait(p, [(u, -.23), (u - .03, -.36)], .0052, T) for u in (.52, .6, .68)]

# ================================================================ les coiffures
def franges(p, L, ep=.036): [p.meche(a, e, b, f, w, c, ep) for a, e, b, f, w, c in L]
def tirees(p, L, w=.07, ep=.026, c=(T, TV), sort=.012):
    """des cheveux tirés : chaque mèche suit la tête en trois morceaux, de (angle, élévation) à (angle, élévation) en passant par le côté"""
    for i, (a, e, b, f) in enumerate(L):
        q, r = CRANE.vers(a, e)[1], CRANE.vers(b, f)[1]; P = [norme([q[j] * (1 - t) + r[j] * t for j in range(3)]) for t in (0, .36, .72, 1.05)]; P = [plus(plus((0, 0, 0), CRANE.c), [n[j] * (CRANE.r[j] + sort) for j in range(3)]) for n in P]
        for k in range(3): d = plus(P[k + 1], P[k], -1); p.lame(plus(P[k], d, -.12), d, math.dist(P[k], P[k + 1]) * 1.3, w * (1, .9, .7)[k], c[i % len(c)], plus(P[k], CRANE.c, -1), ep, profil=[[-1, .55], [-.5, .95], [.3, 1], [1, .5]], seg=6)
def nuque(p, bas, w=.078, de=74, pas=26, haut=22, c=(T, TS), ep=.045, sort=.01):
    """les mèches des côtés et de derrière, qui descendent jusqu'à l'élévation « bas »"""
    for i, a in enumerate(range(de, 181, pas)): p.meche(a, haut, a + 4, bas - 3 * (i % 2), w, c[i % len(c)], ep, a < 176, sort=sort)
def rideau(p, y, r, z=-.1, haut=1.13, n=9, w=.062, c=(T, TS, T, TV), de=62, evase=1.0, ep=.036):
    """des cheveux qui tombent : un drap arrondi derrière, et des mèches jusqu'à la hauteur y"""
    h = (haut - y - .03) / 2; p.tour((0, y + .03 + h, z), (r, h, r * .74), TS, [[-1, .9 * evase], [-.8, .99 * evase], [0, 1], [.6, .98], [.85, .82], [1, .6]], seg=18)
    for i in range(n):
        a = de + (180 - de) * i / (n - 1); q = autour(a, r * .8, haut + .02 + .05 * (i % 3 == 1) - .035 * (i % 4 == 2), r * .74 * .8); b = autour(a, r * 1.0 * evase, y, r * .76 * evase)
        q = (q[0], q[1], q[2] + z); b = (b[0], b[1] - .018 * (i % 2), b[2] + z); p.lame(q, plus(b, q, -1), math.dist(b, q), w, c[i % len(c)], (q[0], 0, q[2] - z), ep, a < 178, profil=[[-1, .5], [-.8, .82], [-.2, 1], [.4, .95], [.8, .6], [1, 0]])
DEVANT = ((2, 72, -16, 17, .06, TV), (14, 72, 7, 14, .058, T), (26, 66, 28, 15, .058, TV), (-22, 66, -36, 14, .058, T), (42, 58, 48, 11, .055, T), (-46, 58, -56, 9, .055, TV))
@piece('courts', 'cheveux', 'Courts')
def _(p): calotte(p); franges(p, DEVANT); nuque(p, -20); p.meche(66, 30, 72, -14, .045, T, mir=True)
@piece('petard', 'cheveux', 'En pétard')
def _(p):
    calotte(p); K = Boule((0, 1.0, -.045), (.27, .23, .25), 'tete'); franges(p, ((10, 66, -6, 20, .055, TV), (28, 62, 22, 17, .055, T), (-16, 62, -30, 17, .055, T), (46, 52, 50, 13, .05, TV), (-40, 54, -52, 13, .05, T))); nuque(p, -18, .06)
    for k, (e, n, l, w, d0) in enumerate(((86, 1, .3, .1, 0), (64, 6, .3, .1, 0), (42, 9, .27, .095, 20), (20, 9, .23, .085, 0))):
        for i in range(n):
            a = d0 + 360 * i / n + k * 7; a = (a + 180) % 360 - 180
            if e < 50 and abs(a) < 48: continue
            q, m = K.vers(a, e); d = plus(m, (0, .62, -.1)); p.lame(q, d, l + .03 * ((i * 7 + k) % 3), w, (T, TV, T, TS)[(i + k) % 4], m if e < 80 else (0, 0, 1), .07, profil=[[-1, 1], [-.3, .92], [.3, .6], [.75, .25], [1, 0]])
@piece('milongs', 'cheveux', 'Mi-longs')
def _(p): calotte(p); rideau(p, .77, .33); franges(p, DEVANT[:4]); franges(p, ((40, 62, 62, -10, .062, T), (-40, 62, -62, -10, .062, TV), (50, 40, 72, -34, .06, T), (-50, 40, -72, -34, .06, T)), .044)
@piece('boucles', 'cheveux', 'Bouclés')
def _(p):
    calotte(p, TS); H = Boule((0, 1.05, -.05), (.32, .27, .3), 'tete')
    for i in range(54):
        e = 88 - i * 2.1; a = i * 137.5; q, _n = H.vers(a, e)
        if q[2] > .13 and q[1] < 1.12: continue
        p.boule(q, .058 + .012 * (i % 3), (T, TV, T, TS)[i % 4], [i * 40, i * 25, 0], seg=8, lat=5)
    [p.boule(CRANE.vers(a, e)[0], .05, c, seg=8, lat=5) for a, e, c in ((-8, 30, TV), (14, 28, T), (34, 24, TV), (-30, 25, T), (-50, 18, TV), (54, 15, T), (70, -4, T), (-70, -4, TV))]
@piece('chignon', 'cheveux', 'Chignon')
def _(p):
    calotte(p); franges(p, ((4, 70, -20, 20, .06, TV), (16, 70, 32, 18, .06, T), (-20, 62, -48, 12, .055, T), (34, 60, 56, 10, .055, TV))); p.meche(68, 26, 74, -26, .034, T, mir=True); tirees(p, [(a, -14, 180 + (a - 180) * .3, 60) for a in range(84, 277, 24)], .085)
    p.boule((0, 1.29, -.2), .118, TS, seg=14, lat=9); B = Boule((0, 1.29, -.2), (.112, .112, .112), 'tete'); [p.meche(a, -40, a + 95, 62, .05, (T, TV)[i % 2], .026, E=B, sort=.004) for i, a in enumerate(range(0, 360, 45))]; p.rouleau((0, 1.205, -.165), .085, .03, '#e8789a', [-32, 0, 0]); p.fuseau((-.17, 1.36, -.2), (.17, 1.24, -.2), .008, .008, CUIR, seg=6); p.boule((-.175, 1.362, -.2), .018, OR, seg=8, lat=5)
@piece('longs', 'cheveux', 'Longs')
def _(p): calotte(p); rideau(p, .43, .325, -.115, n=11, w=.066, evase=1.04, de=70); franges(p, DEVANT[:4]); franges(p, ((40, 62, 60, -12, .062, T), (-40, 62, -60, -12, .062, TV)), .044); [p.lame((s * .3, 1.05, .1), (s * .02, -1, .05), .42, .05, c, (s, 0, .5), .034) for s, c in ((1, T), (-1, TV))]
@piece('couettes', 'cheveux', 'Couettes')
def _(p):
    calotte(p); franges(p, DEVANT); tirees(p, [(s * (180 - x), -16, s * 84, 24 - x * .3) for s in (1, -1) for x in (6, 28, 50)], .08, c=(TV, T, TV)); p.lame((0, 1.31, -.05), (0, -.55, -1), .3, .008, PEAU, (0, 1, -.5), .006)
    for s in (1, -1):
        p.rouleau((s * .325, 1.075, -.07), .048, .036, '#e8789a', [0, 0, s * 72]); p.boule((s * .33, 1.1, -.03), .022, '#ffc4d6', seg=8, lat=5); P = [(s * .335, 1.075, -.07), (s * .43, 1.03, -.08), (s * .455, .9, -.075), (s * .43, .76, -.05), (s * .41, .66, -.03)]; R = (.05, .08, .085, .06, .018)
        [p.fuseau(P[i], P[i + 1], R[i], R[i + 1], T, seg=12) for i in range(4)]; [p.lame((s * x, y, z), (s * d, -1, dz), l, w, c, (s * n, 0, m), .03) for x, y, z, d, dz, l, w, c, n, m in ((.5, 1.02, -.02, -.12, .06, .36, .045, TV, 1, .8), (.47, 1.03, -.13, -.1, .16, .38, .045, TS, .6, -1), (.4, 1.0, .0, .0, .0, .3, .04, TS, -.4, 1), (.53, .98, -.08, -.22, .06, .34, .04, T, 1, 0))]
@piece('carre', 'cheveux', 'Carré')
def _(p): calotte(p); rideau(p, .82, .336, -.085, n=8, w=.075, evase=1.05); franges(p, ((4, 74, -34, 14, .065, TV), (12, 74, 30, 16, .065, T), (-18, 70, -56, 4, .065, T), (30, 66, 56, 6, .065, TV))); franges(p, ((52, 40, 66, -36, .066, T), (-52, 40, -66, -36, .066, T)), .046)
@piece('queue', 'cheveux', 'Queue de cheval')
def _(p):
    calotte(p); franges(p, DEVANT[:4]); p.meche(66, 32, 72, -24, .042, TV, mir=True); tirees(p, [(a, -16 if 90 < a < 270 else 30, 180, 22) for a in (92, 116, 140, 164, 196, 220, 244, 268)], .08); tirees(p, [(a, 62, 180, 34) for a in (60, 100, 260, 300)], .09); p.rouleau((0, 1.1, -.355), .058, .045, OR, [-68, 0, 0])
    P = [(0, 1.11, -.36), (0, 1.09, -.45), (0, .95, -.49), (0, .77, -.47), (0, .6, -.42)]; R = (.052, .08, .088, .068, .02); [p.fuseau(P[i], P[i + 1], R[i], R[i + 1], T, seg=12) for i in range(4)]; [p.lame((x, 1.1 - abs(x), -.5 + abs(x) * .7), (x * d, -1, .12), l, .05, c, (x * 12, 0, -1), .034) for x, d, l, c in ((0, 0, .5, TV), (.06, 1.6, .42, TS), (-.06, 1.6, .42, T), (.09, 1, .36, TV), (-.09, 1, .36, TS))]
@piece('rase', 'cheveux', 'Rasé')
def _(p): p.boule((0, 1.035, -.035), (.306, .258, .297), T, seg=20, lat=12); [p.boite(plus(*CRANE.vers(s * 74, e), -.028), (.004, .007, .03), TV, [0, s * 74 - s * 90, 0]) for s in (1, -1) for e in (14, 20)]
@piece('brosse', 'cheveux', 'Brosse')
def _(p):
    p.boule((0, 1.035, -.035), (.307, .26, .298), TS, seg=18, lat=11); p.tour((0, 1.225, -.03), (.225, .06, .235), T, [[-1, 1], [0, 1.03], [1, .96]], [-4, 0, 0], seg=16)
    for i in range(44): r = .215 * math.sqrt((i + .5) / 44); a = i * 137.5; x, z = r * sin(a), r * cos(a) - .03; p.lame((x, 1.25, z), (x * .5, 1, z * .4 + .12), .085 + .012 * (i % 3), .028, (T, TV, T, TS)[i % 4], (sin(a), 0, cos(a)), .024, profil=[[-1, .9], [.4, .8], [1, .1]], seg=5)
@piece('raie', 'cheveux', 'Raie sur le côté')
def _(p):
    calotte(p); franges(p, ((40, 74, -4, 24, .078, TV), (46, 66, 20, 18, .07, T), (36, 82, -30, 28, .08, T), (30, 88, -52, 24, .08, TV), (-30, 80, -74, 14, .08, T), (54, 62, 66, 12, .06, T), (150, 84, 130, 30, .09, T), (-120, 84, -115, 28, .09, TV), (180, 82, 178, 28, .09, T)), .046); nuque(p, -20); p.meche(66, 28, 72, -14, .042, T, mir=True); p.meche(38, 78, 34, 34, .008, PEAU, .008, sort=.04)
@piece('undercut', 'cheveux', 'Undercut')
def _(p): p.boule((0, 1.03, -.035), (.303, .256, .294), TS, seg=18, lat=11); p.boule((0, 1.17, -.03), (.25, .14, .27), T, seg=16, lat=9); franges(p, ((-50, 74, 34, 26, .085, TV), (-30, 82, 56, 24, .085, T), (-66, 66, 6, 24, .08, T), (-80, 58, -22, 28, .07, TV), (180, 84, 100, 40, .1, T), (-150, 80, 140, 44, .1, TV), (-120, 70, 175, 40, .1, T)), .056); p.lame((.12, 1.24, .2), (.65, -.62, .3), .22, .06, TV, (.2, .4, 1), .04)
@piece('banane', 'cheveux', 'Banane')
def _(p):
    calotte(p, y=1.045); p.meche(70, 30, 74, -28, .046, T, mir=True); tirees(p, [(s * a, e, s * 150, e + 6) for s in (1, -1) for a, e in ((48, 34), (62, 18), (74, 2))], .085); nuque(p, -20, de=110)
    p.boule((0, 1.225, .14), (.215, .1, .165), T, [-12, 0, 0], seg=14, lat=8)
    for i, x in enumerate((-.2, -.135, -.068, 0, .068, .135, .2)):
        h = 1 - (x / .3) ** 2; P = [(x * .92, 1.185, .235), (x * 1.04, 1.235 + .03 * h, .29 + .05 * h), (x * 1.06, 1.27 + .09 * h, .24 + .05 * h), (x, 1.27 + .085 * h, .09), (x * .7, 1.27, -.12)]; R = (.034, .046, .052, .05, .02); [p.fuseau(P[k], P[k + 1], R[k], R[k + 1], (T, T, TV)[i % 3], seg=9) for k in range(4)]
@piece('crete', 'cheveux', 'Crête')
def _(p):
    p.boule((0, 1.03, -.035), (.303, .256, .294), TS, seg=18, lat=11)
    for i, e in enumerate((38, 54, 70, 86, 102, 118, 134, 150)):
        q, n = CRANE.vers(0 if e <= 90 else 180, e if e <= 90 else 180 - e); l = .2 + .06 * sin((e - 20) * 1.2); p.lame(plus(q, n, -.05), plus(n, (0, .35, 0)), l, .06, (T, TV)[i % 2], (1, 0, 0), .042, profil=[[-1, .9], [-.3, 1], [.4, .62], [1, 0]]); [p.lame(plus(q, n, -.05), plus(n, (s * .3, .25, 0)), l * .72, .05, T, (1, 0, 0), .03) for s in (1, -1)]
@piece('afro', 'cheveux', 'Afro')
def _(p):
    H = Boule((0, 1.16, -.07), (.36, .33, .33), 'tete'); p.boule(H.c, (.37, .34, .34), TS, seg=16, lat=10)
    for i in range(96):
        q, _n = H.vers(i * 137.5, math.degrees(math.asin(max(-1, 1 - 1.72 * (i + .5) / 96))))
        if q[2] > .1 and q[1] < 1.12: continue
        p.boule(q, .068 + .01 * (i % 3), (T, TV, T, TS)[i % 4], seg=6, lat=4)
@piece('dreadlocks', 'cheveux', 'Dreadlocks')
def _(p):
    calotte(p); franges(p, [(a, 70, a * 1.1, 26, .05, (T, TV)[i % 2]) for i, a in enumerate((-50, -30, -10, 10, 30, 50))])
    for i, a in enumerate(range(68, 293, 15)):
        L = [autour(a, .31, 1.12, .29), autour(a, .355, .98, .33), autour(a, .365, .8, .32), autour(a, .34, .6 + .05 * (i % 3), .3)]; L = [(x, y, z - .045) for x, y, z in L]; [p.fuseau(L[k], L[k + 1], .034 - .003 * k, .032 - .004 * k, (T, TS, TV)[(i + k) % 3], seg=7) for k in range(3)]
        if i % 3 == 1: q = plus(L[2], plus(L[3], L[2], -1), .45); p.rouleau(q, .034, .026, (OR, '#3fa37a', '#e5544b')[i // 3 % 3], seg=8)
@piece('samourai', 'cheveux', 'Chignon samouraï')
def _(p):
    p.boule((0, 1.03, -.035), (.306, .258, .297), TS, seg=18, lat=11); tirees(p, [(a, 30 if a < 70 or a > 290 else (2 if a < 110 or a > 250 else -14), a, 76) for a in range(0, 360, 24)], .085)
    p.rouleau((0, 1.31, -.09), .058, .05, '#e5544b'); p.boule((0, 1.375, -.1), (.082, .07, .082), T, seg=12, lat=8); [p.lame((0, 1.38, -.1), (sin(a) * .5, 1, cos(a) * .5), .13, .038, (T, TV)[i % 2], (sin(a), .2, cos(a)), .024) for i, a in enumerate(range(0, 360, 72))]; p.meche(56, 40, 66, -10, .02, T, mir=True)
@piece('meche', 'cheveux', 'Mèche sur les yeux')
def _(p): calotte(p); franges(p, ((-40, 74, 22, 0, .08, TV), (-30, 80, 40, -10, .075, T), (-50, 66, 2, 13, .075, T), (-62, 56, -22, 16, .062, TV), (-20, 84, 58, -4, .08, T)), .052); nuque(p, -28, .075); p.meche(68, 26, 74, -26, .05, T, mir=True); franges(p, ((150, 84, 110, 30, .09, T), (-150, 84, -110, 30, .09, TV), (180, 80, 180, 26, .09, T)))
@piece('degarni', 'cheveux', 'Dégarni')
def _(p):
    p.tour((0, .985, -.03), (.312, .11, .295), TS, [[-1, .86], [-.6, .95], [.2, .99], [.8, .97], [1, .9]], [-16, 0, 0], seg=20); [p.meche(a, 24 if a > 100 else 16, a + 5, -20, .062, (T, TV, T, TS)[i % 4], .04, a < 176) for i, a in enumerate(range(72, 181, 18))]; [p.meche(150, 60 - 9 * k, 24 - 8 * k, 66 - 7 * k, .009, T, .007, sort=.0) for k in range(3)]

# ================================================================ les barbes (sur la surface du visage)
def moustaches(p, L): [p.meche(a, e, b, f, w, c, .022, True, E=TETE, sort=.012) for a, e, b, f, w, c in L]
def machoire(p, e0, e1, w, de=0, ep=.032, l=1.12):
    for i, a in enumerate(range(de, 86, 14)): p.meche(a, e0 + (12 if a > 50 else 0) + max(0, a - 50) * .55, a * .9, e1 + max(0, a - 50) * .5, w, (T, TV, T, TS)[i % 4], ep, a > 0, E=TETE, sort=.012)
BAS = Boule((0, .98, 0), (.302, .295, .29), 'tete')
def mousse(p, y, r): p.tour((0, y, .022), (.3, r, .264), TS, [[-1, .24], [-.7, .47], [-.2, .68], [.4, .84], [1, .945]], [2, 0, 0], seg=20)
@piece('collier', 'barbe', 'Collier de barbe')
def _(p): machoire(p, -42, -62, .05, ep=.024); machoire(p, -50, -74, .05, 7, .024); p.meche(80, 4, 72, -36, .036, T, .026, True, E=TETE)
@piece('barbe-courte', 'barbe', 'Barbe courte')
def _(p): mousse(p, .77, .075); machoire(p, -37, -62, .058); machoire(p, -50, -80, .056, 7); p.meche(80, 4, 70, -36, .042, T, .03, True, E=TETE); moustaches(p, ((2, -17, 26, -25, .024, TV), (18, -20, 34, -40, .024, T)))
@piece('barbe-longue', 'barbe', 'Grande barbe')
def _(p):
    mousse(p, .77, .075); machoire(p, -37, -62, .06); p.meche(80, 4, 70, -36, .046, T, .034, True, E=TETE); moustaches(p, ((2, -17, 30, -30, .03, TV), (16, -20, 38, -44, .028, T)))
    [p.lame((x, .82 - abs(x) * .1, .22 - abs(x) * .35), (-x * .5, -1, .1), l, .062, c, (x, 0, 1), .045) for x, l, c in ((0, .36, TV), (.06, .33, T), (-.06, .33, T), (.12, .27, TV), (-.12, .27, T), (.17, .19, TS), (-.17, .19, TS))]; p.rouleau((0, .535, .245), .032, .022, OR, [-6, 0, 0])
@piece('bouc', 'barbe', 'Bouc')
def _(p): [p.lame((x, .815, .215 - abs(x) * .3), (-x * 1.2, -1, .25), l, .03, c, (x, 0, 1), .03) for x, l, c in ((0, .14, TV), (.032, .115, T), (-.032, .115, T))]; moustaches(p, ((2, -17, 22, -24, .02, TV), (16, -19, 20, -41, .017, T)))
@piece('moustache', 'barbe', 'Moustache')
def _(p): moustaches(p, ((1, -17, 26, -27, .03, TV), (6, -15, 32, -22, .024, T), (4, -20, 18, -27, .02, TS)))
@piece('guidon', 'barbe', 'Moustache en guidon')
def _(p): moustaches(p, ((1, -17, 24, -24, .028, TV), (5, -15, 24, -20, .022, T))); L = [TETE.vers(a, e) for a, e in ((20, -22), (30, -25), (40, -21), (44, -12), (38, -7))]; L = [plus(q, n, .014 + .006 * k) for k, (q, n) in enumerate(L)]; [p.fuseau(L[k], L[k + 1], (.018, .016, .013, .01)[k], (.016, .013, .01, .005)[k], T, True, seg=7) for k in range(4)]
@piece('favoris', 'barbe', 'Favoris')
def _(p): [p.meche(a, e, b, f, w, c, .03, True, E=TETE, sort=.01) for a, e, b, f, w, c in ((74, 14, 62, -30, .04, T), (82, 10, 74, -34, .045, TV), (68, 2, 52, -26, .03, TS), (90, 4, 84, -30, .04, T))]

# ================================================================ les hauts
def col(p, c, y=.722, r=.112, h=.022): p.tour((0, y, -.004), (r, h, r * .96), c, [[-1, 1.04], [0, 1.1], [1, .92]], seg=16)
def cordons(p, y0=.7, y1=.57, z=.178, c=BLANC): [(p.fuseau((s * .042, y0, .13), (s * .047, y1, z), .006, .006, c, seg=6), p.boule((s * .047, y1 - .006, z), .01, c, seg=6, lat=4)) for s in (1, -1)]
@piece('tshirt', 'haut', 'T-shirt')
def _(p):
    buste(p, T, 1.08); col(p, TS); bras(p, T, 1.27, True, False); ourlet_manche(p, TS, .067, .58); avantbras_nu(p); p.bandeau(.302, .182, .02, TS, .162)
    p.boule((0, .53, .163), (.05, .05, .009), CREME, [-2, 0, 0], seg=16, lat=4); [p.lame((0, .528, .173), (sin(a), cos(a), 0), .034, .017, '#3fa37a', ep=.005, seg=6, profil=[[-1, .2], [.2, 1], [.75, .8], [1, .3]]) for a in (45, 135, 225, 315)]        # un trèfle
@piece('sweat', 'haut', 'Sweat')
def _(p):
    p.tour((0, .49, 0), (.212, .2, .19), T, [[-1, .84], [-.82, .97], [-.3, 1.02], [.2, .98], [.55, .92], [.82, .73], [1, .5]], seg=18); p.bandeau(.305, .186, .042, TS, .167); manches(p, T, 1.42, TS, True, .053); capuche(p, T, TS); cordons(p, z=.188)
    p.boule((0, .385, .176), (.1, .05, .02), TS, [-6, 0, 0], seg=12, lat=6); [p.fuseau((s * .072, .425, .182), (s * .094, .365, .172), .005, .005, TV, seg=5) for s in (1, -1)]; p.boite((0, .555, .19), (.075, .011, .004), CREME); p.boite((0, .525, .194), (.055, .011, .004), CREME)
@piece('veste', 'haut', 'Veste')
def _(p):
    buste(p, T, 1.13, .51, .2); p.boule((0, .53, .12), (.075, .17, .07), CREME, seg=12, lat=8); [p.boule((s * .05, .7, .118), (.05, .014, .036), CREME, [40, 0, -s * 24], seg=9, lat=5) for s in (1, -1)]; [p.lame((s * .072, .715, .118), (-s * .16, -1, .3), .26, .046, TS, (s * .25, 0, 1), .014, profil=[[-1, .5], [-.35, 1], [-.2, .72], [1, .1]]) for s in (1, -1)]
    p.lame((0, .69, .165), (0, -1, .16), .2, .02, '#e5544b', ep=.012, profil=[[-1, .5], [.6, 1], [1, 0]]); p.boule((0, .69, .168), .017, '#c8443c', seg=7, lat=5); manches(p, T, 1.26, TS); [p.bouton(.262, y, .012, OR, .008) for y in ()]; [p.bouton(.02, y, .198, OR, .012) for y in (.43, .375)]
    [p.boite((s * .12, .4, .146), (.036, .01, .008), TS, [0, s * 36, -s * 6], bras=False) for s in (1, -1)]; p.boite((.125, .57, .15), (.028, .006, .007), TS, [0, 36, 4], bras=False); p.lame((.12, .572, .158), (.15, 1, 0), .035, .018, BLANC, (.6, 0, 1), .007, profil=[[-1, 1], [1, .2]])
@piece('mariniere', 'haut', 'Marinière')
def _(p):
    p.tour((0, .5, 0), (.198, .205, .172), CREME, [[-1, .84], [-.8, .95], [-.5, .97], [-.1, .89], [.3, .95], [.6, .98], [.82, .78], [.95, .55], [1, .5]], seg=18); [p.bandeau(y, r, .021, T, r * .868, 18) for y, r in ((.34, .1925), (.39, .194), (.44, .186), (.49, .179), (.54, .185), (.59, .191), (.635, .188))]; col(p, T, .718, .122, .016)
    bras(p, CREME, 1.24); p.bras = True; [p.fuseau((x - .0014, y + .009, 0), (x + .0014, y - .009, 0), r, r, T, True, bouts=False, seg=11) for x, y, r in ((.2, .635, .0785), (.206, .59, .0755), (.2115, .545, .0685), (.2165, .5, .064), (.2225, .455, .0535))]; p.bras = None; [p.bouton(.12, y, z, OR, .009) for y, z in ((.67, .1), (.645, .118))]
@piece('salopette', 'haut', 'Salopette', couvre=0.29)
def _(p):
    buste(p, T, 1.08); col(p, TS); bras(p, T, 1.27, True, False); ourlet_manche(p, TS, .067, .57); avantbras_nu(p); p.tour((0, .355, 0), (.2, .085, .178), 'bas', [[-1, .9], [-.6, 1], [.3, .97], [1, .95]], seg=18); p.bandeau(.437, .192, .014, CREME, .17, 18)
    p.boule((0, .52, .135), (.105, .105, .05), 'bas', [-4, 0, 0], seg=4, lat=6) if 0 else p.boite((0, .52, .168), (.092, .085, .014), 'bas', [-2, 0, 0]); [p.boite((0, y, .183), (.084, .003, .003), CREME) for y in (.598, .444)]; p.boite((0, .52, .186), (.05, .04, .006), 'bas'); p.boite((0, .557, .19), (.05, .004, .005), CREME); p.lame((.02, .55, .19), (.1, 1, 0), .05, .006, '#ffd23f', ep=.005, seg=5)
    for s in (1, -1): P = [(s * .072, .59, .178), (s * .088, .68, .125), (s * .092, .72, .0), (s * .075, .64, -.155), (s * .045, .5, -.17), (s * .06, .42, -.176)]; [p.fuseau(P[i], P[i + 1], .017, .017, 'bas', seg=6, bouts=False) for i in range(5)]; p.boule((s * .072, .595, .19), (.018, .018, .008), OR, seg=10, lat=4)
def jupon(p, y, r, h, c=T, ourlet=TS, plis=0, cp=TS):
    p.tour((0, y + h / 2, 0), (r, h / 2, r * .95), c, [[-1, 1], [-.9, 1.01], [-.2, .85], [.45, .7], [1, .61]], seg=22); p.tour((0, y - .004, 0), (r * 1.02, .015, r * .97), ourlet, [[-1, 1], [0, 1.02], [1, .99]], seg=22)
    for k in range(plis): a = 360 / plis * (k + .5); p.lame(autour(a, r * .59, y + h * .97, r * .56), (sin(a) * r * .5 / h, -1, cos(a) * r * .48 / h), h * .98, .026, cp, autour(a, 1, .3), .012, seg=5)
@piece('robe', 'haut', 'Robe', couvre=0.19)
def _(p):
    buste(p, T, 1.07); jupon(p, .15, .262, .28, T, TS, 10); p.bandeau(.415, .176, .034, TS, .154); p.boite((.0, .415, .158), (.02, .02, .006), OR); col(p, TS, .716, .12, .014); bras(p, T, 1.27, True, False); ourlet_manche(p, TS, .068, .572); avantbras_nu(p); [p.bouton(0, y, z, CREME, .011) for y, z in ((.64, .166), (.58, .172), (.52, .167), (.46, .158))]
@piece('robe-volants', 'haut', 'Robe à volants', couvre=0.18)
def _(p):
    buste(p, T, 1.07); p.tour((0, .285, 0), (.27, .13, .256), T, [[-1, .98], [-.2, .84], [.45, .69], [1, .62]], seg=22)
    for y, r, n in ((.335, .215, 14), (.24, .262, 16), (.15, .3, 18)):
        p.tour((0, y + .03, 0), (r, .032, r * .95), TC, [[-1, 1], [0, .93], [1, .8]], seg=24); [p.boule(autour(360 * k / n, r * .985, y + .002, r * .94), (.036, .02, .02), TC, [0, 360 * k / n, 0], seg=7, lat=4) for k in range(n)]
    p.bandeau(.418, .175, .036, TS, .153); [p.lame((0, .42, -.16), (s, .25, -.2), .14, .05, TS, (0, 0, -1), .02) for s in (1, -1)]; [p.lame((0, .42, -.165), (s * .3, -1, -.6), .2, .032, TS, (0, 0, -1), .012) for s in (1, -1)]; p.boule((0, .42, -.172), .025, TS)
    p.bras = True; p.boule((.2, .635, 0), (.08, .064, .076), T, mir=True, seg=12); [p.boule((.203 + .066 * cos(a), .585, .066 * sin(a)), (.026, .018, .026), TC, mir=True, seg=7, lat=4) for a in range(0, 360, 45)]; p.bras = None; avantbras_nu(p); [p.boule(autour(a, .108, .705, .112), (.026, .013, .02), TC, seg=7, lat=4) for a in range(0, 360, 36)]; p.boule((0, .685, .125), .02, OR, seg=9)
@piece('cape', 'haut', 'Cape de héros')
def _(p):
    buste(p, T, 1.1); manches(p, T, 1.22, OR); p.bandeau(.36, .194, .036, OR, .17); p.boule((0, .36, .175), (.032, .026, .012), '#e5544b', seg=10); p.lame((0, .655, .15), (0, -1, .12), .22, .1, OR, ep=.016, profil=[[-1, .7], [-.2, 1], [1, 0]]); p.etoile((0, .575, .186), .05, BLANC, .008)
    p.bras = False; [p.lame((s * x, .7, -.13), (s * x * 1.1, -1, -.26), .56, .085, c, (s * .2, .25, -1), .022, profil=[[-1, .55], [-.7, .8], [0, .95], [.9, 1], [1, .9]], seg=8) for x, c in ((.045, TS), (.12, TS), (.175, 'teinte')) for s in (1, -1)]; p.tour((0, .728, -.01), (.165, .034, .15), TS, [[-1, 1], [0, 1.03], [1, .74]], seg=16); p.boule((.088, .7, .125), .026, OR, mir=True, seg=10); p.fuseau((-.08, .695, .135), (.08, .695, .135), .007, .007, OR, seg=6); p.bras = None
@piece('kimono', 'haut', 'Kimono', couvre=0.2)
def _(p):
    buste(p, T, 1.1); p.tour((0, .28, 0), (.212, .1, .192), T, [[-1, 1.02], [0, .97], [1, .9]], seg=18); [p.lame((s * .062, .73, .085), (-s * .36, -1, .24), .36, .036, c, (0, 0, 1), .014, profil=[[-1, .9], [1, .8]]) for s, c in ((-1, CREME), (1, CREME))]; p.tour((0, .725, -.03), (.118, .026, .108), CREME, [[-1, 1.05], [1, .98]], seg=14)
    p.bandeau(.435, .197, .082, TS, .173, 18); p.bandeau(.435, .2, .018, OR, .176, 18); p.boite((0, .44, -.185), (.075, .05, .03), TS); [p.boule((s * .055, .47, -.2), (.055, .04, .025), TC, [0, 0, s * 25], seg=9, lat=6) for s in (1, -1)]; bras(p, T, 1.28)
    p.bras = True; p.tour((.232, .475, -.02), (.05, .075, .1), T, [[-1, 1], [-.3, .96], [.6, .7], [1, .4]], [0, 0, 6], True, seg=12); p.tour((.2395, .404, -.02), (.052, .008, .103), CREME, [[-1, 1], [1, 1]], [0, 0, 6], True, seg=12); p.bras = None
    [p.fleur(q, .03, CREME, OR, n) for q, n in (((.13, .6, .135), (.5, 0, 1)), ((-.09, .24, .185), (-.3, 0, 1)), ((.1, .29, .175), (.4, 0, 1)), ((-.1, .6, -.155), (-.4, 0, -1)), ((.08, .26, -.185), (.3, 0, -1)))]
@piece('champion', 'haut', 'Tenue de champion')
def _(p):
    buste(p, T, 1.12, .505, .205); manches(p, T, 1.24, OR); p.boite((0, .5, .181), (.03, .175, .006), OR); p.boite((0, .5, .185), (.012, .17, .005), BLANC); [p.boite((s * .07, .5, .172), (.005, .16, .005), OR, [0, s * 20, 0]) for s in (1, -1)]; p.tour((0, .73, -.01), (.13, .036, .125), OR, [[-1, .95], [0, 1.02], [1, 1.02]], seg=16)
    p.bras = True; p.tour((.198, .685, 0), (.092, .02, .085), OR, [[-1, 1], [0, 1.04], [1, .72]], [0, 0, -16], True, seg=14); [p.boule((.198 + .082 * cos(a), .66, .075 * sin(a)), (.014, .026, .014), OR, mir=True, seg=6, lat=4) for a in range(-75, 76, 30)]; p.bras = None; p.bandeau(.36, .2, .04, MARRON, .178, 18); p.boule((0, .36, .184), (.036, .03, .012), OR, seg=12); p.etoile((0, .36, .194), .022, '#e5544b', .008)
    p.boule((.09, .6, .165), (.03, .03, .009), OR, [0, 24, 0], seg=12); p.boule((.092, .6, .174), (.018, .018, .006), '#e5544b', [0, 24, 0], seg=10); p.lame((.088, .575, .17), (0, -1, .05), .06, .018, '#4f8fe8', (.4, 0, 1), .007, profil=[[-1, 1], [.8, 1], [1, .6]]); [p.lame((s * .1, .4, -.17), (s * .15, -1, -.18), .26, .07, T, (s * .2, 0, -1), .014, profil=[[-1, .8], [.6, 1], [1, .3]]) for s in (1, -1)]

# ================================================================ les bas
def poches(p, c=TC): [p.boite((s * .105, .34, .137), (.034, .005, .006), c, [0, s * 38, -s * 24]) for s in (1, -1)]; [p.boite((s * .08, .325, -.153), (.034, .03, .007), TS, [0, -s * 25, 0]) for s in (1, -1)]
@piece('pantalon', 'bas', 'Pantalon')
def _(p): bassin(p, T, 1.03); ceinture(p); jambes(p, T, .02, -.268, .087, .067); rebord(p, TS, -.26, .072, .02); poches(p, TV); p.jambe = True; p.boule((0, -.152, .024), (.06, .03, .05), T, seg=10, lat=6); p.boite((0, -.12, .078), (.003, .11, .004), TV, [3, 0, 0]); p.jambe = False
@piece('short', 'bas', 'Short')
def _(p): bassin(p, T, 1.04); p.bandeau(.372, .186, .034, TS, .166, 16); [p.fuseau((s * .01, .36, .172), (s * .026, .3, .18), .005, .005, BLANC, seg=6) for s in (1, -1)]; jambes(p, T, .02, -.115, .09, .092); rebord(p, TS, -.112, .095, .018); p.jambe = True; p.boite((.09, -.05, 0), (.005, .06, .014), BLANC, [0, 0, 1]); p.jambe = False
@piece('pantalon-large', 'bas', 'Pantalon large')
def _(p):
    bassin(p, T, 1.05); p.bandeau(.375, .19, .036, TS, .17, 16); p.boule((0, .375, .172), (.016, .016, .007), OR, seg=9, lat=4); p.jambe = True; p.tour((.004, -.13, 0), (.112, .155, .112), T, [[-1, 1], [-.85, 1.02], [-.2, .92], [.5, .84], [1, .8]], seg=14); p.tour((.004, -.278, 0), (.116, .01, .116), TS, [[-1, 1], [1, 1]], seg=14)
    [p.lame((.1 * sin(a), -.03, .1 * cos(a)), (sin(a) * .1, -1, cos(a) * .1), .235, .014, TS, (sin(a), 0, cos(a)), .008, seg=5) for a in (0, 60, 125, 180, 235, 300)]; p.jambe = False
@piece('jupe', 'bas', 'Jupe')
def _(p): jambes(p, ENCRE, .02, -.06, .084, .08); jupon(p, .19, .245, .19, T, TC, 10); p.bandeau(.372, .182, .036, TS, .162, 16); [p.bouton(0, y, z, OR, .012) for y, z in ((.33, .172), (.285, .19), (.24, .212))]; p.boite((.1, .27, .178), (.032, .028, .008), TS, [-20, 28, 0])

# ================================================================ les chaussures
def lacets(p, L, c=BLANC, w=.03): [p.boite((0, y, z), (w, .0052, .006), c, [-i, 0, q]) for y, z, i, q in L]
@piece('chaussures', 'chaussures', 'Chaussures')
def _(p):
    p.jambe = True; p.tour((0, -.258, -.004), (.066, .032, .068), T, [[-1, 1], [0, .96], [1, 1.02]]); p.tour((0, -.228, -.004), (.068, .008, .07), TV, [[-1, 1], [0, 1.05], [1, 1]]); p.boule((0, -.302, .032), (.07, .041, .11), T, seg=12); p.boule((0, -.309, .1), (.054, .03, .045), TV, seg=10); semelle(p, MARRON, -.339, .012); p.boite((0, -.341, -.055), (.052, .012, .028), MARRON)
    p.boite((0, -.268, .062), (.024, .006, .03), TS, [28, 0, 0]); lacets(p, ((-.258, .05, -28, 8), (-.267, .068, -28, -8), (-.277, .086, -28, 8)), CREME, .028); p.jambe = False
@piece('bottes', 'chaussures', 'Bottes')
def _(p):
    p.jambe = True; p.tour((0, -.21, -.002), (.078, .1, .08), T, [[-1, .98], [-.4, .9], [.4, .96], [1, 1.05]]); p.tour((0, -.113, -.002), (.086, .02, .088), TC, [[-1, .95], [0, 1.05], [1, .97]]); p.boule((0, -.299, .034), (.077, .045, .116), T, seg=12); p.boule((0, -.308, .108), (.06, .034, .048), TS, seg=10); semelle(p, MARRON, -.337, .014, (.08, .125)); p.boite((0, -.34, -.06), (.06, .014, .03), MARRON)
    p.tour((0, -.262, .0), (.078, .011, .081), TS, [[-1, 1], [1, 1]]); p.boite((.058, -.262, .056), (.013, .015, .006), OR, [0, 45, 0]); [p.lame((s * .083, -.115, 0), (0, 1, 0), .035, .014, TS, (s, 0, 0), .006, seg=5, profil=[[-1, 1], [1, .8]]) for s in (1, -1)]; p.jambe = False
@piece('baskets', 'chaussures', 'Baskets')
def _(p):
    p.jambe = True; p.tour((0, -.235, 0), (.06, .05, .061), BLANC, [[-1, .88], [.7, 1], [1, 1.05]]); p.tour((0, -.264, -.004), (.068, .026, .07), T, [[-1, 1.03], [0, 1], [1, 1.04]]); p.boule((0, -.303, .032), (.072, .042, .112), T, seg=12); semelle(p, BLANC, -.337, .014, (.076, .12)); p.tour((0, -.336, .03), (.0775, .0035, .1215), TS, [[-1, 1], [1, 1]], seg=14); p.boule((0, -.311, .102), (.057, .031, .046), BLANC, seg=10)
    p.boite((0, -.262, .06), (.024, .007, .034), CREME, [28, 0, 0]); lacets(p, ((-.253, .05, -28, 8), (-.262, .068, -28, -8), (-.272, .086, -28, 8)), TS); [p.lame((s * .071, -.3, -.01), (0, .35, 1), .07, .014, BLANC, (s, 0, 0), .007, seg=6) for s in (1, -1)]; p.jambe = False
@piece('sandales', 'chaussures', 'Sandales')
def _(p):
    p.jambe = True; p.boule((0, -.313, .032), (.056, .028, .09), PEAU, seg=11); [p.boule((x, -.322, z), (r, .012, .015), PEAU, seg=7, lat=4) for x, z, r in ((-.034, .117, .016), (-.012, .122, .011), (.008, .119, .01), (.025, .112, .01), (.039, .102, .009))]; p.tour((0, -.338, .032), (.066, .012, .115), T, SEMELLE, seg=14); p.boite((0, -.347, .032), (.045, .004, .09), MARRON)
    [p.tour((0, -.311, z), (w, .034, .013), TS, [[-1, 1], [-.2, 1], [.5, .8], [1, .35]], seg=14) for z, w in ((.075, .06), (.03, .063))]; p.tour((0, -.262, -.006), (.054, .009, .056), TS, [[-1, 1.02], [1, 1]]); p.boite((.052, -.262, .012), (.005, .012, .011), OR); p.jambe = False
@piece('bottes-champion', 'chaussures', 'Bottes de champion')
def _(p):
    p.jambe = True; p.tour((0, -.2, -.002), (.08, .11, .082), T, [[-1, .98], [-.4, .9], [.4, .97], [1, 1.06]]); p.tour((0, -.095, -.002), (.088, .016, .09), OR, [[-1, .96], [0, 1.05], [1, .98]]); p.lame((0, -.135, .078), (0, 1, .12), .095, .045, OR, ep=.012, profil=[[-1, 0], [-.2, .9], [.5, 1], [1, .5]]); p.boule((0, -.125, .096), (.02, .022, .01), '#e5544b', seg=10, lat=5)
    p.boule((0, -.299, .034), (.078, .046, .116), T, seg=12); p.boule((0, -.308, .108), (.063, .036, .05), OR, seg=10); semelle(p, MARRON, -.337, .014, (.081, .126)); p.tour((0, -.256, 0), (.08, .01, .083), OR, [[-1, 1], [1, 1]]); [p.lame((s * .08, -.225, -.02), (0, .75, -1), .1 - .02 * k, .02, BLANC, (s, 0, 0), .008, seg=6) for s in (1, -1) for k in (0,)]; p.jambe = False

# ================================================================ les chapeaux (« couvre » : au-dessus de cette hauteur, les cheveux restent dessous)
DOME = [[-1, 1], [-.55, 1], [-.1, .93], [.35, .76], [.72, .48], [.93, .2], [1, 0]]
@piece('casquette', 'chapeau', 'Casquette', couvre=1.08)
def _(p):
    p.tour((0, 1.215, -.02), (.336, .14, .326), T, DOME, [-3, 0, 0], seg=20); p.tour((0, 1.085, -.012), (.34, .014, .33), TS, ANNEAU, [-3, 0, 0], seg=20); p.tour((0, 1.075, .3), (.2, .016, .17), T, [[-1, .92], [0, 1], [1, .9]], [9, 0, 0], seg=18); p.tour((0, 1.062, .3), (.19, .008, .16), TS, [[-1, .95], [1, 1]], [9, 0, 0], seg=18); p.boule((0, 1.355, -.026), .022, TS, seg=8, lat=5)
    for a in (0, 60, 120, 180, 240, 300): L = [(sin(a) * r * .34, y, cos(a) * r * .33 - .02) for r, y in ((1.0, 1.12), (.94, 1.205), (.77, 1.27), (.49, 1.32), (.1, 1.354))]; [p.fuseau(L[k], L[k + 1], .005, .005, TS, seg=5, bouts=False) for k in range(4)]
    p.boule((0, 1.2, .292), (.066, .056, .02), BLANC, [-24, 0, 0], seg=16, lat=5); [p.lame((0, 1.2, .313), (sin(a), cos(a), -.3 * cos(a)), .038, .019, '#3fa37a', (0, .3, 1), .006, seg=6, profil=[[-1, .2], [.2, 1], [.75, .8], [1, .3]]) for a in (45, 135, 225, 315)]
@piece('bonnet', 'chapeau', 'Bonnet', couvre=1.05)
def _(p):
    p.tour((0, 1.215, -.03), (.336, .175, .326), T, DOME, [-6, 0, 0], seg=20); p.tour((0, 1.08, -.018), (.348, .046, .338), TS, [[-1, .95], [-.6, 1.01], [.6, 1.01], [1, .95]], [-6, 0, 0], seg=22); [p.boite((sin(a) * .35, 1.08 + cos(a) * .036, cos(a) * .34 - .018), (.007, .038, .006), T, [-6, a, 0]) for a in range(0, 360, 15)]
    for k, (y, r) in enumerate(((1.165, .335), (1.235, .305))): [p.boule((sin(a) * r, y + .012 * (i % 2), cos(a) * r * .97 - .03), (.017, .015, .009), BLANC, [0, a, 0], seg=6, lat=4) for i, a in enumerate(range(0, 360, 24))]
    B = Boule((0, 1.425, -.045), (.05, .05, .05), 'tete'); p.boule(B.c, .062, BLANC, seg=10, lat=7); [p.boule(B.vers(i * 137.5, math.degrees(math.asin(1 - 2 * (i + .5) / 16)))[0], .029, (BLANC, CREME)[i % 2], seg=6, lat=4) for i in range(16)]
@piece('paille', 'chapeau', 'Chapeau de paille', couvre=1.1)
def _(p):
    P1, P2 = '#e8c872', '#d4ad54'; p.tour((0, 1.125, -.02), (.52, .026, .5), P1, [[-1, .62], [-.6, .86], [-.4, .99], [0, 1], [.2, .95], [.4, .64]], [-5, 0, 0], seg=26); [p.tour((0, y, -.02), (r, .006, r * .96), P2, [[-1, 1], [0, 1.02], [1, 1]], [-5, 0, 0], seg=26) for r, y in ((.51, 1.124), (.46, 1.132), (.41, 1.137))]
    p.tour((0, 1.235, -.03), (.33, .12, .318), P1, [[-1, 1.04], [0, 1], [.5, .9], [.8, .66], [1, 0]], [-5, 0, 0], seg=20); [p.tour((0, y, -.032), (r, .006, r * .965), P2, [[-1, 1], [1, 1]], [-5, 0, 0], seg=20) for y, r in ((1.225, .335), (1.262, .33), (1.297, .3), (1.327, .24))]; p.tour((0, 1.172, -.027), (.347, .032, .334), T, ANNEAU, [-5, 0, 0], seg=20)
    [p.lame((.2, 1.175, .265), d, l, .04, T, (.6, 0, 1), .016) for d, l in (((.7, .45, -.3), .11), ((-.8, .35, .3), .11), ((.35, -.6, .1), .1), ((-.2, -.7, .3), .09))]; p.boule((.2, 1.175, .275), .024, TS, seg=8); [p.lame(autour(a, .5, 1.12, .48), (sin(a), .1 * (i % 3 - 1), cos(a)), .05, .008, P2, (0, 1, 0), .004, seg=4) for i, a in enumerate(range(20, 360, 47))]
@piece('couronne', 'chapeau', 'Couronne', couvre=1.12)
def _(p):
    p.tour((0, 1.285, -.01), (.2, .05, .195), OR, [[-1, .98], [-.7, 1.03], [.4, 1.0], [1, 1.04]], [-4, 0, 0], seg=20); p.tour((0, 1.245, -.007), (.212, .014, .207), '#fff3c4', ANNEAU, [-4, 0, 0], seg=20); p.boule((0, 1.31, -.01), (.185, .075, .18), T, [-4, 0, 0], seg=14)
    for i in range(8): a = i * 45; x, z = sin(a) * .204, cos(a) * .2 - .01; h = .13 if i % 2 == 0 else .09; p.lame((x, 1.31, z), (sin(a) * .16, 1, cos(a) * .16), h, .05, OR, (sin(a), 0, cos(a)), .016, profil=[[-1, 1], [-.4, .85], [1, 0]]); q = (x * 1.1, 1.315 + h, z * 1.1); p.boule(q, .02 if i % 2 == 0 else .014, BLANC if i % 2 else '#ffe9a0', seg=8, lat=5); p.boule((x * 1.04, 1.29, z * 1.04), (.02, .023, .012) if i % 2 == 0 else (.012, .012, .009), T if i % 2 == 0 else '#8fd8ff', [0, a, 0], seg=8, lat=5)
@piece('oreilles', 'chapeau', 'Oreilles de chat')
def _(p):
    A = [(sin(a) * .35, 1.02 + cos(a) * .322, .03) for a in range(-98, 99, 14)]; [p.fuseau(A[i], A[i + 1], .017, .017, TS, seg=6, bouts=i in (0, 13)) for i in range(14)]
    for s in (1, -1): O = (s * .185, 1.29, .03); d = (s * .42, 1, .02); PF = [[-1, 1], [-.5, .92], [.1, .66], [.7, .26], [1, 0]]; p.lame(O, d, .22, .1, T, (s * .2, 0, 1), .046, profil=PF, seg=9); p.lame(plus(O, (0, .012, .03)), d, .165, .066, '#ff9fc4', (s * .2, 0, 1), .026, profil=PF, seg=8); [p.lame(plus(O, (s * x, .02, .05)), (s * dx, 1, .3), .08, .016, BLANC, (0, 0, 1), .01, seg=5) for x, dx in ((-.03, .0), (.0, .2), (.03, .5))]
    p.boule((.29, 1.2, .07), .022, OR, seg=9); p.boite((.29, 1.186, .09), (.012, .003, .004), ENCRE)
@piece('magicien', 'chapeau', 'Chapeau de magicien', couvre=1.12)
def _(p):
    p.tour((0, 1.14, -.02), (.5, .026, .48), T, [[-1, .62], [-.6, .86], [-.4, .99], [0, 1], [.2, .95], [.4, .64]], [-5, 0, 0], seg=26); p.tour((0, 1.145, -.02), (.505, .008, .485), OR, ANNEAU, [-5, 0, 0], seg=26); P = [(0, 1.13, -.025), (0, 1.27, -.04), (.01, 1.42, -.055), (.03, 1.55, -.085), (.075, 1.66, -.13), (.14, 1.715, -.19)]; R = (.335, .275, .2, .135, .075, .02)
    [p.fuseau(P[i], P[i + 1], R[i], R[i + 1], T, seg=16, bouts=False) for i in range(5)]; [p.boule(P[i], (R[i] * 1.03, .02, R[i] * 1.03), TS, [-8, 0, 0], seg=16, lat=5) for i in (1, 2, 3)]; p.tour((0, 1.185, -.028), (.327, .034, .324), TS, [[-1, 1.02], [1, .95]], [-5, 0, 0], seg=18); p.boite((0, 1.185, .298), (.045, .036, .012), OR, [-14, 0, 0]); p.boite((0, 1.185, .305), (.027, .02, .012), TS, [-14, 0, 0]); p.boule((.155, 1.71, -.2), .032, OR, seg=9)
    [p.etoile(q, r, OR, .012) for q, r in (((.1, 1.31, .215), .045), ((-.09, 1.4, .15), .035), ((.05, 1.5, .1), .028))]; [p.boule(q, .014, BLANC, seg=6, lat=4) for q in ((-.15, 1.28, .19), (.02, 1.38, .17), (-.02, 1.53, .08))]
@piece('casque', 'chapeau', 'Casque d\'explorateur', couvre=1.1)
def _(p):
    p.tour((0, 1.13, -.02), (.45, .035, .45), T, [[-1, .7], [-.7, .93], [-.3, 1], [.1, .97], [.6, .74]], [-3, 0, 0], seg=24); p.tour((0, 1.235, -.02), (.342, .135, .335), T, DOME, [-3, 0, 0], seg=20); p.tour((0, 1.155, -.018), (.35, .03, .343), CUIR, ANNEAU, [-3, 0, 0], seg=20); p.boule((0, 1.37, -.028), (.04, .022, .04), TS, seg=10); [p.fuseau(autour(a, .33, 1.2, .322), autour(a, .04, 1.375, .035), .008, .008, TS, seg=5) if 0 else p.meche(a, 46, a, 80, .014, TS, .01, E=Boule((0, 1.13, -.025), (.345, .238, .338), 'tete'), sort=.0) for a in range(0, 360, 45)]
    p.rouleau((0, 1.2, .338), .062, .05, GRIS, [82, 0, 0], seg=14); p.rouleau((0, 1.203, .368), .05, .016, '#fff6c8', [82, 0, 0], seg=14, lum=.9); [p.fuseau((s * .305, 1.1, .06), (s * .262, .84, .07), .011, .011, CUIR, seg=6) for s in (1, -1)]
@piece('bandeau', 'chapeau', 'Bandeau étoile')
def _(p):
    p.tour((0, 1.115, -.03), (.336, .036, .324), T, [[-1, .985], [-.5, 1.01], [.5, .995], [1, .965]], [-8, 0, 0], seg=22); [p.tour((0, 1.115 + d, -.03), (.341, .005, .329), TV, [[-1, 1], [1, 1]], [-8, 0, 0], seg=22) for d in (.024, -.024)]; p.boite((0, 1.15, .298), (.066, .044, .01), ACIER, [-12, 0, 0]); p.etoile((0, 1.15, .312), .042, OR, .01); [p.bouton(s * .054, 1.15, .31, GRIS, .007) for s in (1, -1)]
    p.boule((0, 1.07, -.36), (.04, .034, .03), TS, seg=9); [p.lame((0, 1.07, -.365), (s * .4, -1, -.35), l, .04, T, (0, .3, -1), .012, profil=[[-1, .5], [.7, 1], [1, .7]]) for s, l in ((1, .26), (-1, .21))]
@piece('noeud', 'chapeau', 'Nœud')
def _(p):
    for s in (1, -1): p.lame((0, 1.335, -.02), (s, .32, 0), .2, .085, T, (0, -.2, 1), .042, profil=[[-1, .3], [-.5, .7], [.2, 1], [.75, .92], [1, .55]], seg=9); p.boule((s * .115, 1.37, .012), (.05, .036, .022), TS, [0, 0, s * 18], seg=9, lat=5); p.lame((0, 1.33, -.03), (s * .75, -.62, -.25), .17, .042, TV, (0, .3, 1), .014, profil=[[-1, .4], [.8, 1], [1, .75]]); [p.boule((s * x, y, .025), .009, BLANC, seg=6, lat=3) for x, y in ((.075, 1.4), (.15, 1.42), (.165, 1.35))]
    p.boule((0, 1.338, -.008), (.034, .042, .036), TS, seg=10)
@piece('haut-de-forme', 'chapeau', 'Haut-de-forme', couvre=1.12)
def _(p):
    p.tour((0, 1.215, -.01), (.36, .026, .34), T, [[-1, .72], [-.5, .92], [0, 1], [.4, .97], [.6, .7]], [-4, 0, 0], seg=24); p.tour((0, 1.42, -.025), (.245, .2, .24), T, [[-1, 1.02], [-.5, .95], [.2, .95], [.85, 1.05], [.97, 1.03], [1, .97]], [-4, 0, 0], seg=22); p.tour((0, 1.265, -.014), (.247, .036, .242), TC, ANNEAU, [-4, 0, 0], seg=22); p.boite((0, 1.27, .232), (.034, .03, .008), OR, [-4, 0, 0]); p.boite((0, 1.27, .236), (.019, .016, .008), TC, [-4, 0, 0])
    p.lame((-.235, 1.26, .05), (-.25, 1, -.1), .24, .042, '#e5544b', (-1, 0, .2), .014); p.lame((-.235, 1.26, .02), (-.3, 1, -.45), .19, .034, OR, (-1, 0, .2), .012); p.boite((.17, 1.29, .165), (.036, .025, .004), CREME, [0, 45, 10])

# ================================================================ les accessoires
def lunettes(p, rx, ry, c, verre=None, ep=.0075, y=.95, lum=0, carre=False):
    z = .308; cx = .108; n = 14
    for s in (1, -1):
        L = [(s * cx + rx * (abs(sin(a)) ** (.7 if carre else 1)) * (1 if sin(a) > 0 else -1), y + ry * (abs(cos(a)) ** (.7 if carre else 1)) * (1 if cos(a) > 0 else -1), z - .35 * max(0, abs(s * cx + rx * sin(a)) - .1)) for a in [360 / n * k for k in range(n + 1)]]
        [p.fuseau(L[k], L[k + 1], ep, ep, c, seg=6, bouts=False) for k in range(n)]; p.fuseau((s * (cx + rx), y + .015, z - .35 * (cx + rx - .1)), (s * .303, y + .02, .0), ep * .9, ep * .8, c, seg=6); p.fuseau((s * .303, y + .02, 0), (s * .3, y - .03, -.06), ep * .8, ep * .8, c, seg=6)
        if verre: p.boule((s * cx, y, z - .012), (rx, ry, .007), verre, [0, s * 14, 0], seg=14, lat=5, **({'lum': lum} if lum else {})); [p.boite((s * cx - .014 + dx, y + .012, z + .002), (w, ry * .5, .003), BLANC, [0, s * 14, -28]) for dx, w in ((0, .005), (.016, .0025))]
    p.fuseau((-(cx - rx), y + .014, z), (cx - rx, y + .014, z), ep, ep, c, seg=6)
@piece('lunettes', 'accessoire', 'Lunettes')
def _(p): lunettes(p, .083, .09, T)
@piece('lunettes-soleil', 'accessoire', 'Lunettes de soleil')
def _(p): lunettes(p, .084, .066, T, '#1d2333', .009, .957, carre=True)
@piece('echarpe', 'accessoire', 'Écharpe')
def _(p):
    p.bras = False; p.tour((0, .728, 0), (.17, .034, .162), T, [[-1, .8], [-.4, 1.02], [.4, 1.02], [1, .8]], [4, 0, 6], seg=18); p.tour((0, .765, .0), (.155, .03, .148), TV, [[-1, .86], [-.3, 1.02], [.4, 1], [1, .78]], [-4, 0, -5], seg=18); p.boule((.075, .725, .142), (.046, .042, .034), TS, seg=10)
    for q, d, l, w in (((.07, .72, .155), (.12, -1, .12), .3, .052), ((.09, .72, .15), (.42, -1, .1), .22, .046)):
        n = norme(d); p.lame(q, d, l, w, T, ep=.018, profil=[[-1, .7], [-.6, .95], [1, 1]], seg=7)
        for k, c in ((.62, CREME), (.78, CREME)): e = plus(q, n, l * k); p.lame(plus(e, n, -.009), n, .018, w * 1.02, c, ep=.0195, profil=[[-1, 1], [1, 1]], seg=7)
        for j in (-2, -1, 0, 1, 2): e = plus(plus(q, n, l * .99), (j * w * .38, 0, 0)); p.fuseau(e, plus(e, n, .034), .006, .005, TV, seg=5)
    p.bras = None
def bretelles(p, c, r=.016):
    for s in (1, -1): P = [(s * .1, .66, -.18), (s * .12, .725, -.05), (s * .122, .705, .08), (s * .122, .6, .168), (s * .132, .48, .162), (s * .165, .4, .06), (s * .13, .38, -.16)]; [p.fuseau(P[i], P[i + 1], r, r, c, seg=6, bouts=False) for i in range(6)]; p.boite((s * .124, .57, .184), (.017, .011, .006), OR)
@piece('sac-a-dos', 'accessoire', 'Sac à dos')
def _(p):
    p.bras = False; p.tour((0, .51, -.25), (.145, .165, .09), T, [[-1, .84], [-.8, .98], [.3, 1], [.7, .92], [.92, .65], [1, .3]], seg=16); p.boule((0, .44, -.325), (.1, .07, .035), TS, seg=14); p.fuseau((-.07, .475, -.352), (.07, .475, -.352), .005, .005, OR, seg=5); p.boule((.05, .465, -.36), (.007, .016, .006), OR, seg=6, lat=4); L = [(x, .59 + .055 * cos(x * 620), -.33 + abs(x) * .2) for x in (-.13, -.08, 0, .08, .13)]; [p.fuseau(L[i], L[i + 1], .005, .005, TS, seg=5) for i in range(4)]
    p.fuseau((-.03, .67, -.25), (-.025, .715, -.25), .009, .009, TS, seg=6); p.fuseau((.03, .67, -.25), (.025, .715, -.25), .009, .009, TS, seg=6); p.fuseau((-.026, .713, -.25), (.026, .713, -.25), .009, .009, TS, seg=6); bretelles(p, TS); [p.boule((s * .14, .44, -.25), (.032, .06, .05), TS, seg=9) for s in (1, -1)]; p.rouleau((-.15, .5, -.25), .024, .11, '#8fd8ff', seg=10); p.rouleau((-.15, .565, -.25), .018, .024, BLANC, seg=9)
    p.boule((0, .585, -.337), (.032, .032, .008), CREME, [-8, 0, 0], seg=12, lat=4); [p.lame((0, .585, -.344), (sin(a), cos(a), 0), .023, .011, '#3fa37a', (0, 0, -1), .004, seg=5, profil=[[-1, .2], [.2, 1], [1, .3]]) for a in (45, 135, 225, 315)]; p.bras = None
@piece('papillon', 'accessoire', 'Nœud papillon')
def _(p):
    p.bras = False; p.tour((0, .712, -.004), (.122, .012, .116), TS, ANNEAU, seg=16)
    for s in (1, -1): p.lame((0, .7, .137), (s, .04, -.05), .095, .046, T, (0, -.2, 1), .022, profil=[[-1, .3], [.1, .72], [.8, 1], [1, .85]], seg=8); p.lame((s * .01, .7, .145), (s, 0, -.05), .06, .014, TS, (0, -.2, 1), .018, seg=6); [p.boule((s * x, y, .158), .0065, BLANC, seg=6, lat=3) for x, y in ((.055, .722), (.075, .69), (.05, .682))]
    p.boule((0, .7, .148), (.018, .023, .018), TS, seg=9); p.bras = None
@piece('medaillon', 'accessoire', 'Médaillon')
def _(p):
    p.bras = False; [p.boule(autour(a, .118, .712 - .075 * (1 + cos(a)) / 2, .124 + .052 * (1 + cos(a)) / 2), .0105, OR, seg=6, lat=4) for a in range(-110, 111, 14)]; p.boule((0, .592, .19), (.043, .047, .013), OR, [-3, 0, 0], seg=16, lat=6); p.boule((0, .592, .199), (.029, .033, .012), T, [-3, 0, 0], seg=12, lat=6); p.boule((-.009, .604, .211), (.008, .01, .003), BLANC, seg=6, lat=3); [p.boule((sin(a) * .037, .592 + cos(a) * .041, .202), .0062, '#fff3c4', seg=5, lat=3) for a in range(0, 360, 45)]; p.bras = None
@piece('sacoche', 'accessoire', 'Sacoche')
def _(p):
    p.bras = False; P = [(-.12, .715, -.01), (-.105, .665, .125), (0, .55, .182), (.11, .44, .166), (.205, .37, .08)]; Q = [(-.12, .715, -.01), (-.09, .64, -.145), (.03, .5, -.176), (.14, .4, -.14), (.205, .37, -.02)]; [[p.fuseau(L[i], L[i + 1], .013, .013, TS, seg=6, bouts=False) for i in range(4)] for L in (P, Q)]; p.boite((-.03, .583, .187), (.018, .015, .006), OR, [0, 0, 45])
    p.tour((.24, .285, .03), (.042, .085, .105), T, [[-1, .8], [-.8, .97], [.5, 1], [.9, .92], [1, .75]], [0, 0, 4], seg=12); p.tour((.252, .32, .03), (.04, .05, .106), TS, [[-1, .55], [-.7, .92], [.4, 1.03], [1, .85]], [0, 0, 4], seg=12); [p.boite((.29, .3, z), (.006, .04, .01), CUIR, [0, 0, 4]) for z in (-.015, .075)]; [p.boite((.296, .28, z), (.006, .012, .013), OR, [0, 0, 4]) for z in (-.015, .075)]; p.boite((.275, .235, .03), (.012, .03, .06), TS, [0, 0, -6]); p.bras = None
