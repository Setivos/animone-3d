"""Convertit des cartes d'Animone (format Tiled .tmj, isométrique) en cartes d'Animone 3D (contenu/cartes/*.json).

    python3 tools/convertir_cartes.py <dossier contenu d'Animone> bourg-trefle route-1 bois-luciole
    python3 tools/convertir_cartes.py <dossier contenu d'Animone> --vallee      # la Vallée de Trèfle (zone 1) et ses intérieurs
    python3 tools/convertir_cartes.py <dossier contenu d'Animone> --tout        # les trois zones : Vallée, Terres de Brumefer, Archipel des Marées

Les sols, décors et bâtiments sont repris par leur nom dans les jeux de tuiles d'Animone (tuiles/*.tsj) : le jeu 3D
dessine chaque nom (source/decors.h) et lit dans la carte s'il bloque, s'il est une haute herbe ou s'il éclaire.

Seuls les passages vers des cartes converties sont gardés, et seules les rencontres d'Animones présents dans
contenu/animones/ (les autres sont ignorés). Les hauteurs sont calculées ici (eau en creux, bords un peu plus hauts).
"""
import json, os, re, sys

sys.dont_write_bytecode = True

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(ICI)
# les objets propres à Animone 3D (« seul3d » : true dans contenu/objets.json ; ex. les petits objets à poser sur les meubles)
try:
    _obj = json.load(open(os.path.join(RACINE, 'contenu', 'objets.json'), encoding='utf-8'))['objets']
    SEUL3D = [o['id'] for o in _obj if o.get('seul3d') and o.get('type') == 'meuble' and not o.get('marchand')]
    FANTINE = [o['id'] for o in _obj if o.get('marchand') == 'Fantine']       # les ensembles et le jardin (« marchand » de l'objet) : Fantine, une marchande propre à la 3D
except (OSError, ValueError, KeyError): SEUL3D = FANTINE = []
src = sys.argv[1]
noms = sys.argv[2:]
if noms in (['--vallee'], ['--tout']):      # la région 1 de monde.json, ou toutes : les cartes du dehors (les intérieurs ont un « parent »)
    zones = json.load(open(os.path.join(src, 'monde.json'), encoding='utf-8'))['zones']
    noms = [z["carte"] for z in zones if (z.get('region') == 1 or noms == ['--tout']) and not z.get('parent')
            and not z['carte'].startswith('test-')]
    # puis les intérieurs : tout ce qu'on atteint par une porte (teleport) depuis ces cartes (les maisons du Village des Joueurs aussi)
    def portes(n):
        m = json.load(open(os.path.join(src, 'cartes', n + '.tmj'), encoding='utf-8'))
        return [{q['name']: q['value'] for q in o.get('properties', [])}.get('carte') for l in m['layers'] for o in l.get('objects', []) if o['type'] == 'teleport']
    a_voir = list(noms)
    while a_voir:
        for c in portes(a_voir.pop()):
            if c and c not in noms and os.path.exists(os.path.join(src, 'cartes', c + '.tmj')):
                noms.append(c); a_voir.append(c)

# les variantes de cartes après un exploit (vivant.json d'Animone 2D : « bourg-trefle-fete » une fois la Ligue gagnée) ;
# le jeu les charge à la place de la carte (source/vivant.h, carteVariante), elles ne vont pas dans liste.json
VARIANTES = set()
try:
    for v in json.load(open(os.path.join(src, 'vivant.json'), encoding='utf-8')).get('variantes', []):
        if v.get('carte') in noms and v.get('variante') and os.path.exists(os.path.join(src, 'cartes', v['variante'] + '.tmj')) and v['variante'] not in noms:
            noms.append(v['variante']); VARIANTES.add(v['variante'])
except FileNotFoundError:
    pass

# le sol : un caractère par nom de tuile (le même tableau dans source/carte.h, couleurSol)
SOL_CAR = {'herbe': '.', 'herbe-fleurie': ',', 'chemin': '=', 'sable': ':', 'eau': '~', 'eau-claire': '~', 'dalles': '#',
           'herbe-foret': 'f', 'pont': 'p', 'terre-foret': 't', 'grotte': 'g', 'cristaux-sol': 'c', 'mer': 'm', 'neige': 'n',
           'glace': 'i', 'sable-desert': 'd', 'paves': 'P', 'terre-rouge': 'r', 'roche-volcanique': 'v', 'lave': 'l',
           'marais': 'M', 'mousse': 'o', 'sable-ratisse': 'z', 'eau-marais': 'w', 'herbe-petales': 'h', 'pave-sombre': 'S',
           'metal': 'x', 'rouille': 'u', 'cendre': 'e', 'herbe-morte': 'k', 'terre-noire': 'T', 'eau-sombre': 'W',
           'neon': 'N', 'mousse-noire': 'O', 'rail': 'R',
           # les sols des intérieurs (tuiles/interieur-sol.tsj)
           'parquet': 'a', 'parquet-clair': 'b', 'carrelage': 'j', 'carrelage-bleu': 'q', 'tapis-rose': 's', 'tapis-bleu': 'y',
           'tapis-vert': 'A', 'paillasson': 'B', 'tatami': 'C', 'pierre': 'D', 'parquet-sombre': 'E', 'marbre': 'F',
           'terre-battue': 'G', 'parquet-blanc': 'H', 'parquet-acajou': 'I', 'damier': 'J', 'carrelage-vert': 'K',
           'moquette-grise': 'L', 'moquette-violette': 'Q', 'tomettes': 'U', 'tapis-noel': 'V', 'moquette-arcade': 'Y'}
EAU = set('~mwW')
TUILES = {}
def tuiles(source):
    """les tuiles d'un jeu .tsj : {id: {nom, bloque, herbe, lumiere...}}"""
    n = os.path.basename(source)
    if n not in TUILES:
        t = json.load(open(os.path.join(src, 'tuiles', n), encoding='utf-8'))
        TUILES[n] = {x['id']: {q['name']: q['value'] for q in x.get('properties', [])} for x in t.get('tiles', [])}
    return n, TUILES[n]
def nomDecor(n):
    """« bambou-49 » -> « bambou », « barriere-x » -> « barriere »"""
    n = re.sub(r'(-\d+)+$', '', n)
    return 'barriere' if n.startswith('barriere') else n
REGION = {z['carte']: z.get('region', 1) for z in json.load(open(os.path.join(src, 'monde.json'), encoding='utf-8'))['zones']}
def ambiance(nom, lignes):
    a = ambianceDe(nom, lignes)
    return 'brumefer' if REGION.get(nom, 1) == 2 and a in ('jour', 'mer') else a
def ambianceDe(nom, lignes):
    tout = ''.join(lignes); compte = lambda cs: sum(tout.count(c) for c in cs) / max(1, len(tout))
    if nom in ('abysses', 'epaves-englouties'): return 'abysses'      # sous la mer
    if nom == 'temple-du-ciel': return 'nuages'
    if 'jungle' in nom: return 'jour'
    if nom.startswith(('mine-', 'tunnel-')) or 'grotte' in nom or 'crypte' in nom or compte('gc') > .3: return 'grotte'
    if 'volcan' in nom or compte('vle') > .3: return 'volcan'
    if 'neige' in nom or 'gele' in nom or 'givre' in nom or compte('ni') > .3: return 'neige'
    if 'desert' in nom or 'dune' in nom or 'oasis' in nom or compte('d') > .3: return 'desert'
    if 'marais' in nom or compte('Mw') > .3: return 'marais'
    if 'bois' in nom or 'foret' in nom or 'clairiere' in nom or compte('ft') > .3: return 'foret'
    if 'plage' in nom or 'port' in nom or 'cote' in nom or compte('m') > .2: return 'mer'
    if 'nuages' in nom: return 'nuages'
    return 'jour'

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

NOUVEAUX = {n for n in noms if REGION.get(re.sub(r'^(arene|boutique|maison|nid|salle)-', '', n), 1) != 1}      # Brumefer, l'Archipel et leurs intérieurs
CHEVEUX2 = ['#6b3b1f', '#3a2a1a', '#d9a441', '#8c3b24', '#2f2f3a', '#b8b8b8', '#5a3220', '#c97b3a']
HABIT2 = ['#4f7d3c', '#c8553d', '#4f7dc8', '#6a4c9c', '#d98a3d', '#3d8a8a', '#b84a7a', '#7a6a4a', '#5a6a8a', '#e3b23c']
def couleurs(p, carte, o, defaut):
    """les cheveux et l'habit : d'après son dessin en 2D ; sans couleur connue, dans les régions 2 et 3, une tenue tirée de son nom"""
    s = p.get('sprite', '')
    if s == 'soigneuse' and carte in NOUVEAUX: return ['#f29ab8', '#ffffff']
    if s in COULEURS and s != 'fille' or carte not in NOUVEAUX: return COULEURS.get(s, defaut)
    h = sum((i + 1) * ord(c) for i, c in enumerate(carte + o['name'] + str(o['id'])))
    return [CHEVEUX2[h % len(CHEVEUX2)], HABIT2[h // 7 % len(HABIT2)]]
# l'apparence donnée dans l'atelier 2D (« g,0,3,1… ») -> pnj3d.json (l'atelier 3D → Habitants), sans toucher à celles déjà choisies
sys.path.insert(0, os.path.join(RACINE, 'serveur', 'atelier3d')); import convertir2d
CT = convertir2d.Contenu(os.path.join(RACINE, 'contenu')); APPARENCES = {}

for nom in noms:
    m = json.load(open(os.path.join(src, 'cartes', nom + '.tmj'), encoding='utf-8'))
    L, H = m['width'], m['height']
    props = {p['name']: p['value'] for p in m.get('properties', [])}
    jeux = sorted(((t['firstgid'],) + tuiles(t['source']) for t in m['tilesets']), reverse=True)
    def tuile(g):
        for premier, jeu, ts in jeux:
            if g >= premier: return jeu, ts.get(g - premier, {})
        return '', {}
    sol = m['layers'][0]['data']; dec = m['layers'][1]['data']
    interieur = bool(props.get('interieur'))
    lignes = [''.join(SOL_CAR.get(tuile(sol[y * L + x])[1].get('nom'), 'a' if interieur else '.') if sol[y * L + x] else ('a' if interieur else '.') for x in range(L)) for y in range(H)]
    haut = []
    for y in range(H):
        r = ''
        for x in range(L):
            c = lignes[y][x]
            r += '0' if c in EAU else ('2' if (x in (0, L - 1) or y in (0, H - 1)) and not interieur else '1')
        haut.append(r)
    decor, maisons, entrees, decors = [], [], [], {}
    for y in range(H):
        for x in range(L):
            g = dec[y * L + x]
            if not g: continue
            jeu, t = tuile(g)
            if jeu == 'batiments.tsj':
                maisons.append({'type': t.get('nom', 'maison'), 'x': x - 1, 'y': y - 1})
            elif jeu == 'entrees.tsj':
                entrees.append({'type': t.get('nom', 'grotte'), 'x': x, 'y': y})
            elif jeu in ('decor.tsj', 'interieur.tsj') and t.get('nom'):
                n = nomDecor(t['nom'])
                decor.append({'type': n, 'x': x, 'y': y})
                d = decors.setdefault(n, {})
                for k in ('bloque', 'herbe', 'lumiere', 'rare'):     # rare : les hautes herbes rares (sombres)
                    if t.get(k): d[k] = 1
                if jeu == 'interieur.tsj' and not n.startswith('tapis'): d['bloque'] = 1    # les meubles bloquent (sauf les tapis)
                if n in ('lampe', 'cheminee', 'lanterne-papier', 'autel', 'poele'): d['lumiere'] = 1
    pnj, passages, depart, parcelles, enclos = [], [], None, [], []
    def commun(o, p, d):       # ce qui sert à tous : l'identifiant (pour les drapeaux « dresseur:<carte>:<id> ») et la condition « si »
        d['id'] = o['id']
        if p.get('si'): d['si'] = str(p['si'])
        return d
    for o in m['layers'][2]['objects']:
        p = {q['name']: q['value'] for q in o.get('properties', [])}
        if p.get('apparence') and nom in NOUVEAUX: APPARENCES['%s:%d' % (nom, o['id'])] = convertir2d._apparence(p['apparence'], CT)
        x, y = round(o['x'] / 64 - 0.5, 1), round(o['y'] / 64 - 0.5, 1)
        if o['type'] == 'depart': depart = [x, y]
        elif o['type'] == 'pnj':
            if o['name'] in ('Père Hiver',): continue      # un habitant de saison
            cs = couleurs(p, nom, o, ['#6b3b1f', '#4f7d3c'])
            pnj.append(commun(o, p, {'nom': o['name'], 'x': x, 'y': y, 'cheveux': cs[0], 'habit': cs[1],
                                     'texte': p.get('texte', 'Bonjour !').split('|')}))
            if p.get('repliques'):     # ce qu'il dit selon la partie (drapeaux, quêtes) : le même JSON qu'Animone 2D
                try: pnj[-1]['repliques'] = json.loads(p['repliques'])
                except ValueError: pass
            if p.get('vend'):     # une boutique ; celle qui vend des meubles vend aussi les petits objets propres à la 3D (« seul3d » d'objets.json)
                pnj[-1]['vend'] = [v.strip() for v in p['vend'].split(',') if v.strip()]
                if any(v.startswith('meuble-') for v in pnj[-1]['vend']):
                    pnj[-1]['vend'] += [i for i in SEUL3D if i not in pnj[-1]['vend']]
            if p.get('role') in ('ranch', 'pension', 'beaute', 'tour'): pnj[-1]['role'] = p['role']     # la fermière, la pension (source/vie.h)
            if p.get('deplacement') == 'flane' and nom in NOUVEAUX:   # il se promène autour de sa case
                pnj[-1]['action'] = 'hasard'; pnj[-1]['rayon'] = int(p.get('rayon', 2) or 2)
            if p.get('role') == 'soin': pnj[-1]['soigne'] = True      # les infirmières des Nids
            if o['name'] in SOIGNE:
                pnj[-1]['soigne'] = True
                pnj[-1]['texte'] = ['Oh, tes Animones ont l\'air fatigués !', 'Voilà, ils sont en pleine forme. Reviens quand tu veux !']
        elif o['type'] == 'teleport' and (p.get('carte') in noms or str(p.get('carte', '')).startswith('tour-etage-')):   # les étages de la tour : fabriqués par le jeu (source/tour.h)
            passages.append({'x': int(x), 'y': int(y), 'carte': p['carte'], 'vx': p['vx'], 'vy': p['vy']})
            if interieur and p.get('porte'): passages[-1]['porte'] = p['porte']     # la porte dans le mur : y+, y-, x+, x-
            if p.get('terrain'): passages[-1]['terrain'] = int(p['terrain'])        # la porte d'une maison du Village des Joueurs
            if p.get('si'): passages[-1]['si'] = str(p['si'])                       # fermé tant que la condition est fausse (l'étage de ma maison)
        elif o['type'] == 'jardin':         # une parcelle (source/village.h) ; au Village des Joueurs, celle d'un terrain (rang : 1 à 20)
            parcelles.append({'id': o['id'], 'x': int(x), 'y': int(y), 'terrain': int(p.get('terrain', 0) or 0), 'rang': int(p.get('rang', 0) or 0)})
        elif o['type'] == 'enclos':         # l'enclos d'un terrain : le portillon (x, y) et le pré (x0, y0)-(x1, y1)
            enclos.append({'id': o['id'], 'x': int(x), 'y': int(y), 'terrain': int(p.get('terrain', 0) or 0),
                           'x0': int(p.get('x0', x)), 'y0': int(p.get('y0', y)), 'x1': int(p.get('x1', x)), 'y1': int(p.get('y1', y))})
        elif o['type'] == 'boite':          # la boîte aux lettres d'un terrain
            pnj.append(commun(o, p, {'nom': o['name'] or 'Boîte aux lettres', 'x': x, 'y': y, 'boite': True, 'terrain': int(p.get('terrain', 0) or 0)}))
        elif o['type'] == 'dresseur':     # un dresseur : son équipe, ses pièces, ce qu'il dit une fois battu, où il regarde
            cs = couleurs(p, nom, o, ['#3a2a1a', '#c8553d'])
            d = commun(o, p, {'nom': o['name'] or 'Dresseur', 'x': x, 'y': y, 'cheveux': cs[0], 'habit': cs[1], 'dresseur': True,
                              'texte': p.get('texte', 'Un combat ?').split('|'), 'equipe': p.get('equipe', ''),
                              'argent': int(p.get('argent', 0) or 0), 'vaincu': p.get('vaincu', 'Bien joué !').split('|')})
            for k in ('drapeau', 'regard', 'duo'):      # duo : le nom de son partenaire (combat en duo, multi.h)
                if p.get(k): d[k] = p[k]
            if p.get('vue'): d['vue'] = int(p['vue'])
            if p.get('revanche'): d['revanche'] = p['revanche']; d['revancheSi'] = p.get('revancheSi', 'champion')   # battu : une équipe plus forte, une fois par jour
            pnj.append(d)
        elif o['type'] == 'panneau' and (p.get('texte') or p.get('terrain')):
            pnj.append({'nom': 'Panneau', 'x': x, 'y': y, 'panneau': True, 'texte': str(p.get('texte', '')).split('|')})
            if p.get('terrain'): pnj[-1]['terrain'] = int(p['terrain'])     # le panneau d'un terrain : on le choisit, on agrandit son jardin
        elif o['type'] == 'animone' and p.get('espece') in animones:   # un Animone à affronter (les gardiens de la Vallée)
            d = commun(o, p, {'nom': o['name'] or p['espece'], 'x': x, 'y': y, 'animone': p['espece'], 'niveau': int(p.get('niveau', 10)),
                              'texte': p['texte'].split('|') if p.get('texte') else []})
            if str(p.get('gardien')).lower() == 'true': d['gardien'] = True
            for k in ('drapeau', 'donne'):
                if p.get(k): d[k] = p[k]
            if p.get('argent'): d['argent'] = int(p['argent'])
            pnj.append(d)
        elif o['type'] in ('coffre', 'objet', 'arbuste') and p.get('donne'):
            # coffre (une fois, parfois avec une clé), objet par terre (une fois), arbuste (des baies chaque jour)
            d = commun(o, p, {'nom': o['name'] or o['type'], 'x': x, 'y': y, o['type']: True, 'donne': p['donne'],
                              'texte': p['texte'].split('|') if p.get('texte') else []})
            if p.get('argent'): d['argent'] = int(p['argent'])
            if p.get('cle'): d['cle'] = p['cle']
            if p.get('drapeau'): d['drapeau'] = str(p['drapeau'])      # un objet de l'histoire (la Perle des Marées)
            pnj.append(d)
        elif o['type'] in ('barriere', 'interrupteur', 'plaque'):
            # barrière : fermée tant que sa condition « drapeau » est fausse ; interrupteur et plaque : posent un drapeau
            d = commun(o, p, {'nom': o['name'] or o['type'], 'x': x, 'y': y, o['type']: True, 'drapeau': str(p.get('drapeau', '')),
                              'texte': (p.get('refus') or p.get('texte') or '').split('|') if (p.get('refus') or p.get('texte')) else []})
            if o['type'] == 'barriere' and p.get('refus') and p.get('texte'): d['ouverte'] = p['texte'].split('|')
            pnj.append(d)
        elif o['type'] == 'obstacle':       # un obstacle qu'un Animone du bon type dégage (ronces, rocher fissuré, feu, grognon…)
            d = commun(o, p, {'nom': o['name'] or 'obstacle', 'x': x, 'y': y, 'obstacle': p.get('sorte', 'ronces'),
                              'texte': p['texte'].split('|') if p.get('texte') else []})
            if p.get('drapeau'): d['drapeau'] = str(p['drapeau'])
            pnj.append(d)
        elif o['type'] in ('source', 'rocher'):      # une source qui soigne ; un rocher qu'on pousse
            pnj.append(commun(o, p, {'nom': o['name'] or o['type'], 'x': x, 'y': y, o['type']: True,
                                     'texte': p['texte'].split('|') if p.get('texte') else []}))
        elif o['type'] == 'message':        # une case invisible : un texte (ou un habitant qui vient) quand on marche dessus
            d = commun(o, p, {'nom': o['name'] or '', 'x': x, 'y': y, 'message': True, 'unefois': p.get('unefois', True) is not False,
                              'texte': p['texte'].split('|') if p.get('texte') else []})
            for k in ('appelle',):
                if p.get(k): d[k] = int(p[k])
            if p.get('drapeau'): d['drapeau'] = str(p['drapeau'])
            pnj.append(d)
        elif o['type'] == 'scene':          # une scène : une suite d'étapes (dire, marcher, venir, bulle, attendre, actions…)
            try: etapes = json.loads(p.get('etapes', '[]'))
            except ValueError: etapes = []
            d = commun(o, p, {'nom': o['name'] or 'scene', 'x': x, 'y': y, 'scene': etapes, 'auto': p.get('declencheur') == 'auto',
                              'unefois': p.get('unefois', True) is not False})
            if p.get('drapeau'): d['drapeau'] = str(p['drapeau'])
            pnj.append(d)
        elif o['type'] in ('cuisine', 'etabli', 'couture', 'filon'):    # la vie au village (source/vie.h) : cuisinière, établi, machine à coudre, filon
            d = commun(o, p, {'nom': o['name'] or o['type'], 'x': x, 'y': y})
            if o['type'] == 'filon': d['filon'] = True
            else: d['atelier'] = o['type']
            if p.get('donne'): d['donne'] = p['donne']
            if p.get('terrain'): d['terrain'] = int(p['terrain'])      # l'établi d'un terrain du Village des Joueurs
            pnj.append(d)
        elif o['type'] in ('minijeu', 'concours'):     # une borne de mini-jeu, le pupitre d'un concours (source/minijeux.h)
            pnj.append(commun(o, p, {'nom': o['name'] or o['type'], 'x': x, 'y': y,
                                     o['type']: str(p.get('jeu' if o['type'] == 'minijeu' else 'concours', '') or '')}))
        elif o['type'] == 'raid':           # le portail du raid du week-end (source/raid.h)
            pnj.append(commun(o, p, {'nom': o['name'] or 'Portail du raid', 'x': x, 'y': y, 'raid': True}))
        elif o['type'] == 'missions':       # le tableau des missions du jour (source/succes.h)
            pnj.append(commun(o, p, {'nom': o['name'] or 'Tableau des missions', 'x': x, 'y': y, 'missions': True}))
        elif o['type'] == 'vitrine':        # une vitrine de collection (source/maison.h)
            pnj.append(commun(o, p, {'nom': o['name'] or 'Vitrine', 'x': x, 'y': y, 'vitrine': p.get('collection', '')}))
        elif o['type'] == 'lumiere':        # une lumière qui s'allume le soir (et dans les grottes)
            pnj.append(commun(o, p, {'nom': 'lumiere', 'x': x, 'y': y, 'lumiere': p.get('couleur', '#ffd890'),
                                     'rayon': int(p.get('rayon', 180)), 'vacille': bool(p.get('vacille'))}))
    rencontres = []
    for r in props.get('rencontres', '').split(','):
        r = r.strip().split(':')
        if len(r) >= 3 and r[0] in animones:
            a, b = r[1].split('-')
            rencontres.append({'animone': r[0], 'min': int(a), 'max': int(b), 'poids': int(r[2])})
            if len(r) >= 4 and r[3]:      # jour, nuit, pluie, neige, eau (à la pêche), rare (herbes rares), date=12-01..12-31
                if r[3].startswith('date='): rencontres[-1]['date'] = ':'.join(r[3:])[5:]
                else: rencontres[-1]['moment'] = r[3]
    rencontres += EN_PLUS.get(nom, [])
    out = {'nom': props.get('nom', nom), 'largeur': L, 'hauteur': H, 'sol': lignes, 'hauteurs': haut,
           'decor': decor, 'decors': decors, 'maisons': maisons, 'entrees': entrees, 'habitants': pnj, 'passages': passages,
           'ambiance': 'interieur' if interieur else ambiance(nom, lignes),
           **({'sombre': True} if str(props.get('sombre', '')).lower() in ('true', '1') else {}),   # une grotte toute noire : il faut un Animone qui éclaire
           'taux': props.get('taux', 12), 'rencontres': rencontres}
    if depart: out['depart'] = depart
    if REGION.get(nom, 1) != 1: out['region'] = REGION[nom]        # la musique des routes (source/audio3d.h)
    if props.get('glisse'): out['glisse'] = True                   # la glace : on glisse jusqu'au prochain obstacle (source/monde.h)
    if interieur: out['interieur'] = True; out['mur'] = props.get('mur', '#efe0c4')
    if parcelles: out['parcelles'] = parcelles
    if enclos: out['enclos'] = enclos
    if str(props.get('maison', '')).lower() in ('true', '1'): out['maison'] = True     # une pièce de ma maison (en visite : celle d'un voisin)
    if str(props.get('ranch', '')).lower() in ('true', '1'): out['ranch'] = True     # les Animones du ranch s'y promènent (source/vie.h)
    for k in ('meteo', 'meteoDate'):                 # la météo : « pluie », ou « beau:60, pluie:30 » (elle change) ; à certaines dates
        if props.get(k): out[k] = props[k]
    if props.get('musique'): out['musique'] = props['musique']        # sa propre musique (musiques/<nom>.ogg de l'atelier)
    if props.get('brillants'): out['brillants'] = props['brillants']     # un Animone brillant sur combien (200 par défaut)
    if nom in PROMENEURS: out['promeneurs'] = [a for a in PROMENEURS[nom] if a in animones]
    elif rencontres:    # ailleurs : quelques-uns des Animones qu'on y rencontre se promènent (4 au plus)
        out['promeneurs'] = list(dict.fromkeys(r['animone'] for r in sorted(rencontres, key=lambda r: -r['poids'])))[:4]
    if nom.startswith('salle-'): out = __import__('arcade3d').salle(nom, out)       # la salle d'arcade, agrandie et aménagée (tools/arcade3d.py)
    for p in out['passages']:
        if p['carte'].startswith('salle-'): p['vx'], p['vy'] = __import__('arcade3d').PORTE
    if nom == 'boutique' and FANTINE:
        out['habitants'].append({'nom': 'Fantine', 'x': 1.0, 'y': 2.0, 'cheveux': '#c98ad8', 'habit': '#8fc8a8', 'texte': ["Coucou ! Chez moi, tout va ensemble : des meubles assortis, et de quoi décorer ton jardin."], 'vend': FANTINE, 'id': 90})
    open(os.path.join(RACINE, 'contenu', 'cartes', nom + '.json'), 'w', encoding='utf-8').write(json.dumps(out, ensure_ascii=False, indent=1))
    print(nom, L, H, len(decor), 'décors', len(maisons), 'maisons', len(pnj), 'habitants', len(passages), 'passages', len(rencontres), 'rencontres')

if APPARENCES:
    f = os.path.join(RACINE, 'contenu', 'pnj3d.json'); d = json.load(open(f, encoding='utf-8'))
    for k, v in APPARENCES.items():
        if v: d['habitants'].setdefault(k, v)
    open(f, 'w', encoding='utf-8').write(json.dumps(d, ensure_ascii=False, indent=1) + '\n')

# la liste de toutes les cartes du jeu (le menu « Voyage rapide » des options s'en sert) : nom, et si c'est un intérieur
liste = []
for f in sorted(os.listdir(os.path.join(RACINE, 'contenu', 'cartes'))):
    if not f.endswith('.json') or f == 'liste.json' or f[:-5] in VARIANTES: continue
    c = json.load(open(os.path.join(RACINE, 'contenu', 'cartes', f), encoding='utf-8'))
    liste.append({'id': f[:-5], 'nom': c.get('nom', f[:-5]), 'interieur': bool(c.get('interieur'))})
open(os.path.join(RACINE, 'contenu', 'cartes', 'liste.json'), 'w', encoding='utf-8').write(json.dumps(liste, ensure_ascii=False, indent=1))
print(len(liste), 'cartes dans cartes/liste.json')

# la carte du monde (comme Animone 2D, monde.json) : les zones dont la carte existe ici, leurs régions, le voyage
mo = json.load(open(os.path.join(src, 'monde.json'), encoding='utf-8'))
ids = {c['id'] for c in liste}
mo['zones'] = [z for z in mo.get('zones', []) if z.get('carte') in ids]
# les zones qui n'existent qu'en 3D (la ferme : tools/ferme3d.py) restent, après la même voisine
zones2d = {z['carte'] for z in json.load(open(os.path.join(src, 'monde.json'), encoding='utf-8'))['zones']}; ici = json.load(open(os.path.join(RACINE, 'contenu', 'monde.json'), encoding='utf-8')).get('zones', [])
for i, z in enumerate(ici):
    if z['carte'] in ids and z['carte'] not in zones2d: mo['zones'].insert(next((k + 1 for k, y in enumerate(mo['zones']) if i and y['carte'] == ici[i - 1]['carte']), len(mo['zones'])), z)
mo['regions'] = mo.get('regions', []) + [r for r in json.load(open(os.path.join(RACINE, 'contenu', 'monde.json'), encoding='utf-8')).get('regions', []) if r.get('seul3d')]     # (le Val d'Aquarelle)
open(os.path.join(RACINE, 'contenu', 'monde.json'), 'w', encoding='utf-8').write(json.dumps(mo, ensure_ascii=False, indent=1))
print(len(mo['zones']), 'zones dans monde.json')
