/* evenements.js — la page « Événements en ligne » de l'atelier (steve, 2026-12-23, idée 5) : contenu/evenements3d.json, lu par source/evenements3d.h
   et par serveur3d.py. En haut, ce qui se passe en ce moment (compteurs du NAS) et les prochaines dates ; puis un cadre par événement.
   Les modèles (chasse-…, etal-fete) : Modèles 3D → Décors ; les objets à ramasser : page Objets ; les décorations des maisons : Décor de saison. */
const EVT_AMIS = {
  partage: {n: 'Une trouvaille en donne à chaque ami présent', a: 'Aux joueurs en ligne qui sont sur la même carte. 0 = rien.', min: 0, max: 10}, partageJour: {n: '… au plus, par jour et par joueur', min: 0, max: 200},
  paniersJour: {n: 'Paniers à offrir par jour', min: 0, max: 20}, panierPrix: {n: 'Prix d\'un panier', u: 'trouvailles', min: 0, max: 50}, panierMerci: {n: 'Trouvailles glissées dans le panier', min: 0, max: 50},
  cachettesJour: {n: 'Surprises à cacher par jour', min: 0, max: 20}, cachettePrix: {n: 'Prix d\'une cachette', u: 'trouvailles', min: 0, max: 50}, cachetteGain: {n: 'Celui qui la trouve gagne', u: 'trouvailles', min: 0, max: 50},
  cachetteMerci: {n: 'Celui qui l\'a cachée gagne', u: 'trouvailles', min: 0, max: 50}, cachettesCarte: {n: 'Surprises cachées par carte au plus', min: 1, max: 12}};
const EVT_ETATS = [['auto', 'Selon les dates'], ['ouverte', 'Ouvert maintenant'], ['fermee', 'Fermé']];
/* les réglages d'un événement, dans l'ordre des cadres : [titre, aide, clés, champs] */
const EVT_PARTIES = [
  ['L\'événement', '', ['actif', 'nom', 'etat', 'texte', 'une', 'des', 'court', 'couleur'], {
    actif: {n: 'Dans le jeu'}, etat: {n: 'Quand', choix: EVT_ETATS}, texte: {n: 'Annonce', a: 'Lue au joueur le premier jour.'}, une: {n: 'On trouve…', a: 'Au singulier : « un œuf peint ».'}, des: {n: '… au pluriel', a: '« œufs peints ».'},
    court: {n: 'Mot court', a: 'Dans le compteur : « Œufs ».'}, couleur: {n: 'Couleur'}}],
  ['La chasse', 'Le jeu cache tout seul les trouvailles, à de nouveaux endroits chaque jour.', ['monnaie', 'modeles', 'parCarte', 'cartes', 'dore', 'doreChance', 'doreVaut'], {
    monnaie: {n: 'L\'objet ramassé', a: 'C\'est aussi avec lui que l\'on paie à l\'échoppe.', ref: 'dl-objets'}, modeles: {n: 'Les modèles cachés', ref: 'dl-decors'}, parCarte: {n: 'Combien par carte', min: 0, max: 12},
    cartes: {n: 'Seulement sur ces cartes', a: 'Aucune = toutes les cartes dehors.', ref: 'dl-cartes'}, dore: {n: 'Le modèle doré', ref: 'dl-decors'}, doreChance: {n: 'Chance d\'un doré', u: '%', min: 0, max: 100}, doreVaut: {n: 'Un doré en vaut', min: 1, max: 50}}],
  ['Celui qui tient l\'échoppe', '', ['hote'], {hote: {n: 'L\'hôte'}, nom: {n: 'Nom'}, carte: {n: 'Carte', ref: 'dl-cartes'}, x: {n: 'Colonne', min: 0, max: 80}, y: {n: 'Ligne', a: 'L\'étal se met juste à côté.', min: 0, max: 80},
    tenue: {n: 'Apparence', a: 'Le texte donné par la page Habitants.'}, texte: {n: 'Ce qu\'il dit', a: 'Une ligne par bulle.'}}],
  ['Les habitants', 'Parle à un habitant pendant la fête : il répond, et donne une trouvaille, une fois par jour.', ['habitants'], {habitants: {n: 'Les habitants'}, actif: {n: 'Ils fêtent aussi'}, parJour: {n: 'Habitants généreux par jour', min: 0, max: 50}, donne: {n: 'Chacun donne', min: 0, max: 20},
    phrase: {n: 'Ce que dit le joueur'}, reponses: {n: 'Ce qu\'ils répondent', a: 'Une réponse par ligne, au hasard.'}}],
  ['Les récompenses de chacun', 'Selon ce que le joueur a trouvé (et ce que ses amis ont partagé avec lui).', ['paliers'], {n: {n: 'À partir de', u: 'trouvailles', min: 1, max: 1000}}],
  ['Les récompenses de tout le village', 'Tous les joueurs réunis. Elles arrivent par lettre à tous ceux qui ont participé, même après.', ['village'], {n: {n: 'À partir de', u: 'trouvailles', min: 1, max: 10000}, objets: {n: 'Cadeaux', dico: 1, ref: 'dl-objets', defaut: 1, ajout: 'un objet'}, argent: {n: 'Pièces', min: 0, max: 20000, pas: 50}}],
  ['L\'échoppe', '', ['echoppe'], {prix: {n: 'Prix', u: 'trouvailles', min: 1, max: 300}}],
  ['Le panier surprise', 'Ce qu\'un ami peut y trouver, au hasard : « objet:nombre », une ligne par lot.', ['panier'], {panier: {n: 'Lots possibles'}}],
];
const EVT_LOT = {objet: {n: 'Objet', ref: 'dl-objets'}, nombre: {n: 'Combien', min: 1, max: 50}, tenue: {n: 'Tenue', a: 'Une pièce « à gagner » de Modèles 3D → Personnages.', ref: 'dl-jx-tenues'}};
const evtJour = t => t ? new Date(t + 'T12:00').toLocaleDateString('fr-FR', {day: 'numeric', month: 'long', year: 'numeric'}) : '';

/* quand : les dates d'une saison du décor, ou les siennes */
function evtQuand(e, saisons, change) {
  const z = el('div', {});
  const dessiner = () => {
    z.innerHTML = '';
    z.append(el('div', {class: 'f-ligne'}, el('label', {}, 'Dates'), el('div', {class: 'f-val'},
      champChoix(e.saison || '', [['', 'Ses propres dates'], ...saisons.map(s => [s.id, 'Celles du décor « ' + (s.nom || s.id) + ' »'])], v => { e.saison = v; if (!v && !(e.du && e.au)) { e.du = '01-01'; e.au = '01-07'; } change(); dessiner(); }),
      e.saison ? el('div', {class: 'f-aide-champ'}, 'Elles se changent dans « Décor de saison ».') : champPeriode((e.du || '01-01') + '..' + (e.au || '01-07'), false, v => { const m = /^(\d\d-\d\d)\.\.(\d\d-\d\d)$/.exec(v); if (m) { e.du = m[1]; e.au = m[2]; change(); } }))));
    const c = z.querySelector('.f-mini > .f-case'); if (c) c.style.display = 'none';      // des dates, il en faut toujours
  };
  dessiner(); return z;
}
/* ce qui se passe en ce moment (le contenu publié, celui des joueurs) */
async function evtDirect(z) {
  z.innerHTML = ''; let d; try { d = await api('atelier/direct', {quoi: 'evenements'}); } catch (e) { z.append(el('p', {class: 'err'}, e.message)); return; }
  z.append(el('p', {id: 'evt-encours'}, !d.actif ? 'Les événements sont coupés.' : d.nom ? el('b', {}, '🎉 En ce moment : ' + d.nom) : 'Aucun événement aujourd\'hui.'),
    el('table', {class: 't', id: 'evt-dates'}, ...d.prochains.map(p => el('tr', {}, el('td', {}, p.nom), el('td', {}, p.encours ? 'jusqu\'au ' + evtJour(p.au) : p.du ? 'du ' + evtJour(p.du) + ' au ' + evtJour(p.au) : 'pas prévu')))));
  for (const c of d.comptes) z.append(el('details', {class: 'f-bloc', open: c.cle === d.cle || null}, el('summary', {style: 'cursor:pointer'}, c.cle.replace(':', ' ') + ' : ' + c.commun + ' trouvailles à tous, ' + c.caches + ' surprise(s) encore cachée(s)'),
    el('table', {class: 't'}, el('tr', {}, ...['Joueur', 'Trouvées', 'Reçues des amis', 'Paniers offerts'].map(t => el('th', {}, t))), ...c.joueurs.map(j => el('tr', {}, el('td', {}, j.nom), el('td', {}, j.n), el('td', {}, j.part), el('td', {}, j.paniers)))),
    el('button', {class: 'b gris petit', onclick: async () => { if (!confirm('Remettre à zéro les compteurs de « ' + c.cle + ' » pour tous les joueurs ? Les objets déjà gagnés restent.')) return; try { await api('atelier/direct', {quoi: 'evenements', action: 'remettre', cle: c.cle}); evtDirect(z); } catch (e) { dire(e.message, false); } }}, 'Remettre à zéro')));
}

PAGES.evenements = async z => {
  const F = 'evenements3d.json', f = await ouvrir(F), D = f.donnees, change = () => changer(F); natListe('dl-decors', IDX.decors || []); let saisons = [];
  try { saisons = (await api('atelier/lire', {chemin: 'saisons3d.json'})).donnees.saisons || []; } catch (e) { /* on garde l'id écrit */ }
  try { const a = (await api('atelier/lire', {chemin: 'apparence3d.json'})).donnees; natListe('dl-jx-tenues', a.pieces.filter(p => p.verrou).map(p => ({id: p.id, nom: p.nom}))); } catch (e) { /* on peut écrire le nom */ }
  const direct = el('div', {}), zl = el('div', {}), ouverts = new Set();
  z.append(el('h2', {class: 'titre'}, 'Événements en ligne'),
    el('p', {class: 'aide'}, 'Une chasse pour chaque fête, avec des récompenses à partager entre amis. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('saisons')}, '🍂 Les dates et les décorations'), el('button', {class: 'b gris petit', onclick: () => onglet('objets')}, '🎒 Les objets'),
      el('button', {class: 'b gris petit', onclick: () => onglet('modeles')}, '🧊 Les modèles'), el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('evenements'))}, 'Versions')),
    el('div', {class: 'carte'}, el('h2', {}, '📡 En ce moment'), el('p', {class: 'aide'}, 'D\'après ce qui est publié.'), direct),
    el('div', {class: 'carte'}, el('h2', {}, '🤝 Entre amis'), el('div', {class: 'f-ligne'}, el('label', {}, 'Des événements dans le jeu'), el('div', {class: 'f-val'}, caseOuiNon(D.actif !== false, v => { D.actif = v; change(); }))),
      objet(D.amis || (D.amis = {}), {champs: EVT_AMIS, json: false, change}, 0)), zl);
  const dessiner = () => {
    zl.innerHTML = ''; const l = D.evenements;
    l.forEach((e, i) => {
      const c = el('details', {class: 'carte', id: 'evt-' + e.id, open: ouverts.has(e.id) || null, ontoggle: x => x.target === c && (c.open ? ouverts.add(e.id) : ouverts.delete(e.id))},
        el('summary', {style: 'font-size:1.2em;font-weight:bold;cursor:pointer'}, el('span', {style: 'display:inline-block;width:.8em;height:.8em;border-radius:50%;margin-right:.4em;background:' + (e.couleur || '#ccc')}), (e.nom || e.id) + (e.actif === false ? ' (coupé)' : '')));
      EVT_PARTIES.forEach(([titre, aide, cles, champs], n) => {
        const ch = {...EVT_LOT, ...champs}, zf = el('div', {}), ctx = {champs: ch, json: false, change, redessiner: () => remplir()}, une = Array.isArray(e[cles[0]]) && cles.length === 1 && cles[0] !== 'panier';
        const remplir = () => {
          zf.innerHTML = '';
          if (une) zf.append(liste(e[cles[0]], ctx, 0));
          else if (cles.length === 1 && cles[0] !== 'panier') zf.append(objet(e[cles[0]] || (e[cles[0]] = {}), ctx, 0));
          else zf.append(objet(e, {...ctx, cacher: Object.keys(e).filter(k => !cles.includes(k))}, 0));
          if (['paliers', 'echoppe'].includes(cles[0])) { const v = cles[0] === 'paliers' ? {n: 10} : {prix: 10}; zf.append(el('div', {class: 'outils'}, ...[['+ Un objet', {objet: '', nombre: 1}], ['+ Une tenue', {tenue: ''}]].map(([t, o]) => el('button', {class: 'b gris petit', onclick: () => { e[cles[0]].push(cles[0] === 'paliers' ? {...v, ...o} : {...o, ...v}); change(); remplir(); }}, t)))); }
          if (!n) zf.append(evtQuand(e, saisons, change));
        };
        remplir(); c.append(el('div', {class: 'f-bloc'}, el('h3', {}, titre), aide ? el('p', {class: 'aide'}, aide) : '', zf));
      });
      c.append(el('div', {class: 'outils'}, i ? el('button', {class: 'b gris petit', onclick: () => { [l[i - 1], l[i]] = [l[i], l[i - 1]]; change(); dessiner(); }}, '↑ Passer avant') : '',
        el('button', {class: 'b gris petit', onclick: () => { const id = versId(prompt('Identifiant du nouvel événement (lettres sans accent, chiffres, tirets) :') || ''); if (!id) return; if (l.some(x => x.id === id)) { dire('Cet identifiant existe déjà.', false); return; } l.splice(i + 1, 0, {...copie(e), id, nom: id}); ouverts.add(id); change(); dessiner(); }}, '⧉ En faire un autre à partir de celui-ci'),
        l.length > 1 ? el('button', {class: 'b gris petit', onclick: () => { if (confirm('Enlever « ' + e.nom + ' » ?')) { l.splice(i, 1); change(); dessiner(); } }}, '✕ Enlever') : ''));
      zl.append(c);
    });
    zl.append(el('p', {class: 'aide'}, 'Si deux événements tombent le même jour, c\'est le premier de la liste qui a lieu.'));
  };
  if (!Array.isArray(D.evenements)) D.evenements = []; dessiner(); evtDirect(direct);
};
