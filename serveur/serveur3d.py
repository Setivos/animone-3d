#!/usr/bin/env python3
"""Le serveur du contenu d'Animone 3D, sur le NAS (à côté de celui d'Animone 2D, qui reste tel quel).

    python3 serveur/serveur3d.py [dossier du contenu] [port]      # par défaut : contenu 8886

Il distribue le dossier du contenu au jeu :
  GET /manifest.json   la liste des fichiers avec leur empreinte (sha1) ; ?connu=<tout> -> {"inchange": 1} si rien n'a bougé
  GET /api/etat        {"jeu": "animone3d", "fichiers": n, "tout": ...}
  GET /<chemin>        un fichier du contenu
  GET /maj             la page des mises à jour ; POST /maj/jeton (le jeton GitHub), POST /maj/verifier, POST /maj/installer
Le jeu ne télécharge que ce qui a changé et garde une copie pour jouer sans le NAS.

Les mises à jour : chaque Release du dépôt animone-3d contient animone3d-nas.zip (ce serveur et le contenu). Le dépôt est privé :
avec un jeton GitHub (réglé sur la page /maj, gardé dans maj.json à côté de ce fichier), le serveur regarde toutes les 6 heures
s'il y a une Release plus récente et l'installe tout seul. Un fichier changé à la main sur le NAS depuis la dernière
installation (un .glb refait dans Blender…) est gardé tel quel. Si serveur3d.py change, le serveur se relance (os.execv).
Rien que la bibliothèque standard de Python : il tourne dans le conteneur python:3-alpine (serveur/docker-compose.yml).
"""
import hashlib, html, io, json, os, re, shutil, sys, threading, time, urllib.error, urllib.request, zipfile
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs, unquote

RACINE = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.environ.get('ANIMONE3D_CONTENU', 'contenu'))
PORT = int(sys.argv[2] if len(sys.argv) > 2 else os.environ.get('ANIMONE3D_PORT', '8886'))
EXT_OK = {'.json', '.glb', '.png', '.ttf', '.txt', '.ogg', '.wav'}
TYPES = {'.json': 'application/json', '.glb': 'model/gltf-binary', '.png': 'image/png', '.ttf': 'font/ttf',
         '.txt': 'text/plain; charset=utf-8', '.ogg': 'audio/ogg', '.wav': 'audio/wav'}
_verrou = threading.Lock()
_emp = {}          # chemin -> (taille, date, sha1) : on ne relit que ce qui a changé


def servi(rel):
    parts = rel.split('/')
    return rel and '..' not in parts and not any(p.startswith(('.', '@', '#')) for p in parts) \
        and os.path.splitext(rel)[1].lower() in EXT_OK and rel != 'manifest.json'


def fichiers():
    """{chemin relatif: sha1}"""
    vus = {}
    with _verrou:
        for d, sous, noms in os.walk(RACINE):
            sous[:] = [s for s in sous if not s.startswith(('.', '@', '#'))]      # @eaDir, #recycle, .git...
            for n in noms:
                p = os.path.join(d, n)
                rel = os.path.relpath(p, RACINE).replace(os.sep, '/')
                if not servi(rel):
                    continue
                try:
                    st = os.stat(p)
                    c = _emp.get(rel)
                    if not c or c[0] != st.st_size or c[1] != st.st_mtime_ns:
                        with open(p, 'rb') as f:
                            c = (st.st_size, st.st_mtime_ns, hashlib.sha1(f.read()).hexdigest())
                        _emp[rel] = c
                    vus[rel] = c[2]
                except OSError:
                    pass
    return dict(sorted(vus.items()))


# ---------------------------------------------------------------- les mises à jour depuis les Releases GitHub
APP_DIR = os.path.dirname(os.path.abspath(__file__))
MAJ_API = os.environ.get('ANIMONE3D_MAJ_API', 'https://api.github.com')      # (les essais mettent un faux GitHub)
MAJ_DEPOT = 'Setivos/animone-3d'
MAJ_FICHIER = os.path.join(APP_DIR, 'maj.json')
_maj = {'etat': '', 'erreur': '', 'verifie': 0, 'derniere': None}
_maj_seul = threading.Lock()


class MajErreur(Exception):
    pass


def maj_reglages():
    try:
        with open(MAJ_FICHIER, encoding='utf-8') as f:
            r = json.load(f)
    except (OSError, ValueError):
        r = {}
    r.setdefault('jeton', os.environ.get('ANIMONE3D_JETON', '')); r.setdefault('auto', True); r.setdefault('heures', 6)
    r.setdefault('installee', 0); r.setdefault('fichiers', {})
    return r


def maj_ecrire(r):
    with open(MAJ_FICHIER + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(r, f, ensure_ascii=False, indent=1)
    os.replace(MAJ_FICHIER + '.tmp', MAJ_FICHIER)


class _SansRedirection(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *a, **k):      # le fichier est ailleurs (stockage de GitHub) : on y va sans le jeton
        return None


def _gh(chemin, binaire=False):
    r = maj_reglages()
    ent = {'User-Agent': 'Animone3D-NAS', 'X-GitHub-Api-Version': '2022-11-28',
           'Accept': 'application/octet-stream' if binaire else 'application/vnd.github+json'}
    if r['jeton']:
        ent['Authorization'] = 'Bearer ' + r['jeton']
    try:
        with urllib.request.build_opener(_SansRedirection).open(urllib.request.Request(MAJ_API.rstrip('/') + chemin, headers=ent), timeout=60) as f:
            return f.read()
    except urllib.error.HTTPError as e:
        if e.code in (301, 302, 303, 307, 308) and e.headers.get('Location'):
            with urllib.request.urlopen(urllib.request.Request(e.headers['Location'], headers={'User-Agent': 'Animone3D-NAS'}), timeout=300) as f:
                return f.read()
        if e.code in (401, 403):
            raise MajErreur('GitHub refuse le jeton (%d) : il a peut-être expiré.' % e.code)
        if e.code == 404:
            raise MajErreur("GitHub ne trouve pas les Releases d'animone-3d : il faut un jeton qui peut lire ce dépôt privé.")
        raise MajErreur('GitHub répond %d.' % e.code)
    except OSError as e:
        raise MajErreur('Impossible de joindre GitHub : %s' % getattr(e, 'reason', e))


def _numero(tag):
    m = re.search(r'(\d+)$', str(tag or ''))
    return int(m.group(1)) if m else 0


def maj_verifier():
    """La dernière Release : son numéro et son animone3d-nas.zip."""
    rel = json.loads(_gh('/repos/%s/releases/latest' % MAJ_DEPOT).decode('utf-8'))
    a = [x for x in rel.get('assets', []) if x.get('name') == 'animone3d-nas.zip']
    _maj['derniere'] = {'tag': rel.get('tag_name', ''), 'n': _numero(rel.get('tag_name')), 'date': rel.get('published_at', ''),
                        'asset': a[0]['id'] if a else 0, 'taille': a[0].get('size', 0) if a else 0}
    _maj['verifie'] = int(time.time())
    return _maj['derniere']


def _sha(chemin):
    with open(chemin, 'rb') as f:
        return hashlib.sha1(f.read()).hexdigest()


def maj_installer(force=False):
    """Installe la dernière Release si elle est plus récente. Renvoie un petit bilan (dict)."""
    with _maj_seul:
        _maj['etat'] = 'Lecture de la dernière Release'; _maj['erreur'] = ''
        d = maj_verifier(); r = maj_reglages()
        if not d['asset']:
            raise MajErreur("La dernière Release (%s) n'a pas d'animone3d-nas.zip." % d['tag'])
        if d['n'] <= r['installee'] and not force:
            _maj['etat'] = ''
            return {'installee': r['installee'], 'nouveau': False}
        _maj['etat'] = 'Téléchargement de %s' % d['tag']
        data = _gh('/repos/%s/releases/assets/%d' % (MAJ_DEPOT, d['asset']), binaire=True)
        if d['taille'] and len(data) != d['taille']:
            raise MajErreur('Le téléchargement est incomplet.')
        z = zipfile.ZipFile(io.BytesIO(data))
        _maj['etat'] = 'Installation de %s' % d['tag']
        avant, apres = r.get('fichiers', {}), {}
        gardes, ecrits, retires = [], 0, 0
        serveur_change = False
        for info in z.infolist():
            nom = info.filename
            if info.is_dir() or not nom.startswith('animone3d/'):
                continue
            rel = nom[len('animone3d/'):]
            parts = rel.split('/')
            if not rel or '..' in parts or rel.startswith('/') or rel == 'maj.json':
                continue
            contenu = z.read(info)
            neuf = hashlib.sha1(contenu).hexdigest()
            dest = os.path.join(APP_DIR, *parts)
            apres[rel] = neuf
            if os.path.exists(dest):
                ici = _sha(dest)
                if ici == neuf:
                    continue
                if rel in avant and ici != avant[rel] and rel.startswith('contenu/'):   # changé à la main sur le NAS : on le garde
                    gardes.append(rel); apres[rel] = avant[rel]
                    continue
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            with open(dest + '.tmp', 'wb') as f:
                f.write(contenu)
            os.replace(dest + '.tmp', dest)
            ecrits += 1
            if rel == 'serveur3d.py':
                serveur_change = True
        for rel, emp in avant.items():           # retirés de la Release (et pas changés sur le NAS) : on les enlève
            dest = os.path.join(APP_DIR, *rel.split('/'))
            if rel not in apres and rel.startswith('contenu/') and os.path.exists(dest) and _sha(dest) == emp:
                os.remove(dest); retires += 1
        r['installee'] = d['n']; r['fichiers'] = apres; r['date'] = int(time.time()); r['gardes'] = gardes
        maj_ecrire(r)
        _maj['etat'] = ''
        print('Mise à jour : %s installée (%d fichiers écrits, %d retirés, %d gardés)' % (d['tag'], ecrits, retires, len(gardes)), flush=True)
        bilan = {'installee': d['n'], 'nouveau': True, 'ecrits': ecrits, 'retires': retires, 'gardes': gardes, 'relance': serveur_change}
        if serveur_change and not os.environ.get('ANIMONE3D_PAS_DE_RELANCE'):
            threading.Timer(1.0, lambda: os.execv(sys.executable, [sys.executable] + sys.argv)).start()
        return bilan


def maj_auto():
    """Toutes les quelques heures : installer la nouvelle Release s'il y en a une (avec un jeton)."""
    time.sleep(20)
    while True:
        r = maj_reglages()
        if r['jeton'] and r['auto']:
            try:
                maj_installer()
            except Exception as e:
                _maj['erreur'] = str(e); _maj['etat'] = ''
                print('Mise à jour automatique : %s' % e, flush=True)
        time.sleep(max(1, float(r.get('heures', 6))) * 3600)


def page_maj():
    r = maj_reglages(); d = _maj['derniere']
    l = ['<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Animone 3D : mises à jour</title>',
         '<style>body{font-family:sans-serif;max-width:640px;margin:2em auto;padding:0 1em;background:#fffaf0;color:#2b2236}'
         'button{padding:.5em 1em;margin:.2em 0}input{width:100%;padding:.4em}.e{color:#c8553d}</style>',
         '<h1>Animone 3D : mises à jour</h1>',
         '<p>Release installée sur le NAS : <b>%s</b>.</p>' % ('v0.1.%d' % r['installee'] if r['installee'] else 'aucune (copie à la main)')]
    if d:
        l.append('<p>Dernière Release sur GitHub : <b>%s</b> (%s).</p>' % (html.escape(d['tag']), html.escape(d['date'][:10])))
    if _maj['etat']:
        l.append('<p>En cours : %s…</p>' % html.escape(_maj['etat']))
    if _maj['erreur']:
        l.append('<p class="e">%s</p>' % html.escape(_maj['erreur']))
    if r.get('gardes'):
        l.append('<p>Gardés tels quels (changés sur le NAS) : %s</p>' % html.escape(', '.join(r['gardes'][:30])))
    l.append('<p>Jeton GitHub : %s. Il faut un jeton qui peut lire le dépôt privé <code>Setivos/animone-3d</code> '
             '(GitHub → Settings → Developer settings → Fine-grained tokens, « Contents : Read-only »).</p>' % ('réglé' if r['jeton'] else '<b>pas encore réglé</b>'))
    l.append('<form method="post" action="/maj/jeton"><input name="jeton" type="password" placeholder="github_pat_…" autocomplete="off">'
             '<button>Enregistrer le jeton</button></form>')
    l.append('<form method="post" action="/maj/installer"><button>Installer la dernière Release maintenant</button></form>')
    l.append('<p>Avec un jeton, le serveur vérifie tout seul toutes les %s heures.</p><p><a href="/">Retour</a></p>' % r['heures'])
    return '\n'.join(l)


class Requete(BaseHTTPRequestHandler):
    server_version = 'Animone3D'

    def log_message(self, fmt, *args):
        if os.environ.get('ANIMONE3D_JOURNAL'):
            super().log_message(fmt, *args)

    def _envoie(self, data, ctype, code=200):
        self.send_response(code)
        self.send_header('Content-Type', ctype)
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-cache')
        self.end_headers()
        self.wfile.write(data)

    def _json(self, o, code=200):
        self._envoie(json.dumps(o, ensure_ascii=False).encode('utf-8'), 'application/json; charset=utf-8', code)

    def do_GET(self):
        u = urlparse(self.path)
        chemin = unquote(u.path)
        if chemin == '/manifest.json':
            fs = fichiers()
            tout = hashlib.sha1(json.dumps(fs, sort_keys=True).encode()).hexdigest()[:16]
            if parse_qs(u.query).get('connu', [''])[0] == tout:
                return self._json({'inchange': 1, 'tout': tout})
            return self._json({'fichiers': fs, 'tout': tout})
        if chemin == '/api/etat':
            fs = fichiers()
            return self._json({'jeu': 'animone3d', 'fichiers': len(fs),
                               'tout': hashlib.sha1(json.dumps(fs, sort_keys=True).encode()).hexdigest()[:16]})
        if chemin in ('/', '/index.html'):
            n = len(fichiers()); r = maj_reglages()
            v = 'v0.1.%d' % r['installee'] if r['installee'] else 'copie à la main'
            return self._envoie(('<!doctype html><meta charset="utf-8"><title>Animone 3D</title>'
                                 f'<h1>Serveur d\'Animone 3D</h1><p>{n} fichiers de contenu dans {RACINE}.</p>'
                                 f'<p>Release installée : {v}. <a href="/maj">Mises à jour</a></p>').encode(),
                                'text/html; charset=utf-8')
        if chemin == '/maj':
            return self._envoie(page_maj().encode(), 'text/html; charset=utf-8')
        if chemin == '/api/maj':
            r = maj_reglages()
            return self._json({'installee': r['installee'], 'jeton': bool(r['jeton']), 'derniere': _maj['derniere'],
                               'etat': _maj['etat'], 'erreur': _maj['erreur'], 'gardes': r.get('gardes', [])})
        rel = chemin.lstrip('/')
        if not servi(rel):
            return self._envoie(b'introuvable', 'text/plain', 404)
        p = os.path.join(RACINE, *rel.split('/'))
        try:
            with open(p, 'rb') as f:
                data = f.read()
        except OSError:
            return self._envoie(b'introuvable', 'text/plain', 404)
        return self._envoie(data, TYPES.get(os.path.splitext(rel)[1].lower(), 'application/octet-stream'))

    def do_POST(self):
        chemin = urlparse(self.path).path
        n = int(self.headers.get('Content-Length') or 0)
        corps = self.rfile.read(min(n, 65536)).decode('utf-8', 'replace') if n else ''
        try:
            if chemin == '/maj/jeton':
                j = parse_qs(corps).get('jeton', [''])[0].strip()
                r = maj_reglages(); r['jeton'] = j; maj_ecrire(r); _maj['erreur'] = ''
            elif chemin == '/maj/verifier':
                maj_verifier()
            elif chemin == '/maj/installer':
                bilan = maj_installer()
                if 'json' in (self.headers.get('Accept') or ''):
                    return self._json(bilan)
            else:
                return self._envoie(b'introuvable', 'text/plain', 404)
        except MajErreur as e:
            _maj['erreur'] = str(e); _maj['etat'] = ''
            if 'json' in (self.headers.get('Accept') or ''):
                return self._json({'erreur': str(e)}, 502)
        self.send_response(303); self.send_header('Location', '/maj'); self.send_header('Content-Length', '0'); self.end_headers()


if __name__ == '__main__':
    print(f'Animone 3D : contenu {RACINE}, port {PORT} ({len(fichiers())} fichiers)', flush=True)
    if os.environ.get('ANIMONE3D_MAJ_AUTO', '1') != '0':
        threading.Thread(target=maj_auto, daemon=True).start()
    ThreadingHTTPServer(('', PORT), Requete).serve_forever()
