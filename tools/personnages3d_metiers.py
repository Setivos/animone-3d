"""Les tenues des métiers et deux coiffures de plus (demande de steve, 2026-12-24 : des habitants qui ne se ressemblent plus) : infirmières, savants,
marchands, forgerons, chefs de gare… Le héros peut les acheter aussi. Qui porte quoi : tools/habitants3d.py.
Lu par tools/personnages3d.py : python3 tools/personnages3d.py"""
import personnages3d
from detail3d import plus
from personnages3d import T, TS, TC, TV, BLANC, CREME, CUIR, OR, ENCRE, GRIS, autour, buste, manches, bras, main, calotte, ourlet_manche, avantbras_nu
from personnages3d_base import ANNEAU, DOME, DEVANT, sin, cos, col, franges, nuque, jupon, tirees
from personnages3d_evenements import coeur

ROSE = '#f47a8a'


def piece(id, partie, nom, prix, conseil, **k): return personnages3d.piece(id, partie, nom, prix=prix, verrou=True, conseil=conseil, **k)


# ================================================================ deux coiffures
@personnages3d.piece('tresses', 'cheveux', 'Deux tresses')
def _(p):
    calotte(p); franges(p, DEVANT[:4]); tirees(p, [(s * (180 - x), -16, s * 92, -6) for s in (1, -1) for x in (10, 40, 66)], .085)
    for s in (1, -1):
        P = [(s * (.3 + .012 * k), .95 - .072 * k, .02 + .026 * k) for k in range(5)]
        for k, q in enumerate(P): r = .062 - .006 * k; [p.boule(plus(q, (s * d * r * .42, 0, .004 * d)), (r * .72, r * .86, r * .74), c, [0, 0, s * d * 32], seg=8, lat=5) for d, c in ((1, T), (-1, TV))]
        e = P[-1]; p.rouleau(plus(e, (0, -.048, .006)), .026, .024, ROSE, seg=9); p.lame(plus(e, (0, -.05, .006)), (0, -1, .1), .085, .034, TS, ep=.03, profil=[[-1, .5], [-.2, 1], [1, 0]])
@personnages3d.piece('coupe-bol', 'cheveux', 'Au bol')
def _(p):
    calotte(p); nuque(p, -10, .085, c=(T, TV)); p.meche(64, 34, 70, -2, .06, T, mir=True)
    [p.meche(a * .55, 76, a, 12, .058, (T, TV)[i % 2], .036) for i, a in enumerate((-54, -36, -18, 0, 18, 36, 54))]

# ================================================================ les hauts
@piece('blouse-soin', 'haut', 'Blouse d\'infirmière', 900, '#ffc4d6', couvre=.19)
def _(p):
    buste(p, T, 1.07); jupon(p, .17, .25, .26, T, BLANC, 0); bras(p, T, 1.27, True, False); ourlet_manche(p, BLANC, .069, .575); avantbras_nu(p)
    p.boule((0, .47, .1), (.145, .2, .098), BLANC, seg=16, lat=9); p.tour((0, .29, .02), (.2, .105, .2), BLANC, [[-1, 1.04], [-.2, .93], [1, .8]], seg=18); p.bandeau(.405, .182, .03, TS, .162, 18)
    [p.lame((s * .02, .725, .118), (s * 1, -.45, .1), .1, .042, BLANC, (0, .4, 1), .014, profil=[[-1, .5], [.1, 1], [.8, .8], [1, .3]]) for s in (1, -1)]; coeur(p, (.055, .575, .197), .03, ROSE)
    [p.boite((s * .1, .3, .2), (.036, .03, .007), TC, [-10, s * 24, 0]) for s in (1, -1)]; [p.lame((0, .405, -.17), (s, .25, -.2), .11, .04, BLANC, (0, 0, -1), .018) for s in (1, -1)]
@piece('blouse-savant', 'haut', 'Blouse de savant', 900, '#5a8ab8', couvre=.2)
def _(p):
    B2 = '#e2e6ee'; buste(p, BLANC, 1.13, .51, .2); p.boule((0, .55, .12), (.07, .15, .072), T, seg=12, lat=8); p.lame((0, .69, .168), (0, -1, .14), .19, .022, TS, ep=.012, profil=[[-1, .5], [.6, 1], [1, 0]]); p.boule((0, .69, .17), .017, TS, seg=7, lat=5)
    p.tour((0, .285, -.004), (.225, .105, .206), BLANC, [[-1, 1.03], [0, .97], [1, .9]], seg=18); p.boite((0, .29, .203), (.004, .1, .006), B2); manches(p, BLANC, 1.27, B2)
    [p.lame((s * .068, .72, .118), (-s * .18, -1, .32), .24, .044, B2, (s * .25, 0, 1), .014, profil=[[-1, .5], [-.35, 1], [-.2, .72], [1, .1]]) for s in (1, -1)]; [p.bouton(.016, y, z, GRIS, .01) for y, z in ((.43, .186), (.37, .2), (.31, .21))]
    p.bras = False; [p.boite((s * .125, .315, .163), (.036, .032, .008), B2, [0, s * 36, 0]) for s in (1, -1)]; p.boite((.115, .56, .15), (.026, .026, .007), B2, [0, 34, 0]); [p.fuseau((.105 + d, .56, .16), (.105 + d, .605, .157), .005, .005, c, seg=5) for d, c in ((0, '#e5544b'), (.018, '#4f8fe8'))]; p.bras = None
@piece('tablier-cuir', 'haut', 'Tablier d\'artisan', 700, '#d8643a')
def _(p):
    C2 = '#6b4426'; buste(p, T, 1.1); col(p, TS); bras(p, T, 1.27, True, False); ourlet_manche(p, TV, .07, .57); avantbras_nu(p); p.boule((0, .475, .104), (.15, .195, .098), CUIR, seg=16, lat=9); p.tour((0, .315, .012), (.196, .09, .19), CUIR, [[-1, 1.06], [0, 1], [1, .94]], seg=18)
    p.bandeau(.4, .195, .034, C2, .178, 18); p.boite((0, .4, .19), (.026, .022, .008), OR); p.boite((0, .57, .2), (.05, .03, .006), C2, [-6, 0, 0]); p.fuseau((.02, .58, .21), (.024, .64, .2), .008, .008, GRIS, seg=6); p.fuseau((-.018, .58, .21), (-.022, .625, .204), .01, .007, OR, seg=6)
    [p.fuseau((s * .075, .725, .06), (s * .085, .63, .155), .013, .013, C2, seg=6) for s in (1, -1)]; [p.boite((s * .105, .32, .172), (.036, .034, .008), C2, [0, s * 26, 0]) for s in (1, -1)]
@piece('tablier-boutique', 'haut', 'Tablier de marchand', 700, '#4f9d6a')
def _(p):
    buste(p, CREME, 1.09); manches(p, CREME, 1.22, TS); p.boule((0, .47, .104), (.148, .2, .097), T, seg=16, lat=9); p.tour((0, .3, .012), (.205, .08, .195), T, [[-1, 1.05], [0, 1], [1, .92]], seg=18); p.bandeau(.392, .192, .026, TS, .175, 18)
    [p.lame((s * .02, .722, .12), (s, -.5, .1), .085, .038, BLANC, (0, .4, 1), .013, profil=[[-1, .5], [.2, 1], [1, .3]]) for s in (1, -1)]; p.boule((0, .69, .158), (.014, .014, .01), TS, seg=8)
    [p.fuseau((s * .078, .72, .07), (s * .085, .62, .155), .012, .012, TS, seg=6) for s in (1, -1)]; p.boite((0, .32, .208), (.07, .035, .008), TS, [-6, 0, 0]); p.boite((0, .354, .206), (.07, .005, .01), CREME, [-6, 0, 0])
    [p.lame((0, .545, .203), (s * .8, 1, 0), .045, .018, TC, ep=.006, seg=6, profil=[[-1, .2], [.1, 1], [1, 0]]) for s in (1, -1)]; [p.lame((0, .392, -.176), (s, .25, -.2), .11, .036, TS, (0, 0, -1), .018) for s in (1, -1)]
@piece('gilet-costume', 'haut', 'Gilet de costume', 1100, '#6a4a7a')
def _(p):
    buste(p, BLANC, 1.06); manches(p, BLANC, 1.2, CREME); p.tour((0, .485, 0), (.205, .165, .18), T, [[-1, .92], [-.6, .98], [-.1, .9], [.4, .97], [.8, .94], [1, .8]], seg=18)
    p.boule((0, .625, .135), (.052, .085, .05), BLANC, seg=10, lat=7); [p.lame((s * .06, .72, .1), (-s * .24, -1, .42), .2, .034, TS, (s * .25, 0, 1), .014, profil=[[-1, .6], [-.2, 1], [1, .1]]) for s in (1, -1)]; [p.lame((s * .015, .725, .118), (s, -.55, .15), .07, .032, BLANC, (0, .4, 1), .012, profil=[[-1, .5], [.2, 1], [1, .2]]) for s in (1, -1)]
    p.lame((0, .7, .165), (0, -1, .1), .12, .022, OR, ep=.012, profil=[[-1, .5], [.6, 1], [1, 0]]); p.boule((0, .7, .166), .016, OR, seg=7, lat=5); [p.bouton(0, y, .186, OR, .01) for y in (.5, .45, .4)]; [p.boite((s * .1, .4, .155), (.032, .008, .008), TS, [0, s * 32, s * 6]) for s in (1, -1)]
    L = [(.02, .45, .19), (.06, .425, .19), (.1, .41, .172)]; [p.fuseau(L[i], L[i + 1], .005, .005, OR, seg=5) for i in range(2)]
@piece('pull-torsade', 'haut', 'Pull torsadé', 800, '#e8c8a0')
def _(p):
    p.tour((0, .49, 0), (.21, .2, .186), T, [[-1, .86], [-.82, .97], [-.3, 1.01], [.2, .98], [.55, .92], [.82, .73], [1, .5]], seg=18); p.bandeau(.303, .186, .044, TS, .167); manches(p, T, 1.42, TS, True, .053)
    p.tour((0, .738, -.004), (.112, .036, .108), TV, [[-1, 1.1], [-.2, 1.14], [.5, 1.08], [1, .94]], seg=16)
    for x, n in ((0, 6), (.082, 5), (-.082, 5)): [p.boule((x + (.012 if k % 2 else -.012), .365 + k * .052, .184 - abs(x) * .3 - max(0, k - 3) * .009), (.026, .036, .013), TV, [0, x * 300, 30 if k % 2 else -30], seg=7, lat=4) for k in range(n)]

# ================================================================ les chapeaux
@piece('coiffe-soin', 'chapeau', 'Coiffe d\'infirmière', 400, '#ffffff')
def _(p):
    p.tour((0, 1.285, -.01), (.17, .052, .13), T, [[-1, .86], [.4, 1], [1, .92]], [-14, 0, 0], seg=16); p.tour((0, 1.245, .0), (.165, .012, .13), ROSE, ANNEAU, [-14, 0, 0], seg=16); coeur(p, (0, 1.29, .128), .03, ROSE)
@piece('beret', 'chapeau', 'Béret', 500, '#c8504a', couvre=1.13)
def _(p):
    p.tour((-.03, 1.235, -.035), (.36, .085, .345), T, [[-1, .82], [-.6, .97], [-.1, 1], [.4, .86], [.8, .5], [1, 0]], [-8, 0, 9], seg=22); p.tour((0, 1.155, -.02), (.31, .026, .3), TS, ANNEAU, [-8, 0, 3], seg=20); p.fuseau((-.045, 1.315, -.045), (-.04, 1.355, -.05), .012, .009, TS, seg=6)
@piece('foulard', 'chapeau', 'Foulard noué', 400, '#e8785a', couvre=1.1)
def _(p):
    p.tour((0, 1.2, -.035), (.334, .15, .322), T, DOME, [-10, 0, 0], seg=20); p.tour((0, 1.08, -.03), (.34, .026, .33), TS, ANNEAU, [-10, 0, 0], seg=20); p.boule((0, 1.04, -.36), (.045, .035, .032), TS, seg=9)
    [p.lame((s * .02, 1.03, -.36), (s * .5, -1, -.25), .17, .05, T, (0, .2, -1), .016, profil=[[-1, .4], [.2, 1], [1, .1]]) for s in (1, -1)]
    for i, (a, y) in enumerate(((0, 1.2), (48, 1.17), (-48, 1.17), (100, 1.2), (-100, 1.2), (150, 1.19), (-150, 1.19), (24, 1.285), (-70, 1.28), (110, 1.3))): r = .334 * (1, .93, .78)[0 if y < 1.21 else 1 if y < 1.27 else 2]; p.boule((sin(a) * r, y, cos(a) * r * .965 - .035), (.02, .02, .014), CREME, [0, a, 0], seg=8, lat=4)
@piece('kepi', 'chapeau', 'Képi de chef de gare', 700, '#3a4a7a', couvre=1.1)
def _(p):
    p.tour((0, 1.2, -.025), (.33, .105, .318), T, [[-1, .98], [.2, 1], [.8, 1.06], [1, 1.02]], [-5, 0, 0], seg=22); p.tour((0, 1.305, -.034), (.34, .012, .328), TS, ANNEAU, [-5, 0, 0], seg=22); p.tour((0, 1.13, -.02), (.336, .026, .324), '#e5544b', ANNEAU, [-5, 0, 0], seg=22); p.tour((0, 1.158, -.022), (.338, .008, .326), OR, ANNEAU, [-5, 0, 0], seg=22)
    p.tour((0, 1.095, .27), (.2, .014, .14), ENCRE, [[-1, .92], [0, 1], [1, .9]], [14, 0, 0], seg=18); p.boule((0, 1.225, .305), (.042, .042, .012), OR, [-6, 0, 0], seg=12, lat=5); p.etoile((0, 1.225, .32), .024, BLANC, .006)

# ================================================================ d'autres tenues, pour varier (steve : « n'hésite pas à créer de nouvelles tenues, accessoires, couleurs »)
@personnages3d.piece('natte', 'cheveux', 'Natte sur l\'épaule')
def _(p):
    calotte(p); franges(p, ((-14, 76, 30, 14, .064, TV), (-22, 72, 52, 6, .06, T), (-34, 66, -54, 8, .06, T))); tirees(p, [(a, -18, 118, -16) for a in (190, 215, 240, 262)], .085); tirees(p, [(a, 40, 112, -14) for a in (80, 130, 170, 215, 270)], .09)
    P = [(.24, .86, -.1), (.262, .8, -.02), (.25, .735, .06), (.225, .67, .12), (.2, .6, .155), (.182, .53, .172)]
    for k, q in enumerate(P): r = .074 - .006 * k; [p.boule(plus(q, (d * r * .42, 0, .004 * d)), (r * .74, r * .84, r * .74), c, [0, 0, d * 32], seg=8, lat=5) for d, c in ((1, T), (-1, TV))]
    p.rouleau((.176, .482, .18), .03, .026, ROSE, seg=9); p.lame((.176, .48, .18), (-.1, -1, .1), .09, .036, TS, ep=.03, profil=[[-1, .5], [-.2, 1], [1, 0]])
@personnages3d.piece('ondules', 'cheveux', 'Longs et ondulés')
def _(p):
    calotte(p); franges(p, ((2, 76, 40, 16, .066, TV), (-4, 76, -44, 14, .066, T), (26, 70, 62, 2, .064, T), (-30, 70, -64, 2, .064, TV)))
    for i in range(9):
        a = 68 + i * 28; r = .3
        for k in range(4): q = autour(a, r + .018 * (k % 2) + .012 * k, .96 - .1 * k, (r + .018 * (k % 2)) * .84); p.boule((q[0], q[1], q[2] - .05), (.078 - .006 * k, .078, .062), (T, TV, TS)[(i + k) % 3], [0, a, 14 if k % 2 else -14], seg=8, lat=5)
@piece('combinaison', 'haut', 'Combinaison de travail', 900, '#4a7ab0')
def _(p):
    buste(p, T, 1.11); p.tour((0, .325, 0), (.196, .075, .178), T, [[-1, .84], [-.4, 1], [1, .95]], seg=18); manches(p, T, 1.27, OR); p.boite((0, .5, .181), (.006, .19, .006), GRIS); p.boule((0, .665, .172), (.012, .02, .008), OR, seg=7, lat=4); p.bandeau(.395, .196, .034, CUIR, .178, 18); p.boite((0, .395, .19), (.026, .022, .008), OR)
    [p.lame((s * .02, .728, .118), (s, -.5, .1), .1, .042, TS, (0, .4, 1), .014, profil=[[-1, .5], [.2, 1], [1, .3]]) for s in (1, -1)]; [p.boite((s * .1, .57, .157), (.036, .03, .008), TS, [0, s * 28, 0]) for s in (1, -1)]; p.boule((.1, .57, .17), (.017, .017, .006), OR, seg=9, lat=4)
    p.fuseau((-.17, .36, .1), (-.175, .25, .11), .012, .01, GRIS, seg=6); p.boule((-.17, .37, .1), (.026, .02, .012), GRIS, seg=8, lat=5); p.etoile((0, .55, -.18), .05, OR, .01)
@piece('armure', 'haut', 'Armure légère', 1800, '#6a8ad0')
def _(p):
    A, A2 = '#d4dae6', '#a8b2c6'; buste(p, T, 1.08); manches(p, T, 1.2, A2, True, .058); p.boule((0, .555, .04), (.186, .155, .155), A, seg=18, lat=9); p.lame((0, .68, .19), (0, -1, .02), .24, .02, A2, ep=.012); p.tour((0, .3, 0), (.24, .1, .22), T, [[-1, 1], [0, .9], [1, .78]], seg=20); p.bandeau(.21, .245, .02, OR, .225, 20)
    p.bandeau(.4, .2, .04, CUIR, .182, 18); p.boule((0, .4, .188), (.032, .032, .01), OR, seg=12); [p.lame((s * .13, .385, .13), (s * .25, -1, .3), .15, .06, A, (s * .6, 0, 1), .016, profil=[[-1, .8], [.3, 1], [1, .3]]) for s in (1, -1)]
    p.bras = True; p.boule((.2, .665, 0), (.094, .06, .092), A, [0, 0, -14], True, seg=12); p.boule((.215, .63, 0), (.085, .03, .084), A2, [0, 0, -14], True, seg=12); p.bras = None; p.tour((0, .733, -.004), (.124, .03, .118), A2, [[-1, 1], [0, 1.06], [1, .96]], seg=16); p.etoile((0, .57, .203), .04, OR, .008)
@piece('robe-longue', 'haut', 'Robe longue brodée', 1200, '#c86a8a', couvre=.1)
def _(p):
    buste(p, T, 1.07); jupon(p, .06, .262, .37, T, OR, 8); p.tour((0, .125, 0), (.254, .016, .241), CREME, ANNEAU, seg=22); p.bandeau(.42, .177, .04, OR, .155); manches(p, T, 1.24, CREME); p.lame((0, .72, .13), (0, -1, .22), .2, .05, CREME, ep=.012, profil=[[-1, 1], [0, .8], [1, .1]])
    [p.fleur(autour(a, .245, .17, .232), .03, CREME, OR, autour(a, 1, .25)) for a in range(20, 380, 60)]; col(p, CREME, .718, .118, .014)
@piece('pelerine', 'haut', 'Pèlerine à boutons', 1300, '#7a5ab0')
def _(p):
    buste(p, TC, 1.07); manches(p, TC, 1.2, TS); p.bras = False; p.tour((0, .6, -.006), (.285, .135, .225), T, [[-1, 1], [-.88, 1.0], [-.2, .93], [.45, .7], [.85, .45], [1, .4]], seg=22); p.tour((0, .47, -.006), (.288, .014, .228), OR, ANNEAU, seg=22); p.tour((0, .738, -.006), (.128, .03, .122), TS, [[-1, 1], [0, 1.08], [1, .96]], seg=16)
    [p.bouton(0, y, z, OR, .013) for y, z in ((.68, .152), (.61, .2), (.54, .222))]; p.bras = None; p.bandeau(.34, .19, .034, TS, .168)
@piece('fleur-cheveux', 'chapeau', 'Fleur dans les cheveux', 300, '#ff9fb8')
def _(p): n = (.75, .25, .6); p.fleur((.262, 1.17, .17), .1, T, OR, n, 6); p.fleur((.31, 1.075, .125), .062, TC, OR, n); [p.lame((.285, 1.12, .13), d, .1, .034, '#6fae6a', n, .01) for d in ((.3, -.6, -.5), (-.1, .9, -.5))]
@piece('foulard-cou', 'accessoire', 'Foulard autour du cou', 300, '#e5544b')
def _(p):
    p.bras = False; p.tour((0, .735, 0), (.142, .036, .136), T, [[-1, .86], [-.3, 1.05], [.4, 1], [1, .8]], [6, 0, 0], seg=16); p.lame((0, .735, .125), (0, -1, .34), .17, .11, T, ep=.016, profil=[[-1, .95], [-.5, .8], [1, 0]]); [p.boule((x, y, z), .009, CREME, seg=6, lat=4) for x, y, z in ((0, .69, .163), (.045, .7, .152), (-.045, .7, .152), (0, .64, .18))]
    p.boule((0, .73, -.14), (.03, .025, .025), TS, seg=8, lat=5); [p.lame((0, .725, -.145), (s * .7, -1, -.3), .1, .03, T, (0, 0, -1), .012) for s in (1, -1)]; p.bras = None
@piece('collier-perles', 'accessoire', 'Collier de perles', 400, '#8fd8e8')
def _(p): p.bras = False; [p.boule(autour(a, .122, .712 - .04 * (1 + cos(a)) / 2, .126 + .044 * (1 + cos(a)) / 2), .0185 if i % 3 else .023, (T, TC, CREME)[i % 3], seg=8, lat=5) for i, a in enumerate(range(-120, 121, 15))]; p.bras = None
