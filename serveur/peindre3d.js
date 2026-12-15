// Peindre directement sur un modèle 3D (page d'admin → Modèles 3D : Animones, Meubles, Décors, Personnages ; demande de steve, 2026-12-15).
// « Peindre sur le modèle » déplie le modèle tout seul : chaque face de chaque forme (son îlot : la sphère entière, le tour d'un
// cylindre et ses deux fonds, les 6 faces d'une boîte…) reçoit sa place dans une image de 256 x 256 propre au modèle (la texture
// map), rangée en rangées, en gardant les proportions (un mètre carré prend la même place partout). L'image part des couleurs
// (et des textures) des formes ; on peint ensuite au pinceau sur le modèle en 3D, ou sur l'image dépliée, à côté.
// Chaque forme reçoit « peinture » (contenu/peintures/<nom>.png) et « ilots » ([x, y, l, h] par face) ; le jeu (cTriUV de
// source/rendu.h), tools/gen_animone3d.py et formesTriangles() de formes3d.js font le même étirement de chaque face sur sa place.
// La couleur d'une forme peinte ne compte plus (elle est dans l'image), sauf une couleur du joueur (« teinte » des personnages).
'use strict';
const PN = {ouvert: false, N: PEINT_N, formes: [], vue: null, nom: '', T: [], img: null, base: null, pos: null, nrm: null, own: null,
  outil: 'pinceau', taille: 2, couleur: '#c0392b', hist: [], futur: [], yaw: 0.6, pitch: 0.3, dist: 2.4, cible: [0, 0.5, 0], gl: null, change: false};
const PN_TAILLES = [[0, '1 point'], [1, '1 cm'], [2, '2 cm'], [4, '4 cm'], [8, '8 cm'], [15, '15 cm']];

// ---------------------------------------------------------------- le dépliage : une place par face, rangées par hauteur
// T.ilots[forme][îlot] = [largeur, hauteur] de la face en mètres (formesTriangles). Même densité pour toutes les faces ;
// on la baisse jusqu'à ce que tout tienne (1 point d'écart entre deux places : pas de bavure au plus proche).
function peintDeplier(formes, N) {
  const T = formesTriangles(formes, -1, false), items = [];
  (T.ilots || []).forEach((l, i) => (l || []).forEach((wh, k) => {
    if (!wh) return; const w = Math.abs(wh[0]), h = Math.abs(wh[1]);
    if (w > 1e-5 && h > 1e-5) items.push({i, k, w, h});
  }));
  const aire = items.reduce((s, x) => s + x.w * x.h, 0) || 1;
  let d = Math.sqrt(N * N * 0.6 / aire), places = null;
  for (let essai = 0; essai < 80 && !places; essai++, d *= 0.93) places = peintRanger(items, d, N);
  if (!places) throw new Error('trop de formes pour une image de ' + N + ' x ' + N);
  formes.forEach(s => { delete s.ilots; });
  items.forEach((x, j) => { const s = formes[x.i]; s.ilots = s.ilots || []; while (s.ilots.length <= x.k) s.ilots.push(null); s.ilots[x.k] = places[j]; });
  return items.length;
}
function peintRanger(items, d, N) {
  const t = items.map(x => [Math.max(2, Math.min(N - 2, Math.round(x.w * d))), Math.max(2, Math.min(N - 2, Math.round(x.h * d)))]);
  const ordre = items.map((_, j) => j).sort((a, b) => t[b][1] - t[a][1] || t[b][0] - t[a][0]);
  const places = []; let x = 1, y = 1, rangee = 0;
  for (const j of ordre) {
    const [w, h] = t[j];
    if (x + w + 1 > N) { x = 1; y += rangee + 1; rangee = 0; }
    if (y + h + 1 > N) return null;
    places[j] = [x, y, w, h]; x += w + 1; rangee = Math.max(rangee, h);
  }
  return places;
}

// ---------------------------------------------------------------- l'image de départ : les couleurs (et textures) des formes
async function peintCuire(ctx, formes, N) {
  ctx.clearRect(0, 0, N, N);
  const bornes = formesTriangles(formes, -1, false, 'essai').bornes;     // les coordonnées u, v de chaque face (min, max), pour les textures
  for (const [i, s] of formes.entries()) {
    if (!Array.isArray(s.ilots)) continue;
    const col = s.teinte ? [1, 1, 1] : hexRGB(s.couleur);
    let im = null;
    if (s.texture) im = TEX3D.images[s.texture] || await chargerImage('/textures/' + encodeURIComponent(s.texture) + '.png').catch(() => null);
    for (const R of s.ilots) {
      if (!R) continue;
      if (!im) { ctx.fillStyle = pnHex(col); ctx.fillRect(R[0], R[1], R[2], R[3]); continue; }
      // une texture répétée : la même que sur la forme (rep fois par mètre), teintée par la couleur
      const k = s.ilots.indexOf(R), b = bornes[i] && bornes[i][k];
      const src = document.createElement('canvas'); src.width = im.width; src.height = im.height; const sx = src.getContext('2d'); sx.drawImage(im, 0, 0);
      const px = sx.getImageData(0, 0, im.width, im.height).data, out = ctx.createImageData(R[2], R[3]), rep = s.rep > 0 ? s.rep : 1;
      for (let y = 0; y < R[3]; y++) for (let x = 0; x < R[2]; x++) {
        const tu = R[2] > 1 ? x / (R[2] - 1) : .5, tv = R[3] > 1 ? y / (R[3] - 1) : .5;
        const u = b ? b[0] + tu * (b[2] - b[0]) : tu, v = b ? b[1] + tv * (b[3] - b[1]) : tv;
        const fu = ((u * rep) % 1 + 1) % 1, fv = ((v * rep) % 1 + 1) % 1, q = (Math.floor(fv * im.height) * im.width + Math.floor(fu * im.width)) * 4, o = (y * R[2] + x) * 4;
        out.data[o] = px[q] * col[0]; out.data[o + 1] = px[q + 1] * col[1]; out.data[o + 2] = px[q + 2] * col[2]; out.data[o + 3] = px[q + 3];
      }
      ctx.putImageData(out, R[0], R[1]);
    }
  }
}
function pnHex(c) { return '#' + c.map(v => Math.max(0, Math.min(255, Math.round(v * 255))).toString(16).padStart(2, '0')).join(''); }
// ---------------------------------------------------------------- où tombe chaque point de l'image sur le modèle
// pos / nrm : la position et la normale (sur la copie non miroir) de chaque point de l'image, en dessinant chaque triangle
// dans l'image ; own : la forme * 8 + l'îlot (−1 : hors du modèle). Les points au bord sont élargis de 2 points.
function peintCarte() {
  const N = PN.N, pos = new Float32Array(N * N * 3), nrm = new Float32Array(N * N * 3), own = new Int32Array(N * N).fill(-1);
  for (const t of PN.T) {
    if (!t[6] || t[8]) continue;
    const [a, b, c] = t, q = t[4].map(v => v * N), n = pnNormale(a, b, c), id = t[7] * 8 + t[9];
    const x0 = Math.max(0, Math.floor(Math.min(q[0], q[2], q[4]))), x1 = Math.min(N - 1, Math.ceil(Math.max(q[0], q[2], q[4])));
    const y0 = Math.max(0, Math.floor(Math.min(q[1], q[3], q[5]))), y1 = Math.min(N - 1, Math.ceil(Math.max(q[1], q[3], q[5])));
    const den = (q[3] - q[5]) * (q[0] - q[4]) + (q[4] - q[2]) * (q[1] - q[5]); if (Math.abs(den) < 1e-9) continue;
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) {
      const px = x + .5, py = y + .5;
      const l1 = ((q[3] - q[5]) * (px - q[4]) + (q[4] - q[2]) * (py - q[5])) / den, l2 = ((q[5] - q[1]) * (px - q[4]) + (q[0] - q[4]) * (py - q[5])) / den, l3 = 1 - l1 - l2;
      if (l1 < -1e-4 || l2 < -1e-4 || l3 < -1e-4) continue;
      const o = y * N + x;
      for (let e = 0; e < 3; e++) { pos[o * 3 + e] = a[e] * l1 + b[e] * l2 + c[e] * l3; nrm[o * 3 + e] = n[e]; }
      own[o] = id;
    }
  }
  // les points d'une place que le dessin n'a pas touchés (bords, pôles) : pris du voisin, dans la même place
  for (let passe = 0; passe < 2; passe++) {
    const o2 = own.slice();
    for (const s of PN.formes) for (const R of s.ilots || []) {
      if (!R) continue;
      for (let y = R[1]; y < R[1] + R[3]; y++) for (let x = R[0]; x < R[0] + R[2]; x++) {
        const o = y * N + x; if (o2[o] >= 0) continue;
        for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1], [1, 1], [-1, -1], [1, -1], [-1, 1]]) {
          const X = x + dx, Y = y + dy; if (X < R[0] || Y < R[1] || X >= R[0] + R[2] || Y >= R[1] + R[3]) continue;
          const p = Y * N + X; if (o2[p] < 0) continue;
          own[o] = o2[p]; for (let e = 0; e < 3; e++) { pos[o * 3 + e] = pos[p * 3 + e]; nrm[o * 3 + e] = nrm[p * 3 + e]; } break;
        }
      }
    }
  }
  PN.pos = pos; PN.nrm = nrm; PN.own = own;
}
function pnNormale(a, b, c) {
  const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], w = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
  const n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]], l = Math.hypot(...n) || 1;
  return n.map(v => v / l);
}

// ---------------------------------------------------------------- ouvrir, fermer
// o : {titre, formes (celles de l'éditeur : on ne les change qu'à « Terminer »), nom (→ peintures/<nom>.png), vue (formes → formes
// à dessiner : couleurs du joueur…), appliquer(f) (l'éditeur garde l'annulation, puis redessine), cible, dist}
async function peindreOuvrir(o) {
  pnCreer();
  PN.o = o; PN.formes = JSON.parse(JSON.stringify(o.formes)); PN.nom = o.nom; PN.hist = []; PN.futur = []; PN.change = false;
  PN.cible = o.cible || [0, 0.5, 0]; PN.dist = o.dist || 2.4;
  const deja = PN.formes.some(s => s.peinture && Array.isArray(s.ilots));
  $('pn-titre').textContent = 'Peindre : ' + o.titre;
  $('pn').classList.remove('cache'); PN.ouvert = true;
  if (!deja) peintDeplier(PN.formes, PN.N);
  const ch = deja ? PN.formes.find(s => s.peinture).peinture : null;
  PN.formes.forEach(s => { s.peinture = 'peintures/' + PN.nom + '.png'; });
  pnPreparer();
  const x = PN.img.getContext('2d'); x.imageSmoothingEnabled = false;
  PN.base = document.createElement('canvas'); PN.base.width = PN.base.height = PN.N;
  await peintCuire(PN.base.getContext('2d'), PN.vueFormes, PN.N);         // la gomme revient aux couleurs des formes
  x.clearRect(0, 0, PN.N, PN.N); x.drawImage(PN.base, 0, 0);
  if (deja) {                                       // la peinture déjà sur le NAS (ou celle qu'on vient de faire)
    const im = TEX3D.images['peint:' + ch] || await chargerImage('/' + ch + '?v=' + Date.now()).catch(() => null);
    if (im) { x.clearRect(0, 0, PN.N, PN.N); x.drawImage(im, 0, 0, PN.N, PN.N); }
    if (PN.formes.some(s => !Array.isArray(s.ilots))) { await pnRedeplier(); toast('Des formes ont été ajoutées : le modèle est déplié à nouveau (la peinture faite suit).'); }
  }
  pnTexture(); pnEtat();
}
function peindreFermer(force) {
  if (!force && PN.change && !confirm('La peinture n\'est pas gardée. La laisser tomber ?')) return;
  $('pn').classList.add('cache'); PN.ouvert = false;
}
// les formes à dessiner (couleurs du joueur…), les triangles, les bornes de chaque face, la carte des points
function pnPreparer() {
  PN.vueFormes = PN.o.vue ? PN.o.vue(PN.formes) : PN.formes;
  PN.T = formesTriangles(PN.vueFormes, -1, false, 'essai');
  peintCarte(); pnGlMaj();
}
async function peindreTerminer() {
  const ch = 'peintures/' + PN.nom + '.png';
  const blob = await new Promise(ok => PN.img.toBlob(ok, 'image/png'));
  await api('envoyer?chemin=' + encodeURIComponent(ch), await blob.arrayBuffer(), true);
  const copie = document.createElement('canvas'); copie.width = copie.height = PN.N; copie.getContext('2d').drawImage(PN.img, 0, 0);
  TEX3D.peinture(ch, copie);
  const f = PN.formes;
  PN.o.appliquer(formes => formes.forEach((s, i) => { if (f[i] && f[i].ilots) { s.ilots = f[i].ilots; s.peinture = ch; } }));
  peindreFermer(true);
  toast('Peinture envoyée sur le NAS (' + ch + '). Enregistre le modèle pour la garder.');
}
function peindreEnlever(o) {
  if (!confirm('Enlever la peinture de ' + o.titre + ' ? Les formes reprennent leur couleur (et leur texture).')) return;
  o.appliquer(formes => formes.forEach(s => { delete s.peinture; delete s.ilots; }));
  toast('Peinture enlevée (enregistre le modèle pour le garder ainsi).');
}

// le nom de l'image (contenu/peintures/<nom>.png) : lettres sans accent, chiffres, tirets
function peintNom(n) { return String(n).toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[^a-z0-9-]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 60) || 'modele'; }
// sous les formes d'un éditeur : peint ou non, et le bouton « Enlever la peinture »
function peintEtat(pre, formes) {
  const n = formes.filter(s => s.peinture && Array.isArray(s.ilots)).length, e = $(pre + '-peint'), b = $(pre + '-sanspeinture');
  if (e) e.textContent = n ? (n === formes.length ? 'Modèle peint' : n + ' formes sur ' + formes.length + ' peintes') + ' : la couleur et la texture des formes peintes viennent de l\'image (' + formes.find(s => s.peinture).peinture + ').' : '';
  if (b) b.disabled = !n;
}

// ---------------------------------------------------------------- la fenêtre
function pnCreer() {
  if ($('pn')) return;
  const st = document.createElement('style');
  st.textContent = `#pn { position:fixed; inset:0; background:#0008; z-index:50; display:flex; align-items:center; justify-content:center; }
    #pn.cache { display:none; } #pn .pn-boite { background:var(--fond, #fffaf0); border-radius:12px; padding:12px; width:min(1500px, 98vw); max-height:98vh; overflow:auto; box-shadow:0 8px 30px #0006; }
    #pn .pn-cols { display:flex; gap:12px; flex-wrap:wrap; } #pn-vue { width:min(820px, 94vw); height:600px; background:#fff; border-radius:8px; cursor:crosshair; touch-action:none; }
    #pn-carte { width:512px; height:512px; image-rendering:pixelated; background:repeating-conic-gradient(#ddd 0 25%, #fff 0 50%) 0 0 / 16px 16px; border-radius:6px; cursor:crosshair; touch-action:none; }
    #pn .pn-cols > div:first-child { width:min(820px, 94vw); } #pn .pn-cols > div:last-child { width:520px; }
    #pn select, #pn input[type=color] { width:auto; flex:none; } #pn input[type=color] { width:44px; height:30px; padding:0; }
    #pn .pn-outils label { margin-right:8px; white-space:nowrap; } #pn .pn-pal span { display:inline-block; width:20px; height:20px; border-radius:4px; margin:1px; cursor:pointer; border:1px solid #0003; }`;
  document.head.appendChild(st);
  const d = document.createElement('div'); d.id = 'pn'; d.className = 'cache';
  d.innerHTML = `<div class="pn-boite"><div class="ligne"><h2 id="pn-titre" style="flex:1;margin:0">Peindre</h2>
      <button class="b" id="pn-terminer">Terminer (envoyer la peinture)</button><button class="b gris" id="pn-fermer">Fermer sans garder</button></div>
    <div class="ligne pn-outils"><b>Outil</b>
      <label><input type="radio" name="pn-outil" value="pinceau" checked> pinceau</label><label><input type="radio" name="pn-outil" value="face"> remplir la face</label>
      <label><input type="radio" name="pn-outil" value="forme"> remplir la forme</label><label><input type="radio" name="pn-outil" value="pipette"> pipette</label>
      <label><input type="radio" name="pn-outil" value="gomme"> gomme (la couleur de la forme)</label>
      <b>Taille</b><select id="pn-taille">${PN_TAILLES.map(([v, t]) => `<option value="${v}"${v === 2 ? ' selected' : ''}>${t}</option>`).join('')}</select>
      <b>Couleur</b><input type="color" id="pn-couleur" value="${PN.couleur}"><span class="pn-pal" id="pn-pal"></span>
      <button class="b gris petit" id="pn-annuler">↶ Annuler</button><button class="b gris petit" id="pn-refaire">↷ Refaire</button></div>
    <div class="pn-cols"><div><canvas id="pn-vue" width="820" height="600"></canvas>
        <div class="ligne"><button class="b gris petit" id="pn-face">De face</button><button class="b gris petit" id="pn-cote">De côté</button>
          <button class="b gris petit" id="pn-dos">De dos</button><button class="b gris petit" id="pn-dessus">De dessus</button>
          <span class="leg">Clic gauche : peindre · clic droit (ou Maj) + glisser : tourner · Alt + glisser : déplacer · molette : zoomer</span></div></div>
      <div><canvas id="pn-carte" width="512" height="512"></canvas>
        <div class="ligne"><label class="leg"><input type="checkbox" id="pn-places" checked> montrer les places des faces</label><span class="leg" id="pn-info"></span></div>
        <p class="leg">L'image dépliée (256 x 256) : chaque face du modèle y a sa place. On peut aussi peindre ici, point par point.</p>
        <div class="ligne"><button class="b gris petit" id="pn-png">Télécharger l'image</button><button class="b gris petit" id="pn-importer">Importer une image</button>
          <input type="file" id="pn-fichier" accept="image/png,image/jpeg" class="cache">
          <button class="b gris petit" id="pn-cuire">Repartir des couleurs</button><button class="b gris petit" id="pn-deplier">Refaire le dépliage</button></div>
        <p class="leg">« Refaire le dépliage » : après avoir ajouté des formes ; la peinture déjà faite suit chaque face à sa nouvelle place.
          Une forme changée de taille garde sa peinture (étirée).</p></div></div></div>`;
  document.body.appendChild(d);
  PN.img = document.createElement('canvas'); PN.img.width = PN.img.height = PN.N;
  const pal = ['#000000', '#ffffff', '#7f8c8d', '#c0392b', '#e67e22', '#f1c40f', '#27ae60', '#16a085', '#2980b9', '#8e44ad', '#6d4c41', '#f5cba7', '#fadbd8', '#2c3e50'];
  $('pn-pal').innerHTML = pal.map(c => `<span style="background:${c}" data-c="${c}"></span>`).join('');
  $('pn-pal').onclick = e => { if (e.target.dataset.c) { PN.couleur = $('pn-couleur').value = e.target.dataset.c; } };
  $('pn-couleur').oninput = e => { PN.couleur = e.target.value; };
  document.querySelectorAll('input[name=pn-outil]').forEach(r => r.onchange = () => { PN.outil = r.value; });
  $('pn-taille').onchange = e => { PN.taille = +e.target.value; };
  $('pn-annuler').onclick = pnAnnuler; $('pn-refaire').onclick = pnRefaire;
  $('pn-fermer').onclick = () => peindreFermer(false);
  $('pn-terminer').onclick = () => agir($('pn-terminer'), peindreTerminer);
  $('pn-places').onchange = () => pnDessinerCarte();
  $('pn-face').onclick = () => { PN.yaw = 0; PN.pitch = 0.1; pnDessiner(); };
  $('pn-cote').onclick = () => { PN.yaw = Math.PI / 2; PN.pitch = 0.1; pnDessiner(); };
  $('pn-dos').onclick = () => { PN.yaw = Math.PI; PN.pitch = 0.1; pnDessiner(); };
  $('pn-dessus').onclick = () => { PN.yaw = 0; PN.pitch = 1.35; pnDessiner(); };
  $('pn-png').onclick = () => { const a = document.createElement('a'); a.href = PN.img.toDataURL('image/png'); a.download = PN.nom + '.png'; a.click(); };
  $('pn-importer').onclick = () => $('pn-fichier').click();
  $('pn-fichier').onchange = async e => { const f = e.target.files[0]; e.target.value = ''; if (!f) return;
    const im = await chargerImage(URL.createObjectURL(f)).catch(() => null); if (!im) { toast('Image illisible.'); return; }
    pnMemo(); const x = PN.img.getContext('2d'); x.imageSmoothingEnabled = false; x.clearRect(0, 0, PN.N, PN.N); x.drawImage(im, 0, 0, PN.N, PN.N); pnTexture(); };
  $('pn-cuire').onclick = async () => { if (!confirm('Repartir des couleurs des formes ? La peinture faite est effacée (on peut l\'annuler).')) return;
    pnMemo(); await peintCuire(PN.img.getContext('2d'), PN.vueFormes, PN.N); pnTexture(); };
  $('pn-deplier').onclick = () => { pnMemo(); pnRedeplier(); };
  pnGlInit($('pn-vue')); pnSouris($('pn-vue')); pnCarteSouris($('pn-carte'));
  document.addEventListener('keydown', e => {
    if (!PN.ouvert || /INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) return;
    if ((e.ctrlKey || e.metaKey) && e.key === 'z') { e.preventDefault(); e.stopImmediatePropagation(); pnAnnuler(); }
    else if ((e.ctrlKey || e.metaKey) && e.key === 'y') { e.preventDefault(); e.stopImmediatePropagation(); pnRefaire(); }
    else if (e.key === 'Escape') peindreFermer(false);
  }, true);
}
// un nouveau dépliage : chaque face emporte sa peinture à sa nouvelle place (les nouvelles faces partent de leur couleur)
async function pnRedeplier() {
  const avant = PN.formes.map(s => (s.ilots || []).slice()), vieille = document.createElement('canvas');
  vieille.width = vieille.height = PN.N; vieille.getContext('2d').drawImage(PN.img, 0, 0);
  peintDeplier(PN.formes, PN.N); PN.formes.forEach(s => { s.peinture = 'peintures/' + PN.nom + '.png'; });
  pnPreparer();
  await peintCuire(PN.base.getContext('2d'), PN.vueFormes, PN.N);
  const x = PN.img.getContext('2d'); x.imageSmoothingEnabled = false;
  x.clearRect(0, 0, PN.N, PN.N); x.drawImage(PN.base, 0, 0);
  PN.formes.forEach((s, i) => (s.ilots || []).forEach((R, k) => { const A = avant[i] && avant[i][k]; if (R && A) x.drawImage(vieille, A[0], A[1], A[2], A[3], R[0], R[1], R[2], R[3]); }));
  pnTexture(); pnEtat();
}

// ---------------------------------------------------------------- l'historique de la peinture
function pnMemo() { const x = PN.img.getContext('2d'); PN.hist.push({px: x.getImageData(0, 0, PN.N, PN.N), formes: JSON.stringify(PN.formes)}); if (PN.hist.length > 40) PN.hist.shift(); PN.futur = []; PN.change = true; pnEtat(); }
function pnPrendre(e) { PN.img.getContext('2d').putImageData(e.px, 0, 0); if (e.formes !== JSON.stringify(PN.formes)) { PN.formes = JSON.parse(e.formes); pnPreparer(); } pnTexture(); }
function pnActuel() { return {px: PN.img.getContext('2d').getImageData(0, 0, PN.N, PN.N), formes: JSON.stringify(PN.formes)}; }
function pnAnnuler() { if (!PN.hist.length) return; PN.futur.push(pnActuel()); pnPrendre(PN.hist.pop()); pnEtat(); }
function pnRefaire() { if (!PN.futur.length) return; PN.hist.push(pnActuel()); pnPrendre(PN.futur.pop()); pnEtat(); }
function pnEtat() {
  $('pn-annuler').disabled = !PN.hist.length; $('pn-refaire').disabled = !PN.futur.length;
  const n = PN.formes.reduce((s, f) => s + (f.ilots || []).filter(Boolean).length, 0);
  $('pn-info').textContent = PN.formes.length + ' formes, ' + n + ' faces dépliées' + (PN.change ? ' · pas encore envoyée' : '');
}

// ---------------------------------------------------------------- l'aperçu 3D (sa propre texture : l'image qu'on peint)
function pnGlInit(cv) {
  const gl = cv.getContext('webgl', {antialias: true, preserveDrawingBuffer: true});
  if (!gl) return;
  const vs = 'attribute vec3 p; attribute vec3 n; attribute vec3 c; attribute vec3 t; uniform mat4 mvp; varying vec3 vc; varying vec3 vt;' +
             'void main(){ vec3 l = normalize(vec3(0.4, 0.8, 0.6)); float d = max(dot(normalize(n), l), 0.0); vc = c * (0.5 + 0.55 * d); vt = t; gl_Position = mvp * vec4(p, 1.0); }';
  const fs = 'precision highp float; varying vec3 vc; varying vec3 vt; uniform sampler2D img;' +
             'void main(){ vec3 c = vc; if (vt.z > 0.5) { vec4 x = texture2D(img, vt.xy); if (x.a < 0.5) discard; c *= x.rgb; } gl_FragColor = vec4(min(c, 1.0), 1.0); }';
  const sh = (t, s) => { const o = gl.createShader(t); gl.shaderSource(o, s); gl.compileShader(o); return o; };
  const pr = gl.createProgram(); gl.attachShader(pr, sh(gl.VERTEX_SHADER, vs)); gl.attachShader(pr, sh(gl.FRAGMENT_SHADER, fs)); gl.linkProgram(pr);
  PN.gl = gl; PN.prog = pr; PN.buf = gl.createBuffer(); PN.tex = gl.createTexture();
}
function pnGlMaj() {
  const gl = PN.gl; if (!gl) return;
  const v = new Float32Array(PN.T.length * 36); let k = 0;
  for (const t of PN.T) {
    const [a, b, c, col, uv] = t, n = pnNormale(a, b, c), peint = !!t[6];
    [a, b, c].forEach((p, i) => { v.set(p, k); v.set(n, k + 3); v.set(col, k + 6);
      v[k + 9] = peint ? uv[2 * i] : 0; v[k + 10] = peint ? uv[2 * i + 1] : 0; v[k + 11] = peint ? 1 : 0; k += 12; });
  }
  gl.bindBuffer(gl.ARRAY_BUFFER, PN.buf); gl.bufferData(gl.ARRAY_BUFFER, v, gl.DYNAMIC_DRAW); PN.n = PN.T.length * 3;
}
function pnTexture() {
  const gl = PN.gl; if (gl) {
    gl.bindTexture(gl.TEXTURE_2D, PN.tex); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, PN.img);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
  }
  pnDessiner(); pnDessinerCarte();
}
function pnVP() {
  const cv = PN.gl.canvas, c = PN.cible;
  const oeil = [c[0] + Math.sin(PN.yaw) * Math.cos(PN.pitch) * PN.dist, c[1] + Math.sin(PN.pitch) * PN.dist, c[2] + Math.cos(PN.yaw) * Math.cos(PN.pitch) * PN.dist];
  return {vp: mmul(perspective(0.75, cv.width / cv.height, 0.05, 50), regarder(oeil, c)), oeil};
}
function pnDessiner() {
  const gl = PN.gl; if (!gl || !PN.ouvert) return;
  const cv = gl.canvas; gl.viewport(0, 0, cv.width, cv.height); gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
  gl.clearColor(1, 0.98, 0.94, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  gl.useProgram(PN.prog); gl.uniformMatrix4fv(gl.getUniformLocation(PN.prog, 'mvp'), false, pnVP().vp);
  gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, PN.tex); gl.uniform1i(gl.getUniformLocation(PN.prog, 'img'), 0);
  gl.bindBuffer(gl.ARRAY_BUFFER, PN.buf);
  for (const [nom, off] of [['p', 0], ['n', 12], ['c', 24], ['t', 36]]) { const l = gl.getAttribLocation(PN.prog, nom); if (l < 0) continue; gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, 3, gl.FLOAT, false, 48, off); }
  gl.drawArrays(gl.TRIANGLES, 0, PN.n);
}
function pnDessinerCarte() {
  const cv = $('pn-carte'); if (!cv) return; const x = cv.getContext('2d'), k = cv.width / PN.N;
  x.imageSmoothingEnabled = false; x.clearRect(0, 0, cv.width, cv.height); x.drawImage(PN.img, 0, 0, cv.width, cv.height);
  if ($('pn-places').checked) { x.strokeStyle = 'rgba(0,0,0,.35)'; x.lineWidth = 1;
    for (const s of PN.formes) for (const R of s.ilots || []) if (R) x.strokeRect(R[0] * k + .5, R[1] * k + .5, R[2] * k - 1, R[3] * k - 1); }
}

// ---------------------------------------------------------------- viser : le triangle sous la souris (le plus proche)
function inv4(m) {
  const r = new Array(16), [a, b, c, d, e, f, g, h, i, j, k, l, mm, n, o, p] = m;
  r[0] = f*k*p - f*l*o - j*g*p + j*h*o + n*g*l - n*h*k; r[4] = -e*k*p + e*l*o + i*g*p - i*h*o - mm*g*l + mm*h*k;
  r[8] = e*j*p - e*l*n - i*f*p + i*h*n + mm*f*l - mm*h*j; r[12] = -e*j*o + e*k*n + i*f*o - i*g*n - mm*f*k + mm*g*j;
  r[1] = -b*k*p + b*l*o + j*c*p - j*d*o - n*c*l + n*d*k; r[5] = a*k*p - a*l*o - i*c*p + i*d*o + mm*c*l - mm*d*k;
  r[9] = -a*j*p + a*l*n + i*b*p - i*d*n - mm*b*l + mm*d*j; r[13] = a*j*o - a*k*n - i*b*o + i*c*n + mm*b*k - mm*c*j;
  r[2] = b*g*p - b*h*o - f*c*p + f*d*o + n*c*h - n*d*g; r[6] = -a*g*p + a*h*o + e*c*p - e*d*o - mm*c*h + mm*d*g;
  r[10] = a*f*p - a*h*n - e*b*p + e*d*n + mm*b*h - mm*d*f; r[14] = -a*f*o + a*g*n + e*b*o - e*c*n - mm*b*g + mm*c*f;
  r[3] = -b*g*l + b*h*k + f*c*l - f*d*k - j*c*h + j*d*g; r[7] = a*g*l - a*h*k - e*c*l + e*d*k + i*c*h - i*d*g;
  r[11] = -a*f*l + a*h*j + e*b*l - e*d*j - i*b*h + i*d*f; r[15] = a*f*k - a*g*j - e*b*k + e*c*j + i*b*g - i*c*f;
  const det = a * r[0] + b * r[4] + c * r[8] + d * r[12]; return r.map(v => v / det);
}
function pnViser(ev) {
  const cv = PN.gl.canvas, rc = cv.getBoundingClientRect();
  const nx = (ev.clientX - rc.left) / rc.width * 2 - 1, ny = 1 - (ev.clientY - rc.top) / rc.height * 2;
  const {vp} = pnVP(), iv = inv4(vp);
  const un = (z) => { const x = iv[0] * nx + iv[4] * ny + iv[8] * z + iv[12], y = iv[1] * nx + iv[5] * ny + iv[9] * z + iv[13], zz = iv[2] * nx + iv[6] * ny + iv[10] * z + iv[14], w = iv[3] * nx + iv[7] * ny + iv[11] * z + iv[15]; return [x / w, y / w, zz / w]; };
  const o = un(-1), f = un(1), dir = [f[0] - o[0], f[1] - o[1], f[2] - o[2]];
  let best = null;
  for (const t of PN.T) {
    if (!t[6]) continue;
    const [a, b, c] = t, e1 = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], e2 = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
    const p = [dir[1] * e2[2] - dir[2] * e2[1], dir[2] * e2[0] - dir[0] * e2[2], dir[0] * e2[1] - dir[1] * e2[0]];
    const det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2]; if (Math.abs(det) < 1e-12) continue;
    const s = [o[0] - a[0], o[1] - a[1], o[2] - a[2]], u = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) / det; if (u < 0 || u > 1) continue;
    const q = [s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]];
    const v = (dir[0] * q[0] + dir[1] * q[1] + dir[2] * q[2]) / det; if (v < 0 || u + v > 1) continue;
    const d = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) / det; if (d <= 0 || (best && d >= best.d)) continue;
    best = {d, t, u, v};
  }
  if (!best) return null;
  const {t, u, v} = best, w = 1 - u - v, uv = t[4];
  const P = [0, 1, 2].map(e => t[0][e] * w + t[1][e] * u + t[2][e] * v);
  const tx = Math.min(PN.N - 1, Math.floor((uv[0] * w + uv[2] * u + uv[4] * v) * PN.N)), ty = Math.min(PN.N - 1, Math.floor((uv[1] * w + uv[3] * u + uv[5] * v) * PN.N));
  let n = pnNormale(t[0], t[1], t[2]), Q = P;
  if (t[8]) { Q = [-P[0], P[1], P[2]]; n = [-n[0], n[1], n[2]]; }     // la copie du miroir : la peinture est celle de l'original
  return {P: Q, n, tx, ty, forme: t[7], ilot: t[9], R: t[6]};
}

// ---------------------------------------------------------------- peindre
function pnCouleurRGBA() { const c = hexRGB(PN.couleur); return [c[0] * 255, c[1] * 255, c[2] * 255, 255]; }
function pnAppliquer(h) {
  const x = PN.img.getContext('2d'), N = PN.N, im = x.getImageData(0, 0, N, N), d = im.data;
  const base = PN.base.getContext('2d').getImageData(0, 0, N, N).data, gomme = PN.outil === 'gomme', col = pnCouleurRGBA();
  const poser = o => { for (let e = 0; e < 4; e++) d[o * 4 + e] = gomme ? base[o * 4 + e] : col[e]; };
  if (PN.outil === 'face' || PN.outil === 'forme') {
    const places = PN.outil === 'face' ? [h.R] : (PN.formes[h.forme].ilots || []).filter(Boolean);
    for (const R of places) for (let y = R[1]; y < R[1] + R[3]; y++) for (let X = R[0]; X < R[0] + R[2]; X++) poser(y * N + X);
  } else {
    poser(h.ty * N + h.tx);
    const r = PN.taille / 100;
    if (r > 0) {
      const P = h.P, n = h.n, r2 = r * r;
      for (let o = 0; o < N * N; o++) {
        if (PN.own[o] < 0) continue;
        const dx = PN.pos[o * 3] - P[0], dy = PN.pos[o * 3 + 1] - P[1], dz = PN.pos[o * 3 + 2] - P[2];
        if (dx * dx + dy * dy + dz * dz > r2) continue;
        if (PN.nrm[o * 3] * n[0] + PN.nrm[o * 3 + 1] * n[1] + PN.nrm[o * 3 + 2] * n[2] < -0.3) continue;    // pas de l'autre côté
        poser(o);
      }
    }
  }
  x.putImageData(im, 0, 0); PN.change = true;
}
function pnPipette(tx, ty) {
  const p = PN.img.getContext('2d').getImageData(tx, ty, 1, 1).data;
  PN.couleur = $('pn-couleur').value = '#' + [p[0], p[1], p[2]].map(v => v.toString(16).padStart(2, '0')).join('');
}
function pnSouris(cv) {
  let bas = null;
  cv.onpointerdown = e => {
    cv.setPointerCapture(e.pointerId);
    const tourner = e.button === 2 || e.shiftKey, bouger = e.button === 1 || e.altKey;
    bas = {x: e.clientX, y: e.clientY, yaw: PN.yaw, pitch: PN.pitch, c: PN.cible.slice(), tourner, bouger, peint: !tourner && !bouger};
    if (bas.peint) {
      const h = pnViser(e); if (!h) { bas.peint = false; bas.tourner = true; return; }
      if (PN.outil === 'pipette') { pnPipette(h.tx, h.ty); bas = null; return; }
      pnMemo(); pnAppliquer(h); pnTexture(); bas.dernier = [e.clientX, e.clientY];
    }
  };
  cv.onpointermove = e => {
    if (!bas) return;
    const dx = e.clientX - bas.x, dy = e.clientY - bas.y;
    if (bas.peint) {
      if (PN.outil !== 'pinceau' && PN.outil !== 'gomme') return;
      const [lx, ly] = bas.dernier, pas = Math.max(1, Math.ceil(Math.hypot(e.clientX - lx, e.clientY - ly) / 3));
      for (let k = 1; k <= pas; k++) { const h = pnViser({clientX: lx + (e.clientX - lx) * k / pas, clientY: ly + (e.clientY - ly) * k / pas}); if (h) pnAppliquer(h); }
      bas.dernier = [e.clientX, e.clientY]; pnTexture(); return;
    }
    if (bas.bouger) { const k = PN.dist / 500; PN.cible = [bas.c[0] - Math.cos(PN.yaw) * dx * k, bas.c[1] + dy * k, bas.c[2] + Math.sin(PN.yaw) * dx * k]; }
    else { PN.yaw = bas.yaw - dx * 0.01; PN.pitch = Math.max(-1.4, Math.min(1.4, bas.pitch + dy * 0.01)); }
    pnDessiner();
  };
  cv.onpointerup = () => { if (bas && bas.peint) pnEtat(); bas = null; };
  cv.oncontextmenu = e => e.preventDefault();
  cv.onwheel = e => { e.preventDefault(); PN.dist = Math.max(0.3, Math.min(12, PN.dist * (e.deltaY > 0 ? 1.1 : 0.9))); pnDessiner(); };
}
// sur l'image dépliée : point par point (la taille du pinceau en points : 1 + taille / 2)
function pnCarteSouris(cv) {
  let bas = false;
  const point = e => { const rc = cv.getBoundingClientRect(); return [Math.floor((e.clientX - rc.left) / rc.width * PN.N), Math.floor((e.clientY - rc.top) / rc.height * PN.N)]; };
  const peindre = (X, Y) => {
    if (X < 0 || Y < 0 || X >= PN.N || Y >= PN.N) return;
    const x = PN.img.getContext('2d'), r = PN.outil === 'pinceau' || PN.outil === 'gomme' ? Math.floor(PN.taille / 4) : 0;
    if (PN.outil === 'gomme') x.drawImage(PN.base, X - r, Y - r, 2 * r + 1, 2 * r + 1, X - r, Y - r, 2 * r + 1, 2 * r + 1);
    else { x.fillStyle = PN.couleur; x.fillRect(X - r, Y - r, 2 * r + 1, 2 * r + 1); }
    PN.change = true;
  };
  cv.onpointerdown = e => {
    const [X, Y] = point(e);
    if (PN.outil === 'pipette') { pnPipette(Math.max(0, Math.min(PN.N - 1, X)), Math.max(0, Math.min(PN.N - 1, Y))); return; }
    if (PN.outil === 'face' || PN.outil === 'forme') {          // remplir : la place (ou la forme) sous la souris
      const o = PN.own[Y * PN.N + X]; if (o === undefined || o < 0) return;
      pnMemo(); const f = Math.floor(o / 8), k = o % 8; pnAppliquer({forme: f, R: PN.formes[f].ilots[k]}); pnTexture(); pnEtat(); return;
    }
    cv.setPointerCapture(e.pointerId); bas = true; pnMemo(); peindre(X, Y); pnTexture();
  };
  cv.onpointermove = e => { if (!bas) return; const [X, Y] = point(e); peindre(X, Y); pnTexture(); };
  cv.onpointerup = () => { if (bas) pnEtat(); bas = false; };
}
