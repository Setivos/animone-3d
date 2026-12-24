#!/usr/bin/env python3
"""test_maj_nas.py — essaie la mise à jour automatique du serveur du NAS (serveur/serveur3d.py) avec un faux GitHub.

    python3 tools/test_maj_nas.py        # doit finir par « 0 erreur(s) »

1. Une première Release s'installe (le contenu et version.json arrivent, le serveur les distribue).
2. Un fichier changé à la main sur le NAS est gardé à la Release suivante ; un nouveau fichier arrive.
3. Un fichier retiré de la Release s'en va du NAS.
4. Une Release déjà installée ne change rien.
5. Une carte au plan refait (domaine, Bourg-Trèfle) arrive même changée sur le NAS, sans perdre ce que steve y a ajouté.
6. La page d'admin : mot de passe, état, consoles, envoi d'un fichier, retour au fichier de la Release, protection de /maj.
"""
import io, json, os, shutil, socket, subprocess, sys, tempfile, threading, time, urllib.request, zipfile
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ERREURS = 0
RELEASE = {'n': 0, 'zip': b''}


def verifier(ok, quoi):
    global ERREURS
    print(('OK     : ' if ok else 'ÉCHEC  : ') + quoi, flush=True)
    ERREURS += 0 if ok else 1


def paquet(n, fichiers):
    b = io.BytesIO()
    with zipfile.ZipFile(b, 'w') as z:
        z.write(os.path.join(RACINE, 'serveur', 'serveur3d.py'), 'animone3d/serveur3d.py')
        z.writestr('animone3d/contenu/version.json', json.dumps({'build': n}))
        for k, v in fichiers.items():
            z.writestr('animone3d/contenu/' + k, v)
    RELEASE['n'] = n; RELEASE['zip'] = b.getvalue()


class FauxGitHub(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def do_GET(self):
        if self.headers.get('Authorization') != 'Bearer jeton-essai':
            self.send_response(404); self.end_headers(); return
        if self.path.endswith('/releases/latest'):
            d = json.dumps({'tag_name': 'v0.1.%d' % RELEASE['n'], 'published_at': '2026-12-08T12:00:00Z',
                            'assets': [{'name': 'animone3d-nas.zip', 'id': 7, 'size': len(RELEASE['zip'])}]}).encode()
        elif self.path.endswith('/releases/assets/7'):
            d = RELEASE['zip']
        else:
            self.send_response(404); self.end_headers(); return
        self.send_response(200); self.send_header('Content-Length', str(len(d))); self.end_headers(); self.wfile.write(d)


def port_libre():
    s = socket.socket(); s.bind(('127.0.0.1', 0)); p = s.getsockname()[1]; s.close(); return p


def installer(base):
    r = urllib.request.Request(base + '/maj/installer', data=b'', method='POST', headers={'Accept': 'application/json'})
    try:
        with urllib.request.urlopen(r, timeout=30) as f:
            return json.loads(f.read())
    except urllib.error.HTTPError as e:
        return json.loads(e.read())


def admin(base, d, lire):
    import http.cookiejar
    pot = http.cookiejar.CookieJar()
    ouvre = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(pot))

    def api(quoi, corps=None, brut=False, o=ouvre):
        data = None if corps is None else (corps if brut else json.dumps(corps).encode())
        try:
            with o.open(urllib.request.Request(base + '/api/admin/' + quoi, data=data), timeout=30) as f:
                return f.status, json.loads(f.read())
        except urllib.error.HTTPError as e:
            return e.code, json.loads(e.read() or b'{}')
    page = urllib.request.urlopen(base + '/admin').read().decode()
    verifier('Animone 3D : admin du NAS' in page, 'la page /admin s\'affiche')
    verifier(api('statut') == (200, {'mdp': False, 'connecte': False}), 'première visite : pas encore de mot de passe')
    verifier(api('etat')[0] == 401, 'l\'état demande une connexion')
    verifier(api('motdepasse', {'mdp': '123'})[0] == 400, 'un mot de passe trop court est refusé')
    verifier(api('motdepasse', {'mdp': 'trefle-42'})[0] == 200 and api('statut')[1]['connecte'], 'choisir le mot de passe connecte')
    verifier('trefle-42' not in open(os.path.join(d, 'admin.json')).read(), 'le mot de passe est gardé haché')
    autre = urllib.request.build_opener()
    verifier(api('motdepasse', {'mdp': 'pirate-99'}, o=autre)[0] == 403, 'un autre navigateur ne peut pas changer le mot de passe')
    verifier(api('connexion', {'mdp': 'faux-faux'}, o=autre)[0] == 403, 'un mauvais mot de passe est refusé')
    r = urllib.request.Request(base + '/maj/jeton', data=b'jeton=vole', method='POST')
    try:
        autre.open(r, timeout=10)
    except urllib.error.HTTPError:
        pass
    verifier(json.load(open(os.path.join(d, 'maj.json'))).get('jeton', 'jeton-essai') != 'vole', '/maj/jeton demande la connexion une fois le mot de passe choisi')
    urllib.request.urlopen(base + '/manifest.json?connu=&console=switch&version=11').read()
    code, e = api('etat')
    verifier(code == 200 and e['installee'] == 18 and e['build'] == 18, 'l\'état dit la Release installée')
    verifier(e['etats'].get('change') == 1, 'l\'état compte le fichier changé sur le NAS (a.json)')
    verifier(any(c['console'] == 'switch' and c['version'] == '11' for c in e['consoles']), 'la console qui a demandé le contenu est listée')
    verifier(api('envoyer?chemin=animones3d/x.glb', b'glTF-essai', brut=True)[0] == 200 and lire('animones3d/x.glb') == 'glTF-essai', 'envoyer un .glb')
    verifier(api('envoyer?chemin=a.json', b'{pas du json', brut=True)[0] == 400, 'un JSON invalide est refusé')
    verifier(api('envoyer?chemin=../serveur3d.py', b'x', brut=True)[0] == 400, 'on ne peut pas écrire hors du contenu')
    f = {x['chemin']: x['etat'] for x in api('fichiers')[1]['fichiers']}
    verifier(f.get('animones3d/x.glb') == 'ajoute' and f.get('a.json') == 'change' and f.get('cartes/b.json') == 'release', 'la liste du contenu donne l\'état de chaque fichier')
    verifier(api('restaurer', {'chemin': 'a.json'})[0] == 200 and lire('a.json') == '{"a": 6}', 'remettre un fichier comme dans la Release')
    verifier(api('supprimer', {'chemin': 'animones3d/x.glb'})[0] == 200 and not os.path.exists(os.path.join(d, 'contenu', 'animones3d', 'x.glb')), 'supprimer un fichier ajouté')
    verifier(len(api('etat')[1]['journal']) >= 3, 'le journal raconte ce qui s\'est passé')


def main():
    gh = ThreadingHTTPServer(('127.0.0.1', 0), FauxGitHub)
    threading.Thread(target=gh.serve_forever, daemon=True).start()
    d = tempfile.mkdtemp(prefix='animone3d-maj-')
    shutil.copy(os.path.join(RACINE, 'serveur', 'serveur3d.py'), d)
    shutil.copy(os.path.join(RACINE, 'serveur', 'admin.html'), d)
    shutil.copytree(os.path.join(RACINE, 'serveur', 'atelier3d'), os.path.join(d, 'atelier3d'))
    os.makedirs(os.path.join(d, 'contenu')); open(os.path.join(d, 'contenu', 'a.json'), 'w').write('{"vieux": 1}')
    port = port_libre(); base = 'http://127.0.0.1:%d' % port
    env = dict(os.environ, ANIMONE3D_MAJ_API='http://127.0.0.1:%d' % gh.server_address[1], ANIMONE3D_MAJ_AUTO='0',
               ANIMONE3D_PAS_DE_RELANCE='1', ANIMONE3D_JETON='jeton-essai')
    srv = subprocess.Popen([sys.executable, 'serveur3d.py', 'contenu', str(port)], cwd=d, env=env)
    try:
        for _ in range(50):
            try:
                urllib.request.urlopen(base + '/api/etat', timeout=1); break
            except OSError:
                time.sleep(0.1)
        lire = lambda n: open(os.path.join(d, 'contenu', n)).read()
        # 1. la première Release
        paquet(5, {'a.json': '{"a": 5}', 'cartes/b.json': '{"b": 5}'})
        b = installer(base)
        verifier(b.get('nouveau') and b.get('installee') == 5, 'la Release v0.1.5 s\'installe')
        verifier(lire('a.json') == '{"a": 5}' and lire('cartes/b.json') == '{"b": 5}', 'le contenu est remplacé par celui de la Release')
        m = json.loads(urllib.request.urlopen(base + '/manifest.json').read())
        verifier('version.json' in m['fichiers'] and 'cartes/b.json' in m['fichiers'], 'le serveur distribue le nouveau contenu (et version.json)')
        page = urllib.request.urlopen(base + '/maj').read().decode()
        verifier('v0.1.5' in page and 'jeton-essai' not in page, 'la page /maj (sans montrer le jeton)')
        # 2. un fichier changé sur le NAS est gardé
        open(os.path.join(d, 'contenu', 'a.json'), 'w').write('{"blender": 1}')
        paquet(6, {'a.json': '{"a": 6}', 'cartes/b.json': '{"b": 6}', 'c.json': '{"c": 6}'})
        b = installer(base)
        verifier(b.get('installee') == 6 and b.get('gardes') == ['contenu/a.json'], 'un fichier changé à la main sur le NAS est gardé')
        verifier(lire('a.json') == '{"blender": 1}' and lire('cartes/b.json') == '{"b": 6}' and lire('c.json') == '{"c": 6}', 'les autres fichiers sont mis à jour')
        # 3. un fichier retiré de la Release
        paquet(7, {'a.json': '{"a": 6}', 'cartes/b.json': '{"b": 6}'})
        b = installer(base)
        verifier(b.get('retires') == 1 and not os.path.exists(os.path.join(d, 'contenu', 'c.json')), 'un fichier retiré de la Release s\'en va')
        verifier(json.loads(lire('version.json'))['build'] == 7, 'version.json dit la Release installée')
        # 3b. apparence3d.json changé sur le NAS : gardé, mais reçoit les nouvelles pièces et couleurs de la Release
        ap = lambda pieces, coul: json.dumps({'couleurs': coul, 'depart': {}, 'pieces': pieces})
        paquet(8, {'a.json': '{"a": 6}', 'cartes/b.json': '{"b": 6}', 'apparence3d.json': ap([{'id': 'courts', 'partie': 'cheveux', 'nom': 'Courts'}], {'peau': ['#ffffff']})})
        installer(base)
        open(os.path.join(d, 'contenu', 'apparence3d.json'), 'w').write(ap([{'id': 'courts', 'partie': 'cheveux', 'nom': 'Courts de steve'}], {'peau': ['#000000']}))
        paquet(9, {'a.json': '{"a": 6}', 'cartes/b.json': '{"b": 6}', 'apparence3d.json': ap([{'id': 'corps', 'partie': 'corps', 'nom': 'Corps'},
                   {'id': 'courts', 'partie': 'cheveux', 'nom': 'Courts'}, {'id': 'nez-rond', 'partie': 'nez', 'nom': 'Rond'}], {'peau': ['#ffffff'], 'nez': ['#e8a07a']})})
        b = installer(base); a = json.loads(lire('apparence3d.json'))
        verifier('contenu/apparence3d.json' in b.get('gardes', []) and [x['id'] for x in a['pieces']] == ['corps', 'courts', 'nez-rond'],
                 'apparence3d.json gardé reçoit les nouvelles pièces de la Release')
        verifier(a['pieces'][1]['nom'] == 'Courts de steve' and a['couleurs'] == {'peau': ['#000000'], 'nez': ['#e8a07a']}, '... sans perdre ce qui a été changé sur le NAS')
        # 3c. une pièce redessinée par la Release : celle que personne n'a changée sur le NAS prend le nouveau dessin et garde son prix
        rond = lambda y, r=.1: [{'forme': 'sphere', 'pos': [0, y, 0], 'taille': [r, r, r], 'couleur': 'teinte'}]
        sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'serveur'))
        from serveur3d import piece_empreinte
        a['pieces'] += [{'id': 'toque', 'partie': 'chapeau', 'nom': 'Toque', 'prix': 77, 'formes': rond(1)}, {'id': 'beret', 'partie': 'chapeau', 'nom': 'Béret', 'formes': rond(1.3)}]
        open(os.path.join(d, 'contenu', 'apparence3d.json'), 'w').write(json.dumps(a))
        neuf = json.loads(ap([{'id': 'toque', 'partie': 'chapeau', 'nom': 'Toque', 'couvre': 1.1, 'formes': rond(2)}, {'id': 'beret', 'partie': 'chapeau', 'nom': 'Béret', 'formes': rond(2)}], {}))
        neuf['avant'] = {k: [piece_empreinte(rond(1))] for k in ('toque', 'beret')}
        paquet(10, {'a.json': '{"a": 6}', 'cartes/b.json': '{"b": 6}', 'apparence3d.json': json.dumps(neuf)})
        installer(base); q = {x['id']: x for x in json.loads(lire('apparence3d.json'))['pieces']}
        verifier(q['toque']['formes'] == rond(2) and q['toque']['prix'] == 77 and q['toque'].get('couvre') == 1.1, 'une pièce redessinée par la Release arrive, avec le prix choisi sur le NAS')
        verifier(q['beret']['formes'] == rond(1.3), '... mais une pièce changée par steve garde son dessin')
        paquet(11, {'a.json': '{"a": 6}', 'cartes/b.json': '{"b": 6}'})
        installer(base)
        # 3d. le domaine du joueur (tools/domaine3d.py) : une carte dont le plan est refait passe, même changée sur le NAS ; ses voisines ne changent que la case d'arrivée
        carte = lambda **k: json.dumps(dict({'nom': 'x', 'passages': []}, **k)); porte = lambda vx: [{'x': 3, 'y': 15, 'carte': 'village-joueurs', 'vx': vx, 'vy': 1}]
        autres = {'a.json': '{"a": 6}', 'cartes/b.json': '{"b": 6}'}
        paquet(12, dict(autres, **{'cartes/village-joueurs.json': carte(largeur=88), 'cartes/village-sakura.json': carte(passages=porte(44))})); installer(base)
        publie = lambda n: json.load(open(os.path.join(d, 'donnees', 'contenu-publie', *n.split('/')), encoding='utf-8'))
        for n, j in (('village-joueurs', carte(nom='celui de steve', largeur=88)), ('village-sakura', carte(nom='Sakura de steve', passages=porte(44)))):
            open(os.path.join(d, 'contenu', 'cartes', n + '.json'), 'w', encoding='utf-8').write(j)
        paquet(13, dict(autres, **{'cartes/village-joueurs.json': carte(largeur=48, plan=2), 'cartes/village-sakura.json': carte(passages=porte(24))})); installer(base)
        v, s = json.loads(lire('cartes/village-joueurs.json')), json.loads(lire('cartes/village-sakura.json'))
        verifier(v.get('plan') == 2 and v['largeur'] == 48 and s['nom'] == 'Sakura de steve' and s['passages'][0]['vx'] == 24, "un plan refait remplace la carte gardée, et les passages qui y mènent arrivent au bon endroit")
        verifier(publie('cartes/village-joueurs.json').get('plan') == 2 and publie('cartes/village-sakura.json') == dict(nom='x', passages=porte(24)), '... chez les joueurs aussi, sans publier le reste du brouillon')
        open(os.path.join(d, 'contenu', 'cartes', 'village-joueurs.json'), 'w', encoding='utf-8').write(carte(nom='retouchée', largeur=48, plan=2))
        paquet(14, dict(autres, **{'cartes/village-joueurs.json': carte(largeur=48, plan=2, meteo='pluie'), 'cartes/village-sakura.json': carte(passages=porte(24))})); installer(base)
        verifier(json.loads(lire('cartes/village-joueurs.json'))['nom'] == 'retouchée', '... une seule fois : ensuite, les retouches de steve sont gardées')
        # 3e. le grand Bourg-Trèfle (tools/bourg3d.py) : la carte changée sur le NAS prend le nouveau plan sans perdre ce que steve y a mis, et ce qui montre une de ses cases suit
        lu = lambda *n: json.load(open(os.path.join(RACINE, *n), encoding='utf-8'))
        neuf = lu('contenu', 'cartes', 'bourg-trefle.json'); vieux = lu('serveur', 'atelier3d', 'plans_avant.json')['bourg-trefle'][0]
        jeux = lambda x, y, prix: json.dumps({'carte': 'bourg-trefle', 'x': x, 'y': y, 'prix': prix})
        boutique = lambda vx, vy, **k: carte(passages=[{'x': 5, 'y': 8, 'carte': 'bourg-trefle', 'vx': vx, 'vy': vy}] + k.get('plus', []), nom=k.get('nom', 'x'))
        paquet(15, dict(autres, **{'cartes/bourg-trefle.json': json.dumps(vieux), 'jeux3d.json': jeux(7, 19, 1), 'cartes/boutique.json': boutique(4, 14)})); installer(base)
        mien = json.loads(json.dumps(vieux)); mien['nom'] = 'Le Bourg de steve'; mien['habitants'].append({'id': 950, 'nom': 'Bob', 'x': 7, 'y': 18, 'texte': ['Salut !']})
        next(h for h in mien['habitants'] if h.get('nom') == 'Lili')['texte'] = ['Coucou steve !']
        for n, j in (('cartes/bourg-trefle.json', json.dumps(mien)), ('jeux3d.json', jeux(7, 19, 99)), ('cartes/boutique.json', boutique(4, 14, nom='Chez steve', plus=[{'x': 1, 'y': 8, 'carte': 'bourg-trefle', 'vx': 7, 'vy': 18}]))):
            open(os.path.join(d, 'contenu', *n.split('/')), 'w', encoding='utf-8').write(j)
        paquet(16, dict(autres, **{'cartes/bourg-trefle.json': json.dumps(neuf), 'jeux3d.json': jeux(9, 30, 1), 'cartes/boutique.json': boutique(10, 17)})); installer(base)
        v, j, b = (json.loads(lire(n)) for n in ('cartes/bourg-trefle.json', 'jeux3d.json', 'cartes/boutique.json')); h = {x.get('nom'): x for x in v['habitants']}
        verifier(v['plan'] == 2 and (v['largeur'], v['hauteur']) == (50, 38) and v['maisons'] == neuf['maisons'] and v['passages'] == neuf['passages'], 'le grand Bourg-Trèfle arrive, même quand steve avait changé la carte')
        verifier(v['nom'] == 'Le Bourg de steve' and (h['Bob']['x'], h['Bob']['y']) == (8, 29) and h['Lili']['texte'] == ['Coucou steve !'], "... avec le nom, l'habitant et la réplique de steve, à leur nouvelle place (Bob à côté du passage de l'arche)")
        verifier(j == {'carte': 'bourg-trefle', 'x': 9, 'y': 30, 'prix': 99}, '... un réglage gardé montre la nouvelle case, son prix ne change pas')
        verifier(b['nom'] == 'Chez steve' and [(p['vx'], p['vy']) for p in b['passages']] == [(10, 17), (9, 29)], '... les portes gardées arrivent au bon endroit, celle que steve a ajoutée aussi')
        avant = lire('cartes/bourg-trefle.json'), lire('jeux3d.json')
        paquet(17, dict(autres, **{'cartes/bourg-trefle.json': json.dumps(neuf), 'jeux3d.json': jeux(9, 30, 2), 'cartes/boutique.json': boutique(10, 17)})); installer(base)
        verifier(avant == (lire('cartes/bourg-trefle.json'), lire('jeux3d.json')), '... une seule fois')
        paquet(18, autres); installer(base)
        # 4. déjà à jour
        b = installer(base)
        verifier(b.get('nouveau') is False, 'une Release déjà installée ne change rien')
        admin(base, d, lire)
    finally:
        srv.terminate(); srv.wait(); gh.shutdown(); shutil.rmtree(d, ignore_errors=True)
    print('%d erreur(s)' % ERREURS)
    sys.exit(1 if ERREURS else 0)


if __name__ == '__main__':
    main()
