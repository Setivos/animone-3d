#!/usr/bin/env python3
"""Les bâtiments du jeu, en version cosy et chibi (demande de steve, 2026-12-22 : tuiles en relief, poutres, cheminées qui fument, enseignes).

  python3 tools/batiments3d.py            redessine tous les bâtiments et les enseignes dans contenu/decors3d.json
  python3 tools/batiments3d.py maison …   seulement ceux-là

Un bâtiment = une fonction décorée par @bat(nom, titre) qui ajoute des formes simples (celles de l'admin → Modèles 3D → Décors) à un
Modele. Il tient dans 3 x 3 cases : x et z de -1.5 à 1.5, la façade vers +z, la porte vers x = 0. Tout reste modifiable dans l'admin.
Clés d'un bâtiment, en plus des formes : « enseigne » (là où l'enseigne s'accroche), « guirlande » (les bords du toit), et sur les
formes du toit « role »: « toit » (la neige des saisons s'y pose). L'empreinte de l'ancien dessin va dans "avant" (serveur3d.py : redessiner)."""
import json, math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'serveur'))
RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
CREME, BOIS, BOIS2, FONCE, PIERRE, VITRE, LUEUR = '#fff3dc', '#b9814e', '#8d5b36', '#6b4229', '#cfc3b0', '#ffe2a0', '#ffc878'


def _mul(a, b): return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
def _rot(r):
    x, y, z = (math.radians(v) for v in r); cx, sx, cy, sy, cz, sz = math.cos(x), math.sin(x), math.cos(y), math.sin(y), math.cos(z), math.sin(z)
    return _mul(_mul([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]], [[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]), [[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
def _euler(m):
    y = math.asin(max(-1, min(1, -m[2][0])))
    if abs(m[2][0]) < .9999: return [math.degrees(math.atan2(m[2][1], m[2][2])), math.degrees(y), math.degrees(math.atan2(m[1][0], m[0][0]))]
    return [math.degrees(math.atan2(-m[1][2], m[1][1])), math.degrees(y), 0]
def _r(v): return [round(float(x), 3) + 0 for x in v]


class Modele:
    """Une liste de formes ; « ici » = le repère où l'on dessine (déplacement + angle autour de y)."""
    def __init__(self):
        self.formes, self.plus, self.ox, self.oy, self.oz, self.oa = [], {}, 0, 0, 0, 0
    def lieu(self, x=0, y=0, z=0, a=0):
        """with m.lieu(…) : dessine dans un autre repère (une fenêtre sur le côté : a=90)."""
        m = self
        class L:
            def __enter__(s): s.g = (m.ox, m.oy, m.oz, m.oa); p = m.pt((x, y, z)); m.ox, m.oy, m.oz = p; m.oa += a
            def __exit__(s, *_): m.ox, m.oy, m.oz, m.oa = s.g
        return L()
    def pt(self, p):
        a = math.radians(self.oa); return (self.ox + p[0] * math.cos(a) + p[2] * math.sin(a), self.oy + p[1], self.oz - p[0] * math.sin(a) + p[2] * math.cos(a))
    def f(self, forme, pos, taille, couleur, rot=(0, 0, 0), tex=None, rep=None, lum=0, **k):
        d = {'forme': forme, 'pos': _r(self.pt(pos)), 'taille': [round(max(.004, float(t)), 3) for t in taille], 'couleur': couleur}
        r = _euler(_mul(_rot((0, self.oa, 0)), _rot(rot))) if self.oa else rot
        r = [round(v, 1) + 0 for v in r]
        if any(r): d['rot'] = r
        if tex: d['texture'] = tex; d['rep'] = rep or 1
        if lum: d['lum'] = lum
        if 'pivot' in k: k['pivot'] = _r(self.pt(k['pivot']))
        d.update(k); self.formes.append(d); return d
    def boite(self, x, y, z, a, b, c, col, **k): return self.f('boite', (x, y, z), (a, b, c), col, **k)
    def boule(self, x, y, z, a, b, c, col, seg=8, lat=5, **k): return self.f('sphere', (x, y, z), (a, b, c), col, seg=seg, lat=lat, **k)
    def tube(self, x, y, z, r, h, col, seg=8, bas=1, haut=1, rz=None, **k):
        """un cylindre debout, centré en y ; h = hauteur totale"""
        return self.f('cylindre', (x, y, z), (r, h, rz or r), col, seg=seg, bas=bas, haut=haut, **k)
    def cone(self, x, y, z, r, h, col, seg=8, **k): return self.f('cone', (x, y, z), (r, h, k.pop('rz', r)), col, seg=seg, **k)
    def prisme(self, x, y, z, a, b, c, col, **k): return self.f('prisme', (x, y, z), (a, b, c), col, **k)

    # ------------------------------------------------------------ les morceaux
    def socle(self, W, D, h=.16, col=PIERRE, tex='pierres-rondes'):
        self.boite(0, h / 2, 0, W + .07, h / 2, D + .07, col, tex=tex, rep=1)
    def murs(self, W, D, y0, y1, col, tex='crepi', rep=1, coin=None, r=.09):
        self.boite(0, (y0 + y1) / 2, 0, W, (y1 - y0) / 2, D, col, tex=tex, rep=rep)
        if coin:
            for sx in (-1, 1):
                for sz in (-1, 1): self.tube(sx * W, (y0 + y1) / 2, sz * D, r, y1 - y0, coin, seg=8, tex='bois-doux', rep=1)
    def pierres(self, W, D, y0, y1, col='#e2d5c0'):
        """des pierres d'angle, rondes et posées en quinconce"""
        n = max(1, int((y1 - y0) / .26))
        for sx in (-1, 1):
            for i in range(n): self.boule(sx * W, y0 + .13 + i * .26, D, .13 if i % 2 else .1, .12, .1 if i % 2 else .13, col, seg=6, lat=4)
    def profil(self, S, y, pentes, pas):
        """le profil d'un toit : du faîte (0) au bord (S environ) ; pentes en degrés, pas = la longueur de chaque pan"""
        p = [(0, 0)]
        for a in pentes: d, h = p[-1]; p.append((d + pas * math.cos(math.radians(a)), h - pas * math.sin(math.radians(a))))
        k = S / p[-1][0]                                   # à la bonne largeur, sans changer les pentes
        p = [(d * k, h * k) for d, h in p]; h0 = p[-1][1]
        return [(d, y + h - h0) for d, h in p], pas * k
    def toit(self, L, S, y, col, pentes=(50, 41, 30), pas=.625, tex='tuiles-rondes', rep=None, rive=CREME, faite=None, sens='x', ep=.045, nez=True, role='toit', pignon=None, mur=None, epf=.075, guirlande=False):
        """un toit à deux pans, incurvé (le bas remonte : tout mignon). L = demi-longueur du faîte, S = demi-largeur au bord, y = hauteur du bord.
        pignon = (couleur, texture, demi-largeur du mur, retrait) : le triangle sous le toit. Rend la hauteur du faîte."""
        p, pas = self.profil(S, y, pentes, pas); rep = rep or round(.5 / pas, 3); n = len(p) - 1; yf = p[0][1]; a0 = 0 if sens == 'x' else 90
        with self.lieu(a=a0):
            for cote in (0, 180):
                with self.lieu(a=cote):
                    for i in range(n):
                        (d0, h0), (d1, h1) = p[i], p[i + 1]; t = math.degrees(math.atan2(h0 - h1, d1 - d0)); lo = math.hypot(d1 - d0, h0 - h1)
                        o = .018 * (n - 1 - i)                 # chaque pan passe un peu par-dessus le suivant
                        self.boite(0, (h0 + h1) / 2 + o + .02, (d0 + d1) / 2 + .01, L, ep, lo / 2 + .02, col, rot=(t, 0, 0), tex=tex, rep=rep, role=role)
                        if rive:
                            for s in (-1, 1): self.boite(s * (L + .01), (h0 + h1) / 2 + o - .035, (d0 + d1) / 2, .035, epf, lo / 2 + .03, rive, rot=(t, 0, 0))
                    if nez:
                        q = .25 / rep; k = max(3, int(round(2 * L / q))); t = pentes[-1]
                        for i in range(k): self.tube(-L + (i + .5) * 2 * L / k, y + .012, S + .01, L / k * .94, .07, col, seg=6, rot=(90 + t, 0, 0))
            if faite is not False:
                k = max(3, int(L / .24)); c = faite or col
                for i in range(k): self.tube(-L + (i + .5) * 2 * L / k, yf + .03, 0, .1, 2 * L / k + .03, c, seg=8, bas=1.12, haut=.92, rot=(0, 0, 90), role=role)
            if pignon:
                cp, tp, W, ret = pignon; hw = next(h0 + (h1 - h0) * (W - d0) / (d1 - d0) for (d0, h0), (d1, h1) in zip(p, p[1:]) if d1 >= W - 1e-6)
                ap = min([yf] + [hw + (h - hw) * W / (W - d) for d, h in p if d < W - .05]) - .02; b = min(hw, y) - .02
                with self.lieu(a=90): self.prisme(0, (b + ap) / 2, 0, W * (ap - b) / max(.05, ap - hw + .02) if hw > b else W, (ap - b) / 2, L - ret, cp, tex=tp, rep=1)
        if guirlande:
            self.plus['guirlande'] = [_r((-L, y - .04, S, L, y - .04, S))] if sens == 'x' else [_r((-S, y - .02, L, 0, yf - .02, L)), _r((0, yf - .02, L, S, y - .02, L))]
        return yf
    def toitrond(self, pts, col, tex='tuiles-rondes', rep=.8, seg=14, boule=None, x=0, z=0, lev=.06):
        """un toit pointu : pts = [(rayon, y), …] du bord vers la pointe"""
        for i in range(len(pts) - 1):
            (r0, y0), (r1, y1) = pts[i], pts[i + 1]
            self.tube(x, (y0 + y1) / 2, z, 1, y1 - y0, col, seg=seg, bas=r0 + (lev if i else 0), haut=max(r1, .01), tex=tex, rep=rep, role='toit')
        self.tube(x, pts[0][1] - .02, z, pts[0][0] * 1.015, .05, col, seg=seg)
        if boule: self.boule(x, pts[-1][1] + .05, z, .09, .09, .09, boule, seg=8, lat=6)
    def porte(self, x=0, y=.12, z=1.2, w=.32, h=.86, col='#c96f4a', cadre=CREME, ronde=True, sens=1, verre=True, tex='planches', seuil=True, rayon=2.2):
        """une porte de bois qui s'ouvre vers le héros ; w = demi-largeur ; derrière, la lueur de la maison"""
        r = w if ronde else 0; hb = h - r; e = .05
        with self.lieu(x, y, z):
            for s in (-1, 1): self.boite(s * (w + .05), hb / 2, .03, .06, hb / 2, .075, cadre, tex='bois-doux', rep=1)
            if ronde: self.tube(0, hb, .02, w + .11, .15, cadre, seg=16, rot=(90, 0, 0))
            else: self.boite(0, h + .05, .03, w + .13, .07, .085, cadre, tex='bois-doux', rep=1)
            self.boite(0, hb / 2, .085, w, hb / 2, .012, LUEUR, lum=.45)
            if ronde: self.tube(0, hb, .085, w, .026, LUEUR, seg=16, rot=(90, 0, 0), lum=.45)
            A = dict(anim='ouvre', pivot=(-sens * w, 0, .12), axe='y', angle=-105 * sens, rayon=rayon)
            self.boite(0, hb / 2 + .01, .12, w - .012, hb / 2 - .005, .022, col, tex=tex, rep=1.4, **A)
            if ronde: self.tube(0, hb, .12, w - .012, .042, col, seg=16, rot=(90, 0, 0), tex=tex, rep=1.4, **A)
            for yy in (.16, hb - .24): self.boite(-sens * w * .35, yy, .146, w * .55, .022, .01, FONCE, **A)
            self.boule(sens * w * .66, hb * .52, .165, .04, .04, .04, '#f2c14e', seg=8, lat=5, **A)
            if verre: self.tube(0, hb + (.02 if ronde else -.16), .146, w * .42, .02, VITRE, seg=10, rot=(90, 0, 0), lum=.6, **A)
            if seuil:
                self.boite(0, -.045, .17, w + .2, .05, .2, PIERRE, tex='pierre-taille', rep=1)
    def fenetre(self, x, y, z, w=.2, h=.24, a=0, cadre=CREME, volet=None, fleurs=None, ronde=False, rideau=True, croix=True):
        """une fenêtre éclairée, avec ses petits rideaux, ses volets et sa jardinière"""
        with self.lieu(x, y, z, a):
            if ronde:
                self.tube(0, 0, .02, w + .06, .09, cadre, seg=14, rot=(90, 0, 0)); self.tube(0, 0, .035, w, .09, VITRE, seg=14, rot=(90, 0, 0), lum=.6)
            else:
                self.boite(0, 0, .02, w + .055, h + .055, .045, cadre); self.boite(0, 0, .035, w, h, .045, VITRE, lum=.6)
                if rideau:
                    for s in (-1, 1): self.boite(s * w * .74, h * .12, .083, w * .24, h * .86, .006, '#ffffff', tex='rideau', rep=2)
                self.boite(0, -h - .06, .05, w + .1, .03, .08, cadre)
            if croix:
                self.boite(0, 0, .085, .014, h if not ronde else w, .008, cadre); self.boite(0, 0, .085, w, .014, .008, cadre)
            if volet and not ronde:
                for s in (-1, 1):
                    self.boite(s * (w + .055 + w * .5), 0, .045, w * .48, h + .04, .02, volet, tex='planches', rep=2)
            if fleurs:
                self.boite(0, -h - .13, .13, w + .06, .06, .07, BOIS, tex='bois-doux', rep=1)
                n = 4
                for i in range(n):
                    X = -w + (i + .5) * 2 * w / n; self.boule(X, -h - .05, .13, .075, .06, .07, '#6fae5c', seg=6, lat=4)
                    self.boule(X, -h + .005 + .02 * (i % 2), .16, .042, .038, .042, fleurs[i % len(fleurs)], seg=6, lat=4)
    def cheminee(self, x, z, y0, y1, r=.15, col='#c98a6a', tex='briques-douces', fumee=True):
        self.boite(x, (y0 + y1) / 2, z, r, (y1 - y0) / 2, r, col, tex=tex, rep=1.5)
        self.boite(x, y1, z, r + .045, .045, r + .045, CREME); self.tube(x, y1 + .11, z, r * .62, .16, '#b5654a', seg=8, bas=1.1, haut=.9)
        if fumee: self.boule(x, y1 + .2, z, .1, .1, .1, '#f4efe8', anim='fumee')
    def lanterne(self, x, y, z, a=0):
        with self.lieu(x, y, z, a):
            self.boite(0, .1, .07, .015, .015, .08, FONCE); self.tube(0, .0, .13, .05, .11, '#ffe9a8', seg=6, lum=.7); self.cone(0, .085, .13, .08, .07, FONCE, seg=6); self.tube(0, -.065, .13, .06, .025, FONCE, seg=6)
    def buisson(self, x, z, r=.17, fleurs=('#ff9fb8', '#fff3dc')):
        self.boule(x, r * .8, z, r, r * .95, r, '#7fb865', seg=8, lat=5); self.boule(x + r * .7, r * .5, z + .02, r * .65, r * .6, r * .65, '#6fa858', seg=7, lat=4)
        for i, (a, b, c) in enumerate(((-.4, 1.3, .7), (.35, 1.45, .55), (.8, .8, .5), (-.1, .8, .98))): self.boule(x + a * r, b * r, z + c * r, .04, .04, .04, fleurs[i % len(fleurs)], seg=5, lat=3)
    def tonneau(self, x, z, h=.34, r=.14):
        self.tube(x, h / 2, z, r, h, BOIS, seg=10, tex='planches', rep=2)
        for y in (.25, .75): self.tube(x, h * y, z, r + .012, .03, FONCE, seg=10)
    def auvent(self, x, z, y, w, prof, col, col2='#fff3dc', n=6):
        """un store rayé, bombé, avec son bord festonné"""
        for i in range(n):
            c = col2 if i % 2 else col; X = x - w + (i + .5) * 2 * w / n
            self.boite(X, y, z + prof / 2, w / n, .02, prof / 2 + .02, c, rot=(24, 0, 0)); self.tube(X, y - .1 - prof * .2, z + prof - .015, w / n, .03, c, seg=8, rot=(90, 0, 0))
    def porche(self, x, z, y, w, prof, col, poteau=CREME, tex='tuiles-rondes', pignon=(CREME, 'crepi'), rive=CREME):
        """un petit toit pointu devant la porte, sur deux poteaux"""
        with self.lieu(x, 0, z + prof / 2):
            h = self.toit(prof / 2 + .1, w + .12, y, col, pentes=(46, 34), pas=.33, sens='z', tex=tex, rive=rive, nez=False, ep=.035, pignon=(pignon[0], pignon[1], w - .02, .12), epf=.05)
            for s in (-1, 1): self.tube(s * (w - .02), y / 2 + .02, prof / 2 - .02, .05, y, poteau, seg=8, bas=1.2, haut=.95, tex='bois-doux', rep=1)
        return h
    def lucarne(self, x, y, z, col, mur=CREME, w=.24, cadre=CREME, tex='tuiles-rondes', prof=.34, fleurs=None):
        """une petite fenêtre dans le toit, avec son propre toit"""
        with self.lieu(x, y, z):
            self.boite(0, 0, -prof, w, .2, prof, mur, tex='crepi', rep=1); self.fenetre(0, .0, 0, w * .62, .13, cadre=cadre, rideau=False, fleurs=fleurs)
            with self.lieu(0, 0, -prof + .06): self.toit(prof + .07, w + .12, .15, col, pentes=(46, 36), pas=.22, sens='z', tex=tex, nez=False, ep=.03, pignon=(mur, 'crepi', w, .1), epf=.04, rep=1.1)
    def colombages(self, W, D, y0, y1, col=BOIS2, milieu=(), croix=()):
        """les poutres de la façade et des côtés"""
        for y in (y0 + .03, y1 - .05): self.boite(0, y, 0, W + .025, .045, D + .025, col, tex='bois-doux', rep=1)
        for x in milieu: self.boite(x, (y0 + y1) / 2, D, .045, (y1 - y0) / 2, .028, col, tex='bois-doux', rep=1)
        for x in croix:
            for s in (-1, 1): self.boite(x, (y0 + y1) / 2, D - .004, .035, (y1 - y0) / 2 * 1.05, .026, col, rot=(0, 0, s * 32), tex='bois-doux', rep=1)
        for s in (-1, 1): self.boite(s * W, (y0 + y1) / 2, 0, .028, (y1 - y0) / 2, .045, col, tex='bois-doux', rep=1)
    def drapeau(self, x, y, z, col, h=.5):
        self.tube(x, y + h / 2, z, .02, h, FONCE, seg=6); self.boule(x, y + h, z, .035, .035, .035, '#f2c14e', seg=6, lat=4)
        self.boite(x + .15, y + h - .12, z, .14, .09, .012, col, anim='balance', axe='y', pivot=(x, y, z), angle=16, vitesse=1.3)
    def enseigne(self, x, y, z):
        """le panneau pend 60 cm plus bas : jamais devant la porte"""
        self.plus['enseigne'] = _r((x, max(y, 1.68), z))
    def coeur(self, x, y, z, r, col, lum=0):
        for s in (-1, 1): self.boule(x + s * r * .46, y + r * .32, z, r * .56, r * .54, r * .3, col, seg=10, lat=6, lum=lum)
        self.f('cone', (x, y - r * .4, z), (r * 1.08, r * 1.3, r * .29), col, rot=(180, 0, 0), seg=10, lum=lum)


BATS = {}
def bat(nom, titre):
    def d(f): BATS[nom] = (titre, f); return f
    return d


# ------------------------------------------------------------------------------------------------ la maison type, déclinée
def maisonnette(m, mur, toit, porte='#c96f4a', volet='#7fae8a', fleurs=('#ff8fa8', '#ffd45e'), tex='crepi', textoit='tuiles-rondes', colomb=None, coin=CREME, W=1.22, D=1.02, H=1.12, S=1.36, y=1.06, L=1.42,
                pentes=(50, 41, 30), chem=(.82, -.35), porche=True, lucarnes=(), rive=CREME, socle='pierres-rondes', csocle=PIERRE, pcote=0, buis=True, faite=None, rep=1, fen=True, ep=.045, nez=True, cadre=CREME, porchecol=None, basmur=None):
    m.socle(W, D, col=csocle, tex=socle); m.murs(W, D, .14, H + .12, mur, tex=tex, rep=rep, coin=coin)
    if basmur: m.boite(0, .32, 0, W + .02, .2, D + .02, basmur[0], tex=basmur[1], rep=1)
    if colomb: m.colombages(W, D, .16, H + .06, colomb, milieu=(-.5, .5), croix=())
    yf = m.toit(L, S, y, toit, pentes=pentes, tex=textoit, rive=rive, faite=faite, ep=ep, nez=nez, pignon=(mur, tex, D, .2), guirlande=True)
    m.porte(pcote, .12, D, col=porte, cadre=cadre)
    if porche: m.porche(pcote, D, 1.12, .5, .38, porchecol or toit, tex=textoit, pignon=(mur, tex), rive=rive, poteau=cadre)
    if fen:
        for s in (-1, 1): m.fenetre(s * .86 if not pcote else s * .86, .72, D, .17, .2, volet=None if colomb else volet, fleurs=fleurs, cadre=cadre) if abs(s * .86 - pcote) > .5 else None
        for s in (-1, 1): m.fenetre(s * W, .74, -.1, .2, .2, a=s * 90, volet=volet, cadre=cadre)
    for x in lucarnes: m.lucarne(x, y + .42, S * .66, toit, mur=mur, tex=textoit, cadre=cadre)
    if chem: m.cheminee(chem[0], chem[1], y + .5, yf + .3)
    m.lanterne(pcote + .47 if not porche else pcote - .43, .92, D)
    if buis: m.buisson(-1.2, D + .16, fleurs=fleurs); m.buisson(1.2, D + .14, .14, fleurs=fleurs)
    m.enseigne(pcote + .93, 1.66, S + .07) if porche else m.enseigne(pcote, 1.72, S + .07)
    return yf

@bat('maison', 'Maison (bâtiment)')
def _(m): maisonnette(m, '#fff0d4', '#e8795a', lucarnes=(-.72,), chem=(.85, -.3))
@bat('maison-verte', 'Maison verte (bâtiment)')
def _(m):
    maisonnette(m, '#fdf3dc', '#7fbf7a', porte='#e0a24a', volet='#5f9e6a', fleurs=('#ffd45e', '#ffffff'), porche=False, chem=(-.85, -.3), fen=True, basmur=('#d9a26a', 'bardage'))
    m.auvent(0, 1.02, 1.2, .55, .4, '#6fb56a')
    m.boite(.92, .16, 1.24, .22, .12, .12, BOIS, tex='planches', rep=2)
    for i, c in enumerate(('#ff8a5c', '#ffd45e', '#e8574a')): m.boule(.78 + i * .14, .32, 1.24, .075, .07, .075, c, seg=7, lat=5)
    m.enseigne(0, 1.74, 1.43)
@bat('nid-douillet', 'Nid douillet (bâtiment)')
def _(m):
    maisonnette(m, '#fff4ec', '#ff9fb0', porte='#ff8a9c', volet='#ffc0c8', fleurs=('#ff8fa8', '#ffffff'), chem=None, lucarnes=(), pentes=(54, 42, 26))
    m.tube(0, 1.92, .5, .34, .1, CREME, seg=16, rot=(90, 0, 0)); m.boite(0, 1.7, .25, .3, .24, .25, '#fff4ec', tex='crepi', rep=1); m.coeur(0, 1.92, .6, .2, '#ff6f88', lum=.3)
    for s in (-1, 1): m.drapeau(s * 1.3, 2.3, 0, '#ff8a9c', .5)
@bat('laboratoire', 'Laboratoire (bâtiment)')
def _(m):
    maisonnette(m, '#f6fbff', '#7fb8e0', porte='#5f9ed0', volet='#a8d4ee', fleurs=('#8fd4ff', '#ffffff'), chem=(-.95, -.35), lucarnes=())
    m.tube(.55, 1.95, .1, .42, .5, '#f6fbff', seg=14, tex='crepi'); m.boule(.55, 2.2, .1, .44, .42, .44, '#9ad0f0', seg=14, lat=8, role='toit'); m.tube(.55, 2.2, .1, .47, .06, CREME, seg=14)
    m.tube(.55, 2.52, .42, .1, .55, '#f2c14e', seg=10, bas=.8, haut=1.1, rot=(52, 0, 0)); m.tube(.55, 2.69, .64, .085, .02, '#bfe8ff', seg=10, rot=(52, 0, 0), lum=.4)
    m.tube(-.3, 2.35, 0, .02, .7, FONCE, seg=6); m.boule(-.3, 2.72, 0, .07, .07, .07, '#ff8a6a', seg=8, lat=6, lum=.6)
    m.tube(1.27, .3, .5, .11, .3, '#bfe8ff', seg=8, lum=.2); m.tube(1.27, .46, .5, .05, .1, CREME, seg=8)
@bat('maison-brique', 'Maison de brique (bâtiment)')
def _(m): maisonnette(m, '#d9876a', '#8a7a9a', tex='briques-douces', textoit='ardoises', porte='#5f8f7a', volet='#5f8f7a', coin='#f0dcc0', lucarnes=(-.7,), rep=1.2)
@bat('maison-sombre', 'Maison sombre (bâtiment)')
def _(m):
    maisonnette(m, '#a89ac0', '#5f4f80', textoit='ardoises', porte='#7a4a8a', volet='#6a5a94', coin='#6b5a80', rive='#8a7ab0', fleurs=('#c79aff', '#ffb35e'), pentes=(58, 46, 28), lucarnes=(-.74,), cadre='#c9bce0', csocle='#8a8098')
    m.boule(1.05, .2, 1.3, .17, .15, .17, '#ff9a3e', seg=10, lat=6); m.tube(1.05, .36, 1.3, .025, .08, '#6f8a4a', seg=5)
@bat('maison-colombages', 'Maison à colombages (bâtiment)')
def _(m):
    maisonnette(m, '#fff0d4', '#c96a4a', colomb='#8d5b36', coin='#8d5b36', porte='#6f9a6a', chem=None, porche=False, fen=True, L=1.32, W=1.16, y=1.04, pentes=(38, 30, 24), S=1.2, buis=True)
    # l'étage, un peu plus large que le rez-de-chaussée
    m.boite(0, 1.62, 0, 1.2, .42, 1.06, '#fff0d4', tex='crepi', rep=1); m.colombages(1.2, 1.06, 1.18, 2.04, '#8d5b36', milieu=(-.4, .4), croix=(-.8, .8)); m.fenetre(0, 1.64, 1.06, .2, .2, fleurs=('#ff8fa8', '#ffd45e'), cadre=CREME)
    for s in (-1, 1): m.fenetre(s * 1.2, 1.64, 0, .2, .2, a=s * 90)
    m.formes = [f for f in m.formes if not (f.get('role') == 'toit' and f['pos'][1] > 1.35)]
    yf = m.toit(1.42, 1.34, 1.98, '#c96a4a', pentes=(52, 43, 32), rive='#8d5b36', pignon=('#fff0d4', 'crepi', 1.06, .2), guirlande=True); m.cheminee(.8, -.3, 2.5, yf + .3)
@bat('maison-etage', 'Maison à étage avec balcon (bâtiment)')
def _(m):
    W, D = 1.2, 1.0; m.socle(W, D); m.murs(W, D, .14, 2.12, '#ffe6d0', coin=CREME); m.boite(0, 1.13, 0, W + .04, .045, D + .04, CREME)
    m.porte(-.45, .12, D, col='#7a9ed0'); m.fenetre(.55, .68, D, .3, .22, fleurs=('#ff8fa8', '#ffd45e'), volet=None); m.lanterne(.02, .85, D)
    m.boite(0, 1.16, D + .2, 1.0, .035, .24, BOIS, tex='planches', rep=1.5)
    for i in range(9): m.tube(-.96 + i * .24, 1.33, D + .4, .025, .3, CREME, seg=6)
    m.boite(0, 1.49, D + .4, 1.0, .025, .035, CREME)
    for s in (-1, 1): m.boite(s * .97, 1.49, D + .22, .025, .025, .2, CREME); m.fenetre(s * .62, 1.64, D, .19, .2, volet='#8fb0dc'); m.fenetre(s * W, 1.64, 0, .2, .2, a=s * 90, volet='#8fb0dc'); m.fenetre(s * W, .74, 0, .2, .2, a=s * 90, volet='#8fb0dc')
    m.fenetre(0, 1.56, D, .16, .3)
    for x in (-.7, 0, .7): m.boule(x, 1.24, D + .36, .13, .08, .07, '#7fb865', seg=6, lat=4); m.boule(x, 1.3, D + .4, .05, .05, .05, '#ff8fa8', seg=6, lat=4)
    yf = m.toit(1.42, 1.32, 2.05, '#6f9ad0', pignon=('#ffe6d0', 'crepi', D, .2), guirlande=True); m.cheminee(.85, -.3, 2.5, yf + .28); m.buisson(1.18, 1.22); m.enseigne(-.45, 1.12, D + .34)
@bat('maison-pierre', 'Maison de pierre (bâtiment)')
def _(m): maisonnette(m, '#e6dccb', '#8f9bb0', tex='pierres-rondes', textoit='ardoises', porte='#5f8fb0', volet='#6f9ec0', coin='#d2c4ae', lucarnes=(-.7,), chem=(.86, -.3), basmur=('#cfc3b0', 'pierre-taille'))
@bat('chaumiere', 'Chaumière (bâtiment)')
def _(m):
    maisonnette(m, '#fff0d4', '#e8c47a', textoit='chaume', colomb='#9a683f', coin='#9a683f', porte='#7fa86a', rive='#d4aa5e', nez=False, ep=.1, pentes=(48, 42, 36), faite='#d4aa5e', lucarnes=())
    for s in (-1, 1): m.tube(0, 1.1, s * 1.36, .1, 2.86, '#dcb468', seg=8, rot=(0, 0, 90), tex='chaume', role='toit')
@bat('chaumiere-ronde', 'Chaumière ronde (bâtiment)')
def _(m):
    m.tube(0, .09, 0, 1.24, .18, PIERRE, seg=16, tex='pierres-rondes'); m.tube(0, .7, 0, 1.16, 1.15, '#fff0d4', seg=16, tex='crepi')
    for i in range(8):
        a = math.radians(22.5 + 45 * i); m.tube(1.16 * math.sin(a), .7, 1.16 * math.cos(a), .06, 1.1, '#9a683f', seg=6)
    m.toitrond([(1.47, 1.1), (1.18, 1.42), (.72, 1.95), (.3, 2.4), (.06, 2.62)], '#e8c47a', tex='chaume', boule='#d4aa5e', seg=16, lev=.05); m.tube(0, 1.1, 0, 1.47, .14, '#dcb468', seg=16, bas=.94, haut=1, tex='chaume', role='toit')
    m.porte(0, .12, 1.12, col='#c96f4a'); m.porche(0, 1.05, 1.1, .46, .32, '#e8c47a', tex='chaume', poteau='#9a683f', rive='#d4aa5e')
    for a in (-62, 62): 
        t = math.radians(a); m.fenetre(1.14 * math.sin(t), .74, 1.14 * math.cos(t), .17, .18, a=a, fleurs=('#ff8fa8', '#ffd45e'))
    m.cheminee(.6, -.35, 1.5, 2.45); m.buisson(-1.1, 1.05); m.enseigne(.72, 1.18, 1.28); m.plus['guirlande'] = [[-1.2, 1.04, .85, -.5, 1.04, 1.38], [.5, 1.04, 1.38, 1.2, 1.04, .85]]
@bat('chalet', 'Chalet (bâtiment)')
def _(m):
    W, D = 1.14, 1.0; m.socle(W, D, .3); m.murs(W, D, .28, 1.5, '#d49a62', tex='rondins', rep=1); 
    for s in (-1, 1):
        for i in range(4): m.tube(s * W, .42 + i * .27, 0, .085, 2 * D + .24, '#c4864e', seg=8, rot=(90, 0, 0)); m.tube(0, .42 + i * .27, s * D, .07, 2 * W + .24, '#c4864e', seg=8, rot=(0, 0, 90)) if s < 0 else None
    yf = m.toit(1.36, 1.4, 1.28, '#b06a44', sens='z', pentes=(44, 38, 32), tex='bardeaux', rive='#f0d4a4', pignon=('#d49a62', 'planches', W, .24), guirlande=True)
    m.porte(0, .2, D, col='#8a4f36', cadre='#f0d4a4', h=.84); m.lanterne(.46, .9, D + .04)
    for s in (-1, 1): m.fenetre(s * .76, .84, D + .03, .16, .17, fleurs=('#ff6f6f', '#ffffff'), cadre='#f0d4a4'); m.fenetre(s * (W + .06), .9, 0, .2, .18, a=s * 90, volet='#7a9a5e', cadre='#f0d4a4')
    m.boite(0, 1.34, D + .14, .9, .03, .16, '#c4864e', tex='planches', rep=1.5); m.boite(0, 1.56, D + .28, .9, .025, .025, '#f0d4a4')
    for i in range(8): m.boite(-.84 + i * .24, 1.45, D + .28, .03, .1, .015, '#f0d4a4')
    m.fenetre(0, 1.72, 1.12, .2, .17, cadre='#f0d4a4'); m.coeur(0, 2.1, 1.14, .1, '#e8574a'); m.cheminee(.6, -.4, 1.8, yf + .2, col='#cfc3b0', tex='pierres-rondes')
    for i in range(3): m.tube(1.2, .1 + (i // 2) * .15, 1.18 - (i % 2) * .16 - (i // 2) * .08, .075, .34, '#c4864e', seg=8, rot=(0, 0, 90))
    m.enseigne(.0, 1.33, D + .3)
@bat('cabane', 'Cabane (bâtiment)')
def _(m):
    maisonnette(m, '#d8a873', '#8fae6a', tex='planches', textoit='bardeaux', porte='#8a5a3a', volet='#8fae6a', coin='#a8733f', rive='#a8733f', porche=False, H=1.08, cadre='#f0d4a4', pentes=(44, 38, 32), chem=(.8, -.35), csocle='#c4a884')
    m.tonneau(.98, 1.2); m.boite(0, 1.2, 1.2, .5, .03, .2, '#8fae6a', rot=(18, 0, 0), tex='bardeaux', rep=2)
    m.enseigne(0, 1.5, 1.3)
@bat('auberge', 'Auberge (bâtiment)')
def _(m):
    W, D = 1.24, 1.0; m.socle(W, D); m.murs(W, D, .14, 1.16, '#e6dccb', tex='pierres-rondes', coin='#8d5b36'); m.boite(0, 1.6, 0, W + .05, .42, D + .06, '#ffe8c4', tex='crepi'); m.colombages(W + .05, D + .06, 1.16, 2.02, '#8d5b36', milieu=(-.42, .42), croix=())
    m.porte(-.4, .12, D, col='#a8563e'); m.fenetre(.55, .68, D, .3, .22, fleurs=('#ffb35e', '#ff8fa8')); m.lanterne(.06, .9, D)
    for x in (-.84, 0, .84): m.fenetre(x, 1.6, D + .06, .17, .18, volet=None, fleurs=('#ff8fa8', '#ffd45e') if not x else None)
    for s in (-1, 1): m.fenetre(s * (W + .05), 1.6, 0, .2, .18, a=s * 90, volet='#c96a4a'); m.fenetre(s * W, .7, 0, .2, .2, a=s * 90)
    yf = m.toit(1.44, 1.36, 1.98, '#d9774e', pignon=('#ffe8c4', 'crepi', D + .06, .18), guirlande=True); m.lucarne(-.6, 2.42, .9, '#d9774e', mur='#ffe8c4'); m.cheminee(.85, -.3, 2.5, yf + .3)
    m.tonneau(1.16, 1.2); m.tonneau(.86, 1.24, .26, .11); m.enseigne(-.4, 1.4, D + .1)
@bat('boutique', 'Boutique (bâtiment)')
def _(m):
    maisonnette(m, '#fff0d4', '#e8a24a', porte='#4f9a9a', volet='#4f9a9a', porche=False, fen=False, chem=(.85, -.35), lucarnes=(-.6, .6))
    m.porte(-.6, .12, 1.02, col='#4f9a9a')
    m.fenetre(.45, .68, 1.02, .52, .28, rideau=False, croix=False); m.boite(.45, .44, 1.14, .56, .03, .12, BOIS, tex='bois-doux')
    for i, c in enumerate(('#ff8a7a', '#8fd0a0', '#ffd45e', '#9ab8f0')): m.boule(.1 + i * .23, .54, 1.14, .085, .08, .07, c, seg=8, lat=5)
    m.formes = [f for f in m.formes if not (abs(f['pos'][0]) < .5 and f['pos'][2] > 1.02 and f.get('anim') and f['pos'][0] > -.29)]
    m.auvent(0, 1.02, 1.17, 1.16, .42, '#e8705a', n=10); m.enseigne(0, 1.5, 1.34)
@bat('club-cartes', 'Club des Cartes (bâtiment)')
def _(m):
    """une petite maison lilas au toit violet, un éventail de cartes au-dessus de la porte et des cartes en guise de volets"""
    maisonnette(m, '#fbeefa', '#8a72d0', porte='#e8787a', volet='#ffd45e', fleurs=('#ffd45e', '#ff8fa8'), porche=False, chem=(.85, -.35), pentes=(54, 43, 28), basmur=('#c98a5c', 'lambris'))
    m.auvent(0, 1.02, 1.2, .55, .4, '#e8787a')
    for i, (c, a) in enumerate((('#ff9a86', 24), ('#fff6e2', 0), ('#8fc8f0', -24))):        # l'éventail
        x, z = -.27 * math.sin(math.radians(a)), 1.13 + i * .03
        m.boite(x, 1.66 - abs(a) * .0016, z, .15, .21, .02, '#6a4fa8', rot=(0, 0, a)); m.boite(x, 1.66 - abs(a) * .0016, z + .012, .125, .185, .02, c, rot=(0, 0, a))
        m.boule(x, 1.67 - abs(a) * .0016, z + .035, .055, .055, .02, '#f2c14e' if a else '#e8707a', seg=10, lat=6)
    m.boite(-.92, .3, 1.36, .2, .03, .2, BOIS, tex='bois-doux'); m.tube(-.92, .15, 1.36, .05, .3, BOIS2)      # une petite table, un paquet de cartes dessus
    m.boite(-.95, .36, 1.36, .06, .035, .08, '#8a72d0'); m.boite(-.84, .335, 1.4, .06, .008, .08, '#fff6e2', rot=(0, 25, 0))
    m.enseigne(.93, 1.5, 1.2)
@bat('maison-moderne', 'Maison moderne (bâtiment)')
def _(m):
    m.socle(1.32, 1.1, .12, '#e4ded2', 'carrelage'); m.murs(1.28, 1.04, .1, 1.24, '#fbf6ec', coin='#fbf6ec', r=.1); m.boite(0, 1.27, 0, 1.42, .06, 1.2, '#f0a878', role='toit'); m.boite(0, 1.34, 0, 1.36, .03, 1.12, '#fff3dc', role='toit')
    m.boite(-.35, 1.78, -.15, .8, .42, .76, '#ffe2c4', tex='bardage', rep=1); m.boite(-.35, 2.22, -.15, .92, .055, .88, '#7fb8c0', role='toit'); m.boite(-.35, 2.29, -.15, .86, .03, .82, '#fff3dc', role='toit')
    m.porte(-.35, .1, 1.04, col='#7fb8c0', ronde=False, h=.88); m.fenetre(.62, .68, 1.04, .4, .3, rideau=True); m.fenetre(-.35, 1.76, .61, .5, .22); m.lanterne(.06, .92, 1.04)
    for s in (-1, 1): m.fenetre(s * 1.28, .7, -.1, .3, .24, a=s * 90)
    for i in range(4): m.boite(1.0, 1.52, -.75 + i * .5, .03, .16, .03, CREME)
    m.boite(1.0, 1.68, 0, .035, .025, .8, CREME); m.boite(.8, 1.44, .75, .22, .07, .12, BOIS, tex='planches', rep=2)
    for i in range(3): m.boule(.66 + i * .14, 1.55, .75, .09, .09, .09, '#7fb865', seg=6, lat=4)
    m.buisson(1.2, 1.24); m.enseigne(-.35, 1.3, 1.22); m.plus['guirlande'] = [[-1.42, 1.24, 1.2, 1.42, 1.24, 1.2]]
@bat('manoir', 'Manoir (bâtiment)')
def _(m):
    W, D = 1.2, 1.0; m.socle(W, D, .2); m.murs(W, D, .18, 1.9, '#e9dcf0', coin=CREME); m.boite(0, 1.06, 0, W + .04, .04, D + .04, CREME); m.colonnes = None
    m.porte(0, .16, D, col='#7a5a9a', h=.9); h = m.porche(0, D, 1.16, .5, .36, '#8a6ab0', tex='ardoises', pignon=('#e9dcf0', 'crepi'))
    for s in (-1, 1): m.fenetre(s * .84, .66, D, .17, .22, volet='#a890c8', fleurs=('#c79aff', '#ffffff')); m.fenetre(s * .8, 1.48, D, .17, .2, volet='#a890c8'); m.fenetre(s * W, .68, 0, .2, .22, a=s * 90, volet='#a890c8'); m.fenetre(s * W, 1.48, 0, .2, .2, a=s * 90, volet='#a890c8')
    m.toit(1.4, 1.32, 1.86, '#8a6ab0', tex='ardoises', pentes=(26, 58, 34), pignon=('#e9dcf0', 'crepi', D, .2), guirlande=True)
    for s in (-1, 1): m.lucarne(s * .7, 2.24, .98, '#8a6ab0', mur='#e9dcf0', tex='ardoises')
    m.cheminee(-1.0, -.3, 2.3, 3.05); m.cheminee(1.0, -.3, 2.3, 3.05, fumee=False); m.buisson(-1.18, 1.22, fleurs=('#c79aff', '#ffffff')); m.buisson(1.18, 1.22, fleurs=('#c79aff', '#ffffff')); m.enseigne(.92, 1.3, D + .06)
@bat('maison-sable', 'Maison de sable (bâtiment)')
def _(m):
    m.socle(1.26, 1.06, .14, '#e6c896'); m.murs(1.22, 1.02, .12, 1.3, '#f4d6a0', coin='#eec88c', r=.13); m.boite(0, 1.3, 0, 1.3, .06, 1.1, '#e0a868')
    for x, z in ((-1.2, 1), (1.2, 1), (-1.2, -1), (1.2, -1), (-.4, 1), (.4, 1)): m.boule(x, 1.44, z, .12, .14, .12, '#f4d6a0', seg=8, lat=5)
    m.tube(-.35, 1.5, -.15, .72, .4, '#f4d6a0', seg=14, tex='crepi'); m.boule(-.35, 1.68, -.15, .74, .6, .74, '#6fc0b8', seg=16, lat=8, role='toit'); m.tube(-.35, 1.7, -.15, .79, .07, CREME, seg=14); m.boule(-.35, 2.32, -.15, .08, .1, .08, '#f2c14e', seg=8, lat=5)
    for i in range(5): m.tube(-.8 + i * .4, 1.1, 1.06, .045, .16, BOIS2, seg=6, rot=(90, 0, 0))
    m.porte(0, .1, 1.02, col='#4fa8a0', cadre='#fbe6bc'); 
    for s in (-1, 1): m.fenetre(s * .78, .68, 1.02, .16, .16, ronde=True, cadre='#fbe6bc'); m.fenetre(s * 1.22, .7, 0, .18, .18, a=s * 90, ronde=True, cadre='#fbe6bc')
    m.auvent(0, 1.02, 1.12, .52, .36, '#e87a5a'); m.tube(1.16, .2, 1.22, .13, .3, '#d08050', seg=10, bas=.7, haut=1.1); m.tube(1.16, .38, 1.22, .1, .06, '#e09a68', seg=10)
    m.tube(-1.18, .26, 1.22, .1, .4, '#7fb06a', seg=8); m.boule(-1.18, .46, 1.22, .1, .1, .1, '#7fb06a', seg=8, lat=5); m.boule(-1.18, .57, 1.22, .05, .05, .05, '#ff8fa8', seg=6, lat=4)
    m.enseigne(.78, 1.24, 1.06); m.plus['guirlande'] = [[-1.3, 1.26, 1.1, 1.3, 1.26, 1.1]]
@bat('maison-pilotis', 'Maison sur pilotis (bâtiment)')
def _(m):
    for sx in (-1, 0, 1):
        for sz in (-1, 1): m.tube(sx * 1.05, .22, sz * .9, .09, .5, BOIS2, seg=8, tex='bois-doux')
    m.boite(0, .48, .06, 1.36, .05, 1.3, BOIS, tex='planches', rep=1.2)
    for i in range(3): m.boite(0, .1 + i * .13, 1.62 - i * .1, .36, .03, .09, BOIS, tex='planches', rep=2)
    with m.lieu(0, .42):
        W, D = 1.02, .82; m.murs(W, D, .08, 1.1, '#f0d0a0', tex='bardage', coin='#a8733f'); m.toit(1.34, 1.24, 1.02, '#e0bc70', tex='chaume', pentes=(50, 42, 32), rive='#c89a50', ep=.09, nez=False, faite='#d0a458', pignon=('#f0d0a0', 'planches', D, .28), guirlande=True)
        m.porte(0, .1, D, col='#4fa0b0', seuil=False, h=.82)
        for s in (-1, 1): m.fenetre(s * .68, .68, D, .15, .17, volet=None, fleurs=('#ff8fa8', '#ffd45e')); m.fenetre(s * W, .7, 0, .2, .18, a=s * 90, volet='#4fa0b0')
        m.lanterne(-.42, .84, D)
        for s in (-1, 1):
            m.boite(s * .92, .36, 1.3, .4, .025, .025, '#c89a50')
            for x in (.56, .92, 1.28): m.tube(s * x, .22, 1.3, .035, .34, '#c89a50', seg=6)
    m.boule(1.12, .62, 1.14, .13, .1, .13, '#ff8a7a', seg=8, lat=5); m.enseigne(.0, 1.52, 1.12)
@bat('maison-japonaise', 'Maison japonaise (bâtiment)')
def _(m):
    m.boite(0, .12, .05, 1.36, .12, 1.18, '#cfc3b0', tex='pierre-taille'); m.boite(0, .27, .05, 1.3, .04, 1.14, BOIS, tex='parquet'); m.murs(1.1, .88, .28, 1.24, '#fbf4e4', coin='#6b4229', r=.06)
    for x in (-1.1, -.38, .38, 1.1): m.boite(x, .76, .9, .04, .5, .03, '#6b4229')
    m.boite(0, 1.2, .9, 1.12, .05, .03, '#6b4229'); m.boite(0, .32, .9, 1.12, .05, .03, '#6b4229')
    for s in (-1, 1):
        m.boite(s * .74, .76, .9, .32, .38, .015, '#fff2cc', lum=.55)
        for i in (-1, 0, 1): m.boite(s * .74 + i * .16, .76, .92, .01, .38, .006, '#8d5b36')
        m.boite(s * .74, .82, .92, .32, .01, .006, '#8d5b36')
        m.tube(s * 1.18, .7, 1.14, .05, .84, '#8d5b36', seg=8); m.fenetre(s * 1.1, .76, 0, .3, .24, a=s * 90, rideau=False, cadre='#6b4229')
    m.boite(0, .7, .9, .3, .38, .012, LUEUR, lum=.45); m.boite(0, .7, .93, .33, .38, .015, '#fbf0d8', tex='tatami', rep=1, anim='coulisse', axe='x', angle=56, rayon=2.2)
    for y in (.45, .7, .95): m.boite(0, y, .95, .33, .012, .006, '#8d5b36', anim='coulisse', axe='x', angle=56, rayon=2.2)
    m.toit(1.42, 1.42, 1.18, '#6f86a8', tex='ardoises', pentes=(34, 26, 14), rive='#6b4229', pas=.55, pignon=('#fbf4e4', 'crepi', .88, .3), guirlande=True)
    m.toit(1.0, .74, 1.78, '#6f86a8', tex='ardoises', pentes=(44, 26), pas=.4, rive='#6b4229', pignon=('#fbf4e4', 'crepi', .5, .12))
    for s in (-1, 1): m.boule(s * 1.02, 2.3, 0, .07, .13, .09, '#f2c14e', seg=8, lat=5); m.boule(s * .52, 1.02, 1.3, .09, .11, .09, '#ff8a6a', seg=10, lat=6, lum=.6); m.tube(s * .52, 1.14, 1.3, .04, .02, FONCE, seg=6)
    m.enseigne(0, 1.22, 1.32)
@bat('pagode', 'Pagode (bâtiment)')
def _(m):
    m.boite(0, .12, 0, 1.38, .12, 1.3, '#cfc3b0', tex='pierre-taille'); y = .24
    for k, (w, h, s) in enumerate(((1.0, .86, 1.44), (.76, .56, 1.12), (.52, .5, .84))):
        m.murs(w, w * .9, y, y + h + .02, '#fbf0dc', coin='#c8503e', r=.06); m.boite(0, y + h - .02, 0, w + .05, .04, w * .9 + .05, '#c8503e')
        for a in (0, 90, 180, 270):          # quatre pans, relevés au bord
            with m.lieu(a=a):
                q = s * (1 if a in (0, 180) else .94); m.boite(0, y + h + .2, w * .66 + .06, w * .82, .035, .36, '#4f7f8a', rot=(36, 0, 0), tex='ardoises', rep=1, role='toit')
                m.boite(0, y + h + .035, q - .2, q * .86, .035, .26, '#4f7f8a', rot=(12, 0, 0), tex='ardoises', rep=1, role='toit'); m.tube(0, y + h - .0, q + .04, .045, q * 1.86, '#e0b25a', seg=6, rot=(0, 0, 90))
        for sx in (-1, 1):
            for sz in (-1, 1): m.boule(sx * s * .95, y + h + .08, sz * s * .93, .08, .11, .08, '#e0b25a', seg=6, lat=5)
            if k: m.fenetre(sx * w * .5, y + h * .52, w * .9, .11, .11, ronde=True, cadre='#c8503e')
        y += h + .34
    m.tube(0, y + .18, 0, .05, .6, '#e0b25a', seg=8)
    for i in range(3): m.tube(0, y + .08 + i * .13, 0, .13 - i * .03, .035, '#f2c14e', seg=10)
    m.boule(0, y + .52, 0, .07, .09, .07, '#f2c14e', seg=8, lat=5); m.porte(0, .22, .9, col='#c8503e', cadre='#8a3a30', h=.76, w=.28)
    for s in (-1, 1): m.fenetre(s * .66, .74, .9, .15, .17, cadre='#c8503e', rideau=False); m.boule(s * .5, .98, 1.32, .1, .12, .1, '#ff7a5a', seg=10, lat=6, lum=.6); m.fenetre(s * 1.0, .74, 0, .2, .17, a=s * 90, cadre='#c8503e', rideau=False)
    m.enseigne(0, 1.08, 1.3); m.plus['guirlande'] = [[-1.36, 1.1, 1.44, 1.36, 1.1, 1.44]]
@bat('maison-arbre', "Maison dans l'arbre (bâtiment)")
def _(m):
    m.tube(0, .62, 0, .98, 1.3, '#b98a5c', seg=14, bas=1.18, haut=.94, tex='bois-doux', rep=1)
    for i in range(7):
        a = math.radians(26 + 51.4 * i); m.boule(1.12 * math.sin(a), .1, 1.12 * math.cos(a), .24, .16, .24, '#a87848', seg=7, lat=4)
    for i, (x, y, z, r) in enumerate(((0, 2.1, -.1, 1.12), (-.85, 1.72, .2, .66), (.88, 1.76, .15, .64), (.3, 1.6, .78, .52), (-.42, 1.68, .8, .5), (0, 2.75, -.1, .66), (.0, 1.75, -.85, .62))): m.boule(x, y, z, r, r * .82, r, ('#8fc46f', '#7fb865', '#86bd69')[i % 3], seg=12, lat=7, role='toit')
    m.porte(0, .08, .98, col='#c96f4a', cadre='#e8c89a')
    for a in (-52, 52): t = math.radians(a); m.fenetre(1.04 * math.sin(t), .74, 1.04 * math.cos(t), .17, .17, a=a, ronde=True, cadre='#e8c89a')
    with m.lieu(-.2, 2.2, .88): m.boite(0, 0, 0, .3, .22, .3, '#fff0d4', tex='planches'); m.fenetre(0, .02, .3, .14, .12, rideau=False, fleurs=('#ff8fa8', '#ffd45e')); m.toit(.4, .42, .16, '#e8795a', pentes=(46, 34), pas=.3, sens='z', nez=False, ep=.03, epf=.04, pignon=('#fff0d4', 'planches', .3, .12))
    for i, (x, y, z) in enumerate(((.85, 2.0, .72), (-1.0, 2.0, .7), (.5, 2.55, .72), (-.4, 1.4, 1.2), (.55, 1.5, 1.2))): m.boule(x, y, z, .075, .075, .075, ('#ff7a6a', '#ffd45e')[i % 2], seg=7, lat=5)
    m.lanterne(.48, .9, .92); m.buisson(1.15, 1.18); m.enseigne(.0, 1.36, 1.22)
@bat('maison-champignon', 'Maison champignon (bâtiment)')
def _(m):
    m.tube(0, .62, 0, 1.0, 1.26, '#fff3dc', seg=16, bas=1.12, haut=.84, tex='crepi'); m.tube(0, 1.16, 0, 1.18, .12, '#f6dcc0', seg=16, bas=.8, haut=1.1)
    m.boule(0, 1.18, 0, 1.48, 1.12, 1.48, '#ef6f5e', seg=18, lat=12, role='toit'); m.tube(0, 1.14, 0, 1.46, .1, '#fbe2c8', seg=18, bas=.94)
    for a, e, r in ((0, 40, .24), (55, 28, .2), (-50, 32, .22), (110, 45, .22), (-115, 40, .24), (170, 30, .22), (20, 74, .22), (-80, 66, .16), (78, 62, .15)):
        t, q = math.radians(a), math.radians(e); n = (math.cos(q) * math.sin(t), math.sin(q), math.cos(q) * math.cos(t)); m.boule(1.46 * n[0], 1.18 + 1.1 * n[1], 1.46 * n[2], r, r * .32 if e > 50 else r, r, '#fff3e4', seg=10, lat=5) if e > 50 else m.tube(1.43 * n[0], 1.18 + 1.08 * n[1], 1.43 * n[2], r, .09, '#fff3e4', seg=12, haut=.8, rot=(90 - e, a, 0))
    m.porte(0, .08, 1.02, col='#8a5a3a', h=.88)
    for a in (-52, 52): t = math.radians(a); m.fenetre(1.02 * math.sin(t), .7, 1.02 * math.cos(t), .17, .17, a=a, ronde=True)
    m.cheminee(.62, -.4, 1.7, 2.35, .12, '#fff3dc', 'crepi'); m.lanterne(.46, .86, .94)
    for x, z, h in ((-1.15, 1.15, .22), (-.95, 1.3, .15), (1.18, 1.1, .2)): m.tube(x, h / 2, z, .05, h, '#fff3dc', seg=7); m.boule(x, h, z, .11, .09, .11, '#ffb35e', seg=8, lat=5)
    m.enseigne(0, 1.3, 1.48)
@bat('igloo', 'Igloo (bâtiment)')
def _(m):
    m.tube(0, .08, 0, 1.4, .16, '#f4fbff', seg=18); m.boule(0, .1, 0, 1.34, 1.5, 1.34, '#eaf6ff', seg=18, lat=12, role='toit')
    for y, r in ((.45, 1.31), (.85, 1.17), (1.2, .92)): m.tube(0, y, 0, r, .035, '#c4e0f2', seg=18, haut=.98)
    for a, y in ((30, .25), (75, .25), (-30, .25), (-75, .25), (52, .65), (-52, .65), (0, 1.0), (34, 1.02), (-34, 1.02), (100, .65), (-100, .65), (140, .3), (-140, .3)):
        t = math.radians(a); r = 1.34 * math.sqrt(max(0, 1 - ((y - .1) / 1.5) ** 2)); m.boite(r * math.sin(t), y, r * math.cos(t), .016, .17, .03, '#c4e0f2', rot=(-math.degrees(math.asin(min(1, (y - .1) / 1.5))) * .8, a, 0))
    m.tube(0, .46, 1.06, .56, .62, '#f4fbff', seg=16, rot=(90, 0, 0)); m.boite(0, .24, 1.06, .56, .24, .31, '#f4fbff'); m.porte(0, .08, 1.36, col='#7ab0e0', w=.3, h=.76, cadre='#d4eaf8', seuil=False)
    for a in (-58, 58): t = math.radians(a); m.fenetre(1.24 * math.sin(t), .62, 1.24 * math.cos(t), .15, .15, a=a, ronde=True, cadre='#d4eaf8')
    m.tube(.4, 1.55, -.3, .1, .4, '#a8b4c0', seg=10, tex='tole'); m.cone(.4, 1.82, -.3, .17, .13, '#8a98a8', seg=10); m.boule(.4, 1.86, -.3, .08, .08, .08, '#ffffff', anim='fumee')
    m.tube(-1.2, .25, 1.12, .1, .5, '#ff9a6a', seg=8, haut=.8); m.boule(-1.2, .12, 1.12, .22, .14, .2, '#ffffff', seg=8, lat=5); m.boule(1.18, .14, 1.12, .24, .17, .2, '#ffffff', seg=8, lat=5)
    m.enseigne(0, 1.2, 1.38); m.plus['guirlande'] = [[-1.0, .95, .75, 0, 1.12, 1.4], [0, 1.12, 1.4, 1.0, .95, .75]]
# ------------------------------------------------------------------------------------------------ les tours et les grands bâtiments
@bat('moulin', 'Moulin (bâtiment)')
def _(m):
    m.tube(0, .14, 0, 1.3, .28, PIERRE, seg=16, tex='pierres-rondes'); m.tube(0, 1.3, 0, 1.0, 2.1, '#fff0d4', seg=16, bas=1.18, haut=.82, tex='crepi'); m.tube(0, 1.45, 0, 1.03, .07, BOIS2, seg=16)
    m.toitrond([(1.06, 2.32), (.74, 2.66), (.36, 3.1), (.05, 3.5)], '#e8795a', boule='#f2c14e', seg=16)
    m.porte(0, .2, 1.1, col='#c96f4a'); 
    for a in (-58, 58): t = math.radians(a); m.fenetre(1.08 * math.sin(t), .78, 1.08 * math.cos(t), .16, .18, a=a, fleurs=('#ff8fa8', '#ffd45e'))
    m.fenetre(0, 1.45, .95, .15, .15, ronde=True); m.tube(0, 2.08, 1.02, .09, .5, BOIS2, seg=8, rot=(90, 0, 0)); A = dict(anim='tourne', axe='z', pivot=(0, 2.08, 1.3), vitesse=-34)
    m.boule(0, 2.08, 1.3, .13, .13, .1, '#f2c14e', seg=10, lat=6, **A)
    for i in range(4):
        a = math.radians(45 + 90 * i); c, s = math.cos(a), math.sin(a); r = 45 + 90 * i
        m.boite(c * .72, 2.08 + s * .72, 1.28, .66, .03, .025, BOIS2, rot=(0, 0, r), **A); m.boite(c * .84 - s * .14, 2.08 + s * .84 + c * .14, 1.28, .48, .13, .012, '#fff6e4', rot=(0, 0, r), tex='rideau', rep=1, **A)
        for u in (.42, .8, 1.2): m.boite(c * u - s * .14, 2.08 + s * u + c * .14, 1.295, .015, .15, .012, BOIS, rot=(0, 0, r), **A)
    for x, z in ((1.15, 1.1), (1.0, 1.28)): m.boule(x, .16, z, .14, .18, .12, '#e8d0a0', seg=8, lat=5); m.boule(x, .34, z, .05, .05, .05, '#d4b880', seg=6, lat=4)
    m.buisson(-1.15, 1.12); m.enseigne(.0, 1.24, 1.12)
@bat('phare', 'Phare (bâtiment)')
def _(m):
    m.tube(0, .14, 0, 1.3, .28, PIERRE, seg=16, tex='pierres-rondes')
    for i in range(5): y = .28 + i * .48; m.tube(0, y + .24, 0, 1, .48, ('#fff6ea', '#ef7a64')[i % 2], seg=16, bas=1.02 - i * .08, haut=1.02 - (i + 1) * .08, tex='crepi')
    m.tube(0, 2.74, 0, .86, .1, CREME, seg=16); 
    for i in range(10): a = math.radians(36 * i); m.tube(.8 * math.sin(a), 2.92, .8 * math.cos(a), .02, .28, FONCE, seg=5)
    m.tube(0, 3.06, 0, .82, .035, '#ef7a64', seg=16); m.tube(0, 3.02, 0, .46, .5, '#ffeaa0', seg=12, lum=.9)
    for i in range(6): a = math.radians(60 * i); m.boite(.46 * math.sin(a), 3.02, .46 * math.cos(a), .02, .25, .02, FONCE)
    m.toitrond([(.62, 3.28), (.42, 3.5), (.06, 3.82)], '#ef7a64', boule='#f2c14e', seg=14, rep=1.2); m.boite(0, 3.02, 0, .02, .1, .56, '#fff6d0', lum=.8, anim='tourne', axe='y', vitesse=40)
    m.porte(0, .2, .98, col='#4f8ab0'); m.fenetre(0, 1.6, .8, .13, .15); m.fenetre(0, 2.28, .7, .12, .12, ronde=True)
    for a in (-60, 60): t = math.radians(a); m.fenetre(.96 * math.sin(t), .8, .96 * math.cos(t), .15, .17, a=a, volet=None, fleurs=('#8fd4ff', '#ffffff'))
    m.tube(1.12, .26, 1.0, .2, .08, '#ffffff', seg=12, rot=(70, 0, 0)); m.tube(1.12, .265, 1.01, .12, .09, '#8ab8d8', seg=12, rot=(70, 0, 0)); m.tonneau(-1.12, 1.08); m.enseigne(0, 1.26, .98)
def tour(m, mur, toit, porte, tex='pierre-taille', textoit='ardoises', cadre=CREME, bande='#f2c14e', magique=False):
    m.tube(0, .14, 0, 1.28, .28, PIERRE, seg=16, tex='pierres-rondes'); m.tube(0, 1.2, 0, 1.0, 1.9, mur, seg=16, bas=1.1, haut=.92, tex=tex); m.tube(0, 2.16, 0, 1.12, .16, bande, seg=16, bas=.86); m.tube(0, 2.5, 0, 1.08, .56, mur, seg=16, tex=tex)
    m.toitrond([(1.34, 2.7), (.94, 3.06), (.52, 3.6), (.08, 4.2)], toit, tex=textoit, boule=bande, seg=16); m.porte(0, .2, 1.03, col=porte, cadre=cadre)
    for a in (-55, 55): t = math.radians(a); m.fenetre(1.04 * math.sin(t), .82, 1.04 * math.cos(t), .15, .19, a=a, cadre=cadre, fleurs=('#c79aff', '#ffd45e') if magique else None)
    m.fenetre(0, 1.58, .95, .14, .17, cadre=cadre)
    for a in (-60, -20, 20, 60): t = math.radians(a); m.fenetre(1.07 * math.sin(t), 2.5, 1.07 * math.cos(t), .11, .11, a=a, ronde=True, cadre=cadre)
    m.enseigne(0, 1.26, 1.04); m.plus['guirlande'] = [[-1.16, 2.66, .67, 0, 2.62, 1.36], [0, 2.62, 1.36, 1.16, 2.66, .67]]
@bat('tour-magique', 'Tour magique (bâtiment)')
def _(m):
    tour(m, '#e4d4f4', '#8a5fc0', '#6f4fa8', magique=True)
    with m.lieu(.82, 1.72, .5, 50): m.tube(0, -.24, .1, .3, .4, '#c8b4e4', seg=10, bas=.3, haut=1); m.tube(0, .12, .1, .28, .4, '#e4d4f4', seg=10, tex='crepi'); m.toitrond([(.4, .3), (.22, .52), (.02, .86)], '#8a5fc0', tex='ardoises', boule='#f2c14e', x=0, z=.1, seg=10); m.fenetre(0, .1, .36, .09, .1, ronde=True)
    for i, (x, y, z) in enumerate(((-1.15, 3.1, .5), (1.2, 3.3, .3), (-.9, 1.9, 1.0))): m.boule(x, y, z, .07, .07, .07, ('#ffe28a', '#c79aff', '#8fe0ff')[i], seg=6, lat=4, lum=.9, anim='balance', axe='z', pivot=(x * .8, y + .5, z), angle=14, vitesse=.6)
@bat('tour-defis', 'Tour des défis (bâtiment)')
def _(m):
    tour(m, '#e8dcc8', '#d8584a', '#b8483e', textoit='tuiles-rondes')
    for s in (-1, 1): m.boite(s * .5, 1.62, .96, .15, .34, .02, '#d8584a', tex='tricot', rep=2, rot=(0, s * 26, 0)); m.boule(s * .5, 1.7, 1.0, .07, .07, .03, '#f2c14e', seg=8, lat=5); m.drapeau(s * 1.05, 2.75, .3, '#f2c14e', .6)
@bat('tour-metal', 'Tour de métal (bâtiment)')
def _(m):
    m.tube(0, .12, 0, 1.3, .24, '#c4beb4', seg=16, tex='pierre-taille'); m.tube(0, 1.26, 0, 1.0, 2.1, '#a8c0cc', seg=16, bas=1.06, haut=.94, tex='tole')
    for y in (.3, 1.2, 2.2): m.tube(0, y, 0, 1.09, .09, '#e0a45e', seg=16)
    m.tube(0, 2.5, 0, 1.1, .5, '#bcd2dc', seg=16, tex='tole'); m.tube(0, 2.52, 0, 1.115, .2, '#ffe6a0', seg=16, lum=.6); m.boule(0, 2.74, 0, 1.14, .62, 1.14, '#6fa0b4', seg=16, lat=10, role='toit')
    m.tube(0, 3.55, 0, .03, .5, FONCE, seg=6); m.boule(0, 3.84, 0, .08, .08, .08, '#ff7a5a', seg=8, lat=6, lum=.8); A = dict(anim='tourne', axe='y', pivot=(0, 3.4, 0), vitesse=50); m.boule(.3, 3.42, 0, .1, .26, .26, '#fff3dc', seg=10, lat=6, **A); m.boite(.14, 3.4, 0, .16, .025, .025, FONCE, **A)
    m.porte(0, .18, 1.0, col='#e08a4a', cadre='#d4e0e6', tex='tole')
    for a in (-55, 55): t = math.radians(a); m.fenetre(1.02 * math.sin(t), .8, 1.02 * math.cos(t), .16, .16, a=a, ronde=True, cadre='#e0a45e'); m.fenetre(.98 * math.sin(t), 1.68, .98 * math.cos(t), .13, .13, a=a, ronde=True, cadre='#e0a45e')
    m.tube(1.12, .55, .7, .11, .9, '#e0a45e', seg=8); m.boule(1.12, 1.0, .7, .11, .11, .11, '#e0a45e', seg=8, lat=5); m.tube(-1.1, 1.0, .6, .1, 1.7, '#8a9aa4', seg=8); m.boule(-1.1, 1.92, .6, .09, .09, .09, '#f4efe8', anim='fumee'); m.enseigne(0, 1.26, 1.02)
@bat('chateau', 'Château (bâtiment)')
def _(m):
    m.boite(0, .1, 0, 1.4, .1, 1.3, PIERRE, tex='pierres-rondes'); m.murs(1.0, .9, .16, 1.75, '#efe6da', tex='pierre-taille'); m.boite(0, 1.78, 0, 1.06, .06, .96, '#e0d2bc')
    for i in range(5): m.boite(-.8 + i * .4, 1.92, .88, .11, .1, .1, '#efe6da')
    for sx in (-1, 1):
        for sz in (-1, 1):
            h = 2.1 if sz > 0 else 2.4; m.tube(sx * 1.05, h / 2 + .1, sz * .88, .36, h, '#f6eee2', seg=12, bas=1.08, tex='pierre-taille'); m.tube(sx * 1.05, h + .1, sz * .88, .43, .12, '#e0d2bc', seg=12, bas=.85)
            m.toitrond([(.48, h + .16), (.32, h + .42), (.03, h + 1.0)], '#7f9ae0', tex='ardoises', boule='#f2c14e', x=sx * 1.05, z=sz * .88, seg=12, rep=1.2)
        m.fenetre(sx * 1.05, 1.45, 1.23, .1, .15, cadre='#fff3dc', croix=False, rideau=False); m.fenetre(sx * 1.05, .75, 1.26, .1, .13, croix=False, rideau=False); m.drapeau(sx * 1.05, 3.06, .88, '#ff8a9c', .36)
        m.boite(sx * .5, 1.25, .92, .13, .32, .015, '#ff8a9c', tex='tricot', rep=2); m.boule(sx * .5, 1.32, .94, .06, .06, .02, '#f2c14e', seg=8, lat=5)
    m.murs(.56, .5, 1.75, 2.6, '#f6eee2', tex='pierre-taille'); m.toitrond([(.86, 2.56), (.58, 2.86), (.05, 3.6)], '#7f9ae0', tex='ardoises', boule='#f2c14e', rep=1); m.fenetre(0, 2.2, .5, .14, .17)
    m.porte(0, .16, .92, w=.36, h=.96, col='#a8703e', cadre='#d8c8ae'); m.enseigne(0, 1.68, .98); m.plus['guirlande'] = [[-.7, 1.72, .98, .7, 1.72, .98]]
@bat('chapelle', 'Chapelle (bâtiment)')
def _(m):
    W, D = .98, 1.08; m.socle(W, D, .2); m.murs(W, D, .18, 1.36, '#f6efe4', tex='crepi', coin='#dccdb4'); yf = m.toit(1.3, 1.24, 1.22, '#7f9ec8', tex='ardoises', sens='z', pignon=('#f6efe4', 'crepi', W, .24), guirlande=True)
    m.boite(0, 2.1, .72, .36, .74, .36, '#fbf5ea', tex='crepi'); m.boite(0, 2.42, .72, .42, .04, .42, CREME); m.boite(0, 2.68, 1.07, .2, .17, .03, '#6b5a4a'); m.toitrond([(.62, 2.92), (.4, 3.22), (.03, 3.95)], '#7f9ec8', tex='ardoises', boule='#f2c14e', z=.72, seg=12)
    m.tube(0, 2.67, 1.12, .13, .2, '#f2c14e', seg=10, bas=1.1, haut=.55, anim='balance', axe='z', pivot=(0, 2.84, 1.12), angle=16, vitesse=.8); m.tube(0, 1.72, 1.09, .24, .06, CREME, seg=16, rot=(90, 0, 0)); m.tube(0, 1.72, 1.12, .19, .04, '#ffffff', seg=16, rot=(90, 0, 0), tex='vitrail', rep=2.6, lum=.5)
    m.porte(0, .16, D, col='#a8703e', w=.34, h=.94)
    for s in (-1, 1):
        m.fenetre(s * .7, .78, D, .12, .2, rideau=False)
        for z in (-.5, .3): m.fenetre(s * W, .8, z, .15, .22, a=s * 90, rideau=False)
    m.buisson(-1.12, 1.2, fleurs=('#ffffff', '#ffd45e')); m.buisson(1.12, 1.2, .15, fleurs=('#ffffff', '#ffd45e')); m.enseigne(.0, 1.26, D + .04)
@bat('temple', 'Temple (bâtiment)')
def _(m):
    for i in range(3): m.boite(0, .06 + i * .11, 0, 1.45 - i * .1, .06, 1.42 - i * .12, '#efe4cc', tex='pierre-taille', rep=1)
    m.murs(.98, .8, .32, 1.55, '#f8efdc', tex='pierre-taille')
    for x in (-1.08, -.56, .56, 1.08):
        m.tube(x, .92, 1.0, .13, 1.12, '#fff8ea', seg=10, bas=1.1, haut=.9); m.boite(x, .37, 1.0, .18, .05, .18, '#f2c14e'); m.boite(x, 1.5, 1.0, .18, .05, .18, '#f2c14e')
    for s in (-1, 1):
        for z in (.2, -.7): m.tube(s * 1.12, .92, z, .13, 1.12, '#fff8ea', seg=10, bas=1.1, haut=.9)
    m.boite(0, 1.62, .05, 1.34, .08, 1.18, '#efe4cc'); m.toit(1.3, 1.42, 1.68, '#e89a5a', sens='z', pentes=(30, 25, 20), pas=.56, rive='#f8efdc', pignon=('#f8efdc', 'crepi', 1.2, .16), guirlande=True)
    m.tube(0, 1.96, 1.18, .2, .06, '#f2c14e', seg=14, rot=(90, 0, 0), lum=.3); m.porte(0, .32, .8, col='#c88a4a', cadre='#f2c14e', h=.92)
    for s in (-1, 1): m.tube(s * .62, .5, 1.26, .12, .3, '#f2c14e', seg=8, bas=.6, haut=1.2); m.cone(s * .62, .78, 1.26, .1, .26, '#ffb04a', seg=8, lum=.9, anim='flamme')
    m.enseigne(0, 1.52, 1.18)
@bat('arene', 'Arène (bâtiment)')
def _(m):
    m.tube(0, .1, 0, 1.46, .2, PIERRE, seg=20, tex='pierres-rondes'); m.tube(0, .76, 0, 1.28, 1.2, '#f4e4c8', seg=20, bas=1.04, tex='pierre-taille'); m.tube(0, 1.4, 0, 1.42, .14, '#e8b44e', seg=20, bas=.95)
    for i in range(10):
        a = math.radians(36 * i + 18); s, c = math.sin(a), math.cos(a); m.tube(1.32 * s, .74, 1.32 * c, .1, 1.18, '#fff6e6', seg=8, bas=1.15)
        if c > -.2 and abs(s) > .5: m.fenetre(1.3 * math.sin(a + .314), .8, 1.3 * math.cos(a + .314), .14, .2, a=math.degrees(a + .314), rideau=False)
    m.tube(0, 1.62, 0, 1.18, .34, '#f4e4c8', seg=20, tex='pierre-taille'); m.toitrond([(1.4, 1.74), (1.0, 2.0), (.56, 2.34), (.3, 2.5)], '#e0604e', seg=20, rep=.8); m.tube(0, 2.62, 0, .3, .24, '#fff6e6', seg=12); m.toitrond([(.42, 2.72), (.2, 2.92), (.02, 3.14)], '#e8b44e', seg=12, boule='#fff3dc', rep=1.4)
    m.boite(0, .7, 1.28, .62, .62, .16, '#fff6e6', tex='pierre-taille'); m.prisme(0, 1.44, 1.3, .74, .2, .2, '#e0604e', role='toit'); m.porte(0, .16, 1.42, w=.38, h=.94, col='#c8503e', cadre='#e8b44e', seuil=False)
    m.boite(0, .06, 1.52, .6, .06, .14, PIERRE, tex='pierre-taille')
    for s in (-1, 1): m.boite(s * .98, .86, 1.03, .16, .38, .02, '#e0604e', rot=(0, s * 43, 0), tex='tricot', rep=2); m.drapeau(s * 1.12, 1.46, .72, '#e0604e', .8); m.boule(s * 1.02, .98, 1.08, .07, .07, .03, '#f2c14e', seg=8, lat=5)
    m.enseigne(0, 1.86, 1.44); m.plus['guirlande'] = [[-1.2, 1.7, .72, -.4, 1.7, 1.34], [.4, 1.7, 1.34, 1.2, 1.7, .72]]
@bat('serre', 'Serre (bâtiment)')
def _(m):
    W, D = 1.24, 1.04; m.socle(W, D, .36, '#d99a78', 'briques-douces'); m.boite(0, .8, 0, W - .02, .46, D - .02, '#cdeedd', lum=.25)
    for x in (-1.24, -.62, .62, 1.24): m.boite(x, .8, D, .035, .46, .03, '#ffffff'); m.boite(x, .8, -D, .035, .46, .03, '#ffffff')
    for s in (-1, 1):
        for z in (-1.04, -.35, .35, 1.04): m.boite(s * W, .8, z, .03, .46, .035, '#ffffff')
        m.boite(s * W, 1.26, 0, .04, .035, D + .03, '#ffffff'); m.boite(s * W, .82, 0, .03, .02, D, '#ffffff')
    m.boite(0, 1.26, D, W + .03, .035, .04, '#ffffff'); m.boite(0, .82, D, W, .02, .03, '#ffffff')
    p, _p = m.profil(1.2, 1.26, (30, 46, 62), .5)               # la verrière bombée
    for c in (0, 180):
        with m.lieu(a=c):
            for (d0, h0), (d1, h1) in zip(p, p[1:]):
                t = math.degrees(math.atan2(h0 - h1, d1 - d0)); lo = math.hypot(d1 - d0, h0 - h1) / 2; m.boite(0, (h0 + h1) / 2, (d0 + d1) / 2, W + .02, .015, lo, '#c4ead6', rot=(t, 0, 0), lum=.25, role='toit')
                for x in (-1.24, -.62, 0, .62, 1.24): m.boite(x, (h0 + h1) / 2 + .015, (d0 + d1) / 2, .03, .03, lo + .02, '#ffffff', rot=(t, 0, 0))
                m.boite(0, h1 + .01, d1, W + .03, .025, .03, '#ffffff')
    m.tube(0, p[0][1] + .03, 0, .07, 2 * W + .14, '#ffffff', seg=8, rot=(0, 0, 90))
    ap = p[0][1]
    for (d0, h0), (d1, h1) in zip(p, p[1:]):
        for s in (-1, 1): m.boite(s * (W - .03), (h1 + 1.2) / 2, 0, .012, (h1 - 1.2) / 2 + .02, d1 - .02, '#cdeedd', lum=.25); m.boite(s * (W - .03), (h0 + h1) / 2, 0, .012, (h0 - h1) / 2, (d0 + d1) / 2 - .02, '#cdeedd', lum=.25)
    m.porte(0, .12, D, col='#7fbf8a', cadre='#ffffff', h=.9); 
    for i, (x, c) in enumerate(((-1.0, '#ff8fa8'), (-.74, '#ffd45e'), (.76, '#c79aff'), (1.02, '#ff9a6a'))): m.boule(x, .52, D + .03, .13, .15, .05, '#6fae5c', seg=7, lat=5); m.boule(x, .64 + .05 * (i % 2), D + .06, .06, .06, .04, c, seg=7, lat=5)
    for s in (-1, 1): m.boite(s * .95, .1, 1.26, .3, .1, .12, BOIS, tex='planches', rep=2); [m.boule(s * .95 + (i - 1) * .18, .25, 1.26, .1, .11, .09, ('#7fb865', '#ff8fa8', '#8fc46f')[i], seg=6, lat=5) for i in range(3)]
    m.enseigne(0, 1.32, D + .06); m.plus['guirlande'] = [[-1.24, 1.22, 1.22, 1.24, 1.22, 1.22]]
@bat('bateau', 'Bateau (bâtiment)')
def _(m):
    for i, (w, y, l) in enumerate(((.82, .16, 1.1), (.98, .4, 1.22), (1.08, .62, 1.3))):
        m.boite(0, y, -.02, l - .3, .13, w * .9, ('#8a5a3a', '#b9814e', '#fff3dc')[i], tex='planches', rep=1); [m.tube(s * (l - .32), y, -.02, .42 + i * .02, .26, ('#8a5a3a', '#b9814e', '#fff3dc')[i], seg=12, rz=w * .9, tex='planches') for s in (-1, 1)]
    m.boite(0, .74, -.02, 1.3, .03, .9, BOIS, tex='planches'); 
    with m.lieu(0, 0, 0):
        m.boite(0, 1.0, .02, .9, .42, .72, '#fff6ea', tex='bardage'); m.boite(0, .5, .86, .5, .5, .1, '#fff6ea', tex='bardage'); m.toit(1.04, .98, 1.4, '#5f9ec8', pentes=(30, 24), pas=.52, pignon=('#fff6ea', 'bardage', .72, .16), guirlande=True)
    m.porte(0, .08, .96, col='#ef7a64', h=.92)
    for s in (-1, 1): m.fenetre(s * .66, 1.06, .74, .13, .13, ronde=True, cadre='#e0a45e'); m.fenetre(s * .9, 1.06, 0, .14, .14, a=s * 90, ronde=True, cadre='#e0a45e'); m.tube(s * .82, .62, .98, .17, .08, '#ff8a6a', seg=12, rot=(90, 0, 0)); m.tube(s * .82, .62, .985, .09, .085, '#fff3dc', seg=12, rot=(90, 0, 0))
    m.tube(-.3, 2.4, -.1, .05, 1.6, BOIS2, seg=8); m.boite(.22, 2.42, -.1, .46, .46, .015, '#fff6e4', tex='rideau', anim='balance', axe='y', pivot=(-.3, 2.4, -.1), angle=9, vitesse=.5); m.drapeau(-.3, 2.95, -.1, '#ef7a64', .4)
    m.tube(.66, 1.95, -.2, .13, .5, '#ef7a64', seg=10); m.tube(.66, 2.17, -.2, .14, .1, '#fff3dc', seg=10); m.boule(.66, 2.26, -.2, .1, .1, .1, '#f4efe8', anim='fumee'); m.enseigne(0, 1.42, .94)
@bat('usine', 'Usine (bâtiment)')
def _(m):
    W, D = 1.3, 1.0; m.socle(W, D, .2, '#c4beb4', 'pierre-taille'); m.murs(W, D, .18, 1.3, '#dc9072', tex='briques-douces', rep=1.2, coin='#f0dcc0'); m.boite(0, 1.3, 0, W + .06, .05, D + .06, CREME)
    for i in range(3):               # le toit en dents de scie, vitré
        x = -.86 + i * .86; m.prisme(x, 1.56, 0, .43, .22, D + .02, '#8aa0a8', tex='tole', role='toit'); m.boite(x - .23, 1.57, 0, .2, .015, D - .1, '#ffe6a0', rot=(0, 0, 46), lum=.6)
    for x, y in ((-.95, 2.7), (.95, 2.4)): m.tube(x, y / 2 + .55, -.55, .17, y - 1.0, '#c97a5e', seg=12, bas=1.2, haut=.9, tex='briques-douces', rep=1.5); m.tube(x, y + .04, -.55, .2, .1, CREME, seg=12); m.boule(x, y + .14, -.55, .13, .13, .13, '#efeae2', anim='fumee')
    m.porte(-.5, .14, D, col='#5f8a9a', ronde=False, w=.34, h=.86, tex='tole', cadre='#f0dcc0'); m.fenetre(.55, .74, D, .42, .24, rideau=False, cadre='#f0dcc0'); m.lanterne(.0, .9, D)
    for s in (-1, 1): m.fenetre(s * W, .74, 0, .4, .24, a=s * 90, rideau=False, cadre='#f0dcc0')
    A = dict(anim='tourne', axe='z', pivot=(.0, 1.62, D + .1), vitesse=26); m.tube(0, 1.62, D + .1, .24, .07, '#e0a45e', seg=14, rot=(90, 0, 0), **A); m.tube(0, 1.62, D + .12, .09, .09, FONCE, seg=10, rot=(90, 0, 0), **A)
    for i in range(8): a = math.radians(45 * i); m.boite(.27 * math.cos(a), 1.62 + .27 * math.sin(a), D + .1, .05, .045, .033, '#e0a45e', rot=(0, 0, 45 * i), **A)
    m.tube(1.2, .4, 1.14, .14, .6, '#8ab0a8', seg=10, tex='tole'); m.boule(1.2, .7, 1.14, .14, .1, .14, '#8ab0a8', seg=10, lat=5); m.enseigne(-.5, 1.28, D + .08); m.plus['guirlande'] = [[-1.36, 1.26, 1.06, 1.36, 1.26, 1.06]]
@bat('entrepot', 'Entrepôt (bâtiment)')
def _(m):
    W, D = 1.2, 1.04; m.socle(W, D, .16, '#c4beb4', 'pierre-taille'); m.murs(W, D, .14, 1.34, '#c8705a', tex='bardage', coin=CREME, r=.07); m.toit(1.32, 1.36, 1.24, '#9aa8b0', sens='z', tex='tole', pentes=(24, 40, 52), pas=.6, nez=False, pignon=('#c8705a', 'bardage', W, .22), guirlande=True)
    m.boite(0, .6, D + .01, .5, .5, .012, LUEUR, lum=.45); m.boite(0, 1.13, D + .06, 1.1, .035, .035, FONCE)
    for s in (-1, 1):
        A = dict(anim='coulisse', axe='x', angle=s * 44, rayon=2.3); m.boite(s * .25, .6, D + .05, .25, .5, .025, '#e8b070', tex='planches', rep=1.4, **A); m.boite(s * .25, .6, D + .08, .03, .52, .012, CREME, rot=(0, 0, s * 26), **A)
        for y in (.14, 1.06): m.boite(s * .25, y, D + .08, .25, .035, .012, CREME, **A)
        m.boite(s * .54, .6, D + .03, .045, .52, .05, CREME); m.fenetre(s * .88, .78, D, .14, .15, rideau=False); m.fenetre(s * W, .8, 0, .24, .17, a=s * 90, rideau=False)
    m.fenetre(0, 1.68, 1.1, .17, .17, ronde=True)
    for x, y, z, r in ((1.16, .15, 1.2, .15), (.9, .13, 1.26, .13), (1.1, .42, 1.18, .12)): m.boite(x, y, z, r, r, r, '#d0985c', tex='planches', rep=2, rot=(0, x * 20, 0))
    m.tonneau(-1.15, 1.2); m.enseigne(0, 1.34, D + .06)
@bat('gare', 'Gare (bâtiment)')
def _(m):
    W, D = 1.32, .86; m.socle(W, D + .1, .16, '#d8ccb8', 'pierre-taille'); m.murs(W, D, .14, 1.3, '#e0987a', tex='briques-douces', rep=1.2, coin='#f6e8d0'); m.boite(0, 1.24, 0, W + .04, .05, D + .04, '#f6e8d0'); yf = m.toit(1.46, 1.14, 1.26, '#6f9a94', tex='ardoises', pignon=('#e0987a', 'briques-douces', D, .16), guirlande=True)
    m.boite(0, 1.7, .3, .4, .75, .62, '#f6e8d0', tex='crepi'); m.boite(0, 2.42, .3, .46, .04, .68, CREME); 
    with m.lieu(0, 0, .3): m.toit(.78, .62, 2.44, '#6f9a94', tex='ardoises', sens='z', pentes=(50, 36), pas=.42, pignon=('#f6e8d0', 'crepi', .4, .14))
    m.tube(0, 2.06, .92, .29, .08, BOIS2, seg=18, rot=(90, 0, 0)); m.tube(0, 2.06, .94, .245, .08, '#fffaf0', seg=18, rot=(90, 0, 0), lum=.3)
    for i in range(12): a = math.radians(30 * i); m.boite(.2 * math.sin(a), 2.06 + .2 * math.cos(a), .985, .01, .022 if i % 3 else .034, .004, FONCE, rot=(0, 0, -30 * i))
    m.boite(0, 2.11, .994, .017, .075, .006, FONCE, anim='heures', axe='z', pivot=(0, 2.06, .994)); m.boite(0, 2.135, 1.003, .012, .105, .006, '#c8503e', anim='minutes', axe='z', pivot=(0, 2.06, 1.0)); m.boule(0, 2.06, 1.005, .024, .024, .012, '#f2c14e', seg=8, lat=4)
    m.porte(0, .14, .94, col='#5f8a80', cadre='#f6e8d0', w=.34, h=.92)
    m.boite(0, 1.2, 1.18, 1.38, .035, .34, '#6f9a94', rot=(10, 0, 0), tex='tole', role='toit')
    for x in (-1.26, -.56, .56, 1.26): m.tube(x, .6, 1.42, .04, 1.1, FONCE, seg=8); m.tube(x, .1, 1.42, .07, .12, FONCE, seg=8)
    for s in (-1, 1): m.fenetre(s * .84, .7, D, .24, .24, rideau=False, cadre='#f6e8d0'); m.fenetre(s * W, .74, 0, .24, .22, a=s * 90, cadre='#f6e8d0'); m.boite(s * .88, .28, 1.12, .3, .025, .1, BOIS, tex='planches', rep=2); m.boite(s * .88, .44, 1.03, .3, .08, .02, BOIS, tex='planches', rep=2); [m.boite(s * .88 + q * .24, .15, 1.12, .02, .12, .09, FONCE) for q in (-1, 1)]
    m.enseigne(0, 1.16, 1.5)


# ------------------------------------------------------------------------------------------------ les enseignes
ENSEIGNES = [('boutique', 'Boutique'), ('nid', 'Nid douillet'), ('arene', 'Arène'), ('labo', 'Laboratoire'), ('auberge', 'Auberge'), ('the', 'Maison de thé'), ('jeux', 'Salle de jeux'), ('cartes', 'Club des Cartes'), ('serre', 'Serre'), ('gare', 'Gare'), ('maison', 'Maison')]
def enseigne(m, nom):
    """accrochée au point « enseigne » du bâtiment : une potence et un panneau de bois qui se balance"""
    m.boite(0, 0, 0, .3, .028, .028, FONCE, tex='bois-doux'); m.boite(0, .0, -.08, .03, .03, .1, FONCE)
    for s in (-1, 1): m.boule(s * .3, 0, 0, .042, .042, .042, '#f2c14e', seg=8, lat=5)
    A = dict(anim='balance', axe='x', pivot=(0, 0, 0), angle=7, vitesse=.7)
    for s in (-1, 1): m.boite(s * .19, -.07, 0, .01, .06, .01, FONCE, **A)
    m.boite(0, -.37, 0, .26, .26, .026, '#ffffff', tex='enseigne-' + nom, rep=1.923, **A)
    for s in (-1, 1):
        m.tube(s * .265, -.37, 0, .036, .53, BOIS2, seg=8, **A); m.tube(0, -.37 + s * .265, 0, .036, .53, BOIS2, seg=8, rot=(0, 0, 90), **A)
        for t in (-1, 1): m.boule(s * .265, -.37 + t * .265, 0, .05, .05, .05, BOIS2, seg=8, lat=5, **A)


def ecrire(noms):
    from modeles_ecrire import poser, ecrire_json, lire_json
    ch = os.path.join(RACINE, 'contenu', 'decors3d.json'); j = lire_json(ch); n = 0
    for nom, (titre, f) in BATS.items():
        if noms and nom not in noms: continue
        m = Modele(); f(m); n += 1; print('%-20s %3d formes' % (nom, len(m.formes)))
        poser(j, 'decors', 'nom', {'nom': nom, 'titre': titre, 'batiment': True, 'seulJSON': True, **m.plus, 'formes': m.formes})
    for nom, titre in ENSEIGNES:
        if noms and 'enseigne-' + nom not in noms and 'enseignes' not in noms: continue
        m = Modele(); enseigne(m, nom); n += 1
        poser(j, 'decors', 'nom', {'nom': 'enseigne-' + nom, 'titre': 'Enseigne : ' + titre, 'seulJSON': True, 'traversable': True, 'formes': m.formes})
    ecrire_json(ch, j); print(n, 'modèle(s) écrit(s)')


if __name__ == '__main__':
    noms, sys.argv = sys.argv[1:], sys.argv[:1]        # (serveur3d.py, importé par modeles_ecrire.py, lit aussi ses arguments)
    ecrire(noms)
