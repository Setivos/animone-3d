"""Les recettes des Animones de la Vallée (n° 1 à 151), chacune d'après son image d'Animone 2D. Les corps et les morceaux : corps3d.py."""
from corps3d import *                                            # noqa: F401,F403


# ================================================================ n° 11 à 40
@recette('cascadoutre', 'bipede')
def _(m):
    b = debout(m, '#33528f', '#fbeed2', t=(.28, .25, .25), main='#27407a', pied='#27407a'); b.masque('#ffffff', 'coeur').visage('#2f7fd8', nez='#3a2a3a')
    m.oreille(b.T, 78, 12, .06, 0, '#33528f', '#27407a', ronde=True); m.goutte(b.haut(1.12), (.06, .12, .06), '#4fb8f2', os='tete'); m.boule(b.haut(1.05, .04), (.02, .03, .02), '#d8f4ff', os='tete', det='petit')
    for i in range(12):                                                                                # la cape d'eau
        d = pol(i * 30 + 15); m.pointe((d[0] * .13, .57, d[2] * .11), (d[0], -.9, d[2]), .24, .085, '#4fb8f2' if i % 2 else '#7fd2fa', ep=.03, profil=PETALE); i % 2 and m.boule((d[0] * .26, .4, d[2] * .23), .018, '#e6faff', det='petit')
    b.queue_sirene('#27407a')
@recette('nuagelle', 'griffon')
def _(m):
    b = quadru(m, '#f4faff', '#ffffff', '#dceeff', t=(.28, .25, .24), corps=(.19, .17, .22), haut=.17); b.laine('#ffffff', .085); b.visage('#3f7fd0', joues='#ffb8c4', bouche='chat'); b.nuage('#e2f1ff', .1); b.cou_nuage('#ffffff', .08)
    b.ailes_feuilles(['#cfe6fb', '#e8f4ff', '#cfe6fb'], env=.46, w=.12, y=.9, x=.75); b.queue_pompon('#e2f1ff', .08)
@recette('laindoux', 'quadrupede')
def _(m):
    b = quadru(m, '#c9a4e4', '#fdf0f4', '#5a3f9a', haut=.24, corps=(.18, .17, .23)); b.laine('#d8b8ee', .08); b.poitrail('#fff6f4').visage('#7a4fd0', nez='#e88ab0', joues='#ff9ab8', bouche='chat'); b.belier('#5a3f9a', 1.05); b.oreilles('tombe', '#ffb8d0', h=.8, l=1.1)
    b.nuage('#f4e2fb', .085); b.cou_nuage('#ffffff', .075); b.queue_pompon('#fdf0f4')
    for q in (1, -1): p = b.T.vers(74 * q, 44)[0]; b.etoile(Boule(plus(p, (.06 * q, .13, .03)), (.035, .035, .035), 'tete'), 0, 0, .065, '#ffe27a', face=True)
@recette('foudrinou', 'quadrupede')
def _(m):
    b = quadru(m, '#ffc928', '#fff3c8', '#f0a81e'); b.poitrail().masque('#fff3c8').museau('#fff3c8').visage('#2f6fc0', bouche='chat', sourcil=10); b.oreilles('chat', '#e8a08a', h=1.25, bout='#4a3a3a'); b.houppette('#ffd95a', .18).joufflu('#ffd95a')
    b.queue_eclair('#ffe23a', 1.1); b.rayures('#e08a1a', n=2)
@recette('lunaton', 'quadrupede')
def _(m):
    b = quadru(m, '#f2ecff', '#ffffff', '#ded0f8', haut=.22); b.poitrail('#ffffff').visage('#4f3fc0', bouche='chat', joues='#ffc0d0'); b.oreilles('chauve', '#cdb4f2', c='#a894e0', h=1); b.houppette('#ffffff', .12)
    for i in range(6): a = math.radians(40 + i * 48); p, n = b.T.point(math.cos(a) * .12, .52 + math.sin(a) * .14); m.boule(p, .016 + .006 * (3 - abs(i - 2.5)), '#ffd98a', os='tete', lum=True, det='petit')      # la lune du front
    b.taches('#ded0f8', 5, .035); c = b.derriere(); P = [c, plus(c, (-.05, .03, -.12))] + [plus(c, (-.16 + math.cos(math.radians(a)) * .15, .28 + math.sin(math.radians(a)) * .17, -.13)) for a in (-60, -10, 40, 90, 140)]
    m.queue(P[:3], .035, .03, '#f2ecff')
    for i, r in enumerate((.05, .07, .066, .045, .02)): m.boule(P[2 + i], (r, r * 1.2, r * .7), '#ffe6a8', os='queue', lum=True)
    m.chemin(P[2:], .045, .02, '#ffe6a8', os='queue', lum=True)
@recette('coquillou', 'slime')
def _(m):
    bl, cr, ro = '#7fb4ec', '#fbeed8', '#c79ab4'; C = m.boule((0, .24, 0), (.4, .19, .33), bl, det='fin'); E = m.boule((0, .33, .0), (.33, .17, .29), ro, det='fin'); b = Bete(m, bl, cr, E); b.visage('#2f6fc0', v=.12, u=.38, r=.25, bouche='chat', dv=.52, l=.1)
    for i in range(9):                                                                                 # les côtes des deux coquilles
        a = -80 + i * 20; d = pol(a); m.boule((d[0] * .385, .285, d[2] * .315), (.07, .055, .06), cr, det=None); m.fuseau((d[0] * .3, .13, d[2] * .24), (d[0] * .385, .24, d[2] * .315), .05, .062, clair(bl, .14))
        m.boule((d[0] * .4, .5 + .03 * math.cos(math.radians(a)), d[2] * .33), (.07, .05, .06), cr, os='tete'); P = [(d[0] * .39, .54 + .03 * math.cos(math.radians(a)), d[2] * .32), (d[0] * .3, .68, d[2] * .23 - .03), (d[0] * .1, .77, -.07)]; m.chemin(P, .075, .045, bl if i % 2 else clair(bl, .22), os='tete', attache=False, det=None)
    m.boule((0, .58, -.05), (.37, .185, .28), bl, os='tete', det='fin', attache=True, rot=[-8, 0, 0]); [m.fuseau((d[0] * .37, .55, d[2] * .29 - .04), (d[0] * .1, .77, -.07), .06, .03, clair(bl, .14), os='tete') or m.boule((d[0] * .36, .2, d[2] * .3), (.05, .11, .05), clair(bl, .14)) for d in map(pol, range(105, 256, 30))]; m.boule((0, .42, -.32), (.16, .1, .07), sombre(bl, .2)); m.boule((.2, .045, .14), (.09, .045, .1), cr, os='pied', mir=True); m.boule((-.2, .72, .13), (.05, .02, .03), '#ffffff', os='tete', rot=[30, 0, 20], det='petit')
@recette('nacremon', 'bipede')
def _(m):
    vi, bl = '#c9bcec', '#6fa8d8'; b = debout(m, bl, '#8fc4ea', t=(.27, .25, .24), main=sombre(bl, .15), pied=sombre(bl, .15)); T = b.T
    m.goutte((0, T.c[1] + .1, -.03), (.33, .3, .29), vi, os='tete', profil=[[-1, .82], [-.6, .98], [-.2, .97], [.2, .8], [.55, .52], [.85, .22], [1, 0]], det='fin'); m.masque(T, 0, -.1, .84, .74, bl, sort=.17); b.T.masques = b.T.masques[-1:]
    b.visage('#4a5ad0', sourcil=12, l=.12)
    for a in (-60, -30, 0, 30, 60): d = pol(a); m.fuseau((d[0] * .24, T.c[1] + .16, d[2] * .2 - .03), (0, T.c[1] + .4, -.03), .03, .014, clair(vi, .35), os='tete', det='petit')
    for i in range(9): d = pol(-100 + 25 * i); m.boule((d[0] * .2, .5 - .02 * d[2], d[2] * .2), (.075, .06, .055), '#fbeed8', rot=[0, -100 + 25 * i, 0])
    m.boule((0, .43, .23), .085, '#ffdcec', det='fin'); m.boule((-.03, .465, .3), (.02, .024, .012), '#ffffff', det='petit'); b.queue_sirene(vi)
@recette('cristalin', 'quadrupede')
def _(m):
    g = '#74788a'; b = rond(m, g, '#8a8fa2', r=(.34, .31, .31), quatre_=True, rp=.095, ventre=None); b.visage('#38a8ec', v=-.08, l=.1, joues='#9a90a8'); b.cristaux('#4fb4ee', l=.27, w=.075, n=5, y=.82, ecart=30); b.cristauxdos('#4fb4ee', .17, .055, ou=((88, 38), (120, 46), (145, 20)), milieu=(60, 30)); b.taches(sombre(g, .2), 7, .04)
    m.boule((.33, .36, .02), (.06, .1, .09), sombre(g, .12), mir=True)
@recette('gemmarok', 'quadrupede')
def _(m):
    g = '#6a6066'; b = trapu(m, g, '#a8948a', '#5a5056', griffes='#e8d8c0'); b.masque('#a8948a', 'bas').visage('#f0962a', bouche='sourire', dv=.4); b.cristaux('#2f7ff0', l=.34, w=.09, n=5, y=.8); b.cristauxdos('#2f7ff0', .24, .065); b.piquants(sombre(g, .2), .1, .06, ou=((100, -5), (130, -8)), milieu=())
    for x in (.24,): m.cristal((x, .5, .2), (1, .3, .1), .14, .05, '#2f7ff0', os='tete', mir=True)
@recette('chauvette', 'bipede')
def _(m):
    b = debout(m, '#7fb0f0', '#ffffff', t=(.29, .24, .25), corps=(.19, .2, .17), main='#5a86d0', pied='#5a86d0'); b.masque('#ffffff', 'coeur').visage('#2f6fd8', nez='#5a5a7a', bouche='chat', l=.12, r=.24); b.oreilles('chauve', '#b8d4fa', h=1.25, l=1.1); b.joufflu(l=.12).poitrail('#ffffff', .07); m.tache(b.T, 0, .6, .04, .1, '#5a86d0'); b.queue_chat(bout='#5a86d0', t=.7)
@recette('ondine', 'bipede')
def _(m):
    bl, ro = '#6fa8f0', '#f0b0e0'; b = debout(m, bl, '#e8f2ff', t=(.27, .25, .24), corps=(.18, .2, .16)); b.masque('#9cc4f8', 'rond').visage('#3a3fc0', joues='#e8a0e0', l=.12); b.oreilles('tombe', '#ffd8f0', c=ro, h=1.05, l=1.2)
    h = b.haut(.9); m.fuseau(h, plus(h, (0, .11, 0)), .08, .035, bl, os='tete'); m.boule(plus(h, (0, .18, 0)), .085, '#8fc4fa', os='tete', det='fin'); m.boule(plus(h, (-.03, .21, .065)), (.018, .024, .01), '#ffffff', os='tete', det='petit')
    for x in (.17,): m.boule((x, h[1] - .01, .05), .07, bl, os='tete', mir=True); m.boule((x + .02, h[1] + .06, .05), .04, '#8fc4fa', os='tete', mir=True)
    b.queue_renard(ro, t=.8, y=-.3)
@recette('solflamme', 'quadrupede')
def _(m):
    b = quadru(m, '#f0641e', '#ffd06a', '#d8481a'); b.poitrail('#ffc84a').masque('#ffc84a', 'bas').museau('#ffe09a').visage('#e88a1a', sourcil=12, bouche='chat'); b.oreilles('chat', '#ffd23f', c='#e0501a', h=1.15); b.flamme(FEU, l=.44, w=.13, langues=4); b.criniere(FEU[0], l=.17, w=.07, couls=[FEU[0], FEU[1]], lum=True, n=13)
    b.queue_renard('#ffd23f', '#f0641e', lum=True); b.rayures('#ffb43f', n=2)
@recette('sylvaroi', 'quadrupede')
def _(m):
    v, br = '#5a9a45', '#7a5238'; b = quadru(m, v, '#f0dcae', '#4a7a35', t=(.24, .22, .22), corps=(.17, .16, .25), haut=.34, cou=.05); b.poitrail('#f0dcae').masque('#f0dcae', 'coeur').visage('#2f8f3a', nez='#5a3a2a', bouche='chat', l=.1, sourcil=8); b.oreilles('cerf', '#f0dcae'); b.bois(br, 1.05, r=.026)
    for i, p in enumerate(b.B):
        for a in (-50, 10, 70): t = math.radians(a); m.feuille(p, (math.sin(t), math.cos(t), .1 * (-1) ** i), .13, .05, '#3f8a34' if i % 2 else '#6ab04a', os='tete', mir=True, nervure=False, det='petit')
    for q, c in ((1, '#ffb43a'), (-1, '#4a90e0')): p = plus(b.B[2], (0, .05, .04)); p = (abs(p[0]) * q - .02 * q, p[1], p[2]); m.boule(p, (.035, .04, .035), c, os='tete', det='petit'); m.boule(plus(p, (0, .045, .012)), .025, c, os='tete', det='petit'); m.pointe(plus(p, (0, .043, .03)), (0, -.1, 1), .022, .009, '#5a3a2a', os='tete', det='petit')      # deux petits oiseaux
    for q in (-1, 1): m.fleur((.13 * q, 1.0, .2), .045, '#ffffff', '#ffd23f', os='tete', incline=30)
    for i in range(8): d = pol(i * 45); m.feuille((d[0] * .1, .62, .05 + d[2] * .1), (d[0], -.8, d[2]), .17, .06, v if i % 2 else '#74b456', det='petit', nervure=False)
    b.queue_renard('#8ac05a', v, t=.6); b.taches('#74b456', 5, .04)
@recette('solarenard', 'quadrupede')
def _(m):
    r = '#e2501e'; b = quadru(m, r, '#ffdf9a', '#a82e18', haut=.26); b.poitrail('#ffdf9a').masque('#ffb84a', 'yeux').museau('#ffdf9a').visage('#f0962a', sourcil=16, bouche='chat', blanc='#fff0c0'); b.oreilles('fennec', '#ffb84a', h=.95, l=.8); b.flamme(FEU, l=.2, w=.06, langues=2).joufflu()
    d0 = b.derriere(0)                                                                                 # neuf queues de feu en éventail
    for i in range(9): a = math.radians(-96 + 24 * i); d = (math.sin(a), math.cos(a) * .8 + .15, -.2); l = .78 - .03 * abs(i - 4); m.pointe(d0, d, l, .13, r if i % 2 else '#f0782a', ep=.07, os='queue', profil=QUEUE, attache=i == 0); m.pointe(plus(d0, norme(d), l * .5), d, l * .56, .105, '#ffb43a', ep=.066, os='queue', profil=BOUT, lum=True); m.pointe(plus(d0, norme(d), l * .72), d, l * .33, .052, '#ffe48a', ep=.06, os='queue', profil=BOUT, lum=True, det='petit')
@recette('maremoutre', 'bipede')
def _(m):
    bl, e = '#2a5fb0', '#5fc8ee'; b = debout(m, bl, '#fbeed2', t=(.28, .25, .25), corps=(.26, .27, .22), r=.06, main='#1f4888', pied='#1f4888'); b.masque('#4a86d0', 'rond').museau('#fbeed2').visage('#e8a02a', bouche='chat', sourcil=8); m.oreille(b.T, 84, 14, .055, 0, bl, '#1f4888', ronde=True)
    for a, el, r in ((0, 60, .1), (55, 56, .09), (-55, 56, .09), (105, 44, .085), (-105, 44, .085), (180, 60, .1), (150, 40, .08), (-150, 40, .08), (0, 88, .11)): p, n = b.T.vers(a, el); m.boule(p, r, e if a % 2 == 0 else '#8fe0fa', os='tete', det=None); m.boule(plus(p, (-.03, .04, r * .75)), .016, '#ffffff', os='tete', det='petit')
    b.T.r = (.28, .33, .25); b.couronne('#ffc93a', '#4fb8f2', r=.06, h=.07); b.collier('#8fe0fa'); b.T.r = (.28, .25, .25)
    for q in (1, -1):                                                                                  # ses deux queues de vagues
        P = [b.derriere(-.3), (q * .16, .2, -.3), (q * .32, .3, -.28), (q * .38, .46, -.22)]; m.chemin(P, .09, .1, e, os='queue', det=None)
        for i, a in enumerate((20, 70, 120, 170)): t = math.radians(a); m.boule((q * (.38 + .06 * math.cos(t)), .5 + .1 * math.sin(t) - .02 * i, -.2), .06, '#d8f6ff', os='queue')
@recette('plumin', 'oiseau')
def _(m):
    b = poussin(m, '#8fbcf2', '#ffffff', r=(.32, .34, .29), aile='#6f9ce0'); b.masque('#ffffff', 'yeux'); b.visage('#2f62c0', v=.18, bouche=None, joues='#ffb0b8'); bec(b, 0, .04, .09); b.huppe(['#dceafc', '#8fbcf2'], .2, .05, y=.9); b.queue_plumes(['#6f9ce0', '#8fbcf2'], l=.18)
@recette('aeroplume', 'oiseau')
def _(m):
    b = piaf(m, '#5f9ae8', '#ffffff', patte='#3f6fc0', ailes=['#ffe07a', '#5f9ae8', '#dceafc'], env=.42, monte=.5, larg=.065, haut=.2, queue=['#5f9ae8', '#ffe07a']); b.masque('#ffffff', 'coeur').visage('#2f62d0', nez='#3a3a5a', bouche='chat', l=.1); b.poitrail('#ffffff', .08); b.huppe(['#ffe07a', '#5f9ae8', '#ffe07a'], .32, .07, n=5, ecart=33); b.huppe(['#5f9ae8'], .19, .06, n=3, ecart=34); b.joufflu('#dceafc', .12)
@recette('caillounet', 'bipede')
def _(m):
    g = '#8a8484'; b = rond(m, g, '#a29c9a', r=(.34, .36, .31), profil=OEUF, rp=.095, ventre=None); b.visage('#5a3420', v=-.12, joues='#f0a890', l=.12); b.pousse('#5fb03a', 2, .22, .1, tige=.09); b.taches(sombre(g, .16), 9, .035); b.bras(g, r=.05, bas=.1, y=-.15); m.boule((.1, .68, .1), (.05, .02, .04), clair(g, .3), rot=[30, 0, -20])
@recette('rocaillon', 'quadrupede')
def _(m):
    g = '#6e6460'; b = trapu(m, g, '#b8a48c', '#a8937c', t=(.31, .27, .24), corps=(.37, .33, .34), ty=.43, griffes='#e8dccb'); b.masque('#b8a48c', 'rond').visage('#c4722a', l=.18)
    for a, e, r in ((0, 62, .12), (45, 46, .09), (84, 26, .1), (120, 46, .11), (100, -6, .09), (150, 18, .1), (178, 50, .12), (60, 70, .08)):
        for s in ((1, -1) if a % 178 else (1,)): p, n = b.C.vers(a * s, e); m.boule(plus(p, n, -.02), (r, r * .8, r * .9), '#a89c94' if r > .1 else '#8a7e78', det=None)
    m.boule((0, .7, .16), (.09, .1, .08), '#c4b8ae', os='tete', det=None); m.boule((.26, .46, .16), (.07, .09, .08), '#8a7e78', os='tete', mir=True)
@recette('titanroc', 'quadrupede')
def _(m):
    g = '#6e5f50'; b = trapu(m, g, '#8e7c68', '#5e5044', t=(.27, .25, .23), corps=(.36, .34, .36), haut=.24, r=.105, ty=.46, z=.22, griffes='#d8c8b0'); b.visage('#3a9ad8', l=.2, sourcil=6); b.cristauxdos('#3fa8ec', .3, .08, ou=((40, 60), (72, 46), (100, 34), (125, 52), (150, 26)), milieu=(80, 50, 25)); b.cristaux('#3fa8ec', .22, .06, 3)
    b.taches('#6a8a3f', 6, .06, angles=((60, 10), (-80, 20), (120, 0), (-130, 30), (170, 0), (-40, 30))); m.boule((.3, .42, .12), (.12, .15, .13), sombre(g, .1), os='patte.av', mir=True)
    for q in (.13,): m.boule((q, .62, .3), (.06, .03, .04), clair(g, .25), os='tete', mir=True)
@recette('bourgeonne', 'bipede')
def _(m):
    v, f, ro = '#8cbc48', '#4f8f34', '#f0709a'; b = debout(m, v, '#a8d060', t=(.28, .25, .25), corps=(.17, .2, .15)); b.visage('#6a3a20', sourcil=16, l=.15); m.feuille((.24, b.T.c[1] - .06, .03), (1, -.1, .1), .24, .11, f, os='tete', mir=True); h = b.T.c
    for r, (n, inc, l, c) in enumerate(((6, .34, .36, ro), (5, .16, .42, clair(ro, .18)), (3, .05, .44, clair(ro, .45)))):                                     # le bouton de fleur
        for i in range(n): d = pol(360 * i / n + 30 * r); m.pointe((d[0] * .2, h[1] + .1, h[2] + d[2] * .18), (d[0] * (-.05 + inc * .2), 1, d[2] * (-.05 + inc * .2)), l, .13, c, ep=.06, os='tete', profil=[[-1, .7], [-.5, 1], [0, .86], [.55, .45], [1, 0]])
    for i in range(7): d = pol(i * 51 + 25); m.feuille((d[0] * .1, .5, d[2] * .09), (d[0], -.4, d[2]), .17, .07, f if i % 2 else '#6aa83e', det='petit', nervure=False)
    b.queue_pompon(f, .05)
@recette('fleurette', 'bipede')
def _(m):
    v, ro, pe = '#4f8f3a', '#f090ae', '#ffe9cc'; b = debout(m, pe, pe, t=(.26, .25, .235), corps=(.13, .18, .12), r=.034, pied=v, main=pe, ventre=False); T = b.T
    m.goutte((0, T.c[1] + .055, -.035), (.31, .27, .29), v, os='tete', profil=CLOCHE, det='fin'); m.masque(T, 0, -.3, .76, .66, pe, sort=.14); T.masques = T.masques[-1:]; b.visage('#2f8a3f', joues='#ff9a9a', l=.12, v=-.16)
    for a in (-90, -60, 60, 90, 130, 180, -130): d = pol(a); m.pointe((d[0] * .26, T.c[1] - .02, d[2] * .23 - .03), (d[0] * .5, -1, d[2] * .5), .24, .08, v if a % 60 else '#64a848', ep=.05, os='tete', profil=PETALE)
    m.fleur((0, T.c[1] + .3, .06), .19, ro, '#ffd23f', os='tete', incline=52); m.fuseau((.0, 1.06, .1), (.05, 1.2, .1), .008, .006, '#ffd23f', os='tete', mir=True, det='petit'); m.boule((.05, 1.2, .1), .02, '#ffc93a', os='tete', mir=True, det='petit')
    for r, (y, l, c) in enumerate(((.4, .27, ro), (.44, .2, '#ffc0d2'))):                              # la jupe de pétales
        for i in range(9): d = pol(i * 40 + 20 * r); m.pointe((d[0] * .07, y, d[2] * .06), (d[0], -.75, d[2]), l, .08, c, ep=.022, profil=PETALE)
    for i in range(6): d = pol(i * 60); m.feuille((d[0] * .06, .5, d[2] * .06), (d[0], -.25, d[2]), .14, .05, '#64a848', nervure=False, det='petit')
@recette('bouquetine', 'quadrupede')
def _(m):
    v, cr, ro = '#5f9a3e', '#f4eab8', '#f08098'; b = quadru(m, v, cr, '#4a7a30', haut=.24); b.masque(cr, 'coeur').visage('#d0305a', nez='#c86a5a', bouche='chat', l=.1, joues='#ffa8a0'); b.oreilles('large', '#8abf58', h=1.05, l=1.15); m.fleur(b.haut(1.05, .08), .19, ro, '#ffc93a', os='tete', incline=30, ep=.026)
    for q in (-1, 1): m.fleur((.17 * q, b.T.c[1] + .18, .27), .06, '#ffffff', '#ffd23f', os='tete', incline=20)
    for i in range(9): d = pol(i * 40); m.boule((d[0] * .19, .52, .04 + d[2] * .17), .062, v if i % 2 else '#7ab850', det=None); i % 3 == 0 and m.fleur((d[0] * .22, .5, .05 + d[2] * .22), .055, ro, '#ffd23f', incline=10, ep=.02)
    b.poitrail('#d8d878', .09); b.taches('#7ab850', 7, .045); m.fleur(plus(b.derriere(.4), (0, .05, -.05)), .1, ro, '#ffd23f', os='queue', incline=60); b.queue_pompon('#7ab850', .07)
@recette('anguillo', 'serpent')
def _(m):
    bl, cl, j = '#2f5fc0', '#c4e4fb', '#ffe08a'; b = ver(m, bl, cl, t=(.25, .22, .23), R=(.18, .16, .135, .1, .07)); b.masque('#5f94e0', 'rond').visage('#1f3f9a', l=.12, dv=.34)
    for d, l in (((1, .55, -.1), .24), ((1, .1, -.1), .21), ((.8, -.35, -.1), .16)): m.pointe((.2, b.T.c[1], .06), d, l, .07, j, ep=.022, os='tete', mir=True, profil=PETALE); m.pointe((.2, b.T.c[1], .08), d, l * .7, .02, bl, ep=.016, os='tete', mir=True, profil=FEUILLE, det='petit')
    for i, (z, l) in enumerate(((.1, .15), (.02, .19), (-.07, .15))): m.pointe((0, b.T.c[1] + .16, z), (0, 1, -.5), l, .07, bl if i == 1 else j, ep=.03, os='tete', profil=PETALE)
    for o, p, r in b.P: m.pointe(plus(p, (0, r * .8, 0)), (0, 1, -.6), .12, .05, j, ep=.02, os=o, profil=PETALE)
    b.nageoires(sombre(bl, .15), l=.17, w=.05, bout=j); m.pointe(b.P[-1][1], (0, .6, -1), .22, .1, j, ep=.03, os='queue', profil=PETALE); b.rayures(j, n=2, l=.07)
@recette('electranguille', 'serpent')
def _(m):
    bl, cl, j = '#2f5a9a', '#7fc0e8', '#ffe23a'; b = ver(m, bl, cl, c2='#26508c', t=(.26, .22, .23), R=(.19, .17, .145, .115, .08), long=.7); b.masque('#1f3f70', 'yeux').visage('#e8a81a', l=.2, sourcil=(18, j)); b.antennes(bl, j, r=.065, lum=True, t=1.1)
    b.lame_front(j, .12, .04, z=.12)
    for d, l in (((1, -.2, .1), .24), ((.8, -.75, .1), .22)): m.pointe((.15, .46, .04), d, l, .085, '#5fa0d8', ep=.022, os='bras', mir=True, profil=PETALE, attache=l > .23); m.pointe((.15, .46, .06), d, l * .7, .03, j, ep=.018, os='bras', mir=True, profil=FEUILLE, det='petit', lum=True)
    for o, p, r in b.P: m.boule(plus(p, (0, r * .9, 0)), (r * .35, .025, r * .5), j, os=o, lum=True, det='petit'); m.boule(plus(p, (r * .85, r * .3, 0)), (.02, .03, .05), j, os=o, lum=True, det='petit'); m.boule(plus(p, (-r * .85, r * .3, 0)), (.02, .03, .05), j, os=o, lum=True, det='petit')
    p = b.P[-1][1]; m.boule(plus(p, (0, .04, -.1)), .06, j, os='queue', lum=True); b.rayures(j, n=2, l=.06, lum=True)
@recette('tisonnet', 'bipede')
def _(m):
    br = '#6a3a28'; C = m.goutte((0, .35, 0), (.33, .29, .29), br, profil=[[-1, .72], [-.92, .9], [-.7, .99], [0, 1], [.7, .97], [.9, .86], [1, .6]], det='fin'); b = Bete(m, br, '#8a4e34', C); b.visage('#f0641e', v=-.02, dv=.4, joues='#c8502a', l=.12)
    m.patte(.16, .05, .12, .08, '#5a3020', 'jambe', rp=.095); b.flamme(FEU, l=.46, w=.17, y=.85, langues=4); b.fissures('#ff7a1e', h=.09); b.bras('#5a3020', r=.05, bas=.12, y=.05, sort=.08); b.bulles('#ff9a1f', ou=((.24, .86, 0, .022), (-.25, .78, .03, .026), (.2, 1.0, 0, .016), (-.18, 1.02, 0, .018)), os='tete')
    for a, e in ((60, 60), (-70, 58), (140, 60), (-130, 56)): b.m.tache(C, a, e, .07, .05, clair(br, .15), angles=True, ep=.02, det=None)
@recette('fumerolle', 'quadrupede')
def _(m):
    r, g = '#d8521e', '#5a4038'; b = trapu(m, r, '#ffc890', '#b83e18', t=(.26, .23, .23), corps=(.31, .3, .31), dos=g, ty=.45, z=.2, griffes='#ffe0b0'); b.masque('#ffb070', 'bas').visage('#f0c02a', sourcil=10, l=.14, dv=.38); b.flamme(FEU, l=.28, w=.1, langues=2)
    for a, e in ((50, 40), (85, 20), (120, 40), (150, 12), (180, 40), (100, 62)):                      # la carapace de pierre et ses cheminées
        for s in ((1, -1) if a != 180 else (1,)): p, n = b.C.vers(a * s, e); m.boule(plus(p, n, -.01), (.1, .08, .1), '#6e5248' if e % 3 else '#7e6054', det=None)
    m.fuseau((0, .66, -.12), (0, .8, -.13), .11, .085, g); m.forme('cylindre', (0, .8, -.13), (.06, .02, .06), '#ff9a1f', lum=True)
    for x, y, q in ((0, .9, .075), (-.09, .98, .09), (.05, 1.02, .08), (-.03, 1.1, .075), (-.14, 1.08, .06)): m.boule((x, y, -.14), q, '#c4b4b0', os='queue')
    b.fissures('#ff9a1f', b.C, ou=((70, -8), (-70, -8), (130, -10), (-130, -10)))
@recette('matoudoux', 'quadrupede')
def _(m):
    r = '#f090a8'; b = quadru(m, r, '#ffdce0', '#ffdce0', haut=.25); b.poitrail('#ffdce0').masque('#ffdce0', 'bas').visage('#7a3fc0', nez='#d8406a', bouche='chat', joues='#ff7a90'); b.oreilles('chat', '#8a4a80', h=1.1); b.houppette('#ffc0cc', .16).joufflu(); b.echarpe('#d8304a')
    m.boule((.02, .43, .24), (.036, .036, .02), '#ffb83a'); b.queue_renard('#ffdce0', t=1.05); b.rayures('#e07090', n=3, l=.07)
@recette('mouettine', 'oiseau')
def _(m):
    b = piaf(m, '#4f94e4', '#ffffff', patte='#f0a03a', ailes=['#2f62b8', '#4f94e4', '#8fc0f6'], corps=(.21, .23, .19)); b.masque('#ffffff', 'coeur').visage('#2f5fc0', bouche=None, v=-.12, joues='#ffb0b0'); bec(b, -.4, .045, .08); m.boule(b.T.point(0, -.6)[0], (.022, .014, .02), '#e0485a', os='tete', det='petit'); b.bonnet('#2f86d8', '#f4faff', '#5fb0f0')
@recette('albatrosse', 'oiseau')
def _(m):
    b = piaf(m, '#e6f0fc', '#ffffff', patte='#f0a83a', ailes=['#2f5a9a', '#4f86d0', '#c4dcf6'], env=.42, monte=-.5, larg=.075, corps=(.22, .25, .2), t=(.22, .2, .2), haut=.18, queue=['#2f5a9a', '#4f86d0']); b.masque('#7fb0ea', 'yeux').visage('#3a6ad0', bouche=None, sourcil=20, v=.02); bec(b, -.3, .055, .15); b.huppe(['#7fb0ea', '#b8d4f4'], .22, .055, n=4, ecart=22); b.poitrail('#ffffff', .1); b.cou_nuage('#dceafa', .06, 9)
@recette('flocounet', 'bipede')
def _(m):
    c = '#dcf0ff'; b = debout(m, c, '#ffffff', t=(.29, .26, .25), corps=(.19, .2, .16), pied='#a8d4f8', main='#a8d4f8'); b.visage('#2f74d8', joues='#ffb8c8', bouche='chat', l=.12)
    for i in range(7): a = math.radians(-78 + 26 * i); m.cristal((math.sin(a) * .22, b.T.c[1] + math.cos(a) * .2, .0), (math.sin(a), math.cos(a), 0), .3 if i == 3 else .22, .085, '#8fc8f8' if i % 2 else '#c4e4ff', os='tete')
    for a in (-1, 1): m.boule((.3 * a, b.T.c[1] - .06, -.02), (.1, .14, .07), '#a8d4f8', os='tete'); m.boule((.34 * a, b.T.c[1] - .04, .03), (.05, .08, .05), '#e6f6ff', os='tete')
    b.etoile(b.T, 0, .6, .055, '#7fc0f8', face=True, branches=6); b.etoile(b.C, 0, .0, .05, '#8fc8f8', face=True, branches=6); b.queue_pompon('#ffffff', .07)
@recette('blizzardine', 'quadrupede')
def _(m):
    c, f = '#a4d0f8', '#5f9ee8'; b = quadru(m, c, '#ffffff', '#7fb8f0', haut=.3, cou=.02); b.poitrail('#ffffff', .1).masque('#ffffff', 'coeur').visage('#2f7ad8', sourcil=14, nez='#4a6ab0', bouche='chat', l=.1); b.oreilles('fennec', '#e6f4ff', h=1, l=.75, bout=f); b.houppette('#e6f4ff', .18, .06); b.lame_front(f, .14, .04, y=.55, z=.2, d=(0, 1, .3)); b.joufflu('#e6f4ff', .16)
    for q, os in ((1, 'queue'),):                                                                      # les rubans de vent glacé
        for h_, t_ in ((.5, 1), (.36, .8)): P = [(0, h_, -.24), (.16 * t_, h_ + .02, -.26), (.32 * t_, h_ - .04, -.2), (.42 * t_, h_ + .08, -.12), (.4 * t_, h_ + .19, -.08), (.31 * t_, h_ + .17, -.07)]; m.chemin(P, .045, .02, '#c4e6ff' if t_ == 1 else f, os='queue', mir=True, det=None)
    for x, y in ((.44, .3), (.36, .82)): 
        for t in (0, 60, 120): m.boule((x, y, .02), (.007, .045, .007), '#7fc4ff', rot=[0, 0, t], os='queue', mir=True, lum=True, det='petit')
    b.taches(f, 4, .035)
@recette('lampionne', 'fantome')
def _(m):
    j, p, f = '#ffcf6a', '#8a3f8a', '#d86a90'; C = m.goutte((0, .5, 0), (.29, .27, .27), j, profil=[[-1, .5], [-.8, .8], [-.4, 1], [.2, .98], [.7, .8], [1, .5]], det='fin', lum=False); b = Bete(m, j, '#fff0b8', C); b.visage('#8a2a5a', v=-.02, joues='#ff8a7a', bouche='sourire', l=.12); m.pointe(C.point(0, -.22)[0], (0, -.4, 1), .05, .018, '#f0963a', os='corps', det='petit')
    for r, (y, l, w, n) in enumerate(((.7, .27, .11, 9), (.78, .2, .09, 7))):                         # le chapeau de pétales violets
        for i in range(n): d = pol(360 * i / n + 20 * r); m.pointe((d[0] * .08, y, d[2] * .08), (d[0], -.42 + .3 * r, d[2]), l, w, p if i % 2 else '#a855a0', ep=.03, os='tete', profil=PETALE)
    m.goutte((0, .84, 0), (.16, .13, .15), '#6f3078', os='tete', profil=CLOCHE, attache=True); m.fuseau((0, .92, 0), (0, 1.02, 0), .02, .016, '#e8a83a', os='tete')
    P = [(0, 1.0, 0), (-.07, 1.03, 0), (-.1, 1.12, 0), (-.03, 1.19, 0), (.04, 1.15, 0)]; m.chemin(P, .02, .014, '#e8a83a', os='tete'); m.cristal((.05, 1.02, 0), (0, 1, 0), .13, .035, '#ffd24a', os='tete', lum=True)
    for i in range(7): d = pol(i * 51); m.pointe((d[0] * .08, .28, d[2] * .08), (d[0] * .5, -1, d[2] * .5), .16, .06, '#6f3078' if i % 2 else p, ep=.03, os='queue', profil=PETALE, attache=i == 0)
    m.boule((0, .12, 0), (.035, .05, .035), '#c0387a', os='queue'); m.pointe((.25, .42, .05), (.9, -.8, .1), .2, .055, '#f08aa0', ep=.03, os='bras', mir=True, profil=PETALE, attache=True)
@recette('moussaille', 'quadrupede')
def _(m):
    g, v = '#8a8678', '#7fa83a'; b = trapu(m, g, '#a8a494', '#6e6a60', t=(.32, .27, .25), corps=(.37, .33, .35), ty=.4, dos=v); b.visage('#4f8a2a', u=.42, l=.12, r=.24); T = b.T
    m.goutte((0, .57, .02), (.4, .22, .4), v, os='corps', profil=CLOCHE, det='fin'); m.goutte((0, .57, .17), (.31, .17, .25), v, os='tete', profil=CLOCHE, det='fin')
    for i in range(14): d = pol(i * 25.7); q = (d[0] * .39, .43 - .03 * (i % 2), .0 + d[2] * .39); m.boule(q, (.075, .06, .06), v if i % 2 else '#98c04a', os='tete' if d[2] > .75 else 'corps', det=None)
    for a, e, c in ((35, 56, '#f08098'), (-30, 60, '#ffffff'), (-60, 38, '#f0a04a'), (100, 50, '#ffffff'), (160, 45, '#f08098'), (-130, 48, '#ffd23f')): d = pol(a, e); m.fleur((d[0] * .37, .57 + d[1] * .2, .02 + d[2] * .38), .055, c, '#ffc93a', incline=50, ep=.014)
    for d in ((0, 1, 0), (.7, .8, .1), (-.7, .8, .1)): m.feuille((0, .77, .05), d, .16, .06, '#5a9a34', os='corps', nervure=False)
    b.taches('#6e6a60', 4, .035, angles=((60, -30), (-65, -25), (120, -20), (-120, -24)))
@recette('arcanciel', 'griffon')
def _(m):
    c = '#fdf0f8'; b = quadru(m, c, '#ffffff', '#ffc0e0', haut=.2, corps=(.17, .16, .21)); b.cou_nuage('#ffffff', .085); b.cou_nuage('#e0ccf8', .06, y=.4, z=.02); b.visage('#3a8ae0', joues='#ffb0d0', bouche='chat', l=.12, sourcil=10); b.antennes('#c8a0e0', '#f070c8', r=.055)
    P = [plus(b.T.point(math.cos(math.radians(a)) * r, .55 + math.sin(math.radians(a)) * r)[0], (0, 0, .004)) for a, r in ((0, .2), (70, .19), (140, .17), (210, .15), (280, .11), (350, .06))]; m.chemin(P, .016, .012, '#f4a0d0', os='tete')
    b.ailes_feuilles(['#a8c4fa', '#e0a8f0', '#ffb8dc'], env=.46, w=.13, y=.6, profil=PLUME); b.queue_renard('#e0a8f0', '#fdf0f8', t=.75); b.laine('#ffe0f0', .06, ou=((92, 10), (130, 20), (150, -10), (100, -30)))
def sapin(m, c='#3f8a5a', neige='#f4fbff', n=1, **k):
    b = rond(m, c, neige, r=(.29, .38, .27), profil=GOUTTE, pied='#2f6a45', y=.42, ventre=None, **k); return b
@recette('flocapin', 'bipede')
def _(m):
    b = sapin(m); C = b.C; b.visage('#6a4fd0', v=-.34, u=.4, bouche='ouverte', joues='#ff9aa8', l=.16)
    for i in range(9): d = pol(i * 40); m.pointe((d[0] * .06, .72, d[2] * .06), (d[0], -1.1, d[2]), .19, .065, '#ffffff', ep=.035, os='corps', profil=PETALE)                       # la neige qui coule
    m.boule((0, .72, 0), (.09, .06, .09), '#ffffff'); m.feuille((0, .74, 0), (.3, 1, 0), .26, .1, '#2f7a4a', ep=.024); b.piquants('#cfe8f4', .12, .055, ou=((78, 4), (88, -26), (110, 12), (130, -20), (150, 10)), milieu=(30, 0, -25)); b.bras('#3f8a5a', r=.045, bas=.08, y=-.45, sort=.09)
@recette('givrapin', 'bipede')
def _(m):
    b = sapin(m); C = b.C; b.visage('#6a4fd0', v=-.3, u=.4, joues='#a8d8e8', l=.1); m.masque(C, 0, -.72, .46, .2, '#f4fbff'); b.pousse('#3f9058', 2, .27, .1, tige=.09); b.lame_front('#ffffff', .15, .04, y=.12, z=.17, d=(0, 1, -.35))
    b.piquants('#cfe8f4', .15, .06, ou=((80, 2), (92, -24), (112, 14), (132, -14), (150, 12)), milieu=(35, 5, -22)); b.bras('#cfe8f4', r=.045, bas=.08, y=-.45, sort=.09); b.taches('#ffffff', 6, .025, angles=((-40, 10), (50, 20), (70, -40), (-60, -36), (150, 0), (-140, 20)))
@recette('sapinoble', 'bipede')
def _(m):
    v = '#3f8a5a'; b = rond(m, v, '#f4fbff', r=(.34, .4, .31), profil=OEUF, pied='#2f6a45', rp=.1, ventre='grand'); b.masque('#f4fbff', 'yeux'); b.visage('#5a4ac8', v=.0, l=.1, dv=.3, nez='#4a5a6a')
    for a, w in ((-70, .1), (-40, .1), (40, .1), (70, .1)): d = pol(a, 0); m.pointe((d[0] * .3, .38, d[2] * .29), (d[0] * .9, -.7, d[2] * .2), .2, w, '#ffffff', ep=.04, profil=FEUILLE)                      # la barbe blanche
    for i in range(5): t = math.radians(-60 + 30 * i); m.feuille((math.sin(t) * .06, .78, 0), (math.sin(t), math.cos(t), -.05), .28 - .04 * abs(i - 2), .085, v if i % 2 else '#2f7a4a', ep=.03)
    b.lame_front('#ffffff', .17, .05, y=.5, z=.18, d=(0, 1, -.4)); b.piquants('#2f7a4a', .14, .075, ou=((95, 5), (115, -20), (125, 25), (150, 0)), milieu=(40, 10, -20), profil=FEUILLE); b.bras('#2f7a4a', r=.055, bas=.13, y=-.05); b.taches('#cfe8f4', 5, .03, angles=((110, 40), (-105, 38), (160, 20), (-150, 44), (180, -30)))
@recette('pingoustar', 'oiseau')
def _(m):
    n = '#2f3347'; b = poussin(m, n, '#ffffff', r=(.33, .39, .3), patte='#f0b03a', bout='#f0b03a'); b.masque('#ffffff', 'yeux'); b.visage('#5a44c8', v=.2, bouche=None); bec(b, .02, .05, .1); b.huppe(['#f0b03a', '#ffd06a'], .17, .045, n=3); b.etoile(b.C, .62, .46, .055, '#ffc93a', face=True); b.queue_spirale('#2f3347', '#f0b03a', .8)
    m.forme('cylindre', (0, .33, 0), (.335, .012, .305), '#f0b03a', det='fin')
@recette('moufflet', 'quadrupede')
def _(m):
    c = '#f6ecfa'; b = rond(m, c, '#ffffff', r=(.33, .29, .3), quatre_=True, pied='#8a6a5a', rp=.08, ventre=None, y=.4); b.laine('#ffffff', .11, ou=((58, 44), (88, 20), (74, -14), (100, -36), (122, 40), (130, 4), (128, -28), (160, 26), (162, -10), (32, 66), (110, 68), (40, -52))); b.visage('#7a3fc0', v=-.04, r=.26, sourcil=14, l=.14, crocs=1); b.nuage('#f6ecfa', .12); b.cornes('taureau', '#c8a878', 1.05, r=.06, bagues='#a88858'); b.taches('#e8c8a0', 3, .05, angles=((100, 10), (-110, -10), (170, 30)))
@recette('moufflor', 'quadrupede')
def _(m):
    g = '#a49aa8'; b = quadru(m, g, '#fdf4f0', '#7a7080', corps=(.2, .19, .24), haut=.22, r=.064); b.poitrail('#fdf4f0', .1).masque('#c4bac6', 'rond').museau('#fdf4f0').visage('#5a44c8', bouche='chat', crocs=1); b.belier('#d8b88a', 1.2, '#b89868'); b.oreilles('tombe', '#e8c4c8', h=.6); b.nuage('#b8aebc', .1); b.laine('#b0a6b4', .075, ou=((92, 14), (110, 40), (130, 6), (150, 30), (165, -5), (110, -25))); b.queue_pompon('#fdf4f0')
def renardglace(m, c, v, f, **k):
    b = quadru(m, c, v, f, t=k.pop('t', (.25, .22, .22)), **k); b.poitrail(v, .09).masque(v, 'coeur'); return b
@recette('glacouille', 'quadrupede')
def _(m):
    b = renardglace(m, '#9cc8f8', '#f4faff', '#6fa4ec', haut=.27); b.visage('#6a4fd0', bouche='chat', nez='#4a5ab0', l=.1); b.oreilles('chat', '#e6f2ff', h=1.2, bout='#6fa4ec'); b.lame_front('#4f8ff0', .17, .05, y=.5, z=.17, d=(0, 1, .2)); b.joufflu('#c4e0ff', .13); b.piquants('#c4e0ff', .13, .05, ou=((70, 20), (95, 10), (120, 30)), milieu=(), profil=FEUILLE); b.queue_renard('#f4faff', t=.9); b.taches('#6fa4ec', 6, .032)
@recette('cristalcerf', 'quadrupede')
def _(m):
    b = renardglace(m, '#a4bcdc', '#f4faff', '#6a86b8', haut=.36, cou=.06, r=.045, corps=(.15, .15, .23)); b.visage('#5a44c8', bouche='chat', nez='#3a3a5a', l=.1); b.oreilles('chat', '#e6f0fc', h=1.35, l=.9); b.cristaux('#4f8fe0', .24, .055, 3, y=.8); b.cristauxdos('#6fa8ec', .17, .045, ou=((62, 30), (90, 40), (120, 45)), milieu=(60, 30)); b.joufflu('#c8d8ee', .1)
    for z, o in ((.1, 'patte.av'), (-.19, 'patte.ar')): m.cristal((.12, .24, z), (1, .6, 0), .1, .03, '#6fa8ec', os=o, mir=True)
    b.queue_plumes(['#c8d8ee', '#6a86b8'], .2, .05, monte=.4)
@recette('nevelou', 'fantome')
def _(m):
    c = '#dcecff'; b = esprit(m, c, '#ffffff', r=(.32, .33, .29), y=.5, profil=HAUT_OEUF, pan=5); b.visage('#6a4fd0', v=-.05, joues='#a8c8f8', l=.14); b.nuage('#ffffff', .13, y=.9); m.boule((.35, .46, .02), .07, '#ffffff', os='bras', mir=True, attache=True); m.boule((.4, .5, .02), .05, '#eef6ff', os='bras', mir=True)
    for i in range(6):                                                                                 # la poudreuse qui tourbillonne
        a = 60 * i; d = pol(a); m.chemin([(d[0] * .46, .3 + .08 * i, d[2] * .46), plus((0, .36 + .08 * i, 0), pol(a + 14), .48), plus((0, .37 + .08 * i, 0), pol(a + 28), .46)], .02, .008, '#8fc8f8', os='satellite'); m.boule(plus((0, .42 + .08 * i, 0), pol(a + 45), .47), .016, '#ffffff', os='satellite', det='petit')
    b.reflet()
@recette('blizzarou', 'quadrupede')
def _(m):
    g = '#b0bcd6'; b = quadru(m, g, '#f4f8ff', '#94a2c4', corps=(.22, .2, .24), haut=.2, r=.066); b.poitrail('#f4f8ff', .1).masque('#c8d2e6', 'rond').visage('#5a44c8', nez='#3a3a5a', bouche='chat', l=.12); b.oreilles('tombe', '#94a2c4', h=.75, l=1.2); b.nuage('#ffffff', .11); b.joufflu(l=.14); b.queue_renard('#ffffff', '#7fb4ec', t=1.25)
    for x, r in ((-.05, .03), (0, .04), (.05, .03)): m.boule((x, .32, .25), (r, r, .02), '#dff0ff')


# ================================================================ le désert, la bambouseraie, le volcan…
def renardsable(m, c, v, bl, **k):
    b = quadru(m, c, v, k.pop('bas', bl), t=(.26, .235, .235), **k); b.poitrail(v); return b
@recette('sablinot', 'quadrupede')
def _(m):
    b = renardsable(m, '#e8bc78', '#fdf0d4', '#4f64c0', haut=.18, r=.062); b.masque('#fdf0d4').museau('#fdf0d4').visage(VIOLET, bouche='chat'); b.oreilles('chat', '#fdf0d4', c='#4f64c0', h=1.15); b.rayures('#4f64c0', n=3); b.rayures('#4f64c0', b.T, n=2, l=.05, el=-12, de=80); b.queue_renard('#4f64c0', t=.75)
@recette('dunardo', 'quadrupede')
def _(m):
    b = renardsable(m, '#e2b068', '#fdeac4', '#fdeac4', haut=.24); b.masque('#fdeac4').museau('#fdeac4').visage('#3f5ad0', bouche='chat', sourcil=8); b.oreilles('chat', '#f4d49a', h=1.2, bout='#4f64c0'); b.rayures('#4f64c0', n=4); b.rayures('#4f64c0', b.T, n=2, l=.05, de=84); b.queue_renard('#4f64c0', t=.95); b.houppette(l=.1)
@recette('pharaodune', 'quadrupede')
def _(m):
    b = renardsable(m, '#c49458', '#fdeac8', '#e8cc98', haut=.3, cou=.03); b.masque('#fdeac8', 'coeur').museau('#fdeac8').visage('#6a3fb0', bouche='chat', sourcil=16); b.oreilles('chat', '#4f64c0', h=1.3, bout='#fdeac8'); b.collier('#4f64c0', '#ffc93a', 'losange')
    for i in range(7): d = pol(-60 + 20 * i); m.pointe((d[0] * .14, .54, .03 + d[2] * .15), (d[0] * .8, -1, d[2] * .8), .13, .035, '#4f64c0' if i % 2 else '#ffc93a', ep=.02, det='petit')           # le grand collier de pharaon
    b.queue_spirale('#c49458', '#4f64c0', 1.15); b.rayures('#4f64c0', n=3); b.lame_front('#ffc93a', .1, .03, y=.6, z=.18, d=(0, 1, .1))
@recette('cactipique', 'quadrupede')
def _(m):
    v = '#5fae5a'; b = rond(m, v, '#d4f0a0', r=(.33, .31, .3), quatre_=True, pied='#6fbf64', rp=.085); b.visage(VIOLET, v=.0, joues='#ff9a9a', l=.09, r=.24); m.tache(b.T, 0, -.44, .018, .014, '#f08098', couche=4)
    b.piquants('#d8e8a0', .1, .05, ou=((60, 48), (92, 30), (78, 4), (120, 46), (130, 12), (105, -16), (150, 28), (158, -8)), milieu=(80, 58, 36, 14, -8)); b.fleur('#ff6f94', '#ffd23f', .15, az=-22, el=62); b.taches('#f08098', 4, .025, angles=((70, -30), (-72, -26), (95, 14), (-98, 10)))
@recette('cactarose', 'quadrupede')
def _(m):
    v = '#3f8a5a'; b = quadru(m, v, '#e8f4b0', '#e8f4b0', haut=.26, corps=(.19, .19, .23), cou=.02); b.masque('#e8f4b0', 'bas').visage('#4a4ac0', bouche='sourire', l=.14); m.fleur(b.haut(1.0, .03), .2, '#f0508a', '#ffd23f', n=6, os='tete', incline=68, ep=.03); m.fleur(b.haut(1.08, .03), .12, '#ff8ab4', '#ffd23f', os='tete', incline=68)
    b.piquants('#d8e8a0', .08, .03, milieu=(75, 50, 25)); b.piquants('#d8e8a0', .07, .028, E=b.T, ou=((95, 20), (130, 30), (150, 0), (110, -20)), milieu=(50, 20, -10)); b.taches('#e8608a', 6, .03, angles=((62, 10), (-66, 0), (95, 20), (-100, 25), (130, 0), (-140, 10))); b.queue_pompon('#f4f8d8', .09); b.poitrail('#e8f4b0', .06)
@recette('scarabelle', 'insecte')
def _(m):
    t, j = '#1f8a8a', '#f5bc2a'; C = m.boule((0, .42, 0), (.33, .31, .32), t, det='fin'); b = Bete(m, t, '#38a8a4', C); b.visage(VIOLET, v=-.02, r=.26, bouche='chat', l=.1); b.antennes(t, j, forme=(.042, .085, .04), t=1, os='antenne'); m.pointe(C.point(0, .62)[0], (0, 1, -.35), .16, .06, j, ep=.03, os='corps'); m.pointe((.01, .72, .02), (1, .1, .3), .12, .04, j, ep=.025, mir=True)
    m.boule((.012, .45, -.06), (.335, .31, .31), sombre(t, .12), rot=[0, 8, 0], os='aile', mir=True, det='fin'); m.boule((0, .47, -.07), (.012, .315, .32), j, det='fin')
    for i, (x, z) in enumerate(((.17, .16), (.25, -.03), (.18, -.2))): m.fuseau((x * .8, .22, z), (x, .07, z), .045, .045, t, os='patte.%d' % (i + 1), mir=True, attache=True, det='petit'); m.boule((x * 1.05, .05, z + .03), (.07, .05, .085), j, os='patte.%d' % (i + 1), mir=True)
    b.reflet('#b8f0ec')
@recette('scaradore', 'insecte')
def _(m):
    t, j = '#1f7f80', '#f5bc2a'; b = bestiole(m, t, '#2f9a96', c2=j, t=(.27, .24, .24), corps=(.21, .2, .2), pied=j, pattes=t, bras=False, abdomen=[t, j, t]); b.visage(VIOLET, bouche='chat', sourcil=10, l=.12); b.antennes(t, j, r=.05, os='antenne'); T = b.T
    m.cristal((0, T.c[1] + .1, T.r[2] * .86), (0, 1, -.25), .22, .075, j, os='tete')
    for s in (.1,): m.pointe((s, T.c[1] + .2, .16), (1, .3, -.3), .16, .06, j, ep=.03, os='tete', mir=True, profil=FEUILLE)
    b.ailes([j, '#ffd860', '#d8961a'], env=.42, monte=.9, larg=.08, y=.6, n=5); m.boule((0, .36, -.1), (.2, .19, .2), sombre(t, .15), det='fin')
@recette('fennechou', 'quadrupede')
def _(m):
    b = quadru(m, '#f5a860', '#ffe9c4', '#f0903a', haut=.19, corps=(.17, .16, .21), t=(.26, .235, .235)); b.poitrail().masque().visage(VIOLET, nez='#e06a3a', joues='#ff8a5a', crocs=1, l=.1); b.oreilles('fennec', '#ffe9c4', h=1.25, bout='#f0803a'); b.queue_renard('#f0803a', t=.7); b.houppette(l=.1)
@recette('fennevent', 'quadrupede')
def _(m):
    b = quadru(m, '#f0a058', '#ffe4bc', '#f08a3a', haut=.24, corps=(.18, .17, .23)); b.poitrail().masque().visage(VIOLET, nez='#e06a3a', joues='#ff8a5a', crocs=1, l=.12); b.oreilles('fennec', '#f0803a', c='#f0803a', h=1.1, l=.8); b.queue_renard('#fdf0dc', '#f0903a', t=.95); b.joufflu('#ffe4bc', .1)
@recette('simoufen', 'quadrupede')
def _(m):
    b = quadru(m, '#c08a50', '#fff0cc', '#f08a3a', haut=.27, corps=(.18, .17, .24)); b.poitrail('#fff0cc', .12).cou_nuage('#fbe2b0', .062); b.masque('#fff0cc', 'coeur').masque('#ffe0a0', 'front').museau('#fff0cc').visage('#5a3ab0', crocs=1, bouche='chat', sourcil=8); b.oreilles('fennec', '#f0b070', c='#e08038', h=1.15, l=.8); b.queue_renard('#fff0cc', '#e08038', t=1.1); b.joufflu('#d8a060', .13); b.houppette('#ffe8b8', .14)
def panda(m, c, n, f, t=(.31, .28, .27), **k):
    b = debout(m, c, clair(c, .4), t=t, corps=(.25, .24, .21), main=n, pied=n, r=.066, **k); b.masque(n, 'yeux') if k.get('zz') else None; m.oreille(b.T, 52, 50, .1, 0, n, sombre(n, .3), ronde=True); m.boule((.2, .4, .02), (.09, .1, .13), n, os='bras', mir=True); return b
@recette('pandouce', 'bipede')
def _(m):
    n = '#3f4456'; b = panda(m, '#ffffff', n, 0); m.masque(b.T, .42, -.04, .38, .42, '#5a6076', mir=True, tourne=-18); b.visage('#7a4fd8', nez=n, bouche='ouverte', l=.13); b.m.joues(b.T, .7, -.42, .045, '#8fc85a'); b.pousse('#5fae3a', 3, .2, .085, tige=.02); b.queue_pompon('#ffffff', .07); m.chemin([(.34, .28, .2), (.36, .45, .24), (.37, .62, .27)], .022, .018, '#7fbf4a', os='bras'); m.feuille((.365, .56, .26), (1, .6, 0), .12, .04, '#5fae3a', os='bras', det='petit')
@recette('pandarbre', 'bipede')
def _(m):
    n = '#4a4e60'; b = panda(m, '#c8cad2', n, 0, t=(.32, .29, .28)); m.masque(b.T, .42, -.04, .38, .42, '#7a7e90', mir=True, tourne=-18); b.visage('#7a4fd8', nez=n, bouche='chat', l=.11); m.joues(b.T, .7, -.42, .045, '#8fc85a'); b.pousse('#4f9a34', 3, .27, .11, tige=.03)
    for i in range(8): d = pol(i * 45 + 20); m.feuille((d[0] * .16, .58, d[2] * .14), (d[0], -.5, d[2]), .17, .06, '#5fae3a' if i % 2 else '#7fc850', det='petit', nervure=False)                    # un collier de feuilles de bambou
    b.taches('#7a9a5a', 4, .05, angles=((120, 30), (-130, 10), (170, 40), (150, -10))); b.queue_pompon('#c8cad2', .07); m.oreille(b.T, 52, 50, .1, 0, n, '#8fc85a', ronde=True)
def bambou(m, y0, h, r, n, c, os='corps', x=0, z=0):
    """une tige de bambou, avec ses nœuds"""
    for i in range(n): m.fuseau((x, y0 + h * i / n, z), (x, y0 + h * (i + 1) / n, z), r, r * .96, c if i % 2 else clair(c, .1), os=os); m.forme('cylindre', (x, y0 + h * (i + 1) / n, z), (r * 1.08, .014, r * 1.08), sombre(c, .22), os=os)
@recette('bambouli', 'bipede')
def _(m):
    v = '#7fc05a'; b = debout(m, v, '#c4e89a', t=(.23, .25, .22), corps=(.17, .2, .15), jr=.065, r=.04); b.visage('#6a4fd8', nez='#e0609a', bouche='ouverte', l=.13, r=.26); b.pousse('#4f9a40', 2, .28, .1, tige=.08); b.anneaux('#5aa045', (-.3, .3), ep=.01); b.anneaux('#5aa045', (.72,), b.T, ep=.012); b.queue_pompon('#4f9a40', .045)
@recette('bambouclier', 'bipede')
def _(m):
    v = '#6ab04a'; b = debout(m, v, '#d8f0a8', t=(.24, .27, .23), corps=(.2, .25, .17), jr=.07, r=.045, main='#4f9040'); b.masque('#d8f0a8').visage(VIOLET, bouche='sourire', l=.14); b.pousse('#3f8a34', 1, .3, .12, tige=.07, penche=.35)
    for a in (90, 125, 160, 200, 235, 270): d = pol(a); m.pointe((d[0] * .12, .56, d[2] * .12), (d[0], -1.5, d[2]), .4, .1, '#4f9a40' if a % 2 else '#5fae4a', ep=.03, profil=FEUILLE)                       # la cape de feuilles
    b.anneaux('#4f9040', (-.35, .25), ep=.012)
    for q in (1,): P = (.36, .3, .13); m.forme('cylindre', P, (.15, .035, .19), '#8fc860', rot=[0, 0, 82], os='bras', det='fin'); m.forme('cylindre', plus(P, (.02, 0, 0)), (.1, .03, .13), '#c4e89a', rot=[0, 0, 82], os='bras'); m.boule(plus(P, (.05, 0, 0)), .03, '#4f9040', os='bras')      # son bouclier
@recette('bambourrasque', 'quadrupede')
def _(m):
    v = '#6fa860'; b = quadru(m, v, '#d4ecb0', '#5a9048', t=(.25, .22, .22), haut=.3, r=.05, cou=.07, corps=(.15, .15, .22)); b.masque('#d4ecb0', 'bas').visage(VIOLET, bouche='sourire', l=.22, sourcil=10, dv=.4); b.pousse('#3f8a34', 1, .36, .13, tige=.05, penche=.4); b.queue_spirale(v, '#3f8a34', 1.1); b.anneaux('#4f9040', (.0,), Goutte((0, .3, .1), (.06, .1, .06), 'patte.av', [[-1, 1], [1, 1]]) if False else b.T, ep=.0) if False else None
    for z, o in ((.1, 'patte.av'), (-.18, 'patte.ar')): m.forme('cylindre', (.1, .2, z), (.06, .014, .06), '#4a8038', os=o, mir=True); m.forme('cylindre', (.1, .11, z), (.062, .014, .062), '#4a8038', os=o, mir=True)
    for i, z in enumerate((.02, -.1, -.22)): m.feuille((0, .55 - .02 * i, z), (.0, 1, -.8), .18, .07, '#4f9a40', ep=.03, nervure=False)
    b.rayures('#4a8038', n=3, l=.06)
def cerise(m, c='#f8b0c4', v='#fff0f2', r=(.31, .37, .28), profil=GOUTTE, **k):
    return rond(m, c, v, r, profil, '#f0709a', y=r[1] + .05, rp=.085, **k)
@recette('sakurette', 'bipede')
def _(m):
    b = cerise(m); b.visage(VIOLET, v=-.3, r=.23, sourcil=14, bouche='ouverte', joues='#ff7a9a', l=.13); p = b.C.vers(-34, 14)[0]; m.fleur(plus(p, (0, .03, .05)), .15, '#ffe4ec', '#f0508a', os='corps', incline=20); [m.feuille(plus(p, (0, .02, .0)), d, .19, .07, '#4f9a45') for d in ((-1, -.1, .1), (-.6, .9, 0), (.9, .5, .3))]
    b.bras('#f8b0c4', r=.044, bas=.06, y=-.35, sort=.09); m.boule(b.haut(1.02), .03, '#f0709a'); b.taches('#ffd4e0', 5, .035, angles=((60, 0), (120, 20), (-110, 0), (170, 10), (-150, 35)))
@recette('sakurelle', 'bipede')
def _(m):
    b = cerise(m, '#f59ab4', r=(.33, .37, .3), profil=OEUF); b.visage(VIOLET, v=-.12, bouche='ouverte', joues='#ff6f94', l=.12); p = b.C.vers(-26, 48)[0]; m.fleur(plus(p, (0, .04, .03)), .19, '#ffc4d4', '#e83a7a', os='corps', incline=38, ep=.028); m.feuille(p, (-1, -.2, .2), .22, .09, '#4f9a45'); m.feuille(p, (1, .75, -.1), .3, .1, '#4f9a45')
    b.bras('#f59ab4', '#f0709a', r=.05, bas=.1, y=-.2); b.taches('#ffc4d4', 7, .035); b.queue_plumes(['#ffc4d4'], .16, .06, n=3)
@recette('hanamikado', 'quadrupede')
def _(m):
    c = '#f490ae'; b = quadru(m, c, '#fff0f4', '#e0608a', haut=.24, corps=(.19, .18, .24)); b.poitrail('#fff0f4', .11).masque('#fff0f4', 'coeur').visage('#4a4ac0', bouche='chat', nez='#c84070', l=.1, joues='#ff7a9a'); b.meche(c, '#ffd0dc', h=.16, r=.12, y=.78, courbe=0)
    for q in (-1, 1): p = b.T.vers(44 * q, 44)[0]; m.fleur(plus(p, (0, .03, .03)), .11, '#ff6f9a', '#ffd23f', os='tete', incline=30); m.feuille(p, (q, .1, -.1), .22, .085, '#3f8a45', os='tete'); m.feuille(p, (q * .6, .8, -.1), .2, .08, '#5fa84a', os='tete')
    b.queue_renard('#fff0f4', c, t=1.15, cote=-1); b.queue_renard('#fff0f4', c, t=1.15, cote=1); b.joufflu('#ffc4d4', .1)
@recette('koimaje', 'poisson')
def _(m):
    ro = '#ff5f4a'; b = poisson_(m, '#f0f0f4', '#ffffff', ro, r=(.3, .3, .32), y=.52, queue=.34); b.visage('#4a4ac8', r=.24, joues='#ffb0a8', l=.14); C = b.C
    for q in ((.0, .19), (.34, .17), (-.3, .16)): m.pointe((.2, .74, 0), (1, .75 + q[0] * 2, -.1), .3, .1, ro, ep=.035, os='nageoire', mir=True, profil=PETALE); m.pointe((.2, .74, .025), (1, .75 + q[0] * 2, -.1), .22, .03, '#ffb0a0', ep=.022, os='nageoire', mir=True, profil=FEUILLE, det='petit')
    for a, e, x, y in ((0, 66, .11, .06), (35, 60, .05, .045), (-30, 56, .06, .04), (100, 20, .08, .1), (-112, 28, .1, .08), (175, 45, .12, .1), (140, -10, .08, .07), (62, -36, .08, .06), (-66, -34, .07, .07)): m.tache(C, a, e, x, y, ro, angles=True, ep=.014, det=None)
    m.boule((.13, .2, .1), (.085, .08, .1), ro, os='patte', mir=True); b.couronne('#ffc93a', '#4fa8f0', r=.08, h=.08)
@recette('lanternou', 'bipede')
def _(m):
    o = '#f59a4a'; b = rond(m, o, '#ffe48a', r=(.29, .31, .27), profil=HAUT_OEUF, rp=.09); b.visage(VIOLET, v=.02, bouche='ouverte', joues='#ff6f4a', l=.13); b.flamme(FEU_OR, l=.42, w=.12, langues=2); b.bras(o, r=.052, bas=.08, y=-.05, sort=.09); b.bulles('#ffb43a', ou=((.18, .88, 0, .02), (-.16, .94, 0, .016)), os='corps'); b.queue_pompon('#ffd24a', .05); b.reflet('#ffd8a8')
@recette('lanternix', 'bipede')
def _(m):
    o = '#d8703a'; b = debout(m, o, '#ffd06a', t=(.27, .25, .24), corps=(.19, .22, .17), main='#c05a2a', pied='#c05a2a'); b.masque('#ffd890').visage('#5a3ac0', bouche='chat', l=.12, sourcil=6); b.flamme(FEU_OR, l=.4, w=.115, langues=3)
    m.boule((0, .38, -.22), (.17, .2, .1), '#e8963a', det='fin'); [m.forme('cylindre', (0, .38 + y, -.22), (.175 * q, .014, .105 * q), '#a04a20') for y, q in ((-.1, .86), (0, 1), (.1, .86))]; m.forme('cylindre', (0, .58, -.22), (.07, .03, .05), '#6a3018')                                              # sa lanterne dans le dos
    b.queue_flamme(FEU_OR, o, t=.75)
@recette('zenkaillou', 'quadrupede')
def _(m):
    g, t = '#8a8496', '#6fd0b8'; b = rond(m, g, '#d0ccd8', r=(.4, .3, .33), profil=[[-1, .72], [-.85, .92], [-.55, 1], [-.1, .97], [.3, .84], [.65, .6], [.9, .3], [1, 0]], quatre_=True, pied=g, rp=.095, y=.37); b.visage(VIOLET, v=-.12, l=.1, dv=.32); b.taches('#c4bed0', 1, .1, angles=((-10, 62),)); m.tache(b.C, 84, 5, .07, .13, t, angles=True, mir=True, ep=.016, det=None); m.tache(b.C, 150, 25, .09, .06, t, angles=True, mir=True, ep=.016, det=None)
    for z, o in ((.27, 'patte.av'),): m.boule((.184, .09, z), (.05, .03, .03), t, os=o, mir=True)
    m.boule((0, .69, -.02), (.12, .05, .11), '#a49eb0'); m.boule((0, .745, -.02), (.075, .04, .07), '#c4bed0'); m.boule((0, .79, -.02), (.045, .03, .04), t)       # le petit cairn en équilibre
@recette('zengardien', 'bipede')
def _(m):
    g, t = '#847e94', '#7fe0c4'; b = debout(m, g, '#c8c2d2', t=(.31, .26, .27), corps=(.28, .24, .23), r=.075, main='#c8c2d2', pied='#c8c2d2', jr=.09); b.masque('#c8c2d2', 'bas').visage(VIOLET, v=.0, haut=.75, sourcil=18, l=.12); b.nuage('#eeeaf4', .1)
    for x, y, r in ((0, .62, .05), (-.17, .5, .035), (.17, .5, .035), (0, .36, .03)): m.tache(b.T, x, y, r, r, t, tourne=45, ep=.014, det=None)
    for i in range(11): d = pol(i * 32.7); m.boule((d[0] * .22, .55, d[2] * .2), .036, t if i % 3 == 0 else '#6a5a50')                                                 # son chapelet
    b.plaques('#9a94aa', ou=((90, 20), (140, 10), (180, 30)), t=.1); b.queue_pompon('#eeeaf4', .07)
def grenouille(m, v, cr, j, r=(.37, .31, .33), yeux=VIOLET, style='grand', haut=1.2, **k):
    """une grenouille assise : les yeux sur le haut, les grandes cuisses, les doigts ronds"""
    y = r[1] + .06; C = m.goutte((0, y, 0), r, v, profil=[[-1, .7], [-.88, .9], [-.55, 1], [-.1, .95], [.3, .82], [.65, .62], [.88, .4], [1, .12]], det='fin'); m.masque(C, 0, -.55, .66, .42, cr); b = Bete(m, v, cr, C)
    m.boule((r[0] * .82, r[1] * .55, -.08), (r[0] * .36, r[1] * .55, r[2] * .62), sombre(v, .06), os='patte.ar', mir=True, det='fin')
    for x, z, o in ((r[0] * .5, r[2] * .82, 'patte.av'), (r[0] * 1.02, .16, 'patte.ar')):
        m.fuseau((x, .05, z), (x * .84, r[1] * .7, z * .6), .05, .06, v, os=o, mir=True)
        for q in (-1, 0, 1): m.fuseau((x, .04, z), (x + q * .06, .025, z + .1 - abs(q) * .02), .032, .022, j, os=o, mir=True, det='petit'); m.boule((x + q * .063, .026, z + .105 - abs(q) * .02), .03, j, os=o, mir=True, det='petit')
    for q in (.5,): m.boule((r[0] * q, y + r[1] * .52, r[2] * .32), (r[0] * .3, r[1] * .34, r[2] * .34), v, mir=True, det='fin')                                  # les bosses des yeux
    b.visage(yeux, v=.28, u=.47, r=.23, style=style, haut=haut, dv=.42, l=k.get('l', .24)); return b
@recette('grenouillot', 'quadrupede')
def _(m): b = grenouille(m, '#8fcf5a', '#f8f4c0', '#f5c43a'); m.joues(b.T, .74, -.1, .045, '#ffd23f'); b.taches('#f5c43a', 4, .045, angles=((150, 40), (-150, 50), (120, 10), (-120, 5))); m.boule((0, .66, .04), (.1, .035, .09), '#f5c43a'); m.pointe((0, .62, .18), (0, -.6, 1), .08, .05, '#f5c43a', ep=.02)
@recette('grenouillard', 'quadrupede')
def _(m): b = grenouille(m, '#7fbf48', '#f8f0c0', '#f5c43a', r=(.4, .34, .35)); b.couronne('#f5c43a', '#f08a3a', r=.09, h=.09); b.taches('#5f9a34', 8, .045, angles=((150, 40), (-150, 50), (120, 10), (-120, 5), (180, 10), (90, 40), (-88, 44), (160, -20)))
@recette('roigrenouille', 'bipede')
def _(m):
    v = '#4f9a3a'; b = debout(m, v, '#f8f0b8', t=(.32, .25, .27), corps=(.29, .26, .24), pied='#f5c43a', main=v, r=.065, jr=.09); T = b.T; m.boule((.15, T.c[1] + .15, .06), (.1, .09, .1), v, os='tete', mir=True, det='fin'); b.masque('#d8e89a', 'bas').visage('#8a3fc0', v=.2, u=.45, dv=.45, l=.28, sourcil=8); b.couronne('#ffc93a', '#e8486a', r=.13, h=.13, n=6)
    for i in range(12): d = pol(i * 30); m.boule((d[0] * .24, .6, d[2] * .2), .055, '#ffffff', det=None); i % 3 == 0 and m.boule((d[0] * .27, .61, d[2] * .23), .014, '#3a3048', det='petit')
    for a in (100, 130, 155, 180, 205, 230, 260): d = pol(a); m.pointe((d[0] * .17, .57, d[2] * .15), (d[0] * .5, -1, d[2] * .5), .5, .13, '#c8304a' if a % 2 else '#e04a5a', ep=.03, profil=[[-1, .5], [.4, 1], [1, .9]])                          # le manteau royal
    b.taches('#3f8030', 5, .035, E=T, angles=((130, 20), (-120, 30), (170, 0), (-160, 40), (100, -10)))
@recette('libellumi', 'insecte')
def _(m):
    t, vi = '#4fc0b8', '#9a86f0'; b = bestiole(m, t, '#f4fbff', c2=vi, t=(.23, .21, .2), corps=(.15, .22, .14), abdomen=[t, clair(t, .35), t]); b.poitrail('#ffffff', .07).masque('#ffffff', 'coeur').visage('#3a3fb0', bouche='chat', l=.1, sourcil=10); b.antennes(t, vi, forme=(.045, .06, .035), t=1.15, os='antenne'); b.ailes_papillon(vi, '#e8dcff', '#ffffff', hl=.6, bl=.46, larg=.19); P = [(0, .3, -.33), (0, .33, -.45), (0, .4, -.54)]; m.chemin(P, .055, .02, t, os='queue'); m.boule(P[-1], .04, vi, os='queue', lum=True)
def tortue(m, c, dos, v=None, **k):
    b = trapu(m, c, v, dos=dos, **k); C = b.C; m.boule((0, C.c[1] - .1, -.08), (C.r[0] * 1.06, .06, C.r[2] * 1.06), sombre(dos, .2), det='fin'); return b
@recette('tortuforet', 'quadrupede')
def _(m):
    br, v = '#8a6a48', '#6a9a3f'; b = tortue(m, br, sombre(br, .12), '#a88862', t=(.31, .26, .24), corps=(.38, .33, .36), griffes='#e8dcc0'); b.visage(VIOLET, sourcil=8, l=.2, crocs=2); C = b.C; m.boule((0, C.c[1] + .12, -.09), (.35, .23, .33), v, det='fin'); b.pousse('#5fae3a', 2, .3, .13, tige=.06); b.piquants('#5fa03a', .15, .09, ou=((78, 30), (100, 10), (125, 34), (145, 6)), milieu=(20,), profil=FEUILLE)
    for a, e in ((50, 55), (75, 50), (110, 58), (150, 50)): 
        for q in (1, -1): p, n = C.vers(a * q, e); m.fleur(plus(p, n, .02), .065, '#f490b0', '#ffd23f', incline=50, ep=.02)
    m.tache(b.T, 0, .5, .05, .06, v, ep=.02, det=None)
@recette('tortarbre', 'quadrupede')
def _(m):
    br, v = '#7a5a40', '#4f9a3a'; b = tortue(m, br, sombre(br, .15), '#9a7a58', t=(.29, .25, .23), corps=(.37, .3, .37), haut=.22, r=.1, griffes='#e8dcc0', ty=.42, z=.22); b.visage(VIOLET, sourcil=6, l=.16); C = b.C; m.feuille((0, .6, .32), (0, 1, .0), .2, .085, '#7fc050', os='tete', ep=.03)
    m.fuseau((0, .62, -.1), (0, .92, -.1), .12, .08, '#8a6a48'); [m.fuseau((0, .8, -.1), (q * .2, .98, -.1), .045, .03, '#8a6a48') for q in (1, -1)]
    for x, y, z, r in ((0, 1.12, -.1, .2), (.2, 1.02, -.08, .16), (-.2, 1.02, -.08, .16), (0, 1.0, .08, .15), (0, 1.0, -.27, .15), (.12, 1.17, 0, .13), (-.12, 1.17, -.16, .13), (.14, .98, -.22, .13), (-.14, .98, .04, .13)): m.boule((x, y, z), (r, r * .8, r), v if x >= 0 else '#5fae45', det=None)                      # l'arbre sur son dos
    for x, y, z in ((.2, 1.13, .06), (-.24, 1.08, .06), (.02, 1.26, .06), (-.05, 1.06, .23), (.3, .98, .05)): m.boule((x, y, z), .03, '#f490b0', det='petit')
    b.taches(v, 6, .07, angles=((60, 30), (-65, 35), (110, 20), (-120, 25), (180, 10), (150, 40))); m.pointe((.24, .55, .16), (.5, 1, 0), .13, .05, '#e87a9a', os='tete', profil=PETALE, mir=True, det='petit')
def oursfeu(m, c, v, f, **k):
    b = quadru(m, c, v, k.pop('bas', c), t=(.29, .26, .25), corps=(.23, .21, .26), haut=.2, r=.076, griffes=k.pop('griffes', None), ventre=False, **k); return b
@recette('magmoun', 'quadrupede')
def _(m):
    n, o = '#5a4448', '#f0641e'; b = oursfeu(m, n, '#7a5a58', o, bas=n, griffes='#ffb43a'); b.visage(VIOLET, bouche='sourire', joues='#ff8a3a', l=.13, nez='#3a2428'); b.oreilles('ours', o); b.criniere(o, l=.11, w=.07, n=14, couls=[o, '#ff8a2a'], z=-.06); m.boule(b.haut(.96), (.12, .05, .1), o, os='tete'); b.fissures('#ff8a2a', b.C, ou=((70, 10), (-74, 14), (110, 0), (-115, 10), (150, 20), (180, 30))); b.taches('#ff8a2a', 4, .02, E=b.T, angles=((20, 50), (-24, 46), (130, 30), (-120, 20)), lum=True); b.queue_pompon(o, .07)
@recette('magmouflon', 'quadrupede')
def _(m):
    n, o = '#4f3c44', '#f0641e'; b = oursfeu(m, n, '#6a5054', o, bas=n, griffes='#ff8a3a'); b.visage(VIOLET, bouche='sourire', joues='#ff7a3a', l=.18, coul='#ff9a6a'); b.belier(o, 1.15, '#ffb43a'); b.oreilles('ours', '#7a5a58', h=.8); b.taches('#ffa02a', 9, .045, lum=True); b.fissures('#ff8a2a', b.C, ou=((90, 25), (-95, 25), (135, 5), (-150, 15))); b.houppette(o, .14); b.queue_pompon(o, .085); b.laine('#5f4a50', .08, ou=((100, 40), (120, 10), (150, 40), (150, -5)))
@recette('volcanours', 'quadrupede')
def _(m):
    n, o = '#4a3a40', '#f0641e'; b = quadru(m, n, '#6a5254', n, t=(.28, .25, .24), corps=(.27, .25, .3), haut=.26, r=.09, griffes='#ffc84a', ventre=False); b.museau('#c89a80').visage('#8a4fd8', bouche='chat', sourcil=16); b.oreilles('ours', o); b.flamme(FEU, l=.2, w=.09, langues=2)
    for d in ((.5, 1, 0), (-.5, 1, 0), (0, 1, .1)): m.pointe((d[0] * .06, b.T.c[1] + .13, b.T.c[2] + .18), d, .12, .04, FEU[1], ep=.02, os='tete', profil=FEUILLE, lum=True, det='petit')
    b.piquants(o, .15, .08, ou=((60, 50), (90, 40), (120, 45), (150, 40)), milieu=(75, 50), profil=FLAMME, lum=True); b.fissures('#ff8a2a', b.C, ou=((75, 0), (-78, 5), (110, 10), (-110, 0), (145, 5), (-145, 10)), h=.13); b.queue_renard('#ffd24a', o, t=1.1, lum=True); m.touffe(b.C, 0, 20, .12, .05, o, n=3, penche=(0, -1, .5))
@recette('salamiel', 'quadrupede')
def _(m):
    o = '#f58a3a'; b = quadru(m, o, '#ffe4b0', o, t=(.27, .22, .25), corps=(.16, .15, .25), haut=.13, r=.052, z=.17); b.visage('#4a4ac0', v=.08, bouche='chat', l=.13, dv=.4, r=.24); P = [b.derriere(0), (0, .24, -.4), (-.06, .32, -.52), (-.1, .48, -.54)]; m.queue(P, .1, .045, o); m.flamme(P[-1], (0, 1, 0), .34, .09, FEU_OR, os='queue', langues=2)
    for i, z in enumerate((-.05, -.16, -.27)): m.boule((0, .37 - .02 * i, z), (.09, .025, .03), '#ffb43a', det='petit')
    b.taches('#ffb43a', 5, .03, angles=((80, 20), (-85, 15), (120, 10), (-125, 20), (100, -10)))
@recette('salamagma', 'quadrupede')
def _(m):
    o = '#f07a30'; b = quadru(m, o, '#ffe4b0', '#d8602a', t=(.27, .235, .25), corps=(.18, .17, .27), haut=.19, r=.06, griffes='#ffe4b0'); b.masque('#ffd8a0').visage(VIOLET, bouche='chat', l=.14, sourcil=8); b.flamme(FEU_OR, l=.38, w=.1, langues=2); b.queue_flamme(FEU_OR, o, t=1.0); b.fissures('#ffd24a', b.C, ou=((70, 15), (-74, 15), (110, 10), (-115, 15), (150, 20))); [m.pointe((0, .44, z), (0, 1, -.4), .1, .045, FEU[1], ep=.02, lum=True) for z in (0, -.12, -.24)]
@recette('salamajeste', 'quadrupede')
def _(m):
    o = '#f07a30'; b = quadru(m, o, '#ffe4b8', o, haut=.28, corps=(.18, .18, .25)); b.poitrail('#ffe4b8').masque('#ffe4b8').visage(VIOLET, bouche='chat', nez='#c04a2a', sourcil=12, l=.12); b.oreilles('chat', '#ffd8b0'); b.queue_flamme(FEU_OR, o, t=1.3); b.lame_front('#ffd24a', .12, .04, y=.55, z=.17, d=(0, 1, .1)); b.couronne('#ffc93a', '#e8486a', r=.08, h=.09); b.rayures('#ffb43a', n=3); b.cou_nuage('#ffc85a', .05, 9)
def gargouille(m, c, v, **k):
    b = debout(m, c, v, **k); return b
@recette('cendrillou', 'dragon')
def _(m):
    g = '#6a6272'; b = rond(m, g, '#8a8292', r=(.3, .36, .27), profil=GOUTTE, os='jambe', rp=.07, y=.44); b.visage('#7a3fc8', v=-.28, joues='#e08ab0', l=.12); b.meche('#e8603a', '#ffb43a', h=.24, r=.07, y=.8); b.ailes_peau(g, '#f59a3a', env=.36, h=.26, y=-.05, x=.85, z=-.1); b.bras(g, r=.04, bas=.08, y=-.35, sort=.07); m.pointe((0, .25, -.24), (0, .1, -1), .2, .06, g, os='queue', attache=True); b.fissures('#ff8a3a', ou=((140, 0), (-140, 10), (180, 10)))
@recette('cendragon', 'dragon')
def _(m):
    g = '#5f5868'; b = dragon_(m, g, '#7f7888', peau='#f58a3a', griffes='#e8d0c0', t=(.25, .24, .23), corps=(.2, .25, .17), env=.46, h=.36, museau=False, crete=False); b.visage('#6a3fc8', joues='#e08ab0', l=.13, bouche='sourire', sourcil=8); b.flamme(FEU, l=.32, w=.095, langues=3); b.queue_dragon('#f58a3a', forme='feuille'); b.fissures('#ff8a3a', b.C, ou=((130, 20), (-130, 10), (90, 0), (-92, 10)))
@recette('obsidou', 'bipede')
def _(m):
    n, vi = '#352d4c', '#9a7cf0'; b = rond(m, n, r=(.34, .32, .31), pied='#2a2340', ventre=None); b.visage('#6a4fe0', v=-.12, u=.4, r=.24, haut=1, style='etoile', blanc='#6a4fe0', bouche='chat', l=.1, coul='#ffffff'); b.cristaux(vi, .3, .075, 3, lum=True, ecart=34); m.cristal((.32, .36, .03), (1, .5, .1), .17, .055, vi, os='bras', mir=True, lum=True); m.cristal((.32, .33, .0), (1, -.2, 0), .13, .045, clair(vi, .2), os='bras', mir=True, lum=True); m.boule((.33, .35, .02), .05, n, os='bras', mir=True, attache=True)
    b.etoiles('#b8a4ff', 7, .03); b.cristauxdos(vi, .16, .05, ou=((130, 40), (110, 10)), milieu=(55, 20), lum=True); b.reflet('#8a7cc0')
def tournesol(m, b, p, r, os='tete', incline=40):
    """une fleur de tournesol : deux rangs de pétales et le cœur brun"""
    m.fleur(p, r, '#ffd23a', '#8a5a2a', n=9, incline=incline, os=os, ep=.014); a = math.radians(incline); m.boule(plus(p, (0, math.sin(a), math.cos(a)), .012), (r * .42, r * .2, r * .42), '#8a5a2a', rot=[90 - incline, 0, 0], os=os)
@recette('tournesouris', 'bipede')
def _(m):
    j, br = '#ffcb3a', '#a87038'; b = rond(m, j, '#ffe48a', r=(.33, .32, .3), pied=br, y=.38); b.visage(VIOLET, v=-.02, joues='#ff8a5a', bouche='ouverte', l=.13); m.oreille(b.T, 52, 46, .125, 0, br, '#d8a868', ronde=True); p = b.T.vers(-26, 58)[0]; m.fleur(plus(p, (0, .03, .04)), .11, '#fff0b8', '#ffb43a', n=6, incline=35); m.feuille(p, (-1, .1, .1), .17, .065, '#6ab03a'); m.feuille(p, (.8, .9, 0), .17, .065, '#6ab03a')
    b.bras(j, r=.05, bas=.09, y=-.1, sort=.08); q = b.derriere(-.4); P = [q, (.18, .2, -.3), (.36, .22, -.2), (.44, .3, -.12)]; m.queue(P, .022, .016, '#6ab03a'); m.feuille(P[-1], (.8, .7, .2), .2, .08, '#6ab03a', os='queue')
@recette('tournesolar', 'bipede')
def _(m):
    j, br = '#f5b82e', '#8a5a34'; b = debout(m, j, '#ffe08a', t=(.3, .27, .27), corps=(.24, .22, .2), main=br, pied=br); b.museau('#ffe08a').visage(VIOLET, bouche='chat', joues='#ff8a5a'); m.oreille(b.T, 56, 44, .115, 0, br, '#d8a868', ronde=True); tournesol(m, b, b.haut(1.04, .08), .17)
    b.criniere('#ffd23a', l=.13, w=.06, n=16, couls=['#ffd23a', '#ffb42a'], z=-.07)
    for i in range(8): d = pol(i * 45 + 22); m.feuille((d[0] * .13, .54, d[2] * .12), (d[0], -.4, d[2]), .18, .07, '#5fa83a' if i % 2 else '#7fc04a', nervure=False, det='petit')
    b.queue_renard('#a87038', br, t=.75)
def abeille(m, c='#ffc62e', n='#3f3440', **k):
    b = bestiole(m, c, k.pop('v', c), c2=n, pattes=n, ventre=False, **k); b.anneaux(n, (-.45, .1), ep=.035); return b
@recette('abeillette', 'insecte')
def _(m):
    n = '#3f3440'; b = abeille(m, t=(.28, .25, .25), corps=(.21, .19, .19)); b.visage('#4a4ac0', bouche='ouverte', joues='#ff9a5a', l=.13); b.antennes(n, '#fff6e0', r=.045, os='antenne'); b.ailes_papillon('#c4d4f4', '#f4faff', hl=.32, bl=.2, larg=.11, y=.5); m.boule((0, .28, -.2), (.15, .14, .15), '#ffc62e', os='queue', attache=True); m.forme('cylindre', (0, .27, -.24), (.145, .035, .145), n, rot=[80, 0, 0], os='queue'); m.pointe((0, .26, -.32), (0, -.1, -1), .1, .035, n, os='queue')
@recette('abeillor', 'insecte')
def _(m):
    n = '#3f3440'; b = abeille(m, t=(.26, .24, .235), corps=(.18, .22, .17)); b.visage(VIOLET, sourcil=14, l=.12, joues='#ff9a5a'); b.antennes(n, '#8a8494', r=.04, os='antenne'); b.ailes_papillon(n, '#ffdf7a', '#ffffff', hl=.56, bl=.42, larg=.19); b.cou_nuage('#fff0c0', .05, 9)
    for i, (y, z, r) in enumerate(((.3, -.16, .13), (.25, -.27, .12), (.2, -.36, .085))): m.boule((0, y, z), r, n if i % 2 else '#ffc62e', os='queue', det='fin')
    m.pointe((0, .17, -.43), (0, -.3, -1), .12, .035, n, os='queue')
@recette('reinabeille', 'insecte')
def _(m):
    n = '#4a3a3a'; b = abeille(m, '#f0ac28', n, t=(.25, .23, .225), corps=(.18, .21, .165)); b.visage(VIOLET, bouche='sourire', l=.12, sourcil=6, joues='#ff8a4a'); b.antennes(n, '#ffc93a', r=.045, os='antenne'); T = b.T; b.couronne('#f09a1a', '#ff5f8a', r=.17, h=.11, n=7)
    for i in range(7): d = pol(i * 51 + 20); m.pointe((d[0] * .18, T.c[1] + T.r[1] * .86, .03 + d[2] * .17), (0, -1, 0), .07 + .03 * (i % 3), .026, '#f5b02a', os='tete', profil=PETALE, det='petit')                    # le miel qui coule
    b.ailes_papillon('#a4b4e8', '#eef4ff', hl=.5, bl=.36, larg=.16); b.cou_nuage('#fff4d4', .07, 10)
    for i, (y, z, r) in enumerate(((.32, -.16, .16), (.27, -.3, .165), (.21, -.43, .13), (.17, -.53, .08))): m.boule((0, y, z), r, n if i % 2 else '#f0ac28', os='queue', det='fin', attache=False)
@recette('coccinoble', 'insecte')
def _(m):
    r, n = '#c8384e', '#3a2838'; C = m.boule((0, .46, -.04), (.35, .33, .35), r, det='fin'); b = Bete(m, r, n, C); A = m.boule((.014, .48, -.085), (.355, .335, .345), sombre(r, .1), rot=[0, 7, 0], os='aile', mir=True, det='fin'); m.boule((0, .49, -.1), (.013, .34, .35), n, det='fin')
    for a, e, t in ((40, 62, .07), (72, 40, .085), (104, 58, .07), (84, 0, .07), (118, 20, .085), (145, 50, .07), (152, -4, .08), (105, -28, .06)): m.tache(Bo((0, .48, -.085), (.367, .345, .357), 'aile'), a, e, t, t, n, angles=True, mir=True, ep=.014, det=None)
    T = b.T = m.boule((0, .46, .12), (.29, .26, .24), r, os='tete', det='fin', tete=True); m.boule((0, .68, .1), (.11, .06, .09), n, os='tete'); b.visage(VIOLET, r=.24, joues='#ff8a9a', l=.14); b.antennes(n, n, r=.05, os='antenne'); b.couronne('#ffc93a', '#ffffff', r=.075, h=.08); m.boule((0, .24, -.03), (.27, .12, .26), n)
    for i, (x, z) in enumerate(((.19, .17), (.27, -.03), (.2, -.23))): m.fuseau((x * .8, .24, z), (x, .07, z * 1.05), .05, .045, n, os='patte.%d' % (i + 1), mir=True, attache=True, det='petit'); m.boule((x * 1.04, .05, z * 1.05 + .02), (.068, .05, .08), n, os='patte.%d' % (i + 1), mir=True)
@recette('cocoonu', 'serpent')
def _(m):
    v, ro, vi = '#8fd060', '#ffb8d8', '#b87ae0'; b = ver(m, v, '#ffd0e4', c2='#7fc050', t=(.26, .24, .235), corps=(.2, .24, .18), R=(.19, .17, .15, .12, .085), long=.45); b.visage(VIOLET, crocs=2, bouche='chat', l=.1, joues='#ff9ac0'); b.antennes(v, vi, r=.05); m.pointe((.19, .42, .05), (1, .3, 0), .14, .055, ro, ep=.03, os='bras', mir=True, profil=PETALE, attache=True); m.pointe((.19, .4, .05), (1, -.4, 0), .12, .05, ro, ep=.03, os='bras', mir=True, profil=PETALE)
    for o, p, r in b.P: m.forme('cylindre', plus(p, (0, 0, .03)), (r * 1.12, .03, r * 1.12), '#f4faf0', rot=[78, 0, 0], os=o); m.boule(plus(p, (0, r, 0)), .03, ro, os=o, det='petit')                              # les fils de soie du cocon
    m.boule((.1, .05, .14), (.07, .05, .09), ro, mir=True)
@recette('papillonette', 'insecte')
def _(m):
    v, vi = '#7fc050', '#b07ae0'; b = bestiole(m, v, '#a8dc78', c2=vi, t=(.23, .22, .21), corps=(.18, .24, .16), pattes=vi); b.visage('#6a3fc8', sourcil=8, l=.12, joues='#ff9ac0'); b.antennes(v, vi, r=.055, t=1.15, os='antenne'); b.ailes_papillon('#d86ad0', '#ffc890', '#fff0a0', hl=.62, bl=.44, larg=.22); [m.fleur(plus(*b.C.vers(a, e), .008), .04, c, '#ffffff', incline=8, ep=.008) for a, e, c in ((38, -20, vi), (-30, 4, '#ff9ad0'), (-44, -40, vi), (140, 10, '#ff9ad0'), (180, -20, vi))]; b.queue_plumes([vi, '#ff9ad0'], .16, .04, 3)
def castor(m, c, v, f, **k):
    b = debout(m, c, v, t=(.28, .25, .255), corps=(.24, .25, .2), pied=f, main=f, **k); m.oreille(b.T, 58, 46, .08, 0, c, f, ronde=True); b.museau(clair(c, .3)).visage(VIOLET, bouche='chat', crocs=1); return b
@recette('truffinet', 'bipede')
def _(m): b = castor(m, '#a8804f', '#fbe8c4', '#7a5434'); b.pousse('#4f9a34', 2, .16, .07, tige=.03); b.queue_pompon('#7a5434', .06); b.joufflu(l=.08)
@recette('truffadore', 'bipede')
def _(m): b = castor(m, '#96683c', '#fbe2b8', '#6a4428', griffes='#f0dcc0'); b.pousse('#4f9a34', 1, .19, .08, tige=.03, penche=.4); b.queue_spirale('#7a5434', '#c89a5a', 1.15); b.houppette('#b8854f', .12); m.boule((.29, .3, .22), (.075, .07, .075), '#5a4030', os='bras'); b.taches('#ffd24a', 5, .012, E=Boule((.29, .3, .22), (.075, .07, .075), 'bras'), lum=True); b.poitrail('#fbe2b8', .07)
def chapeau(m, b, c, p='#ffffff', r=.4, h=.2, y=None, pois=((0, 62, .07), (55, 34, .06), (-50, 40, .055), (100, 50, .065), (-105, 28, .06), (155, 38, .07), (-160, 55, .055), (20, 20, .04), (-20, 18, .035)), os=None):
    """un chapeau de champignon, avec ses lamelles dessous"""
    T = b.T; y = y or T.c[1] + T.r[1] * .42; os = os or T.os; H = m.goutte((0, y + h, T.c[2]), (r, h, r * .94), c, os=os, profil=[[-1, .97], [-.75, 1], [-.35, .93], [.1, .78], [.5, .56], [.82, .3], [1, 0]], det='fin'); m.forme('cylindre', (0, y - .004, T.c[2]), (r * .95, .03, r * .89), clair(c, .72), os=os, det='fin')
    for i in range(20): d = pol(i * 18); m.boule((d[0] * r * .62, y - .018, T.c[2] + d[2] * r * .58), (.006, .012, r * .3), clair(c, .35), rot=[0, i * 18, 0], os=os, det='petit')
    for a, e, t in pois: m.tache(H, a, e, t, t, p, angles=True, ep=.018, det=None)
    return H
@recette('mycelou', 'bipede')
def _(m): vi = '#a05ad8'; b = rond(m, '#fbeccc', '#fff8e4', r=(.29, .28, .27), pied=vi, profil=HAUT_OEUF, y=.33, rp=.085); b.visage('#6a3fc0', v=-.05, crocs=1, sourcil=10, l=.12); chapeau(m, b, vi, r=.42, h=.2, y=.46); b.bras('#fbeccc', r=.045, bas=.08, y=-.2, sort=.08)
@recette('mycebel', 'bipede')
def _(m):
    vi = '#8f4fcf'; b = debout(m, '#fbeccc', '#fffaf0', t=(.27, .25, .25), corps=(.2, .2, .17), pied=vi, main='#f0dcb0'); b.visage(VIOLET, nez='#8a5a7a', bouche='chat', l=.12, joues='#ffb0a0'); H = chapeau(m, b, vi, r=.37, h=.19)
    for i in range(10): d = pol(i * 36); m.boule((d[0] * .27, b.T.c[1] + .08, d[2] * .25 + .03), .04, '#fbeccc', os='tete', det='petit')
    b.cou_nuage('#fff4dc', .05, 9); b.queue_pompon(vi, .05)
@recette('mycorhizon', 'quadrupede')
def _(m):
    vi = '#8a4fc0'; b = quadru(m, '#cbb8a4', '#fbf0dc', '#cbb8a4', corps=(.2, .19, .23), haut=.2, r=.062); b.poitrail('#fbf0dc').masque('#fbf0dc').visage(VIOLET, nez='#5a3a4a', bouche='chat', crocs=1, sourcil=8, l=.12); chapeau(m, b, vi, r=.39, h=.18); b.queue_pompon('#e8d8f4', .1); [m.goutte((x, y, z), (.06, .035, .06), vi, profil=CLOCHE) or m.fuseau((x * .9, y - .1, z), (x, y, z), .02, .022, '#fbeccc') for x, y, z in ((.12, .52, -.12), (-.1, .54, -.2), (.02, .56, -.06))]; b.joufflu('#e0d0bc', .1)
def hippo(m, c, v, f, t=(.21, .19, .2), y=.82, corps=(.16, .22, .14), **k):
    """un hippocampe : le museau en trompette, le ventre à anneaux, la queue enroulée"""
    C = m.goutte((0, y - t[1] - corps[1] * .75, 0), corps, c, profil=OEUF, det='fin'); m.masque(C, 0, -.06, .66, .8, v); m.fuseau((0, C.c[1], 0), (0, y - .1, .03), corps[0] * .74, .1, c)
    for q in (-.5, -.2, .1, .4): m.tache(C, 0, q, .09 - abs(q) * .05, .007, sombre(v, .22), couche=2, ep=.01)
    b = Bete(m, c, v, C, m.boule((0, y, .05), t, c, os='tete', det='fin', tete=True)); B = C.c[1] - corps[1] * .7; P = [(0, B, -.02), (0, B - .1, -.09), (0, .11, -.1)]; m.fuseau(P[0], P[1], .11, .085, c, os='anneau.1', attache=True); m.boule(P[1], .087, c, os='anneau.1'); m.fuseau(P[1], P[2], .085, .066, c, os='anneau.2', attache=True)
    Q = [P[2]] + [(0, .125 + math.sin(math.radians(a)) * r, .02 + math.cos(math.radians(a)) * r * -1) for a, r in ((-40, .115), (-85, .105), (-140, .095), (170, .08), (110, .06), (30, .04))]; m.chemin(Q[:4], .066, .045, c, os='anneau.3', attache=True, det=None); m.chemin(Q[3:], .045, .02, v, os='queue', attache=True)
    b.M = m.boule((0, y - .055, .05 + t[2] * .9), (.06, .05, .08), c, os='tete', det='fin'); m.forme('cylindre', (0, y - .058, .05 + t[2] * .9 + .075), (.034, .014, .034), sombre(c, .3), rot=[90, 0, 0], os='tete'); lame(m, (0, C.c[1] + .05, -.12), (0, .5, -1), .16, .11, f, clair(f, .4), 'corps'); return b
@recette('hippocalin', 'serpent')
def _(m):
    r, t = '#f07a90', '#5fd0c0'; b = hippo(m, r, '#ffe4c0', t); b.visage('#3a4ac8', v=.05, bouche=None, joues='#ff9ab0'); T = b.T
    for a, l, c in ((0, .17, t), (32, .14, '#a8ecd8'), (-32, .14, '#a8ecd8')): w = math.radians(a); m.pointe((0, T.c[1] + .15, 0), (math.sin(w), math.cos(w), -.2), l, .05, c, ep=.024, os='tete', profil=PETALE)
    for i, d in enumerate(((1, .7, -.1), (1, .1, -.1), (.8, -.5, -.1))): m.pointe((.17, T.c[1], .02), d, .15, .055, '#ffe4c0' if i == 0 else t, ep=.024, os='tete', mir=True, profil=PETALE)
@recette('hippocharme', 'serpent')
def _(m):
    r, t = '#e05a78', '#4fc8b8'; b = hippo(m, r, '#ffe0b8', t, y=.92, corps=(.17, .25, .15), t=(.22, .2, .21)); b.visage('#4a4ac8', v=.05, bouche=None, sourcil=8); T = b.T
    for d, l in (((.6, 1, -.1), .24), ((1, .55, -.1), .22), ((1, .1, -.1), .16)): m.pointe((.15, T.c[1] + .08, .0), d, l, .065, t, ep=.028, os='tete', mir=True, profil=PETALE); m.pointe((.15, T.c[1] + .08, .02), d, l * .7, .02, '#c4f4e4', ep=.02, os='tete', mir=True, det='petit')
    b.couronne('#ffd24a', '#5fe0d0', r=.07, h=.08); b.nageoires(t, l=.17, w=.06, y=.25); b.taches('#ff9ab0', 6, .025)
@recette('medulumi', 'tentacules')
def _(m):
    v, t = '#a894e8', '#6fe0d0'; C = m.goutte((0, .68, 0), (.32, .42, .3), v, profil=GOUTTE, det='fin'); b = Bete(m, v, '#efe8ff', C); m.masque(C, 0, -.5, .7, .4, '#f0eaff'); b.visage(VIOLET, v=-.38, bouche='chat', l=.09, dv=.26, sourcil=8); m.pointe((0, .98, 0), (0, 1, 0), .3, .09, '#f4f0ff', os='tete', attache=True)
    for a, e in ((-30, 26), (34, 18), (0, 40), (70, 0), (-72, 8), (120, 20), (-125, 5), (180, 24), (150, -10)): m.tache(C, a, e, .026, .05, t, angles=True, lum=True, ep=.012)
    for a, e, l in ((68, 30, .22), (85, 6, .24), (120, 34, .2), (125, 4, .22), (158, 20, .22)): m.piquer(C, a, e, l, .06, '#f4f0ff' if e > 10 else t, ep=.024, profil=FEUILLE, mir=True, penche=(0, 1.1, 0))
    m.goutte((0, .36, 0), (.29, .07, .27), '#efe8ff', profil=[[-1, .7], [-.4, 1], [.5, .96], [1, .8]], det='fin'); tentacules(m, .32, .22, .32, .06, v, t, vent='#efe8ff', releve=.12); b.couronne(t, '#ffffff', r=.13, h=.07, n=6) if False else None
@recette('pieuvrange', 'tentacules')
def _(m):
    r = '#f07a9c'; C = m.goutte((0, .58, 0), (.35, .42, .32), r, profil=OEUF, det='fin'); b = Bete(m, r, '#ffe0e8', C); m.masque(C, 0, -.62, .52, .32, '#ffe0e8'); b.visage(VIOLET, v=-.14, u=.42, bouche='chat', l=.09, dv=.32, joues='#ff5f84'); b.taches('#ffc4d2', 11, .045)
    m.boule((0, .22, 0), (.29, .1, .27), sombre(r, .08), det='fin'); tentacules(m, .25, .25, .2, .064, r, '#ffe0e8', vent='#ffe0e8'); m.chemin([(.29, .46, .05), (.4, .44, .1), (.45, .54, .12)], .055, .045, r, os='bras', mir=True, attache=True); m.boule((.455, .57, .12), .052, '#ffe0e8', os='bras', mir=True)
    m.forme('cylindre', (0, 1.08, 0), (.15, .022, .15), '#ffe27a', os='tete', lum=True, attache=True); m.forme('cylindre', (0, 1.081, 0), (.11, .024, .11), r, os='tete')                                                    # l'auréole
@recette('krakadoux', 'tentacules')
def _(m):
    r = '#d85878'; C = m.goutte((0, .52, 0), (.33, .34, .31), r, profil=OEUF, det='fin'); b = Bete(m, r, '#ffd8e0', C); b.masque('#ffd8e0'); b.visage(VIOLET, v=-.1, bouche='chat', l=.1, sourcil=10); m.goutte((0, .97, -.02), (.2, .23, .19), r, os='tete', profil=OEUF, det='fin', attache=True); m.chemin([(0, 1.1, -.02), (.0, 1.24, .02), (.02, 1.26, .12), (.03, 1.17, .17)], .14, .09, r, os='tete', det=None); b.taches('#ffb0c4', 9, .04); b.taches('#ffb0c4', 5, .035, E=Boule((0, .97, -.02), (.2, .23, .19), 'tete'))
    m.boule((0, .2, 0), (.28, .1, .26), sombre(r, .1), det='fin'); tentacules(m, .24, .26, .42, .078, r, '#ffd8e0', vent='#ffd8e0', releve=.14)
def phoque(m, c, v, f, **k):
    b = debout(m, c, v, bras=False, pied=f, **k); b.nageoires(f, l=.22, w=.075, y=.45, x=.76); b.queue_sirene(f, t=.9); return b
@recette('phoquet', 'bipede')
def _(m): f = '#5a6484'; b = phoque(m, '#e8f0fc', '#ffffff', f, t=(.3, .27, .27), corps=(.23, .22, .2)); b.museau('#ffffff', l=.36).visage(VIOLET, bouche='ouverte', l=.1); m.oreille(b.T, 62, 38, .24, .09, f, '#ffffff', penche=(.3, 0, 0)); m.touffe(b.M, 78, -5, .12, .008, f, n=3, ecart=16, mir=True); b.taches('#c4d0e8', 6, .04, angles=((130, 20), (-120, 10), (170, -10), (90, -20), (-95, 0), (160, 40)))
@recette('phocalin', 'bipede')
def _(m): f = '#4f5a78'; b = phoque(m, '#dce6f4', '#ffffff', f, t=(.28, .25, .25), corps=(.21, .25, .19)); b.museau('#f4f8ff').visage(VIOLET, bouche='sourire', l=.1); b.oreilles('petite', '#8a96b4', c=f, h=1.45); m.pointe(b.haut(.9), (0, 1, -.3), .1, .04, f, os='tete'); m.touffe(b.M, 78, -5, .12, .008, f, n=3, ecart=16, mir=True); b.noeud('#4fa0e8')
@recette('phocapitaine', 'bipede')
def _(m):
    f = '#4a5470'; c = '#a4aec4'; b = phoque(m, c, '#f4f8ff', f, t=(.31, .27, .27), corps=(.28, .27, .24)); b.masque('#f4f8ff', 'coeur').museau('#ffffff').visage(VIOLET, bouche='chat', sourcil=10); b.oreilles('petite', '#7a86a4', c=f, h=1.7, l=1.2); m.touffe(b.M, 78, -5, .14, .008, f, n=3, ecart=16, mir=True); h = b.haut(.98)
    m.forme('cylindre', h, (.17, .06, .17), '#ffffff', os='tete', det='fin'); m.forme('cylindre', plus(h, (0, .05, 0)), (.21, .05, .21), '#ffffff', os='tete', det='fin'); m.forme('cylindre', plus(h, (0, -.01, .0)), (.176, .025, .176), '#2f4a8a', os='tete', det='fin'); m.boule(plus(h, (0, -.03, .16)), (.12, .015, .08), '#2f3448', os='tete'); m.boule(plus(h, (0, .03, .2)), .028, '#ffc93a', os='tete', det='petit')                          # sa casquette de capitaine
    b.etoile(b.T, 0, .4, .035, '#ffffff', face=True, branches=4); b.collier('#2f4a8a', '#ffc93a')
def griffon(m, c, v, vi, **k):
    b = quadru(m, c, v, k.pop('bas', c), **k); b.poitrail('#fffaf0', .11); return b
@recette('griffonnet', 'griffon')
def _(m):
    j, vi = '#f0b458', '#8f7ae8'; b = griffon(m, j, '#fffaf0', vi, haut=.18, corps=(.19, .18, .21)); b.criniere('#fff4dc', l=.13, w=.06, n=14, couls=['#fff4dc', '#ffd88a']); b.masque('#ffd890', 'bas').visage(VIOLET, bouche='chat', sourcil=12, l=.1); b.huppe([vi, '#ffffff', vi], .24, .065, n=5, ecart=36); b.ailes([vi, '#ffffff', '#ffe8c0'], env=.32, monte=.7, y=.4, larg=.06); b.queue_renard('#fffaf0', j, t=.65); b.cou_nuage('#fffaf0', .06)
@recette('griffoleil', 'griffon')
def _(m):
    j, vi = '#f5b84a', '#7f6ae0'; b = griffon(m, j, '#fffaf0', vi, haut=.22, corps=(.19, .19, .24), bas=vi, griffes='#fff0c8'); b.masque('#ffdf9a', 'coeur').visage(VIOLET, bouche=None, sourcil=10); bec(b, -.38, .034, .07, '#e88a3a'); b.huppe(['#ffffff', vi], .3, .06, n=7, ecart=24); b.ailes([vi, '#ffffff', '#ffd88a'], env=.46, monte=.6, y=.45, larg=.075, n=5); b.cou_nuage('#fffaf0', .055); b.queue_chat(j, vi, 1.1); b.criniere('#ffc93a', l=.1, w=.05, n=12, z=-.09)
@recette('griffonroi', 'griffon')
def _(m):
    j, vi = '#c8964a', '#7a62d8'; b = griffon(m, j, '#fff8ea', vi, haut=.25, corps=(.23, .22, .27), t=(.29, .25, .25), r=.07, bas=vi, griffes='#fff0c8'); b.masque('#fff4dc', 'coeur').visage('#8a4fe0', bouche=None, sourcil=18); bec(b, -.36, .04, .085, '#f0a83a'); b.oreilles('large', '#ffffff', c=vi, h=.8, l=.7); b.huppe([vi, '#ffffff'], .26, .06, n=5, ecart=30); b.ailes([vi, '#ffffff', '#e8c488'], env=.62, monte=.55, y=.5, larg=.1, n=5); b.couronne('#ffc93a', '#8a4fe0', r=.085, h=.1); b.cou_nuage('#fff8ea', .075, 10); b.queue_renard(vi, j, t=.85)
@recette('armurin', 'quadrupede')
def _(m):
    g, bl, j = '#9a94ac', '#4f62c0', '#ffc52e'; b = rond(m, g, '#b8b2c8', r=(.34, .31, .31), quatre_=True, pied=bl, rp=.09, griffes=j, ventre=None); b.visage('#6a3fd0', v=-.08, sourcil=6, bouche='chat', l=.1); b.lame_front(j, .27, .08, y=.8); m.cristal((.24, .55, -.02), (1, .8, 0), .28, .1, bl, mir=True); m.cristal((.3, .34, -.03), (1, .1, -.1), .17, .07, bl, mir=True); b.piquants(bl, .16, .08, ou=((125, 40), (140, 10), (112, -10)), milieu=(60, 30, 0)); b.boulons(j, ou=((66, 20), (90, -20), (150, 28)))
@recette('armurex', 'quadrupede')
def _(m):
    g, bl, j = '#8f88a4', '#3f52b0', '#ffc52e'; b = trapu(m, g, '#b0a8c0', '#4a5078', t=(.28, .25, .23), corps=(.34, .33, .35), ty=.45, z=.21, griffes=j, haut=.22, dos=sombre(g, .1)); b.visage('#6a3fd0', sourcil=16, bouche='chat', l=.1); b.couronne(j, '#8a6af0', r=.11, h=.12); b.tete = None
    for a, e, l in ((0, 72, .22), (40, 58, .24), (75, 44, .24), (100, 24, .22), (125, 46, .24), (150, 24, .22), (118, 4, .18)):
        for q in ((1, -1) if a else (1,)): p, n = b.C.vers(a * q, e); m.cristal(plus(p, n, -.04), plus(n, (0, .35, -.1)), l, .085, bl if e % 4 else '#5a6cd0'); m.boule(plus(p, n, .01), .032, j, det='petit')
    for e in (60, 30, 5): p, n = b.C.vers(180, e); m.cristal(plus(p, n, -.04), plus(n, (0, .3, 0)), .24, .09, bl)
    m.cristal(b.T.point(0, .5)[0], (0, 1, .2), .1, .035, bl, os='tete')
@recette('spectrou', 'fantome')
def _(m):
    c, ro = '#efe8ff', '#f4a0c4'; b = esprit(m, c, '#ffffff', r=(.29, .37, .26), profil=GOUTTE); b.visage('#6a3fd0', v=-.24, bouche='o', l=.05, joues=ro, r=.25); b.meche('#b8a4f0', '#8f7ae0', h=.3, r=.08, y=.72); m.pointe((.16, .74, -.02), (.8, 1, -.1), .17, .06, ro, ep=.03, os='tete', mir=True, profil=PETALE); m.pointe((.2, .7, -.02), (1, .4, -.1), .13, .05, ro, ep=.03, os='tete', mir=True, profil=PETALE); m.boule((.3, .42, .04), (.055, .085, .06), ro, os='bras', mir=True, attache=True); b.reflet()
@recette('spectrelle', 'fantome')
def _(m):
    c, ro = '#cfc4e8', '#f490c0'; b = esprit(m, c, '#e8e0fa', r=(.3, .38, .27), profil=GOUTTE, coulP='#e8e0fa'); b.visage(VIOLET, v=-.24, bouche='o', l=.045, joues=ro, r=.23, sourcil=-8); b.meche(ro, '#ffb8d8', h=.24, r=.07, y=.76); m.fuseau((.26, .5, .04), (.37, .38, .08), .06, .045, c, os='bras', mir=True, attache=True); m.boule((.37, .38, .08), .05, '#e8e0fa', os='bras', mir=True); b.queue_renard(ro, '#e0a8dc', t=.75, y=-.5); m.masque(b.C, 0, -.72, .6, .2, '#e8e0fa'); b.volutes('#e8d8fa', ou=((.45, .7), (-.42, .82)), t=.8); b.noeud(ro, .8, 'tete') if False else None
@recette('dragonneau', 'dragon')
def _(m):
    bl = '#4f9ae0'; b = dragon_(m, bl, '#fff0c0', peau='#f08a3a', ailes=False, t=(.27, .24, .25), corps=(.22, .23, .19), pied='#fff0c0'); b.visage('#c03a9a', v=.08, sourcil=8, l=.22, crocs=1); b.cornes('taureau', '#f08a3a', .9, r=.058, bagues='#d0702a'); b.oreilles('petite', '#a8d4f8', h=.6); b.queue_flamme(FEU, bl, t=1); m.boule(b.haut(.9), (.05, .03, .06), '#fff0c0', os='tete'); m.pointe((.12, .5, -.15), (.8, .5, -.4), .16, .06, '#f08a3a', ep=.02, os='aile', mir=True, attache=True, profil=PETALE)
@recette('dragonvent', 'dragon')
def _(m):
    bl = '#3f88d8'; b = dragon_(m, bl, '#fff0c0', peau='#f0803a', t=(.26, .235, .24), corps=(.22, .27, .19), env=.5, h=.38); b.visage('#a83ab0', v=.1, sourcil=16, l=.24, crocs=1); b.cornes('taureau', '#f0903a', 1, r=.055, bagues='#c8682a'); b.queue_flamme(FEU, bl, t=1.05); b.plaques('#6fb0ec', b.C, ou=((110, 20), (150, 10)), t=.06)
def golem(m, c, v, **k):
    return trapu(m, c, '#a08a70', **k)
@recette('golemou', 'quadrupede')
def _(m):
    br, v = '#8a7460', '#6fa83e'; b = rond(m, br, '#a08a74', r=(.35, .36, .33), profil=OEUF, quatre_=True, pied=v, rp=.1); b.visage(VIOLET, v=-.12, crocs=2, l=.15, r=.23); b.pousse('#5fae3a', 3, .22, .1, tige=.03); m.feuille(b.haut(.97), (0, .8, .7), .2, .1, '#7fc04a'); m.goutte((0, .7, 0), (.17, .1, .16), v, profil=CLOCHE); b.taches(v, 8, .06, angles=((-60, 5), (62, -5), (90, 30), (-100, 25), (140, 10), (-140, -5), (180, 20), (110, -20))); b.bras(br, r=.06, bas=.1, y=-.15) if False else None; b.taches('#6a5644', 4, .035, angles=((-40, 40), (30, 50), (120, 45), (-160, 40)))
@recette('golemousse', 'quadrupede')
def _(m):
    br, v = '#836c58', '#5fa03a'; b = trapu(m, br, '#a08a74', br, t=(.32, .28, .25), corps=(.38, .34, .35), ty=.42, griffes=v, haut=.2, r=.1); b.visage(VIOLET, crocs=2, l=.17, sourcil=6); b.pousse(v, 3, .2, .09, tige=.03); m.goutte((0, .66, .1), (.27, .14, .24), v, os='tete', profil=CLOCHE, det='fin'); m.goutte((0, .72, -.1), (.33, .17, .31), v, profil=CLOCHE, det='fin')
    for i in range(12): d = pol(i * 30); m.boule((d[0] * .31, .6 - .04 * (i % 2), -.08 + d[2] * .3), .075, v if i % 2 else '#7fbf4a', det=None)
    b.taches(v, 5, .06, angles=((75, -10), (-78, -5), (120, -10), (-125, 0), (180, -5))); m.boule((.35, .42, .02), (.1, .13, .13), sombre(br, .1), mir=True)
@recette('golemythe', 'bipede')
def _(m):
    br, v = '#76604e', '#5fa03a'; b = debout(m, br, '#947c66', t=(.27, .24, .24), corps=(.31, .3, .26), r=.1, main=br, jr=.11, griffes='#d8c8b0', gb='#d8c8b0'); b.visage(VIOLET, crocs=2, l=.17, sourcil=14); b.C.c = (0, b.C.c[1], 0)
    for i, a in enumerate((0, 38, -38)): t = math.radians(a); m.feuille(b.haut(.85, .02), (math.sin(t), math.cos(t), .05), .27 - .05 * (i > 0), .12, '#6fb83e' if i else '#8ad04a', os='tete', ep=.03)
    for a, e in ((70, 50), (90, 35), (105, 55), (80, 62)): p, n = b.C.vers(a, e); m.pointe(p, plus(n, (0, .8, 0)), .24, .1, v if e % 2 else '#7fbf4a', ep=.03, mir=True, profil=FEUILLE); m.boule(p, .085, sombre(br, .15), mir=True, det=None)
    b.taches(v, 8, .07); m.boule((.4, .4, .06), (.1, .12, .1), br, os='bras', mir=True); m.pointe((.42, .48, .02), (1, .8, 0), .22, .09, '#7fbf4a', ep=.03, os='bras', mir=True, profil=FEUILLE)
@recette('sphinxou', 'quadrupede')
def _(m):
    j, bl = '#f0b04a', '#4a5cc8'; b = quadru(m, j, '#ffe0a0', bl, t=(.3, .27, .26), corps=(.18, .17, .21), haut=.18, r=.062); b.visage(VIOLET, nez='#a05a2a', bouche='ouverte', l=.13); b.oreilles('chat', '#ffc85a', c=bl, h=.95, l=1.15); m.cristal((.28, b.T.c[1] - .02, .06), (1, .25, 0), .15, .06, '#ffc93a', os='tete', mir=True); m.cristal((.27, b.T.c[1] - .1, .06), (1, -.4, 0), .14, .055, bl, os='tete', mir=True); b.collier(bl, '#ffc93a'); b.queue_chat(j, bl); b.rayures(bl, n=2, l=.07); b.poitrail()
@recette('sphinxor', 'quadrupede')
def _(m):
    j, bl = '#c89a50', '#3f50b8'; b = quadru(m, j, '#ffe0a0', bl, t=(.28, .25, .245), corps=(.18, .18, .25), haut=.28, cou=.02); b.masque('#f0cc88').visage('#4a4ac8', nez='#7a4a2a', bouche='chat', l=.12, sourcil=8); b.oreilles('chat', bl, h=1.15); b.couronne('#ffc93a', bl, r=.13, h=.14); b.collier(bl, '#ffc93a', 'losange')
    for i in range(9): d = pol(-80 + 20 * i); m.pointe((d[0] * .13, .57, .02 + d[2] * .14), (d[0] * .8, -1, d[2] * .8), .15, .04, bl if i % 2 else '#ffc93a', ep=.022, det='petit')
    b.queue_chat(j, bl, 1.2); b.rayures(bl, n=3, l=.09)
@recette('auroree', 'insecte')
def _(m):
    c, ro = '#ffc4a4', '#f4608a'; b = bestiole(m, c, '#ffe4d0', c2=c, t=(.25, .23, .225), corps=(.15, .19, .13), pied='#f49a84'); b.visage('#5a4ac8', style='etoile', bouche='ouverte', joues='#ff7a8a', l=.14); b.meche(c, '#ffe4a0', h=.28, r=.15, y=.55, courbe=.6); b.ailes_papillon(ro, '#ffe08a', '#fff6d0', hl=.56, bl=.42, larg=.2); b.etoiles('#ffe08a', 4, .03); b.queue_plumes(['#ffe08a', ro], .14, .04, 3)
@recette('solsticelle', 'bipede')
def _(m):
    o, f = '#ffa82e', '#5aa83a'; b = rond(m, o, '#ffc85a', r=(.33, .33, .31), pied=f, y=.39); b.visage('#5a44c8', v=-.04, r=.24, haut=1.05, style='etoile', bouche='ouverte', joues='#ff7a4a', l=.17); m.fleur(b.haut(1.02, .08), .2, '#ffd83a', '#f08a2a', n=6, incline=38, ep=.028); [m.feuille(b.haut(.92, .0), d, .28, .11, f if d[0] > 0 else '#7fc04a', ep=.024) for d in ((1, .25, 0), (-1, .25, 0), (.6, .7, -.4), (-.6, .7, -.4))]
    for i in range(12): d = pol(i * 30); m.pointe((d[0] * .27, .2, d[2] * .26), (d[0], .9, d[2]), .14, .06, '#ffc23a', ep=.02, det='petit')
    b.bras(o, f, r=.05, bas=.02, y=-.1, sort=.12); b.queue_plumes([f, '#7fc04a'], .2, .08, 3)
@recette('lunebrume', 'slime')
def _(m):
    c, vi = '#b8b8f0', '#9a8ae0'; b = goutte_(m, c, '#e4e4ff', r=(.34, .45, .31), pied=vi); b.visage(VIOLET, v=-.42, l=.12, r=.22, dv=.22); b.meche(c, vi, h=.12, r=.08, y=.84, courbe=.2); b.etoile(b.C, 0, .0, .07, '#8a78e0', face=True); b.etoiles('#ffffff', 6, .04); bras_mou(b, main=vi); b.reflet(); b.volutes('#e4e4ff', ou=((.44, .62), (-.44, .5)), os='tete')
@recette('gaiadon', 'quadrupede')
def _(m):
    br, v = '#7a5c48', '#5a8f34'; b = trapu(m, br, '#a08468', '#6a4e3c', t=(.31, .27, .24), corps=(.37, .35, .36), ty=.44, griffes='#d8c8b0', r=.1); b.masque('#a08468', 'bas').visage(VIOLET, l=.17, crocs=1, sourcil=6); m.feuille(b.haut(.85), (.05, 1, -.1), .42, .17, '#4f9a34', os='tete', ep=.05); b.piquants(v, .2, .1, ou=((70, 45), (95, 25), (120, 45), (140, 15), (105, 0)), milieu=(75, 45, 18), profil=FEUILLE); b.taches('#e0608a', 4, .04, E=b.T, angles=((38, 42), (-38, 42), (70, 20), (-70, 20))); b.taches('#6a9a3f', 6, .06, angles=((85, -10), (-85, -5), (130, 30), (-130, 0), (180, 30), (160, -5)))
@recette('zephyrelle', 'oiseau')
def _(m):
    c = '#cfe4fb'; b = piaf(m, c, '#ffffff', patte='#8fb8ec', ailes=['#ffffff', '#dceafc', '#a8ccf4'], env=.44, monte=.8, larg=.07, t=(.24, .22, .22), corps=(.17, .21, .16), queue=['#8fc0f8', '#ffffff']); b.visage(VIOLET, bouche='sourire', l=.1, joues='#b8d0ff'); b.meche(c, '#7fb8f4', h=.34, r=.15, y=.6); b.poitrail('#ffffff', .08); b.volutes('#e8f4ff', ou=((.4, .3), (-.42, .38)), os='queue', t=.9)
