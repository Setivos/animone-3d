/* transports.js — la page « Transports » de l'atelier (idée 7 choisie par steve, 2026-12-23) : contenu/transports.json, lu par
   source/transports_donnees.h et source/transports.h. Qui peut porter le héros, le galop, les selles ; la barque et ses embarcadères ;
   le petit train, ses lignes et ses gares. En bas, un plan : on attrape le quai, la barque et la cloche.
   Les modèles (selle-…, barque, cloche-barque, train-…, gare-…) : Modèles 3D → Décors. Un nouveau réglage se décrit dans TR_PARTIES. */
const TR_FAMILLES = [['quadrupede', 'Quatre pattes'], ['dragon', 'Dragon'], ['griffon', 'Griffon'], ['oiseau', 'Oiseau'], ['roulant', 'Roulant'], ['bipede', 'Deux pattes'], ['serpent', 'Serpent'], ['insecte', 'Insecte'], ['poisson', 'Poisson'], ['slime', 'Gelée'], ['tentacules', 'Tentacules'], ['fantome', 'Fantôme']];
const TR_PARTIES = [
  ['monture', '🐎 À dos d\'Animone', 'Ceux dont la fiche dit « monture » portent toujours le héros. On peut en ajouter ici.', {
    actif: {n: 'Actif', a: 'Décoché : le joueur ne peut pas s\'en servir.'}, evolues: {n: 'Les formes évoluées portent aussi', a: 'Seulement celles des squelettes cochés dessous.'}, familles: {n: 'Quels squelettes', ref: 'dl-tr-familles'},
    aussi: {n: 'Portent aussi', ref: 'dl-animones'}, jamais: {n: 'Ne portent jamais', ref: 'dl-animones', a: 'Plus fort que tout le reste.'},
    dosMini: {n: 'Largeur du dos au moins', u: 'mètres', min: 0, max: 0.4, pas: 0.01, a: 'Un tout petit Animone grandit un peu quand il porte le héros.'}, vitesse: {n: 'Vitesse', min: 0.5, max: 2, pas: 0.05, a: '1 = la vitesse normale d\'une monture.'},
    galop: {n: 'Le galop'}, elan: {n: 'Il galope pendant', u: 'secondes', min: 0.5, max: 30, pas: 0.5}, repos: {n: 'Il reprend son souffle en', u: 'secondes', min: 0.5, max: 30, pas: 0.5},
    reglages: {n: 'Ajuster la selle d\'un Animone'}, animone: {n: 'Animone', ref: 'dl-animones'}, taille: {n: 'Sa taille', min: 0.3, max: 2, pas: 0.05}, haut: {n: 'Selle plus haut (ou plus bas)', u: 'mètres', min: -1, max: 1, pas: 0.02}, avant: {n: 'Selle plus en avant (ou en arrière)', u: 'mètres', min: -1, max: 1, pas: 0.02},
    selles: {n: 'Les selles'}, id: {n: 'Nom court', a: 'Ne pas le changer : les parties s\'en servent.'}, modele: {n: 'Modèle 3D', ref: 'dl-decors'}, prix: {n: 'Prix', u: 'pièces', min: 0, max: 20000, pas: 50}, texte: {n: 'Explication'}},
    {reglages: ['+ Ajuster un Animone', {animone: '', taille: 1, haut: 0, avant: 0}], selles: ['+ Une selle', {id: '', nom: '', modele: 'selle-promenade', prix: 1000, texte: ''}]}],
  ['barque', '🛶 La barque', 'Elle attend à chaque embarcadère. On peut y pêcher, et la cloche la rappelle.', {
    actif: {n: 'Il y a des barques'}, vitesse: {n: 'Vitesse', u: 'mètres par seconde', min: 1, max: 9, pas: 0.1}, tourne: {n: 'Elle tourne', min: 0.5, max: 5, pas: 0.1}, glisse: {n: 'Elle démarre', min: 0.3, max: 6, pas: 0.1, a: 'Petit : elle glisse longtemps. Grand : elle répond tout de suite.'},
    rencontres: {n: 'Des Animones sauvages attaquent la barque'}, lieux: {n: 'Les embarcadères'}, carte: {n: 'Carte', ref: 'dl-cartes'}, x: {n: 'Barque : colonne'}, y: {n: 'Barque : ligne'}, angle: {n: 'Tournée de', u: 'degrés', min: -180, max: 180, pas: 5}, clocheX: {n: 'Cloche : colonne', a: '-1 : pas de cloche.'}, clocheY: {n: 'Cloche : ligne'}},
    {lieux: ['+ Un embarcadère', {carte: '', x: 5, y: 5, angle: 0, clocheX: -1, clocheY: -1}]}],
  ['train', '🚂 Le petit train', 'On parle au chef de gare pour partir. Le quai se pose tout seul en haut de la carte.', {
    actif: {n: 'Le petit train roule'}, prix: {n: 'Prix du billet', u: 'pièces', min: 0, max: 1000, pas: 5}, duree: {n: 'Durée du trajet', u: 'secondes', min: 4, max: 60, a: 'On peut toujours passer avec B.'}, passages: {n: 'Il passe en gare toutes les', u: 'secondes', min: 15, max: 600, pas: 5}, arret: {n: 'Il attend au quai', u: 'secondes', min: 2, max: 60},
    visites: {n: 'Seulement vers les villages déjà visités', a: 'Décoché : on peut aller partout dès le début.'}, lignes: {n: 'Les lignes'}, id: {n: 'Nom court', a: 'Les gares s\'en servent.'}, paysage: {n: 'Carte du trajet', ref: 'dl-cartes', a: 'Le paysage qui défile, à changer dans Cartes.'},
    voie: {n: 'Les rails du trajet', a: 'Une courbe en travers de la carte du trajet.'}, y: {n: 'Ligne du milieu', min: 3, max: 40, pas: 0.5}, ampleur: {n: 'Largeur des virages', u: 'mètres', min: 0, max: 6, pas: 0.1}, pas: {n: 'Virages serrés', min: 0.01, max: 0.3, pas: 0.005},
    gares: {n: 'Les gares'}, carte: {n: 'Village', ref: 'dl-cartes'}, ligne: {n: 'Ligne', ref: 'dl-tr-lignes'}, x: {n: 'Le quai commence à la colonne', min: 1, max: 60}, largeur: {n: 'Longueur du quai', u: 'cases', min: 6, max: 12}, chef: {n: 'Nom du chef de gare'}, habit: {n: 'Couleur de sa veste'},
    tenue: {n: 'Sa tenue', a: 'Le texte donné par la page Habitants. Vide : veste et casquette.'}, si: {n: 'Ouverte aussi si', a: 'Un drapeau, par exemple « visite:lac-miroir ». Vide : il faut y être allé.'}, aide: {n: 'Ce qu\'on lit quand elle est fermée', a: 'Vide : « Va d\'abord à pied dans ce village ».'}},
    {lignes: ['+ Une ligne', {id: '', nom: '', paysage: 'trajet-vallee', voie: {y: 13, ampleur: 1.7, pas: 0.085}}], gares: ['+ Une gare', {carte: '', ligne: 'vallee', x: 13, largeur: 7, chef: 'Chef de gare', habit: '#4a5a8a', tenue: '', si: '', aide: ''}]}],
  ['acces', '🥾 Le sentier du Grand Lac', 'Le passage ajouté sur une carte, avec son panneau.', {
    carte: {n: 'Sur la carte', ref: 'dl-cartes'}, x: {n: 'Colonne'}, y: {n: 'Ligne', a: 'Au bord de la carte.'}, vers: {n: 'Il mène à', ref: 'dl-cartes'}, arriveeX: {n: 'Arrivée : colonne'}, arriveeY: {n: 'Arrivée : ligne'}, texte: {n: 'Le panneau dit'}}, {}],
];

/* le plan d'une carte : le quai (glisse le long du haut), la barque, la cloche ; en rouge ce qui n'ira pas dans le jeu */
async function trPlan(z, D, change) {
  const gares = () => (D.train && D.train.gares) || [], lieux = () => (D.barque && D.barque.lieux) || [];
  const cartes = [...new Set([...gares(), ...lieux()].map(o => o.carte).filter(Boolean))]; if (!cartes.length) return;
  const choix = el('select', {id: 'tr-carte'}, ...cartes.map(c => el('option', {value: c}, (IDX.cartes.find(x => x.id === c) || {}).nom || c))), cv = el('canvas', {id: 'tr-plan', style: 'max-width:100%;border-radius:.8em;touch-action:none;cursor:grab'}), info = el('p', {class: 'aide', id: 'tr-info'}), g = cv.getContext('2d');
  let C = null, E = 16, prise = null;
  const larg = q => Math.max(6, Math.min(12, q.largeur || 7)), quai = q => Math.max(1, Math.min(C.largeur - 1 - larg(q), Math.round(q.x || 0)));
  const passage = q => (C.passages || []).some(p => p.y === 0 && p.x >= quai(q) && p.x < quai(q) + larg(q)), maison = q => (C.maisons || []).some(m => m.y <= 1 && m.x + 1 >= quai(q) && m.x - 1 < quai(q) + larg(q)), eau = b => ((C.sol[Math.floor(b.y)] || '')[Math.floor(b.x)]) === '~';
  const dessiner = () => {
    for (let y = 0; y < C.hauteur; y++) for (let x = 0; x < C.largeur; x++) { g.fillStyle = SOLC[(C.sol[y] || '')[x]] || '#7cc24f'; g.fillRect(x * E, y * E, E, E); }
    for (const d of C.decor || []) { g.fillStyle = 'rgba(40,70,40,.35)'; g.beginPath(); g.arc((d.x + .5) * E, (d.y + .5) * E, E * .36, 0, 7); g.fill(); }
    for (const m of C.maisons || []) { g.fillStyle = 'rgba(190,80,60,.65)'; g.fillRect((m.x - 1) * E, (m.y - 1) * E, 3 * E, 3 * E); }
    for (const p of C.passages || []) { g.fillStyle = '#ffd45e'; g.fillRect((p.x + .15) * E, (p.y + .15) * E, .7 * E, .7 * E); }
    g.textAlign = 'center'; g.textBaseline = 'middle'; const soucis = [];
    for (const q of gares().filter(q => q.carte === choix.value)) { const mal = passage(q) ? 'un passage est sous le quai' : maison(q) ? 'une maison est sur le quai' : ''; if (mal) soucis.push(mal);
      g.fillStyle = mal ? 'rgba(220,60,50,.85)' : 'rgba(160,110,64,.9)'; g.fillRect(quai(q) * E, 0, larg(q) * E, E); g.strokeStyle = '#fff'; g.lineWidth = 2; g.strokeRect(quai(q) * E, 0, larg(q) * E, E); g.font = E * 1.1 + 'px sans-serif'; g.fillText('🚉', (quai(q) + 1.5) * E, E * .55); g.fillText('🚂', (quai(q) + larg(q) - 2) * E, E * .55); }
    for (const b of lieux().filter(b => b.carte === choix.value)) { const mal = !eau(b); if (mal) soucis.push('la barque n\'est pas dans l\'eau');
      g.save(); g.translate(b.x * E, b.y * E); g.rotate(-(b.angle || 0) * Math.PI / 180); g.fillStyle = mal ? '#dc3c32' : '#fff3dc'; g.strokeStyle = '#6b4229'; g.lineWidth = 2; g.beginPath(); g.ellipse(0, 0, E * .55, E * 1.05, 0, 0, 7); g.fill(); g.stroke(); g.fillStyle = '#ff9fb8'; g.fillRect(-E * .4, -E * .15, E * .8, E * .3); g.restore();
      if (b.clocheX >= 0) { g.font = E * 1.2 + 'px sans-serif'; g.fillText('🔔', (b.clocheX + .5) * E, (b.clocheY + .5) * E); } }
    info.textContent = soucis.length ? '⚠ ' + soucis.join(', ') + '.' : 'Attrape le quai, la barque ou la cloche pour les déplacer. En jaune : les passages.';
  };
  const lire = async () => { try { C = (await ouvrir('cartes/' + choix.value + '.json')).donnees; } catch (e) { info.textContent = 'La carte « ' + choix.value + ' » ne se lit pas : ' + e.message; return; } E = Math.max(10, Math.min(26, Math.floor(1000 / C.largeur))); cv.width = C.largeur * E; cv.height = C.hauteur * E; dessiner(); };
  const ou = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * C.largeur, (e.clientY - r.top) / r.height * C.hauteur]; };
  cv.onpointerdown = e => { if (!C) return; const [x, y] = ou(e); prise = null;
    for (const b of lieux().filter(b => b.carte === choix.value)) { if (b.clocheX >= 0 && Math.hypot(b.clocheX + .5 - x, b.clocheY + .5 - y) < .9) prise = ['cloche', b]; else if (Math.hypot(b.x - x, b.y - y) < 1.2) prise = ['barque', b, b.x - x, b.y - y]; }
    if (!prise) for (const q of gares().filter(q => q.carte === choix.value)) if (y < 1.6 && x >= quai(q) && x < quai(q) + larg(q)) prise = ['quai', q, quai(q) - x];
    if (prise) { cv.setPointerCapture(e.pointerId); cv.style.cursor = 'grabbing'; } };
  cv.onpointermove = e => { if (!prise) return; const [x, y] = ou(e), [k, o] = prise, b = (v, m) => Math.max(0, Math.min(m, v));
    if (k === 'quai') o.x = Math.max(1, Math.min(C.largeur - 1 - larg(o), Math.round(x + prise[2]))); else if (k === 'cloche') { o.clocheX = b(Math.floor(x), C.largeur - 1); o.clocheY = b(Math.floor(y), C.hauteur - 1); } else { o.x = Math.round(b(x + prise[2], C.largeur) * 10) / 10; o.y = Math.round(b(y + prise[3], C.hauteur) * 10) / 10; }
    change(); dessiner(); };
  cv.onpointerup = cv.onpointercancel = () => { prise = null; cv.style.cursor = 'grab'; };
  choix.onchange = lire; z.append(el('div', {class: 'f-ligne'}, el('label', {}, 'La carte'), el('div', {class: 'f-val'}, choix)), cv, info); await lire();
}

PAGES.transports = async z => {
  const F = 'transports.json', f = await ouvrir(F), D = f.donnees, majLignes = () => natListe('dl-tr-lignes', ((D.train || {}).lignes || []).map(l => ({id: l.id, nom: l.nom}))), change = () => { changer(F); majLignes(); };
  majLignes(); natListe('dl-tr-familles', TR_FAMILLES.map(([id, nom]) => ({id, nom}))); natListe('dl-decors', IDX.decors || []);
  z.append(el('h2', {class: 'titre'}, 'Transports'),
    el('p', {class: 'aide'}, 'Monter sur son Animone, la barque des lacs et le petit train entre les villages. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('cartes')}, '🗺 Changer les cartes'), el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🧊 Changer les modèles'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('transports'))}, 'Versions')));
  for (const [cle, titre, aide, champs, plus] of TR_PARTIES) {
    if (!D[cle] || typeof D[cle] !== 'object') continue;
    const zf = el('div', {}), ctx = {champs: {nom: {n: 'Nom'}, ...champs}, json: false, change, redessiner: () => dessiner()};
    const dessiner = () => { zf.innerHTML = ''; zf.append(objet(D[cle], ctx, 0));
      const b = Object.entries(plus).filter(([k]) => !(D[cle][k] || []).length).map(([k, [n, o]]) => el('button', {class: 'b gris petit', onclick: () => { (D[cle][k] = D[cle][k] || []).push(copie(o)); change(); dessiner(); }}, n)); if (b.length) zf.append(el('div', {class: 'outils'}, ...b)); };
    dessiner(); z.append(el('details', {class: 'carte', open: cle === 'monture' || null, id: 'tr-' + cle}, el('summary', {style: 'font-size:1.2em;font-weight:bold;cursor:pointer'}, titre), el('p', {class: 'aide'}, aide), zf));
  }
  const zp = el('div', {class: 'carte'}, el('h2', {}, '🗺 Le plan : gares et embarcadères')); z.append(zp); await trPlan(zp, D, change);
};
