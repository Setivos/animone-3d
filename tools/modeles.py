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
}
SQUELETTE = {'trefflin': 'bipede', 'braisou': 'quadrupede', 'bulloutre': 'bipede', 'pioupette': 'oiseau', 'lucioly': 'bipede'}
ECHELLE = {'pioupette': .95, 'lucioly': 1.0, 'braisou': 1.0, 'trefflin': 1.0, 'bulloutre': 1.0}

att = json.load(open(os.path.join(src, 'attaques.json'), encoding='utf-8'))
att = att if isinstance(att, list) else att.get('attaques', att)
att = {a['id']: a for a in att}
garder = {}
os.makedirs(os.path.join(RACINE, 'contenu', 'animones'), exist_ok=True)
for n, mod in MODELES.items():
    j = json.load(open(os.path.join(src, 'creatures', n + '.json'), encoding='utf-8'))
    out = {k: j[k] for k in ('numero', 'id', 'nom', 'types', 'description', 'stats', 'capture', 'xp') if k in j}
    out['attaques'] = [a for a in j['attaques'] if a['id'] in att]
    for a in out['attaques']: garder[a['id']] = att[a['id']]
    out['echelle'] = ECHELLE[n]; out['squelette'] = SQUELETTE[n]; out['modele'] = mod
    open(os.path.join(RACINE, 'contenu', 'animones', n + '.json'), 'w', encoding='utf-8').write(json.dumps(out, ensure_ascii=False, indent=1))
CHAMPS = ('id', 'nom', 'type', 'puissance', 'precision', 'description', 'effet')
json.dump([{k: a[k] for k in CHAMPS if k in a} for a in garder.values()], open(os.path.join(RACINE, 'contenu', 'attaques.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
t = json.load(open(os.path.join(src, 'types.json'), encoding='utf-8'))
json.dump({'types': t['types'], 'table': t['table']}, open(os.path.join(RACINE, 'contenu', 'types.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
print(len(MODELES), 'Animones,', len(garder), 'attaques')
