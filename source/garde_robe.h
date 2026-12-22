/* garde_robe.h — Mon apparence (Menu → Plus → Système), comme « Mon apparence » d'Animone 2D : pour chaque partie (visage, yeux, nez, joues, coiffure, barbe, haut,
   bas, chaussures, chapeau, accessoire) une pièce et une couleur, et la couleur de peau ; à droite, le héros en 3D qui tourne.
   Gauche / droite (ou A) : la pièce ou la couleur suivante. Une pièce fermée se voit, mais ne se garde pas en sortant :
   A l'achète si elle a un prix ; sinon on dit comment la gagner (médaille, machine à coudre). Les données : apparence.h.
   Inclus après menus2d.h. */
#pragma once

static struct { Look avant, moi; int dos; } GR;            /* dos : le héros vu de dos (Y) */
#define GR_MODELE 0                                      /* un modèle tout prêt (« modeles » d'apparence3d.json), ou ma tenue */
#define GR_TAILLE (2 + 2 * (AP_N - 1))                   /* la taille (55 à 130 %, par 5) : un enfant, un grand */
#define GR_HASARD (GR_TAILLE + 1)
#define GR_FINI (GR_HASARD + 1)
static int grLignes(void) { return GR_FINI + 1; }
/* la ligne s : sa partie, et 1 si c'est la ligne de la couleur */
static int grPartie(int s, int *coul) { s--; if (s <= 0) { *coul = 1; return AP_PEAU; } *coul = s % 2 == 0; return (s + 1) / 2; }
static void grOuvrir(void) { apCharger(); GR.dos = 0; GR.avant = GR.moi = P.look; pageOuvrir(PG_APPARENCE); compter("ouvrir-apparence", 1); }
static void grFermer(void) {
    for (int k = AP_PEAU + 1; k < AP_N; k++) { int i = lookPiece(&P.look, k); if (i >= 0 && !apLibre(i)) memcpy(P.look.piece[k], GR.avant.piece[k], sizeof P.look.piece[k]); }
    if (memcmp(&P.look, &GR.avant, sizeof P.look)) { P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder(); }
    pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_APPARENCE);
}
/* les modèles tout prêts (trois filles, trois garçons ; steve, 2026-12-22) : une apparence complète d'un coup ; -1 : ma tenue */
static int grModeleDe(const Look *l) {
    Look a = *l, b; a.taille = 0; char x[600], y[600]; lookTexte(&a, x, sizeof x);
    for (int i = 0; i < apModeles(); i++) { lookLire(&b, apModele(i, "look")); b.taille = 0; lookTexte(&b, y, sizeof y); if (!strcmp(x, y)) return i; }
    return -1;
}
static void grModele(int sens) {
    int n = apModeles(), i = grModeleDe(&P.look), t = P.look.taille; if (!n) return;
    if (i < 0) GR.moi = P.look;                       /* ma tenue : on la retrouve en refaisant le tour */
    i += sens; if (i < -1) i = n - 1;
    if (i >= n) i = -1;
    if (i < 0) P.look = GR.moi; else { lookLire(&P.look, apModele(i, "look")); P.look.taille = t; }      /* (la taille reste la mienne) */
}
static void grPiece(int k, int sens) {
    int l[AP_MAXP + 1], n = apChoix(k, l), cur = lookPiece(&P.look, k), pos = 0; if (!n) return;
    for (int i = 0; i < n; i++) if (l[i] == cur) pos = i;
    pos = (pos + sens + n) % n;
    snprintf(P.look.piece[k], sizeof P.look.piece[k], "%s", l[pos] < 0 ? "-" : APP[l[pos]].id);
}
static void grCouleur(int k, int sens) {
    unsigned c = lookCoul(&P.look, k); int pos = -1, n = APNC[k]; if (!n) return;
    for (int i = 0; i < n; i++) if (APC[k][i] == c) pos = i;
    pos = pos < 0 ? (sens > 0 ? 0 : n - 1) : (pos + sens + n) % n;
    P.look.coul[k] = APC[k][pos];
}
static void grHasard(void) {
    for (int k = AP_PEAU + 1; k < AP_N; k++) {
        int l[AP_MAXP + 1], n = apChoix(k, l), m = 0;
        for (int i = 0; i < n; i++) if (apLibre(l[i])) l[m++] = l[i];
        if (m) { int i = l[rand() % m]; snprintf(P.look.piece[k], sizeof P.look.piece[k], "%s", i < 0 ? "-" : APP[i].id); }
        if (APNC[k]) P.look.coul[k] = k == AP_BARBE ? 0 : APC[k][rand() % APNC[k]];      /* (la barbe : la couleur des cheveux) */
    }
}
/* le prix du jour (la remise du calendrier compte aussi, comme dans les boutiques) */
static int grPrix(int i) { int p = APP[i].prix, r = calRemise(); if (p > 0 && r > 0) { p = p * (100 - r) / 100; if (p < 1) p = 1; } return p; }
/* comment l'avoir : « 600 pièces », « médaille Cordon bleu », « machine à coudre » */
static void grCommentAvoir(int i, char *b, size_t n) {
    size_t o = 0; b[0] = 0;
    if (apEnVente(i)) o += (size_t)snprintf(b + o, n - o, "%d pièces (A : l'acheter)", grPrix(i));
    else if (APP[i].prix > 0) { char q[80]; apSaisonDates(APP[i].saison, q, sizeof q); size_t l = strlen(q); if (l) q[l - 1] = 0;      /* une tenue de saison (tenues.h), hors de ses dates */
        o += (size_t)snprintf(b + o, n - o, "tenue de saison (%s)%s%s", SAISON[APP[i].saison].nom, q[0] ? ", e" : ", pas en vente en ce moment", q[0] ? q + 1 : ""); }
    succesCharger(); recettesCharger();
    for (int s = 0; s < nsu && o < n; s++) if (!strcmp(SU[s].id, APP[i].succes) || (SU[s].tenue[0] && apTenueTrouver(SU[s].tenue) == i)) {
        o += (size_t)snprintf(b + o, n - o, "%smédaille « %s »", o ? ", ou la " : "la ", SU[s].nom); break; }
    for (int r = 0; r < NREC && o < n; r++) if (REC[r].tenue[0] && apTenueTrouver(REC[r].tenue) == i) {
        o += (size_t)snprintf(b + o, n - o, "%sla coudre (machine à coudre, Couture niveau %d)", o ? ", ou " : "", REC[r].niveau); break; }
    if (!o) snprintf(b, n, "pas encore disponible");
}
static void grAcheter(int i) {
    char d[48]; snprintf(d, sizeof d, "tenue:%s", APP[i].id);
    if (!apEnVente(i)) { char c[200]; grCommentAvoir(i, c, sizeof c); snprintf(MN.msg, sizeof MN.msg, "%s : %s.", APP[i].nom, c); MN.msgT = 3; return; }
    int prix = grPrix(i);
    if (P.argent < prix) { snprintf(MN.msg, sizeof MN.msg, "Il faut %d pièces pour %s.", prix, APP[i].nom); MN.msgT = 2.5f; return; }
    P.argent -= prix; poserDrap(d); GR.avant = P.look;
    snprintf(MN.msg, sizeof MN.msg, "%s rejoint ta garde-robe !", APP[i].nom); MN.msgT = 2.5f;
    P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder();
}
static void grPageMaj(int retour) {
    if (retour) { grFermer(); return; }
    if (IN.y) GR.dos ^= 1;
    if (IN.tap) { e2Toile(); if (touche(SXv(PAN_X), SYv(PAN_Y), (W - PAN_X - 40) * K2, (DH - PAN_Y - 200 - panBas()) * K2)) { GR.dos ^= 1; return; } }   /* au doigt : toucher le héros le retourne */
    int s = MN.sel, sens = IN.droite ? 1 : IN.gauche ? -1 : 0;
    if (s == GR_MODELE) { if (IN.a || sens) grModele(sens ? sens : 1); return; }
    if (s == GR_HASARD) { if (IN.a || sens) grHasard(); return; }
    if (s == GR_FINI) { if (IN.a) grFermer(); return; }
    if (s == GR_TAILLE) {
        if (IN.a) sens = 1;
        if (!sens) return;
        int t = lookTaillePct(&P.look) + sens * 5;
        if (t > AP_TAILLE_MAX) t = AP_TAILLE_MIN; else if (t < AP_TAILLE_MIN) t = AP_TAILLE_MAX;
        P.look.taille = t == 100 ? 0 : t; return;
    }
    int coul, k = grPartie(s, &coul);
    if (IN.a && !coul) { int i = lookPiece(&P.look, k); if (i >= 0 && !apLibre(i)) { grAcheter(i); return; } }
    if (IN.a) sens = 1;
    if (!sens) return;
    if (coul) grCouleur(k, sens); else grPiece(k, sens);
}

static const char *grCoulNom(int k) {
    static const char *N[AP_N] = {"Couleur de peau", "Couleur de la bouche", "Couleur des yeux", "Couleur du nez", "Couleur des joues", "Couleur des cheveux", "Couleur de la barbe", "Couleur du haut", "Couleur du bas", "Couleur des chaussures", "Couleur du chapeau", "Couleur de l'accessoire"};
    return N[k];
}
/* un personnage en 3D dans le panneau de droite (x, y, w, h : sur la toile) */
static void grApercuDe(const PersoM *m, float angle, float x, float y, float w, float h) {
    fin2D();                                           /* ce qui est déjà dessiné en 2D passe d'abord */
    int vx = (int)SXv(x), vy = (int)SYv(y), vw = (int)(w * K2), vh = (int)(h * K2);
    if (vw < 8 || vh < 8) return;
    glViewport(vx, ECR_H - vy - vh, vw, vh);
    glEnable(GL_SCISSOR_TEST); glScissor(vx, ECR_H - vy - vh, vw, vh); glClear(GL_DEPTH_BUFFER_BIT);
    Ambiance a = C.amb; a.nuit = 0; a.brumeProche = 50; a.brumeLoin = 100;
    a.soleil = v3(.4f, .8f, .6f); a.soleilC = v3(1, .97f, .9f); a.ciel = v3(.75f, .82f, .9f); a.sol = v3(.55f, .5f, .45f);
    V3 cible = v3(0, .78f, 0), oeil = v3(0, 1.2f, 3.35f);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(34 * PI / 180, (float)vw / vh, 0.1f, 50), oeil, &a);
    if (m) dessinerPersoM(m, v3(0, 0, 0), angle, 0, TEMPS);
    glDisable(GL_SCISSOR_TEST); glViewport(0, 0, ECR_L, ECR_H);
}
static void grApercu(float x, float y, float w, float h) { joueurMaillage(); grApercuDe(&JOUEUR, sinf(TEMPS * .6f) * .7f + (GR.dos ? PI : 0), x, y, w, h); }
static void grPageDessiner(void) {
    apCharger();
    cadre("Mon apparence");
    int n = grLignes(); char b[160];
    for (int r = 0; r < LIGNES_VUES && MN.premier + r < n; r++) {
        int s = MN.premier + r, sel = s == MN.sel;
        if (s == GR_MODELE) { int m = grModeleDe(&P.look); snprintf(b, sizeof b, "%s%s%s", sel ? "< " : "", m < 0 ? "Ma tenue" : apModele(m, "nom"), sel ? " >" : ""); ligneListe(r, sel, "Modèle", b); continue; }
        if (s == GR_HASARD) { ligneListe(r, sel, "Au hasard", "A"); continue; }
        if (s == GR_FINI) { ligneListe(r, sel, "Terminé", ""); continue; }
        if (s == GR_TAILLE) { snprintf(b, sizeof b, "%s%d %%%s", sel ? "< " : "", lookTaillePct(&P.look), sel ? " >" : ""); ligneListe(r, sel, "Taille", b); continue; }
        int coul, k = grPartie(s, &coul);
        if (coul) {
            ligneListe(r, sel, grCoulNom(k), "");
            float x, y, w, h; ligneRect(r, &x, &y, &w, &h); unsigned c = lookCoul(&P.look, k);
            fillCircle(x + w - 46, y + h / 2, 21, HEX(0x8a5a2b)); fillCircle(x + w - 46, y + h / 2, 18, HEX(c & 0xffffff));
            if (sel) { text("<", x + w - 86, y + h / 2, 26, DOUX, 1, 0, INK); text(">", x + w - 8, y + h / 2, 26, DOUX, 1, 0, INK); }
        } else {
            int i = lookPiece(&P.look, k);
            snprintf(b, sizeof b, "%s%s%s%s", sel ? "< " : "", i < 0 ? "Aucun" : APP[i].nom, i >= 0 && !apLibre(i) ? " (fermé)" : "", sel ? " >" : "");
            ligneListe(r, sel, AP_NOM[k], b);
        }
    }
    defilement(n);
    /* à droite : le héros, puis ce que la ligne choisie veut dire */
    e2Toile();
    float px = PAN_X + 16, py = PAN_Y + 16, pw = W - PAN_X - 40 - 32, ph = DH - PAN_Y - 44 - 32 - 120 - panBas();
    grApercu(px, py, pw, ph);
    float ty = py + ph + 22;
    int coul = 0, k = MN.sel > GR_MODELE && MN.sel < GR_TAILLE ? grPartie(MN.sel, &coul) : -1;
    if (k >= 0 && !coul) {
        int i = lookPiece(&P.look, k);
        text(i < 0 ? "Aucun" : APP[i].nom, px + 10, ty, 26, INK, 0, 0, INK);
        if (i >= 0 && !apLibre(i)) { char c[200]; grCommentAvoir(i, c, sizeof c); snprintf(b, sizeof b, "Fermé : %s.", c); wrapText(b, px + 10, ty + 34, pw - 20, 18, HEX(0xc0504a), 24, -1, 1); }
        else { int l[AP_MAXP + 1], nc = apChoix(k, l), pos = 0, libres = 0; for (int q = 0; q < nc; q++) { if (l[q] == i) pos = q; libres += apLibre(l[q]); }
               snprintf(b, sizeof b, "%d / %d  ·  %d dans ta garde-robe", pos + 1, nc, libres); text(b, px + 10, ty + 40, 18, DOUX, 0, 0, INK); }
    } else if (k >= 0) {
        int nc = APNC[k], pos = 0; unsigned c = lookCoul(&P.look, k); for (int q = 0; q < nc; q++) if (APC[k][q] == c) pos = q + 1;
        text(grCoulNom(k), px + 10, ty, 26, INK, 0, 0, INK);
        for (int q = 0; q < nc && q < 12; q++) { float cx = px + 26 + q * 40; fillCircle(cx, ty + 50, q + 1 == pos ? 17 : 14, HEX(q + 1 == pos ? 0x2b2236 : 0xd9d0dc)); fillCircle(cx, ty + 50, 12, HEX(APC[k][q] & 0xffffff)); }
    } else wrapText(MN.sel == GR_MODELE ? "Un personnage tout prêt, de la coiffure aux chaussures. Tu peux ensuite changer chaque pièce et chaque couleur." : MN.sel == GR_TAILLE ? "La taille du héros : plus petit pour un enfant, plus grand pour un adulte. 100 % : la taille normale." : MN.sel == GR_HASARD ? "Une tenue tirée au sort parmi celles de ta garde-robe." : "Les autres joueurs te voient avec cette tenue. Les médailles, la machine à coudre et les pièces ouvrent de nouvelles tenues.",
                    px + 10, ty, pw - 20, 19, DOUX, 26, -1, 1);
    aide("Gauche, droite : changer    A : suivant (ou acheter)    Y : de dos    B : retour");
}
