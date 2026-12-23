// Les textures des modèles (page d'admin → Modèles 3D → Textures, demande de steve) : contenu/textures/<nom>.png.
// On en importe (une image réduite à 128 x 128 au plus ; 256 x 256 pour les sols « terrain-… »), on en crée, on les peint au pixel (crayon, pot de peinture, pipette,
// gomme, peinture « en boucle » pour qu'elles se répètent sans couture), avec l'aperçu répété et sur un cube.
// Une forme (Animone, meuble, décor, personnage) prend une texture par « texture » et « rep » (répétitions par mètre) :
// texChamp / texBrancher ajoutent ce choix aux fiches des formes. Le jeu les range dans un atlas (source/textures.h).
'use strict';
const TXP = {liste: [], sel: null, l: 64, h: 64, px: null, hist: [], futur: [], change: false, peint: false, lu: false};

// ---------------------------------------------------------------- le choix d'une texture dans la fiche d'une forme
async function texListeCharger() {
  const d = await api('textures', {}); TXP.liste = d.textures; TXP.lu = true;
  TEX3D.dates = Object.fromEntries(d.textures.map(t => [t.nom, t.date]));
  return d;
}
function texChamp(s, pre, rafraichir) {
  if (!TXP.lu && !TXP.enCours) { TXP.enCours = texListeCharger().then(rafraichir).catch(() => {}).finally(() => { TXP.enCours = null; }); }
  const noms = TXP.liste.map(t => t.nom); if (s.texture && !noms.includes(s.texture)) noms.push(s.texture);
  return `<div class="m3-l"><b>Texture</b><select id="${pre}-tex"><option value="">(aucune : la couleur seule)</option>${noms.map(n => `<option${n === s.texture ? ' selected' : ''}>${esc(n)}</option>`).join('')}</select>
    ${s.texture ? `<img class="tx-mini" src="/textures/${encodeURIComponent(s.texture)}.png?v=${(TEX3D.dates || {})[s.texture] || ''}" alt="">
    <b>Répéter</b><input type="number" id="${pre}-rep" min="0.1" max="20" step="0.25" value="${s.rep || 1}"><span class="leg">fois par mètre (la couleur la teinte : blanc = la texture telle quelle)</span>` : ''}</div>`;
}
function texBrancher(s, pre, maj, rafraichir) {
  const t = $(pre + '-tex'); if (!t) return;
  t.onchange = e => maj(() => { if (e.target.value) s.texture = e.target.value; else { delete s.texture; delete s.rep; } rafraichir(); });
  if ($(pre + '-rep')) $(pre + '-rep').onchange = e => maj(() => { const v = +e.target.value; if (v > 0 && v !== 1) s.rep = v; else delete s.rep; });
}

// ---------------------------------------------------------------- la page Textures
const TX_ETATS = {change: ' ✎', ajoute: ' ★'};
async function texturesCharger() {
  await texListeCharger();
  texListeDessiner();
  if (!TXP.sel && TXP.liste.length) await textureOuvrir(TXP.liste[0].nom);
  $('tx-n-depuis').innerHTML = '<option value="">(une couleur unie)</option>' + TXP.liste.map(t => `<option>${esc(t.nom)}</option>`).join('');
}
function texListeDessiner() {
  $('tx-liste').innerHTML = TXP.liste.map(t => `<div class="tx-c${t.nom === TXP.sel ? ' sel' : ''}" data-tx="${esc(t.nom)}"><img src="/textures/${encodeURIComponent(t.nom)}.png?v=${t.date}" alt="">${esc(t.nom)}${TX_ETATS[t.etat] || ''}</div>`).join('')
    || '<p class="leg">Pas encore de texture : crées-en une ou importe une image.</p>';
  document.querySelectorAll('#tx-liste .tx-c').forEach(e => e.onclick = () => textureOuvrir(e.dataset.tx));
}
function imagePixels(im, l, h) {
  const c = document.createElement('canvas'); c.width = l; c.height = h; const x = c.getContext('2d');
  x.imageSmoothingEnabled = l < im.width; x.imageSmoothingQuality = 'high'; x.drawImage(im, 0, 0, l, h);
  return x.getImageData(0, 0, l, h).data;
}
function chargerImage(src) { return new Promise((ok, ko) => { const im = new Image(); im.onload = () => ok(im); im.onerror = () => ko(new Error('image illisible')); im.src = src; }); }
async function textureOuvrir(nom, force) {
  if (!force && TXP.change && !confirm('Les changements de ' + TXP.sel + ' ne sont pas enregistrés. Les oublier ?')) return;
  const t = TXP.liste.find(x => x.nom === nom); if (!t) return;
  const im = await chargerImage('/textures/' + encodeURIComponent(nom) + '.png?v=' + t.date);
  const l = Math.min(256, im.width), h = Math.min(256, im.height);
  TXP.sel = nom; TXP.l = l; TXP.h = h; TXP.px = new Uint8ClampedArray(imagePixels(im, l, h)); TXP.hist = []; TXP.futur = []; TXP.change = false;
  texListeDessiner(); texInfo(); texDessiner(); texPalette();
}
function texInfo() {
  const t = TXP.liste.find(x => x.nom === TXP.sel) || {};
  $('tx-titre').textContent = TXP.sel ? TXP.sel + (TXP.change ? ' (pas enregistrée)' : '') : 'Choisis une texture';
  $('tx-info').textContent = TXP.sel ? `${TXP.l} x ${TXP.h} pixels · ${({release: 'comme dans la Release', change: 'changée sur le NAS', ajoute: 'ajoutée sur le NAS'})[t.etat] || ''}` : '';
  $('tx-utilise').textContent = t.utilise && t.utilise.length ? 'Utilisée par : ' + t.utilise.slice(0, 12).join(', ') + (t.utilise.length > 12 ? '…' : '') : 'Utilisée par aucun modèle pour l\'instant.';
  $('tx-remettre').disabled = t.etat !== 'change'; $('tx-supprimer').disabled = t.etat !== 'ajoute';
  $('tx-enregistrer').disabled = !TXP.change; $('tx-annuler').disabled = !TXP.hist.length; $('tx-refaire').disabled = !TXP.futur.length;
}
function texToile() { const c = document.createElement('canvas'); c.width = TXP.l; c.height = TXP.h; c.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(TXP.px), TXP.l, TXP.h), 0, 0); return c; }
function texDessiner() {
  if (!TXP.px) return;
  const src = texToile(), cv = $('tx-toile'), x = cv.getContext('2d'), W = cv.width;
  x.imageSmoothingEnabled = false; x.clearRect(0, 0, W, W);
  for (let i = 0; i < 16; i++) for (let j = 0; j < 16; j++) { x.fillStyle = (i + j) & 1 ? '#ddd' : '#fff'; x.fillRect(i * W / 16, j * W / 16, W / 16, W / 16); }
  x.drawImage(src, 0, 0, W, W);
  if ($('tx-grille').checked && TXP.l <= 64) { x.strokeStyle = 'rgba(0,0,0,.12)'; x.lineWidth = 1; x.beginPath();
    for (let i = 1; i < TXP.l; i++) { const p = Math.round(i * W / TXP.l) + .5; x.moveTo(p, 0); x.lineTo(p, W); }
    for (let j = 1; j < TXP.h; j++) { const p = Math.round(j * W / TXP.h) + .5; x.moveTo(0, p); x.lineTo(W, p); } x.stroke(); }
  const r = $('tx-rep').getContext('2d'); r.imageSmoothingEnabled = false;
  for (let i = 0; i < 3; i++) for (let j = 0; j < 3; j++) r.drawImage(src, i * 64, j * 64, 64, 64);
  const c = $('tx-cube').getContext('2d'); c.imageSmoothingEnabled = false; c.setTransform(1, 0, 0, 1, 0, 0); c.clearRect(0, 0, 192, 192);
  const k = 70;   // un cube vu de trois quarts : dessus, face gauche, face droite (un peu plus sombres)
  c.setTransform(k / 128 * 1, k / 128 * .5, -k / 128 * 1, k / 128 * .5, 96, 22); c.drawImage(src, 0, 0, 128, 128);
  c.setTransform(k / 128, k / 128 * .5, 0, k / 128 * 1.1, 26, 57); c.drawImage(src, 0, 0, 128, 128); c.fillStyle = 'rgba(0,0,0,.18)'; c.fillRect(0, 0, 128, 128);
  c.setTransform(k / 128, -k / 128 * .5, 0, k / 128 * 1.1, 96, 92); c.drawImage(src, 0, 0, 128, 128); c.fillStyle = 'rgba(0,0,0,.35)'; c.fillRect(0, 0, 128, 128);
  c.setTransform(1, 0, 0, 1, 0, 0);
}
function texPalette() {
  const n = {}; for (let i = 0; i < TXP.px.length; i += 4) if (TXP.px[i + 3] > 127) { const h = '#' + [0, 1, 2].map(k => TXP.px[i + k].toString(16).padStart(2, '0')).join(''); n[h] = (n[h] || 0) + 1; }
  const l = Object.entries(n).sort((a, b) => b[1] - a[1]).slice(0, 20).map(x => x[0]);
  for (const c of ['#ffffff', '#000000', '#7a4a26', '#c9925a', '#9a958c', '#4f9a34', '#c8553d', '#4f7dc8', '#f7d04a']) if (!l.includes(c)) l.push(c);
  $('tx-palette').innerHTML = '<b>Couleurs</b>' + l.map(c => `<span class="tx-p" style="background:${c}" data-c="${c}" title="${c}"></span>`).join('');
  document.querySelectorAll('#tx-palette .tx-p').forEach(e => e.onclick = () => { $('tx-coul').value = e.dataset.c; });
}
function texMemo() { TXP.hist.push(TXP.px.slice()); if (TXP.hist.length > 60) TXP.hist.shift(); TXP.futur = []; TXP.change = true; }
function texFini() { texDessiner(); texInfo(); }
function rgbHex(h) { const v = parseInt(h.slice(1), 16); return [v >> 16 & 255, v >> 8 & 255, v & 255]; }
function texPoser(x, y, c) {
  const boucle = $('tx-bord').checked;
  if (boucle) { x = ((x % TXP.l) + TXP.l) % TXP.l; y = ((y % TXP.h) + TXP.h) % TXP.h; } else if (x < 0 || y < 0 || x >= TXP.l || y >= TXP.h) return;
  const i = (y * TXP.l + x) * 4; TXP.px[i] = c[0]; TXP.px[i + 1] = c[1]; TXP.px[i + 2] = c[2]; TXP.px[i + 3] = c[3];
}
function texOutil() { return document.querySelector('input[name="tx-outil"]:checked').value; }
function texCase(e) { const r = $('tx-toile').getBoundingClientRect(); return [Math.floor((e.clientX - r.left) / r.width * TXP.l), Math.floor((e.clientY - r.top) / r.height * TXP.h)]; }
function texPinceau(x, y) {
  const o = texOutil(), k = +$('tx-pinceau').value, c = o === 'gomme' ? [0, 0, 0, 0] : rgbHex($('tx-coul').value).concat(255), d = Math.floor((k - 1) / 2);
  for (let j = 0; j < k; j++) for (let i = 0; i < k; i++) texPoser(x - d + i, y - d + j, c);
}
function texPipette(x, y) {
  if (x < 0 || y < 0 || x >= TXP.l || y >= TXP.h) return;
  const i = (y * TXP.l + x) * 4; $('tx-coul').value = '#' + [0, 1, 2].map(k => TXP.px[i + k].toString(16).padStart(2, '0')).join('');
}
function texSeau(x, y) {
  if (x < 0 || y < 0 || x >= TXP.l || y >= TXP.h) return;
  const L = TXP.l, H = TXP.h, P = TXP.px, i0 = (y * L + x) * 4, cible = [P[i0], P[i0 + 1], P[i0 + 2], P[i0 + 3]], c = rgbHex($('tx-coul').value).concat(255);
  if (cible.every((v, k) => v === c[k])) return;
  const boucle = $('tx-bord').checked, pile = [[x, y]], vu = new Uint8Array(L * H);
  while (pile.length) {
    let [a, b] = pile.pop();
    if (boucle) { a = (a + L) % L; b = (b + H) % H; } else if (a < 0 || b < 0 || a >= L || b >= H) continue;
    const n = b * L + a; if (vu[n]) continue; vu[n] = 1;
    const i = n * 4; if (P[i] !== cible[0] || P[i + 1] !== cible[1] || P[i + 2] !== cible[2] || P[i + 3] !== cible[3]) continue;
    P[i] = c[0]; P[i + 1] = c[1]; P[i + 2] = c[2]; P[i + 3] = 255;
    pile.push([a + 1, b], [a - 1, b], [a, b + 1], [a, b - 1]);
  }
}
function texSouris() {
  const cv = $('tx-toile'); let bas = false, der = null;
  cv.oncontextmenu = e => e.preventDefault();
  cv.onpointerdown = e => {
    if (!TXP.px) return; const [x, y] = texCase(e);
    if (e.button === 2 || texOutil() === 'pipette') { texPipette(x, y); return; }
    texMemo();
    if (texOutil() === 'seau') { texSeau(x, y); texFini(); return; }
    bas = true; der = [x, y]; texPinceau(x, y); texFini(); cv.setPointerCapture(e.pointerId);
  };
  cv.onpointermove = e => {
    if (!bas) return; const [x, y] = texCase(e); if (der && x === der[0] && y === der[1]) return;
    const n = Math.max(Math.abs(x - der[0]), Math.abs(y - der[1]));     // un trait continu entre deux positions
    for (let k = 1; k <= n; k++) texPinceau(Math.round(der[0] + (x - der[0]) * k / n), Math.round(der[1] + (y - der[1]) * k / n));
    der = [x, y]; texDessiner();
  };
  cv.onpointerup = () => { if (bas) { bas = false; texFini(); texPalette(); } };
}
function texChaquePixel(f) { if (!TXP.px) return; texMemo(); for (let i = 0; i < TXP.px.length; i += 4) f(i); texFini(); texPalette(); }
async function texEnregistrer() {
  const nom = TXP.sel; if (!nom) return;
  const blob = await new Promise(ok => texToile().toBlob(ok, 'image/png'));
  await api('envoyer?chemin=' + encodeURIComponent('textures/' + nom + '.png'), await blob.arrayBuffer(), true);
  TXP.change = false; await texListeCharger(); TEX3D.recharger(nom); texListeDessiner(); texInfo();
  toast(nom + ' enregistrée. Les consoles la prendront au prochain lancement.');
}
function texNomPropre(n) { return (n || '').toLowerCase().normalize('NFD').replace(/[̀-ͯ]/g, '').replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 40); }
async function texImporter(fichier, nom) {
  const im = await chargerImage(URL.createObjectURL(fichier));
  let t = (nom || '').startsWith('terrain-') ? 256 : 128; while (t > 16 && t / 2 >= Math.max(im.width, im.height)) t /= 2;      // 16, 32, 64 ou 128 (carrée) ; 256 pour un sol extérieur (terrain-…)
  TXP.px = new Uint8ClampedArray(imagePixels(im, t, t)); TXP.l = TXP.h = t;
  return nom;
}
function texBoutons() {
  texSouris();
  $('tx-grille').onchange = texDessiner;
  $('tx-annuler').onclick = () => { if (!TXP.hist.length) return; TXP.futur.push(TXP.px); TXP.px = TXP.hist.pop(); TXP.change = true; texFini(); };
  $('tx-refaire').onclick = () => { if (!TXP.futur.length) return; TXP.hist.push(TXP.px); TXP.px = TXP.futur.pop(); TXP.change = true; texFini(); };
  $('tx-bruit').onclick = () => texChaquePixel(i => { const d = (Math.random() - .5) * 26; for (let k = 0; k < 3; k++) TXP.px[i + k] += d; });
  $('tx-eclaircir').onclick = () => texChaquePixel(i => { for (let k = 0; k < 3; k++) TXP.px[i + k] += (255 - TXP.px[i + k]) * .15; });
  $('tx-assombrir').onclick = () => texChaquePixel(i => { for (let k = 0; k < 3; k++) TXP.px[i + k] *= .85; });
  $('tx-teinter').onclick = () => { const c = rgbHex($('tx-coul').value); texChaquePixel(i => { for (let k = 0; k < 3; k++) TXP.px[i + k] = TXP.px[i + k] * .65 + TXP.px[i + k] * c[k] / 255 * .35 + c[k] * .1; }); };
  $('tx-miroirh').onclick = () => { if (!TXP.px) return; texMemo(); const a = TXP.px.slice(), L = TXP.l;
    for (let y = 0; y < TXP.h; y++) for (let x = 0; x < L; x++) for (let k = 0; k < 4; k++) TXP.px[(y * L + x) * 4 + k] = a[(y * L + L - 1 - x) * 4 + k]; texFini(); };
  $('tx-decaler').onclick = () => { if (!TXP.px) return; texMemo(); const a = TXP.px.slice(), L = TXP.l, H = TXP.h;
    for (let y = 0; y < H; y++) for (let x = 0; x < L; x++) for (let k = 0; k < 4; k++) TXP.px[(y * L + x) * 4 + k] = a[(((y + H / 2) % H) * L + (x + L / 2) % L) * 4 + k]; texFini(); };
  $('tx-enregistrer').onclick = () => agir($('tx-enregistrer'), texEnregistrer);
  $('tx-telecharger').onclick = () => { if (!TXP.px) return; const a = document.createElement('a'); a.href = texToile().toDataURL('image/png'); a.download = TXP.sel + '.png'; a.click(); };
  $('tx-creer').onclick = () => agir($('tx-creer'), async () => {
    const nom = texNomPropre($('tx-n-nom').value); if (!nom) { toast('Donne un nom à la texture (lettres sans accent, chiffres, tirets).'); return; }
    if (TXP.liste.some(t => t.nom === nom)) { toast('Cette texture existe déjà.'); return; }
    const dep = $('tx-n-depuis').value;
    if (dep) { const im = await chargerImage('/textures/' + encodeURIComponent(dep) + '.png?' + Date.now()); TXP.l = Math.min(256, im.width); TXP.h = Math.min(256, im.height); TXP.px = new Uint8ClampedArray(imagePixels(im, TXP.l, TXP.h)); }
    else { const t = +$('tx-n-taille').value, c = rgbHex($('tx-n-coul').value); TXP.l = TXP.h = t; TXP.px = new Uint8ClampedArray(t * t * 4);
      for (let i = 0; i < TXP.px.length; i += 4) { TXP.px[i] = c[0]; TXP.px[i + 1] = c[1]; TXP.px[i + 2] = c[2]; TXP.px[i + 3] = 255; } }
    TXP.sel = nom; TXP.hist = []; TXP.futur = []; await texEnregistrer(); $('tx-n-nom').value = ''; texPalette(); texFini();
  });
  $('tx-importer').onchange = e => { const f = e.target.files[0]; e.target.value = ''; if (!f) return;
    const nom = texNomPropre(prompt('Nom de la nouvelle texture (lettres sans accent, chiffres, tirets) :', texNomPropre(f.name.replace(/\.[^.]*$/, ''))));
    if (!nom) return; if (TXP.liste.some(t => t.nom === nom) && !confirm(nom + ' existe déjà : la remplacer ?')) return;
    agir($('tx-creer'), async () => { await texImporter(f, nom); TXP.sel = nom; TXP.hist = []; TXP.futur = []; await texEnregistrer(); texPalette(); texFini(); }); };
  $('tx-remplacer').onchange = e => { const f = e.target.files[0]; e.target.value = ''; if (!f || !TXP.sel) return;
    texMemo(); texImporter(f, TXP.sel).then(() => { TXP.change = true; texFini(); texPalette(); }).catch(x => toast(x.message)); };
  $('tx-remettre').onclick = () => { if (!TXP.sel || !confirm('Remettre ' + TXP.sel + ' comme dans la Release ?')) return;
    agir($('tx-remettre'), async () => { await api('restaurer', {chemin: 'textures/' + TXP.sel + '.png'}); await texListeCharger(); TEX3D.recharger(TXP.sel); await textureOuvrir(TXP.sel, true); toast('Remise comme dans la Release.'); }); };
  $('tx-supprimer').onclick = () => { const t = TXP.liste.find(x => x.nom === TXP.sel); if (!t) return;
    if (!confirm('Supprimer ' + t.nom + ' du NAS ?' + (t.utilise.length ? '\n' + t.utilise.length + ' modèle(s) l\'utilisent : ils garderont leur couleur seule.' : ''))) return;
    agir($('tx-supprimer'), async () => { await api('supprimer', {chemin: 'textures/' + t.nom + '.png'}); TXP.sel = null; TXP.change = false; await texturesCharger(); toast('Supprimée.'); }); };
  document.addEventListener('keydown', e => {
    if ($('p-textures').classList.contains('cache') || /INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) return;
    if ((e.ctrlKey || e.metaKey) && e.key === 'z') { e.preventDefault(); $('tx-annuler').click(); }
    else if ((e.ctrlKey || e.metaKey) && e.key === 'y') { e.preventDefault(); $('tx-refaire').click(); }
  });
  window.addEventListener('beforeunload', e => { if (TXP.change) { e.preventDefault(); e.returnValue = ''; } });
}
texBoutons();
