#!/usr/bin/env python3
"""Le domaine de chaque joueur (demande de steve, 2026-12-23 : « je ne veux pas avoir le village des joueurs et la ferme, c'est doublon »).

Écrit deux cartes :
  - contenu/cartes/ferme.json : le domaine (l'identifiant « ferme » reste : les plantes, arbres et ruches des sauvegardes y sont rangés).
    La ferme d'avant garde ses places et ses numéros ; s'y ajoutent l'enclos des Animones, la boîte aux lettres, l'établi, un coin libre
    et le reste du potager (celui des terrains du village). « pieces » : ce qui se déplace d'un bloc (source/domaine.h) ;
  - contenu/cartes/village-joueurs.json : une rue avec les 15 maisons et leurs portails.
« plan » : la version du plan ; une carte gardée sur le NAS avec un plan plus ancien est remplacée (serveur3d.py, CARTES_REFAITES).

  python3 tools/domaine3d.py          écrit ce qui manque (une carte déjà à ce plan n'est pas touchée)
  python3 tools/domaine3d.py --neuf   refait les deux cartes
À relancer après tools/convertir_cartes.py (qui remet le Village des Joueurs d'Animone 2D)."""
import json
import os
import sys

RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'contenu')
PLAN = 2
DX = -20            # la place du village (serre, bassin, chantiers) : 88 cases de large avant, 48 maintenant


def lire(ch):
    with open(os.path.join(RACINE, ch), encoding='utf-8') as f:
        return json.load(f)


def ecrire(ch, j, indent=1):
    with open(os.path.join(RACINE, ch), 'w', encoding='utf-8') as f:
        f.write(json.dumps(j, ensure_ascii=False, indent=indent) + '\n')
    print(ch, 'écrit')


def liste_decors(dec):
    return [{'type': t, 'x': x, 'y': y} for (x, y), t in sorted(dec.items(), key=lambda q: (q[0][1], q[0][0]))]


BLOQUE = ('arbre', 'arbre-fleuri', 'arbre-fruitier', 'buisson', 'buisson-fleuri', 'barriere-blanche', 'haie-fleurie', 'haie', 'charrette', 'puits', 'banc', 'lampadaire')


def props(dec):
    return {t: ({'bloque': 1} if t in BLOQUE else {}) for t in sorted(set(dec.values()))}


# ------------------------------------------------------------------------------------------------ le domaine
def domaine():
    avant = lire('cartes/ferme.json')
    if avant.get('plan', 0) >= PLAN and '--neuf' not in sys.argv:
        return
    L, H = 40, 25
    sol = [['.'] * L for _ in range(H)]; dec = {}; pieces = []

    def s(x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                sol[y][x] = c

    def d(t, *cases):
        for c in cases:
            dec[c] = t

    def piece(id, nom, x, y, l, h, **k):
        pieces.append(dict({'id': id, 'nom': nom, 'x': x, 'y': y, 'l': l, 'h': h}, **k))

    def enclos(x0, y0, x1, y1, porte):
        d('barriere-blanche', *[(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)
                                if (x in (x0, x1) or y in (y0, y1)) and (x, y) != porte])
    d('arbre', *[(x, y) for x in range(L) for y in range(H) if (x in (0, L - 1) or y in (0, H - 1)) and (x, y) != (13, 0)])
    # les chemins (le joueur les repeint comme il veut)
    s(13, 0, 13, 13, '='); s(5, 6, 31, 6, '='); s(6, 5, 6, 6, '='); s(19, 5, 19, 6, '='); s(3, 10, 13, 10, '='); s(13, 13, 14, 13, '=')
    s(26, 6, 26, 11, '='); s(13, 13, 13, 18, '='); s(9, 17, 13, 17, '=')
    s(3, 14, 6, 16, '~'); sol[14][3] = sol[16][6] = '.'
    for x, y in ((8, 14), (9, 15), (10, 14), (8, 16), (2, 13), (3, 13), (21, 6), (22, 6), (23, 11), (17, 13), (29, 18), (33, 20), (30, 22), (20, 21), (36, 17)):
        sol[y][x] = ','
    piece('maison', 'La maison', 5, 2, 3, 4); piece('grange', 'La grange', 18, 2, 3, 4, deco=True)
    piece('mare', 'La mare', 3, 14, 4, 3, sol=True, deco=True)
    enclos(14, 14, 24, 18, (14, 16)); piece('enclos-ferme', "L'enclos des animaux", 14, 14, 11, 5)
    enclos(27, 8, 37, 14, (27, 11)); piece('enclos-animones', "L'enclos des Animones", 27, 8, 11, 7)
    # le potager : les 30 parcelles de la ferme (mêmes numéros), puis 24 de plus pour celles des terrains du village
    parc = []; n = 0
    for k, (x0, y0) in enumerate(((4, 8), (7, 8), (10, 8), (4, 11), (7, 11), (4, 18), (7, 18), (10, 18), (4, 21))):
        piece('potager-%d' % (k + 1), 'Potager, carré %d' % (k + 1), x0, y0, 3, 2)
        for y in (y0, y0 + 1):
            for x in range(x0, x0 + 3):
                n += 1; parc.append({'id': n, 'x': x, 'y': y, 'terrain': 0, 'rang': n})
    d('buisson', (3, 5), (9, 5), (22, 5), (1, 8), (1, 12), (37, 17)); d('fleurs-roses', (4, 6), (2, 9), (12, 5), (33, 6)); d('fleurs-jaunes', (9, 13), (11, 15), (16, 6), (2, 14), (28, 16))
    d('fleurs-bleues', (7, 15), (12, 14), (23, 6), (35, 5)); d('charrette', (22, 3)); d('puits', (11, 4)); d('banc', (33, 4)); d('lampadaire', (25, 5), (12, 13))
    d('arbre-fruitier', (36, 21), (28, 21)); d('arbre-fleuri', (36, 3))
    vieux = {h.get('id'): h for h in avant['habitants'] if h.get('id')}

    def o(nom, x, y, id, **k):
        return dict({'nom': nom, 'x': x, 'y': y}, **k, id=id)
    leonie = dict(vieux[10], x=15, y=5)
    hab = [o('Panneau', 12, 2, 9, panneau=True, texte=['Ce domaine'], domaine=True), leonie,
           o('Boîte aux lettres', 8, 5, 8, boite=True, domaine=True), o('Établi', 30, 4, 7, atelier='etabli', domaine=True),
           o('Tableau de la ferme', 11, 7, 11, ferme='tableau'), o('Cabane des aidants', 9, 7, 12, ferme='aides'), o('Panier de récolte', 12, 11, 13, ferme='panier'),
           o('Stand du concours', 16, 5, 14, ferme='concours'), o('Épouvantail', 3, 7, 15, ferme='epouvantail'), o('Mangeoire', 16, 16, 16, ferme='mangeoire')]
    k = 20
    for x, y in ((16, 9), (18, 9), (20, 9), (16, 12), (18, 12), (20, 12)):
        hab.append(o('Verger', x, y, k, ferme='arbre')); k += 1
    for x, y in ((23, 8), (23, 10), (23, 12)):
        hab.append(o('Ruche', x, y, k, ferme='ruche')); k += 1
    j = {'nom': 'Mon domaine', 'plan': PLAN, 'largeur': L, 'hauteur': H, 'sol': [''.join(r) for r in sol],
         'hauteurs': [''.join('0' if sol[y][x] == '~' else '2' if (x in (0, L - 1) or y in (0, H - 1)) and (x, y) != (13, 0) else '1' for x in range(L)) for y in range(H)],
         'decor': liste_decors(dec), 'decors': props(dec),
         'maisons': [{'type': 'maison', 'x': 6, 'y': 3, 'joueur': True}, {'type': 'grange', 'x': 19, 'y': 3}], 'entrees': [], 'habitants': hab,
         'passages': [{'x': 13, 'y': 0, 'carte': 'village-joueurs', 'vx': 24, 'vy': 5}, {'x': 6, 'y': 5, 'carte': 'ma-maison', 'vx': 3, 'vy': 5}],
         'ambiance': 'jour', 'taux': 0, 'rencontres': [], 'depart': [13, 2], 'meteo': 'beau:65, pluie:35', 'parcelles': parc,
         'enclos': [{'id': 40, 'x': 14, 'y': 16, 'terrain': 0, 'x0': 15, 'y0': 15, 'x1': 23, 'y1': 17},
                    {'id': 41, 'x': 27, 'y': 11, 'terrain': 0, 'x0': 28, 'y0': 9, 'x1': 36, 'y1': 13, 'animones': True}],
         'pieces': pieces, 'seul3d': True}
    verifier(j); ecrire('cartes/ferme.json', j)


def verifier(j):
    """deux pièces ne se recouvrent pas, et rien d'autre n'est posé sur elles (un objet seul est une pièce d'une case)"""
    pris = {}
    for p in j['pieces']:
        for x in range(p['x'], p['x'] + p['l']):
            for y in range(p['y'], p['y'] + p['h']):
                assert (x, y) not in pris, (p['id'], pris.get((x, y)), x, y)
                pris[(x, y)] = p['id']
    seuls = set()
    for q in j['decor'] + j['habitants']:
        c = (int(q['x']), int(q['y']))
        if c in pris:
            continue
        assert c not in seuls, ('deux objets', q, c)
        seuls.add(c)


# ------------------------------------------------------------------------------------------------ la rue du village
def village():
    v = lire('cartes/village-joueurs.json')
    if v.get('plan', 0) >= PLAN and '--neuf' not in sys.argv:
        return
    L, H = 48, 32; deja = v.get('plan', 0) >= PLAN; dx = 0 if deja else DX
    sol = [['.'] * L for _ in range(H)]; dec = {}
    for y in range(7):                                   # la place d'avant : la serre, le bassin, le portail
        for x in range(L):
            c = v['sol'][y][x - dx] if x - dx < len(v['sol'][y]) else '.'
            sol[y][x] = c if 1 <= y else '.'
    for x in range(1, L - 1):
        sol[6][x] = sol[7][x] = 'P'
    for o in v['decor']:
        if 1 <= o['y'] < 6 and 0 < o['x'] + dx < L - 1 and o['type'] != 'arbre' and o['type'] != 'arbre-fleuri':
            dec[(o['x'] + dx, o['y'])] = o['type']
    for x in range(L):
        for y in range(H):
            if (x in (0, L - 1) or y in (0, H - 1)) and (x, y) != (24, 0):
                dec[(x, y)] = 'arbre-fleuri' if (x + y) % 3 == 0 else 'arbre'
    sol[0][24] = 'P'
    hab = []
    for h in v['habitants']:
        if h.get('terrain'):
            continue
        if h['nom'] == 'Hortense':
            h['texte'] = ['Bienvenue au Village des Joueurs !', 'Derrière chaque portail, il y a le domaine d\'un joueur : sa maison, son potager, son verger et ses deux enclos.',
                          'Va lire le panneau d\'une maison libre pour la choisir. Chez toi, tout se réaménage : Menu, puis Décorer !']
        hab.append(dict(h, x=h['x'] + dx))
    maisons = [dict(m, x=m['x'] + dx) for m in v['maisons'] if m['type'] == 'serre']
    passages = [dict(p, x=p['x'] + dx) for p in v['passages'] if not p.get('terrain')]
    TYPES = ('maison', 'maison-verte', 'chalet', 'cabane', 'maison-sable')
    fond = ('arbre-fruitier', 'tournesols', 'buisson-fleuri', 'fleurs-jaunes', 'fleurs-roses')
    for t in range(15):
        c, r = t % 5, t // 5; x, y = 2 + 9 * c, 9 + 7 * r; n = t + 1
        maisons.append({'type': TYPES[c], 'x': x + 1, 'y': y + 1})
        for k in range(3, 8):                             # la haie, avec le portail
            if k != 5:
                dec[(x + k, y + 2)] = 'haie-fleurie'
        dec[(x + 5, y + 2)] = 'arche-fleurie'; sol[y + 2][x + 5] = '='; sol[y + 1][x + 5] = '='; sol[y][x + 5] = '='
        for k, q in ((3, 0), (4, 1), (6, 1), (7, 0)):      # derrière la haie, on devine le domaine
            dec[(x + k, y + q)] = fond[(t + k) % len(fond)]
        sol[y + 3][x + 1] = '='; sol[y + 3][x + 5] = '='
        dec[(x + 8, y + 3)] = 'lampadaire' if c % 2 else 'fleurs-bleues'
        hab += [{'nom': 'Boîte aux lettres', 'x': x + 2, 'y': y + 3, 'boite': True, 'terrain': n, 'id': 100 + 10 * n},
                {'nom': 'Panneau', 'x': x + 4, 'y': y + 3, 'panneau': True, 'texte': ['Domaine %d' % n], 'terrain': n, 'id': 101 + 10 * n}]
        passages += [{'x': x + 1, 'y': y + 3, 'carte': 'ma-maison', 'vx': 3, 'vy': 5, 'terrain': n},
                     {'x': x + 5, 'y': y + 2, 'carte': 'ferme', 'vx': 13, 'vy': 1, 'terrain': n}]
    for r in range(3):
        for x in range(1, L - 1):
            sol[13 + 7 * r][x] = sol[14 + 7 * r][x] = 'P'
    for y in range(6, 29):
        sol[y][1] = 'P'; sol[y][L - 2] = 'P'
        for x in (1, L - 2):
            dec.pop((x, y), None)
    niv = [''.join('0' if sol[y][x] == '~' else '1' for x in range(L)) for y in range(H)]
    v.update({'plan': PLAN, 'largeur': L, 'hauteur': H, 'sol': [''.join(r) for r in sol], 'hauteurs': niv, 'decor': liste_decors(dec),
              'decors': dict({k: q for k, q in v['decors'].items() if k in dec.values()}, **{k: q for k, q in props(dec).items() if k not in v['decors']}),
              'maisons': maisons, 'habitants': hab, 'passages': passages, 'depart': [24.0, 5.0], 'parcelles': [], 'enclos': []})
    ecrire('cartes/village-joueurs.json', v)


def autour():
    """tout ce qui montrait une case de l'ancienne place du village (une seule fois : elles sont relues d'abord)"""
    for carte in ('village-sakura', 'serre-du-village'):
        ch = 'cartes/%s.json' % carte; j = lire(ch); ch2 = 0
        for p in j['passages']:
            if p['carte'] == 'village-joueurs' and p['vx'] >= 40:
                p['vx'] += DX; ch2 = 1
        if ch2:
            ecrire(ch, j)
    c = lire('chantiers3d.json'); ch2 = 0
    for k, q in c.items():
        if isinstance(q, dict) and q.get('carte') == 'village-joueurs' and max([q['x']] + [f['x'] for f in q['fini']]) + DX >= 0 and k in ('jardin-partage', 'grande-fete') and q['x'] in (55, 31) and not q.get('plan'):
            q['x'] += DX; q['plan'] = PLAN; ch2 = 1
            for f in q['fini']:
                f['x'] += DX
    if ch2:
        ecrire('chantiers3d.json', c)
    m = lire('monde.json'); ch2 = 0
    for z in m['zones']:
        if z['carte'] == 'village-joueurs' and z.get('arrivee', [0])[0] == 44:
            z['arrivee'][0] += DX; ch2 = 1
        if z['carte'] == 'ferme' and z.get('parent') != 'village-joueurs':
            for k in list(z):
                if k not in ('carte', 'region'):
                    del z[k]
            z.update({'x': 0, 'y': 0, 'icone': 'maison', 'parent': 'village-joueurs'}); ch2 = 1
    if ch2:
        ecrire('monde.json', m)
    l = lire('cartes/liste.json')
    for q in l:
        if q['id'] == 'ferme' and q['nom'] != 'Mon domaine':
            q['nom'] = 'Mon domaine'
            with open(os.path.join(RACINE, 'cartes/liste.json'), 'w', encoding='utf-8') as f:
                f.write(json.dumps(l, ensure_ascii=False, indent=1))


if __name__ == '__main__':
    domaine(); village(); autour()
