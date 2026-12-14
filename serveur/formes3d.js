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
