/* jeux_cuisine.h — la cuisine rapide (jeux3d.h) : trois clients attendent au comptoir, leur commande dans une bulle. Gauche / droite : aller devant un
   ingrédient ; A : le mettre dans l'assiette ; la marmite, tout à droite, cuit l'assiette posée dedans (« cuit ») ; Y : servir ; bas : vider l'assiette.
   Au doigt : toucher un ingrédient, la marmite ou l'assiette. Réglages (jeux3d.json → cuisine) : ingrédients, recettes, patience, vitesse d'arrivée. */
#pragma once
#define CU_ING 8
#define CU_REC 20
#define CU_PLAT 6
#define CU_CLI 4
typedef struct { int n, ing[CU_PLAT], cuit; } Assiette;
enum { CL_VIDE, CL_ARRIVE, CL_ATTEND, CL_CONTENT, CL_FACHE };
static struct {
    struct { char id[20], nom[24], modele[24]; } ing[CU_ING]; int ning;
    struct { char nom[40]; Assiette a; int points; } rec[CU_REC]; int nrec;
    struct { int etat, rec, look; float x, z, t, patience, max; } cl[CU_CLI]; int ncl;
    float cx, cz, x, arrive, cuit; int but, faire, enCuisson, serie, servis, partis, look; Assiette a, marmite; float secoue; char bulle[40]; float bulleT; V3 bulleP;
} CUI;
#define CU_ECART .7f
static float cuX(int k) { return k >= CUI.ning ? CUI.cx - (CUI.ning / 2.f + .85f) * CU_ECART : CUI.cx - (k - (CUI.ning - 1) / 2.f) * CU_ECART; }      /* k = ning : la marmite ; on regarde vers le bas de la carte : la droite de l'écran est du côté des petits x */
static int cuPareil(const Assiette *p, const Assiette *q) { if (p->n != q->n || p->cuit != q->cuit) return 0; int c[CU_ING] = {0}; for (int i = 0; i < p->n; i++) { c[p->ing[i]]++; c[q->ing[i]]--; } for (int i = 0; i < CU_ING; i++) if (c[i]) return 0; return 1; }
static void cuisineDebut(void) {
    cJSON *j = jxDe(JC_CUISINE), *o, *q; memset(&CUI, 0, sizeof CUI);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "ingredients")) if (CUI.ning < CU_ING) { int k = CUI.ning++; snprintf(CUI.ing[k].id, 20, "%s", jstr(o, "id", "")); snprintf(CUI.ing[k].nom, 24, "%s", jstr(o, "nom", CUI.ing[k].id)); snprintf(CUI.ing[k].modele, 24, "%s", jstr(o, "modele", "miam-pain")); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "recettes")) if (CUI.nrec < CU_REC) { int k = CUI.nrec, ok = 1; memset(&CUI.rec[k], 0, sizeof CUI.rec[k]); Assiette *a = &CUI.rec[k].a; snprintf(CUI.rec[k].nom, 40, "%s", jstr(o, "nom", "Surprise")); a->cuit = cJSON_IsTrue(cJSON_GetObjectItem(o, "cuit")); CUI.rec[k].points = (int)jxN(o, "points", 50);
        cJSON_ArrayForEach(q, cJSON_GetObjectItem(o, "dans")) { int m = -1; for (int i = 0; i < CUI.ning; i++) if (cJSON_IsString(q) && !strcmp(CUI.ing[i].id, q->valuestring)) m = i; if (m < 0) ok = 0; else if (a->n < CU_PLAT) a->ing[a->n++] = m; }
        if (ok && a->n) CUI.nrec++; }          /* une recette dont un ingrédient n'existe pas est laissée de côté */
    CUI.cx = jxL(j, "place", 0, C.L / 2.f); CUI.cz = jxL(j, "place", 1, C.H / 2.f); CUI.ncl = (int)clampf(jxN(j, "clients", 3), 1, CU_CLI); CUI.but = CUI.ning / 2; CUI.faire = -1; CUI.x = cuX(CUI.but); CUI.arrive = .2f; CUI.look = (int)(jxAlea() * 5);
    jxAller(CUI.x, CUI.cz, 0); musiqueMoment("cuisine", SONG_VILLAGE);
}
static float cuClientX(int k) { return CUI.cx + (k - (CUI.ncl - 1) / 2.f) * 1.75f; }
static void cuArriver(int k) {
    int max = 2 + JX.niv + (CUI.servis > 2) + (CUI.servis > 6), r = 0; for (int i = 0; i < 30; i++) { r = (int)(jxAlea() * CUI.nrec); int deja = 0; for (int q = 0; q < CUI.ncl; q++) deja |= q != k && CUI.cl[q].etat && CUI.cl[q].rec == r; if (CUI.rec[r].a.n <= max && !deja) break; }
    CUI.cl[k].etat = CL_ARRIVE; CUI.cl[k].rec = r; CUI.cl[k].look = CUI.look++; CUI.cl[k].x = cuClientX(k) + (k - 1) * .5f; CUI.cl[k].z = CUI.cz + 6.5f; CUI.cl[k].t = 0;
    CUI.cl[k].max = CUI.cl[k].patience = jxL(jxDe(JC_CUISINE), "patience", JX.niv, 25) + CUI.rec[r].a.n * 1.6f + CUI.rec[r].a.cuit * 3;
}
static void cuBulle(const char *s, V3 p) { snprintf(CUI.bulle, sizeof CUI.bulle, "%s", s); CUI.bulleT = 1.4f; CUI.bulleP = p; }
static void cuServir(void) {
    if (!CUI.a.n) return;
    int m = -1; for (int k = 0; k < CUI.ncl; k++) if (CUI.cl[k].etat == CL_ATTEND && cuPareil(&CUI.a, &CUI.rec[CUI.cl[k].rec].a) && (m < 0 || CUI.cl[k].patience < CUI.cl[m].patience)) m = k;
    if (m < 0) { int cru = 0; Assiette t = CUI.a; t.cuit = !t.cuit; for (int k = 0; k < CUI.ncl; k++) cru |= CUI.cl[k].etat == CL_ATTEND && cuPareil(&t, &CUI.rec[CUI.cl[k].rec].a); jxMot(cru && t.cuit ? "Il faut le cuire !" : "Personne n'a commandé ça !", 0xffc0a0, 1); sfx_miss(); CUI.serie = 0; CUI.secoue = .4f; return; }
    float u = CUI.cl[m].patience / CUI.cl[m].max; int pts = (int)(CUI.rec[CUI.cl[m].rec].points * (.6f + .5f * u)) + (CUI.serie < 6 ? CUI.serie : 6) * 8; JX.score += pts; CUI.serie++; CUI.servis++; CUI.cl[m].etat = CL_CONTENT; CUI.cl[m].t = 0; memset(&CUI.a, 0, sizeof CUI.a);
    char b[48]; snprintf(b, sizeof b, "+%d", pts); cuBulle(b, v3(CUI.cl[m].x, 1.9f, CUI.cl[m].z)); if (CUI.serie > 1) { snprintf(b, sizeof b, "Série x%d !", CUI.serie); jxMot(b, 0xffe07a, .8f); } sfx_achat(); persoGeste(&JOUEUR, GST_DONNE, .6f);
    for (int i = 0; i < 8; i++) particule(1, v3(CUI.cl[m].x + jxAlea() - .5f, 1.2f + jxAlea() * .5f, CUI.cl[m].z), v3((jxAlea() - .5f), 1, 0), .7f, .05f, .02f, i % 2 ? v3(1, .7f, .8f) : v3(1, .88f, .5f), .95f);
}
static void cuPoser(int k) {
    if (k < CUI.ning) { if (CUI.a.cuit) { jxMot("Déjà cuit : sers-le avec Y !", 0xffe07a, .9f); return; } if (CUI.a.n >= CU_PLAT) { jxMot("L'assiette est pleine !", 0xffc0a0, .8f); return; } CUI.a.ing[CUI.a.n++] = k; sfx_pop(); persoGeste(&JOUEUR, GST_RAMASSE, .35f); return; }
    if (CUI.enCuisson) { if (CUI.cuit > 0) { jxMot("Ça mijote encore...", 0xffe0b0, .7f); return; } if (CUI.a.n) { jxMot("Sers d'abord ton assiette !", 0xffc0a0, .9f); return; } CUI.a = CUI.marmite; CUI.a.cuit = 1; CUI.enCuisson = 0; sfx_item(); return; }
    if (!CUI.a.n) { jxMot("Pose des ingrédients d'abord", 0xffe0b0, .8f); return; } if (CUI.a.cuit) { jxMot("C'est déjà cuit !", 0xffe0b0, .7f); return; }
    CUI.marmite = CUI.a; memset(&CUI.a, 0, sizeof CUI.a); CUI.enCuisson = 1; CUI.cuit = jxN(jxDe(JC_CUISINE), "cuisson", 2); sfx_grass(); persoGeste(&JOUEUR, GST_DONNE, .5f);
}
#define CU_BX(k) (640 + ((k) - CUI.ning / 2.f) * 96)                /* la barre du bas : les ingrédients, puis la marmite */
static void cuisineMaj(float dt) {
    int jeu = JX.etat == JX_JEU; if (dt > .05f) dt = .05f; if (!CUI.nrec) { jxQuitter(); infoBreve("La cuisine rapide n'a aucune recette."); return; }
    if (jeu) { JX.reste -= dt;
        int d = JE.dir == 1 ? -1 : JE.dir == 2 ? 1 : 0; static float rep; if (d) rep = .32f; else if (fabsf(JE.mx) > .6f) { if ((rep -= dt) < 0) { d = JE.mx < 0 ? -1 : 1; rep = .16f; } }
        if (d) { CUI.but += d; if (CUI.but < 0) CUI.but = CUI.ning; if (CUI.but > CUI.ning) CUI.but = 0; CUI.faire = -1; sfx_move(); }
        if (JE.a) CUI.faire = CUI.but;
        for (int k = 0; k <= CUI.ning; k++) if (vTouche(CU_BX(k) - 46, 612, 92, 100)) { CUI.but = k; CUI.faire = k; }
        if (JE.y || vTouche(540, 500, 200, 90) || (TACTILE && vTouche(JX_AX - 74, 426, 148, 148))) cuServir(); if (JE.dir == 4 && CUI.a.n) { memset(&CUI.a, 0, sizeof CUI.a); sfx_back(); }
        if (vTouche(760, 520, 110, 56) && CUI.a.n) { memset(&CUI.a, 0, sizeof CUI.a); sfx_back(); }
        CUI.arrive -= dt; if (CUI.arrive <= 0) { int v = -1, n = 0; for (int k = 0; k < CUI.ncl; k++) if (CUI.cl[k].etat) n++; else if (v < 0 || jxAlea() < .5f) v = k; if (v >= 0) cuArriver(v); CUI.arrive = n < 1 ? .8f : fmaxf(jxN(jxDe(JC_CUISINE), "attente", 4) - JX.niv * .7f - CUI.servis * .1f, 1.2f); }
    }
    float bx = cuX(CUI.but), bz = CUI.but == CUI.ning ? CUI.cz - .35f : CUI.cz, dx = bx - CUI.x, pas = dt * 5.6f, av = CUI.x; CUI.x += clampf(dx, -pas, pas); M.vitesse = fabsf(CUI.x - av) > .001f ? 3 : 0; M.marche = M.vitesse ? M.marche + dt * 14 : 0;
    M.z += clampf(bz - M.z, -pas * .5f, pas * .5f); M.x = CUI.x; M.y = hauteurSol(M.x, M.z); M.angle = angleVers(M.angle, M.vitesse ? (dx > 0 ? PI / 2 : -PI / 2) * .8f : JX.etat == JX_FIN ? 0 : CUI.but == CUI.ning ? -PI / 2 : 0, clampf(dt * 12, 0, 1));
    if (jeu && CUI.faire >= 0 && fabsf(CUI.x - cuX(CUI.faire)) < .12f) { cuPoser(CUI.faire); CUI.faire = -1; }
    if (CUI.enCuisson && CUI.cuit > 0 && jeu) { if (JX.t > 0 && fmodf(JX.t, .12f) < dt) particule(1, v3(cuX(CUI.ning) - 1.1f + jxAlea() * .2f, 1, CUI.cz - .6f), v3(0, .7f, 0), .8f, .07f, .18f, v3(1, 1, 1), .6f); if ((CUI.cuit -= dt) <= 0) { sfx_level(); jxMot("C'est cuit !", 0xffc05e, .8f); } }
    if (CUI.secoue > 0) CUI.secoue -= dt; if (CUI.bulleT > 0) CUI.bulleT -= dt;
    for (int k = 0; k < CUI.ncl; k++) { float zb = CUI.cz + 2.55f; if (!CUI.cl[k].etat) continue; CUI.cl[k].t += dt;
        switch (CUI.cl[k].etat) {
        case CL_ARRIVE: CUI.cl[k].z -= dt * 3.2f; CUI.cl[k].x += (cuClientX(k) - CUI.cl[k].x) * clampf(dt * 3, 0, 1); if (CUI.cl[k].z <= zb) { CUI.cl[k].z = zb; CUI.cl[k].x = cuClientX(k); CUI.cl[k].etat = CL_ATTEND; CUI.cl[k].t = 0; sfx_text(); } break;
        case CL_ATTEND: if (jeu && (CUI.cl[k].patience -= dt) <= 0) { CUI.cl[k].etat = CL_FACHE; CUI.cl[k].t = 0; CUI.partis++; CUI.serie = 0; jxMot("Un client est parti...", 0xffb0a0, 1); sfx_faint(); } break;
        case CL_CONTENT: if (CUI.cl[k].t > 1) { CUI.cl[k].z += dt * 3; } if (CUI.cl[k].z > CUI.cz + 7) CUI.cl[k].etat = CL_VIDE; break;
        case CL_FACHE: if (CUI.cl[k].t > .7f) CUI.cl[k].z += dt * 3; if (CUI.cl[k].z > CUI.cz + 7) CUI.cl[k].etat = CL_VIDE; break;
        } }
    if (JX.etat == JX_FIN) jxCamera(v3(CUI.x + .8f, 2, CUI.cz + 4.3f), v3(CUI.x, .9f, CUI.cz), 3, dt); else jxCamera(v3(CUI.cx + .1f, 4.5f, CUI.cz - 3.7f), v3(CUI.cx + .1f, .55f, CUI.cz + 1.6f), dt > 0 ? 4 : 0, dt);
    if (jeu && JX.reste <= 0) { snprintf(JX.detail, sizeof JX.detail, "%d clients servis, %d repartis le ventre vide", CUI.servis, CUI.partis); jxFinir(JX.score, -1); }
}
static void cuEmpiler(const Assiette *a, V3 p, float angle, float k) { jxPoser("miam-assiette", p, angle, k); for (int i = 0; i < a->n; i++) { float r = a->n > 1 ? .085f * k : 0, b = angle + i * 2 * PI / a->n; jxPoser(CUI.ing[a->ing[i]].modele, vadd(p, v3(sinf(b) * r, (.03f + .035f * (i / 3)) * k, cosf(b) * r)), b, .72f * k); } }
static void cuisineDessiner3D(void) {
    for (int k = 0; k < CUI.ning; k++) { V3 p = v3(cuX(k), hauteurSol(CUI.cx, CUI.cz + 1.4f) + .74f, CUI.cz + 1.4f); int ici = k == CUI.but && JX.etat == JX_JEU; p.y += ici ? .06f + .03f * sinf(TEMPS * 6) : 0; for (int i = 0; i < 3; i++) jxPoser(CUI.ing[k].modele, vadd(p, v3((i - 1) * .15f, i == 1 ? .06f : 0, i == 1 ? -.06f : .05f)), k + i, ici ? 1.12f : .92f); }
    if (CUI.a.n && JX.etat != JX_FIN) { float s = CUI.secoue > 0 ? sinf(CUI.secoue * 40) * .05f : 0; cuEmpiler(&CUI.a, v3(M.x + sinf(M.angle) * .5f + s, M.y + .74f, M.z + cosf(M.angle) * .5f), M.angle, 1.05f); }
    static const char *GR = "gourmands"; cJSON *l = cJSON_GetObjectItem(jxDe(JC_CUISINE), GR); int nl = cJSON_GetArraySize(l);
    for (int k = 0; k < CUI.ncl; k++) { if (!CUI.cl[k].etat || !nl) continue; char n[16]; snprintf(n, sizeof n, "client%d", k); const char *lk = cJSON_GetStringValue(cJSON_GetArrayItem(l, CUI.cl[k].look % nl)); PersoM *m = jxPerso(n, lk ? lk : ""); if (!m) continue;
        int part = (CUI.cl[k].etat == CL_CONTENT && CUI.cl[k].t > 1) || (CUI.cl[k].etat == CL_FACHE && CUI.cl[k].t > .7f); float u = CUI.cl[k].patience / fmaxf(CUI.cl[k].max, 1);
        m->expr = CUI.cl[k].etat == CL_CONTENT ? EX_AMOUR : CUI.cl[k].etat == CL_FACHE ? EX_COLERE : u < .3f ? EX_TRISTE : u < .6f ? EX_PENSIF : EX_JOIE;
        if (CUI.cl[k].etat == CL_CONTENT && !part) persoTenir(m, GE_JOIE); else if (CUI.cl[k].etat == CL_ATTEND && u < .3f) persoTenir(m, GE_BRAS_CROISES); else if (CUI.cl[k].etat == CL_FACHE && !part) persoTenir(m, GE_COLERE); else if (CUI.cl[k].etat == CL_ATTEND && CUI.cl[k].t < 1.2f) persoTenir(m, GE_SALUER);
        V3 p = v3(CUI.cl[k].x, hauteurSol(CUI.cl[k].x, CUI.cl[k].z), CUI.cl[k].z); jxPersoDessiner(m, p, part ? 0 : PI, part || CUI.cl[k].etat == CL_ARRIVE ? TEMPS * 13 : 0, k); m->expr = part ? EX_JOIE : m->expr;
        if (CUI.cl[k].etat == CL_CONTENT) cuEmpiler(&CUI.rec[CUI.cl[k].rec].a, vadd(p, v3(0, .74f, part ? .42f : -.42f)), 0, .95f); }
}
/* une petite marmite dessinée : « à cuire » */
static void vMarmite(float x, float y, float s, unsigned c) { vRectR(x - s, y - s * .5f, s * 2, s * 1.25f, s * .55f, C4(0x4a4a60, 1)); vRectR(x - s * 1.1f, y - s * .62f, s * 2.2f, s * .32f, s * .16f, C4(0x6a6a86, 1)); vRectR(x - s * .8f, y - s * .36f, s * 1.6f, s * .2f, s * .1f, C4(c, 1)); for (int k = -1; k <= 1; k += 2) vDisque(x + k * s * 1.12f, y - s * .1f, s * .2f, C4(0xf2b63a, 1)); }
static void cuisineDessiner2D(void) {
    char b[60]; float x, y; if (JX.etat == JX_FIN) return;
    vChrono(JX.reste, 640, 44); snprintf(b, sizeof b, "%d", JX.score); vPastille(b, 800, 44, 28, 0xffe28a);
    for (int k = 0; k < CUI.ncl; k++) if (CUI.cl[k].etat == CL_ATTEND && m4ecran(VP, v3(CUI.cl[k].x, 1.62f, CUI.cl[k].z), &x, &y)) {
        Assiette *a = &CUI.rec[CUI.cl[k].rec].a; int n = a->n + a->cuit; float w = fmaxf(fmaxf(n * 50 + 22.f, 128), largeurTexte(CUI.rec[CUI.cl[k].rec].nom, 17 * MJK) / MJK + 26), u = CUI.cl[k].patience / CUI.cl[k].max, X = (x - MJX) / MJK, Y = fmaxf((y - MJY) / MJK - 58, 118); int bon = CUI.a.n && cuPareil(a, &CUI.a); if (u < .25f) X += sinf(TEMPS * 30) * 2.5f;
        lotTri(vx(X - 12), vy(Y + 44), vx(X + 12), vy(Y + 44), vx(X), vy(Y + 62), C4(bon ? 0x5f9e4a : 0x6b4229, 1)); vRectR(X - w / 2 - 4, Y - 46, w + 8, 94, 24, C4(bon ? 0x5f9e4a : 0x6b4229, 1)); vRectR(X - w / 2, Y - 42, w, 86, 20, C4(bon ? 0xe6ffd8 : 0xfffaf0, 1));
        for (int i = 0; i < a->n; i++) jxIcone(CUI.ing[a->ing[i]].modele, X - (n - 1) * 25 + i * 50, Y + 8, 46, .4f); if (a->cuit) vMarmite(X + (n - 1) * 25, Y - 2, 17, 0xffa04a);
        vBarre(X - w / 2 + 14, Y + 26, w - 28, 9, u, u > .5f ? 0x7fc87a : u > .25f ? 0xf2b63a : 0xe8503e); vTexte(CUI.rec[CUI.cl[k].rec].nom, X, Y - 29, 17, 0x8a6a4a); }
    if (CUI.bulleT > 0 && m4ecran(VP, vadd(CUI.bulleP, v3(0, (1.4f - CUI.bulleT) * .5f, 0)), &x, &y)) vTitre(CUI.bulle, (x - MJX) / MJK, (y - MJY) / MJK, 40, 0xffe07a);
    /* l'assiette du moment, et la barre des ingrédients */
    if (CUI.a.n) { float w = CUI.a.n * 52 + 40 + CUI.a.cuit * 44, s = CUI.secoue > 0 ? sinf(CUI.secoue * 40) * 8 : 0; vRectR(640 - w / 2 - 4 + s, 516, w + 8, 72, 36, C4(CUI.a.cuit ? 0xe8642c : 0x6b4229, 1)); vRectR(640 - w / 2 + s, 520, w, 64, 32, C4(0xffffff, 1)); for (int i = 0; i < CUI.a.n; i++) jxIcone(CUI.ing[CUI.a.ing[i]].modele, 640 - (CUI.a.n - 1) * 26 - CUI.a.cuit * 22 + i * 52 + s, 562, 46, .4f); if (CUI.a.cuit) vMarmite(640 + w / 2 - 36 + s, 551, 16, 0xffa04a);
        if (TACTILE) vBouton("Vider", 640 + w / 2 + 14 < 760 ? 760 : 640 + w / 2 + 14, 526, 110, 50, 0, 0xe8dcc8); }
    for (int k = 0; k <= CUI.ning; k++) { float X = CU_BX(k); int ici = k == CUI.but; vRectR(X - 44, 614 - ici * 8, 88, 92, 22, C4(ici ? 0xe8642c : 0x6b4229, 1)); vRectR(X - 40, 618 - ici * 8, 80, 84, 18, C4(k == CUI.ning ? 0xffe3c0 : 0xfffaf0, 1));
        if (k < CUI.ning) { jxIcone(CUI.ing[k].modele, X, 658 - ici * 8, 50, .4f + (ici ? TEMPS : 0)); vTexte(CUI.ing[k].nom, X, 688 - ici * 8, 15, 0x6b4229); }
        else { vMarmite(X, 650 - ici * 8, 23, CUI.enCuisson ? 0xffa04a : 0x8a8aa0); if (CUI.enCuisson) vBarre(X - 30, 684 - ici * 8, 60, 9, 1 - CUI.cuit / fmaxf(jxN(jxDe(JC_CUISINE), "cuisson", 2), .1f), CUI.cuit > 0 ? 0xf2b63a : 0x7fc87a); else vTexte("Marmite", X, 689 - ici * 8, 14, 0x6b4229); } }
    if (JX.etat == JX_JEU && !TACTILE) { vTexte("A : prendre", 130, 640, 20, 0xfffaf0); vTexte("Y : servir", 130, 666, 20, 0xfffaf0); vTexte("Bas : vider", 130, 692, 20, 0xfffaf0); }
    if (TACTILE && JX.etat == JX_JEU) { vBouton("Pause", 20, 16, 150, 56, 0, 0xfff0d8); vRond("Servir", JX_AX, 500, 74, 0xffd45e, .95f); }
}
