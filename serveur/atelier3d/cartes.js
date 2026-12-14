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
  ['J', 'damier', '#d8d4cc'], ['K', 'carrelage vert', '#8ac0a0'], ['L', 'moquette grise', '#9a9a9e'], ['Q', 'moquette violette', '#8a6ab0'], ['U', 'tomettes', '#c8704a'], ['V', 'tapis de Noël', '#c83a3a']];
const SOLC = Object.fromEntries(SOLS.map(s => [s[0], s[2]]));
const OUTILS = [['camera', '🎥 Vue'], ['sol', '🖌 Sol'], ['haut', '⛰ Hauteur'], ['decor', '🌳 Décor'], ['maison', '🏠 Bâtiment'], ['habitant', '🧑 Habitant'], ['passage', '🚪 Passage'],
  ['depart', '⭐ Départ'], ['choisir', '👆 Choisir'], ['gomme', '🧽 Gomme']];

PAGES.cartes = async z => {
  let id = location.hash.split('/')[1] || (IDX.cartes.find(c => c.id === 'bourg-trefle') || IDX.cartes[0] || {}).id, f = null, chemin = '';
  let vue = localStorage.getItem('atelier-vue-cartes') || '3d', v3d = null, survolXY = null;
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
  function choisirIci(x, y) { choisirCase(x, y); appui = {deplacer: choix && ['habitants', 'passages', 'decor', 'maisons'].includes(choix.l), x, y, memo: false}; dessiner(); fiche(); }
  function appuyer(e, cible) {
    if (vue === '3d' && v3d && (outil === 'camera' || e.button === 1 || e.button === 2 || e.shiftKey)) {   // tourner (clic droit), déplacer (Maj, clic du milieu)
      cible.setPointerCapture(e.pointerId);
      appui = {cam: true, pan: e.button === 1 || e.shiftKey, droit: e.button === 2, x: e.clientX, y: e.clientY, yaw: v3d.V.yaw, pitch: v3d.V.pitch, c: v3d.V.cible.slice(), bouge: false};
      return;
    }
    const xy = caseDe(e); if (!xy) return; const [x, y] = xy;
    cible.setPointerCapture(e.pointerId);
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
  async function montrerVue(v) {
    vue = v; localStorage.setItem('atelier-vue-cartes', v); zone.innerHTML = ''; survolXY = null;
    if (v === '3d') {
      await formes3dCharger();
      v3d = carte3d(zone, {carte: C, choix: () => choix, sol: s => SOLC[s] || '#7cc24f'});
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
        el('button', {class: 'b gris petit', title: 'Voir toute la carte', onclick: () => v3d.recentrer()}, '⌖')] : []),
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
      objet(o, {change: () => { ch(); dessiner(); }, redessiner: fiche}, 0),
      el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => { memo(); C()[choix.l].splice(choix.i, 1); choix = null; ch(); dessiner(); fiche(); }}, 'Enlever'),
        choix.l === 'habitants' ? el('button', {class: 'b gris petit', onclick: () => { memo(); const c = copie(o); c.x = +o.x + 1; c.id = Math.max(0, ...C().habitants.map(h => h.id || 0)) + 1; C().habitants.push(c); choix = {l: 'habitants', i: C().habitants.length - 1}; ch(); dessiner(); fiche(); }}, 'Dupliquer') : '',
        choix.l === 'passages' && IDX.cartes.some(c => c.id === o.carte) ? el('button', {class: 'b gris petit', onclick: () => choisirCarte(o.carte)}, 'Aller à ' + o.carte) : ''));
  }
  function reglages() {
    zReg.innerHTML = '';
    const grands = ['sol', 'hauteurs', 'decor', 'maisons', 'habitants', 'passages', 'entrees', 'largeur', 'hauteur', 'depart'];
    zReg.append(el('h2', {}, 'Réglages de la carte'), el('p', {class: 'aide'}, 'Nom, ambiance, taux de rencontre (sur 100 pas dans les herbes), rencontres (Animone, niveaux, poids, moment), météo, promeneurs, musique…'),
      objet(C(), {change: () => { ch(); dessiner(); }, redessiner: reglages, cacher: grands}, 0),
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
    if (chemin) delete OUVERTS[chemin];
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
