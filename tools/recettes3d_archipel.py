"""Les recettes de l'Archipel, 1re partie (n° 307 à 351) : les plages et l'île Volcan. Demande de steve (2026-12-22) : le visuel des
Animones de l'Archipel et de la suite vient de leur texte de présentation (« description » de la fiche), rappelé devant chaque recette.
La suite : recettes3d_iles.py et recettes3d_cite.py. Les corps et les morceaux : corps3d.py."""
import copy

from corps3d import *                                            # noqa: F401,F403

SABLE = '#f4d89a'
ARC = ['#ff6a7a', '#ff9f4a', '#ffd84a', '#7fd86a', '#4fc0f0', '#6a7af0', '#b07af0']


def etoile5(m, p, r, c, os='corps', coeur=None, dos=False):
    """une étoile à cinq branches rondes, tournée vers l'avant"""
    for i in range(5): a = math.radians(72 * i); m.pointe(p, (math.sin(a), math.cos(a), 0), r, r * .42, c, ep=r * .28, os=os, profil=OEUF, det='petit')
    if coeur: m.boule(plus(p, (0, 0, r * .22 * (-1 if dos else 1))), r * .24, coeur, os=os, det='petit')
def anneauPlat(m, p, r, e, c, os='corps', n=20, axe='z', de=0, a=360, **k):
    """un anneau (ou un arc) de petites boules serrées ; axe z = de face, y = à plat"""
    for i in range(n):
        t = math.radians(de + a * i / (n if a == 360 else n - 1)); d = (math.sin(t) * r, math.cos(t) * r, 0) if axe == 'z' else (math.sin(t) * r, 0, math.cos(t) * r)
        m.boule(plus(p, d), e, c, os=os, det='petit' if i % 2 else None, **k)
def palmes(m, q, l, w, vert, os='tete', n=7, monte=.35):
    """les palmes d'un cocotier : elles montent puis retombent"""
    for i in range(n):
        d = pol(i * 360 / n + 12); e = plus(q, (d[0] * l * .55, monte * l * .6, d[2] * l * .55)); c = vert if i % 2 else clair(vert, .18)
        m.pointe(q, tuple(b - a for a, b in zip(q, e)), l * .62, w, c, ep=w * .3, os=os, profil=PLUME); m.pointe(e, (d[0], -.55, d[2]), l * .6, w * .95, c, ep=w * .3, os=os, profil=FEUILLE)
def palmier(m, p, t, os='corps', tronc='#a87a4a', vert='#4fae4a', noix='#6a4428'):
    """un petit cocotier"""
    q = plus(p, (.05 * t, .34 * t, 0)); m.chemin([p, plus(p, (.0, .17 * t, 0)), q], .035 * t, .025 * t, tronc, os=os, det=None)
    palmes(m, q, .26 * t, .07 * t, vert, os); [m.boule(plus(q, (math.sin(a) * .04 * t, -.03 * t, math.cos(a) * .04 * t)), .028 * t, noix, os=os, det='petit') for a in (0, 2.1, 4.2)]
def moustaches(m, b, c, l=.13): m.touffe(b.M or b.T, 78, -8, l, .007, c, n=3, ecart=18, mir=True); return b
def soleil(b, E, n, l, w, couls, lum=True, z=-.4, os=None):
    """les rayons d'un soleil autour de la figure"""
    for i in range(n): t = 2 * math.pi * i / n; q = l * (1 if i % 2 == 0 else .68); b.m.pointe((E.c[0] + math.sin(t) * E.r[0] * .84, E.c[1] + math.cos(t) * E.r[1] * .84, E.c[2] + E.r[2] * z), (math.sin(t), math.cos(t), -.06), q, w, couls[i % len(couls)], ep=w * .5, os=os or E.os, lum=lum)

# ================================================================ les plages
# un petit crabe qui marche de travers pour faire rire les enfants
@recette('crabouille', 'insecte')
def _(m): b = crabe(m, '#ff7a5a', '#ffe0c8', r=(.32, .24, .26), pinces=.8, y=.37); b.visage(VIOLET, v=.05, bouche='ouverte', joues='#ffb09a', l=.12, dv=.42); b.taches('#ffd23f', 5, .035, E=b.C, angles=((95, 55), (-95, 55), (180, 60), (150, 30), (-150, 30))); etoile5(m, b.haut(1.02, -.08), .08, '#ffd23f', coeur='#ffe88a'); b.reflet('#ffc0a8')
# sa pince droite est plus grosse : il s'en sert pour saluer
@recette('crabastion', 'insecte')
def _(m):
    c, v, j = '#ff7050', '#ffe0c8', '#ffd23f'; b = crabe(m, c, v, r=(.35, .25, .28), y=.4); b.visage(VIOLET, v=.05, crocs=1, l=.15, sourcil=6, dv=.42); b.piquants('#c04a34', .1, .05, E=b.C, ou=((70, 45), (100, 35), (130, 45)), milieu=(75, 45)); b.taches(j, 5, .035, E=b.C, angles=((90, 60), (-90, 60), (160, 40), (-160, 40), (180, 20)))
    h = (-.5, .56, .14); m.fuseau((-.42, .34, .2), h, .055, .06, c, os='bras'); P = m.boule(plus(h, (-.02, .13, 0)), (.18, .19, .13), c, os='bras', det='fin'); m.pointe(plus(h, (-.1, .22, 0)), (.1, 1, .1), .28, .1, c, os='bras', profil=CORNE); m.pointe(plus(h, (.08, .23, 0)), (.1, 1, .1), .22, .07, '#d85a40', os='bras', profil=CORNE)      # la grosse pince levée, qui salue
    m.tache(P, 0, -.1, .07, .06, v, couche=2, ep=.02); [m.boule(plus(h, (-.02 + .012 * k, .26 + .055 * k, .06)), .018, v, os='bras', det='petit') for k in range(3)]
# le gardien des plages : il range les coquillages par couleur
@recette('crabarmada', 'insecte')
def _(m):
    c, v = '#e06b4f', '#ffe0c8'; b = crabe(m, c, v, r=(.4, .27, .31), pinces=1.2, y=.44); b.visage(VIOLET, v=.05, crocs=2, l=.17, sourcil=18, dv=.42); b.piquants('#b04a38', .12, .055, E=b.C, ou=((85, 25), (110, 30)), milieu=())
    for a, e, co in ((90, 50, '#ff8fb8'), (-90, 50, '#4fc0f0'), (130, 45, '#ffd23f'), (-130, 45, '#7fd86a'), (180, 40, '#b07af0')): p, n = b.C.vers(a, e); conque(m, plus(p, n, .02), plus(n, (0, .6, 0)), .17, .075, co, clair(co, .5), n=5)
    coquille(m, b.haut(1.12, -.12), .13, '#ffe0a8', '#ffffff', n=7)
def goeland(m, c, o, **k): return piaf(m, c, '#ffffff', bec=o, patte=o, **k)
# une petite mouette qui vole les frites… puis les rend
@recette('mouettin', 'oiseau')
def _(m):
    g, o = '#9aa8b8', '#ffb43f'; b = goeland(m, '#ffffff', o, t=(.27, .24, .24), corps=(.22, .21, .2), ailes=['#3a4050', g, '#c4cedc'], env=.34, monte=-.1); b.visage(VIOLET, bouche=None, joues='#ffc4b0'); bec(b, -.34, .04, .13); b.houppette('#e6ecf4', .1); y = b.T.c[1] - .1
    [m.forme('boite', (x, y + dy, .39), (.014, .062, .014), '#ffd84a', rot=[10, 0, z], os='tete') for x, dy, z in ((-.05, .0, 74), (.045, .012, -70), (.0, -.014, 84))]
# il crie « kia-kia » pour prévenir que la marée monte
@recette('mouettard', 'oiseau')
def _(m): g, o = '#9aa8b8', '#ffa83a'; b = goeland(m, '#fff4d0', o, t=(.24, .22, .22), corps=(.23, .23, .21), haut=.2, ailes=['#3a4050', g, '#ffe8a8'], env=.5, monte=.3, larg=.075); b.visage(VIOLET, bouche=None, sourcil=12, v=.05); m.bec(b.T, -.26, .05, .17, o, ouvert=True); b.huppe(['#ffe8a8', '#ffffff'], .16, .05, n=4, ecart=22, arriere=-.6); b.echarpe('#3a8ad0'); b.queue_plumes([g, '#3a4050'], .2, .05)
# un grand goéland doré qui suit les bateaux jusqu'au bout du monde
@recette('goelandor', 'oiseau')
def _(m):
    g, j = '#7a8aa0', '#ffcf5a'; b = goeland(m, '#ffe49a', '#f59a2a', t=(.23, .21, .21), corps=(.25, .27, .23), haut=.2, ailes=[g, j, '#fff4c8'], env=.68, monte=.25, larg=.1, r=.024); b.visage('#3a7ad0', bouche=None, sourcil=20); bec(b, -.32, .046, .16); b.poitrail('#ffffff', .11); b.queue_plumes([g, j], .28, .06, n=5); b.cou_nuage('#ffffff', .055, 10)
    m.goutte(b.haut(1.05), (.17, .08, .16), '#ffffff', os='tete', profil=[[-1, 1], [-.2, 1], [.0, .9], [.6, .8], [1, .3]], det='fin'); m.forme('cylindre', b.haut(.86, .02), (.18, .03, .17), '#2f4a7a', os='tete', det='fin'); m.disque(b.T, 0, .8, .035, .035, j, h=.02)      # sa casquette de capitaine
def phare(m, r, h, raies, blanc='#ffffff', rouge='#e84a4a', verre='#ffe27a', toit=None):
    """un phare vivant : la tour à rayures, la galerie, la lanterne allumée sous son toit"""
    y0 = .1; C = m.goutte((0, y0 + h / 2, 0), (r, h / 2, r * .95), blanc, profil=[[-1, 1], [-.5, .93], [0, .85], [.5, .78], [1, .7]], det='fin'); F = copy.copy(C); F.r = tuple(x * 1.045 for x in (C.r[0], C.r[1] / 1.045, C.r[2])); b = Bete(m, blanc, rouge, C, F)      # la figure passe devant les rayures
    for i in range(raies): t = (i + .5) / raies; q = r * (1 - .3 * t); m.forme('tour', (0, y0 + h * t, 0), (q * 1.02, h / raies * .27, q * .97), rouge, profil=[[-1, 1.02], [1, .98]], det='fin')
    t = y0 + h; m.forme('cylindre', (0, t + .015, 0), (r * .92, .035, r * .92), sombre(rouge, .25), det='fin'); [m.fuseau((math.sin(a) * r * .84, t + .03, math.cos(a) * r * .84), (math.sin(a) * r * .84, t + .1, math.cos(a) * r * .84), .009, .009, '#4a4a5a', os='tete', det='petit') for a in [k * math.pi / 5 for k in range(10)]]
    anneauPlat(m, (0, t + .105, 0), r * .84, .012, '#4a4a5a', 'tete', 20, 'y'); m.goutte((0, t + .13, 0), (r * .56, .12, r * .56), verre, os='tete', profil=[[-1, .85], [-.4, 1], [.4, 1], [1, .85]], lum=True, det='fin', attache=True)
    m.goutte((0, t + .31, 0), (r * .74, .09, r * .74), toit or rouge, os='tete', profil=[[-1, 1], [-.4, .82], [.3, .45], [1, .1]], det='fin'); m.boule((0, t + .41, 0), .035, '#ffd23f', os='tete'); b.t = t; return b
def rayons(m, y, l, c='#fff3b8', w=.09):
    """les deux faisceaux de lumière"""
    for q in (1, -1): m.goutte((q * (l / 2 + .12), y, 0), (w, l / 2, w), c, os='tete', profil=[[-1, .25], [1, 1]], rot=[0, 0, -90 * q], lum=True, det='fin')
# un petit phare vivant qui clignote pour dire bonjour
@recette('phareau', 'bipede')
def _(m): b = phare(m, .27, .5, 2); b.visage(VIOLET, v=-.05, r=.24, haut=1.0, joues='#ffb0a8', bouche='ouverte', dv=.24, l=.14); m.pied(.12, .05, .085, .055, .11, '#8a8a9a', 'jambe'); b.bras('#ffffff', '#e84a4a', r=.045, bas=.08, y=-.1, sort=.1)
# sa lumière tourne toute la nuit au-dessus de la mer
@recette('pharelune', 'bipede')
def _(m): b = phare(m, .29, .66, 3, toit='#3a4a7a'); b.visage(VIOLET, v=-.02, r=.22, haut=.8, bouche='chat', dv=.2, l=.12); m.pied(.13, .05, .095, .06, .12, '#7a7a8c', 'jambe'); rayons(m, b.t + .13, .3); b.bras('#ffffff', '#e84a4a', r=.05, bas=.12, y=.0, sort=.1); m.boule((0, .06, -.02), (.3, .06, .27), '#5a94c8'); [m.boule((math.sin(a) * .28, .07, math.cos(a) * .26), .05, '#eaf6ff', det='petit') for a in [k * .7 for k in range(9)]]
# le plus grand phare de l'Archipel : il guide aussi les étoiles filantes
@recette('pharaurore', 'bipede')
def _(m):
    b = phare(m, .32, .84, 4, blanc='#f0eef4'); b.visage('#e8902a', v=-.02, r=.21, haut=.66, sourcil=12, dv=.17, l=.16); m.boule((0, .09, 0), (.4, .1, .37), '#7a7a8c', det='fin'); [m.boule((math.sin(a) * .36, .08, math.cos(a) * .33), (.1, .08, .1), ('#8f8fa2', '#6a6a7c')[k % 2]) for k, a in enumerate([k * .785 for k in range(8)])]; m.pied(.16, .28, .1, .07, .11, '#5f5f70', 'jambe'); rayons(m, b.t + .13, .42, w=.12); b.bras('#f0eef4', '#e84a4a', r=.058, bas=.16, y=.1, sort=.12)
    for p, s in (((.42, 1.06, -.1), -1), ((-.44, .86, -.1), 1), ((-.36, .4, -.2), 1)): etoile5(m, p, .07, '#ffe27a', 'queue'); m.pointe(plus(p, (0, 0, -.02)), (-.8 * s, .5, -.4), .2, .028, '#fff3b8', os='queue', profil=GOUTTE, lum=True)
# il se cache dans un coquillage trop grand pour lui
@recette('conquillou', 'insecte')
def _(m): c = '#fff0e0'; b = bestiole(m, c, '#ffffff', c2='#ffb4cc', t=(.21, .19, .19), corps=(.14, .13, .13), y=.08); b.visage(VIOLET, r=.27, bouche='ouverte', joues='#ff8fb8', l=.06); coquille(m, (0, .55, -.3), .42, '#ffd6e6', '#ffffff'); b.antennes(c, '#ff8fb8', r=.03, t=.7, os='antenne'); m.boule((.24, .22, .16), (.07, .08, .07), '#ff8fb8', os='bras', mir=True); m.pointe((.25, .25, .2), (-.2, 1, .7), .1, .04, '#ff8fb8', os='bras', mir=True, profil=CORNE)
# sa coquille en spirale chante quand on y colle l'oreille
@recette('conquillord', 'insecte')
def _(m):
    c = '#fff0e0'; b = bestiole(m, c, '#ffffff', c2='#e8a0bc', t=(.23, .21, .21), corps=(.17, .18, .16), y=.1); b.visage(VIOLET, r=.25, bouche='ouverte', joues='#ff8fb8', l=.08, sourcil=6); conque(m, (0, .55, -.2), (0, .75, -.8), .75, .36, '#e8b4c8', '#fff6ea', n=7); b.piquants('#ff8fb8', .1, .04, E=Boule((0, .62, -.28), (.34, .3, .3), 'corps'), ou=((80, 40), (110, 10), (130, 45)), milieu=()); b.antennes(c, '#ff8fb8', r=.035, t=.8, os='antenne')
    for x, y in ((.36, .92), (-.4, .78), (.46, .62)): m.boule((x, y, .02), (.035, .026, .02), '#ff6a9a', os='tete', lum=True); m.fuseau((x + .03, y, .02), (x + .03, y + .12, .02), .008, .008, '#ff6a9a', os='tete'); m.pointe((x + .03, y + .12, .02), (1, -.6, 0), .06, .02, '#ff6a9a', os='tete')      # les notes de sa chanson
    m.boule((.27, .28, .18), (.085, .1, .08), '#ff8fb8', os='bras', mir=True); m.pointe((.28, .32, .22), (-.2, 1, .7), .13, .05, '#ff8fb8', os='bras', mir=True, profil=CORNE)
def tortuemer(m, c, v, dos, r=(.34, .26, .35), y=.36, t=(.25, .225, .23), nag=.34):
    """une tortue de mer : la carapace à écailles, quatre nageoires"""
    C = m.boule((0, y, -.08), r, dos, det='fin'); m.boule((0, y - .08, -.06), (r[0] * 1.06, .07, r[2] * 1.06), clair(dos, .35), det='fin'); m.boule((0, y - .12, -.04), (r[0] * .86, r[1] * .6, r[2] * .88), v, det='fin'); T = m.boule((0, y + .16, r[2] * .82), t, c, os='tete', det='fin', tete=True); m.fuseau((0, y - .02, .1), (0, y + .08, .24), .13, .12, c); b = Bete(m, c, v, C, T)
    for d, l, z, o in (((1, -.25, .35), nag, .16, 'patte.av'), ((.9, -.35, -.5), nag * .66, -.28, 'patte.ar')): m.pointe((r[0] * .72, y - .1, z), d, l, l * .3, c, ep=.045, os=o, mir=True, profil=FEUILLE, attache=True); p = plus((r[0] * .72, y - .09, z), norme(d), l * .55); [m.boule(plus(p, (q * .04, .035, q * .02)), .022, clair(c, .4), os=o, mir=True, det='petit') for q in (-1, 0, 1)]
    m.pointe((0, y - .08, -.08 - r[2] * .92), (0, -.3, -1), .13, .05, c, os='queue', attache=True); return b
def ecailles(b, c, t=.1, n=((0, 85), (60, 48), (-60, 48), (120, 48), (-120, 48), (180, 48), (90, 18), (-90, 18), (140, 16), (-140, 16), (180, 14))):
    [b.m.tache(b.C, a, e, t, t * .9, c if i % 2 else clair(c, .16), angles=True, ep=.022, det=None) for i, (a, e) in enumerate(n)]; return b
# une tortue qui pond ses œufs au clair de lune
@recette('tortuplage', 'quadrupede')
def _(m): b = tortuemer(m, '#5ab89a', '#d8f0c8', '#c08a5a'); ecailles(b, '#d8a878', .085); b.visage(VIOLET, joues='#ffb0a0', l=.13); [m.goutte((x, .075, z), (.055, .075, .055), '#fff8e8', profil=OEUF, det='fin') for x, z in ((.3, .4), (.41, .33), (.36, .26))]; m.boule((.36, .02, .33), (.15, .03, .15), SABLE); m.tache(b.T, 0, .62, .045, .045, '#fff3b8', couche=2, lum=True); m.tache(b.T, .1, .66, .036, .036, '#5ab89a', couche=4)
# elle nage dans le lagon turquoise plus vite qu'un bateau
@recette('tortulagon', 'quadrupede')
def _(m): c = '#4fc0a8'; b = tortuemer(m, c, '#d8f0c8', '#b07a4a', r=(.35, .24, .42), y=.42, nag=.52); ecailles(b, '#7fe0c8', .1); b.visage('#2a7ad0', sourcil=16, l=.18); lame(m, (0, .62, -.1), (0, .7, -1), .3, .12, c, '#c8fff0', 'corps'); b.piquants('#7fe0c8', .12, .06, E=b.T, ou=((110, 30), (130, 5)), milieu=(30,), profil=FEUILLE); b.rayures('#2a8a78', n=2, l=.07); b.volutes('#c8f4ff', ou=((.52, .3), (-.54, .34), (.48, .52)), t=1.2, os='queue')
# une île entière pousse sur sa carapace : des oiseaux y vivent
@recette('tortocean', 'quadrupede')
def _(m):
    c = '#4fa187'; b = tortuemer(m, c, '#d8f0c8', '#a8744a', r=(.42, .3, .46), y=.42, t=(.25, .23, .235), nag=.46); b.visage(VIOLET, sourcil=4, l=.18, joues='#ffc0a0'); ecailles(b, '#c89a6a', .1, ((75, 8), (-75, 8), (110, 8), (-110, 8), (145, 8), (-145, 8), (180, 8))); m.boule((0, .62, -.1), (.36, .13, .38), '#f4dca0', det='fin'); m.boule((0, .69, -.13), (.28, .12, .3), '#6fbf4a', det='fin')
    m.goutte((-.08, .86, -.2), (.15, .16, .15), '#8a7a6a', profil=CORNE, det='fin'); m.goutte((-.08, .97, -.2), (.07, .06, .07), '#ffffff', profil=CORNE, det='fin'); palmier(m, (.14, .76, -.05), .95); palmier(m, (-.16, .74, .08), .7); [m.boule((math.sin(a) * .22, .77, -.1 + math.cos(a) * .22), .055, '#4f9a3a') for a in (1.8, 2.7, 3.6, 4.4)]
    for x, y, z in ((.32, 1.16, .0), (-.3, 1.12, .06)): m.boule((x, y, z), (.035, .03, .05), '#ffffff', os='queue'); m.pointe((x, y, z + .04), (0, -.2, 1), .03, .012, '#ffb43f', os='queue', det='petit'); [m.pointe((x, y, z), (q, .5, -.1), .12, .035, '#ffffff', ep=.012, os='queue', profil=PLUME) for q in (-1, 1)]
def chateau(m, x, y, z, t, c, os='corps', fanion='#e84a4a'):
    """une tour de château de sable"""
    m.forme('cylindre', (x, y + .08 * t, z), (.07 * t, .16 * t, .07 * t), c, os=os, det='fin'); m.forme('cylindre', (x, y + .17 * t, z), (.085 * t, .03 * t, .085 * t), clair(c, .2), os=os, det='fin'); [m.forme('boite', (x + math.sin(a) * .07 * t, y + .2 * t, z + math.cos(a) * .07 * t), (.018 * t, .022 * t, .018 * t), clair(c, .2), os=os, det='petit') for a in [k * 1.05 for k in range(6)]]
    m.forme('boite', (x, y + .06 * t, z + .066 * t), (.02 * t, .035 * t, .008 * t), sombre(c, .45), os=os, det='petit')
    if fanion: m.fuseau((x, y + .18 * t, z), (x, y + .34 * t, z), .007, .007, '#8a6a4a', os=os, det='petit'); m.pointe((x, y + .31 * t, z), (1, 0, 0), .1 * t, .035 * t, fanion, ep=.01, os=os)
# un petit tas de sable qui construit des châteaux tout seul
@recette('sablou', 'slime')
def _(m):
    c = SABLE; b = goutte_(m, c, r=(.36, .3, .33), profil=CLOCHE, pied='#e0bc7a', y=.33); m.boule((0, .05, 0), (.42, .06, .39), '#e8c888', det='fin'); b.visage(VIOLET, v=-.08, joues='#ffb890', l=.12); b.taches('#fff6d8', 8, .025); h = .56; chateau(m, 0, h, 0, 1.15, '#ecc880', 'tete'); [chateau(m, s * .14, h - .05, -.02, .7, '#ecc880', 'tete', None) for s in (1, -1)]; bras_mou(b, c, '#e8c888')
    m.forme('cylindre', (.44, .32, .14), (.055, .09, .055), '#4fa8f0', os='bras'); anneauPlat(m, (.44, .39, .14), .05, .009, '#ffffff', 'bras', 8, de=-90, a=180); etoile5(m, (-.36, .09, .2), .07, '#ff8f7a')
# il se roule dans le sable chaud et brille au soleil
@recette('sablondin', 'slime')
def _(m): c = '#e4c47e'; b = goutte_(m, c, r=(.37, .41, .34), profil=[[-1, .75], [-.85, .97], [-.55, 1], [-.35, .86], [-.2, .88], [0, .92], [.15, .74], [.3, .72], [.5, .66], [.68, .4], [.85, .24], [1, 0]], pied='#c8a45e'); b.visage(VIOLET, v=-.02, r=.2, haut=1.05, bouche='chat', l=.1, joues='#ffb080', u=.38); b.etoiles('#fff3a0', 9, .05); b.taches('#fff6d8', 10, .02); m.fuseau((0, .86, 0), (.03, .95, 0), .05, .02, '#fff0b8', os='tete', lum=True); bras_mou(b, c, '#fff0c0', leve=.1); conque(m, (-.2, .77, -.02), (-.5, .7, 0), .16, .06, '#ffb0a0', '#ffffff', 'tete', 5); etoile5(m, (.18, .74, .12), .07, '#ff9a7a', 'tete'); b.bulles('#fff3a0', ou=((.42, .8, 0, .022), (-.42, .62, 0, .018), (.3, .98, 0, .016)))
def corail(m, c, bout, L, r=.04, lum=False, os='tete'):
    """des branches de corail"""
    for x, y, d, l in L:
        p = (x, y, -.02); e = plus(p, norme(d), l); m.fuseau(p, e, r, r * .75, c, os=os); m.boule(e, r * .95, bout, os=os, lum=lum)
        for k, s in ((.45, 1), (.72, -1)): q = plus(p, norme(d), l * k); f = plus(q, norme((d[0] + s * 1.1, d[1] * .8, .2 * s)), l * .36); m.fuseau(q, f, r * .7, r * .55, c, os=os); m.boule(f, r * .72, bout, os=os, lum=lum, det='petit' if k > .6 else None)
# un petit corail rose qui danse avec le courant
@recette('corallin', 'bipede')
def _(m): c = '#ff8fa8'; b = rond(m, c, '#fff0f4', r=(.28, .3, .26), profil=OEUF, y=.36, pied='#e0708c'); b.visage(VIOLET, v=-.1, joues='#ffd0dc', bouche='ouverte', l=.11); corail(m, c, '#fff0f4', ((0, .62, (.05, 1, 0), .32), (.14, .54, (.8, 1, 0), .24), (-.14, .54, (-.8, 1, 0), .24)), .045); b.bras(c, '#ffc0d0', r=.042, bas=-.1, y=.0, sort=.14, avant=.0); b.taches('#ffd0dc', 8, .03)
# ses branches s'allument la nuit au fond du lagon
@recette('corallume', 'bipede')
def _(m): c, j = '#f27a96', '#ffe27a'; b = debout(m, c, '#fff0f4', t=(.27, .24, .24), corps=(.21, .23, .18), r=.045); b.visage(VIOLET, joues='#ffd0dc', bouche='chat', l=.1); y = b.T.c[1] + .18; corail(m, c, j, ((0, y + .02, (0, 1, 0), .3), (.13, y - .02, (.7, 1, 0), .32), (-.13, y - .02, (-.7, 1, 0), .32)), .036, True); corail(m, c, j, ((.2, .5, (1, .7, -.6), .22), (-.2, .5, (-1, .7, -.6), .22)), .028, True, 'corps'); b.taches(j, 6, .022, lum=True); b.cou_nuage('#ffd0dc', .045, 9)
# le cœur du récif : tous les poissons viennent lui dire bonjour
@recette('corallisse', 'bipede')
def _(m):
    c, j = '#e0708c', '#ffe27a'; b = debout(m, c, '#fff0f4', t=(.27, .245, .24), corps=(.25, .29, .22), r=.05); b.visage(VIOLET, joues='#ffb8c8', l=.11); y = b.T.c[1] + .17; corail(m, c, j, ((0, y + .03, (0, 1, 0), .34), (.14, y, (.6, 1, 0), .36), (-.14, y, (-.6, 1, 0), .36), (.2, y - .1, (1.2, .6, 0), .28), (-.2, y - .1, (-1.2, .6, 0), .28)), .042, True); [m.pointe((pol(a)[0] * .15, .36, pol(a)[2] * .13), (pol(a)[0], -.75, pol(a)[2]), .26, .1, ('#ff9ab4', '#ffc0d0')[k % 2], ep=.03, profil=PETALE) for k, a in enumerate(range(0, 360, 36))]; m.goutte((0, b.C.c[1] + .06, b.C.r[2] * .95), (.05, .05, .03), j, lum=True)
    for (x, yy, z), co, s in (((.5, .74, .1), '#4fb0f0', -1), ((-.5, .56, .1), '#ffa83a', 1), ((-.46, .92, -.05), '#a87af0', 1)): m.boule((x, yy, z), (.065, .045, .028), co, os='queue', det='fin'); m.pointe((x - s * .05, yy, z), (-s, 0, 0), .07, .045, clair(co, .3), ep=.014, os='queue', profil=PETALE); m.boule((x + s * .035, yy + .01, z + .025), .011, ENCRE, os='queue', det='petit')
def clown(m, c, r, y, bandes, n='#2f2838', **k):
    """un poisson-clown : les bandes blanches bordées de noir"""
    b = poisson_(m, c, '#ffffff', c, r=r, y=y, ventre=False, **k)
    for a in bandes:
        z = b.C.c[2] + a * r[2]; q = math.sqrt(max(.05, 1 - a * a))
        for w, co, s in ((.1, n, 1.012), (.068, '#ffffff', 1.03)): m.forme('cylindre', (0, y, z), (r[0] * q * s, w, r[1] * q * s), co, rot=[90, 0, 0], det='fin')
    return b
# il fait des grimaces aux plongeurs pour les faire rire
@recette('poisclown', 'poisson')
def _(m): c = '#ff8a3a'; b = clown(m, c, (.31, .3, .34), .5, (-.08, -.72)); b.visage(VIOLET, v=.08, r=.27, bouche=None, sourcil=-10); m.bouche(b.T, -.34, .1, creux=.06, style='ouverte'); m.goutte((.0, b.T.c[1] - .17, b.T.c[2] + b.T.r[2] * .95), (.045, .06, .025), '#ff7a9a'); m.boule((0, .49, .39), .055, '#e8303a'); m.joues(b.C, .72, -.22, .05); lame(m, (0, .78, .05), (0, 1, -.3), .16, .12, c, '#2f2838', 'corps')
# il cache les palmes des nageurs dans les anémones
@recette('poisfarceur', 'poisson')
def _(m):
    c = '#e87a30'; b = clown(m, c, (.32, .33, .38), .56, (-.02, -.68), dos=.32, queue=.32); b.visage(VIOLET, v=.08, sourcil=20, crocs=1, l=.2, r=.24); m.boule((0, .53, .44), .045, '#e8303a')
    for q in (0, 1): p = (-.42 - q * .05, .52 + q * .05, .22); m.fuseau(plus(p, (0, .16, 0)), p, .045, .035, '#3a8ad8', os='nageoire'); m.pointe(p, (-.1 - .2 * q, -1, .3), .26, .1, '#4fb0f8', ep=.024, os='nageoire', profil=[[-1, .4], [.2, .8], [.8, 1], [1, .8]])      # la paire de palmes volée
    for i in range(9): d = pol(i * 40); m.chemin([(d[0] * .1, .02, d[2] * .1), (d[0] * .2, .12, d[2] * .2), (d[0] * .25, .24, d[2] * .25)], .032, .026, '#c87ae0', os='patte', det='petit'); m.boule((d[0] * .25, .25, d[2] * .25), .036, '#ffd6f0', os='patte')
def raie(m, c, v, a, env=.5, r=(.27, .13, .33), y=.5, n=5, queue=.7):
    """une raie : le corps plat et deux grandes ailes qui ondulent"""
    C = m.boule((0, y, 0), r, c, det='fin'); m.boule((0, y - .035, .02), (r[0] * .92, r[1] * .85, r[2] * .94), v, det='fin'); T = m.boule((0, y + .03, r[2] * .5), (r[0] * .82, r[1] * 1.25, r[2] * .62), c, os='tete', det='fin', tete=True); b = Bete(m, c, v, C, T)
    for i in range(n): k = i / (n - 1); d = (1, .12 + .1 * k, .32 - 1.0 * k); m.pointe((r[0] * .55, y + .0, .12 - .06 * i), d, env * (1 - .38 * k), env * .27, c if i % 2 == 0 else clair(c, .1), ep=.035, os='nageoire', mir=True, profil=OEUF, attache=i == 0)
    m.pointe((r[0] * .7, y + .02, .13), (1, .13, .22), env * .9, .022, a, ep=.02, os='nageoire', mir=True, profil=PLUME, lum=True); P = [(0, y, -.28), (0, y - .02, -.28 - queue * .33), (.04, y + .02, -.28 - queue * .66), (0, y + .08, -.28 - queue)]; m.fuseau(P[0], P[1], .05, .032, c, os='queue', attache=True); m.chemin(P[1:], .032, .014, c, os='queue2', attache=True); b.P = P; return b
# une petite raie qui vole sous l'eau comme un cerf-volant
@recette('raiette', 'poisson')
def _(m): c, a = '#4a6a9a', '#7fe0d0'; b = raie(m, c, '#e6f0ff', a, env=.42, r=(.27, .17, .31)); b.visage(VIOLET, v=.05, u=.46, r=.27, bouche='chat', l=.1, joues='#8fd0e8', dv=.4); b.taches(a, 6, .03, E=b.C, angles=((90, 60), (-90, 60), (180, 60), (150, 40), (-150, 40), (0, 88)), lum=True); [m.pointe(b.P[k], (q, .2, 0), .09, .035, ('#ff8fa8', '#ffd84a')[k % 2], ep=.012, os='queue2', profil=FEUILLE) for k in (1, 2, 3) for q in (-1, 1)]
# ses grandes ailes ondulent comme une cape
@recette('raiemanta', 'poisson')
def _(m): c, a = '#43639a', '#7fe0d0'; b = raie(m, c, '#e6f0ff', a, env=.64, r=(.3, .17, .36), y=.54, n=6); b.visage('#3a9ad0', v=.05, u=.5, r=.25, l=.14, sourcil=8, dv=.4); m.pointe((.14, .5, .32), (.25, -.15, 1), .17, .05, c, ep=.035, os='tete', mir=True, profil=PLUME); [m.tache(b.C, q * az, e, .1, .035, '#e6f0ff', angles=True, tourne=q * 30) for az, e in ((70, 48), (120, 44)) for q in (1, -1)]; [m.boule((.55 - .1 * i, .55 + .01 * i, -.2 - .05 * i), (.05, .02, .05), a, os='nageoire', mir=True, lum=True) for i in range(4)]
# elle saute hors de l'eau et plane au-dessus des vagues
@recette('raiecume', 'poisson')
def _(m):
    c, a = '#3f5f94', '#7fe0d0'; b = raie(m, c, '#f2f8ff', a, env=.72, r=(.31, .18, .38), y=.68, n=6, queue=.8); b.visage('#2ac0c0', v=.05, u=.5, r=.25, sourcil=16, crocs=2, l=.18, dv=.4); m.pointe((.15, .64, .34), (.3, -.1, 1), .2, .055, c, ep=.04, os='tete', mir=True, profil=PLUME); lame(m, (0, .84, -.05), (0, 1, -.8), .3, .14, c, a, 'corps'); b.etoiles(a, 6, .04)
    for i in range(12):
        d = pol(i * 30); h = .1 + .06 * (i % 3); m.boule((d[0] * .3, .06 + h * .4, d[2] * .28), (.09, .06 + h * .4, .09), ('#5ab0e8', '#eaf8ff', '#8fd8f8')[i % 3], os='queue')      # la vague d'où elle sort
        if i % 3 == 1: m.boule((d[0] * .36, h + .16, d[2] * .34), .03, '#ffffff', os='queue')
def anemone(m, c, bout, n, l, y, r0, w=.036, etages=1, os='tete'):
    """la couronne de petits bras mous d'une anémone"""
    for e in range(etages):
        for i in range(n - e * 3): a = i * 360 / (n - e * 3) + e * 17; d = pol(a); k = 1 - .35 * e; p = (d[0] * r0 * k, y + .04 * e, d[2] * r0 * k * .9); q = plus(p, (d[0] * l * .4 * k, l * .55, d[2] * l * .4 * k)); f = plus(q, (d[0] * l * .28, l * .4 * (1 if i % 2 else .7), d[2] * l * .28)); co = c if i % 2 else clair(c, .25); m.fuseau(p, q, w, w * .85, co, os=os); m.fuseau(q, f, w * .85, w * .6, co, os=os); m.boule(f, w * 1.05, bout, os=os, det='petit' if i % 2 else None)
# une anémone toute douce qui chatouille les poissons
@recette('anemouille', 'slime')
def _(m): c = '#c87ae0'; b = goutte_(m, c, r=(.32, .3, .3), profil=[[-1, .7], [-.8, .96], [-.4, 1], [.2, .9], [.7, .82], [1, .7]], y=.34, pied='#a85ac0'); b.visage(VIOLET, v=-.12, joues='#ffa8d8', bouche='chat', l=.1); anemone(m, '#e8a8f4', '#7fe0d0', 13, .3, .6, .2, etages=2); bras_mou(b, c, '#7fe0d0', leve=.12); b.taches('#ffd6f0', 7, .03)
# ses longs bras colorés protègent les petits du récif
@recette('anemonarque', 'tentacules')
def _(m):
    c = '#b06bc5'; tentacules(m, .3, .2, .16, .055, c, '#7fe0d0', '#ffd6f0', releve=.1); C = m.goutte((0, .52, 0), (.28, .32, .26), c, profil=[[-1, .85], [-.6, 1], [0, .92], [.6, .9], [1, .75]], det='fin'); b = Bete(m, c, '#ffd6f0', C); b.visage(VIOLET, v=.0, sourcil=8, l=.14, r=.25); anemone(m, '#d890ea', '#7fe0d0', 15, .42, .8, .22, w=.04, etages=2); b.couronne('#ffd84a', '#7fe0d0', r=.12, h=.12)
    for x, z, co in ((.36, .3, '#ff9a3a'), (-.36, .3, '#ffd84a')): s = 1 if x > 0 else -1; m.boule((x, .32, z), (.05, .038, .025), co, os='bras'); m.pointe((x - s * .035, .32, z), (-s, 0, 0), .06, .035, clair(co, .4), ep=.012, os='bras'); m.boule((x + s * .025, .33, z + .02), .01, ENCRE, os='bras', det='petit')
    m.fuseau((.22, .55, .06), (.34, .44, .2), .045, .04, c, os='bras', mir=True, attache=True); m.boule((.34, .44, .2), .05, '#7fe0d0', os='bras', mir=True)
AIGU = tuple((a, e) for e, L in ((62, (30, 90, 150)), (36, (70, 105, 140, 170)), (8, (82, 112, 142, 172)), (-18, (90, 125, 160))) for a in L)
# un oursin tout piquant… mais avec un grand sourire
@recette('oursinet', 'bipede')
def _(m): c = '#5a3a7a'; b = rond(m, c, r=(.3, .29, .28), y=.38, pied='#c9a0ff', ventre=None); b.visage('#8a5ae8', v=.02, bouche='ouverte', l=.2, r=.24, joues='#c87ae0'); b.piquants('#7a54a0', .2, .028, ou=AIGU, milieu=(85, 58, 25, -5), profil=CORNE); b.piquants('#c9a0ff', .15, .02, ou=((60, 48), (92, 22), (125, 52), (128, 22), (155, 20)), milieu=(72, 40), profil=CORNE)
# ses piquants brillent comme des aiguilles de lumière
@recette('oursipique', 'bipede')
def _(m): c = '#4f336b'; b = rond(m, c, r=(.32, .31, .3), y=.44, pied='#c9a0ff', ventre=None, griffes='#ffe27a'); b.visage('#ffb42e', v=.0, blanc='#ffeab0', l=.2, r=.23, crocs=2, sourcil=20); b.piquants('#ffe27a', .32, .026, ou=AIGU, milieu=(88, 58, 25, -5), profil=CORNE, lum=True); b.piquants('#a87ae0', .2, .032, ou=((60, 48), (92, 22), (125, 52), (128, 22), (155, 20)), milieu=(72, 40), profil=CORNE); b.bras('#6a4a8a', '#c9a0ff', r=.045, bas=.08, y=-.2, sort=.1)
def dauphin(m, c, v, r=(.26, .24, .36), y=.5, **k):
    """un dauphin : le bec, l'aileron, la queue à plat"""
    b = poisson_(m, c, v, k.pop('nag', c), r=r, y=y, caud=False, **k); T = b.C; b.M = m.boule((0, y - r[1] * .2, T.c[2] + r[2] * .98), (.085, .055, .12), c, det='fin'); m.boule((0, y - r[1] * .34, T.c[2] + r[2] * .97), (.08, .04, .11), v, det='fin')
    [m.pointe((0, y + .01, -.42), (s, .05, -.55), .24, .085, c, ep=.03, os='queue2', profil=PETALE) for s in (-1, 1)]; return b
# un bébé dauphin qui saute pour attraper les bulles
@recette('dauphinou', 'poisson')
def _(m): c = '#7ab8e8'; b = dauphin(m, c, '#ffffff', r=(.29, .28, .34)); b.visage(VIOLET, v=.12, r=.27, bouche=None, joues='#ffb8c8'); m.bouche(b.M, -.1, .05); m.boule((0, .95, .2), .1, '#dff4ff'); b.bulles('#dff4ff', ou=((.36, .84, .1, .045), (-.36, .74, .1, .035), (.44, .62, 0, .025), (-.28, .95, 0, .025)), os='queue2'); m.tache(b.C, 0, .72, .06, .05, clair(c, .4))
# il fait la course avec les bateaux et gagne toujours
@recette('dauphinade', 'poisson')
def _(m): c = '#5fa8e0'; b = dauphin(m, c, '#ffffff', r=(.26, .25, .42), dos=.34); b.visage('#3a6ad8', v=.14, r=.25, bouche=None, sourcil=16); m.bouche(b.M, -.1, .055); [m.tache(b.C, q * a, 14 - 6 * i, .1, .016, '#ffe27a', angles=True, tourne=-6 * q) for q in (1, -1) for i, a in enumerate((78, 104, 130))]; b.volutes('#dff4ff', ou=((.4, .3), (-.4, .36), (.42, .66), (-.42, .7)), t=1.2, os='queue2'); m.disque(b.C, .34, .62, .06, .045, '#2f3854', h=.02, mir=True, tourne=20); m.disque(b.C, .34, .62, .045, .032, '#ffb43a', h=.034, mir=True, tourne=20)      # ses lunettes de course
# le roi du lagon : on peut voyager sur son dos d'île en île
@recette('dauphinroi', 'poisson')
def _(m):
    c, j = '#4f94d0', '#ffd23f'; b = dauphin(m, c, '#ffffff', r=(.3, .29, .46), y=.56, dos=.0, nag='#3a7ab8'); b.visage('#3a5ad0', v=.12, r=.24, bouche=None, sourcil=8); m.bouche(b.M, -.1, .06); b.couronne(j, '#4fe0e8', r=.13, h=.13)
    m.boule((0, .82, -.12), (.17, .06, .15), '#e0405a', det='fin'); m.boule((0, .87, -.24), (.13, .1, .04), '#e0405a', det='fin'); anneauPlat(m, (0, .8, -.12), .17, .02, j, n=18, axe='y')      # la selle rouge et or
    b.etoile(b.C, 0, .46, .05, j); b.etoiles(j, 6, .045); m.pointe((.24, .52, .02), (1, -.1, -.3), .32, .1, '#3a7ab8', ep=.03, os='nageoire', mir=True, profil=PLUME); m.forme('cylindre', (.0, .56, -.12), (.305, .03, .295), j, rot=[90, 0, 0], det='fin')
def huitre(m, c, dedans, r, y, ouvre=42, n=7):
    """une huître : deux coquilles côtelées qui s'ouvrent vers l'avant"""
    bas = m.boule((0, y - r[1] * .4, 0), (r[0], r[1] * .62, r[2]), c, det='fin'); m.boule((0, y - r[1] * .18, .02), (r[0] * .93, r[1] * .5, r[2] * .93), dedans, det='fin')
    a = math.radians(ouvre); p = (0, y, -r[2] * .8)
    for i in range(n): t = math.radians(-66 + 132 * i / (n - 1)); d = (math.sin(t), math.cos(t) * math.sin(a) + .16, math.cos(t) * math.cos(a)); L = r[2] * (1.95 - .55 * abs(math.sin(t))); m.pointe(p, d, L, r[0] * .3, c if i % 2 else clair(c, .3), ep=.05, os='tete', profil=PLUME); m.pointe(plus(p, (0, -.03, .02)), d, L * .9, r[0] * .27, dedans, ep=.045, os='tete', profil=PLUME, det='petit')
    return bas
def perle(b, p, r, c='#ffffff', lum=False): b.m.boule(p, r, c, lum=lum, det='fin'); b.m.boule(plus(p, (-r * .4, r * .42, r * .72)), r * .2, '#ffe0f0', det='petit')
# une petite huître qui garde une perle comme un trésor
@recette('perlinou', 'bipede')
def _(m): c = '#cfc0e4'; C = huitre(m, c, '#fff0fa', (.35, .3, .3), .38, 74); b = Bete(m, c, '#fff0fa', C, m.boule((0, .42, .06), (.26, .22, .2), '#fff0fa', det='fin', tete=True)); b.visage(VIOLET, v=.12, joues='#ffb0d8', l=.1); perle(b, (0, .3, .32), .085); m.pied(.15, .06, .08, .05, .1, '#a894c4', 'jambe'); m.boule((.28, .32, .2), .055, '#fff0fa', os='bras', mir=True, attache=True); m.fuseau((.28, .32, .2), (.1, .28, .32), .04, .035, '#fff0fa', os='bras', mir=True)
# sa perle brille de toutes les couleurs quand elle est heureuse
@recette('perlamour', 'bipede')
def _(m):
    c = '#b8a8d0'; C = huitre(m, c, '#ffe8f6', (.42, .36, .36), .46, 78, 9); b = Bete(m, c, '#ffe8f6', C, m.boule((0, .5, .06), (.29, .24, .22), '#ffe8f6', det='fin', tete=True)); b.fermes('#7a5ab8', v=.1); m.bouche(b.T, -.14, .045); m.joues(b.T, .62, -.1, .05); perle(b, (0, .3, .4), .115, '#ffffff', False)
    for i, co in enumerate(ARC): t = math.radians(-78 + 26 * i); m.boule((math.sin(t) * .24, .32 + math.cos(t) * .2, .42), .024, co, lum=True)
    m.pied(.18, .08, .095, .055, .11, '#9a88b8', 'jambe'); [m.pointe((x, .26 + .02 * abs(x), .33 - abs(x) * .4), (x * 2, -.4, 1), .1, .07, clair(c, .35), ep=.03, profil=PETALE) for x in (-.3, -.18, 0, .18, .3)]; b.bulles('#ffffff', ou=((.46, .9, 0, .03), (-.48, .8, 0, .026), (.4, 1.04, 0, .018)), os='tete')

# ================================================================ l'île Volcan
def croute(b, c='#4a3a3a', ou=((40, 62, .1), (-46, 58, .11), (85, 35, .1), (-90, 30, .11), (130, 48, .12), (-135, 40, .12), (175, 25, .12), (105, -10, .09), (-110, -14, .09), (150, -8, .1)), k=1):
    """des plaques de roche noire sur la lave"""
    for a, e, t in ou: p, n = b.C.vers(a, e); b.m.forme('sphere', plus(p, n, -.03 * k), (t * k, t * k * .55, t * k * .9), c if (a // 5) % 2 else clair(c, .12), rot=versHaut(n), os=b.C.os)
    return b
# une petite goutte de lave qui adore les bains chauds
@recette('lavanou', 'slime')
def _(m): o = '#ff8a3a'; b = goutte_(m, o, r=(.32, .37, .3), pied='#4a3a3a'); b.visage(VIOLET, v=-.3, joues='#ffd23f', bouche='ouverte', l=.1, dv=.3); croute(b, ou=((60, 30, .07), (-66, 24, .08), (110, 45, .08), (-120, 34, .09), (170, 20, .1), (140, -10, .08), (-150, -14, .08))); m.boule((0, .74, .0), (.13, .045, .12), '#eaf6ff', os='tete'); m.boule((0, .78, .0), (.1, .04, .09), '#8fd0f0', os='tete'); bras_mou(b, o, '#ffd23f'); [m.boule((x, y, .02), r, '#ffffff', os='tete') for x, y, r in ((.3, .86, .04), (.36, .96, .03), (-.3, .9, .035), (-.26, 1.0, .025))]; m.boule((0, .05, 0), (.42, .035, .4), '#ffb43a', lum=True)
# il roule sur les pentes du volcan en laissant une traînée orange
@recette('lavalanche', 'quadrupede')
def _(m): o = '#ff7a2a'; b = rond(m, o, r=(.36, .35, .35), quatre_=True, pied='#3f3232', y=.43, ventre=None); b.visage('#ffd23f', v=-.08, blanc='#fff0b0', sourcil=22, crocs=2, l=.16); croute(b, k=1.12); b.fissures('#ffe066', ou=((95, 12), (-95, 10), (140, 20), (-150, 5))); P = [(0, .3, -.32), (.08, .16, -.52), (-.02, .08, -.7), (.08, .05, -.86)]; m.queue(P, .15, .05, '#ffa83a', lum=True); [m.boule(p, .05, '#4a3a3a', os='queue') for p in ((.12, .2, -.44), (-.06, .13, -.6), (.1, .08, -.76))]; m.flamme(b.haut(.92, -.06), (0, 1, -.5), .24, .08, FEU, langues=2)
# un géant de lave qui dort au fond du cratère de l'île Volcan
@recette('magmarchon', 'bipede')
def _(m):
    c, o = '#413333', '#ff7a2a'; b = debout(m, c, o, t=(.26, .22, .24), corps=(.36, .33, .29), r=.115, jr=.13, griffes='#ffd23f', gb='#ffd23f'); b.fermes('#ffd23f', v=.0, l=.2); m.bouche(b.T, -.4, .09, creux=.02, coul='#ffb43a'); m.masque(b.T, 0, -.6, .7, .3, o); b.fissures(o, b.C, h=.14, ou=((55, 30), (-58, 26), (90, 0), (-94, 5), (130, 20), (-135, 15), (180, 30), (165, -10))); croute(b, '#554444', ou=((70, 52, .13), (-70, 52, .13), (110, 40, .13), (-110, 40, .13), (150, 45, .14), (-150, 45, .14), (180, 10, .13)))
    y = b.T.c[1] + .15; m.goutte((0, y + .07, 0), (.22, .13, .21), '#554444', os='tete', profil=[[-1, 1], [-.3, .8], [.5, .62], [1, .6]], det='fin'); m.forme('cylindre', (0, y + .195, 0), (.115, .02, .11), '#ffb43a', os='tete', lum=True); m.flamme((0, y + .19, 0), (0, 1, 0), .24, .075, FEU, os='tete', langues=3); [m.pointe((math.sin(a) * .11, y + .19, math.cos(a) * .1), (math.sin(a) * .5, -1, math.cos(a) * .5), .13, .035, o, os='tete', lum=True) for a in (.6, -.7, 2.4, -2.5)]
    m.boule((.36, .68, -.02), (.15, .14, .15), '#554444', os='bras', mir=True, det='fin')
def jet(m, p, h, w, c='#e0f6ff', os='tete', n=7):
    """un jet d'eau chaude qui retombe en parapluie"""
    m.fuseau(p, plus(p, (0, h * .75, 0)), w * .7, w * .55, c, os=os, lum=True, det=None); q = plus(p, (0, h * .78, 0)); m.boule(q, w * 1.1, '#ffffff', os=os)
    for i in range(n): d = pol(i * 360 / n); e = plus(q, (d[0] * h * .36, h * .1, d[2] * h * .36)); m.fuseau(q, e, w * .5, w * .42, c, os=os, det='petit'); m.pointe(e, (d[0] * .5, -1, d[2] * .5), h * .34, w * .5, c, os=os, profil=GOUTTE); m.boule(plus(e, (d[0] * .03, -h * .36, d[2] * .03)), w * .38, '#ffffff', os=os, det='petit')
# il souffle des jets d'eau chaude par la tête
@recette('geyseron', 'slime')
def _(m): c = '#8fd4e8'; b = goutte_(m, c, r=(.34, .31, .31), profil=CLOCHE, pied='#ff9a5a', y=.35); b.visage(VIOLET, v=-.08, joues='#ff9a6a', bouche='o', l=.045); m.forme('cylindre', (0, .66, 0), (.13, .05, .12), '#8a7a72', os='tete', det='fin'); m.forme('cylindre', (0, .69, 0), (.1, .02, .09), '#ff8a4a', os='tete', lum=True); jet(m, (0, .68, 0), .34, .055); bras_mou(b, c, '#ffffff'); b.taches('#d0f0fa', 6, .04); b.piquants('#8a7a72', .06, .06, ou=((60, -46), (100, -46), (140, -46), (172, -46)), milieu=(-46,), profil=OEUF); b.reflet()
# son jet monte plus haut que les palmiers
@recette('geyserex', 'dragon')
def _(m): c, o = '#6fb8d0', '#ff8a4a'; b = dragon_(m, c, '#ffffff', corne='#ffffff', peau=o, ailes=False, t=(.27, .24, .245), corps=(.28, .29, .24), griffes='#ffffff'); b.visage(VIOLET, v=.08, sourcil=16, l=.2, crocs=2); y = b.T.c[1] + .2; m.forme('cylindre', (0, y, -.02), (.11, .1, .1), '#8a7a72', os='tete', det='fin'); m.forme('cylindre', (0, y + .055, -.02), (.085, .02, .08), o, os='tete', lum=True); jet(m, (0, y + .04, -.02), .34, .06, n=8); b.queue_dragon(o, c, t=1.1); b.piquants('#8a7a72', .12, .07, ou=((110, 45), (140, 20)), milieu=(65, 35, 5), profil=CORNE); b.taches('#d0f0fa', 6, .045)
# un petit lézard qui se dore sur les pierres brûlantes
@recette('pyrolezard', 'quadrupede')
def _(m): c, j = '#e8604a', '#ffd23f'; b = quadru(m, c, '#ffd8a8', '#c8483a', t=(.25, .21, .25), corps=(.17, .14, .26), haut=.12, r=.055, z=.16); b.fermes(VIOLET, v=.05); m.bouche(b.T, -.32, .12, creux=.03); m.joues(b.T, .62, -.18, .04, '#ffb43a'); b.taches(j, 7, .035); b.piquants(j, .07, .04, ou=(), milieu=(80, 60, 40, 20)); b.queue_spirale(c, j, 1); [m.boule((x, .045, z), (.17, .05, .15), k, det='fin') for x, z, k in ((.12, .12, '#5f5048'), (-.14, -.1, '#6f5e54'), (.05, -.3, '#5a4a44'))]; b.fissures('#ff8a2a', Boule((0, .03, 0), (.28, .05, .32), 'corps'), h=.05, ou=((30, 40), (-60, 40), (150, 40)))
# sa crête s'enflamme quand il court
@recette('pyrocrete', 'bipede')
def _(m): c, j = '#e8604a', '#ffd23f'; b = debout(m, c, '#ffd8a8', t=(.26, .23, .25), corps=(.21, .25, .18), griffes=j, gb=j, r=.045); b.visage(VIOLET, v=.08, sourcil=14, l=.22, crocs=1); [m.flamme(p, d, l, .07, FEU, os='tete', langues=0) for p, d, l in ((b.haut(.86, .1), (0, 1, .3), .22), (b.haut(.93, 0), (0, 1, -.1), .32), (b.haut(.8, -.12), (0, 1, -.5), .3), (b.haut(.45, -.2), (0, .7, -1), .24))]; b.queue_flamme(FEU, c, t=1.15); b.rayures(j, n=2, l=.08); m.flamme((.13, .12, -.09), (.3, .4, -1), .16, .04, FEU, os='jambe', mir=True, langues=0)
# on dit qu'il a creusé lui-même le cratère de l'île
@recette('pyrodraco', 'dragon')
def _(m): c, j = '#cc5441', '#ffd23f'; b = dragon_(m, c, '#ffd8a8', corne='#4a3a3a', peau='#ff8a3a', t=(.26, .235, .25), corps=(.29, .33, .25), griffes='#fff0c8', env=.62, h=.5); b.visage(j, style='fente', blanc='#fff0a8', v=.1, sourcil=24, l=.22, crocs=2); b.cornes('grandes', '#4a3a3a', .8, r=.055, bagues='#ff8a3a'); b.queue_flamme(FEU, c, t=1.25); b.fissures('#ffb43a', b.C, ou=((70, 20), (-74, 20), (110, 0), (-114, 5), (150, 25), (-155, 10))); b.piquants('#4a3a3a', .13, .055, ou=(), milieu=(70, 45, 20)); [m.pointe((.33 + q * .05, .32, .2), (q * .2, -.5, 1), .19, .035, '#fff0c8', os='bras', mir=True) for q in (-1, 0, 1)]
def basalte(m, L, c, c2):
    """des colonnes de basalte à six pans"""
    for i, (x, z, r, h, y) in enumerate(L):
        for k in (0, 60, 120): m.forme('boite', (x, y + h / 2, z), (r * .866, h / 2, r * .5), c if i % 2 else c2, rot=[0, k, 0], det='fin' if k else None); m.forme('boite', (x, y + h, z), (r * .8, .012, r * .45), clair(c, .28), rot=[0, k, 0], det='petit' if k else None)
# un petit pilier de pierre noire qui aime les rangées bien droites
@recette('basaltin', 'bipede')
def _(m): c = '#3f3f50'; basalte(m, ((0, 0, .27, .62, .1), (.27, -.12, .14, .3, .06), (-.27, -.12, .14, .3, .06)), c, '#4a4a5e'); C = Boule((0, .44, .0), (.27, .28, .235), 'corps'); b = Bete(m, c, '#6a6a80', C); b.visage(VIOLET, v=.05, r=.27, bouche='chat', l=.1, joues='#ff8a4a'); m.pied(.12, .06, .08, .05, .1, '#6a6a80', 'jambe'); m.boule((.29, .38, .1), .06, '#6a6a80', os='bras', mir=True, attache=True); [m.forme('boite', (x, .1 + y, .232 - abs(x) * .1), (.006, .07, .006), '#ff8a4a', lum=True, det='petit') for x, y in ((-.14, .12), (.15, .1))]; basalte(m, ((0, .0, .09, .1, .73),), c, '#6a6a80')
# il s'empile avec ses amis pour faire des escaliers de géant
@recette('basaltour', 'quadrupede')
def _(m):
    c = '#383846'; basalte(m, ((0, .1, .26, .66, .14), (.3, .0, .19, .5, .12), (-.3, .0, .19, .38, .12), (.17, -.26, .2, .84, .12), (-.17, -.26, .2, .62, .12)), c, '#454556'); b = Bete(m, c, '#6a6a80', Boule((0, .56, .1), (.27, .28, .235), 'corps')); b.visage('#ff8a4a', blanc='#ffd8b0', v=.05, r=.25, sourcil=20, l=.14, crocs=2); [m.pied(.24, z, .1, .07, .11, '#6a6a80', o) for z, o in ((.2, 'patte.av'), (-.26, 'patte.ar'))]; [m.forme('boite', (x, y, z), (.007, .11, .007), '#ff8a4a', lum=True, det='petit') for x, y, z in ((-.19, .3, .3), (.19, .33, .3), (.34, .4, .165), (-.34, .3, .165))]
    q = (.17, .97, -.26); m.boule(plus(q, (0, .08, 0)), (.09, .1, .08), '#5a5a70', det='fin')                                     # un petit copain en haut de l'escalier
    for s in (1, -1): m.boule(plus(q, (s * .035, .1, .07)), .018, '#ffffff'); m.boule(plus(q, (s * .035, .1, .086)), .01, ENCRE, det='petit')
    m.pointe((0, .4, -.44), (0, .3, -1), .16, .07, '#6a6a80', os='queue', profil=CORNE)
def nuage(m, c, v, r=(.3, .24, .26), y=.52, n=9, t=.15, bas=None):
    """un nuage vivant : une boule entourée de bosses"""
    C = m.boule((0, y, 0), r, c, det='fin')
    for i in range(n):
        a = i * 360 / n + 180; d = pol(a); q = t * (1 + .18 * (i % 2))
        e = abs((a + 180) % 360 - 180); x, z = (1.16, -.14) if e < 75 else (.92, 0)                              # rien devant les yeux
        if e > 35: m.boule((d[0] * r[0] * x, y - r[1] * .22 + (.03 if i % 2 else 0), d[2] * r[2] * .8 + z), (q, q * .92, q), bas or v if i % 2 else c, det='fin' if i % 2 else None)
    for a, e, q in ((0, 88, 1.05), (70, 52, .95), (-70, 52, .95), (140, 50, 1), (-140, 50, 1)): p, _ = C.vers(a, e); m.boule(p, t * q, c)
    return Bete(m, c, v, C)
def eclairs(m, L, c='#ffd23f', os='bras'):
    """des éclairs qui tombent"""
    for x, y, z, t, s in L:
        P = [(x, y, z), (x + s * .05 * t, y - .11 * t, z), (x - s * .02 * t, y - .12 * t, z), (x + s * .04 * t, y - .27 * t, z)]
        for i in range(3): d = tuple(b - a for a, b in zip(P[i], P[i + 1])); m.forme('boite', plus(P[i], d, .5), ((.028, .034, .024)[i] * t, math.dist(P[i], P[i + 1]) * .58, .013), c, rot=versHaut(d), os=os, lum=True)
# un petit nuage de cendre qui éternue des étincelles
@recette('cendrouille', 'fantome')
def _(m): c = '#8a8090'; b = nuage(m, c, '#a8a0b0', y=.5); b.visage(VIOLET, v=-.05, bouche='o', l=.05, nez='#ffa08a', haut=1, sourcil=-8); b.meche(c, '#c0b8c8', h=.2, r=.08, y=.86); [(m.boule((x, y, z), r, '#ffd23f', os='bras', lum=True), m.pointe((x, y, z), (x, y - .45, .2), .08, .016, '#fff0a0', os='bras', lum=True)) for x, y, z, r in ((.16, .36, .4, .028), (.26, .46, .38, .022), (.06, .3, .44, .022), (-.1, .34, .42, .02), (.34, .32, .3, .018))]; b.volutes('#c0b8c8', ou=((.44, .74), (-.44, .7), (-.36, .24)), os='queue'); m.boule((.36, .4, .08), .07, '#a8a0b0', os='bras', mir=True, attache=True)
# quand il se fâche, des éclairs sortent de son nuage
@recette('cendrorage', 'fantome')
def _(m): c = '#6f6674'; b = nuage(m, c, '#8a808f', r=(.35, .28, .3), y=.6, t=.18, n=11, bas='#544c5a'); b.visage('#ffd23f', blanc='#fff0b0', v=-.08, sourcil=30, haut=.9, crocs=2, l=.2); eclairs(m, ((.4, .5, .1, 1.35, 1), (-.4, .5, .1, 1.35, -1), (.2, .34, -.2, 1.1, 1), (-.18, .34, -.2, 1.1, -1), (.0, .32, .1, .9, 1))); eclairs(m, ((.26, 1.12, .0, 1, 1), (-.26, 1.12, .0, 1, -1)), os='tete'); b.volutes('#a8a0b0', ou=((.52, .8), (-.52, .84)), t=1.2, os='queue'); m.boule((.44, .52, .1), .09, '#8a808f', os='bras', mir=True, attache=True); b.meche(c, h=.16, r=.09, y=.95)
