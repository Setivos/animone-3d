#!/usr/bin/env python3
"""convertir2d.py : une sauvegarde d'Animone 2D -> une sauvegarde d'Animone 3D (demande de steve, 2026-12-17).

    python3 serveur/atelier3d/convertir2d.py <sauvegarde 2D .json> <sauvegarde 3D .json> [--contenu contenu]

La sauvegarde 2D : sauvegarde.json ou profil-*.json de la console, ou le fichier d'une partie du NAS d'Animone 2D
(donnees/parties/<id>.json, où elle est dans « sauvegarde »). Elle n'est jamais modifiée.
Le résultat : le format de sauvegardeTexte() (source/jeu.h) ; en solo, c'est <données>/sauvegarde.json de la console.
Sert aussi à l'atelier (Parties → Importer une partie d'Animone 2D) : serveur3d.py, atelier_import2d.

Les deux jeux ont les mêmes identifiants (Animones, attaques, objets, quêtes, cartes, habitants). Ce qui change : les noms des
champs d'un Animone, quelques drapeaux (DRAPEAUX), les Bulles (une seule sorte en 3D), l'apparence, la case où l'on est."""
import json, os, re, sys

# ---- les choix d'apparence d'Animone 2D (contenu/apparence.json) : la sauvegarde 2D ne garde que des numéros
PEAU = ('ffdcc4', 'f6c9a4', 'e0a87a', 'c08552', '8d5a37', '5e3a22')
CHEVEUX = ('4a3328', '8a5a30', 'd9a441', 'e2e2e6', 'e05a4a', '5fa8d9', 'b06fd0', '7fd6b0')
HAUT = ('4f8fe8', 'e5544b', '5fc46a', 'ffb347', 'b49bff', 'ff8fb8', 'fff0d0', '3b4b6b')
BAS = ('3d4f7a', '6b5b4a', '2f3a4a', '8a6de0', 'd9566b', '3fa37a', 'c9a24a', 'e9e4ee')
CHAPEAU = ('', 'e5544b', '3fbf9f', 'ffd23f', '6f8fe8', 'ff8fb8', 'f4f1ee', '4a3550')
# les formes, dans l'ordre d'Animone 2D -> les pièces de contenu/apparence3d.json (les « bas » de la 2D sont surtout des chaussures)
FORMES = {
    'g': {'cheveux': ('courts', 'petard', 'milongs', 'boucles', 'chignon'),
          'haut': ('tshirt', 'sweat', 'veste', 'mariniere', 'salopette', 'cape', 'kimono', 'champion'),
          'bas': ('chaussures', 'bottes', 'pantalon-large', 'baskets', 'bottes-champion'),
          'chapeau': ('casquette', 'bonnet', 'paille', 'couronne', 'oreilles', 'magicien', 'casque', 'bandeau')},
    'f': {'cheveux': ('longs', 'couettes', 'carre', 'chignon', 'queue', 'courts'),
          'haut': ('robe', 'robe-volants', 'tshirt', 'sweat', 'salopette', 'cape', 'kimono', 'champion'),
          'bas': ('chaussures', 'bottes', 'baskets', 'bottes-champion'),
          'chapeau': ('casquette', 'noeud', 'bonnet', 'paille', 'couronne', 'oreilles', 'magicien', 'casque', 'bandeau')},
}
# « <quoi>:<carte>:<numéro> » : le nom d'Animone 2D -> ceux de la 3D (histoire.h : cleObjet)
DRAPEAUX = {'ramasse': ('objet',), 'ouvert': ('coffre', 'ouvert'), 'gardien': ('gardien', 'animone')}
# les drapeaux qui ne valent que pour un jour, ou pour la visite de la Tour en cours
OUBLIES = re.compile(r'^(cueilli|mine|revanche|arbuste|defi-jour|cal):|:tour-etage-')
MAX_DRAP, MAX_SAC, MAX_RESERVE, MAX_MEUBLES = 5000, 400, 600, 64      # source/jeu.h


class Pas2D(ValueError):
    """Ce n'est pas une sauvegarde d'Animone 2D."""


def lire2d(brut):
    """Le texte (ou l'objet) d'une sauvegarde 2D, d'un profil, ou d'une partie du NAS -> (la sauvegarde, le nom du joueur)"""
    try:
        j = json.loads(brut) if isinstance(brut, (str, bytes)) else brut
        nom = j.get('nom') if isinstance(j, dict) else None
        if isinstance(j, dict) and 'sauvegarde' in j:          # une partie du NAS d'Animone 2D
            j = json.loads(j['sauvegarde']) if isinstance(j['sauvegarde'], str) else j['sauvegarde']
    except (ValueError, TypeError):
        raise Pas2D('Ce fichier n\'est pas une sauvegarde (JSON illisible).')
    eq = j.get('equipe') if isinstance(j, dict) else None
    if not isinstance(eq, list) or not eq:
        raise Pas2D('Cette sauvegarde n\'a pas d\'équipe : la partie n\'a pas encore vraiment commencé.')
    if not isinstance(eq[0], dict) or 'esp' not in eq[0]:
        raise Pas2D('C\'est déjà une sauvegarde d\'Animone 3D.' if isinstance(eq[0], dict) and 'animone' in eq[0] else 'Ce n\'est pas une sauvegarde d\'Animone 2D.')
    return j, str(nom or j.get('joueur') or 'Joueur')[:16]


class Contenu:
    """ce que le jeu 3D connaît (dossier contenu/)"""

    def __init__(self, racine):
        self.racine = racine
        self.especes = set(self._lj('animones/liste.json'))
        self.attaques = {a['id'] for a in self._lj('attaques.json')}
        self.objets = {o['id']: o for o in self._lj('objets.json')['objets']}
        self.depart = (self._lj('jeu.json').get('depart') or {}).get('carte', 'bourg-trefle')
        self.pieces = {p['id'] for p in self._lj('apparence3d.json')['pieces']}

    def _lj(self, rel):
        with open(os.path.join(self.racine, rel), encoding='utf-8') as f:
            return json.load(f)

    def carte(self, i):
        if not re.fullmatch(r'[a-z0-9-]{1,39}', str(i or '')):
            return None
        try:
            return self._lj('cartes/%s.json' % i)
        except (OSError, ValueError):
            return None


def _ent(v, d=0):
    try:
        return int(float(v))
    except (TypeError, ValueError, OverflowError):
        return d


def _liste(o, cle):
    v = o.get(cle)
    return v if isinstance(v, list) else []


def _dico(o, cle):
    v = o.get(cle)
    return v if isinstance(v, dict) else {}


def _mon(m, ct, r):
    """monFromJSON (2D) -> monDeJSON (3D) ; None : espèce inconnue"""
    if not isinstance(m, dict) or m.get('esp') not in ct.especes:
        if isinstance(m, dict):
            r['perdus'].append('Animone inconnu en 3D : %s' % m.get('esp'))
        return None
    o = {'animone': m['esp'], 'niveau': max(1, min(100, _ent(m.get('niv'), 1))), 'xp': _ent(m.get('xp')), 'pv': max(0, _ent(m.get('hp'), 1)),
         'amitie': max(0, min(255, _ent(m.get('ami'))))}
    if str(m.get('surnom') or '').strip():          # (sans surnom, le jeu met le nom de l'espèce)
        o['surnom'] = str(m['surnom'])
    if _ent(m.get('etat')) in range(1, 7):
        o['etat'] = _ent(m['etat'])
    if m.get('tn'):
        if m['tn'] in ct.objets:
            o['tenu'] = m['tn']
        else:
            r['perdus'].append('objet tenu inconnu en 3D : %s' % m['tn'])
    if _ent(m.get('brillant')):
        o['brillant'] = 1
    if m.get('tc'):                                  # l'élevage de couleurs
        o['tc'] = _ent(m['tc'])
        if m.get('lg'):
            o['lg'] = str(m['lg'])
    if _ent(m.get('rn')):
        o['ranch'] = _ent(m['rn'])
    if m.get('pa'):
        o['prod'] = m['pa']
    for k in ('car', 'lieu', 'rub'):                 # le caractère, le carnet de vie, les rubans : mêmes clés
        if m.get(k):
            o[k] = str(m[k])
    for k in ('nee', 'vic', 'ami5'):
        if _ent(m.get(k)) > 0:
            o[k] = _ent(m[k])
    if 'nee' in o:
        o.setdefault('lieu', '')
    if _ent(m.get('forme')):
        r['formes'] += 1
    o['attaques'] = [a for a in _liste(m, 'att') if a in ct.attaques][:4]
    return o


def _apparence(t, ct):
    """« g,peau,cheveux,haut,bas,chapeau,coiffure,haut,bas,chapeau[,modèle] » -> « peau::ffdcc4,cheveux:courts:4a3328,… » (lookTexte, apparence.h)"""
    v = str(t or '').split(',')
    sexe = 'f' if v[0] == 'f' else 'g'
    n = [_ent(x) for x in v[1:10]]
    if len(n) < 5:
        return ''
    n += [0] * (9 - len(n))
    prend = lambda l, i: l[i] if 0 <= i < len(l) else l[0]
    f = FORMES[sexe]
    haut, bas = prend(f['haut'], n[6]), prend(f['bas'], n[7])
    out = [('peau', '', prend(PEAU, n[0])), ('cheveux', prend(f['cheveux'], n[5]), prend(CHEVEUX, n[1])), ('haut', haut, prend(HAUT, n[2]))]
    if bas == 'pantalon-large':
        out += [('bas', bas, prend(BAS, n[3]))]
    else:
        out += [('bas', '-' if haut.startswith('robe') else 'pantalon', prend(BAS, n[3])), ('chaussures', bas, '')]
    out += [('chapeau', prend(f['chapeau'], n[8]) if n[4] else '-', prend(CHAPEAU, n[4]) if n[4] else '')]
    return ','.join('%s:%s:%s' % (k, p if p in ct.pieces or p in ('', '-') else '', c) for k, p, c in out)


def _drapeaux(s, ct):
    out, vus = [], set()

    def met(d):
        if d and d not in vus and len(d.encode('utf-8')) < 64:
            vus.add(d); out.append(d)
    for d in _liste(s, 'drapeaux'):
        if not isinstance(d, str) or OUBLIES.search(d):
            continue
        q = d.split(':')
        if q[0] == 'tenue' and len(q) == 4:            # « tenue:g:haut:6 » : une tenue ouverte -> « tenue:<pièce> »
            l = FORMES.get(q[1], {}).get(q[2], ())
            i = _ent(q[3], -1)
            if 0 <= i < len(l):
                met('tenue:' + l[i])
        elif q[0] in DRAPEAUX and len(q) == 3:
            for k in DRAPEAUX[q[0]]:
                met(':'.join([k] + q[1:]))
        else:
            met(d)
    return out


def _place(s, ct, r):
    """où l'on se réveille : la même case si la carte existe en 3D (mêmes dimensions), sinon au dernier lit, sinon au départ"""
    for c, x, y in ((s.get('carte'), s.get('x'), s.get('y')), (s.get('soinCarte'), s.get('soinX'), s.get('soinY')), (ct.depart, None, None)):
        j = ct.carte(c) if 'tour-etage' not in str(c) else None
        if not j:
            if c:
                r['notes'].append('La carte « %s » n\'est pas encore en 3D : réveil ailleurs.' % c)
            continue
        x, y = _ent(x, -1), _ent(y, -1)
        if 0 <= x < _ent(j.get('largeur')) and 0 <= y < _ent(j.get('hauteur')):
            return c, x + .5, y + .5
        d = j.get('depart') or [_ent(j.get('largeur'), 20) / 2, _ent(j.get('hauteur'), 20) / 2]
        return c, d[0] + .5, d[1] + .5
    return 'bourg-trefle', 14.5, 6.5


def convertir(s, ct):
    """la sauvegarde 2D (voir lire2d) -> (la sauvegarde 3D, le bilan)"""
    r = {'perdus': [], 'notes': [], 'formes': 0}
    carte, x, z = _place(s, ct, r)
    out = {'version': 1, 'carte': carte, 'x': x, 'z': z, 'angle': 0}
    # le sac
    sac, bulles = {}, 0
    for i, n in _dico(s, 'sac').items():
        n = _ent(n)
        if n <= 0:
            continue
        if i == 'bulle':                             # la Bulle simple ; les autres sortes sont des objets du sac
            bulles += n
        elif i in ct.objets:
            sac[i] = n
        else:
            r['perdus'].append('objet inconnu en 3D : %s x %d' % (i, n))

    def range_(liste, maxi, quoi):
        """les meubles posés ; ceux qui n'ont plus de place vont dans le sac"""
        l = []
        for m in liste:
            if not isinstance(m, dict) or m.get('id') not in ct.objets:
                if isinstance(m, dict):
                    r['perdus'].append('meuble inconnu en 3D : %s' % m.get('id'))
            elif len(l) >= maxi or (m.get('c') and not ct.carte(m['c'])):
                sac[m['id']] = sac.get(m['id'], 0) + 1; r['notes'].append('%s : rangé dans le sac (%s).' % (ct.objets[m['id']].get('nom', m['id']), quoi))
            else:
                l.append(dict({'id': m['id'], 'x': _ent(m.get('x')), 'y': _ent(m.get('y'))}, **({'c': m['c']} if m.get('c') else {})))
        return l
    meubles, dehors = range_(_liste(s, 'meubles'), MAX_MEUBLES, 'la maison est pleine'), range_(_liste(s, 'dehors'), 24, 'le terrain est plein')
    out.update({'bulles': bulles, 'combats': 0, 'victoires': 0, 'tourGraine': 0, 'tourMax': _ent(s.get('tourMax')),
                'argent': max(0, _ent(s.get('argent')))})
    if 'tourPalier' in s:                            # (sans lui, le jeu le déduit du record, comme Animone 2D)
        out['tourPalier'] = _ent(s['tourPalier'])
    if _ent(s.get('repousse')) > 0:
        out['repousse'] = _ent(s['repousse'])
    out['drapeaux'] = _drapeaux(s, ct)
    if len(out['drapeaux']) > MAX_DRAP:
        r['perdus'].append('%d drapeaux de trop' % (len(out['drapeaux']) - MAX_DRAP)); del out['drapeaux'][MAX_DRAP:]
    if len(sac) > MAX_SAC:
        r['perdus'].append('%d sortes d\'objets de trop dans le sac' % (len(sac) - MAX_SAC)); sac = dict(list(sac.items())[:MAX_SAC])
    out['sac'] = sac
    eq = [m for m in (_mon(m, ct, r) for m in _liste(s, 'equipe')) if m]
    res = [m for m in (_mon(m, ct, r) for m in _liste(s, 'reserve')) if m]
    if not eq and res:
        eq.append(res.pop(0))
    if not eq:
        raise Pas2D('Aucun Animone de cette équipe n\'existe dans Animone 3D.')
    for m in eq:
        m.pop('ranch', None)
    res = eq[6:] + res; out['equipe'] = eq[:6]
    if len(res) > MAX_RESERVE:
        r['perdus'].append('%d Animones de trop dans la réserve (600 au plus)' % (len(res) - MAX_RESERVE)); del res[MAX_RESERVE:]
    pris = [e for e in _liste(s, 'pris') if e in ct.especes]
    out['vus'] = list(dict.fromkeys([e for e in _liste(s, 'vus') if e in ct.especes] + pris)); out['attrapes'] = pris
    out['apparence'] = _apparence(s.get('apparence'), ct)
    # la vie au village (vieSauver, vie.h)
    if res:
        out['reserve'] = res
    if s.get('ranchT'):
        out['ranchT'] = s['ranchT']
    if _liste(s, 'ranchObj'):
        out['ranchObj'] = [o for o in s['ranchObj'] if isinstance(o, str)][:10]
    pe = _dico(s, 'pension')
    if pe:
        out['pension'] = {'animones': [m for m in (_mon(m, ct, r) for m in _liste(pe, 'animones')) if m][:2], 'pas': _ent(pe.get('pas')), 'oeufPret': _ent(pe.get('oeufPret')),
                          'oeufs': [dict({'espece': o['esp'], 'pas': _ent(o.get('pas'), 1)}, **{k: o[k] for k in ('brillant', 'tc', 'lg', 'nouveau') if o.get(k)})
                                    for o in _liste(pe, 'oeufs') if isinstance(o, dict) and o.get('esp') in ct.especes][:3]}
    if _dico(s, 'competences'):
        out['competences'] = s['competences']
    if _liste(s, 'collection') or _liste(s, 'collectionFinie'):
        out['collections'] = {'vues': _liste(s, 'collection'), 'finies': _liste(s, 'collectionFinie'), 'pris': [], 'jour': 0}
    if _dico(s, 'vivant'):                           # l'expédition, la Route des Cartes, les cartes de mes Animones : mêmes clés
        out['vivant'] = s['vivant']
    for k in ('cartesDuel', 'cartesBrillantes', 'deckDuel', 'decksDuel'):
        if s.get(k):
            out[k] = s[k]
    # le Village des Joueurs et la maison (village.h, maison.h) ; le NAS d'Animone 3D rend le terrain s'il est libre
    for k in ('terrain', 'champs', 'champsT', 'facade', 'maisonSol', 'maisonMur'):
        if s.get(k):
            out[k] = s[k]
    if _dico(s, 'panier'):
        out['panier'] = [{'id': i, 'n': _ent(n)} for i, n in s['panier'].items() if i in ct.objets and _ent(n) > 0][:16]
    if _liste(s, 'jardin'):
        out['jardin'] = [{k: o.get(k, 0) for k in ('ou', 'plante', 'etape', 'arrose', 't')} for o in s['jardin'] if isinstance(o, dict) and o.get('ou')][:40]
    if meubles:
        out['meubles'] = meubles
    if dehors:
        out['dehors'] = dehors
    # les missions (celles du jour sont retirées au sort) et les médailles (succesSauver, succes.h)
    out['stats'] = [_ent(v) for v in _liste(s, 'stats')][:9]
    out['compteurs'] = _dico(s, 'compteurs')
    out['missions'] = {'jour': 0, 'reussies': _ent(_dico(s, 'missions').get('reussies')), 'liste': [], 'semaine': 0, 'listeS': []}
    if s.get('titre'):
        out['titre'] = str(s['titre'])
    if r['formes']:
        r['notes'].append('%d Animone(s) de forme régionale : ils ont leur forme habituelle en 3D.' % r['formes'])
    d = out['drapeaux']
    r['bilan'] = {'equipe': ['%s niv. %d' % (m.get('surnom') or m['animone'], m['niveau']) for m in out['equipe']], 'reserve': len(res), 'attrapes': len(pris),
                  'badges': sum(1 for x in d if x.startswith('badge-')), 'quetes': sum(1 for x in d if x.startswith('quete:') and x.endswith(':finie')),
                  'argent': out['argent'], 'bulles': bulles + sum(n for i, n in sac.items() if ct.objets[i].get('type') == 'capture'), 'objets': len(sac), 'cartesDuel': len(out.get('cartesDuel') or {}), 'meubles': len(meubles) + len(dehors), 'carte': carte}
    r['perdus'] = list(dict.fromkeys(r['perdus']))[:40]; r['notes'] = list(dict.fromkeys(r['notes']))[:40]
    return out, r


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    ctx = sys.argv[sys.argv.index('--contenu') + 1] if '--contenu' in sys.argv else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'contenu')
    if '--contenu' in sys.argv:
        a.remove(ctx)
    if len(a) != 2:
        sys.exit(__doc__)
    if os.path.abspath(a[0]) == os.path.abspath(a[1]):
        sys.exit('La sauvegarde 3D doit être un autre fichier.')
    try:
        with open(a[0], encoding='utf-8') as f:
            s, nom = lire2d(f.read())
        out, r = convertir(s, Contenu(ctx))
    except (Pas2D, OSError) as e:
        sys.exit(str(e))
    with open(a[1], 'w', encoding='utf-8') as f:
        json.dump(out, f, ensure_ascii=False)
    print('%s : %s' % (nom, ', '.join('%s %s' % (k, v if not isinstance(v, list) else ' / '.join(v)) for k, v in r['bilan'].items())))
    for x in r['notes'] + ['Perdu : ' + p for p in r['perdus']]:
        print('  - ' + x)


if __name__ == '__main__':
    main()
