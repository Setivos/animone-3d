/* craft.js — la page « Craft et cuisine » de l'atelier (steve, 2026-12-23, idées 6 à 10) : contenu/craft3d.json, lu par source/outils.h
   (outils, cuisine), recolte.h (récolte) et commandes.h (commandes). Un cadre par sujet. Les recettes et les plans : page Compétences et recettes ;
   les objets : page Objets ; les modèles (recolte-…, outil-…, tableau-commandes) : Modèles 3D → Décors. */
const CR_OUTILS = [['', '(à la main)'], ['hache', 'Hache'], ['pioche', 'Pioche'], ['arrosoir', 'Arrosoir'], ['canne', 'Canne à pêche'], ['filet', 'Filet à insectes']];
const CR_OBJETS = {n: 'Ingrédients', a: 'Quatre sortes au plus.', paires: {ref: 'dl-objets', nombre: 'x', defaut: 1}};
const CRAFT_PARTIES = [
  ['recolte', '🌲 La récolte sur les cartes', 'Des arbres à couper, des rochers à casser, des fleurs à cueillir. Le jeu les place tout seul selon le milieu de la carte (toujours aux mêmes endroits), et ils repoussent avec le temps.', {
    actif: {n: 'De la récolte sur les cartes'}, vitesse: {n: 'Vitesse de la repousse', a: '1 = normal, 2 = deux fois plus vite.', min: 0.25, max: 10, pas: 0.25},
    sauf: {n: 'Jamais sur ces cartes', ref: 'dl-cartes'}, sortes: {n: 'Ce qu\'on récolte'}, id: {n: 'Identifiant', a: 'Ne pas le changer : les cartes et les parties s\'en servent.'}, nom: {n: 'Nom'},
    outil: {n: 'Outil', choix: CR_OUTILS}, niveau: {n: 'Niveau d\'outil qu\'il faut', min: 1, max: 4},
    modele: {n: 'Modèle', a: 'Un décor (Modèles 3D → Décors).', ref: 'dl-decors'}, reste: {n: 'Ce qui reste après', a: 'Une souche, des gravats ; vide = rien.', ref: 'dl-decors'},
    milieux: {n: 'Où', a: 'village, foret, route, grotte, lac, montagne, plage (l\'icône de la zone sur la carte du monde).', ref: 'dl-milieux'}, parCarte: {n: 'Combien par carte', min: 0, max: 8},
    heures: {n: 'Repousse en', u: 'heures', min: 0.25, max: 72, pas: 0.25}, donne: {n: 'Donne', a: 'Le bonus de l\'outil s\'ajoute au premier.', paires: {ref: 'dl-objets', nombre: 'x', defaut: 1}},
    chance: {n: 'Et parfois', paires: {ref: 'dl-objets', nombre: 'chance', defaut: 20, u: '%'}}, competence: {n: 'Compétence', choix: [['artisanat', 'Artisanat'], ['minage', 'Minage'], ['exploration', 'Exploration'], ['cuisine', 'Cuisine']]},
    xp: {n: 'Expérience', min: 0, max: 50}, bloque: {n: 'On bute contre lui'}, saisons: {n: 'Seulement en', a: 'hiver, printemps, ete, automne ; vide = toute l\'année.', ref: 'dl-saisons'}}],
  ['outils', '🪓 Les outils', 'Le héros a la hache, l\'arrosoir et la canne dès le départ ; la pioche se fabrique ou s\'achète, le filet est offert au musée. Chaque niveau s\'obtient à l\'établi avec ces ingrédients.', {
    id: {cache: 1}, nom: {n: 'Nom'}, description: {n: 'Description'}, niveaux: {n: 'Niveaux'}, ingredients: CR_OBJETS, artisanat: {n: 'Niveau d\'Artisanat', min: 1, max: 12},
    coups: {n: 'Coups pour couper ou casser', min: 1, max: 6}, bonus: {n: 'Objets en plus à chaque récolte', min: 0, max: 5},
    zone: {n: 'Zone verte de la pêche', a: '1 = normale, 2 = deux fois plus large.', min: 0.5, max: 3, pas: 0.05}, attente: {n: 'Attente avant que ça morde', a: '1 = normale, plus petit = plus vite.', min: 0.2, max: 2, pas: 0.05},
    portee: {n: 'Portée du filet', a: '1 = normale, 1,5 = une fois et demie plus large.', min: 0.5, max: 3, pas: 0.05}}],
  ['cuisine', '🍲 Le carnet de cuisine', 'Un plat inconnu se découvre en essayant un mélange d\'ingrédients devant la cuisinière. Il s\'écrit alors dans le carnet du joueur (menu → Collection → Recettes).', {
    decouverte: {n: 'Il faut découvrir les plats', a: 'Non = toutes les recettes sont connues, comme avant.'}, offertes: {n: 'Appris tout seul après', a: 'Un plat s\'apprend sans l\'essayer quand le joueur a ce nombre de niveaux de Cuisine de plus que lui.', u: 'niveaux', min: 0, max: 10},
    rate: {n: 'Un mélange raté donne', ref: 'dl-objets'}}],
  ['commandes', '📋 Les commandes des habitants', 'Le tableau des villages. Chaque jour, des habitants demandent quelque chose ; ils paient en pièces, et parfois avec un plan ou une recette (les recettes « À trouver »).', {
    actif: {n: 'Des commandes dans les villages'}, parJour: {n: 'Commandes par jour', min: 1, max: 6}, prix: {n: 'Prix', a: 'En haut : multiplie tous les prix. Dans une commande : les pièces pour un objet.'},
    chancePlan: {n: 'Chance d\'un plan ou d\'une recette en plus', u: '%', min: 0, max: 100, pas: 5}, xp: {n: 'Expérience d\'Artisanat', min: 0, max: 100}, etabli: {n: 'Un établi à côté du tableau'},
    cartes: {n: 'Dans quels villages'}, carte: {n: 'Carte', ref: 'dl-cartes'}, x: {n: 'Colonne', a: '-1 = près du centre.'}, y: {n: 'Ligne', a: '-1 = près du centre.'},
    modeles: {n: 'Les commandes possibles'}, id: {n: 'Identifiant'}, qui: {n: 'Qui'}, texte: {n: 'Ce qu\'il dit'}, objet: {n: 'Ce qu\'il veut', ref: 'dl-objets'}, min: {n: 'Au moins', min: 1, max: 50}, max: {n: 'Au plus', min: 1, max: 50}}],
];

PAGES.craft = async z => {
  const F = 'craft3d.json', f = await ouvrir(F);
  natListe('dl-decors', IDX.decors || []); natListe('dl-milieux', ['village', 'foret', 'route', 'grotte', 'lac', 'montagne', 'plage'].map(id => ({id})));
  natListe('dl-saisons', ['printemps', 'ete', 'automne', 'hiver'].map(id => ({id})));
  z.append(el('h2', {class: 'titre'}, 'Craft et cuisine'),
    el('p', {class: 'aide'}, 'Récolter, fabriquer, cuisiner, livrer. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('competences')}, '📖 Les recettes et les plans'),
      el('button', {class: 'b gris petit', onclick: () => onglet('objets')}, '🎒 Les objets et leurs prix'), el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🧊 Les modèles'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('craft'))}, 'Versions')));
  for (const [cle, titre, aide, champs] of CRAFT_PARTIES) {
    if (!f.donnees[cle] || typeof f.donnees[cle] !== 'object') continue;
    const zf = el('div', {}), ctx = {champs, json: false, change: () => changer(F), redessiner: () => dessiner()};
    const dessiner = () => { zf.innerHTML = ''; zf.append(Array.isArray(f.donnees[cle]) ? liste(f.donnees[cle], ctx, 0) : objet(f.donnees[cle], ctx, 0)); };
    dessiner(); z.append(el('div', {class: 'carte'}, el('h2', {}, titre), el('p', {class: 'aide'}, aide), zf));
  }
};
