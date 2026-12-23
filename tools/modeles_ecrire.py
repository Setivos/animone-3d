"""Écrire les modèles redessinés dans decors3d.json et meubles3d.json (tools/batiments3d.py, tools/meubles3d.py).
L'empreinte du dessin d'avant (celui du dernier commit, ou de MODELES_AVANT=<commit>) va dans "avant" : serveur3d.py remplace sur le NAS les modèles que personne n'y a changés."""
import json, os, subprocess, sys
RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path.insert(0, os.path.join(RACINE, 'serveur'))
_VIEUX = {}


def lire_json(chemin):
    with open(chemin, encoding='utf-8') as f: return json.load(f)


def ecrire_json(chemin, j):
    """une forme par ligne : le fichier se relit et se compare facilement"""
    c = lambda o: json.dumps(o, ensure_ascii=False)
    liste = 'decors' if 'decors' in j else 'meubles'; o = ['{']; cles = list(j)
    for i, k in enumerate(cles):
        if k != liste: o.append(' %s: %s%s' % (c(k), c(j[k]), ',' if i < len(cles) - 1 else '')); continue
        o.append(' %s: [' % c(k))
        for n, m in enumerate(j[k]):
            tete = ', '.join('%s: %s' % (c(q), c(v)) for q, v in m.items() if q not in ('formes', 'variantes')); fin = '}' + (',' if n < len(j[k]) - 1 else '')
            if 'variantes' in m: tete += ', "variantes": ' + c(m['variantes'])
            o.append('  {%s, "formes": [' % tete); o += ['   ' + c(f) + (',' if x < len(m.get('formes', [])) - 1 else '') for x, f in enumerate(m.get('formes', []))]; o.append('  ]' + fin)
        o.append(' ]' + (',' if i < len(cles) - 1 else ''))
    o.append('}'); t = '\n'.join(o) + '\n'; assert json.loads(t) == j
    with open(chemin, 'w', encoding='utf-8') as f: f.write(t)


def _vieux(liste):
    """les modèles du dernier commit, par leur clé"""
    if liste not in _VIEUX:
        f, cle = {'decors': ('decors3d.json', 'nom'), 'meubles': ('meubles3d.json', 'sorte')}[liste]
        try: _VIEUX[liste] = {m.get(cle): m for m in json.loads(subprocess.check_output(['git', '-C', RACINE, 'show', os.environ.get('MODELES_AVANT', 'HEAD') + ':contenu/' + f], stderr=subprocess.DEVNULL).decode('utf-8'))[liste]}
        except (OSError, subprocess.CalledProcessError, ValueError): _VIEUX[liste] = {}
    return _VIEUX[liste]


def poser(j, liste, cle, m):
    """remplace (ou ajoute à la fin) un modèle ; ses autres réglages restent"""
    garde, sys.argv = sys.argv, sys.argv[:1]        # (serveur3d.py lit ses propres arguments)
    from serveur3d import modele_empreinte
    sys.argv = garde
    v = _vieux(liste).get(m[cle])
    if v and v.get('formes'):
        e = modele_empreinte(v['formes'])
        if e != modele_empreinte(m['formes']):
            l = j.setdefault('avant', {}).setdefault(m[cle], [])
            if e not in l: l.append(e)
    for i, x in enumerate(j[liste]):
        if x.get(cle) == m[cle]:
            j[liste][i] = {**{k: w for k, w in x.items() if k not in ('formes', 'enseigne', 'guirlande')}, **m}; return
    j[liste].append(m)
