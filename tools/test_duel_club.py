#!/usr/bin/env python3
"""test_duel_club.py — essaie le duel classé, la coupe du week-end et la bourse d'échange du serveur (serveur3d.py, contenu/duel3d.json).

    python3 tools/test_duel_club.py        # doit finir par « 0 erreur(s) »

Un serveur local (le contenu du dépôt, des données dans un dossier temporaire), relancé à une autre date : deux joueurs se trouvent, le classement
et la coupe comptent, la coupe puis la saison finissent (les lots par courrier, une seule fois), une annonce trop vieille rend sa carte.
"""
import json, os, shutil, socket, subprocess, sys, tempfile, time, urllib.error, urllib.request

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ERREURS = 0


def verifier(ok, quoi):
    global ERREURS
    print(('OK     : ' if ok else 'ÉCHEC  : ') + quoi, flush=True)
    ERREURS += 0 if ok else 1


def port_libre():
    s = socket.socket(); s.bind(('127.0.0.1', 0)); p = s.getsockname()[1]; s.close()
    return p


class Serveur:
    """Le serveur, un jour donné."""
    def __init__(self, donnees, jour):
        self.base = 'http://127.0.0.1:%d' % port_libre()
        env = dict(os.environ, ANIMONE3D_DONNEES=donnees, ANIMONE3D_MAJ_AUTO='0', ANIMONE_DATE=jour)
        self.p = subprocess.Popen([sys.executable, os.path.join(RACINE, 'serveur', 'serveur3d.py'), os.path.join(RACINE, 'contenu'), self.base.rsplit(':', 1)[1]],
                                  env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, cwd=donnees)
        for _ in range(100):
            try:
                urllib.request.urlopen(self.base + '/api/etat', timeout=5); break
            except OSError:
                time.sleep(.2)

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.p.terminate(); self.p.wait(10)

    def api(self, quoi, d):
        r = urllib.request.Request(self.base + '/api/jeu/' + quoi, json.dumps(d).encode(), {'Content-Type': 'application/json'})
        try:
            return json.load(urllib.request.urlopen(r, timeout=10))
        except urllib.error.HTTPError as e:
            return json.loads(e.read().decode('utf-8') or '{}')


def main():
    donnees = tempfile.mkdtemp(prefix='animone3d-club-')
    with open(os.path.join(RACINE, 'contenu', 'duel3d.json'), encoding='utf-8') as f:
        reglages = json.load(f)
    deck = ','.join(reglages['departs']['decks'][0]['cartes'])

    def lettres(p):
        """Le courrier d'un joueur, dans sa partie sur le NAS."""
        with open(os.path.join(donnees, 'parties', p['id'] + '.json'), encoding='utf-8') as f:
            return json.load(f).get('courrier') or []
    try:
        with Serveur(donnees, '2026-12-12') as s:                    # un samedi
            a, b = (s.api('creer', {'nom': n, 'code': '1111'}) for n in ('Ana', 'Bob'))
            for p in (a, b):
                s.api('presence', {'id': p['id'], 'jeton': p['jeton'], 'carte': 'bourg-trefle', 'x': 1, 'z': 1})

            def duel(coupe):
                r1 = s.api('cartes/classe/chercher', {'id': a['id'], 'jeton': a['jeton'], 'deck': deck, 'coupe': coupe})
                r2 = s.api('cartes/classe/chercher', {'id': b['id'], 'jeton': b['jeton'], 'deck': deck, 'coupe': coupe})
                r1b = s.api('cartes/classe/chercher', {'id': a['id'], 'jeton': a['jeton'], 'deck': deck, 'coupe': coupe, 'suite': 1})
                verifier(r1.get('attente') == 1 and r2.get('combat') and r1b.get('combat') == r2['combat'], 'deux joueurs se trouvent (%s)' % ('la coupe' if coupe else 'classé'))
                x = s.api('cartes/classe/resultat', {'id': a['id'], 'jeton': a['jeton'], 'ticket': r1b.get('ticket'), 'gagne': 1})
                y = s.api('cartes/classe/resultat', {'id': b['id'], 'jeton': b['jeton'], 'ticket': r2.get('ticket'), 'gagne': 1})      # il se dit gagnant aussi
                verifier(x.get('gagne') == 1 and y.get('gagne') == 0, 'un seul gagnant, même si les deux le disent')
                verifier(s.api('cartes/classe/resultat', {'id': a['id'], 'jeton': a['jeton'], 'ticket': r1b.get('ticket'), 'gagne': 1}).get('deja') == 1, 'un résultat ne compte qu\'une fois')
                return x, y
            x, y = duel(0)
            d = reglages['classe']['depart']
            verifier(x['points'] == d + 16 and y['points'] == d - 16, 'à égalité de points, 16 points passent de l\'un à l\'autre')
            x, y = duel(1)
            verifier(x['points'] == reglages['coupe']['victoire'] and y['points'] == reglages['coupe']['defaite'] and x['place'] == 1, 'la coupe compte ses points')
            r = s.api('cartes/bourse/poser', {'id': a['id'], 'jeton': a['jeton'], 'donne': {'id': 'pyrenard', 'b': 1, 'v': 'royale'}, 'veut': 'spectrou'})
            verifier(r.get('ok') == 1, 'une annonce à la bourse')
            i = s.api('cartes/bourse/liste', {'id': b['id'], 'jeton': b['jeton']})['annonces'][0]['id']
            verifier(bool(s.api('cartes/bourse/prendre', {'id': b['id'], 'jeton': b['jeton'], 'annonce': i, 'donne': {'id': 'patissou'}}).get('erreur')), 'la bourse refuse une autre carte')
            r = s.api('cartes/bourse/prendre', {'id': b['id'], 'jeton': b['jeton'], 'annonce': i, 'donne': {'id': 'spectrou'}})
            verifier(r.get('carte') == {'id': 'pyrenard', 'b': 1, 'v': 'royale'} and [m['cartesPlus'][0]['id'] for m in lettres(a) if m.get('cartesPlus')] == ['spectrou'], 'l\'échange : la carte brillante part, l\'autre arrive par courrier')
            verifier(bool(s.api('cartes/bourse/prendre', {'id': b['id'], 'jeton': b['jeton'], 'annonce': i, 'donne': {'id': 'spectrou'}}).get('erreur')), 'une annonce ne se prend qu\'une fois')
            s.api('cartes/bourse/poser', {'id': b['id'], 'jeton': b['jeton'], 'donne': {'id': 'patissou', 'b': 0, 'v': ''}, 'veut': 'spectrou'})
        ch = os.path.join(donnees, 'duel-bourse.json')                # l'annonce de Bob a vieilli
        with open(ch, encoding='utf-8') as f:
            j = json.load(f)
        j['annonces'][0]['t'] -= (reglages['bourse']['jours'] + 1) * 86400
        with open(ch, 'w', encoding='utf-8') as f:
            json.dump(j, f)
        with Serveur(donnees, '2026-12-14') as s:                    # le lundi : la coupe est finie
            a, b = (dict(p, **s.api('ouvrir', {'id': p['id'], 'code': '1111'})) for p in (a, b))
            for _ in range(2):
                e = s.api('cartes/classe/etat', {'id': a['id'], 'jeton': a['jeton']})
            coupe = [[m for m in lettres(p) if 'week-end' in m.get('texte', '')] for p in (a, b)]
            verifier(e['coupe']['ouverte'] == 0 and [len(l) for l in coupe] == [1, 1] and coupe[0][0].get('boosters') == reglages['coupe']['lots'][0]['boosters'], 'la coupe finie : un lot chacun, une seule fois')
            verifier(bool(s.api('cartes/classe/chercher', {'id': a['id'], 'jeton': a['jeton'], 'deck': deck, 'coupe': 1}).get('erreur')), 'pas de coupe le lundi')
            r = s.api('cartes/bourse/liste', {'id': a['id'], 'jeton': a['jeton']})
            verifier(r['annonces'] == [] and [m['cartesPlus'][0]['id'] for m in lettres(b) if m.get('cartesPlus')] == ['patissou'], 'une annonce trop vieille rend sa carte')
        with Serveur(donnees, '2027-01-02') as s:                    # le mois suivant : la saison est finie
            a = dict(a, **s.api('ouvrir', {'id': a['id'], 'code': '1111'}))
            for _ in range(2):
                e = s.api('cartes/classe/etat', {'id': a['id'], 'jeton': a['jeton']})
            verifier(e['points'] == d + 8 and e['v'] == 0, 'nouvelle saison : à mi-chemin du départ')
            verifier(len([m for m in lettres(a) if 'saison' in m.get('texte', '')]) == (1 if d + 16 >= reglages['classe']['lots'][0]['points'] else 0), 'le lot de la saison d\'après le meilleur rang')
    finally:
        shutil.rmtree(donnees, ignore_errors=True)
    print('%d erreur(s)' % ERREURS)
    return 1 if ERREURS else 0


if __name__ == '__main__':
    sys.exit(main())
