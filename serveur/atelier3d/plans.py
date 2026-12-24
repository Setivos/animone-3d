"""Une carte dont le plan est refait par une Release (Bourg-Trèfle, tools/bourg3d.py ; steve, 2026-12-24) et qui avait été changée sur le NAS :
elle prend le nouveau plan, et garde ce qui y avait été ajouté ou changé, à sa nouvelle place.

« deplace » d'une carte : où est passée chaque case de l'ancien plan, [x0, y0, x1, y1, dx, dy], la première ligne qui va.
plans_avant.json : les cartes des Releases d'avant (pour savoir ce que steve a changé). Utilisé par serveur3d.py (cartes_refaites) et tools/bourg3d.py."""
import json
import os

EAU = '~wWlm'


def deplacer_case(table, x, y):
    for x0, y0, x1, y1, dx, dy in table or []:
        if x0 <= int(x) <= x1 and y0 <= int(y) <= y1:
            return x + dx, y + dy
    return x, y


def _nombre(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool)


def deplacer_lieux(j, ville, table):
    """Tout ce qui montre une case de cette carte ({"carte": ville, "x", "y"} et la liste « fini » d'un chantier). Rend combien ont bougé."""
    n = 0
    if isinstance(j, dict):
        if j.get('carte') == ville and _nombre(j.get('x')) and _nombre(j.get('y')):
            for q in [j] + [f for f in j.get('fini') or [] if isinstance(f, dict) and _nombre(f.get('x')) and _nombre(f.get('y'))]:
                a = deplacer_case(table, q['x'], q['y'])
                if a != (q['x'], q['y']):
                    q['x'], q['y'] = a; n += 1
        p = j.get(ville)
        if isinstance(p, dict) and isinstance(p.get('place'), list) and len(p['place']) == 2:      # la place du quartier (vie3d.json)
            a = list(deplacer_case(table, *p['place'])); n += a != p['place']; p['place'] = a
        for v in j.values():
            n += deplacer_lieux(v, ville, table)
    elif isinstance(j, list):
        for v in j:
            n += deplacer_lieux(v, ville, table)
    return n


def cartes_avant(nom):
    try:
        with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'plans_avant.json'), encoding='utf-8') as f:
            return json.load(f).get(nom) or []
    except (OSError, ValueError):
        return []


def _cle(o):
    return (o.get('type'), int(o.get('x', -1)), int(o.get('y', -1)))


def _hab(h):
    """un habitant se reconnaît à son numéro, un panneau à sa case"""
    return h['id'] if h.get('id') is not None else (h.get('nom'), int(h.get('x', -1)), int(h.get('y', -1)))


def _sans(h):
    return {k: v for k, v in h.items() if k not in ('x', 'y', 'id')}


def refaire_carte(ici, neuf, avants=None, nom=''):
    """« neuf », avec ce que « ici » avait de plus que la carte de la Release d'avant (« avants » : celles qu'on connaît)."""
    avants = cartes_avant(nom) if avants is None else avants
    table = neuf.get('deplace')
    if not avants or not table:
        return neuf
    decs = {_cle(o) for o in ici.get('decor') or []}
    avant = max(avants, key=lambda a: ((a.get('largeur') == ici.get('largeur')), len(decs & {_cle(o) for o in a.get('decor') or []})))
    r = json.loads(json.dumps(neuf)); L, H = r['largeur'], r['hauteur']
    pris = {(int(o['x']), int(o['y'])) for q in ('decor', 'habitants', 'passages') for o in r.get(q) or []}
    pris |= {(int(m['x']) + a, int(m['y']) + b) for m in r.get('maisons') or [] for a in (-1, 0, 1) for b in (-1, 0, 1, 2)}
    pris |= {(int(p[0]), int(p[1])) for p in r.get('reserve') or []}

    def libre(x, y):
        return 0 < x < L - 1 and 0 < y < H - 1 and (x, y) not in pris and r['sol'][y][x] not in EAU

    def place(o, loin, rues=True):
        x, y = deplacer_case(table, int(o['x']), int(o['y']))
        cases = sorted(((a, b) for a in range(-loin, loin + 1) for b in range(-loin, loin + 1)), key=lambda c: c[0] ** 2 + c[1] ** 2)
        for a, b in cases:
            if libre(x + a, y + b) and (rues or r['sol'][y + b][x + a] not in '=P'):
                return x + a, y + b
        return None
    # les réglages de la carte (nom, musique, météo, rencontres, promeneurs…) changés là-bas
    for k, v in ici.items():
        if k not in ('plan', 'largeur', 'hauteur', 'sol', 'hauteurs', 'decor', 'decors', 'maisons', 'habitants', 'passages', 'entrees', 'depart', 'deplace', 'reserve') and v != avant.get(k):
            r[k] = v
    # les habitants : ses répliques à lui, et ceux qu'il a ajoutés
    vieux = {_hab(h): h for h in avant.get('habitants') or []}; nous = {h['id']: h for h in r['habitants'] if h.get('id') is not None}
    for h in ici.get('habitants') or []:
        k = _hab(h)
        if k in vieux:
            if k in nous and _sans(h) != _sans(vieux[k]):
                x, y = nous[k]['x'], nous[k]['y']; nous[k].clear(); nous[k].update(h, x=x, y=y)
            continue
        c = place(h, 6)
        if c:
            q = dict(h, x=float(c[0]), y=float(c[1]))
            if q.get('id') in nous:
                q['id'] = max([i for i in nous if isinstance(i, int)] + [2000]) + 1
            r['habitants'].append(q); pris.add(c); nous[q.get('id')] = q
    # les maisons ajoutées, avec leur porte
    vieux = {_cle(m) for m in avant.get('maisons') or []}; connus = {p.get('carte') for a in avants for p in a.get('passages') or []} | {p.get('carte') for p in r['passages']}
    for m in ici.get('maisons') or []:
        portes = [p for p in ici.get('passages') or [] if p.get('carte') not in connus and int(p['x']) == int(m['x']) and int(p['y']) == int(m['y']) + 2]
        if _cle(m) in vieux or (m.get('type') in [q.get('type') for q in avant.get('maisons') or []] and not portes):      # (déplacée : elle a sa place dans le nouveau plan)
            continue
        X, Y = deplacer_case(table, int(m['x']), int(m['y']))
        for a, b in sorted(((a, b) for a in range(-12, 13) for b in range(-12, 13)), key=lambda c: c[0] ** 2 + c[1] ** 2):
            zone = [(X + a + i, Y + b + j) for i in (-1, 0, 1) for j in (-1, 0, 1, 2)]
            if all(libre(*c) and r['sol'][c[1]][c[0]] not in '=P' for c in zone):
                r['maisons'].append(dict(m, x=X + a, y=Y + b)); pris.update(zone)
                r['passages'] += [dict(p, x=X + a, y=Y + b + 2) for p in portes]; connus |= {p['carte'] for p in portes}
                break
    for p in ici.get('passages') or []:                     # une porte ajoutée sans maison
        if p.get('carte') not in connus:
            c = place(p, 6)
            if c:
                r['passages'].append(dict(p, x=c[0], y=c[1])); pris.add(c)
    # les décors ajoutés
    vieux = {_cle(o) for a in avants for o in a.get('decor') or []}
    for o in ici.get('decor') or []:
        if _cle(o) in vieux:
            continue
        c = place(o, 3, rues=not (ici.get('decors') or {}).get(o['type'], {}).get('bloque'))
        if c:
            r['decor'].append(dict(o, x=c[0], y=c[1])); pris.add(c)
            r['decors'].setdefault(o['type'], (ici.get('decors') or {}).get(o['type'], {}))
    return r
