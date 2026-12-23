/* musee.js : l'onglet « Pêche, insectes et musée » (idée 4 de steve, 2026-12-23) : contenu/musee3d.json, lu par source/faune.h et source/musee.h.
   En haut, les espèces : une liste et une fiche (mois, heures, météo, où, rareté, taille, modèle et couleurs avec un aperçu) ; chaque espèce est aussi
   un objet du même id dans objets.json (nom, prix, description), tenu à jour ici. Dessous, le formulaire des réglages. « Publier » envoie le tout aux joueurs. */
'use strict';
const CHAMPS_MUSEE = {
  especes: {cache: 1}, actif: {n: 'En marche', a: 'Non : plus de poissons, d\'insectes ni de musée ; les collections des joueurs sont gardées.'},
  indices: {n: 'Le carnet donne des indices', a: 'Pour une espèce jamais attrapée : ses mois, ses heures et l\'endroit où elle vit.'},
  musee: {n: '🏛 Le musée', a: 'Le bâtiment est posé par le jeu dans ce village ; si la place est prise, il prend la plus proche.'}, nom: {n: 'Nom'}, carte: {n: 'Village', ref: 'dl-cartes'}, x: {n: 'Case X', min: 0, max: 99}, y: {n: 'Case Y', min: 0, max: 99},
  batiment: {n: 'Modèle du bâtiment', ref: 'dl-decors', a: 'Modèles 3D → Décors.'}, conservateur: {n: 'Nom du conservateur', a: 'Dans les indices. Le personnage : Cartes → Musée du village.'},
  peche: {n: '🎣 La pêche'}, chancePoisson: {n: 'Un poisson plutôt qu\'un Animone', u: '%', min: 0, max: 100, a: 'Là où il n\'y a pas d\'Animone à pêcher, c\'est toujours un poisson.'},
  mer: {n: 'Cartes de bord de mer', ref: 'dl-cartes', a: 'Leur eau est la mer. Ailleurs : un lac dans les forêts et au bord des lacs, une rivière sinon.'}, sauf: {n: 'Jamais sur ces cartes', ref: 'dl-cartes'},
  insectes: {n: '🦋 Les insectes'}, nombre: {n: 'Combien', min: 0, max: 72, a: 'Insectes : autour du joueur (10 au plus). Cadeaux du musée : espèces offertes.'}, cadence: {n: 'Un nouveau toutes les', u: 'secondes', min: 0.5, max: 120, pas: 0.5},
  mefiance: {n: 'Méfiance', u: '%', min: 0, max: 400, pas: 10, a: '0 = ils ne s\'enfuient jamais, 200 = deux fois plus craintifs.'}, portee: {n: 'Portée du filet', u: '%', min: 50, max: 300, pas: 10, a: 'Les niveaux du filet : Craft et cuisine → Les outils.'},
  objet: {n: 'Objet', ref: 'dl-objets', a: 'Insectes : celui qui permet de les attraper.'}, raretes: {n: '⭐ Chances de rencontre', a: 'De une à cinq étoiles : 100 et 20 = la première vient cinq fois plus souvent.'},
  vente: {n: 'Le musée reprend les doubles à', u: '% du prix', min: 0, max: 300, pas: 5}, pieces: {n: 'Merci pour un don', u: 'pièces par étoile', min: 0, max: 1000},
  paliers: {n: '🎁 Les cadeaux du musée', a: 'Dans l\'ordre, quand la collection atteint ce nombre d\'espèces.'}, argent: {n: 'Pièces', min: 0, max: 100000}, quantite: {n: 'Quantité', min: 0, max: 99}, texte: {n: 'Ce que dit le conservateur'},
};
const MU_MOIS = ['Janv.', 'Févr.', 'Mars', 'Avr.', 'Mai', 'Juin', 'Juil.', 'Août', 'Sept.', 'Oct.', 'Nov.', 'Déc.'];
const MU_EAUX = [['riviere', 'Rivière'], ['lac', 'Lac'], ['mer', 'Mer']], MU_LIEUX = [['fleur', '🌸 Sur les fleurs'], ['sol', '🌿 Par terre'], ['arbre', '🌳 Sur les arbres'], ['eau', '💧 Au-dessus de l\'eau'], ['vole', '🌙 En l\'air']];
const MU_MILIEUX = [['village', 'Village'], ['route', 'Route'], ['foret', 'Forêt'], ['lac', 'Lac'], ['montagne', 'Montagne'], ['plage', 'Plage'], ['grotte', 'Grotte']];
const MU_METEOS = [['', 'Toutes'], ['beau', '☀ Sans pluie ni neige'], ['pluie', '🌧 Pluie ou orage'], ['neige', '❄ Neige']];
const MU_DESC = e => ((e.texte || '') + ' Le musée du village sera ravi de l\'accueillir.').trim();
const MU_PRIX = [0, 60, 150, 400, 1200, 4000];
/* le modèle de l'espèce en triangles : corps, queue, et les ailes deux fois (la deuxième en miroir) ; blanc, #cccccc, #999999 = ses trois couleurs */
function museeTriangles(decors, e) {
  const teinte = f => ({...f, couleur: {'#ffffff': e.couleurs[0], '#cccccc': e.couleurs[1], '#999999': e.couleurs[2]}[String(f.couleur).toLowerCase()] || f.couleur}), T = [];
  for (const s of ['', '-queue', '-aile']) { const d = decors[e.modele + s]; if (!d) continue;
    const t = formesTriangles((d.formes || []).map(teinte), -1, false); if (s !== '-aile') { T.push(...t); continue; }
    const py = Math.min(...t.flatMap(q => [q[0], q[1], q[2]]).map(p => Math.abs(p[0]) < .05 ? p[1] : 9)), c = Math.cos(.5), n = Math.sin(.5), tour = p => [p[0] * c - (p[1] - py) * n, py + p[0] * n + (p[1] - py) * c, p[2]];
    for (const [a, b, k, col] of t) { const q = [a, b, k].map(tour); T.push([...q, col], [...q.map(p => [-p[0], p[1], p[2]]), col]); } }
  return T;
}
/* un petit dessin 3D sans WebGL (la fiche en refait un à chaque changement) : les triangles du fond d'abord */
function museeDessin(cv, T, yaw) {
  const g = cv.getContext('2d'), W = cv.width, H = cv.height, cy = Math.cos(yaw), sy = Math.sin(yaw), cp = Math.cos(.45), sp = Math.sin(.45);
  g.clearRect(0, 0, W, H); if (!T.length) return;
  const v = p => { const x = p[0] * cy + p[2] * sy, z = -p[0] * sy + p[2] * cy; return [x, p[1] * cp - z * sp, p[1] * sp + z * cp]; };
  const Q = T.map(t => { const [a, b, c] = [v(t[0]), v(t[1]), v(t[2])], u = b.map((x, i) => x - a[i]), w = c.map((x, i) => x - a[i]), n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]], l = Math.hypot(...n) || 1;
    return {a, b, c, z: a[2] + b[2] + c[2], f: .62 + .42 * Math.abs((n[0] * .35 + n[1] * .75 + n[2] * .55) / l), col: t[3]}; }).sort((p, q) => p.z - q.z);
  const P = Q.flatMap(q => [q.a, q.b, q.c]), x0 = Math.min(...P.map(p => p[0])), x1 = Math.max(...P.map(p => p[0])), y0 = Math.min(...P.map(p => p[1])), y1 = Math.max(...P.map(p => p[1]));
  const k = Math.min(W * .82 / Math.max(.01, x1 - x0), H * .82 / Math.max(.01, y1 - y0)), X = p => W / 2 + (p[0] - (x0 + x1) / 2) * k, Y = p => H / 2 - (p[1] - (y0 + y1) / 2) * k;
  for (const q of Q) { g.fillStyle = g.strokeStyle = 'rgb(' + q.col.map(x => Math.min(255, Math.round(x * q.f * 255))).join(',') + ')'; g.beginPath(); g.moveTo(X(q.a), Y(q.a)); g.lineTo(X(q.b), Y(q.b)); g.lineTo(X(q.c), Y(q.c)); g.closePath(); g.fill(); g.stroke(); }
}
PAGES.musee = async z => {
  natListe('dl-decors', IDX.decors || []);
  await pageFichier(z, {titre: '🏛 Pêche, insectes et musée', fichier: 'musee3d.json', champs: CHAMPS_MUSEE,
    aide: 'Des poissons et des insectes à collectionner selon le mois, l\'heure et la météo, et le musée du village qui les accueille. Les salles : Cartes → Musée du village, l\'aquarium, la serre. Comme le reste, « Publier » envoie les changements aux joueurs.'});
  const M = OUVERTS['musee3d.json'].donnees, O = (await ouvrir('objets.json')).donnees, DE = {};
  try { for (const d of (await api('atelier/lire', {chemin: 'decors3d.json'})).donnees.decors || []) DE[d.nom] = d; } catch (e) {}
  const familles = Object.keys(DE).filter(n => n.startsWith('faune-') && !/-(queue|aile)$/.test(n)).sort(), E = M.especes = M.especes || [];
  let sorte = 'poisson', sel = null, yaw = .9, T = [];
  const zl = el('div', {class: 'liste', style: 'max-height:560px'}), zf = el('div', {class: 'carte'}), cv = el('canvas', {width: 420, height: 260, style: 'width:100%;max-width:420px;display:block;border-radius:.6em;background:#fffaf0;cursor:grab;touch-action:none', 'aria-label': 'Aperçu du modèle'});
  const objet = e => O.objets.find(o => o.id === e.id), ch = (aussiObjet) => { changer('musee3d.json'); if (aussiObjet) { const o = objet(sel); if (o) { o.nom = sel.nom; o.description = MU_DESC(sel); } changer('objets.json'); } };
  const apercu = () => { T = sel ? museeTriangles(DE, sel) : []; museeDessin(cv, T, yaw); };
  let presse = null; cv.onpointerdown = e => { presse = [e.clientX, yaw]; cv.setPointerCapture(e.pointerId); }; cv.onpointermove = e => { if (presse) { yaw = presse[1] + (e.clientX - presse[0]) * .012; museeDessin(cv, T, yaw); } }; cv.onpointerup = () => { presse = null; };
  const compte = () => { const m = new Date().getMonth() + 1; return E.filter(e => e.sorte === sorte && (e.mois || []).includes(m)).length; };
  const bilan = el('p', {class: 'aide'});
  const dessinerListe = () => {
    zl.innerHTML = ''; bilan.textContent = E.filter(e => e.sorte === sorte).length + (sorte === 'poisson' ? ' poissons, ' : ' insectes, ') + compte() + ' ce mois-ci.';
    for (const e of E) if (e.sorte === sorte) zl.append(el('div', {class: 'el' + (e === sel ? ' sel' : ''), onclick: () => { sel = e; location.hash = 'musee/' + e.id; dessinerListe(); dessinerFiche(); }},
      ...(e.couleurs || []).slice(0, 2).map(c => el('span', {class: 'pastille', style: 'background:' + c})), e.nom || e.id, el('span', {class: 'leg'}, '★'.repeat(e.rarete || 1))));
  };
  const cases = (e, k, choix) => el('div', {style: 'display:flex;flex-wrap:wrap;gap:.3em .8em'}, ...choix.map(([v, n]) => el('label', {style: 'white-space:nowrap'}, el('input', {type: 'checkbox', checked: (e[k] || []).includes(v), onchange: q => {
    const s = new Set(e[k] || []); if (q.target.checked) s.add(v); else s.delete(v); e[k] = choix.map(c => c[0]).filter(x => s.has(x)); ch(); dessinerListe(); }}), ' ' + n)));
  const ligne = (nom, champ, aide) => el('div', {class: 'f-ligne'}, el('label', {}, nom), el('div', {class: 'f-val'}, champ, aide ? el('div', {class: 'aide'}, aide) : ''));
  const texte = (e, k, long) => el(long ? 'textarea' : 'input', {type: 'text', rows: 2, style: 'width:100%', 'aria-label': k, oninput: q => { e[k] = q.target.value; ch(true); if (k === 'nom') dessinerListe(); }});
  const nombre = (v, f, min, max, pas) => el('input', {type: 'number', value: v, min, max, step: pas || 1, oninput: q => { const n = +q.target.value; if (q.target.value !== '' && n >= min && n <= max) f(n); }});
  const menu = (e, k, choix) => el('select', {onchange: q => { if (q.target.value) e[k] = q.target.value; else delete e[k]; ch(); apercu(); }}, ...choix.map(([v, n]) => el('option', {value: v, selected: (e[k] || '') === v}, n)));
  const dessinerFiche = () => {
    zf.innerHTML = ''; const e = sel; if (!e) { zf.append(el('p', {class: 'aide'}, 'Choisis une espèce dans la liste.')); return; }
    const o = objet(e), nom = texte(e, 'nom'), tx = texte(e, 'texte', 1); nom.value = e.nom || ''; tx.value = e.texte || '';
    const heures = el('div'), dh = () => { heures.innerHTML = ''; (e.heures = e.heures || []).forEach((h, i) => heures.append(el('div', {}, 'de ', nombre(h[0], v => { h[0] = v; ch(); }, 0, 24), ' h à ', nombre(h[1], v => { h[1] = v; ch(); }, 0, 24), ' h ',
      el('button', {class: 'b gris petit', 'aria-label': 'Enlever', onclick: () => { e.heures.splice(i, 1); ch(); dh(); }}, '✕'))));
      heures.append(e.heures.length ? '' : 'Toute la journée. ', e.heures.length < 4 ? el('button', {class: 'b gris petit', onclick: () => { e.heures.push([8, 18]); ch(); dh(); }}, '+ Des heures') : ''); }; dh();
    zf.append(el('h3', {}, e.nom || e.id), cv, el('p', {class: 'aide'}, 'Glisse pour tourner. ' + e.id),
      ligne('Nom', nom), ligne('Description', tx),
      e.sorte === 'poisson' ? ligne('Dans quelle eau', cases(e, 'eaux', MU_EAUX), 'Au musée, il nage dans le bassin de la première.') : ligne('Où il se pose', menu(e, 'lieu', MU_LIEUX)),
      e.sorte === 'poisson' ? '' : ligne('Sur quelles cartes', cases(e, 'milieux', MU_MILIEUX)),
      ligne('Mois', cases(e, 'mois', MU_MOIS.map((n, i) => [i + 1, n])), 'Aucun coché = toute l\'année.'), ligne('Heures', heures, 'De 20 h à 6 h = toute la nuit.'), ligne('Météo', menu(e, 'meteo', MU_METEOS)),
      ligne('Rareté', el('select', {onchange: q => { e.rarete = +q.target.value; ch(); dessinerListe(); }}, ...[1, 2, 3, 4, 5].map(k => el('option', {value: k, selected: k === (e.rarete || 1)}, '★'.repeat(k))))),
      ligne('Taille (cm)', el('span', {}, 'de ', nombre((e.taille || [])[0], v => { e.taille[0] = v; ch(); }, 0.1, 2000, 0.1), ' à ', nombre((e.taille || [])[1], v => { e.taille[1] = v; ch(); }, 0.1, 2000, 0.1))),
      ligne('Prix', o ? nombre(o.prix || 0, v => { o.prix = Math.round(v); changer('objets.json'); }, 0, 100000) : 'Pas d\'objet « ' + e.id + ' » : enregistre une fois pour le créer.', 'Ce que vaut un double au musée.'),
      ligne('Modèle', menu(e, 'modele', familles.map(f => [f, f.slice(6)])), 'Les modèles se changent dans Modèles 3D → Décors (« faune-… »).'),
      ligne('Couleurs', el('span', {}, ...[0, 1, 2].map(i => el('input', {type: 'color', value: (e.couleurs || [])[i] || '#cccccc', 'aria-label': 'Couleur ' + (i + 1), oninput: q => { e.couleurs[i] = q.target.value; ch(); apercu(); }, onchange: dessinerListe})))),
      el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => ajouter(e)}, 'Copier'), el('button', {class: 'b gris petit', onclick: () => {
        if (!confirm('Retirer « ' + e.nom + ' » ? Elle ne se trouvera plus ; les joueurs qui l\'ont la gardent dans leur sac.')) return; E.splice(E.indexOf(e), 1); sel = null; ch(); dessinerListe(); dessinerFiche(); }}, 'Retirer')));
    apercu();
  };
  function ajouter(de) {
    const nom = prompt(sorte === 'poisson' ? 'Nom du nouveau poisson' : 'Nom du nouvel insecte'); if (!nom || !nom.trim()) return;
    const base = sorte + '-' + nom.trim().toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/œ/g, 'oe').replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '').slice(0, 18); let id = base;
    for (let i = 2; O.objets.some(o => o.id === id) || E.some(e => e.id === id); i++) id = base + '-' + i;
    const e = de ? JSON.parse(JSON.stringify(de)) : {sorte, texte: '', ...(sorte === 'poisson' ? {eaux: ['riviere']} : {lieu: 'fleur', milieux: ['village', 'route']}), mois: MU_MOIS.map((n, i) => i + 1), heures: [], rarete: 1, taille: [5, 10], modele: sorte === 'poisson' ? 'faune-fin' : 'faune-papillon', couleurs: ['#7cc4f0', '#fff6e4', '#ffb35c']};
    e.id = id; e.nom = nom.trim(); E.push(e); O.objets.push({id, nom: e.nom, type: 'faune', prix: MU_PRIX[e.rarete || 1], description: MU_DESC(e), seul3d: true}); sel = e; ch(); changer('objets.json'); dessinerListe(); dessinerFiche();
  }
  const voulu = decodeURIComponent((location.hash.split('/')[1] || '')); sel = E.find(e => e.id === voulu) || E[0] || null; if (sel) sorte = sel.sorte;
  const choix = el('select', {'aria-label': 'Poissons ou insectes', onchange: q => { sorte = q.target.value; sel = E.find(e => e.sorte === sorte) || null; dessinerListe(); dessinerFiche(); }}, el('option', {value: 'poisson', selected: sorte === 'poisson'}, '🐟 Poissons'), el('option', {value: 'insecte', selected: sorte === 'insecte'}, '🦋 Insectes'));
  const especes = el('div', {class: 'carte'}, el('h3', {}, 'Les espèces'), el('div', {class: 'outils'}, choix, el('button', {class: 'b petit', onclick: () => ajouter(null)}, '+ Ajouter')), bilan, el('div', {style: 'display:grid;grid-template-columns:minmax(200px,290px) minmax(0,1fr);gap:1em;align-items:start'}, zl, zf));
  z.insertBefore(especes, z.lastChild); dessinerListe(); dessinerFiche();
};
