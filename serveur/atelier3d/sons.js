/* sons.js : l'onglet Sons (comme celui d'Animone 2D) : les musiques (.ogg), les bruitages et les cris des Animones.
   Une musique choisie remplace celle que le jeu compose lui-même (jeu.json → musiques ; source/audio.h : sonsCharger) ;
   un bruitage envoyé remplace celui du jeu (sons/<nom>.ogg|wav), un cri celui de l'Animone (sons/cris/<id>.wav). */
'use strict';

/* un son lu par le navigateur (mp3, m4a, wav, ogg…) devient un petit .wav mono 22 kHz (6 s au plus, ou « secondes ») : le jeu sait le lire */
async function versWav(fichier, secondes = 6) {
  const ctx = new (window.AudioContext || window.webkitAudioContext)();
  const buf = await ctx.decodeAudioData(await fichier.arrayBuffer());
  const taux = 22050, n = Math.min(Math.ceil(buf.duration * taux), taux * secondes);
  const hors = new OfflineAudioContext(1, Math.max(1, n), taux);
  const src = hors.createBufferSource(); src.buffer = buf; src.connect(hors.destination); src.start();
  const d = (await hors.startRendering()).getChannelData(0);
  const out = new DataView(new ArrayBuffer(44 + d.length * 2));
  const ecrire = (o, s) => { for (let i = 0; i < s.length; i++) out.setUint8(o + i, s.charCodeAt(i)); };
  ecrire(0, 'RIFF'); out.setUint32(4, 36 + d.length * 2, true); ecrire(8, 'WAVE'); ecrire(12, 'fmt ');
  out.setUint32(16, 16, true); out.setUint16(20, 1, true); out.setUint16(22, 1, true); out.setUint32(24, taux, true);
  out.setUint32(28, taux * 2, true); out.setUint16(32, 2, true); out.setUint16(34, 16, true); ecrire(36, 'data'); out.setUint32(40, d.length * 2, true);
  for (let i = 0; i < d.length; i++) out.setInt16(44 + i * 2, Math.max(-1, Math.min(1, d[i])) * 32767, true);
  ctx.close();
  return new Blob([out.buffer], {type: 'audio/wav'});
}
const enDataURL = blob => new Promise(ok => { const r = new FileReader(); r.onload = () => ok(r.result); r.readAsDataURL(blob); });

PAGES.sons = async z => {
  const r = await api('atelier/sons'), t = Date.now();
  const envoyer = async (dossier, nom, blob, msg) => {
    if (aChanger().length && !confirm('Les choix de musiques ne sont pas enregistrés : la page va se recharger. Les oublier ?')) return;
    try { await api('atelier/sons', {action: 'envoyer', dossier, nom, data: await enDataURL(blob)}); dire(msg, true); onglet('sons'); } catch (e) { dire(e.message, false); } };
  const enWav = async f => { try { return await versWav(f); } catch (e) { dire('Ce son est illisible par le navigateur.', false); return null; } };
  const supprimer = (chemin, txt) => el('button', {class: 'b gris petit', onclick: async () => { if (!confirm(txt + ' ?')) return;
    try { await api('atelier/sons', {action: 'supprimer', chemin}); onglet('sons'); } catch (e) { dire(e.message, false); } }}, txt);
  const lecteur = src => el('audio', {controls: true, preload: 'none', src: src + '?t=' + t, style: 'height:2em'});

  // les musiques
  const nom = el('input', {type: 'text', placeholder: 'foret-calme'}), fic = el('input', {type: 'file', accept: '.ogg,audio/ogg',
    onchange: () => { const f = fic.files[0]; if (f && !nom.value) nom.value = versId(f.name.replace(/\.[a-z0-9]+$/i, '')); }});
  const jeu = await ouvrir('jeu.json'); jeu.donnees.musiques = jeu.donnees.musiques || {};
  const choix = jeu.donnees.musiques;
  const lignesMus = r.musiques.map(m => el('div', {class: 'outils'}, el('b', {style: 'flex:1'}, r.duJeu[m] || m), lecteur('/musiques/' + m + '.ogg'), r.duJeu[m] ? el('span', {class: 'aide'}, 'du jeu') : supprimer('musiques/' + m + '.ogg', 'Supprimer')));
  const lignesEmp = Object.entries(r.emplacements).filter(([k]) => ['titre', 'combat', 'victoire'].includes(k) || choix[k]).map(([k, n]) => el('div', {class: 'f-ligne'}, el('label', {}, n),
    el('select', {onchange: e => { if (e.target.value) choix[k] = e.target.value; else delete choix[k]; changer('jeu.json'); }},
      el('option', {value: ''}, 'celle du jeu'), ...r.musiques.map(m => el('option', {value: m, selected: choix[k] === m}, r.duJeu[m] || m)))));
  z.append(el('h2', {class: 'titre'}, 'Sons et musiques'),
    el('div', {class: 'carte'}, el('h2', {}, 'Les musiques'),
      el('p', {class: 'aide'}, 'Envoyer ici ses propres musiques (.ogg, Ogg Vorbis), puis les choisir : par lieu, saison, heure et temps dans « Ambiances et musiques », pour l\'écran titre et les combats ci-dessous (« Enregistrer » en haut). ' +
        'Une carte peut aussi avoir sa musique à elle (champ « musique » de la carte). Pour convertir un mp3 : Audacity → Exporter → Ogg Vorbis. 6 Mo au plus.'),
      el('div', {class: 'outils'}, 'Nom', nom, fic, el('button', {class: 'b', onclick: () => { const f = fic.files[0]; if (!f) { dire('Choisissez un fichier .ogg.', false); return; }
        envoyer('musiques', versId(nom.value || f.name.replace(/\.[a-z0-9]+$/i, '')), f, 'Musique envoyée.'); }}, 'Envoyer la musique')),
      ...(lignesMus.length ? lignesMus : [el('p', {class: 'aide'}, 'Aucune musique pour l\'instant.')]),
      el('h2', {style: 'margin-top:1em'}, 'Quelle musique, quand ?'), ...lignesEmp,
        el('div', {class: 'outils'}, el('button', {class: 'b gris petit', onclick: () => onglet('ambiances')}, '🌬 La musique des villages, des routes, des saisons…')),
        el('p', {class: 'aide'}, 'Une musique choisie ici pour les villages, les routes, les bois ou la nuit passe avant les règles d\'« Ambiances et musiques » : remettre « celle du jeu » pour les suivre.')));

  // les bruitages
  const sons = new Map(r.sons.map(f => [f.replace(/\.(ogg|wav)$/, ''), f]));
  z.append(el('div', {class: 'carte'}, el('h2', {}, 'Les bruitages'),
    el('p', {class: 'aide'}, 'Chaque bruitage peut être remplacé par un petit son (mp3, wav, ogg, m4a… : l\'atelier le convertit en .wav). Court : 6 secondes au plus.'),
    el('table', {class: 't'}, ...Object.entries(r.bruitages).map(([k, n]) => el('tr', {}, el('td', {}, n),
      el('td', {}, sons.has(k) ? lecteur('/sons/' + sons.get(k)) : el('span', {class: 'aide'}, 'celui du jeu')),
      el('td', {style: 'white-space:nowrap'}, sons.has(k) ? supprimer('sons/' + sons.get(k), 'Remettre celui du jeu') : '', ' ',
        el('label', {class: 'b gris petit'}, 'Choisir un son…', el('input', {type: 'file', accept: 'audio/*', hidden: true, onchange: async e => {
          const b = await enWav(e.target.files[0]); if (b) envoyer('sons', k, b, 'Bruitage remplacé.'); }}))))))));

  // les cris
  const esp = el('select', {}, ...IDX.animones.map(a => el('option', {value: a.id}, a.nom))), crif = el('input', {type: 'file', accept: 'audio/*'});
  z.append(el('div', {class: 'carte'}, el('h2', {}, 'Les cris des Animones'),
    el('p', {class: 'aide'}, 'Chaque Animone a un cri composé par le jeu (trois notes tirées de son nom, dans le timbre de son type). On peut le remplacer par un vrai son : on l\'entend dans l\'Animopédia, au début des combats et au Duel.'),
    el('div', {class: 'outils'}, esp, crif, el('button', {class: 'b', onclick: async () => { const f = crif.files[0]; if (!f) { dire('Choisissez un son.', false); return; }
      const b = await enWav(f); if (b) envoyer('cris', esp.value, b, 'Cri envoyé.'); }}, 'Envoyer le cri')),
    ...(r.cris.length ? r.cris.map(f => { const id = f.replace(/\.(ogg|wav)$/, '');
      return el('div', {class: 'outils'}, el('b', {style: 'flex:1'}, nomAnimone(id)), lecteur('/sons/cris/' + f), supprimer('sons/cris/' + f, 'Remettre celui du jeu')); })
      : [el('p', {class: 'aide'}, 'Aucun : tous les cris sont ceux du jeu.')])));
};
