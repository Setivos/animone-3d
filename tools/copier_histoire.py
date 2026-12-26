#!/usr/bin/env python3
"""copier_histoire.py — copie d'Animone 2D ce qu'il faut pour l'histoire et les quêtes (lot 2).

    python3 tools/copier_histoire.py <dossier contenu d'Animone>

Écrit dans contenu/ :
  - quetes.json : les quêtes, telles quelles (le jeu suit celles dont les étapes sont dans les cartes qu'il connaît) ;
  - badges.json : les badges des arènes (un badge = le drapeau « badge-<id> » posé par le champion) ;
  - objets.json : les objets (id, nom, type, prix, soins, description, effets des objets tenus…), pour les récompenses, le sac et les boutiques.
  - combat.json : la difficulté (jeu.json → difficulte) et la météo en combat (vivant.json → meteoCombat) ;
  - la vie au village (source/vie.h) : competences.json, recettes.json, production.json, collections.json tels quels,
    village.json (minage, et « terrains » : le Village des Joueurs), boutiques.json (objets en plus selon les badges) ;
  - le jardin (source/village.h) : jardin.json tel quel.
  - la maison (source/maison.h) : maison.json tel quel (façades, sols, murs).
"""
import json, re, os, sys

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


# les boutons de la 3D ne sont pas tous ceux d'Animone 2D (Y monte à dos d'Animone, le stick droit tourne la caméra…)
BOUTONS_3D = """- Bouger : le stick gauche ou la croix (au doigt : glisse sur l'écran) ; à fond, ou B maintenu, tu cours.
- A : parler, ramasser, valider. B : revenir en arrière.
- A devant un rocher : le tenir. Recule pour le tirer, avance pour le pousser, A pour le lâcher.
- X ou + : le menu. Dans les menus, le stick et la croix choisissent, L et R changent d'onglet.
- Y : monter à dos d'un Animone, ou descendre.
- ZL : la roue des gestes, puis Y pour le mode photo.
- Stick droit, L et R : tourner la caméra. ZR : la remettre derrière toi. Stick droit en haut ou en bas : zoomer.
- En combat : R pour les combats rapides (x2), X pour appeler un renfort.
- Sur les boutons, « Y : Réserve » dit quelle touche fait la même chose.
Sur téléphone, la barre en bas donne l'essentiel ; « Plus » ouvre tous les onglets.
Les boutons se changent dans Menu → Options → Touches de la manette."""


def sans_talkie(nom, d):
    """Animone 3D n'a pas de talkie-walkie (retiré, demande de steve 2026-12-15) : ni son tutoriel ni ses lignes du guide."""
    if nom == 'tutoriels.json':
        for k, v in d.items():
            if isinstance(v, list):
                d[k] = [t for t in v if not (isinstance(t, dict) and (t.get('si') or {}).get('type') == 'talkie')]
    if nom == 'guide.json':
        for sec in d.get('sections', []):
            if isinstance(sec, dict) and isinstance(sec.get('texte'), str):
                sec['texte'] = '\n'.join(l for l in sec['texte'].split('\n') if 'talkie-walkie' not in l)
                if sec.get('titre') == 'Les boutons':
                    sec['texte'] = BOUTONS_3D
    return d


def textes_domaine(nom, d):
    """Un seul domaine par joueur (steve, 2026-12-23 ; tools/domaine3d.py) : les textes d'Animone 2D parlent encore d'un jardin de 20 parcelles
    acheté au panneau du terrain. Ici, tout est dans le domaine, derrière le portail."""
    if nom == 'tutoriels.json':
        def t(id, **k):
            for x in d['tutoriels']:
                if x.get('id') == id:
                    e = k.pop('etapes', []); x.update(k)
                    for i, c in enumerate(e):
                        x['etapes'][i].update(c)
        t('tuto-village', description='Choisir son domaine : une maison, un potager, un verger et deux enclos.',
          debut="Bienvenue au Village des Joueurs ! Derrière chaque portail, il y a un domaine : une maison, un potager, un verger et deux enclos. Choisis le tien !",
          etapes=[{'texte': 'Choisir ton domaine', 'aide': 'Un panneau attend devant chaque maison : le domaine est libre ? Lis son panneau et prends-le.'},
                  {'texte': 'Lire ton panneau', 'aide': 'Le panneau change la façade de ta maison. Dans le domaine, il sert aussi à tout réaménager.'}],
          fin="C'est chez toi ! Passe le portail. Pour tout déplacer et repeindre les chemins : Menu, puis Décorer.")
        t('tuto-jardin', description='Planter, arroser et récolter dans le potager de son domaine.',
          etapes=[{'aide': 'Marche sur une parcelle de ton potager et appuie sur A : laboure-la, puis choisis une graine. Léonie en vend, juste à côté.'}])
        t('tuto-champs', nom='Agrandir le potager', description='Acheter de nouvelles parcelles au tableau de la ferme.',
          debut="Ton potager peut grandir : des lots de 6 parcelles s'achètent au tableau de la ferme, dans ton domaine.",
          etapes=[{'nombre': 16, 'texte': 'Avoir 16 parcelles', 'aide': 'Tableau de la ferme → Agrandir le potager. Le premier lot coûte 1 500 pièces.'}],
          fin="Un beau potager ! Tu peux continuer jusqu'à 54 parcelles.")
    if nom == 'guide.json':
        for sec in d.get('sections', []):
            if sec.get('titre') == 'La vie au village':
                sec['texte'] = re.sub(r'^[^\n]*\n(- Le jardin[^\n]*\n)?', "Au Village des Joueurs, chacun a son domaine derrière son portail : une maison à décorer, un potager, un verger, des ruches, l'enclos des animaux et celui des Animones. "
                                      "Sans le NAS, on y va par le Ranch des Prés.\n- Tout se réaménage : Menu → Décorer (dehors). Pose des décorations, repeins l'herbe et les chemins, déplace la maison, les enclos, les arbres…\n"
                                      "- Le potager : laboure, plante, arrose à chaque étape (la pluie le fait pour toi), puis récolte. Le tableau de la ferme l'agrandit.\n", sec['texte'], count=1)
    return d


def main():
    if len(sys.argv) < 2:
        print(__doc__); sys.exit(1)
    src = sys.argv[1]
    lire = lambda n: json.load(open(os.path.join(src, n), encoding='utf-8'))
    ecrire = lambda n, d: open(os.path.join(RACINE, 'contenu', n), 'w', encoding='utf-8').write(json.dumps(d, ensure_ascii=False, indent=1))
    q = lire('quetes.json')
    ecrire('quetes.json', {'_aide': "Copie de contenu/quetes.json d'Animone 2D (tools/copier_histoire.py) : ne pas modifier ici.", 'quetes': q['quetes']})
    b = lire('badges.json')
    # les badges et les régions propres à la 3D (« seul3d » : le Val d'Aquarelle, tools/aquarelle3d.py) restent, après ceux d'Animone 2D
    ici = json.load(open(os.path.join(RACINE, 'contenu', 'badges.json'), encoding='utf-8'))
    for k in ('regions', 'badges'):
        b[k] = b[k] + [x for x in ici.get(k, []) if x.get('seul3d') and x['id'] not in {y['id'] for y in b[k]}]
    ecrire('badges.json', {'_aide': "Copie de contenu/badges.json d'Animone 2D (tools/copier_histoire.py).", 'regions': b['regions'],
                           'badges': [{k: x[k] for k in ('id', 'nom', 'region', 'ville', 'champion', 'type', 'couleur', 'couleur2', 'forme', 'seul3d') if k in x} for x in b['badges']]})
    o = lire('objets.json')
    # les objets propres à la 3D (« seul3d » : les petits objets à poser sur les meubles…) restent, après ceux d'Animone 2D
    seul3d = [x for x in json.load(open(os.path.join(RACINE, 'contenu', 'objets.json'), encoding='utf-8'))['objets'] if x.get('seul3d')]
    ids2d = {x.get('id') for x in o['objets']}
    ecrire('objets.json', {'_aide': "Les objets d'Animone 2D (tools/copier_histoire.py), puis ceux propres à la 3D (« seul3d »).",
                           'objets': [{k: x[k] for k in ('id', 'nom', 'type', 'prix', 'pv', 'soigne', 'description', 'effet', 'bonus', 'type_bonus',
                                                         'bonus_type', 'amitie', 'niveaux', 'condition', 'nuit', 'couleur', 'attaque', 'minutes', 'pas') if k in x} for x in o['objets']]
                                      + [x for x in seul3d if x.get('id') not in ids2d]})
    ecrire('combat.json', {'_aide': "Copie de jeu.json → difficulte et vivant.json → meteoCombat d'Animone 2D (tools/copier_histoire.py).",
                           'difficulte': lire('jeu.json').get('difficulte', {}), 'meteo': lire('vivant.json').get('meteoCombat', {})})
    for n in ('competences.json', 'recettes.json', 'production.json', 'collections.json', 'jardin.json', 'maison.json', 'minijeux.json', 'missions.json', 'succes.json', 'fetes.json', 'calendrier.json', 'raid.json', 'progression.json', 'tutoriels.json', 'vivant.json', 'duel.json', 'duel-ligue.json', 'guide.json'):
        d = textes_domaine(n, sans_talkie(n, lire(n))); d['_aide'] = "Copie de contenu/%s d'Animone 2D (tools/copier_histoire.py) : ne pas modifier ici." % n
        if n == 'duel.json':        # les éditions propres à la 3D (« seul3d » : tools/cartes3d_duel.py) restent, après celles d'Animone 2D
            ici = json.load(open(os.path.join(RACINE, 'contenu', n), encoding='utf-8')); ids2d = {x['id'] for x in d['extensions']}
            d['extensions'] += [x for x in ici['extensions'] if x.get('seul3d') and x['id'] not in ids2d]
        if n == 'recettes.json':      # les recettes propres à la 3D (« seul3d », tools/craft3d.py) restent, après celles d'Animone 2D
            ids = {x.get('id') for x in d['recettes']}
            d['recettes'] += [x for x in json.load(open(os.path.join(RACINE, 'contenu', n), encoding='utf-8'))['recettes'] if x.get('seul3d') and x.get('id') not in ids]
        ecrire(n, d)
    # (theme.json n'est plus copié : la version 3D a son propre thème cosy, réglé dans l'atelier → Thème des menus ; steve, 2026-12-23)
    # les images du Duel d'Animones (planche des cartes, tapis, reflets, symboles, sachets, icônes d'interface) : contenu/duel/
    import shutil
    os.makedirs(os.path.join(RACINE, 'contenu', 'duel'), exist_ok=True)
    for f in ('persos/cartes-duel.png', 'fonds/tapis-duel.png', 'persos/cartes-brillantes.png', 'persos/symboles-editions.png',
              'persos/boosters-duel.png', 'persos/icones-ui-pxl.png', 'persos/habillage-ui.png'):
        if os.path.exists(os.path.join(src, f)): shutil.copy(os.path.join(src, f), os.path.join(RACINE, 'contenu', 'duel', os.path.basename(f)))
    # les sons et musiques de l'atelier (sons/*.wav|ogg, sons/cris/, musiques/*.ogg), et les musiques choisies pour chaque moment (jeu.json)
    for d in ('sons', 'musiques'):
        if os.path.isdir(os.path.join(src, d)):
            shutil.copytree(os.path.join(src, d), os.path.join(RACINE, 'contenu', d), dirs_exist_ok=True)
    jeu3d = json.load(open(os.path.join(RACINE, 'contenu', 'jeu.json'), encoding='utf-8'))
    if jeu3d.get('musiques') != lire('jeu.json').get('musiques'):
        if lire('jeu.json').get('musiques'): jeu3d['musiques'] = lire('jeu.json')['musiques']
        else: jeu3d.pop('musiques', None)
        open(os.path.join(RACINE, 'contenu', 'jeu.json'), 'w', encoding='utf-8').write(json.dumps(jeu3d, ensure_ascii=False, indent=1) + '\n')
    v = lire('village.json')
    ecrire('village.json', {'_aide': "Copie de village.json → minage et de jeu.json → village (le Village des Joueurs : enclos, jardiniers ; les parcelles : ferme3d.json) d'Animone 2D (tools/copier_histoire.py).",
                            'minage': v.get('minage', {}), 'terrains': lire('jeu.json').get('village', {})})
    co = {'actif': True, 'sauvage': 80, 'heritage': 60, 'mutation': 10,
          'palette': ['#ff9a9a', '#ffc36b', '#fff27a', '#9cf08a', '#7fe8d8', '#8ccfff', '#a59cff', '#e39cff', '#ff9cd2', '#c8c8c8', '#9a7cff', '#7cffb0']}
    co.update(lire('vivant.json').get('couleurs') or {})        # les mêmes valeurs par défaut qu'Animone 2D (vivant_donnees.h)
    ecrire('couleurs.json', {'_aide': "Copie de vivant.json → couleurs d'Animone 2D (tools/copier_histoire.py) : l'élevage de couleurs.", **co})
    bo = lire('boutiques.json')
    ecrire('boutiques.json', {'_aide': "Copie de boutiques.json d'Animone 2D (tools/copier_histoire.py) : objets en plus selon les badges, "
                                       "Boutique des Exploits (Jetons d'Exploit), marchand ambulant.",
                              **{k: v for k, v in bo.items() if k != '_aide'}})
    print(len(q['quetes']), 'quêtes,', len(b['badges']), 'badges,', len(o['objets']), 'objets')


if __name__ == '__main__':
    main()
