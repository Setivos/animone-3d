"""Les tenues de la Place des Jeux (idée 6 choisie par steve, 2026-12-23) : elles ne se vendent pas, on les échange contre des tickets à l'échoppe
(« lots » de contenu/jeux3d.json, atelier → Place des Jeux). Lu par tools/personnages3d.py : python3 tools/personnages3d.py"""
import personnages3d
from detail3d import Boule, plus
from personnages3d import T, TS, TC, BLANC, CREME, OR, ENCRE, autour, buste, manches, bras, main, ourlet_manche
from personnages3d_base import ANNEAU, DOME, sin, cos

CORAIL, MIEL, MENTHE, CIEL = '#f47a62', '#ffd45e', '#8fd0a8', '#8fc8f0'


def piece(id, partie, nom, conseil, **k): return personnages3d.piece(id, partie, nom, verrou=True, conseil=conseil, **k)


@piece('couronne-fete', 'chapeau', 'Couronne de la fête', '#f47a62', couvre=1.12)
def _(p):
    p.tour((0, 1.25, -.01), (.225, .055, .22), T, [[-1, .98], [-.7, 1.03], [.5, 1.0], [1, 1.05]], [-4, 0, 0], seg=20); p.tour((0, 1.202, -.006), (.236, .016, .231), MIEL, ANNEAU, [-4, 0, 0], seg=20)
    for i in range(6):
        a = i * 60; x, z = sin(a) * .228, cos(a) * .222 - .01; c = (MIEL, MENTHE, CIEL)[i % 3]
        p.lame((x, 1.27, z), (sin(a) * .14, 1, cos(a) * .14), .15, .075, T, (sin(a), 0, cos(a)), .02, profil=[[-1, 1], [-.3, .82], [1, 0]]); p.boule((x * 1.1, 1.43, z * 1.1), .031, c, seg=9, lat=6); p.boule((x * 1.04, 1.265, z * 1.04), (.024, .024, .012), c, [0, a, 0], seg=8, lat=5)
    p.etoile((0, 1.3, .245), .05, BLANC, .014)
@piece('toque-chef', 'chapeau', 'Toque de cuisine', '#ffffff', couvre=1.08)
def _(p):
    p.tour((0, 1.15, -.02), (.3, .085, .29), T, [[-1, 1.02], [-.6, 1], [.6, .97], [1, .96]], [-5, 0, 0], seg=22); p.tour((0, 1.095, -.014), (.312, .02, .302), CORAIL, ANNEAU, [-5, 0, 0], seg=22)
    p.boule((0, 1.36, -.045), (.29, .15, .28), T, seg=16, lat=8); [p.boule((sin(a) * .235, 1.335 + .02 * (i % 2), cos(a) * .225 - .045), (.125, .115, .12), (T, TC)[i % 2], seg=10, lat=6) for i, a in enumerate(range(0, 360, 45))]
    p.boule((0, 1.16, .272), (.045, .04, .014), CORAIL, [-10, 0, 0], seg=10, lat=5); p.boule((-.028, 1.178, .276), (.026, .026, .012), CORAIL, seg=8, lat=5); p.boule((.028, 1.178, .276), (.026, .026, .012), CORAIL, seg=8, lat=5)
@piece('tablier-chef', 'haut', 'Tablier de chef', '#f4f1ee')
def _(p):
    buste(p, T, 1.08); manches(p, T, 1.2, CORAIL); p.tour((0, .725, -.004), (.118, .026, .112), CORAIL, [[-1, 1.02], [0, 1.08], [1, .95]], seg=16)
    p.boule((0, .5, .118), (.128, .17, .088), CORAIL, seg=14, lat=8); p.tour((0, .3, 0), (.205, .075, .19), CORAIL, [[-1, 1.05], [0, 1], [1, .93]], seg=20); p.bandeau(.385, .2, .028, CREME, .18, 18)
    p.boite((0, .33, .196), (.075, .04, .01), CREME, [-8, 0, 0]); p.boule((-.014, .335, .208), (.018, .016, .006), CORAIL, seg=8, lat=4); p.boule((.014, .335, .208), (.018, .016, .006), CORAIL, seg=8, lat=4); p.boule((0, .32, .208), (.013, .014, .006), CORAIL, seg=8, lat=4)
    [p.fuseau((s * .075, .725, .06), (s * .085, .62, .15), .013, .013, CREME, seg=6) for s in (1, -1)]; [p.lame((0, .385, -.18), (s, .25, -.2), .12, .042, CREME, (0, 0, -1), .02) for s in (1, -1)]; [p.lame((0, .385, -.18), (s * .3, -1, -.4), .16, .028, CREME, (0, 0, -1), .012) for s in (1, -1)]
@piece('sweat-fete', 'haut', 'Sweat de la fête', '#8fc8f0')
def _(p):
    p.tour((0, .488, 0), (.218, .203, .194), T, [[-1, .84], [-.82, .97], [-.3, 1.03], [.2, .98], [.55, .91], [.82, .72], [1, .5]], seg=18); p.bandeau(.3, .19, .042, CORAIL, .17); manches(p, T, 1.45, CORAIL, True, .054); p.tour((0, .735, -.004), (.114, .032, .11), CORAIL, [[-1, 1.08], [0, 1.1], [1, .95]], seg=16)
    p.boule((0, .52, .192), (.075, .07, .012), CREME, seg=14, lat=5); p.etoile((0, .52, .205), .055, MIEL, .012)
    for i in range(7): a = -72 + i * 24; q = autour(a, .2, .632 - .02 * cos(i * 60) + .012, .176); p.lame(q, (0, -1, 0), .052, .024, (CORAIL, MIEL, MENTHE)[i % 3], (sin(a), 0, cos(a)), .008, seg=5, profil=[[-1, 1], [1, 0]])
    p.etoile((0, .55, -.19), .07, MIEL, .012)
@piece('rosette-fete', 'accessoire', 'Rosette du champion', '#f47a62')
def _(p):
    c = (.085, .6, .178); [p.lame(plus(c, (s * .012, -.015, -.004)), (s * .3, -1, .05), .115, .021, (T, TC)[s > 0], (.2, 0, 1), .008, seg=5, profil=[[-1, .8], [1, 1]]) for s in (1, -1)]
    [p.boule(plus(c, (sin(a) * .036, cos(a) * .036, 0)), (.017, .017, .009), (T, BLANC)[i % 2], seg=7, lat=4) for i, a in enumerate(range(0, 360, 36))]; p.boule(plus(c, (0, 0, .006)), (.032, .032, .012), MIEL, seg=12, lat=5); p.etoile(plus(c, (0, 0, .019)), .022, BLANC, .006)
