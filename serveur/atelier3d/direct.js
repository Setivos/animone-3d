/* direct.js : les pages en direct de l'atelier 3D (comme Animone 2D) : parties, santé, jouer ensemble, Maître du jeu, codes trésor, tournoi scellé */
'use strict';
const dir = (quoi, c) => api('atelier/direct', Object.assign({quoi}, c || {}));
const quandTxt = t => t ? new Date(t * 1000).toLocaleString('fr-FR', {day: 'numeric', month: 'short', hour: '2-digit', minute: '2-digit'}) : '—';
const objetsTxt = o => Object.entries(o || {}).map(([k, v]) => k + ':' + v).join(', ');
const objetsLire = t => { const o = {}; for (const x of String(t || '').split(',')) { const [k, n] = x.trim().split(':'); if (k) o[k.trim()] = parseInt(n) || 1; } return o; };
const champ1 = (t, e) => el('div', {class: 'f-ligne'}, el('label', {}, t), e);

// ---------------------------------------------------------------- les parties
PAGES.parties = async z => {
  const r = await dir('parties'); let choisies = new Set();
  z.append(el('h2', {class: 'titre'}, 'Parties'), el('p', {class: 'aide'}, 'Les parties en ligne des joueurs (sur le NAS). Une partie se change quand le joueur ne joue pas.'));
  const t = el('table', {class: 't'}, el('tr', {}, el('th', {}, ''), el('th', {}, 'Nom'), el('th', {}, 'Équipe'), el('th', {}, 'Badges'), el('th', {}, 'Argent'), el('th', {}, 'Vu'), el('th', {}, '')));
  for (const p of r.parties) t.append(el('tr', {},
    el('td', {}, el('input', {type: 'checkbox', onchange: e => { e.target.checked ? choisies.add(p.id) : choisies.delete(p.id); }})),
    el('td', {}, el('b', {}, p.nom), p.enligne ? el('div', {class: 'aide'}, '🟢 joue : ' + p.enligne) : ''),
    el('td', {}, p.equipe.map(m => (m.surnom || nomAnimone(m.animone)) + ' ' + m.niveau).join(', ')),
    el('td', {}, p.badges), el('td', {}, p.argent), el('td', {}, quandTxt(p.vu)),
    el('td', {}, el('button', {class: 'b gris petit', onclick: () => partieOuvrir(p)}, 'Ouvrir'))));
  z.append(el('div', {class: 'outils'}, el('button', {class: 'b', onclick: () => import2d(z)}, '⬇ Importer une partie d\'Animone 2D')));
  if (!r.parties.length) t.append(el('tr', {}, el('td', {class: 'aide', colspan: 7}, 'Pas encore de partie en ligne.')));
  const de = el('input', {type: 'text', value: 'La Poste'}), texte = el('textarea', {rows: 3}), obj = el('input', {type: 'text', placeholder: 'super-bulle:3, baie-douce:5', list: 'dl-objets'}), arg = el('input', {type: 'number', value: 0});
  z.append(el('div', {class: 'carte'}, t), el('div', {class: 'carte'}, el('h2', {}, 'Envoyer une lettre (avec des cadeaux)'),
    champ1('De', de), champ1('Texte', texte), champ1('Objets', obj), champ1('Argent', arg),
    el('div', {class: 'outils'},
      el('button', {class: 'b', onclick: async () => { try { const x = await dir('courrier', {ids: [...choisies], de: de.value, texte: texte.value, objets: objetsLire(obj.value), argent: +arg.value}); dire('Lettre envoyée à ' + x.n + ' partie(s).', true); } catch (e) { dire(e.message, false); } }}, 'Aux parties cochées'),
      el('button', {class: 'b gris', onclick: async () => { if (!confirm('Envoyer à toutes les parties ?')) return; try { const x = await dir('courrier', {ids: 'tous', de: de.value, texte: texte.value, objets: objetsLire(obj.value), argent: +arg.value}); dire('Lettre envoyée à ' + x.n + ' partie(s).', true); } catch (e) { dire(e.message, false); } }}, 'À tout le monde'))));
  async function partieOuvrir(p0) {
    const p = await dir('partie_lire', {id: p0.id}); z.innerHTML = '';
    const s = p.partie || {};
    const zs = el('div'), ctx = {change: () => { btn.disabled = false; }, redessiner: () => { zs.innerHTML = ''; zs.append(objet(s, ctx, 0)); }};
    ctx.redessiner();
    const btn = el('button', {class: 'b', disabled: true, onclick: async () => {
      try { await dir('partie_modifier', {id: p.id, partie: s}); dire('Partie enregistrée.', true); btn.disabled = true; } catch (e) { dire(e.message, false); } }}, 'Enregistrer la partie');
    z.append(el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('parties')}, '← Toutes les parties'), el('h2', {class: 'titre', style: 'margin:0'}, p.nom),
        p.enligne ? el('span', {class: 'err'}, 'joue en ce moment : attendez qu\'il quitte le jeu pour changer sa partie') : ''),
      el('div', {class: 'outils'}, btn,
        el('button', {class: 'b gris', onclick: async () => { const c = prompt('Nouveau code à 4 chiffres pour ' + p.nom + ' :'); if (!c) return; try { await dir('partie_code', {id: p.id, code: c}); dire('Code changé.', true); } catch (e) { dire(e.message, false); } }}, 'Changer le code'),
        el('button', {class: 'b rouge', onclick: async () => { const n = prompt('Pour mettre cette partie à la corbeille, tapez son nom (' + p.nom + ') :'); if (!n) return; try { await dir('partie_supprimer', {id: p.id, nom: n}); dire('Partie mise à la corbeille (donnees/corbeille sur le NAS).', true); onglet('parties'); } catch (e) { dire(e.message, false); } }}, 'Supprimer')),
      el('div', {class: 'carte'}, el('h2', {}, 'La sauvegarde'), el('p', {class: 'aide'}, 'Argent, objets, équipe (Animones, niveaux, attaques), drapeaux de l\'histoire… L\'ancienne version est gardée dans donnees/historique/parties.'), zs),
      el('div', {class: 'carte'}, el('h2', {}, 'Son courrier'), p.courrier.length ? el('div', {}, ...p.courrier.slice().reverse().map(m => el('p', {}, el('b', {}, m.de || 'La Poste'), ' (' + quandTxt(m.t) + ') : ' + (m.texte || '') + (m.objets ? ' [' + objetsTxt(m.objets) + ']' : '') + (m.argent ? ' + ' + m.argent + ' pièces' : '')))) : el('p', {class: 'aide'}, 'Rien.')));
  }
};

// ---------------------------------------------------------------- une partie d'Animone 2D -> Animone 3D (demande de steve, 2026-12-17 ; convertir2d.py)
function import2d(z) {
  z.innerHTML = ''; let source = null;
  const bilan = el('div'), liste = el('div');
  const adr = el('input', {type: 'text', placeholder: '192.168.1.20:8095', value: lsLire('atelier3d_nas2d', '')});
  const voir = async s => {
    bilan.innerHTML = ''; bilan.append(el('p', {class: 'aide'}, 'Conversion…'));
    let x; try { x = await api('atelier/import2d/voir', s); } catch (e) { bilan.innerHTML = ''; dire(e.message, false); return; }
    source = s; bilan.innerHTML = '';
    const b = x.bilan.bilan, nom = el('input', {type: 'text', value: x.nom, maxlength: 16}), code = el('input', {type: 'text', value: s.code || '', maxlength: 4, inputmode: 'numeric', placeholder: '4 chiffres'});
    const lignes = [['Équipe', b.equipe.join(', ')], ['Réserve', b.reserve + ' Animones'], ['Attrapés', b.attrapes], ['Badges', b.badges], ['Quêtes finies', b.quetes], ['Argent', b.argent],
      ['Bulles', b.bulles], ['Sac', b.objets + ' sortes d\'objets'], ['Cartes du Duel', b.cartesDuel], ['Meubles posés', b.meubles], ['Se réveille à', b.carte]];
    bilan.append(el('div', {class: 'carte'}, el('h2', {}, 'La partie de ' + x.nom), el('table', {class: 't'}, ...lignes.map(([k, v]) => el('tr', {}, el('td', {}, el('b', {}, k)), el('td', {}, v)))),
      ...x.bilan.notes.map(n => el('p', {class: 'aide'}, 'ℹ ' + n)), ...x.bilan.perdus.map(n => el('p', {class: 'err'}, 'Pas repris : ' + n)),
      el('h2', {style: 'margin-top:1em'}, 'La jouer dans Animone 3D'),
      el('p', {class: 'aide'}, 'En ligne : la partie est créée sur ce NAS ; dans le jeu, « Jouer en ligne », son nom, son code. En solo : le fichier remplace switch/animone3d/sauvegarde.json sur la carte SD (dossier de données d\'Animone 3D).'),
      champ1('Nom', nom), champ1('Code', code),
      el('div', {class: 'outils'}, el('button', {class: 'b', onclick: async () => {
        try { const c = await api('atelier/import2d/creer', Object.assign({}, source, {nom: nom.value, nouveau_code: code.value})); dire('Partie de ' + c.nom + ' créée dans Animone 3D.', true); onglet('parties'); } catch (e) { dire(e.message, false); } }}, 'Créer la partie en ligne'),
        el('button', {class: 'b gris', onclick: () => { const a = el('a', {href: URL.createObjectURL(new Blob([JSON.stringify(x.partie)], {type: 'application/json'})), download: 'sauvegarde.json'}); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 5000); }}, 'Télécharger pour jouer en solo'))));
  };
  z.append(el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('parties')}, '← Toutes les parties'), el('h2', {class: 'titre', style: 'margin:0'}, 'Importer une partie d\'Animone 2D')),
    el('p', {class: 'aide'}, 'Équipe, réserve, sac, Animopédia, quêtes, badges, dresseurs battus, jardin, maison, cartes du Duel… La partie d\'Animone 2D n\'est pas changée.'),
    el('div', {class: 'carte'}, el('h2', {}, 'Depuis le NAS d\'Animone 2D'), champ1('Adresse du serveur 2D', adr),
      el('div', {class: 'outils'}, el('button', {class: 'b gris', onclick: async () => {
        liste.innerHTML = ''; let l; try { l = (await api('atelier/import2d/liste', {adresse: adr.value})).parties; } catch (e) { dire(e.message, false); return; }
        lsEcrire('atelier3d_nas2d', adr.value);
        const t = el('table', {class: 't'});
        for (const p of l) { const code = el('input', {type: 'text', maxlength: 4, inputmode: 'numeric', placeholder: 'son code', style: 'width:6em'});
          t.append(el('tr', {}, el('td', {}, el('b', {}, p.nom), p.enligne ? el('div', {class: 'err'}, 'joue en ce moment : le convertir le déconnecterait') : ''), el('td', {}, p.resume), el('td', {}, code, ' ',
            el('button', {class: 'b petit', disabled: p.enligne, onclick: () => voir({adresse: adr.value, id: p.id, code: code.value})}, 'Convertir')))); }
        if (!l.length) t.append(el('tr', {}, el('td', {class: 'aide'}, 'Aucune partie sur ce NAS.')));
        liste.append(t); }}, 'Voir ses parties')), liste),
    el('div', {class: 'carte'}, el('h2', {}, 'Depuis un fichier'), el('p', {class: 'aide'}, 'sauvegarde.json ou profil-….json du dossier switch/animone de la carte SD, ou donnees/parties/….json de son NAS.'),
      el('input', {type: 'file', accept: '.json,application/json', onchange: async e => { const f = e.target.files[0]; if (f) voir({texte: await f.text()}); }})),
    bilan);
}

// ---------------------------------------------------------------- la santé du jeu
PAGES.sante = async z => {
  const r = await api('sante');
  z.append(el('h2', {class: 'titre'}, 'Santé du jeu'), el('p', {class: 'aide'}, 'Les bilans envoyés par les consoles toutes les 5 minutes (images par seconde, à-coups, démarrage), et les plantages (boîte noire).'));
  const t = el('table', {class: 't'}, el('tr', {}, ...['Appareil', 'Plateforme', 'Version', 'Joueur', 'Images/s', 'Lent', 'À-coups', 'Démarrage', 'Vu'].map(x => el('th', {}, x))));
  for (const [k, a] of Object.entries(r.appareils || {}).sort((x, y) => (y[1].vu || 0) - (x[1].vu || 0))) {
    const b = (a.bilans || [])[a.bilans.length - 1] || {};
    const moy = a.bilans.length ? (a.bilans.reduce((s, x) => s + (x.fps || 0), 0) / a.bilans.length).toFixed(1) : '—';
    t.append(el('tr', {}, el('td', {}, k), el('td', {}, a.plateforme), el('td', {}, a.version), el('td', {}, a.joueur || ''), el('td', {}, moy + ' (moy.)'),
      el('td', {}, b.fpsLent != null ? b.fpsLent : '—'), el('td', {}, b.acoups != null ? b.acoups : '—'), el('td', {}, b.demarrage ? (b.demarrage / 1000).toFixed(1) + ' s' : '—'), el('td', {}, quandTxt(a.vu))));
  }
  const pl = el('div');
  for (const x of (r.plantages || []).slice().reverse()) pl.append(el('details', {}, el('summary', {}, quandTxt(x.t) + ' · ' + x.plateforme + ' · version ' + x.version + ' · ' + x.appareil),
    el('pre', {style: 'white-space:pre-wrap;font-size:.85em;background:#f4ede2;padding:.6em;border-radius:.4em'}, x.rapport)));
  if (!(r.plantages || []).length) pl.append(el('p', {class: 'aide'}, 'Aucun plantage reçu. 🎉'));
  z.append(el('div', {class: 'carte'}, el('h2', {}, 'Les appareils'), t),
    el('div', {class: 'carte'}, el('h2', {}, 'Les plantages'), el('p', {class: 'aide'}, 'Sur Switch, l\'adresse « jeu+0x… » se lit avec addr2line sur l\'animone3d.elf de la même Release.'), pl));
};

// ---------------------------------------------------------------- jouer ensemble
PAGES.multi = async z => {
  const r = await api('multi', {}), g = r.reglages;
  const zg = el('div'), ctx = {change: () => { btn.disabled = false; }, redessiner: () => { zg.innerHTML = ''; zg.append(objet(g, ctx, 0)); }};
  ctx.redessiner();
  const btn = el('button', {class: 'b', disabled: true, onclick: async () => { try { await api('multi', Object.assign({action: 'reglages'}, g)); dire('Réglages enregistrés.', true); btn.disabled = true; } catch (e) { dire(e.message, false); } }}, 'Enregistrer les réglages');
  const t = el('table', {class: 't'});
  for (const x of r.renforts || []) t.append(el('tr', {}, el('td', {}, quandTxt(x.t)),
    el('td', {}, el('b', {}, x.de || '?'), ' a appelé ', el('b', {}, (x.mon || '?') + (x.niv ? ' (niv. ' + x.niv + ')' : '')), ' de ', el('b', {}, x.ami || '?'),
      x.carte ? ' · ' + ((IDX.cartes.find(c => c.id === x.carte) || {}).nom || x.carte) : '')));
  if (!(r.renforts || []).length) t.append(el('tr', {}, el('td', {class: 'aide'}, 'Pas encore de renfort.')));
  { let d = $('dl-parties'); if (!d) { d = el('datalist', {id: 'dl-parties'}); document.body.append(d); }      // les joueurs, pour « … qui refusent »
    d.innerHTML = r.parties.map(p => `<option value="${esc(p.id)}">${esc(p.nom)}</option>`).join(''); }
  z.append(el('h2', {class: 'titre'}, 'Jouer ensemble'),
    el('p', {class: 'aide'}, 'Rejoindre un ami (« Qui joue ? »), messages d\'arrivée, jouer à deux sur la même console, renfort pendant un combat difficile.'),
    el('div', {class: 'carte'}, zg, btn),
    el('div', {class: 'carte'}, el('h2', {}, 'Les derniers renforts'), t, el('button', {class: 'b gris petit', onclick: async () => { await api('multi', {action: 'oublier'}); onglet('multi'); }}, 'Oublier la liste')),
    el('div', {class: 'carte'}, el('h2', {}, 'Les parties'), el('p', {}, ...r.parties.map(p => el('span', {class: 'tag', style: 'margin:.15em'}, (p.enligne ? '🟢 ' : '') + p.nom + ' · ' + p.id)))));
};

// ---------------------------------------------------------------- le Maître du jeu
PAGES.mj = async z => {
  const r = await dir('mj');
  const carte = el('input', {type: 'text', list: 'dl-cartes', placeholder: 'carte'}), met = el('select', {}, ...['beau', 'pluie', 'orage', 'neige', 'brume', 'vent', 'aucune'].map(m => el('option', {}, m))), min = el('input', {type: 'number', value: 30, style: 'width:6em'});
  const evt = el('select', {}, ...r.evenements.map(e => el('option', {value: e.id}, e.nom || e.id))), carte2 = el('input', {type: 'text', list: 'dl-cartes', placeholder: 'carte'}), min2 = el('input', {type: 'number', value: 30, style: 'width:6em'});
  const faire = async c => { try { await dir('mj', c); dire('C\'est fait.', true); onglet('mj'); } catch (e) { dire(e.message, false); } };
  z.append(el('h2', {class: 'titre'}, 'Maître du jeu'), el('p', {class: 'aide'}, 'Qui joue en ce moment, et la météo ou un événement en direct sur une carte.'),
    el('div', {class: 'carte'}, el('h2', {}, 'En ligne'), r.joueurs.length ? el('p', {}, ...r.joueurs.map(j => el('span', {class: 'tag', style: 'margin:.15em'}, '🟢 ' + j.nom + ' · ' + (j.lieu || j.carte)))) : el('p', {class: 'aide'}, 'Personne ne joue en ce moment.')),
    el('div', {class: 'carte'}, el('h2', {}, 'Météo'), el('div', {class: 'outils'}, carte, met, min, 'minutes', el('button', {class: 'b', onclick: () => faire({action: 'meteo', carte: carte.value, meteo: met.value, minutes: +min.value})}, 'Lancer')),
      el('p', {class: 'aide'}, Object.entries(r.meteos).map(([k, v]) => k + ' : ' + v.meteo + ' (encore ' + Math.round(v.reste / 60) + ' min)').join(' · ') || 'Aucune météo forcée.')),
    el('div', {class: 'carte'}, el('h2', {}, 'Événement'), el('p', {}, r.evenement ? '🎉 En cours : ' + r.evenement.nom + ' — ' + r.evenement.texte : 'Pas d\'événement en ce moment.'),
      el('div', {class: 'outils'}, evt, carte2, min2, 'minutes', el('button', {class: 'b', onclick: () => faire({action: 'evenement', id: evt.value, carte: carte2.value, minutes: +min2.value})}, 'Lancer'),
        el('button', {class: 'b gris', onclick: () => faire({action: 'evenement', arreter: 1})}, 'Arrêter l\'événement forcé'))),
    mjLegendaire(r, faire), mjProgramme(r, faire));
};
/* le légendaire, tout de suite sur une carte (proposition 13 de steve) */
function mjLegendaire(r, faire) {
  const carte = el('input', {type: 'text', list: 'dl-cartes', placeholder: 'carte'}), min = el('input', {type: 'number', value: 60, style: 'width:6em'});
  const lg = r.legendaire;
  return el('div', {class: 'carte'}, el('h2', {}, '✨ Légendaire'),
    el('p', {}, lg ? (lg.pris ? 'Celui de ce cycle (' + nomAnimone(lg.esp) + ') est déjà attrapé.' : nomAnimone(lg.esp) + ' rôde en ce moment : ' + (lg.zone || '?') + '.') : 'Le légendaire est éteint (Monde vivant).'),
    el('div', {class: 'outils'}, carte, min, 'minutes', el('button', {class: 'b', onclick: () => faire({action: 'legendaire', carte: carte.value, minutes: +min.value})}, 'Le faire venir ici')));
}
/* le calendrier du Maître du jeu : une météo, un événement (une invasion…) ou le légendaire à une date et une heure */
const MJ_ACTIONS = {evenement: '🎉 Événement', meteo: '⛅ Météo', legendaire: '✨ Légendaire'};
function mjProgramme(r, faire) {
  const quand = el('input', {type: 'datetime-local'}), act = el('select', {}, ...Object.entries(MJ_ACTIONS).map(([k, v]) => el('option', {value: k}, v)));
  const evt = el('select', {}, ...r.evenements.map(e => el('option', {value: e.id}, e.nom || e.id))), met = el('select', {}, ...['beau', 'pluie', 'orage', 'neige', 'brume', 'vent'].map(m => el('option', {}, m)));
  const carte = el('input', {type: 'text', list: 'dl-cartes', placeholder: 'carte'}), min = el('input', {type: 'number', value: 60, style: 'width:6em'}), nom = el('input', {type: 'text', placeholder: 'Nom (facultatif) : « Invasion de Noël »'});
  const d = new Date(Date.now() + 3600e3); d.setMinutes(0, 0, 0);
  quand.value = new Date(d - d.getTimezoneOffset() * 60e3).toISOString().slice(0, 16);
  const vis = () => { evt.hidden = act.value !== 'evenement'; met.hidden = act.value !== 'meteo'; }; act.onchange = vis; vis();
  const nomEvt = id => (r.evenements.find(e => e.id === id) || {}).nom || id;
  const ligne = x => MJ_ACTIONS[x.faire.action] + (x.faire.action === 'evenement' ? ' ' + nomEvt(x.faire.id) : x.faire.action === 'meteo' ? ' ' + x.faire.meteo : '') +
    ' sur ' + (x.faire.carte || '?') + ', ' + (x.faire.minutes || 30) + ' min' + (x.nom ? ' — « ' + x.nom + ' »' : '');
  const t = el('table', {class: 't'});
  for (const x of r.programme) t.append(el('tr', {}, el('td', {}, quandTxt(x.t)), el('td', {}, ligne(x)),
    el('td', {}, el('button', {class: 'b gris petit', onclick: () => faire({action: 'deprogrammer', n: x.n})}, 'Retirer'))));
  if (!r.programme.length) t.append(el('tr', {}, el('td', {class: 'aide'}, 'Rien de programmé.')));
  return el('div', {class: 'carte'}, el('h2', {}, '📅 Programmer'),
    el('p', {class: 'aide'}, 'Le serveur lance l\'action tout seul à l\'heure dite (même si l\'atelier est fermé). On la voit aussi dans le 📅 Calendrier.'),
    el('div', {class: 'outils'}, quand, act, evt, met, carte, min, 'minutes'), el('div', {class: 'outils'}, nom,
      el('button', {class: 'b', onclick: () => faire({action: 'programmer', quand: quand.value, nom: nom.value,
        faire: {action: act.value, id: evt.value, meteo: met.value, carte: carte.value, minutes: +min.value}})}, 'Programmer')), t,
    r.faits.length ? el('p', {class: 'aide'}, 'Déjà lancés : ' + r.faits.slice(0, 6).map(x => quandTxt(x.quand) + ' ' + ligne(x) + ' (' + x.bilan + ')').join(' · ')) : '');
}

// ---------------------------------------------------------------- les codes trésor (imprimés en QR code)
PAGES.tresors = async z => {
  const r = await dir('tresors');
  const n = {nom: 'Trésor', code: '', indice: '', texte: '', objets: '', argent: 0, oeuf: '', max: 0, actif: true};
  const f = Object.fromEntries(Object.keys(n).map(k => [k, typeof n[k] === 'boolean' ? el('input', {type: 'checkbox', checked: n[k]}) : el('input', {type: typeof n[k] === 'number' ? 'number' : 'text', value: n[k], list: k === 'objets' ? 'dl-objets' : k === 'oeuf' ? 'dl-animones' : null})]));
  const lire = () => ({nom: f.nom.value, code: f.code.value, indice: f.indice.value, texte: f.texte.value, objets: objetsLire(f.objets.value), argent: +f.argent.value, oeuf: f.oeuf.value, max: +f.max.value, actif: f.actif.checked});
  const t = el('table', {class: 't'}, el('tr', {}, ...['Code', 'Nom', 'Cadeaux', 'Trouvé par', ''].map(x => el('th', {}, x))));
  for (const x of r.tresors) t.append(el('tr', {}, el('td', {}, el('b', {}, x.code), x.actif ? '' : el('div', {class: 'aide'}, 'désactivé')), el('td', {}, x.nom, el('div', {class: 'aide'}, x.indice)),
    el('td', {}, [objetsTxt(x.objets), x.argent ? x.argent + ' pièces' : '', x.oeuf ? 'œuf de ' + nomAnimone(x.oeuf) : ''].filter(Boolean).join(' · ')),
    el('td', {}, x.trouve.join(', ') || '—', x.max ? el('div', {class: 'aide'}, 'au plus ' + x.max) : ''),
    el('td', {}, el('a', {class: 'b gris petit', href: '/tresor/' + x.code, target: '_blank'}, 'Page'), ' ',
      el('button', {class: 'b gris petit', onclick: () => { Object.keys(n).forEach(k => { if (k === 'actif') f[k].checked = x.actif; else f[k].value = k === 'objets' ? objetsTxt(x.objets) : (x[k] == null ? '' : x[k]); }); }}, 'Modifier'), ' ',
      el('button', {class: 'b gris petit', onclick: async () => { await dir('tresors', {action: 'remettre', code: x.code}); onglet('tresors'); }}, 'Remettre à trouver'), ' ',
      el('button', {class: 'b gris petit', onclick: async () => { if (confirm('Supprimer le trésor ' + x.code + ' ?')) { await dir('tresors', {action: 'supprimer', code: x.code}); onglet('tresors'); } }}, '✕'))));
  z.append(el('h2', {class: 'titre'}, 'Codes trésor'),
    el('p', {class: 'aide'}, 'Un code (ou la page /tresor/<code>, à imprimer en QR code et cacher dans la maison) : le joueur le tape dans « Aventures → Code trésor » et reçoit les cadeaux par courrier.'),
    el('div', {class: 'carte'}, t),
    el('div', {class: 'carte'}, el('h2', {}, 'Créer ou modifier un trésor'), ...Object.keys(n).map(k => champ1({nom: 'Nom', code: 'Code (vide = tiré au sort)', indice: 'Indice', texte: 'Texte de la lettre', objets: 'Objets (objet:nombre, …)', argent: 'Argent', oeuf: 'Un œuf de…', max: 'Combien de joueurs au plus (0 = tous)', actif: 'Actif'}[k], f[k])),
      el('button', {class: 'b', onclick: async () => { try { const x = await dir('tresors', {action: 'creer', tresor: lire()}); dire('Trésor ' + (x.code || '') + ' enregistré.', true); onglet('tresors'); } catch (e) { dire(e.message, false); } }}, 'Enregistrer le trésor')));
};

// ---------------------------------------------------------------- les photos du village (album.h : le panneau du Village des Joueurs)
PAGES.photos = async z => {
  const r = await api('photos', {});
  const g = el('div', {class: 'photos-grille'});
  for (const x of r.photos) g.append(el('div', {class: 'carte photo-carte'},
    el('img', {src: '/api/jeu/photo/' + x.n, alt: x.lieu, loading: 'lazy'}),
    el('div', {}, el('b', {}, x.nom), ' · ', x.lieu, ' · ', x.jour, ' · ♥ ', String(x.aime)),
    el('button', {class: 'b gris petit', onclick: async () => { if (confirm('Retirer cette photo du panneau du village ?')) { await api('photos', {retirer: x.n}); onglet('photos'); } }}, 'Retirer')));
  z.append(el('h2', {class: 'titre'}, 'Photos du village'),
    el('p', {class: 'aide'}, 'Les photos que les joueurs partagent depuis leur album (« A : partager au village »). Elles sont au panneau des photos du Village des Joueurs, avec leurs cœurs. Les 60 dernières sont gardées ; « Retirer » enlève une photo pour tout le monde.'),
    r.photos.length ? g : el('p', {}, 'Aucune photo partagée pour l\'instant.'));
};

// ---------------------------------------------------------------- le tournoi scellé
PAGES.tournoi = async z => {
  const r = await dir('tournoi'), g = r.reglages;
  const faire = async c => { try { await dir('tournoi', c); dire('C\'est fait.', true); onglet('tournoi'); } catch (e) { dire(e.message, false); } };
  const ctx = {change: () => { btn.disabled = false; }, redessiner: () => onglet('tournoi'), champs: CHAMPS_TOURNOI};
  const btn = el('button', {class: 'b', disabled: true, onclick: () => faire(Object.assign({action: 'reglages'}, g))}, 'Enregistrer les réglages');
  const c = r.cours;
  z.append(el('h2', {class: 'titre'}, 'Tournoi scellé'), el('p', {class: 'aide'}, 'Inscriptions dans la semaine, le tournoi se joue le ' + (r.jours && r.jours[g.jour] || 'jour choisi') + ' : boosters et rondes suisses (Duel d\'Animones).'),
    el('div', {class: 'carte'}, el('h2', {}, 'Le tournoi du ' + r.date + ' (' + r.phase + ')'),
      c ? el('div', {}, el('p', {}, c.inscrits.length + ' inscrit(s), cagnotte : ' + c.cagnotte + ' pièces' + (c.raison ? ' · ' + c.raison : '')),
        el('table', {class: 't'}, ...c.inscrits.map(i => el('tr', {}, el('td', {}, i.nom), el('td', {}, i.paye + ' pièces'), el('td', {}, el('button', {class: 'b gris petit', onclick: () => { if (confirm('Retirer ' + i.nom + ' (son inscription lui est rendue) ?')) faire({action: 'retirer', id: i.id}); }}, 'Retirer'))))),
        c.classement.length ? el('p', {}, 'Classement : ' + c.classement.map((x, k) => (k + 1) + '. ' + (x.nom || x)).join(', ')) : '',
        el('div', {class: 'outils'}, el('button', {class: 'b gris', onclick: () => { const x = prompt('Pourquoi l\'annuler ? (les inscriptions sont rendues)'); if (x !== null) faire({action: 'annuler', raison: x}); }}, 'Annuler le tournoi'),
          el('button', {class: 'b gris', onclick: () => faire({action: 'clore'})}, 'Clore maintenant')))
        : el('p', {class: 'aide'}, 'Pas encore d\'inscrit.')),
    el('div', {class: 'carte'}, el('h2', {}, 'Réglages'), objet(g, ctx, 0), btn),
    el('div', {class: 'carte'}, el('h2', {}, 'Les tournois passés'), ...r.historique.map(h => el('p', {}, el('b', {}, h.date), ' · ' + h.etat + ' · ' + h.inscrits + ' inscrit(s)' + (h.classement.length ? ' · 1er : ' + (h.classement[0].nom || h.classement[0]) : '') + (h.raison ? ' · ' + h.raison : '')))));
};
