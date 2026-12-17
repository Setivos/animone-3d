/* schema.js : le schéma des quêtes (comme celui d'Animone 2D) : une ligne par quête, ses étapes de gauche à droite.
   Sous chaque étape : qui la fait avancer dans le jeu (l'habitant qui pose le drapeau, le dresseur à battre…), retrouvé
   dans les répliques et les habitants de toutes les cartes (atelier/tout : « liens » de chaque carte).
   Flèche verte : la quête n'est proposée qu'après l'autre (« apres »). On modifie sur place : cliquer une étape, « + » pour en
   ajouter une, tirer la pastille ● jusqu'au titre d'une autre quête ; « Enregistrer » en haut écrit quetes.json. */
'use strict';
const OBJECTIFS = {objet: 'Rapporter un objet', attraper: 'Attraper un Animone', especes: 'Des espèces dans l\'Animopédia', drapeau: 'Un drapeau (parler, battre, actionner…)'};
PAGES.schema = async z => {
  const T = await chargerTout(true), f = await ouvrir('quetes.json'), Q = f.donnees.quetes = f.donnees.quetes || [];
  const liens = {drap: {}, donne: {}, finit: {}};
  for (const c of T.cartes) for (const l of c.liens) (liens[l.sorte][l.cle] = liens[l.sorte][l.cle] || []).push(l);
  const etapes = q => { if (!q.etapes || !q.etapes.length) q.etapes = [q.objectif || {type: 'drapeau', drapeau: '', texte: ''}]; return q.etapes; };
  const toucher = q => { q.objectif = q.etapes[0]; changer('quetes.json'); };
  let choix = null;
  const nomQ = id => (Q.find(q => q.id === id) || {}).nom || id;
  const nomOb = id => (IDX.objets.find(o => o.id === id) || {}).nom || id;
  const coupe = (s, n) => { s = String(s || ''); return s.length > n ? s.slice(0, n - 1) + '…' : s; };
  const resumeE = e => e.type === 'objet' ? `Rapporter ${e.nombre || 1} × ${nomOb(e.objet)}` : e.type === 'attraper' ? `Attraper ${nomAnimone(e.espece)}`
    : e.type === 'especes' ? `${e.nombre || 1} espèces dans l'Animopédia` : e.type === 'compteur' ? `Compteur « ${e.compteur} »` : `Drapeau « ${e.drapeau || '?'} »`;
  const quiFait = e => e.type !== 'drapeau' && e.type ? [] : (liens.drap[e.drapeau] || []).map(x => `${x.nom}${x.comment ? ' (' + x.comment + ')' : ''} · ${x.carte}`);
  const ordre = () => { const out = [], vu = new Set();
    const visite = (q, p) => { if (vu.has(q.id) || p > 30) return; const a = Q.find(x => x.id === q.apres); if (a) visite(a, p + 1); vu.add(q.id); out.push(q); };
    Q.forEach(q => visite(q, 0)); return out; };
  const svgZone = el('div', {style: 'flex:1;overflow:auto;max-height:calc(100vh - 200px);border:1px solid var(--bord);border-radius:.6em;background:#fffdf8'});
  const edit = el('div', {class: 'carte', style: 'width:300px;flex:none'});
  z.append(el('h2', {class: 'titre'}, 'Schéma des quêtes'),
    el('p', {class: 'aide'}, 'Une ligne par quête, ses étapes de gauche à droite ; sous chaque étape, qui la fait avancer dans le jeu (en rouge : personne !). ' +
      'Flèche verte : proposée seulement après l\'autre (tirer la pastille ● d\'une ligne jusqu\'au titre d\'une autre ; cliquer la flèche pour l\'enlever). « Enregistrer » en haut.'),
    el('div', {style: 'display:flex;gap:12px;align-items:flex-start'}, svgZone, edit));
  const TW = 210, SW = 200, GAP = 46, RH = 132, X0 = 44;
  function dessiner() {
    const lignes = ordre(), pos = {};
    lignes.forEach((q, r) => { pos[q.id] = {y: 24 + r * RH}; });
    const W = Math.max(700, X0 + 20 + TW + Math.max(1, ...lignes.map(q => etapes(q).length + 1)) * (SW + GAP)), H = 40 + lignes.length * RH;
    let s = '';
    for (const q of lignes) {
      const a = q.apres && pos[q.apres]; if (!a) continue;
      const qa = Q.find(x => x.id === q.apres), x1 = X0 + TW + etapes(qa).length * (SW + GAP) - GAP + 8, y1 = a.y + 34, x2 = X0, y2 = pos[q.id].y + 34;
      s += `<path class="sq-apres" data-q="${esc(q.id)}" d="M${x1},${y1} C${x1 + 60},${y1 + 50} ${x2 - 40},${y2 - 70} ${x2 - 2},${y2}" fill="none" stroke="#3d9a5a" stroke-width="3" opacity=".75" marker-end="url(#sqv)" style="cursor:pointer"><title>Proposée après « ${esc(qa.nom)} » (cliquer pour enlever)</title></path>`;
    }
    for (const q of lignes) {
      const y = pos[q.id].y, don = ((liens.donne[q.id] || [])[0] || {}).nom, fin = ((liens.finit[q.id] || [])[0] || {}).nom;
      s += `<g class="sq-titre" data-q="${esc(q.id)}" style="cursor:pointer"><rect x="${X0}" y="${y}" width="${TW}" height="68" rx="14" fill="#fde8dd" stroke="#2b2236" stroke-width="2.2"/>
        <text x="${X0 + 12}" y="${y + 24}" font-size="15" font-weight="700" fill="#2b2236">${esc(coupe(q.nom, 24))}</text>
        <text x="${X0 + 12}" y="${y + 43}" font-size="11" fill="${don ? '#6a5a70' : '#c8553d'}">${don ? 'donnée par ' + esc(coupe(don, 22)) : 'personne ne la donne !'}</text>
        <text x="${X0 + 12}" y="${y + 59}" font-size="11" fill="#6a5a70">${fin ? 'rendue à ' + esc(coupe(fin, 24)) : ''}</text></g>`;
      etapes(q).forEach((e, i) => {
        const x = X0 + TW + GAP + i * (SW + GAP), qui = quiFait(e), sel = choix && choix[0] === q.id && choix[1] === i, rien = (e.type || 'drapeau') === 'drapeau' && !qui.length;
        const h = 58 + 14 * Math.min(2, qui.length);
        s += `<line x1="${x - GAP + 2}" y1="${y + 34}" x2="${x - 4}" y2="${y + 34}" stroke="#9a8aa0" stroke-width="2" marker-end="url(#sqg)"/>
          <g class="sq-etape" data-q="${esc(q.id)}" data-i="${i}" style="cursor:pointer"><rect x="${x}" y="${y}" width="${SW}" height="${h}" rx="12" fill="${sel ? '#e9f3ff' : '#fff6ea'}" stroke="${rien ? '#c8553d' : '#2b2236'}" stroke-width="${sel ? 2.6 : 1.6}"/>
          <text x="${x + 10}" y="${y + 19}" font-size="12" font-weight="700" fill="#2b2236">${i + 1}. ${esc(coupe(resumeE(e), 27))}</text>
          <text x="${x + 10}" y="${y + 36}" font-size="11" fill="#6a5a70">${esc(coupe(e.texte || '(pas de texte dans le carnet)', 32))}</text>
          ${qui.slice(0, 2).map((t, k) => `<text x="${x + 10}" y="${y + 53 + k * 14}" font-size="10.5" fill="#8a5a32">← ${esc(coupe(t, 33))}</text>`).join('')}
          ${rien ? `<text x="${x + 10}" y="${y + 53}" font-size="10.5" fill="#c8553d">personne ne pose ce drapeau !</text>` : ''}</g>`;
      });
      const xb = X0 + TW + GAP + etapes(q).length * (SW + GAP) - GAP;
      if (etapes(q).length < 20) s += `<g class="sq-plus" data-q="${esc(q.id)}" style="cursor:pointer"><circle cx="${xb + 36}" cy="${y + 34}" r="13" fill="#fff" stroke="#9a8aa0" stroke-width="1.6"/><text x="${xb + 36}" y="${y + 39}" font-size="17" text-anchor="middle" fill="#9a8aa0">+</text><title>Ajouter une étape</title></g>`;
      s += `<circle class="sq-tire" data-q="${esc(q.id)}" cx="${xb + 8}" cy="${y + 34}" r="7" fill="#3d9a5a" style="cursor:grab"><title>Tirer jusqu'au titre d'une autre quête : elle viendra après celle-ci</title></circle>`;
    }
    svgZone.innerHTML = `<svg width="${W}" height="${H}" xmlns="http://www.w3.org/2000/svg" style="display:block;font-family:system-ui">
      <defs>${[['sqg', '#9a8aa0'], ['sqv', '#3d9a5a']].map(([i, c]) => `<marker id="${i}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto"><path d="M0,0 L10,5 L0,10 z" fill="${c}"/></marker>`).join('')}</defs>
      ${s}<path class="sq-fil" d="" stroke="#3d9a5a" stroke-width="3" stroke-dasharray="6 4" fill="none"/></svg>`;
    brancher();
  }
  function editer() {
    edit.innerHTML = '';
    if (!choix) { edit.append(el('p', {class: 'aide'}, 'Cliquer une étape pour la modifier ici. Cliquer le titre d\'une quête ouvre sa fiche complète (récompense, description…).')); return; }
    const q = Q.find(x => x.id === choix[0]), i = choix[1], e = etapes(q)[i], maj = () => { toucher(q); dessiner(); };
    const ligne = (t, x) => el('div', {style: 'margin:.4em 0'}, el('div', {class: 'aide', style: 'margin:0'}, t), x);
    edit.append(el('h2', {}, q.nom + ' — étape ' + (i + 1)),
      ligne('Ce qu\'il faut faire', el('select', {style: 'width:100%', onchange: x => { e.type = x.target.value; if (e.type === 'objet' && !e.objet) e.objet = (IDX.objets[0] || {}).id; if (e.type === 'attraper' && !e.espece) e.espece = (IDX.animones[0] || {}).id; maj(); editer(); }},
        ...Object.entries(OBJECTIFS).map(([k, n]) => el('option', {value: k, selected: (e.type || 'drapeau') === k}, n)))),
      e.type === 'objet' ? ligne('Objet', el('input', {type: 'text', list: 'dl-objets', value: e.objet || '', style: 'width:100%', onchange: x => { e.objet = x.target.value; maj(); }})) : '',
      e.type === 'attraper' ? ligne('Animone', el('input', {type: 'text', list: 'dl-animones', value: e.espece || '', style: 'width:100%', onchange: x => { e.espece = x.target.value; maj(); }})) : '',
      (e.type || 'drapeau') === 'drapeau' ? ligne('Drapeau', el('span', {}, el('input', {type: 'text', list: 'sq-draps', value: e.drapeau || '', style: 'width:100%', onchange: x => { e.drapeau = x.target.value.trim(); maj(); editer(); }}),
        el('datalist', {id: 'sq-draps'}, ...Object.keys(liens.drap).sort().map(d => el('option', {value: d}))),
        el('div', {class: 'aide', style: 'white-space:pre-line'}, quiFait(e).length ? quiFait(e).map(t => '← ' + t).join('\n') : 'Aucun habitant, dresseur ou levier ne pose encore ce drapeau.'))) : '',
      (e.type || 'drapeau') !== 'drapeau' ? ligne('Combien', el('input', {type: 'number', min: 1, value: e.nombre || 1, onchange: x => { e.nombre = Math.max(1, +x.target.value || 1); maj(); }})) : '',
      ligne('Ce que dit le carnet', el('input', {type: 'text', value: e.texte || '', style: 'width:100%', onchange: x => { e.texte = x.target.value; maj(); }})),
      el('div', {class: 'outils'},
        el('button', {class: 'b gris petit', onclick: () => bouge(-1)}, '← avant'), el('button', {class: 'b gris petit', onclick: () => bouge(1)}, 'après →'),
        q.etapes.length > 1 ? el('button', {class: 'b rouge petit', onclick: () => { q.etapes.splice(i, 1); choix = null; maj(); editer(); }}, 'Supprimer') : ''));
    function bouge(d) { const j = i + d; if (j < 0 || j >= q.etapes.length) return; [q.etapes[i], q.etapes[j]] = [q.etapes[j], q.etapes[i]]; choix = [q.id, j]; maj(); editer(); }
  }
  function brancher() {
    const svg = svgZone.querySelector('svg');
    for (const g of svg.querySelectorAll('.sq-etape')) g.onclick = () => { choix = [g.dataset.q, +g.dataset.i]; dessiner(); editer(); };
    for (const g of svg.querySelectorAll('.sq-titre')) g.onclick = () => { location.hash = 'quetes/' + encodeURIComponent(g.dataset.q); };
    for (const g of svg.querySelectorAll('.sq-plus')) g.onclick = () => { const q = Q.find(x => x.id === g.dataset.q); etapes(q).push({type: 'drapeau', drapeau: '', texte: ''}); choix = [q.id, q.etapes.length - 1]; toucher(q); dessiner(); editer(); };
    for (const p of svg.querySelectorAll('.sq-apres')) p.onclick = () => { const q = Q.find(x => x.id === p.dataset.q);
      if (confirm(`« ${q.nom} » ne dépendra plus de « ${nomQ(q.apres)} » : elle sera proposée tout de suite. D'accord ?`)) { delete q.apres; changer('quetes.json'); dessiner(); } };
    for (const c of svg.querySelectorAll('.sq-tire')) c.onpointerdown = ev => {
      ev.preventDefault();
      const de = c.dataset.q, x0 = +c.getAttribute('cx'), y0 = +c.getAttribute('cy'), fil = svg.querySelector('.sq-fil');
      const bougeF = e2 => { const r = svg.getBoundingClientRect(); fil.setAttribute('d', `M${x0},${y0} L${e2.clientX - r.left},${e2.clientY - r.top}`); };
      const fin = e2 => {
        window.removeEventListener('pointermove', bougeF); window.removeEventListener('pointerup', fin); fil.setAttribute('d', '');
        const cible = document.elementFromPoint(e2.clientX, e2.clientY), g = cible && cible.closest('.sq-titre');
        if (!g || g.dataset.q === de) return;
        const q = Q.find(x => x.id === g.dataset.q);
        for (let a = Q.find(x => x.id === de), n = 0; a && n < 40; a = Q.find(x => x.id === a.apres), n++)
          if (a.id === q.id) { dire('Impossible : « ' + nomQ(de) + ' » vient déjà après « ' + q.nom + ' ».', false); return; }
        q.apres = de; changer('quetes.json'); dessiner();
      };
      window.addEventListener('pointermove', bougeF); window.addEventListener('pointerup', fin);
    };
  }
  dessiner(); editer();
};
