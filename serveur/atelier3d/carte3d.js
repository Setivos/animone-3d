/* carte3d.js : la vue 3D de l'onglet Cartes (demande de steve, 2026-12-14 : « voir le rendu en 3D plutôt que vu du dessus »).
   Même terrain que carteCharger() de source/carte.h : un bloc par case à sa hauteur (hauteurNiv : 0 = creux, 1 = sol,
   puis 30 cm par chiffre), ses côtés en terre quand la voisine est plus basse, l'eau à -12 cm. Les décors et les bâtiments
   viennent de contenu/decors3d.json (decorJSONDessiner de decors.h : « tourner », « varier », « aligner », « surleau »,
   variantes @lucioles / @foret), les meubles des intérieurs de meubles3d.json (dos au mur le plus proche, comme mobilier()).
   Les formes passent par formesTriangles() de /admin/formes3d.js, la même que les aperçus de la page d'admin.
   On peint dans la vue comme sur la vue de dessus : la case sous la souris est trouvée par une image cachée où chaque
   case a sa couleur (« picking »). Clic droit glissé : tourner ; Maj + glisser ou clic du milieu : déplacer ; molette : zoomer. */
'use strict';
const NIV_CRAN = 0.3;
const hauteurNiv = n => n <= 0 ? -0.35 : (n > 9 ? 8 : n - 1) * NIV_CRAN;
// hache / hachef de carte.h (mêmes nombres, pour tourner les décors comme le jeu)
function hache(x, y, k) {
  let h = (Math.imul(x, 73856093) ^ Math.imul(y, 19349663) ^ Math.imul(k, 83492791)) >>> 0;
  h = (h ^ (h >>> 13)) >>> 0; h = Math.imul(h, 0x5bd1e995) >>> 0; return (h ^ (h >>> 15)) >>> 0;
}
const hachef = (x, y, k) => (hache(x, y, k) & 0xffff) / 65535;
const EAUX = '~mwW';
const COUL_EAU = {m: '#2f86d8', w: '#5a8a6a', W: '#2a4a6a'};
// le sens d'un habitant (comme carteCharger) : « angle » en degrés, sinon un dresseur regarde selon « regard », les autres 0,6 rad
function habAngle(h, c) {
  if (typeof h.angle === 'number') return h.angle * Math.PI / 180;
  if (h.atelier || h.livreOr) return c && c.interieur ? dosAuMur(Math.floor(+h.x), Math.floor(+h.y), +c.largeur, +c.hauteur) : 0;      // une cuisinière, un établi : bien droit
  if (!h.dresseur) return 0.6;
  const r = h.regard || 'y+'; return r === 'x+' ? Math.PI / 2 : r === 'x-' ? -Math.PI / 2 : r === 'y-' ? Math.PI : 0;
}
// dos au mur le plus proche, comme meubleAngle de source/maison.h
function dosAuMur(x, y, L, H) {
  const db = H - 1 - y, dg = x, dd = L - 1 - x; let mm = y, a = 0;
  if (db < mm) { mm = db; a = Math.PI; } if (dg < mm) { mm = dg; a = Math.PI / 2; } if (dd < mm) a = -Math.PI / 2;
  return a;
}
// l'enseigne d'un bâtiment (comme enseigneDe de source/interieurs.h) : la sienne, sinon ce qu'il y a derrière sa porte
const ENSEIGNES = [['boutique', 'boutique'], ['nid-', 'nid'], ['arene-', 'arene'], ['laboratoire', 'labo'], ['salle-', 'jeux'], ['serre-', 'serre'], ['maison-the', 'the'], ['chalet-olaf', 'boutique'], ['club-cartes', 'cartes']];
function enseigneDe(c, b) {
  if (b.enseigne) return b.enseigne === '-' ? '' : b.enseigne;
  for (const p of c.passages || []) { const dx = p.x - b.x, dy = p.y - b.y; if (Math.abs(dx) > 1 || dy < 1 || dy > 3) continue;
    const e = ENSEIGNES.find(x => String(p.carte || '').startsWith(x[0])); if (e) return e[1]; }
  return ['gare', 'auberge', 'arene', 'boutique'].includes(b.type) ? b.type : '';
}
// la lettre d'un sol d'intérieur → son nom dans interieurs3d.json (SOLS_INT de maison.h)
const SOLS_INT = {a: 'parquet', b: 'parquet-clair', j: 'carrelage', q: 'carrelage-bleu', s: 'tapis-rose', y: 'tapis-bleu', A: 'tapis-vert', B: 'paillasson', C: 'tatami', D: 'pierre', E: 'parquet-sombre', F: 'marbre',
  G: 'terre-battue', H: 'parquet-blanc', I: 'parquet-acajou', J: 'damier', K: 'carrelage-vert', L: 'moquette-grise', Q: 'moquette-violette', U: 'tomettes', V: 'tapis-noel', Y: 'moquette-arcade'};
const SAI_SOL = (P, s, col) => P ? SAI.sol(P, s, col) : col;
let FORMES3D = null;     // {decors: nom -> fiche, meubles: sorte -> fiche} (lus une fois sur le NAS)
async function formes3dCharger() {
  if (FORMES3D) return FORMES3D;
  const F = {decors: {}, meubles: {}, interieurs: {}};
  try { for (const d of (await api('atelier/lire', {chemin: 'decors3d.json'})).donnees.decors || []) F.decors[d.nom] = d; } catch (e) {}
  try { for (const m of (await api('atelier/lire', {chemin: 'meubles3d.json'})).donnees.meubles || []) F.meubles[m.sorte] = m; } catch (e) {}
  try { F.interieurs = (await api('atelier/lire', {chemin: 'interieurs3d.json'})).donnees; } catch (e) {}
  return FORMES3D = F;
}

/* vue = carte3d(zone, {carte: () => les données, id: () => le nom de la carte, choix: () => {l, i} ou null, sol: () => couleurs des sols, saison: () => {liste, voulu} (saisons.js)})
   vue.invalider() : la carte a changé ; vue.caseSous(e) : [x, y] sous la souris ou null ; vue.survol([[x, y]…]) ; vue.recentrer() */
function carte3d(zone, o) {
  const cv = el('canvas', {style: 'display:block;width:100%;height:100%;touch-action:none;border-radius:.4em'});
  const etiq = el('canvas', {style: 'position:absolute;left:0;top:0;width:100%;height:100%;pointer-events:none'});
  const boite = el('div', {style: 'position:relative;width:100%;height:calc(100vh - 260px);min-height:360px'}, cv, etiq);
  zone.append(boite);
  const V = {yaw: 0, pitch: 0.95, dist: 20, cible: [0, 0, 0], sale: true, pickSale: true, n: 0, nLignes: 0, murs: [], vp: null, survol: [], cache: {}};
  const gl = cv.getContext('webgl', {antialias: true});
  if (!gl) { boite.replaceWith(el('p', {class: 'aide'}, 'Ce navigateur ne sait pas faire de WebGL : pas de vue 3D (la vue de dessus marche).')); return null; }
  const vs = 'attribute vec3 p; attribute vec3 n; attribute vec3 c; attribute vec3 id; attribute vec3 t; uniform mat4 mvp; uniform float pick; varying vec3 vc; varying vec3 vt;' +
             'void main(){ vec3 l = normalize(vec3(0.4, 0.8, 0.6)); float d = max(dot(normalize(n), l), 0.0);' +
             ' vt = pick > 0.5 ? vec3(0.0, 0.0, -1.0) : t; vc = pick > 0.5 ? id : c * (0.45 + 0.6 * d); gl_Position = mvp * vec4(p, 1.0); }';
  // les textures (contenu/textures) : le même atlas et la même lecture que les aperçus de l'admin (apProgramme de formes3d.js)
  const fs = 'precision highp float; varying vec3 vc; varying vec3 vt; uniform float alpha; uniform sampler2D atlas; void main(){ vec3 c = vc;' +
             ' if (vt.z > -0.5) { float k = floor(vt.z + 0.5); vec2 o; float g; if (k > 255.5) { k -= 256.0; o = vec2(mod(k, 8.0), floor(k / 8.0)) * 256.0; g = 255.0; }' +
             ' else { o = vec2(mod(k, 16.0), floor(k / 16.0)) * 128.0; g = 127.0; } vec4 x = texture2D(atlas, (o + 0.5 + fract(vt.xy) * g) / 2048.0); if (x.a < 0.5) discard; c *= x.rgb; }' +
             ' gl_FragColor = vec4(min(c, 1.0), alpha); }';
  const sh = (t, s) => { const x = gl.createShader(t); gl.shaderSource(x, s); gl.compileShader(x); return x; };
  const prog = gl.createProgram(); gl.attachShader(prog, sh(gl.VERTEX_SHADER, vs)); gl.attachShader(prog, sh(gl.FRAGMENT_SHADER, fs)); gl.linkProgram(prog);
  const U = {mvp: gl.getUniformLocation(prog, 'mvp'), pick: gl.getUniformLocation(prog, 'pick'), alpha: gl.getUniformLocation(prog, 'alpha'), atlas: gl.getUniformLocation(prog, 'atlas')};
  const A = ['p', 'n', 'c', 'id', 't'].map(x => gl.getAttribLocation(prog, x));
  const buf = gl.createBuffer(), bufL = gl.createBuffer();
  // l'image cachée du picking (sans anticrénelage : une couleur exacte par case)
  const fb = gl.createFramebuffer(), tex = gl.createTexture(), prof = gl.createRenderbuffer();
  let fbW = 0, fbH = 0;
  function fbTaille(w, h) {
    if (w === fbW && h === fbH) return; fbW = w; fbH = h;
    gl.bindTexture(gl.TEXTURE_2D, tex); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    gl.bindRenderbuffer(gl.RENDERBUFFER, prof); gl.renderbufferStorage(gl.RENDERBUFFER, gl.DEPTH_COMPONENT16, w, h);
    gl.bindFramebuffer(gl.FRAMEBUFFER, fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, tex, 0);
    gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, prof); gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    V.pickSale = true;
  }

  // ---------------------------------------------------------------- la carte en triangles
  let S = [];           // les sommets : x y z  nx ny nz  r g b  id(r g b)  u v case de l'atlas (-1 : sans texture), 15 nombres
  let caseId = [0, 0, 0];
  const idDe = (x, y, L) => { const k = y * L + x + 1; return [(k & 255) / 255, (k >> 8 & 255) / 255, (k >> 16 & 255) / 255]; };
  function tri(a, b, c, col, uv, tex) {
    const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], w = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
    const n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]];
    [a, b, c].forEach((p, i) => S.push(p[0], p[1], p[2], n[0], n[1], n[2], col[0], col[1], col[2], caseId[0], caseId[1], caseId[2], uv ? uv[2 * i] : 0, uv ? uv[2 * i + 1] : 0, uv && tex >= 0 ? tex : -1));
  }
  const quad = (a, b, c, d, col) => { tri(a, b, c, col); tri(a, c, d, col); };
  // à plat, tourné vers le haut quel que soit l'ordre des sommets (triHaut / quadHaut de carte.h)
  const triHaut = (a, b, c, col) => { const u = [b[0] - a[0], b[2] - a[2]], w = [c[0] - a[0], c[2] - a[2]]; if (u[1] * w[0] - u[0] * w[1] < 0) tri(a, c, b, col); else tri(a, b, c, col); };
  const quadHaut = (a, b, c, d, col) => { triHaut(a, b, c, col); triHaut(a, c, d, col); };
  // des formes simples (fiche de decors3d.json / meubles3d.json, ou une liste) posées avec la matrice m ; clair : la forme choisie
  function formes(liste, m, clair, liens) {
    const cle = liste.__cle && liste.__cle + (liens === undefined ? '' : '|' + liens);
    let T = cle && V.cache[cle]; if (!T) { T = formesTriangles(liste, -1, false, undefined, liens); if (cle) V.cache[cle] = T; }
    for (const [a, b, c, col, uv, tex] of T) tri(pt(m, a), pt(m, b), pt(m, c), clair ? col.map(v => Math.min(1, v * .55 + .45)) : col, uv, tex);
  }
  // des triangles déjà faits (un habitant avec sa tenue : habFormes / habTriangles de habitants.js)
  function poser(T, m, clair) { for (const [a, b, c, col, uv, tex] of T) tri(pt(m, a), pt(m, b), pt(m, c), clair ? col.map(v => Math.min(1, v * .55 + .45)) : col, uv, tex); }
  const fiche = f => { if (f && f.formes && !f.formes.__cle) f.formes.__cle = (f.nom || f.sorte) + '#' + Math.random(); return f ? f.formes : null; };
  const varier = (col, x, y, k) => { const f = 1 + (hachef(x, y, 7) - .5) * k; return col.map(v => v * f); };

  function construire() {
    const c = o.carte(), L = +c.largeur, H = +c.hauteur, F = FORMES3D || {decors: {}, meubles: {}}, ch = o.choix();
    // les jointures entre les sols : l'herbe déborde sur les chemins (solJointures de carte.h, sans les brins d'herbe)
    const solPrio = s => '.,fhoMOkn'.includes(s) ? 3 : '=:tdzrTeGaS#P'.includes(s) ? 1 : 0;
    const pousse = (x, y, nx, ny) => nx >= 0 && ny >= 0 && nx < L && ny < H && niv(nx, ny) === niv(x, y) && solPrio(sol(x, y)) >= 1 && solPrio(sol(nx, ny)) === 3 && solPrio(sol(x, y)) < 3;
    // le décor de la saison choisie (saisons3d.h ; saisons.js) : P = ses morceaux, ou null
    const sa = o.saison && o.saison(), P = sa && typeof SAI !== 'undefined' ? SAI.pieces(sa.liste || [], c, sa.voulu) : null, solRGB = s => SAI_SOL(P, s, hexRGB(o.sol(s)));
    const accrocher = (l, p) => formes(l, trans(p), false);
    const couleurIci = (x, y) => { let k = varier(solRGB(sol(x, y)), x, y, .08); if ((x + y) & 1) k = k.map(v => v * .97); return k; };
    function jointures(x, y) {
      const p = solPrio(sol(x, y)); if (!p || p === 3) return;
      const hh = hauteurNiv(niv(x, y)), ici = couleurIci(x, y), N = 6;
      [[1, 0], [-1, 0], [0, 1], [0, -1]].forEach(([dx, dy], k) => {
        const nx = x + dx, ny = y + dy; if (!pousse(x, y, nx, ny)) return;
        const herbe = couleurIci(nx, ny), fondu = herbe.map((v, i) => v * .45 + ici[i] * .55);
        const ox = dx > 0 ? x + 1 : x, oz = dy > 0 ? y + 1 : y, tx = dy ? 1 : 0, tz = dx ? 1 : 0, ix = -dx, iz = -dy;
        const bord = [], dent = [], fond = [];
        for (let i = 0; i <= N; i++) {
          const u = i / N, gx = Math.floor((ox + tx * u) * N + .5), gz = Math.floor((oz + tz * u) * N + .5);
          const r1 = hachef(gx + k * 977, gz, 81), r2 = hachef(gx, gz + k * 613, 82);
          const p1 = (i === 0 || i === N ? .05 : .07 + r1 * .16) + .04, p2 = p1 + .1 + r2 * .12;
          const bx = ox + tx * u - ix * .04, bz = oz + tz * u - iz * .04;
          bord.push([bx, hh + .012, bz]); dent.push([bx + ix * p1, hh + .012, bz + iz * p1]); fond.push([bx + ix * p2, hh + .006, bz + iz * p2]);
        }
        for (let i = 0; i < N; i++) {
          quadHaut(bord[i], bord[i + 1], dent[i + 1], dent[i], herbe);
          quadHaut([dent[i][0], hh + .006, dent[i][2]], [dent[i + 1][0], hh + .006, dent[i + 1][2]], fond[i + 1], fond[i], fondu);
        }
      });
      for (let k = 0; k < 4; k++) {        // les coins : un voisin en diagonale qui pousse, sans voisin des deux côtés
        const sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1;
        if (!pousse(x, y, x + sx, y + sy) || pousse(x, y, x + sx, y) || pousse(x, y, x, y + sy)) continue;
        const herbe = couleurIci(x + sx, y + sy), cx = sx > 0 ? x + 1 : x, cz = sy > 0 ? y + 1 : y, r = .14 + hachef(x, y, 85 + k) * .08, h2 = hh + .012;
        const O = [cx, h2, cz], A = [cx - sx * r, h2, cz], B = [cx, h2, cz - sy * r], M = [cx - sx * r * .55, h2, cz - sy * r * .55];
        triHaut(O, A, M, herbe); triHaut(O, M, B, herbe);
      }
    }
    const sel = ch && c[ch.l] ? c[ch.l][ch.i] : null;
    S = [];
    const sol = (x, y) => (c.sol[y] || '')[x] || '.';
    const niv = (x, y) => EAUX.includes(sol(x, y)) ? 0 : parseInt((c.hauteurs[y] || '')[x] || '1') || 0;
    const h = (x, y) => (x < 0 || y < 0 || x >= L || y >= H) ? -1.6 : hauteurNiv(niv(x, y));
    const terre = hexRGB('#8a5a34');
    // le terrain
    for (let y = 0; y < H; y++) for (let x = 0; x < L; x++) {
      caseId = idDe(x, y, L);
      const s = sol(x, y), eau = EAUX.includes(s), hh = h(x, y);
      let col = varier(solRGB(s), x, y, .08);
      if (((x + y) & 1) && !eau) col = col.map(v => v * (s === 'J' ? .45 : .97));
      const ht = eau ? -0.12 : hh;
      if (eau) col = hexRGB(COUL_EAU[s] || '#4aa3e8');
      const fs3 = c.interieur && ((F.interieurs.tapis || {})[SOLS_INT[s]] || (F.interieurs.sols || {})[SOLS_INT[s]]);
      if (fs3 && fs3.texture) { const tx = TEX3D.tuile(fs3.texture), q = fs3.rep || 1, X = x * q, Y = y * q, X1 = (x + 1) * q, Y1 = (y + 1) * q; if (fs3.couleur) col = hexRGB(fs3.couleur);
        tri([x, ht, y + 1], [x + 1, ht, y + 1], [x + 1, ht, y], col, [X, Y1, X1, Y1, X1, Y], tx); tri([x, ht, y + 1], [x + 1, ht, y], [x, ht, y], col, [X, Y1, X1, Y, X, Y], tx); }
      else quad([x, ht, y + 1], [x + 1, ht, y + 1], [x + 1, ht, y], [x, ht, y], col);
      const herbe = solRGB(s).map(v => v * .85);
      for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
        const nh = h(x + dx, y + dy); if (nh >= hh) continue;
        let a, b;
        if (dx === 1) { a = [x + 1, y + 1]; b = [x + 1, y]; } else if (dx === -1) { a = [x, y]; b = [x, y + 1]; }
        else if (dy === 1) { a = [x, y + 1]; b = [x + 1, y + 1]; } else { a = [x + 1, y]; b = [x, y]; }
        const lev = Math.max(hh - .08, nh), st = varier(terre, x + (dx + 1) * 2 + dy + 1, y, .1);
        quad([a[0], nh, a[1]], [b[0], nh, b[1]], [b[0], lev, b[1]], [a[0], lev, a[1]], st);
        if (lev < hh && !eau) quad([a[0], lev, a[1]], [b[0], lev, b[1]], [b[0], hh, b[1]], [a[0], hh, a[1]], herbe);
      }
      if (!c.interieur) jointures(x, y);
    }
    const lampes = [];
    // les décors (et les meubles d'un intérieur)
    const lucioles = c.ambiance === 'foret' || /lucioles/.test(c.meteo || '');
    const ajouts = P ? (P.decors || []).filter(d => !c.decor.some(q => +q.x === +d.x && +q.y === +d.y)) : [], decors = c.decor.concat(ajouts);
    const types = {}; for (const d of decors) types[d.x + ',' + d.y] = d.type;
    const ficheDecor = (t, x, y) => (lucioles && F.decors[t + '@lucioles']) || (sol(x, y) === 'f' && F.decors[t + '@foret']) || F.decors[t];
    for (const d of decors) {
      if (P && d.saison && !P.ids.includes(d.saison)) continue;       // posé seulement pendant une autre saison
      const x = Math.floor(+d.x), y = Math.floor(+d.y); if (x < 0 || y < 0 || x >= L || y >= H) continue;
      caseId = idDe(x, y, L);
      const p = [x + .5, h(x, y), y + .5], clair = d === sel;
      if (EAUX.includes(sol(x, y))) p[1] = -0.12;
      const n0 = S.length;
      const m = c.interieur && F.meubles[d.type];
      if (m) {      // mobilier() : dos au mur le plus proche
        const a = typeof d.angle === 'number' ? d.angle * Math.PI / 180 : dosAuMur(x, y, L, H);
        formes(fiche(m), mmul(trans(p), rotY(a)), clair); continue;
      }
      const f = ficheDecor(d.type, x, y);
      if (f) {
        let a = f.tourner ? hachef(x, y, 61) * 2 * Math.PI : 0;
        if (f.aligner && !f.relier && !(types[(x - 1) + ',' + y] === d.type || types[(x + 1) + ',' + y] === d.type)) a += Math.PI / 2;
        // relié (haie, barrière) : ses voisins du même nom, comme DECOR_LIENS de carte.h
        const v = (i, j) => types[(x + i) + ',' + (y + j)] === d.type ? 1 : 0;
        let liens = f.relier ? v(1, 0) | v(0, -1) << 1 | v(-1, 0) << 2 | v(0, 1) << 3 | v(1, -1) << 4 | v(-1, -1) << 5 | v(-1, 1) << 6 | v(1, 1) << 7 : undefined;
        if (typeof d.angle === 'number') { a = d.angle * Math.PI / 180; if (f.relier) liens = -1; }     // tourné dans l'éditeur (decorJSONDessiner : DECOR_ANGLE)
        const k = 1 + (hachef(x, y, 62) - .5) * 2 * (+f.varier || 0);
        if (f.surleau) p[1] = 0;
        formes(fiche(f), mmul(trans(p), mmul(rotY(a), ech([k, k, k]))), clair, liens);
      } else {      // un nom que decors3d.json ne connaît pas : une petite boîte (le jeu a son dessin en C)
        const bl = (c.decors[d.type] || {}).bloque, col = /fleur/.test(d.type) ? '#f4a3c8' : /arbre|sapin|herbe/.test(d.type) ? '#3f8f2f' : bl ? '#8a6a4a' : '#c9a24a';
        formes([{forme: 'boite', pos: [0, bl ? .4 : .15, 0], taille: bl ? [.35, .4, .35] : [.2, .15, .2], couleur: col}], trans(p), clair);
      }
      if (P) { const n1 = S.length; SAI.decor(P, S, n0, d.type, x, y, p[1]); SAI.sapin(P, n0, n1, S, d.type, p, x, y, accrocher); if (d.type.startsWith('lampadaire')) lampes.push([p[0], p[1] + 1.36, p[2]]); }
    }
    // les bâtiments (3 x 3 cases autour de leur case)
    for (const b of c.maisons) {
      const x = Math.floor(+b.x), y = Math.floor(+b.y); if (x < 0 || y < 0 || x >= L || y >= H) continue;
      caseId = idDe(x, y, L);
      const f = F.decors[b.type] || F.decors.maison, p = [x + .5, h(x, y), y + .5];
      const m = mmul(trans(p), rotY(typeof b.angle === 'number' ? b.angle * Math.PI / 180 : 0)), ens = F.decors['enseigne-' + enseigneDe(c, b)], n0 = S.length;
      if (f) formes(fiche(f), m, b === sel);
      if (f && ens && Array.isArray(f.enseigne)) formes(fiche(ens), mmul(m, trans(f.enseigne)), b === sel);
      if (P && f) { const n1 = S.length, L2 = []; SAI.guirlandeToit(P, S, n0, n1, f, m, p[1], (l, q) => L2.push([l, q])); const L3 = SAI.facade(P, S, n0, n1, m, p, x, y); SAI.toit(P, S, n0, p[1], tri); for (const [l, q] of L2) accrocher(l, q);
        for (const [nom, q] of L3) if (F.decors[nom]) formes(fiche(F.decors[nom]), q, false); }
    }
    if (P) {       // par terre, et les fils entre les lampadaires proches
      const murs = new Set(); for (const b of c.maisons) for (let i = -1; i <= 1; i++) for (let j = -1; j <= 1; j++) murs.add((Math.floor(+b.x) + i) + ',' + (Math.floor(+b.y) + j));
      const arbre = (x, y) => /^(arbre|sapin|cerisier|saule|palmier|bambou)/.test(types[x + ',' + y] || '');
      for (let y = 0; y < H; y++) for (let x = 0; x < L; x++) { if (murs.has(x + ',' + y)) continue; caseId = idDe(x, y, L); let pres = false; for (let i = -1; i <= 1; i++) for (let j = -1; j <= 1; j++) pres = pres || arbre(x + i, y + j);
        SAI.parterre(P, sol(x, y), x, y, h(x, y), pres, !types[x + ',' + y], accrocher); }
      if (P.guirlandes && P.guirlandes.fils) lampes.forEach((a, i) => { const q = lampes.slice(i + 1).map(b => [Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]), b]).filter(b => b[0] > 1.5 && b[0] < 8).sort((u, v) => u[0] - v[0])[0]; if (q) SAI.fil(P.guirlandes, a, q[1], .3, accrocher); });
    }
    // les entrées de grotte
    for (const e of c.entrees || []) {
      const x = Math.floor(+e.x), y = Math.floor(+e.y); if (x < 0 || y < 0 || x >= L || y >= H) continue;
      caseId = idDe(x, y, L);
      formes([{forme: 'boite', pos: [0, .45, 0], taille: [.5, .45, .3], couleur: '#5a5048'}, {forme: 'boite', pos: [0, .35, .05], taille: [.3, .35, .3], couleur: '#151012'}], trans([x + .5, h(x, y), y + .5]), e === sel);
    }
    // les habitants (comme construirePerso de carte.h), panneaux, coffres
    for (const hb of c.habitants) {
      const x = Math.floor(+hb.x), y = Math.floor(+hb.y); if (x < 0 || y < 0 || x >= L || y >= H) continue;
      caseId = idDe(x, y, L);
      const p = [+hb.x + .5, h(x, y), +hb.y + .5], clair = hb === sel;
      if (hb.panneau && F.decors.panneau) { formes(fiche(F.decors.panneau), trans(p), clair); continue; }
      if (hb.recolte) {      // un arbre à couper, un rocher… (craft3d.json, source/recolte.h)
        const r = RECOLTES.find(s => s.id === hb.recolte), d = F.decors[(r || {}).modele];
        if (d) { formes(fiche(d), trans(p), clair); continue; } }
      if (hb.lumiere) {      // une lumière posée : sa boule et le rond qu'elle éclaire
        formes([{forme: 'sphere', pos: [0, 1.4, 0], taille: [.12, .12, .12], couleur: hb.lumiere}, {forme: 'cylindre', pos: [0, .7, 0], taille: [.02, 1.4, .02], couleur: '#8a7a6a'},
          ...Array.from({length: 24}, (_, i) => ({forme: 'sphere', pos: [Math.sin(i * Math.PI / 12) * (hb.rayon || 180) / 45, .05, Math.cos(i * Math.PI / 12) * (hb.rayon || 180) / 45], taille: [.07, .04, .07], couleur: hb.lumiere, detail: 'petit'}))], trans(p), clair); continue; }
      if (hb.coffre && F.meubles['coffre-carte']) { formes(fiche(F.meubles['coffre-carte']), mmul(trans(p), rotY(typeof hb.angle === 'number' ? habAngle(hb) : 0)), clair); continue; }
      if (hb.coffre) { formes([{forme: 'boite', pos: [0, .2, 0], taille: [.3, .2, .22], couleur: '#b87a2a'}, {forme: 'boite', pos: [0, .41, 0], taille: [.31, .03, .23], couleur: '#d9a520'}], trans(p), clair); continue; }
      const m = mmul(trans(p), rotY(habAngle(hb, c)));
      const objet = hb.atelier ? F.meubles['atelier-' + hb.atelier] : hb.livreOr ? F.meubles['livre-or'] : null;      // cuisinière, établi, machine à coudre, livre d'or
      if (objet) { formes(fiche(objet), m, clair); continue; }
      const T = o.look ? o.look(hb) : null;
      if (T) { poser(T, m, clair); if (hb.dresseur) formes([{forme: 'cylindre', pos: [0, .02, 0], taille: [.42, .03, .42], couleur: '#c8553d'}], trans(p), clair); }
      else {
      const habit = hb.habit || '#3b5fb0', cheveux = hb.cheveux || '#3a2a1a';
      formes([
        {forme: 'cylindre', pos: [-.09, .16, 0], taille: [.06, .32, .06], couleur: '#3a3340'}, {forme: 'cylindre', pos: [.09, .16, 0], taille: [.06, .32, .06], couleur: '#3a3340'},
        {forme: 'cylindre', pos: [0, .5, 0], taille: [.21, .42, .21], haut: .71, couleur: habit},
        {forme: 'sphere', pos: [0, .98, 0], taille: [.3, .29, .29], couleur: '#f2c9a0'},
        {forme: 'sphere', pos: [0, 1.06, -.04], taille: [.32, .27, .3], couleur: cheveux},
        ...(hb.dresseur ? [{forme: 'cylindre', pos: [0, .02, 0], taille: [.42, .03, .42], couleur: '#c8553d'}] : [])], m, clair);
      }
    }
    // le trajet de l'habitant choisi : un plot orange par point (numérotés par etiquettes())
    if (sel && ch.l === 'habitants' && Array.isArray(sel.trajet)) for (const q of sel.trajet) {
      const x = Math.floor(+q[0]), y = Math.floor(+q[1]); if (!(x >= 0 && y >= 0 && x < L && y < H)) continue;
      caseId = idDe(x, y, L);
      formes([{forme: 'cylindre', pos: [0, .05, 0], taille: [.3, .05, .3], couleur: '#e8743b'}, {forme: 'cylindre', pos: [0, .35, 0], taille: [.04, .6, .04], couleur: '#e8743b'}], trans([x + .5, h(x, y), y + .5]), false);
    }
    // les passages (bleu) et le départ (étoile jaune) : des marques sur le sol
    for (const ps of c.passages) {
      const x = Math.floor(+ps.x), y = Math.floor(+ps.y); if (x < 0 || y < 0 || x >= L || y >= H) continue;
      caseId = idDe(x, y, L);
      formes([{forme: 'boite', pos: [0, .03, 0], taille: [.42, .03, .42], couleur: ps === sel ? '#ffffff' : '#3b5fb0'},
              {forme: 'cone', pos: [0, .6, 0], rot: [180, 0, 0], taille: [.15, .3, .15], couleur: '#6f9cf0'}], trans([x + .5, h(x, y), y + .5]), false);
    }
    if (Array.isArray(c.depart)) {
      const [x, y] = c.depart.map(Math.floor);
      if (x >= 0 && y >= 0 && x < L && y < H) { caseId = idDe(x, y, L); formes([{forme: 'cylindre', pos: [0, .04, 0], taille: [.38, .04, .38], couleur: '#ffd84a'}, {forme: 'sphere', pos: [0, .9, 0], taille: [.12, .12, .12], couleur: '#ffd84a'}], trans([x + .5, h(x, y), y + .5]), false); }
    }
    const nTer = S.length / 15;
    // les murs d'un intérieur (construireMurs) : un par côté, celui devant la caméra est caché au dessin
    V.murs = [];
    if (c.interieur) {
      caseId = [0, 0, 0];
      // la tenture de la pièce (interieurs3d.json : la première dont le nom de la carte commence par « cartes »)
      const te = (F.interieurs.pieces || []).find(q => String(o.id ? o.id() : '').startsWith(q.cartes || '')) || {}, creme = hexRGB('#fff0d8'), coul = (h, d) => h ? hexRGB(h) : d;
      const base = hexRGB(c.mur || '#efe0c4'), mur = coul(te.hautCouleur, base.map((v, i) => v * .6 + creme[i] * .4)), bas = coul(te.basCouleur, base.map(v => v * .9)), bag = coul(te.baguette, bas.map(v => v * .85)), yb = te.bas ? te.basHauteur || .72 : .12;
      const hex = col => '#' + col.map(v => Math.round(Math.min(1, v) * 255).toString(16).padStart(2, '0')).join('');
      for (let k = 0; k < 4; k++) {
        const debut = S.length / 15, n = k < 2 ? L : H;
        const e = k === 0 || k === 2 ? -.1 : (k === 1 ? H : L) + .1;
        const centre = k < 2 ? [n / 2, 0, e] : [e, 0, n / 2];
        const pan = (y0, y1, col, texture, rep, ep) => formes([{forme: 'boite', pos: [centre[0], (y0 + y1) / 2, centre[2]], rot: [0, k < 2 ? 0 : 90, 0],
          taille: [n / 2 + .2, (y1 - y0) / 2, .1 + (ep || 0)], couleur: hex(col), texture, rep}], ident(), false);
        pan(-.4, .12, bag.map(v => v * .82), '', 1, .03); pan(yb, 2.1, mur, te.haut, te.hautRep); pan(2.1, 2.24, bag, '', 1, .025);
        if (te.bas) { pan(.12, yb, bas, te.bas, te.basRep, .012); pan(yb, yb + .06, bag, '', 1, .035); }
        V.murs.push({debut, n: S.length / 15 - debut, k});
      }
    }
    V.n = S.length / 15; V.nTer = nTer;
    gl.bindBuffer(gl.ARRAY_BUFFER, buf); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(S), gl.DYNAMIC_DRAW);
    S = []; V.sale = false; V.pickSale = true; V.L = L; V.H = H;
  }

  // ---------------------------------------------------------------- la caméra et le dessin
  function camera() {
    const c = V.cible, oeil = [c[0] + Math.sin(V.yaw) * Math.cos(V.pitch) * V.dist, c[1] + Math.sin(V.pitch) * V.dist, c[2] + Math.cos(V.yaw) * Math.cos(V.pitch) * V.dist];
    V.oeil = oeil; V.vp = mmul(perspective(0.8, cv.width / cv.height, 0.1, 400), regarder(oeil, c));
  }
  function lier(b) {
    gl.bindBuffer(gl.ARRAY_BUFFER, b);
    A.forEach((l, i) => { if (l < 0) return; gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, 3, gl.FLOAT, false, 60, i * 12); });
  }
  function murVisible(m) {    // caché quand il est entre la caméra et la pièce
    const c = V.cible, dx = V.oeil[0] - c[0], dz = V.oeil[2] - c[2];
    return m.k === 0 ? dz > -1 : m.k === 1 ? dz < 1 : m.k === 2 ? dx > -1 : dx < 1;
  }
  function scene(pick) {
    gl.uniformMatrix4fv(U.mvp, false, V.vp); gl.uniform1f(U.pick, pick ? 1 : 0); gl.uniform1f(U.alpha, 1);
    lier(buf); gl.drawArrays(gl.TRIANGLES, 0, V.nTer);
    for (const m of V.murs) if (!pick && murVisible(m)) gl.drawArrays(gl.TRIANGLES, m.debut, m.n);
  }
  function dessiner() {
    const r = cv.getBoundingClientRect(), dpr = Math.min(2, window.devicePixelRatio || 1);
    const w = Math.max(1, Math.round(r.width * dpr)), hh = Math.max(1, Math.round(r.height * dpr));
    if (cv.width !== w || cv.height !== hh) { cv.width = w; cv.height = hh; etiq.width = w; etiq.height = hh; V.pickSale = true; }
    if (V.sale) construire();
    camera();
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, w, hh);
    gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); gl.disable(gl.BLEND);
    const c = o.carte(); const ciel = c.interieur ? [.17, .13, .21] : c.ambiance === 'nuit' ? [.12, .15, .3] : [.72, .86, .95];
    gl.clearColor(ciel[0], ciel[1], ciel[2], 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    gl.useProgram(prog); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, apAtlas(gl)); gl.uniform1i(U.atlas, 0); scene(false);
    if (V.nLignes) {     // les cases sous le pinceau : un voile clair posé dessus
      gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false);
      gl.uniform1f(U.alpha, .45); lier(bufL); gl.drawArrays(gl.TRIANGLES, 0, V.nLignes);
      gl.depthMask(true); gl.disable(gl.BLEND);
    }
    etiquettes();
  }
  // les noms (passages : la carte où l'on va ; habitants) écrits par-dessus, comme sur la vue de dessus
  function ecran(p) {
    const m = V.vp, x = m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12], y = m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13], w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15];
    if (w <= 0.1) return null;
    return [(x / w * .5 + .5) * etiq.width, (1 - (y / w * .5 + .5)) * etiq.height, w];
  }
  function etiquettes() {
    const g = etiq.getContext('2d'), c = o.carte(), L = +c.largeur, H = +c.hauteur; g.clearRect(0, 0, etiq.width, etiq.height);
    const dpr = etiq.width / (etiq.clientWidth || etiq.width), hc = (x, y) => { const s = (c.sol[y] || '')[x]; return EAUX.includes(s) ? -0.12 : hauteurNiv(parseInt((c.hauteurs[y] || '')[x] || '1') || 0); };
    g.textAlign = 'center'; g.lineJoin = 'round';
    const ecrire = (t, p, col) => { const e = ecran(p); if (!e || e[2] > 60) return; const t2 = Math.max(10, Math.min(16, 260 / e[2])) * dpr;
      g.font = 'bold ' + t2 + 'px system-ui, sans-serif'; g.lineWidth = 3 * dpr; g.strokeStyle = '#000a'; g.strokeText(t, e[0], e[1]); g.fillStyle = col; g.fillText(t, e[0], e[1]); };
    const vus = new Set();
    for (const p of c.passages) { if (vus.has(p.carte)) continue; vus.add(p.carte); const x = Math.floor(+p.x), y = Math.floor(+p.y); if (x >= 0 && y >= 0 && x < L && y < H) ecrire('→ ' + (p.carte || '?'), [x + .5, hc(x, y) + 1.1, y + .5], '#cfe0ff'); }
    const ch = o.choix(), sel = ch && ch.l === 'habitants' && c.habitants[ch.i];
    if (sel && Array.isArray(sel.trajet)) sel.trajet.forEach((q, i) => { const x = Math.floor(+q[0]), y = Math.floor(+q[1]); if (x >= 0 && y >= 0 && x < L && y < H) ecrire(String(i + 1), [x + .5, hc(x, y) + .85, y + .5], '#ffd2b8'); });
    if (V.dist < 28) for (const h of c.habitants) { const x = Math.floor(+h.x), y = Math.floor(+h.y); if (!h.panneau && !h.coffre && !h.lumiere && !h.recolte && x >= 0 && y >= 0 && x < L && y < H) ecrire(h.nom || '?', [+h.x + .5, hc(x, y) + 1.55, +h.y + .5], '#fff'); }
  }
  let rafId = 0;
  const demander = () => { if (!rafId) rafId = requestAnimationFrame(() => { rafId = 0; if (boite.isConnected) dessiner(); }); };

  // ---------------------------------------------------------------- la case sous la souris
  // planH : la case est cherchée sur un plan à cette hauteur (pinceau des hauteurs : le sol monte sous la souris sans la faire glisser) ;
  // sans planH, tant que la souris et la caméra ne bougent pas, on garde la même case (cliquer plusieurs fois au même endroit)
  function casePlan(e, planH) {
    camera();
    const r = cv.getBoundingClientRect(), nx = (e.clientX - r.left) / r.width * 2 - 1, ny = 1 - (e.clientY - r.top) / r.height * 2;
    const m = regarder(V.oeil, V.cible), t = Math.tan(0.4), asp = cv.width / cv.height;
    const X = [m[0], m[4], m[8]], Y = [m[1], m[5], m[9]], Z = [m[2], m[6], m[10]];
    const d = [0, 1, 2].map(i => -Z[i] + nx * t * asp * X[i] + ny * t * Y[i]);
    if (Math.abs(d[1]) < 1e-6) return null;
    const k = (planH - V.oeil[1]) / d[1]; if (k <= 0) return null;
    const x = Math.floor(V.oeil[0] + d[0] * k), y = Math.floor(V.oeil[2] + d[2] * k);
    return x >= 0 && y >= 0 && x < V.L && y < V.H ? [x, y] : null;
  }
  const camCle = () => [V.yaw, V.pitch, V.dist, ...V.cible, cv.width, cv.height].join();
  function caseSous(e, planH) {
    if (V.sale) construire();
    if (planH !== undefined && planH !== null) return casePlan(e, planH);
    const q = V.derniere;
    if (q && q.cx === e.clientX && q.cy === e.clientY && q.cam === camCle()) return q.res;
    const res = casePixel(e); V.derniere = {cx: e.clientX, cy: e.clientY, cam: camCle(), res}; return res;
  }
  function casePixel(e) {
    const r = cv.getBoundingClientRect(), dpr = cv.width / (r.width || 1);
    const px = Math.floor((e.clientX - r.left) * dpr), py = Math.floor(cv.height - (e.clientY - r.top) * dpr) - 1;
    if (px < 0 || py < 0 || px >= cv.width || py >= cv.height) return null;
    fbTaille(cv.width, cv.height);
    gl.bindFramebuffer(gl.FRAMEBUFFER, fb);
    if (V.pickSale) {
      camera(); gl.viewport(0, 0, cv.width, cv.height); gl.enable(gl.DEPTH_TEST); gl.disable(gl.BLEND);
      gl.clearColor(0, 0, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.useProgram(prog); scene(true); V.pickSale = false;
    }
    const px4 = new Uint8Array(4); gl.readPixels(px, py, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, px4);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    const k = px4[0] + (px4[1] << 8) + (px4[2] << 16) - 1;
    if (k < 0 || !V.L || k >= V.L * V.H) return null;
    return [k % V.L, Math.floor(k / V.L)];
  }
  // le voile du pinceau sur ces cases
  function survol(cases) {
    const c = o.carte(), L = +c.largeur, H = +c.hauteur, v = [];
    for (const [x, y] of cases || []) {
      if (x < 0 || y < 0 || x >= L || y >= H) continue;
      const s = (c.sol[y] || '')[x], hh = (EAUX.includes(s) ? -0.12 : hauteurNiv(parseInt((c.hauteurs[y] || '')[x] || '1') || 0)) + .03;
      for (const [a, b] of [[x, y + 1], [x + 1, y + 1], [x + 1, y], [x, y + 1], [x + 1, y], [x, y]]) v.push(a, hh, b, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, -1);
    }
    gl.bindBuffer(gl.ARRAY_BUFFER, bufL); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(v), gl.DYNAMIC_DRAW); V.nLignes = v.length / 15;
    demander();
  }
  function recentrer() {
    const c = o.carte(), L = +c.largeur, H = +c.hauteur;
    V.cible = [L / 2, 0, H * .56]; V.yaw = 0; V.pitch = c.interieur ? 0.95 : 0.9; V.dist = Math.max(8, Math.max(L, H) * (c.interieur ? 1.3 : 1.2));
    V.pickSale = true; demander();
  }
  // ---------------------------------------------------------------- tourner, déplacer, zoomer
  function camGlisser(e, bas) {
    const dx = e.clientX - bas.x, dy = e.clientY - bas.y;
    if (bas.pan) {
      const k = V.dist / 700, rx = Math.cos(V.yaw), rz = -Math.sin(V.yaw), fx = -Math.sin(V.yaw), fz = -Math.cos(V.yaw);
      V.cible = [bas.c[0] - rx * dx * k + fx * dy * k, bas.c[1], bas.c[2] - rz * dx * k + fz * dy * k];
    } else { V.yaw = bas.yaw - dx * 0.008; V.pitch = Math.max(0.12, Math.min(1.5, bas.pitch + dy * 0.008)); }
    V.pickSale = true; demander();
  }
  cv.addEventListener('wheel', e => { e.preventDefault(); V.dist = Math.max(3, Math.min(160, V.dist * (e.deltaY > 0 ? 1.1 : 0.9))); V.pickSale = true; demander(); }, {passive: false});
  cv.oncontextmenu = e => e.preventDefault();
  new ResizeObserver(demander).observe(boite);
  TEX3D.abonnes = TEX3D.abonnes.filter(f => !f.carte3d); demander.carte3d = true; TEX3D.abonnes.push(demander);      // une texture arrive : redessiner
  return {cv, boite, V, caseSous, survol, hauteurNiv, recentrer, camGlisser,
    invalider: () => { V.sale = true; demander(); }, dessiner: demander,
    tourner: a => { V.yaw += a; V.pickSale = true; demander(); }};
}
