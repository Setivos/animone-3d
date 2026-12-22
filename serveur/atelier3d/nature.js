/* nature.js — la page « Nature » de l'atelier (steve, 2026-12-22 : « tous modifiable dans admin et atelier ») : contenu/nature3d.json,
   lu par source/nature.h et source/vie_nature.h. Un cadre par sujet, chacun avec ses noms et ses curseurs (NATURE_PARTIES).
   Les images (herbe, eau, traces, sols, nuages) sont dans Modèles 3D → Textures ; les oiseaux, papillons et poissons dans Modèles 3D → Décors. */
const natCurseur = (n, a, max) => ({n, a, min: 0, max: max || 2, pas: 0.05});
const NAT_LETTRES = 'Les lettres des sols, comme sur les cartes (la liste est en bas de la page).';
const NATURE_PARTIES = [
  ['vent', '🍃 Le vent', 'Il fait bouger l\'herbe et les feuillages. Il souffle plus fort sous l\'orage, presque pas dans la brume. Chaque carte peut avoir le sien (Cartes → Réglages de la carte → Vent).', {
    force: natCurseur('Force du vent', '0 = rien ne bouge, 1 = normal.'), vitesse: natCurseur('Vitesse des balancements'), ecarter: natCurseur('L\'herbe s\'écarte au passage', '0 = elle ne s\'écarte pas.'),
    souples: {n: 'Souplesse de chaque décor', a: '0 = raide, 1 = très souple. Vaut pour tous les noms qui commencent pareil (« arbre » compte aussi pour « arbre-mort »). La case « Souple au vent » d\'un décor (Modèles 3D → Décors) passe avant.', dico: 1, ref: 'dl-decors', defaut: 0.5, ajout: 'un décor'}}],
  ['herbe', '🌱 Les touffes d\'herbe', 'De petites touffes posées au hasard sur les sols d\'herbe.', {
    actif: {n: 'Des touffes d\'herbe'}, densite: {n: 'Combien', a: 'La part des cases qui ont des touffes. Beaucoup d\'herbe ralentit la Switch.', min: 0, max: 1, pas: 0.05},
    hauteur: {n: 'Hauteur', u: 'mètres', min: 0.05, max: 0.8, pas: 0.01}, largeur: {n: 'Largeur', u: 'mètres', min: 0.1, max: 1.5, pas: 0.05},
    texture: {n: 'Image', ref: 'dl-textures'}, sols: {n: 'Sur quels sols', a: NAT_LETTRES}}],
  ['sols', '🟫 Les images des sols', 'Une image grise, teintée par la couleur du sol de la carte.', {
    sols: {n: 'Sur quels sols', a: NAT_LETTRES}, rep: {n: 'Répétitions', u: 'par mètre', min: 0.1, max: 4, pas: 0.1}}],
  ['eau', '💧 L\'eau', 'Les reflets suivent aussi le réglage « Détails de la nature » du joueur.', {
    texture: {n: 'Image des vaguelettes', ref: 'dl-textures'}, vagues: natCurseur('Hauteur des vagues'), ecume: natCurseur('Écume au bord'), reflets: natCurseur('Reflets du décor'), brillance: natCurseur('Éclats du soleil')}],
  ['traces', '👣 Les traces de pas', 'Dans la neige, le sable, la boue ; elles s\'effacent toutes seules.', {
    actif: {n: 'Des traces de pas'}, duree: {n: 'Elles restent', u: 'secondes', min: 5, max: 180, pas: 5}, pas: {n: 'Image d\'une chaussure', ref: 'dl-textures'}, patte: {n: 'Image d\'une patte', ref: 'dl-textures'},
    sols: {n: 'Sur quels sols, de quelle couleur', dico: 1, ref: 'dl-sols', defaut: '#8a6a48', ajout: 'une lettre de sol'}, boue: {n: 'Couleur dans la boue (quand il pleut)'}}],
  ['vie', '🐦 Oiseaux, papillons, poissons', 'Combien il y en a en même temps autour du joueur. Leurs modèles : Modèles 3D → Décors (vie-oiseau, vie-papillon, vie-poisson) ; leurs parties blanches prennent ces couleurs.', {
    oiseaux: {n: 'Oiseaux posés', min: 0, max: 12}, papillons: {n: 'Papillons', min: 0, max: 14}, poissons: {n: 'Poissons', min: 0, max: 12}, vols: {n: 'Des vols d\'oiseaux dans le ciel'},
    couleursOiseaux: {n: 'Couleurs des oiseaux', couleurs: 1}, couleursPapillons: {n: 'Couleurs des papillons', couleurs: 1}, couleursPoissons: {n: 'Couleurs des poissons', couleurs: 1}}],
  ['nuages', '☁ Les nuages', '', {nombre: {n: 'Nuages dans le ciel', min: 0, max: 16}, ombres: natCurseur('Leur ombre sur le sol'), texture: {n: 'Image', ref: 'dl-textures'}}],
  ['brouillard', '🌫 Le brouillard et le lointain', 'Chaque carte peut avoir le sien (Cartes → Réglages de la carte → Brouillard), et le joueur choisit dans ses Options.', {
    proche: natCurseur('Le brouillard commence', 'Plus grand = plus loin.', 3), loin: natCurseur('On ne voit plus rien à partir de', 'Plus grand = plus loin.', 3), matin: natCurseur('Brume du matin'), collines: natCurseur('Collines au loin')}],
];

/* une liste proposée dans les champs (datalist) */
function natListe(id, l) {
  let d = $(id); if (!d) { d = el('datalist', {id}); document.body.append(d); }
  d.innerHTML = l.map(x => `<option value="${esc(x.id)}">${esc(x.nom || '')}</option>`).join('');
}

PAGES.nature = async z => {
  const F = 'nature3d.json', f = await ouvrir(F);
  natListe('dl-sols', SOLS.map(s => ({id: s[0], nom: s[1] + ' ( ' + s[0] + ' )'}))); natListe('dl-decors', IDX.decors || []);
  try { const t = await api('textures', {}); natListe('dl-textures', (t.textures || []).map(x => ({id: x.nom || x}))); } catch (e) { /* la liste proposée manque : on peut écrire le nom */ }
  z.append(el('h2', {class: 'titre'}, 'Nature'),
    el('p', {class: 'aide'}, 'Le vent, l\'herbe, l\'eau, les traces de pas, les petits animaux, les nuages et le brouillard. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🧊 Changer les images et les modèles'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('nature'))}, 'Versions')));
  for (const [cle, titre, aide, champs] of NATURE_PARTIES) {
    if (!f.donnees[cle] || typeof f.donnees[cle] !== 'object') continue;
    const zf = el('div', {}), ctx = {champs, json: false, change: () => changer(F), redessiner: () => dessiner()};
    const dessiner = () => { zf.innerHTML = ''; zf.append(objet(f.donnees[cle], ctx, 0)); };
    dessiner(); z.append(el('div', {class: 'carte'}, el('h2', {}, titre), aide ? el('p', {class: 'aide'}, aide) : '', zf));
  }
  z.append(el('div', {class: 'carte'}, el('h2', {}, 'Les lettres des sols'),
    el('div', {class: 'f-puces'}, ...SOLS.map(s => el('span', {class: 'f-puce'}, el('b', {style: 'font-family:monospace'}, s[0]), ' ' + s[1])))));
};
