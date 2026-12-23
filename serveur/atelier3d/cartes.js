/* cartes.js : l'onglet Cartes (contenu/cartes/<id>.json, le format 3D écrit par tools/convertir_cartes.py)
   Deux vues : la carte en 3D comme dans le jeu (carte3d.js, celle par défaut) ou la vue de dessus case par case.
   Sol (une lettre par case), hauteurs (un chiffre : 1 = le sol, chaque cran en plus = 30 cm), décors, bâtiments (3 x 3 cases),
   habitants, passages, point de départ. Pinceaux, gomme, annuler (Ctrl+Z), et les réglages de la carte. */
'use strict';
const SOLS = [['.', 'herbe', '#7cc24f'], [',', 'herbe fleurie', '#86c95a'], ['=', 'chemin', '#d9b571'], [':', 'sable', '#ecd69c'], ['~', 'eau', '#3d7fb8'],
  ['#', 'dalles', '#bdb6a8'], ['f', 'herbe de forêt', '#4e9a3e'], ['t', 'terre de forêt', '#9a7448'], ['p', 'pont', '#a8794a'], ['g', 'grotte', '#6f6a73'],
  ['c', 'cristaux', '#9a8fc4'], ['m', 'mer', '#2f74b8'], ['n', 'neige', '#f2f6fa'], ['i', 'glace', '#bfe3f2'], ['d', 'sable du désert', '#e8c98a'],
  ['P', 'pavés', '#b3a998'], ['r', 'terre rouge', '#b8673e'], ['v', 'roche volcanique', '#4a3f3d'], ['l', 'lave', '#ff6a1f'], ['M', 'marais', '#5f7a4a'],
  ['o', 'mousse', '#5c9a48'], ['z', 'sable ratissé', '#e3d6b8'], ['w', 'eau du marais', '#4f6f5a'], ['h', 'herbe à pétales', '#9ccf6a'], ['S', 'pavé sombre', '#6f6a66'],
  ['x', 'métal', '#8f99a3'], ['u', 'rouille', '#9a5a34'], ['e', 'cendre', '#7a7470'], ['k', 'herbe morte', '#a8a05a'], ['T', 'terre noire', '#3f342e'],
  ['W', 'eau sombre', '#2a3f52'], ['N', 'néon', '#5a4f8a'], ['O', 'mousse noire', '#3f4f36'], ['R', 'rail', '#7a6a5a'],
  ['a', 'parquet', '#c08a52'], ['b', 'parquet clair', '#dcb07a'], ['j', 'carrelage', '#e8e4dc'], ['q', 'carrelage bleu', '#a8c8e0'], ['s', 'tapis rose', '#e89ab4'],
  ['y', 'tapis bleu', '#6a8fd0'], ['A', 'tapis vert', '#6ab06a'], ['B', 'paillasson', '#a87a4a'], ['C', 'tatami', '#d8cc8a'], ['D', 'pierre', '#a8a29a'],
  ['E', 'parquet sombre', '#7a4f30'], ['F', 'marbre', '#efeae4'], ['G', 'terre battue', '#b8916a'], ['H', 'parquet blanc', '#efe4d0'], ['I', 'parquet acajou', '#8a3f2a'],
  ['J', 'damier', '#d8d4cc'], ['K', 'carrelage vert', '#8ac0a0'], ['L', 'moquette grise', '#9a9a9e'], ['Q', 'moquette violette', '#8a6ab0'], ['U', 'tomettes', '#c8704a'], ['V', 'tapis de Noël', '#c83a3a'], ['Y', 'moquette d\'arcade', '#6a56a8']];
const SOLC = Object.fromEntries(SOLS.map(s => [s[0], s[2]]));
const OUTILS = [['camera', '🎥 Vue'], ['sol', '🖌 Sol'], ['haut', '⛰ Hauteur'], ['decor', '🌳 Décor'], ['maison', '🏠 Bâtiment'], ['habitant', '🧑 Habitant'], ['passage', '🚪 Passage'],
  ['depart', '⭐ Départ'], ['choisir', '👆 Choisir'], ['gomme', '🧽 Gomme']];

// les sortes d'habitants que l'éditeur sait poser (champs de contenu/cartes/<id>.json lus par carteCharger, histoire.h, cartes.h, vie.h, boutiques.h)
const HAB_TYPES = [
  ['parle', '💬 Parle', {}], ['soigne', '❤ Soigne les Animones', {soigne: true}],
  ['marchand', '🛒 Marchand (boutique)', {vend: ['bulle', 'baie-douce']}], ['donne', '🎁 Donne un objet (une fois)', {cadeau: 'baie-douce', cadeauNombre: 1}],
  ['cartes', '🃏 Joueur de cartes', {role: 'cartes', niveau: 5, argent: 200}], ['cartes-champion', '🏆 Champion de cartes', {role: 'cartes-champion', niveau: 20, argent: 1000}],
  ['dresseur', '⚔ Dresseur (combat)', {dresseur: true, equipe: '', argent: 300, vue: 3, vaincu: ['Bien joué !']}],
  ['exploits', '🎖 Boutique des Exploits', {role: 'exploits'}], ['ranch', '🐄 Fermière du ranch', {role: 'ranch'}], ['pension', '🥚 Pension', {role: 'pension'}], ['conservateur', '🏛 Conservateur du musée', {role: 'conservateur'}],
  ...[['accueil', '🎪 Accueil des jeux'], ['course', '🏁 Course d\'Animone'], ['peche', '🎣 Concours de pêche'], ['cuisine', '🍳 Cuisine rapide'], ['cache', '🙈 Cache-cache'], ['danse', '💃 Grand bal'], ['echoppe', '🎁 Échoppe aux tickets']].map(([k, n]) => ['fete-' + k, n, {role: 'fete-' + k}]),
  ['panneau', '🪧 Panneau', {panneau: true}], ['lumiere', '💡 Lumière', {lumiere: '#ffd890', rayon: 180}],
  ['recolte', '🪓 À récolter (arbre, rocher, fleurs)', {recolte: 'arbre'}]];
const HAB_CHAMPS = ['soigne', 'vend', 'cadeau', 'cadeauNombre', 'niveau', 'argent', 'dresseur', 'equipe', 'vue', 'vaincu', 'panneau', 'regard', 'lumiere', 'rayon', 'vacille', 'recolte'];
const HAB_ROLES = ['cartes', 'cartes-champion', 'exploits', 'ranch', 'pension', 'conservateur', 'fete-accueil', 'fete-course', 'fete-peche', 'fete-cuisine', 'fete-cache', 'fete-danse', 'fete-echoppe'];
// les objets spéciaux (ils ont leur propre fiche dans le formulaire)
const HAB_SPECIAUX = ['coffre', 'objet', 'animone', 'barriere', 'interrupteur', 'plaque', 'arbuste', 'obstacle', 'source', 'rocher', 'message', 'scene', 'lumiere',
  'atelier', 'filon', 'boite', 'vitrine', 'minijeu', 'concours', 'missions', 'raid', 'ferme', 'musee'];
const HAB_ACTIONS = [['immobile', '🧍 Reste sur place'], ['regarde', '👀 Regarde autour de lui'], ['hasard', '🎲 Marche au hasard'], ['trajet', '🛤 Suit un trajet']];
function habTypeDe(h) {
  if (h.recolte) return 'recolte'; if (h.lumiere) return 'lumiere'; if (h.panneau) return 'panneau'; if (h.dresseur) return 'dresseur';
  if (HAB_ROLES.includes(h.role)) return h.role;
  if (Array.isArray(h.vend) && h.vend.length) return 'marchand'; if (h.cadeau) return 'donne'; if (h.soigne) return 'soigne';
  return 'parle';
}

let RECOLTES = [];      // les sortes de craft3d.json → recolte
PAGES.cartes = async z => {
  try { RECOLTES = (await ouvrir('craft3d.json')).donnees.recolte.sortes || []; } catch (e) { RECOLTES = []; }
  let id = location.hash.split('/')[1] || (IDX.cartes.find(c => c.id === 'bourg-trefle') || IDX.cartes[0] || {}).id, f = null, chemin = '';
  let vue = localStorage.getItem('atelier-vue-cartes') || '3d', v3d = null, survolXY = null, traceTrajet = false;
  // les tenues des habitants : apparence3d.json (les pièces) et pnj3d.json (l'apparence de chacun, enregistrée avec la carte)
  let AP = {}, pnj = null;
  try { AP = (await api('atelier/lire', {chemin: 'apparence3d.json'})).donnees || {}; } catch (e) {}
  try { pnj = await ouvrir('pnj3d.json'); } catch (e) { pnj = OUVERTS['pnj3d.json'] = {donnees: {}, version: '', change: false}; }
  const PNJ = () => { const d = pnj.donnees; d.habitants = d.habitants || {}; d.noms = d.noms || {}; return d; };
  const cleHab = h => id + ':' + h.id;
  const lookTexteDe = h => PNJ().habitants[cleHab(h)] || PNJ().noms[h.nom] || '';
  const lookDe = h => { const t = lookTexteDe(h); return t ? habLire(t) : {cheveux: {piece: '', coul: h.cheveux || '#6b3b1f'}, haut: {piece: '', coul: h.habit || '#4f7d3c'}}; };
  const lookCache = {};
  function lookTriangles(h) {
    if (typeof habFormes !== 'function' || !AP.pieces) return null;
    const k = lookTexteDe(h) || ('defaut:' + h.cheveux + h.habit);
    return lookCache[k] || (lookCache[k] = habTriangles(habFormes(AP, lookDe(h))));
  }
  let outil = 'sol', solC = '.', hautV = '+', decorT = 'arbre', maisonT = 'maison', pinceau = 1, zoom = 26, choix = null, hist = [], futur = [];
  const cv = el('canvas', {style: 'display:block;cursor:crosshair;touch-action:none;border-radius:.4em'});
  const zone = el('div', {style: 'overflow:auto;max-height:calc(100vh - 250px);background:#2b2236;border-radius:.5em;padding:6px'});
  const zOutils = el('div', {class: 'outils'}), zPal = el('div', {class: 'outils', style: 'flex-wrap:wrap'}), zFiche = el('div'), zReg = el('div', {class: 'carte'});
  const C = () => f.donnees;
  const L = () => +C().largeur, H = () => +C().hauteur;
  const ch = () => changer(chemin);
  const memo = () => { hist.push(JSON.stringify(C())); if (hist.length > 100) hist.shift(); futur = []; };
  function annuler() { if (!hist.length) return; futur.push(JSON.stringify(C())); f.donnees = JSON.parse(hist.pop()); ch(); choix = null; tout(); }
  function refaire() { if (!futur.length) return; hist.push(JSON.stringify(C())); f.donnees = JSON.parse(futur.pop()); ch(); tout(); }

  // ---------------------------------------------------------------- le dessin de la carte (vue 3D, ou vue de dessus)
  function dessiner() { if (vue === '3d' && v3d) { v3d.invalider(); if (survolXY) v3d.survol(casesPinceau(...survolXY)); } else dessiner2D(); }
  function dessiner2D() {
    const c = C(), Z = zoom, g = cv.getContext('2d');
    cv.width = L() * Z; cv.height = H() * Z;
    for (let y = 0; y < H(); y++) for (let x = 0; x < L(); x++) {
      const s = (c.sol[y] || '')[x] || '.', h = parseInt((c.hauteurs[y] || '')[x] || '1');
      g.fillStyle = SOLC[s] || '#7cc24f'; g.fillRect(x * Z, y * Z, Z, Z);
      if (h !== 1) { g.fillStyle = h > 1 ? 'rgba(255,255,255,' + Math.min(.5, (h - 1) * .14) + ')' : 'rgba(0,0,40,.25)'; g.fillRect(x * Z, y * Z, Z, Z); }
      if (Z >= 18 && h !== 1) { g.fillStyle = '#0008'; g.font = (Z * .38) + 'px sans-serif'; g.fillText(h, x * Z + 2, y * Z + Z * .4); }
    }
    g.strokeStyle = 'rgba(0,0,0,.08)'; g.lineWidth = 1;
    for (let x = 0; x <= L(); x++) { g.beginPath(); g.moveTo(x * Z + .5, 0); g.lineTo(x * Z + .5, H() * Z); g.stroke(); }
    for (let y = 0; y <= H(); y++) { g.beginPath(); g.moveTo(0, y * Z + .5); g.lineTo(L() * Z, y * Z + .5); g.stroke(); }
    const bloque = t => (c.decors[t] || {}).bloque, herbe = t => (c.decors[t] || {}).herbe;
    for (const d of c.decor) {
      const cx = d.x * Z + Z / 2, cy = d.y * Z + Z / 2;
      if (herbe(d.type)) { g.fillStyle = '#2f7a2a'; for (let k = 0; k < 3; k++) g.fillRect(d.x * Z + Z * (.2 + k * .25), d.y * Z + Z * .3, Z * .1, Z * .5); continue; }
      g.fillStyle = /arbre|sapin|palmier|bambou|cerisier/.test(d.type) ? '#2e6b2a' : /fleur/.test(d.type) ? '#f4a3c8' : /rocher|pierre|caillou/.test(d.type) ? '#8a8378' : bloque(d.type) ? '#6b4a2a' : '#c9a24a';
      g.beginPath(); g.arc(cx, cy, Z * (bloque(d.type) ? .38 : .22), 0, 7); g.fill();
      if (choix && choix.l === 'decor' && c.decor[choix.i] === d) { g.strokeStyle = '#fff'; g.lineWidth = 2; g.stroke(); }
    }
    for (const m of c.maisons) {
      g.fillStyle = 'rgba(200,85,61,.85)'; g.fillRect((m.x - 1) * Z + 2, (m.y - 1) * Z + 2, 3 * Z - 4, 3 * Z - 4);
      g.fillStyle = '#fff'; g.font = 'bold ' + Math.max(9, Z * .42) + 'px sans-serif'; g.fillText(m.type.slice(0, 12), (m.x - 1) * Z + 4, m.y * Z + Z * .6);
      if (choix && choix.l === 'maisons' && c.maisons[choix.i] === m) { g.strokeStyle = '#fff'; g.lineWidth = 3; g.strokeRect((m.x - 1) * Z + 2, (m.y - 1) * Z + 2, 3 * Z - 4, 3 * Z - 4); }
    }
    for (const e of c.entrees || []) { g.fillStyle = '#222'; g.fillRect(e.x * Z + Z * .2, e.y * Z + Z * .2, Z * .6, Z * .6); }
    for (const p of c.passages) {
      g.fillStyle = 'rgba(59,95,176,.85)'; g.fillRect(p.x * Z + 2, p.y * Z + 2, Z - 4, Z - 4);
      if (choix && choix.l === 'passages' && c.passages[choix.i] === p) { g.strokeStyle = '#fff'; g.lineWidth = 3; g.strokeRect(p.x * Z + 2, p.y * Z + 2, Z - 4, Z - 4); }
    }
    g.font = Math.max(9, Z * .4) + 'px sans-serif';
    const vus = new Set();
    for (const p of c.passages) { const k = p.carte; if (vus.has(k)) continue; vus.add(k); g.fillStyle = '#fff'; g.fillText('→ ' + k, p.x * Z + Z, p.y * Z + Z * .7); }
    for (const h of c.habitants) {
      const cx = (+h.x + .5) * Z, cy = (+h.y + .5) * Z;
      g.fillStyle = h.dresseur ? '#c8553d' : h.panneau ? '#8a5a2b' : h.coffre ? '#d9a520' : '#3b5fb0';
      g.beginPath(); g.arc(cx, cy, Z * .36, 0, 7); g.fill();
      g.strokeStyle = choix && choix.l === 'habitants' && c.habitants[choix.i] === h ? '#fff' : '#0006'; g.lineWidth = choix && c.habitants[choix.i] === h ? 3 : 1; g.stroke();
      if (Z >= 16) { g.fillStyle = '#fff'; g.font = 'bold ' + (Z * .4) + 'px sans-serif'; g.fillText(h.panneau ? '!' : h.coffre ? '◆' : (h.nom || '?')[0], cx - Z * .13, cy + Z * .14); }
    }
    const hs = choix && choix.l === 'habitants' && c.habitants[choix.i];      // le trajet de l'habitant choisi
    if (hs && Array.isArray(hs.trajet) && hs.trajet.length) {
      g.strokeStyle = '#e8743b'; g.lineWidth = 3; g.beginPath();
      hs.trajet.forEach((q, i) => { const px = (q[0] + .5) * Z, py = (q[1] + .5) * Z; if (i) g.lineTo(px, py); else g.moveTo(px, py); });
      if (hs.boucle !== false && hs.trajet.length > 2) g.closePath(); g.stroke();
      g.fillStyle = '#e8743b'; for (const q of hs.trajet) { g.beginPath(); g.arc((q[0] + .5) * Z, (q[1] + .5) * Z, Z * .15, 0, 7); g.fill(); }
    }
    if (Array.isArray(c.depart)) { g.fillStyle = '#ffd84a'; g.font = 'bold ' + Z * .8 + 'px sans-serif'; g.fillText('★', c.depart[0] * Z + Z * .1, c.depart[1] * Z + Z * .8); }
  }

  // ---------------------------------------------------------------- les pinceaux
  const dans = (x, y) => x >= 0 && y >= 0 && x < L() && y < H();
  const setCar = (cle, x, y, car) => { const r = C()[cle][y]; if (r[x] !== car) C()[cle][y] = r.slice(0, x) + car + r.slice(x + 1); };
  const trouver = (l, x, y) => (C()[l] || []).findIndex(o => Math.floor(+o.x) === x && Math.floor(+o.y) === y);
  const trouverMaison = (x, y) => C().maisons.findIndex(m => Math.abs(m.x - x) <= 1 && Math.abs(m.y - y) <= 1);
  // les cases que touche le pinceau autour de (x, y)
  function casesPinceau(x, y) {
    const r = Math.floor((pinceau - 1) / 2), pair = outil === 'sol' || outil === 'haut' ? (pinceau % 2 ? 0 : 1) : 0, l = [];
    if (!['sol', 'haut', 'decor'].includes(outil)) return [[x, y]];
    for (let dy = -r; dy <= r + pair; dy++) for (let dx = -r; dx <= r + pair; dx++) if (dans(x + dx, y + dy)) l.push([x + dx, y + dy]);
    return l;
  }
  let dejaTouche = new Set();     // « monter » / « descendre » : une seule fois par case et par coup de pinceau
  function appliquer(x, y, premier) {
    const c = C(), r = Math.floor((pinceau - 1) / 2);
    if (premier) dejaTouche = new Set();
    if (outil === 'sol' || outil === 'haut') {
      for (const [cx, cy] of casesPinceau(x, y)) {
        if (outil === 'sol') { setCar('sol', cx, cy, solC); continue; }
        if (hautV === '+' || hautV === '-') {
          if (dejaTouche.has(cx + ',' + cy)) continue; dejaTouche.add(cx + ',' + cy);
          const h = parseInt((c.hauteurs[cy] || '')[cx] || '1') || 0;
          setCar('hauteurs', cx, cy, String(Math.max(0, Math.min(9, h + (hautV === '+' ? 1 : -1)))));
        } else setCar('hauteurs', cx, cy, String(hautV));
      }
      return true;
    }
    if (outil === 'decor') {
      for (let dy = -r; dy <= r; dy++) for (let dx = -r; dx <= r; dx++) if (dans(x + dx, y + dy)) {
        const i = trouver('decor', x + dx, y + dy);
        if (i >= 0) c.decor[i].type = decorT; else c.decor.push({type: decorT, x: x + dx, y: y + dy});
      }
      if (!c.decors[decorT]) c.decors[decorT] = {};
      return true;
    }
    if (!premier) return false;
    if (outil === 'gomme') {
      for (const l of ['habitants', 'passages', 'decor', 'entrees']) { const i = trouver(l, x, y); if (i >= 0) { c[l].splice(i, 1); return true; } }
      const m = trouverMaison(x, y); if (m >= 0) { c.maisons.splice(m, 1); return true; }
      return false;
    }
    if (outil === 'maison') { c.maisons.push({type: maisonT, x, y}); choix = {l: 'maisons', i: c.maisons.length - 1}; return true; }
    if (outil === 'habitant') {
      const ids = c.habitants.map(h => h.id || 0);
      c.habitants.push({nom: 'Habitant', x, y, id: Math.max(0, ...ids) + 1, cheveux: '#3a2a1a', habit: '#3b5fb0', texte: ['Bonjour !']});
      choix = {l: 'habitants', i: c.habitants.length - 1}; return true;
    }
    if (outil === 'passage') {
      const dernier = c.passages[c.passages.length - 1];
      c.passages.push({x, y, carte: dernier ? dernier.carte : '', vx: dernier ? dernier.vx : 1, vy: dernier ? dernier.vy : 1});
      choix = {l: 'passages', i: c.passages.length - 1}; return true;
    }
    if (outil === 'depart') { c.depart = [x, y]; return true; }
    return false;
  }
  function choisirCase(x, y) {
    for (const l of ['habitants', 'passages', 'decor', 'entrees']) { const i = trouver(l, x, y); if (i >= 0) { choix = {l, i}; return; } }
    const m = trouverMaison(x, y); choix = m >= 0 ? {l: 'maisons', i: m} : null;
  }
  // la souris (ou le doigt), la même pour les deux vues ; caseDe(e) : la case sous la souris, ou null
  let appui = null;
  const caseDe = e => {
    if (vue === '3d' && v3d) return v3d.caseSous(e, appui && appui.planH);
    const r = cv.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / zoom), y = Math.floor((e.clientY - r.top) / zoom);
    return dans(x, y) ? [x, y] : null;
  };
  function choisirIci(x, y) { traceTrajet = false; choisirCase(x, y); appui = {deplacer: choix && ['habitants', 'passages', 'decor', 'maisons'].includes(choix.l), x, y, memo: false}; dessiner(); fiche(); }
  function appuyer(e, cible) {
    if (vue === '3d' && v3d && (outil === 'camera' || e.button === 1 || e.button === 2 || e.shiftKey)) {   // tourner (clic droit), déplacer (Maj, clic du milieu)
      cible.setPointerCapture(e.pointerId);
      appui = {cam: true, pan: e.button === 1 || e.shiftKey, droit: e.button === 2, x: e.clientX, y: e.clientY, yaw: v3d.V.yaw, pitch: v3d.V.pitch, c: v3d.V.cible.slice(), bouge: false};
      return;
    }
    const xy = caseDe(e); if (!xy) return; const [x, y] = xy;
    cible.setPointerCapture(e.pointerId);
    if (traceTrajet && choix && choix.l === 'habitants' && C().habitants[choix.i] && e.button === 0) {   // tracer le trajet de l'habitant choisi
      memo(); const h = C().habitants[choix.i]; if (!Array.isArray(h.trajet)) h.trajet = [];
      const der = h.trajet[h.trajet.length - 1]; if (!der || der[0] !== x || der[1] !== y) h.trajet.push([x, y]);
      ch(); dessiner(); fiche(); return;
    }
    if (outil === 'choisir' || e.button === 2) { choisirIci(x, y); return; }
    const avant = JSON.stringify(C());
    // le pinceau des hauteurs glisse sur le plan de la première case (sinon la case sous la souris change quand le sol monte)
    const planH = vue === '3d' && outil === 'haut' ? hauteurNiv(parseInt((C().hauteurs[y] || '')[x] || '1') || 0) : null;
    if (appliquer(x, y, true)) { hist.push(avant); futur = []; ch(); dessiner(); fiche(); }
    appui = {x, y, planH};
  }
  function glisser(e) {
    if (appui && appui.cam) {
      if (Math.abs(e.clientX - appui.x) + Math.abs(e.clientY - appui.y) > 4) appui.bouge = true;
      if (appui.bouge) v3d.camGlisser(e, appui); return;
    }
    const xy = caseDe(e);
    if (vue === '3d' && v3d) { const k = xy ? xy.join() : ''; if (k !== (survolXY || []).join()) { survolXY = xy; v3d.survol(xy ? casesPinceau(...xy) : []); } }
    if (!appui || !xy) return; const [x, y] = xy; if (x === appui.x && y === appui.y) return;
    if (appui.deplacer) {      // faire glisser l'élément choisi
      if (!appui.memo) { memo(); appui.memo = true; }
      const o = C()[choix.l][choix.i]; o.x = x; o.y = y; ch();
    } else if (['sol', 'haut', 'decor'].includes(outil)) appliquer(x, y, false), ch();
    appui.x = x; appui.y = y; dessiner();
  }
  function lacher(e) {
    if (appui && appui.cam && appui.droit && !appui.bouge) { appui = null; const xy = caseDe(e); if (xy) { choisirIci(...xy); appui = null; } return; }   // clic droit sans glisser : choisir
    if (appui && appui.deplacer) fiche(); appui = null;
  }
  cv.onpointerdown = e => appuyer(e, cv); cv.onpointermove = glisser; cv.onpointerup = lacher;
  cv.oncontextmenu = e => e.preventDefault();
  zone.onwheel = e => { if (vue === '3d' || !e.ctrlKey) return; e.preventDefault(); zoom = Math.max(8, Math.min(48, zoom + (e.deltaY < 0 ? 2 : -2))); dessiner(); };
  // le décor de saison à l'écran (saisons.js) : aucun pour travailler, ou une saison pour voir
  const SAISONS = ((await api('atelier/lire', {chemin: 'saisons3d.json'}).catch(() => ({donnees: {}}))).donnees || {}).saisons || []; let saisonVue = 'non';
  async function montrerVue(v) {
    vue = v; localStorage.setItem('atelier-vue-cartes', v); zone.innerHTML = ''; survolXY = null;
    if (v === '3d') {
      await formes3dCharger();
      v3d = carte3d(zone, {carte: C, id: () => id, choix: () => choix, sol: s => SOLC[s] || '#7cc24f', look: lookTriangles, saison: () => ({liste: SAISONS, voulu: saisonVue})});
      if (!v3d) { vue = 'dessus'; zone.append(cv); }
      else {
        zone.style.overflow = 'hidden';
        v3d.cv.onpointerdown = e => appuyer(e, v3d.cv); v3d.cv.onpointermove = glisser; v3d.cv.onpointerup = lacher;
        v3d.cv.onpointerleave = () => { if (!appui) { survolXY = null; v3d.survol([]); } };
        v3d.recentrer();
      }
    } else { v3d = null; zone.style.overflow = 'auto'; zone.append(cv); if (outil === 'camera') outil = 'sol'; }
    barre(); dessiner();
  }

  // ---------------------------------------------------------------- la barre d'outils, les palettes
  function barre() {
    zOutils.innerHTML = '';
    zOutils.append(el('button', {class: 'b petit' + (vue === '3d' ? '' : ' gris'), title: 'La carte comme dans le jeu', onclick: () => montrerVue('3d')}, '🧊 3D'),
      el('button', {class: 'b petit' + (vue === '3d' ? ' gris' : ''), title: 'La carte vue de dessus, case par case', onclick: () => montrerVue('dessus')}, '🗺 Dessus'), el('span', {class: 'aide'}, ' │ '));
    for (const [o, t] of OUTILS) if (o !== 'camera' || vue === '3d') zOutils.append(el('button', {class: 'b petit' + (o === outil ? '' : ' gris'), onclick: () => { outil = o; barre(); }}, t));
    zOutils.append(el('span', {class: 'aide'}, ' Pinceau'), el('select', {onchange: e => { pinceau = +e.target.value; }}, ...[1, 2, 3, 5].map(n => el('option', {value: n, selected: n === pinceau}, n + '×' + n))),
      el('button', {class: 'b gris petit', title: 'Ctrl+Z', onclick: annuler}, '↶'), el('button', {class: 'b gris petit', title: 'Ctrl+Y', onclick: refaire}, '↷'),
      ...(vue === '3d' && v3d ? [el('button', {class: 'b gris petit', title: 'Tourner la vue', onclick: () => v3d.tourner(-Math.PI / 4)}, '⟲'), el('button', {class: 'b gris petit', title: 'Tourner la vue', onclick: () => v3d.tourner(Math.PI / 4)}, '⟳'),
        el('button', {class: 'b gris petit', title: 'Voir toute la carte', onclick: () => v3d.recentrer()}, '⌖'),
        el('select', {title: 'Voir la carte avec son décor de saison (rien n\'est changé dans la carte)', onchange: e => { saisonVue = e.target.value; dessiner(); }}, ...[['non', '🍂 sans saison'], ['aujourdhui', "aujourd'hui"], ...SAISONS.map(s => [s.id, s.nom])].map(([v, n]) => el('option', {value: v, selected: v === saisonVue}, n)))] : []),
      el('button', {class: 'b gris petit', onclick: () => { if (vue === '3d' && v3d) { v3d.V.dist = Math.min(160, v3d.V.dist * 1.25); v3d.V.pickSale = true; v3d.dessiner(); } else { zoom = Math.max(8, zoom - 4); dessiner(); } }}, '−'),
      el('button', {class: 'b gris petit', onclick: () => { if (vue === '3d' && v3d) { v3d.V.dist = Math.max(3, v3d.V.dist * .8); v3d.V.pickSale = true; v3d.dessiner(); } else { zoom = Math.min(48, zoom + 4); dessiner(); } }}, '+'));
    zPal.innerHTML = '';
    if (outil === 'sol') {
      const inter = !!C().interieur;
      for (const [s, n, col] of SOLS) { const i = SOLS.findIndex(q => q[0] === 'a'), estInt = SOLS.findIndex(q => q[0] === s) >= i;
        if (estInt !== inter && !zPal.dataset.tous) continue;
        zPal.append(el('button', {class: 'b petit gris', title: n + ' (« ' + s + ' »)', style: 'background:' + col + ';color:' + (/^#[0-5]/.test(col) ? '#fff' : '#222') + ';' + (s === solC ? 'outline:3px solid #e8743b' : ''),
          onclick: () => { solC = s; barre(); }}, n)); }
      zPal.append(el('button', {class: 'b petit gris', onclick: () => { zPal.dataset.tous = zPal.dataset.tous ? '' : '1'; barre(); }}, zPal.dataset.tous ? 'moins de sols' : 'tous les sols'));
    } else if (outil === 'haut') {
      zPal.append(el('button', {class: 'b petit' + (hautV === '+' ? '' : ' gris'), title: 'Chaque case peinte monte d\'un cran', onclick: () => { hautV = '+'; barre(); }}, '▲ Monter'),
        el('button', {class: 'b petit' + (hautV === '-' ? '' : ' gris'), title: 'Chaque case peinte descend d\'un cran', onclick: () => { hautV = '-'; barre(); }}, '▼ Descendre'),
        el('span', {class: 'aide'}, ' ou une hauteur :'));
      for (let h = 0; h <= 9; h++) zPal.append(el('button', {class: 'b petit' + (h === hautV ? '' : ' gris'), title: h === 0 ? 'un creux (sous l\'eau)' : h === 1 ? 'le sol' : ((h - 1) * 30) + ' cm au-dessus du sol', onclick: () => { hautV = h; barre(); }}, String(h)));
      zPal.append(el('span', {class: 'aide'}, '1 = le sol, chaque cran = 30 cm (9 = 2,40 m). Une marche d\'un cran se monte à pied ; deux crans d\'un coup font une falaise.'));
    } else if (outil === 'decor') {
      zPal.append(el('span', {class: 'aide'}, 'Décor :'), el('input', {type: 'text', list: 'dl-decors', value: decorT, oninput: e => { decorT = e.target.value.trim() || 'arbre'; }}),
        el('span', {class: 'aide'}, (C().decors[decorT] || {}).bloque ? 'bloque le passage' : (C().decors[decorT] || {}).herbe ? 'hautes herbes : rencontres' : ''));
    } else if (outil === 'maison') {
      zPal.append(el('span', {class: 'aide'}, 'Bâtiment (3 × 3 cases autour du clic) :'), el('input', {type: 'text', list: 'dl-maisons', value: maisonT, oninput: e => { maisonT = e.target.value.trim() || 'maison'; }}));
    } else zPal.append(el('span', {class: 'aide'}, {camera: 'Glisser : tourner la vue ; Maj + glisser : la déplacer ; molette : zoomer. (Avec les autres outils : clic droit glissé pour tourner, clic du milieu pour déplacer.)', habitant: 'Clic : un nouvel habitant (sa fiche s\'ouvre à droite : texte, dresseur, boutique, coffre, panneau…).',
      passage: 'Clic : un passage vers une autre carte (carte, et la case d\'arrivée vx, vy).', depart: 'Clic : la case où l\'on arrive (voyage rapide, nouvelle partie).',
      choisir: 'Clic : choisir un élément pour voir sa fiche ; le faire glisser pour le déplacer (clic droit marche aussi avec les autres outils).',
      gomme: 'Clic : enlève l\'habitant, le passage, le décor ou le bâtiment de la case.'}[outil] || ''));
  }

  // ---------------------------------------------------------------- la fiche de l'élément choisi, les réglages de la carte
  function fiche() {
    zFiche.innerHTML = '';
    if (!choix || !C()[choix.l] || !C()[choix.l][choix.i]) { zFiche.append(el('p', {class: 'aide'}, 'Outil « Choisir » ou clic droit sur un élément pour voir sa fiche.')); return; }
    const o = C()[choix.l][choix.i];
    zFiche.append(el('h3', {style: 'margin:.2em 0'}, {habitants: 'Habitant', passages: 'Passage', decor: 'Décor', maisons: 'Bâtiment', entrees: 'Entrée'}[choix.l] + ' (' + o.x + ', ' + o.y + ')'),
      ['decor', 'maisons', 'habitants'].includes(choix.l) ? ficheTourner(o) : '',
      choix.l === 'decor' ? ficheTraversable(o) : '', choix.l === 'maisons' ? ficheEnseigne(o) : '',
      choix.l === 'decor' ? el('div', {class: 'outils'}, el('b', {}, 'Saison : '), el('select', {onchange: e => { memo(); if (e.target.value) o.saison = e.target.value; else delete o.saison; ch(); dessiner(); fiche(); }},
        ...[['', 'toute l\'année'], ...SAISONS.map(s => [s.id, 'seulement : ' + s.nom])].map(([v, n]) => el('option', {value: v, selected: v === (o.saison || '')}, n)))) : '',
      choix.l === 'habitants' ? ficheHabitant(o) : '',
      el('details', {open: choix.l !== 'habitants'}, el('summary', {class: 'aide', style: 'cursor:pointer'}, 'Tous les champs'),
      objet(o, {change: () => { ch(); dessiner(); }, redessiner: fiche}, 0)),
      el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => { memo(); C()[choix.l].splice(choix.i, 1); choix = null; ch(); dessiner(); fiche(); }}, 'Enlever'),
        choix.l === 'habitants' ? el('button', {class: 'b gris petit', onclick: () => { memo(); const c = copie(o); c.x = +o.x + 1; c.id = Math.max(0, ...C().habitants.map(h => h.id || 0)) + 1; C().habitants.push(c); choix = {l: 'habitants', i: C().habitants.length - 1}; ch(); dessiner(); fiche(); }}, 'Dupliquer') : '',
        choix.l === 'passages' && IDX.cartes.some(c => c.id === o.carte) ? el('button', {class: 'b gris petit', onclick: () => choisirCarte(o.carte)}, 'Aller à ' + o.carte) : ''));
  }
  // ---------------------------------------------------------------- tourner un décor, un bâtiment, un habitant (« angle » en degrés)
  const pasAngle = () => choix && choix.l === 'maisons' ? 90 : 45;
  function tourner(o, sens) {
    if (!o) return; memo();
    const a = typeof o.angle === 'number' ? o.angle : choix.l === 'habitants' ? Math.round(habAngle(o) * 180 / Math.PI / 45) * 45 : 0;
    o.angle = ((a + sens * pasAngle()) % 360 + 360) % 360; ch(); dessiner(); fiche();
  }
  function ficheTourner(o) {
    const a = typeof o.angle === 'number' ? o.angle + '°' : choix.l === 'decor' ? 'au hasard (comme le jeu)' : choix.l === 'maisons' ? '0°' : 'de départ';
    return el('div', {class: 'outils'}, el('b', {}, 'Sens : '), el('span', {}, a),
      el('button', {class: 'b gris petit', title: 'Touche R', onclick: () => tourner(o, -1)}, '↺'), el('button', {class: 'b gris petit', title: 'Touche Maj + R', onclick: () => tourner(o, 1)}, '↻'),
      typeof o.angle === 'number' ? el('button', {class: 'b gris petit', onclick: () => { memo(); delete o.angle; ch(); dessiner(); fiche(); }}, 'Sens de départ') : '',
      el('span', {class: 'aide'}, choix.l === 'maisons' ? 'quart de tour' : '45° par clic'));
  }
  // ---------------------------------------------------------------- l'enseigne d'un bâtiment (décors « enseigne-… » ; sinon d'après la porte : enseigneDe de interieurs.h)
  function ficheEnseigne(o) {
    const auto = enseigneDe(C(), Object.assign({}, o, {enseigne: ''}));
    return el('div', {class: 'outils'}, el('b', {}, 'Enseigne : '),
      el('select', {onchange: e => { memo(); if (e.target.value) o.enseigne = e.target.value; else delete o.enseigne; ch(); dessiner(); fiche(); }},
        [['', 'd\'après la porte (' + (auto || 'aucune') + ')'], ['-', 'aucune'], ...(IDX.enseignes || []).map(x => [x, x])].map(([v, t]) => el('option', {value: v, selected: v === (o.enseigne || '') || null}, t))),
      el('span', {class: 'aide'}, 'Modèles 3D → Décors → « enseigne-… » pour les changer ou en créer.'));
  }
  // ---------------------------------------------------------------- un décor qu'on traverse ou non (« traversable » ; sinon celui du modèle)
  function ficheTraversable(o) {
    const v = o.traversable === true ? 'oui' : o.traversable === false ? 'non' : '';
    return el('div', {class: 'outils'}, el('b', {}, 'Traversable : '),
      el('select', {onchange: e => { memo(); if (e.target.value === 'oui') o.traversable = true; else if (e.target.value === 'non') o.traversable = false; else delete o.traversable; ch(); fiche(); }},
        ...[['', 'comme le modèle (Modèles 3D)'], ['oui', 'oui, on passe au travers'], ['non', 'non, on bute contre lui']].map(([k, t]) => el('option', {value: k, selected: k === v}, t))),
      el('span', {class: 'aide'}, 'Sinon, le joueur bute contre ses formes (on tourne autour d\'un lampadaire).'));
  }
  // ---------------------------------------------------------------- un habitant : son type, ce qu'il fait, sa tenue
  function ficheHabitant(h) {
    const boite = el('div', {class: 'f-tab'});
    const special = HAB_SPECIAUX.find(k => k !== 'lumiere' && h[k] !== undefined && h[k] !== false);
    const majH = () => { ch(); dessiner(); fiche(); };
    if (special) { boite.append(el('p', {class: 'aide'}, 'Objet spécial : « ' + special + ' » (ses champs sont plus bas).')); return boite; }
    // le type
    const t = habTypeDe(h);
    boite.append(el('div', {class: 'f-ligne'}, el('label', {}, 'Type'), el('select', {onchange: e => {
      memo();
      for (const k of HAB_CHAMPS) delete h[k]; if (HAB_ROLES.includes(h.role)) delete h.role;
      const def = copie((HAB_TYPES.find(x => x[0] === e.target.value) || [0, 0, {}])[2]);
      if (e.target.value === 'dresseur' && !def.equipe) def.equipe = ((IDX.animones[0] || {}).id || 'animone') + ':5';
      Object.assign(h, def);
      if (['dresseur', 'panneau', 'lumiere', 'recolte'].includes(e.target.value)) { delete h.action; delete h.trajet; delete h.rayon; }
      majH(); }}, ...HAB_TYPES.map(([k, n]) => el('option', {value: k, selected: k === t}, n)))));
    const champ = (titre, cle, type, aide) => el('div', {class: 'f-ligne'}, el('label', {}, titre), el('div', {},
      type === 'liste' ? el('input', {type: 'text', value: (h[cle] || []).join(', '), oninput: e => { h[cle] = e.target.value.split(',').map(s => s.trim()).filter(Boolean); ch(); }})
      : el('input', {type: type === 'nombre' ? 'number' : 'text', list: type === 'objet' ? 'dl-objets' : undefined, value: h[cle] ?? '',
          oninput: e => { h[cle] = type === 'nombre' ? +e.target.value : e.target.value; ch(); }}),
      aide ? el('div', {class: 'f-aide'}, aide) : ''));
    if (t === 'marchand') boite.append(champ('Il vend', 'vend', 'liste', 'Les ids des objets, séparés par des virgules.'));
    if (t === 'donne') boite.append(champ('Objet donné', 'cadeau', 'objet'), champ('Combien', 'cadeauNombre', 'nombre', 'Une seule fois, après ce qu\'il dit.'));
    if (t === 'cartes' || t === 'cartes-champion') boite.append(champ('Niveau', 'niveau', 'nombre', 'Son deck est choisi selon son niveau.'), champ('Pièces gagnées', 'argent', 'nombre'));
    if (t === 'dresseur') boite.append(champ('Équipe', 'equipe', 'texte', '« animone:niveau », séparés par des virgules (ex. pyrenard:12, salamagma:13).'),
      champ('Pièces gagnées', 'argent', 'nombre'), champ('Vue (cases)', 'vue', 'nombre', 'Il vous voit dans le sens où il est tourné.'));
    // un arbre à couper, un rocher à casser, des fleurs à cueillir (source/recolte.h ; les sortes : page Craft et cuisine)
    if (t === 'recolte') { boite.append(
      el('div', {class: 'f-ligne'}, el('label', {}, 'Quoi'), el('select', {onchange: e => { h.recolte = e.target.value; ch(); dessiner(); }},
        ...((RECOLTES.length ? RECOLTES : [{id: h.recolte, nom: h.recolte}]).map(s => el('option', {value: s.id, selected: s.id === h.recolte}, s.nom || s.id))))),
      el('p', {class: 'aide'}, 'Le joueur le récolte avec le bon outil, puis il repousse. Le jeu en place déjà sur chaque carte ; ce que ça donne se règle dans ', el('a', {href: '#craft'}, 'Craft et cuisine'), '.')); return boite; }
    // une lumière posée : elle s'allume le soir (toujours dans une grotte) ; « rayon » est en pixels d'Animone 2D (45 = 1 m)
    if (t === 'lumiere') { boite.append(
      el('div', {class: 'f-ligne'}, el('label', {}, 'Couleur'), el('input', {type: 'color', value: /^#[0-9a-f]{6}$/i.test(h.lumiere) ? h.lumiere : '#ffd890', oninput: e => { h.lumiere = e.target.value; ch(); dessiner(); }})),
      el('div', {class: 'f-ligne'}, el('label', {}, 'Portée'), el('div', {}, el('input', {type: 'range', min: 1, max: 10, step: .5, value: (h.rayon || 180) / 45, oninput: e => { h.rayon = Math.round(e.target.value * 45); e.target.nextSibling.textContent = ' ' + e.target.value + ' m'; ch(); dessiner(); }}), el('span', {}, ' ' + Math.round((h.rayon || 180) / 4.5) / 10 + ' m'))),
      el('div', {class: 'f-ligne'}, el('label', {}, 'Vacille'), el('input', {type: 'checkbox', checked: !!h.vacille, onchange: e => { if (e.target.checked) h.vacille = true; else delete h.vacille; ch(); }})),
      el('p', {class: 'aide'}, 'Une petite boule qui éclaire le soir, sans modèle autour. Un lampadaire ou une lanterne (outil Décor) éclaire déjà tout seul.')); return boite; }
    if (t !== 'panneau') boite.append(el('div', {class: 'f-ligne'}, el('label', {}, 'Ce qu\'il dit'), el('textarea', {rows: 2, oninput: e => { h.texte = e.target.value.split('\n').filter(Boolean); ch(); }}, (h.texte || []).join('\n'))));
    // l'action (les habitants ordinaires seulement : un dresseur garde sa place pour sa vue)
    if (t !== 'dresseur' && t !== 'panneau') {
      const a = h.action || 'immobile';
      boite.append(el('div', {class: 'f-ligne'}, el('label', {}, 'Ce qu\'il fait'), el('div', {},
        el('select', {onchange: e => { memo(); h.action = e.target.value; if (h.action === 'immobile') delete h.action;
          if (h.action === 'hasard' && !h.rayon) h.rayon = 3; if (h.action !== 'hasard') delete h.rayon;
          if (h.action === 'trajet') { if (!Array.isArray(h.trajet) || !h.trajet.length) h.trajet = [[Math.floor(+h.x), Math.floor(+h.y)]]; traceTrajet = true; } else { delete h.trajet; delete h.boucle; traceTrajet = false; }
          majH(); }}, ...HAB_ACTIONS.map(([k, n]) => el('option', {value: k, selected: k === a}, n))),
        a === 'hasard' ? el('div', {class: 'outils'}, 'à', el('input', {type: 'number', min: 1, max: 12, value: h.rayon || 3, style: 'width:4em', oninput: e => { h.rayon = Math.max(1, +e.target.value || 1); ch(); }}), 'cases au plus de sa place') : '',
        a === 'trajet' ? el('div', {}, el('div', {class: 'outils'},
          el('button', {class: 'b petit' + (traceTrajet ? '' : ' gris'), onclick: () => { traceTrajet = !traceTrajet; fiche(); }}, traceTrajet ? '✓ Clic sur la carte : ajouter un point' : '✎ Ajouter des points'),
          el('button', {class: 'b gris petit', onclick: () => { memo(); (h.trajet || []).pop(); ch(); dessiner(); fiche(); }}, 'Enlever le dernier'),
          el('button', {class: 'b gris petit', onclick: () => { memo(); h.trajet = [[Math.floor(+h.x), Math.floor(+h.y)]]; ch(); dessiner(); fiche(); }}, 'Recommencer')),
          el('label', {}, el('input', {type: 'checkbox', checked: h.boucle !== false, onchange: e => { h.boucle = e.target.checked; ch(); }}), ' en boucle (sinon aller-retour)'),
          el('div', {class: 'f-aide'}, (h.trajet || []).length + ' point(s) : ' + (h.trajet || []).map(q => '(' + q[0] + ', ' + q[1] + ')').join(' → ') + '. Il marche case par case d\'un point à l\'autre et s\'arrête quand on lui parle.')) : '')));
    }
    if (t !== 'panneau') boite.append(ficheTenue(h));
    return boite;
  }
  // la tenue : comme l'onglet Habitants (pnj3d.json), pour cet habitant
  function ficheTenue(h) {
    const z = el('details', {}, el('summary', {style: 'cursor:pointer;font-weight:bold;margin:.4em 0'}, '👕 Sa tenue'));
    if (typeof habFormes !== 'function' || !AP.pieces) { z.append(el('p', {class: 'aide'}, 'Les pièces (apparence3d.json) ne sont pas lisibles.')); return z; }
    if (h.id === undefined) { z.append(el('p', {class: 'aide'}, 'Il lui faut un « id » pour avoir une tenue.')); return z; }
    const l = lookDe(h), propre = !!PNJ().habitants[cleHab(h)], parNom = !propre && !!PNJ().noms[h.nom];
    const complet = () => { const r = {}; for (const k of HAB_PARTIES) { const p = k === 'peau' ? null : habPiece(AP, l, k); r[k] = {piece: k === 'peau' ? '' : p ? p.id : '-', coul: habCoul(AP, l, k)}; } if (l.taille) r.taille = l.taille; return r; };
    const ecrireLook = nl => { PNJ().habitants[cleHab(h)] = habTexte(nl); changer('pnj3d.json'); dessiner(); fiche(); };
    const changerP = (k, quoi, v) => { const nl = complet(); if (k === 'taille') nl.taille = v; else nl[k][quoi] = v; ecrireLook(nl); };
    z.open = true;
    z.append(el('p', {class: 'aide'}, propre ? 'Tenue à lui (pnj3d.json, enregistrée avec la carte).' : parNom ? 'Tenue de tous les « ' + h.nom + ' » (onglet Habitants). La changer ici la lui donne à lui seul.' : 'Tenue de départ. Changez une pièce pour lui en donner une.'));
    if ((AP.modeles || []).length) z.append(el('div', {class: 'f-ligne'}, el('label', {}, 'Modèle tout prêt'), el('div', {class: 'outils', style: 'margin:0'},
      ...AP.modeles.map(m => el('button', {class: 'b gris petit', onclick: () => { const nl = habLire(m.look); if (l.taille) nl.taille = l.taille; ecrireLook(nl); }}, m.nom)))));
    for (const k of HAB_PARTIES) {
      const p = k === 'peau' ? null : habPiece(AP, l, k), c = habCoul(AP, l, k);
      const pieces = (AP.pieces || []).filter(x => x.partie === k);
      z.append(el('div', {class: 'f-ligne'}, el('label', {}, HAB_NOMS[k] || k), el('div', {class: 'outils', style: 'margin:0'},
        k === 'peau' || !pieces.length ? '' : el('select', {onchange: e => changerP(k, 'piece', e.target.value)},
          HAB_AUCUN[k] ? el('option', {value: '-', selected: !p}, '(aucun)') : '', ...pieces.map(x => el('option', {value: x.id, selected: p && p.id === x.id}, x.nom + (x.verrou ? ' 🔒' : '')))),
        el('input', {type: 'color', value: c, style: 'width:2.4em;height:1.7em;padding:0;border:none;background:none', onchange: e => changerP(k, 'coul', e.target.value)}))));
    }
    z.append(habTailleChamp(l, v => changerP('taille', '', v)));
    z.append(el('div', {class: 'outils'},
      el('button', {class: 'b gris petit', onclick: () => { const nl = {}; for (const k of HAB_PARTIES) { const cs = (AP.couleurs || {})[k] || ['#888888'], ps = (AP.pieces || []).filter(x => x.partie === k && !x.verrou);
        let pc = k === 'peau' ? '' : ps.length ? ps[Math.floor(Math.random() * ps.length)].id : '-'; if (HAB_AUCUN[k] && Math.random() < .5) pc = '-';
        nl[k] = {piece: pc, coul: k === 'barbe' ? '' : cs[Math.floor(Math.random() * cs.length)]}; } if (l.taille) nl.taille = l.taille; ecrireLook(nl); }}, '🎲 Au hasard'),
      propre ? el('button', {class: 'b gris petit', onclick: () => { delete PNJ().habitants[cleHab(h)]; changer('pnj3d.json'); dessiner(); fiche(); }}, 'Tenue de départ') : '',
      el('a', {class: 'b gris petit', href: '#habitants/' + cleHab(h)}, 'Ouvrir dans Habitants')));
    return z;
  }
  // ---------------------------------------------------------------- « eclairage » : les ombres et les lumières de cette carte, en % (source/eclairage.h)
  function ficheEclairage() {
    const val = k => { const v = (C().eclairage || {})[k]; return typeof v === 'number' ? v : 100; };
    const curseur = (k, nom, max) => { const s = el('span', {}, ' ' + val(k) + ' %');
      return el('div', {class: 'f-ligne'}, el('label', {}, nom), el('div', {}, el('input', {type: 'range', min: 0, max, step: 5, value: val(k), oninput: e => {
        const o = C().eclairage = C().eclairage || {}; o[k] = +e.target.value; s.textContent = ' ' + o[k] + ' %'; if (o[k] === 100) delete o[k]; if (!Object.keys(o).length) delete C().eclairage; ch(); }}), s)); };
    return el('div', {class: 'f-tab'}, el('h3', {}, 'Ombres et lumières de cette carte'), curseur('ombres', 'Ses ombres', 130), curseur('lumieres', 'Ses lumières', 200),
      el('p', {class: 'aide'}, '100 % = comme partout. Pour poser une lumière : outil Habitant, type « Lumière ». Les réglages de tout le jeu : ', el('a', {href: '#nas-lumieres'}, 'Ombres et lumières'), '.'));
  }
  function reglages() {
    zReg.innerHTML = '';
    const grands = ['sol', 'hauteurs', 'decor', 'maisons', 'habitants', 'passages', 'entrees', 'largeur', 'hauteur', 'depart', 'vent', 'brouillard', 'eclairage', 'saison'];
    const nat = {vent: C().vent ?? 1, brouillard: C().brouillard ?? 1};          // 1 = normal : rien d'écrit dans la carte
    zReg.append(el('h2', {}, 'Réglages de la carte'), el('p', {class: 'aide'}, 'Le nom, l\'ambiance, les Animones sauvages, la météo, les Animones en liberté, la musique…'),
      objet(C(), {change: () => { ch(); dessiner(); }, redessiner: reglages, cacher: grands, json: false}, 0),
      C().interieur ? '' : objet(nat, {change: () => { for (const k in nat) if (+nat[k] === 1) delete C()[k]; else C()[k] = nat[k]; ch(); }, redessiner: reglages, json: false}, 0),
      C().interieur ? '' : el('div', {class: 'outils'}, el('b', {}, 'Décor de saison : '), el('select', {onchange: e => { memo(); if (e.target.value) C().saison = e.target.value; else delete C().saison; ch(); dessiner(); }},
        ...[['', 'selon les dates'], ['non', 'jamais'], ...SAISONS.map(s => [s.id, 'toujours : ' + s.nom])].map(([v, n]) => el('option', {value: v, selected: v === (C().saison || '')}, n)))),
      ficheEclairage(),
      el('div', {class: 'outils'}, el('b', {}, 'Taille : ' + L() + ' × ' + H()),
        el('button', {class: 'b gris petit', onclick: () => {
          const t = prompt('Nouvelle taille (largeur x hauteur) :', L() + 'x' + H()); const m = /^(\d+)\s*[x×]\s*(\d+)$/.exec(t || ''); if (!m) return;
          const nl = Math.max(4, Math.min(120, +m[1])), nh = Math.max(4, Math.min(120, +m[2])), c = C(), def = c.interieur ? 'a' : '.';
          memo();
          c.sol = Array.from({length: nh}, (_, y) => ((c.sol[y] || '') + def.repeat(nl)).slice(0, nl));
          c.hauteurs = Array.from({length: nh}, (_, y) => ((c.hauteurs[y] || '') + '1'.repeat(nl)).slice(0, nl));
          for (const l of ['decor', 'maisons', 'habitants', 'passages', 'entrees']) if (c[l]) c[l] = c[l].filter(o => +o.x < nl && +o.y < nh);
          c.largeur = typeof c.largeur === 'string' ? String(nl) : nl; c.hauteur = typeof c.hauteur === 'string' ? String(nh) : nh;
          ch(); tout(); }}, 'Changer la taille')));
  }
  const tout = () => { barre(); dessiner(); fiche(); reglages(); };

  // ---------------------------------------------------------------- choisir la carte
  const sel = el('select', {onchange: e => choisirCarte(e.target.value)});
  const remplirSel = () => { sel.innerHTML = ''; for (const c of IDX.cartes) sel.append(el('option', {value: c.id, selected: c.id === id}, (c.interieur ? '🏠 ' : '') + (c.nom || c.id))); };
  async function choisirCarte(n) {
    if (f && f.change && !confirm('Les changements de ' + C().nom + ' ne sont pas enregistrés. Les oublier ?')) { remplirSel(); return; }
    if (chemin) delete OUVERTS[chemin]; traceTrajet = false;
    id = n; chemin = 'cartes/' + id + '.json'; f = await ouvrir(chemin); majEtat();
    for (const k of ['decor', 'maisons', 'habitants', 'passages', 'entrees']) if (!Array.isArray(f.donnees[k])) f.donnees[k] = [];
    if (!f.donnees.decors) f.donnees.decors = {};
    hist = []; futur = []; choix = null; location.hash = 'cartes/' + id; remplirSel(); tout(); if (v3d) v3d.recentrer();
  }
  avantEnregistrer = () => {
    if (!f) return '';
    const c = C(); if (c.sol.length !== H() || c.sol.some(r => r.length !== L())) return 'Le sol n\'a pas la taille de la carte.';
    const mauvais = c.passages.find(p => !IDX.cartes.some(x => x.id === p.carte)); if (mauvais) return 'Un passage va vers une carte inconnue : « ' + mauvais.carte + ' » (' + mauvais.x + ', ' + mauvais.y + ').';
    const ids = c.habitants.map(h => h.id).filter(x => x !== undefined), d = ids.find((x, i) => ids.indexOf(x) !== i); if (d !== undefined) return 'Deux habitants ont le même id : ' + d;
    return '';
  };
  document.addEventListener('keydown', function cle(e) {
    if (ongletCourant !== 'cartes') { document.removeEventListener('keydown', cle); return; }
    if (/INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) return;
    if ((e.ctrlKey || e.metaKey) && e.key === 'z') { e.preventDefault(); annuler(); } else if ((e.ctrlKey || e.metaKey) && e.key === 'y') { e.preventDefault(); refaire(); }
    else if ((e.key === 'r' || e.key === 'R') && !e.ctrlKey && !e.metaKey && choix && ['decor', 'maisons', 'habitants'].includes(choix.l)) tourner(C()[choix.l][choix.i], e.shiftKey ? 1 : -1);
    else if (e.key === 'Escape' && traceTrajet) { traceTrajet = false; fiche(); }
  });
  const dl = (i, l) => { let d = $(i); if (!d) { d = el('datalist', {id: i}); document.body.append(d); } d.innerHTML = l.map(x => `<option value="${esc(x)}">`).join(''); };
  dl('dl-decors', IDX.decors || []); dl('dl-maisons', IDX.maisons || []);
  z.append(el('h2', {class: 'titre'}, 'Cartes'),
    el('div', {class: 'outils'}, sel,
      el('button', {class: 'b petit', onclick: async () => {
        const nom = prompt('Nom de la nouvelle carte :'); if (!nom) return;
        const inter = confirm('Est-ce un intérieur (une maison, une boutique) ? OK = intérieur, Annuler = dehors.');
        const t = prompt('Taille (largeur x hauteur) :', inter ? '10x8' : '24x24'); const m = /^(\d+)\s*[x×]\s*(\d+)$/.exec(t || ''); if (!m) return;
        try { const r = await api('atelier/carte_nouvelle', {id: versId(nom), nom, interieur: inter, largeur: +m[1], hauteur: +m[2]}); await chargerIndex(); f = null; choisirCarte(r.id); dire('Carte créée. Pensez à y mettre un passage depuis une autre carte.', true); }
        catch (e) { dire(e.message, false); } }}, '+ Nouvelle carte'),
      el('button', {class: 'b gris petit', onclick: async () => {
        const nom = prompt('Nom de la copie :', C().nom + ' (copie)'); if (!nom) return;
        try { const r = await api('atelier/carte_nouvelle', {id: versId(nom), nom, depuis: id}); await chargerIndex(); f = null; choisirCarte(r.id); } catch (e) { dire(e.message, false); } }}, 'Copier'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(chemin, () => { f = null; choisirCarte(id); })}, 'Versions'),
      el('span', {class: 'aide'}, 'Vue 3D : clic droit glissé = tourner, Maj + glisser = déplacer, molette = zoomer · Dessus : Ctrl + molette · Ctrl+Z : annuler')),
    zOutils, zPal,
    el('div', {class: 'double', style: 'grid-template-columns:1fr 360px'}, zone, el('div', {class: 'carte'}, zFiche)), zReg);
  if (id) await choisirCarte(id);
  await montrerVue(vue);
};
