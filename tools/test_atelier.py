#!/usr/bin/env python3
"""Essai des pages de l'atelier 3D reprises d'Animone 2D (serveur3d.py : atelier/tout, verifier, afaire, historiques, sons ; fiches.py ; convertir2d.py).

    python3 tools/test_atelier.py

Lance un serveur sur une copie du contenu (dossier temporaire), se connecte, appelle chaque route, vérifie qu'aucun souci
grave n'est trouvé dans le contenu du dépôt, enregistre un fichier (historique), envoie puis retire un bruitage,
et vérifie que les pages de l'atelier sont servies. Finit par « 0 erreur(s) » si tout va bien."""
import http.cookiejar, json, urllib.error, os, shutil, struct, subprocess, sys, tempfile, time, urllib.request, base64

ICI = os.path.dirname(os.path.abspath(__file__)); DEPOT = os.path.dirname(ICI)
PORT = 8898
erreurs = 0


def verif(ok, quoi):
    global erreurs
    print(('ok    ' if ok else 'ECHEC ') + quoi, flush=True)
    erreurs += 0 if ok else 1


def main():
    tmp = tempfile.mkdtemp(prefix='atelier3d-')
    shutil.copytree(os.path.join(DEPOT, 'serveur'), os.path.join(tmp, 'serveur'), ignore=shutil.ignore_patterns('__pycache__', 'donnees', 'admin.json'))
    shutil.copytree(os.path.join(DEPOT, 'contenu'), os.path.join(tmp, 'contenu'))
    shutil.copy(os.path.join(DEPOT, 'tools', 'gen_animone3d.py'), os.path.join(tmp, 'serveur'))     # à côté du serveur, comme dans le paquet du NAS
    env = dict(os.environ, PYTHONIOENCODING='utf-8', ANIMONE3D_DONNEES=os.path.join(tmp, 'donnees'))
    srv = subprocess.Popen([sys.executable, 'serveur3d.py', '../contenu', str(PORT)], cwd=os.path.join(tmp, 'serveur'), env=env,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    cj = http.cookiejar.CookieJar(); op = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(cj))
    base = 'http://127.0.0.1:%d' % PORT

    def api(quoi, d=None):
        r = op.open(urllib.request.Request(base + '/api/admin/' + quoi, data=json.dumps(d or {}).encode(), method='POST'), timeout=60)
        return json.loads(r.read().decode('utf-8'))
    try:
        for _ in range(50):
            try:
                op.open(base + '/atelier/', timeout=2); break
            except OSError:
                time.sleep(0.2)
        api('motdepasse', {'mdp': 'essai-atelier'})
        t = api('atelier/tout')
        verif(len(t['animones']) > 400 and len(t['cartes']) > 50, 'atelier/tout : %d Animones, %d cartes' % (len(t['animones']), len(t['cartes'])))
        verif(all('modele' not in a for a in t['animones']), 'atelier/tout : sans les modèles 3D')
        verif(sum(len(c['liens']) for c in t['cartes']) > 20, 'atelier/tout : qui pose les drapeaux et donne les quêtes')
        v = api('atelier/verifier')['soucis']; g = [x['texte'] for x in v if x['grave']]
        verif(not g, 'Vérifier : aucun souci grave' + ('' if not g else ' (%s)' % ' ; '.join(g[:3])))
        verif('afaire' in api('atelier/afaire'), 'À faire')
        # un enregistrement, puis l'historique
        l = api('atelier/lire', {'chemin': 'theme.json'}); l['donnees']['coins'] = 0.9
        api('atelier/ecrire', {'chemin': 'theme.json', 'donnees': l['donnees'], 'version': l['version']})
        h = api('atelier/historiques')
        verif([x['chemin'] for x in h['versions']] == ['theme.json'] and any('theme.json' in j['m'] for j in h['journal']), 'Historique des fichiers et journal')
        r = api('atelier/restaurer', {'chemin': 'theme.json', 'id': h['versions'][0]['id']})
        verif(api('atelier/lire', {'chemin': 'theme.json'})['donnees'].get('coins') == 1.0 and r.get('ok'), 'Remettre une version')
        # une pièce détaillée (formes tournées, « tour ») enregistrée sans rien changer garde ses formes ; les modèles tout prêts restent
        p = api('apparence_piece', {'id': 'corps-articule'}); api('apparence_ecrire', dict(p, version=None))
        q = api('apparence_piece', {'id': 'corps-articule'})
        verif([(x['forme'], x.get('profil')) for x in q['formes']] == [(x['forme'], x.get('profil')) for x in p['formes']] and any(x['forme'] == 'tour' for x in q['formes']),
              'Personnages : le corps articulé garde ses formes en l\'enregistrant')
        verif(len(api('atelier/lire', {'chemin': 'apparence3d.json'})['donnees'].get('modeles', [])) >= 6, 'Personnages : les modèles tout prêts sont gardés')
        # une correction sûre : une zone sans carte sur la carte du monde
        m = api('atelier/lire', {'chemin': 'monde.json'}); m['donnees']['zones'].append({'carte': 'carte-fantome', 'x': 0, 'y': 0, 'icone': 'route'})
        api('atelier/ecrire', {'chemin': 'monde.json', 'donnees': m['donnees'], 'version': m['version']})
        s = [x for x in api('atelier/verifier')['soucis'] if x.get('corriger') == 'zone:carte-fantome']
        verif(len(s) == 1, 'Vérifier trouve la zone sans carte')
        api('atelier/verifier', {'corriger': 'zone:carte-fantome'})
        verif(not any(z['carte'] == 'carte-fantome' for z in api('atelier/lire', {'chemin': 'monde.json'})['donnees']['zones']), 'Corriger : zone retirée')
        # un bruitage : envoyer, lister, retirer
        n = 2205
        wav = b'RIFF' + struct.pack('<I', 36 + n * 2) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 1, 22050, 44100, 2, 16) + b'data' + struct.pack('<I', n * 2) + b'\0' * (n * 2)
        api('atelier/sons', {'action': 'envoyer', 'dossier': 'sons', 'nom': 'ok', 'data': 'data:audio/wav;base64,' + base64.b64encode(wav).decode()})
        verif('ok.wav' in api('atelier/sons')['sons'] and op.open(base + '/sons/ok.wav').status == 200, 'Sons : bruitage envoyé et servi')
        api('atelier/sons', {'action': 'supprimer', 'chemin': 'sons/ok.wav'})
        verif('ok.wav' not in api('atelier/sons')['sons'], 'Sons : bruitage retiré')
        try:
            api('atelier/sons', {'action': 'envoyer', 'dossier': 'sons', 'nom': 'inconnu', 'data': 'data:audio/wav;base64,' + base64.b64encode(wav).decode()})
            verif(False, 'Sons : un bruitage inconnu est refusé')
        except urllib.error.HTTPError:
            verif(True, 'Sons : un bruitage inconnu est refusé')
        # les ambiances et les musiques par saison et par lieu (steve, 2026-12-23) : mon son à la place de celui du jeu ; les musiques du jeu restent
        r = api('atelier/sons'); D = 'data:audio/wav;base64,' + base64.b64encode(wav).decode()
        verif(op.open(base + '/atelier/ambiances.js').status == 200 and len(r['duJeu']) >= 30 and set(r['duJeu']) <= set(r['musiques']) and op.open(base + '/musiques/village-hiver.ogg').status == 200, 'Ambiances : page et musiques servies')
        verif(not [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'ambiances'], 'Ambiances : aucun souci dans le dépôt')
        api('atelier/sons', {'action': 'envoyer', 'dossier': 'perso', 'nom': 'ferme-vache', 'data': D})
        verif('ferme-vache.wav' in api('atelier/sons')['perso'] and op.open(base + '/sons/perso/ferme-vache.wav').status == 200 and op.open(base + '/sons/ferme-vache.ogg').status == 200, 'Ambiances : mon son, celui du jeu est gardé')
        api('atelier/sons', {'action': 'supprimer', 'chemin': 'sons/perso/ferme-vache.wav'}); verif(not api('atelier/sons')['perso'], 'Ambiances : le son du jeu est remis')
        ogg = 'data:audio/ogg;base64,' + base64.b64encode(open(os.path.join(DEPOT, 'contenu', 'musiques', 'fete.ogg'), 'rb').read()).decode()
        for q, m in (({'action': 'envoyer', 'dossier': 'perso', 'nom': 'inconnu', 'data': D}, 'un son inconnu'), ({'action': 'envoyer', 'dossier': 'musiques', 'nom': 'fete', 'data': ogg}, 'écraser une musique du jeu'), ({'action': 'supprimer', 'chemin': 'musiques/fete.ogg'}, 'supprimer une musique du jeu')):
            try:
                api('atelier/sons', q); verif(False, 'Ambiances : %s est refusé' % m)
            except urllib.error.HTTPError:
                verif(True, 'Ambiances : %s est refusé' % m)
        l = api('atelier/lire', {'chemin': 'sons3d.json'}); S = l['donnees']; S['musiques'][0]['musique'] = 'musique-fantome'; S['ambiances'][0]['sons'] = ['son-fantome']; S['ambiances'][1]['lieux'] = ['lieu-fantome']; S['musiques'][1]['saisons'] = ['saison-fantome']
        api('atelier/ecrire', {'chemin': 'sons3d.json', 'donnees': S, 'version': l['version']})
        verif(len([x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'ambiances']) == 4, 'Vérifier : musique, son, lieu et saison inconnus')
        # Ombres et lumières (serveur/lumieres3d.js) : ses réglages s'écrivent ; une Release ajoute seulement les nouveaux
        l = api('atelier/lire', {'chemin': 'eclairage.json'}); l['donnees']['decors']['lampadaire']['rayon'] = 7
        r = api('atelier/ecrire', {'chemin': 'eclairage.json', 'donnees': l['donnees'], 'version': l['version']})
        verif(r.get('ok') and api('atelier/lire', {'chemin': 'eclairage.json'})['donnees']['decors']['lampadaire']['rayon'] == 7, 'Ombres et lumières : enregistrer')
        # les icônes (serveur/page_icones3d.js) : la recette s'écrit, l'image s'envoie ; le contenu du dépôt n'a pas d'objet sans icône
        ic = api('atelier/lire', {'chemin': 'icones3d.json'}); J = ic['donnees']; objets = api('atelier/lire', {'chemin': 'objets.json'})['donnees']['objets']
        sans = [o['id'] for o in objets if o.get('type') not in ('meuble', 'faune') and not os.path.exists(os.path.join(DEPOT, 'contenu', 'icones', o['id'] + '.png'))]
        verif(not sans, 'Icônes : chaque objet a la sienne' + (' (sans icône : %s ; lancer node tools/icones_objets.js)' % ', '.join(sans[:8]) if sans else ''))
        verif(all(os.path.exists(os.path.join(DEPOT, 'contenu', 'icones', g + k + '.png')) for g, c in (('ui-', 'menus'), ('type-', 'types')) for k in J[c]), 'Icônes : menus et types dessinés')
        J['objets']['baie-douce'] = {'forme': 'pomme', 'c1': '#ff0000'}; api('atelier/ecrire', {'chemin': 'icones3d.json', 'donnees': J, 'version': ic['version']})
        png = open(os.path.join(DEPOT, 'contenu', 'icones', 'nectar.png'), 'rb').read()
        op.open(urllib.request.Request(base + '/api/admin/envoyer?chemin=icones/baie-douce.png', data=png, method='POST'), timeout=30).read()
        verif(op.open(base + '/icones/baie-douce.png', timeout=30).read() == png and api('atelier/lire', {'chemin': 'icones3d.json'})['donnees']['objets']['baie-douce']['forme'] == 'pomme', 'Icônes : enregistrer une icône')
        verif(urllib.request.urlopen(base + '/icones/baie-douce.png', timeout=30).read() != png, 'Icônes : les joueurs ne la reçoivent pas avant « Publier »')
        verif(any('sans icône' in x['texte'] for x in api('atelier/verifier')['soucis']) == bool(sans), 'Vérifier : les objets sans icône')
        # bâtiments et meubles animés (steve, 2026-12-22) : enregistrer sans rien changer garde les mouvements, l'enseigne, les bords de toit ; une Release redessine ce que personne n'a changé
        for quoi, cle, nom in (('decor', 'nom', 'moulin'), ('decor', 'nom', 'boutique'), ('meuble', 'sorte', 'horloge'), ('meuble', 'sorte', 'coffre-carte')):
            a = api(quoi, {cle: nom}); api(quoi + '_ecrire', dict(a, objets=[], tourner=False)); b = api(quoi, {cle: nom})
            sans = lambda f: {k: v for k, v in f.items() if k in ('formes', 'enseigne', 'guirlande', 'batiment', 'seulJSON')}
            mv = lambda f: [(s.get('anim'), s.get('pivot'), s.get('angle'), s.get('role'), s.get('texture')) for s in f['formes']]
            verif(mv(a) == mv(b) and {k: v for k, v in sans(a).items() if k != 'formes'} == {k: v for k, v in sans(b).items() if k != 'formes'}, 'fiche inchangée : %s %s (mouvements, enseigne, toit)' % (quoi, nom))
        sys.path.insert(0, os.path.join(DEPOT, 'serveur')); import serveur3d as s3
        vieux = [{'forme': 'boite', 'pos': [0, .5, 0], 'taille': [.2, .5, .2], 'couleur': '#aa8844'}]; neuf = {'avant': {'lit': [s3.modele_empreinte(vieux)]}, 'meubles': [{'sorte': 'lit', 'formes': [{'forme': 'sphere'}]}]}
        ici = {'meubles': [{'sorte': 'lit', 'nom': 'Mon lit', 'formes': vieux}]}; change = {'meubles': [{'sorte': 'lit', 'formes': [dict(vieux[0], lum=1)]}]}
        verif(s3.redessiner_modeles(ici, neuf, 'meubles', 'sorte') == 1 and ici['meubles'][0]['nom'] == 'Mon lit' and ici['meubles'][0]['formes'][0]['forme'] == 'sphere'
              and s3.redessiner_modeles(change, neuf, 'meubles', 'sorte') == 0, 'une Release redessine un meuble gardé sur le NAS seulement si personne ne l\'a changé')
        # le décor de saison : lu, changé, vérifié ; ses textures sont dans la page Textures
        l = api('atelier/lire', {'chemin': 'saisons3d.json'}); S = l['donnees']['saisons']
        verif({'noel', 'hiver', 'printemps', 'ete', 'automne', 'halloween', 'paques', 'nouvel-an'} <= {x['id'] for x in S}, 'Décor de saison : %d saisons' % len(S))
        tx = {t['nom']: t for t in api('textures')['textures']}
        verif('saison automne' in tx['feuilles-mortes']['utilise'] and tx['neige-douce']['chemin'], 'Décor de saison : textures connues de la page Textures')
        verif(not [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'saisons'], 'Décor de saison : aucun souci dans le dépôt')
        S[0]['du'] = '13-40'; S[0].setdefault('parterre', {})['texture'] = 'texture-fantome'; S[0]['decors'] = [{'carte': 'carte-fantome', 'x': 1, 'y': 1, 'type': 'decor-fantome'}]; S[0]['paques'] = [3, -3]; S[0]['facades'] = {'devant': ['facade-fantome'], 'toit': 'toit-fantome'}
        api('atelier/ecrire', {'chemin': 'saisons3d.json', 'donnees': l['donnees'], 'version': l['version']})
        verif(len([x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'saisons']) == 7, 'Vérifier : date, Pâques, texture, carte et décors de saison inconnus')
        # les quêtes 3D (steve, 2026-12-23) : aucun souci dans le dépôt, une étape cassée est trouvée, une Release ajoute ses quêtes au fichier gardé
        q3 = lambda: [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'quetes3d']
        verif(not q3(), 'Quêtes 3D : aucun souci dans le dépôt')
        l = api('atelier/lire', {'chemin': 'quetes3d.json'}); av = json.loads(json.dumps(l['donnees']))
        e = next(e for e in l['donnees']['quetes'][0]['etapes'] if e['type'] == 'parler'); e['qui'] = 'Personne'; l['donnees']['quetes'][1]['recompense'] = {'objets': ['objet-fantome:2']}
        r = api('atelier/ecrire', {'chemin': 'quetes3d.json', 'donnees': l['donnees'], 'version': l['version']})
        verif(len(q3()) == 2, 'Quêtes 3D : Vérifier trouve la personne absente et la récompense inconnue')
        api('atelier/ecrire', {'chemin': 'quetes3d.json', 'donnees': av, 'version': r['version']})
        import importlib.util as iu
        sp = iu.spec_from_file_location('s3q', os.path.join(DEPOT, 'serveur', 'serveur3d.py')); sq = iu.module_from_spec(sp); sp.loader.exec_module(sq)
        ici = json.loads(json.dumps(av)); perdue = ici['quetes'].pop(3); ici['acteurs'].pop(); ici['quetes'][0]['nom'] = 'Mon nom'; n = 0
        n += sq.fusionner_json(ici, json.loads(json.dumps(av)), *sq.FUSION_LISTES['contenu/quetes3d.json'])
        for l2, c2 in sq.FUSION_PLUS['contenu/quetes3d.json']:
            n += sq.fusionner_json(ici, {l2: av[l2]}, l2, c2)
        verif(n == 2 and perdue in ici['quetes'] and ici['quetes'][0]['nom'] == 'Mon nom', 'Quêtes 3D : une Release ajoute ses quêtes et ses personnages, sans toucher aux miens')
        # la ferme (steve, 2026-12-23) : lue, changée, vérifiée ; une Release ajoute ses objets, sa carte et sa zone aux fichiers gardés
        verif(not [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'ferme'], 'Ferme : aucun souci dans le dépôt')
        l = api('atelier/lire', {'chemin': 'ferme3d.json'}); l['donnees']['plantes'][0]['minutes'] = 7; l['donnees']['plantes'][0]['recolte'] = 'legume-fantome'
        api('atelier/ecrire', {'chemin': 'ferme3d.json', 'donnees': l['donnees'], 'version': l['version']})
        verif(api('atelier/lire', {'chemin': 'ferme3d.json'})['donnees']['plantes'][0]['minutes'] == 7 and len([x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'ferme']) == 1, 'Ferme : enregistrer, et Vérifier trouve la récolte inconnue')
        # la pêche, les insectes et le musée (steve, 2026-12-23)
        verif(not [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'musee'], 'Musée : aucun souci dans le dépôt')
        l = api('atelier/lire', {'chemin': 'musee3d.json'}); E = l['donnees']['especes']; E[0]['rarete'] = 5; E[1]['modele'] = 'faune-fantome'; E[2]['eaux'] = []; E[3]['heures'] = [[8, 8]]; l['donnees']['paliers'][0]['objet'] = 'objet-fantome'
        api('atelier/ecrire', {'chemin': 'musee3d.json', 'donnees': l['donnees'], 'version': l['version']})
        verif(api('atelier/lire', {'chemin': 'musee3d.json'})['donnees']['especes'][0]['rarete'] == 5 and len([x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'musee']) == 4, 'Musée : enregistrer, et Vérifier trouve le modèle, la place, les heures et le cadeau')
        # la salle d'arcade : servie, vérifiée ; ses classements de la semaine
        verif(op.open(base + '/atelier/arcade.js').status == 200 and op.open(base + '/textures/arcade-pince.png').status == 200, "Salle d'arcade : page et affiches servies")
        verif(not [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'arcade'], "Salle d'arcade : aucun souci dans le dépôt")
        l = api('atelier/lire', {'chemin': 'arcade3d.json'}); J = l['donnees']['jeux']; J[0]['paliers'] = [50, 20, 90]; J[1]['prix'] = ['objet-fantome:1']; J[2]['borne'] = 'borne-fantome'
        api('atelier/ecrire', {'chemin': 'arcade3d.json', 'donnees': l['donnees'], 'version': l['version']})
        verif(len([x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'arcade']) == 3, "Vérifier : paliers, prix et borne d'arcade")
        s3.RACINE = os.path.join(DEPOT, 'contenu'); co = s3._concours_connus()
        verif({'arcade-%s' % k for k in ('briques', 'labyrinthe', 'etoiles', 'gelees', 'pince')} <= set(co) and 'concours-baies' in co, "Salle d'arcade : le classement de la semaine des cinq jeux")
        # la Place des Jeux : aucun souci dans le dépôt, les fautes sont vues ; ses classements ; une liste de cartes gardée reçoit les nouvelles
        verif(not [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'transports'], 'Transports : aucun souci dans le dépôt')
        l = api('atelier/lire', {'chemin': 'transports.json'}); T = l['donnees']; T['train']['gares'][0]['x'] = 20; T['train']['gares'][1]['ligne'] = 'fantome'; T['barque']['lieux'][0].update(x=3.5, y=6.5); T['monture']['selles'][0]['modele'] = 'selle-fantome'; T['monture']['jamais'].append('animone-fantome')
        api('atelier/ecrire', {'chemin': 'transports.json', 'donnees': T, 'version': l['version']})
        verif(len([x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'transports']) == 5, 'Vérifier : gare sur un passage, ligne, barque à terre, selle et Animone inconnus des Transports')
        verif(not [x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'jeux3d'], 'Place des Jeux : aucun souci dans le dépôt')
        l = api('atelier/lire', {'chemin': 'jeux3d.json'}); J = l['donnees']; J['course']['coureurs'].append('animone-fantome'); J['echoppe']['lots'].append({'tenue': 'tenue-fantome', 'prix': 3}); J['cuisine']['recettes'][0]['dans'].append('cailloux'); J['cache']['cartes'].append('carte-fantome')
        api('atelier/ecrire', {'chemin': 'jeux3d.json', 'donnees': J, 'version': l['version']})
        verif(len([x for x in api('atelier/verifier')['soucis'] if x['onglet'] == 'jeux3d']) == 4, 'Vérifier : Animone, tenue, ingrédient et carte inconnus de la Place des Jeux')
        co = s3._concours_connus() if s3.RACINE and os.path.exists(os.path.join(s3.RACINE, 'jeux3d.json')) else None
        verif(co is None or {'fete-course', 'fete-peche', 'fete-cuisine', 'fete-cache', 'fete-danse'} <= set(co), 'Place des Jeux : cinq classements de la semaine')
        a, b = {'cartes': [{'id': 'a'}, {'id': 'ma-carte'}]}, {'cartes': [{'id': 'a'}, {'id': 'place-des-jeux'}]}
        verif(s3.fusionner_json(a, b, 'cartes', 'id') == 1 and {x['id'] for x in a['cartes']} == {'a', 'ma-carte', 'place-des-jeux'}, 'une Release ajoute sa carte à une liste gardée')
        # le Studio IA : les prompts et les décors inventés (tools/test_studio.js), puis un décor inventé créé pour de bon
        st = api('studio')
        verif(len(st['animones']) > 400 and len(st['decors']) > 50 and all(x['formes'] for x in st['animones']) and 'bipede' in st['os'], 'studio : %d Animones, %d décors, %d meubles' % (len(st['animones']), len(st['decors']), len(st['meubles'])))
        for f in ('studio3d.js', 'studio3d_idees.js', 'lumieres3d.js', 'icones3d.js', 'page_icones3d.js'):
            verif(op.open(base + '/admin/' + f).status == 200, 'page servie : ' + f)
        if shutil.which('node'):
            rep, idee = os.path.join(tmp, 'studio.json'), os.path.join(tmp, 'idee.json')
            json.dump(st, open(rep, 'w', encoding='utf-8'))
            r = subprocess.run(['node', os.path.join(DEPOT, 'tools', 'test_studio.js'), rep, idee], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            print(r.stdout.decode('utf-8', 'replace').rstrip()); verif(r.returncode == 0, 'Studio IA : prompts et décors inventés')
            if r.returncode == 0:
                x = json.load(open(idee, encoding='utf-8'))
                api('decor_nouveau', {'nom': x['id'], 'titre': x['nom']})
                api('decor_ecrire', {'nom': x['id'], 'titre': x['nom'], 'formes': x['formes'], 'tourner': x['tourner'], 'varier': 0.12})
                lu = api('decor', {'nom': x['id']})
                verif(len(lu['formes']) == len(x['formes']) and [s['pos'] for s in lu['formes']] == [s['pos'] for s in x['formes']], 'Studio IA : décor inventé créé (%s)' % x['id'])
        else:
            print('(Node absent : tools/test_studio.js pas lancé)')
        # les pages reprises d'Animone 2D (fiches.py) : enregistrer sans rien changer ne change rien
        lit = lambda c: api('atelier/lire', {'chemin': c})['donnees']
        D = api('atelier/fiches/tout')
        verif(len(D['creatures']) > 400 and len(D['tenues']) > 20 and len(D['cartes']) > 50, 'fiches/tout')
        for cid in ('pyrenard', D['creatures'][-1]['id'], next(c['id'] for c in D['creatures'] if (c.get('evolution') or {}).get('objet'))):
            av = lit('animones/%s.json' % cid); api('atelier/fiches/animone', {'animone': next(c for c in D['creatures'] if c['id'] == cid)})
            verif(lit('animones/%s.json' % cid) == av, 'fiche inchangée : animone %s (modèle 3D gardé)' % cid)
        av = lit('attaques.json'); a = next(x for x in av if x['id'] == 'souffle-glace'); api('atelier/fiches/attaque', {'attaque': a})
        verif(lit('attaques.json') == av, 'fiche inchangée : attaque (la chance des crans gardée)')
        av = lit('objets.json')
        for o in [next(x for x in av['objets'] if x['type'] == t) for t in sorted({x['type'] for x in av['objets']})]:
            api('atelier/fiches/objet', {'objet': o})
        verif(lit('objets.json') == av, 'fiches inchangées : un objet de chaque sorte')
        b = lit('boutiques.json'); c = json.loads(json.dumps(b)); c['exploits']['objets'] = [x.strip() for x in c['exploits']['objets'].split(',')]
        api('atelier/fiches/reglages', {'fichier': 'boutiques.json', 'donnees': c})
        verif(lit('boutiques.json')['exploits']['objets'] == b['exploits']['objets'], 'boutiques : les listes restent du texte (lues ainsi par le jeu)')
        av = lit('duel3d.json'); api('atelier/fiches/reglages', {'fichier': 'duel3d.json', 'donnees': json.loads(json.dumps(av))})
        verif(lit('duel3d.json') == av, 'réglages inchangés : duel3d.json')
        c = json.loads(json.dumps(av)); c['departs']['decks'][0]['cartes'][0] = 'nimporte-quoi'
        verif('nimporte-quoi' in api('atelier/fiches/reglages', {'fichier': 'duel3d.json', 'donnees': c}).get('erreur', '') and lit('duel3d.json') == av, 'deck de départ refusé : carte inconnue')
        av = lit('duel.json'); du = json.loads(json.dumps(av)); r = api('atelier/fiches/duel', du)
        verif(r.get('ok') and all(lit('duel.json')[k] == av[k] for k in ('extensions', 'dresseurs')), 'cartes inchangées : duel.json (nouveaux effets, météos, marée)')
        du['extensions'][-1]['cartes'].append({'id': 'sort-essai', 'sorte': 'sort', 'nom': 'Essai', 'cout': 1, 'effet': 'guerir', 'valeur': 2, 'rarete': 'rare', 'texte': 'Un essai.'})
        verif(api('atelier/fiches/duel', du).get('ok') and lit('duel.json')['extensions'][-1]['cartes'][-1]['effet'] == 'guerir', 'une carte créée dans l\'atelier')
        for q, d in (('animone', {'animone': {'id': 'pyrenard', 'types': []}}), ('supprimer', {'quoi': 'animone', 'id': 'trefflin'}), ('inconnu', {}), ('attaque', {'attaque': 'x'})):
            verif(bool(api('atelier/fiches/' + q, d).get('erreur')), 'fiches : refusé (%s)' % q)
        # une partie d'Animone 2D -> 3D (convertir2d.py)
        sys.path.insert(0, os.path.join(DEPOT, 'tools')); import sauvegarde2d_essai
        s2 = sauvegarde2d_essai.sauvegarde()
        r = api('atelier/import2d/voir', {'texte': json.dumps({'nom': 'Lea', 'sauvegarde': json.dumps(s2)})})
        verif(r['nom'] == 'Lea' and r['bilan']['bilan']['badges'] == 1 and len(r['partie']['equipe']) == 2, 'import 2D : le bilan (fichier du NAS d\'Animone 2D)')
        r = api('atelier/import2d/creer', {'texte': json.dumps(s2), 'nom': 'Lea', 'nouveau_code': '1234'})
        j = json.loads(op.open(urllib.request.Request(base + '/api/jeu/ouvrir', data=json.dumps({'id': r['id'], 'code': '1234'}).encode(), method='POST')).read().decode('utf-8'))
        verif(j['nom'] == 'Lea' and j['partie']['argent'] == 4321 and len(j['partie']['sac']) == 91, 'import 2D : la partie s\'ouvre dans Animone 3D avec son code')
        for t, quoi in (('{"equipe": [{"animone": "trefflin"}]}', 'déjà en 3D'), ('pas du json', 'illisible'), (json.dumps(s2), 'nom déjà pris')):
            try:
                api('atelier/import2d/creer', {'texte': t, 'nom': 'Lea', 'nouveau_code': '1234'}); verif(False, 'import 2D refusé : ' + quoi)
            except urllib.error.HTTPError:
                verif(True, 'import 2D refusé : ' + quoi)
        # un décor garde sa souplesse au vent (« souple »), et la reperd quand la case est vidée
        def souple(v):
            x = api('decor', {'nom': 'arbre'}); api('decor_ecrire', dict(x, version=None, **({} if v is None else {'souple': v})))
            return api('decor', {'nom': 'arbre'}).get('souple')
        verif([souple(0.65), souple(None), souple('')] == [0.65, 0.65, None], 'décor : souple au vent')
        for f in ('fiches.js', 'jeux3d.js', 'fiches_aventure.js', 'fiches_village.js', 'fiches_duel.js', 'fiches_vivant.js', 'index.html', 'outils.js', 'monde.js', 'calendrier.js', 'schema.js', 'equilibre.js', 'sons.js', 'nature.js', 'sols.js', 'saisons.js', 'interieurs.js', 'ferme.js', 'maison.js', 'transports.js', 'musee.js', 'evenements.js', 'quetes3d.js'):
            verif(op.open(base + '/atelier/' + f).status == 200, 'page servie : ' + f)
    finally:
        srv.terminate(); srv.wait(5)
        shutil.rmtree(tmp, ignore_errors=True)
    print('%d erreur(s)' % erreurs)
    return 1 if erreurs else 0


if __name__ == '__main__':
    sys.exit(main())
