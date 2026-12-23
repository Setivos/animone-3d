/* formulaire.js : un formulaire fait tout seul d'après les données JSON (objets, listes, textes, nombres, couleurs)
   On change les données sur place, puis on appelle ctx.change(). Les champs connus (table CHAMPS) ont un vrai nom, une aide,
   un curseur (min / max), une liste de choix, ou un éditeur à eux (« animone:niveau, … », périodes « 12-01..12-31 », dictionnaires) ;
   les autres reçoivent un nom lisible fait d'après la clé. Le JSON brut reste possible, rangé sous « Avancé » (demande de steve, 2026-12-20). */
'use strict';
const REFS = {type: 'dl-types', types: 'dl-types', animone: 'dl-animones', animones: 'dl-animones', espece: 'dl-animones', especes: 'dl-animones',
  vers: 'dl-animones', compagnon: 'dl-animones', objet: 'dl-objets', objets: 'dl-objets', carte: 'dl-cartes', cartes: 'dl-cartes', attaque: 'dl-attaques',
  quete: 'dl-quetes', talent: 'dl-talents', anim: 'dl-effets', promeneurs: 'dl-animones', vend: 'dl-objets', cle: 'dl-objets',
  rj_interdites: 'dl-cartes', rj_refus: 'dl-parties', rf_refus: 'dl-parties'};

const METEOS = [['beau', 'Beau temps'], ['pluie', 'Pluie'], ['orage', 'Orage'], ['neige', 'Neige'], ['brume', 'Brume'], ['vent', 'Vent'], ['petales', 'Pétales']];
const MOIS = ['janvier', 'février', 'mars', 'avril', 'mai', 'juin', 'juillet', 'août', 'septembre', 'octobre', 'novembre', 'décembre'];
const JOURS = [[0, 'Dimanche'], [1, 'Lundi'], [2, 'Mardi'], [3, 'Mercredi'], [4, 'Jeudi'], [5, 'Vendredi'], [6, 'Samedi']];
const OUI_NON_NOMBRE = ['bloque', 'herbe', 'rare', 'lumiere'];      // des 0 / 1 écrits en nombre : une case à cocher

/* Les champs connus. n : le nom ; a : une aide ; u : l'unité ; min / max / pas : un curseur ; choix : une liste [valeur, nom] ;
   texture : une image de contenu/textures ; auto : une couleur, ou vide ;
   paires : « id:nombre, … » ; periode : « MM-JJ..MM-JJ » (meteo : avec « :météo ») ; dico : un dictionnaire {clé: valeur} ; cache : pas montré. */
const CHAMPS = {
  // ---- partout
  nom: {n: 'Nom'}, id: {n: 'Identifiant'}, titre: {n: 'Titre'}, description: {n: 'Description'}, texte: {n: 'Texte'},
  prix: {n: 'Prix', u: 'pièces'}, argent: {n: 'Pièces'}, niveau: {n: 'Niveau', min: 1, max: 100},
  pv: {n: 'PV'}, atq: {n: 'Attaque'}, def: {n: 'Défense'}, vit: {n: 'Vitesse'}, puissance: {n: 'Puissance'}, precision: {n: 'Précision', u: '%'},
  recompense: {n: 'Récompense'}, objectif: {n: 'Objectif'}, animone: {n: 'Animone'}, objet: {n: 'Objet'}, objets: {n: 'Objets', dico: 1, ref: 'dl-objets', defaut: 1, ajout: 'un objet'},
  x: {n: 'Position X'}, y: {n: 'Position Y'}, angle: {n: 'Angle'},
  sac: {n: 'Sac', dico: 1, ref: 'dl-objets', defaut: 1, ajout: 'un objet', a: 'Chaque objet et combien le joueur en a.'},
  // ---- une carte
  ambiance: {n: 'Ambiance', choix: [['jour', 'Plein air'], ['foret', 'Forêt'], ['grotte', 'Grotte'], ['desert', 'Désert'], ['marais', 'Marais'], ['mer', 'Bord de mer'],
    ['neige', 'Neige'], ['nuages', 'Dans les nuages'], ['volcan', 'Volcan'], ['brumefer', 'Brumefer'], ['abysses', 'Abysses'], ['interieur', 'Intérieur']]},
  taux: {n: 'Rencontres dans les hautes herbes', u: 'sur 100 pas', min: 0, max: 100},
  rencontres: {n: 'Animones sauvages', a: 'Chaque ligne : un Animone, ses niveaux, sa chance d\'apparaître (plus le poids est grand, plus il vient souvent) et quand.'},
  min: {n: 'Niveau le plus bas', min: 1, max: 100}, max: {n: 'Niveau le plus haut', min: 1, max: 100}, poids: {n: 'Chance (poids)', min: 0, max: 100},
  moment: {n: 'Quand', choix: [['', 'Toujours'], ['jour', 'Le jour'], ['nuit', 'La nuit'], ['pluie', 'Sous la pluie'], ['neige', 'Sous la neige'],
    ['eau', 'Dans l\'eau (pêche, surf)'], ['rare', 'Rare (herbes rares)']]},
  date: {n: 'Seulement entre', periode: 1},
  meteo: {n: 'Météo', paires: {choix: METEOS, nombre: 'Chance', u: '%', defaut: 50, seul: 100}, a: 'Le jeu tire une météo dans cette liste (la même pendant 3 heures).'},
  meteoDate: {n: 'Météo de saison', periode: 1, meteo: 1, a: 'Entre ces deux dates, cette météo-là à la place du tirage.'},
  vent: {n: 'Vent', a: '0 = pas de vent, 1 = normal, 3 = très fort.', min: 0, max: 3, pas: 0.1},
  brouillard: {n: 'Brouillard au loin', a: 'La distance où il commence : 1 = normal, plus petit = plus près, plus grand = plus loin.', min: 0.2, max: 4, pas: 0.1},
  promeneurs: {n: 'Animones en liberté', a: 'Ils se promènent sur la carte. Là où il y a des Animones sauvages, ce sont les sauvages qui se promènent.'},
  habitat: {n: 'Où il vit', choix: [['', 'Selon son squelette'], ['sol', 'Par terre'], ['eau', 'Dans l\'eau'], ['arbre', 'Dans les arbres'], ['nuit', 'Dehors la nuit seulement']]},
  // ---- les variantes rares (variantes_rares.json)
  chance: {n: 'Chance'}, variantes: {n: 'Variantes'},
  rotation: {n: 'Tourner les couleurs', u: 'degrés', min: 0, max: 360}, saturation: {n: 'Couleurs vives (1 = pareil)'}, clarte: {n: 'Clarté (1 = pareil)'},
  region: {n: 'Région', choix: [[1, 'Vallée de Trèfle'], [2, 'Terres de Brumefer'], [3, 'Archipel des Marées'], [4, 'Val d\'Aquarelle']]},
  interieur: {n: 'C\'est un intérieur'}, mur: {n: 'Couleur des murs'}, sombre: {n: 'Grotte sombre', a: 'Il faut un Animone qui éclaire.'},
  glisse: {n: 'Sol glissant (glace)'}, brillants: {n: 'Chance d\'un brillant', u: '(1 sur …)'}, ranch: {n: 'C\'est le ranch'}, maison: {n: 'C\'est une maison de joueur'},
  musique: {n: 'Musique'}, decors: {n: 'Ce que fait chaque décor', dico: 1, defaut: {bloque: 1}, ajout: 'une sorte de décor'},
  bloque: {n: 'Bloque le passage'}, lumiere: {n: 'Lumière'}, herbe: {n: 'Hautes herbes'}, rare: {n: 'Herbes rares'}, traversable: {n: 'On passe au travers'},
  carte: {n: 'Carte'}, vx: {n: 'Arrivée : case X'}, vy: {n: 'Arrivée : case Y'},
  porte: {n: 'Porte', choix: [['', 'Pas une porte'], ['y-', 'Mur du fond'], ['y+', 'Mur de devant'], ['x-', 'Mur de gauche'], ['x+', 'Mur de droite']]},
  terrain: {n: 'Terrain n°'}, si: {n: 'Seulement si ce drapeau est posé'},
  // ---- un habitant
  cheveux: {n: 'Couleur des cheveux'}, habit: {n: 'Couleur de l\'habit'}, dresseur: {n: 'C\'est un dresseur'},
  equipe: {n: 'Son équipe', paires: {ref: 'dl-animones', nombre: 'Niveau', defaut: 5}},
  revanche: {n: 'Son équipe pour la revanche', paires: {ref: 'dl-animones', nombre: 'Niveau', defaut: 10}},
  revancheSi: {n: 'Revanche quand ce drapeau est posé'}, vaincu: {n: 'Ce qu\'il dit quand il perd'}, vue: {n: 'Voit le joueur à', u: 'cases', min: 0, max: 8},
  donne: {n: 'Ce qu\'il donne', paires: {ref: 'dl-objets', nombre: 'Nombre', defaut: 1}}, drapeau: {n: 'Drapeau qu\'il pose'},
  coffre: {n: 'C\'est un coffre'}, arbuste: {n: 'C\'est un arbuste'}, panneau: {n: 'C\'est un panneau'}, filon: {n: 'C\'est un filon'}, gardien: {n: 'C\'est un gardien'},
  barriere: {n: 'C\'est une barrière'}, soigne: {n: 'Soigne l\'équipe'}, rayon: {n: 'Se promène autour', u: 'cases', min: 0, max: 10},
  action: {n: 'Ce qu\'il fait', choix: [['', 'Reste à sa place'], ['hasard', 'Se promène au hasard'], ['trajet', 'Suit un trajet'], ['regarde', 'Regarde autour de lui']]},
  regard: {n: 'Regarde vers', choix: [['', '—'], ['y+', 'Le bas'], ['y-', 'Le haut'], ['x-', 'La gauche'], ['x+', 'La droite']]},
  repliques: {n: 'Répliques selon l\'avancée'}, vend: {n: 'Ce qu\'il vend'}, cle: {n: 'Clé demandée'}, unefois: {n: 'Une seule fois'},
  role: {n: 'Rôle'}, minijeu: {n: 'Mini-jeu'}, concours: {n: 'Concours'}, atelier: {n: 'Atelier'}, vitrine: {n: 'Vitrine'}, obstacle: {n: 'Obstacle'},
  vacille: {n: 'La lumière vacille'}, appelle: {n: 'Appelle le joueur à', u: 'cases'}, scene: {n: 'Scène'}, auto: {n: 'Se lance toute seule'},
  boucle: {n: 'Le trajet recommence'}, cadeau: {n: 'Cadeau'}, cadeauNombre: {n: 'Nombre de cadeaux'},
  // ---- jouer ensemble (donnees/multijoueur/reglages.json)
  rejoindre: {n: 'Rejoindre un ami', a: 'Dans « Qui joue ? », on va directement à côté d\'un joueur en ligne.'},
  rj_visitee: {n: '… seulement sur une carte déjà visitée'}, rj_prix: {n: 'Prix pour rejoindre', u: 'pièces', min: 0, max: 1000, pas: 10},
  rj_interdites: {n: 'Cartes où on ne peut pas rejoindre'}, rj_refus: {n: 'Joueurs qu\'on ne peut pas rejoindre'},
  arrivees: {n: 'Messages d\'arrivée', a: 'Un petit message dans le jeu quand quelqu\'un se connecte ou s\'en va.'},
  arr_son: {n: '… avec un son'}, arr_delai: {n: 'Pas deux fois le même joueur avant', u: 'secondes', min: 0, max: 600, pas: 5},
  duo: {n: 'Jouer à deux sur la même console'}, duo_distance: {n: 'Écart permis entre les deux joueurs', u: 'mètres', min: 3, max: 30},
  renfort: {n: 'Renfort en combat', a: 'Pendant un combat difficile, on appelle l\'Animone d\'un ami (même pas connecté) ; l\'ami reçoit un petit cadeau.'},
  rf_jour: {n: 'Renforts par jour', min: 0, max: 20}, rf_tours: {n: 'Le renfort reste', u: 'tours', min: 1, max: 20},
  rf_ecart: {n: 'Niveau du renfort : le mien +', u: 'niveaux', min: -20, max: 50}, rf_difficile: {n: 'Combat difficile : sauvage plus fort de', u: 'niveaux', min: -50, max: 50},
  rf_cadeau: {n: 'Cadeau à l\'ami', u: 'pièces', min: 0, max: 1000, pas: 10}, rf_refus: {n: 'Joueurs qui ne prêtent pas leur Animone'},
};
/* le tournoi scellé (direct.js : ctx.champs) : des noms courts (« jour », « de », « a ») qui veulent dire autre chose ailleurs */
const CHAMPS_TOURNOI = {
  actif: {n: 'Actif'}, jour: {n: 'Jour du tournoi', choix: JOURS}, boosters: {n: 'Boosters', min: 0, max: 20}, rondes: {n: 'Rondes', min: 1, max: 7},
  tarif: {n: 'Prix de l\'inscription', u: 'pièces', min: 0, max: 5000, pas: 50}, joueursMin: {n: 'Joueurs au moins (les IA complètent)', min: 2, max: 64},
  joueursMax: {n: 'Joueurs au plus', min: 2, max: 64}, humainsMin: {n: 'Vrais joueurs au moins (sinon pas de tournoi)', min: 1, max: 64},
  inscriptionJourJ: {n: 'On peut s\'inscrire le jour même'}, iaMin: {n: 'Force des IA : de', min: 1, max: 5}, iaMax: {n: 'Force des IA : à', min: 1, max: 5},
  niveauFantome: {n: 'Force d\'un joueur absent (fantôme)', min: 1, max: 5}, parVictoire: {n: 'Gagné par victoire', u: 'pièces', min: 0, max: 1000, pas: 10},
  rembourseAbsents: {n: 'Remboursé à un inscrit absent', u: '%', min: 0, max: 100}, cagnotte: {n: 'Part des inscriptions mise en cagnotte', u: '%', min: 0, max: 100},
  partage: {n: 'Partage de la cagnotte', u: '% (1er, 2e, 3e…)'}, lotsAuxIA: {n: 'Les IA peuvent gagner des lots'},
  participation: {n: 'Cadeau de participation'}, lots: {n: 'Lots selon la place'}, de: {n: 'De la place', min: 1, max: 64}, a: {n: 'À la place', min: 1, max: 64},
  nomsIA: {n: 'Noms des IA', a: 'Un nom par ligne.'}, date_essai: {cache: 1},
  cartes: {n: 'Cartes du Duel', dico: 1, ref: '-', defaut: 1, ajout: 'une carte du Duel'},
};
const NOMS_CHAMPS = CHAMPS;      // (ancien nom)
const MOTS = {rj: 'rejoindre', rf: 'renfort', arr: 'arrivées', ia: 'IA', pv: 'PV', nb: 'nombre', id: 'identifiant', mn: 'minutes', xp: 'expérience', pnj: 'habitant', degats: 'dégâts', recus: 'reçus', defi: 'défi', meteo: 'météo', meteos: 'météos',
  experience: 'expérience', difficulte: 'difficulté', evenement: 'événement', evenements: 'événements', recompenses: 'récompenses', duree: 'durée', fete: 'fête', fetes: 'fêtes', etat: 'état', etape: 'étape', etapes: 'étapes', equipe: 'équipe', energie: 'énergie', regles: 'règles', reglages: 'réglages', quetes: 'quêtes', quete: 'quête', debut: 'début', delai: 'délai', fenetre: 'fenêtre', eleve: 'élevé', oeuf: 'œuf', oeufs: 'œufs', a: 'à', ete: 'été', annee: 'année', numero: 'numéro', modele: 'modèle', bebe: 'bébé', taches: 'tâches', competences: 'compétences', reussies: 'réussies', pret: 'prêt', espece: 'espèce', especes: 'espèces'};
const infoChamp = (k, ctx) => (ctx && ctx.champs && ctx.champs[k]) || CHAMPS[k] || {};
const joli = (k, ctx) => {
  if (infoChamp(k, ctx).n) return infoChamp(k, ctx).n;
  const m = String(k).replace(/([a-z])([A-Z0-9])/g, '$1 $2').split(/[_\s-]+/).filter(Boolean).map(w => MOTS[w.toLowerCase()] || w.toLowerCase());
  const t = m.join(' '); return t.charAt(0).toUpperCase() + t.slice(1);
};
function vide(v) {
  if (Array.isArray(v)) return [];
  if (v && typeof v === 'object') { const o = {}; for (const k in v) if (!k.startsWith('_')) o[k] = vide(v[k]); return o; }
  return typeof v === 'number' ? 0 : typeof v === 'boolean' ? false : typeof v === 'string' ? '' : null;
}
const resume = (o, i) => o && typeof o === 'object' ? String(o.nom || o.titre || (o.animone && nomDe('dl-animones', o.animone)) || o.id || o.carte || (o.objet && nomDe('dl-objets', o.objet)) || (o.tenue && nomDe('dl-jx-tenues', o.tenue)) || o.type || ('n° ' + (i + 1))) : String(o);
/* le nom d'un identifiant d'après la liste proposée (Animone, objet, carte…) */
function nomDe(ref, id) {
  const d = ref && document.getElementById(ref); if (!d) return String(id);
  for (const o of d.options) if (o.value === String(id)) return o.textContent || o.value;
  return String(id);
}
const aideChamp = (k, ctx) => infoChamp(k, ctx).a ? el('div', {class: 'f-aide-champ'}, infoChamp(k, ctx).a) : null;

/* une case Oui / Non */
function caseOuiNon(v, maj) {
  const t = el('span', {}, v ? 'Oui' : 'Non');
  return el('label', {class: 'f-case'}, el('input', {type: 'checkbox', checked: !!v, onchange: e => { t.textContent = e.target.checked ? 'Oui' : 'Non'; maj(e.target.checked); }}), t);
}
/* un nombre : avec un curseur quand on connaît ses bornes */
function champNombre(v, i, maj) {
  const unite = i.u ? el('span', {class: 'f-unite'}, i.u) : null;
  const n = el('input', {type: 'number', step: i.pas || 'any', value: v, min: i.min, max: i.max});
  if (i.min === undefined || i.max === undefined) { n.oninput = () => { const x = parseFloat(n.value); if (!isNaN(x)) maj(x); }; return el('span', {class: 'f-nombre'}, n, unite); }
  const c = el('input', {type: 'range', min: i.min, max: i.max, step: i.pas || 1, value: v});
  c.oninput = () => { n.value = c.value; maj(+c.value); };
  n.oninput = () => { const x = parseFloat(n.value); if (!isNaN(x)) { c.value = x; maj(x); } };
  return el('span', {class: 'f-nombre'}, c, n, unite);
}
/* une liste de choix (on garde une valeur inconnue telle quelle) */
function champChoix(v, choix, maj) {
  const l = choix.slice(); if (!l.some(c => String(c[0]) === String(v ?? ''))) l.push([v ?? '', String(v ?? '') || '—']);
  const num = typeof v === 'number';
  return el('select', {onchange: e => maj(num ? +e.target.value : e.target.value)}, ...l.map(([val, nom]) => el('option', {value: val, selected: String(val) === String(v ?? '')}, nom)));
}
/* « morsorbe:69, poisfarceur:70 » (une équipe), « bonbon-dore:5 » (des objets), « beau:70, pluie:30 » (la météo) : une ligne par élément */
function champPaires(v, p, maj) {
  const lire = t => String(t || '').split(',').map(s => s.trim()).filter(Boolean).map(s => { const [k, n] = s.split(':'); return [k.trim(), n === undefined ? (p.seul || p.defaut) : parseFloat(n)]; });
  const l = lire(v), z = el('div', {class: 'f-mini'});
  const ecrire = () => maj(l.filter(x => x[0]).map(x => x[0] + ':' + (isNaN(x[1]) ? p.defaut : x[1])).join(', '));
  const dessiner = () => {
    z.innerHTML = '';
    l.forEach((x, i) => {
      const quoi = p.choix ? champChoix(x[0], p.choix, nv => { x[0] = nv; ecrire(); })
        : el('input', {type: 'text', value: x[0], list: p.ref, placeholder: 'identifiant', oninput: e => { x[0] = e.target.value.trim(); ecrire(); }});
      const n = el('input', {type: 'number', value: x[1], style: 'width:6em', oninput: e => { x[1] = parseFloat(e.target.value); ecrire(); }});
      z.append(el('div', {class: 'f-paire'}, quoi, el('span', {class: 'f-unite'}, p.nombre), n, p.u ? el('span', {class: 'f-unite'}, p.u) : null,
        el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { l.splice(i, 1); ecrire(); dessiner(); }}, '✕')));
    });
    if (p.u === '%' && l.length) { const s = l.reduce((a, x) => a + (+x[1] || 0), 0); z.append(el('div', {class: 'f-aide-champ'}, 'Total : ' + s + ' %' + (s === 100 ? '' : ' (le jeu fait la part de chacun)'))); }
    z.append(el('button', {class: 'b gris petit', style: 'align-self:flex-start', onclick: () => { l.push([p.choix ? p.choix[0][0] : '', p.defaut]); ecrire(); dessiner(); }}, '+ Ajouter'));
  };
  dessiner(); return z;
}
/* une période « 12-01..12-31 » (et « :neige » pour la météo de saison) : du jour / mois au jour / mois */
function champPeriode(v, avecMeteo, maj) {
  const s = String(v || ''), dp = s.lastIndexOf(':'), meteo = avecMeteo && dp >= 0 ? s.slice(dp + 1) : 'neige';
  const dates = (avecMeteo && dp >= 0 ? s.slice(0, dp) : s).split('..');
  const bout = (t, def) => { const m = /^(\d\d)-(\d\d)$/.exec(t || ''); return m ? [+m[1], +m[2]] : def; };
  const a = bout(dates[0], [12, 1]), b = bout(dates[1] || dates[0], [12, 31]); let met = meteo;
  const actif = el('input', {type: 'checkbox', checked: !!s});
  const deux = n => String(n).padStart(2, '0');
  const ecrire = () => maj(!actif.checked ? '' : deux(a[0]) + '-' + deux(a[1]) + '..' + deux(b[0]) + '-' + deux(b[1]) + (avecMeteo ? ':' + met : ''));
  const date = d => [el('input', {type: 'number', min: 1, max: 31, value: d[1], style: 'width:4.5em', oninput: e => { d[1] = Math.max(1, Math.min(31, +e.target.value || 1)); ecrire(); }}),
    el('select', {onchange: e => { d[0] = +e.target.value; ecrire(); }}, ...MOIS.map((m, i) => el('option', {value: i + 1, selected: i + 1 === d[0]}, m)))];
  const reste = el('span', {class: 'f-paire'}, 'du', ...date(a), 'au', ...date(b),
    avecMeteo ? el('span', {class: 'f-paire'}, ':', champChoix(met, METEOS, nv => { met = nv; ecrire(); })) : null);
  const voir = () => { reste.style.display = actif.checked ? '' : 'none'; };
  actif.onchange = () => { voir(); ecrire(); }; voir();
  return el('div', {class: 'f-mini'}, el('label', {class: 'f-case'}, actif, el('span', {}, avecMeteo ? 'Oui, une météo de saison' : 'Oui, seulement à ces dates')), reste);
}
/* une liste d'identifiants (Animones, cartes, objets…) : des étiquettes, et un champ pour en ajouter */
function champPuces(v, ref, ctx) {
  const z = el('div', {class: 'f-puces'});
  const dessiner = () => {
    z.innerHTML = '';
    v.forEach((x, i) => z.append(el('span', {class: 'f-puce', title: x}, nomDe(ref, x),
      el('button', {title: 'Enlever', onclick: () => { v.splice(i, 1); ctx.change(); dessiner(); }}, '✕'))));
    const n = el('input', {type: 'text', list: ref, placeholder: 'Ajouter…', style: 'width:12em'});
    const ajouter = () => { const t = n.value.trim(); if (!t) return; v.push(t); ctx.change(); dessiner(); z.querySelector('input').focus(); };
    n.onchange = ajouter; n.onkeydown = e => { if (e.key === 'Enter') ajouter(); };
    z.append(n);
  };
  dessiner(); return z;
}
/* une liste de couleurs : une case par couleur, ✕ et « + Ajouter » */
function champCouleurs(v, ctx) {
  const z = el('div', {class: 'f-puces'});
  const dessiner = () => {
    z.innerHTML = '';
    v.forEach((c, i) => z.append(el('span', {class: 'f-puce'}, el('input', {type: 'color', value: c, title: c, oninput: e => { v[i] = e.target.value; ctx.change(); }}),
      v.length > 1 ? el('button', {title: 'Enlever', onclick: () => { v.splice(i, 1); ctx.change(); dessiner(); }}, '✕') : '')));
    z.append(el('button', {class: 'b gris petit', onclick: () => { v.push(v[v.length - 1] || '#ffffff'); ctx.change(); dessiner(); }}, '+ Ajouter'));
  };
  dessiner(); return z;
}
/* un dictionnaire {clé: valeur} (objets {id: nombre}, décors {nom: réglages}…) : une ligne par clé, ✕, et « + Ajouter » */
function dico(o, k0, ctx, profondeur) {
  const i = infoChamp(k0, ctx), ref = i.ref || REFS[k0], z = el('div', {class: 'f-tab'});
  const dessiner = () => {
    z.innerHTML = '';
    const cles = Object.keys(o).filter(k => !k.startsWith('_'));
    if (!cles.length) z.append(el('div', {class: 'f-aide-champ'}, 'Rien pour l\'instant.'));
    for (const k of cles) {
      const v = o[k], objetV = v && typeof v === 'object' && !Array.isArray(v);
      z.append(el('div', {class: 'f-tab-el'}, el('div', {class: 'f-corps' + (objetV ? '' : ' f-dico-ligne')}, el('b', {title: k}, nomDe(ref, k)),
        objetV ? (Object.keys(v).length ? objet(v, ctx, profondeur + 1, true) : el('div', {class: 'f-aide-champ'}, 'Rien de spécial.')) : champ(o, k, ctx, profondeur + 1)),
        el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { delete o[k]; ctx.change(); dessiner(); }}, '✕')));
    }
    const n = el('input', {type: 'text', list: ref, placeholder: 'Nom ' + (i.ajout ? 'd\'' + i.ajout : 'de la clé'), style: 'width:14em'});
    const ajouter = () => { const t = n.value.trim(); if (!t || t in o) return;
      const d = i.defaut !== undefined ? i.defaut : cles.length ? vide(o[cles[cles.length - 1]]) : 1;
      o[t] = copie(d); ctx.change(); dessiner(); };
    z.append(el('div', {class: 'outils', style: 'margin:.3em 0 0'}, n, el('button', {class: 'b gris petit', onclick: ajouter}, '+ Ajouter')));
  };
  dessiner(); return z;
}

/* une image de contenu/textures (page Textures de l'admin) : son nom et une vignette */
function champTexture(v, maj) {
  const src = n => '/textures/' + encodeURIComponent(n) + '.png', im = el('img', {alt: '', style: 'width:2.6em;height:2.6em;border-radius:.4em;object-fit:cover;' + (v ? '' : 'visibility:hidden'), src: v ? src(v) : ''});
  im.onerror = () => { im.style.visibility = 'hidden'; };
  return el('span', {class: 'f-paire'}, im, el('input', {type: 'text', value: v, list: 'dl-textures', placeholder: '(aucune)', oninput: e => { const n = e.target.value.trim(); im.style.visibility = n ? '' : 'hidden'; if (n) im.src = src(n); maj(n); }}));
}
/* une couleur, ou vide = choisie par le jeu (auto : ce que ça donne) */
function champCouleurAuto(v, auto, maj) {
  const c = el('input', {type: 'color', value: v || '#ffffff', disabled: !v || null, oninput: e => maj(e.target.value)});
  const k = el('input', {type: 'checkbox', checked: !v || null, onchange: () => { c.disabled = k.checked; maj(k.checked ? '' : c.value); }});
  return el('span', {class: 'f-paire'}, c, el('label', {}, k, ' ' + auto));
}

/* un champ : parent[cle] */
function champ(parent, cle, ctx, profondeur) {
  const v = parent[cle], i = infoChamp(cle, ctx), ref = i.ref || REFS[cle];
  const maj = nv => { parent[cle] = nv; ctx.change(); };
  if (typeof v === 'boolean') return caseOuiNon(v, maj);
  if (i.choix && (v === null || typeof v !== 'object')) return champChoix(v, i.choix, maj);
  if (typeof v === 'number') {
    if (OUI_NON_NOMBRE.includes(cle) && (v === 0 || v === 1)) return caseOuiNon(v, x => maj(x ? 1 : 0));
    return champNombre(v, i, maj);
  }
  if (typeof v === 'string' && i.texture) return champTexture(v, maj);
  if (typeof v === 'string' && i.auto) return champCouleurAuto(v, i.auto, maj);
  if (typeof v === 'string' || v === null) {
    if (typeof v === 'string' && /^#[0-9a-fA-F]{6}$/.test(v)) {
      const t = el('input', {type: 'text', value: v, style: 'width:7em'});
      const c = el('input', {type: 'color', value: v, oninput: e => { t.value = e.target.value; maj(e.target.value); }});
      t.oninput = () => { if (/^#[0-9a-fA-F]{6}$/.test(t.value)) { c.value = t.value; maj(t.value); } };
      return el('span', {class: 'f-paire'}, c, t);
    }
    if (i.paires) return champPaires(v, i.paires, maj);
    if (i.periode) return champPeriode(v, i.meteo, maj);
    if (typeof v === 'string' && (v.length > 70 || v.includes('\n') || cle === 'description')) return el('textarea', {rows: Math.min(8, 2 + Math.floor(v.length / 90)), oninput: e => maj(e.target.value)}, v);
    return el('input', {type: 'text', value: v == null ? '' : v, list: ref, placeholder: v === null ? '(rien)' : '', oninput: e => maj(e.target.value === '' && v === null ? null : e.target.value)});
  }
  if (Array.isArray(v) && i.couleurs) return champCouleurs(v, ctx);
  if (Array.isArray(v)) {
    const prims = v.every(x => x === null || typeof x !== 'object');
    if (prims && v.length && v.every(x => typeof x === 'number'))
      return el('span', {class: 'f-nombre'}, el('input', {type: 'text', value: v.join(', '), title: 'des nombres séparés par des virgules', style: 'max-width:20em',
        oninput: e => maj(e.target.value.split(',').map(x => parseFloat(x)).filter(x => !isNaN(x)))}), i.u ? el('span', {class: 'f-unite'}, i.u) : null);
    if (prims && ref) return champPuces(v, ref, ctx);
    if (prims && (v.length || typeof cle !== 'number')) {
      const lignes = v.length || 2;
      return el('textarea', {rows: Math.min(8, Math.max(2, lignes + 1)), title: 'un élément par ligne', style: /^[.,#=~a-z0-9]+$/i.test(v[0] || '') && (v[0] || '').length > 8 ? 'font-family:monospace' : '',
        oninput: e => maj(e.target.value.split('\n').filter((x, i, a) => x !== '' || i < a.length - 1))}, v.join('\n'));
    }
    return liste(v, ctx, profondeur);
  }
  if (v && typeof v === 'object') return (i.dico || !Object.keys(v).length) ? dico(v, cle, ctx, profondeur) : objet(v, ctx, profondeur + 1);
  return el('span', {class: 'aide'}, String(v));
}

/* un objet : une ligne par clé (les clés « _… » sont des explications). À la racine, le JSON brut est rangé sous « Avancé ». */
function objet(o, ctx, profondeur, sansCadre) {
  const z = el('div', {class: profondeur && !sansCadre ? 'f-bloc' : ''});
  for (const k of Object.keys(o)) {
    if (k.startsWith('_')) { if (typeof o[k] === 'string') z.append(el('div', {class: 'f-aide'}, o[k])); continue; }
    if (infoChamp(k, ctx).cache || (ctx.cacher && ctx.cacher.includes(k) && !profondeur)) continue;
    z.append(el('div', {class: 'f-ligne'}, el('label', {title: 'clé : ' + k}, joli(k, ctx)), el('div', {class: 'f-val'}, champ(o, k, ctx, profondeur || 0), (infoChamp(k, ctx).paires || infoChamp(k, ctx).periode) && typeof o[k] !== 'string' ? null : aideChamp(k, ctx))));
  }
  if (!profondeur && ctx.json !== false) z.append(avance(o, ctx));
  return z;
}
/* « Avancé » : tout le bloc en texte JSON, pour coller une autre version ou ajouter un champ que le formulaire ne connaît pas */
function avance(o, ctx) {
  const ta = el('textarea', {rows: 10, style: 'font-family:monospace;font-size:.85em'}), err = el('p', {class: 'err'});
  const d = el('details', {class: 'f-avance', ontoggle: () => { if (d.open) ta.value = JSON.stringify(o, null, 1); }},
    el('summary', {}, 'Avancé : modifier en texte (JSON)'),
    el('p', {class: 'aide'}, 'Pour les connaisseurs : on peut coller une autre version, ou ajouter un réglage que le formulaire ne montre pas encore.'), ta, err,
    el('button', {class: 'b gris petit', onclick: () => {
      try { const n = JSON.parse(ta.value); if (!n || typeof n !== 'object' || Array.isArray(n)) throw new Error('il faut un objet { … }');
        for (const k of Object.keys(o)) delete o[k]; Object.assign(o, n); ctx.change(); ctx.redessiner(); }
      catch (e) { err.textContent = 'Texte pas valide : ' + e.message; } }}, 'Appliquer'));
  return d;
}

/* une liste d'objets : chaque élément se déplie ; ↑ ⧉ ✕ et « + Ajouter » (copie vide du dernier) */
function liste(l, ctx, profondeur) {
  const z = el('div', {class: 'f-tab'}), ouverts = new Set(l.length <= 3 ? l.map((_, i) => i) : []);
  const valeur = (k, w) => typeof w === 'boolean' ? (w ? 'oui' : 'non') : infoChamp(k, ctx).choix ? ((infoChamp(k, ctx).choix.find(c => String(c[0]) === String(w)) || [0, w])[1]) : String(w).slice(0, 24);
  const dessiner = () => {
    z.innerHTML = '';
    l.forEach((x, i) => {
      const corps = el('div', {class: 'f-corps'});
      const tete = el('div', {style: 'cursor:pointer', onclick: () => { ouverts.has(i) ? ouverts.delete(i) : ouverts.add(i); dessiner(); }},
        (ouverts.has(i) ? '▾ ' : '▸ '), el('b', {}, resume(x, i)), x && typeof x === 'object' && !Array.isArray(x) ? el('span', {class: 'aide'}, '  ' +
          Object.entries(x).filter(([k, w]) => typeof w !== 'object' && w !== '' && !['nom', 'titre', 'id', 'animone'].includes(k) && !infoChamp(k, ctx).cache).slice(0, 4)
            .map(([k, w]) => joli(k, ctx).toLowerCase() + ' ' + valeur(k, w)).join(' · ')) : '');
      corps.append(tete);
      if (ouverts.has(i)) corps.append(Array.isArray(x) ? champ(l, i, ctx, profondeur) : objet(x, ctx, profondeur + 1));
      z.append(el('div', {class: 'f-tab-el'}, corps,
        el('button', {class: 'b gris petit', title: 'Monter', onclick: () => { if (i) { [l[i - 1], l[i]] = [l[i], l[i - 1]]; ctx.change(); dessiner(); } }}, '↑'),
        el('button', {class: 'b gris petit', title: 'Dupliquer', onclick: () => { l.splice(i + 1, 0, copie(x)); ctx.change(); dessiner(); }}, '⧉'),
        el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { if (confirm('Enlever « ' + resume(x, i) + ' » ?')) { l.splice(i, 1); ctx.change(); dessiner(); } }}, '✕')));
    });
    z.append(el('button', {class: 'b gris petit', onclick: () => { l.push(l.length ? vide(l[l.length - 1]) : {}); ouverts.add(l.length - 1); ctx.change(); dessiner(); }}, '+ Ajouter'));
  };
  dessiner();
  return z;
}

/* une page « une liste à gauche, la fiche à droite » pour un tableau d'éléments d'un fichier
   def : {titre, fichier, liste (chemin dans le fichier, '' = le fichier est la liste), aide, cle ('id'), resume(x), cacher} */
async function pageListe(z, def) {
  const f = await ouvrir(def.fichier);
  const racine = () => def.liste ? def.liste.split('.').reduce((o, k) => o[k], f.donnees) : f.donnees;
  let sel = 0, filtre = '';
  const ctx = {change: () => { changer(def.fichier); dessinerListe(); }, redessiner: () => dessinerFiche(), cacher: def.cacher};
  const zl = el('div', {class: 'liste'}), zf = el('div', {class: 'carte'});
  const cherche = el('input', {type: 'search', placeholder: 'Chercher…', oninput: e => { filtre = e.target.value.toLowerCase(); dessinerListe(); }});
  const cle = def.cle || 'id';
  { const h = decodeURIComponent(location.hash.split('/')[1] || ''), i = h ? racine().findIndex(x => String(x[cle]) === h) : -1; if (i >= 0) sel = i; }   // #onglet/<id> (recherche Ctrl+K)
  function dessinerListe() {
    const l = racine(); zl.innerHTML = '';
    l.forEach((x, i) => {
      const t = (def.resume ? def.resume(x, i) : resume(x, i));
      if (filtre && !(t + ' ' + (x[cle] || '')).toLowerCase().includes(filtre)) return;
      zl.append(el('div', {class: 'el' + (i === sel ? ' sel' : ''), onclick: () => { sel = i; dessinerListe(); dessinerFiche(); }},
        def.pastille ? def.pastille(x) : null, t, el('span', {class: 'leg'}, x[cle] && x[cle] !== t ? x[cle] : '')));
    });
  }
  function dessinerFiche() {
    const l = racine(), x = l[sel]; zf.innerHTML = '';
    if (!x) { zf.append(el('p', {class: 'aide'}, 'Rien de choisi.')); return; }
    zf.append(el('h2', {}, def.resume ? def.resume(x, sel) : resume(x, sel)));
    if (def.avant) def.avant(x, zf, ctx);
    zf.append(objet(x, ctx, 0));
  }
  const nouveau = () => {
    const l = racine(), n = l.length ? vide(l[sel] || l[0]) : {};
    if (cle in n || !l.length) { const id = prompt('Identifiant du nouvel élément (lettres sans accent, chiffres, tirets) :'); if (!id) return;
      if (l.some(x => x[cle] === versId(id))) { dire('Cet identifiant existe déjà.', false); return; } n[cle] = versId(id); if ('nom' in n || !l.length) n.nom = id; }
    l.push(n); sel = l.length - 1; changer(def.fichier); dessinerListe(); dessinerFiche();
  };
  avantEnregistrer = () => { const ids = racine().map(x => x[cle]).filter(Boolean); const d = ids.find((x, i) => ids.indexOf(x) !== i); return d ? 'Deux éléments ont le même identifiant : ' + d : (def.verifier ? def.verifier(f.donnees) : ''); };
  z.append(el('h2', {class: 'titre'}, def.titre), def.aide ? el('p', {class: 'aide'}, def.aide) : '',
    el('div', {class: 'double'},
      el('div', {}, el('div', {class: 'outils'}, cherche), zl, el('div', {class: 'outils'},
        el('button', {class: 'b petit', onclick: nouveau}, '+ Nouveau'),
        el('button', {class: 'b gris petit', onclick: () => { const l = racine(); if (!l[sel]) return; const c = copie(l[sel]); if (cle in c) c[cle] = c[cle] + '-copie'; l.splice(sel + 1, 0, c); sel++; changer(def.fichier); dessinerListe(); dessinerFiche(); }}, 'Dupliquer'),
        el('button', {class: 'b gris petit', onclick: () => { const l = racine(); if (!l[sel] || !confirm('Supprimer « ' + resume(l[sel], sel) + ' » ?')) return; l.splice(sel, 1); sel = Math.max(0, sel - 1); changer(def.fichier); dessinerListe(); dessinerFiche(); }}, 'Supprimer'),
        el('button', {class: 'b gris petit', onclick: () => fenetreVersions(def.fichier, () => onglet(ongletCourant))}, 'Versions'))),
      zf));
  if (def.autres !== false) {      // les autres réglages du fichier (hors de la liste)
    const reste = Object.keys(f.donnees || {}).filter(k => !Array.isArray(f.donnees) && k !== (def.liste || '').split('.')[0] && !k.startsWith('_'));
    if (reste.length) { const o = {}; reste.forEach(k => { o[k] = f.donnees[k]; });
      const ctx2 = {change: () => { reste.forEach(k => { f.donnees[k] = o[k]; }); changer(def.fichier); }, redessiner: () => onglet(ongletCourant), json: false};
      z.append(el('div', {class: 'carte'}, el('h2', {}, 'Les autres réglages de ' + def.fichier), objet(o, ctx2, 0))); }
  }
  dessinerListe(); dessinerFiche();
}

/* une page « tout le fichier en un formulaire » */
async function pageFichier(z, def) {
  const f = await ouvrir(def.fichier);
  const zf = el('div', {class: 'carte'});
  const ctx = {champs: def.champs, change: () => { changer(def.fichier); if (def.change) def.change(f.donnees); }, redessiner: () => { zf.innerHTML = ''; zf.append(Array.isArray(f.donnees) ? liste(f.donnees, ctx, 0) : objet(f.donnees, ctx, 0)); }};
  z.append(el('h2', {class: 'titre'}, def.titre), def.aide ? el('p', {class: 'aide'}, def.aide) : '',
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => fenetreVersions(def.fichier, () => onglet(ongletCourant))}, 'Versions')), zf);
  ctx.redessiner();
}
