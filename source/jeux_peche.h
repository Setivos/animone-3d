/* jeux_peche.h — le concours de pêche (jeux3d.h) : on voit les ombres nager dans la mare. On vise, on lance (A), on ferre quand le bouchon plonge (A),
   puis on ramène en tenant A sans casser la ligne (elle devient rouge). Le poids de toutes les prises fait le score ; trois pêcheurs font pareil en face.
   Réglages (jeux3d.json → peche) : « mare » [centre x, y, demi-largeur, demi-hauteur], « poissons » (part de chacun, kilos, force), « rivaux ». */
#pragma once
#define PQ_MAX 12
enum { PQ_VISE, PQ_LANCE, PQ_ATTEND, PQ_MORD, PQ_TIRE, PQ_PRISE, PQ_RATE };
typedef struct { int sorte; float kg, x, z, bx, bz, angle, v, t, curieux; } Ombre3;
static struct {
    float cx, cz, rx, rz, px, pz, pa; Ombre3 o[PQ_MAX]; int n;
    int etat, qui; float t, vx, vz, attente, tension, dist, dist0, fin; int touches; V3 bouchon;
    float kilos, plus; int prises; struct { float kg, but, t; char mot[24]; float motT; V3 p; float a; } r[3]; int nr; JxAni pris; float prisKg; char prisNom[40];
} PQ;
static Mesh PQ_OMBRE;
static cJSON *pqSorte(int k) { return cJSON_GetArrayItem(cJSON_GetObjectItem(jxDe(JC_PECHE), "poissons"), k); }
static int pqDans(float x, float z, float k) { float a = (x - PQ.cx) / (PQ.rx * k), b = (z - PQ.cz) / (PQ.rz * k); return a * a + b * b < 1; }
static void pqBut(Ombre3 *o) { for (int i = 0; i < 20; i++) { o->bx = PQ.cx + (jxAlea() * 2 - 1) * PQ.rx * .85f; o->bz = PQ.cz + (jxAlea() * 2 - 1) * PQ.rz * .85f; if (pqDans(o->bx, o->bz, .85f)) break; } o->t = 2 + jxAlea() * 4; }
static void pqNeuf(Ombre3 *o) {
    memset(o, 0, sizeof *o); cJSON *l = cJSON_GetObjectItem(jxDe(JC_PECHE), "poissons"), *p; float total = 0; cJSON_ArrayForEach(p, l) total += jxN(p, "part", 10);
    float r = jxAlea() * total; int k = 0; cJSON_ArrayForEach(p, l) { r -= jxN(p, "part", 10); if (r <= 0) break; k++; } if (k >= cJSON_GetArraySize(l)) k = 0;
    p = pqSorte(k); o->sorte = k; float u = jxAlea(); o->kg = lerpf(jxN(p, "min", 1), jxN(p, "max", 2), u * u); pqBut(o); o->x = o->bx; o->z = o->bz; pqBut(o); o->angle = jxAlea() * 6;
}
static float pqTaille(const Ombre3 *o) { return .34f + .2f * sqrtf(o->kg); }
static void peche3Debut(void) {
    cJSON *j = jxDe(JC_PECHE), *r; memset(&PQ, 0, sizeof PQ); PQ.qui = -1;
    PQ.cx = jxL(j, "mare", 0, C.L / 2.f); PQ.cz = jxL(j, "mare", 1, C.H / 2.f); PQ.rx = jxL(j, "mare", 2, 3); PQ.rz = jxL(j, "mare", 3, 3);
    PQ.px = jxL(j, "place", 0, PQ.cx + PQ.rx + 1); PQ.pz = jxL(j, "place", 1, PQ.cz); PQ.pa = atan2f(PQ.cx - PQ.px, PQ.cz - PQ.pz); jxAller(PQ.px, PQ.pz, PQ.pa);
    PQ.n = (int)clampf(jxN(j, "nombre", 6), 1, PQ_MAX); for (int i = 0; i < PQ.n; i++) pqNeuf(&PQ.o[i]);
    cJSON_ArrayForEach(r, cJSON_GetObjectItem(j, "rivaux")) if (PQ.nr < 3) { int k = PQ.nr++; PQ.r[k].but = jxL(r, "kilos", JX.niv, 8) * (.85f + .3f * jxAlea()); PQ.r[k].t = 5 + jxAlea() * 6; PQ.r[k].p = v3(jxL(r, "place", 0, PQ.cx), 0, jxL(r, "place", 1, PQ.cz)); PQ.r[k].p.y = hauteurSol(PQ.r[k].p.x, PQ.r[k].p.z); PQ.r[k].a = atan2f(PQ.cx - PQ.r[k].p.x, PQ.cz - PQ.r[k].p.z); }
    PQ.vx = PQ.cx + (PQ.px - PQ.cx) * .25f; PQ.vz = PQ.cz; musiqueMoment("peche", SONG_ARCHIPEL);
}
static void pqEtat(int e) { PQ.etat = e; PQ.t = 0; }
static void peche3Maj(float dt) {
    int jeu = JX.etat == JX_JEU; if (dt > .05f) dt = .05f; float duree = jxN(jxDe(JC_PECHE), "secondes", 90), coule = 1 - JX.reste / fmaxf(duree, 1);
    if (jeu) { JX.reste -= dt; PQ.t += dt; }
    float ca = sinf(PQ.pa), cb = cosf(PQ.pa);
    if (jeu) {
        for (int i = 0; i < PQ.nr; i++) { PQ.r[i].t -= dt; PQ.r[i].motT -= dt; if (PQ.r[i].t < 0) { PQ.r[i].t = 5 + jxAlea() * 8; float g = fmaxf(PQ.r[i].but * coule - PQ.r[i].kg, 0) * (.7f + .5f * jxAlea()); if (g > .2f) { PQ.r[i].kg += g; snprintf(PQ.r[i].mot, 24, "+%.1f kg", g); PQ.r[i].motT = 1.6f; natureEclabousser(vadd(PQ.r[i].p, v3(sinf(PQ.r[i].a) * 1.9f, -.05f, cosf(PQ.r[i].a) * 1.9f)), .8f, 1); } } }
        switch (PQ.etat) {
        case PQ_VISE: {                                   /* bâton : le rond glisse sur l'eau ; on regarde la mare depuis le ponton */
            float mx = JE.mx, my = -JE.my, nx = PQ.vx + (-cb * mx + ca * my) * 3.4f * dt, nz = PQ.vz + (ca * mx + cb * my) * 3.4f * dt;
            if (pqDans(nx, nz, .95f)) { PQ.vx = nx; PQ.vz = nz; } else if (pqDans(nx, PQ.vz, .95f)) PQ.vx = nx; else if (pqDans(PQ.vx, nz, .95f)) PQ.vz = nz;
            if (TACTILE && IN.tap && !JE.a) { V3 p; float mieux = 1e9f, bx = PQ.vx, bz = PQ.vz; for (float x = PQ.cx - PQ.rx; x <= PQ.cx + PQ.rx; x += .2f) for (float z = PQ.cz - PQ.rz; z <= PQ.cz + PQ.rz; z += .2f) { float sx, sy; p = v3(x, -.1f, z); if (!pqDans(x, z, .95f) || !m4ecran(VP, p, &sx, &sy)) continue; float e = hypotf(sx - IN.tx, sy - IN.ty); if (e < mieux) { mieux = e; bx = x; bz = z; } } if (mieux < 60 * MJK) { PQ.vx = bx; PQ.vz = bz; } }
            if (JE.a) { pqEtat(PQ_LANCE); persoGeste(&JOUEUR, GE_LANCE_LIGNE, 0); sfx_throw(); } break; }
        case PQ_LANCE: if (PQ.t > .95f) { PQ.bouchon = v3(PQ.vx, -.12f, PQ.vz); natureEclabousser(PQ.bouchon, .4f, 1); sfx_eau(); pqEtat(PQ_ATTEND); PQ.qui = -1; PQ.touches = 0; PQ.attente = .4f + jxAlea() * .5f; } break;
        case PQ_ATTEND: {
            if (JE.a) { if (PQ.qui >= 0 && PQ.attente < .8f) jxMot("Trop tôt !", 0xffc0a0, .7f); if (PQ.qui >= 0) { pqBut(&PQ.o[PQ.qui]); PQ.o[PQ.qui].v = 2.6f; } PQ.qui = -1; pqEtat(PQ_VISE); break; }
            if (PQ.qui < 0) { float md = 2.6f + PQ.t * .35f; for (int i = 0; i < PQ.n; i++) { float d = hypotf(PQ.o[i].x - PQ.vx, PQ.o[i].z - PQ.vz); if (d < md) { md = d; PQ.qui = i; } } if (PQ.qui >= 0) PQ.touches = (int)(jxAlea() * 3); break; }
            Ombre3 *o = &PQ.o[PQ.qui]; o->bx = PQ.vx - sinf(o->angle) * .3f; o->bz = PQ.vz - cosf(o->angle) * .3f; if (hypotf(o->x - PQ.vx, o->z - PQ.vz) > .55f) break;
            if ((PQ.attente -= dt) <= 0) { if (PQ.touches-- > 0) { PQ.attente = .45f + jxAlea() * .7f; natureRond(PQ.vx, PQ.vz, .35f); sfx_move(); } else { pqEtat(PQ_MORD); natureEclabousser(PQ.bouchon, .7f, 1); sfx_encounter(); vibrer(.6f, .2f); persoGeste(&JOUEUR, GE_TOUCHE, 0); } } break; }
        case PQ_MORD: { static const float DELAI[3] = {1.15f, .85f, .65f};
            if (JE.a) { Ombre3 *o = &PQ.o[PQ.qui]; pqEtat(PQ_TIRE); PQ.dist = PQ.dist0 = hypotf(o->x - PQ.px, o->z - PQ.pz) - .7f; PQ.tension = .3f; persoGeste(&JOUEUR, GE_FERRER, 0); sfx_ok(); }
            else if (PQ.t > DELAI[JX.niv]) { jxMot("Il est parti...", 0xd8e8ff, .9f); pqBut(&PQ.o[PQ.qui]); PQ.o[PQ.qui].v = 3; PQ.qui = -1; persoGeste(&JOUEUR, GE_RATE, 0); pqEtat(PQ_RATE); } break; }
        case PQ_TIRE: { Ombre3 *o = &PQ.o[PQ.qui]; float f = jxN(pqSorte(o->sorte), "force", 40) / 100 * (.85f + .15f * JX.niv), vague = .5f + .5f * sinf(PQ.t * 2.3f + o->kg * 3), tire = vague * vague * f;
            if (JE.tenu) { PQ.dist -= dt * (1.75f - 1.05f * f) * (1 - .55f * tire); PQ.tension += dt * (.3f + 1.15f * tire + .2f * f); } else { PQ.tension -= dt * (.95f - .25f * f); PQ.dist += dt * tire * .7f; }
            if (PQ.tension < 0) PQ.tension = 0; if (PQ.dist > PQ.dist0 + 1) PQ.dist = PQ.dist0 + 1;
            float ec = sinf(PQ.t * (2 + f * 2)) * .5f * clampf(PQ.dist, 0, 1); o->x = PQ.px + ca * (PQ.dist + .7f) - cb * ec; o->z = PQ.pz + cb * (PQ.dist + .7f) + ca * ec; o->angle = PQ.pa + sinf(PQ.t * 5) * .5f; PQ.bouchon = v3(o->x, -.14f, o->z);
            if (fmodf(PQ.t, .22f) < dt) natureEclabousser(PQ.bouchon, .25f + tire * .6f, 1);
            if (PQ.tension >= 1) { jxMot("La ligne a cassé !", 0xffa08a, 1); sfx_miss(); vibrer(.8f, .25f); pqBut(o); o->v = 3.4f; PQ.qui = -1; persoGeste(&JOUEUR, GE_RATE, 0); pqEtat(PQ_RATE); }
            else if (PQ.dist <= .15f) { cJSON *p = pqSorte(o->sorte); int e = espIdx(jstr(p, "animone", "")); PQ.prisKg = roundf(o->kg * 10) / 10; PQ.kilos += PQ.prisKg; PQ.plus = 1.5f; PQ.prises++; jxAniPoser(&PQ.pris, -1, e); jxAniFaire(&PQ.pris, "saut-de-joie", 3); snprintf(PQ.prisNom, 40, "%s", e >= 0 ? ESP[e].nom : "?");
                natureEclabousser(PQ.bouchon, 1, 1); sfx_capture(); vibrer(.5f, .2f); persoGeste(&JOUEUR, GE_PRISE, 0); pqEtat(PQ_PRISE); JX.score = (int)(PQ.kilos * 100 + .5f); missionEvent(MI_PECHER, "", 1); }
            break; }
        case PQ_PRISE: jxAniMaj(&PQ.pris, 0, PQ.pa + PI, dt); if (PQ.t > 1.5f) { pqNeuf(&PQ.o[PQ.qui]); PQ.qui = -1; pqEtat(PQ_VISE); } break;
        case PQ_RATE: if (PQ.t > .9f) pqEtat(PQ_VISE); break;
        }
    }
    int g = PQ.etat == PQ_VISE ? 0 : PQ.etat == PQ_ATTEND ? GE_PECHER : PQ.etat == PQ_MORD ? GE_TOUCHE : PQ.etat == PQ_TIRE ? GE_FERRER : -1; if (JX.etat != JX_FIN) { if (g > 0 && JOUEUR.geste != g) persoGeste(&JOUEUR, g, 0); else if (!g) persoTenir(&JOUEUR, GE_PECHER); }
    for (int i = 0; i < PQ.n; i++) { Ombre3 *o = &PQ.o[i]; if (i == PQ.qui && PQ.etat >= PQ_TIRE) continue;      /* les ombres se promènent */
        float dx = o->bx - o->x, dz = o->bz - o->z, d = hypotf(dx, dz); int appel = i == PQ.qui; if (d < .15f && !appel) pqBut(o); if ((o->t -= dt) < 0 && !appel) pqBut(o);
        o->angle = angleVers(o->angle, atan2f(dx, dz), clampf(dt * 3, 0, 1)); float v = d < .1f ? 0 : appel ? .95f : .42f; o->v += (v - o->v) * clampf(dt * 2, 0, 1); o->x += sinf(o->angle) * o->v * dt; o->z += cosf(o->angle) * o->v * dt;
        if (!pqDans(o->x, o->z, 1)) { o->x += (PQ.cx - o->x) * dt; o->z += (PQ.cz - o->z) * dt; } }
    if (PQ.plus > 0) PQ.plus -= dt;
    M.x = PQ.px; M.z = PQ.pz; M.angle = PQ.pa; float rec = PQ.etat == PQ_TIRE || PQ.etat == PQ_PRISE ? -.5f : 0;
    if (JX.etat == JX_FIN) jxCamera(v3(PQ.px + ca * 2.9f - cb * .8f, 2.5f, PQ.pz + cb * 2.9f + ca * .8f), v3(PQ.px, .55f, PQ.pz), 3, dt);
    else jxCamera(v3(PQ.px - ca * (3.4f + rec) + cb * .9f, 4.6f + rec, PQ.pz - cb * (3.4f + rec) - ca * .9f), v3(PQ.cx + (PQ.px - PQ.cx) * .25f, -.1f, PQ.cz), dt > 0 ? 3 : 0, dt);
    if (jeu && JX.reste <= 0) { int rang = 1; for (int i = 0; i < PQ.nr; i++) { PQ.r[i].kg = fmaxf(PQ.r[i].kg, PQ.r[i].but * .92f); if (PQ.r[i].kg > PQ.kilos) rang++; }
        snprintf(JX.detail, sizeof JX.detail, "%.1f kg en %d prises : %s", PQ.kilos, PQ.prises, rang == 1 ? "tu gagnes le concours !" : rang == 2 ? "tu finis deuxième." : rang == 3 ? "tu finis troisième." : "tu finis quatrième."); jxFinir((int)(PQ.kilos * 100 + .5f), -1); }
}
static void peche3Dessiner3D(void) {              /* après l'eau */
    if (!PQ_OMBRE.n) { Constr c = {0}; cSphere(&c, transfo(v3(0, 0, .05f), v3(0, 0, 0), v3(.3f, .01f, .52f)), v3(1, 1, 1), 0, 14, 4); cPrisme(&c, transfo(v3(0, 0, -.62f), v3(90, 0, 0), v3(.26f, .2f, .008f)), v3(1, 1, 1), 0); cSphere(&c, transfo(v3(-.28f, 0, .08f), v3(0, 40, 0), v3(.18f, .008f, .09f)), v3(1, 1, 1), 0, 8, 3); cSphere(&c, transfo(v3(.28f, 0, .08f), v3(0, -40, 0), v3(.18f, .008f, .09f)), v3(1, 1, 1), 0, 8, 3); PQ_OMBRE = envoyer(&c); }
    float eau = -.1f; glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glUseProgram(P3); glUniform1f(U3.brut, 1);
    for (int i = 0; i < PQ.n; i++) { Ombre3 *o = &PQ.o[i]; if (i == PQ.qui && PQ.etat == PQ_PRISE) continue; float k = pqTaille(o), w = sinf(TEMPS * (3 + o->v * 5) + i) * .16f;
        dessiner(&PQ_OMBRE, m4mul(m4trans(v3(o->x, eau, o->z)), m4mul(m4rotY(o->angle + w), m4echelle(v3(k, 1, k)))), .07f, .2f, .38f, .52f); }
    glUniform1f(U3.brut, 0); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    if (PQ.etat == PQ_VISE && JX.etat != JX_FIN) { rondEau(v3(PQ.vx, eau + .01f, PQ.vz), .15f, .5f + .04f * sinf(TEMPS * 5)); rondEau(v3(PQ.vx, eau + .01f, PQ.vz), .3f, .2f); }
    /* la canne, le bouchon, le fil */
    if (JX.etat != JX_FIN && PQ.etat != PQ_VISE) { peCanne(&JOUEUR, M.angle);
        if (PQ.etat != PQ_PRISE && PQ.etat != PQ_RATE) { V3 b = PQ.bouchon; float h = 0; if (PQ.etat == PQ_LANCE) { float u = clampf((PQ.t - .45f) / .5f, 0, 1); b = vlerp(CANNE_BOUT, v3(PQ.vx, -.12f, PQ.vz), u); b.y += sinf(u * PI) * .9f; } else h = PQ.etat == PQ_MORD ? .09f + .03f * sinf(PQ.t * 30) : PQ.etat == PQ_ATTEND ? -.02f + .015f * sinf(TEMPS * 3) + (PQ.touches >= 0 && PQ.qui >= 0 && PQ.attente > .35f && PQ.t > 1 ? .03f : 0) : .04f;
            b.y -= h; if (BOUCHON_M.n) dessinerM(&BOUCHON_M, m4trans(b)); V3 av = CANNE_BOUT; for (int i = 1; i <= 6; i++) { float u = i / 6.f; V3 q = vlerp(CANNE_BOUT, vadd(b, v3(0, .2f, 0)), u); if (PQ.etat != PQ_TIRE) q.y -= sinf(u * PI) * .22f; segment(&FIL_M, av, q, .006f); av = q; } } }
    else if (JX.etat != JX_FIN) peCanne(&JOUEUR, M.angle);
    if (PQ.etat == PQ_PRISE) { float u = clampf(PQ.t / .5f, 0, 1); V3 de = v3(PQ.px + sinf(PQ.pa) * 1.3f, eau, PQ.pz + cosf(PQ.pa) * 1.3f), a = v3(PQ.px + sinf(PQ.pa) * .75f, M.y + .75f, PQ.pz + cosf(PQ.pa) * .75f), p = vlerp(de, a, u); p.y += sinf(u * PI) * .9f; float k = clampf(.42f + .07f * PQ.prisKg, .4f, .95f) * (PQ.t > 1.2f ? fmaxf(1 - (PQ.t - 1.2f) * 3, .05f) : 1); jxAniDessiner(&PQ.pris, p, PQ.pa + .5f + PQ.t * 1.4f, k, -99); }
    cJSON *r; int i = 0; cJSON_ArrayForEach(r, cJSON_GetObjectItem(jxDe(JC_PECHE), "rivaux")) if (i < PQ.nr) { PersoM *m = jxPerso(jstr(r, "nom", "?"), jstr(r, "tenue", "")); if (m) { if (JX.etat == JX_FIN) persoTenir(m, GE_APPLAUDIR); else { int ge = PQ.r[i].motT > 0 ? GE_PRISE : GE_PECHER; if (m->geste != ge) persoGeste(m, ge, 0); }
            jxPersoDessiner(m, PQ.r[i].p, PQ.r[i].a, 0, i * 1.7f); if (JX.etat != JX_FIN) { peCanne(m, PQ.r[i].a); V3 b = vadd(PQ.r[i].p, v3(sinf(PQ.r[i].a) * 1.9f, 0, cosf(PQ.r[i].a) * 1.9f)); b.y = -.13f + .015f * sinf(TEMPS * 3 + i); if (PQ.r[i].motT <= 0) { dessinerM(&BOUCHON_M, m4trans(b)); segment(&FIL_M, CANNE_BOUT, vadd(b, v3(0, .2f, 0)), .006f); } } } i++; }
}
static void peche3Dessiner2D(void) {
    char b[80]; if (JX.etat == JX_FIN) return; float x, y;
    vChrono(JX.reste, 640, 48);
    /* le tableau : moi et les trois pêcheurs, du plus lourd au plus léger */
    int nl = PQ.nr + 1; vRectR(1010, 18, 250, 26 + nl * 38.f, 24, C4(0x6b4229, .8f)); vRectR(1015, 23, 240, 16 + nl * 38.f, 20, C4(0xfff3dc, .95f));
    int fait[4] = {0}; for (int l = 0; l < nl; l++) { int m = -1; float mk = -1; for (int k = 0; k < nl; k++) { float kg = k ? PQ.r[k - 1].kg : PQ.kilos; if (!fait[k] && kg > mk) { mk = kg; m = k; } } fait[m] = 1; float yy = 50 + l * 38;
        if (!m) vRectR(1022, yy - 18, 226, 36, 16, C4(0xffd98a, 1)); vGauche(m ? jstr(cJSON_GetArrayItem(cJSON_GetObjectItem(jxDe(JC_PECHE), "rivaux"), m - 1), "nom", "?") : "Toi", 1036, yy, 22, 0x3a2c3a); snprintf(b, sizeof b, "%.1f kg", mk); vTexte(b, 1204, yy, 22, 0x9a5a3a); }
    for (int i = 0; i < PQ.nr; i++) if (PQ.r[i].motT > 0 && m4ecran(VP, vadd(PQ.r[i].p, v3(0, 1.7f, 0)), &x, &y)) vTitre(PQ.r[i].mot, (x - MJX) / MJK, (y - MJY) / MJK, 26, 0xffffff);
    static const char *AIDE[2][7] = {{"Vise une ombre avec le bâton, lance avec A", "", "Attends que le bouchon plonge...", "Appuie sur A !", "Tiens A pour ramener, relâche si ça devient rouge", "", ""}, {"Touche l'eau pour viser, puis « Lancer »", "", "Attends que le bouchon plonge...", "Ferre !", "Tiens le bouton pour ramener, relâche si ça devient rouge", "", ""}};
    if (JX.etat == JX_JEU && AIDE[TACTILE][PQ.etat][0] && PQ.etat != PQ_MORD) vPastille(AIDE[TACTILE][PQ.etat], 600, 670, 22, 0xfff6e6);
    if (PQ.etat == PQ_MORD && m4ecran(VP, vadd(PQ.bouchon, v3(0, .5f, 0)), &x, &y)) { float k = 1 + .15f * sinf(PQ.t * 24); vTitre("!", (x - MJX) / MJK, (y - MJY) / MJK - 20, 90 * k, 0xffd45e); }
    if (PQ.etat == PQ_TIRE) { unsigned c = PQ.tension > .78f ? 0xe8503e : PQ.tension > .5f ? 0xf2b63a : 0x7fc87a; float sec = PQ.tension > .78f ? sinf(TEMPS * 50) * 4 : 0; vGauche("Ligne", 392 + sec, 590, 22, 0xfffaf0); vBarre(480 + sec, 578, 330, 26, PQ.tension, c); vGauche("Prise", 392, 628, 22, 0xfffaf0); vBarre(480, 616, 330, 26, 1 - PQ.dist / fmaxf(PQ.dist0, .1f), 0x6fb8ea); }
    if (PQ.etat == PQ_PRISE) { snprintf(b, sizeof b, "%s : %.1f kg !", PQ.prisNom, PQ.prisKg); vTitre(b, 640, 180, 50, 0xffe07a); }
    jxBoutonsDessiner(PQ.etat == PQ_VISE ? "Lancer" : PQ.etat == PQ_MORD ? "Ferrer" : PQ.etat == PQ_TIRE ? "Tirer" : "A", NULL);
}
