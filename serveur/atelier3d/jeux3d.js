/* jeux3d.js — la page « Place des Jeux » de l'atelier (steve, 2026-12-23 : des mini-jeux « réglables dans l'admin et l'atelier ») : contenu/jeux3d.json,
   lu par source/jeux3d.h. Un cadre par jeu, et le circuit de la course dessiné sur sa carte : on attrape les points, les obstacles et la place de chaque jeu.
   La courbe est celle du jeu (courseCourbe de source/jeux_course.h : Catmull-Rom, garder pareils). Les modèles (course-…, miam-…) : Modèles 3D → Décors. */
const JX_N3 = {a: 'Trois nombres : facile, normal, expert.'};
const JX_PALIERS = {n: 'Score pour le bronze, l\'argent, l\'or'}, JX_PRIX = {n: 'Prix du podium de la semaine', a: 'Une ligne par place (1er, 2e, 3e) : « objet:nombre ». Aucune ligne : pas de classement.'};
const JX_COMMUN = {nom: {n: 'Nom'}, aide: {n: 'Explication', a: 'Affichée avant de jouer.'}, carte: {n: 'Carte'}, secondes: {n: 'Durée', u: 'secondes', min: 20, max: 300, pas: 5}, paliers: JX_PALIERS, prix: JX_PRIX,
  place: {n: 'Place du joueur', u: 'cases', a: 'On peut aussi l\'attraper sur le plan en bas de la page.'}};
const JX_POURCENT = (n, a) => ({n, a, u: '%', min: 20, max: 200, pas: 1});
const JX_OBST = [['haie', 'Haie', '#5fae52'], ['souche', 'Souche', '#9a6a3a'], ['flaque', 'Flaque', '#5fb0ea'], ['tapis', 'Tapis élan', '#ff9a4a'], ['baie', 'Baie', '#b04aa0']];
const JX_PARTIES = [
  ['tickets', '🎟 Les tickets', 'Ce que rapporte une médaille. Le niveau de difficulté multiplie le nombre de tickets.', {
    objet: {n: 'L\'objet gagné'}, bronze: {n: 'Médaille de bronze', u: 'tickets', min: 0, max: 20}, argent: {n: 'Médaille d\'argent', u: 'tickets', min: 0, max: 20}, or: {n: 'Médaille d\'or', u: 'tickets', min: 0, max: 20},
    premier: {n: 'En plus, à la première médaille du jour de chaque jeu', u: 'tickets', min: 0, max: 20}, parJour: {n: 'Tickets par jour au plus', a: '0 = pas de limite.', min: 0, max: 200},
    facile: {n: 'En facile', u: '%', min: 0, max: 400, pas: 10}, normal: {n: 'En normal', u: '%', min: 0, max: 400, pas: 10}, expert: {n: 'En expert', u: '%', min: 0, max: 400, pas: 10}}],
  ['course', '🏁 La course d\'Animone', 'Le circuit se dessine en bas de la page.', {
    tours: {n: 'Tours', min: 1, max: 9}, vitesse: {n: 'Vitesse', u: 'mètres par seconde', min: 3, max: 14, pas: 0.1}, rivaux: {n: 'Rivaux', min: 0, max: 3}, force: {n: 'Force des rivaux', u: '%', ...JX_N3},
    coureurs: {n: 'Qui court contre nous', ref: 'dl-animones'}, allures: {n: 'Ce que vaut chaque squelette', a: '100 = normal. Haie, souche, flaque, tapis : la vitesse qui reste après être passé dessus (100 = aucun effet, plus = il accélère).'},
    depart: JX_POURCENT('Démarrage'), virage: JX_POURCENT('Dans les virages'), saut: JX_POURCENT('Hauteur du saut', 'À partir de 150, il plane en redescendant.'), haie: JX_POURCENT('Haie'), souche: JX_POURCENT('Souche'), flaque: JX_POURCENT('Flaque'), tapis: JX_POURCENT('Tapis élan'),
    atout: {n: 'Son atout', a: 'Affiché quand on choisit son Animone.'}}, ['circuit']],
  ['peche', '🎣 Le concours de pêche', '', {
    mare: {n: 'La mare', u: 'cases', a: 'Centre X, centre Y, demi-largeur, demi-hauteur : là où nagent les poissons.'}, nombre: {n: 'Poissons en même temps', min: 1, max: 12}, poissons: {n: 'Les poissons'}, min: {n: 'Poids le plus petit', u: 'kg'}, max: {n: 'Poids le plus grand', u: 'kg'},
    part: {n: 'Chance (poids dans le tirage)', min: 0, max: 100}, force: {n: 'Force', a: 'Plus il est fort, plus la ligne se tend.', min: 0, max: 100}, rivaux: {n: 'Les autres pêcheurs'}, kilos: {n: 'Kilos pêchés', u: 'kg', ...JX_N3}, tenue: {n: 'Apparence', a: 'Le texte donné par la page Habitants.'},
    paliers: {n: 'Score pour le bronze, l\'argent, l\'or', a: '100 = 1 kg.'}}],
  ['cuisine', '🍳 La cuisine rapide', '', {
    clients: {n: 'Clients en même temps', min: 1, max: 4}, patience: {n: 'Patience d\'un client', u: 'secondes', ...JX_N3}, attente: {n: 'Entre deux clients', u: 'secondes', min: 1, max: 15, pas: 0.5}, cuisson: {n: 'Temps de cuisson', u: 'secondes', min: 0.5, max: 10, pas: 0.1},
    ingredients: {n: 'Les ingrédients', a: '8 au plus.'}, modele: {n: 'Modèle 3D', ref: 'dl-decors'}, recettes: {n: 'Les recettes'}, dans: {n: 'Ingrédients', ref: 'dl-jx-ing'}, cuit: {n: 'À cuire dans la marmite'}, points: {n: 'Points', min: 5, max: 300, pas: 5},
    gourmands: {n: 'Apparence des clients', a: 'Une ligne par client : le texte donné par la page Habitants. Ils sont aussi le public du grand bal.'}}],
  ['cache', '🙈 Le cache-cache', 'On ne joue que dans un village où le joueur est déjà allé.', {
    cartes: {n: 'Villages', ref: 'dl-cartes'}, nombre: {n: 'Animones cachés', ...JX_N3}, appel: {n: 'On peut les appeler toutes les', u: 'secondes', min: 1, max: 60}, loin: {n: 'Le thermomètre commence à', u: 'mètres', min: 3, max: 40},
    animones: {n: 'Qui se cache', ref: 'dl-animones', a: 'Ceux qui volent se perchent dans les arbres, ceux qui nagent vont dans l\'eau.'}, points: {n: 'Points par Animone trouvé', min: 10, max: 500, pas: 10}, bonus: {n: 'Points par seconde qui reste', min: 0, max: 20}}],
  ['danse', '💃 Le grand bal', '', {
    musiques: {n: 'Les musiques'}, morceau: {n: 'Morceau', choix: [['village', 'Village'], ['route', 'Route'], ['bois', 'Bois'], ['nuit', 'Nuit'], ['brume', 'Brume'], ['archipel', 'Archipel'], ['victoire', 'Victoire'], ['titre', 'Écran titre'], ['combat', 'Combat']]},
    mesures: {n: 'Longueur', u: 'mesures', min: 4, max: 40}, gestes: {n: 'Le geste du héros'}, animations: {n: 'L\'animation de l\'Animone'},
    gauche: {n: '← Gauche'}, droite: {n: '→ Droite'}, haut: {n: '↑ Haut'}, bas: {n: '↓ Bas'}, paliers: {n: 'Score pour le bronze, l\'argent, l\'or', a: 'Sur 1000.'}}],
  ['echoppe', '🎁 L\'échoppe aux tickets', 'Un lot est un objet (meuble, graines…) ou une tenue. Une tenue doit être « à gagner » dans Modèles 3D → Personnages.', {
    lots: {n: 'Les lots'}, objet: {n: 'Objet'}, tenue: {n: 'Tenue', ref: 'dl-jx-tenues'}, nombre: {n: 'Combien', min: 1, max: 50}, prix: {n: 'Prix', u: 'tickets', min: 1, max: 300},
    si: {n: 'Seulement si', a: 'Un drapeau. « jeux:tout-or » : l\'or aux cinq jeux ; « jeux:or:course » : l\'or à la course. Vide : pour tous.'}}],
];
const JX_GESTES = [['saluer', 'Saluer'], ['coeur', 'Cœur'], ['joie', 'Sauter de joie'], ['applaudir', 'Applaudir'], ['danser', 'Danser'], ['etoile', 'Étoile'], ['victoire', 'Victoire'], ['heros', 'Pose de héros'], ['rire', 'Rire']];

/* la courbe du circuit : {p: [[x, z]…], cum: longueurs, L} (mêmes calculs que courseCourbe) */
function jxCourbe(points) {
  const n = points.length, p = [], cum = [0], PAS = 16; if (n < 4) return null;
  for (let i = 0; i < n; i++) for (let q = 0; q < PAS; q++) { const t = q / PAS, r = [];
    for (let k = 0; k < 2; k++) { const a = points[(i + n - 1) % n][k], b = points[i][k], c = points[(i + 1) % n][k], d = points[(i + 2) % n][k]; r.push(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t)); }
    p.push(r); }
  p.push(p[0]); for (let i = 1; i < p.length; i++) cum.push(cum[i - 1] + Math.hypot(p[i][0] - p[i - 1][0], p[i][1] - p[i - 1][1]));
  return {p, cum, L: cum[cum.length - 1]};
}
/* le point à pc % du tour, à cote (-1..1) du milieu */
function jxEn(c, pc, cote, demi) {
  const s = Math.max(0, Math.min(.9999, pc / 100)) * c.L; let i = 0; while (i < c.p.length - 2 && c.cum[i + 1] <= s) i++;
  const a = c.p[i], b = c.p[i + 1], l = c.cum[i + 1] - c.cum[i] || 1, t = (s - c.cum[i]) / l, ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l, d = cote * (demi - .5);
  return [a[0] + (b[0] - a[0]) * t - uz * d, a[1] + (b[1] - a[1]) * t + ux * d];
}
/* l'endroit du circuit le plus près de (x, z) : [%, côté, distance] */
function jxPres(c, x, z, demi) {
  let m = [0, 0, 1e9]; for (let i = 0; i < c.p.length - 1; i++) { const a = c.p[i], b = c.p[i + 1], l = c.cum[i + 1] - c.cum[i] || 1, ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l, t = Math.max(0, Math.min(l, (x - a[0]) * ux + (z - a[1]) * uz)), dx = x - a[0] - ux * t, dz = z - a[1] - uz * t, d = Math.hypot(dx, dz);
    if (d < m[2]) m = [(c.cum[i] + t) / c.L * 100, Math.max(-1, Math.min(1, (-dx * uz + dz * ux) / (demi - .5))), d]; }
  return m;
}
const jxArrondi = (v, k) => Math.round(v * k) / k;

/* le plan : la carte vue de dessus, le circuit, les obstacles, la place de chaque jeu */
async function jxPlan(z, D, change) {
  const ci = D.course.circuit, carte = D.course.carte; let C;
  const FC = 'cartes/' + carte + '.json', avant = {points: copie(ci.points), largeur: ci.largeur};
  try { C = (await ouvrir(FC)).donnees; } catch (e) { z.append(el('p', {class: 'err'}, 'La carte « ' + carte + ' » ne se lit pas : ' + e.message)); return; }
  const L = C.largeur, H = C.hauteur, E = Math.max(10, Math.min(24, Math.floor(1000 / L))), cv = el('canvas', {width: L * E, height: H * E, style: 'max-width:100%;border-radius:.8em;touch-action:none;cursor:grab', id: 'jx-plan'}), g = cv.getContext('2d');
  const info = el('p', {class: 'aide', id: 'jx-info'}), outils = el('div', {class: 'outils'}); let choix = null, prise = null;
  const lieux = () => [['peche', '🎣'], ['cuisine', '🍳'], ['danse', '💃']].filter(([k]) => D[k] && D[k].carte === carte && Array.isArray(D[k].place));
  const demi = () => (ci.largeur || 4) / 2;
  const dessiner = () => {
    const c = jxCourbe(ci.points);
    for (let y = 0; y < H; y++) for (let x = 0; x < L; x++) { g.fillStyle = SOLC[(C.sol[y] || '')[x]] || '#7cc24f'; g.fillRect(x * E, y * E, E, E); }
    for (const d of C.decor || C.decors_poses || []) { const x = d.x ?? d[1], y = d.y ?? d[2]; g.fillStyle = 'rgba(40,70,40,.35)'; g.beginPath(); g.arc((x + .5) * E, (y + .5) * E, E * .36, 0, 7); g.fill(); }
    for (const m of C.maisons || []) { g.fillStyle = 'rgba(190,80,60,.6)'; g.fillRect(m.x * E, m.y * E, (m.l || m.largeur || 3) * E, (m.h || m.hauteur || 3) * E); }
    if (c) {
      const trait = (w, s) => { g.lineWidth = w * E; g.strokeStyle = s; g.lineJoin = 'round'; g.beginPath(); c.p.forEach((p, i) => i ? g.lineTo(p[0] * E, p[1] * E) : g.moveTo(p[0] * E, p[1] * E)); g.stroke(); };
      trait(demi() * 2 + .3, 'rgba(107,66,41,.55)'); trait(demi() * 2, 'rgba(243,220,174,.72)'); trait(.12, 'rgba(255,255,255,.9)');
      const a = jxEn(c, 0, -1.3, demi()), b = jxEn(c, 0, 1.3, demi()); g.lineWidth = 5; g.strokeStyle = '#fff'; g.beginPath(); g.moveTo(a[0] * E, a[1] * E); g.lineTo(b[0] * E, b[1] * E); g.stroke();
      const f = jxEn(c, 2.5, 0, demi()), f0 = jxEn(c, 1, 0, demi()); g.lineWidth = 3; g.strokeStyle = '#e8642c'; g.beginPath(); g.moveTo(f0[0] * E, f0[1] * E); g.lineTo(f[0] * E, f[1] * E); g.stroke(); g.fillStyle = '#e8642c'; g.beginPath(); g.arc(f[0] * E, f[1] * E, 5, 0, 7); g.fill();      // le sens de la course
      ci.obstacles.forEach((o, i) => { const p = jxEn(c, o[1], o[2], demi()), s = JX_OBST.find(x => x[0] === o[0]) || ['', '?', '#888'], ici = choix && choix[0] === 'obstacle' && choix[1] === i;
        g.fillStyle = s[2]; g.strokeStyle = ici ? '#fff' : '#4a2f1a'; g.lineWidth = ici ? 4 : 2; g.beginPath(); g.arc(p[0] * E, p[1] * E, E * .52, 0, 7); g.fill(); g.stroke(); g.fillStyle = '#fff'; g.font = 'bold ' + E * .62 + 'px sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(s[1][0], p[0] * E, p[1] * E + 1); });
    }
    ci.points.forEach((p, i) => { const ici = choix && choix[0] === 'point' && choix[1] === i; g.fillStyle = i ? '#fffaf0' : '#ffd45e'; g.strokeStyle = ici ? '#e8642c' : '#6b4229'; g.lineWidth = ici ? 5 : 2.5; g.beginPath(); g.arc(p[0] * E, p[1] * E, E * .38, 0, 7); g.fill(); g.stroke(); });
    if (D.peche && D.peche.carte === carte && D.peche.mare) { const m = D.peche.mare; g.setLineDash([6, 5]); g.strokeStyle = '#fff'; g.lineWidth = 2; g.beginPath(); g.ellipse(m[0] * E, m[1] * E, m[2] * E, m[3] * E, 0, 0, 7); g.stroke(); g.setLineDash([]); }
    g.font = E * 1.3 + 'px sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle'; for (const [k, i] of lieux()) { const p = D[k].place; g.fillStyle = 'rgba(255,250,240,.9)'; g.beginPath(); g.arc(p[0] * E, p[1] * E, E * .85, 0, 7); g.fill(); g.fillStyle = '#000'; g.fillText(i, p[0] * E, p[1] * E); }
    info.textContent = !c ? 'Il faut au moins 4 points.' : Math.round(c.L) + ' mètres par tour, ' + ci.points.length + ' points, ' + ci.obstacles.length + ' obstacles.' + (!choix ? '' : choix[0] === 'point' ? ' Choisi : ' + (choix[1] ? 'le point ' + (choix[1] + 1) : 'la ligne de départ') + '.' : choix[0] === 'obstacle' ? ' Choisi : ' + (JX_OBST.find(x => x[0] === ci.obstacles[choix[1]][0]) || ['', '?'])[1].toLowerCase() + ' à ' + ci.obstacles[choix[1]][1] + ' % du tour.' : '');
  };
  const ou = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * L, (e.clientY - r.top) / r.height * H]; };
  const sous = (x, y) => {
    for (const [k] of lieux()) if (Math.hypot(D[k].place[0] - x, D[k].place[1] - y) < .8) return ['lieu', k];
    const c = jxCourbe(ci.points); let m = null, md = .7; if (c) ci.obstacles.forEach((o, i) => { const p = jxEn(c, o[1], o[2], demi()), d = Math.hypot(p[0] - x, p[1] - y); if (d < md) { md = d; m = ['obstacle', i]; } });
    ci.points.forEach((p, i) => { const d = Math.hypot(p[0] - x, p[1] - y); if (d < md) { md = d; m = ['point', i]; } }); return m;
  };
  cv.onpointerdown = e => { const [x, y] = ou(e); choix = prise = sous(x, y); if (prise) { cv.setPointerCapture(e.pointerId); cv.style.cursor = 'grabbing'; } dessiner(); };
  cv.onpointermove = e => { if (!prise) return; let [x, y] = ou(e); x = Math.max(1, Math.min(L - 1, x)); y = Math.max(1, Math.min(H - 1, y));
    if (prise[0] === 'point') ci.points[prise[1]] = [jxArrondi(x, 2), jxArrondi(y, 2)]; else if (prise[0] === 'lieu') D[prise[1]].place = [jxArrondi(x, 10), jxArrondi(y, 10)];
    else { const c = jxCourbe(ci.points); if (!c) return; const [pc, cote] = jxPres(c, x, y, demi()), o = ci.obstacles[prise[1]]; o[1] = jxArrondi(pc, 2); o[2] = jxArrondi(cote, 10); }
    change(); dessiner(); };
  cv.onpointerup = cv.onpointercancel = () => { prise = null; cv.style.cursor = 'grab'; };
  const ajouterPoint = () => { const i = choix && choix[0] === 'point' ? choix[1] : ci.points.length - 1, a = ci.points[i], b = ci.points[(i + 1) % ci.points.length]; if (ci.points.length >= 40) { info.textContent = '40 points au plus.'; return; } ci.points.splice(i + 1, 0, [jxArrondi((a[0] + b[0]) / 2, 2), jxArrondi((a[1] + b[1]) / 2, 2)]); choix = ['point', i + 1]; change(); dessiner(); };
  const enlever = () => { if (!choix || choix[0] === 'lieu') return; if (choix[0] === 'point') { if (ci.points.length <= 4) { info.textContent = 'Il faut au moins 4 points.'; return; } ci.points.splice(choix[1], 1); } else ci.obstacles.splice(choix[1], 1); choix = null; change(); dessiner(); };
  outils.append(el('button', {class: 'b gris petit', onclick: ajouterPoint}, '+ Un point après celui choisi'), ...JX_OBST.map(([id, nom]) => el('button', {class: 'b gris petit', onclick: () => { if (ci.obstacles.length >= 60) { info.textContent = '60 obstacles au plus.'; return; } let pc = 50; if (choix && choix[0] === 'obstacle') pc = Math.min(99, ci.obstacles[choix[1]][1] + 4); ci.obstacles.push([id, pc, 0]); choix = ['obstacle', ci.obstacles.length - 1]; change(); dessiner(); }}, '+ ' + nom)), el('button', {class: 'b gris petit', onclick: enlever}, '✕ Enlever'));
  /* le chemin de terre de la carte suit la piste : l'ancien redevient de l'herbe, les arbres et décors posés sur le nouveau s'en vont */
  const peindre = () => {
    const c = jxCourbe(ci.points), a = jxCourbe(avant.points); if (!c) return; let n = 0, nd = 0; const pres = (k, x, y, l) => k && jxPres(k, x + .5, y + .5, 9)[2] <= l;
    for (let y = 0; y < H; y++) { const l = [...C.sol[y]]; for (let x = 0; x < L; x++) { const neuf = pres(c, x, y, demi() + .15); if (neuf && '.,'.includes(l[x])) { l[x] = '='; n++; } else if (!neuf && l[x] === '=' && pres(a, x, y, avant.largeur / 2 + .15)) { l[x] = '.'; n++; } } C.sol[y] = l.join(''); }
    C.decor = (C.decor || []).filter(d => { const ote = pres(c, d.x, d.y, demi() - .1); nd += ote; return !ote; });
    avant.points = copie(ci.points); avant.largeur = ci.largeur; if (n || nd) changer(FC); dessiner(); info.textContent = n || nd ? n + ' case(s) de chemin changée(s), ' + nd + ' décor(s) enlevé(s) de la piste. Enregistre pour garder.' : 'Le chemin suit déjà la piste.';
  };
  outils.append(el('button', {class: 'b gris petit', onclick: peindre}, '🖌 Refaire le chemin sur la carte'));
  const larg = champNombre(ci.largeur, {u: 'mètres', min: 2, max: 9, pas: .1}, v => { ci.largeur = v; change(); dessiner(); });
  z.append(el('div', {class: 'f-ligne'}, el('label', {}, 'Largeur de la piste'), el('div', {class: 'f-val'}, larg)), outils, cv, info); dessiner();
}

PAGES.jeux3d = async z => {
  const F = 'jeux3d.json', f = await ouvrir(F), D = f.donnees, change = () => { changer(F); majIng(); };
  const majIng = () => natListe('dl-jx-ing', ((D.cuisine || {}).ingredients || []).map(x => ({id: x.id, nom: x.nom}))); majIng(); natListe('dl-decors', IDX.decors || []);
  try { const a = (await api('atelier/lire', {chemin: 'apparence3d.json'})).donnees; natListe('dl-jx-tenues', a.pieces.filter(p => p.verrou).map(p => ({id: p.id, nom: p.nom}))); } catch (e) { /* on peut écrire le nom */ }
  z.append(el('h2', {class: 'titre'}, 'Place des Jeux'),
    el('p', {class: 'aide'}, 'Les cinq mini-jeux de la place, leurs tickets et l\'échoppe. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('cartes')}, '🗺 Changer la carte (place-des-jeux)'), el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🧊 Changer les modèles'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('jeux3d'))}, 'Versions')));
  if (D.entree) { const zf = el('div', {}), ctx = {champs: {vers: {n: 'Elle mène à', ref: 'dl-cartes'}, carte: {n: 'Sur la carte'}}, json: false, change}; zf.append(objet(D.entree, ctx, 0));
    z.append(el('div', {class: 'carte'}, el('h2', {}, '🎪 L\'arche d\'entrée'), el('p', {class: 'aide'}, 'Le passage vers la place. Décoché : il n\'y a pas d\'arche.'), el('div', {class: 'f-ligne'}, el('label', {}, 'Ouverte'), el('div', {class: 'f-val'}, caseOuiNon(D.actif !== false, v => { D.actif = v; change(); }))), zf)); }
  for (const [cle, titre, aide, champs, cacher] of JX_PARTIES) {
    if (!D[cle] || typeof D[cle] !== 'object') continue;
    const zf = el('div', {}), ch = {...JX_COMMUN, ...champs}; if (cle === 'danse') for (const k of ['gauche', 'droite', 'haut', 'bas']) ch[k] = {...champs[k]};
    const ctx = {champs: ch, cacher, json: false, change, redessiner: () => dessiner()};
    const dessiner = () => {
      zf.innerHTML = ''; zf.append(objet(D[cle], ctx, 0));
      if (cle === 'echoppe') zf.append(el('div', {class: 'outils'}, ...[['+ Un objet', {objet: '', nombre: 1, prix: 10, si: ''}], ['+ Une tenue', {tenue: '', prix: 40, si: ''}]].map(([n, o]) => el('button', {class: 'b gris petit', onclick: () => { D.echoppe.lots.push({...o}); change(); dessiner(); }}, n))));
    };
    dessiner(); z.append(el('details', {class: 'carte', open: cle === 'tickets' || null, id: 'jx-' + cle}, el('summary', {style: 'font-size:1.2em;font-weight:bold;cursor:pointer'}, titre), aide ? el('p', {class: 'aide'}, aide) : '', zf));
  }
  if (D.course && D.course.circuit) { const zp = el('div', {class: 'carte'}, el('h2', {}, '🗺 Le plan : le circuit et la place de chaque jeu'), el('p', {class: 'aide'}, 'Attrape un point blanc pour changer la piste (le jaune est le départ, la flèche orange donne le sens), une pastille de couleur pour déplacer un obstacle, une image pour changer la place d\'un jeu. Après avoir bougé la piste, « Refaire le chemin sur la carte » peint le sol dessous.')); z.append(zp); await jxPlan(zp, D, change); }
};
