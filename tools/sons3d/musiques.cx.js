// musiques.cx.js — les musiques cosy du monde (steve, 2026-12-23 : « une ambiance par saison et par lieu »), écrites pour chirp
// (synthétiseur en JavaScript). Fabrication : tools/sons3d/fabriquer.sh → contenu/musiques/<nom>.ogg. Qui joue où et quand : contenu/sons3d.json.
// Une musique = une gamme, deux grilles d'accords (A et B, un accord par mesure), deux petits motifs, ses instruments. Forme : A B A' (24 mesures), en boucle.
const GAMMES = { majeur: [0, 2, 4, 5, 7, 9, 11], lydien: [0, 2, 4, 6, 7, 9, 11], mixo: [0, 2, 4, 5, 7, 9, 10], dorien: [0, 2, 3, 5, 7, 9, 10], mineur: [0, 2, 3, 5, 7, 8, 10], harmo: [0, 2, 3, 5, 7, 8, 11] }
const hz = (m) => 440 * 2 ** ((m - 69) / 12)
const alea = (g) => () => { g |= 0; g = (g + 0x6d2b79f5) | 0; let t = Math.imul(g ^ (g >>> 15), 1 | g); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296 }

// ------------------------------------------------------------ les instruments : (fréquence, durée, force, place gauche-droite) → des voix
const I = {
  boite: (f, d, v, p) => [tone({ wave: "fm", fm: { ratio: 4, index: 0.9, decay: 0.12 }, freq: f, dur: 0.05, env: [0.002, 0.03, 0.8, 1.1], vol: 0.2 * v, pan: p })],
  celesta: (f, d, v, p) => [tone({ wave: "fm", fm: { ratio: 3, index: 0.7, decay: 0.2 }, freq: f, dur: 0.08, env: [0.003, 0.05, 0.8, 0.8], vol: 0.2 * v, pan: p })],
  cloche: (f, d, v, p) => [tone({ wave: "fm", fm: { ratio: 3.5, index: 1.4, decay: 0.5 }, freq: f, dur: 0.1, env: [0.002, 0.1, 0.8, 1.9], vol: 0.15 * v, pan: p })],
  marimba: (f, d, v, p) => [tone({ wave: "sine", freq: f, dur: 0.05, env: [0.002, 0.05, 0.8, 0.38], vol: 0.34 * v, pan: p }), tone({ wave: "sine", freq: f * 3.9, dur: 0.01, env: [0.001, 0.02, 0.2, 0.05], vol: 0.07 * v, pan: p })],
  kalimba: (f, d, v, p) => [tone({ wave: "sine", freq: f, dur: 0.06, env: [0.002, 0.05, 0.8, 0.75], vol: 0.28 * v, pan: p }), tone({ wave: "sine", freq: f * 5.4, dur: 0.01, env: [0.001, 0.03, 0.2, 0.08], vol: 0.035 * v, pan: p }), tone({ wave: "triangle", freq: f * 2, dur: 0.04, env: [0.002, 0.05, 0.5, 0.2], vol: 0.04 * v, pan: p })],
  piano: (f, d, v, p) => [tone({ wave: "fm", fm: { ratio: 1, index: 1.1, decay: 0.35 }, freq: f, dur: Math.min(d, 1.4), env: [0.004, 0.7, 0.25, 0.35], vol: 0.2 * v, pan: p, tremolo: { rate: 4.2, depth: 0.12 } })],
  guitare: (f, d, v, p) => [tone({ wave: "triangle", freq: f, dur: 0.06, env: [0.003, 0.08, 0.75, 0.7], vol: 0.26 * v, pan: p, filter: { type: "lp", from: 3400, to: 700, q: 0.7 } }), tone({ wave: "saw", freq: f, dur: 0.02, env: [0.002, 0.05, 0.3, 0.16], vol: 0.06 * v, pan: p, filter: { type: "lp", cutoff: 1900, q: 0.7 } })],
  koto: (f, d, v, p) => [tone({ wave: "saw", freq: f * 1.012, to: f, slide: 0.05, dur: 0.03, env: [0.002, 0.08, 0.6, 0.7], vol: 0.12 * v, pan: p, filter: { type: "lp", from: 4200, to: 700, q: 0.9 } }), tone({ wave: "sine", freq: f, dur: 0.05, env: [0.002, 0.08, 0.7, 0.6], vol: 0.14 * v, pan: p })],
  flute: (f, d, v, p) => [tone({ wave: "sine", freq: f, dur: d * 0.92, env: [0.05, 0.12, 0.8, 0.16], vol: 0.21 * v, pan: p, vibrato: { rate: 4.8, depth: 0.13, delay: 0.25 } }), tone({ wave: "triangle", freq: f * 2, dur: d * 0.9, env: [0.06, 0.1, 0.5, 0.12], vol: 0.022 * v, pan: p }), noise({ color: "pink", dur: Math.min(d, 0.12), env: [0.02, 0.06, 0.2, 0.08], filter: { type: "bp", cutoff: Math.min(6000, f * 2.2), q: 2 }, vol: 0.035 * v, pan: p })],
  siffle: (f, d, v, p) => [tone({ wave: "sine", freq: f * 0.97, to: f, slide: 0.05, dur: d * 0.9, env: [0.03, 0.08, 0.85, 0.1], vol: 0.17 * v, pan: p, vibrato: { rate: 5.6, depth: 0.2, delay: 0.18 } })],
  clarinette: (f, d, v, p) => [tone({ wave: "square", freq: f, dur: d * 0.92, env: [0.035, 0.1, 0.8, 0.12], vol: 0.13 * v, pan: p, filter: { type: "lp", cutoff: Math.min(2400, f * 3.2), q: 0.7 }, vibrato: { rate: 4.6, depth: 0.08, delay: 0.3 } })],
  accordeon: (f, d, v, p) => [-0.06, 0.06].map((c) => tone({ wave: "saw", freq: f * 2 ** (c / 12), dur: d * 0.94, env: [0.05, 0.1, 0.8, 0.12], vol: 0.065 * v, pan: p + c * 3, filter: { type: "lp", cutoff: 2100, q: 0.7 }, tremolo: { rate: 5.2, depth: 0.12 } })),
  nappe: (f, d, v, p) => [-0.05, 0.05].map((c) => tone({ wave: "saw", freq: f * 2 ** (c / 12), dur: d * 0.95, env: [0.45, 0.3, 0.8, 0.9], vol: 0.03 * v, pan: p + c * 8, filter: { type: "lp", cutoff: 950, q: 0.6 } })),
  choeur: (f, d, v, p) => [tone({ wave: "triangle", freq: f, dur: d * 0.95, env: [0.5, 0.3, 0.85, 1], vol: 0.052 * v, pan: p, vibrato: { rate: 4.3, depth: 0.07, delay: 0.4 }, filter: { type: "lp", cutoff: 1500, q: 0.7 } })],
  basse: (f, d, v, p) => [tone({ wave: "triangle", freq: f, dur: d * 0.8, env: [0.008, 0.2, 0.6, 0.12], vol: 0.36 * v, filter: { type: "lp", cutoff: 620, q: 0.7 } }), tone({ wave: "sine", freq: f, dur: d * 0.8, env: [0.008, 0.2, 0.6, 0.12], vol: 0.16 * v })],
  tuba: (f, d, v, p) => [tone({ wave: "square", freq: f, dur: Math.min(d, 0.3), env: [0.015, 0.1, 0.6, 0.08], vol: 0.2 * v, filter: { type: "lp", cutoff: 420, q: 0.8 } }), tone({ wave: "sine", freq: f, dur: Math.min(d, 0.3), env: [0.012, 0.1, 0.7, 0.1], vol: 0.26 * v })],
  puce: (f, d, v, p) => [tone({ wave: "square", duty: 0.25, freq: f, dur: d * 0.7, env: [0.004, 0.08, 0.5, 0.08], vol: 0.075 * v, pan: p, filter: { type: "lp", cutoff: 4200, q: 0.7 } }), tone({ wave: "sine", freq: f, dur: d * 0.7, env: [0.004, 0.08, 0.6, 0.1], vol: 0.12 * v, pan: p })],
}
// les petites percussions : t en doubles croches dans la mesure (force)
const P = {
  oeuf: (v) => noise({ dur: 0.015, env: [0.004, 0.01, 0.5, 0.035], filter: { type: "hp", cutoff: 6500 }, vol: 0.05 * v, pan: 0.3 }),
  balai: (v) => noise({ color: "pink", dur: 0.05, env: [0.02, 0.05, 0.4, 0.12], filter: { type: "bp", cutoff: 3600, q: 0.8 }, vol: 0.11 * v, pan: -0.15 }),
  pied: (v) => tone({ wave: "sine", freq: 105, to: 48, slide: 0.07, dur: 0.05, env: [0.002, 0.05, 0.6, 0.12], vol: 0.4 * v }),
  bois: (v) => tone({ wave: "sine", freq: 880, to: 780, slide: 0.03, dur: 0.012, env: [0.001, 0.02, 0.4, 0.05], vol: 0.13 * v, pan: -0.35 }),
  bongo: (v) => tone({ wave: "sine", freq: 300, to: 215, slide: 0.05, dur: 0.02, env: [0.001, 0.04, 0.5, 0.12], vol: 0.2 * v, pan: 0.25 }),
  grelot: (v) => [noise({ dur: 0.01, env: [0.002, 0.02, 0.4, 0.09], filter: { type: "hp", cutoff: 7500 }, vol: 0.05 * v, pan: 0.2 }), tone({ wave: "sine", freq: 5400, dur: 0.01, env: [0.001, 0.02, 0.4, 0.1], vol: 0.018 * v, pan: 0.2 })],
  clap: (v) => noise({ dur: 0.02, env: [0.001, 0.02, 0.4, 0.07], filter: { type: "bp", cutoff: 1700, q: 1.1 }, vol: 0.18 * v }),
  goutte: (v) => tone({ wave: "sine", freq: 1300, to: 2100, slide: 0.04, dur: 0.03, env: [0.002, 0.02, 0.5, 0.12], vol: 0.07 * v, pan: 0.5 }),
}

// ------------------------------------------------------------ le compositeur
/* o : {bpm, t (temps par mesure : 4 ou 3), ton (note MIDI de la tonique), gamme, A, B (8 degrés, 1 = tonique), a, b (motifs de deux mesures : [pas de gamme, doubles croches] ; null = silence),
   chant, chantB, double (instrument qui double A'), acc : [instrument, dessin], nappe, basse : [instrument, dessin], perc : {nom: "x..o" par double croche}, h (hauteur du chant), rev, g } */
function musique(nom, o) {
  const G = GAMMES[o.gamme || "majeur"], T = (o.t || 4) * 4, pas = 60 / o.bpm / 4, r = alea(o.g || 7), it = [], sw = o.swing || 0
  const note = (d) => o.ton + 12 * Math.floor(d / 7) + G[((d % 7) + 7) % 7]           // un pas de gamme → MIDI (0 = la tonique)
  const met = (ins, m, t, n, v, p) => { const s = sw && Math.round(t) % 4 === 2 && Number.isInteger(t) ? sw : 0; it.push(at(Math.max(0, (t + s) * pas + r() * 0.008), ...I[ins](hz(m), n * pas, v * (0.92 + r() * 0.16), p || 0))) }
  const formes = [[o.A, o.a, o.chant, 0], [o.B, o.b, o.chantB || o.chant, 1], [o.A, o.a, o.chant, 2]]
  let bas = 0, ancre = o.h === undefined ? 9 : o.h                                      // ancre : le pas de gamme autour duquel on chante
  formes.forEach(([gr, mo, ch, sec], s) => {
    const deb = s * 8 * T
    gr.forEach((deg, i) => {
      const t0 = deb + i * T, D = deg - 1, ac = [D, D + 2, D + 4, D + 6]
      const dansAcc = (d) => [0, 2, 4].includes((((d - D) % 7) + 7) % 7)
      const pose = (d, c) => { while (d < c - 3) d += 7; while (d > c + 3) d -= 7; return d }        // l'accord près d'une hauteur
      // la nappe : trois notes serrées, tenues
      if (o.nappe) [D, D + 2, D + 4].map((d) => pose(d, 1)).forEach((d, k) => met(o.nappe, note(d), t0, T, 0.9, (k - 1) * 0.4))
      // l'accompagnement
      const [ai, ad] = o.acc, N = [D, D + 2, D + 4, D + 7, D + 9].map((d) => d + (pose(D, -1) - D)), M = [pose(D, -1), pose(D + 2, 0), pose(D + 4, 1), pose(D + 6, 1)]
      if (ad === "arpege") { const p = T === 12 ? [0, 2, 3, 4, 3, 2] : [0, 2, 3, 2, 4, 2, 3, 2]; p.forEach((k, q) => met(ai, note(N[k]), t0 + q * 2, 3, q ? 0.62 : 0.85, -0.3)) }
      if (ad === "lent") [0, 2, 3, 4].slice(0, T / 4).forEach((k, q) => met(ai, note(N[k]), t0 + q * 4, 6, 0.7, -0.3))
      if (ad === "pompe") for (let q = 4; q < T; q += T === 12 ? 4 : 8) M.slice(0, 3).forEach((d, k) => met(ai, note(d), t0 + q, 2, 0.6, -0.3 + k * 0.1))
      if (ad === "gratte") [[0, 1], [4, 0.6], [6, 0.75], [10, 0.7], [12, 0.6], [14, 0.6]].filter((e) => e[0] < T).forEach(([q, v]) => M.forEach((d, k) => met(ai, note(d), t0 + q + (q % 4 === 2 ? 3 - k : k) * 0.12, 2, v * 0.5, -0.3 + k * 0.1)))
      if (ad === "bossa") [0, 3, 6, 10, 13].filter((q) => q < T).forEach((q, n) => M.slice(1).forEach((d, k) => met(ai, note(d), t0 + q, 2.4, n ? 0.5 : 0.62, -0.3 + k * 0.12)))
      if (ad === "tenu") M.forEach((d, k) => met(ai, note(d), t0 + k * 0.25, T, 0.6, -0.35 + k * 0.2))
      if (ad === "goutte") [0, 5, 10].filter((q) => q < T).forEach((q, n) => met(ai, note(N[[0, 3, 2][n]] + 7), t0 + q, 3, 0.5, n % 2 ? 0.5 : -0.5))
      // la basse
      const [bi, bd] = o.basse || [], b = note(D) - 24 + (note(D) - o.ton > 7 ? -12 : 0) + (o.ton < 60 ? 12 : 0), q5 = b + (G[(D + 4) % 7] - G[D % 7] + 12) % 12
      if (bd === "tenue") met(bi, b, t0, T, 0.9)
      if (bd === "marche") { met(bi, b, t0, T === 12 ? 4 : 6, 1); T === 16 && met(bi, q5 > b + 7 ? b : q5, t0 + 8, 5, 0.85) }
      if (bd === "bossa") { met(bi, b, t0, 5, 1); met(bi, q5, t0 + 6, 2, 0.7); met(bi, q5, t0 + 8, 5, 0.85); met(bi, b, t0 + 14, 2, 0.7) }
      if (bd === "saute") for (let q = 0; q < T; q += 4) met(bi, q % 8 ? q5 : b, t0 + q, 2.2, q ? 0.75 : 1)
      // les percussions (rien dans la première moitié de A : la musique s'installe)
      if (s || i >= 4 || o.vite) for (const [k, d] of Object.entries(o.perc || {})) for (let q = 0; q < T; q++) { const c = d.replace(/ /g, "")[q % d.replace(/ /g, "").length]; if (c !== ".") it.push(at((t0 + q + (sw && q % 4 === 2 ? sw : 0)) * pas + r() * 0.005, P[k](c === "X" ? 1 : c === "x" ? 0.75 : 0.45))) }
    })
    // le chant : motif, motif, motif monté, puis la réponse qui se pose
    if (sec === 0 && o.introMuette) return
    let c = ancre + (sec === 1 ? 2 : 0)
    for (let ph = 0; ph < 4; ph++) {
      const t0 = deb + ph * 2 * T; let t = 0
      const fin = ph === 3, m = fin ? mo.fin || mo.m : ph === 2 && mo.n ? mo.n : mo.m
      const mont = ph === 2 ? 1 : 0
      m.forEach(([p, n], k) => {
        if (p !== null) {
          const acc = gr[ph * 2 + (t >= T ? 1 : 0)] - 1, derniere = fin && k === m.length - 1
          let d = c + p + mont
          const tient = [0, 2, 4].includes((((d - acc) % 7) + 7) % 7)
          if (!tient && (t % 8 === 0 || n >= 6)) { const bas_ = [0, 2, 4].includes((((d - 1 - acc) % 7) + 7) % 7); d += bas_ ? -1 : 1 }
          if (derniere && sec !== 1) { const but = (d2) => (((d2 % 7) + 7) % 7) === ((acc % 7) + 7) % 7; let e = 0; while (!but(d + e) && e < 7) e = e > 0 ? -e : -e + 1; d += e }
          const v = (t % 8 === 0 ? 1.18 : 1.02) * (sec === 1 ? 0.95 : 1)
          met(ch, note(d), t0 + t, n, v, 0.12)
          if (sec === 2 && o.double) met(o.double, note(d + 7), t0 + t, n, v * 0.5, 0.4)
          if (sec === 1 && o.tierce && n >= 4) met(o.tierce, note(d - 2), t0 + t, n, v * 0.45, -0.25)
          // un petit écho dans les notes longues
          if (n >= 8 && o.echo) [2, 4, 7].forEach((e, q) => { if (t + 4 + q * 2 < 2 * T) met(o.echo, note(acc + e + (ancre > 8 ? 7 : 7)), t0 + t + 4 + q * 2, 2, 0.4, 0.45 - q * 0.3) })
        }
        t += n
      })
    }
  })
  const dur = 24 * T * pas
  song(nom, { bpm: o.bpm, bars: (24 * T) / 16, vol: 0.62, fx: [chorus({ rate: 0.5, depth: 0.002, mix: 0.18 }), reverb({ size: o.salle || 0.55, damp: 0.5, mix: o.rev || 0.2 }), filter({ type: "lp", cutoff: o.doux || 9500 }), limiter({ ceiling: 0.9 })] }, ...it)
}
const M2 = (m, fin, n) => ({ m, fin, n })

// ------------------------------------------------------------ les villages, selon la saison
musique("village-printemps", { bpm: 98, ton: 65, A: [1, 6, 4, 5, 3, 6, 2, 5], B: [4, 5, 3, 6, 4, 5, 1, 1], g: 11, swing: 0.4,
  a: M2([[0, 4], [2, 2], [1, 2], [0, 4], [-1, 4], [0, 6], [2, 2], [4, 8]], [[4, 4], [3, 2], [2, 2], [1, 4], [2, 4], [0, 12], [null, 4]], [[2, 4], [4, 2], [3, 2], [2, 4], [1, 4], [2, 6], [1, 2], [0, 8]]),
  b: M2([[2, 6], [3, 2], [4, 8], [3, 4], [2, 4], [1, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [2, 12], [null, 4]]),
  chant: "siffle", chantB: "flute", double: "boite", echo: "celesta", acc: ["guitare", "gratte"], nappe: "choeur", basse: ["basse", "marche"], perc: { oeuf: "x.o.x.o.", pied: "X.......x......." , bois: "......o.....o..." } })
musique("village-ete", { bpm: 108, ton: 67, A: [1, 4, 1, 5, 6, 4, 2, 5], B: [4, 1, 4, 1, 2, 5, 3, 5], g: 12,
  a: M2([[0, 2], [2, 2], [4, 4], [2, 2], [4, 4], [2, 2], [3, 4], [1, 4], [2, 8]], [[4, 2], [4, 2], [3, 4], [2, 2], [1, 4], [-1, 2], [0, 12], [null, 4]], [[4, 2], [5, 2], [4, 4], [2, 4], [1, 4], [2, 4], [3, 4], [1, 8]]),
  b: M2([[4, 6], [2, 2], [3, 4], [4, 4], [5, 8], [4, 8]], [[4, 4], [3, 4], [2, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "marimba", chantB: "accordeon", double: "siffle", echo: "kalimba", acc: ["guitare", "gratte"], nappe: "choeur", basse: ["basse", "bossa"], perc: { oeuf: "x.oox.oo", bongo: "...x..x....x..xo", pied: "X.......X......." } })
musique("village-automne", { bpm: 84, ton: 62, A: [1, 5, 6, 3, 4, 1, 2, 5], B: [6, 3, 4, 1, 6, 3, 2, 5], g: 13, swing: 0.6,
  a: M2([[2, 6], [1, 2], [0, 4], [2, 4], [1, 6], [0, 2], [-1, 8]], [[2, 4], [1, 4], [0, 4], [1, 4], [0, 12], [null, 4]], [[4, 6], [3, 2], [2, 4], [1, 4], [2, 6], [1, 2], [0, 8]]),
  b: M2([[0, 4], [1, 4], [2, 6], [4, 2], [3, 8], [2, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [1, 12], [null, 4]]),
  chant: "clarinette", chantB: "accordeon", double: "piano", echo: "piano", acc: ["guitare", "arpege"], nappe: "nappe", basse: ["basse", "marche"], perc: { balai: "....x.......x...", oeuf: "o...o.o.", pied: "x........o......" }, doux: 7500 })
musique("village-hiver", { bpm: 76, ton: 60, gamme: "lydien", A: [1, 2, 3, 6, 4, 1, 2, 5], B: [6, 5, 4, 3, 6, 5, 2, 5], g: 14,
  a: M2([[4, 4], [2, 4], [3, 2], [2, 2], [0, 4], [1, 8], [2, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [0, 12], [null, 4]], [[4, 4], [5, 4], [4, 4], [2, 4], [3, 8], [1, 8]]),
  b: M2([[2, 8], [4, 8], [3, 4], [2, 4], [1, 8]], [[2, 8], [1, 4], [0, 4], [1, 12], [null, 4]]),
  chant: "celesta", chantB: "flute", double: "cloche", echo: "boite", acc: ["piano", "arpege"], nappe: "nappe", basse: ["basse", "tenue"], perc: { grelot: "o.......o......." }, rev: 0.3, salle: 0.7 })
musique("village-nuit", { bpm: 66, ton: 60, A: [1, 6, 2, 5, 3, 6, 4, 5], B: [4, 3, 2, 1, 4, 3, 2, 5], g: 15,
  a: M2([[2, 8], [1, 4], [0, 4], [-1, 8], [0, 8]], [[2, 4], [1, 4], [0, 8], [0, 12], [null, 4]], [[4, 8], [2, 4], [1, 4], [2, 16]]),
  b: M2([[0, 4], [2, 4], [4, 8], [3, 8], [2, 8]], [[2, 8], [1, 8], [1, 12], [null, 4]]),
  chant: "piano", chantB: "flute", double: "boite", echo: "boite", acc: ["guitare", "lent"], nappe: "choeur", basse: ["basse", "tenue"], rev: 0.3, salle: 0.7, doux: 6500 })

// ------------------------------------------------------------ les routes, selon la saison
musique("route-printemps", { bpm: 112, ton: 67, A: [1, 5, 6, 4, 1, 5, 4, 5], B: [2, 5, 3, 6, 2, 5, 1, 5], g: 21,
  a: M2([[0, 4], [1, 2], [2, 2], [4, 6], [2, 2], [3, 4], [2, 4], [1, 8]], [[4, 4], [2, 2], [1, 2], [2, 4], [1, 4], [0, 12], [null, 4]], [[4, 4], [5, 2], [4, 2], [2, 8], [1, 4], [2, 4], [3, 8]]),
  b: M2([[3, 6], [2, 2], [1, 4], [3, 4], [2, 6], [1, 2], [0, 8]], [[2, 4], [3, 4], [4, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "flute", chantB: "clarinette", double: "celesta", echo: "marimba", acc: ["guitare", "arpege"], nappe: "choeur", basse: ["basse", "marche"], perc: { oeuf: "x.o.x.oo", pied: "X.....x.X.......", balai: "....x.......x..." } })
musique("route-ete", { bpm: 118, ton: 62, gamme: "mixo", A: [1, 7, 4, 1, 1, 7, 4, 5], B: [4, 1, 4, 1, 7, 4, 7, 5], g: 22,
  a: M2([[4, 4], [2, 2], [4, 2], [5, 4], [4, 4], [3, 2], [2, 2], [1, 4], [2, 8]], [[4, 4], [3, 4], [2, 2], [1, 2], [2, 4], [0, 12], [null, 4]], [[4, 2], [5, 2], [6, 4], [4, 8], [3, 4], [4, 4], [2, 8]]),
  b: M2([[2, 4], [4, 4], [6, 6], [5, 2], [4, 8], [2, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [1, 12], [null, 4]]),
  chant: "siffle", chantB: "accordeon", double: "marimba", echo: "guitare", acc: ["guitare", "gratte"], basse: ["basse", "saute"], perc: { oeuf: "xoxoxoxo", clap: "....x.......x...", pied: "X.......X.x....." } })
musique("route-automne", { bpm: 92, ton: 64, gamme: "dorien", A: [1, 4, 1, 7, 3, 4, 7, 1], B: [3, 7, 4, 1, 3, 7, 4, 5], g: 23,
  a: M2([[0, 6], [2, 2], [4, 4], [3, 4], [2, 6], [1, 2], [0, 8]], [[2, 4], [1, 4], [-1, 4], [1, 4], [0, 12], [null, 4]], [[4, 6], [5, 2], [4, 4], [2, 4], [3, 8], [2, 8]]),
  b: M2([[4, 8], [3, 4], [2, 4], [3, 8], [1, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [1, 12], [null, 4]]),
  chant: "clarinette", chantB: "flute", double: "guitare", echo: "kalimba", acc: ["guitare", "arpege"], nappe: "nappe", basse: ["basse", "marche"], perc: { balai: "....x.......x.o.", bongo: "x.....o.x......." }, doux: 7500 })
musique("route-hiver", { bpm: 86, ton: 65, A: [1, 3, 4, 1, 6, 3, 2, 5], B: [4, 5, 3, 6, 2, 3, 4, 5], g: 24,
  a: M2([[4, 6], [2, 2], [0, 4], [2, 4], [1, 4], [0, 4], [1, 8]], [[4, 4], [2, 4], [1, 4], [-1, 4], [0, 12], [null, 4]], [[4, 4], [5, 4], [4, 4], [2, 4], [2, 4], [1, 4], [0, 8]]),
  b: M2([[2, 4], [3, 4], [4, 8], [2, 4], [1, 4], [0, 8]], [[2, 4], [3, 4], [4, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "boite", chantB: "clarinette", double: "celesta", echo: "cloche", acc: ["piano", "pompe"], nappe: "nappe", basse: ["basse", "marche"], perc: { grelot: "x...o...x...o...", pied: "x.......o......." }, rev: 0.27, salle: 0.65 })

// ------------------------------------------------------------ la nature et les lieux
musique("foret", { bpm: 80, ton: 62, gamme: "lydien", A: [1, 2, 1, 2, 3, 2, 6, 5], B: [6, 2, 3, 1, 6, 2, 5, 5], g: 31,
  a: M2([[0, 4], [2, 4], [4, 8], [3, 4], [2, 4], [1, 8]], [[4, 4], [2, 4], [1, 8], [0, 12], [null, 4]], [[4, 4], [5, 4], [6, 8], [4, 8], [2, 8]]),
  b: M2([[4, 8], [2, 8], [3, 4], [4, 4], [1, 8]], [[4, 4], [3, 4], [2, 8], [1, 12], [null, 4]]),
  chant: "flute", chantB: "clarinette", double: "kalimba", echo: "kalimba", acc: ["kalimba", "arpege"], nappe: "choeur", basse: ["basse", "tenue"], perc: { bois: "......o........o", oeuf: "o.......o......." }, rev: 0.32, salle: 0.75 })
musique("nature-nuit", { bpm: 58, ton: 57, gamme: "dorien", A: [1, 4, 1, 4, 3, 7, 4, 1], B: [6, 3, 4, 1, 3, 7, 4, 5], g: 32,
  a: M2([[4, 8], [2, 8], [3, 4], [2, 4], [0, 8]], [[2, 8], [1, 8], [0, 12], [null, 4]], [[4, 4], [5, 4], [4, 8], [2, 16]]),
  b: M2([[2, 8], [4, 8], [3, 16]], [[4, 8], [3, 8], [1, 12], [null, 4]]),
  chant: "boite", chantB: "flute", double: "celesta", echo: "celesta", acc: ["guitare", "lent"], nappe: "choeur", basse: ["basse", "tenue"], rev: 0.38, salle: 0.85, doux: 6500 })
musique("grotte", { bpm: 64, ton: 57, gamme: "mineur", A: [1, 6, 3, 7, 1, 6, 4, 5], B: [4, 1, 6, 3, 4, 1, 2, 5], g: 33,
  a: M2([[0, 8], [4, 4], [3, 4], [2, 16]], [[2, 8], [1, 8], [0, 12], [null, 4]], [[4, 8], [6, 4], [4, 4], [3, 16]]),
  b: M2([[2, 4], [3, 4], [4, 8], [2, 16]], [[3, 8], [2, 8], [1, 12], [null, 4]]),
  chant: "cloche", chantB: "marimba", double: "boite", echo: "kalimba", acc: ["marimba", "goutte"], nappe: "choeur", basse: ["basse", "tenue"], perc: { goutte: "...........o...." }, rev: 0.45, salle: 0.92, doux: 7000 })
musique("plage", { bpm: 96, ton: 65, A: [1, 6, 2, 5, 1, 6, 2, 5], B: [4, 5, 3, 6, 2, 5, 1, 5], g: 34,
  a: M2([[2, 3], [4, 3], [2, 4], [1, 2], [0, 4], [1, 3], [2, 3], [1, 2], [-1, 8]], [[4, 3], [2, 3], [1, 4], [2, 2], [1, 4], [0, 12], [null, 4]], [[4, 3], [5, 3], [4, 6], [2, 4], [3, 3], [2, 3], [1, 10]]),
  b: M2([[4, 6], [3, 6], [2, 4], [1, 6], [2, 6], [0, 4]], [[4, 6], [3, 6], [2, 4], [1, 12], [null, 4]]),
  chant: "marimba", chantB: "siffle", double: "flute", echo: "kalimba", acc: ["guitare", "bossa"], nappe: "choeur", basse: ["basse", "bossa"], perc: { oeuf: "xoxoxoxo", bois: "x..x..x...x..x..", bongo: ".......x......xx" } })
musique("desert", { bpm: 88, ton: 62, gamme: "harmo", A: [1, 1, 4, 1, 6, 4, 5, 5], B: [4, 4, 1, 1, 6, 6, 5, 5], g: 35,
  a: M2([[4, 6], [5, 2], [4, 4], [3, 2], [2, 2], [3, 6], [2, 2], [0, 8]], [[4, 4], [3, 2], [2, 2], [1, 4], [2, 4], [0, 12], [null, 4]], [[4, 2], [5, 2], [6, 4], [5, 4], [4, 4], [3, 4], [4, 4], [2, 8]]),
  b: M2([[2, 6], [3, 2], [4, 8], [3, 4], [2, 4], [1, 8]], [[4, 4], [5, 4], [4, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "clarinette", chantB: "flute", double: "guitare", echo: "guitare", acc: ["guitare", "arpege"], nappe: "nappe", basse: ["basse", "marche"], perc: { bongo: "X..x..x.X..x.xo.", oeuf: "o.x.o.x." }, rev: 0.24 })
musique("volcan", { bpm: 90, ton: 57, gamme: "dorien", A: [1, 1, 7, 4, 1, 1, 7, 5], B: [3, 4, 3, 7, 3, 4, 7, 5], g: 36,
  a: M2([[0, 3], [2, 3], [3, 2], [4, 8], [3, 3], [2, 3], [1, 2], [0, 8]], [[4, 3], [3, 3], [2, 2], [1, 8], [0, 12], [null, 4]], [[4, 3], [6, 3], [5, 2], [4, 8], [3, 8], [4, 8]]),
  b: M2([[2, 6], [4, 2], [3, 8], [4, 4], [2, 4], [1, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [1, 12], [null, 4]]),
  chant: "marimba", chantB: "clarinette", double: "kalimba", echo: "marimba", acc: ["piano", "bossa"], nappe: "nappe", basse: ["tuba", "saute"], perc: { bongo: "X.x...X.x.x...x.", pied: "X.......X.......", bois: "....o.......o..." } })
musique("marais", { bpm: 74, ton: 58, gamme: "dorien", A: [1, 4, 1, 4, 7, 3, 4, 5], B: [3, 4, 3, 4, 7, 1, 4, 5], g: 37, swing: 0.8,
  a: M2([[0, 2], [2, 4], [3, 2], [2, 8], [1, 2], [0, 4], [-1, 2], [0, 8]], [[4, 4], [2, 4], [1, 2], [2, 2], [1, 4], [0, 12], [null, 4]], [[4, 2], [5, 4], [4, 2], [2, 8], [3, 4], [2, 4], [1, 8]]),
  b: M2([[4, 6], [2, 2], [3, 8], [4, 4], [3, 4], [2, 8]], [[2, 4], [1, 4], [2, 8], [1, 12], [null, 4]]),
  chant: "clarinette", chantB: "marimba", double: "kalimba", echo: "marimba", acc: ["marimba", "pompe"], nappe: "choeur", basse: ["tuba", "marche"], perc: { goutte: ".....o.......x..", bois: "x.....o........." }, rev: 0.3, salle: 0.7 })
musique("brumefer", { bpm: 94, ton: 62, gamme: "dorien", A: [1, 7, 4, 1, 3, 7, 4, 5], B: [3, 7, 1, 4, 3, 7, 2, 5], t: 3, g: 38,
  a: M2([[0, 4], [2, 4], [4, 4], [3, 6], [2, 2], [1, 4]], [[4, 4], [3, 4], [1, 4], [0, 10], [null, 2]], [[4, 4], [5, 4], [4, 4], [2, 8], [1, 4]]),
  b: M2([[2, 8], [4, 4], [3, 4], [2, 4], [1, 4]], [[4, 4], [3, 4], [2, 4], [1, 10], [null, 2]]),
  chant: "accordeon", chantB: "clarinette", double: "boite", echo: "celesta", acc: ["guitare", "pompe"], nappe: "nappe", basse: ["tuba", "marche"], perc: { bois: "....o...o...", oeuf: "x...o...o..." }, rev: 0.25 })
musique("neige", { bpm: 70, ton: 64, gamme: "lydien", A: [1, 2, 1, 2, 6, 3, 2, 5], B: [3, 6, 2, 1, 3, 6, 2, 5], t: 3, g: 39,
  a: M2([[4, 4], [2, 4], [0, 4], [1, 8], [2, 4]], [[4, 4], [2, 4], [1, 4], [0, 10], [null, 2]], [[4, 4], [5, 4], [6, 4], [4, 12]]),
  b: M2([[2, 8], [3, 4], [4, 8], [2, 4]], [[3, 4], [2, 4], [1, 4], [1, 10], [null, 2]]),
  chant: "celesta", chantB: "flute", double: "cloche", echo: "boite", acc: ["boite", "arpege"], nappe: "nappe", basse: ["basse", "tenue"], perc: { grelot: "o..........." }, rev: 0.38, salle: 0.85 })
musique("nuages", { bpm: 72, ton: 67, gamme: "lydien", A: [1, 2, 1, 2, 3, 6, 2, 5], B: [6, 2, 5, 1, 6, 2, 3, 5], g: 40,
  a: M2([[4, 8], [6, 4], [4, 4], [3, 8], [2, 8]], [[4, 4], [3, 4], [1, 8], [0, 12], [null, 4]], [[4, 4], [6, 4], [7, 8], [4, 16]]),
  b: M2([[2, 4], [4, 4], [5, 8], [4, 16]], [[4, 8], [2, 8], [1, 12], [null, 4]]),
  chant: "flute", chantB: "celesta", double: "boite", echo: "boite", acc: ["celesta", "arpege"], nappe: "choeur", basse: ["basse", "tenue"], rev: 0.42, salle: 0.9, h: 7 })
musique("abysses", { bpm: 60, ton: 60, gamme: "dorien", A: [1, 4, 3, 7, 1, 4, 6, 5], B: [3, 7, 4, 1, 3, 7, 6, 5], g: 41,
  a: M2([[2, 6], [4, 6], [3, 4], [2, 16]], [[4, 8], [2, 8], [0, 12], [null, 4]], [[4, 6], [6, 6], [5, 4], [4, 16]]),
  b: M2([[0, 4], [2, 4], [4, 8], [3, 16]], [[4, 8], [3, 8], [1, 12], [null, 4]]),
  chant: "kalimba", chantB: "choeur", double: "cloche", echo: "cloche", acc: ["piano", "tenu"], nappe: "nappe", basse: ["basse", "tenue"], perc: { goutte: "o.........o....." }, rev: 0.48, salle: 0.95, doux: 5200 })
// (cinq notes seulement : les degrés 1 2 3 5 6 du majeur ; les accords restent simples)
musique("sakura", { bpm: 78, ton: 62, A: [1, 6, 1, 5, 6, 2, 5, 1], B: [6, 6, 2, 1, 6, 2, 5, 5], g: 42,
  a: M2([[2, 4], [1, 2], [0, 2], [2, 8], [4, 6], [5, 2], [4, 8]], [[4, 4], [2, 4], [1, 4], [2, 4], [0, 12], [null, 4]], [[4, 4], [5, 4], [7, 8], [5, 4], [4, 4], [2, 8]]),
  b: M2([[4, 6], [5, 2], [7, 8], [5, 4], [4, 4], [2, 8]], [[4, 4], [2, 4], [1, 8], [1, 12], [null, 4]]),
  chant: "koto", chantB: "flute", double: "celesta", echo: "koto", acc: ["koto", "lent"], nappe: "choeur", basse: ["basse", "tenue"], perc: { bois: "x.......o......." }, rev: 0.32, salle: 0.7, h: 7 })
musique("ferme", { bpm: 104, ton: 67, A: [1, 1, 4, 1, 1, 6, 2, 5], B: [4, 1, 5, 1, 4, 1, 2, 5], g: 43, swing: 0.7,
  a: M2([[4, 2], [2, 2], [4, 2], [5, 2], [4, 4], [2, 4], [1, 2], [2, 2], [3, 2], [1, 2], [2, 8]], [[4, 2], [3, 2], [2, 2], [1, 2], [2, 4], [1, 4], [0, 12], [null, 4]], [[5, 2], [4, 2], [5, 2], [7, 2], [5, 4], [4, 4], [2, 4], [1, 4], [2, 8]]),
  b: M2([[2, 4], [3, 4], [4, 6], [2, 2], [3, 4], [2, 4], [1, 8]], [[4, 4], [3, 4], [2, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "guitare", chantB: "accordeon", double: "siffle", echo: "marimba", acc: ["guitare", "pompe"], basse: ["tuba", "saute"], perc: { oeuf: "x.o.x.o.", clap: "....o.......o...", bois: "..o...o...o...oo" }, rev: 0.16 })
musique("maison", { bpm: 80, ton: 65, A: [1, 3, 6, 5, 4, 3, 2, 5], B: [4, 3, 2, 1, 4, 3, 2, 5], g: 44, swing: 0.7,
  a: M2([[2, 4], [1, 2], [2, 2], [4, 6], [2, 2], [1, 4], [0, 4], [-1, 8]], [[4, 4], [2, 4], [1, 4], [-1, 4], [0, 12], [null, 4]], [[4, 4], [3, 2], [2, 2], [3, 8], [2, 4], [1, 4], [0, 8]]),
  b: M2([[4, 6], [3, 2], [2, 4], [4, 4], [3, 6], [2, 2], [1, 8]], [[2, 4], [3, 4], [2, 4], [1, 4], [1, 12], [null, 4]]),
  chant: "piano", chantB: "clarinette", double: "boite", echo: "celesta", acc: ["piano", "bossa"], basse: ["basse", "bossa"], perc: { balai: "o...x..oo...x...", pied: "o.......o......." }, rev: 0.14, salle: 0.35, doux: 7000 })
musique("boutique", { bpm: 116, ton: 60, A: [1, 6, 2, 5, 1, 6, 2, 5], B: [3, 6, 2, 5, 3, 6, 2, 5], g: 45, swing: 0.5, vite: 1,
  a: M2([[2, 2], [3, 2], [4, 4], [null, 2], [2, 2], [4, 4], [3, 2], [2, 2], [1, 4], [2, 8]], [[4, 2], [4, 2], [3, 2], [2, 2], [1, 4], [-1, 4], [0, 12], [null, 4]], [[4, 2], [5, 2], [6, 4], [null, 2], [4, 2], [5, 4], [4, 4], [2, 4], [1, 8]]),
  b: M2([[4, 4], [2, 2], [4, 2], [5, 4], [4, 4], [3, 4], [1, 4], [2, 8]], [[4, 2], [3, 2], [2, 4], [3, 2], [2, 2], [1, 4], [1, 12], [null, 4]]),
  chant: "marimba", chantB: "siffle", double: "celesta", echo: "marimba", acc: ["piano", "bossa"], basse: ["basse", "saute"], perc: { oeuf: "x.oox.oo", balai: "....x.......x...", bois: "......o.......o." }, rev: 0.13, salle: 0.35 })
musique("arcade", { bpm: 126, ton: 60, A: [1, 5, 6, 4, 1, 5, 4, 5], B: [6, 4, 1, 5, 6, 4, 2, 5], g: 46, vite: 1,
  a: M2([[0, 2], [2, 2], [4, 2], [7, 4], [6, 2], [4, 4], [5, 2], [4, 2], [2, 4], [4, 8]], [[4, 2], [4, 2], [5, 2], [4, 2], [2, 4], [1, 4], [0, 12], [null, 4]], [[7, 2], [6, 2], [4, 2], [6, 4], [4, 2], [2, 4], [3, 4], [2, 4], [1, 8]]),
  b: M2([[4, 6], [2, 2], [5, 4], [4, 4], [7, 6], [6, 2], [4, 8]], [[4, 4], [5, 4], [4, 2], [3, 2], [2, 4], [1, 12], [null, 4]]),
  chant: "puce", chantB: "puce", double: "boite", tierce: "puce", acc: ["puce", "arpege"], nappe: "nappe", basse: ["tuba", "saute"], perc: { pied: "X...X...X...X...", clap: "....x.......x...", oeuf: "..x...x...x...x." }, rev: 0.14, salle: 0.4, doux: 8000 })
musique("club-cartes", { bpm: 88, ton: 58, A: [2, 5, 1, 6, 2, 5, 1, 1], B: [4, 3, 2, 1, 4, 3, 2, 5], g: 47, swing: 1.1,
  a: M2([[4, 4], [3, 2], [2, 2], [4, 6], [2, 2], [3, 2], [2, 2], [0, 4], [1, 8]], [[4, 4], [2, 2], [1, 2], [2, 4], [-1, 4], [0, 12], [null, 4]], [[6, 4], [5, 2], [4, 2], [5, 6], [3, 2], [4, 4], [2, 4], [1, 8]]),
  b: M2([[2, 6], [4, 2], [6, 4], [4, 4], [5, 6], [3, 2], [2, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [1, 12], [null, 4]]),
  chant: "piano", chantB: "clarinette", double: "celesta", echo: "piano", acc: ["piano", "bossa"], basse: ["basse", "saute"], perc: { balai: "x...x.o.x...x.o.", pied: "o.......o.......", bois: "..............o." }, rev: 0.16, salle: 0.45, doux: 7000 })
musique("duel", { bpm: 124, ton: 62, gamme: "dorien", A: [1, 1, 4, 4, 1, 1, 7, 5], B: [3, 7, 4, 1, 3, 7, 2, 5], g: 48, vite: 1,
  a: M2([[0, 2], [2, 2], [3, 2], [4, 4], [3, 2], [4, 4], [6, 2], [4, 2], [3, 4], [2, 8]], [[4, 2], [3, 2], [2, 4], [3, 2], [2, 2], [1, 4], [0, 12], [null, 4]], [[4, 2], [6, 2], [7, 4], [6, 2], [4, 2], [3, 4], [4, 4], [3, 4], [1, 8]]),
  b: M2([[4, 4], [2, 4], [4, 4], [5, 4], [6, 6], [4, 2], [3, 8]], [[4, 4], [5, 4], [4, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "marimba", chantB: "accordeon", double: "siffle", echo: "guitare", acc: ["guitare", "arpege"], nappe: "nappe", basse: ["tuba", "saute"], perc: { pied: "X.......X...x...", bongo: "..x..x....x..x.x", oeuf: "x.o.x.o.", clap: "....o.......o..." }, rev: 0.16 })
// ------------------------------------------------------------ les fêtes et la pluie
musique("fete", { bpm: 122, ton: 65, A: [1, 4, 5, 1, 6, 4, 2, 5], B: [4, 5, 1, 6, 4, 5, 1, 5], g: 51, vite: 1,
  a: M2([[0, 2], [0, 2], [2, 4], [4, 4], [2, 4], [5, 2], [4, 2], [3, 4], [1, 8]], [[4, 2], [4, 2], [5, 4], [4, 2], [2, 2], [1, 4], [0, 12], [null, 4]], [[4, 2], [4, 2], [5, 4], [7, 4], [5, 4], [4, 4], [2, 4], [1, 8]]),
  b: M2([[4, 4], [5, 4], [4, 4], [2, 4], [3, 4], [4, 4], [2, 8]], [[4, 4], [3, 4], [2, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "accordeon", chantB: "siffle", double: "marimba", echo: "celesta", acc: ["guitare", "gratte"], basse: ["tuba", "saute"], perc: { pied: "X.......X.......", clap: "....x.......x...", oeuf: "xoxoxoxo", grelot: "x...x...x...x..." }, rev: 0.17 })
musique("noel", { bpm: 100, ton: 60, A: [1, 6, 4, 5, 3, 6, 2, 5], B: [4, 1, 5, 6, 4, 1, 2, 5], g: 52, swing: 0.5, vite: 1,
  a: M2([[4, 4], [5, 2], [4, 2], [2, 8], [4, 4], [5, 2], [4, 2], [1, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [0, 12], [null, 4]], [[7, 6], [6, 2], [5, 4], [4, 4], [5, 4], [4, 4], [2, 8]]),
  b: M2([[5, 4], [4, 4], [5, 4], [7, 4], [4, 12], [2, 4]], [[5, 4], [4, 4], [3, 4], [2, 4], [1, 12], [null, 4]]),
  chant: "celesta", chantB: "clarinette", double: "cloche", echo: "boite", acc: ["piano", "pompe"], nappe: "choeur", basse: ["basse", "marche"], perc: { grelot: "x.o.x.o.x.o.x.oo", pied: "x.......x.......", balai: "....o.......o..." }, rev: 0.28, salle: 0.65 })
musique("halloween", { bpm: 106, ton: 57, gamme: "harmo", A: [1, 4, 1, 5, 1, 4, 5, 1], B: [6, 4, 1, 5, 6, 4, 5, 5], g: 53, vite: 1,
  a: M2([[0, 2], [2, 2], [4, 2], [2, 2], [5, 4], [4, 4], [3, 2], [2, 2], [1, 2], [2, 2], [0, 8]], [[4, 2], [3, 2], [2, 2], [1, 2], [2, 4], [-1, 4], [0, 12], [null, 4]], [[4, 2], [5, 2], [4, 2], [2, 2], [3, 4], [5, 4], [4, 8], [2, 8]]),
  b: M2([[2, 6], [3, 2], [4, 8], [5, 4], [4, 4], [3, 8]], [[4, 4], [3, 4], [2, 4], [3, 4], [1, 12], [null, 4]]),
  chant: "clarinette", chantB: "celesta", double: "boite", echo: "boite", acc: ["marimba", "pompe"], nappe: "choeur", basse: ["tuba", "saute"], perc: { bois: "x..x..x.x..x..xo", pied: "x.......x.......", oeuf: "..o...o...o...o." }, rev: 0.28, salle: 0.6 })
musique("lanternes", { bpm: 72, ton: 67, A: [6, 1, 5, 6, 2, 1, 5, 1], B: [4, 1, 6, 5, 4, 1, 2, 5], g: 54,
  a: M2([[2, 6], [4, 2], [5, 8], [4, 4], [2, 4], [1, 8]], [[4, 4], [2, 4], [1, 4], [2, 4], [0, 12], [null, 4]], [[5, 6], [7, 2], [5, 8], [4, 8], [2, 8]]),
  b: M2([[4, 8], [5, 4], [4, 4], [2, 16]], [[4, 4], [5, 4], [4, 4], [2, 4], [1, 12], [null, 4]]),
  chant: "flute", chantB: "koto", double: "cloche", echo: "koto", acc: ["koto", "arpege"], nappe: "choeur", basse: ["basse", "tenue"], perc: { bois: "o..............." }, rev: 0.38, salle: 0.85, h: 7 })
musique("pluie", { bpm: 72, ton: 63, A: [4, 3, 2, 1, 4, 3, 2, 5], B: [6, 3, 4, 1, 6, 3, 2, 5], g: 55, swing: 0.8,
  a: M2([[4, 6], [2, 2], [3, 4], [2, 4], [1, 6], [0, 2], [2, 8]], [[4, 4], [3, 4], [2, 4], [1, 4], [0, 12], [null, 4]], [[6, 6], [4, 2], [5, 4], [4, 4], [2, 16]]),
  b: M2([[2, 8], [4, 8], [3, 6], [2, 2], [1, 8]], [[2, 4], [3, 4], [2, 8], [1, 12], [null, 4]]),
  chant: "piano", chantB: "clarinette", double: "celesta", echo: "boite", acc: ["piano", "lent"], nappe: "nappe", basse: ["basse", "marche"], perc: { goutte: "...o......o.....", balai: "....o.......o..." }, rev: 0.28, salle: 0.6, doux: 6500 })
