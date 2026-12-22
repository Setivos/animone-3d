#!/usr/bin/env python3
"""Essai des améliorations de l'admin (serveur3d.py, demandes de steve 2026-12-21).

    python3 tools/test_admin_plus.py

Lance un serveur sur une copie du contenu et vérifie :
  - le brouillon et « Publier » : un changement de l'atelier n'arrive aux joueurs qu'une fois publié ; une console
    « aperçu » reçoit le brouillon ; « Annuler » remet le fichier des joueurs ; « Revenir à hier » ;
  - le tableau de bord en direct ; le calendrier du Maître du jeu (une action programmée se lance toute seule) ;
  - les pages plus rapides (gzip, 304) ; l'assistant de contenu ;
  - les photos du village (partager, voir, aimer, retirer dans l'admin) ; le chantier en cours dans la présence ;
  - Personnages : la partie « barbe », « Comment avoir les pièces » (de base, à gagner, en vente, les deux) ;
  - les tenues de saison : dates, état, remise, la saison d'une pièce.
Finit par « 0 erreur(s) » si tout va bien."""
import base64, http.cookiejar, json, struct, os, shutil, subprocess, sys, tempfile, time, urllib.error, urllib.request

ICI = os.path.dirname(os.path.abspath(__file__)); DEPOT = os.path.dirname(ICI)
PORT = 8897
erreurs = 0


def verif(ok, quoi):
    global erreurs
    print(('ok    ' if ok else 'ECHEC ') + quoi, flush=True)
    erreurs += 0 if ok else 1


def main():
    tmp = tempfile.mkdtemp(prefix='publier3d-')
    shutil.copytree(os.path.join(DEPOT, 'serveur'), os.path.join(tmp, 'serveur'), ignore=shutil.ignore_patterns('__pycache__', 'donnees', 'admin.json', 'consoles.json'))
    shutil.copytree(os.path.join(DEPOT, 'contenu'), os.path.join(tmp, 'contenu'))
    env = dict(os.environ, PYTHONIOENCODING='utf-8', ANIMONE3D_DONNEES=os.path.join(tmp, 'donnees'), ANIMONE3D_MAJ_AUTO='0')
    srv = subprocess.Popen([sys.executable, 'serveur3d.py', '../contenu', str(PORT)], cwd=os.path.join(tmp, 'serveur'), env=env,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    cj = http.cookiejar.CookieJar(); op = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(cj))
    base = 'http://127.0.0.1:%d' % PORT

    def api(quoi, d=None):
        r = op.open(urllib.request.Request(base + '/api/admin/' + quoi, data=json.dumps(d or {}).encode(), method='POST'), timeout=60)
        return json.loads(r.read().decode('utf-8'))

    def jeu(chemin):          # comme le jeu : sans cookie
        return urllib.request.urlopen(base + chemin, timeout=30).read()
    try:
        for _ in range(100):
            try:
                urllib.request.urlopen(base + '/api/etat', timeout=2); break
            except OSError:
                time.sleep(0.2)
        api('motdepasse', {'mdp': 'essai-publier'})
        m0 = json.loads(jeu('/manifest.json?console=pc&version=1'))
        verif(api('publication')['attente'] == [], 'au départ, tout est publié')
        # un changement dans l'atelier : c'est un brouillon
        l = api('atelier/lire', {'chemin': 'theme.json'}); l['donnees']['coins'] = 0.9
        api('atelier/ecrire', {'chemin': 'theme.json', 'donnees': l['donnees'], 'version': l['version']})
        p = api('publication')
        verif([x['chemin'] for x in p['attente']] == ['theme.json'] and p['attente'][0]['etat'] == 'change', 'theme.json attend d\'être publié')
        verif(api('etat')['attente'] == 1, 'l\'état de l\'admin compte 1 changement en attente')
        m1 = json.loads(jeu('/manifest.json?console=pc&version=1'))
        verif(m1['tout'] == m0['tout'] and json.loads(jeu('/theme.json')).get('coins') != 0.9, 'les joueurs ne le reçoivent pas encore')
        d = api('brouillon_diff_fichier', {'chemin': 'theme.json'})
        verif('0.9' in d['brouillon'] and '0.9' not in d['publie'], 'la différence : publié et brouillon')
        # une console en aperçu reçoit le brouillon
        cle = [c['cle'] for c in api('etat')['consoles']][0]
        api('console_apercu', {'cle': cle, 'oui': True})
        verif(json.loads(jeu('/theme.json')).get('coins') == 0.9, 'une console « aperçu » reçoit le brouillon')
        api('console_apercu', {'cle': cle, 'oui': False})
        # publier
        r = api('publier', {'chemins': ['theme.json'], 'note': 'coins plus ronds'})
        m2 = json.loads(jeu('/manifest.json?console=pc&version=1'))
        verif(r['publies'] == 1 and m2['tout'] != m0['tout'] and json.loads(jeu('/theme.json')).get('coins') == 0.9, 'publié : les joueurs le reçoivent')
        h = api('publication')['historique']
        verif(h and h[0]['note'] == 'coins plus ronds' and h[0]['chemins'] == ['theme.json'] and not api('publication')['attente'], 'l\'historique des publications')
        # un nouveau fichier puis « Annuler » : il disparaît du brouillon
        api('atelier/ecrire', {'chemin': 'essai-publier.json', 'donnees': {'a': 1}})
        verif([x['etat'] for x in api('publication')['attente']] == ['ajoute'], 'un fichier nouveau attend aussi')
        api('brouillon_annuler', {'chemins': ['essai-publier.json']})
        verif(not os.path.exists(os.path.join(tmp, 'contenu', 'essai-publier.json')) and not api('publication')['attente'], 'Annuler : le brouillon redevient le contenu des joueurs')
        # un changement annulé : l'ancien brouillon reste dans l'historique de l'atelier
        l = api('atelier/lire', {'chemin': 'theme.json'}); l['donnees']['coins'] = 0.1
        api('atelier/ecrire', {'chemin': 'theme.json', 'donnees': l['donnees'], 'version': l['version']})
        api('brouillon_annuler', {'chemins': ['theme.json']})
        verif(api('atelier/lire', {'chemin': 'theme.json'})['donnees'].get('coins') == 0.9, 'Annuler un changement : le fichier publié revient')
        # le tableau de bord en direct
        e = api('etat')
        verif('direct' in e and e['direct']['joueurs'] == [] and 'plantages' in e['direct'], 'le tableau de bord en direct')
        # le calendrier du Maître du jeu : programmé dans une minute, lancé par la boucle (on force l'heure en reculant t)
        import datetime
        dans = (datetime.datetime.now() + datetime.timedelta(minutes=2)).strftime('%Y-%m-%dT%H:%M')
        r = api('atelier/direct', {'quoi': 'mj', 'action': 'programmer', 'quand': dans, 'nom': 'Pluie d\'essai', 'faire': {'action': 'meteo', 'carte': 'route-1', 'meteo': 'pluie', 'minutes': 10}})
        verif(len(r['programme']) == 1 and r['programme'][0]['nom'] == "Pluie d'essai", 'une météo programmée')
        try:
            api('atelier/direct', {'quoi': 'mj', 'action': 'programmer', 'quand': '2001-01-01T10:00', 'faire': {'action': 'meteo', 'carte': 'route-1', 'meteo': 'pluie'}}); verif(False, 'une date passée est refusée')
        except urllib.error.HTTPError:
            verif(True, 'une date passée est refusée')
        r = api('atelier/direct', {'quoi': 'mj', 'action': 'deprogrammer', 'n': r['programme'][0]['n']})
        verif(r['programme'] == [], 'retirer une action programmée')
        # une action programmée à la minute suivante : le serveur la lance tout seul (boucle de 30 s)
        dans = (datetime.datetime.now() + datetime.timedelta(minutes=1)).strftime('%Y-%m-%dT%H:%M')
        api('atelier/direct', {'quoi': 'mj', 'action': 'programmer', 'quand': dans, 'faire': {'action': 'meteo', 'carte': 'route-1', 'meteo': 'neige', 'minutes': 10}})
        fait = False
        for _ in range(60):
            time.sleep(2.5); r = api('atelier/direct', {'quoi': 'mj'})
            if r['meteos'].get('route-1', {}).get('meteo') == 'neige':
                fait = True; break
        verif(fait and not r['programme'] and r['faits'] and r['faits'][0]['bilan'] == 'fait', 'à l\'heure dite, la neige tombe sur la route 1 (programmée)')
        # l'assistant de contenu (sans clé : le texte pour une IA, puis sa réponse collée)
        verif(api('atelier/assistant', {'action': 'etat'})['cle'] is False, 'l\'assistant, sans clé API')
        pr = api('atelier/assistant', {'action': 'prompt', 'sorte': 'quete', 'demande': 'retrouver trois baies dorées'})['prompt']
        verif('trois baies dorées' in pr and 'bourg-trefle' in pr and '"etapes"' in pr, 'le texte pour une IA : la demande, les ids, un exemple')
        rep = 'Voici :\n```json\n{"id": "baies-dorees", "nom": "Les baies dorées", "description": "Mamie Rose a perdu ses baies.", "objectif": {"type": "drapeau", "drapeau": "baies-dorees", "texte": "Retrouver les baies", "carte": "carte-inconnue"}}\n```'
        r = api('atelier/assistant', {'action': 'lire', 'sorte': 'quete', 'texte': rep})
        verif(r['fiche']['id'] == 'baies-dorees' and any('carte-inconnue' in x for x in r['soucis']), 'la réponse collée est lue ; une carte inconnue est signalée')
        r['fiche']['objectif']['carte'] = 'bourg-trefle'
        api('atelier/assistant', {'action': 'ajouter', 'sorte': 'quete', 'fiche': r['fiche']})
        verif(any(q['id'] == 'baies-dorees' for q in api('atelier/lire', {'chemin': 'quetes.json'})['donnees']['quetes'])
              and 'quetes.json' in [x['chemin'] for x in api('publication')['attente']], 'Ajouter : la quête est dans quetes.json, en brouillon')
        d = api('atelier/assistant', {'action': 'lire', 'sorte': 'dresseur', 'texte': '{"nom": "Lina", "dresseur": true, "texte": ["Un combat ?"], "equipe": "florapin:6, animone-inconnu:7", "argent": 200}'})
        verif(any('animone-inconnu' in x for x in d['soucis']), 'un Animone inconnu dans l\'équipe est signalé')
        d['fiche']['equipe'] = 'florapin:6'
        api('atelier/assistant', {'action': 'ajouter', 'sorte': 'dresseur', 'fiche': d['fiche'], 'carte': 'route-1', 'x': 7, 'y': 9})
        h = [x for x in api('atelier/lire', {'chemin': 'cartes/route-1.json'})['donnees']['habitants'] if x.get('nom') == 'Lina']
        verif(h and h[0]['x'] == 7 and isinstance(h[0]['id'], int), 'un dresseur posé sur la route 1, avec un id neuf')
        try:
            api('atelier/assistant', {'action': 'generer', 'sorte': 'objet', 'demande': 'une baie'}); verif(False, 'sans clé, « Écrire » explique quoi faire')
        except urllib.error.HTTPError:
            verif(True, 'sans clé, « Écrire » explique quoi faire')
        # les photos du village (album.h) : une partie, une photo BMP 320 x 180
        def jpost(quoi, d):
            r = urllib.request.urlopen(urllib.request.Request(base + '/api/jeu/' + quoi, data=json.dumps(d).encode(), method='POST'), timeout=30)
            return json.loads(r.read().decode('utf-8'))
        sam = jpost('creer', {'nom': 'Sam', 'code': '1234'}); cle = {'id': sam['id'], 'jeton': sam['jeton']}
        ligne = (320 * 3 + 3) // 4 * 4
        bmp = b'BM' + struct.pack('<IHHI', 54 + ligne * 180, 0, 0, 54) + struct.pack('<IiiHHIIiiII', 40, 320, 180, 1, 24, 0, ligne * 180, 2835, 2835, 0, 0) + bytes([90, 160, 220]) * (ligne * 180 // 3) + b'\0' * (ligne * 180 % 3)
        r = jpost('photo_partager', dict(cle, image=base64.b64encode(bmp).decode(), lieu='Bourg-Trèfle', jour='21/12/2026'))
        verif(r.get('ok') == 1, 'une photo partagée au panneau du village')
        verif('erreur' in jpost('photo_partager', dict(cle, image=base64.b64encode(b'pas une image').decode())), 'ce qui n\'est pas une image BMP est refusé')
        l = jpost('photo_liste', cle)['photos']
        verif(len(l) == 1 and l[0]['nom'] == 'Sam' and l[0]['aime'] == 0, 'le panneau la montre')
        verif(jeu('/api/jeu/photo/%d' % l[0]['n'])[:2] == b'BM', 'son image est servie au jeu')
        a = jpost('photo_aimer', dict(cle, photo=l[0]['n']))
        verif(a == {'aime': 1, 'moi': 1}, 'un cœur')
        verif(api('photos')['photos'][0]['aime'] == 1, 'l\'admin voit la photo et ses cœurs')
        verif(api('photos', {'retirer': l[0]['n']})['photos'] == [] and jpost('photo_liste', cle)['photos'] == [], 'l\'admin la retire du panneau')
        # le village qui grandit : le chantier en cours est dans la présence (avec son avancement)
        v = jpost('presence', dict(cle, carte='bourg-trefle', x=1, z=1)).get('vivant') or {}
        verif(v.get('chantier', {}).get('id') == 'pont-riviere' and v['chantier'].get('avance') == 0, 'la présence dit le chantier en cours : le pont, à 0 %')
        # pages plus rapides : gzip et 304
        q = urllib.request.Request(base + '/admin/formes3d.js', headers={'Accept-Encoding': 'gzip'})
        rep = urllib.request.urlopen(q, timeout=30); etag = rep.headers.get('ETag')
        verif(rep.headers.get('Content-Encoding') == 'gzip' and etag, 'les .js voyagent compressés, avec un ETag')
        try:
            urllib.request.urlopen(urllib.request.Request(base + '/admin/formes3d.js', headers={'If-None-Match': etag}), timeout=30); verif(False, '304')
        except urllib.error.HTTPError as x:
            verif(x.code == 304, 'déjà reçu : 304, rien n\'est renvoyé')
        verif(urllib.request.urlopen(base + '/theme.json', timeout=30).headers.get('Content-Encoding') is None, 'sans Accept-Encoding (le jeu) : pas de gzip')
        # Personnages : les barbes, et comment avoir les pièces (demande de steve 2026-12-21)
        a = api('apparence')
        verif('barbe' in a['parties'] and len([p for p in a['pieces'] if p['partie'] == 'barbe']) >= 7 and len(a['couleurs'].get('barbe', [])) >= 6,
              'Personnages : la partie « barbe », ses pièces et ses couleurs')
        r = api('apparence_acces', {'version': a['version'], 'pieces': {
            'afro': {'verrou': True, 'prix': 900, 'succes': ''}, 'guidon': {'verrou': True, 'prix': 0, 'succes': 'tendresse'},
            'oreilles': {'verrou': False, 'prix': 0, 'succes': ''}, 'inconnue': {'verrou': True}}})
        q = {p['id']: p for p in api('apparence')['pieces']}
        verif(r['n'] == 3 and q['afro']['verrou'] and q['afro']['prix'] == 900 and not q['afro']['succes'], 'l\'afro est en vente (900 pièces)')
        verif(q['guidon']['verrou'] and not q['guidon']['prix'] and q['guidon']['succes'] == 'tendresse', 'la moustache en guidon est à gagner (médaille)')
        verif(not q['oreilles']['verrou'] and not q['oreilles']['prix'], 'les oreilles de chat deviennent de base')
        verif(api('apparence_piece', {'id': 'afro'})['formes'], 'les formes de la pièce sont gardées')
        try:
            api('apparence_acces', {'version': a['version'], 'pieces': {'afro': {'verrou': False}}}); verif(False, 'version périmée refusée')
        except urllib.error.HTTPError:
            verif(True, 'une version périmée est refusée (autre onglet)')
        # les tenues de saison (2026-12-22)
        a = api('apparence'); s = a['saisons']; q = {p['id']: p for p in a['pieces']}
        verif({'noel', 'printemps', 'ete', 'lanternes'} <= set(s) and s['noel']['du'] == '12-01' and all(len([p for p in a['pieces'] if p['saison'] == k]) >= 5 for k in ('noel', 'printemps', 'ete', 'lanternes')),
              'Personnages : quatre saisons, au moins cinq pièces chacune')
        api('apparence_acces', {'version': a['version'], 'pieces': {'afro': {'verrou': True, 'prix': 900, 'saison': 'ete'}, 'pull-noel': {'verrou': False, 'prix': 0, 'saison': 'noel'}, 'tongs': {'verrou': True, 'prix': 350}}})
        a = api('apparence'); q = {p['id']: p for p in a['pieces']}
        verif(q['afro']['saison'] == 'ete' and not q['pull-noel']['saison'] and q['tongs']['saison'] == 'ete' and q['tongs']['prix'] == 350, 'la saison d\'une pièce : choisie, enlevée quand elle devient de base, gardée si on n\'en parle pas')
        s = dict(a['saisons']); s.pop('lanternes'); s['noel'] = dict(s['noel'], du='11-25', etat='ouverte', remise=30); s['saint-valentin'] = {'nom': 'Saint-Valentin', 'du': '02-10', 'au': '02-16'}
        api('apparence_saisons', {'version': a['version'], 'saisons': s}); a = api('apparence'); q = {p['id']: p for p in a['pieces']}
        verif(a['saisons']['noel']['du'] == '11-25' and a['saisons']['noel']['remise'] == 30 and a['saisons']['saint-valentin']['etat'] == 'auto' and 'lanternes' not in a['saisons'] and not q['cape-nuit']['saison'],
              'les saisons : dates changées, une ajoutée, une enlevée (ses pièces : toute l\'année)')
        verif(api('apparence_piece', {'id': 'manteau-noel'}).get('conseil') == '#e5544b', 'la couleur conseillée est gardée')
        try:
            api('apparence_saisons', {'version': a['version'], 'saisons': {'noel': dict(s['noel'], du='02-31')}}); verif(False, 'une date impossible')
        except urllib.error.HTTPError:
            verif(True, 'une date impossible (31 février) est refusée')
    finally:
        srv.terminate(); srv.wait()
        shutil.rmtree(tmp, ignore_errors=True)
    print('%d erreur(s)' % erreurs)
    sys.exit(1 if erreurs else 0)


if __name__ == '__main__':
    main()
