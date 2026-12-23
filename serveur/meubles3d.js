// L'éditeur des meubles et des décors 3D (page d'admin → Modèles 3D → Meubles / Décors, demandes de steve).
// Les décors des cartes (arbres, rochers, lanternes… : contenu/decors3d.json, decorJSON de source/decors.h) ont les mêmes formes ;
// ils n'ont pas d'objet ni de boutique, mais « tourner » et « varier » (chaque case les tourne et change leur taille au hasard).
// Un meuble = des formes simples (contenu/meubles3d.json, lu par meubleJSON() de source/decors.h) : boite, sphere, cylindre, cone.
// L'aperçu les dessine avec formesTriangles() de modeles3d.js (mêmes calculs que le jeu). Un meuble du jeu a aussi ses objets
// « meuble-<sorte>[-<style>] » (objets.json : nom, prix ; le style ne fait que teinter) et peut être vendu à la boutique de Capucine.
// On peut changer un meuble, en ajouter un (copié d'un autre), en supprimer un, ou le remettre comme dans la Release.
// Variantes (demande de steve, 2026-12-15) : chaque style d'un meuble (noel, asie…) ou chaque variante d'un décor peut avoir son propre
// modèle (formes ou .glb) et ses propres textures / peinture (« variantes » de la fiche) ; un style sans variante = le modèle de base teinté.
'use strict';
const MB = {genre: 'meubles', liste: [], version: '', fiche: null, formes: [], objets: [], vendu: false, sel: -1, hist: [], futur: [], change: false,
            yaw: 0.7, pitch: 0.35, dist: 2.4, cible: [0, 0.45, 0], gl: null, prog: null, buf: null, n: 0, filtre: '', style: 'standard',
            var: '', modeles: {'': {formes: [], glb: ''}}, varOrdre: []};
// les teintes des styles (TEINTES de source/maison.h)
const MB_TEINTES = {standard: [1, 1, 1], noel: [1.12, .86, .86], asie: [1.08, .9, .8], rustique: [.86, .76, .66], moderne: [.9, .97, 1.08],
  cottage: [1.1, .98, .96], foret: [.9, 1, .8], mer: [.9, 1, 1.1], hiver: [1.02, 1.04, 1.1]};

// ---------------------------------------------------------------- WebGL (comme modeles3d.js, sur son propre canevas)
function mbGlInit(cv) {
  const gl = cv.getContext('webgl', {preserveDrawingBuffer: true, antialias: true});
  if (!gl) { cv.replaceWith(Object.assign(document.createElement('p'), {textContent: 'Ce navigateur ne sait pas faire de WebGL : pas d\'aperçu.'})); return; }
  const pr = apProgramme(gl, true);
  MB.gl = gl; MB.prog = pr; MB.buf = gl.createBuffer(); MB.sol = gl.createBuffer();
  // le sol : la case du meuble (1 m) en clair, les cases voisines plus foncées ; un carreau = 25 cm
  const s = [];
  for (let i = -6; i < 6; i++) for (let j = -6; j < 6; j++) {
    const dedans = i >= -2 && i < 2 && j >= -2 && j < 2, f = (i + j) & 1;
    const c = dedans ? (f ? [.95, .91, .84] : [.89, .84, .76]) : (f ? [.8, .76, .7] : [.74, .7, .64]), a = i * .25, b = j * .25;
    for (const [x, z] of [[a, b], [a, b + .25], [a + .25, b + .25], [a, b], [a + .25, b + .25], [a + .25, b]]) s.push(x, 0, z, 0, 1, 0, ...c);
  }
  gl.bindBuffer(gl.ARRAY_BUFFER, MB.sol); gl.bufferData(gl.ARRAY_BUFFER, apSol(s), gl.STATIC_DRAW); MB.nsol = s.length / 9;
  TEX3D.abonnes.push(() => mbGlDessiner());
}
const mbEdite = () => MB.modeles[MB.var] ? MB.var : '';       // le modèle qu'on change : la variante, ou celui de base
function mbTeinte(hex) {
  const t = mbEdite() ? [1, 1, 1] : MB_TEINTES[MB.style] || [1, 1, 1], c = hexRGB(hex);
  return '#' + c.map((v, k) => Math.max(0, Math.min(255, Math.round(v * t[k] * 255))).toString(16).padStart(2, '0')).join('');
}
function mbGlMaj() {
  if (!MB.gl) return;
  // une forme peinte : l'image, teintée par le style (comme le jeu : la teinte du style teinte tout le meuble)
  const vue = MB.formes.map(f => Object.assign({}, f, f.peinture ? {couleur: mbTeinte('#ffffff'), teinte: true} : {couleur: mbTeinte(f.couleur)}));
  let T = formesTriangles(vue, MB.sel, false, undefined, DEC() && $('mb-relier').checked ? -1 : undefined);   // relié : comme seul sur sa case
  if (MB.glbT) T = MB.glbT.concat(T);              // le modèle .glb importé (Blender), sous les formes
  const v = apSommets(T);
  MB.gl.bindBuffer(MB.gl.ARRAY_BUFFER, MB.buf); MB.gl.bufferData(MB.gl.ARRAY_BUFFER, v, MB.gl.DYNAMIC_DRAW); MB.n = T.length * 3;
  $('mb-tris').textContent = T.length + ' triangles (aperçu)';
  mbGlDessiner();
}
function mbGlDessiner() {
  const gl = MB.gl; if (!gl) return;
  const cv = gl.canvas; cv.width = cv.clientWidth || 600; cv.height = cv.clientHeight || 480;
  gl.viewport(0, 0, cv.width, cv.height); gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
  gl.clearColor(1, 0.98, 0.94, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  const c = MB.cible, oeil = [c[0] + Math.sin(MB.yaw) * Math.cos(MB.pitch) * MB.dist, c[1] + Math.sin(MB.pitch) * MB.dist, c[2] + Math.cos(MB.yaw) * Math.cos(MB.pitch) * MB.dist];
  const vp = mmul(perspective(0.75, cv.width / cv.height, 0.05, 50), regarder(oeil, c));
  apDessiner(gl, MB.prog, MB.sol, MB.nsol, vp);
  apDessiner(gl, MB.prog, MB.buf, MB.n, vp);
}
function mbSouris(cv) {
  let bas = null;
  cv.onpointerdown = e => { bas = {x: e.clientX, y: e.clientY, yaw: MB.yaw, pitch: MB.pitch, pan: e.button === 2 || e.shiftKey, c: MB.cible.slice()}; cv.setPointerCapture(e.pointerId); };
  cv.onpointermove = e => { if (!bas) return; const dx = e.clientX - bas.x, dy = e.clientY - bas.y;
    if (bas.pan) { const k = MB.dist / 500; MB.cible = [bas.c[0] - Math.cos(MB.yaw) * dx * k, bas.c[1] + dy * k, bas.c[2] + Math.sin(MB.yaw) * dx * k]; }
    else { MB.yaw = bas.yaw - dx * 0.01; MB.pitch = Math.max(-1.4, Math.min(1.4, bas.pitch + dy * 0.01)); }
    mbGlDessiner(); };
  cv.onpointerup = () => { bas = null; };
  cv.oncontextmenu = e => e.preventDefault();
  cv.onwheel = e => { e.preventDefault(); MB.dist = Math.max(0.5, Math.min(10, MB.dist * (e.deltaY > 0 ? 1.1 : 0.9))); mbGlDessiner(); };
}

// ---------------------------------------------------------------- annuler / refaire
function mbMemo() { MB.hist.push(JSON.stringify(MB.formes)); if (MB.hist.length > 200) MB.hist.shift(); MB.futur = []; MB.change = true; mbEtat(); }
function mbAnnuler() { if (!MB.hist.length) return; MB.futur.push(JSON.stringify(MB.formes)); MB.formes = JSON.parse(MB.hist.pop()); MB.sel = Math.min(MB.sel, MB.formes.length - 1); mbTout(); }
function mbRefaire() { if (!MB.futur.length) return; MB.hist.push(JSON.stringify(MB.formes)); MB.formes = JSON.parse(MB.futur.pop()); mbTout(); }
function mbEtat() { $('mb-annuler').disabled = !MB.hist.length; $('mb-refaire').disabled = !MB.futur.length; $('mb-etat').textContent = MB.change ? 'Pas encore enregistré' : ''; }

// ---------------------------------------------------------------- la liste des meubles
const MB_ETATS = {release: '', change: ' ✎', ajoute: ' ★'};
const DEC = () => MB.genre === 'decors';
// un décor a « nom » (son identifiant dans les cartes) et « titre » ; on les ramène à « sorte » et « nom » comme un meuble
const mbDecor = x => Object.assign({}, x, {sorte: x.nom, nom: x.titre || x.nom, objets: [], vendu: false, references: []});
async function meublesCharger(garder, genre) {
  if (!MB.gl) { mbGlInit($('mb-vue')); mbSouris($('mb-vue')); }
  if (genre && genre !== MB.genre) {
    if (MB.change && !confirm('Les changements de ' + MB.fiche.nom + ' ne sont pas enregistrés. Les oublier ?')) return;
    MB.genre = genre; MB.fiche = null; MB.change = false; MB.filtre = ''; $('mb-chercher').value = '';
    MB.cible = DEC() ? [0, 0.9, 0] : [0, 0.45, 0]; MB.dist = DEC() ? 4.2 : 2.4; }
  document.querySelectorAll('.mb-meuble').forEach(e => e.classList.toggle('cache', DEC()));
  document.querySelectorAll('.mb-decor').forEach(e => e.classList.toggle('cache', !DEC()));
  $('mb-liste-titre').textContent = DEC() ? 'Décors des cartes' : 'Meubles';
  $('mb-n-titre').textContent = DEC() ? 'Nouveau décor' : 'Nouveau meuble';
  $('mb-supprimer').textContent = DEC() ? 'Supprimer ce décor' : 'Supprimer ce meuble';
  const d = await api(DEC() ? 'decors' : 'meubles', {});
  MB.liste = DEC() ? d.decors.map(mbDecor) : d.meubles; MB.version = d.version; MB.FORMES = d.formes; MB.STYLES = d.styles || ['standard'];
  $('mb-depuis').innerHTML = '<option value="">(' + (DEC() ? 'une simple boule' : 'une simple caisse') + ')</option>' + MB.liste.map(m => `<option value="${esc(m.sorte)}">${esc(m.nom)}</option>`).join('');
  $('mb-sans').textContent = DEC() && d.sans.length ? 'Gardés dans le jeu (ils dépendent de leurs voisins ou de la carte) : ' + d.sans.join(', ') + '.' : '';
  meublesListe();
  const s = garder || (MB.fiche && MB.fiche.sorte);
  if (s && MB.liste.some(m => m.sorte === s)) await meubleOuvrir(s, true);
  else if (MB.liste.length) await meubleOuvrir(MB.liste[0].sorte, true);
}
function meublesListe() {
  const f = MB.filtre.toLowerCase();
  $('mb-liste').innerHTML = MB.liste.filter(m => !f || m.nom.toLowerCase().includes(f) || m.sorte.includes(f))
    .map(m => `<option value="${esc(m.sorte)}"${MB.fiche && MB.fiche.sorte === m.sorte ? ' selected' : ''}>${esc(m.nom)} (${esc(m.sorte)})${m.objets.length || DEC() ? '' : ' · décor'}${MB_ETATS[m.etat] || ''}</option>`).join('');
}
async function meubleOuvrir(sorte, force) {
  if (!force && MB.change && !confirm('Les changements de ' + MB.fiche.nom + ' ne sont pas enregistrés. Les oublier ?')) { meublesListe(); return; }
  const j = DEC() ? mbDecor(await api('decor', {nom: sorte})) : await api('meuble', {sorte}), l = MB.liste.find(m => m.sorte === sorte) || {objets: [], cartes: []};
  MB.fiche = j; MB.version = j.version; MB.formes = JSON.parse(JSON.stringify(j.formes || [])); MB.objets = JSON.parse(JSON.stringify(l.objets));
  MB.vendu = l.vendu; MB.sel = -1; MB.hist = []; MB.futur = []; MB.change = false;
  MB.modeles = {'': {formes: MB.formes, glb: j.glb || ''}}; MB.varOrdre = [];
  for (const v of j.variantes || []) { MB.modeles[v.id] = {formes: JSON.parse(JSON.stringify(v.formes || [])), glb: v.glb || '', nom: v.nom}; MB.varOrdre.push(v.id); }
  MB.var = ''; MB.style = 'standard';
  await mbGlbPrendre(j.glb || '');
  if (DEC()) {   // la caméra s'éloigne pour un grand décor (bâtiment : 3 x 3 cases)
    let h = 0.5, r = 0.5;
    for (const s of MB.formes) { const p = s.pos || [0, 0, 0], t = s.taille || [.1, .1, .1];
      h = Math.max(h, p[1] + t[1]); r = Math.max(r, Math.abs(p[0]) + t[0], Math.abs(p[2]) + t[2]); }
    MB.cible = [0, h / 2, 0]; MB.dist = Math.max(2.4, Math.max(h, r * 2) * 1.9); }
  $('mb-titre').textContent = j.nom + ' (' + j.sorte + ')' + (l.etat === 'change' ? ' : changé sur le NAS' : l.etat === 'ajoute' ? ' : ajouté sur le NAS' : '');
  $('mb-nom').value = j.nom || '';
  $('mb-vendu').checked = !!l.vendu; $('mb-vendu').disabled = !l.objets.length;
  const ds = j.dessus || {}; $('mb-petit').checked = !!j.petit; $('mb-dessus-h').value = j.dessus ? ds.haut || 0 : ''; $('mb-dessus-n').value = j.dessus ? ds.places || 3 : 0;
  const en = j.enseigne; $('mb-ens').checked = !!en; ['x', 'y', 'z'].forEach((a, k) => { $('mb-ens-' + a).value = (en || [0, 1.4, 1.3])[k]; });
  $('mb-tourner').checked = !!j.tourner; $('mb-surleau').checked = !!j.surleau; $('mb-traversable').checked = !!j.traversable; $('mb-aligner').checked = !!j.aligner; $('mb-relier').checked = !!j.relier; $('mb-batiment').checked = !!j.batiment; $('mb-varier').value = j.varier || 0; $('mb-souple').value = j.souple ?? '';
  $('mb-ou').innerHTML = DEC() ? (l.cartes.length ? 'Posé ' + l.poses + ' fois dans ' + l.cartes.length + ' carte(s) : ' + l.cartes.slice(0, 8).map(esc).join(', ') + (l.cartes.length > 8 ? '…' : '') : 'Posé dans aucune carte (l\'atelier → Cartes le propose dans la liste des décors).') :
    (l.objets.length ? l.objets.length + ' objet(s) dans le jeu' : 'Pas d\'objet : seulement un décor des intérieurs') +
    (l.cartes.length ? ' · posé dans ' + l.cartes.length + ' carte(s) : ' + l.cartes.slice(0, 6).map(esc).join(', ') + (l.cartes.length > 6 ? '…' : '') : '') +
    (j.references.length ? ' · donné par : ' + j.references.map(esc).join(', ') : '');
  $('mb-remettre').disabled = l.etat !== 'change';
  mbObjets(); mbVarListe(); mbTout(); mbEtat();
}

// ---------------------------------------------------------------- les variantes (chacune son modèle et ses textures)
function mbVarGarder() { const k = mbEdite(); MB.modeles[k] = Object.assign({}, MB.modeles[k], {formes: MB.formes, glb: MB.glb || ''}); }
async function mbVarAller(id, sansGarder) {
  if (!sansGarder) mbVarGarder();
  MB.var = id; if (!DEC()) MB.style = id || 'standard';
  const m = MB.modeles[mbEdite()];
  MB.formes = m.formes; MB.sel = -1; MB.hist = []; MB.futur = [];
  await mbGlbPrendre(m.glb || ''); mbVarListe(); mbTout();
}
function mbVarListe() {
  const opts = DEC() ? [['', 'Modèle de base'], ...MB.varOrdre.map(v => [v, 'Variante « ' + v + ' »']), ['+', '＋ Nouvelle variante…']]
    : MB.STYLES.map(s => [s === 'standard' ? '' : s, s === 'standard' ? 'standard (modèle de base)' : s + (MB.modeles[s] ? ' (son propre modèle)' : ' (modèle de base teinté)')]);
  $('mb-var').innerHTML = opts.map(([v, t]) => `<option value="${esc(v)}"${v === MB.var ? ' selected' : ''}>${esc(t)}</option>`).join('');
  const propre = !!mbEdite();
  $('mb-var-creer').classList.toggle('cache', DEC() || !MB.var || propre);
  $('mb-var-suppr').classList.toggle('cache', !propre);
  $('mb-blender-tous').classList.toggle('cache', !MB.varOrdre.length);
  $('mb-var-suppr').textContent = DEC() ? 'Supprimer cette variante' : 'Revenir au modèle de base teinté';
  $('mb-var-leg').textContent = DEC()
    ? (MB.varOrdre.length ? 'Sur la carte, chaque case prend au hasard le modèle de base ou une des ' + MB.varOrdre.length + ' variante(s). ' : 'Une variante = un autre modèle (formes ou .glb) avec ses textures ; chaque case de la carte en prend un au hasard. ') +
      (propre ? 'Tu changes la variante « ' + MB.var + ' ».' : 'Tu changes le modèle de base.')
    : !MB.var ? 'Tu changes le modèle de base (les styles sans modèle propre le reprennent, teinté).'
    : propre ? 'Le style « ' + MB.var + ' » a son propre modèle et ses propres textures : tu changes celui-là.'
    : 'Le style « ' + MB.var + ' » reprend le modèle de base, teinté : ce que tu changes ici change le modèle de base. « Lui donner son propre modèle » en fait une copie à part.';
}
async function mbVarCreer(id) {
  mbVarGarder();
  const base = MB.modeles[''];
  // la copie part de ce qu'on voit (couleurs teintées par le style), avec le même .glb tant qu'on n'en importe pas un autre
  const formes = JSON.parse(JSON.stringify(base.formes)).map(f => f.peinture ? f : Object.assign(f, {couleur: mbTeinte(f.couleur)}));
  MB.modeles[id] = {formes, glb: ''};
  if (base.glb && !formes.length) MB.modeles[id].formes = [{forme: 'boite', pos: [0, 0.25, 0], taille: [0.3, 0.25, 0.3], couleur: '#a8743e'}];
  if (!MB.varOrdre.includes(id)) MB.varOrdre.push(id);
  MB.change = true; await mbVarAller(id, true); mbEtat();
  toast(base.glb ? 'Variante créée avec les formes du modèle de base : importe son propre .glb si besoin.' : 'Variante créée : change ses formes, ses textures ou peins-la. Enregistre pour la garder.');
}
async function mbVarSupprimer() {
  const id = mbEdite(); if (!id) return;
  if (!confirm(DEC() ? 'Supprimer la variante « ' + id + ' » ?' : 'Le style « ' + id + ' » reprendra le modèle de base, teinté. Oublier son propre modèle ?')) return;
  delete MB.modeles[id]; MB.varOrdre = MB.varOrdre.filter(v => v !== id); MB.change = true;
  MB.var = DEC() ? '' : MB.var;
  const m = MB.modeles['']; MB.formes = m.formes; MB.sel = -1; MB.hist = []; MB.futur = [];
  await mbGlbPrendre(m.glb || ''); mbVarListe(); mbTout(); mbEtat();
}
function mbVariantes() {
  mbVarGarder();
  return MB.varOrdre.map(v => ({id: v, nom: MB.modeles[v].nom, formes: MB.modeles[v].formes, glb: MB.modeles[v].glb}));
}
function mbObjets() {
  $('mb-objets').innerHTML = MB.objets.map((o, i) => `<tr><td><code>${esc(o.id)}</code></td>
    <td><input type="text" data-o="${i}" data-k="nom" value="${esc(o.nom)}"></td>
    <td><input type="number" min="0" step="10" data-o="${i}" data-k="prix" value="${o.prix}" style="width:6em"></td></tr>`).join('') ||
    '<tr><td class="leg" colspan="3">Aucun objet : on ne peut pas l\'acheter. (« Nouveau meuble » en crée un.)</td></tr>';
  document.querySelectorAll('#mb-objets input').forEach(e => e.oninput = () => {
    const o = MB.objets[+e.dataset.o]; o[e.dataset.k] = e.dataset.k === 'prix' ? (+e.value || 0) : e.value; MB.change = true; mbEtat(); });
}

// ---------------------------------------------------------------- les pièces qui bougent (source/anime3d.h)
const MB_ANIMS = [['', 'ne bouge pas'], ['ouvre', 's\'ouvre (porte, couvercle : tourne quand le héros est devant)'], ['coulisse', 'coulisse (tiroir, porte coulissante)'],
  ['tourne', 'tourne sans arrêt (ailes de moulin)'], ['balance', 'se balance (enseigne, balancier)'], ['heures', 'aiguille des heures'], ['minutes', 'aiguille des minutes'],
  ['flamme', 'flamme qui vacille'], ['fumee', 'fumée (sort de cette forme)'], ['etincelles', 'étincelles (sortent de cette forme)']];
// ce que règle chaque mouvement : [champ, nom, mini, maxi, pas, valeur du jeu quand rien n'est écrit]
const MB_ANIM_CHAMPS = {ouvre: [['angle', 'Ouverture (°)', -180, 180, 1, 100], ['rayon', 'S\'ouvre à (m)', 0.5, 4, 0.1, 1.4]], coulisse: [['angle', 'Glisse de (cm)', -100, 100, 1, 20], ['rayon', 'S\'ouvre à (m)', 0.5, 4, 0.1, 1.4]],
  tourne: [['vitesse', 'Degrés par seconde', -360, 360, 5, 40]], balance: [['angle', 'Angle (°)', 0, 45, 1, 8], ['vitesse', 'Rythme', 0.1, 4, 0.1, 1]], heures: [], minutes: [],
  flamme: [['vitesse', 'Rythme', 0.1, 4, 0.1, 1]], fumee: [['vitesse', 'Rythme', 0.1, 4, 0.1, 1]], etincelles: [['vitesse', 'Rythme', 0.1, 4, 0.1, 1]]};
const MB_ANIM_AXES = [['y', 'debout (porte)'], ['x', 'couché, de gauche à droite (couvercle, abattant)'], ['z', 'couché, d\'avant en arrière (enseigne)']];
function mbAnimHtml(s) {
  const an = s.anim || '', l = MB_ANIM_CHAMPS[an] || [], tourne = ['ouvre', 'tourne', 'balance', 'heures', 'minutes'].includes(an);
  return `<div class="m3-l"><b>Mouvement</b><select id="mb-anim">${MB_ANIMS.map(([v, t]) => `<option value="${v}"${v === an ? ' selected' : ''}>${esc(t)}</option>`).join('')}</select>
      ${['ouvre', 'coulisse', 'tourne', 'balance'].includes(an) ? `<b>Axe</b><select id="mb-axe">${MB_ANIM_AXES.map(([v, t]) => `<option value="${v}"${v === (s.axe || 'y') ? ' selected' : ''}>${v} : ${esc(t)}</option>`).join('')}</select>` : ''}</div>
    ${l.length ? '<div class="m3-l">' + l.map(([k, t, a, b, pas, d]) => `<b>${esc(t)}</b><input type="number" data-an="${k}" min="${a}" max="${b}" step="${pas}" value="${s[k] ?? d}">`).join('') + '</div>' : ''}
    ${tourne ? mbChamp3('pivot', 'Charnière', s.pivot || s.pos, 0.005, DEC() ? -2.5 : -1, DEC() ? 2.5 : 1) + '<p class="leg">La charnière = le point autour duquel elle tourne. Les formes qui bougent ensemble ont la même charnière et les mêmes réglages.</p>' : ''}`;
}
function mbAnimBrancher(s, maj) {
  $('mb-anim').onchange = e => maj(() => { for (const k of ['anim', 'pivot', 'axe', 'angle', 'vitesse', 'rayon']) delete s[k]; if (e.target.value) s.anim = e.target.value; mbFiche(); });
  if ($('mb-axe')) $('mb-axe').onchange = e => maj(() => { s.axe = e.target.value; });
  $('mb-fiche').querySelectorAll('input[data-an]').forEach(i => i.onchange = () => maj(() => { const v = parseFloat(i.value); if (v) s[i.dataset.an] = v; else delete s[i.dataset.an]; }));
}
// « Voir bouger » : portes et couvercles s'ouvrent et se referment, les aiguilles tournent, les flammes vacillent
function mbAnimer(oui) {
  MB.anime = oui; $('mb-animer').textContent = oui ? '⏸ Arrêter' : '▶ Voir bouger';
  if (!oui) { ANIM_VUE = null; mbGlMaj(); return; }
  const debut = performance.now(); let avant = 0;
  const image = n => { if (!MB.anime) return;
    if ($('p-meubles').classList.contains('cache')) { mbAnimer(false); return; }
    if (n - avant > 45) { avant = n; const t = (n - debut) / 1000; ANIM_VUE = {t, ouvert: Math.max(0, Math.min(1, .5 - .9 * Math.cos(t * 1.6)))}; mbGlMaj(); ANIM_VUE = null; }
    requestAnimationFrame(image); };
  requestAnimationFrame(image);
}

// ---------------------------------------------------------------- les formes
function mbTout() { mbFormesListe(); mbFiche(); mbGlMaj(); mbEtat(); peintEtat('mb', MB.formes); }
function mbFormesListe() {
  $('mb-formes').innerHTML = MB.formes.map((s, i) => `<div class="m3-f${i === MB.sel ? ' sel' : ''}" data-i="${i}">
    <span class="pastille" style="background:${esc(s.couleur)}"></span>${i + 1}. ${esc(s.forme)}<span class="leg">${s.miroir ? ' ×2' : ''}${s.lien ? ' · ' + esc(s.lien) : ''}${s.anim ? ' · ' + (MB_ANIMS.find(a => a[0] === s.anim) || [0, s.anim])[1].split(' (')[0] : ''}${s.lum ? ' · brille' : ''}${s.texture ? ' · ' + esc(s.texture) : ''}</span></div>`).join('');
  document.querySelectorAll('#mb-formes .m3-f').forEach(e => e.onclick = () => { MB.sel = +e.dataset.i === MB.sel ? -1 : +e.dataset.i; mbFormesListe(); mbFiche(); mbGlMaj(); });
  $('mb-nb').textContent = MB.formes.length + ' formes';
}
function mbChamp3(nom, titre, v, pas, min, max) {
  return `<div class="m3-l"><b>${titre}</b>` + ['x', 'y', 'z'].map((a, k) => `<label>${a}<input type="number" step="${pas}" min="${min}" max="${max}" data-c="${nom}" data-k="${k}" value="${(v || [0, 0, 0])[k]}">` +
    `<input type="range" step="${pas}" min="${min}" max="${max}" data-c="${nom}" data-k="${k}" value="${(v || [0, 0, 0])[k]}"></label>`).join('') + '</div>';
}
function mbFiche() {
  const s = MB.formes[MB.sel], z = $('mb-fiche');
  if (!s) { z.innerHTML = '<p class="leg">Choisis une forme dans la liste (elle s\'éclaire dans l\'aperçu), ou ajoutes-en une. Le meuble regarde vers +z (vers toi dans la vue « face ») et tient dans sa case (de −0,5 à 0,5).</p>'; return; }
  const cyl = s.forme === 'cylindre' || s.forme === 'cone';
  const sph = s.forme === 'sphere';
  z.innerHTML = `<div class="m3-l"><b>Forme</b><select id="mb-forme">${MB.FORMES.map(f => `<option${f === s.forme ? ' selected' : ''}>${f}</option>`).join('')}</select>
      <b>Couleur</b><input type="color" id="mb-coul" value="${esc(s.couleur)}">
      <label><input type="checkbox" id="mb-miroir"${s.miroir ? ' checked' : ''}> miroir (x → −x)</label></div>
    ${DEC() && $('mb-relier').checked ? `<div class="m3-l"><b>Lien</b><select id="mb-lien">${[['', 'au centre (le poteau)'], ['bras', 'bras : du centre vers x = 0,5, refait vers chaque voisin'], ['coin', 'coin : le quart x > 0, z < 0, quand la haie est épaisse']].map(([v, t]) => `<option value="${v}"${(s.lien || '') === v ? ' selected' : ''}>${t}</option>`).join('')}</select></div>` : ''}
    ${mbChamp3('pos', 'Place', s.pos, 0.005, DEC() ? -2.5 : -1, DEC() ? 2.5 : 1)}${mbChamp3('taille', (s.forme === 'boite' || s.forme === 'prisme') ? 'Demi-côtés' : cyl ? 'Rayon, haut.' : 'Rayons', s.taille, 0.005, 0.001, DEC() ? 2.5 : 1.5)}${mbChamp3('rot', 'Rotation', s.rot || [0, 0, 0], 1, -180, 180)}
    <div class="m3-l"><b>Brille</b><input type="range" id="mb-lum" min="0" max="1" step="0.05" value="${s.lum || 0}"><span class="leg">${s.lum ? Math.round(s.lum * 100) + ' %' : 'non'} (lampes, feu, verre)</span></div>
    ${texChamp(s, 'mb', () => mbFiche())}
    ${mbAnimHtml(s)}
    ${cyl ? `<div class="m3-l"><b>Rayon du bas</b><input type="number" id="mb-bas" min="0" max="2" step="0.05" value="${s.bas ?? 1}">
      <b>du haut</b><input type="number" id="mb-haut" min="0" max="2" step="0.05" value="${s.haut ?? (s.forme === 'cone' ? 0 : 1)}">
      <b>Côtés</b><input type="number" id="mb-seg" min="3" max="32" step="1" value="${s.seg || 8}"></div>` : ''}
    ${sph ? `<div class="m3-l"><b>Côtés</b><input type="number" id="mb-seg" min="3" max="32" step="1" value="${s.seg || 8}">
      <b>Étages</b><input type="number" id="mb-lat" min="2" max="16" step="1" value="${s.lat || 5}"><span class="leg">(plus = plus rond, plus de triangles)</span></div>` : ''}`;
  const maj = f => { mbMemo(); f(); mbFormesListe(); mbGlMaj(); };
  texBrancher(s, 'mb', maj, () => mbFiche());
  mbAnimBrancher(s, maj);
  $('mb-forme').onchange = e => maj(() => { s.forme = e.target.value; delete s.bas; delete s.haut; delete s.seg; delete s.lat; mbFiche(); });
  $('mb-coul').oninput = e => { if (!$('mb-coul')._m) { mbMemo(); $('mb-coul')._m = 1; } s.couleur = e.target.value; mbFormesListe(); mbGlMaj(); };
  $('mb-coul').onchange = () => { $('mb-coul')._m = 0; };
  $('mb-miroir').onchange = e => maj(() => { if (e.target.checked) s.miroir = true; else delete s.miroir; });
  if ($('mb-lien')) $('mb-lien').onchange = e => maj(() => { if (e.target.value) s.lien = e.target.value; else delete s.lien; });
  $('mb-lum').onchange = e => maj(() => { const v = +e.target.value; if (v) s.lum = v; else delete s.lum; mbFiche(); });
  for (const k of ['bas', 'haut', 'seg', 'lat']) if ($('mb-' + k)) $('mb-' + k).onchange = e => maj(() => { s[k] = +e.target.value; });
  z.querySelectorAll('input[data-c]').forEach(inp => {
    inp.onpointerdown = inp.onfocus = () => { inp._m = 0; };
    inp.oninput = () => {
      if (!inp._m) { mbMemo(); inp._m = 1; }
      const c = inp.dataset.c, k = +inp.dataset.k, v = parseFloat(inp.value); if (isNaN(v)) return;
      if (!s[c]) s[c] = c === 'pivot' ? s.pos.slice() : [0, 0, 0]; s[c][k] = v;
      z.querySelectorAll(`input[data-c="${c}"][data-k="${k}"]`).forEach(o => { if (o !== inp) o.value = v; });
      mbGlMaj();
    };
  });
}

// ---------------------------------------------------------------- le modèle .glb importé (Blender)
// Envoyé dans decors3d/<nom>.glb ou meubles3d/<sorte>.glb (« envoyer » du Contenu), puis noté dans « glb » à l'enregistrement.
const mbGlbChemin = () => (DEC() ? 'decors3d/' : 'meubles3d/') + MB.fiche.sorte.replace('@', '-') + (mbEdite() ? '-' + mbEdite() : '') + '.glb';
async function mbGlbPrendre(chemin) {
  MB.glb = chemin; MB.glbT = null;
  if (chemin) try { MB.glbT = await glbCharger(chemin); } catch (e) { toast(chemin + ' : ' + e.message); }
  $('mb-glb').textContent = chemin ? chemin + (MB.glbT ? ' (' + MB.glbT.length + ' triangles)' : ' (illisible)') : 'aucun';
  $('mb-glb-enlever').disabled = !chemin;
}
async function mbGlbImporter(f) {
  if (f.size > 8 << 20) throw new Error('Fichier trop gros (8 Mo au plus) : simplifie le modèle dans Blender (Décimer).');
  const buf = await f.arrayBuffer(), chemin = mbGlbChemin();
  const T = glbTriangles(buf, chemin + '@' + Date.now());           // lisible ? (lève une erreur claire sinon ; nouvelle clé : images neuves)
  if (T.length > 20000) throw new Error(T.length + ' triangles : c\'est trop pour la Switch (20 000 au plus, 2 000 conseillés pour un décor répété).');
  await api('envoyer?chemin=' + encodeURIComponent(chemin), buf, true);
  GLB3D[chemin] = Promise.resolve(T); await mbGlbPrendre(chemin); MB.change = true;
  if (MB.formes.length && confirm('Enlever les ' + MB.formes.length + ' forme(s) de la liste ?\n(Oui si ce .glb vient de « Télécharger pour Blender » : il les contient déjà, sinon elles seraient en double.)')) {
    mbMemo(); MB.formes = []; MB.sel = -1; mbTout(); }
  mbEtat(); mbGlMaj();
  let b = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9]; for (const t of T) for (const p of t.slice(0, 3)) for (let k = 0; k < 3; k++) { b[k] = Math.min(b[k], p[k]); b[k + 3] = Math.max(b[k + 3], p[k]); }
  toast('Importé : ' + T.length + ' triangles, ' + (b[3] - b[0]).toFixed(2) + ' × ' + (b[4] - b[1]).toFixed(2) + ' × ' + (b[5] - b[2]).toFixed(2) + ' m. Enregistre pour l\'utiliser dans le jeu.');
}

// ---------------------------------------------------------------- télécharger pour Blender (formes3d.js : glbExporter)
const mbFichier = k => (DEC() ? 'decor-' : 'meuble-') + MB.fiche.sorte.replace('@', '-') + (k ? '-' + k : '') + '.glb';
// le modèle qu'on voit (la variante ou le style choisi, teinté comme l'aperçu)
async function mbBlender() {
  const vue = MB.formes.filter(f => !animSouffle(f)).map(f => Object.assign({}, f, f.peinture ? {couleur: mbTeinte('#ffffff'), teinte: true} : {couleur: mbTeinte(f.couleur)}));
  toast(await glbTelecharger(mbFichier(MB.var || (MB.style !== 'standard' ? MB.style : '')), glbParties(vue, MB.glbT)));
}
// le modèle de base et chacune de ses variantes, un fichier chacun
async function mbBlenderTous() {
  mbVarGarder();
  const ids = ['', ...MB.varOrdre]; let dit = '';
  for (const k of ids) {
    const m = MB.modeles[k]; let T = null;
    if (m.glb) try { T = await glbCharger(m.glb); } catch (e) { toast(m.glb + ' : ' + e.message); }
    dit = await glbTelecharger(mbFichier(k), glbParties((m.formes || []).filter(f => !animSouffle(f)), T));
    await new Promise(r => setTimeout(r, 400));          // le navigateur prend les téléchargements un par un
  }
  toast(ids.length + ' fichier(s) téléchargé(s)' + (dit.includes('sans ces textures') ? ' (des textures manquaient)' : '') + '.');
}

// ---------------------------------------------------------------- les boutons
function mbBoutons() {
  $('mb-chercher').oninput = e => { MB.filtre = e.target.value; meublesListe(); };
  $('mb-liste').onchange = e => meubleOuvrir(e.target.value).catch(x => toast(x.message));
  $('mb-var').onchange = e => {
    const v = e.target.value;
    if (v !== '+') { mbVarAller(v).catch(x => toast(x.message)); return; }
    const n = (prompt('Nom de la nouvelle variante (lettres sans accent, chiffres, tirets : « mousse », « 2 »…) :') || '').trim().toLowerCase();
    if (!/^[a-z0-9][a-z0-9-]{0,15}$/.test(n) || MB.modeles[n]) { if (n) toast(MB.modeles[n] ? 'Elle existe déjà.' : 'Nom invalide.'); mbVarListe(); return; }
    mbVarCreer(n).catch(x => toast(x.message)); };
  $('mb-var-creer').onclick = () => { if (MB.var && !mbEdite()) mbVarCreer(MB.var).catch(x => toast(x.message)); };
  $('mb-var-suppr').onclick = () => mbVarSupprimer().catch(x => toast(x.message));
  $('mb-nom').oninput = () => { MB.change = true; mbEtat(); };
  $('mb-vendu').onchange = () => { MB.change = true; mbEtat(); };
  $('mb-petit').onchange = $('mb-dessus-h').oninput = $('mb-dessus-n').oninput = () => { MB.change = true; mbEtat(); };
  $('mb-tourner').onchange = $('mb-surleau').onchange = $('mb-traversable').onchange = $('mb-aligner').onchange = $('mb-batiment').onchange = $('mb-varier').oninput = $('mb-souple').oninput = () => { MB.change = true; mbEtat(); };
  $('mb-ens-x').oninput = $('mb-ens-y').oninput = $('mb-ens-z').oninput = $('mb-ens').onchange = () => { MB.change = true; mbEtat(); };
  $('mb-animer').onclick = () => mbAnimer(!MB.anime);
  $('mb-relier').onchange = () => { MB.change = true; mbEtat(); mbFiche(); mbGlMaj(); };
  $('mb-ajouter').onclick = () => { mbMemo(); MB.formes.push({forme: 'boite', pos: [0, 0.3, 0], taille: [0.1, 0.1, 0.1], couleur: '#a8743e'}); MB.sel = MB.formes.length - 1; mbTout(); };
  $('mb-dupliquer').onclick = () => { if (MB.sel < 0) return; mbMemo(); const c = JSON.parse(JSON.stringify(MB.formes[MB.sel])); c.pos[0] += 0.05; MB.formes.splice(MB.sel + 1, 0, c); MB.sel++; mbTout(); };
  $('mb-enlever').onclick = () => { if (MB.sel < 0 || MB.formes.length <= (MB.glb ? 0 : 1)) return; mbMemo(); MB.formes.splice(MB.sel, 1); MB.sel = Math.min(MB.sel, MB.formes.length - 1); mbTout(); };
  $('mb-monter').onclick = () => { const i = MB.sel; if (i < 1) return; mbMemo(); [MB.formes[i - 1], MB.formes[i]] = [MB.formes[i], MB.formes[i - 1]]; MB.sel--; mbTout(); };
  $('mb-descendre').onclick = () => { const i = MB.sel; if (i < 0 || i >= MB.formes.length - 1) return; mbMemo(); [MB.formes[i + 1], MB.formes[i]] = [MB.formes[i], MB.formes[i + 1]]; MB.sel++; mbTout(); };
  $('mb-annuler').onclick = mbAnnuler; $('mb-refaire').onclick = mbRefaire;
  // peindre sur le modèle (peindre3d.js) : contenu/peintures/meuble-<sorte>.png ou decor-<nom>.png
  const mbAppliquer = f => { mbMemo(); f(MB.formes); mbTout(); };
  $('mb-peindre').onclick = () => { if (!MB.fiche) return; if (!MB.formes.length) { toast('Pas de forme à peindre (le .glb importé garde sa texture).'); return; }
    peindreOuvrir({titre: MB.fiche.nom, formes: MB.formes, nom: peintNom((DEC() ? 'decor-' : 'meuble-') + MB.fiche.sorte + (mbEdite() ? '-' + mbEdite() : '')), cible: MB.cible.slice(), dist: MB.dist, appliquer: mbAppliquer}).catch(e => toast(e.message)); };
  $('mb-sanspeinture').onclick = () => { if (MB.fiche) peindreEnlever({titre: MB.fiche.nom, appliquer: mbAppliquer}); };
  $('mb-face').onclick = () => { MB.yaw = 0; MB.pitch = 0.1; mbGlDessiner(); };
  $('mb-cote').onclick = () => { MB.yaw = Math.PI / 2; MB.pitch = 0.1; mbGlDessiner(); };
  $('mb-dessus').onclick = () => { MB.yaw = 0; MB.pitch = 1.35; mbGlDessiner(); };
  $('mb-json').onclick = () => { const t = prompt('Les formes en JSON (copier, ou coller d\'autres formes) :', JSON.stringify(MB.formes));
    if (t && t !== JSON.stringify(MB.formes)) { try { const m = JSON.parse(t); if (!Array.isArray(m) || (!m.length && !MB.glb)) throw 0; mbMemo(); MB.formes = m; MB.sel = -1; mbTout(); } catch (e) { toast('JSON mal écrit.'); } } };
  $('mb-enregistrer').onclick = () => agir($('mb-enregistrer'), async () => {
    const variantes = mbVariantes(), base = MB.modeles[''];
    const r = DEC() ? await api('decor_ecrire', {nom: MB.fiche.sorte, version: MB.version, titre: $('mb-nom').value, formes: base.formes, glb: base.glb, variantes,
                                                 enseigne: $('mb-ens').checked ? ['x', 'y', 'z'].map(a => +$('mb-ens-' + a).value || 0) : null, tourner: $('mb-tourner').checked, surleau: $('mb-surleau').checked, traversable: $('mb-traversable').checked, aligner: $('mb-aligner').checked, relier: $('mb-relier').checked, batiment: $('mb-batiment').checked, varier: +$('mb-varier').value || 0, souple: $('mb-souple').value})
      : await api('meuble_ecrire', {sorte: MB.fiche.sorte, version: MB.version, nom: $('mb-nom').value, formes: base.formes, glb: base.glb, variantes, objets: MB.objets,
                                    vendu: MB.objets.length ? $('mb-vendu').checked : undefined, petit: $('mb-petit').checked,
                                    dessus: +$('mb-dessus-n').value > 0 ? Object.assign({}, MB.fiche.dessus || {centre: [0, 0], place: [0.3, 0.2]},
                                                                                       {haut: +$('mb-dessus-h').value || 0, places: +$('mb-dessus-n').value}) : null});
    MB.version = r.version; MB.change = false; toast('Enregistré. Les consoles le prendront au prochain lancement.');
    const v = MB.var; await meublesCharger(MB.fiche.sorte); if (v) await mbVarAller(v);
  });
  $('mb-remettre').onclick = () => { if (!confirm('Remettre les formes de ' + MB.fiche.nom + ' comme dans la Release ?')) return;
    agir($('mb-remettre'), async () => { await api(DEC() ? 'decor_remettre' : 'meuble_remettre', DEC() ? {nom: MB.fiche.sorte} : {sorte: MB.fiche.sorte}); MB.change = false; await meublesCharger(MB.fiche.sorte); toast('Remis comme dans la Release.'); }); };
  $('mb-supprimer').onclick = () => {
    const l = MB.liste.find(m => m.sorte === MB.fiche.sorte) || {objets: [], cartes: []};
    if (DEC()) {
      if (!confirm('Supprimer les formes du décor « ' + MB.fiche.nom + ' » ?\n\n' + (l.cartes.length ? 'Il est posé dans ' + l.cartes.length +
          ' carte(s) : il y reprendra son dessin d\'origine écrit dans le jeu, ou une forme de repli (rocher, touffe).\n' : '') +
          '\nOn peut le retrouver : « Remettre comme dans la Release », ou l\'historique de l\'atelier (decors3d.json).')) return;
      agir($('mb-supprimer'), async () => { await api('decor_supprimer', {nom: MB.fiche.sorte}); MB.change = false; MB.fiche = null; await meublesCharger(); toast('Décor supprimé.'); });
      return;
    }
    const msg = 'Supprimer le meuble « ' + MB.fiche.nom + ' » ?\n\n' +
      (l.objets.length ? 'Ses objets (' + l.objets.map(o => o.id).join(', ') + ') quittent le jeu et la boutique ; ceux déjà posés chez les joueurs deviennent des caisses.\n' : '') +
      (l.cartes.length ? 'Il est posé comme décor dans ' + l.cartes.length + ' carte(s) : il y gardera son ancien dessin (ou une caisse).\n' : '') +
      (MB.fiche.references.length ? 'Attention : ' + MB.fiche.references.join(', ') + ' parle(nt) encore de ses objets.\n' : '') +
      '\nOn peut le retrouver : Contenu → objets.json / meubles3d.json, ou l\'historique de l\'atelier.';
    if (!confirm(msg)) return;
    agir($('mb-supprimer'), async () => { await api('meuble_supprimer', {sorte: MB.fiche.sorte}); MB.change = false; MB.fiche = null; await meublesCharger(); toast('Meuble supprimé.'); });
  };
  $('mb-creer').onclick = () => agir($('mb-creer'), async () => {
    if (MB.change && !confirm('Les changements de ' + MB.fiche.nom + ' ne sont pas enregistrés. Les oublier ?')) return;
    const r = DEC() ? await api('decor_nouveau', {nom: $('mb-n-id').value, titre: $('mb-n-nom').value, depuis: $('mb-depuis').value})
      : await api('meuble_nouveau', {sorte: $('mb-n-id').value, nom: $('mb-n-nom').value, prix: +$('mb-n-prix').value || 500,
                                     depuis: $('mb-depuis').value, vendu: $('mb-n-vendu').checked});
    $('mb-n-id').value = $('mb-n-nom').value = ''; MB.change = false; await meublesCharger(r.sorte || r.nom);
    toast(DEC() ? 'Décor créé : à poser dans une carte avec l\'atelier (Cartes → Décor).' : 'Meuble créé : on peut maintenant changer ses formes.');
  });
  $('mb-blender').onclick = () => { if (MB.fiche) agir($('mb-blender'), mbBlender); };
  $('mb-blender-tous').onclick = () => { if (MB.fiche) agir($('mb-blender-tous'), mbBlenderTous); };
  $('mb-glb-importer').onclick = () => $('mb-glb-fichier').click();
  $('mb-glb-fichier').onchange = e => { const f = e.target.files[0]; e.target.value = ''; if (f) agir($('mb-glb-importer'), () => mbGlbImporter(f)); };
  $('mb-glb-enlever').onclick = async () => {
    if (!MB.glb) return;
    if (!MB.formes.length) { toast('Ajoute d\'abord au moins une forme : sinon il ne resterait rien.'); return; }
    await mbGlbPrendre(''); MB.change = true; mbEtat(); mbGlMaj(); toast('Le .glb n\'est plus utilisé (enregistre pour le garder ainsi).');
  };
  document.addEventListener('keydown', e => {
    if ($('p-meubles').classList.contains('cache') || /INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) return;
    if ((e.ctrlKey || e.metaKey) && e.key === 'z') { e.preventDefault(); mbAnnuler(); }
    else if ((e.ctrlKey || e.metaKey) && e.key === 'y') { e.preventDefault(); mbRefaire(); }
    else if (e.key === 'Delete') $('mb-enlever').click();
  });
  window.addEventListener('beforeunload', e => { if (MB.change) { e.preventDefault(); e.returnValue = ''; } });
  window.addEventListener('resize', () => { if (!$('p-meubles').classList.contains('cache')) mbGlDessiner(); });
}
mbBoutons();
