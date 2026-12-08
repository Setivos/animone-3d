"""Convertit des cartes d'Animone (format Tiled .tmj, isométrique) en cartes d'Animone 3D (contenu/cartes/*.json).

    python3 tools/convertir_cartes.py <dossier contenu d'Animone> bourg-trefle route-1 bois-luciole

Seuls les passages vers des cartes converties sont gardés, et seules les rencontres d'Animones présents dans
contenu/animones/ (les autres sont ignorés). Les hauteurs sont calculées ici (eau en creux, bords un peu plus hauts).
"""
import json, os, sys

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(ICI)
src = sys.argv[1]
noms = sys.argv[2:]

SOL = {0: '.', 1: ',', 2: '=', 3: ':', 4: '~', 5: '~', 6: '#', 7: 'f', 8: 'p', 9: 't'}   # le reste devient de l'herbe
DECOR = {0: 'herbes', 15: 'herbes', 21: 'herbes', 1: 'arbre', 2: 'sapin', 3: 'buisson', 4: 'rocher', 5: 'fleurs-roses',
         6: 'fleurs-jaunes', 7: 'barriere', 8: 'barriere', 9: 'panneau', 10: 'lampadaire', 11: 'champignons', 12: 'souche',
         13: 'nenuphar', 14: 'arbre-fleuri'}
BATIMENTS = ['maison', 'nid-douillet', 'laboratoire', 'maison-verte']
COULEURS = {'mamie': ['#ece6dc', '#8c3b34'], 'fille': ['#f1c75a', '#f29ab8'], 'pnj-pecheur-retraite': ['#b8b8b8', '#3d6fa8'],
            'pnj-vieux-sage': ['#f4f1ea', '#6a4c9c'], 'pnj-enfant-qui-tient-une': ['#5a3220', '#e3b23c'],
            'pnj-dresseur-d-animones': ['#3a2a1a', '#c8553d'], 'rival': ['#2f2f3a', '#4f7dc8']}
# des rencontres en plus, pour que les 5 Animones du prototype s'attrapent tous
EN_PLUS = {'route-1': [{'animone': 'trefflin', 'min': 3, 'max': 4, 'poids': 8}],
           'bois-luciole': [{'animone': 'pioupette', 'min': 5, 'max': 6, 'poids': 15}, {'animone': 'bulloutre', 'min': 5, 'max': 7, 'poids': 8},
                            {'animone': 'braisou', 'min': 5, 'max': 7, 'poids': 6}]}
# les Animones en liberté qui se promènent dans la carte (source/promeneurs.h) : à Bourg-Trèfle, les 10 du prototype (Porte A)
PROMENEURS = {'bourg-trefle': ['trefflin', 'braisou', 'bulloutre', 'pioupette', 'lucioly', 'mimouton', 'champichou', 'zapinou', 'goutelette', 'galetou']}
SOIGNE = {'Mamie Rose'}        # parler à cet habitant soigne l'équipe
animones = {f[:-5] for f in os.listdir(os.path.join(RACINE, 'contenu', 'animones')) if f.endswith('.json')}

for nom in noms:
    m = json.load(open(os.path.join(src, 'cartes', nom + '.tmj'), encoding='utf-8'))
    L, H = m['width'], m['height']
    props = {p['name']: p['value'] for p in m.get('properties', [])}
    sol = m['layers'][0]['data']; dec = m['layers'][1]['data']
    lignes = [''.join(SOL.get(sol[y * L + x] - 1, '.') if sol[y * L + x] else '.' for x in range(L)) for y in range(H)]
    haut = []
    for y in range(H):
        r = ''
        for x in range(L):
            c = lignes[y][x]
            r += '0' if c == '~' else ('2' if x in (0, L - 1) or y in (0, H - 1) else '1')
        haut.append(r)
    decor, maisons = [], []
    for y in range(H):
        for x in range(L):
            g = dec[y * L + x]
            if not g: continue
            if g >= 201:
                maisons.append({'type': BATIMENTS[g - 201] if g - 201 < len(BATIMENTS) else 'maison', 'x': x - 1, 'y': y - 1})
            elif g - 101 in DECOR:
                decor.append({'type': DECOR[g - 101], 'x': x, 'y': y})
    pnj, passages, depart = [], [], None
    for o in m['layers'][2]['objects']:
        p = {q['name']: q['value'] for q in o.get('properties', [])}
        x, y = round(o['x'] / 64 - 0.5, 1), round(o['y'] / 64 - 0.5, 1)
        if o['type'] == 'depart': depart = [x, y]
        elif o['type'] == 'pnj':
            if o['name'] in ('Père Hiver',): continue      # un habitant de saison
            cs = COULEURS.get(p.get('sprite', ''), ['#6b3b1f', '#4f7d3c'])
            pnj.append({'nom': o['name'], 'x': x, 'y': y, 'cheveux': cs[0], 'habit': cs[1],
                        'texte': p.get('texte', 'Bonjour !').split('|')})
            if o['name'] in SOIGNE:
                pnj[-1]['soigne'] = True
                pnj[-1]['texte'] = ['Oh, tes Animones ont l\'air fatigués !', 'Voilà, ils sont en pleine forme. Reviens quand tu veux !']
        elif o['type'] == 'teleport' and p.get('carte') in noms:
            passages.append({'x': int(x), 'y': int(y), 'carte': p['carte'], 'vx': p['vx'], 'vy': p['vy']})
    rencontres = []
    for r in props.get('rencontres', '').split(','):
        r = r.strip().split(':')
        if len(r) >= 3 and r[0] in animones and len(r) == 3:
            a, b = r[1].split('-')
            rencontres.append({'animone': r[0], 'min': int(a), 'max': int(b), 'poids': int(r[2])})
    rencontres += EN_PLUS.get(nom, [])
    out = {'nom': props.get('nom', nom), 'largeur': L, 'hauteur': H, 'sol': lignes, 'hauteurs': haut,
           'decor': decor, 'maisons': maisons, 'habitants': pnj, 'passages': passages,
           'taux': props.get('taux', 12), 'rencontres': rencontres}
    if depart: out['depart'] = depart
    if nom in PROMENEURS: out['promeneurs'] = [a for a in PROMENEURS[nom] if a in animones]
    open(os.path.join(RACINE, 'contenu', 'cartes', nom + '.json'), 'w', encoding='utf-8').write(json.dumps(out, ensure_ascii=False, indent=1))
    print(nom, L, H, len(decor), 'décors', len(maisons), 'maisons', len(pnj), 'habitants', len(passages), 'passages', len(rencontres), 'rencontres')
