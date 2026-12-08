"""Le générateur 3D des Animones (lot 2) : un modèle en formes simples à partir du « dessin » d'Animone 2D
(corps, tête, oreilles, queue, yeux, bouche, motif, accessoire, ailes, pattes, 4 couleurs, échelle : les paramètres du
générateur d'Animones de l'atelier). Utilisé par tools/modeles.py.

    modele, famille = depuisDessin(dessin)     # les formes (même format que MODELES dans modeles.py) et le squelette
    dessin = dessinDevine(fiche, image)        # pour un Animone dessiné à la main (sans « dessin ») : couleurs de son image

Le modèle regarde vers +z, mesure environ 1 de haut ; les os sont devinés par tools/gen_animone3d.py d'après la place des
formes (tête : la plus haute grosse sphère ; queue : derrière ; pattes : en bas ; bras ou ailes : sur les côtés).
"""
import math, random, re


def S(pos, taille, couleur, rot=None, miroir=False, lumineux=False, forme='sphere', os=None):
    d = {'forme': forme, 'pos': [round(v, 3) for v in pos], 'taille': [round(v, 3) for v in taille], 'couleur': couleur}
    if rot: d['rot'] = [round(v, 1) for v in rot]
    if miroir: d['miroir'] = True
    if lumineux: d['lumineux'] = True
    if os: d['os'] = os
    return d


def melange(a, b, k):
    """une couleur entre a et b (k = 0 : a, 1 : b)"""
    ca = [int(a[i:i + 2], 16) for i in (1, 3, 5)]; cb = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return '#' + ''.join('%02x' % round(x + (y - x) * k) for x, y in zip(ca, cb))


def depuisDessin(d):
    R = random.Random(d.get('graine', 1))
    P, Sd, A, I = d.get('principale', '#9fd8ff'), d.get('secondaire', '#ffffff'), d.get('accent', '#ffd23f'), d.get('iris', '#6b5bd6')
    fonce = melange(P, '#000000', .45)
    corps, tete, pattes, ailes = d.get('corps', 'rond'), d.get('tete', 'non') == 'oui', d.get('pattes', 'petites'), d.get('ailes', 'aucune')
    long_ = corps == 'long'
    famille = 'quadrupede' if long_ and pattes != 'aucune' else 'oiseau' if ailes in ('plumes', 'papillon', 'chauve') else 'bipede'
    f = []
    # ---- le corps : (centre, rayons) ----
    sol = .1 if pattes in ('petites', 'griffes', 'roues') else .22 if pattes == 'longues' else 0
    if corps == 'rond': c, r = [0, sol + .34, 0], [.34, .34, .32]
    elif corps == 'poire': c, r = [0, sol + .32, 0], [.36, .3, .33]
    elif corps == 'large': c, r = [0, sol + .3, 0], [.44, .3, .36]
    elif corps == 'goutte': c, r = [0, sol + .32, 0], [.32, .32, .3]
    elif corps == 'long': c, r = [0, sol + .3, -.02], [.26, .24, .44]
    else: c, r = [0, sol + .36, 0], [.27, .36, .25]                    # haricot
    f.append(S(c, r, P))
    if corps == 'poire': f.append(S([0, c[1] + .3, c[2]], [.25, .22, .24], P))
    if corps == 'goutte': f.append(S([0, c[1] + .36, c[2] - .02], [.2, .3, .2], P, rot=[-12, 0, 0], forme='cone'))
    if corps == 'haricot': f[-1]['rot'] = [0, 0, 8]
    haut = c[1] + r[1]
    # ---- la tête : une sphère au-dessus (ou devant pour un corps long), sinon le visage est sur le corps ----
    if tete or long_:
        hr = .26 if not long_ else .24
        h = [0, haut + hr * .55, c[2] + .05] if not long_ else [0, c[1] + .26, c[2] + r[2] * .85]
        f.append(S(h, [hr, hr * .95, hr * .92], P))
    else:
        hr = min(r[0], r[1]); h = [0, c[1] + (.12 if corps != 'goutte' else .06), c[2]]
        hr = hr * .95
    hx, hy, hz = h
    zf = hz + hr * .86                                        # la face avant
    tetePos = lambda dx, dy, dz=0: [hx + dx, hy + dy, zf + dz]
    # ---- motif ----
    m = d.get('motif', 'aucun')
    if m == 'ventre': f.append(S([0, c[1] - .03, c[2] + r[2] * .55], [r[0] * .7, r[1] * .75, r[2] * .5], Sd))
    elif m == 'taches':
        for i in range(5):
            a = R.uniform(-1.2, 1.2); b = R.uniform(-.3, .7)
            f.append(S([round(r[0] * .92 * math.sin(a), 3), c[1] + r[1] * b * .8, c[2] + r[2] * .92 * math.cos(a) * (1 if i % 2 else -1)], [.07, .07, .03], Sd))
    elif m == 'etoiles':
        for i in range(4): f.append(S([R.uniform(-.2, .2), c[1] + R.uniform(-.1, .2), c[2] + r[2] * .97], [.035, .035, .02], A, lumineux=True))
    elif m == 'plaques':
        for i in range(3): f.append(S([0, c[1] + r[1] * (.55 - i * .25), c[2] - r[2] * .8], [.14, .05, .1], Sd, rot=[-30 + i * 20, 0, 0], forme='boite'))
    elif m == 'pointe':
        for i in range(3): f.append(S([0, c[1] + r[1] * (.8 - i * .3), c[2] - r[2] * (.55 + i * .15)], [.06, .14, .06], Sd, rot=[-40 - i * 15, 0, 0], forme='cone'))
    elif m == 'rayures':
        for i in range(3): f.append(S([0, c[1] + r[1] * (-.45 + i * .4), c[2]], [r[0] * 1.02, .035, r[2] * 1.02], Sd))
    elif m == 'brume':
        for i in range(4): f.append(S([R.uniform(-.3, .3), sol + .06, R.uniform(-.3, .3)], [.14, .07, .14], melange(Sd, '#ffffff', .4)))
    elif m == 'circuit':
        for i in range(3): f.append(S([R.uniform(-.15, .15), c[1] + R.uniform(-.15, .15), c[2] + r[2] * .98], [.09, .012, .01], A, lumineux=True, forme='boite'))
    elif m == 'fissures':
        for i in range(3): f.append(S([R.uniform(-.2, .2), c[1] + R.uniform(-.2, .1), c[2] + r[2] * .97], [.012, .08, .01], melange(P, '#000000', .6), rot=[0, 0, R.uniform(-40, 40)], forme='boite'))
    # ---- les yeux ----
    y = d.get('yeux', 'ronds'); ex, ey, ez = hr * .36, hr * .12, -hr * .12
    oeil = tetePos(ex, ey, ez)
    if y in ('ronds', 'o'):
        f.append(S(oeil, [.06, .07, .04], '#ffffff' if y == 'o' else '#1d1612', miroir=True))
        f.append(S([oeil[0] + .012, oeil[1] + .025, oeil[2] + .03], [.018, .018, .015], '#1d1612' if y == 'o' else '#ffffff', miroir=True))
    elif y in ('brillants', 'lueur', 'colere'):
        f.append(S(oeil, [.07, .08, .04], '#ffffff', miroir=True))
        f.append(S([oeil[0], oeil[1] - .005, oeil[2] + .02], [.05, .06, .03], I, miroir=True, lumineux=(y == 'lueur')))
        f.append(S([oeil[0] + .015, oeil[1] + .03, oeil[2] + .045], [.017, .017, .012], '#ffffff', miroir=True))
        if y == 'colere': f.append(S([oeil[0], oeil[1] + .09, oeil[2] + .01], [.07, .015, .02], '#2a1d16', rot=[0, 0, -22], miroir=True, forme='boite'))
    elif y == 'fentes': f.append(S(oeil, [.02, .07, .03], '#1d1612', miroir=True)); f.append(S([oeil[0], oeil[1], oeil[2] - .005], [.06, .07, .03], I, miroir=True))
    elif y in ('joyeux', 'endormis'):
        f.append(S(oeil, [.055, .014, .02], '#1d1612', rot=[0, 0, -15 if y == 'joyeux' else 0], miroir=True, forme='boite'))
        if y == 'joyeux': f.append(S([oeil[0] - .04, oeil[1], oeil[2]], [.03, .014, .02], '#1d1612', rot=[0, 0, 30], miroir=True, forme='boite'))
    elif y == 'etoiles':
        f.append(S(oeil, [.06, .07, .035], '#1d1612', miroir=True))
        f.append(S([oeil[0], oeil[1], oeil[2] + .03], [.03, .03, .01], A, rot=[0, 0, 45], miroir=True, lumineux=True, forme='boite'))
    elif y == 'visiere': f.append(S(tetePos(0, ey, ez), [hr * .72, .05, .05], A, lumineux=True, forme='boite'))
    # ---- la bouche ----
    b = d.get('bouche', 'sourire'); bp = tetePos(0, -hr * .2, -hr * .06)
    if b == 'sourire': f.append(S(bp, [.05, .018, .02], '#5a2a2a', forme='boite'))
    elif b == 'chat': f.append(S([bp[0] + .025, bp[1], bp[2]], [.028, .02, .02], '#5a2a2a', miroir=True))
    elif b == 'dent': f.append(S(bp, [.045, .018, .02], '#5a2a2a', forme='boite')); f.append(S([.015, bp[1] - .025, bp[2] + .005], [.014, .018, .01], '#ffffff', forme='boite'))
    elif b == 'crocs': f.append(S(bp, [.05, .016, .02], '#5a2a2a', forme='boite')); f.append(S([.03, bp[1] - .035, bp[2] + .005], [.014, .04, .014], '#ffffff', rot=[180, 0, 0], miroir=True, forme='cone'))
    elif b == 'o': f.append(S(bp, [.03, .03, .02], '#5a2a2a'))
    elif b == 'couture': f.append(S(bp, [.06, .008, .01], '#3a2a2a', forme='boite'))
    elif b == 'grille': f.append(S(bp, [.06, .025, .02], '#7a8290', forme='boite'))
    # ---- les oreilles ----
    o = d.get('oreilles', 'aucune'); ot = [hx + hr * .55, hy + hr * .78, hz]
    if o == 'pointues': f.append(S(ot, [.06, .18, .06], P, rot=[0, 0, -20], miroir=True, forme='cone'))
    elif o in ('chat', 'renard'):
        k = 1.4 if o == 'renard' else 1
        f.append(S(ot, [.09 * k, .14 * k, .06], P, rot=[0, 0, -18], miroir=True, forme='cone'))
        f.append(S([ot[0], ot[1] - .01, ot[2] + .02], [.05 * k, .09 * k, .03], Sd, rot=[0, 0, -18], miroir=True, forme='cone'))
    elif o == 'ours': f.append(S([ot[0] - .02, ot[1] - .02, ot[2]], [.08, .08, .05], P, miroir=True)); f.append(S([ot[0] - .02, ot[1] - .02, ot[2] + .03], [.045, .045, .02], Sd, miroir=True))
    elif o == 'lapin': f.append(S([ot[0] - .06, ot[1] + .14, ot[2] - .02], [.06, .2, .04], P, rot=[0, 0, -8], miroir=True)); f.append(S([ot[0] - .06, ot[1] + .14, ot[2] + .01], [.03, .14, .02], Sd, rot=[0, 0, -8], miroir=True))
    elif o == 'antennes': f.append(S([ot[0] - .08, ot[1] + .08, ot[2]], [.012, .18, .012], fonce, rot=[0, 0, -20], miroir=True, forme='cylindre')); f.append(S([ot[0] - .04, ot[1] + .18, ot[2]], [.04, .04, .04], A, miroir=True, lumineux=True))
    elif o == 'cornes': f.append(S([0, hy + hr * .95, hz + .05], [.05, .16, .05], A, rot=[15, 0, 0], forme='cone'))
    elif o == 'cornes2': f.append(S([ot[0] - .06, ot[1] + .02, ot[2]], [.045, .16, .045], A, rot=[0, 0, -25], miroir=True, forme='cone'))
    elif o == 'plumes':
        for k in range(3): f.append(S([0, hy + hr * .85, hz - .05 - k * .06], [.03, .16 - k * .03, .03], A, rot=[-25 - k * 15, 0, 0], forme='cone'))
    elif o == 'nageoires': f.append(S([hx + hr * .95, hy, hz - .02], [.03, .1, .08], Sd, rot=[0, 0, -30], miroir=True))
    elif o == 'ailerons': f.append(S([0, hy + hr * .9, hz - .08], [.02, .12, .1], Sd, rot=[-20, 0, 0], forme='boite'))
    # ---- la queue (derrière : z <= -0.24, os « queue ») ----
    q = d.get('queue', 'aucune'); qz = c[2] - r[2] * .9; qy = c[1] - r[1] * .2
    if q == 'renard': f.append(S([0, qy + .12, qz - .12], [.12, .26, .12], P, rot=[-50, 0, 0])); f.append(S([0, qy + .28, qz - .26], [.07, .1, .07], Sd, rot=[-50, 0, 0]))
    elif q == 'ronde': f.append(S([0, qy, qz - .05], [.1, .1, .1], Sd))
    elif q == 'spirale':
        for k in range(5): f.append(S([0, qy + .05 + k * .05, qz - .06 - k * .05 + (k > 2) * .05 * (k - 2)], [.05 - k * .005] * 3, P))
    elif q == 'poisson': f.append(S([0, qy, qz - .1], [.04, .14, .12], Sd, rot=[90, 0, 0], forme='cone'))
    elif q == 'flamme': f.append(S([0, qy + .12, qz - .08], [.09, .26, .09], A, rot=[-30, 0, 0], lumineux=True, forme='cone'))
    elif q == 'pointe': f.append(S([0, qy, qz - .1], [.05, .25, .05], P, rot=[-100, 0, 0], forme='cone'))
    elif q in ('cable', 'chaine'):
        for k in range(4): f.append(S([0, qy - .02 + k * .03, qz - .05 - k * .07], [.035] * 3, fonce if q == 'cable' else '#9aa6b8'))
        f.append(S([0, qy + .1, qz - .33], [.05, .05, .05], A, lumineux=(q == 'cable')))
    elif q == 'eclair':
        for k in range(3): f.append(S([0, qy + .06 + k * .08, qz - .08 - k * .05], [.02, .06, .02], A, rot=[0, 0, 40 if k % 2 else -40], lumineux=True, forme='boite'))
    # ---- l'accessoire (sur la tête) ----
    a = d.get('accessoire', 'aucun'); top = [0, hy + hr * .93, hz]
    if a == 'couronne':
        f.append(S([0, top[1] + .02, hz], [.12, .05, .12], A, forme='cylindre'))
        for k in range(3): f.append(S([.07 * (k - 1), top[1] + .08, hz + .06], [.025, .06, .025], A, forme='cone'))
    elif a == 'pointes':
        for k in range(3): f.append(S([.08 * (k - 1), top[1] + .03, hz - .02], [.04, .12, .04], Sd, rot=[0, 0, 20 * (1 - k)], forme='cone'))
    elif a == 'cristaux':
        for k in range(3): f.append(S([.07 * (k - 1), top[1] + .04, hz - .03 * k], [.04, .14 - .03 * abs(k - 1), .04], A, rot=[0, 0, 18 * (1 - k)], lumineux=True, forme='cone'))
    elif a == 'feuille': f.append(S([0, top[1] + .06, hz], [.02, .08, .02], '#3f8a35', forme='cylindre')); f.append(S([.06, top[1] + .13, hz], [.09, .03, .05], '#5aa83a', rot=[0, 0, 25]))
    elif a == 'fleur':
        for k in range(5):
            an = k * 2 * math.pi / 5
            f.append(S([.08 + math.cos(an) * .05, top[1] + .02 + math.sin(an) * .05, hz + .04], [.035, .035, .015], Sd))
        f.append(S([.08, top[1] + .02, hz + .05], [.025, .025, .015], A))
    elif a == 'feufollet': f.append(S([hr + .18, hy + .15, hz], [.07, .07, .07], A, lumineux=True, os='tete'))
    elif a == 'antenne': f.append(S([0, top[1] + .08, hz], [.012, .16, .012], fonce, forme='cylindre')); f.append(S([0, top[1] + .17, hz], [.04, .04, .04], A, lumineux=True))
    elif a == 'flamme': f.append(S([0, top[1] + .1, hz - .02], [.08, .22, .08], A, lumineux=True, forme='cone')); f.append(S([.06, top[1] + .06, hz - .02], [.05, .14, .05], A, rot=[0, 0, -30], lumineux=True, miroir=True, forme='cone'))
    elif a == 'nuage':
        for k in range(3): f.append(S([.07 * (k - 1), top[1] + .05 + (k == 1) * .03, hz - .02], [.08, .06, .07], '#ffffff'))
    elif a == 'casque': f.append(S([0, hy + hr * .3, hz - .01], [hr * 1.06, hr * .8, hr * 1.04], A)); f[-1]['pos'][1] = round(hy + hr * .32, 3)
    elif a == 'engrenage':
        f.append(S([.1, top[1] + .02, hz], [.07, .03, .07], '#9aa6b8', rot=[90, 0, 0], forme='cylindre'))
        for k in range(4): f.append(S([.1, top[1] + .02, hz], [.1, .02, .015], '#9aa6b8', rot=[0, 0, 45 * k], forme='boite'))
    elif a == 'noeud': f.append(S([.08, top[1] - .01, hz + .02], [.06, .04, .03], A, rot=[0, 0, 20], miroir=True)); f.append(S([0, top[1] - .01, hz + .03], [.025, .025, .02], A))
    elif a == 'boulons': f.append(S([hr * .98, hy, hz], [.03, .025, .025], '#8a8f9a', rot=[0, 0, 90], miroir=True, forme='cylindre'))
    elif a == 'coquillage': f.append(S([0, c[1] + .05, c[2] - r[2] * .85], [.16, .2, .16], Sd, rot=[-60, 0, 0], forme='cone'))
    elif a == 'champignon': f.append(S([0, top[1] + .04, hz], [hr * .9, .1, hr * .9], A)); f.append(S([.06, top[1] + .1, hz + .08], [.03, .015, .03], '#ffffff'))
    # ---- les ailes (sur les côtés : os « aile ») ----
    w = ailes; wy = c[1] + r[1] * .3; wx = r[0] * .95
    if w == 'plumes': f.append(S([wx + .08, wy, c[2] - .05], [.08, .2, .16], Sd, rot=[0, 0, 30], miroir=True))
    elif w == 'papillon':
        f.append(S([wx + .14, wy + .1, c[2] - .1], [.18, .16, .02], A, rot=[0, 30, 25], miroir=True))
        f.append(S([wx + .1, wy - .08, c[2] - .1], [.11, .1, .02], Sd, rot=[0, 30, -15], miroir=True))
    elif w == 'chauve': f.append(S([wx + .16, wy + .06, c[2] - .05], [.06, .22, .2], fonce, rot=[0, 90, 60], miroir=True, forme='cone'))
    elif w == 'metal': f.append(S([wx + .12, wy, c[2] - .05], [.12, .02, .1], '#9aa6b8', rot=[0, 0, 25], miroir=True, forme='boite'))
    elif w == 'lambeaux':
        for k in range(2): f.append(S([wx + .1, wy - k * .1, c[2] - .1], [.12, .015, .06], fonce, rot=[0, 0, 20 + k * 20], miroir=True, forme='boite'))
    # ---- les pattes ----
    if long_ and pattes != 'aucune':     # quatre pattes (y < 0,22, avant et arrière)
        lh = sol + .14
        for zz in (c[2] + r[2] * .55, c[2] - r[2] * .55):
            if pattes == 'roues': f.append(S([r[0] * .8, .1, zz], [.1, .06, .1], '#3a3a40', rot=[0, 0, 90], miroir=True, forme='cylindre'))
            else: f.append(S([r[0] * .55, lh / 2, zz], [.06, lh, .06], P, miroir=True, forme='cylindre')); f.append(S([r[0] * .55, .03, zz + .03], [.07, .04, .09], fonce, miroir=True))
    else:
        if pattes in ('petites', 'griffes'):
            f.append(S([r[0] * .45, .06, c[2] + .06], [.09, .06, .12], fonce, miroir=True))
            if pattes == 'griffes':
                for k in range(2): f.append(S([r[0] * .45 + (k - .5) * .05, .04, c[2] + .17], [.012, .04, .012], '#f4f0e8', rot=[90, 0, 0], miroir=True, forme='cone'))
        elif pattes == 'longues': f.append(S([r[0] * .45, sol / 2 + .02, c[2]], [.05, sol + .04, .05], P, miroir=True, forme='cylindre')); f.append(S([r[0] * .45, .03, c[2] + .04], [.07, .04, .09], fonce, miroir=True))
        elif pattes == 'roues': f.append(S([r[0] * .75, .1, c[2]], [.1, .06, .1], '#3a3a40', rot=[0, 0, 90], miroir=True, forme='cylindre'))
        if famille == 'bipede' and pattes != 'aucune':   # deux petits bras sur les côtés
            f.append(S([r[0] * .95, c[1] - .02, c[2] + .06], [.07, .1, .07], P, rot=[0, 0, 30], miroir=True))
    return f, famille


# ---- deviner un dessin pour un Animone dessiné à la main (sans « dessin ») ----
MOTS = [  # (motif dans l'id, réglages)
    ('renard', {'oreilles': 'renard', 'queue': 'renard', 'corps': 'long', 'pattes': 'petites', 'tete': 'oui'}),
    ('chat|matou|chaton', {'oreilles': 'chat', 'bouche': 'chat', 'queue': 'pointe'}),
    ('ours', {'oreilles': 'ours', 'corps': 'large', 'tete': 'oui', 'pattes': 'griffes'}),
    ('outre', {'oreilles': 'ours', 'queue': 'ronde', 'motif': 'ventre', 'tete': 'oui'}),
    ('mouton|laindoux', {'accessoire': 'nuage', 'motif': 'brume', 'corps': 'large'}),
    ('plum|piou|mouet|albatros|aero|chauve', {'ailes': 'plumes', 'oreilles': 'plumes'}),
    ('chauve', {'ailes': 'chauve', 'oreilles': 'pointues'}),
    ('anguill', {'corps': 'long', 'pattes': 'aucune', 'queue': 'poisson', 'oreilles': 'nageoires'}),
    ('crab', {'corps': 'large', 'pattes': 'griffes', 'yeux': 'ronds'}),
    ('cristal|gemm', {'accessoire': 'cristaux', 'motif': 'plaques'}),
    ('fleur|bourgeon|flora|bouquet', {'accessoire': 'fleur'}),
    ('nuag|arcanciel', {'accessoire': 'nuage', 'corps': 'rond'}),
    ('lun', {'motif': 'etoiles', 'oreilles': 'lapin'}),
    ('lampion|luciol', {'accessoire': 'feufollet', 'oreilles': 'antennes'}),
    ('flocon|blizzard|givr', {'accessoire': 'cristaux'}),
    ('goutte|ondine|cascade|maremo|nacre', {'corps': 'goutte', 'motif': 'ventre'}),
    ('champ', {'accessoire': 'champignon'}),
    ('mouss', {'accessoire': 'feuille'}),
    ('caill|rocai|galet|montagn|fumerol', {'corps': 'large', 'motif': 'fissures', 'yeux': 'colere'}),
    ('foudr|electr|eclair', {'queue': 'eclair', 'oreilles': 'pointues'}),
    ('coquill', {'accessoire': 'coquillage'}),
    ('braise|pyr|solar', {'queue': 'flamme', 'accessoire': 'flamme'}),
]


def couleursImage(chemin):
    """les couleurs d'une image d'Animone : principale, secondaire, accent (les plus fréquentes, assez différentes)"""
    try:
        from PIL import Image
        im = Image.open(chemin).convert('RGBA').resize((48, 48))
    except Exception:
        return None
    compte = {}
    for r, g, b, a in im.getdata():
        if a < 200 or max(r, g, b) < 40: continue                      # le fond et le contour
        k = (r // 24 * 24, g // 24 * 24, b // 24 * 24); compte[k] = compte.get(k, 0) + 1
    choix = []
    for k, _ in sorted(compte.items(), key=lambda kv: -kv[1]):
        if all(sum(abs(k[i] - c[i]) for i in range(3)) > 90 for c in choix): choix.append(k)
        if len(choix) == 3: break
    return ['#%02x%02x%02x' % tuple(min(255, v + 12) for v in c) for c in choix] if choix else None


def dessinDevine(fiche, image, couleursTypes):
    R = random.Random(fiche['id'])
    d = {'corps': R.choice(['rond', 'poire', 'haricot']), 'tete': R.choice(['oui', 'non']), 'oreilles': 'aucune', 'queue': 'aucune',
         'yeux': R.choice(['ronds', 'brillants']), 'bouche': 'sourire', 'motif': 'ventre', 'accessoire': 'aucun', 'ailes': 'aucune',
         'pattes': 'petites', 'iris': '#6b5bd6', 'graine': R.randrange(10 ** 9), 'echelle': .98}
    for motif, reglages in MOTS:
        if re.search(motif, fiche['id']): d.update(reglages)
    cs = couleursImage(image) or []
    types = [couleursTypes.get(t, '#9fd8ff') for t in fiche.get('types', [])]
    d['principale'] = cs[0] if cs else types[0] if types else '#9fd8ff'
    d['secondaire'] = cs[1] if len(cs) > 1 else '#ffffff'
    d['accent'] = cs[2] if len(cs) > 2 else (types[1] if len(types) > 1 else '#ffd23f')
    return d
