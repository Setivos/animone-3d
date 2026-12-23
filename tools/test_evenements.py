#!/usr/bin/env python3
"""Essai des événements en ligne côté serveur (serveur3d.py : evt_*, contenu/evenements3d.json ; source/evenements3d.h fait les mêmes dates).

    python3 tools/test_evenements.py

Les dates de chaque fête (dont Pâques et le Nouvel An, à cheval sur deux années), puis, sur un serveur lancé le jour de Pâques avec trois joueurs :
trouver, partager avec les amis de la même carte, les objectifs du village par lettre, les paniers, les surprises cachées, l'atelier (compteurs,
publication). Finit par « 0 erreur(s) » si tout va bien."""
import datetime, http.cookiejar, json, os, shutil, subprocess, sys, tempfile, time, urllib.error, urllib.request

DEPOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); PORT = 8895; erreurs = 0


def verif(ok, quoi):
    global erreurs
    print(('ok    ' if ok else 'ECHEC ') + quoi, flush=True); erreurs += 0 if ok else 1


def dates(tmp):
    os.environ['ANIMONE3D_DONNEES'] = os.path.join(tmp, 'donnees-dates'); sys.path.insert(0, os.path.join(DEPOT, 'serveur')); sys.dont_write_bytecode = True
    import serveur3d as s
    s.RACINE = os.path.join(DEPOT, 'contenu')
    vu = {j: s.evt_du_jour(datetime.date.fromisoformat(j))[1] for j in ('2026-12-10', '2026-12-29', '2026-12-31', '2027-01-01', '2027-01-04', '2027-02-14', '2027-02-17', '2027-03-28', '2027-03-29', '2027-03-30', '2027-06-10', '2027-10-31')}
    voulu = {'2026-12-10': 'noel:2026', '2026-12-29': 'noel:2026', '2026-12-31': 'nouvel-an:2026', '2027-01-01': 'nouvel-an:2026', '2027-01-04': 'noel:2026', '2027-02-14': 'coeurs:2027', '2027-02-17': '',
             '2027-03-28': 'paques:2027', '2027-03-29': 'paques:2027', '2027-03-30': '', '2027-06-10': '', '2027-10-31': 'halloween:2027'}
    faux = {j: (vu[j], voulu[j]) for j in voulu if vu[j] != voulu[j]}
    verif(not faux, 'les dates des cinq fêtes %s' % (faux or ''))
    verif([str(s._paques(a)) for a in (2024, 2025, 2026, 2027, 2038)] == ['2024-03-31', '2025-04-20', '2026-04-05', '2027-03-28', '2038-04-25'], 'le dimanche de Pâques')


def main():
    tmp = tempfile.mkdtemp(prefix='evenements3d-')
    try:
        dates(tmp)
        shutil.copytree(os.path.join(DEPOT, 'serveur'), os.path.join(tmp, 'serveur'), ignore=shutil.ignore_patterns('__pycache__', 'donnees', 'admin.json'))
        shutil.copytree(os.path.join(DEPOT, 'contenu'), os.path.join(tmp, 'contenu'))
        env = dict(os.environ, PYTHONIOENCODING='utf-8', ANIMONE3D_DONNEES=os.path.join(tmp, 'donnees'), ANIMONE_DATE='2027-03-28')
        srv = subprocess.Popen([sys.executable, 'serveur3d.py', '../contenu', str(PORT)], cwd=os.path.join(tmp, 'serveur'), env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            essai()
        finally:
            srv.terminate(); srv.wait(5)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print('%d erreur(s)' % erreurs)
    return 1 if erreurs else 0


def essai():
    base = 'http://127.0.0.1:%d' % PORT; op = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))

    def poster(chemin, d):
        try:
            return json.loads(op.open(urllib.request.Request(base + chemin, data=json.dumps(d).encode(), method='POST'), timeout=60).read().decode('utf-8'))
        except urllib.error.HTTPError as e:
            try:
                return dict(json.loads(e.read().decode('utf-8')), refus=1)
            except ValueError:
                return {'refus': 1}
    jeu = lambda j, quoi, **d: poster('/api/jeu/' + quoi, dict(j, **d))
    admin = lambda quoi, d=None: poster('/api/admin/' + quoi, d or {})
    refus = lambda r: bool(r.get('refus') or r.get('erreur'))
    for _ in range(50):
        try:
            op.open(base + '/atelier/', timeout=2); break
        except OSError:
            time.sleep(0.2)
    admin('motdepasse', {'mdp': 'essai-evenements'})
    cfg = json.load(open(os.path.join(DEPOT, 'contenu', 'evenements3d.json'), encoding='utf-8')); A = cfg['amis']; K = 'paques:2027'

    def joueur(nom):
        r = poster('/api/jeu/creer', {'nom': nom, 'code': '1234'}); j = {'id': r['id'], 'jeton': r['jeton']}
        jeu(j, 'sauver', partie={'carte': 'bourg-trefle', 'equipe': [{'animone': 'braisou', 'niveau': 7}]}); return j
    pres = lambda j, carte='bourg-trefle': jeu(j, 'presence', carte=carte, lieu='', x=5, z=5, angle=0)
    lina, sam, zoe = joueur('Lina'), joueur('Sam'), joueur('Zoé')
    f = pres(lina).get('fete') or {}
    verif(f.get('cle') == K and f.get('commun') == 0, 'la présence donne l\'événement du jour'); pres(sam); pres(zoe, 'route-1')
    # trouver, et partager avec l'ami de la même carte
    jeu(lina, 'evt_trouve', cle=K, n=5, direct=5); jeu(lina, 'evt_trouve', cle=K, n=5, direct=5); fs, fz = pres(sam)['fete'], pres(zoe, 'route-1')['fete']
    verif(fs['commun'] == 5 and pres(lina)['fete']['moi'] == 5, 'envoyer deux fois le même total ne compte qu\'une fois')
    verif(fs['part'] == 5 * A['partage'] and fs['mots'] and 'Lina' in fs['mots'][-1][1] and fz['part'] == 0, 'l\'ami de la même carte en reçoit, pas celui qui est ailleurs')
    for n in range(15, 200, 10):
        jeu(lina, 'evt_trouve', cle=K, n=n, direct=10)
    verif(pres(sam)['fete']['part'] == A['partageJour'], 'le partage s\'arrête à %d par jour' % A['partageJour'])
    verif(refus(jeu(lina, 'evt_trouve', cle='noel:2026', n=9)), 'un événement fini est refusé')
    # tout le village : 195 trouvailles, les deux premiers objectifs ; Sam, qui arrive après, les reçoit aussi
    lettres = lambda j, c='bourg-trefle': pres(j, c).get('courrier') or []; vill = next(e for e in cfg['evenements'] if e['id'] == 'paques')['village']
    pal = [p for p in vill if p['n'] <= 195]; ll = lettres(lina); dus = {}
    for p in pal:
        for o, q in p['objets'].items():
            dus[o] = dus.get(o, 0) + q
    recu = {}
    for l in ll:
        for o, q in l['objets'].items():
            recu[o] = recu.get(o, 0) + q
    verif(len(pal) == 2 and recu == dus and sum(l.get('argent', 0) for l in ll) == sum(p['argent'] for p in pal), 'les objectifs du village arrivent par lettre, une fois')
    verif(not lettres(sam), 'pas de récompense pour qui n\'a rien trouvé'); jeu(sam, 'evt_trouve', cle=K, n=1); ls = lettres(sam)
    verif(len(ls) == 1 and ls[0]['objets'] == dus, 'celui qui arrive après la reçoit aussi')
    # les paniers
    a = jeu(lina, 'evt_amis', cle=K); idz = next(x['id'] for x in a['amis'] if x['nom'] == 'Zoé'); ids = next(x['id'] for x in a['amis'] if x['nom'] == 'Sam')
    verif(len(a['amis']) == 2 and a['paniers'] == A['paniersJour'], 'la liste des amis'); r = jeu(lina, 'evt_panier', cle=K, pour=idz); lz = lettres(zoe, 'route-1')
    verif(r.get('ok') and len(lz) == 1 and lz[0]['de'] == 'Lina' and lz[0]['objets'].get('oeuf-peint', 0) >= A['panierMerci'], 'un panier surprise arrive chez Zoé')
    verif(refus(jeu(lina, 'evt_panier', cle=K, pour=idz)) and refus(jeu(lina, 'evt_panier', cle=K, pour=lina['id'])), 'pas deux fois le même jour, ni à soi-même')
    verif(jeu(lina, 'evt_panier', cle=K, pour=ids).get('ok') and jeu(lina, 'evt_amis', cle=K)['paniers'] == A['paniersJour'] - 2, 'les paniers se comptent')
    # les surprises cachées
    verif(jeu(lina, 'evt_cacher', cle=K, carte='bourg-trefle', x=5, z=5).get('ok') and refus(jeu(lina, 'evt_cacher', cle=K, carte='bourg-trefle', x=5, z=6)), 'cacher une surprise, pas deux au même endroit')
    c = pres(sam)['fete']['caches']; verif(len(c) == 1 and c[0]['nom'] == 'Lina' and not pres(lina)['fete']['caches'] and not pres(zoe, 'route-1')['fete']['caches'], 'les autres la voient sur cette carte, pas elle')
    verif(refus(jeu(lina, 'evt_prendre', cle=K, cache=c[0]['k'])), 'on ne prend pas la sienne'); av = pres(lina)['fete']['part']; r = jeu(sam, 'evt_prendre', cle=K, cache=c[0]['k'])
    verif(r.get('gain') == A['cachetteGain'] and pres(lina)['fete']['part'] == av + A['cachetteMerci'] and not pres(sam)['fete']['caches'], 'Sam la trouve, Lina est remerciée')
    verif(refus(jeu(zoe, 'evt_prendre', cle=K, cache=c[0]['k'])), 'trop tard pour les autres')
    for i in range(1, A['cachettesJour']):
        jeu(lina, 'evt_cacher', cle=K, carte='bourg-trefle', x=5 + 4 * i, z=5)
    verif(refus(jeu(lina, 'evt_cacher', cle=K, carte='route-1', x=5, z=5)), 'pas plus de %d par jour' % A['cachettesJour'])
    # l'atelier
    d = admin('atelier/direct', {'quoi': 'evenements'}); verif(d['cle'] == K and len(d['prochains']) == 5 and d['comptes'][0]['commun'] == 196 and d['comptes'][0]['joueurs'][0]['nom'] == 'Lina', 'l\'atelier : en ce moment et qui a trouvé quoi')
    verif({p['id']: (p['du'], p['au']) for p in d['prochains']}['halloween'] == ('2027-10-24', '2027-11-02'), 'les prochaines dates')
    verif(not [x for x in admin('atelier/verifier')['soucis'] if x['onglet'] == 'evenements'], 'Vérifier : aucun souci')
    l = admin('atelier/lire', {'chemin': 'evenements3d.json'}); next(e for e in l['donnees']['evenements'] if e['id'] == 'paques').update(etat='fermee', monnaie='objet-fantome')
    admin('atelier/ecrire', {'chemin': 'evenements3d.json', 'donnees': l['donnees'], 'version': l['version']})
    verif(pres(sam).get('fete', {}).get('cle') == K, 'un brouillon ne change rien pour les joueurs'); verif(len([x for x in admin('atelier/verifier')['soucis'] if x['onglet'] == 'evenements']) == 1, 'Vérifier trouve l\'objet inconnu')
    r = admin('publier'); verif(not refus(r) and not pres(sam).get('fete'), 'publié : l\'événement est fermé')
    verif(not refus(admin('atelier/direct', {'quoi': 'evenements', 'action': 'remettre', 'cle': K})) and not admin('atelier/direct', {'quoi': 'evenements'})['comptes'], 'remettre à zéro')


if __name__ == '__main__':
    sys.exit(main())
