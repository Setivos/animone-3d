/* ambiances.js — la page « Ambiances et musiques » de l'atelier (steve, 2026-12-23 : « une ambiance par saison et par lieu, et des sons pour la ferme,
   l'arcade et les cartes ») : contenu/sons3d.json, lu par source/ambiance3d.h et source/bruits.h. AMBI.va refait le choix du jeu (regleVa) : garder les deux pareils.
   En haut, on choisit un lieu, une saison, une heure et un temps : la page joue ce que les joueurs entendront, avec les réglages pas encore enregistrés. */
'use strict';
const AMBI = {
  meteos: [['', 'Tous les temps'], ['beau', 'Beau temps'], ['pluie', 'Pluie (et orage)'], ['orage', 'Orage seulement'], ['neige', 'Neige'], ['brume', 'Brume'], ['vent', 'Vent']],
  moments: [['', 'Jour et nuit'], ['jour', 'Le jour'], ['nuit', 'La nuit']],
  groupes: [['ambiance', '🌬 Fonds d\'ambiance (en boucle)'], ['dehors', '🐦 Dehors'], ['ferme', '🥕 La ferme'], ['arcade', '🕹 La salle d\'arcade'], ['cartes', '🃏 Le jeu de cartes']],
  va(r, i) {
    if (r.actif === false) return false;
    if ((r.lieux || []).length && !r.lieux.includes(i.lieu)) return false;
    if ((r.saisons || []).length && !r.saisons.some(s => i.saisons.includes(s))) return false;
    if (r.moment && r.moment !== i.moment) return false;
    return !r.meteo || r.meteo === (i.meteo || 'beau') || (r.meteo === 'pluie' && i.meteo === 'orage');
  },
  /* ce qui joue en ce moment dans la page : des <audio> en boucle, et une minuterie par règle de petits sons */
  sons: [], minuteries: [],
  taire() { for (const a of this.sons) { a.pause(); a.src = ''; } for (const t of this.minuteries) clearTimeout(t); this.sons = []; this.minuteries = []; },
  jouer(src, vol, boucle) { const a = new Audio(src); a.volume = Math.max(0, Math.min(1, vol)); a.loop = !!boucle; a.play().catch(() => {}); this.sons.push(a); if (!boucle) a.onended = () => { this.sons = this.sons.filter(x => x !== a); }; return a; },
};
window.addEventListener('hashchange', () => { if (!location.hash.startsWith('#ambiances')) AMBI.taire(); });

PAGES.ambiances = async z => {
  AMBI.taire();
  const F = 'sons3d.json', f = await ouvrir(F), D = f.donnees, t0 = Date.now();
  let r = await api('atelier/sons'); let saisons = [];
  try { saisons = ((await api('atelier/lire', {chemin: 'saisons3d.json'})).donnees.saisons || []).map(s => [s.id, s.nom || s.id]); } catch (e) { /* sans saisons */ }
  for (const k of ['musiques', 'ambiances', 'lieux']) if (!Array.isArray(D[k])) D[k] = [];
  for (const k of ['volumes', 'moments', 'bruits', 'musiquesDuJeu']) if (!D[k] || typeof D[k] !== 'object') D[k] = {};
  const lieux = () => D.lieux.map(l => [l.id, l.nom || l.id]);
  const nomMus = m => D.musiquesDuJeu[m] || m, musiques = () => r.musiques.map(m => [m, nomMus(m)]).sort((a, b) => a[1].localeCompare(b[1], 'fr'));
  const nomBruit = b => (D.bruits[b] || {}).nom || b, groupe = g => Object.keys(D.bruits).filter(b => D.bruits[b].groupe === g);
  const urlMus = m => '/musiques/' + m + '.ogg', urlBruit = b => { const p = r.perso.find(x => x.replace(/\.(ogg|wav)$/, '') === b); return p ? '/sons/perso/' + p + '?t=' + t0 : '/sons/' + b + '.ogg'; };
  const change = () => { changer(F); simuler(false); };

  /* ▶ / ⏸ pour un fichier */
  const ecouter = (src, vol) => { let a = null; const b = el('button', {class: 'b gris petit', title: 'Écouter', onclick: () => {
    if (a && !a.paused) { a.pause(); b.textContent = '▶'; return; }
    a = AMBI.jouer(src(), vol ? vol() : .7); b.textContent = '⏸'; a.onended = a.onpause = () => { b.textContent = '▶'; }; }}, '▶'); return b; };
  const choix = (v, l, maj) => champChoix(v || '', l, maj);
  const puces = (o, cle, l, vide) => { const zz = el('div', {class: 'f-puces'}); const des = () => { zz.innerHTML = ''; const s = o[cle] = o[cle] || [];
    zz.append(el('button', {class: 'b petit' + (s.length ? ' gris' : ''), onclick: () => { o[cle] = []; change(); des(); }}, vide),
      ...l.map(([id, nom]) => el('button', {class: 'b petit' + (s.includes(id) ? '' : ' gris'), onclick: () => { o[cle] = s.includes(id) ? s.filter(x => x !== id) : [...s, id]; change(); des(); }}, nom))); }; des(); return zz; };
  const ligne = (nom, ...c) => el('div', {class: 'f-ligne'}, el('label', {}, nom), el('div', {style: 'flex:1;min-width:0'}, ...c));
  const curseur = (o, cle, def, max, u) => champNombre(o[cle] === undefined ? def : o[cle], {min: 0, max, pas: .05, u}, v => { o[cle] = v; change(); });
  const resumeR = x => { const n = (l, s, v) => (s || []).length ? s.map(i => (l.find(q => q[0] === i) || [i, i])[1]).join(', ') : v;
    return [n(lieux(), x.lieux, 'partout'), n(saisons, x.saisons, ''), (AMBI.moments.find(m => m[0] && m[0] === x.moment) || [])[1], (AMBI.meteos.find(m => m[0] && m[0] === x.meteo) || [])[1]].filter(Boolean).join(' · '); };

  // ------------------------------------------------------------ écouter un endroit
  const ici = {lieu: (D.lieux.find(l => l.id === 'village') || D.lieux[0] || {}).id || '', saison: 'printemps', moment: 'jour', meteo: ''}, dit = el('div', {class: 'aide', id: 'ambi-dit'}); let joue = false;
  const etat = () => ({lieu: ici.lieu, saisons: ici.saison ? ici.saison.split(',') : [], moment: ici.moment, meteo: ici.meteo});
  function simuler(relancer) {
    const i = etat(), m = D.musiques.find(x => AMBI.va(x, i) && x.musique), a = D.ambiances.filter(x => AMBI.va(x, i) && (x.boucle || (x.sons || []).length));
    dit.innerHTML = ''; dit.append(el('div', {}, '🎵 ', el('b', {}, m ? nomMus(m.musique) : 'la musique composée par le jeu'), m ? ' (règle « ' + (m.nom || '?') + ' »)' : ''),
      el('div', {}, '🌬 ', a.length ? a.map(x => x.nom || nomBruit(x.boucle)).join(', ') : 'aucun son d\'ambiance'));
    if (!joue && !relancer) return;
    AMBI.taire(); if (!joue) return;
    const v = k => D.volumes[k] === undefined ? 1 : D.volumes[k], bv = b => ((D.bruits[b] || {}).vol === undefined ? 1 : D.bruits[b].vol);
    if (m) AMBI.jouer(urlMus(m.musique), .55 * v('musique'), true);
    for (const x of a) {
      const vol = (x.vol === undefined ? 1 : x.vol) * v('ambiance') * .7;
      if (x.boucle && D.bruits[x.boucle]) AMBI.jouer(urlBruit(x.boucle), vol * bv(x.boucle), true);
      if ((x.sons || []).length) { const k = AMBI.minuteries.length; AMBI.minuteries.push(0);
        const suivant = p => { const de = Math.max(.5, x.de || 5), at = de + Math.random() * Math.max(0, (x.a || 12) - de); AMBI.minuteries[k] = setTimeout(() => { const s = x.sons[Math.floor(Math.random() * x.sons.length)];
          if (D.bruits[s]) AMBI.jouer(urlBruit(s), vol * bv(s) * v(D.bruits[s].groupe) * (.45 + Math.random() * .55)); suivant(); }, (p ? at * .3 : at) * 1000); }; suivant(true); }
    }
  }
  const bJoue = el('button', {class: 'b', id: 'ambi-ecouter', onclick: () => { joue = !joue; bJoue.textContent = joue ? '⏸ Arrêter' : '▶ Écouter cet endroit'; simuler(true); }}, '▶ Écouter cet endroit');
  const lesSaisons = [['', 'Aucune'], ...saisons.map(([i, n]) => { const h = i === 'noel' || i === 'nouvel-an' ? ',hiver' : i === 'halloween' || i === 'lanternes' ? ',automne' : i === 'paques' ? ',printemps' : ''; return [i + h, n]; })];
  const maj = k => v => { ici[k] = v; simuler(true); };
  z.append(el('h2', {class: 'titre'}, 'Ambiances et musiques'),
    el('p', {class: 'aide'}, 'La musique et les sons d\'ambiance selon le lieu, la saison, l\'heure et le temps, et les petits sons de la ferme, de l\'arcade et des cartes. Les joueurs reçoivent les changements après « Publier ».'),
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('sons')}, '🎵 Envoyer une musique, les bruitages, les cris'), el('button', {class: 'b gris petit', onclick: () => onglet('saisons')}, '🍂 Dates des saisons'),
      el('button', {class: 'b gris petit', onclick: () => fenetreVersions(F, () => onglet('ambiances'))}, 'Versions')),
    el('div', {class: 'carte'}, el('h2', {}, '👂 Qu\'entend-on ici ?'), el('div', {class: 'outils'}, choix(ici.lieu, lieux(), maj('lieu')), choix(ici.saison, lesSaisons, maj('saison')),
      choix(ici.moment, AMBI.moments.slice(1), maj('moment')), choix(ici.meteo, [['', 'Beau temps'], ...AMBI.meteos.slice(2).map(([i, n]) => [i, n.replace(/ \(.*| seulement/, '')])], maj('meteo')), bJoue), dit));

  // ------------------------------------------------------------ des listes de règles
  function regles(titre, aide, cle, entete, corps, neuf) {
    const zone = el('div', {}), carte = el('div', {class: 'carte', id: 'ambi-' + cle}, el('h2', {}, titre), el('p', {class: 'aide'}, aide), zone), L = D[cle]; let ouvert = -1;
    const des = () => {
      zone.innerHTML = '';
      L.forEach((x, i) => {
        const bouge = s => e => { e.preventDefault(); if (i + s < 0 || i + s >= L.length) return; [L[i], L[i + s]] = [L[i + s], L[i]]; ouvert = -1; change(); des(); }, tete = el('span', {style: 'flex:1;min-width:0'});
        const titreR = () => { tete.innerHTML = ''; tete.append(el('b', {style: x.actif === false ? 'opacity:.5;text-decoration:line-through' : ''}, x.nom || '(sans nom)'), el('span', {class: 'aide'}, '  ' + entete(x))); }; titreR();
        const d = el('details', {class: 'f-tab-el', style: 'display:block;padding:.35em .6em', open: i === ouvert}, el('summary', {style: 'display:flex;gap:.5em;align-items:center;cursor:pointer'}, tete,
          el('button', {class: 'b gris petit', title: 'Plus haut', onclick: bouge(-1)}, '▲'), el('button', {class: 'b gris petit', title: 'Plus bas', onclick: bouge(1)}, '▼'),
          el('button', {class: 'b gris petit', title: 'Enlever', onclick: e => { e.preventDefault(); if (!confirm('Enlever « ' + (x.nom || '') + ' » ?')) return; L.splice(i, 1); ouvert = -1; change(); des(); }}, '✕')));
        const remplir = () => { if (d.childElementCount > 1) return; const c = el('div', {style: 'padding:.5em 0'}, ligne('Nom', el('input', {type: 'text', value: x.nom || '', oninput: e => { x.nom = e.target.value; change(); }})), ...corps(x));
          c.addEventListener('input', titreR); c.addEventListener('click', titreR); c.addEventListener('change', titreR); d.append(c); };
        d.ontoggle = () => { if (d.open) remplir(); }; if (i === ouvert) remplir(); zone.append(d);
      });
      zone.append(el('button', {class: 'b petit', style: 'margin-top:.6em', onclick: () => { L.unshift(neuf()); ouvert = 0; change(); des(); }}, '+ Ajouter en haut'));
    };
    des(); return carte;
  }
  const quand = x => [ligne('Où', puces(x, 'lieux', lieux(), 'Partout')), ligne('Saisons', puces(x, 'saisons', saisons, 'Toute l\'année')),
    ligne('Quand', choix(x.moment, AMBI.moments, v => { x.moment = v; change(); }), ' ', choix(x.meteo, AMBI.meteos, v => { x.meteo = v; change(); })),
    ligne('Active', caseOuiNon(x.actif !== false, v => { if (v) delete x.actif; else x.actif = false; change(); }))];
  const choixSon = (x, cle, l, src, vide) => { const zz = el('span', {class: 'f-paire'}, choix(x[cle], vide ? [['', vide], ...l] : l, v => { x[cle] = v; change(); }), ecouter(() => src(x[cle]))); return zz; };
  z.append(regles('🎵 Les musiques', 'La première règle qui va donne la musique : les fêtes et la pluie en haut, le cas général en bas. Une carte peut avoir sa musique à elle (Cartes → Réglages → Musique) : elle passe avant.', 'musiques',
    x => '♪ ' + nomMus(x.musique || '') + ' — ' + resumeR(x), x => [ligne('Musique', choixSon(x, 'musique', musiques(), urlMus)), ...quand(x)], () => ({nom: 'Nouvelle règle', musique: r.musiques[0] || '', lieux: [], saisons: [], moment: '', meteo: ''})));

  // ------------------------------------------------------------ les ambiances
  const petits = x => { const zz = el('div', {class: 'f-puces'}); const des = () => { zz.innerHTML = ''; x.sons = x.sons || [];
    x.sons.forEach((s, i) => zz.append(el('span', {class: 'f-puce'}, nomBruit(s), ' ', ecouter(() => urlBruit(s)), el('button', {title: 'Enlever', onclick: () => { x.sons.splice(i, 1); change(); des(); }}, '✕'))));
    zz.append(el('select', {onchange: e => { if (e.target.value) { x.sons.push(e.target.value); change(); des(); } }}, el('option', {value: ''}, '+ Ajouter un son'),
      ...AMBI.groupes.slice(1).map(([g, n]) => el('optgroup', {label: n}, ...groupe(g).map(b => el('option', {value: b}, nomBruit(b))))))); }; des(); return zz; };
  z.append(regles('🌬 Les sons d\'ambiance', 'Toutes les règles qui vont s\'entendent ensemble (six fonds au plus à la fois) : un fond en boucle, des petits sons de temps en temps, ou les deux.', 'ambiances',
    x => [x.boucle && nomBruit(x.boucle), (x.sons || []).length && (x.sons.length > 1 ? x.sons.length + ' petits sons' : nomBruit(x.sons[0]))].filter(Boolean).join(' + ') + ' — ' + resumeR(x),
    x => [ligne('Fond en boucle', choixSon(x, 'boucle', groupe('ambiance').map(b => [b, nomBruit(b)]), urlBruit, '(aucun)')), ligne('Volume', curseur(x, 'vol', 1, 2)),
      ligne('Au bord de l\'eau', caseOuiNon(x.pres === 'eau', v => { x.pres = v ? 'eau' : ''; change(); }), el('div', {class: 'f-aide-champ'}, 'Oui : on l\'entend seulement près de l\'eau, de plus en plus fort.')),
      ligne('Petits sons', petits(x)), ligne('Un petit son toutes les', champNombre(x.de || 5, {min: .5, max: 120, pas: .5, u: 'secondes au moins'}, v => { x.de = v; change(); }), champNombre(x.a || 12, {min: .5, max: 240, pas: .5, u: 'secondes au plus'}, v => { x.a = v; change(); })), ...quand(x)],
    () => ({nom: 'Nouvelle ambiance', lieux: [], saisons: [], moment: '', meteo: '', boucle: '', vol: .6, pres: '', sons: [], de: 6, a: 16})));

  // ------------------------------------------------------------ les volumes, les moments, les sons un par un
  const VOL = [['musique', 'Les musiques'], ['ambiance', 'Les sons d\'ambiance'], ['dehors', 'Les petits sons du dehors'], ['ferme', 'Les sons de la ferme'], ['arcade', 'Les sons de l\'arcade'], ['cartes', 'Les sons des cartes']];
  z.append(el('div', {class: 'carte'}, el('h2', {}, '🔊 Les volumes'), el('p', {class: 'aide'}, '1 = normal, 0 = coupé. Chaque joueur a aussi ses volumes dans les Options du jeu (Musique, Bruitages, Sons d\'ambiance).'), ...VOL.map(([k, n]) => ligne(n, curseur(D.volumes, k, 1, 2)))));
  const MOM = [['duel', 'Un duel de cartes'], ['course', 'La course (Place des Jeux)'], ['peche', 'La pêche (Place des Jeux)'], ['cuisine', 'La cuisine rapide (Place des Jeux)'], ['cache', 'Le cache-cache (Place des Jeux)']];
  z.append(el('div', {class: 'carte'}, el('h2', {}, '🎬 La musique des jeux'), ...MOM.map(([k, n]) => ligne(n, choixSon(D.moments, k, musiques(), urlMus, 'celle du jeu')))));
  const envoyer = async (b, fic) => {
    if (!fic) return; if (aChanger().length && !(await enregistrer())) return;
    try { const w = await versWav(fic, D.bruits[b].groupe === 'ambiance' ? 30 : 6); await api('atelier/sons', {action: 'envoyer', dossier: 'perso', nom: b, data: await enDataURL(w)}); dire('« ' + nomBruit(b) + ' » remplacé (en brouillon : à publier).', true); onglet('ambiances'); }
    catch (e) { dire(e.message || 'Ce son est illisible par le navigateur.', false); } };
  const remettre = async p => { if (!confirm('Remettre le son du jeu ?')) return; if (aChanger().length && !(await enregistrer())) return;
    try { await api('atelier/sons', {action: 'supprimer', chemin: 'sons/perso/' + p}); onglet('ambiances'); } catch (e) { dire(e.message, false); } };
  const zb = el('div', {class: 'carte'}, el('h2', {}, '🎶 Les sons un par un'), el('p', {class: 'aide'}, 'Écouter, régler le volume (0 = coupé), ou mettre ton propre son (mp3, wav, ogg… 6 secondes au plus, 30 pour un fond). « Varie » change un peu la note à chaque fois, pour ne pas lasser.'));
  for (const [g, n] of AMBI.groupes) zb.append(el('details', {id: 'ambi-g-' + g}, el('summary', {style: 'cursor:pointer;padding:.4em 0'}, el('b', {}, n), el('span', {class: 'aide'}, ' — ' + groupe(g).length + ' sons')),
    el('table', {class: 't'}, ...groupe(g).map(b => { const o = D.bruits[b], p = r.perso.find(x => x.replace(/\.(ogg|wav)$/, '') === b);
      return el('tr', {}, el('td', {}, ecouter(() => urlBruit(b), () => Math.min(1, .7 * (o.vol === undefined ? 1 : o.vol)))), el('td', {}, o.nom || b), el('td', {}, curseur(o, 'vol', 1, 2)),
        el('td', {}, g === 'ambiance' ? '' : el('label', {class: 'f-case'}, el('input', {type: 'checkbox', checked: (o.varie || 0) > 0, onchange: e => { if (e.target.checked) o.varie = .06; else delete o.varie; change(); }}), 'varie')),
        el('td', {style: 'white-space:nowrap'}, el('label', {class: 'b gris petit'}, 'Mettre mon son…', el('input', {type: 'file', accept: 'audio/*', hidden: true, onchange: e => envoyer(b, e.target.files[0])})), ' ', p ? el('button', {class: 'b gris petit', onclick: () => remettre(p)}, 'Remettre celui du jeu') : '')); }))));
  z.append(zb);

  // ------------------------------------------------------------ les lieux
  const AMB = CHAMPS.ambiance.choix;
  z.append(regles('🗺 Les lieux', 'À quel lieu appartient chaque carte : le premier de la liste qui va. Une carte y est par son nom (« bourg-* » = tous les noms qui commencent par bourg-) ou par son ambiance.', 'lieux',
    x => (x.cartes || []).concat((x.ambiances || []).map(a => (AMB.find(q => q[0] === a) || [a, a])[1])).slice(0, 6).join(', '),
    x => [ligne('Cartes', champPuces(x.cartes = x.cartes || [], 'dl-cartes', {change})), ligne('Ambiances de carte', puces(x, 'ambiances', AMB, 'Aucune'))], () => { let k = 1; while (D.lieux.some(l => l.id === 'lieu-' + k)) k++; return {id: 'lieu-' + k, nom: 'Nouveau lieu', cartes: [], ambiances: []}; }));
  simuler(false);
};
