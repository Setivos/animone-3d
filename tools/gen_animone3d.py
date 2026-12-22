"""Écrit les modèles 3D des Animones en glTF 2.0 binaire : contenu/animones3d/<id>.glb

    python3 tools/gen_animone3d.py            tous les Animones de contenu/animones/liste.json
    python3 tools/gen_animone3d.py braisou    un seul
    python3 tools/gen_animone3d.py squelettes seulement les animations (contenu/squelettes3d/)

Pour l'instant, le modèle vient des formes simples (« modele » dans contenu/animones/<id>.json, voir tools/modeles.py).
Le jeu lit le .glb ; un modèle fait dans Blender (export glTF binaire) peut le remplacer tel quel.

Squelettes : si la fiche a « squelette » (bipede, quadrupede, oiseau, dragon, slime… : FAMILLES), chaque forme est rattachée à un os (tête, corps,
bras ou ailes, jambes ou pattes, queue) et le .glb a une peau (skin). Les animations de la famille (12, plus les gestes d'attaque : GESTES)
sont écrites une seule fois dans contenu/squelettes3d/<famille>.glb ; le jeu les applique à tous les Animones de la famille par le nom
des os. Un .glb fait dans Blender peut aussi avoir ses propres animations (mêmes noms) : elles passent avant.

Ce que le jeu lit dans un .glb (source/modele.h) :
  - les maillages en triangles : POSITION, NORMAL (sinon calculée), COLOR_0 (sinon la couleur du matériau),
    JOINTS_0 et WEIGHTS_0 (peau : 4 os par sommet au plus, 32 os au plus) ;
  - la peau (skins[0]) et les animations (translation, rotation, échelle ; LINEAR ou STEP) ;
  - la couleur du matériau (baseColorFactor) ; un matériau avec emissiveFactor « brille dans le noir » (lumineux) ;
  - les nœuds de la scène avec leurs transformations (matrix ou translation / rotation / scale) ;
  - les niveaux de détail (extension MSFT_lod sur le nœud du maillage : LOD 1 sur la carte, LOD 2 de loin).
Repère : y vers le haut, z vers l'avant (celui de glTF), environ 1 m de haut.
Les couleurs d'un glTF sont linéaires : on convertit les couleurs « #rrggbb » (sRGB) en linéaire ici, le jeu fait l'inverse.
"""
import json, math, os, struct, sys

ICI = os.path.dirname(os.path.abspath(__file__)); RACINE = os.path.dirname(ICI)
CONTENU = os.path.join(RACINE, 'contenu')


# ---- petites maths (mêmes conventions que source/maths.h) ----
def mmul(a, b):   # matrices 4x4 rangées par colonnes
    r = [0.0] * 16
    for c in range(4):
        for l in range(4):
            r[c * 4 + l] = sum(a[k * 4 + l] * b[c * 4 + k] for k in range(4))
    return r
def ident(): return [1.0 if i in (0, 5, 10, 15) else 0.0 for i in range(16)]
def trans(t): r = ident(); r[12], r[13], r[14] = t; return r
def echelle(s): r = ident(); r[0], r[5], r[10] = s; return r
def rotX(a): c, s = math.cos(a), math.sin(a); r = ident(); r[5], r[6], r[9], r[10] = c, s, -s, c; return r
def rotY(a): c, s = math.cos(a), math.sin(a); r = ident(); r[0], r[2], r[8], r[10] = c, -s, s, c; return r
def rotZ(a): c, s = math.cos(a), math.sin(a); r = ident(); r[0], r[1], r[4], r[5] = c, s, -s, c; return r
def point(m, p):
    x, y, z = p
    return (m[0] * x + m[4] * y + m[8] * z + m[12], m[1] * x + m[5] * y + m[9] * z + m[13], m[2] * x + m[6] * y + m[10] * z + m[14])
def transfo(pos, rot, taille):
    d = math.pi / 180
    r = mmul(rotZ(rot[2] * d), mmul(rotY(rot[1] * d), rotX(rot[0] * d)))
    return mmul(trans(pos), mmul(r, echelle(taille)))
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def norm(a):
    l = math.sqrt(a[0] ** 2 + a[1] ** 2 + a[2] ** 2)
    return (a[0] / l, a[1] / l, a[2] / l) if l > 1e-6 else (0.0, 1.0, 0.0)


def lineaire(hexa):
    v = int(hexa[1:7], 16) if hexa and hexa.startswith('#') else 0x888888
    def un(c):
        c /= 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return (un((v >> 16) & 255), un((v >> 8) & 255), un(v & 255))


# ---- les formes simples, triangle par triangle (comme cSphere, cTronc, cBoite de source/rendu.h) ----
class Faces:
    """(lumineux, couleur, texture) -> triangles ; os : l'os des formes en cours ; tex, rep : la texture des formes en cours
    (contenu/textures/<nom>.png, rep = répétitions par mètre ; mêmes coordonnées que cTriUV de source/rendu.h).
    Peinte (« peinture », « ilots » : admin → Modèles 3D → Peindre sur le modèle) : chaque face (îlot, posé par ilot()) est
    étirée sur sa place de l'image peinte (256 x 256), comme cTriUV de source/rendu.h."""
    def __init__(self): self.groupes = {}; self.os = 0; self.tex = None; self.rep = 1.0; self.peint = None; self.il = 0; self.B = {}
    def ilot(self, k, u0, v0, u1, v1): self.il = k; self.B[k] = (u0, v0, u1, v1)
    def tri(self, a, b, c, col, lum, uv=None):
        R = self.peint['ilots'][self.il] if self.peint and uv and self.il < len(self.peint['ilots']) else None
        if R and len(R) == 4 and R[2] > 0:
            B, q = self.B[self.il], []
            for k in range(3):
                for e in range(2):
                    lo, hi = B[e], B[e + 2]
                    t = min(1.0, max(0.0, (uv[2 * k + e] - lo) / (hi - lo))) if hi - lo > 1e-6 else .5
                    q.append((R[e] + .5 + t * (R[e + 2] - 1)) / PEINT_N)
            if self.peint['blanc']: col = '#ffffff'
            self.groupes.setdefault((lum, col if lum else None, 'peint:' + self.peint['image']), []).append((a, b, c, col, self.os, tuple(q)))
            return
        r = self.rep
        uv = tuple(x * r for x in uv) if (uv and self.tex) else None
        self.groupes.setdefault((lum, col if lum else None, self.tex or ''), []).append((a, b, c, col, self.os, uv))
    def quad(self, a, b, c, d, col, lum, uv=None):
        self.tri(a, b, c, col, lum, uv and uv[0:6]); self.tri(a, c, d, col, lum, uv and (uv[0], uv[1], uv[4], uv[5], uv[6], uv[7]))

PEINT_N = 256   # l'image peinte d'un modèle : 256 x 256 (PEINT_N de source/rendu.h)

def axes(m):   # les longueurs des axes de la matrice (m4axes de rendu.h)
    return tuple(math.sqrt(m[4 * k] ** 2 + m[4 * k + 1] ** 2 + m[4 * k + 2] ** 2) for k in range(3))

def sphere(f, m, col, lum, lon=12, lat=8):
    def sp(t, p): return point(m, (math.sin(t) * math.sin(p), math.cos(t), math.sin(t) * math.cos(p)))
    L = axes(m); tour_, haut = math.pi * (L[0] + L[2]), math.pi * L[1]
    f.ilot(0, 0, 0, tour_, haut)
    for j in range(lat):
        for i in range(lon):
            t0, t1 = math.pi * j / lat, math.pi * (j + 1) / lat
            p0, p1 = 2 * math.pi * i / lon, 2 * math.pi * (i + 1) / lon
            a, b, d, e = sp(t0, p0), sp(t1, p0), sp(t1, p1), sp(t0, p1)
            u0, u1, v0, v1 = i / lon * tour_, (i + 1) / lon * tour_, j / lat * haut, (j + 1) / lat * haut
            if j > 0: f.tri(a, b, e, col, lum, (u0, v0, u0, v1, u1, v0))
            if j < lat - 1: f.tri(b, d, e, col, lum, (u0, v1, u1, v1, u1, v0))

def tronc(f, m, rb, rt, col, lum, seg=10):
    L = axes(m); tour_, haut = math.pi * (L[0] + L[2]) * max(rb, rt), L[1]
    f.ilot(1, -rb * L[0], -rb * L[2], rb * L[0], rb * L[2]); f.ilot(2, -rt * L[0], -rt * L[2], rt * L[0], rt * L[2]); f.ilot(0, 0, 0, tour_, haut)
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        s0, c0, s1, c1 = math.sin(a0), math.cos(a0), math.sin(a1), math.cos(a1)
        u0, u1 = i / seg * tour_, (i + 1) / seg * tour_
        b0 = point(m, (s0 * rb, -.5, c0 * rb)); b1 = point(m, (s1 * rb, -.5, c1 * rb))
        h0 = point(m, (s0 * rt, .5, c0 * rt)); h1 = point(m, (s1 * rt, .5, c1 * rt))
        cb, ch = point(m, (0, -.5, 0)), point(m, (0, .5, 0))
        f.il = 0
        if rt > 0: f.quad(b0, b1, h1, h0, col, lum, (u0, haut, u1, haut, u1, 0, u0, 0))
        else: f.tri(b0, b1, ch, col, lum, (u0, haut, u1, haut, (u0 + u1) / 2, 0))
        f.il = 1; f.tri(cb, b1, b0, col, lum, (0, 0, s1 * rb * L[0], c1 * rb * L[2], s0 * rb * L[0], c0 * rb * L[2]))
        f.il = 2
        if rt > 0: f.tri(ch, h0, h1, col, lum, (0, 0, s0 * rt * L[0], c0 * rt * L[2], s1 * rt * L[0], c1 * rt * L[2]))

def tour(f, m, profil, col, lum, lon=12):
    """une forme de révolution (une goutte, une poire) : profil = [[y, r], ...] du bas (y = -1) vers le haut (y = 1),
    r = rayon (1 = la taille de la forme en x et en z)"""
    anneaux = [[point(m, (math.sin(2 * math.pi * i / lon) * r, y, math.cos(2 * math.pi * i / lon) * r)) for i in range(lon)] for y, r in profil]
    L = axes(m); tour_ = math.pi * (L[0] + L[2]) * max(r for _, r in profil)
    ys = [y for y, _ in profil]; r0, rn = profil[0][1], profil[-1][1]
    f.ilot(1, -r0 * L[0], -r0 * L[2], r0 * L[0], r0 * L[2]); f.ilot(2, -rn * L[0], -rn * L[2], rn * L[0], rn * L[2])
    f.ilot(0, 0, (1 - max(ys)) * L[1], tour_, (1 - min(ys)) * L[1])
    for a, b, (ya, ra), (yb, rb) in zip(anneaux, anneaux[1:], profil, profil[1:]):
        va, vb = (1 - ya) * L[1], (1 - yb) * L[1]; f.il = 0
        for i in range(lon):
            j = (i + 1) % lon; u0, u1 = i / lon * tour_, (i + 1) / lon * tour_
            if ra > 1e-4: f.tri(a[i], a[j], b[j] if rb > 1e-4 else b[0], col, lum, (u0, va, u1, va, u1, vb))
            if rb > 1e-4: f.tri(a[i], b[j], b[i], col, lum, (u0, va, u1, vb, u0, vb))
    def plat(i, r): return (math.sin(2 * math.pi * i / lon) * r * L[0], math.cos(2 * math.pi * i / lon) * r * L[2])
    if r0 > 1e-4:                                                      # un fond plat en bas, et en haut (à plat, comme cTour)
        c = point(m, (0, profil[0][0], 0)); f.il = 1
        for i in range(lon): j = (i + 1) % lon; f.tri(c, anneaux[0][j], anneaux[0][i], col, lum, (0, 0) + plat(j, r0) + plat(i, r0))
    if rn > 1e-4:
        c = point(m, (0, profil[-1][0], 0)); f.il = 2
        for i in range(lon): j = (i + 1) % lon; f.tri(c, anneaux[-1][i], anneaux[-1][j], col, lum, (0, 0) + plat(i, rn) + plat(j, rn))

def boite(f, m, col, lum):
    p = [point(m, (1 if i & 1 else -1, 1 if i & 2 else -1, 1 if i & 4 else -1)) for i in range(8)]
    X, Y, Z = (2 * x for x in axes(m))
    f.ilot(0, 0, 0, X, Y); f.quad(p[4], p[5], p[7], p[6], col, lum, (0, Y, X, Y, X, 0, 0, 0))
    f.ilot(1, 0, 0, X, Y); f.quad(p[1], p[0], p[2], p[3], col, lum, (0, Y, X, Y, X, 0, 0, 0))
    f.ilot(2, 0, 0, Z, Y); f.quad(p[5], p[1], p[3], p[7], col, lum, (0, Y, Z, Y, Z, 0, 0, 0))
    f.ilot(3, 0, 0, Z, Y); f.quad(p[0], p[4], p[6], p[2], col, lum, (0, Y, Z, Y, Z, 0, 0, 0))
    f.ilot(4, 0, 0, X, Z); f.quad(p[6], p[7], p[3], p[2], col, lum, (0, Z, X, Z, X, 0, 0, 0))
    f.ilot(5, 0, 0, X, Z); f.quad(p[0], p[1], p[5], p[4], col, lum, (0, 0, X, 0, X, Z, 0, Z))

def prisme(f, m, col, lum):   # cPrisme de rendu.h
    a, b, h = point(m, (-1, -1, 1)), point(m, (1, -1, 1)), point(m, (0, 1, 1))
    a2, b2, h2 = point(m, (-1, -1, -1)), point(m, (1, -1, -1)), point(m, (0, 1, -1))
    X, Y, Z = (2 * x for x in axes(m)); P = math.dist(h, a)
    f.ilot(0, 0, 0, X, Y); f.tri(a, b, h, col, lum, (0, Y, X, Y, X / 2, 0))
    f.ilot(1, 0, 0, X, Y); f.tri(b2, a2, h2, col, lum, (0, Y, X, Y, X / 2, 0))
    f.ilot(2, 0, 0, Z, P); f.quad(a2, a, h, h2, col, lum, (0, P, Z, P, Z, 0, 0, 0))
    f.ilot(3, 0, 0, Z, P); f.quad(b, b2, h2, h, col, lum, (0, P, Z, P, Z, 0, 0, 0))
    f.ilot(4, 0, 0, Z, X); f.quad(a, a2, b2, b, col, lum, (0, 0, Z, 0, Z, X, 0, X))

# les niveaux de détail (cahier des charges) : LOD 0 combat et Animopédia, LOD 1 sur la carte, LOD 2 de loin
LODS = [{'lon': 12, 'lat': 8, 'seg': 10}, {'lon': 8, 'lat': 6, 'seg': 7}, {'lon': 5, 'lat': 3, 'seg': 5}]
# un Animone fait de beaucoup de formes descend plus bas pour tenir les budgets (LOD 1 : 1 500 triangles, LOD 2 : 500)
PLUS_SIMPLES = {1: [{'lon': 7, 'lat': 5, 'seg': 6}, {'lon': 6, 'lat': 4, 'seg': 5}, {'lon': 5, 'lat': 4, 'seg': 4}],
                2: [{'lon': 4, 'lat': 3, 'seg': 4}, {'lon': 4, 'lat': 2, 'seg': 3}, {'lon': 3, 'lat': 2, 'seg': 3}]}
BUDGET = {1: 1500, 2: 500}
# si cela ne suffit pas (modèles détaillés de tools/recettes3d.py) : « prof » = le profil des formes « tour » réduit à 3 anneaux,
# « mini » = les détails plus petits que cela (en mètres) ne sont plus dessinés de loin
PLUS_SIMPLES[1] += [dict(PLUS_SIMPLES[1][-1], prof=3, mini=m) for m in (.012, .02, .03, .045, .06, .075, .09)]
PLUS_SIMPLES[2] += [dict(PLUS_SIMPLES[2][-1], prof=3, mini=m) for m in (.02, .03, .035, .04, .045, .05, .055, .06, .065, .07, .08, .1)]
# « detail » d'une forme (tools/dessin3d.py) : « fin » pour les grandes formes (plus de facettes de près, LOD 0),
# « petit » pour les détails (reflets, griffes, taches : peu de facettes, presque rien de loin)
DETAIL = {'fin': lambda L, lod: {'lon': L['lon'] * 3 // 2, 'lat': L['lat'] * 3 // 2, 'seg': L['seg'] * 3 // 2} if lod == 0 else L,
          'petit': lambda L, lod: [{'lon': 6, 'lat': 4, 'seg': 6}, {'lon': 4, 'lat': 3, 'seg': 4}, {'lon': 3, 'lat': 2, 'seg': 3}][lod]}

def profilSimple(p):
    """le profil d'une « tour » réduit à ses deux bouts et à son anneau le plus large"""
    if len(p) <= 3: return p
    k = max(range(1, len(p) - 1), key=lambda i: p[i][1])
    return [p[0], p[k], p[-1]]

def formes(modele, sq=None, lod=0, L=None):
    """les triangles des formes ; avec un squelette (sq), chaque forme est rattachée à un os"""
    if L is None and lod in BUDGET:
        n = lambda f: sum(len(t) for t in f.groupes.values())
        for L2 in [LODS[lod]] + PLUS_SIMPLES[lod]:
            f = formes(modele, sq, lod, L2)
            if n(f) <= BUDGET[lod]: break
        for q in (2, 3, 4, 6):                                          # tout d'un coup presque plus rien (des pétales tous pareils) : on en garde un sur q
            if n(f) >= BUDGET[lod] * .3: break
            g = formes(modele, sq, lod, dict(L2, un_sur=q))
            if n(g) <= BUDGET[lod]: f = g
        return f
    f = Faces(); L = L or LODS[lod]
    for rang, s in enumerate(modele):
        forme = s.get('forme', 'sphere')
        pos, taille, rot = s.get('pos', [0, 0, 0]), s.get('taille', [.1, .1, .1]), s.get('rot', [0, 0, 0])
        col, lum = s.get('couleur', '#888888'), bool(s.get('lumineux'))
        if sorted(taille)[1] < L.get('mini', 0) and (not L.get('un_sur') or rang % L['un_sur'] or sorted(taille)[1] < .02): continue
        for k in range(2 if s.get('miroir') else 1):
            p, r = list(pos), list(rot)
            if k: p[0], r[1], r[2] = -p[0], -r[1], -r[2]
            m = transfo(p, r, taille)
            L2 = DETAIL[s['detail']](L, lod) if s.get('detail') in DETAIL else L
            if sq: f.os = sq['os_de'](p, s.get('os'))
            f.tex = s.get('texture') or None; f.rep = float(s.get('rep') or 1)
            pe, il = s.get('peinture'), s.get('ilots')
            f.peint = {'image': pe, 'ilots': il, 'blanc': str(col).startswith('#')} if pe and isinstance(il, list) else None
            if forme == 'cone': tronc(f, m, 1, 0, col, lum, L2['seg'])
            elif forme == 'cylindre': tronc(f, m, 1, 1, col, lum, L2['seg'])
            elif forme == 'boite': boite(f, m, col, lum)
            elif forme == 'prisme': prisme(f, m, col, lum)
            elif forme == 'tour' and s.get('profil'): tour(f, m, profilSimple(s['profil']) if L.get('prof') else s['profil'], col, lum, L2['lon'] + (0 if L.get('prof') else 2))
            else: sphere(f, m, col, lum, L2['lon'], L2['lat'])
    return f


# ---- les squelettes (cahier des charges : un squelette par famille de corps, animations partagées) ----
# Chaque os : nom, parent. Les animations ne tournent que les os (et déplacent la racine) :
# elles vont donc à tous les Animones d'une famille, quelle que soit leur taille.
FAMILLES = {
    'bipede': ['racine', 'corps', 'tete', 'bras.g', 'bras.d', 'jambe.g', 'jambe.d', 'queue'],
    'quadrupede': ['racine', 'corps', 'tete', 'patte.av.g', 'patte.av.d', 'patte.ar.g', 'patte.ar.d', 'queue'],
    'oiseau': ['racine', 'corps', 'tete', 'aile.g', 'aile.d', 'patte.g', 'patte.d', 'queue'],
    # (demande de steve, 2026-12-22 : un squelette qui va à chaque corps)
    'dragon': ['racine', 'corps', 'tete', 'bras.g', 'bras.d', 'jambe.g', 'jambe.d', 'aile.g', 'aile.d', 'queue'],   # debout, avec des ailes
    'griffon': ['racine', 'corps', 'tete', 'patte.av.g', 'patte.av.d', 'patte.ar.g', 'patte.ar.d', 'aile.g', 'aile.d', 'queue'],     # à quatre pattes, avec des ailes
    'slime': ['racine', 'corps', 'tete', 'bras.g', 'bras.d', 'pied.g', 'pied.d', 'queue'],      # une goutte molle : elle s'écrase et rebondit
    'poisson': ['racine', 'corps', 'tete', 'nageoire.g', 'nageoire.d', 'patte.g', 'patte.d', 'queue', 'queue2'],    # nage dans l'air
    'serpent': ['racine', 'corps', 'tete', 'bras.g', 'bras.d', 'anneau.1', 'anneau.2', 'anneau.3', 'queue'],        # des anneaux qui ondulent
    'insecte': ['racine', 'corps', 'tete', 'bras.g', 'bras.d', 'aile.g', 'aile.d', 'antenne.g', 'antenne.d']        # aussi araignées et crabes
               + ['patte.%d.%s' % (i, c) for i in (1, 2, 3, 4) for c in 'gd'] + ['queue'],
    'tentacules': ['racine', 'corps', 'tete', 'bras.g', 'bras.d'] + ['tentacule.%d' % i for i in range(1, 9)],      # méduses et pieuvres
    'fantome': ['racine', 'corps', 'tete', 'bras.g', 'bras.d', 'queue', 'satellite'],           # flotte ; « satellite » tourne autour de lui
    'roulant': ['racine', 'corps', 'tete', 'bras.g', 'bras.d', 'roue.av.g', 'roue.av.d', 'roue.ar.g', 'roue.ar.d'], # un robot sur ses roues
}
PARENT = {'racine': None, 'corps': 'racine', 'queue2': 'queue', 'anneau.2': 'anneau.1', 'anneau.3': 'anneau.2'}   # les autres : corps
PIEDS = {'quadrupede': 'patte', 'griffon': 'patte', 'oiseau': 'patte', 'poisson': 'patte', 'slime': 'pied'}      # le nom des jambes (sinon : jambe)

def squelette(famille, modele):
    """les os d'un Animone : où chaque forme s'accroche, et les pivots (calculés sur les formes)"""
    noms = FAMILLES[famille]
    # la tête : la plus haute des grosses sphères, s'il y a un corps plus bas
    spheres = [s for s in modele if s.get('forme', 'sphere') == 'sphere' and min(s['taille'][:2]) > .15]
    tete = max(spheres, key=lambda s: s['pos'][1]) if spheres else None
    tete = next((s for s in modele if s.get('tete')), tete)           # « tete » : la forme dit elle-même qu'elle est la tête
    if tete and not any(s['pos'][1] < tete['pos'][1] - .2 for s in spheres): tete = None   # une seule boule : pas de cou
    ty, tr, tz = (tete['pos'][1], tete['taille'][1], tete['pos'][2]) if tete else (99, 0, 0)
    membreHaut = 'aile' if famille in ('oiseau', 'griffon') else 'nageoire' if famille == 'poisson' else 'bras'
    def os_de(p, force=None):
        x, y, z = p
        cote = 'g' if x > 0 else 'd'                       # l'Animone regarde vers +z : sa gauche est en +x
        if force:                                          # « os » dans la forme : bras, jambe, aile, patte, tete…
            n = force if force in noms else force + '.' + cote
            if n in noms: return noms.index(n)
        if z <= -.24 and abs(x) < .2: n = 'queue'
        elif y >= ty - tr * .8: n = 'tete'
        elif y < .22 and abs(x) > .05:
            n = ('patte.' + ('av' if z > 0 else 'ar') + '.' + cote) if famille in ('quadrupede', 'griffon') else \
                (PIEDS.get(famille, 'jambe') + '.' + cote)
        elif abs(x) >= .15 and famille != 'quadrupede': n = membreHaut + '.' + cote
        else: n = 'corps'
        return noms.index(n) if n in noms else noms.index('corps')
    # les pivots : la moyenne des formes de chaque os, posée à l'attache
    groupes = {n: [] for n in noms}; attaches = {}                    # « attache » : la forme posée à la charnière de son os
    for s in modele:
        for k in range(2 if s.get('miroir') else 1):
            p = list(s['pos'])
            if k: p[0] = -p[0]
            n = noms[os_de(p, s.get('os'))]; groupes[n].append((p, s['taille']))
            if s.get('attache'): attaches.setdefault(n, tuple(p))
    def moy(l, i, d): return sum(p[i] for p, _ in l) / len(l) if l else d
    piv = {'racine': (0, 0, 0)}
    c = groupes['corps']; piv['corps'] = (0, moy(c, 1, .35), moy(c, 2, 0))
    piv['tete'] = (0, ty - tr * .7, tz) if tete else (0, .7, 0)
    for n in noms[3:]:
        l = groupes[n]
        if n == 'queue': piv[n] = (0, moy(l, 1, .35), max((p[2] + t[2] for p, t in l), default=-.2))
        elif n.startswith(('jambe', 'patte', 'pied')): piv[n] = (moy(l, 0, .1), max((p[1] + t[1] for p, t in l), default=.2), moy(l, 2, 0))
        else:  # bras, ailes : attachés côté corps
            x = moy(l, 0, .2); piv[n] = (x - (.08 if x > 0 else -.08), moy(l, 1, .5), moy(l, 2, 0))
        if n == 'satellite': piv[n] = (0, piv[n][1], 0)                                       # il tourne autour du corps
        if n.startswith('roue'): piv[n] = (moy(l, 0, .1), moy(l, 1, .1), moy(l, 2, 0))        # une roue tourne autour de son centre
    piv.update({n: p for n, p in attaches.items() if n != 'racine'})
    return {'famille': famille, 'noms': noms, 'pivots': [piv[n] for n in noms], 'os_de': os_de}

def parent(n, noms=()):
    if n == 'queue' and 'anneau.3' in noms: return 'anneau.3'          # le serpent : la queue finit la chaîne des anneaux
    return PARENT.get(n, 'corps')


# ---- les 12 animations obligatoires (cahier des charges, section 5) ----
# Chaque animation : durée, boucle ou non, et pour un instant u (0 à 1) les rotations des os (degrés, x y z)
# et le déplacement / la taille de la racine.
def _cote(n): return 1 if n.endswith('.g') else -1
def _role(n): return n.split('.')[0]

def pose(anim, n, u):
    """renvoie (rotation en degrés, translation, échelle) de l'os n à l'instant u"""
    w = 2 * math.pi * u; s = math.sin; r = [0, 0, 0]; t = [0, 0, 0]; e = 1
    role, cote = _role(n), _cote(n)
    avant = 1 if '.av.' in n else -1 if '.ar.' in n else 0
    pied = role in ('jambe', 'patte'); haut = role in ('bras', 'aile')
    if anim == 'attente':
        if n == 'racine': t[1] = .01 * s(2 * w)
        if role == 'corps': r[0] = 2 * s(w)
        if role == 'tete': r[2] = 4 * s(w)
        if role == 'queue': r[1] = 12 * s(w)
        if role == 'aile': r[2] = cote * 6 * s(w)
    elif anim in ('marche', 'course'):
        a = 28 if anim == 'marche' else 45
        if n == 'racine': t[1] = (.04 if anim == 'marche' else .09) * abs(s(w))
        if role == 'corps': r[0] = 0 if anim == 'marche' else 10; r[2] = 3 * s(w)
        if pied: r[0] = a * s(w) * cote * (avant or 1)         # quadrupède : les pattes en diagonale vont ensemble
        if role == 'bras': r[0] = -a * .7 * s(w) * cote
        if role == 'aile': r[2] = cote * (12 + (10 if anim == 'marche' else 35) * s(2 * w))
        if role == 'queue': r[1] = 18 * s(w)
        if role == 'tete': r[0] = 3 * s(2 * w)
    elif anim == 'saut-de-joie':
        k = s(math.pi * u)
        if n == 'racine': t[1] = .35 * k
        if role == 'corps': r[0] = -8 * k
        if role == 'tete': r[0] = -15 * k
        if haut: r[2] = cote * 70 * k
        if pied: r[0] = 25 * k
        if role == 'queue': r[1] = 30 * s(2 * w)
    elif anim == 'attaque-physique':
        k = -1 if u < .3 else 1
        f = s(math.pi * u / .3) if u < .3 else s(math.pi * min(1, (u - .3) / .4))
        if n == 'racine': t[2] = (-.1 if u < .3 else .35) * f
        if role == 'corps': r[0] = (-15 if u < .3 else 25) * f
        if role == 'tete': r[0] = 10 * k * f
        if haut: r[0] = -50 * f * (1 if u >= .3 else -.3)
    elif anim == 'attaque-distance':
        f = s(math.pi * min(1, u / .8))
        if role == 'corps': r[0] = -10 * f if u < .4 else 12 * f
        if role == 'tete': r[0] = 20 * f if u > .4 else -10 * f
        if haut: r[0] = -70 * f
        if n == 'racine': t[2] = -.06 * f
    elif anim == 'attaque-statut':
        f = s(math.pi * u)
        if n == 'racine': r[1] = 360 * (3 * u * u - 2 * u * u * u); t[1] = .12 * f
        if haut: r[2] = cote * 45 * f
        if role == 'tete': r[0] = -12 * f
    elif anim == 'coup-recu':
        f = s(math.pi * u) * (1 - u * .5)
        if n == 'racine': t[2] = -.15 * f
        if role == 'corps': r[0] = -20 * f; r[2] = 6 * s(6 * w) * (1 - u)
        if role == 'tete': r[0] = -20 * f
        if haut: r[2] = cote * 35 * f
    elif anim == 'ko':
        f = min(1, u / .6); f = f * f * (3 - 2 * f)
        if n == 'racine': r[2] = 88 * f; t[1] = .12 * s(math.pi * min(1, u / .6)); t[0] = -.15 * f
        if role == 'tete': r[0] = 20 * f
        if pied or haut: r[0] = 25 * f
    elif anim == 'entree-combat':
        if n == 'racine': t[1] = .3 * abs(s(2 * w)) * (1 - u)
        if role == 'bras' or role == 'aile': r[2] = cote * 50 * abs(s(2 * w)) * (1 - u)
        if role == 'tete': r[0] = -10 * s(math.pi * u)
        if role == 'queue': r[1] = 30 * s(3 * w) * (1 - u)
    elif anim == 'sortie-bulle':
        f = min(1, u / .7)
        if n == 'racine':
            e = max(.05, f * (1 + .25 * s(math.pi * f)))     # grandit en dépassant un peu
            r[1] = 360 * (1 - f) ** 2; t[1] = .25 * s(math.pi * f)
    elif anim == 'calin':
        if n == 'racine': t[1] = .02 * abs(s(2 * w))
        if role == 'corps': r[2] = 8 * s(w)
        if role == 'tete': r[2] = 12 * s(w); r[0] = -6
        if role == 'bras': r[0] = -45
        if role == 'aile': r[2] = cote * (20 + 15 * s(2 * w))
        if role == 'queue': r[1] = 28 * s(2 * w)
    return r, t, e


# ---- les gestes d'attaque (demande de steve, 2026-12-22 : « les mouvements des attaques, plus diversifiés ») ----
# u va de 0 à 1 pendant l'attaque et le coup porte à u = .5 : le jeu (source/attaques3d.h) cale l'effet visuel et le déplacement vers
# la cible dessus. Ici : seulement ce que font les os ; le chemin jusqu'à la cible (course, bond, piqué) est dans gesteChemin (attaques3d.h).
def _pas(a, b, u):
    """0 avant a, 1 après b, en douceur"""
    f = max(0, min(1, (u - a) / (b - a))); return f * f * (3 - 2 * f)
def _cloche(a, b, c, d, u): return _pas(a, b, u) * (1 - _pas(c, d, u))     # monte de a à b, tient, redescend de c à d
def _rouler(t, r, a, h=.36):
    """la racine tourne vers l'avant de a degrés autour d'un point à la hauteur h (pas autour des pieds)"""
    k = math.radians(a); r[0] = a; t[1] += h * (1 - math.cos(k)); t[2] -= h * math.sin(k)

def geste(anim, n, u):
    """pose() pour les gestes d'attaque (GESTES)"""
    s = math.sin; r = [0, 0, 0]; t = [0, 0, 0]; e = 1; w = 2 * math.pi * u
    role, cote = _role(n), _cote(n)
    avant = 1 if '.av.' in n else -1 if '.ar.' in n else 0
    pied = role in ('jambe', 'patte', 'pied'); quatre = avant != 0; bras = role in ('bras', 'aile', 'nageoire'); main = bras or avant == 1
    droite = cote < 0
    arme, coup = _cloche(.04, .3, .36, .47, u), _cloche(.4, .5, .6, .85, u)      # il prend son élan, puis il frappe
    court = _cloche(.1, .2, .42, .5, u)                                           # la course vers la cible
    if anim == 'attaque-morsure':        # la gueule en avant, puis il secoue la tête
        if n == 'racine': t[2] = -.08 * arme + .14 * coup
        if role == 'corps': r[0] = -12 * arme + 20 * coup
        if role == 'tete': r[0] = -34 * arme + 30 * coup; r[2] = 22 * s(9 * w) * _cloche(.48, .53, .62, .72, u)
        if pied: r[0] = 34 * s(5 * w) * cote * (avant or 1) * court
        if role in ('bras', 'aile'): r[0] = 40 * coup
        if role == 'queue': r[0] = -25 * coup; r[1] = 20 * s(3 * w)
    elif anim == 'attaque-griffe':       # un grand coup de patte en travers
        if n == 'racine': t[2] = .08 * coup
        if role == 'corps': r[0] = (-14 if arme > coup else 10) * max(arme, coup); r[1] = 34 * arme - 42 * coup
        if role == 'tete': r[1] = -24 * arme + 26 * coup
        if main and droite: r[0] = -140 * arme - 45 * coup; r[2] = -30 * arme; r[1] = 40 * coup
        elif bras: r[0] = 25 * coup; r[2] = cote * 25 * arme
        elif pied: r[0] = 32 * s(5 * w) * cote * (avant or 1) * court
        if role == 'queue': r[1] = -35 * arme + 45 * coup
    elif anim == 'attaque-rafale':       # une pluie de petits coups, un membre après l'autre
        f = _cloche(.34, .42, .74, .86, u); b = s(10 * w)
        if n == 'racine': t[1] = .03 * abs(b) * f
        if role == 'corps': r[0] = 14 * f; r[1] = 16 * b * f
        if role == 'tete': r[0] = 10 * f
        if main: r[0] = (-62 - 48 * b * cote) * f
        elif pied: r[0] = 32 * s(5 * w) * cote * (avant or 1) * court
    elif anim == 'attaque-poing':        # un seul coup de poing, avec tout son poids
        if n == 'racine': t[2] = -.06 * arme + .12 * coup
        if role == 'corps': r[0] = -8 * arme + 16 * coup; r[1] = -38 * arme + 44 * coup
        if role == 'tete': r[1] = 30 * arme - 34 * coup
        if main and droite: r[0] = 75 * arme - 98 * coup
        elif main: r[0] = -55 * arme + 30 * coup
        elif pied: r[0] = 32 * s(5 * w) * cote * (avant or 1) * court - cote * 18 * coup
    elif anim == 'attaque-charge':       # tête baissée, de plus en plus vite ; il rebondit sur l'adversaire
        f = _cloche(.08, .2, .46, .54, u); choc = _cloche(.5, .56, .64, .85, u)
        if n == 'racine': t[1] = .05 * abs(s(7 * w)) * f + .12 * s(math.pi * min(1, max(0, (u - .52) / .25))); t[2] = -.1 * _cloche(.02, .1, .14, .22, u)
        if role == 'corps': r[0] = 24 * f - 20 * choc
        if role == 'tete': r[0] = 24 * f - 24 * choc
        if pied: r[0] = 48 * s(7 * w) * cote * (avant or 1) * f - 20 * choc
        if role == 'bras': r[0] = 50 * f - 40 * choc
        if role == 'aile': r[1] = cote * 45 * f
        if role == 'queue': r[0] = 18 * f; r[1] = 20 * s(5 * w) * f
    elif anim == 'attaque-bond':         # il se ramasse, saute très haut et retombe de tout son poids
        vol, bas = _cloche(.18, .28, .4, .5, u), max(_cloche(.02, .12, .14, .2, u), _cloche(.48, .52, .56, .68, u))
        if n == 'racine': e = [1 + .14 * bas, 1 - .24 * bas, 1 + .14 * bas]
        if role == 'corps': r[0] = -20 * _cloche(.16, .26, .3, .38, u) + 26 * _cloche(.34, .44, .5, .6, u)
        if role == 'tete': r[0] = -14 * vol
        if bras: r[2] = cote * 95 * vol
        if pied: r[0] = (55 if avant < 0 else -45) * vol
        if role == 'queue': r[0] = 35 * vol
    elif anim == 'attaque-roulade':      # en boule
        f = _cloche(.08, .16, .56, .66, u)
        if n == 'racine': _rouler(t, r, 1080 * (.35 * _pas(.1, .4, u) + .65 * max(0, min(1, (u - .1) / .5))))
        if role == 'corps': r[0] = 12 * f
        if role == 'tete': r[0] = 45 * f
        if pied: r[0] = (50 if avant < 0 else -65) * f
        if bras: r[0] = -70 * f
        if role == 'queue': r[0] = 55 * f
    elif anim == 'attaque-queue':        # un tour sur lui-même : la queue fouette au passage
        f = _cloche(.2, .34, .56, .72, u)
        if n == 'racine': r[1] = -28 * arme * (1 - _pas(.3, .4, u)) + 360 * _pas(.26, .74, u); t[1] = .1 * f
        if role == 'corps': r[0] = 14 * f; r[2] = 8 * f
        if role == 'queue': r[1] = 45 * arme - 48 * f; r[0] = 18 * f
        if bras: r[2] = cote * 40 * f
        if pied and droite: r[0] = 25 * f
    elif anim == 'attaque-pique':        # il monte en battant des ailes, puis fond sur sa cible
        monte, pique = _cloche(.02, .1, .28, .36, u), _cloche(.32, .4, .49, .58, u)
        if role == 'corps': r[0] = -26 * monte + 62 * pique
        if role == 'tete': r[0] = 12 * monte - 38 * pique
        if role in ('aile', 'nageoire'): r[2] = cote * (55 * s(7 * w) * (monte + _cloche(.6, .68, .84, .96, u)) + 12 * pique); r[1] = cote * 62 * pique
        if role == 'bras': r[0] = -110 * pique + 20 * monte
        if pied: r[0] = 45 * (monte + pique)
        if role == 'queue': r[0] = 14 * monte - 22 * pique
    elif anim == 'attaque-souffle':      # il gonfle ses poumons, puis souffle longtemps
        gonfle, souffle = _cloche(.03, .24, .28, .36, u), _cloche(.3, .37, .72, .88, u)
        if n == 'racine': t[2] = -.07 * gonfle - .05 * souffle
        if role == 'corps': r[0] = -20 * gonfle + 14 * souffle + 1.6 * s(22 * w) * souffle
        if role == 'tete': r[0] = -34 * gonfle + 16 * souffle; r[1] = 7 * s(3 * w) * souffle
        if bras: r[0] = 42 * souffle - 25 * gonfle; r[2] = cote * (22 * gonfle + 12 * souffle)
        if pied and not quatre: r[0] = cote * 16 * souffle
        if role == 'queue': r[0] = -20 * souffle + 14 * gonfle
    elif anim == 'attaque-lancer':       # il arme et lance, d'un seul geste
        a, l = _cloche(.03, .22, .26, .34, u), _cloche(.27, .36, .5, .8, u)
        if n == 'racine': t[2] = -.06 * a + .09 * l
        if role == 'corps': r[0] = -14 * a + 20 * l; r[1] = 30 * a - 30 * l
        if role == 'tete': r[0] = (-26 * a + 20 * l) if quatre or role == 'tete' else 0; r[1] = -20 * a + 22 * l
        if main and droite: r[0] = -165 * a - 55 * l
        elif bras: r[0] = -40 * a + 25 * l
        if role == 'queue': r[1] = -25 * a + 30 * l
    elif anim == 'attaque-sol':          # il se dresse et frappe le sol
        haut, bas = _cloche(.05, .28, .34, .44, u), _cloche(.4, .46, .62, .84, u)
        if n == 'racine': t[1] = .2 * haut; e = [1 + .1 * bas, 1 - .15 * bas, 1 + .1 * bas]
        if role == 'corps': r[0] = -30 * haut + (8 if quatre else 28) * bas
        if role == 'tete': r[0] = -18 * haut + 16 * bas
        if main: r[0] = -165 * haut * (.5 if avant else 1) - 40 * bas * (0 if avant else 1)
        elif pied: r[0] = 14 * haut
        if role == 'queue': r[0] = 22 * haut - 12 * bas
    elif anim == 'attaque-toupie':       # il tourne sur lui-même, les bras ouverts
        f = _cloche(.12, .26, .66, .84, u)
        if n == 'racine': r[1] = 1080 * _pas(.08, .84, u); t[1] = .14 * f
        if role == 'corps': r[0] = 6 * f
        if bras: r[2] = cote * 82 * f
        if role == 'tete': r[0] = -10 * f
        if role == 'queue': r[0] = 20 * f; r[1] = 24 * f
        if pied and not quatre: r[0] = cote * 20 * f
    elif anim == 'attaque-canalise':     # les grandes attaques : il s'élève, rassemble sa force, et la lâche
        monte, lache = _cloche(.02, .2, .34, .42, u), _cloche(.36, .44, .74, .92, u); trem = s(24 * w)
        if n == 'racine': t[1] = .26 * _cloche(.02, .3, .7, .94, u) + .008 * trem * monte; t[2] = -.1 * lache
        if role == 'corps': r[0] = -16 * monte + 20 * lache + 1.5 * trem * (monte + lache)
        if role == 'tete': r[0] = -26 * monte + 12 * lache
        if bras: r[2] = cote * 118 * monte; r[0] = -92 * lache
        if avant == 1: r[0] = -60 * monte - 72 * lache
        elif pied: r[0] = 22 * (monte + lache)
        if role == 'queue': r[0] = -28 * monte + 20 * lache
    elif anim == 'statut-gonfle':        # il se ramasse, puis se gonfle de force
        bas, haut = _cloche(.03, .2, .26, .38, u), _cloche(.3, .44, .74, .95, u)
        if n == 'racine': k = 1 - .1 * bas + .13 * haut + .012 * s(16 * w) * haut; e = [k + .06 * bas, k - .06 * bas, k + .06 * bas]
        if role == 'corps': r[0] = 16 * bas - 14 * haut
        if role == 'tete': r[0] = 18 * bas - 24 * haut
        if bras: r[2] = cote * 62 * haut; r[0] = -34 * bas - 22 * haut
        if pied and not quatre: r[2] = cote * 10 * haut
        if role == 'queue': r[0] = -26 * haut; r[1] = 24 * s(4 * w) * haut
    elif anim == 'statut-charme':        # il se dandine, tout mignon
        f = _cloche(.03, .16, .82, .97, u)
        if n == 'racine': t[1] = .05 * abs(s(3 * w)) * f; r[1] = 14 * s(1.5 * w) * f
        if role == 'corps': r[2] = 11 * s(3 * w) * f
        if role == 'tete': r[2] = -20 * s(1.5 * w + .6) * f; r[0] = -8 * f
        if role == 'bras' or avant == 1 and droite: r[0] = -58 * f
        if role in ('aile', 'nageoire'): r[2] = cote * (26 + 16 * s(6 * w)) * f
        if role == 'queue': r[1] = 40 * s(5 * w) * f
    elif anim == 'statut-danse':         # un pas à gauche, un pas à droite
        f = _cloche(.03, .14, .84, .97, u); b = s(2 * w)
        if n == 'racine': t[0] = .15 * b * f; t[1] = .11 * abs(s(4 * w)) * f; r[1] = 34 * b * f
        if role == 'corps': r[2] = -12 * b * f
        if role == 'tete': r[2] = 16 * b * f
        if bras: r[2] = cote * (58 + 48 * b * cote) * f
        if pied: r[0] = 28 * s(4 * w) * cote * f
        if role == 'queue': r[1] = -44 * b * f
    elif anim == 'statut-calme':         # il ferme les yeux et se recueille
        bas, haut = _cloche(.04, .26, .5, .66, u), _cloche(.56, .7, .82, .97, u)
        if n == 'racine': t[1] = -.02 * bas + .08 * haut
        if role == 'corps': r[0] = 12 * bas - 8 * haut
        if role == 'tete': r[0] = 26 * bas - 22 * haut
        if role == 'bras': r[0] = -72 * bas - 30 * haut; r[2] = cote * 60 * haut
        if role in ('aile', 'nageoire'): r[1] = -cote * 40 * bas; r[2] = cote * 58 * haut
        if role == 'queue': r[1] = 12 * s(w)
    elif anim == 'statut-menace':        # penché en avant, il fixe l'adversaire et agite la tête
        f = _cloche(.05, .24, .74, .94, u)
        if n == 'racine': t[2] = .12 * f
        if role == 'corps': r[0] = 22 * f; r[2] = 5 * s(5 * w) * f
        if role == 'tete': r[0] = -12 * f; r[1] = 16 * s(5 * w) * f
        if bras: r[0] = -46 * f; r[2] = cote * (40 + 14 * s(6 * w)) * f
        if role == 'queue': r[0] = -34 * f
        if avant == 1: r[0] = -16 * f
    elif anim == 'coup-fort':            # projeté en arrière par une grosse attaque
        f = _cloche(0, .16, .34, .95, u); saut = s(math.pi * min(1, u / .5))
        if n == 'racine': t[1] = .3 * saut; t[2] = -.34 * f; r[0] = -34 * _cloche(0, .14, .3, .6, u); r[2] = 10 * s(5 * w) * (1 - u)
        if role == 'corps': r[0] = -18 * f
        if role == 'tete': r[0] = 26 * f; r[2] = 14 * s(4 * w) * (1 - u)
        if bras: r[0] = -70 * f; r[2] = cote * 40 * f
        if pied: r[0] = -48 * f
        if role == 'queue': r[0] = -34 * f
    return r, t, e

GESTES = [('attaque-morsure', 1.0), ('attaque-griffe', 1.0), ('attaque-rafale', 1.1), ('attaque-poing', 1.0), ('attaque-charge', 1.0),
          ('attaque-bond', 1.1), ('attaque-roulade', 1.1), ('attaque-queue', 1.0), ('attaque-pique', 1.2), ('attaque-souffle', 1.1),
          ('attaque-lancer', 1.0), ('attaque-sol', 1.1), ('attaque-toupie', 1.1), ('attaque-canalise', 1.4),
          ('statut-gonfle', 1.1), ('statut-charme', 1.1), ('statut-danse', 1.2), ('statut-calme', 1.2), ('statut-menace', 1.0), ('coup-fort', .8)]
NOMS_GESTES = {n for n, _ in GESTES}

# ---- les familles ajoutées : elles partent des poses communes, puis chacune a sa façon de bouger ----
FLOTTE = {'poisson': .05, 'fantome': .07, 'tentacules': .06}              # (elles ne touchent pas le sol : hauteur du flottement, en mètres)
def _molle(k):
    """l'échelle d'un corps mou écrasé (k > 0) ou étiré (k < 0) : il garde à peu près son volume"""
    return [1 + k * .55, 1 - k, 1 + k * .55]

def poseFamille(famille, anim, n, u):
    """pose() pour une famille ; l'échelle peut être un nombre ou [x, y, z]"""
    g = anim in NOMS_GESTES
    r, t, e = geste(anim, n, u) if g else pose(anim, n, u)
    if famille in ('bipede', 'quadrupede', 'oiseau'): return r, t, e
    w = 2 * math.pi * u; s = math.sin; role, cote = _role(n), _cote(n); vite = anim == 'course'
    calme = anim in ('attente', 'calin'); avance = anim in ('marche', 'course'); f1 = s(math.pi * u)
    if famille in FLOTTE and anim != 'ko':
        if n == 'racine': t[1] += FLOTTE[famille] * (1 + .45 * s(w)) * (1 if calme or avance else 1 - f1)
        if role in ('patte', 'jambe', 'pied') and avance: r[0] = 20 + 10 * s(w + cote)
    if famille in ('dragon', 'griffon') and role == 'aile' and calme: r[2] = cote * 12 * s(w)
    if famille == 'slime':
        if n == 'racine' and avance: t[1] = (.22 if vite else .13) * max(0, s(w))
        if role == 'pied': r = [0, 0, 0]
        if n == 'corps':
            if not avance: r = [x * .5 for x in r]
            if calme: e = _molle(.05 * s(2 * w))
            elif avance: r = [6 if vite else 0, 0, 0]; e = _molle((.2 if vite else .14) * -s(w))
            elif anim == 'saut-de-joie': e = _molle(-.2 * f1 if .15 < u < .85 else .2 * f1 / .45)
            elif anim == 'attaque-physique': e = _molle(.25 * s(math.pi * u / .3) if u < .3 else -.25 * s(math.pi * (u - .3) / .7))
            elif anim == 'attaque-distance': e = _molle(.22 * s(2.5 * math.pi * u) * (1 - u))
            elif anim == 'coup-recu': e = _molle(.3 * s(3 * math.pi * u) * (1 - u))
            elif anim == 'entree-combat': e = _molle(.25 * s(3 * w) * (1 - u))
            elif g and anim != 'attaque-roulade': e = _molle(.2 * s(4 * w) * (1 - u))      # ses gestes le font trembler comme de la gelée
        if role in ('tete', 'queue') and avance: r[0] = -14 * s(w)          # la houppe suit avec un temps de retard
        if anim == 'ko':                                                    # il fond en flaque
            k = min(1, u / .6); k = k * k * (3 - 2 * k)
            r = [0, 0, 0]; t = [0, 0, 0]; e = [1 + .45 * k, 1 - .86 * k, 1 + .45 * k] if n == 'racine' else 1
    elif famille == 'poisson':
        a = 34 if vite else 24 if avance else 14; v = 2 if avance else 1
        if anim not in ('ko', 'sortie-bulle'):
            if role == 'queue': r[1] = a * s(v * w)
            if role == 'queue2': r[1] = a * 1.2 * s(v * w - 1.1)
            if role == 'corps' and avance: r[1] = -7 * s(v * w); r[2] = 0
            if role == 'tete': r[1] = -4 * s(v * w) if avance else 0
        if role == 'nageoire':
            if calme or avance: r = [0, -cote * 12 * s(w), cote * (18 if avance else 12) * s(2 * w)]
            elif anim in ('saut-de-joie', 'attaque-statut', 'entree-combat', 'coup-recu'): r[2] = cote * 45 * abs(s(2 * w)) * (1 - u * .5)
            elif anim.startswith('attaque'): r[1] = cote * 45 * f1
    elif famille == 'serpent':
        rang = {'anneau.1': 1, 'anneau.2': 2, 'anneau.3': 3, 'queue': 4}.get(n)
        if rang and anim not in ('ko', 'sortie-bulle'):
            a = 17 if vite else 13 if avance else 7; v = 1 if calme or avance else 2
            r = [0, a * s(v * w - rang * .9), 0]
            if anim == 'saut-de-joie': r[0] = -10 * f1
            if anim == 'attaque-roulade': r = [0, 0, 0]
            if anim == 'attaque-queue': r[1] -= 16 * _cloche(.3, .42, .52, .66, u)                    # tout le corps fouette
            if anim in ('attaque-souffle', 'attaque-canalise', 'statut-menace', 'statut-gonfle'): r[0] = -7 * _cloche(.05, .25, .7, .92, u)   # il se dresse
        elif rang: r = [0, 0, 0]
        if n == 'corps' and avance: r = [0, -8 * s(w), 0]
        if n == 'racine' and avance: t[1] = .02 * abs(s(w))
        if role == 'tete' and avance: r[1] = 6 * s(w)
        if role == 'bras' and avance: r = [0, 0, cote * 14 * s(2 * w)]
    elif famille == 'insecte':
        if role == 'patte':
            i = int(n.split('.')[1]); phase = w + (math.pi if (i + (cote > 0)) % 2 else 0)      # une patte sur deux
            if avance: a = 24 if vite else 16; r = [0, a * s(phase), cote * a * .7 * max(0, math.cos(phase))]
            elif anim == 'attente': r = [0, 0, cote * 2 * s(w + i)]
            elif anim == 'ko': r = [0, 0, -cote * 35 * min(1, u / .6)]                           # les pattes se replient
            elif anim in ('saut-de-joie', 'coup-recu', 'coup-fort'): r = [0, 0, cote * 25 * f1]
            elif anim == 'attaque-roulade': r = [0, 0, -cote * 40 * _cloche(.08, .16, .56, .66, u)]    # les pattes rentrées
            elif g and i == 1 and anim in ('attaque-griffe', 'attaque-rafale', 'attaque-sol', 'attaque-canalise', 'statut-menace'):
                r = [-(45 + 20 * s(8 * w)) * _cloche(.05, .25, .6, .85, u), 0, cote * 12 * f1]         # celles de devant se lèvent
            elif g and anim.startswith('attaque'): phase = 5 * w + (math.pi if (i + (cote > 0)) % 2 else 0); r = [0, 22 * s(phase) * _cloche(.08, .18, .44, .52, u), 0]
            elif g: r = [0, 0, cote * 9 * abs(s(3 * w)) * f1]
            else: r = [0, 0, 0]
        if role == 'corps' and avance: r = [0, 0, 2 * s(w)]
        if n == 'racine' and avance: t[1] = .02 * abs(s(2 * w))
        if role == 'aile': r = [0, 0, cote * (30 if avance else 9) * s((4 if avance else 2) * w)] if calme or avance else r
        if role == 'antenne': r = [6 * s(w + cote), 0, cote * 5 * s(2 * w)] if anim != 'ko' else [25 * min(1, u / .6), 0, 0]
        if role == 'bras' and avance: r = [-10 * s(w) * cote, 0, 0]
    elif famille == 'tentacules':
        if role == 'tentacule':
            i = int(n.split('.')[1]); a = 2 * math.pi * (i - .5) / 8                             # placés en rond, le 1er devant à gauche
            o = 0 if anim in ('ko', 'sortie-bulle') else (22 if avance else 10) * s((2 if vite else 1) * w - i * .8)
            if anim == 'saut-de-joie' or anim.startswith('attaque'): o -= 40 * f1
            r = [-o * math.cos(a), 0, o * math.sin(a)]                                           # il s'ouvre vers l'extérieur
        if n == 'corps' and (calme or avance): e = _molle((.07 if avance else .035) * s(w)); r = [8 if avance else 0, 0, 0]
    elif famille == 'fantome':
        if n == 'corps' and avance: r = [14 if vite else 8, 0, 4 * s(w)]                         # penché vers l'avant
        if role == 'queue' and anim != 'ko': r = [(24 if avance else 0) + 8 * s(w), 0, 10 * s(w - 1)]
        if role == 'tete' and (calme or avance): r = [-8 if avance else 0, 0, 9 * s(w - .7)]     # la mèche de fumée
        if role == 'bras' and (calme or avance): r = [0, 0, cote * 14 * s(w - .5)]
        if role == 'satellite': r = [0, 360 * u, 0] if anim in ('attente', 'marche', 'course', 'calin', 'attaque-statut', 'attaque-distance') else [0, 0, 0]
    elif famille == 'roulant':
        if role == 'roue':
            tours = {'marche': 1, 'course': 1, 'attaque-physique': 2, 'entree-combat': 2, 'attaque-charge': 4, 'attaque-poing': 2, 'attaque-griffe': 2, 'attaque-rafale': 2,
                     'attaque-morsure': 2, 'attaque-toupie': 3}.get(anim, 0)
            r = [360 * tours * u, 0, 0]
        if n == 'corps' and avance: r = [5 if vite else 2, 0, 1.5 * s(2 * w)]
        if n == 'racine' and avance: t[1] = .012 * abs(s(3 * w))
        if role == 'bras' and avance: r = [-12, 0, cote * 6 * s(w)]
    return r, t, e

ANIMATIONS = [  # nom, durée (s), boucle
    ('attente', 2.0, True), ('marche', .8, True), ('course', .5, True), ('saut-de-joie', 1.0, False),
    ('attaque-physique', .9, False), ('attaque-distance', .9, False), ('attaque-statut', 1.0, False),
    ('coup-recu', .6, False), ('ko', 1.2, False), ('entree-combat', 1.0, False), ('sortie-bulle', .8, False),
    ('calin', 1.5, True)] + [(n, d, False) for n, d in GESTES]
CLES = 16
CLES_GESTES = {'attaque-roulade': 40, 'attaque-toupie': 32, 'attaque-rafale': 32, 'attaque-charge': 32, 'attaque-pique': 32}   # les gestes très rapides ; les autres : 24

def quat(rdeg):
    """la rotation Rz * Ry * Rx (comme transfo) en quaternion x, y, z, w"""
    def q(axe, a):
        h = math.radians(a) / 2; v = [0, 0, 0]; v[axe] = math.sin(h); return v + [math.cos(h)]
    def mul(a, b):
        ax, ay, az, aw = a; bx, by, bz, bw = b
        return [aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
                aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz]
    return mul(q(2, rdeg[2]), mul(q(1, rdeg[1]), q(0, rdeg[0])))


# ---- écrire le .glb ----
class Ecrivain:
    def __init__(self): self.binaire = bytearray(); self.vues = []; self.accesseurs = []; self.extra = {}
    def vue(self, donnees, cible=None):
        while len(self.binaire) % 4: self.binaire.append(0)
        v = {'buffer': 0, 'byteOffset': len(self.binaire), 'byteLength': len(donnees)}
        if cible: v['target'] = cible
        self.vues.append(v); self.binaire.extend(donnees)
        return len(self.vues) - 1
    def acces(self, valeurs, type_, fmt='f', comp=5126, cible=34962, minmax=False):
        n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[type_]
        plat = [x for v in valeurs for x in (v if n > 1 else [v])]
        a = {'bufferView': self.vue(struct.pack('<%d%s' % (len(plat), fmt), *plat), cible), 'componentType': comp,
             'count': len(valeurs), 'type': type_}
        if minmax:
            a['min'] = [min(v[i] for v in valeurs) for i in range(n)] if n > 1 else [min(valeurs)]
            a['max'] = [max(v[i] for v in valeurs) for i in range(n)] if n > 1 else [max(valeurs)]
        self.accesseurs.append(a)
        return len(self.accesseurs) - 1
    def fichier(self, doc):
        while len(self.binaire) % 4: self.binaire.append(0)
        doc.update({'accessors': self.accesseurs, 'bufferViews': self.vues, 'buffers': [{'byteLength': len(self.binaire)}]})
        doc.update(self.extra)
        js = json.dumps(doc, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
        js += b' ' * ((4 - len(js) % 4) % 4)
        total = 12 + 8 + len(js) + 8 + len(self.binaire)
        return (struct.pack('<III', 0x46546C67, 2, total) + struct.pack('<II', len(js), 0x4E4F534A) + js
                + struct.pack('<II', len(self.binaire), 0x004E4942) + bytes(self.binaire))

def noeudsOs(sq, premier):
    """les nœuds des os (à partir de l'indice premier) : translation = pivot - pivot du parent"""
    noms, piv = sq['noms'], sq['pivots']; noeuds = []
    for i, n in enumerate(noms):
        p = parent(n, noms); pp = piv[noms.index(p)] if p else (0, 0, 0)
        nd = {'name': n, 'translation': [piv[i][k] - pp[k] for k in range(3)]}
        enfants = [premier + j for j, m in enumerate(noms) if parent(m, noms) == n]
        if enfants: nd['children'] = enfants
        noeuds.append(nd)
    return noeuds

def glb(nom, lods, extras, sq=None):
    """lods : les Faces de chaque niveau de détail ; les niveaux 1 et 2 sont reliés au premier par MSFT_lod"""
    E = Ecrivain(); materiaux = []; meshes = []
    for faces in lods:
        meshes.append({'name': nom + ('.lod%d' % len(meshes) if meshes else ''), 'primitives': primitives(E, faces, sq, materiaux)})
    doc = {'asset': {'version': '2.0', 'generator': 'Animone 3D tools/gen_animone3d.py', 'extras': extras},
           'scene': 0, 'scenes': [{'name': nom, 'nodes': [0]}], 'nodes': [{'name': nom, 'mesh': 0}],
           'meshes': meshes, 'materials': materiaux}
    if sq:
        doc['nodes'][0]['skin'] = 0
        doc['nodes'] += noeudsOs(sq, 1); doc['scenes'][0]['nodes'].append(1)
        inv = [[1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -p[0], -p[1], -p[2], 1] for p in sq['pivots']]
        doc['skins'] = [{'name': sq['famille'], 'joints': list(range(1, 1 + len(sq['noms']))), 'skeleton': 1,
                         'inverseBindMatrices': E.acces(inv, 'MAT4', cible=None)}]
    if len(meshes) > 1:
        ids = []
        for k in range(1, len(meshes)):
            nd = {'name': '%s.lod%d' % (nom, k), 'mesh': k}
            if sq: nd['skin'] = 0
            doc['nodes'].append(nd); ids.append(len(doc['nodes']) - 1)
        doc['nodes'][0]['extensions'] = {'MSFT_lod': {'ids': ids}}
        doc['extensionsUsed'] = ['MSFT_lod']
    return E.fichier(doc)

def primitives(E, faces, sq, materiaux):
    """des sommets partagés (indices), sans normales : le jeu calcule la normale de chaque face (rendu à facettes) ;
    couleurs en octets : le fichier est environ 6 fois plus petit qu'avec un sommet par coin de triangle"""
    prims = []
    for (lum, couleurLum, tex), tris in sorted(faces.groupes.items(), key=lambda kv: (kv[0][0], kv[0][1] or '', kv[0][2])):
        pos, col, jts, ind, uvs, vus = [], [], [], [], [], {}
        for a, b, c, h, o, uv in tris:
            for i, p in enumerate((a, b, c)):
                t = (round(uv[2 * i], 4), round(uv[2 * i + 1], 4)) if tex and uv else None
                k = (round(p[0], 4), round(p[1], 4), round(p[2], 4), h, o, t)
                if k not in vus:
                    vus[k] = len(pos); pos.append(p); lc = lineaire(h)
                    col.append(tuple(min(255, round(x * 255)) for x in lc) + (255,)); jts.append((o, 0, 0, 0))
                    if tex: uvs.append(t or (0, 0))
                ind.append(vus[k])
        attr = {'POSITION': E.acces(pos, 'VEC3', minmax=True), 'COLOR_0': E.acces(col, 'VEC4', 'B', 5121)}
        E.accesseurs[-1]['normalized'] = True
        if tex: attr['TEXCOORD_0'] = E.acces(uvs, 'VEC2')
        if sq:   # chaque sommet suit un seul os (les formes sont rigides)
            attr['JOINTS_0'] = E.acces(jts, 'VEC4', 'B', 5121)
            attr['WEIGHTS_0'] = E.acces([(255, 0, 0, 0)] * len(jts), 'VEC4', 'B', 5121)
            E.accesseurs[-1]['normalized'] = True
        grand = len(pos) > 65535
        indices = E.acces(ind, 'SCALAR', 'I' if grand else 'H', 5125 if grand else 5123, cible=34963)
        mat = {'name': 'corps', 'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0, 'roughnessFactor': .8}}
        if tex:   # la texture reste à côté : contenu/textures/<nom>.png (le jeu la cherche par rapport au .glb)
            if 'images' not in E.extra: E.extra.update(images=[], textures=[], samplers=[{'magFilter': 9728, 'minFilter': 9728}])
            uri = '../' + tex[6:] if tex.startswith('peint:') else '../textures/%s.png' % tex   # l'image peinte : contenu/peintures/
            if not any(im['uri'] == uri for im in E.extra['images']):
                E.extra['images'].append({'uri': uri}); E.extra['textures'].append({'source': len(E.extra['images']) - 1, 'sampler': 0})
            ti = [im['uri'] for im in E.extra['images']].index(uri)
            mat = {'name': 'texture-' + tex, 'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0, 'roughnessFactor': .8,
                                                                     'baseColorTexture': {'index': ti}}}
        if lum: mat = dict(mat, name='lumineux', emissiveFactor=list(lineaire(couleurLum)))
        if mat not in materiaux: materiaux.append(mat)
        prims.append({'attributes': attr, 'indices': indices, 'material': materiaux.index(mat), 'mode': 4})
    return prims

def glbSquelette(famille):
    """squelettes3d/<famille>.glb : les os de la famille et ses animations (les 12 du cahier des charges, puis GESTES)"""
    noms = FAMILLES[famille]
    sq = {'famille': famille, 'noms': noms, 'pivots': [(0, 0, 0), (0, .35, 0), (0, .7, 0)] + [(0, .3, 0)] * (len(noms) - 3)}
    E = Ecrivain(); anims = []
    for nomA, duree, boucle in ANIMATIONS:
        N = CLES_GESTES.get(nomA, 24) if nomA in NOMS_GESTES else CLES
        temps = [duree * k / N for k in range(N + 1)]
        ta = E.acces(temps, 'SCALAR', cible=None, minmax=True)
        canaux, samplers = [], []
        for i, n in enumerate(noms):
            poses = [poseFamille(famille, nomA, n, k / N) for k in range(N + 1)]
            if any(any(abs(x) > 1e-6 for x in r) for r, _, _ in poses) or n == 'racine':
                samplers.append({'input': ta, 'output': E.acces([quat(r) for r, _, _ in poses], 'VEC4', cible=None), 'interpolation': 'LINEAR'})
                canaux.append({'sampler': len(samplers) - 1, 'target': {'node': i, 'path': 'rotation'}})
            if n == 'racine':
                samplers.append({'input': ta, 'output': E.acces([tuple(t) for _, t, _ in poses], 'VEC3', cible=None), 'interpolation': 'LINEAR'})
                canaux.append({'sampler': len(samplers) - 1, 'target': {'node': i, 'path': 'translation'}})
            if n == 'racine' or any(e != 1 for _, _, e in poses):
                samplers.append({'input': ta, 'output': E.acces([tuple(e) if isinstance(e, list) else (e, e, e) for _, _, e in poses], 'VEC3', cible=None), 'interpolation': 'LINEAR'})
                canaux.append({'sampler': len(samplers) - 1, 'target': {'node': i, 'path': 'scale'}})
        anims.append({'name': nomA, 'channels': canaux, 'samplers': samplers, 'extras': {'boucle': boucle}})
    doc = {'asset': {'version': '2.0', 'generator': 'Animone 3D tools/gen_animone3d.py', 'extras': {'squelette': famille}},
           'scene': 0, 'scenes': [{'name': famille, 'nodes': [0]}], 'nodes': noeudsOs(sq, 0), 'animations': anims}
    return E.fichier(doc)


def generer(id_):
    j = json.load(open(os.path.join(CONTENU, 'animones', id_ + '.json'), encoding='utf-8'))
    famille = j.get('squelette')
    sq = squelette(famille, j.get('modele', [])) if famille in FAMILLES else None
    lods = [formes(j.get('modele', []), sq, k) for k in range(len(LODS))]
    tris = [sum(len(t) for t in f.groupes.values()) for f in lods]
    triangles = tris[0]
    extras = {'animone': id_, 'source': 'formes', 'triangles': tris}
    if sq: extras['squelette'] = famille
    donnees = glb(id_, lods, extras, sq)
    os.makedirs(os.path.join(CONTENU, 'animones3d'), exist_ok=True)
    open(os.path.join(CONTENU, 'animones3d', id_ + '.glb'), 'wb').write(donnees)
    return tris, len(donnees), famille


if __name__ == '__main__':
    ids = [] if sys.argv[1:] == ['squelettes'] else sys.argv[1:] or json.load(open(os.path.join(CONTENU, 'animones', 'liste.json'), encoding='utf-8'))
    for i in ids:
        t, n, fam = generer(i)
        print(f'{i:12s} {" / ".join(str(x) for x in t):18s} triangles (LOD 0/1/2)  {n // 1024:4d} Ko  squelette : {fam or "aucun"}')
    os.makedirs(os.path.join(CONTENU, 'squelettes3d'), exist_ok=True)
    for fam in FAMILLES:
        d = glbSquelette(fam)
        open(os.path.join(CONTENU, 'squelettes3d', fam + '.glb'), 'wb').write(d)
        print(f'squelette {fam:11s} {len(FAMILLES[fam])} os, {len(ANIMATIONS)} animations, {len(d) // 1024} Ko')


# ---- l'aller-retour avec Blender (page d'admin → Modèles 3D → Animones, demande de steve 2026-12-15) ----
# « Télécharger pour Blender » : le .glb du jeu, sans les niveaux de détail (Blender en ferait 3 objets), les textures DANS le
# fichier et les 12 animations de la famille (le squelette est déjà dedans) ; Blender l'ouvre avec son armature et ses actions.
# « Importer un .glb » : ce que Blender exporte (glTF Binary) devient contenu/animones3d/<id>.glb tel quel, à quelques retouches
# près (nom de la peau = la famille, pour les animations communes ; ordre des os vérifié comme source/modele.h).
def lireGlb(octets):
    if len(octets) < 20 or octets[:4] != b'glTF' or struct.unpack_from('<I', octets, 4)[0] != 2:
        raise ValueError('ce n\'est pas un fichier .glb (glTF 2.0 binaire)')
    lj = struct.unpack_from('<I', octets, 12)[0]
    doc = json.loads(octets[20:20 + lj].decode('utf-8')); b = 20 + lj; binaire = bytearray()
    if b + 8 <= len(octets) and struct.unpack_from('<I', octets, b + 4)[0] == 0x004E4942:
        binaire = bytearray(octets[b + 8:b + 8 + struct.unpack_from('<I', octets, b)[0]])
    return doc, binaire

def ecrireGlb(doc, binaire):
    while len(binaire) % 4: binaire.append(0)
    doc['buffers'] = [{'byteLength': len(binaire)}]
    js = json.dumps(doc, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
    js += b' ' * ((4 - len(js) % 4) % 4)
    return (struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(binaire)) + struct.pack('<II', len(js), 0x4E4F534A) + js
            + struct.pack('<II', len(binaire), 0x004E4942) + bytes(binaire))

def _vue(doc, binaire, donnees):
    while len(binaire) % 4: binaire.append(0)
    doc.setdefault('bufferViews', []).append({'buffer': 0, 'byteOffset': len(binaire), 'byteLength': len(donnees)})
    binaire.extend(donnees)
    return len(doc['bufferViews']) - 1

TAILLE_COMP = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
NB_COMP = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}

def _copierAcces(src, sbin, doc, binaire, i):
    """copie l'accesseur i d'un autre document (src, sbin) à la fin de doc ; renvoie son nouvel indice"""
    a = dict(src['accessors'][i]); v = src['bufferViews'][a['bufferView']]
    n = TAILLE_COMP[a['componentType']] * NB_COMP[a['type']]; pas = v.get('byteStride') or n
    o = v.get('byteOffset', 0) + a.get('byteOffset', 0)
    donnees = b''.join(bytes(sbin[o + k * pas:o + k * pas + n]) for k in range(a['count']))
    a['bufferView'] = _vue(doc, binaire, donnees); a.pop('byteOffset', None)
    doc.setdefault('accessors', []).append(a)
    return len(doc['accessors']) - 1

def pourBlender(id_):
    """le .glb d'un Animone à ouvrir dans Blender (octets)"""
    chemin = os.path.join(CONTENU, 'animones3d', id_ + '.glb')
    if not os.path.exists(chemin): generer(id_)
    doc, binaire = lireGlb(open(chemin, 'rb').read())
    # les niveaux de détail : on garde le premier
    lod = set()
    for n in doc.get('nodes', []):
        ext = n.get('extensions', {})
        if 'MSFT_lod' in ext: lod.update(ext.pop('MSFT_lod')['ids'])
        if not ext: n.pop('extensions', None)
    if lod:
        garde = [i for i in range(len(doc['nodes'])) if i not in lod]; neuf = {v: k for k, v in enumerate(garde)}
        doc['nodes'] = [doc['nodes'][i] for i in garde]
        for n in doc['nodes']:
            if 'children' in n: n['children'] = [neuf[c] for c in n['children'] if c in neuf]
        for s in doc.get('scenes', []): s['nodes'] = [neuf[c] for c in s.get('nodes', []) if c in neuf]
        for s in doc.get('skins', []):
            s['joints'] = [neuf[c] for c in s['joints']]
            if 'skeleton' in s: s['skeleton'] = neuf[s['skeleton']]
        for a in doc.get('animations', []):
            for c in a['channels']: c['target']['node'] = neuf.get(c['target'].get('node'), 0)
        utiles = sorted({n['mesh'] for n in doc['nodes'] if 'mesh' in n}); nm = {v: k for k, v in enumerate(utiles)}
        doc['meshes'] = [doc['meshes'][i] for i in utiles]
        for n in doc['nodes']:
            if 'mesh' in n: n['mesh'] = nm[n['mesh']]
    if 'extensionsUsed' in doc:
        doc['extensionsUsed'] = [e for e in doc['extensionsUsed'] if e != 'MSFT_lod']
        if not doc['extensionsUsed']: del doc['extensionsUsed']
    # les images à côté (../textures/<nom>.png, ../peintures/…) : dans le fichier
    for im in doc.get('images', []):
        if 'uri' in im and not im['uri'].startswith('data:'):
            p = os.path.normpath(os.path.join(CONTENU, 'animones3d', im['uri']))
            if p.startswith(os.path.normpath(CONTENU) + os.sep) and os.path.exists(p):
                im['bufferView'] = _vue(doc, binaire, open(p, 'rb').read()); im['mimeType'] = 'image/png'
                im.setdefault('name', os.path.splitext(os.path.basename(p))[0]); del im['uri']
    # les animations de la famille, reliées aux os par leur nom
    fam = (doc.get('skins') or [{}])[0].get('name', '')
    sqp = os.path.join(CONTENU, 'squelettes3d', fam + '.glb')
    if fam and os.path.exists(sqp):
        src, sbin = lireGlb(open(sqp, 'rb').read())
        noms = {n.get('name'): i for i, n in enumerate(doc['nodes'])}
        deja = {a.get('name') for a in doc.get('animations', [])}
        for a in src.get('animations', []):
            if a.get('name') in deja: continue
            smp, can, nouveaux = [], [], {}
            for c in a['channels']:
                cible = noms.get(src['nodes'][c['target']['node']].get('name'))
                if cible is None: continue
                if c['sampler'] not in nouveaux:
                    s = dict(a['samplers'][c['sampler']])
                    s['input'] = _copierAcces(src, sbin, doc, binaire, s['input']); s['output'] = _copierAcces(src, sbin, doc, binaire, s['output'])
                    smp.append(s); nouveaux[c['sampler']] = len(smp) - 1
                can.append({'sampler': nouveaux[c['sampler']], 'target': {'node': cible, 'path': c['target']['path']}})
            if can: doc.setdefault('animations', []).append({'name': a['name'], 'channels': can, 'samplers': smp, **({'extras': a['extras']} if 'extras' in a else {})})
    doc['asset'] = dict(doc.get('asset', {}), generator='Animone 3D (pour Blender)')
    return ecrireGlb(doc, binaire)

def depuisBlender(id_, octets, famille):
    """un .glb exporté de Blender → contenu/animones3d/<id>.glb ; renvoie (triangles, octets écrits, os, animations)"""
    doc, binaire = lireGlb(octets)
    if not doc.get('meshes'): raise ValueError('aucun maillage dans ce .glb')
    tris = 0
    for m in doc['meshes']:
        for p in m.get('primitives', []):
            if p.get('mode', 4) != 4: continue
            k = p['indices'] if 'indices' in p else p['attributes'].get('POSITION')
            tris += doc['accessors'][k]['count'] // 3
    if not tris: raise ValueError('aucun triangle dans ce .glb')
    if tris > 20000: raise ValueError('%d triangles : c\'est trop (20 000 au plus, 3 000 conseillés pour un Animone)' % tris)
    for im in doc.get('images', []):
        if 'uri' in im and not im['uri'].startswith('data:'):
            raise ValueError('image « %s » à côté du fichier : exporter en « glTF Binary (.glb) »' % im['uri'][:40])
    os_ = []
    if doc.get('skins'):
        sk = doc['skins'][0]; nodes = doc['nodes']
        if len(sk['joints']) > 32: raise ValueError('plus de 32 os')
        os_ = [nodes[j].get('name', '') for j in sk['joints']]
        # un os doit venir après son parent (source/modele.h)
        pos = {j: k for k, j in enumerate(sk['joints'])}
        for k, j in enumerate(sk['joints']):
            for e in nodes[j].get('children', []):
                if e in pos and pos[e] < k: raise ValueError('os dans le désordre : « %s » vient avant son parent' % nodes[e].get('name'))
        if famille in FAMILLES:
            sk['name'] = famille                      # les animations communes de la famille : par ce nom
    anims = [a.get('name', '') for a in doc.get('animations', [])]
    doc['asset'] = dict(doc.get('asset', {}), extras={'animone': id_, 'source': 'blender', 'triangles': [tris], **({'squelette': famille} if os_ else {})})
    donnees = ecrireGlb(doc, binaire)
    p = os.path.join(CONTENU, 'animones3d', id_ + '.glb')
    with open(p + '.tmp', 'wb') as f: f.write(donnees)
    os.replace(p + '.tmp', p)
    return tris, len(donnees), os_, anims
