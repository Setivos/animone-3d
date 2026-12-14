// L'éditeur des modèles 3D (page d'admin → Modèles 3D).
// La recette d'un Animone = ses formes simples (« modele » de contenu/animones/<id>.json) ; l'aperçu les dessine ici
// en WebGL avec les mêmes calculs que tools/gen_animone3d.py (sphère, cône, cylindre, boîte, forme de révolution « tour »,
// miroir, rotations Z·Y·X). « Enregistrer » envoie la recette au NAS, qui refait le .glb ; l'image de repli 2D est
// prise dans l'aperçu.
'use strict';
const M3 = {liste: [], fiche: null, modele: [], sel: -1, hist: [], futur: [], change: false,
            yaw: 0.6, pitch: 0.25, dist: 2.6, cible: [0, 0.5, 0], gl: null, prog: null, buf: null, n: 0, filtre: '', os: false};

// ---------------------------------------------------------------- petites maths (matrices 4x4 par colonnes, comme le Python)
function mmul(a, b) { const r = new Array(16).fill(0); for (let c = 0; c < 4; c++) for (let l = 0; l < 4; l++) { let s = 0; for (let k = 0; k < 4; k++) s += a[k * 4 + l] * b[c * 4 + k]; r[c * 4 + l] = s; } return r; }
function ident() { return [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1]; }
function trans(t) { const r = ident(); r[12] = t[0]; r[13] = t[1]; r[14] = t[2]; return r; }
function ech(s) { const r = ident(); r[0] = s[0]; r[5] = s[1]; r[10] = s[2]; return r; }
function rotX(a) { const c = Math.cos(a), s = Math.sin(a), r = ident(); r[5] = c; r[6] = s; r[9] = -s; r[10] = c; return r; }
function rotY(a) { const c = Math.cos(a), s = Math.sin(a), r = ident(); r[0] = c; r[2] = -s; r[8] = s; r[10] = c; return r; }
function rotZ(a) { const c = Math.cos(a), s = Math.sin(a), r = ident(); r[0] = c; r[1] = s; r[4] = -s; r[5] = c; return r; }
function pt(m, p) { const [x, y, z] = p; return [m[0]*x + m[4]*y + m[8]*z + m[12], m[1]*x + m[5]*y + m[9]*z + m[13], m[2]*x + m[6]*y + m[10]*z + m[14]]; }
function transfo(pos, rot, taille) { const d = Math.PI / 180; return mmul(trans(pos), mmul(mmul(rotZ(rot[2] * d), mmul(rotY(rot[1] * d), rotX(rot[0] * d))), ech(taille))); }
function perspective(f, asp, n, l) { const t = 1 / Math.tan(f / 2); return [t / asp,0,0,0, 0,t,0,0, 0,0,(l + n) / (n - l),-1, 0,0,2 * l * n / (n - l),0]; }
function regarder(oeil, c) {
  let z = [oeil[0] - c[0], oeil[1] - c[1], oeil[2] - c[2]]; const lz = Math.hypot(...z); z = z.map(v => v / lz);
  let x = [z[2], 0, -z[0]]; const lx = Math.hypot(...x) || 1; x = x.map(v => v / lx);
  const y = [z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]];
  return [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0,
          -(x[0]*oeil[0] + x[1]*oeil[1] + x[2]*oeil[2]), -(y[0]*oeil[0] + y[1]*oeil[1] + y[2]*oeil[2]), -(z[0]*oeil[0] + z[1]*oeil[1] + z[2]*oeil[2]), 1];
}
function hexRGB(h) { const v = parseInt((h || '#888888').slice(1, 7), 16) || 0x888888; return [(v >> 16 & 255) / 255, (v >> 8 & 255) / 255, (v & 255) / 255]; }

// ---------------------------------------------------------------- les formes en triangles (comme gen_animone3d.py, LOD 0)
function formesTriangles(modele, sel, osCouleurs) {
  const T = [];       // x y z  r g b  (par sommet), puis la normale calculée par face
  const OSC = {corps: '#c9a27a', tete: '#e8743b', bras: '#3b5fb0', jambe: '#3f9d5c', patte: '#3f9d5c', aile: '#8a5ad0', queue: '#c8553d'};
  const tri = (a, b, c, col) => T.push([a, b, c, col]);
  modele.forEach((s, i) => {
    const forme = s.forme || 'sphere', pos = s.pos || [0, 0, 0], taille = s.taille || [.1, .1, .1], rot = s.rot || [0, 0, 0];
    let col = hexRGB(osCouleurs ? OSC[s.os || 'corps'] || '#999999' : s.couleur);
    if (i === sel) col = col.map(v => Math.min(1, v * 0.55 + 0.45));
    const fin = s.detail === 'fin', petit = s.detail === 'petit';
    const lon = petit ? 6 : fin ? 18 : 12, lat = petit ? 4 : fin ? 12 : 8, seg = petit ? 6 : fin ? 15 : 10;
    for (let k = 0; k < (s.miroir ? 2 : 1); k++) {
      const p = pos.slice(), r = rot.slice();
      if (k) { p[0] = -p[0]; r[1] = -r[1]; r[2] = -r[2]; }
      const m = transfo(p, r, taille);
      if (forme === 'cone' || forme === 'cylindre') {
        const rb = s.bas ?? 1, rt = s.haut ?? (forme === 'cone' ? 0 : 1), sg = s.seg || seg;   // bas / haut / seg : les meubles 3D
        for (let j = 0; j < sg; j++) {
          const a0 = 2 * Math.PI * j / sg, a1 = 2 * Math.PI * (j + 1) / sg;
          const b0 = pt(m, [Math.sin(a0) * rb, -.5, Math.cos(a0) * rb]), b1 = pt(m, [Math.sin(a1) * rb, -.5, Math.cos(a1) * rb]);
          const h0 = pt(m, [Math.sin(a0) * rt, .5, Math.cos(a0) * rt]), h1 = pt(m, [Math.sin(a1) * rt, .5, Math.cos(a1) * rt]);
          const cb = pt(m, [0, -.5, 0]), ch = pt(m, [0, .5, 0]);
          if (rt > 0 && rb > 0) { tri(b0, b1, h1, col); tri(b0, h1, h0, col); } else if (rt > 0) tri(cb, h1, h0, col); else tri(b0, b1, ch, col);
          if (rb > 0) tri(cb, b1, b0, col);
          if (rt > 0) tri(ch, h0, h1, col);
        }
      } else if (forme === 'prisme') {         // toit, tente : arête en haut le long de z (cPrisme de rendu.h)
        const a = pt(m, [-1, -1, 1]), b = pt(m, [1, -1, 1]), h = pt(m, [0, 1, 1]), a2 = pt(m, [-1, -1, -1]), b2 = pt(m, [1, -1, -1]), h2 = pt(m, [0, 1, -1]);
        tri(a, b, h, col); tri(b2, a2, h2, col);
        tri(a2, a, h, col); tri(a2, h, h2, col); tri(b, b2, h2, col); tri(b, h2, h, col);
        tri(a, a2, b2, col); tri(a, b2, b, col);
      } else if (forme === 'boite') {
        const q = []; for (let j = 0; j < 8; j++) q.push(pt(m, [j & 1 ? 1 : -1, j & 2 ? 1 : -1, j & 4 ? 1 : -1]));
        const quad = (a, b, c, d) => { tri(q[a], q[b], q[c], col); tri(q[a], q[c], q[d], col); };
        quad(4, 5, 7, 6); quad(1, 0, 2, 3); quad(5, 1, 3, 7); quad(0, 4, 6, 2); quad(6, 7, 3, 2); quad(0, 1, 5, 4);
      } else if (forme === 'tour' && Array.isArray(s.profil) && s.profil.length > 1) {
        const L = lon + 2, pr = s.profil;
        const an = pr.map(([y, rr]) => { const a = []; for (let j = 0; j < L; j++) a.push(pt(m, [Math.sin(2 * Math.PI * j / L) * rr, y, Math.cos(2 * Math.PI * j / L) * rr])); return a; });
        for (let n = 0; n + 1 < an.length; n++) {
          const a = an[n], b = an[n + 1], ra = pr[n][1], rb = pr[n + 1][1];
          for (let j = 0; j < L; j++) { const jj = (j + 1) % L;
            if (ra > 1e-4) tri(a[j], a[jj], rb > 1e-4 ? b[jj] : b[0], col);
            if (rb > 1e-4) tri(a[j], b[jj], b[j], col); }
        }
        if (pr[0][1] > 1e-4) { const c = pt(m, [0, pr[0][0], 0]); for (let j = 0; j < L; j++) tri(c, an[0][(j + 1) % L], an[0][j], col); }
        const z = pr.length - 1;
        if (pr[z][1] > 1e-4) { const c = pt(m, [0, pr[z][0], 0]); for (let j = 0; j < L; j++) tri(c, an[z][j], an[z][(j + 1) % L], col); }
      } else {
        const sp = (t, ph) => pt(m, [Math.sin(t) * Math.sin(ph), Math.cos(t), Math.sin(t) * Math.cos(ph)]);
        const sl = s.lat || lat, so = s.seg || lon;      // seg / lat : les sphères des meubles et des décors
        for (let j = 0; j < sl; j++) for (let ii = 0; ii < so; ii++) {
          const t0 = Math.PI * j / sl, t1 = Math.PI * (j + 1) / sl, p0 = 2 * Math.PI * ii / so, p1 = 2 * Math.PI * (ii + 1) / so;
          const a = sp(t0, p0), b = sp(t1, p0), d = sp(t1, p1), e = sp(t0, p1);
          if (j > 0) tri(a, b, e, col);
          if (j < sl - 1) tri(b, d, e, col);
        }
      }
    }
  });
  return T;
}

// ---------------------------------------------------------------- WebGL
function glInit(canvas) {
  const gl = canvas.getContext('webgl', {preserveDrawingBuffer: true, premultipliedAlpha: false, alpha: true, antialias: true});
  if (!gl) { canvas.replaceWith(Object.assign(document.createElement('p'), {textContent: 'Ce navigateur ne sait pas faire de WebGL : pas d\'aperçu.'})); return; }
  const vs = 'attribute vec3 p; attribute vec3 n; attribute vec3 c; uniform mat4 mvp; varying vec3 vc;' +
             'void main(){ vec3 l = normalize(vec3(0.4, 0.8, 0.6)); float d = max(dot(normalize(n), l), 0.0);' +
             ' vc = c * (0.45 + 0.6 * d); gl_Position = mvp * vec4(p, 1.0); }';
  const fs = 'precision mediump float; varying vec3 vc; void main(){ gl_FragColor = vec4(vc, 1.0); }';
  const sh = (t, s) => { const o = gl.createShader(t); gl.shaderSource(o, s); gl.compileShader(o); return o; };
  const pr = gl.createProgram(); gl.attachShader(pr, sh(gl.VERTEX_SHADER, vs)); gl.attachShader(pr, sh(gl.FRAGMENT_SHADER, fs)); gl.linkProgram(pr);
  M3.gl = gl; M3.prog = pr; M3.buf = gl.createBuffer(); M3.sol = gl.createBuffer();
  // un petit sol en damier (repère : 1 case = 25 cm)
  const s = []; for (let i = -4; i < 4; i++) for (let j = -4; j < 4; j++) { const c = (i + j) & 1 ? [.93, .89, .82] : [.86, .81, .73], a = i * .25, b = j * .25;
    for (const [x, z] of [[a, b], [a, b + .25], [a + .25, b + .25], [a, b], [a + .25, b + .25], [a + .25, b]]) s.push(x, 0, z, 0, 1, 0, ...c); }
  gl.bindBuffer(gl.ARRAY_BUFFER, M3.sol); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(s), gl.STATIC_DRAW); M3.nsol = s.length / 9;
}
function glMaj() {
  if (!M3.gl) return;
  const T = formesTriangles(M3.modele, M3.sel, M3.os), v = new Float32Array(T.length * 27); let k = 0;
  for (const [a, b, c, col] of T) {
    const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], w = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
    const n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]];
    for (const p of [a, b, c]) { v.set(p, k); v.set(n, k + 3); v.set(col, k + 6); k += 9; }
  }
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
  gl.useProgram(M3.prog);
  const lier = (buf) => { gl.bindBuffer(gl.ARRAY_BUFFER, buf);
    for (const [nom, off] of [['p', 0], ['n', 12], ['c', 24]]) { const l = gl.getAttribLocation(M3.prog, nom); gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, 3, gl.FLOAT, false, 36, off); } };
  const mvp = gl.getUniformLocation(M3.prog, 'mvp');
  if (!icone) { gl.uniformMatrix4fv(mvp, false, vp); lier(M3.sol); gl.drawArrays(gl.TRIANGLES, 0, M3.nsol); }
  gl.uniformMatrix4fv(mvp, false, mmul(vp, ech([e, e, e]))); lier(M3.buf); gl.drawArrays(gl.TRIANGLES, 0, M3.n);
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
  toutRedessiner(); etatBoutons();
}

// ---------------------------------------------------------------- la liste des formes et la forme choisie
function toutRedessiner() { formesListe(); formeFiche(); glMaj(); etatBoutons(); }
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
    ${s.forme === 'tour' ? `<div class="m3-l"><b>Profil</b> <span class="leg">[[y de -1 à 1, rayon], …] du bas vers le haut</span><textarea id="m3-profil" rows="3">${esc(JSON.stringify(s.profil || [[-1, 0], [0, 1], [1, 0]]))}</textarea></div>` : ''}`;
  const maj = (f) => { memo(); f(); formesListe(); glMaj(); };
  $('m3-forme').onchange = e => maj(() => { s.forme = e.target.value; if (s.forme === 'tour' && !s.profil) s.profil = [[-1, 0], [-0.5, 0.9], [0.3, 0.8], [1, 0]]; formeFiche(); });
  $('m3-coul').oninput = e => { if (!$('m3-coul')._m) { memo(); $('m3-coul')._m = 1; } s.couleur = e.target.value; formesListe(); glMaj(); };
  $('m3-coul').onchange = () => { $('m3-coul')._m = 0; };
  $('m3-os').onchange = e => maj(() => { if (e.target.value) s.os = e.target.value; else delete s.os; });
  $('m3-detail').onchange = e => maj(() => { if (e.target.value) s.detail = e.target.value; else delete s.detail; });
  $('m3-miroir').onchange = e => maj(() => { if (e.target.checked) s.miroir = true; else delete s.miroir; });
  $('m3-lum').onchange = e => maj(() => { if (e.target.checked) s.lumineux = true; else delete s.lumineux; });
  $('m3-tete').onchange = e => maj(() => { if (e.target.checked) s.tete = true; else delete s.tete; });
  if ($('m3-profil')) $('m3-profil').onchange = e => { try { const p = JSON.parse(e.target.value); if (!Array.isArray(p) || p.length < 2) throw 0; maj(() => { s.profil = p; }); } catch (x) { toast('Profil mal écrit.'); } };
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
