"""fiches.py : ce que les pages de l'atelier reprises d'Animone 2D (fiches*.js) lisent et enregistrent (/api/admin/atelier/fiches/<quoi>).

Les vérifications sont celles du serveur d'Animone 2D (api_atelier_*), raccordées aux fichiers du jeu 3D : attaques.json est une liste,
animones/<id>.json a un modèle 3D à garder, la difficulté et la météo des combats sont dans combat.json, le Village des Joueurs dans
village.json (« terrains »), les couleurs dans couleurs.json. Un champ que la page ne montre pas n'est jamais perdu (_ecrire, GARDER).
Importé par serveur3d.py, qui donne ses fonctions avec brancher()."""
import json, os, re, time, zipfile

S = None           # les fonctions du serveur (serveur3d.py) : atelier_ecrire, _lj, vivant_*, …
ID_OK = re.compile(r'^[a-z0-9][a-z0-9-]{1,30}$')
HEXA = re.compile(r'^#[0-9a-fA-F]{6}$')


class _Serveur:
    def __init__(self, g):
        self.__dict__ = g


def brancher(g):
    global S
    S = _Serveur(g)


def _borne(v, a, b, defaut):
    try:
        return max(a, min(b, int(float(v))))
    except (TypeError, ValueError):
        return defaut


def _reel(v, a, b, defaut):
    try:
        x = max(a, min(b, round(float(v), 2)))
        return int(x) if x == int(x) else x
    except (TypeError, ValueError):
        return defaut


def _lire(rel):
    j = S._lj(rel, None)
    if j is None:
        raise ValueError('%s illisible' % rel)
    return j


def _objets():
    return {o.get('id'): o for o in (S._lj('objets.json', {}) or {}).get('objets', [])}


def _types():
    return {t.get('id') for t in (S._lj('types.json', {}) or {}).get('types', [])}


def _especes():
    return set(S._lj('animones/liste.json', []) or [])


def _fiche(i):
    return S._lj('animones/%s.json' % i, {}) or {}


# liste du fichier -> (la clé qui reconnaît une ligne, les champs facultatifs que la page écrit elle-même : absents = enlevés).
# Tout autre champ déjà là dans le fichier est gardé.
GARDER = {
    'types.json': {'types': ('id', ())},
    'jardin.json': {'plantes': ('id', ('saisons',))},
    'recettes.json': {'recettes': ('id', ('donne', 'tenue', 'lieu', 'niveau', 'xp', 'plan'))},
    'badges.json': {'badges': ('id', ())},
    'maison.json': {'facades': ('id', ()), 'sols': ('id', ()), 'murs': ('id', ())},
    'minijeux.json': {'jeux': ('id', ()), 'concours': ('id', ('du', 'au'))},
    'duel.json': {'extensions': ('id', ('active',))},
    'missions.json': {'missions': ('id', ('recompense', 'semaine'))},
    'tutoriels.json': {'tutoriels': ('id', ('actif', 'qui', 'debut', 'fin', 'apres', 'si', 'cadeau'))},
    'succes.json': {'succes': ('id', ('cible', 'recompense', 'argent', 'titre', 'tenue'))},
    'fetes.json': {'fetes': ('id', ('cadeau',))},
    'production.json': {'producteurs': ('espece', ())},
    'competences.json': {'competences': ('id', ())},
    'collections.json': {'categories': ('id', ()), 'trouvailles': ('id', ('saisons',))},
    'quetes.json': {'quetes': ('id', ('etapes', 'apres'))},
}
FACULTATIFS = {'raid.json': ('recompense',)}      # champs facultatifs du fichier lui-même


def _fusion(ancien, neuf, facultatifs=()):
    """neuf, dans l'ordre d'ancien, avec les champs d'ancien que la page ne connaît pas."""
    out = {}
    for k, v in ancien.items():
        if k in neuf:
            out[k] = neuf[k]
        elif k not in facultatifs:
            out[k] = v
    for k, v in neuf.items():
        out.setdefault(k, v)
    return out


def _ecrire(rel, j):
    ancien = S._lj(rel, None)
    if isinstance(ancien, dict) and isinstance(j, dict):
        for l, (cle, fac) in GARDER.get(rel, {}).items():
            if isinstance(j.get(l), list):
                av = {x.get(cle): x for x in ancien.get(l) or [] if isinstance(x, dict)}
                j[l] = [_fusion(av[x[cle]], x, fac) if x.get(cle) in av else x for x in j[l]]
        j.pop('_aide', None)
        if '_aide' in ancien:
            j['_aide'] = ancien['_aide']
        j = _fusion(ancien, j, FACULTATIFS.get(rel, ()))
    S.atelier_ecrire(rel, j)


MILIEUX = ('village', 'foret', 'route', 'grotte', 'lac', 'montagne', 'plage', 'ligue')
MOTIFS_MUR = ('uni', 'rayures', 'pois', 'losanges', 'etoiles', 'briques', 'pierre', 'lambris', 'planches', 'fleurs', 'carreaux',
              'shoji', 'vagues', 'sapins', 'coeurs', 'bande')                                                             # maison.h
SOLS_MAISON = ('parquet', 'parquet-clair', 'carrelage', 'carrelage-bleu', 'tapis-rose', 'tapis-bleu', 'tapis-vert', 'paillasson',
               'tatami', 'pierre', 'parquet-sombre', 'marbre', 'terre-battue', 'parquet-blanc', 'parquet-acajou', 'damier', 'carrelage-vert',
               'moquette-grise', 'moquette-violette', 'tomettes', 'tapis-noel', 'moquette-arcade')      # SOLS_INT de source/maison.h
JEUX_BORNES = ('baies', 'bulles', 'memoire', 'course', 'rythme', 'peche', 'cache', 'puzzle', 'briques', 'labyrinthe', 'etoiles', 'gelees', 'pince')                                                                   # minijeux.h
SORTES_OBJETS = ('capture', 'soin', 'rappel', 'bonbon', 'repousse', 'fuite', 'evolution', 'cle', 'friandise', 'graine', 'meuble', 'plat', 'ingredient', 'collection',
                 'tenu', 'parchemin', 'faune')
EFFETS_TENUS = ('attaque', 'defense', 'vitesse', 'type', 'critique', 'restes', 'baie', 'remede', 'ceinture', 'xp', 'amitie')
COMPTEURS_JEU = ('attraper', 'vaincre', 'recolter', 'pecher', 'cuisiner', 'marcher', 'calin', 'jouer', 'fabriquer', 'planter', 'arroser',
             'recolte-jardin', 'ouvrir-etabli', 'ouvrir-cuisine', 'ouvrir-ranch', 'ranch-placer', 'enclos-placer', 'ranch-produit',
             'ouvrir-cartes', 'ouvrir-deck', 'duel-joue', 'duel-gagne', 'booster', 'carte-photo', 'route-cartes', 'talkie', 'acheter',
             'meuble', 'ouvrir-missions', 'ouvrir-aventures', 'expedition', 'ouvrir-carte', 'ouvrir-equipe', 'ouvrir-sac', 'ouvrir-carnet',
             'ouvrir-collections', 'ouvrir-competences', 'ouvrir-succes', 'ouvrir-pedia', 'ouvrir-panneau', 'terrain', 'champs', 'ranch',
             'enclos', 'missions', 'equipe', 'cartes', 'miner', 'coudre', 'beaute', 'quetes', 'missions-jour', 'missions-semaine', 'ngplus')
DUEL_EFFETS = {'sort': ('soin', 'degats', 'degats-tous', 'soin-animones', 'pioche', 'attaque', 'bouclier', 'echange', 'capture',
                        'endormir', 'empoisonner', 'bruler-tous', 'grandir', 'energie', 'guerir', 'voler-energie', 'dissiper'),
               'objet': ('pv', 'attaque', 'cape', 'plume', 'couronne', 'epines', 'regenere', 'lanterne', 'doudou'),
               'piege': ('filet', 'contre', 'embuscade', 'miroir', 'tourbillon', 'berceuse', 'voleur'),
               'terrain': ('terrain', 'terrain-soin', 'terrain-abri', 'terrain-source'), 'meteo': ('meteo', 'meteo-soin', 'meteo-tempete', 'meteo-energie')}
DUEL_CAPACITES = ('premier-coup', 'bouclier', 'regeneration', 'piquant', 'intimidant', 'croissance', 'fureur', 'plongee', 'batterie', 'harmonie', 'maree')
DUEL_POUVOIRS = ('meneur', 'gardien', 'guerisseur', 'source', 'sage')
DUEL_ATTAQUES = ('brulure', 'poison', 'sommeil', 'draine', 'soin', 'affaiblir', 'renfort', 'double', 'percer')
DUEL_BOOSTERS = {'standard': 300, 'elementaire': 450, 'premium': 800}
TALENTS = {'': 'Aucun', 'courage': 'Courage', 'robuste': 'Robuste', 'guerison': 'Petit soin', 'regeneration': 'Régénération',
           'vif': 'Vif', 'piquant': 'Piquant', 'chanceux': 'Chanceux', 'immunite': 'Immunité', 'affectueux': 'Affectueux',
           'ramasseur': 'Ramasseur', 'specialiste': 'Spécialiste', 'intimidant': 'Intimidant',
           'absorbe-onde': 'Absorbe-onde', 'fourrure': 'Fourrure épaisse', 'rancunier': 'Rancunier', 'eblouissant': 'Éblouissant',
           'serein': 'Serein', 'perce-armure': 'Perce-armure', 'sang-froid': 'Sang-froid', 'adepte-meteo': 'Adepte du temps'}


def f_types(c):
    """Toute la liste des types et le tableau des forces et faiblesses, en une fois."""
    liste, vus = [], set()
    for t in c.get('types') or []:
        tid = str(t.get('id', '')).strip().lower()
        if not ID_OK.match(tid):
            return {'erreur': "Identifiant de type invalide : « %s » (minuscules, sans accent ni espace)." % tid}
        if tid in vus:
            return {'erreur': "Le type « %s » est en double." % tid}
        vus.add(tid)
        coul = str(t.get('couleur', '#cccccc'))
        if not re.match(r'^#[0-9a-fA-F]{6}$', coul):
            coul = '#cccccc'
        liste.append({'id': tid, 'nom': str(t.get('nom', tid))[:20] or tid, 'couleur': coul.lower()})
    if not liste:
        return {'erreur': "Il faut au moins un type."}
    if len(liste) > 16:
        return {'erreur': "Le jeu accepte 16 types au maximum."}
    # un type encore utilisé ne peut pas disparaître
    utilise = []
    for i in _especes():
        cj = _fiche(i)
        utilise += ['%s (%s)' % (cj.get('nom', i), t) for t in cj.get('types', []) if t not in vus]
    try:
        for a in _lire('attaques.json'):
            if a.get('type') not in vus:
                utilise.append('%s (%s)' % (a.get('nom', a.get('id')), a.get('type')))
    except Exception:          # noqa: BLE001
        pass
    if utilise:
        return {'erreur': "Ce type sert encore à : " + ', '.join(utilise[:8]) + ('...' if len(utilise) > 8 else '')}
    table = {}
    for a, ligne in (c.get('table') or {}).items():
        if a not in vus or not isinstance(ligne, dict):
            continue
        table[a] = {}
        for d, v in ligne.items():
            try:
                v = float(v)
            except (TypeError, ValueError):
                continue
            if d in vus and v != 1 and 0 <= v <= 4:
                table[a][d] = int(v) if v == int(v) else v
    for t in liste:
        table.setdefault(t['id'], {})
    try:
        ancien = _lire('types.json')
    except Exception:          # noqa: BLE001
        ancien = {}
    out = {'types': liste, '_aide': ancien.get('_aide', "table[attaque][défenseur] = multiplicateur (2 = super efficace, 0.5 = peu efficace, 0 = aucun effet). Absent = 1."),
           'table': table}
    _ecrire('types.json', out)
    return {'ok': 1}


def f_quete(c):
    q = c.get('quete') or {}
    qid = str(q.get('id', '')).strip().lower()
    if not ID_OK.match(qid):
        return {'erreur': "L'identifiant doit être en minuscules, sans accent ni espace (ex. tarte-mamie)."}
    def etape(ob):
        t = ob.get('type') if ob.get('type') in ('objet', 'drapeau', 'attraper', 'especes', 'compteur') else 'objet'
        obj = {'type': t}
        if t == 'compteur':
            obj['compteur'] = ob.get('compteur') if ob.get('compteur') in COMPTEURS_JEU else 'attraper'
        elif t == 'objet':
            obj['objet'] = str(ob.get('objet', ''))[:27]
        elif t == 'drapeau':
            obj['drapeau'] = str(ob.get('drapeau', ''))[:60]
        elif t == 'attraper':
            obj['espece'] = str(ob.get('espece', ''))[:27]
        if t != 'drapeau':
            obj['nombre'] = _borne(ob.get('nombre'), 1, 999, 1)
        if ob.get('texte'):
            obj['texte'] = str(ob['texte'])[:150]
        if ob.get('carte'):
            obj['carte'] = str(ob['carte'])[:38]
        return obj
    etapes = [etape(e) for e in (q.get('etapes') or []) if isinstance(e, dict)][:20]
    obj = etapes[0] if etapes else etape(q.get('objectif') or {})
    t = obj['type']
    r = q.get('recompense') or {}
    rec = {}
    if r.get('objet'):
        rec['objet'] = '%s:%d' % (str(r['objet']).split(':')[0][:27], _borne(r.get('nombre') or (str(r['objet']).split(':') + ['1'])[1], 1, 99, 1))
    if r.get('argent'):
        rec['argent'] = _borne(r.get('argent'), 0, 99999, 0)
    if r.get('drapeau'):
        rec['drapeau'] = str(r['drapeau'])[:60]
    out = {'id': qid, 'nom': str(q.get('nom', qid))[:40] or qid, 'description': str(q.get('description', ''))[:250],
           'objectif': obj, 'prendre': bool(q.get('prendre')) and any(e['type'] == 'objet' for e in (etapes or [obj])), 'recompense': rec}
    if len(etapes) > 1:
        out['etapes'] = etapes
    if q.get('apres') and str(q['apres']) != qid:
        out['apres'] = str(q['apres'])[:30]
    try:
        j = _lire('quetes.json')
    except Exception:      # noqa: BLE001
        j = {'quetes': []}
    liste = [x for x in j.get('quetes', []) if x.get('id') != qid]
    if len(liste) >= 200:
        return {'erreur': "Le jeu accepte 200 quêtes au maximum."}
    place = next((i for i, x in enumerate(j.get('quetes', [])) if x.get('id') == qid), len(liste))
    liste.insert(place, out)
    j['quetes'] = liste
    _ecrire('quetes.json', j)
    return {'ok': 1, 'quete': out}


def f_jardin(c):
    """Les plantes du jardin : la graine qu'on plante, ce qu'on récolte, le temps qu'elle met à pousser."""
    objets = _objets()
    plantes, vus = [], set()
    for p in (c.get('plantes') or [])[:48]:             # MAXPLANTES dans jardin.h
        pid = str(p.get('id', '')).strip().lower()
        if not ID_OK.match(pid) or pid in vus:
            return {'erreur': "Chaque plante a besoin d'un identifiant différent, en minuscules sans accent (ex. baie)."}
        if p.get('graine') not in objets or p.get('recolte') not in objets:
            return {'erreur': "La plante « %s » doit avoir une graine et une récolte qui existent dans les objets." % (p.get('nom') or pid)}
        vus.add(pid)
        q = {'id': pid, 'nom': str(p.get('nom', pid))[:36] or pid, 'graine': p['graine'], 'recolte': p['recolte'],
             'quantite': _borne(p.get('quantite'), 1, 20, 2), 'minutes': _borne(p.get('minutes'), 1, 10080, 30)}
        q['couleur'] = str(p['couleur']).lower() if re.match(r'^#[0-9a-fA-F]{6}$', str(p.get('couleur', ''))) else '#e8506a'
        sa = [x for x in ('hiver', 'printemps', 'ete', 'automne') if x in (p.get('saisons') or [])]
        if sa and len(sa) < 4:            # rien (ou les quatre) : toute l'année
            q['saisons'] = sa
        plantes.append(q)
    j = {'_aide': "Les plantes du jardin (réglées dans l'atelier, onglet Jardin). saisons : quand elles poussent dehors (rien = toute l'année ; à l'intérieur, tout pousse).", 'plantes': plantes}
    _ecrire('jardin.json', j)
    return {'ok': 1}


def f_recettes(c):
    """Les recettes de cuisine : des ingrédients du sac donnent un plat."""
    objets = _objets()
    def liste(txt, maxi):
        out = []
        for t in str(txt or '').split(','):
            t = t.strip()
            if not t:
                continue
            oid, _, n = t.partition(':')
            if oid.strip() not in objets:
                return None
            out.append('%s:%d' % (oid.strip(), _borne(n or 1, 1, 99, 1)))
        return out[:maxi]
    recettes, vus = [], set()
    for r in (c.get('recettes') or [])[:220]:           # MAXRECETTES (240) de source/vie.h, moins les améliorations d'outils
        ing, don = liste(r.get('ingredients'), 4), liste(r.get('donne'), 1)
        tenue = str(r.get('tenue') or '').strip() if r.get('lieu') == 'couture' else ''
        if tenue and not re.match(r'^(cheveux|haut|bas|chaussures|chapeau|accessoire):.{1,40}$', tenue):
            return {'erreur': "Une tenue s'écrit « partie:nom de la forme » (ex. haut:Kimono)."}
        if not ing or not (don or tenue):
            return {'erreur': "Chaque recette a besoin d'ingrédients et d'un plat qui existent dans les objets (ex. baie-douce:3)."}
        rid = str(r.get('id', '')).strip().lower()
        k = rid if ID_OK.match(rid) else ({'etabli': 'etabli-', 'couture': 'couture-'}.get(r.get('lieu'), '')) + (don[0].split(':')[0] if don else re.sub(r'[^a-z0-9]+', '-', tenue.lower()))
        while k in vus:
            k += '-2'
        vus.add(k)
        rc = {'id': k, 'ingredients': ', '.join(ing)}
        if don:
            rc['donne'] = don[0]
        if tenue:
            rc['tenue'] = tenue
        if r.get('lieu') in ('etabli', 'couture'):
            rc['lieu'] = r['lieu']
        if _borne(r.get('niveau'), 1, 12, 1) > 1:
            rc['niveau'] = _borne(r.get('niveau'), 1, 12, 1)      # le niveau d'Artisanat (établi) ou de Cuisine qu'il faut
        if _borne(r.get('xp'), 0, 1000, 0):
            rc['xp'] = _borne(r.get('xp'), 0, 1000, 0)
        if r.get('plan') is True:
            rc['plan'] = True                                    # cachée tant que le joueur n'a pas le plan (commandes des habitants, maison)
        recettes.append(rc)
    j = {'_aide': "Les recettes : ingredients « objet:nombre, ... », donne « objet:nombre ». lieu = cuisine (la cuisinière) ou etabli (l'établi). "
                  "niveau : le niveau de Cuisine ou d'Artisanat qu'il faut ; xp : l'expérience gagnée (rien : selon le niveau). "
                  "lieu = couture (la machine à coudre) : « tenue » « partie:nom de la forme » (ex. haut:Kimono) coud une tenue au lieu de donner un objet.",
         'recettes': recettes}
    _ecrire('recettes.json', j)
    return {'ok': 1}


def f_badges(c):
    """Les arènes et leurs badges (badges.h) : le champion qui pose « badge-<id> » le donne."""
    types = _types()
    badges, vus = [], set()
    for b in (c.get('badges') or [])[:32]:                 # MAXBADGES dans badges.h
        bid = str(b.get('id', '')).strip().lower()
        if not ID_OK.match(bid) or bid in vus:
            return {'erreur': "Chaque badge a besoin d'un identifiant différent, en minuscules sans accent (ex. vague)."}
        vus.add(bid)
        col = lambda k, d: str(b[k]).lower() if re.match(r'^#[0-9a-fA-F]{6}$', str(b.get(k, ''))) else d
        badges.append({'id': bid, 'nom': str(b.get('nom', '') or bid)[:38], 'region': _borne(b.get('region'), 1, 4, 1),
                       'ville': str(b.get('ville', ''))[:46], 'champion': str(b.get('champion', ''))[:38],
                       'type': b.get('type') if b.get('type') in types else '',
                       'couleur': col('couleur', '#ffd86b'), 'couleur2': col('couleur2', '#fff3c0')})
    try:
        regions = _lire('badges.json').get('regions') or _lire('monde.json').get('regions') or []
    except Exception:      # noqa: BLE001
        regions = []
    j = {'_aide': "Les badges des arènes. Un badge est gagné quand le drapeau « badge-<id> » est posé (le drapeau du champion de l'arène). "
                  "« badges-r<région>-<n> » est posé quand on a n badges de la région.", 'regions': regions, 'badges': badges}
    _ecrire('badges.json', j)
    return {'ok': 1}


def f_maison(c):
    """La maison du joueur : les façades du Village des Joueurs, les sols et les murs de l'intérieur."""
    bat, sols = set(_batiments()), SOLS_MAISON
    out = {}
    for cle, maxi in (('facades', 40), ('sols', 40), ('murs', 40)):          # MAXSTYLEM dans maison.h
        L, vus = [], set()
        for x in (c.get(cle) or [])[:maxi]:
            xid = str(x.get('id', '')).strip().lower()
            if not ID_OK.match(xid) or xid in vus:
                return {'erreur': "Chaque choix a besoin d'un identifiant différent (%s)." % cle}
            vus.add(xid)
            o = {'id': xid, 'nom': str(x.get('nom', '') or xid)[:38]}
            if cle == 'facades' and xid not in bat:
                return {'erreur': "La façade « %s » n'est pas un bâtiment que le jeu sait dessiner." % xid}
            if cle == 'sols':
                o['tuile'] = str(x.get('tuile', xid))
                if o['tuile'] not in sols:
                    return {'erreur': "Le sol « %s » n'est pas un sol que le jeu sait dessiner." % o['nom']}
            if cle == 'murs':
                for k, d in (('couleur', '#f3e6d0'), ('couleur2', '#e6d4b8')):
                    o[k] = str(x[k]).lower() if re.match(r'^#[0-9a-fA-F]{6}$', str(x.get(k, ''))) else d
                o['motif'] = x.get('motif') if x.get('motif') in MOTIFS_MUR else 'uni'
            L.append(o)
        if not L:
            return {'erreur': "Il faut au moins un choix pour les %s." % cle}
        out[cle] = L
    j = {'_aide': "La maison du joueur. facades : les bâtiments qu'on peut choisir au Village des Joueurs (une tuile de batiments.png). "
                  "sols : une tuile de interieur-sol.png. murs : couleur, deuxième couleur et motif (%s)." % ', '.join(MOTIFS_MUR)}
    j.update(out)
    _ecrire('maison.json', j)
    return {'ok': 1}


def f_minijeux(c):
    """Les mini-jeux des bornes (leur durée, les pièces gagnées) et les concours de la semaine ou de saison."""
    objets = _objets()
    jeux = []
    for x in (c.get('jeux') or []):
        if x.get('id') in JEUX_BORNES and x['id'] not in {j['id'] for j in jeux}:
            jeux.append({'id': x['id'], 'nom': str(x.get('nom', '') or x['id'])[:38], 'aide': str(x.get('aide', ''))[:158],
                         'secondes': _borne(x.get('secondes'), 10, 600, 45), 'pieces': _borne(x.get('pieces'), 0, 50, 4)})
    concours, vus = [], set()
    for x in (c.get('concours') or [])[:12]:               # MJ_CONC dans minijeux.h
        cid = str(x.get('id', '')).strip().lower()
        if not ID_OK.match(cid) or cid in vus:
            return {'erreur': "Chaque concours a besoin d'un identifiant différent, en minuscules sans accent."}
        if x.get('jeu') not in JEUX_BORNES:
            return {'erreur': "Le concours « %s » doit choisir un jeu." % cid}
        vus.add(cid)
        o = {'id': cid, 'nom': str(x.get('nom', '') or cid)[:46], 'jeu': x['jeu']}
        for k in ('du', 'au'):
            if re.match(r'^\d\d-\d\d$', str(x.get(k, ''))):
                o[k] = x[k]
        prix = [p.strip() for p in (x.get('prix') or [])[:3] if str(p).split(':')[0].strip() in objets]
        o['prix'] = ['%s:%d' % (p.split(':')[0].strip(), _borne(p.split(':')[1] if ':' in p else 1, 1, 99, 1)) for p in prix]
        concours.append(o)
    j = {'_aide': "Les mini-jeux des bornes (objet de carte « minijeu », propriété jeu) : secondes = durée, pieces = pièces par point. "
                  "Les concours (objet « concours ») : le meilleur score de la semaine au jeu choisi ; du/au (mois-jour) pour un concours de saison ; "
                  "prix = ce que gagnent les trois premiers de la semaine passée.", 'jeux': jeux, 'concours': concours}
    _ecrire('minijeux.json', j)
    return {'ok': 1}


def f_duel(c):
    """Le Duel d'Animones (duel.h) : les règles, le booster, les extensions de cartes et les joueurs de cartes."""
    especes = _especes()
    types = _types()
    r = c.get('regles') or {}
    regles = {'pv': _borne(r.get('pv'), 1, 99, 20), 'main': _borne(r.get('main'), 1, 8, 4), 'deck': _borne(r.get('deck'), 8, 40, 20),
              'copies': _borne(r.get('copies'), 1, 4, 2), 'energieTour': _borne(r.get('energieTour'), 1, 9, 2),
              'energieMax': _borne(r.get('energieMax'), 1, 9, 7), 'posesParTour': _borne(r.get('posesParTour'), 1, 3, 1),
              'animonesMax': _borne(r.get('animonesMax'), 4, 40, 12), 'decks': _borne(r.get('decks'), 1, 10, 5)}
    b = c.get('booster') or {}
    booster = {'prix': _borne(b.get('prix'), 0, 99999, 300), 'cartes': _borne(b.get('cartes'), 1, 8, 5)}
    bs = c.get('boosters') or {}
    boosters = {k: {'prix': _borne((bs.get(k) or {}).get('prix'), 0, 99999, v), 'cartes': _borne((bs.get(k) or {}).get('cartes'), 3, 8, 5),
                    'actif': (bs.get(k) or {}).get('actif', True) is not False}       # décoché dans l'atelier : plus vendu
                for k, v in DUEL_BOOSTERS.items()}
    boosters['brillante'] = _borne(bs.get('brillante'), 2, 1000, 20); boosters['recompense'] = _borne(bs.get('recompense'), 0, 9999, 50)
    exts, vus, ids = [], set(), set()
    for e in (c.get('extensions') or [])[:16]:                   # MAXEXD dans duel.h
        eid = str(e.get('id', '')).strip().lower()
        if not ID_OK.match(eid) or eid in vus:
            return {'erreur': "Chaque extension a besoin d'un identifiant différent, en minuscules sans accent."}
        vus.add(eid)
        cartes = []
        for x in (e.get('cartes') or []):
            cid = str(x.get('id', '')).strip().lower()
            if not ID_OK.match(cid) or cid in ids:
                return {'erreur': "Carte « %s » : il faut un identifiant différent pour chaque carte." % cid}
            ids.add(cid)
            o = {'id': cid, 'sorte': x.get('sorte') if x.get('sorte') in DUEL_EFFETS else 'animone', 'cout': _borne(x.get('cout'), 0, 9, 1),
                 'rarete': x.get('rarete') if x.get('rarete') in ('commune', 'rare', 'legendaire') else 'commune'}
            if o['sorte'] == 'animone':
                if x.get('espece') not in especes:
                    return {'erreur': "Carte « %s » : l'Animone « %s » n'existe pas." % (cid, x.get('espece'))}
                o['espece'] = x['espece']
                if x.get('type') in types:
                    o['type'] = x['type']
                o['attaque'] = _borne(x.get('attaque'), 0, 30, 2); o['pv'] = _borne(x.get('pv'), 1, 30, 2)
                if x.get('capacite') in DUEL_CAPACITES:
                    o['capacite'] = x['capacite']
                if x.get('pouvoir') in DUEL_POUVOIRS:
                    o['pouvoir'] = x['pouvoir']
                atts = []
                for a in (x.get('attaques') or [])[:2]:            # 1 ou 2 : la 2e (spéciale) coûte de l'énergie et peut avoir un effet
                    at = {'nom': str(a.get('nom', '') or 'Attaque')[:22], 'cout': _borne(a.get('cout'), 0, 5, 0), 'degats': _borne(a.get('degats'), 0, 9, 0)}
                    if a.get('effet') in DUEL_ATTAQUES:
                        at['effet'] = a['effet']; at['valeur'] = _borne(a.get('valeur'), 1, 9, 1)
                    atts.append(at)
                if atts:
                    o['attaques'] = atts
                if x.get('evolueDe') in especes:                 # une évolution : posée sur sa forme de base, pour coutEvo
                    o['evolueDe'] = x['evolueDe']; o['coutEvo'] = _borne(x.get('coutEvo'), 0, o['cout'], max(1, o['cout'] - 2))
            else:
                effets = DUEL_EFFETS[o['sorte']]
                o['nom'] = str(x.get('nom', '') or cid)[:34]
                o['effet'] = x.get('effet') if x.get('effet') in effets else effets[0]
                o['valeur'] = _borne(x.get('valeur'), 1, 20, 1); o['texte'] = str(x.get('texte', ''))[:138]
                if o['sorte'] in ('terrain', 'meteo'):
                    if x.get('type') not in types:
                        return {'erreur': "Carte « %s » : choisis le type qu'elle renforce." % cid}
                    o['type'] = x['type']
                if o['sorte'] == 'meteo' and x.get('malus') in types:
                    o['malus'] = x['malus']
            cartes.append(o)
        ex = {'id': eid, 'nom': str(e.get('nom', '') or eid)[:38], 'symbole': _borne(e.get('symbole'), 0, 15, len(exts)),
              'couleur': str(e.get('couleur', '') or '')[:7], 'theme': str(e.get('theme', '') or '')[:95],
              'mecanique': str(e.get('mecanique', '') or '')[:210], 'cartes': cartes}
        if e.get('active', True) is False:                   # retirée : plus de boosters ni de récompenses (les cartes restent aux joueurs)
            ex['active'] = False
        if isinstance(e.get('maree'), list):                 # la marée (édition Marées) : les types qu'elle porte, un par tour
            mt = [t for t in e['maree'] if t in types][:6]
            if mt:
                ex['maree'] = mt
        exts.append(ex)
    if len(ids) > 900:                                           # MAXCD dans duel.h
        return {'erreur': "900 cartes au plus, toutes extensions comprises."}
    dresseurs = []
    for x in (c.get('dresseurs') or [])[:64]:                    # MAXDD dans duel.h
        if not str(x.get('carte', '')).strip():
            continue
        o = {'carte': str(x['carte']).strip(), 'nom': str(x.get('nom', '') or 'Joueur de cartes')[:38], 'sprite': str(x.get('sprite', '') or 'garcon')[:30],
             'niveau': _borne(x.get('niveau'), 1, 5, 1), 'texte': str(x.get('texte', ''))[:298], 'argent': _borne(x.get('argent'), 0, 99999, 60)}
        if x.get('champion'):
            o['champion'] = True
        for k in ('x', 'y'):
            if str(x.get(k, '')).strip() not in ('', '-1'):
                o[k] = _borne(x.get(k), 0, 255, 0)
        if x.get('deck'):
            o['deck'] = [str(d) for d in x['deck'] if str(d) in ids][:40]
        dresseurs.append(o)
    try:
        ancien = _lire('duel.json')
    except Exception:      # noqa: BLE001
        ancien = {}
    j = {'_aide': ancien.get('_aide', "Duel d'Animones (le mini-jeu de cartes) : voir docs/CREER-DU-CONTENU.md."),
         'regles': regles, 'booster': booster, 'boosters': boosters, 'extensions': exts, 'dresseurs': dresseurs}
    _ecrire('duel.json', j)
    return {'ok': 1}


def f_missions(c):
    """Les missions du jour : 3 tirées chaque jour parmi celles-ci."""
    objets = _objets()
    sortes = ('attraper', 'vaincre', 'recolter', 'pecher', 'cuisiner', 'marcher', 'calin', 'jouer', 'fabriquer', 'compteur')
    missions, vus = [], set()
    for m in (c.get('missions') or [])[:80]:
        mid = str(m.get('id', '')).strip().lower()
        if not ID_OK.match(mid) or mid in vus:
            return {'erreur': "Chaque mission a besoin d'un identifiant différent, en minuscules sans accent."}
        if m.get('sorte') not in sortes:
            return {'erreur': "La mission « %s » a une sorte inconnue." % mid}
        if m.get('sorte') == 'compteur' and not str(m.get('cible', '')).strip():
            return {'erreur': "La mission « %s » compte un compteur : choisis lequel (cible)." % mid}
        vus.add(mid)
        mn = _borne(m.get('min'), 1, 999999, 1)
        o = {'id': mid, 'texte': str(m.get('texte', ''))[:90] or 'Mission', 'sorte': m['sorte'], 'cible': str(m.get('cible', ''))[:26],
             'min': mn, 'max': max(mn, _borne(m.get('max'), 1, 999999, mn)), 'argent': _borne(m.get('argent'), 0, 99999, 0)}
        rc = str(m.get('recompense', ''))
        if rc and rc.split(':')[0] in objets:
            o['recompense'] = '%s:%d' % (rc.split(':')[0], _borne(rc.split(':')[1] if ':' in rc else 1, 1, 99, 1))
        if m.get('semaine'):
            o['semaine'] = True          # une mission de la semaine (progression.h)
        missions.append(o)
    j = {'_aide': "Les missions du jour et de la semaine (onglet Missions de l'atelier).", 'missions': missions}
    _ecrire('missions.json', j)
    return {'ok': 1}


def f_tutoriels(c):
    """Les tutoriels (tutoriels.json) : leurs réglages et la liste, en entier."""
    try:
        objets = {o.get('id') for o in _lire('objets.json').get('objets', [])}
        quetes = {q.get('id') for q in _lire('quetes.json').get('quetes', [])}
    except Exception:      # noqa: BLE001
        objets, quetes = set(), set()
    def coupe(s, n):        # n octets au plus (le jeu garde des tableaux de taille fixe), sans couper une lettre
        b = str(s or '').encode('utf-8')[:n]
        return b.decode('utf-8', 'ignore')
    def don(v):
        v = str(v or '')
        o = v.split(':')[0]
        return '%s:%d' % (o, _borne(v.split(':')[1] if ':' in v else 1, 1, 99, 1)) if o in objets else ''
    rg = c.get('reglages') or {}
    reglages = {'actif': bool(rg.get('actif', True)), 'en_meme_temps': _borne(rg.get('en_meme_temps'), 1, 10, 3),
                'bandeau': bool(rg.get('bandeau', True)), 'passer': bool(rg.get('passer', True)),
                'pause': _borne(rg.get('pause'), 1, 120, 4), 'qui': coupe(rg.get('qui') or 'Professeur Tilleul', 31)}
    conds = ('drapeau', 'pasdrapeau', 'objet', 'quete', 'jour', 'nuit', 'visite', 'compteur', 'enligne', 'talkie', 'studio')
    liste, vus = [], set()
    for t in (c.get('tutoriels') or [])[:40]:
        tid = str(t.get('id', '')).strip().lower()
        if not ID_OK.match(tid) or tid in vus:
            return {'erreur': "Chaque tutoriel a besoin d'un identifiant différent, en minuscules sans accent (ex. tuto-jardin)."}
        if tid in quetes:
            return {'erreur': "« %s » est déjà l'identifiant d'une quête : choisis-en un autre." % tid}
        vus.add(tid)
        etapes = []
        for e in (t.get('etapes') or [])[:12]:
            ty = e.get('type') if e.get('type') in ('compteur', 'objet', 'drapeau', 'attraper', 'especes') else 'compteur'
            o = {'type': ty}
            if ty == 'compteur':
                if e.get('compteur') not in COMPTEURS_JEU:
                    return {'erreur': "Le tutoriel « %s » compte « %s », que le jeu ne connaît pas." % (tid, e.get('compteur'))}
                o['compteur'] = e['compteur']
            elif ty == 'objet':
                o['objet'] = str(e.get('objet', ''))[:27]
            elif ty == 'drapeau':
                o['drapeau'] = str(e.get('drapeau', ''))[:60]
            elif ty == 'attraper':
                o['espece'] = str(e.get('espece', ''))[:27]
            if ty != 'drapeau':
                o['nombre'] = _borne(e.get('nombre'), 1, 99999, 1)
            o['texte'] = coupe(e.get('texte'), 88)
            if e.get('aide'):
                o['aide'] = coupe(e['aide'], 218)
            etapes.append(o)
        if not etapes:
            return {'erreur': "Le tutoriel « %s » n'a aucune étape." % tid}
        r = t.get('recompense') or {}
        rec = {}
        if don(r.get('objet')):
            rec['objet'] = don(r.get('objet'))
        if r.get('argent'):
            rec['argent'] = _borne(r.get('argent'), 0, 99999, 0)
        if r.get('drapeau'):
            rec['drapeau'] = str(r['drapeau'])[:40]
        out = {'id': tid, 'nom': coupe(t.get('nom') or tid, 47), 'description': coupe(t.get('description'), 239)}
        if t.get('actif') is False:
            out['actif'] = False
        for k, n in (('qui', 31), ('debut', 299), ('fin', 239)):
            if t.get(k):
                out[k] = coupe(t[k], n)
        if t.get('apres'):
            out['apres'] = str(t['apres'])[:30]
        si = t.get('si')
        if isinstance(si, dict) and si.get('type') in conds:
            out['si'] = {k: v for k, v in si.items() if k in ('type', 'drapeau', 'objet', 'nombre', 'quete', 'etat', 'carte', 'compteur')}
        if don(t.get('cadeau')):
            out['cadeau'] = don(t.get('cadeau'))
        out['etapes'] = etapes
        out['recompense'] = rec
        liste.append(out)
    j = {'_aide': "Les tutoriels : des quêtes qui commencent toutes seules (après « apres », si la condition « si » est vraie), "
                  "avec un conseil par étape, et qui se terminent toutes seules avec leur récompense. Atelier → Tutoriels.",
         'reglages': reglages, 'tutoriels': liste}
    _ecrire('tutoriels.json', j)
    return {'ok': 1}


def f_guide(c):
    """Le guide du joueur (guide.json) : Options → Guide du joueur dans le jeu. 24 sections au plus (titre < 64 octets, texte < 2400)."""
    def coupe(s, n):        # n octets au plus (le jeu garde des tableaux de taille fixe), sans couper une lettre
        return str(s or '').replace('\r', '').encode('utf-8')[:n].decode('utf-8', 'ignore')
    sections = []
    for x in (c.get('sections') or [])[:24]:
        t, tx = coupe(x.get('titre'), 63).strip(), coupe(x.get('texte'), 2399).strip()
        if t or tx:
            sections.append({'titre': t, 'texte': tx})
    if not sections:
        return {'erreur': "Le guide a besoin d'au moins une section."}
    j = {'_aide': "Le guide du joueur : Options → Guide du joueur dans le jeu. Une section = un titre et un texte ; "
                  "chaque ligne du texte est un paragraphe, une ligne qui commence par « - » est une puce. Atelier → Guide du joueur.",
         'sections': sections}
    _ecrire('guide.json', j)
    return {'ok': 1}


def f_succes(c):
    """Les médailles, et les tenues fermées qu'elles débloquent (ou qu'on achète)."""
    objets = _objets()
    sortes = ('attraper', 'vaincre', 'recolter', 'pecher', 'cuisiner', 'marcher', 'calin', 'jouer', 'fabriquer', 'pris', 'zones', 'gardiens', 'missions', 'niveau', 'drapeau',
              'compteur', 'badges', 'vus', 'argent')
    liste, vus = [], set()
    for s in (c.get('succes') or [])[:80]:
        sid = str(s.get('id', '')).strip().lower()
        if not ID_OK.match(sid) or sid in vus:
            return {'erreur': "Chaque médaille a besoin d'un identifiant différent, en minuscules sans accent."}
        if s.get('sorte') not in sortes:
            return {'erreur': "La médaille « %s » a une sorte inconnue." % sid}
        vus.add(sid)
        o = {'id': sid, 'nom': str(s.get('nom', sid))[:38] or sid, 'description': str(s.get('description', ''))[:98],
             'sorte': s['sorte'], 'but': _borne(s.get('but'), 1, 999999, 1)}
        if s.get('cible'):
            o['cible'] = str(s['cible'])[:38]
        rc = str(s.get('recompense', ''))
        if rc and rc.split(':')[0] in objets:
            o['recompense'] = '%s:%d' % (rc.split(':')[0], _borne(rc.split(':')[1] if ':' in rc else 1, 1, 99, 1))
        if _borne(s.get('argent'), 0, 999999, 0):
            o['argent'] = _borne(s.get('argent'), 0, 999999, 0)
        if str(s.get('titre') or '').strip():
            o['titre'] = str(s['titre']).strip()[:38]          # le titre de joueur gagné (progression.h)
        if ':' in str(s.get('tenue') or ''):
            o['tenue'] = str(s['tenue']).strip()[:38]          # « partie:nom » : la tenue débloquée
        liste.append(o)
    _ecrire('succes.json', {'succes': liste})
    return {'ok': 1}


def f_raid(c):
    """Le raid du week-end : quel Animone géant, combien de PV pour tous les joueurs, quels jours, la récompense."""
    especes = _especes()
    objets = _objets()
    if c.get('espece') not in especes:
        return {'erreur': "Choisis l'Animone géant."}
    j = {'_aide': "Le raid du week-end (onglet Raid de l'atelier). jours : 0 = lundi ... 6 = dimanche.",
         'actif': bool(c.get('actif')), 'espece': c['espece'], 'niveau': _borne(c.get('niveau'), 1, 100, 40),
         'pv': _borne(c.get('pv'), 100, 10000000, 3000), 'jours': sorted({_borne(x, 0, 6, 5) for x in (c.get('jours') or [5, 6])}),
         'argent': _borne(c.get('argent'), 0, 999999, 0), 'texte': str(c.get('texte', ''))[:200]}
    rc = str(c.get('recompense', ''))
    if rc and rc.split(':')[0] in objets:
        j['recompense'] = '%s:%d' % (rc.split(':')[0], _borne(rc.split(':')[1] if ':' in rc else 1, 1, 99, 1))
    _ecrire('raid.json', j)
    if c.get('recommencer'):
        try:
            os.remove(os.path.join(S.DONNEES, 'raid.json'))
        except OSError:
            pass
    return {'ok': 1}


def f_fetes(c):
    """Les fêtes de saison : des dates, des Animones en plus, des bonus d'XP et de pièces, un cadeau."""
    objets = _objets()
    especes = _especes()
    date = re.compile(r'^(0[1-9]|1[0-2])-(0[1-9]|[12][0-9]|3[01])$')
    fetes, vus = [], set()
    for f in (c.get('fetes') or [])[:24]:
        fid = str(f.get('id', '')).strip().lower()
        if not ID_OK.match(fid) or fid in vus:
            return {'erreur': "Chaque fête a besoin d'un identifiant différent, en minuscules sans accent (ex. noel)."}
        if not date.match(str(f.get('debut', ''))) or not date.match(str(f.get('fin', ''))):
            return {'erreur': "Les dates de « %s » s'écrivent mois-jour, par exemple 12-20." % (f.get('nom') or fid)}
        vus.add(fid)
        def mult(k):
            try:
                return max(0.5, min(5.0, round(float(f.get(k, 1)), 2)))
            except (TypeError, ValueError):
                return 1.0
        o = {'id': fid, 'nom': str(f.get('nom', fid))[:40] or fid, 'debut': f['debut'], 'fin': f['fin'],
             'xp': mult('xp'), 'argent': mult('argent'),
             'animones': [a for a in (f.get('animones') or []) if a in especes][:8],
             'chance': _borne(f.get('chance'), 0, 100, 25),
             'texte': str(f.get('texte', ''))[:200]}
        cd = str(f.get('cadeau', ''))
        if cd and cd.split(':')[0] in objets:
            o['cadeau'] = '%s:%d' % (cd.split(':')[0], _borne(cd.split(':')[1] if ':' in cd else 1, 1, 99, 1))
        o['couleur'] = str(f['couleur']).lower() if re.match(r'^#[0-9a-fA-F]{6}$', str(f.get('couleur', ''))) else '#ffd86b'
        fetes.append(o)
    j = {'_aide': "Les fêtes de saison (réglées dans l'atelier, onglet Fêtes).", 'fetes': fetes}
    _ecrire('fetes.json', j)
    return {'ok': 1}


def f_production(c):
    """Ce que produisent les Animones du ranch et de l'enclos, et qui jardine."""
    esp, obj = _especes(), _objets()
    prod, vus = [], set()
    for p in (c.get('producteurs') or [])[:200]:
        e, d = str(p.get('espece', '')), str(p.get('donne', ''))
        if e not in esp:
            return {'erreur': "L'Animone « %s » n'existe pas." % e}
        if d not in obj:
            return {'erreur': "L'objet « %s » n'existe pas (il se crée dans l'onglet Objets)." % d}
        if e in vus:
            return {'erreur': "« %s » produit déjà quelque chose : une seule production par Animone." % e}
        vus.add(e)
        try:
            h = max(0.25, min(168.0, round(float(p.get('heures', 4)), 2)))
        except (TypeError, ValueError):
            h = 4.0
        prod.append({'espece': e, 'donne': d, 'heures': h, 'quantite': _borne(p.get('quantite'), 1, 20, 1)})
    jd = c.get('jardiniers') or {}
    types = _types()
    j = {'_aide': "Ce que produisent les Animones du ranch (la fermière) et de l'enclos de ma maison : une fournée toutes les "
                  "« heures » (plus vite pour un très bon ami), jusqu'à « plafond » fournées en attente. Les jardiniers (ces "
                  "types, ou ces espèces) arrosent, récoltent et replantent les parcelles de mon jardin du village.",
         'plafond': _borne(c.get('plafond'), 1, 50, 6), 'producteurs': prod,
         'jardiniers': {'types': [t for t in (jd.get('types') or []) if t in types][:8],
                        'especes': [e for e in (jd.get('especes') or []) if e in esp][:64]}}
    _ecrire('production.json', j)
    return {'ok': 1}


def f_competences(c):
    out, vus = [], set()
    for k in (c.get('competences') or [])[:10]:
        cid = str(k.get('id', '')).strip().lower()
        if not ID_OK.match(cid) or cid in vus:
            return {'erreur': "Chaque compétence a besoin d'un identifiant différent (minuscules, sans accent)."}
        vus.add(cid)
        niv, prec = [], -1
        for i, n in enumerate((k.get('niveaux') or [])[:12]):
            x = 0 if i == 0 else _borne(n.get('xp'), 1, 10 ** 7, prec + 1)
            if i and x <= prec:
                return {'erreur': "« %s » : l'expérience de chaque niveau doit être plus grande que celle d'avant." % (k.get('nom') or cid)}
            prec = x
            niv.append({'xp': x, 'titre': str(n.get('titre', ''))[:26]})
        if not niv:
            niv = [{'xp': 0, 'titre': ''}]
        out.append({'id': cid, 'nom': str(k.get('nom') or cid)[:30], 'description': str(k.get('description', ''))[:118],
                    'icone': _borne(k.get('icone'), 0, 9999, 0), 'gain': _borne(k.get('gain'), 0, 1000, 5),
                    'nouveau': _borne(k.get('nouveau'), 0, 1000, 10), 'niveaux': niv})
    j = {'_aide': "Les compétences du joueur : de l'expérience à chaque action (gain), des niveaux (xp à atteindre, titre). "
                  "Les recettes de l'établi (artisanat) et de la cuisinière (cuisine) peuvent demander un niveau.",
         'competences': out}
    _ecrire('competences.json', j)
    return {'ok': 1}


def f_collections(c):
    obj = _objets()
    cats, vus = [], set()
    for k in (c.get('categories') or [])[:8]:
        cid = str(k.get('id', '')).strip().lower()
        if not ID_OK.match(cid) or cid in vus:
            return {'erreur': "Chaque collection a besoin d'un identifiant différent (minuscules, sans accent)."}
        vus.add(cid)
        r = k.get('recompense') or {}
        ro = str(r.get('objet', ''))
        if ro and ro not in obj:
            return {'erreur': "La récompense « %s » n'existe pas dans les objets." % ro}
        col = str(k.get('couleur', '#ffe27a'))
        cats.append({'id': cid, 'nom': str(k.get('nom') or cid)[:30], 'description': str(k.get('description', ''))[:110],
                     'couleur': col if re.match(r'^#[0-9a-fA-F]{6}$', col) else '#ffe27a', 'icone': _borne(k.get('icone'), 0, 9999, 2),
                     'recompense': {'argent': _borne(r.get('argent'), 0, 10 ** 7, 0), **({'objet': ro} if ro else {})}})
    tr, vt = [], set()
    for t in (c.get('trouvailles') or [])[:128]:
        tid = str(t.get('id', ''))
        if tid not in obj or tid in vt:
            return {'erreur': "La trouvaille « %s » doit être un objet (sorte « collection ») et n'apparaître qu'une fois." % tid}
        if t.get('categorie') not in vus:
            return {'erreur': "La trouvaille « %s » est dans une collection inconnue." % tid}
        vt.add(tid)
        e = {'id': tid, 'categorie': t['categorie'], 'milieux': [m for m in (t.get('milieux') or []) if m in MILIEUX],
             'moment': t.get('moment') if t.get('moment') in ('jour', 'nuit') else 'tout', 'rarete': _borne(t.get('rarete'), 1, 5, 1)}
        sa = [x for x in ('hiver', 'printemps', 'ete', 'automne') if x in (t.get('saisons') or [])]
        if sa and len(sa) < 4:
            e['saisons'] = sa
        tr.append(e)
    j = {'_aide': "Les collections : chaque jour, quelques points brillants apparaissent sur les cartes du monde (parCarte par carte). "
                  "La trouvaille dépend du milieu de la carte (son icône sur la carte du monde), du moment, des saisons et de la "
                  "rareté (1 commun à 5 légendaire). Une collection complète donne sa récompense.",
         'parCarte': _borne(c.get('parCarte'), 0, 8, 3), 'categories': cats, 'trouvailles': tr}
    _ecrire('collections.json', j)
    return {'ok': 1}


# ---------------------------------------------------------------- ce qui change vraiment en 3D
EFFETS_ATT = ('', 'atq-', 'def-', 'vit-', 'atq+', 'def+', 'vit+', 'soin', 'draine', 'poison', 'sommeil', 'para', 'brulure', 'gel', 'confusion')
ETATS_ATT = ('poison', 'sommeil', 'para', 'brulure', 'gel', 'confusion')
# les 21 effets dessinés par source/effets.h (« anim » des attaques)
ANIMS = {'coup': 'Coup', 'griffes': 'Griffes', 'flammes': 'Flammes', 'bulles': 'Bulles', 'eclaboussure': 'Éclaboussure', 'vague': 'Vague', 'feuilles': 'Feuilles',
         'vent': 'Vent', 'roches': 'Roches', 'eclair': 'Éclair', 'explosion': 'Explosion', 'lumiere': 'Lumière', 'rayon': 'Rayon', 'givre': 'Givre',
         'etoiles': 'Étoiles', 'charme': 'Charme', 'soin': 'Soin', 'poison': 'Poison', 'sommeil': 'Sommeil', 'stat-plus': 'Stat en plus', 'stat-moins': 'Stat en moins'}


def f_animone(c):
    a = c.get('animone') or {}
    cid = str(a.get('id', '')).strip().lower()
    if not ID_OK.match(cid):
        return {'erreur': "L'identifiant doit être en minuscules, sans accent ni espace (ex. flocon-bleu)."}
    types, attaques, especes = _types(), {x.get('id') for x in S._lj('attaques.json', []) or []}, _especes()
    tl = [t for t in a.get('types', []) if t in types][:2]
    if not tl:
        return {'erreur': "Il faut au moins un type."}
    app = sorted(({'niveau': _borne(x.get('niveau'), 1, 100, 1), 'id': x['id']} for x in a.get('attaques', []) if x.get('id') in attaques), key=lambda x: x['niveau'])
    if not app:
        return {'erreur': "Il faut au moins une attaque."}
    ev = a.get('evolution') or {}
    if ev.get('vers') and ev['vers'] not in especes:
        return {'erreur': "L'évolution va vers un Animone inconnu."}
    if cid not in especes:                     # nouveau : son modèle 3D est copié d'un autre Animone pour commencer (avec son .glb)
        if len(especes) >= 480:
            return {'erreur': "Le jeu accepte 480 Animones au maximum."}
        S.animone_nouveau({'id': cid, 'nom': a.get('nom'), 'depuis': a.get('depuis')})
    ancien, st = _fiche(cid), a.get('stats', {})
    out = {'numero': _borne(a.get('numero'), 1, 999, 1), 'id': cid, 'nom': str(a.get('nom') or cid)[:30], 'types': tl,
           'description': str(a.get('description', ''))[:240], 'stats': {k: _borne(st.get(k), 5, 200, 45) for k in ('pv', 'atq', 'def', 'vit')},
           'capture': _borne(a.get('capture'), 1, 255, 120), 'xp': _borne(a.get('xp'), 10, 400, 60),
           'talent': a.get('talent') if a.get('talent') in TALENTS else '', 'attaques': app,
           'echelle': _reel(a.get('echelle'), 0.1, 5, ancien.get('echelle', 1))}
    if a.get('monture'):
        out['monture'] = True
    if a.get('nage') in (True, False):
        out['nage'] = bool(a['nage'])
    if str(a.get('createur', '')).strip():
        out['createur'] = str(a['createur']).strip()[:24]
    if ev.get('vers'):            # à un niveau, avec un objet, ou par l'amitié
        out['evolution'] = {'objet': str(ev['objet']), 'vers': ev['vers']} if ev.get('objet') else {'amitie': True, 'vers': ev['vers']} if ev.get('amitie') \
            else {'niveau': _borne(ev.get('niveau'), 2, 100, 16), 'vers': ev['vers']}
    S.atelier_ecrire('animones/%s.json' % cid, _fusion(ancien, out, ('monture', 'nage', 'createur', 'evolution')))
    return {'ok': 1, 'id': cid}


def f_attaque(c):
    a = c.get('attaque') or {}
    aid = str(a.get('id', '')).strip().lower()
    if not ID_OK.match(aid):
        return {'erreur': "L'identifiant doit être en minuscules, sans accent ni espace."}
    if a.get('type') not in _types():
        return {'erreur': "Type inconnu."}
    ef = str(a.get('effet') or '')
    if ef not in EFFETS_ATT:
        return {'erreur': "Effet inconnu."}
    out = {'id': aid, 'nom': str(a.get('nom') or aid)[:30], 'type': a['type'], 'puissance': _borne(a.get('puissance'), 0, 200, 40),
           'precision': _borne(a.get('precision'), 10, 100, 100), 'description': str(a.get('description', ''))[:160]}
    if a.get('anim') in ANIMS:
        out['anim'] = a['anim']
    if ef:
        out['effet'] = ef
        if ef in ETATS_ATT or (ef[-1] in '+-' and out['puissance']):      # source/combat.h : une attaque qui frappe ne change les crans que de temps en temps
            out['chance'] = _borne(a.get('chance'), 1, 100, 30 if out['puissance'] else 100)
    if _borne(a.get('priorite'), -3, 3, 0):
        out['priorite'] = _borne(a.get('priorite'), -3, 3, 0)
    liste = _lire('attaques.json')
    i = next((k for k, x in enumerate(liste) if x.get('id') == aid), -1)
    if i >= 0:
        liste[i] = _fusion(liste[i], out, ('anim', 'effet', 'chance', 'priorite'))
    elif len(liste) >= 256:
        return {'erreur': "Le jeu accepte 256 attaques au maximum."}
    else:
        liste.append(out)
    S.atelier_ecrire('attaques.json', liste)
    return {'ok': 1, 'id': aid}


OBJET_CHAMPS = ('bonus', 'couleur', 'type_bonus', 'nuit', 'condition', 'bonus_type', 'pv', 'soigne', 'niveaux', 'pas', 'amitie', 'effet', 'minutes', 'attaque')


def f_objet(c):
    o = c.get('objet') or {}
    oid = str(o.get('id', '')).strip().lower()
    if not ID_OK.match(oid):
        return {'erreur': "L'identifiant doit être en minuscules, sans accent ni espace (ex. baie-sucree)."}
    sorte = o.get('type') if o.get('type') in SORTES_OBJETS else 'soin'
    out = {'id': oid, 'nom': str(o.get('nom') or oid)[:40], 'type': sorte}
    if sorte == 'capture':
        out['bonus'] = _reel(o.get('bonus'), 0.1, 255, 1)
        if HEXA.match(str(o.get('couleur') or '')):
            out['couleur'] = str(o['couleur']).lower()
        tb = str(o.get('type_bonus') or '')
        if tb:
            out['type_bonus'] = tb[:16]
        if o.get('nuit'):
            out['nuit'] = True
        if o.get('condition') in ('pluie', 'rapide', 'niveau', 'sombre', 'luxe', 'soin'):
            out['condition'] = o['condition']
        if tb or o.get('nuit') or out.get('condition'):
            out['bonus_type'] = _reel(o.get('bonus_type'), 1, 10, 3.5)
    elif sorte == 'soin':
        out['pv'] = _borne(o.get('pv'), 0, 999, 30)
        if o.get('soigne'):
            out['soigne'] = True
    elif sorte == 'rappel':
        out['pv'] = _borne(o.get('pv'), 1, 100, 50)            # pourcentage des PV rendus
    elif sorte == 'bonbon':
        out['niveaux'] = _borne(o.get('niveaux'), 1, 10, 1)
    elif sorte == 'repousse':
        out['pas'] = _borne(o.get('pas'), 10, 1000, 100)
    elif sorte == 'friandise':
        out['amitie'] = _borne(o.get('amitie'), 1, 255, 25)
    elif sorte == 'plat':
        out['effet'] = o.get('effet') if o.get('effet') in ('soin', 'xp', 'argent', 'chance', 'vitesse', 'force', 'garde') else 'soin'
        if out['effet'] != 'soin':
            out['bonus'] = _reel(o.get('bonus'), 1, 5, 1.5)
            out['minutes'] = _borne(o.get('minutes'), 1, 240, 15)
    elif sorte == 'tenu':
        out['effet'] = o.get('effet') if o.get('effet') in EFFETS_TENUS else 'attaque'
        out['bonus'] = _reel(o.get('bonus'), 0.05, 5, 1.2)
        if out['effet'] == 'type' and o.get('type_bonus'):
            out['type_bonus'] = str(o['type_bonus'])[:16]
    elif sorte == 'parchemin':
        out['attaque'] = str(o.get('attaque', ''))[:30]
    out['prix'] = _borne(o.get('prix'), 0, 99999, 0)
    out['description'] = str(o.get('description', ''))[:130]
    j = _lire('objets.json')
    liste = j.setdefault('objets', [])
    i = next((k for k, x in enumerate(liste) if x.get('id') == oid), -1)
    if i >= 0:
        liste[i] = _fusion(liste[i], out, OBJET_CHAMPS)
    elif len(liste) >= 640:
        return {'erreur': "Le jeu accepte 640 objets au maximum."}
    else:
        liste.append(out)
    S.atelier_ecrire('objets.json', j)
    return {'ok': 1, 'id': oid}


def f_supprimer(c):
    quoi, cid = str(c.get('quoi', '')), str(c.get('id', '')).strip().lower()
    if not ID_OK.match(cid):
        return {'erreur': "Identifiant invalide."}
    if quoi == 'animone':
        if cid in ((S._lj('jeu.json', {}) or {}).get('depart') or {}).get('animones', []):
            return {'erreur': "C'est un Animone de départ : choisis-en un autre (Départ et règles) avant de le supprimer."}
        fiches = [_fiche(i) for i in _especes() if i != cid]
        qui = [f.get('nom') for f in fiches if (f.get('evolution') or {}).get('vers') == cid]
        if qui:
            return {'erreur': "%s évolue en lui : change d'abord son évolution." % qui[0]}
        S.atelier_ecrire('animones/liste.json', [x for x in _lire('animones/liste.json') if x != cid], quoi='- ' + cid)     # sa fiche et son modèle restent sur le NAS
        return {'ok': 1}
    if quoi == 'attaque':
        sert = sorted(f.get('nom', '') for f in map(_fiche, _especes()) if any(x.get('id') == cid for x in f.get('attaques', [])))
        if sert:
            return {'erreur': "Des Animones apprennent encore cette attaque : " + ', '.join(sert[:8]) + ('…' if len(sert) > 8 else '')}
        S.atelier_ecrire('attaques.json', [x for x in _lire('attaques.json') if x.get('id') != cid], quoi='- ' + cid)
        return {'ok': 1}
    if quoi in ('objet', 'quete'):
        f = quoi + 's'
        j = _lire(f + '.json')
        j[f] = [x for x in j.get(f, []) if x.get('id') != cid]
        S.atelier_ecrire(f + '.json', j, quoi='- ' + cid)
        return {'ok': 1}
    return {'erreur': "Rien à supprimer."}


def f_jeu(c):
    """Le début de la partie et les vitesses (jeu.json), la difficulté (combat.json)."""
    j = S._lj('jeu.json', {}) or {}
    d, esp = c.get('depart') or {}, _especes()
    anim = [a for a in d.get('animones') or [] if a in esp][:3]
    if not anim:
        return {'erreur': "Choisis au moins un Animone de départ."}
    if d.get('carte') not in S._carte_ids():
        return {'erreur': "La carte de départ n'existe pas."}
    j.setdefault('depart', {}).update({'carte': d['carte'], 'animones': anim, 'niveau': _borne(d.get('niveau'), 1, 100, 5), 'bulles': _borne(d.get('bulles'), 0, 99, 10),
                                       'texte': [str(t).strip()[:150] for t in d.get('texte') or [] if str(t).strip()][:12]})
    v, dp = c.get('deplacement') or {}, j.setdefault('deplacement', {})
    for k, de in (('marche', 3.4), ('course', 5.6), ('monture', 7.6), ('surf', 4.2)):
        dp[k] = _reel(v.get(k), 1, 18, de)
    S.atelier_ecrire('jeu.json', j)
    df = c.get('difficulte')
    if isinstance(df, dict):
        cb = S._lj('combat.json', {}) or {}
        out = {'choix': 1 if df.get('choix', 1) else 0}
        for k, de in (('facile', (0.7, 1.15, 1.25, 1.2, -2, 0, 0)), ('normal', (1, 1, 1, 1, 0, 0, 0)), ('defi', (1.15, 0.95, 0.9, 1, 3, 1, 1))):
            o = df.get(k) if isinstance(df.get(k), dict) else {}
            out[k] = {'degatsRecus': _reel(o.get('degatsRecus'), 0.2, 3, de[0]), 'degatsFaits': _reel(o.get('degatsFaits'), 0.2, 3, de[1]),
                      'xp': _reel(o.get('xp'), 0.1, 5, de[2]), 'argent': _reel(o.get('argent'), 0, 5, de[3]), 'niveaux': _borne(o.get('niveaux'), -20, 20, de[4]),
                      'plafond': 1 if o.get('plafond', de[5]) else 0, 'soinsDresseur': 1 if o.get('soinsDresseur', de[6]) else 0}
        out['plafonds'] = [_borne(n, 1, 100, 100) for n in (df.get('plafonds') or [])[:33]]
        if cb.get('difficulte') != out:
            cb['difficulte'] = out
            S.atelier_ecrire('combat.json', cb)
    return {'ok': 1}


def f_village(c):
    """Le Village des Joueurs (village.json → terrains) : les parcelles, leurs prix, l'enclos, les jardiniers."""
    j = S._lj('village.json', {}) or {}
    dep, mx = _borne(c.get('parcellesDepart'), 1, 20, 4), _borne(c.get('parcellesMax'), 1, 20, 20)
    if dep > mx:
        return {'erreur': "Il ne peut pas y avoir plus de parcelles au départ qu'au maximum."}
    j['terrains'] = _fusion(j.get('terrains') or {}, {
        'parcellesDepart': dep, 'parcellesParLot': _borne(c.get('parcellesParLot'), 1, 20, 4), 'parcellesMax': mx,
        'prix': [_borne(p, 0, 10 ** 8, 50000) for p in (c.get('prix') or [])][:8] or [50000], 'enclos': _borne(c.get('enclos'), 1, 6, 6),
        'parcellesParJardinier': _borne(c.get('parcellesParJardinier'), 1, 20, 4)})
    S.atelier_ecrire('village.json', j)
    return {'ok': 1}


# les réglages simples (pageReglages de fiches.js) : le fichier, et les parties que la page a le droit d'écrire (None : toutes)
REGLAGES = {'boutiques.json': None, 'progression.json': None, 'duel-ligue.json': None, 'village.json': ('minage',), 'couleurs.json': None, 'duel3d.json': None}


def f_reglages(c):
    f, d = str(c.get('fichier', '')), c.get('donnees')
    if f not in REGLAGES:
        return {'erreur': "Ce fichier ne se règle pas ici."}
    if not isinstance(d, dict):
        return {'erreur': "Les réglages doivent être un objet JSON."}
    j = S._lj(f, {}) or {}
    for k, v in d.items():
        if k != '_aide' and (REGLAGES[f] is None or k in REGLAGES[f]):
            j[k] = v
    if f == 'boutiques.json':            # le jeu lit ces listes en texte (« a, b:prix »)
        for x in [p for p in j.get('parBadges') or [] if isinstance(p, dict)] + [j.get('exploits'), j.get('ambulant')]:
            if isinstance(x, dict) and isinstance(x.get('objets'), list):
                x['objets'] = ', '.join(map(str, x['objets']))
    if f == 'duel3d.json':
        err = _duel3d_verifier(j)
        if err:
            return {'erreur': err}
    S.atelier_ecrire(f, j)
    return {'ok': 1}


def _duel3d_verifier(j):
    """Les cartes citées par duel3d.json existent, les identifiants sont corrects ; renvoie le texte de l'erreur, ou None."""
    du = S._lj('duel.json', {}) or {}
    connues = {str(x.get('id')) for e in du.get('extensions') or [] for x in e.get('cartes') or []}
    taille = _borne((du.get('regles') or {}).get('deck'), 8, 40, 20)
    club = j.get('club') or {}
    for quoi, liste in (('Le deck', (j.get('departs') or {}).get('decks')), ('Le membre', club.get('membres')), ('Le champion', club.get('champions')),
                        ('Le défi', (j.get('defis') or {}).get('liste')), ('Le cadre', (j.get('variantes') or {}).get('cadres'))):
        vus = set()
        for x in liste or []:
            i = str(x.get('id', ''))
            if not ID_OK.match(i) or i in vus:
                return "%s « %s » : il faut un identifiant différent pour chacun, en minuscules sans accent." % (quoi, x.get('nom') or i)
            vus.add(i)
            inconnues = [c for c in x.get('cartes') or [] if c not in connues]
            if inconnues:
                return "%s « %s » : la carte « %s » n'existe pas." % (quoi, x.get('nom') or i, inconnues[0])
            if quoi == 'Le deck' and len(x.get('cartes') or []) != taille:
                return "Le deck « %s » a %d cartes : il en faut %d." % (x.get('nom') or i, len(x.get('cartes') or []), taille)
    return None


def _release_json(rel):
    """Le fichier tel que la dernière Release l'a apporté (« Remettre par défaut », « Ajouter les exemples »)."""
    try:
        with zipfile.ZipFile(S.RELEASE_ZIP) as z:
            j = json.loads(z.read('animone3d/contenu/' + rel).decode('utf-8'))
    except (OSError, KeyError, ValueError, zipfile.BadZipFile):
        j = S._lj(rel, {})
    return {k: x for k, x in j.items() if not k.startswith('_')} if isinstance(j, dict) else {}


def f_vivant(c):
    """Le monde vivant : vivant.json, plus couleurs.json (élevage de couleurs) et combat.json → meteo (météo des combats) ; et l'état partagé du NAS."""
    act, st = c.get('action', 'lire'), S.vivant_etat()
    if act == 'ecrire':
        v = c.get('vivant')
        if not isinstance(v, dict):
            return {'erreur': "Réglages illisibles."}
        v = {k: x for k, x in v.items() if not k.startswith('_')}
        for rel, cle in (('couleurs.json', 'couleurs'), ('combat.json', 'meteoCombat')):
            if isinstance(v.get(cle), dict):
                av = S._lj(rel, {}) or {}
                ap = dict({k: x for k, x in av.items() if k.startswith('_')}, **v[cle]) if cle == 'couleurs' else dict(av, meteo=v[cle])
                if ap != av:
                    S.atelier_ecrire(rel, ap)
        v.pop('couleurs', None)
        av = S._lj('vivant.json', {}) or {}
        ap = _fusion(av, v, [k for k in av if not k.startswith('_')])
        if ap != av:
            S.atelier_ecrire('vivant.json', ap)
        return {'ok': 1}
    if act == 'eco-remettre':
        st['eco'], st['ecoT'] = {}, {}
    elif act == 'leg-deplacer':                          # le Légendaire errant : l'envoyer ailleurs (une zone choisie, ou au hasard)
        if c.get('zone'):
            if st['leg'].get('esp') and not st['leg'].get('pris'):
                st['leg']['zone'] = str(c['zone'])
                st['leg']['prochain'] = time.time() + _borne(S.vivant_cfg().get('legendaire', {}).get('minutes'), 5, 1440, 60) * 60
        else:
            S.legendaire_maj(forcer_depart=True)
    elif act == 'leg-relancer':                          # un nouveau Légendaire tout de suite (le suivant de la liste)
        cyc = int(st['leg'].get('cycle', 0))
        st['leg'].clear()
        st['leg']['cycle'] = cyc
        S.legendaire_maj()
    elif act == 'pantheon-retirer':
        i = _borne(c.get('index'), 0, 999, -1)
        if 0 <= i < len(st['pantheon']):
            st['pantheon'].pop(i)
    elif act == 'chantier-remettre':
        st['chantiers'].pop(str(c.get('id', '')), None)
    elif act == 'marche-retirer':
        a = next((x for x in st['marche'] if x['id'] == str(c.get('id', ''))), None)
        if a:
            st['marche'].remove(a)
            q = S.parties_toutes().get(a['pid'])
            if q:
                S._courrier_don(a['pid'], q, a['donne'], "Ton annonce a été retirée du tableau par un parent : voici ce que tu proposais.")
    if act != 'lire':
        S.vivant_ecrire()
        return {'ok': 1}
    v = {k: x for k, x in (S._lj('vivant.json', {}) or {}).items() if not k.startswith('_')}
    defaut = dict({k: copie(x) for k, x in S.VIVANT_DEFAUT.items()}, **_release_json('vivant.json'))
    v['couleurs'] = {k: x for k, x in (S._lj('couleurs.json', {}) or {}).items() if not k.startswith('_')}
    v['meteoCombat'] = (S._lj('combat.json', {}) or {}).get('meteo') or v.get('meteoCombat') or {}
    defaut['couleurs'] = _release_json('couleurs.json')
    defaut['meteoCombat'] = _release_json('combat.json').get('meteo') or {}
    cfg, lg = S.vivant_cfg().get('ecosysteme', {}), st['leg']
    leg = {k: lg.get(k) for k in ('esp', 'niveau', 'cycle', 'pris', 'zone', 'vu')} if lg.get('esp') else None
    if leg:
        leg['reste'] = max(0, lg.get('prochain', 0) - time.time())
    return {'vivant': v, 'defaut': defaut, 'eco': {ca: {e: int(S.eco_pop(st, ca, e, cfg)) for e in st['eco'][ca]} for ca in st['eco']},
            'chantiers': {k: {'fini': bool(x.get('fini')), 'donne': x.get('donne', {})} for k, x in st['chantiers'].items()}, 'migrations': S.migrations_semaine(),
            'evenement': S.evenement_public(S.evenement_actuel()), 'legendaire': leg, 'pantheon': st['pantheon'], 'fantomes': len(st['fant']), 'zonesDehors': S.cartes_dehors(),
            'marche': [{'id': a['id'], 'nom': a['nom'], 'donne': (a.get('donne') or {}).get('texte', ''), 'veut': S._texte_veut(a.get('veut') or {})} for a in st['marche']]}


def copie(o):
    return json.loads(json.dumps(o))


def _batiments():
    """Les bâtiments qu'une façade peut prendre : ceux des cartes, et les façades déjà là."""
    noms = {x.get('id') for x in (S._lj('maison.json', {}) or {}).get('facades', [])}
    for i in S._carte_ids():
        noms |= {m.get('type') for m in (S._lj('cartes/%s.json' % i, {}) or {}).get('maisons', []) if isinstance(m, dict)}
    return sorted(n for n in noms if n)


def f_tout(c):
    """Tout ce que lisent les pages (D de fiches.js)."""
    anim = [{k: v for k, v in j.items() if k not in ('modele', 'glb')} for j in map(_fiche, S._lj('animones/liste.json', []) or []) if j]
    anim.sort(key=lambda x: (x.get('numero', 999), x.get('id', '')))
    t, vil = S._lj('types.json', {}) or {}, S._lj('village.json', {}) or {}
    out = {'creatures': anim, 'types': t.get('types', []), 'table': t.get('table', {}), 'attaques': S._lj('attaques.json', []) or [],
           'objets': list(_objets().values()), 'quetes': (S._lj('quetes.json', {}) or {}).get('quetes', []), 'talents': TALENTS, 'anims': ANIMS,
           'difficulte': (S._lj('combat.json', {}) or {}).get('difficulte') or {}, 'vieplus': {'minage': vil.get('minage') or {}},
           'village': vil.get('terrains') or {}, 'duelligue': S._lj('duel-ligue.json', {}) or {}}
    for cle in ('jeu', 'monde', 'jardin', 'fetes', 'recettes', 'missions', 'succes', 'raid', 'badges', 'maison', 'minijeux', 'duel', 'production', 'competences',
                'collections', 'tutoriels', 'guide', 'boutiques', 'progression', 'couleurs', 'duel3d'):
        out[cle] = S._lj(cle + '.json', {}) or {}
    cartes, champions, drap = [], {}, {'champion'}
    for i in S._carte_ids():
        j = S._lj('cartes/%s.json' % i, {}) or {}
        r = S._carte_resume(i, j)
        cartes.append({k: r[k] for k in ('id', 'nom', 'interieur', 'largeur', 'hauteur')})
        for l in r['liens']:
            if l['sorte'] == 'drap':
                drap.add(str(l['cle']))
                if str(l['cle']).startswith('badge-'):
                    champions[l['cle'][6:]] = '%s (%s)' % (l['nom'], l['carte'])
        for h in j.get('habitants') or []:
            for k in ('drapeau', 'si') if isinstance(h, dict) else ():
                if isinstance(h.get(k), str) and h[k] and 'date:' not in h[k]:
                    drap.add(h[k].lstrip('!'))
    la = {k['id'] for k in cartes}              # les villes citées mais pas encore converties en 3D : gardées dans les choix
    cite = [x.get('carte') for x in out['duel'].get('dresseurs', [])] + list((out['boutiques'].get('ambulant') or {}).get('cartes') or []) \
        + [(out['boutiques'].get('exploits') or {}).get('carte')] + [x.get('ville') for x in out['duelligue'].get('badges', []) + out['badges'].get('badges', [])] \
        + [x.get('carte') for q in out['quetes'] for x in [q, q.get('objectif') or {}] + (q.get('etapes') or [])]
    for i in sorted({x for x in cite if isinstance(x, str) and x and x not in la}):
        cartes.append({'id': i, 'nom': i + ' (pas encore en 3D)', 'interieur': False, 'largeur': 0, 'hauteur': 0, 'absente': True})
    pieces = (S._lj('apparence3d.json', {}) or {}).get('pieces', [])
    out.update({'cartes': cartes, 'champions': champions, 'drapeaux': sorted(drap), 'batiments': _batiments(), 'solsMaison': list(SOLS_MAISON),
                'tenues': ['%s:%s' % (p.get('partie'), p.get('nom')) for p in pieces if p.get('partie') in ('cheveux', 'barbe', 'haut', 'bas', 'chaussures', 'chapeau', 'accessoire')]})
    return out


ROUTES = {k[2:]: v for k, v in list(globals().items()) if k.startswith('f_')}


def api(quoi, d):
    if quoi not in ROUTES:
        return {'erreur': 'introuvable'}
    try:
        return ROUTES[quoi](d)
    except (ValueError, KeyError, TypeError, AttributeError) as e:
        return {'erreur': 'Données mal formées : %s' % e}
