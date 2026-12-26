/* menus2d.h — les menus en jeu dessinés comme Animone 2D (menus.h, combat.h et ui.h d'Animone 2D), sur la toile 2D
   de ecran2d.h (1280 x 720, plus large sur un écran plus large), avec le thème et l'habillage en pixel art d'Animone 2D.
   - le menu (pensé pour le pouce) : une barre de 5 gros boutons en bas (Équipe, Sac, Carte, Carnet, Plus) et un tiroir
     à onglets (Village, Collection, Système) qu'ouvre « Plus » ; à gauche, la carte du joueur ;
   - les pages (menus.h, vie.h, vivant.h…) : un voile clair, le titre dans un ruban, les lignes en cartes de liste à gauche,
     les détails dans un panneau à droite (cadre, ligneListe, defilement, aide, barre, pastillesTypes, ficheDessiner) ;
   - l'équipe, la fiche (monDetail d'Animone 2D), l'Animopédia (5 colonnes), les badges, le carnet de quêtes.
   La logique des pages reste dans menus.h ; les pages écrites en coordonnées de l'écran (ECH) se placent d'après
   listeZone, calculée ici depuis la toile. Inclus après ecran2d.h et options3d.h. */
#pragma once

/* ---------------------------------------------------------------- toile <-> écran */
#define TXv(px) (((px) - X2) / K2)            /* un point de l'écran vers la toile */
#define TYv(py) (((py) - Y2) / K2)
#define SXv(x) (X2 + (x) * K2)                /* un point de la toile vers l'écran */
#define SYv(y) (Y2 + (y) * K2)
#define LST_X 40.f                            /* les lignes des listes, sur la toile */
#define LST_Y 104.f
#define LST_W 556.f
#define LST_PAS 82.f
#define LST_H 74.f
#define PAN_X 628.f                           /* le panneau des détails, à droite */
#define PAN_Y 84.f

static void listeZone(float *x, float *y, float *w, float *h) { e2Toile(); *x = SXv(LST_X); *y = SYv(LST_Y); *w = LST_W * K2; *h = LST_PAS * K2 - 6 * ECH; }
static float dxEcart(void) { e2Toile(); return (PAN_X + 30 - LST_X - LST_W) * K2; }
static int lignesVues(void) { return 7; }
/* le bouton Retour (au doigt) : en haut à gauche */
static void retourZone(float *x, float *y, float *w, float *h) {
    e2Toile();
    *x = SXv(40); *y = SYv(18); *w = 170 * K2; *h = 56 * K2;
}
/* au doigt : la place des boutons de tactile.h, en bas du panneau de droite */
static float panBas(void) { return touchMode ? 76 : 0; }
static float guideBas(void) { e2Toile(); return SYv(DH - 64 - panBas()); }
/* une ligne k des listes, sur la toile */
static void ligneRect(int k, float *x, float *y, float *w, float *h) { *x = LST_X; *y = LST_Y + k * LST_PAS; *w = LST_W; *h = LST_H; }

/* ---------------------------------------------------------------- les pièces communes des pages */
static int cadrePlein;                        /* 1 : pas de panneau à droite (la page prend toute la largeur) */
/* la couleur du store d'une page (theme.json → menu) */
static Col pageCoul(void) {
    int c = 4;
    switch (MN.page) {
    case PG_EQUIPE: case PG_FICHE: case PG_RESERVE: case PG_EVENEMENT: c = 0; break; case PG_SAC: case PG_BOUTIQUE: case PG_MARCHE: case PG_SAISON: case PG_MAISON: c = 1; break;
    case PG_DEX: case PG_APERCU: case PG_COLLEC: case PG_MUSEE: c = 2; break; case PG_ATELIER: case PG_GRAINES: case PG_FERME: case PG_TRANSPORT: case PG_COMMANDES: case PG_BADGES: c = 3; break;
    case PG_APPARENCE: case PG_TENUES: case PG_CADEAU: c = 6; break; case PG_OPTIONS: case PG_QUALITE: case PG_TOUCHES: case PG_NAS: case PG_GUIDE: c = 5; break; }
    return THEME.menu[c];
}
/* ses pièces, en haut à droite */
static void bourse(void) {
    char b[48]; snprintf(b, sizeof b, "%d", P.argent); float w = textW(b, 21) + 62;
    if (THEME.pixel) { snprintf(b, sizeof b, "%d pièces", P.argent); w = textW(b, 19) + 23; pastille(b, W - 44 - w / 2, 46, 19, SUN); return; }
    panelCol(W - 40 - w, 28, w, 38, 19, SHADE(SUN, .3f)); drawUI(UI_PIECE, W - 40 - w + 20, 46, 46); text(b, W - 56, 47, 21, INK, 2, 0, INK);
}
static void cadre(const char *titre) {
    e2Toile();
    fondPage(pageCoul());
    if (!cadrePlein) panel(PAN_X, PAN_Y, W - PAN_X - 40, DH - PAN_Y - 44, 22);
    cadrePlein = 0;
    enTete(titre, 46);
    if (touchMode) button("Retour", 40, 18, 170, 56, 0, GRIS);
    if (ETAT != E_TITRE) bourse();
}
/* le fond d'une ligne de liste (en coordonnées de l'écran : pour les pages de vie.h…) */
static void ligneFond(float x, float y, float w, float h, int sel) { e2Toile(); carteListe(TXv(x), TYv(y), w / K2, h / K2, 18, sel, sel ? CLAIR : CREAM); }
/* l'image de la prochaine ligne : ligneIco(« ui:… » ou l'id d'un objet), ligneEsp(un Animone). Sans rien demander, une ligne qui
   porte le nom d'un objet (« 4 x Planche ») montre son icône (objetDuTexte, icones.h). */
static char LI_ICO[44]; static int LI_ESP = -1;
static void ligneIco(const char *id) { snprintf(LI_ICO, sizeof LI_ICO, "%s", id ? id : ""); }
static void ligneEsp(int esp) { LI_ESP = esp; }
static void ligneListe(int k, int sel, const char *g, const char *d) {
    float x, y, w, h, dec = 26; ligneRect(k, &x, &y, &w, &h);
    carteListe(x, y, w, h, 18, sel, sel ? CLAIR : CREAM);
    const char *id = LI_ICO[0] ? LI_ICO : LI_ESP >= 0 ? NULL : objetDuTexte(g);
    if (LI_ESP >= 0) { drawEsp(LI_ESP, x + 50, y + h - 3, 72, 0, 1, HEX(0xffffff)); dec = 96; }
    else if (id && !strncmp(id, "ui:", 3)) { uiNom(id + 3, x + 50, y + h / 2, 62); dec = 90; }
    else if (id) { objIco(id, x + 50, y + h / 2, sel ? 72 : 66, 1); dec = 94; }
    LI_ICO[0] = 0; LI_ESP = -1;
    float tg = 24; while (tg > 15 && textW(g, tg) > w - dec - 34 - (d && d[0] ? textW(d, 19) : 0)) tg -= 1;
    text(g, x + dec, y + h / 2, tg, INK, 0, 0, INK);
    if (d && d[0]) text(d, x + w - 20, y + h / 2, 19, DOUX2, 2, 0, INK);
}
/* un objet en grand, en haut du panneau de droite (x, y, w : sur la toile) : son icône sur un rond de couleur, son nom, ce qu'il est,
   sa description ; renvoie la hauteur où continuer */
static const char *objetGenre(const char *id) {
    const char *t = jstr(objetDe(id), "type", !strcmp(id, "bulle") ? "capture" : "");
    static const char *G[][2] = {{"soin", "Soin"}, {"rappel", "Soin"}, {"friandise", "Friandise"}, {"bonbon", "Bonbon"}, {"capture", "Bulle"}, {"graine", "Graine"}, {"ingredient", "Ingrédient"},
        {"plat", "Plat cuisiné"}, {"meuble", "Meuble"}, {"collection", "Trésor de collection"}, {"faune", "Petite faune"}, {"tenu", "Objet à tenir"}, {"evolution", "Évolution"}, {"repousse", "Répulsif"}};
    for (size_t i = 0; i < sizeof G / sizeof G[0]; i++) if (!strcmp(G[i][0], t)) return G[i][1];
    return "Objet";
}
static void icoTout(const char *id, float cx, float cy, float t, float alpha) { if (!strncmp(id, "ui:", 3)) uiNom(id + 3, cx, cy, t); else objIco(id, cx, cy, t, alpha); }
static float objetPanneauPlus(const char *id, float x, float y, float w, const char *nom, const char *sous, const char *d) {
    float cx = x + w / 2; Col c = !strcmp(objetGenre(id), "Bulle") ? SKY : !strcmp(objetGenre(id), "Soin") ? PINK : !strcmp(objetGenre(id), "Meuble") ? SUN : MINT;
    fillCircle(cx, y + 84, 88, WITHA(c, .28f)); fillCircle(cx, y + 84, 70, WITHA(SHADE(c, .5f), .55f));
    fillCircle(cx, y + 150, 34, RGBA(70, 36, 18, .06f));
    icoTout(id, cx, y + 82 + 3 * sinf(gTime * 2.2f), 158, 1);
    if (!nom) nom = !strcmp(id, "bulle") ? "Bulle" : objetNom(id); float tn = 32; while (tn > 20 && textW(nom, tn) > w - 30) tn -= 1;
    text(nom, cx, y + 196, tn, INK, 1, 0, INK);
    pastille(sous && sous[0] ? sous : objetGenre(id), cx, y + 236, 17, SHADE(c, .35f));
    if (!d) d = !strcmp(id, "bulle") ? "Les Bulles se lancent pendant un combat pour attraper un Animone sauvage." : jstr(objetDe(id), "description", "");
    int n = wrapText(d, x + 24, y + 282, w - 48, 21, DOUX2, 27, -1, 1);
    return y + 282 + n * 27 + 8;
}
static float objetPanneau(const char *id, float x, float y, float w, const char *sous) { return objetPanneauPlus(id, x, y, w, NULL, sous, NULL); }
static float pageObjet(const char *id, const char *nom, const char *sous, const char *desc) { e2Toile(); return SYv(objetPanneauPlus(id, PAN_X, PAN_Y + 12, W - PAN_X - 40, nom, sous, desc)); }
/* ce qu'il faut : une case par ingrédient, avec ce qu'on a (vert : assez, rouge : il en manque) */
static float pageBesoins(const char *titre, float y, int n, const char *const *ids, const int *q) {
    e2Toile(); float yy = TYv(y), x0 = PAN_X, w = W - PAN_X - 40, c = 118, x = x0 + (w - n * c + 14) / 2; char b[48];
    if (titre) { text(titre, x0 + w / 2, yy + 10, 19, DOUX2, 1, 0, INK); yy += 32; }
    for (int i = 0; i < n; i++, x += c) { int a = sacCompte(ids[i]), ok = a >= q[i];
        carteListe(x, yy, c - 14, 92, 18, 0, ok ? SHADE(MINT, .6f) : SHADE(PINK, .65f)); objIco(ids[i], x + (c - 14) / 2, yy + 42, 78, ok ? 1 : .55f);
        snprintf(b, sizeof b, "%d / %d", a, q[i]); pastille(b, x + (c - 14) / 2, yy + 92, 17, ok ? MINT : HEX(0xffb3a8));
        const char *nom = nomObjet(ids[i]); float t = 14; while (t > 10 && textW(nom, t) > c - 4) t -= .5f; text(nom, x + (c - 14) / 2, yy + 120, t, DOUX2, 1, 0, INK); }
    return SYv(yy + 140);
}
static float pageLigneIco(const char *id, const char *t, float y, unsigned coul) {
    e2Toile(); float yy = TYv(y); if (id && id[0]) icoTout(id, PAN_X + 54, yy + 14, 46, 1);
    int n = wrapText(t, PAN_X + 86, yy + 14, W - PAN_X - 40 - 116, 21, HEX(coul), 26, -1, 1); return SYv(yy + 18 + n * 26 + 10);
}
/* la marmite des mélanges (outils.h) : quatre places */
static void marmiteDessiner(void) {
    e2Toile(); float x0 = PAN_X, w = W - PAN_X - 40, cx = x0 + w / 2; char b[32];
    uiNom("cuisine", cx, 176 + 3 * sinf(gTime * 2), 150);
    text("Dans la marmite", cx, 280, 28, INK, 1, 0, INK);
    for (int g = 0; g < 4; g++) { float x = cx - 4 * 66 + g * 132 + 7, y = 312; int on = g < MX.n;
        if (!on) { fillRRect(x, y, 118, 118, 22, WITHA(DOUX, .10f)); couture(x + 6, y + 6, 106, 106, 16, WITHA(DOUX, .35f)); text("+", x + 59, y + 57, 40, SHADE(DOUX, .4f), 1, 0, INK); continue; }
        carteListe(x, y, 118, 118, 22, 0, SHADE(SUN, .5f)); objIco(MX.ing[g], x + 59, y + 52, 92, 1);
        snprintf(b, sizeof b, "%.28s", nomObjet(MX.ing[g])); float t = 16; while (t > 10 && textW(b, t) > 108) t -= .5f; text(b, x + 59, y + 103, t, INK, 1, 0, INK); }
}
/* une collection : tous ses trésors, une silhouette pour ceux qu'on n'a pas encore trouvés */
static void collecDessiner(int c) {
    e2Toile(); float x0 = PAN_X + 28, w = W - PAN_X - 40 - 56; int nt = 0, n = 0, tot, vus = collCatCompte(c, &tot); char b[64];
    for (int i = 0; i < NCITEM; i++) nt += CITEM[i].cat == c;
    text(CCAT[c].nom, x0, PAN_Y + 34, 28, INK, 0, 0, INK); snprintf(b, sizeof b, "%d / %d", vus, tot); pastille(b, x0 + w - 40, PAN_Y + 34, 19, SUN);
    int cols = nt > 20 ? 6 : 5, rangs = (nt + cols - 1) / cols; float pas = w / cols, ph = fminf(pas + 22, (DH - 44 - 100 - PAN_Y - 62) / (float)(rangs ? rangs : 1)), t = fminf(pas - 14, ph - 30);
    for (int i = 0; i < NCITEM; i++) if (CITEM[i].cat == c) {
        int connu = collConnu(CITEM[i].id); float x = x0 + (n % cols) * pas + pas / 2, y = PAN_Y + 62 + (n / cols) * ph; n++;
        if (connu) carteListe(x - t / 2, y, t, t, 16, 0, SHADE(SUN, .7f)); else fillRRect(x - t / 2, y, t, t, 16, WITHA(DOUX, .12f));
        if (connu) objIco(CITEM[i].id, x, y + t / 2, t * .92f, 1); else { GLuint g = iconeObjetTex(CITEM[i].id); Tex2 q = {g, 1, 1}; texDessiner(q, 0, 0, 1, 1, x - t * .4f, y + t * .1f, t * .8f, t * .8f, .28f, HEX(0x3c2314)); }
        for (int e = 0; e < CITEM[i].rarete; e++) starShape(x - (CITEM[i].rarete - 1) * 6 + e * 12, y + t - 4, 7, connu ? HEX(0xf0a830) : SHADE(DOUX, .4f));
        snprintf(b, sizeof b, "%s", connu ? objetNom(CITEM[i].id) : "???"); float tt = 14; while (tt > 9 && textW(b, tt) > pas - 4) tt -= .5f; text(b, x, y + t + 13, tt, connu ? INK : DOUX, 1, 0, INK);
    }
    wrapText(CCAT[c].desc, x0, DH - 44 - 66 - panBas() * .6f, w, 18, DOUX2, 23, -1, 1);
}
/* une liste plus longue que l'écran : la barre de défilement (comme le carnet d'Animone 2D) */
static void defilement(int n) {
    int vues = lignesVues(); if (n <= vues) return;
    float hh = vues * LST_PAS - 8, bh = hh * vues / n, by = LST_Y + (hh - bh) * MN.premier / (float)(n - vues), x = LST_X + LST_W + 8;
    panelCol(x, LST_Y, 12, hh, 6, GRIS); panelCol(x, by, 12, bh, 6, SUN);
}
static void aide(const char *t) { if (touchMode) return; e2Toile(); text(t, W / 2.f, DH - 18, 16, DOUX2, 1, 0, INK); }
static void barre(float x, float y, float w, float h, float f, unsigned c) { e2Toile(); barreUI(TXv(x), TYv(y), w / K2, h / K2, f, HEX(c)); }
static void pastillesTypes(Espece *e, float x, float y) {
    e2Toile();
    for (int i = 0; i < e->ntypes; i++) { int t = typeIdx(e->types[i]); if (t >= 0) typeBadge(t, TXv(x) + i * 130, TYv(y), 120); }
}
/* la fiche d'un Animone (monDetail d'Animone 2D), sur la toile */
static int monDetailNu;                       /* 1 : sans son panneau (déjà dans celui de la page) */
static void monDetail(const Mon *m, float x, float y, float w, float h) {
    if (!monDetailNu) panel(x, y, w, h, 22);
    monDetailNu = 0;
    Espece *e = &ESP[m->esp]; char b[160];
    if (m->brillant || m->teinte) fillCircle(x + 120, y + 116, 92, m->teinte ? WITHA(HEX((unsigned)m->teinte), 0.35f) : HEXA(0xffe3a0, 0.6f));
    drawEsp(m->esp, x + 120, y + 210, 190, 0, 1, HEX(0xffffff));
    float tn = 38; while (tn > 24 && textW(m->surnom, tn) > w - 420) tn -= 2;
    text(m->surnom, x + 230, y + 46, tn, INK, 0, 0, INK);
    if (strcmp(m->surnom, e->nom)) snprintf(b, sizeof b, "%s, niveau %d", e->nom, m->niv); else snprintf(b, sizeof b, "Niveau %d", m->niv);
    text(b, x + 230, y + 88, 26, DOUX, 0, 0, INK);
    { int n = coeurs(m); float hx = x + w - 34;     /* l'amitié : 5 cœurs */
      for (int i = 4; i >= 0; i--, hx -= 30) heartShape(hx, y + 84, 11, i < n ? HEX(0xff6f9f) : GRIS);
      if (m->ami >= 255) text("Inséparables !", x + w - 30, y + 116, 18, HEX(0xd94f86), 2, 0, INK); }
    for (int i = 0; i < e->ntypes; i++) typeBadge(typeIdx(e->types[i]), x + 230 + i * 130, y + 112, 120);
    if (varianteDeNum(m->variante)) { snprintf(b, sizeof b, "Variante %s", varianteDeNum(m->variante)->nom); pastille(b, x + 120, y + 226, 16, HEX(0x7a5cc8)); }
    if (m->brillant) pastille("Brillant", x + 64, y + 30, 16, SUN);
    else if (m->teinte) pastille(m->lignee[0] ? m->lignee : "Couleur rare", x + 80, y + 30, 16, HEX((unsigned)m->teinte));
    snprintf(b, sizeof b, "PV %d / %d", m->pv < 0 ? 0 : m->pv, m->pvmax); text(b, x + 230, y + 166, 24, INK, 0, 0, INK);
    if (m->tenu[0]) { snprintf(b, sizeof b, "Tient : %s", objetNom(m->tenu)); float bt = textW(b, 19); text(b, x + w - 30, y + 46, 19, DOUX2, 2, 0, INK); objIco(m->tenu, x + w - 54 - bt, y + 44, 48, 1); }
    if (m->etat > 0 && m->etat < 7) {
        float bw = textW(ETATS_NOM[m->etat], 20) + 28;
        panelCol(x + w - bw - 30, y + 150, bw, 32, 12, HEX(ETATS_COUL[m->etat]));
        text(ETATS_NOM[m->etat], x + w - bw / 2 - 30, y + 166, 20, INK, 1, 0, INK);
    }
    hpBar(x + 230, y + 184, w - 270, 14, m->pvmax ? (float)m->pv / m->pvmax : 0);
    float sy = y + 232;
    const char *lab[3] = {"Attaque", "Défense", "Vitesse"}; int val[3] = {m->atq, m->def, m->vit};
    for (int i = 0; i < 3; i++) { float cx = x + 30 + i * (w - 60) / 3.f; snprintf(b, sizeof b, "%s %d", lab[i], val[i]); text(b, cx, sy, 24, INK, 0, 0, INK); }
    int x0 = xpPourNiveau(m->niv), x1 = xpPourNiveau(m->niv + 1);
    float fx = m->niv >= 100 ? 1 : x1 > x0 ? (float)(m->xp - x0) / (float)(x1 - x0) : 1;
    text("Expérience", x + 30, sy + 40, 22, DOUX, 0, 0, INK);
    barreUI(x + 162, sy + 34, w - 204, 10, fx, SKY);
    for (int i = 0; i < m->natt; i++) {
        Attaque *a = &ATT[m->att[i]]; int t = typeIdx(a->type);
        float bx = x + 30 + (i % 2) * (w - 50) / 2.f, by = sy + 70 + (i / 2) * 62, bw = (w - 70) / 2.f;
        carteListe(bx, by, bw, 50, 14, 0, SHADE(typeCol(t), 0.45f));
        text(a->nom, bx + 16, by + 25, 23, INK, 0, 0, INK);
        if (a->puissance > 0) { snprintf(b, sizeof b, "%d", a->puissance); text(b, bx + bw - 14, by + 25, 22, INK, 2, 0, INK); }
    }
    if (h > 470) {
        if (e->talent) { snprintf(b, sizeof b, "Talent %s : %s", TALENTS[e->talent].nom, TALENTS[e->talent].desc);
                         wrapText(b, x + 30, sy + 216, w - 60, 21, FOCUS, 26, -1, 1); }
        else wrapText(e->desc, x + 30, sy + 216, w - 60, 22, DOUX2, 28, -1, 1);
    }
}
/* l'ancienne fiche (en coordonnées de l'écran) : pour les pages qui l'appellent encore */
static void ficheDessiner(Mon *m, float x, float y, float w) { (void)x; (void)y; (void)w; e2Toile(); monDetailNu = 1; monDetail(m, PAN_X, PAN_Y + 6, W - PAN_X - 40, DH - PAN_Y - 56 - panBas()); }
/* le petit message du menu (MN.msg), en bas */
static void menuMessage(void) {
    if (MN.msgT <= 0) return;
    e2Toile(); float a = clampf(MN.msgT, 0, 1), w = textW(MN.msg, 22) + 50; GA = a;
    float y = touchMode ? DH - 180 : DH - 92;      /* au doigt : au-dessus des boutons de la page */
    panelCol((W - w) / 2, y, w, 46, 18, CREAM); text(MN.msg, W / 2.f, y + 23, 22, INK, 1, 0, INK); GA = 1;
}

/* ---------------------------------------------------------------- le menu : la barre, le tiroir, la carte du joueur */
static int menuZone, menuTiroir, menuOnglet, menuTSel, menuBSel, menuSelVu = -1;   /* zone 0 : la barre, 1 : le tiroir */
static void menuBarreRect(int i, float *x, float *y, float *w, float *h) {
    float gap = 18, tw = fminf(210, (W - 80 - 4 * gap) / 5.f), x0 = (W - (5 * tw + 4 * gap)) / 2;
    *x = x0 + i * (tw + gap); *y = DH - 118; *w = tw; *h = 98;
}
#define MT_W 640
#define MT_COL 3                              /* le tiroir : des tuiles, trois par rang */
static float menuTX(void) { return W - MT_W - 40; }
static void menuOngletRect(int t, float *x, float *y, float *w, float *h) { *w = (MT_W - 48 - 2 * 12) / 3.f; *x = menuTX() + 24 + t * (*w + 12); *y = 64; *h = 54; }
static void menuTItemRect(int k, float *x, float *y, float *w, float *h) { *w = (MT_W - 48 - (MT_COL - 1) * 18) / (float)MT_COL; *x = menuTX() + 24 + (k % MT_COL) * (*w + 18); *y = 142 + (k / MT_COL) * 128; *h = 108; }
static float menuTH(int n) { return 102 + ((n + MT_COL - 1) / MT_COL) * 128 + 22; }   /* la hauteur du tiroir : juste ce qu'il faut */
static void menuTiroirFermer(void) { menuTiroir = 0; menuZone = 0; }
static void menuRemettre(void) { menuTiroirFermer(); menuOnglet = 0; menuTSel = 0; menuBSel = 0; menuSelVu = 0; }
/* MN.sel (une ligne de menuListe, posée par une page qui revient au menu, ou par les essais) -> la barre ou le tiroir */
static void menuEtatDepuisSel(void) {
    int l[24], n = menuListe(l);
    if (MN.sel >= 0 && MN.sel < 4) { menuZone = 0; menuBSel = MN.sel; return; }
    if (MN.sel < 0 || MN.sel >= n) return;
    int k = MN.sel - 4;
    for (int t = 0; t < 3; t++) { int lt[8], nt = menuOngletListe(t, lt);
        if (k < nt) { menuTiroir = 1; menuZone = 1; menuOnglet = t; menuTSel = k; return; } k -= nt; }
}
static int menuSelDepuisEtat(void) {
    if (menuZone == 0) return menuBSel < 4 ? menuBSel : 99;          /* 99 : « Plus » */
    int k = 4; for (int t = 0; t < menuOnglet; t++) { int lt[8]; k += menuOngletListe(t, lt); }
    return k + menuTSel;
}
/* ce qui va avec chaque ligne : l'icône (persos/icones-ui-pxl.png), la couleur (theme.json → menu, comme Animone 2D) */
static int menuIco(int m) {
    switch (m) { case MN_EQUIPE: return UI_EQUIPE; case MN_SAC: return UI_SAC; case MN_DEX: return UI_PEDIA; case MN_CARNET: return UI_CARNET;
    case MN_CARTE: return UI_CARTE; case MN_MONTURE: return UI_MONTURE; case MN_QUIJOUE: return UI_JOUEURS; case MN_SAUVER: return UI_SAUVER;
    case MN_OPTIONS: return UI_OPTIONS; case MN_DECORER: return UI_DECORER; case MN_ALBUM: return UI_ALBUM; case MN_SUCCES: return UI_SUCCES;
    case MN_BADGES: return UI_BADGES; case MN_COLLEC: return UI_COLLECTIONS; case MN_COMPET: return UI_COMPETENCES; case MN_RECETTES: return UI_RECETTES; case MN_NATURE: return UI_NATURE; case MN_CARTES: return UI_CARTES; case MN_EVENEMENT: return UI_EVENEMENT;
    case MN_VIVANT: return UI_AVENTURES; case MN_DUO: return UI_DUO; case MN_APPARENCE: return UI_APPARENCE; case MN_PLUS: return UI_PLUS; default: return UI_QUETE; }
}
static Col menuCoul(int m) {
    int c = 7;
    switch (m) { case MN_EQUIPE: c = 0; break; case MN_SAC: c = 1; break; case MN_DEX: c = 2; break; case MN_CARNET: c = 3; break; case MN_CARTE: c = 4; break;
    case MN_MONTURE: c = 5; break; case MN_QUIJOUE: c = 4; break; case MN_SAUVER: c = 5; break; case MN_OPTIONS: c = 6; break; case MN_DECORER: c = 3; break;
    case MN_ALBUM: c = 2; break; case MN_SUCCES: c = 1; break; case MN_BADGES: c = 6; break; case MN_COLLEC: c = 2; break; case MN_COMPET: c = 3; break; case MN_RECETTES: c = 6; break;
    case MN_NATURE: c = 5; break; case MN_EVENEMENT: c = 0; break; case MN_CARTES: c = 1; break; case MN_VIVANT: c = 5; break; case MN_DUO: c = 2; break; case MN_APPARENCE: c = 4; break; }
    return THEME.menu[c & 7];
}
static void menuPrincipalMaj(void) {
    e2Toile(); e2Entrees();
    if (MN.sel != menuSelVu) menuEtatDepuisSel();
    int l[8], n = menuOngletListe(menuOnglet, l), pick = -1;
    if (menuTSel >= n) menuTSel = n - 1; if (menuTSel < 0) menuTSel = 0;
    if (!menuTiroir) menuZone = 0;
    if (menuBSel < 0 || menuBSel > 4) menuBSel = 0;
    /* la manette */
    if (menuTiroir && (DIN.lb || DIN.rb)) { menuOnglet = (menuOnglet + (DIN.rb ? 1 : 2)) % 3; menuTSel = 0; menuZone = 1; goto fin; }
    if (menuZone == 0) {
        if (DIN.left) menuBSel = (menuBSel + 4) % 5;
        if (DIN.right) menuBSel = (menuBSel + 1) % 5;
        if (DIN.up && menuTiroir) menuZone = 1;
        if (DIN.ok) pick = MENU_BARRE[menuBSel];
    } else {
        if (DIN.left && menuTSel % MT_COL > 0) menuTSel--;
        if (DIN.right && menuTSel % MT_COL < MT_COL - 1 && menuTSel + 1 < n) menuTSel++;
        if (DIN.up && menuTSel >= MT_COL) menuTSel -= MT_COL;
        if (DIN.down) { if (menuTSel + MT_COL < n) menuTSel += MT_COL; else if (menuTSel / MT_COL < (n - 1) / MT_COL) menuTSel = n - 1; else menuZone = 0; }
        if (DIN.ok && n) pick = l[menuTSel];
    }
    /* le doigt */
    int touche = 0; float x, y, w, h;
    for (int i = 0; i < 5; i++) { menuBarreRect(i, &x, &y, &w, &h); if (tapIn(x, y - 6, w, h + 6)) { menuBSel = i; menuZone = 0; pick = MENU_BARRE[i]; touche = 1; } }
    if (menuTiroir) {
        for (int t = 0; t < 3; t++) { menuOngletRect(t, &x, &y, &w, &h); if (tapIn(x, y, w, h)) { menuOnglet = t; menuTSel = 0; touche = 1; } }
        for (int k = 0; k < n; k++) { menuTItemRect(k, &x, &y, &w, &h); if (tapIn(x, y - 6, w, h + 6)) { menuTSel = k; menuZone = 1; pick = l[k]; touche = 1; } }
        if (tapIn(menuTX(), 40, MT_W, menuTH(n))) touche = 1;          /* dans le tiroir, à côté d'un bouton : rien */
    }
    if (pick == MN_PLUS) { if (menuTiroir) menuTiroirFermer(); else { menuTiroir = 1; menuZone = 1; menuTSel = 0; } goto fin; }
    if (pick >= 0) { MN.sel = menuSelDepuisEtat(); menuSelVu = MN.sel; menuChoisir(pick); return; }
    if (DIN.menu || (DIN.tap && !touche && !menuTiroir)) { menuTiroirFermer(); MN.page = PG_AUCUNE; return; }
    if (DIN.back || (DIN.tap && !touche)) { if (menuTiroir) menuTiroirFermer(); else { MN.page = PG_AUCUNE; return; } }
fin:
    MN.sel = menuSelDepuisEtat(); menuSelVu = MN.sel;
}
static const char *menuNom2(int m) {
    switch (m) {
    case MN_DEX: return "Animopédia"; case MN_MONTURE: return "Monture"; case MN_QUIJOUE: return "Qui joue ?";
    case MN_SAUVER: return "Sauvegarder"; case MN_OPTIONS: return "Options"; case MN_DECORER: return "Décorer"; case MN_ALBUM: return "Album photo";
    case MN_SUCCES: return "Succès"; case MN_BADGES: return "Badges"; case MN_COLLEC: return "Collections"; case MN_CARTES: return "Cartes";
    case MN_VIVANT: return "Aventures"; case MN_DUO: return duoMonOn ? "À deux (en cours)" : "Jouer à deux"; case MN_COMPET: return "Compétences";
    case MN_EVENEMENT: return evtAPrendre() ? "Événement !" : "Événement";
    default: return menuNom(m);
    }
}
/* une tuile du menu : la grande icône dépasse en haut, le nom dessous */
static void menuTuile(const char *nom, int ico, float x, float y, float w, float h, int f, Col c) {
    if (THEME.pixel) { buttonIco(nom, ico, x, y, w, h, f, c); return; }
    float pul = f ? .5f + .5f * sinf(gTime * 6) : 0, t = h * (f ? .92f : .82f), tn = 21;
    button("", x, y, w, h, f, c);
    while (tn > 14 && textW(nom, tn) > w - 16) tn -= 1;
    fillCircle(x + w / 2, y + h * .36f, h * .33f, RGBA(255, 255, 255, .38f));
    drawUI(ico, x + w / 2, y + h * .30f - (f ? 4 + pul * 4 : 0), t);
    texteRelief(nom, x + w / 2, y + h - 25 - (f ? 3 : 0), tn, 1);
}
static void menuPrincipalDessiner(void) {
    e2Toile();
    if (MN.sel != menuSelVu) menuEtatDepuisSel();
    /* le menu : un voile, la carte du joueur à gauche, la barre en bas, le tiroir (s'il est ouvert) à droite */
    gradRectH(0, 0, W, DH, RGBA(70, 36, 18, 0.12f), RGBA(70, 36, 18, 0.42f));
    int encours = 0; { int lq[64], nq = carnetListe(lq, 64); for (int i = 0; i < nq; i++) encours += queteEtat(lq[i]) == 1 || queteEtat(lq[i]) == 2; }
    char carnet[40]; snprintf(carnet, sizeof carnet, encours ? "Carnet (%d)" : "Carnet", encours);
    float x, y, w, h;
    if (menuTiroir) {
        int l[8], n = menuOngletListe(menuOnglet, l);
        static const char *ONGLETS[3] = {"Village", "Collection", "Système"};
        panel(menuTX(), 40, MT_W, menuTH(n), 26);
        for (int t = 0; t < 3; t++) {
            menuOngletRect(t, &x, &y, &w, &h); int f = t == menuOnglet;
            carteListe(x, y, w, h, 16, 0, f ? SHADE(PINK, 0.35f) : CREAM);
            text(ONGLETS[t], x + w / 2, y + h / 2, 24, f ? INK : DOUX2, 1, 0, INK);
        }
        if (!touchMode) text("L / R : changer d'onglet", menuTX() + MT_W - 26, 40 + menuTH(n) - 20, 15, DOUX2, 2, 0, INK);
        for (int k = 0; k < n; k++) {
            menuTItemRect(k, &x, &y, &w, &h);
            menuTuile(menuNom2(l[k]), menuIco(l[k]), x, y, w, h, menuZone == 1 && k == menuTSel && !touchMode, menuCoul(l[k]));
        }
    }
    for (int i = 0; i < 5; i++) {
        int m = MENU_BARRE[i]; menuBarreRect(i, &x, &y, &w, &h);
        int f = menuZone == 0 && i == menuBSel && !touchMode;
        if (m == MN_PLUS) menuTuile(menuTiroir ? "Moins" : "Plus", UI_PLUS, x, y, w, h, f, menuTiroir ? SHADE(PINK, 0.2f) : THEME.menu[7]);
        else menuTuile(m == MN_EQUIPE ? "Équipe" : m == MN_SAC ? "Sac" : m == MN_CARTE ? "Carte" : carnet, menuIco(m), x, y, w, h, f, menuCoul(m));
    }
    /* la carte du joueur : l'Animone en tête dans le médaillon, où il est, ce qu'il a */
    int champion = aDrap("champion");
    float cx = 40, cy = 60, cw = 420, ch = champion ? 268 : 226;
    panel(cx, cy, cw, ch, 26);
    fillCircle(cx + 76, cy + 92, 58, SHADE(SKY, 0.45f)); strokeCircle(cx + 76, cy + 92, 58, 3, INK);
    if (P.n) drawEsp(P.equipe[0].esp, cx + 76, cy + 146, 104, 0, 1, HEX(0xffffff));
    text(EN_LIGNE && EL.nom[0] ? EL.nom : "Toi", cx + 152, cy + 40, 30, INK, 0, 0, INK);
    pastille(C.nom, cx + 152 + (textW(C.nom, 19) + 23) / 2, cy + 78, 19, SHADE(MINT, 0.2f));
    struct { int ico; char s[48]; } L[3];
    int pris = 0; for (int i = 0; i < NESP; i++) pris += P.attrapes[i] != 0;
    float hj = heureJeu();
    snprintf(L[0].s, sizeof L[0].s, "%d pièces", P.argent); L[0].ico = UI_PIECE;
    snprintf(L[1].s, sizeof L[1].s, "%d / %d Animones", pris, NESP); L[1].ico = UI_PEDIA;
    snprintf(L[2].s, sizeof L[2].s, "%dh%02d, %d badge%s", (int)hj, (int)((hj - (int)hj) * 60), nbBadges(), nbBadges() > 1 ? "s" : ""); L[2].ico = estNuit() ? UI_LUNE : UI_SOLEIL;
    for (int i = 0; i < 3; i++) { float yy = cy + 116 + i * 34; drawUI(L[i].ico, cx + 168, yy, 30); text(L[i].s, cx + 192, yy + 1, 22, INK, 0, 0, INK); }
    if (champion) pastille(P.titre[0] ? P.titre : "Champion de la Ligue", cx + cw / 2, cy + ch - 30, 21, SUN);
}

/* ---------------------------------------------------------------- l'équipe (teamPickDraw d'Animone 2D) */
static void equipeDessiner(void) {
    cadrePlein = 1; cadre("Ton équipe");
    for (int i = 0; i < P.n && i < 6; i++) {
        Mon *m = &P.equipe[i]; float x, y, w, h; ligneRect(i, &x, &y, &w, &h); int f = i == MN.sel;
        carteListe(x, y, w, h, 18, f, CREAM);
        drawEsp(m->esp, x + 50, y + h - 4, 70, 0, m->pv > 0 ? 1 : 0.45f, HEX(0xffffff));
        text(m->surnom, x + 100, y + 25, 27, INK, 0, 0, INK);
        char b[64]; snprintf(b, sizeof b, "Nv %d", m->niv); text(b, x + w - 20, y + 25, 23, DOUX, 2, 0, INK);
        hpBar(x + 100, y + 48, 300, 13, m->pvmax ? (float)m->pv / m->pvmax : 0);
        snprintf(b, sizeof b, m->pv > 0 ? "%d/%d" : "K.O.", m->pv, m->pvmax); text(b, x + w - 20, y + 54, 21, m->pv > 0 ? INK : HEX(0xd9534f), 2, 0, INK);
        if (m->pv > 0 && m->etat > 0 && m->etat < 7) { panelCol(x + 412, y + 42, 60, 24, 10, HEX(ETATS_COUL[m->etat])); text(ETATS_NOM[m->etat], x + 442, y + 54, 13, INK, 1, 0, INK); }
        if (m->tenu[0]) objIco(m->tenu, x + 82, y + h - 16, 34, 1);
        if (i == 0) { fillRRect(x + 8, y + 6, 20, 20, 10, SUN); text("1", x + 18, y + 16, 16, INK, 1, 0, INK); }
    }
    if (!P.n) { text("Tu n'as pas encore d'Animone.", 320, 200, 26, INK, 1, 0, INK); return; }
    monDetail(&P.equipe[MN.sel < P.n ? MN.sel : 0], PAN_X + 10, LST_Y, W - PAN_X - 50, DH - 214);
    if (touchMode) return;               /* au doigt : tactile.h */
    button(padLab(ACT_OK, "Fiche"), W - 250, DH - 96, 200, 64, !touchMode, MINT);
    { char b[64]; snprintf(b, sizeof b, "Réserve (%d)", P.nres); button(padLab(ACT_Y, b), W - 480, DH - 96, 210, 64, 0, SUN); }
}
static void ficheCarnetBouton(float *x, float *y, float *w, float *h) { e2Toile(); *w = 240 * K2; *h = 56 * K2; *x = SXv(W - 110 - 240); *y = SYv(DH - 98); }
/* la fiche en grand, avec le carnet de vie (vivant.h) */
static void ficheGrandDessiner(void) {
    char titre[64]; snprintf(titre, sizeof titre, touchMode && P.n > 1 ? "%s  %d / %d" : "%s", ficheCarnet ? "Carnet de vie" : "Fiche", MN.fiche + 1, P.n);
    cadrePlein = 1; cadre(titre);
    if (P.n) { if (ficheCarnet) { panel(110, 96, W - 220, DH - 210, 22); carnetDessiner(&P.equipe[MN.fiche], SXv(140), SYv(120), (W - 280) * K2); }
               else monDetail(&P.equipe[MN.fiche], 110, 96, W - 220, DH - 210); }
    if (touchMode) return;               /* au doigt : les boutons de tactile.h */
    float bx, by, bw, bh; ficheCarnetBouton(&bx, &by, &bw, &bh);
    button(ficheCarnet ? "La fiche" : "Carnet de vie", TXv(bx), TYv(by), bw / K2, bh / K2, 0, SUN);
    char b[200]; snprintf(b, sizeof b, "%d / %d", MN.fiche + 1, P.n); text(b, 140, DH - 80, 22, DOUX, 0, 0, INK);
    snprintf(b, sizeof b, "%s%sHaut, bas : le carnet de vie    Gauche, droite : un autre Animone    B : retour", MN.fiche ? "A : mettre en tête    " : "",
             P.n && P.equipe[MN.fiche].tenu[0] ? "Y : reprendre l'objet    " : ""); aide(b);
}

/* ---------------------------------------------------------------- l'Animopédia (SUB_PEDIA d'Animone 2D) : 5 colonnes, 4 rangs */
#define DEX_COLS 5
static void dexCase(int k, float *x, float *y, float *w, float *h) { e2Toile(); *x = SXv(40 + (k % DEX_COLS) * 150); *y = SYv(100 + (k / DEX_COLS) * 150); *w = 140 * K2; *h = 140 * K2; }
static void dexDessiner(void) {
    int vus = 0, pris = 0; for (int i = 0; i < NESP; i++) { vus += P.vus[i] || P.attrapes[i]; pris += P.attrapes[i] != 0; }
    char b[160]; snprintf(b, sizeof b, "Animopédia   %d / %d    page %d / %d", pris, NESP, MN.premier / DEX_PAGE + 1, (NESP + DEX_PAGE - 1) / DEX_PAGE);
    cadrePlein = 1; cadre(b);
    for (int k = 0; k < DEX_COLS * 4 && MN.premier + k < NESP; k++) {
        int i = MN.premier + k; float x = 40 + (k % DEX_COLS) * 150, y = 100 + (k / DEX_COLS) * 150; int f = i == MN.sel;
        int vu = P.vus[i] || P.attrapes[i], pr = P.attrapes[i] != 0;
        carteListe(x, y, 140, 140, 20, f, pr ? CREAM : SHADE(GRIS, .3f));
        if (vu) drawEsp(i, x + 70, y + 130, 104, 0, 1, pr ? HEX(0xffffff) : HEX(0x5a4236)); else text("?", x + 70, y + 70, 60, SHADE(DOUX, .4f), 1, 0, INK);
        snprintf(b, sizeof b, "%03d", i + 1); text(b, x + 12, y + 18, 18, DOUX, 0, 0, INK);
        if (pr) { fillCircle(x + 120, y + 20, 10, WITHA(SKY, 0.9f)); strokeCircle(x + 120, y + 20, 10, 2, INK); }
    }
    float dx = 40 + DEX_COLS * 150 + 10, dw = W - dx - 40; panel(dx, 100, dw, DH - 144, 24);
    int i = MN.sel; if (i < 0 || i >= NESP) return;
    Espece *e = &ESP[i]; int vu = P.vus[i] || P.attrapes[i], pr = P.attrapes[i] != 0;
    if (vu) { if (!dexApercu(i, dx + 16, 112, dw - 32, 226, !pr)) drawEsp(i, dx + dw / 2, 330, 220, 0, 1, pr ? HEX(0xffffff) : HEX(0x5a4236)); text(e->nom, dx + dw / 2, 366, 36, INK, 1, 0, INK);
        float bx = dx + dw / 2 - (e->ntypes * 130 - 10) / 2.f; for (int t = 0; t < e->ntypes; t++) typeBadge(typeIdx(e->types[t]), bx + t * 130, 394, 120);
        if (pr) { wrapText(e->desc, dx + 28, 450, dw - 56, 21, DOUX2, 27, -1, 1);
            int ne = -1; for (int k = 0; k < NESP; k++) if (e->evoVers[0] && !strcmp(ESP[k].id, e->evoVers)) ne = k;
            b[0] = 0;
            if (ne >= 0 && e->evoNiv > 0) snprintf(b, sizeof b, "Évolue au niveau %d", e->evoNiv);
            else if (ne >= 0 && e->evoAmi) snprintf(b, sizeof b, "Évolue quand il t'aime de tout son cœur");
            else if (ne >= 0 && e->evoObjet[0]) snprintf(b, sizeof b, "Évolue avec : %s", objetNom(e->evoObjet));
            if (b[0]) text(b, dx + dw / 2, DH - 72 - panBas(), 20, DOUX, 1, 0, INK); }
        else wrapText("Tu l'as aperçu, mais il n'est pas encore ton ami.", dx + 28, 450, dw - 56, 23, DOUX2, 30, -1, 1); }
    else { text("?", dx + dw / 2, 240, 120, SHADE(DOUX, .4f), 1, 0, INK); text("Animone inconnu", dx + dw / 2, 366, 30, INK, 1, 0, INK); }
    aide("Flèches : choisir    A : voir en 3D    L / R : page    B : retour");
}

/* ---------------------------------------------------------------- les badges (une case par badge, en couleur quand on l'a) */
/* le badge touché (-1 : aucun) : les cases de badgesDessiner */
static int badgeTouche(void) {
    e2Toile(); int reg = MN.sel < NBADGES ? BADGES[MN.sel].region : 1, r = 0; float x0 = (W - 4 * 280 - 3 * 20) / 2.f;
    for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == reg && r < 12) {
        if (touche(SXv(x0 + (r % 4) * 300), SYv(108 + (r / 4) * 170), 280 * K2, 150 * K2)) return i;
        r++; }
    return -1;
}
static void badgesDessiner(void) {
    histoireCharger(); char b[64]; snprintf(b, sizeof b, "Badges   %d / %d", nbBadges(), NBADGES);
    cadrePlein = 1; cadre(b);
    static const char *RN[4] = {"", "Vallée de Trèfle", "Terres de Brumefer", "Archipel des Marées"}; const char *rn = ""; carteMondeCharger();
    int reg = MN.sel < NBADGES ? BADGES[MN.sel].region : 1, deb = 0, nr = 0;       /* une page par région (L / R) */
    for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == reg) { if (!nr) deb = i; nr++; }
    if (reg >= 1 && reg <= 3) rn = RN[reg]; for (int i = 0; i < CM.nreg; i++) if (CM.reg[i].id == reg) rn = CM.reg[i].nom;      /* le nom de la région (monde.json) */
    text(rn, (W - 4 * 280 - 3 * 20) / 2.f + 110, 62, 26, DOUX2, 0, 0, INK);
    float bw = 280, bh = 150, x0 = (W - 4 * bw - 3 * 20) / 2.f;
    for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == reg && i - deb < 12) {
        int r = i - deb; float x = x0 + (r % 4) * (bw + 20), y = 108 + (r / 4) * (bh + 20); int f = i == MN.sel;
        char k[48]; snprintf(k, sizeof k, "badge-%s", BADGES[i].id); int a = aDrap(k);
        carteListe(x, y, bw, bh, 20, f, a ? CREAM : SHADE(GRIS, .3f));
        Col c = RGBA((int)(BADGES[i].couleur.x * 255), (int)(BADGES[i].couleur.y * 255), (int)(BADGES[i].couleur.z * 255), 1);
        fillCircle(x + 62, y + bh / 2, 40, INK); fillCircle(x + 62, y + bh / 2, 36, a ? c : GRIS);
        if (a) { starShape(x + 62, y + bh / 2, 22, SHADE(c, 0.6f)); fillCircle(x + 50, y + bh / 2 - 14, 7, RGBA(255, 255, 255, 0.7f)); }
        else text("?", x + 62, y + bh / 2, 34, SHADE(DOUX, .4f), 1, 0, INK);
        text(BADGES[i].nom, x + 116, y + bh / 2 - 16, 22, a ? INK : DOUX, 0, 0, INK);
        text(BADGES[i].ville, x + 116, y + bh / 2 + 16, 17, DOUX, 0, 0, INK);
    }
    if (!NBADGES) text("Pas encore de badge.", W / 2.f, 300, 26, DOUX2, 1, 0, INK);
    aide("Les badges se gagnent dans les arènes.    L / R : région    B : retour");
}

/* ---------------------------------------------------------------- le carnet de quêtes (SUB_CARNET d'Animone 2D) */
#define CARNET_LIGNES 7
static Col q3GenreCol(const char *g); static const char *q3GenreNom(const char *g); static int q3Suivie(void); static const char *q3CarteBut(int i); static const char *q3NomCarte(const char *id);   /* quetes3d.h */
/* ce que rapporte une quête : des pièces, des objets, un Animone */
static void carnetRecompense(const Quete *q, float x, float y) {
    char b[80], id[40]; cJSON *r = cJSON_GetObjectItem(q->j, "recompense"), *o; float x0 = x;
    if (q->recArgent > 0) { uiNom("piece", x + 14, y, 30); snprintf(b, sizeof b, "%d", q->recArgent); text(b, x + 34, y, 20, INK, 0, 0, INK); x += 50 + textW(b, 20); }
    if (q->recObjet[0]) { int n = lireDon(q->recObjet, id, sizeof id); objIco(id, x + 17, y, 38, 1); snprintf(b, sizeof b, "x%d", n); text(b, x + 38, y, 20, INK, 0, 0, INK); x += 54 + textW(b, 20); }
    if (q->riche) cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "objets")) if (cJSON_IsString(o) && x < x0 + 420) { int n = lireDon(o->valuestring, id, sizeof id); objIco(id, x + 17, y, 38, 1); snprintf(b, sizeof b, "x%d", n); text(b, x + 38, y, 20, INK, 0, 0, INK); x += 54 + textW(b, 20); }
    int e = q->riche ? espIdx(jstr(cJSON_GetObjectItem(r, "animone"), "espece", "")) : -1; if (e >= 0) { drawEsp(e, x + 22, y + 22, 46, 0, 1, HEX(0xffffff)); x += 56; }
    const char *p = q->riche ? jstr(r, "plus", "") : ""; if (p[0]) text(p, x + 4, y, 19, HEX(0xc8642c), 0, 0, INK);
}
static void carnetDessiner2D(void) {
    int l[CARNET_MAX], n = carnetListe(l, CARNET_MAX); char b[240]; static const char *ON[3] = {"En cours", "À découvrir", "Réussies"};
    e2Toile();
    fondPage(THEME.menu[3]);
    if (touchMode) button("Retour", 50, 20, 170, 56, 0, GRIS);
    enTete("Mon carnet de quêtes", 44);
    for (int k = 0; k < 3; k++) { int s = k == H.carnetCat; float x = carnetOngletX(k); panelCol(x, 82, 200, 38, 16, s ? SUN : GRIS); text(ON[k], x + 100, 101, 21, s ? INK : DOUX2, 1, 0, INK); }
    if (!touchMode) text("Haut, bas : une autre quête    L / R : onglets    A : suivre    B : fermer", W / 2.f, DH - 18, 16, DOUX2, 1, 0, INK);
    if (!n) { text(H.carnetCat == 1 ? "Rien de nouveau par ici. Visite d'autres villes : on y a besoin d'aide !" : H.carnetCat == 2 ? "Pas encore de quête réussie. Ça viendra vite !" : "Pas de quête en cours. Parle aux habitants : certains ont besoin d'aide !", W / 2.f, DH / 2.f, 26, DOUX2, 1, 0, INK); return; }
    if (H.carnetSel >= n) H.carnetSel = 0;
    int top = carnetHaut(n), suivie = q3Suivie();
    if (n > CARNET_LIGNES) {                       /* la barre de défilement */
        float hh = CARNET_LIGNES * 78 - 8, bh = hh * CARNET_LIGNES / n, by = 110 + (hh - bh) * top / (float)(n - CARNET_LIGNES);
        panelCol(586, 110, 14, hh, 7, GRIS); panelCol(586, by, 14, bh, 7, SUN);
        snprintf(b, sizeof b, "%d-%d / %d", top + 1, top + CARNET_LIGNES, n); text(b, 310, 96, 18, DOUX, 1, 0, INK);
    }
    for (int k = 0; k < CARNET_LIGNES && top + k < n; k++) {
        int i = l[top + k], e = queteEtat(i), f = top + k == H.carnetSel; float y = 110 + k * 78;
        carteListe(50, y, 520, 70, 18, f, e == 3 ? GRIS : CREAM);
        if (!QU[i].tuto) fillRRect(66, y + 14, 8, 42, 4, q3GenreCol(QU[i].genre));
        text(QU[i].nom, 86, y + 26, textW(QU[i].nom, 26) > 440 ? 21 : 26, e == 3 ? DOUX : INK, 0, 0, INK);
        const char *et = e == 3 ? "réussie" : e == 2 ? "à rendre !" : e == 0 ? "nouvelle" : QU[i].tuto ? "tutoriel" : i == suivie ? "suivie" : "en cours";
        panelCol(410, y + 40, 140, 26, 12, e == 3 ? GRIS : e == 2 ? MINT : e == 0 ? SKY : i == suivie ? PINK : SUN); text(et, 480, y + 53, 18, INK, 1, 0, INK);
        const Quete *q = &QU[i]; int s = queteEtape(q); b[0] = 0;
        if (e == 0) snprintf(b, sizeof b, "%s", q3NomCarte(q->donCarte)); else if (e != 3 && q->net > 1) snprintf(b, sizeof b, "étape %d / %d", s < q->net ? s + 1 : q->net, q->net); else if (!q->tuto) snprintf(b, sizeof b, "%s", q3GenreNom(q->genre));
        text(b, 86, y + 54, 20, DOUX, 0, 0, INK);
    }
    int i = l[H.carnetSel]; const Quete *q = &QU[i]; int et = queteEtat(i), cur = queteEtape(q), fini = et == 3;
    panel(610, 134, W - 650, 512, 26);
    text(q->nom, 640, 170, textW(q->nom, 30) > W - 850 ? 24 : 30, INK, 0, 0, INK);
    if (!q->tuto) { panelCol(W - 180, 154, 116, 30, 13, q3GenreCol(q->genre)); text(q3GenreNom(q->genre), W - 122, 169, 18, INK, 1, 0, INK); }
    int nl = wrapText(q->desc, 640, 212, W - 710, 21, INK, 27, -1, 1);
    float ey = 212 + nl * 27 + 16; if (ey < 300) ey = 300;
    if (et == 0) {
        snprintf(b, sizeof b, "Va voir %s, ici : %s.", q->donQui[0] ? q->donQui : "la personne qui a besoin d'aide", q3NomCarte(q->donCarte)); wrapText(b, 640, ey + 10, W - 710, 23, HEX(0xc8642c), 30, -1, 1);
    } else {
        int em = (int)((520 - ey) / 32) + 1, e0 = cur >= em ? cur - em + 1 : 0;
        for (int k = e0; k < q->net && k < e0 + em; k++) {            /* les étapes : faites, en cours, à venir */
            char e[200]; queteTexteEtape(q, k, e, sizeof e); float yy = ey + (k - e0) * 32;
            int fait = fini || k < cur, ici = !fini && k == cur;
            if (fait) { fillCircle(652, yy, 10, MINT); text("v", 652, yy - 1, 16, INK, 1, 0, INK); }
            else fillCircle(652, yy, ici ? 9 : 6, ici ? SUN : GRIS);
            if (!fait && !ici && q->net > 1) snprintf(e, sizeof e, "...");
            float ox = 672; if (q->et[k].type == QO_OBJET && (fait || ici)) { objIco(q->et[k].id, 690, yy - 1, 36, 1); ox = 714; }        /* l'objet demandé */
            float ts = 21; while (ts > 14 && ox + textW(e, ts) > W - 60) ts -= 1;
            text(e, ox, yy, ts, fait ? DOUX : ici ? INK : DOUX, 0, 0, INK);
        }
    }
    if (!fini) { text("Récompense", 640, 552, 17, DOUX, 0, 0, INK); carnetRecompense(q, 760, 550); }
    if (fini) text(q->tuto ? "Tutoriel réussi : bravo !" : "Quête réussie : bravo !", 640, 600, 22, DOUX2, 0, 0, INK);
    else if (et && !q->tuto) button(touchMode ? (i == suivie ? "Ne plus suivre" : "Suivre") : i == suivie ? "A : ne plus suivre" : "A : suivre", 640, 580, 250, 50, 1, i == suivie ? PINK : MINT);
    if (et && et != 3) { const char *ou = q3CarteBut(i); if (et == 2) snprintf(b, sizeof b, "Va voir %s !", q->donQui[0] ? q->donQui : "qui te l'a demandé"); else if (ou[0]) snprintf(b, sizeof b, "Où : %s", q3NomCarte(ou)); else b[0] = 0;
        text(b, q->tuto ? 640 : 910, 605, 20, et == 2 ? HEX(0x3fa35a) : DOUX2, 0, 0, INK); }
}
static void carnetToile(float x, float y, float *tx, float *ty) { e2Toile(); *tx = TXv(x); *ty = TYv(y); }

/* ---------------------------------------------------------------- le sac et ses poches : une grille d'icônes
   Des onglets Tout, Soins, Bulles, Divers, Jardin, Maison, Trésors (L / R, balayer, ou au doigt), 6 cases par rang et 4 rangs qui
   défilent, et l'objet choisi en grand à droite. MN.sel reste la ligne du sac (0 = les Bulles, puis P.sac) : menus.h l'utilise comme avant. */
static const char *SAC_CATS[] = {"Tout", "Soins", "Bulles", "Divers", "Jardin", "Maison", "Trésors"};
static const char *SAC_ICO[] = {"tout", "soins", "bulles", "divers", "jardin", "maison", "tresors"};
#define SAC_NCAT 7
#define SAC_COLS 6
#define SAC_RANGS 4
#define SAC_PAS 120.f                         /* d'une case à la suivante */
#define SAC_X 40.f
#define SAC_Y 178.f
#define SAC_PX 812.f                          /* le panneau de droite */
static int sacCat, sacHaut;                   /* la poche ; le premier rang visible */
static int sacCatDe(int ligne) {
    if (ligne == 0) return 2;
    const char *t = jstr(objetDe(P.sac[ligne - 1].id), "type", "");
    if (!strcmp(t, "soin") || !strcmp(t, "rappel") || !strcmp(t, "friandise") || !strcmp(t, "bonbon")) return 1;
    if (!strcmp(t, "capture")) return 2;
    if (!strcmp(t, "graine") || !strcmp(t, "ingredient") || !strcmp(t, "plat")) return 4;
    if (!strcmp(t, "meuble")) return 5;
    if (!strcmp(t, "collection") || !strcmp(t, "faune")) return 6;
    return 3;
}
static Col sacCoul(int c) { static const int K[SAC_NCAT] = {7, 2, 4, 5, 0, 3, 1}; return THEME.menu[K[c]]; }
/* les lignes d'une poche ; « Tout » les range poche par poche */
static int sacListe(int *l) {
    int n = 0, nl = sacLignes();
    for (int c = 1; c < SAC_NCAT; c++) if (!sacCat || sacCat == c) for (int i = 0; i < nl; i++) if (sacCatDe(i) == c) l[n++] = i;
    return n;
}
static int sacRangs(int n) { return (n + SAC_COLS - 1) / SAC_COLS; }
static void sacOnglet(int c) { sacCat = (c + SAC_NCAT) % SAC_NCAT; int l[MAX_SAC + 1], n = sacListe(l); MN.sel = n ? l[0] : 0; sacHaut = 0; }
static void sacOngletRect(int c, float *x, float *y, float *w, float *h) { *x = SAC_X + c * 103; *y = 92; *w = 96; *h = 70; }
static void sacCaseRect(int k, float *x, float *y, float *w, float *h) { *x = SAC_X + (k % SAC_COLS) * SAC_PAS; *y = SAC_Y + (k / SAC_COLS) * SAC_PAS; *w = *h = 110; }
/* les flèches de la barre de défilement : d = -1 en haut, 1 en bas */
static void sacFlecheRect(int d, float *x, float *y, float *w, float *h) { *x = SAC_X + SAC_COLS * SAC_PAS - 6; *w = 54; *h = 60; *y = d < 0 ? SAC_Y : SAC_Y + SAC_RANGS * SAC_PAS - 10 - *h; }
static void sacBoutonRect(float *x, float *y, float *w, float *h) { *w = 240; *h = 64; *x = SAC_PX + (W - 40 - SAC_PX - *w) / 2; *y = DH - 132; }
/* au doigt : les flèches et le défilement bougent la grille, la case choisie suit (sinon elle ramènerait la grille) */
static void sacDefiler(int d, const int *l, int n) {
    int max = sacRangs(n) - SAC_RANGS, pos = 0; if (max < 0) max = 0; sacHaut += d; sacHaut = sacHaut < 0 ? 0 : sacHaut > max ? max : sacHaut;
    for (int i = 0; i < n; i++) if (l[i] == MN.sel) pos = i;
    while (pos / SAC_COLS < sacHaut) pos += SAC_COLS;
    while (pos / SAC_COLS >= sacHaut + SAC_RANGS) pos -= SAC_COLS;
    if (n) MN.sel = l[pos < n ? pos : n - 1];
}
static void sacOngletsMaj(void) {
    if (MN.page != PG_SAC || MN.cible >= 0) return;
    e2Toile();
    int l[MAX_SAC + 1], n = sacListe(l), pos = -1; float x, y, w, h;
    for (int i = 0; i < n; i++) if (l[i] == MN.sel) pos = i;
    if (pos < 0 && MN.sel >= 0 && MN.sel < sacLignes()) { sacCat = 0; n = sacListe(l); for (int i = 0; i < n; i++) if (l[i] == MN.sel) pos = i; }   /* une ligne d'une autre poche : on montre tout (comme Animone 2D) */
    if (pos < 0 && n) { pos = 0; MN.sel = l[0]; }
    int tap = IN.tap; float tx = TXv(IN.tx), ty = TYv(IN.ty);
#define DANS() (tap && tx >= x && tx <= x + w && ty >= y && ty <= y + h)
    if (IN.lb) sacOnglet(sacCat - 1);
    else if (IN.rb) sacOnglet(sacCat + 1);
    else if (n && IN.gauche) MN.sel = l[(pos + n - 1) % n];
    else if (n && IN.droite) MN.sel = l[(pos + 1) % n];
    else if (n && IN.haut) { if (pos >= SAC_COLS) MN.sel = l[pos - SAC_COLS]; else { pos += (sacRangs(n) - 1) * SAC_COLS; MN.sel = l[pos < n ? pos : n - 1]; } }
    else if (n && IN.bas) { if (pos + SAC_COLS < n) MN.sel = l[pos + SAC_COLS]; else MN.sel = l[pos / SAC_COLS < sacRangs(n) - 1 ? n - 1 : pos % SAC_COLS]; }
    else if (tap) {
        for (int c = 0; c < SAC_NCAT; c++) { sacOngletRect(c, &x, &y, &w, &h); if (DANS()) sacOnglet(c); }
        for (int d = -1; d <= 1; d += 2) { sacFlecheRect(d, &x, &y, &w, &h); if (sacRangs(n) > SAC_RANGS && DANS()) sacDefiler(d, l, n); }
        for (int k = 0; k < SAC_COLS * SAC_RANGS && sacHaut * SAC_COLS + k < n; k++) { sacCaseRect(k, &x, &y, &w, &h); if (DANS()) {   /* un premier toucher choisit, un deuxième utilise */
            int i = l[sacHaut * SAC_COLS + k]; if (MN.sel == i) IN.a = 1; MN.sel = i; break; } }
        sacBoutonRect(&x, &y, &w, &h); if (n && DANS()) IN.a = 1;
        float rx, ry, rw, rh; retourZone(&rx, &ry, &rw, &rh); if (TACTILE && IN.tx >= rx && IN.tx <= rx + rw && IN.ty >= ry && IN.ty <= ry + rh) IN.b = 1;
    }
#undef DANS
    { int d = TACTILE ? glisseLignes(SAC_PAS * K2) : 0; if (d) { n = sacListe(l); sacDefiler(-d, l, n); } }
    n = sacListe(l); pos = -1; for (int i = 0; i < n; i++) if (l[i] == MN.sel) pos = i;
    if (pos >= 0) { if (pos / SAC_COLS < sacHaut) sacHaut = pos / SAC_COLS; if (pos / SAC_COLS >= sacHaut + SAC_RANGS) sacHaut = pos / SAC_COLS - SAC_RANGS + 1; }
    if (sacHaut > sacRangs(n) - SAC_RANGS) sacHaut = sacRangs(n) - SAC_RANGS; if (sacHaut < 0) sacHaut = 0;
    if (!n) IN.a = 0;                                  /* une poche vide : rien à utiliser */
    IN.haut = IN.bas = IN.gauche = IN.droite = IN.tap = 0;   /* (la liste générale de menus.h ne bouge plus) */
}
/* une petite étiquette « x12 » dans le coin d'une case */
static void nombreCoin(int nb, float x, float y) { char b[16]; snprintf(b, sizeof b, "%d", nb); float w = fmaxf(30, textW(b, 18) + 16); fillRRect(x - w, y - 26, w, 26, 13, INK); fillRRect(x - w + 2, y - 24, w - 4, 22, 11, CREAM); text(b, x - w / 2, y - 13, 18, INK, 1, 0, INK); }
static void sacDessiner(void) {
    char b[64]; float x, y, w, h;
    cadrePlein = 1; cadre("Mon sac");
    int l[MAX_SAC + 1], n = sacListe(l), rangs = sacRangs(n);
    for (int c = 0; c < SAC_NCAT; c++) {        /* les poches */
        int nb = 0; for (int i = 0; i < sacLignes(); i++) if (!c || sacCatDe(i) == c) nb++;
        int f = c == sacCat; sacOngletRect(c, &x, &y, &w, &h);
        if (f) { y -= 5; h += 9; }
        carteListe(x, y, w, h, 18, 0, f ? sacCoul(c) : nb ? SHADE(sacCoul(c), .6f) : SHADE(GRIS, .4f));
        if (f) strokeRRect(x - 2, y - 2, w + 4, h + 4, 20, 4, FOCUS);
        uiNom(SAC_ICO[c], x + w / 2, y + 25, f ? 56 : 46);
        text(SAC_CATS[c], x + w / 2, y + h - 14, 17, nb ? INK : DOUX, 1, 0, INK);
        if (nb && !f) { snprintf(b, sizeof b, "%d", nb); text(b, x + w - 9, y + 13, 13, DOUX2, 2, 0, INK); }
    }
    for (int k = 0; k < SAC_COLS * SAC_RANGS; k++) {
        int r = sacHaut * SAC_COLS + k; sacCaseRect(k, &x, &y, &w, &h);
        if (r >= n) { fillRRect(x, y, w, h, 20, WITHA(DOUX, .09f)); if (!THEME.pixel) couture(x + 6, y + 6, w - 12, h - 12, 15, WITHA(DOUX, .22f)); continue; }
        int i = l[r], f = i == MN.sel, nb = sacCompte(sacId(i));
        carteListe(x, y, w, h, 20, 0, f ? CLAIR : SHADE(sacCoul(sacCatDe(i)), .62f));
        if (f) strokeRRect(x - 3, y - 3, w + 6, h + 6, 22, 5 + sinf(gTime * 6), FOCUS);
        objIco(sacId(i), x + w / 2, y + h / 2 - 3, f ? 96 + 4 * sinf(gTime * 4) : 84, nb ? 1 : .4f);
        nombreCoin(nb, x + w - 5, y + h - 5);
    }
    if (rangs > SAC_RANGS) {
        float bx = SAC_X + SAC_COLS * SAC_PAS + 12, hh = SAC_RANGS * SAC_PAS - 10, y0 = SAC_Y;
        if (touchMode) { y0 += 66; hh -= 132; for (int d = -1; d <= 1; d += 2) { sacFlecheRect(d, &x, &y, &w, &h); if (d < 0 ? sacHaut > 0 : sacHaut + SAC_RANGS < rangs) {
            fillCircle(x + w / 2, y + h / 2, 24, CREAM); strokeCircle(x + w / 2, y + h / 2, 24, 3, DOUX); float yy = y + h / 2; tri(x + w / 2, yy + d * 11, INK, x + w / 2 - 12, yy - d * 7, INK, x + w / 2 + 12, yy - d * 7, INK); } } }
        float bh = hh * SAC_RANGS / rangs, by = y0 + (hh - bh) * sacHaut / (float)(rangs - SAC_RANGS);
        fillRRect(bx, y0, 14, hh, 7, WITHA(DOUX, .25f)); fillRRect(bx, by, 14, bh, 7, DOUX); }
    w = W - 40 - SAC_PX; panel(SAC_PX, 88, w, DH - 88 - 44, 26);
    if (!n) { uiNom(SAC_ICO[sacCat], SAC_PX + w / 2, 260, 150); text("Rien dans cette poche.", SAC_PX + w / 2, 380, 24, DOUX2, 1, 0, INK);
              wrapText("Ouvre les coffres, cueille des baies ou passe en boutique !", SAC_PX + 34, 420, w - 68, 20, DOUX, 26, -1, 1); }
    else { snprintf(b, sizeof b, "%s, tu en as %d", objetGenre(sacId(MN.sel)), sacCompte(sacId(MN.sel))); objetPanneau(sacId(MN.sel), SAC_PX, 100, w, b);
           sacBoutonRect(&x, &y, &w, &h); button(padLab(ACT_OK, "Utiliser"), x, y, w, h, !touchMode, MINT); }
    aide("Flèches : choisir    L / R : changer de poche    B : retour");
}
