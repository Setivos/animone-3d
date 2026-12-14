/* donnees.js : les onglets des fichiers de données du jeu (contenu/*.json du NAS), faits avec formulaire.js */
'use strict';
const pastilleType = x => { const t = IDX.typesCouleurs && IDX.typesCouleurs[x.type]; return t ? el('span', {class: 'pastille', style: 'background:' + t}) : null; };

const LISTES = {
  attaques: {titre: 'Attaques', fichier: 'attaques.json', liste: '', pastille: pastilleType,
    aide: 'Type, puissance (0 = une attaque sans dégâts), précision (sur 100), effet dessiné en combat (« anim », les 21 effets de source/effets.h) et effets en plus (états, crans).'},
  objets: {titre: 'Objets', fichier: 'objets.json', liste: 'objets', aide: 'Les objets : Bulles, soins, objets tenus, ingrédients… « type » dit à quoi il sert.'},
  types: {titre: 'Types', fichier: 'types.json', liste: 'types', pastille: x => el('span', {class: 'pastille', style: 'background:' + x.couleur}),
    aide: 'Les types et leur couleur. La table des forces est plus bas (« Table » : attaquant → défenseur → multiplicateur).'},
  quetes: {titre: 'Quêtes', fichier: 'quetes.json', liste: 'quetes', aide: 'Objectif (type, objet ou Animone, nombre, carte), récompense (« objet:nombre », argent), « prendre » : les objets sont pris à la fin.'},
  badges: {titre: 'Arènes et badges', fichier: 'badges.json', liste: 'badges', pastille: x => el('span', {class: 'pastille', style: 'background:' + x.couleur}),
    aide: 'Chaque badge : sa ville, son champion, son type. Les régions sont plus bas.'},
  tutoriels: {titre: 'Tutoriels', fichier: 'tutoriels.json', liste: 'tutoriels', aide: 'Des quêtes qui commencent et finissent seules (étapes « compteur » : les compteurs du jeu, comme dans Animone 2D).'},
  guide: {titre: 'Guide du joueur', fichier: 'guide.json', liste: 'sections', cle: 'titre', aide: 'Options → Guide du joueur. Une ligne = un paragraphe ; une ligne qui commence par « - » est une puce.'},
  missions: {titre: 'Missions', fichier: 'missions.json', liste: 'missions', resume: x => x.texte || x.id, aide: '{n} dans le texte = le nombre tiré entre min et max.'},
  succes: {titre: 'Médailles', fichier: 'succes.json', liste: 'succes', aide: '« sorte » : le compteur suivi ; « but » : le nombre à atteindre.'},
  fetes: {titre: 'Fêtes', fichier: 'fetes.json', liste: 'fetes', aide: 'Dates (mois-jour), multiplicateurs d\'XP et d\'argent, Animones plus fréquents pendant la fête.'},
  calendrier: {titre: 'Calendrier', fichier: 'calendrier.json', liste: 'evenements', aide: 'Les événements datés (mois-jour) : week-ends d\'XP, de brillants, de raid…'},
  competences: {titre: 'Compétences', fichier: 'competences.json', liste: 'competences'},
  jardin: {titre: 'Jardin', fichier: 'jardin.json', liste: 'plantes', pastille: x => el('span', {class: 'pastille', style: 'background:' + x.couleur}), aide: 'Graine, récolte, durée en minutes, saisons.'},
  recettes: {titre: 'Cuisine et établi', fichier: 'recettes.json', liste: 'recettes', resume: x => x.donne || x.id, aide: 'Ingrédients et ce que ça donne : « objet:nombre », séparés par des virgules.'},
  production: {titre: 'Ranch et production', fichier: 'production.json', liste: 'producteurs', cle: 'espece', resume: x => nomAnimone(x.espece) + ' → ' + x.donne,
    aide: 'Ce que chaque Animone du ranch produit, et toutes les combien d\'heures.'},
  minijeux: {titre: 'Mini-jeux et concours', fichier: 'minijeux.json', liste: 'jeux', aide: 'Les 8 bornes ; les concours de la semaine sont plus bas.'},
  duel: {titre: 'Duel d\'Animones', fichier: 'duel.json', liste: 'dresseurs', cle: 'nom', resume: x => x.nom + ' (' + x.carte + ')',
    aide: 'Les joueurs de cartes des cartes du monde (placés par le jeu) ; règles, boosters et extensions plus bas.'},
};
const FICHIERS = {
  combat: {titre: 'Difficulté et météo des combats', fichier: 'combat.json'},
  boutiques: {titre: 'Boutiques', fichier: 'boutiques.json', aide: 'Ce que vendent les boutiques selon les badges, la Boutique des Exploits (Jetons d\'Exploit) et le marchand ambulant.'},
  monde: {titre: 'Carte du monde', fichier: 'monde.json', aide: 'Régions, zones (place de chaque carte sur la carte du monde) et voyage rapide.'},
  jeu: {titre: 'Départ et règles', fichier: 'jeu.json', aide: 'Le début de la partie, les déplacements, le joueur, les musiques.'},
  village: {titre: 'Village des Joueurs', fichier: 'village.json'},
  collections: {titre: 'Collections', fichier: 'collections.json'},
  maison: {titre: 'Maison', fichier: 'maison.json', aide: 'Façades, sols et murs proposés pour décorer.'},
  couleurs: {titre: 'Couleurs (élevage)', fichier: 'couleurs.json'},
  duelligue: {titre: 'Ligue et draft du Duel', fichier: 'duel-ligue.json'},
  raid: {titre: 'Raid', fichier: 'raid.json', aide: 'L\'Animone géant du week-end : espèce, niveau, PV, jours (0 = dimanche), récompense.'},
  progression: {titre: 'Saison, titres, Nouvelle partie+', fichier: 'progression.json'},
  vivant: {titre: 'Monde vivant', fichier: 'vivant.json', aide: 'Caractères, rubans, évolutions par embranchement, éveil, météo, apprivoisement, styles de combat.'},
};
for (const [k, d] of Object.entries(LISTES)) PAGES[k] = z => pageListe(z, d);
for (const [k, d] of Object.entries(FICHIERS)) PAGES[k] = z => pageFichier(z, d);

PAGES.fichiers = async z => {
  z.append(el('h2', {class: 'titre'}, 'Tous les fichiers JSON'), el('p', {class: 'aide'}, 'Chaque fichier du contenu, en formulaire (ou en JSON brut).'));
  const t = el('table', {class: 't'});
  for (const c of IDX.fichiers) t.append(el('tr', {}, el('td', {}, c), el('td', {},
    el('button', {class: 'b gris petit', onclick: () => { PAGES._fichier = zz => pageFichier(zz, {titre: c, fichier: c}); onglet('_fichier'); }}, 'Formulaire'), ' ',
    el('button', {class: 'b gris petit', onclick: () => { PAGES._fichier = zz => pageBrut(zz, c); onglet('_fichier'); }}, 'JSON'), ' ',
    el('button', {class: 'b gris petit', onclick: () => fenetreVersions(c, () => {})}, 'Versions'))));
  z.append(el('div', {class: 'carte'}, t));
};
async function pageBrut(z, chemin) {
  const f = await ouvrir(chemin);
  const ta = el('textarea', {rows: 30, style: 'font-family:monospace;font-size:.85em', oninput: () => {
    try { f.donnees = JSON.parse(ta.value); err.textContent = ''; changer(chemin); } catch (e) { err.textContent = 'JSON pas valide : ' + e.message; } }}, JSON.stringify(f.donnees, null, 1));
  const err = el('p', {class: 'err'});
  z.append(el('h2', {class: 'titre'}, chemin + ' (JSON)'), err, ta);
}
