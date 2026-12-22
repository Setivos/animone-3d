// Le Studio IA (page d'admin → Studio IA, demande de steve, 2026-12-17) : des prompts pour que d'autres IA fassent les modèles 3D.
//  - un Animone, un décor ou un meuble du jeu : le prompt part de sa fiche (types, description, famille) et de son modèle actuel
//    (dimensions, couleurs, parties) ; un par un, ou tous ceux de la liste dans un fichier ;
//  - « Inventer un décor » : des décors tirés au hasard (ambiance x sorte x détails, studio3d_idees.js), dessinés avec les formes
//    simples du jeu : on copie le prompt de l'un d'eux, ou on le crée tout de suite (decor_nouveau + decor_ecrire).
// Quatre sortes d'IA (ST_CIBLES) : générateur 3D, générateur d'images (planche 4 vues), script Blender, recette JSON du jeu
// (« Coller la réponse » l'ouvre dans l'éditeur). Rien n'est envoyé à une IA d'ici : on copie, on colle.
'use strict';
const ST = {genre: 'animones', donnees: null, filtre: '', sel: null, idees: [], gl: null, n: 0, e: 1, yaw: 0.6, pitch: 0.22, dist: 3, cible: [0, .5, 0], tour: 0};
const ST_CIBLES = {
  gen3d: 'Générateur 3D (Meshy, Tripo, Rodin, Hunyuan3D…)',
  image: 'Générateur d\'images : planche 4 vues (à donner ensuite au générateur 3D)',
  blender: 'IA qui écrit du code (ChatGPT, Claude, Gemini…) : script Blender → .glb',
  json: 'IA qui écrit du code : recette JSON du jeu (à recoller ici)'};
const ST_STYLES = {
  jeu: ['comme le jeu : mignon, formes rondes et simples, couleurs unies et mates, peu de polygones', 'cute cozy game style, simple rounded shapes, flat matte colours, clean low-poly'],
  facettes: ['low-poly à facettes bien visibles, couleurs unies', 'faceted low-poly, visible flat-shaded facets, solid colours'],
  pate: ['pâte à modeler, formes molles et arrondies, couleurs unies', 'claymation look, soft chunky rounded forms, solid colours'],
  peint: ['peint à la main, grands aplats de couleur, contours doux', 'hand-painted stylized look, large colour areas, soft edges'],
  voxel: ['en voxels, petits cubes réguliers, couleurs unies', 'voxel art, regular small cubes, solid colours']};
const ST_FAM = {bipede: ['debout sur deux jambes', 'standing on two legs'], quadrupede: ['à quatre pattes', 'on four legs'],
  oiseau: ['un oiseau : deux ailes et deux pattes', 'bird-like, with two wings and two legs'],
  dragon: ['un petit dragon debout, avec des bras et des ailes', 'small standing dragon with arms and wings'],
  griffon: ['à quatre pattes, avec deux grandes ailes', 'on four legs, with two large wings'],
  slime: ['une goutte molle avec deux petits pieds', 'soft slime droplet with two tiny feet'],
  poisson: ['un poisson qui flotte : nageoires et queue', 'floating fish with fins and a tail'],
  serpent: ['un corps long fait d\'anneaux', 'long body made of rings, snake-like'],
  insecte: ['un insecte, une araignée ou un crabe : plusieurs paires de pattes', 'insect, spider or crab with several pairs of legs'],
  tentacules: ['une méduse ou une pieuvre : une tête ronde et huit tentacules', 'jellyfish or octopus, round head and eight tentacles'],
  fantome: ['un fantôme qui flotte, sans jambes', 'floating ghost without legs'],
  roulant: ['un robot sur des roues', 'robot on wheels']};
const ST_TYPES_EN = {douceur: 'sweetness / fairy', feuille: 'leaf / plant', flamme: 'fire', onde: 'water', brise: 'wind', caillou: 'rock', etincelle: 'electric', metal: 'metal',
  ombre: 'shadow', givre: 'ice', lumiere: 'light'};
const ST_OS_FORME = {corps: ['corps', 'body'], tete: ['tête', 'head'], bras: ['bras', 'arm'], jambe: ['jambe', 'leg'], patte: ['patte', 'leg'], aile: ['aile', 'wing'], queue: ['queue', 'tail']};
const ST_FORMES = {boite: ['boîte', 'box'], sphere: ['boule', 'sphere'], cylindre: ['cylindre', 'cylinder'], cone: ['cône', 'cone'], prisme: ['toit en prisme', 'triangular prism'], tour: ['forme tournée', 'lathed shape']};
const ST_COULEURS = [['blanc', 'white', '#ffffff'], ['crème', 'cream', '#fbe9cf'], ['gris clair', 'light grey', '#c4c4c4'], ['gris', 'grey', '#8c8c8c'], ['gris foncé', 'dark grey', '#4c4c50'],
  ['noir', 'black', '#1a1618'], ['rouge', 'red', '#d23a32'], ['rouge sombre', 'dark red', '#7c2424'], ['orange', 'orange', '#ee7a2e'], ['pêche', 'peach', '#f7b98c'], ['jaune', 'yellow', '#f7d04a'],
  ['or', 'gold', '#c9962e'], ['beige', 'beige', '#d8bd8e'], ['brun', 'brown', '#8a5630'], ['brun foncé', 'dark brown', '#4a2c1c'], ['vert clair', 'light green', '#9ad873'], ['vert', 'green', '#4f9e38'],
  ['vert foncé', 'dark green', '#255a30'], ['vert olive', 'olive green', '#7f8a3a'], ['turquoise', 'turquoise', '#40c0b4'], ['bleu ciel', 'sky blue', '#8fcdf2'], ['bleu', 'blue', '#3a78cc'],
  ['bleu nuit', 'navy blue', '#22305e'], ['violet', 'purple', '#8052b8'], ['lavande', 'lavender', '#bfa6e6'], ['violet sombre', 'dark purple', '#43305c'], ['rose', 'pink', '#f391b6'], ['rose vif', 'hot pink', '#dc3f80']];
const stFr = () => $('st-langue').value === 'fr', stL = (fr, en) => stFr() ? fr : en, stDuo = p => stL(p[0], p[1]);
function stCouleur(hex) {
  const c = hexRGB(hex); let m = null, d = 9;
  for (const x of ST_COULEURS) { const r = hexRGB(x[2]), e = Math.hypot((r[0] - c[0]) * .8, r[1] - c[1], (r[2] - c[2]) * .7); if (e < d) { d = e; m = x; } }
  return stDuo(m);
}

// ---------------------------------------------------------------- ce qu'on sait d'un modèle : taille, couleurs, parties
function stBornes(T) {
  const b = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9];
  for (const t of T) for (let i = 0; i < 3; i++) for (let k = 0; k < 3; k++) { b[k] = Math.min(b[k], t[i][k]); b[k + 3] = Math.max(b[k + 3], t[i][k]); }
  return T.length ? b : [0, 0, 0, 0, 0, 0];
}
const stNb = v => (Math.round(v * 100) / 100).toString().replace('.', stL(',', '.'));
// la taille d'une forme, d'un bord à l'autre (boîte, boule, prisme : « taille » = la moitié ; cylindre, cône : rayon et hauteur entière)
function stTailleForme(s) { const t = s.taille || [.1, .1, .1], rond = s.forme === 'cylindre' || s.forme === 'cone'; return [t[0] * 2, rond ? t[1] : t[1] * 2, t[2] * 2]; }
const stSurface = s => { const t = stTailleForme(s); return (t[0] * t[1] + t[1] * t[2] + t[0] * t[2]) * (s.miroir ? 2 : 1); };
function stPartie(s, e) {
  const f = stDuo(ST_FORMES[s.forme] || ST_FORMES.sphere), c = stCouleur(s.couleur);
  return (s.miroir ? '2 x ' : '') + (ST_OS_FORME[s.os] ? stDuo(ST_OS_FORME[s.os]) + stL(' : ', ': ') : '') + stL(`${f}, ${c}`, `${c} ${f}`) + ` (${s.couleur}), ` +
    stTailleForme(s).map(v => stNb(v * e)).join(' x ') + ' m' + ', centre (' + (s.pos || [0, 0, 0]).map(v => stNb(v * e)).join(' ; ') + ')' +
    (s.lum || s.lumineux ? stL(', lumineux', ', glowing') : '');
}
function stResume(x) {
  const formes = x.formes || [], c = {}, e = x.echelle || 1; let total = 0;
  for (const s of formes) { const a = stSurface(s); c[s.couleur || '#888888'] = (c[s.couleur || '#888888'] || 0) + a; total += a; }
  const couleurs = [];
  for (const [hex, a] of Object.entries(c).sort((p, q) => q[1] - p[1])) {
    const nom = stCouleur(hex); if (a / total > .015 && !couleurs.some(k => k.nom === nom)) couleurs.push({nom, hex});
    if (couleurs.length >= 6) break; }
  const b = stBornes(formesTriangles(formes, -1, false));
  return {dim: [(b[3] - b[0]) * e, Math.max(0, b[4]) * e, (b[5] - b[2]) * e], couleurs, parties: formes.slice().sort((p, q) => stSurface(q) - stSurface(p)).map(s => stPartie(s, e)),
    bras: formes.some(s => s.os === 'bras'), lumineux: formes.some(s => s.lum > .3 || s.lumineux), queue: formes.some(s => s.os === 'queue')};
}

// ---------------------------------------------------------------- le prompt
// Les limites du jeu : .glb de 8 Mo et 20 000 triangles au plus (modele_glb, mbGlbImporter) ; une image du .glb finit en 128 x 128
// dans l'atlas (source/textures.h) : on demande donc des couleurs unies.
const stTris = x => x.genre === 'animones' ? 3000 : x.batiment ? 4000 : 2000;
function stSujet(x, r) {
  if (x.genre === 'animones') {
    const D = ST.donnees, ty = x.types.map(t => stFr() ? D.types[t] || t : ST_TYPES_EN[t] || t), avant = D.animones.find(a => a.evolution === x.id), apres = D.animones.find(a => a.id === x.evolution);
    return {titre: stL(`« ${x.nom} », une petite créature imaginaire et originale`, `"${x.nom}", an original cute fantasy creature`),
      faits: [stL('Type : ', 'Element: ') + ty.join(stL(' et ', ' and ')),
        stL('Silhouette : ', 'Body plan: ') + stDuo(ST_FAM[x.squelette] || ST_FAM.bipede) + (r.bras ? stL(', avec des bras', ', with arms') : '') + (r.queue ? stL(', avec une queue', ', with a tail') : ''),
        x.description && stL('Idée : ', 'Concept (in French): ') + x.description,
        apres && stL(`Elle évoluera en « ${apres.nom} » : un air plus jeune et plus petit`, `It later evolves into "${apres.nom}": younger, smaller look`),
        avant && stL(`C'est l'évolution de « ${avant.nom} » : un air de famille, en plus grand`, `Evolved form of "${avant.nom}": family likeness, bigger`)].filter(Boolean)};
  }
  const quoi = x.genre === 'meubles' ? stL('un meuble', 'a piece of furniture') : x.batiment ? stL('un petit bâtiment', 'a small building') : stL('un décor de carte', 'an outdoor map prop');
  return {titre: stL(`« ${x.nom} », ${quoi} pour un jeu vidéo`, `"${x.nomEn || x.nom}"${x.nomEn ? '' : ' (French name)'}, ${quoi} for a video game`),
    faits: [x.idee && x.ideeEn !== x.nomEn && stL('Idée : ' + x.idee, 'Concept: ' + x.ideeEn), r.lumineux && stL('Certaines parties brillent doucement', 'Some parts glow softly')].filter(Boolean)};
}
function stPrompt(x, cible) {
  const r = stResume(x), s = stSujet(x, r), style = stDuo(ST_STYLES[$('st-style').value] || ST_STYLES.jeu), plus = $('st-plus').value.trim(), ani = x.genre === 'animones', tris = stTris(x);
  if (cible === 'gen3d' || cible === 'image') return stPromptCourt(x, cible, r, s, style, plus, ani, tris);
  const dim = r.dim.map(stNb), l = [];
  const commun = () => {
    l.push('', stL('SUJET', 'SUBJECT'), '- ' + s.titre, ...s.faits.map(f => '- ' + f), '- ' + stL('Style : ', 'Style: ') + style,
      '- ' + stL(`Dimensions : environ ${dim[0]} m de large, ${dim[1]} m de haut, ${dim[2]} m de profondeur`, `Size: about ${dim[0]} m wide, ${dim[1]} m tall, ${dim[2]} m deep`),
      '- ' + stL('Couleurs : ', 'Colours: ') + r.couleurs.map(c => `${c.nom} ${c.hex}`).join(', '));
    if (plus) l.push('- ' + stL('En plus : ', 'Also: ') + plus);
    if (r.parties.length) l.push('', stL('LE MODÈLE ACTUEL DU JEU (formes simples : garder l\'idée et les proportions, faire mieux ; tailles et centres en mètres : largeur, hauteur, profondeur, l\'avant en positif)', 'THE CURRENT IN-GAME MODEL (simple shapes: keep the idea and proportions, make it better; sizes and centres in metres: width, height, depth, front is positive)'),
      ...r.parties.slice(0, 24).map(p => '- ' + p)); };
  if (cible === 'blender') {
    const os = ST.donnees.os[x.squelette] || ST.donnees.os.bipede;
    l.push(stL('Écris un script Python complet pour Blender 4 (bpy) qui construit ce modèle 3D puis l\'exporte en .glb. Réponds seulement avec le script.',
      'Write one complete Python script for Blender 4 (bpy) that builds this 3D model and exports it as .glb. Answer with the script only.'));
    commun();
    l.push('', stL('RÈGLES TECHNIQUES', 'TECHNICAL RULES'),
      stL('- Vider la scène au début. 1 unité = 1 mètre. Z vers le haut, centré en x = y = 0, le bas posé exactement sur z = 0, l\'avant regarde vers -Y.',
        '- Clear the scene first. 1 unit = 1 metre. Z up, centred at x = y = 0, lowest point exactly at z = 0, front facing -Y.'),
      stL(`- ${tris} triangles au plus en tout ; normales vers l'extérieur ; transformations appliquées.`, `- At most ${tris} triangles in total; outward normals; transforms applied.`),
      stL('- Matériaux Principled BSDF avec une couleur unie (Base Color) chacun, sans image ni texture procédurale (elles ne s\'exportent pas). Convertir les couleurs #rrggbb de sRGB en linéaire. Une partie lumineuse a une émission.',
        '- Principled BSDF materials, one solid Base Color each, no images and no procedural nodes (they do not export). Convert the #rrggbb colours from sRGB to linear. Glowing parts use emission.'));
    if (ani) l.push(
      stL(`- Une armature avec exactement ces os, dans cet ordre (« racine » d'abord, « corps » enfant de « racine », les autres enfants de « corps » ; « queue » au bas du dos même sans queue) : ${os.join(', ')}. « .g » = la gauche de la créature (+X), « .d » = sa droite (-X) ; « av » = avant, « ar » = arrière.`,
        `- One armature with exactly these bones, in this order ("racine" = root first, "corps" = body is its child, all others are children of "corps"; keep "queue" = tail at the lower back even without a tail): ${os.join(', ')}. ".g" = the creature's left (+X), ".d" = its right (-X); "av" = front, "ar" = rear.`),
      stL('- Tout le maillage dans un seul objet, lié à l\'armature, chaque partie pesée à 100 % sur son os. Pose neutre, aucune animation (le jeu a les siennes).',
        '- One single mesh object skinned to the armature, each part weighted 100% to its bone. Neutral pose, no animation (the game has its own).'));
    l.push(stL(`- Finir par bpy.ops.export_scene.gltf(filepath=..., export_format='GLB', export_yup=True), fichier « ${x.id}.glb » dans le dossier personnel, et afficher son chemin.`,
      `- End with bpy.ops.export_scene.gltf(filepath=..., export_format='GLB', export_yup=True), file "${x.id}.glb" in the home folder, and print its path.`));
    return l.join('\n');
  }
  l.push(stL('Dessine ce modèle 3D avec des formes simples. Réponds seulement avec un tableau JSON, sans texte autour.', 'Build this 3D model out of simple shapes. Answer with a JSON array only, no text around it.'));
  commun();
  l.push('', stL('FORMAT (chaque élément du tableau = une forme ; garder ces noms français)', 'FORMAT (each array item = one shape; keep these French key names)'),
    '{"forme": "sphere", "pos": [x, y, z], "taille": [a, b, c], "rot": [rx, ry, rz], "couleur": "#rrggbb"}',
    stL('- Mètres et degrés ; y vers le haut, sol à y = 0, l\'avant vers +z, centré en x = z = 0.', '- Metres and degrees; y up, ground at y = 0, front towards +z, centred at x = z = 0.'),
    stL('- "pos" = le centre de la forme. "rot" facultatif, appliqué autour de x, puis y, puis z.', '- "pos" = the centre of the shape. "rot" is optional, applied around x, then y, then z.'),
    stL('- "boite", "sphere", "prisme" : "taille" = la MOITIÉ de la largeur, hauteur, profondeur. "prisme" = un toit, arête en haut le long de z.',
      '- "boite" (box), "sphere", "prisme" (roof prism, ridge on top along z): "taille" = HALF width, height, depth.'),
    stL('- "cylindre", "cone" : "taille" = [rayon x, hauteur ENTIÈRE, rayon z].', '- "cylindre", "cone": "taille" = [radius x, FULL height, radius z].'),
    stL('- "miroir": true ajoute la copie de l\'autre côté (x devient -x) : bras, yeux, oreilles…', '- "miroir": true adds the mirrored copy (x becomes -x): arms, eyes, ears…'));
  if (ani) l.push(
    stL('- "os" : la partie du corps ("corps", "tete", "bras", "jambe", "patte", "aile" ou "queue") ; "tete": true sur la boule de la tête ; "lumineux": true si elle brille ; "detail": "petit" pour les yeux, "fin" pour les grosses formes.',
      '- "os" = body part: "corps" (body), "tete" (head), "bras" (arm), "jambe" (leg), "patte" (paw), "aile" (wing) or "queue" (tail); "tete": true on the head sphere; "lumineux": true if it glows; "detail": "petit" for eyes, "fin" for large shapes.'),
    stL('- Entre 15 et 60 formes, sans compter l\'échelle : garder les dimensions ci-dessus.', '- Between 15 and 60 shapes; keep the size given above.'));
  else l.push(
    stL('- "bas" et "haut" d\'un cylindre : facteur de rayon (0 à 2) en bas et en haut ; "seg" : nombre de côtés (3 à 32) ; "lum" : de 0 à 1, brille.',
      '- "bas" and "haut" of a cylinder: radius factor (0 to 2) at bottom and top; "seg": number of sides (3 to 32); "lum": 0 to 1, glow.'),
    stL('- Entre 4 et 40 formes ; aucune position ni taille au-delà de 3.', '- Between 4 and 40 shapes; no position or size above 3.'));
  return l.join('\n');
}
// un seul paragraphe, le plus important d'abord ; un générateur 3D n'accepte que quelques centaines de signes : 600 au plus
function stPromptCourt(x, cible, r, s, style, plus, ani, tris) {
  const image = cible === 'image', max = image ? 1500 : 600;
  const bouts = image ? [stL('Planche de référence pour modélisation 3D : ', 'Turnaround reference sheet for 3D modelling: ') + s.titre,
    stL('quatre vues alignées à la même échelle : face, profil droit, dos, trois quarts', 'four aligned views at the same scale: front, right side, back, three-quarter'),
    stL('vue orthographique, fond blanc uni, lumière douce, sans ombre au sol, sans texte', 'orthographic, plain white background, soft even lighting, no cast shadow, no text')] : [s.titre];
  bouts.push(style, plus, stL('Couleurs : ', 'Colours: ') + r.couleurs.slice(0, 5).map(c => image ? `${c.nom} ${c.hex}` : c.nom).join(', '), ...s.faits,
    ani ? stL('pose neutre, symétrique', 'neutral symmetrical pose') + (x.squelette !== 'oiseau' && !r.bras ? '' : x.squelette === 'oiseau' ? stL(', ailes un peu écartées du corps', ', wings slightly away from the body') : stL(', bras un peu écartés du corps', ', arms slightly away from the body')) : stL('objet seul, entier, posé à plat sur le sol', 'single complete object resting flat on the ground'));
  if (!image) bouts.push(stL(`Maillage fermé et léger, ${tris} triangles au plus, sans socle`, `Clean watertight game-ready mesh, max ${tris} triangles, no base`));
  let t = '';
  for (const b of bouts.filter(Boolean)) { const p = b.replace(/[.\s]+$/, '') + '. '; if ((t + p).trim().length <= max) t += p[0].toUpperCase() + p.slice(1); }
  return t.trim();
}
const stNegatif = x => stL('socle, sol, décor autour, texte, logo, filigrane, plusieurs objets, réaliste, textures photo, détails minuscules, pièces flottantes',
  'base, ground plane, scenery, text, logo, watermark, multiple objects, photorealistic, photo textures, tiny details, floating parts') +
  (x.genre === 'animones' ? stL(', humain, armes, personnage d\'une marque connue', ', human, weapons, existing franchise character') : '');

// ---------------------------------------------------------------- l'aperçu
function stGlInit(cv) {
  const gl = cv.getContext('webgl', {preserveDrawingBuffer: true, antialias: true}); if (!gl) { toast('Ce navigateur ne sait pas faire de WebGL : pas d\'aperçu.'); return; }
  ST.gl = gl; ST.prog = apProgramme(gl, true); ST.buf = gl.createBuffer(); ST.sol = gl.createBuffer();
  const s = []; for (let i = -6; i < 6; i++) for (let j = -6; j < 6; j++) { const c = (i + j) & 1 ? [.93, .89, .82] : [.86, .81, .73], a = i * .25, b = j * .25;
    for (const [x, z] of [[a, b], [a, b + .25], [a + .25, b + .25], [a, b], [a + .25, b + .25], [a + .25, b]]) s.push(x, 0, z, 0, 1, 0, ...c); }
  gl.bindBuffer(gl.ARRAY_BUFFER, ST.sol); gl.bufferData(gl.ARRAY_BUFFER, apSol(s), gl.STATIC_DRAW); ST.nsol = s.length / 9;
  TEX3D.abonnes.push(() => stDessiner());
  let bas = null;
  cv.onpointerdown = e => { bas = [e.clientX, e.clientY, ST.yaw, ST.pitch]; cv.setPointerCapture(e.pointerId); };
  cv.onpointermove = e => { if (!bas) return; ST.yaw = bas[2] - (e.clientX - bas[0]) * .01; ST.pitch = Math.max(-.2, Math.min(1.4, bas[3] + (e.clientY - bas[1]) * .01)); stDessiner(); };
  cv.onpointerup = () => { bas = null; };
  cv.onwheel = e => { e.preventDefault(); ST.dist = Math.max(.6, Math.min(20, ST.dist * (e.deltaY > 0 ? 1.1 : .9))); stDessiner(); };
}
function stCharger(T, e) {
  if (!ST.gl) return; ST.e = e || 1; ST.T = T;
  const b = stBornes(T).map(v => v * ST.e), h = Math.max(.3, b[4]), r = Math.max(.25, -b[0], b[3], -b[2], b[5]);
  ST.cible = [0, h / 2, 0]; ST.dist = Math.max(h, r * 2) * 1.75;
  ST.gl.bindBuffer(ST.gl.ARRAY_BUFFER, ST.buf); ST.gl.bufferData(ST.gl.ARRAY_BUFFER, apSommets(T), ST.gl.DYNAMIC_DRAW); ST.n = T.length * 3;
}
function stDessiner(vue) {      // vue : {yaw, pitch, l, h} = une image sans sol (planche, vignettes)
  const gl = ST.gl; if (!gl) return;
  const cv = gl.canvas, v = vue || {yaw: ST.yaw, pitch: ST.pitch, l: cv.clientWidth || 600, h: cv.clientHeight || 400};
  cv.width = v.l; cv.height = v.h; gl.viewport(0, 0, v.l, v.h); gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
  if (vue) gl.clearColor(1, 1, 1, 1); else gl.clearColor(1, .98, .94, 1);
  gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  const c = ST.cible, o = [c[0] + Math.sin(v.yaw) * Math.cos(v.pitch) * ST.dist, c[1] + Math.sin(v.pitch) * ST.dist, c[2] + Math.cos(v.yaw) * Math.cos(v.pitch) * ST.dist];
  const vp = mmul(perspective(.75, v.l / v.h, .05, 60), regarder(o, c));
  if (!vue) apDessiner(gl, ST.prog, ST.sol, ST.nsol, vp);
  apDessiner(gl, ST.prog, ST.buf, ST.n, mmul(vp, ech([ST.e, ST.e, ST.e])));
}
function stPlanche() {          // l'image de référence : face, profil, dos, trois quarts
  // c'est le modèle qui tourne, pas la caméra : chaque vue est éclairée de face (sinon le dos est dans le noir)
  const N = 640, c = document.createElement('canvas'), T = ST.T, e = ST.e, d = ST.dist; c.width = c.height = N * 2; const x = c.getContext('2d');
  [[0, 0], [Math.PI / 2, 0], [Math.PI, 0], [.65, .3]].forEach(([a, pitch], i) => {
    const m = rotY(-a); stCharger(T.map(t => [pt(m, t[0]), pt(m, t[1]), pt(m, t[2]), ...t.slice(3)]), e); ST.dist = d;
    stDessiner({yaw: 0, pitch, l: N, h: N}); x.drawImage(ST.gl.canvas, i % 2 * N, (i >> 1) * N); });
  stCharger(T, e); ST.dist = d; stDessiner(); return c;
}

// ---------------------------------------------------------------- la page
async function studioCharger() {
  if (!ST.gl) stGlInit($('st-vue'));
  const d = await api('studio', {}); for (const g of ['animones', 'decors', 'meubles']) d[g].forEach(x => { x.genre = g; });
  ST.donnees = d; if (!ST.idees.length) stTirer();
  stGenre(ST.genre);
}
const stListe = () => ST.genre === 'idees' ? ST.idees : ST.donnees[ST.genre].filter(x => { const f = ST.filtre.toLowerCase();
  return (!f || x.nom.toLowerCase().includes(f) || x.id.includes(f) || String(x.numero || '') === f) && !($('st-sans').checked && x.glb); });
function stGenre(g) {
  ST.genre = g; const idee = g === 'idees';
  document.querySelectorAll('[data-stg]').forEach(b => b.classList.toggle('gris', b.dataset.stg !== g));
  document.querySelectorAll('.st-idee').forEach(e => e.classList.toggle('cache', !idee)); document.querySelectorAll('.st-existant').forEach(e => e.classList.toggle('cache', idee));
  stListeDessiner(); const l = stListe(); if (l.length) stChoisir(l.find(x => ST.sel && x.genre === ST.sel.genre && x.id === ST.sel.id) || l[0]);
}
function stListeDessiner() {
  const l = stListe();
  if (ST.genre !== 'idees') $('st-liste').innerHTML = l.map(x => `<option value="${esc(x.id)}"${x === ST.sel ? ' selected' : ''}>${x.numero ? '#' + x.numero + ' ' : ''}${esc(x.nom)}${x.glb ? ' ✔' : ''}</option>`).join('');
  $('st-nb').textContent = l.length + (ST.genre === 'idees' ? ' idées' : ' dans la liste');
}
async function stChoisir(x) {
  const tour = ++ST.tour; ST.sel = x; let T = formesTriangles(x.formes || [], -1, false);
  $('st-titre').textContent = (x.numero ? '#' + x.numero + ' ' : '') + x.nom;
  if (x.genre === 'idees') { $('st-id').value = stIdLibre(x.id); $('st-nom').value = x.nom.slice(0, 40); } else $('st-liste').value = x.id;
  document.querySelectorAll('#st-idees .tx-c').forEach((e, i) => e.classList.toggle('sel', ST.idees[i] === x));
  stEcrire();
  if (x.glb) try { const g = await glbCharger(x.glb); T = x.genre === 'animones' ? g : g.concat(T); } catch (e) { toast(x.glb + ' : ' + e.message); }
  if (tour !== ST.tour) return;       // un autre a été choisi pendant le chargement
  stCharger(T, x.echelle); stDessiner();
}
function stEcrire() {
  const x = ST.sel; if (!x) return;
  const c = $('st-cible').value, p = stPrompt(x, c);
  $('st-prompt').value = p; $('st-compte').textContent = p.length + ' signes'; $('st-negatif').value = stNegatif(x);
  $('st-neg').classList.toggle('cache', c !== 'gen3d' && c !== 'image'); $('st-retour').classList.toggle('cache', c !== 'json');
  $('st-info').textContent = stResume(x).dim.map(v => v.toFixed(2).replace('.', ',')).join(' × ') + ' m · ' + (x.formes || []).length + ' formes' + (x.genre === 'idees' ? ' · ' + x.idee : x.glb ? ' · a déjà un modèle .glb importé' : '');
}
function stTirer() {
  const amb = $('st-amb').value, sorte = $('st-sorte').value, vus = new Set(); ST.idees = [];
  for (let i = 0; ST.idees.length < 12; i++) {       // 12 idées différentes, tant que le choix d'ambiance et de sorte le permet
    const x = stInventer(Math.floor(Math.random() * 4294967296), amb, sorte); if (vus.has(x.id) && i < 100) continue;
    vus.add(x.id); ST.idees.push(x); }
  if (ST.gl) for (const x of ST.idees) { stCharger(formesTriangles(x.formes, -1, false), 1); stDessiner({yaw: .6, pitch: .25, l: 160, h: 160}); x.image = ST.gl.canvas.toDataURL('image/png'); }
  $('st-idees').innerHTML = ST.idees.map((x, i) => `<div class="tx-c" data-i="${i}">${x.image ? `<img src="${x.image}" alt="">` : ''}${esc(x.nom)}</div>`).join('');
  document.querySelectorAll('#st-idees .tx-c').forEach(e => { e.onclick = () => stChoisir(ST.idees[+e.dataset.i]); });
}
// navigator.clipboard n'existe pas en http:// sur l'adresse du NAS : la vieille méthode prend le relais
async function stCopier(champ) {
  try { await navigator.clipboard.writeText(champ.value); }
  catch (e) { champ.focus(); champ.select(); if (!document.execCommand('copy')) throw new Error('Copie refusée par le navigateur : le texte est sélectionné, fais Ctrl+C.'); }
  toast('Copié.');
}
function stTelecharger(blob, nom) {
  const a = document.createElement('a'); a.href = URL.createObjectURL(blob); a.download = nom;
  document.body.appendChild(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 60000);
}
function stTous(csv) {          // tous les prompts de la liste (ce que montre la recherche), dans un fichier
  const l = stListe(), c = $('st-cible').value, q = t => '"' + String(t).replace(/"/g, '""') + '"';
  if (!l.length) throw new Error('La liste est vide.');
  return csv ? '\ufeff' + ['id;nom;prompt;negatif', ...l.map(x => [x.id, x.nom, stPrompt(x, c), c === 'gen3d' || c === 'image' ? stNegatif(x) : ''].map(q).join(';'))].join('\r\n')
    : l.map(x => `===== ${x.numero ? '#' + x.numero + ' ' : ''}${x.nom} (${x.id}) =====\n${stPrompt(x, c)}\n`).join('\n');
}
async function stEditeur(x) {     // ouvre l'éditeur (Animones, décors, meubles) sur ce modèle ; faux si on a gardé les changements d'un autre
  if (x.genre === 'animones') {
    await page('modeles'); if (!M3.fiche || M3.fiche.id !== x.id) await modeleOuvrir(x.id);
    return !!M3.fiche && M3.fiche.id === x.id; }
  sous3d = x.genre; await page('meubles');
  if (!MB.fiche || MB.fiche.sorte !== x.id) await meubleOuvrir(x.id);
  return !!MB.fiche && MB.fiche.sorte === x.id;
}
function stLireRecette(t) {       // la réponse de l'IA : le tableau JSON, même entouré de texte ou de ```
  const a = t.indexOf('['), b = t.lastIndexOf(']'); let m = null;
  try { m = JSON.parse(t.slice(a, b + 1)); } catch (e) { m = null; }
  if (a < 0 || !Array.isArray(m) || !m.length) throw new Error('Pas de tableau JSON lisible dans cette réponse.');
  const n3 = v => Array.isArray(v) && v.length === 3 && v.every(Number.isFinite);
  m.forEach((s, i) => { if (!s || !ST_FORMES[s.forme] || !n3(s.pos) || !n3(s.taille) || (s.rot && !n3(s.rot)) || !/^#[0-9a-f]{6}$/i.test(s.couleur || ''))
    throw new Error(`La forme n° ${i + 1} est mal écrite : demande à l'IA de la corriger.`); });
  return m;
}
async function stColler() {
  const m = stLireRecette($('st-reponse').value), x = ST.sel;
  if (x.genre === 'idees') { x.formes = m; $('st-reponse').value = ''; await stChoisir(x); toast(m.length + ' formes reçues : « Créer ce décor » pour le garder.'); return; }
  if (!await stEditeur(x)) return;
  if (x.genre === 'animones') {
    if (M3.fiche.blender) throw new Error(x.nom + ' a un modèle importé : « Revenir aux formes » d\'abord, puis recoller.');
    memo(); M3.modele = m; M3.sel = -1; toutRedessiner();
  } else { mbMemo(); MB.formes = m; MB.sel = -1; mbTout(); }
  $('st-reponse').value = ''; toast(m.length + ' formes reçues : regarde, puis « Enregistrer sur le NAS ».');
}
async function stCreer() {
  const x = ST.sel, nom = $('st-id').value.trim().toLowerCase(), titre = $('st-nom').value.trim() || x.nom;
  await api('decor_nouveau', {nom, titre});
  try { await api('decor_ecrire', {nom, titre, formes: x.formes, tourner: x.tourner, varier: x.tourner ? .12 : 0}); }
  catch (e) { await api('decor_supprimer', {nom}); throw e; }
  ST.donnees.decors.push({genre: 'decors', id: nom, nom: titre, formes: x.formes, glb: '', batiment: false});
  $('st-id').value = stIdLibre(x.id); toast(`« ${titre} » est dans les décors (${nom}) : pose-le avec l'atelier → Cartes.`);
}
(function stBoutons() {
  const opt = (id, o, tout) => { $(id).innerHTML = (tout ? `<option value="">${tout}</option>` : '') + Object.entries(o).map(([k, v]) => `<option value="${k}">${esc(v)}</option>`).join(''); };
  const noms = (o, k) => Object.fromEntries(Object.entries(o).map(([c, v]) => [c, v[k]]));
  opt('st-cible', ST_CIBLES); opt('st-style', noms(ST_STYLES, 0)); opt('st-amb', noms(ST_AMB, 'fr'), 'ambiance au hasard'); opt('st-sorte', noms(ST_SORTES, 'fr'), 'sorte au hasard');
  document.querySelectorAll('[data-stg]').forEach(b => { b.onclick = () => { ST.filtre = $('st-chercher').value = ''; if (ST.donnees) stGenre(b.dataset.stg); }; });
  $('st-chercher').oninput = e => { ST.filtre = e.target.value; stListeDessiner(); }; $('st-sans').onchange = stListeDessiner;
  $('st-liste').onchange = e => stChoisir(ST.donnees[ST.genre].find(x => x.id === e.target.value));
  for (const i of ['st-cible', 'st-style', 'st-langue']) $(i).onchange = stEcrire;
  $('st-plus').oninput = stEcrire;
  $('st-tirer').onclick = $('st-amb').onchange = $('st-sorte').onchange = () => { stTirer(); stListeDessiner(); stChoisir(ST.idees[0]); };
  const b = (id, f) => { $(id).onclick = () => agir($(id), async () => { if (ST.sel) await f(); }); };
  b('st-copier', () => stCopier($('st-prompt'))); b('st-copier-neg', () => stCopier($('st-negatif')));
  const fichier = csv => { const n = `prompts-${ST.genre}-${$('st-cible').value}.${csv ? 'csv' : 'txt'}`; stTelecharger(new Blob([stTous(csv)], {type: csv ? 'text/csv' : 'text/plain'}), n); toast(n + ' : ' + stListe().length + ' prompts.'); };
  b('st-txt', () => fichier(false)); b('st-csv', () => fichier(true));
  b('st-vues', async () => { if (!ST.gl) throw new Error('Pas d\'aperçu dans ce navigateur.'); const c = stPlanche(); stTelecharger(await new Promise(ok => c.toBlob(ok, 'image/png')), ST.sel.id + '-4-vues.png'); });
  b('st-editer', () => stEditeur(ST.sel)); b('st-coller', stColler); b('st-creer', stCreer);
})();
