/* compagnon.h — l'Animone qui suit, en liberté (proposition 11 de steve, 2026-12-21).
   Quand le joueur s'arrête un moment (2,5 s), l'Animone de tête part tout seul : il va cueillir les baies d'un arbuste proche
   (comme le joueur, une fois par jour : arbusteCueillir d'histoire.h), il flaire la cachette du jour (un point brillant caché,
   un par carte et par jour, que lui seul trouve : il devient alors un point brillant comme les autres, à fouiller avec A), sinon
   il se promène autour du joueur. Dès que le joueur repart, il revient le suivre (monde.h : compagnonMaj, compagnonAnim). */
#pragma once

static float cpHasard(float a, float b) { return a + (b - a) * (float)rand() / (float)RAND_MAX; }

enum { CP_SUIT, CP_BALADE, CP_VA, CP_MONTRE };
static struct { int etat, cible, arbuste, cx, cz, cache, revele, force; float attente, t; V3 but; } CP;   /* force : les scénarios de test (sinon il dort pendant les tests) */

/* à l'arrivée sur une carte (vieCarte) : la cachette du jour, loin des points brillants */
static void compagnonCarte(void) {
    int f = CP.force; memset(&CP, 0, sizeof CP); CP.force = f;
    if (milieuIci() < 0 || !NCITEM) return;
    unsigned h = briHash(C.id, (unsigned)jourDuJeu() * 40503u + 977u);
    for (int essai = 0; essai < 300; essai++) {
        h = h * 1103515245u + 12345u; int x = 1 + (int)((h >> 8) % (unsigned)(C.L > 2 ? C.L - 2 : 1));
        h = h * 1103515245u + 12345u; int z = 1 + (int)((h >> 8) % (unsigned)(C.H > 2 ? C.H - 2 : 1));
        if (C.bloque[z][x] || C.herbe[z][x] || briPris(x, z)) continue;
        int pres = 0; for (int k = 0; k < NBRI; k++) if (abs(BRI[k].x - x) + abs(BRI[k].z - z) < 4) pres = 1;
        for (int k = 0; k < C.npass; k++) if (abs(C.pass[k].x - x) + abs(C.pass[k].y - z) < 2) pres = 1;
        for (int k = 0; k < C.npnj; k++) if ((int)C.pnj[k].x == x && (int)C.pnj[k].z == z) pres = 1;
        if (pres) continue;
        CP.cx = x; CP.cz = z; CP.cache = 1; return;
    }
}
static const char *compagnonNom(void) { int t = vieSuiveur(); return P.n ? (P.equipe[t].surnom[0] ? P.equipe[t].surnom : ESP[P.equipe[t].esp].nom) : ""; }
static int arbusteCueillir(Habitant *h, char *id, size_t n);   /* histoire.h */
static int arbustePlein(const Habitant *h);                     /* histoire.h */

/* choisir où aller : un arbuste plein, la cachette, sinon un tour près du joueur */
static void compagnonChoisir(void) {
    float best = 8 * 8; CP.cible = 0; CP.arbuste = -1;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_ARBUSTE || h->cache || !arbustePlein(h)) continue;
        float dx = h->x - M.suiv.x, dz = h->z - M.suiv.z, d = dx * dx + dz * dz; if (d < best) { best = d; CP.arbuste = i; CP.cible = 1; } }
    if (CP.cible == 1) { Habitant *h = &C.pnj[CP.arbuste]; float a = atan2f(M.suiv.x - h->x, M.suiv.z - h->z);
        CP.but = v3(h->x + sinf(a) * .7f, 0, h->z + cosf(a) * .7f); CP.etat = CP_VA; return; }
    if (CP.cache && !CP.revele) { float dx = CP.cx + .5f - M.suiv.x, dz = CP.cz + .5f - M.suiv.z;
        if (dx * dx + dz * dz < 10 * 10) { CP.cible = 2; CP.but = v3(CP.cx + .5f, 0, CP.cz + .5f); CP.etat = CP_VA; return; } }
    for (int essai = 0; essai < 12; essai++) {          /* une balade : une case libre à moins de 3 m du joueur */
        float a = cpHasard(0, 2 * PI), r = cpHasard(1.2f, 3.f), x = M.x + sinf(a) * r, z = M.z + cosf(a) * r;
        int cx = (int)floorf(x), cz = (int)floorf(z);
        if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.bloque[cz][cx] == 1 || C.bloque[cz][cx] == 2) continue;
        CP.but = v3(x, 0, z); CP.etat = CP_BALADE; return;
    }
    CP.etat = CP_MONTRE; CP.t = 1.5f;
}
static void compagnonArrive(void) {
    char b[160], id[40];
    if (CP.cible == 1 && CP.arbuste >= 0 && CP.arbuste < C.npnj) {
        int n = arbusteCueillir(&C.pnj[CP.arbuste], id, sizeof id);
        if (n > 0) { snprintf(b, sizeof b, "%s a cueilli %d x %s pour toi !", compagnonNom(), n, objetNom(id)); infoBreve(b); compter("compagnon-baies", n);
            int f = premierDebout(); if (f >= 0) amiGain(&P.equipe[f], 1); }
    } else if (CP.cible == 2 && !CP.revele) {
        CP.revele = 1;
        if (NBRI < 8) { BRI[NBRI].x = CP.cx; BRI[NBRI].z = CP.cz; BRI[NBRI].cat = NBRI ? BRI[0].cat : 0; NBRI++; }
        snprintf(b, sizeof b, "%s a flairé une cachette ! Fouille-la avec A.", compagnonNom()); infoBreve(b); compter("compagnon-cachette", 1);
    }
    CP.etat = CP_MONTRE; CP.t = CP.cible ? 2.2f : cpHasard(1, 3);
}
/* chaque image (monde.h, à la place de « suivre la trace ») : 1 si l'Animone est en liberté */
static int compagnonMaj(float dt) {
    if ((AUTOTEST && !CP.force) || !P.n || M.monture || M.surf || V.calin || M.nlignes || MN.page) { CP.etat = CP_SUIT; CP.attente = 0; return 0; }
    if (M.vitesse > .05f) { CP.attente = 0; CP.etat = CP_SUIT; return 0; }
    CP.attente += dt;
    if (CP.etat == CP_SUIT) { if (CP.attente < 2.5f) return 0; compagnonChoisir(); }
    if (CP.etat == CP_MONTRE) { CP.t -= dt; if (CP.t <= 0) compagnonChoisir(); return 1; }
    V3 d = vsub(v3(CP.but.x, 0, CP.but.z), v3(M.suiv.x, 0, M.suiv.z)); float l = vlen(d);
    if (l < .15f) { compagnonArrive(); return 1; }
    float v = fminf(l, (CP.etat == CP_VA ? 2.6f : 1.4f) * dt);
    V3 np = vadd(M.suiv, vmul(d, v / l));
    int cx = (int)floorf(np.x), cz = (int)floorf(np.z);
    if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.bloque[cz][cx] == 2) { CP.etat = CP_MONTRE; CP.t = 1; return 1; }   /* l'eau : il s'arrête au bord */
    M.suiv = v3(np.x, hauteurSol(np.x, np.z), np.z);
    M.suivAngle = angleVers(M.suivAngle, atan2f(d.x, d.z), clampf(dt * 10, 0, 1)); M.suivMarche += dt * 10;
    return 1;
}
/* l'animation de l'Animone en liberté (NULL : celle de toujours) */
static const char *compagnonAnim(void) {
    if (CP.etat == CP_SUIT) return NULL;
    if (CP.etat == CP_MONTRE) return CP.cible ? "saut-de-joie" : "attente";
    return "marche";
}
/* un « ! » qui sautille au-dessus de p (aussi pour un sauvage qui nous voit : sauvages.h) */
static void exclamation(V3 p) {
    static Mesh EXCL; if (!EXCL.n) { Constr c = {0};
        cBoite(&c, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(.05f, .16f, .05f)), couleurHex("#ffd23f"), .5f);
        cBoite(&c, transfo(v3(0, -.05f, 0), v3(0, 0, 0), v3(.05f, .05f, .05f)), couleurHex("#ffd23f"), .5f); EXCL = envoyer(&c); }
    float s = 1 + .1f * sinf(TEMPS * 8);
    dessinerM(&EXCL, m4mul(m4trans(vadd(p, v3(0, .1f * sinf(TEMPS * 5), 0))), m4mul(m4rotY(M.camAngle), m4echelle(v3(s, s, s)))));
}
/* le dessin : un « ! » au-dessus de lui quand il a trouvé quelque chose */
static void compagnonDessiner3D(void) {
    if (CP.etat == CP_MONTRE && CP.cible) exclamation(vadd(M.suiv, v3(0, 1.4f, 0)));
}
