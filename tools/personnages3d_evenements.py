"""Les tenues des événements en ligne (idée 5 choisie par steve, 2026-12-23) : elles ne se vendent pas, on les gagne pendant l'événement (récompenses
et échoppe de contenu/evenements3d.json, atelier → Événements en ligne). Lu par tools/personnages3d.py : python3 tools/personnages3d.py"""
import personnages3d
from detail3d import plus
from personnages3d import T, TS, TV, BLANC, CREME, OR, ENCRE, autour
from personnages3d_base import ANNEAU, DOME, sin, cos

ARC = [(sin(a) * .35, 1.02 + cos(a) * .322, .03) for a in range(-98, 99, 14)]
COEUR = [[-1, 0], [-.55, .55], [0, .95], [.5, 1], [.85, .72], [1, .3]]


def piece(id, partie, nom, conseil, **k): return personnages3d.piece(id, partie, nom, verrou=True, conseil=conseil, **k)
def serretete(p, c): [p.fuseau(ARC[i], ARC[i + 1], .017, .017, c, seg=6, bouts=i in (0, 13)) for i in range(14)]
def coeur(p, q, r, c):
    x, y, z = q
    for s in (1, -1): p.boule((x + s * r * .4, y + r * .3, z), (r * .55, r * .78, r * .36), c, [0, 0, -s * 38], seg=9, lat=6)


@piece('oreilles-lapin', 'chapeau', 'Oreilles de lapin', '#fff3ec')
def _(p):
    serretete(p, TS); P = [[-1, .55], [-.5, .9], [.1, 1], [.65, .78], [1, 0]]
    d = (.16, 1, -.02); p.lame((.13, 1.32, .02), d, .4, .088, T, (0, 0, 1), .05, profil=P, seg=9); p.lame((.137, 1.36, .05), d, .3, .05, '#ff9fc4', (0, 0, 1), .026, profil=P, seg=8)
    p.lame((-.13, 1.32, .02), (-.2, 1, 0), .22, .085, T, (0, 0, 1), .05, profil=[[-1, .6], [0, .95], [1, .9]], seg=9); p.lame((-.17, 1.5, .03), (-.85, .1, .5), .2, .084, T, (0, 1, .5), .045, profil=[[-1, .85], [0, 1], [1, 0]], seg=9)       # l'oreille qui retombe
    p.lame((-.137, 1.36, .05), (-.2, 1, 0), .15, .048, '#ff9fc4', (0, 0, 1), .026, profil=[[-1, .7], [0, 1], [1, .8]], seg=8)
    for q, c in (((.27, 1.23, .07), '#8fc8f0'), ((.31, 1.16, .07), '#ffd45e'), ((.22, 1.285, .07), '#ff9fb8')): p.boule(q, (.032, .042, .032), c, [0, 0, -30], seg=8, lat=6)
@piece('chapeau-fantome', 'chapeau', 'Bonnet fantôme', '#fbf6ff', couvre=1.08)
def _(p):
    p.tour((0, 1.22, -.02), (.345, .17, .335), T, DOME, [-4, 0, 0], seg=20); [p.boule(autour(a, .335, 1.09, .325), (.062, .045, .062), T, seg=8, lat=5) for a in range(0, 360, 30)]
    p.boule((.03, 1.42, -.04), (.11, .1, .1), T, seg=11, lat=7); p.boule((.1, 1.49, -.06), (.06, .055, .055), T, seg=9, lat=6); p.boule((.155, 1.5, -.07), .032, T, seg=8, lat=5)
    [p.boule((s * .1, 1.24, .29), (.034, .046, .018), ENCRE, [-12, 0, 0], seg=9, lat=6) for s in (1, -1)]; [p.boule((s * .1 - .012, 1.26, .305), .011, BLANC, seg=6, lat=4) for s in (1, -1)]
    [p.boule((s * .17, 1.19, .275), (.034, .02, .014), '#ff9fb8', [-12, s * 24, 0], seg=8, lat=5) for s in (1, -1)]; p.boule((0, 1.2, .312), (.022, .028, .012), ENCRE, [-12, 0, 0], seg=8, lat=5)
    [p.boule((s * .355, 1.2, .06), (.045, .08, .05), T, [0, 0, s * 40], seg=8, lat=6) for s in (1, -1)]
@piece('bonnet-lutin', 'chapeau', 'Bonnet de lutin', '#5da06a', couvre=1.08)
def _(p):
    p.tour((0, 1.2, -.02), (.335, .13, .325), T, DOME, [-4, 0, 0], seg=20); p.tour((0, 1.105, -.015), (.35, .042, .34), '#e0525a', ANNEAU, [-4, 0, 0], seg=20)
    for i in range(12): a = i * 30; q = autour(a, .352, 1.075, .342); p.lame(q, (sin(a) * .25, -1, cos(a) * .25), .055, .05, ('#e0525a', CREME)[i % 2], (sin(a), 0, cos(a)), .012, profil=[[-1, 1], [1, 0]], seg=5); p.boule((q[0] * 1.07, q[1] - .055, q[2] * 1.07), .015, OR, seg=6, lat=4)
    P = [(0, 1.3, -.03), (.03, 1.42, -.05), (.09, 1.52, -.07), (.17, 1.57, -.08), (.25, 1.55, -.085), (.3, 1.48, -.085)]; R = (.19, .145, .1, .07, .045, .03)
    [p.fuseau(P[i], P[i + 1], R[i], R[i + 1], (T, TV)[i % 2], seg=12) for i in range(5)]; p.boule((.31, 1.43, -.085), .04, OR, seg=10, lat=7); p.boule((.31, 1.405, -.06), .012, ENCRE, seg=6, lat=4)
    [p.lame((s * .33, 1.04, -.01), (s, .35, 0), .19, .062, '#f7cfae', (0, 0, 1), .03, profil=[[-1, .8], [-.3, 1], [1, 0]], seg=8) for s in (1, -1)]
@piece('couronne-etoiles', 'chapeau', 'Couronne d\'étoiles', '#ffd45e')
def _(p):
    p.tour((0, 1.22, -.01), (.262, .014, .255), T, ANNEAU, [-6, 0, 0], seg=22); p.tour((0, 1.245, -.012), (.25, .008, .243), CREME, ANNEAU, [-6, 0, 0], seg=22)
    for i in range(9):
        a = (i - 4) * 40; x, z = sin(a) * .262, cos(a) * .255 - .01; h = (.13, .075, .1, .06, .09)[abs(i - 4)]; y = 1.22 + .027 * cos(a); p.fuseau((x, y, z), (x * 1.04, y + h, z * 1.04), .009, .007, T, seg=5); q = (x * 1.05, y + h + .02, z * 1.05); r = (.062, .036, .046, .032, .04)[abs(i - 4)]
        [p.lame(q, (cos(a) * sin(k * 72), cos(k * 72), -sin(a) * sin(k * 72)), r, r * .4, T, (sin(a), 0, cos(a)), .012, profil=[[-1, 1], [1, 0]], seg=5) for k in range(5)]; p.boule(q, r * .36, CREME, seg=7, lat=5, lum=.7)
@piece('serre-tete-coeurs', 'chapeau', 'Serre-tête à cœurs', '#ff7ba2')
def _(p):
    serretete(p, TS)
    for s in (1, -1):
        A = [(s * .12, 1.33, .03), (s * .15, 1.42, .035), (s * .2, 1.5, .045)]; [p.fuseau(A[i], A[i + 1], .012, .012, TS, seg=6) for i in range(2)]; coeur(p, (s * .215, 1.54, .05), .095, T); p.boule((s * .215 - .045, 1.6, .078), (.016, .011, .008), BLANC, [0, 0, 35], seg=6, lat=4)
    for x in (-.2, 0, .2): coeur(p, (x, 1.33 - abs(x) * .36, .055), .036, CREME)
