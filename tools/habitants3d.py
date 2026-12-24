#!/usr/bin/env python3
"""L'apparence de tous les habitants (demande de steve, 2026-12-24 : « de nouveaux skins à tous les PNJ qui sont pareils, vêtements et tête ;
privilégier des peaux claires ; garder le genre d'après le prénom »).

    python3 tools/habitants3d.py          # donne une apparence à ceux qui n'en ont pas encore (contenu/pnj3d.json) ; les autres ne bougent pas
    python3 tools/habitants3d.py refaire  # refait aussi celles que ce script a déjà données (jamais celles choisies à la main dans l'atelier)
    python3 tools/habitants3d.py verifier # sans rien écrire : personne sans apparence, pas deux pareils (code de sortie 1 sinon)

Un personnage important a sa tenue écrite à la main (MAIN). Pour les autres : le genre vient du prénom (FILLES, GARCONS ; un prénom des deux genres
suit son métier), la tenue de son métier (METIERS) ou de son pays (PAYS), et la tête est choisie pour ressembler le moins possible à celles de sa
carte, puis à toutes les autres. Rien au hasard : la même commande donne le même résultat. Un prénom nouveau s'ajoute dans FILLES ou GARCONS."""
import collections, glob, hashlib, json, os, random, sys

CONTENU = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'contenu')
PARTIES = ['peau', 'visage', 'yeux', 'nez', 'joues', 'cheveux', 'barbe', 'haut', 'bas', 'chaussures', 'chapeau', 'accessoire']

# ================================================================ le genre, d'après le prénom
FILLES = set("""Agathe Aiko Airain Albane Alice Amanite Ambre Ampère Anna Anouk Apolline Aurore Berthe Boulonne Bruine Brumette Camée Capucine Chloé Clara Coralie Corvina Courge
Craie Cyane Célia Céleste Elsa Eva Fantine Flora Freya Garance Girolle Gisèle Gomette Guimauve Hanae Hana Hortense Héloïse Ida Indigo Indra Inuka Inès Iris Jade Juliette Lagune Lavis Leïla Lili Lina
Lou Lucie Lumi Léa Léonie Manon Mandarine Margaux Margot Marine Mauve Mei Meringue Mila Mine Moana Morgane Mélodie Nacre Nadia Neige Neva Nina Nocturna Noisette Néfer Nénette Nérée Ondine Opale
Orage Ortie Paillette Perle Perline Pervenche Plume Praline Prune Pélé Pétale Romane Rosalie Rose Rubis Sanguine Saphir Sarah Sayo Shéhérazade Solène Soraya Strass Suzon Sépia Topaze Turquoise
Vaïana Yuki Zara Zoé Maréonne Sanctuaire Margot Maëlle Pomme Brioche Pelote Sauge Cannelle Pomponette Hana Fougère Brume Cloclo Suie""".split())
GARCONS = set("""Adam Adrien Ali Anatole Anselme Armel Arthur Axel Azurin Barnabé Basile Bastien Bjarne Bjorn Bruno Bâtisse Carmin Clouté Cobalt Corentin Célestin Côme Cèpe Daï Eloi Enzo Ferraille
Firmin Frimas Fusain Félix Gabriel Gaspard Gaston Gommard Gouache Gribouille Grincheux Grisou Gustave Hugo Héliodore Hélios Jules Kali Kaï Kemet Kenji Lierre Loïc Louis Lucas Léandre Léon Mahé
Malo Marin Marius Mathis Maël Morille Nanouk Nathan Noah Noé Octave Olaf Omar Onésime Oscar Oswald Pastel Paul Pierrot Pignon Pistache Plumbago Pollen Rachid Raphaël Ren Rivet Robert Robin
Ronchon Roseau Rouage Siena Silas Simon Siméon Sven Tahiti Théo Tibo Tic Ticko Tiki Tilleul Timéo Tom Tomoe Vermillon Vernis Victor Volt Vulcain Vérin Yann Élie Émile Écume Ocre Nino Elio Tino
Momo Sirocco Flocon Lumignon""".split())
LES_DEUX = {'Camille': 'F', 'Sacha': 'G', 'Lou': 'F', 'Alix': 'F'}      # ceux-là suivent leur métier (« Dresseur Camille », « Chasseuse d'orages Camille »)
FEMININS = set("""Allumeuse Apprentie Championne Chanteuse Chasseuse Chevalière Contrebandière Cuisinière Dresseuse Doyenne Fermière Forgeronne Infirmière Ingénieure Jardinière Marchande Mécanicienne
Pêcheuse Rêveuse Soudeuse Veilleuse""".split())
MASCULINS = set("""Apprenti Campeur Champion Chevalier Coureur Cuisinier Dresseur Docker Explorateur Fermier Ferrailleur Fossoyeur Gardien Jardinier Marchand Mineur Musicien Pompier Pêcheur Ramoneur
Randonneur Veilleur Écolier Cheminot""".split())


def genre(nom, cle=''):
    mots = nom.replace("d'orages", '').split()
    if nom in ('Habitant', "Guide de l'arène", 'Champion des cartes'): return 'FG'[int(hashlib.sha1(cle.encode()).hexdigest(), 16) % 2] if nom != 'Champion des cartes' else 'G'
    if 'Bois' in mots: mots = mots[:1]
    p = mots[-1]
    if p in LES_DEUX: return 'F' if mots[0] in FEMININS else 'G' if mots[0] in MASCULINS and len(mots) > 1 else LES_DEUX[p]
    if p in FILLES: return 'F'
    if p in GARCONS: return 'G'
    raise SystemExit('« %s » (%s) : prénom inconnu, à ajouter dans FILLES ou GARCONS' % (nom, cle))


# ================================================================ les têtes
PEAUX = ['ffe6d6', 'ffdcc4', 'ffdcc4', 'fcd2b4', 'f6c9a4']                    # claires (steve)
SOLEIL = ['ffdcc4', 'fcd2b4', 'f6c9a4', 'eebc94']                             # dans le désert et les îles : un peu hâlées
CHEV = {'F': 'chignon longs couettes carre queue queue-haute macarons carre-frange boucles milongs vagues tresses natte ondules meche'.split(),
        'G': 'courts petard boucles raie undercut banane crete brosse rase milongs bataille twists vagues samourai meche coupe-bol'.split()}
VIEUX = {'F': 'chignon boucles carre natte vagues queue'.split(), 'G': 'degarni raie courts rase milongs brosse'.split()}
TEINTES = '6b3b1f 4a2e20 8a5a30 c9713a d9a441 f0d080 2b2024 b5502a a86a3a 5a4038 e8b45a 3a3040 d88a5a 94604a'.split()
FANTAISIE = 'e88ab0 8a7ad0 5aa8c8 6ab890 d8604a b088e0'.split()             # un sur huit
GRIS = 'e8e4dc d8d8e0 c4c0c4 f2efe8 b8b4bc'.split()
ROSES = {'f28aa8', 'e88ab0', 'b06ac0', 'b088e0', 'f4b8c8', 'e8b0d8', 'ffc4d6', 'd8c0f0', 'f29ab8', 'e8a0b0'}                       # pas pour les garçons
YEUX = {'F': 'grands-cils grands-cils petillants grands fins'.split(), 'G': 'ronds petits malins petillants sourcils endormis'.split()}
IRIS = '6b4426 3f7a5a 3b5fb0 4a3a2a 7a5a9a 2a6a7a 8a5a2a 4a6a8a'.split()
VISAGE = {'F': 'doux ovale rond sourire menton'.split(), 'G': 'decide visage-carre sourire large rond ovale'.split()}
JOUES = ['roses', 'roses', 'rousseur', 'grandes', '-']
BARBES = 'collier barbe-courte bouc moustache guidon favoris'.split()

# ================================================================ les tenues : (haut, couleurs, bas, chaussures, chapeaux, accessoires) ; « a|b » : au choix, « - » : rien
C_VIVES = 'e0604a f2a83c 5a9ad8 5fae6a b06ac0 f28aa8 3aa0a0 e8c84a 7a6ad0 d87a4a 8fc8f0 a8c85a'.split()
C_DOUCES = 'f4b8c8 b8d8f0 c8e4b8 f4dca0 d8c0f0 f4c4a0 a8dcd0 f0e4d0 e8a8a0 b0b8e8'.split()
C_SOMBRES = '4a5a7a 6a4a5a 4a6a5a 7a5a3a 5a4a7a 6a6a72 8a4a3a 3a5a6a'.split()
B_NEUTRES = '4a5a7a 6a5a4a 5a6a4a 7a6a54 4a4a5a 8a7050 3a4a6a 9a8468'.split()
S = str.split
TENUES_F = [('robe', C_DOUCES + C_VIVES), ('robe-patineuse', C_VIVES), ('robe-volants', C_DOUCES), ('robe-longue', C_VIVES), ('pelerine', C_VIVES), ('pull-torsade', C_DOUCES), ('veste', C_VIVES), ('mariniere', C_VIVES),
            ('salopette', C_DOUCES), ('sweat-chat', C_DOUCES), ('teddy', C_VIVES), ('gilet-capuche', C_VIVES), ('chemise-carreaux', C_VIVES), ('sweat', C_DOUCES), ('tshirt', C_VIVES)]
TENUES_G = [('pull-torsade', C_VIVES), ('veste', C_SOMBRES + C_VIVES), ('mariniere', C_VIVES), ('salopette', C_VIVES), ('teddy', C_VIVES), ('gilet-capuche', C_VIVES), ('chemise-carreaux', C_VIVES), ('gilet-costume', C_SOMBRES),
            ('sweat', C_VIVES), ('blouson-aventure', C_VIVES), ('tshirt', C_VIVES)]
ROBES = {'robe', 'robe-patineuse', 'robe-volants', 'robe-longue', 'robe-petales', 'blouse-soin'}


def m(haut, c, bas='', pieds='', tete='-', acc='-', cb=None): return dict(haut=S(haut), c=S(c), bas=S(bas), pieds=S(pieds), tete=S(tete), acc=S(acc), cb=cb and S(cb))
# un métier : une tenue pour tous, ou {'F': …, 'G': …} ; ce qui est vide vient de la tenue de tous les jours
METIERS = {
    'Alchimiste': m('blouse-savant pelerine cape-nuit', '7a5ab0 4a8a6a', acc='lunettes sacoche', tete='- bandeau'),
    'Allumeuse': m('pelerine veste gilet-costume', '4a4a7a e8a84a 8a5a3a 5a3a5a', tete='haut-de-forme beret casquette -', acc='echarpe lanterne-papier sacoche -'),
    'Animatrice': m('robe-patineuse teddy', 'b06ae0 f28aa8', tete='noeud', acc='casque-cou'),
    'Apprenti': m('teddy sweat gilet-capuche champion veste pull-torsade', '', 'jean pantalon-cargo short bermuda-cargo', 'montantes course baskets skate', '- - bandeau casquette casquette-envers', '- foulard-cou echarpe medaillon'),
    'Architecte': m('gilet-costume', '4a7a8a', tete='casque', acc='sacoche'),
    'Archiviste': m('gilet-costume pull-torsade veste blouse-savant', '6a4a3a 4a6a5a 5a4a7a 8a4a4a', acc='lunettes lunettes papillon', tete='- - beret'),
    'Archéologue': m('blouson-aventure', 'c8a05a', 'short-jean', 'randonnee', 'explorateur', 'jumelles'),
    'Assistant': m('blouse-savant', '5a8ab8 c86a8a', acc='lunettes -'),
    'Botaniste': m('blouse-savant salopette tablier-boutique chemise-carreaux', '5fae6a 8fc86a a8c85a 4a9a7a', pieds='bottes-pluie randonnee bottes', tete='paille - serre-tete foulard', acc='sac-fleur - lunettes panier-fleuri'),
    'Brumologue': m('blouse-savant cire-pluie pelerine', '6a8ab0 8a9ac0', acc='lunettes jumelles', pieds='bottes-pluie bottes'),
    'Campeur': m('blouson-aventure chemise-carreaux gilet-capuche pull-torsade', 'd87a4a 5fae6a c8a05a 5a8ab0', 'bermuda-cargo pantalon-cargo short-jean', 'randonnee', 'explorateur casquette bandeau - bonnet', 'sac-a-dos sac-aventure jumelles'),
    'Chanteuse': m('robe-patineuse robe-volants robe-longue', 'f28aa8 b06ac0 e8c84a 5a9ad8', tete='noeud fleur-cheveux serre-tete-coeurs', acc='collier-perles casque-cou medaillon'),
    'Chasseuse': m('cire-pluie blouson-aventure combinaison pelerine gilet-capuche', 'f2c14e 5a6ab0 4a8a9a 7a5ab0', 'pantalon-cargo jean', 'bottes-pluie bottes randonnee', 'lunettes-aviateur - casquette', 'jumelles sac-aventure foulard-cou'),
    'Cheminot': m('combinaison gilet-costume salopette', '4a6a9a 7a4a3a 5a5a6a', 'pantalon', 'bottes', 'casquette kepi', 'foulard-cou - montre-chaine'),
    'Chevalier': m('armure', '5a7ad0 b04a5a', 'pantalon', 'bottes-champion', '-', 'medaillon -'),
    'Chroniqueur': m('gilet-costume pelerine', '4a5a7a 8a5a7a', tete='beret', acc='sacoche lunettes'),
    'Contrebandière': m('blouson-aventure veste gilet-costume pelerine cape', '6a3a4a 3a4a5a 7a5a3a 4a5a3a 5a3a6a', 'pantalon-cargo pantalon', 'bottes', 'foulard - haut-de-forme casquette', 'foulard-cou sacoche ceinture-bulles'),
    'Corsaire': m('mariniere gilet-costume veste blouson-aventure', 'c8403a 3a4a7a 5a3a4a 2a6a7a', 'pantalon-large pantalon', 'bottes', 'foulard foulard bandeau', 'foulard-cou medaillon sacoche'),
    'Coureur': m('champion teddy sweat', 'f28a4a 5ab0d8 e8c84a', 'short', 'course', 'bandeau - bonnet', 'echarpe medaillon -'),
    'Couturière': m('robe-longue', 'e8785a', pieds='sandales', tete='fleur-cheveux', acc='sacoche'),
    'Crieur': m('gilet-costume', 'c8503a', tete='casquette', acc='sacoche'),
    'Cuisinier': m('tablier-chef tablier-chef tablier-boutique', 'fff4e8 f4c4a0 c8e4b8 f4b8c8 b8d8f0 f4dca0', tete='toque-chef foulard toque-chef -', acc='foulard-cou - papillon'),
    'Docker': m('mariniere', '4a6a8a', 'pantalon', 'bottes', 'bonnet', 'sacoche'),
    'Dresseur': m('teddy blouson-aventure gilet-capuche veste sweat tshirt champion', '', 'jean short pantalon-cargo short-jean', 'baskets montantes course skate', 'casquette casquette-envers - bandeau lunettes-aviateur', 'ceinture-bulles sac-a-dos - foulard-cou'),
    'Écolier': m('gilet-costume pull-torsade veste chemise-carreaux', '3a5a8a 8a3a4a 4a7a5a e0a83c', acc='sac-a-dos', tete='- beret casquette noeud'),
    'Explorateur': m('blouson-aventure chemise-carreaux veste', 'c8a05a 7a8a5a d87a4a 4a8a9a', 'pantalon-cargo bermuda-cargo', 'randonnee', 'explorateur casque lunettes-aviateur', 'jumelles sac-aventure sac-a-dos'),
    'Facteur': m('veste', '4a86c8', tete='kepi', acc='sacoche'),
    'Fermier': m('salopette chemise-carreaux', 'e0604a f2c14e 7ab86a 8fb8d8 e8a05a', 'jean pantalon', 'bottes bottes-pluie', 'paille paille foulard casquette', 'foulard-cou - panier-fleuri', cb='5a7ab0 6a5a3a'),
    'Ferrailleur': m('tablier-cuir', 'b87a4a', 'pantalon-cargo', 'bottes', 'lunettes-aviateur', '-'),
    'Forgeronne': m('tablier-cuir', 'd8643a 6a6a7a c8903a 8a3a3a 4a6a7a', 'pantalon jean pantalon-cargo', 'bottes', 'foulard - lunettes-aviateur bandeau', '- foulard-cou'),
    'Fossoyeur': m('pelerine veste gilet-costume chemise-carreaux cape-nuit', '4a4a5a 5a4a6a 4a5a4a 6a5a4a 3a4a5a', 'pantalon', 'bottes', 'haut-de-forme - casquette explorateur', 'lanterne-papier echarpe -'),
    'Garde': m('armure champion veste', '4a5a8a 7a4a4a 4a7a6a', 'pantalon', 'bottes', 'kepi - casquette', 'medaillon -'),
    'Gardien': m('veste pelerine gilet-costume', '3a5a7a 4a7a6a 7a5a3a', tete='kepi casquette -', acc='jumelles sacoche'),
    'Glacier': m('tablier-boutique', '8fd8e8', tete='toque-chef', acc='papillon'),
    "Guide de l'arène": m('champion teddy gilet-capuche veste gilet-costume pull-torsade blouson-aventure sweat', '', acc='medaillon foulard-cou montre-chaine lunettes', tete='- casquette bandeau - beret'),
    'Gymnaste': m('champion teddy tshirt sweat', 'f28aa8 5ab0d8 a8c85a f2a83c', 'short collants', 'course baskets', 'bandeau - serre-tete', 'medaillon -'),
    'Horloger': m('gilet-costume', '7a5a3a', tete='haut-de-forme', acc='lunettes'),
    'Infirmière': m('blouse-soin blouse-soin blouse-soin blouse-savant tablier-boutique', 'ffc4d6 b8dcf4 c4ecd4 e0c8f8 ffd8b8 fff0b8', 'jupe collants', 'babies', 'coiffe-soin coiffe-soin noeud serre-tete - fleur-cheveux', '- - lunettes collier-perles'),
    'Ingénieur': m('combinaison blouse-savant gilet-costume tablier-cuir', 'e8a03a 4a8ab0 6a7a8a c86a5a 4a9a8a', 'pantalon-cargo pantalon', 'bottes montantes', 'lunettes-aviateur casque - bandeau', 'lunettes - sacoche'),
    'Jardinier': m('salopette tablier-boutique chemise-carreaux', '7ab86a f28aa8 a8c85a e8a05a', 'pantalon jean', 'bottes-pluie bottes', 'paille chapeau-soleil foulard serre-tete', 'panier-fleuri sac-fleur -'),
    'Juge': m('robe-longue pelerine gilet-costume', 'e8b0d8 e8c84a b06ae0', tete='couronne-fleurs haut-de-forme noeud', acc='collier-perles lunettes papillon'),
    'Marchand': m('tablier-boutique tablier-boutique gilet-costume tablier-cuir chemise-carreaux', '4f9d6a c8604a 5a7ab8 d89a3c 8a5ab0 3a9a9a b85a7a', tete='- beret foulard casquette paille - haut-de-forme', acc='- foulard-cou papillon lunettes sacoche'),
    'Mineur': m('tablier-cuir combinaison salopette chemise-carreaux', 'e8a03a 5a7ab0 c8503a 6a8a6a 8a6a9a', 'pantalon pantalon-cargo jean', 'bottes randonnee', 'casque casque foulard lunettes-aviateur', '- foulard-cou'),
    'Musicien': m('gilet-costume teddy robe-patineuse', '8a3a5a e8b03a 5a5ab0', tete='beret haut-de-forme', acc='casque-cou papillon'),
    'Mécanicienne': m('combinaison salopette tablier-cuir', '4a7ab0 d87a3a 5a8a6a 8a5a9a c84a4a e0b03a', 'pantalon jean', 'bottes montantes', 'lunettes-aviateur foulard - casquette-envers bandeau', '- foulard-cou'),
    'Peintre': m('tablier-chef tablier-boutique mariniere chemise-carreaux', 'f0e8d8 8fb8e8 e8a0b0 a8c85a', tete='beret beret beret -', acc='foulard-cou sacoche -'),
    'Pompier': m('combinaison', 'd8403a', 'pantalon', 'bottes', 'casque', '-'),
    'Professeur': m('blouse-savant', '4a8a6a 8a5a3a', acc='lunettes papillon'),
    'Pêcheur': m('cire-pluie mariniere gilet-capuche pull-torsade', 'f2c14e 4a8ac0 5aa89a e07a4a', 'pantalon-cargo pantalon', 'bottes-pluie', 'paille bonnet casquette explorateur', 'sacoche - foulard-cou'),
    'Ramoneur': m('veste gilet-costume salopette', '4a4a52 5a4a42 3a4a5a', 'pantalon', 'bottes', 'haut-de-forme casquette foulard', 'echarpe foulard-cou'),
    'Randonneur': m('blouson-aventure gilet-capuche chemise-carreaux', '5fae6a e0604a 5a9ad8', 'bermuda-cargo pantalon-cargo short-jean', 'randonnee', 'casquette explorateur bandeau', 'sac-a-dos sac-aventure'),
    'Ronchon': m('veste cape gilet-costume', '8a8a92 7a7a86 9a948c', 'pantalon', 'bottes', 'haut-de-forme', 'echarpe papillon'),
    'Rouage': m('combinaison tablier-cuir gilet-costume veste', '7a4a3a 5a5a66 8a5a2a 6a3a3a', 'pantalon pantalon-cargo', 'bottes', 'lunettes-aviateur casque haut-de-forme bandeau', 'foulard-cou montre-chaine'),
    'Rêveur': m('pelerine sweat robe-longue cape-nuit sweat-chat', 'a8a0e8 8fb8e8 e8b0d8 7a7ac8', tete='- couronne-etoiles beret fleur-cheveux', acc='echarpe - casque-cou'),
    'Sage': m('kimono', '5a7a6a', 'pantalon-large', 'sandales', '- paille', 'medaillon'),
    'Soudeuse': m('tablier-cuir combinaison', 'e0803a 4a6a8a', 'pantalon', 'bottes', 'lunettes-aviateur foulard', 'foulard-cou -'),
    'Veilleur': m('pelerine cape-nuit veste pull-torsade gilet-capuche', '3a4a7a 5a4a7a 2a5a6a 6a5a3a 4a4a5a 7a3a4a', 'pantalon', 'bottes chaussures', 'bonnet kepi - casquette haut-de-forme', 'lanterne-papier echarpe -'),
}
AUSSI = {'Apprentie': 'Apprenti', 'Assistante': 'Assistant', 'Chevalière': 'Chevalier', 'Chroniqueuse': 'Chroniqueur', 'Conteuse': 'Chroniqueur', 'Cueilleuse': 'Jardinier', 'Cuisinière': 'Cuisinier', 'Dresseuse': 'Dresseur', 'Fermière': 'Fermier',
         'Gardienne': 'Gardien', 'Ingénieure': 'Ingénieur', 'Jardinière': 'Jardinier', 'Marchande': 'Marchand', 'Pêcheuse': 'Pêcheur', 'Ronchonne': 'Ronchon', 'Rêveuse': 'Rêveur', 'Ornithologue': 'Explorateur', 'Électricienne': 'Ingénieur',
         'Meunière': 'Cuisinier', 'Mousse': 'Corsaire'}
AGES = {'Petit': 82, 'Petite': 82, 'Écolier': 86, 'Mousse': 86, 'Apprenti': 93, 'Apprentie': 93}
ANCIENS = {'Papi', 'Vieux', 'Sage', 'Grand-mère'}

# ================================================================ les pays : ce que portent ceux qui n'ont pas de métier (en plus de la tenue de tous les jours), et ce qu'on n'y met pas
FROID, CHAUD, JAPON, ILES = [set(S(x)) for x in (
    'village-des-neiges col-des-neiges lac-gele banquise port-banquise grotte-givre chalet-lina chalet-olaf moulin-neiges nid-neiges nid-port-banquise boutique-port-banquise maison-port-banquise arene-village-des-neiges arene-port-banquise grotte-de-glace',
    'dunebourg desert-dore ruines-anciennes oasis-palmeraie temple-ruines crypte-sables nid-dunebourg boutique-dunebourg maison-dunebourg arene-dunebourg',
    'village-sakura jardin-zen foret-de-bambous pagode-sakura maison-the nid-sakura arene-village-sakura',
    'port-maree bourg-corail solaria cratere-ville sentier-des-palmiers jungle-des-iles recif-corail plage-des-marees volcan-braise ile-volcan lagon-turquoise plage-coquillages grand-lac port-bleu nid-port-maree nid-bourg-corail nid-solaria nid-cratere-ville boutique-port-maree '
    'boutique-bourg-corail boutique-solaria boutique-cratere-ville maison-port-maree maison-bourg-corail maison-solaria arene-bourg-corail arene-solaria arene-cratere-ville salle-solaria salle-bourg-corail')]
HIVER = S('bonnet bonnet echarpe pull-torsade bottes-fourrees')
CHAPEAUX_HIVER, CHAPEAUX_SOLEIL = ['bonnet', 'bonnet', '-', 'beret'], ['paille', 'chapeau-soleil', 'fleur-cheveux', '-', '-']
PIECES_FILLES = {'noeud', 'serre-tete', 'serre-tete-coeurs', 'fleur-cheveux', 'chapeau-soleil', 'couronne-fleurs', 'coiffe-soin', 'collier-perles', 'panier-fleuri', 'sac-fleur', 'sweat-chat', 'robe', 'jupe', 'jupe-plissee', 'collants', 'babies'} | ROBES

# ================================================================ les personnages importants, un par un (la même tenue partout où on les croise ; « <nom>@<carte> » : un seul)
MAIN = {
    'Mamie Rose': 'peau::ffdcc4,visage:doux,yeux:fins:5a4a3a,joues:grandes,cheveux:chignon:ece6dc,haut:robe-longue:b85a6a,bas:-,chaussures:babies:6a3a4a,accessoire:lunettes:c8a05a,taille:94',
    'Lili': 'peau::ffe6d6,visage:sourire,yeux:petillants:3f7a5a,joues:roses,cheveux:couettes:f1c75a,haut:salopette:f29ab8,bas:short-jean:5a7ab0,chaussures:baskets:ffffff,chapeau:fleur-cheveux:ff9fb8,taille:88',
    'Archiviste Eloi': 'peau::ffdcc4,visage:ovale,yeux:petits:4a3a2a,cheveux:raie:c4c0c4,barbe:bouc:c4c0c4,haut:gilet-costume:4a5a7a,bas:pantalon:4a4a5a,chaussures:chaussures:3a2c24,accessoire:lunettes:2b2236',
    'Facteur Émile': 'peau::fcd2b4,visage:large,yeux:sourcils:4a3a2a,joues:roses,cheveux:courts:8a5a30,barbe:guidon:8a5a30,haut:veste:4a86c8,bas:pantalon:3a4a6a,chaussures:chaussures:3a2c24,chapeau:kepi:3a5a9a,accessoire:sacoche:8a5a34',
    'Tom@maison-rose': 'peau::ffdcc4,visage:sourire,yeux:petillants:6b4426,joues:rousseur,cheveux:bataille:a8562a,haut:mariniere:c8604a,bas:short:5a7ab0,chaussures:baskets:ffffff,accessoire:foulard-cou:5fae6a,taille:84',      # le petit-fils de Mamie Rose
    'Crieur Jules': 'peau::ffdcc4,visage:sourire,yeux:petillants:3b5fb0,joues:rousseur,cheveux:bataille:d8703a,haut:gilet-costume:c8503a,bas:pantalon:4a4a5a,chaussures:chaussures:3a2c24,chapeau:casquette:7a5a3a,accessoire:sacoche:c8a05a,taille:90',
    'Professeur Tilleul': 'peau::ffdcc4,visage:doux,yeux:fins:4a6a4a,cheveux:degarni:e8e4dc,barbe:barbe-courte:e8e4dc,haut:blouse-savant:6fae5a,bas:pantalon:6a5a4a,chaussures:chaussures:5a3a24,accessoire:lunettes:c8a05a',
    'Professeur Lierre': 'peau::ffe6d6,visage:ovale,yeux:petits:3f7a5a,cheveux:milongs:5a6a4a,haut:blouse-savant:3a8a5a,bas:pantalon-cargo:7a6a4a,chaussures:bottes-pluie:5a8a4a,accessoire:sac-fleur:8fd0a8',
    'Marchand Pistache': 'peau::ffdcc4,visage:sourire,yeux:petillants:4a7a4a,joues:roses,cheveux:banane:7a4a22,barbe:moustache:7a4a22,haut:tablier-boutique:8fc86a,bas:pantalon:6a5a4a,chaussures:chaussures:5a3a24,accessoire:papillon:5a9a4a',
    'Capucine': 'peau::ffe6d6,visage:doux,yeux:grands-cils:3f7a5a,joues:rousseur,cheveux:tresses:d8703a,haut:tablier-boutique:f2a03c,bas:jupe:7a9a5a,chaussures:babies:7a4a2a,chapeau:foulard:f2c14e',
    'Fantine': 'peau::ffdcc4,visage:ovale,yeux:grands-cils:7a5a9a,cheveux:ondules:c98ad8,haut:pelerine:8fc8a8,bas:jupe-plissee:6a5a8a,chaussures:babies:5a4a6a,chapeau:beret:c98ad8',
    'Architecte Bâtisse': 'peau::fcd2b4,visage:visage-carre,yeux:sourcils:3b5fb0,cheveux:brosse:5a4038,barbe:collier:5a4038,haut:combinaison:e8a03a,bas:pantalon:6a5a4a,chaussures:randonnee:7a4a22,chapeau:casque:f2c14e,accessoire:sacoche:7a5a3a,taille:106',
    'Papi Gaston': 'peau::ffdcc4,visage:large,yeux:fins:4a3a2a,joues:grandes,cheveux:rase:e8e4dc,barbe:barbe-longue:f2efe8,haut:salopette:c8604a,bas:pantalon:5a7ab0,chaussures:bottes:6a4a2a,chapeau:paille:c8604a',
    'Fermière Margot': 'peau::fcd2b4,visage:sourire,yeux:ronds:6b4426,joues:rousseur,cheveux:natte:b5502a,haut:chemise-carreaux:d8604a,bas:jean:5a7ab0,chaussures:bottes:7a4a2a,chapeau:paille:e8a03a',
    'Hortense': 'peau::ffe6d6,visage:doux,yeux:grands:4a6a8a,cheveux:vagues:d8d8e0,haut:pelerine:b06a9a,bas:jupe:6a4a6a,chaussures:babies:4a3a4a,chapeau:chapeau-soleil:f4b8c8,accessoire:panier-fleuri:',
    'Capitaine Ondine': 'peau::ffdcc4,visage:decide,yeux:grands-cils:2a6a9a,cheveux:queue-haute:2a4a7a,haut:champion:3a7ac0,bas:pantalon-large:f0e8d8,chaussures:bottes:3a3a4a,chapeau:kepi:2a4a8a,accessoire:jumelles:e5544b',
    'Capitaine Yann': 'peau::fcd2b4,visage:visage-carre,yeux:malins:4a6a8a,cheveux:courts:d8d8e0,barbe:barbe-courte:d8d8e0,haut:veste:2a4a6a,bas:pantalon:3a3a4a,chaussures:bottes:2a2a34,chapeau:kepi:2f4f7a,accessoire:foulard-cou:e5544b,taille:104',
    'Capitaine Marine': 'peau::ffe6d6,visage:sourire,yeux:grands-cils:2a7a9a,cheveux:ondules:3a8ac0,haut:mariniere:2a5aa0,bas:short:f4f0e8,chaussures:bottes:2a4a7a,chapeau:foulard:e5544b,accessoire:medaillon:8fd8ff',
    'Reine Céleste': 'peau::ffe6d6,visage:doux,yeux:grands-cils:5a7ac8,cheveux:longs:f0e4b0,haut:robe-longue:a8c8f8,bas:-,chaussures:babies:e8d8f8,chapeau:couronne-etoiles:ffd45e,accessoire:collier-perles:ffffff',
    'Baron Ronchon': 'peau::fcd2b4,visage:visage-carre,yeux:sourcils:4a4a5a,joues:-,cheveux:degarni:5a5a66,barbe:guidon:5a5a66,haut:cape:6a6a7a,bas:pantalon:3a3a46,chaussures:bottes:2a2a34,chapeau:haut-de-forme:4a4a56,taille:108',
    'Champion Volt': 'peau::ffdcc4,visage:decide,yeux:malins:c89a1a,cheveux:petard:f2d03a,haut:champion:f2b01a,bas:jean:3a3f6a,chaussures:montantes:f2d03a,accessoire:casque-cou:4a5ad0',
    'Champion Vulcain': 'peau::f6c9a4,visage:visage-carre,yeux:sourcils:a83a1a,cheveux:crete:d8482a,barbe:barbe-courte:8a2a1a,haut:tablier-cuir:c83a2a,bas:pantalon:4a3a3a,chaussures:bottes-champion:e8803a,taille:108',
    'Champion Barnabé': 'peau::fcd2b4,visage:large,yeux:petits:6a4a2a,joues:grandes,cheveux:rase:7a5a3a,barbe:barbe-longue:8a5a30,haut:champion:a87a4a,bas:pantalon-cargo:6a5a4a,chaussures:randonnee:5a4030,chapeau:casque:e8b03a,taille:110',
    'Champion Silas': 'peau::ffe6d6,visage:menton,yeux:endormis:3a7a7a,cheveux:meche:3a6a6a,haut:cire-pluie:4a8a8a,bas:pantalon:3a4a4a,chaussures:bottes-pluie:2a5a5a,accessoire:echarpe:a8d8c8',
    'Champion Soraya': 'peau::f6c9a4,visage:ovale,yeux:grands-cils:b05a1a,cheveux:longs:2b2024,haut:robe-longue:e8782a,bas:-,chaussures:sandales:c8903a,chapeau:couronne:f2c14e,accessoire:collier-perles:f2c14e',
    'Champion Adrien': 'peau::ffdcc4,visage:decide,yeux:petillants:3b5fb0,cheveux:vagues:d9a441,haut:cape:3a5ab8,bas:pantalon:f0ece4,chaussures:bottes-champion:f2c14e,accessoire:medaillon:e5544b',
    'Championne Alix': 'peau::ffe6d6,visage:doux,yeux:malins:7a3aa0,cheveux:carre-frange:8a4ac0,haut:armure:9a5ad0,bas:collants:4a3a6a,chaussures:bottes-champion:c8b0f0',
    'Championne Aurore': 'peau::ffe6d6,visage:doux,yeux:grands-cils:4a9ac8,cheveux:natte:e8f0fc,haut:pelerine:7ac0e8,bas:jupe-plissee:e8f4ff,chaussures:bottes-fourrees:ffffff,chapeau:bonnet:a8dcf8',
    'Championne Corvina': 'peau::ffe6d6,visage:menton,yeux:malins:5a3a7a,cheveux:carre:23202e,haut:cape-nuit:3a3050,bas:pantalon:2a2436,chaussures:bottines-nuit:2a2436,accessoire:collier-perles:9a7ad0',
    'Championne Freya': 'peau::ffe6d6,visage:decide,yeux:petillants:4a8ab8,joues:rousseur,cheveux:tresses:f0d080,haut:armure:5a9ac8,bas:pantalon:6a5a4a,chaussures:bottes-fourrees:c8a07a,taille:104',
    'Championne Morgane': 'peau::ffe6d6,visage:doux,yeux:endormis:9a5ac0,cheveux:macarons:f4b0d0,haut:robe-volants:c8a0f0,bas:collants:fff0f8,chaussures:babies:9a6ac8,chapeau:serre-tete-coeurs:ff8fb8',
    'Championne Nérée': 'peau::fcd2b4,visage:ovale,yeux:grands-cils:1a8a9a,cheveux:queue:2aa0a8,haut:robe-patineuse:3ac0c8,bas:-,chaussures:sandales:f0d8a0,chapeau:couronne-fleurs:ff9f8a,accessoire:collier-perles:ffd8e0',
    'Championne Ortie': 'peau::ffdcc4,visage:decide,yeux:malins:4a8a2a,cheveux:queue-haute:4a7a3a,haut:blouson-aventure:5a8a3a,bas:pantalon-cargo:5a4a3a,chaussures:bottes:4a3424,accessoire:echarpe:b06ac0',
    'Champignonne Amanite': 'peau::ffe6d6,visage:sourire,yeux:grands:8a3a2a,joues:grandes,cheveux:carre-frange:f4e4d0,haut:robe:d8403a,bas:collants:fff4e8,chaussures:babies:a83028,chapeau:foulard:d8403a',
    'Forgeronne Ida': 'peau::fcd2b4,visage:decide,yeux:malins:b05a1a,joues:rousseur,cheveux:queue-haute:c8402a,haut:tablier-cuir:e8a03a,bas:pantalon:4a4a5a,chaussures:bottes-champion:d8643a,chapeau:lunettes-aviateur:c8903a',
    'Ingénieur Gustave': 'peau::ffdcc4,visage:ovale,yeux:petits:4a5a6a,cheveux:brosse:8a8a96,barbe:guidon:8a8a96,haut:combinaison:7a8a9a,bas:pantalon:7a8a9a,chaussures:bottes-champion:c8a05a,chapeau:lunettes-aviateur:c8a05a',
    'Maître Héliodore': 'peau::f6c9a4,visage:doux,yeux:fins:b0801a,cheveux:milongs:f4e8b8,barbe:barbe-longue:f4e8b8,haut:kimono:f2b83c,bas:pantalon-large:f8f0d8,chaussures:sandales:c8903a,chapeau:couronne:f2c14e',
    'Maîtresse Hanae': 'peau::ffe6d6,visage:doux,yeux:grands-cils:a03a6a,cheveux:chignon:2b2024,haut:kimono:f28ab0,bas:pantalon-large:a83a6a,chaussures:sandales:6a3a3a,chapeau:fleur-cheveux:ffb8d0',
    'Maître Ren': 'peau::ffdcc4,visage:visage-carre,yeux:fins:3a3a3a,cheveux:samourai:c4c0c4,barbe:bouc:c4c0c4,haut:kimono:4a6a5a,bas:pantalon-large:3a3a3a,chaussures:sandales:5a3a24',
    'Maître des arènes Léandre': 'peau::ffdcc4,visage:decide,yeux:petillants:5a3a7a,cheveux:banane:e8e4dc,haut:armure:7a3a8a,bas:pantalon:2a2a3a,chaussures:bottes-champion:f2c14e,accessoire:medaillon:b06ae0,taille:104',
    'Doyenne Nocturna': 'peau::ffe6d6,visage:menton,yeux:endormis:4a3a8a,cheveux:longs:c8c0e0,haut:cape-nuit:4a3a7a,bas:jupe:2a2448,chaussures:bottines-nuit:2a2448,chapeau:couronne-etoiles:c8d0ff',
    'Doyenne Garance': 'peau::ffdcc4,visage:doux,yeux:malins:8a2a2a,cheveux:chignon:e8e4dc,haut:cape:b02a3a,bas:jupe-plissee:5a1a2a,chaussures:bottes-champion:f2c14e,accessoire:collier-perles:f2c14e',
    'Général Rouage Vérin': 'peau::fcd2b4,visage:visage-carre,yeux:sourcils:5a3a2a,joues:-,cheveux:brosse:6a6a74,barbe:guidon:6a6a74,haut:armure:8a3a3a,bas:pantalon:3a3a42,chaussures:bottes:2a2a30,chapeau:kepi:7a2f2f,taille:108',
    'La Maréonne': 'peau::e8f0f8,visage:doux,yeux:grands-cils:2a8ab0,cheveux:ondules:4ac0d8,haut:robe-longue:3a9ac8,bas:-,chaussures:sandales:a8f0f0,chapeau:couronne:a8f0f0,accessoire:collier-perles:ffffff',
    'Oracle du Sanctuaire': 'peau::ffe6d6,visage:menton,yeux:endormis:7a6ac8,joues:-,cheveux:longs:e8e4f4,haut:robe-longue:7a6ab8,bas:-,chaussures:babies:4a3a6a,chapeau:couronne-etoiles:b8c0ff',
    'Moine Daï': 'peau::fcd2b4,visage:large,yeux:fins:3a2a1a,joues:roses,cheveux:rase:4a3a30,haut:kimono:e8903a,bas:pantalon-large:a8502a,chaussures:sandales:6a4a2a,accessoire:collier-perles:8a5a34',
    'Animatrice Paillette': 'peau::ffe6d6,visage:sourire,yeux:petillants:b05ac0,joues:grandes,cheveux:macarons:f28ac8,haut:robe-patineuse:8a6af0,bas:collants:f8e8ff,chaussures:plateformes:f28ac8,chapeau:noeud:ffd45e,accessoire:casque-cou:4ad0e8',
    'Veilleuse Orage': 'peau::ffdcc4,visage:decide,yeux:malins:5a6ad0,cheveux:carre:5a5a9a,haut:pelerine:3a4a8a,bas:pantalon:2a2f4a,chaussures:bottes:2a2a3a,chapeau:kepi:3a4a8a,accessoire:lanterne-papier:f2c14e',
    'Conteuse Shéhérazade': 'peau::f6c9a4,visage:doux,yeux:grands-cils:6a3a1a,cheveux:ondules:2b2024,haut:robe-longue:8a4ac0,bas:-,chaussures:sandales:c8903a,chapeau:foulard:e8b84a,accessoire:collier-perles:f2c14e',
}
# le même personnage croisé à plusieurs endroits, qui avait déjà sa tenue sur l'une de ces cartes : (nom, la carte où elle est)
SUIT = {'Rival Kaï': 'hautebrume:12', 'Docteur Ferraille': 'citadelle-de-brume:6'}
REFAITS = {'Général Rouage Vérin'}                 # il avait exactement la tenue du Chef Rouage Pignon

# les habitants que le jeu ajoute lui-même : « noms » (« <nom>@<carte> » quand plusieurs portent le même nom)
AJOUTES = {
    'Primeur Pomme': 'peau::ffdcc4,visage:sourire,yeux:ronds:3f7a5a,joues:grandes,cheveux:couettes:8a4b2a,haut:tablier-boutique:6fbf73,bas:jupe:8a5a3a,chaussures:babies:5a3a24,chapeau:foulard:e5544b',
    'Boulangère Brioche': 'peau::ffe6d6,visage:doux,yeux:grands-cils:6b4426,joues:roses,cheveux:chignon:d8a24a,haut:tablier-chef:f7e3c4,bas:jupe:c89a62,chaussures:babies:8a5a34,chapeau:toque-chef:ffffff',
    'Fleuriste Iris': 'peau::ffe6d6,visage:ovale,yeux:petillants:7a5a9a,cheveux:natte:5a3a6a,haut:robe-longue:f49ac1,bas:-,chaussures:babies:8a4a6a,chapeau:couronne-fleurs:ffffff,accessoire:panier-fleuri:',
    'Brocanteur Tino': 'peau::fcd2b4,visage:large,yeux:sourcils:4a3a2a,cheveux:degarni:d8d4cc,barbe:moustache:d8d4cc,haut:gilet-costume:7a5a3a,bas:pantalon:4a4a4a,chaussures:chaussures:3a2c24,chapeau:beret:6a7a4a,accessoire:lunettes:c8a05a',
    'Tricoteuse Pelote': 'peau::ffdcc4,visage:doux,yeux:fins:4a4a5a,joues:grandes,cheveux:boucles:eee8e0,haut:pull-torsade:c9a4e8,bas:jupe-plissee:7a5a9a,chaussures:babies:5a4a6a,accessoire:echarpe:f4b8c8',
    'Herboriste Sauge': 'peau::ffe6d6,visage:menton,yeux:endormis:3f7a5a,cheveux:ondules:2f5a46,haut:pelerine:8fc8a0,bas:jupe:4a6a4a,chaussures:bottes:5a4a2a,chapeau:chapeau-soleil:dcefe2,accessoire:sac-fleur:b8e0a8',
    'Voisine Cannelle': 'peau::ffdcc4,visage:sourire,yeux:grands-cils:6b4426,joues:rousseur,cheveux:queue:a8552f,haut:robe-patineuse:f49ac1,bas:collants:fff0e0,chaussures:babies:a85a3a,chapeau:couronne-fete:f2c14e',
    'Pomponette': 'peau::ffe6d6,visage:doux,yeux:petillants:7a5a9a,joues:grandes,cheveux:macarons:e88ab0,haut:robe-volants:b58ae0,bas:collants:fff0f8,chaussures:babies:8a5ab0,chapeau:noeud:f4d06a,accessoire:sacoche:e8a0c0',
}
VIOLET, DORE = '8a5ad6', 'e0a92a'                  # on reconnaît de loin un joueur de cartes (du violet) et un champion (de l'or)


# ================================================================ choisir
def personne(h):
    """un habitant dessiné comme un personnage (pas un panneau, un coffre, un Animone…) : comme « sorte » de carteCharger (carte.h)"""
    return not any(h.get(k) for k in S('panneau animone barriere interrupteur plaque coffre objet arbuste obstacle source rocher message scene lumiere atelier filon boite vitrine minijeu concours recolte missions raid livreOr ferme musee'))
def lire(f): return json.load(open(os.path.join(CONTENU, f), encoding='utf-8'))
def decoupe(t):
    d = {}
    for x in t.split(','): p = (x + '::').split(':'); d[p[0]] = (p[1], p[2])
    return d
def ecrit(d): return ','.join('%s:%s' % (k, d[k][0]) if k == 'taille' or not d[k][1] and k != 'peau' else '%s:%s:%s' % (k, *d[k]) for k in PARTIES + ['taille'] if k in d)


def tirer(r, nom, carte, g, role):
    """une apparence possible pour cet habitant"""
    mot = nom.split()[0]; t = METIERS.get(nom) or METIERS.get(AUSSI.get(mot, mot)); base = TENUES_F if g == 'F' else TENUES_G
    froid, chaud, japon, iles = carte in FROID, carte in CHAUD, carte in JAPON, carte in ILES; vieux = mot in ANCIENS or role == 'pension'
    ok = lambda l: [x for x in l if g == 'F' or x not in PIECES_FILLES] or ['-']
    haut, cs = r.choice(base)
    if japon and not t and r.random() < .5: haut, cs = 'kimono', C_VIVES + C_SOMBRES
    if (chaud or iles) and not t and r.random() < .35: haut, cs = 'chemise-fleurie', C_VIVES
    if froid and not t and r.random() < .45: haut, cs = r.choice(('pull-torsade', 'pelerine', 'gilet-capuche')), C_VIVES
    if t:
        l = ok(t['haut'])
        if l != ['-']: haut = r.choice(l)
        cs = t['c'] or C_VIVES
    if g == 'G': cs = [x for x in cs if x not in ROSES] or C_VIVES[:3]
    vives = [x for x in C_VIVES if g == 'F' or x not in ROSES]
    if g == 'G' and haut == 'pelerine' and not t: haut = 'gilet-capuche'
    d = {'peau': ('', r.choice(SOLEIL if chaud or iles else PEAUX)), 'visage': (r.choice(VISAGE[g]), ''), 'yeux': (r.choice(YEUX[g]), r.choice(IRIS)), 'joues': (r.choice(JOUES), '')}
    if r.random() < .3: d['nez'] = (r.choice(('nez-petit', 'nez-rond', 'nez-trompette')), '')
    c = r.choice(GRIS if vieux else [x for x in FANTAISIE if g == 'F' or x not in ROSES] if r.random() < .12 else TEINTES)
    d['cheveux'] = (r.choice((VIEUX if vieux else CHEV)[g]), c)
    enfant = mot in AGES or nom.startswith('Petit')
    if g == 'G' and not enfant and r.random() < (.8 if vieux else .25): d['barbe'] = (r.choice(BARBES + (['barbe-longue'] if vieux else [])), c)
    d['haut'] = (haut, r.choice(cs))
    bas = r.choice(ok(t['bas']) if t and t['bas'] else S('jupe jupe-plissee jean pantalon short-jean collants') if g == 'F' else S('pantalon jean pantalon-cargo bermuda-cargo short'))
    if bas == '-': bas = 'pantalon'
    if haut == 'kimono': bas = 'pantalon-large'
    if froid and bas in ('short', 'short-jean', 'bermuda-cargo'): bas = 'jean'
    cb = r.choice(t['cb'] if t and t['cb'] else ('f4ece0', '4a3a4a', 'e8d8e8') if bas == 'collants' else B_NEUTRES + C_SOMBRES)
    if bas == 'collants' and haut not in ROBES: bas = 'jupe'; cb = r.choice(C_SOMBRES)
    if haut in ROBES: bas, cb = r.choice((('collants', r.choice(('f8f0e8', '4a3a4a', 'e8d8e8'))), ('-', ''))) if not froid else ('collants', '5a4a5a')
    if haut == 'combinaison': bas, cb = 'pantalon', d['haut'][1]
    d['bas'] = (bas, cb)
    pieds = r.choice(ok(t['pieds']) if t and t['pieds'] and ok(t['pieds']) != ['-'] else S('babies babies baskets bottes montantes plateformes') if g == 'F' else S('chaussures baskets bottes montantes skate'))
    if haut == 'kimono': pieds = 'sandales'
    elif froid and pieds in ('babies', 'baskets', 'chaussures', 'sandales'): pieds = 'bottes-fourrees'
    elif (chaud or iles) and pieds in ('babies', 'chaussures', 'plateformes'): pieds = 'sandales'
    d['chaussures'] = (pieds, r.choice(S('6a4a2a 4a3424 8a5a34 3a3a44') if pieds in ('bottes', 'sandales', 'chaussures', 'randonnee', 'babies') else vives + ['ffffff']))
    tete = r.choice(ok(t['tete']) if t else CHAPEAUX_HIVER if froid else ok(CHAPEAUX_SOLEIL) if chaud or iles else ok(S('- - - - beret serre-tete noeud foulard fleur-cheveux casquette')))
    if tete == 'paille' and not t and g == 'F' and r.random() < .5: tete = 'chapeau-soleil'
    ct = '' if tete == '-' else {'casque': 'f2c14e', 'explorateur': 'c9a66b', 'coiffe-soin': 'ffffff', 'toque-chef': 'ffffff', 'lunettes-aviateur': 'c9a24a'}.get(tete) or r.choice([x for x in cs + vives if x != d['haut'][1]] if tete != 'haut-de-forme' else C_SOMBRES)
    if tete != '-': d['chapeau'] = (tete, ct)
    acc = r.choice(ok(t['acc']) if t else S('- - echarpe') if froid else ok(S('- - - - lunettes foulard-cou collier-perles sacoche echarpe medaillon montre-chaine')))
    if (chaud or iles) and acc == 'echarpe': acc = 'foulard-cou'
    if haut == 'pelerine' and acc in ('foulard-cou', 'collier-perles', 'sac-a-dos', 'sac-aventure', 'jumelles', 'casque-cou'): acc = '-'
    if acc != '-': d['accessoire'] = (acc, {'lunettes': '2b2236', 'sacoche': '8a5a34', 'jumelles': 'e5544b', 'panier-fleuri': 'd9a441', 'medaillon': 'f2c14e'}.get(acc) or r.choice(vives))
    ta = AGES.get(mot, 82 if nom.startswith('Petit') else 95 if vieux else r.choice((94, 97, 100, 100, 103, 106) if g == 'G' else (92, 95, 97, 100, 102)))
    if ta != 100: d['taille'] = (str(ta), '')
    return d


POIDS = {'cheveux': 5, 'haut': 5, 'chapeau': 2.5, 'bas': 1, 'barbe': 1.5, 'accessoire': 1, 'yeux': 1, 'visage': .5, 'chaussures': .4}
def ressemble(a, b):
    """de 0 (rien de commun) à 1 (la même forme partout) ; la couleur ne compte presque pas : c'est la forme que steve veut différente"""
    n = 0
    for k, p in POIDS.items():
        x, y = a.get(k, ('-', '')), b.get(k, ('-', ''))
        if x[0] == y[0]: n += p * ((.85 if x[1] != y[1] else 1) if x[0] != '-' else .35)
    return n / sum(POIDS.values())


def principal(mode):
    pnj = lire('pnj3d.json'); H, NOMS = pnj['habitants'], pnj['noms']; faits = set(pnj.get('auto', []))
    if mode == 'refaire':
        for k in list(H):
            if k in faits: del H[k]
        for k in list(NOMS):
            if k in faits: del NOMS[k]
        faits = set()
    gens = []; cartes = collections.defaultdict(list)
    for f in sorted(glob.glob(os.path.join(CONTENU, 'cartes', '*.json'))):
        c = os.path.basename(f)[:-5]
        if c == 'liste': continue
        for h in lire('cartes/%s.json' % c).get('habitants') or []:
            if personne(h): gens.append((c, h['id'], h.get('nom', ''), h.get('role', '')))
    if mode == 'verifier':
        sans = ['%s:%s %s' % g[:3] for g in gens if '%s:%s' % g[:2] not in H and g[2] not in NOMS]; vus = collections.defaultdict(set); formes = set(PARTIES) - {'peau', 'visage', 'joues', 'nez', 'yeux', 'chaussures'}
        connues = {p['id'] for p in lire('apparence3d.json')['pieces']} | {'', '-'}
        for c, i, nom, _r in gens:
            d = decoupe(H.get('%s:%s' % (c, i), '')); vus[tuple(d.get(k, ('-',))[0] for k in sorted(formes))].add(nom)
        pareils = [v for v in vus.values() if len(v) > 1]; faux = [(k, x[0]) for k, t in list(H.items()) + list(NOMS.items()) for q, x in decoupe(t).items() if q not in ('taille', 'peau') and x[0] not in connues]
        print('%d habitants ; sans apparence : %s ; pareils : %s ; pièces inconnues : %s' % (len(gens), sans or 0, pareils or 0, faux or 0)); return 1 if sans or pareils or faux else 0
    for k, t in H.items(): cartes[k.split(':')[0]].append(decoupe(t))
    tous = [decoupe(t) for t in H.values()]; pays = {}
    def poser(k, t):
        H[k] = t; faits.add(k); d = decoupe(t); cartes[k.split(':')[0]].append(d); tous.append(d)
    def choisir(cle, nom, carte, g, role, fixe=None):
        r = random.Random(hashlib.sha1(('%s|%s' % (cle, nom)).encode()).hexdigest()); mieux = None
        for _ in range(60):
            d = tirer(r, nom, carte, g, role)
            if fixe: d.update(fixe(d, r))
            p = 3 * max([ressemble(d, x) for x in cartes[carte]] or [0]) + 2 * max([ressemble(d, x) for x in tous] or [0]) + .5 * sum(x['cheveux'][0] == d['cheveux'][0] for x in tous if 'cheveux' in x) / (len(tous) + 1) * 15
            if g == 'F' and d['cheveux'][0] in ('queue', 'queue-haute', 'chignon', 'milongs') and not any(d.get(q, ('',))[0] in PIECES_FILLES for q in ('haut', 'bas', 'chapeau', 'accessoire')): p += .8     # cheveux tirés : au moins une pièce de fille
            if not mieux or p < mieux[0]: mieux = (p, d)
        return ecrit(mieux[1])
    for nom in REFAITS:
        for c, i, n, _r in gens:
            if n == nom and '%s:%s' % (c, i) not in faits: H.pop('%s:%s' % (c, i), None)
    neufs = 0
    for passe in (0, 1):                                    # d'abord les personnages importants, puis les autres, qui s'en éloignent
        for c, i, nom, role in gens:
            k = '%s:%s' % (c, i); t = MAIN.get(nom + '@' + c) or MAIN.get(nom)
            if k in H: continue
            if nom in SUIT: t = H[SUIT[nom]]
            jumeau = 'bourg-trefle:%s' % i                   # la variante « fête » de Bourg-Trèfle : les mêmes habitants
            if c == 'bourg-trefle-fete' and jumeau in H and any(g[:3] == ('bourg-trefle', i, nom) for g in gens): t = H[jumeau]
            if passe == 0 and not t: continue
            poser(k, t or choisir(k, nom, c, genre(nom, k), role)); neufs += 1
    for nom, t in AJOUTES.items():
        if nom not in NOMS: NOMS[nom] = t; faits.add(nom); neufs += 1
    for x in lire('duel.json')['dresseurs']:                # les joueurs de cartes et leurs champions
        c = x['carte']; champion = bool(x.get('champion')); nom = x['nom'] + ('@' + c if champion else '')
        if nom in NOMS: continue
        g = 'FG'[int(hashlib.sha1(c.encode()).hexdigest(), 16) % 2] if champion else genre(x['nom'], c)
        def fixe(d, r, champion=champion, g=g):
            h = r.choice(S('champion gilet-costume cape armure' if g == 'G' else 'champion robe-longue pelerine cape') if champion else S('teddy gilet-capuche sweat veste pull-torsade gilet-costume' + (' sweat-chat robe-patineuse pelerine' if g == 'F' else '')))
            o = {'haut': (h, DORE if champion else VIOLET), 'accessoire': (r.choice(S('medaillon lunettes montre-chaine' if champion else 'sacoche lunettes casque-cou foulard-cou')), DORE)}
            if h in ROBES: o['bas'] = ('collants', '3a2a5a')
            elif d['bas'][0] == 'collants': o['bas'] = ('jupe-plissee', '3a2a5a')
            if h == 'pelerine': o['accessoire'] = ('lunettes', '2b2236')
            if 'chapeau' in d: o['chapeau'] = (d['chapeau'][0], DORE if champion else 'b89af0')
            return o
        t = choisir('duel:' + nom, 'Joueur', c, g, '', fixe); NOMS[nom] = t; faits.add(nom); d = decoupe(t); cartes[c].append(d); tous.append(d); neufs += 1
    # les chefs de gare : la tenue est dans transports.json (celles laissées vides)
    tr = lire('transports.json'); change = 0
    for x in tr['train']['gares']:
        if x.get('tenue') and mode != 'refaire': continue
        chef = x['chef']; g = genre(chef, x['carte']); co = x['habit'].lstrip('#')
        def fixe(d, r, co=co, g=g):
            h = r.choice(S('veste gilet-costume champion' + (' pelerine' if g == 'F' else ' combinaison'))); b = 'jupe-plissee' if g == 'F' and r.random() < .5 else 'pantalon'
            return {'haut': (h, co), 'bas': (b, co if h == 'combinaison' else '3a3a4a'), 'chapeau': (r.choice(S('kepi kepi casquette')), co), 'accessoire': (r.choice(S('foulard-cou montre-chaine sacoche lunettes')) if h != 'pelerine' else 'lunettes', 'e5544b' if h != 'pelerine' else '2b2236')}
        t = choisir('gare:' + x['carte'], chef, x['carte'], g, '', fixe); x['tenue'] = t; d = decoupe(t); cartes[x['carte']].append(d); tous.append(d); change += 1
    pnj['auto'] = sorted(faits)
    for f, d, n in (('pnj3d.json', pnj, neufs), ('transports.json', tr, change)):
        if n:
            with open(os.path.join(CONTENU, f), 'w', encoding='utf-8') as s: s.write(json.dumps(d, ensure_ascii=False, indent=1) + '\n')
    print('%d apparences données (%d habitants), %d chefs de gare' % (neufs, len(gens), change)); return 0


if __name__ == '__main__': sys.exit(principal(sys.argv[1] if len(sys.argv) > 1 else ''))
