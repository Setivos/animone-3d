#!/usr/bin/env node
/* logo_titre.js — le logo de l'écran titre (steve, 2026-12-26 : « refait un beau titre »), style cosy et chibi.
   Dessiné en SVG avec la police du jeu (Fredoka) : des lettres bombées, un trèfle à la place du point du « i »,
   une Bulle qui sourit à la place du « o », et un ruban « 3D ». Écrit contenu/titre/logo.png (fond transparent), lu par source/titre.h.
     node tools/logo_titre.js            (playwright, comme tools/icones_objets.js) */
'use strict';
const fs = require('fs'), path = require('path'), RAC = path.join(__dirname, '..');
const L = 1400, H = 450, T = 300, BASE = 292;      /* la taille de l'image, des lettres, leur ligne */
const ENCRE = '#5b3a29', CREME = '#fffaf0';
/* lettre, couleur du haut, du milieu, du bas, montée, penchée */
const LETTRES = [['A', '#ffd873', '#ff9d4d', '#ec6233', 0, -7], ['n', '#ffc9a0', '#ff8f7a', '#e2566a', -8, 4], ['ı', '#c4ec9a', '#86cc72', '#4c9d62', 4, -3], ['m', '#bfeaff', '#73bff0', '#3f86d0', -4, 3],
  ['o', '', '', '', 2, 0], ['n', '#e2ccff', '#b494f2', '#7e63cf', -6, -4], ['e', '#ffd873', '#ff9d4d', '#ec6233', 2, 7]];
const trefle = (x, y, s) => { let d = ''; for (let i = 0; i < 4; i++) d += `<path transform="rotate(${i * 90 + 45})" d="M0 -3C-20 -12 -25 -27 -21 -36C-17 -44 -5 -45 0 -35C5 -45 17 -44 21 -36C25 -27 20 -12 0 -3z"/>`;
  return (o => `<g transform="translate(${x} ${y}) scale(${s}) rotate(8)">${o}</g>`)(d); };
function page(police) {
  /* dans la page : mesurer, placer, dessiner */
  return `<style>@font-face{font-family:F;src:url(data:font/ttf;base64,${police})}body{margin:0;background:transparent}text{font-family:F}</style><div id="z"></div><script>
  const LET = ${JSON.stringify(LETTRES)}, trefle = ${trefle.toString()};
  document.fonts.load('${T}px F').then(() => {
    const c = document.createElement('canvas').getContext('2d'); c.font = '${T}px F';
    const w = LET.map(l => l[0] === 'o' ? 172 : c.measureText(l[0]).width), ecart = 6, tot = w.reduce((a, b) => a + b, 0) + ecart * (LET.length - 1);
    let x = (${L} - tot) / 2 - 10, defs = '', place = [];
    LET.forEach((l, i) => { place.push([x + w[i] / 2, ${BASE} + l[4], w[i]]); x += w[i] + ecart; });
    /* une couche : toutes les lettres, d'un trait donné (les contours se fondent les uns dans les autres) */
    const couche = (trait, coul, dy, remplir) => LET.map((l, i) => { const [cx, y] = place[i];
      const st = 'stroke="' + coul + '" stroke-width="' + trait + '" stroke-linejoin="round" fill="' + (remplir ? remplir(i) : coul) + '"';
      if (l[0] === 'o') return '<circle cx="' + cx + '" cy="' + (y - 78 + dy) + '" r="86" ' + st + '/>';
      let s = '<text text-anchor="middle" font-size="${T}" x="0" y="0" transform="translate(' + cx + ' ' + (y + dy) + ') rotate(' + l[5] + ' 0 -90)" ' + st + '>' + l[0] + '</text>';
      if (l[0] === 'ı') s += '<g ' + st.replace(/stroke-width="[^"]*"/, 'stroke-width="' + trait / 1.0 + '"') + '>' + trefle(cx + 4, y - 206 + dy, 1) + '</g>';
      return s; }).join('');
    LET.forEach((l, i) => { if (l[1]) defs += '<linearGradient id="g' + i + '" gradientUnits="userSpaceOnUse" x1="0" x2="0" y1="' + (l[0] === 'A' ? -205 : -160) + '" y2="0"><stop offset="0" stop-color="' + l[1] + '"/><stop offset=".55" stop-color="' + l[2] + '"/><stop offset="1" stop-color="' + l[3] + '"/></linearGradient>'; });
    /* le remplissage : la couleur (un peu épaissie), une ombre en bas, un reflet clair en haut */
    const plein = LET.map((l, i) => { const [cx, y] = place[i];
      if (l[0] === 'o') { const cy = y - 78; return '<g><clipPath id="co"><circle cx="' + cx + '" cy="' + cy + '" r="88"/></clipPath><g clip-path="url(#co)"><rect x="' + (cx - 90) + '" y="' + (cy - 90) + '" width="180" height="180" fill="url(#bh)"/>'
        + '<path d="M' + (cx - 95) + ' ' + (cy + 40) + 'q95 62 190 0v90h-190z" fill="#d9426a" opacity=".45"/><path d="M' + (cx + 34) + ' ' + (cy + 66) + 'q26 -10 38 -36" fill="none" stroke="#ffd3dc" stroke-width="9" stroke-linecap="round" opacity=".8"/></g>'
        + '<ellipse cx="' + (cx - 38) + '" cy="' + (cy - 53) + '" rx="25" ry="12" transform="rotate(-32 ' + (cx - 38) + ' ' + (cy - 53) + ')" fill="#fff" opacity=".85"/><circle cx="' + (cx - 66) + '" cy="' + (cy - 24) + '" r="6" fill="#fff" opacity=".8"/>'
        + '<g fill="#4a2c22"><ellipse cx="' + (cx - 30) + '" cy="' + (cy - 6) + '" rx="10" ry="13"/><ellipse cx="' + (cx + 30) + '" cy="' + (cy - 6) + '" rx="10" ry="13"/></g><g fill="#fff"><circle cx="' + (cx - 33) + '" cy="' + (cy - 11) + '" r="4.4"/><circle cx="' + (cx + 27) + '" cy="' + (cy - 11) + '" r="4.4"/></g>'
        + '<path d="M' + (cx - 11) + ' ' + (cy + 6) + 'q11 14 22 0" fill="none" stroke="#4a2c22" stroke-width="6.5" stroke-linecap="round"/><g fill="#ff6f8c" opacity=".6"><ellipse cx="' + (cx - 53) + '" cy="' + (cy + 11) + '" rx="12" ry="8"/><ellipse cx="' + (cx + 53) + '" cy="' + (cy + 11) + '" rx="12" ry="8"/></g></g>'; }
      const tr = 'translate(' + cx + ' ' + y + ') rotate(' + l[5] + ' 0 -90)', t = (extra) => '<text text-anchor="middle" font-size="${T}" ' + extra + '>' + l[0] + '</text>';
      let s = '<g transform="' + tr + '"><mask id="m' + i + '"><rect x="-200" y="-320" width="400" height="400" fill="#000"/>' + t('fill="#fff" stroke="#fff" stroke-width="9" stroke-linejoin="round"') + '</mask><mask id="n' + i + '"><rect x="-200" y="-320" width="400" height="400" fill="#000"/>' + t('fill="#fff"  stroke="#fff" stroke-width="1"') + '<g transform="translate(5 9)">' + t('fill="#000" stroke="#000" stroke-width="3"') + '</g></mask>'
        + '<g mask="url(#m' + i + ')"><rect x="-200" y="-320" width="400" height="400" fill="url(#g' + i + ')"/>' + '<g transform="translate(-4 -9)">' + t('fill="none"') + '</g></g><rect x="-200" y="-320" width="400" height="400" fill="#fff" opacity=".62" mask="url(#n' + i + ')"/></g>';
      if (l[0] === 'ı') s += '<g fill="#6cc46a" stroke="#6cc46a" stroke-width="6" stroke-linejoin="round">' + trefle(cx + 4, y - 206, 1) + '</g><g fill="#a5e48c">' + trefle(cx + 1, y - 210, .68) + '</g><circle cx="' + (cx + 3) + '" cy="' + (y - 207) + '" r="6" fill="#4c9d62"/>';
      return s; }).join('');
    const etoile = (x, y, r, c) => '<path transform="translate(' + x + ' ' + y + ')" d="M0 ' + -r + 'Q' + r * .16 + ' ' + -r * .16 + ' ' + r + ' 0Q' + r * .16 + ' ' + r * .16 + ' 0 ' + r + 'Q' + -r * .16 + ' ' + r * .16 + ' ' + -r + ' 0Q' + -r * .16 + ' ' + -r * .16 + ' 0 ' + -r + 'z" fill="' + c + '" stroke="${ENCRE}" stroke-width="5" stroke-linejoin="round" paint-order="stroke"/>';
    /* le ruban « 3D », en bas à droite */
    const rx = 958, ry = 326, ruban = '<g transform="translate(' + rx + ' ' + ry + ') rotate(-5)" stroke="${ENCRE}" stroke-width="8" stroke-linejoin="round"><path d="M-22 34h60v62h-60l20-31z" fill="#2f8f88"/><path d="M222 34h-60v62h60l-20-31z" fill="#2f8f88"/><path d="M14 80l24 16v-16zM186 80l-24 16v-16z" fill="#1f6a68"/>'
      + '<rect x="8" y="0" width="184" height="82" rx="20" fill="#4fc1b2"/><path d="M26 12h148" stroke="#c9fff0" stroke-width="7" stroke-linecap="round" opacity=".8"/><text text-anchor="middle" x="101" y="68" font-size="76" letter-spacing="3" fill="${CREME}" stroke="${ENCRE}" stroke-width="13" paint-order="stroke" stroke-linejoin="round">3D</text></g>';
    document.getElementById('z').innerHTML = '<svg xmlns="http://www.w3.org/2000/svg" width="${L}" height="${H}"><defs>' + defs + '<linearGradient id="bh" x1="0" x2="0" y1="0" y2="1"><stop offset="0" stop-color="#ffb0c0"/><stop offset=".7" stop-color="#f2607e"/></linearGradient><filter id="f" x="-10%" y="-10%" width="120%" height="130%"><feGaussianBlur stdDeviation="9"/></filter></defs>'
      + '<g opacity=".34" filter="url(#f)">' + couche(54, '#3a1d10', 20) + '</g>' + couche(50, '${ENCRE}', 9) + couche(50, '${ENCRE}', 0) + couche(33, '${CREME}', 0) + couche(17, '${ENCRE}', 0) + plein
      + ruban + etoile(84, 96, 30, '#ffe27a') + etoile(128, 46, 16, '#fff6d8') + etoile(1306, 78, 26, '#ffe27a') + etoile(1262, 40, 14, '#fff6d8') + '</svg>';
    document.title = 'pret'; });
  </script>`;
}
(async () => {
  const police = fs.readFileSync(path.join(RAC, 'contenu/police/Fredoka-Medium.ttf')).toString('base64');
  const { chromium } = require('playwright'), nav = await chromium.launch(), p = await nav.newPage({ viewport: { width: L, height: H } });
  await p.setContent(page(police)); await p.waitForFunction(() => document.title === 'pret');
  fs.mkdirSync(path.join(RAC, 'contenu/titre'), { recursive: true });
  await p.screenshot({ path: path.join(RAC, 'contenu/titre/logo.png'), omitBackground: true }); await nav.close();
  console.log('contenu/titre/logo.png');
})();
