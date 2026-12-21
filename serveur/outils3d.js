/* outils3d.js : petits outils communs à l'admin (admin.html) et à l'atelier (atelier3d/) : la différence entre deux textes
   (Publier, Versions d'un fichier). Servi par serveur3d.py sous /admin/outils3d.js. */
'use strict';
function escD(s) { return String(s == null ? '' : s).replace(/[&<>"']/g, c => ({'&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'}[c])); }
// la différence entre deux textes, ligne par ligne (plus longue sous-suite commune ; les gros fichiers : seulement autour des changements)
function diffLignes(a, b) {
  a = (a || '').split('\n'); b = (b || '').split('\n');
  let d = 0; while (d < a.length && d < b.length && a[d] == b[d]) d++;
  let fa = a.length, fb = b.length; while (fa > d && fb > d && a[fa - 1] == b[fb - 1]) { fa--; fb--; }
  const A = a.slice(d, fa), B = b.slice(d, fb), out = [];
  for (let k = Math.max(0, d - 3); k < d; k++) out.push(['=', a[k]]);
  if (A.length * B.length > 4e6) { A.forEach(l => out.push(['-', l])); B.forEach(l => out.push(['+', l])); }
  else {
    const L = Array.from({length: A.length + 1}, () => new Uint32Array(B.length + 1));
    for (let i = A.length - 1; i >= 0; i--) for (let j = B.length - 1; j >= 0; j--) L[i][j] = A[i] == B[j] ? L[i + 1][j + 1] + 1 : Math.max(L[i + 1][j], L[i][j + 1]);
    let i = 0, j = 0;
    while (i < A.length || j < B.length) {
      if (i < A.length && j < B.length && A[i] == B[j]) { out.push(['=', A[i]]); i++; j++; }
      else if (j < B.length && (i >= A.length || L[i][j + 1] >= L[i + 1][j])) out.push(['+', B[j++]]);
      else out.push(['-', A[i++]]);
    }
  }
  for (let k = fa; k < Math.min(a.length, fa + 3); k++) out.push(['=', a[k]]);
  return out;
}
function diffHTML(a, b) {
  const l = diffLignes(a, b), C = {'+': 'background:#e3f3e7;color:#22663a', '-': 'background:#fde3dc;color:#9b2f1e', '=': 'color:#8a8094'};
  const garde = l.map((x, k) => l.slice(Math.max(0, k - 3), k + 4).some(y => y[0] != '='));   // les lignes pareilles loin d'un changement sont repliées
  let h = '', saut = false;
  l.forEach((x, k) => { if (garde[k]) { h += '<div style="' + C[x[0]] + '">' + x[0] + ' ' + escD(x[1]) + '</div>'; saut = false; } else if (!saut) { h += '<div class="leg">…</div>'; saut = true; } });
  return l.some(x => x[0] != '=') ? h : '<div class="leg">Pas de différence de texte.</div>';
}
if (typeof module !== 'undefined') module.exports = {diffLignes, diffHTML};
