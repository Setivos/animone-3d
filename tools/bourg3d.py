#!/usr/bin/env python3
"""Le grand Bourg-Trèfle (demande de steve, 2026-12-24 : « rends la ville plus grande et mieux disposée entre le portail du raid, la zone de jeu et le
monde peinture, je veux plus d'espace »).

Écrit contenu/cartes/bourg-trefle.json et bourg-trefle-fete.json (le même village, fleuri, une fois la Ligue gagnée) : 50 x 38 cases au lieu de 34 x 22.
  - au nord, la grande rue : la gare, le laboratoire, le musée, la maison de Mamie Rose, le Club des Cartes, puis le jardin des peintres (le tableau géant) ;
  - au milieu, l'étang et sa promenade, la boutique à l'ouest, le Nid Douillet et le quartier des habitants à l'est ;
  - au sud, la place du raid, et à l'ouest la place de l'arche (la Place des Jeux).
Les habitants, leurs répliques et leurs numéros restent ceux des cartes d'avant : seules leurs places changent (HABITANTS).
Le script déplace aussi tout ce qui montre une case du village : jeux3d, duel3d, musee3d, quetes3d, craft3d, evenements3d, saisons3d, chantiers3d, vie3d, et les
passages des autres cartes.

« plan » : la version du plan. « deplace » : où est passée chaque case de l'ancien plan ([x0, y0, x1, y1, dx, dy], la première ligne qui va) ; le serveur du NAS
s'en sert pour les fichiers changés là-bas (cartes_refaites de serveur3d.py) : il garde ce que steve avait ajouté, à sa nouvelle place.

  python3 tools/bourg3d.py          écrit ce qui manque (une carte déjà à ce plan n'est pas touchée)
  python3 tools/bourg3d.py --neuf   refait les deux cartes
À relancer après tools/convertir_cartes.py et tools/vie3d.py (qui remettent le village d'Animone 2D)."""
import glob
import json
import os
import re
import sys

RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'contenu')
sys.path.insert(0, os.path.join(RACINE, '..', 'serveur', 'atelier3d'))
from plans import deplacer_case, deplacer_lieux    # noqa: E402  (les mêmes calculs que sur le NAS)

PLAN = 2
VILLE = 'bourg-trefle'
L, H = 50, 38
# ------------------------------------------------------------------------------------------------ d'une case d'avant à sa nouvelle case
point = lambda x, y, X, Y: [x, y, x, y, X - x, Y - y]
DEPLACE = [
    point(17, 6, 45, 4), point(17, 7, 45, 5), point(17, 8, 22, 8), point(18, 8, 46, 7), point(18, 9, 23, 10),          # le tableau géant et sa peintre
    point(7, 16, 24, 26), point(7, 19, 9, 30), point(7, 18, 9, 29), point(4, 19, 4, 21), point(10, 18, 23, 7),          # le raid, l'arche, l'école, Lili
    point(9, 14, 28, 21), point(9, 12, 17, 21), point(17, 17, 14, 16), point(11, 13, 22, 19), point(13, 13, 27, 20),    # Colombe, l'hôte des fêtes, les commandes, Eloi, Émile
    point(3, 6, 5, 11), point(17, 14, 31, 17), point(3, 17, 8, 17), point(11, 1, 26, 2),                                # les panneaux
    point(10, 2, 24, 2), point(11, 2, 25, 2),
    point(12, 8, 22, 20), point(16, 12, 30, 21), point(7, 15, 14, 23), point(12, 4, 27, 9), point(3, 12, 4, 16),        # les décors des fêtes
    point(8, 12, 20, 21), point(16, 15, 30, 22), point(16, 4, 36, 9), point(7, 4, 11, 9),
    [10, 0, 11, 4, 14, 0], [0, 0, 6, 6, 3, 5], [0, 7, 4, 11, 0, 2], [7, 0, 9, 4, 8, 5], [7, 5, 8, 5, 8, 5],
    [12, 0, 16, 6, 18, 5], [17, 0, 21, 7, 21, 5], [16, 9, 21, 14, 15, 4], [5, 5, 16, 12, 14, 6], [0, 12, 6, 17, 6, 1],
    [12, 15, 20, 20, 21, 14], [22, 0, 40, 21, 15, 10], [0, 18, 11, 21, 2, 11], [7, 13, 21, 17, 14, 6]]

# ------------------------------------------------------------------------------------------------ les bâtiments (leur milieu ; la porte est deux cases plus bas)
MAISONS = [('laboratoire', 7, 8, 'laboratoire', 4, 6), ('maison', 32, 8, 'maison-rose', 3, 5), ('nid-douillet', 33, 15, 'nid-douillet', 3, 6), ('maison-verte', 10, 15, 'boutique', 4, 5),
           ('maison-colombages', 40, 14, 'chez-bourg-trefle-lili', 3, 4), ('chaumiere-ronde', 40, 23, 'chez-bourg-trefle-archiviste-eloi', 3, 4), ('maison', 45, 14, 'chez-bourg-trefle-facteur-emile', 3, 4)]
PASSAGES = [{'x': 24, 'y': 0, 'carte': 'route-1', 'vx': 7, 'vy': 28}, {'x': 25, 'y': 0, 'carte': 'route-1', 'vx': 8, 'vy': 28}, {'x': 0, 'y': 11, 'carte': 'ranch', 'vx': 12, 'vy': 6}]
MUSEE, CLUB = (16, 8), (39, 8)                    # posés par le jeu (musee3d.json, duel3d.json) : leur place reste libre ici
RAID, ARCHE, TABLEAU, PLACE = (24, 26), (9, 30), (45, 4), (42, 19)
HABITANTS = {4: (27, 14), 5: (23, 7), 10: (24, 2), 11: (25, 2), 19: (41, 29), 20: (41, 33), 21: (41, 31), 29: (27, 16), 30: RAID, 31: (22, 19), 32: (27, 20), 33: (26, 9)}
PANNEAUX = [('Sentier', (26, 2)), ('Laboratoire', (5, 11)), ('Nid Douillet', (31, 17)), ('Boutique', (8, 17))]
PANNEAUX_NEUFS = [(1001, 18, 10, ['Le Musée du village.', 'Poissons et insectes : Célestin prête le filet, à l\'intérieur.']),
                  (1002, 22, 21, ['Au sud : la place du raid.', 'À l\'ouest, au bout du chemin : l\'arche de la Place des Jeux.']),
                  (1003, 43, 10, ['Le jardin des peintres.', 'Le grand tableau mène au Val d\'Aquarelle.']),
                  (1004, 36, 18, ['Le quartier des habitants.', 'Le marché s\'y installe le dimanche.'])]
BLOQUE = ('arbre', 'arbre-fleuri', 'arbre-fruitier', 'cerisier', 'buisson', 'buisson-fleuri', 'barriere', 'barriere-blanche', 'haie-fleurie', 'banc', 'lampadaire', 'panneau', 'boite-aux-lettres',
          'pot-de-fleurs', 'puits', 'fontaine', 'mat-fanions', 'pot-de-peinture', 'souche', 'botte-paille', 'charrette', 'lanterne-pierre', 'arche-fleurie')


def lire(ch):
    with open(os.path.join(RACINE, ch), encoding='utf-8') as f:
        return json.load(f)


def ecrire(ch, j, indent=1):
    with open(os.path.join(RACINE, ch), 'w', encoding='utf-8') as f:
        f.write(json.dumps(j, ensure_ascii=False, indent=indent) + '\n')
    print(ch, 'écrit')


def dessiner(fete):
    """le sol, les hauteurs et les décors ; rend aussi « chemins » = ce qui doit rester libre"""
    sol = [['.'] * L for _ in range(H)]; dec = {}

    def s(x0, y0, x1, y1, c='='):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                sol[y][x] = c

    def rond(cx, cy, r, c='P'):
        for y in range(H):
            for x in range(L):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                    sol[y][x] = c

    def d(t, *cases):
        for c in cases:
            dec[c] = t
    # les rues : la grande rue du nord, l'avenue, la promenade de l'étang, la rue du bas
    s(0, 11, 45, 11); s(1, 12, 45, 12)
    s(24, 0, 25, 23)
    s(19, 11, 19, 19); s(29, 11, 29, 19); s(8, 18, 37, 19)
    s(20, 13, 28, 17, '.')
    for y, x0, x1 in ((13, 22, 25), (14, 21, 26), (15, 21, 26), (16, 22, 25)):
        s(x0, y, x1, y, '~')
    s(12, 4, 12, 10); s(9, 19, 9, 23)                    # de la gare à la rue, de la boutique à l'arche
    s(13, 27, 19, 27); s(29, 27, 36, 27); s(33, 17, 33, 17)
    s(6, 10, 8, 10); s(31, 10, 33, 10)                   # devant les portes
    # les places pavées
    s(3, 1, 12, 3, 'P')                                   # devant la gare
    s(14, 10, 18, 10, 'P'); s(37, 10, 41, 10, 'P'); s(9, 17, 11, 17, 'P'); s(32, 17, 34, 17, 'P')
    s(43, 5, 47, 9, 'P'); s(45, 10, 45, 10, 'P')          # le jardin des peintres
    rond(24, 27.5, 4.9)                                   # le raid
    s(5, 24, 13, 29, 'P'); s(6, 23, 12, 23, 'P'); s(9, 30, 9, 30, 'P')      # l'arche de la Place des Jeux
    s(15, 21, 19, 24, 'P'); s(17, 20, 17, 20)            # la petite place des fêtes
    s(20, 22, 23, 22)
    s(38, 17, 46, 21, 'P'); s(38, 26, 46, 26, 'P'); s(47, 19, 47, 26, 'P'); s(36, 26, 37, 27); s(40, 16, 40, 16, 'P'); s(45, 16, 45, 16, 'P'); s(40, 25, 40, 25, 'P')      # le quartier des habitants
    for x, y in ((38, 17), (46, 17), (38, 21), (46, 21)):
        sol[y][x] = '.'
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            sol[23 + b][45 + a] = 'P'                     # sous le kiosque
    for i, (x, y) in enumerate(((2, 2), (21, 4), (30, 3), (35, 5), (2, 9), (13, 14), (31, 21), (3, 27), (17, 31), (31, 31), (45, 31), (47, 28), (20, 35), (6, 35), (24, 35), (38, 35))):
        sol[y][x] = ','
    # la lisière
    for x in range(L):
        for y in range(H):
            if (x in (0, L - 1) or y in (0, H - 1)) and (x, y) not in ((24, 0), (25, 0), (0, 11)):
                d('arbre', (x, y))
    # la gare et la grande rue
    d('lampadaire', (13, 10), (22, 10), (27, 10), (35, 10), (2, 13), (18, 13), (30, 13))
    d('banc', (6, 4), (9, 4), (21, 9), (28, 9))
    d('pot-de-fleurs', (4, 4), (11, 4), (14, 9), (30, 10), (34, 10), (37, 9), (41, 9))
    d('fleurs-roses', (4, 7), (4, 8), (10, 7), (19, 7), (29, 7), (35, 8)); d('fleurs-jaunes', (4, 9), (10, 8), (19, 8), (29, 8), (36, 7))
    d('arbre-fleuri', (2, 6), (20, 5), (29, 3), (36, 3)); d('buisson-fleuri', (13, 6), (13, 8), (20, 8), (42, 8))
    d('arbre', (15, 3), (19, 2), (32, 3), (39, 3), (2, 8))
    d('touffe-de-fleurs', (22, 3), (27, 4), (22, 6), (27, 6))
    # l'étang
    d('nenuphar', (23, 15), (25, 13)); d('roseaux', (20, 13), (26, 17))
    d('banc', (22, 17), (24, 17)); d('lampadaire', (20, 17), (28, 13)); d('fleurs-roses', (20, 16)); d('fleurs-jaunes', (28, 17)); d('arbre-fleuri', (28, 15))
    # le jardin des peintres
    d('massif-violettes', (43, 3)); d('massif-azur', (42, 5)); d('massif-rouges', (47, 3)); d('massif-dorees', (48, 5))
    d('pot-de-peinture', (43, 5), (47, 5)); d('lampadaire', (43, 9)); d('banc', (47, 8)); d('arbre-fleuri', (42, 2), (48, 8)); d('fleurs-bleues', (42, 7), (48, 10))
    # la boutique, l'école de plein air
    d('pot-de-fleurs', (12, 17)); d('lampadaire', (16, 17), (11, 21)); d('fleurs-roses', (13, 15)); d('buisson', (7, 14), (15, 14))
    d('banc', (3, 23), (5, 23)); d('arbre-fruitier', (2, 19), (6, 17)); d('buisson-fleuri', (2, 22), (7, 21)); d('fleurs-bleues', (3, 20)); d('fleurs-jaunes', (6, 20)); d('arbre', (3, 14))
    # la petite place des fêtes
    d('banc', (15, 20), (19, 20)); d('buisson-fleuri', (14, 21), (14, 25), (20, 25)); d('mat-fanions', (15, 24), (19, 24)); d('fleurs-roses', (16, 25), (18, 25))
    # le quartier
    d('boite-aux-lettres', (41, 16), (46, 16), (41, 25)); d('pot-de-fleurs', (39, 16), (44, 16), (39, 25)); d('banc', (42, 16)); d('lampadaire', (43, 16), (43, 22), (36, 25)); d('kiosque-quartier', (45, 23))
    d('touffe-de-fleurs', (47, 22), (43, 24)); d('fleurs-roses', (43, 25), (47, 14)); d('fleurs-jaunes', (42, 14), (37, 23)); d('arbre', (37, 14), (48, 17)); d('buisson', (48, 21)); d('arbre-fleuri', (34, 22))
    d('banc', (35, 17)); d('fleurs-bleues', (35, 21), (32, 23)); d('arbre', (31, 24))
    # la place du raid : quatre lanternes, des massifs, deux bancs
    d('lampadaire', (19, 26), (29, 25)); d('lanterne-pierre', (21, 32), (27, 32)); d('buisson-fleuri', (19, 31), (29, 31)); d('fleurs-roses', (19, 24), (30, 30)); d('fleurs-jaunes', (30, 25), (18, 30))
    d('banc', (20, 23), (28, 23)); d('arbre-fleuri', (18, 34), (30, 34)); d('arbre', (15, 33), (31, 29))
    # l'arche de la Place des Jeux : une allée de fanions
    d('mat-fanions', (5, 24), (13, 24), (6, 29), (12, 29)); d('buisson-fleuri', (6, 31), (12, 31), (3, 25), (15, 29)); d('fleurs-jaunes', (7, 31), (11, 32)); d('fleurs-roses', (11, 31), (7, 32))
    d('lampadaire', (4, 28), (14, 26)); d('banc', (4, 26)); d('arbre', (2, 30), (4, 34), (13, 34)); d('arbre-fleuri', (2, 25)); d('touffe-de-fleurs', (16, 29), (9, 32))
    # l'enclos des hautes herbes, et la ruelle du coffre
    d('barriere', *[(x, 29) for x in range(33, 41)], *[(40, y) for y in range(30, 34)], *[(42, y) for y in range(29, 34)])
    d('hautes-herbes', *[(x, y) for y in range(30, 34) for x in range(33, 40)])
    d('arbre', (44, 29), (46, 32), (48, 30)); d('buisson', (44, 33), (35, 24))
    if fete:                                              # le village en fête : des fleurs partout, le long des rues
        fl = ('tournesols', 'fleurs-bleues', 'fleurs-jaunes', 'fleurs-roses')
        d('champi-lumineux', (20, 13), (28, 14), (23, 21), (26, 21))
        for y in range(1, H - 1):
            for x in range(1, L - 1):
                if sol[y][x] in '.,' and (x, y) not in dec and any(sol[b][a] in '=P' for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))) and (x * 5 + y * 3) % 7 == 0:
                    dec[(x, y)] = fl[(x + 2 * y) % 4]
                elif sol[y][x] == '.' and (x * 7 + y * 11) % 17 == 0:
                    sol[y][x] = 'h'
    garde = {}
    for x, y in [MUSEE, CLUB] + [(m[1], m[2]) for m in MAISONS]:      # rien sur un bâtiment ni devant sa porte
        for a in (-1, 0, 1):
            for b in range(-1, 4):
                if b < 2 or a == 0:
                    garde[(x + a, y + b)] = 1
    for c in list(HABITANTS.values()) + [p[1] for p in PANNEAUX] + [(p[1], p[2]) for p in PANNEAUX_NEUFS] + [RAID, ARCHE, (9, 29), TABLEAU, (45, 5), (45, 6), PLACE, (32, 11)]:
        garde[c] = 1
    for c in [c for c in dec if c in garde]:
        print('  %s en %d,%d gêne : enlevé' % (dec.pop(c), *c))
    for x, y in dec:
        if dec[(x, y)] in BLOQUE and sol[y][x] in '=':
            print('  %s sur la rue en %d,%d' % (dec[(x, y)], x, y))
    niv = [''.join('0' if sol[y][x] == '~' else '2' if (x in (0, L - 1) or y in (0, H - 1)) else '1' for x in range(L)) for y in range(H)]
    return [''.join(r) for r in sol], niv, dec


def carte(ch, fete):
    v = lire(ch)
    if v.get('plan', 0) >= PLAN and '--neuf' not in sys.argv:
        return
    sol, niv, dec = dessiner(fete); hab = []
    for h in v['habitants']:
        if h.get('panneau'):
            if h.get('id', 0) in [p[0] for p in PANNEAUX_NEUFS]:
                continue
            c = next((c for mot, c in PANNEAUX if mot in h['texte'][0]), None)
        else:
            c = HABITANTS.get(h.get('id'))
        if not c:
            sys.exit('%s : pas de place pour %s' % (ch, h))
        hab.append(dict(h, x=float(c[0]), y=float(c[1])))
    for i, x, y, t in PANNEAUX_NEUFS:
        hab.append({'nom': 'Panneau', 'x': float(x), 'y': float(y), 'panneau': True, 'texte': t, 'id': i})
    for h in hab:
        if h.get('panneau'):
            dec[(int(h['x']), int(h['y']))] = 'panneau'
    connus = dict(v['decors']); props = {t: connus.get(t) or ({'bloque': 1} if t in BLOQUE else {}) for t in sorted(set(dec.values()))}
    props['lampadaire'] = props['lanterne-pierre'] = {'bloque': 1, 'lumiere': 1}
    # (« brouillard » : la ville est grande ; ce qu'il cache tout au fond n'est pas dessiné, l'image reste sous 150 000 triangles depuis la place du raid)
    v.update({'plan': PLAN, 'brouillard': .86, 'largeur': L, 'hauteur': H, 'sol': sol, 'hauteurs': niv, 'decor': [{'type': dec[c], 'x': c[0], 'y': c[1]} for c in sorted(dec, key=lambda c: (c[1], c[0]))], 'decors': props,
              'maisons': [{'type': m[0], 'x': m[1], 'y': m[2]} for m in MAISONS], 'habitants': hab,
              'passages': PASSAGES + [{'x': m[1], 'y': m[2] + 2, 'carte': m[3], 'vx': m[4], 'vy': m[5]} for m in MAISONS], 'depart': [32.0, 11.0], 'deplace': DEPLACE,
              'reserve': [[c[0] + a, c[1] + b] for c in (MUSEE, CLUB) for b in (-1, 0, 1, 2) for a in (-1, 0, 1)] + [list(RAID), list(ARCHE), [9, 29], list(TABLEAU), [45, 5], [45, 6], list(PLACE)]})
    if fete:
        v['promeneurs'] = lire('cartes/bourg-trefle.json').get('promeneurs', v.get('promeneurs'))
    print('%s : %d décors' % (ch, len(dec))); ecrire(ch, v)


def autour():
    """tout ce qui montrait une case de l'ancien village (une seule fois : « plans » de vie3d.json s'en souvient)"""
    vie = lire('vie3d.json')
    if vie['villages'].get(VILLE, {}).get('plan', 0) >= PLAN:
        return
    for f in sorted(glob.glob(os.path.join(RACINE, 'cartes', '*.json'))):
        ch = 'cartes/' + os.path.basename(f)
        if ch.endswith('liste.json') or os.path.basename(f).startswith(VILLE):
            continue
        j = lire(ch); n = 0
        for p in j.get('passages', []):
            if p.get('carte') == VILLE:
                p['vx'], p['vy'] = deplacer_case(DEPLACE, p['vx'], p['vy']); n = 1
        if n:
            ecrire(ch, j)
    for ch in ('jeux3d.json', 'duel3d.json', 'musee3d.json', 'quetes3d.json', 'craft3d.json', 'evenements3d.json', 'saisons3d.json', 'chantiers3d.json', 'vie3d.json'):
        chemin = os.path.join(RACINE, ch)                 # (dans le texte : ces fichiers gardent leur mise en page)
        with open(chemin, encoding='utf-8') as f:
            t = f.read()
        nouvelle = lambda m: '%s%d%s%d' % ((m[1], deplacer_case(DEPLACE, int(m[2]), int(m[4]))[0], m[3], deplacer_case(DEPLACE, int(m[2]), int(m[4]))[1]))
        voulu = json.loads(t); n = deplacer_lieux(voulu, VILLE, DEPLACE)
        if ch == 'chantiers3d.json':
            i = t.index('"pont-riviere"'); k = t.index('\n  }', i)
            t = t[:i] + re.sub(r'("x": )(\d+)(, "y": )(\d+)', nouvelle, t[i:k]).replace('"carte": "%s",' % VILLE, '"carte": "%s", "plan": %d,' % (VILLE, PLAN)) + t[k:]
            voulu['pont-riviere']['plan'] = PLAN
        elif ch == 'vie3d.json':
            voulu['villages'][VILLE]['plan'] = PLAN; t = json.dumps(voulu, ensure_ascii=False, indent=1) + '\n'
        else:
            t = re.sub(r'("carte": "%s",\s*"x": )(\d+)(,\s*"y": )(\d+)' % VILLE, nouvelle, t)
        if json.loads(t) != voulu:
            sys.exit('%s : un lieu écrit autrement' % ch)
        with open(chemin, 'w', encoding='utf-8') as f:
            f.write(t)
        print(ch, ':', n, 'lieux déplacés')


if __name__ == '__main__':
    carte('cartes/bourg-trefle.json', False)
    carte('cartes/bourg-trefle-fete.json', True)
    autour()
