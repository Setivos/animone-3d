#!/usr/bin/env python3
"""Les quêtes de la 3D (steve, 2026-12-23 : « accent sur ajouter des quêtes ou améliorer celles qui existent ») : contenu/quetes3d.json.

  python3 tools/quetes3d.py          ajoute ce qui manque (une quête, une amélioration, un acteur déjà là n'est jamais touché : l'atelier peut les avoir changés)
  python3 tools/quetes3d.py --tout   réécrit tout le contenu de départ (les changements faits dans l'atelier sont perdus)

quetes.json reste la copie d'Animone 2D ; ici : AMELIORE = des étapes et des textes posés par-dessus une de ses quêtes, NOUVELLES = des quêtes entières.
Une étape : parler, aller, chercher, faire, ou celles d'Animone 2D (objet, attraper, especes, drapeau, compteur) ; voir source/quetes3d.h.
Un texte : « ligne|ligne » (200 lettres au plus par ligne) ; « [joie] » devant une ligne choisit le visage de celui qui parle."""
import glob, json, os, sys
from modeles_ecrire import RACINE, lire_json, ecrire_json
C = os.path.join(RACINE, 'contenu')
AMELIORE, NOUVELLES, ACTEURS = {}, [], []


# ------------------------------------------------------------------------------------------------ les étapes, en court
def parler(carte, qui, texte, dit, **k): return {'type': 'parler', 'carte': carte, 'qui': qui, 'texte': texte, 'dit': dit, **k}
def aller(carte, texte, dit='', **k): return {'type': 'aller', 'carte': carte, 'texte': texte, **({'dit': dit} if dit else {}), **k}
def chercher(carte, n, texte, trouve, **k): return {'type': 'chercher', 'carte': carte, 'nombre': n, 'texte': texte, 'trouve': trouve, **k}
def faire(quoi, n, texte, carte='', **k): return {'type': 'faire', 'quoi': quoi, 'nombre': n, 'texte': texte, **({'carte': carte} if carte else {}), **k}
def objet(o, n, carte='', texte=''): return {'type': 'objet', 'objet': o, 'nombre': n, **({'texte': texte} if texte else {}), **({'carte': carte} if carte else {})}
def attraper(e, carte='', texte=''): return {'type': 'attraper', 'espece': e, **({'texte': texte} if texte else {}), **({'carte': carte} if carte else {})}
def bon(texte, dit, **k): return {'texte': texte, 'dit': dit, 'bon': True, **k}
def non(texte, dit): return {'texte': texte, 'dit': dit}
def mieux(id, **k): AMELIORE[id] = k
def quete(id, nom, donneur, description, debut, fin, etapes, recompense, **k):
    NOUVELLES.append({'id': id, 'nom': nom, 'genre': k.pop('genre', 'habitant'), 'donneur': {'carte': donneur[0], 'qui': donneur[1]}, 'description': description, 'debut': debut, 'fin': fin, 'etapes': etapes, 'recompense': recompense, **k})
def acteur(carte, x, y, nom, tenue, texte, **k): ACTEURS.append({'carte': carte, 'x': x, 'y': y, 'nom': nom, 'tenue': tenue, 'texte': texte if isinstance(texte, list) else [texte], **k})


# ------------------------------------------------------------------------------------------------ la Vallée : les quêtes d'Animone 2D, en mieux
mieux('tarte-mamie', description="Mamie Rose veut faire sa fameuse tarte. Il lui faut des baies, un sac de farine... et il faut aussi retrouver sa recette, que le vent a emportée !",
      etapes=[objet('baie-douce', 3, 'bourg-trefle', 'Cueillir 3 Baies Douces (arbustes, ou chez Pistache)'),
              parler('boutique', 'Marchand Pistache', 'Demander de la farine à Pistache, à la boutique', "De la farine pour Mamie Rose ? C'est cadeau, elle m'a appris à compter !|Dis-lui de m'en garder une part. Une grosse."),
              chercher('bourg-trefle', 3, 'Retrouver les pages de la recette, envolées dans le village', "Une page de la recette de Mamie Rose !", modele='page-envolee',
                       textes=["« D'abord, beaucoup de baies. »", "« Ensuite, une pincée d'amour. »", "« Enfin, ne pas laisser le chat goûter. »"])],
      attente="La pâte n'attend que toi, mon petit !", fin="[joie] Les baies, la farine et même la recette ! Tu as pensé à tout.|Attends deux minutes... Voilà ! La première part est pour toi.",
      recompense={'objet': 'bonbon-dore:1', 'argent': 300, 'objets': ['tarte-baies:2']})
mieux('lucioly-noe', description="Noé rêve de voir un Lucioly de près. Mais les Lucioly sont timides : il faut d'abord retrouver leurs petites lumières dans le bois.",
      etapes=[chercher('bois-luciole', 4, 'Suivre les petites lumières du Bois des Lucioles', "Une petite lumière danse autour de ta main, puis s'envole plus loin."), attraper('lucioly', 'bois-luciole', 'Attraper un Lucioly'),
              parler('bois-luciole', 'Noé', 'Montrer le Lucioly à Noé', "[surprise] Waouh ! C'est un vrai Lucioly ?! Il clignote quand il est content !|Je vais lui faire un dessin. Il s'appellera... Clignou !")],
      fin="Merci de me l'avoir montré. Quand je serai grand, je serai gardien du bois !|Tiens, c'est mon goûter. Je te le donne.")
mieux('lettre-lucas', attente="Alors ? Tom a répondu ?")
mieux('farine-margot', description="Margot, la meunière, veut faire des galettes pour toute la Vallée. Mais une aile du moulin grince, et les baies manquent !",
      etapes=[chercher('champs-tournesols', 3, 'Retrouver les 3 chevilles du moulin, tombées dans les champs', "Une cheville de bois du moulin !"), objet('grande-baie', 3, 'moulin-tournesols', 'Trouver 3 Grandes Baies pour les galettes')],
      attente="Le moulin grince, grince... Tu as retrouvé mes chevilles et mes baies ?", fin="[joie] Écoute ça ! Il ne grince plus du tout, le moulin !|Et voilà les galettes. Attention, c'est chaud !")
mieux('papillon-lierre', description="Le professeur Lierre étudie les Animones des serres. Il rêve de voir une Papillonette, attirée par les fleurs les plus parfumées.",
      etapes=[parler('serre-ouest', 'Jardinière Rose', 'Demander conseil à Rose, dans la serre ouest', "Une Papillonette ? Elle adore les fleurs qui sentent bon.|Fais un bouquet avec les plus belles des Serres Fleuries, elle viendra toute seule."),
              chercher('serres-fleuries', 4, 'Cueillir 4 fleurs parfumées dans les Serres Fleuries', "Mmmh ! Cette fleur sent le miel."), attraper('papillonette', 'serres-fleuries', 'Attraper une Papillonette')],
      fin="[surprise] C'est une Papillonette ?! Regarde ces ailes, on dirait des vitraux !|Je note tout : la couleur, le vol, le bouquet... Prends ces graines, elles poussent très vite.")
mieux('givre-bjarne', description="Bjarne a vu un Glacerf près du Lac Gelé. Avant de l'approcher, il faut suivre ses traces dans la neige.",
      etapes=[chercher('lac-gele', 4, 'Suivre les traces du Glacerf au Lac Gelé', "Une trace de sabot, avec un peu de givre bleu au fond."), attraper('glacerf', 'lac-gele', 'Attraper un Glacerf')],
      fin="[surprise] Le voilà... Il est encore plus beau que dans mes souvenirs.|Tu mérites de connaître mon secret : une fissure, au Col des Neiges. Personne d'autre ne la connaît !")
mieux('the-sayo', description="Sayo veut préparer le thé de Maître Ren comme autrefois : quatre feuilles bien vertes, et l'eau la plus pure du Jardin Zen.",
      etapes=[objet('feuille-the', 4, 'village-sakura', 'Récolter 4 Feuilles de thé (au jardin)'), aller('jardin-zen', "Puiser l'eau pure du Jardin Zen", "L'eau est si claire qu'on ne la voit presque pas.|Tu remplis la petite gourde de Sayo sans faire un bruit.", lieu=True),
              parler('pagode-sakura', 'Moine Daï', 'Faire bénir la théière par le moine Daï, à la pagode', "Le thé de Maître Ren... Je n'ai pas senti ce parfum depuis mon enfance.|Voilà. Que chaque tasse apporte la paix.")],
      attente="Le secret, c'est de ne jamais se presser.", fin="Respire... Tu sens ? C'est exactement le parfum d'autrefois.|Maître Ren disait qu'un lac se cache derrière les bambous. Je crois qu'il est temps que tu le voies.")
mieux('sphinx-kemet', nom="L'énigme du sphinx", description="On dit que le Sphinxou ne se montre qu'à ceux qui savent répondre à son énigme. Kemet la connaît par cœur, mais pas la réponse !",
      etapes=[parler('dunebourg', 'Apprenti Kemet', "Répondre à l'énigme de Kemet", "Voilà l'énigme : « Je grandis quand le soleil se couche, et je disparais à midi. »", question="Qui suis-je ?",
                     reponses=[non('Le sable', "Le sable ? Il ne disparaît jamais, crois-moi. J'en ai plein les chaussures."), bon("L'ombre", "[surprise] L'ombre ! Mais oui, bien sûr ! C'est ça !"), non('Un cactus', "Un cactus qui disparaît ? Hum... non.")]),
              attraper('sphinxou', 'crypte-sables', 'Attraper un Sphinxou (Désert, Ruines)')],
      fin="[surprise] Il me regarde ! Tu crois qu'il va me poser une autre énigme ?|Tiens, prends mes économies. Et suis les colonnes des ruines : il y a une crypte dessous.")
mieux('fees-pervenche', etapes=[objet('fraise', 5, 'moussebourg', 'Trouver 5 Fraises'), chercher('bois-des-champignons', 5, 'Poser les fraises aux 5 coins du Bois des Champignons', "Tu poses une fraise. Une petite lumière s'approche...")],
      prendre=False, description="Pervenche attire les lumières de la clairière avec des fraises. Il faut les poser une à une, et attendre sans bouger.",
      fin="[joie] Elles sont venues ! Je les ai vues danser depuis ma fenêtre !|Elles t'ont montré le chemin de leur clairière. C'est un grand honneur, tu sais.")
mieux('hippo-lou', etapes=[faire('pecher', 3, 'Pêcher 3 fois, pour prendre la main'), attraper('hippocalin', 'port-bleu', "Attraper un Hippocalin (à la pêche, dans le port)")],
      description="Lou voudrait voir un Hippocalin de près. Il faut une bonne canne, de la patience, et ne pas parler trop fort.", fin="[amour] Il enroule sa queue autour de mon doigt !|Merci. Prends ces Bulles, je les gardais pour un grand jour. C'est aujourd'hui.")
mieux('baies-malo', description="Le petit Malo a faim. Très faim. Il voudrait des baies... et peut-être un peu de compagnie.",
      etapes=[objet('baie-douce', 5, 'port-bleu', 'Trouver 5 Baies Douces'), aller('plage-coquillages', "Trouver un joli coin de pique-nique à la Plage des Coquillages", "Le sable est chaud, les vagues chantent. Malo va adorer cet endroit !", lieu=True)],
      attente="Mon ventre fait « grouik »...", fin="[joie] Un pique-nique à la plage ? Pour de vrai ?!|C'est le meilleur goûter de toute ma vie. Et j'ai six ans, hein !")
mieux('champi-girolle', etapes=[objet('champignon', 4, 'moussebourg', 'Trouver 4 Champignons'), parler('moussebourg', 'Botaniste Cèpe', 'Faire vérifier les champignons par Cèpe', "Voyons, voyons... Celui-ci est bon. Celui-là aussi. Et celui-là... il ronfle ?|Ah non, c'est mon estomac. Ils sont tous parfaits !")],
      description="Girolle prépare un risotto. Il lui faut 4 Champignons, vérifiés par le botaniste : on ne plaisante pas avec les champignons !", fin="Cèpe les a vérifiés ? Tu es prudent, c'est bien.|Ça mijote, ça mijote... Voilà deux assiettes pour la route !")
mieux('mycebel-morille', description="Cèpe cherche un Mycebel, l'Animone qui danse au clair de lune. Pour l'attirer, rien de tel que de danser soi-même !",
      etapes=[faire('geste:danser', 1, 'Danser au Bois des Champignons (la roue des gestes)', 'bois-des-champignons'), attraper('mycebel', 'bois-des-champignons', 'Attraper un Mycebel')], fin="[rire] Il danse ! Il danse vraiment ! Et toi aussi, il paraît ?|On m'a tout raconté. Garde ces Bulles, artiste.")
mieux('pasteque-omar', etapes=[objet('pasteque', 2, 'dunebourg', 'Trouver 2 Pastèques'), aller('oasis-palmeraie', "Rafraîchir les pastèques à l'Oasis", "Plouf ! Les pastèques flottent dans l'eau fraîche.|Tu en profites pour tremper tes pieds.", lieu=True)],
      description="Omar veut 2 Pastèques bien fraîches. Au désert, la seule eau fraîche est celle de l'Oasis !", fin="[joie] Elles sont glacées ! Au milieu du désert ! Comment tu as fait ?|Non, ne dis rien. Un marchand respecte les secrets.")
mieux('volcan-soraya', etapes=[parler('dunebourg', 'Conteuse Shéhérazade', 'Écouter la légende de Volcanours (Shéhérazade)', "Volcanours... On dit qu'il garde le volcan depuis qu'il a perdu un ami dans la lave.|Il ne gronde pas parce qu'il est méchant. Il gronde pour que personne ne s'approche du danger."),
                               {'type': 'drapeau', 'drapeau': 'gardien-volcan-braise', 'texte': 'Battre Volcanours, le gardien du Volcan Braise', 'carte': 'volcan-braise'}], fin="[surprise] Tu l'as affronté ? Et il s'est incliné ?!|Alors il a enfin trouvé quelqu'un d'assez fort pour ne plus s'inquiéter. Merci, petit.")
mieux('sakurette-aiko', etapes=[chercher('village-sakura', 5, 'Ramasser 5 pétales de cerisier au Village Sakura', "Un pétale de cerisier, doux comme une joue."), attraper('sakurette', 'foret-de-bambous', 'Attraper une Sakurette (Forêt de Bambous)')],
      description="Aiko voudrait une Sakurette. Elle a préparé un collier de pétales pour l'accueillir... enfin, presque : il lui manque les pétales.", fin="[amour] Oh, elle sent bon ! Tiens, Sakurette, voilà ton collier !|Elle me suit partout ! Merci merci merci !")
mieux('chou-hugo', etapes=[objet('chou-givre', 3, 'village-des-neiges', 'Trouver 3 Choux de givre'), parler('chalet-lina', 'Papi Sven', 'Demander son secret à Papi Sven, au chalet', "Le secret de la soupe ? Ha ha ! Une pincée de neige toute neuve, au dernier moment.|C'est ma grand-mère qui me l'a dit. Ne le répète qu'à Hugo !")],
      description="Hugo veut faire la soupe givrée de son enfance. Papi Sven connaît le secret, au chalet de Lina.", fin="De la neige toute neuve ! Voilà ce qui manquait !|[joie] Goûte... C'est exactement ça. Merci, tu m'as rendu un souvenir.")
mieux('collection-emile', etapes=[{'type': 'especes', 'nombre': 20, 'texte': 'Avoir 20 Animones différents'}, faire('photo', 3, "Prendre 3 photos pour l'album d'Émile"), {'type': 'especes', 'nombre': 40, 'texte': 'Avoir 40 Animones différents'}, {'type': 'especes', 'nombre': 60, 'texte': 'Avoir 60 Animones différents'}],
      genre='defi', description="Émile, le facteur, colle dans un grand album les Animones de toute la Vallée. Montre-lui-en 60 différents, et quelques jolies photos !", fin="[surprise] Soixante ! L'album ne ferme même plus !|J'ai mis ta photo en première page. Si si, regarde.")
mieux('gardiens-vallee', genre='defi', fin="[surprise] Les onze gardiens... Mon livre est fini. Enfin fini !|Sur la dernière page, j'ai écrit ton nom.")
mieux('nuages-ronchon', genre='histoire'); mieux('eclat-brume', genre='histoire'); mieux('coeur-brume', genre='histoire'); mieux('rival-kai', genre='histoire')

# ------------------------------------------------------------------------------------------------ Brumefer
mieux('cadenas-cheminot', etapes=[objet('ferraille', 5, 'cite-engrenage', 'Trouver 5 Ferrailles'), parler('fumebourg', 'Apprenti Tibo', 'Faire fondre la ferraille par Tibo, à Fumebourg', "Une clé ? Facile ! Enfin... presque. Tiens bon le soufflet !|[joie] Pssschhht ! Et voilà, encore toute chaude. Ne la mets pas dans ta poche !")],
      description="Le Cheminot a perdu la clé de la grille de la Voie Ferrée. Avec 5 Ferrailles et un bon forgeron, on doit pouvoir la refaire.", fin="Laisse-moi l'essayer... Clic, clac. [surprise] Elle tourne ! Elle est mieux que l'ancienne !|La grille du sud est ouverte. Fais attention en bas : les engrenages y rêvent encore.")
mieux('forge-tibo', etapes=[objet('eclat-cristal', 3, 'fumebourg', 'Trouver 3 Éclats de cristal'), parler('fumebourg', 'Apprenti Tibo', 'Montrer un Animone Flamme à Tibo', "[surprise] Il souffle une vraie braise, celui-là ! La forge va adorer.|Encore un petit effort... et on pourra y aller.", avec='type:flamme', sans="Les cristaux sont parfaits ! Mais il me faut aussi une flamme vivante. Tu as un Animone Flamme dans ton équipe ?")],
      description="Tibo veut rallumer la vieille forge. Il lui faut 3 Éclats de cristal, et le souffle d'un Animone Flamme.", fin="[joie] Ça chauffe ! Ça chauffe ! La Forge Oubliée va se réveiller !|Va voir, la porte est ouverte. Moi, je cherche mes gants.")
mieux('ferraille-bruno', etapes=[objet('ferraille', 3, 'port-rouille', 'Trouver 3 Ferrailles'), chercher('port-rouille', 3, 'Boucher les 3 trous de la coque, sur le port', "Toc, toc, toc ! Un trou de moins.")], prendre=False,
      description="Le bateau de Bruno prend l'eau. Trois Ferrailles, trois trous : à toi de jouer du marteau !", fin="Pas une goutte ! Tu devrais être docker.|[joie] Je le baptise à ton nom, ce bateau. Il va en voir, du pays !")
mieux('lanterlou-lumi', etapes=[chercher('bourg-lanterne', 4, 'Rallumer les 4 lanternes éteintes de Bourg-Lanterne', "Fssht ! La lanterne se rallume, toute douce."), attraper('lanterlou', 'bois-mort', 'Attraper un Lanterlou (Bois Mort)')],
      description="Lumi allume les lanternes du bourg, mais le vent les souffle toujours. Un Lanterlou l'aiderait bien !", fin="[joie] Il a la même lueur que ma toute première lanterne.|Avec lui, le bourg ne sera plus jamais dans le noir. Merci.")
mieux('horloguet-tic', etapes=[chercher('cite-engrenage', 4, 'Retrouver les 4 rouages de la grande horloge', "Un petit rouage doré ! Tic. Tac."), attraper('horloguet', 'mine-abandonnee', 'Attraper un Horloguet (Mine Abandonnée)')],
      description="La grande horloge de Cité-Engrenage s'est arrêtée à midi pile. Tic cherche ses rouages... et un Horloguet pour la surveiller.", fin="Tic... tac... tic... [joie] Tu entends ? Elle est repartie !|Toute la ville avait trois heures de retard. On comprend mieux les croissants froids.")
mieux('citrouille-courge', etapes=[objet('citrouille', 3, 'ronceval', 'Trouver 3 Citrouilles'), faire('geste:rire', 1, "Faire un rire de sorcière devant Courge (la roue des gestes)", 'ronceval', pres='Fermière Courge')],
      attente="Mouahaha... Non, ce n'est pas encore ça. Il me faut des citrouilles, et un bon rire !", description="Courge prépare la fête des citrouilles. Il lui faut 3 Citrouilles, et quelqu'un qui sait rire comme une sorcière.",
      fin="[rire] Ce rire ! J'en ai la chair de poule ! Tu ouvriras la fête.|Et tiens : des tartes. Beaucoup de tartes.")
mieux('neonette-ampere', etapes=[parler('voltaville', 'Électricienne Ampère', "Répondre à la question d'Ampère", "Avant que tu touches à mes fils, une petite question de sécurité.", question="Que craint le plus un Animone Étincelle ?",
                                       reponses=[non("L'eau", "Non ! C'est l'eau qui craint l'étincelle, pas l'inverse. Recommence !"), bon('Les cailloux', "[joie] Exact ! La terre ne laisse pas passer le courant."), non('Les plumes', "Les plumes ? Elles grillent, oui ! Essaie encore.")]),
                                attraper('neonette', 'gorges-electriques', 'Attraper une Néonette (Gorges Électriques)')], fin="[surprise] Elle éclaire toute la rue !|Je vais pouvoir jeter mes ampoules. Enfin, les recycler. Je ne suis pas un Rouage !")
mieux('corbouille-plume', etapes=[attraper('corbouille', 'falaises-du-corbeau', 'Attraper un Corbouille (Falaises du Corbeau)'), parler('pic-corbeau', 'Ornithologue Plume', 'Faire parler le Corbouille devant Plume', "Répète après moi : « Bon-jour ! »|...|[surprise] « Croâ-jour » ?! Tu as entendu ? Il a dit « Croâ-jour » !", avec='corbouille', sans="Il faut que je l'entende de mes oreilles ! Mets-le dans ton équipe et reviens."), faire('geste:applaudir', 1, 'Applaudir le Corbouille', 'pic-corbeau')],
      description="Plume en est sûre : les Corbouilles savent parler. Il faut en trouver un, et le lui faire dire !", fin="Mon livre s'appellera « Croâ-jour, le monde ». Tu seras cité page 3.|Voilà de quoi boire à ta santé !")
mieux('cristal-pierrot', etapes=[objet('eclat-cristal', 3, 'minebrune', 'Trouver 3 Éclats de cristal'), chercher('grotte-aux-cristaux-noirs', 3, "Coller l'oreille à la roche, en 3 endroits de la Grotte aux Cristaux Noirs", "Tu écoutes... La roche chante tout bas, comme une clochette.")], prendre=False,
      description="Le filon de Pierrot est épuisé. Son grand-père disait que les cristaux chantent : il suffit de savoir où écouter.", fin="Elle chante ? La roche chante encore ?!|[joie] Alors il reste un filon ! Merci. Prends ça, je vais chercher ma pioche !")
mieux('crocaille-gaston', etapes=[chercher('lac-d-encre', 3, "Retrouver les morceaux de la ligne de Gaston au Lac d'Encre", "Un bout de ligne, mâchonné des deux côtés."), attraper('crocaille', 'lac-d-encre', "Attraper la Crocaille du Lac d'Encre")],
      fin="Te voilà, chipie ! Rends-moi mon bouchon !|[rire] Oh, elle me fait les yeux doux... Bon. On va dire qu'on est quittes.")
mieux('collection-veilleur', genre='defi', etapes=[{'type': 'especes', 'nombre': 80, 'texte': 'Avoir 80 Animones différents'}, {'type': 'especes', 'nombre': 120, 'texte': 'Avoir 120 Animones différents'}, {'type': 'especes', 'nombre': 150, 'texte': 'Avoir 150 Animones différents'}], fin="Cent cinquante... Je n'ai plus d'encre, et je n'ai jamais été aussi heureux.")
mieux('gardiens-brumefer', genre='defi', fin="Alors elles étaient vraies. Toutes les légendes étaient vraies...|Et toi, tu viens d'en devenir une."); mieux('tour-des-arenes', genre='defi', fin="[surprise] Quatorze ! Laisse-moi les regarder... Ils brillent, dis donc.|Garde-les bien. Et n'oublie jamais avec qui tu les as gagnés.")

# ------------------------------------------------------------------------------------------------ l'Archipel
mieux('maree-noire', genre='histoire')
mieux('archipel-crabes', etapes=[chercher('plage-des-marees', 4, 'Suivre les petits trous dans le sable (Plage des Marées)', "Un petit trou dans le sable... et deux yeux qui te regardent !"), attraper('crabastion', '', 'Attraper un Crabastion')], fin="[joie] Il m'a fait coucou ! Avec la GROSSE pince !|Coucou, monsieur Crabastion ! Coucou !")
mieux('archipel-noix', etapes=[objet('peche-rose', 5, 'bourg-corail', 'Trouver 5 Pêches Roses'), parler('bourg-corail', 'Pêcheur Loïc', 'Faire goûter la salade à Loïc', "Moi, goûter ? D'habitude on me demande de porter les cageots.|[joie] Mmmh ! Dis à Vaïana d'ajouter une feuille de menthe. Et de m'en garder.")], fin="Une feuille de menthe ? Il a du goût, ce Loïc !|Tiens, cuisinier en herbe. Pour tes Animones.")
mieux('archipel-perroquet', etapes=[chercher('cratere-ville', 4, 'Ramasser les plumes du perroquet, à Cratère-Ville', "Une plume rouge et verte. Il est passé par ici !"), attraper('perroquin', '', 'Attraper un Perroquin (Jungle des Îles)')], fin="[amour] Il répète déjà mon nom... « Tiki ! Tiki ! »|La maison était si silencieuse. Merci, l'enfant.")
mieux('archipel-lave', etapes=[objet('minerai-fer', 3, 'cratere-ville', 'Trouver 3 Minerais de Fer'), aller('ile-volcan', "Recueillir la chaleur de l'Île Volcan", "L'air tremble. Le petit pot de Pélé se met à rougeoyer tout seul !", lieu=True)], fin="Le fer, le feu du volcan... Écoute.|[joie] DONG ! Toute l'île l'a entendue !")
mieux('archipel-pingouins', etapes=[attraper('empingouin', '', 'Attraper un Empingouin (Banquise)'), faire('geste:saluer', 1, 'Répéter le salut du défilé devant Inuka (la roue des gestes)', 'port-banquise', pres='Gardienne Inuka')], description="Le défilé des pingouins n'a pas de chef. Il faut un Empingouin bien droit... et un salut impeccable.", fin="Un, deux ! Un, deux ! [joie] Regarde comme il marche droit !|Le défilé peut commencer. Tu seras au premier rang !")
mieux('archipel-aurore', etapes=[aller('banquise', "Attendre la nuit sur la Banquise", "Le ciel se met à onduler, vert et violet. Une aurore !|Tu fais un croquis, vite, avant qu'elle parte.", lieu=True, moment='nuit'), attraper('aurorelle', '', 'Attraper une Aurorelle (la nuit, sur la Banquise)')], fin="[surprise] Ce vert... ce violet... Je n'ai pas ces couleurs-là sur ma palette !|Une collègue peintre, Lavande, est installée à Bourg-Trèfle. Il faut absolument que je lui écrive.")
mieux('archipel-nuages', etapes=[chercher('ile-aux-nuages', 4, "Ramasser 4 morceaux de nuage sur l'Île aux Nuages", "Un bout de nuage, doux comme du coton. Il chatouille !"), attraper('nuageon', '', 'Attraper un Nuageon')], fin="[amour] Flocon ! C'est toi ? Non... mais tu lui ressembles !|Tu t'appelleras Flocon Deux. Viens, on rentre !")
mieux('archipel-phare', etapes=[aller('port-maree', 'Inspecter le vieux phare à la tombée de la nuit', "La lampe du phare est couverte de poussière et de toiles d'araignée.|Quelqu'un a gravé dessous : « La lumière revient toujours. »", lieu=True, moment='nuit'), attraper('phareau', '', 'Attraper un Phareau')], fin="« La lumière revient toujours »... C'est mon père qui a gravé ça.|[joie] Allez, Phareau. Montre-leur !")
mieux('archipel-perles', etapes=[objet('tissu-etoile', 2, 'bourg-corail', 'Trouver ou coudre 2 Tissus Étoilés'), chercher('recif-corail', 3, 'Trouver 3 perles au Récif de Corail', "Une perle toute ronde, avec la mer dedans.")], prendre=False, fin="Le tissu, les perles... Ne bouge plus, je couds.|[joie] C'est la plus belle robe que j'aie jamais faite !")
mieux('archipel-glacon', etapes=[parler('cratere-ville', 'Glacier Tom', 'Choisir un parfum pour Tom', "Avant que tout fonde, dis-moi : je lance quel nouveau parfum ?", question="Quel parfum ?", reponses=[bon('Fraise et étoiles', "Fraise et étoiles ! Tout le monde va en rêver !"), bon('Menthe des nuages', "Menthe des nuages... c'est frais, ça monte à la tête. J'adore !"), bon('Lave au chocolat', "Une glace CHAUDE ? Tu es un génie. Ou un danger. Je prends !")]), attraper('glacinelle', '', 'Attraper une Glacinelle')], fin="[joie] Mes glaces ne fondent plus ! Et le nouveau parfum fait la queue jusqu'au volcan !|Enfin, les clients. Pas le parfum.")


# ------------------------------------------------------------------------------------------------ des quêtes nouvelles
acteur('bourg-trefle', 28, 21, 'Factrice Colombe', 'yeux:petillants:4a6a8a,cheveux:queue-haute:c8783a,haut:veste:4a86c8,bas:short:2f4a7a,chaussures:baskets:f2c14e,chapeau:casquette:4a86c8,accessoire:sacoche:8a5a34', ['Le courrier, c\'est du sourire dans une enveloppe.', 'Émile trie, moi je cours !'])
quete('tournee-du-facteur', 'La tournée de Colombe', ('bourg-trefle', 'Factrice Colombe'), "Colombe s'est foulé la cheville en sautant une barrière. Il reste trois lettres dans sa sacoche, et elles sont urgentes !",
      "Aïe, aïe, aïe... Ma cheville a rencontré une barrière.|Et il me reste trois lettres urgentes à porter !", "[joie] Toutes distribuées ? Tu es plus rapide que moi !|Voilà ta paie de facteur. Et un petit quelque chose, trouvé au fond de ma sacoche.",
      [parler('bois-luciole', 'Noé', 'Porter la première lettre à Noé (Bois des Lucioles)', "Une lettre pour moi ? C'est ma grande sœur !|Elle dit qu'elle rentre pour mon anniversaire ! [joie] Merci, facteur !"),
       parler('port-bleu', 'Capitaine Yann', 'Porter la deuxième lettre au Capitaine Yann (Port-Bleu)', "Hum... « Cher Yann, reviens manger la soupe. Signé : Maman. »|[gene] Tu n'as rien lu. D'accord ?"),
       parler('moulin-tournesols', 'Meunière Margot', 'Porter la dernière lettre à Margot (Moulin des Tournesols)', "Une commande de cent galettes ?! Pour qui ? « Le Roi des Gourmands »...|[rire] C'est l'écriture de Pistache, ça !")],
      {'argent': 900, 'objets': ['super-bulle:3', 'biscuit-calin:2']}, merci="Merci ! Tiens, prends ma sacoche. Et attention aux barrières !")
acteur('bourg-trefle', 4, 21, 'Professeure Ardoise', 'yeux:grands:5a4a3a,cheveux:chignon:6b4a3a,haut:chemise-carreaux:6a8a5a,bas:jupe-plissee:4a5a7a,chaussures:babies:6b4426,accessoire:lunettes:2b2236', ['Une question par jour, c\'est la santé de la tête !'])
quete('ecole-des-dresseurs', "L'école des dresseurs", ('bourg-trefle', 'Professeure Ardoise'), "La professeure Ardoise fait passer le petit diplôme des dresseurs : trois questions sur les types, puis un vrai combat.",
      "Bonjour ! Je fais passer le petit diplôme des dresseurs.|Trois questions, un combat, et un joli papier à accrocher au mur.", "Reçu avec félicitations ! Voilà ton diplôme, et de quoi fêter ça.|La suite, c'est sur la route qu'on l'apprend.",
      [parler('bourg-trefle', 'Professeure Ardoise', 'Première question : la flamme', "Question une. Un Animone Flamme te barre la route.", question="Qui envoies-tu ?", reponses=[non('Un Feuille', "Oh là, il va finir en tisane ! Réfléchis encore."), bon('Un Onde', "Bien sûr ! L'eau éteint le feu."), non('Un Givre', "Il va fondre comme un sorbet... Essaie encore.")]),
       parler('bourg-trefle', 'Professeure Ardoise', "Deuxième question : l'orage", "Question deux. Un Animone Brise tourne au-dessus de ta tête.", question="Qui envoies-tu ?", reponses=[bon('Un Étincelle', "Voilà ! Rien de tel qu'un petit éclair pour faire descendre un oiseau."), non('Un Feuille', "Les oiseaux adorent les feuilles. Pour leur nid. Recommence !"), non('Un Insecte', "Insecte ? Ce n'est pas un type, petit malin !")]),
       parler('bourg-trefle', 'Professeure Ardoise', 'Troisième question : le cœur', "Dernière question, la plus importante. Ton Animone vient de perdre un combat.", question="Que fais-tu ?", reponses=[non('Je le gronde', "[triste] Je préfère ne pas avoir entendu. Réfléchis avec ton cœur."), bon('Je le câline', "[joie] C'est la seule réponse qui compte vraiment."), non('Je le laisse', "Laisser un ami ? Jamais. Essaie encore.")]),
       parler('bourg-trefle', 'Professeure Ardoise', 'Le combat du diplôme', "Très bien. Passons à la pratique. En garde !", equipe='pioupette:6, champichou:6, braisou:7', argent=250)],
      {'argent': 300, 'objets': ['bulle:5', 'bonbon-calin:3'], 'drapeaux': ['titre:Petit diplômé']}, question="Tu veux passer le diplôme ?", oui='Oui, je suis prêt !', merci="Parfait. Assieds-toi. Enfin, reste debout. Reviens me parler et on commence !")
acteur('port-bleu', 13, 12, 'Reporter Plumette', 'yeux:petillants:3a5a3a,cheveux:carre:d87a4a,haut:blouson-aventure:c8a05a,bas:pantalon:5a4a3a,chaussures:bottes:6b4426,chapeau:explorateur:e0c890,accessoire:sac-a-dos:8a5a34', ['« La Gazette du Trèfle », le journal qui a du flair !'])
quete('grand-reportage', 'Le grand reportage', ('port-bleu', 'Reporter Plumette'), "Plumette prépare un numéro spécial de la Gazette du Trèfle : « Les plus beaux endroits de la Vallée ». Il lui manque trois photos.",
      "Catastrophe ! Le numéro spécial sort demain, et mon appareil est tombé à l'eau !|Il me faut trois photos : la Plage des Coquillages, les Tournesols, et le Jardin Zen.", "[surprise] Mais... ces photos sont meilleures que les miennes !|La première page est pour toi. Et ta paie de photographe aussi.",
      [faire('photo', 1, 'Prendre une photo à la Plage des Coquillages', 'plage-coquillages'), faire('photo', 1, 'Prendre une photo aux Champs de Tournesols', 'champs-tournesols'), faire('photo', 1, 'Prendre une photo au Jardin Zen', 'jardin-zen')],
      {'argent': 1500, 'objets': ['hyper-bulle:2'], 'drapeaux': ['titre:Œil de la Gazette']})
quete('recette-perdue', 'La recette perdue', ('bourg-trefle', 'Mamie Rose'), "Mamie Rose cherche la recette du Festin du Village, que sa propre grand-mère préparait. Trois personnes en connaissent un morceau chacune.",
      "Tu sais, ma tarte, ce n'était rien. Ma grand-mère, elle, faisait le Festin du Village.|La recette est perdue... Mais trois de ses amis en connaissaient chacun un bout.", "[pleure] C'est elle... C'est exactement son écriture, son odeur, tout.|[joie] Ce soir, on met une assiette de plus. La tienne.",
      [parler('chalet-lina', 'Papi Sven', 'Demander à Papi Sven (Village des Neiges)', "Le Festin ! J'en rêve encore. Ma part du secret : « Des légumes qui ont vu la neige. »"),
       parler('pagode-sakura', 'Moine Daï', 'Demander au moine Daï (Village Sakura)', "Nous l'avions cuisiné ici, sous les cerisiers. « Du riz lavé sept fois », disait-elle."),
       parler('dunebourg', 'Conteuse Shéhérazade', 'Demander à Shéhérazade (Dunebourg)', "Ah, cette histoire-là, je la raconte en dernier. « Et une pincée de rire, au moment de servir. »"),
       faire('cuisiner', 2, "S'entraîner : cuisiner 2 plats")],
      {'argent': 2000, 'objets': ['festin-village:2'], 'drapeaux': ['recette:festin-village']}, apres='tarte-mamie', si='visite:dunebourg')
quete('nuit-au-phare', 'Une nuit au phare', ('phare-port-bleu', 'Gardien Marius'), "Depuis quelques nuits, Marius entend quelqu'un pleurer près du phare. Mais quand il descend, il n'y a personne...",
      "Dis... Tu crois aux fantômes, toi ?|Chaque nuit, j'entends pleurer sur la Côte du Phare. Et le matin, plus rien. Que des traces mouillées.", "Un petit marin perdu, et sa lanterne retrouvée...|[joie] Je laisserai la lampe tourner deux fois plus fort, les nuits de brume. Pour lui.",
      [aller('cote-du-phare', 'Écouter, la nuit, sur la Côte du Phare', "Un tout petit sanglot, porté par le vent...|« Ma lanterne... Où est ma lanterne ? »", lieu=True, moment='nuit'),
       chercher('cote-du-phare', 4, 'Retrouver les morceaux de la lanterne', "Un morceau de vieille lanterne, encore tiède.", modele='bout-de-lanterne'),
       parler('cote-du-phare', 'Petit Fantôme', 'Rendre la lanterne au petit fantôme, la nuit', "[surprise] Ma lanterne ! Tu l'as réparée ?|Je voulais juste rentrer à la maison... Maintenant, je vois le chemin.|[joie] Merci, toi qui n'as pas eu peur.")],
      {'argent': 1200, 'objets': ['luciole-doree:1', 'super-soin:2'], 'drapeaux': ['titre:Ami des fantômes']}, si='phare-rallume')
acteur('cote-du-phare', 18, 12, 'Petit Fantôme', 'peau::dfe8f6,yeux:grands:7a9ac8,cheveux:boucles:cfdcf0,haut:cape-nuit:c8d8f0,bas:pantalon:b8c8e4,chaussures:babies:a8b8d8,taille:80', ['Hou... hou... snif.'], si='etape:nuit-au-phare:1 & !etape:nuit-au-phare:2')
acteur('village-sakura', 10, 12, 'Violoniste Archet', 'yeux:grands:4a3a5a,cheveux:vagues:3a2a3a,haut:champion:8a4a6a,bas:pantalon:3a2a3a,chaussures:babies:2b2236,accessoire:papillon:f2c14e', ['La musique est partout. Il suffit de se taire pour l\'entendre.'])
quete('melodie-envolee', 'La mélodie envolée', ('village-sakura', 'Violoniste Archet'), "Archet compose une chanson pour la Vallée, mais les notes se sont envolées de sa partition ! Elles se sont posées là où la musique leur plaisait.",
      "[triste] Un coup de vent, et pfuit ! Toutes mes notes se sont envolées de la partition.|Elles se posent là où ça chante : dans les bambous, au bord de l'eau, dans la neige...", "Do, mi, sol... Oui. OUI ! Écoute !|[joie] C'est la chanson de la Vallée. Et elle a un peu le bruit de tes pas.",
      [chercher('foret-de-bambous', 4, 'Rattraper 4 notes dans la Forêt de Bambous', "Une note verte ! Elle fait « ting » quand on la touche.", modele='note-de-musique'), chercher('lac-miroir', 3, 'Rattraper 3 notes au Lac Miroir', "Une note bleue ! Elle fait « plic ».", modele='note-de-musique'),
       chercher('col-des-neiges', 3, 'Rattraper 3 notes au Col des Neiges', "Une note blanche ! Elle fait « chhht ».", modele='note-de-musique'), faire('geste:danser', 1, 'Danser sur la chanson, devant Archet', 'village-sakura', pres='Violoniste Archet')],
      {'argent': 2200, 'objets': ['etoile-reveil:3', 'fil-soie:2'], 'drapeaux': ['titre:Chasseur de notes']})
acteur('village-des-neiges', 11, 13, 'Maître Pantoufle', 'yeux:endormis:4a4a5a,cheveux:rase:e8e8f0,barbe:barbe-longue:f0f0f6,haut:sweat:a85a5a,bas:pantalon:5a5a7a,chaussures:bottes-fourrees:c86a5a', ['Le vrai champion est celui qui a les pieds au chaud.'])
quete('defi-pantoufle', 'Le défi des pantoufles', ('village-des-neiges', 'Maître Pantoufle'), "Maître Pantoufle a gagné mille combats sans jamais quitter ses chaussons. Il cherche un élève digne de les porter.",
      "Mille combats, et pas un seul rhume. Tu sais pourquoi ? Les chaussons.|Je cherche un élève. Prouve-moi que tu as du souffle.", "Voilà. Tu as compris : on gagne mieux quand on est bien chez soi.|Prends ceci. Et mets des chaussettes.",
      [faire('vaincre', 5, 'Battre 5 Animones sauvages'), faire('dresseur', 3, 'Battre 3 dresseurs'), faire('calin', 2, 'Faire 2 câlins à ses Animones'), parler('village-des-neiges', 'Maître Pantoufle', 'Affronter Maître Pantoufle', "Tu sens le chocolat chaud et la victoire. C'est bon signe.|En garde, petit chausson !", equipe='nevelou:33, moufflor:34, ourneige:35', argent=2500)],
      {'argent': 3000, 'objets': ['bonbon-dore:2', 'ceinture-tenace:1'], 'drapeaux': ['titre:Champion en chaussons']}, genre='defi')
acteur('cite-engrenage', 11, 12, 'Sonneuse Airain', 'yeux:grands-cils:5a6a4a,cheveux:queue:a85a3a,haut:salopette:6a7a8a,bas:pantalon:4a5a6a,chaussures:bottes:3a3a4a,accessoire:lunettes:c8a05a', ['Une ville sans cloche, c\'est une ville sans cœur.'])
quete('cloche-felee', 'La cloche fêlée', ('cite-engrenage', 'Sonneuse Airain'), "La grande cloche de Cité-Engrenage s'est fêlée le jour où la brume est arrivée. Pour la refondre, il faut retrouver ses éclats, un bon feu et une bonne note.",
      "Dong... crac. Voilà ce qu'elle fait, ma cloche, depuis la brume.|Je peux la refondre. Mais ses éclats ont roulé jusque sur la Voie Ferrée !", "Attention... trois, deux, un...|[joie] DOOONG ! Tu as senti ? Même les engrenages ont souri !",
      [chercher('voie-ferree', 5, 'Retrouver 5 éclats de cloche sur la Voie Ferrée', "Un éclat de bronze. Il tinte encore un peu."), parler('fumebourg', 'Apprenti Tibo', 'Faire refondre la cloche par Tibo (Fumebourg)', "Une CLOCHE ? Une vraie ? [surprise] Oh là là, il va falloir le grand soufflet !|Pousse avec moi... encore... encore... Voilà ! Elle est aussi lisse qu'un œuf."),
       parler('bourg-lanterne', 'Allumeuse Lumi', 'Demander la bonne note à Lumi (Bourg-Lanterne)', "La note de la vieille cloche ? Ma grand-mère la fredonnait en allumant les lanternes.|« Mmmmh... » C'est un la. Un la très doux.")],
      {'argent': 4500, 'objets': ['lingot-cuivre:2', 'hyper-bulle:3'], 'drapeaux': ['titre:Grande oreille']})
acteur('hautebrume', 11, 12, 'Astronome Céphée', 'yeux:ronds:3a4a8a,cheveux:milongs:e0e0f0,barbe:bouc:e0e0f0,haut:cape-nuit:2f3a6a,bas:pantalon:2a2f4a,chaussures:bottes:3a3a5a,chapeau:haut-de-forme:2f3a6a', ['La nuit, le ciel nous raconte des histoires très vieilles.'])
quete('etoiles-tombees', 'Les étoiles tombées', ('hautebrume', 'Astronome Céphée'), "Trois étoiles sont tombées sur Brumefer la même nuit. Céphée voudrait les rendre au ciel avant qu'elles s'éteignent.",
      "Tu as vu ? Il manque trois étoiles, là, juste au-dessus du toit.|Elles sont tombées sur Brumefer. Il faut les ramasser la nuit, quand elles brillent encore !", "Ouvre les mains... Doucement...|[surprise] Oh ! Les voilà qui remontent. Bonne nuit, petites.|Le ciel te doit une fière chandelle.",
      [chercher('falaises-du-corbeau', 1, "Trouver l'étoile des Falaises du Corbeau, la nuit", "Une étoile ! Elle est tiède et elle ronronne.", moment='nuit', modele='etoile-tombee'), chercher('plaines-de-cendre', 1, "Trouver l'étoile des Plaines de Cendre, la nuit", "La deuxième étoile ! Elle éternue un peu de cendre.", moment='nuit', modele='etoile-tombee'),
       chercher('etang-des-lanternes', 1, "Trouver l'étoile de l'Étang des Lanternes, la nuit", "La dernière étoile ! Elle se croyait un reflet.", moment='nuit', modele='etoile-tombee')],
      {'argent': 6000, 'objets': ['etoile-reveil:5', 'bulle-etoile:3'], 'drapeaux': ['titre:Décrocheur d\'étoiles']})
acteur('port-maree', 12, 12, 'Petite Naïa', 'yeux:grands:2f8a8a,cheveux:couettes:3a2a1a,haut:mariniere:4a9ac8,bas:short:f2e0c0,chaussures:sandales:c8a05a,chapeau:couronne-fleurs:ff9fb8,taille:85', ['La mer, c\'est une très grande boîte aux lettres.'])
quete('bouteille-a-la-mer', 'La bouteille à la mer', ('port-maree', 'Petite Naïa'), "Naïa a trouvé une bouteille avec un message d'un autre enfant, quelque part dans l'Archipel. Qui lui a écrit ?",
      "J'ai trouvé une bouteille ! Avec un message dedans !|« Je m'appelle O... et je suis tout seul sur mon île. » La fin est effacée ! Il faut le retrouver !", "Il s'appelle Oan ? Et il aime aussi les coquillages ?!|[joie] Je vais lui écrire tous les jours ! TOUS LES JOURS !",
      [chercher('plage-des-marees', 2, 'Chercher d\'autres bouteilles à la Plage des Marées', "Une autre bouteille !", modele='bouteille-message', textes=["« Aujourd'hui, j'ai compté 212 palmiers. »", "« De chez moi, on voit le lagon tout bleu. »"]),
       chercher('lagon-turquoise', 2, 'Suivre les bouteilles jusqu\'au Lagon Turquoise', "Encore une bouteille !", modele='bouteille-message', textes=["« Le chemin des palmiers mène chez moi. »", "« J'aimerais bien avoir un ami. »"]),
       parler('sentier-des-palmiers', 'Petit Oan', 'Trouver celui qui écrit (Sentier des Palmiers)', "[surprise] Tu as... tu as lu mes lettres ?|Je croyais que la mer les mangeait. Quelqu'un veut être mon ami ? Pour de vrai ?|[joie] Dis-lui que je m'appelle Oan ! Et que j'arrive avec le prochain bateau !")],
      {'argent': 5000, 'objets': ['perle-sirene:1', 'etoile-de-mer:2', 'coquille-nacre:1'], 'drapeaux': ['titre:Facteur des mers']})
acteur('sentier-des-palmiers', 13, 11, 'Petit Oan', 'yeux:petits:5a3a2a,cheveux:bataille:2a1a12,haut:tshirt:ffb25c,bas:short:4a8a7a,chaussures:sandales:8a5a34,taille:84', ['Un, deux, trois palmiers...'], si='quete:bouteille-a-la-mer')
acteur('port-maree', 13, 13, 'Petit Oan', 'yeux:petits:5a3a2a,cheveux:bataille:2a1a12,haut:tshirt:ffb25c,bas:short:4a8a7a,chaussures:sandales:8a5a34,taille:84', ['Naïa m\'a montré sa cabane. On a déjà 47 coquillages !'], si='quete:bouteille-a-la-mer:finie')
quete('tour-du-monde', 'Le grand tour', ('port-maree', 'Capitaine Ondine'), "Capitaine Ondine parie qu'aucun dresseur n'a vu les quatre bouts du monde. À toi de lui prouver le contraire, photo à l'appui !",
      "J'ai fait trois fois le tour du monde. Et toi, moussaillon ?|Quatre photos, aux quatre bouts du monde. Si tu y arrives, je t'offre ma boussole de cœur !", "[surprise] Le nord, le sud, l'est, l'ouest... et même le ciel !|Chapeau bas. Tu n'es plus un moussaillon.",
      [faire('photo', 1, 'Une photo au Château des Nuages', 'chateau-des-nuages'), faire('photo', 1, 'Une photo au Volcan Braise', 'volcan-braise'), faire('photo', 1, 'Une photo à la Citadelle de Brume', 'citadelle-de-brume'), faire('photo', 1, "Une photo à l'Île aux Nuages", 'ile-aux-nuages')],
      {'argent': 9000, 'objets': ['hyper-bulle:5', 'bonbon-dore:2'], 'drapeaux': ['titre:Tour du monde']}, genre='defi')

CHAPITRES = [
    {'id': 'vallee', 'quete': 'eclat-brume', 'numero': 'Chapitre 1', 'titre': 'Les Éclats de Brume', 'texte': ["Les Rouages ont quitté la Vallée, et le ciel de Bourg-Trèfle est redevenu bleu.", "Mais de l'autre côté de la mer, quelque chose gronde sous une brume de fer..."], 'suite': 'La suite : le bateau du Capitaine Yann, vers Brumefer.'},
    {'id': 'brumefer', 'quete': 'coeur-brume', 'numero': 'Chapitre 2', 'titre': 'Le Cœur de Brume', 'texte': ["La brume s'est levée sur Brumefer. Pour la première fois depuis des années, on y voit les étoiles.", "Au sommet de la Citadelle, un grand cœur bat doucement. Il n'a plus peur."], 'suite': "La suite : l'Archipel des Marées, au bout de la mer."},
    {'id': 'archipel', 'quete': 'maree-noire', 'numero': 'Chapitre 3', 'titre': 'La Marée Noire', 'texte': ["La mer est redescendue, et les plages de l'Archipel sont pleines de rires.", "Tout au fond, Maréon veille de nouveau sur les marées."], 'suite': 'La suite : il reste des quêtes dans le carnet, onglet « À découvrir ».'},
]
REGLAGES = {'suivi': True}


def ecrire(ajoute=None):
    """ajoute : le contenu d'un autre outil (tools/aquarelle3d.py) : {'quetes', 'acteurs', 'chapitres', … }"""
    p = os.path.join(C, 'quetes3d.json'); j = lire_json(p) if os.path.exists(p) else {}; tout = '--tout' in sys.argv
    # qui donne chaque quête d'Animone 2D : relevé dans les répliques des cartes
    base = {q['id'] for q in lire_json(os.path.join(C, 'quetes.json'))['quetes']}; don = {}
    for f in sorted(glob.glob(os.path.join(C, 'cartes', '*.json'))):
        n = os.path.basename(f)[:-5]; c = json.load(open(f, encoding='utf-8'))
        if not isinstance(c, dict) or n.endswith('-fete'): continue
        for h in c.get('habitants', []):
            for r in h.get('repliques') or []:
                si = r.get('si') or {}
                if si.get('type') == 'quete' and si.get('etat') in ('nouvelle', 'prete') and h.get('nom'): don.setdefault(si['quete'], {'carte': n, 'qui': h['nom']})
    am = j.get('ameliorations', {}) if not tout else {}
    for i in lire_json(os.path.join(C, 'quetes.json'))['quetes']:
        a = {**({'donneur': don[i['id']]} if i['id'] in don else {}), 'genre': 'habitant', **AMELIORE.get(i['id'], {})}
        if i['id'] not in am: am[i['id']] = a
        elif i['id'] in don: am[i['id']].setdefault('donneur', don[i['id']])
    for i in AMELIORE: assert i in base, i
    def fusion(cle, neuf, id):
        l = [] if tout and ajoute is None else j.get(cle, []); vus = {id(x) for x in l}
        if tout: vus2 = {id(x) for x in neuf}; l = [x for x in l if id(x) not in vus2]; vus = set()
        return l + [x for x in neuf if id(x) not in vus]
    a = ajoute or {}
    s = {'_aide': "Les quêtes de la 3D (source/quetes3d.h ; atelier → Quêtes 3D) : « quetes » nouvelles, « ameliorations » posées par-dessus celles d'Animone 2D (quetes.json), « acteurs » ajoutés aux cartes, « acces », « chapitres », « couleurs », « niveaux ». Écrit au départ par tools/quetes3d.py et tools/aquarelle3d.py.",
         'reglages': j.get('reglages', REGLAGES), 'chapitres': fusion('chapitres', CHAPITRES + a.get('chapitres', []), lambda x: x['id']),
         'quetes': fusion('quetes', NOUVELLES + a.get('quetes', []), lambda x: x['id']), 'ameliorations': am,
         'acteurs': fusion('acteurs', ACTEURS + a.get('acteurs', []), lambda x: (x['carte'], x['nom'], x.get('si', ''))),
         'acces': fusion('acces', a.get('acces', []), lambda x: (x['carte'], x['vers']))}
    for k in ('couleurs', 'niveaux'):
        v = j.get(k) if not (tout and k in a) else None
        if v or k in a: s[k] = v or a[k]
    ecrire_json(p, s); verifier(s)
    print(f"quetes3d.json : {len(s['quetes'])} quêtes nouvelles, {sum('etapes' in x for x in am.values())} quêtes refaites, {len(s['acteurs'])} acteurs")


def verifier(s):
    """les cartes, objets, Animones et habitants cités existent"""
    cartes = {os.path.basename(f)[:-5]: json.load(open(f, encoding='utf-8')) for f in glob.glob(os.path.join(C, 'cartes', '*.json'))}
    ob = {o['id'] for o in lire_json(os.path.join(C, 'objets.json'))['objets']}; es = {os.path.basename(f)[:-5] for f in glob.glob(os.path.join(C, 'animones', '*.json'))}
    de = {d['nom'] for d in lire_json(os.path.join(C, 'decors3d.json'))['decors']}; va = {v['id'] for v in lire_json(os.path.join(C, 'variantes_rares.json'))['variantes']}; mal = []
    gens = {(c, h.get('nom')) for c, j in cartes.items() if isinstance(j, dict) for h in j.get('habitants', [])} | {(a['carte'], a['nom']) for a in s['acteurs']}
    def don(x, ou):
        if x.split(':')[0] not in ob: mal.append(f'{ou} : objet « {x} »')
    def texte(t, ou):
        for l in t.split('|'):
            if len(l.encode()) > 195: mal.append(f'{ou} : ligne trop longue « {l[:50]}… »')
    for a in s['acteurs']:
        if a['carte'] not in cartes: mal.append(f"acteur {a['nom']} : carte {a['carte']}")
        for t in a.get('texte', []): texte(t, a['nom'])
    for q in s['quetes'] + [{'id': k, **v} for k, v in s['ameliorations'].items()]:
        i = q['id']; d = q.get('donneur'); r = q.get('recompense', {})
        if len(i) > 28: mal.append(f'{i} : id trop long')
        if d and (d['carte'], d['qui']) not in gens: mal.append(f'{i} : donneur {d}')
        for k in ('debut', 'fin', 'attente', 'merci'): texte(q.get(k, ''), i)
        if len(q.get('description', '').encode()) > 415: mal.append(f'{i} : description trop longue')
        for o in r.get('objets', []) + ([r['objet']] if r.get('objet') else []): don(o, i)
        for n, e in enumerate(q.get('etapes', [])):
            ou = f'{i} étape {n + 1}'; texte(e.get('dit', ''), ou); texte(e.get('texte', ''), ou)
            if len(e.get('texte', '').encode()) > 155: mal.append(f'{ou} : texte trop long')
            if e.get('carte') and e['carte'] not in cartes: mal.append(f"{ou} : carte {e['carte']}")
            if e['type'] == 'parler' and (e['carte'], e['qui']) not in gens: mal.append(f"{ou} : {e['qui']} n'est pas à {e['carte']}")
            if e['type'] == 'objet': don(e['objet'], ou)
            for k in ('donne', 'prendre'):
                if isinstance(e.get(k), str): don(e[k], ou)
            for x in [e.get('espece')] + [p.split(':')[0].strip() for p in e.get('equipe', '').split(',') if p]:
                if x and x not in es: mal.append(f'{ou} : Animone {x}')
            if e.get('variante') and e['variante'] not in va | {'toutes'}: mal.append(f"{ou} : variante {e['variante']}")
            if e.get('modele') and e['modele'] not in de: mal.append(f"{ou} : modèle {e['modele']}")
    for m in mal: print('  À VOIR', m)
    return mal


if __name__ == '__main__': ecrire()
