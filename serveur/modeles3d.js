// L'éditeur des modèles 3D (page d'admin → Modèles 3D).
// La recette d'un Animone = ses formes simples (« modele » de contenu/animones/<id>.json) ; l'aperçu les dessine ici
// en WebGL avec les mêmes calculs que tools/gen_animone3d.py (sphère, cône, cylindre, boîte, forme de révolution « tour »,
// miroir, rotations Z·Y·X). « Enregistrer » envoie la recette au NAS, qui refait le .glb ; l'image de repli 2D est
// prise dans l'aperçu.
'use strict';
const M3 = {liste: [], fiche: null, modele: [], sel: -1, hist: [], futur: [], change: false,
            yaw: 0.6, pitch: 0.25, dist: 2.6, cible: [0, 0.5, 0], gl: null, prog: null, buf: null, n: 0, filtre: '', os: false};

// (les petites maths et formesTriangles() sont dans formes3d.js, chargé avant)

// ---------------------------------------------------------------- WebGL
function glInit(canvas) {
  const gl = canvas.getContext('webgl', {preserveDrawingBuffer: true, premultipliedAlpha: false, alpha: true, antialias: true});
  if (!gl) { canvas.replaceWith(Object.assign(document.createElement('p'), {textContent: 'Ce navigateur ne sait pas faire de WebGL : pas d\'aperçu.'})); return; }
  const pr = apProgramme(gl, false);
  M3.gl = gl; M3.prog = pr; M3.buf = gl.createBuffer(); M3.sol = gl.createBuffer();
  // un petit sol en damier (repère : 1 case = 25 cm)
  const s = []; for (let i = -4; i < 4; i++) for (let j = -4; j < 4; j++) { const c = (i + j) & 1 ? [.93, .89, .82] : [.86, .81, .73], a = i * .25, b = j * .25;
    for (const [x, z] of [[a, b], [a, b + .25], [a + .25, b + .25], [a, b], [a + .25, b + .25], [a + .25, b]]) s.push(x, 0, z, 0, 1, 0, ...c); }
  gl.bindBuffer(gl.ARRAY_BUFFER, M3.sol); gl.bufferData(gl.ARRAY_BUFFER, apSol(s), gl.STATIC_DRAW); M3.nsol = s.length / 9;
  TEX3D.abonnes.push(() => glDessiner());
}
function glMaj() {
  if (!M3.gl) return;
  const T = m3Blender() ? M3.glbT : formesTriangles(M3.modele, M3.sel, M3.os), v = apSommets(T);
  M3.gl.bindBuffer(M3.gl.ARRAY_BUFFER, M3.buf); M3.gl.bufferData(M3.gl.ARRAY_BUFFER, v, M3.gl.DYNAMIC_DRAW); M3.n = T.length * 3;
  $('m3-tris').textContent = T.length + ' triangles (de près)';
  glDessiner();
}
function glDessiner(icone) {
  const gl = M3.gl; if (!gl) return;
  const cv = gl.canvas, w = cv.width, h = cv.height;
  gl.viewport(0, 0, w, h); gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
  gl.clearColor(1, 0.98, 0.94, icone ? 0 : 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  const e = icone ? 1 : (M3.fiche && M3.fiche.echelle) || 1;
  const yaw = icone ? 0.45 : M3.yaw, pitch = icone ? 0.18 : M3.pitch, dist = icone ? 2.3 : M3.dist, c = icone ? [0, 0.5, 0] : M3.cible;
  const oeil = [c[0] + Math.sin(yaw) * Math.cos(pitch) * dist, c[1] + Math.sin(pitch) * dist, c[2] + Math.cos(yaw) * Math.cos(pitch) * dist];
  const vp = mmul(perspective(0.75, w / h, 0.05, 50), regarder(oeil, c));
  if (!icone) apDessiner(gl, M3.prog, M3.sol, M3.nsol, vp);
  apDessiner(gl, M3.prog, M3.buf, M3.n, mmul(vp, ech([e, e, e])));
}
function iconePNG() {
  // l'image de repli 2D (256 x 256, fond transparent) : l'aperçu de trois quarts, sans le sol ni la forme choisie en clair
  const cv = $('m3-vue'), sw = cv.width, shh = cv.height, sel = M3.sel, os = M3.os;
  M3.sel = -1; M3.os = false; cv.width = cv.height = 256; glMaj(); glDessiner(true);
  const url = cv.toDataURL('image/png');
  M3.sel = sel; M3.os = os; cv.width = sw; cv.height = shh; glMaj();
  return url;
}

// ---------------------------------------------------------------- souris : tourner, zoomer, choisir une forme
function vueSouris(cv) {
  let bas = null;
  cv.onpointerdown = e => { bas = {x: e.clientX, y: e.clientY, yaw: M3.yaw, pitch: M3.pitch, bouge: false, pan: e.button === 2 || e.shiftKey, c: M3.cible.slice()}; cv.setPointerCapture(e.pointerId); };
  cv.onpointermove = e => { if (!bas) return; const dx = e.clientX - bas.x, dy = e.clientY - bas.y; if (Math.abs(dx) + Math.abs(dy) > 3) bas.bouge = true;
    if (bas.pan) { const k = M3.dist / 500; M3.cible = [bas.c[0] - Math.cos(M3.yaw) * dx * k, bas.c[1] + dy * k, bas.c[2] + Math.sin(M3.yaw) * dx * k]; }
    else { M3.yaw = bas.yaw - dx * 0.01; M3.pitch = Math.max(-1.4, Math.min(1.4, bas.pitch + dy * 0.01)); }
    glDessiner(); };
  cv.onpointerup = () => { bas = null; };
  cv.oncontextmenu = e => e.preventDefault();
  cv.onwheel = e => { e.preventDefault(); M3.dist = Math.max(0.5, Math.min(12, M3.dist * (e.deltaY > 0 ? 1.1 : 0.9))); glDessiner(); };
}

// ---------------------------------------------------------------- l'historique (Ctrl+Z / Ctrl+Y)
function memo() { M3.hist.push(JSON.stringify(M3.modele)); if (M3.hist.length > 200) M3.hist.shift(); M3.futur = []; M3.change = true; etatBoutons(); }
function annuler() { if (!M3.hist.length) return; M3.futur.push(JSON.stringify(M3.modele)); M3.modele = JSON.parse(M3.hist.pop()); M3.sel = Math.min(M3.sel, M3.modele.length - 1); toutRedessiner(); }
function refaire() { if (!M3.futur.length) return; M3.hist.push(JSON.stringify(M3.modele)); M3.modele = JSON.parse(M3.futur.pop()); toutRedessiner(); }
function etatBoutons() { $('m3-annuler').disabled = !M3.hist.length; $('m3-refaire').disabled = !M3.futur.length; $('m3-etat').textContent = M3.change ? 'Pas encore enregistré' : ''; }

// ---------------------------------------------------------------- la liste des Animones
async function modelesCharger() {
  if (!M3.gl) { glInit($('m3-vue')); vueSouris($('m3-vue')); }
  const d = await api('modeles', {}); M3.liste = d.animones; M3.FORMES = d.formes; M3.OS = d.os; M3.FAM = d.familles;
  modelesListe();
  if (!M3.fiche && M3.liste.length) modeleOuvrir(M3.liste[0].id);
}
function modelesListe() {
  const f = M3.filtre.toLowerCase();
  $('m3-liste').innerHTML = M3.liste.filter(a => !f || a.nom.toLowerCase().includes(f) || a.id.includes(f) || String(a.numero) === f)
    .map(a => `<option value="${esc(a.id)}"${M3.fiche && M3.fiche.id === a.id ? ' selected' : ''}>${a.numero ? '#' + a.numero + ' ' : ''}${esc(a.nom)}${a.change ? ' ✎' : ''}</option>`).join('');
}
async function modeleOuvrir(id) {
  if (M3.change && !confirm('Les changements de ' + M3.fiche.nom + ' ne sont pas enregistrés. Les oublier ?')) { modelesListe(); return; }
  const j = await api('modele', {id});
  M3.fiche = j; M3.modele = JSON.parse(JSON.stringify(j.modele || [])); M3.sel = -1; M3.hist = []; M3.futur = []; M3.change = false;
  $('m3-echelle').value = j.echelle || 1; $('m3-squelette').innerHTML = M3.FAM.map(f => `<option${f === j.squelette ? ' selected' : ''}>${f}</option>`).join('');
  $('m3-titre').textContent = (j.numero ? '#' + j.numero + ' ' : '') + j.nom + (j._change ? ' (changé sur le NAS)' : '');
  $('m3-avant').src = '/animones2d/' + encodeURIComponent(id) + '.png?' + Date.now();
  await m3GlbPrendre();
  toutRedessiner(); etatBoutons();
}

// ---------------------------------------------------------------- l'aller-retour avec Blender (gen_animone3d.py : pourBlender, depuisBlender)
// Fiche « blender » : le modèle du jeu est le .glb importé (animones3d/<id>.glb) ; l'aperçu le montre à la place des formes.
const m3Blender = () => !!(M3.fiche && M3.fiche.blender && M3.glbT);
async function m3GlbPrendre() {
  M3.glbT = null; const ch = 'animones3d/' + M3.fiche.id + '.glb';
  if (M3.fiche.blender) { delete GLB3D[ch]; try { M3.glbT = await glbCharger(ch); } catch (e) { toast(ch + ' : ' + e.message); } }
  $('m3-glb').textContent = M3.fiche.blender ? 'modèle importé de Blender' + (M3.glbT ? ' (' + M3.glbT.length + ' triangles)' : ' (illisible)') : 'les formes ci-dessous';
  $('m3-formes-retour').disabled = !M3.fiche.blender;
  $('m3-recette').classList.toggle('m3-grise', !!M3.fiche.blender);
}
async function m3BlenderTelecharger() {
  if (M3.change) throw new Error('Enregistre d\'abord : le fichier part du modèle enregistré sur le NAS.');
  const r = await fetch('/api/admin/modele_blender', {method: 'POST', body: JSON.stringify({id: M3.fiche.id})});
  if (!r.ok) { let d = {}; try { d = await r.json(); } catch (e) {} throw new Error(d.erreur || 'Erreur ' + r.status); }
  const a = document.createElement('a'); a.href = URL.createObjectURL(await r.blob()); a.download = 'animone-' + M3.fiche.id + '.glb';
  document.body.appendChild(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 60000);
  toast(a.download + ' téléchargé : dans Blender, Fichier → Importer → glTF 2.0 (squelette et 12 animations dans « Action »).');
}
async function m3BlenderImporter(f) {
  if (M3.change && !confirm('Les changements de ' + M3.fiche.nom + ' ne sont pas enregistrés : les oublier ?')) return;
  const r = await api('modele_glb?id=' + encodeURIComponent(M3.fiche.id), await f.arrayBuffer(), true);
  M3.fiche.blender = true; M3.change = false; await m3GlbPrendre(); toutRedessiner();
  await api('modele_ecrire', {id: M3.fiche.id, modele: M3.modele, echelle: M3.fiche.echelle || 1, squelette: M3.fiche.squelette, icone: iconePNG()});
  $('m3-avant').src = '/animones2d/' + encodeURIComponent(M3.fiche.id) + '.png?' + Date.now();
  const a = M3.liste.find(x => x.id === M3.fiche.id); if (a) a.change = true; modelesListe();
  toast('Importé : ' + r.triangles + ' triangles, ' + r.os.length + ' os, ' + r.animations.length + ' animation(s) à lui' +
        (r.manque.length ? '. Os absents (ces parties ne bougeront pas) : ' + r.manque.join(', ') : '') + '. Les consoles le prennent au prochain lancement.');
}
async function m3FormesReprendre() {
  if (!confirm('Oublier le modèle importé de Blender et refaire ' + M3.fiche.nom + ' avec ses formes ?')) return;
  M3.fiche.blender = false; await m3GlbPrendre(); toutRedessiner();
  const r = await api('modele_ecrire', {id: M3.fiche.id, modele: M3.modele, echelle: M3.fiche.echelle || 1, squelette: M3.fiche.squelette, formes: true, icone: iconePNG()});
  M3.change = false; etatBoutons(); $('m3-avant').src = '/animones2d/' + encodeURIComponent(M3.fiche.id) + '.png?' + Date.now();
  toast('Refait avec les formes : ' + r.triangles.join(' / ') + ' triangles.');
}

// ---------------------------------------------------------------- la liste des formes et la forme choisie
function toutRedessiner() { formesListe(); formeFiche(); glMaj(); etatBoutons(); peintEtat('m3', M3.modele); }
function formesListe() {
  $('m3-formes').innerHTML = M3.modele.map((s, i) => `<div class="m3-f${i === M3.sel ? ' sel' : ''}" data-i="${i}">
    <span class="pastille" style="background:${esc(s.couleur)}"></span>${i + 1}. ${esc(s.forme)}<span class="leg"> ${esc(s.os || '')}${s.miroir ? ' ×2' : ''}${s.detail ? ' · ' + s.detail : ''}</span></div>`).join('');
  document.querySelectorAll('.m3-f').forEach(e => e.onclick = () => { M3.sel = +e.dataset.i === M3.sel ? -1 : +e.dataset.i; formesListe(); formeFiche(); glMaj(); });
  $('m3-nb').textContent = M3.modele.length + ' formes';
}
function champ3(nom, v, pas, min, max) {
  return `<div class="m3-l"><b>${nom}</b>` + ['x', 'y', 'z'].map((a, k) => `<label>${a}<input type="number" step="${pas}" min="${min}" max="${max}" data-c="${nom}" data-k="${k}" value="${(v || [0, 0, 0])[k]}">` +
    `<input type="range" step="${pas}" min="${min}" max="${max}" data-c="${nom}" data-k="${k}" value="${(v || [0, 0, 0])[k]}"></label>`).join('') + '</div>';
}
function formeFiche() {
  const s = M3.modele[M3.sel], z = $('m3-fiche');
  if (!s) { z.innerHTML = '<p class="leg">Choisis une forme dans la liste (elle s\'éclaire dans l\'aperçu), ou ajoutes-en une.</p>'; return; }
  z.innerHTML = `<div class="m3-l"><b>Forme</b><select id="m3-forme">${M3.FORMES.map(f => `<option${f === s.forme ? ' selected' : ''}>${f}</option>`).join('')}</select>
      <b>Couleur</b><input type="color" id="m3-coul" value="${esc(s.couleur)}">
      <b>Os</b><select id="m3-os">${['', ...M3.OS].map(o => `<option value="${o}"${o === (s.os || '') ? ' selected' : ''}>${o || '(selon la place)'}</option>`).join('')}</select>
      <b>Détail</b><select id="m3-detail">${['', 'fin', 'petit'].map(o => `<option value="${o}"${o === (s.detail || '') ? ' selected' : ''}>${o || 'normal'}</option>`).join('')}</select></div>
    ${champ3('pos', s.pos, 0.005, -1.5, 1.5)}${champ3('taille', s.taille, 0.005, 0.001, 1.5)}${champ3('rot', s.rot || [0, 0, 0], 1, -180, 180)}
    <div class="m3-l"><label><input type="checkbox" id="m3-miroir"${s.miroir ? ' checked' : ''}> miroir (une copie de l'autre côté, x → −x)</label>
      <label><input type="checkbox" id="m3-lum"${s.lumineux ? ' checked' : ''}> brille dans le noir</label>
      <label><input type="checkbox" id="m3-tete"${s.tete ? ' checked' : ''}> c'est la tête</label></div>
    ${texChamp(s, 'm3', () => formeFiche())}
    ${s.forme === 'tour' ? `<div class="m3-l"><b>Profil</b> <span class="leg">les points du contour, du bas vers le haut (hauteur de −1 à 1, rayon)</span></div>
      ${(s.profil || []).map((p, i) => `<div class="m3-l"><span class="leg">${i + 1}.</span>
        <label>hauteur <input type="range" min="-1" max="1" step="0.01" data-p="${i}" data-k="0" value="${p[0]}"><input type="number" min="-1" max="1" step="0.01" data-p="${i}" data-k="0" value="${p[0]}"></label>
        <label>rayon <input type="range" min="0" max="1.5" step="0.01" data-p="${i}" data-k="1" value="${p[1]}"><input type="number" min="0" max="1.5" step="0.01" data-p="${i}" data-k="1" value="${p[1]}"></label>
        <button class="b gris petit" data-px="${i}" title="Enlever ce point"${(s.profil || []).length <= 2 ? ' disabled' : ''}>✕</button></div>`).join('')}
      <div class="m3-l"><button class="b gris petit" id="m3-profil-plus">+ Ajouter un point</button></div>` : ''}`;
  const maj = (f) => { memo(); f(); formesListe(); glMaj(); };
  texBrancher(s, 'm3', maj, () => formeFiche());
  $('m3-forme').onchange = e => maj(() => { s.forme = e.target.value; if (s.forme === 'tour' && !s.profil) s.profil = [[-1, 0], [-0.5, 0.9], [0.3, 0.8], [1, 0]]; formeFiche(); });
  $('m3-coul').oninput = e => { if (!$('m3-coul')._m) { memo(); $('m3-coul')._m = 1; } s.couleur = e.target.value; formesListe(); glMaj(); };
  $('m3-coul').onchange = () => { $('m3-coul')._m = 0; };
  $('m3-os').onchange = e => maj(() => { if (e.target.value) s.os = e.target.value; else delete s.os; });
  $('m3-detail').onchange = e => maj(() => { if (e.target.value) s.detail = e.target.value; else delete s.detail; });
  $('m3-miroir').onchange = e => maj(() => { if (e.target.checked) s.miroir = true; else delete s.miroir; });
  $('m3-lum').onchange = e => maj(() => { if (e.target.checked) s.lumineux = true; else delete s.lumineux; });
  $('m3-tete').onchange = e => maj(() => { if (e.target.checked) s.tete = true; else delete s.tete; });
  if (s.forme === 'tour') {      // le profil d'une tour : un curseur par point (plus de JSON à taper, demande de steve 2026-12-20)
    if (!s.profil) s.profil = [[-1, 0], [0, 1], [1, 0]];
    z.querySelectorAll('input[data-p]').forEach(inp => {
      inp.onpointerdown = inp.onfocus = () => { inp._m = 0; };
      inp.oninput = () => {
        const v = parseFloat(inp.value); if (isNaN(v)) return;
        if (!inp._m) { memo(); inp._m = 1; }
        const i = +inp.dataset.p, k = +inp.dataset.k; s.profil[i][k] = v;
        z.querySelectorAll(`input[data-p="${i}"][data-k="${k}"]`).forEach(x => { if (x !== inp) x.value = v; });
        glMaj();
      };
    });
    z.querySelectorAll('button[data-px]').forEach(b => { b.onclick = () => maj(() => { s.profil.splice(+b.dataset.px, 1); formeFiche(); }); });
    $('m3-profil-plus').onclick = () => maj(() => { const l = s.profil, a = l[l.length - 2] || [-1, 0], b = l[l.length - 1] || [1, 0];
      l.splice(l.length - 1, 0, [+((a[0] + b[0]) / 2).toFixed(2), +((a[1] + b[1]) / 2 || 0.5).toFixed(2)]); formeFiche(); });
  }
  z.querySelectorAll('input[data-c]').forEach(inp => {
    inp.onpointerdown = inp.onfocus = () => { inp._m = 0; };
    inp.oninput = () => {
      if (!inp._m) { memo(); inp._m = 1; }
      const c = inp.dataset.c, k = +inp.dataset.k, v = parseFloat(inp.value); if (isNaN(v)) return;
      if (!s[c]) s[c] = [0, 0, 0]; s[c][k] = v;
      z.querySelectorAll(`input[data-c="${c}"][data-k="${k}"]`).forEach(o => { if (o !== inp) o.value = v; });
      glMaj();
    };
  });
}

// ---------------------------------------------------------------- les boutons
function nouvelleForme() { return {forme: 'sphere', pos: [0, 0.5, 0.3], taille: [0.1, 0.1, 0.1], couleur: '#e8743b', os: 'corps'}; }
function m3Boutons() {
  $('m3-chercher').oninput = e => { M3.filtre = e.target.value; modelesListe(); };
  $('m3-liste').onchange = e => modeleOuvrir(e.target.value);
  $('m3-ajouter').onclick = () => { memo(); M3.modele.push(nouvelleForme()); M3.sel = M3.modele.length - 1; toutRedessiner(); };
  $('m3-dupliquer').onclick = () => { if (M3.sel < 0) return; memo(); const c = JSON.parse(JSON.stringify(M3.modele[M3.sel])); c.pos[0] += 0.05; M3.modele.splice(M3.sel + 1, 0, c); M3.sel++; toutRedessiner(); };
  $('m3-supprimer').onclick = () => { if (M3.sel < 0) return; memo(); M3.modele.splice(M3.sel, 1); M3.sel = Math.min(M3.sel, M3.modele.length - 1); toutRedessiner(); };
  $('m3-monter').onclick = () => { const i = M3.sel; if (i < 1) return; memo(); [M3.modele[i - 1], M3.modele[i]] = [M3.modele[i], M3.modele[i - 1]]; M3.sel--; toutRedessiner(); };
  $('m3-descendre').onclick = () => { const i = M3.sel; if (i < 0 || i >= M3.modele.length - 1) return; memo(); [M3.modele[i + 1], M3.modele[i]] = [M3.modele[i], M3.modele[i + 1]]; M3.sel++; toutRedessiner(); };
  $('m3-annuler').onclick = annuler; $('m3-refaire').onclick = refaire;
  // peindre sur le modèle (peindre3d.js) : l'image peinte va dans contenu/peintures/animone-<id>.png
  const m3Appliquer = f => { memo(); f(M3.modele); toutRedessiner(); };
  $('m3-peindre').onclick = () => { if (M3.fiche) peindreOuvrir({titre: M3.fiche.nom, formes: M3.modele, nom: peintNom('animone-' + M3.fiche.id), cible: [0, 0.5, 0], dist: 2.4, appliquer: m3Appliquer}).catch(e => toast(e.message)); };
  $('m3-sanspeinture').onclick = () => { if (M3.fiche) peindreEnlever({titre: M3.fiche.nom, appliquer: m3Appliquer}); };
  $('m3-osvue').onchange = e => { M3.os = e.target.checked; glMaj(); };
  $('m3-face').onclick = () => { M3.yaw = 0; M3.pitch = 0.1; glDessiner(); };
  $('m3-cote').onclick = () => { M3.yaw = Math.PI / 2; M3.pitch = 0.1; glDessiner(); };
  $('m3-dessus').onclick = () => { M3.yaw = 0; M3.pitch = 1.35; glDessiner(); };
  $('m3-echelle').onchange = () => { M3.fiche.echelle = parseFloat($('m3-echelle').value) || 1; M3.change = true; etatBoutons(); glDessiner(); };
  $('m3-squelette').onchange = () => { M3.fiche.squelette = $('m3-squelette').value; M3.change = true; etatBoutons(); };
  $('m3-json').onclick = () => { const t = prompt('La recette en JSON (copier, ou coller une autre recette) :', JSON.stringify(M3.modele));
    if (t && t !== JSON.stringify(M3.modele)) { try { const m = JSON.parse(t); if (!Array.isArray(m)) throw 0; memo(); M3.modele = m; M3.sel = -1; toutRedessiner(); } catch (e) { toast('JSON mal écrit.'); } } };
  $('m3-telecharger').onclick = () => { const f = Object.assign({}, M3.fiche, {modele: M3.modele}); delete f._change;
    const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([JSON.stringify(f, null, 1)], {type: 'application/json'})); a.download = M3.fiche.id + '.json'; a.click(); };
  // le modèle dans Blender (formes, textures et peinture dans le fichier ; une forme = un objet), sans squelette ni animations
  $('m3-blender').onclick = () => { if (M3.fiche) agir($('m3-blender'), m3BlenderTelecharger); };
  $('m3-glb-importer').onclick = () => $('m3-glb-fichier').click();
  $('m3-glb-fichier').onchange = e => { const f = e.target.files[0]; e.target.value = ''; if (f && M3.fiche) agir($('m3-glb-importer'), () => m3BlenderImporter(f)); };
  $('m3-formes-retour').onclick = () => { if (M3.fiche) agir($('m3-formes-retour'), m3FormesReprendre); };
  $('m3-enregistrer').onclick = () => agir($('m3-enregistrer'), async () => {
    const r = await api('modele_ecrire', {id: M3.fiche.id, modele: M3.modele, echelle: M3.fiche.echelle || 1, squelette: M3.fiche.squelette, icone: iconePNG()});
    M3.change = false; etatBoutons(); toast('Enregistré : ' + r.triangles.join(' / ') + ' triangles. Les consoles le prendront au prochain lancement.');
    const a = M3.liste.find(x => x.id === M3.fiche.id); if (a) { a.change = true; a.formes = M3.modele.length; } modelesListe();
    $('m3-avant').src = '/animones2d/' + encodeURIComponent(M3.fiche.id) + '.png?' + Date.now();
  });
  $('m3-remettre').onclick = () => { if (!confirm('Remettre ' + M3.fiche.nom + ' comme dans la Release (fiche, modèle 3D et image) ?')) return;
    agir($('m3-remettre'), async () => { await api('modele_remettre', {id: M3.fiche.id}); M3.change = false; const id = M3.fiche.id; M3.fiche = null; await modelesCharger(); await modeleOuvrir(id); toast('Remis comme dans la Release.'); }); };
  document.addEventListener('keydown', e => {
    if ($('p-modeles').classList.contains('cache') || /INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) return;
    if ((e.ctrlKey || e.metaKey) && e.key === 'z') { e.preventDefault(); annuler(); }
    else if ((e.ctrlKey || e.metaKey) && e.key === 'y') { e.preventDefault(); refaire(); }
    else if (e.key === 'Delete') $('m3-supprimer').click();
  });
  window.addEventListener('beforeunload', e => { if (M3.change) { e.preventDefault(); e.returnValue = ''; } });
}
m3Boutons();
