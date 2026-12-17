/* formulaire.js : un formulaire fait tout seul d'après les données JSON (objets, listes, textes, nombres, couleurs)
   On change les données sur place, puis on appelle ctx.change(). Les champs connus proposent une liste (Animones, objets…). */
'use strict';
const REFS = {type: 'dl-types', types: 'dl-types', animone: 'dl-animones', animones: 'dl-animones', espece: 'dl-animones', especes: 'dl-animones',
  vers: 'dl-animones', compagnon: 'dl-animones', objet: 'dl-objets', objets: 'dl-objets', carte: 'dl-cartes', cartes: 'dl-cartes', attaque: 'dl-attaques',
  quete: 'dl-quetes', talent: 'dl-talents', anim: 'dl-effets', promeneurs: 'dl-animones'};
const NOMS_CHAMPS = {pv: 'PV', atq: 'Attaque', def: 'Défense', vit: 'Vitesse', nom: 'Nom', id: 'Identifiant', description: 'Description', prix: 'Prix',
  texte: 'Texte', niveau: 'Niveau', puissance: 'Puissance', precision: 'Précision', recompense: 'Récompense', objectif: 'Objectif', titre: 'Titre'};
const joli = k => NOMS_CHAMPS[k] || String(k).replace(/([a-z])([A-Z])/g, '$1 $2').replace(/^./, c => c.toUpperCase());
function vide(v) {
  if (Array.isArray(v)) return [];
  if (v && typeof v === 'object') { const o = {}; for (const k in v) if (!k.startsWith('_')) o[k] = vide(v[k]); return o; }
  return typeof v === 'number' ? 0 : typeof v === 'boolean' ? false : typeof v === 'string' ? '' : null;
}
const resume = (o, i) => o && typeof o === 'object' ? String(o.nom || o.titre || o.id || o.carte || o.animone || o.objet || o.type || ('n° ' + (i + 1))) : String(o);

/* un champ : parent[cle] */
function champ(parent, cle, ctx, profondeur) {
  const v = parent[cle], ref = REFS[cle];
  const maj = nv => { parent[cle] = nv; ctx.change(); };
  if (typeof v === 'boolean') return el('input', {type: 'checkbox', checked: v, onchange: e => maj(e.target.checked)});
  if (typeof v === 'number') return el('input', {type: 'number', step: 'any', value: v, oninput: e => { const n = parseFloat(e.target.value); if (!isNaN(n)) maj(n); }});
  if (typeof v === 'string' || v === null) {
    if (typeof v === 'string' && /^#[0-9a-fA-F]{6}$/.test(v)) {
      const t = el('input', {type: 'text', value: v, style: 'width:7em'});
      const c = el('input', {type: 'color', value: v, oninput: e => { t.value = e.target.value; maj(e.target.value); }});
      t.oninput = () => { if (/^#[0-9a-fA-F]{6}$/.test(t.value)) { c.value = t.value; maj(t.value); } };
      return el('span', {}, c, ' ', t);
    }
    if (typeof v === 'string' && (v.length > 70 || v.includes('\n') || cle === 'description')) return el('textarea', {rows: Math.min(8, 2 + Math.floor(v.length / 90)), oninput: e => maj(e.target.value)}, v);
    return el('input', {type: 'text', value: v == null ? '' : v, list: ref, placeholder: v === null ? '(rien)' : '', oninput: e => maj(e.target.value === '' && v === null ? null : e.target.value)});
  }
  if (Array.isArray(v)) {
    const prims = v.every(x => x === null || typeof x !== 'object');
    if (prims && v.length && v.every(x => typeof x === 'number'))
      return el('input', {type: 'text', value: v.join(', '), title: 'des nombres séparés par des virgules',
        oninput: e => maj(e.target.value.split(',').map(x => parseFloat(x)).filter(x => !isNaN(x)))});
    if (prims && (v.length || ref)) {
      if (ref) {      // une liste d'identifiants : une ligne par élément, avec la liste proposée
        const z = el('div', {class: 'f-mini'});
        const dessiner = () => { z.innerHTML = '';
          v.forEach((x, i) => z.append(el('div', {class: 'outils', style: 'margin:0'}, el('input', {type: 'text', value: x, list: ref, oninput: e => { v[i] = e.target.value; ctx.change(); }}),
            el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { v.splice(i, 1); ctx.change(); dessiner(); }}, '✕'))));
          z.append(el('button', {class: 'b gris petit', style: 'align-self:flex-start', onclick: () => { v.push(''); ctx.change(); dessiner(); }}, '+ Ajouter')); };
        dessiner(); return z;
      }
      return el('textarea', {rows: Math.min(14, Math.max(2, v.length + 1)), title: 'un élément par ligne', style: /^[.,#=~a-z0-9]+$/i.test(v[0] || '') && (v[0] || '').length > 8 ? 'font-family:monospace' : '',
        oninput: e => maj(e.target.value.split('\n').filter((x, i, a) => x !== '' || i < a.length - 1))}, v.join('\n'));
    }
    return liste(v, ctx, profondeur);
  }
  if (v && typeof v === 'object') return objet(v, ctx, profondeur + 1);
  return el('span', {class: 'aide'}, JSON.stringify(v));
}

/* un objet : une ligne par clé (les clés « _… » sont des explications) */
function objet(o, ctx, profondeur) {
  const z = el('div', {class: profondeur ? 'f-bloc' : ''});
  for (const k of Object.keys(o)) {
    if (k.startsWith('_')) { if (typeof o[k] === 'string') z.append(el('div', {class: 'f-aide'}, o[k])); continue; }
    if (ctx.cacher && ctx.cacher.includes(k) && !profondeur) continue;
    z.append(el('div', {class: 'f-ligne'}, el('label', {title: k}, joli(k)), champ(o, k, ctx, profondeur || 0)));
  }
  z.append(el('div', {class: 'outils'}, el('button', {class: 'b gris petit', title: 'Voir ou coller ce bloc en JSON', onclick: () => {
    const t = prompt('Ce bloc en JSON (on peut coller une autre version, ajouter un champ…) :', JSON.stringify(o));
    if (t === null || t === JSON.stringify(o)) return;
    try { const n = JSON.parse(t); if (!n || typeof n !== 'object' || Array.isArray(n)) throw 0; for (const k of Object.keys(o)) delete o[k]; Object.assign(o, n); ctx.change(); ctx.redessiner(); }
    catch (e) { dire('JSON mal écrit.', false); } }}, '{ } JSON')));
  return z;
}

/* une liste d'objets : chaque élément se déplie ; ↑ ↓ ✕ et « + Ajouter » (copie vide du dernier) */
function liste(l, ctx, profondeur) {
  const z = el('div', {class: 'f-tab'}), ouverts = new Set(l.length <= 3 ? l.map((_, i) => i) : []);
  const dessiner = () => {
    z.innerHTML = '';
    l.forEach((x, i) => {
      const corps = el('div', {class: 'f-corps'});
      const tete = el('div', {style: 'cursor:pointer', onclick: () => { ouverts.has(i) ? ouverts.delete(i) : ouverts.add(i); dessiner(); }},
        (ouverts.has(i) ? '▾ ' : '▸ '), el('b', {}, resume(x, i)), x && typeof x === 'object' && !Array.isArray(x) ? el('span', {class: 'aide'}, '  ' +
          Object.entries(x).filter(([k, w]) => typeof w !== 'object' && !['nom', 'titre', 'id'].includes(k)).slice(0, 4).map(([k, w]) => k + ' ' + String(w).slice(0, 24)).join(' · ')) : '');
      corps.append(tete);
      if (ouverts.has(i)) corps.append(Array.isArray(x) ? champ(l, i, ctx, profondeur) : objet(x, ctx, profondeur + 1));
      z.append(el('div', {class: 'f-tab-el'}, corps,
        el('button', {class: 'b gris petit', title: 'Monter', onclick: () => { if (i) { [l[i - 1], l[i]] = [l[i], l[i - 1]]; ctx.change(); dessiner(); } }}, '↑'),
        el('button', {class: 'b gris petit', title: 'Dupliquer', onclick: () => { l.splice(i + 1, 0, copie(x)); ctx.change(); dessiner(); }}, '⧉'),
        el('button', {class: 'b gris petit', title: 'Enlever', onclick: () => { if (confirm('Enlever « ' + resume(x, i) + ' » ?')) { l.splice(i, 1); ctx.change(); dessiner(); } }}, '✕')));
    });
    z.append(el('button', {class: 'b gris petit', onclick: () => { l.push(l.length ? vide(l[l.length - 1]) : {}); ouverts.add(l.length - 1); ctx.change(); dessiner(); }}, '+ Ajouter'));
  };
  dessiner();
  return z;
}

/* une page « une liste à gauche, la fiche à droite » pour un tableau d'éléments d'un fichier
   def : {titre, fichier, liste (chemin dans le fichier, '' = le fichier est la liste), aide, cle ('id'), resume(x), cacher} */
async function pageListe(z, def) {
  const f = await ouvrir(def.fichier);
  const racine = () => def.liste ? def.liste.split('.').reduce((o, k) => o[k], f.donnees) : f.donnees;
  let sel = 0, filtre = '';
  const ctx = {change: () => { changer(def.fichier); dessinerListe(); }, redessiner: () => dessinerFiche(), cacher: def.cacher};
  const zl = el('div', {class: 'liste'}), zf = el('div', {class: 'carte'});
  const cherche = el('input', {type: 'search', placeholder: 'Chercher…', oninput: e => { filtre = e.target.value.toLowerCase(); dessinerListe(); }});
  const cle = def.cle || 'id';
  { const h = decodeURIComponent(location.hash.split('/')[1] || ''), i = h ? racine().findIndex(x => String(x[cle]) === h) : -1; if (i >= 0) sel = i; }   // #onglet/<id> (recherche Ctrl+K)
  function dessinerListe() {
    const l = racine(); zl.innerHTML = '';
    l.forEach((x, i) => {
      const t = (def.resume ? def.resume(x, i) : resume(x, i));
      if (filtre && !(t + ' ' + (x[cle] || '')).toLowerCase().includes(filtre)) return;
      zl.append(el('div', {class: 'el' + (i === sel ? ' sel' : ''), onclick: () => { sel = i; dessinerListe(); dessinerFiche(); }},
        def.pastille ? def.pastille(x) : null, t, el('span', {class: 'leg'}, x[cle] && x[cle] !== t ? x[cle] : '')));
    });
  }
  function dessinerFiche() {
    const l = racine(), x = l[sel]; zf.innerHTML = '';
    if (!x) { zf.append(el('p', {class: 'aide'}, 'Rien de choisi.')); return; }
    zf.append(el('h2', {}, def.resume ? def.resume(x, sel) : resume(x, sel)));
    if (def.avant) def.avant(x, zf, ctx);
    zf.append(objet(x, ctx, 0));
  }
  const nouveau = () => {
    const l = racine(), n = l.length ? vide(l[sel] || l[0]) : {};
    if (cle in n || !l.length) { const id = prompt('Identifiant du nouvel élément (lettres sans accent, chiffres, tirets) :'); if (!id) return;
      if (l.some(x => x[cle] === versId(id))) { dire('Cet identifiant existe déjà.', false); return; } n[cle] = versId(id); if ('nom' in n || !l.length) n.nom = id; }
    l.push(n); sel = l.length - 1; changer(def.fichier); dessinerListe(); dessinerFiche();
  };
  avantEnregistrer = () => { const ids = racine().map(x => x[cle]).filter(Boolean); const d = ids.find((x, i) => ids.indexOf(x) !== i); return d ? 'Deux éléments ont le même identifiant : ' + d : (def.verifier ? def.verifier(f.donnees) : ''); };
  z.append(el('h2', {class: 'titre'}, def.titre), def.aide ? el('p', {class: 'aide'}, def.aide) : '',
    el('div', {class: 'double'},
      el('div', {}, el('div', {class: 'outils'}, cherche), zl, el('div', {class: 'outils'},
        el('button', {class: 'b petit', onclick: nouveau}, '+ Nouveau'),
        el('button', {class: 'b gris petit', onclick: () => { const l = racine(); if (!l[sel]) return; const c = copie(l[sel]); if (cle in c) c[cle] = c[cle] + '-copie'; l.splice(sel + 1, 0, c); sel++; changer(def.fichier); dessinerListe(); dessinerFiche(); }}, 'Dupliquer'),
        el('button', {class: 'b gris petit', onclick: () => { const l = racine(); if (!l[sel] || !confirm('Supprimer « ' + resume(l[sel], sel) + ' » ?')) return; l.splice(sel, 1); sel = Math.max(0, sel - 1); changer(def.fichier); dessinerListe(); dessinerFiche(); }}, 'Supprimer'),
        el('button', {class: 'b gris petit', onclick: () => fenetreVersions(def.fichier, () => onglet(ongletCourant))}, 'Versions'))),
      zf));
  if (def.autres !== false) {      // les autres réglages du fichier (hors de la liste)
    const reste = Object.keys(f.donnees || {}).filter(k => !Array.isArray(f.donnees) && k !== (def.liste || '').split('.')[0] && !k.startsWith('_'));
    if (reste.length) { const o = {}; reste.forEach(k => { o[k] = f.donnees[k]; });
      const ctx2 = {change: () => { reste.forEach(k => { f.donnees[k] = o[k]; }); changer(def.fichier); }, redessiner: () => onglet(ongletCourant)};
      z.append(el('div', {class: 'carte'}, el('h2', {}, 'Les autres réglages de ' + def.fichier), objet(o, ctx2, 0))); }
  }
  dessinerListe(); dessinerFiche();
}

/* une page « tout le fichier en un formulaire » */
async function pageFichier(z, def) {
  const f = await ouvrir(def.fichier);
  const zf = el('div', {class: 'carte'});
  const ctx = {change: () => changer(def.fichier), redessiner: () => { zf.innerHTML = ''; zf.append(objet(f.donnees, ctx, 0)); }};
  z.append(el('h2', {class: 'titre'}, def.titre), def.aide ? el('p', {class: 'aide'}, def.aide) : '',
    el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => fenetreVersions(def.fichier, () => onglet(ongletCourant))}, 'Versions')), zf);
  ctx.redessiner();
}
