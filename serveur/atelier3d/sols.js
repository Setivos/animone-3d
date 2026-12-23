/* sols.js — les sols extérieurs (steve, 2026-12-23 : « refais les sols extérieurs avec des textures ») : contenu/sols3d.json, lu par source/sols.h.
   SOLS3D refait les mêmes calculs que le jeu pour la vue 3D des cartes (carte3d.js) : garder les deux pareils.
   PAGES.sols : une vignette par sol, sa fiche (image, taille, couleur, bords), et une vraie carte en 3D qui montre chaque changement. */
'use strict';
const SOLS3D = {
  POUSSE: 11, HERBE: '.,fhoMOk', _moy: {},
  ver() { return Object.keys(TEX3D.images).filter(n => n.startsWith('terrain-')).length; },
  /* la couleur moyenne d'une image de sol (null : pas encore arrivée) */
  moyenne(nom) {
    const im = TEX3D.images[nom]; if (!im) return null;
    const m = this._moy[nom]; if (m && m.im === im) return m.c;
    const cv = document.createElement('canvas'); cv.width = cv.height = 32; const x = cv.getContext('2d'); x.imageSmoothingQuality = 'high'; x.drawImage(im, 0, 0, 32, 32);
    const d = x.getImageData(0, 0, 32, 32).data, c = [0, 0, 0]; for (let i = 0; i < d.length; i += 4) for (let k = 0; k < 3; k++) c[k] += d[i + k] / 255 / 1024;
    this._moy[nom] = {im, c}; return c;
  },
  metres: v => Math.max(1, Math.min(12, Math.floor((v === undefined ? 3 : +v || 0) + .5))),
  /* 2 ou 3 ronds par mètre (solFeston) : [[u, p], …] */
  feston(x, y, g) {
    const U = [0, .16, .5, .84], R = [0, .8, 1, .8], n = 2 + (hache(x, y, 81 + g) & 1), l = []; let a = 0;
    for (let i = 0; i < n; i++) {
      const b = i === n - 1 ? 1 : (i + 1 + (hachef(x * 5 + i, y, 91 + g) - .5) * .4) / n, r = .62 + .38 * hachef(x, y * 5 + i, 101 + g);
      for (let q = 0; q < 4; q++) l.push([a + (b - a) * U[q], q ? .34 + (r - .34) * R[q] : .34]);
      a = b;
    }
    l.push([1, .34]); return l;
  },
  /* D = {L, H, sol(x, y), niv(x, y), P (saison), cj (sols3d.json), coul(s) (couleur sans image), point(p, n, couleur, u, v, case)} */
  dessin(D) {
    const S3 = this, cj = D.cj, bords = cj.bords || {}, tal = cj.talus || {}, nk = (cj.nuances === undefined ? .5 : +cj.nuances) * .16, T = {}, Q = {};
    const val = (o, k, d) => typeof o[k] === 'number' ? o[k] : d, larg = val(bords, 'largeur', 1) * .26, ombre = Math.max(0, Math.min(.9, val(bords, 'ombre', .3))), ret = val(tal, 'retombe', 1);
    const sT = s => { if (T[s]) return T[s];
      const f = Object.values(cj.sols || {}).find(x => x && String(x.lettres || '').includes(s)); if (!f) return T[s] = {nom: '', metres: 1, niveau: 0, mur: '', murM: 1};
      return T[s] = {nom: f.texture || '', metres: S3.metres(f.metres), niveau: +f.niveau || 0, couleur: f.couleur, mur: f.mur || tal.texture || '', murM: S3.metres(f.mur ? f.metres : tal.metres)}; };
    const sD = s => { if (Q[s]) return Q[s];
      const t = sT(s), q = D.P && D.P.sol, moy = t.nom && S3.moyenne(t.nom), base = t.nom ? (/^#/.test(t.couleur || '') ? hexRGB(t.couleur) : moy) : D.coul(s), d = {tuile: t.nom ? TEX3D.tuile(t.nom) : -1, metres: t.metres, teinte: [1, 1, 1]};
      const voulu = base && D.P ? SAI.sol(D.P, s, base) : base; let nom = t.nom;
      if (q && q.texture && +q.force >= .5 && S3.HERBE.includes(s)) { nom = q.texture; d.tuile = TEX3D.tuile(nom); d.metres = S3.metres(1 / Math.max(.05, +q.rep || .5)); }
      const m = nom && S3.moyenne(nom); if (!nom) d.teinte = voulu; else if (m && voulu) d.teinte = voulu.map((v, i) => Math.min(3, v / Math.max(.04, m[i])));
      return Q[s] = d; };
    const nuance = (x, z) => 1 + nk * .5 * (Math.sin(x * .55 + 1.3 * Math.sin(z * .31)) + Math.sin(z * .47 + 1.7 * Math.sin(x * .23) + 2));
    const point = (d, x, y, p, k) => { const q = k * nuance(p[0], p[2]); D.point(p, [0, 1, 0], d.teinte.map(v => v * q), (x % d.metres + p[0] - x) / d.metres, (y % d.metres + p[2] - y) / d.metres, d.tuile); };
    const tri = (d, x, y, a, b, e, ka, kb, ke) => { const u = [b[0] - a[0], b[2] - a[2]], w = [e[0] - a[0], e[2] - a[2]]; if (u[1] * w[0] - u[0] * w[1] < 0) { [b, e] = [e, b]; [kb, ke] = [ke, kb]; } point(d, x, y, a, ka); point(d, x, y, b, kb); point(d, x, y, e, ke); };
    const pousse = (x, y, nx, ny) => { if (nx < 0 || ny < 0 || nx >= D.L || ny >= D.H || D.niv(nx, ny) !== D.niv(x, y)) return 0; const a = sT(D.sol(x, y)).niveau; return a > 0 && sT(D.sol(nx, ny)).niveau > a; };
    return {
      carre(x, y, h, s) { const d = sD(s), a = [x, h, y + 1], b = [x + 1, h, y + 1], e = [x + 1, h, y], f = [x, h, y]; tri(d, x, y, a, b, e, 1, 1, 1); tri(d, x, y, a, e, f, 1, 1, 1); },
      jointures(x, y) {
        const nv = sT(D.sol(x, y)).niveau; if (nv <= 0 || larg <= .01) return;
        const h = D.h(x, y), ici = sD(D.sol(x, y)), om = ombre > 0 && nv < S3.POUSSE, hb = h + .005;
        [[1, 0], [-1, 0], [0, 1], [0, -1]].forEach(([dx, dy], k) => {
          const nx = x + dx, ny = y + dy; if (!pousse(x, y, nx, ny)) return;
          const s = D.sol(nx, ny), d = sD(s), hh = h + .009 + sT(s).niveau * .0004, ox = dx > 0 ? x + 1 : x, oz = dy > 0 ? y + 1 : y, tx = dy ? 1 : 0, tz = dx ? 1 : 0, ix = -dx, iz = -dy, f = S3.feston(x, y, k), sf = (i, q, yy) => [ox + tx * f[i][0] + ix * q, yy, oz + tz * f[i][0] + iz * q]; let av = null;
          for (let l = 0; l + 4 < f.length; l += 4) { const o = sf(l, -.03, hh); let a = sf(l, f[l][1] * larg, hh);
            for (let q = 1; q <= 5; q++) { const i = l + Math.min(q, 4), b = sf(i, q < 5 ? f[i][1] * larg : -.03, hh); tri(d, x, y, o, a, b, 1, 1.04, q < 5 ? 1.04 : 1); a = b; } }
          if (om) for (let i = 0; i < f.length; i += i && i < f.length - 2 ? 2 : 1) { const a = sf(i, f[0][1] * larg, hb), b = sf(i, f[i][1] * larg + .12, hb);
            if (av) { tri(ici, x, y, av[0], a, b, 1 - ombre, 1 - ombre, 1); tri(ici, x, y, av[0], b, av[1], 1 - ombre, 1, 1); } av = [a, b]; }
        });
        for (let k = 0; k < 4; k++) {
          const sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1; if (!pousse(x, y, x + sx, y + sy) || pousse(x, y, x + sx, y) || pousse(x, y, x, y + sy)) continue;
          const s = D.sol(x + sx, y + sy), d = sD(s), cx = sx > 0 ? x + 1 : x, cz = sy > 0 ? y + 1 : y, r = larg * (.6 + hachef(x, y, 85 + k) * .3), hh = h + .009 + sT(s).niveau * .0004, O = [cx, hh, cz]; let a = null, a2 = null;
          for (let i = 0; i <= 3; i++) { const t = i * Math.PI / 6, ca = Math.cos(t) * sx, sa = Math.sin(t) * sy, b = [cx - ca * r, hh, cz - sa * r], b2 = [cx - ca * (r + .1), hb, cz - sa * (r + .1)];
            if (a) { tri(d, x, y, O, a, b, 1, 1.04, 1.04); if (om) { const e = [a[0], hb, a[2]], f = [b[0], hb, b[2]]; tri(ici, x, y, e, f, b2, 1 - ombre, 1 - ombre, 1); tri(ici, x, y, e, b2, a2, 1 - ombre, 1, 1); } }
            a = b; a2 = b2; }
        }
      },
      talus(x, y, k, h, nh) {
        const s = D.sol(x, y), t = sT(s), haut = sD(s), AX = [1, 0, 0, 1][k], AZ = [1, 0, 1, 0][k], TX = [0, 0, 1, -1][k], TZ = [-1, 1, 0, 0][k], n = [[1, 0, 0], [-1, 0, 0], [0, 0, 1], [0, 0, -1]][k];
        const mur = t.mur && t.mur === t.nom ? haut : {tuile: t.mur ? TEX3D.tuile(t.mur) : -1, metres: t.murM, teinte: t.mur ? [1, 1, 1] : hexRGB('#8a5a34')}, dh = h - nh;
        const vx = k === 0 ? x + 1 : k === 1 ? x - 1 : x, vy = k === 2 ? y + 1 : k === 3 ? y - 1 : y, pend = t.niveau >= S3.POUSSE && ret > 0 && vx >= 0 && vy >= 0 && vx < D.L && vy < D.H, lev = pend ? h : Math.max(h - .08, nh);
        const mp = (d, u, yy, dec, kk) => { const q = [x + AX + TX * u + n[0] * dec, yy, y + AZ + TZ * u + n[2] * dec], c = kk * nuance(q[0], q[2]), w = TX ? q[0] - x : q[2] - y;
          D.point(q, n, d.teinte.map(v => v * c), ((TX ? x : y) % d.metres + w) / d.metres, (h - yy) / Math.max(d.metres, dh), d.tuile); };
        const mq = (d, u0, u1, ya0, ya1, yb0, yb1, dec, kb, kh) => { mp(d, u0, ya0, dec, kb); mp(d, u1, ya1, dec, kb); mp(d, u1, yb1, dec, kh); mp(d, u0, ya0, dec, kb); mp(d, u1, yb1, dec, kh); mp(d, u0, yb0, dec, kh); };
        mq(mur, 0, 1, nh, nh, lev, lev, 0, .82, 1); if (lev < h) mq(haut, 0, 1, lev, lev, h, h, 0, .86, .86);
        if (pend) { const f = S3.feston(x, y, k + 4), l = Math.min(ret * .2, dh * .75); for (let i = 1; i < f.length; i++) mq(haut, f[i - 1][0], f[i][0], h - f[i - 1][1] * l, h - f[i][1] * l, h + .001, h + .001, .014, .84, .98); }
      },
    };
  },
};

// ---------------------------------------------------------------- la page
const CHAMPS_SOLS = {
  nuances: {n: 'Grandes nuances', a: 'Des plages un peu plus claires ou plus sombres, pour que l\'image ne se voie pas se répéter. 0 = aucune.', min: 0, max: 1, pas: 0.05},
  bords: {n: 'Les bords entre deux sols'}, talus: {n: 'Les talus (côtés des marches et des falaises)'},
  largeur: {n: 'Largeur des festons', a: '0 = un bord tout droit, 1 = normal.', min: 0, max: 2, pas: 0.05}, ombre: {n: 'Petite ombre sous les festons', min: 0, max: 0.9, pas: 0.05},
  retombe: {n: 'L\'herbe et la neige retombent', a: '0 = pas du tout, 1 = normal.', min: 0, max: 2, pas: 0.05},
  texture: {n: 'Image', texture: 1}, metres: {n: 'Taille de l\'image', a: 'Combien de mètres (de cases) elle couvre avant de recommencer.', u: 'mètres', min: 1, max: 12, pas: 1},
  couleur: {n: 'Couleur', auto: 'les couleurs de l\'image', a: 'Une couleur choisie teinte l\'image, sans changer son dessin.'},
  niveau: {n: 'Niveau', a: 'Entre deux sols, celui du plus haut niveau déborde sur l\'autre. 0 : bord net. 11 et plus : il retombe aussi sur les talus (herbes, mousses, neige).', min: 0, max: 20, pas: 1},
  mur: {n: 'Image de ses côtés', texture: 1, a: 'Vide : celle des talus.'}, brille: {n: 'Brille', a: 'La lave, le néon : 0 = pas du tout.', min: 0, max: 0.95, pas: 0.05},
  lettres: {n: 'Lettre sur les cartes', a: 'Un sol par lettre : celle de l\'éditeur de cartes.'}, sols: {cache: 1},
};
/* une image de l'ordinateur → 256 x 256, les bords fondus pour qu'elle se répète sans couture */
async function solImage(fichier, fondre) {
  const im = await new Promise((ok, ko) => { const i = new Image(); i.onload = () => ok(i); i.onerror = () => ko(new Error('Image illisible.')); i.src = URL.createObjectURL(fichier); });
  const N = 256, M = fondre ? 40 : 0, W = N + M, cv = document.createElement('canvas'); cv.width = cv.height = W; const x = cv.getContext('2d', {willReadFrequently: true}), c = Math.min(im.width, im.height);
  x.imageSmoothingQuality = 'high'; x.drawImage(im, (im.width - c) / 2, (im.height - c) / 2, c, c, 0, 0, W, W);
  const s = x.getImageData(0, 0, W, W).data, d = new ImageData(N, N), lis = (a, b, k) => s[(b * W + a) * 4 + k];
  for (let b = 0; b < N; b++) for (let a = 0; a < N; a++) for (let k = 0; k < 4; k++) {
    const u = a < M ? 1 - a / M : 0, v = b < M ? 1 - b / M : 0;      // le début est fondu avec ce qui suit la fin
    d.data[(b * N + a) * 4 + k] = k === 3 ? 255 : (lis(a, b, k) * (1 - u) + (u ? lis(a + N, b, k) * u : 0)) * (1 - v) + (v ? (lis(a, b + N, k) * (1 - u) + (u ? lis(a + N, b + N, k) * u : 0)) * v : 0);
  }
  cv.width = cv.height = N; cv.getContext('2d').putImageData(d, 0, 0); return new Promise(ok => cv.toBlob(ok, 'image/png'));
}
PAGES.sols = async z => {
  const F = 'sols3d.json', f = await ouvrir(F), D = f.donnees; await formes3dCharger(); FORMES3D.sols = D;
  const lireTex = async () => { const l = (await api('textures', {})).textures; TEX3D.dates = Object.fromEntries(l.map(t => [t.nom, t.date]));
    let d = $('dl-textures'); if (!d) { d = el('datalist', {id: 'dl-textures'}); document.body.append(d); } d.innerHTML = l.map(t => `<option value="${esc(t.nom)}">`).join(''); return l; };
  try { await lireTex(); } catch (e) { /* on peut écrire le nom */ }
  const noms = Object.keys(D.sols || {}); let choisi = noms[0], carte = null, vue = null;
  const dehors = (IDX.cartes || []).filter(c => !c.interieur), zone = el('div', {}), grille = el('div', {style: 'display:grid;grid-template-columns:repeat(auto-fill,minmax(92px,1fr));gap:.5em'}), fiche = el('div', {class: 'carte'});
  const sel = el('select', {onchange: e => voir(e.target.value).catch(x => dire(x.message))}, ...dehors.map(c => el('option', {value: c.id, selected: c.id === 'bourg-trefle' || null}, c.nom || c.id)));
  async function voir(id) {
    carte = (await api('atelier/lire', {chemin: 'cartes/' + id + '.json'})).donnees;
    for (const k of ['decor', 'maisons', 'habitants', 'passages', 'entrees']) if (!Array.isArray(carte[k])) carte[k] = [];
    if (!carte.decors) carte.decors = {};
    if (vue) { vue.invalider(); vue.recentrer(); return; }
    vue = carte3d(zone, {carte: () => carte, id: () => sel.value, choix: () => null, sol: s => SOLC[s] || '#7cc24f'}); if (!vue) return;
    let bas = null;
    vue.cv.onpointerdown = e => { bas = {x: e.clientX, y: e.clientY, yaw: vue.V.yaw, pitch: vue.V.pitch, c: vue.V.cible.slice(), pan: e.button === 2 || e.shiftKey}; vue.cv.setPointerCapture(e.pointerId); };
    vue.cv.onpointermove = e => { if (bas) vue.camGlisser(e, bas); }; vue.cv.onpointerup = () => { bas = null; };
    vue.recentrer();
  }
  const src = n => '/textures/' + encodeURIComponent(n || '') + '.png?v=' + ((TEX3D.dates || {})[n] || '');
  const change = () => { changer(F); vignettes(); if (vue) vue.invalider(); };
  function vignettes() {
    grille.innerHTML = '';
    for (const n of noms) grille.append(el('button', {class: 'b gris', 'data-sol': n, style: 'display:flex;flex-direction:column;align-items:center;gap:.3em;padding:.4em;font-size:.8em;white-space:normal' + (n === choisi ? ';outline:3px solid var(--accent, #e88a4a)' : ''), onclick: () => { choisi = n; vignettes(); ficheDessiner(); }},
      el('img', {src: src(D.sols[n].texture), alt: '', style: 'width:72px;height:72px;border-radius:.6em;object-fit:cover'}), n));
  }
  function ficheDessiner() {
    const s = D.sols[choisi]; fiche.innerHTML = ''; if (!s) return;
    for (const [k, v] of [['mur', ''], ['brille', 0], ['couleur', '']]) if (s[k] === undefined) s[k] = v;
    const fondre = el('input', {type: 'checkbox', checked: true}), fich = el('input', {type: 'file', accept: 'image/*', style: 'display:none', onchange: async e => {
      const g = e.target.files[0]; e.target.value = ''; if (!g) return;
      try {
        const base = 'terrain-' + (g.name.replace(/\.[^.]*$/, '').toLowerCase().normalize('NFD').replace(/[^a-z0-9]+/g, '-').replace(/^terrain-|^-+|-+$/g, '').slice(0, 24) || 'image'); let nom = base;
        for (let i = 2; nom in (TEX3D.dates || {}); i++) nom = base + '-' + i;      // jamais par-dessus une autre image
        const b = await solImage(g, fondre.checked); const q = await fetch('/api/admin/envoyer?chemin=' + encodeURIComponent('textures/' + nom + '.png'), {method: 'POST', credentials: 'same-origin', body: await b.arrayBuffer()});
        if (!q.ok) throw new Error('L\'image n\'a pas pu être envoyée (' + q.status + ').'); await lireTex();
        s.texture = nom; ficheDessiner(); change(); dire('Image « ' + nom + ' » ajoutée. Pense à enregistrer.', true);
      } catch (x) { dire(x.message); } }});
    const ctx = {champs: CHAMPS_SOLS, json: false, change, redessiner: ficheDessiner};
    fiche.append(el('h2', {}, choisi.charAt(0).toUpperCase() + choisi.slice(1)),
      el('div', {class: 'outils'}, el('button', {class: 'b petit', onclick: () => fich.click()}, '📷 Mettre mon image'), fich, el('label', {class: 'f-case'}, fondre, el('span', {}, 'fondre ses bords (pas de couture)')),
        el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🖌 Peindre l\'image (Modèles 3D → Textures)')), objet(s, ctx, 1, true));
  }
  z.append(el('h2', {class: 'titre'}, '🌱 Sols extérieurs'), el('p', {class: 'aide'}, 'L\'image de chaque sol des cartes : herbe, chemins, terre, sable, neige, pavés… La même en combat. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('sols'))}, 'Versions')),
    el('div', {class: 'carte'}, el('div', {class: 'outils'}, el('b', {}, 'Voir sur : '), sel, el('span', {class: 'aide'}, 'Glisser : tourner · Maj + glisser : déplacer · molette : zoomer.')), zone),
    el('div', {class: 'carte'}, el('h2', {}, 'Choisir un sol'), grille), fiche);
  const zg = el('div', {class: 'carte'}), ctxG = {champs: CHAMPS_SOLS, json: false, change, redessiner: () => {}}; zg.append(el('h2', {}, 'Pour tous les sols'), objet(D, ctxG, 0)); z.append(zg);
  vignettes(); ficheDessiner(); if (dehors.length) await voir(sel.value);
};
