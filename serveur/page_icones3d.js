// page_icones3d.js : la page « Icônes » (admin, et atelier par le même menu ; demande de steve, 2026-12-23).
// Toutes les icônes du jeu : les objets, les menus, et celle de chaque type d'objet (pour un objet qui n'a pas la sienne).
// Une icône est une recette (forme, couleurs, petit signe, visage) de contenu/icones3d.json, dessinée par icones3d.js ; la page
// enregistre la recette et son image contenu/icones/<nom>.png, la seule que lit le jeu (source/icones.h). On peut aussi importer
// un PNG (« image » : true). « origine » garde la première recette d'une icône changée ici, pour la remettre.
// Un meuble (ou un poisson, un insecte du musée) n'a pas besoin d'icône : le jeu photographie son modèle 3D.
'use strict';
const IQ = {j: null, version: '', objets: [], l: [], sel: '', r: null, sale: false, cherche: '', groupe: 'objets', vu: {}};
const IQ_GROUPES = [['objets', 'Objets'], ['menus', 'Menus'], ['types', 'Types d\'objets'], ['manque', 'Sans icône'], ['meubles', 'Meubles']];
const iqMeuble = o => o.type === 'meuble' || o.type === 'faune';
/* la liste : {cle: le nom du fichier, nom: affiché, g: le groupe dans le fichier, id} */
function iqListe() {
  const L = [], J = IQ.j;
  for (const o of IQ.objets) L.push({cle: o.id, nom: o.nom || o.id, g: 'objets', id: o.id, o, r: J.objets[o.id]});
  if (!J.objets.bulle || !IQ.objets.some(o => o.id === 'bulle')) L.unshift({cle: 'bulle', nom: 'Bulle', g: 'objets', id: 'bulle', o: {id: 'bulle', nom: 'Bulle', type: 'capture'}, r: J.objets.bulle});
  for (const m in J.menus) L.push({cle: 'ui-' + m, nom: IQ_MENUS[m] || m.replace(/-/g, ' '), g: 'menus', id: m, r: J.menus[m]});
  for (const t in J.types) L.push({cle: 'type-' + t, nom: 'Type ' + t, g: 'types', id: t, r: J.types[t]});
  IQ.l = L;
}
const IQ_MENUS = {jouer: 'Jouer (écran titre)', nouvelle: 'Nouvelle partie', quitter: 'Quitter', nom: 'Changer le nom', serveur: 'Partie sur le serveur', 'serveur-coupe': 'Serveur injoignable', switch: 'Partie sur la Switch', telephone: 'Partie sur le téléphone', ordinateur: 'Partie sur l\'ordinateur', cadenas: 'Partie à code', equipe: 'Équipe', sac: 'Sac', pedia: 'Animopédia', carnet: 'Carnet', carte: 'Carte', monture: 'Monture', joueurs: 'Qui joue ?', sauver: 'Sauvegarder', options: 'Options', decorer: 'Décorer',
  album: 'Album photo', succes: 'Succès', attaque: 'Attaque (combat)', fuite: 'Fuite (combat)', piece: 'Pièces', quete: 'Quête', coeur: 'Cœur', badges: 'Badges', etabli: 'Établi', apparence: 'Mon apparence', aventures: 'Aventures',
  recettes: 'Recettes', nature: 'Carnet nature', cartes: 'Cartes', duo: 'Jouer à deux', plus: 'Plus', competences: 'Compétences', collections: 'Collections', tout: 'Sac : Tout', soins: 'Sac : Soins', bulles: 'Sac : Bulles', divers: 'Sac : Divers',
  jardin: 'Sac : Jardin', maison: 'Sac : Maison', tresors: 'Sac : Trésors', inconnu: 'Objet inconnu', soleil: 'Le jour', lune: 'La nuit', cuisine: 'Cuisine', couture: 'Couture'};
const iqDans = e => { const q = IQ.cherche.toLowerCase(), g = IQ.groupe;
  if (q) return (e.nom + ' ' + e.cle).toLowerCase().includes(q);
  if (g === 'manque') return e.g === 'objets' && !iqMeuble(e.o) && !e.r;
  if (g === 'meubles') return e.g === 'objets' && iqMeuble(e.o);
  return e.g === g && !(g === 'objets' && iqMeuble(e.o)); };
const iqManque = () => IQ.l.filter(e => e.g === 'objets' && !iqMeuble(e.o) && !e.r);
const iqImage = e => e.r && !e.r.image ? 'data:image/svg+xml,' + encodeURIComponent(icSVG(e.r, 96)) : e.r ? '/icones/' + encodeURIComponent(e.cle) + '.png?v=' + (IQ.vu[e.cle] || 0) : '';

async function iconesCharger() {
  iqSection(); if (IQ.sale) return;
  const [i, o] = await Promise.all(['icones3d.json', 'objets.json'].map(chemin => api('atelier/lire', {chemin})));
  IQ.j = i.donnees; IQ.version = i.version; IQ.objets = o.donnees.objets || [];
  for (const k of ['objets', 'menus', 'types', 'origine']) IQ.j[k] = IQ.j[k] || {};
  iqListe(); iqDessiner(); iqChoisir(IQ.sel || 'bulle');
}
function iqSection() {
  const z = $('p-icones'); if (z.dataset.pret) return; z.dataset.pret = 1;
  z.innerHTML = `<style>#p-icones .iq { display:grid; grid-template-columns:minmax(300px,1fr) minmax(320px,460px); gap:1em; align-items:start; } @media (max-width:900px) { #p-icones .iq { grid-template-columns:1fr; } }
      .iq-g { display:grid; grid-template-columns:repeat(auto-fill,minmax(88px,1fr)); gap:6px; max-height:68vh; overflow:auto; padding:4px; }
      .iq-g button { background:#fff8ea; color:#5b3a29; border:2px solid #e5cda8; border-radius:14px; padding:4px; font-size:11px; line-height:1.15; min-height:98px; cursor:pointer; overflow:hidden; } .iq-g button.sel { border-color:#f2845c; background:#fff1d9; }
      .iq-g img { width:60px; height:60px; display:block; margin:0 auto 2px; object-fit:contain; } .iq-g .vide { font-size:32px; height:60px; line-height:60px; opacity:.4; }
      .iq-vue { background:#fff1d9; border-radius:18px; text-align:center; padding:10px; } .iq-vue img { width:180px; height:180px; object-fit:contain; } .iq-vue img.p { width:48px; height:48px; margin-left:16px; }
      .iq-f { display:grid; grid-template-columns:repeat(auto-fill,minmax(52px,1fr)); gap:4px; max-height:190px; overflow:auto; } .iq-f button { padding:2px; background:#fff8ea; border:2px solid #e5cda8; border-radius:10px; cursor:pointer; } .iq-f button.sel { border-color:#f2845c; } .iq-f img { width:42px; height:42px; display:block; margin:auto; }</style>
    <div class="carte"><div class="ligne">${IQ_GROUPES.map(([g, n]) => `<button class="b gris petit" data-iq-g="${g}">${n}</button>`).join('')}
      <input id="iq-cherche" placeholder="Chercher une icône" style="flex:1; min-width:160px"><button class="b" id="iq-manque"></button></div>
      <p class="leg">Les images des objets et des menus dans le jeu. Une fois enregistré, c'est un brouillon : « Publier » l'envoie aux joueurs. Un meuble montre son modèle 3D tout seul.</p></div>
    <div class="iq"><div class="carte"><div class="iq-g" id="iq-liste"></div></div><div class="carte" id="iq-fiche"></div></div>`;
  z.querySelectorAll('[data-iq-g]').forEach(b => b.onclick = () => { IQ.groupe = b.dataset.iqG; IQ.cherche = $('iq-cherche').value = ''; iqDessiner(); });
  $('iq-cherche').oninput = e => { IQ.cherche = e.target.value.trim(); iqDessiner(); };
  $('iq-manque').onclick = () => agir($('iq-manque'), iqCreerManquantes);
  window.addEventListener('beforeunload', e => { if (IQ.sale) { e.preventDefault(); e.returnValue = ''; } });
}
function iqDessiner() {
  document.querySelectorAll('[data-iq-g]').forEach(b => b.classList.toggle('gris', IQ.cherche !== '' || b.dataset.iqG !== IQ.groupe));
  const n = iqManque().length; $('iq-manque').classList.toggle('cache', !n); $('iq-manque').textContent = `Dessiner les ${n} qui manquent`;
  const L = IQ.l.filter(iqDans);
  $('iq-liste').innerHTML = L.map(e => `<button data-iq="${esc(e.cle)}" class="${e.cle === IQ.sel ? 'sel' : ''}">${e.r ? `<img src="${iqImage(e)}" alt="" loading="lazy">` : `<div class="vide">${iqMeuble(e.o || {}) ? '🪑' : '?'}</div>`}${esc(e.nom)}</button>`).join('')
    || '<p class="leg">Rien ici.</p>';
  $('iq-liste').querySelectorAll('[data-iq]').forEach(b => b.onclick = () => iqChoisir(b.dataset.iq));
}
function iqChoisir(cle) {
  if (cle !== IQ.sel && IQ.sale && !confirm('Oublier les changements de cette icône ?')) return;
  const e = IQ.l.find(x => x.cle === cle) || IQ.l[0]; if (!e) return;
  IQ.sel = e.cle; IQ.sale = false; IQ.r = e.r ? Object.assign({}, e.r) : null;
  document.querySelectorAll('[data-iq]').forEach(b => b.classList.toggle('sel', b.dataset.iq === IQ.sel)); iqFiche();
}
const iqCourante = () => IQ.l.find(e => e.cle === IQ.sel);
function iqFiche() {
  const e = iqCourante(), r = IQ.r, z = $('iq-fiche'), J = IQ.j, dessine = r && !r.image;
  const src = r ? iqImage({cle: e.cle, r}) : '';
  const formes = Object.keys(IC_FORMES).filter(f => f !== 'coeur' || true);
  const coul = (k, n) => { const d = {c1: IC_DEFAUT.c1, c2: IC_DEFAUT.c2, c3: IC_DEFAUT.c3, d1: '#ffd83f', d2: '#ffffff'}[k]; return `<label style="display:inline-block;margin-right:14px"><input type="checkbox" data-iq-on="${k}"${r[k] ? ' checked' : ''} title="garder la couleur de la forme"> ${n} <input type="color" data-iq-c="${k}" value="${esc(r[k] || d)}"></label>`; };
  z.innerHTML = `<h2>${esc(e.nom)}</h2><p class="leg"><code>${esc(e.cle)}</code>${e.o ? ', ' + esc(e.o.type || 'objet') : ''}</p>
    <div class="iq-vue">${r ? `<img src="${src}" alt=""><img class="p" src="${src}" alt="">` : `<p class="leg" style="padding:30px 0">${iqMeuble(e.o || {}) ? 'Son modèle 3D sert d\'icône. Tu peux quand même lui donner une image.' : 'Pas encore d\'icône : le jeu montre celle de son type.'}</p>`}</div>
    <div class="ligne" style="margin-top:.6em"><button class="b" id="iq-enr"${IQ.sale ? '' : ' disabled'}>Enregistrer</button><button class="b gris" id="iq-ann"${IQ.sale ? '' : ' disabled'}>Annuler</button>
      ${e.o ? '<button class="b gris" id="iq-prop">Proposer un dessin</button>' : ''}<button class="b gris" id="iq-imp">Importer un PNG</button>${J.origine[e.cle] ? '<button class="b gris" id="iq-orig">Remettre celle du jeu</button>' : ''}<input type="file" id="iq-fich" accept="image/*" class="cache"></div>
    ${r && r.image ? '<p class="leg">Image importée. « Proposer un dessin » ou choisir une forme la remplace.</p>' : ''}
    ${dessine ? `<h3>Couleurs</h3><p>${coul('c1', 'Première')}${coul('c2', 'Deuxième')}${coul('c3', 'Troisième')}</p>
      <p><label><input type="checkbox" id="iq-visage"${r.visage ? ' checked' : ''}> un petit visage</label>${IC_VISAGES[r.forme] ? '' : ' <span class="leg">(cette forme n\'en a pas prévu : il sera au milieu)</span>'}</p>` : ''}
    <h3>Forme</h3><input id="iq-fc" placeholder="Chercher une forme" style="width:100%"><div class="iq-f" id="iq-formes"></div>
    ${dessine ? `<h3>Petit signe dessus</h3><p><select id="iq-deco"><option value="">(aucun)</option>${formes.map(f => `<option value="${f}"${r.deco === f ? ' selected' : ''}>${esc(IC_NOMS[f] || f)}</option>`).join('')}</select> ${r.deco ? coul('d1', 'Couleur') + coul('d2', 'Deuxième') : ''}</p>` : ''}`;
  const change = () => { IQ.sale = true; const y = z.scrollTop; iqFiche(); z.scrollTop = y; };
  const vignettes = q => { $('iq-formes').innerHTML = formes.filter(f => !q || (f + ' ' + (IC_NOMS[f] || '')).toLowerCase().includes(q)).map(f =>
      `<button data-iq-f="${f}" title="${esc(IC_NOMS[f] || f)}" class="${r && r.forme === f ? 'sel' : ''}"><img alt="${esc(IC_NOMS[f] || f)}" loading="lazy" src="data:image/svg+xml,${encodeURIComponent(icSVG({forme: f, c1: dessine && r.c1 || undefined, c2: dessine && r.c2 || undefined, c3: dessine && r.c3 || undefined}, 48))}"></button>`).join('');
    $('iq-formes').querySelectorAll('[data-iq-f]').forEach(b => b.onclick = () => { IQ.r = Object.assign({c1: IC_DEFAUT.c1}, dessine ? r : {}, {forme: b.dataset.iqF}); delete IQ.r.image; IQ.fc = $('iq-fc').value; change(); }); };
  $('iq-fc').value = IQ.fc || ''; $('iq-fc').oninput = ev => vignettes(ev.target.value.trim().toLowerCase()); vignettes((IQ.fc || '').trim().toLowerCase());
  z.querySelectorAll('[data-iq-c]').forEach(i => i.onchange = () => { IQ.r[i.dataset.iqC] = i.value; change(); });
  z.querySelectorAll('[data-iq-on]').forEach(i => i.onchange = () => { const k = i.dataset.iqOn; if (i.checked) IQ.r[k] = z.querySelector(`[data-iq-c="${k}"]`).value; else delete IQ.r[k]; change(); });
  if ($('iq-visage')) $('iq-visage').onchange = ev => { if (ev.target.checked) IQ.r.visage = true; else delete IQ.r.visage; change(); };
  if ($('iq-deco')) $('iq-deco').onchange = ev => { if (ev.target.value) IQ.r.deco = ev.target.value; else { delete IQ.r.deco; delete IQ.r.d1; delete IQ.r.d2; } change(); };
  if ($('iq-prop')) $('iq-prop').onclick = () => { IQ.r = icDeviner(e.o); change(); };
  if ($('iq-orig')) $('iq-orig').onclick = () => { IQ.r = Object.assign({}, J.origine[e.cle]); change(); };
  $('iq-ann').onclick = () => { IQ.sale = false; iqChoisir(e.cle); };
  $('iq-imp').onclick = () => $('iq-fich').click();
  $('iq-fich').onchange = ev => { const f = ev.target.files[0]; if (f) agir($('iq-imp'), () => iqImporter(e, f)); };
  $('iq-enr').onclick = () => agir($('iq-enr'), async () => { await iqEcrire([[e, IQ.r, await icPNG(IQ.r)]]); IQ.sale = false; iqDessiner(); iqFiche(); toast(e.nom + ' : enregistrée en brouillon. « Publier » l\'enverra aux joueurs.'); });
}
const iqOctets = url => Uint8Array.from(atob(url.split(',')[1]), c => c.charCodeAt(0)).buffer;
/* [[élément, recette, image en data URL]] : les images d'abord, puis les recettes */
async function iqEcrire(L) {
  const l = await api('atelier/lire', {chemin: 'icones3d.json'}), J = l.donnees; for (const k of ['objets', 'menus', 'types', 'origine']) J[k] = J[k] || {};
  for (const [e, r, png] of L) {
    await api('envoyer?chemin=' + encodeURIComponent('icones/' + e.cle + '.png'), iqOctets(png), true);
    const vieux = J[e.g][e.id]; if (vieux && !vieux.image && !J.origine[e.cle]) J.origine[e.cle] = vieux;
    J[e.g][e.id] = e.r = Object.assign({}, r); IQ.vu[e.cle] = Date.now(); }
  IQ.version = (await api('atelier/ecrire', {chemin: 'icones3d.json', donnees: J, version: l.version})).version; IQ.j = J;
  if (typeof direAtelier === 'function') direAtelier();
}
async function iqCreerManquantes() {
  const L = []; for (const e of iqManque()) { const r = icDeviner(e.o); L.push([e, r, await icPNG(r)]); }
  await iqEcrire(L); iqDessiner(); iqFiche(); toast(`${L.length} icône(s) dessinée(s), en brouillon. Regarde-les : elles sont devinées d'après le nom.`);
}
/* une image importée : réduite à 160 x 160, centrée, sans la déformer */
async function iqImporter(e, f) {
  const url = URL.createObjectURL(f), im = await new Promise((ok, ko) => { const i = new Image(); i.onload = () => ok(i); i.onerror = () => ko(new Error('Image illisible.')); i.src = url; });
  const c = document.createElement('canvas'); c.width = c.height = 160; const k = Math.min(160 / im.width, 160 / im.height), g = c.getContext('2d'); g.imageSmoothingQuality = 'high';
  g.drawImage(im, 80 - im.width * k / 2, 80 - im.height * k / 2, im.width * k, im.height * k); URL.revokeObjectURL(url);
  await iqEcrire([[e, {image: true}, c.toDataURL('image/png')]]); IQ.r = {image: true}; IQ.sale = false; iqDessiner(); iqFiche(); toast(e.nom + ' : image importée, en brouillon.');
}
