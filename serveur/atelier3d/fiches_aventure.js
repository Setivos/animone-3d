/* fiches_aventure.js : les pages Quêtes, Arènes et badges, Maison, Mini-jeux et concours, Tutoriels et Guide du joueur, reprises de l'atelier
   d'Animone 2D (histoires.js, aventure.js, tutoriels.js, guides.js) pour le contenu 3D (voir fiches.js) */
'use strict';
(() => {
const {D, page, val, num, coche, appel, charger, champ, listeFiche} = D2;

/* ------------------------------------------------------------------ quêtes */
const pages = s => String(s || '').split('|').join('\n');
const dePages = s => String(s || '').split('\n').map(x => x.trim()).filter(Boolean).join('|');
const optsObjets = () => D.objets.map(o => [o.id, o.nom]);
const optsCreatures = () => D.creatures.map(c => [c.id, c.nom]);
const OBJECTIFS = {
  objet: ['Rapporter des objets', 'Avoir dans le sac un certain nombre d\'un objet.'],
  attraper: ['Attraper un Animone', 'Avoir attrapé au moins une fois cette espèce (ou plusieurs fois).'],
  especes: ['Remplir l\'Animodex', 'Avoir attrapé un certain nombre d\'espèces différentes.'],
  drapeau: ['Faire quelque chose', 'Un drapeau posé ailleurs : un dresseur battu, une dalle, un levier...'],
  compteur: ['Compter une action', 'Planter, ouvrir un booster, gagner un duel... (la liste des tutoriels)'],
};
page('quetes', ['quetes.json'], async () => {
  let ET = [];          /* les étapes de la quête affichée */
  const etapeNeuve = () => ({type: 'objet', objet: (D.objets[0] || {}).id, nombre: 1, texte: ''});
  const dessinerEtapes = () => {
    const b = $('q_etapes'); if (!b) return;
    const opts = (l, v) => l.map(([k, n]) => `<option value="${k}"${k === v ? ' selected' : ''}>${esc(n)}</option>`).join('');
    b.innerHTML = ET.map((e, i) => `<div class="repl" data-i="${i}">
        <div class="ligne entete"><b>Étape ${i + 1}</b><select data-k="type" style="flex:1 1 0;min-width:0">${opts(Object.entries(OBJECTIFS).map(([k, [n]]) => [k, n]), e.type)}</select>
          <button class="petit" data-f="haut">↑</button><button class="petit" data-f="bas">↓</button>${ET.length > 1 ? '<button class="petit" data-f="x">×</button>' : ''}</div>
        <div class="ligne">${e.type === 'objet' ? `<select data-k="objet" style="flex:1">${opts(optsObjets(), e.objet)}</select>` : ''}
          ${e.type === 'attraper' ? `<select data-k="espece" style="flex:1">${opts(optsCreatures(), e.espece)}</select>` : ''}
          ${e.type === 'drapeau' ? `<input data-k="drapeau" list="q_draps" value="${esc(e.drapeau || '')}" placeholder="drapeau (posé par un habitant, une scène, un dresseur battu...)" style="flex:1">` : ''}
          ${e.type === 'compteur' ? `<select data-k="compteur" style="flex:1">${COMPTEURS_TUTO.map(([g, l]) => `<optgroup label="${esc(g)}">${opts(l, e.compteur)}</optgroup>`).join('')}</select>` : ''}
          ${e.type !== 'drapeau' ? `<span class="petit-texte">combien</span><input type="number" data-k="nombre" min="1" value="${e.nombre || 1}" style="width:70px">` : ''}</div>
        <input data-k="texte" value="${esc(e.texte || '')}" placeholder="Ce que dit le carnet pour cette étape (ex. « Parle à Lucas au Nid Douillet »)">
        <div class="ligne"><span class="petit-texte">où aller (le journal et la carte du monde)</span><select data-k="carte" style="flex:1"><option value="">(on ne le dit pas)</option>${opts(D.cartes.map(k => [k.id, k.nom]), e.carte || '')}</select></div>
      </div>`).join('') + `<button class="petit" id="q_eplus">+ une étape</button>`;
    for (const d of b.querySelectorAll('.repl')) {
      const e = ET[+d.dataset.i];
      for (const x of d.querySelectorAll('[data-k]')) x.onchange = x.oninput = () => {
        const k = x.dataset.k; e[k] = k === 'nombre' ? Math.max(1, +x.value || 1) : x.value; if (k === 'carte' && !x.value) delete e.carte;
        if (k === 'type') { if (e.type === 'objet' && !e.objet) e.objet = (D.objets[0] || {}).id; if (e.type === 'attraper' && !e.espece) e.espece = (D.creatures[0] || {}).id; if (e.type === 'compteur' && !e.compteur) e.compteur = 'attraper'; dessinerEtapes(); }
      };
      for (const x of d.querySelectorAll('[data-f]')) x.onclick = () => {
        const i = +d.dataset.i, f = x.dataset.f;
        if (f === 'x') ET.splice(i, 1);
        if (f === 'haut' && i) [ET[i - 1], ET[i]] = [ET[i], ET[i - 1]];
        if (f === 'bas' && i < ET.length - 1) [ET[i + 1], ET[i]] = [ET[i], ET[i + 1]];
        dessinerEtapes();
      };
    }
    $('q_eplus').onclick = () => { if (ET.length < 20) { ET.push(etapeNeuve()); dessinerEtapes(); } };
  };
  listeFiche({
    nouveauTexte: 'Nouvelle quête',
    vide: 'Une quête est proposée par un habitant, avec ses dialogues (onglet Cartes → un habitant → « Ce qu\'il dit »). Le joueur la suit dans son Carnet.',
    elements: () => D.quetes || [],
    cherche: q => q.description || '',
    item: q => `<div><div>${esc(q.nom)}</div><div class="n">${(q.etapes || []).length > 1 ? (q.etapes.length + ' étapes') : esc((OBJECTIFS[(q.objectif || {}).type] || OBJECTIFS.objet)[0])}${q.apres ? ' · après « ' + esc(((D.quetes || []).find(x => x.id === q.apres) || {}).nom || q.apres) + ' »' : ''}</div></div>`,
    nouveau: () => ({id: '', nom: '', description: '', objectif: etapeNeuve(), prendre: true, recompense: {}}),
    fiche: q => {
      ET = copie(q.etapes && q.etapes.length ? q.etapes : [q.objectif || etapeNeuve()]);
      const r = q.recompense || {}, [ro, rn] = String(r.objet || '').split(':');
      const opts = (l, v) => l.map(([k, n]) => `<option value="${k}"${k === v ? ' selected' : ''}>${esc(n)}</option>`).join('');
      return `${champ('Nom de la quête', q.nom || '', 'q_nom')}
        ${champ('Identifiant (minuscules, sans accent)', q.id || '', 'q_id', 'text', q.id ? 'readonly' : '')}
        <label>Ce que le Carnet raconte</label><textarea id="q_desc" rows="3">${esc(q.description || '')}</textarea>
        <label>Elle n'est proposée qu'après la quête…</label><select id="q_apres"><option value="">(aucune : tout de suite)</option>${opts((D.quetes || []).filter(x => x.id !== q.id).map(x => [x.id, x.nom]), q.apres || '')}</select>
        <h3>Ce qu'il faut faire, étape par étape</h3>
        <div class="aide">Les étapes se font dans l'ordre. Une étape « Faire quelque chose » attend un drapeau : posé par les répliques d'un habitant (« parle à A »), une scène, un dresseur battu...
          Dans les répliques, la condition « Selon une quête : à l'étape n » permet de dire autre chose à chaque étape.</div>
        <div id="q_etapes"></div><datalist id="q_draps">${(D.drapeaux || []).map(d => `<option value="${esc(d)}">`).join('')}</datalist>
        <label class="case"><input type="checkbox" id="q_prendre"${q.prendre !== false ? ' checked' : ''}> à la fin, l'habitant reprend les objets demandés</label>
        <h3>La récompense</h3>
        <div class="ligne"><select id="q_robjet" style="flex:1"><option value="">(pas d'objet)</option>${opts(optsObjets(), ro)}</select>
          × <input id="q_rnombre" type="number" min="1" max="99" value="${parseInt(rn, 10) || 1}" style="width:70px"></div>
        <div class="rang">${champ('Pièces', r.argent || 0, 'q_rargent', 'number')}${champ('Drapeau posé à la fin (facultatif)', r.drapeau || '', 'q_rdrap')}</div>`;
    },
    apres: q => {
      dessinerEtapes();
      if (!q.id) $('q_nom').oninput = () => { $('q_id').value = versId(val('q_nom')); };
    },
    enregistrer: async () => {
      const q = {id: val('q_id').trim().toLowerCase(), nom: val('q_nom'), description: val('q_desc'), prendre: coche('q_prendre'), apres: val('q_apres'),
                 etapes: ET, objectif: ET[0],
                 recompense: {objet: val('q_robjet'), nombre: num('q_rnombre', 1), argent: num('q_rargent'), drapeau: val('q_rdrap').trim()}};
      const r = await appel('quete', {quete: q});
      return r.erreur ? r : {id: q.id};
    },
    supprimer: q => appel('supprimer', {quoi: 'quete', id: q.id}),
  });
});

/* ------------------------------------------------------------------ arènes et badges, maison, mini-jeux */
const MOTIFS_MUR = ['uni', 'rayures', 'pois', 'losanges', 'etoiles', 'briques', 'pierre', 'lambris', 'planches', 'fleurs', 'carreaux', 'shoji', 'vagues', 'sapins', 'coeurs', 'bande'];

/* un aperçu du badge, comme dans le jeu : une médaille ronde aux couleurs du badge */
function dessinBadge(b, taille = 46) {
  const c1 = b.couleur || '#ffd86b', c2 = b.couleur2 || '#fff3c0';
  const sym = {onde: '💧', feuille: '🍃', flamme: '🔥', douceur: '♥', brise: '🪶', etincelle: '⚡', metal: '⚙', ombre: '☾', caillou: '▲', lumiere: '★', givre: '❄'}[b.type] || '★';
  return `<span style="display:inline-grid;place-items:center;width:${taille}px;height:${taille}px;border-radius:50%;background:radial-gradient(circle at 35% 30%, ${esc(c2)}, ${esc(c1)});
    border:3px solid #4a3550;font-size:${taille * 0.45}px;color:#4a3550">${sym}</span>`;
}

page('badges', ['badges.json'], async () => {
  const bj = copie(D.badges || {});
  const badges = bj.badges || [];
  const regions = bj.regions || (D.monde || {}).regions || [{id: 1, nom: 'Région 1'}];
  let sel = badges.length ? 0 : -1;
  const champions = D.champions || {};   // le champion de chaque badge : celui qui pose « badge-<id> » dans les cartes
  const dessiner = () => {
    const b = badges[sel];
    $('page').innerHTML = `<div class="deux"><div class="liste">
        <button class="rose" style="width:100%;margin-bottom:8px" id="b_nouv">+ Nouveau badge</button>
        ${regions.map(r => `<h3>${esc(r.nom)}</h3>` + badges.map((x, i) => (x.region || 1) !== r.id ? '' :
          `<div class="item${i === sel ? ' sel' : ''}" data-i="${i}">${dessinBadge(x, 30)}<div><div>${esc(x.nom || '(sans nom)')}</div>
            <div class="n">${esc(x.ville || '')}${x.champion ? ' · ' + esc(x.champion) : ''}</div></div></div>`).join('')).join('')}
      </div><div class="fiche">${b ? `
        <div class="ligne">${dessinBadge(b, 64)}<h2 style="margin-left:12px">${esc(b.nom || '')}</h2></div>
        <div class="rang">${champ('Nom du badge', b.nom || '', 'b_nom')}${champ('Identifiant', b.id || '', 'b_id')}</div>
        <p class="aide">Le badge est gagné quand le drapeau <b>badge-${esc(b.id || '?')}</b> est posé : mets ce drapeau au champion de l'arène
          (un dresseur dans l'intérieur de l'arène, éditeur de cartes). Le jeu pose aussi <b>badges-r${b.region || 1}-1</b>, <b>badges-r${b.region || 1}-2</b>...
          selon le nombre de badges de la région : une barrière peut demander « badges-r1-5 » (la Ligue, par exemple).</p>
        <div class="rang"><div><label>Région</label><select id="b_reg">${regions.map(r => `<option value="${r.id}"${(b.region || 1) === r.id ? ' selected' : ''}>${esc(r.nom)}</option>`).join('')}</select></div>
          <div><label>Type de l'arène</label><select id="b_type"><option value="">(aucun)</option>${D.types.map(t => `<option value="${t.id}"${b.type === t.id ? ' selected' : ''}>${esc(t.nom)}</option>`).join('')}</select></div></div>
        <div class="rang">${champ('Ville', b.ville || '', 'b_ville')}${champ('Champion', b.champion || '', 'b_champ')}</div>
        <div class="rang"><div><label>Couleur</label><input type="color" id="b_c1" value="${esc(b.couleur || '#ffd86b')}"></div>
          <div><label>Reflet</label><input type="color" id="b_c2" value="${esc(b.couleur2 || '#fff3c0')}"></div></div>
        <p class="aide">${champions[b.id] ? 'Donné par : ' + esc(champions[b.id]) : 'Aucun dresseur ne pose encore ce drapeau dans les cartes.'}</p>
        <div class="barre"><button class="danger" id="b_suppr">Supprimer ce badge</button></div>` : '<p class="aide">Aucun badge.</p>'}
        <div class="barre"><button class="rose" id="b_ok">Enregistrer les badges</button></div></div></div>`;
    for (const it of document.querySelectorAll('.item[data-i]')) it.onclick = () => { lire(); sel = +it.dataset.i; dessiner(); };
    $('b_nouv').onclick = () => { lire(); badges.push({id: 'badge' + (badges.length + 1), nom: 'Nouveau badge', region: 1, couleur: '#ffd86b', couleur2: '#fff3c0'});
      sel = badges.length - 1; dessiner(); };
    if ($('b_suppr')) $('b_suppr').onclick = () => { badges.splice(sel, 1); sel = Math.min(sel, badges.length - 1); dessiner(); };
    if ($('b_nom')) for (const id of ['b_nom', 'b_id', 'b_reg', 'b_type', 'b_ville', 'b_champ', 'b_c1', 'b_c2']) $(id).onchange = () => { lire(); dessiner(); };
    $('b_ok').onclick = async () => {
      lire();
      const r = await appel('badges', {badges});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Badges enregistrés ! Le jeu les prendra à son prochain lancement.', true); await charger();
    };
  };
  const lire = () => {
    const b = badges[sel]; if (!b || !$('b_nom')) return;
    b.nom = val('b_nom'); b.id = versId(val('b_id')); b.region = +val('b_reg') || 1; b.type = val('b_type'); b.ville = val('b_ville');
    b.champion = val('b_champ'); b.couleur = val('b_c1'); b.couleur2 = val('b_c2');
  };
  dessiner();
});

page('maison', ['maison.json'], async () => {
  const mj = copie(D.maison || {});
  const L = {facades: mj.facades || [], sols: mj.sols || [], murs: mj.murs || []};
  const bat = D.batiments, sols = D.solsMaison;
  const opt = (liste, v) => liste.map(n => `<option value="${esc(n)}"${n === v ? ' selected' : ''}>${esc(n)}</option>`).join('');
  const mur = m => `background:repeating-linear-gradient(${m.motif === 'rayures' ? '90deg' : '45deg'}, ${esc(m.couleur || '#f3e6d0')} 0 10px, ${esc(m.couleur2 || '#e6d4b8')} 10px 20px)`;
  const dessiner = () => {
    $('page').innerHTML = `<div class="boite"><h2>La maison du joueur</h2>
      <p class="aide">Au Village des Joueurs, chacun choisit la <b>façade</b> de sa maison (le panneau de son domaine). Dedans, en mode Décorer,
        il change le <b>sol</b> et les <b>murs</b>. Les meubles sont des objets de sorte « Meuble » (onglet Objets).</p></div>
    <div class="boite"><h3>Façades (${L.facades.length})</h3><table class="tableau"><tr><th>Nom</th><th>Bâtiment</th><th></th></tr>
      ${L.facades.map((x, i) => `<tr data-k="facades" data-i="${i}"><td><input class="m_nom" value="${esc(x.nom || '')}"></td>
        <td><select class="m_id">${opt(bat, x.id)}</select></td><td><button class="danger m_suppr">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button class="petit" data-ajout="facades">+ Une façade</button></div></div>
    <div class="boite"><h3>Sols (${L.sols.length})</h3><table class="tableau"><tr><th>Nom</th><th>Identifiant</th><th>Tuile</th><th></th></tr>
      ${L.sols.map((x, i) => `<tr data-k="sols" data-i="${i}"><td><input class="m_nom" value="${esc(x.nom || '')}"></td>
        <td><input class="m_id" value="${esc(x.id || '')}" style="width:130px"></td><td><select class="m_tuile">${opt(sols, x.tuile || x.id)}</select></td>
        <td><button class="danger m_suppr">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button class="petit" data-ajout="sols">+ Un sol</button></div></div>
    <div class="boite"><h3>Murs (${L.murs.length})</h3><table class="tableau"><tr><th></th><th>Nom</th><th>Identifiant</th><th>Couleur</th><th>Deuxième couleur</th><th>Motif</th><th></th></tr>
      ${L.murs.map((x, i) => `<tr data-k="murs" data-i="${i}"><td><span style="display:inline-block;width:40px;height:26px;border-radius:6px;${mur(x)}"></span></td>
        <td><input class="m_nom" value="${esc(x.nom || '')}"></td><td><input class="m_id" value="${esc(x.id || '')}" style="width:120px"></td>
        <td><input type="color" class="m_c1" value="${esc(x.couleur || '#f3e6d0')}"></td><td><input type="color" class="m_c2" value="${esc(x.couleur2 || '#e6d4b8')}"></td>
        <td><select class="m_motif">${MOTIFS_MUR.map(m => `<option${x.motif === m ? ' selected' : ''}>${m}</option>`).join('')}</select></td>
        <td><button class="danger m_suppr">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button class="petit" data-ajout="murs">+ Un mur</button></div></div>
    <div class="barre"><button class="rose" id="m_ok">Enregistrer la maison</button></div>`;
    for (const tr of document.querySelectorAll('tr[data-k]')) tr.querySelector('.m_suppr').onclick = () => { lire(); L[tr.dataset.k].splice(+tr.dataset.i, 1); dessiner(); };
    for (const b of document.querySelectorAll('[data-ajout]')) b.onclick = () => { lire(); const k = b.dataset.ajout, n = L[k].length + 1;
      L[k].push(k === 'facades' ? {id: bat[0], nom: 'Nouvelle façade'} : k === 'sols' ? {id: 'sol' + n, nom: 'Nouveau sol', tuile: sols[0]}
        : {id: 'mur' + n, nom: 'Nouveau mur', couleur: '#f3e6d0', couleur2: '#e6d4b8', motif: 'uni'}); dessiner(); };
    for (const e of document.querySelectorAll('.m_c1, .m_c2, .m_motif')) e.onchange = () => { lire(); dessiner(); };
    $('m_ok').onclick = async () => {
      lire();
      const r = await appel('maison', L);
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Maison enregistrée !', true); await charger();
    };
  };
  const lire = () => {
    for (const tr of document.querySelectorAll('tr[data-k]')) {
      const x = L[tr.dataset.k][+tr.dataset.i], q = c => tr.querySelector(c);
      x.nom = q('.m_nom').value; x.id = tr.dataset.k === 'facades' ? q('.m_id').value : versId(q('.m_id').value);
      if (q('.m_tuile')) x.tuile = q('.m_tuile').value;
      if (q('.m_c1')) { x.couleur = q('.m_c1').value; x.couleur2 = q('.m_c2').value; x.motif = q('.m_motif').value; }
    }
  };
  dessiner();
});

page('minijeux', ['minijeux.json'], async () => {
  const mj = copie(D.minijeux || {});
  const jeux = mj.jeux || [], concours = mj.concours || [];
  const dessiner = () => {
    $('page').innerHTML = `<div class="boite"><h2>Les mini-jeux</h2>
      <p class="aide">Pose une <b>Borne de mini-jeu</b> dans une carte (onglet Cartes) et choisis son jeu. Chaque jeu se joue seul ou à deux sur la même console.
        À la fin, le joueur gagne des pièces (les points × les pièces par point), et son score part au concours de la semaine.</p>
      <table class="tableau"><tr><th>Jeu</th><th>Nom</th><th>Explication</th><th>Durée (s)</th><th>Pièces / point</th></tr>
      ${jeux.map((j, i) => `<tr data-j="${i}"><td>${esc(j.id)}</td><td><input class="j_nom" value="${esc(j.nom || '')}"></td>
        <td><input class="j_aide" value="${esc(j.aide || '')}" style="width:360px"></td>
        <td><input class="j_s" type="number" min="10" max="600" value="${j.secondes || 45}" style="width:70px"></td>
        <td><input class="j_p" type="number" min="0" max="50" value="${j.pieces ?? 4}" style="width:70px"></td></tr>`).join('')}</table></div>
    <div class="boite"><h2>Les concours</h2>
      <p class="aide">Chaque semaine, le meilleur score de chaque joueur du NAS est gardé ; un <b>Pupitre de concours</b> montre le classement.
        Les trois premiers de la semaine passée reçoivent les prix. Avec des dates (mois-jour), c'est un concours de saison :
        il passe avant le concours de toute l'année du même jeu.</p>
      <table class="tableau"><tr><th>Nom</th><th>Identifiant</th><th>Jeu</th><th>Du</th><th>Au</th><th>1er prix</th><th>2e prix</th><th>3e prix</th><th></th></tr>
      ${concours.map((c, i) => `<tr data-c="${i}"><td><input class="c_nom" value="${esc(c.nom || '')}"></td><td><input class="c_id" value="${esc(c.id || '')}" style="width:130px"></td>
        <td><select class="c_jeu">${jeux.map(j => `<option value="${esc(j.id)}"${c.jeu === j.id ? ' selected' : ''}>${esc(j.nom)}</option>`).join('')}</select></td>
        <td><input class="c_du" value="${esc(c.du || '')}" placeholder="mm-jj" style="width:64px"></td><td><input class="c_au" value="${esc(c.au || '')}" placeholder="mm-jj" style="width:64px"></td>
        ${[0, 1, 2].map(k => `<td><input class="c_p${k}" value="${esc((c.prix || [])[k] || '')}" placeholder="objet:nombre" style="width:150px"></td>`).join('')}
        <td><button class="danger c_suppr">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button class="petit" id="c_ajout">+ Un concours</button></div></div>
    <div class="barre"><button class="rose" id="mj_ok">Enregistrer</button></div>`;
    for (const tr of document.querySelectorAll('tr[data-c]')) tr.querySelector('.c_suppr').onclick = () => { lire(); concours.splice(+tr.dataset.c, 1); dessiner(); };
    $('c_ajout').onclick = () => { lire(); concours.push({id: 'concours' + (concours.length + 1), nom: 'Nouveau concours', jeu: (jeux[0] || {}).id || 'baies', prix: []}); dessiner(); };
    $('mj_ok').onclick = async () => {
      lire();
      const r = await appel('minijeux', {jeux, concours});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Mini-jeux et concours enregistrés !', true); await charger();
    };
  };
  const lire = () => {
    for (const tr of document.querySelectorAll('tr[data-j]')) { const j = jeux[+tr.dataset.j], q = c => tr.querySelector(c);
      j.nom = q('.j_nom').value; j.aide = q('.j_aide').value; j.secondes = +q('.j_s').value; j.pieces = +q('.j_p').value; }
    for (const tr of document.querySelectorAll('tr[data-c]')) { const c = concours[+tr.dataset.c], q = k => tr.querySelector(k);
      c.nom = q('.c_nom').value; c.id = versId(q('.c_id').value); c.jeu = q('.c_jeu').value; c.du = q('.c_du').value.trim(); c.au = q('.c_au').value.trim();
      c.prix = [0, 1, 2].map(k => q('.c_p' + k).value.trim()).filter(Boolean);
      if (!c.du) delete c.du; if (!c.au) delete c.au; }
  };
  dessiner();
});

/* ------------------------------------------------------------------ tutoriels */
/* ce que le jeu sait compter (même liste que CPT_NOMS dans source/quetes.h et COMPTEURS_JEU dans serveur.py) */
const COMPTEURS_TUTO = [
  ['Aventure', [['attraper', 'Animones attrapés'], ['vaincre', 'combats gagnés'], ['calin', 'câlins'], ['marcher', 'pas'], ['pecher', 'pêches'],
    ['equipe', 'Animones dans l\'équipe (état)'], ['acheter', 'objets achetés en boutique']]],
  ['Menu', [['ouvrir-carnet', 'ouvrir le carnet'], ['ouvrir-carte', 'ouvrir la carte du monde'], ['ouvrir-equipe', 'ouvrir l\'équipe'], ['ouvrir-sac', 'ouvrir le sac'],
    ['ouvrir-pedia', 'ouvrir l\'Animopédia'], ['ouvrir-succes', 'ouvrir les Succès'], ['ouvrir-collections', 'ouvrir les Collections'], ['ouvrir-competences', 'ouvrir les Compétences'],
    ['ouvrir-aventures', 'ouvrir les Aventures']]],
  ['Jardin, établi, cuisine', [['planter', 'graines plantées'], ['arroser', 'plantes arrosées'], ['recolte-jardin', 'récoltes au jardin'], ['recolter', 'récoltes (jardin et ranch)'],
    ['ouvrir-etabli', 'ouvrir l\'établi'], ['fabriquer', 'objets fabriqués à l\'établi'], ['ouvrir-cuisine', 'ouvrir une cuisinière'], ['cuisiner', 'plats cuisinés']]],
  ['Ranch et village', [['ouvrir-ranch', 'ouvrir le ranch (Fermière)'], ['ranch-placer', 'Animones installés au ranch'], ['ranch', 'Animones au ranch (état)'],
    ['ranch-produit', 'produits ramassés'], ['enclos-placer', 'Animones installés dans l\'enclos'], ['enclos', 'Animones dans l\'enclos (état)'],
    ['terrain', 'a un terrain au Village (état)'], ['ouvrir-panneau', 'lire le panneau de son domaine'], ['champs', 'parcelles de son domaine (état)'], ['meuble', 'meubles posés']]],
  ['Cartes (Duel)', [['ouvrir-cartes', 'ouvrir les Cartes'], ['ouvrir-deck', 'regarder son deck'], ['duel-joue', 'duels joués'], ['duel-gagne', 'duels gagnés'],
    ['booster', 'boosters ouverts'], ['cartes', 'cartes différentes (état)'], ['carte-photo', 'cartes du Studio photo'], ['route-cartes', 'Routes des Cartes finies'], ['jouer', 'parties (duels, mini-jeux)']]],
  ['Monde vivant et autres', [['ouvrir-missions', 'lire le tableau des missions'], ['missions', 'missions du jour réussies (état)'], ['expedition', 'expéditions lancées'],
    ['talkie', 'messages au talkie-walkie']]],
  ['Grande mise à jour', [['miner', 'coups de pioche dans les filons'], ['coudre', 'coutures à la machine'], ['beaute', 'concours de beauté'],
    ['quetes', 'quêtes réussies'], ['missions-jour', 'missions du jour réussies'], ['missions-semaine', 'missions de la semaine réussies'], ['ngplus', 'Nouvelles parties+']]],
];
const CONDS_TUTO = [['', '(aucune : dès que celui d\'avant est fini)'], ['visite', 'à la première visite d\'une carte'], ['drapeau', 'si un drapeau est posé'],
  ['pasdrapeau', 'si un drapeau n\'est pas posé'], ['quete', 'selon une quête'], ['objet', 'si le joueur a un objet'], ['compteur', 'quand un compteur atteint…'],
  ['enligne', 'si la partie est sur le NAS'], ['talkie', 'si le talkie-walkie est allumé'], ['studio', 'si le Studio photo est ouvert'], ['jour', 'le jour'], ['nuit', 'la nuit']];
const ETATS_QUETE_T = [['finie', 'finie'], ['encours', 'en cours'], ['nouvelle', 'pas commencée']];

page('tutoriels', ['tutoriels.json'], async () => {
  const src = D.tutoriels || {};
  const R = Object.assign({actif: true, en_meme_temps: 3, bandeau: true, passer: true, pause: 4, qui: 'Professeur Tilleul'}, copie(src.reglages || {}));
  const T = copie(src.tutoriels || []);
  let sel = T.length ? 0 : -1, modifie = false;
  { const aller = D2.fiche; const k = T.findIndex(t => t.id === aller); if (k >= 0) sel = k; }   /* venu de la recherche (Ctrl+K) */
  const o = (l, v) => l.map(([k, n]) => `<option value="${esc(k)}"${k === v ? ' selected' : ''}>${esc(n)}</option>`).join('');
  const optCpt = v => COMPTEURS_TUTO.map(([g, l]) => `<optgroup label="${esc(g)}">${o(l, v)}</optgroup>`).join('');
  const nomCpt = k => { for (const [, l] of COMPTEURS_TUTO) for (const [c, n] of l) if (c === k) return n; return k; };
  const apresOpts = id => [['', '(aucun : tout de suite)'], ...T.filter(t => t.id !== id).map(t => [t.id, 'Tutoriel : ' + (t.nom || t.id)]),
    ...(D.quetes || []).map(q => [q.id, 'Quête : ' + q.nom])];
  const objOpts = v => `<option value="">(rien)</option>${o(D.objets.map(x => [x.id, x.nom]), v)}`;
  const resume = t => (t.etapes || []).map(e => e.type === 'compteur' ? nomCpt(e.compteur) + (e.nombre > 1 ? ' ×' + e.nombre : '') : e.type).join(' → ');

  const dessiner = () => {
    $('page').innerHTML = `<div class="boite" style="margin:14px 14px 0"><h2>Les tutoriels</h2>
      <p class="aide">Des quêtes qui <b>commencent toutes seules</b> au bon moment (après un autre tutoriel ou une quête, et quand leur condition est vraie),
        guident le joueur <b>étape par étape</b> (le carnet montre le conseil de l'étape en cours, le bandeau la suit) et <b>se terminent toutes seules</b> avec leur récompense.
        Chaque étape « compteur » attend que le joueur fasse quelque chose (planter, ouvrir un booster, gagner un duel...). Un joueur qui sait déjà le faire
        le réussit d'un coup, sans long discours. Dans le jeu : Options → Confort et accessibilité → Tutoriels (oui / non), et « Passer » dans le carnet.</p>
      <div class="rang">
        <label class="case"><input type="checkbox" id="tr_actif"${R.actif ? ' checked' : ''}> tutoriels allumés</label>
        <label class="case"><input type="checkbox" id="tr_bandeau"${R.bandeau ? ' checked' : ''}> le bandeau montre le tutoriel en cours d'abord</label>
        <label class="case"><input type="checkbox" id="tr_passer"${R.passer ? ' checked' : ''}> le joueur peut en passer un (carnet)</label>
      </div>
      <div class="rang">${champ('Combien à la fois', R.en_meme_temps, 'tr_max', 'number', 'min="1" max="10"')}
        ${champ('Pause entre deux (secondes)', R.pause, 'tr_pause', 'number', 'min="1" max="120"')}
        ${champ('Qui parle (par défaut)', R.qui, 'tr_qui')}</div></div>
      <div class="deux"><div class="liste">
        <button class="rose" style="width:100%;margin-bottom:8px" id="tu_nouveau">+ Nouveau tutoriel</button>
        <div id="tu_liste">${T.map((t, i) => `<div class="item${i === sel ? ' sel' : ''}" data-i="${i}"><div><div>${t.actif === false ? '⏸ ' : ''}${esc(t.nom || t.id)}</div>
          <div class="n">${esc(resume(t))}</div></div></div>`).join('')}</div></div>
        <div class="fiche" id="tu_fiche">${sel < 0 ? '<p class="aide">Pas encore de tutoriel.</p>' : fiche(T[sel])}</div></div>
      <div class="barre" style="padding:0 14px 14px"><button class="rose" id="tu_ok">Enregistrer les tutoriels</button>
        <span class="aide" id="tu_modif">${modifie ? 'Modifications pas encore enregistrées.' : ''}</span></div>`;
    for (const d of document.querySelectorAll('#tu_liste .item')) d.onclick = () => { lire(); sel = +d.dataset.i; dessiner(); };
    $('tu_nouveau').onclick = () => { lire(); T.push({id: '', nom: 'Nouveau tutoriel', description: '', etapes: [{type: 'compteur', compteur: 'planter', nombre: 1, texte: '', aide: ''}], recompense: {}});
      sel = T.length - 1; touche(); dessiner(); };
    $('tu_ok').onclick = enregistrer;
    for (const x of document.querySelectorAll('#page input, #page select, #page textarea')) x.addEventListener('change', touche);
    if (sel >= 0) brancherFiche();
  };
  const touche = () => { modifie = D2.change = true; const m = $('tu_modif'); if (m) m.textContent = 'Modifications pas encore enregistrées.'; };

  const fiche = t => {
    const si = t.si || {}, r = t.recompense || {}, [ro, rn] = String(r.objet || '').split(':'), [co, cn] = String(t.cadeau || '').split(':');
    return `<div class="ligne entete"><b style="flex:1">${esc(t.nom || 'Tutoriel')}</b>
        <button class="petit" id="tu_haut" title="Plus tôt dans la liste">↑</button><button class="petit" id="tu_bas" title="Plus tard">↓</button>
        <button class="danger petit" id="tu_suppr">Supprimer</button></div>
      <div class="rang">${champ('Nom (dans le carnet)', t.nom || '', 'tu_nom')}
        ${champ('Identifiant (minuscules, sans accent)', t.id || '', 'tu_id', 'text', t.id && (src.tutoriels || []).some(x => x.id === t.id) ? 'readonly' : '')}
        ${champ('Qui parle (vide : celui des réglages)', t.qui || '', 'tu_qui')}</div>
      <label class="case"><input type="checkbox" id="tu_actif"${t.actif !== false ? ' checked' : ''}> ce tutoriel est en service</label>
      <label>Ce que le carnet raconte</label><textarea id="tu_desc" rows="2">${esc(t.description || '')}</textarea>
      <label>Ce qu'on lui dit au début (une ligne = une bulle)</label><textarea id="tu_debut" rows="2">${esc(pages(t.debut))}</textarea>
      <label>Ce qu'on lui dit à la fin</label><textarea id="tu_fin" rows="2">${esc(pages(t.fin))}</textarea>
      <h3>Quand commence-t-il ?</h3>
      <div class="rang"><div><label>Après</label><select id="tu_apres">${o(apresOpts(t.id), t.apres || '')}</select></div>
        <div><label>Et seulement</label><select id="tu_si">${o(CONDS_TUTO, si.type || '')}</select></div></div>
      <div class="ligne" id="tu_si_det">${detailSi(si)}</div>
      <div class="ligne"><span class="petit-texte">Cadeau au début (pour pouvoir le faire tout de suite)</span>
        <select id="tu_cad" style="flex:1">${objOpts(co || '')}</select> × <input id="tu_cadn" type="number" min="1" max="99" value="${parseInt(cn, 10) || 1}" style="width:70px"></div>
      <h3>Les étapes</h3>
      <div class="aide">Dans l'ordre. Le « texte » est l'objectif (carnet et bandeau), le « conseil » explique où aller et quoi toucher.
        Vide, le texte est écrit par le jeu (ex. « Planter 2 graine(s) »). Les compteurs marqués « (état) » regardent la partie, les autres comptent depuis toujours.</div>
      <div id="tu_etapes">${(t.etapes || []).map((e, i) => etape(e, i, (t.etapes || []).length)).join('')}</div>
      <button class="petit" id="tu_eplus">+ une étape</button>
      <h3>La récompense</h3>
      <div class="ligne"><select id="tu_robj" style="flex:1">${objOpts(ro || '')}</select> × <input id="tu_rn" type="number" min="1" max="99" value="${parseInt(rn, 10) || 1}" style="width:70px"></div>
      <div class="rang">${champ('Pièces', r.argent || 0, 'tu_rarg', 'number')}${champ('Drapeau posé à la fin (facultatif)', r.drapeau || '', 'tu_rdrap')}</div>`;
  };
  const detailSi = si => {
    switch (si.type) {
      case 'visite': return `<span class="petit-texte">carte</span><select id="si_carte" style="flex:1">${o(D.cartes.map(k => [k.id, k.nom]), si.carte)}</select>`;
      case 'drapeau': case 'pasdrapeau': return `<input id="si_drap" list="tu_draps" value="${esc(si.drapeau || '')}" placeholder="drapeau" style="flex:1">
        <datalist id="tu_draps">${(D.drapeaux || []).map(d => `<option value="${esc(d)}">`).join('')}</datalist>`;
      case 'quete': return `<select id="si_quete" style="flex:1">${o((D.quetes || []).map(q => [q.id, q.nom]), si.quete)}</select>
        <select id="si_etat">${o(ETATS_QUETE_T, si.etat || 'finie')}</select>`;
      case 'objet': return `<select id="si_obj" style="flex:1">${o(D.objets.map(x => [x.id, x.nom]), si.objet)}</select> × <input id="si_n" type="number" min="1" value="${si.nombre || 1}" style="width:70px">`;
      case 'compteur': return `<select id="si_cpt" style="flex:1">${optCpt(si.compteur)}</select> ≥ <input id="si_n" type="number" min="1" value="${si.nombre || 1}" style="width:70px">`;
      default: return '';
    }
  };
  const etape = (e, i, n) => `<div class="repl" data-e="${i}">
      <div class="ligne entete"><b>Étape ${i + 1}</b>
        <select class="e_type">${o([['compteur', 'Faire quelque chose (compteur)'], ['objet', 'Avoir des objets'], ['attraper', 'Attraper un Animone'], ['especes', 'Animones différents'], ['drapeau', 'Un drapeau']], e.type || 'compteur')}</select>
        <button class="petit e_h">↑</button><button class="petit e_b">↓</button>${n > 1 ? '<button class="petit e_x">×</button>' : ''}</div>
      <div class="ligne">${e.type === 'objet' ? `<select class="e_obj" style="flex:1">${o(D.objets.map(x => [x.id, x.nom]), e.objet)}</select>`
        : e.type === 'attraper' ? `<select class="e_esp" style="flex:1">${o(D.creatures.map(c => [c.id, c.nom]), e.espece)}</select>`
        : e.type === 'drapeau' ? `<input class="e_drap" value="${esc(e.drapeau || '')}" placeholder="drapeau" style="flex:1">`
        : e.type === 'especes' ? '' : `<select class="e_cpt" style="flex:1">${optCpt(e.compteur)}</select>`}
        ${e.type !== 'drapeau' ? `<span class="petit-texte">combien</span><input class="e_n" type="number" min="1" value="${e.nombre || 1}" style="width:80px">` : ''}</div>
      <input class="e_texte" maxlength="80" value="${esc(e.texte || '')}" placeholder="Objectif (ex. « Planter une graine »)">
      <textarea class="e_aide" rows="2" maxlength="200" placeholder="Conseil (ex. « Marche sur une parcelle de ton potager et appuie sur A »)">${esc(e.aide || '')}</textarea></div>`;

  const lire = () => {
    R.actif = coche('tr_actif'); R.bandeau = coche('tr_bandeau'); R.passer = coche('tr_passer');
    R.en_meme_temps = Math.max(1, num('tr_max', 3)); R.pause = Math.max(1, num('tr_pause', 4)); R.qui = val('tr_qui').trim() || 'Professeur Tilleul';
    if (sel < 0 || !$('tu_nom')) return;
    const t = T[sel];
    t.nom = val('tu_nom'); t.id = val('tu_id').trim().toLowerCase(); t.qui = val('tu_qui').trim();
    if (coche('tu_actif')) delete t.actif; else t.actif = false;
    t.description = val('tu_desc'); t.debut = dePages(val('tu_debut')); t.fin = dePages(val('tu_fin'));
    t.apres = val('tu_apres');
    const st = val('tu_si');
    if (!st) delete t.si;
    else {
      const si = {type: st};
      if (st === 'visite') si.carte = val('si_carte') || (D.cartes[0] || {}).id;
      if (st === 'drapeau' || st === 'pasdrapeau') si.drapeau = val('si_drap').trim();
      if (st === 'quete') { si.quete = val('si_quete') || ((D.quetes || [])[0] || {}).id; si.etat = val('si_etat') || 'finie'; }
      if (st === 'objet') { si.objet = val('si_obj') || (D.objets[0] || {}).id; si.nombre = num('si_n', 1); }
      if (st === 'compteur') { si.compteur = val('si_cpt') || 'attraper'; si.nombre = num('si_n', 1); }
      t.si = si;
    }
    t.cadeau = val('tu_cad') ? val('tu_cad') + ':' + Math.max(1, num('tu_cadn', 1)) : '';
    t.etapes = [...document.querySelectorAll('#tu_etapes .repl')].map(d => {
      const q = c => d.querySelector(c), ty = q('.e_type').value, e = {type: ty};
      if (ty === 'compteur') e.compteur = q('.e_cpt') ? q('.e_cpt').value : 'planter';
      if (ty === 'objet') e.objet = q('.e_obj') ? q('.e_obj').value : (D.objets[0] || {}).id;
      if (ty === 'attraper') e.espece = q('.e_esp') ? q('.e_esp').value : (D.creatures[0] || {}).id;
      if (ty === 'drapeau') e.drapeau = q('.e_drap') ? q('.e_drap').value.trim() : '';
      if (ty !== 'drapeau') e.nombre = Math.max(1, +(q('.e_n') || {}).value || 1);
      e.texte = q('.e_texte').value; e.aide = q('.e_aide').value;
      return e;
    });
    t.recompense = {objet: val('tu_robj') ? val('tu_robj') + ':' + Math.max(1, num('tu_rn', 1)) : '', argent: num('tu_rarg'), drapeau: val('tu_rdrap').trim()};
  };
  const brancherFiche = () => {
    if (!T[sel].id) $('tu_nom').oninput = () => { $('tu_id').value = versId(val('tu_nom')); };
    $('tu_si').onchange = () => { lire(); touche(); dessiner(); };
    $('tu_eplus').onclick = () => { lire(); if (T[sel].etapes.length < 12) T[sel].etapes.push({type: 'compteur', compteur: 'planter', nombre: 1, texte: '', aide: ''}); touche(); dessiner(); };
    $('tu_suppr').onclick = () => { if (!confirm('Supprimer ce tutoriel ? (il disparaît à l\'enregistrement)')) return; T.splice(sel, 1); sel = Math.min(sel, T.length - 1); touche(); dessiner(); };
    $('tu_haut').onclick = () => { lire(); if (sel > 0) { [T[sel - 1], T[sel]] = [T[sel], T[sel - 1]]; sel--; touche(); dessiner(); } };
    $('tu_bas').onclick = () => { lire(); if (sel < T.length - 1) { [T[sel + 1], T[sel]] = [T[sel], T[sel + 1]]; sel++; touche(); dessiner(); } };
    for (const d of document.querySelectorAll('#tu_etapes .repl')) {
      const i = +d.dataset.e, q = c => d.querySelector(c);
      q('.e_type').onchange = () => { lire(); touche(); dessiner(); };
      if (q('.e_x')) q('.e_x').onclick = () => { lire(); T[sel].etapes.splice(i, 1); touche(); dessiner(); };
      q('.e_h').onclick = () => { lire(); const E = T[sel].etapes; if (i) { [E[i - 1], E[i]] = [E[i], E[i - 1]]; touche(); dessiner(); } };
      q('.e_b').onclick = () => { lire(); const E = T[sel].etapes; if (i < E.length - 1) { [E[i + 1], E[i]] = [E[i], E[i + 1]]; touche(); dessiner(); } };
    }
  };
  const enregistrer = async () => {
    lire();
    for (const t of T) if (!t.id) t.id = versId(t.nom);
    const r = await appel('tutoriels', {reglages: R, tutoriels: T});
    if (r.erreur) { dire(r.erreur, false); return; }
    modifie = false; dire('Tutoriels enregistrés ! Le jeu les prendra à son prochain lancement.', true);
    await charger(); D2.fiche = (T[sel] || {}).id; D2.PAGES.tutoriels();
  };
  dessiner();
});

/* ---------- Guide du joueur (contenu/guide.json) ---------- */
page('guide', ['guide.json'], async () => {
  const G = copie(((D.guide || {}).sections) || []);
  let sel = G.length ? 0 : -1, modifie = false;
  const octets = s => new TextEncoder().encode(s || '').length;
  const apercu = s => (s.texte || '').split('\n').map(l => l.trim()).filter(Boolean)
    .map(l => /^[-*] /.test(l) ? `<div class="gj-puce">${esc(l.replace(/^[-*] +/, ''))}</div>` : `<p>${esc(l)}</p>`).join('');
  const dessiner = () => {
    const s = G[sel];
    $('page').innerHTML = `<div class="boite" style="margin:14px 14px 0"><h2>📗 Guide du joueur</h2>
      <p class="aide">Le petit guide que les joueurs lisent dans le jeu : <b>Options → Guide du joueur</b> (aussi depuis l'écran titre).
        Une page = un titre et un texte. Une ligne = un paragraphe ; une ligne qui commence par « - » devient une puce. 24 pages au plus.
        </p></div>
      <div class="deux"><div class="liste">
        <button class="rose" style="width:100%;margin-bottom:8px" id="gj_nouveau">+ Nouvelle page</button>
        <div>${G.map((x, i) => `<div class="item${i === sel ? ' sel' : ''}" data-i="${i}"><div><div>${i + 1}. ${esc(x.titre || '(sans titre)')}</div></div></div>`).join('')}</div></div>
        <div class="fiche">${sel < 0 ? '<p class="aide">Pas encore de page.</p>' : `
          <div class="rang"><div style="flex:1"><label>Titre de la page</label><input id="gj_titre" maxlength="60" value="${esc(s.titre)}"></div></div>
          <label>Texte <span class="petit-texte" id="gj_compte"></span></label>
          <textarea id="gj_texte" rows="14" style="width:100%;font-family:inherit">${esc(s.texte)}</textarea>
          <div class="barre"><button class="petit" id="gj_haut"${sel ? '' : ' disabled'}>↑ Monter</button><button class="petit" id="gj_bas"${sel < G.length - 1 ? '' : ' disabled'}>↓ Descendre</button>
            <button class="petit" id="gj_suppr">Supprimer la page</button></div>
          <h3>Aperçu (comme dans le jeu)</h3><div class="gj-apercu"><div class="gj-titre">${esc(s.titre)}</div><div class="gj-num">${sel + 1} / ${G.length}</div><div id="gj_ap">${apercu(s)}</div></div>`}
          <div class="barre"><button class="rose" id="gj_enr">Enregistrer le guide</button></div>
        </div></div>`;
    for (const d of document.querySelectorAll('.liste .item')) d.onclick = () => { lire(); sel = +d.dataset.i; dessiner(); };
    $('gj_nouveau').onclick = () => { lire(); if (G.length >= 24) { dire('24 pages au plus.', false); return; } G.push({titre: 'Nouvelle page', texte: ''}); sel = G.length - 1; modifie = D2.change = true; dessiner(); };
    $('gj_enr').onclick = enregistrer;
    if (sel < 0) return;
    const compte = () => { const n = octets(val('gj_texte')); $('gj_compte').textContent = `(${n} / 2399 octets)`; $('gj_compte').className = n > 2399 ? 'ko-texte' : 'petit-texte'; };
    compte();
    $('gj_texte').oninput = $('gj_titre').oninput = () => { modifie = D2.change = true; compte(); lire(); $('gj_ap').innerHTML = apercu(G[sel]); };
    $('gj_haut').onclick = () => { lire(); [G[sel - 1], G[sel]] = [G[sel], G[sel - 1]]; sel--; modifie = D2.change = true; dessiner(); };
    $('gj_bas').onclick = () => { lire(); [G[sel + 1], G[sel]] = [G[sel], G[sel + 1]]; sel++; modifie = D2.change = true; dessiner(); };
    $('gj_suppr').onclick = () => { if (!confirm('Supprimer cette page ?')) return; G.splice(sel, 1); sel = Math.min(sel, G.length - 1); modifie = D2.change = true; dessiner(); };
  };
  const lire = () => { if (sel >= 0 && $('gj_titre')) { G[sel].titre = val('gj_titre'); G[sel].texte = val('gj_texte'); } };
  const enregistrer = async () => {
    lire();
    const trop = G.find(s => octets(s.texte) > 2399 || octets(s.titre) > 63);
    if (trop) { dire(`La page « ${trop.titre} » est trop longue pour le jeu : coupe-la en deux.`, false); return; }
    const r = await appel('guide', {sections: G});
    if (r.erreur) { dire(r.erreur, false); return; }
    modifie = false; dire('Guide du joueur enregistré !', true);
    await charger(); D2.PAGES.guide();
  };
  dessiner();
});

D2.COMPTEURS_TUTO = COMPTEURS_TUTO;
})();
