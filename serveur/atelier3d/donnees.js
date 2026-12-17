/* donnees.js : « Tous les fichiers JSON », chacun en formulaire (formulaire.js) ou en JSON brut.
   Les pages du contenu sont celles de l'atelier d'Animone 2D : fiches.js, fiches_aventure.js, fiches_village.js, fiches_duel.js, fiches_vivant.js. */
'use strict';
PAGES.fichiers = async z => {
  z.append(el('h2', {class: 'titre'}, 'Tous les fichiers JSON'), el('p', {class: 'aide'}, 'Chaque fichier du contenu, en formulaire (ou en JSON brut).'));
  const t = el('table', {class: 't'});
  for (const c of IDX.fichiers) t.append(el('tr', {}, el('td', {}, c), el('td', {},
    el('button', {class: 'b gris petit', onclick: () => { PAGES._fichier = zz => pageFichier(zz, {titre: c, fichier: c}); onglet('_fichier'); }}, 'Formulaire'), ' ',
    el('button', {class: 'b gris petit', onclick: () => { PAGES._fichier = zz => pageBrut(zz, c); onglet('_fichier'); }}, 'JSON'), ' ',
    el('button', {class: 'b gris petit', onclick: () => fenetreVersions(c, () => {})}, 'Versions'))));
  z.append(el('div', {class: 'carte'}, t));
};
async function pageBrut(z, chemin) {
  const f = await ouvrir(chemin);
  const ta = el('textarea', {rows: 30, style: 'font-family:monospace;font-size:.85em', oninput: () => {
    try { f.donnees = JSON.parse(ta.value); err.textContent = ''; changer(chemin); } catch (e) { err.textContent = 'JSON pas valide : ' + e.message; } }}, JSON.stringify(f.donnees, null, 1));
  const err = el('p', {class: 'err'});
  z.append(el('h2', {class: 'titre'}, chemin + ' (JSON)'), err, ta);
}
