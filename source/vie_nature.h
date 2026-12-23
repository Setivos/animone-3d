/* vie_nature.h — la petite vie autour du joueur (demande de steve, 2026-12-22 : idées 1, 2, 9 et 10 ; la nature elle-même : nature.h) :
   ceux qui marchent écartent l'herbe, laissent des traces et éclaboussent ; des oiseaux picorent et s'envolent quand on approche, un vol
   passe au loin ; des papillons au-dessus des fleurs ; des poissons à la surface, qui sautent parfois ; la pluie qui tombe sur l'eau.
   Les modèles se changent dans l'admin (Modèles 3D → Décors : vie-oiseau, vie-oiseau-aile, vie-papillon, vie-papillon-aile, vie-poisson,
   vie-poisson-queue ; les parties blanches prennent la couleur tirée dans nature3d.json « vie »). Tout est tiré avec natAlea (jamais rand). */
#pragma once
enum { VM_OISEAU, VM_OISEAU_AILE, VM_PAPILLON, VM_PAPILLON_AILE, VM_POISSON, VM_POISSON_QUEUE, VM_N };
static Constr VIE_M[VM_N]; static int VIE_LU;
static void vieModeles(void) {
    static const char *N[VM_N] = {"vie-oiseau", "vie-oiseau-aile", "vie-papillon", "vie-papillon-aile", "vie-poisson", "vie-poisson-queue"};
    if (VIE_LU) return; VIE_LU = 1;
    for (int i = 0; i < VM_N; i++) { cJSON *d = decorJSON(N[i]); if (d) { MB = m4id(); meubleFormes(&VIE_M[i], d); } }
}
/* tous les petits animaux de l'image : un seul maillage, donc un seul appel de dessin */
static Constr VIE_LOT; static GLuint VIE_VBO;
static void vieAjouter(int modele, M4 m, V3 teinte, int retourne) {      /* retourne : la matrice est un miroir (l'aile gauche) */
    const Constr *s = &VIE_M[modele];
    for (int i = 0; i < s->n; i++) { const float *d = s->v + (size_t)(retourne ? i - i % 3 + 2 - i % 3 : i) * VF; int blanc = d[6] > .985f && d[7] > .985f && d[8] > .985f;
        cPointT(&VIE_LOT, m4point(m, v3(d[0], d[1], d[2])), vnorm(m4dir(m, v3(d[3], d[4], d[5]))), blanc ? teinte : v3(d[6], d[7], d[8]), d[9], d[10], d[11], d[12]); }
}
static void vieAiles(int modele, M4 corps, float bat, V3 teinte) {
    vieAjouter(modele, m4mul(corps, m4rotZ(bat)), teinte, 0); vieAjouter(modele, m4mul(corps, m4mul(m4echelle(v3(-1, 1, 1)), m4rotZ(bat))), teinte, 1);
}
static V3 vieCouleur(const char *liste, int k) { cJSON *l = cJSON_GetObjectItem(natJ("vie"), liste); int n = cJSON_GetArraySize(l); const char *h = n ? cJSON_GetStringValue(cJSON_GetArrayItem(l, k % n)) : NULL; return h ? couleurHex(h) : v3(1, 1, 1); }

/* ---------------------------------------------------------------- les oiseaux */
#define MAX_OIS 10
enum { OI_RIEN, OI_ARRIVE, OI_POSE, OI_PART };
typedef struct { int etat; V3 p, de, but, v; float angle, t, attente, saut, bat, duree; int coul, perche; } Oiseau;
static Oiseau OIS[MAX_OIS]; static struct { int on; float t, attente; V3 de, v; } VOLEE = {.attente = 25};
#define MAX_PAPI 12
static struct { int on; float x, z, h, t, angle; V3 p; int coul; } PAPI[MAX_PAPI];
#define MAX_POI 10
static struct { int on; float x, z, bx, bz, angle, t, saut, y; int coul; } POI[MAX_POI];
static int VIE_FORCE;           /* scénario de test : tout de suite, sans attendre */

static int vieBeau(void) { return natureDehors() && nuitFacteur() < .5f && strcmp(C.meteo, "pluie") && strcmp(C.meteo, "orage"); }
static int vieNombre(const char *cle, int max) { int n = (int)natN("vie", cle, 6); if (natureQualite() == NQ_LEGERE) n /= 2; return n < 0 ? 0 : n > max ? max : n; }
static int vieCaseSol(int x, int z) { return x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1 && !C.bloque[z][x] && !C.herbe[z][x] && strchr(".,:=hktoz", C.sol[z][x]); }
static void oiseauFaire(Oiseau *o, int i) {
    memset(o, 0, sizeof *o); o->attente = 3 + natAlea() * 9;
    for (int k = 0; k < 30; k++) {
        float a = natAlea() * 2 * PI, d = 5 + natAlea() * 8; int x = (int)floorf(M.x + sinf(a) * d), z = (int)floorf(M.z + cosf(a) * d);
        if (i % 3 && OIS[i - 1].etat && !OIS[i - 1].perche) { x = (int)floorf(OIS[i - 1].but.x + (natAlea() - .5f) * 3); z = (int)floorf(OIS[i - 1].but.z + (natAlea() - .5f) * 3); }      /* en petit groupe */
        if (x < 0 || z < 0 || x >= C.L || z >= C.H) continue;
        int arbre = i % 3 == 0 && C.cime[z][x] > 16; if (!arbre && !vieCaseSol(x, z)) continue;
        o->perche = arbre; o->but = v3(x + .5f + (arbre ? 0 : natAlea() - .5f) * .7f, arbre ? svCime(x, z) : hauteurSol(x + .5f, z + .5f), z + .5f + (arbre ? 0 : natAlea() - .5f) * .7f);
        a = natAlea() * 2 * PI; o->de = vadd(o->but, v3(sinf(a) * 9, 6 + natAlea() * 2, cosf(a) * 9)); o->p = o->de; o->etat = OI_ARRIVE; o->duree = 2.6f; o->coul = i / 3 + (int)(natAlea() * 2); o->angle = a + PI;
        if (VIE_FORCE) { o->etat = OI_POSE; o->p = o->but; o->t = 0; o->attente = 60; }
        return; }
}
static void oiseauxMaj(float dt) {
    int n = vieBeau() && strcmp(C.ambNom, "volcan") ? vieNombre("oiseaux", MAX_OIS) : 0;
    for (int i = 0; i < MAX_OIS; i++) { Oiseau *o = &OIS[i]; o->t += dt;
        float dx = o->p.x - M.x, dz = o->p.z - M.z, d = sqrtf(dx * dx + dz * dz);
        switch (o->etat) {
        case OI_RIEN: if (i < n && (o->attente -= dt) <= 0) oiseauFaire(o, i); break;
        case OI_ARRIVE: { float u = clampf(o->t / o->duree, 0, 1), e = u * u * (3 - 2 * u); o->p = vlerp(o->de, o->but, e); o->p.y = lerpf(o->de.y, o->but.y, 1 - (1 - u) * (1 - u)); o->bat += dt * (12 + 14 * u);
            if (u >= 1) { o->etat = OI_POSE; o->t = 0; o->attente = 8 + natAlea() * 18; } break; }
        case OI_POSE:
            if ((o->saut -= dt) < -1.2f - natAlea() * 2) { o->saut = .22f; o->angle += (natAlea() - .5f) * 2.4f;       /* un petit saut de côté */
                float nx = o->p.x + sinf(o->angle) * .3f, nz = o->p.z + cosf(o->angle) * .3f; if (!o->perche && vieCaseSol((int)floorf(nx), (int)floorf(nz)) && fabsf(hauteurSol(nx, nz) - o->but.y) < .05f) { o->de = o->p; o->but = v3(nx, o->but.y, nz); } else { o->de = o->p; } }
            if (!o->perche && o->saut > 0) { float u = 1 - o->saut / .22f; o->p = vlerp(o->de, o->but, u); o->p.y = o->but.y + sinf(u * PI) * .1f; } else o->p.y = o->but.y;
            if (d < (M.course || M.monture ? 3.6f : o->perche ? 1.4f : 2.3f) || i >= n || (o->attente -= dt) < 0) {
                float a = d > .01f ? atan2f(dx, dz) + (natAlea() - .5f) * .8f : natAlea() * 6; o->etat = OI_PART; o->t = 0; o->angle = a; o->v = v3(sinf(a) * 2.6f, 2.4f, cosf(a) * 2.6f);
                if (!o->perche && d < 5) naturePoussiere(o->p, couleurSol(C.sol[(int)clampf(o->p.z, 0, C.H - 1)][(int)clampf(o->p.x, 0, C.L - 1)]), .3f); }
            break;
        case OI_PART: o->v.x *= 1 + dt * .5f; o->v.z *= 1 + dt * .5f; o->p = vadd(o->p, vmul(o->v, dt)); o->bat += dt * 26; if (o->t > 4) { o->etat = OI_RIEN; o->attente = 6 + natAlea() * 12; } break;
        }
        if (o->etat && o->etat != OI_PART && d > 26) { o->etat = OI_RIEN; o->attente = natAlea() * 3; }
    }
    /* de temps en temps, un vol en V traverse le paysage, devant la caméra */
    if (VOLEE.on) { VOLEE.t += dt; if (VOLEE.t > 14 || !n) { VOLEE.on = 0; VOLEE.attente = 35 + natAlea() * 40; } }
    else if (n && natOui("vie", "vols") && (VOLEE.attente -= dt) < 0) { float a = M.camAngle, c = natAlea() < .5f ? -1 : 1; V3 av = v3(-sinf(a), 0, -cosf(a)), dr = v3(cosf(a) * c, 0, -sinf(a) * c);
        VOLEE.on = 1; VOLEE.t = 0; VOLEE.v = vmul(dr, 3.2f); VOLEE.de = vadd(v3(M.x, M.y + 5, M.z), vadd(vmul(av, 15 + natAlea() * 6), vmul(dr, -22))); }
}
static void oiseauAjouter(V3 p, float angle, float bat, int vole, float penche, V3 col) {
    M4 m = m4mul(m4trans(p), m4mul(m4rotY(angle), m4rotX(penche))); vieAjouter(VM_OISEAU, m, col, 0);
    vieAiles(VM_OISEAU_AILE, m4mul(m, m4trans(v3(0, .1f, 0))), vole ? sinf(bat) * .9f : -1.25f, col);
}
static void oiseauxDessiner(void) {
    for (int i = 0; i < MAX_OIS; i++) { Oiseau *o = &OIS[i]; if (!o->etat) continue;
        float pic = o->etat == OI_POSE && !o->perche && o->saut < -.3f ? fmaxf(0, sinf(o->t * 9 + i)) * (sinf(o->t * 1.1f + i * 2) > 0 ? .9f : 0) : 0;      /* il picore, par moments */
        oiseauAjouter(o->p, o->angle, o->bat, o->etat != OI_POSE, o->etat == OI_PART ? -.35f : pic, vieCouleur("couleursOiseaux", o->coul)); }
    if (VOLEE.on) for (int k = 0; k < 7; k++) { V3 d = vnorm(VOLEE.v), c = v3(d.z, 0, -d.x); int r = (k + 1) / 2, s = k & 1 ? 1 : -1;
        V3 p = vadd(vadd(VOLEE.de, vmul(VOLEE.v, VOLEE.t)), vadd(vmul(d, -.9f * r), vmul(c, .75f * r * s))); p.y += sinf(TEMPS * 1.4f + k) * .12f;
        oiseauAjouter(p, atan2f(d.x, d.z), TEMPS * 11 + k * .8f, 1, 0, v3(.96f, .95f, .93f)); }
}

/* ---------------------------------------------------------------- les papillons : au-dessus des prés fleuris */
static void papillonsMaj(float dt) {
    int n = vieBeau() && strcmp(C.meteo, "neige") && strcmp(C.ambNom, "volcan") && strcmp(C.ambNom, "neige") ? vieNombre("papillons", MAX_PAPI) : 0;
    for (int i = 0; i < MAX_PAPI; i++) {
        if (PAPI[i].on && (i >= n || fabsf(PAPI[i].x - M.x) + fabsf(PAPI[i].z - M.z) > 22)) PAPI[i].on = 0;
        if (!PAPI[i].on && i < n) for (int k = 0; k < 4; k++) { int x = (int)floorf(M.x + (natAlea() - .5f) * 22), z = (int)floorf(M.z + (natAlea() - .5f) * 20);
            if (x < 1 || z < 1 || x >= C.L - 1 || z >= C.H - 1 || !strchr(",h", C.sol[z][x])) continue;
            PAPI[i].on = 1; PAPI[i].x = x + .5f; PAPI[i].z = z + .5f; PAPI[i].h = hauteurSol(x + .5f, z + .5f); PAPI[i].t = natAlea() * 50; PAPI[i].coul = (int)(natAlea() * 20); break; }
        if (!PAPI[i].on) continue;
        float t = PAPI[i].t += dt; V3 p = v3(PAPI[i].x + sinf(t * .7f) * .9f + sinf(t * 2.3f) * .25f, PAPI[i].h + .55f + .22f * sinf(t * 1.9f) + .06f * sinf(t * 9), PAPI[i].z + cosf(t * .55f) * .8f + sinf(t * 1.7f) * .3f), d = vsub(p, PAPI[i].p);
        if (fabsf(d.x) + fabsf(d.z) > 1e-4f) PAPI[i].angle = angleVers(PAPI[i].angle, atan2f(d.x, d.z), clampf(dt * 6, 0, 1)); PAPI[i].p = p;
    }
}
static void papillonsDessiner(void) {
    for (int i = 0; i < MAX_PAPI; i++) if (PAPI[i].on) { V3 c = vieCouleur("couleursPapillons", PAPI[i].coul);
        M4 m = m4mul(m4trans(PAPI[i].p), m4mul(m4rotY(PAPI[i].angle), m4rotX(-.35f))); vieAjouter(VM_PAPILLON, m, c, 0); vieAiles(VM_PAPILLON_AILE, m, .35f + sinf(PAPI[i].t * 15) * .85f, c); }
}

/* ---------------------------------------------------------------- les poissons, à la surface de l'eau de la carte */
static int poissonEau(float x, float z) { int cx = (int)floorf(x), cz = (int)floorf(z); return cx >= 0 && cz >= 0 && cx < C.L && cz < C.H && C.bloque[cz][cx] == 2 && eauBord(cx, cz, x, z) > .22f; }
static void poissonsMaj(float dt) {
    int n = C.eau.n && !C.interieur ? vieNombre("poissons", MAX_POI) : 0;
    for (int i = 0; i < MAX_POI; i++) {
        if (POI[i].on && (i >= n || fabsf(POI[i].x - M.x) + fabsf(POI[i].z - M.z) > 26)) POI[i].on = 0;
        if (!POI[i].on && i < n) for (int k = 0; k < 6; k++) { float x = M.x + (natAlea() - .5f) * 26, z = M.z + (natAlea() - .5f) * 26; if (!poissonEau(x, z)) continue;
            POI[i].on = 1; POI[i].x = POI[i].bx = x; POI[i].z = POI[i].bz = z; POI[i].angle = natAlea() * 6; POI[i].t = natAlea() * 9; POI[i].saut = 0; POI[i].coul = (int)(natAlea() * 20); break; }
        if (!POI[i].on) continue;
        POI[i].t += dt; float dx = POI[i].bx - POI[i].x, dz = POI[i].bz - POI[i].z, d = sqrtf(dx * dx + dz * dz), hx = POI[i].x - M.x, hz = POI[i].z - M.z, peur = M.surf && hx * hx + hz * hz < 4;
        if (d < .15f || peur) for (int k = 0; k < 8; k++) { float a = peur ? atan2f(hx, hz) + (natAlea() - .5f) * 2 : natAlea() * 2 * PI, l = .8f + natAlea() * 2, x = POI[i].x + sinf(a) * l, z = POI[i].z + cosf(a) * l;
            if (poissonEau(x, z) && poissonEau((x + POI[i].x) / 2, (z + POI[i].z) / 2)) { POI[i].bx = x; POI[i].bz = z; break; } }
        POI[i].angle = angleVers(POI[i].angle, atan2f(dx, dz), clampf(dt * 3, 0, 1)); float v = (peur ? 1.6f : .38f + .2f * sinf(POI[i].t * .8f)) * dt, nx = POI[i].x + sinf(POI[i].angle) * v, nz = POI[i].z + cosf(POI[i].angle) * v;
        if (poissonEau(nx, nz)) { POI[i].x = nx; POI[i].z = nz; } else if (poissonEau(nx = POI[i].x + clampf(dx, -v, v), nz = POI[i].z + clampf(dz, -v, v))) { POI[i].x = nx; POI[i].z = nz; }
        else { POI[i].bx = POI[i].x; POI[i].bz = POI[i].z; }      /* la rive est sur son chemin : il choisira un autre but */
        if (POI[i].saut <= 0 && natAlea() < dt * .05f) { POI[i].saut = .75f; natureEclabousser(v3(POI[i].x, EAU_Y, POI[i].z), .25f, 1); }        /* il saute hors de l'eau */
        else if (POI[i].saut > 0 && (POI[i].saut -= dt) <= 0) natureEclabousser(v3(POI[i].x, EAU_Y, POI[i].z), .45f, 1);
        POI[i].y = POI[i].saut > 0 ? EAU_Y + sinf((1 - POI[i].saut / .75f) * PI) * .5f : EAU_Y - .035f;
    }
}
static void poissonsDessiner(void) {
    for (int i = 0; i < MAX_POI; i++) if (POI[i].on) { V3 c = vieCouleur("couleursPoissons", POI[i].coul); float o = sinf(POI[i].t * 7), pente = POI[i].saut > 0 ? -cosf((1 - POI[i].saut / .75f) * PI) * .9f : 0;
        M4 m = m4mul(m4trans(v3(POI[i].x, POI[i].y, POI[i].z)), m4mul(m4rotY(POI[i].angle + o * .14f), m4rotX(pente))); vieAjouter(VM_POISSON, m, c, 0);
        vieAjouter(VM_POISSON_QUEUE, m4mul(m, m4mul(m4trans(v3(0, 0, -.13f)), m4rotY(-o * .55f))), c, 0); }
}

/* ---------------------------------------------------------------- ceux qui marchent : traces, herbe qui s'écarte, éclaboussures */
#define MAX_MARCHEUR 160
static struct { float x, z, pas; int cote; char vu; } MARCH[MAX_MARCHEUR];
static struct { float d, v[4]; } POUSSE_L[MAX_MARCHEUR]; static int NPOUSSE_L;
/* un marcheur (id : sa place dans MARCH) : taille de son pied (m), patte = une patte, haut = sa hauteur au-dessus du sol, nage = dans l'eau */
static void vieMarcheur(int id, float x, float z, float y, float angle, float taille, int patte, float haut, int nage, int heros) {
    if (id < 0 || id >= MAX_MARCHEUR) return;
    float dx = x - MARCH[id].x, dz = z - MARCH[id].z, d = sqrtf(dx * dx + dz * dz), px = x - M.x, pz = z - M.z, loin = sqrtf(px * px + pz * pz);
    if (NPOUSSE_L < MAX_MARCHEUR && loin < 14 && !nage) { POUSSE_L[NPOUSSE_L].d = heros ? -1 : loin; float *v = POUSSE_L[NPOUSSE_L++].v; v[0] = x; v[1] = y + haut; v[2] = z; v[3] = patte && !heros ? .6f : heros && patte ? 1.05f : .8f; }
    MARCH[id].x = x; MARCH[id].z = z; if (!MARCH[id].vu || d > 1.5f) { MARCH[id].vu = 1; MARCH[id].pas = 0; return; }
    if ((MARCH[id].pas += d) < (nage ? .55f : patte ? taille * 2.4f : .42f)) return;
    MARCH[id].pas = 0; int c = MARCH[id].cote = !MARCH[id].cote;
    if (nage) { V3 p = v3(x, EAU_Y, z); if (heros) natureEclabousser(vadd(p, v3(sinf(angle) * .3f, 0, cosf(angle) * .3f)), .45f, 1); else natureRond(x, z, .7f); return; }
    if (haut > .12f || loin > 20) return;
    if (natureFlaqueAu(x, z)) { natureEclabousser(v3(x, hauteurSol(x, z) + .02f, z), heros && M.course ? .8f : .4f, 1); if (heros) sfx_eau(); return; }
    float l = (patte ? taille * .75f : .085f) * (c ? 1 : -1); V3 col; int mou = natureSolMou(x, z, &col);
    natureTrace(x + cosf(angle) * l, z - sinf(angle) * l, angle + (patte ? 0 : (c ? .12f : -.12f)), taille, patte);
    if (heros && (M.course || M.monture) && MOUILLE < .2f && (mou || strchr("=:tdzrG", C.sol[(int)clampf(z, 0, C.H - 1)][(int)clampf(x, 0, C.L - 1)])))
        naturePoussiere(v3(x - sinf(angle) * .15f, hauteurSol(x, z), z - cosf(angle) * .15f), couleurSol(C.sol[(int)clampf(z, 0, C.H - 1)][(int)clampf(x, 0, C.L - 1)]), M.monture ? .9f : .5f);
}
static int viePousseTri(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x < y ? -1 : x > y; }
static void vieMarcheurs(void) {
    NPOUSSE_L = 0;
    vieMarcheur(0, M.x, M.z, M.y, M.angle, M.monture ? .19f : .135f, M.monture, 0, M.surf, 1);
    if (suiveurVisible()) { float h = 0; Espece *e = &ESP[P.equipe[vieSuiveur()].esp]; allureMatrice(&M.suivAl, e, &h); int ix = (int)floorf(M.suiv.x), iz = (int)floorf(M.suiv.z), eau = ix >= 0 && iz >= 0 && ix < C.L && iz < C.H && C.bloque[iz][ix] == 2;
        vieMarcheur(1, M.suiv.x, M.suiv.z, hauteurSol(M.suiv.x, M.suiv.z), M.suivAngle, .1f, 1, h, eau && h < .3f, 0); }
    for (int i = 0; i < C.npnj && i < MAX_PNJ; i++) { Habitant *h = &C.pnj[i]; if ((h->sorte == HB_PNJ || h->sorte == HB_DRESSEUR) && !h->cache) vieMarcheur(10 + i, h->x, h->z, hauteurSol(h->x, h->z), h->angle, .135f, 0, 0, 0, 0); }
    for (int i = 0; i < NPROM; i++) { float h = 0; allureMatrice(&PROM[i].al, &ESP[PROM[i].esp], &h); vieMarcheur(100 + i, PROM[i].x, PROM[i].z, hauteurSol(PROM[i].x, PROM[i].z), PROM[i].angle, .1f, 1, h, 0, 0); }
    for (int i = 0; i < MAX_SAUV; i++) if (SVG.s[i].on) { Sauvage *s = &SVG.s[i]; vieMarcheur(130 + i, s->x, s->z, s->y, s->angle, .1f * fmaxf(s->taille, .5f), 1, fmaxf(0, s->y - hauteurSol(s->x, s->z)), s->hab == HAB_EAU, 0); } else MARCH[130 + i].vu = 0;
    qsort(POUSSE_L, (size_t)NPOUSSE_L, sizeof POUSSE_L[0], viePousseTri);
    for (int i = 0; i < NPOUSSE; i++) for (int k = 0; k < 4; k++) NPOUSSES[i][k] = i < NPOUSSE_L ? POUSSE_L[i].v[k] : 0;
}

/* ---------------------------------------------------------------- à chaque image */
static void natureQualiteMaj(float dt) {        /* « Automatique » : moins de détails si la console passe sous 40 images par seconde pendant 4 s */
    static float lent; if (AUTOTEST || NAT_QUAL != NQ_AUTO || NAT_AUTO >= NQ_LEGERE) return;
    lent = IPS > 0 && IPS < 40 ? lent + dt : 0;
    if (lent > 4) { NAT_AUTO++; lent = -4; SDL_Log("Nature : %.0f i/s, détails %s", IPS, NAT_AUTO == NQ_MOYENNE ? "moyens" : "légers"); }
}
static void natureMaj(void) {
    static float avant; static char carte[40]; float dt = clampf(TEMPS - avant, 0, .05f); avant = TEMPS; vieModeles();
    if (strcmp(carte, C.id)) { snprintf(carte, sizeof carte, "%s", C.id); memset(MARCH, 0, sizeof MARCH); memset(PAPI, 0, sizeof PAPI); memset(POI, 0, sizeof POI); memset(OIS, 0, sizeof OIS); VOLEE.on = 0; for (int i = 0; i < MAX_OIS; i++) OIS[i].attente = natAlea() * 5 + (float)(i / 3); }
    if (dt <= 0) return;
    natureQualiteMaj(dt);
    int pluie = natureDehors() && (!strcmp(C.meteo, "pluie") || !strcmp(C.meteo, "orage"));
    MOUILLE = clampf(MOUILLE + (pluie ? dt / 15 : -dt / 60), 0, 1);
    for (int i = 0; i < NTRACES; i++) TRACES[i].t += dt * (pluie || !strcmp(C.meteo, "neige") ? 2.5f : 1);        /* la pluie et la neige effacent les traces plus vite */
    for (int i = 0; i < NRONDS; i++) if (RONDS[i][3] > 0 && (RONDS[i][2] += dt * .85f) >= 1) RONDS[i][3] = 0;
    for (int i = 0; i < MAX_PART; i++) { Particule *q = &PARTS[i]; if (q->t >= q->duree) continue; q->t += dt; q->v.y -= q->grav * dt; q->p = vadd(q->p, vmul(q->v, dt)); if (q->sorte) q->v = vmul(q->v, 1 - dt * 2); }
    vieMarcheurs(); oiseauxMaj(dt); papillonsMaj(dt); poissonsMaj(dt);
    if (pluie && natureQualite() != NQ_LEGERE) for (int k = 0; k < 2; k++) {       /* les gouttes rebondissent par terre, et font des ronds sur l'eau */
        float x = M.x + (natAlea() - .5f) * 13, z = M.z + (natAlea() - .5f) * 11; int ix = (int)floorf(x), iz = (int)floorf(z); if (ix < 0 || iz < 0 || ix >= C.L || iz >= C.H) continue;
        if (solEau(C.sol[iz][ix]) || natureFlaqueAu(x, z)) { if (natAlea() < .12f) natureRond(x, z, .3f); }
        else if (!C.bloque[iz][ix]) particule(0, v3(x, hauteurSol(x, z) + .02f, z), v3((natAlea() - .5f) * .6f, .8f + natAlea() * .5f, (natAlea() - .5f) * .6f), .22f, .016f, .01f, couleurHex("#e2f0fa"), .7f); }
}
/* le vrai reflet du décor dans l'eau : la scène vue à l'envers, dans une petite image (détails « tous » seulement) ; avant l'image elle-même */
#define MIR_L 512
#define MIR_H 288
static void natureMiroir(M4 vue, M4 proj, V3 oeil, const Ambiance *a) {
    static int reflet; int avant = MIROIR.tri = reflet; reflet = 0;       /* les triangles du reflet de l'image d'avant */
    MIROIR.pret = 0; if (natureQualite() != NQ_HAUTE || !C.eau.n || C.interieur || natN("eau", "reflets", 1) <= 0) return;
    VP = m4mul(proj, vue); CAM = oeil; plansCalculer(); if (!natureEauVue(22)) return;
    GLint fb = 0, vp[4]; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb); glGetIntegerv(GL_VIEWPORT, vp);
    if (!MIROIR.fbo) {
        glGenTextures(1, &MIROIR.tex); glBindTexture(GL_TEXTURE_2D, MIROIR.tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, MIR_L, MIR_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenRenderbuffers(1, &MIROIR.prof); glBindRenderbuffer(GL_RENDERBUFFER, MIROIR.prof); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, MIR_L, MIR_H);
        glGenFramebuffers(1, &MIROIR.fbo); glBindFramebuffer(GL_FRAMEBUFFER, MIROIR.fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, MIROIR.tex, 0); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, MIROIR.prof);
        MIROIR.l = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; if (!MIROIR.l) SDL_Log("Nature : pas de vrai reflet sur cette console");
    }
    if (!MIROIR.l) { glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fb); return; }
    glBindFramebuffer(GL_FRAMEBUFFER, MIROIR.fbo); glViewport(0, 0, MIR_L, MIR_H); glDepthMask(GL_TRUE); glClearColor(a->ciel.x, a->ciel.y, a->ciel.z, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    ciel(a->ciel, a->cielHaut);            /* à l'envers : le haut du ciel est en bas */
    M4 envers = m4mul(m4trans(v3(0, 2 * EAU_Y, 0)), m4echelle(v3(1, -1, 1)));
    /* les lampes s'y reflètent aussi, mais sans les vraies ombres ; tout est remis pour l'image elle-même (scene3D oublie les réglages d'eclairage.h) */
    __typeof__(ECL) lum = ECL; ECL.decor = ECL.persos = 0;
    natureScene(); SCENE_COUPE = EAU_Y + .01f; scene3D(m4mul(vue, envers), proj, oeil, a); glFrontFace(GL_CW);
    natureCiel();
    /* seulement ce qui est à côté de l'eau, le plus près d'abord, et dans ce qui reste du budget de l'image (d'après l'image d'avant) */
    int place = MIR_BUDGET - (STATS_IMAGE.triangles - avant), debut = STATS.triangles, nv = 0; struct { float d; Bloc *b; } v[24]; if (jeux3dEnJeu() && place > 14000) place = 14000;      /* un changement de caméra pendant un jeu : pas d'image trop lourde */
    for (int i = 0; i < C.nblocs; i++) { Bloc *b = &C.blocs[i]; float dx = fmaxf(fmaxf(b->mn.x - CAM.x, CAM.x - b->mx.x), 0), dz = fmaxf(fmaxf(b->mn.z - CAM.z, CAM.z - b->mx.z), 0), d = dx * dx + dz * dz;
        int bx = (int)((b->mn.x + b->mx.x) / 2 / BLOC), bz = (int)((b->mn.z + b->mx.z) / 2 / BLOC), pres = 0;
        for (int q = -1; q <= 1; q++) for (int r = -1; r <= 1; r++) if (bx + r >= 0 && bz + q >= 0 && bx + r <= CARTE_MAX / BLOC && bz + q <= CARTE_MAX / BLOC) pres |= C.eauLa[bz + q][bx + r];
        if (!pres || d >= 24 * 24 || nv >= 24 || !boiteVisible(b->mn, b->mx)) continue;
        int k = nv++; while (k > 0 && v[k - 1].d > d) { v[k] = v[k - 1]; k--; }
        v[k].d = d; v[k].b = b; }
    for (int i = 0; i < nv; i++) { int t = v[i].b->m.n / 3; if (t > place) break; place -= t; dessinerM(&v[i].b->m, m4id()); }
    if (!M.surf && !M.monture) joueurDessiner(v3(M.x, M.y, M.z), M.angle, M.marche);
    reflet = STATS.triangles - debut; glFrontFace(GL_CCW); SCENE_COUPE = -1000; ECL = lum;
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fb); glViewport(vp[0], vp[1], vp[2], vp[3]); MIROIR.pret = 1;
}
/* après le terrain : les traces et les petits animaux */
static void natureDessiner3D(void) {
    naturesTracesDessiner();
    float tg = (float)texTuile("goutte");
    for (int i = 0; i < MAX_OIS; i++) if (OIS[i].etat && !OIS[i].perche) { float y = hauteurSol(OIS[i].p.x, OIS[i].p.z), h = OIS[i].p.y - y; if (h < 3) image3D(v3(OIS[i].p.x, y + .026f, OIS[i].p.z), v3(.1f, 0, 0), v3(0, 0, -.1f), tg, v3(.1f, .12f, .08f), .3f * (1 - h / 3)); }
    for (int i = 0; i < MAX_PAPI; i++) if (PAPI[i].on) image3D(v3(PAPI[i].p.x, PAPI[i].h + .026f, PAPI[i].p.z), v3(.05f, 0, 0), v3(0, 0, -.05f), tg, v3(.1f, .12f, .08f), .18f);
    images3DDessiner(natureJour(), 1);
    oiseauxDessiner(); papillonsDessiner(); poissonsDessiner();
    if (VIE_LOT.n) { if (!VIE_VBO) glGenBuffers(1, &VIE_VBO); glBindBuffer(GL_ARRAY_BUFFER, VIE_VBO); glBufferData(GL_ARRAY_BUFFER, sizeof(float) * VF * VIE_LOT.n, VIE_LOT.v, GL_STREAM_DRAW); Mesh m = {VIE_VBO, VIE_LOT.n}; dessinerM(&m, m4id()); VIE_LOT.n = 0; }
}
/* après l'eau : les gouttes et les poussières */
static void natureDessinerApres(void) { naturesParticulesDessiner(); images3DDessiner(natureJour(), 1); }
