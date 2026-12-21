/* calendrier.js : l'onglet 📅 Calendrier (comme celui d'Animone 2D) : un seul calendrier pour planifier les événements du jeu.
   Mois par mois : les fêtes (fetes.json), les concours de saison (minijeux.json), les jours du raid (raid.json, 0 = lundi)
   et les événements (calendrier.json : XP, pièces, brillants, remise du marchand, raid en plus ; source/fetes.h).
   Un clic sur un jour ajoute un événement ; « Enregistrer » (en haut) écrit les fichiers changés. */
'use strict';
const CAL_SORTES = {xp: ['XP multipliée', '#9fd8a8', 'x'], argent: ['Pièces multipliées', '#ffd86b', 'x'], brillant: ['Plus de brillants', '#c8b4ff', 'x'],
  marchand: ['Remise du marchand ambulant', '#ffb38a', '%'], raid: ['Raid ouvert en plus', '#ff9aa8', '']};
const CAL_JOURS = ['lun.', 'mar.', 'mer.', 'jeu.', 'ven.', 'sam.', 'dim.'];
const CAL_MOIS = ['janvier', 'février', 'mars', 'avril', 'mai', 'juin', 'juillet', 'août', 'septembre', 'octobre', 'novembre', 'décembre'];
/* « MM-JJ » (tous les ans) ou « AAAA-MM-JJ » (une fois) : ce jour-là est-il dedans ? */
function calDans(du, au, d) {
  if (!du) return false; au = au || du;
  const iso = d.getFullYear() + '-' + String(d.getMonth() + 1).padStart(2, '0') + '-' + String(d.getDate()).padStart(2, '0');
  if (du.length === 10) return iso >= du && iso <= (au.length === 10 ? au : du);
  const md = iso.slice(5), a = du.slice(-5), b = au.slice(-5);
  return a <= b ? md >= a && md <= b : md >= a || md <= b;
}
PAGES.calendrier = async z => {
  const [fc, ff, fm, fr] = await Promise.all(['calendrier.json', 'fetes.json', 'minijeux.json', 'raid.json'].map(c => ouvrir(c).catch(() => null)));
  const mj = await api('atelier/direct', {quoi: 'mj'}).catch(() => ({programme: []}));      // ce que le Maître du jeu a programmé (direct.js)
  const C = fc ? fc.donnees : {}, evs = C.evenements = C.evenements || [];
  const fetes = ff ? (ff.donnees.fetes = ff.donnees.fetes || []) : [], concours = fm ? (fm.donnees.concours = fm.donnees.concours || []) : [];
  const raid = fr ? fr.donnees : {};
  const auj = new Date(); let an = auj.getFullYear(), mois = auj.getMonth(), ouvert = -1;
  const deux = n => String(n).padStart(2, '0');
  const ceJour = d => {
    const l = [];
    fetes.forEach((f, i) => { if (calDans(f.debut, f.fin, d)) l.push({nom: '🎉 ' + (f.nom || f.id), coul: f.couleur || '#ffd86b', sorte: 'fete', i}); });
    concours.forEach((k, i) => { if (k.du && calDans(k.du, k.au, d)) l.push({nom: '🏆 ' + (k.nom || k.id), coul: '#bfe3ff', sorte: 'concours', i}); });
    if (raid.actif && (raid.jours || []).includes((d.getDay() + 6) % 7)) l.push({nom: '⚔ Raid', coul: '#ffd0d6', sorte: 'raid'});
    evs.forEach((e, i) => { if (e.actif !== false && calDans(e.du, e.au, d)) l.push({nom: '★ ' + (e.nom || e.id), coul: (CAL_SORTES[e.sorte] || CAL_SORTES.xp)[1], sorte: 'ev', i}); });
    (mj.programme || []).forEach(x => { const t = new Date(x.t * 1000); if (t.toDateString() === d.toDateString())
      l.push({nom: '🎲 ' + String(t.getHours()).padStart(2, '0') + 'h' + String(t.getMinutes()).padStart(2, '0') + ' ' + (x.nom || x.faire.action) + ' (' + (x.faire.carte || '') + ')', coul: '#d7e7ff', sorte: 'mj'}); });
    return l;
  };
  const box = el('div');
  z.append(el('h2', {class: 'titre'}, '📅 Le calendrier des événements'),
    el('p', {class: 'aide'}, 'Tout ce qui est planifié, au même endroit : fêtes 🎉, concours de saison 🏆, jours du raid ⚔ et événements ★ (XP ou pièces multipliées, plus de brillants, ' +
      'remise du marchand ambulant, raid en plus), et 🎲 ce que le Maître du jeu a programmé (onglet Maître du jeu). Cliquer un jour pour y ajouter un événement. Dates : MM-JJ pour tous les ans, AAAA-MM-JJ pour une seule fois. « Enregistrer » en haut.'), box);
  const chg = c => changer(c);
  function dessiner() {
    const y = window.scrollY; box.innerHTML = '';
    // la grille du mois
    const grille = el('div', {class: 'cal-grille'}, ...CAL_JOURS.map(j => el('div', {class: 'cal-tete'}, j)));
    const premier = new Date(an, mois, 1), dec = (premier.getDay() + 6) % 7, nb = new Date(an, mois + 1, 0).getDate();
    for (let n = 0; n < dec; n++) grille.append(el('div'));
    for (let j = 1; j <= nb; j++) {
      const d = new Date(an, mois, j), l = ceJour(d);
      grille.append(el('div', {class: 'cal-jour' + (d.toDateString() === auj.toDateString() ? ' cal-auj' : ''), title: 'Ajouter un événement ce jour-là',
        onclick: e => { if (e.target.closest('.cal-puce')) return; const x = deux(mois + 1) + '-' + deux(j); ajouter(x, x); }},
        el('b', {}, j), ...l.slice(0, 4).map(x => el('div', {class: 'cal-puce', style: 'background:' + x.coul, onclick: () => { if (x.sorte === 'ev') { ouvert = x.i; dessiner(); }
          if (x.sorte === 'mj') return onglet('mj');
          const c = document.getElementById(x.sorte === 'ev' ? 'cal_ev' + x.i : x.sorte === 'fete' ? 'cal_f' + x.i : x.sorte === 'concours' ? 'cal_k' + x.i : 'cal_raid'); if (c) c.scrollIntoView({block: 'center'}); }}, x.nom)),
        l.length > 4 ? el('div', {class: 'aide'}, '+ ' + (l.length - 4)) : ''));
    }
    box.append(el('div', {class: 'carte'}, el('div', {class: 'outils'},
        el('button', {class: 'b gris petit', onclick: () => { if (--mois < 0) { mois = 11; an--; } dessiner(); }}, '‹'),
        el('b', {style: 'min-width:170px;text-align:center'}, CAL_MOIS[mois] + ' ' + an),
        el('button', {class: 'b gris petit', onclick: () => { if (++mois > 11) { mois = 0; an++; } dessiner(); }}, '›'),
        el('button', {class: 'b gris petit', onclick: () => { an = auj.getFullYear(); mois = auj.getMonth(); dessiner(); }}, 'Aujourd\'hui')), grille));
    // les événements
    const lEv = el('div', {class: 'carte'}, el('h2', {}, '★ Les événements (' + evs.length + ')'));
    evs.forEach((e, i) => {
      const s = CAL_SORTES[e.sorte] || CAL_SORTES.xp, m = (k, v) => { e[k] = v; chg('calendrier.json'); };
      const date = (k, ph) => el('input', {type: 'text', value: e[k] || '', placeholder: ph, style: 'width:7em', onchange: x => { m(k, x.target.value.trim()); if (k === 'du' && !e.au) e.au = e.du; dessiner(); }});
      lEv.append(el('div', {id: 'cal_ev' + i, class: 'cal-ev' + (ouvert === i ? ' sel' : ''), style: 'border-left:6px solid ' + s[1]},
        el('div', {class: 'outils'}, el('input', {type: 'text', value: e.nom || '', placeholder: 'Nom de l\'événement', style: 'flex:1', onchange: x => { m('nom', x.target.value); if (!e.id) e.id = versId(e.nom); }}),
          el('label', {}, el('input', {type: 'checkbox', checked: e.actif !== false, onchange: x => { if (x.target.checked) delete e.actif; else e.actif = false; chg('calendrier.json'); dessiner(); }}), ' actif'),
          el('button', {class: 'b gris petit', onclick: () => { evs.splice(i, 1); ouvert = -1; chg('calendrier.json'); dessiner(); }}, '✕')),
        el('div', {class: 'outils'}, el('select', {onchange: x => { e.sorte = x.target.value; if (e.sorte === 'marchand' && (e.valeur || 0) < 5) e.valeur = 20; if (e.sorte !== 'marchand' && e.valeur > 5) e.valeur = 2; chg('calendrier.json'); dessiner(); }},
            ...Object.entries(CAL_SORTES).map(([k, v]) => el('option', {value: k, selected: e.sorte === k}, v[0]))),
          'du', date('du', '12-24'), 'au', date('au', '12-26'),
          e.sorte === 'raid' ? '' : el('span', {}, el('input', {type: 'number', value: e.valeur != null ? e.valeur : 2, step: e.sorte === 'marchand' ? 5 : 0.5, style: 'width:6em', onchange: x => m('valeur', parseFloat(x.target.value) || 0)}), ' ' + s[2])),
        el('input', {type: 'text', value: e.texte || '', placeholder: 'Petit mot affiché dans le jeu ce jour-là (facultatif)', style: 'width:100%', onchange: x => m('texte', x.target.value)})));
    });
    if (!fc) lEv.append(el('p', {class: 'err'}, 'calendrier.json manque.'));
    lEv.append(el('button', {class: 'b gris petit', onclick: () => ajouter(deux(mois + 1) + '-01', deux(mois + 1) + '-02')}, '+ Un événement'));
    // les fêtes, les concours, le raid
    const droite = el('div', {class: 'carte'}, el('h2', {}, '🎉 Les fêtes'));
    fetes.forEach((f, i) => droite.append(el('div', {id: 'cal_f' + i, class: 'outils'}, el('span', {class: 'pastille', style: 'background:' + (f.couleur || '#ffd86b')}), el('span', {style: 'flex:1'}, f.nom || f.id),
      el('input', {type: 'text', value: f.debut || '', style: 'width:5.5em', onchange: x => { f.debut = x.target.value.trim(); chg('fetes.json'); dessiner(); }}), '→',
      el('input', {type: 'text', value: f.fin || '', style: 'width:5.5em', onchange: x => { f.fin = x.target.value.trim(); chg('fetes.json'); dessiner(); }}))));
    if (!fetes.length) droite.append(el('p', {class: 'aide'}, 'Aucune fête (onglet Fêtes).'));
    droite.append(el('h2', {style: 'margin-top:1em'}, '🏆 Les concours de saison'), el('p', {class: 'aide'}, 'Vide : le concours dure toute l\'année.'));
    concours.forEach((c, i) => droite.append(el('div', {id: 'cal_k' + i, class: 'outils'}, el('span', {style: 'flex:1'}, c.nom || c.id),
      el('input', {type: 'text', value: c.du || '', placeholder: '—', style: 'width:5.5em', onchange: x => { c.du = x.target.value.trim(); chg('minijeux.json'); dessiner(); }}), '→',
      el('input', {type: 'text', value: c.au || '', placeholder: '—', style: 'width:5.5em', onchange: x => { c.au = x.target.value.trim(); chg('minijeux.json'); dessiner(); }}))));
    droite.append(el('h2', {id: 'cal_raid', style: 'margin-top:1em'}, '⚔ Le raid, chaque semaine'));
    if (fr && raid.actif) droite.append(el('div', {class: 'outils'}, ...CAL_JOURS.map((j, n) => el('label', {}, el('input', {type: 'checkbox', checked: (raid.jours || []).includes(n),
      onchange: x => { const s = new Set(raid.jours || []); x.target.checked ? s.add(n) : s.delete(n); raid.jours = [...s].sort(); chg('raid.json'); dessiner(); }}), ' ' + j))));
    else droite.append(el('p', {class: 'aide'}, 'Le raid est éteint (onglet Raid). Les événements « Raid ouvert en plus » ne servent que s\'il est allumé.'));
    box.append(el('div', {class: 'double', style: 'grid-template-columns:1fr 1fr'}, lEv, droite));
    window.scrollTo(0, y);
  }
  function ajouter(du, au) {
    evs.push({id: 'evenement-' + Date.now().toString(36), nom: 'Nouvel événement', sorte: 'xp', du, au, valeur: 2, texte: ''});
    ouvert = evs.length - 1; changer('calendrier.json'); dessiner();
    const e = document.getElementById('cal_ev' + ouvert); if (e) { e.scrollIntoView({block: 'center'}); e.querySelector('input').select(); }
  }
  dessiner();
};
