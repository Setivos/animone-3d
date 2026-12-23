/* fiches_duel.js : la page « Duel d'Animones » reprise de l'atelier d'Animone 2D (duel.js) : règles, boosters, éditions de cartes (et la fabrique
   d'éditions à thème), joueurs de cartes des villes (duel.json, voir fiches.js) */
'use strict';
(() => {
const {D, page, val, num, appel, charger} = D2;

const DUEL_TYPES = ['douceur', 'feuille', 'flamme', 'onde', 'brise', 'caillou', 'etincelle', 'metal', 'ombre', 'givre', 'lumiere'];
const DUEL_CAPS = {'': '(aucune)', 'premier-coup': 'Premier coup', 'bouclier': 'Bouclier', 'regeneration': 'Régénération', 'piquant': 'Piquant', 'intimidant': 'Intimidant',
  croissance: 'Croissance (+1/+1 par tour)', fureur: 'Fureur (+3 attaque à mi-PV)', plongee: 'Plongée (sous l\'eau)', batterie: 'Batterie (énergie gardée)', harmonie: 'Harmonie (+1 par Animone)', maree: 'Marée (plus fort quand la marée porte son type)'};
const DUEL_POUVOIRS = {'': '(pas de pouvoir)', meneur: 'Meneur', gardien: 'Gardien', guerisseur: 'Guérisseur', source: 'Source', sage: 'Sage'};
const DUEL_ATT_EFFETS = {'': '(sans effet)', brulure: 'Brûlure', poison: 'Poison', sommeil: 'Sommeil', draine: 'Draine', soin: 'Soin', affaiblir: 'Affaiblit', renfort: 'Renfort', double: '2 cibles', percer: 'Perce'};
const DUEL_TALENT_CAP = {vif: 'premier-coup', robuste: 'bouclier', immunite: 'bouclier', regeneration: 'regeneration', guerison: 'regeneration', piquant: 'piquant', intimidant: 'intimidant'};
const DUEL_SORTES = {sort: '✨ Action', objet: '🎒 Objet', piege: '🪤 Piège', terrain: '⛰️ Terrain', meteo: '⛈️ Météo'};
/* les effets possibles de chaque sorte de carte (source/duel.h : CE_*) */
const DUEL_EFFETS = {
  sort: {soin: 'Soigne le joueur', degats: "Dégâts à l'Animone adverse choisie", 'degats-tous': 'Dégâts à toutes les Animones adverses',
         'soin-animones': 'Soigne mes Animones', pioche: 'Piocher des cartes', attaque: '+ attaque à mes Animones', bouclier: 'Bouclier à mes Animones',
         echange: 'Une de mes Animones revient en main', capture: "Vole une Animone adverse (PV ≤ valeur)",
         endormir: "Endort une Animone adverse (tours)", empoisonner: 'Empoisonne une Animone adverse', 'bruler-tous': 'Brûle les Animones adverses (tours)',
         grandir: '+ attaque et + PV à mes Animones', energie: "+ énergie",
         guerir: 'Guérit et soigne mes Animones', 'voler-energie': "Prend de l'énergie à l'adversaire", dissiper: 'Enlève la météo et le terrain adverse (valeur 2 : et le piège)'},
  objet: {pv: '+ PV', attaque: '+ attaque', cape: 'Esquive la prochaine attaque', plume: 'Peut attaquer tout de suite', couronne: '+ attaque et + PV', epines: "L'attaquant perd (valeur) PV", regenere: '+ PV à chaque tour', lanterne: "+ énergie à chaque tour", doudou: 'K.O. : piocher des cartes'},
  piege: {filet: 'Bloque la prochaine attaque', contre: "L'attaquant perd (valeur) PV", embuscade: "La prochaine Animone posée perd (valeur) PV", miroir: "L'attaque revient sur l'attaquant",
          tourbillon: "La prochaine Animone posée retourne en main", berceuse: "L'attaquant s'endort (tours)", voleur: "L'adversaire pose une Animone : il perd de l'énergie, tu la gagnes"},
  terrain: {terrain: '+ attaque aux Animones du type', 'terrain-soin': 'Soigne les Animones du type à chaque tour', 'terrain-abri': 'Les Animones du type subissent moins de dégâts',
            'terrain-source': "+ énergie par tour avec une Animone du type"},
  meteo: {meteo: '+ attaque à un type, -1 à un autre (les deux joueurs)', 'meteo-soin': 'Soigne toutes les Animones à chaque tour (les deux joueurs)',
          'meteo-tempete': 'À chaque tour, tous perdent des PV sauf le type', 'meteo-energie': '+ énergie par tour pour les deux joueurs'}};
const DUEL_RARETES = {commune: 'Commune', rare: 'Rare', legendaire: 'Légendaire'};

/* une carte Animone calculée d'après la fiche de la créature (comme tools/gen_cartes_duel.py) */
function duelCarteAnimone(c, cout, rarete) {
  const s = c.stats || {}, atq = s.atq || 40, pv = s.pv || 40, def = s.def || 40;
  const cap = DUEL_TALENT_CAP[c.talent || ''] || '';
  const budget = 3 * cout + 1 - (cap ? 1 : 0);
  const a = Math.max(1, Math.min(budget - 1, Math.round(budget * atq / (atq + (pv + def) / 2))));
  const o = {id: c.id, sorte: 'animone', espece: c.id, type: (c.types || [])[0] || 'douceur', cout, attaque: a, pv: budget - a, rarete};
  if (cap) o.capacite = cap;
  return o;
}
function duelForce(c) { const s = c.stats || {}; return (s.pv || 40) + (s.atq || 40) + (s.def || 40) + (s.vit || 40); }
/* ---------------------------------------------------------------- les éditions à thème (comme tools/gen_cartes_duel.py --editions)
   Des Animones sans carte (d'abord ceux des types du thème, familles d'abord), une mécanique (une capacité donnée à 2 Animones sur 5,
   ou des cartes Météo), 1 ou 2 attaques par carte tirées des vraies attaques de l'Animone, et des actions, objets, pièges et terrains. */
const DUEL_EFFET_JEU = {brulure: 'brulure', poison: 'poison', sommeil: 'sommeil', para: 'sommeil', draine: 'draine', soin: 'soin',
  'atq-': 'affaiblir', 'def-': 'affaiblir', 'vit-': 'affaiblir', 'atq+': 'renfort', 'def+': 'renfort', 'vit+': 'renfort'};
const DUEL_EFFET_POINTS = {brulure: 1, poison: 2, sommeil: 2, draine: 1, soin: 1, affaiblir: 1, renfort: 1, double: 2, percer: 1, '': 0};
const DUEL_EFFET_VALEUR = {brulure: 2, poison: 1, sommeil: 1, draine: 2, soin: 2, affaiblir: 1, renfort: 1, double: 1, percer: 1};
const DUEL_TALENT_POUVOIR = {guerison: 'guerisseur', regeneration: 'guerisseur', robuste: 'gardien', immunite: 'gardien',
  courage: 'meneur', intimidant: 'meneur', chanceux: 'sage', ramasseur: 'sage'};
/* le prix d'une capacité d'édition (en points d'attaque, puis de PV ; négatif : des PV en plus), réglé avec les simulations */
const DUEL_PRIX_CAP = {croissance: 0, fureur: -1, plongee: 2, batterie: 1, harmonie: -1};
const DUEL_MECAS = {'': '(aucune : évolutions, objets, pièges et terrains)', meteo: 'Météo (cartes qui renforcent un type et en affaiblissent un autre)',
  croissance: 'Croissance', fureur: 'Fureur', plongee: 'Plongée', batterie: 'Batterie', harmonie: 'Harmonie'};
const DUEL_MECA_TEXTE = {'': 'Évolutions, objets, pièges et terrains.',
  meteo: 'Météo : une carte qui change le temps pour les deux joueurs (un seul temps à la fois). Elle renforce un type et en affaiblit un autre.',
  croissance: "Croissance : au début de chacun de tes tours, l'Animone gagne +1 attaque et +1 PV (3 fois au plus).",
  fureur: "Fureur : l'Animone a +3 attaque tant qu'il lui reste la moitié de ses PV ou moins.",
  plongee: "Plongée : tant qu'elle n'a pas attaqué, l'Animone est sous l'eau. On ne peut ni la viser ni l'attaquer.",
  batterie: "Batterie : à la fin de ton tour, si tu as gardé de l'énergie, l'Animone gagne +1 attaque et +1 PV (3 fois au plus).",
  harmonie: "Harmonie : l'Animone a +1 attaque pour chaque autre Animone sur ton tapis."};
const DUEL_NOM_TYPE = {douceur: 'Douceur', feuille: 'Feuille', flamme: 'Flamme', onde: 'Onde', brise: 'Brise', caillou: 'Caillou', etincelle: 'Étincelle', metal: 'Métal', ombre: 'Ombre', givre: 'Givre', lumiere: 'Lumière'};
const DUEL_COUL_TYPE = {douceur: '#e85d9a', feuille: '#3f9a52', flamme: '#e0612f', onde: '#2f6fb0', brise: '#6bc8ff', caillou: '#b06a3a', etincelle: '#e0a92a', metal: '#8a97a8', ombre: '#6a5acd', givre: '#8fd8f0', lumiere: '#ffe27a'};
const DUEL_FAIBLE = {douceur: 'ombre', feuille: 'flamme', flamme: 'onde', onde: 'etincelle', brise: 'caillou', caillou: 'feuille', etincelle: 'caillou', metal: 'flamme', ombre: 'douceur', givre: 'flamme', lumiere: 'ombre'};
const DUEL_TERRAINS = {douceur: ['Jardin sucré', 'Salon de thé'], feuille: ['Forêt profonde', 'Clairière'], flamme: ['Cratère', 'Four à pain'], onde: ['Récif', 'Cascade'],
  brise: ['Plateau venteux', 'Nuages'], caillou: ['Canyon', 'Grotte'], etincelle: ['Centrale', 'Pic foudroyé'], metal: ['Atelier', 'Mine de fer'], ombre: ['Manoir', 'Bois noir'],
  givre: ['Lac gelé', 'Village de neige'], lumiere: ['Phare', 'Serre dorée']};
const DUEL_METEOS = {douceur: 'Arc-en-ciel', feuille: 'Grand soleil', flamme: 'Canicule', onde: 'Pluie battante', brise: 'Grand vent', caillou: 'Tempête de sable',
  etincelle: 'Orage', metal: 'Grêle', ombre: 'Nuit noire', givre: 'Neige douce', lumiere: 'Aurore'};
/* les autres cartes : [sorte, effet, coût, valeur, rareté, noms possibles, texte] (le texte : # = la valeur) */
const DUEL_MODELES = [
  ['sort', 'soin', 1, 4, 'commune', ['Baie dorée', 'Tisane', 'Pique-nique'], 'Tu regagnes # PV.'],
  ['sort', 'degats', 2, 3, 'commune', ['Coup franc', 'Jet de pierre', 'Étincelle vive'], "# dégâts à l'Animone adverse de ton choix (sinon à l'adversaire)."],
  ['sort', 'degats', 5, 6, 'rare', ['Coup de maître', 'Grand final', 'Frappe ultime'], "# dégâts à l'Animone adverse de ton choix (sinon à l'adversaire)."],
  ['sort', 'degats-tous', 3, 1, 'commune', ['Rafale', 'Averse', 'Pluie de graines'], '# dégât à toutes les Animones adverses.'],
  ['sort', 'pioche', 2, 2, 'commune', ['Carte au trésor', 'Longue-vue', 'Bonne idée'], 'Tu pioches # cartes.'],
  ['sort', 'soin-animones', 2, 3, 'commune', ['Source claire', 'Goûter', 'Câlin'], 'Tes Animones regagnent # PV.'],
  ['sort', 'attaque', 3, 1, 'commune', ['Cri de guerre', 'Hymne', 'Encouragements'], '+# attaque à toutes tes Animones.'],
  ['sort', 'endormir', 2, 1, 'commune', ['Berceuse', 'Poudre de rêve', 'Chant du soir'], "Une Animone adverse s'endort : elle n'attaque pas à son prochain tour."],
  ['sort', 'bouclier', 2, 1, 'rare', ['Mur de vent', 'Bulle', 'Rempart'], 'Tes Animones esquivent la prochaine attaque.'],
  ['sort', 'capture', 4, 3, 'rare', ['Grand filet', 'Appât', 'Piège à miel'], 'Vole une Animone adverse qui a # PV ou moins.'],
  ['sort', 'energie', 0, 1, 'rare', ['Pile', 'Lanterne', 'Graine d\'énergie'], 'Tu gagnes # énergie.'],
  ['sort', 'grandir', 6, 3, 'legendaire', ['Vœu d\'étoile', 'Grand réveil', 'Âge d\'or'], 'Tes Animones gagnent +# attaque et +# PV.'],
  ['objet', 'pv', 1, 3, 'commune', ['Écharpe', 'Bandeau', 'Gilet'], '+# PV à l\'Animone qui le porte.'],
  ['objet', 'attaque', 2, 2, 'commune', ['Griffes d\'acier', 'Corne', 'Gants'], '+# attaque à l\'Animone qui les porte.'],
  ['objet', 'cape', 2, 1, 'commune', ['Cape de brume', 'Voile', 'Masque'], "L'Animone esquive la prochaine attaque."],
  ['objet', 'plume', 1, 1, 'commune', ['Bottes de vent', 'Plume vive', 'Sifflet'], "L'Animone peut attaquer tout de suite."],
  ['objet', 'pv', 3, 5, 'rare', ['Armure', 'Bouclier rond', 'Grosse carapace'], '+# PV à l\'Animone qui la porte.'],
  ['objet', 'couronne', 4, 2, 'legendaire', ['Diadème', 'Médaille d\'or', 'Sceptre'], '+# attaque et +# PV à l\'Animone qui le porte.'],
  ['piege', 'filet', 2, 1, 'commune', ['Lianes', 'Toile', 'Trappe'], "Bloque la prochaine attaque de l'adversaire."],
  ['piege', 'contre', 2, 3, 'commune', ['Ronces', 'Épines', 'Riposte'], 'La prochaine Animone qui attaque perd # PV.'],
  ['piege', 'embuscade', 1, 2, 'commune', ['Guet-apens', 'Chausse-trappe', 'Caillou glissant'], 'La prochaine Animone que pose l\'adversaire perd # PV.'],
  ['piege', 'miroir', 3, 1, 'rare', ['Miroir d\'eau', 'Écho', 'Reflet'], "La prochaine attaque adverse se retourne contre l'attaquant."],
  ['piege', 'tourbillon', 2, 1, 'rare', ['Tourbillon', 'Courant', 'Toupie'], "La prochaine Animone que pose l'adversaire retourne dans sa main."]];

function duelHachage(t) { let h = 0; for (const ch of t) h = (h * 31 + ch.codePointAt(0)) % 1000003; return h; }

/* les attaques (1 ou 2) et le pouvoir d'une carte Animone, d'après la fiche c de la créature (comme attaques_carte en Python) */
function duelAttaquesCarte(c, carte) {
  const parId = {}; for (const a of D.attaques || []) parId[a.id] = a;
  const liste = (c.attaques || []).filter(x => parId[x.id]).map(x => [x.niveau || 1, parId[x.id]]);
  const frappes = liste.filter(a => (a[1].puissance || 0) > 0).sort((a, b) => a[0] - b[0] || (a[1].puissance || 0) - (b[1].puissance || 0));
  const base = frappes.length ? frappes[0][1] : liste.length ? liste[0][1] : {nom: 'Charge'};
  const out = [{nom: base.nom.slice(0, 22), cout: 0, degats: 0}], rar = carte.rarete, h = duelHachage(carte.id);
  const pouvoir = rar === 'legendaire' || (rar === 'rare' && h % 4 === 0);
  if (rar === 'legendaire' || (rar === 'rare' && !pouvoir)) {
    const autres = liste.filter(a => a[1] !== base && ((a[1].puissance || 0) > 0 || DUEL_EFFET_JEU[a[1].effet]));
    const avecEffet = autres.filter(a => DUEL_EFFET_JEU[a[1].effet]);
    const cle = a => [!['affaiblir', 'renfort'].includes(DUEL_EFFET_JEU[a[1].effet]) ? 1 : 0, a[0], a[1].puissance || 0];
    const plusFort = (l, k) => l.reduce((m, a) => { const x = k(a), y = k(m); for (let i = 0; i < x.length; i++) if (x[i] !== y[i]) return x[i] > y[i] ? a : m; return m; });
    const sp = avecEffet.length && h % 3 ? plusFort(avecEffet, cle)[1] : autres.length ? plusFort(autres, a => [a[0], a[1].puissance || 0])[1]
      : {nom: 'Grande ' + base.nom.toLowerCase(), puissance: 90};
    let effet = DUEL_EFFET_JEU[sp.effet || ''] || '';
    if (!effet) effet = ['vent', 'vague', 'etoiles'].includes(sp.anim) ? 'double' : ['griffes', 'rayon'].includes(sp.anim) ? 'percer' : '';
    const cout = carte.cout <= 2 ? 1 : carte.cout <= 4 ? 2 : 3;
    let points = cout + 1 - DUEL_EFFET_POINTS[effet];
    if (points < 0) { effet = ''; points = cout + 1; }
    const a2 = {nom: sp.nom.slice(0, 22), cout, degats: points};
    if (effet) { a2.effet = effet; a2.valeur = DUEL_EFFET_VALEUR[effet]; }
    out.push(a2);
  }
  carte.attaques = out;
  if (pouvoir) carte.pouvoir = DUEL_TALENT_POUVOIR[c.talent || ''] || (h % 2 ? 'source' : 'meneur'); else delete carte.pouvoir;
}

/* n Animones sans carte : ceux des types du thème d'abord (les familles, puis les seuls), puis les autres */
function duelChoisirTheme(deja, n, types) {
  const libres = D.creatures.filter(c => c.id && (c.types || []).length && !deja.has(c.id)).sort((a, b) => (a.numero || 999) - (b.numero || 999));
  const parId = {}; for (const c of libres) parId[c.id] = c;
  const evolueDe = {}; for (const c of libres) { const v = (c.evolution || {}).vers; if (parId[v] && !evolueDe[v]) evolueDe[v] = c.id; }
  const dansTheme = c => !types.length || types.includes(c.types[0]);
  const ordre = [...libres].sort((a, b) => (dansTheme(a) ? 0 : 1) - (dansTheme(b) ? 0 : 1) || (a.numero || 999) - (b.numero || 999));
  const pris = [], ids = new Set();
  for (const theme of [true, false]) {
    for (const c of ordre) {
      if (pris.length >= n) break;
      if (dansTheme(c) !== theme || ids.has(c.id) || evolueDe[c.id]) continue;
      const v = (c.evolution || {}).vers;
      if (parId[v] && evolueDe[v] === c.id && !ids.has(v) && pris.length + 2 <= n) { pris.push(c, parId[v]); ids.add(c.id); ids.add(v); }
    }
    for (const c of ordre) { if (pris.length >= n) break; if (dansTheme(c) === theme && !ids.has(c.id)) { pris.push(c); ids.add(c.id); } }
  }
  return {pris: pris.sort((a, b) => (a.numero || 999) - (b.numero || 999)), evolueDe};
}

/* coût et rareté selon la force dans l'extension ; une évolution coûte au moins 1 de plus que sa base, et 2 de moins posée dessus */
function duelCartesDe(pris, evolueDe) {
  const ids = new Set(pris.map(c => c.id));
  const rang = [...pris].sort((a, b) => duelForce(a) - duelForce(b)), m = rang.length, cout = {}, rar = {};
  rang.forEach((c, i) => {
    const q = i / Math.max(1, m - 1);
    cout[c.id] = q < 0.2 ? 1 : q < 0.45 ? 2 : q < 0.7 ? 3 : q < 0.88 ? 4 : 5;
    rar[c.id] = i >= m - Math.max(1, Math.floor(m / 10)) ? 'legendaire' : i >= m - Math.max(1, Math.floor(m * 35 / 100)) ? 'rare' : 'commune';
  });
  for (const c of pris) { const b = evolueDe[c.id]; if (ids.has(b) && cout[c.id] <= cout[b]) cout[c.id] = Math.min(5, cout[b] + 1); }
  return pris.map(c => {
    const o = duelCarteAnimone(c, cout[c.id], rar[c.id]), b = evolueDe[c.id];
    if (ids.has(b)) { o.evolueDe = b; o.coutEvo = Math.max(1, o.cout - 2); }
    return o; });
}

/* une nouvelle édition à thème : o = {id, nom, theme, types (1 à 3), meca, total (cartes), symbole, couleur} ; deja = les espèces qui ont une carte ; prises = les identifiants de cartes déjà pris */
function duelEditionTheme(o, deja, prises) {
  const {pris, evolueDe} = duelChoisirTheme(deja, o.total - Math.round(o.total * 0.4), o.types);
  const nbAutres = Math.min(Math.round(o.total * 0.4), Math.round(pris.length * 2 / 3));     // moins d'Animones libres : moins d'autres cartes aussi
  const cartes = duelCartesDe(pris, evolueDe), parId = {}; for (const c of pris) parId[c.id] = c;
  for (const carte of cartes) {
    if (DUEL_PRIX_CAP[o.meca] !== undefined && duelHachage(carte.id + o.id) % 5 < 2) {      // la mécanique : environ 2 Animones sur 5
      const prix = DUEL_PRIX_CAP[o.meca];
      for (let k = 0; k < (carte.capacite ? 0 : prix); k++) { if (carte.attaque > 1) carte.attaque--; else if (carte.pv > 1) carte.pv--; }
      if (prix < 0) carte.pv -= prix;
      carte.capacite = o.meca;
    }
    duelAttaquesCarte(parId[carte.espece], carte);
  }
  /* les autres cartes : d'abord la météo (si c'est la mécanique) et les terrains des types du thème, puis les modèles */
  const types = o.types.length ? o.types : DUEL_TYPES.slice(0, 3), h = duelHachage(o.id + o.nom), autres = [];
  const ajoute = (sorte, effet, cout, valeur, rarete, nom, texte, plus) => {
    const base = (sorte + '-' + o.id + '-' + nom).replace(/œ/g, 'oe').replace(/æ/g, 'ae').normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase().replace(/[^a-z0-9]+/g, '-').slice(0, 28).replace(/-+$/, '');
    let id = base, k = 2; while (prises.has(id)) id = base + '-' + k++;
    prises.add(id);
    autres.push(Object.assign({id, sorte, nom, cout, effet, valeur, rarete, texte}, plus || {})); };
  if (o.meca === 'meteo')
    for (const t of DUEL_TYPES.filter(t => types.includes(t)).concat(DUEL_TYPES.filter(t => !types.includes(t))).slice(0, Math.max(5, types.length))) {
      const fort = types.includes(t) && t === types[0], mal = DUEL_FAIBLE[t];
      ajoute('meteo', 'meteo', fort ? 2 : 1, fort ? 2 : 1, fort ? 'rare' : 'commune', DUEL_METEOS[t],
        `Météo : +${fort ? 2 : 1} attaque aux Animones ${DUEL_NOM_TYPE[t]}, -1 aux Animones ${DUEL_NOM_TYPE[mal]}.`, {type: t, malus: mal}); }
  for (const t of types) ajoute('terrain', 'terrain', 2, 1, 'commune', DUEL_TERRAINS[t][h % 2], `+1 attaque à tes Animones ${DUEL_NOM_TYPE[t]}.`, {type: t});
  for (let i = 0; autres.length < nbAutres; i++) {
    const [sorte, effet, cout, valeur, rarete, noms, texte] = DUEL_MODELES[(i * 7 + h) % DUEL_MODELES.length];
    if (i >= DUEL_MODELES.length * 3) break;
    const nom = noms[(h + Math.floor(i / DUEL_MODELES.length)) % noms.length];
    if (autres.some(a => a.nom === nom)) continue;
    ajoute(sorte, effet, cout, valeur, rarete, nom, texte.replaceAll('#', valeur));
  }
  return {id: o.id, nom: o.nom, symbole: o.symbole, couleur: o.couleur, theme: o.theme, mecanique: DUEL_MECA_TEXTE[o.meca] || '', cartes: cartes.concat(autres)};
}

page('duel', ['duel.json'], async () => {
  const du = copie(D.duel || {});
  du.regles = Object.assign({pv: 20, main: 4, deck: 20, copies: 2, energieTour: 2, energieMax: 7, posesParTour: 1, animonesMax: 12, decks: 5}, du.regles || {});
  du.booster = du.booster || {prix: 300, cartes: 5};
  du.boosters = Object.assign({standard: {prix: 300, cartes: 5}, elementaire: {prix: 450, cartes: 5}, premium: {prix: 800, cartes: 5}, brillante: 20, recompense: 50}, du.boosters || {});
  du.extensions = du.extensions || [];
  du.dresseurs = du.dresseurs || [];
  let ext = 0;
  const especes = {}; for (const c of D.creatures) especes[c.id] = c;
  const optCartes = v => D.cartes.map(k => `<option value="${k.id}"${v === k.id ? ' selected' : ''}>${esc(k.nom)}</option>`).join('');
  const opt = (o, v) => Object.entries(o).map(([k, n]) => `<option value="${k}"${v === k ? ' selected' : ''}>${esc(n)}</option>`).join('');
  const dessiner = () => {
    const e = du.extensions[ext];
    const avecCarte = new Set(du.extensions.flatMap(x => x.cartes.filter(c => (c.sorte || 'animone') === 'animone').map(c => c.espece)));
    $('page').innerHTML = `<div class="boite"><h2>Duel d'Animones : les règles</h2>
      <p class="aide">Le mini-jeu de cartes. Les joueurs reçoivent un premier deck de 20 cartes en parlant à un joueur de cartes (ou dans le menu Cartes),
        gagnent des cartes en battant les joueurs de cartes, en achetant des boosters en boutique, et la carte d'un Animone la première fois qu'ils l'attrapent.</p>
      <div class="barre">PV de départ <input id="d_pv" type="number" min="1" max="99" value="${du.regles.pv}" style="width:60px">
        Cartes en main au début <input id="d_main" type="number" min="1" max="8" value="${du.regles.main}" style="width:60px">
        Taille du deck <input id="d_deck" type="number" min="8" max="40" value="${du.regles.deck}" style="width:60px">
        Exemplaires max <input id="d_copies" type="number" min="1" max="4" value="${du.regles.copies}" style="width:60px">
        Animones max dans le deck <input id="d_animones" type="number" min="4" max="40" value="${du.regles.animonesMax}" style="width:60px">
        Decks enregistrés par joueur <input id="d_decks" type="number" min="1" max="10" value="${du.regles.decks}" style="width:60px"></div>
      <div class="barre">Énergie gagnée par tour <input id="d_gain" type="number" min="1" max="9" value="${du.regles.energieTour}" style="width:60px">
        (elle se garde d'un tour à l'autre) jusqu'à <input id="d_energie" type="number" min="1" max="9" value="${du.regles.energieMax}" style="width:60px">
        Animones posées par tour <input id="d_poses" type="number" min="1" max="3" value="${du.regles.posesParTour}" style="width:60px"></div>
      <div class="barre">Boosters (vendus dans toutes les boutiques, pour chaque édition) : ${[['standard', 'Standard'], ['elementaire', 'Élémentaire (un seul type)'], ['premium', 'Premium (3 rares au moins)']].map(([k, n], i) =>
          `<label class="case" style="white-space:nowrap;margin:0"><input id="d_ba${i}" type="checkbox"${du.boosters[k].actif !== false ? ' checked' : ''}> ${n}</label>
           <input id="d_bp${i}" type="number" min="0" value="${du.boosters[k].prix}" style="width:70px"> pièces`).join(', ')} ;
        <input id="d_bn" type="number" min="3" max="8" value="${du.boosters.standard.cartes}" style="width:50px"> cartes par booster.
        <span class="aide">(décoché : ce booster n'est plus vendu)</span></div>
      <div class="barre">Une carte brillante sur <input id="d_brille" type="number" min="2" value="${du.boosters.brillante}" style="width:60px">
        ; une édition complète dans le classeur rapporte <input id="d_recomp" type="number" min="0" value="${du.boosters.recompense}" style="width:60px"> pièces par carte (et une légendaire brillante).</div></div>
    <div class="boite"><h2>Les extensions</h2>
      <p class="aide">Chaque extension est un paquet de cartes (le premier pack en a 100). Une nouvelle extension prend des Animones qui n'ont pas encore de carte :
        leur coût, leur attaque et leurs PV viennent de leurs statistiques, leur capacité de leur talent. Tout reste modifiable ensuite.</p>
      <div class="barre"><select id="d_ext">${du.extensions.map((x, i) => `<option value="${i}"${i === ext ? ' selected' : ''}>${esc(x.nom)} (${x.cartes.length} cartes)${x.active === false ? ' — retirée' : ''}</option>`).join('')}</select>
        ${e ? `Nom <input id="d_enom" value="${esc(e.nom)}" style="width:240px"> Couleur <input id="d_ecoul" type="color" value="${esc(e.couleur || '#ffd23f')}" style="width:60px;padding:0">
          Symbole n° <input id="d_esymb" type="number" min="0" max="15" value="${e.symbole ?? ext}" style="width:50px">
          <label class="case" style="white-space:nowrap;margin:0"><input id="d_eactive" type="checkbox"${e.active !== false ? ' checked' : ''}> Active</label> <button class="petit danger" id="d_esuppr">Supprimer l'extension</button>` : ''}</div>
      ${e ? `<p class="aide">Active : ses boosters sont vendus et ses cartes se gagnent en duel. Décochée, l'édition est retirée :
        plus de boosters ni de récompenses, mais les joueurs gardent leurs cartes (et la voient encore dans leur classeur).</p>
        <div class="barre">Thème <input id="d_etheme" value="${esc(e.theme || '')}" style="width:420px" maxlength="95"></div>
        <div class="barre">Mécanique <input id="d_emeca" value="${esc(e.mecanique || '')}" style="width:620px" maxlength="210"></div>` : ''}
      ${e ? `<datalist id="d_especes">${D.creatures.map(c => `<option value="${c.id}">${esc(c.nom)}</option>`).join('')}</datalist>
        <table class="tableau"><tr><th></th><th>Carte</th><th>Type / effet</th><th>Coût</th><th>Attaque</th><th>PV</th><th>Capacité, pouvoir / valeur</th><th>Attaques (la 2e : spéciale)</th><th>Évolue de (coût)</th><th>Rareté</th><th></th></tr>
        ${e.cartes.map((c, i) => (c.sorte || 'animone') !== 'animone'
          ? `<tr data-k="${i}"><td><select class="k_sorte" style="min-width:120px">${opt(DUEL_SORTES, c.sorte)}</select></td><td><input class="k_nom" value="${esc(c.nom || '')}" style="width:150px"><br><input class="k_texte" value="${esc(c.texte || '')}" style="width:260px" placeholder="texte de la carte"></td>
             <td><select class="k_effet" style="min-width:230px">${opt(DUEL_EFFETS[c.sorte] || DUEL_EFFETS.sort, c.effet)}</select>
               ${c.sorte === 'terrain' || c.sorte === 'meteo' ? `<br><select class="k_type" style="min-width:110px">${DUEL_TYPES.map(t => `<option${c.type === t ? ' selected' : ''}>${t}</option>`).join('')}</select>` : ''}
               ${c.sorte === 'meteo' && c.effet === 'meteo' ? ` affaiblit <select class="k_malus" style="min-width:110px">${DUEL_TYPES.map(t => `<option${c.malus === t ? ' selected' : ''}>${t}</option>`).join('')}</select>` : ''}</td>
             <td><input class="k_cout" type="number" min="0" max="9" value="${c.cout}" style="width:50px"></td>
             <td></td><td></td><td><input class="k_val" type="number" min="1" max="20" value="${c.valeur || 1}" style="width:50px"></td><td></td><td></td>
             <td><select class="k_rar" style="min-width:110px">${opt(DUEL_RARETES, c.rarete)}</select></td><td><button class="danger k_suppr">×</button></td></tr>`
          : `<tr data-k="${i}"><td><img src="/animones2d/${esc(c.espece)}.png" style="height:40px" onerror="this.remove()"></td>
             <td>${esc((especes[c.espece] || {}).nom || c.espece)}</td>
             <td><select class="k_type" style="min-width:110px">${DUEL_TYPES.map(t => `<option${c.type === t ? ' selected' : ''}>${t}</option>`).join('')}</select></td>
             <td><input class="k_cout" type="number" min="0" max="9" value="${c.cout}" style="width:50px"></td>
             <td><input class="k_atq" type="number" min="0" max="30" value="${c.attaque}" style="width:50px"></td>
             <td><input class="k_pv" type="number" min="1" max="30" value="${c.pv}" style="width:50px"></td>
             <td><select class="k_cap" style="min-width:140px">${opt(DUEL_CAPS, c.capacite || '')}</select><br><select class="k_pouv" style="min-width:140px">${opt(DUEL_POUVOIRS, c.pouvoir || '')}</select></td>
             <td style="white-space:nowrap">${[0, 1].map(k => { const a = (c.attaques || [])[k] || {};
               return `<input class="k_an${k}" value="${esc(a.nom || '')}" placeholder="${k ? '(pas de 2e attaque)' : 'Attaque'}" style="width:120px">${k ? ` coût <input class="k_ac1" type="number" min="1" max="3" value="${a.cout || 1}" style="width:40px">
                 +<input class="k_ad1" type="number" min="0" max="9" value="${a.degats || 0}" style="width:40px"> dégâts <select class="k_ae1">${opt(DUEL_ATT_EFFETS, a.effet || '')}</select>
                 <input class="k_av1" type="number" min="1" max="9" value="${a.valeur || 1}" style="width:40px">` : ''}`; }).join('<br>')}</td>
             <td><input class="k_evo" list="d_especes" value="${esc(c.evolueDe || '')}" style="width:110px" placeholder="(aucune)">
               <input class="k_cevo" type="number" min="0" max="9" value="${c.coutEvo ?? ''}" style="width:45px"></td>
             <td><select class="k_rar" style="min-width:110px">${opt(DUEL_RARETES, c.rarete)}</select></td><td><button class="danger k_suppr">×</button></td></tr>`).join('')}</table>
        <div class="barre"><select id="d_esp">${D.creatures.filter(c => !avecCarte.has(c.id)).map(c => `<option value="${c.id}">${esc(c.nom)}</option>`).join('')}</select>
          <button class="petit" id="d_ajA">+ Carte de cet Animone</button> <button class="petit" id="d_ajS">+ Une action, un objet, un piège ou un terrain</button></div>` : ''}</div>
    <div class="boite"><h2>Fabriquer une nouvelle édition</h2>
      <p class="aide">L'atelier prend des Animones qui n'ont pas encore de carte (d'abord ceux des types choisis, et leurs évolutions),
        calcule leurs cartes et leurs attaques, donne la mécanique à environ 2 Animones sur 5 et ajoute des actions, objets, pièges, terrains
        (et météos) : 40 % des cartes. Tout reste modifiable ensuite ; rien n'est enregistré avant « Enregistrer ».
        ${D.creatures.filter(c => !avecCarte.has(c.id)).length} Animones n'ont pas encore de carte. 16 éditions et 900 cartes au plus.</p>
      <div class="barre">Nom <input id="n_nom" value="Édition ${du.extensions.length + 1}" style="width:220px" maxlength="38">
        Thème <input id="n_theme" placeholder="Une phrase : l'histoire de l'édition" style="width:360px" maxlength="95"></div>
      <div class="barre">Types mis en avant (1 à 3) : ${DUEL_TYPES.map(t => `<label class="case" style="white-space:nowrap;margin:0"><input type="checkbox" class="n_type" value="${t}"> ${DUEL_NOM_TYPE[t]}</label>`).join(' ')}</div>
      <div class="barre">Mécanique <select id="n_meca" style="width:auto">${opt(DUEL_MECAS, 'croissance')}</select>
        Cartes <input id="n_total" type="number" min="20" max="100" value="60" style="width:60px">
        <button class="petit" id="d_nouv">✨ Fabriquer l'édition</button></div></div>
    <div class="boite"><h2>Les joueurs de cartes</h2>
      <p class="aide">Ils sont ajoutés aux cartes du monde par le jeu (leur apparence : onglet <a href="#habitants">Habitants</a>). Sans position (x, y vides), le jeu leur trouve une place libre près des habitants.
        Niveau 1 à 5 : la force de leur deck. Un champion donne une carte légendaire la première fois qu'on le bat.</p>
      <table class="tableau"><tr><th>Carte du monde</th><th>Nom</th><th>Niveau</th><th>Champion</th><th>Pièces</th><th>Ce qu'il dit</th><th>x</th><th>y</th><th></th></tr>
      ${du.dresseurs.map((d, i) => `<tr data-d="${i}"><td><select class="r_carte">${optCartes(d.carte)}</select></td><td><input class="r_nom" value="${esc(d.nom)}" style="width:150px"></td>
        <td><input class="r_niv" type="number" min="1" max="5" value="${d.niveau || 1}" style="width:50px"></td><td><input class="r_champ" type="checkbox"${d.champion ? ' checked' : ''}></td>
        <td><input class="r_argent" type="number" min="0" value="${d.argent ?? 60}" style="width:70px"></td><td><input class="r_texte" value="${esc(d.texte || '')}" style="width:280px"></td>
        <td><input class="r_x" value="${d.x ?? ''}" style="width:40px"></td><td><input class="r_y" value="${d.y ?? ''}" style="width:40px"></td><td><button class="danger r_suppr">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button class="petit" id="r_ajout">+ Un joueur de cartes</button></div></div>
    <div class="barre"><button class="rose" id="d_ok">Enregistrer</button></div>`;
    $('d_ext').onchange = () => { lire(); ext = +val('d_ext'); dessiner(); };
    $('d_nouv').onclick = () => {
      lire();
      if (du.extensions.length >= 16) { dire("16 éditions au plus : retire d'abord une édition dont tu ne veux plus.", false); return; }
      const types = [...document.querySelectorAll('.n_type:checked')].map(x => x.value);
      if (types.length > 3) { dire('Choisis 3 types au plus.', false); return; }
      const nom = val('n_nom').trim() || 'Édition ' + (du.extensions.length + 1), meca = val('n_meca');
      const total = Math.max(20, Math.min(100, num('n_total', 60)));
      let n = du.extensions.length + 1; while (du.extensions.some(x => x.id === 'pack-' + n)) n++;
      const deja = new Set(du.extensions.flatMap(x => x.cartes.filter(c => (c.sorte || 'animone') === 'animone').map(c => c.espece)));
      const prises = new Set(du.extensions.flatMap(x => x.cartes.map(c => c.id)));
      const t0 = types[0] || '';
      const e2 = duelEditionTheme({id: 'pack-' + n, nom, theme: val('n_theme').trim(), types, meca, total,
        symbole: t0 ? Math.min(15, 7 + DUEL_TYPES.indexOf(t0)) : Math.min(15, du.extensions.length), couleur: DUEL_COUL_TYPE[t0] || '#ffd23f'}, deja, prises);
      if (!e2.cartes.some(c => c.sorte === 'animone')) { dire("Tous les Animones ont déjà une carte : ajoute d'abord de nouveaux Animones.", false); return; }
      const nbCartes = du.extensions.reduce((s, x) => s + x.cartes.length, 0) + e2.cartes.length;
      if (nbCartes > 900) { dire(`Ça ferait ${nbCartes} cartes en tout (900 au plus) : fabrique une édition plus petite ou supprime-en une.`, false); return; }
      du.extensions.push(e2); ext = du.extensions.length - 1; dessiner();
      const nbA = e2.cartes.filter(c => c.sorte === 'animone').length;
      dire(`« ${nom} » : ${e2.cartes.length} cartes fabriquées (${nbA} Animones${nbA < total * 0.6 - 0.5 ? ` : il ne restait que ${nbA} Animones sans carte` : ''}). Vérifie-les puis Enregistrer.`, true);
    };
    if (e) {
      $('d_esuppr').onclick = () => { if (!confirm("Supprimer l'extension « " + e.nom + " » et ses cartes ?")) return; lire(); du.extensions.splice(ext, 1); ext = 0; dessiner(); };
      for (const tr of document.querySelectorAll('tr[data-k]')) tr.querySelector('.k_suppr').onclick = () => { lire(); e.cartes.splice(+tr.dataset.k, 1); dessiner(); };
      $('d_ajA').onclick = () => { lire(); const c = especes[val('d_esp')]; if (!c) return; e.cartes.push(duelCarteAnimone(c, 2, 'commune')); dessiner(); };
      $('d_ajS').onclick = () => { lire(); e.cartes.push({id: 'sort-' + (Date.now() % 100000), sorte: 'sort', nom: 'Nouvelle action', cout: 1, effet: 'soin', valeur: 3, rarete: 'commune', texte: 'Tu regagnes 3 PV.'}); dessiner(); };
      /* changer la sorte d'une carte : son effet et son identifiant suivent */
      for (const tr of document.querySelectorAll('tr[data-k]')) { const so = tr.querySelector('.k_sorte'); if (!so) continue;
        so.onchange = () => { lire(); const c = e.cartes[+tr.dataset.k]; c.sorte = so.value; c.effet = Object.keys(DUEL_EFFETS[c.sorte])[0];
          c.id = c.sorte + '-' + c.id.replace(/^(sort|objet|piege|terrain|meteo)-/, ''); if (c.sorte === 'terrain' || c.sorte === 'meteo') c.type = c.type || 'feuille'; else delete c.type;
          if (c.sorte === 'meteo') c.malus = c.malus || 'flamme'; else delete c.malus; dessiner(); }; }
    }
    /* la météo « + un type, - un autre » demande aussi le type affaibli */
    for (const s of document.querySelectorAll('tr[data-k] .k_effet')) s.onchange = () => { lire(); const c = e.cartes[+s.closest('tr').dataset.k]; if (c.effet === 'meteo') c.malus = c.malus || DUEL_FAIBLE[c.type]; dessiner(); };
    for (const tr of document.querySelectorAll('tr[data-d]')) tr.querySelector('.r_suppr').onclick = () => { lire(); du.dresseurs.splice(+tr.dataset.d, 1); dessiner(); };
    $('r_ajout').onclick = () => { lire(); du.dresseurs.push({carte: (D.cartes[0] || {}).id || '', nom: 'Joueur de cartes', niveau: 1, argent: 60, texte: 'Un petit duel de cartes ?'}); dessiner(); };
    $('d_ok').onclick = async () => {
      lire();
      const r = await appel('duel', du);
      if (r.erreur) { dire(r.erreur, false); return; }
      dire("Duel d'Animones enregistré !", true); await charger();
    };
  };
  const lire = () => {
    du.regles = {pv: num('d_pv', 20), main: num('d_main', 4), deck: num('d_deck', 20), copies: num('d_copies', 2), energieTour: num('d_gain', 2),
                 energieMax: num('d_energie', 7), posesParTour: num('d_poses', 1), animonesMax: num('d_animones', 12), decks: num('d_decks', 5)};
    const bn = num('d_bn', 5);
    const ba = i => $('d_ba' + i).checked;
    du.boosters = {standard: {prix: num('d_bp0', 300), cartes: bn, actif: ba(0)}, elementaire: {prix: num('d_bp1', 450), cartes: bn, actif: ba(1)},
                   premium: {prix: num('d_bp2', 800), cartes: bn, actif: ba(2)},
                   brillante: num('d_brille', 20), recompense: num('d_recomp', 50)};
    du.booster = {prix: du.boosters.standard.prix, cartes: bn};
    const e = du.extensions[ext];
    if (e) {
      if ($('d_enom')) { e.nom = val('d_enom'); e.couleur = val('d_ecoul'); e.symbole = num('d_esymb', ext); e.theme = val('d_etheme'); e.mecanique = val('d_emeca');
        if ($('d_eactive').checked) delete e.active; else e.active = false; }
      for (const tr of document.querySelectorAll('tr[data-k]')) {
        const c = e.cartes[+tr.dataset.k], q = k => tr.querySelector(k);
        c.cout = +q('.k_cout').value; c.rarete = q('.k_rar').value;
        if ((c.sorte || 'animone') !== 'animone') { c.nom = q('.k_nom').value; c.texte = q('.k_texte').value; c.effet = q('.k_effet').value; c.valeur = +q('.k_val').value; if (c.effet !== 'meteo') delete c.malus;
          if (q('.k_type')) c.type = q('.k_type').value; if (q('.k_malus')) c.malus = q('.k_malus').value; }
        else { c.type = q('.k_type').value; c.attaque = +q('.k_atq').value; c.pv = +q('.k_pv').value; const cap = q('.k_cap').value; if (cap) c.capacite = cap; else delete c.capacite;
          const po = q('.k_pouv').value; if (po) c.pouvoir = po; else delete c.pouvoir;
          const n0 = q('.k_an0').value.trim(), n1 = q('.k_an1').value.trim(), atts = [{nom: n0 || 'Attaque', cout: 0, degats: 0}];
          if (n1) { const a = {nom: n1, cout: +q('.k_ac1').value, degats: +q('.k_ad1').value}, ef = q('.k_ae1').value; if (ef) { a.effet = ef; a.valeur = +q('.k_av1').value; } atts.push(a); }
          c.attaques = atts;
          const ev = q('.k_evo').value.trim(), ce = q('.k_cevo').value.trim();
          if (ev) { c.evolueDe = ev; c.coutEvo = ce === '' ? Math.max(1, c.cout - 2) : +ce; } else { delete c.evolueDe; delete c.coutEvo; } }
      }
    }
    for (const tr of document.querySelectorAll('tr[data-d]')) {
      const d = du.dresseurs[+tr.dataset.d], q = k => tr.querySelector(k);
      d.carte = q('.r_carte').value; d.nom = q('.r_nom').value; d.niveau = +q('.r_niv').value;
      d.champion = q('.r_champ').checked; d.argent = +q('.r_argent').value; d.texte = q('.r_texte').value;
      const x = q('.r_x').value.trim(), y = q('.r_y').value.trim();
      if (x !== '' && y !== '') { d.x = +x; d.y = +y; } else { delete d.x; delete d.y; }
      if (!d.champion) delete d.champion;
    }
  };
  dessiner();
});

/* duel3d.json (source/duel3d.h, duel_plus.h, duel_club.h) : les cartes en 3D, variantes, boosters, decks de départ, album, défis, duel classé, coupe, club, bourse */
const OPT_TYPE = DUEL_TYPES.map(t => [t, DUEL_NOM_TYPE[t]]);
const MOTIFS = [['fleur', 'Fleurs'], ['etoile', 'Étoiles'], ['flocon', 'Flocons'], ['flamme', 'Flammes'], ['feuille', 'Feuilles'], ['losange', 'Losanges'], ['rond', 'Ronds']];
const DEFIS = [['jouer', 'Jouer un duel'], ['gagner', 'Gagner un duel'], ['en-forme', 'Gagner avec 10 PV ou plus'], ['animone', 'Poser une Animone'], ['evoluer', 'Faire évoluer une Animone'],
  ['action', 'Jouer une carte Action'], ['objet', 'Jouer une carte Objet'], ['piege', 'Poser un piège'], ['terrain', 'Poser un terrain'], ['meteo', 'Jouer une météo'], ['super', 'Une attaque super efficace'],
  ['booster', 'Ouvrir un booster'], ['club', 'Gagner un duel au club'], ['classe', 'Jouer un duel classé']];
const NB = (cle, nom, min, max, aide) => ({cle, nom, type: 'nombre', min, max, aide}), OUI = (cle, nom) => ({cle, nom, type: 'case'});
const JOUEUR = [{cle: 'id', nom: 'Identifiant'}, {cle: 'nom', nom: 'Nom'}, NB('niveau', 'Niveau (1 à 5)', 1, 5), {cle: 'type', nom: 'Type de son deck', type: 'choix', choix: OPT_TYPE}, NB('pieces', 'Pièces', 0)];
page('duel3d', ['duel3d.json'], D2.pageReglages({
  titre: 'Cartes 3D, club et classé', fichier: 'duel3d.json', cle: 'duel3d',
  aide: "Tout ce qui entoure le Duel d'Animones. Les cartes elles-mêmes (en créer, les changer) sont dans l'onglet <a href=\"#duel\">Duel d'Animones</a>. Les joueurs reçoivent les changements quand tu cliques sur Publier.",
  sections: [
    {titre: 'Les cartes en 3D', aide: "L'Animone sort de sa carte quand on la pose et fait son attaque animée. Chaque joueur peut aussi l'enlever dans ses options.",
     champs: [OUI('cartes3d.actif', 'Les Animones sortent des cartes'), OUI('cartes3d.debout', 'Elles restent debout sur leur carte'), NB('cartes3d.taille', 'Leur taille (%)', 40, 200),
              NB('cartes3d.entree', "Durée de l'entrée (secondes)", 0.6, 6), NB('cartes3d.attaque', "Durée de l'attaque (secondes)", 0.6, 6), NB('cartes3d.sombre', 'Fond assombri pendant la scène (%)', 0, 95)]},
    {titre: 'Les cartes à variante rare', aide: "Les 9 variantes rares des Animones existent aussi en cartes, avec leur cadre. Une carte sur « 1 carte sur » (0 : jamais) sort d'un booster avec une variante.",
     champs: [OUI('variantes.actif', 'Des variantes dans les boosters'), NB('variantes.chance', 'Une variante : 1 carte sur', 0), NB('variantes.premium', 'Dans un booster Premium : 1 carte sur', 0),
              {cle: 'variantes.cadres', nom: 'Les cadres', type: 'lignes', aide: "L'identifiant est celui de la variante (page Variantes rares).", nouvelle: {id: '', couleur: '#ff9ac4', motif: 'fleur'},
               colonnes: [{cle: 'id', nom: 'Variante'}, {cle: 'couleur', nom: 'Couleur', type: 'couleur'}, {cle: 'motif', nom: 'Motif', type: 'choix', choix: MOTIFS}]}]},
    {titre: 'Les boosters', aide: "Leurs prix et leur nombre de cartes sont dans l'onglet Duel d'Animones.",
     champs: [NB('boosters.victoire', 'Un booster gagné après une victoire (%)', 0, 100), OUI('boosters.scene', "L'animation d'ouverture")]},
    {titre: 'Les decks de départ', aide: "Un deck par type, à choisir au début ou à acheter. Les cartes : leurs identifiants séparés par des virgules, une carte en double est écrite deux fois.",
     champs: [NB('departs.offerts', 'Nombre de decks offerts', 0, 11), {cle: 'departs.decks', nom: 'Les decks', type: 'lignes', nouvelle: {id: '', nom: 'Nouveau deck', type: 'douceur', prix: 900, texte: '', cartes: []},
               colonnes: [{cle: 'id', nom: 'Identifiant'}, {cle: 'nom', nom: 'Nom'}, {cle: 'type', nom: 'Type', type: 'choix', choix: OPT_TYPE}, NB('prix', 'Prix', 0), {cle: 'texte', nom: 'Texte', type: 'long'}, {cle: 'cartes', nom: 'Ses cartes', type: 'mots'}]}]},
    {titre: "L'album", aide: 'La récompense de chaque palier de cartes différentes.',
     champs: [{cle: 'album.paliers', nom: 'Les paliers', type: 'lignes', nouvelle: {cartes: 100, pieces: 500, boosters: 1}, colonnes: [NB('cartes', 'Cartes différentes', 1), NB('pieces', 'Pièces', 0), NB('boosters', 'Boosters', 0)]}]},
    {titre: 'Les défis du jour', aide: 'Chaque jour, le jeu en tire quelques-uns dans cette liste.',
     champs: [OUI('defis.actif', 'Des défis chaque jour'), NB('defis.nombre', 'Défis par jour', 1, 5), {cle: 'defis.liste', nom: 'La liste', type: 'lignes', nouvelle: {id: '', texte: 'Gagne un duel', quoi: 'gagner', n: 1, pieces: 100, boosters: 0},
               colonnes: [{cle: 'id', nom: 'Identifiant'}, {cle: 'texte', nom: 'Texte'}, {cle: 'quoi', nom: 'À faire', type: 'choix', choix: DEFIS}, NB('n', 'Combien de fois', 1), NB('pieces', 'Pièces', 0), NB('boosters', 'Boosters', 0)]}]},
    {titre: 'Le duel classé', aide: "Les joueurs se rencontrent en direct. Si personne n'est là, le jeu fait jouer le deck d'un autre joueur, ou un membre du club.",
     champs: [OUI('classe.actif', 'Ouvert'), NB('classe.attente', "Attente d'un joueur en direct (secondes)", 0, 120), NB('classe.depart', 'Points au départ', 0), NB('classe.force', 'Points en jeu par duel', 4, 100), NB('classe.pieces', 'Pièces par victoire', 0),
              OUI('classe.saison', 'Une nouvelle saison chaque mois'),
              {cle: 'classe.rangs', nom: 'Les rangs', type: 'lignes', nouvelle: {nom: 'Nouveau rang', points: 1000, couleur: '#ffd23f'}, colonnes: [{cle: 'nom', nom: 'Rang'}, NB('points', 'À partir de (points)', 0), {cle: 'couleur', nom: 'Couleur', type: 'couleur'}]},
              {cle: 'classe.lots', nom: 'Les récompenses de fin de saison', type: 'lignes', aide: 'Selon le meilleur rang atteint : le lot le plus haut compte.', nouvelle: {points: 1000, pieces: 300, boosters: 1}, colonnes: [NB('points', 'À partir de (points)', 0), NB('pieces', 'Pièces', 0), NB('boosters', 'Boosters', 0)]}]},
    {titre: 'La coupe du week-end', aide: 'Chaque joueur a quelques duels pour marquer des points. Les lots partent par courrier à la fin.',
     champs: [OUI('coupe.actif', 'Ouverte'), {cle: 'coupe.nom', nom: 'Son nom'}, {cle: 'coupe.jours', nom: 'Les jours de la coupe', type: 'jours'}, NB('coupe.duels', 'Duels par joueur', 1, 50), NB('coupe.victoire', 'Points par victoire', 0, 100), NB('coupe.defaite', 'Points par défaite', 0, 100),
              {cle: 'coupe.lots', nom: 'Les lots', type: 'lignes', aide: "Jusqu'à cette place ; 99 ou plus : tous les autres.", nouvelle: {place: 10, pieces: 100, boosters: 1}, colonnes: [NB('place', "Jusqu'à la place", 1), NB('pieces', 'Pièces', 0), NB('boosters', 'Boosters', 0)]}]},
    {titre: 'Le Club des Cartes', aide: "La maison est posée sur la carte choisie. Sa forme se change dans Modèles 3D → Décors, son intérieur dans l'onglet Cartes. Une tenue : le texte d'apparence des <a href=\"#habitants\">Habitants</a>.",
     champs: [OUI('club.actif', 'Le club est au village'), {cle: 'club.nom', nom: 'Son nom'}, {cle: 'club.carte', nom: 'Sur la carte', type: 'carte'}, NB('club.x', 'Case x', 0), NB('club.y', 'Case y', 0), {cle: 'club.batiment', nom: 'Le bâtiment (un décor 3D)'},
              NB('club.battre', 'Membres à battre avant le champion', 0, 10), NB('club.boosters', 'Boosters du champion, la première fois', 0),
              {cle: 'club.hote.nom', nom: "Qui accueille"}, {cle: 'club.hote.texte', nom: "Ce qu'il ou elle dit", type: 'long'}, {cle: 'club.hote.tenue', nom: 'Sa tenue', type: 'long'},
              {cle: 'club.membres', nom: 'Les membres', type: 'lignes', nouvelle: {id: '', nom: 'Nouveau membre', texte: 'On joue ?', niveau: 1, type: 'douceur', pieces: 60, tenue: ''}, colonnes: [...JOUEUR, {cle: 'texte', nom: 'Dit', type: 'long'}, {cle: 'tenue', nom: 'Tenue', type: 'long'}]},
              {cle: 'club.champions', nom: 'Les champions (un par semaine, à tour de rôle)', type: 'lignes', nouvelle: {id: '', nom: 'Nouveau champion', titre: '', texte: 'Montre-moi ton deck !', niveau: 5, type: 'lumiere', pieces: 400, tenue: ''},
               colonnes: [...JOUEUR, {cle: 'titre', nom: 'Titre'}, {cle: 'texte', nom: 'Dit', type: 'long'}, {cle: 'tenue', nom: 'Tenue', type: 'long'}]}]},
    {titre: "La bourse d'échange", aide: "Un joueur y pose une carte et dit laquelle il veut. L'échange se fait même s'il ne joue pas : sa carte arrive par courrier.",
     champs: [OUI('bourse.actif', 'Ouverte'), NB('bourse.max', 'Annonces par joueur', 1, 20), NB('bourse.jours', "Durée d'une annonce (jours)", 1, 60)]},
  ],
}));
})();
