/* fiches.js : les pages de l'atelier d'Animone 2D, pour le contenu 3D (demande de steve, 2026-12-17 : « les menus sont bien les mêmes
   qu'Animone 2D mais pas le contenu des pages »). Elles remplacent les formulaires automatiques de donnees.js.
   Ici : les pièces communes (D2 : tout le contenu dans D, champs, « liste à gauche, fiche à droite », pages de réglages), puis les pages
   Animones, Attaques, Types, Objets, Départ et règles, Boutiques, Minage, Progression, Ligue du Duel.
   Les autres : fiches_aventure.js, fiches_village.js, fiches_duel.js, fiches_vivant.js. Le serveur : fiches.py (atelier/fiches/<quoi>). */
'use strict';
const D2 = (() => {
  const D = {}, P2 = {};
  let sale = false;          // des changements pas enregistrés (D2.change)
  /* Ctrl+S et le bouton du haut : le bouton « Enregistrer » de la page */
  function enregistrerPage() {
    const b = [...document.querySelectorAll('#page.p2 button.rose[id$=_ok]')].filter(x => x.offsetParent && !x.disabled);
    if (b.length === 1) b[0].click(); else dire('Cette page a plusieurs parties : clique sur « Enregistrer » de celle que tu as changée.', false);
  }
  const val = i => { const e = $(i); return e ? e.value : ''; };
  const num = (i, d) => { const v = parseFloat(val(i)); return isNaN(v) ? (d || 0) : v; };
  const coche = i => { const e = $(i); return !!(e && e.checked); };
  const idValide = s => /^[a-z0-9][a-z0-9-]{1,30}$/.test(s);
  /* un enregistrement : les erreurs reviennent dans {erreur}, comme dans l'atelier d'Animone 2D */
  async function appel(url, corps) {
    const quoi = url.replace('/api/atelier/', '');
    try { const r = await api('atelier/fiches/' + quoi, corps); if (quoi !== 'tout' && !(corps && corps.action === 'lire')) { D2.change = false; D2.ecrit = true; } return r; }
    catch (e) { return {erreur: e.message}; }
  }
  async function charger() {
    const r = await appel('tout');
    if (r.erreur) throw new Error(r.erreur);
    for (const k in D) delete D[k];
    Object.assign(D, r);
    if (D2.ecrit) { D2.ecrit = false; if (typeof TOUT !== 'undefined') TOUT = null; chargerIndex().catch(() => {}); }      // les autres pages (listes, Équilibre…)
  }
  function fenetre(html, grande) {
    const v = document.createElement('div'); v.className = 'voile p2';
    v.innerHTML = '<div class="fenetre' + (grande ? ' grande' : '') + '">' + html + '</div>';
    document.body.appendChild(v); v.fermer = () => v.remove();
    v.addEventListener('mousedown', e => { if (e.target === v) v.fermer(); });
    return v;
  }
  /* enregistre une page : fichiers = ceux que montre le bouton « Versions » */
  function page(nom, fichiers, f) {
    P2[nom] = f;
    PAGES[nom] = async z => {
      z.innerHTML = '<p class="aide">Chargement…</p>';
      await charger();
      if (!z.isConnected) return;
      D2.change = false; D2.fiche = decodeURIComponent(location.hash.slice(1).split('/')[1] || '') || null;
      $('page').className = 'p2'; await f();
      const b = $('page_outils'); b.innerHTML = '';
      for (const c of fichiers) b.append(el('button', {class: 'b gris petit', onclick: () => fenetreVersions(c, () => onglet(nom))}, '🕘 Versions de ' + c), ' ',
        el('button', {class: 'b gris petit', title: 'Le fichier entier, en formulaire : pour ce que cette page ne montre pas', onclick: () => {
          PAGES._fichier = zz => pageFichier(zz, {titre: c, fichier: c}); onglet('_fichier'); }}, 'Tout le fichier'), ' ');
    };
  }
  /* des changements pas enregistrés ? (les filtres et les choix de ce qu'on regarde ne comptent pas) */
  document.addEventListener('input', noter); document.addEventListener('change', noter);
  function noter(e) { const t = e.target; if (t.closest && t.closest('#page.p2') && !t.closest('[data-vue]') && !['pr_f', 'lf_filtre', 'd_ext', 'd_esp', 'vv_lgz', 't_obj'].includes(t.id) && !/^n_/.test(t.id + t.className)) D2.change = true; }

  const champ = (l, v, id, t, extra) => `<div><label for="${id}">${l}</label><input id="${id}" type="${t || 'text'}" value="${esc(v)}" ${extra || ''}></div>`;
  const optTypes = v => D.types.map(t => `<option value="${t.id}"${v === t.id ? ' selected' : ''}>${esc(t.nom)}</option>`).join('');
  const pastilleType = id => { const t = D.types.find(x => x.id === id); return `<span class="pastille" style="background:${t ? t.couleur : '#ccc'}">${esc(t ? t.nom : id)}</span>`; };
  const nomObjet = id => (D.objets.find(o => o.id === id) || {}).nom || id;
  const nomCreature = id => (D.creatures.find(c => c.id === id) || {}).nom || id;
  const imageAnimone = id => `/animones2d/${encodeURIComponent(id)}.png`;

  /* Une page « liste à gauche, fiche à droite ». */
  function listeFiche(o) {
    $('page').innerHTML = `<div class="deux"><div class="liste">
        <button class="rose" style="width:100%;margin-bottom:8px" id="lf_nouveau">+ ${esc(o.nouveauTexte || 'Nouveau')}</button>
        <input type="search" id="lf_filtre" placeholder="Chercher…" style="margin-bottom:8px">
        <div id="lf_liste"></div></div><div class="fiche" id="lf_fiche"><p class="aide">${esc(o.vide || 'Choisis un élément à gauche, ou crée-en un nouveau.')}</p></div></div>`;
    let sel = null, cle = null;
    const dessinerListe = () => {
      const t = val('lf_filtre').toLowerCase().trim();
      $('lf_liste').innerHTML = o.elements().map((e, i) => t && !(e.nom + ' ' + e.id + ' ' + (o.cherche ? o.cherche(e) : '')).toLowerCase().includes(t) ? '' :
        `<div class="item${cle != null && cle === e.id ? ' sel' : ''}" data-i="${i}">${o.item(e)}</div>`).join('');
      for (const d of $('lf_liste').querySelectorAll('.item')) d.onclick = () => { if (quitterFiche()) choisir(o.elements()[+d.dataset.i]); };
    };
    const quitterFiche = () => !D2.change || confirm('Cette fiche a changé sans être enregistrée. La quitter quand même ?');
    const choisir = e => { sel = copie(e); cle = e.id || null; D2.change = false; dessinerListe(); montrer(); if (cle) history.replaceState(null, '', '#' + ongletCourant + '/' + cle); };
    const montrer = () => {
      $('lf_fiche').innerHTML = o.fiche(sel) + `<div class="barre"><button class="rose" id="lf_ok">Enregistrer</button>
        ${o.supprimer ? '<button class="danger" id="lf_suppr">Supprimer</button>' : ''}</div>`;
      if (o.apres) o.apres(sel);
      $('lf_ok').onclick = async () => {
        $('lf_ok').disabled = true;
        const r = await o.enregistrer(sel);
        if ($('lf_ok')) $('lf_ok').disabled = false;
        if (!r || r.erreur) { if (r) dire(r.erreur, false); return; }
        dire('Enregistré ! Le jeu le prendra à son prochain lancement.', true);
        await charger();
        const id = r.id || sel.id, e = o.elements().find(x => x.id === id);
        if (e) choisir(e); else dessinerListe();
      };
      if ($('lf_suppr')) $('lf_suppr').onclick = async () => {
        if (!cle) { sel = null; D2.change = false; $('lf_fiche').innerHTML = ''; return; }
        if (!confirm('Supprimer « ' + (sel.nom || sel.id) + ' » ?')) return;
        const r = await o.supprimer(sel);
        if (r.erreur) { dire(r.erreur, false); return; }
        dire('Supprimé (le bouton « Versions » permet de revenir en arrière).', true); sel = null; cle = null; await charger(); dessinerListe();
        $('lf_fiche').innerHTML = '';
      };
    };
    $('lf_filtre').oninput = dessinerListe;
    $('lf_nouveau').onclick = () => { if (!quitterFiche()) return; sel = o.nouveau(); cle = null; D2.change = false; dessinerListe(); montrer(); };
    const e = D2.fiche && o.elements().find(x => x.id === D2.fiche);          // venu de la recherche (Ctrl+K) : on ouvre sa fiche
    if (e) { choisir(e); const s = $('lf_liste').querySelector('.sel'); if (s) s.scrollIntoView({block: 'center'}); } else dessinerListe();
    return {rafraichir: dessinerListe, choisir};
  }

  /* ---------------------------------------------------------------- les pages de réglages : chaque page décrit ses champs */
  const lirePar = (o, chemin) => chemin.split('.').reduce((a, k) => (a == null ? undefined : a[k]), o);
  const ecrirePar = (o, chemin, v) => { const k = chemin.split('.'); let a = o; for (const x of k.slice(0, -1)) { if (a[x] == null || typeof a[x] !== 'object') a[x] = {}; a = a[x]; } a[k[k.length - 1]] = v; };
  const optObjetsRg = v => `<option value="">(aucun)</option>` + (D.objets || []).map(o => `<option value="${esc(o.id)}"${o.id === v ? ' selected' : ''}>${esc(o.nom)}</option>`).join('');
  const optCartesR = v => `<option value="">(aucune)</option>` + (D.cartes || []).map(k => `<option value="${esc(k.id)}"${k.id === v ? ' selected' : ''}>${esc(k.nom || k.id)}</option>`).join('');
  const optEspR = v => `<option value="">(aucun)</option>` + (D.creatures || []).map(c => `<option value="${esc(c.id)}"${c.id === v ? ' selected' : ''}>${esc(c.nom)}</option>`).join('');

  /* un champ : {cle, nom, type, aide, min, max, choix} ; type : texte, long, nombre, case, couleur, objet, carte, espece, choix,
     mots (une liste « a, b, c »), jours (de la semaine, 0 = lundi), cartes (cases à cocher), lignes (un tableau d'objets : colonnes = champs) */
  function rgChamp(ch, v, id) {
    const aide = ch.aide ? `<p class="aide">${ch.aide}</p>` : '';
    const lab = `<label for="${id}">${esc(ch.nom)}</label>`;
    switch (ch.type) {
      case 'case': return `<div><label class="case"><input type="checkbox" id="${id}"${v ? ' checked' : ''}> ${esc(ch.nom)}</label>${aide}</div>`;
      case 'nombre': return `<div>${lab}<input id="${id}" type="number" value="${esc(v == null ? '' : v)}"${ch.min != null ? ` min="${ch.min}"` : ''}${ch.max != null ? ` max="${ch.max}"` : ''} step="any">${aide}</div>`;
      case 'couleur': return `<div>${lab}<input id="${id}" type="color" value="${esc(v || '#ffd86b')}">${aide}</div>`;
      case 'long': return `<div style="grid-column:1/-1;min-width:0;overflow-x:auto">${lab}<textarea id="${id}" rows="${ch.lignes || 3}">${esc(v || '')}</textarea>${aide}</div>`;
      case 'objet': return `<div>${lab}<select id="${id}">${optObjetsRg(v)}</select>${aide}</div>`;
      case 'carte': return `<div>${lab}<select id="${id}">${optCartesR(v)}</select>${aide}</div>`;
      case 'espece': return `<div>${lab}<select id="${id}">${optEspR(v)}</select>${aide}</div>`;
      case 'choix': return `<div>${lab}<select id="${id}">${ch.choix.map(([k, n]) => `<option value="${esc(k)}"${String(k) === String(v) ? ' selected' : ''}>${esc(n)}</option>`).join('')}</select>${aide}</div>`;
      case 'mots': return `<div style="grid-column:1/-1;min-width:0;overflow-x:auto">${lab}<input id="${id}" value="${esc(Array.isArray(v) ? v.join(', ') : (v || ''))}">${aide}</div>`;
      case 'jours': return `<div style="grid-column:1/-1;min-width:0;overflow-x:auto">${lab}<div class="ligne" style="flex-wrap:wrap">${['lundi', 'mardi', 'mercredi', 'jeudi', 'vendredi', 'samedi', 'dimanche'].map((n, i) =>
        `<label class="case" style="margin-right:10px"><input type="checkbox" class="${id}" value="${i}"${(v || []).includes(i) ? ' checked' : ''}> ${n}</label>`).join('')}</div>${aide}</div>`;
      case 'cartes': return `<div style="grid-column:1/-1;min-width:0;overflow-x:auto">${lab}<div class="ligne" style="flex-wrap:wrap;max-height:160px;overflow:auto">${(D.cartes || []).filter(k => !k.interieur).map(k =>
        `<label class="case" style="margin-right:10px"><input type="checkbox" class="${id}" value="${esc(k.id)}"${(v || []).includes(k.id) ? ' checked' : ''}> ${esc(k.nom || k.id)}</label>`).join('')}</div>${aide}</div>`;
      case 'lignes': {
        const L = Array.isArray(v) ? v : [];
        return `<div style="grid-column:1/-1;min-width:0;overflow-x:auto"><h3>${esc(ch.nom)}</h3>${aide}<table class="tableau reglages" id="${id}"><tr>${ch.colonnes.map(c => `<th>${esc(c.nom)}</th>`).join('')}<th></th></tr>
          ${L.map((l, i) => `<tr>${ch.colonnes.map((c, k) => `<td>${rgChamp(Object.assign({}, c, {nom: '', aide: ''}), lirePar(l, c.cle), `${id}_${i}_${k}`)}</td>`).join('')}
            <td><button class="petit danger" data-rgsuppr="${id}:${i}">✕</button></td></tr>`).join('')}</table>
          <button class="petit" data-rgplus="${id}">+ une ligne</button></div>`;
      }
      default: return `<div>${lab}<input id="${id}" value="${esc(v == null ? '' : v)}">${aide}</div>`;
    }
  }
  function rgLire(ch, id, ancien) {
    const e = $(id);
    switch (ch.type) {
      case 'case': return coche(id);
      case 'nombre': { const x = parseFloat(val(id)); return isNaN(x) ? ancien : x; }
      case 'mots': { const l = val(id).split(',').map(s => s.trim()).filter(Boolean); return typeof ancien === 'string' ? l.join(', ') : l; }
      case 'jours': return [...document.querySelectorAll('.' + id + ':checked')].map(x => +x.value);
      case 'cartes': { const l = [...document.querySelectorAll('.' + id + ':checked')].map(x => x.value), a = Array.isArray(ancien) ? ancien : [];
          return a.filter(x => l.includes(x)).concat(l.filter(x => !a.includes(x))); }          // l'ordre compte (le marchand ambulant change de ville chaque jour)
      case 'lignes': return (Array.isArray(ancien) ? ancien : []).map((l, i) => { const o = copie(l || {}); ch.colonnes.forEach((c, k) => ecrirePar(o, c.cle, rgLire(c, `${id}_${i}_${k}`, lirePar(l, c.cle)))); return o; });
      default: return e ? e.value : ancien;
    }
  }
  /* une page : {titre, fichier, cle (dans D), aide, sections: [{titre, aide, champs: [...]}], defaut: {...}, apres(c, donnees)} */
  function pageReglages(P) {
    return async () => {
      let d = copie(D[P.cle] || P.defaut || {});
      const dessiner = () => {
        let n = 0; const ids = [];
        $('page').innerHTML = `<h1>${esc(P.titre)}</h1>${P.aide ? `<p class="aide">${P.aide}</p>` : ''}
          ${P.sections.map(s => `<div class="boite"><h2>${esc(s.titre)}</h2>${s.aide ? `<p class="aide">${s.aide}</p>` : ''}<div class="rang" style="flex-wrap:wrap">
            ${s.champs.map(ch => { const id = 'rg' + (n++); ids.push([ch, id]); return rgChamp(ch, lirePar(d, ch.cle), id); }).join('')}</div></div>`).join('')}
          <div class="barre"><button class="rose" id="rg_ok">Enregistrer</button>${P.exemple ? '<button class="petit" id="rg_ex">Remettre les réglages de départ</button>' : ''}</div><div id="rg_plus"></div>`;
        const lire = () => { for (const [ch, id] of ids) ecrirePar(d, ch.cle, rgLire(ch, id, lirePar(d, ch.cle))); };
        for (const b of document.querySelectorAll('[data-rgplus]')) b.onclick = () => { lire(); const [ch] = ids.find(([, id]) => id === b.dataset.rgplus);
          const L = lirePar(d, ch.cle) || []; L.push(copie(ch.nouvelle || {})); ecrirePar(d, ch.cle, L); dessiner(); };
        for (const b of document.querySelectorAll('[data-rgsuppr]')) b.onclick = () => { lire(); const [id, i] = b.dataset.rgsuppr.split(':'); const [ch] = ids.find(([, x]) => x === id);
          lirePar(d, ch.cle).splice(+i, 1); dessiner(); };
        $('rg_ok').onclick = async () => {
          lire();
          const r = await appel('reglages', {fichier: P.fichier, donnees: d});
          if (r.erreur) { dire(r.erreur, false); return; }
          dire('Enregistré ! Le jeu le prendra à son prochain lancement.', true); await charger(); d = copie(D[P.cle] || d); dessiner();
        };
        if (P.exemple) $('rg_ex').onclick = () => { if (confirm('Remettre les réglages de départ de cette page ? (il faudra encore Enregistrer)')) { d = copie(P.exemple); dessiner(); } };
        if (P.apres) P.apres($('rg_plus'), d);
      };
      dessiner();
    };
  }
  return {D, PAGES: P2, page, val, num, coche, idValide, appel, charger, fenetre, champ, optTypes, pastilleType, nomObjet, nomCreature, imageAnimone, listeFiche, pageReglages,
    ecrit: false, fiche: null, enregistrerPage,
    get change() { return sale; }, set change(v) { sale = v; majEtat(); }};
})();

(() => {
const {D, page, val, num, coche, idValide, appel, charger, champ, optTypes, pastilleType, imageAnimone, listeFiche, pageReglages} = D2;

/* ======================================================= Animones */
page('animones', ['animones/liste.json'], async () => {
  listeFiche({
    nouveauTexte: 'Nouvel Animone',
    elements: () => D.creatures,
    cherche: c => 'n° ' + c.numero + ' ' + (c.types || []).join(' '),
    item: c => `<img loading="lazy" src="${imageAnimone(c.id)}" alt="" onerror="this.style.opacity=.2">
      <div><div>${esc(c.nom)}</div><div class="n">n° ${esc(c.numero)} · ${(c.types || []).map(pastilleType).join(' ')}</div></div>`,
    nouveau: () => ({numero: Math.max(0, ...D.creatures.map(c => +c.numero || 0)) + 1, id: '', nom: '', types: [D.types[0] ? D.types[0].id : ''], description: '',
      stats: {pv: 45, atq: 45, def: 45, vit: 45}, attaques: [{niveau: 1, id: (D.attaques[0] || {}).id}], capture: 120, xp: 60, echelle: 1}),
    fiche: sel => {
      const st = sel.stats || {}, ev = sel.evolution || {};
      const barre = (k, n) => `<div><label>${n}</label><div class="stat"><input type="range" min="5" max="150" value="${+st[k] || 45}" id="s_${k}"><b id="v_${k}">${+st[k] || 45}</b></div></div>`;
      const avant = D.creatures.filter(c => (c.evolution || {}).vers === sel.id);
      return `<div class="apercu">
        ${sel.id ? `<img src="${imageAnimone(sel.id)}" onerror="this.removeAttribute('src')" alt="">` : ''}
        <div style="flex:1;min-width:200px">
          ${champ('Nom affiché', sel.nom || '', 'f_nom')}
          ${champ('Identifiant (minuscules, sans accent)', sel.id || '', 'f_id', 'text', sel.id ? 'readonly' : '')}
          ${sel.id ? `<div class="aide">Squelette : <b>${esc(sel.squelette || '?')}</b>${avant.length ? ' · évolution de ' + avant.map(c => `<a href="#animones/${c.id}">${esc(c.nom)}</a>`).join(', ') : ''}.
            Ses formes, ses couleurs et ses textures : <a href="/admin#modeles">Modèle 3D</a>. Un modèle fait par une autre IA : <a href="/admin#studio">Studio IA</a>. <button class="petit" id="f_versions">🕘 Versions de sa fiche</button></div>`
          : `<label>Son modèle 3D, pour commencer, est une copie de</label><select id="f_depuis">${D.creatures.map(c => `<option value="${c.id}">${esc(c.nom)}</option>`).join('')}</select>`}
        </div></div>
        <div class="rang">
          ${champ("Numéro dans l'Animopédia", sel.numero || 1, 'f_num', 'number')}
          <div><label>Type principal</label><select id="f_t1">${optTypes((sel.types || [])[0])}</select></div>
          <div><label>Deuxième type</label><select id="f_t2"><option value="">aucun</option>${optTypes((sel.types || [])[1])}</select></div>
          ${champ('Taille dans le jeu (1 = environ 1 m)', sel.echelle || 1, 'f_echelle', 'number', 'step="0.05" min="0.1" max="5"')}
        </div>
        <label>Description</label><textarea id="f_desc">${esc(sel.description || '')}</textarea>
        <div class="rang">${barre('pv', 'Points de vie')}${barre('atq', 'Attaque')}${barre('def', 'Défense')}${barre('vit', 'Vitesse')}</div>
        <div class="aide" id="tot"></div>
        <h3>Attaques apprises</h3><div id="atts"></div>
        <button class="petit" id="f_plusatt">+ une attaque</button>
        <h3>Évolution</h3>
        <div class="rang">
          <div><label>Évolue en</label><select id="f_evo"><option value="">aucune évolution</option>${
            D.creatures.filter(c => c.id !== sel.id).map(c => `<option value="${c.id}"${ev.vers === c.id ? ' selected' : ''}>${esc(c.nom)}</option>`).join('')}</select></div>
          <div><label>Comment ?</label><select id="f_evomode">
            <option value="niveau"${!ev.objet && !ev.amitie ? ' selected' : ''}>à un niveau</option>
            <option value="objet"${ev.objet ? ' selected' : ''}>avec un objet</option>
            <option value="amitie"${ev.amitie ? ' selected' : ''}>quand il t'aime beaucoup</option></select></div>
          <div id="f_evoniv_b">${champ('au niveau', ev.niveau || 16, 'f_evoniv', 'number')}</div>
          <div id="f_evoobj_b"><label>avec l'objet</label><select id="f_evoobj">${D.objets.map(o => `<option value="${o.id}"${ev.objet === o.id ? ' selected' : ''}>${esc(o.nom)}</option>`).join('')}</select></div>
        </div>
        <p class="aide">Plusieurs évolutions selon l'heure, la météo, un objet… : page « Monde vivant » → Évolutions à embranchements.</p>
        <h3>En combat et sur la carte</h3>
        <div class="rang">
          ${champ('Facilité à apprivoiser (1 à 255)', sel.capture || 120, 'f_capture', 'number')}
          <div><label>Talent</label><select id="f_talent">${Object.entries(D.talents).map(([k, n]) => `<option value="${k}"${(sel.talent || '') === k ? ' selected' : ''}>${esc(n)}</option>`).join('')}</select></div>
          ${champ('Expérience donnée', sel.xp || 60, 'f_xp', 'number')}
          <div><label>Il nage (on surfe sur son dos)</label><select id="f_nage"><option value="">s'il est de type Onde</option>
            <option value="oui"${sel.nage === true ? ' selected' : ''}>oui</option><option value="non"${sel.nage === false ? ' selected' : ''}>non</option></select></div></div>
        <label class="case"><input type="checkbox" id="f_monture"${sel.monture ? ' checked' : ''}> on peut monter sur son dos (plus rapide)</label>
        ${champ('Créé par (prénom de l\'enfant qui l\'a dessiné, facultatif)', sel.createur || '', 'f_createur')}`;
    },
    apres: sel => {
      const total = () => {
        $('tot').textContent = 'Total ' + ['pv', 'atq', 'def', 'vit'].reduce((a, k) => a + num('s_' + k), 0) + ' : autour de 180 pour un Animone de départ, 260 pour une évolution, 300 pour un très rare.';
      };
      for (const k of ['pv', 'atq', 'def', 'vit']) $('s_' + k).oninput = () => { $('v_' + k).textContent = val('s_' + k); total(); };
      total();
      if ($('f_versions')) $('f_versions').onclick = () => fenetreVersions('animones/' + sel.id + '.json', () => onglet('animones'));
      if (!sel.id) $('f_nom').oninput = () => { $('f_id').value = versId(val('f_nom')); };
      const atts = () => {
        $('atts').innerHTML = (sel.attaques || []).map((a, i) => `<div class="ligne">niv.
          <input type="number" min="1" max="100" value="${+a.niveau || 1}" data-i="${i}" class="a_niv">
          <select data-i="${i}" class="a_id" style="flex:1">${D.attaques.map(x => `<option value="${x.id}"${x.id === a.id ? ' selected' : ''}>${esc(x.nom)} (${esc(x.type)}, ${x.puissance})</option>`).join('')}</select>
          <button class="petit" data-i="${i}">×</button></div>`).join('');
        for (const e of $('atts').querySelectorAll('.a_niv')) e.onchange = () => { sel.attaques[+e.dataset.i].niveau = +e.value; };
        for (const e of $('atts').querySelectorAll('.a_id')) e.onchange = () => { sel.attaques[+e.dataset.i].id = e.value; };
        for (const e of $('atts').querySelectorAll('button')) e.onclick = () => { sel.attaques.splice(+e.dataset.i, 1); D2.change = true; atts(); };
      };
      atts();
      $('f_plusatt').onclick = () => { const l = sel.attaques = sel.attaques || []; l.push({niveau: l.length ? Math.min(100, l[l.length - 1].niveau + 4) : 1, id: (D.attaques[0] || {}).id}); D2.change = true; atts(); };
      const evo = () => { const m = val('f_evomode'); $('f_evoniv_b').style.display = m === 'niveau' ? '' : 'none'; $('f_evoobj_b').style.display = m === 'objet' ? '' : 'none'; };
      $('f_evomode').onchange = evo; evo();
    },
    enregistrer: async sel => {
      const a = {numero: num('f_num', 1), id: val('f_id').trim().toLowerCase(), nom: val('f_nom'), types: [...new Set([val('f_t1'), val('f_t2')].filter(Boolean))], description: val('f_desc'),
                 stats: {pv: num('s_pv'), atq: num('s_atq'), def: num('s_def'), vit: num('s_vit')}, echelle: num('f_echelle', 1),
                 attaques: sel.attaques, capture: num('f_capture', 120), xp: num('f_xp', 60), talent: val('f_talent'), monture: coche('f_monture'), createur: val('f_createur').trim()};
      if (!sel.id && D.creatures.some(c => c.id === a.id)) return {erreur: 'L\'identifiant « ' + a.id + ' » est déjà pris.'};
      if (!sel.id) a.depuis = val('f_depuis');
      if (val('f_nage')) a.nage = val('f_nage') === 'oui';
      if (val('f_evo')) {
        const m = val('f_evomode');
        a.evolution = m === 'objet' ? {objet: val('f_evoobj'), vers: val('f_evo')} : m === 'amitie' ? {amitie: true, vers: val('f_evo')} : {niveau: num('f_evoniv', 16), vers: val('f_evo')};
      }
      const r = await appel('animone', {animone: a});
      return r.erreur ? r : {id: a.id};
    },
    supprimer: sel => appel('supprimer', {quoi: 'animone', id: sel.id}),
  });
});

/* ======================================================= Attaques */
const EFFETS = {'': 'aucun', 'atq-': "baisse l'attaque adverse", 'def-': 'baisse la défense adverse', 'vit-': "ralentit l'adversaire",
  'atq+': 'augmente mon attaque', 'def+': 'augmente ma défense', 'vit+': 'me rend plus rapide', 'soin': 'me soigne de la moitié', 'draine': 'me rend la moitié des dégâts',
  'poison': 'empoisonne', 'sommeil': 'endort', 'para': 'paralyse', 'brulure': 'brûle', 'gel': 'gèle', 'confusion': 'rend confus'};
page('attaques', ['attaques.json'], async () => {
  listeFiche({
    nouveauTexte: 'Nouvelle attaque',
    elements: () => D.attaques,
    cherche: a => a.type + ' ' + (EFFETS[a.effet] || ''),
    item: a => `<div><div>${esc(a.nom)}</div><div class="n">${pastilleType(a.type)} puissance ${esc(a.puissance)}${a.effet ? ' · ' + esc(EFFETS[a.effet] || a.effet) : ''}</div></div>`,
    nouveau: () => ({id: '', nom: '', type: D.types[0] ? D.types[0].id : '', puissance: 40, precision: 100, effet: '', description: ''}),
    fiche: sel => { const qui = sel.id ? D.creatures.filter(c => (c.attaques || []).some(a => a.id === sel.id)) : [];
      return `${champ('Nom affiché', sel.nom || '', 'f_nom')}
      ${champ('Identifiant (minuscules, sans accent)', sel.id || '', 'f_id', 'text', sel.id ? 'readonly' : '')}
      <div class="rang">
        <div><label>Type</label><select id="f_type">${optTypes(sel.type)}</select></div>
        ${champ('Puissance (0 = pas de dégâts)', sel.puissance || 0, 'f_puis', 'number')}
        ${champ('Précision (%)', sel.precision || 100, 'f_prec', 'number')}
        ${champ('Priorité (−3 à 3 : 1 = passe avant les autres)', sel.priorite || 0, 'f_prio', 'number', 'min="-3" max="3"')}
        <div><label>Effet spécial</label><select id="f_effet">${Object.keys(EFFETS).map(e => `<option value="${e}"${(sel.effet || '') === e ? ' selected' : ''}>${EFFETS[e]}</option>`).join('')}</select></div>
        <div id="f_chance_bloc">${champ("Chance de l'effet (%)", sel.chance || (sel.puissance ? 30 : 100), 'f_chance', 'number')}</div>
        <div><label>Effet visuel (dessiné en 3D dans le combat)</label><select id="f_anim"><option value="">selon son type (automatique)</option>
          ${Object.entries(D.anims).map(([k, n]) => `<option value="${k}"${sel.anim === k ? ' selected' : ''}>${esc(n)}</option>`).join('')}</select>
          <p class="aide">Chaque attaque d'origine a son effet détaillé et son geste à elle (effets3d.json) ; si tu changes ce choix, elle prend l'effet simple choisi ici.</p></div>
      </div>
      <label>Description</label><textarea id="f_desc">${esc(sel.description || '')}</textarea>
      ${sel.id ? `<h3>Qui l'apprend (${qui.length})</h3><p class="aide">${qui.map(c => `<a href="#animones/${c.id}">${esc(c.nom)}</a> niv. ${c.attaques.find(a => a.id === sel.id).niveau}`).join(', ') || 'Personne pour l\'instant.'}</p>` : ''}`; },
    apres: sel => {
      const maj = () => { const e = val('f_effet'); $('f_chance_bloc').style.display = ['poison', 'sommeil', 'para', 'brulure', 'gel', 'confusion'].includes(e) || (/[+-]$/.test(e) && num('f_puis')) ? '' : 'none'; };
      $('f_effet').onchange = $('f_puis').onchange = maj; maj();
      if (!sel.id) $('f_nom').oninput = () => { $('f_id').value = versId(val('f_nom')); };
    },
    enregistrer: async sel => {
      const a = {id: val('f_id').trim().toLowerCase(), nom: val('f_nom'), type: val('f_type'), puissance: num('f_puis'),
                 precision: num('f_prec', 100), priorite: num('f_prio', 0), effet: val('f_effet'), chance: num('f_chance', 30), description: val('f_desc'), anim: val('f_anim')};
      if (!sel.id && D.attaques.some(x => x.id === a.id)) return {erreur: 'L\'identifiant « ' + a.id + ' » est déjà pris.'};
      const r = await appel('attaque', {attaque: a});
      return r.erreur ? r : {id: a.id};
    },
    supprimer: sel => appel('supprimer', {quoi: 'attaque', id: sel.id}),
  });
});

/* ======================================================= Types */
page('types', ['types.json'], async () => {
  let types = copie(D.types), table = copie(D.table || {});
  const cycle = [1, 2, 0.5, 0];
  const nomVal = v => v === 2 ? '×2' : v === 0.5 ? '×½' : v === 0 ? '×0' : '';
  const classe = v => v === 2 ? 'x2' : v === 0.5 ? 'x05' : v === 0 ? 'x0' : 'x1';
  const dessiner = () => {
    $('page').innerHTML = `<div class="boite"><h2>Les types</h2>
      <p class="aide">Chaque Animone et chaque attaque a un type. Le jeu en accepte 16 au maximum.</p>
      <div id="ty_liste"></div><button class="petit" id="ty_plus">+ un type</button>
      <h2 style="margin-top:20px">Qui est fort contre qui ?</h2>
      <p class="aide">Une ligne = le type de l'attaque ; une colonne = le type de l'Animone qui la reçoit.
      Clique une case pour passer de normal à super efficace (×2), peu efficace (×½), puis sans effet (×0).</p>
      <div style="overflow:auto"><table class="types" id="ty_table"></table></div>
      <div class="barre"><button class="rose" id="ty_ok">Enregistrer les types</button></div></div>`;
    $('ty_liste').innerHTML = types.map((t, i) => `<div class="ligne">
      <input type="color" value="${esc(t.couleur || '#cccccc')}" data-i="${i}" class="ty_c" style="width:50px">
      <input value="${esc(t.nom)}" data-i="${i}" class="ty_n" style="width:180px" placeholder="Nom">
      <input value="${esc(t.id)}" data-i="${i}" class="ty_id" style="width:160px" placeholder="identifiant" ${D.types.some(x => x.id === t.id) ? 'readonly' : ''}>
      <span class="petit-texte">${D.creatures.filter(c => (c.types || []).includes(t.id)).length} Animones, ${D.attaques.filter(a => a.type === t.id).length} attaques</span>
      <button class="petit" data-i="${i}">×</button></div>`).join('');
    for (const e of document.querySelectorAll('.ty_c')) e.oninput = () => { types[+e.dataset.i].couleur = e.value; tableau(); };
    for (const e of document.querySelectorAll('.ty_n')) e.oninput = () => {
      const t = types[+e.dataset.i]; t.nom = e.value;
      if (!D.types.some(x => x.id === t.id) && !t.idFixe) { t.id = versId(e.value); document.querySelector('.ty_id[data-i="' + e.dataset.i + '"]').value = t.id; }
      tableau();
    };
    for (const e of document.querySelectorAll('.ty_id')) e.oninput = () => { const t = types[+e.dataset.i]; t.id = e.value; t.idFixe = true; };
    for (const e of document.querySelectorAll('#ty_liste button')) e.onclick = () => { types.splice(+e.dataset.i, 1); dessiner(); };
    $('ty_plus').onclick = () => { types.push({id: '', nom: '', couleur: '#cccccc'}); dessiner(); };
    $('ty_ok').onclick = enregistrer;
    tableau();
  };
  const tableau = () => {
    let h = '<tr><th></th>' + types.map(t => `<th class="v" style="background:${esc(t.couleur)}">${esc(t.nom)}</th>`).join('') + '</tr>';
    for (const a of types) {
      h += `<tr><th style="background:${esc(a.couleur)}">${esc(a.nom)}</th>`;
      for (const d of types) {
        const v = ((table[a.id] || {})[d.id]);
        const x = v == null ? 1 : v;
        h += `<td><button class="${classe(x)}" data-a="${esc(a.id)}" data-d="${esc(d.id)}">${nomVal(x)}</button></td>`;
      }
      h += '</tr>';
    }
    $('ty_table').innerHTML = h;
    for (const b of document.querySelectorAll('#ty_table button')) b.onclick = () => {
      const a = b.dataset.a, d = b.dataset.d;
      const v = (table[a] || {})[d]; const x = v == null ? 1 : v;
      const suiv = cycle[(cycle.indexOf(x) + 1) % cycle.length];
      table[a] = table[a] || {};
      if (suiv === 1) delete table[a][d]; else table[a][d] = suiv;
      tableau();
    };
  };
  const enregistrer = async () => {
    for (const t of types) if (!idValide(t.id)) { dire('Identifiant invalide pour « ' + (t.nom || '?') + ' » (minuscules, sans accent).', false); return; }
    const r = await appel('types', {types: types.map(t => ({id: t.id, nom: t.nom, couleur: t.couleur})), table});
    if (r.erreur) { dire(r.erreur, false); return; }
    dire('Types enregistrés.', true);
    await charger(); types = copie(D.types); table = copie(D.table || {}); dessiner();
  };
  dessiner();
});

/* ======================================================= Objets */
const SORTES = {
  soin: ['Soin', 'On le donne à un Animone pour lui rendre des PV (et guérir son état si on coche la case).'],
  capture: ['Bulle', 'Pour apprivoiser un Animone sauvage pendant une rencontre.'],
  rappel: ['Rappel', 'Réveille un Animone K.O., en combat ou sur la carte.'],
  bonbon: ['Bonbon (gain de niveau)', "L'Animone gagne des niveaux, apprend ses attaques et peut évoluer."],
  repousse: ['Répulsif', "Plus d'Animones sauvages pendant un certain nombre de pas."],
  fuite: ['Retour', "Ramène au dernier endroit où l'on s'est reposé (Nid Douillet, source...)."],
  evolution: ["Pierre d'évolution", "Fait évoluer les Animones dont l'évolution demande cet objet (voir l'onglet Animones)."],
  cle: ['Clé', "Ne s'utilise pas : un coffre ou une porte de l'onglet Cartes peut la demander."],
  friandise: ['Friandise', "Rend l'Animone plus proche de toi (son amitié). Certains n'évoluent que par l'amitié."],
  graine: ['Graine', "Se plante dans une parcelle du jardin. Ce qu'elle donne se règle dans l'onglet Jardin."],
  plat: ['Plat cuisiné', "Se prépare à une cuisinière (recettes : onglet Compétences et recettes) et se mange depuis le sac : soigne l'équipe, ou donne un bonus pendant quelques minutes."],
  meuble: ['Meuble', "Se pose dans la maison du joueur (menu Décorer) et devant chez lui. Son modèle : page d'admin → Meubles 3D."],
  ingredient: ['Ingrédient', "Une récolte du jardin ou ce que produisent les Animones du ranch : sert aux recettes de la cuisinière et de l'établi."],
  faune: ['Poisson ou insecte du musée', "Se pêche ou s'attrape au filet selon le mois et l'heure ; il se règle dans l'onglet Pêche, insectes et musée. Le jeu montre son modèle 3D."],
  collection: ['Collection', "Une trouvaille des collections (insectes, pierres précieuses…) : elle se règle dans l'onglet Collections, va dans la poche Trésors du sac et se vend."],
  tenu: ['Objet à tenir', "On le donne à un Animone (depuis le sac) : il le garde sur lui et l'objet agit pendant les combats. Toucher « Tient : … » dans l'équipe pour le reprendre."],
  parchemin: ["Parchemin d'attaque", "Apprend une attaque à un Animone du même type (ou qui l'a dans ses attaques). Il disparaît une fois lu."],
};
const EFFETS_TENUS = {attaque: 'attaque plus forte (× bonus)', defense: 'défense plus forte (× bonus)', vitesse: 'plus rapide (× bonus)',
  type: 'attaques de son type plus fortes (amulette)', critique: 'coups critiques deux fois plus souvent', restes: 'récupère des PV chaque tour (part : bonus)',
  baie: 'mange sa baie à moitié des PV (part rendue : bonus), une fois', remede: 'guérit son état une fois', ceinture: 'tient bon avec 1 PV en pleine forme, une fois',
  xp: 'gagne plus d\'expérience (× bonus)', amitie: 'devient ami plus vite'};
/* l'icône d'un nouvel objet (icones3d.js ; la page Icônes la changera) */
async function iconeNouvelle(o) {
  const l = await api('atelier/lire', {chemin: 'icones3d.json'}), J = l.donnees; if ((J.objets || {})[o.id]) return;
  const r = icDeviner(o), png = await icPNG(r), octets = Uint8Array.from(atob(png.split(',')[1]), c => c.charCodeAt(0));
  const q = await fetch('/api/admin/envoyer?chemin=' + encodeURIComponent('icones/' + o.id + '.png'), {method: 'POST', credentials: 'same-origin', body: octets}); if (!q.ok) return;
  (J.objets = J.objets || {})[o.id] = r; await api('atelier/ecrire', {chemin: 'icones3d.json', donnees: J, version: l.version});
}
page('objets', ['objets.json'], async () => {
  const SI = {capture: '🫧', soin: '🍒', rappel: '✨', bonbon: '🍬', repousse: '🌫', fuite: '🚪', evolution: '💎', cle: '🗝', friandise: '🍪', graine: '🌱', plat: '🍲', meuble: '🪑',
    ingredient: '🧺', collection: '🦋', faune: '🐟', tenu: '🎗', parchemin: '📜'};
  listeFiche({
    nouveauTexte: 'Nouvel objet',
    elements: () => D.objets,
    cherche: o => (SORTES[o.type] || SORTES.soin)[0],
    item: o => `<span class="ico-obj"${o.couleur && o.type === 'meuble' ? ` style="background:${esc(o.couleur)}"` : ''}>${o.type === 'meuble' ? SI.meuble : `<img src="/icones/${encodeURIComponent(o.id)}.png" alt="" loading="lazy" style="width:100%;height:100%;object-fit:contain" onerror="this.replaceWith('${SI[o.type] || '📦'}')">`}</span>
      <div><div>${esc(o.nom)}</div><div class="n">${esc((SORTES[o.type] || SORTES.soin)[0])} · ${o.prix ? o.prix + ' pièces' : 'pas en boutique'}</div></div>`,
    nouveau: () => ({id: '', nom: '', type: 'soin', pv: 30, prix: 100, description: ''}),
    fiche: sel => `${sel.id ? `<p class="aide"><img src="/icones/${encodeURIComponent(sel.id)}.png" alt="" style="width:72px;height:72px;vertical-align:middle" onerror="this.remove()"> Son icône dans le sac et les boutiques : <a href="#nas-icones">Icônes</a>.</p>` : ''}${champ('Nom affiché', sel.nom || '', 'f_nom')}
        ${champ('Identifiant (minuscules, sans accent)', sel.id || '', 'f_id', 'text', sel.id ? 'readonly' : '')}
        <div class="rang">
          <div><label>Sorte d'objet</label><select id="f_type">${Object.entries(SORTES).map(([k, [n]]) => `<option value="${k}"${(sel.type || 'soin') === k ? ' selected' : ''}>${esc(n)}</option>`).join('')}</select>
            <div class="aide" id="f_aide"></div></div>
          ${champ('Prix en boutique (0 = ne se vend pas)', sel.prix || 0, 'f_prix', 'number')}
        </div>
        <div class="rang" id="b_soin">
          ${champ('PV rendus (0 = tous)', sel.type === 'soin' || !sel.type ? sel.pv || 0 : 30, 'f_pv', 'number')}
          <div><label>&nbsp;</label><label class="case"><input type="checkbox" id="f_soigne"${sel.soigne ? ' checked' : ''}> guérit poison, sommeil, paralysie et brûlure</label></div>
        </div>
        <div id="b_capture"><div class="rang">${champ('Bonus pour apprivoiser (1 = normal, 2 = deux fois mieux)', sel.type === 'capture' ? sel.bonus || 1 : 1, 'f_bonus', 'number', 'step="0.1"')}
          <div><label>Couleur en combat</label><input type="color" id="f_bcoul" value="${esc(sel.couleur || '#bfe6ff')}"></div></div>
          <div class="rang"><div><label>Plus forte contre le type</label><select id="f_btype"><option value="">—</option>${optTypes(sel.type_bonus || '')}</select></div>
          <div><label>Ou quand…</label><select id="f_bcond">${[['', '—'], ['pluie', 'il pleut'], ['rapide', 'au premier tour'], ['niveau', 'mon Animone a un plus haut niveau'], ['sombre', 'la nuit ou dans une grotte sombre'], ['luxe', '(normale, mais il devient vite ami)'], ['soin', '(normale, et il est soigné)']].map(([k, n]) => `<option value="${k}"${(sel.condition || '') === k ? ' selected' : ''}>${n}</option>`).join('')}</select></div>
          <div><label>&nbsp;</label><label class="case"><input type="checkbox" id="f_bnuit"${sel.nuit ? ' checked' : ''}> plus forte la nuit</label></div>
          ${champ('Bonus alors (×)', sel.bonus_type || 3.5, 'f_btb', 'number', 'step="0.1" min="1" max="10"')}</div></div>
        <div class="rang" id="b_rappel">${champ('Part des PV rendus (%)', sel.type === 'rappel' ? (sel.pv || 50) : 50, 'f_pvp', 'number', 'min="1" max="100"')}</div>
        <div class="rang" id="b_bonbon">${champ('Niveaux gagnés', sel.niveaux || 1, 'f_niv', 'number', 'min="1" max="10"')}</div>
        <div class="rang" id="b_repousse">${champ('Pas sans Animones sauvages', sel.pas || 100, 'f_pas', 'number', 'min="10" max="1000"')}</div>
        <div class="rang" id="b_friandise">${champ('Amitié gagnée (sur 255)', sel.amitie || 25, 'f_ami', 'number', 'min="1" max="255"')}</div>
        <div id="b_meuble"><p class="aide">Le meuble « ${esc((sel.id || 'meuble-…').replace(/^meuble-/, ''))} » : sa forme, ses couleurs, ses styles et sa vente chez Capucine se règlent sur la
          <a href="/admin#meubles">page Meubles 3D</a> de l'admin (un objet <b>meuble-&lt;sorte&gt;</b> y prend le modèle de sa sorte).</p></div>
        <div class="rang" id="b_plat"><div><label>Effet</label><select id="f_effet">${[['soin', "soigne toute l'équipe"], ['xp', "plus d'expérience"], ['argent', 'plus de pièces'], ['chance', 'plus de brillants'], ['vitesse', 'marcher plus vite'], ['force', 'frapper plus fort en combat'], ['garde', 'mieux encaisser en combat']].map(([k, n]) => `<option value="${k}"${(sel.effet || 'soin') === k ? ' selected' : ''}>${n}</option>`).join('')}</select></div>
          ${champ('Multiplicateur (1,5 = moitié plus)', sel.type === 'plat' ? sel.bonus || 1.5 : 1.5, 'f_pbonus', 'number', 'step="0.05" min="1" max="5"')}${champ('Durée (minutes)', sel.minutes || 15, 'f_pmin', 'number', 'min="1" max="240"')}</div>
        <div class="rang" id="b_tenu"><div><label>Ce qu'il fait</label><select id="f_teffet">${Object.entries(EFFETS_TENUS).map(([k, n]) => `<option value="${k}"${(sel.effet || 'attaque') === k ? ' selected' : ''}>${esc(n)}</option>`).join('')}</select></div>
          ${champ('Bonus (1,2 = un cinquième de plus ; 0,25 = un quart des PV)', sel.type === 'tenu' ? (sel.bonus ?? 1.2) : 1.2, 'f_tbonus', 'number', 'step="0.01" min="0.05" max="5"')}
          <div><label>Type (amulette)</label><select id="f_ttype"><option value="">—</option>${optTypes(sel.type_bonus || '')}</select></div></div>
        <div class="rang" id="b_parchemin"><div><label>L'attaque apprise</label><select id="f_patt">${D.attaques.map(a => `<option value="${esc(a.id)}"${sel.attaque === a.id ? ' selected' : ''}>${esc(a.nom)} (${esc(a.type)})</option>`).join('')}</select></div></div>
        <div id="b_graine"><div class="aide">Pense à ajouter une plante qui utilise cette graine dans l'onglet <a href="#jardin">Jardin</a>.</div></div>
        <label>Description</label><textarea id="f_desc">${esc(sel.description || '')}</textarea>`,
    apres: sel => {
      const maj = () => {
        const t = val('f_type');
        for (const k of ['soin', 'capture', 'rappel', 'bonbon', 'repousse', 'friandise', 'meuble', 'graine', 'plat', 'tenu', 'parchemin']) $('b_' + k).style.display = t === k ? '' : 'none';
        $('f_aide').textContent = (SORTES[t] || SORTES.soin)[1];
      };
      $('f_type').onchange = maj; maj();
      if (!sel.id) $('f_nom').oninput = () => { $('f_id').value = versId(val('f_nom')); };
      $('f_bcoul').onchange = () => { $('f_bcoul').dataset.touche = 1; };
    },
    enregistrer: async sel => {
      const t = val('f_type');
      const o = {id: val('f_id').trim().toLowerCase(), nom: val('f_nom'), type: t, prix: num('f_prix'),
                 pv: t === 'rappel' ? num('f_pvp', 50) : num('f_pv'), soigne: coche('f_soigne'), bonus: num('f_bonus', 1),
                 niveaux: num('f_niv', 1), pas: num('f_pas', 100), amitie: num('f_ami', 25), description: val('f_desc')};
      if (!sel.id && D.objets.some(x => x.id === o.id)) return {erreur: 'L\'identifiant « ' + o.id + ' » est déjà pris.'};
      if (t === 'plat') { o.effet = val('f_effet'); o.bonus = num('f_pbonus', 1.5); o.minutes = num('f_pmin', 15); }
      if (t === 'capture') { if (sel.couleur || $('f_bcoul').dataset.touche) o.couleur = val('f_bcoul'); o.type_bonus = val('f_btype'); o.condition = val('f_bcond'); o.nuit = coche('f_bnuit'); o.bonus_type = num('f_btb', 3.5); }
      if (t === 'tenu') { o.effet = val('f_teffet'); o.bonus = num('f_tbonus', 1.2); o.type_bonus = val('f_ttype'); }
      if (t === 'parchemin') o.attaque = val('f_patt');
      const r = await appel('objet', {objet: o});
      if (!r.erreur && !sel.id && t !== 'meuble') await iconeNouvelle(o).catch(() => {});        // un nouvel objet : son icône devinée d'après son nom
      return r.erreur ? r : {id: o.id};
    },
    supprimer: sel => appel('supprimer', {quoi: 'objet', id: sel.id}),
  });
});

/* ======================================================= Départ et règles */
page('jeu', ['jeu.json', 'combat.json'], async () => {
  const d = (D.jeu || {}).depart || {}, v = (D.jeu || {}).deplacement || {}, df = D.difficulte || {}, a = d.animones || [];
  const choix = x => '<option value="">(aucun)</option>' + D.creatures.map(c => `<option value="${c.id}"${x === c.id ? ' selected' : ''}>${esc(c.nom)}</option>`).join('');
  const caseDf = (id, x, txt) => `<label class="case"><input type="checkbox" id="${id}"${x ? ' checked' : ''}> ${txt}</label>`;
  $('page').innerHTML = `<div class="boite" style="max-width:860px"><h2>Le début de la partie</h2>
    <div class="rang">
      <div><label>Carte de départ</label><select id="j_carte">${D.cartes.map(k => `<option value="${k.id}"${d.carte === k.id ? ' selected' : ''}>${esc(k.nom)}</option>`).join('')}</select></div>
      ${champ('Niveau des Animones de départ', d.niveau || 5, 'j_niv', 'number')}${champ('Bulles données au départ', d.bulles ?? 10, 'j_bulles', 'number', 'min="0" max="99"')}
    </div>
    <label>Les Animones que propose le professeur (jusqu'à 3)</label>
    <div class="rang"><select id="j_a0">${choix(a[0])}</select><select id="j_a1">${choix(a[1])}</select><select id="j_a2">${choix(a[2])}</select></div>
    <label>Texte d'accueil (une ligne = une page)</label>
    <textarea id="j_texte" rows="4">${esc([].concat(d.texte || []).join('\n'))}</textarea>
    <h2 style="margin-top:20px">Les vitesses (mètres par seconde)</h2>
    <div class="rang">${champ('À pied', v.marche ?? 3.4, 'r_ma', 'number', 'min="1" max="18" step="0.1"')}${champ('En courant', v.course ?? 5.6, 'r_co', 'number', 'min="1" max="18" step="0.1"')}
      ${champ('Sur un Animone', v.monture ?? 7.6, 'r_mo', 'number', 'min="1" max="18" step="0.1"')}${champ('Sur l\'eau (surf)', v.surf ?? 4.2, 'r_su', 'number', 'min="1" max="18" step="0.1"')}</div>
    <h2 style="margin-top:20px">La difficulté</h2>
    <p class="aide">Chaque joueur choisit sa difficulté dans le jeu (Options → Difficulté). Ici, ce que fait chacune.
      Niveaux : ajoutés aux Animones sauvages, aux gardiens et aux dresseurs (−2 = deux niveaux de moins). Plafond : un Animone ne gagne plus
      d'expérience au-delà du niveau permis par le nombre de badges (liste ci-dessous : 0 badge, 1 badge, 2 badges…).</p>
    ${caseDf('df_choix', df.choix ?? 1, 'Les joueurs peuvent choisir la difficulté')}
    ${['facile', 'normal', 'defi'].map(k => { const o = df[k] || {}, d0 = {facile: [0.7, 1.15, 1.25, 1.2, -2, 0, 0], normal: [1, 1, 1, 1, 0, 0, 0], defi: [1.15, 0.95, 0.9, 1, 3, 1, 1]}[k];
      return `<h3>${{facile: 'Facile', normal: 'Normal', defi: 'Défi'}[k]}</h3><div class="rang">
      ${champ('Dégâts reçus (×)', o.degatsRecus ?? d0[0], 'df_' + k + '_r', 'number', 'step="0.05" min="0.2" max="3"')}
      ${champ('Dégâts faits (×)', o.degatsFaits ?? d0[1], 'df_' + k + '_f', 'number', 'step="0.05" min="0.2" max="3"')}
      ${champ('Expérience (×)', o.xp ?? d0[2], 'df_' + k + '_x', 'number', 'step="0.05" min="0.1" max="5"')}
      ${champ('Pièces des dresseurs (×)', o.argent ?? d0[3], 'df_' + k + '_a', 'number', 'step="0.05" min="0" max="5"')}
      ${champ('Niveaux en plus', o.niveaux ?? d0[4], 'df_' + k + '_n', 'number', 'min="-20" max="20"')}</div>
      ${caseDf('df_' + k + '_p', o.plafond ?? d0[5], 'Plafond de niveau selon les badges')}${caseDf('df_' + k + '_s', o.soinsDresseur ?? d0[6], 'Tous les dresseurs se soignent une fois')}`; }).join('')}
    ${champ('Plafonds (niveau max avec 0, 1, 2… badges, séparés par des virgules)', (df.plafonds || []).join(', '), 'df_plaf')}
    <p class="aide">La météo des combats (pluie, neige, orage, soleil) : page <a href="#vivant">Monde vivant</a> → Météo en combat.</p>
    <div class="barre"><button class="rose" id="j_ok">Enregistrer</button></div></div>`;
  $('j_ok').onclick = async () => {
    const r = await appel('jeu', {depart: {carte: val('j_carte'), niveau: num('j_niv', 5), bulles: num('j_bulles', 0),
      animones: [val('j_a0'), val('j_a1'), val('j_a2')].filter(Boolean), texte: val('j_texte').split('\n').map(s => s.trim()).filter(Boolean)},
      deplacement: {marche: num('r_ma', 3.4), course: num('r_co', 5.6), monture: num('r_mo', 7.6), surf: num('r_su', 4.2)},
      difficulte: Object.assign({choix: coche('df_choix') ? 1 : 0, plafonds: val('df_plaf').split(/[ ,;]+/).map(Number).filter(n => n > 0)},
        Object.fromEntries(['facile', 'normal', 'defi'].map(k => [k, {degatsRecus: num('df_' + k + '_r'), degatsFaits: num('df_' + k + '_f'), xp: num('df_' + k + '_x'),
          argent: num('df_' + k + '_a'), niveaux: num('df_' + k + '_n'), plafond: coche('df_' + k + '_p') ? 1 : 0, soinsDresseur: coche('df_' + k + '_s') ? 1 : 0}])))});
    if (r.erreur) { dire(r.erreur, false); return; }
    dire('Réglages enregistrés.', true); await charger();
  };
});
PAGES.combat = async () => { onglet('jeu'); };          // l'ancien onglet « Difficulté et météo »

page('boutiques', ['boutiques.json'], pageReglages({
  titre: 'Boutiques', fichier: 'boutiques.json', cle: 'boutiques',
  aide: "Ce que vendent toutes les boutiques selon les badges, la Boutique des Exploits (payée en Jetons d'Exploit) et le marchand ambulant. Une liste d'objets s'écrit « objet » ou « objet:prix » séparés par des virgules (sans prix : le prix de l'objet).",
  sections: [
    {titre: 'Selon les badges', aide: "Ajouté à toutes les boutiques (habitants au rôle « boutique ») dès que le joueur a ce nombre de badges.",
     champs: [{cle: 'parBadges', type: 'lignes', nom: 'Paliers', nouvelle: {badges: 0, objets: ''}, colonnes: [{cle: 'badges', nom: 'Badges', type: 'nombre', min: 0, max: 40}, {cle: 'objets', nom: 'Objets (objet:prix, …)', type: 'mots'}]}]},
    {titre: 'Boutique des Exploits', aide: "Son vendeur est posé par le jeu sur sa carte (sauf si un habitant de la carte a déjà le rôle « exploits »). Les prix sont en jetons.",
     champs: [{cle: 'exploits.nom', nom: 'Nom'}, {cle: 'exploits.carte', nom: 'Carte', type: 'carte'}, {cle: 'exploits.x', nom: 'x (à peu près)', type: 'nombre'}, {cle: 'exploits.y', nom: 'y', type: 'nombre'},
              {cle: 'exploits.jeton', nom: 'Monnaie', type: 'objet'}, {cle: 'exploits.objets', nom: 'Objets (objet:jetons, …)', type: 'mots'}]},
    {titre: 'Jetons gagnés', champs: [{cle: 'jetons.tour', nom: 'Gardien de la tour (tous les 5 étages)', type: 'nombre', min: 0}, {cle: 'jetons.raid', nom: 'Raid du week-end', type: 'nombre', min: 0},
      {cle: 'jetons.mission', nom: 'Mission du jour', type: 'nombre', min: 0}]},
    {titre: 'Marchand ambulant', aide: "Chaque jour, il s'installe sur une des cartes cochées (la même pour tous les joueurs ce jour-là), avec « Objets du jour » objets tirés au sort dans sa liste.",
     champs: [{cle: 'ambulant.actif', nom: 'Il passe', type: 'case'}, {cle: 'ambulant.nom', nom: 'Nom'}, {cle: 'ambulant.nb', nom: 'Objets du jour', type: 'nombre', min: 1, max: 12},
              {cle: 'ambulant.texte', nom: 'Ce qu\'il dit la première fois', type: 'long'}, {cle: 'ambulant.objets', nom: 'Sa liste (objet:prix, …)', type: 'mots'}, {cle: 'ambulant.cartes', nom: 'Ses cartes', type: 'cartes'}]},
  ],
}));

/* village.json : la maison qui grandit, le minage, le concours de beauté (village.h, points 26 à 33) */
page('minage', ['village.json'], pageReglages({
  titre: 'Le minage', fichier: 'village.json', cle: 'vieplus',
  aide: "Les filons des grottes (objet « filon » de l'onglet Cartes). Les recettes de couture sont dans l'onglet Compétences et recettes.",
  sections: [
    {titre: 'Le minage', aide: "Un filon se mine une fois par jour, avec l'objet « pioche » dans le sac. La liste : « objet:poids » (plus le poids est grand, plus il sort souvent) ; les derniers sortent un peu plus souvent à chaque niveau de Minage.",
     champs: [{cle: 'minage.pioche', nom: 'La pioche', type: 'objet'}, {cle: 'minage.xp', nom: 'Expérience de Minage par filon', type: 'nombre', min: 0, max: 200},
              {cle: 'minage.objets', nom: 'Ce que donnent les filons (objet:poids, …)', type: 'mots'}]},
  ],
}));

/* progression.json : le carnet de saison, les missions de la semaine, les titres et la Nouvelle partie+ (progression.h, points 34 à 39) */
page('progression', ['progression.json'], pageReglages({
  titre: 'Progression', fichier: 'progression.json', cle: 'progression',
  aide: "Le carnet de saison gratuit, les missions de la semaine, les titres de joueur et la Nouvelle partie+. Les médailles (avec leur titre et leur tenue) sont dans l'onglet Succès, les missions dans l'onglet Missions. Dans le jeu : menu → Succès → onglets Titres et Saison ; Options → Confort → Nouvelle partie+.",
  sections: [
    {titre: 'Le carnet de saison', aide: "Chaque mois, les points repartent à zéro. Le joueur gagne des points en jouant (ci-dessous, par action) et prend la récompense de chaque palier atteint. Les paliers se suivent du plus petit au plus grand (30 au plus).",
     champs: [{cle: 'saison.actif', nom: 'Le carnet est ouvert', type: 'case'}, {cle: 'saison.nom', nom: 'Son nom'},
              {cle: 'saison.points.mission', nom: 'Points par mission du jour', type: 'nombre', min: 0}, {cle: 'saison.points.semaine', nom: 'Par mission de la semaine', type: 'nombre', min: 0},
              {cle: 'saison.points.succes', nom: 'Par médaille', type: 'nombre', min: 0}, {cle: 'saison.points.quete', nom: 'Par quête réussie', type: 'nombre', min: 0},
              {cle: 'saison.points.vaincre', nom: 'Par combat gagné', type: 'nombre', min: 0}, {cle: 'saison.points.attraper', nom: 'Par Animone attrapé', type: 'nombre', min: 0},
              {cle: 'saison.points.jouer', nom: 'Par partie de borne ou de Duel', type: 'nombre', min: 0}, {cle: 'saison.points.pecher', nom: 'Par pêche', type: 'nombre', min: 0},
              {cle: 'saison.points.cuisiner', nom: 'Par plat cuisiné', type: 'nombre', min: 0}, {cle: 'saison.points.fabriquer', nom: 'Par objet fabriqué', type: 'nombre', min: 0},
              {cle: 'saison.paliers', type: 'lignes', nom: 'Les paliers', nouvelle: {points: 100, recompense: '', argent: 0, titre: ''},
               colonnes: [{cle: 'points', nom: 'Points', type: 'nombre', min: 1}, {cle: 'recompense', nom: 'Objet (objet:nombre)'}, {cle: 'argent', nom: 'Pièces', type: 'nombre', min: 0}, {cle: 'titre', nom: 'Titre gagné'}]}]},
    {titre: 'Les missions de la semaine', aide: "Chaque semaine (à partir du lundi), le tableau des missions en tire ce nombre parmi les missions cochées « Semaine » de l'onglet Missions.",
     champs: [{cle: 'semaine.nombre', nom: 'Missions par semaine (0 à 3)', type: 'nombre', min: 0, max: 3}]},
    {titre: 'Les titres donnés par un drapeau', aide: "Quand le drapeau est posé (badge, quête, champion…), le joueur gagne ce titre. Les autres titres viennent des médailles (onglet Succès), du carnet de saison, du tournoi scellé (onglet Tournoi : le titre de chaque lot) et du Panthéon (réglage « titre » du Légendaire, « Héros du Panthéon » sinon). Le joueur choisit celui qu'il porte ; les autres joueurs le voient au-dessus de son nom.",
     champs: [{cle: 'titres', type: 'lignes', nom: 'Titres', nouvelle: {nom: 'Nouveau titre', drapeau: ''}, colonnes: [{cle: 'nom', nom: 'Titre'}, {cle: 'drapeau', nom: 'Drapeau'}]}]},
    {titre: 'La Nouvelle partie+', aide: "Une fois le drapeau posé (la Ligue gagnée : « champion »), Options → Confort propose de recommencer l'histoire : l'équipe va dans la réserve, les badges et les quêtes repartent à zéro, les drapeaux qui commencent par un des préfixes gardés restent (tenues, médailles, titres…). Chaque Nouvelle partie+ ajoute des niveaux aux Animones sauvages et aux dresseurs.",
     champs: [{cle: 'ngplus.drapeau', nom: 'Drapeau qui l\'ouvre'}, {cle: 'ngplus.maximum', nom: 'Nombre de Nouvelles parties+ (0 = jamais)', type: 'nombre', min: 0, max: 20},
              {cle: 'ngplus.niveauSauvage', nom: 'Niveaux en plus, Animones sauvages', type: 'nombre', min: 0, max: 40}, {cle: 'ngplus.niveauDresseurs', nom: 'Niveaux en plus, dresseurs', type: 'nombre', min: 0, max: 40},
              {cle: 'ngplus.garderArgent', nom: 'Pièces gardées (%)', type: 'nombre', min: 0, max: 100}, {cle: 'ngplus.garder', nom: 'Préfixes de drapeaux gardés', type: 'mots'}]},
  ],
}));

/* duel-ligue.json : la ligue des cartes et le draft entre amis (duel_ligue.h, points 41 et 42) */
page('duelligue', ['duel-ligue.json'], pageReglages({
  titre: 'Ligue et draft du Duel', fichier: 'duel-ligue.json', cle: 'duelligue',
  aide: "La campagne du Duel d'Animones et le draft. Les cartes, les éditions (dont Marées et sa marée) et les joueurs de cartes sont dans l'onglet Duel. Dans le jeu : menu Cartes → « La ligue des cartes » et « Draft entre amis ».",
  sections: [
    {titre: 'Les badges de cartes', aide: "Chaque badge est tenu par le champion des cartes de sa ville (la carte où l'onglet Duel le place). Le joueur doit d'abord battre le joueur de cartes de la même ville. Le badge pose le drapeau « duel-badge-<id> ».",
     champs: [{cle: 'badges', type: 'lignes', nom: 'Badges', nouvelle: {id: 'nouveau', nom: 'Badge', ville: '', couleur: '#ffd23f'},
               colonnes: [{cle: 'id', nom: 'Identifiant'}, {cle: 'nom', nom: 'Nom'}, {cle: 'ville', nom: 'Ville', type: 'carte'}, {cle: 'couleur', nom: 'Couleur', type: 'couleur'}]}]},
    {titre: 'Le Grand Maître des cartes', aide: "Il n'accepte un duel qu'avec tous les badges. Le battre donne son titre de joueur et le drapeau « duel-maitre ». Deck : des identifiants de cartes séparés par des virgules (vide : un deck fort tiré au sort).",
     champs: [{cle: 'maitre.nom', nom: 'Nom'}, {cle: 'maitre.carte', nom: 'Sa carte', type: 'carte'}, {cle: 'maitre.x', nom: 'x (-1 : au milieu)', type: 'nombre'}, {cle: 'maitre.y', nom: 'y', type: 'nombre'},
              {cle: 'maitre.niveau', nom: 'Niveau (1 à 5)', type: 'nombre', min: 1, max: 5}, {cle: 'maitre.argent', nom: 'Pièces gagnées', type: 'nombre', min: 0},
              {cle: 'maitre.titre', nom: 'Titre gagné'}, {cle: 'maitre.texte', nom: 'Ce qu\'il dit', type: 'long'}, {cle: 'maitre.deck', nom: 'Son deck', type: 'mots'}]},
    {titre: 'Le draft entre amis', aide: "Chaque joueur ouvre ce nombre de boosters ; on prend une carte et on passe le reste au voisin. Le paquet de chacun fait donc boosters × cartes cartes.",
     champs: [{cle: 'draft.boosters', nom: 'Boosters par joueur (1 à 6)', type: 'nombre', min: 1, max: 6}, {cle: 'draft.cartes', nom: 'Cartes par booster (3 à 15)', type: 'nombre', min: 3, max: 15},
              {cle: 'draft.gagne', nom: 'Pièces pour un duel gagné', type: 'nombre', min: 0}, {cle: 'draft.joue', nom: 'Pièces pour un duel perdu', type: 'nombre', min: 0}]},
  ],
}));

/* couleurs.json (source/couleurs.h) : aussi dans le Monde vivant → Élevage de couleurs */
page('couleurs', ['couleurs.json'], pageReglages({
  titre: 'Élevage de couleurs', fichier: 'couleurs.json', cle: 'couleurs',
  aide: "Des Animones d'une autre couleur : 1 sauvage sur « sauvage » a une couleur inhabituelle. À la pension, un bébé reprend la couleur d'un parent coloré (« héritage »), deux parents colorés peuvent donner un mélange, et parfois (« mutation ») naît une couleur toute neuve, que le joueur baptise.",
  sections: [{titre: 'Les réglages', champs: [{cle: 'actif', nom: 'Actif', type: 'case'}, {cle: 'sauvage', nom: '1 Animone sauvage coloré sur (0 : jamais)', type: 'nombre', min: 0},
    {cle: 'heritage', nom: "Héritage de la couleur d'un parent (%)", type: 'nombre', min: 0, max: 100}, {cle: 'mutation', nom: 'Mutation : une couleur neuve (%)', type: 'nombre', min: 0, max: 100},
    {cle: 'palette', nom: 'Les couleurs sauvages (#rrggbb, …)', type: 'mots'}]}],
  apres: (z, d) => { z.innerHTML = '<div class="ligne">' + (d.palette || []).map(c => `<span class="pastille" style="background:${esc(c)};width:34px;height:34px"></span>`).join('') + '</div>'; },
}));
})();
