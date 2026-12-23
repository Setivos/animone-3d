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
/* le bouton Retour (au doigt) : en haut à gauche, sauf dans le sac où il est en bas du panneau (sacDessiner2D) */
static void retourZone(float *x, float *y, float *w, float *h) {
    e2Toile();
    if (MN.page == PG_SAC && MN.cible < 0) { *x = SXv((W - 760) / 2.f + 30); *y = SYv(DH - 96); *w = 170 * K2; *h = 60 * K2; return; }
    *x = SXv(40); *y = SYv(18); *w = 170 * K2; *h = 56 * K2;
}
/* au doigt : la place des boutons de tactile.h, en bas du panneau de droite */
static float panBas(void) { return touchMode ? 76 : 0; }
static float guideBas(void) { e2Toile(); return SYv(DH - 64 - panBas()); }
/* une ligne k des listes, sur la toile */
static void ligneRect(int k, float *x, float *y, float *w, float *h) { *x = LST_X; *y = LST_Y + k * LST_PAS; *w = LST_W; *h = LST_H; }

/* ---------------------------------------------------------------- les pièces communes des pages */
static int cadrePlein;                        /* 1 : pas de panneau à droite (la page prend toute la largeur) */
static void cadre(const char *titre) {
    e2Toile();
    fillRect(0, 0, W, DH, WITHA(CLAIR, 0.96f));
    if (!cadrePlein) panel(PAN_X, PAN_Y, W - PAN_X - 40, DH - PAN_Y - 44, 22);
    cadrePlein = 0;
    enTete(titre, 46);
    if (touchMode) button("Retour", 40, 18, 170, 56, 0, GRIS);
    char b[48]; snprintf(b, sizeof b, "%d pièces", P.argent);
    float w = textW(b, 19) + 23; pastille(b, W - 44 - w / 2, 46, 19, SUN);
}
/* le fond d'une ligne de liste (en coordonnées de l'écran : pour les pages de vie.h…) */
static void ligneFond(float x, float y, float w, float h, int sel) { e2Toile(); carteListe(TXv(x), TYv(y), w / K2, h / K2, 18, sel, sel ? CLAIR : CREAM); }
static void ligneListe(int k, int sel, const char *g, const char *d) {
    float x, y, w, h; ligneRect(k, &x, &y, &w, &h);
    carteListe(x, y, w, h, 18, sel, sel ? CLAIR : CREAM);
    float tg = 24; while (tg > 16 && textW(g, tg) > w - 60 - (d && d[0] ? textW(d, 19) : 0)) tg -= 1;
    text(g, x + 26, y + h / 2, tg, INK, 0, 0, INK);
    if (d && d[0]) text(d, x + w - 20, y + h / 2, 19, DOUX, 2, 0, INK);
}
/* une liste plus longue que l'écran : la barre de défilement (comme le carnet d'Animone 2D) */
static void defilement(int n) {
    int vues = lignesVues(); if (n <= vues) return;
    float hh = vues * LST_PAS - 8, bh = hh * vues / n, by = LST_Y + (hh - bh) * MN.premier / (float)(n - vues), x = LST_X + LST_W + 8;
    panelCol(x, LST_Y, 12, hh, 6, HEX(0xd9d0dc)); panelCol(x, by, 12, bh, 6, SUN);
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
      for (int i = 4; i >= 0; i--, hx -= 30) heartShape(hx, y + 84, 11, i < n ? HEX(0xff6f9f) : HEX(0xe6d6e0));
      if (m->ami >= 255) text("Inséparables !", x + w - 30, y + 116, 18, HEX(0xd94f86), 2, 0, INK); }
    for (int i = 0; i < e->ntypes; i++) typeBadge(typeIdx(e->types[i]), x + 230 + i * 130, y + 112, 120);
    if (varianteDeNum(m->variante)) { snprintf(b, sizeof b, "Variante %s", varianteDeNum(m->variante)->nom); pastille(b, x + 120, y + 226, 16, HEX(0x7a5cc8)); }
    if (m->brillant) pastille("Brillant", x + 64, y + 30, 16, SUN);
    else if (m->teinte) pastille(m->lignee[0] ? m->lignee : "Couleur rare", x + 80, y + 30, 16, HEX((unsigned)m->teinte));
    snprintf(b, sizeof b, "PV %d / %d", m->pv < 0 ? 0 : m->pv, m->pvmax); text(b, x + 230, y + 166, 24, INK, 0, 0, INK);
    if (m->tenu[0]) { snprintf(b, sizeof b, "Tient : %s", objetNom(m->tenu)); text(b, x + w - 30, y + 46, 19, HEX(0x6a5acd), 2, 0, INK); }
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
    float gap = 16, tw = fminf(250, (W - 80 - 4 * gap) / 5.f), x0 = (W - (5 * tw + 4 * gap)) / 2;
    *x = x0 + i * (tw + gap); *y = DH - 100; *w = tw; *h = 80;
}
#define MT_W 640
static float menuTX(void) { return W - MT_W - 40; }
static void menuOngletRect(int t, float *x, float *y, float *w, float *h) { *w = (MT_W - 48 - 2 * 12) / 3.f; *x = menuTX() + 24 + t * (*w + 12); *y = 64; *h = 54; }
static void menuTItemRect(int k, float *x, float *y, float *w, float *h) { *w = (MT_W - 48 - 16) / 2.f; *x = menuTX() + 24 + (k % 2) * (*w + 16); *y = 140 + (k / 2) * 86; *h = 70; }
static float menuTH(int n) { return 100 + ((n + 1) / 2) * 86 + 20; }   /* la hauteur du tiroir : juste ce qu'il faut */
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
    case MN_BADGES: return UI_BADGES; case MN_COLLEC: return UI_ALBUM; case MN_COMPET: return UI_ETABLI; case MN_RECETTES: return UI_CARNET; case MN_CARTES: return UI_MINIJEU;
    case MN_VIVANT: return UI_CARTE; case MN_DUO: return UI_EQUIPE; case MN_APPARENCE: return UI_COEUR; default: return -1; }
}
static Col menuCoul(int m) {
    int c = 7;
    switch (m) { case MN_EQUIPE: c = 0; break; case MN_SAC: c = 1; break; case MN_DEX: c = 2; break; case MN_CARNET: c = 3; break; case MN_CARTE: c = 4; break;
    case MN_MONTURE: c = 5; break; case MN_QUIJOUE: c = 4; break; case MN_SAUVER: c = 5; break; case MN_OPTIONS: c = 6; break; case MN_DECORER: c = 3; break;
    case MN_ALBUM: c = 2; break; case MN_SUCCES: c = 1; break; case MN_BADGES: c = 6; break; case MN_COLLEC: c = 2; break; case MN_COMPET: c = 3; break; case MN_RECETTES: c = 6; break;
    case MN_CARTES: c = 1; break; case MN_VIVANT: c = 5; break; case MN_DUO: c = 2; break; case MN_APPARENCE: c = 4; break; }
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
        if (DIN.left && (menuTSel & 1)) menuTSel--;
        if (DIN.right && !(menuTSel & 1) && menuTSel + 1 < n) menuTSel++;
        if (DIN.up && menuTSel >= 2) menuTSel -= 2;
        if (DIN.down) { if (menuTSel + 2 < n) menuTSel += 2; else menuZone = 0; }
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
    case MN_DEX: return "Animopédia"; case MN_MONTURE: return M.monture ? "Descendre" : "Monter"; case MN_QUIJOUE: return "Qui joue ?";
    case MN_SAUVER: return "Sauvegarder"; case MN_OPTIONS: return "Options"; case MN_DECORER: return "Décorer"; case MN_ALBUM: return "Album photo";
    case MN_SUCCES: return "Succès"; case MN_BADGES: return "Badges"; case MN_COLLEC: return "Collections"; case MN_CARTES: return "Cartes";
    case MN_VIVANT: return "Aventures"; case MN_DUO: return duoMonOn ? "À deux (en cours)" : "Jouer à deux"; case MN_COMPET: return "Compétences";
    default: return menuNom(m);
    }
}
static void menuPrincipalDessiner(void) {
    e2Toile();
    if (MN.sel != menuSelVu) menuEtatDepuisSel();
    /* le menu : un voile, la carte du joueur à gauche, la barre en bas, le tiroir (s'il est ouvert) à droite */
    gradRectH(0, 0, W, DH, RGBA(40, 20, 50, 0.12f), RGBA(40, 20, 50, 0.42f));
    int encours = 0; { int lq[64], nq = carnetListe(lq, 64); for (int i = 0; i < nq; i++) encours += queteEtat(lq[i]) == 1 || queteEtat(lq[i]) == 2; }
    char carnet[40]; snprintf(carnet, sizeof carnet, encours ? "Carnet (%d)" : "Carnet", encours);
    float x, y, w, h;
    if (menuTiroir) {
        int l[8], n = menuOngletListe(menuOnglet, l);
        static const char *ONGLETS[3] = {"Village", "Collection", "Système"};
        panel(menuTX(), 40, MT_W, menuTH(n), 26);
        for (int t = 0; t < 3; t++) {
            menuOngletRect(t, &x, &y, &w, &h); int f = t == menuOnglet;
            carteListe(x, y, w, h, 16, 0, f ? SHADE(PINK, 0.35f) : HEX(0xfff6ea));
            text(ONGLETS[t], x + w / 2, y + h / 2, 24, f ? INK : DOUX2, 1, 0, INK);
        }
        if (!touchMode) text("L / R : changer d'onglet", menuTX() + MT_W - 26, 40 + menuTH(n) - 16, 15, DOUX2, 2, 0, INK);
        for (int k = 0; k < n; k++) {
            menuTItemRect(k, &x, &y, &w, &h);
            buttonIco(menuNom2(l[k]), menuIco(l[k]), x, y, w, h, menuZone == 1 && k == menuTSel && !touchMode, menuCoul(l[k]));
        }
    }
    for (int i = 0; i < 5; i++) {
        int m = MENU_BARRE[i]; menuBarreRect(i, &x, &y, &w, &h);
        int f = menuZone == 0 && i == menuBSel && !touchMode;
        if (m == MN_PLUS) button(menuTiroir ? "Moins" : "Plus", x, y, w, h, f, menuTiroir ? SHADE(PINK, 0.2f) : THEME.menu[7]);
        else buttonIco(m == MN_EQUIPE ? "Équipe" : m == MN_SAC ? "Sac" : m == MN_CARTE ? "Carte" : carnet, menuIco(m), x, y, w, h, f, menuCoul(m));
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
        carteListe(x, y, 140, 140, 20, f, pr ? HEX(0xfff6ea) : HEX(0xf1e8ee));
        if (vu) drawEsp(i, x + 70, y + 130, 104, 0, 1, pr ? HEX(0xffffff) : HEX(0x5a4a66)); else text("?", x + 70, y + 70, 60, HEX(0xcbbfd3), 1, 0, INK);
        snprintf(b, sizeof b, "%03d", i + 1); text(b, x + 12, y + 18, 18, DOUX, 0, 0, INK);
        if (pr) { fillCircle(x + 120, y + 20, 10, WITHA(SKY, 0.9f)); strokeCircle(x + 120, y + 20, 10, 2, INK); }
    }
    float dx = 40 + DEX_COLS * 150 + 10, dw = W - dx - 40; panel(dx, 100, dw, DH - 144, 24);
    int i = MN.sel; if (i < 0 || i >= NESP) return;
    Espece *e = &ESP[i]; int vu = P.vus[i] || P.attrapes[i], pr = P.attrapes[i] != 0;
    if (vu) { if (!dexApercu(i, dx + 16, 112, dw - 32, 226, !pr)) drawEsp(i, dx + dw / 2, 330, 220, 0, 1, pr ? HEX(0xffffff) : HEX(0x5a4a66)); text(e->nom, dx + dw / 2, 366, 36, INK, 1, 0, INK);
        float bx = dx + dw / 2 - (e->ntypes * 130 - 10) / 2.f; for (int t = 0; t < e->ntypes; t++) typeBadge(typeIdx(e->types[t]), bx + t * 130, 394, 120);
        if (pr) { wrapText(e->desc, dx + 28, 450, dw - 56, 21, DOUX2, 27, -1, 1);
            int ne = -1; for (int k = 0; k < NESP; k++) if (e->evoVers[0] && !strcmp(ESP[k].id, e->evoVers)) ne = k;
            b[0] = 0;
            if (ne >= 0 && e->evoNiv > 0) snprintf(b, sizeof b, "Évolue au niveau %d", e->evoNiv);
            else if (ne >= 0 && e->evoAmi) snprintf(b, sizeof b, "Évolue quand il t'aime de tout son cœur");
            else if (ne >= 0 && e->evoObjet[0]) snprintf(b, sizeof b, "Évolue avec : %s", objetNom(e->evoObjet));
            if (b[0]) text(b, dx + dw / 2, DH - 72 - panBas(), 20, DOUX, 1, 0, INK); }
        else wrapText("Tu l'as aperçu, mais il n'est pas encore ton ami.", dx + 28, 450, dw - 56, 23, DOUX2, 30, -1, 1); }
    else { text("?", dx + dw / 2, 240, 120, HEX(0xcbbfd3), 1, 0, INK); text("Animone inconnu", dx + dw / 2, 366, 30, INK, 1, 0, INK); }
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
    static const char *RN[4] = {"", "Vallée de Trèfle", "Terres de Brumefer", "Archipel des Marées"};
    int reg = MN.sel < NBADGES ? BADGES[MN.sel].region : 1, deb = 0, nr = 0;       /* une page par région (L / R) */
    for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == reg) { if (!nr) deb = i; nr++; }
    text(RN[reg >= 1 && reg <= 3 ? reg : 0], (W - 4 * 280 - 3 * 20) / 2.f + 110, 62, 26, DOUX2, 0, 0, INK);
    float bw = 280, bh = 150, x0 = (W - 4 * bw - 3 * 20) / 2.f;
    for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == reg && i - deb < 12) {
        int r = i - deb; float x = x0 + (r % 4) * (bw + 20), y = 108 + (r / 4) * (bh + 20); int f = i == MN.sel;
        char k[48]; snprintf(k, sizeof k, "badge-%s", BADGES[i].id); int a = aDrap(k);
        carteListe(x, y, bw, bh, 20, f, a ? HEX(0xfff6ea) : HEX(0xf1e8ee));
        Col c = RGBA((int)(BADGES[i].couleur.x * 255), (int)(BADGES[i].couleur.y * 255), (int)(BADGES[i].couleur.z * 255), 1);
        fillCircle(x + 62, y + bh / 2, 40, INK); fillCircle(x + 62, y + bh / 2, 36, a ? c : HEX(0xe6dde6));
        if (a) { starShape(x + 62, y + bh / 2, 22, SHADE(c, 0.6f)); fillCircle(x + 50, y + bh / 2 - 14, 7, RGBA(255, 255, 255, 0.7f)); }
        else text("?", x + 62, y + bh / 2, 34, HEX(0xcbbfd3), 1, 0, INK);
        text(BADGES[i].nom, x + 116, y + bh / 2 - 16, 22, a ? INK : DOUX, 0, 0, INK);
        text(BADGES[i].ville, x + 116, y + bh / 2 + 16, 17, DOUX, 0, 0, INK);
    }
    if (!NBADGES) text("Pas encore de badge.", W / 2.f, 300, 26, DOUX2, 1, 0, INK);
    aide("Les badges se gagnent dans les arènes.    L / R : région    B : retour");
}

/* ---------------------------------------------------------------- le carnet de quêtes (SUB_CARNET d'Animone 2D) */
#define CARNET_LIGNES 7
static void carnetDessiner2D(void) {
    int l[64], n = carnetListe(l, 64); char b[240];
    e2Toile();
    fillRect(0, 0, W, DH, WITHA(CLAIR, 0.97f));
    if (touchMode) button("Retour", 50, 20, 170, 56, 0, GRIS);
    enTete("Mon carnet de quêtes", 44);
    if (!n) { text("Pas encore de quête. Parle aux habitants : certains ont besoin d'aide !", W / 2.f, DH / 2.f, 26, DOUX2, 1, 0, INK); return; }
    if (H.carnetSel >= n) H.carnetSel = 0;
    int top = carnetHaut(n);
    if (n > CARNET_LIGNES) {                       /* la barre de défilement */
        float hh = CARNET_LIGNES * 78 - 8, bh = hh * CARNET_LIGNES / n, by = 110 + (hh - bh) * top / (float)(n - CARNET_LIGNES);
        panelCol(586, 110, 14, hh, 7, HEX(0xd9d0dc)); panelCol(586, by, 14, bh, 7, SUN);
        snprintf(b, sizeof b, "%d-%d / %d", top + 1, top + CARNET_LIGNES, n); text(b, 310, 96, 18, DOUX, 1, 0, INK);
    }
    for (int k = 0; k < CARNET_LIGNES && top + k < n; k++) {
        int i = l[top + k], e = queteEtat(i), f = top + k == H.carnetSel; float y = 110 + k * 78;
        carteListe(50, y, 520, 70, 18, f, e == 3 ? GRIS : CREAM);
        text(QU[i].nom, 76, y + 26, 26, e == 3 ? DOUX : INK, 0, 0, INK);
        const char *et = e == 3 ? "réussie" : e == 2 ? "à rendre !" : QU[i].tuto ? "tutoriel" : "en cours";
        panelCol(410, y + 40, 140, 26, 12, e == 3 ? HEX(0xd9d0dc) : e == 2 ? MINT : SUN); text(et, 480, y + 53, 18, INK, 1, 0, INK);
        if (e != 3) { const Quete *q = &QU[i]; int s = queteEtape(q);
            if (q->net > 1) { snprintf(b, sizeof b, "étape %d / %d", s < q->net ? s + 1 : q->net, q->net); text(b, 76, y + 54, 20, DOUX, 0, 0, INK); } }
    }
    int i = l[H.carnetSel]; const Quete *q = &QU[i]; int cur = queteEtape(q), fini = queteEtat(i) == 3;
    panel(610, 110, W - 650, 530, 26);
    text(q->nom, 640, 150, 30, INK, 0, 0, INK);
    int nl = wrapText(q->desc, 640, 200, W - 710, 24, INK, 32, -1, 1);
    float ey = 200 + nl * 32 + 30; if (ey < 330) ey = 330;
    int em = (int)((560 - ey) / 34) + 1, e0 = cur >= em ? cur - em + 1 : 0;
    for (int k = e0; k < q->net && k < e0 + em; k++) {            /* les étapes : faites, en cours, à venir */
        char e[200]; queteTexteEtape(q, k, e, sizeof e); float yy = ey + (k - e0) * 34;
        int fait = fini || k < cur, ici = !fini && k == cur;
        if (fait) { fillCircle(652, yy, 10, MINT); text("v", 652, yy - 1, 16, INK, 1, 0, INK); }
        else fillCircle(652, yy, ici ? 9 : 6, ici ? SUN : GRIS);
        if (!fait && !ici && q->net > 1) snprintf(e, sizeof e, "...");
        text(e, 672, yy, 22, fait ? DOUX : ici ? INK : DOUX, 0, 0, INK);
    }
    if (fini) text(q->tuto ? "Tutoriel réussi : bravo !" : "Quête réussie : bravo !", 640, 590, 22, DOUX2, 0, 0, INK);
    else if (queteEtat(i) == 2 || cur >= q->net) text("C'est bon ! Va voir la personne qui te l'a demandé.", 640, 590, 22, HEX(0x3fa35a), 0, 0, INK);
    if (!touchMode) text("Haut, bas : une autre quête    B : fermer", W / 2.f, DH - 18, 16, DOUX2, 1, 0, INK);
}
static void carnetToile(float x, float y, float *tx, float *ty) { e2Toile(); *tx = TXv(x); *ty = TYv(y); }

/* ---------------------------------------------------------------- le sac et ses poches (bagPickDraw d'Animone 2D) :
   des onglets Tout, Soins, Bulles, Divers, Jardin, Maison, Trésors (L / R, gauche / droite, ou au doigt), 5 lignes qui défilent.
   MN.sel reste la ligne du sac (0 = les Bulles, puis P.sac) : menus.h l'utilise comme avant. */
static const char *SAC_CATS[] = {"Tout", "Soins", "Bulles", "Divers", "Jardin", "Maison", "Trésors"};
#define SAC_NCAT 7
#define SAC_LIGNES 5
static int sacCat, sacHaut;
static int sacCatDe(int ligne) {
    if (ligne == 0) return 2;
    const char *t = jstr(objetDe(P.sac[ligne - 1].id), "type", "");
    if (!strcmp(t, "soin") || !strcmp(t, "rappel") || !strcmp(t, "friandise") || !strcmp(t, "bonbon")) return 1;
    if (!strcmp(t, "capture")) return 2;
    if (!strcmp(t, "graine") || !strcmp(t, "ingredient") || !strcmp(t, "plat")) return 4;
    if (!strcmp(t, "meuble")) return 5;
    if (!strcmp(t, "collection")) return 6;
    return 3;
}
static int sacListe(int *l) { int n = 0; for (int i = 0; i < sacLignes(); i++) if (!sacCat || sacCatDe(i) == sacCat) l[n++] = i; return n; }
static void sacOnglet(int c) { sacCat = (c + SAC_NCAT) % SAC_NCAT; int l[MAX_SAC + 1], n = sacListe(l); MN.sel = n ? l[0] : 0; sacHaut = 0; }
/* au doigt : les flèches et le défilement bougent la liste, la ligne choisie suit (sinon elle ramènerait la liste) */
static void sacDefiler(int d, const int *l, int n) {
    int max = n > SAC_LIGNES ? n - SAC_LIGNES : 0, pos = 0; sacHaut += d; sacHaut = sacHaut < 0 ? 0 : sacHaut > max ? max : sacHaut;
    for (int i = 0; i < n; i++) if (l[i] == MN.sel) pos = i;
    pos = pos < sacHaut ? sacHaut : pos >= sacHaut + SAC_LIGNES ? sacHaut + SAC_LIGNES - 1 : pos;
    if (n) MN.sel = l[pos];
}
static void sacOngletsMaj(void) {
    if (MN.page != PG_SAC || MN.cible >= 0) return;
    e2Toile();
    int l[MAX_SAC + 1], n = sacListe(l), pos = -1; float px = (W - 760) / 2.f;
    for (int i = 0; i < n; i++) if (l[i] == MN.sel) pos = i;
    if (pos < 0 && MN.sel >= 0 && MN.sel < sacLignes()) { sacCat = 0; n = sacListe(l); pos = MN.sel; }   /* une ligne d'une autre poche : on montre tout (comme Animone 2D) */
    if (pos < 0 && n) { pos = 0; MN.sel = l[0]; }
    int tap = IN.tap; float tx = TXv(IN.tx), ty = TYv(IN.ty);
#define DANS(x, y, w, h) (tap && tx >= (x) && tx <= (x) + (w) && ty >= (y) && ty <= (y) + (h))
    if (IN.lb || IN.gauche) sacOnglet(sacCat - 1);
    else if (IN.rb || IN.droite) sacOnglet(sacCat + 1);
    else if (n && IN.haut) { pos = (pos + n - 1) % n; MN.sel = l[pos]; }
    else if (n && IN.bas) { pos = (pos + 1) % n; MN.sel = l[pos]; }
    else if (tap) {
        for (int c = 0; c < SAC_NCAT; c++) if (DANS(px + 24 + c * 102, 104, 98, 46)) sacOnglet(c);
        if (n > SAC_LIGNES && sacHaut > 0 && DANS(px + 670, 146, 80, 50)) sacDefiler(-1, l, n);
        if (n > SAC_LIGNES && sacHaut + SAC_LIGNES < n && DANS(px + 670, 152 + SAC_LIGNES * 72, 80, 50)) sacDefiler(1, l, n);
        for (int k = 0; k < SAC_LIGNES && sacHaut + k < n; k++) if (DANS(px + 30, 196 + k * 72, 640, 64)) {   /* un premier toucher choisit, un deuxième utilise */
            if (MN.sel == l[sacHaut + k]) IN.a = 1; MN.sel = l[sacHaut + k]; }
        if (n && DANS(px + 520, DH - 96, 210, 60)) IN.a = 1;
        if (DANS(px + 30, DH - 96, 170, 60)) IN.b = 1;
    }
#undef DANS
    { int d = TACTILE ? glisseLignes(72 * K2) : 0; if (d) { n = sacListe(l); sacDefiler(-d, l, n); } }
    n = sacListe(l); pos = -1; for (int i = 0; i < n; i++) if (l[i] == MN.sel) pos = i;
    if (pos >= 0) { if (pos < sacHaut) sacHaut = pos; if (pos >= sacHaut + SAC_LIGNES) sacHaut = pos - SAC_LIGNES + 1; }
    if (sacHaut > n - SAC_LIGNES) sacHaut = n - SAC_LIGNES; if (sacHaut < 0) sacHaut = 0;
    if (!n) IN.a = 0;                                  /* une poche vide : rien à utiliser */
    IN.haut = IN.bas = IN.gauche = IN.droite = IN.tap = 0;   /* (la liste générale de menus.h ne bouge plus) */
}
static void sacDessiner(void) {
    e2Toile();
    fillRect(0, 0, W, DH, RGBA(40, 20, 50, 0.35f));
    float px = (W - 760) / 2.f; panel(px, 20, 760, DH - 36, 26);
    enTete("Sac", 26);
    char b[64];
    for (int c = 0; c < SAC_NCAT; c++) {        /* les onglets */
        int nb = 0; for (int i = 0; i < sacLignes(); i++) if (!c || sacCatDe(i) == c) nb++;
        int f = c == sacCat; float x = px + 24 + c * 102;
        carteListe(x, 104, 98, 46, 14, f, f ? SHADE(PINK, 0.35f) : (nb ? HEX(0xfff6ea) : HEX(0xeee6ee)));
        text(SAC_CATS[c], x + 49, 120, 18, nb ? INK : DOUX2, 1, 0, INK);
        snprintf(b, sizeof b, "%d", nb); text(b, x + 49, 140, 14, DOUX2, 1, 0, INK);
    }
    if (!touchMode) text("L / R", px + 740, 60, 16, DOUX2, 2, 0, INK);
    snprintf(b, sizeof b, "%d pièces", P.argent); text(b, px + 24, 60, 18, DOUX2, 0, 0, INK);
    int l[MAX_SAC + 1], n = sacListe(l);
    if (!n) text("Rien dans cette poche.", W / 2.f, 260, 24, DOUX2, 1, 0, INK);
    for (int k = 0; k < SAC_LIGNES && sacHaut + k < n; k++) {
        int i = l[sacHaut + k]; float x = px + 30, y = 196 + k * 72; int f = i == MN.sel;
        const char *id = sacId(i);
        carteListe(x, y, 640, 64, 16, f, f ? CLAIR : HEX(0xfff6ea));
        text(i == 0 ? "Bulle" : objetNom(id), x + 26, y + 32, 26, INK, 0, 0, INK);
        snprintf(b, sizeof b, "x %d", sacCompte(id)); text(b, x + 620, y + 32, 24, INK, 2, 0, INK);
    }
    if (n > SAC_LIGNES) {
        snprintf(b, sizeof b, "%d / %d", sacHaut + 1, n); text(b, px + 710, 196 + 2.5f * 72, 16, DOUX2, 1, 0, INK);
        if (sacHaut > 0) tri(px + 710, 162, INK, px + 690, 186, INK, px + 730, 186, INK);
        if (sacHaut + SAC_LIGNES < n) { float y = 164 + SAC_LIGNES * 72; tri(px + 710, y + 24, INK, px + 690, y, INK, px + 730, y, INK); }
    }
    if (n) { const char *d = MN.sel == 0 ? "Les Bulles se lancent pendant un combat pour attraper un Animone sauvage." : jstr(objetDe(sacId(MN.sel)), "description", "");
        wrapText(d, px + 34, DH - 148, 690, 21, DOUX2, 26, -1, 1);
        button(padLab(ACT_OK, "Utiliser"), px + 520, DH - 96, 210, 60, !touchMode, MINT); }
    if (touchMode) button("Retour", px + 30, DH - 96, 170, 60, 0, GRIS);
    else text(padLab(ACT_RETOUR, "retour"), px + 34, DH - 66, 18, DOUX2, 0, 0, INK);
}
