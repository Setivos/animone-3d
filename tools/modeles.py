"""Écrit contenu/animones/*.json : les données reprises d'Animone (stats, types, attaques) + un modèle 3D en formes simples.

    python3 tools/modeles.py <dossier contenu d'Animone>

Un modèle est une liste de formes : sphere, cone, cylindre ou boite, avec
  pos [x, y, z] (y vers le haut, z vers l'avant), taille [x, y, z] (rayons ; pour cone/cylindre : rayon, hauteur, rayon),
  rot [x, y, z] en degrés, couleur "#rrggbb", lumineux (brille dans le noir), miroir (copie de l'autre côté),
  os (facultatif : l'os qui porte la forme, sinon deviné par tools/gen_animone3d.py).
Le modèle mesure environ 1 de haut ; « echelle » l'agrandit dans le jeu.
"""
import json, os, sys
ICI = os.path.dirname(os.path.abspath(__file__)); RACINE = os.path.dirname(ICI)
src = sys.argv[1]

def S(pos, taille, couleur, rot=None, miroir=False, lumineux=False, forme='sphere'):
    d = {'forme': forme, 'pos': pos, 'taille': taille, 'couleur': couleur}
    if rot: d['rot'] = rot
    if miroir: d['miroir'] = True
    if lumineux: d['lumineux'] = True
    return d
def yeux(x, y, z, r=.055):
    return [S([x, y, z], [r, r * 1.2, r * .7], '#1d1612', miroir=True), S([x + .012, y + .025, z + .03], [.018, .018, .015], '#ffffff', miroir=True)]

MODELES = {
 'braisou': [
    S([0, .38, 0], [.31, .27, .39], '#e8642c'), S([0, .40, .26], [.18, .18, .14], '#fbe7d0'),
    S([0, .78, .2], [.3, .28, .28], '#e8642c'), S([0, .7, .45], [.14, .1, .12], '#fbe7d0'), S([0, .73, .57], [.04, .035, .035], '#3a1a10'),
    *yeux(.11, .83, .44),
    S([.16, 1.06, .16], [.12, .3, .1], '#5a2a1a', rot=[0, 0, -18], miroir=True, forme='cone'),
    S([.15, .1, .18], [.06, .2, .06], '#5a2a1a', miroir=True, forme='cylindre'), S([.15, .1, -.18], [.06, .2, .06], '#5a2a1a', miroir=True, forme='cylindre'),
    S([0, .5, -.42], [.15, .15, .15], '#e8642c'),
    S([0, .8, -.5], [.17, .5, .17], '#ff8a1f', lumineux=True, forme='cone'), S([0, .74, -.5], [.09, .32, .09], '#ffe27a', lumineux=True, forme='cone')],
 'trefflin': [
    S([0, .4, 0], [.3, .32, .28], '#8cc858'), S([0, .38, .18], [.2, .22, .14], '#eef5d0'),
    S([0, .82, .05], [.32, .29, .29], '#8cc858'), S([0, .74, .3], [.12, .08, .06], '#eef5d0'),
    *yeux(.12, .85, .3),
    S([.33, .7, .02], [.08, .28, .12], '#b98a5a', rot=[0, 0, 25], miroir=True),
    S([0, 1.08, .05], [.02, .12, .02], '#3f8a35', forme='cylindre'),
    S([0, 1.2, .05], [.11, .11, .04], '#3f9a3a'), S([.1, 1.14, .05], [.11, .1, .04], '#3f9a3a', miroir=True),
    S([.13, .06, .08], [.09, .06, .12], '#6ea844', miroir=True), S([.25, .45, .12], [.07, .1, .07], '#8cc858', miroir=True),
    S([0, .35, -.28], [.09, .09, .09], '#ffffff')],
 'bulloutre': [
    S([0, .42, 0], [.27, .38, .25], '#3f7fd0'), S([0, .4, .14], [.18, .28, .13], '#f2e6c8'),
    S([0, .9, .02], [.27, .24, .24], '#3f7fd0'), S([0, .84, .22], [.13, .09, .07], '#f2e6c8'), S([0, .88, .29], [.04, .03, .03], '#1a2440'),
    *yeux(.11, .94, .21),
    S([.2, 1.08, 0], [.07, .06, .04], '#3f7fd0', miroir=True),
    S([0, .5, .33], [.17, .17, .17], '#9fdcff', lumineux=True),
    S([.16, .55, .28], [.06, .08, .06], '#3f7fd0', miroir=True), S([.12, .05, .08], [.08, .05, .12], '#3f7fd0', miroir=True),
    S([0, .3, -.32], [.09, .4, .09], '#3f7fd0', rot=[-60, 0, 0], forme='cone')],
 'pioupette': [
    S([0, .5, 0], [.42, .42, .4], '#7fb8ef'), S([0, .45, .18], [.3, .28, .24], '#f3f7fb'),
    S([0, .62, .44], [.07, .16, .07], '#f2a03a', rot=[90, 0, 0], forme='cone'),
    *yeux(.14, .72, .34, .06),
    S([.42, .5, 0], [.09, .2, .18], '#6aa6e3', rot=[0, 0, 25], miroir=True),
    S([0, 1.0, -.02], [.06, .24, .06], '#7fb8ef', forme='cone'), S([.08, .95, -.04], [.05, .18, .05], '#7fb8ef', rot=[0, 0, -25], miroir=True, forme='cone'),
    S([.13, .04, .08], [.09, .04, .14], '#f2a03a', miroir=True, forme='boite'),
    S([0, .45, -.42], [.1, .25, .06], '#6aa6e3', rot=[-110, 0, 0], forme='cone')],
 'lucioly': [
    S([0, .38, 0], [.26, .3, .24], '#2a2f6a'), S([0, .36, .15], [.16, .2, .12], '#f2d68a'),
    S([0, .78, .04], [.28, .26, .26], '#2a2f6a'), S([0, .76, .17], [.2, .17, .12], '#f6dc9a'),
    *yeux(.09, .8, .27),
    S([.1, 1.1, 0], [.02, .3, .02], '#2a2f6a', rot=[0, 0, -15], miroir=True, forme='cylindre'),
    S([.15, 1.26, 0], [.07, .07, .07], '#ffe27a', lumineux=True, miroir=True),
    dict(S([.3, .6, -.12], [.2, .14, .03], '#f7c948', rot=[0, 30, 20], miroir=True), os='bras'),
    S([.11, .05, .06], [.07, .05, .1], '#2a2f6a', miroir=True),
    S([0, .3, -.25], [.12, .12, .12], '#ffe27a', lumineux=True)],
 'mimouton': [
    S([0, .42, -.02], [.36, .3, .42], '#fbe3ea'), S([.18, .5, .12], [.2, .2, .2], '#fff1f4', miroir=True), S([0, .6, -.18], [.24, .2, .24], '#fff1f4'),
    S([0, .74, .36], [.2, .21, .19], '#fbd2dc'), S([0, .9, .34], [.18, .1, .16], '#fff1f4'),
    *yeux(.08, .77, .51, .05),
    S([.21, .76, .34], [.13, .06, .07], '#f59bb2', rot=[0, 20, -35], miroir=True),
    S([.17, .92, .3], [.06, .07, .06], '#ff8fb0', rot=[0, 0, -30], miroir=True, forme='cone'),
    S([.17, .12, .22], [.06, .2, .06], '#b06a7d', miroir=True, forme='cylindre'), S([.17, .12, -.22], [.06, .2, .06], '#b06a7d', miroir=True, forme='cylindre'),
    S([0, .5, -.46], [.09, .09, .09], '#fff1f4')],
 'champichou': [
    S([0, .32, 0], [.22, .24, .2], '#5ea14a'), S([0, .62, .02], [.24, .22, .22], '#f6dfb8'),
    *yeux(.09, .64, .2, .05),
    S([0, .86, 0], [.42, .2, .42], '#d9542e'), S([.2, .94, .18], [.07, .04, .07], '#fff6e8', miroir=True), S([0, 1.02, -.05], [.08, .04, .08], '#fff6e8'),
    S([.3, .86, -.12], [.06, .04, .07], '#fff6e8', miroir=True),
    S([.26, 1.0, 0], [.14, .05, .09], '#4f9a3c', rot=[0, 0, 35], miroir=True),
    S([.24, .38, .06], [.06, .12, .06], '#5ea14a', rot=[0, 0, 30], miroir=True),
    S([.1, .06, .06], [.08, .06, .11], '#3f7a33', miroir=True)],
 'zapinou': [
    S([0, .34, 0], [.25, .27, .23], '#f6d13a'), S([0, .34, .16], [.16, .19, .1], '#fff1b0'),
    S([0, .7, .04], [.27, .25, .24], '#f6d13a'), S([.15, .64, .22], [.07, .06, .04], '#ff9a76', miroir=True),
    *yeux(.1, .73, .24, .05),
    S([.3, .82, -.02], [.09, .26, .07], '#2c3e6e', rot=[0, 0, -55], miroir=True),
    S([0, 1.0, .02], [.1, .22, .1], '#ffe14d', lumineux=True, forme='cone'), S([.09, .95, 0], [.07, .16, .07], '#ffe14d', rot=[0, 0, -30], miroir=True, lumineux=True, forme='cone'),
    S([.22, .36, .12], [.07, .09, .07], '#9cc8ff', miroir=True),
    S([.1, .06, .05], [.08, .06, .11], '#e0b52c', miroir=True), S([0, .3, -.26], [.08, .16, .08], '#2c3e6e', rot=[-40, 0, 0])],
 'goutelette': [
    S([0, .34, 0], [.3, .32, .28], '#5fb4f5'), S([0, .62, 0], [.21, .24, .2], '#5fb4f5'),
    S([0, .86, -.02], [.09, .2, .09], '#7cc6ff', rot=[-15, 0, 0], forme='cone'),
    S([.1, .72, .06], [.06, .08, .05], '#d4f0ff', lumineux=True),
    S([0, .3, .14], [.2, .2, .15], '#a9dcff'),
    *yeux(.09, .52, .23, .05),
    S([.28, .3, .06], [.08, .12, .07], '#5fb4f5', rot=[0, 0, 30], miroir=True),
    S([.12, .04, .04], [.09, .05, .11], '#3f95db', miroir=True)],
 'galetou': [
    S([0, .4, 0], [.4, .34, .36], '#8c8a86'), S([0, .36, .18], [.3, .24, .2], '#a19e98'),
    S([0, .66, -.03], [.36, .14, .32], '#6aa043'), S([.2, .7, .1], [.12, .07, .1], '#7cb350', miroir=True),
    S([0, .8, 0], [.02, .07, .02], '#3f7a2e', forme='cylindre'), S([.05, .87, 0], [.07, .03, .05], '#5aa83a', rot=[0, 0, 25], miroir=True),
    *yeux(.12, .44, .34, .06),
    S([.2, .06, .1], [.1, .07, .12], '#6f6c68', miroir=True)],
}
SQUELETTE = {'trefflin': 'bipede', 'braisou': 'quadrupede', 'bulloutre': 'bipede', 'pioupette': 'oiseau', 'lucioly': 'bipede',
             'mimouton': 'quadrupede', 'champichou': 'bipede', 'zapinou': 'bipede', 'goutelette': 'bipede', 'galetou': 'bipede'}
ECHELLE = {'pioupette': .95, 'lucioly': 1.0, 'braisou': 1.0, 'trefflin': 1.0, 'bulloutre': 1.0,
           'mimouton': 1.0, 'champichou': .9, 'zapinou': .9, 'goutelette': .85, 'galetou': .9}

att = json.load(open(os.path.join(src, 'attaques.json'), encoding='utf-8'))
att = att if isinstance(att, list) else att.get('attaques', att)
att = {a['id']: a for a in att}
garder = {}
os.makedirs(os.path.join(RACINE, 'contenu', 'animones'), exist_ok=True)
for n, mod in MODELES.items():
    j = json.load(open(os.path.join(src, 'creatures', n + '.json'), encoding='utf-8'))
    out = {k: j[k] for k in ('numero', 'id', 'nom', 'types', 'description', 'stats', 'capture', 'xp', 'evolution', 'talent', 'monture', 'nage') if k in j}
    out['attaques'] = [a for a in j['attaques'] if a['id'] in att]
    for a in out['attaques']: garder[a['id']] = att[a['id']]
    out['echelle'] = ECHELLE[n]; out['squelette'] = SQUELETTE[n]; out['modele'] = mod
    open(os.path.join(RACINE, 'contenu', 'animones', n + '.json'), 'w', encoding='utf-8').write(json.dumps(out, ensure_ascii=False, indent=1))
# ---- lot 2 : tous les autres Animones (461 en tout), avec le générateur 3D (tools/dessin3d.py) ----
sys.path.insert(0, ICI)
from dessin3d import depuisDessin, dessinDevine
import recettes3d                # les Animones détaillés, d'après leur image (2026-12-22) : leur recette passe avant le générateur
t = json.load(open(os.path.join(src, 'types.json'), encoding='utf-8'))
couleursTypes = {x['id']: x.get('couleur', '#9fd8ff') for x in t['types']}
fiches = [json.load(open(os.path.join(src, 'creatures', f), encoding='utf-8')) for f in sorted(os.listdir(os.path.join(src, 'creatures'))) if f.endswith('.json')]
fiches.sort(key=lambda j: (j.get('numero', 9999), j['id']))
liste = list(SQUELETTE)        # les 10 du prototype d'abord, dans le même ordre
devines = 0
for j in fiches:
    n = j['id']
    if n in MODELES: continue
    d = j.get('dessin')
    if not d: d = dessinDevine(j, os.path.join(src, 'creatures', n + '.png'), couleursTypes); devines += 1
    detaille = n in recettes3d.RECETTES
    mod, famille = recettes3d.modele(n) if detaille else depuisDessin(d)
    out = {k: j[k] for k in ('numero', 'id', 'nom', 'types', 'description', 'stats', 'capture', 'xp', 'evolution', 'talent', 'monture', 'nage') if k in j}
    out['attaques'] = [a for a in j['attaques'] if a['id'] in att]
    fiche = os.path.join(RACINE, 'contenu', 'animones', n + '.json')      # « habitat » (source/sauvages.h) : choisi à la main dans la fiche, gardé
    if os.path.exists(fiche) and (h := json.load(open(fiche, encoding='utf-8')).get('habitat')): out['habitat'] = h
    out['echelle'] = d.get('echelle', 1); out['squelette'] = famille; out['modele'] = mod; out['recette' if detaille else 'genere'] = True
    open(os.path.join(RACINE, 'contenu', 'animones', n + '.json'), 'w', encoding='utf-8').write(json.dumps(out, ensure_ascii=False, indent=1))
    liste.append(n)
json.dump(liste, open(os.path.join(RACINE, 'contenu', 'animones', 'liste.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
print(len(liste), 'Animones dont', len(liste) - len(MODELES), 'générés (', devines, 'sans « dessin » : deviné d\'après leur image)')
CHAMPS = ('id', 'nom', 'type', 'puissance', 'precision', 'description', 'effet', 'chance', 'priorite', 'anim')
# toutes les attaques d'Animone (150) : celles des Animones présents et les autres, pour les prochains (lot 2, les 461 modèles)
garder.update({i: a for i, a in att.items() if i not in garder})
json.dump([{k: a[k] for k in CHAMPS if k in a} for a in garder.values()], open(os.path.join(RACINE, 'contenu', 'attaques.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
t = json.load(open(os.path.join(src, 'types.json'), encoding='utf-8'))
json.dump({'types': t['types'], 'table': t['table']}, open(os.path.join(RACINE, 'contenu', 'types.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
print(len(MODELES), 'Animones,', len(garder), 'attaques')
