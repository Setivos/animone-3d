#!/usr/bin/env python3
"""Le serveur du contenu d'Animone 3D, sur le NAS (à côté de celui d'Animone 2D, qui reste tel quel).

    python3 serveur/serveur3d.py [dossier du contenu] [port]      # par défaut : contenu 8096

Il distribue le dossier du contenu au jeu :
  GET /manifest.json   la liste des fichiers avec leur empreinte (sha1) ; ?connu=<tout> -> {"inchange": 1} si rien n'a bougé
  GET /api/etat        {"jeu": "animone3d", "fichiers": n, "tout": ...}
  GET /<chemin>        un fichier du contenu
Le jeu ne télécharge que ce qui a changé et garde une copie pour jouer sans le NAS.
Rien que la bibliothèque standard de Python : il tourne dans le conteneur python:3-alpine (serveur/docker-compose.yml).
"""
import hashlib, json, os, sys, threading
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs, unquote

RACINE = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.environ.get('ANIMONE3D_CONTENU', 'contenu'))
PORT = int(sys.argv[2] if len(sys.argv) > 2 else os.environ.get('ANIMONE3D_PORT', '8096'))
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
            n = len(fichiers())
            return self._envoie(('<!doctype html><meta charset="utf-8"><title>Animone 3D</title>'
                                 f'<h1>Serveur d\'Animone 3D</h1><p>{n} fichiers de contenu dans {RACINE}.</p>').encode(),
                                'text/html; charset=utf-8')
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


if __name__ == '__main__':
    print(f'Animone 3D : contenu {RACINE}, port {PORT} ({len(fichiers())} fichiers)', flush=True)
    ThreadingHTTPServer(('', PORT), Requete).serve_forever()
