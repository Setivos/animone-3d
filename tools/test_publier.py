#!/usr/bin/env python3
"""Essai du brouillon et de « Publier » (serveur3d.py, demande de steve 2026-12-21).

    python3 tools/test_publier.py

Lance un serveur sur une copie du contenu, change un fichier par l'atelier, et vérifie que les joueurs ne le reçoivent
qu'après « Publier » ; qu'une console « aperçu » reçoit le brouillon ; qu'« Annuler » remet le fichier des joueurs.
Finit par « 0 erreur(s) » si tout va bien."""
import http.cookiejar, json, os, shutil, subprocess, sys, tempfile, time, urllib.request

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
    finally:
        srv.terminate(); srv.wait()
        shutil.rmtree(tmp, ignore_errors=True)
    print('%d erreur(s)' % erreurs)
    sys.exit(1 if erreurs else 0)


if __name__ == '__main__':
    main()
