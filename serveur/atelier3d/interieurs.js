/* interieurs.js : l'onglet Intérieurs (steve, 2026-12-22) : ce qui habille les pièces (contenu/interieurs3d.json, lu par source/interieurs.h) :
   le papier peint, les lambris, les fenêtres, la porte et ce qui est accroché aux murs, les sols et les tapis.
   À côté du formulaire, une vraie pièce en 3D (carte3d.js) montre chaque changement tout de suite. */
'use strict';
const CHAMPS_INTERIEURS = {
  sols: {n: 'Les sols', dico: 1, a: 'La couleur reste celle du sol dans l\'éditeur de cartes : l\'image la teinte.'},
  tapis: {n: 'Les tapis', dico: 1, a: 'Les cases de ce sol qui se touchent forment un seul grand tapis (rond quand il est carré).'},
  paillasson: {n: 'Le paillasson de la porte'}, murs: {n: 'Les murs choisis dans « Décorer » (la maison des joueurs)', dico: 1},
  pieces: {n: 'Les pièces du monde', a: 'La première ligne dont le début correspond au nom de la carte est prise ; la dernière, vide, sert à toutes les autres.'},
  cartes: {n: 'Cartes dont le nom commence par', a: '« boutique » : toutes les boutiques ; vide : toutes les autres pièces.', ref: 'dl-cartes'},
  texture: {n: 'Image', texture: 1}, haut: {n: 'Mur : image', texture: 1}, bas: {n: 'Bas du mur : image', texture: 1, a: 'Vide : pas de lambris.'},
  rep: {n: 'Répétée par mètre', min: 0.25, max: 4, pas: 0.25}, hautRep: {n: 'Mur : répétée par mètre', min: 0.25, max: 4, pas: 0.25}, basRep: {n: 'Bas du mur : répétée par mètre', min: 0.25, max: 4, pas: 0.25},
  couleur: {n: 'Couleur', auto: 'blanc'}, bord: {n: 'Bord', auto: 'de départ'},
  hautCouleur: {n: 'Mur : couleur', auto: 'celle de la carte'}, basCouleur: {n: 'Bas du mur : couleur', auto: 'd\'après le mur'}, baguette: {n: 'Baguette et plinthe', auto: 'd\'après le lambris'},
  basHauteur: {n: 'Hauteur du lambris', u: 'm', min: 0.3, max: 1.6, pas: 0.02},
  fenetre: {n: 'Fenêtre', a: 'Un modèle de Meubles 3D ; « -nuit » est ajouté la nuit s\'il existe. Vide : aucune.', ref: 'dl-meubles3d'}, porte: {n: 'Porte', a: 'Un modèle de Meubles 3D. Vide : une simple ouverture.', ref: 'dl-meubles3d'},
  decors: {n: 'Accroché aux murs', a: 'Des modèles de Meubles 3D, tirés au hasard entre les fenêtres.', ref: 'dl-meubles3d'},
};
PAGES.interieurs = async z => {
  await formes3dCharger();
  let tex = []; try { tex = (await api('textures', {})).textures; TEX3D.dates = Object.fromEntries(tex.map(t => [t.nom, t.date])); } catch (e) {}
  const dl = (i, l) => { let d = $(i); if (!d) { d = el('datalist', {id: i}); document.body.append(d); } d.innerHTML = l.map(x => `<option value="${esc(x)}">`).join(''); };
  dl('dl-textures', tex.map(t => t.nom)); dl('dl-meubles3d', Object.keys(FORMES3D.meubles).sort());
  const pieces = (IDX.cartes || []).filter(c => c.interieur); let carte = null, vue = null;
  const zone = el('div', {}), sel = el('select', {onchange: e => voir(e.target.value).catch(x => toast(x.message))}, ...pieces.map(c => el('option', {value: c.id, selected: c.id === 'boutique' || null}, c.nom || c.id)));
  async function voir(id) {
    carte = (await api('atelier/lire', {chemin: 'cartes/' + id + '.json'})).donnees;
    for (const k of ['decor', 'maisons', 'habitants', 'passages', 'entrees']) if (!Array.isArray(carte[k])) carte[k] = [];
    if (!carte.decors) carte.decors = {};
    if (vue) { vue.invalider(); vue.recentrer(); return; }
    vue = carte3d(zone, {carte: () => carte, id: () => sel.value, choix: () => null, sol: s => SOLC[s] || '#d9b571'}); if (!vue) return;
    let bas = null;
    vue.cv.onpointerdown = e => { bas = {x: e.clientX, y: e.clientY, yaw: vue.V.yaw, pitch: vue.V.pitch, c: vue.V.cible.slice(), pan: e.button === 2 || e.shiftKey}; vue.cv.setPointerCapture(e.pointerId); };
    vue.cv.onpointermove = e => { if (bas) vue.camGlisser(e, bas); }; vue.cv.onpointerup = () => { bas = null; };
    vue.recentrer();
  }
  z.append(el('div', {class: 'carte'}, el('div', {class: 'outils'}, el('b', {}, 'Voir dans : '), sel, el('span', {class: 'aide'}, 'Glisser : tourner · Maj + glisser : déplacer · molette : zoomer. (Fenêtres, porte et cadres : en jeu.)')), zone));
  if (pieces.length) await voir(sel.value);
  await pageFichier(z, {titre: '🛋 Intérieurs', fichier: 'interieurs3d.json', champs: CHAMPS_INTERIEURS, change: d => { FORMES3D.interieurs = d; if (vue) vue.invalider(); },
    aide: 'Les images se changent dans la page d\'admin → Modèles 3D → Textures ; les fenêtres, la porte et les cadres dans Modèles 3D → Meubles. Comme le reste, « Publier » les envoie aux joueurs.'});
};
