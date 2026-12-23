/* arcade.js — la page « Salle d'arcade » de l'atelier (steve, 2026-12-23) : contenu/arcade3d.json, lu par source/minijeux.h et source/arcade.h.
   Une carte par jeu, avec son affiche (contenu/textures/arcade-<id>.png : page d'admin → Textures). Un nouveau réglage se décrit dans ARCADE_CHAMPS.
   Le nom, l'aide, la durée et les pièces des huit jeux d'Animone 2D : page Mini-jeux et concours. */
const ARCADE_OBJETS = {paires: {ref: 'dl-objets', nombre: 'x', defaut: 1}};
const ARCADE_CHAMPS = {
  id: {cache: 1}, nom: {n: 'Nom'}, genre: {n: 'Genre', a: 'Le petit mot sous le nom : Réflexes, Mémoire…'}, aide: {n: 'Règle du jeu', a: 'Une ou deux phrases.'},
  secondes: {n: 'Durée d\'une partie', u: 'secondes', min: 20, max: 300, pas: 5}, pieces: {n: 'Pièces par point', min: 0, max: 20}, couleur: {n: 'Couleur de la carte'},
  paliers: {n: 'Points pour les médailles', a: 'Dans l\'ordre : bronze, argent, or.'},
  prix: {n: 'Prix du classement de la semaine', a: 'Pour le 1er, le 2e et le 3e. Vide = pas de classement.', ...ARCADE_OBJETS},
  lots: {n: 'Ce qu\'il y a dans la capsule surprise', a: 'Un de ces objets, au hasard. Vide = pas de capsule.', ...ARCADE_OBJETS},
  borne: {n: 'Modèle de sa borne', a: 'Un décor (Modèles 3D → Décors). Vide = les bornes par défaut, chacune son tour.', ref: 'dl-decors'}, cache: {n: 'Retirer ce jeu du menu des bornes'},
  vitesse: {n: 'Vitesse', a: '1 = normale ; plus petit = plus facile.', min: 0.3, max: 3, pas: 0.05}, vies: {n: 'Vies', min: 1, max: 6}, largeur: {n: 'Largeur du trampoline', a: '1 = normale.', min: 0.5, max: 2, pas: 0.05},
  gourmands: {n: 'Gourmands qui te courent après', min: 1, max: 5}, sommeil: {n: 'Une grosse baie les endort', u: 'secondes', min: 2, max: 15, pas: 0.5},
  boss: {n: 'Le boss arrive toutes les', u: 'secondes', min: 10, max: 200, pas: 5}, ennemis: {n: 'Nombre d\'ennemis', a: '1 = normal, 2 = deux fois plus.', min: 0.3, max: 3, pas: 0.1},
  force: {n: 'Force', a: 'Pince : plus elle est forte, moins les peluches glissent. Étoiles : la vie du boss.', min: 0.3, max: 3, pas: 0.05}, couleurs: {n: 'Couleurs de gelées', a: 'Moins de couleurs = plus facile.', min: 3, max: 5},
  titre: {n: 'Titre du menu'}, tickets: {n: 'Une médaille donne des tickets de la Place des Jeux'},
  defaut: {n: 'Bornes par défaut', a: 'Des décors (Modèles 3D → Décors), chacun son tour.', ref: 'dl-decors'}, ecran: {n: 'Place de l\'affiche sur la borne', a: 'Droite, hauteur, avant (mètres), demi-taille, angle.'},
};
PAGES.arcade = async z => {
  const F = 'arcade3d.json', f = await ouvrir(F), d = f.donnees; let noms = {};
  natListe('dl-decors', IDX.decors || []);
  try { for (const j of (await api('atelier/lire', {chemin: 'minijeux.json'})).donnees.jeux || []) noms[j.id] = j.nom; } catch (e) {}
  z.append(el('h2', {class: 'titre'}, 'Salle d\'arcade'),
    el('p', {class: 'aide'}, 'Chaque borne ouvre le menu de tous ces jeux, dans cet ordre. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('minijeux')}, '🎯 Les concours, et les huit jeux d\'Animone 2D'),
      el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🧊 Les bornes et les affiches (textures arcade-…)'), el('button', {class: 'b gris petit', onclick: () => onglet('cartes')}, '🗺 Les salles (cartes salle-…)'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('arcade'))}, 'Versions')));
  const ctx = {champs: ARCADE_CHAMPS, json: false, change: () => changer(F), redessiner: () => tout()}, zone = el('div', {});
  const bouger = (i, s) => { const j = d.jeux; if (i + s < 0 || i + s >= j.length) return; [j[i], j[i + s]] = [j[i + s], j[i]]; changer(F); tout(); };
  const tout = () => {
    zone.innerHTML = ''; const gen = {titre: d.titre, tickets: d.tickets};
    const cg = {...ctx, change: () => { Object.assign(d, gen); changer(F); }};
    zone.append(el('div', {class: 'carte'}, el('h2', {}, '⭐ La salle'), objet(gen, cg, 0), d.bornes ? objet(d.bornes, ctx, 0) : ''));
    d.jeux.forEach((j, i) => zone.append(el('div', {class: 'carte', id: 'arcade-' + j.id}, el('div', {style: 'display:flex;gap:14px;align-items:center;margin-bottom:8px'},
      el('img', {src: '/textures/arcade-' + j.id + '.png', alt: '', style: 'width:72px;height:72px;border-radius:14px'}), el('h2', {style: 'flex:1;margin:0'}, j.nom || noms[j.id] || j.id),
      el('button', {class: 'b gris petit', title: 'Plus haut dans le menu', onclick: () => bouger(i, -1)}, '▲'), el('button', {class: 'b gris petit', title: 'Plus bas dans le menu', onclick: () => bouger(i, 1)}, '▼')), objet(j, ctx, 0))));
  };
  tout(); z.append(zone);
};
