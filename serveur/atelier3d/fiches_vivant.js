/* fiches_vivant.js : la page « Monde vivant » reprise de l'atelier d'Animone 2D (vivant.js) : caractères, rubans, évolutions à embranchements, éveil,
   météo de combat, apprivoisement, styles, expéditions, Légendaire errant… et l'état partagé du NAS (vivant.json, voir fiches.js) */
'use strict';
(() => {
const {D, page, appel, charger, nomCreature} = D2;

/* ---------- un petit éditeur de formulaires, décrit par un schéma ----------
   Chaque champ : [clé, libellé, sorte, option]. Sortes : oui (case), nb, txt, long (zone de texte), choix (liste de [valeur, libellé]),
   espece, objet, type, carte, liste (de valeurs d'une sorte), table (de lignes décrites par un sous-schéma), dico (clé → valeur),
   bloc (un sous-objet). Les valeurs vides ne sont pas enregistrées (le jeu prend alors sa valeur par défaut). */
const VIV_STATS = [['pv', 'PV'], ['atq', 'Attaque'], ['def', 'Défense'], ['vit', 'Vitesse']];
const VIV_AIME = [['', '(rien de spécial)'], ['friandise', 'Friandises x2'], ['calin', 'Câlins x2'], ['trouvaille', 'Trouve des objets en te suivant'],
  ['ranch', 'Devient ami au ranch'], ['victoire', 'Victoires x2 en amitié'], ['fuite', 'Fuit toujours les combats sauvages']];
const VIV_COND = [['', 'aucune (par niveau)'], ['jour', 'le jour'], ['nuit', 'la nuit'], ['pluie', 'sous la pluie'], ['neige', 'sous la neige'],
  ['carte', 'sur la carte… (valeur : id de carte)'], ['objet', 'avec l\'objet… (valeur : id d\'objet)'], ['caractere', 'avec le caractère… (valeur : id)'],
  ['amitie', 'amitié au moins… (valeur : 0 à 255)'], ['competence', 'compétence au niveau… (valeur : id:niveau)']];
const VIV_STYLES = [['normal', 'Normal'], ['fonceur', 'Fonceur (attaque fort)'], ['ruse', 'Rusé (vise les faiblesses)'], ['prudent', 'Prudent (se soigne)'], ['champion', 'Champion (le meilleur coup, se soigne)']];

const VIV_SECTIONS = [
  {cle: 'caracteres', nom: '🎭 Caractères', aide: 'Chaque Animone reçoit un caractère à sa naissance ou sa capture : une statistique en plus, une en moins (du « bonus » en %), un petit effet (« aime ») et des répliques quand il te suit (%s = son nom).',
    f: [['actif', 'Actif', 'oui'], ['bonus', 'Bonus / malus (%)', 'nb'],
      ['liste', 'Les caractères', 'table', [['id', 'Id', 'txt'], ['nom', 'Nom', 'txt'], ['plus', 'Plus', 'choix', VIV_STATS], ['moins', 'Moins', 'choix', VIV_STATS],
        ['aime', 'Effet', 'choix', VIV_AIME], ['repliques', 'Répliques (%s = nom)', 'liste', 'txt']]]]},
  {cle: 'rubans', nom: '🎀 Rubans', aide: 'Un ruban reste à vie sur l\'Animone qui était dans l\'équipe au bon moment : quand un drapeau est posé (ex. champion), ou à un nombre de victoires.',
    table: [['id', 'Id', 'txt'], ['nom', 'Nom', 'txt'], ['drapeau', 'Drapeau', 'txt'], ['victoires', 'ou victoires', 'nb']]},
  {cle: 'evolutions', nom: '🌿 Évolutions à embranchements', aide: 'En plus de l\'évolution habituelle : une espèce peut évoluer autrement selon une condition (la nuit, sous la pluie, avec un objet, un caractère…). Un embranchement qui marche passe avant l\'évolution habituelle.',
    table: [['espece', 'Espèce', 'espece'], ['vers', 'Devient', 'espece'], ['niveau', 'Niveau min.', 'nb'], ['condition', 'Condition', 'choix', VIV_COND], ['valeur', 'Valeur', 'txt']]},
  {cle: 'eveil', nom: '✨ Éveil', aide: 'Quand l\'amitié atteint le seuil, l\'Animone peut s\'éveiller une fois par combat (bouton Éveil) : ses stats montent de « bonus » % pendant quelques tours, et il gagne une attaque de lien prioritaire.',
    f: [['actif', 'Actif', 'oui'], ['amitie', 'Amitié nécessaire (0-255)', 'nb'], ['tours', 'Durée (tours)', 'nb'], ['bonus', 'Bonus (%)', 'nb'], ['puissance', 'Puissance de l\'attaque de lien', 'nb']]},
  {cle: 'meteoCombat', nom: '🌦 Météo en combat', aide: 'La météo de la carte change les combats : un multiplicateur par type d\'attaque, et des dégâts chaque tour (en % des PV max), sauf pour les types immunisés.',
    f: [['actif', 'Active', 'oui'], ['meteos', 'Les météos', 'table', [['id', 'Météo (pluie, neige, orage, soleil…)', 'txt'], ['texte', 'Texte au début du combat', 'long'],
      ['multiplicateurs', 'Multiplicateurs', 'dico', ['type', 'nb']], ['degats', 'Dégâts par tour (%)', 'nb'], ['immunes', 'Types immunisés', 'liste', 'type']]]]},
  {cle: 'apprivoisement', nom: '🤝 Apprivoisement', aide: 'Au lieu de combattre, on peut approcher un Animone sauvage (bouton Approcher) : la confiance monte, surtout avec son goût préféré. À la confiance voulue, il rejoint l\'équipe avec déjà de l\'amitié. Certaines espèces ne se laissent qu\'apprivoiser (pas de Bulle).',
    f: [['actif', 'Actif', 'oui'], ['confiance', 'Confiance pour qu\'il vienne', 'nb'], ['amitie', 'Amitié en arrivant', 'nb'],
      ['goutsTypes', 'Goût préféré par type', 'dico', ['type', 'objet']], ['gouts', 'Goût préféré par espèce (passe avant le type)', 'dico', ['espece', 'objet']],
      ['seulement', 'Espèces qu\'on ne peut qu\'apprivoiser', 'liste', 'espece']]},
  {cle: 'styles', nom: '🧠 Styles des dresseurs', aide: 'Comment les dresseurs choisissent leurs coups. Par défaut, ceux qui ont un badge ou sont champions jouent en « champion ».',
    f: [['defaut', 'Style par défaut', 'choix', VIV_STYLES], ['champions', 'Style des champions d\'arène', 'choix', VIV_STYLES],
      ['dresseurs', 'Un style pour un dresseur précis (son nom)', 'dico', ['txt', ['choix', VIV_STYLES]]]]},
  {cle: 'expeditions', nom: '🧭 Expéditions', aide: 'On envoie des Animones de la réserve en expédition (menu Aventures) : ils rentrent avec des objets, des pièces et une carte postale, même jeu éteint.',
    f: [['actif', 'Actives', 'oui'], ['equipe', 'Animones au plus', 'nb'], ['durees', 'Durées proposées (heures)', 'liste', 'nb'],
      ['objets', 'Objets qu\'on peut trouver', 'liste', 'objet'], ['oeuf', 'Chance d\'un œuf (%)', 'nb'], ['carte', 'Chance d\'une carte de Duel (%)', 'nb']]},
  {cle: 'variantes', nom: '🗺 Variantes de cartes', aide: 'Quand un drapeau est posé (un exploit), la carte est remplacée par sa variante (ex. le pont réparé). « Créer la variante » copie la carte : on la modifie ensuite dans l\'onglet Cartes.',
    table: [['carte', 'Carte', 'carte'], ['drapeau', 'Après le drapeau', 'txt'], ['variante', 'Carte de remplacement (id)', 'txt']], variantes: 1},
  {cle: 'route', nom: '🃏 Route des Cartes', aide: 'Le mode « rogue-lite » du Duel : un deck de départ, une route de combats, feux, marchands et événements, des reliques, un boss.',
    f: [['actif', 'Active', 'oui'], ['deck', 'Cartes dans le deck de départ', 'nb'], ['etapes', 'Étapes', 'nb'], ['boss', 'Un boss toutes les … étapes', 'nb'], ['pv', 'PV du joueur', 'nb']]},
  {cle: 'cartesPerso', nom: '📸 Cartes perso (Studio photo)', aide: 'On transforme un de ses Animones en carte de Duel. Limité à « par semaine » cartes par joueur et par semaine.',
    f: [['actif', 'Actives', 'oui'], ['parSemaine', 'Cartes par semaine', 'nb'], ['prix', 'Prix (pièces)', 'nb'], ['bonusMax', 'Bonus max (amitié, rubans)', 'nb'],
      ['ranch', 'Aussi les Animones de la réserve et du ranch', 'oui'], ['renommer', 'On peut renommer ses cartes', 'oui'], ['rendu', 'Pièces rendues quand on jette une carte (% du prix)', 'nb']]},
  {cle: 'fantomes', nom: '👻 Fantômes', aide: 'Les équipes des autres joueurs, laissées sur les cartes qu\'ils ont visitées : on peut les défier. Le propriétaire reçoit un petit cadeau au courrier.',
    f: [['actif', 'Actifs', 'oui'], ['recompense', 'Récompense (pièces)', 'nb'], ['cadeauProprio', 'Cadeau au propriétaire (pièces)', 'nb'], ['jours', 'Un fantôme reste (jours)', 'nb']]},
  {cle: 'marche', nom: '🏪 Place du marché', aide: 'Un tableau d\'annonces entre joueurs : « je donne ceci, je veux cela ». L\'échange passe par le courrier.',
    f: [['actif', 'Active', 'oui'], ['parJoueur', 'Annonces par joueur', 'nb']]},
  {cle: 'legendaire', nom: '🐉 Légendaire errant', aide: 'Un seul Légendaire pour tous les joueurs : il change de zone toutes les « minutes », les joueurs voient la région et un indice. Dans sa zone, une rencontre sur « chance » est lui. Il se laisse mal attraper (« capture » multiplie les chances de la bulle) et s\'enfuit au bout de « tours » tours, vers une autre zone. Le premier qui l\'attrape entre au Panthéon et reçoit la récompense ; le suivant de la liste revient après « pause » jours.',
    f: [['actif', 'Actif', 'oui'], ['minutes', 'Il change de zone toutes les (minutes)', 'nb'], ['chance', 'Dans sa zone : 1 rencontre sur', 'nb'],
      ['capture', 'Chances de la bulle (x, 0.4 = 2,5 fois plus dur)', 'nb'], ['tours', 'Il s\'enfuit au bout de (tours)', 'nb'], ['pauseJours', 'Pause avant le suivant (jours)', 'nb'],
      ['recompense', 'Récompense au courrier (pièces)', 'nb'], ['cartes', 'Zones possibles (vide : toutes les zones dehors)', 'liste', 'carte'],
      ['liste', 'Les Légendaires (dans l\'ordre)', 'table', [['esp', 'Espèce', 'espece'], ['niveau', 'Niveau', 'nb'], ['indice', 'Indice donné aux joueurs', 'long']]]]},
  {cle: 'couleurs', nom: '🎨 Élevage de couleurs', aide: 'Des Animones d\'une autre couleur : 1 sauvage sur « sauvage » a une couleur inhabituelle. À la pension, un bébé reprend la couleur d\'un parent coloré (« héritage » %), deux parents colorés peuvent donner un mélange, et parfois (« mutation » %) naît une couleur toute neuve, que le joueur baptise : elle entre au catalogue de tous les joueurs.',
    f: [['actif', 'Actif', 'oui'], ['sauvage', '1 Animone sauvage coloré sur (0 : jamais)', 'nb'], ['heritage', 'Héritage de la couleur d\'un parent (%)', 'nb'],
      ['mutation', 'Mutation : une couleur neuve (%)', 'nb'], ['palette', 'Palette des couleurs (#rrggbb)', 'liste', 'txt']]},
  {cle: 'ecosysteme', nom: '🌱 Écosystème', aide: 'Chaque capture fait baisser la population d\'une espèce sur une carte (elle se montre moins), relâcher la fait monter ; elle remonte doucement chaque heure. En % de la normale.',
    f: [['actif', 'Actif', 'oui'], ['capture', 'Baisse par capture', 'nb'], ['relacher', 'Hausse par Animone relâché', 'nb'], ['remontee', 'Remontée par heure', 'nb'], ['min', 'Minimum (%)', 'nb'], ['max', 'Maximum (%)', 'nb']]},
  {cle: 'migrations', nom: '🦢 Migrations', aide: 'Chaque semaine, quelques espèces (tirées dans cette liste) apparaissent sur des cartes où on ne les voit pas d\'habitude.',
    f: [['actif', 'Actives', 'oui'], ['parSemaine', 'Migrations par semaine', 'nb'],
      ['liste', 'Les migrations possibles', 'table', [['espece', 'Espèce', 'espece'], ['cartes', 'Cartes', 'liste', 'carte'], ['nmin', 'Niv. min', 'nb'], ['nmax', 'Niv. max', 'nb'], ['poids', 'Poids', 'nb'], ['texte', 'Annonce', 'long']]]]},
  {cle: 'evenements', nom: '⚡ Événements', aide: 'Toutes les quelques heures, un événement de quelques minutes sur une carte : une nuée, un orage de brillants… Le MJ peut aussi en lancer un (onglet Maître du jeu).',
    f: [['actif', 'Actifs', 'oui'], ['toutesLesHeures', 'Un toutes les (heures)', 'nb'], ['minutes', 'Durée (minutes)', 'nb'], ['cartes', 'Cartes possibles (vide : toutes les cartes dehors)', 'liste', 'carte'],
      ['liste', 'Les événements', 'table', [['id', 'Id', 'txt'], ['nom', 'Nom', 'txt'], ['texte', 'Annonce', 'long'], ['types', 'Types concernés', 'liste', 'type'],
        ['taux', 'Rencontres x', 'nb'], ['brillant', 'Brillants x', 'nb'], ['seul', 'Seulement ces types', 'oui']]]]},
  {cle: 'chantiers', nom: '🏗 Grand Chantier', aide: 'Un projet commun : tous les joueurs déposent des pièces et des objets. Quand tout est réuni, chacun reçoit la récompense (et un bonus s\'il a aidé), et le drapeau « chantier-<id> » est posé (pratique pour une variante de carte !).',
    f: [['actif', 'Actif', 'oui'], ['liste', 'Les chantiers (dans l\'ordre)', 'table', [['id', 'Id', 'txt'], ['nom', 'Nom', 'txt'], ['texte', 'Texte', 'long'],
      ['besoins', 'Besoins (« pieces » ou un objet)', 'dico', ['objet+', 'nb']],
      ['recompense', 'Récompense', 'bloc', [['objets', 'Objets', 'dico', ['objet', 'nb']], ['argent', 'Pièces', 'nb'], ['bonusAide', 'Bonus pour ceux qui ont aidé', 'nb']]],
      ['merci', 'Message de fin', 'long']]]]},
];

function vivOptions(sorte, v) {
  const o = (l, f) => l.map(x => { const [id, n] = f(x); return `<option value="${esc(id)}"${String(id) === String(v) ? ' selected' : ''}>${esc(n)}</option>`; }).join('');
  if (sorte === 'espece') return '<option value="">—</option>' + o(D.creatures, c => [c.id, c.nom]);
  if (sorte === 'objet') return '<option value="">—</option>' + o(D.objets, x => [x.id, x.nom + ' (' + x.id + ')']);
  if (sorte === 'objet+') return '<option value="pieces"' + (v === 'pieces' ? ' selected' : '') + '>💰 pièces</option>' + o(D.objets, x => [x.id, x.nom + ' (' + x.id + ')']);
  if (sorte === 'type') return '<option value="">—</option>' + o(D.types, t => [t.id, t.nom || t.id]);
  if (sorte === 'carte') return '<option value="">—</option>' + o(D.cartes, k => [k.id, (k.nom || k.id) + ' (' + k.id + ')']);
  return '';
}
/* un champ simple, branché sur obj[cle] */
function vivChamp(obj, cle, sorte, opt) {
  let e;
  const v = obj[cle];
  if (Array.isArray(sorte)) { opt = sorte[1]; sorte = sorte[0]; }
  if (sorte === 'oui') {
    e = document.createElement('input'); e.type = 'checkbox'; e.checked = v === undefined ? true : !!v;
    e.onchange = () => { obj[cle] = e.checked; };
  } else if (sorte === 'nb' || sorte === 'txt') {
    e = document.createElement('input'); if (sorte === 'nb') { e.type = 'number'; e.step = 'any'; e.style.width = '90px'; }
    e.value = v == null ? '' : v;
    e.oninput = () => { if (e.value === '') delete obj[cle]; else obj[cle] = sorte === 'nb' ? parseFloat(e.value) : e.value; };
  } else if (sorte === 'long') {
    e = document.createElement('textarea'); e.rows = 2; e.value = v == null ? '' : v;
    e.oninput = () => { if (e.value === '') delete obj[cle]; else obj[cle] = e.value; };
  } else if (sorte === 'choix') {
    e = document.createElement('select');
    e.innerHTML = opt.map(([id, n]) => `<option value="${esc(id)}"${String(id) === String(v == null ? '' : v) ? ' selected' : ''}>${esc(n)}</option>`).join('');
    e.onchange = () => { const x = opt.find(o => String(o[0]) === e.value)[0]; if (x === '') delete obj[cle]; else obj[cle] = x; };
  } else {
    e = document.createElement('select'); e.innerHTML = vivOptions(sorte, v);
    if (v && e.value !== v) e.insertAdjacentHTML('afterbegin', `<option value="${esc(v)}" selected>${esc(v)} (introuvable !)</option>`);
    e.onchange = () => { if (e.value === '') delete obj[cle]; else obj[cle] = e.value; };
  }
  return e;
}
const vivBouton = (t, f, cls) => { const b = document.createElement('button'); b.textContent = t; if (cls) b.className = cls; b.onclick = f; return b; };
/* une liste de valeurs : des puces + un champ pour ajouter */
function vivListe(obj, cle, sorte) {
  const d = document.createElement('div');
  const dessiner = () => {
    const l = obj[cle] = Array.isArray(obj[cle]) ? obj[cle] : [];
    d.innerHTML = '';
    l.forEach((x, i) => {
      const s = document.createElement('div'); s.className = 'ligne';
      const e = vivChamp(l, i, sorte); s.append(e, vivBouton('✕', () => { l.splice(i, 1); dessiner(); }));
      d.append(s);
    });
    d.append(vivBouton('+ ajouter', () => { l.push(sorte === 'nb' ? 0 : ''); dessiner(); }));
  };
  dessiner(); return d;
}
/* un dictionnaire clé → valeur */
function vivDico(obj, cle, [sk, sv]) {
  const d = document.createElement('div');
  const dessiner = () => {
    const m = obj[cle] = obj[cle] && typeof obj[cle] === 'object' && !Array.isArray(obj[cle]) ? obj[cle] : {};
    d.innerHTML = '';
    for (const k of Object.keys(m)) {
      const s = document.createElement('div'); s.className = 'ligne';
      const tmp = {k}; const ek = vivChamp(tmp, 'k', sk);
      ek.onchange = ek.oninput = () => { const nk = ek.value; if (!nk || nk === k || nk in m) { ek.value = k; return; } m[nk] = m[k]; delete m[k]; dessiner(); };
      s.append(ek, document.createTextNode(' → '), vivChamp(m, k, sv), vivBouton('✕', () => { delete m[k]; dessiner(); }));
      d.append(s);
    }
    d.append(vivBouton('+ ajouter', () => {
      const sorteK = Array.isArray(sk) ? sk[0] : sk;
      const choix = sorteK === 'type' ? D.types.map(t => t.id) : sorteK === 'espece' ? D.creatures.map(c => c.id) : sorteK === 'objet' ? D.objets.map(o => o.id) : sorteK === 'objet+' ? ['pieces'].concat(D.objets.map(o => o.id)) : [];
      let k = choix.find(x => !(x in m));
      if (!k) { k = prompt('Clé ?'); if (!k || k in m) return; }
      m[k] = sv === 'nb' ? 1 : Array.isArray(sv) ? sv[1][0][0] : ''; dessiner();
    }));
  };
  dessiner(); return d;
}
/* un formulaire (une suite de champs) sur obj */
function vivForm(obj, schema) {
  const d = document.createElement('div');
  const simples = document.createElement('div'); simples.className = 'rang'; d.append(simples);
  for (const [cle, lib, sorte, opt] of schema) {
    const lab = document.createElement('label'); lab.textContent = lib;
    if (['liste', 'table', 'dico', 'bloc'].includes(sorte)) {
      const z = document.createElement('div'); z.className = 'viv-zone'; z.append(lab);
      if (sorte === 'liste') z.append(vivListe(obj, cle, opt));
      else if (sorte === 'dico') z.append(vivDico(obj, cle, opt));
      else if (sorte === 'table') z.append(vivTable(obj, cle, opt));
      else { obj[cle] = obj[cle] && typeof obj[cle] === 'object' ? obj[cle] : {}; z.append(vivForm(obj[cle], opt)); }
      d.append(z);
    } else {
      const c = document.createElement('div'); c.append(lab, vivChamp(obj, cle, sorte, opt)); simples.append(c);
    }
  }
  if (!simples.children.length) simples.remove();
  return d;
}
/* une table : une carte repliable par ligne */
function vivTable(obj, cle, schema, extra) {
  const d = document.createElement('div');
  const dessiner = () => {
    const l = obj[cle] = Array.isArray(obj[cle]) ? obj[cle] : [];
    d.innerHTML = '';
    l.forEach((x, i) => {
      const det = document.createElement('details'); det.className = 'viv-ligne';
      const titre = x.nom || x.id || x.espece || x.carte || ('n° ' + (i + 1));
      det.innerHTML = `<summary>${esc(titre)}${x.vers ? ' → ' + esc(x.vers) : ''}${x.variante ? ' → ' + esc(x.variante) : ''}</summary>`;
      det.append(vivForm(x, schema));
      const b = document.createElement('div'); b.className = 'ligne';
      b.append(vivBouton('↑', () => { if (i) { l.splice(i - 1, 0, l.splice(i, 1)[0]); dessiner(); } }),
        vivBouton('Dupliquer', () => { l.splice(i + 1, 0, copie(x)); dessiner(); }),
        vivBouton('Supprimer', () => { if (confirm('Supprimer « ' + titre + ' » ?')) { l.splice(i, 1); dessiner(); } }));
      if (extra) extra(x, b);
      det.append(b); d.append(det);
    });
    d.append(vivBouton('+ ajouter', () => { l.push({}); dessiner(); d.querySelectorAll('details')[l.length - 1].open = true; }));
  };
  dessiner(); return d;
}

/* une variante de carte : copie la carte sous un nouveau nom */
async function vivCreerVariante(x) {
  if (!x.carte) { dire('Choisis d\'abord la carte.', false); return; }
  const nid = (x.variante || prompt('Nom du fichier de la variante (ex. ' + x.carte + '-apres) :', x.carte + '-apres') || '').trim().toLowerCase();
  if (!nid) return;
  try { await api('atelier/carte_nouvelle', {id: nid, nom: (D.cartes.find(k => k.id === x.carte) || {}).nom || nid, depuis: x.carte}); } catch (e) { dire(e.message, false); return; }
  x.variante = nid; dire('Variante « ' + nid + ' » créée : modifie-la dans l\'onglet Cartes, puis enregistre ici.', true);
  await charger(); if (vivRedessiner) vivRedessiner();
}

/* ---------- les exemples (atelier/vivant-exemples.json, envoyés par le serveur dans « defaut ») ----------
   Ajoute à « cible » ce qui manque des exemples, sans rien changer à ce qui existe : une valeur absente, une ligne de table
   (reconnue par son id, ou espèce → évolution, ou carte → variante), une clé de dictionnaire, une liste simple encore vide. */
function vivCleLigne(x) {
  if (!x || typeof x !== 'object') return JSON.stringify(x);
  if (x.id) return 'id:' + x.id;
  if (x.vers) return 'evo:' + x.espece + '>' + x.vers + ':' + (x.condition || '');
  if (x.variante) return 'var:' + x.carte + '>' + x.variante;
  if (x.espece) return 'esp:' + x.espece + ':' + JSON.stringify(x.cartes || []);
  return JSON.stringify(x);
}
function vivAjouterExemples(cible, ex) {
  let n = 0;
  if (Array.isArray(ex)) {
    if (cible.length && ex.every(x => !x || typeof x !== 'object')) return 0;   // une liste simple (durées, espèces...) déjà remplie : on n'y touche pas
    const deja = new Set(cible.map(vivCleLigne));
    for (const x of ex) if (!deja.has(vivCleLigne(x))) { cible.push(copie(x)); deja.add(vivCleLigne(x)); n++; }
    return n;
  }
  for (const [k, v] of Object.entries(ex || {})) {
    if (cible[k] === undefined) { cible[k] = copie(v); n += Array.isArray(v) ? v.length : (v && typeof v === 'object') ? Object.keys(v).length || 1 : 1; }
    else if (Array.isArray(v) && Array.isArray(cible[k])) n += vivAjouterExemples(cible[k], v);
    else if (v && typeof v === 'object' && cible[k] && typeof cible[k] === 'object' && !Array.isArray(cible[k])) n += vivAjouterExemples(cible[k], v);
  }
  return n;
}

/* ---------- l'onglet « Monde vivant » ---------- */
let VIV_CHOIX = 'caracteres', vivRedessiner = null;
page('vivant', ['vivant.json'], async () => {
  const r = await appel('vivant', {action: 'lire'});
  if (r.erreur) { dire(r.erreur, false); return; }
  const v = copie(r.vivant || {});
  for (const k of Object.keys(r.defaut || {})) if (v[k] === undefined) v[k] = copie(r.defaut[k]);
  const dessiner = () => {
    $('page').innerHTML = `<div class="boite"><h2>Monde vivant</h2>
      <p class="aide">Les réglages de toutes les nouveautés du monde (contenu/vivant.json, la météo des combats et l'élevage de couleurs). Une case vide = la valeur par défaut du jeu.
        Chaque partie vient avec des exemples jouables : change-les, supprime-les, ou remets-les avec « ✨ Ajouter les exemples ».
        Pense à <b>Enregistrer</b>.</p>
      <div class="ligne" id="vv_onglets"></div><div id="vv_sec"></div>
      <div class="barre"><button class="rose" id="vv_ok">Enregistrer</button><button id="vv_ex">✨ Ajouter les exemples</button><button id="vv_tous">✨ Ajouter les exemples partout</button><button id="vv_def">Remettre cette partie par défaut</button></div></div>
      <div class="boite" id="vv_etat"></div>`;
    for (const s of VIV_SECTIONS.concat([{cle: '_etat', nom: '📊 État du NAS'}])) {
      const b = vivBouton(s.nom, () => { VIV_CHOIX = s.cle; dessiner(); }, VIV_CHOIX === s.cle ? 'rose' : '');
      $('vv_onglets').append(b);
    }
    const s = VIV_SECTIONS.find(x => x.cle === VIV_CHOIX);
    if (!s) { $('vv_sec').innerHTML = ''; $('vv_ok').parentNode.remove(); vivEtat(r); return; }
    $('vv_etat').remove();
    const z = $('vv_sec');
    z.innerHTML = `<h3>${esc(s.nom)}</h3><p class="aide">${esc(s.aide)}</p>`;
    if (s.table) z.append(vivTable(v, s.cle, s.table, s.variantes ? (x, b) => b.append(vivBouton('🗺 Créer la variante', () => vivCreerVariante(x))) : null));
    else { v[s.cle] = v[s.cle] && typeof v[s.cle] === 'object' ? v[s.cle] : {}; z.append(vivForm(v[s.cle], s.f)); }
    $('vv_ok').onclick = async () => {
      const q = await appel('vivant', {action: 'ecrire', vivant: v});
      if (q.erreur) { dire(q.erreur, false); return; }
      dire('Monde vivant enregistré !', true); await charger();
    };
    const exemples = (n, ou) => { if (n) { dire(n + ' exemple(s) ajouté(s) ' + ou + ' : regarde-les, puis Enregistrer.', true); dessiner(); } else dire('Tous les exemples sont déjà là.', true); };
    $('vv_ex').onclick = () => {
      const ex = (r.defaut || {})[s.cle]; if (ex === undefined) { dire('Pas d\'exemple pour cette partie.', false); return; }
      if (v[s.cle] === undefined) v[s.cle] = Array.isArray(ex) ? [] : {};
      exemples(vivAjouterExemples(v[s.cle], ex), 'dans « ' + s.nom + ' »');
    };
    $('vv_tous').onclick = () => exemples(vivAjouterExemples(v, r.defaut || {}), 'dans tout le monde vivant');
    $('vv_def').onclick = () => { if (confirm('Remettre « ' + s.nom + ' » comme au départ ?')) { v[s.cle] = copie(r.defaut || {})[s.cle] || (s.table ? [] : {}); dessiner(); } };
  };
  vivRedessiner = dessiner;
  dessiner();
});

/* l'état partagé : populations, chantiers, marché, migrations, événement, classement de la Route */
function vivEtat(r) {
  const nomC = id => (D.cartes.find(k => k.id === id) || {}).nom || id;
  const eco = Object.entries(r.eco || {}).map(([c, es]) => Object.entries(es).filter(([, p]) => p !== 100).map(([e, p]) =>
    `<tr><td>${esc(nomC(c))}</td><td>${esc(nomCreature(e))}</td><td>${p} %</td></tr>`).join('')).join('');
  $('vv_etat').innerHTML = `<h3>📊 L'état partagé du NAS</h3>
    <p><b>Événement en cours :</b> ${r.evenement ? esc(r.evenement.nom + ' — ' + nomC(r.evenement.carte)) : 'aucun'}
      · <b>Fantômes :</b> ${r.fantomes || 0}</p>
    <p><b>Migrations de la semaine :</b> ${(r.migrations || []).map(m => esc(m.espece + ' → ' + (m.cartes || []).map(nomC).join(', '))).join(' · ') || 'aucune'}</p>
    <h4>Populations (différentes de la normale)</h4>
    ${eco ? `<table class="tableau"><tr><th>Carte</th><th>Animone</th><th>Population</th></tr>${eco}</table>` : '<p class="aide">Tout est normal.</p>'}
    <div class="barre"><button id="vv_eco">Remettre toutes les populations à la normale</button></div>
    <h4>Grand Chantier</h4>
    ${Object.entries(r.chantiers || {}).map(([k, c]) => `<div class="ligne">${esc(k)} : ${c.fini ? '✅ fini' : 'en cours'} — ${esc(Object.entries(c.donne).map(([o, n]) => o + ' ' + n).join(', '))}
      <button data-ch="${esc(k)}">Recommencer</button></div>`).join('') || '<p class="aide">Aucun dépôt pour l\'instant.</p>'}
    <h4>Place du marché</h4>
    ${(r.marche || []).map(a => `<div class="ligne">${esc(a.nom)} donne ${esc(a.donne)}, veut ${esc(a.veut)} <button data-ma="${esc(a.id)}">Retirer</button></div>`).join('') || '<p class="aide">Aucune annonce.</p>'}
    <h4>🐉 Légendaire errant</h4>
    ${r.legendaire ? `<p>${esc(nomCreature(r.legendaire.esp))} (niv. ${r.legendaire.niveau}, n° ${r.legendaire.cycle}) — ${r.legendaire.pris ? '✅ attrapé par ' + esc(r.legendaire.pris.nom) : 'à ' + esc(nomC(r.legendaire.zone)) + ', encore ' + Math.ceil(r.legendaire.reste / 60) + ' min'}
      ${r.legendaire.vu ? ' · vu par ' + esc(r.legendaire.vu.nom) : ''}</p>
      <div class="barre"><select id="vv_lgz"><option value="">(une zone au hasard)</option>${(r.zonesDehors || []).map(z => `<option value="${esc(z)}">${esc(nomC(z))}</option>`).join('')}</select>
      <button id="vv_lgd">L'envoyer là</button><button id="vv_lgr">Lancer le Légendaire suivant</button></div>` : '<p class="aide">Inactif, ou aucune espèce / zone.</p>'}
    <h4>Panthéon</h4>
    ${(r.pantheon || []).map((x, i) => `<div class="ligne">${esc(x.date)} — ${esc(x.nom)} : ${esc(nomCreature(x.esp))} à ${esc(x.lieu)} <button data-pa="${i}">Retirer</button></div>`).join('') || '<p class="aide">Personne pour l\'instant.</p>'}`;
  const act = async (c, ok) => { const q = await appel('vivant', c); if (q.erreur) dire(q.erreur, false); else { dire(ok, true); D2.PAGES.vivant(); } };
  $('vv_eco').onclick = () => confirm('Remettre toutes les populations à 100 % ?') && act({action: 'eco-remettre'}, 'Populations remises.');
  for (const b of document.querySelectorAll('[data-ch]')) b.onclick = () => confirm('Recommencer ce chantier (les dépôts sont perdus) ?') && act({action: 'chantier-remettre', id: b.dataset.ch}, 'Chantier remis à zéro.');
  for (const b of document.querySelectorAll('[data-ma]')) b.onclick = () => act({action: 'marche-retirer', id: b.dataset.ma}, 'Annonce retirée (rendue au joueur par courrier).');
  if ($('vv_lgd')) {
    $('vv_lgd').onclick = () => act({action: 'leg-deplacer', zone: $('vv_lgz').value}, 'Le Légendaire a changé de zone.');
    $('vv_lgr').onclick = () => confirm('Lancer tout de suite le Légendaire suivant (celui-ci disparaît) ?') && act({action: 'leg-relancer'}, 'Nouveau Légendaire lâché dans la vallée !');
  }
  for (const b of document.querySelectorAll('[data-pa]')) b.onclick = () => confirm('Retirer cette ligne du Panthéon ?') && act({action: 'pantheon-retirer', index: +b.dataset.pa}, 'Retiré du Panthéon.');
}
})();
