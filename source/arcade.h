/* arcade.h — la salle d'arcade (demande de steve, 2026-12-23 ; style cosy et chibi) : cinq jeux de plus sur les bornes de minijeux.h.
   Réglages : contenu/arcade3d.json (atelier → Salle d'arcade ; modèles, salles et images : tools/arcade3d.py) :
     "jeux" : [{"id", "nom", "genre", "aide", "secondes", "pieces", "couleur", "paliers": [bronze, argent, or], "prix": [semaine], …réglages du jeu}]
              dans l'ordre du menu ; un jeu de minijeux.json y a seulement son genre, sa couleur, ses paliers (et "cache": true pour le retirer du menu)
     briques      Casse-nuages : l'Animone renvoie l'étoile et casse les nuages ;
     labyrinthe   Labyrinthe gourmand : manger toutes les baies sans se faire attraper ;
     etoiles      Patrouille des étoiles : une fusée, des météorites, des nuages grognons, un gros boss ;
     gelees       Gelées en cascade : quatre gelées de la même couleur éclatent, les cascades rapportent beaucoup ;
     pince        Pince à peluches : descendre au bon endroit, bien au milieu.
   Comme les autres : à un ou à deux, sur la toile de 1280 x 720 ; JI[p] = le joueur p ; arTR() = au doigt. L'état du jeu en cours est AR.
   Inclus après minijeux.h, qui appelle arcadeDebut / arcadeMaj / arcadeDessiner pour les jeux de AR_ID. */
#pragma once

enum { AR_BRIQUES, AR_LABY, AR_ETOILES, AR_GELEES, AR_PINCE, AR_N };
static const char *AR_ID[AR_N] = {"briques", "labyrinthe", "etoiles", "gelees", "pince"};
#define AR_BH 6
#define AR_BL 12
#define LB_L 19
#define LB_H 13
#define GL_L 6
#define GL_H 13                 /* la rangée 0 est cachée, au-dessus du bocal */
#define PI_N 18
typedef struct { float x, y, r, vy; int esp, sorte, on; } Peluche;
static struct {
    int vies[2], niveau; float invul[2];
    struct { float x, y, vx, vy, t, r; Coul c; } ec[90]; int nec;                       /* les petits éclats */
    struct { float x, y, t; char s[24]; unsigned c; } tx[10]; int ntx;                   /* les « +5 » qui montent */
    float secoue;
    /* Casse-nuages */
    signed char br[AR_BH][AR_BL]; struct { float x, y, vx, vy; int on, qui, colle; } ba[8]; float rx[2], large[2], lent, allure; int casses;
    struct { float x, y; int sorte, on; } bo[8];
    /* Labyrinthe */
    unsigned char lb[LB_H][LB_L]; int reste, plan, suite; float dodo, pause, fruit;
    struct { int cx, cy, dx, dy, vx, vy, esp, etat; float k, t; } en[7];                 /* 0, 1 : les joueurs ; 2 et plus : les gourmands */
    /* Étoiles */
    struct { float x, y, tir, bouc; int force, poudre; } va[2];
    struct { float x, y, vx, vy; int on, qui; } ti[90];                                  /* qui : 0, 1 = un joueur ; 2 = un ennemi */
    struct { float x, y, t, vx, base, flash; int on, sorte, pv, pvmax; } me[26];
    struct { float x, y; int on, sorte; } pr[16]; float vague, bossT; float souffle;
    /* Gelées */
    signed char gl[2][GL_H][GL_L]; float tombe[2][GL_H][GL_L]; int pa[2][2], suiv[2][2], gx[2], rot[2], phase[2], chaine[2], grises[2], sel[2]; float gy[2], att[2], rep[2], bloc[2];
    /* Pince */
    Peluche pe[2][PI_N]; struct { float x, y, vx, sway, vs, ouv, t, glisse; int etat, prise; } pc[2]; int capsule; char lot[40]; int lotN;
} AR;
static cJSON *AR_J; static int arGen = -1;
static cJSON *arJ(void) { if (!AR_J || arGen != contenuGen) { arGen = contenuGen; if (AR_J) cJSON_Delete(AR_J); AR_J = lireJSON("arcade3d.json"); if (!AR_J) AR_J = cJSON_CreateObject(); } return AR_J; }
static cJSON *arFiche(const char *id) { cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(arJ(), "jeux")) if (!strcmp(jstr(it, "id", ""), id)) return it; return NULL; }
static int arcadeIdx(const char *id) { for (int i = 0; i < AR_N; i++) if (!strcmp(AR_ID[i], id)) return i; return -1; }
/* un réglage du jeu en cours */
static float arR(const char *cle, float def, float lo, float hi) { return clampf((float)jnum(arFiche(MJ[MG.jeu].id), cle, def), lo, hi); }
static float arVit(void) { return arR("vitesse", 1, .3f, 3); }
static int arTR(void) { return TACTILE && !MJT.force; }

/* ---------------------------------------------------------------- ce qui fait plaisir : éclats, points qui montent, secousse */
static void arEclat(float x, float y, unsigned c, int n) {
    for (int i = 0; i < n && AR.nec < 90; i++) { float a = mjAlea() * 2 * PI, v = 60 + mjAlea() * 220; int k = AR.nec++;
        AR.ec[k].x = x; AR.ec[k].y = y; AR.ec[k].vx = cosf(a) * v; AR.ec[k].vy = sinf(a) * v - 80; AR.ec[k].t = .4f + mjAlea() * .35f; AR.ec[k].r = 4 + mjAlea() * 6; AR.ec[k].c = C4(c, 1); }
}
static void arMot(float x, float y, unsigned c, const char *f, ...) {
    if (AR.ntx >= 10) { memmove(&AR.tx[0], &AR.tx[1], sizeof AR.tx[0] * 9); AR.ntx = 9; }
    va_list l; va_start(l, f); vsnprintf(AR.tx[AR.ntx].s, sizeof AR.tx[0].s, f, l); va_end(l);
    AR.tx[AR.ntx].x = x; AR.tx[AR.ntx].y = y; AR.tx[AR.ntx].t = 0; AR.tx[AR.ntx++].c = c;
}
static void arPoints(int p, int n, float x, float y) { MG.score[p] += n; if (x > 0) arMot(x, y, p ? 0x2f6fd0 : 0xd8447a, "+%d", n); }
static void arEffetsMaj(float dt) {
    int n = 0; for (int i = 0; i < AR.nec; i++) { AR.ec[i].t -= dt; AR.ec[i].vy += 520 * dt; AR.ec[i].x += AR.ec[i].vx * dt; AR.ec[i].y += AR.ec[i].vy * dt; if (AR.ec[i].t > 0) AR.ec[n++] = AR.ec[i]; }
    AR.nec = n; n = 0; for (int i = 0; i < AR.ntx; i++) { AR.tx[i].t += dt; if (AR.tx[i].t < 1) AR.tx[n++] = AR.tx[i]; }
    AR.ntx = n; AR.secoue = fmaxf(0, AR.secoue - dt * 3);
}
static void vCoeur(float x, float y, float r, unsigned c, float a) { vDisque(x - r * .48f, y - r * .25f, r * .56f, C4(c, a)); vDisque(x + r * .48f, y - r * .25f, r * .56f, C4(c, a));
    lotTri(vx(x - r * .98f), vy(y - r * .02f), vx(x + r * .98f), vy(y - r * .02f), vx(x), vy(y + r), C4(c, a)); }
static void arEffetsDessiner(void) {
    for (int i = 0; i < AR.nec; i++) { Coul c = AR.ec[i].c; c.a = fminf(1, AR.ec[i].t * 3); vDisque(AR.ec[i].x, AR.ec[i].y, AR.ec[i].r * fminf(1, AR.ec[i].t * 3), c); }
    for (int i = 0; i < AR.ntx; i++) { float t = AR.tx[i].t, x = clampf(AR.tx[i].x, 60, VW - 60), y = fmaxf(110, AR.tx[i].y - 50 * t); vTexte(AR.tx[i].s, x + 2, y + 2, 26, 0xffffff); vTexte(AR.tx[i].s, x, y, 26, AR.tx[i].c); }
}
static void arViesDessiner(int p) { for (int i = 0; i < AR.vies[p] && i < 6; i++) vCoeur(MG.deux ? (p ? VW - 260 - i * 34 : 260 + i * 34) : 300 + i * 34, 48, 14, 0xf0567a, 1); }
/* un visage chibi : deux yeux et un sourire (hum : 0 content, 1 grognon, 2 endormi) */
static void vVisage(float x, float y, float s, int hum) {
    Coul e = C4(0x2b2236, 1);
    for (int k = -1; k <= 1; k += 2) { if (hum == 2) vRectR(x + k * s * .32f - s * .13f, y - s * .06f, s * .26f, s * .07f, s * .03f, e); else { vDisque(x + k * s * .32f, y - s * .05f, s * .12f, e); vDisque(x + k * s * .32f + s * .04f, y - s * .1f, s * .045f, C4(0xffffff, 1)); }
        vDisque(x + k * s * .55f, y + s * .18f, s * .11f, C4(0xff8fa8, .7f));
        if (hum == 1) lotTri(vx(x + k * s * .14f), vy(y - s * .2f), vx(x + k * s * .5f), vy(y - s * .4f), vx(x + k * s * .5f), vy(y - s * .28f), e); }
    for (int i = -2; i <= 2; i++) vDisque(x + i * s * .055f, y + s * .2f + (hum == 1 ? .012f : -.012f) * s * i * i, s * .035f, e);
}
static void vNuage(float x, float y, float w, float h, unsigned c, float a) {      /* un petit nuage qui tient dans w x h */
    vRectR(x - w / 2, y - h * .12f, w, h * .55f, h * .27f, C4(c, a)); vDisque(x - w * .2f, y - h * .1f, h * .34f, C4(c, a)); vDisque(x + w * .13f, y - h * .16f, h * .4f, C4(c, a));
}
/* au doigt : la direction du doigt du joueur p (0 si rien), et son doigt posé qui a bougé */
static int arDoigtDir(int p, int *dx, int *dy) {
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && (!MG.deux || (DOIGTS[i].x >= ECR_L / 2.f) == p)) {
        float a = DOIGTS[i].x - DOIGTS[i].x0, b = DOIGTS[i].y - DOIGTS[i].y0; if (a * a + b * b < 900 * MJK * MJK) return 0;
        if (fabsf(a) > fabsf(b)) { *dx = a > 0 ? 1 : -1; *dy = 0; } else { *dx = 0; *dy = b > 0 ? 1 : -1; } return 1; }
    return 0;
}

/* ================================================================ Casse-nuages */
#define BR_W 96.f
#define BR_H 44.f
#define BR_X0 64.f
#define BR_Y0 128.f
#define BR_RY 640.f
static const char *BR_PLAN[6][AR_BH] = {
    {"............", "..11111111..", ".2222*22222.", ".3333333*33.", "..44444444..", "............"},
    {"1..2....2..1", "11.22..22.11", "1*122##22*11", ".33344443 33", "..33*44433..", "....4444...."},
    {"#..........#", ".1.1.11.1.1.", ".1*1.22.1*1.", ".111.22.111.", ".333.44.333.", "..3..**..3.."},
    {"111222333444", "1..2..3..4..", "1*.2*.3*.4*.", "1..2..3..4..", "111222333444", "............"},
    {".....11.....", "...112211...", ".1122**2211.", ".3344##4433.", "...334433...", ".....33....."},
    {"1#1#1#1#1#1#", "222222222222", "3.3.3**3.3.3", ".4.4.44.4.4.", "111*1111*111", "............"}};
static void briquesNiveau(void) {
    AR.casses = 0; for (int y = 0; y < AR_BH; y++) for (int x = 0; x < AR_BL; x++) { char c = BR_PLAN[AR.niveau % 6][y][x]; AR.br[y][x] = c == '#' ? 6 : c == '*' ? 5 : c >= '1' && c <= '4' ? c - '0' : 0; }
    for (int i = 0; i < 8; i++) AR.ba[i].on = AR.bo[i].on = 0;
    AR.ba[0].on = 1; AR.ba[0].colle = 1; AR.ba[0].qui = MG.deux ? AR.niveau & 1 : 0; AR.allure = 1;
}
static void briquesDebut(void) { AR.vies[0] = (int)arR("vies", 3, 1, 6); AR.rx[0] = MG.deux ? VW * .25f : VW / 2; AR.rx[1] = VW * .75f; briquesNiveau(); }
static float briquesDemi(int p) { return (AR.large[p] > 0 ? 130 : 86) * arR("largeur", 1, .5f, 2); }
static void briquesLancer(int i, float a) { float v = 510 * arVit(); AR.ba[i].colle = 0; AR.ba[i].vx = sinf(a) * v; AR.ba[i].vy = -cosf(a) * v; }
static void briquesTouche(int i, int x, int y) {
    int c = AR.br[y][x], p = AR.ba[i].qui; float cx = BR_X0 + (x + .5f) * BR_W, cy = BR_Y0 + (y + .5f) * BR_H;
    static const unsigned K[7] = {0, 0xff9fc0, 0xffd46a, 0x9fe0a8, 0x9cc8ff, 0xffe28a, 0xb8b4c8};
    if (c == 6) { AR.br[y][x] = 4; arEclat(cx, cy, K[6], 4); BRUIT("arcade-dur", sfx_wobble()); return; }
    AR.br[y][x] = 0; arEclat(cx, cy, K[c], 9); BRUIT("arcade-brique", sfx_pop()); arPoints(p, c == 5 ? 3 : 1, c == 5 ? cx : 0, cy);
    if (++AR.casses % 12 == 0) AR.allure = fminf(1.7f, AR.allure * 1.06f);
    if (c == 5) for (int k = 0; k < 8; k++) if (!AR.bo[k].on) { AR.bo[k].on = 1; AR.bo[k].x = cx; AR.bo[k].y = cy; AR.bo[k].sorte = rand() % 4; break; }
}
static void briquesMaj(float dt) {
    for (int p = 0; p <= MG.deux; p++) {
        float d = briquesDemi(p), lo = (MG.deux && p ? VW / 2 : 50) + d, hi = (MG.deux && !p ? VW / 2 : VW - 50) - d, fx, fy;
        if (!MJT.force && mjDoigt(p, MG.deux, &fx, &fy)) AR.rx[p] += clampf(fx - AR.rx[p], -1500 * dt, 1500 * dt); else AR.rx[p] += JI[p].mx * 860 * dt;
        AR.rx[p] = clampf(AR.rx[p], lo, hi); AR.large[p] -= dt;
    }
    AR.lent -= dt; int vivantes = 0;
    for (int i = 0; i < 8; i++) if (AR.ba[i].on) { vivantes++; int q = AR.ba[i].qui;
        if (AR.ba[i].colle) { AR.ba[i].x = AR.rx[q]; AR.ba[i].y = BR_RY - 30; AR.ba[i].vx += dt; if (JI[q].a || AR.ba[i].vx > 4) briquesLancer(i, (mjAlea() - .5f) * .9f); continue; }
        float k = AR.allure * (AR.lent > 0 ? .62f : 1), r = 15; int pas = 1 + (int)(dt * 900 / 12);
        for (int s = 0; s < pas && AR.ba[i].on; s++) { float h = dt / pas * k;
            AR.ba[i].x += AR.ba[i].vx * h; int bx = (int)floorf((AR.ba[i].x + (AR.ba[i].vx > 0 ? r : -r) - BR_X0) / BR_W), by = (int)floorf((AR.ba[i].y - BR_Y0) / BR_H);
            if (bx >= 0 && by >= 0 && bx < AR_BL && by < AR_BH && AR.br[by][bx]) { briquesTouche(i, bx, by); AR.ba[i].vx = -AR.ba[i].vx; AR.ba[i].x += AR.ba[i].vx * h * 2; }
            if (AR.ba[i].x < 50 + r) { AR.ba[i].x = 50 + r; AR.ba[i].vx = fabsf(AR.ba[i].vx); } if (AR.ba[i].x > VW - 50 - r) { AR.ba[i].x = VW - 50 - r; AR.ba[i].vx = -fabsf(AR.ba[i].vx); }
            AR.ba[i].y += AR.ba[i].vy * h; bx = (int)floorf((AR.ba[i].x - BR_X0) / BR_W); by = (int)floorf((AR.ba[i].y + (AR.ba[i].vy > 0 ? r : -r) - BR_Y0) / BR_H);
            if (bx >= 0 && by >= 0 && bx < AR_BL && by < AR_BH && AR.br[by][bx]) { briquesTouche(i, bx, by); AR.ba[i].vy = -AR.ba[i].vy; AR.ba[i].y += AR.ba[i].vy * h * 2; }
            if (AR.ba[i].y < 104 + r) { AR.ba[i].y = 104 + r; AR.ba[i].vy = fabsf(AR.ba[i].vy); }
            for (int p = 0; p <= MG.deux; p++) if (AR.ba[i].vy > 0 && AR.ba[i].y + r > BR_RY && AR.ba[i].y < BR_RY + 22 && fabsf(AR.ba[i].x - AR.rx[p]) < briquesDemi(p) + r) {
                briquesLancer(i, clampf((AR.ba[i].x - AR.rx[p]) / briquesDemi(p), -1, 1) * 1.05f); AR.ba[i].qui = p; AR.ba[i].y = BR_RY - r; BRUIT("arcade-rebond", sfx_move()); }
            if (AR.ba[i].y > VH + 30) { AR.ba[i].on = 0; vivantes--; q = AR.ba[i].x >= VW / 2 && MG.deux;
                if (!vivantes) { AR.vies[0]--; BRUIT("arcade-touche", sfx_faint()); AR.secoue = 1; if (AR.vies[0] <= 0) { mjTerminer(); return; }
                    memset(&AR.ba[i], 0, sizeof AR.ba[i]); AR.ba[i].on = AR.ba[i].colle = 1; AR.ba[i].qui = q; AR.allure = fmaxf(1, AR.allure * .9f); vivantes = 1; } }
        } }
    for (int k = 0; k < 8; k++) if (AR.bo[k].on) { AR.bo[k].y += 190 * dt; if (AR.bo[k].y > VH + 30) AR.bo[k].on = 0;
        for (int p = 0; p <= MG.deux; p++) if (AR.bo[k].on && fabsf(AR.bo[k].y - BR_RY) < 30 && fabsf(AR.bo[k].x - AR.rx[p]) < briquesDemi(p) + 20) { AR.bo[k].on = 0; BRUIT("arcade-bonus", sfx_item());
            static const char *N[4] = {"Plus large !", "Trois étoiles !", "Tout doux…", "Un coeur !"}; arMot(AR.bo[k].x, BR_RY - 60, 0x8a5a2b, "%s", N[AR.bo[k].sorte]);
            if (AR.bo[k].sorte == 0) AR.large[p] = 14; else if (AR.bo[k].sorte == 2) AR.lent = 9; else if (AR.bo[k].sorte == 3) { if (AR.vies[0] < 6) AR.vies[0]++; }
            else { int m = -1; for (int i = 0; i < 8; i++) if (AR.ba[i].on && !AR.ba[i].colle) m = i; if (m >= 0) for (int n = 0, i = 0; i < 8 && n < 2; i++) if (!AR.ba[i].on) { AR.ba[i] = AR.ba[m]; briquesLancer(i, n ? .7f : -.7f); n++; } } } }
    int reste = 0; for (int y = 0; y < AR_BH; y++) for (int x = 0; x < AR_BL; x++) reste += AR.br[y][x] != 0;
    if (!reste) { for (int p = 0; p <= MG.deux; p++) arPoints(p, 15, p ? VW * .75f : MG.deux ? VW * .25f : VW / 2, 330); AR.niveau++; BRUIT("arcade-niveau", sfx_level()); briquesNiveau(); }
}
static void briquesDessiner(void) {
    static const unsigned K[7] = {0, 0xffb3cf, 0xffdc8a, 0xb4e8bc, 0xb8d8ff, 0xfff0b8, 0xc4c0d4}, F[7] = {0, 0xe88ab0, 0xe8b45a, 0x86c892, 0x88b0e8, 0xf0b84a, 0x9a94b0};
    vRectR(34, 92, VW - 68, VH, 26, C4(0xffffff, .35f));
    for (int y = 0; y < AR_BH; y++) for (int x = 0; x < AR_BL; x++) { int c = AR.br[y][x]; if (!c) continue; float cx = BR_X0 + (x + .5f) * BR_W, cy = BR_Y0 + (y + .5f) * BR_H + sinf(MG.t * 2 + x * .7f + y) * 1.5f;
        vNuage(cx, cy + 3, BR_W - 6, BR_H, F[c], 1); vNuage(cx, cy, BR_W - 10, BR_H - 3, K[c], 1);
        if (c == 5) vEtoile(cx, cy, 14, C4(0xf0a030, 1)); else vVisage(cx, cy + 1, 22, c == 6); }
    for (int k = 0; k < 8; k++) if (AR.bo[k].on) { static const unsigned B[4] = {0xb8ecd0, 0xffe28a, 0xc9dcff, 0xffc4d4}; float x = AR.bo[k].x, y = AR.bo[k].y; vDisque(x, y, 23, C4(0x2b2236, 1)); vDisque(x, y, 20, C4(B[AR.bo[k].sorte], 1));
        if (AR.bo[k].sorte == 0) vRectR(x - 14, y - 4, 28, 9, 4, C4(0x3f9a5a, 1)); else if (AR.bo[k].sorte == 1) { vEtoile(x - 6, y + 4, 8, C4(0xe8902c, 1)); vEtoile(x + 6, y - 5, 8, C4(0xe8902c, 1)); } else if (AR.bo[k].sorte == 2) vNuage(x, y, 28, 20, 0x6a8ad0, 1); else vCoeur(x, y, 11, 0xe8506a, 1); }
    for (int p = 0; p <= MG.deux; p++) { float x = AR.rx[p], d = briquesDemi(p), y = BR_RY; vAnimone(MG.esp[p], x, y + 78, 82, 1);
        vRectR(x - d - 3, y - 3, d * 2 + 6, 26, 13, C4(0x2b2236, 1)); vRectR(x - d, y, d * 2, 20, 10, C4(p ? 0x7fc8ff : 0xff9fc0, 1)); vRectR(x - d + 10, y + 3, d * 2 - 20, 5, 2.5f, C4(0xffffff, .6f)); }
    for (int i = 0; i < 8; i++) if (AR.ba[i].on) { float x = AR.ba[i].x, y = AR.ba[i].y; vDisque(x, y, 19, C4(0xfff6d0, .5f)); vEtoile(x, y, 20, C4(0x2b2236, 1)); vEtoile(x, y, 16, C4(0xffd84a, 1)); vVisage(x, y + 1, 10, 0); }
    arViesDessiner(0); if (AR.ba[0].on && AR.ba[0].colle) vPastille(arTR() ? "Touche pour lancer l'étoile !" : "A : lancer l'étoile", VW / 2, 480, 24, 0xffe28a);
}

/* ================================================================ Labyrinthe gourmand */
#define LB_C 44.f
#define LB_X0 (VW / 2 - LB_L * LB_C / 2)
#define LB_Y0 112.f
static const char *LB_PLAN[2][LB_H] = {
    {"###################", "#o.......#.......o#", "#.##.###.#.###.##.#", "#.................#", "#.##.#.#####.#.##.#", "#....#...#...#....#", "####.###.#.###.####",
     "#....#...m...#....#", "#.##.#.#####.#.##.#", "#.................#", "#.##.###.#.###.##.#", "#o.......#.......o#", "###################"},
    {"###################", "#o...#.......#...o#", "#.##.#.##.##.#.##.#", "#.#.............#.#", "#.#.##.##.##.##.#.#", "#.....#.....#.....#", "#.###.#.#m#.#.###.#",
     "#.....#.....#.....#", "#.#.##.##.##.##.#.#", "#.#.............#.#", "#.##.#.##.##.#.##.#", "#o...#.......#...o#", "###################"}};
static int lbMur(int x, int y) { return x < 0 || y < 0 || x >= LB_L || y >= LB_H || LB_PLAN[AR.plan][y][x] == '#'; }
static void lbPlacer(int i, int cx, int cy) { AR.en[i].cx = cx; AR.en[i].cy = cy; AR.en[i].dx = AR.en[i].dy = AR.en[i].vx = AR.en[i].vy = 0; AR.en[i].k = 0; AR.en[i].etat = 0; }
static int lbChasseurs(void) { return (int)clampf(arR("gourmands", 3, 1, 5) + (AR.niveau >= 2) - (AR.niveau == 0 && MG.t < 15 ? 1 : 0), 1, 5); }
static void labyPlaces(void) {
    if (AR.vies[0] > 0) lbPlacer(0, 9, 9); if (MG.deux && AR.vies[1] > 0) lbPlacer(1, 9, 3);
    static const int GX[5] = {9, 8, 10, 7, 11}; for (int i = 0; i < 5; i++) { lbPlacer(2 + i, GX[i], 7); if (lbMur(GX[i], 7)) AR.en[2 + i].cx = 9; AR.en[2 + i].t = i * 2.5f; }
    AR.pause = 1.6f; AR.dodo = 0;
}
static void labyRemplir(void) {
    AR.plan = AR.niveau & 1; AR.reste = 0; AR.fruit = 12;
    for (int y = 0; y < LB_H; y++) for (int x = 0; x < LB_L; x++) { char c = LB_PLAN[AR.plan][y][x]; AR.lb[y][x] = c == '.' ? 1 : c == 'o' ? 2 : 0; AR.reste += AR.lb[y][x] != 0; }
    labyPlaces();
}
static void labyDebut(void) { for (int p = 0; p <= MG.deux; p++) AR.vies[p] = (int)arR("vies", 3, 1, 6); for (int i = 0; i < 5; i++) AR.en[2 + i].esp = mjEspAuHasard(i + 5); labyRemplir(); }
static float lbX(int i) { return LB_X0 + (AR.en[i].cx + AR.en[i].dx * AR.en[i].k + .5f) * LB_C; }
static float lbY(int i) { return LB_Y0 + (AR.en[i].cy + AR.en[i].dy * AR.en[i].k + .5f) * LB_C; }
static void lbAvancer(int i, float d) {      /* le long du couloir ; à chaque case, on choisit */
    if (AR.en[i].vx == -AR.en[i].dx && AR.en[i].vy == -AR.en[i].dy && (AR.en[i].dx || AR.en[i].dy) && i < 2) { AR.en[i].cx += AR.en[i].dx; AR.en[i].cy += AR.en[i].dy; AR.en[i].dx = AR.en[i].vx; AR.en[i].dy = AR.en[i].vy; AR.en[i].k = 1 - AR.en[i].k; }
    for (int tours = 0; tours < 4; tours++) {
        if (AR.en[i].k <= 0 || AR.en[i].k >= 1) {
            if (AR.en[i].k >= 1) { AR.en[i].cx += AR.en[i].dx; AR.en[i].cy += AR.en[i].dy; AR.en[i].k = 0; }
            int cx = AR.en[i].cx, cy = AR.en[i].cy;
            if (i < 2) { if ((AR.en[i].vx || AR.en[i].vy) && !lbMur(cx + AR.en[i].vx, cy + AR.en[i].vy)) { AR.en[i].dx = AR.en[i].vx; AR.en[i].dy = AR.en[i].vy; } }
            else {
                int q = MG.deux && AR.vies[1] > 0 && (AR.vies[0] <= 0 || abs(AR.en[1].cx - cx) + abs(AR.en[1].cy - cy) < abs(AR.en[0].cx - cx) + abs(AR.en[0].cy - cy)), tx = AR.en[q].cx, ty = AR.en[q].cy;
                if (i == 3) { tx += AR.en[q].dx * 4; ty += AR.en[q].dy * 4; }                                    /* le malin vise un peu devant */
                if (fmodf(MG.t + i * 3, 13) < 4 || (i == 4 && abs(tx - cx) + abs(ty - cy) < 4)) { tx = i & 1 ? LB_L : 0; ty = i & 2 ? LB_H : 0; }     /* la pause : chacun dans son coin */
                if (AR.dodo > 0) { tx = cx * 2 - tx; ty = cy * 2 - ty; }
                static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1}; int best = -1; float bd = 1e9f; int hasard = mjAlea() < .18f;
                for (int k = 0; k < 4; k++) { if (lbMur(cx + DX[k], cy + DY[k])) continue; float e = hypotf((float)(cx + DX[k] - tx), (float)(cy + DY[k] - ty)); if (hasard) e = mjAlea();
                    if (DX[k] == -AR.en[i].dx && DY[k] == -AR.en[i].dy && (AR.en[i].dx || AR.en[i].dy)) e += 500; if (e < bd) { bd = e; best = k; } }
                if (best >= 0) { AR.en[i].dx = DX[best]; AR.en[i].dy = DY[best]; } }
            if (lbMur(cx + AR.en[i].dx, cy + AR.en[i].dy) || (!AR.en[i].dx && !AR.en[i].dy)) { AR.en[i].k = 0; return; } }
        float r = 1 - AR.en[i].k; if (d < r) { AR.en[i].k += d; return; } d -= r; AR.en[i].k = 1; }
}
static void labyMaj(float dt) {
    for (int p = 0; p <= MG.deux; p++) { int dx = 0, dy = 0;
        if (fabsf(JI[p].mx) > .4f || fabsf(JI[p].my) > .4f) { if (fabsf(JI[p].mx) > fabsf(JI[p].my)) dx = JI[p].mx > 0 ? 1 : -1; else dy = JI[p].my > 0 ? 1 : -1; } else if (!MJT.force) arDoigtDir(p, &dx, &dy);
        if (dx || dy) { AR.en[p].vx = dx; AR.en[p].vy = dy; } AR.invul[p] -= dt; }
    if (AR.pause > 0) { AR.pause -= dt; return; }
    float v = arVit() * (1 + fminf(.4f, AR.niveau * .08f)); AR.dodo -= dt; AR.fruit -= dt; if (AR.fruit < -9) AR.fruit = 14; if (AR.dodo <= 0) AR.suite = 0;
    for (int p = 0; p <= MG.deux; p++) { if (AR.vies[p] <= 0) continue;
        lbAvancer(p, 6.2f * dt); int cx = AR.en[p].cx + (AR.en[p].k > .5f ? AR.en[p].dx : 0), cy = AR.en[p].cy + (AR.en[p].k > .5f ? AR.en[p].dy : 0), m = AR.lb[cy][cx];
        if (m) { AR.lb[cy][cx] = 0; AR.reste--; arPoints(p, m == 2 ? 5 : 1, 0, 0); if (m == 2) { AR.dodo = arR("sommeil", 7, 2, 15); AR.suite = 0; BRUIT("arcade-dodo", sfx_heal()); arMot(lbX(p), lbY(p) - 20, 0x6a5ae0, "Dodo !"); } else BRUIT("arcade-gomme", sfx_text()); }
        if (AR.fruit < 0 && cx == 9 && cy == 9 && AR.fruit > -9) { AR.fruit = 16; arPoints(p, 15, lbX(p), lbY(p)); BRUIT("arcade-bonus", sfx_item()); } }
    int n = lbChasseurs();
    for (int i = 2; i < 2 + n; i++) { if (AR.en[i].t > 0) { AR.en[i].t -= dt; continue; }
        lbAvancer(i, (AR.dodo > 0 ? 2.4f : 4.8f * v) * dt);
        for (int p = 0; p <= MG.deux; p++) if (AR.vies[p] > 0 && hypotf(lbX(i) - lbX(p), lbY(i) - lbY(p)) < LB_C * .62f) {
            if (AR.dodo > 0) { AR.suite++; arPoints(p, 5 * (AR.suite > 4 ? 4 : AR.suite), lbX(i), lbY(i)); arEclat(lbX(i), lbY(i), 0xb8a8ff, 14); BRUIT("arcade-pouf", sfx_capture()); lbPlacer(i, 9, 7); AR.en[i].t = 4; }
            else if (AR.invul[p] <= 0) { AR.vies[p]--; AR.invul[p] = 2.5f; AR.secoue = 1; BRUIT("arcade-touche", sfx_faint()); arEclat(lbX(p), lbY(p), 0xff9fc0, 16);
                if (AR.vies[0] <= 0 && (!MG.deux || AR.vies[1] <= 0)) { mjTerminer(); return; }
                if (!MG.deux) { labyPlaces(); return; } if (AR.vies[p] > 0) lbPlacer(p, 9, p ? 3 : 9); }
            break; } }
    if (AR.reste <= 0) { AR.niveau++; for (int p = 0; p <= MG.deux; p++) if (AR.vies[p] > 0) arPoints(p, 30, MG.deux ? (p ? 900 : 380) : VW / 2, 360); BRUIT("arcade-niveau", sfx_level()); labyRemplir(); }
}
static void labyDessiner(void) {
    vRectR(LB_X0 - 14, LB_Y0 - 12, LB_L * LB_C + 28, LB_H * LB_C + 24, 26, C4(0x2b2236, 1)); vRectR(LB_X0 - 8, LB_Y0 - 6, LB_L * LB_C + 16, LB_H * LB_C + 12, 22, C4(AR.plan ? 0xe4dcff : 0xe2f6d8, 1));
    unsigned h = AR.plan ? 0x9a84d8 : 0x6fb86a, f = AR.plan ? 0x7a64b8 : 0x4f984e, l = AR.plan ? 0xb8a6ee : 0x92d288;
    for (int pass = 0; pass < 3; pass++) for (int y = 0; y < LB_H; y++) for (int x = 0; x < LB_L; x++) if (lbMur(x, y)) {       /* des haies rondes, reliées entre elles */
        float X = LB_X0 + x * LB_C, Y = LB_Y0 + y * LB_C, e = pass == 2 ? 11 : 4, dy = pass ? -2 : 3; if (pass == 2) { vRectR(X + e, Y + 7, LB_C - 2 * e, 8, 4, C4(l, 1)); continue; }
        Coul c = C4(pass ? h : f, 1); vRectR(X + e, Y + e + dy, LB_C - 2 * e, LB_C - 2 * e, 13, c);
        if (x + 1 < LB_L && lbMur(x + 1, y)) vRect(X + LB_C / 2, Y + e + dy, LB_C, LB_C - 2 * e, c); if (y + 1 < LB_H && lbMur(x, y + 1)) vRect(X + e, Y + LB_C / 2 + dy, LB_C - 2 * e, LB_C, c); }
    for (int y = 0; y < LB_H; y++) for (int x = 0; x < LB_L; x++) if (AR.lb[y][x]) { float X = LB_X0 + (x + .5f) * LB_C, Y = LB_Y0 + (y + .5f) * LB_C;
        if (AR.lb[y][x] == 1) vDisque(X, Y, 5.5f, C4(0xe8508a, 1)); else { float r = 13 + sinf(MG.t * 5) * 2; vDisque(X, Y, r + 3, C4(0x2b2236, 1)); vDisque(X, Y, r, C4(0x7a64f0, 1)); vDisque(X - 4, Y - 5, 4, C4(0xffffff, .8f)); } }
    if (AR.fruit < 0) { float X = LB_X0 + 9.5f * LB_C, Y = LB_Y0 + 9.5f * LB_C; vDisque(X - 7, Y + 4, 9, C4(0xe03a4a, 1)); vDisque(X + 8, Y + 6, 9, C4(0xe03a4a, 1)); vRect(X - 1, Y - 13, 3, 14, C4(0x4f8a3c, 1)); }
    int n = lbChasseurs(); for (int i = 2; i < 2 + n; i++) { float X = lbX(i), Y = lbY(i) + sinf(MG.t * 6 + i) * 2; int dodo = AR.dodo > 0 && (AR.dodo > 2 || fmodf(MG.t, .4f) < .25f);
        static const unsigned K[5] = {0xff8a8a, 0xffb85a, 0x8ad8e8, 0xf0a0e0, 0xb8e07a}; float a = AR.en[i].t > 0 ? .45f : 1;
        vDisque(X, Y, 23, C4(0x2b2236, a)); vDisque(X, Y, 20, C4(dodo ? 0xa8b4f0 : K[i - 2], a)); vAnimone(AR.en[i].esp, X, Y + 17, 36, a); if (dodo) vTexte("z", X + 18, Y - 18 - fmodf(MG.t * 14, 10), 18, 0x4a4ab0); }
    for (int p = 0; p <= MG.deux; p++) { if (AR.vies[p] > 0 && (AR.invul[p] <= 0 || fmodf(MG.t, .2f) < .12f)) { float X = lbX(p), Y = lbY(p); vAnneau(X, Y, 21, 5, C4(p ? 0x3f7fe0 : 0xe8508a, 1)); vAnimone(MG.esp[p], X, Y + 22 - fabsf(sinf(MG.t * 9)) * 3, 46, 1); } arViesDessiner(p); }
    if (AR.pause > 0) vPastille(AR.pause > .5f ? "Prêt ?" : "C'est parti !", VW / 2, LB_Y0 + 7.5f * LB_C, 30, 0xffe28a);
}

/* ================================================================ Patrouille des étoiles */
static void etoilesDebut(void) { for (int p = 0; p <= MG.deux; p++) { AR.vies[p] = (int)arR("vies", 3, 1, 6); AR.va[p].x = 180; AR.va[p].y = MG.deux ? (p ? 500 : 280) : 400; AR.va[p].force = 1; } AR.vague = 1.2f; AR.bossT = arR("boss", 30, 10, 200); }
static void etTir(float x, float y, float vx, float vy, int qui) { for (int i = 0; i < 90; i++) if (!AR.ti[i].on) { AR.ti[i].on = 1; AR.ti[i].x = x; AR.ti[i].y = y; AR.ti[i].vx = vx; AR.ti[i].vy = vy; AR.ti[i].qui = qui; return; } }
static float etRayon(int s) { return s == 3 ? 92 : s == 0 ? 34 : 38; }
static void etPerdu(int i, int p) {
    static const int PTS[4] = {1, 2, 3, 30}; int s = AR.me[i].sorte; AR.me[i].on = 0; arPoints(p, PTS[s], AR.me[i].x, AR.me[i].y); arEclat(AR.me[i].x, AR.me[i].y, s == 0 ? 0xc8a890 : s == 1 ? 0xd0c8f0 : 0xff9fc0, s == 3 ? 40 : 10); BRUIT("arcade-pouf", sfx_pop());
    int n = s == 3 ? 5 : mjAlea() < .5f; for (int k = 0; k < 16 && n > 0; k++) if (!AR.pr[k].on) { AR.pr[k].on = 1; AR.pr[k].x = AR.me[i].x + (s == 3 ? (mjAlea() - .5f) * 160 : 0); AR.pr[k].y = AR.me[i].y + (s == 3 ? (mjAlea() - .5f) * 160 : 0); AR.pr[k].sorte = s == 3 && n == 5 ? 1 : mjAlea() < .1f ? 1 : mjAlea() < .08f ? 2 : 0; n--; }
    if (s == 3) { AR.niveau++; AR.bossT = arR("boss", 30, 10, 200); AR.secoue = 1; BRUIT("arcade-niveau", sfx_level()); }
}
static void etTouche(int p) {
    if (AR.invul[p] > 0) return; AR.invul[p] = 2.2f; AR.secoue = 1;
    if (AR.va[p].bouc > 0) { AR.va[p].bouc = 0; BRUIT("arcade-dur", sfx_wobble()); return; }
    AR.vies[p]--; if (AR.va[p].force > 1) AR.va[p].force--; BRUIT("arcade-touche", sfx_hit(1)); arEclat(AR.va[p].x, AR.va[p].y, 0xffb85a, 18);
}
static void etoilesMaj(float dt) {
    float v = arVit() * (1 + fminf(.6f, MG.t * .004f)); AR.souffle = fmaxf(0, AR.souffle - dt * 1.4f);
    for (int p = 0; p <= MG.deux; p++) { AR.invul[p] -= dt; AR.va[p].bouc -= dt; if (AR.vies[p] <= 0) continue; float fx, fy;
        if (!MJT.force && mjDoigt(p, MG.deux, &fx, &fy) && fy > 130) { AR.va[p].x += clampf(fx + 70 - AR.va[p].x, -900 * dt, 900 * dt); AR.va[p].y += clampf(fy - AR.va[p].y, -900 * dt, 900 * dt); }
        else { AR.va[p].x += JI[p].mx * 520 * dt; AR.va[p].y += JI[p].my * 520 * dt; }
        AR.va[p].x = clampf(AR.va[p].x, 60, VW - 160); AR.va[p].y = clampf(AR.va[p].y, 150, VH - 50);
        AR.va[p].tir -= dt; if (AR.va[p].tir <= 0) { AR.va[p].tir = .2f; float x = AR.va[p].x + 50, y = AR.va[p].y; int f = AR.va[p].force; etTir(x, y - (f == 2 ? 11 : 0), 820, 0, p); if (f >= 2) etTir(x, y + (f == 2 ? 11 : 18), 820, f > 2 ? 110 : 0, p); if (f >= 3) etTir(x, y - 18, 820, -110, p); }
        if (JI[p].a && AR.va[p].poudre >= 12) { AR.va[p].poudre = 0; AR.souffle = 1; AR.secoue = 1; BRUIT("arcade-souffle", sfx_evo()); for (int i = 0; i < 90; i++) if (AR.ti[i].qui == 2) AR.ti[i].on = 0; for (int i = 0; i < 26; i++) if (AR.me[i].on) { AR.me[i].pv -= 12; AR.me[i].flash = .2f; if (AR.me[i].pv <= 0) etPerdu(i, p); } } }
    AR.vague -= dt; if (AR.bossT > 0) AR.bossT -= dt; int boss = 0; for (int i = 0; i < 26; i++) boss |= AR.me[i].on && AR.me[i].sorte == 3;
    if (AR.vague <= 0 || (AR.bossT <= 0 && !boss)) { int s = AR.bossT <= 0 && !boss ? 3 : boss ? 0 : MG.t < 8 ? 0 : rand() % (MG.t < 18 ? 2 : 3), n = s == 1 ? 3 : s == 0 && MG.t > 10 ? 2 : 1; if (s != 3) AR.vague = fmaxf(.55f, 1.5f - MG.t * .01f) * (boss ? 2.2f : 1) / arR("ennemis", 1, .3f, 3);
        float y = 180 + mjAlea() * 440; for (int i = 0; i < 26 && n > 0; i++) if (!AR.me[i].on) { memset(&AR.me[i], 0, sizeof AR.me[i]); AR.me[i].on = 1; AR.me[i].sorte = s; AR.me[i].x = VW + 60 + (s == 1 ? n * 80 : n * 40) + (s == 3 ? 60 : 0); AR.me[i].base = AR.me[i].y = s == 3 ? 400 : s == 0 ? 160 + mjAlea() * 500 : clampf(y, 230, 590); AR.me[i].t = s == 1 ? n * -.35f : 0;
            AR.me[i].vx = -(s == 0 ? 210 + mjAlea() * 140 : s == 1 ? 190 : s == 2 ? 150 : 110) * v; AR.me[i].pv = AR.me[i].pvmax = s == 3 ? (int)((34 + AR.niveau * 14) * (MG.deux ? 1.6f : 1) * arR("force", 1, .3f, 3)) : s == 0 ? 2 : s == 1 ? 1 : 3; n--; } }
    for (int i = 0; i < 26; i++) if (AR.me[i].on) { int s = AR.me[i].sorte; AR.me[i].t += dt; AR.me[i].flash -= dt; AR.me[i].x += AR.me[i].vx * dt;
        if (s == 1) AR.me[i].y = AR.me[i].base + sinf(AR.me[i].t * 3) * 70; if (s == 2) { if (AR.me[i].x < 900 && AR.me[i].t < 6) AR.me[i].x = 900; AR.me[i].y = AR.me[i].base + sinf(AR.me[i].t * 1.7f) * 60; }
        if (s == 3) { if (AR.me[i].x < 1040) AR.me[i].x = 1040; AR.me[i].y = AR.me[i].base + sinf(AR.me[i].t * 1.1f) * 180; }
        float rythme = s == 3 ? 1.15f : 1.9f; if (s >= 2 && AR.me[i].x < VW - 40 && fmodf(AR.me[i].t, rythme) < dt) { int q = MG.deux && AR.vies[1] > 0 && (AR.vies[0] <= 0 || rand() % 2); float a = atan2f(AR.va[q].y - AR.me[i].y, AR.va[q].x - AR.me[i].x), vb = 250 * v; for (int k = s == 3 ? -1 : 0; k <= (s == 3); k++) etTir(AR.me[i].x - 40, AR.me[i].y, cosf(a + k * .3f) * vb, sinf(a + k * .3f) * vb, 2); }
        if (AR.me[i].x < -80) { AR.me[i].on = 0; continue; }
        for (int p = 0; p <= MG.deux; p++) if (AR.vies[p] > 0 && hypotf(AR.me[i].x - AR.va[p].x, AR.me[i].y - AR.va[p].y) < etRayon(s) + 22 && AR.invul[p] <= 0) { etTouche(p); if (s != 3) { AR.me[i].on = 0; arEclat(AR.me[i].x, AR.me[i].y, 0xd0c8f0, 8); break; } } }
    for (int k = 0; k < 90; k++) if (AR.ti[k].on) { AR.ti[k].x += AR.ti[k].vx * dt; AR.ti[k].y += AR.ti[k].vy * dt; if (AR.ti[k].x > VW + 30 || AR.ti[k].x < -30 || AR.ti[k].y < 100 || AR.ti[k].y > VH + 20) { AR.ti[k].on = 0; continue; }
        if (AR.ti[k].qui == 2) { for (int p = 0; p <= MG.deux; p++) if (AR.vies[p] > 0 && AR.invul[p] <= 0 && hypotf(AR.ti[k].x - AR.va[p].x, AR.ti[k].y - AR.va[p].y) < 28) { AR.ti[k].on = 0; etTouche(p); break; } continue; }
        for (int i = 0; i < 26; i++) if (AR.me[i].on && hypotf(AR.ti[k].x - AR.me[i].x, AR.ti[k].y - AR.me[i].y) < etRayon(AR.me[i].sorte) + 6) { AR.ti[k].on = 0; AR.me[i].flash = .08f; if (--AR.me[i].pv <= 0) etPerdu(i, AR.ti[k].qui); break; } }
    for (int k = 0; k < 16; k++) if (AR.pr[k].on) { AR.pr[k].x -= 120 * dt; if (AR.pr[k].x < -30) AR.pr[k].on = 0;
        for (int p = 0; p <= MG.deux; p++) if (AR.vies[p] > 0 && AR.pr[k].on) { float dx = AR.va[p].x - AR.pr[k].x, dy = AR.va[p].y - AR.pr[k].y, d = hypotf(dx, dy); if (d < 130) { AR.pr[k].x += dx * 5 * dt; AR.pr[k].y += dy * 5 * dt; }
            if (d < 44) { AR.pr[k].on = 0; int s = AR.pr[k].sorte; if (s == 0) { arPoints(p, 1, 0, 0); if (AR.va[p].poudre < 12) AR.va[p].poudre++; BRUIT("arcade-etoile", sfx_text()); } else { BRUIT("arcade-bonus", sfx_item()); if (s == 1) { if (AR.va[p].force < 3) AR.va[p].force++; else arPoints(p, 10, AR.va[p].x, AR.va[p].y); } else AR.va[p].bouc = 12; arMot(AR.va[p].x, AR.va[p].y - 40, 0xe8902c, s == 1 ? "Plus fort !" : "Bouclier !"); } } } }
    if (AR.vies[0] <= 0 && (!MG.deux || AR.vies[1] <= 0)) mjTerminer();
}
static void etoilesDessiner(void) {
    for (int i = 0; i < 18; i++) { float t = i / 17.f; Coul a = C4(0x2e2658, 1), b = C4(0x8a6ab8, 1), c = {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1}; vRect(0, VH * i / 18, VW, VH / 18 + 1, c); }
    for (int k = 0; k < 60; k++) { float pr = .3f + (k % 5) * .2f, x = VW - fmodf(MG.t * 160 * pr + k * 211, VW + 20) + 10, y = 100 + (k * 137) % 610; if (k % 9 == 0) vEtoile(x, y, 9 * pr + 3, C4(0xfff0b0, .8f)); else vRect(x, y, 3 * pr + 1, 3 * pr + 1, C4(0xffffff, .5f + .3f * sinf(MG.t * 3 + k))); }
    { float x = VW - fmodf(MG.t * 22, VW + 500) + 200; vDisque(x, 250, 88, C4(0xf0a8c8, .55f)); vDisque(x - 20, 230, 60, C4(0xffc8dc, .4f)); vRectR(x - 150, 246, 300, 16, 8, C4(0xffe0b0, .5f)); }
    for (int k = 0; k < 16; k++) if (AR.pr[k].on) { float x = AR.pr[k].x, y = AR.pr[k].y; if (!AR.pr[k].sorte) vEtoile(x, y, 13, C4(0xffd84a, 1)); else { vDisque(x, y, 22, C4(0xffffff, 1)); vDisque(x, y, 19, C4(AR.pr[k].sorte == 1 ? 0xff9a5a : 0x8ad0ff, 1)); if (AR.pr[k].sorte == 1) vEtoile(x, y, 13, C4(0xfff6e6, 1)); else vCoeur(x, y, 10, 0xffffff, 1); } }
    for (int k = 0; k < 90; k++) if (AR.ti[k].on) { if (AR.ti[k].qui == 2) { vDisque(AR.ti[k].x, AR.ti[k].y, 11, C4(0xffffff, .9f)); vDisque(AR.ti[k].x, AR.ti[k].y, 8, C4(0xff5a7a, 1)); } else vRectR(AR.ti[k].x - 14, AR.ti[k].y - 4, 28, 8, 4, C4(AR.ti[k].qui ? 0x9ad8ff : 0xffd0e4, 1)); }
    for (int i = 0; i < 26; i++) if (AR.me[i].on) { float x = AR.me[i].x, y = AR.me[i].y; int f = AR.me[i].flash > 0;
        if (AR.me[i].sorte == 0) { vDisque(x, y, 35, C4(0x4a3444, 1)); vDisque(x, y, 31, C4(f ? 0xffffff : 0xb08a7a, 1)); vDisque(x - 13, y - 14, 7, C4(0x8a685c, 1)); vDisque(x + 15, y + 14, 8, C4(0x8a685c, 1)); vVisage(x, y, 27, 1); }
        else if (AR.me[i].sorte == 1) { vNuage(x, y + 3, 92, 74, 0x4a4470, 1); vNuage(x, y, 84, 68, f ? 0xffffff : 0xc4bce8, 1); vVisage(x, y + 3, 34, 1); }
        else if (AR.me[i].sorte == 2) { vDisque(x, y - 12, 25, C4(0xbff0ff, .9f)); vVisage(x, y - 12, 22, 1); vRectR(x - 47, y - 5, 94, 30, 15, C4(0x3a2c4c, 1)); vRectR(x - 43, y - 1, 86, 22, 11, C4(f ? 0xffffff : 0xf088b0, 1)); for (int k = -1; k <= 1; k++) vDisque(x + k * 24, y + 10, 5, C4((int)(MG.t * 6 + k) % 2 ? 0xffe28a : 0xffffff, 1)); }
        else { vDisque(x, y, 96, C4(0x3a2c4c, 1)); vDisque(x, y, 90, C4(f ? 0xffffff : 0x8a78d0, 1)); vDisque(x - 24, y - 30, 40, C4(0xffffff, .12f)); for (int k = -1; k <= 1; k++) { lotTri(vx(x + k * 44 - 20), vy(y - 74), vx(x + k * 44 + 20), vy(y - 74), vx(x + k * 44), vy(y - 122), C4(0xffd84a, 1)); vDisque(x + k * 44, y - 122, 8, C4(0xff7a9a, 1)); } vVisage(x - 8, y, 92, 1);
            vRectR(VW / 2 - 204, 92, 408, 22, 11, C4(0x2b2236, 1)); vRectR(VW / 2 - 200, 96, fmaxf(14, 400.f * AR.me[i].pv / (AR.me[i].pvmax ? AR.me[i].pvmax : 1)), 14, 7, C4(0xff7a9a, 1)); } }
    for (int p = 0; p <= MG.deux; p++) { if (AR.vies[p] > 0 && (AR.invul[p] <= 0 || fmodf(MG.t, .2f) < .12f)) { float x = AR.va[p].x, y = AR.va[p].y, f = 18 + 10 * sinf(MG.t * 40);
            lotTri(vx(x - 40), vy(y - 12), vx(x - 40), vy(y + 12), vx(x - 46 - f), vy(y), C4(0xffb03a, 1)); lotTri(vx(x - 40), vy(y - 7), vx(x - 40), vy(y + 7), vx(x - 42 - f * .5f), vy(y), C4(0xfff0a0, 1));
            lotTri(vx(x - 40), vy(y - 34), vx(x - 2), vy(y - 10), vx(x - 40), vy(y), C4(p ? 0x3f7fe0 : 0xd8447a, 1)); lotTri(vx(x - 40), vy(y + 34), vx(x - 2), vy(y + 10), vx(x - 40), vy(y), C4(p ? 0x3f7fe0 : 0xd8447a, 1));
            vRectR(x - 46, y - 21, 88, 42, 21, C4(0x2b2236, 1)); vRectR(x - 43, y - 18, 82, 36, 18, C4(p ? 0x9cd4ff : 0xffb3cf, 1)); vDisque(x + 8, y - 10, 27, C4(0xffffff, 1)); vDisque(x + 8, y - 10, 24, C4(0xc8f0ff, 1)); vAnimone(MG.esp[p], x + 8, y + 14, 46, 1); vDisque(x, y - 22, 6, C4(0xffffff, .8f));
            if (AR.va[p].bouc > 0) vAnneau(x, y, 56, 5, C4(0x9ae0ff, AR.va[p].bouc < 2 ? .4f : .9f)); }
        arViesDessiner(p); float jx = MG.deux ? (p ? VW - 330 : 130) : 130, u = AR.va[p].poudre / 12.f; vRectR(jx, VH - 38, 200, 20, 10, C4(0x1a1430, .8f)); if (u > 0) vRectR(jx + 3, VH - 35, fmaxf(14, 194 * u), 14, 7, C4(0xffd84a, 1)); if (u >= 1) vPastille(arTR() ? "Touche : grande lumière !" : p ? "F : grande lumière !" : "A : grande lumière !", jx + 100, VH - 60, 17, 0xffe28a); }
    if (AR.souffle > 0) vRect(0, 0, VW, VH, C4(0xfffbe0, AR.souffle * .7f));
}

/* ================================================================ Gelées en cascade */
#define GL_C 45.f
static const int GL_RX[4] = {0, 1, 0, -1}, GL_RY[4] = {-1, 0, 1, 0};
static float glX0(int p) { return (MG.deux ? (p ? VW * .75f : VW * .25f) : VW / 2) - GL_L * GL_C / 2; }
#define GL_Y0 (VH - 24 - (GL_H - 1) * GL_C)
static int glLibre(int p, int x, float y) { int y0 = (int)floorf(y), y1 = (int)ceilf(y); if (x < 0 || x >= GL_L || y1 >= GL_H) return 0; if (y1 < 0) return 1; return (y0 < 0 || !AR.gl[p][y0][x]) && !AR.gl[p][y1][x]; }
static int glPaire(int p, int x, float y, int r) { return glLibre(p, x, y) && glLibre(p, x + GL_RX[r], y + GL_RY[r]); }
static int glCouleur(void) { return 1 + rand() % (int)arR("couleurs", 4, 3, 5); }
static void glNouvelle(int p) {
    AR.pa[p][0] = AR.suiv[p][0]; AR.pa[p][1] = AR.suiv[p][1]; AR.suiv[p][0] = glCouleur(); AR.suiv[p][1] = glCouleur(); AR.gx[p] = 2; AR.gy[p] = 0; AR.rot[p] = 0; AR.bloc[p] = 0; AR.phase[p] = 0; AR.chaine[p] = 0;
    if (!glPaire(p, 2, 0, 0) || AR.gl[p][1][2]) {       /* le bocal est plein */
        BRUIT("arcade-perdu", sfx_faint()); if (MG.deux) MG.vainqueur = 2 - p; mjTerminer(); }
}
static void geleesDebut(void) { for (int p = 0; p <= MG.deux; p++) { AR.suiv[p][0] = glCouleur(); AR.suiv[p][1] = glCouleur(); glNouvelle(p); } }
/* une gelée posée en (x, y) tombe jusqu'en bas ; tombe = la distance qui reste à parcourir à l'image */
static void glPoser(int p, int x, float y, int c) { int b = (int)ceilf(y); if (b < 0) b = 0; while (b > 0 && AR.gl[p][b][x]) b--; if (AR.gl[p][b][x]) return; AR.gl[p][b][x] = (signed char)c; AR.tombe[p][b][x] = fmaxf(0, b - y); }
static int glChute(int p) { int n = 0; for (int x = 0; x < GL_L; x++) for (int y = GL_H - 2; y >= 0; y--) if (AR.gl[p][y][x]) { int b = y; while (b + 1 < GL_H && !AR.gl[p][b + 1][x]) b++; if (b != y) { AR.gl[p][b][x] = AR.gl[p][y][x]; AR.tombe[p][b][x] = AR.tombe[p][y][x] + b - y; AR.gl[p][y][x] = 0; AR.tombe[p][y][x] = 0; n++; } } return n; }
static int glEclater(int p) {
    static unsigned char vu[GL_H][GL_L]; memset(vu, 0, sizeof vu); int total = 0, groupes = 0; float cx = 0, cy = 0;
    for (int y = 1; y < GL_H; y++) for (int x = 0; x < GL_L; x++) { int c = AR.gl[p][y][x]; if (!c || c > 5 || vu[y][x]) continue;
        int f[GL_H * GL_L][2], n = 1, t = 0; f[0][0] = x; f[0][1] = y; vu[y][x] = 1;
        while (t < n) { int a = f[t][0], b = f[t++][1]; for (int k = 0; k < 4; k++) { int u = a + GL_RX[k], v = b + GL_RY[k]; if (u < 0 || v < 1 || u >= GL_L || v >= GL_H || vu[v][u] || AR.gl[p][v][u] != c) continue; vu[v][u] = 1; f[n][0] = u; f[n++][1] = v; } }
        if (n < 4) continue;
        static const unsigned K[6] = {0, 0xff8aa8, 0xffd05a, 0x86d890, 0x86b8ff, 0xc49cf4}; groupes++;
        for (int i = 0; i < n; i++) { int a = f[i][0], b = f[i][1]; AR.gl[p][b][a] = 0; float X = glX0(p) + (a + .5f) * GL_C, Y = GL_Y0 + (b - .5f) * GL_C; cx += X; cy += Y; arEclat(X, Y, K[c], 4);
            for (int k = 0; k < 4; k++) { int u = a + GL_RX[k], v = b + GL_RY[k]; if (u >= 0 && v >= 0 && u < GL_L && v < GL_H && AR.gl[p][v][u] == 6) { AR.gl[p][v][u] = 0; arEclat(X, Y, 0xb8b4c8, 3); } } }
        total += n; }
    if (!total) return 0;
    AR.chaine[p]++; int mult = 1 << (AR.chaine[p] > 6 ? 5 : AR.chaine[p] - 1), pts = (total + (groupes - 1) * 4) * mult; arPoints(p, pts, cx / total, cy / total);
    if (AR.chaine[p] > 1) { arMot(cx / total, cy / total - 40, 0xe8642c, "Cascade x%d !", AR.chaine[p]); BRUIT("arcade-cascade", sfx_level()); } else BRUIT("arcade-gelee", sfx_pop());
    if (MG.deux) { int g = total - 4 + (AR.chaine[p] - 1) * 4 + (groupes - 1) * 2, moins = g < AR.grises[p] ? g : AR.grises[p]; AR.grises[p] -= moins; AR.grises[1 - p] += g - moins; if (AR.grises[1 - p] > 18) AR.grises[1 - p] = 18; }
    return total;
}
static void glTourner(int p) {
    int r = (AR.rot[p] + 1) & 3; if (glPaire(p, AR.gx[p], AR.gy[p], r)) { AR.rot[p] = r; BRUIT("arcade-tourne", sfx_move()); return; }
    int d = -GL_RX[r]; if (d && glPaire(p, AR.gx[p] + d, AR.gy[p], r)) { AR.gx[p] += d; AR.rot[p] = r; BRUIT("arcade-tourne", sfx_move()); return; }
    if (glPaire(p, AR.gx[p], AR.gy[p] - 1, r)) { AR.gy[p] -= 1; AR.rot[p] = r; BRUIT("arcade-tourne", sfx_move()); return; }
    r = (r + 1) & 3; if (glPaire(p, AR.gx[p], AR.gy[p], r)) { AR.rot[p] = r; BRUIT("arcade-tourne", sfx_move()); }
}
/* au doigt : quatre boutons à côté du bocal (0 gauche, 1 droite, 2 tourner, 3 descendre) */
static void glBouton(int p, int k, float *x, float *y) { float l = GL_L * GL_C / 2 + (MG.deux ? 80 : 130), c = glX0(p) + GL_L * GL_C / 2; *x = c + (k == 0 || k == 3 ? -l : l); *y = k == 0 || k == 1 ? 600 : 460; }
static void geleesMaj(float dt) {
    for (int p = 0; p <= MG.deux; p++) {
        float mx = JI[p].mx, my = JI[p].my; int a = JI[p].a;
        if (arTR()) { mx = my = 0; a = 0; for (int i = 0; i < 4; i++) if (DOIGTS[i].actif) for (int k = 0; k < 4; k++) { float X, Y; glBouton(p, k, &X, &Y); if (hypotf((DOIGTS[i].x - MJX) / MJK - X, (DOIGTS[i].y - MJY) / MJK - Y) < 62) { if (k == 0) mx = -1; if (k == 1) mx = 1; if (k == 3) my = 1; } }
            if (IN.tap) { float X, Y; for (int k = 0; k < 3; k++) { glBouton(p, k, &X, &Y); if (hypotf(vTapX() - X, vTapY() - Y) < 62) { if (k == 2) a = 1; } } if (fabsf(vTapX() - glX0(p) - GL_L * GL_C / 2) < GL_L * GL_C / 2) a = 1; } }
        int anime = 0; for (int y = 0; y < GL_H; y++) for (int x = 0; x < GL_L; x++) if (AR.tombe[p][y][x] > 0) { AR.tombe[p][y][x] = fmaxf(0, AR.tombe[p][y][x] - 16 * dt); anime = 1; }
        if (AR.phase[p] == 1) {          /* ça tombe, puis ça éclate, puis ça retombe… */
            if (anime) continue; if (AR.att[p] > 0) { AR.att[p] -= dt; continue; }
            if (glChute(p)) continue; if (glEclater(p)) { AR.att[p] = .28f; continue; }
            if (AR.grises[p] > 0 && !AR.chaine[p]) { int n = AR.grises[p] > 6 ? 6 : AR.grises[p], d = rand() % GL_L; AR.grises[p] -= n; for (int i = 0; i < n; i++) if (!AR.gl[p][0][(i + d) % GL_L]) AR.gl[p][0][(i + d) % GL_L] = 6; AR.chaine[p] = 1; glChute(p); continue; }
            glNouvelle(p); if (MG.etat != MJE_JEU) return; continue; }
        AR.rep[p] -= dt; if (fabsf(mx) < .4f) AR.rep[p] = 0; else if (AR.rep[p] <= 0) { int d = mx > 0 ? 1 : -1; if (glPaire(p, AR.gx[p] + d, AR.gy[p], AR.rot[p])) { AR.gx[p] += d; BRUIT("carte-choisir", sfx_text()); } AR.rep[p] = AR.sel[p] == d ? .11f : .2f; AR.sel[p] = d; }
        if (fabsf(mx) < .4f) AR.sel[p] = 0;
        if (a) glTourner(p);
        float v = (1.15f + MG.t * .016f) * arVit(); if (my > .5f) v = 15; float ny = AR.gy[p] + v * dt;
        if (glPaire(p, AR.gx[p], ny, AR.rot[p])) { AR.gy[p] = ny; AR.bloc[p] = 0; }
        else { AR.bloc[p] += dt * (my > .5f ? 4 : 1); if (AR.bloc[p] > .42f) { int x = AR.gx[p], r = AR.rot[p]; float y = AR.gy[p]; if (r == 2) { glPoser(p, x, y + 1, AR.pa[p][1]); glPoser(p, x, y, AR.pa[p][0]); } else { glPoser(p, x, y, AR.pa[p][0]); glPoser(p, x + GL_RX[r], y + GL_RY[r], AR.pa[p][1]); } bruit("arcade-pose"); AR.phase[p] = 1; AR.att[p] = 0; glChute(p); sfx_wobble(); } }
    }
}
static void vGelee(float x, float y, float s, int c, float ecrase) {
    static const unsigned K[7] = {0, 0xff9ab4, 0xffd86a, 0x98e0a0, 0x98c4ff, 0xccaaf8, 0xc4c0d0}, F[7] = {0, 0xd8587c, 0xd89c2c, 0x54a862, 0x4c84d8, 0x8a5cd0, 0x8a869a}; if (c < 1 || c > 6) return;
    float w = s * (1 + ecrase * .16f), h = s * (1 - ecrase * .16f); vRectR(x - w / 2, y - h / 2 + s - h, w, h, s * .4f, C4(F[c], 1)); vRectR(x - w / 2 + 3, y - h / 2 + s - h + 2, w - 6, h - 8, s * .36f, C4(K[c], 1)); vDisque(x - w * .22f, y - h * .24f + s - h, s * .09f, C4(0xffffff, .8f)); vVisage(x, y + 2, s * .62f, c == 6 ? 2 : 0);
}
static void geleesDessiner(void) {
    for (int p = 0; p <= MG.deux; p++) { float X = glX0(p), Y = GL_Y0, W = GL_L * GL_C, H = (GL_H - 1) * GL_C;
        vRectR(X - 16, Y - 14, W + 32, H + 30, 26, C4(0x2b2236, 1)); vRectR(X - 11, Y - 9, W + 22, H + 20, 22, C4(p ? 0x9cc8f4 : 0xffb3cf, 1)); vRectR(X - 3, Y - 3, W + 6, H + 6, 12, C4(0xfff8ee, 1)); for (int x = 0; x < GL_L; x += 2) vRect(X + x * GL_C, Y, GL_C, H, C4(0xf4e6d4, .6f)); vTexte("x", X + 2.5f * GL_C, Y + GL_C * .5f, 30, 0xf0b8c0);
        for (int y = 1; y < GL_H; y++) for (int x = 0; x < GL_L; x++) if (AR.gl[p][y][x]) { float ty = Y + (y - .5f - AR.tombe[p][y][x]) * GL_C; if (ty > Y - 8) vGelee(X + (x + .5f) * GL_C, ty, GL_C - 3, AR.gl[p][y][x], AR.tombe[p][y][x] > 0 ? -.5f : .12f * sinf(MG.t * 3 + x + y)); }
        if (AR.phase[p] == 0) { for (int k = 1; k >= 0; k--) { int r = AR.rot[p]; float gx = AR.gx[p] + (k ? GL_RX[r] : 0), gy = AR.gy[p] + (k ? GL_RY[r] : 0); int b = (int)ceilf(gy), ix = (int)gx; if (b < 0) b = 0;
                while (b + 1 < GL_H && !AR.gl[p][b + 1][ix]) b++; if (r == 0 && k) b--; if (r == 2 && !k) b--; if (b > 0) vAnneau(X + (ix + .5f) * GL_C, Y + (b - .5f) * GL_C, 13, 4, C4(0xb89a80, .6f));
                if (gy > .3f) vGelee(X + (gx + .5f) * GL_C, Y + (gy - .5f) * GL_C, GL_C - 3, AR.pa[p][k], .1f * sinf(MG.t * 8)); } }
        float sx = X + W + (MG.deux ? 66 : 90), sy = Y + 66; vRectR(sx - 38, sy - 58, 76, 122, 20, C4(0x2b2236, 1)); vRectR(sx - 34, sy - 54, 68, 114, 17, C4(0xfff8ee, 1)); vGelee(sx, sy - 24, 42, AR.suiv[p][1], 0); vGelee(sx, sy + 22, 42, AR.suiv[p][0], 0); vTexte("Après", sx, sy - 76, 18, 0x8a5a2b);
        vAnimone(MG.esp[p], X - (MG.deux ? 76 : 120), Y + 150 - fabsf(sinf(MG.t * 3)) * 8, MG.deux ? 84 : 130, 1); if (AR.grises[p]) for (int i = 0; i < AR.grises[p] && i < 9; i++) vGelee(X + 16 + i * 26, Y - 30, 24, 6, 0);
        if (arTR()) { static const char *N[4] = {"<", ">", "Tourner", "Bas"}; for (int k = 0; k < 4; k++) { float bx, by; glBouton(p, k, &bx, &by); vDisque(bx, by + 4, 52, C4(0x000000, .2f)); vDisque(bx, by, 52, C4(0x2b2236, 1)); vDisque(bx, by, 48, C4(k == 2 ? 0xffe28a : 0xfff0d8, 1)); vTexte(N[k], bx, by, k < 2 ? 46 : 24, 0x2b2236); } } }
    if (!arTR()) vTexte(MG.deux ? "A / F : tourner     Bas : descendre" : "A : tourner       Bas : descendre plus vite", VW / 2, MG.deux ? 112 : 90, 18, 0x8a5a2b);
}

/* ================================================================ Pince à peluches */
enum { PC_BOUGE, PC_DESCEND, PC_FERME, PC_REMONTE, PC_PORTE, PC_LACHE };
#define PI_SOL 610.f
#define PI_HAUT 200.f
static float piX0(int p) { return MG.deux ? (p ? 670 : 50) : 190; }
static float piX1(int p) { return MG.deux ? (p ? 1230 : 610) : 1090; }
static float piTrou(int p) { return piX0(p) + 75; }
/* une peluche se pose sur celles d'avant */
static float piPose(int p, int i) { Peluche *a = &AR.pe[p][i]; float y = PI_SOL - a->r; for (int k = 0; k < i; k++) { Peluche *b = &AR.pe[p][k]; if (!b->on || b->on == 2) continue; float dx = fabsf(a->x - b->x), s = (a->r + b->r) * .86f; if (dx < s) y = fminf(y, b->y - sqrtf(s * s - dx * dx)); } return fmaxf(y, 330); }
static void piNeuve(int p, int i, int tombe) {
    Peluche *a = &AR.pe[p][i]; memset(a, 0, sizeof *a); int d = rand() % 100; a->on = 1; a->esp = mjEspAuHasard(i + p * 7); a->sorte = d < 58 ? 0 : d < 86 ? 1 : 2;
    if (!MG.deux && !AR.capsule && MG.t > 5 && cJSON_GetArraySize(cJSON_GetObjectItem(arFiche("pince"), "lots")) && rand() % 3 == 0) { a->sorte = 3; AR.capsule = 1; }
    a->r = a->sorte == 1 ? 46 : a->sorte == 3 ? 30 : a->sorte == 2 ? 33 : 36; a->x = piX0(p) + 190 + mjAlea() * (piX1(p) - piX0(p) - 240); a->y = tombe ? 150 : piPose(p, i);
}
static int piNombre(void) { return MG.deux ? 10 : PI_N; }
static void pinceDebut(void) { for (int p = 0; p <= MG.deux; p++) { for (int i = 0; i < piNombre(); i++) piNeuve(p, i, 0); AR.pc[p].x = (piX0(p) + piX1(p)) / 2; AR.pc[p].y = PI_HAUT; AR.pc[p].ouv = 1; AR.pc[p].prise = -1; } }
static int piSaisie(int p, float *ecart) {      /* la peluche la plus haute sous la pince ; ecart : 0 = pile au milieu, 1 = au bord */
    int m = -1; float y = 1e9f; for (int i = 0; i < PI_N; i++) { Peluche *a = &AR.pe[p][i]; float d = fabsf(a->x - AR.pc[p].x); if (a->on == 1 && d < a->r * .95f && a->y - a->r * .5f < y) { y = a->y - a->r * .5f; m = i; *ecart = d / (a->r * .95f); } } return m;
}
static void piGagner(int p, Peluche *a) {
    static const int PTS[4] = {4, 7, 15, 10}; arPoints(p, PTS[a->sorte], piTrou(p) + 40, 520); arEclat(piTrou(p), 560, a->sorte >= 2 ? 0xffd84a : 0xff9fc0, 20);
    if (a->sorte == 3) { cJSON *l = cJSON_GetObjectItem(arFiche("pince"), "lots"); int n = cJSON_GetArraySize(l); const char *s = n ? cJSON_GetStringValue(cJSON_GetArrayItem(l, rand() % n)) : NULL; char id[40]; int q = s ? lireDon(s, id, sizeof id) : 0;
        if (q > 0 && objetDe(id)) { sacAjouter(id, q); snprintf(AR.lot, sizeof AR.lot, "%s", id); AR.lotN = q; arMot(piTrou(p) + 120, 470, 0x8a5a2b, "%.22s !", objetNom(id)); } BRUIT("arcade-lot", sfx_succes()); return; }
    if (!MG.deux && a->esp >= 0) { char d[DRAP_LONG]; snprintf(d, sizeof d, "peluche:%s", ESP[a->esp].id); if (!aDrap(d)) { poserDrap(d); arMot(piTrou(p) + 150, 470, 0x6a5ae0, "Nouvelle peluche !"); } }
    if (a->sorte == 2) BRUIT("arcade-lot", sfx_succes()); else BRUIT("arcade-bonus", sfx_item());
}
static int arPeluches(void) { int n = 0; for (int i = 0; i < P.ndrap; i++) n += !strncmp(P.drap[i], "peluche:", 8); return n; }
static void pinceMaj(float dt) {
    for (int p = 0; p <= MG.deux; p++) { float x = AR.pc[p].x, lo = piX0(p) + 60, hi = piX1(p) - 50;
        for (int i = 0; i < PI_N; i++) if (AR.pe[p][i].on == 1) { float y = piPose(p, i); Peluche *a = &AR.pe[p][i]; if (a->y < y - 1) { a->vy += 1400 * dt; a->y = fminf(y, a->y + a->vy * dt); } else { a->vy = 0; a->y = y; } }
        Peluche *t = AR.pc[p].prise >= 0 ? &AR.pe[p][AR.pc[p].prise] : NULL; AR.pc[p].t += dt; float vit = arVit();
        switch (AR.pc[p].etat) {
        case PC_BOUGE: { float v = JI[p].mx * 420, fx, fy; if (!MJT.force) for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].bouge > 14 * MJK && (!MG.deux || (DOIGTS[i].x >= ECR_L / 2.f) == p)) { fx = (DOIGTS[i].x - MJX) / MJK; fy = clampf((fx - x) * 8, -420, 420); v = fy; }
            AR.pc[p].vx += (v * vit - AR.pc[p].vx) * fminf(1, dt * 7); AR.pc[p].ouv = fminf(1, AR.pc[p].ouv + dt * 3); if (JI[p].a && x > lo + 90) { AR.pc[p].etat = PC_DESCEND; AR.pc[p].t = 0; BRUIT("arcade-pince", sfx_throw()); } break; }
        case PC_DESCEND: { AR.pc[p].vx *= 1 - fminf(1, dt * 9); AR.pc[p].y += 380 * vit * dt; float e = 1; int m = piSaisie(p, &e); float but = m >= 0 ? AR.pe[p][m].y - AR.pe[p][m].r * .45f : PI_SOL - 30; if (AR.pc[p].y >= but - 22) { AR.pc[p].y = but - 22; AR.pc[p].etat = PC_FERME; AR.pc[p].t = 0; AR.pc[p].prise = m;
                float f = arR("force", 1, .3f, 2), dur = m < 0 ? 0 : AR.pe[p][m].sorte == 0 ? 1.1f : AR.pe[p][m].sorte == 2 ? .85f : .95f; AR.pc[p].glisse = m < 0 || mjAlea() < 1.35f * f * dur - e ? 0 : .15f + mjAlea() * .7f; } break; }
        case PC_FERME: AR.pc[p].ouv = fmaxf(0, 1 - AR.pc[p].t * 3.4f); if (AR.pc[p].t > .38f) { AR.pc[p].etat = PC_REMONTE; AR.pc[p].t = 0; if (t) { t->on = 2; BRUIT("arcade-attrape", sfx_move()); } else BRUIT("arcade-rate", sfx_miss()); } break;
        case PC_REMONTE: AR.pc[p].y -= 330 * vit * dt; if (t && AR.pc[p].glisse > 0 && AR.pc[p].t > AR.pc[p].glisse) { t->on = 1; t->vy = 0; AR.pc[p].prise = -1; BRUIT("arcade-rate", sfx_miss()); arMot(x, AR.pc[p].y + 90, 0x8a5a2b, "Oh non !"); t = NULL; }
            if (AR.pc[p].y <= PI_HAUT) { AR.pc[p].y = PI_HAUT; AR.pc[p].etat = t ? PC_PORTE : PC_BOUGE; AR.pc[p].t = 0; } break;
        case PC_PORTE: { float d = piTrou(p) - x; AR.pc[p].vx += (clampf(d * 5, -460, 460) * vit - AR.pc[p].vx) * fminf(1, dt * 6); if (fabsf(d) < 6) { AR.pc[p].vx = 0; AR.pc[p].etat = PC_LACHE; AR.pc[p].t = 0; if (t) { t->on = 3; t->vy = 0; } } break; }
        default: AR.pc[p].ouv = fminf(1, AR.pc[p].ouv + dt * 5); if (t) { t->vy += 1500 * dt; t->y += t->vy * dt; if (t->y > 575) { piGagner(p, t); int i = AR.pc[p].prise; Peluche *l = AR.pe[p]; memmove(&l[i], &l[i + 1], sizeof *l * (size_t)(PI_N - 1 - i)); memset(&l[PI_N - 1], 0, sizeof *l); int n = 0; while (n < PI_N && l[n].on) n++; if (n < PI_N) piNeuve(p, n, 1); AR.pc[p].prise = -1; } } else if (AR.pc[p].t > .5f) AR.pc[p].etat = PC_BOUGE; break; }
        float av = x; AR.pc[p].x = clampf(x + AR.pc[p].vx * dt, lo, hi); if (AR.pc[p].x != x + AR.pc[p].vx * dt) AR.pc[p].vx = 0;
        float acc = -(AR.pc[p].x - av) / fmaxf(dt, .001f) * .0009f; AR.pc[p].vs += (acc * 60 - AR.pc[p].sway * 40 - AR.pc[p].vs * 3) * dt; AR.pc[p].sway = clampf(AR.pc[p].sway + AR.pc[p].vs * dt, -.35f, .35f);
        if (AR.pc[p].prise >= 0 && AR.pe[p][AR.pc[p].prise].on == 2) { t = &AR.pe[p][AR.pc[p].prise]; t->x = AR.pc[p].x + AR.pc[p].sway * 60; t->y = AR.pc[p].y + 22 + t->r * .45f; }
    }
}
static void peluDessiner(Peluche *a) {
    float x = a->x, y = a->y, r = a->r; static const unsigned K[4] = {0xffd8e4, 0xd8ecff, 0xffeaa0, 0xffffff};
    if (a->sorte == 3) { vDisque(x, y, r, C4(0x2b2236, 1)); vDisque(x, y, r - 3, C4(0xffffff, 1)); vRectR(x - r + 4, y, 2 * r - 8, r - 4, (r - 4) * .9f, C4(0xff7a8a, 1)); vRect(x - r + 3, y - 3, 2 * r - 6, 5, C4(0x2b2236, 1)); vEtoile(x, y - 1, 13, C4(0xffd84a, 1)); return; }
    if (a->sorte == 2) for (int k = 0; k < 3; k++) { float b = TEMPS * 1.5f + k * 2.1f; vEtoile(x + cosf(b) * (r + 5), y + sinf(b) * (r + 5), 6, C4(0xffd84a, 1)); }
    vDisque(x, y, r, C4(a->sorte == 2 ? 0xd89c2c : 0xb890a0, 1)); vDisque(x, y, r - 3, C4(K[a->sorte], 1)); vAnimone(a->esp, x, y + r * .85f, r * 1.7f, 1);
}
static void pinceDessiner(void) {
    for (int p = 0; p <= MG.deux; p++) { float x0 = piX0(p), x1 = piX1(p), W = x1 - x0; unsigned c = p ? 0x7fb8f4 : 0xff9fc0, f = p ? 0x4c84d0 : 0xd8588a;
        vRectR(x0 - 26, 96, W + 52, 620, 34, C4(0x2b2236, 1)); vRectR(x0 - 21, 101, W + 42, 610, 30, C4(c, 1)); for (int k = 0; k < (int)(W / 46); k++) vDisque(x0 + 23 + k * 46, 119, 7, C4((int)(TEMPS * 4 + k) % 3 ? 0xfff0c0 : 0xffd23a, 1));
        vRectR(x0 - 4, 138, W + 8, PI_SOL - 128, 14, C4(f, 1)); vRect(x0, 142, W, PI_SOL - 142, C4(0xd8f0ff, 1)); for (int k = 0; k < 6; k++) vRect(x0 + W * k / 6, 142, W / 12, PI_SOL - 142, C4(0xffffff, .28f));
        vRectR(x0, PI_SOL - 6, W, 14, 4, C4(f, 1)); vRect(x0 + 6, 160, W - 12, 8, C4(0x8a86a0, 1)); }
    for (int p = 0; p <= MG.deux; p++) { float x0 = piX0(p), W = piX1(p) - x0; for (int i = 0; i < PI_N; i++) if (AR.pe[p][i].on == 1 || AR.pe[p][i].on == 3) peluDessiner(&AR.pe[p][i]);
        vRectR(x0 + 4, 520, 142, 96, 10, C4(0x2b2236, .85f)); vRectR(x0 + 10, 526, 130, 90, 8, C4(0x5a4468, 1)); vTexte("Sortie", x0 + 75, 570, 22, 0xffe28a); vRect(x0 + 146, 440, 5, PI_SOL - 440, C4(0xffffff, .8f));
        float X = AR.pc[p].x, Y = AR.pc[p].y, sx = X + AR.pc[p].sway * 60, o = 8 + AR.pc[p].ouv * 24; vRectR(X - 30, 150, 60, 28, 10, C4(0x5a5670, 1)); vRectR(X - 26, 153, 52, 20, 8, C4(0xc8c4dc, 1));
        for (int k = 0; k < 10; k++) { float u = (k + .5f) / 10; vRect(X + (sx - X) * u - 2.5f, 176 + (Y - 190) * k / 10.f, 5, (Y - 190) / 10.f + 2, C4(0x7a7690, 1)); }
        if (AR.pc[p].etat == PC_BOUGE) for (int k = 0; k < 14; k++) vDisque(X, Y + 60 + k * 26, 3, C4(0xffffff, .7f));
        if (AR.pc[p].prise >= 0 && AR.pe[p][AR.pc[p].prise].on == 2) peluDessiner(&AR.pe[p][AR.pc[p].prise]);
        for (int s = -1; s <= 1; s += 2) { float ax = sx + s * 12, ay = Y - 4, bx = sx + s * (o + 16), by = Y + 24, cx = sx + s * o, cy = Y + 58; for (int k = 0; k <= 8; k++) { float u = k / 8.f; vDisque(ax + (bx - ax) * u, ay + (by - ay) * u, 6, C4(0x5a5670, 1)); vDisque(bx + (cx - bx) * u, by + (cy - by) * u, 6 - u * 2, C4(0x5a5670, 1)); } }
        vDisque(sx, Y - 8, 23, C4(0x5a5670, 1)); vDisque(sx, Y - 8, 20, C4(0xffe28a, 1)); vVisage(sx, Y - 8, 22, 0);
        vRectR(x0, 142, 18, PI_SOL - 160, 9, C4(0xffffff, .35f)); vRectR(x0 + W - 34, 150, 10, PI_SOL - 260, 5, C4(0xffffff, .35f));
        vRectR(x0 + 4, 628, W - 8, 70, 16, C4(0xffffff, .3f)); vTexte(arTR() ? "Glisse le doigt, puis touche !" : MG.deux ? (p ? "Q / D, puis F" : "Gauche / droite, puis Entrée") : "Gauche / droite, puis A pour descendre", x0 + W / 2, 652, MG.deux ? 20 : 24, 0x2b2236);
        vTexte("Grande : 7     Brillante : 15     Capsule : un cadeau", x0 + W / 2, 682, MG.deux ? 15 : 18, 0x5a3a50); }
}

/* ================================================================ les cinq, pour minijeux.h */
static void arcadeDebut(int k) { memset(&AR, 0, sizeof AR); switch (k) { case AR_BRIQUES: briquesDebut(); break; case AR_LABY: labyDebut(); break; case AR_ETOILES: etoilesDebut(); break; case AR_GELEES: geleesDebut(); break; default: pinceDebut(); } }
static void arcadeMaj(int k, float dt) {
    dt = fminf(dt, .05f); arEffetsMaj(dt);
    switch (k) { case AR_BRIQUES: briquesMaj(dt); break; case AR_LABY: labyMaj(dt); break; case AR_ETOILES: etoilesMaj(dt); break; case AR_GELEES: geleesMaj(dt); break; default: pinceMaj(dt); }
}
static void arcadeDessiner(int k) {
    float gx = MJX, gy = MJY; if (AR.secoue > 0) { MJX += sinf(MG.t * 70) * 8 * AR.secoue * MJK; MJY += cosf(MG.t * 83) * 6 * AR.secoue * MJK; }
    switch (k) { case AR_BRIQUES: briquesDessiner(); break; case AR_LABY: labyDessiner(); break; case AR_ETOILES: etoilesDessiner(); break; case AR_GELEES: geleesDessiner(); break; default: pinceDessiner(); }
    arEffetsDessiner(); MJX = gx; MJY = gy;
}

/* ---------------------------------------------------------------- les tickets : ceux de la Place des Jeux (jeux3d.h), les mêmes pour toute l'échoppe */
static int jeux3dTickets(int medaille, int niv, int bit);
static int arcadeTickets(int medaille, int jeu) { return medaille > 0 && !cJSON_IsFalse(cJSON_GetObjectItem(arJ(), "tickets")) ? jeux3dTickets(medaille, 0, 8 + jeu) : 0; }

/* ---------------------------------------------------------------- le menu de la salle : toutes les affiches, la fiche du jeu, un ou deux joueurs, le classement */
#define AM_COL 5
#define AM_L 146.f
#define AM_H 152.f
static float amX(int i) { return 34 + (i % AM_COL) * (AM_L + 10); }
static float amY(int i) { return 104 + (i / AM_COL) * (AM_H + 10); }
static const float AM_BX[3] = {34, 296, 558}; static const float AM_BW = 248, AM_BY = 606, AM_BH = 80;
static void arcadeClassement(void) { Habitant h; memset(&h, 0, sizeof h); snprintf(h.role, sizeof h.role, "jeu:%.11s", MJ[MG.jeu].id); MG.etat = MJE_AUCUN; concoursPupitre(&h); }
static void arcadeLancer(int k) { if (k == 2) { if (concoursDe(MJ[MG.jeu].id) >= 0) { sfx_ok(); arcadeClassement(); } else sfx_miss(); return; } sfx_ok(); mjDemarrer(k); }
static void arcadeMenuMaj(void) {
    minijeuxCharger(); if (MG.jeu >= nmj) MG.jeu = 0;
    for (int i = 0; i < nmj; i++) if (vTouche(amX(i), amY(i), AM_L, AM_H)) { MG.jeu = i; MG.foc = 0; sfx_move(); return; }
    for (int k = 0; k < 3; k++) if (vTouche(AM_BX[k], AM_BY, AM_BW, AM_BH)) { arcadeLancer(k); return; }
    if (vTouche(34, 20, 170, 60)) { MG.etat = MJE_AUCUN; sfx_back(); return; }
    int av = MG.jeu * 8 + MG.foc * 4 + MG.sel;
    if (MG.foc) { if (IN.gauche) MG.sel = (MG.sel + 2) % 3; if (IN.droite) MG.sel = (MG.sel + 1) % 3; if (IN.haut) MG.foc = 0; }
    else { if (IN.gauche) MG.jeu = (MG.jeu + nmj - 1) % nmj; if (IN.droite) MG.jeu = (MG.jeu + 1) % nmj; if (IN.haut && MG.jeu >= AM_COL) MG.jeu -= AM_COL;
        if (IN.bas) { if (MG.jeu / AM_COL < (nmj - 1) / AM_COL) MG.jeu = MG.jeu + AM_COL < nmj ? MG.jeu + AM_COL : nmj - 1; else MG.foc = 1; } }
    if (av != MG.jeu * 8 + MG.foc * 4 + MG.sel) sfx_move();
    if (IN.a) { if (MG.foc) arcadeLancer(MG.sel); else { MG.foc = 1; sfx_ok(); } return; }
    if (IN.b) { sfx_back(); if (MG.foc) MG.foc = 0; else MG.etat = MJE_AUCUN; }
}
/* l'affiche d'un jeu (contenu/textures/arcade-<id>.png : la même que sur l'écran des bornes, modifiable dans l'admin → Textures) */
static void vAffiche(int j, float x, float y, float s) {
    MiniJeu *m = &MJ[j]; if (!m->img.tex && !m->img.l) { char n[64]; snprintf(n, sizeof n, "textures/arcade-%s.png", m->id); m->img = imageCharger(n); if (!m->img.tex) m->img.l = -1; }
    if (m->img.tex) image2D(m->img.tex, vx(x), vy(y), s * MJK, s * MJK, 1); else { vRectR(x, y, s, s, s * .1f, C4(m->couleur, 1)); vEtoile(x + s / 2, y + s / 2, s * .3f, C4(0xffffff, 1)); }
}
static void amMedaille(float x, float y, float r, int k, int gagnee) {      /* k : 1 bronze, 2 argent, 3 or */
    static const unsigned C[4] = {0, 0xe0a070, 0xd4dae4, 0xffd23f}, B[4] = {0, 0xa86838, 0x949cae, 0xd89a1c}; float a = gagnee ? 1 : .25f;
    lotTri(vx(x - r * .7f), vy(y - r * 1.7f), vx(x), vy(y - r * 1.7f), vx(x), vy(y), C4(0xe8506a, a)); lotTri(vx(x), vy(y - r * 1.7f), vx(x + r * .7f), vy(y - r * 1.7f), vx(x), vy(y), C4(0x5a8ae0, a));
    vDisque(x, y, r, C4(gagnee ? B[k] : 0x8a8090, a)); vDisque(x, y, r * .8f, C4(gagnee ? C[k] : 0xa8a0b0, a)); vEtoile(x, y, r * .5f, C4(gagnee ? 0xffffff : 0x8a8090, a));
}
static int arMedaille(int j) { int r = mjRecord(MJ[j].id), m = 0; for (int k = 0; k < 3; k++) if (MJ[j].paliers[k] > 0 && r >= MJ[j].paliers[k]) m = k + 1; return m; }
static void vTexteMax(const char *s, float x, float y, float t, float larg, unsigned c) { float w = largeurTexte(s, t * MJK) / MJK; vTexte(s, x, y, w > larg ? t * larg / w : t, c); }
static void arcadeMenuDessiner(void) {
    MiniJeu *m = &MJ[MG.jeu]; char b[200];
    vRect(0, 0, VW, VH, C4(0x3a2a5e, 1)); for (int i = 0; i < 40; i++) { float x = (i * 197) % 1280, y = fmodf(i * 113 + TEMPS * (8 + i % 5 * 4), VH + 40) - 20; if (i % 4) vDisque(x, y, 3 + i % 3, C4(0xffffff, .16f)); else vEtoile(x, y, 11, C4(0xffd0f0, .2f)); }
    vBouton("Retour", 34, 20, 170, 60, 0, 0xfff0d8);
    { const char *t = jstr(arJ(), "titre", "Salle d'arcade"); float w = largeurTexte(t, 40 * MJK) / MJK + 90; vRectR(VW / 2 - w / 2 - 5, 13, w + 10, 70, 35, C4(0xff8fc0, .5f + .3f * sinf(TEMPS * 3))); vRectR(VW / 2 - w / 2, 18, w, 60, 30, C4(0x2b2236, 1)); vTexte(t, VW / 2, 45, 36, 0xffe28a);
      int n = (int)(w / 26); for (int i = 0; i < n; i++) vDisque(VW / 2 - w / 2 + 28 + i * (w - 56) / (n - 1), 70, 3.5f, C4((int)(TEMPS * 5 + i) % 3 ? 0xfff0c0 : 0xff7ab0, 1)); }
    for (int i = 0; i < nmj; i++) { float x = amX(i), y = amY(i); int ici = i == MG.jeu; if (ici) y -= 3 + 2 * sinf(TEMPS * 5);
        vRectR(x, y + 5, AM_L, AM_H, 20, C4(0x1c1230, .6f)); vRectR(x - (ici ? 4 : 0), y - (ici ? 4 : 0), AM_L + (ici ? 8 : 0), AM_H + (ici ? 8 : 0), 22, C4(ici ? (MG.foc ? 0xffffff : 0xffd23f) : 0x2b2236, 1)); vRectR(x + 3, y + 3, AM_L - 6, AM_H - 6, 18, C4(MJ[i].couleur, 1));
        vAffiche(i, x + 19, y + 8, AM_L - 38); vTexteMax(MJ[i].nom, x + AM_L / 2, y + AM_H - 18, 17, AM_L - 16, 0x2b2236);
        int md = arMedaille(i); if (md) amMedaille(x + AM_L - 20, y + 32, 14, md, 1); if (MJ[i].arcade >= 0 && !mjRecord(MJ[i].id)) vPastille("Nouveau", x + 44, y + 14, 14, 0xffe28a); }
    float X = 830, L = 416; vRectR(X, 104, L, 582, 30, C4(0x1c1230, 1)); vRectR(X + 4, 108, L - 8, 574, 27, C4(0xfffaf0, 1));
    vRectR(X + 24, 126, 160, 160, 22, C4(m->couleur, 1)); vAffiche(MG.jeu, X + 32, 134, 144);
    vTexteMax(m->nom, X + 296, 152, 30, 210, 0x2b2236); if (m->genre[0]) vPastille(m->genre, X + 296, 200, 17, m->couleur);
    snprintf(b, sizeof b, "Record : %d", mjRecord(m->id)); vTexte(b, X + 296, 250, 24, 0x8a5a2b);
    texteBloc(m->aide[0] ? m->aide : "Fais le meilleur score !", vx(X + 26), vy(306), (L - 52) * MJK, 20 * MJK, C4(0x4a3a52, 1));
    if (m->paliers[2]) for (int k = 0; k < 3; k++) { float x = X + 84 + k * 124; amMedaille(x, 476, 21, k + 1, mjRecord(m->id) >= m->paliers[k]); snprintf(b, sizeof b, "%d", m->paliers[k]); vTexte(b, x, 516, 21, 0x5a3a50); }
    int c = concoursDe(m->id); if (c >= 0) { vRectR(X + 22, 542, L - 44, 62, 18, C4(0xffe9b0, 1)); vTexteMax(CO[c].nom, X + L / 2, 562, 20, L - 70, 0x8a5a2b); vTexte("Joue seul pour entrer au classement", X + L / 2, 587, 17, 0x8a5a2b); }
    if (m->arcade == AR_PINCE) snprintf(b, sizeof b, "Ta collection : %d peluche%s", arPeluches(), arPeluches() > 1 ? "s" : ""); else snprintf(b, sizeof b, "%d pièce%s par point", m->pieces, m->pieces > 1 ? "s" : ""); vTexte(b, X + L / 2, 640, 19, 0x7a5aa0);
    static const char *N[3] = {"1 joueur", "2 joueurs", "Classement"}; static const unsigned F[3] = {0xb8ecd0, 0xffd9a8, 0xd0dcff};
    for (int k = 0; k < 3; k++) vBouton(N[k], AM_BX[k], AM_BY - (MG.foc && MG.sel == k ? 3 : 0), AM_BW, AM_BH, MG.foc && MG.sel == k, k == 2 && c < 0 ? 0xc8c4cc : F[k]);
    if (!TACTILE) vTexte("À deux : deux manettes, ou J1 flèches + Entrée et J2 ZQSD + F", 432, 702, 16, 0xe8dcf8); else vTexte("À deux : chacun sa moitié de l'écran", 432, 702, 16, 0xe8dcf8);
}
/* la fin d'une partie */
static void arcadeFinDessiner(void) {
    char b[120]; float k = fminf(1, MG.finT * 4 + .2f), y = 120 + (1 - k) * 60; vRect(0, 0, VW, VH, C4(0x2b2236, .5f * k));
    vRectR(VW / 2 - 366, y, 732, 380, 34, C4(0x2b2236, 1)); vRectR(VW / 2 - 361, y + 5, 722, 370, 30, C4(0xfffaf0, 1));
    vTexte(MG.record ? "Nouveau record !" : "Fini !", VW / 2, y + 52, 42, MG.record ? 0xe8642c : 0x2b2236); vTexteMax(MG.msg, VW / 2, y + 108, 30, 660, 0x2b2236);
    if (MG.deux) for (int p = 0; p < 2; p++) { int g = MG.vainqueur ? MG.vainqueur == p + 1 : MG.score[p] >= MG.score[1 - p]; float x = VW / 2 + (p ? 110 : -110); vDisque(x, y + 190, 46, C4(p ? 0x9cd4ff : 0xffb3cf, 1)); vAnimone(MG.esp[p], x, y + 226 - (g ? fabsf(sinf(TEMPS * 6)) * 14 : 0), g ? 76 : 60, g ? 1 : .6f); if (g) vEtoile(x + 40, y + 154, 16, C4(0xffd23f, 1)); }
    else if (MJ[MG.jeu].paliers[2]) for (int i = 0; i < 3; i++) amMedaille(VW / 2 + (i - 1) * 110, y + 192, i < MG.medaille ? 30 + 2 * sinf(TEMPS * 5 + i) : 27, i + 1, i < MG.medaille);
    int n = MG.tickets > 0; snprintf(b, sizeof b, "+%d pièces", MG.pieces); vPastille(b, VW / 2 - (n ? 130 : 0), y + 260, 24, 0xffe28a); if (n) { snprintf(b, sizeof b, "+%d ticket%s", MG.tickets, MG.tickets > 1 ? "s" : ""); vPastille(b, VW / 2 + 130, y + 260, 24, 0xffc4dc); }
    if (AR.lotN && MJ[MG.jeu].arcade == AR_PINCE) { snprintf(b, sizeof b, "Dans la capsule : %d x %s !", AR.lotN, objetNom(AR.lot)); vTexte(b, VW / 2 + 20, y + 306, 22, 0x7a5aa0); iconeObjet(AR.lot, vx(VW / 2 - 230), vy(y + 304), 46 * MJK, 1); }
    if (MG.concours >= 0 && !MG.deux) vTexte(MG.envoye ? "Ton score entre au classement de la semaine !" : "(Le classement se joue quand le NAS répond.)", VW / 2, y + 340, 19, 0x8a5a2b);
    for (int i = 0; i < 16; i++) if (MG.medaille) { float t = fmodf(MG.finT * .5f + i * .13f, 1); static const unsigned C[4] = {0xff8fb0, 0xffd23f, 0x8ad0ff, 0xa0e8a8}; vRectR(60 + (i * 379) % 1160, t * 760 - 20, 12, 12, 4, C4(C[i % 4], 1 - t * .6f)); }
    vBouton("Rejouer", VW / 2 - 320, 520, 300, 76, !MG.sel && !TACTILE, 0xb8ecd0); vBouton("Autres jeux", VW / 2 + 20, 520, 300, 76, MG.sel && !TACTILE, 0xffd9a8);
}
