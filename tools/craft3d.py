#!/usr/bin/env python3
# craft3d.py — le craft et la cuisine (steve, 2026-12-23, idées 6 à 10) : ajoute au contenu
#   - les matériaux et les plats (contenu/objets.json, « seul3d ») ;
#   - les recettes de l'établi et de la cuisinière (contenu/recettes.json, « seul3d ») ; « plan » : cachée tant qu'on n'a pas le plan ;
#   - les modèles à récolter et les outils tenus en main (contenu/decors3d.json : recolte-…, outil-…).
# Ce qui est déjà là n'est jamais touché : on peut le relancer après avoir ajouté une ligne ici. Une recette dont un ingrédient ou le
# résultat n'existe pas encore est laissée de côté (et dite). Les réglages (récolte, outils, commandes) sont dans contenu/craft3d.json.
#   python3 tools/craft3d.py
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from modeles_ecrire import ecrire_json

RACINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')


def ing(i, nom, prix, d):
    return {'id': i, 'nom': nom, 'type': 'ingredient', 'prix': prix, 'description': d}


def plat(i, nom, d, effet, bonus=0, minutes=0):
    o = {'id': i, 'nom': nom, 'type': 'plat', 'prix': 0, 'description': d, 'effet': effet}
    if bonus:
        o['bonus'], o['minutes'] = bonus, minutes
    return o


OBJETS = [
    ing('bois', 'Bois', 20, "Une bûche bien sèche. On en trouve en coupant les arbres à la hache."),
    ing('bois-dur', 'Bois dur', 60, "Le cœur d'un très vieil arbre. Il faut une bonne hache."),
    ing('resine', 'Résine', 40, "Une goutte de résine qui colle et qui sent la forêt."),
    ing('pierre', 'Pierre', 15, "Un caillou solide. Les rochers se cassent à la pioche."),
    ing('argile', 'Argile', 25, "De la terre toute douce, près de l'eau. Elle devient brique."),
    ing('fleur-des-champs', 'Fleur des champs', 20, "Une petite fleur toute simple, à cueillir le long des chemins."),
    ing('tulipe-rose', 'Tulipe rose', 35, "Une jolie tulipe toute ronde."),
    ing('lavande', 'Lavande', 35, "Un brin de lavande qui sent bon et qui apaise."),
    ing('planche', 'Planche', 60, "Du bois bien raboté : la base de tous les meubles."),
    ing('brique', 'Brique', 60, "De l'argile cuite, bien solide."),
    ing('verre', 'Verre', 120, "Du sable fondu, clair comme de l'eau."),
    ing('lingot-cuivre', 'Lingot de cuivre', 120, "Du cuivre bien brillant, pour les outils."),
    ing('lingot-fer', 'Lingot de fer', 150, "Du fer bien solide, pour les outils."),
    ing('lingot-or', "Lingot d'or", 500, "Il brille comme un petit soleil."),
    ing('farine', 'Farine', 30, "Du blé moulu tout fin, pour le pain et les gâteaux."),
    ing('beurre', 'Beurre', 50, "Du bon beurre fait avec du lait."),
    ing('fromage', 'Fromage', 80, "Un petit fromage tout rond."),
    plat('potee-surprise', 'Potée surprise', "Un mélange inattendu... mais l'équipe a tout mangé !", 'soin'),
    plat('pain-dore', 'Pain doré', "Croustillant dehors, moelleux dedans : toute l'équipe est en forme.", 'soin'),
    plat('brioche', 'Brioche au beurre', "Pendant 20 minutes, tes Animones gagnent plus d'expérience.", 'xp', 1.6, 20),
    plat('quiche', 'Quiche du village', "Pendant 20 minutes, tes Animones encaissent mieux.", 'garde', 1.3, 20),
    plat('fondue', 'Fondue des neiges', "Pendant 25 minutes, tes Animones encaissent mieux.", 'garde', 1.4, 25),
    plat('gaufre-fleurie', 'Gaufre fleurie', "Pendant 15 minutes, plus de chance de croiser un Animone brillant.", 'chance', 1.6, 15),
    plat('sirop-lavande', 'Sirop de lavande', "Pendant 15 minutes, tu marches plus vite.", 'vitesse', 1.3, 15),
    plat('salade-fleurie', 'Salade fleurie', "Un bouquet dans l'assiette : toute l'équipe est en forme.", 'soin'),
    plat('biscuit-tulipe', 'Sablés tulipe', "Pendant 20 minutes, tu gagnes plus de pièces.", 'argent', 1.6, 20),
    plat('gateau-lait', 'Gâteau au lait', "Pendant 25 minutes, tes Animones gagnent plus d'expérience.", 'xp', 1.8, 25),
    plat('croque-champi', 'Croque-champignon', "Pendant 20 minutes, tes Animones frappent plus fort.", 'force', 1.3, 20),
    plat('pain-epices', "Pain d'épices", "Pendant 25 minutes, tes Animones frappent plus fort.", 'force', 1.4, 25),
    plat('soupe-oignon', "Soupe à l'oignon", "Une soupe bien chaude : toute l'équipe est en forme.", 'soin'),
    plat('tarte-citron', 'Tarte au citron', "Pendant 20 minutes, tu marches plus vite.", 'vitesse', 1.35, 20),
    plat('tarte-cerises', 'Tarte aux cerises', "Pendant 20 minutes, plus de chance de croiser un Animone brillant.", 'chance', 1.8, 20),
    plat('banquet-ferme', 'Banquet de la ferme', "Pendant 40 minutes, tes Animones gagnent beaucoup plus d'expérience.", 'xp', 2.2, 40),
]


def e(i, ingredients, donne, niveau=1, plan=0):
    r = {'id': i, 'ingredients': ingredients, 'donne': donne if ':' in donne else donne + ':1', 'lieu': 'etabli'}
    if niveau > 1:
        r['niveau'] = niveau
    if plan:
        r['plan'] = True
    return r


def c(i, ingredients, niveau=1, n=1):
    r = {'id': i, 'ingredients': ingredients, 'donne': '%s:%d' % (i, n)}
    if niveau > 1:
        r['niveau'] = niveau
    return r


RECETTES = [
    # les matériaux
    e('etabli-planche', 'bois:2', 'planche:1'), e('etabli-brique', 'argile:2, charbon:1', 'brique:2'),
    e('etabli-verre', 'sable-dore:2, charbon:1', 'verre:1', 2), e('etabli-lingot-cuivre', 'minerai-cuivre:2, charbon:1', 'lingot-cuivre:1'),
    e('etabli-lingot-fer', 'minerai-fer:2, charbon:1', 'lingot-fer:1', 2), e('etabli-lingot-or', 'minerai-or:2, charbon:2', 'lingot-or:1', 5),
    e('etabli-pioche', 'bois:4, pierre:4', 'pioche:1'),
    # les soins
    e('etabli-super-soin', 'lavande:2, resine:1', 'super-soin:1', 2), e('etabli-tisane', 'fleur-des-champs:3', 'tisane-chaude:1'),
    e('etabli-remede', 'lavande:2, tulipe-rose:1, miel-dore:1', 'remede-total:1', 4), e('etabli-baie-tonique', 'grande-baie:2, lavande:1', 'baie-tonique:1', 3),
    e('etabli-soin-max', 'lavande:3, eclat-cristal:1, miel-dore:1', 'soin-max:1', 7),
    # les meubles de tous les jours
    e('etabli-chaise-rustique', 'planche:2', 'meuble-chaise-rustique'), e('etabli-chevet-rustique', 'planche:2, resine:1', 'meuble-chevet-rustique'),
    e('etabli-table', 'planche:4', 'meuble-table', 2), e('etabli-panier', 'bois:2, fleur-des-champs:2', 'meuble-panier'),
    e('etabli-etagere-rustique', 'planche:3, pierre:1', 'meuble-etagere-rustique', 2), e('etabli-pot-fleurs', 'argile:2, fleur-des-champs:1', 'meuble-pot-fleurs'),
    e('etabli-petit-vase', 'verre:1, tulipe-rose:1', 'meuble-petit-vase', 2), e('etabli-tasse', 'argile:2', 'meuble-tasse'),
    e('etabli-theiere', 'argile:3, lingot-cuivre:1', 'meuble-theiere', 3), e('etabli-bougies', 'miel-dore:1, lavande:1', 'meuble-bougies', 2),
    e('etabli-cadre-photo', 'planche:1, verre:1', 'meuble-cadre-photo', 3), e('etabli-armoire-rustique', 'planche:6, lingot-fer:1', 'meuble-armoire-rustique', 4),
    e('etabli-lampe-rustique', 'lingot-cuivre:1, verre:1', 'meuble-lampe-rustique', 3), e('etabli-etabli', 'planche:4, lingot-fer:1', 'meuble-etabli', 3),
    # les plans (donnés par les commandes des habitants)
    e('etabli-cheminee', 'brique:8, pierre:6', 'meuble-cheminee', 3, 1), e('etabli-bibliotheque', 'planche:8, resine:2', 'meuble-bibliotheque', 3, 1),
    e('etabli-baignoire-rustique', 'planche:4, lingot-cuivre:3', 'meuble-baignoire-rustique', 4, 1), e('etabli-miroir-rustique', 'verre:3, bois-dur:1', 'meuble-miroir-rustique', 3, 1),
    e('etabli-horloge-rustique', 'bois-dur:3, lingot-cuivre:2, verre:1', 'meuble-horloge-rustique', 5, 1), e('etabli-canape-rustique', 'bois-dur:3, laine-douce:4', 'meuble-canape-rustique', 5, 1),
    # les ensembles de la maison et le jardin libre (chantier « maison »)
] + [e('etabli-%s-%s' % (p, s), i % m, 'meuble-%s-%s' % (p, s), n, 1)
     for s, m in (('cottage', 'fleur-des-champs'), ('foret', 'resine'), ('mer', 'verre'), ('hiver', 'laine-douce'))
     for p, i, n in (('lit', 'planche:5, bois-dur:1, %s:3', 5), ('table', 'planche:4, %s:1', 3), ('chaise', 'planche:2, %s:1', 2),
                     ('armoire', 'planche:6, bois-dur:1, %s:2', 5), ('lampe', 'planche:1, lingot-cuivre:1, %s:2', 4), ('tapis', 'tissu-coton:2, %s:2', 4))] + [
    e('etabli-cloture', 'bois:3', 'meuble-cloture:4'), e('etabli-cloture-blanche', 'planche:2, coton:1', 'meuble-cloture-blanche:4', 2),
    e('etabli-muret', 'pierre:4', 'meuble-muret:3'), e('etabli-chemin-pierre', 'pierre:2', 'meuble-chemin-pierre:4'), e('etabli-chemin-bois', 'bois:2', 'meuble-chemin-bois:4'),
    e('etabli-chemin-gravier', 'pierre:1, sable-dore:1', 'meuble-chemin-gravier:6'), e('etabli-haie', 'bois:1, fleur-des-champs:2', 'meuble-haie-taillee:3'),
    e('etabli-massif-fleuri', 'fleur-des-champs:3, tulipe-rose:2', 'meuble-massif-fleuri', 2), e('etabli-banc-jardin', 'planche:3, lingot-fer:1', 'meuble-banc-jardin', 3),
    e('etabli-lampion', 'fil-soie:1, bois:1, braise-vive:1', 'meuble-lampion:2', 3), e('etabli-parasol', 'planche:2, tissu-coton:2', 'meuble-parasol', 4),
    e('etabli-mare', 'pierre:8, argile:4', 'meuble-mare', 4, 1), e('etabli-fontaine', 'pierre:10, brique:4, lingot-cuivre:2', 'meuble-fontaine', 5, 1),
    e('etabli-arche-fleurie', 'bois-dur:2, tulipe-rose:3, fleur-des-champs:3', 'meuble-arche-fleurie', 4, 1), e('etabli-balancoire', 'bois-dur:3, fil-soie:2', 'meuble-balancoire', 5, 1),
    # la cuisine
    c('farine', 'ble:2', 1, 2), c('beurre', 'lait:2'), c('fromage', 'lait:3, resine:1', 2),
    c('pain-dore', 'farine:2'), c('salade-fleurie', 'fleur-des-champs:2, tomate:1', 1), c('brioche', 'farine:2, beurre:1, oeuf-moelleux:1', 2),
    c('sirop-lavande', 'lavande:2, miel-dore:1', 2), c('croque-champi', 'farine:1, champignon:2, fromage:1', 3), c('quiche', 'farine:1, oeuf-moelleux:2, lait:1', 3),
    c('gaufre-fleurie', 'farine:2, lait:1, fleur-des-champs:2', 3), c('soupe-oignon', 'oignon:3, fromage:1', 2), c('biscuit-tulipe', 'farine:1, beurre:1, tulipe-rose:2', 4),
    c('gateau-lait', 'farine:2, lait:2, oeuf-moelleux:1', 4), c('fondue', 'fromage:3, pain-dore:1', 5), c('tarte-citron', 'farine:1, beurre:1, citron:2', 4),
    c('tarte-cerises', 'farine:1, beurre:1, cerise:3', 5), c('pain-epices', 'farine:2, miel-dore:2, lavande:1', 5),
    c('banquet-ferme', 'legume-geant:1, fromage:2, pain-dore:2, tarte-pommes:1', 8),
]

# les modèles : rond, trapu, couleurs chaudes
S = lambda p, t, co, **k: dict({'forme': 'sphere', 'pos': list(p), 'taille': list(t) if isinstance(t, tuple) else [t, t, t], 'couleur': co, 'seg': 9, 'lat': 6}, **k)
Y = lambda p, r, h, co, haut=1, **k: dict({'forme': 'cylindre', 'pos': list(p), 'taille': [r, h, r], 'couleur': co, 'haut': haut, 'seg': 9}, **k)
B = lambda p, t, co, **k: dict({'forme': 'boite', 'pos': list(p), 'taille': list(t), 'couleur': co}, **k)
EC, FE = {'texture': 'ecorce', 'rep': 1.5}, {'texture': 'feuilles', 'rep': 1.1}


def arbre(tronc, feuilles, k=1.0):
    f = [Y((0, .38 * k, 0), .2 * k, .76 * k, tronc, .75, **EC), Y((0, .05, 0), .3 * k, .1, tronc, .7, **EC)]
    for p, t, co in (((0, 1.15, 0), .56, 0), ((-.32, .95, .18), .36, 1), ((.34, .98, -.12), .38, 1), ((.08, 1.5, .05), .38, 2), ((.1, .92, .36), .3, 2)):
        f.append(S([x * k for x in p], (t * k, t * .88 * k, t * k), feuilles[co], **FE))
    return f


def fleurs(tige, dessin):
    f = []
    for x, z, h in ((0, 0, .3), (.2, .1, .24), (-.18, .13, .26), (.06, -.2, .22), (-.12, -.14, .28)):
        f.append(Y((x, h / 2, z), .018, h, tige, seg=5)); f.append(S((x * 1.25, .05, z * 1.25), (.08, .035, .05), '#6cbb45', seg=6, lat=3)); f += dessin(x, h, z)
    return f


def roche(c1, c2, k=1.0):
    return [S((0, .3 * k, 0), (.44 * k, .36 * k, .4 * k), c1, seg=8, lat=5), S((.3 * k, .16 * k, .16 * k), (.22 * k, .19 * k, .22 * k), c2, seg=7, lat=4),
            S((-.28 * k, .13 * k, -.14 * k), (.2 * k, .16 * k, .19 * k), c2, seg=7, lat=4), S((-.1 * k, .6 * k, .06), (.2 * k, .07, .16 * k), '#7fae5a', seg=7, lat=3)]


MODELES = [
    ('recolte-arbre', 'Récolte : arbre à couper', arbre('#8a5a34', ('#6cbb45', '#5aa83c', '#8fd05a'))),
    ('recolte-vieil-arbre', 'Récolte : vieil arbre', arbre('#6a4632', ('#4f9a58', '#3f8650', '#6fb56a'), 1.3)),
    ('recolte-souche', 'Récolte : souche (arbre coupé)', [Y((0, .11, 0), .24, .22, '#8a5a34', .85, **EC), Y((0, .225, 0), .19, .015, '#e6c48c'), Y((0, .235, 0), .1, .01, '#cfa66a'),
                                                         S((.2, .27, .02), (.07, .03, .05), '#8fd05a', seg=6, lat=3), S((.15, .3, -.03), (.05, .03, .06), '#6cbb45', seg=6, lat=3)]),
    ('recolte-rocher', 'Récolte : rocher à casser', roche('#b5aea2', '#a39b8d')),
    ('recolte-cristal', 'Récolte : rocher à cristaux', roche('#8b8398', '#79718a') + [
        Y((x, y, z), .07, .3, co, 0, seg=6, rot=[a, 0, b], lum=.4) for x, y, z, a, b, co in ((.02, .72, .04, 0, 0, '#9fe0ff'), (.22, .55, .1, 10, -30, '#c9a0ff'), (-.2, .55, -.02, 0, 30, '#ffd3f0'))]),
    ('recolte-gravats', 'Récolte : gravats (rocher cassé)', [S((x, .05, z), (r, r * .7, r), co, seg=6, lat=4) for x, z, r, co in ((0, 0, .12, '#b5aea2'), (.24, .1, .08, '#a39b8d'), (-.2, .14, .09, '#c2bbaf'), (.05, -.24, .07, '#a39b8d'))]),
    ('recolte-cailloux', 'Récolte : petits cailloux', [S((x, r * .6, z), (r, r * .75, r), co, seg=7, lat=4) for x, z, r, co in ((0, 0, .15, '#c2bbaf'), (.23, .08, .11, '#a9a195'), (-.2, .12, .12, '#b5aea2'), (.02, .24, .08, '#d2ccc0'))]),
    ('recolte-branches', 'Récolte : branches tombées', [Y((0, .06, 0), .05, .62, '#8a5a34', .8, rot=[0, 20, 90], **EC), Y((.04, .13, .08), .04, .5, '#a06c40', .8, rot=[0, -40, 90], **EC),
                                                         S((.28, .16, -.08), (.08, .03, .05), '#8fd05a', seg=6, lat=3)]),
    ('recolte-argile', "Récolte : butte d'argile", [S((0, .08, 0), (.4, .2, .34), '#c98a5e', seg=9, lat=5), S((.18, .16, .1), (.17, .13, .16), '#d99d70', seg=8, lat=4), S((-.16, .14, -.06), (.15, .12, .14), '#b97a50', seg=8, lat=4)]),
    ('recolte-fleurs', 'Récolte : fleurs des champs', fleurs('#5fae52', lambda x, h, z: [S((x + a, h, z + b), (.045, .025, .045), '#ffffff', seg=6, lat=3) for a, b in ((.05, 0), (-.05, 0), (0, .05), (0, -.05))] + [S((x, h + .015, z), .035, '#ffd23f', seg=6, lat=4)])),
    ('recolte-tulipes', 'Récolte : tulipes', fleurs('#4f9a34', lambda x, h, z: [S((x, h + .04, z), (.07, .09, .07), '#ff8fb8', seg=7, lat=5), Y((x, h + .11, z), .045, .06, '#ffb3d1', 1.3, seg=6)])),
    ('recolte-lavande', 'Récolte : lavande', fleurs('#6fa05a', lambda x, h, z: [S((x, h + d, z), (.045 - d * .15, .04, .045 - d * .15), co, seg=6, lat=4) for d, co in ((0, '#a58ae0'), (.06, '#b79cf0'), (.12, '#cdb8ff'))])),
    ('recolte-champignons', 'Récolte : champignons', sum([[Y((x, h / 2, z), .05 * k, h, '#fff1dc', .8, seg=7), S((x, h, z), (.13 * k, .09 * k, .13 * k), '#d96a4a', seg=8, lat=5), S((x + .04, h + .07 * k, z + .03), .025, '#fff6e6', seg=5, lat=3)]
                                                          for x, z, h, k in ((0, 0, .2, 1.1), (.2, .1, .13, .8), (-.17, .12, .15, .9))], [])),
    # le tableau des commandes : deux poteaux ronds, un petit toit, des papiers épinglés et un panier de pommes
    ('tableau-commandes', 'Tableau des commandes',
     [Y((x, .6, 0), .055, 1.2, '#a8713f', .85, seg=8) for x in (-.5, .5)] +
     [B((0, .85, .01), (1.0, .66, .05), '#d9a566'), B((0, .85, .04), (.9, .56, .02), '#f3dcb2'),
      B((0, 1.3, .1), (1.3, .05, .3), '#e0705a', rot=[24, 0, 0]), B((0, 1.3, -.1), (1.3, .05, .3), '#cf5f4c', rot=[-24, 0, 0]), S((0, 1.38, 0), (.07, .07, .07), '#ffd36b', seg=8, lat=5)] +
     [B((x, y, .056), (.2, .22, .01), co, rot=[0, 0, a]) for x, y, co, a in ((-.29, .93, '#fffaf0', 4), (.02, .97, '#ffe3ec', -5), (.3, .9, '#e6f4ff', 3), (-.15, .7, '#fff3c4', -4), (.2, .68, '#fffaf0', 6))] +
     [S((x, y, .07), (.022, .022, .022), co, seg=6, lat=4) for x, y, co in ((-.29, 1.02, '#e0533d'), (.02, 1.06, '#4f8fd9'), (.3, .99, '#e0533d'), (-.15, .79, '#5fae5a'), (.2, .77, '#e0a12f'))] +
     [Y((.36, .1, .24), .17, .2, '#c98f55', 1.25, seg=10)] + [S((.36 + x, .22, .24 + z), (.075, .07, .075), co, seg=8, lat=5) for x, z, co in ((-.06, 0, '#e0533d'), (.07, .03, '#e8654a'), (0, -.07, '#8fc35a'), (.01, .08, '#e0533d'))]),
    ('outil-hache', 'Outil : hache', [Y((0, .26, 0), .028, .62, '#b07a48', .9, seg=7), B((0, .5, .09), (.022, .085, .1), '#cfd8e2'), B((0, .5, .2), (.012, .12, .03), '#eef4fa'), B((0, .5, 0), (.035, .06, .04), '#e8642c')]),
    ('outil-pioche', 'Outil : pioche', [Y((0, .26, 0), .028, .62, '#b07a48', .9, seg=7), Y((0, .52, .16), .045, .3, '#cfd8e2', .1, seg=6, rot=[100, 0, 0]), Y((0, .52, -.16), .045, .3, '#cfd8e2', .1, seg=6, rot=[-100, 0, 0]), B((0, .53, 0), (.04, .05, .05), '#e8642c')]),
]


def ecrire(rel, j):
    with open(os.path.join(RACINE, 'contenu', rel), 'w', encoding='utf-8') as f:
        f.write(json.dumps(j, ensure_ascii=False, indent=1) + ('\n' if FIN[rel] else ''))


FIN = {}


def lire(rel):
    t = open(os.path.join(RACINE, 'contenu', rel), encoding='utf-8').read(); FIN[rel] = t.endswith('\n')
    return json.loads(t)


def principal():
    o = lire('objets.json'); l = o['objets']; ids = {x['id'] for x in l}
    pos = next((i + 1 for i, x in enumerate(l) if x['id'] == 'quartz-brut'), len(l)); n = 0
    for x in OBJETS:
        if x['id'] not in ids:
            l.insert(pos + n, dict(x, seul3d=True)); n += 1; ids.add(x['id'])
    if n:
        ecrire('objets.json', o)
    r = lire('recettes.json'); deja = {x['id'] for x in r['recettes']}; nr, absents = 0, []
    for x in RECETTES:
        if x['id'] in deja:
            continue
        manque = [t.split(':')[0].strip() for t in (x['ingredients'] + ',' + x['donne']).split(',') if t.split(':')[0].strip() not in ids]
        if manque:
            absents.append('%s (%s)' % (x['id'], ', '.join(manque))); continue
        r['recettes'].append(dict(x, seul3d=True)); nr += 1
    if nr:
        ecrire('recettes.json', r)
    d = lire('decors3d.json'); noms = {x['nom'] for x in d['decors']}; nd = 0
    for nom, titre, formes in MODELES:
        if nom not in noms:
            d['decors'].append({'nom': nom, 'titre': titre, 'seulJSON': True, 'formes': json.loads(json.dumps(formes), parse_float=lambda v: round(float(v), 4))}); nd += 1
    if nd:
        ecrire_json(os.path.join(RACINE, 'contenu', 'decors3d.json'), d)
    print('%d objets, %d recettes, %d modèles ajoutés' % (n, nr, nd))
    if absents:
        print('Laissées de côté (objet absent) :\n  ' + '\n  '.join(absents))


if __name__ == '__main__':
    principal()
