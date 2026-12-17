#!/usr/bin/env python3
"""Une sauvegarde d'Animone 2D bien remplie (au format de partieToJSON, source/jeu.h d'Animone 2D), pour les essais de convertir2d.py.

    python3 tools/sauvegarde2d_essai.py <sortie 2D .json> [<sortie convertie 3D .json>]"""
import json, os, sys
ICI = os.path.dirname(os.path.abspath(__file__)); DEPOT = os.path.dirname(ICI)
sys.path.insert(0, os.path.join(DEPOT, 'serveur', 'atelier3d')); sys.dont_write_bytecode = True
import convertir2d      # noqa: E402


def _lj(rel):
    with open(os.path.join(DEPOT, 'contenu', rel), encoding='utf-8') as f:
        return json.load(f)


def sauvegarde():
    objets = [o['id'] for o in _lj('objets.json')['objets'] if 'bulle' not in o['id'] and not o['id'].startswith('meuble-')][:90]
    m = lambda esp, niv, **k: dict({'esp': esp, 'niv': niv, 'xp': niv ** 3, 'hp': 20, 'ami': 120, 'att': ['bousculade', 'calinou']}, **k)
    cartes = [c for c in _lj('cartes/liste.json')]
    drap = ['badge-feuille', 'quete:farine-margot', 'quete:farine-margot:finie', 'dresseur:route-1:12', 'ramasse:route-1:7', 'ouvert:bois-des-champignons:11', 'succes:heros',
            'gardien:bois-des-champignons:10', 'tenue:g:haut:6', 'titre:Cordon bleu', 'cueilli:route-1:5:2026-12-16', 'ouvert:tour-etage-3:4', 'diff:facile', 'visite:route-1']
    drap += ['dresseur:%s:%d' % (c if isinstance(c, str) else c['id'], n) for c in cartes for n in range(900, 925)][:1500]
    return {'version': 2, 'carte': 'bourg-trefle', 'x': 14, 'y': 6, 'soinCarte': 'bourg-trefle', 'soinX': 14, 'soinY': 6, 'temps': 36000, 'argent': 4321, 'joueur': 'Essai',
            'apparence': 'f,1,2,3,4,5,1,1,1,3', 'musique': .5,
            'equipe': [m('trefflin', 22, surnom='Feuillu', brillant=1, tn='bandeau-force', nee=20261201, lieu='Route 1', vic=12, rub='cent'), m('braisou', 18, etat=1, hp=0)],
            'reserve': [m('mimouton', 9, rn=1, pa=.5), m('zapinou', 7, rn=2), m('bulloutre', 30, forme=1, tc=0x5fa8d9, lg='Azur'), m('animone-fantome', 5)],
            'sac': dict({o: i + 1 for i, o in enumerate(objets)}, **{'bulle': 4, 'super-bulle': 3, 'objet-fantome': 2}),
            'vus': ['trefflin', 'braisou', 'mimouton', 'zapinou', 'bulloutre'], 'pris': ['trefflin', 'braisou', 'mimouton', 'zapinou', 'bulloutre'], 'drapeaux': drap,
            'jour': '2026-12-16', 'jardin': [{'ou': 'bourg-trefle:40', 'plante': 'baie', 'etape': 2, 'arrose': 1, 't': 1765000000}], 'tourGraine': 5, 'tourMax': 12, 'tourPalier': 10,
            'stats': [40, 200, 12, 9, 3, 5000, 8, 4, 2], 'compteurs': {'miner': 7, 'planter': 3}, 'missions': {'jour': 20261216, 'reussies': 14, 'liste': [{'id': 'x', 'but': 1}]},
            'titre': 'Cordon bleu', 'pension': {'animones': [m('mimouton', 10)], 'pas': 30, 'oeufPret': 0, 'oeufs': [{'esp': 'zapinou', 'pas': 120, 'brillant': 1}]},
            'champs': 8, 'panier': {'baie-douce': 5}, 'competences': {'cuisine': 60, 'minage': 25}, 'collection': ['coquillage-rose'], 'collectionFinie': [], 'trouvailles': {'jour': 1, 'pris': []},
            'meubles': [{'id': 'meuble-lit', 'x': 2, 'y': 3}], 'dehors': [], 'facade': 1, 'maisonSol': 'parquet-clair', 'retires': [], 'controle': {'limite': 0},
            'cartesDuel': {'trefflin': 2}, 'cartesBrillantes': {'trefflin': 1}, 'deckDuel': ['trefflin'], 'vivant': {'routeMeilleur': 4}}


if __name__ == '__main__':
    s = sauvegarde()
    with open(sys.argv[1], 'w', encoding='utf-8') as f:
        json.dump(s, f, ensure_ascii=False)
    if len(sys.argv) > 2:
        out, bilan = convertir2d.convertir(convertir2d.lire2d(s)[0], convertir2d.Contenu(os.path.join(DEPOT, 'contenu')))
        with open(sys.argv[2], 'w', encoding='utf-8') as f:
            json.dump(out, f, ensure_ascii=False)
        print(json.dumps(bilan, ensure_ascii=False))
