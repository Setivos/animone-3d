/* icones_objets.js — les icônes du jeu (demande de steve, 2026-12-23) : écrit contenu/icones3d.json (une recette par objet et par
   bouton du menu) et les PNG de contenu/icones/, dessinés par serveur/icones3d.js dans Chromium (Playwright).
     node tools/icones_objets.js            les objets qui n'ont pas encore leur recette ou leur PNG (à relancer quand on ajoute des objets)
     node tools/icones_objets.js tout       refait tous les PNG (après un changement des formes)
     node tools/icones_objets.js table      remet aussi les recettes de la table ci-dessous (efface les changements faits dans l'atelier)
     node tools/icones_objets.js planche <fichier.png>   toutes les icônes sur une image, pour regarder
   Un objet absent de la table reçoit une recette devinée d'après son nom (icDeviner). Les meubles n'en ont pas besoin :
   le jeu dessine leur icône depuis leur modèle 3D (source/icones.h). */
'use strict';
const fs = require('fs'), path = require('path');
const RAC = path.join(__dirname, '..'), CONT = path.join(RAC, 'contenu'), DOS = path.join(CONT, 'icones'), FICH = path.join(CONT, 'icones3d.json');
const { icSVG, icLire, icDeviner, IC_TYPES } = require(path.join(RAC, 'serveur', 'icones3d.js'));
const TAILLE = 160;

/* « forme c1 c2 c3 [v] [deco d1 d2] » */
const OBJETS = `
bulle: bulle #ffb3c8 #ffffff - coeur #ff8fb0
super-bulle: bulle #7aa8ff #ffffff - etoile #ffe28a
hyper-bulle: bulle #6a62b0 #ffffff - couronne #ffd06b #ff8f8f
bulle-onde: bulle #6fb8f5 - - goutte #4a9ae8
bulle-flamme: bulle #ff8a4a - - braise #ff6a3a #ffd35c
bulle-feuille: bulle #7fd06a - - feuille #5fb04a
bulle-brise: bulle #bfe6ff - - vent #8ac8ee
bulle-caillou: bulle #c9b08a - - caillou #a08a6a
bulle-etincelle: bulle #ffd84a - - etincelle #ffb81f
bulle-douceur: bulle #ffb3d1 - - noeud #ff8fb8
bulle-metal: bulle #a8b2c2 - - engrenage #8a96a8 #ffffff
bulle-ombre: bulle #6a5a8a - - patte #5a4a7a
bulle-lune: bulle #5a4a8a - - lune #ffe28a #ffffff
bulle-pluie: bulle #5aa8ff - - goutte #8fd0ff
bulle-rapide: bulle #ffd23f - - chaussure #ff8f5c #fff0d6
bulle-niveau: bulle #ff9a3f - - badge #ff8f5c #fff0d6
bulle-sombre: bulle #4a3a6a - - papillon #8a6ac0 #ffe28a
bulle-luxe: bulle #4a4448 - - gemme #ffd06b
bulle-soin: bulle #ff9ad0 - - coeur #ff5c8a
bulle-givre: bulle #8fd8f0 - - flocon #ffffff
bulle-lumiere: bulle #ffe27a - - soleil #ffc23f
bulle-filet: bulle #4ac0a0 - - filet #4ac0a0
bulle-plomb: bulle #8a8a96 - - lingot #8a8a96
bulle-etoile: bulle #ffd86b - - etoile #ff9a5c
bulle-maitre: bulle #c9a0ff - - couronne #ffd06b #ff7da0
baie-douce: baies #f0707a #7fb85e
grande-baie: baies #7a7ad8 #7fb85e
baie-tonique: baies #ffb03f #7fb85e
baie-secours: baies #ff8fb8 #7fb85e
bonbon-calin: bonbon #ff9ac0 #ffd06b v
nectar: flacon #ffc24a #e8746a - fleur #ff9ac0 #ffe28a
super-soin: flacon #ff9a6b #e8505e - coeur #e8505e
soin-max: flacon #9a8af0 #ffd06b - etoile #ffd06b
remede-total: fiole #8fd8a8 - - trefle #5fb07a
tisane-chaude: tasse #c98a4e - #ffc9b0 v
etoile-reveil: etoile #ffd83f v
rappel-max: etoile #ff9ac8 v
bonbon-dore: bonbon #ffd23f #ffb03f v
repulsif: flacon #a9d59a #6f9a5c - croix #6f9a5c
plume-retour: plume #8fd0ff #fff6ea
pierre-soleil: gemmeronde #ffa63f
cle-doree: cle #ffcf3f #e8505e
cle-rouillee: cle #c07a4e #8a5a3a
biscuit-calin: biscuit #eab56c #ff8fb8 v
brosse-douce: brosse #ffb3c8 #fff0d6
graine-grande-baie: sachet #c9d0f0 - - baies #7a7ad8 #7fb85e
graine-calin: sachet #ffd0e0 - - fleur #ff9ac0 #ffe28a
graine-biscuit: sachet #f3dca0 - - ble #f0c04a #e8746a
graine-coton: sachet #dfe8f0 - - coton #ffffff #8fc46a
graine-the: sachet #c9e2a4 - - feuilles #6fb85a
coton: coton #fffdf6 #8fc46a v
tomate: tomate #f0604a #7fb85e v
carotte: carotte #ff9a3f #7fb85e
citrouille: citrouille #ff9a3f #7fb85e v
fraise: fraise #f05a64 #7fb85e v
pomme-de-terre: patate #e0b87c v
riz: riz #fffdf4 - #d99a5c v
champignon: champignon #f0706a #fff0d6 v
chou-givre: chou #9ad8e8 v
mais: mais #ffd23f #7fb85e v
feuille-the: feuilles #7fc06a
piment: piment #f0504a #7fb85e
pasteque: pasteque #ff6b6b #7fc46a v
ferraille: engrenage #b0a8a4 #8a7a72
eclat-cristal: cristal #a6d8f0 #c9b8a8
laine-douce: laine #fffaf0 v
miel-dore: potmiel #ffc24a
plume-legere: plume #fff6ea #ffd0a8
perle-nacree: perle #fff6fa #f3b6c8
oeuf-moelleux: oeuf #fff0dc v
fil-soie: bobine #fff0f6 #d9a86c
braise-vive: braise #ff7a3f #ffdc6b
eclat-energie: etincelle #ffd83f
pollen-fleuri: marguerite #fff6ea #ffc83f #7fb85e
goutte-rosee: goutte #8fd8f0 v
tige-bambou: bambou #a8d06a #7fb85e
sable-dore: tas #f3d08a #ffe28a
poudre-ombre: tas #7a6a9a #c9a0ff
minerai-fer: minerai #d8dfe6 #a08c84
minerai-cuivre: minerai #e88a4e #a08c84
minerai-argent: minerai #e8f0fa #8c98a8
minerai-or: minerai #ffd23f #a08c84
cristal-givre: cristal #bfeaff #e8f6ff
eclat-solaire: cristal #ffc23f #e8b87a
charbon: caillou #5a5260
quartz-brut: cristal #f6dcea #c9b8a8
bois: buches #a5703f #f0cf9a
bois-dur: buches #6f4630 #d9a068
resine: goutte #f0a03f
pierre: caillou #b8b2ac v
argile: caillou #d0805c
fleur-des-champs: fleur #a9b8ff #ffd83f #7fb85e
tulipe-rose: tulipe #ff8fb0 - #7fb85e
lavande: lavande #b89af0 #ffe0a8 #7fa86a
planche: planches #d9a468
brique: briques #e08a68
verre: verre #c0e8f0
lingot-cuivre: lingot #e8935c
lingot-fer: lingot #c0ccd8
lingot-or: lingot #ffd03f
farine: sacpoudre #fff3dc #d9a86c - ble #f0c04a #e8746a
beurre: beurre #ffe07a #fff6ea v
fromage: fromage #ffd35c v
pelote-laine: pelote #ffa0b8
tissu-coton: tissu #fff0dc - - coton #ffffff #8fc46a
tissu-velours: tissu #b04a6a
tissu-etoile: tissu #6a72c8 - - etoile #ffe28a
pomme-doree: pomme #ffcf3f #7fb85e v
poire-lune: poire #c9d8ff #8fb8c8 v
peche-rose: peche #ffb0a0 #7fb85e v
cerise-givree: cerises #e86a9a #9ad8d8
grelot-partage: grelot #ffd06b #ff8f8f
billet-bateau: billet #a6d8f0 #ff8f6b - coquille #ffe0c0
billet-archipel: billet #ffc9a0 #4a9ae8 - etoilemer #ff9a7a #ffe28a
lettre: lettre #fff0d6 #e8505e
boussole: boussole #ffd06b #e8505e
ticket-fete: billet #ffb3d0 #ffd06b - manette #9a8af0 #ff8f8f
oeuf-peint: oeuf #ffb0c8 #ffd86b - - v
bonbon-citrouille: citrouille #ff9a42 #6db27a - bonbon #b89ae0 #ffe0a0 v
petit-paquet: cadeau #e0525a #fff0d6
eclat-etoile: etoile #ffd84a - - - v
coeur-sucre: coeur #ff8fb0 - - - v
pioche: pioche #b8c6d4 #b9814e
perle-marees: perle #7ac8f0 #ffd9a0
ambre: ambre #ffa62f
papillon-azur: papillon #6fb8f5 #fff0a8
papillon-givre: papillon #d0f0ff #8fc8f0
phalene-lune: papillon #b8a8e8 #ffe28a
coccinelle-sept: coccinelle #f0504a
luciole-doree: luciole #8a6a54 #ffe04a
libellule-saphir: libellule #4a78e0 #c8e8ff
scarabee-arc: scarabee #6ad0b8 #c080e8
scarabee-etoile: scarabee #5a62c0 #ffd86b
grillon-chanteur: grillon #b98a5c
sauterelle-menthe: grillon #8fe0b0
abeille-velours: abeille #ffc83f
mante-feuille: mante #8fd06a
quartz-rose: gemmeronde #ffb3d0
amethyste: gemmegoutte #a87ae8
citrine: gemmecarree #ffd84a
emeraude: gemmecarree #4ac88a
saphir: gemme #4a88e8
rubis: gemmeronde #e8405a
opale-arc: gemmegoutte #c8f0e8
pierre-de-lune: gemmeronde #dfe6ff
obsidienne: gemme #4a4458
diamant-etoile: gemme #d8f4ff
coquille-rose: coquille #ffb0c0
coquille-nacre: coquille #f0ecff
conque-sable: conque #f3d0a0 #ffb8a0
bigorneau-bleu: spirale #7ab0f0
nautile-dore: spirale #ffcf5c
etoile-de-mer: etoilemer #ff9a6b #ffe0b0 v
oursin-doux: oursin #a07ad8 v
perle-sirene: perle #ffd0f0 #8fd8d0 v
ammonite: ammonite #b8a898 #f0dcc0
feuille-fossile: fossile #c0b09c - - feuille #8a7a68
coquille-fossile: fossile #c8b8a0 - - coquille #a08c78
plume-pierre: fossile #a8a4b0 - - plume #d8d4e0 #ffffff
dent-ancienne: dent #fff3dc #c9a888
empreinte-pas: empreinte #c8b49c #8a7260
ambre-insecte: ambre #ffa62f - - scarabee #6a4030 #8a5a3a
crane-ancien: crane #fff3dc #d9c0a0
edelweiss: marguerite #fffdf6 #ffe07a #a8c088
trefle-quatre: trefle #6ac86a
lotus-blanc: lotus #fffaf6 #ffd06b #7fc08a
rose-des-vents: rose #8ac8f0 - #7fb85e
clochette-bleue: clochette #8aa0f0 #ffe28a #7fb85e
orchidee-nuit: fleur #8a5ac8 #ffd0f0 #6a8a6a
fleur-de-givre: flocon #bfeaff
mini-tournesol: tournesol #ffcf3f #a5703f #7fb85e v
jeton-exploit: jeton #ffcf3f #e8505e
bandeau-force: bandeau #f0605a #ffd06b
carapace-dure: carapace #8fc88a #ffe0a8
plume-vive: plume #ffb03f #f0605a
grelot-chance: grelot #ffd83f #7fc88a
miettes: miettes #eab56c #8a5a3a
trefle-remede: trefle #8ad8a0 v
ceinture-tenace: ceinture #6a5a78 #ffd06b
lunettes-savant: lunettes #b9814e #d0ecff
noeud-tendresse: noeud #ff8fb8
amulette-douceur: amulette #ffb3d1 #ffd06b - noeud #ff7dae
amulette-feuille: amulette #a8e08a #ffd06b - feuille #5fb04a
amulette-flamme: amulette #ffb07a #ffd06b - braise #ff6a3a #ffd35c
amulette-onde: amulette #9ad0ff #ffd06b - goutte #4a9ae8
amulette-brise: amulette #d8f0ff #ffd06b - vent #8ac8ee
amulette-caillou: amulette #dcc8a8 #ffd06b - caillou #a08a6a
amulette-etincelle: amulette #fff0a0 #e8a84a - etincelle #ffb81f
amulette-metal: amulette #d0d8e2 #ffd06b - engrenage #8a96a8 #ffffff
amulette-ombre: amulette #8a7ab0 #ffd06b - patte #4a3a6a
amulette-givre: amulette #c8f0ff #ffd06b - flocon #ffffff
amulette-lumiere: amulette #fff6d0 #e8a84a - soleil #ffc23f
parchemin-zero-absolu: parchemin #8fd8f0 - - flocon #bfeaff
parchemin-lumiere-sacree: parchemin #ffe27a - - soleil #ffc23f
parchemin-hydro-canon: parchemin #6fb8f5 - - goutte #4a9ae8
parchemin-coeur-de-braise: parchemin #ff8a4a - - coeur #ff6a3a
parchemin-epines-geantes: parchemin #7fd06a - - oursin #5fb04a
parchemin-eboulement-geant: parchemin #c9b08a - - caillou #a08a6a
parchemin-foudre-en-boule: parchemin #ffd84a - - etincelle #ffb81f
parchemin-nuee-d-etoiles: parchemin #ffb3d1 - - etoile #ffd06b
parchemin-engrenage-fou: parchemin #a8b2c2 - - engrenage #8a96a8 #ffffff
parchemin-grand-cauchemar: parchemin #6a5a8a - - lune #8a7ab8 #ffe28a
parchemin-rayon-solaire: parchemin #a8d06a - - tournesol #ffcf3f #a5703f
parchemin-grele: parchemin #bfe6ff - - cristal #bfeaff #e8f6ff
parchemin-calin-reparateur: parchemin #ffb3c8 - - coeur #ff7da0
parchemin-seve-vivante: parchemin #8fc46a - - feuilles #6fb85e
tarte-baies: tarte #e86a8a #8a7ad8 v
tarte-citrouille: tarte #ff9a3f v
tarte-citron: tarte #ffe04a #fffaf0 v
tarte-cerises: tarte #f3a0a8 #e8405a v
tarte-pommes: tarte #ffd87a #f0a85c v
tarte-tomate: tarte #ffc87a #f0604a v
quiche: tarte #ffe08a #ff9aa0 v
clafoutis: tarte #ffe8a8 #c8304a v
soupe-douce: bol #ffb98a #fff0d6 #a9d59a v
soupe-tomate: bol #f0705a #fff0d6 #fff0dc v
soupe-givree: bol #bfeaff #ffffff #7ab0e8 v
soupe-champignons: bol #c99a6a #fff0d6 #a9c88a v
soupe-oignon: bol #e0a860 #ffe8a8 #c98a6a v
soupe-potiron: bol #ff9f45 #fff0c8 #ffd98a v
soupe-givre: bol #b8ecd8 #ffffff #8fc7e8 v
soupe-algues: bol #7ac0a0 #4a8a6a #ffc9b0 v
galette-doree: crepe #f3c987 #ffc23f
galette-sarrasin: crepe #b98a68 #ffdc6b - oeuf #fffaf0
steak-champi: assiette #c98a5c #7fb85e - champignon #f0706a #fff0d6
salade-chance: salade #8fcf6a #ff7d6b #ffe0a0 v
salade-fleurie: salade #a8dc7a #ff9ad0 #c9b8f0 v
salade-fruits: salade #ffb86b #f0607a #a6d8f0 v
jus-vitamine: boisson #ffa83f #7fc46a - v pomme #ff9a3f #7fb85e
smoothie-peche: boisson #ffb09a #ff7da0 - v fraise #f05a64 #7fb85e
sirop-lavande: bouteille #c9b0f5 - - lavande #b89af0 #ffe0a8
the-vert: tasse #a8c85c - #dff0c8 v
the-miel: tasse #f0b040 - #fff0c0 v
the-glace: boisson #d99a4e #7fc46a - v
tisane-etoile: tasse #a890e8 - #d8d0ff v
puree-carotte: riz #ffa64a #ffd9a0 #a9d59a v
gratin: marmite #ffd87a #e0a050 #ff9a8a v
gratin-dore: marmite #ffc23f #fff0a8 #c9a0e8 v
ratatouille: marmite #e8604a #8fcf6a #a9c8f0 v
chili: bol #d8503a #ffd06b #ffcf8a v
chili-volcan: marmite #e8402a #ffb03f #5a5260 v
pot-au-feu: marmite #e8b87a #ff9a3f #8fc7e8 v
ragout-fer: marmite #a8684a #ffd9a0 #a8b2c2 v
fondue: marmite #ffd84a #fff6c8 #e86a5a v
potee-surprise: marmite #b8a0c8 #ffe04a #a9d59a v
curry-doux: riz #ffc24a #ff8f5c #fff0dc v
curry-braise: riz #f0803a #ffdc6b #6a5260 v
risotto: riz #fff0cc #b98a5c #c9a0a0 v
riz-cantonais: riz #fff6dc #7fc46a #f08a7a v
fraisier: gateau #ffc0cc #fff0d6 - v fraise #f05a64 #7fb85e
gateau-citrouille: gateau #ffa64a #c98050 - v citrouille #ff9a3f #7fb85e
gateau-etoile: gateau #b8a0f0 #ffe8c0 - v etoile #ffd83f
gateau-lait: gateau #fffaf4 #ffe0a8 - v
gateau-soleil: gateau #ffd23f #ffeec0 - v soleil #ffa63f
delice-givre: cupcake #c8f0ff #8fb8f0 - v flocon #ffffff
frites: frites #ffd35c #f0605a v
onigiri: onigiri #fffdf4 #3f4a42 v
onigiri-perle: onigiri #f0f0ff #5a72b8 v
pop-corn: popcorn #fff0b0 #f0605a v
sorbet-pasteque: sorbet #ff7d7d v
sorbet-cerise: sorbet #f0a0c8 - - v cerises #e8405a #7fb85e
brochettes: brochette #f0604a #ffd23f #8fcf6a
brochette-epicee: brochette #c96a3a #f0403a #ffb03f
omelette: omelette #ffdc5c #e8505e v
crepes-miel: crepe #f3c987 #ffb82f - potmiel #ffc24a
crepe-fraise: crepe #f6d09a #ff8fa0 - fraise #f05a64 #7fb85e
pancakes-fraise: pancakes #eab56c #ff9aa8 - v fraise #f05a64 #7fb85e
bento: bento #ffdc5c #8fcf6a #e8705c
bento-champion: bento #ff9a5c #7fc46a #4a62b0
mochi-sakura: mochi #ffc0d8 #ffd8e8 v
mochi-lune: mochi #e0dcff #fff0a8 v
sushi-marees: sushi #ff9a7a #ffd06b
pizza-village: pizza #ffd98a #e8505e
pain-dore: pain #e8ad5c v
pain-miel: tranche #d9964a #ffd35c - v
pain-epices: tranche #8a5236 #b8764a - v
brioche: brioche #eab056 #ffe0a8 v
gaufre-fleurie: gaufre #eab56c #ffb3d0 - fleur #ffb3d0 #ffe28a
biscuit-tulipe: biscuits #f0c882 #ff8fb0
croque-champi: croque #eab56c #ffdc6b
compote-poire: pot #dfe88a #fff0d6 - v
banquet-ferme: festin #ffd06b #e8746a v
festin-village: festin #ff9a8a #ffd06b v
festin-marees: festin #7ab8e8 #ffd9a0 v
ble: ble #f0c04a #e8746a
graine-ble: sachet #c9e2a4 #7fb85e - ble #f0c04a #e8746a
salade: chou #b6e07a - - v
graine-salade: sachet #c9e2a4 #7fb85e - chou #b6e07a
radis: radis #f0608a #7fc45e v
graine-radis: sachet #c9e2a4 #7fb85e - radis #f0608a #7fc45e
oignon: oignon #eab56a #8fc46a v
graine-oignon: sachet #c9e2a4 #7fb85e - oignon #eab56a #8fc46a
petit-pois: petitpois #7cc455 #a8e070
graine-petit-pois: sachet #c9e2a4 #7fb85e - petitpois #7cc455 #a8e070
aubergine: aubergine #8a5cb8 #7fb85e v
graine-aubergine: sachet #c9e2a4 #7fb85e - aubergine #8a5cb8 #7fb85e
poireau: poireau #6fb85a #f6f8e4
graine-poireau: sachet #c9e2a4 #7fb85e - poireau #6fb85a #f6f8e4
tournesol: tournesol #ffcf3a #a5673f #7fb85e v
graine-tournesol: sachet #c9e2a4 #7fb85e - tournesol #ffcf3a #a5673f
fruit-etoile: etoile #ffd84a - - feuille #7fb85e v
graine-fruit-etoile: sachet #c9e2a4 #7fb85e - etoile #ffd84a
fruit-lune: lune #a9b8f8 #fff2b0 v
graine-fruit-lune: sachet #c9e2a4 #7fb85e - lune #a9b8f8 #fff2b0
fleur-arc-en-ciel: bouquet #ff8fb0 #8fc7ff #ffe28a
graine-fleur-arc-en-ciel: sachet #c9e2a4 #7fb85e - bouquet #ff8fb0 #8fc7ff
nuancier: carnet #ffadcb #fff6ea - etoile #ffe28a
plume-de-gribouille: plume #a6d8f0 #fff6ea
pomme: pomme #f0605e #7fb85e v
cerise: cerises #e8405a #7fb85e
citron: citron #ffe04a #7fb85e v
noisette: noisette #d99a5c #9fc46a v
plant-pommier: arbre #7cc455 #f0605e
plant-cerisier: arbre #ffb8d2 #e8405a
plant-citronnier: arbre #8fcf5a #ffe04a
plant-noisetier: arbre #a9c45a #b9814e
lait: bouteille #ffffff #8fc7e8 - goutte #bfe6ff
foin: botte #f0d070 #c9785a v
filet-insectes: filet #a9d59a
legume-dore: citrouille #ffd04a #7fb85e - etincelle #fff2b0 v
legume-geant: citrouille #ea5f4a #7fb85e - couronne #ffd84a #f0605e v
`;
/* les boutons des menus, les poches du sac, les petits signes (drawUI et uiIco de source/icones.h) */
const MENUS = `
outil-hache-1: hache #c9985a #b9814e
outil-hache-2: hache #e0905a #b9814e
outil-hache-3: hache #b8c6d4 #b9814e
outil-hache-4: hache #ffd05c #b9814e - etoile #fff2b0
outil-pioche-1: pioche #9db0bd #b9814e
outil-pioche-2: pioche #e0905a #b9814e
outil-pioche-3: pioche #b8c6d4 #b9814e
outil-pioche-4: pioche #ffd05c #b9814e - etoile #fff2b0
outil-arrosoir-1: arrosoir #c9985a #ffd06b
outil-arrosoir-2: arrosoir #e0905a #ffd06b
outil-arrosoir-3: arrosoir #b8c6d4 #ffd06b
outil-arrosoir-4: arrosoir #ffd05c #ffd06b - etoile #fff2b0
outil-canne-1: canne #c9985a #e8746a
outil-canne-2: canne #e0905a #e8746a
outil-canne-3: canne #b8c6d4 #e8746a
outil-canne-4: canne #ffd05c #e8746a - etoile #fff2b0
outil-filet-1: filet #a9d59a
outil-filet-2: filet #8fc7e8
outil-filet-3: filet #ff9ab0
outil-filet-4: filet #c9a0f0 - - etoile #ffd05c
equipe: patte #ff9a8a
sac: sacados #f0a868 #ffe0a0
pedia: livre #f0707a #ffffff - patte #fff0dc
carnet: carnet #8fc7a0 #ffd06b
carte: carte #c8e0a0 #e8746a #f0605e
monture: selle #ffd06b #a5703f
joueurs: joueurs #8fc7e8 #ffd06b
sauver: disquette #a9b8f0 #ff8fa8
options: engrenage #c9b8d8 #ffd06b
fermer: croix #f0807a
decorer: fauteuil #a9d59a #fff0dc
album: appareil #ffb3a7 #8fc7e8
succes: medaille #ffd06b #f0707a
visiter: porte #d99a5c #ffd06b
cadeau: cadeau #ff9a8a #ffe08a
rentrer: maison #f0807a #d99a5c
attaque: griffe #f0605e #ffd06b
fuite: chaussure #8fc7e8 #ffd06b
piece: jeton #ffd03f #ffb03f - patte #f0a030
soleil: soleil #ffc83f
lune: lune #ffe28a #fff6d8
quete: exclamation #ffd06b #e8505e
coeur: coeur #ff8fa8
retour: fleche #ffd06b
badges: badge #8fb8f0 #ffd83f
minijeu: manette #c0a0f0 #ff8f8f
etabli: marteau #b8c6d4 #c98a5a
printemps: fleur #ffb3d0 #ffd83f #7fb85e
ete: soleil #ffa63f v
automne: feuille #f0903f
hiver: flocon #a6dcf5
coupe: coupe #ffd03f #e8746a
apparence: tshirt #ffb3a7 #ffffff
aventures: tente #ffb35c #c98050
evenement: cadeau #ff9a8a #ffd06b - etoile #ffd84a
recettes: toque #fffaf0 #ff9a8a
nature: poisson #7cc4f0 #ffb35c - papillon #ff9ab8 v
cartes: cartes #a08af0 #ffb3a7
duo: joueurs #ff9ab0 #a9d59a
plus: points #ff9a8a
competences: etoile #ffd83f - - v
collections: coffre #d99a5c #ffd06b
tout: sacados #f0a868 #ffe0a0
soins: flacon #ff9ab0 #e8505e
bulles: bulle #ffb3c8 - - coeur #ff8fb0
divers: cle #ffcf3f #e8505e
jardin: pomme #f0605e #7fb85e
maison: fauteuil #ffb3a7 #fff0dc
tresors: gemme #7ac0f0
cuisine: marmite #ffb35c #fff0c8 #f0807a
couture: bobine #ff9ac0 #d9a86c
reserve: ferme #f0807a #fff0d6
saison: feuilles #a8d06a
titres: couronne #ffcf3f #f0707a
commandes: lettre #ffe0b0 #7fb85e
meteo-pluie: pluie #b9cbe0 #5aaef0
meteo-orage: orage #9a94b8 #ffd23f
meteo-neige: flocon #a6dcf5
meteo-brume: brume #dfe4ea #c3ccd8
meteo-vent: vent #a6d8ee
meteo-petales: fleur #ffb3d0 #ffd83f #7fb85e
meteo-feuilles: feuille #f0903f
meteo-lucioles: luciole #ffe27a #8fc46a
jouer: lecture #7fcf72
nouvelle: trefle #7fcf72 #4f9a55
quitter: porte #d99a5c #ffd06b
serveur: serveur #a9c4f0 #ffb35c #7fdc7a
serveur-coupe: serveur #cfc3d6 #a898b8 #f0605e
switch: console #8fd0f5 #5ab4e8 #ff7a72
telephone: telephone #9a8ac8 #a6dcf5
ordinateur: ordinateur #b8c6d4 #a6dcf5
cadenas: cadenas #ffd06b #b8c6d4
nom: plume #8fc7e8 #ffd06b
inconnu: sacpoudre #cfc3d6 #a898b8 - exclamation #ffffff #a898b8
`;
const table = t => Object.fromEntries(t.trim().split('\n').map(l => { const i = l.indexOf(':'); return [l.slice(0, i).trim(), icLire(l.slice(i + 1).trim())]; }));

async function pngs(liste) {              /* [[nom, recette]] -> les PNG de contenu/icones/ */
  if (!liste.length) return;
  const { chromium } = require('playwright'); const nav = await chromium.launch(), p = await nav.newPage();
  await p.addScriptTag({ path: path.join(RAC, 'serveur', 'icones3d.js') });
  for (let i = 0; i < liste.length; i += 40) {
    const lot = liste.slice(i, i + 40), r = await p.evaluate(async ([l, t]) => Promise.all(l.map(q => icPNG(q[1], t))), [lot, TAILLE]);
    r.forEach((d, k) => fs.writeFileSync(path.join(DOS, lot[k][0] + '.png'), Buffer.from(d.split(',')[1], 'base64')));
  }
  await nav.close();
}
async function planche(liste, fichier) {
  const { chromium } = require('playwright'); const nav = await chromium.launch(), p = await nav.newPage({ viewport: { width: 1520, height: 800 } });
  await p.setContent('<body style="margin:4px;background:#fff6e4;font:10px sans-serif;display:flex;flex-wrap:wrap">' + liste.map(q => `<div style="width:84px;height:92px;text-align:center;overflow:hidden">${icSVG(q[1], 74)}<br>${q[0]}</div>`).join(''));
  await p.screenshot({ path: fichier, fullPage: true }); await nav.close();
}
(async () => {
  const quoi = process.argv[2] || '', objets = JSON.parse(fs.readFileSync(path.join(CONT, 'objets.json'), 'utf8')).objets;
  let J = { _aide: "Les icônes des objets et des menus : une recette de dessin par icône (serveur/icones3d.js) ; le jeu lit contenu/icones/<id>.png. À changer dans l'atelier → Icônes, ou tools/icones_objets.js.", objets: {}, menus: {}, types: {} };
  if (fs.existsSync(FICH)) J = JSON.parse(fs.readFileSync(FICH, 'utf8'));
  const TO = table(OBJETS), TM = table(MENUS), refaire = quoi === 'tout' || quoi === 'table'; const faits = [], devines = [];
  for (const o of objets) { if (o.type === 'meuble' || o.type === 'faune') continue; if (!J.objets[o.id] || (quoi === 'table' && TO[o.id])) { if (!TO[o.id]) devines.push(o.id); J.objets[o.id] = TO[o.id] || icDeviner(o); } }
  for (const m in TM) if (!J.menus[m] || quoi === 'table') J.menus[m] = TM[m];
  for (const t in IC_TYPES) if (!J.types[t] || quoi === 'table') J.types[t] = icLire(IC_TYPES[t]);
  const L = [...Object.entries(J.objets), ...Object.entries(J.menus).map(q => ['ui-' + q[0], q[1]]), ...Object.entries(J.types).map(q => ['type-' + q[0], q[1]])];
  if (quoi === 'planche') return planche(L, process.argv[3] || '/tmp/icones.png');
  fs.mkdirSync(DOS, { recursive: true });
  for (const q of L) if (!q[1].image && (refaire || !fs.existsSync(path.join(DOS, q[0] + '.png')))) faits.push(q);     /* « image » : un PNG importé dans l'atelier */
  fs.writeFileSync(FICH, JSON.stringify(J, null, 1).replace(/\{\n\s+([^{}]*?)\n\s+\}/g, (m, c) => '{' + c.replace(/\n\s+/g, ' ') + '}') + '\n');
  await pngs(faits);
  if (devines.length) console.log('recettes devinées (à regarder) : ' + devines.join(', '));
  console.log(`${faits.length} icône(s) dessinée(s), ${L.length} en tout`);
})();
