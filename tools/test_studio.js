// Essai du Studio IA (serveur/studio3d.js, studio3d_idees.js) sans navigateur :
//   node tools/test_studio.js <réponse de /api/admin/studio> <où écrire un décor inventé>      (lancé par tools/test_atelier.py)
// Tous les prompts de tous les modèles, et des milliers de décors au hasard ; finit par « 0 erreur(s) ».
'use strict';
const fs = require('fs'), path = require('path'), vm = require('vm');
const champs = {}, $ = id => champs[id] = champs[id] || {value: '', classList: {toggle() {}}};
const ctx = vm.createContext({console, $, esc: s => s, agir() {}, api() {}, toast() {}, Image: class {} /* les textures ne se chargent pas sans navigateur */, document: {querySelectorAll: () => []}});
const lire = f => fs.readFileSync(path.join(__dirname, '..', 'serveur', f), 'utf8');
vm.runInContext(['formes3d.js', 'studio3d_idees.js', 'studio3d.js'].map(lire).join('\n;') + '\n;globalThis.S = {ST, ST_AMB, ST_SORTES, ST_CIBLES, ST_STYLES, stPrompt, stNegatif, stInventer, stIdLibre, stLireRecette, stBornes, formesTriangles};', ctx);
const S = ctx.S, d = JSON.parse(fs.readFileSync(process.argv[2], 'utf8')); let erreurs = 0;
const verif = (souci, quoi) => { console.log((souci ? 'ECHEC ' : 'ok    ') + quoi + (souci ? ' : ' + souci : '')); if (souci) erreurs++; };
for (const g of ['animones', 'decors', 'meubles']) d[g].forEach(x => { x.genre = g; });
S.ST.donnees = d;

function prompts(liste) {
  for (const x of liste) for (const langue of ['fr', 'en']) for (const c of Object.keys(S.ST_CIBLES)) {
    $('st-langue').value = langue; $('st-style').value = 'jeu'; const p = S.stPrompt(x, c);
    if (/undefined|NaN|null|\[object/.test(p)) return `${x.id} (${c}, ${langue}) : ${p.match(/.{0,40}(undefined|NaN|null|\[object).{0,20}/)[0]}`;
    if (c === 'gen3d' && p.length > 600) return `${x.id} : ${p.length} signes`;
    if (!p.includes(langue === 'en' && x.nomEn ? x.nomEn : x.nom)) return `${x.id} (${c}) : sans son nom`; }
  return '';
}
for (const g of ['animones', 'decors', 'meubles']) verif(d[g].length ? prompts(d[g]) : 'liste vide', `prompts : ${d[g].length} ${g}`);

function idees() {
  let n = 0;
  for (const a of Object.keys(S.ST_AMB)) for (const s of Object.keys(S.ST_SORTES)) for (let k = 0; k < 12; k++) {
    const g = ++n * 7919, x = S.stInventer(g, a, s), b = S.stBornes(S.formesTriangles(x.formes, -1, false)), ou = `${x.id} (graine ${g})`;
    if (JSON.stringify(x) !== JSON.stringify(S.stInventer(g, a, s))) return ou + ' : pas le même deux fois';
    if (!/^[a-z0-9][a-z0-9-]{1,19}$/.test(x.id) || x.nom.length > 40) return ou + ' : nom trop long';
    if (x.formes.length < 2 || x.formes.length > 60) return ou + ` : ${x.formes.length} formes`;
    if (!b.every(Number.isFinite) || b[1] < -.3 || b[1] > .03 || b[4] < .2 || b[4] > 2.9 || b[3] - b[0] > 2.6 || b[5] - b[2] > 2.6) return ou + ' : taille ' + b.map(v => v.toFixed(2));
    S.stLireRecette(JSON.stringify(x.formes)); if (k < 2) { const p = prompts([x]); if (p) return p; } }
  return '';
}
verif(idees(), `décors inventés : ${Object.keys(S.ST_AMB).length} ambiances x ${Object.keys(S.ST_SORTES).length} sortes`);
verif(S.stLireRecette('Voici :\n```json\n[{"forme":"sphere","pos":[0,1,0],"taille":[1,1,1],"couleur":"#ff0000"}]\n```').length === 1 ? '' : 'pas lue', 'recette JSON lue au milieu du texte d\'une IA');
let refus = ''; try { S.stLireRecette('[{"forme":"sphere","pos":[0,1],"taille":[1,1,1],"couleur":"red"}]'); refus = 'acceptée'; } catch (e) { refus = ''; }
verif(refus, 'recette mal écrite refusée');
fs.writeFileSync(process.argv[3], JSON.stringify(S.stInventer(2026, 'fees', 'arbre')));
console.log(erreurs + ' erreur(s)'); process.exit(erreurs ? 1 : 0);
