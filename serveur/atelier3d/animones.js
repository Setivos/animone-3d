/* animones.js : l'onglet Animones (contenu/animones/<id>.json) : fiche, stats, types, talent, évolution, attaques apprises */
'use strict';
PAGES.animones = async z => {
  let filtre = '', id = (location.hash.split('/')[1]) || (IDX.animones[0] || {}).id, f = null, chemin = '';
  const zl = el('div', {class: 'liste'}), zf = el('div', {class: 'carte'});
  const typeCoul = t => (IDX.typesCouleurs || {})[t] || '#ccc';
  function dessinerListe() {
    zl.innerHTML = '';
    for (const a of IDX.animones) {
      const t = ('#' + a.numero + ' ' + a.nom + ' ' + a.id + ' ' + a.types.join(' ')).toLowerCase();
      if (filtre && !t.includes(filtre)) continue;
      zl.append(el('div', {class: 'el' + (a.id === id ? ' sel' : ''), onclick: () => choisir(a.id)},
        ...a.types.map(x => el('span', {class: 'pastille', style: 'background:' + typeCoul(x)})), '#' + a.numero + ' ' + a.nom));
    }
  }
  async function choisir(n) {
    if (f && f.change && !confirm('Les changements de ' + f.donnees.nom + ' ne sont pas enregistrés. Les oublier ?')) return;
    if (chemin) delete OUVERTS[chemin];
    id = n; chemin = 'animones/' + id + '.json'; f = await ouvrir(chemin); majEtat();
    dessinerListe(); dessinerFiche();
  }
  const ch = () => { changer(chemin); };
  const ligne = (t, ...x) => el('div', {class: 'f-ligne'}, el('label', {}, t), el('div', {}, ...x));
  function dessinerFiche() {
    const a = f.donnees; zf.innerHTML = '';
    const total = el('b');
    const majTotal = () => { const s = a.stats; total.textContent = 'Total : ' + (s.pv + s.atq + s.def + s.vit); };
    const barre = k => { const b = el('div', {style: 'height:8px;border-radius:4px;background:#e8743b;width:' + Math.min(100, a.stats[k] / 1.5) + '%'});
      return el('div', {style: 'display:flex;gap:.5em;align-items:center'}, el('input', {type: 'number', min: 1, max: 255, value: a.stats[k], style: 'width:6em',
        oninput: e => { const n = parseInt(e.target.value); if (n > 0) { a.stats[k] = n; b.style.width = Math.min(100, n / 1.5) + '%'; majTotal(); ch(); } }}), el('div', {style: 'flex:1;background:#f3ece0;border-radius:4px'}, b)); };
    const typeSel = i => el('select', {onchange: e => { const v = e.target.value; if (v) a.types[i] = v; else a.types.splice(i, 1); a.types = a.types.filter(Boolean); ch(); dessinerFiche(); }},
      i ? el('option', {value: ''}, '(aucun)') : null, ...IDX.types.map(t => el('option', {value: t, selected: a.types[i] === t}, t)));
    // l'évolution : rien, à un niveau, avec l'amitié, ou avec un objet
    const evo = a.evolution, sorte = !evo ? '' : 'niveau' in evo ? 'niveau' : 'amitie' in evo ? 'amitie' : 'objet' in evo ? 'objet' : '';
    const zevo = el('div', {class: 'outils', style: 'margin:0'},
      el('select', {onchange: e => { const s = e.target.value; a.evolution = s ? {[s]: s === 'objet' ? '' : s === 'amitie' ? 200 : 16, vers: (evo && evo.vers) || ''} : null; ch(); dessinerFiche(); }},
        ...[['', 'n\'évolue pas'], ['niveau', 'au niveau'], ['amitie', 'avec l\'amitié'], ['objet', 'avec un objet']].map(([v, t]) => el('option', {value: v, selected: v === sorte}, t))));
    if (evo && sorte) zevo.append(sorte === 'objet' ? el('input', {type: 'text', list: 'dl-objets', value: evo.objet, oninput: e => { evo.objet = e.target.value; ch(); }})
      : el('input', {type: 'number', value: evo[sorte], style: 'width:6em', oninput: e => { evo[sorte] = parseInt(e.target.value) || 0; ch(); }}),
      ' → ', el('input', {type: 'text', list: 'dl-animones', value: evo.vers, placeholder: 'en quel Animone', oninput: e => { evo.vers = e.target.value; ch(); }}),
      IDX.animones.some(x => x.id === evo.vers) ? el('button', {class: 'b gris petit', onclick: () => choisir(evo.vers)}, 'Voir') : el('span', {class: 'err'}, ' inconnu'));
    // les attaques apprises
    const zatt = el('div', {class: 'f-tab'});
    const dessinerAtt = () => { zatt.innerHTML = '';
      a.attaques.forEach((x, i) => { const at = IDX.attaques.find(y => y.id === x.id);
        zatt.append(el('div', {class: 'outils', style: 'margin:.15em 0'}, 'Niv.', el('input', {type: 'number', min: 1, max: 100, value: x.niveau, style: 'width:5em', onchange: e => { x.niveau = parseInt(e.target.value) || 1; a.attaques.sort((p, q) => p.niveau - q.niveau); ch(); dessinerAtt(); }}),
          el('input', {type: 'text', list: 'dl-attaques', value: x.id, oninput: e => { x.id = e.target.value; ch(); }}),
          at ? el('span', {class: 'aide'}, at.nom + ' (' + at.type + ')') : el('span', {class: 'err'}, 'inconnue'),
          el('button', {class: 'b gris petit', onclick: () => { a.attaques.splice(i, 1); ch(); dessinerAtt(); }}, '✕'))); });
      zatt.append(el('button', {class: 'b gris petit', onclick: () => { const n = a.attaques.length ? a.attaques[a.attaques.length - 1].niveau + 4 : 1; a.attaques.push({niveau: n, id: ''}); ch(); dessinerAtt(); }}, '+ Attaque'));
    };
    dessinerAtt(); majTotal();
    const autres = {}; const connus = ['numero', 'id', 'nom', 'types', 'description', 'stats', 'capture', 'xp', 'talent', 'attaques', 'echelle', 'squelette', 'modele', 'genere', 'evolution'];
    Object.keys(a).filter(k => !connus.includes(k)).forEach(k => { autres[k] = a[k]; });
    zf.append(el('div', {style: 'display:flex;gap:1em;align-items:center'},
        el('img', {src: '/animones2d/' + id + '.png?' + Date.now(), style: 'width:110px;height:110px;object-fit:contain;background:#fff8ec;border-radius:.6em', alt: ''}),
        el('div', {}, el('h2', {style: 'margin:0'}, '#' + a.numero + ' ' + a.nom), el('div', {class: 'aide'}, id + (a.genere ? ' · modèle fait par le générateur' : ' · modèle fait à la main')),
          el('div', {class: 'outils'}, el('a', {class: 'b gris petit', href: '/admin#modeles'}, 'Modèle 3D…'),
            el('button', {class: 'b gris petit', onclick: () => fenetreVersions(chemin, () => { delete OUVERTS[chemin]; f = null; choisir(id); })}, 'Versions')))),
      ligne('Nom', el('input', {type: 'text', value: a.nom, oninput: e => { a.nom = e.target.value; ch(); }})),
      ligne('Numéro', el('input', {type: 'number', value: a.numero, oninput: e => { a.numero = parseInt(e.target.value) || 0; ch(); }})),
      ligne('Types', typeSel(0), ' ', typeSel(1)),
      ligne('Description', el('textarea', {rows: 3, oninput: e => { a.description = e.target.value; ch(); }}, a.description)),
      ligne('PV', barre('pv')), ligne('Attaque', barre('atq')), ligne('Défense', barre('def')), ligne('Vitesse', barre('vit')), ligne('', total),
      ligne('Capture', el('input', {type: 'number', min: 1, max: 255, value: a.capture, oninput: e => { a.capture = parseInt(e.target.value) || 45; ch(); }}), el('span', {class: 'aide'}, ' (plus c\'est haut, plus il vient facilement : 3 à 255)')),
      ligne('XP donnée', el('input', {type: 'number', value: a.xp, oninput: e => { a.xp = parseInt(e.target.value) || 0; ch(); }})),
      ligne('Talent', el('select', {onchange: e => { a.talent = e.target.value; ch(); }}, ...TALENTS.map(t => el('option', {value: t, selected: a.talent === t}, t || '(aucun)')))),
      ligne('Évolution', zevo),
      ligne('Attaques apprises', zatt),
      ligne('Taille', el('input', {type: 'number', step: 0.05, min: 0.1, max: 5, value: a.echelle, oninput: e => { a.echelle = parseFloat(e.target.value) || 1; ch(); }}), el('span', {class: 'aide'}, ' (1 = environ 1 m)')),
      ligne('Squelette', el('select', {onchange: e => { a.squelette = e.target.value; ch(); }}, ...['bipede', 'quadrupede', 'oiseau'].map(t => el('option', {selected: a.squelette === t}, t)))));
    if (Object.keys(autres).length) zf.append(el('h3', {}, 'Autres champs'), objet(autres, {change: () => { Object.assign(a, autres); ch(); }, redessiner: dessinerFiche}, 0));
  }
  avantEnregistrer = () => {
    if (!f) return '';
    const a = f.donnees;
    if (!a.nom.trim()) return 'Il faut un nom.';
    const mauvaise = a.attaques.find(x => !IDX.attaques.some(y => y.id === x.id)); if (mauvaise) return 'Attaque inconnue : « ' + mauvaise.id + ' ».';
    if (a.evolution && !IDX.animones.some(x => x.id === a.evolution.vers)) return 'L\'évolution va vers un Animone inconnu.';
    return '';
  };
  apresEnregistrer = async () => { await chargerIndex(); dessinerListe(); };
  z.append(el('h2', {class: 'titre'}, 'Animones'),
    el('p', {class: 'aide'}, 'La fiche de chaque Animone. Ses formes 3D se changent dans l\'éditeur des modèles 3D.'),
    el('div', {class: 'double'}, el('div', {},
      el('div', {class: 'outils'}, el('input', {type: 'search', placeholder: 'Chercher (nom, numéro, type)…', oninput: e => { filtre = e.target.value.toLowerCase(); dessinerListe(); }})),
      zl,
      el('div', {class: 'outils'}, el('button', {class: 'b petit', onclick: async () => {
        const nom = prompt('Nom du nouvel Animone :'); if (!nom) return;
        try { const r = await api('atelier/animone_nouveau', {id: versId(nom), nom, depuis: id}); await chargerIndex(); dire(nom + ' créé (copié de ' + nomAnimone(id) + ' pour commencer).', true); f = null; choisir(r.id); }
        catch (e) { dire(e.message, false); } }}, '+ Nouvel Animone'))),
      zf));
  if (id) await choisir(id);
};
