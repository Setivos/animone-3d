"""Les recettes de l'Archipel, 2e partie (n° 352 à 407) : l'île des Glaces, l'île du Ciel, les fonds marins, la jungle et les légendaires.
Le visuel vient du texte de présentation de chaque fiche, rappelé devant sa recette (voir recettes3d_archipel.py)."""
from corps3d import *                                            # noqa: F401,F403
from recettes3d_archipel import *                                # noqa: F401,F403
from recettes3d_vallee import hippo, phoque

# ================================================================ l'île des Glaces
def manchot(m, c, r, y):
    b = rond(m, c, '#ffffff', r=r, y=y, profil=OEUF, pied='#f5a83a', ventre=None); m.masque(b.C, 0, -.2, .74, .74, '#ffffff'); m.masque(b.C, .3, .26, .4, .26, '#ffffff', mir=True, tourne=-10); return b
def ailerons(b, l, c, y=.1, lieu=(1, -.7, .15)): b.m.pointe((b.C.r[0] * .86, b.C.c[1] + b.C.r[1] * y, .02), lieu, l, .085, c, ep=.04, os='bras', mir=True, profil=PLUME, attache=True); return b
def flocon(m, p, r, c='#ffffff', os='tete', lum=True):
    """un flocon de neige à six branches"""
    for a in (0, 60, 120): m.forme('boite', p, (r * .13, r, r * .1), c, rot=[0, 0, a], os=os, lum=lum, det='petit')
    for a in range(0, 360, 60): t = math.radians(a); m.boule(plus(p, (math.sin(t) * r * .72, math.cos(t) * r * .72, 0)), r * .19, c, os=os, lum=lum, det='petit')
# un manchot qui fait du toboggan sur le ventre
@recette('pingoulin', 'bipede')
def _(m): c = '#3a4a6a'; b = manchot(m, c, (.3, .35, .28), .39); b.visage(VIOLET, v=.12, bouche=None, r=.24, joues='#ffb8c4', dv=.3); m.bec(b.C, -.04, .04, .09, '#f5a83a', ouvert=True); ailerons(b, .26, c, .15, (1, .35, .1)); b.houppette('#5a6c90', .12); m.forme('sphere', (0, .035, .03), (.26, .03, .44), '#8fd8f0', det='fin'); m.boule((0, .09, .45), (.2, .075, .05), '#bfeaf8', det='fin'); b.queue_plumes([c], .1, .05, n=1)
# il souffle des flocons quand il a froid
@recette('pingoufle', 'bipede')
def _(m): c = '#34466a'; b = manchot(m, c, (.33, .4, .3), .44); b.visage(VIOLET, v=.16, bouche=None, r=.22, haut=1.0, joues='#8fd8f0', dv=.3); m.bec(b.C, .0, .045, .1, '#f5a83a', ouvert=True); ailerons(b, .32, c, .1, (.7, -1, .2)); b.bonnet('#4fa8e0', '#ffffff', '#eaf6ff'); [flocon(m, p, r, '#8fd8ff') for p, r in (((.2, .42, .5), .07), ((-.14, .36, .54), .055), ((.38, .56, .42), .06), ((-.36, .5, .44), .05), ((.05, .28, .5), .045))]; b.queue_plumes([c], .12, .05, n=3)
# l'empereur de la banquise, avec sa cape de neige
@recette('empingouin', 'bipede')
def _(m):
    c, bl = '#2a3a5a', '#8fd8f0'; b = manchot(m, c, (.34, .46, .31), .5); b.visage('#3a7ad8', v=.22, bouche=None, r=.2, haut=.95, sourcil=16, dv=.26); m.bec(b.C, .09, .045, .13, '#f5a83a'); [m.tache(b.C, q * 62, 26, .05, .08, '#ffc94a', angles=True, tourne=q * 20) for q in (1, -1)]; b.couronne('#dff4ff', bl, r=.13, h=.17, n=6); ailerons(b, .38, c, .15, (.75, -1, .2))
    for i in range(9): d = pol(90 + i * 22.5); m.pointe((d[0] * .3, .68, d[2] * .28), (d[0] * .42, -1, d[2] * .42), .62, .1, '#ffffff' if i % 2 else '#e4f2fc', ep=.035, os='queue', profil=PLUME, attache=i == 0)
    [m.boule((math.sin(t) * .33, .71 + .02 * (k % 2), math.cos(t) * .3), .068, '#ffffff') for k, t in enumerate([k * 2 * math.pi / 13 for k in range(13)]) if abs(math.degrees((t + math.pi) % (2 * math.pi) - math.pi)) > 40]
# un bébé phoque des glaces, tout blanc avec des yeux noirs
@recette('phoquiflo', 'bipede')
def _(m): b = phoque(m, '#eef4fc', '#ffffff', '#d4e2f2', t=(.32, .29, .28), corps=(.24, .21, .2)); b.museau('#ffffff', '#2a2430', l=.4).visage('#1c1826', r=.27, haut=1.15, bouche='chat', l=.09, joues='#ffc8d8'); moustaches(m, b, '#a8b8cc'); m.tache(b.T, .24, .5, .035, .022, '#b8c8dc', mir=True); b.houppette('#ffffff', .1); [m.boule(plus(*b.C.vers(a, e), -.02), .07, '#ffffff') for a, e in ((70, 50), (-70, 50), (110, 40), (-110, 40), (150, 45), (-150, 45), (180, 40))]
# il dort sur la banquise et ronfle des flocons
@recette('phoquiglace', 'bipede')
def _(m): g = '#8fd8f0'; b = phoque(m, '#cfdcec', '#ffffff', '#9ab4d0', t=(.31, .27, .27), corps=(.29, .24, .25)); b.museau('#ffffff', '#3a3448', l=.42).fermes('#3a4468', v=.02); m.bouche(b.M, -.45, .03, style='o'); moustaches(m, b, '#8a9ab4'); b.bonnet('#4f7ab8', '#ffffff', '#eaf6ff'); [flocon(m, p, r, '#8fd8ff') for p, r in (((.28, .92, .24), .05), ((.38, 1.04, .2), .065), ((.5, 1.18, .14), .08))]; m.boule((0, .03, 0), (.44, .045, .36), '#dff4ff', det='fin'); m.boule((0, .012, 0), (.47, .025, .39), g, det='fin'); b.cristauxdos(g, .13, .045, ou=((130, 40),), milieu=(50, 20))
def morse(m, c, v, d, l, **k):
    """un morse : le gros museau à moustaches, les deux défenses, les nageoires"""
    b = debout(m, c, v, bras=False, **k); b.museau('#fff0e0', l=.5, h=.32, v=-.3); b.nageoires(sombre(c, .18), l=.26, w=.09, y=.3, x=.8); M = b.M; m.pointe(plus(M.c, (M.r[0] * .45, -M.r[1] * .5, M.r[2] * .55)), (.12, -1, .22), l, .042, d, os='tete', mir=True, profil=CORNE); [m.boule(plus(M.c, (M.r[0] * x, M.r[1] * y, M.r[2] * .8)), .009, sombre(c, .4), os='tete', mir=True, det='petit') for x, y in ((.45, .1), (.62, .25), (.6, -.1))]; m.touffe(M, 74, -12, .14, .009, sombre(v, .1), n=4, ecart=16, mir=True); b.queue_sirene(sombre(c, .18), t=.8); return b
# un petit morse qui adore les coquillages
@recette('morsaille', 'bipede')
def _(m): c = '#a88a7a'; b = morse(m, c, '#e0c8b4', '#ffffff', .1, t=(.3, .26, .26), corps=(.24, .22, .21)); b.visage(VIOLET, v=.1, bouche=None, joues='#ffb8a8'); conque(m, b.haut(.9), (.3, 1, -.1), .2, .085, '#ffb0c8', '#fff6ea', 'tete'); m.boule((0, .3, .27), (.085, .04, .07), '#ff9ab8'); [m.pointe((0, .28, .27), (math.sin(t), math.cos(t), .4), .1, .03, ('#ffc0d0', '#ff9ab8')[k % 2], ep=.014) for k, t in enumerate((-.9, -.45, 0, .45, .9))]
# ses défenses sont dures comme l'acier
@recette('morsacier', 'bipede')
def _(m): c = '#987a6a'; b = morse(m, c, '#dcc0aa', '#c4d0e0', .26, t=(.3, .26, .26), corps=(.3, .29, .26)); b.visage(VIOLET, v=.12, bouche=None, sourcil=18); M = b.M; m.forme('cylindre', plus(M.c, (M.r[0] * .46, -M.r[1] * .75, M.r[2] * .55)), (.05, .03, .05), '#6a7a94', os='tete', mir=True); b.casque('#8a9ab4', None, '#5f6e88', y=.42, h=.6); b.boulons('#dfe8f4', b.C); b.plaques('#8a9ab4', b.C, ou=((100, 40), (140, 30), (180, 45)), t=.1); b.taches('#7a5f50', 5, .04, angles=((90, 0), (-94, 5), (130, -5), (-130, 0), (170, 0)))
# un énorme morse qui casse la glace d'un coup de défense
@recette('morsorbe', 'bipede')
def _(m): c = '#866a5c'; b = morse(m, c, '#cfb29c', '#f4faff', .36, t=(.31, .27, .27), corps=(.38, .35, .33)); b.visage('#3a7ad0', v=.14, bouche=None, sourcil=28, haut=.95); b.criniere('#e8f4fc', l=.16, w=.07, n=13, couls=['#ffffff', '#cfe4f4']); b.cristauxdos('#8fd8f0', .22, .075, ou=((95, 48), (125, 35), (150, 50)), milieu=(60, 30), lum=True); b.houppette('#f4faff', .2); m.boule((0, .02, .05), (.52, .035, .48), '#cfeefa', det='fin'); [m.cristal((math.sin(t) * .42, .02, .1 + math.cos(t) * .4), (math.sin(t) * .6, 1, math.cos(t) * .5), l, .055, '#a8e0f4') for t, l in ((.5, .16), (-.6, .2), (1.4, .13), (-1.5, .14), (0, .1))]
def glacon(m, r, h, c, y0=.09):
    """un glaçon : un cube de glace aux coins ronds"""
    y = y0 + h; m.forme('boite', (0, y, 0), (r * .9, h, r * .9), c, det='fin'); m.forme('boite', (0, y, 0), (r, h * .9, r * .84), clair(c, .1), det='fin'); m.forme('boite', (0, y, 0), (r * .84, h * .9, r), c, det='fin'); return Boule((0, y, 0), (r * 1.1, h * 1.1, r * 1.01), 'corps')
# un petit glaçon qui tinte comme une clochette
@recette('glacinelle', 'bipede')
def _(m):
    c, bl = '#bfe8fa', '#5ab0ff'; T = glacon(m, .27, .27, c); b = Bete(m, c, '#ffffff', T); F = Boule((0, .38, .0), (.6, .6, .272), 'corps'); m.yeux(F, .2, .0, .062, VIOLET); m.bouche(F, -.17, .035, style='chat'); m.joues(F, .33, -.12, .04); m.forme('boite', (-.16, .57, .274), (.055, .012, .006), '#ffffff', rot=[0, 0, 40], lum=True); m.forme('boite', (-.2, .5, .274), (.03, .01, .006), '#ffffff', rot=[0, 0, 40], lum=True); m.pied(.13, .05, .075, .05, .1, bl, 'jambe'); m.boule((.31, .32, .08), .055, '#e6f8ff', os='bras', mir=True, attache=True)
    m.fuseau((0, .64, 0), (0, .72, 0), .02, .02, bl, os='tete'); m.goutte((0, .79, 0), (.1, .1, .1), '#ffd84a', os='tete', profil=[[-1, 1.1], [-.8, .95], [-.3, .72], [.3, .62], [.8, .4], [1, 0]], det='fin'); m.boule((0, .685, .0), .032, '#c8902a', os='tete'); [m.pointe((0, .9, 0), (q, .35, 0), .13, .055, bl, ep=.03, os='tete', profil=PETALE) for q in (1, -1)]; b.taches('#ffffff', 4, .03, angles=((90, 20), (-95, 10), (180, 30), (170, -20)))
# il fait des sculptures de glace pendant la nuit
@recette('glacistal', 'bipede')
def _(m):
    c, bl = '#a8d4ea', '#5ab0ff'; b = debout(m, c, '#eaf8ff', t=(.26, .24, .235), corps=(.23, .25, .19), pied=bl, main='#eaf8ff', r=.05); b.visage(VIOLET, l=.12, sourcil=6); b.cristaux(bl, .26, .065, 5, lum=True, ecart=30); b.cristauxdos('#dff6ff', .2, .055, ou=((95, 50), (125, 30)), milieu=(60, 25), lum=True); m.cristal((.26, .62, 0), (1, .9, 0), .17, .06, '#dff6ff', os='bras', mir=True)
    p = (.4, .3, .16); m.fuseau(plus(p, (0, -.02, 0)), plus(p, (.02, .16, .03)), .016, .014, '#8a6a4a', os='bras'); m.forme('boite', plus(p, (.025, .2, .035)), (.022, .05, .01), '#c4d0e0', os='bras')
    q = (-.45, .0, .16); m.forme('boite', plus(q, (0, .05, 0)), (.1, .05, .08), '#cfeefa'); m.boule(plus(q, (0, .15, 0)), (.055, .06, .055), '#dff6ff', lum=True); m.boule(plus(q, (0, .24, .01)), .045, '#dff6ff', lum=True); [m.pointe(plus(q, (s * .025, .27, 0)), (s * .3, 1, 0), .09, .02, '#dff6ff', lum=True) for s in (1, -1)]      # le petit lapin qu'il sculpte
def oursblanc(m, c, v='#ffffff', **k):
    b = debout(m, c, v, **k); b.oreilles('ours', '#c4d4e8', h=1); b.museau('#ffffff', '#3a4458', l=.4); return b
# un ourson blanc qui fait des glissades dans la poudreuse
@recette('ourneige', 'bipede')
def _(m): b = oursblanc(m, '#eef4fc', t=(.31, .27, .27), corps=(.23, .22, .2), pied='#dbe6f4'); b.visage(VIOLET, bouche='ouverte', l=.09, joues='#ffb8cc'); b.echarpe('#4fa8e8'); [m.forme('boite', (x, .035, .06), (.05, .014, .34), '#e8505a', os='jambe') for x in (.12, -.12)]; [m.pointe((x, .035, .39), (0, .8, 1), .1, .05, '#e8505a', ep=.014, os='jambe', profil=PETALE) for x in (.12, -.12)]; m.boule(b.haut(1.0, .02), (.12, .05, .11), '#ffffff', os='tete'); b.queue_pompon('#ffffff', .06); [m.boule((x, .05, z), r, '#ffffff') for x, z, r in ((.3, -.16, .06), (-.3, -.2, .07), (.24, -.3, .05), (-.18, -.32, .055))]
# il pêche dans les trous de la glace avec patience
@recette('oursylve', 'bipede')
def _(m):
    b = oursblanc(m, '#e6eef8', t=(.29, .25, .25), corps=(.28, .27, .24), griffes='#5a6a8a', r=.065); b.visage(VIOLET, bouche='chat', l=.09); b.bonnet('#5a6a8a', '#ffffff', '#dfe8f4'); m.chemin([(.38, .26, .12), (.42, .56, .26), (.44, .84, .4)], .014, .008, '#8a5a34', os='bras'); m.fuseau((.44, .84, .4), (.44, .12, .42), .003, .003, '#ffffff', os='bras', det='petit'); m.boule((.44, .14, .42), .026, '#e84a4a', os='bras'); m.forme('cylindre', (.44, .012, .42), (.13, .02, .13), '#3a7ab8'); anneauPlat(m, (.44, .025, .42), .135, .03, '#dff4ff', n=12, axe='y')
    b.queue_pompon('#ffffff', .07); m.boule((-.39, .25, .16), (.028, .085, .05), '#4fa8e0', os='bras', det='fin'); m.pointe((-.39, .18, .16), (0, -1, 0), .08, .045, '#4fa8e0', ep=.014, os='bras', profil=PETALE); b.echarpe('#4f7ab8')
# le géant blanc du nord : il marche sans bruit sur la neige
@recette('ourspolaris', 'quadrupede')
def _(m): c = '#dbe4ee'; b = trapu(m, c, '#ffffff', t=(.29, .25, .25), corps=(.37, .36, .4), haut=.27, r=.115, ty=.52, z=.24, griffes='#4f5f80'); b.oreilles('ours', '#b8c8dc', h=.95); b.museau('#ffffff', '#3a4458', l=.44).visage('#3a7ad0', crocs=2, sourcil=20, haut=.95); b.laine('#ffffff', .11, ou=((70, 55), (100, 42), (130, 55), (155, 40), (175, 62))); b.criniere('#ffffff', l=.12, w=.07, n=13, couls=['#ffffff', '#c8dcf0']); b.queue_pompon('#ffffff', .08); b.etoile(b.T, 0, .5, .05, '#8fd8ff', face=True, branches=4); [m.boule((x, .03, z), (.16, .04, .16), '#ffffff', os=o, mir=True) for x, z, o in ((.2, .2, 'patte.av'), (.2, -.24, 'patte.ar'))]
# un petit papillon qui laisse des traînées vertes dans le ciel du nord
@recette('aurorelle', 'insecte')
def _(m): c, v = '#c0f0ff', '#7affc0'; b = bestiole(m, c, '#ffffff', c2='#7ab8d8', t=(.25, .23, .225), corps=(.14, .16, .13), y=.12); b.visage(VIOLET, joues='#c9a0ff', bouche='ouverte', l=.09); b.antennes('#7ab8d8', v, r=.04, os='antenne', lum=True); b.ailes_papillon(v, '#c9a0ff', '#ffffff', hl=.44, bl=.3, larg=.17); [m.pointe((x, y, -.16), (x * .7, -.3, -1), .4, .05, co, ep=.014, os='queue', profil=GOUTTE, lum=True) for x, y, co in ((.1, .3, v), (-.1, .3, v), (0, .22, '#c9a0ff'))]
# ses ailes dessinent des aurores boréales
@recette('aurorallume', 'insecte')
def _(m):
    c, v = '#c8e8f8', '#5fe8a8'; b = bestiole(m, c, '#ffffff', c2='#6a9ac0', t=(.24, .22, .215), corps=(.16, .21, .14), y=.14); b.visage(VIOLET, l=.1, sourcil=6); b.antennes('#6a9ac0', v, r=.045, t=1.25, forme=(.03, .06, .03), os='antenne', lum=True); b.ailes_papillon('#3f6ac0', v, '#eafff4', hl=.66, bl=.5, larg=.23); e = b.epaule(.25, .6, -.6)
    for i, co in enumerate(('#7affc0', '#5ad0f0', '#8a8af8', '#c98af8')): d = norme((.9, .75 - .34 * i, -.1)); [m.pointe(plus(plus(e, d, .16 + .11 * k), (0, 0, .035)), (d[1] * .3, 1, 0), .16 - .02 * k, .035, co, ep=.012, os='aile', mir=True, profil=GOUTTE, lum=True) for k in range(3)]
    b.cou_nuage('#ffffff', .04, 9); b.couronne('#ffffff', v, r=.08, h=.09)

# ================================================================ l'île du Ciel
# un petit nuage qui pleure quand il est trop content
@recette('nuageon', 'fantome')
def _(m): b = nuage(m, '#ffffff', '#e6f0ff', y=.5, bas='#d4e4fa'); b.visage(VIOLET, v=-.05, joues='#ffb0c8', bouche='ouverte', l=.13); m.goutte((.16, .37, .27), (.026, .04, .02), '#6ac0ff', mir=True, lum=True); [m.goutte((x, y, z), (.028, .045, .028), '#6ac0ff', os='queue', lum=True) for x, y, z in ((.2, .22, .16), (-.22, .18, .14), (.08, .14, .05), (-.08, .22, 0), (.28, .1, 0), (-.3, .3, 0))]; m.boule((.36, .42, .1), .075, '#ffffff', os='bras', mir=True, attache=True); b.meche('#ffffff', h=.16, r=.08, y=.95)
# il fait des formes rigolotes pour amuser les enfants : ici, un lapin
@recette('nuagolin', 'fantome')
def _(m): c = '#ffffff'; b = nuage(m, c, '#e6f0ff', r=(.31, .25, .27), y=.54, bas='#d4e4fa', n=10); b.visage(VIOLET, v=-.04, joues='#ffb0c8', bouche='chat', l=.1, crocs=1); [m.boule((s * .13, .86 + .1 * i, -.02), (.075 - .008 * i, .085, .06), c, os='tete') for s in (1, -1) for i in range(4)]; [m.boule((s * .13, .96 + .06 * i, .04), (.035, .06, .02), '#ffd0e0', os='tete', det='petit') for s in (1, -1) for i in range(3)]; m.boule((.4, .5, .08), .09, c, os='bras', mir=True, attache=True); m.boule((-.46, .26, .1), (.075, .055, .055), c, os='queue'); m.boule((-.52, .3, .12), .045, c, os='queue'); m.pointe((-.4, .28, .1), (1, .5, 0), .08, .035, c, os='queue'); etoile5(m, (.46, .24, .08), .08, '#ffe88a', 'queue')
# un grand nuage qui fait de l'ombre à toute l'île
@recette('cumulord', 'fantome')
def _(m): c = '#eef2f8'; b = nuage(m, c, '#cfdcf0', r=(.42, .33, .36), y=.62, t=.21, n=13, bas='#a8bcdc'); b.visage('#3a6ad0', v=-.1, r=.2, sourcil=18, haut=.95, l=.16, dv=.28); [m.boule((s * (.4 + .06 * i), .52 + .1 * i, -.02), .13 - .015 * i, c, os='bras', attache=i == 0) for s in (1, -1) for i in range(3)]; m.boule((0, .015, 0), (.36, .012, .3), '#7a8aa8', os='queue'); [m.boule(p, r, '#ffffff', os='tete') for p, r in (((.2, .98, .02), .11), ((-.2, .98, .02), .11), ((0, 1.0, -.12), .12))]; b.T = Boule((0, .92, 0), (.3, .25, .25), 'tete'); b.couronne('#ffe27a', '#5ab0ff', r=.14, h=.14); [m.goutte((x, .26, z), (.03, .05, .03), '#6ac0ff', os='queue', lum=True) for x, z in ((.25, .05), (-.25, .05), (0, -.12))]
def arc(m, p, r, w, os='corps', z=0, n=16, a=180):
    """un arc-en-ciel : sept arcs l'un dans l'autre"""
    for i, co in enumerate(ARC): R = r - i * w * 1.55; N = max(6, int(n * R / r)); P = [plus(p, (math.sin(t) * R, math.cos(t) * R, z)) for t in [math.radians(-a / 2 + a * k / N) for k in range(N + 1)]]; m.chemin(P, w * .82, w * .82, co, os=os, joints=False, lum=True, det=None if i % 2 == 0 else 'petit')
# il naît après la pluie et disparaît au coucher du soleil
@recette('arcenciou', 'bipede')
def _(m): b = rond(m, '#fff4fa', '#ffffff', r=(.27, .25, .25), y=.32, pied='#8fd8f0', ventre=None); b.visage(VIOLET, v=.0, joues='#ff8fb8', bouche='ouverte', l=.1); arc(m, (0, .34, -.12), .54, .036); [m.boule((s * (.4 + q), .25 + y, -.12), r, '#ffffff') for s in (1, -1) for q, y, r in ((0, 0, .11), (.1, .02, .085), (-.1, .01, .08), (.02, .08, .08))]; m.goutte(b.haut(1.05), (.035, .06, .035), '#6ac0ff', os='tete', lum=True); m.boule((.27, .3, .1), .055, '#ffe27a', os='bras', mir=True, attache=True); b.taches('#ffb0cc', 3, .03, angles=((90, 40), (-95, 40), (180, 30)))
# ses sept couleurs brillent même la nuit
@recette('arcensoleil', 'quadrupede')
def _(m): b = quadru(m, '#fff0f8', '#ffffff', '#ffe27a', t=(.27, .24, .24), haut=.27, r=.05); b.visage(VIOLET, joues='#ff8fb8', bouche='chat', l=.09); b.oreilles('chat', '#ffd0e4', h=.8); b.lame_front('#ffd23f', .26, .045, y=.85, z=.08, d=(0, 1, .2)); [m.pointe(b.T.vers(180, 80 - 20 * i)[0], (-.25, .5 - .12 * i, -1), .3, .07, co, ep=.03, os='tete', profil=GOUTTE, lum=True) for i, co in enumerate(ARC)]; [m.pointe(plus(b.derriere(.1), ((i - 3) * .03, 0, 0)), ((i - 3) * .32, 1.15 - abs(i - 3) * .1, -.75), .58, .06, co, ep=.03, os='queue', profil=GOUTTE, lum=True) for i, co in enumerate(ARC)]; b.poitrail('#ffffff', .09); [m.forme('cylindre', (.12, .14 + .04 * k, z), (.062, .014, .062), ARC[k * 2], os=o, mir=True, lum=True) for k in range(3) for z, o in ((.12, 'patte.av'), (-.2, 'patte.ar'))]
def grandeplume(m, base, d, l, w, c, bout, os='corps', axe='#ffffff'):
    """une vraie plume : la hampe et ses barbes"""
    m.pointe(base, d, l, w, c, ep=w * .3, os=os, profil=PLUME); m.pointe(plus(base, norme(d), l * .66), d, l * .36, w * .8, bout, ep=w * .32, os=os, profil=FEUILLE); m.fuseau(plus(base, norme(d), -l * .12), plus(base, norme(d), l * .86), .013, .006, axe, os=os, det='petit')
# une petite plume qui vole toute seule
@recette('plumelet', 'oiseau')
def _(m): c, bl = '#e8f0ff', '#5ab0ff'; b = poussin(m, c, '#ffffff', r=(.26, .27, .25), patte=bl, aile=False, y=.4, bec_='#ffc94a'); b.visage(VIOLET, v=.02, bouche=None, joues='#ffb8d0'); bec(b, -.2, .035, .06); grandeplume(m, b.haut(.8, -.05), (.3, 1, -.2), .5, .13, c, bl, 'tete'); [m.pointe((.22, .42, 0), d, l, .075, co, ep=.024, os='aile', mir=True, profil=PLUME, attache=l == .32) for d, l, co in (((1, .5, -.1), .32, c), ((1, .1, -.1), .28, bl), ((.9, -.3, -.1), .22, c))]; b.queue_plumes([bl, c], .26, .06)
# il plane si haut qu'il touche les nuages
@recette('plumeciel', 'oiseau')
def _(m): c, bl = '#dce8fc', '#5ab0ff'; b = piaf(m, c, '#ffffff', bec='#ffc94a', patte=bl, t=(.24, .22, .22), corps=(.2, .23, .2), haut=.26, ailes=[bl, c, '#ffffff'], env=.62, monte=.35, larg=.09); b.visage(VIOLET, bouche=None); bec(b, -.34, .034, .075); b.huppe([bl, '#ffffff'], .28, .055, n=5, ecart=24, arriere=-.5); b.queue_plumes([bl, c, '#ffffff'], .38, .06, n=5); [m.boule((x, y, z), (r, r * .72, r), '#ffffff', os='patte') for x, y, z, r in ((0, .1, .02, .15), (.15, .08, 0, .11), (-.15, .08, 0, .11), (.26, .06, 0, .07), (-.26, .06, 0, .07))]; b.poitrail('#ffffff', .09)
# le gardien du temple du ciel ; ses ailes font briller l'air
@recette('plumazur', 'oiseau')
def _(m): c, bl, j = '#d4def0', '#3f9cf8', '#ffd84a'; b = piaf(m, c, '#ffffff', bec=j, patte=j, t=(.24, .22, .22), corps=(.25, .3, .22), haut=.2, ailes=[bl, '#8fd0ff', '#ffffff'], env=.76, monte=.75, larg=.105, r=.026); b.visage(bl, bouche=None, sourcil=20, blanc='#eaf6ff'); bec(b, -.34, .042, .1); b.couronne(j, bl, r=.1, h=.1); b.huppe([bl, '#ffffff', '#8fd0ff'], .34, .06, n=5, ecart=22, arriere=-.8); b.queue_paon([bl, '#d4e8ff'], l=.5, n=5, oeil=j); b.collier(j, bl, 'losange'); b.etoiles('#8fe0ff', 5, .05); b.poitrail('#ffffff', .1); b.bulles('#bfeaff', ou=((.5, 1.0, 0, .02), (-.52, .92, 0, .024), (.6, .6, 0, .018), (-.6, .5, 0, .018)), os='aile')
# un petit soleil qui réchauffe les mains froides
@recette('soleilou', 'bipede')
def _(m): j, o = '#ffd23f', '#ff9a3a'; b = rond(m, j, '#fff6c0', r=(.29, .29, .27), y=.44, pied=o); soleil(b, b.C, 12, .2, .075, (o, '#ffe27a')); b.visage(VIOLET, v=-.02, joues='#ff8a5a', bouche='ouverte', l=.12); b.bras(o, '#fff6c0', r=.044, bas=.0, y=-.15, sort=.12, avant=.2); [m.boule((x, .4 + .07 * k, .36), .016, '#ffb43a', os='bras', mir=True, lum=True) for k, x in enumerate((.38, .4, .37))]
# il se lève tôt pour réveiller les fleurs
@recette('soleilard', 'bipede')
def _(m):
    j, o = '#f0c23a', '#ff8a3a'; b = debout(m, j, '#fff6c0', t=(.28, .26, .25), corps=(.22, .22, .18), pied=o, main=o, r=.05); soleil(b, b.T, 16, .24, .07, (o, '#ffe27a', '#ffb43a', '#ffe27a')); b.masque('#fff0a0', 'rond').visage(VIOLET, v=.0, bouche='ouverte', l=.1, joues='#ff8a5a', sourcil=-6); m.forme('cylindre', (0, .5, .02), (.17, .03, .15), o, det='fin')
    for x, h, r, c, q in ((.42, .2, .085, '#ff8fb8', '#ffe27a'), (-.42, .14, .075, '#ffffff', '#ffd23f')): m.fuseau((x, .02, .26), (x, h, .26), .014, .012, '#5fae52'); m.fleur((x, h + .03, .27), r, c, q, incline=40); [m.feuille((x, .05, .26), (s, .6, 0), .1, .04, '#7fc45a', nervure=False) for s in (1, -1)]

# ================================================================ les fonds marins et l'épave
def ancre(m, p, t, c, bout):
    """une ancre : l'anneau, la verge, le jas et les deux bras"""
    m.fuseau(plus(p, (0, -.3 * t, 0)), plus(p, (0, .26 * t, 0)), .05 * t, .042 * t, c, det=None); anneauPlat(m, plus(p, (0, .34 * t, 0)), .075 * t, .024 * t, bout, n=12); m.fuseau(plus(p, (-.18 * t, .18 * t, 0)), plus(p, (.18 * t, .18 * t, 0)), .032 * t, .032 * t, c); [m.boule(plus(p, (q * .19 * t, .18 * t, 0)), .044 * t, bout) for q in (-1, 1)]
    for s in (-1, 1): P = [plus(p, (s * math.sin(a) * .3 * t, -.02 * t - math.cos(a) * .28 * t, 0)) for a in (0, .5, 1.0, 1.45)]; m.chemin(P, .05 * t, .034 * t, c, det=None); m.pointe(plus(P[-1], (s * -.01, -.04 * t, 0)), (s * .25, 1, 0), .17 * t, .075 * t, bout)
# une petite ancre qui s'accroche à tout ce qui bouge
@recette('ancrinou', 'fantome')
def _(m): c, g = '#5a6a8a', '#a8b2c2'; b = Bete(m, c, g, m.boule((0, .52, .02), (.24, .24, .21), c, det='fin')); ancre(m, (0, .54, -.06), 1.5, g, '#ffd23f'); b.visage(VIOLET, v=.0, crocs=1, bouche='ouverte', l=.12, joues='#ff9ab0'); b.boulons('#dfe8f4', t=.018); m.boule((.24, .5, .12), .055, c, os='bras', mir=True, attache=True); b.volutes('#8fd0f0', ou=((.44, .3), (-.46, .34)), os='queue')
# elle garde l'entrée des épaves au fond de la mer
@recette('ancrabysse', 'fantome')
def _(m):
    c, g = '#4a5a78', '#8a98ae'; b = Bete(m, c, g, m.boule((0, .64, .03), (.27, .26, .23), c, det='fin')); ancre(m, (0, .62, -.07), 1.95, g, '#ffd23f'); b.visage('#4fe0d8', blanc='#d0fff8', v=.02, sourcil=24, crocs=2, l=.15); b.boulons('#dfe8f4'); m.disque(b.C, 0, .62, .05, .05, '#ffd23f', h=.02)
    for i in range(11): a = math.radians(i * 33); m.forme('cylindre', (math.sin(a) * .34, .36 + i * .055, math.cos(a) * .26 - .05), (.05, .02, .032), '#c4cedc', rot=[90 if i % 2 else 10, 0, math.degrees(a)], os='queue' if i < 5 else 'bras', det='petit' if i % 2 else None)      # sa chaîne
    [m.boule((x, y, .06), r, '#7fae5a') for x, y, r in ((.42, .5, .035), (-.4, .42, .04), (.12, .1, .04), (-.2, .15, .035))]
def abysse(m, c, v, r, y, nag='#5a6a9a', **k): return poisson_(m, c, v, nag, r=r, y=y, **k)
def leurre(m, b, P, r, j): m.chemin(P, .02, .013, b.c, det=None); m.boule(P[-1], r, j, lum=True, det='fin'); m.boule(plus(P[-1], (0, 0, r * .6)), r * .55, '#ffffff', lum=True)
def dents(m, E, v, l, n, h, w=.022):
    for i in range(n): x = -1 + 2 * i / (n - 1); p, _ = E.point(x * l, v + abs(x) * .06); m.pointe(p, (0, 1 if i % 2 else -1, .15), h * (1.2 if i % 2 else .8), w, '#ffffff', os=E.os)
# un petit poisson des profondeurs avec une lumière sur le front
@recette('abyssou', 'poisson')
def _(m): c, j = '#2f4068', '#ffe27a'; b = abysse(m, c, '#6a7aae', (.29, .27, .3), .48); b.visage('#7fc0ff', v=.06, r=.28, bouche='chat', crocs=1, l=.11, joues='#7a6ac0'); leurre(m, b, [(0, .74, .12), (0, .88, .16), (0, .94, .28), (0, .86, .38)], .055, j); b.taches('#4fe0e8', 6, .022, lum=True, angles=((80, 10), (-80, 10), (105, 0), (-105, 0), (130, 10), (-130, 10)))
# sa lanterne attire les curieux dans le noir
@recette('abyssomb', 'poisson')
def _(m): c, j = '#26365a', '#ffe27a'; b = abysse(m, c, '#4a5a8a', (.33, .32, .35), .54, dos=.3, queue=.3); b.visage('#ffe27a', v=.18, r=.22, blanc='#fff6c0', sourcil=16, bouche=None); m.masque(b.C, 0, -.34, .62, .28, '#141c34'); dents(m, b.C, -.3, .5, 8, .075); leurre(m, b, [(0, .84, .1), (.03, 1.04, .16), (.08, 1.12, .34), (.08, 1.0, .46)], .085, j); m.forme('cylindre', (.08, 1.07, .46), (.06, .02, .06), '#5a6a9a'); b.taches('#4fe0e8', 6, .025, lum=True, angles=((80, 16), (-80, 16), (105, 4), (-105, 4), (130, 16), (-130, 16)))
# au plus profond de la mer, il est la seule lumière
@recette('abyssolux', 'poisson')
def _(m): c, j = '#1f2d4a', '#ffe27a'; b = abysse(m, c, '#3a4a78', (.36, .35, .4), .6, nag='#4a5a94', dos=.38, queue=.36); b.lueurs('#fff0a0', v=.18, sourcil=22, haut=1.05); m.masque(b.C, 0, -.34, .7, .32, '#0f1628'); dents(m, b.C, -.28, .58, 10, .1, .026); L = (0, 1.14, .5); leurre(m, b, [(0, .93, .1), (0, 1.16, .16), (0, 1.28, .34), L], .12, j); soleil(b, Boule(L, (.12, .12, .1), 'corps'), 10, .1, .03, ('#fff3b8', j)); [leurre(m, b, [(s * .16, .88, .1), (s * .32, 1.02, .16), (s * .42, .96, .26)], .05, '#7fe8f0') for s in (1, -1)]; b.fissures('#ffe27a', ou=((80, 0), (-80, 0), (110, 15), (-114, 10), (145, 0), (-150, 10))); b.piquants('#4a5a94', .14, .05, ou=(), milieu=(60, 35, 10))
def calmar(m, c, v, r=(.25, .22, .23), y=.48, manteau=.42, L=.12, t=.045, nag=.2):
    """un calmar : le manteau pointu, deux nageoires, huit bras"""
    tentacules(m, y - .16, .17, L, t, c, clair(c, .35), v, releve=.08); T = m.boule((0, y, 0), r, c, det='fin', tete=True); M = m.goutte((0, y + r[1] * .3 + manteau * .5, -.02), (r[0] * .92, manteau * .72, r[2] * .92), c, profil=OEUF, det='fin'); h = y + r[1] * .3 + manteau * .9; m.pointe((.06, h, -.03), (1, .35, -.1), nag, nag * .5, clair(c, .2), ep=.03, os='bras', mir=True, profil=PETALE, attache=True); return Bete(m, c, v, M, T)
# un petit calmar qui crache de l'encre quand il a peur
@recette('calmarin', 'tentacules')
def _(m): c = '#e86a8a'; b = calmar(m, c, '#ffd6e0', r=(.27, .23, .245), y=.44, manteau=.36, L=.08); b.visage(VIOLET, v=.02, r=.27, bouche='o', l=.045, joues='#ffb0c0', sourcil=-10); b.taches('#ffd6e0', 6, .035); [m.boule((x, y, z), r, '#3a3048') for x, y, z, r in ((.34, .2, .26, .06), (.44, .27, .22, .045), (.38, .33, .2, .032), (-.4, .18, .2, .045), (-.46, .26, .16, .03))]
# il change de couleur selon son humeur
@recette('calmarage', 'tentacules')
def _(m):
    c = '#e86a8a'; b = calmar(m, c, '#ffd6e0', y=.5, manteau=.48, L=.14, nag=.26); b.visage(VIOLET, v=.0, l=.13, sourcil=6); M = b.C
    for i, co in enumerate(('#ffa84a', '#ffe06a', '#6ad8a0', '#6a9af0')): u = -.2 + i * .28; q = M._r(u); m.forme('tour', (0, M.c[1] + u * M.r[1], -.02), (q * M.r[0] * 1.03, .042, q * M.r[2] * 1.03), co, profil=[[-1, 1.04], [1, .95]], det='fin')
    b.taches('#a87af0', 5, .035, E=b.T, angles=((75, 20), (-78, 14), (120, 20), (-125, 10), (180, 10)))
# un calmar géant qui raconte des histoires aux marins
@recette('calmarax', 'tentacules')
def _(m):
    c = '#cc5d79'; b = calmar(m, c, '#ffd6e0', r=(.31, .27, .28), y=.6, manteau=.52, L=.22, t=.062, nag=.3); b.visage(VIOLET, v=.04, bouche='ouverte', l=.14, sourcil=8, r=.23); b.taches('#e88aa0', 8, .05); m.forme('cylindre', (0, 1.17, -.02), (.17, .035, .17), '#2f3a5a', det='fin'); m.goutte((0, 1.24, -.02), (.18, .07, .18), '#ffffff', profil=[[-1, .85], [.2, 1], [1, .7]], det='fin'); m.forme('cylindre', (0, 1.18, .14), (.03, .02, .03), '#ffd23f', rot=[90, 0, 0])
    m.fuseau((.26, .5, .1), (.36, .42, .24), .055, .045, c, os='bras', mir=True); m.fuseau((.36, .42, .24), (.2, .4, .34), .045, .04, c, os='bras', mir=True)
    for s in (1, -1): m.forme('boite', (s * .1, .42, .39), (.1, .012, .075), '#fff4dc', rot=[-28, 0, s * 12], os='bras'); m.forme('boite', (s * .1, .404, .383), (.11, .01, .085), '#8a4a34', rot=[-28, 0, s * 12], os='bras')      # son livre d'histoires
def barque(m, c, r, y, l):
    """une coque de bateau et ses planches"""
    C = m.goutte((0, y, 0), (r, .2, l), c, profil=[[-1, .35], [-.7, .62], [-.2, .88], [.4, 1], [1, 1.03]], det='fin'); [m.forme('tour', (0, y - .1 + .1 * i, 0), (r * (.86 + .07 * i), .012, l * (.86 + .07 * i)), sombre(c, .3), profil=[[-1, 1], [1, 1]], det='fin') for i in range(3)]; m.forme('cylindre', (0, y + .2, 0), (r * 1.06, .04, l * 1.06), clair(c, .25), det='fin'); return C
# un petit morceau de bateau qui flotte et qui rêve de voyages
@recette('epavou', 'fantome')
def _(m): c, t = '#8a7a5a', '#9affef'; C = barque(m, c, .3, .42, .3); b = Bete(m, c, '#d8c8a8', C, Boule((0, .42, .02), (.28, .22, .29), 'corps')); b.lueurs(t, v=.1, r=.22, bouche='chat', l=.1, coulB=t); m.fuseau((0, .6, -.05), (.03, 1.0, -.06), .024, .018, '#6a5a40', os='tete', attache=True); m.pointe((.03, .98, -.06), (.9, -.7, 0), .34, .13, '#f0e8d0', ep=.02, os='tete', profil=FEUILLE); etoile5(m, (.13, .87, -.03), .05, t, 'tete'); m.boule((.3, .42, .1), .055, '#a89470', os='bras', mir=True, attache=True); [m.pointe((x, .24, z), (x, -1, 0), .16, .035, t, os='queue', profil=GOUTTE, lum=True) for x, z in ((0, 0), (.12, .06), (-.12, .06), (.06, -.12), (-.07, -.12))]; b.bulles(t, ou=((.38, .8, 0, .025), (-.36, .7, 0, .02), (-.3, .9, 0, .016)))
# ses voiles déchirées gonflent sous le vent des fantômes
@recette('epavoile', 'fantome')
def _(m):
    c, t = '#6f6248', '#9affef'; C = barque(m, c, .33, .4, .38); b = Bete(m, c, '#d8c8a8', C, Boule((0, .4, .04), (.31, .22, .35), 'corps')); b.lueurs(t, v=.12, r=.22, sourcil=22, bouche='sourire', crocs=2, l=.16, coulB=t); m.fuseau((0, .55, -.04), (0, 1.34, -.06), .03, .02, '#54482f', os='tete', attache=True); m.fuseau((-.32, 1.22, -.05), (.32, 1.22, -.05), .018, .018, '#54482f', os='tete')
    for i, x in enumerate((-.27, -.16, -.05, .06, .17, .28)): m.pointe((x, 1.22, -.04), (x * .15, -1, .34), (.42, .5, .36, .52, .44, .34)[i], .075, '#e8e0c8' if i % 2 else '#d4c8a8', ep=.02, os='tete', profil=[[-1, .85], [.0, 1], [.55, .8], [1, .1]])
    m.pointe((0, 1.33, -.06), (1, .15, -.2), .2, .06, t, ep=.014, os='tete', lum=True); m.pointe((.28, .5, -.1), (1, .25, -.2), .34, .07, '#8a7a5a', ep=.025, os='bras', mir=True, profil=PLUME, attache=True); [m.pointe((x, .22, z), (x, -1, -.2), .2, .045, t, os='queue', profil=GOUTTE, lum=True) for x, z in ((0, .1), (.14, 0), (-.14, 0), (.07, -.16), (-.08, -.16))]; b.feux(['#3fd8c8', t, '#f0fffc'], ((.5, .8), (-.5, .9)), l=.2); b.fissures(sombre(c, .5), ou=((70, 10), (-75, 0)), lum=False)
# un grand hippocampe qui galope sur les vagues
@recette('hippoceane', 'serpent')
def _(m): c, j = '#5ab0d8', '#ffe27a'; b = hippo(m, c, '#ffffff', '#3a8ac0', t=(.22, .2, .21), y=.92, corps=(.18, .25, .16)); b.visage(VIOLET, v=.1, bouche=None, r=.27, sourcil=8); [m.pointe((0, 1.08 - .13 * i, -.1 - .02 * (i % 2)), (0, .5 - .2 * i, -1), .24, .08, ('#ffffff', '#bfe8fa')[i % 2], ep=.03, os='tete' if i < 3 else 'corps', profil=GOUTTE) for i in range(6)]; b.couronne(j, '#4fd0e8', r=.09, h=.1); m.pointe((.14, .62, -.02), (1, .55, -.3), .34, .1, '#8fd4f0', ep=.025, os='bras', mir=True, profil=PETALE, attache=True); m.pointe((.14, .6, -.01), (1, .1, -.3), .26, .08, '#ffffff', ep=.022, os='bras', mir=True, profil=PETALE); [m.boule((pol(a)[0] * .27, .05, .02 + pol(a)[2] * .25), (.1, .07, .1), ('#6ac0e8', '#ffffff')[k % 2], os='anneau.3') for k, a in enumerate(range(0, 360, 36))]

# ================================================================ la jungle
# un perroquet qui répète tout… surtout les blagues
@recette('perroquin', 'oiseau')
def _(m): v, j, r = '#3ad06a', '#ffd23f', '#e84a4a'; b = piaf(m, v, j, bec='#4a4450', patte='#8a8494', t=(.28, .25, .245), corps=(.21, .21, .19), ailes=[r, '#3a8af0', v]); b.masque('#fff6dc', 'yeux').visage(VIOLET, v=.0, bouche=None, joues='#ff9a9a'); m.bec(b.T, -.32, .055, .12, '#4a4450', ouvert=True); b.huppe([r, j, v], .22, .055, n=4, ecart=24); [m.boule((x, y, .1), q, '#ffffff', os='tete') for x, y, q in ((.36, .74, .02), (.42, .82, .03))]; m.boule((.54, .95, .08), (.13, .09, .03), '#ffffff', os='tete', det='fin'); [m.boule((.54 + q * .055, .95, .11), .018, ENCRE, os='tete', det='petit') for q in (-1, 0, 1)]
# ses plumes ont toutes les couleurs de la jungle
@recette('perroquadore', 'oiseau')
def _(m): v, j, r = '#33b75d', '#ffd23f', '#e84a4a'; b = piaf(m, r, j, bec='#fff0d8', patte='#6a6474', t=(.25, .23, .225), corps=(.23, .27, .2), haut=.2, ailes=['#3a6af0', '#4fc0f0', v, j], env=.6, monte=.5, larg=.09, r=.024); b.masque('#ffffff', 'yeux').visage(VIOLET, bouche=None, sourcil=12); m.bec(b.T, -.34, .058, .13, '#fff0d8'); b.huppe([v, '#4fc0f0', j, r], .3, .06, n=7, ecart=22); b.queue_plumes([v, '#3a6af0', r, j], .6, .06, n=5, monte=-.2, ecart=16); b.poitrail(j, .1); [m.tache(b.C, a, e, .03, .03, co, angles=True) for a, e, co in ((100, 20, v), (-100, 20, v), (140, 30, '#3a6af0'), (-140, 30, '#3a6af0'), (180, 10, j))]
def coco(b, c, n=16):
    """les fibres d'une noix de coco"""
    for i in range(n):
        a = i * 137.5; e = -40 + (i * 37) % 110
        if abs((a + 180) % 360 - 180) > 52 or e > 52: b.m.tache(b.C, a, e, .008, .05, clair(c, .22) if i % 2 else sombre(c, .22), angles=True, tourne=(i * 53) % 40 - 20, ep=.008)
    return b
# une petite noix de coco qui roule jusqu'à la mer
@recette('cocotin', 'bipede')
def _(m): c = '#8a5a3a'; b = rond(m, c, r=(.32, .32, .31), y=.41, pied='#f0e0c8', ventre=None); m.masque(b.C, 0, -.05, .74, .62, '#f0e0c8'); b.visage(VIOLET, v=.0, bouche='ouverte', joues='#ffb0a0', l=.11); coco(b, c); [m.tache(b.C, x, y, .035, .035, '#4a2e1c', ep=.012) for x, y in ((0, .72), (.12, .82), (-.12, .82))]; b.pousse('#5fae52', 1, .2, .08); m.boule((.31, .36, .1), .058, c, os='bras', mir=True, attache=True); m.boule((0, .015, .0), (.4, .03, .36), '#f4dca0', det='fin'); m.boule((.36, .02, .2), (.12, .025, .12), '#6ac8f0', det='fin')
# des palmes poussent sur sa tête : il fait de l'ombre aux voyageurs
@recette('cocopalme', 'bipede')
def _(m): c, v = '#8a5a3a', '#5fae52'; b = debout(m, c, '#f0e0c8', t=(.29, .27, .265), corps=(.21, .21, .18), pied='#6a4428', main='#f0e0c8', r=.046); b.masque('#f0e0c8', 'rond').visage(VIOLET, bouche='chat', l=.1); palmes(m, b.haut(.86), .5, .13, v, n=9, monte=.5); [m.boule(plus(b.haut(.82), (math.sin(a) * .13, .0, math.cos(a) * .12)), .06, '#6a4428', os='tete') for a in (.5, 2.2, -.6, -2.4)]; coco(Bete(m, c, c, b.T), c, 10); [m.pointe((pol(a)[0] * .15, .3, pol(a)[2] * .13), (pol(a)[0] * .5, -1, pol(a)[2] * .5), .17, .045, v if k % 2 else '#7fc86a', ep=.014, det='petit' if k % 2 else None) for k, a in enumerate(range(0, 360, 30))]
# un palmier géant qui marche lentement sur la plage
@recette('cocogeant', 'bipede')
def _(m):
    c, v = '#8f6444', '#5fae52'; P = [[-1, 1.12], [-.86, .98], [-.84, 1.06], [-.6, .88], [-.58, .98], [-.3, .84], [-.28, .92], [0, .8], [.02, .88], [.3, .76], [.32, .84], [.6, .74], [.62, .8], [1, .7]]; C = m.goutte((0, .56, 0), (.25, .46, .235), c, profil=P, det='fin'); b = Bete(m, c, '#f0e0c8', C, Boule((0, .6, 0), (.23, .24, .215), 'corps')); m.masque(b.T, 0, .06, .8, .6, '#f0e0c8'); b.visage(VIOLET, v=.12, r=.27, haut=1.1, sourcil=8, l=.13); h = (0, 1.0, 0); palmes(m, h, .62, .15, v, n=10, monte=.45); palmes(m, plus(h, (0, .04, 0)), .4, .11, '#7fc86a', n=6, monte=1.1); [m.boule((math.sin(a) * .17, .95, math.cos(a) * .16), .075, '#6a4428', os='tete') for a in (.5, 1.8, 3.1, -.6, -1.9)]
    m.pied(.16, .07, .12, .08, .15, sombre(c, .2), 'jambe'); m.chemin([(.2, .6, .04), (.36, .5, .1), (.4, .36, .16)], .05, .045, c, os='bras', mir=True, attache=True); m.boule((.4, .34, .17), .07, '#f0e0c8', os='bras', mir=True); m.boule((0, .02, 0), (.4, .035, .36), '#f4dca0', det='fin')
def singe(m, c, v, **k):
    b = debout(m, c, v, pied=v, main=v, **k); T = b.T; m.boule((T.r[0] * 1.02, T.c[1] + .02, T.c[2] - .01), (.075, .09, .04), c, os='tete', mir=True); m.boule((T.r[0] * 1.04, T.c[1] + .02, T.c[2] + .02), (.048, .062, .025), v, os='tete', mir=True); b.masque(v, 'coeur'); return b
# un petit singe qui se balance sur les lianes au clair de lune
@recette('singelune', 'bipede')
def _(m):
    c, v, j = '#a87a5a', '#f0d8b8', '#ffd23f'; b = singe(m, c, v, t=(.27, .24, .24), corps=(.19, .2, .17), r=.045); b.visage(VIOLET, bouche='ouverte', nez='#6a4a38', l=.09, joues='#ffb09a'); b.houppette(c, .15); m.tache(b.T, 0, .66, .06, .06, j, couche=2, lum=True, ep=.016); m.tache(b.T, .1, .72, .05, .05, c, couche=4, ep=.018); b.queue_spirale(c, v, 1.3)
    m.chemin([(.5, 1.36, .02), (.47, 1.1, .04), (.5, .8, .04), (.46, .5, .06), (.49, .24, .05)], .018, .015, '#5fae52', os='bras', det=None); [m.feuille((.48, y, .05), (s, .3, .2), .13, .05, '#7fc86a', os='bras', nervure=False) for y, s in ((1.2, 1), (1.0, -1), (.66, 1), (.36, -1))]; m.fuseau((.34, .36, .1), (.48, .5, .06), .042, .04, c, os='bras'); m.boule((.47, .52, .06), .055, v, os='bras')
# il fait des farces à tous les Animones de la jungle : la peau de banane
@recette('singerie', 'bipede')
def _(m):
    c, v = '#8f6244', '#f0d8b8'; b = singe(m, c, v, t=(.27, .24, .24), corps=(.24, .26, .2), r=.055); b.visage(VIOLET, nez='#6a4a38', sourcil=18, bouche='ouverte', crocs=2, l=.13); b.houppette('#b08058', .2); b.queue_chat(c, v, t=1.3, r=.04); b.poitrail(v, .09); b.noeud('#e84a4a', .8)
    p = (.42, .32, .2); [m.chemin([p, plus(p, (q * .05, .08, .03)), plus(p, (q * .1, .19, .02))], .028, .014, '#ffd84a', os='bras') for q in (-1, 0, 1)]; m.boule(p, .03, '#8a6a2a', os='bras'); m.pointe((-.42, .3, .2), (-.3, 1, .3), .1, .05, '#ffd84a', os='bras'); [m.pointe((-.42, .3, .2), (math.sin(a), -.5, math.cos(a)), .13, .03, '#f0c02a', ep=.014, os='bras') for a in (.3, 1.9, 3.5, 5.0)]
def papaye(m, c, r, y, **k): return rond(m, c, r=r, y=y, profil=[[-1, .3], [-.9, .6], [-.65, .9], [-.3, 1], [.1, .92], [.45, .74], [.75, .52], [.95, .26], [1, 0]], ventre=None, **k)
# un fruit tout rond qui sent bon les vacances
@recette('papayou', 'bipede')
def _(m): c, v = '#ffa84a', '#5fae52'; b = papaye(m, c, (.33, .35, .31), .42, pied=v); b.visage(VIOLET, v=-.14, joues='#ff7a5a', bouche='ouverte', l=.11); m.masque(b.C, 0, .74, .3, .24, '#a8c85a'); h = b.haut(.92); m.fuseau(h, plus(h, (.02, .1, 0)), .028, .022, '#8a6a3a', os='tete'); [m.feuille(plus(h, (0, .06, 0)), d, .24, .09, co, os='tete') for d, co in (((1, .5, .2), v), ((-1, .5, .2), '#7fc86a'), ((0, .7, -1), v))]; m.fleur((.2, .72, .17), .085, '#ff8fb8', '#ffe27a', os='tete', incline=40); b.bras(c, '#ffe0a8', r=.045, bas=.05, y=-.25, sort=.1); b.reflet('#ffe0a8'); b.taches('#ffc87a', 6, .03, angles=((90, 20), (-94, 10), (130, 30), (-135, 20), (180, 10), (155, -20)))
# il distribue ses graines partout dans la jungle
@recette('papayeur', 'bipede')
def _(m):
    c, v = '#e8963f', '#5fae52'; b = papaye(m, c, (.36, .42, .33), .5, pied=v, rp=.1); b.visage(VIOLET, v=.06, r=.21, haut=1.0, l=.12, sourcil=8, dv=.24); m.masque(b.C, 0, -.42, .56, .52, '#ff8a5a'); m.masque(b.C, 0, -.42, .42, .4, '#ffc87a', sort=.035); [m.goutte((x, y, .345 - abs(x) * .3), (.024, .03, .02), '#2f2838', profil=OEUF) for x, y in ((0, .4), (.06, .36), (-.06, .36), (.035, .29), (-.035, .29), (0, .34), (.0, .24))]; palmes(m, b.haut(.95), .36, .11, v, n=7, monte=.6); b.bras(c, '#ffe0a8', r=.055, bas=.04, y=-.1, sort=.14, avant=.14)
    [m.goutte((x, y, z), (.026, .034, .026), '#2f2838', os='bras', profil=OEUF) for x, y, z in ((.44, .52, .24), (.52, .62, .2), (.56, .48, .16), (-.46, .54, .24), (-.54, .62, .18), (-.58, .46, .12))]
def cameleon(m, c, v, iris, corps=(.15, .18, .26), haut=.2):
    """un caméléon : les yeux en tourelle, le grand sourire"""
    b = quadru(m, c, v, c, t=(.25, .22, .26), corps=corps, haut=haut, r=.046, z=.16); T = b.T
    for s in (1, -1): E = m.boule((s * .2, T.c[1] + .07, T.c[2] + .1), (.1, .1, .1), clair(c, .2), os='tete', det='fin'); m.disque(E, s * .22, .05, .066, .07, '#ffffff', h=.006); m.disque(E, s * .16, .05, .044, .052, iris, h=.026); m.disque(E, s * .14, .05, .024, .034, ENCRE, h=.042); m.disque(E, s * .14 - .16, .3, .015, .017, '#ffffff', h=.06, det='petit')
    return b
# il prend la couleur des feuilles pour jouer à cache-cache
@recette('cameleaf', 'quadrupede')
def _(m): c, j = '#7fd36b', '#ffe27a'; b = cameleon(m, c, '#e8f7c8', VIOLET); m.bouche(b.T, -.32, .11, creux=.03); m.joues(b.T, .52, -.24, .045); m.feuille(b.haut(.8, -.06), (0, 1, -.5), .26, .13, '#5fae4a', os='tete', ep=.03); [m.feuille(b.C.vers(a, e)[0], (d, .8, -.3), .2, .09, co) for a, e, d, co in ((60, 60, .8, '#5fae4a'), (-60, 60, -.8, '#5fae4a'), (120, 60, .7, '#8fd86a'), (-120, 60, -.7, '#8fd86a'), (180, 60, 0, '#5fae4a'))]; b.taches('#5fae4a', 5, .035, angles=((85, 0), (-88, 5), (120, 0), (-125, 5), (150, 20))); b.queue_spirale(c, j, 1.15)
# il devient tout brillant quand il est fier
@recette('cameleclat', 'quadrupede')
def _(m): c, j = '#6fb95e', '#ffe27a'; b = cameleon(m, c, '#e8f7c8', '#e8902a', haut=.25, corps=(.18, .21, .29)); m.bouche(b.T, -.32, .13, creux=.035); b.lame_front(j, .34, .1, y=.6, z=-.08, d=(0, 1, -.6)); b.piquants(j, .13, .06, ou=(), milieu=(85, 65, 45, 25), lum=True); [m.tache(b.C, q * a, e, .035, .06, ARC[k % 7], angles=True, lum=True, ep=.014) for q in (1, -1) for k, (a, e) in enumerate(((62, 12), (80, 30), (98, 8), (116, 30), (134, 8), (152, 26)))]; b.etoiles(j, 5, .045, E=b.T); b.queue_spirale(c, j, 1.4); b.collier(j, '#ff8fb8')
# elle éclaire les sentiers de la jungle la nuit
@recette('libelluciole', 'insecte')
def _(m):
    c, j = '#a8d85a', '#ffe27a'; b = bestiole(m, c, '#ffffff', c2='#7aa83a', t=(.25, .22, .225), corps=(.14, .17, .13), y=.14); b.visage(VIOLET, r=.28, l=.1, joues='#ffd0a0'); b.antennes('#7aa83a', j, r=.045, os='antenne', lum=True); e = b.epaule(.5, .5, -.7)
    for k, (d, l, w) in enumerate((((1, .75, -.25), .58, .1), ((1, .1, -.25), .5, .09))): m.pointe(plus(e, (0, 0, -.02)), d, l, w, '#e4fbe0', ep=.014, os='aile', mir=True, profil=PLUME, attache=k == 0); m.fuseau(e, plus(e, norme(d), l * .9), .009, .005, c, os='aile', mir=True, det='petit')
    P = [(0, .3, -.13), (0, .28, -.34), (0, .32, -.54), (0, .42, -.7)]; m.chemin(P, .075, .055, c, os='queue', attache=True, det=None); [m.forme('sphere', p, (.08, .08, .035), j, os='queue') for p in P[1:3]]; m.boule((0, .46, -.75), .1, j, os='queue', lum=True, det='fin'); b.bulles(j, ou=((.46, .9, 0, .02), (-.46, .8, 0, .024), (.52, .3, 0, .018), (-.5, .36, 0, .016)), os='aile')

# ================================================================ les légendaires de l'Archipel
def vague(m, p, d, l, w, c, ecume, os): m.pointe(p, d, l, w, c, ep=w * .45, os=os, profil=GOUTTE); e = plus(p, norme(d), l * .88); m.boule(e, w * .5, ecume, os=os); m.boule(plus(e, (0, -w * .4, w * .3)), w * .32, ecume, os=os, det='petit')
# le gardien des marées : il fait monter et descendre la mer en respirant
@recette('mareon', 'serpent')
def _(m):
    c, e, j = '#3a7ab8', '#e6f6ff', '#ffe27a'; b = ver(m, c, e, '#4f94d0', t=(.27, .24, .25), y=.86, R=(.24, .22, .19, .15, .1), long=.74, corps=(.22, .3, .2), bras='#8fd0f0'); b.visage(VIOLET, v=.06, sourcil=10, l=.18, crocs=2); [vague(m, b.haut(.8, -.02), (s * .7, 1, -.35), .36, .09, '#5ab0e8', '#ffffff', 'tete') for s in (1, -1)]; vague(m, b.haut(.9, -.02), (0, 1, -.35), .42, .1, '#8fd8f8', '#ffffff', 'tete'); b.couronne(j, '#4fe0f0', r=.11, h=.11); [m.pointe((.24, b.T.c[1] - .02, 0), (1, d, -.4), .3, .08, '#8fd8f8', ep=.024, os='tete', mir=True, profil=PETALE) for d in (.5, .05)]
    for o, p, r in b.P: m.pointe(plus(p, (0, r * .8, 0)), (0, 1, -.7), r * 1.2, .08, '#8fd8f8', ep=.03, os=o, profil=GOUTTE); m.boule(plus(p, (0, r * 1.9, -r * .8)), r * .3, '#ffffff', os=o)
    [m.pointe(b.P[-1][1], (s * .8, .5, -1), .3, .1, '#8fd8f8', ep=.03, os='queue', profil=PETALE) for s in (1, -1)]; m.disque(b.C, 0, .1, .075, .075, j, h=.02, lum=True); m.tache(b.C, .2, .22, .06, .06, e, couche=6, ep=.02); [m.boule((pol(a)[0] * .34, .05, pol(a)[2] * .3), (.11, .07, .11), ('#5ab0e8', '#ffffff')[k % 2]) for k, a in enumerate(range(-120, 121, 30))]
# le roi de l'hiver éternel, il dort sous la banquise
@recette('blizzarion', 'griffon')
def _(m): c, bl = '#bfe0f4', '#5ab0ff'; b = quadru(m, c, '#ffffff', '#ffffff', t=(.28, .25, .25), corps=(.23, .22, .28), haut=.28, r=.075, cou=.05, griffes=bl); b.masque('#ffffff', 'coeur').museau('#ffffff', '#3a5a8a').visage(bl, blanc='#eaf6ff', sourcil=20, bouche='chat', l=.1); b.criniere('#ffffff', l=.24, w=.08, n=16, couls=['#ffffff', '#d4ecfa', '#8fd0ff'], rang=2); b.couronne('#dff4ff', bl, r=.14, h=.2, n=7); b.oreilles('ours', '#8fc8f0', h=.8); b.ailes(['#8fd0ff', '#dff0fc', '#ffffff'], env=.58, monte=.7, larg=.09, y=.5); b.cristauxdos(bl, .18, .055, ou=((110, 45), (140, 40)), milieu=(55, 30), lum=True); b.queue_chat(c, '#ffffff', t=1.2, r=.04); flocon(m, plus(b.Q, (0, .08, 0)), .13, bl, 'queue'); b.poitrail('#ffffff', .12)
# une créature de lumière pure qui n'apparaît qu'à midi, au sommet du temple
@recette('solaurion', 'griffon')
def _(m): c, o = '#ffe07a', '#ff8a3a'; b = quadru(m, c, '#ffffff', '#ffb43a', t=(.27, .25, .245), corps=(.19, .19, .26), haut=.31, r=.055, cou=.07, griffes='#ffffff'); b.visage(o, blanc='#ffffff', bouche='chat', l=.1, sourcil=10); soleil(b, b.T, 18, .27, .065, ('#fff3b8', o, '#ffe27a')); b.oreilles('chat', '#fff6d0', h=.9); b.etoile(b.T, 0, .56, .06, '#ffffff', face=True, branches=8); b.ailes(['#ffb43a', '#ffe27a', '#ffffff'], env=.62, monte=.9, larg=.09, y=.5); [m.tache(b.C, q * a, e, .045, .02, '#ffffff', angles=True, tourne=q * 30, lum=True) for q in (1, -1) for a, e in ((70, 30), (95, 10), (120, 34), (145, 12))]; b.queue_flamme([o, '#ffd84a', '#ffffff'], c, t=1.2); b.poitrail('#fff8dc', .11); [m.forme('cylindre', (.12, .17, z), (.07, .03, .07), '#ffffff', os=oo, mir=True, lum=True) for z, oo in ((.13, 'patte.av'), (-.2, 'patte.ar'))]
# né là où la lave rencontre la mer, dans un nuage de vapeur
@recette('pyrocean', 'dragon')
def _(m):
    n, o, bl = '#3a4a6a', '#ff7a2a', '#9ad8e8'; b = dragon_(m, n, bl, corne=bl, peau=o, t=(.27, .245, .25), corps=(.29, .34, .25), griffes='#ffd8a8', env=.6, h=.46); b.visage('#ffb43a', blanc='#fff0c0', v=.08, sourcil=18, l=.2, crocs=2); b.fissures(o, b.C, ou=((60, 30), (84, 10), (110, 30), (130, 0), (155, 25), (70, -20))); b.taches(bl, 6, .05, angles=((-60, 30), (-84, 8), (-110, 28), (-130, 0), (-155, 22), (-72, -20)), lum=True); b.flamme(FEU, l=.24, w=.08, langues=2, y=.88); vague(m, b.haut(.75, -.05), (-.8, 1, -.3), .28, .08, '#5ab8d8', '#ffffff', 'tete')
    b.queue_flamme(FEU, n, t=1.1, cote=1); vague(m, b.derriere(-.35), (-.8, .5, -.7), .5, .12, '#5ab8d8', '#ffffff', 'queue'); [m.boule((x, y, z), r, '#eef4fa') for x, y, z, r in ((.34, .08, -.1, .1), (-.34, .08, -.1, .11), (.24, .06, -.28, .1), (-.22, .06, -.3, .11), (0, .06, -.34, .1), (.42, .16, -.16, .06), (-.44, .18, -.16, .07))]
# une étoile de mer tombée du ciel ; elle repart une nuit par an
@recette('stellamar', 'bipede')
def _(m):
    c, j = '#ffb4d0', '#ffe27a'; O = (0, .56, 0); C = m.boule(O, (.27, .27, .17), c, det='fin', tete=True); b = Bete(m, c, '#fff6ea', C)
    for a, l, o in ((0, .46, 'tete'), (72, .44, 'bras'), (-72, .44, 'bras'), (146, .42, 'jambe'), (-146, .42, 'jambe')):
        t = math.radians(a); d = (math.sin(t), math.cos(t), 0); m.pointe(plus(O, d, .12), d, l, .17, c, ep=.12, os=o, profil=[[-1, 1], [-.3, .82], [.4, .5], [.85, .3], [1, 0]], attache=True); m.boule(plus(O, d, l + .1), .04, j, os=o, lum=True)
        [m.boule(plus((0, .56, .1 - .016 * k), d, .3 + .075 * k), .026 - .004 * k, '#fff6ea', os=o, det='petit') for k in range(4)]
    b.visage(VIOLET, v=.0, joues='#ff7aa8', bouche='chat', l=.1, r=.25); b.etoile(b.C, 0, .62, .05, j, face=True); [m.pointe((x, y, -.1), (x * 1.6, .9, -1), l, .045, co, ep=.016, os='queue', profil=GOUTTE, lum=True, attache=x == 0) for x, y, l, co in ((0, .6, .62, '#fff3b8'), (.12, .56, .46, j), (-.12, .56, .46, j), (.2, .5, .34, '#ffd0e4'), (-.2, .5, .34, '#ffd0e4'))]
