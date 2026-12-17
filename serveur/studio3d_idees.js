// Le Studio IA, « Inventer un décor » (studio3d.js) : un décor tiré au hasard = une ambiance (ST_AMB : couleurs) x une sorte
// (ST_SORTES : les formes simples, comme contenu/decors3d.json) x des petits plus (ST_PLUS). La même graine redonne le même décor.
'use strict';
function stHasard(graine) {
  let a = graine >>> 0;
  const f = () => { a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  f.entre = (x, y) => x + f() * (y - x); f.ent = (x, y) => Math.floor(f.entre(x, y + 1)); f.un = l => l[Math.floor(f() * l.length)];
  return f;
}
// fr : un complément, pour ne pas avoir d'accord à faire avec la sorte (« Arbre des neiges »)
const ST_AMB = {
  foret: {fr: 'de la forêt', en: 'forest', bois: '#7a4a26', feuille: ['#5aa83c', '#4c9a34', '#7cc250'], pierre: ['#9a958c', '#7f7a72'], accent: ['#e8555a', '#f7d04a'], lum: '#ffe48a'},
  desert: {fr: 'du désert', en: 'desert', bois: '#a0703c', feuille: ['#8aa04a', '#a3b45c'], pierre: ['#dcb678', '#c79a5c'], accent: ['#d2603a', '#3fa8a0'], lum: '#ffc860'},
  neige: {fr: 'des neiges', en: 'snowy', bois: '#6a5040', feuille: ['#e9f4fb', '#b9dcea', '#4f8a78'], pierre: ['#c8d6e2', '#9fb4c8'], accent: ['#5aa8e8', '#d8484a'], lum: '#bfeaff'},
  lave: {fr: 'de lave', en: 'volcanic', bois: '#4a3430', feuille: ['#c8452a', '#8c2f24'], pierre: ['#4a4246', '#2f2a2e'], accent: ['#ff7a2a', '#ffc04a'], lum: '#ff6a20', eau: '#ff8a3a'},
  lagon: {fr: 'du lagon', en: 'tropical lagoon', bois: '#b08a5a', feuille: ['#3fb88a', '#58c8a0'], pierre: ['#e8dcc0', '#8fb8b4'], accent: ['#ff8a7a', '#f7d46a'], lum: '#7af0e0'},
  bonbon: {fr: 'en sucre', en: 'candy', bois: '#c07850', feuille: ['#ff9ec4', '#a8e6cf', '#ffd3e8'], pierre: ['#fff0f5', '#f7c8dc'], accent: ['#e8487a', '#6ac8f0'], lum: '#fff0a0', eau: '#ff9ec4'},
  fees: {fr: 'des fées', en: 'fairy', bois: '#8a6a9a', feuille: ['#c9a6f0', '#8fd8c8', '#f0a6d8'], pierre: ['#cfc4e6', '#a99ac8'], accent: ['#f7d96a', '#f07ab8'], lum: '#f5b8ff'},
  nuit: {fr: 'de minuit', en: 'spooky midnight', bois: '#3a2c3c', feuille: ['#5a4478', '#43365c'], pierre: ['#6a6478', '#4a4558'], accent: ['#f08a2c', '#8adf5a'], lum: '#9aff6a'},
  zen: {fr: 'du jardin zen', en: 'Japanese zen garden', bois: '#6a3a2a', feuille: ['#f3a6c3', '#6a9a4a', '#f7c6d8'], pierre: ['#a8a89c', '#8a8a80'], accent: ['#c8402f', '#e8c46a'], lum: '#ffd890'},
  rouage: {fr: 'à vapeur', en: 'steampunk', bois: '#7a5230', feuille: ['#b87a3a', '#8a9a6a'], pierre: ['#8c8f96', '#5f636c'], accent: ['#d8a040', '#4fa8a0'], lum: '#ffb84a'},
  etoiles: {fr: 'des étoiles', en: 'starry cosmic', bois: '#3a4478', feuille: ['#6a7ae0', '#4a50a8', '#a88af0'], pierre: ['#8a90c0', '#5c6298'], accent: ['#ffe27a', '#7ae0f0'], lum: '#fff4b0'},
  ruines: {fr: 'des ruines', en: 'ancient mossy ruins', bois: '#6a5a40', feuille: ['#6a8a3c', '#88a050'], pierre: ['#b4ac94', '#938b76'], accent: ['#c8a24a', '#4a90a0'], lum: '#8af0c8'},
  village: {fr: 'du village', en: 'cosy village', bois: '#9a6a3a', feuille: ['#6ab04c', '#8cc860'], pierre: ['#c2b8a8', '#a09484'], accent: ['#d8583c', '#4a80c8'], lum: '#ffdc80'}};

// les formes (mêmes conventions que meubleFormes de source/decors.h : boîte, boule, prisme en demi-tailles ; cylindre, cône : rayon, hauteur)
const stF = (forme, pos, taille, couleur, plus) => Object.assign({forme, pos, taille, couleur}, plus);
const stB = (p, t, c, o) => stF('boite', p, t, c, o), stS = (p, t, c, o) => stF('sphere', p, typeof t === 'number' ? [t, t, t] : t, c, o),
  stC = (p, r, h, c, o) => stF('cylindre', p, [r, h, r], c, o), stK = (p, r, h, c, o) => stF('cone', p, [r, h, r], c, o), stP = (p, t, c, o) => stF('prisme', p, t, c, o);
function stRond(n, r, f, debut) { for (let i = 0; i < n; i++) { const a = (debut || 0) + i / n * 2 * Math.PI; f(Math.sin(a) * r, Math.cos(a) * r, a * 180 / Math.PI); } }

// une sorte : fr, en, tourner (au hasard sur chaque case), f(h, A, F) : ajoute ses formes à F (h = le hasard, A = l'ambiance) et renvoie
// [rayon au sol, hauteur du dessus, largeur du dessus], où se posent les petits plus
const ST_SORTES = {
  arbre: {fr: 'Arbre', en: 'tree', tourner: true, f(h, A, F) {
    const H = h.entre(.7, 1.3); F.push(stC([0, H / 2, 0], .14, H, A.bois, {haut: .65, seg: 7})); let y = H;
    if (h() < .5) { F.push(stS([0, H + .25, 0], [.5, .42, .5], h.un(A.feuille))); stRond(h.ent(3, 5), .34, (x, z) => F.push(stS([x, H + h.entre(0, .3), z], h.entre(.26, .38), h.un(A.feuille))), h() * 6); y = H + .67; }
    else for (let i = 0, n = h.ent(2, 4); i < n; i++) { const r = .62 - i * .14; F.push(stS([0, H + i * .3, 0], [r, .17, r], h.un(A.feuille))); y = H + i * .3 + .17; }
    if (h() < .6) stRond(h.ent(4, 7), .5, (x, z) => F.push(stS([x, H + h.entre(0, .25), z], .06, A.accent[0], {seg: 6})), h() * 6);
    return [.16, y, .2]; }},
  conifere: {fr: 'Grand sapin', en: 'conifer tree', tourner: true, f(h, A, F) {
    const n = h.ent(3, 5); let y = .3; F.push(stC([0, .18, 0], .11, .36, A.bois));
    for (let i = 0; i < n; i++, y += .32) F.push(stK([0, y + .275, 0], .55 * (1 - i / (n + .6)), .55, h.un(A.feuille)));
    return [.14, y + .22, .04]; }},
  buisson: {fr: 'Buisson', en: 'bush', tourner: true, f(h, A, F) {
    F.push(stS([0, .22, 0], [.36, .28, .34], A.feuille[0]));
    stRond(h.ent(3, 5), .25, (x, z) => F.push(stS([x, h.entre(.14, .22), z], h.entre(.16, .24), h.un(A.feuille))), h() * 6);
    stRond(h.ent(3, 8), .31, (x, z) => F.push(stS([x, h.entre(.26, .38), z], .05, h.un(A.accent), {seg: 6})), h() * 6);
    return [.4, .5, .15]; }},
  fleur: {fr: 'Fleur géante', en: 'giant flower', tourner: true, f(h, A, F) {
    const H = h.entre(.6, 1.2), c = h.un(A.accent); F.push(stC([0, H / 2, 0], .04, H, A.feuille[0]));
    stRond(h.ent(5, 8), .22, (x, z, a) => F.push(stS([x, H, z], [.1, .04, .17], c, {rot: [-18, a, 0]})));
    F.push(stS([0, H + .03, 0], [.13, .08, .13], A.lum, {lum: h() < .4 ? .6 : 0}), stS([.17, H * .35, 0], [.18, .03, .07], A.feuille[0], {rot: [0, 0, 25], miroir: true}));
    return [.06, H + .1, .1]; }},
  champi: {fr: 'Champignon géant', en: 'giant mushroom', tourner: true, f(h, A, F) {
    const H = h.entre(.35, .9), r = h.entre(.35, .55), c = h.un(A.accent);
    F.push(stC([0, H / 2, 0], .13, H, '#f5ead6', {haut: .75}), stS([0, H, 0], [r, r * .55, r], c, {seg: 10}));
    stRond(h.ent(4, 6), r * .62, (x, z) => F.push(stS([x, H + r * .42, z], [.07, .035, .07], '#fff8ea', {seg: 6})), h());
    for (let i = h.ent(0, 2); i > 0; i--) { const x = i % 2 ? .34 : -.3, z = h.entre(-.15, .3), k = h.entre(.12, .22); F.push(stC([x, k / 2, z], .045, k, '#f5ead6'), stS([x, k, z], [.12, .07, .12], c)); }
    return [.2, H + r * .55, .1]; }},
  rocher: {fr: 'Rocher', en: 'boulder', tourner: true, f(h, A, F) {
    const r = h.entre(.3, .45); F.push(stS([0, r * .55, 0], [r, r * h.entre(.7, 1), r * .85], A.pierre[0], {seg: 6, lat: 4, rot: [0, h.ent(0, 90), h.ent(-12, 12)]}));
    for (let i = h.ent(1, 3); i > 0; i--) { const a = h() * 6.3, k = h.entre(.1, .2); F.push(stS([Math.sin(a) * r, k * .5, Math.cos(a) * r], k, A.pierre[1], {seg: 6, lat: 4})); }
    return [r, r * 1.3, .12]; }},
  cristaux: {fr: 'Cristaux', en: 'crystal cluster', tourner: true, f(h, A, F) {
    const c = h.un([A.lum, ...A.accent]), un = (x, z, r, H) => F.push(stC([x, H / 2, z], r, H, c, {haut: .12, seg: 5, lum: .35, rot: [z * 90, 0, -x * 90]})), H = h.entre(.8, 1.3);
    F.push(stS([0, .03, 0], [.36, .1, .34], A.pierre[1], {seg: 7, lat: 4})); un(0, 0, .16, H); stRond(h.ent(4, 7), .2, (x, z) => un(x, z, h.entre(.07, .11), h.entre(.35, .75)), h() * 6);
    return [.36, H, .03]; }},
  lampe: {fr: 'Lampadaire', en: 'street lamp', f(h, A, F) {
    const H = h.entre(1.2, 1.7), m = h.un([A.bois, A.pierre[1]]), t = h.ent(0, 2); F.push(stC([0, .06, 0], .16, .12, A.pierre[1]), stC([0, H / 2, 0], .05, H, m));
    if (t === 0) { F.push(stS([0, H + .12, 0], .15, A.lum, {lum: .8}), stK([0, H + .3, 0], .2, .14, A.accent[0])); return [.16, H + .37, .02]; }
    if (t === 1) { F.push(stB([0, H - .03, 0], [.28, .03, .03], m), stS([.25, H - .16, 0], [.09, .12, .09], A.lum, {lum: .8, miroir: true})); return [.16, H, .05]; }
    F.push(stB([0, H + .14, 0], [.1, .14, .1], A.lum, {lum: .7}), stP([0, H + .35, 0], [.17, .07, .17], A.accent[0])); return [.16, H + .42, .04]; }},
  lanterne: {fr: 'Lanterne', en: 'stone lantern', f(h, A, F) {
    const k = h.entre(.35, .53), seg = h.un([4, 6, 8]), y = .28 + k;
    F.push(stC([0, .08, 0], .24, .16, A.pierre[1], {seg}), stC([0, .16 + k / 2, 0], .09, k, A.pierre[0], {seg}), stC([0, .22 + k, 0], .2, .12, A.pierre[1], {seg}),
      stC([0, y + .13, 0], .13, .26, A.lum, {seg, lum: .7}), stC([0, y + .35, 0], .32, .18, A.accent[0], {seg, haut: .25}), stS([0, y + .46, 0], .06, A.pierre[0]));
    return [.24, y + .52, .04]; }},
  totem: {fr: 'Totem', en: 'smiling totem pole', f(h, A, F) {
    let y = 0;
    for (let i = 0, n = h.ent(2, 4); i < n; i++) { const H = h.entre(.32, .42), r = .24 - i * .02;
      F.push(stC([0, y + H / 2, 0], r, H - .01, i % 2 ? h.un(A.accent) : h.un([A.bois, A.pierre[0]]), {seg: 12}), stS([.09, y + H * .62, r * .93], .04, '#fffaf0', {miroir: true, seg: 6}),
        stS([.09, y + H * .62, r * .93 + .03], .02, '#241c20', {miroir: true, seg: 6}), stB([0, y + H * .3, r * .98], [.06, .015, .02], '#4a2c2c')); y += H; }
    if (h() < .6) F.push(stB([.34, y - .18, 0], [.17, .05, .03], h.un(A.accent), {rot: [0, 0, 18], miroir: true}));
    return [.26, y, .14]; }},
  fontaine: {fr: 'Fontaine', en: 'fountain', f(h, A, F) {
    const seg = h.un([6, 8, 12]), e = A.eau || '#7accf0'; let y = .64;
    F.push(stC([0, .11, 0], .48, .22, A.pierre[0], {seg}), stC([0, .225, 0], .41, .03, e, {seg, lum: .15}), stC([0, .42, 0], .08, .45, A.pierre[1]));
    if (h() < .6) { F.push(stC([0, y, 0], .24, .1, A.pierre[0], {seg, bas: .5}), stC([0, y + .055, 0], .2, .02, e, {seg, lum: .15})); y += .06; }
    F.push(stS([0, y + .1, 0], [.07, .16, .07], e, {lum: .2})); stRond(h.ent(4, 6), .1, (x, z) => F.push(stS([x, y + .05, z], .045, e, {seg: 6, lum: .2})));
    return [.5, y + .25, .03]; }},
  arche: {fr: 'Arche', en: 'small archway', f(h, A, F) {
    const H = h.entre(1.1, 1.5), m = h.un([A.pierre[0], A.bois]); let y = H + .13;
    F.push(stB([.38, H / 2, 0], [.09, H / 2, .1], m, {miroir: true}), stB([.38, .05, 0], [.12, .05, .13], A.pierre[1], {miroir: true}), stB([0, H + .06, 0], [.56, .07, .12], h.un(A.accent)));
    if (h() < .5) F.push(stB([0, H - .2, 0], [.42, .04, .05], m)); else { F.push(stP([0, H + .22, 0], [.4, .1, .14], m)); y = H + .32; }
    if (h() < .6) F.push(stS([0, H - .08, 0], .08, A.lum, {lum: .6}));
    return [.46, y, .06]; }},
  panneau: {fr: 'Panneau', en: 'wooden signpost', f(h, A, F) {
    const n = h.ent(1, 3), H = .55 + n * .22; F.push(stC([0, H / 2, 0], .045, H, A.bois));
    for (let i = 0; i < n; i++) F.push(stB([i % 2 ? -.1 : .1, H - .1 - i * .23, .05], [.27, .085, .025], i % 2 ? h.un(A.accent) : h.un([A.pierre[0], A.accent[1]]), {rot: [0, 0, h.ent(-7, 7)]}));
    F.push(stS([0, H + .03, 0], .07, h.un(A.accent))); return [.08, H + .1, .04]; }},
  pile: {fr: 'Tonneau et caisses', en: 'barrel and crates', f(h, A, F) {
    F.push(stB([-.22, .18, 0], [.18, .18, .18], A.bois), stB([-.22, .18, 0], [.19, .03, .19], A.pierre[1]), stC([.22, .21, .04], .16, .42, h.un([A.bois, A.accent[0]]), {seg: 10}),
      stC([.22, .12, .04], .17, .04, A.pierre[1], {seg: 10}), stC([.22, .31, .04], .17, .04, A.pierre[1], {seg: 10}));
    if (h() < .7) F.push(stB([-.2, .48, 0], [.12, .12, .12], h.un([A.accent[1], A.bois]), {rot: [0, h.ent(0, 45), 0]}));
    if (h() < .5) stRond(3, .07, (x, z) => F.push(stS([.22 + x, .45, .04 + z], .06, A.accent[0], {seg: 6})));
    return [.4, .42, .05]; }},
  banc: {fr: 'Banc', en: 'bench', f(h, A, F) {
    const c = h.un([A.bois, A.accent[0]]), m = h.un([A.pierre[1], A.bois]); F.push(stB([.32, .12, 0], [.04, .12, .15], m, {miroir: true}), stB([0, .26, 0], [.45, .03, .18], c));
    if (h() < .75) F.push(stB([0, .5, -.17], [.45, .1, .025], c), stB([.32, .4, -.17], [.03, .16, .03], m, {miroir: true}));
    if (h() < .5) F.push(stS([.28, .33, 0], [.12, .06, .12], h.un(A.accent)));
    return [.45, .29, .08]; }},
  souche: {fr: 'Souche', en: 'tree stump', tourner: true, f(h, A, F) {
    const r = h.entre(.24, .34), H = h.entre(.25, .5); F.push(stC([0, H / 2, 0], r, H, A.bois, {haut: .85, seg: 9}), stC([0, H + .005, 0], r * .74, .02, '#e0bd88', {seg: 9}));
    stRond(h.ent(3, 5), r, (x, z, a) => F.push(stS([x, .05, z], [.07, .07, .15], A.bois, {rot: [0, a, 0], seg: 6})), h() * 6);
    return [r + .08, H + .01, r * .5]; }},
  obelisque: {fr: 'Obélisque', en: 'rune obelisk', f(h, A, F) {
    const H = h.entre(.9, 1.5), n = h.ent(2, 3); F.push(stB([0, .07, 0], [.28, .07, .28], A.pierre[1]), stC([0, .14 + H / 2, 0], .28, H, A.pierre[0], {seg: 4, haut: .6, rot: [0, 45, 0]}),
      stK([0, .14 + H + .09, 0], .17, .18, h.un(A.accent), {seg: 4, rot: [0, 45, 0]}));
    for (let i = 0; i < n; i++) { const y = .22 + (i + .6) / n * (H - .2), k = (y - .14) / H; F.push(stB([0, y, .198 * (1 - .4 * k)], [.045, .045, .02], A.lum, {lum: .8, rot: [0, 0, 45]})); }
    return [.3, H + .32, .02]; }},
  colonne: {fr: 'Colonne', en: 'stone column', tourner: true, f(h, A, F) {
    const H = h.entre(.5, 1.4), entiere = h() < .5; F.push(stB([0, .06, 0], [.26, .06, .26], A.pierre[1]), stC([0, .12 + H / 2, 0], .17, H, A.pierre[0], {seg: 10, haut: .88}));
    if (entiere) F.push(stB([0, H + .17, 0], [.23, .05, .23], A.pierre[1])); else F.push(stC([.34, .13, .2], .13, .3, A.pierre[0], {seg: 10, rot: [90, h.ent(0, 180), 0]}));
    return [.28, H + (entiere ? .22 : .12), .1]; }},
  brasero: {fr: 'Brasero', en: 'fire brazier', f(h, A, F) {
    stRond(3, .16, (x, z) => F.push(stC([x, .2, z], .03, .4, A.pierre[1]))); F.push(stC([0, .44, 0], .27, .16, h.un([A.pierre[1], A.accent[0]]), {bas: .6, seg: 9}));
    F.push(stK([0, .72, 0], .19, .45, h.un(['#ff8a2a', A.lum]), {lum: .9, seg: 7})); stRond(3, .12, (x, z) => F.push(stK([x, .63, z], .07, .26, '#fff0a0', {lum: 1, seg: 6})), h());
    return [.25, 0, 0]; }},
  puits: {fr: 'Puits', en: 'wishing well', f(h, A, F) {
    F.push(stC([0, .2, 0], .36, .4, A.pierre[0], {seg: 10}), stC([0, .405, 0], .28, .02, A.eau || '#5ab0dc', {seg: 10}), stB([.31, .68, 0], [.035, .32, .035], A.bois, {miroir: true}),
      stP([0, 1.12, 0], [.46, .15, .34], h.un(A.accent)), stC([0, .85, 0], .03, .6, A.bois, {rot: [0, 0, 90]}), stC([0, .74, 0], .01, .2, A.pierre[1], {seg: 4}), stC([0, .6, 0], .07, .12, A.bois));
    return [.4, 1.27, .03]; }},
  epee: {fr: 'Épée plantée', en: 'sword stuck in a rock', f(h, A, F) {
    F.push(stS([0, .12, 0], [.34, .24, .28], A.pierre[0], {seg: 7, lat: 4}), stB([0, .6, 0], [.06, .36, .018], '#dfe6ee', {lum: .15}), stB([0, .98, 0], [.2, .035, .04], A.accent[1]),
      stC([0, 1.1, 0], .035, .2, A.bois), stS([0, 1.23, 0], .06, h.un([A.lum, A.accent[0]]), {lum: .5}));
    return [.34, 0, 0]; }},
  hutte: {fr: 'Petite hutte', en: 'tiny creature hut', f(h, A, F) {
    const c = h.un(A.accent), cone = h() < .6; F.push(stC([0, .25, 0], .4, .5, h.un([A.pierre[0], '#f0e2c8']), {seg: 12}), cone ? stK([0, .75, 0], .56, .55, c, {seg: 12}) : stS([0, .5, 0], [.54, .42, .54], c, {seg: 10}),
      stS([0, .17, .37], [.13, .17, .05], A.bois), stS([.22, .34, .32], [.06, .06, .03], A.lum, {lum: .7, miroir: true}));
    return [.44, cone ? 1.02 : .92, .03]; }},
  moulinet: {fr: 'Moulin à vent', en: 'pinwheel', f(h, A, F) {
    const H = h.entre(.8, 1.2), n = h.ent(4, 6), c = h.un([A.accent[1], '#fff6e6']); F.push(stC([0, H / 2, 0], .035, H, A.bois));
    for (let i = 0; i < n; i++) { const a = i / n * 2 * Math.PI; F.push(stB([Math.sin(a) * .19, H + Math.cos(a) * .19, .06], [.065, .17, .012], i % 2 ? A.accent[0] : c, {rot: [0, 0, -a * 180 / Math.PI]})); }
    F.push(stS([0, H, .06], .05, A.lum)); return [.08, 0, 0]; }},
  oeuf: {fr: 'Grand œuf', en: 'giant egg in a nest', tourner: true, f(h, A, F) {
    const r = h.entre(.26, .36); F.push(stS([0, r * 1.2, 0], [r, r * 1.3, r], h.un([...A.feuille, '#fff4e0']), {seg: 12, lat: 8}));
    stRond(h.ent(4, 6), r * .93, (x, z) => F.push(stS([x, r * h.entre(.9, 1.5), z], .06, h.un(A.accent), {seg: 6})), h());
    stRond(8, r * .95, (x, z, a) => F.push(stS([x, .06, z], [.14, .06, .06], A.bois, {rot: [0, a, 0], seg: 6}))); return [r + .1, r * 2.45, .04]; }}};

// les petits plus : [fr, en, f(h, A, F, r, y, k)] ; r, y, k = ce que la sorte a renvoyé (y = 0 : rien ne se pose dessus)
const ST_PLUS = {
  fleurs: ['au milieu de petites fleurs', 'surrounded by tiny flowers', (h, A, F, r) => stRond(h.ent(4, 7), r + .1, (x, z) =>
    F.push(stC([x, .05, z], .012, .1, '#5aa83c', {seg: 4}), stS([x, .12, z], [.05, .03, .05], h.un(A.accent), {seg: 6})), h() * 6)],
  champis: ['avec des petits champignons au pied', 'with small mushrooms at its foot', (h, A, F, r) => stRond(h.ent(2, 4), r + .06, (x, z) => { const k = h.entre(.08, .15);
    F.push(stC([x, k / 2, z], .025, k, '#f5ead6', {seg: 6}), stS([x, k, z], [.065, .04, .065], A.accent[0], {seg: 7})); }, h() * 6)],
  lucioles: ['avec des lueurs qui flottent autour', 'with glowing orbs floating around', (h, A, F, r, y) => stRond(h.ent(3, 5), r + .18, (x, z) =>
    F.push(stS([x, h.entre(.3, Math.max(.6, y)), z], .035, A.lum, {lum: 1, seg: 6})), h() * 6)],
  cailloux: ['au milieu de petits cailloux', 'with pebbles at its foot', (h, A, F, r) => stRond(h.ent(3, 6), r + .08, (x, z) =>
    F.push(stS([x, .03, z], [h.entre(.05, .1), .05, h.entre(.05, .09)], h.un(A.pierre), {seg: 6, lat: 4})), h() * 6)],
  mousse: ['avec de la mousse au pied', 'with moss at its foot', (h, A, F, r) => stRond(h.ent(3, 4), r * .95, (x, z) =>
    F.push(stS([x, .04, z], [.11, .05, .11], h.un(A.feuille), {seg: 6})), h() * 6)],
  neige: ['avec un chapeau de neige', 'with a snow cap', (h, A, F, r, y, k) => F.push(stS([0, y, 0], [k + .06, .05, k + .06], '#ffffff'))],
  oiseau: ['avec un petit oiseau posé dessus', 'with a little bird perched on top', (h, A, F, r, y) => { const c = h.un(A.accent);
    F.push(stS([0, y + .05, 0], [.06, .06, .08], c), stS([0, y + .12, .05], .045, c), stK([0, y + .12, .11], .015, .05, '#f7a83a', {rot: [90, 0, 0], seg: 5})); }]};

function stInventer(graine, amb, sorte) {
  const h = stHasard(graine), ka = amb || h.un(Object.keys(ST_AMB)), ks = sorte || h.un(Object.keys(ST_SORTES)), A = ST_AMB[ka], S = ST_SORTES[ks], F = [], plus = [];
  const [r, y, k] = S.f(h, A, F), choix = Object.keys(ST_PLUS).filter(p => p === 'neige' ? ka === 'neige' && y > 0 : p !== 'oiseau' || y > 0);
  for (let n = h.ent(0, 2); n > 0; n--) { const p = h.un(choix); if (!plus.includes(p)) { plus.push(p); ST_PLUS[p][2](h, A, F, r, y, k); } }
  const e = h.entre(.85, 1.2), arr = v => Math.round(v * 1000) / 1000;
  for (const s of F) { s.pos = s.pos.map(v => arr(v * e)); s.taille = s.taille.map(v => Math.max(.004, arr(v * e))); if (!s.lum) delete s.lum;
    if (s.rot) { s.rot = s.rot.map(v => Math.round(v * 10) / 10); if (!s.rot.some(Boolean)) delete s.rot; } }
  const suite = (i, et) => plus.length ? ', ' + plus.map(p => ST_PLUS[p][i]).join(et) : '';
  return {genre: 'idees', graine, id: `${ks}-${ka}`, nom: `${S.fr} ${A.fr}`, nomEn: `${A.en} ${S.en}`, idee: `${S.fr.toLowerCase()} ${A.fr}${suite(0, ' et ')}`, ideeEn: `${A.en} ${S.en}${suite(1, ' and ')}`,
    formes: F, tourner: !!S.tourner};
}
function stIdLibre(base) {     // « arbre-fees », puis « arbre-fees-2 »… (23 signes au plus : decor_nouveau de serveur3d.py)
  const pris = new Set(ST.donnees ? ST.donnees.decors.map(d => d.id) : []); if (!pris.has(base)) return base;
  for (let i = 2; ; i++) if (!pris.has(`${base}-${i}`)) return `${base}-${i}`;
}
