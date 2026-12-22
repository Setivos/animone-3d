"""Les recettes des Animones détaillés : une fonction par Animone, d'après son image d'Animone 2D (demande de steve, 2026-12-22 :
« améliorer tous les Animones avec un niveau de détail égal aux premiers », « bien choisir le squelette »).

    python3 tools/recettes3d.py                toutes les recettes : écrit « modele » et « squelette » dans contenu/animones/<id>.json
    python3 tools/recettes3d.py pyrenard …     seulement celles-là

puis python3 tools/gen_animone3d.py <id…> (les .glb) et tools/icones.sh (les images de repli 2D).
Une fiche changée dans l'admin (« genere »: false) n'est pas refaite, sauf si on donne son nom.
tools/modeles.py prend ces recettes avant le générateur tools/dessin3d.py. Les morceaux : tools/detail3d.py.
"""
import json, math, os, sys
ICI = os.path.dirname(os.path.abspath(__file__)); RACINE = os.path.dirname(ICI)
sys.path.insert(0, ICI)
from detail3d import (Modele, clair, sombre, melange, plus, ENCRE, GOUTTE, OEUF, CLOCHE, FEUILLE, PLUME, PETALE, CORNE)   # noqa: E402

RECETTES = {}      # id -> (squelette, fonction)
def recette(id_, squelette):
    def d(f): RECETTES[id_] = (squelette, f); return f
    return d

FEU = ['#f4511e', '#ff9a1f', '#ffe066']
FEU_BLEU = ['#1fb5b0', '#5fe8d8', '#dffff6']


# ================================================================ debout sur deux pattes
@recette('florapin', 'bipede')
def florapin(m):
    v, f, cr = '#7fb83c', '#2f8f35', '#f8efc4'
    C = m.boule((0, .33, 0), (.2, .24, .18), v, det='fin')
    m.masque(C, 0, -.2, .66, .66, cr)
    T = m.boule((0, .77, .02), (.32, .28, .28), v, os='tete', det='fin', tete=True)
    m.masque(T, 0, -.25, .84, .56, cr); m.masque(T, .36, .16, .38, .34, cr, mir=True)            # le visage clair, en cœur
    m.yeux(T, .4, -.12, .068, '#2f9a4a', sourcil=(f, 12))
    m.tache(T, 0, -.3, .017, .012, '#f08a6a', couche=2); m.bouche(T, -.45, .035, coul='#8a4a2a'); m.joues(T, .62, -.42, .036)
    for (dx, dy, dz), l, w in (((.95, .42, 0), .27, .095), ((.6, .85, -.12), .25, .08)):    # les oreilles en feuilles
        m.feuille((.22, .9, -.02), (dx, dy, dz), l, w, f if dx > .8 else clair(f, .12), os='tete', mir=True)
    m.fleur((0, 1.045, .1), .17, '#f4688a', '#ffcf3a', incline=42, os='tete', ep=.024)
    for i, a in enumerate((0, 38, 76, 118, 160)):                                             # l'écharpe de feuilles
        t = math.radians(a); d = (math.sin(t), -.75, math.cos(t))
        m.pointe((math.sin(t) * .12, .57, math.cos(t) * .11), d, .19, .075, f if i % 2 else clair(f, .14), ep=.018, profil=FEUILLE, mir=a > 0, det='petit')
    m.fuseau((.17, .46, .03), (.27, .3, .09), .05, .062, v, os='bras', mir=True, attache=True)
    m.boule((.275, .285, .095), (.066, .066, .062), v, os='bras', mir=True)
    m.feuille((.2, .47, .05), (.7, -.7, .2), .17, .06, f, os='bras', mir=True)
    m.patte(.1, .02, .2, .075, v, 'jambe', rp=.088, avance=.05)
    m.boule((0, .26, -.19), (.06, .06, .055), cr, os='queue')

@recette('montagnours', 'bipede')
def montagnours(m):
    b, ve, gr = '#5b4f4d', '#b3a08f', '#e8cfae'; cri = '#35b4cf'
    C = m.boule((0, .38, 0), (.33, .32, .27), b, det='fin')
    m.masque(C, 0, -.12, .66, .74, ve)
    T = m.boule((0, .84, .05), (.31, .27, .27), b, os='tete', det='fin', tete=True)
    M_ = m.boule((0, .755, .27), (.125, .088, .09), ve, os='tete', det='fin')
    m.truffe(M_, .5, .034); m.bouche(M_, -.35, .055, style='chat', creux=.014)
    m.yeux(T, .38, .1, .052, '#c4702a', haut=1.15, sourcil=(gr, 10))
    m.oreille(T, 52, 52, .1, 0, b, sombre(b, .4), ronde=True)
    m.touffe(T, 95, -15, .09, .035, b, mir=True, penche=(0, -.5, 0))
    m.fuseau((.27, .55, .02), (.39, .33, .1), .115, .13, b, os='bras', mir=True, attache=True)
    m.boule((.375, .27, .14), (.13, .12, .13), b, os='bras', mir=True, det='fin')
    for k in (-1, 0, 1): m.pointe((.35 + k * .055, .21, .24), (0, -.5, 1), .075, .02, gr, os='bras', mir=True, det='petit')
    for x, y, z, d, l in ((.35, .62, .02, (.5, 1, 0), .24), (.4, .57, .08, (1, .75, .15), .2), (.33, .6, .13, (.35, .8, .5), .17), (.42, .52, -.05, (1, .3, -.2), .16)):
        m.cristal((x, y, z), d, l, .052, cri, mir=True, lum=False)                           # les cristaux des épaules
    m.patte(.19, .03, .24, .12, b, 'jambe', rp=.135, avance=.07, griffes=gr)
    m.boule((0, .27, -.27), (.08, .08, .07), b, os='queue')


# ================================================================ à quatre pattes
def quatre(m, c, bas, x=.12, zav=.12, zar=-.2, haut=.3, r=.058, corps=(.18, .17, .27), y=.37, z=-.05, **pat):
    """le corps et les quatre pattes d'un animal"""
    C = m.boule((0, y, z), corps, c, det='fin')
    m.boule((0, y + .03, zav - .02), (corps[0] * .98, corps[1] * 1.04, corps[2] * .62), c)          # le poitrail
    m.boule((x * .95, y - .06, zar), (r * 1.55, corps[1] * .8, r * 1.9), c, os='patte.ar', mir=True)     # la cuisse
    m.patte(x, zav, haut, r, c, 'patte.av', pied=bas, **pat); m.patte(x * 1.04, zar, haut, r, c, 'patte.ar', pied=bas, **pat)
    for z_, o in ((zav, 'patte.av'), (zar, 'patte.ar')): m.fuseau((x * 1.005, .05, z_), (x * .98, haut * .52, z_), r * 1.02, r * 1.05, bas, os=o, mir=True, det='petit')
    return C

@recette('pyrenard', 'quadrupede')
def pyrenard(m):
    r, bo, cr = '#d9411c', '#6e221a', '#ffc766'
    C = quatre(m, r, bo)
    P = m.boule((0, .42, .13), (.14, .14, .15), cr, det='fin')                                 # le plastron de poils
    for a, e in ((0, -30), (34, -22), (-34, -22), (0, 8), (24, 14), (-24, 14)): m.piquer(P, a, e, .09, .05, clair(cr, .3) if e > 0 else cr, ep=.022, penche=(0, -1.6, 0), profil=FEUILLE, det='petit')
    T = m.boule((0, .76, .15), (.27, .235, .24), r, os='tete', det='fin', tete=True)
    m.masque(T, .42, -.4, .46, .36, cr, mir=True)
    M_ = m.boule((0, .685, .36), (.095, .066, .09), clair(cr, .35), os='tete', det='fin')
    m.truffe(M_, .45, .024); m.bouche(M_, -.3, .04, style='chat')
    m.yeux(T, .44, .02, .058, '#ff9a1a', blanc='#ffe9a8', sourcil=(bo, 20))
    m.oreille(T, 48, 50, .27, .105, bo, '#a03a22', penche=(.05, .25, 0))
    m.touffe(T, 88, -18, .15, .05, r, mir=True, penche=(0, -.35, 0)); m.touffe(T, 60, -42, .1, .04, cr, n=2, mir=True, penche=(.3, -.3, 0))
    m.flamme((0, .93, .19), (0, 1, -.12), .42, .125, FEU, os='tete', langues=4)                 # la crinière de feu
    m.flamme((0, .93, .0), (0, .9, -.45), .3, .1, FEU, os='tete', langues=2)
    m.pointe((0, .87, .34), (0, 1, -.5), .17, .05, FEU[1], ep=.03, os='tete', profil=FEUILLE, lum=True, det='petit')
    q = [(0, .42, -.3), (0, .46, -.44), (0, .58, -.53)]
    m.queue(q, .05, .1, r); m.boule((0, .66, -.55), (.125, .15, .125), r, os='queue')
    m.flamme((0, .7, -.56), (0, 1, -.15), .36, .115, FEU, os='queue', langues=2)

@recette('glacerf', 'quadrupede')
def glacerf(m):
    b, bl, cr = '#a9d2f5', '#f4faff', '#7d9cf0'
    C = quatre(m, b, clair('#8ebcf0', .05), x=.1, haut=.38, r=.045, corps=(.15, .15, .25), y=.45, zav=.1, zar=-.2, rp=.056)
    m.tache(C, 0, .1, .1, .14, bl, ep=.03, det=None); m.boule((0, .49, .13), (.1, .13, .07), bl)
    m.touffe(C, 0, 25, .11, .045, bl, penche=(0, -1.2, .4))
    m.fuseau((0, .52, .06), (0, .7, .12), .1, .09, b, os='corps')
    T = m.boule((0, .84, .15), (.23, .2, .21), b, os='tete', det='fin', tete=True)
    m.masque(T, 0, -.16, .78, .66, bl)
    M_ = m.boule((0, .775, .33), (.07, .05, .07), bl, os='tete')
    m.truffe(M_, .4, .016, '#5a6ab8'); m.bouche(M_, -.3, .032, style='chat', coul='#4a4a90')
    m.yeux(T, .46, -.05, .052, '#6b62d8', haut=1.2)
    m.oreille(T, 66, 38, .25, .08, b, bl, penche=(.1, .15, 0), bout=cr)
    m.touffe(T, 92, -20, .1, .035, b, mir=True, penche=(0, -.3, 0))
    a = (.07, 1.0, .13)                                                                        # les bois de cristal
    m.cristal(a, (.38, 1, 0), .36, .042, cr, os='tete', mir=True)
    m.cristal((.12, 1.13, .13), (1, .8, .1), .2, .03, cr, os='tete', mir=True); m.cristal((.09, 1.08, .14), (-.35, 1, .1), .19, .028, clair(cr, .2), os='tete', mir=True)
    m.cristal((0, 1.0, .2), (0, 1, .1), .17, .034, clair(cr, .15), os='tete')
    m.touffe(C, 180, 22, .16, .05, bl, os='queue', penche=(0, .6, 0))
    for z in (.1, -.2): m.touffe(m.boule((.1, .2, z), .03, b, os='patte.av' if z > 0 else 'patte.ar', mir=True), 90, 0, .07, .022, bl, n=2, mir=True, penche=(0, .8, 0))
    for x, z in ((.09, -.02), (.05, -.14), (.1, -.22)): m.boule((x, .575, z), (.028, .02, .028), bl, mir=True, det='petit')

@recette('tortumousse', 'quadrupede')
def tortumousse(m):
    br, bc, mo, ro = '#8a6d4c', '#a88a64', '#6ea23c', '#e8628a'
    C = m.boule((0, .43, -.08), (.4, .34, .38), br, det='fin')                                  # la carapace
    m.boule((0, .54, -.1), (.385, .27, .365), mo, det='fin')
    for a, e in ((0, 40), (48, 34), (100, 30), (150, 34), (-30, 60), (70, 66), (180, 50)):      # la mousse qui déborde
        for s in ((1, -1) if a not in (0, 180) else (1,)): m.tache(C, a * s, e - 6, .1, .08, clair(mo, .1), angles=True, couche=6, ep=.035)
    for a, e in ((72, 18), (108, 22), (145, 24)): m.piquer(C, a, e, .13, .075, sombre(br, .12), mir=True, enfonce=.02)     # les écailles pointues
    for a, e in ((26, 58), (90, 48), (135, 55)): m.piquer(C, a, e, .12, .042, ro, mir=True, profil=PETALE, det='petit')
    T = m.boule((0, .37, .2), (.285, .24, .22), br, os='tete', det='fin', tete=True)
    m.boule((0, .52, .17), (.23, .12, .19), mo, os='tete')
    for x, y in ((0, .56), (.14, .53)): m.pointe((x, y, .32 - x * .3), (x, 1, .25), .12, .037, ro, os='tete', mir=x > 0, profil=PETALE, det='petit')
    m.masque(T, 0, -.5, .62, .34, bc)
    m.yeux(T, .48, .0, .066, '#6a55d8', haut=1.25)
    m.bouche(T, -.42, .07, creux=.022); m.crocs(T, .3, -.44, .035, mir=False); m.joues(T, .66, -.38, .034, '#d88a72')
    m.patte(.24, .14, .2, .088, br, 'patte.av', rp=.105, avance=.02, griffes=clair(bc, .45)); m.patte(.25, -.28, .2, .088, br, 'patte.ar', rp=.1, avance=.02, griffes=clair(bc, .45))
    m.pointe((0, .24, -.42), (0, -.1, -1), .17, .07, br, os='queue')
    m.fuseau((0, .78, -.05), (.0, .9, -.05), .02, .016, '#4a7a2c'); m.feuille((0, .88, -.05), (.5, .75, .1), .3, .12, '#4f9a3a', ep=.022)

@recette('chatonnet', 'quadrupede')
def chatonnet(m):
    r, cr, vi = '#f59ab8', '#ffeade', '#a13f94'
    C = quatre(m, r, cr, x=.105, haut=.24, r=.055, corps=(.165, .16, .23), y=.32, rp=.068)
    m.boule((0, .35, .13), (.11, .13, .08), cr); m.touffe(C, 0, 14, .1, .045, cr, penche=(0, -1.1, .5))
    T = m.boule((0, .72, .12), (.3, .25, .25), r, os='tete', det='fin', tete=True)
    m.masque(T, 0, -.46, .62, .4, cr)
    m.yeux(T, .42, -.06, .063, '#8a3fae', sourcil=(cr, -8))
    M_ = m.boule((0, .645, .35), (.07, .045, .04), cr, os='tete')
    m.truffe(M_, .5, .015, '#d8507a'); m.bouche(M_, -.4, .036, style='chat'); m.tache(M_, 0, -.85, .017, .018, '#f2607c', couche=2); m.joues(T, .68, -.32, .036)
    m.oreille(T, 50, 48, .28, .115, r, vi, penche=(.05, .2, 0)); m.touffe(T, 46, 42, .1, .03, cr, n=2, mir=True, penche=(0, .2, .5))
    m.touffe(T, 95, -20, .13, .045, r, mir=True, penche=(0, -.3, 0))
    m.touffe(T, 0, 62, .17, .06, clair(r, .22), n=3, ecart=24, penche=(0, -.2, .9))                                                   # la houppette
    for s in (.0, -.05): m.fuseau((.27, .64 + s, .24), (.4, .655 + s * 1.7, .24), .004, .003, '#fff6f0', os='tete', mir=True, det='petit')      # les moustaches
    m.forme('cylindre', (0, .5, .06), (.15, .035, .15), vi); m.boule((0, .475, .215), (.038, .038, .034), '#f0a52a', det=None); m.boule((0, .468, .247), (.012, .015, .006), sombre('#a05a1a'), det='petit')
    q = [(0, .34, -.26), (.05, .32, -.38), (.14, .38, -.46), (.2, .5, -.47)]
    m.queue(q, .034, .034, r)                                                                   # la queue, une pelote de laine
    P = m.boule((.22, .6, -.47), .115, '#b866b4', os='queue', det='fin')
    for a in range(0, 180, 45): m.forme('cylindre', P.c, (.119, .016, .119), clair('#b866b4', .22), rot=[a, 0, 40 + a], os='queue')


# ================================================================ les oiseaux
HUPPE = [[-1, .2], [-.4, .72], [.15, 1], [.6, .66], [1, 0]]
@recette('plumelle', 'oiseau')
def plumelle(m):
    b, bl, gr = '#4aa5ec', '#ffffff', '#5a5668'
    C = m.boule((0, .35, 0), (.2, .22, .19), b, det='fin'); m.masque(C, 0, -.12, .68, .72, bl)
    T = m.boule((0, .72, .03), (.27, .23, .23), b, os='tete', det='fin', tete=True)
    m.masque(T, .38, -.16, .5, .56, bl, mir=True); m.masque(T, 0, -.5, .6, .42, bl)
    m.yeux(T, .4, -.12, .058, '#3a3f9a', sourcil=(sombre(b, .35), 14)); m.bec(T, -.36, .038, .085, '#f2a35a'); m.joues(T, .7, -.42, .03)
    for i, (a, l, w, c) in enumerate(((0, .36, .085, '#ffb37a'), (30, .3, .07, '#f58a9c'), (58, .24, .06, '#c873d8'))):       # la huppe, trois rangs de couleurs
        t = math.radians(a); d = (math.sin(t), math.cos(t), -.12)
        m.pointe((math.sin(t) * .04, .88, -.01), d, l, w, c, ep=.028, os='tete', profil=HUPPE, mir=a > 0)
    for a, l, c in ((0, .22, '#b45fd6'), (34, .2, '#e0709a')):
        t = math.radians(a); m.pointe((math.sin(t) * .04, .88, .06), (math.sin(t), math.cos(t), .1), l, .06, c, ep=.026, os='tete', profil=HUPPE, mir=a > 0, det='petit')
    m.touffe(T, 90, 12, .19, .05, clair(b, .2), n=3, ecart=34, mir=True, penche=(0, .35, -.1))
    m.aileplumes((.18, .46, 0), .3, [sombre(b, .28), b, clair(b, .3)], monte=-.25, larg=.055)
    for a in (-24, 0, 24): m.pointe((0, .28, -.15), (math.sin(math.radians(a)), -.1, -1), .24, .055, sombre(b, .2) if a else b, ep=.02, os='queue', profil=PLUME, det='petit')
    serres(m, .085, .17, gr)

def serres(m, x, haut, c, r=.018, l=.09):
    """des pattes d'oiseau : la tige et quatre doigts"""
    m.fuseau((x, .03, .01), (x, haut, 0), r, r * 1.15, c, os='patte', mir=True, det='petit')
    for a in (-32, 0, 32, 180): m.pointe((x, .018, .01), (math.sin(math.radians(a)), 0, math.cos(math.radians(a))), l * (.6 if a == 180 else 1), r * 1.05, c, ep=r, os='patte', mir=True, det='petit')

@recette('pingouillet', 'oiseau')
def pingouillet(m):
    n, bl, o = '#36405c', '#ffffff', '#f5b82e'
    C = m.goutte((0, .5, 0), (.36, .46, .31), n, profil=[[-1, .3], [-.92, .68], [-.7, .94], [-.4, 1], [-.05, .95], [.25, .85], [.55, .68], [.8, .42], [.95, .18], [1, 0]], det='fin')
    m.masque(C, 0, -.42, .68, .56, bl)
    m.masque(C, .42, .26, .33, .32, bl, mir=True)
    m.yeux(C, .43, .25, .068, '#7a52c8', haut=1.25); m.bec(C, .08, .062, .12, o); m.joues(C, .66, .0, .034)
    m.pointe((0, .92, 0), (0, 1, -.35), .13, .06, n); m.pointe((0, .93, -.03), (0, .8, -.8), .1, .045, n, det='petit')
    m.fuseau((.3, .56, 0), (.4, .26, .03), .075, .05, sombre(n, .12), os='aile', mir=True, attache=True)
    m.boule((.38, .4, .01), (.055, .2, .1), sombre(n, .12), rot=[0, 0, 18], os='aile', mir=True, det='fin'); m.pointe((.41, .26, .03), (.35, -1, 0), .09, .045, o, ep=.03, os='aile', mir=True, det='petit')
    for k in (-1, 0, 1): m.boule((.15 + k * .055, .035, .16 - abs(k) * .02), (.045, .035, .1), o, rot=[0, k * 18, 0], os='patte', mir=True, det=None)
    m.boule((.15, .05, .06), (.08, .05, .09), o, os='patte', mir=True); m.pointe((0, .2, -.27), (0, -.25, -1), .15, .085, n, ep=.04, os='queue')


# ================================================================ les dragons debout
@recette('dragonarc', 'dragon')
def dragonarc(m):
    b, cr, o = '#3f8fe0', '#ffeeb8', '#f59a3a'
    C = m.goutte((0, .38, 0), (.28, .36, .25), b, profil=OEUF, det='fin')
    m.masque(C, 0, -.3, .7, .68, cr)
    for v in (-.62, -.4, -.18, .04): m.tache(C, 0, v, .14 - abs(v + .3) * .1, .006, sombre(cr, .2), couche=1, ep=.01)          # les plis du ventre
    T = m.boule((0, .83, .06), (.255, .23, .235), b, os='tete', det='fin', tete=True)
    M_ = m.boule((0, .755, .22), (.16, .095, .12), b, os='tete', det='fin')
    m.yeux(T, .47, .1, .055, '#c22fb4', sourcil=(sombre(b, .4), 8)); m.bouche(M_, -.1, .1, creux=.024); m.crocs(M_, .5, -.06, .034)
    m.tache(M_, .2, .55, .012, .009, sombre(b, .5), mir=True, couche=2); m.joues(T, .72, -.3, .03)
    m.corneCourbe(T, 48, 52, [(.05, .1, 0), (.06, .2, .01), (.02, .29, .03)], .05, cr)
    for i, (y, z) in enumerate(((1.05, -.06), (.95, -.17), (.8, -.2))): m.pointe((0, y, z), (0, 1 - i * .4, -.6 - i * .2), .1, .045, o, ep=.02, os='tete', det='petit')
    for y, z in ((.55, -.2), (.38, -.25)): m.pointe((0, y, z), (0, .5, -1), .1, .05, o, ep=.02, det='petit')
    m.ailemembrane((.17, .6, -.13), .5, .36, b, o)
    m.fuseau((.22, .5, .06), (.31, .35, .15), .058, .048, b, os='bras', mir=True, attache=True); m.boule((.31, .34, .16), .055, b, os='bras', mir=True)
    for k in (-1, 0, 1): m.pointe((.31 + k * .026, .32, .2), (0, -.3, 1), .045, .013, cr, os='bras', mir=True, det='petit')
    m.boule((.17, .17, .02), (.12, .15, .14), b, os='jambe', mir=True); m.pied(.17, .09, .1, .055, .13, o, 'jambe', griffes=cr)
    q = [(0, .2, -.18), (0, .12, -.36), (.07, .1, -.5), (.15, .16, -.6)]
    m.queue(q, .1, .04, b); m.pointe(q[-1], (.45, .5, -.6), .17, .085, o, ep=.025, os='queue', profil=FEUILLE)


# ================================================================ les slimes
def reflet(m, E, u=-.42, v=.3, r=.05, coul='#ffffff'):
    """la petite brillance d'un corps mouillé"""
    m.tache(E, u, v, r * .6, r * 1.25, coul, tourne=-25, couche=2, ep=.008); m.tache(E, u - .1, v - .2, r * .35, r * .4, coul, couche=2, ep=.008)

@recette('gouttox', 'slime')
def gouttox(m):
    v, vc, ve = '#8a4aa8', '#c08be0', '#b5d860'
    C = m.goutte((0, .5, 0), (.4, .47, .36), v, profil=GOUTTE[:-3] + [[.66, .24]], det='fin')
    m.goutte((0, .87, 0), (.1, .17, .09), v, os='tete', profil=[[-1, .95], [-.4, .72], [.2, .4], [.7, .16], [1, 0]], attache=True); m.boule((.02, 1.06, 0), .028, vc, os='tete', det='petit')
    m.yeux(C, .4, -.25, .078, '#4b52d8', haut=1.3); m.bouche(C, -.6, .026, style='o', coul=sombre(v, .55), langue='#5a2f6a'); m.joues(C, .62, -.55, .04, '#d86ac0')
    for a, e, x, y, c in ((-40, 14, .035, .07, ve), (44, 12, .03, .06, vc), (62, -28, .045, .07, vc), (-66, -30, .05, .06, ve), (130, 0, .07, .09, vc), (-140, -20, .08, .07, ve), (175, 15, .05, .07, ve), (-95, 2, .04, .055, vc)):
        m.tache(C, a, e, x, y, c, angles=True, tourne=-25 if a < 0 else 25, ep=.014, det=None)
    for x, y, z, r in ((.31, .8, .05, .034), (-.33, .72, .1, .024), (.38, .68, -.05, .018)): m.boule((x, y, z), r, clair(ve, .2), os='tete', lum=True, det='petit')      # des bulles
    m.fuseau((.34, .38, .1), (.46, .28, .14), .06, .042, v, os='bras', mir=True, attache=True); m.boule((.465, .275, .142), .046, v, os='bras', mir=True)
    m.boule((.17, .055, .2), (.115, .055, .13), sombre(v, .16), os='pied', mir=True, det=None); reflet(m, C, -.3, .28, .05, clair(vc, .55))

@recette('mirajou', 'slime')
def mirajou(m):
    r, vi, j = '#f7c3dc', '#9a86ec', '#ffe58a'
    C = m.goutte((0, .46, 0), (.38, .43, .34), r, profil=GOUTTE[:-3] + [[.66, .26]], det='fin')
    P = [(0, .69, 0), (.0, .84, -.01), (-.02, .99, -.01), (-.075, 1.09, 0)]
    m.chemin(P, .15, .04, melange(r, vi, .35), os='tete', attache=True, det=None); m.boule(P[-1], .052, vi, os='tete')
    m.fuseau(P[1], P[2], .118, .08, melange(r, vi, .75), os='tete')
    m.yeux(C, .42, -.28, .07, '#5548d0', style='etoile', haut=1.25); m.bouche(C, -.52, .05, style='ouverte', creux=.026); m.joues(C, .66, -.52, .042)
    for a, e, t in ((-46, 14, .055), (50, 16, .045), (74, -24, .06), (-72, -26, .055), (125, 6, .06), (-130, -14, .07), (178, 10, .06)):       # des étoiles jaunes
        for k in range(5): m.tache(C, a, e, t * .3, t, j, tourne=k * 72, angles=True, couche=2, ep=.01, lum=True)
    for x, y, z, l in ((.42, .78, .02, .055), (-.42, .66, .08, .045), (.3, .97, .0, .035)):                                                     # l'air qui scintille
        for t in (0, 90): m.boule((x, y, z), (l * .2, l, l * .2), '#fff6c8', rot=[0, 0, t], os='queue', lum=True, det='petit')
    m.fuseau((.32, .36, .1), (.43, .42, .14), .055, .04, r, os='bras', mir=True, attache=True); m.boule((.435, .425, .142), .044, vi, os='bras', mir=True)
    m.boule((.16, .055, .17), (.1, .055, .12), vi, os='pied', mir=True, det=None); reflet(m, C, -.3, .22, .045)


# ================================================================ les poissons
@recette('koinou', 'poisson')
def koinou(m):
    bl, ro = '#fff4ec', '#f0603e'
    C = m.boule((0, .5, .04), (.3, .28, .33), bl, os='corps', det='fin')
    m.yeux(C, .46, .02, .072, '#6a4fd0', haut=1.25, sourcil=(sombre(ro, .4), -10)); m.bouche(C, -.42, .042, coul='#b03a2a', creux=.018); m.tache(C, 0, -.24, .014, .01, ro, couche=2)
    m.joues(C, .62, -.36, .045, '#ff9a80')
    for a, e, x, y in ((0, 58, .12, .07), (-28, 46, .05, .05), (32, 50, .06, .04), (100, 28, .1, .09), (-115, 20, .13, .1), (180, 50, .12, .1), (150, 0, .08, .07), (-150, -14, .07, .06)):
        m.tache(C, a, e, x, y, ro, angles=True, ep=.014, det=None)
    for d, l, w in (((-.45, 1, -.1), .19, .06), ((0, 1, -.15), .25, .075), ((.45, 1, -.1), .19, .06)): m.pointe((0, .74, 0), d, l, w, ro, ep=.035, profil=PETALE)            # la crête
    for y, z, l in ((.76, -.12, .2), (.7, -.22, .15)): m.pointe((0, y, z), (0, .7, -.8), l, .055, ro, ep=.03, profil=FEUILLE)
    for d, l, w in (((1, .85, -.15), .31, .085), ((1, .3, -.2), .27, .08), ((.65, 1.2, -.1), .26, .07)):                                                               # les grandes nageoires
        m.pointe((.2, .62, .02), d, l, w, ro, ep=.024, os='nageoire', profil=PETALE, mir=True, attache=d[1] == .85)
        m.pointe((.23, .64, .035), d, l * .72, w * .34, clair(ro, .4), ep=.016, os='nageoire', profil=FEUILLE, mir=True, det='petit')
    for d in ((1, -.35, .1), (.85, -.9, .1)): m.pointe((.24, .38, .06), d, .15, .05, ro, ep=.02, os='nageoire', profil=PETALE, mir=True, det='petit')
    m.boule((.11, .22, .07), (.06, .07, .07), bl, os='patte', mir=True)
    for k in (-1, 0, 1): m.pointe((.11, .2, .08), (k * .5 + .1, -1, .35), .15, .04, ro, ep=.022, os='patte', profil=PETALE, mir=True, det='petit')
    m.fuseau((0, .5, -.24), (0, .5, -.42), .15, .07, bl, os='queue', attache=True); m.tache(C, 180, 5, .1, .1, ro, angles=True)
    for d, l in (((.0, 1, -.8), .3), ((0, .35, -1), .27), ((0, -.35, -1), .25), ((0, -1, -.8), .27)): eventail(m, (0, .5, -.4), d, l, .075, ro)

def eventail(m, base, d, l, w, c, os='queue2', ep=.02):
    """un rayon de nageoire caudale, à plat dans le plan de profil (x = épaisseur)"""
    from detail3d import norme
    d = norme(d); p = plus(base, d, l / 2)
    m.forme('sphere', p, (ep, l / 2 + .02, w), c, rot=[math.degrees(math.atan2(d[2], d[1])), 0, 0], os=os, attache=False)
    m.forme('sphere', plus(base, d, l * .42), (ep * 1.25, l * .34, w * .22), clair(c, .35), rot=[math.degrees(math.atan2(d[2], d[1])), 0, 0], os=os, det='petit')

@recette('squalame', 'poisson')
def squalame(m):
    b, bl, a = '#5f86a6', '#f2f6fb', '#c9d6e6'
    C = m.boule((0, .5, .04), (.3, .27, .35), b, os='corps', det='fin')
    m.boule((0, .4, .06), (.255, .175, .325), bl, os='corps', det='fin')
    m.yeux(C, .5, .06, .068, '#5a44c8', haut=1.25, sourcil=(sombre(b, .4), 16))
    G = m.boule((0, .43, .26), (.19, .1, .13), bl, os='corps', det='fin'); m.bouche(G, .05, .13, creux=.03)
    for x in (.18, .5): m.crocs(G, x, .02 + x * .12, .032)
    m.tache(C, 0, .02, .012, .009, ENCRE, couche=2); m.tache(C, .07, .06, .01, .008, sombre(b, .5), mir=True, couche=2)
    for k in (0, 1, 2): m.tache(C, 78 + k * 13, 8, .009, .055, sombre(b, .4), angles=True, mir=True, couche=2, ep=.01)                   # les branchies
    lame(m, (0, .7, -.04), (0, 1, -.42), .33, .15, b, a, 'corps'); lame(m, (0, .66, -.27), (0, .8, -.8), .14, .06, b, a, 'corps')
    for d, l, w, z in (((1, .55, -.35), .4, .105, 0),):                                                                              # les nageoires tranchantes
        m.pointe((.22, .46, .02), d, l, w, b, ep=.028, os='nageoire', mir=True, attache=True, profil=FEUILLE); m.pointe((.25, .465, .045), d, l * .88, w * .62, a, ep=.02, os='nageoire', mir=True, profil=FEUILLE)
    m.boule((.13, .24, .08), (.06, .08, .07), b, os='patte', mir=True); m.pointe((.13, .22, .09), (.2, -1, .3), .15, .06, b, ep=.032, os='patte', mir=True, profil=FEUILLE); m.pointe((.145, .15, .115), (.2, -1, .3), .075, .03, a, ep=.03, os='patte', mir=True, det='petit')
    m.fuseau((0, .5, -.22), (0, .52, -.42), .18, .09, b, os='queue', attache=True); m.fuseau((0, .52, -.42), (0, .54, -.54), .09, .055, b, os='queue2', attache=True)
    lame(m, (0, .54, -.52), (0, 1, -.6), .32, .085, b, a, 'queue2'); lame(m, (0, .54, -.52), (0, -.9, -.7), .22, .07, b, a, 'queue2')

def lame(m, base, d, l, w, c, fil, os):
    """une nageoire de profil (plate en x), avec son fil d'acier plus clair à l'arrière"""
    from detail3d import norme
    d = norme(d); r = [math.degrees(math.atan2(d[2], d[1])), 0, 0]
    m.forme('tour', plus(base, d, l / 2), (.028, l / 2, w), c, rot=r, os=os, profil=[[-1, 1], [-.4, .86], [.2, .55], [.7, .22], [1, 0]])
    m.forme('tour', plus(plus(base, d, l * .5), (0, -d[2], d[1]), -w * .42), (.02, l * .44, w * .34), fil, rot=r, os=os, profil=[[-1, .7], [-.2, 1], [1, 0]], det='petit')


# ================================================================ les serpents et les chenilles
@recette('lampreviathan', 'serpent')
def lampreviathan(m):
    b, t = '#2c3a62', '#4fe6d2'; bc = '#40548a'
    m.fuseau((0, .62, .02), (0, .8, .05), .12, .13, b); C = m.goutte((0, .5, .02), (.19, .29, .17), b, profil=OEUF, det='fin'); m.masque(C, 0, -.15, .6, .7, bc)
    T = m.boule((0, .87, .07), (.22, .19, .21), b, os='tete', det='fin', tete=True)
    m.pointe((0, .98, .02), (0, 1, -.25), .23, .12, b, os='tete', ep=.08); m.pointe((0, .98, -.08), (0, .7, -.8), .16, .06, t, ep=.02, os='tete', lum=True)
    M_ = m.boule((0, .8, .19), (.14, .075, .1), b, os='tete', det='fin'); m.bouche(M_, .0, .085, creux=.018, coul=t); m.crocs(M_, .45, .02, .032)
    m.yeux(T, .46, .08, .056, '#4ff0dc', style='lueur', haut=.95, sourcil=(sombre(b, .3), 24))
    for d, l, w in (((1, .85, -.2), .3, .06), ((1, .35, -.2), .24, .055), ((1, -.15, -.2), .17, .045)):                                        # les ouïes-nageoires
        m.pointe((.16, .89, .03), d, l, w, t, ep=.018, os='tete', mir=True, profil=FEUILLE, lum=True); m.pointe((.16, .89, .045), d, l * .7, w * .4, b, ep=.014, os='tete', mir=True, profil=FEUILLE, det='petit')
    m.fuseau((.13, .58, .05), (.22, .4, .12), .042, .03, b, os='bras', mir=True, attache=True); m.pointe((.21, .43, .11), (.55, -1, .3), .15, .045, t, ep=.016, os='bras', mir=True, profil=FEUILLE, lum=True, det='petit')
    # la longue queue : quatre anneaux qui ondulent derrière lui, posés au sol
    P = [(0, .32, -.02), (.02, .17, -.18), (.09, .11, -.33), (.04, .1, -.5), (-.08, .11, -.64), (-.14, .17, -.75)]; R = [.17, .145, .115, .09, .065, .045]
    for i, os_ in enumerate(('anneau.1', 'anneau.2', 'anneau.3', 'queue')):
        m.fuseau(P[i], P[i + 1], R[i], R[i + 1], b, os=os_, attache=True); E = m.boule(P[i + 1], R[i + 1] * 1.03, b, os=os_)
        m.boule(plus(P[i + 1], (R[i + 1] * .82, R[i + 1] * .4, 0)), (.022, .03, .034), t, os=os_, lum=True, mir=False, det='petit'); m.boule(plus(P[i + 1], (-R[i + 1] * .82, R[i + 1] * .4, 0)), (.022, .03, .034), t, os=os_, lum=True, det='petit')
        m.pointe(plus(P[i + 1], (0, R[i + 1] * .8, 0)), (0, 1, -.5), .1 - i * .012, .035, t, ep=.014, os=os_, lum=True, det='petit')
    m.fuseau(P[4], P[5], R[4], R[5], b, os='queue')
    for d in ((-.9, .75, -.6), (.5, .85, -.7)): m.pointe(P[5], d, .24, .075, t, ep=.02, os='queue', profil=FEUILLE, lum=True)
    for u, v in ((.55, .3), (.62, -.1), (0, .32), (.4, -.5)): m.tache(C, u, v, .017, .028, t, lum=True, mir=u > 0, couche=3 if u else 14)
    m.flamme((.36, .66, .1), (0, 1, 0), .19, .05, FEU_BLEU, os='bras', langues=0)

@recette('chenilou', 'serpent')
def chenilou(m):
    v, vf, ro, vi = '#98d048', '#5fae4a', '#ffb3c8', '#c37fdc'
    C = m.boule((0, .38, .06), (.235, .26, .22), v, det='fin'); m.masque(C, 0, -.2, .62, .56, ro)
    T = m.boule((0, .74, .12), (.27, .25, .24), v, os='tete', det='fin', tete=True)
    m.yeux(T, .44, .02, .068, '#5a44c8', haut=1.25); m.bouche(T, -.34, .045, creux=.016); m.crocs(T, .055, -.38, .032); m.joues(T, .68, -.28, .046, '#ff9f8a')
    m.antennes(T, 28, 62, [(.03, .1, 0), (.08, .19, .01), (.15, .24, .03)], .021, .052, vi, vi)
    P = [(0, .3, -.12), (0, .25, -.32), (0, .22, -.5), (0, .2, -.66)]; R = [.215, .195, .17, .14]
    for i, (p, r, os_) in enumerate(zip(P, R, ('anneau.1', 'anneau.2', 'anneau.3', 'queue'))):                                                   # les anneaux de la chenille
        E = m.boule(p, (r, r, r * .85), v if i % 2 else melange(v, vf, .55), os=os_, det='fin', attache=False)
        m.tache(E, 62, 22, .04, .045, ro, angles=True, mir=True, ep=.014, det=None)
        for a in (0,): m.pointe(plus(p, (0, r * .9, 0)), (0, 1, -.2), .08, .032, vi, os=os_, det='petit')
        m.boule((r * .62, .045, p[2]), (.055, .045, .065), vi, os=os_, mir=True, det='petit'); m.fuseau((r * .62, .06, p[2]), (r * .5, p[1], p[2]), .035, .045, v, os=os_, mir=True, det='petit')
    m.pointe((0, .24, -.76), (0, .8, -1), .16, .04, vi, os='queue')
    for y, x in ((.45, .2), (.29, .21)): m.fuseau((x, y, .13), (x + .07, y - .05, .2), .032, .026, v, os='bras' , mir=True, det='petit'); m.boule((x + .075, y - .055, .205), .033, vi, os='bras', mir=True, det='petit')
    m.boule((.11, .06, .14), (.075, .06, .1), vi, os='corps', mir=True)


# ================================================================ insectes, araignées et crabes
def pattesFines(m, L, c, bout, r=.03, bague=None):
    """des pattes en deux morceaux : L = [(hanche), (genou), (bout du pied)] ; la 1re paire devant"""
    for i, (h, g, p) in enumerate(L):
        os_ = 'patte.%d' % (i + 1); m.fuseau(h, g, r * 1.05, r * 1.15, c, os=os_, mir=True, attache=True, det='petit'); m.boule(g, r * 1.3, bague or c, os=os_, mir=True, det='petit')
        d = tuple(b - a for a, b in zip(g, p)); m.pointe(g, d, math.sqrt(sum(x * x for x in d)), r * 1.2, bout, os=os_, mir=True, profil=[[-1, .85], [-.4, 1], [.4, .62], [1, .06]], det='petit')

@recette('araignette', 'insecte')
def araignette(m):
    v, vc, ro, li = '#4b2b57', '#6d4380', '#ff6fa0', '#c08ae8'
    A = m.boule((0, .56, -.27), (.3, .28, .31), v, os='queue', det='fin')                                # l'abdomen, avec son cœur
    for s in (-1, 1): m.boule((s * .062, .80, -.13), (.078, .035, .068), ro, rot=[-38, 0, 0], os='queue')
    m.pointe((0, .815, -.12), (0, -.38, .95), .13, .11, ro, ep=.03, os='queue')
    for a, e in ((55, 40), (80, 12), (120, 35), (160, 15)): m.tache(A, a, e, .035, .045, ro if a in (55, 160) else li, angles=True, mir=True, ep=.014, det=None)
    for a in (35, 62): m.tache(A, a, 24, .022, .11, li, angles=True, mir=True, tourne=-18, ep=.012)
    T = m.boule((0, .43, .12), (.27, .235, .23), v, os='tete', det='fin', tete=True); m.boule((0, .42, -.02), (.19, .17, .17), vc)
    m.yeux(T, .43, -.02, .068, '#6a5cf0', style='etoile', haut=1.15); m.bouche(T, -.44, .035, coul='#1d0f26', creux=.013); m.joues(T, .64, -.34, .03, ro)
    m.tache(T, 0, .6, .028, .035, li, tourne=45, couche=2)
    for u, v_, r in ((.3, .52, .026), (.6, .42, .02)): m.boule(T.point(u, v_)[0], r, ro, os='tete', mir=True, lum=True, det='petit')           # les petits yeux en plus
    m.crocs(T, .13, -.6, .055, coul='#f4e6ff')
    pattesFines(m, [((.14, .42, .1), (.36, .62, .24), (.42, .0, .38)), ((.17, .42, .03), (.46, .67, .07), (.57, .0, .12)), ((.17, .42, -.05), (.46, .67, -.13), (.57, .0, -.22)), ((.13, .42, -.12), (.36, .63, -.33), (.42, .0, -.55))], v, sombre(v, .15), r=.034, bague=li)

@recette('crabidou', 'insecte')
def crabidou(m):
    b, ro, po, bl = '#2f7fcc', '#7a6a5c', '#d2a56c', '#cfe0ee'
    C = m.boule((0, .38, 0), (.36, .24, .28), b, det='fin'); m.boule((0, .27, .04), (.29, .13, .25), bl, det='fin')
    m.goutte((0, .5, -.05), (.375, .2, .3), ro, profil=[[-1, .92], [-.7, 1], [-.2, .96], [.3, .78], [.7, .48], [1, 0]], det='fin')                          # la carapace de roche
    K = m.boule((0, .46, -.05), (.37, .22, .3), ro)
    for a, e, l in ((0, 88, .13), (62, 48, .13), (88, 12, .11), (125, 40, .12), (150, 8, .1)): m.piquer(K, a, e, l + .03, .085, po, mir=a > 0, enfonce=.04, det='petit')
    for a, e, r, c in ((0, 50, .055, '#58b4f0'), (0, 74, .035, '#58b4f0'), (30, 60, .03, clair(b, .2)), (-34, 52, .028, clair(b, .2)), (100, 55, .04, '#58b4f0'), (-140, 50, .05, '#58b4f0')): m.tache(K, a, e, r, r * .8, c, angles=True, couche=3, ep=.03, det=None)
    F = m.boule((0, .38, .13), (.25, .18, .19), b, os='tete', det='fin', tete=True)
    m.yeux(F, .46, .18, .066, '#3a2a22', blanc='#ffe9c4', haut=1.05, sourcil=(sombre(b, .4), 20)); m.tache(F, 0, .62, .034, .034, '#8fd4ff', couche=2, ep=.014)
    m.masque(F, 0, -.5, .6, .32, bl); m.bouche(F, -.35, .05, creux=.016, coul='#1a2a44')
    # les grosses pinces
    m.fuseau((.3, .34, .12), (.44, .25, .2), .05, .055, b, os='bras', mir=True, attache=True); m.boule((.44, .25, .2), .06, clair(b, .2), os='bras', mir=True)
    P = m.boule((.48, .22, .27), (.13, .155, .13), b, os='bras', mir=True, det='fin', rot=[0, 0, 14])
    m.pointe((.52, .16, .29), (-.55, -1, .25), .2, .085, b, os='bras', mir=True, profil=CORNE); m.pointe((.42, .17, .3), (-.75, -.45, .3), .16, .06, sombre(b, .12), os='bras', mir=True, profil=CORNE)
    for k in range(3): m.boule((.475 - k * .02, .1 - k * .018 + .02, .345 - k * .004), .014, bl, os='bras', mir=True, det='petit')
    m.tache(P, .2, .45, .04, .03, '#7cc4f5', mir=True, couche=2); m.tache(P, -.3, .15, .02, .018, '#7cc4f5', mir=True, couche=2)
    pattesFines(m, [((.26, .28, .06), (.44, .36, .08), (.5, .0, .12)), ((.27, .28, -.04), (.47, .37, -.06), (.56, .0, -.08)), ((.24, .28, -.13), (.42, .36, -.22), (.5, .0, -.3))], b, sombre(b, .2), r=.032, bague=clair(b, .2))

@recette('cocciboule', 'insecte')
def cocciboule(m):
    r, n = '#e8344e', '#33203c'
    C = m.boule((0, .45, -.04), (.33, .31, .33), r, det='fin')
    m.boule((.012, .47, -.075), (.335, .32, .325), sombre(r, .06), rot=[0, 6, 0], os='aile', mir=True, det='fin')                                           # les élytres
    m.forme('sphere', (0, .48, -.09), (.012, .322, .33), n, det='fin')
    for a, e, t in ((52, 52, .062), (96, 34, .07), (78, 2, .06), (128, 6, .068), (146, 46, .066), (160, -18, .05)):
        m.tache(Bo((0, .47, -.075), (.345, .328, .335), 'aile'), a, e, t, t, n, angles=True, mir=True, ep=.014, det=None)
    T = m.boule((0, .45, .1), (.285, .26, .235), r, os='tete', det='fin', tete=True)
    m.yeux(T, .4, .0, .074, '#4d49d6', haut=1.25); m.bouche(T, -.42, .045, creux=.02); m.joues(T, .62, -.34, .042, '#ff9ab0')
    m.antennes(T, 26, 62, [(-.005, .08, .01), (.03, .15, .02), (.09, .2, .03)], .018, .056, n, n, os='antenne')
    m.boule((0, .24, -.02), (.25, .12, .24), n)
    for i, (x, z) in enumerate(((.17, .15), (.24, -.03), (.18, -.21))):                                                                                     # six petites pattes rondes
        m.fuseau((x * .8, .24, z), (x, .07, z * 1.05), .045, .042, n, os='patte.%d' % (i + 1), mir=True, attache=True, det='petit'); m.boule((x * 1.04, .045, z * 1.05 + .02), (.062, .045, .075), n, os='patte.%d' % (i + 1), mir=True)
    m.fuseau((.2, .33, .16), (.27, .24, .25), .035, .04, n, os='bras', mir=True, det='petit', attache=True); m.boule((.27, .24, .25), .045, n, os='bras', mir=True)

def Bo(c, r, os):
    from detail3d import Boule
    return Boule(c, r, os)

@recette('libellune', 'insecte')
def libellune(m):
    t, bl, vi = '#5fd0c8', '#f4fbff', '#9a8cf0'
    C = m.goutte((0, .38, 0), (.115, .22, .11), t, profil=OEUF, det='fin'); m.masque(C, 0, -.1, .66, .74, bl)
    P = [(0, .2, -.01), (0, .14, -.1), (0, .11, -.22), (0, .13, -.34), (0, .18, -.44)]                                                                         # le long abdomen
    for i in range(4): m.fuseau(P[i], P[i + 1], .078 - i * .013, .066 - i * .013, t if i % 2 else clair(t, .35), os='queue', attache=i == 0); m.boule(P[i + 1], .068 - i * .013, vi if i == 3 else t, os='queue', det='petit')
    m.pointe(P[4], (0, .6, -1), .09, .03, vi, os='queue', det='petit')
    T = m.boule((0, .74, .04), (.215, .195, .19), t, os='tete', det='fin', tete=True); m.masque(T, 0, -.42, .8, .5, bl); m.tache(T, .4, .52, .05, .03, clair(t, .55), mir=True, tourne=25)
    m.yeux(T, .46, -.06, .058, '#4a3fb0', haut=1.2, sourcil=(sombre(t, .4), 12)); m.bouche(T, -.5, .03, creux=.012, style='chat'); m.joues(T, .7, -.42, .028)
    m.antennes(T, 30, 60, [(.02, .12, 0), (.07, .22, 0), (.16, .3, .02)], .017, (.05, .036, .032), t, vi, os='antenne')
    m.ailepapillon((.08, .5, -.07), .54, .4, .165, vi, '#e6f6ff', pois='#ffffff')
    m.touffe(C, 0, 58, .1, .04, bl, n=3, penche=(0, -.6, .8)); m.boule((0, .55, .0), (.12, .055, .11), bl)
    m.fuseau((.09, .47, .05), (.155, .35, .12), .03, .025, t, os='bras', mir=True, attache=True); m.boule((.157, .345, .125), .032, vi, os='bras', mir=True, det='petit')
    for i, (x, z, l) in enumerate(((.05, .05, .02), (.07, -.01, .0))): m.fuseau((x, .24, z), (x + .05, .1, z + .04), .026, .02, t, os='patte.%d' % (i + 1), mir=True, attache=True, det='petit'); m.boule((x + .053, .085, z + .055), (.03, .025, .042), vi, os='patte.%d' % (i + 1), mir=True, det='petit')


# ================================================================ méduses et pieuvres
def tentacules(m, y, rayon, L, r, c, bout, vent=None, releve=.05):
    """huit tentacules en rond, qui s'ouvrent vers l'extérieur ; ventouses claires dessous"""
    for i in range(8):
        a = 2 * math.pi * (i + .5) / 8; d = (math.sin(a), 0, math.cos(a)); os_ = 'tentacule.%d' % (i + 1)
        p = [(d[0] * rayon * k, h, d[2] * rayon * k) for k, h in ((.62, y), (.95, y * .55), (1.15 + L * .6, .055), (1.15 + L * 1.5, .05 + releve))]
        m.chemin(p[:3], r, r * .72, c, os=os_, attache=True); m.fuseau(p[2], p[3], r * .72, r * .5, bout, os=os_, det='petit'); m.boule(p[3], r * .56, bout, os=os_, det='petit')
        if vent:
            for k in (.35, .8): q = tuple(u + (v - u) * k for u, v in zip(p[1], p[2])); m.boule(plus(q, (d[0] * r * .8, r * .25, d[2] * r * .8)), r * .28, vent, os=os_, det='petit')

@recette('meduflou', 'tentacules')
def meduflou(m):
    v, t = '#cdb6f2', '#5fd4c4'
    C = m.goutte((0, .66, 0), (.3, .4, .28), v, profil=GOUTTE, det='fin')
    m.goutte((0, .955, 0), (.085, .125, .08), t, os='tete', profil=[[-1, 1], [-.3, .62], [.4, .25], [1, 0]], attache=True)
    for a, e, l in ((55, 28, .13), (90, 18, .15), (130, 28, .13), (180, 26, .15), (90, 40, .1)): m.piquer(C, a, e, l, .042, t, ep=.02, profil=FEUILLE, mir=a < 180, penche=(0, 1.3, 0), det='petit')                # les franges
    m.goutte((0, .36, 0), (.27, .07, .25), clair(v, .3), profil=[[-1, .7], [-.4, 1], [.5, .96], [1, .8]], det='fin')
    for i in range(12): a = 2 * math.pi * i / 12; m.boule((math.sin(a) * .245, .33, math.cos(a) * .225), (.05, .042, .045), t if i % 2 else clair(v, .45), det='petit')         # l'ourlet
    m.yeux(C, .44, -.4, .062, '#5548d0', haut=1.25); m.bouche(C, -.68, .035, creux=.014); m.joues(C, .66, -.62, .032)
    for a, e in ((-36, 12), (70, -8), (150, 5), (-120, -10), (-160, 22)): m.tache(C, a, e, .03, .042, t, angles=True, ep=.012, lum=True)
    reflet(m, C, -.3, .1, .04)
    tentacules(m, .32, .2, .26, .062, v, t, vent=clair(v, .6), releve=.1)

@recette('pieuvrette', 'tentacules')
def pieuvrette(m):
    r, cl = '#f585ac', '#ffd3e2'
    C = m.goutte((0, .6, 0), (.31, .42, .29), r, profil=OEUF, det='fin')
    m.masque(C, 0, -.7, .55, .2, cl)
    m.yeux(C, .46, -.22, .07, '#5548d0', haut=1.3); m.bouche(C, -.42, .036, style='chat', creux=.014); m.joues(C, .7, -.46, .04, '#ff6f96')
    for a, e, x, y in ((-26, 40, .055, .065), (30, 30, .045, .055), (-60, 26, .03, .035), (110, 28, .06, .07), (175, 34, .07, .08), (-130, 10, .06, .06), (140, -5, .045, .05)): m.tache(C, a, e, x, y, cl, angles=True, ep=.012, det=None)
    m.boule((0, .22, 0), (.26, .1, .24), sombre(r, .08), det='fin'); reflet(m, C, .34, .42, .035)
    m.chemin([(.27, .47, .05), (.38, .42, .1), (.45, .48, .12)], .055, .045, r, os='bras', mir=True, attache=True); m.boule((.46, .51, .12), .052, cl, os='bras', mir=True)      # les bras levés
    tentacules(m, .24, .23, .16, .058, r, cl, vent=cl, releve=.05)


# ================================================================ les fantômes et les fumées
@recette('spectrel', 'fantome')
def spectrel(m):
    v, t = '#c9bce8', '#48e8d6'
    C = m.goutte((0, .56, 0), (.31, .36, .28), v, profil=[[-1, .3], [-.85, .56], [-.6, .86], [-.3, 1], [0, .96], [.3, .74], [.6, .46], [.85, .32], [1, .27]], det='fin')
    m.chemin([(0, .82, 0), (.0, .97, -.01), (-.045, 1.09, -.01), (-.055, 1.17, 0), (.0, 1.23, 0)], .14, .03, v, os='tete', attache=True, det=None); m.boule((.0, 1.23, 0), .036, clair(v, .35), os='tete')
    m.yeux(C, .4, -.22, .062, t, style='lueur', haut=1.3); m.bouche(C, -.55, .02, style='o', coul='#4a3a6a', langue='#7a68a0'); m.joues(C, .66, -.5, .036, '#e0a0d8')
    for a, l in ((0, .15), (55, .13), (110, .14), (180, .16), (-55, .13), (-110, .14)):                                                                          # le drap en pointes
        t_ = math.radians(a); m.pointe((math.sin(t_) * .1, .3, math.cos(t_) * .09), (math.sin(t_) * .4, -1, math.cos(t_) * .4), l + .05, .07, v if a % 110 else clair(v, .25), os='queue', profil=FEUILLE, det='petit', attache=a == 0)
    m.pointe((0, .28, -.02), (0, -1, -.35), .24, .09, v, os='queue', profil=FEUILLE)
    for y, l in ((.34, .3), (.42, .22)): m.flamme((.33, y, .02), (.35, 1, 0), l, .055, FEU_BLEU, os='bras', mir=True, langues=1)                                      # ses mains de flamme
    m.fuseau((.27, .46, .04), (.35, .37, .06), .045, .03, v, os='bras', mir=True, attache=True)
    m.tache(C, 0, .35, .035, .05, clair(v, .5)); reflet(m, C, -.4, .12, .04, clair(v, .7))

@recette('fumichon', 'fantome')
def fumichon(m):
    n, g, br = '#5a4f5e', '#a79fb2', '#ff7a1e'
    C = m.goutte((0, .5, 0), (.33, .4, .3), n, profil=GOUTTE[:-3] + [[.7, .22]], det='fin')
    m.chemin([(0, .69, 0), (.02, .85, 0), (.0, .98, 0), (-.055, 1.05, 0), (-.03, 1.14, 0), (.035, 1.16, 0)], .13, .03, n, os='tete', attache=True, det=None)
    m.chemin([(-.05, 1.04, .02), (-.035, 1.14, .02), (.04, 1.18, .01), (.075, 1.12, .01)], .042, .024, g, os='tete')
    m.yeux(C, .4, -.36, .058, '#7a4fe0', haut=1.0); m.bouche(C, -.64, .05, creux=.016, coul='#1c1420'); m.joues(C, .62, -.6, .03, '#c86a5a')
    for s in (1,): m.disque(C, .4, -.22, .07, .032, sombre(n, .22), h=.042, tourne=10, mir=True)                                                              # les paupières lourdes
    for a, e, h in ((-34, 6, .1), (30, 10, .12), (150, 6, .13), (-125, 0, .11)):                                                                              # les fissures de braise
        for k, (dx, tr) in enumerate(((0, 25), (5, -30), (0, 20))): m.tache(C, a + dx, e + 9 - k * 9, .014, h * .36, br, angles=True, tourne=tr, lum=True, couche=2, ep=.01)
    for x, y, z, r in ((.36, .36, .02, .062), (.41, .45, .0, .048), (.39, .53, 0, .034), (.42, .585, 0, .022)): m.boule((x, y, z), r, g, os='bras', mir=True, attache=r > .06, det=None)
    for x, y, r in ((-.31, .86, .045), (-.335, .77, .032), (-.29, .71, .02)): m.boule((x, y, .02), r, clair(g, .2), os='tete')
    for a in (0, 90, 180, 270): t = math.radians(a + 45); m.pointe((math.sin(t) * .08, .15, math.cos(t) * .08), (math.sin(t) * .5, -1, math.cos(t) * .5), .15, .065, g, os='queue', profil=FEUILLE, attache=a == 0)
    m.boule((.47, .78, .06), .058, FEU[1], os='satellite', lum=True); m.flamme((.47, .78, .06), (0, 1, 0), .2, .052, FEU, os='satellite', langues=0)                   # la braise qui tourne autour de lui


# ================================================================ les robots à roues
@recette('boulonnet', 'roulant')
def boulonnet(m):
    g, b, n, t = '#c3c9dc', '#3f8fe0', '#2c3450', '#46f0c8'
    C = m.boule((0, .54, 0), (.38, .36, .34), g, os='corps', det='fin')
    m.forme('cylindre', (0, .56, 0), (.385, .02, .345), sombre(g, .3), det='fin'); m.boule((0, .74, -.01), (.3, .165, .27), clair(g, .3), det='fin')
    m.masque(C, 0, .14, .8, .31, sombre(g, .28)); m.masque(C, 0, .14, .74, .245, '#14243a', sort=.034)                              # la visière
    for x in (.42,): m.disque(C, x * .82, .16, .055, .062, t, h=.014, mir=True, lum=True); m.disque(C, x * .82, .16, .026, .03, '#dafff4', dx=-.012, dy=.018, h=.02, mir=True, lum=True, det='petit')
    m.disque(C, 0, -.4, .11, .055, sombre(g, .2), h=.022, ep=.05)
    for k in range(-2, 3): m.disque(C, 0, -.4, .0085, .038, n, dx=k * .036, h=.03, det='petit')
    m.forme('cylindre', (0, .9, 0), (.16, .07, .16), b, det='fin'); m.forme('cylindre', (0, .945, 0), (.115, .035, .115), clair(b, .35)); m.forme('cylindre', (0, .966, 0), (.06, .02, .06), n)
    m.forme('cylindre', (.37, .56, 0), (.13, .075, .13), b, rot=[0, 0, 90], mir=True, det='fin'); m.forme('cylindre', (.41, .56, 0), (.085, .03, .085), clair(b, .35), rot=[0, 0, 90], mir=True)
    for a, e in ((34, 42), (90, 48), (146, 42), (48, -28), (132, -20), (165, 0)):                                                                                       # les boulons
        p, n_ = C.vers(a, e); from_ = plus(p, n_, .004); m.boule(from_, .024, b if a == 34 else sombre(g, .35), mir=True, det='petit')
    m.boule((.3, .37, .02), (.05, .05, .05), sombre(g, .3), os='bras', mir=True, attache=True, det='petit'); m.fuseau((.31, .37, .04), (.36, .29, .17), .026, .026, n, os='bras', mir=True, det='petit')
    for d in ((.3, -.15, 1), (-.45, -.15, 1)): m.pointe((.36, .28, .175), d, .085, .024, b, os='bras', mir=True, det='petit')
    m.forme('boite', (0, .22, 0), (.17, .045, .2), sombre(g, .35))
    for z, o in ((.15, 'roue.av'), (-.17, 'roue.ar')):
        m.fuseau((.12, .2, z), (.27, .145, z), .03, .03, n, det='petit', mir=True)
        m.forme('cylindre', (.285, .145, z), (.145, .115, .145), n, rot=[0, 0, 90], os=o, mir=True, det='fin'); m.forme('cylindre', (.345, .145, z), (.08, .016, .08), b, rot=[0, 0, 90], os=o, mir=True)
        m.forme('cylindre', (.354, .145, z), (.03, .016, .03), clair(g, .3), rot=[0, 0, 90], os=o, mir=True, det='petit')
        for k in range(8): a = 2 * math.pi * k / 8; m.forme('boite', (.285, .145 + math.cos(a) * .143, z + math.sin(a) * .143), (.055, .014, .02), sombre(n, .35), rot=[math.degrees(a), 0, 0], os=o, mir=True)      # les crampons
    m.boule((0, .52, -.33), (.09, .1, .05), sombre(g, .3)); m.boule((0, .52, -.375), (.045, .045, .02), t, lum=True)


def modele(id_):
    """(formes, squelette) d'un Animone qui a sa recette"""
    sq, f = RECETTES[id_]; m = Modele(); f(m)
    return m.f, sq


if __name__ == '__main__':
    for i in sys.argv[1:] or RECETTES:
        p = os.path.join(RACINE, 'contenu', 'animones', i + '.json'); j = json.load(open(p, encoding='utf-8'))
        if j.get('genere') is False and i not in sys.argv[1:]: print(i, ': changé dans l\'admin, gardé'); continue
        j['modele'], j['squelette'] = modele(i); j.pop('genere', None); j['recette'] = True
        open(p, 'w', encoding='utf-8').write(json.dumps(j, ensure_ascii=False, indent=1))
        print('%-14s %-11s %d formes' % (i, j['squelette'], len(j['modele'])))
