/* quetes3d.js : l'onglet « Quêtes 3D » (idée 3 de steve, 2026-12-23) : tout ce que lit source/quetes3d.h dans contenu/quetes3d.json.
   Les quêtes nouvelles, les quêtes d'Animone 2D enrichies (quetes.json reste sa copie), leurs étapes, les personnages et les portes
   ajoutés aux cartes, les fins de chapitre, les réglages, et les variantes de couleur (variantes_rares.json, « variantes » d'une carte).
   Un champ vide n'est pas écrit : enregistrer sans rien changer ne change rien. */
'use strict';
const Q3_MOMENTS = [['', 'À toute heure'], ['jour', 'Le jour'], ['nuit', 'La nuit']];
const Q3_GENRES = [['histoire', '📖 Histoire'], ['habitant', '🏡 Habitants'], ['defi', '🏆 Défi']];
/* ce que « faire » sait compter : les événements du jeu, puis les compteurs des tutoriels (fiches_aventure.js) */
const Q3_FAIRE = [['photo', 'Prendre une photo'], ['attraper', 'Attraper un Animone'], ['vaincre', 'Battre un Animone sauvage'], ['dresseur', 'Battre un dresseur'], ['calin', 'Faire un câlin'],
  ['pecher', 'Pêcher'], ['cuisiner', 'Cuisiner un plat'], ['recolter', 'Récolter'], ['geste:saluer', 'Geste : saluer'], ['geste:danser', 'Geste : danser'], ['geste:assis', 'Geste : s\'asseoir'],
  ['geste:applaudir', 'Geste : applaudir'], ['geste:joie', 'Geste : sauter de joie'], ['geste:rire', 'Geste : rire'], ['geste:pleurer', 'Geste : pleurer'], ['geste:colere', 'Geste : se fâcher'],
  ['geste:coeur', 'Geste : envoyer un cœur'], ['geste:dormir', 'Geste : dormir'], ['geste:victoire', 'Geste : victoire'], ['geste:penser', 'Geste : réfléchir']];
/* un champ : [clé, nom, genre, aide]. Genres : texte, long, nombre, ouinon, carte, qui (un habitant de la carte de l'étape), objet, don (« objet:nombre »),
   animone, variante, decor, type, moment, equipe, lignes (une par ligne), faire, region, compteur, cases, reponses */
const Q3_ETAPES = {
  parler: {n: '💬 Parler à quelqu\'un', c: [['carte', 'Sur la carte', 'carte'], ['qui', 'À qui', 'qui'], ['dit', 'Ce qu\'il répond', 'long', '« | » change de bulle ; [joie], [triste], [colere], [surprise]… choisit son visage.'],
    ['question', 'Puis il demande', 'texte'], ['reponses', 'Les réponses', 'reponses'], ['donne', 'Il donne', 'don'], ['prendre', 'Il prend au joueur', 'don'], ['avec', 'Seulement avec cet Animone dans l\'équipe', 'animone', 'Un Animone, ou « type:flamme », ou « variante:pastel » (« variante:toutes » : n\'importe quelle couleur).'], ['sans', 'Ce qu\'il dit s\'il manque quelque chose', 'long'],
    ['moment', 'Quand', 'moment'], ['equipe', 'Puis un combat contre', 'equipe'], ['argent', 'Gagné au combat (pièces)', 'nombre']]},
  aller: {n: '🧭 Aller quelque part', c: [['carte', 'Sur la carte', 'carte'], ['x', 'Case X (vide : toute la carte)', 'nombre'], ['y', 'Case Y', 'nombre'], ['rayon', 'À moins de (cases)', 'nombre'], ['lieu', 'Un endroit choisi par le jeu', 'ouinon'],
    ['moment', 'Quand', 'moment'], ['dit', 'Ce qui se dit en arrivant', 'long']]},
  chercher: {n: '🔎 Chercher des choses par terre', c: [['carte', 'Sur la carte', 'carte'], ['nombre', 'Combien', 'nombre'], ['modele', 'Modèle (Décors)', 'decor'], ['trouve', 'En en trouvant une', 'long'], ['textes', 'Ou un texte pour chacune', 'lignes'],
    ['lieux', 'Leurs cases (vide : choisies par le jeu)', 'cases'], ['donne', 'Chacune donne', 'don'], ['moment', 'Quand', 'moment'], ['fleche', 'La flèche les montre', 'ouinon', '', true]]},
  faire: {n: '✨ Faire quelque chose', c: [['quoi', 'Quoi', 'faire'], ['nombre', 'Combien de fois', 'nombre'], ['carte', 'Sur la carte (vide : partout)', 'carte'], ['region', 'Dans la région', 'region'], ['pres', 'Près de', 'qui'],
    ['typeAnimone', 'Animone de type', 'type'], ['espece', 'Cet Animone', 'animone'], ['variante', 'De cette couleur', 'variante'], ['moment', 'Quand', 'moment']]},
  objet: {n: '🎒 Avoir un objet', c: [['objet', 'Objet', 'objet'], ['nombre', 'Combien', 'nombre'], ['carte', 'Où l\'apporter', 'carte']]},
  attraper: {n: '🐾 Avoir un Animone', c: [['espece', 'Lequel', 'animone'], ['carte', 'Où le chercher', 'carte']]},
  especes: {n: '📕 Avoir vu grandir sa collection', c: [['nombre', 'Combien d\'espèces', 'nombre']]},
  drapeau: {n: '🚩 Attendre un événement', c: [['drapeau', 'Drapeau posé par le jeu', 'texte', 'Un combat gagné, un badge (« badge-palette »), un levier…'], ['carte', 'Où cela se passe', 'carte']]},
  compteur: {n: '🔢 Atteindre un nombre', c: [['compteur', 'Quoi', 'compteur'], ['nombre', 'Combien', 'nombre'], ['carte', 'Où aller', 'carte']]}};
const Q3_CARTES = {};      // les noms des habitants de chaque carte, lus une fois
async function q3Noms(carte) {
  if (!carte) return [];
  if (!Q3_CARTES[carte]) { try { const j = (await api('atelier/lire', {chemin: 'cartes/' + carte + '.json'})).donnees; Q3_CARTES[carte] = (j.habitants || []).map(h => h.nom).filter(Boolean); } catch (e) { return []; } }
  const plus = ((OUVERTS['quetes3d.json'] || {donnees: {}}).donnees.acteurs || []).filter(a => a.carte === carte).map(a => a.nom);
  return [...new Set([...Q3_CARTES[carte], ...plus])];
}
const q3Aide = t => t ? el('div', {class: 'f-aide-champ'}, t) : null;
const q3Ligne = (nom, ...quoi) => el('div', {class: 'f-ligne'}, el('label', {}, nom), el('div', {class: 'f-val'}, ...quoi));
const q3Mettre = (o, k, v, ch) => { if (v === '' || v === undefined || v === null || (Array.isArray(v) && !v.length)) delete o[k]; else o[k] = v; ch(); };
/* « objet:nombre » (nombre 1 : juste l'objet, comme il est écrit) */
function q3Don(v, maj) {
  const [id0, n0] = String(v || '').split(':'); let id = id0, n = +n0 || 1; const ecrire = () => maj(id ? (n > 1 || n0 ? id + ':' + n : id) : '');
  return el('span', {class: 'f-paire'}, el('input', {type: 'text', list: 'dl-objets', value: id, placeholder: '(aucun)', oninput: e => { id = e.target.value.trim(); ecrire(); }}),
    el('input', {type: 'number', min: 1, value: n, style: 'width:5em', 'aria-label': 'Nombre', oninput: e => { n = Math.max(1, +e.target.value || 1); ecrire(); }}));
}
function q3Dons(l0, maj) {      // une liste de dons
  const l = (l0 || []).slice(), z = el('div', {class: 'f-mini'});
  const dessiner = () => { z.innerHTML = '';
    l.forEach((x, i) => z.append(el('div', {class: 'f-paire'}, q3Don(x, v => { l[i] = v; maj(l.filter(Boolean)); }), el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { l.splice(i, 1); maj(l.filter(Boolean)); dessiner(); }}, '✕'))));
    z.append(el('button', {class: 'b gris petit', style: 'align-self:flex-start', onclick: () => { l.push(''); dessiner(); }}, '+ Un objet')); };
  dessiner(); return z;
}
/* un champ de q3 : renvoie sa ligne, ou une promesse d'aide pour les noms */
function q3Champ(o, def, ch, redessiner) {
  const [k, nom, genre, aide, defaut] = def, v = o[k], m = nv => q3Mettre(o, k, nv, ch);
  const texte = (ref, plus) => el('input', {type: 'text', list: ref, value: v ?? '', oninput: e => { m(e.target.value); if (plus) plus(); }});
  let c;
  if (genre === 'long') c = el('textarea', {rows: Math.min(6, 2 + Math.floor(String(v || '').length / 90)), oninput: e => m(e.target.value)}, v || '');
  else if (genre === 'lignes') c = el('textarea', {rows: Math.max(2, (v || []).length), placeholder: 'Un par ligne', oninput: e => m(e.target.value.split('\n').filter(x => x.trim()))}, (v || []).join('\n'));
  else if (genre === 'nombre') c = el('input', {type: 'number', value: v ?? '', style: 'width:7em', oninput: e => m(e.target.value === '' ? '' : +e.target.value)});
  else if (genre === 'ouinon') c = caseOuiNon(v ?? !!defaut, x => m(x === !!defaut ? '' : x));
  else if (genre === 'moment') c = champChoix(v || '', Q3_MOMENTS, m);
  else if (genre === 'genre') c = champChoix(v || 'habitant', Q3_GENRES, m);
  else if (genre === 'carte') { c = texte('dl-cartes'); c.onchange = () => redessiner && redessiner(); }
  else if (genre === 'objet') c = texte('dl-objets');
  else if (genre === 'animone') c = texte('dl-animones');
  else if (genre === 'variante') c = texte('dl-variantes');
  else if (genre === 'quete') c = texte('dl-quetes');
  else if (genre === 'decor') c = texte('dl-decors3d');
  else if (genre === 'type') c = champChoix(v || '', [['', 'Tous'], ...IDX.types.map(t => [t, t])], m);
  else if (genre === 'region') c = champChoix(String(v ?? ''), [['', 'Partout'], ...CHAMPS.region.choix], x => m(x === '' ? '' : +x));
  else if (genre === 'faire' || genre === 'compteur') {
    const base = genre === 'faire' ? Q3_FAIRE : [], vus = base.map(x => x[0]), g = typeof D2 !== 'undefined' && D2.COMPTEURS_TUTO || [];
    c = champChoix(v || '', [['', '(choisir)'], ...base, ...g.flatMap(([gr, l]) => l.filter(x => !vus.includes(x[0]) && !x[1].includes('talkie')).map(([a, b]) => [a, gr + ' : ' + b]))], m); }
  else if (genre === 'don') c = q3Don(v, m);
  else if (genre === 'dons') c = q3Dons(v, m);
  else if (genre === 'equipe') c = champPaires(v || '', CHAMPS.equipe.paires, m);
  else if (genre === 'cases') c = el('input', {type: 'text', value: (v || []).map(p => p.join(',')).join(' ; '), placeholder: 'x,y ; x,y', oninput: e => m(e.target.value.split(';').map(s => s.split(',').map(Number)).filter(p => p.length === 2 && p.every(n => !isNaN(n))))});
  else if (genre === 'qui') { const id = 'dl-q3-qui-' + (++q3Num); const d = el('datalist', {id}); c = el('span', {}, texte(id), d);
    q3Noms(o.carte).then(l => d.append(...l.map(n => el('option', {value: n})))); }
  else if (genre === 'reponses') c = q3Reponses(o, k, ch);
  else c = texte();
  return q3Ligne(nom, c, q3Aide(aide));
}
let q3Num = 0;
function q3Reponses(o, k, ch) {
  const z = el('div', {class: 'f-mini'});
  const dessiner = () => { z.innerHTML = '';
    (o[k] || []).forEach((r, i) => z.append(el('div', {class: 'f-bloc'},
      el('div', {class: 'f-paire'}, el('input', {type: 'text', value: r.texte || '', placeholder: 'Ce que dit le joueur', oninput: e => { r.texte = e.target.value; ch(); }}),
        el('label', {class: 'f-case'}, el('input', {type: 'checkbox', checked: !!r.bon, onchange: e => { if (e.target.checked) r.bon = true; else delete r.bon; ch(); }}), 'Bonne réponse (l\'étape est faite)'),
        el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { o[k].splice(i, 1); if (!o[k].length) delete o[k]; ch(); dessiner(); }}, '✕')),
      el('textarea', {rows: 2, placeholder: 'Ce qu\'on lui répond', oninput: e => q3Mettre(r, 'dit', e.target.value, ch)}, r.dit || ''))));
    z.append(el('button', {class: 'b gris petit', style: 'align-self:flex-start', onclick: () => { (o[k] = o[k] || []).push({texte: '', dit: '', bon: true}); ch(); dessiner(); }}, '+ Une réponse')); };
  dessiner(); return z;
}
/* les étapes : on montre l'essentiel et ce qui est rempli ; « Plus de réglages » pour le reste */
function q3Etapes(q, ch, base) {
  const z = el('div', {}), plus = new Set();
  const dessiner = () => { z.innerHTML = '';
    if (!q.etapes && base) { z.append(el('p', {class: 'aide'}, 'Les étapes d\'Animone 2D : ' + (base.etapes || [base.objectif || {}]).map(e => e.texte || (Q3_ETAPES[e.type] || {}).n || '').filter(Boolean).join(' ; ')),
      el('button', {class: 'b gris', onclick: () => { q.etapes = copie(base.etapes || [base.objectif || {type: 'parler'}]); ch(); dessiner(); }}, 'Les changer ici')); return; }
    const l = q.etapes || [];
    l.forEach((e, i) => {
      const T = Q3_ETAPES[e.type] || {c: []}, tout = plus.has(e), bouger = d => { [l[i], l[i + d]] = [l[i + d], l[i]]; ch(); dessiner(); };
      const caches = T.c.filter((d, n) => n > 3 && e[d[0]] === undefined);
      const c = el('div', {class: 'carte q3-etape'}, el('div', {class: 'f-paire'}, el('b', {}, 'Étape ' + (i + 1)),
          champChoix(e.type, Object.entries(Q3_ETAPES).map(([k, t]) => [k, t.n]), v => { e.type = v; ch(); dessiner(); }),
          i ? el('button', {class: 'b gris petit', title: 'Monter', onclick: () => bouger(-1)}, '↑') : null, i < l.length - 1 ? el('button', {class: 'b gris petit', title: 'Descendre', onclick: () => bouger(1)}, '↓') : null,
          el('button', {class: 'b gris petit', title: 'Enlever cette étape', onclick: () => { if (confirm('Enlever cette étape ?')) { l.splice(i, 1); ch(); dessiner(); } }}, '✕')),
        q3Champ(e, ['texte', 'Dans le carnet', 'texte'], ch));
      for (const d of T.c) if (tout || !caches.includes(d)) c.append(q3Champ(e, d, ch, dessiner));
      if (caches.length && !tout) c.append(el('button', {class: 'b gris petit', onclick: () => { plus.add(e); dessiner(); }}, 'Plus de réglages (' + caches.length + ')'));
      z.append(c);
    });
    z.append(el('button', {class: 'b gris', onclick: () => { q.etapes = l; l.push({type: 'parler', texte: ''}); ch(); dessiner(); }}, '+ Ajouter une étape')); };
  dessiner(); return z;
}
const q3Nb = l => (l || []).length + ((l || []).length > 1 ? ' étapes' : ' étape');
/* la fiche d'une quête (q) ; base : la quête d'Animone 2D qu'elle enrichit (ce qui est vide vient d'elle) */
function q3Fiche(q, ch, base) {
  const z = el('div', {}), don = q.donneur || {}, chDon = () => { if (don.carte || don.qui) q.donneur = don; else delete q.donneur; ch(); };
  const p = (d, r) => z.append(q3Champ(q, d, ch, r));
  if (base) z.append(el('p', {class: 'aide'}, 'Cette quête vient d\'Animone 2D. Ce qui est vide ici reste comme là-bas : « ' + (base.description || '') + ' »'));
  z.append(q3Ligne('En jeu', caseOuiNon(q.actif !== false, v => { if (v) delete q.actif; else q.actif = false; ch(); }), q3Aide(base ? 'Non : la quête redevient celle d\'Animone 2D.' : 'Non : personne ne la propose.')));
  p(['nom', 'Nom', 'texte']); p(['genre', 'Onglet du carnet', 'genre']); p(['description', 'Description', 'long']);
  const zd = el('div', {}); const ddon = () => { zd.innerHTML = ''; zd.append(q3Champ(don, ['carte', 'Donnée sur la carte', 'carte'], chDon, ddon), q3Champ(don, ['qui', 'Par qui', 'qui', base ? 'La réponse de fin se dit chez cette personne.' : ''], chDon)); }; ddon(); z.append(zd);
  p(['apres', 'Seulement après la quête', 'quete']); p(['si', 'Seulement si ce drapeau est posé', 'texte']);
  z.append(el('h3', {}, 'Ce qui se dit'));
  if (!base) { p(['debut', 'Pour la proposer', 'long', '« | » change de bulle.']); p(['question', 'La question', 'texte']); p(['oui', 'Le joueur accepte', 'texte']); p(['merci', 'Réponse s\'il accepte', 'long']); }
  p(['attente', 'Pendant la quête', 'long']); p(['fin', 'À la fin', 'long']);
  z.append(el('h3', {}, 'Les étapes'), q3Etapes(q, ch, base), el('h3', {}, 'La récompense'));
  const r = q.recompense || {}, a = r.animone || {}, chR = () => { if (Object.keys(r).length) q.recompense = r; else delete q.recompense; ch(); }, chA = () => { if (a.espece) r.animone = a; else delete r.animone; chR(); };
  if (base) z.append(el('p', {class: 'aide'}, 'Vide : la récompense d\'Animone 2D.'));
  for (const d of [['argent', 'Pièces', 'nombre'], ['objets', 'Objets', 'dons'], ['drapeaux', 'Drapeaux posés', 'lignes', 'Un par ligne : « recette:<id> » apprend une recette, « titre:<nom> » donne un titre, « tenue:<id> » une tenue.'], ['dit', 'Petit mot en plus', 'long']]) z.append(q3Champ(r, d, chR));
  if (r.objet) z.append(q3Champ(r, ['objet', 'Objet', 'don'], chR));
  for (const d of [['espece', 'Un Animone offert', 'animone'], ['variante', '… de cette couleur', 'variante'], ['niveau', '… de niveau (vide : celui de l\'équipe)', 'nombre']]) z.append(q3Champ(a, d, chA));
  z.append(q3Ligne('Prendre les objets demandés', caseOuiNon(!!q.prendre, v => { q3Mettre(q, 'prendre', v || '', ch); })));
  return z;
}
/* une liste à gauche, une fiche à droite */
function q3Deux(z, l, fiche, plus) {
  const g = el('div', {class: 'q3-liste'}), d = el('div', {class: 'carte q3-fiche'}), ch = el('input', {type: 'search', placeholder: 'Chercher…'}); let sel = l()[0];
  const dessiner = () => { const t = ch.value.toLowerCase(); g.querySelectorAll('button').forEach(b => b.remove());
    for (const x of l()) if (!t || (x.nom + ' ' + x.sous).toLowerCase().includes(t)) g.append(el('button', {class: 'b gris' + (sel && x.id === sel.id ? ' actif' : ''), onclick: () => { sel = x; dessiner(); voir(); if (innerWidth < 800) d.scrollIntoView(); }}, x.nom, el('small', {}, x.sous)));
    for (const b of plus(n => { sel = l().find(x => x.id === n) || l()[0]; dessiner(); voir(); })) g.append(b); };
  const voir = () => { d.innerHTML = ''; if (sel) d.append(...[].concat(fiche(sel, () => { sel = l()[0]; dessiner(); voir(); }))); };
  ch.oninput = dessiner; g.append(ch); z.append(el('div', {class: 'q3-deux'}, g, d)); dessiner(); voir();
}
const CHAMPS_Q3 = {
  suivi: {n: 'Montrer la quête suivie à l\'écran', a: 'Le petit cadre en haut à gauche, avec la flèche.'}, reglages: {n: '🧭 La quête suivie'},
  couleurs: {n: '🎨 Le monde pâle', a: 'La région perd ses couleurs tant que ces drapeaux ne sont pas posés. Les personnages et les Animones gardent les leurs.'},
  rouge: {n: 'Le rouge revient avec le drapeau'}, jaune: {n: 'Le jaune revient avec le drapeau'}, bleu: {n: 'Le bleu revient avec le drapeau'}, reste: {n: 'Couleur qui reste (0 = gris, 1 = tout)', min: 0, max: 1, pas: 0.02},
  niveaux: {n: '⚔️ Les niveaux suivent l\'équipe', a: 'Dans cette région, sauvages et dresseurs s\'accordent à la moyenne de l\'équipe du joueur.'}, actif: {n: 'En marche'},
  base: {n: 'Niveau écrit dans les cartes', min: 1, max: 100}, ecart: {n: 'Écart avec l\'équipe', min: -20, max: 20}, min: {n: 'Jamais plus bas que', min: 1, max: 100}, max: {n: 'Jamais plus haut que', min: 1, max: 100},
  quete: {n: 'Quand cette quête finit'}, numero: {n: 'Au-dessus du titre'}, titre: {n: 'Titre'}, texte: {n: 'Texte', a: 'Une ligne par phrase.'}, suite: {n: 'La suite (en bas)'},
  nom: {n: 'Nom'}, tenue: {n: 'Tenue', a: 'La même écriture que dans la page Habitants.'}, decor: {n: 'Modèle de la porte', ref: 'dl-decors3d'}, vers: {n: 'Mène à la carte', ref: 'dl-cartes'}, refus: {n: 'Ce qui se dit avant'},
  poids: {n: 'Souvent (poids)', min: 0, max: 100}, commune: {n: 'Couleur de zone', a: 'Oui : elle ne vient que des cartes qui la demandent.'}, accessoire: {n: 'Accessoire'}, teinte: {n: 'Teinte'}};
const Q3_ONGLETS = {
  nouvelles: ['✨ Quêtes nouvelles', z => {
    const F = OUVERTS['quetes3d.json'].donnees, ch = () => changer('quetes3d.json'), l = () => F.quetes.map(q => ({id: q.id, q, nom: q.nom || q.id, sous: nomDe('dl-cartes', (q.donneur || {}).carte || '') + ' · ' + q3Nb(q.etapes)}));
    q3Deux(z, l, (x, oter) => [el('div', {class: 'outils'}, el('h3', {style: 'flex:1'}, x.q.nom || x.id),
        el('button', {class: 'b gris petit', onclick: () => { if (confirm('Supprimer la quête « ' + (x.q.nom || x.id) + ' » ?')) { F.quetes.splice(F.quetes.indexOf(x.q), 1); ch(); oter(); } }}, 'Supprimer')), q3Fiche(x.q, ch)],
      aller => [el('button', {class: 'b', onclick: () => { const nom = prompt('Nom de la nouvelle quête ?'); if (!nom) return; let id = versId(nom).slice(0, 28), n = 2; while (F.quetes.some(q => q.id === id) || IDX.quetes.includes(id)) id = versId(nom).slice(0, 26) + '-' + n++;
        F.quetes.push({id, nom, genre: 'habitant', donneur: {carte: 'bourg-trefle', qui: ''}, description: '', debut: '', fin: '', etapes: [{type: 'parler', texte: ''}], recompense: {argent: 200}}); ch(); aller(id); }}, '+ Une quête')]);
  }],
  ameliorees: ['🌟 Quêtes d\'Animone 2D enrichies', z => {
    const F = OUVERTS['quetes3d.json'].donnees, ch = () => changer('quetes3d.json');
    const l = () => q3Base.map(q => ({id: q.id, q, nom: (F.ameliorations[q.id] ? '🌟 ' : '') + (q.nom || q.id), sous: F.ameliorations[q.id] ? 'enrichie, ' + q3Nb(F.ameliorations[q.id].etapes || q.etapes || [0]) : 'comme dans Animone 2D'}));
    q3Deux(z, l, (x, oter) => { const a = F.ameliorations[x.id];
      return a ? [el('div', {class: 'outils'}, el('h3', {style: 'flex:1'}, x.q.nom), el('button', {class: 'b gris petit', onclick: () => { if (confirm('Revenir à la quête d\'Animone 2D ? Les étapes écrites ici sont perdues.')) { delete F.ameliorations[x.id]; ch(); oter(); } }}, 'Revenir à celle d\'Animone 2D')), q3Fiche(a, ch, x.q)]
        : [el('h3', {}, x.q.nom), el('p', {}, x.q.description || ''), el('button', {class: 'b', onclick: e => { F.ameliorations[x.id] = {genre: 'habitant', etapes: copie(x.q.etapes || [x.q.objectif]).map(t => Object.assign({texte: ''}, t))}; ch(); const p = e.target.closest('.q3-deux'); p.querySelector('.actif').click(); }}, 'Enrichir cette quête')]; }, () => []);
  }],
  monde: ['🚪 Personnages et portes', z => { const F = OUVERTS['quetes3d.json'].donnees;
    q3Listes(z, F, [['acteurs', '🧑 Personnages ajoutés aux cartes', 'Sans toucher aux fichiers des cartes. Une case déjà prise : le jeu choisit la plus proche.'], ['acces', '🚪 Portes ajoutées aux cartes', 'Un décor à passer (le chevalet géant de Bourg-Trèfle).']]); }],
  chapitres: ['📖 Fins de chapitre', z => q3Listes(z, OUVERTS['quetes3d.json'].donnees, [['chapitres', '📖 Les fins de chapitre', 'L\'écran arc-en-ciel qui s\'ouvre quand la quête est finie.']])],
  couleurs: ['🎨 Variantes de couleur', async z => {
    const V = (await q3Ouvrir('variantes_rares.json')).donnees, chV = () => changer('variantes_rares.json');
    z.append(el('p', {class: 'aide'}, 'Un Animone d\'une autre couleur garde sa forme et ses attaques. « Tourner les couleurs » fait passer du rouge au jaune, au vert, au bleu… Les accessoires (fleur, écharpe…) sont dans « Avancé ».'));
    const c1 = el('div', {class: 'carte'}, el('h3', {}, 'Les couleurs')); const ctx = {champs: Object.assign({}, CHAMPS_Q3, {formes: {cache: 1}}), change: chV, redessiner: () => onglet('quetes3d')}; c1.append(liste(V.variantes, ctx, 1)); z.append(c1);
    const c2 = el('div', {class: 'carte'}, el('h3', {}, 'Une carte et ses couleurs')), corps = el('div', {}), sel = el('input', {type: 'text', list: 'dl-cartes', placeholder: 'Choisir une carte', value: q3Carte});
    const voir = async () => { corps.innerHTML = ''; const id = sel.value.trim(); if (!IDX.cartes.some(c => c.id === id)) return; q3Carte = id; const f = 'cartes/' + id + '.json', C = (await q3Ouvrir(f)).donnees, ch = () => changer(f);
      if (!C.variantes) { corps.append(el('p', {class: 'aide'}, 'Sur cette carte : les variantes rares de tout le jeu.'), el('button', {class: 'b', onclick: () => { C.variantes = {chance: 20, liste: [{id: 'pastel', poids: 10}]}; ch(); voir(); }}, 'Donner des couleurs à cette carte')); return; }
      corps.append(objet(C.variantes, {champs: {chance: {n: 'Sauvages colorés', u: '%', min: 0, max: 100}, liste: {n: 'Quelles couleurs'}, id: {n: 'Couleur', ref: 'dl-variantes'}, poids: {n: 'Souvent (poids)', min: 0, max: 100}}, change: ch, json: false}, 0),
        el('button', {class: 'b gris petit', onclick: () => { delete C.variantes; ch(); voir(); }}, 'Enlever les couleurs de cette carte')); };
    sel.onchange = voir; c2.append(sel, corps); z.append(c2); await voir();
  }],
  reglages: ['⚙️ Réglages', z => { const F = OUVERTS['quetes3d.json'].donnees, c = el('div', {class: 'carte'}); z.append(c);
    c.append(objet(F, {champs: CHAMPS_Q3, cacher: ['quetes', 'ameliorations', 'acteurs', 'acces', 'chapitres'], change: () => changer('quetes3d.json'), redessiner: () => {}, json: false}, 0)); }]};
let q3Base = [], q3Vue = 'nouvelles', q3Carte = 'champs-arc-en-ciel';
const q3Ouvrir = async f => OUVERTS[f] || ouvrir(f);
function q3Listes(z, F, l) {
  for (const [k, titre, aide] of l) { const c = el('div', {class: 'carte'}), dessiner = () => { c.innerHTML = ''; c.append(el('h3', {}, titre), el('p', {class: 'aide'}, aide), liste(F[k] || (F[k] = []), {champs: CHAMPS_Q3, change: () => changer('quetes3d.json'), redessiner: dessiner}, 1)); }; dessiner(); z.append(c); }
}
PAGES.quetes3d = async z => {
  const F = (await ouvrir('quetes3d.json')).donnees; F.ameliorations = F.ameliorations || {}; F.quetes = F.quetes || [];
  const dl = (id, l) => { const d = $(id) || el('datalist', {id}); d.innerHTML = ''; d.append(...l.map(([v, n]) => el('option', {value: v}, n || ''))); if (!d.isConnected) document.body.append(d); };
  const lire = async f => (await api('atelier/lire', {chemin: f})).donnees;
  const [b, v, d] = await Promise.all([lire('quetes.json'), lire('variantes_rares.json'), lire('decors3d.json')]); q3Base = b.quetes || [];
  dl('dl-variantes', [['toutes', 'N\'importe laquelle'], ...(v.variantes || []).map(x => [x.id, x.nom])]); dl('dl-decors3d', (d.decors || []).map(x => [x.nom, x.titre]));
  const id = decodeURIComponent(location.hash.split('/')[1] || ''); if (Q3_ONGLETS[id]) q3Vue = id;
  const zv = el('div', {}), barre = el('div', {class: 'outils'}), voir = async () => { barre.querySelectorAll('button[data-v]').forEach(x => x.classList.toggle('gris', x.dataset.v !== q3Vue)); zv.innerHTML = ''; const zz = el('div', {}); zv.append(zz); await Q3_ONGLETS[q3Vue][1](zz); };
  for (const [k, [n]] of Object.entries(Q3_ONGLETS)) barre.append(el('button', {class: 'b petit', 'data-v': k, onclick: () => { q3Vue = k; voir(); }}, n));
  barre.append(el('button', {class: 'b gris petit', onclick: () => fenetreVersions('quetes3d.json', () => onglet('quetes3d'))}, 'Versions'));
  z.append(el('h2', {class: 'titre'}, '🗺 Quêtes 3D'), el('p', {class: 'aide'}, 'Les quêtes à étapes : parler, chercher, danser, prendre une photo… Le jeu montre la quête suivie avec une flèche. Les modèles (page envolée, chevalet…) sont dans Modèles 3D → Décors, les cartes du Val d\'Aquarelle dans Cartes.'), barre, zv);
  await voir();
};
