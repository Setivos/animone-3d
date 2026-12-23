/* carte2d.h — l'écran de la carte du monde, recopié d'Animone 2D (zones.h et badges.h ; demande de steve, 2026-12-17) : une île de la
   couleur de la région posée sur la mer, ce qu'on trouve autour de chaque zone, des chemins qui serpentent, une rose des vents,
   les icônes (ville, forêt, grotte…), les badges des arènes, les gardiens, la quête en cours, les copains en ligne ; à droite, la fiche.
   Dessiné sur la toile d'ecran2d.h. Les données (contenu/monde.json) et les visites sont dans carte_monde.h. */
#pragma once

static void fillEllipseArc(float x, float y, float rx, float ry, float rot, float a0, float a1, Col c) {
    int n = segsFor(rx > ry ? rx : ry); float cr = cosf(rot), sr = sinf(rot);
    float px = 0, py = 0;
    for (int i = 0; i <= n; i++) {
        float a = a0 + (a1 - a0) * i / n;
        float ex = cosf(a) * rx, ey = sinf(a) * ry;
        float qx = x + ex * cr - ey * sr, qy = y + ex * sr + ey * cr;
        if (i) tri(x, y, c, px, py, c, qx, qy, c);
        px = qx; py = qy;
    }
    gflush();
}
static void fillEllipse(float x, float y, float rx, float ry, float rot, Col c) { fillEllipseArc(x, y, rx, ry, rot, 0, TAU, c); }
static Col cmCol(V3 c) { return RGBA((int)(c.x * 255 + .5f), (int)(c.y * 255 + .5f), (int)(c.z * 255 + .5f), 1); }
static int cmBadge(const char *id) { char d[48]; snprintf(d, sizeof d, "badge-%s", id); return badgeIdx(d); }
static int cmBadgeGagne(int i) { char d[48]; snprintf(d, sizeof d, "badge-%s", BADGES[i].id); return aDrap(d); }
static void cmDire(const char *t) { snprintf(CM.msg, sizeof CM.msg, "%s", t); CM.msgT = 2.6f; }
/* ---------------------------------------------------------------- le dessin d'un badge */
static void badgeForme(const char *f, float x, float y, float r, Col c) {
    if (!strcmp(f, "goutte")) { fillCircle(x, y + r * 0.2f, r * 0.72f, c); tri(x - r * 0.62f, y - r * 0.05f, c, x + r * 0.62f, y - r * 0.05f, c, x, y - r, c); }
    else if (!strcmp(f, "feuille")) { fillEllipse(x, y, r * 0.5f, r * 0.95f, 0.6f, c); }
    else if (!strcmp(f, "flamme")) { fillCircle(x, y + r * 0.3f, r * 0.62f, c); tri(x - r * 0.6f, y + r * 0.2f, c, x + r * 0.5f, y + r * 0.1f, c, x + r * 0.1f, y - r, c);
        tri(x - r * 0.62f, y + r * 0.3f, c, x - r * 0.1f, y, c, x - r * 0.55f, y - r * 0.55f, c); }
    else if (!strcmp(f, "eclair")) { float xs[6] = {x + r * 0.2f, x - r * 0.55f, x - r * 0.02f, x - r * 0.25f, x + r * 0.55f, x + r * 0.05f},
                                           ys[6] = {y - r, y + r * 0.1f, y + r * 0.1f, y + r, y - r * 0.15f, y - r * 0.15f};
        fillPoly(xs, ys, 3, x, y, c); fillPoly(xs + 3, ys + 3, 3, x, y, c); fillPoly((float[]){xs[1], xs[4], xs[2]}, (float[]){ys[1], ys[4], ys[2]}, 3, x, y, c);
        tri(xs[0], ys[0], c, xs[1], ys[1], c, xs[5], ys[5], c); tri(xs[3], ys[3], c, xs[4], ys[4], c, xs[2], ys[2], c); tri(xs[1], ys[1], c, xs[4], ys[4], c, xs[2], ys[2], c); tri(xs[1], ys[1], c, xs[4], ys[4], c, xs[5], ys[5], c); }
    else if (!strcmp(f, "coeur")) heartShape(x, y, r * 0.95f, c);
    else if (!strcmp(f, "cristal")) { float xs[5] = {x, x + r * 0.62f, x + r * 0.4f, x - r * 0.4f, x - r * 0.62f}, ys[5] = {y - r, y - r * 0.2f, y + r * 0.9f, y + r * 0.9f, y - r * 0.2f}; fillPoly(xs, ys, 5, x, y, c); }
    else if (!strcmp(f, "flocon")) { for (int k = 0; k < 6; k++) { float a = k * PI / 3, ca = cosf(a), sa = sinf(a);
            float xs[4] = {x - sa * r * 0.13f, x + ca * r - sa * r * 0.13f, x + ca * r + sa * r * 0.13f, x + sa * r * 0.13f}, ys[4] = {y + ca * r * 0.13f, y + sa * r + ca * r * 0.13f, y + sa * r - ca * r * 0.13f, y - ca * r * 0.13f};
            fillPoly(xs, ys, 4, x + ca * r / 2, y + sa * r / 2, c); } fillCircle(x, y, r * 0.3f, c); }
    else if (!strcmp(f, "engrenage")) { for (int k = 0; k < 8; k++) { float a = k * PI / 4; fillCircle(x + cosf(a) * r * 0.78f, y + sinf(a) * r * 0.78f, r * 0.24f, c); } fillCircle(x, y, r * 0.75f, c); }
    else if (!strcmp(f, "lune")) { fillCircle(x, y, r * 0.85f, c); fillCircle(x + r * 0.42f, y - r * 0.25f, r * 0.62f, WITHA(c, 0)); }
    else if (!strcmp(f, "plume")) { fillEllipse(x, y, r * 0.38f, r, 0.5f, c); }
    else if (!strcmp(f, "fleur")) { for (int k = 0; k < 5; k++) { float a = k * TAU / 5 - PI / 2; fillCircle(x + cosf(a) * r * 0.5f, y + sinf(a) * r * 0.5f, r * 0.45f, c); } }
    else if (!strcmp(f, "bouclier")) { float xs[5] = {x - r * 0.8f, x + r * 0.8f, x + r * 0.8f, x, x - r * 0.8f}, ys[5] = {y - r * 0.85f, y - r * 0.85f, y + r * 0.1f, y + r, y + r * 0.1f}; fillPoly(xs, ys, 5, x, y, c); }
    else if (!strcmp(f, "montagne")) { tri(x - r, y + r * 0.7f, c, x + r, y + r * 0.7f, c, x, y - r, c); }
    else starShape(x, y, r, c);
}
/* un badge : une médaille ronde (la couleur de son type), la forme en relief, un reflet */
static void badgeDraw(int i, float x, float y, float r, int gagne) {
    Badge *b = &BADGES[i];
    Col c1 = gagne ? cmCol(b->couleur) : HEX(0xb9b0bd), c2 = gagne ? cmCol(b->couleur2) : HEX(0xd8d0db);
    fillCircle(x, y + r * 0.08f, r + 3, SHADE(c1, -0.55f));
    fillCircle(x, y, r + 3, INK); fillCircle(x, y, r, SHADE(c1, -0.15f)); fillCircle(x, y, r * 0.84f, c2);
    if (strcmp(b->forme, "lune")) { badgeForme(b->forme, x + 1.5f, y + 2.5f, r * 0.62f, SHADE(c1, -0.4f)); badgeForme(b->forme, x, y, r * 0.62f, c1); }
    else { fillCircle(x + 1.5f, y + 2.5f, r * 0.53f, SHADE(c1, -0.4f)); fillCircle(x, y, r * 0.53f, c1); fillCircle(x + r * 0.26f, y - r * 0.16f, r * 0.42f, c2); }
    if (gagne) { fillEllipse(x - r * 0.38f, y - r * 0.45f, r * 0.24f, r * 0.12f, -0.6f, RGBA(255, 255, 255, 0.75f));
        float s = 0.5f + 0.5f * sinf(gTime * 3 + i); starShape(x + r * 0.62f, y - r * 0.62f, 6 + 3 * s, WITHA(CREAM, 0.6f + 0.4f * s)); }
    else text("?", x, y + 2, r * 0.9f, CREAM, 1, 0, INK);
    gflush();
}

/* ---------------------------------------------------------------- où est chaque zone à l'écran (calculé une fois par image) */
#define CZX 40
#define CZY 160
#define CZW 800
#define CZH 530
static struct { unsigned char vu[CM_MAX], aff[CM_MAX]; float x[CM_MAX], y[CM_MAX]; } CMP;
static int cmVu(int i) { return i >= 0 && i < CM.n && CMP.vu[i]; }
static int cmAff(int i) { return i >= 0 && i < CM.n && CMP.aff[i]; }
static void cmPos(int i, float *x, float *y) { *x = CMP.x[i]; *y = CMP.y[i]; }
static void cmPreparer(void) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < CM.n; i++) CMP.vu[i] = (unsigned char)cmVisitee(i);
    for (int i = 0; i < CM.n; i++) { CMP.aff[i] = (unsigned char)cmVisible(i);
        if (CMP.aff[i]) { x0 = fminf(x0, CM.z[i].x); y0 = fminf(y0, CM.z[i].y); x1 = fmaxf(x1, CM.z[i].x); y1 = fmaxf(y1, CM.z[i].y); } }
    if (x0 > x1) { x0 = y0 = 0; x1 = y1 = 1; }
    float k = fminf((CZW - 110) / fmaxf(1, x1 - x0), (CZH - 110) / fmaxf(1, y1 - y0)); if (k > 1.6f) k = 1.6f;
    for (int i = 0; i < CM.n; i++) { CMP.x[i] = CZX + CZW / 2.f + (CM.z[i].x - (x0 + x1) / 2) * k; CMP.y[i] = CZY + CZH / 2.f + (CM.z[i].y - (y0 + y1) / 2) * k; }
}
static void cmCompte(int i, int *vus, int *pris) { *vus = *pris = 0; for (int k = 0; k < CM.z[i].nesp; k++) { *vus += P.vus[CM.z[i].esp[k]] != 0; *pris += P.attrapes[CM.z[i].esp[k]] != 0; } }
static int voyagePossible(char *pourquoi, size_t n) {
    if (!CM.voyageType[0] || cmVoleur() >= 0) return 1;       /* « voyageType » vide : pas besoin d'Animone pour voyager */
    int t = typeIdx(CM.voyageType); snprintf(pourquoi, n, "Pour voyager, il faut un Animone %s en forme dans ton équipe.", t >= 0 ? TYPES[t].nom : CM.voyageType); return 0;
}
/* la carte où mène la quête suivie (quetes3d.h), sinon la première en cours */
static const char *q3CarteBut(int i); static int q3Suivie(void); static cJSON *q3J(void);
static const char *cmQuete(void) {
    histoireCharger();
    if (q3J()) { int s = q3Suivie(); return s >= 0 ? q3CarteBut(s) : ""; }
    for (int i = 0; i < NQU; i++) if (!QU[i].tuto && queteEtat(i) == 1) { int k = queteEtape(&QU[i]); if (k < QU[i].net && QU[i].et[k].carte[0]) return QU[i].et[k].carte; }
    return "";
}
static float ongletX(int k) { return CM.nreg > 3 ? 40 + k * 246 : 260 + k * 250; }      /* 4 régions et plus : tout tient sur la ligne */
static void carteMondeMaj(float dt) {
    CM.t += dt; if (CM.msgT > 0) CM.msgT -= dt;
    cmPreparer(); e2Toile(); X2 += (W - 1280) / 2.f * K2; e2Entrees();
    if (DIN.back || DIN.menu || tapIn(50, 20, 170, 56)) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_CARTE); return; }
    for (int k = 0; k < CM.nreg; k++) if (cmRegionVue(CM.reg[k].id) && tapIn(ongletX(k), 98, 236, 50) && CM.reg[k].id != CM.region) { cmRegionVers(CM.reg[k].id); return; }
    if (DIN.lb || DIN.rb) { int d = DIN.rb ? 1 : -1, cur = 0; for (int k = 0; k < CM.nreg; k++) if (CM.reg[k].id == CM.region) cur = k;
        for (int s = 1; s < CM.nreg; s++) { int k = (cur + d * s + CM.nreg * 4) % CM.nreg; if (cmRegionVue(CM.reg[k].id)) { cmRegionVers(CM.reg[k].id); sfx_move(); break; } } }
    cmPreparer(); if (CM.sel < 0) return;
    int dx = DIN.right - DIN.left, dy = DIN.down - DIN.up;
    if (dx || dy) {          /* la zone la plus proche dans cette direction */
        float sx, sy; cmPos(CM.sel, &sx, &sy); int best = -1; float bd = 1e9f;
        for (int i = 0; i < CM.n; i++) { if (i == CM.sel || !cmAff(i)) continue;
            float x, y; cmPos(i, &x, &y); float vx = x - sx, vy = y - sy, av = vx * dx + vy * dy; if (av <= 8) continue;
            float d = vx * vx + vy * vy - av * av * 0.6f; if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { CM.sel = best; }
    }
    if (DIN.tap) for (int i = 0; i < CM.n; i++) if (cmAff(i)) { float x, y; cmPos(i, &x, &y); if (fabsf(DIN.tx - x) < 34 && fabsf(DIN.ty - y) < 34) CM.sel = i; }
    int veut = DIN.ok || tapIn(900, 616, 340, 60);
    if (veut && cmEscale(CM.sel) && cmVu(CM.sel) && cmMontree(C.id) != CM.sel) {
        ZoneM *z = &CM.z[CM.sel]; char pq[120], b[120];
        if (!voyagePossible(pq, sizeof pq)) { cmDire(pq); return; }
        int v = cmVoleur(); snprintf(b, sizeof b, v >= 0 ? "%s t'emporte jusqu'à %s !" : "%sEn route pour %s !", v >= 0 ? P.equipe[v].surnom : "", z->nom);
        MN.page = PG_AUCUNE; M.monture = 0;
        if (z->ax >= 0) { mondeEntrer(z->carte, z->ax + .5f, z->ay + .5f); if (C.bloque[z->ay][z->ax]) voyager(z->carte); }
        else voyager(z->carte);
        P.x = M.x; P.z = M.z; sauvegarder(); infoBreve(b); return;
    }
    if (veut && !cmVu(CM.sel)) cmDire("Tu n'y es encore jamais allé.");
}
/* ---- les icônes des zones : un petit dessin dans un rond de la couleur de la zone */
static void icoMaison(float x, float y, float s, Col toit) {
    fillRect(x - s * 0.42f, y - s * 0.05f, s * 0.84f, s * 0.5f, CREAM);
    tri(x - s * 0.55f, y - s * 0.05f, toit, x + s * 0.55f, y - s * 0.05f, toit, x, y - s * 0.6f, toit);
    fillRect(x - s * 0.1f, y + s * 0.15f, s * 0.2f, s * 0.3f, DOUX2);
}
static void iconeZone(const char *ic, float x, float y, float s) {
    if (!strcmp(ic, "village") || !strcmp(ic, "ville")) { icoMaison(x - s * 0.22f, y + s * 0.08f, s * 0.7f, HEX(0xff8fb8)); icoMaison(x + s * 0.28f, y - s * 0.02f, s * 0.6f, HEX(0x7fb6ff)); }
    else if (!strcmp(ic, "port")) { icoMaison(x - s * 0.15f, y - s * 0.05f, s * 0.7f, HEX(0x7fb6ff)); fillEllipse(x, y + s * 0.42f, s * 0.7f, s * 0.14f, 0, HEX(0x5fa8e8)); }
    else if (!strcmp(ic, "foret")) { for (int k = -1; k <= 1; k++) tri(x + k * s * 0.38f - s * 0.28f, y + s * 0.35f, HEX(0x3f8a42), x + k * s * 0.38f + s * 0.28f, y + s * 0.35f, HEX(0x3f8a42), x + k * s * 0.38f, y - s * 0.5f + (k ? s * 0.12f : 0), HEX(0x5fae5a)); }
    else if (!strcmp(ic, "foret-morte")) { for (int k = -1; k <= 1; k++) { float bx = x + k * s * 0.36f; fillRect(bx - s * 0.04f, y - s * 0.45f, s * 0.08f, s * 0.8f, HEX(0x5a4a5a)); tri(bx, y - s * 0.2f, HEX(0x5a4a5a), bx + s * 0.22f, y - s * 0.42f, HEX(0x5a4a5a), bx + s * 0.04f, y - s * 0.12f, HEX(0x5a4a5a)); } }
    else if (!strcmp(ic, "grotte") || !strcmp(ic, "mine")) { fillEllipse(x, y + s * 0.05f, s * 0.68f, s * 0.5f, 0, !strcmp(ic, "mine") ? HEX(0x7a6a5a) : HEX(0x8d8170)); fillEllipse(x, y + s * 0.18f, s * 0.3f, s * 0.3f, 0, HEX(0x2e2233));
        if (!strcmp(ic, "mine")) { fillRect(x - s * 0.38f, y - s * 0.2f, s * 0.76f, s * 0.08f, HEX(0xc48a5a)); } }
    else if (!strcmp(ic, "plage") || !strcmp(ic, "desert")) { fillEllipse(x, y + s * 0.22f, s * 0.7f, s * 0.25f, 0, HEX(0xf2dc9b)); fillCircle(x + s * 0.28f, y - s * 0.28f, s * 0.22f, SUN); }
    else if (!strcmp(ic, "lac")) { fillEllipse(x, y, s * 0.7f, s * 0.42f, 0, HEX(0x7fc8ff)); fillEllipse(x - s * 0.2f, y - s * 0.1f, s * 0.2f, s * 0.06f, 0, RGBA(255, 255, 255, 0.8f)); }
    else if (!strcmp(ic, "marais")) { fillEllipse(x, y + s * 0.1f, s * 0.7f, s * 0.38f, 0, HEX(0x7aa07a)); for (int k = -1; k <= 1; k++) fillRect(x + k * s * 0.25f, y - s * 0.4f, s * 0.05f, s * 0.45f, HEX(0x5a7a4a)); }
    else if (!strcmp(ic, "ligue") || !strcmp(ic, "chateau")) { starShape(x, y, s * 0.55f, SUN); }
    else if (!strcmp(ic, "montagne") || !strcmp(ic, "neige")) { tri(x - s * 0.7f, y + s * 0.4f, HEX(0x9a8a78), x + s * 0.7f, y + s * 0.4f, HEX(0x9a8a78), x, y - s * 0.6f, HEX(0xbcae9c)); tri(x - s * 0.18f, y - s * 0.32f, CREAM, x + s * 0.18f, y - s * 0.32f, CREAM, x, y - s * 0.6f, CREAM); }
    else if (!strcmp(ic, "volcan")) { tri(x - s * 0.7f, y + s * 0.4f, HEX(0x6a5048), x + s * 0.7f, y + s * 0.4f, HEX(0x6a5048), x, y - s * 0.5f, HEX(0x8a6a58)); fillCircle(x, y - s * 0.5f, s * 0.16f, HEX(0xff7a2a)); }
    else if (!strcmp(ic, "usine")) { fillRect(x - s * 0.55f, y - s * 0.05f, s * 1.1f, s * 0.5f, HEX(0x8a8ca8)); fillRect(x + s * 0.2f, y - s * 0.6f, s * 0.18f, s * 0.6f, HEX(0x6a6c88));
        for (int k = 0; k < 2; k++) tri(x - s * 0.55f + k * s * 0.38f, y - s * 0.05f, HEX(0x6a6c88), x - s * 0.17f + k * s * 0.38f, y - s * 0.05f, HEX(0x6a6c88), x - s * 0.17f + k * s * 0.38f, y - s * 0.32f, HEX(0x6a6c88)); }
    else if (!strcmp(ic, "cimetiere")) { for (int k = -1; k <= 1; k += 2) { fillRRect(x + k * s * 0.28f - s * 0.18f, y - s * 0.3f, s * 0.36f, s * 0.66f, s * 0.16f, HEX(0xa8a0b0)); } fillRect(x - s * 0.04f, y - s * 0.5f, s * 0.08f, s * 0.5f, HEX(0x6a6070)); fillRect(x - s * 0.16f, y - s * 0.38f, s * 0.32f, s * 0.08f, HEX(0x6a6070)); }
    else if (!strcmp(ic, "ile")) { fillEllipse(x, y + s * 0.15f, s * 0.7f, s * 0.3f, 0, HEX(0x7fc8ff)); fillEllipse(x, y + s * 0.05f, s * 0.38f, s * 0.2f, 0, HEX(0xf2dc9b)); fillRect(x - s * 0.03f, y - s * 0.45f, s * 0.06f, s * 0.5f, HEX(0x8a5a32)); fillEllipse(x, y - s * 0.45f, s * 0.3f, s * 0.12f, 0, HEX(0x5fae5a)); }
    else if (!strcmp(ic, "secret")) { starShape(x, y, s * 0.42f, HEX(0xb49bff)); starShape(x + s * 0.38f, y - s * 0.32f, s * 0.18f, CREAM); starShape(x - s * 0.36f, y + s * 0.3f, s * 0.14f, CREAM); }
    else if (!strcmp(ic, "tour")) { fillRect(x - s * 0.2f, y - s * 0.4f, s * 0.4f, s * 0.85f, HEX(0xb7a8d8)); tri(x - s * 0.3f, y - s * 0.4f, HEX(0x8a7ab8), x + s * 0.3f, y - s * 0.4f, HEX(0x8a7ab8), x, y - s * 0.75f, HEX(0x8a7ab8)); }
    else { fillRRect(x - s * 0.6f, y - s * 0.12f, s * 1.2f, s * 0.24f, s * 0.12f, HEX(0xd8b98a)); for (int k = -1; k <= 1; k++) fillRect(x + k * s * 0.3f - s * 0.06f, y - s * 0.03f, s * 0.12f, s * 0.06f, CREAM); }      /* un chemin */
}
static const char *iconeNom(const char *ic, int arene) {
    if (arene) return "Ville avec une arène";
    static const char *K[][2] = {{"village", "Ville"}, {"ville", "Ville"}, {"port", "Port"}, {"foret", "Forêt"}, {"foret-morte", "Forêt sombre"}, {"grotte", "Grotte"}, {"mine", "Mine"},
        {"plage", "Plage"}, {"desert", "Désert"}, {"lac", "Lac"}, {"marais", "Marais"}, {"ligue", "Lieu d'exploits"}, {"chateau", "Château"}, {"montagne", "Montagne"}, {"neige", "Montagne enneigée"},
        {"volcan", "Volcan"}, {"usine", "Usine"}, {"cimetiere", "Cimetière"}, {"ile", "Île"}, {"secret", "Lieu secret"}, {"tour", "Tour"}};
    for (unsigned k = 0; k < sizeof K / sizeof *K; k++) if (!strcmp(ic, K[k][0])) return K[k][1];
    return "Chemin";
}
/* ---- la carte en paysage (atelier → Thème → Les effets) : une île de la couleur de la région, posée sur la mer,
   avec autour de chaque zone ce qu'on y trouve (arbres, montagnes, eau, dunes, maisons), des chemins qui serpentent
   et une rose des vents. Si la région a une image (monde.json → regions → image), on la pose à la place du dessin. */
static unsigned zhash(int i, int k) { unsigned h = (unsigned)(i * 2654435761u) ^ (unsigned)(k * 40503u); h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; return h; }
static float zh01(int i, int k) { return (zhash(i, k) & 1023) / 1023.f; }
static void paysArbre(float x, float y, float s, Col c) {
    fillEllipse(x, y + s * 0.5f, s * 0.5f, s * 0.16f, 0, RGBA(40, 50, 30, 0.18f));
    fillRect(x - s * 0.07f, y, s * 0.14f, s * 0.45f, HEX(0x7a5a3a)); fillCircle(x, y - s * 0.1f, s * 0.42f, SHADE(c, -0.25f)); fillCircle(x - s * 0.06f, y - s * 0.16f, s * 0.34f, c);
}
static void paysMont(float x, float y, float s, Col c, Col cime) {
    tri(x - s, y, SHADE(c, -0.2f), x + s, y, SHADE(c, -0.2f), x, y - s * 1.25f, c);
    tri(x, y - s * 1.25f, SHADE(c, -0.35f), x + s, y, SHADE(c, -0.35f), x + s * 0.15f, y, SHADE(c, -0.35f));
    tri(x - s * 0.33f, y - s * 0.83f, cime, x + s * 0.33f, y - s * 0.83f, cime, x, y - s * 1.25f, cime);
}
static void paysageCarte(int ri) {
    if (CM.reg[ri].image[0]) {      /* une image dessinée pour la région : elle remplit le cadre */
        static Tex2 im[6]; static char lue[6][40];
        if (strcmp(lue[ri], CM.reg[ri].image)) { char n[80]; snprintf(n, sizeof n, "fonds/%s.png", CM.reg[ri].image); im[ri] = loadTex(n, NULL, NULL); snprintf(lue[ri], 40, "%s", CM.reg[ri].image); }
        if (im[ri].tex) {
            float e = fmaxf((float)CZW / im[ri].w, (float)CZH / im[ri].h); int sw = (int)(CZW / e), sh = (int)(CZH / e);
            texDessiner(im[ri], (im[ri].w - sw) / 2, (im[ri].h - sh) / 2, sw, sh, CZX, CZY, CZW, CZH, 1, HEX(0xffffff));
            strokeRRect(CZX, CZY, CZW, CZH, 30, 4, INK); return;
        }
    }
    /* la mer, et ses vaguelettes */
    fillRRect(CZX - 4, CZY - 4, CZW + 8, CZH + 8, 34, INK);
    gradRRect(CZX, CZY, CZW, CZH, 30, HEX(0x9fd7ef), HEX(0x6fb8de));
    for (int k = 0; k < 26; k++) { float wx = CZX + 30 + zh01(k, 1) * (CZW - 60), wy = CZY + 24 + zh01(k, 2) * (CZH - 48) + sinf(CM.t * 1.2f + k) * 2;
        for (int q = 0; q < 2; q++) fillEllipseArc(wx + q * 14, wy, 8, 4, 0, PI, TAU, RGBA(255, 255, 255, 0.45f)); }
    fin2D(); glEnable(GL_SCISSOR_TEST); glScissor((int)(X2 + CZX * K2), ECR_H - (int)(Y2 + (CZY + CZH) * K2), (int)(CZW * K2), (int)(CZH * K2));     /* l'île ne sort pas du cadre */
    /* l'île : un gros rond doux sous chaque zone (le contour d'abord, puis le sable, puis l'herbe) */
    Col terre = SHADE(cmCol(CM.reg[ri].coul), 0.1f), sable = HEX(0xf2e2b0);
    for (int pass = 0; pass < 3; pass++) for (int i = 0; i < CM.n; i++) if (cmAff(i)) {
        float x, y; cmPos(i, &x, &y); float r = 64 + zh01(i, 3) * 22;
        float ox = (zh01(i, 4) - 0.5f) * 20, oy = (zh01(i, 5) - 0.5f) * 14;
        if (pass == 0) fillCircle(x + ox, y + oy + 4, r + 14, SHADE(sable, -0.35f));
        else if (pass == 1) fillCircle(x + ox, y + oy, r + 10, sable);
        else fillCircle(x + ox, y + oy, r, terre);
    }
    for (int i = 0; i < CM.n; i++) if (cmAff(i)) for (int q = 0; q < CM.z[i].nliens; q++) {   /* la terre entre deux zones voisines */
        int k = CM.z[i].liens[q]; if (!cmAff(k)) continue;
        float ax, ay, bx, by; cmPos(i, &ax, &ay); cmPos(k, &bx, &by);
        for (int s = 1; s < 6; s++) { float t = s / 6.f; fillCircle(ax + (bx - ax) * t, ay + (by - ay) * t, 46, terre); }
    }
    /* ce qu'on trouve autour de chaque zone */
    for (int i = 0; i < CM.n; i++) if (cmAff(i)) {
        float x, y; cmPos(i, &x, &y); const char *ic = CM.z[i].icone; float a = cmVu(i) ? 1.f : 0.45f;
        for (int k = 0; k < 5; k++) {
            float an = zh01(i, 10 + k) * TAU, d = 40 + zh01(i, 20 + k) * 22, px = x + cosf(an) * d * 1.25f, py = y + sinf(an) * d * 0.8f, s = 14 + zh01(i, 30 + k) * 8;
            GA = a;
            if (!strcmp(ic, "foret") || !strcmp(ic, "route")) { if (!strcmp(ic, "foret") || k < 2) paysArbre(px, py, s, !strcmp(ic, "foret") ? HEX(0x4f9a4c) : HEX(0x6cb35a)); }
            else if (!strcmp(ic, "foret-morte") || !strcmp(ic, "cimetiere")) paysArbre(px, py, s, HEX(0x7a6a72));
            else if (!strcmp(ic, "montagne") || !strcmp(ic, "neige") || !strcmp(ic, "grotte") || !strcmp(ic, "mine")) { if (k < 3) paysMont(px, py + s * 0.6f, s * 1.1f, !strcmp(ic, "neige") ? HEX(0xc8d4e0) : HEX(0xa89880), CREAM); }
            else if (!strcmp(ic, "volcan")) { if (k < 2) paysMont(px, py + s * 0.6f, s * 1.2f, HEX(0x7a5a4a), HEX(0xff7a3a)); }
            else if (!strcmp(ic, "lac") || !strcmp(ic, "plage") || !strcmp(ic, "port") || !strcmp(ic, "ile")) { if (k < 2) { fillEllipse(px, py, s * 1.6f, s * 0.8f, 0, HEX(0x7fc8ff)); fillEllipse(px - s * 0.4f, py - s * 0.2f, s * 0.5f, s * 0.12f, 0, RGBA(255, 255, 255, 0.7f)); } }
            else if (!strcmp(ic, "desert")) { fillEllipseArc(px, py + s * 0.3f, s * 1.3f, s * 0.55f, 0, PI, TAU, HEX(0xe8c878)); }
            else if (!strcmp(ic, "marais")) { fillEllipse(px, py, s * 1.3f, s * 0.6f, 0, HEX(0x6f9a72)); fillRect(px - 1, py - s * 0.9f, 2.5f, s * 0.8f, HEX(0x4f6a4a)); }
            else if (!strcmp(ic, "village") || !strcmp(ic, "ville") || !strcmp(ic, "usine")) { if (k < 3) icoMaison(px, py, s * 0.9f, k == 1 ? HEX(0x7fb6ff) : HEX(0xe8795a)); }
            else if (k < 2) paysArbre(px, py, s * 0.9f, HEX(0x6cb35a));
            GA = 1;
        }
    }
    /* les chemins : de petits tirets qui serpentent */
    for (int i = 0; i < CM.n; i++) if (cmAff(i)) for (int q = 0; q < CM.z[i].nliens; q++) {
        int k = CM.z[i].liens[q]; if (!cmAff(k) || k < i) continue;
        float ax, ay, bx, by; cmPos(i, &ax, &ay); cmPos(k, &bx, &by);
        float mx = (ax + bx) / 2, my = (ay + by) / 2, nx = -(by - ay), ny = bx - ax, nl = sqrtf(nx * nx + ny * ny) + 0.01f, b = (zh01(i * 31 + k, 7) - 0.5f) * 0.5f;
        float cx = mx + nx / nl * b * nl * 0.4f, cy = my + ny / nl * b * nl * 0.4f;
        float d = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); int n = (int)(d / 11);
        for (int s = 1; s < n; s += 2) {
            float t0 = (float)s / n, t1 = (float)(s + 1) / n;
            float x0 = (1 - t0) * (1 - t0) * ax + 2 * (1 - t0) * t0 * cx + t0 * t0 * bx, y0 = (1 - t0) * (1 - t0) * ay + 2 * (1 - t0) * t0 * cy + t0 * t0 * by;
            float x1 = (1 - t1) * (1 - t1) * ax + 2 * (1 - t1) * t1 * cx + t1 * t1 * bx, y1 = (1 - t1) * (1 - t1) * ay + 2 * (1 - t1) * t1 * cy + t1 * t1 * by;
            line(x0, y0, x1, y1, 6, RGBA(110, 80, 50, 0.35f)); line(x0, y0 - 1, x1, y1 - 1, 3.5f, HEX(0xfff2d0));
        }
    }
    fin2D(); glDisable(GL_SCISSOR_TEST); strokeRRect(CZX, CZY, CZW, CZH, 30, 4, INK);
    /* la rose des vents, en bas à gauche */
    { float rx = CZX + 62, ry = CZY + CZH - 62; fillCircle(rx, ry, 34, RGBA(255, 250, 235, 0.85f)); strokeCircle(rx, ry, 34, 3, INK);
      for (int k = 0; k < 4; k++) { float an = k * PI / 2 - PI / 2, c2 = cosf(an), s2 = sinf(an);
          tri(rx + c2 * 30, ry + s2 * 30, k ? INK : HEX(0xe85a5a), rx - s2 * 7, ry + c2 * 7, k ? INK : HEX(0xe85a5a), rx + s2 * 7, ry - c2 * 7, k ? DOUX2 : HEX(0xb83a3a)); }
      text("N", rx, ry - 46, 17, INK, 1, 0, INK); }
    gflush();
}
static void carteDessinerTout(void) {
    cmPreparer(); e2Toile();
    int ri = 0; for (int k = 0; k < CM.nreg; k++) if (CM.reg[k].id == CM.region) ri = k;
    gradRectV(0, 0, W, DH, SHADE(cmCol(CM.reg[ri].coul), 0.25f), SHADE(cmCol(CM.reg[ri].coul), -0.08f));
    enTete("Carte du monde", 44);
    X2 += (W - 1280) / 2.f * K2;          /* un écran plus large : la carte au milieu */
    button(padLab(ACT_RETOUR, "Retour"), 50, 20, 170, 56, 0, GRIS);
    if (!CM.n) { text("La carte n'est pas encore dessinée : l'atelier s'en occupe (onglet « Carte du monde »).", W / 2, DH / 2, 24, DOUX2, 1, 0, INK); return; }
    /* les onglets des régions (seulement celles qu'on a atteintes) */
    int nOng = 0; for (int k = 0; k < CM.nreg; k++) nOng += cmRegionVue(CM.reg[k].id);
    if (nOng > 1) { for (int k = 0; k < CM.nreg; k++) if (cmRegionVue(CM.reg[k].id)) {
        int sel = CM.reg[k].id == CM.region; panelCol(ongletX(k), sel ? 96 : 102, 236, sel ? 54 : 46, 20, sel ? SHADE(cmCol(CM.reg[k].coul), 0.3f) : SHADE(cmCol(CM.reg[k].coul), -0.25f));
        text(CM.reg[k].nom, ongletX(k) + 118, sel ? 123 : 125, 19, INK, 1, 0, INK); } }
    else text(CM.reg[ri].nom, CZX + CZW / 2, 128, 22, DOUX2, 1, 0, INK);
    if (CM.illustree || CM.reg[ri].image[0]) paysageCarte(ri);
    else fillRRect(CZX, CZY, CZW, CZH, 30, RGBA(255, 250, 235, 0.55f));
    /* les chemins entre les zones */
    if (!CM.illustree && !CM.reg[ri].image[0]) for (int i = 0; i < CM.n; i++) if (cmAff(i)) for (int q = 0; q < CM.z[i].nliens; q++) {
        int k = CM.z[i].liens[q]; if (!cmAff(k) || k < i) continue;
        float ax, ay, bx, by; cmPos(i, &ax, &ay); cmPos(k, &bx, &by);
        float d = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); int n = (int)(d / 14);
        for (int s = 1; s < n; s++) { float t = (float)s / n; fillCircle(ax + (bx - ax) * t, ay + (by - ay) * t, 3, RGBA(140, 110, 80, 0.65f)); }
    }
    int ici = cmMontree(C.id); const char *quete = cmQuete(); int iq = quete[0] ? cmMontree(quete) : -1;
    for (int i = 0; i < CM.n; i++) {
        if (!cmAff(i)) continue;
        float x, y; cmPos(i, &x, &y);
        int vis = cmVu(i), sel = i == CM.sel; float r = 28;
        if (sel) { float p = 1 + 0.06f * sinf(CM.t * 5); fillCircle(x, y, (r + 9) * p, FOCUS); }
        if (!vis) {        /* pas encore visitée : un petit nuage et un point d'interrogation */
            for (int k = 0; k < 3; k++) fillCircle(x - 16 + k * 16, y + (k % 2) * 4, 16, RGBA(255, 255, 255, 0.92f));
            text("?", x, y + 2, 24, DOUX, 1, 0, INK); continue;
        }
        fillCircle(x, y + 3, r + 3, SHADE(cmCol(CM.z[i].coul), -0.5f)); fillCircle(x, y, r + 3, INK); fillCircle(x, y, r, cmCol(CM.z[i].coul));
        iconeZone(CM.z[i].icone, x, y + 2, r * 1.2f); gflush();
        int b = CM.z[i].arene[0] ? cmBadge(CM.z[i].arene) : -1;
        if (b >= 0) badgeDraw(b, x + r * 0.78f, y - r * 0.78f, 11, cmBadgeGagne(b));             /* une arène : son badge, gris tant qu'on ne l'a pas */
        if (CM.z[i].nesp) { int v, p; cmCompte(i, &v, &p); if (p >= CM.z[i].nesp) starShape(x - r * 0.8f, y - r * 0.8f, 10, SUN); }
        if (CM.z[i].gardien && !hasDrap(CM.z[i].gCle)) { fillCircle(x - r * 0.85f, y + r * 0.75f, 9, INK); fillCircle(x - r * 0.85f, y + r * 0.75f, 7, HEX(0xff6f6f)); text("!", x - r * 0.85f, y + r * 0.77f, 13, CREAM, 1, 0, INK); }
        if (cmEscale(i) && cmVu(i)) { fillCircle(x + r * 0.85f, y + r * 0.75f, 9, INK); fillCircle(x + r * 0.85f, y + r * 0.75f, 7, SKY); }
        { int t = vsTendance(CM.z[i].carte); float ax = x + r * 0.9f, ay = y - r * 0.8f;      /* l'écosystème et les événements (vivant.h) */
          if (t == 2) { fillCircle(ax, ay, 11, INK); fillCircle(ax, ay, 9, SUN); text("!", ax, ay + 1, 15, INK, 1, 0, INK); }
          else if (t == 1) { tri(ax, ay - 9, INK, ax - 9, ay + 7, INK, ax + 9, ay + 7, INK); tri(ax, ay - 6, HEX(0x6fd66f), ax - 6, ay + 5, HEX(0x6fd66f), ax + 6, ay + 5, HEX(0x6fd66f)); gflush(); }
          else if (t == -1) { tri(ax, ay + 9, INK, ax - 9, ay - 7, INK, ax + 9, ay - 7, INK); tri(ax, ay + 6, HEX(0xff6f6f), ax - 6, ay - 5, HEX(0xff6f6f), ax + 6, ay - 5, HEX(0xff6f6f)); gflush(); } }
        { const char *ou = quete;   /* la quête en cours : un drapeau sur sa zone (le journal) */
          if (ou[0] && iq == i) { float bo = sinf(CM.t * 4) * 3, fx = x + r * 0.2f, fy = y - r - (i == ici ? 52 : 14) + bo;
              fillRect(fx - 2, fy - 30, 4, 34, INK); tri(fx + 2, fy - 30, HEX(0xff6f6f), fx + 2, fy - 12, HEX(0xff6f6f), fx + 24, fy - 21, HEX(0xff6f6f)); gflush();
              starShape(fx + 10, fy - 21, 5, SUN); } }
        if (i == ici) {    /* tu es ici */
            float bo = sinf(CM.t * 5) * 4;
            fillCircle(x, y - r - 24 + bo, 18, PINK); strokeCircle(x, y - r - 24 + bo, 18, 3, INK);
            if (P.n) drawEsp(P.equipe[0].esp, x, y - r - 9 + bo, 31, 0, 1, HEX(0xffffff));
        }
        for (int k = 0; k < EL.vNtous; k++) if (!strcmp(EL.vTous[k][1], CM.z[i].nom) || (EL.vTousIci[k] && i == ici)) {     /* les copains en ligne */
            fillCircle(x + r - 4 - k * 14, y + r + 6, 7, MINT); strokeCircle(x + r - 4 - k * 14, y + r + 6, 7, 2, INK); }
    }
    /* la fiche de la zone choisie : son nom, ce qu'elle est, ses Animones */
    panel(870, 160, 380, 530, 26);
    if (CM.sel < 0 || !cmAff(CM.sel)) return;
    ZoneM *z = &CM.z[CM.sel];
    if (!cmVu(CM.sel)) { text("Zone inconnue", 1060, 210, 28, INK, 1, 0, INK); text("Va l'explorer !", 1060, 250, 22, DOUX2, 1, 0, INK); return; }
    int b = z->arene[0] ? cmBadge(z->arene) : -1;
    fillCircle(912, 208, 30, INK); fillCircle(912, 208, 27, cmCol(z->coul)); iconeZone(z->icone, 912, 210, 32); gflush();
    text(z->nom, 952, 196, z->nom[0] && textW(z->nom, 25) > 280 ? 20 : 25, INK, 0, 0, INK);
    text(iconeNom(z->icone, b >= 0), 952, 226, 17, DOUX2, 0, 0, INK);
    float y = 262; char t[120];
    if (CM.sel == ici) { panelCol(985, y - 14, 150, 28, 12, PINK); text("Tu es ici", 1060, y, 17, INK, 1, 0, INK); y += 32; }
    if (z->info[0]) { int nl = wrapText(z->info, 890, y, 340, 16, DOUX2, 21, -1, 1); y += nl * 21 + 8; }   /* la phrase de la fiche, sur plusieurs lignes */
    if (b >= 0) { int g = cmBadgeGagne(b); badgeDraw(b, 906, y + 12, 16, g);
        snprintf(t, sizeof t, g ? "Arène : badge gagné !" : "Arène : badge à gagner"); text(t, 932, y + 13, 18, g ? HEX(0x3f8a42) : INK, 0, 0, INK); y += 40; }
    int v, p; cmCompte(CM.sel, &v, &p);
    if (z->nesp) { snprintf(t, sizeof t, "Vus %d / %d   Attrapés %d / %d", v, z->nesp, p, z->nesp); text(t, 1060, y, 17, DOUX2, 1, 0, INK); }
    else text("Pas d'Animone sauvage ici.", 1060, y, 17, DOUX2, 1, 0, INK);
    y += 22;
    if (z->nmax) { snprintf(t, sizeof t, "Niveaux %d à %d", z->nmin, z->nmax); panelCol(990, y - 2, 140, 26, 12, PINK);
        text(t, 1060, y + 11, 17, INK, 1, 0, INK); y += 32; }                  /* la force des Animones qu'on risque de croiser */
    static const char *MOMC[] = {"", "jour", "nuit", "pluie", "neige", "pêche", "rare", "date"};
    int maxv = (int)((600 - y) / 80) * 4; if (maxv > 16) maxv = 16;
    for (int k = 0; k < z->nesp && k < maxv; k++) {
        float cx = 922 + (k % 4) * 92, cy = y + 42 + (k / 4) * 80;
        int e = z->esp[k]; int vu = P.vus[e], pr = P.attrapes[e];
        fillRRect(cx - 38, cy - 36, 76, 72, 16, pr ? HEX(0xfff4c8) : RGBA(255, 255, 255, 0.7f));
        if (vu) drawEsp(e, cx, cy + 24, 60, 0, 1, HEX(0xffffff));
        else { drawEsp(e, cx, cy + 24, 60, 0, 0.55f, HEX(0x000000)); text("?", cx, cy - 4, 24, CREAM, 1, 0, INK); }
        if (z->mom[k] && z->mom[k] < 8) { float tw = textW(MOMC[z->mom[k]], 13) + 10; fillRRect(cx - tw / 2, cy + 20, tw, 18, 8, INK); text(MOMC[z->mom[k]], cx, cy + 29, 13, CREAM, 1, 0, INK); }
    }
    if (z->nesp > maxv) { snprintf(t, sizeof t, "et %d autres…", z->nesp - maxv); text(t, 1060, 596, 16, DOUX2, 1, 0, INK); }
    if (z->gardien && z->gEsp >= 0) {
        int battu = hasDrap(z->gCle);
        snprintf(t, sizeof t, battu ? "Gardien : %s (battu !)" : "Gardien : %s", ESP[z->gEsp].nom);
        text(t, 1060, 598, 17, battu ? DOUX2 : INK, 1, 0, INK); }
    if (cmEscale(CM.sel) && cmVu(CM.sel) && CM.sel != ici) {
        char pq[120]; int ok = voyagePossible(pq, sizeof pq);
        button("Voyager ici", 900, 616, 320, 60, !touchMode, ok ? SKY : GRIS);
    } else if (z->nesp && p >= z->nesp) { starShape(940, 646, 18, SUN); text("Zone complète !", 1080, 648, 22, INK, 1, 0, INK); }
}
static void carteMondeDessiner(void) {
    carteDessinerTout(); e2Toile();
    if (CM.msgT > 0) { float w = textW(CM.msg, 22) + 50; GA = clampf(CM.msgT, 0, 1); panelCol((W - w) / 2, DH - 84, w, 46, 18, CREAM); text(CM.msg, W / 2.f, DH - 61, 22, INK, 1, 0, INK); GA = 1; }
}
