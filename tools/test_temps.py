#!/usr/bin/env python3
"""test_temps.py — essaie le temps du jeu de l'admin (« Temps et météo », serveur3d.py : temps_admin, temps_vue).

    python3 tools/test_temps.py        # doit finir par « 0 erreur(s) »

Un serveur local (le contenu du dépôt, des données dans un dossier temporaire) : la vitesse, l'heure mise à la main,
le temps arrêté, le retour au temps réel, la météo partout ; /api/temps et la présence des joueurs donnent le même temps.
"""
import http.cookiejar, json, os, socket, subprocess, sys, tempfile, time, urllib.request

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ERREURS = 0


def verifier(ok, quoi):
    global ERREURS
    print(('OK     : ' if ok else 'ÉCHEC  : ') + quoi, flush=True)
    ERREURS += 0 if ok else 1


def port_libre():
    s = socket.socket(); s.bind(('127.0.0.1', 0)); p = s.getsockname()[1]; s.close()
    return p


def main():
    donnees = tempfile.mkdtemp(prefix='animone3d-temps-')
    mdp = os.path.join(RACINE, 'serveur', 'admin.json'); garde = open(mdp, 'rb').read() if os.path.exists(mdp) else None
    if garde is not None:
        os.remove(mdp)                 # le mot de passe de la page d'admin (à côté de serveur3d.py) : remis à la fin
    port = port_libre(); base = 'http://127.0.0.1:%d' % port
    env = dict(os.environ, ANIMONE3D_DONNEES=donnees, ANIMONE3D_MAJ_AUTO='0')
    srv = subprocess.Popen([sys.executable, os.path.join(RACINE, 'serveur', 'serveur3d.py'), os.path.join(RACINE, 'contenu'), str(port)],
                           env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, cwd=donnees)
    try:
        for _ in range(50):
            try:
                urllib.request.urlopen(base + '/api/etat', timeout=1); break
            except OSError:
                time.sleep(.2)
        op = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))

        def admin(d):
            r = urllib.request.Request(base + '/api/admin/temps', json.dumps(d).encode(), {'Content-Type': 'application/json'})
            return json.load(op.open(r, timeout=5))

        def jeu(q, d):
            r = urllib.request.Request(base + '/api/jeu/' + q, json.dumps(d).encode(), {'Content-Type': 'application/json'})
            return json.load(urllib.request.urlopen(r, timeout=5))

        def get_temps():
            return json.load(urllib.request.urlopen(base + '/api/temps', timeout=5))

        op.open(urllib.request.Request(base + '/api/admin/motdepasse', json.dumps({'mdp': 'essai123'}).encode()), timeout=5)
        t = admin({})
        heure_nas = (time.time() + time.localtime().tm_gmtoff) % 86400 / 3600
        verifier(t['reel'] == 1 and t['v'] == 1 and abs(t['heure'] - heure_nas) < .01, 'au début : l\'heure du NAS, en temps réel')

        t = admin({'action': 'heure', 'heure': 22.5})
        verifier(abs(t['heure'] - 22.5) < .01 and not t['reel'], 'l\'heure du jeu mise à 22 h 30')
        j0 = t['jour']
        t = admin({'action': 'heure', 'heure': 6})
        verifier(abs(t['heure'] - 6) < .01 and t['jour'] == j0 + 1, '6 h plus tôt : le jour suivant (le temps ne recule pas)')

        t = admin({'action': 'vitesse', 'vitesse': 72})
        s0 = t['s']; time.sleep(1)
        g = get_temps()
        verifier(g['v'] == 72 and 60 < g['s'] - s0 < 110, 'x72 (1 jour = 20 min) : une seconde = 72 secondes du jeu (%.0f)' % (g['s'] - s0))

        t = admin({'action': 'vitesse', 'vitesse': 0}); s0 = t['s']; time.sleep(.5)
        verifier(get_temps()['s'] == s0, 'le temps arrêté ne bouge plus')

        t = admin({'action': 'meteo', 'meteo': 'neige', 'minutes': 30})
        verifier(t.get('m') == 'neige' and 1700 < t.get('mr', 0) <= 1800, 'la neige partout pendant 30 min')
        p1 = jeu('creer', {'nom': 'Lou', 'code': '1234'}); p2 = jeu('creer', {'nom': 'Max', 'code': '1234'})
        r1 = jeu('presence', {'id': p1['id'], 'jeton': p1['jeton'], 'carte': 'route-1', 'x': 2, 'z': 2})
        r2 = jeu('presence', {'id': p2['id'], 'jeton': p2['jeton'], 'carte': 'bourg-trefle', 'x': 2, 'z': 2})
        verifier(r1.get('temps') == r2.get('temps') and r1['temps'].get('m') == 'neige' and r1['temps']['s'] == s0,
                 'deux joueurs en ligne reçoivent le même temps et la même météo')
        try:
            admin({'action': 'meteo', 'meteo': 'grele'}); verifier(False, 'une météo inconnue est refusée')
        except urllib.error.HTTPError:
            verifier(True, 'une météo inconnue est refusée')
        t = admin({'action': 'meteo', 'meteo': ''})
        verifier('m' not in t, 'la météo des cartes revient')

        t = admin({'action': 'reel'})
        verifier(t['reel'] == 1 and t['v'] == 1 and abs(t['heure'] - (time.time() + time.localtime().tm_gmtoff) % 86400 / 3600) < .01, 'retour au temps réel')
        reg = json.load(open(os.path.join(donnees, 'temps.json'), encoding='utf-8'))
        verifier(reg['ref_jeu'] is None and reg['vitesse'] == 1, 'gardé dans donnees/temps.json')
    finally:
        srv.terminate(); srv.wait(5)
        if garde is None:
            os.path.exists(mdp) and os.remove(mdp)
        else:
            open(mdp, 'wb').write(garde)
    print('%d erreur(s)' % ERREURS)
    return 1 if ERREURS else 0


if __name__ == '__main__':
    sys.exit(main())
