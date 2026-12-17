/* monde.js : l'onglet « Carte du monde » (comme celui d'Animone 2D) : une zone par carte, placée d'après les passages,
   que l'on déplace à la souris ; régions, voyage rapide, arènes, récompenses. Écrit contenu/monde.json (source/carte_monde.h). */
'use strict';
const ICONES_ZONE = {village: 'Village', route: 'Route', foret: 'Forêt', grotte: 'Grotte', plage: 'Plage', lac: 'Lac', montagne: 'Montagne', ligue: 'Ligue', maison: 'Maison'};
const COUL_ZONE = {village: '#ffd9e6', route: '#f3e3c3', foret: '#bfe3a8', grotte: '#d8d0c8', plage: '#fff0c2', lac: '#cfeaff', montagne: '#e2dccf', ligue: '#fff1a8', maison: '#f6e7d8'};
function iconeDevinee(id, interieur) {
  if (interieur) return 'maison';
  for (const [mot, ic] of [['bourg', 'village'], ['village', 'village'], ['ville', 'village'], ['bois', 'foret'], ['foret', 'foret'], ['grotte', 'grotte'],
    ['plage', 'plage'], ['lac', 'lac'], ['ligue', 'ligue'], ['mont', 'montagne'], ['col-', 'montagne'], ['volcan', 'montagne'], ['route', 'route']]) if (id.includes(mot)) return ic;
  return 'route';
}
/* le placement automatique : on part de la carte de départ et on pose les voisines du côté de leur passage (vue de dessus) */
function placerAuto(cartes, depart) {
  const ids = Object.keys(cartes), zones = {}, dehors = ids.filter(i => !cartes[i].interieur);
  for (const i of ids) if (cartes[i].interieur) {
    const p = dehors.find(d => cartes[d].passages.some(t => t.vers === i)) || ids.find(d => d !== i && cartes[d].passages.some(t => t.vers === i));
    zones[i] = {carte: i, parent: p || '', icone: 'maison', x: 0, y: 0};
  }
  const pris = new Set(), cle = (x, y) => Math.round(x / 60) + ',' + Math.round(y / 60);
  const poser = (i, x, y) => {
    let a = 0, r = 0, px = x, py = y;
    while (pris.has(cle(px, py)) && r < 40) { a += Math.PI / 4; if (a >= Math.PI * 2) { a = 0; r++; } px = x + Math.cos(a) * 190 * (1 + r * 0.5); py = y + Math.sin(a) * 130 * (1 + r * 0.5); }
    for (let dx = -1; dx <= 1; dx++) for (let dy = -1; dy <= 1; dy++) pris.add(cle(px + dx * 60, py + dy * 40));
    const ic = iconeDevinee(i, false);
    zones[i] = {carte: i, x: Math.round(px), y: Math.round(py), icone: ic, couleur: COUL_ZONE[ic], voyage: ic === 'village' || ic === 'ligue', region: 1};
  };
  const file = [], d0 = dehors.includes(depart) ? depart : dehors[0];
  if (d0) { poser(d0, 0, 0); file.push(d0); }
  const versDehors = id => (cartes[id] && cartes[id].interieur ? (zones[id] || {}).parent : id);
  while (file.length) {
    const a = file.shift(), A = cartes[a], tps = A.passages.slice();
    for (const i of ids) if (cartes[i].interieur && (zones[i] || {}).parent === a) for (const t of cartes[i].passages) tps.push(Object.assign({}, t, {x: A.largeur / 2, y: A.hauteur / 2}));
    for (const t of tps) {
      const b = versDehors(t.vers);
      if (!b || !cartes[b] || zones[b] || cartes[b].interieur) continue;
      let sx = t.x - A.largeur / 2, sy = t.y - A.hauteur / 2; const n = Math.hypot(sx, sy) || 1; sx /= n; sy /= n;
      poser(b, zones[a].x + sx * 210, zones[a].y + sy * 150); file.push(b);
    }
  }
  let k = 0; for (const i of dehors) if (!zones[i]) poser(i, -300 + (k++) * 200, 420);
  return Object.values(zones);
}

PAGES.monde = async z => {
  const T = await chargerTout(true), f = await ouvrir('monde.json'), M = f.donnees;
  const cartes = Object.fromEntries(T.cartes.map(c => [c.id, c])), depart = ((T.jeu || {}).depart || {}).carte;
  M.zones = (M.zones || []).filter(q => cartes[q.carte]);
  const nouvelles = Object.keys(cartes).filter(i => !M.zones.some(q => q.carte === i));
  if (!M.zones.length) { M.zones = placerAuto(cartes, depart); changer('monde.json'); }
  else if (nouvelles.length) { const auto = placerAuto(cartes, depart); for (const i of nouvelles) { const q = auto.find(a => a.carte === i); if (q) M.zones.push(q); } changer('monde.json'); }
  if (M.voyageType == null) M.voyageType = 'brise';
  M.regions = M.regions && M.regions.length ? M.regions : [{id: 1, nom: 'Région 1', couleur: '#bfe3a8'}];
  const zones = M.zones, regions = M.regions;
  const ch = () => changer('monde.json');
  let sel = null, regAff = 1;
  const nomC = id => (cartes[id] || {}).nom || id;
  const cv = el('canvas', {style: 'width:100%;height:100%;display:block;touch-action:none'}), g = cv.getContext('2d');
  const regs = el('span'), droite = el('div', {class: 'carte', style: 'max-height:calc(100vh - 140px);overflow:auto'});
  z.append(el('h2', {class: 'titre'}, 'Carte du monde'),
    el('div', {class: 'double', style: 'grid-template-columns:1fr 320px'},
      el('div', {}, el('div', {class: 'outils'}, regs, el('span', {style: 'flex:1'}),
          el('button', {class: 'b gris petit', onclick: () => { if (!confirm('Replacer toutes les zones automatiquement (les places réglées à la main sont perdues) ?')) return;
            for (const a of placerAuto(cartes, depart)) { const o = zones.find(q => q.carte === a.carte); if (o) { o.x = a.x; o.y = a.y; o.parent = a.parent || ''; } } ch(); ajuster(); dessiner(); }}, 'Tout replacer automatiquement'),
          el('button', {class: 'b gris petit', onclick: () => fenetreVersions('monde.json', () => onglet('monde'))}, 'Versions')),
        el('div', {style: 'height:calc(100vh - 190px);min-height:380px;border:1px solid var(--bord);border-radius:.6em;overflow:hidden'}, cv)),
      droite));
  let ox = 0, oy = 0, k = 1;
  const visibles = () => zones.filter(q => !q.parent && (q.region || 1) === regAff);
  const ecran = q => [ox + q.x * k, oy + q.y * k];
  function ajuster() {
    const r = cv.getBoundingClientRect(), dpr = window.devicePixelRatio || 1;
    cv.width = r.width * dpr; cv.height = r.height * dpr; g.setTransform(dpr, 0, 0, dpr, 0, 0);
    const v = visibles(); if (!v.length) return;
    const x0 = Math.min(...v.map(q => q.x)), x1 = Math.max(...v.map(q => q.x)), y0 = Math.min(...v.map(q => q.y)), y1 = Math.max(...v.map(q => q.y));
    k = Math.min(1.3, (r.width - 220) / Math.max(1, x1 - x0), (r.height - 160) / Math.max(1, y1 - y0));
    ox = r.width / 2 - (x0 + x1) / 2 * k; oy = r.height / 2 - (y0 + y1) / 2 * k;
  }
  const zoneMontree = id => { let q = zones.find(x => x.carte === id); for (let n = 0; n < 4 && q && q.parent; n++) q = zones.find(x => x.carte === q.parent) || q; return q; };
  function dessiner() {
    const r = cv.getBoundingClientRect();
    const gr = g.createLinearGradient(0, 0, 0, r.height); gr.addColorStop(0, '#f6ecd5'); gr.addColorStop(1, '#e8d7b3'); g.fillStyle = gr; g.fillRect(0, 0, r.width, r.height);
    g.strokeStyle = 'rgba(140,110,80,.7)'; g.lineWidth = 4; g.setLineDash([2, 10]); g.lineCap = 'round';
    for (const id of Object.keys(cartes)) for (const t of cartes[id].passages) {
      const a = zoneMontree(id), b = zoneMontree(t.vers); if (!a || !b || a === b || a.parent || b.parent) continue;
      if ((a.region || 1) !== regAff || (b.region || 1) !== regAff) continue;
      const [ax, ay] = ecran(a), [bx, by] = ecran(b); g.beginPath(); g.moveTo(ax, ay); g.lineTo(bx, by); g.stroke();
    }
    g.setLineDash([]);
    for (const q of visibles()) {
      const [x, y] = ecran(q), w = 150, h = 60, s = q === sel ? 5 : 2;
      g.fillStyle = q === sel ? '#e8743b' : '#2b2236'; g.beginPath(); g.roundRect(x - w / 2 - s, y - h / 2 - s, w + 2 * s, h + 2 * s, 22); g.fill();
      g.fillStyle = q.couleur || COUL_ZONE[q.icone] || '#eee'; g.beginPath(); g.roundRect(x - w / 2, y - h / 2, w, h, 20); g.fill();
      g.fillStyle = '#2b2236'; g.font = 'bold 14px system-ui'; g.textAlign = 'center'; g.textBaseline = 'middle';
      g.fillText((q.secret ? '🔒 ' : '') + nomC(q.carte), x, y - 8, w - 16);
      const maisons = zones.filter(m => m.parent === q.carte).length;
      g.font = '12px system-ui'; g.fillText((ICONES_ZONE[q.icone] || '') + (q.arene ? ' · arène' : '') + (maisons ? ' · ' + maisons + ' maison' + (maisons > 1 ? 's' : '') : '') + (q.voyage ? ' · ✈' : ''), x, y + 13);
    }
    g.fillStyle = '#7a6f86'; g.font = '13px system-ui'; g.textAlign = 'left';
    g.fillText('Glisser une zone pour la déplacer, le fond pour bouger la vue ; molette : zoom. Les maisons sont rangées dans leur village.', 12, r.height - 14);
  }
  const ligne = (t, e) => el('div', {class: 'f-ligne'}, el('label', {}, t), e);
  function ongletsRegions() {
    regs.innerHTML = '';
    for (const r of regions) regs.append(el('button', {class: 'b petit' + (r.id === regAff ? '' : ' gris'), onclick: () => { regAff = r.id; sel = null; ongletsRegions(); ajuster(); dessiner(); panneau(); }}, r.nom), ' ');
  }
  function panneau() {
    droite.innerHTML = '';
    if (!sel) {
      droite.append(el('h2', {}, 'La carte du monde'),
        el('p', {class: 'aide'}, 'Chaque carte est une zone. Dans le jeu (menu → Carte), on voit où l\'on est, les zones voisines, et pour chaque zone ses Animones découverts et attrapés. Une zone dont tout est attrapé reçoit une étoile (et sa récompense).'),
        ligne('Voyager demande un Animone de type', el('select', {onchange: e => { M.voyageType = e.target.value; ch(); }}, el('option', {value: '', selected: !M.voyageType}, '(aucun : voyage libre)'),
          ...T.types.map(t => el('option', {value: t.id, selected: M.voyageType === t.id}, t.nom || t.id)))),
        el('label', {}, el('input', {type: 'checkbox', checked: !!M.voyageLibre, onchange: e => { M.voyageLibre = e.target.checked; ch(); }}), ' voyager vers toutes les zones dehors déjà visitées (pas seulement les villages)'),
        el('h2', {style: 'margin-top:1em'}, 'Les régions'), el('p', {class: 'aide'}, 'Le jeu montre une région à la fois.'),
        ...regions.map(r => el('div', {class: 'outils'}, el('input', {type: 'text', value: r.nom, style: 'flex:1', onchange: e => { r.nom = e.target.value; ch(); ongletsRegions(); }}),
          el('input', {type: 'color', value: r.couleur || '#d8e0f0', onchange: e => { r.couleur = e.target.value; ch(); }}))),
        regions.length < 4 ? el('button', {class: 'b gris petit', onclick: () => { regions.push({id: regions.length + 1, nom: 'Région ' + (regions.length + 1), couleur: '#d8e0f0'}); ch(); ongletsRegions(); panneau(); }}, '+ Une région') : '',
        el('p', {class: 'aide', style: 'margin-top:1em'}, 'Cliquer une zone pour la régler.'));
      return;
    }
    const q = sel, [ro, rq] = String(q.recompense || '').split(':'), maj = () => { ch(); dessiner(); };
    const ax = el('input', {type: 'number', value: (q.arrivee || [])[0] ?? '', placeholder: 'départ', style: 'width:6em'}), ay = el('input', {type: 'number', value: (q.arrivee || [])[1] ?? '', placeholder: 'départ', style: 'width:6em'});
    const lireArr = () => { q.arrivee = ax.value !== '' && ay.value !== '' ? [+ax.value, +ay.value] : null; if (!q.arrivee) delete q.arrivee; maj(); };
    ax.onchange = ay.onchange = lireArr;
    const rObj = el('input', {type: 'text', list: 'dl-objets', value: ro || '', placeholder: '(une étoile seulement)'}), rNb = el('input', {type: 'number', min: 1, value: +rq || 1, style: 'width:5em'});
    rObj.onchange = rNb.onchange = () => { q.recompense = rObj.value ? rObj.value + ':' + Math.max(1, +rNb.value || 1) : ''; if (!q.recompense) delete q.recompense; maj(); };
    droite.append(el('h2', {}, nomC(q.carte)), el('p', {class: 'aide'}, q.carte),
      ligne('Icône', el('select', {onchange: e => { q.icone = e.target.value; q.couleur = COUL_ZONE[q.icone]; maj(); panneau(); }}, ...Object.entries(ICONES_ZONE).map(([v, n]) => el('option', {value: v, selected: q.icone === v}, n)))),
      ligne('Couleur', el('input', {type: 'color', value: q.couleur || COUL_ZONE[q.icone] || '#eeeeee', oninput: e => { q.couleur = e.target.value; maj(); }})),
      ligne('Région', el('select', {onchange: e => { q.region = +e.target.value || 1; for (const m of zones) if (m.parent === q.carte) m.region = q.region; ch(); if (q.region !== regAff) sel = null; dessiner(); panneau(); }},
        ...regions.map(r => el('option', {value: r.id, selected: (q.region || 1) === r.id}, r.nom)))),
      ligne('Arène (badge)', el('select', {onchange: e => { if (e.target.value) q.arene = e.target.value; else delete q.arene; maj(); }}, el('option', {value: ''}, '(pas d\'arène)'),
        ...(T.badges || []).map(b => el('option', {value: b.id, selected: q.arene === b.id}, b.nom || b.id)))),
      el('label', {}, el('input', {type: 'checkbox', checked: !!q.secret, onchange: e => { q.secret = e.target.checked; maj(); }}), ' zone secrète : cachée tant qu\'on n\'y est pas allé'), el('br'),
      ligne('Sa phrase dans le jeu', el('input', {type: 'text', maxlength: 118, value: q.info || '', placeholder: 'Une grotte de glace cachée derrière le col…', oninput: e => { q.info = e.target.value; ch(); }})),
      el('label', {}, el('input', {type: 'checkbox', checked: !!q.voyage, onchange: e => { q.voyage = e.target.checked; maj(); }}), ' on peut y voyager (voyage rapide, une fois visitée)'),
      ligne('Arrivée (x, y)', el('div', {class: 'outils', style: 'margin:0'}, ax, ay)),
      ligne('Récompense (tout attrapé)', el('div', {class: 'outils', style: 'margin:0'}, rObj, '×', rNb)),
      el('h2', {style: 'margin-top:1em'}, 'Ses maisons'),
      el('p', {class: 'aide'}, zones.filter(m => m.parent === q.carte).map(m => nomC(m.carte)).join(', ') || 'aucune'),
      ligne('Ranger une autre carte ici', el('select', {onchange: e => { const m = zones.find(x => x.carte === e.target.value); if (m) { m.parent = q.carte; m.region = q.region || 1; maj(); panneau(); } }},
        el('option', {value: ''}, '…'), ...zones.filter(m => m !== q && m.carte !== q.parent).map(m => el('option', {value: m.carte}, nomC(m.carte) + (m.parent ? ' (dans ' + nomC(m.parent) + ')' : ''))))),
      q.parent ? el('button', {class: 'b gris petit', onclick: () => { q.parent = ''; maj(); panneau(); }}, 'La sortir de ' + nomC(q.parent)) : '',
      el('div', {class: 'outils'}, el('a', {class: 'b gris petit', href: '#cartes/' + q.carte}, 'Ouvrir la carte'), el('button', {class: 'b gris petit', onclick: () => { sel = null; dessiner(); panneau(); }}, 'Fermer')));
  }
  let glisse = null;
  cv.onpointerdown = e => {
    const r = cv.getBoundingClientRect(), px = e.clientX - r.left, py = e.clientY - r.top;
    const q = visibles().slice().reverse().find(q => { const [x, y] = ecran(q); return Math.abs(px - x) < 78 && Math.abs(py - y) < 34; });
    sel = q || null; panneau(); dessiner();
    if (q) { glisse = {q, px, py, x: q.x, y: q.y}; cv.setPointerCapture(e.pointerId); }
    else { glisse = {vue: 1, px, py, ox, oy}; cv.setPointerCapture(e.pointerId); }     // glisser le fond : déplacer la vue
  };
  cv.onwheel = e => {                     // la molette : zoomer autour de la souris
    e.preventDefault(); const r = cv.getBoundingClientRect(), px = e.clientX - r.left, py = e.clientY - r.top, f2 = e.deltaY < 0 ? 1.15 : 1 / 1.15;
    const nk = Math.max(0.1, Math.min(3, k * f2)); ox = px - (px - ox) * nk / k; oy = py - (py - oy) * nk / k; k = nk; dessiner();
  };
  cv.onpointermove = e => { if (!glisse) return; const r = cv.getBoundingClientRect();
    if (glisse.vue) { ox = glisse.ox + e.clientX - r.left - glisse.px; oy = glisse.oy + e.clientY - r.top - glisse.py; dessiner(); return; }
    const nx = Math.round(glisse.x + (e.clientX - r.left - glisse.px) / k), ny = Math.round(glisse.y + (e.clientY - r.top - glisse.py) / k);
    if (nx !== glisse.q.x || ny !== glisse.q.y) { glisse.q.x = nx; glisse.q.y = ny; ch(); dessiner(); } };
  cv.onpointerup = () => { glisse = null; };
  const redim = () => { if (!cv.isConnected) { window.removeEventListener('resize', redim); return; } ajuster(); dessiner(); };
  window.addEventListener('resize', redim);
  ongletsRegions(); requestAnimationFrame(() => { ajuster(); dessiner(); }); panneau();
};
