/* maison.js : l'onglet Maison (idées 11 à 15 de steve, 2026-12-23) : contenu/maison3d.json, lu par source/maison_plus.h :
   les agrandissements de l'architecte (prix, matériaux, durée, portes), les ensembles de meubles et leurs bonus, la note de la décoratrice
   et ses paliers, le jardin, les visites et les mots du livre d'or.
   Les pièces elles-mêmes sont des cartes (« ma-maison-… » dans l'onglet Cartes) ; les meubles, dans la page d'admin → Modèles 3D → Meubles. */
'use strict';
const STYLES_MEUBLES = [['cottage', 'Cottage'], ['foret', 'Forêt'], ['mer', 'Mer'], ['hiver', 'Hiver'], ['noel', 'Noël'], ['asie', 'Asie'], ['rustique', 'Rustique'], ['moderne', 'Moderne'], ['standard', 'Standard']];
const CHAMPS_MAISON = {
  artisan: {n: 'L\'architecte'}, visite: {n: 'Ce qu\'il dit aux visiteurs'},
  agrandissements: {n: 'Les agrandissements', a: 'Un seul chantier à la fois. Chaque pièce construite reste ouverte pour toujours (son drapeau).'},
  texte: {n: 'Texte'}, prix: {n: 'Prix', u: 'pièces', min: 0, max: 100000, pas: 500},
  objets: {n: 'Matériaux demandés', paires: {ref: 'dl-objets', nombre: 'Nombre', defaut: 5}, a: 'Un objet que le jeu ne connaît pas (encore) n\'est pas demandé.'},
  minutes: {n: 'Durée des travaux', u: 'minutes', min: 0, max: 240, a: 'Le temps passe aussi quand le jeu est fermé. 0 : tout de suite.'},
  apres: {n: 'Seulement après', a: 'L\'identifiant d\'un autre agrandissement (« etage », « sous-sol »…), ou vide.'},
  drapeau: {n: 'Drapeau posé à la fin', a: 'Commence par « maison- » : les visiteurs le voient aussi.'},
  portes: {n: 'Portes et escaliers ouverts', a: 'Une case de la carte de départ, et la case d\'arrivée. X négatif : compté depuis le mur de droite.'},
  vers: {n: 'Mène à la carte', ref: 'dl-cartes'}, porte: {n: 'Porte', choix: [['', 'Un escalier ou une échelle'], ['y-', 'Mur du fond'], ['y+', 'Mur de devant'], ['x-', 'Mur de gauche'], ['x+', 'Mur de droite']]},
  agrandir: {n: 'Agrandit la pièce'}, largeur: {n: 'Nouvelle largeur', u: 'cases', min: 6, max: 20}, hauteur: {n: 'Nouvelle profondeur', u: 'cases', min: 5, max: 16},
  ensembles: {n: 'Les ensembles de meubles', a: 'Le bonus marche dès que toutes les pièces de l\'ensemble sont dans la même pièce de la maison.'},
  style: {n: 'Style', choix: STYLES_MEUBLES}, pieces: {n: 'Meubles demandés', ref: 'dl-meubles3d', a: 'La sorte seulement (« lit ») : le jeu cherche le meuble de ce style.'},
  bonus: {n: 'Bonus', choix: [['xp', 'Expérience'], ['argent', 'Pièces gagnées'], ['chance', 'Chance de capture'], ['force', 'Force en combat'], ['garde', 'Défense en combat'], ['vitesse', 'Vitesse'], ['soin', 'Soin']]},
  pourcent: {n: 'Force du bonus', u: '%', min: 1, max: 50},
  note: {n: 'La note de déco et la décoratrice'}, bonjour: {n: 'Ce qu\'elle dit'}, paliers: {n: 'Récompenses par palier'}, titre: {n: 'Titre gagné'}, argent: {n: 'Pièces reçues', u: 'pièces', min: 0, max: 100000, pas: 100},
  objet: {n: 'Objet reçu', paires: {ref: 'dl-objets', nombre: 'Nombre', defaut: 1}}, points: {n: 'Points'},
  meuble: {n: 'Par meuble posé', u: 'points', min: 0, max: 20}, meublesMax: {n: 'Meubles comptés au plus', min: 0, max: 240}, different: {n: 'Par sorte de meuble différente', u: 'points', min: 0, max: 20},
  jardinMax: {n: 'Décorations du jardin comptées au plus', min: 0, max: 80}, ensemble: {n: 'Par ensemble complet', u: 'points', min: 0, max: 200}, piece: {n: 'Par pièce construite', u: 'points', min: 0, max: 200},
  solMur: {n: 'Sol ou murs choisis', u: 'points', min: 0, max: 100}, max: {n: 'Décorations dehors au plus', min: 5, max: 80},
  jardin: {n: 'Le jardin'}, visites: {n: 'Les visites et le livre d\'or', a: 'X et Y : la case du livre d\'or dans le salon.'},
  arroser: {n: 'Pièces reçues pour arroser chez un ami', u: 'pièces', min: 0, max: 500, pas: 5},
  mots: {n: 'Les mots du livre d\'or', a: 'Les joueurs choisissent dans cette liste : personne n\'écrit de texte libre.'},
};
PAGES.maison = async z => {
  let sortes = []; try { sortes = (await api('atelier/lire', {chemin: 'meubles3d.json'})).donnees.meubles.map(m => m.sorte).sort(); } catch (e) {}
  let dl = $('dl-meubles3d'); if (!dl) { dl = el('datalist', {id: 'dl-meubles3d'}); document.body.append(dl); } dl.innerHTML = sortes.map(x => `<option value="${esc(x)}">`).join('');
  const bilan = el('div', {class: 'carte'});
  const compter = d => {      // en un coup d'œil : le prix de toute la maison, et ce qui cloche
    const A = d.agrandissements || [], N = d.note || {}, p = N.points || {}, soucis = [];
    const ids = A.map(a => a.id); for (const a of A) { if (a.apres && !ids.includes(a.apres)) soucis.push(`« ${a.nom} » attend « ${a.apres} », qui n'existe pas.`);
      if (!String(a.drapeau || '').startsWith('maison-')) soucis.push(`« ${a.nom} » : son drapeau doit commencer par « maison- ».`);
      for (const q of a.portes || []) if (!(IDX.cartes || []).some(c => c.id === q.vers)) soucis.push(`« ${a.nom} » mène à la carte « ${q.vers} », qui n'existe pas.`); }
    for (const e of d.ensembles || []) for (const s of e.pieces || []) if (sortes.length && !sortes.includes(s)) soucis.push(`Ensemble « ${e.nom} » : le meuble « ${s} » n'existe pas.`);
    const max = (p.meuble || 0) * (p.meublesMax || 0) + (p.jardin || 0) * (p.jardinMax || 0) + (p.ensemble || 0) * (d.ensembles || []).length + (p.piece || 0) * A.length + (p.solMur || 0) * 2;
    const haut = Math.max(0, ...(N.paliers || []).map(x => +x.points || 0)); if (haut > max + 60 * (p.different || 0)) soucis.push(`Le palier à ${haut} points est peut-être impossible à atteindre.`);
    bilan.innerHTML = ''; bilan.append(el('p', {}, `Toute la maison : ${A.reduce((n, a) => n + (+a.prix || 0), 0).toLocaleString('fr')} pièces et ${A.reduce((n, a) => n + (+a.minutes || 0), 0)} minutes de travaux. `
      + `Note la plus haute : environ ${max} points, plus ${p.different || 0} par sorte de meuble différente.`), ...soucis.map(s => el('p', {class: 'aide'}, '⚠ ' + s)));
  };
  z.append(bilan);
  await pageFichier(z, {titre: '🏡 Maison des joueurs', fichier: 'maison3d.json', champs: CHAMPS_MAISON, change: compter,
    aide: 'Les pièces sont des cartes (« ma-maison-… » dans l\'onglet Cartes) ; leurs murs et fenêtres dans Intérieurs ; les meubles, les clôtures et les fontaines dans Modèles 3D → Meubles ; leurs prix dans Objets. « Publier » envoie tout aux joueurs.'});
  compter((await ouvrir('maison3d.json')).donnees);
};
