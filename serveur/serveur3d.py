#!/usr/bin/env python3
"""Le serveur du contenu d'Animone 3D, sur le NAS (à côté de celui d'Animone 2D, qui reste tel quel).

    python3 serveur/serveur3d.py [dossier du contenu] [port]      # par défaut : contenu 8886

Il distribue le dossier du contenu au jeu :
  GET /manifest.json   la liste des fichiers avec leur empreinte (sha1) ; ?connu=<tout> -> {"inchange": 1} si rien n'a bougé
  GET /api/etat        {"jeu": "animone3d", "fichiers": n, "tout": ...}
  GET /<chemin>        un fichier du contenu
  GET /maj             la page des mises à jour ; POST /maj/jeton (le jeton GitHub), POST /maj/verifier, POST /maj/installer
  GET /admin           la page d'admin (admin.html, mot de passe choisi à la première visite) ; son API : /api/admin/*
  POST /api/jeu/*     les parties en ligne (parties, creer, ouvrir, reprendre, sauver, presence, quitter) : donnees/parties/ ;
                       entre joueurs : defi, defi_repondre, combat, troc ; le monde vivant : courrier_lu, vivant_*, chantier_*,
                       marche_*, tresor_code, legendaire_* (et la page /tresor/<code> des QR codes)
Le jeu ne télécharge que ce qui a changé et garde une copie pour jouer sans le NAS.

Les mises à jour : chaque Release du dépôt animone-3d contient animone3d-nas.zip (ce serveur et le contenu). Le dépôt est privé :
avec un jeton GitHub (réglé sur la page /maj, gardé dans maj.json à côté de ce fichier), le serveur regarde toutes les 6 heures
s'il y a une Release plus récente et l'installe tout seul. Un fichier changé à la main sur le NAS depuis la dernière
installation (un .glb refait dans Blender…) est gardé tel quel. Si serveur3d.py change, le serveur se relance (os.execv).
Rien que la bibliothèque standard de Python : il tourne dans le conteneur python:3-alpine (serveur/docker-compose.yml).
"""
import base64, collections, datetime, hashlib, hmac, html, io, json, os, re, secrets, shutil, sys, threading, time, urllib.error, urllib.request, zipfile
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


def fichiers(racine=None):
    """{chemin relatif: sha1} du contenu (RACINE : le brouillon de l'admin ; PUBLIE : ce que voient les joueurs)."""
    racine = racine or RACINE
    vus = {}
    with _verrou:
        for d, sous, noms in os.walk(racine):
            sous[:] = [s for s in sous if not s.startswith(('.', '@', '#'))]      # @eaDir, #recycle, .git...
            for n in noms:
                p = os.path.join(d, n)
                rel = os.path.relpath(p, racine).replace(os.sep, '/')
                if not servi(rel):
                    continue
                try:
                    st = os.stat(p)
                    c = _emp.get((racine, rel))
                    if not c or c[0] != st.st_size or c[1] != st.st_mtime_ns:
                        with open(p, 'rb') as f:
                            c = (st.st_size, st.st_mtime_ns, hashlib.sha1(f.read()).hexdigest())
                        _emp[(racine, rel)] = c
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
RELEASE_ZIP = os.path.join(APP_DIR, 'release.zip')
_journal = collections.deque(maxlen=300)


def journal(msg):
    _journal.append((int(time.time()), msg))
    print(msg, flush=True)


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
                        'asset': a[0]['id'] if a else 0, 'taille': a[0].get('size', 0) if a else 0,
                        'jeux': {x['name']: {'id': x['id'], 'taille': x.get('size', 0)} for x in rel.get('assets', []) if x.get('name') in JEUX}}
    _maj['verifie'] = int(time.time())
    return _maj['derniere']


# --- le jeu lui-même (source/maj.h) : le .nro et l'APK de la dernière Release, gardés ici pour les consoles et les téléphones
JEUX = {'animone3d.nro': 'nro', 'animone3d.apk': 'apk'}
JEUX_DOSSIER = os.path.join(os.path.abspath(os.environ.get('ANIMONE3D_DONNEES') or os.path.join(APP_DIR, 'donnees')), 'mises-a-jour')   # = DONNEES/mises-a-jour


def jeux_etat():
    try:
        with open(os.path.join(JEUX_DOSSIER, 'jeux.json'), encoding='utf-8') as f:
            j = json.load(f)
        return j if isinstance(j, dict) else {}
    except (OSError, ValueError):
        return {}


def maj_jeux(d):
    """Télécharge le .nro et l'APK de la Release d (s'ils n'y sont pas déjà). Renvoie 1 s'il en manque encore (l'APK arrive après)."""
    etat, manque = jeux_etat(), 0
    for nom, cle in JEUX.items():
        a = (d.get('jeux') or {}).get(nom)
        if not a:
            manque = 1
            continue
        if etat.get(cle) == d['n'] and os.path.exists(os.path.join(JEUX_DOSSIER, nom)):
            continue
        _maj['etat'] = 'Téléchargement de %s (%s)' % (nom, d['tag'])
        data = _gh('/repos/%s/releases/assets/%d' % (MAJ_DEPOT, a['id']), binaire=True)
        if a['taille'] and len(data) != a['taille']:
            raise MajErreur('Le téléchargement de %s est incomplet.' % nom)
        os.makedirs(JEUX_DOSSIER, exist_ok=True)
        with open(os.path.join(JEUX_DOSSIER, nom + '.tmp'), 'wb') as f:
            f.write(data)
        os.replace(os.path.join(JEUX_DOSSIER, nom + '.tmp'), os.path.join(JEUX_DOSSIER, nom))
        etat[cle] = d['n']; etat[cle + '_taille'] = len(data)
        with open(os.path.join(JEUX_DOSSIER, 'jeux.json.tmp'), 'w', encoding='utf-8') as f:
            json.dump(etat, f)
        os.replace(os.path.join(JEUX_DOSSIER, 'jeux.json.tmp'), os.path.join(JEUX_DOSSIER, 'jeux.json'))
        journal('Mise à jour du jeu : %s de %s gardé pour les consoles' % (nom, d['tag']))
    _maj['etat'] = ''
    return manque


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
            return {'installee': r['installee'], 'nouveau': False, 'manque': maj_jeux(d)}
        _maj['etat'] = 'Téléchargement de %s' % d['tag']
        data = _gh('/repos/%s/releases/assets/%d' % (MAJ_DEPOT, d['asset']), binaire=True)
        if d['taille'] and len(data) != d['taille']:
            raise MajErreur('Le téléchargement est incomplet.')
        z = zipfile.ZipFile(io.BytesIO(data))
        _maj['etat'] = 'Installation de %s' % d['tag']
        try:                                     # gardée pour « remettre le fichier de la Release » (page d'admin)
            with open(RELEASE_ZIP + '.tmp', 'wb') as f:
                f.write(data)
            os.replace(RELEASE_ZIP + '.tmp', RELEASE_ZIP)
        except OSError:
            pass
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
            if rel == 'serveur3d.py' or (rel.startswith('atelier3d/') and rel.endswith('.py')):
                serveur_change = True
        for rel, emp in avant.items():           # retirés de la Release (et pas changés sur le NAS) : on les enlève
            dest = os.path.join(APP_DIR, *rel.split('/'))
            if rel not in apres and rel.startswith('contenu/') and os.path.exists(dest) and _sha(dest) == emp:
                os.remove(dest); retires += 1
        r['installee'] = d['n']; r['fichiers'] = apres; r['date'] = int(time.time()); r['gardes'] = gardes
        maj_ecrire(r)
        try:
            cartes_refaites(gardes); fusionner_gardes(gardes)
        except Exception as e:                   # (jamais bloquant)
            journal('Fusion des fichiers gardés : %s' % e)
        try:
            publier_release(apres, avant)         # les joueurs reçoivent ce que la Release apporte (pas le brouillon)
        except Exception as e:
            journal('Publication de la Release : %s' % e)
        _maj['etat'] = ''
        journal('Mise à jour : %s installée (%d fichiers écrits, %d retirés, %d gardés)' % (d['tag'], ecrits, retires, len(gardes)))
        bilan = {'installee': d['n'], 'nouveau': True, 'ecrits': ecrits, 'retires': retires, 'gardes': gardes, 'relance': serveur_change}
        try:
            bilan['manque'] = maj_jeux(d)
        except MajErreur as e:
            journal('Mise à jour du jeu : %s' % e); bilan['manque'] = 1
        if serveur_change and not os.environ.get('ANIMONE3D_PAS_DE_RELANCE'):
            threading.Timer(1.0, lambda: os.execv(sys.executable, [sys.executable] + sys.argv)).start()
        return bilan


# Les fichiers changés sur le NAS sont gardés à chaque Release ; ceux-ci reçoivent quand même ce que la Release ajoute
# (nouvelles pièces, nouveaux meubles, nouveaux décors, nouvelles clés), sans toucher à ce qui a été changé ici.
# (steve, 2026-12-14 : les nouveaux visages, yeux, nez, joues n'apparaissaient pas, son apparence3d.json étant gardé.)
FUSION_LISTES = {'contenu/apparence3d.json': ('pieces', 'id'), 'contenu/meubles3d.json': ('meubles', 'sorte'),
                 'contenu/decors3d.json': ('decors', 'nom'), 'contenu/pnj3d.json': (None, None),
                 'contenu/nature3d.json': (None, None), 'contenu/sols3d.json': (None, None), 'contenu/sons3d.json': (None, None),
                 'contenu/objets.json': ('objets', 'id'), 'contenu/recettes.json': ('recettes', 'id'), 'contenu/craft3d.json': ('outils', 'id'), 'contenu/arcade3d.json': ('jeux', 'id'),
                 'contenu/saisons3d.json': ('saisons', 'id'), 'contenu/evenements3d.json': ('evenements', 'id'),
                 'contenu/icones3d.json': (None, None),
                 'contenu/eclairage.json': (None, None), 'contenu/interieurs3d.json': (None, None),
                 'contenu/duel.json': ('extensions', 'id'), 'contenu/duel3d.json': (None, None),
                 'contenu/transports.json': (None, None),
                 'contenu/maison3d.json': ('agrandissements', 'id'),
                 'contenu/jeux3d.json': (None, None), 'contenu/cartes/liste.json': ('cartes', 'id'),
                 'contenu/cartes/boutique.json': ('habitants', 'nom'),
                 'contenu/ferme3d.json': (None, None), 'contenu/vie3d.json': (None, None), 'contenu/musee3d.json': ('especes', 'id'), 'contenu/monde.json': ('zones', 'carte'),
                 'contenu/quetes3d.json': ('quetes', 'id'), 'contenu/badges.json': ('badges', 'id'), 'contenu/variantes_rares.json': ('variantes', 'id')}
# … et les autres listes de ces fichiers
FUSION_PLUS = {'contenu/quetes3d.json': [('acteurs', 'nom+carte+si'), ('acces', 'vers'), ('chapitres', 'id')], 'contenu/monde.json': [('regions', 'id')], 'contenu/badges.json': [('regions', 'id')]}


def piece_empreinte(formes):
    """L'empreinte du dessin d'une pièce de personnage (arrondie : la même après un passage dans l'admin). La même que dans tools/personnages3d.py."""
    def n(v):
        return ' '.join('%.2f' % (round(float(x), 2) + 0.0) for x in v)
    try:
        t = '\n'.join('|'.join([str(f.get('forme', '')), str(f.get('couleur', '')).lower(), n(f.get('pos') or [0, 0, 0]), n(f.get('taille') or [0, 0, 0]), n(f.get('rot') or [0, 0, 0]),
                                str(bool(f.get('miroir'))), str(bool(f.get('jambe'))), str(f.get('texture') or ''), str(f.get('peinture') or ''),
                                ' '.join(n(e) for e in f.get('profil') or [])]) for f in formes or [])
    except (AttributeError, TypeError, ValueError):
        return ''
    return hashlib.sha1(t.encode('utf-8')).hexdigest()[:12]


def redessiner_pieces(ici, neuf):
    """Les pièces que la Release a redessinées (« avant » : les empreintes de leurs anciens dessins) : celles que personne n'a changées sur le
    NAS prennent le nouveau dessin ; leur nom et « comment les avoir » restent ceux du NAS."""
    avant, neuves, n = neuf.get('avant'), {}, 0
    if not isinstance(avant, dict) or not isinstance(ici.get('pieces'), list):
        return 0
    neuves = {p.get('id'): p for p in neuf.get('pieces', []) if isinstance(p, dict)}
    for p in ici['pieces']:
        q = neuves.get(p.get('id')) if isinstance(p, dict) else None
        if not q or p.get('partie') != q.get('partie') or piece_empreinte(p.get('formes')) not in (avant.get(p['id']) or []):
            continue
        p.pop('formes', None)
        if q.get('couvre'):
            p['couvre'] = q['couvre']
        p['formes'] = q['formes']; n += 1
    return n


def modele_empreinte(formes):
    """L'empreinte du dessin d'un meuble ou d'un décor : tout ce que garde l'admin (la même avant et après un passage par sa page)."""
    try:
        return hashlib.sha1(re.sub(r'\.0\b', '', json.dumps(meuble_formes_propres(formes, vide=True), sort_keys=True)).encode('utf-8')).hexdigest()[:12]
    except (MajErreur, AttributeError, TypeError, ValueError):
        return ''


def redessiner_modeles(ici, neuf, liste, cle):
    """Comme redessiner_pieces pour les meubles et les décors (tools/meubles3d.py, tools/batiments3d.py) : un modèle que personne n'a changé
    sur le NAS prend le nouveau dessin ; son nom, ses variantes et ses réglages restent ceux du NAS."""
    avant, n = neuf.get('avant'), 0
    if not isinstance(avant, dict) or not isinstance(ici.get(liste), list):
        return 0
    neufs = {m.get(cle): m for m in neuf.get(liste, []) if isinstance(m, dict)}
    for m in ici[liste]:
        q = neufs.get(m.get(cle)) if isinstance(m, dict) else None
        if q and liste == 'meubles':                    # les nouveaux styles (cottage, forêt…), même sur un meuble changé ici
            deja = {v.get('id') for v in m.get('variantes') or [] if isinstance(v, dict)}
            plus = [v for v in q.get('variantes') or [] if v.get('id') not in deja]
            if plus:
                m['variantes'] = (m.get('variantes') or []) + plus; n += len(plus)
        if not q or m.get('glb') or not q.get('formes') or modele_empreinte(m.get('formes')) not in (avant.get(m[cle]) or []):
            continue
        m.pop('formes', None)
        for k in ('batiment', 'seulJSON', 'enseigne', 'guirlande'):
            if k in q:
                m[k] = q[k]
        m['formes'] = q['formes']; n += 1
    return n


def fusionner_json(ici, neuf, liste, cle):
    """Ajoute à ici ce que neuf a en plus : les éléments de la liste (par leur clé), les clés manquantes (sur deux niveaux)."""
    ajouts = 0
    if not isinstance(ici, dict) or not isinstance(neuf, dict):
        return 0
    for k, v in neuf.items():
        if k == liste:
            continue
        if k not in ici:
            ici[k] = v; ajouts += 1
        elif isinstance(v, dict) and isinstance(ici[k], dict):
            for k2, v2 in v.items():
                if k2 not in ici[k]:
                    ici[k][k2] = v2; ajouts += 1
    if liste and isinstance(neuf.get(liste), list):
        l = ici.setdefault(liste, [])
        if isinstance(l, list):
            qui = lambda x: tuple(str(x.get(c)) for c in cle.split('+'))          # (« nom+carte » : les deux ensemble)
            deja = {qui(x) for x in l if isinstance(x, dict)}
            for i, x in enumerate(neuf[liste]):
                if isinstance(x, dict) and qui(x) not in deja:
                    l.insert(min(i, len(l)), x); deja.add(qui(x)); ajouts += 1
    return ajouts


# Les cartes dont le plan a été refait (« plan » dans la carte ; le domaine du joueur et sa rue, tools/domaine3d.py) : le jeu ne marche plus avec
# l'ancien plan, donc même changées sur le NAS elles prennent celui de la Release (l'ancienne reste dans l'historique de l'atelier).
# Bourg-Trèfle (tools/bourg3d.py) : la carte dit où est passée chaque case (« deplace ») ; ce que steve y avait ajouté ou changé reste, à sa nouvelle
# place, et tout ce qui montre une de ses cases dans un autre fichier gardé suit (atelier3d/plans.py).
CARTES_REFAITES = ('ferme', 'village-joueurs', 'bourg-trefle', 'bourg-trefle-fete')


def cartes_refaites(gardes=None):
    r = maj_reglages(); faits = r.get('plans') or {}
    if gardes is None:
        gardes = r.get('gardes', [])
    try:
        z = zipfile.ZipFile(RELEASE_ZIP)
    except (OSError, zipfile.BadZipFile):
        return 0
    n = 0
    with z:
        neuf = lambda chemin: json.loads(z.read('animone3d/contenu/' + chemin).decode('utf-8'))
        nouveaux = {}; tables = {}
        for c in CARTES_REFAITES:
            try:
                x = neuf('cartes/%s.json' % c); nouveaux[c] = int(x.get('plan') or 0); tables[c] = x.get('deplace') or []
            except (KeyError, ValueError):
                continue
        change = [c for c, p in nouveaux.items() if p > int(faits.get(c) or 0)]
        if not change:
            return 0
        plans = atelier_module('plans') if any(tables[c] for c in change) else None
        def refaire(chemin, nom, ici, x):
            """Le fichier gardé « ici », avec le nouveau plan ; rien d'autre n'y change."""
            if nom in change:
                if int(ici.get('plan') or 0) >= nouveaux[nom]:
                    return ici
                return plans.refaire_carte(ici, x, nom=nom) if tables[nom] else x
            if not nom and chemin != 'monde.json':          # (monde.json : ses x, y sont ceux de la carte du monde)
                for c in change:
                    if tables[c]:
                        plans.deplacer_lieux(ici, c, tables[c])
            if nom:                                         # les passages qui y mènent : la case d'arrivée du nouveau plan
                ou = {(p.get('x'), p.get('y'), p.get('carte')): p for p in x.get('passages') or []}
                for p in ici.get('passages') or []:
                    q = ou.get((p.get('x'), p.get('y'), p.get('carte')))
                    if p.get('carte') in change and q:
                        p['vx'], p['vy'] = q.get('vx'), q.get('vy')
                    elif tables.get(p.get('carte')) and p.get('carte') in change and isinstance(p.get('vx'), int) and p['vx'] >= 0:      # un passage ajouté là-bas
                        p['vx'], p['vy'] = plans.deplacer_case(tables[p['carte']], p['vx'], p['vy'])
            elif chemin == 'monde.json':
                ou = {q.get('carte'): q for q in x.get('zones') or []}
                for q in ici.get('zones') or []:
                    if q.get('carte') in change and q['carte'] in ou:
                        q.update({k: ou[q['carte']][k] for k in ('arrivee', 'parent') if k in ou[q['carte']]})
            elif chemin == 'chantiers3d.json':              # les Grands Chantiers posés sur ces cartes
                for k, q in x.items():
                    if isinstance(q, dict) and q.get('carte') in change and isinstance(ici.get(k), dict) and int(ici[k].get('plan') or 0) < int(q.get('plan') or 0):
                        ici[k] = q
            return ici
        for rel in gardes:
            chemin = rel[len('contenu/'):]; nom = chemin[len('cartes/'):-len('.json')] if chemin.startswith('cartes/') and chemin != 'cartes/liste.json' else ''
            if not nom and (not chemin.endswith('.json') or '/' in chemin):
                continue
            try:
                l, x = atelier_lire(chemin), neuf(chemin)
            except (KeyError, ValueError, MajErreur):
                continue
            avant = json.dumps(l['donnees'], sort_keys=True); ici = refaire(chemin, nom, l['donnees'], x)
            if json.dumps(ici, sort_keys=True) != avant:
                atelier_ecrire(chemin, ici, l['version'], 'nouveau plan (Release)'); n += 1
            # et ce que les joueurs reçoivent déjà : la même retouche, sans publier le reste du brouillon
            pub = os.path.join(publie_dossier(), *chemin.split('/'))
            if BROUILLON and os.path.exists(pub):
                try:
                    with open(pub, encoding='utf-8') as f:
                        ici = json.load(f)
                    avant = json.dumps(ici, sort_keys=True); ici = refaire(chemin, nom, ici, neuf(chemin))
                    if json.dumps(ici, sort_keys=True) != avant:
                        with open(pub + '.tmp', 'w', encoding='utf-8') as f:
                            f.write(json.dumps(ici, ensure_ascii=False, indent=1) + '\n')
                        os.replace(pub + '.tmp', pub)
                except (OSError, ValueError, AttributeError) as e:
                    journal('Nouveau plan, %s publié : %s' % (chemin, e))
    r = maj_reglages(); r['plans'] = dict(faits, **nouveaux); maj_ecrire(r)
    if n:
        journal('Nouveau plan : %d fichier(s) gardé(s) mis à jour' % n)
    return n


def fusionner_gardes(gardes=None):
    """Pour les fichiers gardés (changés sur le NAS) : y ajouter ce que la Release installée a de nouveau."""
    if gardes is None:
        gardes = maj_reglages().get('gardes', [])
    try:
        z = zipfile.ZipFile(RELEASE_ZIP)
    except (OSError, zipfile.BadZipFile):
        return 0
    total = 0
    with z:
        for rel in gardes:
            if rel not in FUSION_LISTES:
                continue
            liste, cle = FUSION_LISTES[rel]
            try:
                neuf = json.loads(z.read('animone3d/' + rel).decode('utf-8'))
                l = atelier_lire(rel[len('contenu/'):])
            except (KeyError, ValueError, MajErreur):
                continue
            ici = l['donnees']; nue = isinstance(ici, list) and isinstance(neuf, list)          # (cartes/liste.json : une liste toute seule)
            if nue:
                ici, neuf = {liste: ici}, {liste: neuf}
            n = redessiner_pieces(ici, neuf) if liste == 'pieces' else redessiner_modeles(ici, neuf, liste, cle) if liste else 0       # (avant les nouvelles clés)
            n += fusionner_json(ici, neuf, liste, cle)
            for l2, c2 in FUSION_PLUS.get(rel, []):
                n += fusionner_json(ici, {l2: neuf.get(l2)}, l2, c2)
            if n:
                atelier_ecrire(rel[len('contenu/'):], ici[liste] if nue else ici, l['version'], '+ %d nouveautés de la Release' % n)
                total += n
    return total


def maj_auto():
    """Toutes les quelques heures : installer la nouvelle Release s'il y en a une (avec un jeton)."""
    time.sleep(20)
    while True:
        r = maj_reglages(); manque = 0
        if r['jeton'] and r['auto']:
            try:
                manque = maj_installer().get('manque', 0)
            except Exception as e:
                _maj['erreur'] = str(e); _maj['etat'] = ''
                journal('Mise à jour automatique : %s' % e)
        # l'APK arrive quelques minutes après le reste de la Release : on revient la chercher bientôt
        time.sleep(900 if manque else max(1, float(r.get('heures', 6))) * 3600)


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
    l.append('<p>Avec un jeton, le serveur vérifie tout seul toutes les %s heures.</p><p><a href="/admin">Page d\'admin</a> · <a href="/">Retour</a></p>' % r['heures'])
    return '\n'.join(l)


# ---------------------------------------------------------------- la page d'admin (/admin)
ADMIN_FICHIER = os.path.join(APP_DIR, 'admin.json')        # le mot de passe (salé, haché), jamais dans le dépôt
CONSOLES_FICHIER = os.path.join(APP_DIR, 'consoles.json')
_sessions = {}                                             # jeton de session -> date de fin
_consoles = {}
_cons_verrou = threading.Lock()
TAILLE_ENVOI = 64 << 20


def admin_lire():
    try:
        with open(ADMIN_FICHIER, encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def _hache(mdp, sel):
    return hashlib.pbkdf2_hmac('sha256', mdp.encode('utf-8'), bytes.fromhex(sel), 200000).hex()


def admin_mdp(mdp):
    sel = secrets.token_hex(16)
    a = admin_lire(); a.update({'sel': sel, 'hache': _hache(mdp, sel)})
    with open(ADMIN_FICHIER + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(a, f)
    os.replace(ADMIN_FICHIER + '.tmp', ADMIN_FICHIER)


def admin_ok(mdp):
    a = admin_lire()
    return bool(a.get('sel')) and hmac.compare_digest(_hache(mdp, a['sel']), a.get('hache', ''))


def nouvelle_session():
    t = secrets.token_urlsafe(24)
    maintenant = time.time()
    for k in [k for k, v in _sessions.items() if v < maintenant]:
        del _sessions[k]
    _sessions[t] = maintenant + 30 * 86400
    return t


def consoles_charger():
    try:
        with open(CONSOLES_FICHIER, encoding='utf-8') as f:
            _consoles.update(json.load(f))
    except (OSError, ValueError):
        pass


def console_vue(ip, q, a_jour):
    """Un jeu a demandé le manifeste : on retient qui (adresse, console, version) et quand."""
    console = re.sub(r'[^a-z0-9-]', '', (q.get('console', [''])[0] or 'inconnue').lower())[:20] or 'inconnue'
    cle = '%s %s' % (ip, console)
    with _cons_verrou:
        c = _consoles.setdefault(cle, {'ip': ip, 'console': console, 'synchros': 0, 'premiere': int(time.time())})
        c['version'] = re.sub(r'[^0-9]', '', q.get('version', [''])[0])[:9]
        c['vu'] = int(time.time()); c['synchros'] += 1; c['a_jour'] = a_jour
        try:
            with open(CONSOLES_FICHIER + '.tmp', 'w', encoding='utf-8') as f:
                json.dump(_consoles, f)
            os.replace(CONSOLES_FICHIER + '.tmp', CONSOLES_FICHIER)
        except OSError:
            pass


def contenu_liste():
    """Tous les fichiers du contenu, avec leur état par rapport à la Release installée."""
    r = maj_reglages(); rel_fs = r.get('fichiers', {}); fs = fichiers(); l = []
    for rel, emp in fs.items():
        k = 'contenu/' + rel
        if not r['installee']:
            etat = 'inconnu'
        elif k not in rel_fs:
            etat = 'ajoute'
        elif rel_fs[k] != emp:
            etat = 'change'
        else:
            etat = 'release'
        try:
            st = os.stat(os.path.join(RACINE, *rel.split('/')))
            l.append({'chemin': rel, 'taille': st.st_size, 'date': int(st.st_mtime), 'etat': etat})
        except OSError:
            pass
    return l


def chemin_contenu(rel):
    rel = (rel or '').strip().lstrip('/').replace('\\', '/')
    if not servi(rel):
        raise MajErreur('Ce chemin n\'est pas un fichier de contenu (extensions : %s).' % ', '.join(sorted(EXT_OK)))
    return rel, os.path.join(RACINE, *rel.split('/'))


def contenu_envoyer(rel, data):
    rel, p = chemin_contenu(rel)
    if rel.endswith('.json'):
        try:
            json.loads(data.decode('utf-8'))
        except (UnicodeDecodeError, ValueError) as e:
            raise MajErreur('Ce JSON n\'est pas valide : %s' % e)
    if rel.endswith('.png') and data[:8] != b'\x89PNG\r\n\x1a\n':
        raise MajErreur('Ce fichier n\'est pas une image PNG.')
    if rel.endswith('.glb') and data[:4] != b'glTF':
        raise MajErreur('Ce fichier n\'est pas un .glb (glTF binaire) : dans Blender, Fichier → Exporter → glTF 2.0, format « glTF Binary ».')
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p + '.tmp', 'wb') as f:
        f.write(data)
    os.replace(p + '.tmp', p)
    journal('Admin : %s envoyé (%d octets)' % (rel, len(data)))


def contenu_restaurer(rel):
    rel, p = chemin_contenu(rel)
    try:
        with zipfile.ZipFile(RELEASE_ZIP) as z:
            data = z.read('animone3d/contenu/' + rel)
    except (OSError, KeyError, zipfile.BadZipFile):
        raise MajErreur('La Release installée n\'a pas ce fichier (ou elle a été copiée à la main : installez-la depuis la page).')
    with open(p + '.tmp', 'wb') as f:
        f.write(data)
    os.replace(p + '.tmp', p)
    journal('Admin : %s remis comme dans la Release' % rel)


def contenu_supprimer(rel):
    rel, p = chemin_contenu(rel)
    if rel == 'version.json':
        raise MajErreur('version.json vient de la Release : on ne le supprime pas.')
    try:
        os.remove(p)
    except OSError:
        raise MajErreur('Fichier introuvable.')
    journal('Admin : %s supprimé' % rel)


# ---------------------------------------------------------------- le brouillon et la publication (demande de steve, 2026-12-21)
# L'admin et l'atelier changent RACINE : c'est le brouillon. Les joueurs reçoivent une copie à part, PUBLIE
# (donnees/contenu-publie/), qui ne change que quand on clique « Publier » (page d'admin → Publier). Une console marquée
# « aperçu » (onglet Consoles) reçoit le brouillon, pour l'essayer avant de publier. Une Release installée publie
# toute seule les fichiers qu'elle apporte (pas ceux qu'on a changés sur le NAS). ANIMONE3D_BROUILLON=0 : sans brouillon.
BROUILLON = os.environ.get('ANIMONE3D_BROUILLON', '1') != '0'
_pub_verrou = threading.Lock()


def publie_dossier():
    return os.path.join(DONNEES, 'contenu-publie')


def _pub_fichier():
    return os.path.join(DONNEES, 'publication.json')


def publication_lire():
    try:
        with open(_pub_fichier(), encoding='utf-8') as f:
            r = json.load(f)
            return r if isinstance(r, dict) else {}
    except (OSError, ValueError):
        return {}


def _pub_ecrire(r):
    os.makedirs(DONNEES, exist_ok=True)
    with open(_pub_fichier() + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(r, f, ensure_ascii=False)
    os.replace(_pub_fichier() + '.tmp', _pub_fichier())


def publie_init():
    """Au démarrage : la première fois (ou si le dossier du contenu a changé), tout ce qui est là est publié."""
    if not BROUILLON:
        return
    r = publication_lire(); pub = publie_dossier()
    if os.path.isdir(pub) and r.get('racine') == RACINE:
        return
    with _pub_verrou:
        tmp = pub + '.tmp'
        shutil.rmtree(tmp, ignore_errors=True)
        shutil.copytree(RACINE, tmp, ignore=shutil.ignore_patterns('.*', '@*', '#*'))
        shutil.rmtree(pub, ignore_errors=True)
        os.replace(tmp, pub)
        r = {'racine': RACINE, 'historique': r.get('historique', []) if r.get('racine') == RACINE else []}
        _pub_ecrire(r)
    journal('Publication : tout le contenu est publié (première fois)')


def console_apercu(ip):
    """Cette console voit-elle le brouillon (onglet Consoles → « aperçu ») ?"""
    with _cons_verrou:
        return any(c.get('apercu') for c in _consoles.values() if c.get('ip') == ip)


def racine_joueur(ip):
    """Le contenu qu'un jeu reçoit : le publié, ou le brouillon pour une console d'aperçu."""
    return publie_dossier() if BROUILLON and not console_apercu(ip) and os.path.isdir(publie_dossier()) else RACINE


def brouillon_diff():
    """Ce qui attend d'être publié : [{chemin, etat (ajoute, change, retire), taille, date}]."""
    if not BROUILLON or not os.path.isdir(publie_dossier()):
        return []
    b, p = fichiers(RACINE), fichiers(publie_dossier()); l = []
    for rel in sorted(set(b) | set(p)):
        if b.get(rel) == p.get(rel):
            continue
        etat = 'ajoute' if rel not in p else 'retire' if rel not in b else 'change'
        try:
            st = os.stat(os.path.join(RACINE if etat != 'retire' else publie_dossier(), *rel.split('/')))
            l.append({'chemin': rel, 'etat': etat, 'taille': st.st_size, 'date': int(st.st_mtime)})
        except OSError:
            pass
    return l


def _copier(src_racine, dst_racine, rel):
    src, dst = os.path.join(src_racine, *rel.split('/')), os.path.join(dst_racine, *rel.split('/'))
    if os.path.exists(src):
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(src, dst + '.tmp'); os.replace(dst + '.tmp', dst)
    else:
        try:
            os.remove(dst)
        except OSError:
            pass


def publier(chemins=None, note='', qui='admin'):
    """Publie le brouillon (tout, ou seulement ces chemins) : les joueurs le reçoivent à leur prochain lancement."""
    if not BROUILLON:
        raise MajErreur('Le brouillon est coupé sur ce serveur (ANIMONE3D_BROUILLON=0) : tout est déjà publié.')
    diff = brouillon_diff(); voulu = set(chemins) if chemins else None
    faits = [d for d in diff if voulu is None or d['chemin'] in voulu]
    if not faits:
        return {'ok': 1, 'publies': 0}
    with _pub_verrou:
        for d in faits:
            _copier(RACINE, publie_dossier(), d['chemin'])
        r = publication_lire()
        h = r.setdefault('historique', [])
        h.insert(0, {'t': int(time.time()), 'n': len(faits), 'qui': qui, 'note': str(note or '')[:200],
                     'chemins': [d['chemin'] + ('' if d['etat'] == 'change' else ' (%s)' % ('nouveau' if d['etat'] == 'ajoute' else 'retiré')) for d in faits[:60]]})
        del h[50:]
        _pub_ecrire(r)
    journal('Publication (%s) : %d fichier(s)%s' % (qui, len(faits), ' — ' + note if note else ''))
    return {'ok': 1, 'publies': len(faits)}


def brouillon_annuler(chemins):
    """Oublie ces changements du brouillon : le fichier redevient celui des joueurs (l'ancien brouillon va dans l'historique)."""
    if not BROUILLON:
        raise MajErreur('Le brouillon est coupé sur ce serveur.')
    voulu = set(chemins or []); faits = 0
    with _pub_verrou:
        for d in brouillon_diff():
            rel = d['chemin']
            if rel not in voulu:
                continue
            p = os.path.join(RACINE, *rel.split('/'))
            if rel.endswith('.json') and os.path.exists(p):         # on garde le brouillon, au cas où
                h = _histo_dossier(rel); os.makedirs(h, exist_ok=True)
                shutil.copyfile(p, os.path.join(h, '%d.json' % int(time.time() * 1000)))
            _copier(publie_dossier(), RACINE, rel); faits += 1
    journal('Publication : %d changement(s) du brouillon annulé(s)' % faits)
    return {'ok': 1, 'annules': faits}


def publier_release(apres, avant):
    """Après une Release installée : on publie ce qu'elle apporte, sauf les fichiers changés sur le NAS (le brouillon)."""
    if not BROUILLON or not os.path.isdir(publie_dossier()):
        return 0
    b = fichiers(RACINE); l = []
    for d in brouillon_diff():
        rel = d['chemin']; k = 'contenu/' + rel
        if (k in apres and b.get(rel) == apres[k]) or (rel not in b and k in avant and k not in apres):
            l.append(rel)
    return publier(l, note='Release', qui='Release')['publies'] if l else 0


def publication_vue():
    r = publication_lire()
    return {'actif': BROUILLON, 'attente': brouillon_diff(), 'historique': r.get('historique', [])[:30],
            'apercu': sorted({c.get('console', '') + ' (' + c.get('ip', '') + ')' for c in _consoles.values() if c.get('apercu')})}


# ---------------------------------------------------------------- l'éditeur des modèles 3D (page d'admin → Modèles 3D)
# La « recette » d'un Animone = la liste de formes simples (« modele » de contenu/animones/<id>.json, tools/dessin3d.py).
# La page la change avec un aperçu 3D en direct ; ici on la vérifie, on l'écrit sur le NAS et on refait le .glb avec
# gen_animone3d.py (copié à côté de ce serveur par la CI) ; l'image de repli 2D vient de l'aperçu de la page.
# Comme tout fichier changé sur le NAS, une nouvelle Release ne l'écrase pas (« remettre comme dans la Release » : onglet Contenu).
MOD_FORMES = ('sphere', 'cone', 'cylindre', 'boite', 'tour', 'prisme')
MOD_OS = ('corps', 'tete', 'bras', 'jambe', 'patte', 'aile', 'queue', 'pied', 'nageoire', 'queue2', 'antenne', 'satellite',
          'patte.av', 'patte.ar', 'patte.1', 'patte.2', 'patte.3', 'patte.4', 'anneau.1', 'anneau.2', 'anneau.3', 'roue.av', 'roue.ar') + tuple('tentacule.%d' % k for k in range(1, 9))
MOD_FAMILLES = ('bipede', 'quadrupede', 'oiseau', 'dragon', 'griffon', 'slime', 'poisson', 'serpent', 'insecte', 'tentacules', 'fantome', 'roulant')   # FAMILLES de gen_animone3d.py
_gen_mod = None


def _gen_animone3d():
    """gen_animone3d.py : à côté du serveur (NAS) ou dans tools/ (dépôt) ; il écrit dans RACINE."""
    global _gen_mod
    if _gen_mod is None:
        import importlib.util
        for c in (os.path.join(APP_DIR, 'gen_animone3d.py'), os.path.join(APP_DIR, '..', 'tools', 'gen_animone3d.py')):
            if os.path.exists(c):
                spec = importlib.util.spec_from_file_location('gen_animone3d', c)
                _gen_mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(_gen_mod)
                break
        else:
            raise MajErreur('gen_animone3d.py manque à côté du serveur : installez une Release récente.')
    _gen_mod.CONTENU = RACINE
    return _gen_mod


def _modele_id(i):
    i = str(i or '')
    if not re.fullmatch(r'[a-z0-9_-]{1,40}', i) or not os.path.exists(os.path.join(RACINE, 'animones', i + '.json')):
        raise MajErreur('Animone inconnu.')
    return i


def modeles_liste():
    try:
        ids = json.load(open(os.path.join(RACINE, 'animones', 'liste.json'), encoding='utf-8'))
    except (OSError, ValueError):
        ids = []
    r = maj_reglages().get('fichiers', {}); l = []
    for i in ids:
        try:
            j = json.load(open(os.path.join(RACINE, 'animones', i + '.json'), encoding='utf-8'))
        except (OSError, ValueError):
            continue
        rel = 'contenu/animones/%s.json' % i
        change = rel in r and _sha(os.path.join(RACINE, 'animones', i + '.json')) != r[rel]
        l.append({'id': i, 'nom': j.get('nom', i), 'numero': j.get('numero', 0), 'squelette': j.get('squelette', ''),
                  'formes': len(j.get('modele') or []), 'change': change})
    return l


def _nb3(v, a, b, defaut):
    if not isinstance(v, list) or len(v) != 3:
        return list(defaut)
    return [round(_nombre(x, a, b, d), 4) for x, d in zip(v, defaut)]


def forme_texture(s, o):
    """« texture » (une image de contenu/textures/, page Textures) et « rep » (répétitions par mètre) d'une forme."""
    t = str(s.get('texture') or '').strip().lower()
    if t:
        if not re.fullmatch(r'[a-z0-9][a-z0-9-]{0,39}', t):
            raise MajErreur('Nom de texture invalide : %s' % t[:40])
        o['texture'] = t
        rep = round(_nombre(s.get('rep'), 0.05, 20, 1), 3)
        if rep != 1:
            o['rep'] = rep
    return forme_peinture(s, o)


def forme_peinture(s, o):
    """« peinture » (l'image peinte du modèle : peintures/<nom>.png, admin → Modèles 3D → Peindre sur le modèle) et « ilots »
    (la place [x, y, l, h] de chaque face de la forme dans cette image de 256 x 256 ; null : face non peinte)."""
    p = str(s.get('peinture') or '').strip()
    il = s.get('ilots')
    if not p or not isinstance(il, list):
        return o
    if not re.fullmatch(r'peintures/[a-z0-9][a-z0-9-]{0,60}\.png', p):
        raise MajErreur('Image peinte invalide : %s' % p[:70])
    places = []
    for r in il[:8]:
        if isinstance(r, list) and len(r) == 4 and all(isinstance(v, (int, float)) for v in r):
            x, y, l, h = (int(round(v)) for v in r)
            if 0 <= x < 256 and 0 <= y < 256 and 1 <= l <= 256 - x and 1 <= h <= 256 - y:
                places.append([x, y, l, h])
                continue
        places.append(None)
    if any(places):
        o['peinture'] = p; o['ilots'] = places
    return o


def modele_propre(m):
    """La recette envoyée par la page, vérifiée forme par forme (les mêmes champs que tools/dessin3d.py)."""
    if not isinstance(m, list) or not 1 <= len(m) <= 400:
        raise MajErreur('Il faut entre 1 et 400 formes.')
    out = []
    for s in m:
        if not isinstance(s, dict):
            raise MajErreur('Forme mal écrite.')
        f = s.get('forme') if s.get('forme') in MOD_FORMES else 'sphere'
        c = str(s.get('couleur', '#888888'))
        if not re.fullmatch(r'#[0-9a-fA-F]{6}', c):
            raise MajErreur('Couleur invalide : %s' % c[:20])
        o = {'forme': f, 'pos': _nb3(s.get('pos'), -5, 5, (0, 0, 0)), 'taille': _nb3(s.get('taille'), 0.001, 5, (.1, .1, .1)), 'couleur': c.lower()}
        r = _nb3(s.get('rot'), -360, 360, (0, 0, 0))
        if any(r):
            o['rot'] = r
        if s.get('os') in MOD_OS:
            o['os'] = s['os']
        if s.get('detail') in ('fin', 'petit'):
            o['detail'] = s['detail']
        for k in ('miroir', 'lumineux', 'tete', 'attache'):
            if s.get(k):
                o[k] = True
        if f == 'tour':
            pr = s.get('profil')
            if not isinstance(pr, list) or not 2 <= len(pr) <= 40:
                raise MajErreur('Une forme « tour » demande un profil de 2 à 40 points.')
            o['profil'] = [[round(_nombre(a[0], -1, 1, 0), 3), round(_nombre(a[1], 0, 2, 0), 3)] for a in pr if isinstance(a, list) and len(a) == 2]
        out.append(forme_texture(s, o))
    return out


def modele_lire(i):
    i = _modele_id(i)
    j = json.load(open(os.path.join(RACINE, 'animones', i + '.json'), encoding='utf-8'))
    r = maj_reglages().get('fichiers', {}); rel = 'contenu/animones/%s.json' % i
    j['_change'] = rel in r and _sha(os.path.join(RACINE, 'animones', i + '.json')) != r[rel]
    return j


def modele_ecrire(d):
    i = _modele_id(d.get('id')); chemin = os.path.join(RACINE, 'animones', i + '.json')
    j = json.load(open(chemin, encoding='utf-8'))
    j['modele'] = modele_propre(d.get('modele'))
    if 'echelle' in d:
        j['echelle'] = round(_nombre(d.get('echelle'), 0.1, 5, 1), 3)
    if d.get('squelette') in MOD_FAMILLES:
        j['squelette'] = d['squelette']
    j['genere'] = False                  # fait à la main : tools/modeles.py ne doit plus le refaire
    blender = j.get('blender') and not d.get('formes')   # modèle de Blender : on le garde, sauf « Revenir aux formes »
    if not blender:
        j.pop('blender', None)
    with open(chemin + '.tmp', 'w', encoding='utf-8') as f:
        f.write(json.dumps(j, ensure_ascii=False, indent=1))
    os.replace(chemin + '.tmp', chemin)
    if blender:
        tris, taille = _glb_triangles(i), os.path.getsize(os.path.join(RACINE, 'animones3d', i + '.glb'))
    else:
        tris, taille, _ = _gen_animone3d().generer(i)
    modele_icone(i, d.get('icone'))
    journal('Admin : modèle 3D de %s changé (%s, %s triangles)' % (i, 'Blender' if blender else '%d formes' % len(j['modele']), ' / '.join(map(str, tris))))
    return {'ok': 1, 'triangles': tris, 'octets': taille}


def modele_icone(i, img):
    """l'image de repli 2D (animones2d/<id>.png), prise dans l'aperçu de la page"""
    img = img or ''
    if img.startswith('data:image/png;base64,'):
        data = base64.b64decode(img.split(',', 1)[1])
        if data[:8] == b'\x89PNG\r\n\x1a\n' and len(data) < 2 << 20:
            p = os.path.join(RACINE, 'animones2d', i + '.png'); os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p + '.tmp', 'wb') as f:
                f.write(data)
            os.replace(p + '.tmp', p)


def _glb_triangles(i):
    """les triangles notés dans un .glb d'Animone (asset.extras.triangles)"""
    try:
        doc = _gen_animone3d().lireGlb(open(os.path.join(RACINE, 'animones3d', i + '.glb'), 'rb').read())[0]
        return list(doc['asset']['extras']['triangles'])
    except (OSError, ValueError, KeyError, TypeError):
        return [0]


# L'aller-retour avec Blender (demande de steve, 2026-12-15) : « Télécharger pour Blender » donne le .glb du jeu avec son
# squelette et les 12 animations de sa famille (pourBlender de gen_animone3d.py) ; « Importer un .glb » remplace le modèle par
# ce que Blender exporte (depuisBlender) et note « blender » dans la fiche : « Enregistrer » ne le refait plus avec les formes.
def modele_blender(i):
    return _gen_animone3d().pourBlender(_modele_id(i))


def modele_glb(i, octets):
    i = _modele_id(i)
    if not octets or len(octets) > 8 << 20:
        raise MajErreur('Fichier vide ou trop gros (8 Mo au plus) : simplifie le modèle dans Blender (Décimer).')
    chemin = os.path.join(RACINE, 'animones', i + '.json'); j = json.load(open(chemin, encoding='utf-8'))
    try:
        tris, taille, os_, anims = _gen_animone3d().depuisBlender(i, octets, j.get('squelette', ''))
    except ValueError as e:
        raise MajErreur('Ce .glb ne convient pas : %s.' % e)
    j['blender'] = True; j['genere'] = False
    with open(chemin + '.tmp', 'w', encoding='utf-8') as f:
        f.write(json.dumps(j, ensure_ascii=False, indent=1))
    os.replace(chemin + '.tmp', chemin)
    fam = _gen_animone3d().FAMILLES.get(j.get('squelette', ''), [])
    manque = [n for n in fam if n not in os_]
    journal('Admin : modèle 3D de %s importé de Blender (%d triangles, %d os, %d animations)' % (i, tris, len(os_), len(anims)))
    return {'ok': 1, 'triangles': tris, 'octets': taille, 'os': os_, 'animations': anims, 'manque': manque if os_ else fam}


def modele_remettre(i):
    """Remet la fiche, le .glb et l'image 2D comme dans la Release installée."""
    i = _modele_id(i)
    for rel in ('animones/%s.json' % i, 'animones3d/%s.glb' % i, 'animones2d/%s.png' % i):
        try:
            contenu_restaurer(rel)
        except MajErreur:
            if rel.endswith('.json'):
                raise
    return {'ok': 1}


# ---------------------------------------------------------------- les textures (page d'admin → Modèles 3D → Textures)
# Les images de contenu/textures/<nom>.png (carrées, 16 à 128 points ; 256 pour les sols « terrain-… ») se posent sur les formes (« texture », « rep ») des
# Animones, meubles, décors et pièces des personnages ; le jeu les range dans un atlas (source/textures.h). La page les dessine
# et les envoie par « envoyer » ; ici on les liste avec les modèles qui s'en servent.
def textures_liste():
    dos = os.path.join(RACINE, 'textures'); r = maj_reglages().get('fichiers', {}); l = {}
    try:
        noms = sorted(n for n in os.listdir(dos) if n.endswith('.png') and re.fullmatch(r'[a-z0-9][a-z0-9-]{0,39}\.png', n))
    except OSError:
        noms = []
    for n in noms:
        rel = 'textures/' + n; p = os.path.join(dos, n); cle = 'contenu/' + rel
        etat = 'ajoute' if cle not in r else 'change' if _sha(p) != r[cle] else 'release'
        l[n[:-4]] = {'nom': n[:-4], 'chemin': rel, 'date': int(os.path.getmtime(p)), 'etat': etat, 'utilise': []}

    def noter(formes, qui):
        for f in formes or []:
            t = isinstance(f, dict) and f.get('texture')
            if t:
                e = l.get(t) or l.setdefault(t, {'nom': t, 'chemin': '', 'date': 0, 'etat': 'absente', 'utilise': []})
                if qui not in e['utilise']:
                    e['utilise'].append(qui)
    for m in _lj('meubles3d.json', {}).get('meubles', []):
        noter(m.get('formes'), 'meuble %s' % m.get('sorte'))
    for x in _lj('decors3d.json', {}).get('decors', []):
        noter(x.get('formes'), 'décor %s' % x.get('nom'))
    for x in _lj('apparence3d.json', {}).get('pieces', []):
        noter(x.get('formes'), 'pièce %s' % x.get('id'))
    for x in (_lj('saisons3d.json', {}) or {}).get('saisons', []):           # (sol, neige, parterre : « texture », « tasTexture »)
        p = [q for q in (x.get('sol'), x.get('neige'), x.get('parterre')) if isinstance(q, dict)]
        noter([{'texture': q.get(k)} for q in p for k in ('texture', 'tasTexture')], 'saison %s' % x.get('id'))
    so = _lj('sols3d.json', {}) or {}                                        # les sols extérieurs (source/sols.h)
    noter([so.get('talus')], 'les talus')
    for n, x in (so.get('sols') or {}).items():
        noter([x, {'texture': x.get('mur')}] if isinstance(x, dict) else [], 'sol %s' % n)
    for i in _lj('animones/liste.json', []):
        noter(_lj('animones/%s.json' % i, {}).get('modele'), 'Animone %s' % i)
    return {'textures': sorted(l.values(), key=lambda e: e['nom'])}


# ---------------------------------------------------------------- les meubles 3D (page d'admin → Meubles 3D, demande de steve)
# Les meubles des maisons (et des intérieurs des cartes) sont des formes simples dans contenu/meubles3d.json, dessinées par
# source/decors.h (meubleJSON). Un meuble du jeu = une « sorte » (lit, chaise…) + ses objets « meuble-<sorte>[-<style>] » de
# objets.json (le style ne fait que teinter). La page change la recette avec un aperçu, ajoute ou supprime un meuble (sa recette,
# son objet, sa place à la boutique) ; les fichiers passent par atelier_ecrire (historique, garde contre les conflits).
MEUB_FORMES = ('boite', 'sphere', 'cylindre', 'cone', 'prisme')
MEUB_STYLES = ('standard', 'noel', 'asie', 'rustique', 'moderne', 'cottage', 'foret', 'mer', 'hiver')     # (les mêmes que STYLES de source/maison.h)
MEUB_BOUTIQUE = 'cartes/boutique.json'
_meub_verrou = threading.Lock()


def meuble_sorte(oid):
    """La sorte d'un objet meuble, comme meubleSorte() de source/maison.h."""
    s = oid[7:] if oid.startswith('meuble-') else oid
    style = 'standard'
    for st in MEUB_STYLES:
        if s.endswith('-' + st) and len(s) > len(st) + 1:
            s, style = s[:-len(st) - 1], st
    if s == 'etagere' and oid in ('meuble-etagere', 'etagere'):
        s = 'etagere-pots'
    if s == 'lampe' and style == 'asie':
        s = 'lanterne-papier'
    if s == 'etabli':
        s = 'comptoir'
    return s


def _lj(rel, defaut):
    try:
        return json.load(open(os.path.join(RACINE, *rel.split('/')), encoding='utf-8'))
    except (OSError, ValueError):
        return defaut


def _meub_fichier():
    l = atelier_lire('meubles3d.json')
    d = l['donnees'] if isinstance(l['donnees'], dict) else {}
    d.setdefault('meubles', [])
    return d, l['version']


def _meub_vendeur(b):
    """Dans cartes/boutique.json : l'habitant qui vend des meubles (Capucine)."""
    for h in b.get('habitants', []) if isinstance(b, dict) else []:
        if any(str(v).startswith('meuble-') for v in h.get('vend', [])):
            return h
    return None


def _meub_release():
    try:
        with zipfile.ZipFile(RELEASE_ZIP) as z:
            return {m.get('sorte'): m for m in json.loads(z.read('animone3d/contenu/meubles3d.json').decode('utf-8')).get('meubles', [])}
    except (OSError, KeyError, ValueError, zipfile.BadZipFile):
        return None


def meubles_liste():
    d, version = _meub_fichier()
    obj = _lj('objets.json', {}).get('objets', [])
    vend = set((_meub_vendeur(_lj(MEUB_BOUTIQUE, {})) or {}).get('vend', []))
    rel = _meub_release()
    cartes = {}
    for c in _lj('cartes/liste.json', []):
        cid = c.get('id') if isinstance(c, dict) else c
        cj = _lj('cartes/%s.json' % cid, {})
        for x in (cj.get('decor') or []) + (cj.get('maisons') or []):     # les bâtiments (maisons) aussi
            if isinstance(x, dict) and x.get('type'):
                cartes.setdefault(x['type'], set()).add(cid)
    l = []
    for m in d['meubles']:
        s = m.get('sorte', '')
        objs = [{'id': o.get('id'), 'nom': o.get('nom', ''), 'prix': o.get('prix', 0)} for o in obj
                if o.get('type') == 'meuble' and meuble_sorte(o.get('id', '')) == s]
        l.append({'sorte': s, 'nom': m.get('nom', s), 'formes': len(m.get('formes') or []), 'objets': objs, 'variantes': len(m.get('variantes') or []),
                  'vendu': any(o['id'] in vend for o in objs), 'cartes': sorted(cartes.get(s, ())),
                  'etat': 'ajoute' if rel is not None and s not in rel else 'change' if rel is not None and rel[s] != m else 'release'})
    return {'meubles': l, 'version': version, 'formes': MEUB_FORMES, 'styles': MEUB_STYLES, 'release': rel is not None}


def meuble_lire(sorte):
    d, version = _meub_fichier()
    for m in d['meubles']:
        if m.get('sorte') == sorte:
            r = dict(m); r['version'] = version
            # là où l'on parle de ses objets, en dehors d'objets.json (recettes, quêtes, fêtes, mini-jeux…)
            ids = {o.get('id') for o in _lj('objets.json', {}).get('objets', []) if o.get('type') == 'meuble' and meuble_sorte(o.get('id', '')) == sorte}
            refs = []
            tous = sorted(os.path.relpath(os.path.join(dd, n), RACINE).replace(os.sep, '/') for dd, sous, noms in os.walk(RACINE)
                          if not os.path.basename(dd).startswith(('.', '@', '#')) for n in noms if n.endswith('.json'))
            for f in tous:
                if f not in ('objets.json', 'meubles3d.json', MEUB_BOUTIQUE):
                    try:
                        t = open(os.path.join(RACINE, *f.split('/')), encoding='utf-8').read()
                    except OSError:
                        continue
                    if any(re.search(r'"%s(:\d+)?"' % re.escape(i), t) for i in ids):
                        refs.append(f)
            r['references'] = refs
            return r
    raise MajErreur('Meuble inconnu : %s' % str(sorte)[:30])


ANIMS = ('ouvre', 'coulisse', 'tourne', 'balance', 'heures', 'minutes', 'flamme', 'fumee', 'etincelles')      # = AN_NOMS de source/anime3d.h
MODELE_FORMES = 400


def forme_mouvement(s, o):
    """« anim » d'une forme (porte qui s'ouvre, aiguille, fumée…) et son « role » (toit : la neige et les guirlandes s'y posent)."""
    if s.get('anim') in ANIMS:
        o['anim'] = s['anim']
        if isinstance(s.get('pivot'), list):
            o['pivot'] = _nb3(s['pivot'], -3, 3, (0, 0, 0))
        if s.get('axe') in ('x', 'z'):
            o['axe'] = s['axe']
        for k, mini, maxi in (('angle', -360, 360), ('vitesse', -720, 720), ('rayon', 0, 10)):
            v = round(_nombre(s.get(k), mini, maxi, 0), 3)
            if v:
                o[k] = v
    if re.fullmatch(r'[a-z]{2,16}', str(s.get('role') or '')):
        o['role'] = s['role']
    return o


def meuble_formes_propres(m, vide=False):
    """La recette envoyée par la page, vérifiée forme par forme (ce que lit meubleFormes() de source/decors.h).
    vide : aucune forme permise (le meuble ou le décor a un modèle .glb importé)."""
    if not isinstance(m, list) or not (0 if vide else 1) <= len(m) <= MODELE_FORMES:
        raise MajErreur('Il faut entre 1 et %d formes.' % MODELE_FORMES)
    out = []
    for s in m:
        if not isinstance(s, dict):
            raise MajErreur('Forme mal écrite.')
        f = s.get('forme') if s.get('forme') in MEUB_FORMES else 'boite'
        c = str(s.get('couleur', '#888888'))
        if not re.fullmatch(r'#[0-9a-fA-F]{6}', c):
            raise MajErreur('Couleur invalide : %s' % c[:20])
        o = {'forme': f, 'pos': _nb3(s.get('pos'), -3, 3, (0, 0, 0)), 'taille': _nb3(s.get('taille'), 0.001, 3, (.1, .1, .1))}
        r = _nb3(s.get('rot'), -360, 360, (0, 0, 0))
        if any(r):
            o['rot'] = r
        o['couleur'] = c.lower()
        lum = round(_nombre(s.get('lum'), 0, 1, 0), 3)
        if lum:
            o['lum'] = lum
        if f in ('cylindre', 'cone'):
            for k, defaut in (('bas', 1), ('haut', 0 if f == 'cone' else 1)):
                v = round(_nombre(s.get(k), 0, 2, defaut), 4)
                if v != defaut:
                    o[k] = v
        if f in ('cylindre', 'cone', 'sphere'):
            seg = int(_nombre(s.get('seg'), 3, 32, 8))
            if seg != 8:
                o['seg'] = seg
        if f == 'sphere':
            lat = int(_nombre(s.get('lat'), 2, 16, 5))
            if lat != 5:
                o['lat'] = lat
        if s.get('miroir'):
            o['miroir'] = True
        if s.get('lien') in ('bras', 'coin'):        # un décor à « relier » (haie, barrière) : vers chaque voisin, ou un quart plein
            o['lien'] = s['lien']
        forme_mouvement(s, o)
        out.append(forme_texture(s, o))
    return out


def glb_propre(v, dossier, nom):
    """« glb » d'un meuble ou d'un décor : un .glb envoyé par la page (bouton « Importer un .glb ») dans <dossier>/<nom>.glb."""
    v = str(v or '').strip()
    if not v:
        return ''
    if v != '%s/%s.glb' % (dossier, nom.replace('@', '-')):
        raise MajErreur('Modèle .glb mal nommé : %s' % v[:60])
    try:
        with open(os.path.join(RACINE, *v.split('/')), 'rb') as f:
            if f.read(4) != b'glTF':
                raise MajErreur('%s n\'est pas un fichier .glb (glTF binaire).' % v)
    except OSError:
        raise MajErreur('Le modèle %s n\'est pas sur le NAS : importez-le d\'abord.' % v)
    return v


def variantes_propres(l, dossier, nom, meuble):
    """« variantes » d'un meuble ou d'un décor (demande de steve, 2026-12-15) : chacune son propre modèle (formes ou .glb) et ses
    propres textures. Meuble : id = un style (noel, asie…), dessiné à la place du modèle de base teinté. Décor : un nom libre ;
    chaque case de la carte prend au hasard le modèle de base ou une variante (decorJSONDessiner de source/decors.h)."""
    if not l:
        return []
    if not isinstance(l, list) or len(l) > 8:
        raise MajErreur('8 variantes au plus.')
    out, vus = [], set()
    for v in l:
        if not isinstance(v, dict):
            raise MajErreur('Variante mal écrite.')
        i = str(v.get('id') or '').strip().lower()
        if meuble and i not in MEUB_STYLES[1:]:
            raise MajErreur('Variante de meuble inconnue : %s (styles : %s).' % (i[:20], ', '.join(MEUB_STYLES[1:])))
        if not meuble and not re.fullmatch(r'[a-z0-9][a-z0-9-]{0,15}', i):
            raise MajErreur('Nom de variante : 1 à 16 lettres sans accent, chiffres ou tirets.')
        if i in vus:
            raise MajErreur('Deux variantes « %s ».' % i)
        vus.add(i)
        glb = glb_propre(v.get('glb'), dossier, '%s-%s' % (nom, i))
        o = {'id': i}
        if v.get('nom'):
            o['nom'] = str(v['nom'])[:40]
        if glb:
            o['glb'] = glb
        o['formes'] = meuble_formes_propres(v.get('formes'), vide=bool(glb))
        out.append(o)
    return out


def _sorte_valide(s):
    s = str(s or '').strip().lower()
    if not re.fullmatch(r'[a-z0-9][a-z0-9-]{1,23}', s) or s.endswith(tuple('-' + x for x in MEUB_STYLES)) or s in ('etabli',):
        raise MajErreur('Identifiant : 2 à 24 lettres sans accent, chiffres ou tirets (pas de fin en -noel, -asie…).')
    return s


def _objets_ecrire(maj, quoi):
    """maj(liste des objets) change la liste ; objets.json est réécrit si elle a changé."""
    l = atelier_lire('objets.json'); o = l['donnees']; avant = json.dumps(o, sort_keys=True)
    maj(o.setdefault('objets', []))
    if json.dumps(o, sort_keys=True) != avant:
        atelier_ecrire('objets.json', o, l['version'], quoi)


def _vendre(ids, oui, quoi):
    l = atelier_lire(MEUB_BOUTIQUE); b = l['donnees']; h = _meub_vendeur(b)
    if not h:
        if oui:
            raise MajErreur('Personne ne vend de meubles dans %s.' % MEUB_BOUTIQUE)
        return
    v = h.setdefault('vend', []); avant = list(v)
    for i in ids:
        if oui and i not in v:
            v.append(i)
        if not oui and i in v:
            v.remove(i)
    if v != avant:
        atelier_ecrire(MEUB_BOUTIQUE, b, l['version'], quoi)


def meuble_ecrire(d):
    with _meub_verrou:
        sorte = str(d.get('sorte', ''))
        f, version = _meub_fichier()
        if d.get('version') and d['version'] != version:
            raise MajErreur('Les meubles ont changé depuis que vous les avez ouverts (autre onglet ?). Rechargez la page.')
        m = next((x for x in f['meubles'] if x.get('sorte') == sorte), None)
        if not m:
            raise MajErreur('Meuble inconnu.')
        m['nom'] = str(d.get('nom') or m.get('nom') or sorte)[:40]
        glb = glb_propre(d.get('glb'), 'meubles3d', sorte)
        formes = meuble_formes_propres(d.get('formes'), vide=bool(glb))
        var = variantes_propres(d.get('variantes'), 'meubles3d', sorte, True)
        m.pop('glb', None); m.pop('formes', None); m.pop('variantes', None)
        if glb:
            m['glb'] = glb
        m['formes'] = formes
        if var:
            m['variantes'] = var
        # les petits objets (pot de fleurs, tasse…) et le plateau d'un meuble où l'on en pose (maison.h : meubleDessus)
        if 'petit' in d:
            if d['petit']:
                m['petit'] = True
            else:
                m.pop('petit', None)
        if 'dessus' in d:
            ds = d['dessus']
            if isinstance(ds, dict) and _nombre(ds.get('places'), 0, 3, 0) >= 1:
                pt = lambda v, dv: [round(_nombre(x, -1, 1, dv[i]), 3) for i, x in enumerate((list(v) + [None, None])[:2])] if isinstance(v, list) else dv
                m['dessus'] = {'haut': round(_nombre(ds.get('haut'), 0, 3, 0.45), 3), 'centre': pt(ds.get('centre'), [0, 0]),
                               'place': pt(ds.get('place'), [0.3, 0.2]), 'places': int(_nombre(ds.get('places'), 1, 3, 3))}
                if m['dessus']['places'] == 3:
                    del m['dessus']['places']
            else:
                m.pop('dessus', None)
        r = atelier_ecrire('meubles3d.json', f, version, 'meuble %s' % sorte)
        objs = {str(o.get('id')): o for o in d.get('objets') or [] if isinstance(o, dict)}

        def maj(liste):
            for o in liste:
                n = objs.get(o.get('id'))
                if n and o.get('type') == 'meuble' and meuble_sorte(o['id']) == sorte:
                    o['nom'] = str(n.get('nom') or o.get('nom'))[:40]
                    o['prix'] = int(_nombre(n.get('prix'), 0, 999999, o.get('prix', 0)))
        _objets_ecrire(maj, 'meuble %s (nom, prix)' % sorte)
        if 'vendu' in d:
            principal = [i for i in objs if i in ('meuble-' + sorte, 'meuble-%s-standard' % sorte)][:1] or list(objs)[:1]
            _vendre(principal if d['vendu'] else list(objs), bool(d['vendu']), 'meuble %s %s' % (sorte, 'en vente' if d['vendu'] else 'retiré de la vente'))
        journal('Admin : meuble %s changé (%d formes)' % (sorte, len(m['formes'])))
        return {'ok': 1, 'version': r['version']}


def meuble_nouveau(d):
    with _meub_verrou:
        sorte = _sorte_valide(d.get('sorte'))
        f, version = _meub_fichier()
        if any(x.get('sorte') == sorte for x in f['meubles']):
            raise MajErreur('Ce meuble existe déjà.')
        oid = 'meuble-' + sorte
        if any(o.get('id') == oid for o in _lj('objets.json', {}).get('objets', [])):
            raise MajErreur('L\'objet %s existe déjà.' % oid)
        nom = str(d.get('nom') or sorte).strip()[:40]
        base = next((x for x in f['meubles'] if x.get('sorte') == d.get('depuis')), None)
        formes = json.loads(json.dumps(base['formes'])) if base else [
            {'forme': 'boite', 'pos': [0, 0.25, 0], 'taille': [0.3, 0.25, 0.3], 'couleur': '#a8743e'}]
        f['meubles'].append({'sorte': sorte, 'nom': nom, 'formes': meuble_formes_propres(formes)})
        atelier_ecrire('meubles3d.json', f, version, '+ meuble %s' % sorte)
        prix = int(_nombre(d.get('prix'), 0, 999999, 500))
        _objets_ecrire(lambda l: l.append({'id': oid, 'nom': nom, 'type': 'meuble', 'prix': prix,
                                           'description': str(d.get('description') or 'Un meuble pour décorer ta maison.')[:120]}), '+ ' + oid)
        if d.get('vendu'):
            _vendre([oid], True, '+ %s en vente' % oid)
        journal('Admin : nouveau meuble %s (%s)' % (sorte, nom))
        return {'ok': 1, 'sorte': sorte}


def meuble_supprimer(d):
    """Retire le meuble : sa recette, ses objets et sa place à la boutique. Ceux déjà posés deviennent des caisses
    (ou gardent le dessin de decors.h s'il en a un), comme les décors des intérieurs qui portent ce nom."""
    with _meub_verrou:
        sorte = str(d.get('sorte', ''))
        f, version = _meub_fichier()
        if not any(x.get('sorte') == sorte for x in f['meubles']):
            raise MajErreur('Meuble inconnu.')
        f['meubles'] = [x for x in f['meubles'] if x.get('sorte') != sorte]
        atelier_ecrire('meubles3d.json', f, version, '− meuble %s' % sorte)
        ids = [o.get('id') for o in _lj('objets.json', {}).get('objets', []) if o.get('type') == 'meuble' and meuble_sorte(o.get('id', '')) == sorte]
        if d.get('objets', True):
            _objets_ecrire(lambda l: l.__setitem__(slice(None), [o for o in l if o.get('id') not in ids]), '− objets du meuble %s' % sorte)
        _vendre(ids, False, '− meuble %s de la boutique' % sorte)
        journal('Admin : meuble %s supprimé (%d objet(s))' % (sorte, len(ids)))
        return {'ok': 1, 'objets': ids}


def meuble_remettre(sorte):
    """Remet la recette d'un meuble comme dans la Release (ses objets ne bougent pas)."""
    with _meub_verrou:
        rel = _meub_release()
        if rel is None or sorte not in rel:
            raise MajErreur('La Release installée n\'a pas ce meuble.')
        f, version = _meub_fichier()
        for i, x in enumerate(f['meubles']):
            if x.get('sorte') == sorte:
                f['meubles'][i] = rel[sorte]
                break
        else:
            f['meubles'].append(rel[sorte])
        atelier_ecrire('meubles3d.json', f, version, 'meuble %s remis comme dans la Release' % sorte)
        return {'ok': 1}



# ---------------------------------------------------------------- les personnages 3D (page d'admin → Personnages 3D, demande de steve 2026-12-14)
# L'apparence du héros : contenu/apparence3d.json, lu par source/apparence.h. Des pièces (coiffures, hauts, bas, chaussures, chapeaux,
# accessoires) en formes simples comme les meubles (+ « jambe » : sur chaque jambe ; couleur « teinte » = la couleur choisie par le joueur),
# et les couleurs proposées pour chaque partie. La page change une pièce avec un aperçu du héros entier, en ajoute, en supprime.
AP_PARTIES = ('peau', 'visage', 'yeux', 'nez', 'joues', 'cheveux', 'barbe', 'haut', 'bas', 'chaussures', 'chapeau', 'accessoire')   # + la pièce « corps » (le corps de base)
AP_JETONS = ('teinte', 'teinte-sombre', 'teinte-claire', 'teinte-vive') + AP_PARTIES
_ap_verrou = threading.Lock()


def _ap_fichier():
    l = atelier_lire('apparence3d.json')
    d = l['donnees'] if isinstance(l['donnees'], dict) else {}
    d.setdefault('pieces', []); d.setdefault('couleurs', {}); d.setdefault('depart', {})
    return d, l['version']


def _ap_release():
    try:
        with zipfile.ZipFile(RELEASE_ZIP) as z:
            return {p.get('id'): p for p in json.loads(z.read('animone3d/contenu/apparence3d.json').decode('utf-8')).get('pieces', [])}
    except (OSError, KeyError, ValueError, zipfile.BadZipFile):
        return None


def apparence_liste():
    d, version = _ap_fichier()
    rel = _ap_release()
    l = [{'id': p.get('id', ''), 'partie': p.get('partie', ''), 'nom': p.get('nom', p.get('id', '')), 'formes': len(p.get('formes') or []),
          'verrou': bool(p.get('verrou')), 'prix': p.get('prix', 0), 'succes': p.get('succes', ''), 'aussi': p.get('aussi', ''), 'saison': p.get('saison', ''),
          'etat': 'ajoute' if rel is not None and p.get('id') not in rel else 'change' if rel is not None and rel[p.get('id')] != p else 'release'}
         for p in d['pieces']]
    succes = [{'id': x.get('id'), 'nom': x.get('nom', '')} for x in (_lj('succes.json', {}) or {}).get('succes', []) if isinstance(x, dict)]
    return {'pieces': l, 'couleurs': d['couleurs'], 'depart': d['depart'], 'parties': AP_PARTIES, 'jetons': AP_JETONS,
            'formes': MEUB_FORMES, 'succes': succes, 'saisons': d.get('saisons') or {}, 'version': version, 'release': rel is not None}


def apparence_piece(pid):
    d, version = _ap_fichier()
    for p in d['pieces']:
        if p.get('id') == pid:
            r = dict(p); r['version'] = version
            return r
    raise MajErreur('Pièce inconnue : %s' % str(pid)[:30])


def apparence_formes_propres(m):
    """Les formes d'une pièce, vérifiées (ce que lit apFormes() de source/apparence.h)."""
    if not isinstance(m, list) or not 1 <= len(m) <= 120:
        raise MajErreur('Il faut entre 1 et 120 formes.')
    out = []
    for s in m:
        if not isinstance(s, dict):
            raise MajErreur('Forme mal écrite.')
        c = str(s.get('couleur', 'teinte'))
        if c not in AP_JETONS and not re.fullmatch(r'#[0-9a-fA-F]{6}', c):
            raise MajErreur('Couleur invalide : %s' % c[:20])
        s = dict(s, couleur='#888888')
        o = meuble_formes_propres([s])[0]
        o['couleur'] = c.lower()
        if s.get('forme') == 'tour':     # une forme tournée (comme celles des Animones) : son profil [[hauteur -1 à 1, rayon], …]
            pr = [[round(_nombre(a[0], -1, 1, 0), 3), round(_nombre(a[1], 0, 2, 0), 3)] for a in s.get('profil') or [] if isinstance(a, list) and len(a) == 2]
            if not 2 <= len(pr) <= 40:
                raise MajErreur('Une forme « tour » demande un profil de 2 à 40 points.')
            o['forme'] = 'tour'; o['profil'] = pr; o['seg'] = int(_nombre(s.get('seg'), 3, 32, 8))
        if o['forme'] == 'sphere':       # (apFormes : 10 x 6 par défaut, pas 8 x 5 comme les meubles : on l'écrit toujours)
            o['seg'] = int(_nombre(s.get('seg'), 3, 32, 10)); o['lat'] = int(_nombre(s.get('lat'), 2, 16, 6))
        if s.get('jambe'):
            o['jambe'] = True
        elif isinstance(s.get('bras'), bool):      # sur un bras (il bouge en marchant) : apSurBras de apparence.h ; sinon deviné par la place
            o['bras'] = s['bras']
        out.append(o)
    return out


def _ap_id_valide(s):
    s = str(s or '').strip().lower()
    if not re.fullmatch(r'[a-z0-9][a-z0-9-]{1,22}', s):
        raise MajErreur('Identifiant : 2 à 23 lettres sans accent, chiffres ou tirets.')
    return s


def _ap_champs(p, d):
    p['nom'] = str(d.get('nom') or p.get('nom') or p['id']).strip()[:39]
    for k, n in (('aussi', 39), ('succes', 27)):
        v = str(d.get(k) or '').strip()[:n]
        if v:
            p[k] = v
        else:
            p.pop(k, None)
    if d.get('verrou'):
        p['verrou'] = True
    else:
        p.pop('verrou', None)
    prix = int(_nombre(d.get('prix'), 0, 999999, 0))
    if prix:
        p['prix'] = prix
    else:
        p.pop('prix', None)
    if 'saison' in d or not prix:            # une tenue de saison : en vente seulement entre les dates de sa saison (« saisons »)
        s = str(d.get('saison') or '')
        if s and prix and re.fullmatch(r'[a-z0-9][a-z0-9-]{1,22}', s):
            p['saison'] = s
        else:
            p.pop('saison', None)


def apparence_ecrire(d):
    with _ap_verrou:
        f, version = _ap_fichier()
        if d.get('version') and d['version'] != version:
            raise MajErreur('Les personnages ont changé depuis que vous les avez ouverts (autre onglet ?). Rechargez la page.')
        p = next((x for x in f['pieces'] if x.get('id') == d.get('id')), None)
        if not p:
            raise MajErreur('Pièce inconnue.')
        _ap_champs(p, d)
        formes = apparence_formes_propres(d.get('formes'))
        p.pop('formes', None); p['formes'] = formes                 # (les formes à la fin, plus lisible)
        r = atelier_ecrire('apparence3d.json', f, version, 'pièce %s' % p['id'])
        journal('Admin : pièce %s changée (%d formes)' % (p['id'], len(formes)))
        return {'ok': 1, 'version': r['version']}


def apparence_nouvelle(d):
    with _ap_verrou:
        pid = _ap_id_valide(d.get('id'))
        f, version = _ap_fichier()
        if any(x.get('id') == pid for x in f['pieces']):
            raise MajErreur('Cette pièce existe déjà.')
        partie = d.get('partie')
        if partie not in AP_PARTIES[1:]:
            raise MajErreur('Partie inconnue.')
        base = next((x for x in f['pieces'] if x.get('id') == d.get('depuis')), None)
        formes = json.loads(json.dumps(base['formes'])) if base else [
            {'forme': 'sphere', 'pos': [0, 1.25, 0], 'taille': [.2, .1, .2], 'couleur': 'teinte'}]
        p = {'id': pid, 'partie': partie}
        _ap_champs(p, d)
        if base and base.get('conseil'):
            p['conseil'] = base['conseil']                  # (la couleur mise à l'essayage)
        if base and base.get('couvre') and base.get('partie') == partie:
            p['couvre'] = base['couvre']                    # (un chapeau couvre les cheveux, un haut la taille du bas)
        p['formes'] = apparence_formes_propres(formes)
        f['pieces'].append(p)
        atelier_ecrire('apparence3d.json', f, version, '+ pièce %s' % pid)
        journal('Admin : nouvelle pièce %s (%s)' % (pid, partie))
        return {'ok': 1, 'id': pid}


def apparence_supprimer(d):
    with _ap_verrou:
        f, version = _ap_fichier()
        pid = str(d.get('id', ''))
        p = next((x for x in f['pieces'] if x.get('id') == pid), None)
        if not p:
            raise MajErreur('Pièce inconnue.')
        if sum(1 for x in f['pieces'] if x.get('partie') == p.get('partie')) <= 1:
            raise MajErreur('C\'est la dernière pièce de cette partie : on la garde.')
        f['pieces'] = [x for x in f['pieces'] if x.get('id') != pid]
        if f['depart'].get(p.get('partie')) == pid:
            f['depart'][p['partie']] = ''
        atelier_ecrire('apparence3d.json', f, version, '− pièce %s' % pid)
        journal('Admin : pièce %s supprimée' % pid)
        return {'ok': 1}


def apparence_remettre(pid):
    with _ap_verrou:
        rel = _ap_release()
        if rel is None or pid not in rel:
            raise MajErreur('La Release installée n\'a pas cette pièce.')
        f, version = _ap_fichier()
        for i, x in enumerate(f['pieces']):
            if x.get('id') == pid:
                f['pieces'][i] = rel[pid]
                break
        else:
            f['pieces'].append(rel[pid])
        atelier_ecrire('apparence3d.json', f, version, 'pièce %s remise comme dans la Release' % pid)
        return {'ok': 1}


def apparence_acces(d):
    """Comment avoir les pièces (page Personnages → « Comment avoir les pièces », demande de steve 2026-12-21) : pour plusieurs pièces d'un coup,
    de base (pas de verrou), à gagner (verrou + médaille « succes » ou couture), en vente (verrou + prix) ; {pieces: {id: {verrou, prix, succes}}}."""
    with _ap_verrou:
        f, version = _ap_fichier()
        if d.get('version') and d['version'] != version:
            raise MajErreur('Les personnages ont changé depuis que vous les avez ouverts (autre onglet ?). Rechargez la page.')
        pieces = d.get('pieces') if isinstance(d.get('pieces'), dict) else {}
        par_id = {x.get('id'): x for x in f['pieces']}
        n = 0
        for pid, v in pieces.items():
            p = par_id.get(pid)
            if not p or p.get('partie') == 'corps' or not isinstance(v, dict):
                continue
            _ap_champs(p, dict(v, nom=p.get('nom'), aussi=p.get('aussi', '')))
            p['formes'] = p.pop('formes', [])                    # (les formes à la fin, plus lisible)
            n += 1
        if not n:
            raise MajErreur('Aucune pièce à changer.')
        r = atelier_ecrire('apparence3d.json', f, version, 'comment avoir %d pièce(s)' % n)
        journal('Admin : comment avoir %d pièce(s) des personnages' % n)
        return {'ok': 1, 'n': n, 'version': r['version']}


def apparence_saisons(d):
    """Les saisons des tenues (page Personnages → « Tenues de saison ») : {saisons: {id: {nom, du, au, etat, remise, texte}}}. « etat » : auto (ses
    dates, « MM-JJ », tous les ans), ouverte (tout de suite) ou fermee. Une saison enlevée : ses pièces sont en vente toute l'année."""
    with _ap_verrou:
        f, version = _ap_fichier()
        if d.get('version') and d['version'] != version:
            raise MajErreur('Les personnages ont changé depuis que vous les avez ouverts (autre onglet ?). Rechargez la page.')
        l, out = d.get('saisons'), {}
        if not isinstance(l, dict) or len(l) > 16:
            raise MajErreur('16 saisons au plus.')
        for sid, v in l.items():
            sid = _ap_id_valide(sid)
            if not isinstance(v, dict):
                raise MajErreur('Saison mal écrite : %s' % sid)
            for k in ('du', 'au'):
                try:
                    datetime.date(2024, *[int(x) for x in re.fullmatch(r'(\d\d)-(\d\d)', str(v.get(k, ''))).groups()])
                except (AttributeError, ValueError):
                    raise MajErreur('Date invalide pour « %s » : %s' % (str(v.get('nom') or sid)[:39], str(v.get(k, ''))[:10]))
            out[sid] = {'nom': str(v.get('nom') or sid).strip()[:39], 'du': v['du'], 'au': v['au'], 'etat': v.get('etat') if v.get('etat') in ('auto', 'ouverte', 'fermee') else 'auto',
                        'remise': int(_nombre(v.get('remise'), 0, 90, 0)), 'texte': str(v.get('texte') or '').strip()[:150]}
        f['saisons'] = out
        for p in f['pieces']:
            if p.get('saison') and p['saison'] not in out:
                p.pop('saison')
        r = atelier_ecrire('apparence3d.json', f, version, 'tenues de saison')
        journal('Admin : tenues de saison (%d saisons)' % len(out))
        return {'ok': 1, 'version': r['version']}


def apparence_couleurs(d):
    """Les couleurs proposées pour chaque partie et les pièces de départ."""
    with _ap_verrou:
        f, version = _ap_fichier()
        if d.get('version') and d['version'] != version:
            raise MajErreur('Les personnages ont changé depuis que vous les avez ouverts (autre onglet ?). Rechargez la page.')
        c = d.get('couleurs') or {}
        out = {}
        for k in AP_PARTIES:
            l = [str(x).lower() for x in (c.get(k) or []) if re.fullmatch(r'#[0-9a-fA-F]{6}', str(x))][:24]
            if not l:
                raise MajErreur('Il faut au moins une couleur pour « %s ».' % k)
            out[k] = l
        f['couleurs'] = out
        ids = {x.get('id'): x.get('partie') for x in f['pieces']}
        dep = d.get('depart') or {}
        for k in AP_PARTIES[1:]:
            v = str(dep.get(k) or '')
            if v and ids.get(v) != k:
                raise MajErreur('Pièce de départ inconnue pour « %s ».' % k)
            f['depart'][k] = v
        r = atelier_ecrire('apparence3d.json', f, version, 'couleurs des personnages')
        journal('Admin : couleurs des personnages changées')
        return {'ok': 1, 'version': r['version']}

# ---------------------------------------------------------------- le Studio IA (page d'admin → Studio IA, demande de steve, 2026-12-17)
def studio_liste():
    """Ce qu'il faut pour écrire les prompts (studio3d.js) : les Animones, les décors et les meubles avec leurs formes ;
    « glb » : le modèle importé (Blender ou une autre IA), s'il y en a un."""
    ani = []
    for i in _lj('animones/liste.json', []):
        j = _lj('animones/%s.json' % i, None)
        if not isinstance(j, dict):
            continue
        ani.append({'id': i, 'nom': j.get('nom', i), 'numero': j.get('numero', 0), 'types': j.get('types') or [], 'description': j.get('description', ''),
                    'echelle': j.get('echelle', 1), 'squelette': j.get('squelette', ''), 'evolution': (j.get('evolution') or {}).get('vers', ''),
                    'formes': j.get('modele') or [], 'glb': 'animones3d/%s.glb' % i if j.get('blender') else ''})
    dec = []
    for x in _lj('decors3d.json', {}).get('decors', []):
        titre = x.get('titre') or x.get('nom', '')
        dec.append({'id': x.get('nom', ''), 'nom': titre.replace(' (bâtiment)', ''), 'batiment': '(bâtiment)' in titre, 'formes': x.get('formes') or [], 'glb': x.get('glb', '')})
    meu = [{'id': m.get('sorte', ''), 'nom': m.get('nom', ''), 'formes': m.get('formes') or [], 'glb': m.get('glb', '')} for m in _lj('meubles3d.json', {}).get('meubles', [])]
    return {'animones': ani, 'decors': dec, 'meubles': meu, 'types': {t.get('id'): t.get('nom') for t in _lj('types.json', {}).get('types', [])},
            'os': _gen_animone3d().FAMILLES}


# ---------------------------------------------------------------- les décors 3D des cartes (page d'admin → Modèles 3D → Décors)
# Arbres, rochers, lanternes… en formes simples dans contenu/decors3d.json (decorJSON de source/decors.h), comme les meubles.
# Un décor = un nom (celui des cartes : « decor » de cartes/<id>.json), « tourner » / « varier » d'une case à l'autre.
def _dec_fichier():
    l = atelier_lire('decors3d.json')
    d = l['donnees'] if isinstance(l['donnees'], dict) else {}
    d.setdefault('decors', [])
    return d, l['version']


def _dec_release():
    try:
        with zipfile.ZipFile(RELEASE_ZIP) as z:
            return {m.get('nom'): m for m in json.loads(z.read('animone3d/contenu/decors3d.json').decode('utf-8')).get('decors', [])}
    except (OSError, KeyError, ValueError, zipfile.BadZipFile):
        return None


def _dec_cartes():
    cartes = {}
    for c in _lj('cartes/liste.json', []):
        cid = c.get('id') if isinstance(c, dict) else c
        cj = _lj('cartes/%s.json' % cid, {})
        for x in (cj.get('decor') or []) + (cj.get('maisons') or []):     # les bâtiments (maisons) aussi
            if isinstance(x, dict) and x.get('type'):
                cartes.setdefault(x['type'], {}).setdefault(cid, 0)
                cartes[x['type']][cid] += 1
    return cartes


def decors_liste():
    d, version = _dec_fichier(); rel = _dec_release(); cartes = _dec_cartes()
    l = [{'nom': x.get('nom', ''), 'titre': x.get('titre') or x.get('nom', ''), 'formes': len(x.get('formes') or []), 'variantes': len(x.get('variantes') or []),
          'cartes': sorted(cartes.get(x.get('nom', '').split('@')[0], {})), 'poses': sum(cartes.get(x.get('nom', '').split('@')[0], {}).values()),
          'etat': 'ajoute' if rel is not None and x.get('nom') not in rel else 'change' if rel is not None and rel[x.get('nom')] != x else 'release'}
         for x in d['decors']]
    return {'decors': l, 'version': version, 'formes': MEUB_FORMES, 'release': rel is not None,
            'sans': sorted(n for n in cartes if not any(x.get('nom') == n for x in d['decors'])
                           and not any(m.get('sorte') == n for m in _lj('meubles3d.json', {}).get('meubles', [])))}


def decor_lire(nom):
    d, version = _dec_fichier()
    for x in d['decors']:
        if x.get('nom') == nom:
            r = dict(x); r['version'] = version
            return r
    raise MajErreur('Décor inconnu : %s' % str(nom)[:30])


def decor_ecrire(d):
    with _meub_verrou:
        nom = str(d.get('nom', ''))
        f, version = _dec_fichier()
        if d.get('version') and d['version'] != version:
            raise MajErreur('Les décors ont changé depuis que vous les avez ouverts (autre onglet ?). Rechargez la page.')
        x = next((e for e in f['decors'] if e.get('nom') == nom), None)
        if not x:
            raise MajErreur('Décor inconnu.')
        glb = glb_propre(d.get('glb'), 'decors3d', nom)
        formes = meuble_formes_propres(d.get('formes'), vide=bool(glb))
        n = {'nom': nom, 'titre': str(d.get('titre') or x.get('titre') or nom)[:40]}
        if glb:
            n['glb'] = glb
        if d.get('tourner'):
            n['tourner'] = True
        if d.get('surleau', x.get('surleau')):
            n['surleau'] = True
        if d.get('aligner', x.get('aligner')):
            n['aligner'] = True
        if d.get('relier', x.get('relier')):       # haie, barrière : reliée à ses voisins (coins, T)
            n['relier'] = True
        if d.get('batiment', x.get('batiment')):   # posé sur 3 x 3 cases (estBatiment de decors.h)
            n['batiment'] = True
        if x.get('seulJSON'):                      # dessiné seulement d'après ce fichier (pas de dessin en C à comparer)
            n['seulJSON'] = True
        if d.get('traversable', x.get('traversable')):      # on passe au travers (sinon on bute contre ses formes)
            n['traversable'] = True
        ens = d.get('enseigne', x.get('enseigne'))          # un bâtiment : où s'accroche son enseigne (interieurs.h : enseignePoser)
        if isinstance(ens, list) and len(ens) == 3:
            n['enseigne'] = _nb3(ens, -3, 4, (0, 1.4, 1.3))
        if x.get('guirlande'):                              # ses bords de toit (guirlandes des fêtes)
            n['guirlande'] = x['guirlande']
        v = round(_nombre(d.get('varier'), 0, 0.5, 0), 3)
        if v:
            n['varier'] = v
        v = d.get('souple', x.get('souple'))            # plie au vent (0 à 1) ; vide : d'après son nom (nature3d.json)
        if v not in (None, ''):
            n['souple'] = round(_nombre(v, 0, 1, 0), 2)
        n['formes'] = formes
        var = variantes_propres(d.get('variantes'), 'decors3d', nom.replace('@', '-'), False)
        if var:
            n['variantes'] = var
        x.clear(); x.update(n)
        r = atelier_ecrire('decors3d.json', f, version, 'décor %s' % nom)
        journal('Admin : décor %s changé (%d formes)' % (nom, len(formes)))
        return {'ok': 1, 'version': r['version']}


def decor_nouveau(d):
    with _meub_verrou:
        nom = str(d.get('nom') or '').strip().lower()
        if not re.fullmatch(r'[a-z0-9][a-z0-9-]{1,22}(@(lucioles|foret))?', nom):
            raise MajErreur('Nom : 2 à 23 lettres sans accent, chiffres ou tirets (c\'est le nom posé dans les cartes), '
                            'puis « @lucioles » ou « @foret » pour une variante.')
        f, version = _dec_fichier()
        if any(x.get('nom') == nom for x in f['decors']):
            raise MajErreur('Ce décor existe déjà.')
        base = next((x for x in f['decors'] if x.get('nom') == d.get('depuis')), None)
        x = {'nom': nom, 'titre': str(d.get('titre') or nom).strip()[:40]}
        if base:
            for k in ('tourner', 'varier', 'surleau', 'aligner', 'traversable', 'relier', 'batiment', 'enseigne', 'guirlande'):
                if base.get(k):
                    x[k] = base[k]
            if x.get('batiment'):
                x['seulJSON'] = True         # rien en C derrière ce nouveau bâtiment
            if 'souple' in base:
                x['souple'] = base['souple']
        x['formes'] = meuble_formes_propres(json.loads(json.dumps(base['formes'])) if base else
                                            [{'forme': 'sphere', 'pos': [0, 0.25, 0], 'taille': [0.3, 0.25, 0.3], 'couleur': '#5aa83c'}])
        f['decors'].append(x)
        atelier_ecrire('decors3d.json', f, version, '+ décor %s' % nom)
        journal('Admin : nouveau décor %s' % nom)
        return {'ok': 1, 'nom': nom}


def decor_supprimer(nom):
    """Retire ses formes : dans les cartes, il reprend son dessin écrit dans le jeu (ou la forme de repli : rocher, touffe)."""
    with _meub_verrou:
        f, version = _dec_fichier()
        if not any(x.get('nom') == nom for x in f['decors']):
            raise MajErreur('Décor inconnu.')
        f['decors'] = [x for x in f['decors'] if x.get('nom') != nom]
        atelier_ecrire('decors3d.json', f, version, '− décor %s' % nom)
        journal('Admin : décor %s supprimé' % nom)
        return {'ok': 1}


def decor_remettre(nom):
    with _meub_verrou:
        rel = _dec_release()
        if rel is None or nom not in rel:
            raise MajErreur('La Release installée n\'a pas ce décor.')
        f, version = _dec_fichier()
        for i, x in enumerate(f['decors']):
            if x.get('nom') == nom:
                f['decors'][i] = rel[nom]
                break
        else:
            f['decors'].append(rel[nom])
        atelier_ecrire('decors3d.json', f, version, 'décor %s remis comme dans la Release' % nom)
        return {'ok': 1}


# ---------------------------------------------------------------- l'atelier 3D (http://<nas>:8886/atelier, choix de steve : réécrit pour la 3D)
# Les pages sont dans atelier3d/ (à côté de ce serveur) ; on y entre avec le mot de passe de la page d'admin.
# Chaque fichier de contenu changé ici est gardé d'abord dans donnees/historique/ (20 versions par fichier),
# et, comme tout fichier changé sur le NAS, une nouvelle Release ne l'écrase pas.
ATELIER_DIR = os.path.join(APP_DIR, 'atelier3d')
HISTO_GARDE = 20


def _histo_dossier(rel):
    return os.path.join(DONNEES, 'historique', *rel.split('/'))


def atelier_lire(rel):
    rel, p = chemin_contenu(rel)
    try:
        data = open(p, 'rb').read()
    except OSError:
        raise MajErreur('Fichier introuvable : %s' % rel)
    return {'chemin': rel, 'version': hashlib.sha1(data).hexdigest()[:12], 'donnees': json.loads(data.decode('utf-8')) if rel.endswith('.json') else None}


def atelier_ecrire(rel, donnees, version=None, quoi=''):
    """Écrit un fichier JSON du contenu (en gardant l'ancien dans l'historique). version : celle qu'on a lue (sinon conflit)."""
    rel, p = chemin_contenu(rel)
    if not rel.endswith('.json'):
        raise MajErreur('Seuls les fichiers JSON se changent ici.')
    ancien = b''
    if os.path.exists(p):
        ancien = open(p, 'rb').read()
        if version and hashlib.sha1(ancien).hexdigest()[:12] != version:
            raise MajErreur('Ce fichier a changé depuis que vous l\'avez ouvert (autre onglet ?). Rechargez la page.')
    data = json.dumps(donnees, ensure_ascii=False, indent=1).encode('utf-8')
    if ancien:
        d = _histo_dossier(rel); os.makedirs(d, exist_ok=True)
        with open(os.path.join(d, '%d.json' % int(time.time() * 1000)), 'wb') as f:
            f.write(ancien)
        vieux = sorted(os.listdir(d))
        for v in vieux[:-HISTO_GARDE]:
            try:
                os.remove(os.path.join(d, v))
            except OSError:
                pass
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p + '.tmp', 'wb') as f:
        f.write(data)
    os.replace(p + '.tmp', p)
    journal('Atelier : %s %s' % (rel, quoi or 'changé'))
    return {'ok': 1, 'version': hashlib.sha1(data).hexdigest()[:12]}


def atelier_historique(rel):
    rel, _ = chemin_contenu(rel); d = _histo_dossier(rel)
    try:
        l = sorted((f for f in os.listdir(d) if f.endswith('.json')), reverse=True)
    except OSError:
        l = []
    return {'versions': [{'t': int(f[:-5]) // 1000, 'id': f[:-5], 'taille': os.path.getsize(os.path.join(d, f))} for f in l]}


def atelier_restaurer(rel, vid):
    rel, _ = chemin_contenu(rel)
    if not re.fullmatch(r'\d{10,16}', str(vid)):
        raise MajErreur('Version inconnue.')
    try:
        donnees = json.load(open(os.path.join(_histo_dossier(rel), '%s.json' % vid), encoding='utf-8'))
    except (OSError, ValueError):
        raise MajErreur('Version introuvable.')
    return atelier_ecrire(rel, donnees, quoi='remis comme le %s' % time.strftime('%d/%m %H:%M', time.localtime(int(vid) // 1000)))


def atelier_index():
    """Ce que l'atelier propose dans ses listes : ids des Animones, attaques, objets, cartes, types…"""
    def lj(rel, defaut):
        try:
            return json.load(open(os.path.join(RACINE, *rel.split('/')), encoding='utf-8'))
        except (OSError, ValueError):
            return defaut
    anim = []
    for i in lj('animones/liste.json', []):
        j = lj('animones/%s.json' % i, {})
        anim.append({'id': i, 'nom': j.get('nom', i), 'numero': j.get('numero', 0), 'types': j.get('types', [])})
    obj = lj('objets.json', {}).get('objets', [])
    return {'animones': anim, 'attaques': [{'id': a.get('id'), 'nom': a.get('nom'), 'type': a.get('type')} for a in lj('attaques.json', [])],
            'objets': [{'id': o.get('id'), 'nom': o.get('nom'), 'type': o.get('type')} for o in obj],
            'cartes': [c if isinstance(c, dict) else {'id': c} for c in lj('cartes/liste.json', [])],
            'types': [t.get('id') if isinstance(t, dict) else t for t in lj('types.json', {}).get('types', [])],
            'typesCouleurs': {t.get('id'): t.get('couleur') for t in lj('types.json', {}).get('types', []) if isinstance(t, dict)},
            'quetes': [q.get('id') for f in ('quetes.json', 'quetes3d.json') for q in lj(f, {}).get('quetes', [])],
            'decors': sorted({x.get('type') for c in lj('cartes/liste.json', []) for x in lj('cartes/%s.json' % (c.get('id') if isinstance(c, dict) else c), {}).get('decor', []) if x.get('type')}
                             | {x.get('nom') for x in lj('decors3d.json', {}).get('decors', []) if x.get('nom') and not x.get('batiment')}),
            'enseignes': sorted(str(x['nom'])[9:] for x in lj('decors3d.json', {}).get('decors', []) if str(x.get('nom', '')).startswith('enseigne-')),
            'maisons': sorted({x.get('type') for c in lj('cartes/liste.json', []) for x in lj('cartes/%s.json' % (c.get('id') if isinstance(c, dict) else c), {}).get('maisons', []) if x.get('type')}
                              | {x.get('nom') for x in lj('decors3d.json', {}).get('decors', []) if x.get('batiment') and x.get('nom')}),
            'fichiers': sorted(r for r in fichiers() if r.endswith('.json') and '/' not in r)}


_modules = {}


def atelier_module(nom):
    """atelier3d/fiches.py (les enregistrements des pages reprises de l'atelier d'Animone 2D), atelier3d/convertir2d.py (les sauvegardes)"""
    if nom not in _modules:
        import importlib.util
        sp = importlib.util.spec_from_file_location('atelier_' + nom, os.path.join(ATELIER_DIR, nom + '.py'))
        m = importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
        if hasattr(m, 'brancher'):
            m.brancher(globals())
        _modules[nom] = m
    return _modules[nom]


def _nas2d(adresse, route, d=None):
    """Demande au serveur d'Animone 2D (l'adresse tapée dans l'atelier) : la liste de ses parties, ou une partie avec son code"""
    import urllib.request
    a = str(adresse or '').strip().rstrip('/')
    a = a if re.match(r'https?://', a) else 'http://' + a
    if not re.fullmatch(r'https?://[A-Za-z0-9.\-]+(:[0-9]{1,5})?', a):
        raise MajErreur('Adresse du serveur d\'Animone 2D : par exemple 192.168.1.20:8095.')
    try:
        with urllib.request.urlopen(urllib.request.Request(a + route, data=json.dumps(d or {}).encode(), headers={'Content-Type': 'application/json'}, method='POST'), timeout=15) as r:
            j = json.loads(r.read(64 << 20).decode('utf-8'))
    except (OSError, ValueError):
        raise MajErreur('Le serveur d\'Animone 2D ne répond pas à cette adresse.')
    if not isinstance(j, dict) or j.get('erreur'):
        raise MajErreur(str((j or {}).get('erreur') if isinstance(j, dict) else 'Réponse inattendue.')[:200])
    return j


def atelier_import2d(quoi, d):
    """Une partie d'Animone 2D -> une partie d'Animone 3D (atelier3d/convertir2d.py). Depuis un fichier (texte) ou le NAS d'Animone 2D
    (adresse, id, code). « voir » : le bilan et la sauvegarde convertie ; « creer » : la partie en ligne, sur ce NAS."""
    m = atelier_module('convertir2d')
    if quoi == 'liste':
        return {'parties': [{'id': str(p.get('id', '')), 'nom': str(p.get('nom', '')), 'resume': str(p.get('resume', '')), 'enligne': bool(p.get('enligne'))}
                            for p in _nas2d(d.get('adresse'), '/api/parties').get('parties', []) if isinstance(p, dict)]}
    try:
        if d.get('texte') is not None:
            s, nom = m.lire2d(str(d['texte']))
        else:
            s, nom = m.lire2d(_nas2d(d.get('adresse'), '/api/parties/ouvrir', {'id': str(d.get('id', '')), 'code': str(d.get('code', ''))}))
        partie, bilan = m.convertir(s, m.Contenu(RACINE))
    except m.Pas2D as e:
        raise MajErreur(str(e))
    if quoi == 'voir':
        return {'nom': nom, 'bilan': bilan, 'partie': partie}
    if quoi != 'creer':
        raise MajErreur('introuvable')
    with _jeu_verrou:
        try:
            nom, code = _nom_propre(d.get('nom') or nom), _code_propre(d.get('nouveau_code'))
        except JeuErreur as e:
            raise MajErreur(str(e))
        ps = parties_toutes()
        if any(v.get('nom', '').lower() == nom.lower() for v in ps.values()):
            raise MajErreur('Une partie « %s » existe déjà dans Animone 3D : choisis un autre nom.' % nom)
        if len(ps) >= 200:
            raise MajErreur('Il y a déjà trop de parties sur le NAS.')
        pid, sel = secrets.token_hex(4), secrets.token_hex(16)
        partie_ecrire(pid, {'nom': nom, 'sel': sel, 'hache': _code_hache(code, sel), 'cree': time.time(), 'vu': time.time(), 'partie': partie})
        journal('Atelier : partie de %s importée d\'Animone 2D' % nom)
    return {'ok': 1, 'id': pid, 'nom': nom, 'bilan': bilan}


# ---------------------------------------------------------------- l'assistant de contenu (proposition 15 de steve, 2026-12-21)
# On décrit une quête, un dresseur, un habitant, un objet ou une attaque en une phrase ; l'assistant prépare la fiche JSON
# (avec deux exemples du contenu et les listes d'ids valables), l'atelier la montre, on la corrige puis « Ajouter » l'écrit
# en brouillon. Avec une clé API Claude (réglée dans l'atelier, gardée sur le NAS dans donnees/assistant.json), le NAS
# demande à Claude ; sans clé, l'atelier donne le texte à coller dans n'importe quelle IA, puis on colle sa réponse.
ASSISTANT_MODELE = 'claude-opus-5-5'
ASSISTANT_SORTES = {
    'quete': ('quetes.json', 'quetes', 'une quête du jeu (objectif, étapes avec drapeaux et cartes, récompenses)'),
    'objet': ('objets.json', 'objets', 'un objet du jeu (type, prix, effet, description)'),
    'attaque': ('attaques.json', None, 'une attaque d\'Animone (type, puissance, précision, effet visuel « anim »)'),
    'dresseur': ('cartes/route-1.json', 'habitants', 'un dresseur posé sur une carte (« dresseur »: true, répliques, équipe « animone:niveau, … », argent, phrases de défaite)'),
    'habitant': ('cartes/bourg-trefle.json', 'habitants', 'un habitant qui parle (nom, couleurs, répliques ; sans combat)'),
}


def _assistant_cfg():
    try:
        with open(os.path.join(DONNEES, 'assistant.json'), encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def _assistant_exemples(sorte):
    fichier, cle, _ = ASSISTANT_SORTES[sorte]
    j = _lj(fichier, [])
    l = (j.get(cle) if isinstance(j, dict) else j) or []
    if sorte == 'dresseur':
        l = [h for h in l if isinstance(h, dict) and h.get('dresseur')]
    elif sorte == 'habitant':
        l = [h for h in l if isinstance(h, dict) and not h.get('dresseur') and h.get('texte')]
    return [x for x in l if isinstance(x, dict)][1:3] or l[:2]


def assistant_prompt(sorte, demande):
    if sorte not in ASSISTANT_SORTES:
        raise MajErreur('Sorte inconnue.')
    demande = str(demande or '').strip()[:1500]
    if not demande:
        raise MajErreur('Décrivez en une phrase ce que vous voulez.')
    idx = atelier_index()
    ids = lambda k, n=600: ', '.join(str(x.get('id', x) if isinstance(x, dict) else x) for x in (idx.get(k) or [])[:n])
    ex = '\n'.join(json.dumps(x, ensure_ascii=False) for x in _assistant_exemples(sorte))
    return ('Tu aides à écrire le contenu d\'Animone 3D, un jeu de créatures (les Animones) pour enfants, en français. '
            'Écris %s, au même format JSON que ces exemples du jeu :\n%s\n\n'
            'Ids valables (n\'en invente pas d\'autres) :\n- Animones : %s\n- objets : %s\n- attaques : %s\n- cartes : %s\n- types : %s\n\n'
            'Ce que veut l\'auteur : %s\n\n'
            'Réponds par un seul objet JSON (sans texte autour, sans ```), avec un « id » nouveau en minuscules et tirets '
            '(sauf pour un habitant ou un dresseur : pas d\'id, le jeu le donne). Textes courts, gentils, en français.') % (
        ASSISTANT_SORTES[sorte][2], ex, ids('animones'), ids('objets'), ids('attaques'), ids('cartes'), ids('types'), demande)


def _json_de(texte):
    """Le premier objet JSON d'une réponse (avec ou sans ``` autour)."""
    t = str(texte or '')
    a = t.find('{')
    while a >= 0:
        try:
            o, _ = json.JSONDecoder().raw_decode(t[a:])
            if isinstance(o, dict):
                return o
        except ValueError:
            pass
        a = t.find('{', a + 1)
    raise MajErreur('La réponse ne contient pas d\'objet JSON.')


def assistant_verifier(sorte, fiche):
    """Ce qui cloche dans une fiche : des ids inconnus, un id déjà pris."""
    idx = atelier_index(); soucis = []
    connus = {k: {str(x.get('id', x) if isinstance(x, dict) else x) for x in (idx.get(k) or [])} for k in ('animones', 'objets', 'attaques', 'cartes')}
    fichier, cle, _ = ASSISTANT_SORTES[sorte]
    if sorte in ('quete', 'objet', 'attaque'):
        if not re.fullmatch(r'[a-z0-9-]{2,40}', str(fiche.get('id', ''))):
            soucis.append('Il faut un « id » en minuscules et tirets.')
        j = _lj(fichier, []); l = (j.get(cle) if isinstance(j, dict) else j) or []
        if any(isinstance(x, dict) and x.get('id') == fiche.get('id') for x in l):
            soucis.append('L\'id « %s » existe déjà.' % fiche.get('id'))
    def voir(v, k=None):
        if isinstance(v, dict):
            for kk, vv in v.items():
                voir(vv, kk)
        elif isinstance(v, list):
            for vv in v:
                voir(vv, k)
        elif isinstance(v, str) and k in ('carte',) and v not in connus['cartes']:
            soucis.append('Carte inconnue : %s' % v)
        elif isinstance(v, str) and k in ('objet', 'recompenseObjet') and v not in connus['objets']:
            soucis.append('Objet inconnu : %s' % v)
    voir(fiche)
    eq = fiche.get('equipe')
    if isinstance(eq, str):
        for m in eq.split(','):
            a = m.split(':')[0].strip()
            if a and a not in connus['animones']:
                soucis.append('Animone inconnu dans l\'équipe : %s' % a)
    return soucis


def assistant_api(d):
    act = d.get('action', 'etat'); cfg = _assistant_cfg()
    if act == 'etat':
        return {'cle': bool(cfg.get('cle')), 'modele': cfg.get('modele') or ASSISTANT_MODELE,
                'sortes': {k: v[2] for k, v in ASSISTANT_SORTES.items()}}
    if act == 'cle':                      # la clé API (gardée sur le NAS, jamais renvoyée)
        cfg['cle'] = str(d.get('cle', '')).strip()[:300]
        os.makedirs(DONNEES, exist_ok=True)
        with open(os.path.join(DONNEES, 'assistant.json') + '.tmp', 'w', encoding='utf-8') as f:
            json.dump(cfg, f)
        os.replace(os.path.join(DONNEES, 'assistant.json') + '.tmp', os.path.join(DONNEES, 'assistant.json'))
        journal('Assistant : clé API %s' % ('enregistrée' if cfg['cle'] else 'effacée'))
        return {'ok': 1, 'cle': bool(cfg['cle'])}
    sorte = d.get('sorte')
    if act == 'prompt':
        return {'prompt': assistant_prompt(sorte, d.get('demande'))}
    if act == 'lire':                     # la réponse d'une IA, collée à la main
        f = _json_de(d.get('texte'))
        return {'fiche': f, 'soucis': assistant_verifier(sorte, f)}
    if act == 'generer':
        if not cfg.get('cle'):
            raise MajErreur('Pas de clé API : copiez le texte dans une IA, ou réglez la clé plus bas.')
        corps = {'model': cfg.get('modele') or ASSISTANT_MODELE, 'max_tokens': 16000, 'output_config': {'effort': 'low'},
                 'messages': [{'role': 'user', 'content': assistant_prompt(sorte, d.get('demande'))}]}
        req = urllib.request.Request('https://api.anthropic.com/v1/messages', data=json.dumps(corps).encode('utf-8'), method='POST',
                                     headers={'content-type': 'application/json', 'x-api-key': cfg['cle'], 'anthropic-version': '2026-10-21'})
        try:
            with urllib.request.urlopen(req, timeout=300) as r:
                rep = json.loads(r.read().decode('utf-8'))
        except urllib.error.HTTPError as e:
            try:
                msg = json.loads(e.read().decode('utf-8')).get('error', {}).get('message', '')
            except ValueError:
                msg = ''
            raise MajErreur('L\'API a répondu %d%s' % (e.code, ' : ' + msg if msg else ''))
        except OSError as e:
            raise MajErreur('Pas de réponse de l\'API (%s). Le NAS a-t-il accès à Internet ?' % e)
        if rep.get('stop_reason') == 'refusal':
            raise MajErreur('L\'IA a refusé cette demande : reformulez-la.')
        texte = ''.join(b.get('text', '') for b in rep.get('content', []) if b.get('type') == 'text')
        f = _json_de(texte)
        return {'fiche': f, 'soucis': assistant_verifier(sorte, f)}
    if act == 'ajouter':                  # la fiche va dans son fichier (en brouillon : à publier)
        f = d.get('fiche')
        if not isinstance(f, dict):
            raise MajErreur('Fiche vide.')
        fichier, cle, _ = ASSISTANT_SORTES[sorte]
        if sorte in ('dresseur', 'habitant'):
            fichier = 'cartes/%s.json' % re.sub(r'[^a-z0-9-]', '', str(d.get('carte', '')))
            if not os.path.exists(os.path.join(RACINE, *fichier.split('/'))):
                raise MajErreur('Choisissez la carte où le poser.')
            f['x'] = float(_nombre(d.get('x'), 0, 200, 5)); f['y'] = float(_nombre(d.get('y'), 0, 200, 5))
        lu = atelier_lire(fichier); j = lu['donnees']
        l = j.setdefault(cle, []) if cle else j
        if sorte in ('dresseur', 'habitant'):
            f['id'] = max([h.get('id', 0) for h in l if isinstance(h, dict) and isinstance(h.get('id'), int)] + [0]) + 1
        elif any(isinstance(x, dict) and x.get('id') == f.get('id') for x in l):
            raise MajErreur('L\'id « %s » existe déjà.' % f.get('id'))
        l.append(f)
        atelier_ecrire(fichier, j, lu['version'], 'assistant : %s' % (f.get('nom') or f.get('id')))
        return {'ok': 1, 'fichier': fichier}
    raise MajErreur('introuvable')


def atelier_api(quoi, d):
    if quoi.startswith('fiches/'):  # les pages reprises d'Animone 2D (fiches*.js)
        with _jeu_verrou:
            return atelier_module('fiches').api(quoi[7:], d)
    if quoi.startswith('import2d/'):
        return atelier_import2d(quoi[9:], d)
    if quoi == 'index':
        return atelier_index()
    if quoi == 'lire':
        return atelier_lire(d.get('chemin'))
    if quoi == 'ecrire':
        return atelier_ecrire(d.get('chemin'), d.get('donnees'), d.get('version'), str(d.get('quoi', ''))[:80])
    if quoi == 'historique':
        return atelier_historique(d.get('chemin'))
    if quoi == 'restaurer':
        return atelier_restaurer(d.get('chemin'), d.get('id'))
    if quoi == 'version_texte':    # le texte d'une ancienne version et celui d'aujourd'hui (fenêtre Versions : « Différence »)
        rel, p = chemin_contenu(d.get('chemin')); vid = str(d.get('id', ''))
        if not re.fullmatch(r'\d{10,16}', vid):
            raise MajErreur('Version inconnue.')
        try:
            ancien = open(os.path.join(_histo_dossier(rel), vid + '.json'), encoding='utf-8').read()
        except OSError:
            raise MajErreur('Version introuvable.')
        try:
            ici = open(p, encoding='utf-8').read()
        except OSError:
            ici = ''
        return {'ancien': ancien, 'ici': ici}
    if quoi == 'hier':             # « Revenir à hier » : la dernière version d'avant aujourd'hui (0 h)
        rel, _ = chemin_contenu(d.get('chemin'))
        minuit = time.mktime(datetime.date.today().timetuple())
        l = [v for v in atelier_historique(rel)['versions'] if v['t'] < minuit]
        if not l:
            raise MajErreur('Pas de version d\'avant aujourd\'hui pour ce fichier.')
        return atelier_restaurer(rel, l[0]['id'])
    if quoi == 'release':          # « remettre comme dans la Release »
        contenu_restaurer(d.get('chemin')); return {'ok': 1}
    if quoi == 'habitants':        # la page Habitants : leur apparence (pnj3d.json)
        return atelier_habitants()
    if quoi == 'carte_nouvelle':
        return carte_nouvelle(d)
    if quoi == 'animone_nouveau':
        return animone_nouveau(d)
    if quoi == 'tout':             # le résumé du contenu (Équilibre, Carte du monde, Schéma des quêtes, recherche)
        return atelier_tout()
    if quoi == 'verifier':         # Vérifier le contenu (et ses corrections sûres)
        if d.get('corriger'):
            return atelier_corriger(str(d['corriger']))
        return {'soucis': contenu_verifier()}
    if quoi == 'afaire':           # le tableau de bord
        return atelier_afaire()
    if quoi == 'historiques':      # les derniers changements, tous fichiers confondus
        return atelier_historiques()
    if quoi == 'sons':             # musiques, bruitages et cris de l'atelier
        return atelier_sons(d)
    if quoi == 'assistant':        # l'assistant de contenu (une phrase -> une fiche JSON)
        return assistant_api(d)
    raise MajErreur('introuvable')


# ---------------------------------------------------------------- l'atelier 3D : ce que l'atelier d'Animone 2D avait en plus
# (demande de steve, 2026-12-17 : « reprends les fonctions manquantes de l'atelier d'Animone 2D »)
# Le résumé du contenu, la vérification (avec des corrections sûres), le tableau de bord « À faire », l'historique de tous
# les fichiers et les sons. Pages : serveur/atelier3d/outils.js, monde.js, equilibre.js, sons.js.
def _carte_ids():
    return [c.get('id') if isinstance(c, dict) else c for c in (_lj('cartes/liste.json', []) or [])]


def _objet_cle(v):
    """« objet:3 » ou « objet » -> « objet » (rien pour un nombre ou un texte vide)"""
    k = str(v or '').split(':')[0].strip()
    return '' if not k or k.isdigit() else k


def _liste_objets(txt):
    """« a:1, b:2 » ou ["a:1", …] -> ["a", "b"]"""
    l = txt if isinstance(txt, list) else str(txt or '').split(',')
    return [k for k in (_objet_cle(x) for x in l) if k]


def _equipe(txt):
    out = []
    for x in str(txt or '').split(','):
        e, _, n = x.strip().partition(':')
        if e.strip():
            out.append({'espece': e.strip(), 'niveau': int(_nombre(n, 1, 100, 5)) if n.strip() else 5})
    return out


def _repl_liens(repl, qui, liens):
    """qui pose quel drapeau, donne / finit quelle quête, dans les répliques d'un habitant (même format qu'Animone 2D)"""
    if isinstance(repl, str):
        try:
            repl = json.loads(repl)
        except ValueError:
            repl = []
    def actions(acts):
        for a in acts or []:
            if not isinstance(a, dict):
                continue
            t = a.get('type')
            if t == 'drapeau' and a.get('drapeau'):
                liens.append(dict(qui, sorte='drap', cle=a['drapeau']))
            elif t == 'combat' and a.get('drapeau'):
                liens.append(dict(qui, sorte='drap', cle=a['drapeau'], comment='en le battant'))
            elif t == 'quete' and a.get('quete'):
                liens.append(dict(qui, sorte='donne', cle=a['quete']))
            elif t == 'finir' and a.get('quete'):
                liens.append(dict(qui, sorte='finit', cle=a['quete']))
    for r in repl if isinstance(repl, list) else []:
        if isinstance(r, dict):
            actions(r.get('actions'))
            for rp in r.get('reponses') or []:
                if isinstance(rp, dict):
                    actions(rp.get('actions'))


def _carte_resume(cid, j):
    passages = [{'x': p.get('x', 0), 'y': p.get('y', 0), 'vers': p.get('carte', ''), 'vx': p.get('vx', 0), 'vy': p.get('vy', 0)}
                for p in j.get('passages') or [] if isinstance(p, dict)]
    dres, liens = [], []
    for h in j.get('habitants') or []:
        if not isinstance(h, dict):
            continue
        qui = {'nom': h.get('nom') or 'un habitant', 'carte': j.get('nom', cid)}
        if h.get('dresseur') and h.get('equipe'):
            dres.append({'nom': h.get('nom', 'Dresseur'), 'equipe': h.get('equipe', ''), 'revanche': h.get('revanche', '')})
        if h.get('drapeau') and (h.get('dresseur') or h.get('interrupteur') or h.get('plaque') or h.get('gardien') or h.get('objet') or h.get('obstacle')):
            liens.append(dict(qui, sorte='drap', cle=h['drapeau'], comment='en le battant' if h.get('dresseur') or h.get('gardien') else ''))
        _repl_liens(h.get('repliques'), qui, liens)
    return {'id': cid, 'nom': j.get('nom', cid), 'interieur': bool(j.get('interieur')), 'largeur': j.get('largeur', 0), 'hauteur': j.get('hauteur', 0),
            'passages': passages, 'rencontres': [r for r in j.get('rencontres') or [] if isinstance(r, dict)], 'dresseurs': dres, 'liens': liens}


def atelier_tout():
    """Tout ce que les pages de calcul lisent d'un coup : Animones (sans leur modèle 3D), attaques, types, cartes résumées."""
    anim = []
    for i in _lj('animones/liste.json', []) or []:
        j = _lj('animones/%s.json' % i, None)
        if isinstance(j, dict):
            anim.append({k: j.get(k) for k in ('id', 'nom', 'numero', 'types', 'stats', 'talent', 'attaques', 'evolution', 'evolutions', 'capture')})
    t = _lj('types.json', {}) or {}
    return {'animones': anim, 'attaques': _lj('attaques.json', []) or [], 'types': t.get('types', []), 'table': t.get('table', {}),
            'objets': (_lj('objets.json', {}) or {}).get('objets', []), 'quetes': (_lj('quetes.json', {}) or {}).get('quetes', []),
            'jeu': _lj('jeu.json', {}) or {}, 'badges': (_lj('badges.json', {}) or {}).get('badges', []), 'monde': _lj('monde.json', {}) or {},
            'cartes': [_carte_resume(c, _lj('cartes/%s.json' % c, {}) or {}) for c in _carte_ids()]}


def _verifier_quetes3d(souci, cartes, objets, especes, qids):
    """Les quêtes 3D (quetes3d.json) : ce qu'elles citent existe, et ceux à qui l'on parle sont bien sur leur carte."""
    Q = _lj('quetes3d.json', {}) or {}
    if not isinstance(Q, dict):
        return
    o = 'quetes3d'; neuves = [q for q in Q.get('quetes') or [] if isinstance(q, dict)]; ids = set(qids) | {q.get('id') for q in neuves}
    decors = {d.get('nom') for d in (_lj('decors3d.json', {}) or {}).get('decors', []) if isinstance(d, dict)}
    variantes = {v.get('id') for v in (_lj('variantes_rares.json', {}) or {}).get('variantes', []) if isinstance(v, dict)}
    acteurs = [a for a in Q.get('acteurs') or [] if isinstance(a, dict)]
    gens = {(c, h.get('nom')) for c, j in cartes.items() for h in j.get('habitants') or [] if isinstance(h, dict)} | {(a.get('carte'), a.get('nom')) for a in acteurs}
    for a in acteurs:
        if a.get('carte') not in cartes:
            souci(1, "Quêtes 3D : la carte « %s » de %s n'existe pas." % (a.get('carte'), a.get('nom')), o)
    for a in Q.get('acces') or []:
        for k in ('carte', 'vers'):
            if a.get(k) not in cartes:
                souci(1, "Quêtes 3D : une porte cite la carte « %s », qui n'existe pas." % a.get(k), o)
        if a.get('decor') not in decors:
            souci(1, "Quêtes 3D : la porte vers « %s » cite le modèle « %s », qui n'existe pas." % (a.get('vers'), a.get('decor')), o)
    for c in Q.get('chapitres') or []:
        if c.get('quete') not in ids:
            souci(1, "Quêtes 3D : le chapitre « %s » attend la quête « %s », qui n'existe pas." % (c.get('titre'), c.get('quete')), o)
    vus = set()
    for q in neuves:
        i = q.get('id') or ''
        if not i or len(i) > 28 or i in vus or i in qids:
            souci(1, "Quêtes 3D : l'identifiant « %s » est vide, déjà pris ou trop long (28 lettres)." % i, o)
        vus.add(i)
        d = q.get('donneur') or {}
        if q.get('actif') is not False and (d.get('carte'), d.get('qui')) not in gens:
            souci(1, "Quête 3D %s : personne ne la propose (« %s » n'est pas sur la carte « %s »)." % (q.get('nom', i), d.get('qui', ''), d.get('carte', '')), o)
        if not q.get('debut'):
            souci(0, "Quête 3D %s : il manque la phrase qui la propose." % q.get('nom', i), o)
    for i in Q.get('ameliorations') or {}:
        if i not in qids:
            souci(0, "Quêtes 3D : la quête enrichie « %s » n'existe plus dans Animone 2D." % i, o)
    for q in neuves + [dict(a, id=i) for i, a in (Q.get('ameliorations') or {}).items() if isinstance(a, dict)]:
        nom = q.get('nom') or q.get('id')
        if q.get('apres') and q['apres'] not in ids:
            souci(1, "Quête 3D %s : elle vient après « %s », qui n'existe pas." % (nom, q['apres']), o)
        r = q.get('recompense') or {}
        for x in list(r.get('objets') or []) + ([r['objet']] if r.get('objet') else []):
            if _objet_cle(x) not in objets:
                souci(1, "Quête 3D %s : la récompense « %s » n'est pas un objet." % (nom, x), o)
        for n, e in enumerate([dict(r['animone'], type='recompense')] if r.get('animone') else []):
            if e.get('espece') not in especes:
                souci(1, "Quête 3D %s : l'Animone offert « %s » n'existe pas." % (nom, e.get('espece')), o)
        if not q.get('etapes') and q in neuves:
            souci(1, "Quête 3D %s : elle n'a aucune étape." % nom, o)
        for n, e in enumerate(q.get('etapes') or []):
            ou = "Quête 3D %s, étape %d : " % (nom, n + 1); t = e.get('type')
            if e.get('carte') and e['carte'] not in cartes:
                souci(1, ou + "la carte « %s » n'existe pas." % e['carte'], o)
            elif t == 'parler' and (e.get('carte'), e.get('qui')) not in gens:
                souci(1, ou + "« %s » n'est pas sur la carte « %s »." % (e.get('qui', ''), e.get('carte', '')), o)
            if t == 'parler' and e.get('reponses') and not any(x.get('bon') for x in e['reponses']):
                souci(1, ou + "aucune réponse n'est la bonne : on resterait bloqué.", o)
            if t in ('chercher', 'aller') and not e.get('carte'):
                souci(1, ou + "il faut dire sur quelle carte.", o)
            if t == 'faire' and not e.get('quoi'):
                souci(1, ou + "il faut dire quoi faire.", o)
            for k in ('objet',) if t == 'objet' else ():
                if e.get(k) not in objets:
                    souci(1, ou + "l'objet « %s » n'existe pas." % e.get(k), o)
            for k in ('donne', 'prendre'):
                if isinstance(e.get(k), str) and e[k] and _objet_cle(e[k]) not in objets:
                    souci(1, ou + "l'objet « %s » n'existe pas." % e[k], o)
            for x in ([e['espece']] if e.get('espece') else []) + [p.split(':')[0].strip() for p in str(e.get('equipe') or '').split(',') if p.strip()]:
                if x not in especes:
                    souci(1, ou + "l'Animone « %s » n'existe pas." % x, o)
            av = str(e.get('avec') or '')
            if av and not av.startswith(('type:', 'variante:')) and av not in especes:
                souci(1, ou + "« %s » (avec un Animone) n'existe pas." % av, o)
            if e.get('variante') and e['variante'] != 'toutes' and e['variante'] not in variantes:
                souci(1, ou + "la couleur « %s » n'existe pas." % e['variante'], o)
            if e.get('modele') and e['modele'] not in decors:
                souci(1, ou + "le modèle « %s » n'existe pas." % e['modele'], o)


def contenu_verifier():
    """Les soucis du contenu (comme « Vérifier le contenu » d'Animone 2D, pour les fichiers de la 3D) :
    {grave, texte, onglet, corriger?, correction?} ; « corriger » = une correction sûre (atelier_corriger)."""
    s = []
    def souci(grave, texte, onglet, corriger='', correction=''):
        x = {'grave': grave, 'texte': texte, 'onglet': onglet}
        if corriger:
            x['corriger'], x['correction'] = corriger, correction
        s.append(x)
    for rel in fichiers():
        if rel.endswith('.json') and rel != 'manifest.json':
            try:
                with open(os.path.join(RACINE, *rel.split('/')), encoding='utf-8') as f:
                    json.load(f)
            except (OSError, ValueError) as e:
                souci(1, "%s : ce n'est pas du JSON valide (%s)." % (rel, str(e)[:80]), 'fichiers')
    for t in _sons3d_verifier():
        souci(0, t, 'ambiances')
    T = _lj('types.json', {}) or {}
    types = {x.get('id') if isinstance(x, dict) else x for x in T.get('types', [])}
    attaques = {a.get('id') for a in _lj('attaques.json', []) or [] if isinstance(a, dict)}
    objets = {o.get('id') for o in (_lj('objets.json', {}) or {}).get('objets', [])}
    quetes = (_lj('quetes.json', {}) or {}).get('quetes', [])
    qids = {q.get('id') for q in quetes}
    liste_a = _lj('animones/liste.json', []) or []
    anim = {}
    for i in liste_a:
        j = _lj('animones/%s.json' % i, None)
        if j is None:
            souci(1, "Animones : « %s » est dans la liste, mais son fichier animones/%s.json manque." % (i, i), 'animones')
        else:
            anim[i] = j
    sans = [o.get('nom', o.get('id')) for o in (_lj('objets.json', {}) or {}).get('objets', []) if o.get('type') not in ('meuble', 'faune')
            and not os.path.exists(os.path.join(RACINE, 'icones', '%s.png' % o.get('id')))]
    if sans:                      # (le jeu montre l'icône de leur type en attendant)
        souci(0, "%d objet(s) sans icône : %s%s. Atelier → Icônes les dessine." % (len(sans), ', '.join(sans[:6]), '…' if len(sans) > 6 else ''), 'nas-icones')
    especes = set(anim)
    for a in _lj('attaques.json', []) or []:
        if isinstance(a, dict) and a.get('type') not in types:
            souci(1, "Attaque « %s » : le type « %s » n'existe pas." % (a.get('nom', a.get('id')), a.get('type')), 'attaques')
    for i, j in anim.items():
        nom = j.get('nom', i)
        for t in j.get('types') or []:
            if t not in types:
                souci(1, "Animone %s : le type « %s » n'existe pas." % (nom, t), 'animones')
        for a in j.get('attaques') or []:
            if isinstance(a, dict) and a.get('id') not in attaques:
                souci(1, "Animone %s : l'attaque « %s » n'existe pas." % (nom, a.get('id')), 'animones')
        ev = j.get('evolution')
        if isinstance(ev, dict) and ev.get('vers') and ev['vers'] not in especes:
            souci(1, "Animone %s : il évolue en « %s », qui n'existe pas." % (nom, ev['vers']), 'animones')
        if not any(isinstance(a, dict) and (a.get('niveau') or 0) <= 1 for a in j.get('attaques') or []):
            souci(0, "Animone %s : il ne connaît aucune attaque au niveau 1." % nom, 'animones')
        if not os.path.exists(os.path.join(RACINE, 'animones3d', i + '.glb')):
            souci(0, "Animone %s : pas de modèle 3D (.glb) : le jeu le dessine avec ses formes simples." % nom, 'modeles')
    # les cartes
    cids = _carte_ids(); cartes = {}
    for c in cids:
        j = _lj('cartes/%s.json' % c, None)
        if j is None:
            souci(1, "Cartes : « %s » est dans cartes/liste.json, mais son fichier manque." % c, 'cartes', 'liste:' + c, 'La retirer de la liste des cartes')
        else:
            cartes[c] = j
    for c, j in cartes.items():
        nom = j.get('nom', c); L, H = j.get('largeur', 0), j.get('hauteur', 0)
        for p in j.get('passages') or []:
            if not isinstance(p, dict):
                continue
            v = p.get('carte', '')
            if v.startswith('tour-etage-'):       # les étages de la tour sont écrits par le jeu (tour.h)
                continue
            if v not in cartes:
                souci(1, "Carte %s : le passage en (%s, %s) mène à « %s », qui n'existe pas." % (nom, p.get('x'), p.get('y'), v), 'cartes')
                continue
            if not (0 <= p.get('x', -1) < L and 0 <= p.get('y', -1) < H):
                souci(1, "Carte %s : le passage vers %s est hors de la carte (%s, %s)." % (nom, cartes[v].get('nom', v), p.get('x'), p.get('y')), 'cartes')
            vx, vy, w = p.get('vx', 0), p.get('vy', 0), cartes[v]
            if vx >= 0 and not (0 <= vx < w.get('largeur', 0) and 0 <= vy < w.get('hauteur', 0)):
                souci(1, "Carte %s : le passage vers %s arrive hors de la carte (%s, %s)." % (nom, w.get('nom', v), vx, vy), 'cartes')
        for r in j.get('rencontres') or []:
            if isinstance(r, dict) and r.get('animone') not in especes:
                souci(1, "Carte %s : la rencontre « %s » n'est pas un Animone." % (nom, r.get('animone')), 'cartes',
                      'renc:%s:%s' % (c, r.get('animone')), 'Retirer cette rencontre de la carte')
        for e in j.get('promeneurs') or []:
            if e not in especes:
                souci(0, "Carte %s : le promeneur « %s » n'est pas un Animone." % (nom, e), 'cartes')
        for h in j.get('habitants') or []:
            if not isinstance(h, dict):
                continue
            qui = '%s (%s)' % (h.get('nom', 'un habitant'), nom)
            for m in _equipe(h.get('equipe')) + _equipe(h.get('revanche')):
                if m['espece'] not in especes:
                    souci(1, "Dresseur %s : « %s » n'est pas un Animone." % (qui, m['espece']), 'cartes')
            if h.get('animone') and isinstance(h['animone'], str) and _objet_cle(h['animone']) not in especes:
                souci(1, "%s : l'Animone « %s » n'existe pas." % (qui, h['animone']), 'cartes')
            for k in ('donne', 'coffre', 'arbuste', 'objet'):
                o = h.get(k)
                if isinstance(o, str) and _objet_cle(o) and _objet_cle(o) not in objets and _objet_cle(o) != 'argent':
                    souci(0, "%s : « %s » (%s) n'est pas un objet connu." % (qui, o, k), 'cartes')
            repl = h.get('repliques')
            if isinstance(repl, str):
                try:
                    repl = json.loads(repl)
                except ValueError:
                    souci(1, "%s : ses répliques ne sont pas du JSON valide." % qui, 'cartes'); repl = []
            acts = []
            for r in repl if isinstance(repl, list) else []:
                if isinstance(r, dict):
                    acts += r.get('actions') or []
                    for rp in r.get('reponses') or []:
                        if isinstance(rp, dict):
                            acts += rp.get('actions') or []
                    si = r.get('si')
                    if isinstance(si, dict) and si.get('type') == 'quete' and si.get('quete') not in qids:
                        souci(1, "%s : une réplique attend la quête « %s », qui n'existe pas." % (qui, si.get('quete')), 'cartes')
            for a in acts:
                if isinstance(a, dict) and a.get('type') in ('quete', 'finir') and a.get('quete') not in qids:
                    souci(1, "%s : sa réplique parle de la quête « %s », qui n'existe pas." % (qui, a.get('quete')), 'cartes')
                if isinstance(a, dict) and a.get('type') == 'donner' and _objet_cle(a.get('objet')) and _objet_cle(a.get('objet')) not in objets:
                    souci(1, "%s : il donne « %s », qui n'est pas un objet." % (qui, a.get('objet')), 'cartes')
    # qui pose les drapeaux des quêtes, qui les donne
    liens = []
    for c, j in cartes.items():
        liens += _carte_resume(c, j)['liens']
    poses = {l['cle'] for l in liens if l['sorte'] == 'drap'}; donnees = {l['cle'] for l in liens if l['sorte'] == 'donne'}
    for q in quetes:
        nom = q.get('nom', q.get('id')); manque = []
        for e in (q.get('etapes') or [q.get('objectif') or {}]):
            t = e.get('type', 'drapeau')
            if t == 'objet' and e.get('objet') not in objets:
                souci(1, "Quête %s : l'objet à rapporter « %s » n'existe pas." % (nom, e.get('objet')), 'quetes')
            elif t == 'attraper' and e.get('espece') not in especes:
                souci(1, "Quête %s : l'Animone à attraper « %s » n'existe pas." % (nom, e.get('espece')), 'quetes')
            elif t == 'drapeau' and e.get('drapeau') and e['drapeau'] not in poses:
                manque.append(e['drapeau'])
        if manque:
            souci(0, "Quête %s : personne ne pose %s (habitant, dresseur, levier…) : à voir dans le schéma des quêtes." % (
                nom, ('le drapeau « %s »' % manque[0]) if len(manque) == 1 else '%d de ses drapeaux (%s…)' % (len(manque), ', '.join(manque[:3]))), 'schema')
        ro = _objet_cle((q.get('recompense') or {}).get('objet'))
        if ro and ro not in objets:
            souci(1, "Quête %s : la récompense « %s » n'est pas un objet." % (nom, ro), 'quetes')
        if q.get('apres') and q['apres'] not in qids:
            souci(1, "Quête %s : elle vient après « %s », qui n'existe pas." % (nom, q['apres']), 'quetes')
        if q.get('id') not in donnees and not q.get('auto'):
            souci(0, "Quête %s : aucun habitant ne la donne (action « quete » d'une réplique)." % nom, 'schema')
    _verifier_quetes3d(souci, cartes, objets, especes, qids)
    # la carte du monde, le départ, les autres fichiers
    mo = _lj('monde.json', {}) or {}
    for z in mo.get('zones', []):
        c = z.get('carte', '')
        if c not in cartes:
            souci(1 if not z.get('parent') else 0, "Carte du monde : la zone « %s » n'a pas de carte." % c, 'monde', 'zone:' + c, 'Retirer la zone de la carte du monde')
        if z.get('parent') and z['parent'] not in cartes:
            souci(0, "Carte du monde : la zone « %s » est rangée dans « %s », qui n'existe pas." % (c, z['parent']), 'monde')
    dehors = [c for c, j in cartes.items() if not j.get('interieur')]
    sans = [c for c in dehors if not any(z.get('carte') == c for z in mo.get('zones', []))]
    if sans:
        souci(0, "Carte du monde : %d carte(s) dehors n'y sont pas (%s)." % (len(sans), ', '.join(sans[:6])), 'monde')
    dep = (_lj('jeu.json', {}) or {}).get('depart', {})
    if dep.get('carte') and dep['carte'] not in cartes:
        souci(1, "Départ : la carte « %s » n'existe pas." % dep['carte'], 'jeu')
    for e in dep.get('animones', []):
        if e not in especes:
            souci(1, "Départ : l'Animone « %s » n'existe pas." % e, 'jeu')
    for p in (_lj('production.json', {}) or {}).get('producteurs', []):
        if p.get('espece') not in especes:
            souci(0, "Ranch : « %s » n'est pas un Animone." % p.get('espece'), 'production')
        if _objet_cle(p.get('donne')) not in objets:
            souci(1, "Ranch : %s produit « %s », qui n'est pas un objet." % (p.get('espece'), p.get('donne')), 'production')
    for r in (_lj('recettes.json', {}) or {}).get('recettes', []):
        for o in _liste_objets(r.get('ingredients')) + _liste_objets(r.get('donne')):
            if o not in objets:
                souci(1, "Recette %s : « %s » n'est pas un objet." % (r.get('id'), o), 'competences')
    F = _lj('ferme3d.json', {}) or {}          # la ferme (source/ferme.h)
    fo = [(p, k, 'plante') for p in F.get('plantes') or [] for k in ('graine', 'recolte', 'aussi')] + [(p, k, 'arbre') for p in (F.get('verger') or {}).get('arbres') or [] for k in ('plant', 'fruit')] + \
         [(p, 'donne', 'animal') for p in (F.get('elevage') or {}).get('animaux') or []] + [(p, 'graine', 'graine rare') for p in F.get('grainesRares') or []] + \
         [(F.get('ruches') or {}, 'objet', 'ruche'), (F.get('elevage') or {}, 'nourriture', 'mangeoire')] + [(p, 'objet', 'prix du concours') for p in (F.get('concours') or {}).get('prix') or []]
    for p, k, quoi in fo:
        if isinstance(p, dict) and p.get(k) and p[k] not in objets:
            souci(1, "Ferme, %s %s : « %s » n'est pas un objet." % (quoi, p.get('nom', p.get('id', '')), p[k]), 'ferme')
    for r in (F.get('aides') or {}).get('roles') or []:
        if isinstance(r, dict) and r.get('type') not in types:
            souci(1, "Ferme, aidants : le type « %s » n'existe pas." % r.get('type'), 'ferme')
    MU = _lj('musee3d.json', {}) or {}         # la pêche, les insectes et le musée (source/faune.h, musee.h)
    modeles = {x.get('nom') for x in (_lj('decors3d.json', {}) or {}).get('decors', [])}
    for e in MU.get('especes') or []:
        qui = 'Musée, %s : ' % e.get('nom', e.get('id'))
        if e.get('id') not in objets:
            souci(1, qui + "il n'y a pas d'objet « %s »." % e.get('id'), 'musee')
        if e.get('modele') not in modeles:
            souci(1, qui + "le modèle « %s » n'existe pas." % e.get('modele'), 'musee')
        if not (e.get('eaux') if e.get('sorte') == 'poisson' else e.get('milieux')):
            souci(1, qui + "on ne le trouve nulle part (aucune eau, aucune carte cochée).", 'musee')
        if [h for h in e.get('heures') or [] if not isinstance(h, list) or len(h) != 2 or h[0] == h[1]]:
            souci(1, qui + 'ses heures ne vont pas (début et fin pareils).', 'musee')
    for p in MU.get('paliers') or []:
        if p.get('objet') and p['objet'] not in objets:
            souci(1, "Musée, cadeau à %s espèces : « %s » n'est pas un objet." % (p.get('nombre'), p['objet']), 'musee')
    if MU and not os.path.exists(os.path.join(RACINE, 'cartes', '%s.json' % (MU.get('musee') or {}).get('carte'))):
        souci(1, "Musée : la carte « %s » n'existe pas." % (MU.get('musee') or {}).get('carte'), 'musee')
    for p in (_lj('jardin.json', {}) or {}).get('plantes', []):
        for k in ('graine', 'recolte'):
            if p.get(k) and p[k] not in objets:
                souci(1, "Jardin %s : %s « %s » n'est pas un objet." % (p.get('nom', p.get('id')), k, p[k]), 'jardin')
    for b in (_lj('boutiques.json', {}) or {}).get('parBadges', []):
        for o in _liste_objets(b.get('objets')):
            if o not in objets:
                souci(1, "Boutiques (%s badge(s)) : « %s » n'est pas un objet." % (b.get('badges'), o), 'boutiques')
    decors = {x.get('nom') for x in (_lj('decors3d.json', {}) or {}).get('decors', [])}
    for x in (_lj('saisons3d.json', {}) or {}).get('saisons', []):              # le décor de saison (saisons3d.h)
        nom = x.get('nom', x.get('id'))
        for c in ('du', 'au'):
            if not re.fullmatch(r'(0[1-9]|1[0-2])-(0[1-9]|[12]\d|3[01])', str(x.get(c, ''))):
                souci(1, "Décor de saison « %s » : la date « %s » n'est pas valide (mois-jour)." % (nom, x.get(c, '')), 'saisons')
        pq = x.get('paques')                                                    # ses jours autour du dimanche de Pâques
        if pq is not None and not (isinstance(pq, list) and len(pq) == 2 and all(isinstance(v, int) for v in pq) and -80 <= pq[0] <= pq[1] <= 200):
            souci(1, "Décor de saison « %s » : ses jours autour de Pâques ne sont pas valides." % nom, 'saisons')
        fac = x.get('facades') or {}
        for t in list(fac.get('devant') or []) + ([fac['toit']] if fac.get('toit') else []):
            if t not in decors:
                souci(0, "Décor de saison « %s » : le décor « %s » (devant les bâtiments) n'est pas dans Modèles 3D → Décors." % (nom, t), 'saisons')
        for m in ('sol', 'neige', 'parterre'):
            for k in ('texture', 'tasTexture'):
                t = (x.get(m) or {}).get(k)
                if t and not os.path.exists(os.path.join(RACINE, 'textures', '%s.png' % t)):
                    souci(0, "Décor de saison « %s » : la texture « %s » n'existe pas." % (nom, t), 'saisons')
        for d in x.get('decors') or []:
            if not os.path.exists(os.path.join(RACINE, 'cartes', '%s.json' % d.get('carte'))):
                souci(0, "Décor de saison « %s » : la carte « %s » n'existe pas." % (nom, d.get('carte')), 'saisons')
            if d.get('type') not in decors:
                souci(0, "Décor de saison « %s » : le décor « %s » n'est pas dans Modèles 3D → Décors." % (nom, d.get('type')), 'saisons')
    ar = _lj('arcade3d.json', {}) or {}                                         # la salle d'arcade (arcade.h)
    for x in ar.get('jeux', []):
        nom = x.get('nom', x.get('id')); pl = x.get('paliers') or []
        if len(pl) != 3 or not all(isinstance(v, (int, float)) for v in pl) or not 0 < pl[0] < pl[1] < pl[2]:
            souci(0, "Salle d'arcade, %s : il faut trois paliers de médailles, du plus petit au plus grand." % nom, 'arcade')
        for o in list(x.get('prix') or []) + list(x.get('lots') or []):
            if str(o).split(':')[0].strip() not in objets:
                souci(1, "Salle d'arcade, %s : « %s » n'est pas un objet." % (nom, o), 'arcade')
        if x.get('borne') and x['borne'] not in decors:
            souci(0, "Salle d'arcade, %s : la borne « %s » n'est pas dans Modèles 3D → Décors." % (nom, x['borne']), 'arcade')
    for b in (ar.get('bornes') or {}).get('defaut') or []:
        if b not in decors:
            souci(0, "Salle d'arcade : la borne « %s » n'est pas dans Modèles 3D → Décors." % b, 'arcade')
    jx = _lj('jeux3d.json', {}) or {}; n0 = 'Place des Jeux'                   # la Place des Jeux (jeux3d.h)
    def _jx(k):
        return jx.get(k) if isinstance(jx.get(k), dict) else {}
    tenues = {p.get('id') for p in (_lj('apparence3d.json', {}) or {}).get('pieces', [])}
    ou = [(_jx(k).get('nom', k), _jx(k).get('carte')) for k in ('course', 'peche', 'cuisine', 'danse')] + [('entrée', _jx('entree').get('carte')), ('entrée', _jx('entree').get('vers'))] + [('cache-cache', c) for c in _jx('cache').get('cartes') or []]
    for nom, c in ou if jx else ():
        if c not in cartes:
            souci(1, "%s (%s) : la carte « %s » n'existe pas." % (n0, nom, c), 'jeux3d')
    for e in (_jx('course').get('coureurs') or []) + (_jx('cache').get('animones') or []) + [p.get('animone') for p in _jx('peche').get('poissons') or []]:
        if e not in especes:
            souci(1, "%s : l'Animone « %s » n'existe pas." % (n0, e), 'jeux3d')
    for l in _jx('echoppe').get('lots') or []:
        if l.get('objet') and l['objet'] not in objets:
            souci(1, "%s, échoppe : « %s » n'est pas un objet." % (n0, l['objet']), 'jeux3d')
        if l.get('tenue') and l['tenue'] not in tenues:
            souci(1, "%s, échoppe : la tenue « %s » n'existe pas." % (n0, l['tenue']), 'jeux3d')
    for k in ('course', 'peche', 'cuisine', 'cache', 'danse'):
        for p in _jx(k).get('prix') or []:
            if _objet_cle(p) not in objets:
                souci(1, "%s, prix de la semaine (%s) : « %s » n'est pas un objet." % (n0, _jx(k).get('nom', k), p), 'jeux3d')
    sais = {x.get('id') for x in (_lj('saisons3d.json', {}) or {}).get('saisons', [])}
    for x in (_lj('evenements3d.json', {}) or {}).get('evenements') or []:      # les événements en ligne (evenements3d.h)
        n1 = "Événement « %s »" % x.get('nom', x.get('id'))
        if x.get('saison') and x['saison'] not in sais:
            souci(1, "%s : la saison « %s » n'est pas dans Décor de saison." % (n1, x['saison']), 'evenements')
        for c in () if x.get('saison') else ('du', 'au'):
            if not re.fullmatch(r'(0[1-9]|1[0-2])-(0[1-9]|[12]\d|3[01])', str(x.get(c, ''))):
                souci(1, "%s : la date « %s » n'est pas valide (mois-jour)." % (n1, x.get(c, '')), 'evenements')
        for c in list(x.get('cartes') or []) + [(x.get('hote') or {}).get('carte')]:
            if c and c not in cartes:
                souci(1, "%s : la carte « %s » n'existe pas." % (n1, c), 'evenements')
        for m in list(x.get('modeles') or []) + [x.get('dore')]:
            if m and m not in decors:
                souci(1, "%s : « %s » n'est pas dans Modèles 3D → Décors." % (n1, m), 'evenements')
        lots = list(x.get('paliers') or []) + list(x.get('echoppe') or [])
        for o in [x.get('monnaie')] + [l.get('objet') for l in lots] + [str(o).split(':')[0] for o in x.get('panier') or []] + [o for v in x.get('village') or [] for o in (v.get('objets') or {})]:
            if o and o not in objets:
                souci(1, "%s : « %s » n'est pas un objet." % (n1, o), 'evenements')
        for l in lots:
            if l.get('tenue') and l['tenue'] not in tenues:
                souci(1, "%s : la tenue « %s » n'existe pas." % (n1, l['tenue']), 'evenements')
    ing = {i.get('id') for i in _jx('cuisine').get('ingredients') or []}
    for r in _jx('cuisine').get('recettes') or []:
        for i in r.get('dans') or []:
            if i not in ing:
                souci(1, "%s, recette « %s » : l'ingrédient « %s » n'existe pas." % (n0, r.get('nom'), i), 'jeux3d')
    if jx and len((_jx('course').get('circuit') or {}).get('points') or []) < 4:
        souci(1, "%s : le circuit a besoin d'au moins 4 points." % n0, 'jeux3d')
    tr = _lj('transports.json', {}) or {}; n0 = 'Transports'                    # monture, barque, petit train (transports.h)
    def _tr(k):
        return tr.get(k) if isinstance(tr.get(k), dict) else {}
    mo, ba, tn, ac = _tr('monture'), _tr('barque'), _tr('train'), _tr('acces')
    for e in (mo.get('aussi') or []) + (mo.get('jamais') or []) + [x.get('animone') for x in mo.get('reglages') or []]:
        if e not in especes:
            souci(1, "%s, monture : l'Animone « %s » n'existe pas." % (n0, e), 'transports')
    for x in mo.get('selles') or []:
        if x.get('modele') not in decors:
            souci(1, "%s, selle « %s » : son modèle « %s » n'est pas dans Modèles 3D → Décors." % (n0, x.get('nom'), x.get('modele')), 'transports')
    lignes = {x.get('id'): x for x in tn.get('lignes') or []}
    for x in lignes.values():
        if x.get('paysage') not in cartes:
            souci(1, "%s, ligne « %s » : la carte du trajet « %s » n'existe pas." % (n0, x.get('nom'), x.get('paysage')), 'transports')
    for x in tn.get('gares') or []:
        c = _lj('cartes/%s.json' % x.get('carte'), None) if x.get('carte') in cartes else None
        if not c:
            souci(1, "%s : la carte « %s » d'une gare n'existe pas." % (n0, x.get('carte')), 'transports'); continue
        if x.get('ligne') not in lignes:
            souci(1, "%s, gare de %s : la ligne « %s » n'existe pas." % (n0, c.get('nom'), x.get('ligne')), 'transports')
        larg = max(6, min(12, int(x.get('largeur') or 7))); x0 = max(1, min(int(c.get('largeur') or 0) - 1 - larg, int(x.get('x') or 0)))
        if [q for q in c.get('passages') or [] if q.get('y') == 0 and x0 <= q.get('x', -1) < x0 + larg]:
            souci(1, "%s, gare de %s : un passage est sur le quai, la gare n'apparaîtra pas." % (n0, c.get('nom')), 'transports')
        elif [q for q in c.get('maisons') or [] if q.get('y', 9) <= 1 and x0 <= q.get('x', -9) + 1 and q.get('x', -9) - 1 < x0 + larg]:
            souci(1, "%s, gare de %s : une maison est sur le quai." % (n0, c.get('nom')), 'transports')
    for x in ba.get('lieux') or []:
        c = _lj('cartes/%s.json' % x.get('carte'), None) if x.get('carte') in cartes else None
        sol = (c or {}).get('sol') or []; bx, by = int(x.get('x') or 0), int(x.get('y') or 0)
        if not c:
            souci(1, "%s, barque : la carte « %s » n'existe pas." % (n0, x.get('carte')), 'transports')
        elif not (0 <= by < len(sol) and 0 <= bx < len(sol[by]) and sol[by][bx] == '~'):
            souci(1, "%s, barque de %s : elle n'est pas dans l'eau." % (n0, c.get('nom')), 'transports')
    for k in ('carte', 'vers'):
        if ac and ac.get(k) not in cartes:
            souci(1, "%s, le sentier du Grand Lac : la carte « %s » n'existe pas." % (n0, ac.get(k)), 'transports')
    return sorted(s, key=lambda x: -x['grave'])


def atelier_corriger(k):
    """Une correction sûre proposée par contenu_verifier."""
    if k.startswith('zone:'):
        l = atelier_lire('monde.json'); m = l['donnees']
        m['zones'] = [z for z in m.get('zones', []) if z.get('carte') != k[5:]]
        atelier_ecrire('monde.json', m, l['version'], '− zone %s (Vérifier)' % k[5:])
        return {'ok': 1, 'message': 'Zone retirée de la carte du monde.'}
    if k.startswith('liste:'):
        l = atelier_lire('cartes/liste.json')
        atelier_ecrire('cartes/liste.json', [c for c in l['donnees'] if (c.get('id') if isinstance(c, dict) else c) != k[6:]], l['version'], '− %s (Vérifier)' % k[6:])
        return {'ok': 1, 'message': 'Carte retirée de la liste.'}
    if k.startswith('renc:'):
        _, c, e = k.split(':', 2)
        l = atelier_lire('cartes/%s.json' % c); m = l['donnees']
        m['rencontres'] = [r for r in m.get('rencontres') or [] if r.get('animone') != e]
        atelier_ecrire('cartes/%s.json' % c, m, l['version'], '− rencontre %s (Vérifier)' % e)
        return {'ok': 1, 'message': 'Rencontre retirée.'}
    raise MajErreur('Correction inconnue.')


def atelier_afaire():
    """Le tableau de bord : ce qui attend (soucis graves, plantages récents, nouvelle Release)."""
    l = []
    graves = [x for x in contenu_verifier() if x['grave']]
    if graves:
        l.append({'texte': '%d souci(s) dans le contenu, dont : %s' % (len(graves), graves[0]['texte']), 'onglet': 'verifier', 'bouton': 'Vérifier'})
    with _jeu_verrou:
        pl = [p for p in sante_etat().get('plantages', []) if p.get('t', 0) > time.time() - 7 * 86400]
    if pl:
        l.append({'texte': '%d plantage(s) du jeu ces 7 derniers jours.' % len(pl), 'onglet': 'sante', 'bouton': 'Voir'})
    r = maj_reglages(); der = _maj.get('derniere') or {}
    if der.get('n', 0) > r.get('installee', 0):
        l.append({'texte': 'Une nouvelle Release est prête : %s.' % der.get('tag', ''), 'onglet': 'maj', 'bouton': 'Mettre à jour'})
    return {'afaire': l}


def atelier_historiques():
    """Les 150 derniers changements de l'atelier et de l'admin (fichiers gardés dans donnees/historique/)."""
    base = os.path.join(DONNEES, 'historique'); l = []
    for d, _, noms in os.walk(base):
        rel = os.path.relpath(d, base).replace(os.sep, '/')
        if rel.startswith('parties'):
            continue
        for n in noms:
            if re.fullmatch(r'\d{10,16}\.json', n):
                l.append({'chemin': rel, 'id': n[:-5], 't': int(n[:-5]) // 1000, 'taille': os.path.getsize(os.path.join(d, n))})
    l.sort(key=lambda x: -int(x['id']))
    return {'versions': l[:150], 'journal': [{'t': t, 'm': m} for t, m in list(_journal)[-150:]][::-1]}


# les moments de la musique et les bruitages que le jeu sait remplacer (source/audio.h : sonsCharger, SONS_NOMS)
EMPLACEMENTS_MUSIQUE = {'titre': "L'écran titre", 'village': 'Les villages', 'route': 'Les routes', 'bois': 'Les bois et les grottes',
                        'combat': 'Les combats', 'victoire': 'La victoire et la capture', 'nuit': 'La nuit (dehors)',
                        'brume': 'Les routes des Terres de Brumefer', 'archipel': "Les routes et les plages de l'Archipel"}
BRUITAGES = {'ok': 'Valider', 'retour': 'Retour', 'deplacer': 'Se déplacer dans un menu', 'texte': 'Les lettres qui défilent',
             'coup': 'Un coup en combat', 'rate': 'Une attaque ratée', 'stat': 'Une statistique qui change', 'soin': 'Un soin',
             'ko': 'Un K.O.', 'lancer': 'Lancer une Bulle', 'bulle': 'La Bulle qui bouge', 'pop': 'La Bulle qui éclate',
             'capture': 'Une capture', 'niveau': 'Un niveau gagné', 'evolution': 'Une évolution', 'herbe': 'Marcher dans les herbes',
             'rencontre': 'Une rencontre', 'porte': 'Une porte', 'objet': 'Un objet reçu', 'fuite': 'La fuite',
             'duel-poser': 'Duel : poser une carte', 'duel-pioche': 'Duel : piocher', 'duel-attaque': 'Duel : une attaque',
             'duel-super': 'Duel : super efficace', 'duel-sort': 'Duel : un sort', 'duel-victoire': 'Duel : victoire',
             'duel-defaite': 'Duel : défaite', 'duel-booster': 'Duel : ouvrir un booster', 'duel-rare': 'Duel : une carte rare',
             'duel-brillante': 'Duel : une carte brillante', 'duel-ouvrir': 'Duel : déchirer le sachet', 'duel-classeur': 'Duel : une édition complète',
             'pas': 'Les pas', 'eau': "Nager (l'eau qui clapote)", 'coffre': 'Ouvrir un coffre', 'menu': 'Ouvrir le menu',
             'achat': 'Acheter en boutique', 'quete': 'Une quête réussie', 'succes': 'Une médaille gagnée', 'feu': 'Un feu de cheminée qui crépite (tout près)'}
MAX_SON = 6 * 1024 * 1024


def _sons3d_verifier():
    """Les soucis de sons3d.json (atelier → Ambiances et musiques) : musique, son, lieu ou saison qui n'existe pas."""
    S = _lj('sons3d.json', {}) or {}; s = []
    fs = set(fichiers()); bruits = S.get('bruits') or {}; lieux = {x.get('id') for x in S.get('lieux') or [] if isinstance(x, dict)}
    saisons = {x.get('id') for x in (_lj('saisons3d.json', {}) or {}).get('saisons', [])}
    existe = lambda b: b in bruits and any('sons/%s%s.%s' % (p, b, e) in fs for p in ('', 'perso/') for e in ('ogg', 'wav'))
    for k, m in (S.get('moments') or {}).items():
        if m and 'musiques/%s.ogg' % m not in fs:
            s.append('Ambiances : la musique « %s » (%s) n\'existe pas.' % (m, k))
    for quoi in ('musiques', 'ambiances'):
        for x in S.get(quoi) or []:
            nom = x.get('nom', '?')
            if quoi == 'musiques' and 'musiques/%s.ogg' % x.get('musique') not in fs:
                s.append('Ambiances, règle « %s » : la musique « %s » n\'existe pas.' % (nom, x.get('musique')))
            for b in ([x['boucle']] if x.get('boucle') else []) + list(x.get('sons') or []):
                if not existe(b):
                    s.append('Ambiances, « %s » : le son « %s » n\'existe pas.' % (nom, b))
            for l in x.get('lieux') or []:
                if l not in lieux:
                    s.append('Ambiances, « %s » : le lieu « %s » n\'existe pas.' % (nom, l))
            for l in x.get('saisons') or []:
                if l not in saisons:
                    s.append('Ambiances, « %s » : la saison « %s » n\'existe pas.' % (nom, l))
    return s


def atelier_sons(d):
    """Les sons de l'atelier : liste, envoi (data: URL, .ogg ou .wav), suppression."""
    a = d.get('action', '')
    if a == 'envoyer':
        dossier = {'musiques': 'musiques', 'sons': 'sons', 'cris': 'sons/cris', 'perso': 'sons/perso'}.get(d.get('dossier'))
        nom = str(d.get('nom', '')).strip().lower()
        if not dossier or not re.fullmatch(r'[a-z0-9][a-z0-9-]{0,40}', nom):
            raise MajErreur('Nom de son invalide (lettres sans accent, chiffres, tirets).')
        if dossier == 'sons' and nom not in BRUITAGES:
            raise MajErreur('Ce bruitage n\'existe pas dans le jeu.')
        S3 = _lj('sons3d.json', {}) or {}
        if dossier == 'sons/perso' and nom not in (S3.get('bruits') or {}):      # (les sons propres à la 3D : atelier → Ambiances et musiques)
            raise MajErreur('Ce son n\'existe pas dans le jeu.')
        if dossier == 'musiques' and nom in (S3.get('musiquesDuJeu') or {}):
            raise MajErreur('« %s » est une musique du jeu : donne un autre nom à la tienne, puis choisis-la.' % nom)
        try:
            data = base64.b64decode(str(d.get('data', '')).split(',', 1)[1])
        except (IndexError, ValueError):
            raise MajErreur('Fichier illisible.')
        if len(data) > MAX_SON:
            raise MajErreur('Trop gros : 6 Mo au plus.')
        ext = '.ogg' if data[:4] == b'OggS' else '.wav' if data[:4] == b'RIFF' else ''
        if not ext or (dossier == 'musiques' and ext != '.ogg'):
            raise MajErreur('Il faut un fichier Ogg Vorbis (.ogg)' + ('' if dossier == 'musiques' else ' ou WAV') + '.')
        for autre in ('.ogg', '.wav'):          # un seul fichier par son (le jeu prend le .ogg d'abord)
            p = os.path.join(RACINE, *dossier.split('/'), nom + autre)
            if autre != ext and os.path.exists(p):
                os.remove(p)
        contenu_envoyer('%s/%s%s' % (dossier, nom, ext), data)
        return {'ok': 1}
    if a == 'supprimer':
        rel = str(d.get('chemin', ''))
        if rel.startswith('musiques/') and rel[9:-4] in ((_lj('sons3d.json', {}) or {}).get('musiquesDuJeu') or {}):
            raise MajErreur('Cette musique fait partie du jeu.')
        if not re.fullmatch(r'(musiques|sons|sons/cris|sons/perso)/[a-z0-9][a-z0-9-]{0,40}\.(ogg|wav)', rel):
            raise MajErreur('Chemin de son invalide.')
        contenu_supprimer(rel); return {'ok': 1}
    fs = fichiers()
    return {'musiques': sorted(r[9:-4] for r in fs if re.fullmatch(r'musiques/[^/]+\.ogg', r)),
            'perso': sorted(r[11:] for r in fs if re.fullmatch(r'sons/perso/[^/]+\.(ogg|wav)', r)),
            'duJeu': (_lj('sons3d.json', {}) or {}).get('musiquesDuJeu') or {},
            'sons': sorted(r[5:] for r in fs if re.fullmatch(r'sons/[^/]+\.(ogg|wav)', r)),
            'cris': sorted(r[10:] for r in fs if re.fullmatch(r'sons/cris/[^/]+\.(ogg|wav)', r)),
            'emplacements': EMPLACEMENTS_MUSIQUE, 'bruitages': BRUITAGES,
            'choix': (_lj('jeu.json', {}) or {}).get('musiques', {})}


# Les habitants des cartes (pas les panneaux, coffres, objets…), pour la page Habitants de l'atelier : leur apparence est dans
# pnj3d.json (« habitants » : "<carte>:<id>", « noms » : "<nom>"), lue par pnjApparence() de source/apparence.h.
HAB_PAS_PNJ = ('panneau', 'animone', 'barriere', 'interrupteur', 'plaque', 'coffre', 'objet', 'arbuste', 'obstacle', 'source', 'rocher',
               'message', 'scene', 'lumiere', 'atelier', 'filon', 'boite', 'vitrine', 'minijeu', 'concours', 'missions', 'raid', 'recolte')


def atelier_habitants():
    l = []
    for c in _lj('cartes/liste.json', []) or []:
        cid = c.get('id') if isinstance(c, dict) else c
        j = _lj('cartes/%s.json' % cid, {}) or {}
        for i, h in enumerate(j.get('habitants') or []):
            if not isinstance(h, dict) or (not h.get('dresseur') and any(h.get(k) not in (None, False) for k in HAB_PAS_PNJ)):
                continue
            l.append({'carte': cid, 'carteNom': j.get('nom', cid), 'id': h.get('id', i), 'nom': h.get('nom', 'Habitant'),
                      'dresseur': bool(h.get('dresseur')), 'role': h.get('role', ''), 'cheveux': h.get('cheveux', '#6b3b1f'),
                      'habit': h.get('habit', '#4f7d3c'), 'texte': (h.get('texte') or [''])[0] if isinstance(h.get('texte'), list) else ''})
    return {'habitants': l}


def carte_nouvelle(d):
    """Une nouvelle carte (vide, ou copiée d'une autre), ajoutée à cartes/liste.json."""
    i = str(d.get('id', '')).strip().lower()
    if not re.fullmatch(r'[a-z0-9][a-z0-9-]{1,40}', i):
        raise MajErreur('Identifiant : des lettres sans accent, des chiffres et des tirets.')
    if os.path.exists(os.path.join(RACINE, 'cartes', i + '.json')):
        raise MajErreur('Cette carte existe déjà.')
    nom = str(d.get('nom') or i)[:60]; inter = bool(d.get('interieur'))
    if d.get('depuis'):
        c = json.load(open(chemin_contenu('cartes/%s.json' % d['depuis'])[1], encoding='utf-8'))
        c['nom'] = nom; inter = bool(c.get('interieur'))
    else:
        L, H = int(_nombre(d.get('largeur'), 6, 80, 20)), int(_nombre(d.get('hauteur'), 6, 80, 20))
        c = {'nom': nom, 'largeur': L, 'hauteur': H, 'sol': [('a' if inter else '.') * L for _ in range(H)],
             'hauteurs': [''.join('2' if (x in (0, L - 1) or y in (0, H - 1)) and not inter else '1' for x in range(L)) for y in range(H)],
             'decor': [], 'decors': {}, 'maisons': [], 'entrees': [], 'habitants': [], 'passages': [], 'ambiance': 'interieur' if inter else 'jour',
             'taux': 0 if inter else 12, 'rencontres': [], 'depart': [L // 2, H // 2]}
        if inter:
            c['interieur'] = True; c['mur'] = '#efe0c4'
    atelier_ecrire('cartes/%s.json' % i, c, quoi='créée')
    liste = json.load(open(os.path.join(RACINE, 'cartes', 'liste.json'), encoding='utf-8'))
    atelier_ecrire('cartes/liste.json', liste + [{'id': i, 'nom': nom, 'interieur': inter}], quoi='+ ' + i)
    return {'ok': 1, 'id': i}


def animone_nouveau(d):
    """Un nouvel Animone : sa fiche (copiée d'un autre pour la recette), ajouté à animones/liste.json, puis son .glb."""
    i = str(d.get('id', '')).strip().lower()
    if not re.fullmatch(r'[a-z0-9][a-z0-9-]{1,30}', i):
        raise MajErreur('Identifiant : des lettres sans accent, des chiffres et des tirets.')
    if os.path.exists(os.path.join(RACINE, 'animones', i + '.json')):
        raise MajErreur('Cet identifiant existe déjà.')
    base = json.load(open(os.path.join(RACINE, 'animones', _modele_id(d.get('depuis')) + '.json'), encoding='utf-8'))
    liste = json.load(open(os.path.join(RACINE, 'animones', 'liste.json'), encoding='utf-8'))
    n = max([0] + [json.load(open(os.path.join(RACINE, 'animones', x + '.json'), encoding='utf-8')).get('numero', 0) for x in liste]) + 1
    base.update({'id': i, 'nom': str(d.get('nom') or i)[:40], 'numero': n, 'genere': False, 'evolution': None})
    atelier_ecrire('animones/%s.json' % i, base, quoi='créé')
    atelier_ecrire('animones/liste.json', liste + [i], quoi='+ ' + i)
    _gen_animone3d().generer(i)
    return {'ok': 1, 'id': i}


def tableau_direct():
    """Le tableau de bord vivant (proposition 6 de steve) : qui joue en ce moment et où, les plantages du jour, les images
    par seconde des consoles (bilans de santé des 5 dernières minutes), les parties."""
    maintenant = int(time.time()); minuit = time.mktime(datetime.date.today().timetuple())
    with _jeu_verrou:
        joueurs = [{'nom': v.get('nom', ''), 'carte': v.get('carte', ''), 'lieu': v.get('lieu', ''), 'titre': v.get('titre', ''), 'suit': v.get('suit', '')}
                   for v in _presence.values() if maintenant - v.get('t', 0) <= PRESENCE_DUREE]
        st = sante_etat()
        plantages = [p for p in st.get('plantages', []) if p.get('t', 0) >= minuit]
        fps = []
        for app, a in st.get('appareils', {}).items():
            b = (a.get('bilans') or [])[-1:] or [{}]
            if maintenant - a.get('vu', 0) < 3600 and b[0].get('fps'):
                fps.append({'appareil': app, 'plateforme': a.get('plateforme', '?'), 'joueur': a.get('joueur', ''), 'fps': b[0].get('fps'), 'fpsLent': b[0].get('fpsLent', 0), 'carte': b[0].get('carte', ''), 'vu': a.get('vu', 0)})
    try:
        nparties = len([f for f in os.listdir(PARTIES) if f.endswith('.json')])
    except OSError:
        nparties = 0
    return {'joueurs': sorted(joueurs, key=lambda j: j['nom']), 'plantages': len(plantages),
            'dernier_plantage': (plantages[-1].get('plateforme', '') + ', ' + time.strftime('%H:%M', time.localtime(plantages[-1]['t']))) if plantages else '',
            'fps': sorted(fps, key=lambda f: -f['vu']), 'parties': nparties}


def admin_etat():
    r = maj_reglages(); fs = contenu_liste()
    compte = collections.Counter(f['etat'] for f in fs)
    try:
        with open(os.path.join(RACINE, 'version.json'), encoding='utf-8') as f:
            build = json.load(f).get('build', 0)
    except (OSError, ValueError):
        build = 0
    return {'installee': r['installee'], 'build': build, 'jeton': bool(r['jeton']), 'auto': r['auto'], 'heures': r['heures'],
            'derniere': _maj['derniere'], 'verifie': _maj['verifie'], 'etat': _maj['etat'], 'erreur': _maj['erreur'],
            'date': r.get('date', 0), 'fichiers': len(fs), 'octets': sum(f['taille'] for f in fs), 'etats': compte,
            'racine': RACINE, 'port': PORT, 'release_zip': os.path.exists(RELEASE_ZIP),
            'consoles': sorted(({**c, 'cle': k} for k, c in _consoles.items()), key=lambda c: -c.get('vu', 0)),
            'attente': len(brouillon_diff()), 'brouillon': BROUILLON, 'direct': tableau_direct(),
            'journal': [{'t': t, 'm': m} for t, m in list(_journal)[-80:]][::-1]}


# ---------------------------------------------------------------------------------------------------------------
# Les parties en ligne (étape 3 de la zone 1, comme Animone 2D mais à part : ce serveur ne touche pas à celui de la 2D).
# Une partie = donnees/parties/<id>.json : son nom, son code à 4 chiffres (salé, haché), la sauvegarde du jeu, et les
# jetons des consoles qui l'ont ouverte (gardés : le jeu reprend sa partie sans retaper le code, même après un redémarrage).
# La présence (qui est où) ne vit qu'en mémoire : un joueur qui ne donne plus de nouvelles depuis 15 s disparaît.
DONNEES = os.path.abspath(os.environ.get('ANIMONE3D_DONNEES') or os.path.join(APP_DIR, 'donnees'))
PARTIES = os.path.join(DONNEES, 'parties')
_jeu_verrou = threading.Lock()
_presence = {}            # id de partie -> ce que le joueur a dit de lui (carte, position, Animone qui le suit…)
PRESENCE_DUREE = 15
_defis = {}               # les invitations (combat, échange) en attente : id -> {de, vers, genre, equipe, etat, t}
_rencontres = {}          # les combats et échanges en cours entre deux joueurs : id -> {genre, j1, j2, noms, …}


class JeuErreur(Exception):
    pass


def _partie_chemin(pid):
    if not re.fullmatch(r'[a-z0-9]{8}', pid or ''):
        raise JeuErreur('Partie inconnue.')
    return os.path.join(PARTIES, pid + '.json')


def partie_lire(pid):
    try:
        with open(_partie_chemin(pid), encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        raise JeuErreur('Partie inconnue.')


def partie_ecrire(pid, p):
    os.makedirs(PARTIES, exist_ok=True)
    c = _partie_chemin(pid)
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(p, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


def parties_toutes():
    r = {}
    try:
        noms = os.listdir(PARTIES)
    except OSError:
        return r
    for n in noms:
        if n.endswith('.json'):
            try:
                r[n[:-5]] = partie_lire(n[:-5])
            except JeuErreur:
                pass
    return r


def _code_hache(code, sel):
    return hashlib.pbkdf2_hmac('sha256', code.encode(), bytes.fromhex(sel), 50000).hex()


def _nom_propre(nom):
    nom = ' '.join(str(nom or '').split())[:16]
    if not nom or any(ord(ch) < 32 for ch in nom):
        raise JeuErreur('Choisis un nom.')
    return nom


def _code_propre(code):
    code = str(code or '')
    if not re.fullmatch(r'[0-9]{4}', code):
        raise JeuErreur('Le code a 4 chiffres.')
    return code


def _jeton_pour(pid, p):
    t = secrets.token_urlsafe(24)
    p['jetons'] = (p.get('jetons') or [])[-5:] + [t]        # les 6 dernières consoles gardent leur accès
    return t


def _session(d):
    """La partie d'un jeton : (id, partie), sinon JeuErreur."""
    pid, jeton = str(d.get('id', '')), str(d.get('jeton', ''))
    p = partie_lire(pid)
    if not jeton or not any(hmac.compare_digest(jeton, j) for j in p.get('jetons', [])):
        raise JeuErreur('Reconnecte-toi à ta partie.')
    return pid, p


def _resume(pid, p):
    s = p.get('partie') or {}
    eq = s.get('equipe') or [{}]
    return {'id': pid, 'nom': p.get('nom', '?'), 'animone': eq[0].get('animone', ''), 'niveau': eq[0].get('niveau', 0),
            'badges': len([d for d in s.get('drapeaux', []) if str(d).startswith('badge-')]), 'vu': p.get('vu', 0),
            'carte': str(s.get('carte', ''))[:52]}


def _nombre(v, a, b, defaut=0.0):
    try:
        v = float(v)
    except (TypeError, ValueError):
        return defaut
    return max(a, min(b, v)) if v == v else defaut


# --- la santé du jeu (source/sante.h) : les bilans (images par seconde, à-coups…) et les plantages, vus dans l'admin
_sante = {'etat': None}


def sante_etat():
    if _sante['etat'] is None:
        try:
            with open(os.path.join(DONNEES, 'sante.json'), encoding='utf-8') as f:
                _sante['etat'] = json.load(f)
        except (OSError, ValueError):
            _sante['etat'] = {}
        for k, v in (('appareils', {}), ('plantages', [])):
            _sante['etat'].setdefault(k, v)
    return _sante['etat']


def sante_recevoir(sorte, d):
    st = sante_etat(); maintenant = int(time.time())
    app = re.sub(r'[^a-z0-9]', '', str(d.get('appareil', '')))[:20] or 'inconnu'
    base = {'appareil': app, 'plateforme': str(d.get('plateforme', '?'))[:12], 'version': int(_nombre(d.get('version'), 0, 10 ** 6)), 't': maintenant}
    if sorte == 'plantage':
        st['plantages'] = (st['plantages'] + [dict(base, rapport=str(d.get('rapport', ''))[:4000])])[-60:]
        journal('Plantage reçu (%s, %s, version %d)' % (base['plateforme'], app, base['version']))
    else:
        r = dict(base)
        for k in ('fps', 'fpsLent'):
            r[k] = round(_nombre(d.get(k), 0, 1000), 1)
        for k in ('acoups', 'pire', 'images', 'duree', 'demarrage', 'synchro'):
            r[k] = int(_nombre(d.get(k), 0, 10 ** 9))
        for k in ('joueur', 'quand', 'carte'):
            r[k] = str(d.get(k, ''))[:40]
        a = st['appareils'].setdefault(app, {'plateforme': base['plateforme'], 'bilans': []})
        a.update({'plateforme': base['plateforme'], 'version': base['version'], 'vu': maintenant, 'joueur': r['joueur']})
        a['bilans'] = (a['bilans'] + [r])[-48:]
        for k in [k for k, v in st['appareils'].items() if maintenant - v.get('vu', 0) > 30 * 86400]:
            del st['appareils'][k]
    os.makedirs(DONNEES, exist_ok=True)
    c = os.path.join(DONNEES, 'sante.json')
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(st, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)
    return {'ok': 1}


def jeu_api(quoi, d):
    """Les demandes du jeu (POST /api/jeu/<quoi>, corps JSON) ; renvoie un dict, ou lève JeuErreur (message pour le joueur)."""
    maintenant = time.time()
    with _jeu_verrou:
        for k in [k for k, v in _presence.items() if maintenant - v['t'] > PRESENCE_DUREE]:
            del _presence[k]
        if quoi in ('sante_rapport', 'sante_plantage'):     # la santé du jeu et la boîte noire (source/sante.h), sans partie
            return sante_recevoir(quoi[6:], d)
        if quoi == 'parties':
            ps = parties_toutes()
            return {'parties': sorted((_resume(k, v) for k, v in ps.items()), key=lambda r: -r['vu'])}
        if quoi == 'creer':
            nom, code = _nom_propre(d.get('nom')), _code_propre(d.get('code'))
            ps = parties_toutes()
            if any(v.get('nom', '').lower() == nom.lower() for v in ps.values()):
                raise JeuErreur('Ce nom est déjà pris.')
            if len(ps) >= 200:
                raise JeuErreur('Il y a déjà trop de parties sur le NAS.')
            pid = secrets.token_hex(4)
            sel = secrets.token_hex(16)
            p = {'nom': nom, 'sel': sel, 'hache': _code_hache(code, sel), 'cree': maintenant, 'vu': maintenant, 'partie': None}
            t = _jeton_pour(pid, p); partie_ecrire(pid, p)
            journal('Partie en ligne créée : %s' % nom)
            return {'id': pid, 'jeton': t, 'nom': nom}
        if quoi == 'ouvrir':
            pid = str(d.get('id', '')); p = partie_lire(pid); code = str(d.get('code', ''))
            if not re.fullmatch(r'[0-9]{4}', code) or not hmac.compare_digest(_code_hache(code, p['sel']), p['hache']):
                time.sleep(1)                       # (le verrou est tenu : pas d'essais en rafale)
                raise JeuErreur('Ce n\'est pas le bon code.')
            t = _jeton_pour(pid, p); p['vu'] = maintenant; partie_ecrire(pid, p)
            return {'id': pid, 'jeton': t, 'nom': p['nom'], 'partie': p.get('partie')}
        if quoi == 'reprendre':
            pid, p = _session(d)
            return {'id': pid, 'nom': p['nom'], 'partie': p.get('partie')}
        if quoi == 'sauver':
            pid, p = _session(d)
            s = d.get('partie')
            if not isinstance(s, dict) or not s.get('equipe'):
                raise JeuErreur('Sauvegarde vide.')
            p['partie'] = s; p['vu'] = maintenant; partie_ecrire(pid, p)
            return {'ok': 1}
        if quoi == 'presence':
            pid, p = _session(d)
            moi = {'id': pid, 'nom': p['nom'], 't': maintenant, 'carte': str(d.get('carte', ''))[:52],
                   'x': _nombre(d.get('x'), -1, 999), 'z': _nombre(d.get('z'), -1, 999), 'angle': _nombre(d.get('angle'), -10, 10),
                   'marche': int(bool(d.get('marche'))), 'geste': int(_nombre(d.get('geste'), 0, 63)), 'suit': str(d.get('suit', ''))[:31], 'brillant': int(bool(d.get('brillant'))), 'tc': int(_nombre(d.get('tc'), 0, 0xffffff)), 'va': re.sub(r'[^a-z0-9-]', '', str(d.get('va', '')))[:23],
                   'monture': int(_nombre(d.get('monture'), 0, 3)), 'selle': re.sub(r'[^a-z0-9-]', '', str(d.get('selle', '')))[:23], 'lieu': str(d.get('lieu', ''))[:40], 'titre': str(d.get('titre', ''))[:39],
                   'look': re.sub(r'[^a-z0-9:,#-]', '', str(d.get('look', '')))[:600]}     # l'apparence du héros (source/apparence.h)
            ancienne = (_presence.get(pid) or {}).get('carte', '')
            if ancienne and ancienne != moi['carte']:
                try:
                    fantome_noter(pid, p, ancienne.split('#')[0])          # son fantôme reste sur la carte qu'il quitte (le monde vivant)
                except Exception as e:      # noqa: BLE001
                    journal('fantôme : %r' % e)
            _presence[pid] = moi
            autres = [v for k, v in _presence.items() if k != pid]
            ici = [{k: v[k] for k in ('id', 'nom', 'x', 'z', 'angle', 'marche', 'geste', 'suit', 'brillant', 'monture', 'selle', 'tc', 'va', 'titre', 'look')}
                   for v in autres if v['carte'] == moi['carte']]
            mreg = multi_reglages()
            tous = [{'id': v['id'], 'nom': v['nom'], 'lieu': v['lieu'] or v['carte'], 'ici': int(v['carte'] == moi['carte']),
                     **({'rj': 1} if multi_rejoignable(v, mreg) else {})} for v in sorted(autres, key=lambda v: v['nom'].lower())]
            r = dict({'ici': ici, 'tous': tous}, **_vue_rencontres(pid, maintenant))
            multi_vue(p, r, mreg)                     # jouer ensemble : rejoindre un ami, arrivées, jouer à deux, renfort
            r['temps'] = temps_vue()                  # l'heure du jeu et la météo partout (admin → Temps et météo)
            try:
                fete = evt_vue(pid, p, moi['carte'])  # l'événement en ligne du jour (chasse aux œufs…)
                if fete:
                    r['fete'] = fete
            except Exception as e:      # noqa: BLE001
                journal('événement en ligne : %r' % e)
            if p.get('courrier'):                     # des lettres et des cadeaux (monde vivant, admin)
                r['courrier'] = p['courrier'][:5]
            if moi['carte']:
                try:
                    r['vivant'] = vivant_vue(pid, moi['carte'])
                except Exception as e:      # noqa: BLE001
                    journal('vivant : %r' % e)
            return r
        if quoi == 'quitter':
            pid, p = _session(d)
            _presence.pop(pid, None)
            for r in _rencontres.values():
                if pid in (r['j1'], r['j2']) and r['etat'] == 'encours':
                    r['etat'] = 'annule'; r['raison'] = '%s a quitté le jeu.' % p['nom']
            return {'ok': 1}
        if quoi in ('rejoindre', 'renfort_liste', 'renfort_appel'):
            pid, p = _session(d)
            return _multi_api(quoi, d, pid, p, maintenant)
        if quoi.startswith('quartier'):
            pid, p = _session(d)
            return _quartier_api(quoi, d, pid, p)
        if quoi in ('couleur_baptiser', 'couleur_liste'):
            pid, p = _session(d)
            return _couleurs_api(quoi, d, pid, p)
        if quoi in ('photo_partager', 'photo_liste', 'photo_aimer'):
            pid, p = _session(d)
            return _photos_api(quoi, d, pid, p)
        if quoi in ('concours_score', 'concours_classement'):
            pid, p = _session(d)
            return _concours_api(quoi, d, pid, p)
        if quoi in ('raid', 'raid_coup', 'raid_recompense'):
            pid, p = _session(d)
            return _raid_api(quoi, d, pid, p)
        if quoi in VIVANT_QUOI:
            pid, p = _session(d)
            return _vivant_api(quoi, d, pid, p)
        if quoi in EVT_QUOI:
            pid, p = _session(d)
            return _evt_api(quoi, d, pid, p, maintenant)
        if quoi == 'tour_classement':
            pid, p = _session(d)
            return _tour_classement(d, pid)
        if quoi.startswith('cartes/'):            # le Duel d'Animones (source/duel.h, route.h, duel_ligue.h)
            pid, p = _session(d)
            if pid in _presence:
                _presence[pid]['t'] = maintenant
            return _cartes_api(quoi[7:], d, pid, p, maintenant)
        if quoi in ('defi', 'defi_repondre', 'combat', 'troc'):
            pid, p = _session(d)
            if pid in _presence:
                _presence[pid]['t'] = maintenant          # pendant un combat ou un échange, il reste « en ligne »
            return _rencontre_api(quoi, d, pid, p, maintenant)
    raise JeuErreur('introuvable')


# ---------------------------------------------------------------------------------------------------------------
# Les événements en ligne (idée 5 choisie par steve, 2026-12-23 ; source/evenements3d.h, contenu/evenements3d.json, atelier → Événements en ligne) :
# chasse aux œufs, nuit des citrouilles, pluie d'étoiles, tournée des paquets, semaine des cœurs. donnees/evenements.json garde, pour chaque
# événement de chaque année (« paques:2027 »), ce que chacun a trouvé (« n », le total envoyé par son jeu), ce que ses amis ont partagé avec lui
# (« part »), les objectifs du village déjà payés (« vill »), ses paniers et ses cachettes du jour, et les surprises cachées pour les autres.
EVT_FICHIER = 'evenements.json'
_evt = {'etat': None, 'lus': {}}


def _evt_json(nom):
    """Un fichier du contenu publié (jamais le brouillon : les joueurs ne le voient pas encore), relu seulement quand il a changé."""
    c = os.path.join(publie_dossier(), nom)
    if not os.path.isfile(c):
        c = os.path.join(RACINE, nom)
    cache = _evt['lus']
    try:
        s = os.stat(c); cle = (c, s.st_mtime_ns, s.st_size)
        if cache.get(nom, (None,))[0] != cle:
            with open(c, encoding='utf-8') as f:
                cache[nom] = (cle, json.load(f))
        j = cache[nom][1]
        return j if isinstance(j, dict) else {}
    except (OSError, ValueError):
        return {}


def _evt_date():
    try:
        return datetime.date.fromisoformat(os.environ.get('ANIMONE_DATE', ''))
    except ValueError:
        return datetime.date.today()


def _paques(a):
    """Le dimanche de Pâques de l'année a (le même calcul que paquesJour de source/carte.h)."""
    c, n = a // 100, a % 19
    h = (19 * n + c - c // 4 - (c - (c + 8) // 25 + 1) // 3 + 15) % 30
    e = (32 + 2 * (c % 4) + 2 * (a % 100 // 4) - h - a % 100 % 4) % 7
    m = (n + 11 * h + 22 * e) // 451; k = h + e - 7 * m + 114
    return datetime.date(a, k // 31, k % 31 + 1)


def evt_periode(e, jour):
    """(ouvert ce jour-là ?, sa clé « id:année ») ; l'année est celle du début (la pluie d'étoiles commence le 30 décembre). Même calcul que evtOuvert de source/evenements3d.h."""
    d = e
    if e.get('saison'):
        d = next((s for s in _evt_json('saisons3d.json').get('saisons', []) if isinstance(s, dict) and s.get('id') == e['saison']), None)
        if d is None:
            return False, ''
    du, au, md, a = str(d.get('du') or '')[-5:], str(d.get('au') or '')[-5:], jour.strftime('%m-%d'), jour.year
    pq = d.get('paques')
    if isinstance(pq, list) and len(pq) == 2:
        ouvert = pq[0] <= (jour - _paques(a)).days <= pq[1]
    else:
        ouvert = bool(du and au) and (du <= md <= au if du <= au else md >= du or md <= au)
        if du > au and md <= au:
            a -= 1
    for q in (d, e):                   # « ouverte » ou « fermee » : à la main, pour le décor de saison comme pour l'événement
        ouvert = {'ouverte': True, 'fermee': False}.get(q.get('etat'), ouvert)
    return ouvert, '%s:%d' % (e.get('id'), a)


def evt_du_jour(jour=None):
    """L'événement ouvert (le premier de la liste) et sa clé, ou (None, '')."""
    cfg = _evt_json('evenements3d.json')
    if cfg.get('actif') is False:
        return None, ''
    for e in cfg.get('evenements') or []:
        if isinstance(e, dict) and e.get('id') and e.get('actif') is not False:
            ok, cle = evt_periode(e, jour or _evt_date())
            if ok:
                return e, cle
    return None, ''


def _evt_amis_cfg(k, defaut, maxi=1000):
    a = _evt_json('evenements3d.json').get('amis')
    return _borne((a if isinstance(a, dict) else {}).get(k, defaut), 0, maxi, defaut)


def evt_etat():
    if _evt['etat'] is None:
        try:
            with open(os.path.join(DONNEES, EVT_FICHIER), encoding='utf-8') as f:
                j = json.load(f)
        except (OSError, ValueError):
            j = {}
        _evt['etat'] = j if isinstance(j, dict) else {}
    return _evt['etat']


def evt_ecrire():
    st = evt_etat()
    for k in sorted(st, key=lambda k: st[k].get('t', 0))[:-8]:         # les huit derniers événements suffisent
        del st[k]
    os.makedirs(DONNEES, exist_ok=True); c = os.path.join(DONNEES, EVT_FICHIER)
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(st, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


def _evt_place(cle):
    return evt_etat().setdefault(cle, {'t': int(time.time()), 'joueurs': {}, 'caches': []})


def _evt_joueur(ev, pid, nom):
    j = ev['joueurs'].setdefault(pid, {'n': 0, 'part': 0, 'vill': 0, 'mots': [], 'k': 0})
    j['nom'] = nom
    jour = _evt_date().isoformat()
    if j.get('jour') != jour:          # ce qui se compte par jour
        j.update({'jour': jour, 'paniers': [], 'caches': 0, 'partJour': 0})
    return j


def _evt_mot(j, texte):
    """Un petit mot affiché dans le jeu dès la prochaine présence."""
    j['k'] += 1
    j['mots'] = (j['mots'] + [[j['k'], texte]])[-4:]


def evt_commun(ev):
    return sum(j['n'] for j in ev['joueurs'].values())


def _evt_village(e, ev):
    """Les objectifs du village atteints : une lettre avec la récompense pour chaque participant (aussi pour celui qui arrive après)."""
    pal = sorted((p for p in e.get('village') or [] if isinstance(p, dict) and _borne(p.get('n'), 0, 10 ** 6, 0) > 0), key=lambda p: p['n'])
    commun = evt_commun(ev); fait = sum(1 for p in pal if commun >= p['n'])
    for pid, j in ev['joueurs'].items():
        if j['n'] <= 0 or j.get('vill', 0) >= fait:
            continue
        objets, argent = {}, 0
        for p in pal[j.get('vill', 0):fait]:
            argent += _borne(p.get('argent'), 0, 10 ** 6, 0)
            for o, q in (p.get('objets') or {}).items():
                objets[o] = objets.get(o, 0) + _borne(q, 1, 99, 1)
        try:
            p = partie_lire(pid)
        except JeuErreur:
            continue
        j['vill'] = fait
        courrier_ajouter(pid, p, {'de': str((e.get('hote') or {}).get('nom') or 'Le village'), 'objets': objets, 'argent': argent,
                                  'texte': '%s : à nous tous, nous avons trouvé %d %s ! Voici ta part de la récompense.' % (e.get('nom', ''), commun, e.get('des', 'trouvailles'))})
        journal('%s : objectif %d du village, récompense pour %s' % (e.get('nom'), fait, j.get('nom')))


def evt_vue(pid, p, carte):
    """Ce que le jeu reçoit avec sa présence : où en est tout le monde, ce que mes amis m'ont donné, les surprises cachées sur ma carte."""
    e, cle = evt_du_jour()
    if not e:
        return None
    ev = evt_etat().get(cle)
    if not ev:
        return {'cle': cle, 'commun': 0, 'moi': 0, 'part': 0, 'nb': 0}
    j = ev['joueurs'].get(pid) or {}
    cl = sorted((v for v in ev['joueurs'].values() if v['n'] > 0), key=lambda v: -v['n'])
    return {'cle': cle, 'commun': evt_commun(ev), 'moi': j.get('n', 0), 'part': j.get('part', 0), 'nb': len(cl), 'top': [[v.get('nom', '?'), v['n']] for v in cl[:5]],
            'mots': j.get('mots', []), 'caches': [{'k': c['k'], 'x': c['x'], 'z': c['z'], 'nom': c['nom']} for c in ev['caches'] if c['carte'] == carte and c['de'] != pid and not c.get('par')]}


EVT_QUOI = ('evt_trouve', 'evt_amis', 'evt_panier', 'evt_cacher', 'evt_prendre')


def _evt_api(quoi, d, pid, p, maintenant):
    e, cle = evt_du_jour()
    if not e or str(d.get('cle', '')) != cle:
        raise JeuErreur("L'événement est terminé.")
    ev = _evt_place(cle); j = _evt_joueur(ev, pid, p.get('nom', '?')); ev['t'] = int(maintenant)
    une, des = str(e.get('une', 'une trouvaille')), str(e.get('des', 'trouvailles'))
    if quoi == 'evt_trouve':                      # le total trouvé par ce joueur : le renvoyer deux fois ne compte pas deux fois
        n = _borne(d.get('n'), 0, 10 ** 6, 0); plus = max(0, min(n - j['n'], 5000)); j['n'] += plus
        direct = min(plus, _borne(d.get('direct'), 0, 10, 0)); don = _evt_amis_cfg('partage', 1, 20) * direct
        ici = (_presence.get(pid) or {}).get('carte', '')
        if don and ici:                           # trouvé à l'instant : les amis qui sont là en ont aussi
            for q, v in _presence.items():
                if q != pid and v['carte'] == ici:
                    a = _evt_joueur(ev, q, v['nom']); k = min(don, _evt_amis_cfg('partageJour', 30) - a['partJour'])
                    if k > 0:
                        a['part'] += k; a['partJour'] += k; _evt_mot(a, '%s partage sa trouvaille avec toi : +%d !' % (p.get('nom', '?'), k))
        _evt_village(e, ev); evt_ecrire()
        return {'ok': 1, 'n': j['n']}
    if quoi == 'evt_amis':
        enl = {q: v['carte'] for q, v in _presence.items()}
        l = [{'id': q, 'nom': x.get('nom', '?'), 'vu': int(x.get('vu', 0)), 'enligne': int(q in enl), 'fait': int(q in j['paniers']), 'n': (ev['joueurs'].get(q) or {}).get('n', 0)}
             for q, x in parties_toutes().items() if q != pid]
        l.sort(key=lambda x: (-x['enligne'], -x['vu']))
        return {'amis': l[:40], 'paniers': max(0, _evt_amis_cfg('paniersJour', 3) - len(j['paniers'])), 'caches': max(0, _evt_amis_cfg('cachettesJour', 3) - j['caches'])}
    if quoi == 'evt_panier':
        q = str(d.get('pour', '')); x = partie_lire(q)
        if q == pid:
            raise JeuErreur('Un panier, ça se donne à quelqu\'un !')
        if q in j['paniers']:
            raise JeuErreur('%s a déjà reçu ton panier aujourd\'hui.' % x.get('nom', '?'))
        if len(j['paniers']) >= _evt_amis_cfg('paniersJour', 3):
            raise JeuErreur('Tu as offert tous tes paniers aujourd\'hui. Reviens demain !')
        lots = [str(o) for o in e.get('panier') or [] if o]
        o, _, n = (secrets.choice(lots) if lots else 'biscuit-calin').partition(':')
        courrier_ajouter(q, x, {'de': p.get('nom', '?'), 'objets': {o.strip(): _borne(n, 1, 99, 1), **({e['monnaie']: _evt_amis_cfg('panierMerci', 2)} if e.get('monnaie') and _evt_amis_cfg('panierMerci', 2) else {})},
                                'texte': '%s ! %s t\'offre un panier surprise.' % (e.get('nom', 'C\'est la fête'), p.get('nom', '?'))})
        j['paniers'].append(q); j['paniersTotal'] = j.get('paniersTotal', 0) + 1; evt_ecrire()
        journal('%s : %s offre un panier à %s' % (e.get('nom'), p.get('nom'), x.get('nom')))
        return {'ok': 1, 'nom': x.get('nom', '?'), 'merci': _evt_amis_cfg('panierMerci', 2), 'reste': max(0, _evt_amis_cfg('paniersJour', 3) - len(j['paniers']))}
    if quoi == 'evt_cacher':
        carte = str(d.get('carte', ''))[:40]; x, z = int(_nombre(d.get('x'), 0, 200)), int(_nombre(d.get('z'), 0, 200))
        if j['caches'] >= _evt_amis_cfg('cachettesJour', 3):
            raise JeuErreur('Tu as caché toutes tes surprises aujourd\'hui. Reviens demain !')
        la = [c for c in ev['caches'] if c['carte'] == carte and not c.get('par')]
        if not carte or len(la) >= _evt_amis_cfg('cachettesCarte', 6, 12):
            raise JeuErreur('Il y a déjà beaucoup de surprises ici. Essaie un autre endroit !')
        if any(abs(c['x'] - x) + abs(c['z'] - z) < 2 for c in la):
            raise JeuErreur('Quelqu\'un a déjà caché une surprise juste ici !')
        ev['k'] = ev.get('k', 0) + 1; j['caches'] += 1
        ev['caches'] = [c for c in ev['caches'] if not c.get('par')][-200:] + [{'k': ev['k'], 'de': pid, 'nom': p.get('nom', '?'), 'carte': carte, 'x': x, 'z': z, 't': int(maintenant)}]
        evt_ecrire()
        return {'ok': 1, 'reste': max(0, _evt_amis_cfg('cachettesJour', 3) - j['caches'])}
    if quoi == 'evt_prendre':
        c = next((c for c in ev['caches'] if c['k'] == _borne(d.get('cache'), 0, 10 ** 9, 0) and not c.get('par')), None)
        if not c:
            raise JeuErreur('Trop tard, quelqu\'un l\'a trouvée juste avant toi !')
        if c['de'] == pid:
            raise JeuErreur('C\'est ta cachette ! Laisse tes amis la trouver.')
        c['par'] = pid; a = _evt_joueur(ev, c['de'], c['nom']); k = _evt_amis_cfg('cachetteMerci', 2); a['part'] += k
        _evt_mot(a, '%s a trouvé ta surprise ! +%d pour toi.' % (p.get('nom', '?'), k)); evt_ecrire()
        return {'ok': 1, 'nom': c['nom'], 'gain': _evt_amis_cfg('cachetteGain', 3)}
    raise JeuErreur('introuvable')


def evt_admin(d):
    """L'atelier → Événements en ligne : l'événement du jour, les dates des prochains, qui a trouvé quoi ; « remettre » efface les compteurs d'un événement."""
    if d.get('action') == 'remettre':
        if evt_etat().pop(str(d.get('cle', '')), None) is None:
            raise MajErreur('Cet événement n\'a pas de compteurs.')
        evt_ecrire(); journal('Atelier : compteurs de « %s » remis à zéro' % d.get('cle'))
    e, cle = evt_du_jour(); jour = _evt_date(); prochains = []
    cfg = _evt_json('evenements3d.json')
    for x in cfg.get('evenements') or []:
        jours = [jour + datetime.timedelta(days=i) for i in range(366)]
        o = [q for q in jours if x.get('actif') is not False and evt_periode(x, q)[0]]
        if o:
            fin = o[0]
            while fin + datetime.timedelta(days=1) in o:
                fin += datetime.timedelta(days=1)
            prochains.append({'id': x.get('id'), 'nom': x.get('nom'), 'du': o[0].isoformat(), 'au': fin.isoformat(), 'encours': int(x is e)})
        else:
            prochains.append({'id': x.get('id'), 'nom': x.get('nom'), 'du': '', 'au': '', 'encours': 0})
    st = [{'cle': k, 'commun': evt_commun(v), 'caches': len([c for c in v['caches'] if not c.get('par')]),
           'joueurs': sorted(({'nom': j.get('nom', '?'), 'n': j['n'], 'part': j['part'], 'paniers': j.get('paniersTotal', 0)} for j in v['joueurs'].values()), key=lambda j: -j['n'])}
          for k, v in sorted(evt_etat().items(), key=lambda q: -q[1].get('t', 0))]
    return {'actif': cfg.get('actif') is not False, 'cle': cle, 'nom': (e or {}).get('nom', ''), 'prochains': prochains, 'comptes': st}


# ---------------------------------------------------------------------------------------------------------------
# Le Village des Joueurs (zone 1, étape 4, comme Animone 2D) : 15 terrains partagés entre les parties de ce NAS.
# donnees/quartier.json garde qui a quel terrain ; ce que les voisins voient (le jardin, l'enclos) vient de la sauvegarde
# de chacun. Les lettres (un mot, un cadeau) attendent dans la partie du destinataire (« boite ») jusqu'à ce qu'il ouvre
# sa boîte aux lettres.
NB_TERRAINS = 15


def quartier_lire():
    try:
        with open(os.path.join(DONNEES, 'quartier.json'), encoding='utf-8') as f:
            q = json.load(f)
    except (OSError, ValueError):
        q = {}
    if not isinstance(q.get('terrains'), dict):
        q['terrains'] = {}
    for t, pid in list(q['terrains'].items()):          # une partie effacée libère son terrain
        if not os.path.exists(os.path.join(PARTIES, str(pid) + '.json')):
            del q['terrains'][t]
    return q


def quartier_ecrire(q):
    os.makedirs(DONNEES, exist_ok=True)
    c = os.path.join(DONNEES, 'quartier.json')
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(q, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


# Les visites (idée 15 de steve, 2026-12-23 ; source/maison_plus.h) : donnees/visites.json garde le livre d'or de chacun (les mots choisis dans
# « visites » de maison3d.json) et les plantes arrosées par les voisins, en attendant que le jeu du propriétaire les prenne : une plante
# arrosée sort de l'attente dès que sa partie la dit arrosée, ou qu'elle a changé (récoltée, poussée).
JARDINS_VISIBLES = ('village-joueurs:', 'ma-maison-veranda:', 'ferme:')
JARDIN_MAX = 96          # comme JARDIN_MAX de source/jeu.h
LIVRE_MAX = 40


def visites_lire():
    try:
        with open(os.path.join(DONNEES, 'visites.json'), encoding='utf-8') as f:
            v = json.load(f)
    except (OSError, ValueError):
        v = {}
    v = v if isinstance(v, dict) else {}
    for k in ('livres', 'arroses'):
        if not isinstance(v.get(k), dict):
            v[k] = {}
    return v


def visites_ecrire(v):
    os.makedirs(DONNEES, exist_ok=True)
    c = os.path.join(DONNEES, 'visites.json')
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(v, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


def _plante_cle(j):
    return str(j.get('ou', ''))[:48], str(j.get('plante', ''))[:24], int(_nombre(j.get('etape'), 0, 3))


def visites_attente(v, pid, s):
    """Les plantes de pid arrosées par des voisins, que sa partie s ne sait pas encore."""
    soif = {_plante_cle(j) for j in (s.get('jardin') or []) if isinstance(j, dict) and not j.get('arrose')}
    return [a for a in v['arroses'].get(pid) or [] if _plante_cle(a) in soif]


def visites_mots():
    """Les mots du livre d'or, tels que les joueurs les voient (le contenu publié)."""
    for d in (publie_dossier() if BROUILLON else RACINE, RACINE):
        try:
            with open(os.path.join(d, 'maison3d.json'), encoding='utf-8') as f:
                return [str(m)[:80] for m in (json.load(f).get('visites') or {}).get('mots') or []]
        except (OSError, ValueError, AttributeError):
            continue
    return []


def _visites_api(quoi, d, pid, p):
    v = visites_lire(); maintenant = int(time.time())
    if quoi == 'quartier_livre':          # lire son livre d'or : les mots ne sont plus nouveaux
        l = v['livres'].get(pid) or {}
        if l.get('nouveaux'):
            l['nouveaux'] = 0; visites_ecrire(v)
        return {'livre': [{'de': m['de'], 'texte': m['texte']} for m in reversed(l.get('mots') or [])]}
    qui = quartier_lire()['terrains'].get(str(int(_nombre(d.get('terrain'), 0, NB_TERRAINS))))
    if not qui:
        raise JeuErreur("Personne n'habite ici.")
    if qui == pid:
        raise JeuErreur("C'est chez toi, ici !")
    if quoi == 'quartier_mot':            # un mot par visiteur et par jour : le nouveau remplace l'ancien
        mots = visites_mots(); i = int(_nombre(d.get('mot'), -1, 999))
        if not 0 <= i < len(mots):
            raise JeuErreur("Ce mot n'existe pas.")
        l = v['livres'].setdefault(qui, {}); jour = time.strftime('%Y-%m-%d')
        avant = l.get('mots') or []; reste = [m for m in avant if not (m.get('id') == pid and m.get('jour') == jour)]
        if len(reste) == len(avant):
            l['nouveaux'] = min(LIVRE_MAX, int(l.get('nouveaux') or 0) + 1)
        l['mots'] = (reste + [{'id': pid, 'de': p.get('nom', '?'), 'texte': mots[i], 'jour': jour, 't': maintenant}])[-LIVRE_MAX:]
        visites_ecrire(v)
        return {'ok': 1}
    if quoi == 'quartier_arroser':
        o = partie_lire(qui); s = o.get('partie') or {}; ou = str(d.get('ou', ''))[:48]
        j = next((x for x in s.get('jardin') or [] if isinstance(x, dict) and x.get('ou') == ou), None) if ou.startswith(JARDINS_VISIBLES) else None
        if not j:
            raise JeuErreur("Il n'y a plus de plante ici.")
        attente = visites_attente(v, qui, s); cle = _plante_cle(j)
        if j.get('arrose') or j.get('nuis') or cle[2] >= 3 or cle in {_plante_cle(a) for a in attente}:
            raise JeuErreur("Cette plante n'a pas soif.")
        v['arroses'][qui] = attente + [{'ou': cle[0], 'plante': cle[1], 'etape': cle[2], 't': maintenant, 'de': p.get('nom', '?')}]
        visites_ecrire(v)
        journal('Village des Joueurs : %s arrose une plante de %s' % (p.get('nom', '?'), o.get('nom', '?')))
        return {'ok': 1}
    raise JeuErreur('introuvable')


def _tour(m):
    """Un meuble tourné (r : 1 à 4, 0 = tourné tout seul)."""
    r = int(_nombre(m.get('r'), 0, 4))
    return {'r': r} if r else {}


def _ferme_vue(s, jardin):
    """La ferme d'un joueur, comme un visiteur la voit (fermeLire, source/ferme.h) ; None tant que rien n'y a poussé ni été installé."""
    f = s.get('ferme') if isinstance(s.get('ferme'), dict) else {}
    liste = lambda k, n: [x for x in f.get(k) or [] if isinstance(x, dict)][:n]
    r = {'champs': int(_nombre(f.get('champs'), 0, 60)), 'epouvantail': 1 if f.get('epouvantail') else 0, 'foin': _nombre(f.get('foin'), 0, 100),
         'ruches': [{'id': int(_nombre(x.get('id'), 0, 99999)), 'acc': _nombre(x.get('acc'), 0, 99)} for x in liste('ruches', 6)],
         'arbres': [{'id': int(_nombre(x.get('id'), 0, 99999)), 'arbre': str(x.get('arbre', ''))[:23],
                     'plante': _nombre(x.get('plante'), 0, 1e11), 'cueilli': _nombre(x.get('cueilli'), 0, 1e11)} for x in liste('arbres', 16)],
         'animaux': [{'sorte': str(x.get('sorte', ''))[:23], 'nom': str(x.get('nom', ''))[:23], 'acc': _nombre(x.get('acc'), 0, 3)} for x in liste('animaux', 12)]}
    return r if any(r.values()) or any(j['ou'].startswith('ferme:') for j in jardin) else None


DOMAINE_SOLS = "=.,hfoPS#%Gtr:zn"            # les mêmes que DOM_SOLS (source/domaine.h)


def _domaine_vue(s):
    """Comment un joueur a arrangé son domaine (domaineLire, source/domaine.h) : les éléments déplacés ou rangés, les sols repeints."""
    d = s.get('domaine') if isinstance(s.get('domaine'), dict) else {}
    pieces = [[p[0], int(_nombre(p[1], -1, 100)), int(_nombre(p[2], -1, 100))] for p in d.get('pieces') or []
              if isinstance(p, list) and len(p) >= 3 and re.fullmatch(r'[a-z0-9.-]{1,19}', str(p[0]))][:140]
    sol = [''.join(c if c in DOMAINE_SOLS else ' ' for c in str(l)[:48]) for l in d.get('sol') or []][:32]
    return {'pieces': pieces, 'sol': sol}


def _quartier_vue(pid):
    """Ce que le jeu voit du village : chaque terrain, qui y habite, son jardin, son enclos, sa maison (meubles, sol, murs),
    sa façade et les décorations de son terrain."""
    q = quartier_lire(); out = []; vis = visites_lire(); a_moi = None
    for t in range(1, NB_TERRAINS + 1):
        qui = q['terrains'].get(str(t))
        if not qui:
            out.append({'n': t, 'libre': 1}); continue
        try:
            o = partie_lire(qui)
        except JeuErreur:
            out.append({'n': t, 'libre': 1}); continue
        s = o.get('partie') or {}
        attente = {(a['ou'], a['plante'], a['etape']) for a in visites_attente(vis, qui, s)}
        jardin = [{'ou': str(j.get('ou', ''))[:48], 'plante': str(j.get('plante', ''))[:24], 'etape': int(_nombre(j.get('etape'), 0, 3)),
                   'arrose': 1 if j.get('arrose') or j.get('nuis') or _plante_cle(j) in attente else 0}
                  for j in (s.get('jardin') or []) if isinstance(j, dict) and str(j.get('ou', '')).startswith(JARDINS_VISIBLES)][:JARDIN_MAX]
        enclos = [{'animone': str(m.get('animone', ''))[:31], 'brillant': 1 if m.get('brillant') else 0}
                  for m in (s.get('reserve') or []) if isinstance(m, dict) and m.get('ranch') == 2][:6]
        meubles = [{'id': str(m.get('id', ''))[:39], 'x': int(_nombre(m.get('x'), 0, 95)), 'y': int(_nombre(m.get('y'), 0, 95)),
                    **({'c': str(m['c'])[:31]} if m.get('c') else {}), **_tour(m)}
                   for m in (s.get('meubles') or []) if isinstance(m, dict) and m.get('id')][:240]
        maison = {'travaux': [x for x in (s.get('drapeaux') or []) if isinstance(x, str) and x.startswith('maison-')][:24],
                  'sol': str(s.get('maisonSol', '') or '')[:31], 'mur': str(s.get('maisonMur', '') or '')[:31], 'meubles': meubles}
        dehors = [{'id': str(m.get('id', ''))[:39], 'x': int(_nombre(m.get('x'), 0, 95)), 'y': int(_nombre(m.get('y'), 0, 95)), **_tour(m)}
                  for m in (s.get('dehors') or []) if isinstance(m, dict) and m.get('id') and isinstance(s.get('domaine'), dict)][:80]      # (d'avant le domaine : à d'autres places)
        e = {'n': t, 'id': qui, 'nom': o.get('nom', '?'), 'champs': int(_nombre(s.get('champs'), 0, 20)), 'jardin': jardin, 'enclos': enclos,
             'maison': maison, 'facade': int(_nombre(s.get('facade'), 0, 99)), 'dehors': dehors,
             'domaine': _domaine_vue(s)}
        f = _ferme_vue(s, jardin)
        if f:
            e['ferme'] = f
        if qui == pid:
            e['moi'] = 1; e['lettres'] = len(o.get('boite') or [])
            a_moi = {'arroses': visites_attente(vis, pid, s), 'mots': int((vis['livres'].get(pid) or {}).get('nouveaux') or 0)}
        out.append(e)
    r = {'terrains': out}
    if a_moi and (a_moi['arroses'] or a_moi['mots']):
        r['visites'] = a_moi                                            # ce que les autres ont fait chez moi (visitesRecues, maison_plus.h)
    return r


def _objets_connus():
    try:
        with open(os.path.join(RACINE, 'objets.json'), encoding='utf-8') as f:
            return {o.get('id') for o in json.load(f).get('objets', [])}
    except (OSError, ValueError):
        return set()


def _quartier_api(quoi, d, pid, p):
    if quoi == 'quartier':
        return _quartier_vue(pid)
    if quoi in ('quartier_livre', 'quartier_mot', 'quartier_arroser'):
        return _visites_api(quoi, d, pid, p)
    if quoi == 'quartier_choisir':        # prendre un terrain libre (on quitte l'ancien)
        t = int(_nombre(d.get('terrain'), 0, NB_TERRAINS))
        if not t:
            raise JeuErreur("Ce terrain n'existe pas.")
        q = quartier_lire(); pris = q['terrains'].get(str(t))
        if pris and pris != pid:
            try:
                nom = partie_lire(pris).get('nom', '?')
            except JeuErreur:
                nom = '?'
            raise JeuErreur('Ce terrain est déjà à %s.' % nom)
        for k in [k for k, v in q['terrains'].items() if v == pid]:
            del q['terrains'][k]
        q['terrains'][str(t)] = pid; quartier_ecrire(q)
        journal('Village des Joueurs : %s prend le terrain %d' % (p.get('nom', '?'), t))
        return _quartier_vue(pid)
    if quoi == 'quartier_lettre':         # un mot (et un cadeau, si on veut) dans la boîte d'un voisin
        t = int(_nombre(d.get('terrain'), 0, NB_TERRAINS))
        texte = ' '.join(str(d.get('texte', '') or '').split())[:120]
        oid = str(d.get('objet', '') or '')[:31]
        if oid and oid not in _objets_connus():
            raise JeuErreur('Cadeau inconnu.')
        if not texte and not oid:
            raise JeuErreur('La lettre est vide.')
        qui = quartier_lire()['terrains'].get(str(t))
        if not qui:
            raise JeuErreur("Personne n'habite ici.")
        if qui == pid:
            raise JeuErreur("C'est ta propre boîte aux lettres !")
        o = partie_lire(qui); boite = o.setdefault('boite', [])
        if len(boite) >= 30:
            raise JeuErreur('Sa boîte aux lettres est pleine !')
        boite.append({'de': p.get('nom', '?'), 'texte': texte, 'objet': oid, 'n': 1 if oid else 0, 't': int(time.time())})
        partie_ecrire(qui, o)
        return {'ok': 1}
    if quoi == 'quartier_releve':         # ouvrir sa boîte : on reçoit tout, elle se vide
        lettres = p.get('boite') or []
        p['boite'] = []; partie_ecrire(pid, p)
        return {'lettres': lettres}
    raise JeuErreur('introuvable')


# ---------------------------------------------------------------------------------------------------------------
# Les concours des mini-jeux (source/minijeux.h, comme Animone 2D) : donnees/concours.json garde le meilleur score de chaque
# joueur pour la semaine ; en changeant de semaine, les trois premiers passent dans « precedent » et reçoivent leur prix
# (une fois) en allant voir le pupitre.
def _semaine():
    a, sem, _ = datetime.date.today().isocalendar()
    return '%d-S%02d' % (a, sem)


def concours_lire():
    try:
        with open(os.path.join(DONNEES, 'concours.json'), encoding='utf-8') as f:
            q = json.load(f)
    except (OSError, ValueError):
        q = {}
    for k in ('scores', 'precedent', 'reclame'):
        if not isinstance(q.get(k), dict):
            q[k] = {}
    q.setdefault('semaine', _semaine())
    if q['semaine'] != _semaine():
        q['precedent'] = {c: [pid for pid, _ in sorted(sc.items(), key=lambda x: -x[1])[:3]] for c, sc in q['scores'].items()}
        q['scores'] = {}; q['reclame'] = {}; q['semaine'] = _semaine()
    return q


def concours_ecrire(q):
    os.makedirs(DONNEES, exist_ok=True)
    c = os.path.join(DONNEES, 'concours.json')
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(q, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


def _concours_arcade():
    """Le classement de la semaine des jeux de la salle d'arcade : « arcade-<jeu> », ses prix dans arcade3d.json (la version publiée ; minijeuxCharger de source/minijeux.h)."""
    for dos in (publie_dossier(), RACINE):
        try:
            with open(os.path.join(dos, 'arcade3d.json'), encoding='utf-8') as f:
                return {'arcade-%s' % j['id']: {'id': 'arcade-%s' % j['id'], 'jeu': j['id'], 'nom': 'Semaine %s' % j.get('nom', ''), 'prix': [str(p) for p in j['prix']]}
                        for j in json.load(f).get('jeux', []) if isinstance(j, dict) and j.get('id') and isinstance(j.get('prix'), list) and j['prix']}
        except (OSError, ValueError, TypeError):
            continue
    return {}


def _concours_connus():
    q = _concours_arcade()
    try:
        with open(os.path.join(RACINE, 'minijeux.json'), encoding='utf-8') as f:
            q.update({c.get('id'): c for c in json.load(f).get('concours', []) if isinstance(c, dict)})
    except (OSError, ValueError):
        pass
    for dossier in (publie_dossier(), RACINE):          # ceux de la Place des Jeux (source/jeux3d.h) : « fete-<jeu> », les prix publiés
        try:
            with open(os.path.join(dossier, 'jeux3d.json'), encoding='utf-8') as f:
                j = json.load(f)
        except (OSError, ValueError):
            continue
        for k, v in j.items() if isinstance(j, dict) else ():
            if isinstance(v, dict) and isinstance(v.get('prix'), list) and v['prix']:
                q['fete-' + k] = {'id': 'fete-' + k, 'nom': v.get('nom', k), 'prix': [str(x) for x in v['prix']]}
        break
    return q


def _concours_api(quoi, d, pid, p):
    cid = str(d.get('concours', ''))[:24]
    co = _concours_connus()
    if cid not in co:
        raise JeuErreur("Ce concours n'existe pas.")
    q = concours_lire()
    if quoi == 'concours_score':          # on garde le meilleur score de la semaine de chaque joueur
        score = int(_nombre(d.get('score'), 0, 100000))
        sc = q['scores'].setdefault(cid, {})
        if score > sc.get(pid, -1):
            sc[pid] = score
        concours_ecrire(q)
        return {'ok': 1}
    sc = q['scores'].get(cid, {}); classement = []          # concours_classement : les 10 premiers ; mon prix, une fois
    for qui, v in sorted(sc.items(), key=lambda x: -x[1])[:10]:
        try:
            nom = partie_lire(qui).get('nom', '?')
        except JeuErreur:
            nom = '?'
        classement.append({'nom': nom, 'score': v})
    prix = ''; podium = q['precedent'].get(cid, [])
    if pid in podium and pid not in q['reclame'].get(cid, []):
        rang = podium.index(pid); lots = co[cid].get('prix') or []
        if rang < len(lots):
            prix = str(lots[rang])
        q['reclame'].setdefault(cid, []).append(pid)
        concours_ecrire(q)
    return {'classement': classement, 'prix': prix, 'semaine': q['semaine']}


# Les photos du village (album.h, proposition 9 de steve 2026-12-21) : un joueur partage une photo de son album (BMP 320 x 180) ;
# le panneau des photos du Village des Joueurs les montre toutes, avec des cœurs. donnees/photos-village/ : <n>.bmp et photos.json
# ({'n', 'liste': [{n, pid, nom, lieu, jour, t, aime: [pid…]}]}), les 60 dernières. L'admin peut en retirer une (/api/admin/photos).
PHOTOS_MAX = 60
_photos_verrou = threading.Lock()


def photos_dossier():
    return os.path.join(DONNEES, 'photos-village')


def photos_lire():
    try:
        with open(os.path.join(photos_dossier(), 'photos.json'), encoding='utf-8') as f:
            q = json.load(f)
    except (OSError, ValueError):
        q = {}
    if not isinstance(q.get('liste'), list):
        q['liste'] = []
    q.setdefault('n', 0)
    return q


def photos_ecrire(q):
    os.makedirs(photos_dossier(), exist_ok=True)
    c = os.path.join(photos_dossier(), 'photos.json')
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(q, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


def photo_bmp_ok(b):
    """Une vraie image BMP, petite (au plus 640 x 360)."""
    if len(b) < 54 or b[:2] != b'BM':
        return False
    w, h = int.from_bytes(b[18:22], 'little', signed=True), abs(int.from_bytes(b[22:26], 'little', signed=True))
    return 0 < w <= 640 and 0 < h <= 360


def photo_fichier(n):
    f = os.path.join(photos_dossier(), '%d.bmp' % int(n))
    return f if os.path.exists(f) else None


def photo_retirer(q, n):
    q['liste'] = [x for x in q['liste'] if x.get('n') != n]
    try:
        os.remove(os.path.join(photos_dossier(), '%d.bmp' % n))
    except OSError:
        pass


def _photos_api(quoi, d, pid, p):
    with _photos_verrou:
        q = photos_lire()
        if quoi == 'photo_partager':
            try:
                b = base64.b64decode(str(d.get('image', '')), validate=True)
            except ValueError:
                raise JeuErreur("Cette photo n'est pas lisible.")
            if not photo_bmp_ok(b):
                raise JeuErreur("Cette photo n'est pas lisible.")
            if sum(1 for x in q['liste'] if x.get('pid') == pid and time.time() - x.get('t', 0) < 3600) >= 5:
                raise JeuErreur('Cinq photos par heure au plus : reviens un peu plus tard !')
            q['n'] += 1; n = q['n']
            os.makedirs(photos_dossier(), exist_ok=True)
            with open(os.path.join(photos_dossier(), '%d.bmp' % n), 'wb') as f:
                f.write(b)
            q['liste'].append({'n': n, 'pid': pid, 'nom': p.get('nom', '?'), 'lieu': str(d.get('lieu', ''))[:47],
                               'jour': str(d.get('jour', ''))[:11], 't': int(time.time()), 'aime': []})
            while len(q['liste']) > PHOTOS_MAX:
                photo_retirer(q, q['liste'][0]['n'])
            photos_ecrire(q)
            return {'ok': 1, 'n': n}
        if quoi == 'photo_aimer':
            n = int(_nombre(d.get('photo'), 0, 1e9))
            x = next((x for x in q['liste'] if x.get('n') == n), None)
            if not x:
                raise JeuErreur("Cette photo n'est plus au panneau.")
            if pid in x['aime']:
                x['aime'].remove(pid)
            else:
                x['aime'].append(pid)
            photos_ecrire(q)
            return {'aime': len(x['aime']), 'moi': int(pid in x['aime'])}
        return {'photos': [{'n': x['n'], 'nom': x.get('nom', '?'), 'lieu': x.get('lieu', ''), 'jour': x.get('jour', ''),
                            'aime': len(x.get('aime', [])), 'moi': int(pid in x.get('aime', []))} for x in reversed(q['liste'])]}


def photos_admin(d):
    """L'admin : la liste des photos partagées ; {"retirer": n} en retire une."""
    with _photos_verrou:
        q = photos_lire()
        if d.get('retirer') is not None:
            photo_retirer(q, int(_nombre(d.get('retirer'), 0, 1e9)))
            photos_ecrire(q)
        return {'photos': [{'n': x['n'], 'nom': x.get('nom', '?'), 'lieu': x.get('lieu', ''), 'jour': x.get('jour', ''),
                            'aime': len(x.get('aime', []))} for x in reversed(q['liste'])]}


# Le raid du week-end (source/raid.h, comme Animone 2D) : un Animone géant (contenu raid.json) dont les PV sont partagés
# par tous les joueurs ; donnees/raid.json garde la semaine, les PV, qui a combattu et qui a reçu sa récompense.
def _contenu_json_liste(nom):
    try:
        with open(os.path.join(RACINE, nom), encoding='utf-8') as f:
            j = json.load(f)
        return [x for x in j if isinstance(x, dict)] if isinstance(j, list) else []
    except (OSError, ValueError):
        return []


def _contenu_json(nom):
    try:
        with open(os.path.join(RACINE, nom), encoding='utf-8') as f:
            j = json.load(f)
        return j if isinstance(j, dict) else {}
    except (OSError, ValueError):
        return {}


def calendrier_aujourdhui(sorte):
    """Un événement de cette sorte a-t-il lieu aujourd'hui (calendrier.json : « MM-JJ » tous les ans, « AAAA-MM-JJ » une fois) ?"""
    jour = time.strftime('%Y-%m-%d'); md = jour[5:]
    for e in _contenu_json('calendrier.json').get('evenements', []):
        if not isinstance(e, dict) or e.get('sorte') != sorte or e.get('actif') is False:
            continue
        du, au = str(e.get('du', '')), str(e.get('au', '') or e.get('du', ''))
        if len(du) == 10:
            if du <= jour <= (au if len(au) == 10 else du):
                return True
        elif len(du) == 5:
            au = au[-5:]
            if (du <= md <= au) if du <= au else (md >= du or md <= au):
                return True
    return False


def _raid_actif(cfg):
    if not cfg.get('actif'):
        return False
    jours = cfg.get('jours') or [5, 6]          # 0 = lundi ... 6 = dimanche
    return time.localtime().tm_wday in jours or calendrier_aujourdhui('raid')


def _raid_etat():
    cfg = _contenu_json('raid.json')
    semaine = time.strftime('%G-%V')
    c = os.path.join(DONNEES, 'raid.json')
    try:
        with open(c, encoding='utf-8') as f:
            st = json.load(f)
    except (OSError, ValueError):
        st = {}
    pv = int(_nombre(cfg.get('pv', 3000), 100, 10000000))
    if not isinstance(st, dict) or st.get('semaine') != semaine or st.get('espece') != cfg.get('espece'):
        st = {'semaine': semaine, 'espece': cfg.get('espece', ''), 'pvMax': pv, 'pv': pv, 'joueurs': {}, 'recus': []}
        _raid_ecrire(st)
    return cfg, st


def _raid_ecrire(st):
    os.makedirs(DONNEES, exist_ok=True)
    c = os.path.join(DONNEES, 'raid.json')
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(st, f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


def _raid_api(quoi, d, pid, p):
    cfg, st = _raid_etat()
    if quoi == 'raid_coup':
        if not _raid_actif(cfg):
            raise JeuErreur("Le raid n'a pas lieu aujourd'hui.")
        n = int(_nombre(d.get('degats'), 0, 100000))
        if st['pv'] > 0 and n > 0:
            st['pv'] = max(0, st['pv'] - n)
            j = st['joueurs'].setdefault(pid, {'nom': p.get('nom', '?'), 'degats': 0})
            j['degats'] += n; j['nom'] = p.get('nom', '?')
            _raid_ecrire(st)
            journal('Raid : %s fait %d dégâts, il reste %d PV' % (p.get('nom', '?'), n, st['pv']))
    elif quoi == 'raid_recompense':
        if st['pv'] > 0 or pid not in st['joueurs']:
            raise JeuErreur("La récompense attend que l'Animone géant soit vaincu (et il faut l'avoir combattu).")
        if pid in st['recus']:
            raise JeuErreur('Tu as déjà reçu ta récompense cette semaine.')
        st['recus'].append(pid); _raid_ecrire(st)
        return {'ok': 1, 'recompense': str(cfg.get('recompense', '')), 'argent': int(_nombre(cfg.get('argent', 0), 0, 999999))}
    jo = sorted(st['joueurs'].values(), key=lambda j: -j['degats'])[:6]
    return {'actif': _raid_actif(cfg), 'espece': cfg.get('espece', ''), 'niveau': int(_nombre(cfg.get('niveau', 40), 1, 100)),
            'pv': st['pv'], 'pvMax': st['pvMax'], 'texte': str(cfg.get('texte', '')), 'joueurs': jo,
            'moi': (st['joueurs'].get(pid) or {}).get('degats', 0), 'recu': pid in st['recus'],
            'recompense': str(cfg.get('recompense', '')), 'argent': int(_nombre(cfg.get('argent', 0), 0, 999999)), 'jours': cfg.get('jours') or [5, 6]}


# La Tour des défis (source/tour.h) : le classement des joueurs, le meilleur étage de chacun (lu dans les parties ;
# celui qui demande donne aussi son record, peut-être pas encore envoyé).
def _tour_classement(d, pid):
    liste = []
    for k, v in parties_toutes().items():
        sv = v.get('partie') if isinstance(v.get('partie'), dict) else {}
        etage = int(_nombre(sv.get('tourMax', 0), 0, 100000))
        if k == pid:
            etage = max(etage, int(_nombre(d.get('etage'), 0, 100000)))
        if etage > 0:
            liste.append({'nom': v.get('nom', '?'), 'etage': etage, 'moi': k == pid})
    liste.sort(key=lambda x: (-x['etage'], x['nom'].lower()))
    rang = next((i + 1 for i, x in enumerate(liste) if x['moi']), 0)
    return {'classement': liste[:10], 'rang': rang, 'joueurs': len(liste)}

# ---------------------------------------------------------------------------------------------------------------
# Le monde vivant partagé (source/vivant.h, comme Animone 2D) : contenu/vivant.json (copié d'Animone 2D) ; l'état dans
# donnees/vivant-etat.json. L'écosystème des zones (les Animones attrapés se font rares, les relâchés reviennent), les
# migrations de la semaine, les événements de zone, les fantômes des autres joueurs, le Grand Chantier, la place du marché,
# les codes trésor (/tresor/<code> : la page du QR code) et le Légendaire errant. Le jeu reçoit le résultat avec la présence
# (« vivant ») et son courrier (« courrier » : lettres et cadeaux, effacés par courrier_lu).
# (les mêmes valeurs par défaut qu'Animone 2D, serveur.py VIVANT_DEFAUT)
VIVANT_DEFAUT = {
    'ecosysteme': {'actif': True, 'capture': 6, 'relacher': 15, 'remontee': 3, 'min': 10, 'max': 160},
    'migrations': {'actif': True, 'parSemaine': 2, 'liste': []},
    'evenements': {'actif': True, 'toutesLesHeures': 3, 'minutes': 40, 'cartes': [], 'liste': [
        {'id': 'nuee', 'nom': 'Nuée', 'texte': "Des nuées d'Animones Brise tourbillonnent : ils sont partout !", 'types': ['brise'], 'taux': 2},
        {'id': 'orage', 'nom': "Orage d'étincelles", 'texte': "L'orage gronde : les Animones Étincelle sortent, et les brillants aussi !", 'types': ['etincelle'], 'brillant': 3},
        {'id': 'maree', 'nom': 'Marée basse', 'texte': "La mer s'est retirée : seuls les Animones Onde se montrent.", 'types': ['onde'], 'seul': True},
        {'id': 'brouillard', 'nom': 'Brouillard', 'texte': 'Un brouillard épais... des Animones Ombre rôdent, et on en croise plus souvent.', 'types': ['ombre'], 'taux': 1.6}]},
    'chantiers': {'actif': True, 'liste': []},
    'fantomes': {'actif': True, 'recompense': 300, 'cadeauProprio': 100, 'jours': 7},
    'marche': {'actif': True, 'parJoueur': 5},
    'legendaire': {'actif': True, 'minutes': 60, 'chance': 12, 'capture': 0.4, 'tours': 8, 'pauseJours': 7, 'recompense': 2000, 'cartes': [], 'liste': [
        {'esp': 'arcanciel', 'niveau': 45, 'indice': "Des arcs-en-ciel apparaissent sans pluie, là où il passe."},
        {'esp': 'eclipsar', 'niveau': 48, 'indice': "Le ciel s'assombrit en plein jour : les habitants parlent d'une éclipse qui marche."},
        {'esp': 'solflamme', 'niveau': 50, 'indice': "L'herbe est roussie en longues traînées, et il fait trop chaud pour la saison."},
        {'esp': 'lunombre', 'niveau': 50, 'indice': "La nuit, une deuxième lune glisse au ras des arbres..."}]},
}
_viv = {'etat': None}


def _borne(v, a, b, defaut):
    return int(_nombre(v, a, b, defaut))


def vivant_cfg():
    cfg = json.loads(json.dumps(VIVANT_DEFAUT))
    for k, v in _contenu_json('vivant.json').items():
        if isinstance(v, dict) and isinstance(cfg.get(k), dict):
            cfg[k].update(v)
        else:
            cfg[k] = v
    return cfg


def vivant_etat():
    if _viv['etat'] is None:
        try:
            with open(os.path.join(DONNEES, 'vivant-etat.json'), encoding='utf-8') as f:
                _viv['etat'] = json.load(f)
        except (OSError, ValueError):
            _viv['etat'] = {}
        for k, d in (('eco', {}), ('ecoT', {}), ('fant', []), ('battus', {}), ('chantiers', {}), ('marche', []), ('tresors', {}),
                     ('meteo', {}), ('leg', {}), ('pantheon', [])):
            _viv['etat'].setdefault(k, d)
    return _viv['etat']


def vivant_ecrire():
    os.makedirs(DONNEES, exist_ok=True)
    c = os.path.join(DONNEES, 'vivant-etat.json')
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(vivant_etat(), f, ensure_ascii=False)
    os.replace(c + '.tmp', c)


def carte_info(cid):
    """(nom, [espèces des rencontres]) d'une carte 3D (contenu/cartes/<id>.json)."""
    j = _contenu_json(os.path.join('cartes', re.sub(r'[^a-z0-9-]', '', str(cid)) + '.json'))
    return str(j.get('nom') or cid), [str(r.get('animone')) for r in (j.get('rencontres') or []) if isinstance(r, dict) and r.get('animone')]


def cartes_dehors():
    zones = _contenu_json('monde.json').get('zones', [])
    return [z['carte'] for z in zones if isinstance(z, dict) and z.get('carte') and not z.get('parent') and carte_info(z['carte'])[1]]


# ---------------------------------------------------------------- le temps du jeu (admin → Temps et météo, demande de steve 2026-12-20)
# Le NAS donne l'heure du jeu à toutes les consoles : l'heure réelle du NAS, ou une heure qui va plus vite (une journée en 20 min…),
# arrêtée, ou mise à la main. La météo de chaque carte est tirée par le jeu à partir de ce temps (meteoMaj, carte.h : une météo
# toutes les 3 heures du jeu) : elle est donc la même pour tous les joueurs en ligne. L'admin peut aussi mettre une météo partout.
# donnees/temps.json : vitesse (1 = temps réel, 0 = arrêté), ref_jeu (None = l'horloge du NAS) et ref_reel, meteo et meteo_fin.
TEMPS_METEOS = ('beau', 'pluie', 'orage', 'neige', 'brume', 'petales', 'feuilles', 'lucioles')


def _temps_fichier():
    return os.path.join(DONNEES, 'temps.json')


def temps_reglages():
    try:
        with open(_temps_fichier(), encoding='utf-8') as f:
            r = json.load(f)
    except (OSError, ValueError):
        r = {}
    if not isinstance(r, dict):
        r = {}
    r['vitesse'] = _nombre(r.get('vitesse'), 0, 1440, 1)
    if not isinstance(r.get('ref_jeu'), (int, float)):
        r['ref_jeu'] = None
    r['ref_reel'] = _nombre(r.get('ref_reel'), 0, 1e12, 0)
    r['meteo'] = str(r.get('meteo') or '')[:15]
    r['meteo_fin'] = _nombre(r.get('meteo_fin'), 0, 1e12, 0)
    return r


def _temps_ecrire(r):
    os.makedirs(DONNEES, exist_ok=True)
    with open(_temps_fichier() + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(r, f, ensure_ascii=False, indent=1)
    os.replace(_temps_fichier() + '.tmp', _temps_fichier())


def _horloge_nas():
    """Les secondes de l'horloge du NAS, comme sur une pendule (son fuseau compris) : l'heure du jeu « en temps réel »."""
    return time.time() + time.localtime().tm_gmtoff


def temps_jeu(r=None):
    """Le temps du jeu en secondes (heure du jeu = ce nombre modulo 86 400, divisé par 3 600)."""
    r = r or temps_reglages()
    if r['ref_jeu'] is None:
        return _horloge_nas()
    return r['ref_jeu'] + (time.time() - r['ref_reel']) * r['vitesse']


def temps_vue(r=None):
    """Ce que le jeu reçoit (présence et /api/temps) : s = le temps du jeu, v = sa vitesse, m = la météo partout (mr secondes)."""
    r = r or temps_reglages()
    out = {'s': round(temps_jeu(r), 2), 'v': r['vitesse']}
    if r['meteo'] and r['meteo_fin'] > time.time():
        out['m'] = r['meteo']; out['mr'] = int(r['meteo_fin'] - time.time())
    return out


def temps_admin(d):
    """Admin → Temps et météo : régler la vitesse, l'heure, revenir au temps réel, une météo partout."""
    r = temps_reglages(); act = d.get('action'); maintenant = time.time()
    if act == 'vitesse':                  # le temps du jeu continue d'où il est, à la nouvelle vitesse
        s = temps_jeu(r)
        r['vitesse'] = round(_nombre(d.get('vitesse'), 0, 1440, 1), 3); r['ref_jeu'] = s; r['ref_reel'] = maintenant
        journal('Admin : le temps du jeu va %s' % ('arrêté' if not r['vitesse'] else 'x%g' % r['vitesse']))
    elif act == 'heure':                  # mettre l'heure du jeu (le jour suivant si c'est plus tôt : le temps ne recule pas)
        h = _nombre(d.get('heure'), 0, 23.999, 12); s = temps_jeu(r)
        n = (s // 86400) * 86400 + h * 3600
        if n < s:
            n += 86400
        r['ref_jeu'] = n; r['ref_reel'] = maintenant
        journal('Admin : l\'heure du jeu mise à %dh%02d' % (int(h), int(h * 60) % 60))
    elif act == 'reel':                   # l'heure du NAS, à vitesse normale (comme au début)
        r['ref_jeu'] = None; r['vitesse'] = 1; r['ref_reel'] = 0
        journal('Admin : le jeu revient à l\'heure réelle')
    elif act == 'meteo':
        m = str(d.get('meteo') or '')
        if m in ('', 'auto'):
            r['meteo'] = ''; r['meteo_fin'] = 0
        elif m in TEMPS_METEOS:
            r['meteo'] = m; r['meteo_fin'] = maintenant + 60 * _nombre(d.get('minutes'), 1, 7 * 1440, 60)
        else:
            raise MajErreur('Météo inconnue : %s' % m)
        journal('Admin : météo partout : %s' % (r['meteo'] or 'comme les cartes'))
    if act in ('vitesse', 'heure', 'reel', 'meteo'):
        _temps_ecrire(r)
    s = temps_jeu(r)
    return dict(temps_vue(r), reel=int(r['ref_jeu'] is None), heure=round((s % 86400) / 3600, 4), jour=int(s // 86400),
                meteos=list(TEMPS_METEOS), enligne=len(_en_ligne()),
                cartes={k: {'meteo': v['meteo'], 'reste': int(v['fin'] - time.time())} for k, v in vivant_etat()['meteo'].items() if v.get('fin', 0) > time.time()})


# ---------------------------------------------------------------- jouer ensemble (comme Animone 2D, « Jouer ensemble » de l'admin)
# Quatre petites choses entre joueurs, toutes réglables (donnees/multijoueur/reglages.json) :
#  - « Rejoindre un ami » : dans « Qui joue ? », on va directement à côté d'un joueur en ligne ;
#  - les arrivées : un petit message dans le jeu quand quelqu'un se connecte ou s'en va ;
#  - « Jouer à deux » sur la même console (une deuxième manette) : le jeu fait tout, le NAS dit seulement si c'est permis ;
#  - le renfort : pendant un combat difficile, on appelle l'Animone d'un ami (même pas connecté), il reçoit un petit cadeau.
MULTI_DEFAUT = {'rejoindre': True, 'rj_visitee': True, 'rj_prix': 0, 'rj_interdites': [], 'rj_refus': [],
                'arrivees': True, 'arr_son': True, 'arr_delai': 30,
                'duo': True, 'duo_distance': 8,
                'renfort': True, 'rf_jour': 1, 'rf_tours': 3, 'rf_ecart': 2, 'rf_difficile': 3, 'rf_cadeau': 50, 'rf_refus': []}
MULTI_CARTES_JAMAIS = ('ferme', 'ma-maison', 'ma-maison-etage', 'ma-maison-sous-sol', 'ma-maison-chambre', 'ma-maison-veranda', 'ma-maison-etage-2',
                       'ma-maison-grenier', 'ma-maison-cave')   # la maison et la ferme de chacun sont à lui


def _multi_fichier(nom):
    return os.path.join(DONNEES, 'multijoueur', nom)


def multi_reglages():
    try:
        with open(_multi_fichier('reglages.json'), encoding='utf-8') as f:
            r = json.load(f)
    except (OSError, ValueError):
        r = {}
    if not isinstance(r, dict):
        r = {}
    for k, v in MULTI_DEFAUT.items():
        r.setdefault(k, list(v) if isinstance(v, list) else v)
    return r


def _multi_ecrire(nom, j):
    os.makedirs(_multi_fichier(''), exist_ok=True)
    with open(_multi_fichier(nom + '.tmp'), 'w', encoding='utf-8') as f:
        json.dump(j, f, ensure_ascii=False, indent=1)
    os.replace(_multi_fichier(nom + '.tmp'), _multi_fichier(nom))


def multi_journal():
    try:
        with open(_multi_fichier('renforts.json'), encoding='utf-8') as f:
            j = json.load(f)
        return j if isinstance(j, list) else []
    except (OSError, ValueError):
        return []


def multi_rejoignable(a, reg=None):
    """Peut-on rejoindre ce joueur là où il est ?"""
    reg = reg or multi_reglages()
    c = (a.get('carte') or '').split('#')[0]             # (« ferme#3 » : le domaine du terrain 3)
    return bool(reg['rejoindre'] and c and c not in MULTI_CARTES_JAMAIS and not c.startswith(('tour-etage-', 'trajet-'))
                and c not in reg['rj_interdites'] and a['id'] not in reg['rj_refus'])


def _renfort_reste(p, reg):
    r = p.get('renfort') or {}
    deja = r.get('n', 0) if r.get('jour') == time.strftime('%Y-%m-%d') else 0
    return max(0, int(reg['rf_jour']) - deja)


def multi_vue(p, r, reg=None):
    """Les réglages que le jeu doit connaître (dans chaque réponse de présence)."""
    reg = reg or multi_reglages()
    r['multi'] = {'rj': int(bool(reg['rejoindre'])), 'rjv': int(bool(reg['rj_visitee'])), 'rjp': reg['rj_prix'],
                  'arr': int(bool(reg['arrivees'])), 'arrs': int(bool(reg['arr_son'])), 'arrd': reg['arr_delai'],
                  'duo': int(bool(reg['duo'])), 'duod': reg['duo_distance'],
                  'rf': int(bool(reg['renfort'])), 'rft': reg['rf_tours'], 'rfe': reg['rf_ecart'], 'rfd': reg['rf_difficile'],
                  'rfr': _renfort_reste(p, reg)}


def _multi_meilleur(q):
    """L'Animone le plus fort de l'équipe d'un joueur (dans sa dernière sauvegarde)."""
    eq = [m for m in ((q.get('partie') or {}).get('equipe') or []) if isinstance(m, dict) and m.get('animone')]
    if not eq:
        return None
    m = max(eq, key=lambda m: _nombre(m.get('niveau'), 1, 100, 1))
    return {k: m[k] for k in ('animone', 'niveau', 'xp', 'surnom', 'brillant', 'car', 'tc', 'lg', 'va', 'amitie') if k in m}


def multi_admin(d):
    """« Jouer ensemble » de l'admin : les réglages, et les derniers renforts."""
    reg = multi_reglages()
    ps = parties_toutes()
    if d.get('action') == 'reglages':
        for k in ('rejoindre', 'rj_visitee', 'arrivees', 'arr_son', 'duo', 'renfort'):
            if k in d:
                reg[k] = bool(d[k])
        for k, a_, b_ in (('rj_prix', 0, 100000), ('arr_delai', 0, 600), ('duo_distance', 3, 30), ('rf_jour', 0, 20), ('rf_tours', 1, 20),
                          ('rf_ecart', -20, 50), ('rf_difficile', -50, 50), ('rf_cadeau', 0, 100000)):
            if k in d:
                reg[k] = int(_nombre(d[k], a_, b_, MULTI_DEFAUT[k]))
        if isinstance(d.get('rj_interdites'), list):
            reg['rj_interdites'] = [str(x).strip()[:48] for x in d['rj_interdites'] if str(x).strip()][:300]
        for k in ('rj_refus', 'rf_refus'):
            if isinstance(d.get(k), list):
                reg[k] = [str(x)[:20] for x in d[k] if str(x) in ps][:200]
        _multi_ecrire('reglages.json', reg)
        return {'ok': 1}
    if d.get('action') == 'oublier':
        _multi_ecrire('renforts.json', [])
        return {'ok': 1}
    enligne = {k: v for k, v in _presence.items() if time.time() - v['t'] <= PRESENCE_DUREE}
    return {'reglages': reg, 'renforts': list(reversed(multi_journal()))[:60],
            'cartes': [c.get('id', '') for c in (_contenu_json_liste('cartes/liste.json'))],
            'parties': [{'id': k, 'nom': q.get('nom', '?'), 'enligne': int(k in enligne), 'lieu': (enligne.get(k) or {}).get('lieu', '')}
                        for k, q in sorted(ps.items(), key=lambda kq: kq[1].get('nom', '').lower())]}


def _multi_api(quoi, d, pid, p, maintenant):
    reg = multi_reglages()
    if quoi == 'rejoindre':           # où est ce joueur, à l'instant (pour aller à côté de lui) ?
        if not reg['rejoindre']:
            raise JeuErreur("« Rejoindre un ami » est éteint dans l'admin.")
        a = _presence.get(str(d.get('vers', '')))
        if not a or maintenant - a['t'] > PRESENCE_DUREE or a['id'] == pid:
            raise JeuErreur("Ce joueur n'est plus en ligne.")
        if not multi_rejoignable(a, reg):
            raise JeuErreur("On ne peut pas rejoindre %s là où il est." % a['nom'])
        return {'carte': a['carte'], 'x': a['x'], 'z': a['z'], 'nom': a['nom'], 'lieu': a.get('lieu', '')}
    if not reg['renfort']:
        raise JeuErreur("Le renfort est éteint dans l'admin.")
    if quoi == 'renfort_liste':       # les amis qui peuvent venir en renfort : chacun prête son Animone le plus fort
        enligne = {k for k, v in _presence.items() if maintenant - v['t'] <= PRESENCE_DUREE}
        out = []
        for qid, q in parties_toutes().items():
            if qid == pid or qid in reg['rf_refus']:
                continue
            m = _multi_meilleur(q)
            if m:
                out.append({'id': qid, 'nom': q.get('nom', '?'), 'enligne': int(qid in enligne), 'mon': m})
        out.sort(key=lambda x: (-x['enligne'], x['nom'].lower()))
        return {'amis': out[:8], 'reste': _renfort_reste(p, reg)}
    # renfort_appel : on le note, et l'ami reçoit un petit cadeau par courrier
    if _renfort_reste(p, reg) <= 0:
        raise JeuErreur("Tu as déjà appelé un renfort aujourd'hui. Reviens demain !")
    qid = str(d.get('ami', ''))
    try:
        q = partie_lire(qid)
    except JeuErreur:
        q = None
    if not q or qid == pid or qid in reg['rf_refus']:
        raise JeuErreur("Cet ami ne peut pas venir.")
    m = _multi_meilleur(q)
    if not m:
        raise JeuErreur("%s n'a pas d'Animone à prêter." % q.get('nom', '?'))
    jour = time.strftime('%Y-%m-%d')
    r = p.get('renfort') or {}
    p['renfort'] = {'jour': jour, 'n': (r.get('n', 0) if r.get('jour') == jour else 0) + 1}
    partie_ecrire(pid, p)
    nom_m = m.get('surnom') or m.get('animone', 'Animone')
    lettre = {'de': p['nom'][:24], 'texte': "%s a appelé %s en renfort pendant un combat difficile ! Merci pour le coup de main." % (p['nom'], nom_m)}
    if reg['rf_cadeau'] > 0:
        lettre['argent'] = reg['rf_cadeau']
    courrier_ajouter(qid, q, lettre)
    j = multi_journal()
    j.append({'t': int(maintenant), 'de': p['nom'], 'ami': q.get('nom', '?'), 'mon': nom_m, 'niv': m.get('niveau', 1),
              'carte': (_presence.get(pid) or {}).get('lieu', '')})
    _multi_ecrire('renforts.json', j[-200:])
    return {'ok': 1, 'nom': q.get('nom', '?'), 'mon': m, 'reste': _renfort_reste(p, reg)}


def courrier_ajouter(pid, p, m):
    m.setdefault('id', secrets.token_hex(5))
    m.setdefault('t', int(time.time()))
    p.setdefault('courrier', []).append(m)
    p['courrier'] = p['courrier'][-20:]
    partie_ecrire(pid, p)


# --- l'écosystème
def eco_pop(st, carte, esp, cfg):
    v = st['eco'].setdefault(carte, {}).get(esp)
    if v is None:
        return 100.0
    h = max(0.0, (time.time() - st['ecoT'].get(carte, time.time())) / 3600.0)
    r = float(cfg.get('remontee', 3)) * h
    return min(v + r, 100.0) if v < 100 else max(v - r, 100.0)


def eco_changer(carte, esp, delta):
    cfg = vivant_cfg().get('ecosysteme', {})
    if not cfg.get('actif', True) or not carte or not esp:
        return
    st = vivant_etat()
    for e in list(st['eco'].get(carte, {})):
        st['eco'][carte][e] = round(eco_pop(st, carte, e, cfg), 1)
    v = eco_pop(st, carte, esp, cfg) + delta
    st['eco'].setdefault(carte, {})[esp] = round(max(float(cfg.get('min', 10)), min(float(cfg.get('max', 160)), v)), 1)
    st['ecoT'][carte] = time.time()
    vivant_ecrire()


def eco_vue(carte):
    cfg = vivant_cfg().get('ecosysteme', {})
    if not cfg.get('actif', True):
        return {}, {}
    st = vivant_etat()
    ici = {e: int(eco_pop(st, carte, e, cfg)) for e in st['eco'].get(carte, {})}
    ici = {e: v for e, v in ici.items() if abs(v - 100) >= 3}
    zones = {}
    for c in st['eco']:
        pops = [eco_pop(st, c, e, cfg) for e in st['eco'][c]]
        if any(x < 60 for x in pops):
            zones[c] = -1
        elif any(x > 130 for x in pops):
            zones[c] = 1
    return ici, zones


# --- les migrations de la semaine (les mêmes pour tous)
def migrations_semaine():
    import random
    cfg = vivant_cfg().get('migrations', {})
    liste = [m for m in (cfg.get('liste') or []) if isinstance(m, dict) and m.get('espece') and m.get('cartes')]
    if not cfg.get('actif', True) or not liste:
        return []
    rnd = random.Random('migr' + time.strftime('%G-%V'))
    out = []
    for m in rnd.sample(liste, min(len(liste), _borne(cfg.get('parSemaine'), 0, 10, 2))):
        out.append({'esp': m['espece'], 'carte': rnd.choice(m['cartes']), 'nmin': _borne(m.get('nmin'), 1, 100, 5), 'nmax': _borne(m.get('nmax'), 1, 100, 10),
                    'poids': _borne(m.get('poids'), 1, 200, 12), 'texte': str(m.get('texte', ''))[:120]})
    return out


# --- les événements de zone : un créneau toutes les N heures, tiré au sort (le même pour tous)
def evenement_actuel():
    import random
    st, cfg = vivant_etat(), vivant_cfg().get('evenements', {})
    f = st.get('evtForce')
    if f and f.get('fin', 0) > time.time():
        return f
    if not cfg.get('actif', True):
        return None
    liste = [e for e in (cfg.get('liste') or []) if isinstance(e, dict) and e.get('id')]
    cartes = [c for c in (cfg.get('cartes') or []) if c] or cartes_dehors()
    if not liste or not cartes:
        return None
    per = max(0.5, float(cfg.get('toutesLesHeures', 3) or 3)) * 3600
    duree = _borne(cfg.get('minutes'), 5, 600, 40) * 60
    creneau = int(time.time() // per)
    rnd = random.Random('evt%d' % creneau)
    debut = creneau * per + rnd.random() * max(0, per - duree)
    if not debut <= time.time() < debut + duree:
        return None
    e = dict(rnd.choice(liste))
    e['carte'] = e.get('carte') or rnd.choice(e.get('cartes') or cartes)
    e['fin'] = debut + duree
    return e


def evenement_public(e):
    if not e:
        return None
    return {'id': str(e.get('id', '')), 'nom': str(e.get('nom', 'Événement'))[:40], 'texte': str(e.get('texte', ''))[:190],
            'carte': e['carte'], 'carteNom': carte_info(e['carte'])[0][:40], 'reste': int(e['fin'] - time.time()),
            'types': [str(t) for t in (e.get('types') or [])][:6], 'seul': bool(e.get('seul')),
            'brillant': float(e.get('brillant', 1) or 1), 'taux': float(e.get('taux', 1) or 1)}


# --- les fantômes : l'équipe d'un joueur, laissée sur la carte qu'il vient de quitter
def fantome_noter(pid, p, carte):
    cfg = vivant_cfg().get('fantomes', {})
    if not cfg.get('actif', True) or not carte or not carte_info(carte)[1]:
        return
    eq = [m for m in ((p.get('partie') or {}).get('equipe') or []) if isinstance(m, dict) and m.get('animone')][:6]
    if not eq:
        return
    st = vivant_etat()
    jours = 86400 * _borne(cfg.get('jours'), 1, 60, 7)
    st['fant'] = [f for f in st['fant'] if not (f['pid'] == pid and f['carte'] == carte) and time.time() - f['t'] < jours]
    st['fant'].append({'id': secrets.token_hex(4), 'pid': pid, 'nom': p.get('nom', '?')[:24], 'carte': carte,
                       'equipe': ', '.join('%s:%d' % (m['animone'], _borne(m.get('niveau'), 1, 100, 5)) for m in eq), 't': time.time()})
    st['fant'] = st['fant'][-80:]
    vivant_ecrire()


def fantomes_vue(pid, carte):
    if not vivant_cfg().get('fantomes', {}).get('actif', True):
        return []
    st, jour = vivant_etat(), time.strftime('%Y-%m-%d')
    battus = st['battus'].get(pid, {})
    return [{'id': f['id'], 'nom': f['nom'], 'equipe': f['equipe']}
            for f in reversed(st['fant']) if f['carte'] == carte and f['pid'] != pid and battus.get(f['id']) != jour][:3]


# --- le Grand Chantier
def chantier_courant():
    cfg = vivant_cfg().get('chantiers', {})
    if not cfg.get('actif', True):
        return None, None
    st = vivant_etat()
    for ch in cfg.get('liste') or []:
        if isinstance(ch, dict) and ch.get('id') and not st['chantiers'].get(ch['id'], {}).get('fini'):
            return ch, st['chantiers'].setdefault(ch['id'], {'donne': {}, 'qui': {}})
    return None, None


def chantier_avance(ch, cst):
    tot = don = 0
    for k, n in (ch.get('besoins') or {}).items():
        n = _borne(n, 1, 10 ** 7, 1); tot += n; don += min(n, int(cst['donne'].get(k, 0)))
    return int(100 * don / tot) if tot else 0


# --- le Légendaire errant : un seul pour tous ; il change de zone toutes les N minutes ; le premier qui l'attrape entre au Panthéon
def _leg_region(carte):
    m = _contenu_json('monde.json')
    zr = next((z.get('region') for z in m.get('zones', []) if z.get('carte') == carte), None)
    return next((str(r.get('nom', '')) for r in m.get('regions', []) if isinstance(r, dict) and r.get('id') == zr), '')


def legendaire_maj(forcer_depart=False):
    import random
    cfg = vivant_cfg().get('legendaire', {})
    if not cfg.get('actif', True):
        return None, cfg
    liste = [x for x in (cfg.get('liste') or []) if isinstance(x, dict) and x.get('esp')]
    zones = [str(c) for c in (cfg.get('cartes') or []) if str(c).strip()] or cartes_dehors()
    if not liste or not zones:
        return None, cfg
    lg, now, change = vivant_etat()['leg'], time.time(), False
    pause = _borne(cfg.get('pauseJours'), 0, 60, 7) * 86400
    if not lg.get('esp') or (lg.get('pris') and now - lg['pris'].get('t', now) >= pause):
        n = int(lg.get('cycle', 0)) + 1
        x = liste[(n - 1) % len(liste)]
        lg.clear()
        lg.update(cycle=n, esp=str(x['esp']), niveau=_borne(x.get('niveau'), 1, 100, 45), indice=str(x.get('indice', '')),
                  zone=random.choice(zones), prochain=0, debut=now, vu=None, pris=None)
        change = True
    force = lg.get('force') == lg.get('zone') and now < lg.get('prochain', 0)     # posé par le Maître du jeu sur une carte hors de la liste
    if not lg.get('pris') and (forcer_depart or now >= lg.get('prochain', 0) or (lg.get('zone') not in zones and not force)):
        lg['zone'] = random.choice([z for z in zones if z != lg.get('zone')] or zones)
        lg['prochain'] = now + _borne(cfg.get('minutes'), 5, 1440, 60) * 60
        change = True
    if change:
        vivant_ecrire()
    return lg, cfg


def legendaire_vue(carte):
    lg, cfg = legendaire_maj()
    if not lg:
        return None
    r = {'cycle': lg['cycle'], 'esp': lg['esp'], 'niv': lg['niveau'], 'indice': lg.get('indice', ''), 'region': _leg_region(lg['zone']),
         'chance': _borne(cfg.get('chance'), 1, 1000, 12), 'capture': float(cfg.get('capture', 0.4) or 0.4), 'tours': _borne(cfg.get('tours'), 2, 50, 8)}
    if lg.get('pris'):
        r['pris'] = lg['pris'].get('nom', '?')
        r['retour'] = int(max(0, lg['pris'].get('t', 0) + _borne(cfg.get('pauseJours'), 0, 60, 7) * 86400 - time.time()))
    else:
        r['reste'] = int(max(0, lg.get('prochain', 0) - time.time()))
        if carte == lg['zone']:
            r['ici'] = 1
    if lg.get('vu'):
        r['vu'] = {'nom': lg['vu'].get('nom', '?'), 'lieu': lg['vu'].get('lieu', ''), 'il': int(time.time() - lg['vu'].get('t', time.time()))}
    return r


def vivant_vue(pid, carte):
    """Ce que le jeu reçoit du monde vivant avec sa présence."""
    eco, zones = eco_vue(carte)
    migr = [m for m in migrations_semaine() if m['carte'] == carte]
    r = {'carte': carte, 'eco': eco, 'zones': zones, 'migr': [{k: m[k] for k in ('esp', 'nmin', 'nmax', 'poids')} for m in migr]}
    if migr:
        r['migrTexte'] = migr[0]['texte'] or 'Des Animones de passage ont été vus par ici cette semaine !'
    e = evenement_public(evenement_actuel())
    if e:
        r['evt'] = e
    mt = vivant_etat()['meteo'].get(carte)
    if mt and mt.get('fin', 0) > time.time():
        r['meteo'] = {'carte': carte, 'meteo': mt['meteo'], 'reste': int(mt['fin'] - time.time())}
    f = fantomes_vue(pid, carte)
    if f:
        r['fant'] = f
    fin = [k for k, v in vivant_etat()['chantiers'].items() if v.get('fini')]
    if fin:
        r['chFinis'] = fin
    ch, cst = chantier_courant()            # le chantier en cours, vu en 3D (contenu/chantiers3d.json : son échafaudage monte)
    if ch:
        r['chantier'] = {'id': ch['id'], 'nom': str(ch.get('nom', 'Grand Chantier'))[:40], 'avance': chantier_avance(ch, cst)}
    lg = legendaire_vue(carte)
    if lg:
        r['leg'] = lg
    return r


# --- les codes trésor (un QR code imprimé et caché dans la maison ; créés dans l'admin)
def tresor_donner(t, qpid, q):
    if not t.get('actif', True):
        return None, "Ce trésor n'est plus actif."
    if qpid in t.setdefault('trouve', {}):
        return None, "%s a déjà trouvé ce trésor !" % q.get('nom', '?')
    if t.get('max') and len(t['trouve']) >= int(t['max']):
        return None, "Ce trésor a déjà été trouvé par tout le monde !"
    t['trouve'][qpid] = time.time()
    m = {'de': 'Chasse au trésor', 'texte': str(t.get('texte') or "Bravo, tu as trouvé le trésor « %s » !" % t.get('nom', ''))[:300]}
    if isinstance(t.get('objets'), dict) and t['objets']:
        m['objets'] = {o: _borne(n, 1, 99, 1) for o, n in t['objets'].items()}
    if _borne(t.get('argent'), 0, 10 ** 6, 0):
        m['argent'] = _borne(t.get('argent'), 0, 10 ** 6, 0)
    if isinstance(t.get('animone'), dict) and t['animone'].get('espece'):
        m['animone'] = {'espece': t['animone']['espece'], 'niveau': _borne(t['animone'].get('niveau'), 1, 100, 5), 'brillant': int(bool(t['animone'].get('brillant')))}
    if t.get('oeuf'):
        m['oeuf'] = str(t['oeuf'])[:32]
    courrier_ajouter(qpid, q, m)
    vivant_ecrire()
    journal('Trésor : %s trouve %s' % (q.get('nom', '?'), t.get('nom', '')))
    return "Bravo ! Le trésor « %s » t'attend dans ton courrier." % t.get('nom', ''), None


def page_tresor(code, choix=None):
    """La page qu'ouvre le QR code : on choisit qui a trouvé le trésor."""
    with _jeu_verrou:
        t = vivant_etat()['tresors'].get(code)
        css = ('<style>body{font-family:system-ui,sans-serif;background:#fff6ea;color:#4a3550;text-align:center;padding:24px}'
               'h1{font-size:2em}button{font-size:1.3em;margin:8px;padding:14px 26px;border-radius:18px;border:0;background:#ffb3d1;color:#4a3550}'
               '.ok{background:#c8f0c8;padding:18px;border-radius:18px;font-size:1.3em}</style>')
        ps = parties_toutes()
        if not t or not t.get('actif', True):
            corps = '<h1>🗝️</h1><p>Ce trésor est introuvable... ou il a déjà été rangé.</p>'
        elif choix:
            q = ps.get(choix)
            msg, err = tresor_donner(t, choix, q) if q else (None, 'Partie introuvable.')
            corps = '<h1>🎉</h1><p class="ok">%s</p><p>Ouvre le jeu : la récompense arrive dans le courrier.</p>' % html.escape(msg or err)
        else:
            deja = t.get('trouve', {})
            boutons = ''.join('<form method="post" style="display:inline"><input type="hidden" name="partie" value="%s"><button%s>%s%s</button></form>' % (
                html.escape(k), ' disabled' if k in deja else '', html.escape(q.get('nom', '?')), ' ✓' if k in deja else '')
                for k, q in sorted(ps.items(), key=lambda z: z[1].get('nom', '').lower()))
            corps = '<h1>💎 %s</h1><p>%s</p><p><b>Qui a trouvé le trésor ?</b></p>%s' % (
                html.escape(t.get('nom', 'Trésor')), html.escape(t.get('indice', '')), boutons or '<p>Aucune partie sur le NAS.</p>')
    return ('<!doctype html><html lang="fr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
            '<title>Trésor</title>%s</head><body>%s</body></html>' % (css, corps)).encode('utf-8')


def _texte_veut(v):
    if v.get('genre') == 'pieces':
        return '%d pièces' % v.get('nombre', 0)
    noms = {o.get('id'): o.get('nom', o.get('id')) for o in _contenu_json('objets.json').get('objets', []) if isinstance(o, dict)}
    return '%s%s' % (noms.get(v.get('id'), v.get('id', '?')), ' x%d' % v['nombre'] if v.get('nombre', 1) > 1 else '')


def _courrier_don(qpid, q, don, texte):
    m = {'de': 'La place du marché', 'texte': texte}
    g = don.get('genre')
    if g == 'animone' and isinstance(don.get('mon'), dict):
        m['mon'] = don['mon']
    elif g == 'objet':
        m['objets'] = {don.get('id', ''): _borne(don.get('nombre'), 1, 99, 1)}
    elif g == 'pieces':
        m['argent'] = _borne(don.get('nombre'), 1, 10 ** 7, 1)
    courrier_ajouter(qpid, q, m)


def _vivant_api(quoi, d, pid, p):
    st = vivant_etat()
    if quoi == 'courrier_lu':                 # le jeu a ouvert ses lettres (et donné les cadeaux) : on les retire
        lus = {str(x) for x in (d.get('ids') or [])}
        avant = len(p.get('courrier') or [])
        p['courrier'] = [m for m in (p.get('courrier') or []) if m.get('id') not in lus]
        if len(p['courrier']) != avant:
            partie_ecrire(pid, p)
        return {'ok': 1}
    if quoi == 'vivant_capture':
        eco_changer(str(d.get('carte', ''))[:48], str(d.get('esp', ''))[:32], -float(vivant_cfg()['ecosysteme'].get('capture', 6)))
        return {'ok': 1}
    if quoi == 'vivant_relacher':
        eco_changer(str(d.get('carte', ''))[:48], str(d.get('esp', ''))[:32], float(vivant_cfg()['ecosysteme'].get('relacher', 15)))
        journal('Monde vivant : %s relâche %s à %s' % (p.get('nom', '?'), d.get('esp'), d.get('carte')))
        return {'ok': 1}
    if quoi == 'vivant_fantome':              # un fantôme battu : un mot (et un petit cadeau) pour son joueur
        cfg = vivant_cfg().get('fantomes', {})
        f = next((x for x in st['fant'] if x['id'] == str(d.get('fantome', ''))), None)
        if not f:
            return {'ok': 1}
        st['battus'].setdefault(pid, {})[f['id']] = time.strftime('%Y-%m-%d')
        try:
            q = partie_lire(f['pid'])
            m = {'de': p.get('nom', '?')[:24], 'texte': "%s a croisé ton fantôme à %s, et l'a battu ! Ton équipe a bien résisté." % (p.get('nom', '?'), carte_info(f['carte'])[0])}
            if _borne(cfg.get('cadeauProprio'), 0, 99999, 100):
                m['argent'] = _borne(cfg.get('cadeauProprio'), 0, 99999, 100)
            courrier_ajouter(f['pid'], q, m)
        except JeuErreur:
            pass
        vivant_ecrire()
        return {'ok': 1, 'recompense': _borne(cfg.get('recompense'), 0, 100000, 300)}
    if quoi == 'chantier_etat':
        ch, cst = chantier_courant()
        if not ch:
            return {'message': "Pas de chantier en ce moment. Reviens plus tard !"}
        besoins, tot, don = [], 0, 0
        for k, n in (ch.get('besoins') or {}).items():
            n = _borne(n, 1, 10 ** 7, 1); dd = min(n, int(cst['donne'].get(k, 0)))
            besoins.append({'objet': k, 'total': n, 'donne': dd, 'manque': n - dd}); tot += n; don += dd
        return {'chantier': {'id': ch['id'], 'nom': str(ch.get('nom', 'Grand Chantier'))[:40], 'texte': str(ch.get('texte', ''))[:120],
                             'avance': int(100 * don / tot) if tot else 0}, 'besoins': besoins}
    if quoi == 'chantier_deposer':
        ch, cst = chantier_courant()
        if not ch:
            raise JeuErreur("Pas de chantier en ce moment.")
        k = str(d.get('objet', ''))
        besoin = _borne((ch.get('besoins') or {}).get(k), 0, 10 ** 7, 0)
        pris = max(0, min(_borne(d.get('nombre'), 0, 10 ** 7, 0), besoin - int(cst['donne'].get(k, 0))))
        if not pris:
            return {'pris': 0, 'message': "Le chantier n'en a plus besoin."}
        cst['donne'][k] = int(cst['donne'].get(k, 0)) + pris
        cst['qui'][pid] = int(cst['qui'].get(pid, 0)) + pris
        msg = "Merci ! Tu as apporté %d %s." % (pris, 'pièces' if k == 'pieces' else 'x ' + k)
        if all(int(cst['donne'].get(b, 0)) >= _borne(n, 1, 10 ** 7, 1) for b, n in (ch.get('besoins') or {}).items()):
            cst['fini'] = time.time()
            msg += "|Le chantier « %s » est terminé ! Tous les joueurs vont recevoir leur récompense." % ch.get('nom', '')
            rec = ch.get('recompense') or {}
            for qpid, q in parties_toutes().items():
                if qpid == pid:
                    q = p
                m = {'de': 'Le Grand Chantier', 'texte': str(ch.get('merci') or "Le chantier « %s » est fini, grâce à tous les joueurs. Merci !" % ch.get('nom', ''))[:300]}
                if isinstance(rec.get('objets'), dict):
                    m['objets'] = {o: _borne(n, 1, 99, 1) for o, n in rec['objets'].items()}
                if _borne(rec.get('argent'), 0, 999999, 0):
                    m['argent'] = _borne(rec.get('argent'), 0, 999999, 0)
                if qpid in cst['qui'] and _borne(rec.get('bonusAide'), 0, 999999, 0):
                    m['argent'] = m.get('argent', 0) + _borne(rec.get('bonusAide'), 0, 999999, 0)
                courrier_ajouter(qpid, q, m)
            journal('Monde vivant : chantier fini : %s' % ch.get('nom'))
        vivant_ecrire()
        return {'pris': pris, 'message': msg}
    if quoi == 'marche_liste':
        if not vivant_cfg().get('marche', {}).get('actif', True):
            raise JeuErreur("La place du marché est fermée.")
        out = [{'id': a['id'], 'nom': a['nom'], 'donneTexte': a['donne'].get('texte', '?')[:60], 'veutTexte': _texte_veut(a['veut']),
                'veut': a['veut'], 'mienne': int(a['pid'] == pid)} for a in st['marche']]
        return {'annonces': out[-40:]}
    if quoi == 'marche_poster':
        if sum(1 for a in st['marche'] if a['pid'] == pid) >= _borne(vivant_cfg().get('marche', {}).get('parJoueur'), 1, 50, 5):
            raise JeuErreur("Tu as déjà trop d'annonces au tableau.")
        dn, v = d.get('donne') or {}, d.get('veut') or {}
        if dn.get('genre') not in ('animone', 'objet') or v.get('genre') not in ('pieces', 'objet'):
            raise JeuErreur("Annonce incomplète.")
        don = {'genre': dn['genre'], 'texte': str(dn.get('texte', '?'))[:60]}
        if dn['genre'] == 'animone':
            if not isinstance(dn.get('mon'), dict) or not dn['mon'].get('animone'):
                raise JeuErreur("Animone inconnu.")
            don['mon'] = dn['mon']
        else:
            don['id'] = str(dn.get('id', ''))[:32]; don['nombre'] = _borne(dn.get('nombre'), 1, 99, 1)
        veut = {'genre': v['genre'], 'nombre': _borne(v.get('nombre'), 1, 10 ** 6, 1)}
        if v['genre'] == 'objet':
            veut['id'] = str(v.get('id', ''))[:32]
        st['marche'].append({'id': secrets.token_hex(4), 'pid': pid, 'nom': p.get('nom', '?')[:24], 'donne': don, 'veut': veut, 't': time.time()})
        st['marche'] = st['marche'][-60:]
        vivant_ecrire()
        journal('Marché : %s propose %s' % (p.get('nom', '?'), don['texte']))
        return {'ok': 1}
    if quoi == 'marche_accepter':
        a = next((x for x in st['marche'] if x['id'] == str(d.get('id', ''))), None)
        if not a:
            raise JeuErreur("Cette annonce n'est plus au tableau.")
        if a['pid'] == pid:
            raise JeuErreur("C'est ta propre annonce !")
        st['marche'].remove(a)
        try:
            _courrier_don(a['pid'], partie_lire(a['pid']), a['veut'], "%s a accepté ton annonce (%s) ! Voici ce que tu demandais." % (p.get('nom', '?'), a['donne'].get('texte', '')))
        except JeuErreur:
            pass
        vivant_ecrire()
        return {'ok': 1, 'donne': a['donne']}
    if quoi == 'marche_retirer':
        a = next((x for x in st['marche'] if x['id'] == str(d.get('id', '')) and x['pid'] == pid), None)
        if not a:
            raise JeuErreur("Cette annonce n'est plus au tableau.")
        st['marche'].remove(a)
        _courrier_don(pid, p, a['donne'], "Ton annonce est retirée du tableau : voici ce que tu proposais.")
        vivant_ecrire()
        return {'ok': 1}
    if quoi == 'tresor_code':
        t = st['tresors'].get(re.sub(r'[^A-Z0-9]', '', str(d.get('code', '')).upper())[:12])
        if not t:
            raise JeuErreur("Ce code ne dit rien au NAS...")
        msg, err = tresor_donner(t, pid, p)
        if err:
            raise JeuErreur(err)
        return {'message': msg}
    if quoi == 'legendaire_vu':
        lg, _ = legendaire_maj()
        if lg and not lg.get('pris'):
            lg['vu'] = {'nom': p.get('nom', '?')[:24], 'lieu': carte_info(lg['zone'])[0], 't': time.time()}
            vivant_ecrire()
        return {'ok': 1}
    if quoi == 'legendaire_fuite':
        lg, _ = legendaire_maj()
        if lg and not lg.get('pris') and int(_nombre(d.get('cycle'), 0, 10 ** 6)) == lg['cycle']:
            legendaire_maj(forcer_depart=True)
        return {'ok': 1}
    if quoi == 'legendaire_capture':
        lg, cfg = legendaire_maj()
        if not lg or int(_nombre(d.get('cycle'), 0, 10 ** 6)) != lg['cycle']:
            return {'ok': 0, 'message': "Ce Légendaire n'est plus le même..."}
        if lg.get('pris'):
            return {'ok': 0, 'message': "%s l'a attrapé juste avant toi !" % lg['pris'].get('nom', 'Quelqu’un')}
        lieu = carte_info(lg['zone'])[0]
        lg['pris'] = {'nom': p.get('nom', '?')[:24], 'pid': pid, 't': time.time()}
        st['pantheon'].append({'nom': p.get('nom', '?')[:24], 'esp': lg['esp'], 'lieu': lieu, 'date': time.strftime('%Y-%m-%d'), 'cycle': lg['cycle']})
        st['pantheon'] = st['pantheon'][-50:]
        vivant_ecrire()
        rec = _borne(cfg.get('recompense'), 0, 10 ** 6, 2000)
        if rec:
            courrier_ajouter(pid, p, {'de': 'Le Panthéon', 'texte': "Ton nom est gravé au Panthéon : tu as attrapé le Légendaire errant ! Voici ta récompense.",
                                      'argent': rec, 'titre': str(cfg.get('titre') or 'Héros du Panthéon')[:39]})
        for qpid, q in parties_toutes().items():
            if qpid != pid:
                courrier_ajouter(qpid, q, {'de': 'Le Panthéon', 'texte': "%s a attrapé le Légendaire errant à %s ! Un autre reviendra bientôt rôder dans la vallée..." % (p.get('nom', '?'), lieu)})
        journal('Légendaire : %s a attrapé %s' % (p.get('nom', '?'), lg['esp']))
        return {'ok': 1}
    if quoi == 'legendaire_etat':
        r = legendaire_vue((_presence.get(pid) or {}).get('carte', '')) or {}
        r['pantheon'] = list(reversed(st['pantheon']))[:20]
        return r
    raise JeuErreur('introuvable')


VIVANT_QUOI = {'courrier_lu', 'vivant_capture', 'vivant_relacher', 'vivant_fantome', 'chantier_etat', 'chantier_deposer', 'marche_liste',
               'marche_poster', 'marche_accepter', 'marche_retirer', 'tresor_code', 'legendaire_vu', 'legendaire_fuite', 'legendaire_capture', 'legendaire_etat'}



# L'élevage de couleurs (source/couleurs.h, comme Animone 2D) : les lignées baptisées par les joueurs, dans donnees/couleurs.json.
def _couleurs_api(quoi, d, pid, p):
    c = os.path.join(DONNEES, 'couleurs.json')
    try:
        with open(c, encoding='utf-8') as f:
            liste = json.load(f)
        if not isinstance(liste, list):
            liste = []
    except (OSError, ValueError):
        liste = []
    if quoi == 'couleur_liste':
        return {'couleurs': list(reversed(liste))[:100]}
    nom = re.sub(r'[\x00-\x1f"\\]', '', str(d.get('nom', ''))).strip()[:20]
    esp, t = str(d.get('esp', ''))[:32], int(_nombre(d.get('teinte'), 0, 0xffffff))
    if not nom or not esp or not t:
        raise JeuErreur('Il manque le nom ou la couleur.')
    if any(str(x.get('nom', '')).lower() == nom.lower() for x in liste):
        return {'ok': 1, 'deja': 1}
    liste.append({'nom': nom, 'esp': esp, 'teinte': t, 'par': p.get('nom', '?')[:24], 'date': time.strftime('%Y-%m-%d')})
    os.makedirs(DONNEES, exist_ok=True)
    with open(c + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(liste[-300:], f, ensure_ascii=False)
    os.replace(c + '.tmp', c)
    journal('Couleurs : %s baptise la lignée %s' % (p.get('nom', '?'), nom))
    return {'ok': 1}


def _vue_rencontres(pid, maintenant):
    """Ce que la présence dit en plus : une invitation reçue, une réponse à la sienne, une rencontre qui commence."""
    for k in [k for k, v in _defis.items() if maintenant - v['t'] > 30]:
        del _defis[k]
    for k in [k for k, v in _rencontres.items() if maintenant - v['t'] > 120]:
        del _rencontres[k]
    r = {}
    for df in _defis.values():
        if df['vers'] == pid and df['etat'] == 'attente':
            r['defi'] = {'id': df['id'], 'nom': df['nomDe'], 'genre': df['genre'], 'contre': (df.get('coop') or {}).get('nom', '')}
        if df['de'] == pid and df['etat'] == 'refuse':
            r['refus'] = df['nomVers']; df['etat'] = 'vu'
    for rc in _rencontres.values():
        if pid in (rc['j1'], rc['j2']) and rc['etat'] == 'encours' and not rc.get('tournoi') and not rc.get('classe'):
            r['rencontre'] = {'id': rc['id'], 'genre': rc['genre'], 'role': 1 if rc['j1'] == pid else 2,
                              'nom': rc['noms'][rc['j2'] if rc['j1'] == pid else rc['j1']]}
    return r


def _rencontre_api(quoi, d, pid, p, maintenant):
    """Combats et échanges entre deux joueurs, comme Animone 2D. Le combat : celui qui a lancé le défi (j1) calcule chaque
    tour avec le coup que l'autre (j2) lui envoie, puis donne le résultat (ce qui s'est passé, l'état des deux équipes),
    que l'autre rejoue chez lui. Le serveur ne fait que passer les messages."""
    if quoi == 'defi':
        vers = str(d.get('vers', ''))
        a, moi = _presence.get(vers), _presence.get(pid)
        if not a or not moi or a['carte'] != moi['carte']:
            raise JeuErreur('Ce joueur vient de partir.')
        if any(x in (r['j1'], r['j2']) for r in _rencontres.values() if r['etat'] == 'encours' for x in (pid, vers)):
            raise JeuErreur('Ce joueur est déjà occupé.')
        for k in [k for k, v in _defis.items() if v['de'] == pid or v['vers'] == pid]:
            del _defis[k]
        genre = d.get('genre') if d.get('genre') in ('echange', 'coop', 'cartes', 'echange-cartes') else 'combat'
        df = {'id': secrets.token_hex(5), 'de': pid, 'vers': vers, 'nomDe': p['nom'], 'nomVers': a['nom'], 'genre': genre,
              'equipe': d.get('equipe') if isinstance(d.get('equipe'), list) else [], 'etat': 'attente', 't': maintenant}
        if genre == 'cartes':              # le Duel d'Animones : le deck, en texte (comme Animone 2D)
            df['equipe'] = str(d.get('equipe', ''))[:16000]
        if genre == 'coop':                # à deux contre un : contre qui (nom, son équipe calculée chez celui qui invite, pièces, drapeaux)
            co = d.get('coop') if isinstance(d.get('coop'), dict) else {}
            df['coop'] = {'nom': str(co.get('nom', ''))[:39], 'equipe': co.get('equipe') if isinstance(co.get('equipe'), list) else [],
                          'argent': int(_nombre(co.get('argent'), 0, 99999)), 'drapeaux': str(co.get('drapeaux', ''))[:200]}
        _defis[df['id']] = df
        return {'id': df['id']}
    if quoi == 'defi_repondre':
        df = _defis.get(str(d.get('defi', '')))
        if not df or df['vers'] != pid or df['etat'] != 'attente':
            raise JeuErreur('Cette invitation n\'est plus valable.')
        if not d.get('ok'):
            df['etat'] = 'refuse'; df['t'] = maintenant
            return {'ok': 1}
        del _defis[df['id']]
        rc = {'id': secrets.token_hex(5), 'genre': df['genre'], 'j1': df['de'], 'j2': pid, 'etat': 'encours', 't': maintenant,
              'noms': {df['de']: df['nomDe'], pid: p['nom']}, 'raison': '',
              'equipes': {df['de']: df['equipe'], pid: d.get('equipe') if isinstance(d.get('equipe'), list) else []},
              'actions': {}, 'resultats': {}, 'choix': {}, 'valide': {}, 'coop': df.get('coop')}
        if rc['genre'] == 'cartes':        # le duel de cartes : une graine commune, les coups de chacun (cartes/combat/<id>)
            rc.update({'graine': secrets.randbelow(2 ** 30) + 1, 'actions': {df['de']: {}, pid: {}}, 'abandon': 0,
                       'equipes': {df['de']: df['equipe'], pid: str(d.get('equipe', ''))[:16000]}})
        _rencontres[rc['id']] = rc
        journal('%s : %s et %s' % ({'combat': 'Combat', 'coop': 'À deux contre un', 'cartes': 'Duel de cartes',
                                    'echange-cartes': 'Échange de cartes'}.get(rc['genre'], 'Échange'), df['nomDe'], p['nom']))
        return {'id': rc['id'], 'role': 2}
    rc = _rencontres.get(str(d.get('rencontre', '')))
    if rc and rc['genre'] in ('cartes', 'echange-cartes'):
        rc = None                                 # le Duel d'Animones passe par /api/jeu/cartes/…
    if not rc or pid not in (rc['j1'], rc['j2']) or (rc['genre'] == 'echange') != (quoi == 'troc'):
        raise JeuErreur('Ce combat n\'existe plus.' if quoi == 'combat' else 'Cet échange n\'existe plus.')
    autre = rc['j2'] if rc['j1'] == pid else rc['j1']
    rc['t'] = maintenant
    if d.get('annule') and rc['etat'] == 'encours':
        rc['etat'] = 'annule'; rc['raison'] = '%s a %s.' % (p['nom'], 'abandonné' if quoi == 'combat' else 'annulé l\'échange')
    base = {'etat': rc['etat'], 'raison': rc['raison'], 'nom': rc['noms'][autre], 'role': 1 if rc['j1'] == pid else 2}
    if quoi == 'combat':                          # (aussi « à deux contre un » : genre coop)
        tour = str(int(_nombre(d.get('tour'), 0, 9999)))
        if 'action' in d and pid == rc['j2']:
            rc['actions'][tour] = str(d['action'])[:40]
        if isinstance(d.get('resultat'), dict) and pid == rc['j1']:
            rc['resultats'][tour] = d['resultat']
            if d['resultat'].get('fin'):
                rc['etat'] = 'fini'
        if d.get('equipe'):
            base['equipe'] = rc['equipes'][autre]
            if rc.get('coop'):
                base['coop'] = rc['coop']
        if pid == rc['j1'] and tour in rc['actions']:
            base['action'] = rc['actions'][tour]
        if pid == rc['j2'] and tour in rc['resultats']:
            base['resultat'] = rc['resultats'][tour]
            if rc['etat'] == 'fini':
                base['etat'] = 'encours'               # le dernier résultat est bien arrivé : il se rejoue avant la fin
        return base
    if rc['etat'] == 'encours':
        if 'mon' in d:
            m = d['mon'] if isinstance(d['mon'], dict) else None
            if m != rc['choix'].get(pid):
                rc['choix'][pid] = m; rc['valide'] = {}          # un changement annule les validations
        if d.get('valide') is not None:
            rc['valide'][pid] = 1 if d.get('valide') else 0
        if rc['choix'].get(rc['j1']) and rc['choix'].get(rc['j2']) and rc['valide'].get(rc['j1']) and rc['valide'].get(rc['j2']):
            rc['etat'] = 'fini'
    if rc['etat'] == 'fini':
        rc.setdefault('recu', {})[pid] = 1
    base.update({'etat': rc['etat'], 'sien': rc['choix'].get(autre), 'valideSien': rc['valide'].get(autre, 0),
                 'valideMien': rc['valide'].get(pid, 0)})
    return base


# ---------------------------------------------------------------- le Duel d'Animones entre joueurs (comme Animone 2D)
def _cartes_api(quoi, d, pid, p, maintenant):
    """Le duel de cartes et l'échange de cartes entre deux joueurs (cartes/combat/<id>, cartes/troc/<id>), avec les mêmes
    réponses que le serveur d'Animone 2D (vue_combat, api_troc) : chaque jeu calcule le duel, le serveur passe les coups."""
    chemin = quoi.split('/')
    if chemin[0] in ('combat', 'troc') and len(chemin) == 2:
        rc = _rencontres.get(chemin[1])
        genre = 'cartes' if chemin[0] == 'combat' else 'echange-cartes'
        if not rc or rc['genre'] != genre or pid not in (rc['j1'], rc['j2']):
            raise JeuErreur('Ce duel n\'existe plus.' if genre == 'cartes' else 'Cet échange n\'existe plus.')
        autre = rc['j2'] if rc['j1'] == pid else rc['j1']
        rc['t'] = maintenant
        if genre == 'cartes':
            if d.get('action'):
                rc['actions'].setdefault(pid, {})[str(int(_nombre(d.get('tour'), 0, 9999)))] = str(d['action'])[:40]
            if d.get('abandon'):
                rc['abandon'] = 1; rc['etat'] = 'fini'
            elif d.get('fin'):
                rc['etat'] = 'fini'
            return {'id': rc['id'], 'etat': rc['etat'], 'graine': rc['graine'], 'hote': int(rc['j1'] == pid),
                    'adversaire': rc['noms'].get(autre, 'Joueur'), 'apparence': '', 'equipe': rc['equipes'].get(autre, ''),
                    'actions': rc['actions'].get(autre, {}), 'abandon': rc.get('abandon', 0)}
        if d.get('annule'):
            rc['etat'] = 'annule'; rc['raison'] = "%s a annulé l'échange." % p['nom']
        elif rc['etat'] == 'encours':
            if 'mon' in d:
                nouveau = str(d.get('mon', ''))[:4000]
                if nouveau != rc['choix'].get(pid, ''):
                    rc['choix'][pid] = nouveau; rc['valide'] = {}      # un changement annule les validations
            if d.get('valide') is not None:
                rc['valide'][pid] = 1 if d.get('valide') else 0
            if rc['choix'].get(rc['j1']) and rc['choix'].get(rc['j2']) and rc['valide'].get(rc['j1']) and rc['valide'].get(rc['j2']):
                rc['etat'] = 'fini'
        return {'id': rc['id'], 'etat': rc['etat'], 'raison': rc.get('raison', ''), 'adversaire': rc['noms'].get(autre, 'Joueur'),
                'apparence': '', 'sien': rc['choix'].get(autre, ''), 'valideSien': rc['valide'].get(autre, 0),
                'valideMien': rc['valide'].get(pid, 0)}
    return _cartes_nas(quoi, d, pid, p, maintenant)


def _cartes_nas(quoi, d, pid, p, maintenant):
    """Ce que le NAS décide pour le Duel : le tournoi scellé, le draft, les classements (CARTES_NAS, plus bas)."""
    f = CARTES_NAS.get(quoi)
    if not f:
        raise JeuErreur('introuvable')
    _cartes_ctx.p = dict(p, id=pid)
    try:
        return f(None, d)
    finally:
        _cartes_ctx.p = None


# ---------------------------------------------------------------- le Duel d'Animones côté NAS : tournoi scellé, draft, classements
# Recopié du serveur d'Animone 2D (serveur.py : « le tournoi scellé », « le draft entre amis », les classements de la Route
# et du scellé), avec ces raccords : les parties sont des fichiers (partie_lire), la session vient de _cartes_api, le courrier
# passe par courrier_ajouter(pid, partie, m), et une ronde en direct est un duel de cartes de _rencontres (genre « cartes »).
import random  # noqa: E402
_TN_ESSAIS = os.environ.get('ANIMONE3D_ESSAIS') == '1'     # les essais automatiques : « date_essai » (faire comme si on était ce jour-là)
_cartes_ctx = threading.local()


def session(jeton):
    """La partie de la demande en cours (déjà vérifiée par _cartes_api), avec son id, comme Animone 2D."""
    return getattr(_cartes_ctx, 'p', None)


class _PartiesVue:
    """_parties d'Animone 2D : les parties, lues dans leurs fichiers à la demande (avec leur id)."""
    def get(self, pid, defaut=None):
        try:
            p = partie_lire(str(pid))
        except JeuErreur:
            return defaut
        p['id'] = str(pid)
        return p

    def __contains__(self, pid):
        return self.get(pid) is not None

    def __getitem__(self, pid):
        p = self.get(pid)
        if p is None:
            raise KeyError(pid)
        return p


_parties = _PartiesVue()


def _c_courrier(q, m):
    """Une lettre (et ses cadeaux) pour la partie q : relue juste avant, pour ne rien écraser."""
    pid = q.get('id')
    try:
        p = partie_lire(pid)
    except JeuErreur:
        return
    courrier_ajouter(pid, p, m)


TOURNOI_JOURS = ['dimanche', 'lundi', 'mardi', 'mercredi', 'jeudi', 'vendredi', 'samedi']
TOURNOI_MOIS = ['janvier', 'février', 'mars', 'avril', 'mai', 'juin', 'juillet', 'août', 'septembre', 'octobre', 'novembre', 'décembre']
TOURNOI_DEFAUT = {
    'actif': True, 'jour': 6, 'boosters': 6, 'rondes': 4, 'tarif': 200, 'joueursMin': 10, 'joueursMax': 32, 'humainsMin': 1,
    'inscriptionJourJ': False, 'iaMin': 2, 'iaMax': 5, 'niveauFantome': 4, 'parVictoire': 50,
    'rembourseAbsents': 50, 'cagnotte': 100, 'partage': [50, 30, 20], 'lotsAuxIA': False,
    'participation': {'argent': 50, 'boosters': 0, 'objets': {}, 'cartes': {}},
    'lots': [{'de': 1, 'a': 1, 'titre': 'Champion du tournoi', 'argent': 1500, 'boosters': 3, 'objets': {}, 'cartes': {}},
             {'de': 2, 'a': 2, 'titre': 'Finaliste', 'argent': 800, 'boosters': 2, 'objets': {}, 'cartes': {}},
             {'de': 3, 'a': 3, 'titre': 'Troisième place', 'argent': 400, 'boosters': 1, 'objets': {}, 'cartes': {}},
             {'de': 4, 'a': 8, 'titre': 'Dans les huit premiers', 'argent': 150, 'boosters': 0, 'objets': {}, 'cartes': {}}],
    'nomsIA': ['Camille', 'Hugo', 'Léa', 'Malo', 'Inès', 'Jules', 'Zoé', 'Tom', 'Manon', 'Sacha', 'Lou', 'Nino', 'Jade', 'Robin',
               'Elsa', 'Gaspard', 'Romy', 'Axel', 'Lila', 'Basile', 'Mila', 'Oscar', 'Nora', 'Victor', 'Alma', 'Léon', 'Iris', 'Marius',
               'Rose', 'Arthur', 'Margaux', 'Félix'],
    'date_essai': '',
}
_tn = {'etat': None}


def _tn_fichier(nom):
    return os.path.join(DONNEES, 'tournoi', nom)


def _tn_ecrire(nom, j):
    os.makedirs(_tn_fichier(''), exist_ok=True)
    with open(_tn_fichier(nom + '.tmp'), 'w', encoding='utf-8') as f:
        json.dump(j, f, ensure_ascii=False, indent=1)
    os.replace(_tn_fichier(nom + '.tmp'), _tn_fichier(nom))


def _tn_don(d):
    """Un lot propre : pièces, boosters, objets {id: n}, cartes {id: n}, titre."""
    d = d if isinstance(d, dict) else {}
    out = {'argent': _borne(d.get('argent'), 0, 10 ** 6, 0), 'boosters': _borne(d.get('boosters'), 0, 20, 0),
           'objets': {}, 'cartes': {}}
    for k in ('objets', 'cartes'):
        for i, n in (d.get(k) or {}).items() if isinstance(d.get(k), dict) else []:
            i = str(i).strip()[:48]
            if i and _borne(n, 0, 99, 0) > 0:
                out[k][i] = _borne(n, 1, 99, 1)
    if str(d.get('titre') or '').strip():
        out['titre'] = str(d['titre']).strip()[:48]
    return out


def tournoi_reglages():
    try:
        with open(_tn_fichier('reglages.json'), encoding='utf-8') as f:
            r = json.load(f)
    except (OSError, ValueError):
        r = {}
    if not isinstance(r, dict):
        r = {}
    for k, v in TOURNOI_DEFAUT.items():
        r.setdefault(k, json.loads(json.dumps(v)))
    return r


def _tn_regler(reg, c):
    """Les réglages envoyés par l'atelier, bornés."""
    for k in ('actif', 'inscriptionJourJ', 'lotsAuxIA'):
        if k in c:
            reg[k] = bool(c[k])
    for k, a_, b_ in (('jour', 0, 6), ('boosters', 2, 12), ('rondes', 1, 7), ('tarif', 0, 100000), ('joueursMin', 2, 64),
                      ('joueursMax', 2, 64), ('humainsMin', 1, 64), ('iaMin', 1, 5), ('iaMax', 1, 5), ('niveauFantome', 1, 5),
                      ('parVictoire', 0, 100000), ('rembourseAbsents', 0, 100), ('cagnotte', 0, 100)):
        if k in c:
            reg[k] = _borne(c[k], a_, b_, TOURNOI_DEFAUT[k])
    reg['iaMax'] = max(reg['iaMin'], reg['iaMax'])
    reg['joueursMax'] = max(reg['joueursMin'], reg['joueursMax'])
    if isinstance(c.get('partage'), list):
        reg['partage'] = [_borne(x, 0, 100, 0) for x in c['partage']][:16]
    if 'participation' in c:
        reg['participation'] = _tn_don(c['participation'])
    if isinstance(c.get('lots'), list):
        lots = []
        for l in c['lots'][:30]:
            if not isinstance(l, dict):
                continue
            x = _tn_don(l)
            x['de'] = _borne(l.get('de'), 1, 64, 1)
            x['a'] = max(x['de'], _borne(l.get('a'), 1, 64, x['de']))
            lots.append(x)
        reg['lots'] = sorted(lots, key=lambda x: x['de'])
    if isinstance(c.get('nomsIA'), list):
        noms = [str(x).strip()[:16] for x in c['nomsIA'] if str(x).strip()][:100]
        reg['nomsIA'] = noms or list(TOURNOI_DEFAUT['nomsIA'])
    if 'date_essai' in c and _TN_ESSAIS:      # les essais automatiques seulement : faire comme si on était ce jour-là
        reg['date_essai'] = str(c['date_essai'] or '')[:10] if re.fullmatch(r'(\d{4}-\d\d-\d\d)?', str(c['date_essai'] or '')) else ''
    return reg


def _tn_auj(reg=None):
    reg = reg or tournoi_reglages()
    for s in ((reg.get('date_essai') if _TN_ESSAIS else ''), os.environ.get('ANIMONE_DATE', '')):
        try:
            if s:
                return datetime.date.fromisoformat(s)
        except ValueError:
            pass
    return datetime.date.today()


def _tn_jour_py(reg):
    return (reg['jour'] + 6) % 7          # 0 dimanche … 6 samedi  →  0 lundi … 6 dimanche


def _tn_date_txt(cle):
    try:
        d = datetime.date.fromisoformat(cle)
    except (TypeError, ValueError):
        return str(cle)
    return '%s %d %s' % (TOURNOI_JOURS[(d.weekday() + 1) % 7], d.day, TOURNOI_MOIS[d.month - 1])


def tournoi_etat():
    if _tn['etat'] is None:
        try:
            with open(_tn_fichier('tournois.json'), encoding='utf-8') as f:
                _tn['etat'] = json.load(f)
        except (OSError, ValueError):
            _tn['etat'] = {}
        if not isinstance(_tn['etat'], dict):
            _tn['etat'] = {}
    return _tn['etat']


def tournoi_sauver():
    st = tournoi_etat()
    for k in sorted(st)[:-12]:              # on garde les 12 derniers tournois
        st.pop(k, None)
    _tn_ecrire('tournois.json', st)


def _tn_courant(reg):
    """(clé du tournoi en cours ou à venir, phase) ; « jeu » le jour du tournoi, « inscriptions » avant."""
    auj = _tn_auj(reg)
    ecart = (_tn_jour_py(reg) - auj.weekday()) % 7
    d = auj + datetime.timedelta(days=ecart)
    return d.isoformat(), ('jeu' if ecart == 0 else 'inscriptions')


def _tn_tournoi(cle, creer=True):
    st = tournoi_etat()
    if cle not in st and creer:
        st[cle] = {'date': cle, 'etat': 'ouvert', 'inscrits': {}, 'joueurs': {}, 'ia': []}
    return st.get(cle)


def _tn_nom(t, pid):
    if pid.startswith('ia'):
        for b in t['ia']:
            if b['id'] == pid:
                return b['nom']
        return 'IA'
    q = _parties.get(pid)
    return q['nom'] if q else (t['inscrits'].get(pid) or {}).get('nom', '?')


def _tn_ouvrir_jeu(t, reg):
    """Le jour du tournoi, à la première demande : les inscriptions se ferment (sauf « inscriptionJourJ »), les IA complètent."""
    if t['etat'] != 'ouvert' or t.get('ia_faites'):
        return
    humains = len(t['inscrits'])
    if humains < reg['humainsMin']:
        _tn_annuler(t, "il n'y avait pas assez de joueurs inscrits")
        return
    rnd = random.Random('tournoi-ia-' + t['date'])
    noms = [n for n in reg['nomsIA'] if n.lower() not in {_tn_nom(t, p).lower() for p in t['inscrits']}] or ['Joueur']
    rnd.shuffle(noms)
    nb = max(0, reg['joueursMin'] - humains)
    for i in range(nb):
        niv = rnd.randint(reg['iaMin'], reg['iaMax'])
        b = {'id': 'ia%d' % (i + 1), 'nom': noms[i % len(noms)] + ('' if i < len(noms) else ' %d' % (i // len(noms) + 1)),
             'niveau': niv, 'graine': rnd.randint(1, 996), 'res': [], 'pv': []}
        for _ in range(7):                    # ses résultats « joués » : plus fort, plus souvent gagnant
            g = int(rnd.random() < 0.25 + 0.1 * niv)
            b['res'].append(g)
            b['pv'].append(rnd.randint(2, 18) if g else 0)
        t['ia'].append(b)
    t['ia_faites'] = 1
    t['rondes'] = reg['rondes']
    t['boosters'] = reg['boosters']
    tournoi_sauver()


def _tn_score(t, pid, jusqua=None):
    """(victoires, PV restants, duels joués) d'un participant, sur les « jusqua » premières rondes."""
    n = t.get('rondes', 4) if jusqua is None else jusqua
    if pid.startswith('ia'):
        b = next((x for x in t['ia'] if x['id'] == pid), None)
        if not b:
            return 0, 0, 0
        return sum(b['res'][:n]), sum(b['pv'][:n]), n
    j = t['joueurs'].get(pid) or {}
    res, pv = (j.get('res') or [])[:n], (j.get('pv') or [])[:n]
    return sum(res), sum(pv), len(res)


def _tn_classement(t):
    lignes = []
    for pid in list(t['inscrits']) + [b['id'] for b in t['ia']]:
        v, pv, nj = _tn_score(t, pid)
        ia = pid.startswith('ia')
        lignes.append({'id': pid, 'nom': _tn_nom(t, pid), 'v': v, 'pv': pv, 'j': nj, 'ia': int(ia),
                       'absent': int(not ia and not (t['joueurs'].get(pid) or {}).get('debut'))})
    lignes.sort(key=lambda x: (x['absent'], -x['v'], -x['pv'], x['nom'].lower()))
    for i, l in enumerate(lignes):
        l['place'] = i + 1
    return lignes


def _tn_lettre(q, texte, don=None, de='Tournoi scellé'):
    m = {'de': de, 'texte': texte[:400]}
    don = don or {}
    if don.get('argent'):
        m['argent'] = don['argent']
    if don.get('objets'):
        m['objets'] = dict(don['objets'])
    if don.get('cartes'):
        m['cartes'] = dict(don['cartes'])
    if don.get('boosters'):
        m['boosters'] = don['boosters']
    if don.get('titre'):
        m['titre'] = str(don['titre'])[:39]          # le jeu le donne comme titre de joueur (progression.h)
    _c_courrier(q, m)


def _tn_don_txt(d):
    p = []
    if d.get('argent'):
        p.append('%d pièces' % d['argent'])
    if d.get('boosters'):
        p.append('%d booster%s' % (d['boosters'], 's' if d['boosters'] > 1 else ''))
    n = sum((d.get('objets') or {}).values())
    if n:
        p.append('%d objet%s' % (n, 's' if n > 1 else ''))
    n = sum((d.get('cartes') or {}).values())
    if n:
        p.append('%d carte%s' % (n, 's' if n > 1 else ''))
    return ' + '.join(p)


def _tn_annuler(t, raison):
    """Annulé : chacun récupère toute son inscription par courrier."""
    for pid, ins in t['inscrits'].items():
        q = _parties.get(pid)
        if q and ins.get('paye'):
            _tn_lettre(q, "Le tournoi scellé du %s est annulé (%s). Voici ton inscription : %d pièces." % (_tn_date_txt(t['date']), raison, ins['paye']),
                       {'argent': ins['paye']})
    t['etat'] = 'annule'
    t['raison'] = raison
    tournoi_sauver()


def _tn_ajouter(a, b):
    out = {'argent': a.get('argent', 0) + b.get('argent', 0), 'boosters': a.get('boosters', 0) + b.get('boosters', 0), 'objets': {}, 'cartes': {}}
    for k in ('objets', 'cartes'):
        for d in (a, b):
            for i, n in (d.get(k) or {}).items():
                out[k][i] = min(99, out[k].get(i, 0) + n)
    return out


def _tn_clore(t, reg):
    """Le lendemain du tournoi (ou « Clore maintenant ») : le classement final, les lots et la cagnotte par courrier."""
    if t['etat'] != 'ouvert':
        return
    if not t.get('ia_faites'):
        _tn_ouvrir_jeu(t, reg)
        if t['etat'] != 'ouvert':
            return
    n = t.get('rondes', reg['rondes'])
    joues = {pid: len(j.get('res') or []) for pid, j in t['joueurs'].items()}
    for pid, j in t['joueurs'].items():           # les rondes pas jouées sont perdues (forfait)
        if j.get('debut'):
            j['res'] = (j.get('res') or [])[:n] + [0] * max(0, n - len(j.get('res') or []))
            j['pv'] = (j.get('pv') or [])[:n] + [0] * max(0, n - len(j.get('pv') or []))
    cl = _tn_classement(t)
    joueurs = [l for l in cl if not l['absent']]
    total = sum(ins.get('paye', 0) for pid, ins in t['inscrits'].items() if not any(l['id'] == pid and l['absent'] for l in cl))
    pot = total * reg['cagnotte'] // 100
    place = 0
    lots = {}
    for l in joueurs:
        if l['ia'] and not reg['lotsAuxIA']:
            continue                               # les IA ne prennent pas de lot : il passe au joueur suivant
        if not l['ia'] and not joues.get(l['id']):
            continue                               # boosters ouverts mais aucune ronde jouée : pas de lot
        place += 1
        if l['ia']:
            continue
        don = {'argent': 0, 'boosters': 0, 'objets': {}, 'cartes': {}}
        titre = ''
        for lot in reg['lots']:
            if lot['de'] <= place <= lot['a']:
                don = _tn_ajouter(don, lot)
                titre = lot.get('titre', '')
                break
        if place <= len(reg['partage']) and pot:
            don['argent'] += pot * reg['partage'][place - 1] // 100
        if joues.get(l['id'], 0) >= n:           # la participation : seulement pour qui a joué toutes ses rondes
            don = _tn_ajouter(don, reg['participation'])
        lots[l['id']] = dict(don, place=l['place'], titre=titre)
    for l in cl:
        q = _parties.get(l['id'])
        if l['ia'] or not q:
            continue
        ins = t['inscrits'].get(l['id']) or {}
        if l['absent']:
            rendu = ins.get('paye', 0) * reg['rembourseAbsents'] // 100
            if rendu:
                lots[l['id']] = {'argent': rendu, 'place': l['place'], 'absent': 1}
                _tn_lettre(q, "Tu n'as pas joué le tournoi scellé du %s. Voici une partie de ton inscription : %d pièces. À la prochaine !" % (_tn_date_txt(t['date']), rendu), {'argent': rendu})
            continue
        don = lots.get(l['id']) or {}
        txt = "Tournoi scellé du %s : tu finis %d%s sur %d avec %d victoire%s !" % (
            _tn_date_txt(t['date']), l['place'], 'er' if l['place'] == 1 else 'e', len(cl), l['v'], 's' if l['v'] > 1 else '')
        if don.get('titre'):
            txt += ' « %s »' % don['titre']
        dt = _tn_don_txt(don)
        txt += (" Voici ton lot : %s." % dt) if dt else " Merci d'avoir joué, à la semaine prochaine !"
        _tn_lettre(q, txt, don)
    t['classement'] = [{k: l[k] for k in ('nom', 'v', 'pv', 'j', 'ia', 'absent', 'place')} for l in cl]
    t['lots'] = {_tn_nom(t, pid): d for pid, d in lots.items()}
    t['cagnotte'] = pot
    t['etat'] = 'clos'
    t['clos'] = int(time.time())
    tournoi_sauver()
    journal('Tournoi scellé du %s clos : %d joueurs, %d IA' % (t['date'], len(t['inscrits']), len(t['ia'])))


def tournoi_verifier(reg=None):
    """Clôt les tournois passés, et fait les IA le jour du tournoi (à chaque demande : il n'y a pas de minuterie)."""
    reg = reg or tournoi_reglages()
    cle, phase = _tn_courant(reg)
    for k, t in list(tournoi_etat().items()):
        if t.get('etat') == 'ouvert' and k < cle:
            _tn_clore(t, reg)
    if phase == 'jeu' and cle in tournoi_etat():
        _tn_ouvrir_jeu(tournoi_etat()[cle], reg)
    return cle, phase


def _tn_lots_txt(reg, nb):
    out = []
    for l in reg['lots']:
        p = '%d%s' % (l['de'], 'er' if l['de'] == 1 else 'e') if l['de'] == l['a'] else '%de à %de' % (l['de'], l['a'])
        d = _tn_don_txt(l)
        if d:
            out.append('%s : %s' % (p, d))
    pot = nb * reg['tarif'] * reg['cagnotte'] // 100
    if pot and reg['partage']:
        out.append('Cagnotte des joueurs : %d pièces (%s)' % (pot, ', '.join('%d %%' % x for x in reg['partage'] if x)))
    pa = _tn_don_txt(reg['participation'])
    if pa:
        out.append('Chaque joueur qui finit ses rondes : %s' % pa)
    return out


def _tn_vue(p, reg, cle, phase):
    t = _tn_tournoi(cle, creer=False) or {'date': cle, 'etat': 'ouvert', 'inscrits': {}, 'joueurs': {}, 'ia': []}
    ins = t['inscrits'].get(p['id'])
    j = t['joueurs'].get(p['id']) or {}
    v, pv, nj = _tn_score(t, p['id'])
    r = {'actif': int(bool(reg['actif'])), 'phase': phase if t['etat'] == 'ouvert' else t['etat'], 'cle': cle,
         'date': _tn_date_txt(cle), 'jour': TOURNOI_JOURS[reg['jour']], 'tarif': reg['tarif'], 'min': reg['joueursMin'],
         'max': reg['joueursMax'], 'inscrits': len(t['inscrits']), 'ia': len(t['ia']), 'rondes': t.get('rondes', reg['rondes']),
         'boosters': t.get('boosters', reg['boosters']), 'parVictoire': reg['parVictoire'], 'jourJ': int(bool(reg['inscriptionJourJ'])),
         'inscrit': int(bool(ins)), 'paye': (ins or {}).get('paye', 0), 'commence': int(bool(j.get('debut'))), 'deck': int(bool(j.get('deck'))),
         'joues': nj, 'victoires': v, 'raison': t.get('raison', ''),
         'lots': '|'.join(_tn_lots_txt(reg, max(len(t['inscrits']), 1)))}
    if phase == 'jeu' or t.get('ia'):
        cl = _tn_classement(t)
        r['classement'] = [{'nom': l['nom'] + (' (IA)' if l['ia'] else ''), 'v': l['v'], 'j': l['j'], 'moi': int(l['id'] == p['id'])} for l in cl[:10]]
        r['place'] = next((l['place'] for l in cl if l['id'] == p['id']), 0)
        r['participants'] = len(cl)
    else:
        r['noms'] = [_tn_nom(t, pid) for pid in list(t['inscrits'])[:20]]
    dern = [x for k, x in sorted(tournoi_etat().items()) if k < cle and x.get('etat') == 'clos']
    if dern:
        d = dern[-1]
        r['dernier'] = 'Dernier tournoi (%s) : ' % _tn_date_txt(d['date']) + ', '.join(
            '%d. %s (%d v.)' % (l['place'], l['nom'] + (' (IA)' if l['ia'] else ''), l['v']) for l in d.get('classement', [])[:3])
    return r


def _api_tournoi_etat(self, c):
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    reg = tournoi_reglages()
    cle, phase = tournoi_verifier(reg)
    if not reg['actif']:
        return {'actif': 0, 'phase': 'off'}
    return _tn_vue(p, reg, cle, phase)


def _api_tournoi_inscrire(self, c):
    """S'inscrire (le jeu enlève lui-même les pièces quand le NAS dit oui), ou se désinscrire (« quitter » : tout est rendu)."""
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    reg = tournoi_reglages()
    cle, phase = tournoi_verifier(reg)
    if not reg['actif']:
        return {'erreur': "Le tournoi scellé n'a pas lieu en ce moment."}
    t = _tn_tournoi(cle)
    if t['etat'] != 'ouvert':
        return {'erreur': "Ce tournoi est annulé. Rendez-vous la semaine prochaine !"}
    ouvert = phase == 'inscriptions' or (reg['inscriptionJourJ'] and not (t['joueurs'].get(p['id']) or {}).get('debut'))
    if c.get('quitter'):
        ins = t['inscrits'].get(p['id'])
        if not ins:
            return {'erreur': "Tu n'es pas inscrit."}
        if not ouvert or (t['joueurs'].get(p['id']) or {}).get('debut'):
            return {'erreur': "Le tournoi a commencé : on ne peut plus se désinscrire."}
        del t['inscrits'][p['id']]
        tournoi_sauver()
        return {'ok': 1, 'rendu': ins.get('paye', 0), 'vue': _tn_vue(p, reg, cle, phase)}
    if p['id'] in t['inscrits']:
        return {'erreur': "Tu es déjà inscrit !"}
    if not ouvert:
        return {'erreur': "Les inscriptions sont fermées : le tournoi a lieu aujourd'hui. Inscris-toi dès demain pour le prochain !"}
    if len(t['inscrits']) >= reg['joueursMax']:
        return {'erreur': "Le tournoi est complet (%d joueurs)." % reg['joueursMax']}
    if _borne(c.get('argent'), 0, 10 ** 9, 0) < reg['tarif']:
        return {'erreur': "Il faut %d pièces pour s'inscrire." % reg['tarif']}
    t['inscrits'][p['id']] = {'nom': p['nom'], 'paye': reg['tarif'], 't': int(time.time())}
    if phase == 'jeu' and t.get('ia_faites') and len(t['inscrits']) + len(t['ia']) > reg['joueursMin']:
        vues = {x for j in t['joueurs'].values() for x in (j.get('adv') or [])}
        libre = next((b for b in reversed(t['ia']) if b['id'] not in vues), None)
        if libre:                                  # un vrai joueur de plus le jour J : une IA de moins (si personne ne l'a affrontée)
            t['ia'].remove(libre)
    tournoi_sauver()
    return {'ok': 1, 'paye': reg['tarif'], 'vue': _tn_vue(p, reg, cle, phase)}


def _tn_cartes(l):
    return [str(x)[:48] for x in (l if isinstance(l, list) else []) if re.fullmatch(r'[\w.-]{1,48}', str(x))][:48]


def _api_tournoi_ronde(self, c):
    """Le jour du tournoi. « commencer » : on ouvre ses boosters (une seule fois). Sinon : le jeu envoie son deck et ses résultats
    (la liste entière, à chaque fois : rien ne se perd si le Wi-Fi coupe), et avec « suivante », reçoit l'adversaire de la ronde."""
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    reg = tournoi_reglages()
    cle, phase = tournoi_verifier(reg)
    if str(c.get('cle') or cle) != cle:
        return {'erreur': "Ce tournoi est terminé : les résultats arrivent par courrier.", 'fini': 1}
    if not reg['actif'] or phase != 'jeu':
        return {'erreur': "Le tournoi a lieu le %s." % _tn_date_txt(cle)}
    t = _tn_tournoi(cle)
    if t['etat'] != 'ouvert':
        return {'erreur': "Ce tournoi est annulé (%s)." % t.get('raison', ''), 'fini': 1}
    if p['id'] not in t['inscrits']:
        return {'erreur': "Tu n'es pas inscrit à ce tournoi."}
    _tn_ouvrir_jeu(t, reg)
    j = t['joueurs'].setdefault(p['id'], {'res': [], 'pv': [], 'adv': []})
    n = t.get('rondes', reg['rondes'])
    if c.get('commencer'):
        if j.get('debut'):
            return {'erreur': "Tu as déjà ouvert tes boosters pour ce tournoi."}
        j['debut'] = int(time.time())
        tournoi_sauver()
        return {'ok': 1, 'rondes': n, 'boosters': t.get('boosters', reg['boosters']), 'graine': random.randint(1, 10 ** 6)}
    if not j.get('debut'):
        return {'erreur': "Ouvre d'abord tes boosters."}
    if not j.get('deck') and _tn_cartes(c.get('deck')):
        j['deck'] = _tn_cartes(c.get('deck'))
    res, pv = c.get('res') if isinstance(c.get('res'), list) else [], c.get('pv') if isinstance(c.get('pv'), list) else []
    for i in range(len(j['res']), min(len(res), len(j['adv']), n)):    # un résultat déjà donné ne change plus
        g = int(bool(res[i]))
        j['res'].append(g)
        j['pv'].append(_borne(pv[i] if i < len(pv) else 0, 0, 99, 0) if g else 0)
    r = {'ok': 1, 'joues': len(j['res']), 'victoires': sum(j['res'])}
    _tn_vu[p['id']] = time.time()
    if c.get('suivante'):
        k = len(j['res'])
        direct = j.setdefault('direct', {})
        if k < n and c.get('direct_rate') and str(k) in direct:      # la ronde en direct n'a pas pu commencer : un autre adversaire
            del direct[str(k)]
            if len(j['adv']) > k:
                del j['adv'][k:]
        if k >= n:
            r['fini'] = 1
            _tn_attente.pop(p['id'], None)
        else:
            if len(j['adv']) <= k and not c.get('seul'):
                att = _tn_direct(t, p, j, k, _tn_cartes(c.get('deck')) or j.get('deck') or [], n)
                if att:
                    r.update(att)
                    tournoi_sauver()
                    return r
            _tn_attente.pop(p['id'], None)
            if len(j['adv']) <= k:
                moi = sum(j['res'][:k])
                deja = set(j['adv'])
                cand = [pid for pid, x in t['joueurs'].items() if pid != p['id'] and x.get('deck')] + [b['id'] for b in t['ia']]
                libres = [x for x in cand if x not in deja] or cand
                if not libres:
                    _tn_ouvrir_jeu(t, dict(reg, joueursMin=len(t['inscrits']) + 1))
                    libres = [b['id'] for b in t['ia']]
                rnd = random.Random('%s-%s-%d' % (cle, p['id'], k))
                rnd.shuffle(libres)
                libres.sort(key=lambda x: abs(_tn_score(t, x, k)[0] - moi))
                j['adv'].append(libres[0] if libres else 'ia1')
            a = j['adv'][k]
            r['ronde'] = k + 1
            if a.startswith('ia'):
                b = next((x for x in t['ia'] if x['id'] == a), {'nom': 'Joueur', 'niveau': 3, 'graine': 7})
                r['adversaire'] = {'nom': b['nom'] + ' (IA)', 'niveau': b['niveau'], 'graine': b['graine'], 'ia': 1}
            else:
                q = t['joueurs'].get(a) or {}
                r['adversaire'] = {'nom': _tn_nom(t, a), 'niveau': reg['niveauFantome'], 'graine': sum(map(ord, a)) % 997,
                                   'deck': q.get('deck') or [], 'ia': 0}
                d = direct.get(str(k))
                if d and d.get('combat') in _rencontres:   # en direct : l'autre joueur joue lui-même, chez lui (duel en ligne)
                    _rencontres[d['combat']].setdefault('vu', {})[p['id']] = time.time()   # il est là : son duel ne se ferme pas avant qu'il le rejoigne
                    r['adversaire'].update({'direct': 1, 'combat': d['combat'], 'deckMoi': d.get('moi', ''), 'nom': _tn_nom(t, a)})
    tournoi_sauver()
    return r


# Les rondes en direct : quand deux joueurs du tournoi cherchent leur adversaire en même temps, ils s'affrontent pour de vrai
# (le duel en ligne du Duel d'Animones, comme « Jouer contre un ami ») au lieu de jouer contre le deck de l'autre mené par l'ordi.
# Un joueur attend au plus TN_ATTENTE secondes un autre joueur encore en train de jouer le tournoi ; sinon (ou s'il choisit
# « Jouer contre l'ordi ») il a un adversaire comme avant.
TN_ATTENTE = 30          # secondes d'attente au plus pour un adversaire en direct
TN_ACTIF = 120           # un joueur qui a parlé au NAS depuis moins de 2 minutes joue encore le tournoi
_tn_attente = {}         # id de partie -> {'t', 'depuis', 'k', 'deck', 'cle'} : ceux qui attendent un adversaire en direct
_tn_vu = {}              # id de partie -> dernière demande au tournoi


def _tn_direct(t, p, j, k, deck, n):
    """Cherche un adversaire en direct pour la ronde k. Renvoie la réponse « on attend » (dict), ou None : adversaire habituel."""
    maintenant = time.time()
    moi = p['id']
    for pid in [x for x, a in _tn_attente.items() if maintenant - a['t'] > 8 or a.get('cle') != t['date']]:
        del _tn_attente[pid]                       # parti sans prévenir (ou un autre tournoi)
    if len(deck) < 8:
        return None
    mes_v = sum(j['res'][:k])
    libres = []
    for pid, a in _tn_attente.items():
        q = t['joueurs'].get(pid) or {}
        if pid == moi or pid not in t['inscrits'] or len(q.get('adv', [])) > a['k']:
            continue
        libres.append((pid in j['adv'], abs(sum(q.get('res', [])[:a['k']]) - mes_v), a['depuis'], pid))
    if libres:
        libres.sort()
        b = libres[0][3]
        a = _tn_attente.pop(b)
        q = t['joueurs'][b]
        mien, sien = ','.join(deck), ','.join(a['deck'])
        cb = {'id': secrets.token_hex(6), 'j1': b, 'j2': moi, 'etat': 'encours',
              'graine': secrets.randbelow(2 ** 30) + 1, 'actions': {b: {}, moi: {}},
              'equipes': {b: sien, moi: mien},
              'noms': {b: _tn_nom(t, b), moi: _tn_nom(t, moi)},
              'abandon': 0, 't': maintenant, 'vu': {b: maintenant, moi: maintenant}, 'tournoi': t['date']}
        cb.update({'genre': 'cartes', 'raison': '', 'choix': {}, 'valide': {}})   # un duel de cartes de serveur3d.py (_cartes_api)
        _rencontres[cb['id']] = cb
        q['adv'] = q['adv'][:a['k']] + [moi]
        q.setdefault('direct', {})[str(a['k'])] = {'combat': cb['id'], 'moi': sien}
        j['adv'] = j['adv'][:k] + [b]
        j.setdefault('direct', {})[str(k)] = {'combat': cb['id'], 'moi': mien}
        journal('Tournoi scellé : ronde en direct entre %s et %s' % (cb['noms'][b], cb['noms'][moi]))
        return None                                # la suite de _api_tournoi_ronde donne l'adversaire (en direct)
    a = _tn_attente.get(moi)
    depuis = a['depuis'] if a and a['k'] == k else maintenant
    if maintenant - depuis >= TN_ATTENTE:
        return None
    autres = [pid for pid in t['inscrits'] if pid != moi and maintenant - _tn_vu.get(pid, 0) < TN_ACTIF
              and (t['joueurs'].get(pid) or {}).get('debut') and len((t['joueurs'].get(pid) or {}).get('res', [])) < n]
    if not autres:
        return None
    _tn_attente[moi] = {'t': maintenant, 'depuis': depuis, 'k': k, 'deck': deck, 'cle': t['date']}
    return {'attente': 1, 'ronde': k + 1, 'reste': int(TN_ATTENTE - (maintenant - depuis)),
            'avec': [_tn_nom(t, pid) for pid in autres][:4]}


_drafts = {}
_draft_verrou = threading.Lock()


def draft_reglages():
    try:
        d = _contenu_json('duel-ligue.json').get('draft') or {}
    except Exception:      # noqa: BLE001
        d = {}
    return {'boosters': _borne(d.get('boosters'), 1, 6, 3), 'cartes': _borne(d.get('cartes'), 3, 15, 8)}


def _draft_cartes():
    """Les cartes des éditions actives, par rareté."""
    try:
        duel = _contenu_json('duel.json')
    except Exception:      # noqa: BLE001
        return {}
    par = {'commune': [], 'rare': [], 'legendaire': []}
    for e in duel.get('extensions', []):
        if e.get('active', True) is False:
            continue
        for c in e.get('cartes', []):
            if c.get('id'):
                par.get(c.get('rarete', 'commune'), par['commune']).append(c['id'])
    return par


def _draft_paquet(par, n):
    out = []
    if par.get('legendaire') and random.random() < 0.15:
        out.append(random.choice(par['legendaire']))
    elif par.get('rare'):
        out.append(random.choice(par['rare']))
    if n > 4 and par.get('rare'):
        out.append(random.choice(par['rare']))
    while len(out) < n and par.get('commune'):
        out.append(random.choice(par['commune']))
    return out[:n]


def _draft_menage():
    for k in [k for k, d in _drafts.items() if time.time() - d['t'] > 7200]:
        del _drafts[k]


def _draft_vue(d, p):
    pid = p['id']
    joueurs = []
    for j in d['joueurs']:
        v = sum(1 for r in d['resultats'] if r['g'] == j)
        df = sum(1 for r in d['resultats'] if j in (r['a'], r['b']) and r['g'] != j)
        contre = any({r['a'], r['b']} == {pid, j} and r['par'] == pid for r in d['resultats'])
        joueurs.append({'id': j, 'nom': d['noms'].get(j, '?'), 'v': v, 'd': df, 'contreMoi': int(contre)})
    r = {'code': d['code'], 'etat': d['etat'], 'hote': int(d['hote'] == pid), 'joueurs': joueurs,
         'tour': d['tour'], 'total': d['reg']['boosters'] * d['reg']['cartes'], 'pool': d['pools'].get(pid, [])}
    if d['etat'] == 'choix':
        r['paquet'] = d['paquets'].get(pid, [])
        r['attend'] = int(pid in d['choisi'])
    return r


def _draft_salle(c):
    p = session(c.get('jeton'))
    if not p:
        return None, None, {'erreur': "Reconnecte-toi à ta partie."}
    d = _drafts.get(str(c.get('code', ''))[:4])
    if not d or p['id'] not in d['joueurs']:
        return p, None, {'erreur': "Cette salle n'existe plus."}
    d['t'] = time.time()
    return p, d, None


def _api_draft_creer(self, c):
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    with _draft_verrou:
        _draft_menage()
        for _ in range(50):
            code = '%04d' % random.randint(0, 9999)
            if code not in _drafts:
                break
        d = {'code': code, 'hote': p['id'], 'joueurs': [p['id']], 'noms': {p['id']: p['nom']}, 'etat': 'attente', 't': time.time(),
             'reg': draft_reglages(), 'paquets': {}, 'pools': {}, 'choisi': set(), 'tour': 0, 'resultats': []}
        _drafts[code] = d
        journal('Draft : salle %s créée par %s' % (code, p['nom']))
        return _draft_vue(d, p)


def _api_draft_rejoindre(self, c):
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    with _draft_verrou:
        d = _drafts.get(str(c.get('code', ''))[:4])
        if not d:
            return {'erreur': "Pas de salle avec ce code."}
        if p['id'] not in d['joueurs']:
            if d['etat'] != 'attente':
                return {'erreur': "Ce draft a déjà commencé."}
            if len(d['joueurs']) >= 8:
                return {'erreur': "La salle est pleine (8 joueurs)."}
            d['joueurs'].append(p['id']); d['noms'][p['id']] = p['nom']
        d['t'] = time.time()
        return _draft_vue(d, p)


def _api_draft_etat(self, c):
    with _draft_verrou:
        p, d, err = _draft_salle(c)
        return err or _draft_vue(d, p)


def _api_draft_quitter(self, c):
    with _draft_verrou:
        p, d, err = _draft_salle(c)
        if err:
            return err
        if d['etat'] == 'attente':
            d['joueurs'].remove(p['id'])
            if not d['joueurs']:
                del _drafts[d['code']]
            elif d['hote'] == p['id']:
                d['hote'] = d['joueurs'][0]
        return {'ok': 1}


def _draft_distribuer(d):
    par = _draft_cartes()
    for j in d['joueurs']:
        d['paquets'][j] = _draft_paquet(par, d['reg']['cartes'])
    d['choisi'] = set()


def _api_draft_lancer(self, c):
    with _draft_verrou:
        p, d, err = _draft_salle(c)
        if err:
            return err
        if d['hote'] != p['id'] or d['etat'] != 'attente':
            return _draft_vue(d, p)
        if len(d['joueurs']) < 2:
            return {'erreur': "Il faut au moins 2 joueurs."}
        d['etat'] = 'choix'; d['tour'] = 0; d['pools'] = {j: [] for j in d['joueurs']}
        _draft_distribuer(d)
        return _draft_vue(d, p)


def _api_draft_choisir(self, c):
    with _draft_verrou:
        p, d, err = _draft_salle(c)
        if err:
            return err
        pid, carte = p['id'], str(c.get('carte', ''))
        if d['etat'] != 'choix' or pid in d['choisi'] or carte not in d['paquets'].get(pid, []):
            return _draft_vue(d, p)
        d['paquets'][pid].remove(carte); d['pools'][pid].append(carte); d['choisi'].add(pid)
        if len(d['choisi']) == len(d['joueurs']):          # tout le monde a pris : on passe les paquets au voisin
            d['tour'] += 1
            n, js = d['reg']['cartes'], d['joueurs']
            if d['tour'] >= d['reg']['boosters'] * n:
                d['etat'] = 'duels'; d['paquets'] = {}
            elif d['tour'] % n == 0:
                _draft_distribuer(d)                       # un nouveau booster pour chacun
            else:
                sens = 1 if (d['tour'] // n) % 2 == 0 else -1
                d['paquets'] = {js[(i + sens) % len(js)]: d['paquets'][j] for i, j in enumerate(js)}
                d['choisi'] = set()
        return _draft_vue(d, p)


def _api_draft_deck(self, c):
    with _draft_verrou:
        p, d, err = _draft_salle(c)
        if err:
            return err
        return {'deck': d['pools'].get(str(c.get('contre', '')), [])}


def _api_draft_resultat(self, c):
    with _draft_verrou:
        p, d, err = _draft_salle(c)
        if err:
            return err
        adv = str(c.get('contre', ''))
        if d['etat'] in ('duels', 'fini') and adv in d['joueurs'] and adv != p['id']:
            if not any(r['par'] == p['id'] and r['b'] == adv for r in d['resultats']):
                d['resultats'].append({'a': p['id'], 'b': adv, 'par': p['id'], 'g': p['id'] if c.get('gagne') else adv})
            n = len(d['joueurs'])
            if len(d['resultats']) >= n * (n - 1):
                d['etat'] = 'fini'
        return _draft_vue(d, p)


def _classement(table, cle, p, val):
    st = vivant_etat()
    t = st.setdefault(table, {}).setdefault(str(cle), {})
    if p and val is not None:
        t[p['id']] = max(int(t.get(p['id'], 0)), int(val))
        for k in sorted(st[table])[:-14]:           # on garde les 14 derniers jours / semaines
            st[table].pop(k, None)
        vivant_ecrire()
    liste = [{'nom': _parties[i]['nom'], 'score': s, 'moi': int(bool(p) and i == p['id'])} for i, s in t.items() if i in _parties]
    liste.sort(key=lambda x: (-x['score'], x['nom'].lower()))
    return liste[:10]


def _api_route_score(self, c):
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    return {'classement': _classement('route', _borne(c.get('jour'), 0, 99999999, 0), p, _borne(c.get('score'), 0, 10 ** 7, 0))}


def _api_route_classement(self, c):
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    return {'classement': _classement('route', _borne(c.get('jour'), 0, 99999999, 0), p, None)}


def _api_scelle_score(self, c):
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    return {'classement': _classement('scelle', _borne(c.get('semaine'), 0, 10 ** 7, 0), p, _borne(c.get('victoires'), 0, 99, 0))}


def _api_scelle_classement(self, c):
    p = session(c.get('jeton'))
    if not p:
        return {'erreur': "Reconnecte-toi à ta partie."}
    return {'classement': _classement('scelle', _borne(c.get('semaine'), 0, 10 ** 7, 0), p, None)}


# ---------------------------------------------------------------- le duel classé, la coupe du week-end, la bourse d'échange (steve, 2026-12-23)
# Réglages : contenu/duel3d.json (« classe », « coupe », « bourse »). États : donnees/duel-classe.json et donnees/duel-bourse.json.
# Le jeu : source/duel_club.h. Chaque console calcule son duel ; le NAS trouve l'adversaire et compte les points, une fois par duel (« ticket »).
_dc = {'classe': None, 'bourse': None}
_dc_file = {}            # id de partie -> {'t', 'depuis', 'coupe', 'deck'} : ceux qui cherchent un adversaire en direct


def _dc_etat(nom):
    if _dc[nom] is None:
        try:
            with open(os.path.join(DONNEES, 'duel-%s.json' % nom), encoding='utf-8') as f:
                _dc[nom] = json.load(f)
        except (OSError, ValueError):
            _dc[nom] = {}
        if not isinstance(_dc[nom], dict):
            _dc[nom] = {}
    return _dc[nom]


def _dc_ecrire(nom):
    ch = os.path.join(DONNEES, 'duel-%s.json' % nom)
    os.makedirs(DONNEES, exist_ok=True)
    with open(ch + '.tmp', 'w', encoding='utf-8') as f:
        json.dump(_dc_etat(nom), f, ensure_ascii=False, indent=1)
    os.replace(ch + '.tmp', ch)


def _dc_reglages(nom):
    try:
        with open(os.path.join(publie_dossier() if os.path.isfile(os.path.join(publie_dossier(), 'duel3d.json')) else RACINE, 'duel3d.json'), encoding='utf-8') as f:      # ce que voient les joueurs, pas le brouillon
            r = json.load(f).get(nom)
    except Exception:      # noqa: BLE001
        r = None
    return r if isinstance(r, dict) else {'actif': False}


def _dc_lots(l, cle):
    """Les lots d'une liste (paliers de points, places), propres et dans l'ordre."""
    out = []
    for x in l if isinstance(l, list) else []:
        if isinstance(x, dict):
            out.append({cle: _borne(x.get(cle), 0, 10 ** 6, 0), 'argent': _borne(x.get('pieces'), 0, 10 ** 6, 0), 'boosters': _borne(x.get('boosters'), 0, 20, 0),
                        'titre': str(x.get('titre') or '')[:39]})
    return sorted(out, key=lambda x: x[cle])


def _dc_rang(points, reg):
    r = {'nom': 'Débutant', 'couleur': '#b8c4a0', 'points': 0}
    rangs = sorted([x for x in reg.get('rangs') or [] if isinstance(x, dict)], key=lambda x: _nombre(x.get('points'), 0, 10 ** 6))
    suivant = None
    for x in rangs:
        if points >= _nombre(x.get('points'), 0, 10 ** 6):
            r = x
        elif suivant is None:
            suivant = x
    return r, suivant, rangs.index(r) if r in rangs else 0


def _dc_depart(reg):
    return _borne(reg.get('depart'), 0, 5000, 900)


def _dc_coupe_cle(reg, jour):
    """La coupe du jour (la date de son premier jour), ou '' quand elle est fermée."""
    jours = [int(x) for x in reg.get('jours') or [] if isinstance(x, (int, float)) and 0 <= x <= 6]
    if not reg.get('actif', True) or jour.weekday() not in jours:
        return ''
    d = jour
    for _ in range(6):                       # remonte au premier jour de suite
        if (d - datetime.timedelta(days=1)).weekday() not in jours:
            break
        d -= datetime.timedelta(days=1)
    return d.isoformat() if len(jours) < 7 else (jour - datetime.timedelta(days=jour.weekday())).isoformat()


def _dc_coupe_liste(co):
    l = [dict(x, id=pid) for pid, x in (co.get('joueurs') or {}).items() if x.get('n')]
    l.sort(key=lambda x: (-x.get('points', 0), -x.get('v', 0), x.get('n', 0), x.get('t', 0)))
    return l


def classe_maj():
    """La fin d'une saison ou d'une coupe : les lots partent par courrier (une fois). Appelée à chaque demande et de temps en temps."""
    st, jour, change = _dc_etat('classe'), _tn_auj(), False
    reg, rco = _dc_reglages('classe'), _dc_reglages('coupe')
    st.setdefault('joueurs', {})
    mois = '%04d-%02d' % (jour.year, jour.month)
    if not st.get('saison'):
        st['saison'] = mois; change = True
    if reg.get('saison', True) and st['saison'] != mois:
        vieux = TOURNOI_MOIS[_borne(st['saison'][5:7], 1, 12, 1) - 1]
        for pid, j in list(st['joueurs'].items()):
            lot = None
            for x in _dc_lots(reg.get('lots'), 'points'):
                if j.get('max', j['points']) >= x['points']:
                    lot = x
            q = _parties.get(pid)
            if q and j.get('n') and lot:
                r = _dc_rang(j.get('max', j['points']), reg)[0]
                _tn_lettre(q, 'La saison de %s du duel classé est finie. Ton meilleur rang : %s ! Voici ta récompense. La nouvelle saison commence, à toi de jouer !' % (vieux, r.get('nom', '')), lot, 'Le Club des Cartes')
            d = _dc_depart(reg)
            j.update({'points': int(d + (j['points'] - d) / 2), 'v': 0, 'd': 0, 'n': 0}); j['max'] = j['points']
        st['saison'] = mois; change = True
        journal('Duel classé : la saison %s commence' % mois)
    co, cle = st.setdefault('coupe', {}), _dc_coupe_cle(rco, jour)
    if co.get('cle') and co['cle'] != cle and not co.get('close'):
        liste = _dc_coupe_liste(co)
        for i, x in enumerate(liste):
            lot = next((y for y in _dc_lots(rco.get('lots'), 'place') if i + 1 <= y['place']), None)
            q = _parties.get(x['id'])
            if q and lot:
                _tn_lettre(q, '%s est finie ! Tu termines %s sur %d, avec %d points. Bravo, et à la prochaine !' % (rco.get('nom') or 'La coupe du week-end', '1er' if i == 0 else '%de' % (i + 1), len(liste), x['points']), lot, 'Le Club des Cartes')
        co['close'] = 1; change = True
        st['coupes'] = ([{'cle': co['cle'], 'podium': [{'nom': x.get('nom', '?'), 'points': x['points']} for x in liste[:3]]}] + st.get('coupes', []))[:20]
        journal('Duel : la coupe du %s est finie (%d joueurs)' % (co['cle'], len(liste)))
    if cle and co.get('cle') != cle:
        st['coupe'] = {'cle': cle, 'joueurs': {}}; change = True
    if change:
        _dc_ecrire('classe')
    return st, reg, rco, cle


def _dc_moi(st, reg, p):
    j = st['joueurs'].get(p['id'])
    if not isinstance(j, dict) or 'points' not in j:
        d = _dc_depart(reg)
        j = st['joueurs'][p['id']] = {'points': d, 'max': d, 'v': 0, 'd': 0, 'n': 0}
    j['nom'] = p['nom']
    return j


def _dc_coupe_reste(rco, co, pid):
    return max(0, _borne(rco.get('duels'), 1, 50, 5) - (co.get('joueurs', {}).get(pid) or {}).get('n', 0))


def _api_classe_etat(self, c):
    p = session(c.get('jeton')); st, reg, rco, cle = classe_maj(); j = _dc_moi(st, reg, p); co = st['coupe']
    r, suivant, k = _dc_rang(j['points'], reg)
    tous = sorted([x for x in st['joueurs'].items() if x[1].get('n') or x[0] == p['id']], key=lambda x: (-x[1]['points'], x[1].get('nom', '')))
    jour = _tn_auj(); fin = (jour.replace(day=28) + datetime.timedelta(days=4)).replace(day=1)
    liste = _dc_coupe_liste(co) if cle or co.get('cle') else []
    jours = [int(x) for x in rco.get('jours') or [] if isinstance(x, (int, float)) and 0 <= x <= 6]
    dans = next((n for n in range(1, 8) if (jour + datetime.timedelta(days=n)).weekday() in jours), 0)
    return {'actif': int(bool(reg.get('actif', True))), 'points': j['points'], 'v': j['v'], 'd': j['d'], 'max': j.get('max', j['points']), 'rang': r.get('nom', ''), 'couleur': r.get('couleur', ''), 'niveau': k,
            'suivant': (suivant or {}).get('nom', ''), 'manque': int(_nombre(suivant.get('points'), 0, 10 ** 6) - j['points']) if suivant else 0, 'saison': TOURNOI_MOIS[jour.month - 1], 'jours': (fin - jour).days if reg.get('saison', True) else 0,
            'place': [x[0] for x in tous].index(p['id']) + 1,
            'classement': [{'nom': x[1].get('nom', '?'), 'points': x[1]['points'], 'rang': _dc_rang(x[1]['points'], reg)[0].get('nom', ''), 'couleur': _dc_rang(x[1]['points'], reg)[0].get('couleur', ''), 'moi': int(x[0] == p['id'])} for x in tous[:10]],
            'coupe': {'actif': int(bool(rco.get('actif', True))), 'nom': str(rco.get('nom') or 'La coupe du week-end')[:40], 'ouverte': int(bool(cle)), 'dans': dans, 'reste': _dc_coupe_reste(rco, co, p['id']) if cle else 0,
                      'duels': _borne(rco.get('duels'), 1, 50, 5), 'victoire': _borne(rco.get('victoire'), 0, 100, 3), 'defaite': _borne(rco.get('defaite'), 0, 100, 1),
                      'points': (co.get('joueurs', {}).get(p['id']) or {}).get('points', 0), 'lots': _dc_lots(rco.get('lots'), 'place')[:5],
                      'classement': [{'nom': x.get('nom', '?'), 'points': x['points'], 'n': x.get('n', 0), 'moi': int(x['id'] == p['id'])} for x in liste[:10]]}}


def _dc_compter(st, reg, rco, p, gagne, contre, coupe):
    """Un résultat : les points du classement (comme aux échecs) ou ceux de la coupe. Renvoie ce que le jeu affiche."""
    if coupe:
        co = st['coupe']; x = co.setdefault('joueurs', {}).setdefault(p['id'], {'points': 0, 'v': 0, 'n': 0})
        g = _borne(rco.get('victoire'), 0, 100, 3) if gagne else _borne(rco.get('defaite'), 0, 100, 1)
        x['nom'] = p['nom']; x['points'] += g; x['v'] += int(gagne); x['n'] += 1; x['t'] = int(time.time())
        place = [y['id'] for y in _dc_coupe_liste(co)].index(p['id']) + 1
        return {'coupe': 1, 'gagne': int(gagne), 'delta': g, 'points': x['points'], 'place': place, 'reste': _dc_coupe_reste(rco, co, p['id'])}
    j = _dc_moi(st, reg, p); avant = _dc_rang(j['points'], reg)[2]
    attendu = 1 / (1 + 10 ** ((contre - j['points']) / 400.0)); delta = int(round(_borne(reg.get('force'), 4, 100, 32) * ((1 if gagne else 0) - attendu)))
    delta = max(1, delta) if gagne else min(0, delta)
    j['points'] = max(0, j['points'] + delta); j['max'] = max(j.get('max', 0), j['points']); j['n'] += 1; j['v' if gagne else 'd'] += 1
    r, _, k = _dc_rang(j['points'], reg)
    return {'gagne': int(gagne), 'delta': delta, 'points': j['points'], 'rang': r.get('nom', ''), 'monte': int(k > avant), 'pieces': _borne(reg.get('pieces'), 0, 10 ** 5, 120) if gagne else 0}


def _dc_deck(t):
    """Le deck envoyé (« id,id,… » puis, à la ligne, ses fiches) : les noms des cartes seulement."""
    return [x for x in re.split(r'[,\s]+', str(t or '').split('\n')[0][:1500]) if re.fullmatch(r'[a-z0-9_-]{1,40}', x)][:40]


def _api_classe_chercher(self, c):
    p = session(c.get('jeton')); st, reg, rco, cle = classe_maj(); pid, now = p['id'], time.time(); coupe = int(bool(c.get('coupe'))); j = _dc_moi(st, reg, p)
    if not (rco if coupe else reg).get('actif', True):
        return {'erreur': 'Le club est fermé pour le moment.'}
    if coupe and not cle:
        return {'erreur': 'La coupe est fermée : reviens ce week-end !'}
    tk = j.get('ticket')
    if tk and not c.get('suite') and not tk.get('neuf'):        # un duel jamais fini (la console éteinte en plein duel) : perdu
        _dc_compter(st, reg, rco, p, False, tk.get('contre', j['points']), tk.get('coupe') and tk.get('cle') == st['coupe'].get('cle')); j.pop('ticket'); _dc_ecrire('classe'); tk = None
    if tk and tk.get('neuf') and tk.get('combat') in _rencontres:              # l'autre m'a trouvé pendant que j'attendais
        tk.pop('neuf'); _dc_ecrire('classe')
        return {'combat': tk['combat'], 'nom': tk['nom'], 'ticket': tk['id']}
    if coupe and not _dc_coupe_reste(rco, st['coupe'], pid):
        return {'erreur': 'Tu as joué tous tes duels de la coupe. Les lots arrivent à la fin !'}
    brut, deck = str(c.get('deck') or '')[:12000], _dc_deck(c.get('deck'))
    if len(deck) < 8:
        return {'erreur': 'Il te faut un deck complet.'}
    j['deck'] = deck
    for q in [q for q, a in _dc_file.items() if now - a['t'] > 8]:
        del _dc_file[q]
    libres = sorted([(abs(_dc_moi(st, reg, {'id': q, 'nom': a['nom']})['points'] - j['points']), q) for q, a in _dc_file.items() if q != pid and a['coupe'] == coupe])
    if libres:
        b = libres[0][1]; a = _dc_file.pop(b); _dc_file.pop(pid, None); jb = st['joueurs'][b]; cid = secrets.token_hex(6)
        _rencontres[cid] = {'id': cid, 'genre': 'cartes', 'j1': b, 'j2': pid, 'classe': 1, 'etat': 'encours', 'graine': secrets.randbelow(2 ** 30) + 1, 'actions': {b: {}, pid: {}}, 'equipes': {b: a['deck'], pid: brut},
                            'noms': {b: a['nom'], pid: p['nom']}, 'abandon': 0, 'raison': '', 'choix': {}, 'valide': {}, 't': now, 'vu': {b: now, pid: now}}
        jb['ticket'] = {'id': secrets.token_hex(6), 'contre': j['points'], 'coupe': coupe, 'cle': cle, 'combat': cid, 'nom': p['nom'], 'neuf': 1}
        j['ticket'] = {'id': secrets.token_hex(6), 'contre': jb['points'], 'coupe': coupe, 'cle': cle, 'combat': cid, 'nom': a['nom']}
        _dc_ecrire('classe'); journal('Duel classé : %s contre %s' % (a['nom'], p['nom']))
        return {'combat': cid, 'nom': a['nom'], 'ticket': j['ticket']['id']}
    a = _dc_file.get(pid); depuis = a['depuis'] if a and a['coupe'] == coupe else now; attente = _borne(reg.get('attente'), 0, 120, 20)
    autres = [x for x in _en_ligne() if x != pid]
    if autres and now - depuis < attente:
        _dc_file[pid] = {'t': now, 'depuis': depuis, 'coupe': coupe, 'deck': brut, 'nom': p['nom']}
        return {'attente': 1, 'reste': int(attente - (now - depuis))}
    _dc_file.pop(pid, None)
    # personne : le deck d'un autre joueur (mené par l'ordinateur), sinon un adversaire du club, à peu près de mon niveau
    ombres = sorted([(abs(x['points'] - j['points']), q) for q, x in st['joueurs'].items() if q != pid and len(x.get('deck') or []) >= 8 and q != j.get('dernier')])
    k = _dc_rang(j['points'], reg)[2]
    if ombres and random.random() < .7:
        q = random.choice(ombres[:4])[1]; x = st['joueurs'][q]; j['dernier'] = q
        r = {'nom': x.get('nom', 'Joueur'), 'niveau': 4, 'deck': ','.join(x['deck']), 'ombre': 1}; contre = x['points']
    else:
        j['dernier'] = ''
        r = {'nom': random.choice(TOURNOI_DEFAUT['nomsIA']), 'niveau': max(1, min(5, k + 1)), 'deck': ''}; contre = j['points'] + random.randint(-60, 60)
    j['ticket'] = {'id': secrets.token_hex(6), 'contre': contre, 'coupe': coupe, 'cle': cle, 'nom': r['nom']}
    _dc_ecrire('classe')
    return dict(r, ticket=j['ticket']['id'])


def _api_classe_annuler(self, c):
    """Je ne cherche plus ; ou le duel en direct n'a pas commencé (l'autre ne répond pas) : rien n'est compté."""
    p = session(c.get('jeton')); _dc_file.pop(p['id'], None); j = _dc_moi(_dc_etat('classe') if _dc_etat('classe').get('joueurs') is not None else classe_maj()[0], _dc_reglages('classe'), p)
    tk = j.get('ticket'); rc = _rencontres.get((tk or {}).get('combat') or '')
    if tk and tk.get('combat') and (not rc or not any(rc['actions'].values())):
        j.pop('ticket'); _dc_ecrire('classe')
    return {'ok': 1}


def _api_classe_resultat(self, c):
    p = session(c.get('jeton')); st, reg, rco, cle = classe_maj(); j = _dc_moi(st, reg, p); tk = j.get('ticket')
    if not tk or tk.get('id') != str(c.get('ticket')):
        return dict(j.get('bilan') or {'gagne': 0, 'delta': 0, 'points': j['points']}, deja=1)
    gagne = bool(c.get('gagne'))
    if tk.get('combat'):                       # en direct : un seul des deux a gagné, le premier résultat fait foi
        res = st.setdefault('directs', {}); autre = res.pop(tk['combat'], None)
        if autre is not None:
            gagne = not autre
        else:
            res[tk['combat']] = int(gagne)
            for k in list(res)[:-50]:
                res.pop(k)
    coupe = bool(tk.get('coupe'))
    if coupe and tk.get('cle') != st['coupe'].get('cle'):
        bilan = {'gagne': int(gagne), 'delta': 0, 'points': 0, 'coupe': 1, 'finie': 1}
    else:
        bilan = _dc_compter(st, reg, rco, p, gagne, tk.get('contre', j['points']), coupe)
    j.pop('ticket'); j['bilan'] = bilan; _dc_ecrire('classe')
    return bilan


# la bourse : je pose une carte et je dis laquelle je veux ; qui l'a me l'échange, même quand je ne joue pas (la carte arrive par courrier)
def _bo_carte(c):
    c = c if isinstance(c, dict) else {}
    i = str(c.get('id') or '')
    if not re.fullmatch(r'[a-z0-9_-]{1,40}', i) or i.startswith('perso-'):
        return None
    return {'id': i, 'b': int(bool(c.get('b'))), 'v': str(c.get('v') or '')[:120] if re.fullmatch(r'[a-z0-9,_-]*', str(c.get('v') or '')) else ''}


def bourse_maj():
    st, reg, now = _dc_etat('bourse'), _dc_reglages('bourse'), time.time()
    a = st.setdefault('annonces', []); vieux = [x for x in a if now - x['t'] > _borne(reg.get('jours'), 1, 60, 7) * 86400]
    for x in vieux:
        q = _parties.get(x['pid'])
        if q:
            _c_courrier(q, {'de': "La bourse d'échange", 'texte': "Personne n'a pris ta carte cette fois. La revoilà !", 'cartesPlus': [x['donne']]})
    if vieux:
        st['annonces'] = [x for x in a if x not in vieux]; _dc_ecrire('bourse')
    return st, reg


def _api_bourse_liste(self, c):
    p = session(c.get('jeton')); st, reg = bourse_maj()
    return {'actif': int(bool(reg.get('actif', True))), 'max': _borne(reg.get('max'), 1, 20, 3), 'annonces': [{'id': x['id'], 'nom': x['nom'], 'donne': x['donne'], 'veut': x['veut'], 'mien': int(x['pid'] == p['id'])} for x in reversed(st['annonces'])][:120]}


def _api_bourse_poser(self, c):
    p = session(c.get('jeton')); st, reg = bourse_maj(); d, v = _bo_carte(c.get('donne')), _bo_carte({'id': c.get('veut')})
    if not reg.get('actif', True):
        return {'erreur': 'La bourse est fermée pour le moment.'}
    if not d or not v or d['id'] == v['id']:
        return {'erreur': 'Cette annonce est incomplète.'}
    if len([x for x in st['annonces'] if x['pid'] == p['id']]) >= _borne(reg.get('max'), 1, 20, 3):
        return {'erreur': 'Tu as déjà le nombre maximum d\'annonces.'}
    st['annonces'].append({'id': secrets.token_hex(5), 'pid': p['id'], 'nom': p['nom'], 'donne': d, 'veut': v['id'], 't': int(time.time())}); _dc_ecrire('bourse')
    return {'ok': 1}


def _api_bourse_prendre(self, c):
    p = session(c.get('jeton')); st, reg = bourse_maj(); x = next((x for x in st['annonces'] if x['id'] == str(c.get('annonce'))), None); d = _bo_carte(c.get('donne'))
    if not x:
        return {'erreur': "Trop tard : quelqu'un a déjà fait cet échange."}
    mien = x['pid'] == p['id']
    if not mien and (not d or d['id'] != x['veut']):
        return {'erreur': 'Ce n\'est pas la carte demandée.'}
    if not mien:
        q = _parties.get(x['pid'])
        if q:
            _c_courrier(q, {'de': "La bourse d'échange", 'texte': '%s a échangé sa carte contre la tienne !' % p['nom'], 'cartesPlus': [d]})
        journal('Bourse : %s et %s échangent %s contre %s' % (x['nom'], p['nom'], x['donne']['id'], d['id']))
    st['annonces'].remove(x); _dc_ecrire('bourse')
    return {'ok': 1, 'carte': x['donne']}


CARTES_NAS = {'tournoi/etat': _api_tournoi_etat, 'tournoi/inscrire': _api_tournoi_inscrire, 'tournoi/ronde': _api_tournoi_ronde,
              'draft/creer': _api_draft_creer, 'draft/rejoindre': _api_draft_rejoindre, 'draft/etat': _api_draft_etat,
              'draft/quitter': _api_draft_quitter, 'draft/lancer': _api_draft_lancer, 'draft/choisir': _api_draft_choisir,
              'draft/deck': _api_draft_deck, 'draft/resultat': _api_draft_resultat,
              'route/score': _api_route_score, 'route/classement': _api_route_classement,
              'scelle/score': _api_scelle_score, 'scelle/classement': _api_scelle_classement,
              'classe/etat': _api_classe_etat, 'classe/chercher': _api_classe_chercher, 'classe/annuler': _api_classe_annuler, 'classe/resultat': _api_classe_resultat,
              'bourse/liste': _api_bourse_liste, 'bourse/poser': _api_bourse_poser, 'bourse/prendre': _api_bourse_prendre}



# ---------------------------------------------------------------- l'atelier 3D : les pages en direct (parties, Maître du jeu, trésors, tournoi)
def _en_ligne():
    t = time.time() - PRESENCE_DUREE
    return {k: v for k, v in list(_presence.items()) if v.get('t', 0) > t}


def mj_programme_maj():
    """Lance les actions du calendrier du Maître du jeu dont l'heure est venue (appelé toutes les 30 s)."""
    with _jeu_verrou:
        st = vivant_etat(); now = time.time()
        dus = [x for x in st.get('programme', []) if x.get('t', 0) <= now]
        if not dus:
            return 0
        st['programme'] = [x for x in st.get('programme', []) if x.get('t', 0) > now]
        vivant_ecrire()
    for x in dus:
        try:
            atelier_direct(dict(x['faire'], quoi='mj')); ok = 'fait'
        except Exception as e:      # noqa: BLE001
            ok = 'raté : %s' % e
        with _jeu_verrou:
            st = vivant_etat(); st['programmeFaits'] = ([dict(x, quand=int(time.time()), bilan=ok)] + st.get('programmeFaits', []))[:30]; vivant_ecrire()
        journal('Maître du jeu (programmé) : %s %s — %s' % (x['faire'].get('action'), x['faire'].get('carte', ''), ok))
    return len(dus)


def mj_programme_boucle():
    while True:
        time.sleep(30)
        try:
            with _jeu_verrou:
                if os.path.isfile(os.path.join(DONNEES, 'duel-classe.json')):
                    classe_maj()                 # la fin d'une saison ou de la coupe du week-end : les lots partent, même si personne ne joue
                if os.path.isfile(os.path.join(DONNEES, 'duel-bourse.json')):
                    bourse_maj()
            mj_programme_maj()
        except Exception as e:      # noqa: BLE001
            journal('Maître du jeu (programmé) : %r' % e)


def atelier_direct(d):
    """Les parties, le Maître du jeu (météo, événement), les codes trésor et le tournoi scellé (comme l'atelier d'Animone 2D)."""
    q = d.get('quoi')
    with _jeu_verrou:
        if q == 'parties':
            enl = _en_ligne(); out = []
            for pid, p in sorted(parties_toutes().items(), key=lambda x: -x[1].get('vu', 0)):
                s = p.get('partie') or {}
                out.append(dict(_resume(pid, p), cree=p.get('cree', 0), enligne=(enl.get(pid) or {}).get('lieu') or (enl.get(pid) or {}).get('carte', ''),
                                argent=s.get('argent', 0), equipe=[{'animone': m.get('animone', ''), 'niveau': m.get('niveau', 0), 'surnom': m.get('surnom', '')}
                                                                   for m in (s.get('equipe') or [])][:6], courrier=len(p.get('courrier') or [])))
            return {'parties': out}
        if q == 'partie_lire':
            pid = str(d.get('id', '')); p = partie_lire(pid)
            return {'id': pid, 'nom': p.get('nom'), 'partie': p.get('partie'), 'courrier': p.get('courrier') or [], 'enligne': pid in _en_ligne()}
        if q == 'partie_modifier':
            pid = str(d.get('id', '')); p = partie_lire(pid)
            if not isinstance(d.get('partie'), dict):
                raise MajErreur('Sauvegarde mal formée.')
            if pid in _en_ligne() and not d.get('forcer'):
                raise MajErreur('Ce joueur est en train de jouer : sa prochaine sauvegarde effacerait le changement. Attendez qu\'il quitte le jeu.')
            ancien = os.path.join(DONNEES, 'historique', 'parties', pid); os.makedirs(ancien, exist_ok=True)
            with open(os.path.join(ancien, '%d.json' % int(time.time() * 1000)), 'w', encoding='utf-8') as f:
                json.dump(p, f, ensure_ascii=False)
            p['partie'] = d['partie']; partie_ecrire(pid, p)
            journal('Atelier : partie de %s changée' % p.get('nom'))
            return {'ok': 1}
        if q == 'partie_code':
            pid = str(d.get('id', '')); p = partie_lire(pid); code = str(d.get('code', ''))
            if not re.fullmatch(r'[0-9]{4}', code):
                raise MajErreur('Le code : 4 chiffres.')
            p['sel'] = secrets.token_hex(8); p['hache'] = _code_hache(code, p['sel']); partie_ecrire(pid, p)
            journal('Atelier : code de %s changé' % p.get('nom'))
            return {'ok': 1}
        if q == 'partie_supprimer':
            pid = str(d.get('id', '')); p = partie_lire(pid)
            if str(d.get('nom', '')).strip().lower() != str(p.get('nom', '')).lower():
                raise MajErreur('Tapez le nom de la partie pour confirmer.')
            corb = os.path.join(DONNEES, 'corbeille'); os.makedirs(corb, exist_ok=True)
            os.replace(_partie_chemin(pid), os.path.join(corb, '%s-%s.json' % (time.strftime('%Y%m%d-%H%M%S'), pid)))
            _presence.pop(pid, None)
            journal('Atelier : partie de %s mise à la corbeille' % p.get('nom'))
            return {'ok': 1}
        if q == 'courrier':
            ids = d.get('ids'); toutes = parties_toutes()
            cibles = list(toutes) if ids == 'tous' else [i for i in (ids or []) if i in toutes]
            if not cibles:
                raise MajErreur('Choisissez au moins une partie.')
            m = {'de': str(d.get('de') or 'La Poste')[:40], 'texte': str(d.get('texte', ''))[:400]}
            ob = {str(k)[:40]: int(_nombre(v, 1, 99, 1)) for k, v in (d.get('objets') or {}).items() if k}
            if ob:
                m['objets'] = ob
            if _nombre(d.get('argent'), 0, 10 ** 6, 0):
                m['argent'] = int(_nombre(d.get('argent'), 0, 10 ** 6, 0))
            for i in cibles:
                courrier_ajouter(i, toutes[i], dict(m))
            journal('Atelier : une lettre pour %d partie(s)' % len(cibles))
            return {'ok': 1, 'n': len(cibles)}
        if q == 'mj':
            st = vivant_etat(); act = d.get('action', 'etat')
            if act == 'meteo':
                carte = str(d.get('carte', ''))[:48]
                if not carte:
                    raise MajErreur('Choisissez une carte.')
                if d.get('meteo') in (None, '', 'aucune'):
                    st['meteo'].pop(carte, None)
                else:
                    st['meteo'][carte] = {'meteo': str(d['meteo'])[:15], 'fin': time.time() + 60 * _nombre(d.get('minutes'), 1, 1440, 30)}
                vivant_ecrire()
            elif act == 'legendaire':                 # le légendaire se montre tout de suite sur cette carte (proposition 13)
                carte = str(d.get('carte', ''))[:48]
                if not carte:
                    raise MajErreur('Choisissez une carte.')
                lg, _ = legendaire_maj()
                if not lg:
                    raise MajErreur('Le légendaire est éteint ou sans liste (Monde vivant).')
                if lg.get('pris'):
                    raise MajErreur('Le légendaire de ce cycle est déjà attrapé.')
                lg['zone'] = lg['force'] = carte; lg['prochain'] = time.time() + 60 * _nombre(d.get('minutes'), 1, 1440, 60)
                vivant_ecrire()
            elif act == 'programmer':                 # le calendrier du Maître du jeu : une action à une date (proposition 13)
                f = d.get('faire') or {}
                if f.get('action') not in ('meteo', 'evenement', 'legendaire'):
                    raise MajErreur('Action inconnue.')
                try:
                    t = time.mktime(time.strptime(str(d.get('quand', ''))[:16], '%Y-%m-%dT%H:%M'))
                except ValueError:
                    raise MajErreur('Choisissez une date et une heure.')
                if t < time.time() - 60:
                    raise MajErreur('Cette date est déjà passée.')
                garde = {k: (str(v)[:48] if isinstance(v, str) else v) for k, v in f.items() if k in ('action', 'carte', 'meteo', 'minutes', 'id')}
                st.setdefault('programme', []).append({'n': secrets.token_hex(4), 't': int(t), 'faire': garde, 'nom': str(d.get('nom', ''))[:60]})
                st['programme'].sort(key=lambda x: x['t']); del st['programme'][100:]
                vivant_ecrire()
            elif act == 'deprogrammer':
                st['programme'] = [x for x in st.get('programme', []) if x.get('n') != d.get('n')]
                vivant_ecrire()
            elif act == 'evenement':
                if d.get('arreter'):
                    st.pop('evtForce', None)
                else:
                    e = next((x for x in vivant_cfg().get('evenements', {}).get('liste', []) if x.get('id') == d.get('id')), None)
                    carte = str(d.get('carte', ''))[:48]
                    if not e or not carte:
                        raise MajErreur('Choisissez un événement et une carte.')
                    st['evtForce'] = dict(e, carte=carte, fin=time.time() + 60 * _nombre(d.get('minutes'), 1, 600, 30))
                vivant_ecrire()
            return {'joueurs': [{'id': a['id'], 'nom': a['nom'], 'carte': a.get('carte', ''), 'lieu': a.get('lieu', '')} for a in sorted(_en_ligne().values(), key=lambda z: z['nom'])],
                    'evenement': evenement_public(evenement_actuel()), 'evenements': vivant_cfg().get('evenements', {}).get('liste', []),
                    'meteos': {k: {'meteo': v['meteo'], 'reste': int(v['fin'] - time.time())} for k, v in st['meteo'].items() if v.get('fin', 0) > time.time()},
                    'programme': st.get('programme', []), 'faits': st.get('programmeFaits', [])[:20],
                    'legendaire': (lambda lg: {'esp': lg.get('esp', ''), 'zone': lg.get('zone', ''), 'pris': bool(lg.get('pris'))} if lg else None)(legendaire_maj()[0])}
        if q == 'tresors':
            st = vivant_etat(); act = d.get('action', 'liste')
            if act == 'creer':
                t = d.get('tresor') or {}
                code = re.sub(r'[^A-Z0-9]', '', str(t.get('code', '')).upper())[:8] or ''.join(secrets.choice('ABCDEFGHJKLMNPQRSTUVWXYZ') for _ in range(6))
                old = st['tresors'].get(code, {})
                st['tresors'][code] = {'nom': str(t.get('nom', 'Trésor'))[:40], 'indice': str(t.get('indice', ''))[:200], 'texte': str(t.get('texte', ''))[:300],
                                       'objets': {k: int(_nombre(v, 1, 99, 1)) for k, v in (t.get('objets') or {}).items() if k},
                                       'cartes': {k: int(_nombre(v, 1, 99, 1)) for k, v in (t.get('cartes') or {}).items() if k},
                                       'argent': int(_nombre(t.get('argent'), 0, 10 ** 6, 0)), 'oeuf': str(t.get('oeuf', ''))[:32],
                                       'animone': t.get('animone') if isinstance(t.get('animone'), dict) else None,
                                       'max': int(_nombre(t.get('max'), 0, 1000, 0)), 'actif': bool(t.get('actif', True)), 'trouve': old.get('trouve', {})}
                vivant_ecrire()
            elif act == 'supprimer':
                st['tresors'].pop(str(d.get('code', '')), None); vivant_ecrire()
            elif act == 'remettre':
                t = st['tresors'].get(str(d.get('code', '')))
                if t:
                    t['trouve'] = {}; vivant_ecrire()
            noms = {k: v.get('nom', '?') for k, v in parties_toutes().items()}
            return {'tresors': [dict(v, code=k, trouve=[noms[i] for i in v.get('trouve', {}) if i in noms]) for k, v in sorted(st['tresors'].items())]}
        if q == 'tournoi':
            return atelier_tournoi(d)
        if q == 'evenements':                     # les événements en ligne
            return evt_admin(d)
    raise MajErreur('introuvable')


def atelier_tournoi(c):
    """Le tournoi scellé : réglages, tournoi en cours (inscrits, classement), tournois passés (comme l'atelier d'Animone 2D)."""
    reg = tournoi_reglages(); a = c.get('action')
    if a == 'reglages':
        _tn_ecrire('reglages.json', _tn_regler(reg, c)); reg = tournoi_reglages()
    cle, phase = tournoi_verifier(reg)
    t = _tn_tournoi(cle, creer=False)
    if a == 'annuler':
        if not t or t['etat'] != 'ouvert':
            raise MajErreur("Il n'y a pas de tournoi ouvert à annuler.")
        _tn_annuler(t, str(c.get('raison') or 'annulé depuis l\'atelier')[:80])
    elif a == 'clore':
        if not t or t['etat'] != 'ouvert' or phase != 'jeu':
            raise MajErreur('On ne peut clore le tournoi que le jour où il se joue.')
        _tn_clore(t, reg)
    elif a == 'retirer':
        pid = str(c.get('id', ''))
        if not t or t['etat'] != 'ouvert' or pid not in t['inscrits']:
            raise MajErreur("Ce joueur n'est pas inscrit.")
        ins = t['inscrits'].pop(pid); t['joueurs'].pop(pid, None)
        q = _parties.get(pid)
        if q and ins.get('paye'):
            _tn_lettre(q, "Un parent t'a retiré du tournoi scellé du %s. Voici ton inscription : %d pièces." % (_tn_date_txt(cle), ins['paye']), {'argent': ins['paye']})
        tournoi_sauver()
    t = _tn_tournoi(cle, creer=False); cours = None
    if t:
        cours = {'date': _tn_date_txt(cle), 'phase': phase if t['etat'] == 'ouvert' else t['etat'], 'raison': t.get('raison', ''),
                 'inscrits': [{'id': pid, 'nom': _tn_nom(t, pid), 'paye': x.get('paye', 0)} for pid, x in t['inscrits'].items()],
                 'classement': _tn_classement(t) if t.get('ia_faites') else [], 'lots': t.get('lots', {}),
                 'cagnotte': sum(x.get('paye', 0) for x in t['inscrits'].values()) * reg['cagnotte'] // 100}
    hist = [{'date': _tn_date_txt(k), 'etat': x.get('etat'), 'raison': x.get('raison', ''), 'classement': x.get('classement', []), 'inscrits': len(x.get('inscrits', {}))}
            for k, x in sorted(tournoi_etat().items(), reverse=True) if k != cle]
    return {'reglages': reg, 'phase': phase, 'date': _tn_date_txt(cle), 'cours': cours, 'historique': hist, 'jours': TOURNOI_JOURS}


GZ_TYPES = {'application/json', 'text/javascript', 'text/html', 'text/css', 'text/plain'}
_gz_cache = collections.OrderedDict()      # sha1 -> octets compressés (les plus récents, 32 Mo au plus)
_gz_verrou = threading.Lock()
_gz_taille = [0]


def _gzip(data):
    import gzip
    k = hashlib.sha1(data).digest()
    with _gz_verrou:
        if k in _gz_cache:
            _gz_cache.move_to_end(k); return _gz_cache[k]
    z = gzip.compress(data, 5, mtime=0)
    with _gz_verrou:
        if k not in _gz_cache:
            _gz_cache[k] = z; _gz_taille[0] += len(z)
        while _gz_taille[0] > 32 << 20 and _gz_cache:
            _gz_taille[0] -= len(_gz_cache.popitem(last=False)[1])
    return z


class Requete(BaseHTTPRequestHandler):
    server_version = 'Animone3D'

    def log_message(self, fmt, *args):
        if os.environ.get('ANIMONE3D_JOURNAL'):
            super().log_message(fmt, *args)

    def _envoie(self, data, ctype, code=200):
        # pages plus rapides (proposition 7 de steve) : un texte déjà reçu n'est pas renvoyé (ETag → 304), et il voyage
        # compressé (gzip) quand le navigateur ou le jeu le demande ; les versions compressées sont gardées en mémoire
        texte = code == 200 and ctype.split(';')[0] in GZ_TYPES and len(data) > 1400
        etag = None
        if code == 200 and ctype.split(';')[0] in GZ_TYPES and self.command == 'GET':
            etag = '"%s"' % hashlib.sha1(data).hexdigest()[:20]
            if etag in (self.headers.get('If-None-Match') or ''):
                self.send_response(304); self.send_header('ETag', etag); self.send_header('Cache-Control', 'no-cache'); self.end_headers()
                return
        gz = texte and 'gzip' in (self.headers.get('Accept-Encoding') or '')
        if gz:
            data = _gzip(data)
        self.send_response(code)
        self.send_header('Content-Type', ctype)
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-cache')
        if etag:
            self.send_header('ETag', etag)
        if texte:
            self.send_header('Vary', 'Accept-Encoding')
        if gz:
            self.send_header('Content-Encoding', 'gzip')
        self.end_headers()
        self.wfile.write(data)

    def _json(self, o, code=200):
        self._envoie(json.dumps(o, ensure_ascii=False).encode('utf-8'), 'application/json; charset=utf-8', code)

    def do_GET(self):
        u = urlparse(self.path)
        chemin = unquote(u.path)
        if chemin == '/manifest.json':
            fs = fichiers(racine_joueur(self.client_address[0]))
            tout = hashlib.sha1(json.dumps(fs, sort_keys=True).encode()).hexdigest()[:16]
            q = parse_qs(u.query)
            console_vue(self.client_address[0], q, q.get('connu', [''])[0] == tout)
            if q.get('connu', [''])[0] == tout:
                return self._json({'inchange': 1, 'tout': tout})
            return self._json({'fichiers': fs, 'tout': tout})
        if chemin == '/api/etat':
            fs = fichiers(racine_joueur(self.client_address[0]))
            return self._json({'jeu': 'animone3d', 'fichiers': len(fs),
                               'tout': hashlib.sha1(json.dumps(fs, sort_keys=True).encode()).hexdigest()[:16]})
        if chemin in ('/', '/index.html'):
            n = len(fichiers()); r = maj_reglages()
            v = 'v0.1.%d' % r['installee'] if r['installee'] else 'copie à la main'
            return self._envoie(('<!doctype html><meta charset="utf-8"><title>Animone 3D</title>'
                                 f'<h1>Serveur d\'Animone 3D</h1><p>{n} fichiers de contenu dans {RACINE}.</p>'
                                 f'<p>Release installée : {v}. <a href="/admin">Page d\'admin</a> · <a href="/maj">Mises à jour</a></p>').encode(),
                                'text/html; charset=utf-8')
        m = re.fullmatch(r'/api/jeu/photo/(\d+)', chemin)
        if m:                                        # une photo du panneau du village (album.h)
            f = photo_fichier(m.group(1))
            if not f:
                return self._envoie(b'introuvable', 'text/plain', 404)
            with open(f, 'rb') as src:
                return self._envoie(src.read(), 'image/bmp')
        if chemin == '/api/temps':                   # le jeu, au lancement (source/carte.h, tempsDemander) : l'heure du jeu
            return self._json(temps_vue())
        if chemin == '/api/maj':                     # le jeu (source/maj.h) : quelle version du jeu le NAS peut donner
            return self._json(jeux_etat())
        if chemin.startswith('/jeu/') and chemin[5:] in JEUX:   # le .nro ou l'APK, pour la mise à jour du jeu
            f = os.path.join(JEUX_DOSSIER, chemin[5:])
            if not os.path.exists(f):
                return self._json({'erreur': 'introuvable'}, 404)
            self.send_response(200)
            self.send_header('Content-Type', 'application/octet-stream'); self.send_header('Content-Length', str(os.path.getsize(f)))
            self.end_headers()
            with open(f, 'rb') as src:
                shutil.copyfileobj(src, self.wfile, 1 << 16)
            return
        if chemin == '/maj':
            return self._envoie(page_maj().encode(), 'text/html; charset=utf-8')
        if chemin in ('/atelier', '/atelier/') or chemin.startswith('/atelier/'):     # l'atelier 3D (atelier3d/)
            nom = chemin[9:] or 'index.html'
            if not re.fullmatch(r'[a-z0-9_-]+\.(html|js|css)', nom):
                return self._envoie(b'introuvable', 'text/plain', 404)
            try:
                with open(os.path.join(ATELIER_DIR, nom), 'rb') as f:
                    return self._envoie(f.read(), {'html': 'text/html', 'js': 'text/javascript', 'css': 'text/css'}[nom.rsplit('.', 1)[1]] + '; charset=utf-8')
            except OSError:
                return self._envoie(b'introuvable', 'text/plain', 404)
        if re.fullmatch(r'/admin/[a-z0-9_]+\.js', chemin):   # les .js de l'admin à côté de ce serveur (éditeurs 3D, outils3d.js ; formes3d.js : aussi pour l'atelier)
            try:
                with open(os.path.join(APP_DIR, chemin[7:]), 'rb') as f:
                    return self._envoie(f.read(), 'text/javascript; charset=utf-8')
            except OSError:
                return self._envoie(b'', 'text/javascript; charset=utf-8', 404)
        if chemin in ('/admin', '/admin/'):
            try:
                with open(os.path.join(APP_DIR, 'admin.html'), 'rb') as f:
                    return self._envoie(f.read(), 'text/html; charset=utf-8')
            except OSError:
                return self._envoie('admin.html manque à côté de serveur3d.py'.encode(), 'text/plain; charset=utf-8', 404)
        if chemin.startswith('/api/admin/'):
            return self._admin(chemin[11:], u, b'')
        if chemin.startswith('/tresor/'):          # la page du QR code d'un trésor (monde vivant)
            return self._envoie(page_tresor(re.sub(r'[^A-Z0-9]', '', chemin[8:].upper())[:12]), 'text/html; charset=utf-8')
        if chemin == '/api/maj':
            r = maj_reglages()
            return self._json({'installee': r['installee'], 'jeton': bool(r['jeton']), 'derniere': _maj['derniere'],
                               'etat': _maj['etat'], 'erreur': _maj['erreur'], 'gardes': r.get('gardes', [])})
        rel = chemin.lstrip('/')
        if not servi(rel):
            return self._envoie(b'introuvable', 'text/plain', 404)
        p = os.path.join(RACINE if self._session() else racine_joueur(self.client_address[0]), *rel.split('/'))   # l'admin voit le brouillon
        try:
            with open(p, 'rb') as f:
                data = f.read()
        except OSError:
            return self._envoie(b'introuvable', 'text/plain', 404)
        return self._envoie(data, TYPES.get(os.path.splitext(rel)[1].lower(), 'application/octet-stream'))

    def _session(self):
        for morceau in (self.headers.get('Cookie') or '').split(';'):
            k, _, v = morceau.strip().partition('=')
            if k == 'admin3d' and _sessions.get(v, 0) > time.time():
                return True
        return False

    def _admin(self, quoi, u, corps):
        """L'API de la page d'admin. Sans mot de passe enregistré, seule « motdepasse » répond (première visite)."""
        q = parse_qs(u.query)
        try:
            a = admin_lire()
            if quoi == 'statut':
                return self._json({'mdp': bool(a.get('sel')), 'connecte': self._session()})
            if quoi in ('motdepasse', 'connexion'):
                d = json.loads(corps or b'{}'); mdp = str(d.get('mdp', ''))
                if quoi == 'motdepasse':
                    if a.get('sel') and not self._session():
                        return self._json({'erreur': 'Connectez-vous d\'abord.'}, 403)
                    if len(mdp) < 6:
                        return self._json({'erreur': 'Au moins 6 caractères.'}, 400)
                    admin_mdp(mdp); journal('Admin : mot de passe %s' % ('changé' if a.get('sel') else 'choisi'))
                elif not admin_ok(mdp):
                    time.sleep(1)
                    return self._json({'erreur': 'Mot de passe incorrect.'}, 403)
                t = nouvelle_session()
                data = b'{"ok": 1}'
                self.send_response(200)
                self.send_header('Content-Type', 'application/json'); self.send_header('Content-Length', str(len(data)))
                self.send_header('Set-Cookie', 'admin3d=%s; Path=/; HttpOnly; SameSite=Strict; Max-Age=2592000' % t)
                self.end_headers(); self.wfile.write(data)
                return
            if not self._session():
                return self._json({'erreur': 'Connexion demandée.'}, 401)
            if quoi == 'etat':
                return self._json(admin_etat())
            if quoi == 'fichiers':
                return self._json({'fichiers': contenu_liste()})
            if quoi == 'sante':
                with _jeu_verrou:
                    return self._json(sante_etat())
            if quoi == 'deconnexion':
                for morceau in (self.headers.get('Cookie') or '').split(';'):
                    k, _, v = morceau.strip().partition('=')
                    if k == 'admin3d':
                        _sessions.pop(v, None)
                return self._json({'ok': 1})
            if quoi == 'envoyer':
                contenu_envoyer(q.get('chemin', [''])[0], corps); return self._json({'ok': 1})
            if quoi == 'modele_glb':                 # un Animone fait dans Blender (corps = le .glb)
                return self._json(modele_glb(q.get('id', [''])[0], corps))
            if quoi == 'modele_blender':             # le .glb d'un Animone pour Blender (squelette + animations)
                data = modele_blender(json.loads(corps or b'{}').get('id'))
                self.send_response(200); self.send_header('Content-Type', 'model/gltf-binary')
                self.send_header('Content-Length', str(len(data))); self.end_headers(); self.wfile.write(data)
                return
            d = json.loads(corps or b'{}')
            if quoi == 'temps':                       # le temps du jeu et la météo partout
                with _jeu_verrou:
                    return self._json(temps_admin(d))
            if quoi == 'multi':                       # jouer ensemble (comme l'atelier d'Animone 2D)
                with _jeu_verrou:
                    return self._json(multi_admin(d))
            if quoi == 'restaurer':
                contenu_restaurer(d.get('chemin')); return self._json({'ok': 1})
            if quoi == 'photos':                      # les photos du panneau du village (en retirer une)
                return self._json(photos_admin(d))
            if quoi == 'publication':                 # le brouillon : ce qui attend, l'historique des publications
                return self._json(publication_vue())
            if quoi == 'publication_nb':              # le nombre de changements en attente (le bouton « Publier » de l'atelier)
                return self._json({'attente': len(brouillon_diff()), 'actif': BROUILLON})
            if quoi == 'publier':
                return self._json(publier(d.get('chemins') or None, d.get('note', '')))
            if quoi == 'brouillon_diff_fichier':       # les deux textes d'un fichier JSON : publié et brouillon (pour montrer la différence)
                rel, pb = chemin_contenu(d.get('chemin'))
                def _txt(p):
                    try:
                        return open(p, encoding='utf-8').read() if rel.endswith(('.json', '.txt')) else None
                    except OSError:
                        return ''
                return self._json({'publie': _txt(os.path.join(publie_dossier(), *rel.split('/'))), 'brouillon': _txt(pb)})
            if quoi == 'brouillon_annuler':
                return self._json(brouillon_annuler(d.get('chemins') or []))
            if quoi == 'console_apercu':              # cette console reçoit le brouillon (pour l'essayer avant de publier)
                with _cons_verrou:
                    c = _consoles.get(str(d.get('cle', '')))
                    if not c:
                        raise MajErreur('Console inconnue.')
                    c['apercu'] = bool(d.get('oui'))
                    with open(CONSOLES_FICHIER + '.tmp', 'w', encoding='utf-8') as f:
                        json.dump(_consoles, f)
                    os.replace(CONSOLES_FICHIER + '.tmp', CONSOLES_FICHIER)
                journal('Console %s : %s' % (c.get('console'), 'aperçu du brouillon' if c['apercu'] else 'contenu publié'))
                return self._json({'ok': 1})
            if quoi.startswith('atelier/direct'):   # l'atelier 3D : les pages en direct
                return self._json(atelier_direct(d))
            if quoi.startswith('atelier/'):          # l'atelier 3D
                return self._json(atelier_api(quoi[8:], d))
            if quoi == 'modeles':                    # l'éditeur des modèles 3D
                return self._json({'animones': modeles_liste(), 'formes': MOD_FORMES, 'os': MOD_OS, 'familles': MOD_FAMILLES})
            if quoi == 'studio':                     # le Studio IA : des prompts pour d'autres IA
                return self._json(studio_liste())
            if quoi == 'modele':
                return self._json(modele_lire(d.get('id')))
            if quoi == 'modele_ecrire':
                return self._json(modele_ecrire(d))
            if quoi == 'modele_remettre':
                return self._json(modele_remettre(d.get('id')))
            if quoi == 'meubles':                    # l'éditeur des meubles 3D
                return self._json(meubles_liste())
            if quoi == 'meuble':
                return self._json(meuble_lire(d.get('sorte')))
            if quoi == 'meuble_ecrire':
                return self._json(meuble_ecrire(d))
            if quoi == 'meuble_nouveau':
                return self._json(meuble_nouveau(d))
            if quoi == 'meuble_supprimer':
                return self._json(meuble_supprimer(d))
            if quoi == 'meuble_remettre':
                return self._json(meuble_remettre(str(d.get('sorte', ''))))
            if quoi == 'textures':                   # les textures des modèles
                return self._json(textures_liste())
            if quoi == 'decors':                     # l'éditeur des décors 3D des cartes
                return self._json(decors_liste())
            if quoi == 'decor':
                return self._json(decor_lire(d.get('nom')))
            if quoi == 'decor_ecrire':
                return self._json(decor_ecrire(d))
            if quoi == 'decor_nouveau':
                return self._json(decor_nouveau(d))
            if quoi == 'decor_supprimer':
                return self._json(decor_supprimer(str(d.get('nom', ''))))
            if quoi == 'decor_remettre':
                return self._json(decor_remettre(str(d.get('nom', ''))))
            if quoi == 'apparence':                  # l'éditeur des personnages 3D
                return self._json(apparence_liste())
            if quoi == 'apparence_piece':
                return self._json(apparence_piece(d.get('id')))
            if quoi == 'apparence_ecrire':
                return self._json(apparence_ecrire(d))
            if quoi == 'apparence_nouvelle':
                return self._json(apparence_nouvelle(d))
            if quoi == 'apparence_supprimer':
                return self._json(apparence_supprimer(d))
            if quoi == 'apparence_remettre':
                return self._json(apparence_remettre(str(d.get('id', ''))))
            if quoi == 'apparence_couleurs':
                return self._json(apparence_couleurs(d))
            if quoi == 'apparence_saisons':
                return self._json(apparence_saisons(d))
            if quoi == 'apparence_acces':
                return self._json(apparence_acces(d))
            if quoi == 'supprimer':
                contenu_supprimer(d.get('chemin')); return self._json({'ok': 1})
            if quoi == 'reglages':
                r = maj_reglages()
                if 'jeton' in d:
                    r['jeton'] = str(d['jeton']).strip(); journal('Admin : jeton GitHub %s' % ('enregistré' if r['jeton'] else 'effacé'))
                if 'auto' in d:
                    r['auto'] = bool(d['auto'])
                if 'heures' in d:
                    r['heures'] = max(1, min(168, int(d['heures'])))
                maj_ecrire(r); _maj['erreur'] = ''
                return self._json({'ok': 1})
            if quoi == 'verifier':
                return self._json(maj_verifier())
            if quoi == 'installer':
                return self._json(maj_installer(force=bool(d.get('force'))))
            if quoi == 'oublier':
                with _cons_verrou:
                    _consoles.pop(str(d.get('cle', '')), None)
                return self._json({'ok': 1})
        except MajErreur as e:
            _maj['erreur'] = str(e) if quoi in ('verifier', 'installer') else _maj['erreur']; _maj['etat'] = ''
            return self._json({'erreur': str(e)}, 400)
        except JeuErreur as e:
            return self._json({'erreur': str(e)}, 400)
        except (ValueError, TypeError):
            return self._json({'erreur': 'Requête mal formée.'}, 400)
        return self._json({'erreur': 'introuvable'}, 404)

    def do_POST(self):
        chemin = urlparse(self.path).path
        n = int(self.headers.get('Content-Length') or 0)
        if chemin.startswith('/api/admin/'):
            if n > TAILLE_ENVOI:
                return self._json({'erreur': 'Fichier trop gros (64 Mo au plus).'}, 413)
            return self._admin(chemin[11:], urlparse(self.path), self.rfile.read(n) if n else b'')
        if chemin.startswith('/api/jeu/'):
            if n > 1 << 20:
                return self._json({'erreur': 'Trop gros.'}, 413)
            try:
                d = json.loads(self.rfile.read(n) or b'{}')
                return self._json(jeu_api(chemin[9:], d if isinstance(d, dict) else {}))
            except JeuErreur as e:
                return self._json({'erreur': str(e)})
            except ValueError:
                return self._json({'erreur': 'Requête mal formée.'}, 400)
        corps = self.rfile.read(min(n, 65536)).decode('utf-8', 'replace') if n else ''
        if chemin.startswith('/tresor/'):          # « c'est moi qui l'ai trouvé ! » (sans mot de passe : c'est la famille)
            choix = parse_qs(corps).get('partie', [''])[0]
            return self._envoie(page_tresor(re.sub(r'[^A-Z0-9]', '', chemin[8:].upper())[:12], choix if re.fullmatch(r'[a-z0-9]{8}', choix) else None), 'text/html; charset=utf-8')
        if admin_lire().get('sel') and not self._session():     # une fois le mot de passe choisi, /maj/* le demande aussi
            self.send_response(303); self.send_header('Location', '/admin'); self.send_header('Content-Length', '0'); self.end_headers()
            return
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
    consoles_charger()
    try:
        publie_init()                          # la copie que reçoivent les joueurs (le brouillon : RACINE)
    except Exception as e:
        journal('Publication : %s' % e)
    try:
        cartes_refaites(); fusionner_gardes()  # après une Release installée par l'ancien serveur
    except Exception as e:
        journal('Fusion des fichiers gardés : %s' % e)
    if os.environ.get('ANIMONE3D_MAJ_AUTO', '1') != '0':
        threading.Thread(target=maj_auto, daemon=True).start()
    threading.Thread(target=mj_programme_boucle, daemon=True).start()     # le calendrier du Maître du jeu
    ThreadingHTTPServer(('', PORT), Requete).serve_forever()
