/* vie.js — la page « Vie du village » de l'atelier (idée 8 de steve, 2026-12-23) : contenu/vie3d.json, lu par source/vie_village.h.
   Un cadre par sujet (VIE_PARTIES : un nouveau réglage s'y décrit), puis le tableau des habitants : leur maison, leur métier, leurs heures. */
'use strict';
const VIE_JOURS = [[0, 'Dimanche'], [1, 'Lundi'], [2, 'Mardi'], [3, 'Mercredi'], [4, 'Jeudi'], [5, 'Vendredi'], [6, 'Samedi']];
const VIE_HEURE = (n, a) => ({n, a, u: 'h', min: 0, max: 24, pas: 0.5});
const VIE_VILLAGES = {n: 'Dans quels villages', a: 'Aucun = dans tous les villages.', ref: 'dl-vie-villages'};
const VIE_PHRASES = {n: 'Phrases', a: 'Une au hasard, au-dessus de leur tête, quand le joueur est tout près.'};
const VIE_PARTIES = [
  ['horaires', '🕖 Les horaires', 'Le matin, chaque habitant sort de chez lui ; le soir, il rentre. La nuit, on peut entrer lui parler (il dort). Un métier ou un habitant peut avoir ses heures à lui.', {
    lever: VIE_HEURE('Ils sortent à'), coucher: VIE_HEURE('Ils rentrent à'), dodo: VIE_HEURE('Ils sont au lit à'),
    decalage: {n: 'Décalage entre habitants', a: 'Pour qu\'ils ne sortent pas tous en même temps.', u: 'minutes', min: 0, max: 180, pas: 10}, vitesse: {n: 'Vitesse de marche', u: 'm/s', min: 0.5, max: 3, pas: 0.1}}],
  ['activites', '🎈 Les activités', 'Ce qu\'ils font de leur journée. Un métier choisit trois fois plus souvent ce qu\'il aime.', {
    id: {cache: 1}, nom: {n: 'Activité'}, poids: {n: 'Souvent', a: '0 = jamais ; 40 = deux fois plus que 20.', min: 0, max: 100}, min: {n: 'Dure au moins', u: 's', min: 1, max: 120}, max: {n: 'Dure au plus', u: 's', min: 1, max: 240}}],
  ['metiers', '👒 Les métiers', 'Ce qu\'ils aiment, et leurs heures si elles sont différentes. Le métier de chacun se choisit dans le tableau plus bas.', {
    id: {n: 'Identifiant', a: 'Ne pas le changer.'}, nom: {n: 'Nom'}, aime: {n: 'Aime', ref: 'dl-vie-activites'}, lever: VIE_HEURE('Sort à'), coucher: VIE_HEURE('Rentre à')}],
  ['pluie', '☔ La pluie', 'Certains ouvrent leur parapluie et continuent ; les autres courent s\'abriter sous le kiosque, devant une façade ou chez eux.', {
    meteos: {n: 'Ils s\'abritent par', ref: 'dl-vie-meteos'}, parapluies: {n: 'Habitants qui ont un parapluie', u: '%', min: 0, max: 100, pas: 5}}],
  ['marche', '🥕 Le marché', 'Des étals sur la place du quartier, un jour par semaine. Les stands changent d\'un village à l\'autre et d\'une semaine à l\'autre.', {
    actif: {n: 'Un marché dans les villages'}, jour: {n: 'Jour', choix: VIE_JOURS}, de: VIE_HEURE('Ouvre à'), a: VIE_HEURE('Ferme à'), villages: VIE_VILLAGES, nombre: {n: 'Étals par village', min: 1, max: 6},
    remise: {n: 'Moins cher que le prix indiqué de', u: '%', min: 0, max: 90, pas: 5}, annonce: {n: 'Annonce en arrivant au village'}, stands: {n: 'Les stands'}, id: {n: 'Identifiant', a: 'L\'étal est le décor « etal-<identifiant> » (Modèles 3D → Décors).'},
    nom: {n: 'Vendeur', a: 'Sa tenue : Habitants → par son nom.'}, couleur: {n: 'Couleur'}, cheveux: {n: 'Cheveux'}, habit: {n: 'Habit'}, texte: {n: 'Ce qu\'il dit'}, objets: {n: 'Ce qu\'il vend', a: 'objet:prix', ref: 'dl-objets'}}],
  ['fetes', '🏮 Les fêtes de quartier', 'Chaque semaine, le quartier se retrouve sur la place : guirlandes de lampions, buffet, danse, et un petit cadeau par fête pour le joueur.', {
    actif: {n: 'Des fêtes dans les villages'}, liste: {n: 'Les fêtes'}, id: {n: 'Identifiant'}, nom: {n: 'Nom'}, jour: {n: 'Jour', choix: VIE_JOURS}, de: VIE_HEURE('Commence à'), a: VIE_HEURE('Finit à'), villages: VIE_VILLAGES,
    hote: {n: 'Qui tient le buffet', a: 'Sa tenue : Habitants → par son nom.'}, texte: {n: 'Ce qu\'il dit'}, cadeau: {n: 'Cadeau', paires: {ref: 'dl-objets', nombre: 'x', defaut: 1}}}],
  ['phrases', '💬 Les petites phrases', 'Ce qu\'ils se disent quand on passe près d\'eux.', {bavardage: {...VIE_PHRASES, n: 'Quand ils bavardent'}, pluie: {...VIE_PHRASES, n: 'À l\'abri de la pluie'}, marche: {...VIE_PHRASES, n: 'Au marché'}, fete: {...VIE_PHRASES, n: 'À la fête'}}],
];

PAGES.vie = async z => {
  const F = 'vie3d.json', f = await ouvrir(F), D = f.donnees, nomCarte = id => (IDX.cartes.find(c => c.id === id) || {}).nom || id;
  const villages = Object.keys(D.villages || {});
  natListe('dl-vie-villages', villages.map(id => ({id, nom: nomCarte(id)}))); natListe('dl-vie-activites', D.activites || []);
  natListe('dl-vie-meteos', ['pluie', 'orage', 'neige', 'brouillard', 'sable'].map(id => ({id})));
  z.append(el('h2', {class: 'titre'}, '🏡 Vie du village'),
    el('p', {class: 'aide'}, 'Chaque habitant a sa maison, ses horaires et ses activités. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('label', {}, el('input', {type: 'checkbox', checked: D.actif !== 0 && D.actif !== false, onchange: e => { D.actif = e.target.checked; changer(F); }}), ' Les habitants vivent leur journée (décoché : ils restent à leur place)'),
      el('button', {class: 'b gris petit', onclick: () => onglet('habitants')}, '👕 Leurs tenues'), el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🧊 Les modèles'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('vie'))}, 'Versions')));
  for (const [cle, titre, aide, champs] of VIE_PARTIES) {
    if (!D[cle] || typeof D[cle] !== 'object') continue;
    const zf = el('div', {}), ctx = {champs, json: false, change: () => changer(F), redessiner: () => dessiner()};
    const dessiner = () => { zf.innerHTML = ''; zf.append(Array.isArray(D[cle]) ? liste(D[cle], ctx, 0) : objet(D[cle], ctx, 0)); };
    dessiner(); z.append(el('details', {class: 'carte', open: cle === 'horaires'}, el('summary', {}, el('b', {}, titre)), el('p', {class: 'aide'}, aide), zf));
  }
  /* qui habite où */
  const t = el('table', {class: 't'}), qui = el('select', {'aria-label': 'Village', onchange: () => lignes()}, el('option', {value: ''}, 'Tous les villages'), ...villages.map(v => el('option', {value: v}, nomCarte(v))));
  const heure = (h, cle) => el('td', {}, el('input', {type: 'number', min: 0, max: 24, step: 0.5, style: 'width:5em', placeholder: 'métier', value: h[cle] ?? '', 'aria-label': (cle === 'lever' ? 'Sort à : ' : 'Rentre à : ') + h.nom,
    oninput: e => { if (e.target.value === '') delete h[cle]; else h[cle] = Math.min(24, Math.max(0, +e.target.value || 0)); changer(F); }}));
  const lignes = () => {
    t.innerHTML = ''; t.append(el('tr', {}, ...['Habitant', 'Village', 'Sa maison', 'Métier', 'Sort à', 'Rentre à', ''].map(x => el('th', {}, x))));
    for (const [cle, h] of Object.entries(D.habitants || {})) {
      const v = cle.split(':')[0]; if (qui.value && qui.value !== v) continue;
      t.append(el('tr', {}, el('td', {}, el('a', {href: '#habitants/' + cle}, el('b', {}, h.nom || cle))), el('td', {}, nomCarte(v)),
        el('td', {}, el('input', {type: 'text', list: 'dl-cartes', value: h.chez || '', 'aria-label': 'Maison : ' + h.nom, oninput: e => { h.chez = e.target.value.trim(); changer(F); }})),
        el('td', {}, el('select', {'aria-label': 'Métier : ' + h.nom, onchange: e => { h.metier = e.target.value; changer(F); }}, ...(D.metiers || []).map(m => el('option', {value: m.id, selected: m.id === h.metier}, m.nom)))),
        heure(h, 'lever'), heure(h, 'coucher'), el('td', {}, el('a', {class: 'b gris petit', href: '#cartes/' + h.chez}, 'Aménager'))));
    }
  };
  lignes();
  z.append(el('div', {class: 'carte'}, el('h2', {}, '🗝 Les habitants et leur maison'),
    el('p', {class: 'aide'}, 'Leur maison est une carte : elle a un lit, et une porte dans le village y mène (outil Passage des Cartes). Sans porte vers sa maison, l\'habitant vit dehors, comme avant. Heures vides = celles du métier.'),
    el('div', {class: 'outils'}, qui), t));
};
