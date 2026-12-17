/* equilibre.js : l'onglet Équilibre (comme celui d'Animone 2D) : un simulateur de combats et un bilan du contenu.
   Le simulateur reprend les règles du combat (source/combat.h, qui suit doAttack d'Animone 2D) : dégâts, types, talents, états,
   IA des dresseurs (70 % la meilleure attaque). Les données viennent de /api/admin/atelier/tout. */
'use strict';
const EFFETS_STAT = {'atq-': [0, -1, 0], 'def-': [1, -1, 0], 'vit-': [2, -1, 0], 'atq+': [0, 1, 1], 'def+': [1, 1, 1], 'vit+': [2, 1, 1]};
const ETATS_FX = {poison: 1, sommeil: 2, para: 3, brulure: 4};
function hasard(graine) { let s = graine >>> 0 || 1; return () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; }; }
function creerMon(T, esp, niv) {
  const c = T.animones.find(x => x.id === esp); if (!c) return null;
  niv = Math.max(1, Math.min(100, niv | 0));
  const st = c.stats || {pv: 40, atq: 40, def: 40, vit: 40};
  let att = [];
  for (const a of [...(c.attaques || [])].sort((p, q) => p.niveau - q.niveau)) if (a.niveau <= niv && !att.includes(a.id)) { att.push(a.id); if (att.length > 4) att.shift(); }
  att = att.map(id => T.attaques.find(a => a.id === id)).filter(Boolean);
  if (!att.length && T.attaques.length) att = [T.attaques[0]];
  const max = Math.floor(st.pv * 3 * niv / 100) + niv + 10;
  return {esp, nom: c.nom, types: c.types || [], talent: c.talent || '', niv, max, hp: max, atq: Math.floor(st.atq * 2 * niv / 100) + 5,
    def: Math.floor(st.def * 2 * niv / 100) + 5, vit: Math.floor(st.vit * 2 * niv / 100) + 5, att, etat: 0, etatT: 0, ko: 0, degats: 0};
}
const stageMul = s => s >= 0 ? (2 + s) / 2 : 2 / (2 - s);
function simCombat(T, equipeA, equipeB, graine, ia) {
  const r = hasard(graine), irand = (a, b) => b <= a ? a : a + Math.floor(r() * (b - a + 1));
  const eff = (type, cible) => cible.types.reduce((m, t) => m * (((T.table || {})[type] || {})[t] ?? 1), 1);
  const eq = [equipeA.map(m => creerMon(T, m.espece, m.niveau)).filter(Boolean), equipeB.map(m => creerMon(T, m.espece, m.niveau)).filter(Boolean)];
  if (!eq[0].length || !eq[1].length) return null;
  const act = [0, 0], stg = [[0, 0, 0], [0, 0, 0]], M = s => eq[s][act[s]];
  const vitesse = s => { const m = M(s); return m.vit * stageMul(stg[s][2]) * (m.etat === 3 ? 0.5 : 1) * (m.talent === 'vif' ? 1.2 : 1); };
  const entree = s => { const m = M(s); if (m.hp > 0 && m.talent === 'intimidant' && stg[1 - s][0] > -4) stg[1 - s][0]--; };
  const choix = s => {
    const m = M(s), d = M(1 - s), auHasard = m.att[irand(0, m.att.length - 1)];
    if (!ia[s] || irand(1, 100) > 70) return auHasard;
    let best = auHasard, bs = -1;
    for (const a of m.att) { const sc = a.puissance > 0 ? a.puissance * (a.precision || 100) / 100 * eff(a.type, d) : 12; if (sc > bs) { bs = sc; best = a; } }
    return best;
  };
  const peutAgir = m => {
    if (m.etat === 2) { if (m.etatT > 0) m.etatT--; if (m.etatT <= 0 && irand(1, 2) === 1) { m.etat = 0; return true; } return false; }
    return !(m.etat === 3 && irand(1, 4) === 1);
  };
  const poser = (m, e) => { if (m.hp <= 0 || m.etat || m.talent === 'immunite') return; m.etat = e; m.etatT = e === 2 ? irand(1, 3) : 0; };
  const attaque = (s, a) => {
    const A = M(s), Dm = M(1 - s);
    if (!peutAgir(A) || irand(1, 100) > (a.precision || 100)) return;
    if (a.puissance > 0) {
      const mult = eff(a.type, Dm), stab = A.types.includes(a.type) ? (A.talent === 'specialiste' ? 1.8 : 1.5) : 1, crit = irand(1, A.talent === 'chanceux' ? 8 : 16) === 1;
      const atk = A.atq * stageMul(stg[s][0]) * (A.etat === 4 ? 0.65 : 1) * (A.talent === 'courage' && A.hp * 3 <= A.max ? 1.5 : 1), def = Math.max(1, Dm.def * stageMul(stg[1 - s][1]));
      let di = Math.floor((((2 * A.niv / 5 + 2) * a.puissance * atk / def) / 50 + 2) * stab * mult * (0.85 + r() * 0.15) * (crit ? 1.5 : 1));
      if (di < 1 && mult > 0) di = 1; if (di > Dm.hp) di = Dm.hp;
      if (Dm.talent === 'robuste' && Dm.hp === Dm.max && di >= Dm.hp && Dm.hp > 1) di = Dm.hp - 1;
      Dm.hp -= di; A.degats += di; if (Dm.hp <= 0) A.ko++;
      if (Dm.talent === 'piquant' && di > 0 && A.hp > 0) A.hp -= Math.min(A.hp, Math.max(1, Math.floor(A.max / 16)));
      if (a.effet === 'draine' && di > 0) A.hp = Math.min(A.max, A.hp + Math.ceil(di / 2));
    }
    if (Dm.hp <= 0) return;
    const fx = EFFETS_STAT[a.effet];
    if (fx) { const w = fx[2] ? s : 1 - s, v = stg[w][fx[0]] + fx[1]; if (v >= -4 && v <= 4) stg[w][fx[0]] = v; }
    if (ETATS_FX[a.effet] && irand(1, 100) <= (a.chance ?? (a.puissance > 0 ? 30 : 100))) poser(Dm, ETATS_FX[a.effet]);
    if (a.effet === 'soin' && A.hp < A.max) A.hp = Math.min(A.max, A.hp + Math.floor(A.max / 2));
  };
  const suivant = s => { if (M(s).hp > 0) return true; const i = eq[s].findIndex(m => m.hp > 0); if (i < 0) return false; act[s] = i; stg[s] = [0, 0, 0]; entree(s); return true; };
  entree(1); entree(0);
  let tours = 0;
  while (tours < 300) {
    tours++;
    const c = [choix(0), choix(1)], v0 = vitesse(0), v1 = vitesse(1), premier = v0 > v1 ? 0 : v0 < v1 ? 1 : irand(0, 1);
    let fini = false, ko = false;
    for (const s of [premier, 1 - premier]) { attaque(s, c[s]); if (M(1 - s).hp <= 0 || M(s).hp <= 0) { ko = true; if (!suivant(0) || !suivant(1)) fini = true; break; } }
    if (fini) break; if (ko) continue;
    for (const s of [0, 1]) {
      const m = M(s); if (m.hp <= 0) continue;
      if (m.talent === 'regeneration' && m.hp < m.max) m.hp = Math.min(m.max, m.hp + Math.max(1, Math.floor(m.max / 16)));
      if (m.talent === 'guerison' && m.etat && irand(1, 3) === 1) { m.etat = 0; continue; }
      if (m.etat === 1 || m.etat === 4) m.hp -= Math.min(m.hp, Math.max(1, Math.floor(m.max / 16)));
    }
    if (!suivant(0) || !suivant(1)) break;
  }
  const vivants = s => eq[s].filter(m => m.hp > 0).length;
  return {gagnant: vivants(0) && !vivants(1) ? 0 : vivants(1) && !vivants(0) ? 1 : -1, tours, equipes: eq};
}
const lireEquipe = txt => String(txt || '').split(',').map(x => x.trim()).filter(Boolean).map(x => { const [e, n] = x.split(':'); return {espece: e.trim(), niveau: +n || 5}; });
function simSerie(T, A, B, n, ia) {
  const res = {n: 0, gagneA: 0, gagneB: 0, nul: 0, tours: 0, stats: [A.map(() => ({ko: 0, degats: 0, tombe: 0})), B.map(() => ({ko: 0, degats: 0, tombe: 0}))]};
  for (let i = 0; i < n; i++) {
    const r = simCombat(T, A, B, 7919 * (i + 1) + 13, ia || [1, 1]); if (!r) return null;
    res.n++; res.tours += r.tours;
    if (r.gagnant === 0) res.gagneA++; else if (r.gagnant === 1) res.gagneB++; else res.nul++;
    r.equipes.forEach((eq, s) => eq.forEach((m, k) => { const st = res.stats[s][k]; if (!st) return; st.ko += m.ko; st.degats += m.degats; if (m.hp <= 0) st.tombe++; }));
  }
  return res;
}

PAGES.equilibre = async z => {
  const T = await chargerTout(true), dep = (T.jeu || {}).depart || {};
  const tous = T.cartes.flatMap(k => k.dresseurs.flatMap(d => [{t: d.nom + ' (' + k.nom + ')', e: d.equipe}].concat(d.revanche ? [{t: d.nom + ', revanche (' + k.nom + ')', e: d.revanche}] : [])));
  const zone = (val) => el('textarea', {rows: 2}, val);
  const ta = zone((dep.animones || ['braisou'])[0] + ':' + (dep.niveau || 5)), tb = zone('pioupette:5, champichou:6');
  const choixDres = cible => el('select', {onchange: e => { if (e.target.value !== '') cible.value = tous[+e.target.value].e; e.target.value = ''; }},
    el('option', {value: ''}, '… ou l\'équipe d\'un dresseur'), ...tous.map((d, i) => el('option', {value: i}, d.t + ' : ' + d.e)));
  const nb = el('input', {type: 'number', value: 200, min: 10, max: 2000}), ia = el('input', {type: 'checkbox', checked: true}), res = el('div'), bil = el('div', {}, 'Calcul…');
  z.append(el('h2', {class: 'titre'}, 'Équilibre'),
    el('div', {class: 'carte'}, el('h2', {}, 'Simulateur de combats'),
      el('p', {class: 'aide'}, 'Deux équipes (« espece:niveau, … », comme les dresseurs) s\'affrontent avec les règles du jeu (types, talents, états, critiques…). Les dresseurs choisissent la meilleure attaque 7 fois sur 10. Pratique pour régler un nouvel Animone ou un dresseur.'),
      el('div', {class: 'double', style: 'grid-template-columns:1fr 1fr'}, el('div', {}, el('b', {}, 'Équipe A'), ta, choixDres(ta)), el('div', {}, el('b', {}, 'Équipe B'), tb, choixDres(tb))),
      el('div', {class: 'outils'}, 'Nombre de combats', nb, el('label', {}, ia, ' l\'équipe A joue aussi comme un dresseur (sinon : au hasard, comme un enfant pressé)')),
      el('div', {class: 'outils'}, el('button', {class: 'b', onclick: lancer}, 'Lancer les combats')), res),
    el('div', {class: 'carte'}, el('h2', {}, 'Bilan d\'équilibre'), bil));
  function lancer() {
    const A = lireEquipe(ta.value), B = lireEquipe(tb.value), inc = [...A, ...B].filter(m => !T.animones.some(c => c.id === m.espece)).map(m => m.espece);
    if (inc.length) { dire('Animone inconnu : ' + inc.join(', '), false); return; }
    if (!A.length || !B.length) { dire('Il faut au moins un Animone de chaque côté.', false); return; }
    const r = simSerie(T, A, B, Math.max(10, Math.min(2000, +nb.value || 200)), [ia.checked ? 1 : 0, 1]), pc = x => Math.round(100 * x / r.n);
    const tab = (eq, st, t) => el('table', {class: 't'}, el('tr', {}, ...[t, 'K.O. infligés', 'dégâts', 'tombe'].map(x => el('th', {}, x))),
      ...eq.map((m, k) => el('tr', {}, el('td', {}, nomAnimone(m.espece) + ' niv. ' + m.niveau), el('td', {}, (st[k].ko / r.n).toFixed(2)), el('td', {}, Math.round(st[k].degats / r.n)), el('td', {}, pc(st[k].tombe) + ' %'))));
    const g = pc(r.gagneA), verdict = g >= 90 ? 'A gagne presque toujours : trop facile pour A.' : g <= 10 ? 'B gagne presque toujours : trop dur pour A.' : g >= 45 && g <= 75 ? 'Combat serré, plutôt bien équilibré.' : '';
    res.innerHTML = '';
    res.append(el('h2', {}, 'Sur ' + r.n + ' combats'),
      el('div', {style: 'display:flex;height:14px;border-radius:7px;overflow:hidden;background:#eee'}, el('i', {style: `width:${g}%;background:#7fd6b0`}), el('i', {style: `width:${pc(r.gagneB)}%;background:#ff8fb8`})),
      el('p', {}, el('b', {}, 'A gagne ' + g + ' %'), ' · B gagne ' + pc(r.gagneB) + ' %' + (r.nul ? ' · ' + pc(r.nul) + ' % sans fin' : '') + ' · ' + (r.tours / r.n).toFixed(1) + ' tours en moyenne. ' + verdict),
      el('div', {class: 'double', style: 'grid-template-columns:1fr 1fr'}, tab(A, r.stats[0], 'Équipe A'), tab(B, r.stats[1], 'Équipe B')));
  }
  setTimeout(() => { bil.innerHTML = ''; bil.append(...bilan(T, dep)); }, 30);
};

function bilan(T, dep) {
  const C = T.animones, A = T.attaques, total = c => { const s = c.stats || {}; return (s.pv || 0) + (s.atq || 0) + (s.def || 0) + (s.vit || 0); };
  const puce = (coul, ...x) => el('li', {style: 'color:' + {rouge: 'var(--rouge)', orange: '#b8661a', vert: 'var(--vert)', gris: 'var(--doux)'}[coul]}, ...x);
  const out = [];
  // 1. les types
  const lt = el('table', {class: 't'}, el('tr', {}, ...['Type', 'Animones', 'Attaques', 'fort contre', 'faible face à', ''].map(x => el('th', {}, x))));
  for (const t of T.types) {
    const ne = C.filter(c => (c.types || []).includes(t.id)).length, na = A.filter(a => a.type === t.id && a.puissance > 0).length;
    const fort = Object.values(T.table[t.id] || {}).filter(v => v > 1).length, faibles = T.types.filter(u => ((T.table[u.id] || {})[t.id] ?? 1) > 1).length, s = [];
    if (!ne) s.push('aucun Animone'); else if (ne < 3) s.push('seulement ' + ne + ' Animone' + (ne > 1 ? 's' : ''));
    if (!na) s.push('aucune attaque qui fait des dégâts'); else if (na < 2) s.push('une seule attaque');
    if (!fort) s.push('fort contre personne'); if (!faibles) s.push('aucune faiblesse');
    lt.append(el('tr', {}, el('td', {}, el('span', {class: 'pastille', style: 'background:' + (t.couleur || '#ddd')}), ' ' + (t.nom || t.id)), el('td', {}, ne), el('td', {}, na), el('td', {}, fort), el('td', {}, faibles),
      el('td', {style: 'color:' + (s.length ? '#b8661a' : 'var(--vert)')}, s.length ? s.join(', ') : 'bien')));
  }
  out.push(el('h2', {}, 'Les types'), lt);
  // 2. les attaques
  const la = [], apprises = new Set(C.flatMap(c => (c.attaques || []).map(a => a.id)));
  const jamais = A.filter(a => !apprises.has(a.id));
  if (jamais.length) la.push(puce('orange', 'Aucun Animone n\'apprend : ' + jamais.map(a => a.nom).join(', ') + '.'));
  for (const a of A.filter(a => a.puissance >= 100)) { const qui = C.filter(c => (c.attaques || []).some(x => x.id === a.id && x.niveau < 20));
    if (qui.length) la.push(puce('orange', `${a.nom} (puissance ${a.puissance}) s'apprend avant le niveau 20 : ` + qui.map(c => c.nom).join(', ') + '.')); }
  for (const c of C) if (!(c.attaques || []).some(x => x.niveau <= 1)) la.push(puce('rouge', c.nom + ' ne connaît aucune attaque au niveau 1.'));
  for (const c of C) if (!(c.attaques || []).some(x => (A.find(a => a.id === x.id) || {}).puissance > 0)) la.push(puce('rouge', c.nom + ' n\'a aucune attaque qui fait des dégâts : un combat contre lui ne finit jamais.'));
  out.push(el('h2', {}, 'Les attaques'), el('ul', {}, ...(la.length ? la : [puce('vert', 'Toutes les attaques servent, rien d\'anormal.')])));
  // 3. les Animones
  const lc = [], sauvages = new Set(T.cartes.flatMap(k => k.rencontres.map(r => r.animone))), donnes = new Set(dep.animones || []);
  const evo = new Set(C.filter(c => c.evolution && c.evolution.vers).map(c => c.evolution.vers)), nulle = [];
  for (const c of C) {
    if (c.evolution && c.evolution.vers) { const v = C.find(x => x.id === c.evolution.vers);
      if (!v) lc.push(puce('rouge', `${c.nom} évolue en « ${c.evolution.vers} », qui n'existe pas.`));
      else if (total(v) <= total(c)) lc.push(puce('orange', `${v.nom} (total ${total(v)}) n'est pas plus fort que ${c.nom} (total ${total(c)}) avant son évolution.`)); }
    if (!sauvages.has(c.id) && !donnes.has(c.id) && !evo.has(c.id)) nulle.push(c.nom);
  }
  if (nulle.length) lc.push(puce('gris', nulle.length + ' Animone(s) ne se trouvent nulle part dans la nature (à offrir, ou à placer sur une carte) : ', el('details', {style: 'display:inline'}, el('summary', {}, 'voir'), nulle.join(', '))));
  const tri = [...C].sort((a, b) => total(b) - total(a));
  lc.push(puce('gris', 'Les plus forts : ' + tri.slice(0, 5).map(c => c.nom + ' (' + total(c) + ')').join(', ') + '. Les plus faibles : ' + tri.slice(-5).map(c => c.nom + ' (' + total(c) + ')').join(', ') + '.'));
  out.push(el('h2', {}, 'Les Animones'), el('ul', {}, ...lc));
  // 4. les cartes : chances contre chaque dresseur avec une équipe « normale » à ce moment du jeu
  const lk = el('table', {class: 't'}, el('tr', {}, el('th', {}, 'Carte'), el('th', {}, 'Sauvages'), el('th', {}, 'Dresseurs')));
  const evolue = m => { for (let i = 0; i < 5; i++) { const c = C.find(x => x.id === m.espece), ev = c && c.evolution; if (!ev || !ev.vers || !(ev.niveau > 0) || ev.niveau > m.niveau) break; m = {espece: ev.vers, niveau: m.niveau}; } return m; };
  for (const k of T.cartes) {
    const renc = k.rencontres.filter(r => C.some(c => c.id === r.animone));
    if (!renc.length && !k.dresseurs.length) continue;
    const nmin = renc.length ? Math.min(...renc.map(r => r.min || 1)) : 0, nmax = renc.length ? Math.max(...renc.map(r => r.max || r.min || 1)) : 0;
    const dres = k.dresseurs.map(d => {
      const eq = lireEquipe(d.equipe).filter(m => C.some(c => c.id === m.espece)); if (!eq.length) return el('div', {}, d.nom + ' : ' + d.equipe);
      const nv = Math.max(...eq.map(m => m.niveau)), nr = renc.length ? Math.max(5, nmax + 2) : nv;
      const courants = renc.length ? renc.filter(r => !r.moment).sort((p, q) => (q.poids || 0) - (p.poids || 0)).slice(0, 2).map(r => evolue({espece: r.animone, niveau: Math.max(2, nr - 2)}))
        : (dep.animones || []).map(e => evolue({espece: e, niveau: nr}));
      const parts = (dep.animones || []).map(e => simSerie(T, renc.length ? [evolue({espece: e, niveau: nr}), ...courants] : courants, eq, 40, [1, 1])).filter(Boolean);
      const pc = parts.length ? Math.round(100 * parts.reduce((s, r) => s + r.gagneA, 0) / parts.reduce((s, r) => s + r.n, 0)) : null;
      const coul = pc == null ? '' : pc < 35 ? 'var(--rouge)' : pc < 60 ? '#b8661a' : pc > 97 ? 'var(--doux)' : 'var(--vert)';
      return el('div', {}, d.nom + ' : ' + d.equipe + ' ', el('span', {style: 'color:' + coul}, pc == null ? '' : '· ' + pc + ' % de victoires'),
        nmax && nv > nmax + 6 ? el('span', {style: 'color:#b8661a'}, ' (bien plus fort que les sauvages)') : '');
    });
    lk.append(el('tr', {}, el('td', {}, el('b', {}, k.nom)), el('td', {}, renc.length ? nmin + ' à ' + nmax : '—'), el('td', {}, ...(dres.length ? dres : ['—']))));
  }
  out.push(el('h2', {}, 'Les cartes'), el('p', {class: 'aide'}, 'Les victoires sont celles d\'une équipe « normale » à ce moment du jeu : un Animone de départ (les trois, tour à tour) au niveau des sauvages + 2, ' +
    'et les deux Animones sauvages les plus courants de la carte (sans sauvages, comme à la Ligue : les trois Animones de départ au niveau du dresseur), chacun évolué s\'il a l\'âge. ' +
    'En rouge : sans doute trop dur pour un enfant ; en gris : trop facile.'), lk);
  return out;
}
