"""Écrit les modèles 3D des Animones en glTF 2.0 binaire : contenu/animones3d/<id>.glb

    python3 tools/gen_animone3d.py            tous les Animones de contenu/animones/liste.json
    python3 tools/gen_animone3d.py braisou    un seul

Pour l'instant, le modèle vient des formes simples (« modele » dans contenu/animones/<id>.json, voir tools/modeles.py).
Le jeu lit le .glb ; un modèle fait dans Blender (export glTF binaire) peut le remplacer tel quel.

Ce que le jeu lit dans un .glb (source/modele.h) :
  - les maillages en triangles : POSITION, NORMAL (sinon calculée), COLOR_0 (sinon la couleur du matériau) ;
  - la couleur du matériau (baseColorFactor) ; un matériau avec emissiveFactor « brille dans le noir » (lumineux) ;
  - les nœuds de la scène avec leurs transformations (matrix ou translation / rotation / scale).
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
    def __init__(self): self.groupes = {}   # (lumineux, couleur) -> liste de triangles
    def tri(self, a, b, c, col, lum):
        self.groupes.setdefault((lum, col if lum else None), []).append((a, b, c, col))
    def quad(self, a, b, c, d, col, lum): self.tri(a, b, c, col, lum); self.tri(a, c, d, col, lum)

def sphere(f, m, col, lum, lon=12, lat=8):
    def sp(t, p): return point(m, (math.sin(t) * math.sin(p), math.cos(t), math.sin(t) * math.cos(p)))
    for j in range(lat):
        for i in range(lon):
            t0, t1 = math.pi * j / lat, math.pi * (j + 1) / lat
            p0, p1 = 2 * math.pi * i / lon, 2 * math.pi * (i + 1) / lon
            a, b, d, e = sp(t0, p0), sp(t1, p0), sp(t1, p1), sp(t0, p1)
            if j > 0: f.tri(a, b, e, col, lum)
            if j < lat - 1: f.tri(b, d, e, col, lum)

def tronc(f, m, rb, rt, col, lum, seg=10):
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        b0 = point(m, (math.sin(a0) * rb, -.5, math.cos(a0) * rb)); b1 = point(m, (math.sin(a1) * rb, -.5, math.cos(a1) * rb))
        h0 = point(m, (math.sin(a0) * rt, .5, math.cos(a0) * rt)); h1 = point(m, (math.sin(a1) * rt, .5, math.cos(a1) * rt))
        cb, ch = point(m, (0, -.5, 0)), point(m, (0, .5, 0))
        if rt > 0: f.quad(b0, b1, h1, h0, col, lum)
        else: f.tri(b0, b1, ch, col, lum)
        f.tri(cb, b1, b0, col, lum)
        if rt > 0: f.tri(ch, h0, h1, col, lum)

def boite(f, m, col, lum):
    p = [point(m, (1 if i & 1 else -1, 1 if i & 2 else -1, 1 if i & 4 else -1)) for i in range(8)]
    f.quad(p[4], p[5], p[7], p[6], col, lum); f.quad(p[1], p[0], p[2], p[3], col, lum)
    f.quad(p[5], p[1], p[3], p[7], col, lum); f.quad(p[0], p[4], p[6], p[2], col, lum)
    f.quad(p[6], p[7], p[3], p[2], col, lum); f.quad(p[0], p[1], p[5], p[4], col, lum)

def formes(modele):
    f = Faces()
    for s in modele:
        forme = s.get('forme', 'sphere')
        pos, taille, rot = s.get('pos', [0, 0, 0]), s.get('taille', [.1, .1, .1]), s.get('rot', [0, 0, 0])
        col, lum = s.get('couleur', '#888888'), bool(s.get('lumineux'))
        for k in range(2 if s.get('miroir') else 1):
            p, r = list(pos), list(rot)
            if k: p[0], r[1], r[2] = -p[0], -r[1], -r[2]
            m = transfo(p, r, taille)
            if forme == 'cone': tronc(f, m, 1, 0, col, lum)
            elif forme == 'cylindre': tronc(f, m, 1, 1, col, lum)
            elif forme == 'boite': boite(f, m, col, lum)
            else: sphere(f, m, col, lum)
    return f


# ---- écrire le .glb ----
def glb(nom, faces, extras):
    binaire = bytearray(); vues = []; accesseurs = []; primitives = []; materiaux = []
    def ajouter(donnees, cible):
        while len(binaire) % 4: binaire.append(0)
        vues.append({'buffer': 0, 'byteOffset': len(binaire), 'byteLength': len(donnees), 'target': cible})
        binaire.extend(donnees)
        return len(vues) - 1
    for (lum, couleurLum), tris in sorted(faces.groupes.items(), key=lambda kv: (kv[0][0], kv[0][1] or '')):
        pos, nrm, col = [], [], []
        for a, b, c, h in tris:
            n = norm(cross(sub(b, a), sub(c, a)))
            lc = lineaire(h)
            for p in (a, b, c): pos.append(p); nrm.append(n); col.append(lc)
        mn = [min(p[i] for p in pos) for i in range(3)]; mx = [max(p[i] for p in pos) for i in range(3)]
        vp = ajouter(b''.join(struct.pack('<3f', *p) for p in pos), 34962)
        vn = ajouter(b''.join(struct.pack('<3f', *n) for n in nrm), 34962)
        vc = ajouter(b''.join(struct.pack('<3f', *c) for c in col), 34962)
        base = len(accesseurs)
        accesseurs += [
            {'bufferView': vp, 'componentType': 5126, 'count': len(pos), 'type': 'VEC3', 'min': mn, 'max': mx},
            {'bufferView': vn, 'componentType': 5126, 'count': len(nrm), 'type': 'VEC3'},
            {'bufferView': vc, 'componentType': 5126, 'count': len(col), 'type': 'VEC3'}]
        mat = {'name': 'corps', 'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0, 'roughnessFactor': .8}}
        if lum:
            mat = {'name': 'lumineux', 'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0, 'roughnessFactor': .8},
                   'emissiveFactor': list(lineaire(couleurLum))}
        materiaux.append(mat)
        primitives.append({'attributes': {'POSITION': base, 'NORMAL': base + 1, 'COLOR_0': base + 2}, 'material': len(materiaux) - 1, 'mode': 4})
    while len(binaire) % 4: binaire.append(0)
    doc = {
        'asset': {'version': '2.0', 'generator': 'Animone 3D tools/gen_animone3d.py', 'extras': extras},
        'scene': 0, 'scenes': [{'name': nom, 'nodes': [0]}],
        'nodes': [{'name': nom, 'mesh': 0}],
        'meshes': [{'name': nom, 'primitives': primitives}],
        'materials': materiaux, 'accessors': accesseurs, 'bufferViews': vues,
        'buffers': [{'byteLength': len(binaire)}],
    }
    js = json.dumps(doc, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
    js += b' ' * ((4 - len(js) % 4) % 4)
    total = 12 + 8 + len(js) + 8 + len(binaire)
    return (struct.pack('<III', 0x46546C67, 2, total) + struct.pack('<II', len(js), 0x4E4F534A) + js
            + struct.pack('<II', len(binaire), 0x004E4942) + bytes(binaire))


def generer(id_):
    j = json.load(open(os.path.join(CONTENU, 'animones', id_ + '.json'), encoding='utf-8'))
    f = formes(j.get('modele', []))
    triangles = sum(len(t) for t in f.groupes.values())
    donnees = glb(id_, f, {'animone': id_, 'source': 'formes', 'triangles': triangles})
    os.makedirs(os.path.join(CONTENU, 'animones3d'), exist_ok=True)
    open(os.path.join(CONTENU, 'animones3d', id_ + '.glb'), 'wb').write(donnees)
    return triangles, len(donnees)


if __name__ == '__main__':
    ids = sys.argv[1:] or json.load(open(os.path.join(CONTENU, 'animones', 'liste.json'), encoding='utf-8'))
    for i in ids:
        t, n = generer(i)
        print(f'{i:12s} {t:5d} triangles  {n // 1024:4d} Ko')
