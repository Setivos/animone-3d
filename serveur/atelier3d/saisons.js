/* saisons.js : l'onglet « Décor de saison » (idée choisie par steve, 2026-12-22) et l'habillage de la vue 3D des cartes.
   contenu/saisons3d.json, lu par source/saisons3d.h : neige, feuilles mortes, fleurs, guirlandes, avec des dates comme les tenues de saison.
   SAI.pieces(saisons, carte, voulu) : les morceaux (sol, neige, feuillage, parterre, guirlandes, facades) d'une carte ; SAI.habiller… : les mêmes calculs
   que le jeu sur les triangles de carte3d.js (x y z, nx ny nz, r v b, case, u v texture : 15 nombres par sommet), sans les textures. */
'use strict';
const SAI = {HERBE: '.,fhoMOk', CHEMIN: '=:tdzrTeGaS#P'};
SAI.auj = () => { const d = new Date(); return String(d.getMonth() + 1).padStart(2, '0') + '-' + String(d.getDate()).padStart(2, '0'); };
/* le dimanche de Pâques d'une année (paquesJour de carte.h), et les dates d'une saison : « paques » [-10, 1] = ses jours autour de ce dimanche */
SAI.paques = an => { const c = Math.floor(an / 100), n = an % 19, h = (19 * n + c - (c >> 2) - Math.floor((c - Math.floor((c + 8) / 25) + 1) / 3) + 15) % 30, l = (32 + 2 * (c % 4) + 2 * Math.floor(an % 100 / 4) - h - an % 100 % 4) % 7, m = Math.floor((n + 11 * h + 22 * l) / 451), k = h + l - 7 * m + 114;
  return new Date(an, Math.floor(k / 31) - 1, k % 31 + 1); };
SAI.bornes = (s, an) => { if (!Array.isArray(s.paques) || s.paques.length !== 2) return [s.du || '', s.au || ''];
  return s.paques.map(n => { const d = SAI.paques(an || new Date().getFullYear()); d.setDate(d.getDate() + (+n || 0)); return String(d.getMonth() + 1).padStart(2, '0') + '-' + String(d.getDate()).padStart(2, '0'); }); };
SAI.dans = (s, jour) => { const j = jour || SAI.auj(), [a, b] = SAI.bornes(s); return a <= b ? j >= a && j <= b : j >= a || j <= b; };
SAI.ouverte = (s, jour) => s.etat === 'fermee' ? false : s.etat === 'ouverte' ? true : SAI.dans(s, jour);
/* voulu : 'aujourdhui', 'non', un jour « MM-JJ », ou l'id d'une saison (avec celles qui sont ouvertes au milieu de ses dates) */
SAI.pieces = (liste, c, voulu) => {
  if (!voulu || voulu === 'non' || c.interieur || c.saison === 'non') return null;
  const une = liste.find(s => s.id === voulu), jour = /^\d\d-\d\d$/.test(voulu) ? voulu : une ? SAI.bornes(une)[0] : null, P = {};
  for (const s of liste) {
    if (c.saison) { if (s.id !== c.saison) continue; }
    else if (!(s === une || SAI.ouverte(s, jour)) || ((s.regions || []).length && !s.regions.includes(+c.region || 1)) || ((s.ambiances || []).length && !s.ambiances.includes(c.ambiance || 'jour'))) continue;
    for (const k of ['sol', 'neige', 'feuillage', 'parterre', 'guirlandes', 'particules', 'facades', 'feux']) if (!P[k] && s[k]) P[k] = s[k];
    (P.ids = P.ids || []).push(s.id); P.decors = (P.decors || []).concat((s.decors || []).filter(d => d.carte === c._id));
  }
  return Object.keys(P).length ? P : null;
};
const saiMel = (a, b, k) => a.map((v, i) => v + (b[i] - v) * k);
const saiCoul = (l, h) => (l || []).length ? hexRGB(l[Math.min(l.length - 1, Math.floor(h * l.length))]) : null;
SAI.sol = (P, s, col) => { const q = P && P.sol; if (!q) return col; const k = SAI.HERBE.includes(s) ? +q.force || 0 : SAI.CHEMIN.includes(s) ? +q.chemins || 0 : 0; return k ? saiMel(col, hexRGB(q.couleur), k) : col; };
/* les sommets de S depuis n0 (15 nombres chacun) */
SAI.neiger = (S, i, c, k) => { if (k > .5) for (let q = 0; q < 3; q++) S[i + q * 15 + 14] = -1; for (let q = 0; q < 3; q++) for (let e = 0; e < 3; e++) { const j = i + q * 15 + 6 + e; S[j] += (c[e] - S[j]) * k; } };
SAI.haut = (S, i) => { const n = Math.hypot(S[i + 3], S[i + 4], S[i + 5]) || 1; return S[i + 4] / n; };
SAI.decor = (P, S, n0, t, x, y, py) => {
  const F = P.feuillage;
  if (F && !(F.sauf || []).some(e => t.startsWith(e)) && !/^fleurs-|tournesol|touffe/.test(t)) {
    const herbe = /herbes|^ronces$|^fougere$/.test(t), rose = F.fleuris && (t === 'arbre-fleuri' || t === 'cerisier');
    const n = (herbe || hachef(x, y, 141) < (F.part ?? 1)) && saiCoul(herbe ? F.herbes : F.couleurs, hachef(x, y, 142));
    if (n) for (let i = n0; i < S.length; i += 15) { const [r, g, b] = [S[i + 6], S[i + 7], S[i + 8]];
      if (!((g > r * 1.08 && g > b * 1.08) || (rose && r > g * 1.1 && b > g))) continue;
      const k = Math.min(1.18, Math.max(.72, Math.max(r, g, b) / .66)); for (let e = 0; e < 3; e++) S[i + 6 + e] = Math.min(1, S[i + 6 + e] + (n[e] * k - S[i + 6 + e]) * (F.force ?? 1)); }
  }
  const N = P.neige; if (N && +N.arbres && !/feu-de-camp|nenuphar|lotus|fumant/.test(t)) { const c = hexRGB(N.couleur);
    for (let i = n0; i < S.length; i += 45) { const k = Math.min(1, Math.max(0, (SAI.haut(S, i) - .42) / .33)) * N.arbres; if (k > .02 && (S[i + 1] + S[i + 16] + S[i + 31]) / 3 > py + .1) SAI.neiger(S, i, c, k); } }
};
SAI.toit = (P, S, n0, py, tri) => {      // sdToit : les triangles à l'air libre montent, leurs bords descendent
  const N = P.neige; if (!N || !+N.toits) return; const c = hexRGB(N.couleur), V = i => [S[i], S[i + 1], S[i + 2]]; let T = [];
  for (let i = n0; i < S.length; i += 45) if (SAI.haut(S, i) > .35 && (S[i + 1] + S[i + 16] + S[i + 31]) / 3 > py + .2) T.push(i);
  const dessus = (p, a, b, d) => { const f = (u, v) => (v[0] - u[0]) * (p[2] - u[2]) - (v[2] - u[2]) * (p[0] - u[0]), s1 = f(a, b), s2 = f(b, d), s3 = f(d, a), s = s1 + s2 + s3;
    if (!((s1 >= 0 && s2 >= 0 && s3 >= 0) || (s1 <= 0 && s2 <= 0 && s3 <= 0)) || Math.abs(s) < 1e-7) return false; return (s2 * a[1] + s3 * b[1] + s1 * d[1]) / s > p[1] + .12; };
  const G = T.map(i => [V(i), V(i + 15), V(i + 30)]);
  T = T.filter((i, a) => { const g = G[a], m = [0, 1, 2].map(e => (g[0][e] + g[1][e] + g[2][e]) / 3), libre = p => !G.some((q, b) => b !== a && dessus(p, ...q));
    return libre(m) || g.some(s => libre(m.map((v, e) => v * .4 + s[e] * .6))); });      // un grand pan sous une lucarne : enneigé quand même
  const e = (+N.epaisseur || 0) * N.toits;
  if (T.length <= 260 && e > .005) {
    const A = []; for (const i of T) for (let q = 0; q < 3; q++) A.push([V(i + q * 15), V(i + (q + 1) % 3 * 15)]);
    const cle = p => p.map(v => Math.round(v * 100)).join(), vus = new Set(A.map(([a, b]) => cle(a) + '|' + cle(b))), bord = saiMel(c, hexRGB('#a9c4e6'), .3);
    for (const [a, b] of A) if (cle(a) !== cle(b) && !vus.has(cle(b) + '|' + cle(a))) { const h = p => [p[0], p[1] + e, p[2]]; tri(a, b, h(b), bord); tri(a, h(b), h(a), bord); }
    for (const i of T) for (let q = 0; q < 3; q++) S[i + q * 15 + 1] += e;
  }
  for (const i of T) SAI.neiger(S, i, c, +N.toits);
};
/* ce qui pend aux guirlandes des fêtes (sdAccrocher) */
SAI.pendus = {
  citrouilles: (col, ry, i) => { if (i % 3 !== 1) return [{forme: 'sphere', pos: [0, -.13, 0], taille: [.095, .075, .095], couleur: col, seg: 7, lat: 4}, {forme: 'cylindre', pos: [0, -.04, 0], taille: [.02, .05, .02], couleur: '#5f8a3a', seg: 4}];
    const a = ry * Math.PI / 180, d = u => [Math.cos(a) * u, 0, -Math.sin(a) * u];
    return [{forme: 'sphere', pos: [0, -.1, 0], taille: [.055, .055, .05], couleur: '#6a5390', seg: 7, lat: 4}, ...[-1, 1].map(s => ({forme: 'sphere', pos: [d(s * .1)[0], -.085, d(s * .1)[2]], rot: [0, ry, s * 18], taille: [.08, .035, .012], couleur: '#6a5390', seg: 6, lat: 3}))]; },
  oeufs: (col, ry, i) => [{forme: 'sphere', pos: [0, -.13, 0], taille: [.075, .1, .075], couleur: col, seg: 7, lat: 5}, {forme: 'cylindre', pos: [0, -.13, 0], taille: [.0775, .022, .0775], couleur: i & 1 ? '#ffffff' : '#fff6d0', seg: 7}],
  etoiles: (col, ry) => [0, 72, 144, 216, 288].map(t => { const r = t * Math.PI / 180, a = ry * Math.PI / 180, q = Math.sin(r) * .045; return {forme: 'cone', pos: [Math.cos(a) * q, -.12 + Math.cos(r) * .045, -Math.sin(a) * q], rot: [0, ry, -t], taille: [.045, .11, .02], couleur: col, seg: 4}; })
};
/* « facades » (sdFacade) : de petits décors de chaque côté de la porte et un sur le faîte ; rend une liste [nom, matrice] à dessiner */
SAI.hautEn = (S, n0, n1, x, z, max, rien) => { let r = rien;
  for (let i = n0; i < n1; i += 45) { if (SAI.haut(S, i) < .3) continue; const a = [S[i], S[i + 1], S[i + 2]], b = [S[i + 15], S[i + 16], S[i + 17]], d = [S[i + 30], S[i + 31], S[i + 32]], f = (u, v) => (v[0] - u[0]) * (z - u[2]) - (v[2] - u[2]) * (x - u[0]);
    const s1 = f(a, b), s2 = f(b, d), s3 = f(d, a), s = s1 + s2 + s3; if (Math.abs(s) < 1e-7 || !((s1 >= 0 && s2 >= 0 && s3 >= 0) || (s1 <= 0 && s2 <= 0 && s3 <= 0))) continue;
    const y = (s2 * a[1] + s3 * b[1] + s1 * d[1]) / s; if (y < max && y > r) r = y; }
  return r; };
SAI.facade = (P, S, n0, n1, m, p, x, y) => {
  const Q = P.facades, R = []; if (!Q) return R; const l = Q.devant || [], t = Math.min(1.5, Math.max(.2, Q.taille ?? .7)), part = Q.part ?? 1, h = k => hache(x, y, k) >>> 0;
  const poser = (nom, q, haut) => { const o = pt(m, q); R.push([nom, mmul(trans([0, haut - o[1], 0]), mmul(m, mmul(trans(q), ech([t, t, t]))))]); };
  for (let k = 0; k < 2; k++) if (l.length && hachef(x + k, y, 211) < part) { const q = [k ? .92 : -.92, 0, 1.6], o = pt(m, q); poser(l[(h(212) + k) % l.length], q, SAI.hautEn(S, n0, n1, o[0], o[2], p[1] + .35, p[1])); }
  if (Q.toit && hachef(x, y, 213) < (+Q.partToit || 0)) { const sx = h(214) & 1 ? .62 : -.62; let haut = -99, zz = 0;
    for (let i = 0; i < 23; i++) { const z = -1.1 + i * .1, o = pt(m, [sx, 0, z]), g = SAI.hautEn(S, n0, n1, o[0], o[2], 99, -99); if (g > haut + .01) { haut = g; zz = z; } }
    if (haut >= p[1] + 1) poser(Q.toit, [sx, 0, zz], haut - .05); }
  return R;
};
/* les guirlandes (sdFil, sdGuirlandeToit) : poser(formes, position) dessine des formes simples */
SAI.fil = (G, a, b, creux, poser) => {
  const L = Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]); if (L < .3) return;
  const f = G.forme || 'ampoules', n = Math.max(1, Math.round(L / (f === 'lampions' ? .55 : f === 'fanions' ? .23 : f === 'citrouilles' ? .36 : f === 'oeufs' || f === 'etoiles' ? .3 : .21))), nf = creux > .15 ? 1 : Math.max(1, Math.floor(L / 1.1 + .5)), cs = G.couleurs || ['#ffd27a'], ry = Math.atan2(-(b[2] - a[2]), b[0] - a[0]) * 180 / Math.PI;
  for (let i = 0; i < n; i++) { const u = i / n, q = (u * nf) % 1, p = [0, 1, 2].map(e => a[e] + (b[e] - a[e]) * u); p[1] -= creux * 4 * q * (1 - q); const col = cs[Math.floor((i * .618 + .1) % 1 * cs.length)];
    poser(SAI.pendus[f] ? SAI.pendus[f](col, ry, i) : f === 'fanions' ? [{forme: 'cone', pos: [0, -.105, 0], rot: [180, ry, 0], taille: [.1, .21, .012], couleur: col, seg: 4}] : f === 'lampions' ? [{forme: 'sphere', pos: [0, -.15, 0], taille: [.11, .12, .11], couleur: col, seg: 7, lat: 4}]
      : [{forme: 'sphere', pos: [0, -.05, 0], taille: [.055, .065, .055], couleur: col, seg: 5, lat: 3}], p); }
};
SAI.guirlandeToit = (P, S, n0, n1, fiche, m, py, poser) => {
  const G = P.guirlandes; if (!G || !G.toits) return; const g = fiche && fiche.guirlande;
  if (Array.isArray(g) && g.length) { for (const q of typeof g[0] === 'number' ? [g] : g) SAI.fil(G, pt(m, [q[0], q[1], q[2]]), pt(m, q.length > 5 ? q.slice(3, 6) : [q[3], q[1], q[4]]), .09, poser); return; }
  const H = []; for (let i = n0; i < n1; i += 45) if (SAI.haut(S, i) >= .35) for (let q = 0; q < 3; q++) H.push([S[i + q * 15], S[i + q * 15 + 1], S[i + q * 15 + 2]]);
  for (let y = .9; y < 3.2; y += .06) {
    const K = H.filter(q => q[1] >= py + y && q[1] <= py + y + .15); if (!K.length) continue;
    let x0 = Math.min(...K.map(q => q[0])), x1 = Math.max(...K.map(q => q[0])), z0 = Math.min(...K.map(q => q[2])), z1 = Math.max(...K.map(q => q[2])); if (x1 - x0 < 1.7 || z1 - z0 < 1.7) continue;
    const coin = K.filter(q => (q[0] < x0 + .12 || q[0] > x1 - .12) && (q[2] < z0 + .12 || q[2] > z1 - .12)).length, h = py + y + .02; x0 -= .035; z0 -= .035; x1 += .035; z1 += .035;
    if (coin >= 4) { const k = [[x0, h, z1], [x1, h, z1], [x1, h, z0], [x0, h, z0]]; for (const i of [0, 1, 3]) SAI.fil(G, k[i], k[(i + 1) & 3], .09, poser); }
    else for (let i = 0; i < 8; i++) { const q = a => [(x0 + x1) / 2 + Math.sin(a) * ((x1 - x0) / 2 + .03), h, (z0 + z1) / 2 + Math.cos(a) * ((z1 - z0) / 2 + .03)]; SAI.fil(G, q(i * Math.PI / 4), q((i + 1) * Math.PI / 4), .07, poser); }
    return;
  }
};
SAI.sapin = (P, n0, n1, S, t, p, x, y, poser) => {
  const G = P.guirlandes; if (!G || !(t === 'sapin-de-noel' || (t.startsWith('sapin') && hachef(x, y, 143) < (+G.sapins || 0)))) return;
  let H = 0, R = .1; for (let i = n0; i < n1; i += 15) { H = Math.max(H, S[i + 1] - p[1]); if (S[i + 1] > p[1] + .15) R = Math.max(R, Math.hypot(S[i] - p[0], S[i + 2] - p[2])); }
  const n = Math.min(44, Math.max(10, Math.round(H * R * 26))), cs = G.couleurs || ['#ffd27a'];
  for (let i = 0; i < n; i++) { const h = H * (.24 + .64 * i / n), a = i * 2.4 + hachef(x, y, 144) * 6; let r = 0;
    for (let j = n0; j < n1; j += 45) for (let k = 0; k < 3; k++) { const u = j + k * 15, v = j + (k + 1) % 3 * 15, d = S[v + 1] - S[u + 1], f = (p[1] + h - S[u + 1]) / d; if (Math.abs(d) < 1e-4 || f < 0 || f > 1) continue;
      r = Math.max(r, Math.hypot(S[u] + (S[v] - S[u]) * f - p[0], S[u + 2] + (S[v + 2] - S[u + 2]) * f - p[2])); }
    poser([{forme: 'sphere', pos: [0, 0, 0], taille: [.06, .06, .06], couleur: cs[Math.floor((i * .618 + .1) % 1 * cs.length)], seg: 5, lat: 3}], [p[0] + Math.sin(a) * r * .97, p[1] + h, p[2] + Math.cos(a) * r * .97]); }
  poser([{forme: 'sphere', pos: [0, 0, 0], taille: [.12, .12, .06], couleur: '#ffd84a', seg: 6, lat: 4}], [p[0], p[1] + H + .06, p[2]]);
};
/* ce qui est tombé sur une case : de petites taches de la couleur moyenne de la texture (la vraie se voit dans le jeu et dans la page Textures) */
SAI.TACHES = {'feuilles-mortes': ['#e8893a', '#d9603a', '#f0b442'], petales: ['#ffc4d8', '#ffe0ea'], paquerettes: ['#ffffff', '#fff4fa'], 'petites-fleurs': ['#ffd06a', '#ff9f8a']};
SAI.parterre = (P, s, x, y, h, pres, libre, poser) => {
  const q = P.parterre; if (!q) return; const herbe = SAI.HERBE.includes(s), ch = SAI.CHEMIN.includes(s); if (!herbe && !ch) return;
  const d = (+q.densite || 0) * (pres ? 2.2 : q.arbres ? .35 : 1) * (ch ? .5 : 1), L = [];
  if (q.texture && hachef(x, y, 151) < d) { const cs = SAI.TACHES[q.texture] || ['#e0d0c0']; for (let i = 0; i < 6; i++) L.push({forme: 'cylindre', pos: [hachef(x, y, 190 + i) * .8 - .4, .02, hachef(x, y, 200 + i) * .8 - .4], taille: [.075, .006, .05], couleur: cs[i % cs.length], seg: 5}); }
  if (libre && herbe) {
    if (+q.tas && pres && hachef(x, y, 153) < q.tas) { const g = .75 + hachef(x, y, 154) * .5; L.push({forme: 'sphere', pos: [0, 0, 0], taille: [.36 * g, .19 * g, .33 * g], couleur: /feuille/.test(q.tasTexture || '') ? '#d9803a' : q.tasCouleur || '#ffffff', seg: 9, lat: 6}); }
    else if (+q.fleurs && hachef(x, y, 157) < q.fleurs) for (let i = 0; i < 3; i++) L.push({forme: 'sphere', pos: [(hachef(x, y, 160 + i) - .5) * .8, .15, (hachef(x, y, 170 + i) - .5) * .8], taille: [.075, .035, .075], couleur: (q.fleursCouleurs || ['#ffd0e0'])[Math.floor(hachef(x + i, y, 158) * (q.fleursCouleurs || ['']).length)], seg: 6, lat: 3});
  }
  if (L.length) poser(L, [x + .5, h, y + .5]);
};

/* ---------------------------------------------------------------- l'onglet « Décor de saison » */
const SAI_AMB = [['jour', 'Plein air'], ['foret', 'Forêt'], ['brumefer', 'Brumefer'], ['neige', 'Neige'], ['mer', 'Bord de mer'], ['marais', 'Marais'], ['desert', 'Désert'], ['volcan', 'Volcan'], ['nuages', 'Nuages'], ['grotte', 'Grotte'], ['abysses', 'Abysses']];
const SAI_REG = [[1, 'La Vallée'], [2, 'Brumefer'], [3, "L'Archipel"]];
/* les morceaux : clé, titre, aide, valeurs de départ, champs [clé, nom, sorte, aide] */
const SAI_MORCEAUX = [
  ['sol', 'Le sol', "La couleur de l'herbe et des chemins, et une texture posée dessus (la neige).", {couleur: '#ffffff', force: .5, chemins: 0, texture: '', rep: .5},
    [['couleur', 'Couleur', 'couleur'], ['force', "Sur l'herbe", 'part'], ['chemins', 'Sur les chemins', 'part'], ['texture', "Texture de l'herbe", 'texture', "Posée à partir de 50 % sur l'herbe."], ['rep', 'Répétitions par mètre', 'nombre']]],
  ['neige', 'La neige', 'Une couche épaisse sur les toits, et une couche sur tout ce qui regarde vers le haut (arbres, rochers, barrières).', {couleur: '#ffffff', texture: 'neige-douce', toits: 1, arbres: .9, epaisseur: .09},
    [['couleur', 'Couleur', 'couleur'], ['texture', 'Texture', 'texture'], ['toits', 'Sur les toits', 'part'], ['arbres', 'Sur les arbres et objets', 'part'], ['epaisseur', 'Épaisseur sur les toits (m)', 'epaisseur']]],
  ['feuillage', 'Les feuillages', 'Le vert des arbres, des buissons et des hautes herbes change de couleur. Chaque arbre prend une des couleurs.', {couleurs: ['#e8893a'], herbes: [], force: .9, part: 1, fleuris: false, sauf: ['sapin']},
    [['couleurs', 'Couleurs des arbres', 'couleurs'], ['herbes', 'Couleurs des herbes', 'couleurs', 'Vide : elles restent vertes.'], ['force', 'Force', 'part'], ['part', "Part des arbres changés", 'part'], ['fleuris', 'Les arbres roses aussi', 'oui'], ['sauf', 'Sauf', 'mots', 'Le début du nom des décors qui gardent leur couleur.']]],
  ['parterre', 'Par terre', 'Une image transparente posée sur le sol (feuilles, pétales), des tas près des arbres, des fleurs.', {texture: 'feuilles-mortes', couleur: '#ffffff', densite: .3, arbres: true, tas: 0, tasTexture: '', tasCouleur: '#ffffff', fleurs: 0, fleursCouleurs: ['#ffb0cc']},
    [['texture', 'Texture par terre', 'texture', 'Avec un fond transparent.'], ['couleur', 'Teinte', 'couleur'], ['densite', 'Densité', 'part'], ['arbres', 'Surtout sous les arbres', 'oui'], ['tas', 'Tas près des arbres', 'part'], ['tasTexture', 'Texture des tas', 'texture'], ['tasCouleur', 'Teinte des tas', 'couleur'], ['fleurs', 'Fleurs', 'part'], ['fleursCouleurs', 'Couleurs des fleurs', 'couleurs']]],
  ['guirlandes', 'Les guirlandes', 'Au bord des toits, entre les lampadaires proches, et sur les sapins.', {forme: 'ampoules', couleurs: ['#ff6b5e', '#ffd84a', '#7be07a', '#6fc3ff'], toits: true, sapins: .3, couronnes: false, fils: true, clignote: true},
    [['forme', 'Sorte', 'choix:ampoules=Ampoules,lampions=Lampions,fanions=Fanions,citrouilles=Citrouilles et chauves-souris,oeufs=Œufs de Pâques,etoiles=Étoiles'], ['couleurs', 'Couleurs', 'couleurs'], ['toits', 'Au bord des toits', 'oui'], ['fils', 'Entre les lampadaires', 'oui'], ['sapins', 'Sapins décorés', 'part'], ['couronnes', 'Couronnes sur les lampadaires', 'oui'], ['clignote', 'Elles clignotent doucement', 'oui']]],
  ['facades', 'Devant les bâtiments', 'De petits décors posés de chaque côté de la porte de chaque bâtiment, et un sur le toit. Ils viennent de Modèles 3D → Décors.', {devant: ['tas-de-citrouilles'], taille: .7, part: 1, toit: '', partToit: 0},
    [['devant', 'De chaque côté de la porte', 'decors', 'Chaque bâtiment en prend deux de la liste.'], ['taille', 'Taille', 'taille'], ['part', 'Part des places garnies', 'part'], ['toit', 'Sur le toit', 'decor', 'Vide : rien.'], ['partToit', 'Part des toits garnis', 'part']]],
  ['feux', "Les feux d'artifice", "La nuit, quand le ciel est dégagé, au-dessus des toits (visible seulement dans le jeu).", {couleurs: ['#ffd84a', '#ff8fae', '#8fb4ff'], nombre: 3, taille: 1, jour: false},
    [['couleurs', 'Couleurs', 'couleurs'], ['nombre', 'À la fois', 'nombre', 'De 1 à 8.'], ['taille', 'Taille', 'taille'], ['jour', 'Aussi le jour', 'oui']]],
  ['particules', "Dans l'air", 'Ce qui tombe doucement quand il fait beau (visible seulement dans le jeu).', {sorte: 'feuilles', couleurs: ['#e8893a'], nombre: 36},
    [['sorte', 'Sorte', 'choix:feuilles=Feuilles ou pétales,flocons=Petits flocons'], ['couleurs', 'Couleurs', 'couleurs'], ['nombre', 'Combien', 'nombre']]]];
PAGES.saisons = async z => {
  const f = await ouvrir('saisons3d.json'), D = f.donnees; if (!Array.isArray(D.saisons)) D.saisons = [];
  const textures = (await api('textures').catch(() => ({textures: []}))).textures.map(t => t.nom);
  let k = Math.max(0, D.saisons.findIndex(s => SAI.ouverte(s))), carteId = 'bourg-trefle', carte = null, vue = null;
  const ch = () => { changer('saisons3d.json'); if (vue) vue.invalider(); };
  const S = () => D.saisons[k];
  const gauche = el('div'), droite = el('div', {class: 'carte'}), zone = el('div'), quand = el('span', {class: 'aide'});
  async function choisirCarte(id) { carteId = id; const r = await api('atelier/lire', {chemin: 'cartes/' + id + '.json'}); carte = r.donnees; carte._id = id;
    for (const l of ['decor', 'maisons', 'habitants', 'passages', 'entrees']) if (!Array.isArray(carte[l])) carte[l] = []; if (!carte.decors) carte.decors = {};
    if (vue) { vue.invalider(); vue.recentrer(); } }
  const ligne = (nom, champ, aide) => el('div', {class: 'f-ligne'}, el('label', {}, nom), el('div', {}, champ, aide ? el('div', {class: 'f-aide'}, aide) : ''));
  function champ(o, [cle, nom, sorte, aide]) {
    const v = o[cle]; let e;
    if (sorte === 'couleur') e = el('input', {type: 'color', value: v || '#ffffff', oninput: x => { o[cle] = x.target.value; ch(); }});
    else if (sorte === 'part' || sorte === 'epaisseur' || sorte === 'taille') { const max = sorte === 'taille' ? 2 : sorte === 'part' ? 1 : .3, txt = n => sorte !== 'epaisseur' ? Math.round(n * 100) + ' %' : Math.round(n * 100) + ' cm', b = el('b', {style: 'display:inline-block;min-width:4em;text-align:right'}, txt(+v || 0));
      e = el('div', {class: 'outils', style: 'margin:0'}, el('input', {type: 'range', min: 0, max, step: .01, value: +v || 0, oninput: x => { o[cle] = +x.target.value; b.textContent = txt(o[cle]); ch(); }}), b); }
    else if (sorte === 'nombre') e = el('input', {type: 'number', step: 'any', min: 0, value: v ?? 0, style: 'width:6em', oninput: x => { o[cle] = +x.target.value || 0; ch(); }});
    else if (sorte === 'oui') e = el('input', {type: 'checkbox', checked: !!v, onchange: x => { o[cle] = x.target.checked; ch(); }});
    else if (sorte === 'texture') e = el('span', {class: 'outils', style: 'margin:0'}, el('select', {onchange: x => { o[cle] = x.target.value; ch(); fiche(); }}, el('option', {value: ''}, '(aucune)'), ...[...new Set([...textures, ...(v ? [v] : [])])].map(t => el('option', {value: t, selected: t === v}, t))),
      v ? el('img', {src: '/textures/' + encodeURIComponent(v) + '.png?v=' + Date.now(), style: 'width:34px;height:34px;image-rendering:auto;border-radius:.3em;background:#b9cf9a'}) : '', el('a', {class: 'b gris petit', href: '/admin#textures', target: '_blank', title: 'Changer, peindre ou ajouter une texture'}, '🎨'));
    else if (sorte === 'decor') e = el('input', {type: 'text', list: 'dl-decors-s', value: v || '', onchange: x => { o[cle] = x.target.value.trim(); ch(); }});
    else if (sorte === 'decors') { const l = Array.isArray(v) ? v : (o[cle] = []);
      e = el('div', {class: 'outils', style: 'margin:0'}, ...l.map((c, i) => el('span', {style: 'white-space:nowrap'}, el('input', {type: 'text', list: 'dl-decors-s', value: c, style: 'width:11em', onchange: x => { l[i] = x.target.value.trim(); ch(); }}), el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { l.splice(i, 1); ch(); fiche(); }}, '✕'))),
        l.length < 8 ? el('button', {class: 'b gris petit', onclick: () => { l.push(l[l.length - 1] || 'citrouille'); ch(); fiche(); }}, '+') : ''); }
    else if (sorte === 'mots') e = el('input', {type: 'text', value: (v || []).join(', '), onchange: x => { o[cle] = x.target.value.split(',').map(s => s.trim()).filter(Boolean); ch(); }});
    else if (sorte === 'couleurs') { const l = Array.isArray(v) ? v : (o[cle] = []);
      e = el('div', {class: 'outils', style: 'margin:0'}, ...l.map((c, i) => el('span', {style: 'white-space:nowrap'}, el('input', {type: 'color', value: c, oninput: x => { l[i] = x.target.value; ch(); }}), el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { l.splice(i, 1); ch(); fiche(); }}, '✕'))),
        l.length < 12 ? el('button', {class: 'b gris petit', onclick: () => { l.push(l[l.length - 1] || '#ffd27a'); ch(); fiche(); }}, '+') : ''); }
    else e = el('select', {onchange: x => { o[cle] = x.target.value; ch(); }}, ...sorte.slice(6).split(',').map(q => { const [a, b] = q.split('='); return el('option', {value: a, selected: a === v}, b); }));
    return ligne(nom, e, aide);
  }
  const jours = s => { const m = /^(\d\d)-(\d\d)$/.exec(s || ''); return m ? +m[2] + ' ' + CAL_MOIS[+m[1] - 1] : '?'; };
  function liste() {
    gauche.innerHTML = '';
    D.saisons.forEach((s, i) => gauche.append(el('div', {class: 'outils', style: 'margin:.2em 0'},
      el('button', {class: 'b' + (i === k ? '' : ' gris'), style: 'flex:1;text-align:left', onclick: () => { k = i; liste(); fiche(); if (vue) vue.invalider(); }}, s.nom + (SAI.ouverte(s) ? ' ●' : ''), el('div', {style: 'font-size:.8em;font-weight:normal'}, s.etat === 'fermee' ? 'fermée' : s.etat === 'ouverte' ? 'ouverte à la main' : 'du ' + jours(SAI.bornes(s)[0]) + ' au ' + jours(SAI.bornes(s)[1]) + (s.paques ? ' (cette année)' : ''))),
      el('button', {class: 'b gris petit', title: "Passe avant (l'ordre compte)", onclick: () => { if (!i) return; D.saisons.splice(i - 1, 0, D.saisons.splice(i, 1)[0]); k = i - 1; ch(); liste(); fiche(); }}, '↑'))));
    gauche.append(el('p', {class: 'aide'}, '● : en ce moment. Quand deux saisons se chevauchent, chaque morceau vient de la plus haute qui le donne : Noël ajoute ses guirlandes et garde la neige de l\'hiver.'),
      el('button', {class: 'b petit', onclick: () => { const nom = prompt('Nom de la nouvelle saison ou fête (ex. Saint-Valentin) :'); if (!nom) return; const id = versId(nom); if (!id || D.saisons.some(s => s.id === id)) return dire('Ce nom existe déjà ou est vide.', false);
        D.saisons.unshift({id, nom, du: SAI.auj(), au: SAI.auj(), etat: 'fermee', regions: [], ambiances: ['jour'], decors: []}); k = 0; ch(); liste(); fiche(); }}, '+ Nouvelle saison'));
  }
  function fiche() {
    const s = S(); droite.innerHTML = ''; if (!s) return;
    const date = (cle, nom) => { const m = /^(\d\d)-(\d\d)$/.exec(s[cle] || '') || [0, '01', '01'];
      return el('span', {}, nom + ' ', el('select', {onchange: x => { s[cle] = m[1] + '-' + x.target.value; ch(); liste(); fiche(); }}, ...Array.from({length: new Date(2024, +m[1], 0).getDate()}, (_, i) => String(i + 1).padStart(2, '0')).map(j => el('option', {value: j, selected: j === m[2]}, +j))),
        el('select', {onchange: x => { const mo = x.target.value, max = new Date(2024, +mo, 0).getDate(); s[cle] = mo + '-' + String(Math.min(+m[2], max)).padStart(2, '0'); ch(); liste(); fiche(); }}, ...CAL_MOIS.map((n, i) => { const v = String(i + 1).padStart(2, '0'); return el('option', {value: v, selected: v === m[1]}, n); })), ' '); };
    const cases = (cle, l) => el('div', {class: 'outils', style: 'margin:0'}, ...l.map(([v, n]) => el('label', {style: 'white-space:nowrap'}, el('input', {type: 'checkbox', checked: (s[cle] || []).includes(v), onchange: x => { const q = new Set(s[cle] || []); if (x.target.checked) q.add(v); else q.delete(v); s[cle] = [...q]; ch(); }}), ' ' + n)));
    droite.append(el('h2', {}, s.nom), ligne('Nom', el('input', {type: 'text', value: s.nom, maxlength: 39, oninput: x => { s.nom = x.target.value; ch(); liste(); }})),
      ligne('Quand', el('div', {class: 'outils', style: 'margin:0'}, el('select', {onchange: x => { if (x.target.value) s.paques = [-10, 1]; else delete s.paques; ch(); liste(); fiche(); }}, el('option', {value: '', selected: !s.paques}, 'à dates fixes'), el('option', {value: '1', selected: !!s.paques}, 'autour de Pâques')),
        ...(s.paques ? ['de ', ...[0, 1].flatMap(i => [el('input', {type: 'number', min: -60, max: 60, value: s.paques[i], style: 'width:4.5em', onchange: x => { s.paques[i] = Math.round(+x.target.value) || 0; ch(); liste(); fiche(); }}), i ? ' jours' : ' à '])] : [date('du', 'du'), date('au', 'au')])),
        s.paques ? 'Comptés depuis le dimanche de Pâques, qui change chaque année (-10 : dix jours avant). Cette année : du ' + jours(SAI.bornes(s)[0]) + ' au ' + jours(SAI.bornes(s)[1]) + ', dimanche ' + SAI.paques(new Date().getFullYear()).toLocaleDateString('fr', {day: 'numeric', month: 'long'}) + '.' : 'Tous les ans.'),
      ligne('État', el('select', {onchange: x => { s.etat = x.target.value; ch(); liste(); }}, ...[['auto', 'Automatique (ses dates)'], ['ouverte', 'Ouverte tout de suite'], ['fermee', 'Fermée']].map(([v, n]) => el('option', {value: v, selected: v === (s.etat || 'auto')}, n)))),
      ligne('Régions', cases('regions', SAI_REG), 'Rien de coché : partout.'), ligne('Lieux', cases('ambiances', SAI_AMB), 'Rien de coché : partout dehors. Une carte peut aussi choisir sa saison (Cartes → Réglages).'));
    for (const [cle, titre, aide, def, champs] of SAI_MORCEAUX) {
      const o = s[cle], d = el('details', {open: !!o}, el('summary', {style: 'cursor:pointer;font-weight:bold;margin:.6em 0 .2em'}, titre + (o ? '' : ' (non)')), el('p', {class: 'aide'}, aide));
      if (!o) d.append(el('button', {class: 'b petit', onclick: () => { s[cle] = copie(def); ch(); fiche(); }}, 'Ajouter'));
      else d.append(...champs.map(c => champ(o, c)), el('button', {class: 'b gris petit', onclick: () => { delete s[cle]; ch(); fiche(); }}, 'Enlever ce morceau'));
      droite.append(d);
    }
    const l = s.decors = s.decors || [], dd = el('details', {open: l.length > 0}, el('summary', {style: 'cursor:pointer;font-weight:bold;margin:.6em 0 .2em'}, 'Décors posés pendant cette saison (' + l.length + ')'),
      el('p', {class: 'aide'}, 'Seulement sur une case libre. On peut aussi poser un décor dans l\'onglet Cartes et choisir sa saison dans sa fiche. Leurs modèles : Modèles 3D → Décors.'));
    l.forEach((q, i) => dd.append(el('div', {class: 'outils', style: 'margin:.2em 0'}, el('input', {type: 'text', list: 'dl-cartes', value: q.carte || '', style: 'width:9em', onchange: x => { q.carte = x.target.value; ch(); }}), el('input', {type: 'text', list: 'dl-decors-s', value: q.type || '', style: 'width:10em', onchange: x => { q.type = x.target.value; ch(); }}),
      'x', el('input', {type: 'number', min: 0, value: q.x, style: 'width:4em', oninput: x => { q.x = +x.target.value; ch(); }}), 'y', el('input', {type: 'number', min: 0, value: q.y, style: 'width:4em', oninput: x => { q.y = +x.target.value; ch(); }}), el('button', {class: 'b gris petit', onclick: () => { l.splice(i, 1); ch(); fiche(); }}, '✕'))));
    dd.append(el('button', {class: 'b petit', onclick: () => { l.push({carte: carteId, x: 1, y: 1, type: 'tas-de-feuilles'}); ch(); fiche(); }}, '+ Un décor'));
    droite.append(dd, el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => { if (!confirm('Enlever « ' + s.nom + ' » ?')) return; D.saisons.splice(k, 1); k = 0; ch(); liste(); fiche(); }}, 'Enlever cette saison')));
  }
  avantEnregistrer = () => { for (const s of D.saisons) { if (s.paques && s.paques[0] > s.paques[1]) return 'Les jours autour de Pâques de « ' + s.nom + ' » sont à l\'envers.';
    for (const c of ['du', 'au']) if (!/^(0[1-9]|1[0-2])-(0[1-9]|[12]\d|3[01])$/.test(s[c] || '')) return 'Date invalide pour « ' + s.nom + ' ».'; if (!String(s.nom).trim()) return 'Une saison n\'a pas de nom.';
    const q = (s.decors || []).find(d => !IDX.cartes.some(c => c.id === d.carte)); if (q) return 'Carte inconnue pour un décor de « ' + s.nom + ' » : ' + q.carte; } return ''; };
  let d = $('dl-decors-s'); if (!d) { d = el('datalist', {id: 'dl-decors-s'}); document.body.append(d); } d.innerHTML = (IDX.decors || []).map(x => `<option value="${esc(x)}">`).join('');
  z.append(el('h2', {class: 'titre'}, 'Décor de saison'),
    el('p', {class: 'aide'}, 'Neige, feuilles mortes, fleurs, guirlandes : les cartes s\'habillent toutes seules à leurs dates, sans changer les modèles. « Enregistrer » garde un brouillon, « Publier » l\'envoie aux joueurs. Un joueur peut le couper dans les options du jeu.'),
    el('div', {class: 'outils'}, 'Aperçu sur ', el('select', {onchange: e => choisirCarte(e.target.value).catch(x => dire(x.message, false))}, ...IDX.cartes.filter(c => !c.interieur).map(c => el('option', {value: c.id, selected: c.id === carteId}, c.nom || c.id))),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions('saisons3d.json', () => onglet('saisons'))}, 'Versions'), el('a', {class: 'b gris petit', href: '/admin#textures', target: '_blank'}, '🎨 Textures'), quand, el('span', {class: 'aide'}, 'glisser : tourner · Maj + glisser : déplacer · molette : zoomer')),
    el('div', {class: 'saisons-3'}, gauche, zone, droite));
  await Promise.all([formes3dCharger(), choisirCarte(carteId)]);
  liste(); fiche();
  vue = carte3d(zone, {carte: () => carte, choix: () => null, sol: s => (SOLS.find(q => q[0] === s) || [0, 0, '#7cc24f'])[2], look: null, saison: () => ({liste: D.saisons, voulu: S() ? S().id : 'non'})});
  if (vue) { let bas = null; vue.recentrer(); vue.V.dist *= .8; vue.V.pitch = .7;
    vue.cv.onpointerdown = e => { bas = {x: e.clientX, y: e.clientY, yaw: vue.V.yaw, pitch: vue.V.pitch, c: vue.V.cible.slice(), pan: e.shiftKey || e.button === 1}; vue.cv.setPointerCapture(e.pointerId); };
    vue.cv.onpointermove = e => { if (bas) vue.camGlisser(e, bas); }; vue.cv.onpointerup = () => { bas = null; }; }
};
