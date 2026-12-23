#!/usr/bin/env python3
"""Un faux joueur en ligne pour les tests (tools/test_pc.sh enligne) : il crée la partie « Lina » (code 4321) sur le
serveur d'Animone 3D, puis donne sa présence deux fois par seconde, toujours à côté du premier autre joueur qu'il voit
sur Bourg-Trèfle (il le « suit »).
    python3 tools/faux_joueur.py http://127.0.0.1:8187 [secondes]"""
import json, sys, time, urllib.request

URL = sys.argv[1].rstrip('/')
DUREE = float(sys.argv[2]) if len(sys.argv) > 2 else 120


def api(quoi, d):
    r = urllib.request.Request(URL + '/api/jeu/' + quoi, json.dumps(d).encode(), {'Content-Type': 'application/json'})
    return json.load(urllib.request.urlopen(r, timeout=5))


p = api('creer', {'nom': 'Lina', 'code': '4321'})
moi = {'id': p['id'], 'jeton': p['jeton']}
api('sauver', dict(moi, partie={'carte': 'bourg-trefle', 'equipe': [{'animone': 'braisou', 'niveau': 7}]}))
x, z, angle = 10.5, 10.5, 0.0
monte = {}
fin = time.time() + DUREE
while time.time() < fin:
    r = api('presence', dict(dict(moi, carte='bourg-trefle', lieu='Bourg-Trèfle', x=x, z=z, angle=angle, suit='braisou', marche=0, geste=2, look='haut:veste:e07a9a,cheveux:queue:d8a24a'), **monte))
    f = r.get('fete') or {}
    if f.get('commun') and not f.get('moi'):               # l'événement en ligne : quand Sam a trouvé quelque chose, Lina trouve aussi, et cache une surprise
        api('evt_trouve', dict(moi, cle=f['cle'], n=2, direct=2)); api('evt_cacher', dict(moi, cle=f['cle'], carte='bourg-trefle', x=12, z=5))
    if r.get('ici'):
        a = next((q for q in r['ici'] if q.get('nom') == 'Sam'), r['ici'][0])      # le joueur du scénario (Zoé est là aussi)
        x, z, angle = a['x'] + 1.6, a['z'] + 1.2, 3.9      # à côté de lui, tournée vers lui
        monte = {'monture': 1, 'selle': 'nuage', 'suit': 'pyrenard'} if a.get('monture') == 1 and a.get('selle') == 'fraise' else {}      # il monte sur son Animone : elle aussi
    time.sleep(0.5)
