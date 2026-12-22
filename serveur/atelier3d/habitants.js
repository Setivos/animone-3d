/* habitants.js : l'onglet Habitants (demande de steve, 2026-12-14 : « modifier le visuel des PNJ comme pour le héros »).
   L'apparence d'un habitant des cartes = celle du héros (coiffure, haut, bas, chaussures, chapeau, accessoire, et leurs couleurs),
   avec les pièces de contenu/apparence3d.json (page d'admin → Modèles 3D → Personnages). Elle est écrite dans contenu/pnj3d.json :
   « habitants » : "<carte>:<id>" -> une apparence ; « noms » : "<nom>" -> pour tous les habitants de ce nom (sur toutes les cartes).
   L'apparence est le texte de lookTexte() de source/apparence.h : « cheveux:courts:6b3b1f,haut:robe:e5544b,bas:-:3d4f7a,… »
   (« - » = aucune pièce). Le jeu la lit dans pnjApparence(). L'aperçu dessine le personnage comme persoConstruire(). */
'use strict';
const HAB_PARTIES = ['peau', 'visage', 'yeux', 'nez', 'joues', 'cheveux', 'barbe', 'haut', 'bas', 'chaussures', 'chapeau', 'accessoire'];
const HAB_NOMS = {peau: 'Peau', visage: 'Visage', yeux: 'Yeux', nez: 'Nez', joues: 'Joues', cheveux: 'Coiffure', barbe: 'Barbe', haut: 'Haut', bas: 'Bas', chaussures: 'Chaussures', chapeau: 'Chapeau', accessoire: 'Accessoire'};
const HAB_AUCUN = {bas: 1, chapeau: 1, accessoire: 1, nez: 1, joues: 1, barbe: 1};

// ---------------------------------------------------------------- l'apparence : texte <-> objet {partie: {piece, coul}}
function habLire(t) {
  const l = {};
  for (const s of String(t || '').split(',')) {
    const [k, p, c] = s.split(':');
    if (k === 'taille') { const v = parseInt(p, 10); if (v) l.taille = Math.max(HAB_TAILLE_MIN, Math.min(HAB_TAILLE_MAX, v)); continue; }
    if (!HAB_PARTIES.includes(k)) continue;
    l[k] = {piece: p || '', coul: c && /^[0-9a-f]{6}$/i.test(c) ? '#' + c.toLowerCase() : ''};
  }
  return l;
}
function habTexte(l) {
  const t = HAB_PARTIES.filter(k => l[k]).map(k => k + ':' + (k === 'peau' ? '' : l[k].piece || '') + ':' + (l[k].coul ? l[k].coul.slice(1) : ''));
  if (l.taille && l.taille !== 100) t.push('taille:' + l.taille);
  return t.join(',');
}
// la taille (en %, comme lookEchelle de apparence.h) : 55 = un petit enfant, 100 = un adulte, 130 = un géant
const HAB_TAILLE_MIN = 55, HAB_TAILLE_MAX = 130;
function habTaille(l) { return l && l.taille ? l.taille : 100; }
// la ligne « Taille » d'une fiche (onglet Habitants, et « Sa tenue » de l'éditeur de cartes) ; change(v) reçoit la nouvelle taille
function habTailleChamp(l, change) {
  const t = habTaille(l), vu = el('b', {style: 'min-width:3.5em;display:inline-block'}, t + ' %');
  const nom = v => v <= 65 ? 'petit enfant' : v <= 85 ? 'enfant' : v < 95 ? 'ado' : v <= 105 ? 'adulte' : 'grand';
  vu.textContent = t + ' % (' + nom(t) + ')';
  return el('div', {class: 'f-ligne'}, el('label', {}, 'Taille'), el('div', {class: 'outils', style: 'margin:0;align-items:center'},
    el('input', {type: 'range', min: HAB_TAILLE_MIN, max: HAB_TAILLE_MAX, step: 5, value: t, style: 'width:11em',
      oninput: e => { vu.textContent = e.target.value + ' % (' + nom(+e.target.value) + ')'; }, onchange: e => change(+e.target.value)}), vu,
    el('button', {class: 'b gris petit', onclick: () => change(70)}, 'Enfant'),
    el('button', {class: 'b gris petit', onclick: () => change(100)}, 'Adulte')));
}

// ---------------------------------------------------------------- les formes en triangles (comme cSphere / cTronc / cBoite / cPrisme de rendu.h)
function habMat(pos, rot, t) {
  const d = Math.PI / 180, [ax, ay, az] = rot.map(v => v * d);
  const cx = Math.cos(ax), sx = Math.sin(ax), cy = Math.cos(ay), sy = Math.sin(ay), cz = Math.cos(az), sz = Math.sin(az);
  // R = Rz · Ry · Rx, puis l'échelle
  const R = [[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx], [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx], [-sy, cy * sx, cy * cx]];
  return p => [0, 1, 2].map(i => R[i][0] * p[0] * t[0] + R[i][1] * p[1] * t[1] + R[i][2] * p[2] * t[2] + pos[i]);
}
function habRGB(h) { const v = parseInt((h || '#888888').slice(1, 7), 16); return [(v >> 16 & 255) / 255, (v >> 8 & 255) / 255, (v & 255) / 255]; }
// les proportions du jeu (persoPose de apparence.h, PM_*) : jambes et bras plus longs, tête un peu plus petite ; zone : ce que porte la forme
function habMorpho(p, zone) {
  const [x, y, z] = p, H = .27 * 1.42 + .08;                 // la hauteur des hanches, une fois les jambes allongées
  if (zone === 'jambe') return [x, y < .05 ? y + .03 : H + (y - .32) * 1.42, z];
  if (zone === 'tete') return [x * .9, H + .42 + (y - .74) * .9, z * .9];
  if (zone === 'bras') return [x, H + .34 + (y - .66) * 1.2, z];
  return [x, H + (y - .32) * (y < .3 ? 1.3 : 1), z];
}
function habZone(f, k) {        // comme apZone / apSurBras de apparence.h
  if (f.jambe) return 'jambe';
  if (['visage', 'yeux', 'nez', 'joues', 'cheveux', 'barbe', 'chapeau'].includes(k)) return 'tete';
  const p = f.pos || [0, 0, 0];
  if (typeof f.bras === 'boolean' ? f.bras : Math.abs(p[0]) >= .19 && p[1] >= .38 && p[1] <= .62) return 'bras';
  return p[1] > .82 ? 'tete' : 'tronc';
}
// un chapeau couvre les cheveux, un haut couvre la taille du bas (comme apCouvrir / apCouvrirBas de apparence.h)
function habCouvrir(p, k, h) {
  const doux = (a, b, x) => { const t = Math.max(0, Math.min(1, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
  if (k === 'cheveux') {
    const f = doux(h - .07, h + .015, p[1]), c = [0, 1, -.025], r = [.316, .3, .308], v = p.map((x, i) => (x - c[i]) / r[i]), n = Math.hypot(...v);
    return f <= 0 || n <= 1 ? p : v.map((x, i) => c[i] + x * (1 + ((1 + (n - 1) * .04) / n - 1) * f) * r[i]);
  }
  const f = doux(h - .012, h + .022, p[1]), n = Math.hypot(p[0] / .16, p[2] / .14), q = 1 + (1 / n - 1) * f;
  return f <= 0 || n <= 1 ? p : [p[0] * q, p[1], p[2] * q];
}
function habTriangles(formes) {
  const T = [];
  for (const f of formes) {
    const col = habRGB(f.couleur), m0 = habMat(f.pos || [0, 0, 0], f.rot || [0, 0, 0], f.taille || [.1, .1, .1]), ech = f.ech || 1;
    const m = f.zone ? p => habMorpho(f.sous ? habCouvrir(m0(p), f.sous, f.couvre) : m0(p), f.zone).map(v => v * ech) : m0;
    const tri = (a, b, c) => T.push([a, b, c, col]);
    if (f.forme === 'cylindre' || f.forme === 'cone') {
      const rb = f.bas ?? 1, rt = f.haut ?? (f.forme === 'cone' ? 0 : 1), sg = Math.max(3, Math.min(32, f.seg || 8));
      for (let j = 0; j < sg; j++) {
        const a0 = 2 * Math.PI * j / sg, a1 = 2 * Math.PI * (j + 1) / sg;
        const b0 = m([Math.sin(a0) * rb, -.5, Math.cos(a0) * rb]), b1 = m([Math.sin(a1) * rb, -.5, Math.cos(a1) * rb]);
        const h0 = m([Math.sin(a0) * rt, .5, Math.cos(a0) * rt]), h1 = m([Math.sin(a1) * rt, .5, Math.cos(a1) * rt]);
        const cb = m([0, -.5, 0]), ch = m([0, .5, 0]);
        tri(b0, b1, h1); tri(b0, h1, h0); if (rb > 0) tri(cb, b1, b0); if (rt > 0) tri(ch, h0, h1);
      }
    } else if (f.forme === 'tour' && (f.profil || []).length > 1) {      // une forme tournée (cTour de contenu.h)
      const sg = f.seg || 8, pr = f.profil, pt = (j, [y, r]) => m([Math.sin(2 * Math.PI * j / sg) * r, y, Math.cos(2 * Math.PI * j / sg) * r]);
      for (let j = 0; j < sg; j++) {
        for (let n = 0; n + 1 < pr.length; n++) {
          const a = pt(j, pr[n]), a1 = pt(j + 1, pr[n]), b = pt(j, pr[n + 1]), b1 = pt(j + 1, pr[n + 1]);
          if (pr[n][1] > 0) tri(a, a1, b1); if (pr[n + 1][1] > 0) tri(a, b1, b);
        }
        const d = pr[0], h = pr[pr.length - 1];
        if (d[1] > 0) tri(m([0, d[0], 0]), pt(j + 1, d), pt(j, d)); if (h[1] > 0) tri(m([0, h[0], 0]), pt(j, h), pt(j + 1, h));
      }
    } else if (f.forme === 'boite') {
      const q = []; for (let j = 0; j < 8; j++) q.push(m([j & 1 ? 1 : -1, j & 2 ? 1 : -1, j & 4 ? 1 : -1]));
      const quad = (a, b, c, d) => { tri(q[a], q[b], q[c]); tri(q[a], q[c], q[d]); };
      quad(4, 5, 7, 6); quad(1, 0, 2, 3); quad(5, 1, 3, 7); quad(0, 4, 6, 2); quad(6, 7, 3, 2); quad(0, 1, 5, 4);
    } else if (f.forme === 'prisme') {
      const a = m([-1, -1, 1]), b = m([1, -1, 1]), h = m([0, 1, 1]), a2 = m([-1, -1, -1]), b2 = m([1, -1, -1]), h2 = m([0, 1, -1]);
      tri(a, b, h); tri(b2, a2, h2); tri(a2, a, h); tri(a2, h, h2); tri(b, b2, h2); tri(b, h2, h); tri(a, a2, b2); tri(a, b2, b);
    } else {
      const sp = (t, p) => m([Math.sin(t) * Math.sin(p), Math.cos(t), Math.sin(t) * Math.cos(p)]), L = f.lat || 8, S = f.seg || 12;
      for (let j = 0; j < L; j++) for (let i = 0; i < S; i++) {
        const t0 = Math.PI * j / L, t1 = Math.PI * (j + 1) / L, p0 = 2 * Math.PI * i / S, p1 = 2 * Math.PI * (i + 1) / S;
        const a = sp(t0, p0), b = sp(t1, p0), d = sp(t1, p1), e = sp(t0, p1);
        if (j > 0) tri(a, b, e); if (j < L - 1) tri(b, d, e);
      }
    }
  }
  return T;
}

// ---------------------------------------------------------------- l'apparence vue (comme lookPiece / lookCoul / persoConstruire de apparence.h)
// AP = le JSON de apparence3d.json ; l = {partie: {piece, coul}} (habLire). Aussi pour la vue 3D des cartes (carte3d.js).
function habPiece(AP, l, k) {
  const PIECES = AP.pieces || [], DEPART = AP.depart || {}, p = (l[k] || {}).piece || '';
  if (k === 'peau') return null;
  if (p === '-') return HAB_AUCUN[k] ? null : PIECES.find(x => x.id === DEPART[k]) || null;
  return PIECES.find(x => x.id === p && x.partie === k) || (HAB_AUCUN[k] && !DEPART[k] ? null : PIECES.find(x => x.id === DEPART[k]) || null);
}
function habCoul(AP, l, k) { return (l[k] || {}).coul || (k === 'barbe' ? habCoul(AP, l, 'cheveux') : ((AP.couleurs || {})[k] || ['#888888'])[0]); }   // (la barbe : comme lookCoul)
// le corps de base d'avant (s'il n'y a pas de pièce « corps » dans apparence3d.json) ; la tête, les yeux et les joues s'il n'y a pas de visage
const HAB_CORPS_ANCIEN = [
  {forme: 'cylindre', pos: [0, .5, 0], taille: [1, .42, 1], bas: .21, haut: .15, seg: 10, couleur: 'haut'},
  {forme: 'sphere', pos: [.22, .55, 0], taille: [.07, .14, .07], couleur: 'haut', miroir: true},
  {forme: 'sphere', pos: [.23, .41, 0], taille: [.06, .06, .06], couleur: 'peau', miroir: true},
  {forme: 'cylindre', pos: [0, .74, 0], taille: [1, .08, 1], bas: .08, haut: .08, couleur: 'peau'},
  {forme: 'cylindre', pos: [0, -.15, 0], taille: [1, .3, 1], bas: .06, haut: .06, couleur: 'peau', jambe: true}];
const HAB_VISAGE_ANCIEN = [
  {forme: 'sphere', pos: [0, .98, 0], taille: [.3, .29, .29], seg: 14, lat: 10, couleur: 'peau'},
  {forme: 'sphere', pos: [.1, .96, .265], taille: [.042, .055, .03], couleur: '#2a1d16', miroir: true},
  {forme: 'sphere', pos: [.17, .89, .24], taille: [.045, .03, .02], couleur: '#f2a0a0', miroir: true}];
function habFormes(AP, l) {
  const PIECES = AP.pieces || [], out = [];
  const teinte = (c, k) => {
    if (c && c[0] === '#') return c;
    const t = habCoul(AP, l, k);
    if (c === 'teinte') return t;
    const v = habRGB(t), hx = a => '#' + a.map(x => Math.round(Math.max(0, Math.min(1, x)) * 255).toString(16).padStart(2, '0')).join('');
    if (c === 'teinte-sombre') return hx(v.map(x => x * .68));
    if (c === 'teinte-claire') return hx(v.map(x => x + (1 - x) * .45));
    if (c === 'teinte-vive') return hx(v.map(x => Math.min(1, x * 1.3 + .025)));
    if (HAB_PARTIES.includes(c)) return habCoul(AP, l, c);
    return '#888888';
  };
  const poser = (formes, k, couvre) => {
    for (const s of formes || []) for (const m of s.miroir ? [1, -1] : [1]) {
      const g = Object.assign({}, s, {couleur: teinte(s.couleur, k), pos: (s.pos || [0, 0, 0]).slice(), rot: (s.rot || [0, 0, 0]).slice()});
      delete g.miroir;
      if (m < 0) { g.pos[0] = -g.pos[0]; g.rot[1] = -g.rot[1]; g.rot[2] = -g.rot[2]; }
      g.zone = habZone(g, k);
      if (couvre && (k === 'cheveux' || k === 'bas' && g.zone === 'tronc')) { g.sous = k; g.couvre = couvre; }
      if (s.jambe) for (const c of [1, -1]) out.push(Object.assign({}, g, {pos: [c * (g.pos[0] + .09), g.pos[1] + .32, g.pos[2]], rot: [g.rot[0], c * g.rot[1], c * g.rot[2]]}));   // (la droite : le reflet)
      else out.push(g);
    }
  };
  const corps = PIECES.find(x => x.partie === 'corps');
  poser(corps ? corps.formes : HAB_CORPS_ANCIEN, 'peau');
  if (!PIECES.some(x => x.partie === 'visage')) poser(HAB_VISAGE_ANCIEN, 'visage');
  for (const k of HAB_PARTIES.slice(1)) { const p = habPiece(AP, l, k); if (p) poser(p.formes, k, ((k === 'cheveux' ? habPiece(AP, l, 'chapeau') : k === 'bas' ? habPiece(AP, l, 'haut') : null) || {}).couvre); }
  const e = habTaille(l) / 100;            // toute la personne, depuis les pieds (m4echelle de dessinerPersoM)
  if (e !== 1) for (const g of out) g.ech = e;
  return out;
}

PAGES.habitants = async z => {
  const [ap, hb] = await Promise.all([api('atelier/lire', {chemin: 'apparence3d.json'}), api('atelier/habitants')]);
  const AP = ap.donnees || {}, PIECES = AP.pieces || [], COUL = AP.couleurs || {}, DEPART = AP.depart || {};
  const HAB = hb.habitants;
  let f = null;
  try { f = await ouvrir('pnj3d.json'); }
  catch (e) { f = OUVERTS['pnj3d.json'] = {donnees: {}, version: '', change: false}; }
  const D = () => { const d = f.donnees; d.habitants = d.habitants || {}; d.noms = d.noms || {}; return d; };
  const ch = () => changer('pnj3d.json');
  const cle = h => h.carte + ':' + h.id;
  const nbNom = n => HAB.filter(h => h.nom === n).length;
  let sel = HAB.find(h => h.carte + ':' + h.id === location.hash.split('/')[1]) || HAB[0], filtre = '', carteF = '', presse = null;
  const vue = {yaw: 0.5, pitch: 0.15, dist: 3, cible: [0, .62, 0]};

  // ---------------------------------------------------------------- l'apparence d'un habitant : la sienne, sinon celle de son nom, sinon celle de la carte
  function source(h) { const d = D(); return d.habitants[cle(h)] ? 'habitant' : d.noms[h.nom] ? 'nom' : ''; }
  function lookDe(h) {
    const d = D(), t = d.habitants[cle(h)] || d.noms[h.nom];
    if (t) return habLire(t);
    return {cheveux: {piece: '', coul: h.cheveux}, haut: {piece: '', coul: h.habit}};
  }
  const piece = (l, k) => habPiece(AP, l, k), coul = (l, k) => habCoul(AP, l, k), formesDe = l => habFormes(AP, l);

  // ---------------------------------------------------------------- l'aperçu WebGL
  const cv = el('canvas', {style: 'width:100%;height:440px;display:block;border-radius:.6em;background:#fffaf0;touch-action:none;cursor:grab'});
  const gl = cv.getContext('webgl', {antialias: true, preserveDrawingBuffer: true});
  let G = null;
  if (gl) {
    const vs = 'attribute vec3 p; attribute vec3 n; attribute vec3 c; uniform mat4 mvp; varying vec3 vc;' +
      'void main(){ vec3 l = normalize(vec3(0.4, 0.8, 0.6)); float d = abs(dot(normalize(n), l)); vc = c * (0.5 + 0.55 * d); gl_Position = mvp * vec4(p, 1.0); }';
    const fs = 'precision mediump float; varying vec3 vc; void main(){ gl_FragColor = vec4(min(vc, 1.0), 1.0); }';
    const sh = (t, s) => { const o = gl.createShader(t); gl.shaderSource(o, s); gl.compileShader(o); return o; };
    const pr = gl.createProgram(); gl.attachShader(pr, sh(gl.VERTEX_SHADER, vs)); gl.attachShader(pr, sh(gl.FRAGMENT_SHADER, fs)); gl.linkProgram(pr);
    G = {pr, buf: gl.createBuffer(), sol: gl.createBuffer(), n: 0, nsol: 0};
    const s = [];
    for (let i = -4; i < 4; i++) for (let j = -4; j < 4; j++) {
      const c = (i + j) & 1 ? [.55, .78, .4] : [.5, .72, .36], a = i * .25, b = j * .25;
      for (const [x, zz] of [[a, b], [a, b + .25], [a + .25, b + .25], [a, b], [a + .25, b + .25], [a + .25, b]]) s.push(x, 0, zz, 0, 1, 0, ...c);
    }
    gl.bindBuffer(gl.ARRAY_BUFFER, G.sol); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(s), gl.STATIC_DRAW); G.nsol = s.length / 9;
  }
  function apercuMaj() {
    if (!G || !sel) return;
    const T = habTriangles(formesDe(lookDe(sel))), v = new Float32Array(T.length * 27); let k = 0;
    for (const [a, b, c, col] of T) {
      const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], w = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
      const n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]];
      for (const p of [a, b, c]) { v.set(p, k); v.set(n, k + 3); v.set(col, k + 6); k += 9; }
    }
    gl.bindBuffer(gl.ARRAY_BUFFER, G.buf); gl.bufferData(gl.ARRAY_BUFFER, v, gl.DYNAMIC_DRAW); G.n = T.length * 3;
    apercuDessiner();
  }
  function apercuDessiner() {
    if (!G) return;
    cv.width = cv.clientWidth || 400; cv.height = cv.clientHeight || 440;
    gl.viewport(0, 0, cv.width, cv.height); gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
    gl.clearColor(1, .98, .94, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    const c = vue.cible, o = [c[0] + Math.sin(vue.yaw) * Math.cos(vue.pitch) * vue.dist, c[1] + Math.sin(vue.pitch) * vue.dist, c[2] + Math.cos(vue.yaw) * Math.cos(vue.pitch) * vue.dist];
    // la caméra : regarder(o -> c) puis la perspective (matrices par colonnes)
    let zz = [o[0] - c[0], o[1] - c[1], o[2] - c[2]]; const lz = Math.hypot(...zz); zz = zz.map(x => x / lz);
    let xx = [zz[2], 0, -zz[0]]; const lx = Math.hypot(...xx) || 1; xx = xx.map(x => x / lx);
    const yy = [zz[1] * xx[2] - zz[2] * xx[1], zz[2] * xx[0] - zz[0] * xx[2], zz[0] * xx[1] - zz[1] * xx[0]];
    const V = [xx[0], yy[0], zz[0], 0, xx[1], yy[1], zz[1], 0, xx[2], yy[2], zz[2], 0,
      -(xx[0] * o[0] + xx[1] * o[1] + xx[2] * o[2]), -(yy[0] * o[0] + yy[1] * o[1] + yy[2] * o[2]), -(zz[0] * o[0] + zz[1] * o[1] + zz[2] * o[2]), 1];
    const t = 1 / Math.tan(.75 / 2), asp = cv.width / cv.height, n = .05, l = 50;
    const P = [t / asp, 0, 0, 0, 0, t, 0, 0, 0, 0, (l + n) / (n - l), -1, 0, 0, 2 * l * n / (n - l), 0];
    const M = new Array(16).fill(0);
    for (let col = 0; col < 4; col++) for (let r = 0; r < 4; r++) { let s = 0; for (let k = 0; k < 4; k++) s += P[k * 4 + r] * V[col * 4 + k]; M[col * 4 + r] = s; }
    gl.useProgram(G.pr); gl.uniformMatrix4fv(gl.getUniformLocation(G.pr, 'mvp'), false, M);
    const lier = b => { gl.bindBuffer(gl.ARRAY_BUFFER, b);
      for (const [nom, off] of [['p', 0], ['n', 12], ['c', 24]]) { const a = gl.getAttribLocation(G.pr, nom); gl.enableVertexAttribArray(a); gl.vertexAttribPointer(a, 3, gl.FLOAT, false, 36, off); } };
    lier(G.sol); gl.drawArrays(gl.TRIANGLES, 0, G.nsol); lier(G.buf); gl.drawArrays(gl.TRIANGLES, 0, G.n);
  }
  cv.onpointerdown = e => { presse = {x: e.clientX, y: e.clientY, yaw: vue.yaw, pitch: vue.pitch}; cv.setPointerCapture(e.pointerId); };
  cv.onpointermove = e => { if (!presse) return; vue.yaw = presse.yaw - (e.clientX - presse.x) * .01; vue.pitch = Math.max(-1.2, Math.min(1.3, presse.pitch + (e.clientY - presse.y) * .01)); apercuDessiner(); };
  cv.onpointerup = () => { presse = null; };
  cv.onwheel = e => { e.preventDefault(); vue.dist = Math.max(1, Math.min(8, vue.dist * (e.deltaY > 0 ? 1.1 : .9))); apercuDessiner(); };

  // ---------------------------------------------------------------- la liste des habitants
  const zl = el('div', {class: 'liste'}), zf = el('div');
  const selCarte = el('select', {onchange: e => { carteF = e.target.value; dessinerListe(); }}, el('option', {value: ''}, 'Toutes les cartes'),
    ...[...new Map(HAB.map(h => [h.carte, h.carteNom])).entries()].map(([id, nom]) => el('option', {value: id}, nom)));
  function dessinerListe() {
    zl.innerHTML = '';
    for (const h of HAB) {
      if (carteF && h.carte !== carteF) continue;
      if (filtre && !(h.nom + ' ' + h.carteNom + ' ' + h.role).toLowerCase().includes(filtre)) continue;
      const s = source(h), l = lookDe(h);
      zl.append(el('div', {class: 'el' + (h === sel ? ' sel' : ''), onclick: () => { sel = h; location.hash = 'habitants/' + cle(h); dessinerListe(); dessinerFiche(); apercuMaj(); }},
        el('span', {class: 'pastille', style: 'background:' + coul(l, 'haut')}), (h.dresseur ? '⚔ ' : '') + h.nom,
        el('span', {class: 'leg'}, h.carteNom + (s === 'habitant' ? ' ✎' : s === 'nom' ? ' ★' : ''))));
    }
  }

  // ---------------------------------------------------------------- la fiche : une pièce et une couleur par partie
  function ecrire(l, ou) {            // ou : 'habitant' ou 'nom'
    const d = D(), t = habTexte(l);
    if (ou === 'nom') { d.noms[sel.nom] = t; delete d.habitants[cle(sel)]; } else d.habitants[cle(sel)] = t;
    ch(); dessinerListe(); dessinerFiche(); apercuMaj();
  }
  // changer une partie : on part de ce qu'on voit (pièces et couleurs comprises), pour que tout soit écrit
  function complet(l) {
    const r = {};
    for (const k of HAB_PARTIES) { const p = k === 'peau' ? null : piece(l, k); r[k] = {piece: k === 'peau' ? '' : p ? p.id : '-', coul: coul(l, k)}; }
    if (l.taille) r.taille = l.taille;
    return r;
  }
  function changerPartie(k, quoi, v) {
    const l = complet(lookDe(sel)); if (k === 'taille') l.taille = v; else l[k][quoi] = v;
    ecrire(l, source(sel) || 'habitant');
  }
  function auHasard() {
    const l = {};
    for (const k of HAB_PARTIES) {
      const c = COUL[k] || ['#888888'], ps = PIECES.filter(p => p.partie === k && !p.verrou);
      let p = k === 'peau' ? '' : ps.length ? ps[Math.floor(Math.random() * ps.length)].id : '-';
      if (HAB_AUCUN[k] && Math.random() < (k === 'bas' ? .15 : .55)) p = '-';
      l[k] = {piece: p, coul: k === 'barbe' ? '' : c[Math.floor(Math.random() * c.length)]};      // (la barbe : la couleur des cheveux)
    }
    const t0 = lookDe(sel).taille; if (t0) l.taille = t0;      // le hasard garde la taille
    ecrire(l, source(sel) || 'habitant');
  }
  let pressePapier = '';
  function dessinerFiche() {
    zf.innerHTML = ''; if (!sel) return;
    const d = D(), s = source(sel), l = lookDe(sel), n = nbNom(sel.nom);
    const partie = k => {
      const p = k === 'peau' ? null : piece(l, k), c = coul(l, k);
      const choix = k === 'peau' ? null : el('select', {onchange: e => changerPartie(k, 'piece', e.target.value)},
        HAB_AUCUN[k] ? el('option', {value: '-', selected: !p}, '(aucun)') : null,
        ...PIECES.filter(x => x.partie === k).map(x => el('option', {value: x.id, selected: p && p.id === x.id}, x.nom + (x.verrou ? ' 🔒' : ''))));
      const pal = el('span', {style: 'display:inline-flex;gap:3px;flex-wrap:wrap;align-items:center'},
        ...(COUL[k] || []).map(x => el('span', {class: 'pastille', title: x, style: 'cursor:pointer;width:1.3em;height:1.3em;background:' + x + (x === c ? ';outline:2px solid #2b2236;outline-offset:1px' : ''),
          onclick: () => changerPartie(k, 'coul', x)})),
        el('input', {type: 'color', value: c, title: 'Une autre couleur', style: 'width:2.2em;height:1.6em;padding:0;border:none;background:none', onchange: e => changerPartie(k, 'coul', e.target.value)}));
      return el('div', {class: 'f-ligne'}, el('label', {}, HAB_NOMS[k]), el('div', {class: 'outils', style: 'margin:0'}, choix, pal));
    };
    const radio = (v, t, dis) => el('label', {style: 'margin-right:1em' + (dis ? ';opacity:.5' : '')}, el('input', {type: 'radio', name: 'hab-ou', checked: s === v || (!s && v === 'habitant'), disabled: dis,
      onchange: () => { if (v === 'nom') { d.noms[sel.nom] = habTexte(complet(l)); delete d.habitants[cle(sel)]; } else { d.habitants[cle(sel)] = habTexte(complet(l)); }
        ch(); dessinerListe(); dessinerFiche(); }}), ' ', t);
    zf.append(el('div', {class: 'carte'},
      el('h2', {}, (sel.dresseur ? '⚔ Dresseur · ' : '') + sel.nom),
      el('div', {class: 'aide'}, sel.carteNom + ' (' + sel.carte + ', habitant n° ' + sel.id + ')' + (sel.role ? ' · rôle « ' + sel.role + ' »' : '') + (sel.texte ? ' · « ' + sel.texte.slice(0, 80) + ' »' : '')),
      el('div', {style: 'margin:.4em 0'}, s === 'habitant' ? 'Apparence choisie ici, pour cet habitant.' : s === 'nom' ? 'Apparence de tous les « ' + sel.nom + ' » (' + n + ' sur les cartes).' :
        'Apparence de départ : les pièces du héros de départ, avec les couleurs de la carte. Changez une pièce ou une couleur pour lui en donner une.'),
      el('div', {class: 'outils'}, 'Changer l\'apparence de :', radio('habitant', 'cet habitant seulement'), radio('nom', 'tous les « ' + sel.nom + ' » (' + n + ')', false)),
      (AP.modeles || []).length ? el('div', {class: 'f-ligne'}, el('label', {}, 'Modèle tout prêt'), el('div', {class: 'outils', style: 'margin:0'},
        ...AP.modeles.map(m => el('button', {class: 'b gris petit', title: 'Lui donner toute cette apparence (chaque pièce se change ensuite)', onclick: () => {
          const r = habLire(m.look); if (l.taille) r.taille = l.taille; ecrire(r, source(sel) || 'habitant'); }}, m.nom)))) : null,
      ...HAB_PARTIES.map(partie),
      habTailleChamp(l, v => changerPartie('taille', '', v)),
      el('div', {class: 'outils'},
        el('button', {class: 'b gris petit', onclick: auHasard}, '🎲 Au hasard'),
        el('button', {class: 'b gris petit', onclick: () => { pressePapier = habTexte(complet(l)); dire('Apparence copiée.', true); }}, 'Copier'),
        el('button', {class: 'b gris petit', onclick: () => { if (pressePapier) ecrire(habLire(pressePapier), source(sel) || 'habitant'); }}, 'Coller'),
        el('button', {class: 'b gris petit', disabled: !s, onclick: () => {
          if (s === 'nom' && !confirm('Remettre l\'apparence de départ à tous les « ' + sel.nom + ' » ?')) return;
          delete d.habitants[cle(sel)]; if (s === 'nom') delete d.noms[sel.nom]; ch(); dessinerListe(); dessinerFiche(); apercuMaj(); }}, 'Remettre l\'apparence de départ'),
        el('button', {class: 'b gris petit', onclick: () => fenetreVersions('pnj3d.json', () => onglet('habitants'))}, 'Versions'),
        el('a', {class: 'b gris petit', href: '#cartes/' + sel.carte}, 'Voir sa carte')),
      el('p', {class: 'aide'}, 'Les pièces viennent de la page d\'admin → Modèles 3D → Personnages (les mêmes que pour le héros ; 🔒 = fermée pour le joueur, mais un habitant peut la porter). ' +
        'Enregistrer écrit pnj3d.json sur le NAS ; les consoles le prennent au prochain lancement.')));
  }

  z.append(el('h2', {class: 'titre'}, 'Habitants : leur apparence'),
    el('p', {class: 'aide'}, HAB.length + ' habitants et dresseurs sur les cartes. Choisissez-en un, puis sa coiffure, ses vêtements, ses chaussures, son chapeau, son accessoire et leurs couleurs, comme pour le héros. ✎ = apparence à lui, ★ = apparence de son nom.'),
    el('div', {style: 'display:grid;grid-template-columns:270px minmax(260px,1fr) minmax(320px,1.2fr);gap:1em;align-items:start'},
      el('div', {}, el('div', {class: 'outils', style: 'margin-top:0'}, el('input', {type: 'search', placeholder: 'Chercher un habitant…', oninput: e => { filtre = e.target.value.toLowerCase(); dessinerListe(); }})),
        el('div', {class: 'outils'}, selCarte), zl),
      el('div', {class: 'carte', style: 'padding:.5em;position:sticky;top:60px'}, cv, el('div', {class: 'aide', style: 'margin:.3em 0 0'}, 'Glisser pour tourner, molette pour s\'approcher.')),
      zf));
  if (!gl) cv.replaceWith(el('p', {class: 'aide'}, 'Ce navigateur ne sait pas faire de WebGL : pas d\'aperçu.'));
  dessinerListe(); dessinerFiche(); apercuMaj();
  const vu = zl.querySelector('.el.sel'); if (vu) zl.scrollTop = vu.offsetTop - zl.offsetTop - 80;
  const surTaille = () => { if (ongletCourant === 'habitants') apercuDessiner(); else window.removeEventListener('resize', surTaille); };
  window.addEventListener('resize', surTaille);
};
