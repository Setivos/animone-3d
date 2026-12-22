// L'éditeur des personnages 3D (page d'admin → Personnages 3D, demande de steve 2026-12-14).
// L'apparence du héros : contenu/apparence3d.json, lu par source/apparence.h. Une pièce (coiffure, haut, bas, chaussures, chapeau,
// accessoire) = des formes simples comme les meubles, + « jambe » (sur chaque jambe, repère de la hanche) ; la couleur d'une forme
// peut être « teinte » (la couleur que choisit le joueur pour cette partie), « teinte-sombre », « teinte-claire », « teinte-vive » ou une autre partie.
// L'aperçu dessine le héros entier (le corps de base de persoConstruire(), les pièces essayées) avec formesTriangles() de modeles3d.js.
'use strict';
const PJ = {liste: [], couleurs: {}, depart: {}, parties: [], jetons: [], version: '', fiche: null, formes: [], sel: -1, hist: [], futur: [], change: false,
            essai: {}, coul: {}, yaw: 0.5, pitch: 0.2, dist: 3.2, cible: [0, 0.62, 0], gl: null, filtre: ''};
const PJ_NOMS = {corps: 'Corps de base', peau: 'Peau', visage: 'Visage', yeux: 'Yeux', nez: 'Nez', joues: 'Joues', cheveux: 'Coiffure', barbe: 'Barbe', haut: 'Haut', bas: 'Bas', chaussures: 'Chaussures', chapeau: 'Chapeau', accessoire: 'Accessoire'};
const PJ_AUCUN = {bas: 1, chapeau: 1, accessoire: 1, nez: 1, joues: 1, barbe: 1};

// ---------------------------------------------------------------- les couleurs, comme apCouleur() de source/apparence.h
function pjHex(c) { return '#' + c.map(v => Math.max(0, Math.min(255, Math.round(v * 255))).toString(16).padStart(2, '0')).join(''); }
function pjCouleur(c, partie) {
  if (c && c[0] === '#') return c;
  const t = k => PJ.coul[k] || ((PJ.couleurs[k] || [])[0]) || '#888888';
  if (c === 'teinte') return t(partie);
  if (c === 'teinte-sombre') return pjHex(hexRGB(t(partie)).map(v => v * 0.68));
  if (c === 'teinte-claire') return pjHex(hexRGB(t(partie)).map(v => v + (1 - v) * 0.45));
  if (c === 'teinte-vive') return pjHex(hexRGB(t(partie)).map(v => Math.min(1, v * 1.3 + 0.025)));
  if (PJ.parties.includes(c)) return t(c);
  return '#888888';
}
// les formes d'une pièce, prêtes à dessiner : miroirs faits, couleurs trouvées, celles de la jambe posées sur les deux hanches
function pjConcret(formes, partie, selIdx) {
  const out = [];
  formes.forEach((f, i) => {
    let col = pjCouleur(f.couleur, partie);
    if (i === selIdx) col = pjHex(hexRGB(col).map(v => v * 0.55 + 0.45));
    const copies = f.miroir ? [1, -1] : [1];
    for (const m of copies) {
      const g = Object.assign({}, f, {couleur: col, pos: (f.pos || [0, 0, 0]).slice(), rot: (f.rot || [0, 0, 0]).slice(),
                                      teinte: f.couleur[0] !== '#', copie: m < 0}); delete g.miroir;   // (peinture : la couleur du joueur teinte l'image ; la copie du miroir)
      if (m < 0) { g.pos[0] = -g.pos[0]; g.rot[1] = -g.rot[1]; g.rot[2] = -g.rot[2]; }
      if (f.jambe) for (const s of [1, -1]) out.push(Object.assign({}, g, {pos: [s * g.pos[0] + s * 0.09, g.pos[1] + 0.32, g.pos[2]], rot: [g.rot[0], s * g.rot[1], s * g.rot[2]]}));   // (la jambe droite : le reflet de la gauche)
      else out.push(g);
    }
  });
  return out;
}
// le corps de base (persoConstruire) : la pièce « corps » d'apparence3d.json (celle qu'on change, si c'est elle qui est ouverte)
function pjCorps() {
  if (PJ.fiche && PJ.fiche.partie === 'corps') return pjConcret(PJ.formes, 'peau', PJ.sel);
  const c = PJ.liste.find(p => p.partie === 'corps'), p = c && PJ.cache[c.id];
  return p ? pjConcret(p.formes || [], 'peau', -1) : [];
}

// pour « Télécharger pour Blender » : la pièce ouverte, puis le corps et les autres pièces essayées (comme pjGlMaj)
function pjBlenderParties() {
  const cur = PJ.fiche && PJ.fiche.partie;
  let P = glbParties(pjConcret(PJ.formes, cur, -1), null, PJ.fiche.id);
  if (cur !== 'corps') P = P.concat(glbParties(pjCorps(), null, 'corps'));
  for (const k of PJ.parties) {
    if (k === 'peau' || k === cur) continue;
    const id = PJ.essai[k], p = id && PJ.cache[id];
    if (p) P = P.concat(glbParties(pjConcret(p.formes || [], k, -1), null, k));
  }
  return P;
}

// ---------------------------------------------------------------- WebGL (comme meubles3d.js)
function pjGlInit(cv) {
  const gl = cv.getContext('webgl', {preserveDrawingBuffer: true, antialias: true});
  if (!gl) { cv.replaceWith(Object.assign(document.createElement('p'), {textContent: 'Ce navigateur ne sait pas faire de WebGL : pas d\'aperçu.'})); return; }
  const pr = apProgramme(gl, true);
  PJ.gl = gl; PJ.prog = pr; PJ.buf = gl.createBuffer(); PJ.sol = gl.createBuffer();
  const s = [];
  for (let i = -4; i < 4; i++) for (let j = -4; j < 4; j++) {
    const c = (i + j) & 1 ? [.9, .87, .8] : [.84, .8, .72], a = i * .25, b = j * .25;
    for (const [x, z] of [[a, b], [a, b + .25], [a + .25, b + .25], [a, b], [a + .25, b + .25], [a + .25, b]]) s.push(x, 0, z, 0, 1, 0, ...c);
  }
  gl.bindBuffer(gl.ARRAY_BUFFER, PJ.sol); gl.bufferData(gl.ARRAY_BUFFER, apSol(s), gl.STATIC_DRAW); PJ.nsol = s.length / 9;
  TEX3D.abonnes.push(() => pjGlDessiner());
}
function pjGlMaj() {
  if (!PJ.gl) return;
  let vue = pjCorps();
  const cur = PJ.fiche && PJ.fiche.partie;
  for (const k of PJ.parties) {
    if (k === 'peau') continue;
    if (k === cur) { vue = vue.concat(pjConcret(PJ.formes, k, PJ.sel)); continue; }
    const id = PJ.essai[k]; const p = id && PJ.cache[id];
    if (p) vue = vue.concat(pjConcret(p.formes || [], k, -1));
  }
  const T = formesTriangles(vue, -1, false), v = apSommets(T);
  PJ.gl.bindBuffer(PJ.gl.ARRAY_BUFFER, PJ.buf); PJ.gl.bufferData(PJ.gl.ARRAY_BUFFER, v, PJ.gl.DYNAMIC_DRAW); PJ.n = T.length * 3;
  $('pj-tris').textContent = T.length + ' triangles (héros entier)';
  pjGlDessiner();
}
function pjGlDessiner() {
  const gl = PJ.gl; if (!gl) return;
  const cv = gl.canvas; cv.width = cv.clientWidth || 600; cv.height = cv.clientHeight || 480;
  gl.viewport(0, 0, cv.width, cv.height); gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
  gl.clearColor(1, 0.98, 0.94, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  const c = PJ.cible, oeil = [c[0] + Math.sin(PJ.yaw) * Math.cos(PJ.pitch) * PJ.dist, c[1] + Math.sin(PJ.pitch) * PJ.dist, c[2] + Math.cos(PJ.yaw) * Math.cos(PJ.pitch) * PJ.dist];
  const vp = mmul(perspective(0.75, cv.width / cv.height, 0.05, 50), regarder(oeil, c));
  apDessiner(gl, PJ.prog, PJ.sol, PJ.nsol, vp);
  apDessiner(gl, PJ.prog, PJ.buf, PJ.n, vp);
}
function pjSouris(cv) {
  let bas = null;
  cv.onpointerdown = e => { bas = {x: e.clientX, y: e.clientY, yaw: PJ.yaw, pitch: PJ.pitch, pan: e.button === 2 || e.shiftKey, c: PJ.cible.slice()}; cv.setPointerCapture(e.pointerId); };
  cv.onpointermove = e => { if (!bas) return; const dx = e.clientX - bas.x, dy = e.clientY - bas.y;
    if (bas.pan) { const k = PJ.dist / 500; PJ.cible = [bas.c[0] - Math.cos(PJ.yaw) * dx * k, bas.c[1] + dy * k, bas.c[2] + Math.sin(PJ.yaw) * dx * k]; }
    else { PJ.yaw = bas.yaw - dx * 0.01; PJ.pitch = Math.max(-1.4, Math.min(1.4, bas.pitch + dy * 0.01)); }
    pjGlDessiner(); };
  cv.onpointerup = () => { bas = null; };
  cv.oncontextmenu = e => e.preventDefault();
  cv.onwheel = e => { e.preventDefault(); PJ.dist = Math.max(0.6, Math.min(10, PJ.dist * (e.deltaY > 0 ? 1.1 : 0.9))); pjGlDessiner(); };
}

// ---------------------------------------------------------------- annuler / refaire
function pjMemo() { PJ.hist.push(JSON.stringify(PJ.formes)); if (PJ.hist.length > 200) PJ.hist.shift(); PJ.futur = []; PJ.change = true; pjEtat(); }
function pjAnnuler() { if (!PJ.hist.length) return; PJ.futur.push(JSON.stringify(PJ.formes)); PJ.formes = JSON.parse(PJ.hist.pop()); PJ.sel = Math.min(PJ.sel, PJ.formes.length - 1); pjTout(); }
function pjRefaire() { if (!PJ.futur.length) return; PJ.hist.push(JSON.stringify(PJ.formes)); PJ.formes = JSON.parse(PJ.futur.pop()); pjTout(); }
function pjEtat() { $('pj-annuler').disabled = !PJ.hist.length; $('pj-refaire').disabled = !PJ.futur.length; $('pj-etat').textContent = PJ.change ? 'Pas encore enregistré' : ''; }

// ---------------------------------------------------------------- la liste des pièces, l'essayage
const PJ_ETATS = {release: '', change: ' ✎', ajoute: ' ★'};
async function personnagesCharger(garder) {
  if (!PJ.gl) { pjGlInit($('pj-vue')); pjSouris($('pj-vue')); }
  const d = await api('apparence', {});
  Object.assign(PJ, {liste: d.pieces, couleurs: d.couleurs, depart: d.depart, parties: d.parties, jetons: d.jetons, version: d.version, FORMES: d.formes, succes: d.succes, saisons: d.saisons || {}});
  PJ.cache = PJ.cache || {};
  for (const p of PJ.liste) if (!PJ.cache[p.id] || PJ.cache[p.id]._v !== d.version) PJ.cache[p.id] = null;
  await Promise.all(PJ.liste.filter(p => !PJ.cache[p.id]).map(async p => { PJ.cache[p.id] = await api('apparence_piece', {id: p.id}); PJ.cache[p.id]._v = d.version; }));
  for (const k of PJ.parties) { if (!(k in PJ.essai)) PJ.essai[k] = d.depart[k] || ''; if (!PJ.coul[k]) PJ.coul[k] = (d.couleurs[k] || ['#888888'])[0]; }
  $('pj-n-partie').innerHTML = PJ.parties.filter(k => k !== 'peau').map(k => `<option value="${k}">${PJ_NOMS[k]}</option>`).join('');
  $('pj-depuis').innerHTML = '<option value="">(une simple forme)</option>' + PJ.liste.map(p => `<option value="${esc(p.id)}">${esc(PJ_NOMS[p.partie] + ' · ' + p.nom)}</option>`).join('');
  $('pj-saison').innerHTML = $('pj-n-saison').innerHTML = pjSaisonOptions('');
  $('pj-succes').innerHTML = '<option value="">(aucune)</option>' + PJ.succes.map(s => `<option value="${esc(s.id)}">${esc(s.nom)} (${esc(s.id)})</option>`).join('');
  { const a = $('pj-acc-partie'), v = a.value || 'cheveux';
    a.innerHTML = `<option value="@saison"${v === '@saison' ? ' selected' : ''}>★ Tenues de saison</option>` + PJ.parties.filter(k => k !== 'peau').map(k => `<option value="${k}"${k === v ? ' selected' : ''}>${PJ_NOMS[k]}</option>`).join(''); }
  pjListe(); pjEssai(); pjCouleurs(); pjAccesTable(); pjSaisons(); pjAccesVoir($('pj-n-acces').value, $('pj-n-prix-l'), null, $('pj-n-saison-l'));
  const id = garder || (PJ.fiche && PJ.fiche.id);
  if (id && PJ.liste.some(p => p.id === id)) await pjOuvrir(id, true);
  else if (PJ.liste.length) await pjOuvrir(PJ.liste[0].id, true);
}
function pjListe() {
  const f = PJ.filtre.toLowerCase();
  $('pj-liste').innerHTML = ['corps'].concat(PJ.parties.filter(k => k !== 'peau')).map(k => `<optgroup label="${PJ_NOMS[k]}">` +
    PJ.liste.filter(p => p.partie === k && (!f || p.nom.toLowerCase().includes(f) || p.id.includes(f)))
      .map(p => `<option value="${esc(p.id)}"${PJ.fiche && PJ.fiche.id === p.id ? ' selected' : ''}>${esc(p.nom)}${p.verrou ? (p.prix ? ' · ' + p.prix + ' p.' : '') + (!p.prix || p.succes ? ' 🔒' : '') : ''}${PJ.depart[k] === p.id ? ' · départ' : ''}${PJ_ETATS[p.etat] || ''}</option>`).join('') +
    '</optgroup>').join('');
}
// « Essayer avec » : la pièce et la couleur de chaque partie dans l'aperçu
function pjEssai() {
  $('pj-essai').innerHTML = PJ.parties.map(k => `<div class="m3-l"><b style="min-width:6.5em">${PJ_NOMS[k]}</b>` +
    (k === 'peau' ? '' : `<select data-e="${k}"${PJ.fiche && PJ.fiche.partie === k ? ' disabled' : ''}>${PJ_AUCUN[k] ? '<option value="">(aucun)</option>' : ''}` +
      PJ.liste.filter(p => p.partie === k).map(p => `<option value="${esc(p.id)}"${(PJ.fiche && PJ.fiche.partie === k ? PJ.fiche.id : PJ.essai[k]) === p.id ? ' selected' : ''}>${esc(p.nom)}</option>`).join('') + '</select>') +
    `<span class="pj-pal">${(PJ.couleurs[k] || []).map(c => `<span class="pastille${c === PJ.coul[k] ? ' sel' : ''}" data-k="${k}" data-c="${c}" style="background:${c}" title="${c}"></span>`).join('')}</span></div>`).join('');
  document.querySelectorAll('#pj-essai select').forEach(e => e.onchange = () => { PJ.essai[e.dataset.e] = e.value; pjGlMaj(); });
  document.querySelectorAll('#pj-essai .pastille').forEach(e => e.onclick = () => { PJ.coul[e.dataset.k] = e.dataset.c; pjEssai(); pjGlMaj(); });
}
async function pjOuvrir(id, force) {
  if (!force && PJ.change && !confirm('Les changements de ' + PJ.fiche.nom + ' ne sont pas enregistrés. Les oublier ?')) { pjListe(); return; }
  const j = await api('apparence_piece', {id}), l = PJ.liste.find(p => p.id === id) || {};
  PJ.fiche = j; PJ.formes = JSON.parse(JSON.stringify(j.formes || [])); PJ.sel = -1; PJ.hist = []; PJ.futur = []; PJ.change = false;
  $('pj-titre').textContent = PJ_NOMS[j.partie] + ' · ' + j.nom + ' (' + j.id + ')' + (l.etat === 'change' ? ' : changé sur le NAS' : l.etat === 'ajoute' ? ' : ajouté sur le NAS' : '');
  $('pj-nom').value = j.nom || ''; $('pj-aussi').value = j.aussi || ''; $('pj-acces').value = pjAcces(j); $('pj-prix').value = j.prix || 0;
  $('pj-succes').value = j.succes || ''; $('pj-saison').value = j.saison || ''; pjAccesVoir(pjAcces(j), $('pj-prix-l'), $('pj-succes-l'), $('pj-saison-l')); $('pj-remettre').disabled = l.etat !== 'change';
  pjListe(); pjEssai(); pjTout();
}

// ---------------------------------------------------------------- les formes de la pièce
function pjTout() { pjFormesListe(); pjFiche(); pjGlMaj(); pjEtat(); peintEtat('pj', PJ.formes); }
function pjFormesListe() {
  $('pj-formes').innerHTML = PJ.formes.map((s, i) => `<div class="m3-f${i === PJ.sel ? ' sel' : ''}" data-i="${i}">
    <span class="pastille" style="background:${esc(pjCouleur(s.couleur, PJ.fiche.partie))}"></span>${i + 1}. ${esc(s.forme)}<span class="leg">${s.jambe ? ' · jambe' : ''}${s.miroir ? ' ×2' : ''}${s.couleur[0] === '#' ? '' : ' · ' + esc(s.couleur)}</span></div>`).join('');
  document.querySelectorAll('#pj-formes .m3-f').forEach(e => e.onclick = () => { PJ.sel = +e.dataset.i === PJ.sel ? -1 : +e.dataset.i; pjFormesListe(); pjFiche(); pjGlMaj(); });
  $('pj-nb').textContent = PJ.formes.length + ' formes';
}
function pjChamp3(nom, titre, v, pas, min, max) {
  return `<div class="m3-l"><b>${titre}</b>` + ['x', 'y', 'z'].map((a, k) => `<label>${a}<input type="number" step="${pas}" min="${min}" max="${max}" data-c="${nom}" data-k="${k}" value="${(v || [0, 0, 0])[k]}">` +
    `<input type="range" step="${pas}" min="${min}" max="${max}" data-c="${nom}" data-k="${k}" value="${(v || [0, 0, 0])[k]}"></label>`).join('') + '</div>';
}
// une forme sur un bras (elle tourne avec lui en marchant) : comme apSurBras de source/apparence.h
function pjSurBras(s) { return typeof s.bras === 'boolean' ? s.bras : Math.abs(s.pos[0]) >= .19 && s.pos[1] >= .38 && s.pos[1] <= .62; }
function pjFiche() {
  const s = PJ.formes[PJ.sel], z = $('pj-fiche');
  if (!s) { z.innerHTML = '<p class="leg">Choisis une forme (elle s\'éclaire dans l\'aperçu), ou ajoutes-en une. Le héros regarde vers +z, les pieds en y = 0, la tête vers y = 1 (yeux à z = 0,27). « Sur la jambe » : la forme est posée sur chaque jambe, dans le repère de la hanche (y = 0 : la hanche, y = −0,35 : le sol).</p>'; return; }
  const cyl = s.forme === 'cylindre' || s.forme === 'cone', perso = s.couleur[0] === '#';
  z.innerHTML = `<div class="m3-l"><b>Forme</b><select id="pj-forme">${PJ.FORMES.concat(s.forme === 'tour' ? ['tour'] : []).map(f => `<option${f === s.forme ? ' selected' : ''}>${f}</option>`).join('')}</select>
      <label><input type="checkbox" id="pj-miroir"${s.miroir ? ' checked' : ''}> miroir (x → −x)</label>
      <label><input type="checkbox" id="pj-jambe"${s.jambe ? ' checked' : ''}> sur la jambe</label>
      ${s.jambe ? '' : `<label title="Une forme sur un bras bouge avec lui quand on marche. Sans choix : à hauteur des bras (y de 0,38 à 0,62) et sur le côté (x ≥ 0,19 ou ≤ −0,19).">
        <input type="checkbox" id="pj-bras"${pjSurBras(s) ? ' checked' : ''}> sur le bras${typeof s.bras === 'boolean' ? '' : ' (deviné)'}</label>`}</div>
    <div class="m3-l"><b>Couleur</b><select id="pj-cmode">${PJ.jetons.map(t => `<option value="${t}"${t === s.couleur ? ' selected' : ''}>${t === 'teinte' ? 'la couleur choisie (teinte)' : t === 'teinte-sombre' ? 'la couleur choisie, plus sombre' : t === 'teinte-claire' ? 'la couleur choisie, plus claire' : t === 'teinte-vive' ? 'la couleur choisie, plus vive' : 'la couleur : ' + PJ_NOMS[t]}</option>`).join('')}
      <option value="#"${perso ? ' selected' : ''}>une couleur fixe</option></select>${perso ? `<input type="color" id="pj-coul" value="${esc(s.couleur)}">` : ''}</div>
    ${pjChamp3('pos', 'Place', s.pos, 0.005, -1.5, 2)}${pjChamp3('taille', (s.forme === 'boite' || s.forme === 'prisme') ? 'Demi-côtés' : cyl ? 'Rayon, haut.' : 'Rayons', s.taille, 0.005, 0.001, 1)}${pjChamp3('rot', 'Rotation', s.rot || [0, 0, 0], 1, -180, 180)}
    <div class="m3-l"><b>Brille</b><input type="range" id="pj-lum" min="0" max="1" step="0.05" value="${s.lum || 0}"><span class="leg">${s.lum ? Math.round(s.lum * 100) + ' %' : 'non'}</span></div>
    ${texChamp(s, 'pj', () => pjFiche())}
    ${cyl ? `<div class="m3-l"><b>Rayon du bas</b><input type="number" id="pj-bas" min="0" max="2" step="0.05" value="${s.bas ?? 1}">
      <b>du haut</b><input type="number" id="pj-haut" min="0" max="2" step="0.05" value="${s.haut ?? (s.forme === 'cone' ? 0 : 1)}">
      <b>Côtés</b><input type="number" id="pj-seg" min="3" max="32" step="1" value="${s.seg || 8}"></div>` : ''}`;
  const maj = f => { pjMemo(); f(); pjFormesListe(); pjGlMaj(); };
  texBrancher(s, 'pj', maj, () => pjFiche());
  $('pj-forme').onchange = e => maj(() => { s.forme = e.target.value; delete s.bas; delete s.haut; delete s.seg; delete s.profil; pjFiche(); });
  $('pj-miroir').onchange = e => maj(() => { if (e.target.checked) s.miroir = true; else delete s.miroir; });
  $('pj-jambe').onchange = e => maj(() => {       // on garde la place à l'écran : on passe d'un repère à l'autre
    if (e.target.checked) { s.jambe = true; s.pos = [Math.abs(s.pos[0]) > .05 ? s.pos[0] - Math.sign(s.pos[0]) * .09 : s.pos[0], s.pos[1] - .32, s.pos[2]]; }
    else { delete s.jambe; s.pos = [s.pos[0], s.pos[1] + .32, s.pos[2]]; } pjFiche(); });
  if ($('pj-bras')) $('pj-bras').onchange = e => maj(() => { s.bras = e.target.checked; pjFiche(); });
  $('pj-cmode').onchange = e => maj(() => { s.couleur = e.target.value === '#' ? pjCouleur(s.couleur, PJ.fiche.partie) : e.target.value; pjFiche(); });
  if ($('pj-coul')) { $('pj-coul').oninput = e => { if (!$('pj-coul')._m) { pjMemo(); $('pj-coul')._m = 1; } s.couleur = e.target.value; pjFormesListe(); pjGlMaj(); };
    $('pj-coul').onchange = () => { $('pj-coul')._m = 0; }; }
  $('pj-lum').onchange = e => maj(() => { const v = +e.target.value; if (v) s.lum = v; else delete s.lum; pjFiche(); });
  for (const k of ['bas', 'haut', 'seg']) if ($('pj-' + k)) $('pj-' + k).onchange = e => maj(() => { s[k] = +e.target.value; });
  z.querySelectorAll('input[data-c]').forEach(inp => {
    inp.onpointerdown = inp.onfocus = () => { inp._m = 0; };
    inp.oninput = () => {
      if (!inp._m) { pjMemo(); inp._m = 1; }
      const c = inp.dataset.c, k = +inp.dataset.k, v = parseFloat(inp.value); if (isNaN(v)) return;
      if (!s[c]) s[c] = [0, 0, 0]; s[c][k] = v;
      z.querySelectorAll(`input[data-c="${c}"][data-k="${k}"]`).forEach(o => { if (o !== inp) o.value = v; });
      pjGlMaj();
    };
  });
}

// ---------------------------------------------------------------- les couleurs proposées et les pièces de départ
function pjCouleurs() {
  $('pj-pals').innerHTML = PJ.parties.map(k => `<div class="m3-l" data-pal="${k}"><b style="min-width:6.5em">${PJ_NOMS[k]}</b>` +
    (PJ.couleurs[k] || []).map((c, i) => `<input type="color" data-k="${k}" data-i="${i}" value="${esc(c)}" style="width:2.2em">`).join('') +
    `<button class="b gris petit" data-plus="${k}">+</button><button class="b gris petit" data-moins="${k}">−</button>` +
    (k === 'peau' ? '' : `<span class="leg">départ</span><select data-dep="${k}">${PJ_AUCUN[k] ? '<option value="">(aucun)</option>' : ''}` +
      PJ.liste.filter(p => p.partie === k).map(p => `<option value="${esc(p.id)}"${PJ.depart[k] === p.id ? ' selected' : ''}>${esc(p.nom)}</option>`).join('') + '</select>') + '</div>').join('');
  const ch = () => { $('pj-pals-etat').textContent = 'Pas encore enregistré'; };
  document.querySelectorAll('#pj-pals input[type=color]').forEach(e => e.oninput = () => { PJ.couleurs[e.dataset.k][+e.dataset.i] = e.value; ch(); pjEssai(); pjGlMaj(); });
  document.querySelectorAll('#pj-pals [data-plus]').forEach(e => e.onclick = () => { const l = PJ.couleurs[e.dataset.plus]; if (l.length < 24) l.push(l[l.length - 1] || '#888888'); ch(); pjCouleurs(); pjEssai(); });
  document.querySelectorAll('#pj-pals [data-moins]').forEach(e => e.onclick = () => { const l = PJ.couleurs[e.dataset.moins]; if (l.length > 1) l.pop(); ch(); pjCouleurs(); pjEssai(); });
  document.querySelectorAll('#pj-pals select').forEach(e => e.onchange = () => { PJ.depart[e.dataset.dep] = e.value; ch(); });
}

// ---------------------------------------------------------------- comment avoir une pièce (demande de steve, 2026-12-21) : de base, à gagner, en vente, les deux
// (dans le jeu : apLibre de source/apparence.h ; « verrou » ferme la pièce, « prix » la met en vente, « succes » : la médaille qui l'ouvre)
function pjAcces(p) { return !p.verrou ? 'base' : (p.prix || 0) > 0 ? (p.succes ? 'deux' : 'vente') : 'gagner'; }
function pjAccesChamps(acces, prix, succes, saison) {
  const vente = acces === 'vente' || acces === 'deux';
  return {verrou: acces !== 'base', prix: vente ? Math.max(50, +prix || 500) : 0, succes: acces === 'gagner' || acces === 'deux' ? succes || '' : '', saison: vente ? saison || '' : ''};
}
// montrer le prix et la médaille seulement quand ils servent
function pjAccesVoir(acces, prixL, succesL, saisonL) { if (saisonL) saisonL.style.display = acces === 'vente' || acces === 'deux' ? '' : 'none'; if (prixL) prixL.style.display = acces === 'vente' || acces === 'deux' ? '' : 'none'; if (succesL) succesL.style.display = acces === 'gagner' || acces === 'deux' ? '' : 'none'; }
function pjAccesTable() {
  const k = $('pj-acc-partie').value || 'cheveux', opt = (v, t, s) => `<option value="${v}"${v === s ? ' selected' : ''}>${t}</option>`;
  PJ.acc = PJ.acc || {};
  $('pj-acc').innerHTML = PJ.liste.filter(p => k === '@saison' ? p.saison : p.partie === k).map(p => {
    const a = PJ.acc[p.id] || {acces: pjAcces(p), prix: p.prix || 0, succes: p.succes || '', saison: p.saison || ''};
    return `<tr data-id="${esc(p.id)}"><td>${esc(p.nom)}${k === '@saison' ? ` <span class="leg">(${PJ_NOMS[p.partie].toLowerCase()})</span>` : ''}${PJ.depart[k] === p.id ? ' <span class="leg">(départ)</span>' : ''}</td>` +
      `<td><select data-a="acces">${opt('base', 'De base', a.acces)}${opt('gagner', 'À gagner', a.acces)}${opt('vente', 'En vente', a.acces)}${opt('deux', 'À gagner ou en vente', a.acces)}</select></td>` +
      `<td><input type="number" data-a="prix" min="0" step="50" style="width:6em" value="${a.prix || ''}"${a.acces === 'vente' || a.acces === 'deux' ? '' : ' disabled'}></td>` +
      `<td><select data-a="succes"${a.acces === 'gagner' || a.acces === 'deux' ? '' : ' disabled'}><option value="">(une médaille ou la couture qui la donne)</option>` +
      PJ.succes.map(s => opt(esc(s.id), esc(s.nom), a.succes)).join('') + '</select></td>' +
      `<td><select data-a="saison"${a.acces === 'vente' || a.acces === 'deux' ? '' : ' disabled'}>${pjSaisonOptions(a.saison)}</select></td></tr>`;
  }).join('');
  document.querySelectorAll('#pj-acc tr').forEach(tr => tr.querySelectorAll('[data-a]').forEach(e => e.onchange = e.oninput = () => {
    const v = {acces: tr.querySelector('[data-a=acces]').value, prix: tr.querySelector('[data-a=prix]').value, succes: tr.querySelector('[data-a=succes]').value, saison: tr.querySelector('[data-a=saison]').value};
    if ((v.acces === 'vente' || v.acces === 'deux') && !(+v.prix > 0)) v.prix = 500;
    PJ.acc[tr.dataset.id] = v; $('pj-acc-etat').textContent = 'Pas encore enregistré';
    if (e.dataset.a === 'acces') pjAccesTable();
  }));
}

// ---------------------------------------------------------------- les saisons (idée choisie par steve, 2026-12-22) : quand les tenues sont en vente dans les boutiques
// (« saisons » d'apparence3d.json : {id: {nom, du, au, etat, remise, texte}} ; dans le jeu : apSaisonOuverte de apparence.h, la page de tenues.h)
const PJ_MOIS = ['janvier', 'février', 'mars', 'avril', 'mai', 'juin', 'juillet', 'août', 'septembre', 'octobre', 'novembre', 'décembre'];
function pjSaisonOptions(v) { return '<option value="">toute l\'année</option>' + Object.entries(PJ.saisons).map(([id, s]) => `<option value="${esc(id)}"${id === v ? ' selected' : ''}>${esc(s.nom)}</option>`).join(''); }
function pjSaisonOuverte(s) {
  if (s.etat === 'ouverte' || s.etat === 'fermee') return s.etat === 'ouverte';
  const d = new Date(), j = String(d.getMonth() + 1).padStart(2, '0') + '-' + String(d.getDate()).padStart(2, '0');
  return s.du <= s.au ? j >= s.du && j <= s.au : j >= s.du || j <= s.au;
}
function pjSaisons() {
  PJ.sais = JSON.parse(JSON.stringify(PJ.saisons)); $('pj-sais-etat').textContent = ''; pjSaisonsTable();
}
function pjSaisonsTable() {
  const date = (id, k, v) => { const [m, j] = v.split('-').map(Number);
    return `<span style="white-space:nowrap"><input type="number" min="1" max="31" style="width:3.6em" data-s="${esc(id)}" data-d="${k}" data-q="j" value="${j}">` +
      `<select data-s="${esc(id)}" data-d="${k}" data-q="m" style="width:auto">${PJ_MOIS.map((n, i) => `<option value="${i + 1}"${i + 1 === m ? ' selected' : ''}>${n}</option>`).join('')}</select></span>`; };
  $('pj-sais').innerHTML = Object.entries(PJ.sais).map(([id, s]) => {
    const n = PJ.liste.filter(p => p.saison === id).length, opt = (v, t) => `<option value="${v}"${s.etat === v ? ' selected' : ''}>${t}</option>`;
    return `<tr><td><input type="text" data-s="${esc(id)}" data-c="nom" maxlength="39" style="width:10em" value="${esc(s.nom)}"><br><span class="leg">${n} pièce${n > 1 ? 's' : ''} · ${pjSaisonOuverte(s) ? '<b>en vente aujourd\'hui</b>' : 'fermée aujourd\'hui'}</span></td>` +
      `<td>${date(id, 'du', s.du)}</td><td>${date(id, 'au', s.au)}</td>` +
      `<td><select data-s="${esc(id)}" data-c="etat" style="width:auto">${opt('auto', 'Selon les dates')}${opt('ouverte', 'Ouverte maintenant')}${opt('fermee', 'Fermée')}</select></td>` +
      `<td style="white-space:nowrap"><input type="number" min="0" max="90" step="5" data-s="${esc(id)}" data-c="remise" style="width:4.2em" value="${s.remise || 0}"> %</td>` +
      `<td><input type="text" data-s="${esc(id)}" data-c="texte" maxlength="150" value="${esc(s.texte || '')}" placeholder="(pas d'annonce)"></td>` +
      `<td><button class="b gris petit" data-moins-s="${esc(id)}" title="Enlever cette saison">✕</button></td></tr>`; }).join('');
  const change = () => { $('pj-sais-etat').textContent = 'Pas encore enregistré'; };
  document.querySelectorAll('#pj-sais [data-c]').forEach(e => e.onchange = () => { PJ.sais[e.dataset.s][e.dataset.c] = e.dataset.c === 'remise' ? Math.max(0, Math.min(90, +e.value || 0)) : e.value; change(); if (e.dataset.c === 'etat') pjSaisonsTable(); });
  document.querySelectorAll('#pj-sais [data-d]').forEach(e => e.onchange = () => { const s = PJ.sais[e.dataset.s], v = s[e.dataset.d].split('-');
    v[e.dataset.q === 'm' ? 0 : 1] = String(+e.value || 1).padStart(2, '0');
    v[1] = String(Math.max(1, Math.min(new Date(2024, +v[0], 0).getDate(), +v[1]))).padStart(2, '0');        // (pas de 31 juin)
    s[e.dataset.d] = v.join('-'); change(); pjSaisonsTable(); });
  document.querySelectorAll('#pj-sais [data-moins-s]').forEach(e => e.onclick = () => { const id = e.dataset.moinsS, n = PJ.liste.filter(p => p.saison === id).length;
    if (n && !confirm('Enlever la saison « ' + PJ.sais[id].nom + ' » ?\n\nSes ' + n + ' pièces seront en vente toute l\'année dans Mon apparence. Pour ne plus les vendre, choisir plutôt « Fermée ».')) return;
    delete PJ.sais[id]; change(); pjSaisonsTable(); });
}

// ---------------------------------------------------------------- les boutons
function pjBoutons() {
  // peindre sur le modèle (peindre3d.js) : contenu/peintures/piece-<id>.png ; une couleur du joueur (« teinte »…) teinte l'image
  const pjAppliquer = f => { pjMemo(); f(PJ.formes); pjTout(); };
  $('pj-peindre').onclick = () => { if (!PJ.fiche) return;
    peindreOuvrir({titre: PJ.fiche.nom || PJ.fiche.id, formes: PJ.formes, nom: peintNom('piece-' + PJ.fiche.id), cible: [0, 0.8, 0], dist: 2.2, appliquer: pjAppliquer,
                   vue: formes => formes.map(f => Object.assign({}, f, {couleur: pjCouleur(f.couleur, PJ.fiche.partie), teinte: f.couleur[0] !== '#'}))}).catch(e => toast(e.message)); };
  $('pj-sanspeinture').onclick = () => { if (PJ.fiche) peindreEnlever({titre: PJ.fiche.nom || PJ.fiche.id, appliquer: pjAppliquer}); };
  $('pj-chercher').oninput = e => { PJ.filtre = e.target.value; pjListe(); };
  $('pj-liste').onchange = e => pjOuvrir(e.target.value).catch(x => toast(x.message));
  for (const k of ['nom', 'aussi', 'prix']) $('pj-' + k).oninput = () => { PJ.change = true; pjEtat(); };
  $('pj-acces').onchange = () => { if (($('pj-acces').value === 'vente' || $('pj-acces').value === 'deux') && !(+$('pj-prix').value > 0)) $('pj-prix').value = 500;
    pjAccesVoir($('pj-acces').value, $('pj-prix-l'), $('pj-succes-l'), $('pj-saison-l')); PJ.change = true; pjEtat(); };
  $('pj-saison').onchange = $('pj-succes').onchange = () => { PJ.change = true; pjEtat(); };
  $('pj-n-acces').onchange = () => pjAccesVoir($('pj-n-acces').value, $('pj-n-prix-l'), null, $('pj-n-saison-l'));
  $('pj-sais-plus').onclick = () => { const nom = $('pj-sais-nom').value.trim(); if (!nom) { toast('Donner un nom à la saison.'); return; }
    const id = nom.replace(/œ/gi, 'oe').normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 22).replace(/-+$/, '');
    if (id.length < 2 || PJ.sais[id]) { toast(PJ.sais[id] ? 'Cette saison existe déjà.' : 'Ce nom est trop court.'); return; }
    PJ.sais[id] = {nom: nom.slice(0, 39), du: '01-01', au: '01-31', etat: 'auto', remise: 20, texte: ''}; $('pj-sais-nom').value = ''; $('pj-sais-etat').textContent = 'Pas encore enregistré'; pjSaisonsTable(); };
  $('pj-sais-ok').onclick = () => agir($('pj-sais-ok'), async () => {
    if ((PJ.change || Object.keys(PJ.acc || {}).length) && !confirm('D\'autres changements de cette page ne sont pas enregistrés. Les oublier ?')) return;
    await api('apparence_saisons', {version: PJ.version, saisons: PJ.sais});
    PJ.acc = {}; PJ.change = false; $('pj-acc-etat').textContent = ''; toast('Saisons enregistrées. Les consoles les prendront au prochain lancement.');
    await personnagesCharger(PJ.fiche && PJ.fiche.id);
  });
  $('pj-acc-partie').onchange = pjAccesTable;
  $('pj-acc-ok').onclick = () => agir($('pj-acc-ok'), async () => {
    const pieces = {};
    for (const [id, v] of Object.entries(PJ.acc || {})) pieces[id] = pjAccesChamps(v.acces, v.prix, v.succes, v.saison);
    if (!Object.keys(pieces).length) { toast('Rien à enregistrer.'); return; }
    if (PJ.change && !confirm('Les changements de ' + PJ.fiche.nom + ' ne sont pas enregistrés. Les oublier ?')) return;
    const r = await api('apparence_acces', {version: PJ.version, pieces});
    PJ.acc = {}; PJ.change = false; $('pj-acc-etat').textContent = ''; toast(r.n + ' pièce(s) enregistrée(s). Les consoles le prendront au prochain lancement.');
    await personnagesCharger(PJ.fiche && PJ.fiche.id);
  });
  $('pj-ajouter').onclick = () => { pjMemo(); PJ.formes.push({forme: 'sphere', pos: [0, 1.2, 0], taille: [.1, .1, .1], couleur: 'teinte'}); PJ.sel = PJ.formes.length - 1; pjTout(); };
  $('pj-dupliquer').onclick = () => { if (PJ.sel < 0) return; pjMemo(); const c = JSON.parse(JSON.stringify(PJ.formes[PJ.sel])); c.pos[0] += 0.03; PJ.formes.splice(PJ.sel + 1, 0, c); PJ.sel++; pjTout(); };
  $('pj-enlever').onclick = () => { if (PJ.sel < 0 || PJ.formes.length <= 1) return; pjMemo(); PJ.formes.splice(PJ.sel, 1); PJ.sel = Math.min(PJ.sel, PJ.formes.length - 1); pjTout(); };
  $('pj-monter').onclick = () => { const i = PJ.sel; if (i < 1) return; pjMemo(); [PJ.formes[i - 1], PJ.formes[i]] = [PJ.formes[i], PJ.formes[i - 1]]; PJ.sel--; pjTout(); };
  $('pj-descendre').onclick = () => { const i = PJ.sel; if (i < 0 || i >= PJ.formes.length - 1) return; pjMemo(); [PJ.formes[i + 1], PJ.formes[i]] = [PJ.formes[i], PJ.formes[i + 1]]; PJ.sel++; pjTout(); };
  $('pj-annuler').onclick = pjAnnuler; $('pj-refaire').onclick = pjRefaire;
  $('pj-face').onclick = () => { PJ.yaw = 0; PJ.pitch = 0.1; pjGlDessiner(); };
  $('pj-cote').onclick = () => { PJ.yaw = Math.PI / 2; PJ.pitch = 0.1; pjGlDessiner(); };
  $('pj-dos').onclick = () => { PJ.yaw = Math.PI; PJ.pitch = 0.1; pjGlDessiner(); };
  $('pj-tete').onclick = () => { PJ.cible = [0, 1.05, 0]; PJ.dist = 1.6; pjGlDessiner(); };
  $('pj-entier').onclick = () => { PJ.cible = [0, 0.62, 0]; PJ.dist = 3.2; pjGlDessiner(); };
  $('pj-json').onclick = () => { const t = prompt('Les formes en JSON (copier, ou coller d\'autres formes) :', JSON.stringify(PJ.formes));
    if (t && t !== JSON.stringify(PJ.formes)) { try { const m = JSON.parse(t); if (!Array.isArray(m) || !m.length) throw 0; pjMemo(); PJ.formes = m; PJ.sel = -1; pjTout(); } catch (e) { toast('JSON mal écrit.'); } } };
  // le héros entier comme dans l'aperçu (la pièce ouverte d'abord), une forme = un objet dans Blender
  $('pj-blender').onclick = () => { if (PJ.fiche) agir($('pj-blender'), async () => toast(await glbTelecharger('personnage-' + PJ.fiche.id + '.glb', pjBlenderParties()))); };
  $('pj-enregistrer').onclick = () => agir($('pj-enregistrer'), async () => {
    await api('apparence_ecrire', Object.assign({id: PJ.fiche.id, version: PJ.version, nom: $('pj-nom').value, aussi: $('pj-aussi').value, formes: PJ.formes},
                                                pjAccesChamps($('pj-acces').value, $('pj-prix').value, $('pj-succes').value, $('pj-saison').value)));
    PJ.change = false; toast('Enregistré. Les consoles le prendront au prochain lancement.');
    await personnagesCharger(PJ.fiche.id);
  });
  $('pj-remettre').onclick = () => { if (!confirm('Remettre ' + PJ.fiche.nom + ' comme dans la Release ?')) return;
    agir($('pj-remettre'), async () => { await api('apparence_remettre', {id: PJ.fiche.id}); PJ.change = false; await personnagesCharger(PJ.fiche.id); toast('Remis comme dans la Release.'); }); };
  $('pj-supprimer').onclick = () => {
    if (!confirm('Supprimer « ' + PJ.fiche.nom + ' » ?\n\nLes joueurs qui la portent reprennent la pièce de départ. On peut la retrouver dans l\'historique de l\'atelier (apparence3d.json).')) return;
    agir($('pj-supprimer'), async () => { await api('apparence_supprimer', {id: PJ.fiche.id}); PJ.change = false; PJ.fiche = null; await personnagesCharger(); toast('Pièce supprimée.'); });
  };
  $('pj-creer').onclick = () => agir($('pj-creer'), async () => {
    if (PJ.change && !confirm('Les changements de ' + PJ.fiche.nom + ' ne sont pas enregistrés. Les oublier ?')) return;
    const r = await api('apparence_nouvelle', {id: $('pj-n-id').value, nom: $('pj-n-nom').value, partie: $('pj-n-partie').value, depuis: $('pj-depuis').value,
                                                ...pjAccesChamps($('pj-n-acces').value, $('pj-n-prix').value, '', $('pj-n-saison').value)});
    $('pj-n-id').value = $('pj-n-nom').value = ''; PJ.change = false; await personnagesCharger(r.id); toast('Pièce créée : on peut maintenant changer ses formes.');
  });
  $('pj-pals-ok').onclick = () => agir($('pj-pals-ok'), async () => {
    await api('apparence_couleurs', {version: PJ.version, couleurs: PJ.couleurs, depart: PJ.depart});
    $('pj-pals-etat').textContent = ''; toast('Couleurs enregistrées.'); await personnagesCharger();
  });
  document.addEventListener('keydown', e => {
    if ($('p-persos').classList.contains('cache') || /INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) return;
    if ((e.ctrlKey || e.metaKey) && e.key === 'z') { e.preventDefault(); pjAnnuler(); }
    else if ((e.ctrlKey || e.metaKey) && e.key === 'y') { e.preventDefault(); pjRefaire(); }
    else if (e.key === 'Delete') $('pj-enlever').click();
  });
  window.addEventListener('beforeunload', e => { if (PJ.change) { e.preventDefault(); e.returnValue = ''; } });
  window.addEventListener('resize', () => { if (!$('p-persos').classList.contains('cache')) pjGlDessiner(); });
}
pjBoutons();
