/* assistant.js : l'onglet ✨ Assistant de l'atelier 3D (proposition 15 de steve, 2026-12-21).
   On décrit en une phrase une quête, un dresseur, un habitant, un objet ou une attaque ; l'assistant prépare la fiche JSON
   (serveur3d.py, assistant_api : avec une clé API Claude, le NAS la demande lui-même ; sans clé, on copie le texte dans
   n'importe quelle IA et on colle sa réponse). On la relit, on la corrige, puis « Ajouter » l'écrit en brouillon. */
'use strict';
const ASS_NOMS = {quete: '📜 Une quête', dresseur: '⚔ Un dresseur', habitant: '🧑 Un habitant', objet: '🎒 Un objet', attaque: '💥 Une attaque'};
const ASS_EX = {quete: 'Une petite quête à Bourg-Trèfle : retrouver les trois baies dorées perdues par Mamie Rose, récompense une Super Bulle.',
  dresseur: 'Une dresseuse de la route 1 qui aime les Animones Feuille, niveau 6 à 8, un peu taquine.',
  habitant: 'Un vieux pêcheur qui raconte une légende sur le lac et donne un conseil pour pêcher.',
  objet: 'Une baie qui soigne 40 PV et guérit le poison, vendue 300 pièces.',
  attaque: 'Une attaque Eau de puissance 60 qui peut baisser la vitesse de la cible.'};
PAGES.assistant = async z => {
  const e = await api('atelier/assistant', {action: 'etat'});
  let sorte = 'quete', fiche = null;
  const choix = el('div', {class: 'outils'});
  const demande = el('textarea', {rows: 3, style: 'width:100%', placeholder: ASS_EX.quete});
  const zoneRep = el('div'), zoneCle = el('div');
  const dessinerChoix = () => { choix.innerHTML = '';
    for (const [k, v] of Object.entries(ASS_NOMS)) choix.append(el('button', {class: 'b petit' + (k === sorte ? '' : ' gris'), onclick: () => { sorte = k; demande.placeholder = ASS_EX[k]; dessinerChoix(); }}, v)); };
  dessinerChoix();
  function montrer(r) {
    fiche = r.fiche; zoneRep.innerHTML = '';
    const ta = el('textarea', {rows: 16, style: 'width:100%;font-family:monospace;font-size:.85em'}); ta.value = JSON.stringify(fiche, null, 1);
    const pose = sorte === 'dresseur' || sorte === 'habitant';
    const carte = el('input', {type: 'text', list: 'dl-cartes', placeholder: 'carte (ex. route-1)'}), x = el('input', {type: 'number', value: 5, style: 'width:5em'}), y = el('input', {type: 'number', value: 5, style: 'width:5em'});
    zoneRep.append(el('div', {class: 'carte'}, el('h2', {}, 'La fiche proposée'),
      r.soucis.length ? el('div', {class: 'err'}, ...r.soucis.map(s => el('div', {}, '⚠ ' + s))) : el('p', {class: 'ok'}, '✔ Tous les ids existent.'),
      el('p', {class: 'aide'}, 'Corrigez ce que vous voulez avant d\'ajouter. Elle sera en brouillon : « Publier » pour les joueurs.'), ta,
      pose ? el('div', {class: 'outils'}, 'Sur la carte', carte, 'à la case x', x, 'y', y) : '',
      el('div', {class: 'outils'}, el('button', {class: 'b', onclick: async () => {
        let f; try { f = JSON.parse(ta.value); } catch (x2) { return dire('Ce JSON n\'est pas valide : ' + x2.message, false); }
        try { const a = await api('atelier/assistant', {action: 'ajouter', sorte, fiche: f, carte: carte.value, x: +x.value, y: +y.value});
          dire('Ajouté dans ' + a.fichier + ' (brouillon : à publier).', true); if (typeof publierMaj === 'function') publierMaj(); chargerIndex().catch(() => {}); } catch (x2) { dire(x2.message, false); } }}, 'Ajouter au jeu'))));
  }
  const coller = el('textarea', {rows: 5, style: 'width:100%', placeholder: 'Collez ici la réponse de l\'IA…'});
  const sansCle = el('div', {class: 'carte', hidden: e.cle}, el('h2', {}, 'Sans clé API'),
    el('p', {class: 'aide'}, '« Copier le texte pour une IA », collez-le dans Claude, ChatGPT…, puis collez sa réponse ici.'), coller,
    el('div', {class: 'outils'}, el('button', {class: 'b gris', onclick: async () => {
      try { montrer(await api('atelier/assistant', {action: 'lire', sorte, texte: coller.value})); } catch (x) { dire(x.message, false); } }}, 'Lire la réponse')));
  const generer = el('button', {class: 'b', onclick: async () => {
    generer.disabled = true; generer.textContent = 'L\'assistant écrit…';
    try { montrer(await api('atelier/assistant', {action: 'generer', sorte, demande: demande.value || demande.placeholder})); } catch (x) { dire(x.message, false); }
    generer.disabled = false; generer.textContent = '✨ Écrire la fiche'; }}, '✨ Écrire la fiche');
  generer.hidden = !e.cle;
  const copier = el('button', {class: 'b gris', onclick: async () => {
    try { const r = await api('atelier/assistant', {action: 'prompt', sorte, demande: demande.value || demande.placeholder});
      await navigator.clipboard.writeText(r.prompt).catch(() => {}); coller.focus();
      dire('Texte copié : collez-le dans une IA, puis sa réponse ci-dessous.', true); } catch (x) { dire(x.message, false); } }}, 'Copier le texte pour une IA');
  // la clé API (gardée sur le NAS, jamais renvoyée)
  const cle = el('input', {type: 'password', placeholder: 'sk-ant-…', style: 'flex:1'});
  zoneCle.append(el('div', {class: 'carte'}, el('h2', {}, 'Clé API Claude'),
    el('p', {class: 'aide'}, (e.cle ? '✔ Une clé est réglée : le NAS demande lui-même à Claude (' + e.modele + '). ' : 'Pas de clé : on passe par le copier-coller. ') +
      'Une clé se crée sur console.anthropic.com (API keys) ; elle reste sur le NAS (donnees/assistant.json).'),
    el('div', {class: 'outils'}, cle, el('button', {class: 'b gris', onclick: async () => { try { await api('atelier/assistant', {action: 'cle', cle: cle.value}); onglet('assistant'); } catch (x) { dire(x.message, false); } }}, 'Enregistrer'),
      e.cle ? el('button', {class: 'b gris', onclick: async () => { await api('atelier/assistant', {action: 'cle', cle: ''}); onglet('assistant'); }}, 'Effacer') : '')));
  z.append(el('h2', {class: 'titre'}, '✨ Assistant de contenu'),
    el('p', {class: 'aide'}, 'Décrivez en une phrase ce que vous voulez : l\'assistant prépare la fiche, avec les vrais ids du jeu. Rien ne change pour les joueurs avant « Publier ».'),
    el('div', {class: 'carte'}, choix, demande, el('div', {class: 'outils'}, generer, copier)), sansCle, zoneRep, zoneCle);
};
