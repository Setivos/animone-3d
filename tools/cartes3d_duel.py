#!/usr/bin/env python3
"""L'édition de cartes propre à Animone 3D, « Cocon des Saisons » (idée 15 du Duel d'Animones, steve 2026-12-23) :
de nouveaux objets, terrains, météos, actions et pièges, et des Animones qui n'avaient pas encore leur carte.

  python3 tools/cartes3d_duel.py          écrit l'édition « cocon » dans contenu/duel.json (à la place de l'ancienne)
  python3 tools/cartes3d_duel.py decks    refait les decks de départ par type dans contenu/duel3d.json (« departs »)

« seul3d » : tools/copier_histoire.py garde cette édition quand il recopie duel.json d'Animone 2D.
Les effets : CE_ID de source/duel.h (et DUEL_EFFETS de serveur/atelier3d/fiches_duel.js). Tout se change ensuite dans l'atelier → Duel d'Animones."""
import json, os, sys

RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
C, R, L = 'commune', 'rare', 'legendaire'

# (espèce, coût, attaque, rareté, capacité, attaque spéciale (nom, coût, dégâts, effet, valeur), pouvoir) ; les PV : le reste des points du coût
ANIMONES = [
    ('flocheton', 1, 2, C, '', None, ''), ('flochaton', 3, 5, C, '', None, ''), ('lynxivre', 5, 8, L, 'premier-coup', ('Griffe de Givre', 2, 3, 'affaiblir', 1), 'meneur'),
    ('ourneige', 2, 2, C, 'bouclier', None, ''), ('oursylve', 4, 5, R, 'regeneration', ('Câlin Polaire', 1, 1, 'sommeil', 1), ''), ('ourspolaris', 5, 6, L, 'regeneration', ('Avalanche', 3, 3, 'double', 1), 'gardien'),
    ('sorbetin', 1, 1, C, 'regeneration', None, ''), ('sorbetoile', 3, 5, R, '', ('Boule de Neige', 1, 1, 'sommeil', 1), ''),
    ('nivolune', 3, 4, R, 'harmonie', ('Berceuse de Neige', 2, 1, 'soin', 2), ''), ('hermineige', 1, 3, C, '', None, ''), ('herminoble', 3, 6, C, 'premier-coup', None, ''),
    ('lanterpin', 1, 2, C, '', None, ''), ('lanterlapin', 3, 4, R, '', ('Lumière Douce', 1, 0, 'soin', 1), 'source'),
    ('pissenlune', 2, 2, C, 'croissance', None, ''), ('pissenlux', 4, 5, R, 'croissance', ('Pluie de Graines', 2, 2, 'double', 1), ''),
    ('luciolet', 1, 2, C, 'plongee', None, ''), ('lucioluxe', 3, 5, C, 'plongee', None, ''), ('solaurion', 5, 9, L, 'fureur', ('Grand Soleil', 3, 4, 'brulure', 2), 'source'),
    ('patissou', 1, 1, C, 'harmonie', None, ''), ('patissoleil', 3, 4, R, 'harmonie', ('Goûter Partagé', 1, 0, 'soin', 2), 'guerisseur'), ('chocomou', 2, 3, C, 'piquant', None, ''), ('chocolune', 4, 5, R, 'piquant', ('Chocolat Chaud', 2, 1, 'draine', 3), ''),
    ('minouflet', 1, 2, C, 'bouclier', None, ''), ('minouxe', 3, 4, C, 'bouclier', None, ''), ('nuageon', 1, 2, C, '', None, ''), ('cumulord', 4, 6, R, 'intimidant', ('Gros Nuage', 2, 2, 'percer', 1), ''),
]
POINTS = {1: 4, 2: 7, 3: 10, 4: 13, 5: 16}

# (id, sorte, nom, coût, effet, valeur, rareté, texte, type)
AUTRES = [
    ('objet-echarpe', 'objet', 'Grosse écharpe', 1, 'regenere', 1, C, "L'Animone regagne 1 PV au début de ton tour.", ''),
    ('objet-plaid', 'objet', 'Plaid tout doux', 3, 'regenere', 2, R, "L'Animone regagne 2 PV au début de ton tour.", ''),
    ('objet-doudou', 'objet', 'Doudou lapin', 1, 'doudou', 1, C, "Quand l'Animone est K.O., tu pioches 1 carte.", ''),
    ('objet-malle', 'objet', 'Malle aux souvenirs', 2, 'doudou', 2, R, "Quand l'Animone est K.O., tu pioches 2 cartes.", ''),
    ('objet-lanterne', 'objet', 'Lanterne de poche', 2, 'lanterne', 1, R, "Tu gagnes 1 énergie de plus à chaque tour tant que l'Animone la porte.", ''),
    ('objet-marrons', 'objet', 'Bogue de marron', 1, 'epines', 1, C, "Qui attaque l'Animone perd 1 PV.", ''),
    ('objet-houx', 'objet', 'Couronne de houx', 2, 'epines', 2, R, "Qui attaque l'Animone perd 2 PV.", ''),
    ('objet-pull', 'objet', 'Pull tricoté main', 2, 'pv', 4, C, "+4 PV à l'Animone qui le porte.", ''),
    ('objet-bonnet', 'objet', 'Bonnet à pompon', 1, 'attaque', 1, C, "+1 attaque à l'Animone qui le porte.", ''),
    ('terrain-source-chaude', 'terrain', 'Source chaude', 2, 'terrain-soin', 1, R, 'Tes Animones Givre regagnent 1 PV à chaque tour.', 'givre'),
    ('terrain-verger', 'terrain', 'Verger tranquille', 2, 'terrain-soin', 1, R, 'Tes Animones Feuille regagnent 1 PV à chaque tour.', 'feuille'),
    ('terrain-salon', 'terrain', 'Salon de thé', 2, 'terrain-soin', 1, R, 'Tes Animones Douceur regagnent 1 PV à chaque tour.', 'douceur'),
    ('terrain-igloo', 'terrain', 'Igloo', 2, 'terrain-abri', 1, C, 'Tes Animones Givre subissent 1 dégât de moins.', 'givre'),
    ('terrain-cabane', 'terrain', 'Cabane perchée', 2, 'terrain-abri', 1, C, 'Tes Animones Brise subissent 1 dégât de moins.', 'brise'),
    ('terrain-grotte', 'terrain', 'Grotte aux cristaux', 2, 'terrain-abri', 1, C, 'Tes Animones Caillou subissent 1 dégât de moins.', 'caillou'),
    ('terrain-cheminee', 'terrain', 'Coin du feu', 3, 'terrain-source', 1, R, '+1 énergie par tour si tu as une Animone Flamme.', 'flamme'),
    ('terrain-observatoire', 'terrain', 'Observatoire', 3, 'terrain-source', 1, R, '+1 énergie par tour si tu as une Animone Lumière.', 'lumiere'),
    ('terrain-moulin', 'terrain', 'Vieux moulin', 3, 'terrain-source', 1, R, '+1 énergie par tour si tu as une Animone Métal.', 'metal'),
    ('meteo-bruine', 'meteo', 'Bruine de printemps', 1, 'meteo-soin', 1, C, 'Météo : à son tour, chacun soigne ses Animones de 1 PV.', 'onde'),
    ('meteo-blizzard', 'meteo', 'Grand blizzard', 2, 'meteo-tempete', 1, R, 'Météo : à chaque tour, les Animones perdent 1 PV, sauf les Givre.', 'givre'),
    ('meteo-plomb', 'meteo', 'Soleil de plomb', 2, 'meteo-tempete', 1, R, 'Météo : à chaque tour, les Animones perdent 1 PV, sauf les Flamme.', 'flamme'),
    ('meteo-orage-chaud', 'meteo', "Orage d'été", 2, 'meteo-energie', 1, R, 'Météo : chacun gagne 1 énergie de plus à chaque tour.', 'etincelle'),
    ('meteo-ete-indien', 'meteo', 'Été indien', 1, 'meteo', 1, C, 'Météo : +1 attaque aux Animones Feuille, -1 aux Animones Givre.', 'feuille'),
    ('sort-grande-tisane', 'sort', 'Grande tisane', 2, 'guerir', 2, C, 'Tes Animones regagnent 2 PV et guérissent de tout.', ''),
    ('sort-chocolat-chaud', 'sort', 'Chocolat chaud', 1, 'guerir', 1, C, 'Tes Animones regagnent 1 PV et guérissent de tout.', ''),
    ('sort-chapardage', 'sort', 'Chapardage', 1, 'voler-energie', 1, C, "Tu prends 1 énergie à l'adversaire.", ''),
    ('sort-grand-chapardage', 'sort', 'Razzia de goûter', 3, 'voler-energie', 3, L, "Tu prends jusqu'à 3 énergies à l'adversaire.", ''),
    ('sort-coup-de-balai', 'sort', 'Coup de balai', 1, 'dissiper', 1, C, 'Enlève la météo et le terrain adverse.', ''),
    ('sort-grand-menage', 'sort', 'Grand ménage', 2, 'dissiper', 2, R, 'Enlève la météo, le terrain et le piège adverses.', ''),
    ('sort-veillee', 'sort', 'Veillée au coin du feu', 3, 'grandir', 1, C, 'Tes Animones gagnent +1 attaque et +1 PV.', ''),
    ('piege-berceuse', 'piege', 'Boîte à musique', 2, 'berceuse', 1, R, "La prochaine Animone qui attaque s'endort avant de frapper.", ''),
    ('piege-pie', 'piege', 'Pie voleuse', 1, 'voleur', 2, C, "Quand l'adversaire pose une Animone, tu lui prends 2 énergies.", ''),
    ('piege-tapis', 'piege', 'Tapis glissant', 1, 'filet', 1, C, "Bloque la prochaine attaque de l'adversaire.", ''),
    ('piege-tas-de-feuilles', 'piege', 'Tas de feuilles', 2, 'tourbillon', 1, R, "La prochaine Animone que pose l'adversaire retourne dans sa main.", ''),
]


def fiche(i):
    return json.load(open(os.path.join(RACINE, 'contenu', 'animones', i + '.json'), encoding='utf-8'))


def edition():
    attaques = {a['id']: a for a in json.load(open(os.path.join(RACINE, 'contenu', 'attaques.json'), encoding='utf-8'))}
    avant = {}
    for n in os.listdir(os.path.join(RACINE, 'contenu', 'animones')):
        a = json.load(open(os.path.join(RACINE, 'contenu', 'animones', n), encoding='utf-8'))
        if isinstance(a, dict) and (a.get('evolution') or {}).get('vers'):
            avant[a['evolution']['vers']] = a['id']
    dedans = {x[0] for x in ANIMONES}
    cartes = []
    for esp, cout, atq, rar, cap, spe, pouvoir in ANIMONES:
        a = fiche(esp); t = a['types'][0]
        noms = [attaques[x['id']]['nom'] for x in a['attaques'] if x['id'] in attaques and attaques[x['id']]['type'] == t and attaques[x['id']].get('puissance')]
        c = {'id': esp, 'sorte': 'animone', 'espece': esp, 'type': t, 'cout': cout, 'attaque': atq, 'pv': POINTS[cout] - atq - (1 if cap else 0) + (1 if rar == L else 0), 'rarete': rar}
        if cap: c['capacite'] = cap
        if avant.get(esp) in dedans: c['evolueDe'] = avant[esp]; c['coutEvo'] = max(1, cout - 2)
        c['attaques'] = [{'nom': noms[0] if noms else 'Charge', 'cout': 0, 'degats': 0}]
        if spe: c['attaques'].append(dict(zip(('nom', 'cout', 'degats', 'effet', 'valeur'), spe)))
        if pouvoir: c['pouvoir'] = pouvoir
        cartes.append(c)
    for i, sorte, nom, cout, effet, val, rar, texte, t in AUTRES:
        c = {'id': i, 'sorte': sorte, 'nom': nom, 'cout': cout, 'effet': effet, 'valeur': val, 'rarete': rar, 'texte': texte}
        if t: c['type'] = t
        if i == 'meteo-ete-indien': c['malus'] = 'givre'
        cartes.append(c)
    return {'id': 'cocon', 'nom': 'Cocon des Saisons', 'symbole': 8, 'couleur': '#f0935a', 'theme': 'Une saison après l’autre, on se retrouve bien au chaud.'.replace('’', "'"),
            'mecanique': "Du confort : des objets à garder au chaud, des terrains qui soignent, protègent ou donnent de l'énergie, et des météos qui changent toute la partie.",
            'seul3d': True, 'cartes': cartes}


# les decks de départ : un par type, avec des cartes communes faciles à jouer ; (type, id, nom, texte, prix)
DECKS = [('douceur', 'goûter', 'Le Goûter', 'Des Animones tout doux qui se serrent les coudes.'), ('feuille', 'potager', 'Le Potager', 'On pousse tranquillement, puis on gagne.'),
         ('flamme', 'cheminee', 'La Cheminée', 'On attaque fort et vite.'), ('onde', 'baignade', 'La Baignade', 'Un deck équilibré, facile à prendre en main.'),
         ('brise', 'cerf-volant', 'Le Cerf-volant', 'Léger et rapide : beaucoup de petites Animones.'), ('caillou', 'muret', 'Le Muret', 'Beaucoup de PV : on tient bon.'),
         ('etincelle', 'guirlande', 'La Guirlande', "Des Animones vives et de l'énergie."), ('metal', 'atelier', "L'Atelier", 'Solide comme un bon outil.'),
         ('ombre', 'veillee', 'La Veillée', "Des tours de l'ombre pour surprendre."), ('givre', 'igloo', "L'Igloo", 'Bien au froid dehors, bien au chaud dedans.'), ('lumiere', 'lampion', 'Le Lampion', 'Des lumières qui soignent et réchauffent.')]


def decks(duel):
    cartes = [c for e in duel['extensions'] for c in e['cartes']]
    val = lambda c: (c.get('attaque', 0) * 1.1 + c.get('pv', 0) + (1.2 if c.get('capacite') else 0)) / (c['cout'] + 1.5) + (.4 if c.get('evolueDe') else 0)
    sortie = []
    for t, i, nom, texte in DECKS:
        an = sorted([c for c in cartes if c['sorte'] == 'animone' and c['type'] == t and c['rarete'] != L], key=val, reverse=True); pris = []
        for cout, nb in ((1, 2), (2, 2), (3, 1), (4, 1)):       # une courbe de coûts douce
            for c in [x for x in an if x['cout'] == cout and x not in pris][:nb]: pris.append(c)
        ids = {c['espece'] for c in pris}
        for c in an:
            if len(pris) >= 6: break
            if c not in pris and (not c.get('evolueDe') or c['evolueDe'] in ids): pris.append(c)
        if len(pris) < 6:       # un type qui a peu de cartes : des amis communs
            pris += [c for c in sorted((c for c in cartes if c['sorte'] == 'animone' and c['type'] == 'douceur' and c['rarete'] == C and c not in pris), key=val, reverse=True)][:6 - len(pris)]
        l = [c['id'] for c in pris for _ in (0, 1)]
        ter = [c['id'] for c in cartes if c['sorte'] == 'terrain' and c.get('type') == t][:1]
        l += ter * 2 + ['sort-baie-de-soin', 'sort-baie-de-soin', 'sort-petit-eclair', 'sort-petit-eclair', 'objet-griffe', 'objet-echarpe', 'piege-filet', 'objet-griffe']
        sortie.append({'id': i.replace('û', 'u'), 'nom': nom, 'type': t, 'prix': 900, 'texte': texte, 'cartes': l[:duel['regles']['deck']]})
    return sortie


if __name__ == '__main__':
    if 'decks' in sys.argv[1:]:
        ch = os.path.join(RACINE, 'contenu', 'duel3d.json'); d = json.load(open(ch, encoding='utf-8'))
        d['departs']['decks'] = decks(json.load(open(os.path.join(RACINE, 'contenu', 'duel.json'), encoding='utf-8')))
        open(ch, 'w', encoding='utf-8').write(json.dumps(d, ensure_ascii=False, indent=1) + '\n'); print(len(d['departs']['decks']), 'decks de départ'); sys.exit()
    ch = os.path.join(RACINE, 'contenu', 'duel.json'); j = json.load(open(ch, encoding='utf-8'))
    e = edition(); pris = {c['id'] for x in j['extensions'] if x['id'] != e['id'] for c in x['cartes']}
    double = [c['id'] for c in e['cartes'] if c['id'] in pris]
    if double: raise SystemExit('déjà dans une autre édition : ' + ', '.join(double))
    j['extensions'] = [x for x in j['extensions'] if x['id'] != e['id']] + [e]
    open(ch, 'w', encoding='utf-8').write(json.dumps(j, ensure_ascii=False, indent=1) + '\n')
    print(len(e['cartes']), 'cartes dans', e['nom'])
