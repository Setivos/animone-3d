// formes3d.js : ce que partagent les aperçus 3D (page d'admin : modèles, meubles, décors, personnages ; atelier : la carte en 3D).
// Petites maths (matrices 4x4 par colonnes, comme tools/gen_animone3d.py) et formesTriangles() : les formes simples en triangles,
// avec les mêmes calculs que le jeu (sphère, cône, cylindre, boîte, prisme, forme de révolution « tour », miroir, rotations Z·Y·X).
'use strict';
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
// Chaque triangle : [a, b, c, couleur, uv, case] ; uv = [u, v] des trois coins (en répétitions) si la forme a une « texture »
// (contenu/textures/<nom>.png, « rep » : répétitions par mètre), avec les mêmes coordonnées que cTriUV de source/rendu.h ;
// case = sa place dans l'atlas des aperçus (TEX3D), −1 sans texture.
// Peinte (« peinture » + « ilots », peindre3d.js) : chaque face de la forme (son îlot : 0 à 7, comme cIlot de source/rendu.h) est
// étirée sur sa place [x, y, l, h] de l'image peinte (256 x 256) ; le triangle porte alors aussi [6] la place, [7] la forme,
// [8] la copie (1 : celle du miroir), [9] l'îlot. T.ilots[forme][îlot] = la taille de la face (en mètres), pour le dépliage ; T.bornes[forme][îlot] = ses u, v min et max.
// peintForce : tout ce qui a des « ilots » est déplié, sans image (peindre3d.js : la fenêtre de peinture a sa propre texture).
const PEINT_N = 256;
function axes(m) { return [Math.hypot(m[0], m[1], m[2]), Math.hypot(m[4], m[5], m[6]), Math.hypot(m[8], m[9], m[10])]; }
// liens : un décor à « relier » (haie, barrière : decorJSONDessiner de decors.h) ; ses voisins du même nom, 1 droite, 2 haut (z - 1),
// 4 gauche, 8 bas, 16 / 32 / 64 / 128 en diagonale (haut droite, haut gauche, bas gauche, bas droite) ; -1 : seul. Les formes de
// « lien » « bras » sont refaites vers chaque voisin, celles de « lien » « coin » dans chaque quart plein. Sans liens : chaque forme une fois.
// Les mouvements d'une forme (« anim », source/anime3d.h). ANIM_VUE.ouvert (0 à 1) et .t (secondes) : l'aperçu animé des éditeurs ; null : au repos.
let ANIM_VUE = null;
const animSouffle = s => s.anim === 'fumee' || s.anim === 'etincelles';      // la forme n'est que l'endroit d'où ça sort : pas dessinée
function animPoint(s) {      // la fonction qui déplace un point du modèle, ou null (mêmes calculs que animeDessiner)
  const v = ANIM_VUE; if (!v || !s.anim || animSouffle(s)) return null;
  const pos = s.pos || [0, 0, 0], ta = s.taille || [.1, .1, .1], rond = s.forme === 'cylindre' || s.forme === 'cone';
  const c = s.pivot || (s.anim === 'flamme' ? [pos[0], pos[1] - ta[1] * (rond ? .5 : 1), pos[2]] : pos), w = s.vitesse || (s.anim === 'tourne' ? 40 : 1), R = Math.PI / 180;
  let axe = 'xyz'.indexOf(s.axe || 'y'), a = 0, e = [1, 1, 1];
  if (s.anim === 'coulisse') { const d = (s.angle || 20) / 100 * v.ouvert; return p => p.map((x, k) => x + (k === axe ? d : 0)); }
  if (s.anim === 'ouvre') a = (s.angle || 100) * R * v.ouvert;
  else if (s.anim === 'tourne') a = v.t * w * R;
  else if (s.anim === 'balance') a = (s.angle || 8) * R * Math.sin(v.t * 2.6 * w);
  else if (s.anim === 'heures' || s.anim === 'minutes') { axe = 2; a = -v.t * (s.anim === 'heures' ? .1 : 1.2); }
  else if (s.anim === 'flamme') { const t = v.t * w; axe = 2; a = .09 * Math.sin(t * 5.1); e = [1 + .08 * Math.sin(t * 11), 1 + .14 * Math.sin(t * 8.3) + .1 * Math.sin(t * 19), 1]; }
  const i = (axe + 1) % 3, j = (axe + 2) % 3, co = Math.cos(a), si = Math.sin(a);
  return p => { const q = p.map((x, k) => (x - c[k]) * e[k]), r = q.slice(); r[i] = q[i] * co - q[j] * si; r[j] = q[i] * si + q[j] * co; return r.map((x, k) => x + c[k]); };
}
function formesTriangles(modele, sel, osCouleurs, peintForce, liens) {
  const T = []; T.ilots = []; T.bornes = [];
  const OSC = {corps: '#c9a27a', tete: '#e8743b', bras: '#3b5fb0', jambe: '#3f9d5c', patte: '#3f9d5c', aile: '#8a5ad0', queue: '#c8553d'};
  let tex = -1, rep = 1, il = 0, B = {}, pe = null, ptex = -1, blanc = true, fi = 0, copie = 0;
  const ilot = (k, u0, v0, u1, v1) => { il = k; B[k] = [u0, v0, u1, v1]; if (!copie) { (T.ilots[fi] = T.ilots[fi] || [])[k] = [u1 - u0, v1 - v0]; (T.bornes[fi] = T.bornes[fi] || [])[k] = [u0, v0, u1, v1]; } };
  const tri = (a, b, c, col, uv) => {
    const R = pe && uv ? pe[il] : null;
    if (R && R.length === 4 && R[2] > 0) {
      const q = [], b4 = B[il];
      for (let k = 0; k < 3; k++) for (let e = 0; e < 2; e++) { const lo = b4[e], hi = b4[e + 2];
        const t = hi - lo > 1e-6 ? Math.min(1, Math.max(0, (uv[2 * k + e] - lo) / (hi - lo))) : .5; q.push((R[e] + .5 + t * (R[e + 2] - 1)) / PEINT_N); }
      T.push([a, b, c, blanc ? (fi === sel ? [.8, .9, 1] : [1, 1, 1]) : col, q, ptex, R, fi, copie, il]); return;
    }
    T.push([a, b, c, col, tex >= 0 && uv ? uv.map(x => x * rep) : null, tex]);
  };
  const quad = (a, b, c, d, col, uv) => { tri(a, b, c, col, uv && uv.slice(0, 6)); tri(a, c, d, col, uv && [uv[0], uv[1], uv[4], uv[5], uv[6], uv[7]]); };
  const angles = s => {
    if (liens === undefined || !s.lien) return null;
    const l = liens > 0 ? liens : 1 | 4, r = [];
    for (let i = 0; i < 4; i++) {
      if (s.lien === 'bras' && (l & (1 << i))) r.push(i * Math.PI / 2);
      if (s.lien === 'coin' && (l & (1 << i)) && (l & (1 << ((i + 1) & 3))) && (l & (16 << i))) r.push(i * Math.PI / 2);
    }
    return r;
  };
  modele.forEach((s, i) => {
    const an = angles(s), n0 = T.length;
    if ((an && !an.length) || (animSouffle(s) && i !== sel)) return;
    formeUne(s, i);
    const bouge = animPoint(s);
    if (bouge) for (let k = n0, moitie = s.miroir ? (n0 + T.length) / 2 : T.length; k < T.length; k++) for (let e = 0; e < 3; e++) {
      const p = T[k][e]; if (k < moitie) T[k][e] = bouge(p); else { const q = bouge([-p[0], p[1], p[2]]); T[k][e] = [-q[0], q[1], q[2]]; } }      // la copie du miroir : pareil, en miroir
    if (!an) return;
    const faits = T.splice(n0);       // les triangles de la forme, tournés vers chaque voisin (m4rotY de maths.h)
    for (const a of an) { const c = Math.cos(a), sn = Math.sin(a), R = p => [p[0] * c + p[2] * sn, p[1], -p[0] * sn + p[2] * c];
      for (const t of faits) { const u = t.slice(); u[0] = R(t[0]); u[1] = R(t[1]); u[2] = R(t[2]); T.push(u); } }
  });
  return T;
  function formeUne(s, i) {
    const forme = s.forme || 'sphere', pos = s.pos || [0, 0, 0], taille = s.taille || [.1, .1, .1], rot = s.rot || [0, 0, 0];
    let col = hexRGB(osCouleurs ? OSC[s.os || 'corps'] || '#999999' : s.couleur);
    if (i === sel) col = col.map(v => Math.min(1, v * 0.55 + 0.45));
    tex = s.texture && !osCouleurs && typeof TEX3D !== 'undefined' ? TEX3D.tuile(s.texture) : -1; rep = s.rep > 0 ? s.rep : 1;
    fi = i; pe = !osCouleurs && (s.peinture || peintForce) && Array.isArray(s.ilots) ? s.ilots : null;
    ptex = pe && !peintForce && typeof TEX3D !== 'undefined' ? TEX3D.tuile('peint:' + s.peinture) : -1;
    blanc = !s.teinte;                     // « teinte » : une couleur du joueur (personnages), elle teinte l'image peinte
    const fin = s.detail === 'fin', petit = s.detail === 'petit';
    const lon = petit ? 6 : fin ? 18 : 12, lat = petit ? 4 : fin ? 12 : 8, seg = petit ? 6 : fin ? 15 : 10;
    for (let k = 0; k < (s.miroir ? 2 : 1); k++) {
      const p = pos.slice(), r = rot.slice(); copie = s.copie ? 1 : k;
      if (k) { p[0] = -p[0]; r[1] = -r[1]; r[2] = -r[2]; }
      const m = transfo(p, r, taille), L = axes(m);
      if (forme === 'cone' || forme === 'cylindre') {
        const rb = s.bas ?? 1, rt = s.haut ?? (forme === 'cone' ? 0 : 1), sg = s.seg || seg;   // bas / haut / seg : les meubles 3D
        const tour = Math.PI * (L[0] + L[2]) * Math.max(rb, rt), haut = L[1];
        ilot(1, -rb * L[0], -rb * L[2], rb * L[0], rb * L[2]); ilot(2, -rt * L[0], -rt * L[2], rt * L[0], rt * L[2]); ilot(0, 0, 0, tour, haut);
        for (let j = 0; j < sg; j++) {
          const a0 = 2 * Math.PI * j / sg, a1 = 2 * Math.PI * (j + 1) / sg, u0 = j / sg * tour, u1 = (j + 1) / sg * tour;
          const s0 = Math.sin(a0), c0 = Math.cos(a0), s1 = Math.sin(a1), c1 = Math.cos(a1);
          const b0 = pt(m, [s0 * rb, -.5, c0 * rb]), b1 = pt(m, [s1 * rb, -.5, c1 * rb]);
          const h0 = pt(m, [s0 * rt, .5, c0 * rt]), h1 = pt(m, [s1 * rt, .5, c1 * rt]);
          const cb = pt(m, [0, -.5, 0]), ch = pt(m, [0, .5, 0]);
          il = 0;
          if (rt > 0 && rb > 0) quad(b0, b1, h1, h0, col, [u0, haut, u1, haut, u1, 0, u0, 0]);
          else if (rt > 0) tri(cb, h1, h0, col, [(u0 + u1) / 2, haut, u1, 0, u0, 0]);
          else tri(b0, b1, ch, col, [u0, haut, u1, haut, (u0 + u1) / 2, 0]);
          il = 1; if (rb > 0) tri(cb, b1, b0, col, [0, 0, s1 * rb * L[0], c1 * rb * L[2], s0 * rb * L[0], c0 * rb * L[2]]);
          il = 2; if (rt > 0) tri(ch, h0, h1, col, [0, 0, s0 * rt * L[0], c0 * rt * L[2], s1 * rt * L[0], c1 * rt * L[2]]);
        }
      } else if (forme === 'prisme') {         // toit, tente : arête en haut le long de z (cPrisme de rendu.h)
        const a = pt(m, [-1, -1, 1]), b = pt(m, [1, -1, 1]), h = pt(m, [0, 1, 1]), a2 = pt(m, [-1, -1, -1]), b2 = pt(m, [1, -1, -1]), h2 = pt(m, [0, 1, -1]);
        const X = 2 * L[0], Y = 2 * L[1], Z = 2 * L[2], P = Math.hypot(h[0] - a[0], h[1] - a[1], h[2] - a[2]);
        ilot(0, 0, 0, X, Y); tri(a, b, h, col, [0, Y, X, Y, X / 2, 0]); ilot(1, 0, 0, X, Y); tri(b2, a2, h2, col, [0, Y, X, Y, X / 2, 0]);
        ilot(2, 0, 0, Z, P); quad(a2, a, h, h2, col, [0, P, Z, P, Z, 0, 0, 0]); ilot(3, 0, 0, Z, P); quad(b, b2, h2, h, col, [0, P, Z, P, Z, 0, 0, 0]);
        ilot(4, 0, 0, Z, X); quad(a, a2, b2, b, col, [0, 0, Z, 0, Z, X, 0, X]);
      } else if (forme === 'boite') {
        const q = []; for (let j = 0; j < 8; j++) q.push(pt(m, [j & 1 ? 1 : -1, j & 2 ? 1 : -1, j & 4 ? 1 : -1]));
        const X = 2 * L[0], Y = 2 * L[1], Z = 2 * L[2];
        const qd = (a, b, c, d, uv) => quad(q[a], q[b], q[c], q[d], col, uv);
        ilot(0, 0, 0, X, Y); qd(4, 5, 7, 6, [0, Y, X, Y, X, 0, 0, 0]); ilot(1, 0, 0, X, Y); qd(1, 0, 2, 3, [0, Y, X, Y, X, 0, 0, 0]);
        ilot(2, 0, 0, Z, Y); qd(5, 1, 3, 7, [0, Y, Z, Y, Z, 0, 0, 0]); ilot(3, 0, 0, Z, Y); qd(0, 4, 6, 2, [0, Y, Z, Y, Z, 0, 0, 0]);
        ilot(4, 0, 0, X, Z); qd(6, 7, 3, 2, [0, Z, X, Z, X, 0, 0, 0]); ilot(5, 0, 0, X, Z); qd(0, 1, 5, 4, [0, 0, X, 0, X, Z, 0, Z]);
      } else if (forme === 'tour' && Array.isArray(s.profil) && s.profil.length > 1) {
        const NL = s.seg || lon + 2, pr = s.profil, tour = Math.PI * (L[0] + L[2]) * Math.max(...pr.map(x => x[1]));
        const an = pr.map(([y, rr]) => { const a = []; for (let j = 0; j < NL; j++) a.push(pt(m, [Math.sin(2 * Math.PI * j / NL) * rr, y, Math.cos(2 * Math.PI * j / NL) * rr])); return a; });
        const ys = pr.map(x => x[0]), r0 = pr[0][1], rn = pr[pr.length - 1][1];
        ilot(1, -r0 * L[0], -r0 * L[2], r0 * L[0], r0 * L[2]); ilot(2, -rn * L[0], -rn * L[2], rn * L[0], rn * L[2]);
        ilot(0, 0, (1 - Math.max(...ys)) * L[1], tour, (1 - Math.min(...ys)) * L[1]);
        const plat = (j, rr) => [Math.sin(2 * Math.PI * j / NL) * rr * L[0], Math.cos(2 * Math.PI * j / NL) * rr * L[2]];
        for (let n = 0; n + 1 < an.length; n++) {
          const a = an[n], b = an[n + 1], ra = pr[n][1], rb = pr[n + 1][1], va = (1 - pr[n][0]) * L[1], vb = (1 - pr[n + 1][0]) * L[1]; il = 0;
          for (let j = 0; j < NL; j++) { const jj = (j + 1) % NL, u0 = j / NL * tour, u1 = (j + 1) / NL * tour;
            if (ra > 1e-4) tri(a[j], a[jj], rb > 1e-4 ? b[jj] : b[0], col, [u0, va, u1, va, u1, vb]);
            if (rb > 1e-4) tri(a[j], b[jj], b[j], col, [u0, va, u1, vb, u0, vb]); }
        }
        if (r0 > 1e-4) { const c = pt(m, [0, pr[0][0], 0]); il = 1; for (let j = 0; j < NL; j++) { const jj = (j + 1) % NL; tri(c, an[0][jj], an[0][j], col, [0, 0, ...plat(jj, r0), ...plat(j, r0)]); } }
        const z = pr.length - 1;
        if (rn > 1e-4) { const c = pt(m, [0, pr[z][0], 0]); il = 2; for (let j = 0; j < NL; j++) { const jj = (j + 1) % NL; tri(c, an[z][j], an[z][jj], col, [0, 0, ...plat(j, rn), ...plat(jj, rn)]); } }
      } else {
        const sp = (t, ph) => pt(m, [Math.sin(t) * Math.sin(ph), Math.cos(t), Math.sin(t) * Math.cos(ph)]);
        const sl = s.lat || lat, so = s.seg || lon;      // seg / lat : les sphères des meubles et des décors
        const tour = Math.PI * (L[0] + L[2]), haut = Math.PI * L[1];
        ilot(0, 0, 0, tour, haut);
        for (let j = 0; j < sl; j++) for (let ii = 0; ii < so; ii++) {
          const t0 = Math.PI * j / sl, t1 = Math.PI * (j + 1) / sl, p0 = 2 * Math.PI * ii / so, p1 = 2 * Math.PI * (ii + 1) / so;
          const a = sp(t0, p0), b = sp(t1, p0), d = sp(t1, p1), e = sp(t0, p1);
          const u0 = ii / so * tour, u1 = (ii + 1) / so * tour, v0 = j / sl * haut, v1 = (j + 1) / sl * haut;
          if (j > 0) tri(a, b, e, col, [u0, v0, u0, v1, u1, v0]);
          if (j < sl - 1) tri(b, d, e, col, [u0, v1, u1, v1, u1, v0]);
        }
      }
    }
  }
}

// ---------------------------------------------------------------- les textures des aperçus (comme l'atlas de source/textures.h)
// TEX3D.tuile(nom) donne une case (0 à 255) ; l'image arrive ensuite, et chaque aperçu redessine (TEX3D.abonnes).
// « nom » : une texture de contenu/textures/ ; « glb:<chemin>#<i> » : une image d'un .glb importé (glbTriangles) ;
// « peint:<chemin> » : l'image peinte d'un modèle (256 x 256 : une grande case, 256 + son numéro, comme textures.h).
const TEX3D = {cases: {}, n: 0, images: {}, ver: 0, abonnes: [], liste: [], prise: new Uint8Array(256), vpeint: {},
  tuile(nom) {
    if (!nom) return -1;
    if (!(nom in this.cases)) {
      const P = this.prise;
      if (nom.startsWith('peint:') || nom.startsWith('terrain-')) {      // (un sol extérieur, sols.h : aussi en 256 x 256)
        let g = 63; for (; g >= 0; g--) { const c = (g >> 3) * 32 + (g & 7) * 2; if (!P[c] && !P[c + 1] && !P[c + 16] && !P[c + 17]) break; }
        if (g < 0) return -1;
        const c = (g >> 3) * 32 + (g & 7) * 2; P[c] = P[c + 1] = P[c + 16] = P[c + 17] = 1; this.cases[nom] = 256 + g;
        if (nom.startsWith('terrain-')) { this.charger(nom, '/textures/' + nom + '.png?v=' + (this.dates && this.dates[nom] || Date.now())); return this.cases[nom]; }
        const ch = nom.slice(6); this.charger(nom, '/' + ch + '?v=' + (this.vpeint[ch] || Date.now()));
        return this.cases[nom];
      }
      let c = 0; while (c < 256 && P[c]) c++;
      if (c >= 256) return -1;
      P[c] = 1; this.cases[nom] = c; this.n++;
      if (!nom.startsWith('glb:')) this.charger(nom, '/textures/' + encodeURIComponent(nom) + '.png?v=' + (this.dates && this.dates[nom] || Date.now()));
    }
    return this.cases[nom];
  },
  // l'image peinte d'un modèle, posée tout de suite (une toile ou une image) : les aperçus la montrent sans attendre le NAS
  peinture(ch, im) { const nom = 'peint:' + ch; this.vpeint[ch] = Date.now(); this.tuile(nom); this.images[nom] = im; this.ver++; this.abonnes.forEach(f => f()); },
  charger(nom, src) { const im = new Image(); im.onload = () => { this.images[nom] = im; this.ver++; this.abonnes.forEach(f => f()); }; im.src = src; },
  recharger(nom) { if (nom in this.cases) this.charger(nom, '/textures/' + encodeURIComponent(nom) + '.png?v=' + Date.now()); }
};
// l'atlas d'un contexte WebGL (2048 x 2048, 16 x 16 cases de 128 px), refait quand une image arrive
function apAtlas(gl) {
  if (!gl._atlas) { gl._atlas = gl.createTexture(); gl._atlasVer = -1; gl._cv = document.createElement('canvas'); gl._cv.width = gl._cv.height = 2048; }
  if (gl._atlasVer !== TEX3D.ver) {
    const x = gl._cv.getContext('2d'); x.imageSmoothingEnabled = false; x.fillStyle = '#fff'; x.fillRect(0, 0, 2048, 2048);
    for (const [nom, c] of Object.entries(TEX3D.cases)) { const im = TEX3D.images[nom]; if (!im) continue;
      const g = c >= 256, X = g ? ((c - 256) % 8) * 256 : (c % 16) * 128, Y = g ? ((c - 256) >> 3) * 256 : (c >> 4) * 128, N = g ? 256 : 128;
      x.clearRect(X, Y, N, N); x.drawImage(im, X, Y, N, N); }
    gl.bindTexture(gl.TEXTURE_2D, gl._atlas); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, gl._cv);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    gl._atlasVer = TEX3D.ver;
  }
  return gl._atlas;
}
// le programme des aperçus : couleur × texture, lumière simple ; 12 flottants par sommet (p, n, c, u v case)
function apProgramme(gl, clair) {
  const vs = 'attribute vec3 p; attribute vec3 n; attribute vec3 c; attribute vec3 t; uniform mat4 mvp; varying vec3 vc; varying vec3 vt;' +
             'void main(){ vec3 l = normalize(vec3(0.4, 0.8, 0.6)); float d = max(dot(normalize(n), l), 0.0);' +
             ' vc = c * (0.45 + 0.6 * d); vt = t; gl_Position = mvp * vec4(p, 1.0); }';
  const fs = 'precision highp float; varying vec3 vc; varying vec3 vt; uniform sampler2D atlas;' +
             'void main(){ vec3 c = vc; if (vt.z > -0.5) { float k = floor(vt.z + 0.5); vec2 o; float g;' +
             ' if (k > 255.5) { k -= 256.0; o = vec2(mod(k, 8.0), floor(k / 8.0)) * 256.0; g = 255.0; } else { o = vec2(mod(k, 16.0), floor(k / 16.0)) * 128.0; g = 127.0; }' +
             ' vec4 x = texture2D(atlas, (o + 0.5 + fract(vt.xy) * g) / 2048.0); if (x.a < 0.5) discard; c *= x.rgb; }' +
             ' gl_FragColor = vec4(' + (clair ? 'min(c, 1.0)' : 'c') + ', 1.0); }';
  const sh = (t, s) => { const o = gl.createShader(t); gl.shaderSource(o, s); gl.compileShader(o); return o; };
  const pr = gl.createProgram(); gl.attachShader(pr, sh(gl.VERTEX_SHADER, vs)); gl.attachShader(pr, sh(gl.FRAGMENT_SHADER, fs)); gl.linkProgram(pr);
  return pr;
}
// des triangles (formesTriangles, glbTriangles) → sommets pour apProgramme
function apSommets(T) {
  const v = new Float32Array(T.length * 36); let k = 0;
  for (const [a, b, c, col, uv, tx] of T) {
    const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], w = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
    const n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]];
    [a, b, c].forEach((p, i) => { v.set(p, k); v.set(n, k + 3); v.set(col, k + 6);
      v[k + 9] = uv ? uv[2 * i] : 0; v[k + 10] = uv ? uv[2 * i + 1] : 0; v[k + 11] = uv && tx >= 0 ? tx : -1; k += 12; });
  }
  return v;
}
// le sol d'un aperçu, donné en 9 flottants par sommet (p, n, c) → 12
function apSol(s9) { const v = []; for (let i = 0; i < s9.length; i += 9) v.push(...s9.slice(i, i + 9), 0, 0, -1); return new Float32Array(v); }
// dessiner des sommets (buf, n) avec le programme pr et la matrice mvp
function apDessiner(gl, pr, buf, n, mvp) {
  gl.useProgram(pr); gl.uniformMatrix4fv(gl.getUniformLocation(pr, 'mvp'), false, mvp);
  gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, apAtlas(gl)); gl.uniform1i(gl.getUniformLocation(pr, 'atlas'), 0);
  gl.bindBuffer(gl.ARRAY_BUFFER, buf);
  for (const [nom, k, off] of [['p', 3, 0], ['n', 3, 12], ['c', 3, 24], ['t', 3, 36]]) {
    const l = gl.getAttribLocation(pr, nom); if (l < 0) continue; gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, k, gl.FLOAT, false, 48, off); }
  gl.drawArrays(gl.TRIANGLES, 0, n);
}

// ---------------------------------------------------------------- un .glb (Blender) en triangles, pour les aperçus
// Comme source/modele.h : maillages en triangles, nœuds (matrix ou TRS), COLOR_0, couleur du matériau, baseColorTexture + TEXCOORD_n
// (image dans le .glb). Renvoie les triangles au format de formesTriangles, ou lève une erreur lisible.
function glbTriangles(buf, cle) {
  const dv = new DataView(buf);
  if (buf.byteLength < 20 || dv.getUint32(0, true) !== 0x46546C67 || dv.getUint32(4, true) !== 2) throw new Error('ce n\'est pas un fichier .glb (glTF 2.0 binaire)');
  const lj = dv.getUint32(12, true), doc = JSON.parse(new TextDecoder().decode(new Uint8Array(buf, 20, lj)));
  let bin = null; const b = 20 + lj;
  if (b + 8 <= buf.byteLength && dv.getUint32(b + 4, true) === 0x004E4942) bin = new Uint8Array(buf, b + 8, dv.getUint32(b, true));
  const vue = i => { const v = doc.bufferViews[i]; return {o: (v.byteOffset || 0), l: v.byteLength, pas: v.byteStride || 0}; };
  const acces = i => {
    const a = doc.accessors[i], k = {SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4}[a.type], t = a.componentType;
    const taille = t === 5126 || t === 5125 ? 4 : t === 5123 || t === 5122 ? 2 : 1, v = vue(a.bufferView), pas = v.pas || taille * k;
    const d = new DataView(bin.buffer, bin.byteOffset + v.o + (a.byteOffset || 0)), r = [];
    for (let n = 0; n < a.count; n++) { const e = [];
      for (let c = 0; c < k; c++) { const o = n * pas + c * taille;
        let x = t === 5126 ? d.getFloat32(o, true) : t === 5125 ? d.getUint32(o, true) : t === 5123 ? d.getUint16(o, true) : t === 5122 ? d.getInt16(o, true) : t === 5121 ? d.getUint8(o) : d.getInt8(o);
        if (a.normalized) x = t === 5123 ? x / 65535 : t === 5121 ? x / 255 : t === 5122 ? Math.max(x / 32767, -1) : t === 5120 ? Math.max(x / 127, -1) : x;
        e.push(x); }
      r.push(k === 1 ? e[0] : e); }
    return r;
  };
  if (!bin) throw new Error('le .glb n\'a pas de données binaires');
  const srgb = c => { c = Math.min(1, Math.max(0, c)); return c <= 0.0031308 ? c * 12.92 : 1.055 * Math.pow(c, 1 / 2.4) - 0.055; };
  const images = (doc.images || []).map((im, i) => {
    if (im.bufferView === undefined) return -1;
    const nom = 'glb:' + cle + '#' + i, v = vue(im.bufferView);
    if (!(nom in TEX3D.cases)) { TEX3D.tuile(nom); TEX3D.charger(nom, URL.createObjectURL(new Blob([bin.slice(v.o, v.o + v.l)], {type: im.mimeType || 'image/png'}))); }
    return TEX3D.cases[nom];
  });
  const T = [];
  const prim = (p, m) => {
    if ((p.mode ?? 4) !== 4) return;
    const at = p.attributes, P = acces(at.POSITION), I = p.indices !== undefined ? acces(p.indices) : P.map((_, i) => i);
    const C = at.COLOR_0 !== undefined ? acces(at.COLOR_0) : null, mat = (doc.materials || [])[p.material] || {}, pbr = mat.pbrMetallicRoughness || {};
    const base = pbr.baseColorFactor || [1, 1, 1, 1], bt = pbr.baseColorTexture;
    const tx = bt ? images[(doc.textures || [])[bt.index]?.source] ?? -1 : -1;
    const U = tx >= 0 && at['TEXCOORD_' + (bt.texCoord || 0)] !== undefined ? acces(at['TEXCOORD_' + (bt.texCoord || 0)]) : null;
    for (let i = 0; i + 2 < I.length; i += 3) {
      const id = [I[i], I[i + 1], I[i + 2]], q = id.map(j => pt(m, P[j]));
      const col = [0, 1, 2].map(c => srgb((C ? C[id[0]][c] : 1) * base[c]));
      T.push([q[0], q[1], q[2], col, U ? [U[id[0]][0], U[id[0]][1], U[id[1]][0], U[id[1]][1], U[id[2]][0], U[id[2]][1]] : null, U ? tx : -1]);
    }
  };
  const quat = (q, s, t) => { const [x, y, z, w] = q;
    return [(1 - 2 * (y * y + z * z)) * s[0], 2 * (x * y + z * w) * s[0], 2 * (x * z - y * w) * s[0], 0,
            2 * (x * y - z * w) * s[1], (1 - 2 * (x * x + z * z)) * s[1], 2 * (y * z + x * w) * s[1], 0,
            2 * (x * z + y * w) * s[2], 2 * (y * z - x * w) * s[2], (1 - 2 * (x * x + y * y)) * s[2], 0, t[0], t[1], t[2], 1]; };
  const noeud = (i, parent, prof) => {
    const n = doc.nodes[i]; if (!n || prof > 32) return;
    const m = mmul(parent, n.matrix || quat(n.rotation || [0, 0, 0, 1], n.scale || [1, 1, 1], n.translation || [0, 0, 0]));
    if (n.mesh !== undefined) for (const p of doc.meshes[n.mesh].primitives) prim(p, n.skin !== undefined ? ident() : m);
    for (const c of n.children || []) noeud(c, m, prof + 1);
  };
  const sc = (doc.scenes || [])[doc.scene || 0];
  if (sc) for (const r of sc.nodes || []) noeud(r, ident(), 0); else if (doc.meshes) for (const p of doc.meshes[0].primitives) prim(p, ident());
  if (!T.length) throw new Error('aucun triangle dans ce .glb');
  return T;
}
// les .glb déjà lus (chemin → triangles), pour ne pas les relire à chaque image
const GLB3D = {};
async function glbCharger(chemin) {
  if (!GLB3D[chemin]) GLB3D[chemin] = fetch('/' + chemin + '?v=' + Date.now()).then(r => { if (!r.ok) throw new Error('fichier absent'); return r.arrayBuffer(); }).then(b => glbTriangles(b, chemin));
  return GLB3D[chemin];
}

// ---------------------------------------------------------------- un modèle → .glb pour Blender (bouton « Télécharger pour Blender »)
// parties = [{nom, T, extras}] : un nœud par partie (une forme, le .glb importé…), nommé pour s'y retrouver dans Blender.
// Un matériau par couleur et par texture (baseColorFactor en linéaire, comme le lit source/modele.h ; image PNG DANS le .glb,
// répétée et sans lissage) ; sommets partagés, sans normales (Blender et le jeu les calculent : facettes plates).
// Le fichier se réimporte par « Importer un .glb » (meubles, décors) : glbTriangles() et le jeu lisent ce qu'on écrit ici.
async function glbExporter(parties, nomScene) {
  const lin = c => c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4);
  const nomDeCase = {}; for (const [n, c] of Object.entries(TEX3D.cases)) nomDeCase[c] = n;
  // les images des textures (déjà chargées par les aperçus ; on attend un peu celles qui arrivent)
  const pngs = {}, manque = [];
  const image = async c => {
    if (c in pngs) return pngs[c];
    const nom = nomDeCase[c]; let im = nom && TEX3D.images[nom];
    for (let k = 0; !im && nom && k < 50; k++) { await new Promise(r => setTimeout(r, 100)); im = TEX3D.images[nom]; }
    if (!im) { manque.push(nom || String(c)); return (pngs[c] = null); }
    const cv = document.createElement('canvas'); cv.width = im.naturalWidth || im.width; cv.height = im.naturalHeight || im.height;
    cv.getContext('2d').drawImage(im, 0, 0);
    const b = await new Promise(r => cv.toBlob(r, 'image/png'));
    return (pngs[c] = {octets: new Uint8Array(await b.arrayBuffer()), nom: nom.replace(/^(glb:|peint:)/, '').replace(/[\/#@?]+/g, '-')});
  };
  const doc = {asset: {version: '2.0', generator: 'Animone 3D (page d\'admin)'}, scene: 0, scenes: [{name: nomScene || 'modele', nodes: []}],
               nodes: [], meshes: [], materials: [], accessors: [], bufferViews: [], buffers: [{byteLength: 0}]};
  const morceaux = []; let taille = 0;
  const ajouter = (octets, cible) => {
    while (taille % 4) { morceaux.push(new Uint8Array(1)); taille++; }
    const v = {buffer: 0, byteOffset: taille, byteLength: octets.byteLength}; if (cible) v.target = cible;
    morceaux.push(new Uint8Array(octets.buffer, octets.byteOffset, octets.byteLength)); taille += octets.byteLength;
    doc.bufferViews.push(v); return doc.bufferViews.length - 1;
  };
  const mats = {}, imgs = {};
  const materiau = async (col, tx) => {
    const im = tx >= 0 ? await image(tx) : null, t = im ? tx : -1;
    const hex = '#' + col.map(v => Math.max(0, Math.min(255, Math.round(v * 255))).toString(16).padStart(2, '0')).join('');
    const cle = hex + '|' + t;
    if (cle in mats) return mats[cle];
    const m = {name: (im ? im.nom + ' ' : '') + hex, pbrMetallicRoughness: {baseColorFactor: [...col.map(v => lin(Math.min(1, Math.max(0, v)))), 1], metallicFactor: 0, roughnessFactor: 1}};
    if (im) {
      if (!(t in imgs)) {
        if (!doc.images) { doc.images = []; doc.textures = []; doc.samplers = [{magFilter: 9728, minFilter: 9728, wrapS: 10497, wrapT: 10497}]; }
        doc.images.push({name: im.nom, mimeType: 'image/png', bufferView: ajouter(im.octets)});
        doc.textures.push({sampler: 0, source: doc.images.length - 1}); imgs[t] = doc.textures.length - 1;
      }
      m.pbrMetallicRoughness.baseColorTexture = {index: imgs[t]}; m.alphaMode = 'MASK'; m.alphaCutoff = 0.5;
    }
    doc.materials.push(m); return (mats[cle] = doc.materials.length - 1);
  };
  for (const p of parties) {
    if (!p.T || !p.T.length) continue;
    const groupes = new Map();                  // matériau → triangles
    for (const t of p.T) { const m = await materiau(t[3], t[4] ? t[5] : -1); if (!groupes.has(m)) groupes.set(m, []); groupes.get(m).push(t); }
    const prims = [];
    for (const [m, tris] of groupes) {
        const avecUV = !!doc.materials[m].pbrMetallicRoughness.baseColorTexture, P = [], U = [], I = [], vus = new Map();
        let mn = [1e9, 1e9, 1e9], mx = [-1e9, -1e9, -1e9];
        for (const t of tris) for (let k = 0; k < 3; k++) {
          const q = t[k], u = avecUV ? [t[4][2 * k], t[4][2 * k + 1]] : null;
          const cle = q.map(x => Math.round(x * 1e5)).join(',') + (u ? '|' + u.map(x => Math.round(x * 1e5)).join(',') : '');
          let i = vus.get(cle);
          if (i === undefined) { i = P.length / 3; vus.set(cle, i); P.push(...q); if (u) U.push(...u);
            for (let e = 0; e < 3; e++) { mn[e] = Math.min(mn[e], q[e]); mx[e] = Math.max(mx[e], q[e]); } }
          I.push(i);
        }
        const nv = P.length / 3, grand = nv > 65535;
        const a = {POSITION: doc.accessors.push({bufferView: ajouter(new Float32Array(P), 34962), componentType: 5126, count: nv, type: 'VEC3', min: mn, max: mx}) - 1};
        if (avecUV) a.TEXCOORD_0 = doc.accessors.push({bufferView: ajouter(new Float32Array(U), 34962), componentType: 5126, count: nv, type: 'VEC2'}) - 1;
        const ind = doc.accessors.push({bufferView: ajouter(grand ? new Uint32Array(I) : new Uint16Array(I), 34963), componentType: grand ? 5125 : 5123, count: I.length, type: 'SCALAR'}) - 1;
        prims.push({attributes: a, indices: ind, material: m, mode: 4});
    }
    doc.meshes.push({name: p.nom, primitives: prims});
    const n = {name: p.nom, mesh: doc.meshes.length - 1}; if (p.extras) n.extras = p.extras;
    doc.nodes.push(n); doc.scenes[0].nodes.push(doc.nodes.length - 1);
  }
  if (!doc.nodes.length) throw new Error('Rien à télécharger : le modèle est vide.');
  while (taille % 4) { morceaux.push(new Uint8Array(1)); taille++; }
  doc.buffers[0].byteLength = taille;
  if (!doc.materials.length) delete doc.materials;
  let js = new TextEncoder().encode(JSON.stringify(doc)); const pad = (4 - js.length % 4) % 4;
  if (pad) { const j2 = new Uint8Array(js.length + pad).fill(0x20); j2.set(js); js = j2; }
  const tete = new DataView(new ArrayBuffer(20)); tete.setUint32(0, 0x46546C67, true); tete.setUint32(4, 2, true);
  tete.setUint32(8, 20 + js.length + 8 + taille, true); tete.setUint32(12, js.length, true); tete.setUint32(16, 0x4E4F534A, true);
  const binTete = new DataView(new ArrayBuffer(8)); binTete.setUint32(0, taille, true); binTete.setUint32(4, 0x004E4942, true);
  return {blob: new Blob([tete.buffer, js, binTete.buffer, ...morceaux], {type: 'model/gltf-binary'}), manque};
}
// des formes (et, au besoin, les triangles d'un .glb importé) → un nœud par forme
function glbParties(formes, glbT, prefixe) {
  const P = [];
  if (glbT && glbT.length) P.push({nom: 'modele-importe', T: glbT});
  formes.forEach((f, i) => P.push({nom: (prefixe ? prefixe + ' ' : '') + (i + 1) + ' ' + (f.forme || 'sphere') + (f.os ? ' ' + f.os : ''), T: formesTriangles([f], -1, false), extras: {animone_forme: JSON.stringify(f)}}));
  return P;
}
async function glbTelecharger(fichier, parties) {
  const {blob, manque} = await glbExporter(parties, fichier.replace(/\.glb$/, ''));
  const a = document.createElement('a'); a.href = URL.createObjectURL(blob); a.download = fichier; document.body.appendChild(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 60000);
  return manque.length ? fichier + ' téléchargé, sans ces textures (pas encore chargées) : ' + manque.join(', ') : fichier + ' téléchargé : dans Blender, Fichier → Importer → glTF 2.0.';
}
