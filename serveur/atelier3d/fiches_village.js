/* fiches_village.js : les pages Jardin, Fêtes, Missions, Médailles, Raid, Village des Joueurs, Ranch et production, Compétences et recettes, Collections,
   reprises de l'atelier d'Animone 2D (saisons.js, vie.js) pour le contenu 3D (voir fiches.js) */
'use strict';
(() => {
const {D, page, val, num, coche, appel, charger, fenetre, champ, nomObjet, nomCreature} = D2;

const optObjetsSorte = (v, sorte) => D.objets.filter(o => !sorte || o.type === sorte || o.id === v)
  .map(o => `<option value="${esc(o.id)}"${o.id === v ? ' selected' : ''}>${esc(o.nom)}</option>`).join('');

page('jardin', ['jardin.json'], async () => {
  const plantes = copie(((D.jardin || {}).plantes) || []);
  const dessiner = () => {
    $('page').innerHTML = `<div class="boite">
      <h2>Les plantes du jardin</h2>
      <p class="aide">Le joueur plante une <b>graine</b> (un objet de sorte « Graine ») dans une <b>parcelle</b> (objet « Parcelle du jardin » de l'onglet Cartes).
        Elle pousse en 3 étapes : il faut l'arroser à chaque étape (la pluie le fait toute seule dehors). Le temps est en minutes réelles ;
        un Animone de type Feuille dans l'équipe le raccourcit d'un quart. Quand elle est mûre, on récolte.</p>
      <p class="aide"><b>Saisons</b> : quand la plante pousse dehors (la saison suit la vraie date). Aucune case cochée : toute l'année.
        Dans une maison ou une serre, tout pousse.</p>
      <table class="tableau jardin"><tr><th>Nom</th><th>Identifiant</th><th>Graine</th><th>Récolte</th><th>Quantité</th><th>Minutes</th><th>Fruits</th><th>Saisons</th><th></th></tr>
      ${plantes.map((p, i) => `<tr data-i="${i}">
        <td><input class="j_nom" value="${esc(p.nom || '')}"></td>
        <td><input class="j_id" value="${esc(p.id || '')}" style="width:110px"></td>
        <td><select class="j_graine">${optObjetsSorte(p.graine, 'graine')}</select></td>
        <td><select class="j_recolte">${optObjetsSorte(p.recolte)}</select></td>
        <td><input class="j_q" type="number" min="1" max="20" value="${p.quantite || 2}" style="width:60px"></td>
        <td><input class="j_min" type="number" min="1" max="10080" value="${p.minutes || 30}" style="width:80px"></td>
        <td><input class="j_coul" type="color" value="${esc(p.couleur || '#e8506a')}"></td>
        <td style="white-space:nowrap">${[['hiver', '❄'], ['printemps', '✿'], ['ete', '☀'], ['automne', '🍂']].map(([k, ic]) =>
          `<label class="case" title="${k}" style="display:inline"><input type="checkbox" class="j_s_${k}"${(p.saisons || []).includes(k) ? ' checked' : ''}>${ic}</label>`).join(' ')}</td>
        <td><button class="danger j_suppr">×</button></td></tr>`).join('')}
      </table>
      <div class="barre"><button id="j_ajout">+ Nouvelle plante</button><button class="rose" id="j_ok">Enregistrer</button></div>
      ${D.objets.some(o => o.type === 'graine') ? '' : '<p class="aide">Crée d\'abord une graine dans l\'onglet Objets (sorte « Graine »).</p>'}
    </div>
    <p class="aide">Ce qu'on cuisine avec les récoltes : onglet <a href="#competences">Compétences et recettes</a>.</p>`;
    const lire = () => { for (const tr of document.querySelectorAll('tr[data-i]')) { const p = plantes[+tr.dataset.i], q = c => tr.querySelector(c);
      p.nom = q('.j_nom').value; p.id = q('.j_id').value.trim().toLowerCase(); p.graine = q('.j_graine').value; p.recolte = q('.j_recolte').value;
      p.quantite = +q('.j_q').value; p.minutes = +q('.j_min').value; p.couleur = q('.j_coul').value;
      p.saisons = ['hiver', 'printemps', 'ete', 'automne'].filter(k => q('.j_s_' + k).checked); } };
    for (const tr of document.querySelectorAll('tr[data-i]')) {
      tr.querySelector('.j_suppr').onclick = () => { lire(); plantes.splice(+tr.dataset.i, 1); dessiner(); };
      tr.querySelector('.j_nom').oninput = e => { const id = tr.querySelector('.j_id'); if (!id.dataset.touche) id.value = versId(e.target.value); };
      tr.querySelector('.j_id').oninput = e => { e.target.dataset.touche = 1; };
    }
    $('j_ajout').onclick = () => { lire(); const g = D.objets.find(o => o.type === 'graine');
      plantes.push({id: '', nom: '', graine: g ? g.id : '', recolte: 'baie-douce', quantite: 2, minutes: 30, couleur: '#e8506a'}); dessiner(); };
    $('j_ok').onclick = async () => {
      lire();
      const r = await appel('jardin', {plantes});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Jardin enregistré ! Le jeu le prendra à son prochain lancement.', true); await charger();
    };
  };
  dessiner();
});

page('fetes', ['fetes.json'], async () => {
  const fetes = copie(((D.fetes || {}).fetes) || []);
  let sel = fetes.length ? 0 : -1;
  const nomEsp = id => (D.creatures.find(c => c.id === id) || {}).nom || id;
  const dessiner = () => {
    const f = fetes[sel];
    $('page').innerHTML = `<div class="deux"><div class="liste">
        <button class="rose" style="width:100%;margin-bottom:8px" id="f_nouv">+ Nouvelle fête</button>
        ${fetes.map((x, i) => `<div class="item${i === sel ? ' sel' : ''}" data-i="${i}"><span class="pastille" style="background:${esc(x.couleur || '#ffd86b')}">&nbsp;</span>
          <div><div>${esc(x.nom || '(sans nom)')}</div><div class="n">du ${esc(x.debut || '?')} au ${esc(x.fin || '?')}</div></div></div>`).join('')}
      </div><div class="fiche">${f ? `
        <div class="rang">${champ('Nom de la fête', f.nom || '', 'e_nom')}${champ('Identifiant', f.id || '', 'e_id')}</div>
        <div class="rang">${champ('Début (mois-jour)', f.debut || '12-20', 'e_debut', 'text', 'placeholder="12-20"')}${champ('Fin (mois-jour)', f.fin || '12-31', 'e_fin', 'text', 'placeholder="12-31"')}
          <div><label>Couleur du bandeau</label><input type="color" id="e_coul" value="${esc(f.couleur || '#ffd86b')}"></div></div>
        <div class="aide">La fin peut être après le 31 décembre : 12-28 → 01-03 marche.</div>
        <div class="rang">${champ('XP gagnée (x)', f.xp || 1, 'e_xp', 'number', 'step="0.1" min="0.5" max="5"')}${champ('Pièces gagnées (x)', f.argent || 1, 'e_ar', 'number', 'step="0.1" min="0.5" max="5"')}
          ${champ('Chance de croiser un Animone de la fête (%)', f.chance != null ? f.chance : 25, 'e_ch', 'number', 'min="0" max="100"')}</div>
        <label>Animones de la fête (ils sortent dans les herbes à la place des autres, selon la chance)</label>
        <div class="coches">${D.creatures.map(c => `<label class="case"><input type="checkbox" class="e_esp" value="${esc(c.id)}"${(f.animones || []).includes(c.id) ? ' checked' : ''}> ${esc(c.nom)}</label>`).join('')}</div>
        <div class="rang"><div><label>Cadeau (une fois par an, en arrivant dans le monde)</label><select id="e_cad"><option value="">aucun</option>${optObjetsSorte(String(f.cadeau || '').split(':')[0])}</select></div>
          ${champ('Combien', parseInt(String(f.cadeau || '').split(':')[1], 10) || 1, 'e_cadq', 'number', 'min="1" max="99"')}</div>
        <label>Message d'accueil</label><textarea id="e_txt">${esc(f.texte || '')}</textarea>
        <div class="barre"><button class="rose" id="e_ok">Enregistrer les fêtes</button><button class="danger" id="e_suppr">Supprimer cette fête</button></div>
        <p class="aide">Animones de la fête : ${(f.animones || []).map(nomEsp).map(esc).join(', ') || 'aucun'}.</p>`
      : '<p class="aide">Une fête : des dates, des Animones qui sortent seulement à ce moment-là, plus d\'XP ou de pièces, un cadeau et un bandeau en haut de l\'écran.</p>'}
      </div></div>`;
    for (const d of document.querySelectorAll('.liste .item')) d.onclick = () => { lire(); sel = +d.dataset.i; dessiner(); };
    $('f_nouv').onclick = () => { lire(); fetes.push({id: '', nom: 'Nouvelle fête', debut: '12-20', fin: '12-31', xp: 1.5, argent: 1.5, chance: 25, animones: [], couleur: '#ffd86b', texte: ''}); sel = fetes.length - 1; dessiner(); };
    if (!f) return;
    $('e_nom').oninput = e => { if (!f.id) $('e_id').value = versId(e.target.value); };
    $('e_suppr').onclick = () => { if (!confirm('Supprimer « ' + (f.nom || f.id) + ' » ?')) return; fetes.splice(sel, 1); sel = fetes.length ? 0 : -1; dessiner(); };
    $('e_ok').onclick = async () => {
      lire();
      const r = await appel('fetes', {fetes});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Fêtes enregistrées ! Le jeu les prendra à son prochain lancement.', true); await charger(); dessiner();
    };
  };
  const lire = () => {
    const f = fetes[sel]; if (!f || !$('e_nom')) return;
    f.nom = val('e_nom'); f.id = val('e_id').trim().toLowerCase() || versId(f.nom); f.debut = val('e_debut').trim(); f.fin = val('e_fin').trim();
    f.couleur = val('e_coul'); f.xp = num('e_xp', 1); f.argent = num('e_ar', 1); f.chance = num('e_ch', 25);
    f.animones = [...document.querySelectorAll('.e_esp:checked')].map(e => e.value);
    f.cadeau = val('e_cad') ? val('e_cad') + ':' + (num('e_cadq', 1) || 1) : ''; f.texte = val('e_txt');
  };
  dessiner();
});

page('missions', ['missions.json'], async () => {
  const ms = copie(((D.missions || {}).missions) || []);
  const SORTES_M = {attraper: 'attraper des Animones', vaincre: 'gagner des combats', recolter: 'récolter au jardin', pecher: 'pêcher', cuisiner: 'cuisiner', marcher: 'marcher (pas)', calin: 'faire des câlins', jouer: 'jouer aux mini-jeux', fabriquer: 'fabriquer à l\'établi', compteur: 'un compteur du jeu (cible)'};
  const dessiner = () => {
    $('page').innerHTML = `<div class="boite"><h2>Les missions du jour et de la semaine</h2>
      <p class="aide">Chaque jour, le tableau d'affichage (objet « Tableau des missions » de l'onglet Cartes) propose <b>3 missions</b> tirées au hasard dans cette liste.
        Dans le texte, <b>{n}</b> devient le nombre à atteindre (entre le minimum et le maximum) et <b>{cible}</b> le nom de la cible.
        Cible : un type (pour « attraper ») ou un objet (pour « récolter » ou « cuisiner ») ; vide = n'importe lequel.
        Pour « un compteur du jeu », la cible est le nom du compteur (${D2.COMPTEURS_TUTO.flatMap(([g, l]) => l.map(x => esc(x[0]))).join(', ')}).
        Cochez <b>Semaine</b> pour une mission de la semaine : chaque lundi, le tableau en tire 3 (réglage dans Progression), plus longues et mieux payées.</p>
      <table class="tableau jardin"><tr><th>Texte</th><th>Sorte</th><th>Cible</th><th>Min</th><th>Max</th><th>Récompense</th><th>×</th><th>Pièces</th><th>Semaine</th><th></th></tr>
      ${ms.map((m, i) => `<tr data-i="${i}"><td><input class="m_t" value="${esc(m.texte || '')}"></td>
        <td><select class="m_s">${Object.entries(SORTES_M).map(([k, n]) => `<option value="${k}"${m.sorte === k ? ' selected' : ''}>${n}</option>`).join('')}</select></td>
        <td><input class="m_c" value="${esc(m.cible || '')}" style="width:100px"></td>
        <td><input class="m_min" type="number" value="${m.min || 1}" style="width:60px"></td><td><input class="m_max" type="number" value="${m.max || 1}" style="width:60px"></td>
        <td><select class="m_r"><option value="">aucune</option>${optObjetsSorte(String(m.recompense || '').split(':')[0])}</select></td>
        <td><input class="m_rq" type="number" value="${parseInt(String(m.recompense || '').split(':')[1], 10) || 1}" style="width:50px"></td>
        <td><input class="m_a" type="number" value="${m.argent || 0}" style="width:70px"></td>
        <td><input class="m_sem" type="checkbox"${m.semaine ? ' checked' : ''}></td>
        <td><button class="danger m_x">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button id="m_ajout">+ Nouvelle mission</button><button class="rose" id="m_ok">Enregistrer</button></div>
      <p class="aide">Types : ${D.types.map(t => esc(t.id)).join(', ')}</p></div>`;
    const lire = () => { for (const tr of document.querySelectorAll('tr[data-i]')) { const m = ms[+tr.dataset.i], q = c => tr.querySelector(c);
      m.texte = q('.m_t').value; m.sorte = q('.m_s').value; m.cible = q('.m_c').value.trim(); m.min = +q('.m_min').value; m.max = +q('.m_max').value;
      m.recompense = q('.m_r').value ? q('.m_r').value + ':' + (+q('.m_rq').value || 1) : ''; m.argent = +q('.m_a').value; m.semaine = q('.m_sem').checked;
      if (!m.id) m.id = versId(m.texte).slice(0, 24) || 'mission'; } };
    for (const tr of document.querySelectorAll('tr[data-i]')) tr.querySelector('.m_x').onclick = () => { lire(); ms.splice(+tr.dataset.i, 1); dessiner(); };
    $('m_ajout').onclick = () => { lire(); ms.push({id: '', texte: 'Attrape {n} Animones', sorte: 'attraper', cible: '', min: 1, max: 3, recompense: 'bulle:2', argent: 100}); dessiner(); };
    $('m_ok').onclick = async () => {
      lire(); const vus = new Set(); for (const m of ms) { let k = m.id; while (vus.has(k)) k += '-2'; m.id = k; vus.add(k); }
      const r = await appel('missions', {missions: ms});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Missions enregistrées !', true); await charger();
    };
  };
  dessiner();
});

page('succes', ['succes.json'], async () => {
  const su = copie(((D.succes || {}).succes) || []);
  const SORTES_S = {jouer: 'parties de mini-jeux', fabriquer: 'objets fabriqués', pris: 'Animones amis', attraper: 'Animones attrapés', vaincre: 'combats gagnés', pecher: 'pêches', cuisiner: 'plats cuisinés', recolter: 'récoltes',
    calin: 'câlins', marcher: 'pas', zones: 'zones complètes', gardiens: 'gardiens battus', missions: 'missions réussies', niveau: 'niveau le plus haut', drapeau: 'un drapeau (cible)',
    compteur: 'un compteur du jeu (cible)', badges: 'badges d\'arène', vus: 'Animones vus', argent: 'pièces en poche'};
  const dessiner = () => {
    $('page').innerHTML = `<div class="boite"><h2>Les médailles</h2>
      <p class="aide">Le jeu compte ce que fait le joueur ; quand le but est atteint, il gagne la médaille, sa récompense, son titre et sa tenue.
        Elles se voient dans le menu du jeu → Médailles. <b>Titre</b> : le titre de joueur gagné (affiché au-dessus du nom en ligne) ;
        <b>Tenue</b> : une tenue débloquée dans la garde-robe, écrite « partie:nom » (par exemple <code>haut:Kimono</code>, <code>chapeau:Couronne</code>).</p>
      <table class="tableau jardin"><tr><th>Nom</th><th>Description</th><th>Ce qu'on compte</th><th>Cible</th><th>But</th><th>Récompense</th><th>×</th><th>Pièces</th><th>Titre</th><th>Tenue</th><th></th></tr>
      ${su.map((s, i) => `<tr data-i="${i}"><td><input class="s_n" value="${esc(s.nom || '')}"></td><td><input class="s_d" value="${esc(s.description || '')}"></td>
        <td><select class="s_s">${Object.entries(SORTES_S).map(([k, n]) => `<option value="${k}"${s.sorte === k ? ' selected' : ''}>${n}</option>`).join('')}</select></td>
        <td><input class="s_c" value="${esc(s.cible || '')}" style="width:90px"></td><td><input class="s_b" type="number" value="${s.but || 1}" style="width:70px"></td>
        <td><select class="s_r"><option value="">aucune</option>${optObjetsSorte(String(s.recompense || '').split(':')[0])}</select></td>
        <td><input class="s_rq" type="number" value="${parseInt(String(s.recompense || '').split(':')[1], 10) || 1}" style="width:50px"></td>
        <td><input class="s_a" type="number" value="${s.argent || 0}" style="width:70px"></td>
        <td><input class="s_ti" value="${esc(s.titre || '')}" style="width:120px"></td><td><input class="s_te" value="${esc(s.tenue || '')}" style="width:120px" placeholder="haut:Kimono" list="s_tenues"></td>
        <td><button class="danger s_x">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button id="s_ajout">+ Nouvelle médaille</button></div>
      <datalist id="s_tenues">${(D.tenues || []).map(t => `<option value="${esc(t)}">`).join('')}</datalist>
      <p class="aide">Les vêtements eux-mêmes (leur forme, leur prix dans la garde-robe, « fermé ») : page d'admin → <a href="/admin#modeles">Modèles 3D → Personnages</a>.</p>
      <div class="barre"><button class="rose" id="s_ok">Enregistrer les médailles</button></div></div>`;
    for (const tr of document.querySelectorAll('tr[data-i]')) tr.querySelector('.s_x').onclick = () => { lire(); su.splice(+tr.dataset.i, 1); dessiner(); };
    $('s_ajout').onclick = () => { lire(); su.push({id: '', nom: 'Nouvelle médaille', description: '', sorte: 'pris', but: 10}); dessiner(); };
    $('s_ok').onclick = async () => {
      lire(); const vus = new Set(); for (const s of su) { let k = s.id || versId(s.nom).slice(0, 24) || 'medaille'; while (vus.has(k)) k += '-2'; s.id = k; vus.add(k); }
      const r = await appel('succes', {succes: su});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Médailles enregistrées !', true); await charger();
    };
  };
  const lire = () => {
    for (const tr of document.querySelectorAll('tr[data-i]')) { const s = su[+tr.dataset.i], q = c => tr.querySelector(c);
      s.nom = q('.s_n').value; s.description = q('.s_d').value; s.sorte = q('.s_s').value; s.cible = q('.s_c').value.trim(); s.but = +q('.s_b').value;
      s.recompense = q('.s_r').value ? q('.s_r').value + ':' + (+q('.s_rq').value || 1) : ''; s.argent = +q('.s_a').value;
      s.titre = q('.s_ti').value.trim(); s.tenue = q('.s_te').value.trim(); }
  };
  dessiner();
});

page('raid', ['raid.json'], async () => {
  const r = Object.assign({actif: true, espece: (D.creatures[0] || {}).id, niveau: 40, pv: 3000, jours: [5, 6], recompense: '', argent: 1000, texte: ''}, D.raid || {});
  const J = ['lundi', 'mardi', 'mercredi', 'jeudi', 'vendredi', 'samedi', 'dimanche'];
  $('page').innerHTML = `<div class="boite"><h2>Le raid du week-end</h2>
    <p class="aide">Un Animone géant apparaît au <b>portail du raid</b> (objet « Portail du raid » de l'onglet Cartes) les jours choisis.
      Ses PV sont <b>partagés par tous les joueurs</b> sur le NAS : chaque combat les fait baisser. Quand il est vaincu, chaque joueur qui l'a combattu reçoit la récompense.
      Tout recommence la semaine suivante. Il faut être relié au NAS pour y participer.</p>
    <label class="case"><input type="checkbox" id="r_actif"${r.actif ? ' checked' : ''}> le raid est ouvert</label>
    <div class="rang"><div><label>L'Animone géant</label><select id="r_esp">${D.creatures.map(c => `<option value="${esc(c.id)}"${c.id === r.espece ? ' selected' : ''}>${esc(c.nom)}</option>`).join('')}</select></div>
      ${champ('Niveau', r.niveau, 'r_niv', 'number', 'min="1" max="100"')}${champ('PV pour tous les joueurs', r.pv, 'r_pv', 'number', 'min="100"')}</div>
    <label>Les jours</label><div class="coches">${J.map((n, i) => `<label class="case"><input type="checkbox" class="r_j" value="${i}"${r.jours.includes(i) ? ' checked' : ''}> ${n}</label>`).join('')}</div>
    <div class="rang"><div><label>Récompense</label><select id="r_rec"><option value="">aucune</option>${optObjetsSorte(String(r.recompense || '').split(':')[0])}</select></div>
      ${champ('Combien', parseInt(String(r.recompense || '').split(':')[1], 10) || 1, 'r_recq', 'number', 'min="1" max="99"')}${champ('Pièces', r.argent || 0, 'r_arg', 'number')}</div>
    <label>Message</label><textarea id="r_txt">${esc(r.texte || '')}</textarea>
    <label class="case"><input type="checkbox" id="r_zero"> remettre ses PV au maximum maintenant (sinon : au début de la semaine prochaine)</label>
    <div class="barre"><button class="rose" id="r_ok">Enregistrer</button></div></div>`;
  $('r_ok').onclick = async () => {
    const c = {actif: coche('r_actif'), espece: val('r_esp'), niveau: num('r_niv', 40), pv: num('r_pv', 3000), jours: [...document.querySelectorAll('.r_j:checked')].map(e => +e.value),
      recompense: val('r_rec') ? val('r_rec') + ':' + (num('r_recq', 1) || 1) : '', argent: num('r_arg', 0), texte: val('r_txt'), recommencer: coche('r_zero')};
    const x = await appel('raid', c);
    if (x.erreur) { dire(x.erreur, false); return; }
    dire('Raid enregistré !', true); await charger();
  };
});

const MILIEUX_NOMS = {village: 'Villages', foret: 'Forêts', route: 'Routes', grotte: 'Grottes', lac: 'Lacs', montagne: 'Montagnes', plage: 'Plages', ligue: 'Lieux des légendes'};
const SAISONS4 = [['hiver', '❄ hiver'], ['printemps', '✿ printemps'], ['ete', '☀ été'], ['automne', '🍂 automne']];
const optObjets = (v, filtre) => D.objets.filter(o => !filtre || filtre(o) || o.id === v)
  .map(o => `<option value="${esc(o.id)}"${o.id === v ? ' selected' : ''}>${esc(o.nom)} (${esc(o.id)})</option>`).join('');
const optEspeces = v => D.creatures.map(c => `<option value="${esc(c.id)}"${c.id === v ? ' selected' : ''}>${esc(c.nom)}</option>`).join('');
/* ---------- le Village des Joueurs ---------- */
page('village', ['village.json'], async () => {
  const v = Object.assign({parcellesDepart: 4, parcellesParLot: 4, parcellesMax: 20, prix: [50000, 100000, 150000, 200000], enclos: 6, parcellesParJardinier: 4},
                          D.village || {});
  $('page').innerHTML = `<div class="boite"><h2>Le Village des Joueurs</h2>
    <p class="aide">Chaque joueur choisit un terrain au village (portail du Village Sakura) : une maison, un établi, un enclos et un jardin de
      <b>20 parcelles au plus</b>. Au début, seules quelques parcelles sont à lui ; les autres s'achètent par lots, au panneau de son terrain.
      Les parcelles s'achètent dans l'ordre des lots (de 4, en carrés de 2 × 2 sur la carte).</p>
    <div class="rang">
      ${champ('Parcelles au départ', v.parcellesDepart, 'vi_dep', 'number', 'min="1" max="20"')}
      ${champ('Parcelles par lot acheté', v.parcellesParLot, 'vi_lot', 'number', 'min="1" max="20"')}
      ${champ('Parcelles au plus', v.parcellesMax, 'vi_max', 'number', 'min="1" max="20"')}
    </div>
    <label>Prix des lots, dans l'ordre (en pièces, séparés par des virgules ; le dernier sert pour les suivants)</label>
    <input id="vi_prix" value="${esc((v.prix || []).join(', '))}">
    <div class="aide" id="vi_resume"></div>
    <h3>L'enclos et les jardiniers</h3>
    <div class="rang">
      ${champ('Animones dans l\'enclos (6 au plus)', v.enclos, 'vi_enc', 'number', 'min="1" max="6"')}
      ${champ('Parcelles dont s\'occupe chaque jardinier', v.parcellesParJardinier, 'vi_pj', 'number', 'min="1" max="20"')}
    </div>
    <p class="aide">Les jardiniers (les types et les Animones choisis dans l'onglet « Ranch et production ») arrosent les plantes de leur maître,
      les récoltent quand elles sont mûres (la récolte attend dans un panier au portillon de l'enclos) et replantent la même graine si le sac en a,
      même quand le jeu est éteint.</p>
    <div class="barre"><button class="rose" id="vi_ok">Enregistrer</button></div></div>`;
  const resume = () => {
    const dep = num('vi_dep', 4), lot = Math.max(1, num('vi_lot', 4)), mx = num('vi_max', 20);
    const prix = val('vi_prix').split(',').map(x => parseInt(x.replace(/\s/g, ''), 10)).filter(x => x >= 0);
    let c = dep, k = 0, total = 0; const etapes = [];
    while (c < mx && prix.length) { const p = prix[Math.min(k, prix.length - 1)], n = Math.min(lot, mx - c); c += n; total += p; etapes.push(`${c} parcelles : ${p.toLocaleString('fr-FR')}`); k++; }
    $('vi_resume').innerHTML = etapes.length ? 'Les lots : ' + etapes.map(esc).join(' · ') + ` — <b>${total.toLocaleString('fr-FR')} pièces</b> pour tout acheter.` : '';
  };
  for (const i of ['vi_dep', 'vi_lot', 'vi_max', 'vi_prix']) $(i).oninput = resume; resume();
  $('vi_ok').onclick = async () => {
    const r = await appel('village', {parcellesDepart: num('vi_dep', 4), parcellesParLot: num('vi_lot', 4), parcellesMax: num('vi_max', 20),
      prix: val('vi_prix').split(',').map(x => parseInt(x.replace(/\s/g, ''), 10)).filter(x => x >= 0), enclos: num('vi_enc', 6), parcellesParJardinier: num('vi_pj', 4)});
    if (r.erreur) { dire(r.erreur, false); return; }
    dire('Village enregistré !', true); await charger();
  };
});

/* ---------- le ranch : ce que produisent les Animones ---------- */
page('production', ['production.json'], async () => {
  const pr = copie(D.production || {});
  const prod = pr.producteurs || [], jard = pr.jardiniers || {types: ['feuille', 'onde'], especes: []};
  let filtre = '';
  const dessiner = () => {
    const parObjet = {};
    for (const p of prod) (parObjet[p.donne] = parObjet[p.donne] || []).push(p.espece);
    $('page').innerHTML = `<div class="boite"><h2>Ranch et production</h2>
      <p class="aide">Les Animones confiés à la fermière (le ranch) ou installés dans l'enclos de sa maison (Village des Joueurs) produisent
        quelque chose avec le temps : une fournée toutes les « heures » (25 % plus vite pour un très bon ami, 4 cœurs ou plus), jusqu'au plafond.
        On ramasse auprès de la fermière ou au portillon de l'enclos. Ce qu'ils produisent sert surtout à l'établi (onglet Compétences et établi).</p>
      <div class="rang">${champ('Plafond : fournées gardées au plus par Animone', pr.plafond || 6, 'pr_plaf', 'number', 'min="1" max="50"')}</div>
      <h3>Qui produit quoi</h3>
      <div class="resume-prod">${Object.entries(parObjet).map(([o, l]) => `<span class="pastille">${esc(nomObjet(o))} : ${l.length}</span>`).join(' ')}</div>
      <div class="ligne"><input id="pr_f" placeholder="Filtrer (Animone ou objet)" value="${esc(filtre)}" style="max-width:280px"></div>
      <table class="tableau"><tr><th>Animone</th><th>Produit</th><th>Toutes les (heures)</th><th>Quantité</th><th></th></tr>
      ${prod.map((p, i) => ({p, i})).filter(({p}) => !filtre || (p.espece + ' ' + nomCreature(p.espece) + ' ' + p.donne + ' ' + nomObjet(p.donne)).toLowerCase().includes(filtre.toLowerCase()))
        .map(({p, i}) => `<tr data-p="${i}"><td><select class="p_esp">${optEspeces(p.espece)}</select></td>
          <td><select class="p_don">${optObjets(p.donne, o => o.type === 'ingredient')}</select></td>
          <td><input class="p_h" type="number" min="0.25" max="168" step="0.25" value="${p.heures}" style="width:80px"></td>
          <td><input class="p_q" type="number" min="1" max="20" value="${p.quantite || 1}" style="width:60px"></td>
          <td><button class="danger petit p_x">×</button></td></tr>`).join('')}</table>
      <div class="barre"><button id="pr_add">+ Un Animone qui produit</button></div>
      <h3>Les jardiniers de l'enclos</h3>
      <p class="aide">Les Animones de ces types (ou ces espèces) s'occupent du jardin de leur maître au Village des Joueurs.</p>
      <div class="ligne">${D.types.map(t => `<label class="case"><input type="checkbox" class="jt" value="${esc(t.id)}"${(jard.types || []).includes(t.id) ? ' checked' : ''}> ${esc(t.nom)}</label>`).join('')}</div>
      <label>Et ces Animones (identifiants séparés par des virgules)</label><input id="pr_jesp" value="${esc((jard.especes || []).join(', '))}">
      <div class="barre"><button class="rose" id="pr_ok">Enregistrer</button></div>
      <p class="aide">Les produits sont des objets de sorte « Ingrédient » : crée-les dans l'onglet Objets.</p></div>`;
    const lire = () => { for (const tr of document.querySelectorAll('tr[data-p]')) { const p = prod[+tr.dataset.p], q = s => tr.querySelector(s);
      p.espece = q('.p_esp').value; p.donne = q('.p_don').value; p.heures = +q('.p_h').value || 4; p.quantite = +q('.p_q').value || 1; } };
    $('pr_f').oninput = e => { lire(); filtre = e.target.value; dessiner(); $('pr_f').focus(); $('pr_f').setSelectionRange(filtre.length, filtre.length); };
    for (const tr of document.querySelectorAll('tr[data-p]')) tr.querySelector('.p_x').onclick = () => { lire(); prod.splice(+tr.dataset.p, 1); dessiner(); };
    $('pr_add').onclick = () => { lire(); const pris = new Set(prod.map(p => p.espece)); const c = D.creatures.find(x => !pris.has(x.id));
      prod.push({espece: c ? c.id : '', donne: (D.objets.find(o => o.type === 'ingredient') || {}).id || '', heures: 4, quantite: 1}); filtre = ''; dessiner(); };
    $('pr_ok').onclick = async () => {
      lire();
      const r = await appel('production', {plafond: num('pr_plaf', 6), producteurs: prod,
        jardiniers: {types: [...document.querySelectorAll('.jt:checked')].map(x => x.value), especes: val('pr_jesp').split(',').map(x => x.trim()).filter(Boolean)}});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Production enregistrée !', true); await charger();
    };
  };
  dessiner();
});

/* ---------- les compétences, et les recettes par niveau ---------- */
page('competences', ['competences.json', 'recettes.json'], async () => {
  const comps = copie(((D.competences || {}).competences) || []);
  const recettes = copie(((D.recettes || {}).recettes) || []);
  let lieu = 'etabli';
  const dessiner = () => {
    const rec = recettes.map((r, i) => ({r, i})).filter(({r}) => (r.lieu || 'cuisine') === lieu).sort((a, b) => (a.r.niveau || 1) - (b.r.niveau || 1));
    $('page').innerHTML = `<div class="boite"><h2>Les compétences</h2>
      <p class="aide">Le joueur gagne de l'expérience en agissant : <b>artisanat</b> à l'établi, <b>cuisine</b> à la cuisinière, <b>jardinage</b> en récoltant,
        <b>élevage</b> en ramassant la production du ranch, <b>pêche</b>, <b>exploration</b> en trouvant les trésors des collections,
        <b>minage</b> aux filons des grottes (avec une pioche), <b>couture</b> à la machine à coudre.
        « Gain » : l'expérience d'une action (une recette peut donner plus) ; « nouveauté » : le bonus d'une trouvaille jamais vue.
        Les identifiants artisanat, cuisine, jardinage, elevage, peche, exploration, minage et couture sont ceux que le jeu utilise.</p>
      <div class="competences">${comps.map((c, i) => `<div class="carte-comp" data-c="${i}">
        <div class="rang"><div><label>Nom</label><input class="c_nom" value="${esc(c.nom)}"></div>
          <div><label>Identifiant</label><input class="c_id" value="${esc(c.id)}"></div>
          <div><label>Gain</label><input class="c_gain" type="number" min="0" max="1000" value="${c.gain}"></div>
          <div><label>Nouveauté</label><input class="c_nouv" type="number" min="0" max="1000" value="${c.nouveau || 0}"></div></div>
        <label>Description</label><input class="c_desc" value="${esc(c.description || '')}">
        <table class="tableau petit-tab"><tr><th>Niveau</th><th>XP à atteindre</th><th>Titre</th><th></th></tr>
          ${(c.niveaux || []).map((n, k) => `<tr data-n="${k}"><td>${k + 1}</td><td>${k ? `<input class="n_xp" type="number" min="1" value="${n.xp}" style="width:90px">` : '0'}</td>
            <td><input class="n_t" value="${esc(n.titre || '')}"></td><td>${k ? '<button class="petit danger n_x">×</button>' : ''}</td></tr>`).join('')}</table>
        <div class="barre"><button class="petit c_niv">+ Un niveau</button><button class="petit danger c_x">Supprimer la compétence</button></div></div>`).join('')}</div>
      <div class="barre"><button id="c_add">+ Une compétence</button><button class="rose" id="c_ok">Enregistrer les compétences</button></div></div>
      <div class="boite"><h2>Les recettes, par niveau</h2>
        <p class="aide">À l'établi, chaque niveau d'Artisanat débloque de nouvelles recettes (niveau 1 : la Bulle ; niveau 2 : la Super Bulle…).
          Les ingrédients viennent surtout de ce que produisent les Animones du ranch. « XP » vide : l'expérience dépend du niveau.
          Outils, récolte et commandes : page <a href="#craft">Craft et cuisine</a>.</p>
        <div class="ligne"><button class="${lieu === 'etabli' ? 'actif' : ''}" data-l="etabli">Établi (Artisanat)</button><button class="${lieu === 'cuisine' ? 'actif' : ''}" data-l="cuisine">Cuisinière (Cuisine)</button><button class="${lieu === 'couture' ? 'actif' : ''}" data-l="couture">Machine à coudre (Couture)</button></div>
        ${lieu === 'couture' ? '<p class="aide">À la machine à coudre, une recette peut coudre une <b>tenue</b> : « partie:nom de la forme » (haut:Kimono, chapeau:Oreilles de chat…, les noms de la garde-robe). Le héros la gagne (garçon et fille), comme avec un succès.</p>' : ''}
        <table class="tableau"><tr><th>Niveau</th><th>Ingrédients</th><th>Donne</th><th>Combien</th>${lieu === 'couture' ? '<th>ou une tenue</th>' : ''}<th>XP</th><th title="Cachée tant que le joueur n'a pas reçu le plan ou la recette">À trouver</th><th></th></tr>
        ${rec.map(({r, i}) => `<tr data-r="${i}"><td><input class="r_niv" type="number" min="1" max="12" value="${r.niveau || 1}" style="width:60px"></td>
          <td><input class="r_ing" value="${esc(r.ingredients || '')}" placeholder="laine-douce:2, perle-nacree:1"></td>
          <td><select class="r_don">${lieu === 'couture' ? '<option value="">(une tenue)</option>' : ''}${optObjets(String(r.donne || '').split(':')[0])}</select></td>
          <td><input class="r_q" type="number" min="1" max="99" value="${parseInt(String(r.donne || '').split(':')[1], 10) || 1}" style="width:60px"></td>
          ${lieu === 'couture' ? `<td><input class="r_tenue" value="${esc(r.tenue || '')}" placeholder="haut:Kimono" list="r_tenues" style="width:150px"></td>` : ''}
          <td><input class="r_xp" type="number" min="0" max="1000" value="${r.xp || ''}" style="width:70px"></td>
          <td><input class="r_plan" type="checkbox" ${r.plan ? 'checked' : ''} title="Cachée tant que le joueur n'a pas reçu le plan ou la recette (commandes des habitants)"></td>
          <td><button class="danger petit r_x">×</button></td></tr>`).join('')}</table>
        <div class="barre"><button id="r_add">+ Une recette</button><button class="rose" id="r_ok">Enregistrer les recettes</button></div>
        <datalist id="r_tenues">${(D.tenues || []).map(t => `<option value="${esc(t)}">`).join('')}</datalist>
        <p class="aide">Les objets : ${D.objets.filter(o => ['ingredient', 'collection', 'graine', 'soin'].includes(o.type)).map(o => esc(o.id)).join(', ')}</p></div>`;
    const lireC = () => { for (const d of document.querySelectorAll('[data-c]')) { const c = comps[+d.dataset.c], q = s => d.querySelector(s);
      c.nom = q('.c_nom').value; c.id = q('.c_id').value.trim(); c.gain = +q('.c_gain').value || 0; c.nouveau = +q('.c_nouv').value || 0;
      c.description = q('.c_desc').value;
      for (const tr of d.querySelectorAll('tr[data-n]')) { const n = c.niveaux[+tr.dataset.n]; n.titre = tr.querySelector('.n_t').value; const x = tr.querySelector('.n_xp'); n.xp = x ? +x.value : 0; } } };
    const lireR = () => { for (const tr of document.querySelectorAll('tr[data-r]')) { const r = recettes[+tr.dataset.r], q = s => tr.querySelector(s);
      r.niveau = +q('.r_niv').value || 1; r.ingredients = q('.r_ing').value; r.donne = q('.r_don').value ? q('.r_don').value + ':' + (+q('.r_q').value || 1) : '';
      if (q('.r_tenue')) { const t = q('.r_tenue').value.trim(); if (t) r.tenue = t; else delete r.tenue; }
      const x = +q('.r_xp').value; if (x) r.xp = x; else delete r.xp;
      if (q('.r_plan').checked) r.plan = true; else delete r.plan; } };
    const tout = () => { lireC(); lireR(); };
    for (const d of document.querySelectorAll('[data-c]')) {
      const c = comps[+d.dataset.c];
      d.querySelector('.c_niv').onclick = () => { tout(); const der = c.niveaux[c.niveaux.length - 1] || {xp: 0}; c.niveaux.push({xp: Math.round((der.xp || 10) * 1.5) + 10, titre: ''}); dessiner(); };
      d.querySelector('.c_x').onclick = () => { if (!confirm('Supprimer la compétence « ' + c.nom + ' » ?')) return; tout(); comps.splice(+d.dataset.c, 1); dessiner(); };
      for (const tr of d.querySelectorAll('tr[data-n]')) { const b = tr.querySelector('.n_x'); if (b) b.onclick = () => { tout(); c.niveaux.splice(+tr.dataset.n, 1); dessiner(); }; }
    }
    $('c_add').onclick = () => { tout(); comps.push({id: 'nouvelle', nom: 'Nouvelle compétence', description: '', icone: 2, gain: 5, nouveau: 0,
      niveaux: [{xp: 0, titre: 'Débutant'}, {xp: 30, titre: 'Apprenti'}, {xp: 80, titre: 'Habile'}]}); dessiner(); };
    $('c_ok').onclick = async () => { lireC(); const r = await appel('competences', {competences: comps});
      if (r.erreur) { dire(r.erreur, false); return; } dire('Compétences enregistrées !', true); await charger(); };
    for (const b of document.querySelectorAll('[data-l]')) b.onclick = () => { tout(); lieu = b.dataset.l; dessiner(); };
    for (const tr of document.querySelectorAll('tr[data-r]')) tr.querySelector('.r_x').onclick = () => { tout(); recettes.splice(+tr.dataset.r, 1); dessiner(); };
    $('r_add').onclick = () => { tout(); const der = Math.max(1, ...recettes.filter(r => (r.lieu || 'cuisine') === lieu).map(r => r.niveau || 1));
      recettes.push(Object.assign({ingredients: '', donne: lieu === 'couture' ? 'noeud-tendresse:1' : (lieu === 'etabli' ? 'bulle' : ((D.objets.find(o => o.type === 'plat') || {}).id || '')) + ':1', niveau: der}, lieu !== 'cuisine' ? {lieu} : {})); dessiner(); };
    $('r_ok').onclick = async () => { lireR(); const r = await appel('recettes', {recettes});
      if (r.erreur) { dire(r.erreur, false); return; } dire('Recettes enregistrées !', true); await charger(); };
  };
  dessiner();
});

/* ---------- les collections ---------- */
page('collections', ['collections.json'], async () => {
  const co = copie(D.collections || {});
  const cats = co.categories || [], tr = co.trouvailles || [];
  let catVue = (cats[0] || {}).id || '';
  const dessiner = () => {
    const liste = tr.map((t, i) => ({t, i})).filter(({t}) => t.categorie === catVue);
    const libres = D.objets.filter(o => o.type === 'collection' && !tr.some(t => t.id === o.id));
    $('page').innerHTML = `<div class="boite"><h2>Les collections</h2>
      <p class="aide">Chaque jour, quelques points brillants apparaissent sur les cartes du monde (pas dans les maisons). En les fouillant,
        le joueur trouve une trouvaille selon le <b>milieu</b> de la carte (son icône sur la Carte du monde), le <b>moment</b> (jour, nuit),
        les <b>saisons</b> et la <b>rareté</b> (1 commun, 5 légendaire). Une collection complète donne sa récompense. Les trouvailles sont des objets
        de sorte « Collection » (elles vont dans la poche Trésors du sac, se vendent et servent à l'établi).</p>
      <div class="rang">${champ('Points brillants par carte et par jour', co.parCarte == null ? 3 : co.parCarte, 'co_n', 'number', 'min="0" max="8"')}</div>
      <h3>Les collections</h3>
      <div class="competences">${cats.map((c, i) => `<div class="carte-comp" data-k="${i}">
        <div class="rang"><div><label>Nom</label><input class="k_nom" value="${esc(c.nom)}"></div><div><label>Identifiant</label><input class="k_id" value="${esc(c.id)}"></div>
          <div><label>Couleur des points</label><input class="k_coul" type="color" value="${esc(c.couleur || '#ffe27a')}"></div></div>
        <label>Description</label><input class="k_desc" value="${esc(c.description || '')}">
        <div class="rang"><div><label>Récompense : pièces</label><input class="k_arg" type="number" min="0" value="${(c.recompense || {}).argent || 0}"></div>
          <div><label>Récompense : objet</label><select class="k_obj"><option value="">(aucun)</option>${optObjets((c.recompense || {}).objet || '')}</select></div></div>
        <div class="barre"><button class="petit k_voir${c.id === catVue ? ' actif' : ''}">Ses trouvailles (${tr.filter(t => t.categorie === c.id).length})</button><button class="petit danger k_x">Supprimer</button></div></div>`).join('')}</div>
      <div class="barre"><button id="k_add">+ Une collection</button></div>
      <h3>Les trouvailles de « ${esc((cats.find(c => c.id === catVue) || {}).nom || '')} »</h3>
      <table class="tableau"><tr><th>Objet</th><th>Milieux</th><th>Moment</th><th>Saisons</th><th>Rareté</th><th></th></tr>
      ${liste.map(({t, i}) => { const o = D.objets.find(x => x.id === t.id) || {}; return `<tr data-t="${i}"><td><b>${esc(o.nom || t.id)}</b><div class="petit-texte">${esc(t.id)}</div></td>
        <td>${Object.entries(MILIEUX_NOMS).map(([m, n]) => `<label class="case mini"><input type="checkbox" class="t_m" value="${m}"${(t.milieux || []).includes(m) ? ' checked' : ''}>${esc(n)}</label>`).join('')}</td>
        <td><select class="t_mom">${[['tout', 'jour et nuit'], ['jour', 'le jour'], ['nuit', 'la nuit']].map(([k, n]) => `<option value="${k}"${(t.moment || 'tout') === k ? ' selected' : ''}>${n}</option>`).join('')}</select></td>
        <td>${SAISONS4.map(([k, n]) => `<label class="case mini"><input type="checkbox" class="t_s" value="${k}"${(t.saisons || []).includes(k) ? ' checked' : ''}>${n}</label>`).join('')}</td>
        <td><select class="t_r">${[1, 2, 3, 4, 5].map(k => `<option value="${k}"${(t.rarete || 1) === k ? ' selected' : ''}>${'★'.repeat(k)}</option>`).join('')}</select></td>
        <td><button class="petit danger t_x">×</button></td></tr>`; }).join('')}</table>
      <div class="barre">${libres.length ? `<select id="t_obj">${libres.map(o => `<option value="${esc(o.id)}">${esc(o.nom)}</option>`).join('')}</select><button id="t_add">+ Ajouter cet objet</button>` : ''}
        <button id="t_neuf">+ Créer une nouvelle trouvaille…</button></div>
      <div class="barre"><button class="rose" id="co_ok">Enregistrer les collections</button></div></div>`;
    const lire = () => {
      for (const d of document.querySelectorAll('[data-k]')) { const c = cats[+d.dataset.k], q = s => d.querySelector(s);
        const ancien = c.id; c.nom = q('.k_nom').value; c.id = q('.k_id').value.trim(); c.couleur = q('.k_coul').value; 
        c.description = q('.k_desc').value; c.recompense = {argent: +q('.k_arg').value || 0}; if (q('.k_obj').value) c.recompense.objet = q('.k_obj').value;
        if (ancien !== c.id) { for (const t of tr) if (t.categorie === ancien) t.categorie = c.id; if (catVue === ancien) catVue = c.id; } }
      for (const row of document.querySelectorAll('tr[data-t]')) { const t = tr[+row.dataset.t], q = s => row.querySelector(s);
        t.milieux = [...row.querySelectorAll('.t_m:checked')].map(x => x.value); t.moment = q('.t_mom').value;
        t.saisons = [...row.querySelectorAll('.t_s:checked')].map(x => x.value); t.rarete = +q('.t_r').value; }
    };
    for (const d of document.querySelectorAll('[data-k]')) {
      const c = cats[+d.dataset.k];
      d.querySelector('.k_voir').onclick = () => { lire(); catVue = c.id; dessiner(); };
      d.querySelector('.k_x').onclick = () => { if (!confirm('Supprimer la collection « ' + c.nom + ' » et la liste de ses trouvailles ? (Les objets restent.)')) return;
        lire(); for (let k = tr.length - 1; k >= 0; k--) if (tr[k].categorie === c.id) tr.splice(k, 1); cats.splice(+d.dataset.k, 1); catVue = (cats[0] || {}).id || ''; dessiner(); };
    }
    $('k_add').onclick = () => { lire(); const id = 'collection-' + (cats.length + 1); cats.push({id, nom: 'Nouvelle collection', couleur: '#ffe27a', icone: 2, description: '', recompense: {argent: 10000}}); catVue = id; dessiner(); };
    for (const row of document.querySelectorAll('tr[data-t]')) row.querySelector('.t_x').onclick = () => { lire(); tr.splice(+row.dataset.t, 1); dessiner(); };
    if ($('t_add')) $('t_add').onclick = () => { lire(); tr.push({id: val('t_obj'), categorie: catVue, milieux: ['foret'], moment: 'tout', rarete: 1}); dessiner(); };
    $('t_neuf').onclick = () => {
      const f = fenetre(`<h2>Nouvelle trouvaille</h2>
        ${champ('Nom', '', 'tn_nom')}${champ('Identifiant', '', 'tn_id')}
        <label>Description</label><textarea id="tn_desc"></textarea>
        <div class="rang">${champ('Prix de vente', 200, 'tn_prix', 'number')}</div>
        <div class="barre"><button class="rose" id="tn_ok">Créer</button><button id="tn_x">Annuler</button></div>`);
      $('tn_nom').oninput = e => { if (!$('tn_id').dataset.touche) $('tn_id').value = versId(e.target.value); };
      $('tn_id').oninput = e => { e.target.dataset.touche = 1; };
      $('tn_x').onclick = () => f.fermer();
      $('tn_ok').onclick = async () => {
        const o = {id: val('tn_id'), nom: val('tn_nom'), type: 'collection', prix: num('tn_prix', 0), description: val('tn_desc')};
        const r = await appel('objet', {objet: o});
        if (r.erreur) { dire(r.erreur, false); return; }
        lire(); await charger(); tr.push({id: o.id, categorie: catVue, milieux: ['foret'], moment: 'tout', rarete: 1}); f.fermer(); dessiner();
        dire('Objet créé : règle où on le trouve, puis enregistre les collections.', true);
      };
    };
    $('co_ok').onclick = async () => {
      lire();
      const r = await appel('collections', {parCarte: num('co_n', 3), categories: cats, trouvailles: tr});
      if (r.erreur) { dire(r.erreur, false); return; }
      dire('Collections enregistrées !', true); await charger();
    };
  };
  dessiner();
});

PAGES.recettes = async () => { onglet('competences'); };          // l'ancien onglet « Cuisine et établi »
})();
