// lumieres3d.js : la page « Ombres et lumières » (admin, et atelier par le même menu ; idées 3 et 4 choisies par steve, 2026-12-22).
// Les réglages de contenu/eclairage.json (lus par source/eclairage.h) avec un aperçu : un petit coin de village en vraie 3D
// (maison, arbres, lampadaire, lanterne, feu de camp, et le modèle choisi dans la liste) dont on fait passer l'heure.
// L'aperçu refait les calculs du jeu : soleilDirection et allumeHeure d'eclairage.h, l'ombre et les lampes de FS3D (rendu.h) ;
// un changement là-bas se refait ici. Tout ce qui est « lumineux » (0,5 et plus) dans un modèle éclaire, sans rien régler :
// « decors » du fichier ne garde que ce qu'on a choisi pour un modèle (rayon, force, couleur, vacille, quand).
'use strict';
const LU = {j: null, version: '', change: false, h: 21, joue: false, modeles: {}, noms: [], choisi: 'lampadaire', yaw: .45, pitch: .5, dist: 11, cible: [0, .8, 0],
            gl: null, lumieres: [], sale: true, t0: 0};
// les réglages d'ensemble : [groupe, clé, nom, min, max, pas, valeur du jeu, aide]
const LU_CHAMPS = [
  ['Les ombres', [['ombres', 'force', 'Le jour', 0, 1, .05, .85, 'de rien à très marquées'], ['ombres', 'nuit', 'La nuit (clair de lune)', 0, 1, .05, .45], ['ombres', 'interieur', 'Dans les maisons', 0, 1, .05, .45],
    ['ombres', 'longueur', 'Longueur', .4, 2, .1, 1, 'plus grand : des ombres plus longues'], ['ombres', 'tourne', 'Tournent avec l\'heure', 'oui', , , true]]],
  ['La nuit', [['nuit', 'penombre', 'Plus sombre', 0, .7, .05, .1, 'la nuit plus sombre fait ressortir les lampes'], ['nuit', 'teinte', 'Couleur de la nuit', 'couleur', , , '#6a6ab8']]],
  ['Les fenêtres', [['fenetres', 'force', 'Force', 0, 2, .05, 1], ['fenetres', 'rayon', 'Portée (m)', .5, 5, .1, 1.7], ['fenetres', 'couleur', 'Couleur', 'couleur?', , , '', 'sans couleur : celle de la vitre du modèle'],
    ['fenetres', 'allumage', 'S\'allument vers', 15, 22, .5, 18.5, 'heure du jeu'], ['fenetres', 'extinction', 'On se couche vers', 20, 24, .5, 23, 'heure du jeu'], ['fenetres', 'dorment', 'Éteintes en pleine nuit', 0, .8, .05, .35, '0,35 : un tiers des fenêtres']]],
  ['Lampadaires, lanternes et feux', [['lampes', 'force', 'Force', 0, 2, .05, 1], ['lampes', 'rayon', 'Portée (m)', 1, 10, .2, 4.2, 'pour les modèles sans réglage à eux'], ['lampes', 'halo', 'Halo autour', 0, 2, .1, 1]]],
  ['Dans les maisons', [['interieurs', 'force', 'Lampes et cheminées', 0, 2, .05, .75], ['interieurs', 'penombre', 'Pénombre du soir', 0, .7, .02, .28], ['interieurs', 'jour', 'Lampes en plein jour', 0, 1, .05, .25]]],
  ['Les lucioles', [['lucioles', 'nombre', 'Le soir, partout', 0, 60, 1, 16], ['lucioles', 'foret', 'Dans les bois à lucioles', 0, 60, 1, 34], ['lucioles', 'couleur', 'Couleur', 'couleur', , , '#e6ff8c'], ['lucioles', 'force', 'Force', 0, 2, .05, .55]]],
  ['L\'Animone Flamme ou Étincelle qui vous suit', [['suiveur', 'actif', 'Éclaire autour de lui', 'oui', , , true], ['suiveur', 'rayon', 'Portée (m)', 1, 8, .2, 3.2], ['suiveur', 'force', 'Force', 0, 2, .05, .6]]]];
const luVal = (g, k, d) => { const v = LU.j && LU.j[g] && LU.j[g][k]; return v === undefined || v === null ? d : v; };
const luBorne = (x, a, b) => Math.max(a, Math.min(b, x));

async function lumieresCharger() {
  luSection(); if (LU.change) { luDessinerTout(); return; }
  const [e, d, m] = await Promise.all(['eclairage.json', 'decors3d.json', 'meubles3d.json'].map(chemin => api('atelier/lire', {chemin})));
  LU.j = e.donnees; LU.version = e.version; LU.j.decors = LU.j.decors || {}; LU.modeles = {};
  for (const x of d.donnees.decors || []) LU.modeles[x.nom] = {titre: x.titre || x.nom, formes: x.formes || [], bat: !!x.batiment || /^(maison|nid|laboratoire|pagode|moulin|serre|phare|chalet|temple|chateau|cabane|tour|igloo|manoir|chaumiere|arene|bateau|usine|entrepot|chapelle|gare|auberge|boutique)/.test(x.nom)};
  for (const x of m.donnees.meubles || []) if (!LU.modeles[x.sorte]) LU.modeles[x.sorte] = {titre: (x.titre || x.nom || x.sorte), formes: x.formes || [], meuble: true};
  LU.noms = Object.keys(LU.modeles).filter(n => LU.j.decors[n] || LU.modeles[n].formes.some(f => +f.lum >= .5)).sort((a, b) => LU.modeles[a].titre.localeCompare(LU.modeles[b].titre, 'fr'));
  if (!LU.noms.includes(LU.choisi)) LU.choisi = LU.noms[0] || '';
  luDessinerTout();
}
function luDessinerTout() { luReglages(); luListe(); luFiche(); luEtat(); LU.sale = true; luDessiner(); }
function luChange() { LU.change = true; luEtat(); LU.sale = true; luDessiner(); }
function luEtat() { $('lu-enr').disabled = !LU.change; $('lu-etat').textContent = LU.change ? 'Des changements ne sont pas enregistrés.' : ''; }

// ---------------------------------------------------------------- la page
function luSection() {
  const z = $('p-lumieres'); if (z.dataset.pret) return; z.dataset.pret = 1;
  z.innerHTML = `<div class="carte"><div class="ligne"><button class="b" id="lu-enr" disabled>Enregistrer</button><button class="b gris" id="lu-ann">Annuler mes changements</button>
      <button class="b gris" id="lu-rel">Remettre les réglages du jeu</button><span class="leg" id="lu-etat"></span></div>
    <p class="leg">Tout ce qui est lumineux dans un modèle (vitre, lampe, feu, champignon) éclaire autour de lui. Une fois enregistré, c'est un brouillon : « Publier » l'envoie aux joueurs.
      Pour une seule carte, ou pour poser une lumière quelque part : atelier → Cartes. Chaque joueur peut alléger les ombres et les lumières dans ses options.</p></div>
    <div class="lu"><div><div class="carte"><canvas id="lu-vue"></canvas>
      <div class="ligne"><b id="lu-heure" style="width:4em"></b><input type="range" id="lu-h" min="0" max="23.9" step="0.1" aria-label="Heure de l'aperçu"><button class="b gris petit" id="lu-joue">▶ Faire passer la journée</button></div>
      <div class="ligne">${[[8, 'Matin'], [13, 'Midi'], [18.5, 'Fin du jour'], [21, 'Soir'], [2, 'Pleine nuit']].map(([h, t]) => `<button class="b gris petit" data-lu-h="${h}">${t}</button>`).join('')}
        <span class="leg">Glisser : tourner ; molette : zoomer.</span></div></div>
      <div class="carte"><h2>Chaque modèle</h2><div class="ligne"><select id="lu-liste" size="9" style="flex:1; min-width:200px"></select><div id="lu-fiche" style="flex:2; min-width:260px"></div></div></div></div>
    <div id="lu-reg"></div></div>`;
  $('lu-h').value = LU.h; $('lu-h').oninput = e => { LU.h = +e.target.value; luDessiner(); };
  z.querySelectorAll('[data-lu-h]').forEach(b => b.onclick = () => { LU.h = +b.dataset.luH; LU.joue = false; luDessiner(); });
  $('lu-joue').onclick = () => { LU.joue = !LU.joue; LU.t0 = 0; luDessiner(); };
  $('lu-liste').onchange = e => { LU.choisi = e.target.value; luFiche(); LU.sale = true; luDessiner(); };
  $('lu-enr').onclick = () => agir($('lu-enr'), async () => { const r = await api('atelier/ecrire', {chemin: 'eclairage.json', donnees: LU.j, version: LU.version});
    LU.version = r.version; LU.change = false; toast('Enregistré en brouillon. « Publier » l\'enverra aux joueurs.'); if (typeof direAtelier === 'function') direAtelier(); }).then(luEtat);
  $('lu-ann').onclick = () => { if (LU.change && !confirm('Oublier les changements pas encore enregistrés ?')) return; LU.change = false; lumieresCharger().catch(e => toast(e.message)); };
  $('lu-rel').onclick = async () => { if (!confirm('Remettre les ombres et les lumières comme dans la Release installée ?')) return;
    try { await api('atelier/release', {chemin: 'eclairage.json'}); LU.change = false; await lumieresCharger(); toast('Remis comme dans la Release.'); } catch (e) { toast(e.message); } };
  window.addEventListener('beforeunload', e => { if (LU.change) { e.preventDefault(); e.returnValue = ''; } });
  const cv = $('lu-vue'); let bas = null;
  cv.onpointerdown = e => { bas = [e.clientX, e.clientY, LU.yaw, LU.pitch]; cv.setPointerCapture(e.pointerId); };
  cv.onpointermove = e => { if (!bas) return; LU.yaw = bas[2] - (e.clientX - bas[0]) * .008; LU.pitch = luBorne(bas[3] + (e.clientY - bas[1]) * .008, .12, 1.4); luDessiner(); };
  cv.onpointerup = cv.onpointercancel = () => { bas = null; };
  cv.addEventListener('wheel', e => { e.preventDefault(); LU.dist = luBorne(LU.dist * (e.deltaY > 0 ? 1.1 : .9), 3, 22); luDessiner(); }, {passive: false});
  new ResizeObserver(() => luDessiner()).observe(cv);
}
// un champ : curseur, case à cocher ou couleur ; lire() et ecrire(v) (undefined : enlever)
function luChamp(nom, genre, mn, mx, pas, def, aide, lire, ecrire) {
  const l = document.createElement('div'); l.className = 'lu-l'; const v = lire(), id = 'lu-c' + (luChamp.n = (luChamp.n || 0) + 1);
  const fr = x => String(Math.round(x * 100) / 100).replace('.', ',');
  if (genre === 'oui') l.innerHTML = `<label for="${id}">${esc(nom)}</label><input type="checkbox" id="${id}" ${v ? 'checked' : ''}>`;
  else if (genre === 'couleur' || genre === 'couleur?') l.innerHTML = `<label for="${id}">${esc(nom)}</label><input type="color" id="${id}" value="${/^#[0-9a-f]{6}$/i.test(v) ? v : '#ffd98a'}">` +
    (genre === 'couleur?' ? `<button class="b gris petit" ${v ? '' : 'disabled'}>Celle du modèle</button>` : '');
  else l.innerHTML = `<label for="${id}">${esc(nom)}</label><input type="range" id="${id}" min="${mn}" max="${mx}" step="${pas}" value="${v}"><output>${fr(v)}</output>`;
  if (aide) l.title = aide, l.insertAdjacentHTML('beforeend', `<span class="leg">${esc(aide)}</span>`);
  const i = l.querySelector('input'), o = l.querySelector('output'), b = l.querySelector('button');
  i.oninput = () => { ecrire(genre === 'oui' ? i.checked : i.type === 'color' ? i.value : +i.value); if (o) o.textContent = fr(+i.value); if (b) b.disabled = false; luChange(); };
  if (b) b.onclick = () => { ecrire(undefined); b.disabled = true; luChange(); };
  return l;
}
function luReglages() {
  const z = $('lu-reg'); z.innerHTML = '';
  for (const [titre, champs] of LU_CHAMPS) { const c = document.createElement('div'); c.className = 'carte'; c.innerHTML = '<h2>' + esc(titre) + '</h2>';
    for (const [g, k, nom, mn, mx, pas, def, aide] of champs) c.append(luChamp(nom, typeof mn === 'string' ? mn : 'nombre', mn, mx, pas, def, aide, () => luVal(g, k, def),
      v => { (LU.j[g] = LU.j[g] || {})[k] = v === undefined ? '' : v; }));
    z.append(c); }
}
function luListe() {
  $('lu-liste').innerHTML = LU.noms.map(n => `<option value="${esc(n)}" ${n === LU.choisi ? 'selected' : ''}>${LU.j.decors[n] ? '● ' : ''}${esc(LU.modeles[n] ? LU.modeles[n].titre : n)}${LU.modeles[n] && LU.modeles[n].meuble ? ' (meuble)' : ''}</option>`).join('');
}
function luFiche() {
  const z = $('lu-fiche'), n = LU.choisi, M = LU.modeles[n]; z.innerHTML = ''; if (!M) return;
  const d = () => LU.j.decors[n] || {}, f = (k, v) => { const o = LU.j.decors[n] = LU.j.decors[n] || {}; if (v === undefined || v === '') delete o[k]; else o[k] = v; if (!Object.keys(o).length) delete LU.j.decors[n]; luListe(); };
  const def = M.bat ? [luVal('fenetres', 'rayon', 1.7), .8] : [luVal('lampes', 'rayon', 4.2), .9];
  z.innerHTML = '<b>' + esc(M.titre) + '</b> <span class="leg">' + (LU.j.decors[n] ? 'réglé ici' : 'comme les autres') + '</span>';
  // le rayon et la force s'écrivent ensemble : le jeu lit une force de 0,9 dès qu'un modèle a son réglage
  z.append(luChamp('Portée (m)', 'nombre', .5, 14, .1, def[0], '', () => d().rayon || def[0], v => f('rayon', v)),
    luChamp('Force', 'nombre', 0, 3, .05, def[1], '', () => d().force ?? (LU.j.decors[n] ? .9 : def[1]), v => f('force', v)),
    luChamp('Couleur', 'couleur?', 0, 0, 0, '', '', () => d().couleur || '', v => f('couleur', v)),
    luChamp('Vacille comme une flamme', 'oui', 0, 0, 0, false, '', () => !!d().vacille, v => f('vacille', v || undefined)));
  const q = document.createElement('div'); q.className = 'lu-l';
  q.innerHTML = '<label for="lu-q">Éclaire</label><select id="lu-q" style="width:auto">' + [['', 'comme d\'habitude'], ['soir', 'seulement le soir'], ['toujours', 'tout le temps'], ['jamais', 'jamais (éteint)']].map(([k, t]) => `<option value="${k}" ${(d().quand || '') === k ? 'selected' : ''}>${t}</option>`).join('') + '</select>';
  q.lastChild.onchange = e => { f('quand', e.target.value); luChange(); }; z.append(q);
  const b = document.createElement('button'); b.className = 'b gris petit'; b.textContent = 'Comme les autres'; b.disabled = !LU.j.decors[n];
  b.onclick = () => { delete LU.j.decors[n]; luListe(); luFiche(); luChange(); }; z.append(b);
}

// ---------------------------------------------------------------- les calculs du jeu (eclairage.h)
function luSoleil(h) {
  const n = v => { const l = Math.hypot(...v); return v.map(x => x / l); }; if (luVal('ombres', 'tourne', true) === false) return n([.5, 1, .42]);
  const t = h >= 6 && h < 21 ? (h - 6) / 15 : (h < 6 ? h + 3 : h - 21) / 9, a = Math.PI * (.1 + .8 * luBorne(t, 0, 1));
  return n([Math.cos(a) * .85, (.5 + .55 * Math.sin(a)) / luVal('ombres', 'longueur', 1), .42]);
}
const luNuit = h => h >= 21.5 || h < 5.5 ? 1 : h < 7.5 ? (7.5 - h) / 2 : h >= 19 ? (h - 19) / 2.5 : 0;
function luAllume(h) {
  const A = luVal('fenetres', 'allumage', 18.5), X = luVal('fenetres', 'extinction', 23), d = luVal('fenetres', 'dorment', .35);
  if (h >= A - .5) return Math.min(luBorne((h - A + .5) / 1.5, 0, 1), h > X ? 1 - d * luBorne(h - X, 0, 1) : 1);
  return h < 5 ? 1 - d : luBorne((7.5 - h) / 2.5, 0, 1) * (1 - d);
}
const luHache = (x, y, z) => { const s = Math.sin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453; return s - Math.floor(s); };

// le coin de village : [modèle, x, z, angle]
function luScene() {
  const S = [['maison', -2.6, -2.2, 0], ['arbre', 1.4, -3.6, 0], ['cerisier', 3.6, -2.6, 0], ['sapin', -5.6, -3.2, 0], ['lampadaire', .3, -.9, 0], ['lanterne-pierre', -4.6, .9, 0], ['feu-de-camp', 2.8, 1.1, 0], ['buisson', -5.4, 2.4, 0], ['fleurs-roses', 1.2, 2.6, 0], ['banc', 4.4, .2, 0]];
  if (!S.some(s => s[0] === LU.choisi)) { if (LU.modeles[LU.choisi] && LU.modeles[LU.choisi].bat) S[0][0] = LU.choisi; else S.push([LU.choisi, -.9, 1.7, 0]); }
  return S;
}
function luConstruire() {
  const gl = LU.gl, v = [], L = []; LU.lumieres = L;
  const poser = (T, m, lum) => { for (const [a0, b0, c0, col, uv, tx] of T) { const P = [pt(m, a0), pt(m, b0), pt(m, c0)], [a, b, c] = P;
    const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], w = [c[0] - a[0], c[1] - a[1], c[2] - a[2]], n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]];
    P.forEach((p, i) => v.push(...p, ...n, ...col, uv ? uv[2 * i] : 0, uv ? uv[2 * i + 1] : 0, uv && tx >= 0 ? tx : -1, lum)); } };
  for (let i = -9; i < 9; i++) for (let k = -9; k < 9; k++) { const c = Math.abs(i - .5) < 1 && k > -2 ? [.86, .74, .52] : (i + k) & 1 ? [.47, .77, .36] : [.51, .81, .4];
    poser([[[i, 0, k], [i, 0, k + 1], [i + 1, 0, k + 1], c], [[i, 0, k], [i + 1, 0, k + 1], [i + 1, 0, k], c]], ident(), 0); }
  for (const [nom, x, z, a] of luScene()) {
    const M = LU.modeles[nom]; if (!M) continue; const m = mmul(trans([x, 0, z]), rotY(a)), d = LU.j.decors[nom], prem = L.length;
    const soir = !M.meuble && (d && d.quand === 'soir' || !(d && d.quand) && /lamp|lantern|guirlande/.test(nom)), eteint = d && d.quand === 'jamais';
    for (const f of M.formes) { let lum = +f.lum || 0;
      if (lum >= .5) { if (eteint) lum = 0; else for (let k = 0; k < (f.miroir ? 2 : 1); k++) {
        const p0 = (f.pos || [0, 0, 0]).slice(), t = f.taille || [.1, .1, .1], r = (f.rot || [0, 0, 0]).slice(); if (k) { p0[0] = -p0[0]; r[1] = -r[1]; r[2] = -r[2]; }
        const p = pt(m, p0); let n = [0, 0];
        if (M.bat) { const mince = t[0] < t[1] * .45 && t[0] < t[2] * .6 ? 0 : t[2] < t[1] * .45 && t[2] < t[0] * .6 ? 2 : -1, dx = p[0] - x, dz = p[2] - z;
          if (mince >= 0) { const g = r[1] * Math.PI / 180 + a; n = mince ? [Math.sin(g), Math.cos(g)] : [Math.cos(g), -Math.sin(g)]; if (n[0] * dx + n[1] * dz < 0) n = n.map(q => -q); }
          else if (dx * dx + dz * dz > .5) { const l = Math.hypot(dx, dz); n = [dx / l, dz / l]; } }
        const fen = !!(n[0] || n[1]), pareil = L.slice(prem).find(o => !M.bat || Math.hypot(o.p[0] - p[0], o.p[1] - p[1], o.p[2] - p[2]) < .62 && o.n[0] * n[0] + o.n[1] * n[1] >= (fen ? .7 : 0));
        if (pareil) { pareil.p = pareil.p.map((q, i) => q + (p[i] - q) / (pareil.k + 1)); pareil.k++; if (pareil.seuil >= 0) lum = -pareil.seuil; continue; }
        const seuil = fen ? .2 + .79 * luHache(Math.floor(p[0] * 3), Math.floor(p[2] * 3), Math.floor(p[1] * 2)) : soir || M.bat ? .1 : -1, c = hexRGB(f.couleur), cm = Math.max(...c, .01);
        const vc = luVal('fenetres', 'couleur', ''), coul = d && d.couleur ? hexRGB(d.couleur) : fen && vc ? hexRGB(vc) : c.map(q => q / cm);
        L.push({p, n, k: 1, seuil, c: coul, r: d && d.rayon || (fen ? luVal('fenetres', 'rayon', 1.7) : M.bat ? 5.5 : luVal('lampes', 'rayon', 4.2)), vacille: !!(d && d.vacille), i: L.length,
          f: (d ? d.force ?? .9 : fen ? .8 : .9) * (fen ? luVal('fenetres', 'force', 1) : luVal('lampes', 'force', 1))});
        if (seuil >= 0) lum = -seuil; } }
      poser(formesTriangles([f], -1, false, false, f.lien ? -1 : undefined), m, lum); }
  }
  gl.bindBuffer(gl.ARRAY_BUFFER, LU.buf); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(v), gl.DYNAMIC_DRAW); LU.n = v.length / 13; LU.sale = false;
}

// ---------------------------------------------------------------- le dessin : la vue du soleil (profondeur), puis la scène
const LU_MAX = 24;
function luGlInit() {
  const cv = $('lu-vue'), gl = cv.getContext('webgl', {preserveDrawingBuffer: true, antialias: true});
  if (!gl) { cv.replaceWith(Object.assign(document.createElement('p'), {textContent: 'Ce navigateur ne sait pas faire de WebGL : pas d\'aperçu.'})); LU.gl = null; LU.sans = true; return; }
  const prog = (vs, fs) => { const sh = (t, s) => { const o = gl.createShader(t); gl.shaderSource(o, s); gl.compileShader(o); if (!gl.getShaderParameter(o, gl.COMPILE_STATUS)) console.error(gl.getShaderInfoLog(o)); return o; };
    const p = gl.createProgram(); gl.attachShader(p, sh(gl.VERTEX_SHADER, vs)); gl.attachShader(p, sh(gl.FRAGMENT_SHADER, fs)); gl.bindAttribLocation(p, 0, 'p'); gl.linkProgram(p); p.u = n => gl.getUniformLocation(p, n); return p; };
  LU.gl = gl; LU.buf = gl.createBuffer();
  LU.po = prog('attribute vec3 p; uniform mat4 s; varying float z; void main(){ gl_Position = s * vec4(p, 1.0); z = gl_Position.z * 0.5 + 0.5; }',
    'precision highp float; varying float z; void main(){ vec4 e = fract(clamp(z, 0.0, 0.9999) * vec4(1.0, 255.0, 65025.0, 16581375.0)); gl_FragColor = e - e.yzww * vec4(1.0/255.0, 1.0/255.0, 1.0/255.0, 0.0); }');
  LU.pr = prog('attribute vec3 p; attribute vec3 n; attribute vec3 c; attribute vec3 t; attribute float l; uniform mat4 mvp; uniform mat4 s; varying vec3 vp, vn, vc, vt, vs; varying float vl;' +
    'void main(){ vp = p; vn = n; vc = c; vt = t; vl = l; vs = (s * vec4(p, 1.0)).xyz * 0.5 + 0.5; gl_Position = mvp * vec4(p, 1.0); }',
    'precision highp float; varying vec3 vp, vn, vc, vt, vs; varying float vl; uniform sampler2D atlas, carte; uniform vec3 soleil, soleilC, ciel, sol; uniform float force, allume, nuit; uniform vec4 lp[' + LU_MAX + ']; uniform vec3 lc[' + LU_MAX + ']; uniform vec2 ln[' + LU_MAX + '];' +
    'float lit(vec2 q){ return step(vs.z - 0.0025, dot(texture2D(carte, (q + 0.5) / 2048.0), vec4(1.0, 1.0/255.0, 1.0/65025.0, 1.0/16581375.0))); }' +
    'float ombre(){ if (max(abs(vs.x - 0.5), abs(vs.y - 0.5)) > 0.495) return 1.0; vec2 q = vs.xy * 2048.0, b = floor(q), f = q - b; float r = 0.0;' +
    ' for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) { vec2 o = vec2(float(i), float(j)); vec2 w = vec2(i < 0 ? 1.0 - f.x : i > 0 ? f.x : 1.0, j < 0 ? 1.0 - f.y : j > 0 ? f.y : 1.0); r += lit(b + o) * w.x * w.y; } return r * 0.25; }' +
    'void main(){ vec3 n = normalize(vn), c = vc; float lum = vl;' +
    ' if (vt.z > -0.5) { float k = floor(vt.z + 0.5); vec2 o; float g; if (k > 255.5) { k -= 256.0; o = vec2(mod(k, 8.0), floor(k / 8.0)) * 256.0; g = 255.0; } else { o = vec2(mod(k, 16.0), floor(k / 16.0)) * 128.0; g = 127.0; }' +
    '  vec4 x = texture2D(atlas, (o + 0.5 + fract(vt.xy) * g) / 2048.0); if (x.a < 0.5) discard; c *= x.rgb; }' +
    ' if (lum < -0.001) { float on = smoothstep(-lum - 0.04, -lum + 0.04, allume); c = mix(c * 0.38 + vec3(0.22, 0.31, 0.38), c, on); lum = on; }' +
    ' float l0 = dot(n, soleil), l = 0.42 + 0.26 * smoothstep(0.14, 0.26, l0) + 0.32 * smoothstep(0.5, 0.7, l0); vec3 h = mix(sol, ciel, n.y * 0.5 + 0.5);' +
    ' float o = (l0 > 0.02 ? 1.0 - ombre() : 1.0) * force; l = mix(l, 0.16, o); h *= mix(vec3(1.0), vec3(0.86, 0.88, 0.96), o);' +
    ' vec3 col = c * (h * 0.55 + soleilC * l * 0.62); col = mix(col, c * (1.15 + nuit * 0.4), lum); vec3 L = vec3(0.0); float k = 0.0;' +
    ' for (int i = 0; i < ' + LU_MAX + '; i++) { if (lp[i].w <= 0.0) continue; float r = lp[i].w; vec2 e = vp.xz - lp[i].xz, q; vec2 d = ln[i];' +
    '  if (dot(d, d) > 0.0) { e -= d * r * 0.5; q = vec2(dot(e, d) / (r * 1.05), (e.x * -d.y + e.y * d.x) / (r * 0.82)); } else q = e / r;' +
    '  float a = max(1.0 - dot(q, q), 0.0); a *= a; vec3 vers = vec3(lp[i].x, 0.0, lp[i].z) - vec3(vp.x, 0.0, vp.z); L += lc[i] * a * clamp(0.72 + 0.28 * n.y + dot(n.xz, vers.xz / (length(vers) + 0.3)) * 0.6, 0.3, 1.35); }' +
    ' col += mix(c, vec3(dot(c, vec3(0.333))), 0.4) * L * nuit * (1.0 - lum) * (1.0 - smoothstep(1.5, 3.4, vp.y)) * clamp(1.08 - col, 0.0, 1.0); gl_FragColor = vec4(col, 1.0); }');
  LU.fb = gl.createFramebuffer(); LU.tex = gl.createTexture(); const rb = gl.createRenderbuffer();
  gl.bindTexture(gl.TEXTURE_2D, LU.tex); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 2048, 2048, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
  for (const [k, x] of [[gl.TEXTURE_MIN_FILTER, gl.NEAREST], [gl.TEXTURE_MAG_FILTER, gl.NEAREST], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, x);
  gl.bindFramebuffer(gl.FRAMEBUFFER, LU.fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, LU.tex, 0);
  gl.bindRenderbuffer(gl.RENDERBUFFER, rb); gl.renderbufferStorage(gl.RENDERBUFFER, gl.DEPTH_COMPONENT16, 2048, 2048); gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, rb);
  gl.bindFramebuffer(gl.FRAMEBUFFER, null); TEX3D.abonnes.push(() => luDessiner());
}
let luRaf = 0;
function luDessiner() { if (!luRaf) luRaf = requestAnimationFrame(t => { luRaf = 0; luImage(t); }); }
function luImage(t) {
  if (!LU.j || LU.sans || $('p-lumieres').classList.contains('cache')) return;
  if (!LU.gl) { luGlInit(); if (!LU.gl) return; }
  if (LU.joue) { if (LU.t0) LU.h = (LU.h + (t - LU.t0) / 1000 * 1.2) % 24; LU.t0 = t; }      // une journée en vingt secondes
  $('lu-h').value = LU.h; $('lu-heure').textContent = Math.floor(LU.h) + ' h ' + String(Math.floor(LU.h % 1 * 60)).padStart(2, '0'); $('lu-joue').textContent = LU.joue ? '❚❚ Arrêter' : '▶ Faire passer la journée';
  if (LU.sale) luConstruire();
  const gl = LU.gl, cv = gl.canvas, dpr = Math.min(2, window.devicePixelRatio || 1), l = Math.max(1, Math.round(cv.clientWidth * dpr)), h = Math.max(1, Math.round(cv.clientHeight * dpr)); if (cv.width !== l || cv.height !== h) { cv.width = l; cv.height = h; }
  // la vue du soleil : un repère (droite, haut, vers le soleil), 22 m de large
  const s = luSoleil(LU.h), n = luNuit(LU.h), D = 11, nx = Math.hypot(s[2], s[0]), X = [s[2] / nx, 0, -s[0] / nx], Y = [s[1] * X[2] - s[2] * X[1], s[2] * X[0] - s[0] * X[2], s[0] * X[1] - s[1] * X[0]], ms = ident();
  for (let i = 0; i < 3; i++) { ms[i * 4] = X[i] / D; ms[i * 4 + 1] = Y[i] / D; ms[i * 4 + 2] = -s[i] / 30; }
  const lier = (p, noms) => { gl.bindBuffer(gl.ARRAY_BUFFER, LU.buf); for (let i = 0; i < 6; i++) gl.disableVertexAttribArray(i);
    for (const [nom, k, o] of noms) { const a = gl.getAttribLocation(p, nom); if (a < 0) continue; gl.enableVertexAttribArray(a); gl.vertexAttribPointer(a, k, gl.FLOAT, false, 52, o); } };
  gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
  gl.bindFramebuffer(gl.FRAMEBUFFER, LU.fb); gl.viewport(0, 0, 2048, 2048); gl.clearColor(1, 1, 1, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  gl.useProgram(LU.po); gl.uniformMatrix4fv(LU.po.u('s'), false, ms); lier(LU.po, [['p', 3, 0]]); gl.drawArrays(gl.TRIANGLES, 0, LU.n);
  gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, l, h);
  const mel = (a, b, k) => a.map((x, i) => x + (b[i] - x) * k), soir = Math.max(0, 1 - Math.abs(LU.h - 19) / 1.6), pen = 1 - luVal('nuit', 'penombre', .1) * n, teinte = hexRGB(luVal('nuit', 'teinte', '#6a6ab8'));
  let ciel = mel(mel([.62, .84, .98], [.98, .72, .55], soir * .7), [.07, .09, .22], n), sc = mel(mel([1, .97, .88], [1, .78, .55], soir * .7), [.42, .46, .78], n); sc = mel(sc, teinte, .35 * n).map(x => x * pen);
  gl.clearColor(...ciel, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  const c = LU.cible, oeil = [c[0] + Math.sin(LU.yaw) * Math.cos(LU.pitch) * LU.dist, c[1] + Math.sin(LU.pitch) * LU.dist, c[2] + Math.cos(LU.yaw) * Math.cos(LU.pitch) * LU.dist], P = LU.pr;
  gl.useProgram(P); gl.uniformMatrix4fv(P.u('mvp'), false, mmul(perspective(.75, l / h, .1, 80), regarder(oeil, c))); gl.uniformMatrix4fv(P.u('s'), false, ms);
  gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, apAtlas(gl)); gl.uniform1i(P.u('atlas'), 0); gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, LU.tex); gl.uniform1i(P.u('carte'), 1);
  const bord = luVal('ombres', 'tourne', true) ? luBorne(Math.min(Math.abs(LU.h - 6), Math.abs(LU.h - 21)) * 2.5, 0, 1) : 1, al = luAllume(LU.h);
  gl.uniform3fv(P.u('soleil'), s); gl.uniform3fv(P.u('soleilC'), sc); gl.uniform3fv(P.u('ciel'), mel([.8, .9, 1], [.26, .3, .55], n).map(x => x * pen)); gl.uniform3fv(P.u('sol'), mel([.62, .6, .5], [.16, .17, .3], n).map(x => x * pen));
  gl.uniform1f(P.u('force'), (luVal('ombres', 'force', .85) * (1 - n) + luVal('ombres', 'nuit', .45) * n) * bord); gl.uniform1f(P.u('allume'), al); gl.uniform1f(P.u('nuit'), Math.max(n, al * .3));
  const lp = new Float32Array(LU_MAX * 4), lc = new Float32Array(LU_MAX * 3), ln = new Float32Array(LU_MAX * 2); let flamme = false;
  LU.lumieres.slice(0, LU_MAX).forEach((o, i) => { const on = o.seuil < 0 ? 1 : luBorne((al - o.seuil + .04) / .08, 0, 1), vac = o.vacille ? .88 + .08 * Math.sin(t * .0083 + i * 2.1) + .06 * Math.sin(t * .0137 + i) : 1; flamme = flamme || o.vacille && on > 0 && n > 0;
    lp.set([...o.p, on > 0 ? o.r : 0], i * 4); lc.set(o.c.map(x => x * o.f * on * vac), i * 3); ln.set(o.n, i * 2); });
  gl.uniform4fv(P.u('lp'), lp); gl.uniform3fv(P.u('lc'), lc); gl.uniform2fv(P.u('ln'), ln);
  lier(P, [['p', 3, 0], ['n', 3, 12], ['c', 3, 24], ['t', 3, 36], ['l', 1, 48]]); gl.drawArrays(gl.TRIANGLES, 0, LU.n);
  if (LU.joue || flamme) luDessiner();
}
