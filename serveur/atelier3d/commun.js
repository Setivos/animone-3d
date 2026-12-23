/* commun.js : ce qui sert à toutes les pages de l'atelier 3D (appels au NAS, onglets, enregistrement) */
'use strict';
const $ = i => document.getElementById(i);
const esc = s => String(s == null ? '' : s).replace(/[&<>"']/g, c => ({'&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'}[c]));
const copie = o => JSON.parse(JSON.stringify(o));
const versId = s => String(s || '').toLowerCase().normalize('NFD').replace(/[̀-ͯ]/g, '').replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 30);
function el(tag, attrs, ...enfants) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (k.startsWith('on')) e[k] = v; else if (k === 'html') e.innerHTML = v; else if (v !== undefined && v !== null && v !== false) e.setAttribute(k, v === true ? '' : v);
  }
  for (const x of enfants.flat()) if (x !== null && x !== undefined && x !== false) e.append(x.nodeType ? x : document.createTextNode(x));
  return e;
}

async function api(quoi, corps) {
  const r = await fetch('/api/admin/' + quoi, {method: 'POST', credentials: 'same-origin', body: JSON.stringify(corps || {})});
  let d = {}; try { d = await r.json(); } catch (e) {}
  if (r.status === 401) { ecranConnexion(); throw new Error('Connexion demandée.'); }
  if (!r.ok || d.erreur) throw new Error(d.erreur || ('Erreur ' + r.status));
  return d;
}
let msgT = 0;
function dire(t, ok) { const m = $('msg'); m.textContent = t; m.className = 'msg ' + (ok ? 'ok' : 'ko'); clearTimeout(msgT); msgT = setTimeout(() => { m.className = 'msg'; }, ok ? 3000 : 7000); }
function ecranConnexion() {
  $('page').innerHTML = '<div class="carte"><h2>Connexion</h2><p>L\'atelier utilise le mot de passe de la page d\'admin du NAS.</p>' +
    '<p><a class="b" href="/admin">Se connecter sur la page d\'admin</a>, puis revenir ici.</p></div>';
}

/* ---------------------------------------------------------------- ce que les listes proposent (Animones, attaques, objets, cartes…) */
let IDX = {animones: [], attaques: [], objets: [], cartes: [], types: [], quetes: [], fichiers: []};
const TALENTS = ['', 'courage', 'robuste', 'guerison', 'regeneration', 'vif', 'piquant', 'chanceux', 'immunite', 'affectueux', 'ramasseur',
  'specialiste', 'intimidant', 'absorbe-onde', 'fourrure', 'rancunier', 'eblouissant', 'serein', 'perce-armure', 'sang-froid', 'adepte-meteo'];
const EFFETS = ['coup', 'griffe', 'morsure', 'flamme', 'eau', 'feuille', 'eclair', 'pierre', 'vent', 'glace', 'ombre', 'lumiere', 'poison', 'son', 'coeur', 'etoile', 'soin', 'bouclier', 'tourbillon', 'onde', 'explosion'];
async function chargerIndex() {
  IDX = await api('atelier/index');
  const dl = (id, l) => { let d = $(id); if (!d) { d = el('datalist', {id}); document.body.append(d); } d.innerHTML = l.map(x => `<option value="${esc(x.id)}">${esc(x.nom || '')}</option>`).join(''); };
  dl('dl-animones', IDX.animones); dl('dl-attaques', IDX.attaques); dl('dl-objets', IDX.objets);
  dl('dl-cartes', IDX.cartes.map(c => ({id: c.id, nom: c.nom}))); dl('dl-types', IDX.types.map(t => ({id: t})));
  dl('dl-quetes', IDX.quetes.map(q => ({id: q}))); dl('dl-talents', TALENTS.filter(Boolean).map(t => ({id: t}))); dl('dl-effets', EFFETS.map(t => ({id: t})));
}
const nomAnimone = id => (IDX.animones.find(a => a.id === id) || {}).nom || id;

/* ---------------------------------------------------------------- les fichiers ouverts : lire, garder les changements, enregistrer */
const OUVERTS = {};          // chemin -> {donnees, version, change}
async function ouvrir(chemin) {
  const r = await api('atelier/lire', {chemin});
  OUVERTS[chemin] = {donnees: r.donnees, version: r.version, change: false};
  return OUVERTS[chemin];
}
function changer(chemin) { if (OUVERTS[chemin]) OUVERTS[chemin].change = true; majEtat(); }
const aChanger = () => Object.keys(OUVERTS).filter(c => OUVERTS[c].change);
const ficheChangee = () => typeof D2 !== 'undefined' && D2.change;      // une page de fiches*.js a des changements
function majEtat() { const n = aChanger().length, f = ficheChangee(); $('enregistrer').disabled = !n && !f;
  $('etat_page').textContent = n ? 'Pas encore enregistré : ' + aChanger().join(', ') : f ? 'Pas encore enregistré' : ''; }
let avantEnregistrer = null;     // une page peut tout vérifier avant (renvoie un message d'erreur ou rien)
async function enregistrer() {
  if (ficheChangee() && !aChanger().length) return D2.enregistrerPage();
  if (avantEnregistrer) { const e = avantEnregistrer(); if (e) { dire(e, false); return false; } }
  for (const c of aChanger()) {
    try { const r = await api('atelier/ecrire', {chemin: c, donnees: OUVERTS[c].donnees, version: OUVERTS[c].version});
          OUVERTS[c].version = r.version; OUVERTS[c].change = false; }
    catch (e) { dire(c + ' : ' + e.message, false); majEtat(); return false; }
  }
  majEtat(); dire('Enregistré en brouillon. Les joueurs le recevront quand vous publierez (bouton « Publier » en haut).', true); publierMaj();
  if (apresEnregistrer) apresEnregistrer();
  return true;
}
let apresEnregistrer = null;

/* ---------------------------------------------------------------- les onglets */
const PAGES = {};      // nom -> async function(zone)
let ongletCourant = '';
async function onglet(nom) {
  nom = String(nom || '').split('/')[0]; if (!PAGES[nom]) nom = 'accueil';
  if ((aChanger().length || ficheChangee()) && nom !== ongletCourant && !confirm('Des changements ne sont pas enregistrés. Les oublier ?')) { history.replaceState(null, '', '#' + ongletCourant); return; }
  for (const c in OUVERTS) delete OUVERTS[c];
  if (typeof D2 !== 'undefined') D2.change = false;
  for (const v of document.querySelectorAll('.voile')) v.remove();
  $('page').className = ''; $('page_outils').innerHTML = '';
  avantEnregistrer = apresEnregistrer = null; majEtat();
  ongletCourant = nom; if (location.hash.slice(1).split('/')[0] !== nom) location.hash = nom;
  document.querySelectorAll('.nav button[data-o]').forEach(b => b.classList.toggle('actif', b.dataset.o === nom));
  $('nav').classList.remove('ouvert');
  const z = $('page'); z.innerHTML = '<p class="aide">Chargement…</p>';
  if (typeof apresOnglet === 'function') apresOnglet(nom);      // les onglets récents (outils.js)
  const zz = el('div');      // une zone neuve par page : une page lente qui finit après un changement d'onglet n'écrit plus dans la suivante
  try { z.innerHTML = ''; z.append(zz); await PAGES[nom](zz); }
  catch (e) { if (e.message !== 'Connexion demandée.' && zz.isConnected) zz.innerHTML = '<div class="carte err">' + esc(e.message) + '</div>'; }
}
PAGES.accueil = async z => {
  z.append(el('h2', {class: 'titre'}, 'Atelier Animone 3D'),
    el('p', {class: 'aide'}, 'Tout ce qui est changé ici est écrit sur le NAS (l\'ancienne version est gardée : bouton « Versions » de chaque page). ' +
      'Les consoles le prennent au prochain lancement, et une nouvelle Release ne l\'écrase pas (« Remettre comme dans la Release » pour revenir au contenu du dépôt).'));
  const g = el('div', {class: 'grille-acc'});
  const carte = (o, t, d) => g.append(el('button', {onclick: () => onglet(o)}, el('b', {}, t), el('div', {class: 'aide'}, d)));
  carte('animones', 'Animones', IDX.animones.length + ' fiches : stats, types, attaques, évolutions');
  carte('modeles', 'Modèles 3D', 'Les formes de chaque Animone, avec l\'aperçu en direct');
  carte('cartes', 'Cartes', IDX.cartes.length + ' cartes de la Vallée : sol, hauteurs, décors, habitants, passages, rencontres');
  carte('habitants', 'Habitants', 'L\'apparence des habitants et des dresseurs : coiffure, vêtements, chapeau, couleurs');
  carte('saisons', 'Décor de saison', 'Neige, feuilles mortes, fleurs, guirlandes : dates, couleurs, textures, avec l\'aperçu en 3D');
  carte('attaques', 'Attaques', IDX.attaques.length + ' attaques');
  carte('objets', 'Objets', IDX.objets.length + ' objets');
  carte('quetes', 'Quêtes', IDX.quetes.length + ' quêtes');
  z.append(g);
};
/* ---------------------------------------------------------------- un seul site (proposition 1 de steve, 2026-12-21) :
   les pages de l'admin du NAS s'ouvrent ici, dans le même menu (admin.html?seul=1 : sans son en-tête ni ses onglets) */
function pageAdmin(p) {
  return async z => { $('page').className = 'pleine';
    const f = el('iframe', {src: '/admin?seul=1#' + p, class: 'admin-dans', title: 'Admin du NAS'}); z.append(f); };
}
PAGES.modeles = pageAdmin('modeles');
PAGES.publier = pageAdmin('publier');
for (const p of ['etat', 'consoles', 'temps', 'lumieres', 'icones', 'studio', 'contenu', 'maj', 'journal', 'reglages']) PAGES['nas-' + p] = pageAdmin(p);
/* le bouton « Publier » de l'en-tête : combien de changements attendent les joueurs */
async function publierMaj() {
  try { const r = await api('publication_nb'); const b = $('publier_bouton');
    b.hidden = !r.actif || !r.attente; $('publier_nb').textContent = '(' + r.attente + ')'; } catch (e) {}
}
window.addEventListener('message', e => { if (e.origin === location.origin && e.data === 'publication') publierMaj(); });

async function demarrer() {
  document.querySelectorAll('.nav button[data-o]').forEach(b => b.onclick = () => onglet(b.dataset.o));
  $('menu_bouton').onclick = () => $('nav').classList.toggle('ouvert');
  $('enregistrer').onclick = enregistrer;
  $('publier_bouton').onclick = () => onglet('publier');
  publierMaj(); setInterval(() => { if (!document.hidden) publierMaj(); }, 30000);
  $('nav_cherche').oninput = e => { const t = e.target.value.toLowerCase();
    document.querySelectorAll('.nav button[data-o]').forEach(b => { b.style.display = !t || b.textContent.toLowerCase().includes(t) ? '' : 'none'; }); };
  document.addEventListener('keydown', e => { if ((e.ctrlKey || e.metaKey) && e.key === 's') { e.preventDefault(); if (aChanger().length || ficheChangee()) enregistrer(); } });
  window.addEventListener('beforeunload', e => { if (aChanger().length || ficheChangee()) { e.preventDefault(); e.returnValue = ''; } });
  window.addEventListener('hashchange', () => { const [x, id] = location.hash.slice(1).split('/');
    if (x !== ongletCourant || (id && typeof D2 !== 'undefined' && D2.PAGES[x] && (!D2.change || confirm('Cette fiche a changé sans être enregistrée. La quitter quand même ?')))) onglet(x); });
  try { await chargerIndex(); } catch (e) { if (e.message === 'Connexion demandée.') return; dire(e.message, false); }
  onglet(location.hash.slice(1) || 'accueil');
}

/* ---------------------------------------------------------------- les versions d'un fichier (historique, Release) */
async function fenetreVersions(chemin, recharger) {
  const h = await api('atelier/historique', {chemin});
  const fond = el('div', {style: 'position:fixed;inset:0;background:#0006;z-index:30;display:flex;align-items:center;justify-content:center', onclick: e => { if (e.target === fond) fond.remove(); }});
  const boite = el('div', {class: 'carte', style: 'max-width:560px;width:92%;max-height:80vh;overflow:auto'}, el('h2', {}, 'Versions de ' + chemin),
    el('p', {class: 'aide'}, 'Avant chaque enregistrement, l\'ancienne version est gardée (les 20 dernières).'));
  const t = el('table', {class: 't'});
  const diff = el('div', {hidden: true}, el('h3', {}), el('pre', {style: 'max-height:40vh;overflow:auto;font-size:.8em;background:#fbf7f0;padding:.6em;border-radius:.4em'}));
  for (const v of h.versions) t.append(el('tr', {}, el('td', {}, new Date(v.t * 1000).toLocaleString('fr-FR')), el('td', {}, Math.round(v.taille / 1024) + ' Ko'),
    el('td', {}, el('button', {class: 'b petit gris', onclick: async () => {      // ce qui a changé depuis cette version
      try { const r = await api('atelier/version_texte', {chemin, id: v.id}); diff.hidden = false;
        diff.firstChild.textContent = 'Du ' + new Date(v.t * 1000).toLocaleString('fr-FR') + ' à maintenant';
        diff.lastChild.innerHTML = diffHTML(r.ancien, r.ici); diff.scrollIntoView({behavior: 'smooth'}); } catch (e) { dire(e.message, false); } }}, 'Différence'),
      ' ', el('button', {class: 'b petit gris', onclick: async () => { if (!confirm('Remettre cette version ?')) return;
      try { await api('atelier/restaurer', {chemin, id: v.id}); fond.remove(); dire('Version remise (en brouillon : à publier).', true); recharger(); } catch (e) { dire(e.message, false); } }}, 'Remettre'))));
  if (!h.versions.length) t.append(el('tr', {}, el('td', {class: 'aide'}, 'Pas encore d\'ancienne version.')));
  boite.append(t, diff, el('div', {class: 'outils'},
    el('button', {class: 'b gris', onclick: async () => { if (!confirm('Remettre ' + chemin + ' comme il était hier soir ?')) return;
      try { await api('atelier/hier', {chemin}); fond.remove(); dire('Revenu à hier (en brouillon : à publier).', true); recharger(); } catch (e) { dire(e.message, false); } }}, 'Revenir à hier'),
    el('button', {class: 'b gris', onclick: async () => { if (!confirm('Remettre ' + chemin + ' comme dans la Release installée ?')) return;
      try { await api('atelier/release', {chemin}); fond.remove(); dire('Remis comme dans la Release.', true); recharger(); } catch (e) { dire(e.message, false); } }}, 'Remettre comme dans la Release'),
    el('button', {class: 'b', onclick: () => fond.remove()}, 'Fermer')));
  fond.append(boite); document.body.append(fond);
}
