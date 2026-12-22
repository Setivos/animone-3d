"""Les corps tout prêts des Animones détaillés (demande de steve, 2026-12-22) : un corps par sorte d'animal (quatre pattes, debout, oiseau,
boule, goutte, fantôme, poisson, serpent, insecte, pieuvre, robot…), sur lequel les recettes (recettes3d*.py) posent un visage, des oreilles,
des cornes, des ailes, une queue, une couronne… Les morceaux de base viennent de tools/detail3d.py (même repère, mêmes mètres).

    b = quadru(m, '#f59ab8', '#ffeade'); b.visage('#8a3fae'); b.oreilles('chat', dedans='#a13f94'); b.queue_renard('#ffffff')

« k » = la taille par rapport à une tête de 28 cm : ce qu'on pose suit la taille de la tête (ou du corps, pour une boule).
"""
import math
from detail3d import (Modele, Boule, clair, sombre, melange, plus, norme, versHaut, tourner, orienter, ENCRE,      # noqa: F401
                      GOUTTE, OEUF, CLOCHE, FEUILLE, PLUME, PETALE, FLAMME, CRISTAL, CORNE)

RECETTES = {}      # id -> (squelette, fonction)
def recette(id_, squelette):
    def d(f): RECETTES[id_] = (squelette, f); return f
    return d

VIOLET = '#5a44c8'                                       # les yeux de la plupart des Animones
FEU = ['#f4511e', '#ff9a1f', '#ffe066']
FEU_BLEU = ['#1fb5b0', '#5fe8d8', '#dffff6']
FEU_VERT = ['#4fbf4a', '#9fe86a', '#eaffc8']
FEU_VIOLET = ['#7a5ae0', '#b09aff', '#efe6ff']
FEU_OR = ['#f0a020', '#ffd24a', '#fff3b8']
QUEUE = [[-1, .3], [-.65, .74], [-.15, 1], [.35, .84], [.72, .5], [1, 0]]
BOUT = [[-1, .86], [-.4, .72], [.3, .4], [1, 0]]
POIRE = [[-1, .55], [-.9, .8], [-.65, .97], [-.35, 1], [0, .9], [.3, .76], [.6, .66], [.82, .5], [.95, .28], [1, 0]]
HAUT_OEUF = [[-1, .45], [-.9, .72], [-.68, .92], [-.35, 1], [0, .97], [.35, .86], [.66, .66], [.87, .4], [.97, .18], [1, 0]]
HUPPE = [[-1, .2], [-.4, .72], [.15, 1], [.6, .66], [1, 0]]

def quatre(m, c, bas, x=.12, zav=.12, zar=-.2, haut=.3, r=.058, corps=(.18, .17, .27), y=.37, z=-.05, **pat):
    """le corps et les quatre pattes d'un animal"""
    C = m.boule((0, y, z), corps, c, det='fin')
    m.boule((0, y + .03, zav - .02), (corps[0] * .98, corps[1] * 1.04, corps[2] * .62), c)          # le poitrail
    m.boule((x * .95, y - .06, zar), (r * 1.55, corps[1] * .8, r * 1.9), c, os='patte.ar', mir=True)     # la cuisse
    m.patte(x, zav, haut, r, c, 'patte.av', pied=bas, **pat); m.patte(x * 1.04, zar, haut, r, c, 'patte.ar', pied=bas, **pat)
    for z_, o in ((zav, 'patte.av'), (zar, 'patte.ar')): m.fuseau((x * 1.005, .05, z_), (x * .98, haut * .52, z_), r * 1.02, r * 1.05, bas, os=o, mir=True, det='petit')
    return C

def serres(m, x, haut, c, r=.018, l=.09):
    """des pattes d'oiseau : la tige et quatre doigts"""
    m.fuseau((x, .03, .01), (x, haut, 0), r, r * 1.15, c, os='patte', mir=True, det='petit')
    for a in (-32, 0, 32, 180): m.pointe((x, .018, .01), (math.sin(math.radians(a)), 0, math.cos(math.radians(a))), l * (.6 if a == 180 else 1), r * 1.05, c, ep=r, os='patte', mir=True, det='petit')

def reflet(m, E, u=-.42, v=.3, r=.05, coul='#ffffff'):
    """la petite brillance d'un corps mouillé"""
    m.tache(E, u, v, r * .6, r * 1.25, coul, tourne=-25, couche=2, ep=.008); m.tache(E, u - .1, v - .2, r * .35, r * .4, coul, couche=2, ep=.008)

def eventail(m, base, d, l, w, c, os='queue2', ep=.02):
    """un rayon de nageoire caudale, à plat dans le plan de profil (x = épaisseur)"""
    d = norme(d); p = plus(base, d, l / 2)
    m.forme('sphere', p, (ep, l / 2 + .02, w), c, rot=[math.degrees(math.atan2(d[2], d[1])), 0, 0], os=os, attache=False)
    m.forme('sphere', plus(base, d, l * .42), (ep * 1.25, l * .34, w * .22), clair(c, .35), rot=[math.degrees(math.atan2(d[2], d[1])), 0, 0], os=os, det='petit')

def lame(m, base, d, l, w, c, fil, os):
    """une nageoire de profil (plate en x), avec son fil d'acier plus clair à l'arrière"""
    d = norme(d); r = [math.degrees(math.atan2(d[2], d[1])), 0, 0]
    m.forme('tour', plus(base, d, l / 2), (.028, l / 2, w), c, rot=r, os=os, profil=[[-1, 1], [-.4, .86], [.2, .55], [.7, .22], [1, 0]])
    m.forme('tour', plus(plus(base, d, l * .5), (0, -d[2], d[1]), -w * .42), (.02, l * .44, w * .34), fil, rot=r, os=os, profil=[[-1, .7], [-.2, 1], [1, 0]], det='petit')

def pattesFines(m, L, c, bout, r=.03, bague=None):
    """des pattes en deux morceaux : L = [(hanche), (genou), (bout du pied)] ; la 1re paire devant"""
    for i, (h, g, p) in enumerate(L):
        os_ = 'patte.%d' % (i + 1); m.fuseau(h, g, r * 1.05, r * 1.15, c, os=os_, mir=True, attache=True, det='petit'); m.boule(g, r * 1.3, bague or c, os=os_, mir=True, det='petit')
        d = tuple(b - a for a, b in zip(g, p)); m.pointe(g, d, math.sqrt(sum(x * x for x in d)), r * 1.2, bout, os=os_, mir=True, profil=[[-1, .85], [-.4, 1], [.4, .62], [1, .06]], det='petit')

def Bo(c, r, os):
    return Boule(c, r, os)

def tentacules(m, y, rayon, L, r, c, bout, vent=None, releve=.05):
    """huit tentacules en rond, qui s'ouvrent vers l'extérieur ; ventouses claires dessous"""
    for i in range(8):
        a = 2 * math.pi * (i + .5) / 8; d = (math.sin(a), 0, math.cos(a)); os_ = 'tentacule.%d' % (i + 1)
        p = [(d[0] * rayon * k, h, d[2] * rayon * k) for k, h in ((.62, y), (.95, y * .55), (1.15 + L * .6, .055), (1.15 + L * 1.5, .05 + releve))]
        m.chemin(p[:3], r, r * .72, c, os=os_, attache=True); m.fuseau(p[2], p[3], r * .72, r * .5, bout, os=os_, det='petit'); m.boule(p[3], r * .56, bout, os=os_, det='petit')
        if vent:
            for k in (.35, .8): q = tuple(u + (v - u) * k for u, v in zip(p[1], p[2])); m.boule(plus(q, (d[0] * r * .8, r * .25, d[2] * r * .8)), r * .28, vent, os=os_, det='petit')

def pol(az, el=0):
    """la direction (az : 0 = devant, 90 = sa gauche, 180 = derrière ; el : 90 = en haut)"""
    a, e = math.radians(az), math.radians(el); return (math.sin(a) * math.cos(e), math.sin(e), math.cos(a) * math.cos(e))


class Bete:
    """un Animone en train d'être assemblé : C = son corps, T = sa tête (la même boule quand il est tout rond)"""
    def __init__(s, m, c, v, C, T=None): s.m, s.c, s.v, s.C, s.T = m, c, v, C, T or C; s.M = None
    @property
    def k(s): return s.T.r[0] / .28
    def haut(s, y=.95, z=0): return (0, s.T.c[1] + s.T.r[1] * y, s.T.c[2] + z)
    def derriere(s, y=-.25): return (0, s.C.c[1] + s.C.r[1] * y, s.C.c[2] - s.C.r[2] * .86)

    # ---- le visage ----
    def masque(s, coul=None, sorte='bas'):
        """le visage clair : « bas » (le menton), « coeur » (autour des yeux et du menton), « yeux », « rond », « front » (une flamme), « ventre »"""
        m, T, c = s.m, s.T, coul or s.v
        if sorte in ('bas', 'coeur'): m.masque(T, 0, -.46, .66, .42, c)
        if sorte in ('yeux', 'coeur'): m.masque(T, .4, -.02, .4, .44, c, mir=True)
        if sorte == 'joues': m.masque(T, .42, -.4, .46, .36, c, mir=True)
        if sorte == 'rond': m.masque(T, 0, -.16, .8, .62, c)
        if sorte == 'front': m.masque(T, 0, .58, .2, .36, c)
        if sorte == 'ventre': m.masque(s.C, 0, -.56, .6, .4, c)
        return s
    def museau(s, coul=None, nez=ENCRE, v=-.34, l=.33, sort=.84, h=.26):
        """un petit museau, avec la truffe ; la bouche se posera dessus"""
        T = s.T; r = T.r; s.M = s.m.boule((0, T.c[1] + v * r[1], T.c[2] + r[2] * sort), (r[0] * l, r[1] * h, r[2] * .34), coul or s.v, os=T.os, det='fin')
        if nez: s.m.truffe(s.M, .45, .023 * s.k, nez)
        return s
    def visage(s, iris=VIOLET, v=-.05, u=.43, r=.225, style='grand', bouche='sourire', dv=.36, l=.15, nez=None, joues=None, crocs=0, sourcil=None, haut=1.22,
               blanc='#ffffff', coul=ENCRE, contour=ENCRE):
        """les yeux, la bouche (« dv » plus bas que les yeux), le nez, les joues (une couleur), les crocs (1 ou 2), les sourcils (un angle : > 0 fâché)"""
        m, T = s.m, s.T; R = r * T.r[0]
        m.yeux(T, u, v, R, iris, style=style, blanc=blanc, contour=contour, haut=haut, sourcil=None if sourcil is None else (sombre(s.c, .5) if type(sourcil) is not tuple else sourcil[1], sourcil if type(sourcil) is not tuple else sourcil[0]))
        E, w = (s.M, -.32) if s.M else (T, v - dv); L = l * T.r[0]
        if bouche: m.bouche(E, w, L, creux=L * (.34 if bouche != 'ouverte' else .52), coul=coul, style=bouche)
        if nez: m.tache(E, 0, w + .15, .016 * s.k, .011 * s.k, nez, couche=3, ep=.012)
        for i in range(crocs): m.crocs(E, 0 if crocs == 1 else (.32 if s.M else l * .55), w - .06, .034 * s.k, mir=crocs > 1)
        if joues: m.joues(T, min(.72, u + .25), v - .3, .042 * s.k, joues)
        return s
    def lueurs(s, coul, v=-.05, u=.42, r=.2, haut=1.2, bouche=None, dv=.36, l=.15, coulB=None, crocs=0, sourcil=None):
        return s.visage(coul, v, u, r, 'lueur', bouche, dv, l, haut=haut, coul=coulB or sombre(s.c, .6), crocs=crocs, sourcil=sourcil)
    def fermes(s, coul, v=-.05, u=.42, l=.17):
        """des yeux fermés, tout contents (deux arcs)"""
        for c in (-1, 1): s.m.bouche(s.T, v, l * s.T.r[0], creux=-.03 * s.k, coul=coul, u=c * u)
        return s
    def visiere(s, coul, oeil=None, v=.08, l=.78, h=.3, cadre=None):
        """la visière d'un robot, avec deux yeux allumés"""
        m, T = s.m, s.T
        m.masque(T, 0, v, min(.92, l + .08), h + .07, cadre or sombre(s.c, .35)); m.masque(T, 0, v, l, h, coul, sort=.036)
        if oeil:
            for (r, c, dx, dy, kk) in ((.17, oeil, 0, 0, 0), (.08, clair(oeil, .75), -.03, .05, 1)): m.disque(T, .36, v, r * T.r[0], r * T.r[0] * 1.15, c, dx=dx * T.r[0], dy=dy * T.r[0], h=.012 + .006 * kk, mir=True, lum=True, det='petit' if kk else None)
        else: m.tache(T, -.4, v + h * .4, .05 * s.k, .022 * s.k, clair(coul, .7), couche=5, tourne=18)
        return s

    # ---- la tête : oreilles, cornes, antennes ----
    def oreilles(s, sorte='chat', dedans='#ffd8dc', c=None, h=1, bout=None, l=1, penche=None):
        m, T, k, c = s.m, s.T, s.k, c or s.c
        if sorte == 'ours': m.oreille(T, 58, 48, .095 * k * h, 0, c, dedans, ronde=True); return s
        if sorte == 'tombe':                                                             # de longues oreilles molles, le long des joues
            p, _ = T.vers(84, 34); P = [p, plus(p, (.1 * k, .0, 0)), plus(p, (.155 * k, -.13 * k * h, .01)), plus(p, (.13 * k, -.29 * k * h, .02))]
            m.chemin(P[:3], .045 * k, .06 * k, c, os=T.os, mir=True, det=None); m.boule(plus(P[2], (-.005, -.09 * k * h, .01)), (.06 * k * l, .125 * k * h, .04 * k), c, os=T.os, mir=True); m.boule(plus(P[2], (-.004, -.09 * k * h, .032 * k)), (.038 * k * l, .09 * k * h, .02 * k), dedans, os=T.os, mir=True, det='petit'); return s
        az, el, H, W, p = {'chat': (50, 48, .26, .105, (.05, .2, 0)), 'lapin': (46, 62, .42, .082, (.05, .45, 0)), 'fennec': (58, 44, .38, .135, (.1, .15, 0)), 'cerf': (72, 32, .23, .075, (.35, .1, 0)),
                           'chauve': (54, 46, .36, .14, (.05, .2, 0)), 'petite': (52, 50, .17, .085, (0, .2, 0)), 'large': (70, 30, .3, .12, (.1, .2, 0))}[sorte]
        m.oreille(T, az, el, H * k * h, W * k * l, c, dedans, penche=penche or p, bout=bout); return s
    def cornes(s, sorte='taureau', c='#e8d3a8', t=1, r=.045, bagues=None):
        m, T, k = s.m, s.T, s.k * t
        az, el, P = {'taureau': (62, 44, [(.08, .03, 0), (.14, .11, .01), (.12, .22, .02)]), 'dragon': (48, 52, [(.05, .1, 0), (.07, .2, .01), (.03, .29, .02)]), 'droites': (40, 58, [(.02, .09, 0), (.05, .18, 0)]),
                     'chevre': (34, 62, [(.02, .1, -.02), (.05, .19, -.07), (.07, .24, -.15)]), 'grandes': (58, 48, [(.1, .05, 0), (.17, .15, 0), (.16, .28, .02), (.1, .37, .04)])}[sorte]
        P = [tuple(x * k for x in p) for p in P]; m.corneCourbe(T, az, el, P, r * k, c)
        if bagues:
            p, _ = T.vers(az, el); Q = [plus(p, x) for x in P]
            for i in range(len(Q) - 1):
                d = tuple(b - a for a, b in zip(Q[i], Q[i + 1])); m.forme('cylindre', plus(Q[i], d, .35), (r * k * (1.0 - .2 * i), .016 * k, r * k * (1.0 - .2 * i)), bagues, rot=versHaut(d), os=T.os, mir=True, det='petit')
        return s
    def belier(s, c, t=1, bout=None):
        """des cornes de bélier enroulées de chaque côté"""
        m, T, k = s.m, s.T, s.k * t; p, _ = T.vers(74, 40); P = []
        for i in range(8): a = math.radians(100 - i * 52); q = (1 - i * .105) * .1 * k; P.append(plus(p, (.045 * k + .012 * i * k, math.sin(a) * q + .01, -math.cos(a) * q * .55)))
        P = [(x + (z - p[2]) * -.0, y, z) for x, y, z in P]; Q = [plus(p, (math.cos(math.radians(150 - i * 52)) * (1 - i * .1) * .1 * k + .06 * k, math.sin(math.radians(150 - i * 52)) * (1 - i * .1) * .1 * k + .02 * k, .012 * i * k)) for i in range(8)]
        m.chemin(Q, .055 * k, .02 * k, c, os=T.os, mir=True, det=None); m.boule(Q[-1], .026 * k, bout or clair(c, .3), os=T.os, mir=True, det='petit'); s.boutsCornes = Q[2]; return s
    def bois(s, c, t=1, bout=None, r=.02):
        """des bois de cerf, à trois branches"""
        m, T, k = s.m, s.T, s.k * t; p, _ = T.vers(38, 62); A = [p] + [plus(p, tuple(x * k for x in q)) for q in ((.05, .1, 0), (.12, .19, -.01), (.13, .31, 0))]
        m.chemin(A, r * k * 1.25, r * k * .7, c, os=T.os, mir=True)
        s.B = []
        for i, d in ((1, (-.03, .14, .03)), (2, (.12, .06, .02)), (2, (.0, .0, .0)), (3, (0, .05, 0))):
            if d[0] or d[1]: q = plus(A[i], tuple(x * k for x in d)); m.fuseau(A[i], q, r * k * .9, r * k * .45, c, os=T.os, mir=True, det='petit'); s.B.append(q); m.boule(q, r * k * .62, bout or c, os=T.os, mir=True, det='petit')
        return s
    def antennes(s, c, bout, r=.045, t=1, forme=None, lum=False, os=None):
        k = s.k * t; R = r * s.k
        s.m.antennes(s.T, 28, 62, [(.02 * k, .1 * k, 0), (.06 * k, .19 * k, .01), (.12 * k, .25 * k, .03)], .017 * s.k, forme or R, c, bout, os=os, lum=lum); return s
    def antenne(s, c, bout, l=.16, r=.05, lum=False):
        """l'antenne d'un robot, toute droite sur la tête"""
        h = s.haut(.93); k = s.k; s.m.forme('cylindre', plus(h, (0, .012, 0)), (.06 * k, .035, .06 * k), sombre(c, .2), os=s.T.os); s.m.fuseau(h, plus(h, (0, l, 0)), .018 * k, .014 * k, c, os=s.T.os, det='petit')
        s.m.boule(plus(h, (0, l, 0)), r * k, bout, os=s.T.os, lum=lum); s.m.boule(plus(h, (-r * .3 * k, l + r * .4 * k, r * .7 * k)), r * .3 * k, clair(bout, .7), os=s.T.os, det='petit'); return s

    # ---- la tête : ce qui pousse dessus ----
    def pousse(s, c='#5aa83e', n=1, l=.24, w=.095, tige=.05, penche=0):
        """une, deux ou trois feuilles sur la tête"""
        h = s.haut(.94); k = s.k; b = plus(h, (0, tige * k, 0)); m = s.m; m.fuseau(h, plus(b, (0, .02, 0)), .017 * k, .012 * k, sombre(c, .25), os=s.T.os, det='petit')
        for i in range(n):
            x = penche + (i - (n - 1) / 2) * (1.25 if n > 2 else 1.5) or .3; m.feuille(b, (x, 1 - abs(x) * .1, .05 * (-1) ** i), l * k, w * k, clair(c, .1 * (i % 2)), os=s.T.os, ep=.02 * k)
        return s
    def fleur(s, c, coeur='#ffd23f', r=.12, az=32, el=52, n=5, feuilles=None, incline=38):
        p, no = s.T.vers(az, el); k = s.k; m = s.m
        if feuilles:
            for a in (-55, 130): t = math.radians(a); m.feuille(plus(p, no, .0), (math.cos(t), math.sin(t) * .8, .15), r * 1.7 * k, r * .62 * k, feuilles, os=s.T.os, det='petit')
        m.fleur(plus(p, no, .022 * k), r * k, c, coeur, n=n, incline=incline, os=s.T.os, ep=.016 * k); return s
    def couronne(s, c='#ffc93a', gemme='#e8486a', r=.105, h=.085, n=5):
        b = s.haut(.9); k = s.k; m = s.m; os = s.T.os; b = plus(b, (0, .03 * k, 0))
        m.forme('cylindre', b, (r * k, .05 * k, r * k), c, os=os); m.forme('cylindre', plus(b, (0, -.022 * k, 0)), (r * 1.09 * k, .018 * k, r * 1.09 * k), clair(c, .35), os=os)
        for i in range(n):
            d = pol(360 * i / n); q = plus(b, d, r * .86 * k); m.pointe(plus(q, (0, .01 * k, 0)), plus((0, 1, 0), d, .22), h * k, r * .42 * k, c, ep=r * .26 * k, os=os, det='petit'); m.boule(plus(q, plus((0, 1, 0), d, .22), h * 1.02 * k), .017 * k, clair(c, .4), os=os, det='petit')
        if gemme: m.boule(plus(b, (0, .0, r * k)), (.024 * k, .027 * k, .014 * k), gemme, os=os, det='petit')
        return s
    def nuage(s, c='#ffffff', r=.1, y=.92, plat=1):
        """une touffe de laine ou de nuage sur la tête"""
        h = s.haut(y); k = s.k; m = s.m; m.boule(plus(h, (0, r * .55 * k * plat, 0)), r * k, c, os=s.T.os, det=None)
        for a, q, e in ((20, .62, .1), (90, .72, -.02), (150, .62, .05), (210, .62, .0), (270, .72, -.02), (320, .6, .16)): d = pol(a); m.boule(plus(plus(h, d, r * .85 * k), (0, (e + .25) * r * k, 0)), r * q * k, c, os=s.T.os, det=None)
        return s
    def huppe(s, couls, l=.2, w=.05, n=3, ecart=30, arriere=-.15, y=.86):
        """des plumes ou des poils dressés sur la tête, en éventail"""
        h = s.haut(y); k = s.k; m = s.m
        for i in range(n):
            q = i - (n - 1) / 2; t = math.radians(q * ecart); d = (math.sin(t), math.cos(t), arriere); c = couls[int(abs(q)) % len(couls)]
            m.pointe(plus(h, (math.sin(t) * .05 * k, 0, 0)), d, l * k * (1 - .13 * abs(q)), w * k, c, ep=w * .4 * k, os=s.T.os, profil=HUPPE); m.pointe(plus(h, (math.sin(t) * .05 * k, 0, w * .3 * k)), d, l * k * .7 * (1 - .13 * abs(q)), w * .32 * k, clair(c, .35), ep=w * .26 * k, os=s.T.os, profil=HUPPE, det='petit')
        return s
    def houppette(s, c=None, l=.16, w=.055, n=3): s.m.touffe(s.T, 0, 66, l * s.k, w * s.k, c or clair(s.c, .2), n=n, penche=(0, -.1, .7)); return s
    def flamme(s, couls=FEU, l=.34, w=.1, y=.86, z=0, langues=4): s.m.flamme(s.haut(y, z), (0, 1, -.1), l * s.k, w * s.k, couls, os=s.T.os, langues=langues); return s
    def cristaux(s, c, l=.26, w=.06, n=5, lum=False, y=.84, ecart=28, z=0):
        """une couronne de cristaux : le plus grand au milieu"""
        h = s.haut(y, z); k = s.k
        for i in range(n): q = i - (n - 1) / 2; t = math.radians(q * ecart); s.m.cristal(plus(h, (math.sin(t) * s.T.r[0] * .5, -abs(q) ** 1.6 * .022 * k, 0)), (math.sin(t), math.cos(t), .05), l * k * (1 - .2 * abs(q)), w * k * (1 - .1 * abs(q)), c if i % 2 == n // 2 % 2 else clair(c, .15), os=s.T.os, lum=lum)
        return s
    def lame_front(s, c, l=.24, w=.07, y=.9, z=.0, d=(0, 1, -.1)): s.m.cristal(s.haut(y, z), d, l * s.k, w * s.k, c, os=s.T.os); return s
    def meche(s, c=None, bout=None, h=.3, r=.13, courbe=1, y=.8):
        """le haut d'une goutte ou d'une fumée, qui se courbe"""
        b = s.haut(y); k = s.k; P = [b] + [plus(b, (x * k * courbe, yy * h * k, 0)) for x, yy in ((0, .42), (-.02, .74), (-.075, .94), (-.055, 1.08))]; c = c or s.c
        os = 'tete' if s.T is s.C else s.T.os
        s.m.chemin(P, r * k, .028 * k, c, os=os, attache=os != s.T.os, det=None); s.m.boule(P[-1], .036 * k, bout or clair(c, .3), os=os)
        if bout: s.m.fuseau(P[2], P[3], .068 * k + r * .05, .05 * k, bout, os=os); s.m.fuseau(P[3], P[4], .055 * k, .032 * k, bout, os=os)
        return s
    def bonnet(s, c, pompon='#ffffff', bord=None):
        T, m, k = s.T, s.m, s.k; m.goutte((0, T.c[1] + T.r[1] * .62, T.c[2] - .01), (T.r[0] * .93, T.r[1] * .62, T.r[2] * .95), c, os=T.os, profil=[[-1, .92], [-.5, 1], [.1, .86], [.6, .56], [.9, .24], [1, 0]], det='fin')
        for i in range(12): d = pol(i * 30); m.boule((d[0] * T.r[0] * .9, T.c[1] + T.r[1] * .3 + .018 * d[2], T.c[2] + d[2] * T.r[2] * .92), (.055 * k, .042 * k, .05 * k), bord or clair(c, .25), rot=[0, i * 30, 0], os=T.os)
        h = s.haut(1.24)
        for i in range(5): m.boule(plus(h, pol(i * 72, 10), .03 * k), .042 * k, pompon, os=T.os, det=None)
        return s
    def casque(s, c, lampe=None, bord=None, y=.34, h=.8):
        """un casque de mineur ou d'armure, avec ses rivets (et sa lampe)"""
        T, m, k = s.T, s.m, s.k; m.goutte((0, T.c[1] + T.r[1] * (y + h * .5), T.c[2] - .005), (T.r[0] * 1.03, T.r[1] * h * .52, T.r[2] * 1.03), c, os=T.os, profil=[[-1, 1], [-.4, .98], [.2, .8], [.65, .5], [.92, .2], [1, 0]], det='fin')
        m.forme('cylindre', (0, T.c[1] + T.r[1] * (y + .02), T.c[2]), (T.r[0] * 1.1, .035 * k, T.r[2] * 1.1), bord or sombre(c, .25), os=T.os, det='fin')
        for i in range(8): d = pol(i * 45 + 22); m.boule((d[0] * T.r[0] * 1.02, T.c[1] + T.r[1] * (y + .2), T.c[2] + d[2] * T.r[2] * 1.02), .017 * k, clair(c, .4), os=T.os, det='petit')
        if lampe: q = (0, T.c[1] + T.r[1] * (y + .42), T.c[2] + T.r[2] * .98); m.forme('cylindre', q, (.075 * k, .06 * k, .075 * k), bord or sombre(c, .3), rot=[78, 0, 0], os=T.os); m.forme('cylindre', plus(q, (0, .005, .033 * k)), (.055 * k, .02, .055 * k), lampe, rot=[78, 0, 0], os=T.os, lum=True)
        return s
    def oreillettes(s, c, c2=None, r=.36):
        """des écouteurs (ou les vis d'un robot) sur les côtés de la tête"""
        T, m = s.T, s.m; R = r * T.r[0]; x = T.r[0] * .99
        m.forme('cylindre', (x, T.c[1], T.c[2]), (R, .07 * s.k, R), c, rot=[0, 0, 90], os=T.os, mir=True, det='fin'); m.forme('cylindre', (x + .045 * s.k, T.c[1], T.c[2]), (R * .6, .035 * s.k, R * .6), c2 or clair(c, .4), rot=[0, 0, 90], os=T.os, mir=True); return s
    def noeud(s, c, t=1, ou='cou', coeur=None):
        """un nœud papillon : au cou, ou sur la tête"""
        k = s.k * t; p = plus(s.haut(.98), (0, .02, .05 * k)) if ou == 'tete' else (0, s.T.c[1] - s.T.r[1] * .93, max(s.T.c[2] + s.T.r[2] * .55, s.C.c[2] + s.C.r[2] * .8)); os = s.T.os if ou == 'tete' else 'corps'
        for a, w in ((8, 1), (-22, .6)): d = (math.cos(math.radians(a)), math.sin(math.radians(a)), 0); s.m.pointe(p, d, .16 * k * w, .068 * k, c if w == 1 else sombre(c, .15), ep=.034 * k, os=os, profil=[[-1, .2], [.3, .9], [.75, 1], [1, .7]], mir=True)
        s.m.boule(plus(p, (0, 0, .015)), (.034 * k, .038 * k, .034 * k), coeur or clair(c, .25), os=os); return s
    def collier(s, c, pendentif=None, forme='rond'):
        """un collier au cou (il faut une tête et un corps)"""
        T, C, m = s.T, s.C, s.m; y = (T.c[1] - T.r[1] + C.c[1] + C.r[1]) / 2; z = (T.c[2] + C.c[2]) / 2; r = min(T.r[0], C.r[0]) * .82; y = max(y, T.c[1] - T.r[1] * .96)
        m.forme('cylindre', (0, y, z), (r, .045, r), c, det='fin'); p = (0, y - .025, z + r)
        if pendentif and forme == 'rond': m.boule(p, (.036, .036, .03), pendentif)
        if pendentif and forme == 'losange': m.cristal(plus(p, (0, -.05, .01)), (0, 1, 0), .1, .034, pendentif)
        if pendentif and forme == 'coeur':
            for q in (-1, 1): m.boule(plus(p, (q * .016, .01, .01)), .022, pendentif, det='petit')
            m.pointe(plus(p, (0, .012, .01)), (0, -1, 0), .055, .033, pendentif, ep=.02, det='petit')
        return s
    def echarpe(s, c, bout=1):
        T, C = s.T, s.C; y = T.c[1] - T.r[1] * .88; z = (T.c[2] + C.c[2]) / 2; r = C.r[0] * .86
        for i in range(10): d = pol(i * 36); s.m.boule((d[0] * r, y + .012 * d[2], z + d[2] * r), (.07, .045, .055), c if i % 2 else clair(c, .12), rot=[0, i * 36, 0])
        if bout: s.m.pointe((r * .8, y, z + .04), (1, .12, -.1), .17, .06, c, ep=.03, profil=PETALE); s.m.pointe((r * .8, y - .02, z + .04), (.9, -.5, 0), .15, .05, sombre(c, .12), ep=.03, profil=PETALE)
        return s
    def criniere(s, c, l=.15, w=.06, n=12, couls=None, z=-.03, lum=False, rang=1):
        """une couronne de mèches tout autour du visage"""
        T, k = s.T, s.k
        for j in range(rang):
            for i in range(n):
                a = 2 * math.pi * (i + .5 * j) / n; x, y = math.sin(a), math.cos(a); cc = (couls or [c])[i % len(couls or [c])]
                s.m.pointe((x * T.r[0] * .84, T.c[1] + y * T.r[1] * .84, T.c[2] + z - .06 * j), (x, y, -.12 - .25 * j), l * k, w * k, cc if not j else sombre(cc, .12), ep=w * .5 * k, os=T.os, profil=FEUILLE, lum=lum, det='petit')
        return s
    def poitrail(s, c=None, l=.09, n=3, y=.1):
        """le plastron de poils : trois rangs de mèches"""
        C, c = s.C, c or s.v; k = C.r[0] / .17; z = C.c[2] + C.r[2] * .72; E = s.m.boule((0, C.c[1] + C.r[1] * (y + .1), z), (C.r[0] * .74, C.r[1] * .82, C.r[2] * .4), c, det='fin')
        for a, e in ((0, -30), (40, -22), (-40, -22), (78, -8), (-78, -8))[:2 * n - 1]:
            p, _ = E.vers(a, e); s.m.pointe(plus(p, (0, .035 * k, -.02)), (math.sin(math.radians(a)) * .35, -1, .22), l * 1.1 * k, .05 * k, c if a else clair(c, .25), ep=.03 * k, profil=FEUILLE, det='petit')
        s.m.touffe(E, 0, 30, l * .7 * k, .035 * k, clair(c, .25), n=3, ecart=34, penche=(0, -2.2, .6))
        return s
    def joufflu(s, c=None, l=.13, w=.045, n=3): s.m.touffe(s.T, 92, -18, l * s.k, w * s.k, c or s.c, n=n, mir=True, penche=(0, -.3, 0)); return s

    # ---- la queue ----
    def queue_renard(s, bout='#ffffff', c=None, t=1, cote=-1, y=-.2, lum=False):
        m, c = s.m, c or s.c; b = s.derriere(y); p = plus(b, (cote * .16 * t, -.02, -.07 * t)); d = norme((cote * .85, 1, -.3)); L = .5 * t
        m.queue([b, p], .05 * t, .07 * t, c); m.pointe(plus(p, d, -.06 * t), d, L, .14 * t, c, os='queue', profil=QUEUE, det='fin'); m.pointe(plus(p, d, L * .4), d, L * .53, .143 * t, bout, os='queue', profil=[[-1, .98], [-.5, .9], [.1, .66], [.6, .34], [1, 0]], lum=lum)
        for a in (0, 90, 180, 270): m.pointe(plus(plus(p, d, L * .46), pol(a, 0), .118 * t), plus(pol(a, 0), d, -4), .13 * t, .05 * t, bout, ep=.03 * t, os='queue', profil=FEUILLE, lum=lum, det='petit')
        return s
    def queue_flamme(s, couls=FEU, c=None, t=1, cote=-1, y=-.3):
        x = max(.32 * t, s.C.r[0] + .13 * t); b = s.derriere(y); P = [b, plus(b, (cote * x * .4, -.02, -.1 * t)), plus(b, (cote * x * .85, .05 * t, -.1 * t)), plus(b, (cote * x, .16 * t, -.06 * t))]
        s.m.queue(P, .055 * t, .034 * t, c or s.c); s.m.flamme(plus(P[-1], (0, -.03, 0)), (0, 1, 0), .27 * t, .078 * t, couls, os='queue', langues=2); return s
    def queue_pompon(s, c='#ffffff', r=.075, y=-.25):
        b = plus(s.derriere(y), (0, 0, -r * .5)); s.m.boule(b, r, c, os='queue', attache=True)
        for i in range(6): s.m.boule(plus(b, pol(180, 0) if i == 5 else (math.cos(i * 1.257) * .7, math.sin(i * 1.257) * .7, -.25), r * .75), r * .52, clair(c, .15), os='queue', det='petit')
        return s
    def queue_spirale(s, c=None, bout=None, t=1, cote=-1, y=-.25):
        """une queue enroulée, posée sur le côté pour qu'on la voie"""
        b = s.derriere(y); x = max(.24 * t, s.C.r[0] + .09 * t); O = plus(b, (cote * x, .13 * t, -.04)); P = [b, plus(b, (cote * x * .5, -.03 * t, -.07))]
        for i in range(8): a = math.radians(-100 + 55 * i); q = .125 * t * (1 - i * .105); P.append((O[0] - cote * math.cos(a) * q * -1, O[1] + math.sin(a) * q, O[2]))
        c = c or s.c; s.m.queue(P, .046 * t, .02 * t, c); s.m.boule(P[-1], .03 * t, bout or clair(c, .3), os='queue', det='petit'); return s
    def queue_chat(s, c=None, bout=None, t=1, cote=-1, y=-.2, r=.034):
        b = s.derriere(y); x = max(.24 * t, s.C.r[0] + .08 * t); P = [b, plus(b, (cote * x * .4, 0, -.1 * t)), plus(b, (cote * x * .85, .08 * t, -.12 * t)), plus(b, (cote * x, .22 * t, -.1 * t)), plus(b, (cote * x * .8, .33 * t, -.09 * t))]
        c = c or s.c; s.m.queue(P, r * t, r * t, c); s.m.fuseau(P[3], P[4], r * 1.06 * t, r * 1.0 * t, bout or c, os='queue'); s.m.boule(P[4], r * 1.08 * t, bout or c, os='queue'); s.Q = P[4]; return s
    def queue_dragon(s, pointe, c=None, t=1, cote=1, forme='feuille'):
        b = s.derriere(-.45); P = [b, plus(b, (0, -.08 * t, -.18 * t)), plus(b, (cote * .07, -.1 * t, -.32 * t)), plus(b, (cote * .16, -.03 * t, -.42 * t))]; P = [(x, max(.055, y), z) for x, y, z in P]
        s.m.queue(P, .095 * t, .038 * t, c or s.c); d = (cote * .45, .5, -.6)
        if forme == 'feuille': s.m.pointe(P[-1], d, .17 * t, .08 * t, pointe, ep=.028, os='queue', profil=FEUILLE)
        elif forme == 'cristal': s.m.cristal(P[-1], d, .17 * t, .05 * t, pointe, os='queue')
        for i in (1, 2): s.m.pointe(plus(P[i], (0, .06 * t, 0)), (0, 1, -.4), .08 * t, .032 * t, pointe, ep=.016, os='queue', det='petit')
        return s
    def queue_prise(s, c, prise, cote=1, t=1, dents='#e8d8b8'):
        """un câble qui finit par une prise électrique"""
        b = s.derriere(-.35); x = (s.C.r[0] + .1) * cote; P = [b, plus(b, (x * .55, -.03, -.05)), plus(b, (x * .98, .02, .08)), plus(b, (x * 1.18, .14 * t, .15)), plus(b, (x * 1.18, .25 * t, .17))]
        s.m.queue(P, .026 * t, .026 * t, c); q = P[-1]; s.m.forme('cylindre', plus(q, (0, .02, 0)), (.034 * t, .03, .034 * t), sombre(prise, .25), os='queue'); s.m.forme('boite', plus(q, (0, .072 * t, 0)), (.052 * t, .04 * t, .034 * t), prise, os='queue')
        for e in (-1, 1): s.m.forme('boite', plus(q, (e * .025 * t, .14 * t, 0)), (.009 * t, .034 * t, .013 * t), dents, os='queue', det='petit')
        return s
    def queue_eclair(s, c, t=1, cote=-1, y=-.1):
        b = s.derriere(y); P = [b, plus(b, (cote * .17 * t, -.02 * t, -.05 * t)), plus(b, (cote * .16 * t, .1 * t, -.06 * t)), plus(b, (cote * .33 * t, .12 * t, -.07 * t)), plus(b, (cote * .31 * t, .25 * t, -.07 * t)), plus(b, (cote * .5 * t, .36 * t, -.08 * t))]
        for i in range(5):
            d = tuple(q - p for p, q in zip(P[i], P[i + 1])); l = math.sqrt(sum(x * x for x in d)); w = (.024, .034, .046, .058, .068)[i] * t; s.m.forme('boite', plus(P[i], d, .5), (w, l * .56, .02), c, rot=versHaut(d), os='queue', attache=i == 0, lum=True)
        return s
    def queue_plumes(s, couls, l=.24, w=.05, n=3, ecart=24, monte=.05, y=-.35):
        b = plus(s.derriere(y), (0, 0, .04)); c0 = (n - 1) / 2
        for i in range(n):
            a = math.radians((i - c0) * ecart); c = couls[int(abs(i - c0)) % len(couls)]; s.m.pointe(b, (math.sin(a), monte, -math.cos(a)), l * (1 - .08 * abs(i - c0)), w, c, ep=.02, os='queue', profil=PLUME, attache=i == 0)
        return s
    def queue_sirene(s, c, bout=None, t=1, plat=True):
        """une queue de phoque ou de dauphin, à plat au bout"""
        b = s.derriere(-.35); P = [b, plus(b, (0, -.05, -.15 * t)), plus(b, (0, -.04, -.27 * t))]; s.m.queue(P, .11 * t, .05 * t, s.c)
        for a in (28, -28): s.m.pointe(P[-1], (math.sin(math.radians(a)) * 1.5, .25, -1), .2 * t, .08 * t, bout or c, ep=.028, os='queue', profil=PETALE)
        return s
    def queue_paon(s, couls, l=.62, n=9, oeil=None, y=0, lum=False):
        """une grande roue de plumes, dressée derrière lui"""
        if isinstance(oeil, str): oeil = (oeil, VIOLET)
        b = plus(s.derriere(y), (0, .02, .03))
        for i in range(n):
            a = math.radians((i - (n - 1) / 2) * (160 / (n - 1))); d = (math.sin(a), math.cos(a) * .95 + .12, -.18); c = couls[i % len(couls)]
            s.m.pointe(b, d, l, l * .13, c, ep=.018, os='queue', profil=[[-1, .15], [-.2, .5], [.45, .95], [.75, 1], [.93, .7], [1, .3]], attache=i == 0, lum=lum)
            if oeil: p = plus(plus(b, norme(d), l * .82), (0, 0, .016)); s.m.boule(p, (l * .085, l * .1, .012), oeil[0], rot=versHaut(d), os='queue', det='petit'); s.m.boule(plus(p, (0, 0, .01)), (l * .042, l * .052, .01), oeil[1], rot=versHaut(d), os='queue', det='petit', lum=True)
        return s

    # ---- les ailes, les bras ----
    def epaule(s, y=.35, x=.8, z=-.3): return (s.C.r[0] * x, s.C.c[1] + s.C.r[1] * y, s.C.c[2] + s.C.r[2] * z)
    def ailes(s, couls, env=.32, n=4, monte=.1, larg=.06, y=.3, x=.8, z=-.2, os='aile'): s.m.aileplumes(s.epaule(y, x, z), env, couls, monte=monte, larg=larg, n=n, os=os); return s
    def ailes_peau(s, c, peau, env=.42, h=.32, y=.4, x=.62, z=-.55, griffe='#fff3d8', os='aile'): s.m.ailemembrane(s.epaule(y, x, z), env, h, c, peau, griffe=griffe, os=os); return s
    def ailes_papillon(s, bord, coeur, pois=None, hl=.44, bl=.32, larg=.15, y=.25, x=.6, z=-.6, os='aile'): s.m.ailepapillon(s.epaule(y, x, z), hl, bl, larg, bord, coeur, pois=pois, os=os); return s
    def ailes_feuilles(s, couls, env=.34, w=.09, y=.3, x=.8, z=-.2, os='aile', profil=FEUILLE, ep=.022, lum=False):
        """des ailes (ou des nageoires) en trois feuilles, pétales ou cristaux"""
        e = s.epaule(y, x, z)
        for i, (dx, dy, q) in enumerate(((1, .75, 1), (1, .1, .86), (.85, -.6, .66))):
            c = couls[i % len(couls)]; s.m.pointe(e, (dx, dy, -.15), env * q, w * (1 - .1 * i), c, ep=ep, os=os, profil=profil, mir=True, attache=i == 0, lum=lum); s.m.pointe(plus(e, (0, 0, ep * .8)), (dx, dy, -.15), env * q * .78, w * .3, clair(c, .4), ep=ep * .6, os=os, profil=profil, mir=True, det='petit', lum=lum)
        return s
    def bras(s, c=None, main=None, r=.052, bas=.17, sort=.1, avant=.09, y=.35, griffes=None, x=.9):
        """des bras le long du corps, avec leurs mains"""
        m, C, c = s.m, s.C, c or s.c; e = (C.r[0] * x, C.c[1] + C.r[1] * y, C.c[2] + C.r[2] * .2); h = plus(e, (sort, -bas, avant)); m.fuseau(e, h, r * 1.05, r * .9, c, os='bras', mir=True, attache=True); m.boule(e, r * 1.1, c, os='bras', mir=True)
        E = m.boule(h, (r * 1.12, r * 1.06, r * 1.12), main or c, os='bras', mir=True)
        if griffes:
            for q in (-1, 0, 1): m.pointe(plus(h, (q * r * .5, -r * .35, r * .75)), (q * .15, -.5, 1), r * 1.0, r * .3, griffes, os='bras', mir=True, det='petit')
        else:
            for q in (-1, 1): m.tache(E, q * .33, -.25, r * .07, r * .3, sombre(main or c, .3), mir=True, ep=.005)
        return s
    def nageoires(s, c, l=.2, w=.07, bas=.9, y=.15, bout=None, os='bras', x=.88):
        """des bras-nageoires plats (phoque, pingouin)"""
        e = s.epaule(y, x, .1); d = norme((.62, -bas, .1)); s.m.boule(plus(e, d, l * .5), (w * .55, l * .62, w), c, rot=versHaut(d), os=os, mir=True, attache=False, det='fin'); s.m.boule(e, w * .62, c, os=os, mir=True, attache=True)
        if bout: s.m.boule(plus(e, d, l * .86), (w * .5, l * .24, w * .82), bout, rot=versHaut(d), os=os, mir=True)
        return s

    # ---- la peau : taches, rayures, étoiles, fissures, piquants ----
    def taches(s, c, n=8, t=.04, E=None, lum=False, ov=1.25, angles=((-38, 42), (44, 36), (78, 6), (-82, 14), (118, 30), (-126, -4), (164, 12), (-160, 38), (100, -26), (140, 58), (-104, 46), (-62, -34))):
        for i, (a, e) in enumerate(angles[:n]): q = t * (1.25 if i % 3 == 0 else .8 if i % 3 == 1 else 1); s.m.tache(E or s.C, a, e, q, q * ov, c, angles=True, tourne=a * .4, ep=.012, lum=lum, det='petit' if q < .035 else None)
        return s
    def rayures(s, c, E=None, n=3, l=.09, w=.018, de=62, pas=30, el=8, lum=False):
        for i in range(n): s.m.tache(E or s.C, de + pas * i, el, w, l, c, angles=True, mir=True, tourne=-14, ep=.012, lum=lum)
        return s
    def anneaux(s, c, ys, E=None, ep=.05, sort=1.015):
        """des bandes tout autour du corps (abeille, bobine…)"""
        E = E or s.C
        for y in ys: q = E._r(y) if hasattr(E, '_r') else math.sqrt(max(.02, 1 - y * y)); s.m.forme('cylindre', (E.c[0], E.c[1] + y * E.r[1], E.c[2]), (E.r[0] * q * sort, ep, E.r[2] * q * sort), c, os=E.os, det='fin')
        return s
    def etoile(s, E, a, e, t, c, face=False, lum=True, branches=5):
        p, n = E.point(a, e) if face else E.vers(a, e)
        for k in range(branches): r = orienter(n, k * 360 / branches); s.m.forme('cone', plus(plus(p, tourner(r, (0, 1, 0)), t * .42), n, .006), (t * .4, t, .012), c, rot=r, os=E.os, lum=lum, det='petit')
        return s
    def etoiles(s, c, n=5, t=.045, E=None, lum=True):
        for a, e in ((-46, 30), (50, 34), (82, -8), (-86, -4), (130, 20), (-136, -10), (178, 24), (150, -26))[:n]: s.etoile(E or s.C, a, e, t, c, lum=lum)
        return s
    def fissures(s, c, E=None, h=.1, ou=((-34, 22), (32, 26), (88, 0), (-92, 8), (140, 14), (-140, -8), (180, 24)), lum=True):
        for a, e in ou:
            for k, (dx, tr) in enumerate(((0, 25), (5, -30), (0, 20))): s.m.tache(E or s.C, a + dx, e + 10 - k * 10, .013, h * .38, c, angles=True, tourne=tr, lum=lum, couche=2, ep=.012)
        return s
    def piquants(s, c, l=.13, w=.045, E=None, ou=((60, 52), (92, 26), (62, 14), (120, 50), (132, 14), (98, -10), (160, 34)), milieu=(70, 40, 10), profil=None, lum=False, bout=None):
        """des piquants sur les flancs et sur la ligne du dos"""
        E = E or s.C
        for a, e in ou: s.m.piquer(E, a, e, l, w, c, mir=True, profil=profil, lum=lum); bout and s.m.piquer(E, a, e, l * 1.05, w * .45, bout, mir=True, enfonce=-l * .5, det='petit')
        for e in milieu: s.m.piquer(E, 180, e, l * 1.1, w, c, profil=profil, lum=lum)
        return s
    def cristauxdos(s, c, l=.2, w=.05, E=None, ou=((58, 56), (92, 34), (124, 48), (140, 16), (74, 12)), milieu=(66, 34), lum=False):
        E = E or s.C
        for i, (a, e) in enumerate(ou):
            for c_ in (1, -1): p, n = E.vers(a * c_, e); s.m.cristal(plus(p, n, -.03), plus(n, (0, .35, 0)), l * (1 - .1 * (i % 3)), w, c if i % 2 else clair(c, .15), lum=lum, os=E.os)
        for e in milieu: p, n = E.vers(180, e); s.m.cristal(plus(p, n, -.03), plus(n, (0, .4, 0)), l * 1.15, w * 1.1, c, lum=lum, os=E.os)
        return s
    def boulons(s, c, E=None, ou=((36, 44), (90, 50), (146, 40), (50, -30), (132, -22), (168, 2)), t=.022):
        for a, e in ou: p, n = (E or s.C).vers(a, e); s.m.boule(plus(p, n, .003), t, c, mir=True, det='petit', os=(E or s.C).os)
        return s
    def plaques(s, c, E=None, ou=((90, 30), (135, 20), (180, 34), (62, 48), (110, -14)), t=.09):
        """des plaques d'armure ou de rouille"""
        for a, e in ou:
            for q in ((1, -1) if a % 180 else (1,)): s.m.tache(E or s.C, a * q, e, t, t * .8, c, angles=True, ep=.028, det=None, tourne=20 * q)
        return s
    def reflet(s, coul='#ffffff', u=-.42, v=.36, r=.05): reflet(s.m, s.T, u, v, r * s.k, coul); return s
    def cou_nuage(s, c='#ffffff', r=.085, n=9, y=None, z=0):
        """un col de laine ou de nuage"""
        T, C = s.T, s.C; Y = y if y is not None else T.c[1] - T.r[1] * .9; R = C.r[0] * .86
        for i in range(n): d = pol(i * 360 / n); s.m.boule((d[0] * R, Y + .014 * (i % 2), (T.c[2] + C.c[2]) / 2 + d[2] * R + z), r * (1 if i % 2 else .85), c, det=None)
        return s
    def laine(s, c, r=.09, E=None, ou=None, bas=True):
        """tout le corps en boules de laine (sauf le visage)"""
        E = E or s.C
        for a, e in ou or ((62, 40), (92, 14), (66, -12), (96, -34), (122, 38), (136, 4), (128, -30), (166, 26), (168, -12), (40, 62), (120, 68), (30, -52), (100, 62)): p, n = E.vers(a, e); s.m.boule(plus(p, n, -r * .35), r, c, os=E.os, mir=True, det=None)
        return s
    def feux(s, couls=FEU_BLEU, ou=((.44, .7), (-.46, .5)), l=.17, w=.045, os='satellite'):
        """des feux follets qui tournent autour de lui"""
        for i, (x, y) in enumerate(ou): s.m.boule((x, y, .06), w, couls[1], os=os, lum=True, det='petit'); s.m.flamme((x, y, .06), (0, 1, 0), l, w * .95, couls, os=os, langues=0 if i else 1)
        return s
    def bulles(s, c, ou=((.36, .82, .05, .034), (-.38, .7, .08, .026), (.42, .62, -.05, .02), (-.33, .92, -.03, .018)), os='tete', lum=True):
        for x, y, z, r in ou: s.m.boule((x, y, z), r, c, os=os, lum=lum, det='petit')
        return s
    def volutes(s, c, ou=((.42, .5), (-.44, .38), (.38, .78), (-.36, .82)), t=1, os='bras', lum=False):
        """des petites volutes de brume autour de lui"""
        for i, (x, y) in enumerate(ou):
            q = 1 if x > 0 else -1; P = [(x, y - .08 * t, .02), (x + q * .035 * t, y, .02), (x + q * .01 * t, y + .07 * t, .02), (x - q * .03 * t, y + .09 * t, .02)]; s.m.chemin(P, .026 * t, .01 * t, c, os=os, lum=lum)
        return s


# ================================================================ les corps
def quadru(m, c, v=None, bas=None, t=(.27, .235, .24), corps=(.17, .16, .24), haut=.24, r=.056, z=.13, cou=0, ventre=True, x=None, **pat):
    """un animal à quatre pattes : le corps, la tête devant, au-dessus (cou : plus haut, pour les cerfs)"""
    v = v or clair(c, .6); y = haut + .09; C = quatre(m, c, bas or c, x=x or corps[0] * .64, zav=.1, zar=-corps[2] * .82, haut=haut, r=r, corps=corps, y=y, z=-.05, **pat)
    if ventre: m.boule((0, y + .02, .1), (corps[0] * .72, corps[1] * .92, .11), v, det='fin')
    ty = y + corps[1] + t[1] * .74 + cou
    if cou: m.fuseau((0, y + .06, .05), (0, ty - t[1] * .5, z * .9), corps[0] * .66, corps[0] * .56, c); ventre and m.fuseau((0, y + .06, .085), (0, ty - t[1] * .5, z * .9 + .03), corps[0] * .5, corps[0] * .42, v)
    return Bete(m, c, v, C, m.boule((0, ty, z), t, c, os='tete', det='fin', tete=True))

def trapu(m, c, v=None, bas=None, t=(.29, .25, .23), corps=(.33, .3, .33), haut=.19, r=.088, y=None, ty=.42, z=.19, dos=None, x=None, **pat):
    """une grosse bête basse sur ses quatre pattes : le corps rond, la tête devant (tortue, roche, golem, crapaud)"""
    v = v or clair(c, .4); y = y or corps[1] + .12; C = m.boule((0, y, -.08), corps, dos or c, det='fin'); X = x or corps[0] * .68
    m.patte(X, .13, haut, r, bas or c, 'patte.av', **pat); m.patte(X * 1.03, -.27, haut, r, bas or c, 'patte.ar', **pat)
    return Bete(m, c, v, C, m.boule((0, ty, z), t, c, os='tete', det='fin', tete=True))

def debout(m, c, v=None, t=(.29, .25, .255), corps=(.22, .24, .19), pied=None, bras=True, main=None, r=.052, griffes=None, ventre=True, gb=None, jr=.075, **pat):
    """debout sur deux pattes : le corps, la tête, les bras et les jambes"""
    v = v or clair(c, .6); y = .1 + corps[1]; C = m.goutte((0, y, 0), corps, c, profil=HAUT_OEUF, det='fin')
    if ventre: m.masque(C, 0, -.18, .7, .68, v)
    m.patte(corps[0] * .52, .02, .19, jr, c, 'jambe', pied=pied or c, rp=jr * 1.2, griffes=griffes, **pat)
    b = Bete(m, c, v, C, m.boule((0, y + corps[1] + t[1] * .68, .03), t, c, os='tete', det='fin', tete=True))
    if bras: b.bras(c, main, r=r, griffes=gb, y=.45, x=.74)
    return b

def rond(m, c, v=None, r=(.35, .33, .31), profil=None, pied=None, os='jambe', quatre_=False, ventre='bas', y=None, rp=.09, griffes=None, sol=.05, doigts=True):
    """tout rond (une boule, un œuf, une goutte), le visage sur le ventre, avec deux ou quatre petits pieds"""
    v = v or clair(c, .55); y = y or r[1] + sol; C = m.goutte((0, y, 0), r, c, profil=profil, det='fin') if profil else m.boule((0, y, 0), r, c, det='fin')
    if ventre == 'bas': m.masque(C, 0, -.62, .62, .4, v)
    elif ventre == 'grand': m.masque(C, 0, -.44, .74, .6, v)
    b = Bete(m, c, v, C); x = r[0] * .46; hp = rp * .62
    if pied is not False:
        for z, o in (((r[2] * .5, 'patte.av'), (-r[2] * .55, 'patte.ar')) if quatre_ else ((r[2] * .42, os),)): m.fuseau((x, hp, z - .02), (x * .92, y - r[1] * .55, z * .7), rp * .8, rp * .9, c, os=o, mir=True); m.pied(x, z, rp, hp, rp * 1.3, pied or c, o, doigts, griffes)
    return b

def goutte_(m, c, v=None, r=(.37, .44, .34), pied=None, ventre=None, profil=None, rp=.1, y=None):
    """un slime : une goutte molle sur deux pieds plats, avec ses petits bras"""
    b = rond(m, c, v, r, profil or GOUTTE, False, ventre=ventre, y=y or r[1] + .035); m.boule((r[0] * .44, .05, r[2] * .5), (rp, .05, rp * 1.2), pied or sombre(c, .14), os='pied', mir=True, det=None); return b
def bras_mou(b, c=None, main=None, leve=-.08, l=.12):
    C = b.C; a = (C.r[0] * .82, C.c[1] - C.r[1] * .18, .1); h = plus(a, (l, leve, .05)); b.m.fuseau(a, h, .056, .042, c or b.c, os='bras', mir=True, attache=True); b.m.boule(h, .047, main or c or b.c, os='bras', mir=True); return b

def esprit(m, c, v=None, r=(.31, .36, .28), y=.56, profil=None, pan=6, coulP=None):
    """un fantôme : une goutte qui flotte, le bas en pointes"""
    P = profil or [[-1, .3], [-.85, .56], [-.6, .86], [-.3, 1], [0, .96], [.3, .74], [.6, .46], [.85, .32], [1, .27]]; C = m.goutte((0, y, 0), r, c, profil=P, det='fin'); bas = y - r[1] * .72
    for i in range(pan): d = pol(i * 360 / pan); m.pointe((d[0] * r[0] * .32, bas, d[2] * r[2] * .32), (d[0] * .4, -1, d[2] * .4), .18, .07, coulP or c if i % 2 else clair(coulP or c, .2), os='queue', profil=FEUILLE, det='petit', attache=i == 0)
    m.pointe((0, bas - .02, -.02), (0, -1, -.35), .24, .09, coulP or c, os='queue', profil=FEUILLE); return Bete(m, c, v or clair(c, .5), C)

def piaf(m, c, v=None, bec='#f2a33a', patte='#e8953a', ailes=None, t=(.25, .22, .22), corps=(.2, .22, .19), haut=.16, env=.28, monte=-.25, queue=None, larg=.055, ventre=True, lb=.08, r=.018):
    """un oiseau sur ses deux pattes : le corps, la tête, le bec, les ailes à plumes, la queue"""
    v = v or clair(c, .7); y = haut + corps[1] * .82; C = m.boule((0, y, 0), corps, c, det='fin')
    if ventre: m.masque(C, 0, -.12, .7, .72, v)
    b = Bete(m, c, v, C, m.boule((0, y + corps[1] + t[1] * .62, .03), t, c, os='tete', det='fin', tete=True)); serres(m, corps[0] * .42, haut + .03, patte, r=r); b.lb = lb; b.bec_ = bec
    if ailes is not False: b.ailes(ailes or [sombre(c, .28), c, clair(c, .3)], env=env, monte=monte, larg=larg, y=.4, x=.86, z=0)
    b.queue_plumes(queue or [c, sombre(c, .2)], l=.2, w=.05); return b
def bec(b, v=-.3, l=.038, long=.085, c=None): b.m.bec(b.T, v, l * b.k, long * b.k, c or getattr(b, 'bec_', '#f2a33a')); return b

def poussin(m, c, v=None, r=(.33, .33, .3), profil=None, patte='#f5b82e', y=None, ventre='grand', aile=None, bout=None, bec_='#f5b82e'):
    """un oiseau tout rond (manchot, chouette, poussin) : la tête et le corps d'une pièce, de larges pieds"""
    b = rond(m, c, v, r, profil or HAUT_OEUF, False, ventre=ventre, y=y or r[1] + .055); x = r[0] * .42; b.bec_ = bec_
    for k in (-1, 0, 1): m.boule((x + k * .05, .032, .14 - abs(k) * .02), (.04, .032, .09), patte, rot=[0, k * 18, 0], os='patte', mir=True, det=None)
    m.boule((x, .045, .05), (.075, .045, .085), patte, os='patte', mir=True)
    if aile is not False: b.nageoires(aile or sombre(c, .12), l=.26, w=.1, os='aile', y=.05, bout=bout)
    return b

def dragon_(m, c, v=None, corne='#ffeeb8', peau='#f59a3a', t=(.255, .23, .235), corps=(.25, .3, .22), museau=True, griffes='#ffeeb8', pied=None, env=.44, h=.34, ailes=True, crete=True):
    """un dragon debout : le ventre à plis, le museau, les ailes de peau, la crête et la queue"""
    b = debout(m, c, v, t=t, corps=corps, pied=pied, griffes=griffes, gb=griffes, r=.05, jr=.085); y = b.C.c[1]
    for q in (-.62, -.4, -.18, .04): m.tache(b.C, 0, q, .11 - abs(q + .3) * .1, .006, sombre(b.v, .2), couche=2, ep=.01)
    if museau: b.M = m.boule((0, b.T.c[1] - t[1] * .32, b.T.c[2] + t[2] * .68), (t[0] * .62, t[1] * .4, t[2] * .5), c, os='tete', det='fin'); m.tache(b.M, .2, .55, .012, .009, sombre(c, .5), mir=True, couche=2)
    if ailes: b.ailes_peau(c, peau, env=env, h=h, y=.45, griffe=griffes or corne)
    if crete:
        for i, (yy, z) in enumerate(((.95, -.3), (.5, -.85), (-.1, -1))): m.pointe((0, b.T.c[1] + t[1] * yy * .9, b.T.c[2] + t[2] * z * .9), (0, 1 - i * .4, -.6 - i * .2), .1, .045, peau, ep=.02, os='tete', det='petit')
    return b

def poisson_(m, c, v=None, nag=None, r=(.29, .27, .33), y=.5, ventre=True, dos=.24, pattes=True, queue=.26, caud=True):
    """un poisson qui nage dans l'air : les nageoires, l'aileron du dos, la queue en éventail"""
    v = v or clair(c, .7); nag = nag or sombre(c, .15); C = m.boule((0, y, .04), r, c, det='fin'); b = Bete(m, c, v, C)
    if ventre: m.boule((0, y - r[1] * .34, .055), (r[0] * .86, r[1] * .68, r[2] * .95), v, det='fin')
    for i, (d, q) in enumerate((((1, .55, -.3), 1), ((1, .05, -.25), .82), ((.8, -.5, -.1), .6))): m.pointe((r[0] * .8, y - .02, .02), d, .28 * q, .075, nag, ep=.022, os='nageoire', mir=True, attache=i == 0, profil=PETALE); m.pointe((r[0] * .8, y - .02, .036), d, .2 * q, .026, clair(nag, .4), ep=.016, os='nageoire', mir=True, profil=FEUILLE, det='petit')
    if dos: lame(m, (0, y + r[1] * .84, -.02), (0, 1, -.5), dos, .12, nag, clair(nag, .35), 'corps')
    if pattes: m.pointe((r[0] * .4, y - r[1] * .8, .08), (.3, -1, .25), .15, .05, nag, ep=.026, os='patte', profil=PETALE, mir=True, attache=True)
    m.fuseau((0, y, -.2), (0, y + .01, -.4), r[1] * .58, r[1] * .28, c, os='queue', attache=True); m.boule((0, y + .01, -.4), r[1] * .28, c, os='queue2', attache=True)
    if caud:
        for d, q in (((0, 1, -.8), 1.1), ((0, .35, -1), 1), ((0, -.35, -1), .95), ((0, -1, -.8), 1)): eventail(m, (0, y + .01, -.4), d, queue * q, queue * .27, nag)
    return b

def ver(m, c, v=None, c2=None, t=(.24, .22, .22), y=.72, R=(.2, .18, .155, .12, .08), long=.62, ventre=True, bras=None, corps=(.19, .25, .17)):
    """un serpent ou une chenille : le buste dressé, puis quatre anneaux qui ondulent au sol"""
    v = v or clair(c, .55); c2 = c2 or c; C = m.goutte((0, y - t[1] - corps[1] * .55, .03), corps, c, profil=OEUF, det='fin'); ventre and m.masque(C, 0, -.12, .64, .7, v)
    m.fuseau((0, C.c[1], .03), (0, y - t[1] * .6, .06), corps[0] * .82, t[0] * .55, c)
    T = m.boule((0, y, .08), t, c, os='tete', det='fin', tete=True); X = (0, .03, .1, .04, -.08, -.13); Z = [-.02 - long * k for k in (0, .24, .48, .7, .88, 1.04)]; b = Bete(m, c, v, C, T); b.P = []
    for i, o in enumerate(('anneau.1', 'anneau.2', 'anneau.3', 'queue')):
        p, q = (X[i], max(R[i], .04) + (.1 if i == 0 else 0), Z[i]), (X[i + 1], max(R[i + 1], .03) * 1.0, Z[i + 1]); cc = c if i % 2 == 0 else c2
        m.fuseau(p, q, R[i], R[i + 1], cc, os=o, attache=True); m.boule(q, R[i + 1] * 1.04, cc, os=o); b.P.append((o, q, R[i + 1]))
    if bras: b.bras(c, bras, r=.036, bas=.1, y=.2)
    return b

def bestiole(m, c, v=None, c2=None, t=(.24, .22, .215), corps=(.17, .22, .16), pattes=None, ventre=True, y=.13, abdomen=None, bras=True, pied=None):
    """un insecte debout : la tête, le corps, l'abdomen derrière et ses petites pattes"""
    v = v or clair(c, .6); c2 = c2 or sombre(c, .3); C = m.goutte((0, y + corps[1], 0), corps, c, profil=OEUF, det='fin'); ventre and m.masque(C, 0, -.1, .68, .74, v)
    b = Bete(m, c, v, C, m.boule((0, y + corps[1] * 2 + t[1] * .6, .03), t, c, os='tete', det='fin', tete=True))
    if abdomen:
        for i, (yy, z, q) in enumerate(((.24, -.12, .1), (.2, -.22, .092), (.17, -.31, .07))): m.boule((0, yy + y - .08, z), q * corps[0] / .17, abdomen[i % len(abdomen)], os='queue', attache=i == 0)
    pc = pattes or c2
    for i, (x, z) in enumerate(((.62, .3), (.95, -.1), (.62, -.6))): m.fuseau((corps[0] * x, y + .06, corps[2] * z), (corps[0] * x * 1.35, .06, corps[2] * z * 1.4), .03, .026, pc, os='patte.%d' % (i + 1), mir=True, attache=True, det='petit'); m.boule((corps[0] * x * 1.4, .035, corps[2] * z * 1.4 + .02), (.045, .035, .058), pied or pc, os='patte.%d' % (i + 1), mir=True)
    if bras: b.bras(pc, pied or pc, r=.03, bas=.12, sort=.06, avant=.07, y=.3, x=.8)
    return b

def crabe(m, c, v=None, r=(.35, .23, .27), pinces=1, c2=None, droite=1, y=.38):
    """un crabe : la carapace, le visage devant, deux pinces et trois paires de pattes"""
    v = v or clair(c, .6); c2 = c2 or sombre(c, .15); C = m.boule((0, y, 0), r, c, det='fin'); m.boule((0, y - .1, .04), (r[0] * .82, r[1] * .55, r[2] * .9), v, det='fin')
    F = m.boule((0, y, .12), (r[0] * .72, r[1] * .8, r[2] * .7), c, os='tete', det='fin', tete=True); b = Bete(m, c, v, C, F)
    for s in (1, -1):
        q = pinces * (droite if s < 0 else 1); a, h = (s * r[0] * .82, y - .03, .12), (s * (r[0] + .1), y - .1, .21); m.fuseau(a, h, .05, .055, c, os='bras', attache=True); m.boule(h, .06, c2, os='bras')
        P = m.boule(plus(h, (s * .035 * q, -.01, .06)), (.12 * q, .135 * q, .11 * q), c, os='bras', det='fin'); o = P.c
        m.pointe(plus(o, (s * .05 * q, .05 * q, .04)), (-s * .35, 1, .5), .2 * q, .075 * q, c, os='bras', profil=CORNE); m.pointe(plus(o, (-s * .05 * q, .05 * q, .05)), (-s * .9, .75, .5), .15 * q, .05 * q, c2, os='bras', profil=CORNE)
        for k in range(3): m.boule(plus(o, (s * (.028 - k * .008) * q, (.1 + k * .035) * q, .085 * q)), .013 * q, v, os='bras', det='petit')
        m.tache(P, s * .3, -.1, .035 * q, .026 * q, clair(c, .35), couche=2)
    x = r[0] / .35; pattesFines(m, [((.26 * x, y - .1, .06), (.43 * x, y - .02, .08), (.5 * x, 0, .12)), ((.27 * x, y - .1, -.04), (.46 * x, y - .01, -.06), (.56 * x, 0, -.08)), ((.24 * x, y - .1, -.13), (.41 * x, y - .02, -.22), (.5 * x, 0, -.3))], c, c2, r=.031, bague=clair(c, .2)); return b

def robot(m, c, v=None, r=(.35, .33, .32), y=.5, roue='#2c3450', jante=None, quatre_=True, profil=None, rr=.13):
    """un robot rond sur ses roues à crampons"""
    v = v or clair(c, .35); C = m.goutte((0, y, 0), r, c, profil=profil, det='fin') if profil else m.boule((0, y, 0), r, c, det='fin'); b = Bete(m, c, v, C); jante = jante or v; X = r[0] * .78
    m.forme('boite', (0, rr + .06, 0), (r[0] * .46, .045, r[2] * .6), sombre(c, .35))
    for z, o in (((.15, 'roue.av'), (-.17, 'roue.ar')) if quatre_ else ((0, 'roue.av'),)):
        m.fuseau((r[0] * .3, rr + .05, z), (X * .95, rr, z), .028, .028, roue, det='petit', mir=True); m.forme('cylindre', (X, rr, z), (rr, .11, rr), roue, rot=[0, 0, 90], os=o, mir=True, det='fin')
        m.forme('cylindre', (X + .057, rr, z), (rr * .56, .016, rr * .56), jante, rot=[0, 0, 90], os=o, mir=True); m.forme('cylindre', (X + .066, rr, z), (rr * .2, .016, rr * .2), clair(jante, .5), rot=[0, 0, 90], os=o, mir=True, det='petit')
        for k in range(8): a = 2 * math.pi * k / 8; m.forme('boite', (X, rr + math.cos(a) * rr, z + math.sin(a) * rr), (.053, .013, .019), sombre(roue, .35), rot=[math.degrees(a), 0, 0], os=o, mir=True)
    return b

# ---- des objets tout faits ----
def engrenage(m, p, r, c, axe=(0, 0, 0), os='corps', dents=8, trou=None, ep=.05):
    """une roue dentée ; axe : ses rotations (0 : posée à plat, l'axe vers le haut)"""
    m.forme('cylindre', p, (r, ep, r), c, rot=list(axe), os=os, det='fin')
    for k in range(dents): a = 2 * math.pi * k / dents; q = tourner(axe, (math.sin(a) * r * 1.08, 0, math.cos(a) * r * 1.08)); ax = [axe[0], axe[1], axe[2]]; m.boule(plus(p, q), (r * .2, r * .2, r * .2), c, os=os, det='petit')
    n = tourner(axe, (0, 1, 0))
    for s in (1, -1): m.forme('cylindre', plus(p, n, s * ep * .42), (r * .5, ep * .3, r * .5), trou or sombre(c, .35), rot=list(axe), os=os)
def coquille(m, p, r, c, c2=None, os='corps', n=9):
    """un coquillage en spirale (dans le plan de profil), posé sur le dos ou sur la tête"""
    c2 = c2 or clair(c, .4); y, z, q, a = p[1], p[2], r, -60
    for i in range(n):
        t = math.radians(a + i * 48); k = 1 - i * .095; m.boule((p[0], p[1] + math.sin(t) * r * .62 * k, p[2] - math.cos(t) * r * .62 * k), (r * .62 * k * (1 + .05 * i), r * .5 * k, r * .5 * k), c if i % 2 else c2, os=os, det=None if i > 1 else 'fin')
    m.boule(p, (r * .72, r * .34, r * .34), c, os=os)
def conque(m, base, d, l, r, c, c2, os='corps', n=6):
    """un coquillage pointu à étages"""
    d = norme(d)
    for i in range(n): k = 1 - i / n; m.forme('sphere', plus(base, d, l * i / n * .95), (r * k * 1.02, r * k * .52 + .02, r * k), c if i % 2 else c2, rot=versHaut(d), os=os, det='fin' if i < 2 else None)
    m.pointe(plus(base, d, l * .8), d, l * .28, r * .2, c2, os=os)
