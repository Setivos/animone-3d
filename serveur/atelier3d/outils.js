/* outils.js : ce que l'atelier d'Animone 2D avait en plus pour s'y retrouver (demande de steve, 2026-12-17) :
   - la recherche rapide (Ctrl+K) : un onglet, un Animone, une attaque, un objet, une quête, une carte, une question ;
   - les onglets récents (gardés dans ce navigateur) ; le tableau de bord « À faire » ; la page « Où faire quoi » ;
   - « Vérifier le contenu » (/api/admin/atelier/verifier, avec des corrections sûres) ; l'historique de tous les fichiers et le journal ;
   - la page « Tests » ; le thème de l'interface (theme.json, lu par themeCharger d'ecran2d.h). */
'use strict';

/* ---------------------------------------------------------------- le résumé du contenu (Équilibre, Carte du monde, Schéma des quêtes) */
let TOUT = null;
async function chargerTout(force) { if (!TOUT || force) TOUT = await api('atelier/tout'); return TOUT; }

/* ---------------------------------------------------------------- les récents (une commodité de ce navigateur) */
const lsLire = (k, d) => { try { const v = localStorage.getItem(k); return v == null ? d : JSON.parse(v); } catch (e) { return d; } };
const lsEcrire = (k, v) => { try { localStorage.setItem(k, JSON.stringify(v)); } catch (e) { /* navigation privée : tant pis */ } };
const navBouton = o => document.querySelector(`#nav button[data-o="${o}"]`);
const navLibelle = o => { const b = navBouton(o); return b ? b.textContent.trim() : o; };
function navRecents() {
  const g = $('nav_recents'); if (!g) return;
  const l = lsLire('atelier3d_recents', []).filter(o => PAGES[o] && o !== 'accueil' && navBouton(o)).slice(0, 4);
  g.hidden = !l.length; g.innerHTML = '';
  g.append(el('div', {class: 'g-titre'}, 'Récents'), ...l.map(o => el('button', {onclick: () => onglet(o)}, navLibelle(o))));
}
function apresOnglet(nom) {
  if (nom === 'accueil' || nom.startsWith('_')) return;
  lsEcrire('atelier3d_recents', [nom].concat(lsLire('atelier3d_recents', []).filter(x => x !== nom)).slice(0, 8));
  navRecents();
}

/* ---------------------------------------------------------------- « Où faire quoi » (sert aussi à la recherche) */
const OU_QUOI = [
  ['Créer ou changer un Animone (stats, types, attaques, évolution)', 'animones', 'Animones et combats → Animones.'],
  ['Régler les ombres, les fenêtres allumées, les lampes, les lucioles', 'nas-lumieres', 'Aperçu d\'un coin de village à toute heure ; la force et la portée de chaque lampe.'],
  ['Poser une lumière quelque part, changer les lumières d\'une carte', 'cartes', 'Outil Habitant, type « Lumière » ; Réglages de la carte → Ombres et lumières.'],
  ['Changer la forme 3D d\'un Animone, d\'un meuble, d\'un décor, du héros', 'modeles', 'Page d\'admin → Modèles 3D (aperçu en direct, peinture, Blender).'],
  ['Dessiner une carte : sol, hauteurs, décors, habitants, passages, rencontres', 'cartes', 'Monde et aventure → Cartes (vue 3D ou de dessus).'],
  ['Habiller les intérieurs : papier peint, lambris, sols, tapis, fenêtres, cadres aux murs', 'interieurs', 'Monde et aventure → Intérieurs. Les images : page d\'admin → Textures.'],
  ['Écrire une quête, changer ses étapes, enrichir une quête d\'Animone 2D, une fin de chapitre', 'quetes3d', 'Monde et aventure → 🗺 Quêtes 3D.'],
  ['Les Animones d\'une autre couleur (variantes), carte par carte', 'quetes3d', 'Monde et aventure → 🗺 Quêtes 3D → Variantes de couleur.'],
  ['Le domaine de chaque joueur : potager et prix des parcelles, enclos des Animones, carte de départ', 'village', 'Vie au village → Village des Joueurs, et 🥕 Ferme pour le potager.'],
  ['La ferme : cultures, temps de pousse, prix, aidants, verger, ruches, animaux, concours', 'ferme', 'Vie au village → 🥕 Ferme.'],
  ['Les poissons et les insectes à collectionner : mois, heures, météo, rareté, couleurs ; le musée du village et ses cadeaux', 'musee', 'Vie au village → 🏛 Pêche, insectes et musée.'],
  ['Agrandir la maison des joueurs, ensembles de meubles, note de déco, livre d\'or', 'maison', 'Monde et aventure → 🏡 Maison des joueurs : prix, matériaux, durée, bonus, récompenses, mots.'],
  ['Choisir l\'enseigne d\'une boutique, d\'une maison', 'cartes', 'Outil Choisir, clic sur le bâtiment → Enseigne. Leurs modèles : Modèles 3D → Décors → « enseigne-… ».'],
  ['Une porte qui s\'ouvre, une horloge qui tourne, une cheminée qui fume', 'modeles', 'Meubles ou Décors → choisir une forme → Mouvement ; « Voir bouger » pour essayer.'],
  ['L\'apparence des habitants et des dresseurs', 'habitants', 'Monde et aventure → Habitants.'],
  ['Monter sur un Animone, le galop, les selles ; la barque des lacs ; le petit train, ses gares et ses lignes', 'transports', 'Activités → 🚂 Transports. Les modèles : Modèles 3D → Décors (selle-…, barque, train-…, gare-…).'],
  ['La Place des Jeux : course d\'Animone et son circuit, pêche, cuisine, cache-cache, danse, tickets et échoppe', 'jeux3d', 'Activités → 🎪 Place des Jeux.'],
  ['L\'image de l\'herbe, des chemins, du sable, de la neige, des pavés, des talus', 'sols', 'Monde et aventure → 🌱 Sols extérieurs (choisir une image, en importer une, sa taille, sa couleur, ses bords).'],
  ['Le vent, l\'herbe, l\'eau, les traces de pas, les oiseaux, les nuages, le brouillard', 'nature', 'Monde et aventure → 🍃 Nature (et « Vent », « Brouillard » dans les réglages de chaque carte).'],
  ['Les arbres à couper, les rochers à casser, les fleurs à cueillir, le temps pour repousser', 'craft', 'Vie au village → 🔨 Craft et cuisine. En poser un à la main : Cartes → outil Habitant → « À récolter ».'],
  ['À quelle heure les habitants se lèvent et rentrent chez eux, ce qu\'ils font de leur journée, leur parapluie', 'vie', 'Vie au village → 🏡 Vie du village → Les horaires, Les activités, La pluie.'],
  ['Quelle maison pour quel habitant', 'vie', 'Vie au village → 🏡 Vie du village → Les habitants et leur maison. L\'intérieur : Cartes → « chez-… ».'],
  ['Le marché du dimanche, ses stands et leurs prix ; les fêtes de quartier', 'vie', 'Vie au village → 🏡 Vie du village → Le marché, Les fêtes.'],
  ['Améliorer les outils : hache, pioche, arrosoir, canne à pêche', 'craft', 'Vie au village → 🔨 Craft et cuisine → Les outils.'],
  ['Les jeux des bornes d\'arcade : médailles, difficulté, prix, cadeaux de la pince, modèles des bornes', 'arcade', 'Activités → 🕹 Salle d\'arcade.'],
  ['Les commandes des habitants, leurs prix, les plans de meubles à gagner', 'craft', 'Vie au village → 🔨 Craft et cuisine → Les commandes.'],
  ['Ajouter une recette de cuisine ou d\'établi, un meuble à fabriquer avec un plan', 'competences', 'Vie au village → Compétences et recettes (case « À trouver » : cachée tant qu\'on n\'a pas le plan).'],
  ['Placer les cartes sur la carte du monde, les régions, le voyage rapide', 'monde', 'Monde et aventure → Carte du monde (glisser les zones).'],
  ['Écrire une quête, voir qui la donne et qui pose ses drapeaux', 'schema', 'Monde et aventure → Schéma des quêtes (et Quêtes pour la fiche complète).'],
  ['Régler un nouvel Animone ou un dresseur trop fort', 'equilibre', 'Animones et combats → Équilibre (simulateur de combats et bilan).'],
  ['La chasse aux œufs, aux citrouilles, aux étoiles : ce qu\'on trouve, les récompenses, l\'échoppe, les cadeaux entre amis, qui a trouvé quoi', 'evenements', 'Activités → 🥚 Événements en ligne.'],
  ['Planifier les fêtes, concours, jours du raid, week-ends d\'XP', 'calendrier', 'Activités → 📅 Calendrier.'],
  ['Changer l\'icône d\'un objet ou d\'un menu, importer une image', 'nas-icones', 'Images et sons → Icônes : forme, couleurs, petit visage, ou un PNG.'],
  ['Les couleurs et les coins des menus du jeu', 'theme', 'Images et sons → Thème.'],
  ['La musique de chaque lieu et de chaque saison, les oiseaux, la pluie, le vent, les sons de la ferme, de l\'arcade et des cartes', 'ambiances', 'Images et sons → 🌬 Ambiances et musiques (on écoute chaque endroit avant de publier).'],
  ['Remplacer une musique, un bruitage, le cri d\'un Animone', 'sons', 'Images et sons → Sons.'],
  ['Le guide du joueur (Options → Guide du joueur)', 'guide', 'Monde et aventure → 📗 Guide du joueur.'],
  ['Trouver ce qui cloche (passages, Animones ou objets inconnus, quêtes)', 'verifier', 'Faire vivre le jeu → ✔ Vérifier le contenu (corrections en un clic quand c\'est sûr).'],
  ['Revenir à une ancienne version d\'un fichier', 'historique', 'Avancé → Historique des fichiers (ou le bouton « Versions » de chaque page).'],
  ['Les parties des joueurs, leur envoyer une lettre', 'parties', 'Joueurs → 👪 Parties.'],
  ['Lancer une météo ou un événement en direct', 'mj', 'Joueurs → 🎲 Maître du jeu.'],
  ['La neige, les feuilles mortes, les guirlandes : dates, couleurs, textures', 'saisons', 'Images et sons → 🍂 Décor de saison (une seule carte : Cartes → Réglages).'],
  ['Cacher un trésor avec un QR code', 'tresors', 'Joueurs → 🗝 Codes trésor.'],
  ['Le jeu a planté ? Est-il fluide ?', 'sante', 'Joueurs → 🩺 Santé du jeu.'],
  ['Mettre à jour le jeu (Switch, téléphone) et le serveur', 'maj', 'Page d\'admin → Mises à jour.'],
  ['Les tests automatiques : ce qui existe et comment les lancer', 'tests', 'Avancé → 🧪 Tests.'],
];
PAGES.aide = async z => {
  const t = el('table', {class: 't'}, el('tr', {}, el('th', {}, 'Je veux…'), el('th', {}, 'Où'), el('th', {}, '')));
  for (const [q, o, w] of OU_QUOI) t.append(el('tr', {}, el('td', {}, el('b', {}, q)), el('td', {}, w),
    el('td', {}, el('button', {class: 'b gris petit', onclick: () => onglet(o)}, 'Ouvrir'))));
  z.append(el('h2', {class: 'titre'}, '❓ Où faire quoi'), el('p', {class: 'aide'}, 'Astuce : Ctrl+K pour chercher n\'importe quoi (un onglet, un Animone, une carte, une quête…).'), el('div', {class: 'carte'}, t));
};
PAGES.maj = async z => { z.append(el('div', {class: 'carte'}, el('h2', {}, 'Mises à jour'),
  el('p', {}, 'Les mises à jour du serveur et du jeu (.nro, APK) se font sur la page d\'admin du NAS.'), el('a', {class: 'b', href: '/admin'}, 'Ouvrir la page d\'admin'))); };

/* ---------------------------------------------------------------- la recherche rapide (Ctrl+K) */
const CH = {res: [], sel: 0};
const sansAccent = s => String(s || '').normalize('NFD').replace(/[̀-ͯ]/g, '').toLowerCase();
function chercheIndex() {
  const l = [];
  for (const b of document.querySelectorAll('#nav button[data-o]')) l.push({t: b.textContent.trim(), q: 'onglet', o: b.dataset.o});
  for (const [q, o] of OU_QUOI) l.push({t: q, q: 'aide', o});
  const ajoute = (liste, quoi, o) => { for (const e of liste || []) { const id = e.id || e; l.push({t: e.nom || id, id, q: quoi, o, plus: id}); } };
  ajoute(IDX.animones, 'Animone', 'animones'); ajoute(IDX.attaques, 'attaque', 'attaques'); ajoute(IDX.objets, 'objet', 'objets');
  ajoute(IDX.quetes, 'quête', 'quetes'); ajoute(IDX.cartes, 'carte', 'cartes');
  return l;
}
function chercheFiltrer() {
  const mots = sansAccent($('cherche_texte').value).split(/\s+/).filter(Boolean), idx = chercheIndex();
  CH.res = (mots.length ? idx.filter(x => { const h = sansAccent(x.t + ' ' + (x.plus || '') + ' ' + x.q); return mots.every(m => h.includes(m)); }) : idx.filter(x => x.q === 'onglet'))
    .sort((a, b) => (a.q === 'onglet' ? 0 : 1) - (b.q === 'onglet' ? 0 : 1)).slice(0, 30);
  CH.sel = 0; chercheDessiner();
}
function chercheDessiner() {
  const z = $('cherche_res'); z.innerHTML = '';
  CH.res.forEach((x, i) => z.append(el('div', {class: 'r' + (i === CH.sel ? ' sel' : ''), onclick: () => chercheAller(x)}, el('span', {}, x.t),
    el('span', {class: 'q'}, x.q === 'onglet' ? 'onglet' : x.q === 'aide' ? '→ ' + navLibelle(x.o) : x.q))));
  if (!CH.res.length) z.append(el('p', {class: 'aide'}, 'Rien trouvé.'));
  const s = z.querySelector('.sel'); if (s) s.scrollIntoView({block: 'nearest'});
}
function chercheAller(x) {
  if (!x) return;
  chercheFermer();
  const h = x.o + (x.id ? '/' + encodeURIComponent(x.id) : '');
  if (x.o === ongletCourant) {
    if ((aChanger().length || ficheChangee()) && !confirm('Des changements ne sont pas enregistrés. Les oublier ?')) return;
    for (const c in OUVERTS) OUVERTS[c].change = false;
    history.replaceState(null, '', '#' + h); onglet(x.o);
  } else location.hash = h;
}
function chercheOuvrir() {
  $('cherche').hidden = false; $('cherche_texte').value = ''; chercheFiltrer(); $('cherche_texte').focus();
}
function chercheFermer() { $('cherche').hidden = true; }
function outilsPreparer() {
  const fond = el('div', {id: 'cherche', class: 'cherche', hidden: true, onclick: e => { if (e.target === fond) chercheFermer(); }},
    el('div', {class: 'cherche-boite'}, el('input', {id: 'cherche_texte', type: 'search', autocomplete: 'off', placeholder: 'Un onglet, un Animone, une carte, une quête, un objet…',
      oninput: chercheFiltrer, onkeydown: e => {
        if (e.key === 'ArrowDown') { e.preventDefault(); CH.sel = Math.min(CH.sel + 1, CH.res.length - 1); chercheDessiner(); }
        else if (e.key === 'ArrowUp') { e.preventDefault(); CH.sel = Math.max(CH.sel - 1, 0); chercheDessiner(); }
        else if (e.key === 'Enter') { e.preventDefault(); chercheAller(CH.res[CH.sel]); } }}),
      el('div', {id: 'cherche_res', class: 'cherche-res'}), el('p', {class: 'aide'}, '↑ ↓ pour choisir, Entrée pour ouvrir, Échap pour fermer')));
  document.body.append(fond);
  if ($('cherche_bouton')) $('cherche_bouton').onclick = chercheOuvrir;
  document.addEventListener('keydown', e => {
    if ((e.ctrlKey || e.metaKey) && (e.key === 'k' || e.key === 'K')) { e.preventDefault(); chercheOuvrir(); }
    else if (e.key === 'Escape' && !$('cherche').hidden) chercheFermer();
  });
  navRecents();
}
outilsPreparer();

/* ---------------------------------------------------------------- le tableau de bord : « À faire » en premier */
const accueilAvant = PAGES.accueil;
PAGES.accueil = async z => {
  const af = el('div', {class: 'carte'}, el('h2', {}, 'À faire'), el('p', {class: 'aide'}, 'Vérification…'));
  await accueilAvant(z);
  z.insertBefore(af, z.children[2] || null);
  const g = z.querySelector('.grille-acc');
  if (g) for (const [o, t, d] of [['monde', 'Carte du monde', 'Les zones, les régions, le voyage rapide'], ['schema', 'Schéma des quêtes', 'Qui donne chaque quête, qui pose ses drapeaux'],
    ['equilibre', 'Équilibre', 'Simulateur de combats et bilan du contenu'], ['calendrier', 'Calendrier', 'Fêtes, concours, raid, événements'],
    ['theme', 'Thème', 'Les couleurs des menus du jeu'], ['sons', 'Sons', 'Musiques, bruitages, cris']])
    g.append(el('button', {onclick: () => onglet(o)}, el('b', {}, t), el('div', {class: 'aide'}, d)));
  try {
    const r = await api('atelier/afaire'); af.lastChild.remove();
    if (!r.afaire.length) af.append(el('p', {style: 'color:var(--vert)'}, 'Rien n\'attend : le contenu est en ordre ✔'));
    else af.append(el('ul', {class: 'afaire'}, ...r.afaire.map(x => el('li', {}, el('span', {}, x.texte), ' ',
      el('button', {class: 'b petit', onclick: () => x.onglet === 'maj' ? (location.href = '/admin') : onglet(x.onglet)}, x.bouton || 'Ouvrir')))));
  } catch (e) { af.lastChild.textContent = e.message; }
};

/* ---------------------------------------------------------------- Vérifier le contenu */
PAGES.verifier = async z => {
  z.append(el('h2', {class: 'titre'}, '✔ Vérifier le contenu'), el('p', {class: 'aide'}, 'Vérification en cours…'));
  const r = await api('atelier/verifier'); z.lastChild.remove();
  const graves = r.soucis.filter(x => x.grave), autres = r.soucis.filter(x => !x.grave);
  const ligne = x => el('tr', {}, el('td', {}, x.grave ? '⚠️' : 'ℹ️'), el('td', {}, x.texte), el('td', {style: 'white-space:nowrap'},
    x.corriger ? el('button', {class: 'b petit', title: x.correction, onclick: async () => {
      if (!confirm(x.correction + ' ?\n\n' + x.texte)) return;
      try { const c = await api('atelier/verifier', {corriger: x.corriger}); dire(c.message || 'Corrigé.', true); await chargerIndex(); TOUT = null; onglet('verifier'); } catch (e) { dire(e.message, false); } }}, 'Corriger') : '', ' ',
    x.onglet && PAGES[x.onglet] ? el('button', {class: 'b gris petit', onclick: () => onglet(x.onglet)}, 'Ouvrir') : ''));
  z.append(el('p', {class: 'aide'}, 'Tout le contenu du NAS passé au peigne fin : fichiers JSON, passages entre les cartes (et leur arrivée), Animones, attaques, objets et quêtes nommés ' +
      'quelque part, la carte du monde, le départ, le ranch, les recettes, le jardin, les boutiques. « Corriger » ne propose que des corrections sûres ; le reste se règle dans l\'onglet indiqué.'),
    el('div', {class: 'carte'}, el('h2', {}, graves.length ? graves.length + ' souci(s) à corriger' : 'Aucun souci grave ✔'),
      graves.length ? el('table', {class: 't'}, ...graves.map(ligne)) : '',
      autres.length ? el('details', {}, el('summary', {}, autres.length + ' remarque(s)'), el('table', {class: 't'}, ...autres.map(ligne))) : '',
      el('div', {class: 'outils'}, el('button', {class: 'b gris', onclick: () => onglet('verifier')}, 'Vérifier à nouveau'))));
};

/* ---------------------------------------------------------------- l'historique de tous les fichiers, et le journal */
PAGES.historique = async z => {
  const r = await api('atelier/historiques');
  const t = el('table', {class: 't'}, el('tr', {}, el('th', {}, 'Quand'), el('th', {}, 'Fichier'), el('th', {}, 'Taille'), el('th', {}, '')));
  for (const v of r.versions) t.append(el('tr', {}, el('td', {}, new Date(v.t * 1000).toLocaleString('fr-FR')), el('td', {}, v.chemin), el('td', {}, Math.max(1, Math.round(v.taille / 1024)) + ' Ko'),
    el('td', {}, el('button', {class: 'b gris petit', onclick: async () => { if (!confirm('Remettre ' + v.chemin + ' comme avant ce changement ?')) return;
      try { await api('atelier/restaurer', {chemin: v.chemin, id: v.id}); dire('Version remise.', true); onglet('historique'); } catch (e) { dire(e.message, false); } }}, 'Remettre cette version'), ' ',
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(v.chemin, () => onglet('historique'))}, 'Toutes ses versions'))));
  if (!r.versions.length) t.append(el('tr', {}, el('td', {class: 'aide', colspan: 4}, 'Rien n\'a encore été changé depuis l\'atelier.')));
  const j = el('table', {class: 't'}, ...r.journal.map(x => el('tr', {}, el('td', {style: 'white-space:nowrap'}, new Date(x.t * 1000).toLocaleString('fr-FR')), el('td', {}, x.m))));
  z.append(el('h2', {class: 'titre'}, 'Historique des fichiers'),
    el('p', {class: 'aide'}, 'Avant chaque enregistrement (atelier ou admin), l\'ancienne version du fichier est gardée sur le NAS (donnees/historique, les 20 dernières par fichier). « Remettre cette version » revient à l\'état d\'avant ce changement.'),
    el('div', {class: 'carte'}, t), el('div', {class: 'carte'}, el('h2', {}, 'Le journal du serveur'), el('p', {class: 'aide'}, 'Ce que le serveur a fait depuis son dernier démarrage (les 150 dernières lignes).'), j));
};

/* ---------------------------------------------------------------- Tests : ce qui existe, et comment le lancer (sur le PC, pas sur GitHub) */
const TESTS = [
  ['base', 'Le scénario complet : toutes les étapes de source/autotest.h (doit finir par « 0 erreur(s) »), captures dans /tmp/animone3d.'],
  ['nas', 'Le contenu pris sur un serveur local (serveur/serveur3d.py), puis sans serveur.'],
  ['enligne', 'Jouer en ligne : serveur local + un faux joueur (tools/faux_joueur.py), une 2e console (Zoé).'],
  ['tactile', 'Au doigt, sur un écran de téléphone (captures 90 à 97).'],
  ['compiler', 'Compiler la version PC seulement.'],
];
const TESTS_AUTRES = [
  ['python3 tools/test_atelier.py', "Les pages de l'atelier reprises d'Animone 2D : Vérifier, historique, sons, résumé du contenu (serveur local, copie du contenu)."],
  ['python3 tools/test_maj_nas.py', 'Le NAS installe une Release (faux GitHub) et se relance.'],
  ['python3 tools/gen_animone3d.py', 'Refait les .glb des Animones après un changement de formes.'],
  ['tools/icones.sh', 'Refait les images de repli 2D (contenu/animones2d/).'],
  ['python3 tools/copier_regles.py', 'Recopie source/regles.h depuis Animone 2D.'],
];
PAGES.tests = async z => {
  const tab = l => el('table', {class: 't'}, ...l.map(([n, t]) => el('tr', {}, el('td', {}, el('code', {}, n)), el('td', {}, t))));
  z.append(el('h2', {class: 'titre'}, '🧪 Tests'),
    el('div', {class: 'carte'}, el('p', {}, 'Le jeu a des scénarios de test automatiques : la version PC joue toute seule, vérifie ce qui doit se passer et écrit « ok » ou « ECHEC » pour chaque point. ' +
        'On les lance sur le PC (pas sur GitHub), comme la fabrication du .nro, de l\'APK et du zip du NAS.'),
      el('pre', {style: 'background:#f4ede2;padding:.6em;border-radius:.4em'}, 'tools/test_pc.sh base       # compile puis joue tout le scénario\ntools/test_pc.sh nas        # avec un serveur local'),
      el('h2', {}, 'Les scénarios (tools/test_pc.sh <nom>)'), tab(TESTS.map(([n, t]) => ['tools/test_pc.sh ' + n, t])),
      el('h2', {style: 'margin-top:1em'}, 'Les autres outils'), tab(TESTS_AUTRES),
      el('h2', {style: 'margin-top:1em'}, 'Et dans l\'atelier'),
      el('p', {}, el('a', {href: '#verifier'}, 'Vérifier le contenu'), ' (passages, Animones, objets, quêtes…) et l\'', el('a', {href: '#equilibre'}, 'Équilibre'), ' (combats simulés) : à lancer après de gros changements.')));
};

/* ---------------------------------------------------------------- le thème de l'interface du jeu (theme.json ; ecran2d.h : couleurs, menu, coins, ombres, pixel) */
const THEME_DEFAUT = {
  couleurs: {encre: '#4a3550', creme: '#fffaf2', rose: '#ff8fb8', menthe: '#7fd6b0', ciel: '#8fd0ff', soleil: '#ffd86b',
             focus: '#ff5c99', gris: '#e9dfe6', doux: '#8a6f95', doux2: '#6b5577', clair: '#fff0f6'},
  menu: ['#a8e6c0', '#ffe08a', '#ffb3d1', '#ffd0a8', '#c7e8ff', '#b8d8ff', '#e0d0ff', '#e9dfe6'], coins: 1, ombres: true};
const THEME_COSY = {
  couleurs: {encre: '#5b3a29', creme: '#fff8ea', rose: '#f7a1a8', menthe: '#a5d6a0', ciel: '#a3d5ec', soleil: '#ffd37a', focus: '#f2845c', gris: '#e9dcc8', doux: '#a07d62', doux2: '#7b5a45', clair: '#fff1d9'},
  menu: ['#b5dfa6', '#ffd88a', '#f9b9b7', '#f6c49a', '#b4ddee', '#c3cff0', '#d9c6ec', '#e9dcc8'], coins: 1, ombres: true, style: 'cosy'};
const THEME_NOMS = {
  encre: ['Encre', 'les contours et le texte'], creme: ['Crème', 'le fond des fenêtres'], rose: ['Rose', 'les noms, la touche A, les petits accents'],
  menthe: ['Menthe', 'les boutons « oui »'], ciel: ['Ciel', 'la barre d\'expérience'], soleil: ['Soleil', 'les pièces, les médailles'],
  focus: ['Sélection', 'le contour du bouton choisi à la manette'], gris: ['Gris', 'les boutons « retour », le fond des barres'],
  doux: ['Texte doux', 'les petites indications'], doux2: ['Texte doux foncé', 'les détails dans les menus'], clair: ['Clair', 'les fonds pâles et les voiles']};
const MENU_NOMS = ['Équipe', 'Sac', 'Animopédia', 'Carnet', 'Qui joue ?', 'Sauvegarder', 'Options', 'Fermer'];
const THEMES_PRETS = {
  'Cosy (celui du jeu)': THEME_COSY,
  'Bonbon (Animone 2D)': THEME_DEFAUT,
  'Forêt': {couleurs: {encre: '#2f4030', creme: '#f7f9ee', rose: '#e9a35b', menthe: '#8fd18a', ciel: '#9fd4c6', soleil: '#f4cf62', focus: '#e07b39', gris: '#dfe4d6', doux: '#6c7f5f', doux2: '#4f6146', clair: '#eef6e4'},
            menu: ['#b9e4a8', '#f4dc8a', '#f2c09a', '#e8d3a2', '#c4e3d3', '#bcd9c0', '#d9e2b8', '#dfe4d6'], coins: 0.8},
  'Nuit étoilée': {couleurs: {encre: '#232046', creme: '#f3f1ff', rose: '#a98bff', menthe: '#7fd0d6', ciel: '#7fb0ff', soleil: '#ffd86b', focus: '#8a6bff', gris: '#dcd8ef', doux: '#6d6795', doux2: '#4e4878', clair: '#ebe7ff'},
                   menu: ['#bfe9e9', '#ffe6a3', '#d6c6ff', '#f5cde6', '#c4d8ff', '#b7c8f5', '#e2d6ff', '#dcd8ef'], coins: 1.2},
  'Océan': {couleurs: {encre: '#1f3b57', creme: '#f4fbff', rose: '#ff9e8a', menthe: '#6fd3c1', ciel: '#7fc8ff', soleil: '#ffd36b', focus: '#ff7a59', gris: '#d9e8f2', doux: '#5b7d99', doux2: '#3e5f7c', clair: '#e6f5ff'},
            menu: ['#a6e9dc', '#ffe39a', '#ffc6b8', '#ffd9a6', '#bfe4ff', '#a9cff5', '#cfe0ff', '#d9e8f2'], coins: 1}};
PAGES.theme = async z => {
  const f = await ouvrir('theme.json'), T = f.donnees;
  T.couleurs = Object.assign({}, THEME_COSY.couleurs, T.couleurs || {});
  if (!Array.isArray(T.menu) || T.menu.length !== 8) T.menu = THEME_COSY.menu.slice();
  if (T.coins == null) T.coins = 1; if (T.ombres == null) T.ombres = true; if (T.style == null) T.style = 'cosy';
  const ch = () => { changer('theme.json'); apercu(); };
  const ap = el('div'), reglages = el('div', {class: 'carte'});
  function apercu() {
    const c = T.couleurs, r = k => Math.round(k * T.coins) + 'px', ombre = T.ombres ? '3px 7px 0 rgba(40,20,50,.22)' : 'none';
    const bouton = (txt, fond, choisi) => `<div style="border:3px solid ${choisi ? c.focus : c.encre};border-radius:${r(16)};padding:7px 0;text-align:center;background:linear-gradient(${fond}cc,${fond});color:${c.encre};margin:6px 0;font-size:14px">${esc(txt)}</div>`;
    const panneau = (x, st) => `<div style="background:${c.creme};border:3px solid ${c.encre};border-radius:${r(22)};box-shadow:${ombre};${st || ''}">${x}</div>`;
    ap.innerHTML = `<div style="position:relative;height:420px;border-radius:14px;overflow:hidden;background:linear-gradient(#bfe8a8,#8fd47a)">
      ${panneau(`<span style="color:${c.soleil}">●</span> 10h25 <span style="color:${c.soleil}">◉</span> 700`, `position:absolute;left:12px;top:10px;padding:5px 14px;font-size:14px;color:${c.encre}`)}
      ${panneau(T.menu.map((m, i) => bouton(MENU_NOMS[i], m, i === 0)).join(''), 'position:absolute;right:12px;top:10px;width:160px;padding:4px 10px')}
      <div style="position:absolute;left:24px;bottom:96px;background:${c.rose};border:3px solid ${c.encre};border-radius:${r(16)};padding:3px 14px;color:${c.encre};font-size:14px">Mamie Rose</div>
      ${panneau(`<div style="color:${c.encre};font-size:16px">Tu veux bien m'aider ?</div><div style="color:${c.doux};font-size:12px;margin-top:6px">Réponds avec A</div>`, 'position:absolute;left:12px;right:190px;bottom:14px;padding:14px 18px;height:62px')}
      <div style="position:absolute;left:160px;top:110px;width:150px">${panneau(bouton('Oui !', c.menthe, true) + bouton('Plus tard', c.gris, false), 'padding:2px 10px')}</div></div>`;
  }
  function dessiner() {
    reglages.innerHTML = '';
    const couleur = (v, maj) => el('input', {type: 'color', value: v, oninput: e => { maj(e.target.value); ch(); }});
    reglages.append(el('h2', {}, 'Thèmes tout prêts'), el('div', {class: 'outils'}, ...Object.keys(THEMES_PRETS).map(n => el('button', {class: 'b gris petit', onclick: () => {
        const p = THEMES_PRETS[n]; Object.assign(T.couleurs, p.couleurs); T.menu = p.menu.slice(); if (p.coins != null) T.coins = p.coins; ch(); dessiner(); }}, n))),
      el('h2', {}, 'Couleurs'), ...Object.entries(THEME_NOMS).map(([k, [n, a]]) => el('div', {class: 'f-ligne'}, el('label', {}, n), el('div', {}, couleur(T.couleurs[k], v => { T.couleurs[k] = v; }), ' ', el('span', {class: 'aide'}, a)))),
      el('h2', {}, 'Les boutons du menu'), el('div', {class: 'outils'}, ...T.menu.map((m, i) => el('label', {class: 'aide', style: 'text-align:center;width:70px'}, couleur(m, v => { T.menu[i] = v; }), el('br'), MENU_NOMS[i]))),
      el('h2', {}, 'Forme'), el('div', {class: 'f-ligne'}, el('label', {}, 'Coins'), el('input', {type: 'range', min: .2, max: 1.6, step: .1, value: T.coins, oninput: e => { T.coins = +e.target.value; ch(); }})),
      el('label', {}, el('input', {type: 'checkbox', checked: !!T.ombres, onchange: e => { T.ombres = e.target.checked; ch(); }}), ' une ombre sous les fenêtres'), el('br'),
      el('div', {class: 'f-ligne'}, el('label', {}, 'Style'), el('select', {onchange: e => { T.style = e.target.value; ch(); }}, ...[['cosy', 'Cosy : formes rondes, coutures, icônes dessinées'], ['pixel', 'Pixel art, comme Animone 2D']].map(([v, n]) => { const o = el('option', {value: v}, n); o.selected = T.style === v; return o; }))),
      el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => fenetreVersions('theme.json', () => onglet('theme'))}, 'Versions')));
  }
  z.append(el('h2', {class: 'titre'}, 'Thème des menus'), el('p', {class: 'aide'}, 'Les couleurs et la forme des menus du jeu (le menu d\'Animone 2D repris par menus2d.h, le Duel, les dialogues). Enregistrer en haut : les consoles le prennent au prochain lancement.'),
    el('div', {class: 'double', style: 'grid-template-columns:minmax(300px,440px) 1fr'}, reglages, el('div', {class: 'carte'}, el('h2', {}, 'Aperçu'), ap, el('p', {class: 'aide'}, 'Un aperçu approximatif : le jeu dessine ses fenêtres à sa façon, mais avec ces couleurs.'))));
  dessiner(); apercu();
};
