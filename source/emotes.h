/* emotes.h — les gestes du héros (demande de steve, 2026-12-22 : saluer, danser, s'asseoir…) : la roue des gestes.
   ZL ou clic du stick gauche (manette), G (clavier), le bouton au visage sous le zoom (au doigt). Le stick ou les flèches choisissent, A fait le geste,
   Y passe au mode photo, B ferme. Un geste s'arrête quand on marche ; les autres joueurs le voient (« geste » de la présence, en_ligne.h)
   et les habitants tout près répondent (reactions.h). Les poses : poses.h. Inclus après voix.h. */
#pragma once

static struct { int on, sel; float t; } RG = {.sel = 1};
static void reactionsGeste(int g);                    /* reactions.h */
static void photoModeOuvrir(void);                    /* mode_photo.h */
static int emotesActif(void) { return RG.on; }
static int gestePossible(void) { return !M.monture && !M.surf && !GLI.on && !pecheActive() && !rocherTenu(); }

/* un petit visage rond dessiné en 2D (x, y : son milieu en pixels) */
static void smileyTrait(float x, float y, float l, float creux, float ep, Coul c) { for (int i = -6; i <= 6; i++) { float u = i / 6.f; disque(x + u * l, y + creux * (1 - u * u), ep, c); } }
static void smileyDessiner(int ex, float x, float y, float r) {
    Coul n = C4(0x4a2e1c, 1); Visage v; visageDe(ex, &v);
    disque(x, y + r * .06f, r * 1.04f, C4(0x000000, .2f)); disque(x, y, r, C4(0xb98448, 1)); disque(x, y, r * .92f, C4(ex == EX_COLERE ? 0xffa27a : ex == EX_PLEURE || ex == EX_TRISTE ? 0xbfd8f5 : 0xffd968, 1));
    for (int s = 0; s < 2; s++) { float c = s ? 1.f : -1.f, ox = x + c * r * .36f, oy = y - r * .12f;
        if (v.yeux[s] == YE_PLISSES) smileyTrait(ox, oy + r * .06f, r * .17f, -r * .2f, r * .055f, n);
        else if (v.yeux[s] == YE_FERMES) smileyTrait(ox, oy, r * .17f, r * .12f, r * .05f, n);
        else if (v.yeux[s] == YE_COEUR) { Coul k = C4(0xe8405c, 1); disque(ox - r * .08f, oy - r * .04f, r * .11f, k); disque(ox + r * .08f, oy - r * .04f, r * .11f, k); lotTri(ox - r * .18f, oy, ox + r * .18f, oy, ox, oy + r * .22f, k); }
        else { disque(ox, oy, r * (v.ouvre > 1 ? .15f : v.ouvre < .87f ? .1f : .125f), n); disque(ox + r * .04f, oy - r * .05f, r * .04f, C4(0xffffff, 1)); }
        if (v.incline[s] > .3f || v.incline[s] < -.1f) for (int i = 0; i <= 6; i++) { float u = i / 6.f - .5f; disque(ox + u * r * .4f, oy - r * .28f + u * c * v.incline[s] * r * .6f, r * .045f, n); }
        if (v.larmes) disque(ox + c * r * .06f, oy + r * (.25f + .15f * fmodf(TEMPS + s * .4f, 1)), r * .09f, C4(0x5ab4f0, 1));
        if (v.rouge) disque(x + c * r * .58f, y + r * .2f, r * .13f, C4(0xff7f8a, .6f)); }
    float by = y + r * .38f; Coul b = C4(0x8a2f3a, 1);
    switch (v.bouche) {
    case BO_SOURIRE: case BO_RIRE: { float l = r * (v.bouche == BO_RIRE ? .42f : .34f); for (int i = 0; i < 12; i++) { float a = PI * i / 12, q = PI * (i + 1) / 12; lotTri(x, by - r * .1f, x + cosf(a) * l, by - r * .1f + sinf(a) * l * .85f, x + cosf(q) * l, by - r * .1f + sinf(q) * l * .85f, b); } } break;
    case BO_O: disque(x, by + r * .05f, r * .13f, b); break;
    case BO_TRISTE: smileyTrait(x, by + r * .14f, r * .24f, -r * .16f, r * .05f, n); break;
    case BO_DENTS: rectR(x - r * .28f, by - r * .06f, r * .56f, r * .22f, r * .08f, n); rectR(x - r * .23f, by - r * .02f, r * .46f, r * .14f, r * .05f, C4(0xffffff, 1)); break;
    case BO_TRAIT: smileyTrait(x + r * .06f, by + r * .02f, r * .17f, 0, r * .045f, n); break;
    case BO_VAGUE: for (int i = -8; i <= 8; i++) disque(x + i * r * .035f, by + sinf(i * .8f) * r * .05f, r * .045f, n); break;
    default: smileyTrait(x, by - r * .04f, r * .26f, r * .16f, r * .05f, n); break;
    }
}
/* la roue : 12 gestes autour du héros (toile 1280 x 720 de minijeux.h) */
static void rouePos(int g, float *x, float *y) { float a = (g - 1) * 2 * PI / (GE_EMOTES - 1) - PI / 2; *x = VW / 2 + cosf(a) * 330; *y = 344 + sinf(a) * 268; }
/* se tourner vers quelqu'un tout près (habitant, joueur), sinon vers la caméra */
static void gesteTourner(void) {
    float best = 4, a = M.camAngle;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if ((h->sorte != HB_PNJ && h->sorte != HB_DRESSEUR) || h->cache) continue; float d = hypotf(h->x - M.x, h->z - M.z); if (d < best) { best = d; a = atan2f(h->x - M.x, h->z - M.z); } }
    for (int i = 0; EN_LIGNE && i < EL.nautres; i++) { ElAutre *o = &EL.autres[i]; float d = hypotf(o->x - M.x, o->z - M.z); if (d < best) { best = d; a = atan2f(o->x - M.x, o->z - M.z); } }
    M.angle = a;
}
static void gesteFaire(int g) {
    if (g <= 0 || g >= GE_EMOTES || !gestePossible()) return;
    joueurMaillage(); gesteTourner(); persoGeste(&JOUEUR, g, 0); M.vitesse = 0; M.marche = 0; reactionsGeste(g); q3Geste(g);
}
static void reactionsGesteFin(void);
static void gesteArreter(void) { if (JOUEUR.geste) { JOUEUR.geste = 0; reactionsGesteFin(); } }
/* marcher arrête tous les gestes, sauf celui qu'on tient image par image (pousser un rocher : persoTenir) */
static void gesteMarche(void) { if (JOUEUR.geste && JOUEUR.gFin > TEMPS + .12f) gesteArreter(); }
static void gesteBoutonDessiner(float x, float y, float r) { smileyDessiner(EX_JOIE, x, y, r * .72f); }
static void roueOuvrir(void) {
    if (!gestePossible()) { infoBreve(M.monture ? "Descends d'abord de ta monture (Y)." : "Pas ici !"); return; }
    RG.on = 1; RG.t = 0; gesteArreter();
}
static int emotesMaj(float dt) {
    if (!RG.on) {
        float x, y, r; gesteBoutonPos(&x, &y, &r);
        if (!enPromenade() || DEC.on) return 0;      /* (en décorant, ZL tourne le meuble : maison.h) */
        if (IN.geste || (TACTILE && touche(x - r * 1.2f, y - r * 1.2f, r * 2.4f, r * 2.4f))) { roueOuvrir(); return RG.on; }
        return 0;
    }
    mjToile(); RG.t += dt; M.vitesse = 0; M.marche = 0;
    if (IN.mx * IN.mx + IN.my * IN.my > .3f) { float a = atan2f(IN.my, IN.mx) + PI / 2; int n = GE_EMOTES - 1; RG.sel = 1 + ((int)floorf(a / (2 * PI / n) + .5f) + 2 * n) % n; }
    else if (IN.gauche || IN.haut) RG.sel = (RG.sel + GE_EMOTES - 3) % (GE_EMOTES - 1) + 1; else if (IN.droite || IN.bas) RG.sel = RG.sel % (GE_EMOTES - 1) + 1;
    if (IN.tap) {
        for (int g = 1; g < GE_EMOTES; g++) { float x, y; rouePos(g, &x, &y); if (hypotf(vTapX() - x, vTapY() - y) < 62) { RG.sel = g; RG.on = 0; gesteFaire(g); return 1; } }
        if (vTouche(VW - 270, VH - 90, 230, 64)) { RG.on = 0; photoModeOuvrir(); return 1; }
        RG.on = 0; return 1;                        /* toucher à côté : fermer */
    }
    if (IN.y) { RG.on = 0; photoModeOuvrir(); return 1; }
    if (IN.b || IN.menu || (IN.geste && RG.t > .1f)) { RG.on = 0; return 1; }
    if (IN.a) { RG.on = 0; gesteFaire(RG.sel); }
    return 1;
}
static void emotesDessiner2D(void) {
    if (!RG.on) return;
    mjToile(); float o = clampf(RG.t * 6, 0, 1); rect(0, 0, ECR_L, ECR_H, C4(0x2b2236, .28f * o));
    for (int g = 1; g < GE_EMOTES; g++) { float x, y; rouePos(g, &x, &y); x = VW / 2 + (x - VW / 2) * o; y = 344 + (y - 344) * o; int s = g == RG.sel && !TACTILE; float r = s ? 47 : 40;
        if (s) vDisque(x, y - 8, r + 7, C4(0xe8642c, 1));
        smileyDessiner(GESTES[g].expr, vx(x), vy(y - 8), r * MJK);
        float w = largeurTexte(GESTES[g].nom, 20 * MJK) / MJK + 22; vRectR(x - w / 2, y + 34, w, 28, 14, C4(s ? 0xe8642c : 0x2b2236, .92f)); vTexte(GESTES[g].nom, x, y + 48, 20, 0xffffff); }
    vBouton(TACTILE ? "Photo" : "Y : photo", VW - 270, VH - 90, 230, 64, 0, 0xa8d8ff);
    if (TACTILE) vBouton("Fermer", 40, VH - 90, 200, 64, 0, 0xd9d3c5);
    if (!TACTILE) vTexte("Stick : choisir   A : faire le geste   B : fermer", VW / 2, 700, 20, 0xffffff);
}
