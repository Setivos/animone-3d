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
    const ctx = {change: () => { btn.disabled = false; }, redessiner: () => {}};
    const btn = el('button', {class: 'b', disabled: true, onclick: async () => {
      try { await dir('partie_modifier', {id: p.id, partie: s}); dire('Partie enregistrée.', true); btn.disabled = true; } catch (e) { dire(e.message, false); } }}, 'Enregistrer la partie');
    z.append(el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('parties')}, '← Toutes les parties'), el('h2', {class: 'titre', style: 'margin:0'}, p.nom),
        p.enligne ? el('span', {class: 'err'}, 'joue en ce moment : attendez qu\'il quitte le jeu pour changer sa partie') : ''),
      el('div', {class: 'outils'}, btn,
        el('button', {class: 'b gris', onclick: async () => { const c = prompt('Nouveau code à 4 chiffres pour ' + p.nom + ' :'); if (!c) return; try { await dir('partie_code', {id: p.id, code: c}); dire('Code changé.', true); } catch (e) { dire(e.message, false); } }}, 'Changer le code'),
        el('button', {class: 'b rouge', onclick: async () => { const n = prompt('Pour mettre cette partie à la corbeille, tapez son nom (' + p.nom + ') :'); if (!n) return; try { await dir('partie_supprimer', {id: p.id, nom: n}); dire('Partie mise à la corbeille (donnees/corbeille sur le NAS).', true); onglet('parties'); } catch (e) { dire(e.message, false); } }}, 'Supprimer')),
      el('div', {class: 'carte'}, el('h2', {}, 'La sauvegarde'), el('p', {class: 'aide'}, 'Argent, objets, équipe (Animones, niveaux, attaques), drapeaux de l\'histoire… L\'ancienne version est gardée dans donnees/historique/parties.'), objet(s, ctx, 0)),
      el('div', {class: 'carte'}, el('h2', {}, 'Son courrier'), p.courrier.length ? el('div', {}, ...p.courrier.slice().reverse().map(m => el('p', {}, el('b', {}, m.de || 'La Poste'), ' (' + quandTxt(m.t) + ') : ' + (m.texte || '') + (m.objets ? ' [' + objetsTxt(m.objets) + ']' : '') + (m.argent ? ' + ' + m.argent + ' pièces' : '')))) : el('p', {class: 'aide'}, 'Rien.')));
  }
};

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
  const ctx = {change: () => { btn.disabled = false; }, redessiner: () => {}};
  const btn = el('button', {class: 'b', disabled: true, onclick: async () => { try { await api('multi', Object.assign({action: 'reglages'}, g)); dire('Réglages enregistrés.', true); btn.disabled = true; } catch (e) { dire(e.message, false); } }}, 'Enregistrer les réglages');
  const t = el('table', {class: 't'});
  for (const x of r.renforts || []) t.append(el('tr', {}, el('td', {}, quandTxt(x.t)), el('td', {}, JSON.stringify(x).slice(0, 160))));
  z.append(el('h2', {class: 'titre'}, 'Jouer ensemble'),
    el('p', {class: 'aide'}, 'Rejoindre un ami (« Qui joue ? »), messages d\'arrivée, jouer à deux sur la même console, renfort pendant un combat difficile. rj_refus / rf_refus : les identifiants des parties qui ne veulent pas.'),
    el('div', {class: 'carte'}, objet(g, ctx, 0), btn),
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
        el('button', {class: 'b gris', onclick: () => faire({action: 'evenement', arreter: 1})}, 'Arrêter l\'événement forcé'))));
};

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

// ---------------------------------------------------------------- le tournoi scellé
PAGES.tournoi = async z => {
  const r = await dir('tournoi'), g = r.reglages;
  const faire = async c => { try { await dir('tournoi', c); dire('C\'est fait.', true); onglet('tournoi'); } catch (e) { dire(e.message, false); } };
  const ctx = {change: () => { btn.disabled = false; }, redessiner: () => {}};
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
