#!/usr/bin/env python3
"""La vie du village (idée 8 choisie par steve, 2026-12-23 : « une maison pour chaque habitant, la nuit ils rentrent, le jour ils sortent » ; cosy et chibi).

  python3 tools/vie3d.py             donne une maison à chaque habitant qui n'en a pas : un nouveau quartier à l'est du village, une carte
                                     « chez-<village>-<nom> » par habitant, et son métier dans contenu/vie3d.json
  python3 tools/vie3d.py --modeles   seulement les modèles 3D (étal, parapluie, balai, guirlande de lampions…)
  python3 tools/vie3d.py --chez      refait aussi l'intérieur des maisons (les changements faits dans l'éditeur sont perdus)

Après l'avoir relancé sur un Bourg-Trèfle d'Animone 2D : tools/bourg3d.py (son grand plan).
On peut le relancer : un village déjà agrandi ne change plus, et ce qui est déjà dans vie3d.json reste comme il est.
Les réglages (horaires, activités, pluie, marché, fêtes) sont dans contenu/vie3d.json : atelier → Vie du village."""
import glob, json, math, os, sys, unicodedata
from collections import Counter, deque
from batiments3d import Modele, CREME, BOIS, BOIS2, FONCE, PIERRE, LUEUR
from modeles_ecrire import RACINE, lire_json, ecrire_json, poser
ROSE, CORAIL, JAUNE, MENTHE, CIEL, LILAS, OR = '#ff9fb8', '#f47a62', '#ffd45e', '#8fd0a8', '#8fc8ee', '#b89ae0', '#f2b63a'
CONT = os.path.join(RACINE, 'contenu'); CARTES = os.path.join(CONT, 'cartes')

# ------------------------------------------------------------------------------------------------ les villages : le sol des places, les maisons du quartier
VILLAGES = {
    'bourg-trefle': ('P', ['maison-colombages', 'chaumiere-ronde', 'maison']), 'port-bleu': ('P', ['maison-pilotis', 'maison-etage', 'maison', 'cabane']),
    'moussebourg': ('t', ['maison-champignon', 'maison-arbre']), 'dunebourg': ('P', ['maison-sable', 'maison-sable', 'maison-pierre']),
    'village-sakura': ('P', ['maison-japonaise']), 'village-des-neiges': ('P', ['chalet', 'igloo', 'chalet']),
    'port-rouille': ('P', ['maison-brique', 'cabane', 'maison-pierre']), 'bourg-lanterne': ('P', ['chaumiere', 'maison-sombre', 'maison-colombages']),
    'cite-engrenage': ('S', ['maison-brique', 'maison-moderne']), 'fumebourg': ('P', ['maison-brique', 'maison-etage']),
    'noirmarais': ('P', ['maison-pilotis', 'chaumiere']), 'ronceval': ('P', ['chaumiere', 'maison-colombages', 'chaumiere-ronde']),
    'voltaville': ('x', ['maison-moderne', 'maison-etage']), 'pic-corbeau': ('P', ['maison-pierre', 'maison-sombre']),
    'hautebrume': ('P', ['chaumiere', 'manoir']), 'minebrune': ('P', ['maison-pierre', 'cabane', 'maison-brique']),
    'port-maree': ('P', ['maison-pilotis', 'cabane', 'maison-sable']), 'bourg-corail': ('P', ['maison-pilotis', 'cabane', 'maison-sable']),
    'cratere-ville': ('P', ['maison-brique', 'maison-pierre']), 'port-banquise': ('P', ['igloo', 'chalet']), 'solaria': ('P', ['maison-etage', 'maison-moderne']),
    'bourg-pastel': ('%', ['maison-pot-bleue', 'maison-pot-rose', 'maison-crayons', 'maison-pot-jaune'])}
PAS_LOGER = ('capitaine',)                       # les capitaines dorment sur leur bateau (il part à toute heure)
DEJA = {('bourg-trefle', 'Mamie Rose'): 'maison-rose', ('village-des-neiges', 'Petite Lina'): 'chalet-lina', ('bourg-pastel', 'Mairesse Sanguine'): 'maison-de-la-mairesse'}      # ils ont déjà leur maison
VIDES = ('maison', 'maison-sable', 'cabane', 'chaumiere', 'maison-arbre', 'maison-sombre', 'maison-moderne', 'maison-champignon', 'maison-brique', 'igloo', 'chalet', 'manoir', 'chaumiere-ronde',
         'maison-colombages', 'maison-etage', 'maison-pilotis', 'maison-japonaise', 'maison-pierre', 'maison-crayons', 'maison-pot-rose', 'maison-pot-jaune', 'maison-pot-bleue')      # une maison du village sans porte peut loger quelqu'un
SPECIAL = ('dresseur barriere coffre arbuste panneau minijeu concours animone atelier ferme boite objet obstacle lumiere message missions raid scene filon recolte source rocher plaque interrupteur vitrine livreOr').split()
habitant = lambda h: not any(h.get(k) for k in SPECIAL) and not h['nom'].lower().startswith(PAS_LOGER)

# ------------------------------------------------------------------------------------------------ les métiers : le premier mot trouvé dans le nom décide
METIERS = [('pecheur', ('pêcheu', 'maréonne', 'docker')), ('cuisinier', ('cuisini', 'glacier', 'mamie', 'pâtissi')), ('couturier', ('couturi', 'tisserand')), ('jardinier', ('jardini', 'fermi', 'cueilleu', 'botaniste')),
           ('artisan', ('forgeron', 'mineur', 'cheminot', 'horloger', 'électricien', 'apprenti')), ('lettre', ('archiviste', 'chroniqueu', 'conteuse', 'sage', 'ornithologue', 'assistante', 'mairesse')),
           ('enfant', ('petit',)), ('nuit', ('allumeu', 'veilleu')), ('facteur', ('facteur',)), ('artiste', ('peintre', 'juge', 'aquarelliste', 'encadreur', 'fusain')), ('gardien', ('gardien', 'guide', 'maître')), ('marchand', ('marchand',))]
def metier(nom):
    n = nom.lower()
    return next((m for m, mots in METIERS if any(n.startswith(k) or ' ' + k in n for k in mots)), 'voisin')
# l'intérieur de chacun : le mur du fond (à droite du lit et du chevet), les côtés, le sol, le tapis, le papier peint
CHEZ = {
    'pecheur': (['armoire', 'aquarium', None, 'cordages', 'tonneau', 'etagere-pots'], ['poele', 'plante'], 'b', 'y', '#dcecf2'),
    'cuisinier': (['armoire', 'etagere-pots', 'evier', 'cuisiniere', 'frigo', 'sacs-farine'], ['corbeille', 'plante'], 'b', 's', '#fbe6cf'),
    'couturier': (['armoire', 'miroir', 'commode', 'machine', None, 'paravent'], ['fauteuil', 'plante'], 'a', 's', '#f8dfe4'),
    'jardinier': (['armoire', 'bac-plantes', 'bac-plantes', None, 'etagere-pots', 'plante'], ['panier', 'plante-en-pot'], 'a', 'A', '#e6f0d4'),
    'artisan': (['armoire', 'etagere', 'bureau', None, 'caisse', 'tonneau'], ['poele', 'lampe'], 'D', 'y', '#ead9c2'),
    'lettre': (['bibliotheque', 'bibliotheque', 'bureau', None, 'bibliotheque', 'longue-vue'], ['fauteuil', 'lampe'], 'E', 'y', '#e8dcc6'),
    'enfant': (['armoire', 'panier', 'pouf', None, 'etagere', 'plante'], ['pouf', 'lampe'], 'b', 's', '#fdeccb'),
    'nuit': (['armoire', 'lampe', 'longue-vue', None, 'bibliotheque', 'lampe'], ['poele', 'fauteuil'], 'E', 'y', '#d8d6ea'),
    'facteur': (['armoire', 'bureau', 'etagere', None, 'caisse', 'horloge'], ['panier', 'plante'], 'a', 'y', '#e4ecf4'),
    'artiste': (['armoire', 'miroir', 'paravent', None, 'piano', 'plante'], ['fauteuil', 'lampe'], 'b', 's', '#f3e3f4'),
    'gardien': (['armoire', 'etagere', None, 'commode', 'horloge', 'plante'], ['poele', 'panier'], 'E', 'A', '#e2e6d4'),
    'marchand': (['armoire', 'etagere-pots', 'commode', None, 'caisse', 'caisse'], ['fauteuil', 'lampe'], 'a', 's', '#f8e6c8'),
    'voisin': (['armoire', 'commode', None, 'bibliotheque', 'poele', 'plante'], ['canape', 'lampe'], 'a', 'A', '#f4e6d2')}
LUMIERE = ('lampe', 'poele', 'cheminee')
def interieur(village, h, met, carte, vx, vy, n):
    fond, cotes, sol, tapis, mur = CHEZ[met]; L, H = 8, 6; dec = [('lit', 0, 0), ('chevet', 1, 0)]
    if n % 2: fond = fond[:1] + fond[:0:-1]                                      # une maison sur deux est rangée dans l'autre sens
    dec += [(t, 2 + i, 0) for i, t in enumerate(fond) if t]
    dec += [(t, 0 if i == 0 else 7, 3 if i == 0 else 2) for i, t in enumerate(c if c != 'corbeille' else 'panier' for c in cotes)]
    dec += [('table', 5, 3), ('tabouret', 4, 3), ('tabouret', 6, 3)]
    s = [[sol] * L for _ in range(H)]
    for y in (1, 2):
        for x in (2, 3, 4): s[y][x] = tapis
    s[5][3] = 'B'
    return {'nom': 'Chez ' + h['nom'], 'largeur': L, 'hauteur': H, 'sol': [''.join(r) for r in s], 'hauteurs': ['1' * L] * H,
            'decor': [{'type': t, 'x': x, 'y': y} for t, x, y in dec], 'decors': {t: dict({'bloque': 1}, **({'lumiere': 1} if t in LUMIERE else {})) for t, _, _ in dec},
            'maisons': [], 'entrees': [], 'habitants': [], 'passages': [{'x': 3, 'y': 5, 'carte': village, 'vx': vx, 'vy': vy, 'porte': 'y+'}],
            'ambiance': 'interieur', 'taux': 0, 'rencontres': [], 'interieur': True, 'mur': mur, 'chez': '%s:%d' % (village, h['id'])}


# ------------------------------------------------------------------------------------------------ le quartier
def ecrire_carte(id_, d):
    with open(os.path.join(CARTES, id_ + '.json'), 'w', encoding='utf-8') as f: f.write(json.dumps(d, ensure_ascii=False, indent=1))
def deplacer_arrivees(village, vieux, neuf):
    """tout ce qui arrive sur la case « vieux » de ce village arrive maintenant sur « neuf »"""
    for f in glob.glob(os.path.join(CARTES, '*.json')):
        if f.endswith('liste.json'): continue
        d = lire_json(f); change = 0
        for p in d.get('passages', []):
            if p.get('carte') == village and (p.get('vx'), p.get('vy')) == vieux: p['vx'], p['vy'] = neuf; change = 1
        if change: ecrire_carte(os.path.basename(f)[:-5], d)
def agrandir(v, d, n):
    """un quartier de n maisons à l'est : une place pavée, des maisons des deux côtés ; les anciennes cases ne bougent pas. Rend les portes (x, y) et la place"""
    pave, modeles = VILLAGES[v]; L0, H = d['largeur'], d['hauteur']; sol = [list(r) for r in d['sol']]; niv = [list(r) for r in d['hauteurs']]
    dec = {(o['x'], o['y']): o for o in d['decor']}; props = d['decors']
    mer = next((y for y in range(H) if sol[y][L0 - 1] in 'mW'), H)               # au sud, la mer continue
    base = Counter(c for r in sol[1:mer - 1] for c in r[1:-1]).most_common(1)[0][0]
    arbre = Counter(o['type'] for (x, y), o in dec.items() if x == L0 - 1).most_common(1)[0][0]
    sorties = sorted((p for p in d['passages'] if p['x'] == L0 - 1), key=lambda p: p['y']); sortie = sorties[0] if sorties else None      # (une sortie peut être large de deux cases)
    rues = {p['y'] for p in sorties}
    ici = {(m['x'] + a, m['y'] + b) for m in d['maisons'] for a in (-1, 0, 1) for b in (-1, 0, 1)}
    # la rangée du chemin : celle de la sortie, sinon la plus facile à relier au chemin du village
    routes = {(x, y) for y in range(1, mer) for x in range(1, L0 - 1) if sol[y][x] in '=PtxR' and sol[y][x] != base and (x, y) not in ici and not props.get(dec.get((x, y), {}).get('type'), {}).get('bloque')}
    genants = {(int(h['x']), int(h['y'])) for h in d['habitants']}
    def chemin(r):
        """du bord est (rangée r) au chemin le plus proche, en dégageant le moins de décor possible"""
        import heapq
        q = [(0, L0 - 2, r, None)]; vu = {}
        while q:
            c, x, y, av = heapq.heappop(q)
            if (x, y) in vu: continue
            vu[(x, y)] = av
            if (x, y) in routes:
                l = []; k = (x, y)
                while k: l.append(k); k = vu[k]
                return c, l
            for a, b in ((-1, 0), (0, 1), (0, -1), (1, 0)):
                X, Y = x + a, y + b
                if 1 <= X < L0 - 1 and 1 <= Y < mer and (X, Y) not in ici and (X, Y) not in genants and niv[Y][X] == '1' and sol[Y][X] not in 'mW~wl':
                    heapq.heappush(q, (c + 1 + (6 if props.get(dec.get((X, Y), {}).get('type'), {}).get('bloque') else 0), X, Y, (x, y)))
        return 999, []
    if sortie: r = sortie['y']; trajet = [(x, r) for x in range(L0 - 2, L0 - 6, -1)]
    else:
        choix = [(chemin(y)[0] + abs(y - 9), y) for y in range(7, min(mer, H) - 7) if (L0 - 2, y) not in ici and (L0 - 2, y) not in genants]
        r = min(choix)[1]; trajet = chemin(r)[1]
    colonnes = max(2, math.ceil(n / 2)); larg = 5 * colonnes + 2; L = L0 + larg; bas = 4 if min(mer, H - 1) >= r + 8 else 3
    for y in range(H):
        for x in range(L0, L):
            m = y >= mer; bord = y in (0, H - 1) or x == L - 1
            sol[y].append(sol[y][L0 - 1] if m else base); niv[y].append('0' if m else '2' if bord else '1')
            if bord and not m: dec[(x, y)] = {'type': arbre, 'x': x, 'y': y}
    for y in range(1, min(mer, H - 1)):                                           # l'ancienne haie, au milieu du village maintenant : un arbre sur quatre, l'herbe entre (plus ouvert, plus léger)
        o = dec.get((L0 - 1, y))
        if o and (o['type'] == arbre or v == 'bourg-pastel') and niv[y][L0 - 1] in '12' and niv[y][L0 - 2] == '1':
            niv[y][L0 - 1] = '1'; sol[y][L0 - 1] = base
            if y % 4 != 2: dec.pop((L0 - 1, y))
    for y in range(r - 1, max(rues or {r}) + 2):                                                  # l'ouverture dans l'ancienne haie
        dec.pop((L0 - 1, y), None); niv[y][L0 - 1] = '1'; sol[y][L0 - 1] = base
        if (L0 - 2, y) not in genants and props.get(dec.get((L0 - 2, y), {}).get('type'), {}).get('bloque'): dec.pop((L0 - 2, y))
    rue = sol[r][L0 - 2] if sortie else (sol[trajet[0][1]][trajet[0][0]] if trajet else pave)
    if rue == base or rue == 'R': rue = pave
    for x, y in trajet:
        if (x, y) not in routes: sol[y][x] = rue
        if props.get(dec.get((x, y), {}).get('type'), {}).get('bloque'): dec.pop((x, y))
    x0 = L0; xf = L0 + 5 * colonnes                                               # la place : de x0 + 1 à xf - 1, cinq rangées autour du chemin
    for x in range(L0 - 1, L if sortie else xf):
        for q in rues or {r}: sol[q][x] = rue
    for y in range(r - 2, r + (3 if bas == 4 else 2)):
        for x in range(x0 + 1, xf):
            coin = x in (x0 + 1, xf - 1) and y in (r - 2, r + (2 if bas == 4 else 1))
            if not coin: sol[y][x] = pave
    portes = []; libres = []
    def pose(t, x, y, bloque=1, **k):
        if (x, y) in dec or sol[y][x] in 'mW': return
        dec[(x, y)] = dict(type=t, x=x, y=y, **k); props.setdefault(t, {'bloque': 1} if bloque else {})
        if t in ('lampadaire', 'lampadaire-gaz', 'lanterne-pierre', 'lanterne-japonaise'): props[t] = {'bloque': 1, 'lumiere': 1}
    k = 0
    for i in range(2 * colonnes):                                                 # une rangée au fond, une rangée devant
        rang, c = (0, i // 2) if i % 2 == 0 else (1, i // 2)
        x = x0 + 3 + 5 * c; y = r - 5 if rang == 0 else r + bas
        if k >= n: libres.append((x, y)); continue
        d['maisons'].append({'type': modeles[k % len(modeles)], 'x': x, 'y': y}); portes.append((x, y + 2)); k += 1
        sol[y + 2][x] = pave
        if not rang or y + 3 < min(mer, H - 1): pose('boite-aux-lettres', x + 1, y + 2); pose('pot-de-fleurs', x - 1, y + 2)      # (au bord de l'eau, on arrive à la porte par les côtés)
        if rang and y + 3 < min(mer, H - 1):
            for X in range(x0 + 1, xf + 1): sol[y + 3][X] = pave if sol[y + 3][X] == base else sol[y + 3][X]
    if n // 2:                                                                    # la ruelle de derrière rejoint la place, à droite
        for y in range(r, r + bas + (4 if r + bas + 3 < min(mer, H - 1) else 3)): sol[y][xf] = pave
    for x, y in libres: pose('kiosque-quartier' if (x, y) == libres[0] else 'fontaine', x, y, 0 if (x, y) == libres[0] else 1); [pose(('fleurs-roses', 'touffe-de-fleurs', 'fleurs-jaunes')[(a + b) % 3], x + a, y + b, 0) for a in (-2, 2) for b in (-1, 1)]
    for x, y in libres[:1]:                                                       # pas d'herbe à travers le plancher du kiosque
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                if sol[y + b][x + a] == base: sol[y + b][x + a] = pave
    lampe = 'lanterne-japonaise' if v == 'village-sakura' else 'lampadaire-gaz' if d.get('region') == 2 else 'lampadaire-pinceau' if d.get('region') == 4 else 'lampadaire'
    for c in range(colonnes - 1): pose('banc', x0 + 5 + 5 * c, r - 3); pose(lampe, x0 + 6 + 5 * c, r - 3)
    rare = [t for t, _ in Counter(o['type'] for o in d['decor']).most_common() if t.startswith(('fleurs', 'champi', 'coquil', 'citrouille-l', 'glacon', 'souche'))][:2]
    for i in range(colonnes):                                                     # un peu de verdure derrière les maisons
        for a, y in ((1, r - 5), (1, r + bas + 1)):      # (deux par maison : une touffe de fleurs pèse 360 triangles)
            X = x0 + 5 * i + (0 if a == 5 else 5) + (1 if a == 1 else 0)
            if x0 < X < xf and rare and 0 < y < min(mer, H - 1) and sol[y][X] == base: pose(rare[(i + a) % len(rare)], X, y, props.get(rare[(i + a) % len(rare)], {}).get('bloque', 0))
    for y in range(1, min(mer, H - 1)):                                            # le reste du pré : quelques fleurs, un arbre de temps en temps
        for x in range(x0 + 1, xf + 1):
            if sol[y][x] != base or (x, y) in dec or any(abs(x - m['x']) < 3 and abs(y - m['y']) < 3 for m in d['maisons']) or r - 4 <= y <= r + bas + 3: continue
            k = (x * 7 + y * 13 + x * y * 3) % 23
            if k == 4: pose(arbre, x, y)
            elif k == 9 and rare: pose(rare[k % len(rare)], x, y, props.get(rare[k % len(rare)], {}).get('bloque', 0))
    for sortie in sorties:
        q = sortie['y']; vieux = (sortie['x'], q); sortie['x'] = L - 1; dec.pop((L - 1, q), None); niv[q][L - 1] = '1'; sol[q][L - 1] = rue
        for h in d['habitants']:
            if (h.get('barriere') or h.get('obstacle')) and int(h['x']) == vieux[0] - 1 and int(h['y']) == vieux[1]: h['x'] = float(L - 2)
        deplacer_arrivees(v, (vieux[0] - 1, q), (L - 2, q))
    d['largeur'] = L; d['sol'] = [''.join(x) for x in sol]; d['hauteurs'] = [''.join(x) for x in niv]; d['decor'] = [dec[c] for c in sorted(dec, key=lambda c: (c[1], c[0]))]
    cx = x0 + 5 * ((colonnes + 1) // 2)                                          # entre deux maisons : la caméra a la place de reculer
    return portes, [cx, r]


def slug(t): return '-'.join(''.join(c if c.isalnum() else ' ' for c in unicodedata.normalize('NFD', t.lower()) if not unicodedata.combining(c)).split())
def loger(vie, liste, refaire):
    connus = {x['id'] for x in liste}
    for v in VILLAGES:
        d = lire_json(os.path.join(CARTES, v + '.json')); H_ = [h for h in d['habitants'] if habitant(h)]
        if refaire:                                                               # seulement les intérieurs
            for i, h in enumerate(H_):
                f = vie['habitants'].get('%s:%d' % (v, h['id']))
                if f and f['chez'].startswith('chez-'): p = next(q for q in d['passages'] if q['carte'] == f['chez']); ecrire_carte(f['chez'], interieur(v, h, f['metier'], f['chez'], p['x'], p['y'], i))
        manque = [h for h in H_ if '%s:%d' % (v, h['id']) not in vie['habitants']]
        if not manque: continue
        if v in vie['villages']: print('  %s est déjà agrandi ; sans maison : %s (leur en donner une dans l\'atelier → Cartes, puis Vie du village)' % (v, ', '.join(h['nom'] for h in manque))); continue
        a_loger = [h for h in manque if (v, h['nom']) not in DEJA]; prises = {(p['x'], p['y']) for p in d['passages']}
        sol = d['sol']; bloc = {(o['x'], o['y']) for o in d['decor'] if d['decors'].get(o['type'], {}).get('bloque')}
        vides = [(m['x'], m['y'] + 2) for m in d['maisons'] if m['type'] in VIDES and (m['x'], m['y'] + 2) not in prises and sol[m['y'] + 2][m['x']] not in 'mW']
        portes = vides[:max(0, len(a_loger) - 2)]
        d['decor'] = [o for o in d['decor'] if (o['x'], o['y']) not in portes]
        neuves, place = agrandir(v, d, len(a_loger) - len(portes)); portes += neuves; noms = set()
        for h in d['habitants']:                                                  # personne devant une porte
            if (int(h['x']), int(h['y'])) in portes: h['y'] = float(h['y'] + 1); print('  %s : %s fait un pas' % (v, h['nom']))
        for i, (h, (x, y)) in enumerate(zip(a_loger, portes)):
            met = metier(h['nom']); base = id_ = 'chez-%s-%s' % (v, slug(h['nom'])); k = 2
            if len(id_) > 37: base = id_ = 'chez-%s-%s' % (v, slug(h['nom']).split('-')[-1])      # (l'identifiant d'une carte : 39 lettres au plus dans le jeu)
            while id_ in noms or (id_ in connus and k == 2 and id_ != base): id_ = '%s-%d' % (base, k); k += 1
            noms.add(id_); d['passages'].append({'x': x, 'y': y, 'carte': id_, 'vx': 3, 'vy': 4})
            ecrire_carte(id_, interieur(v, h, met, id_, x, y, i))
            if id_ not in connus: liste.append({'id': id_, 'nom': 'Chez ' + h['nom'], 'interieur': True}); connus.add(id_)
            vie['habitants']['%s:%d' % (v, h['id'])] = {'nom': h['nom'], 'chez': id_, 'metier': met}
        for h in manque:
            if (v, h['nom']) in DEJA: vie['habitants']['%s:%d' % (v, h['id'])] = {'nom': h['nom'], 'chez': DEJA[(v, h['nom'])], 'metier': metier(h['nom'])}
        vie['villages'][v] = {'place': place}; ecrire_carte(v, d)
        print('  %-20s %d x %d, %d habitants, place en %s' % (v, d['largeur'], d['hauteur'], len(manque), place))


# ------------------------------------------------------------------------------------------------ les réglages de départ
DEPART = {
    '_aide': "La vie du village (atelier → Vie du village) : la maison de chaque habitant, ses horaires, ses activités, la pluie, le marché du dimanche, les fêtes de quartier. Les maisons et les métiers de départ viennent de tools/vie3d.py.",
    'actif': True,
    'horaires': {'lever': 7, 'coucher': 21, 'dodo': 22.5, 'decalage': 50, 'vitesse': 1.6},
    'pluie': {'meteos': ['pluie', 'orage'], 'parapluies': 45},
    'activites': [
        {'id': 'poste', 'nom': 'Rester à sa place', 'poids': 40, 'min': 25, 'max': 60}, {'id': 'banc', 'nom': "S'asseoir sur un banc", 'poids': 14, 'min': 15, 'max': 35},
        {'id': 'jardiner', 'nom': 'Arroser les fleurs', 'poids': 12, 'min': 8, 'max': 16}, {'id': 'balayer', 'nom': 'Balayer devant chez soi', 'poids': 10, 'min': 8, 'max': 18},
        {'id': 'discuter', 'nom': 'Bavarder avec un voisin', 'poids': 18, 'min': 10, 'max': 22}, {'id': 'pecher', 'nom': "Pêcher au bord de l'eau", 'poids': 8, 'min': 20, 'max': 45},
        {'id': 'courses', 'nom': 'Faire ses courses à la boutique', 'poids': 8, 'min': 8, 'max': 16}, {'id': 'promenade', 'nom': 'Se promener', 'poids': 16, 'min': 2, 'max': 6},
        {'id': 'lire', 'nom': 'Lire un livre', 'poids': 8, 'min': 15, 'max': 35}, {'id': 'gym', 'nom': "S'étirer sur la place", 'poids': 5, 'min': 6, 'max': 12},
        {'id': 'maison', 'nom': 'Passer un moment chez soi', 'poids': 8, 'min': 15, 'max': 40}],
    'metiers': [
        {'id': 'voisin', 'nom': 'Voisin', 'aime': []}, {'id': 'pecheur', 'nom': 'Pêche', 'aime': ['pecher'], 'lever': 6}, {'id': 'cuisinier', 'nom': 'Cuisine', 'aime': ['courses', 'jardiner']},
        {'id': 'couturier', 'nom': 'Couture', 'aime': ['maison', 'discuter']}, {'id': 'jardinier', 'nom': 'Jardin', 'aime': ['jardiner'], 'lever': 6}, {'id': 'artisan', 'nom': 'Atelier', 'aime': ['balayer', 'courses']},
        {'id': 'lettre', 'nom': 'Livres', 'aime': ['lire', 'banc'], 'lever': 8, 'coucher': 22}, {'id': 'enfant', 'nom': 'Enfant', 'aime': ['promenade', 'gym'], 'coucher': 20},
        {'id': 'nuit', 'nom': 'Travaille la nuit', 'aime': ['promenade', 'lire'], 'lever': 16, 'coucher': 5}, {'id': 'facteur', 'nom': 'Courrier', 'aime': ['promenade', 'discuter'], 'lever': 6},
        {'id': 'artiste', 'nom': 'Art', 'aime': ['banc', 'discuter'], 'lever': 8, 'coucher': 22}, {'id': 'gardien', 'nom': 'Garde', 'aime': ['promenade', 'poste'], 'coucher': 23}, {'id': 'marchand', 'nom': 'Commerce', 'aime': ['courses', 'poste']}],
    'marche': {'actif': True, 'jour': 0, 'de': 8, 'a': 18, 'villages': [], 'nombre': 3, 'remise': 10,
        'annonce': "C'est dimanche : le marché est ouvert sur la place du quartier !",
        'stands': [
            {'id': 'primeur', 'nom': 'Primeur Pomme', 'couleur': '#6fbf73', 'cheveux': '#8a4b2a', 'habit': '#6fbf73', 'texte': "Bonjour ! Tout a été cueilli ce matin, à la rosée.", 'objets': ['tomate:35', 'carotte:30', 'salade:30', 'mais:30', 'fraise:30', 'pomme-doree:60', 'poire-lune:60', 'peche-rose:60']},
            {'id': 'boulange', 'nom': 'Boulangère Brioche', 'couleur': '#f2a65a', 'cheveux': '#d8a24a', 'habit': '#f7e3c4', 'texte': "Ça sent bon, hein ? La fournée sort du four !", 'objets': ['farine:30', 'beurre:50', 'fromage:80', 'oeuf-moelleux:40', 'miel-dore:80', 'bonbon-calin:180', 'biscuit-calin:150']},
            {'id': 'fleuriste', 'nom': 'Fleuriste Iris', 'couleur': '#f49ac1', 'cheveux': '#5a3a6a', 'habit': '#f49ac1', 'texte': "Une fleur pour ta maison ? Ou des graines pour ton jardin ?", 'objets': ['fleur-des-champs:20', 'tulipe-rose:35', 'lavande:35', 'graine-fraise:90', 'graine-tomate:70', 'graine-tournesol:80', 'graine-citrouille:120', 'graine-ble:40']},
            {'id': 'brocante', 'nom': 'Brocanteur Tino', 'couleur': '#8fb8e8', 'cheveux': '#d8d4cc', 'habit': '#7a5a3a', 'texte': "De vieux trésors, sortis du grenier de ma grand-mère !", 'objets': ['quartz-rose:150', 'coquille-rose:150', 'ammonite:150', 'feuille-fossile:150', 'coquille-fossile:150', 'clochette-bleue:150', 'planche:60', 'verre:120']},
            {'id': 'laine', 'nom': 'Tricoteuse Pelote', 'couleur': '#c9a4e8', 'cheveux': '#eee8e0', 'habit': '#c9a4e8', 'texte': "Touche, touche ! C'est de la laine toute douce.", 'objets': ['pelote-laine:30', 'laine-douce:60', 'tissu-coton:60', 'coton:40', 'plume-legere:45', 'tissu-velours:150']},
            {'id': 'herboriste', 'nom': 'Herboriste Sauge', 'couleur': '#7fc8b0', 'cheveux': '#2f5a46', 'habit': '#dcefe2', 'texte': "Tisanes, baies et nectar : de quoi remettre un Animone sur pattes.", 'objets': ['baie-douce:100', 'grande-baie:250', 'nectar:900', 'tisane-chaude:300', 'feuille-the:35', 'champignon:40', 'pollen-fleuri:40']}]},
    'fetes': {'actif': True, 'liste': [
        {'id': 'soupe', 'nom': 'La soirée soupe', 'jour': 1, 'de': 17, 'a': 21, 'villages': ['village-des-neiges', 'minebrune', 'port-banquise'], 'hote': 'Voisine Cannelle', 'texte': "Prends un bol ! Ici, le lundi, on se réchauffe tous ensemble.", 'cadeau': 'soupe-douce:1'},
        {'id': 'contes', 'nom': 'La soirée des contes', 'jour': 2, 'de': 18, 'a': 22, 'villages': ['dunebourg', 'pic-corbeau', 'hautebrume', 'solaria'], 'hote': 'Voisine Cannelle', 'texte': "Viens t'asseoir. Il était une fois un tout petit Animone qui avait peur du noir...", 'cadeau': 'the-miel:1'},
        {'id': 'gouter', 'nom': 'Le goûter des voisins', 'jour': 3, 'de': 15, 'a': 19, 'villages': ['bourg-trefle', 'bourg-lanterne', 'cratere-ville', 'bourg-pastel'], 'hote': 'Voisine Cannelle', 'texte': "Le mercredi, chacun apporte un gâteau. Goûte celui-là !", 'cadeau': 'gateau-lait:1'},
        {'id': 'lampions', 'nom': 'La soirée des lampions', 'jour': 4, 'de': 18, 'a': 22, 'villages': ['village-sakura', 'noirmarais', 'voltaville'], 'hote': 'Voisine Cannelle', 'texte': "Regarde toutes ces lumières... On dirait des étoiles descendues au village.", 'cadeau': 'mochi-sakura:1'},
        {'id': 'bal', 'nom': 'Le bal du port', 'jour': 5, 'de': 18, 'a': 22, 'villages': ['port-bleu', 'port-maree', 'port-rouille', 'bourg-corail'], 'hote': 'Voisine Cannelle', 'texte': "Ce soir, on danse ! Allez, viens sur la place !", 'cadeau': 'sirop-lavande:1'},
        {'id': 'voisins', 'nom': 'La fête du quartier', 'jour': 6, 'de': 16, 'a': 21, 'villages': ['moussebourg', 'ronceval', 'fumebourg', 'cite-engrenage'], 'hote': 'Voisine Cannelle', 'texte': "C'est la fête du quartier ! Sers-toi au buffet, il y en a pour tout le monde.", 'cadeau': 'pizza-village:1'}]},
    'phrases': {
        'bavardage': ["Tu as vu mes tomates ?", "Il paraît qu'un Animone doré rôde dans le coin...", "Non ? Vraiment ?", "Et là, il a mangé toute la tarte !", "Hihi !", "Tu viens prendre un thé, ce soir ?", "Avec plaisir !", "Mon toit grince un peu, la nuit.",
                      "Dimanche, je vais au marché.", "J'ai retrouvé mon chapeau... sous mon chat !", "Quelle belle journée !", "Je t'apporterai un bout de gâteau.", "Tu as bien dormi ?", "Comme un bébé Animone !"],
        'pluie': ["Quelle averse !", "Mes chaussettes sont trempées...", "Ça va bien s'arrêter.", "Les fleurs, elles, sont contentes !", "Viens t'abriter !"],
        'marche': ["Hmm, ça a l'air bon !", "Je prends celui-là !", "Tout est si frais !", "Oh, qu'il est mignon !", "J'aurais dû prendre un plus grand panier."],
        'fete': ["Vive le quartier !", "Lalala !", "Encore une danse !", "Tu as goûté le gâteau ?", "Quelle belle soirée !"]},
    'villages': {}, 'habitants': {}}

# ------------------------------------------------------------------------------------------------ les modèles
DEC = {}
def decor(nom, titre, **k):
    def d(f): DEC[nom] = (titre, f, k); return f
    return d
def etal(m, col, marchandises):
    for x in (-.72, .72):
        for z in (-.62, .04): m.tube(x, .94, z, .035, 1.88, BOIS, seg=6)
    m.boite(0, .3, .1, .74, .3, .24, '#d9a066', tex='planches', rep=1); m.boite(0, .62, .1, .8, .03, .3, CREME, tex='bois-doux', rep=1)
    for i in range(6):
        c = col if i % 2 == 0 else CREME; x = -.7 + i * .28
        m.boite(x, 1.93, -.3, .14, .02, .46, c, rot=(12, 0, 0)); m.tube(x, 1.82, .14, .14, .03, c, seg=8, rot=(90, 0, 0))      # le store, haut et en arrière : on voit le vendeur
    marchandises(m)
def cageot(m, x, z, cols, n=5, r=.062):
    m.boite(x, .69, z, .17, .045, .13, '#c98f55', tex='planches', rep=2)
    for i in range(n): m.boule(x - .1 + (i % 3) * .1, .75 + (i // 3) * .05, z - .05 + (i // 3) * .08, r, r * .92, r, cols[i % len(cols)], seg=7, lat=5)
@decor('etal-primeur', 'Marché : étal de fruits et légumes')
def _(m): etal(m, '#6fbf73', lambda m: (cageot(m, -.5, .1, ('#e8503a', '#f2704a')), cageot(m, 0, .1, ('#f2a03a', '#ffb85a')), cageot(m, .5, .1, ('#8fce5a', '#6fb84a'))))
@decor('etal-boulange', 'Marché : étal du boulanger')
def _(m):
    def f(m):
        for i in range(4): m.boule(-.56 + i * .16, .71, .02 + (i % 2) * .16, .1, .06, .06, '#d9954a', seg=8, lat=5, rot=(0, 30, 0))
        m.tube(.2, .7, .1, .16, .09, '#fff0dc', seg=12); m.tube(.2, .77, .1, .15, .05, ROSE, seg=12); m.boule(.2, .84, .1, .04, .04, .04, '#e8503a', seg=6, lat=4)
        for i in range(3): m.boite(.56, .67 + i * .045, .1, .1 - i * .02, .022, .1 - i * .02, '#f2cf8a')
    etal(m, '#f2a65a', f)
@decor('etal-fleuriste', 'Marché : étal de fleurs')
def _(m):
    def f(m):
        for i, c in enumerate((ROSE, JAUNE, LILAS, CORAIL)):
            x = -.55 + i * .37; m.tube(x, .73, .1, .09, .16, '#c9704a', seg=8, haut=1.2)
            for k in range(5): a = k * 1.256; m.boule(x + math.cos(a) * .08, .9 + (k % 2) * .05, .1 + math.sin(a) * .08, .055, .05, .055, c if k % 2 else CREME, seg=6, lat=4)
            m.boule(x, .85, .1, .1, .06, .1, '#5fa85a', seg=7, lat=4)
    etal(m, '#f49ac1', f)
@decor('etal-brocante', 'Marché : étal du brocanteur')
def _(m):
    def f(m):
        m.boite(-.5, .76, .1, .13, .11, .08, '#8a5a3a', tex='bois-doux', rep=1); m.tube(-.5, .78, .19, .07, .02, CREME, seg=12, rot=(90, 0, 0)); m.tube(-.05, .74, .05, .08, .18, CIEL, seg=9, bas=.7, haut=.6); m.boule(-.05, .74, .05, .1, .08, .1, CIEL, seg=9, lat=6)
        for i in range(3): m.boite(.25, .67 + i * .05, .12, .13, .022, .09, (CORAIL, MENTHE, LILAS)[i], rot=(0, i * 14, 0))
        m.boule(.58, .73, .1, .08, .08, .08, OR, seg=9, lat=6)
    etal(m, '#8fb8e8', f)
@decor('etal-laine', 'Marché : étal de laine')
def _(m):
    def f(m):
        for i, c in enumerate((ROSE, CIEL, JAUNE, MENTHE, LILAS)): m.boule(-.56 + i * .28, .74, .08 + (i % 2) * .12, .1, .095, .1, c, seg=9, lat=6)
        m.boule(-.28, .88, .02, .09, .085, .09, CORAIL, seg=9, lat=6); m.tube(.3, .9, .1, .012, .34, BOIS, seg=5, rot=(0, 0, 40)); m.tube(.3, .9, .1, .012, .34, BOIS, seg=5, rot=(0, 0, -40))
    etal(m, '#c9a4e8', f)
@decor('etal-herboriste', 'Marché : étal de tisanes et de baies')
def _(m):
    def f(m):
        for i, c in enumerate(('#e8705a', '#8fce5a', '#7ab8e8', '#f2c14e')): m.tube(-.55 + i * .22, .74, .1, .065, .18, c, seg=8); m.tube(-.55 + i * .22, .85, .1, .045, .04, '#c98f55', seg=7)
        cageot(m, .5, .1, ('#e8405a', '#c83a6a')); [m.boule(-.5 + i * .3, 1.36, -.2, .05, .11, .05, '#6fa85a', seg=6, lat=4) for i in range(4)]
    etal(m, '#7fc8b0', f)
@decor('buffet-fete', 'Fête de quartier : le buffet')
def _(m):
    m.boite(0, .56, 0, .95, .025, .34, CREME, tex='bois-doux', rep=1); m.boite(0, .36, .32, .95, .2, .012, '#ffffff'); m.boite(0, .36, -.32, .95, .2, .012, '#ffffff')
    for i in range(7): m.boule(-.84 + i * .28, .53, .33, .13, .07, .02, (CORAIL, JAUNE, MENTHE, CIEL, LILAS)[i % 5], seg=8, lat=4)
    for x in (-.85, .85): m.tube(x, .28, 0, .04, .56, BOIS, seg=6)
    m.tube(-.55, .64, 0, .19, .12, '#fff0dc', seg=14); m.tube(-.55, .74, 0, .14, .1, ROSE, seg=12); m.boule(-.55, .82, 0, .035, .035, .035, '#e8503a', seg=6, lat=4)
    m.tube(-.1, .62, .08, .14, .06, CIEL, seg=12, haut=1.3)
    for i in range(5): m.boule(-.18 + (i % 3) * .08, .67 + (i // 3) * .05, .06 + (i // 3) * .05, .05, .05, .05, ('#e8503a', '#f2a03a', '#8fce5a')[i % 3], seg=6, lat=4)
    m.tube(.3, .68, 0, .1, .2, '#ffb6c4', seg=10, haut=.8); m.boule(.3, .8, 0, .07, .03, .07, CREME, seg=8, lat=4)
    for i in range(3): m.tube(.56 + i * .13, .63, .12 - (i % 2) * .2, .045, .1, (JAUNE, MENTHE, LILAS)[i], seg=8, haut=1.2)
@decor('guirlande-lampions', 'Fête de quartier : guirlande de lampions (4 m)', traversable=True)
def _(m):
    P = [(-2 + i * .5, 2.5 - .34 * (1 - (i / 4 - 1) ** 2)) for i in range(9)]
    for i in range(8):
        (a, b), (c, d) = P[i], P[i + 1]; m.tube((a + c) / 2, (b + d) / 2, 0, .01, math.hypot(c - a, d - b), FONCE, seg=4, rot=(0, 0, 90 + math.degrees(math.atan2(d - b, c - a))))
        if i: m.boule(a, b - .13, 0, .1, .115, .1, (CORAIL, JAUNE, MENTHE, ROSE, CIEL)[i % 5], seg=8, lat=6, lum=.85); m.tube(a, b - .02, 0, .04, .03, FONCE, seg=6)
@decor('poteau-lampion', 'Fête de quartier : poteau de la guirlande')
def _(m): m.tube(0, 1.27, 0, .045, 2.54, CREME, seg=7, tex='bois-doux', rep=1); m.tube(0, .07, 0, .13, .14, PIERRE, seg=8); m.boule(0, 2.57, 0, .08, .08, .08, OR, seg=8, lat=6)
@decor('parapluie', 'Parapluie des habitants (tenu en main)', traversable=True)
def _(m):
    m.tube(0, .36, 0, .014, .78, '#8a5a3a', seg=5); m.boule(0, -.03, .03, .03, .02, .04, '#8a5a3a', seg=6, lat=4)
    m.boule(0, .72, 0, .5, .1, .5, CORAIL, seg=12, lat=4)
    m.cone(0, .84, 0, .46, .2, CORAIL, seg=12); m.boule(0, .95, 0, .035, .05, .035, CREME, seg=6, lat=4)
    for i in range(6): a = i * math.pi / 3; m.boule(math.cos(a) * .48, .71, math.sin(a) * .48, .028, .028, .028, CREME, seg=5, lat=4)
@decor('balai', 'Balai des habitants (tenu en main)', traversable=True)
def _(m): m.tube(0, .3, 0, .016, .9, '#c98f55', seg=6); m.tube(0, -.13, 0, .05, .06, CORAIL, seg=8); m.tube(0, -.25, 0, .1, .2, '#f2cf7a', seg=9, haut=.5)
@decor('arrosoir-habitant', 'Arrosoir des habitants (tenu en main)', traversable=True)
def _(m):
    m.tube(0, -.1, 0, .09, .15, MENTHE, seg=10, haut=.85); m.tube(0, -.02, 0, .07, .02, '#5fa07a', seg=10); m.tube(0, -.04, .14, .018, .2, MENTHE, seg=6, rot=(50, 0, 0)); m.boule(0, .03, .22, .04, .025, .04, CREME, seg=7, lat=4)
    m.tube(0, .05, -.02, .012, .16, '#5fa07a', seg=5, rot=(90, 0, 0))
@decor('livre-ouvert', 'Livre des habitants (tenu en main)', traversable=True)
def _(m):
    for s in (-1, 1): m.boite(s * .075, 0, 0, .075, .008, .1, CORAIL, rot=(0, 0, s * 16)); m.boite(s * .07, .014, 0, .066, .008, .088, '#fffaf0', rot=(0, 0, s * 16))
@decor('panier-courses', 'Panier des habitants (tenu en main)', traversable=True)
def _(m):
    m.tube(0, -.13, 0, .1, .12, '#c98f55', seg=10, haut=1.25, tex='osier' if os.path.exists(os.path.join(CONT, 'textures', 'osier.png')) else None); m.tube(0, .0, 0, .012, .2, '#a8744a', seg=5, rot=(0, 0, 90))
    for i, c in enumerate(('#e8503a', '#8fce5a', '#f2a03a')): m.boule(-.05 + i * .05, -.05, (-1) ** i * .03, .045, .045, .045, c, seg=6, lat=4)
@decor('couette', 'Couette de celui qui dort', traversable=True)
def _(m):
    m.boule(0, .46, .2, .34, .15, .5, CIEL, seg=14, lat=8); m.boule(0, .5, -.18, .32, .08, .09, CREME, seg=12, lat=5)
    for i in range(5): m.boule(-.16 + (i % 3) * .16, .585 - (i // 3) * .01, .02 + (i // 3) * .2, .03, .012, .03, CREME, seg=6, lat=3)
@decor('kiosque-quartier', 'Kiosque du quartier', traversable=True)
def _(m):
    m.tube(0, .05, 0, 1.4, .1, '#e8d2b0', seg=16, tex='planches', rep=2)
    for i in range(6):
        a = math.radians(i * 60 + 30); x, z = math.cos(a) * 1.18, math.sin(a) * 1.18; m.tube(x, .85, z, .05, 1.6, CREME, seg=7, tex='bois-doux', rep=1); m.boule(x, 1.66, z, .075, .075, .075, CORAIL, seg=7, lat=5)
        if i != 1: b = math.radians(i * 60 + 60); m.tube(math.cos(b) * 1.02, .42, math.sin(b) * 1.02, .025, 1.18, CREME, seg=5, rot=(90, -math.degrees(b), 0))
    m.cone(0, 2.02, 0, 1.5, .75, '#ef8a72', seg=12, tex='tuiles-rondes', rep=1); m.tube(0, 1.66, 0, 1.48, .05, CREME, seg=16); m.boule(0, 2.45, 0, .1, .1, .1, OR, seg=8, lat=6); m.boule(0, 1.5, 0, .12, .14, .12, LUEUR, seg=8, lat=6, lum=.9)


def modeles():
    f = os.path.join(CONT, 'decors3d.json'); d3 = lire_json(f)
    for nom, (titre, g, k) in DEC.items(): m = Modele(); g(m); poser(d3, 'decors', 'nom', {'nom': nom, 'titre': titre, 'seulJSON': True, **k, **m.plus, 'formes': m.formes})
    ecrire_json(f, d3); print('  %d modèles' % len(DEC))
def principal():
    modeles()
    if '--modeles' in sys.argv: return
    f = os.path.join(CONT, 'vie3d.json'); vie = lire_json(f) if os.path.exists(f) else {}
    for k, v in DEPART.items(): vie.setdefault(k, v)
    fl = os.path.join(CARTES, 'liste.json'); liste = lire_json(fl)
    loger(vie, liste, '--chez' in sys.argv)
    with open(f, 'w', encoding='utf-8') as g: g.write(json.dumps(vie, ensure_ascii=False, indent=1) + '\n')
    with open(fl, 'w', encoding='utf-8') as g: g.write(json.dumps(liste, ensure_ascii=False, indent=1))
    print('%d habitants ont leur maison' % len(vie['habitants']))
if __name__ == '__main__': principal()
