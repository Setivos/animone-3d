/* ferme.js : l'onglet Ferme (idées 1 à 5 de steve, 2026-12-23) : tout ce qui règle la ferme (contenu/ferme3d.json, lu par source/ferme_donnees.h).
   En haut, les prix des graines et des récoltes (ils sont dans objets.json) ; dessous, le formulaire du fichier. « Publier » envoie le tout aux joueurs. */
'use strict';
const FERME_ROLES = [['arrose', '💧 Arrose le potager'], ['chauffe', '🔥 Réchauffe les serres (on plante hors saison)'], ['pousse', '🌱 Fait pousser plus vite'],
  ['chasse', '🐛 Chasse les nuisibles'], ['laboure', '⛏ Laboure la terre'], ['recolte', '🧺 Récolte ce qui est mûr']];
const CHAMPS_FERME = {
  actif: {n: 'En marche'}, vitesse: {n: 'Vitesse de la ferme', u: '%', min: 25, max: 1000, pas: 25, a: 'Plantes, arbres, ruches et animaux : 200 = tout va deux fois plus vite.'},
  vente: {n: 'Vente au stand', u: '% du prix', min: 0, max: 200, a: 'Ce que Léonie paie, par rapport au prix de l\'objet.'},
  acces: {n: 'Où est l\'entrée du domaine sans passer par le village', a: 'La case de la carte qui mène au domaine, et la case où l\'on arrive.'}, x: {n: 'Entrée : case X'}, y: {n: 'Entrée : case Y'}, arriveeX: {n: 'Arrivée : case X'}, arriveeY: {n: 'Arrivée : case Y'},
  potager: {n: '🥕 Le potager', a: '« Prix » : celui de chaque agrandissement, dans l\'ordre.'}, parcellesDepart: {n: 'Parcelles au départ', min: 1, max: 60}, parcellesParLot: {n: 'Parcelles par agrandissement', min: 1, max: 20}, parcellesMax: {n: 'Parcelles au plus', min: 1, max: 60, a: 'Pas plus que celles posées sur la carte « ferme ».'},
  prix: {n: 'Prix', u: 'pièces'}, labourer: {n: 'Il faut labourer avant de semer'},
  geante: {n: 'Chance d\'une récolte géante', u: '%', min: 0, max: 100}, doree: {n: 'Chance d\'une récolte dorée', u: '%', min: 0, max: 100}, geanteFois: {n: 'Une géante donne', u: 'fois plus', min: 2, max: 10},
  plantes: {n: '🌱 Les plantes', a: 'Elles s\'ajoutent à celles de la page Jardin ; avec le même identifiant, celle d\'ici la remplace. Le modèle 3D s\'appelle « culture-<identifiant> » (Modèles 3D → Décors).'},
  aussi: {n: 'Donne aussi', ref: 'dl-objets'}, graine: {n: 'Graine', ref: 'dl-objets'}, recolte: {n: 'Récolte', ref: 'dl-objets'}, quantite: {n: 'Combien', min: 1, max: 20},
  minutes: {n: 'Temps de pousse', u: 'minutes', min: 1, max: 600, a: 'En tout, pour les trois étapes.'}, couleur: {n: 'Couleur'}, saisons: {n: 'Saisons', ref: 'dl-saisons-ferme', a: 'Aucune : toute l\'année.'}, rare: {n: 'Plante rare'},
  nuisibles: {n: '🐛 Les nuisibles'}, epouvantail: {n: '🎃 L\'épouvantail'}, protege: {n: 'Éloigne les nuisibles', u: '%', min: 0, max: 100},
  chance: {n: 'Chance par étape', u: '%', min: 0, max: 100},
  aides: {n: '🐾 Les Animones aidants'}, places: {n: 'Places', min: 1, max: 12}, casesParAide: {n: 'Parcelles par aidant', min: 1, max: 60}, pousse: {n: 'Fait pousser plus vite de', u: '%', min: 0, max: 90},
  roles: {n: 'Qui fait quoi', a: 'Un travail par type d\'Animone.'}, type: {n: 'Type'}, role: {n: 'Travail', choix: FERME_ROLES},
  verger: {n: '🍎 Le verger'}, arbres: {n: 'Les arbres'}, plant: {n: 'Jeune plant', ref: 'dl-objets'}, fruit: {n: 'Fruit', ref: 'dl-objets'}, heuresPousse: {n: 'Devient grand en', u: 'heures', min: 1, max: 240}, heuresFruits: {n: 'Redonne des fruits en', u: 'heures', min: 1, max: 240},
  modele: {n: 'Modèle de l\'arbre'}, fruits: {n: 'Modèle des fruits'},
  ruches: {n: '🍯 Les ruches'}, objet: {n: 'Objet', ref: 'dl-objets'}, heures: {n: 'Toutes les', u: 'heures', min: 1, max: 240}, plafond: {n: 'Garde au plus', min: 1, max: 20}, fleurs: {n: 'Plus vite près des fleurs', u: '%', min: 0, max: 200},
  elevage: {n: '🐔 Les animaux'}, nourriture: {n: 'Mangent', ref: 'dl-objets'}, heuresRepas: {n: 'Un repas toutes les', u: 'heures', min: 1, max: 240}, animaux: {n: 'Les sortes d\'animaux'}, noms: {n: 'Leurs petits noms', a: 'Un par ligne.'},
  donne: {n: 'Donne', ref: 'dl-objets'}, taille: {n: 'Taille', u: '%', min: 50, max: 150}, cri: {n: 'Son cri'},
  grainesRares: {n: '✨ Les graines rares'}, combat: {n: 'Chance après un combat gagné', u: '%'}, exploration: {n: 'Chance en ramassant un objet brillant', u: '%'},
  concours: {n: '🏅 Le concours'}, jours: {n: 'Un concours tous les', u: 'jours', min: 1, max: 60}, jury: {n: 'Le jury', a: 'Trois noms, un par ligne.'}, candidats: {n: 'Les autres candidats', a: 'Un par ligne.'}, nombre: {n: 'Combien', min: 1, max: 20}, participation: {n: 'Pour avoir participé', u: 'pièces'},
};
PAGES.ferme = async z => {
  if (!$('dl-saisons-ferme')) document.body.append(el('datalist', {id: 'dl-saisons-ferme'}, ...['printemps', 'ete', 'automne', 'hiver'].map(s => el('option', {value: s}))));
  const F = (await ouvrir('ferme3d.json')).donnees, O = await ouvrir('objets.json');
  let base = []; try { base = (await api('atelier/lire', {chemin: 'jardin.json'})).donnees.plantes || []; } catch (e) {}
  const t = el('table', {class: 't'}), zp = el('details', {class: 'carte'}, el('summary', {}, el('b', {}, '💰 Prix des graines et des récoltes')),
    el('p', {class: 'aide'}, 'Le prix d\'achat de chaque objet. Le stand de la ferme en paie le pourcentage « Vente au stand » réglé plus bas.'), t);
  const dessinerPrix = () => {
    t.innerHTML = ''; t.append(el('tr', {}, el('th', {}, ''), el('th', {}, 'À planter ou à acheter'), el('th', {}, 'Ce que ça donne'), el('th', {}, 'Vendu au stand')));
    const ligne = (nom, a, b) => {
      const trouve = id => O.donnees.objets.find(o => o.id === id), vendu = el('td', {});
      const maj = () => { const o = trouve(b); vendu.textContent = o ? Math.floor((o.prix || 0) * (F.vente || 0) / 100) + ' pièces' : ''; };
      const prix = id => { const o = trouve(id); return o ? el('td', {}, el('input', {type: 'number', min: 0, value: o.prix || 0, style: 'width:6em', 'aria-label': 'Prix : ' + (o.nom || id), oninput: e => { o.prix = Math.max(0, Math.round(+e.target.value || 0)); changer('objets.json'); maj(); }}), ' ' + (o.nom || id)) : el('td', {class: 'aide'}, id ? '« ' + id + ' » : objet inconnu' : ''); };
      t.append(el('tr', {}, el('td', {}, el('b', {}, nom || '?')), prix(a), prix(b), vendu)); maj();
    };
    const ici = (F.plantes || []).map(p => p.id);
    for (const p of [...base.filter(p => !ici.includes(p.id)), ...(F.plantes || [])]) ligne(p.nom, p.graine, p.recolte);
    for (const a of (F.verger || {}).arbres || []) ligne(a.nom, a.plant, a.fruit);
    if (F.ruches) ligne('Ruche', '', F.ruches.objet);
    for (const a of (F.elevage || {}).animaux || []) ligne(a.nom, '', a.donne);
  };
  dessinerPrix();
  await pageFichier(z, {titre: '🥕 La ferme', fichier: 'ferme3d.json', champs: CHAMPS_FERME, change: dessinerPrix,
    aide: 'Le potager, les Animones aidants, le verger, les ruches, les animaux, les graines rares et le concours. Les modèles se changent dans Modèles 3D → Décors (« culture-… », « verger-… », « animal-… », « ferme-… »), la carte dans Cartes → La ferme du Trèfle. Comme le reste, « Publier » envoie les changements aux joueurs.'});
  z.insertBefore(zp, z.lastChild);
};
