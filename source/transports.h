/* transports.h — les transports cosy (idée 7 choisie par steve, 2026-12-23 : « monter sur son Animone, une barque sur le lac et un petit train
   entre les villages » ; style cosy et chibi). Réglages : contenu/transports.json (atelier → Transports), lus par transports_donnees.h.
   - à dos d'Animone : montureDessiner (la selle et le héros suivent l'os du corps : Modele.assise), le galop et son élan (montureAllure),
     la page PG_TRANSPORT / TP_MONTURE (choisir qui nous porte, acheter et changer de selle) ;
   - la barque (BQ) : un embarcadère = « barque.lieux » (la carte, la place, la cloche qui la rappelle) ; on y monte avec A, elle a son élan (barqueMaj) ;
   - le petit train (TR) : une gare = « train.gares » ; transportsCarte ajoute le quai à la lecture de la carte (rangée du haut), les rails passent
     derrière, hors de la carte. TR.etat = le train qu'on voit passer, TR.moi = notre voyage : la page TP_GARE choisit le village, puis on traverse la
     carte « paysage » de la ligne. Pendant le trajet la partie est déjà rangée à l'arrivée (P.carte).
   Modèles : tools/transports3d.py (Modèles 3D → Décors). Inclus après jeux3d.h. */
#pragma once

static cJSON *trBloc(const char *k) { transportsLire(); return cJSON_GetObjectItem(TRD.j, k); }
static int trOui(cJSON *o) { return o && !cJSON_IsFalse(cJSON_GetObjectItem(o, "actif")); }
/* un modèle de décor (recMesh garde les siens) ; ombre et halos comme les autres décors */
static void trModele(const char *nom, M4 m) { const Mesh *me = recMesh(nom); if (me) dessinerM(me, m); }
static M4 trPlace(V3 p, float angle) { return m4mul(m4trans(p), m4rotY(angle)); }

static void sfx_cloche(void) { LK(); for (int i = 0; i < 2; i++) { tn(i * .32f, 1319, .7f, W_SINE, .1f, 0, 0, 0); tn(i * .32f, 2637, .4f, W_SINE, .035f, 0, 0, 0); } UL(); }
static void sfx_sifflet(void) { LK(); for (int i = 0; i < 2; i++) { float t = i * .28f, d = i ? .55f : .2f; tn(t, 784, d, W_TRI, .07f, 760, 0, 5); tn(t, 988, d, W_TRI, .06f, 960, 0, 5); tn(t, 1175, d, W_SINE, .05f, 1140, 0, 5); nz(t, d, .02f, F_BP, 2400, 1.5f); } UL(); }
static void sfx_tchou(float f) { LK(); nz(0, .09f, .05f * f, F_LP, 900, 0); nz(.13f, .07f, .035f * f, F_LP, 1300, 0); UL(); }

/* ---------------------------------------------------------------- un petit saut (monter dans la barque, descendre du train) */
static struct { float t, duree; V3 de, vers; float angle; void (*fait)(void); } SAUT;
static void sauter(V3 vers, float angle, void (*fait)(void)) { SAUT.t = 0; SAUT.duree = .5f; SAUT.de = v3(M.x, M.y, M.z); SAUT.vers = vers; SAUT.angle = angle; SAUT.fait = fait; M.vitesse = M.marche = 0; JOUEUR.geste = 0; sfx_throw(); }
static V3 sautPlace(void) { float u = clampf(SAUT.t / SAUT.duree, 0, 1); V3 p = vlerp(SAUT.de, SAUT.vers, u); p.y += sinf(u * PI) * .6f; return p; }
static int sautMaj(float dt) {
    if (SAUT.duree <= 0) return 0;
    SAUT.t += dt; M.angle = angleVers(M.angle, SAUT.angle, clampf(dt * 12, 0, 1));
    if (SAUT.t < SAUT.duree) return 1;
    SAUT.duree = 0; if (SAUT.fait) SAUT.fait(); return 1;
}
static void trPoser(float x, float z, float angle) { M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)floorf(x); M.caseZ = (int)floorf(z); M.angle = angle; M.vitesse = M.marche = 0; M.ntrace = 0; M.suiv = v3(x, M.y, z); M.pasSansRencontre = 3; }

/* ================================================================ à dos d'Animone */
#define SIEGE .3f            /* la hauteur du bassin du héros assis, au-dessus de ses pieds */
static struct { float elan; int souffle, course; float poussiere; } GAL = {.elan = 1};
static int selleAMoi(const Selle *s) { char d[48]; if (!s->prix) return 1; snprintf(d, sizeof d, "selle:%s", s->id); return aDrap(d); }
/* l'Animone, sa selle et (heros) celui qui est dessus ; renvoie le point de la selle */
static V3 montureDessiner(const Mon *mon, Espece *e, V3 s, float angle, const Lecteur *l, const char *selle, float plus, int lod, PersoM *heros) {
    const Modele *m = &e->modele; float k = montureTaille(e) * plus; cJSON *r = montureReglage(e->id);
    M4 base = m4mul(m4trans(s), m4mul(m4rotY(angle), m4echelle(v3(k, k, k))));
    dessinerMon(mon, e, base, l, lod, 1, 1, 1, 1);
    V3 a = m->assise.y > .05f ? m->assise : v3(0, .62f, 0); a.y += (float)jnum(r, "haut", 0); a.z += (float)jnum(r, "avant", 0);
    float rr = clampf(m->assiseR, .14f, .42f) / .36f, lib = 0; M4 dos = m4mul(base, m4mul(MODELE_DOS, m4trans(a)));
    const Selle *se = selle ? selleDe(selle) : NULL;
    if (se) { trModele(se->modele, m4mul(dos, m4echelle(v3(rr, fminf(rr, .75f), fminf(rr, .8f))))); lib = .09f * fminf(rr, .75f) * k; }
    V3 p = m4point(dos, v3(0, 0, 0)); p.y += lib;
    if (heros) { PERSO_ASSIS = 1; dessinerPersoM(heros, v3(p.x, p.y - SIEGE * (heros->e > 0 ? heros->e : 1), p.z), angle, 0, TEMPS); PERSO_ASSIS = 0; }
    return p;
}
/* la vitesse à dos d'Animone : au trot, ou au galop tant qu'il lui reste de l'élan (courir) */
static float montureAllure(float dt, int bouge) {
    int veut = bouge && M.course && TRD.galop && !GAL.souffle; transportsLire();
    GAL.elan = clampf(GAL.elan + (veut ? -dt / TRD.elan : dt / TRD.repos), 0, 1);
    if (GAL.elan <= 0) GAL.souffle = 1; else if (GAL.elan >= 1) GAL.souffle = 0;
    GAL.course = veut;
    if (veut && (GAL.poussiere -= dt) <= 0) { GAL.poussiere = .09f; naturePoussiere(v3(M.x - sinf(M.angle) * .45f, M.y, M.z - cosf(M.angle) * .45f), couleurSol(C.sol[M.caseZ < 0 ? 0 : M.caseZ >= C.H ? C.H - 1 : M.caseZ][M.caseX < 0 ? 0 : M.caseX >= C.L ? C.L - 1 : M.caseX]), 1); }
    return TRD.vitesse * (veut ? TRD.galopV : 1);
}
static void montureMonter(int m) {
    if (m < 0 || m >= P.n) return;
    M.monture = 1; M.montureQui = m; M.montLect = lecteurNeuf(); GAL.elan = 1; GAL.souffle = 0;
    char b[96]; snprintf(b, sizeof b, "Tu montes sur %s !", P.equipe[m].surnom); infoBreve(b); sfx_pop(); compter("monter-animone", 1);
}

/* ================================================================ la barque */
#define MAX_BARQUES 6
typedef struct { int lieu; float x, z, a, v, x0, z0, a0; int cx, cz; } Barque;
static struct { int n, dans; Barque b[MAX_BARQUES]; float rame, sillage, clocheT; Lecteur l; } BQ;      /* dans : 1 + l'index de celle où l'on est */
static int barqueDans(void) { return BQ.dans > 0; }
static int barqueTranquille(void) { return BQ.dans && !cJSON_IsTrue(cJSON_GetObjectItem(trBloc("barque"), "rencontres")); }
static int eauIci(float x, float z) { int cx = (int)floorf(x), cz = (int)floorf(z); return cx >= 0 && cz >= 0 && cx < C.L && cz < C.H && C.bloque[cz][cx] == 2; }
static int barqueLibre(const Barque *b, float x, float z) {
    for (int k = 0; k < 8; k++) if (!eauIci(x + sinf(k * PI / 4) * .5f, z + cosf(k * PI / 4) * .5f)) return 0;
    for (int i = 0; i < BQ.n; i++) if (&BQ.b[i] != b && fabsf(BQ.b[i].x - x) + fabsf(BQ.b[i].z - z) < 1.6f) return 0;
    return 1;
}
static float barqueY(const Barque *b) { return -.17f + sinf(TEMPS * 1.7f + b->x) * .025f; }
/* où poser le pied : la case à terre la plus proche, plutôt devant */
static int barqueRive(const Barque *b, float *rx, float *rz) {
    float mieux = 9;
    for (int k = 0; k < 24; k++) for (float d = .7f; d < 1.75f; d += .15f) {
        float a = b->a + k * PI / 12, x = b->x + sinf(a) * d, z = b->z + cosf(a) * d; int cx = (int)floorf(x), cz = (int)floorf(z);
        if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.bloque[cz][cx] || hauteurNiv(C.niv[cz][cx]) > .7f || x - cx < .22f || x - cx > .78f || z - cz < .22f || z - cz > .78f) continue;
        int pris = 0; for (int i = 0; i < C.npnj; i++) pris |= !C.pnj[i].cache && fabsf(C.pnj[i].x - x) + fabsf(C.pnj[i].z - z) < .6f; if (pris) continue;
        float n = d + .25f * fabsf(atan2f(sinf(a - b->a), cosf(a - b->a))) / PI; if (n < mieux) { mieux = n; *rx = x; *rz = z; } }
    return mieux < 9;
}
static void barqueRetenir(int dedans) {      /* pour la sauvegarde : où est la barque, et si l'on est dedans */
    if (!BQ.dans) return; const Barque *b = &BQ.b[BQ.dans - 1];
    snprintf(P.barque.carte, sizeof P.barque.carte, "%s", C.id); P.barque.lieu = b->lieu; P.barque.x = b->x; P.barque.z = b->z; P.barque.a = b->a; P.barque.dedans = dedans;
}
static void barqueAssis(void) {              /* on est dans la barque : les règles de l'eau (M.surf), sans Animone qui porte */
    Barque *b = &BQ.b[BQ.dans - 1]; M.surf = 1; PHYS_EAU = 1; M.monture = 0; M.montureQui = -1; M.x = b->x; M.z = b->z; M.y = -.1f; M.angle = b->a; M.vitesse = M.marche = 0; M.caseX = (int)floorf(M.x); M.caseZ = (int)floorf(M.z); M.ntrace = 0; barqueRetenir(1);
}
static int BQ_VERS;
static void barqueArrive(void) { BQ.dans = BQ_VERS; BQ.b[BQ.dans - 1].v = 0; BQ.l = lecteurNeuf(); barqueAssis(); natureRond(M.x, M.z, .8f); sfx_eau(); compter("barque", 1);
    static int dit; if (!dit) { dit = 1; infoBreve("Rame avec le stick. A près d'un bord : descendre."); M.infoT = 4; } }
static void barqueMonter(int i) { BQ_VERS = i + 1; M.monture = 0; sauter(v3(BQ.b[i].x, .1f, BQ.b[i].z), BQ.b[i].a, barqueArrive); }
static void barquePied(void) { BQ.dans = 0; trPoser(SAUT.vers.x, SAUT.vers.z, M.angle); P.x = M.x; P.z = M.z; sauvegarder(); }
static int barqueDescendre(void) {
    Barque *b = &BQ.b[BQ.dans - 1]; float x, z; if (!barqueRive(b, &x, &z)) return 0;
    b->v = 0; barqueRetenir(0); M.surf = 0; PHYS_EAU = 0; float y = hauteurSol(x, z); M.y = .1f; sauter(v3(x, y, z), atan2f(x - b->x, z - b->z), barquePied); natureRond(b->x, b->z, .6f); return 1;
}
/* ramer ; renvoie 1 dans la barque (le héros ne marche pas) */
static int barqueMaj(float vx, float vz, float l, float dt) {
    for (int i = 0; i < BQ.n; i++) if (i != BQ.dans - 1) BQ.b[i].v = 0;
    if (!BQ.dans) return 0;
    Barque *b = &BQ.b[BQ.dans - 1]; cJSON *r = trBloc("barque"); float vit = (float)jnum(r, "vitesse", 3.6) * platBonus(EP_VITESSE), veut = 0; M.course = 0;
    if (l > .05f) { float d = atan2f(vx, vz) - b->a; d = atan2f(sinf(d), cosf(d)); float t = clampf(d, -1, 1) * (float)jnum(r, "tourne", 1.9) * dt * 1.6f; b->a += t; veut = fminf(l, 1) * vit * fmaxf(.12f, cosf(d)); gesteMarche(); }
    b->v += (veut - b->v) * clampf(dt * (float)jnum(r, "glisse", 1.4) * (veut > b->v ? 1 : .6f), 0, 1); if (b->v < .02f && !veut) b->v = 0;
    float nx = b->x + sinf(b->a) * b->v * dt, nz = b->z + cosf(b->a) * b->v * dt;
    if (barqueLibre(b, nx, nz)) { b->x = nx; b->z = nz; } else if (barqueLibre(b, nx, b->z)) { b->x = nx; b->v *= 1 - clampf(dt * 2, 0, 1); } else if (barqueLibre(b, b->x, nz)) { b->z = nz; b->v *= 1 - clampf(dt * 2, 0, 1); }
    else { if (b->v > 1.2f) { natureEclabousser(v3(b->x + sinf(b->a), -.1f, b->z + cosf(b->a)), .5f, 1); sfx_eau(); } b->v *= .2f; }      /* contre la rive */
    if (veut > 0) { float a = BQ.rame; BQ.rame += dt * (2.2f + b->v * 1.1f); if (floorf((a + 1.2f) / (2 * PI)) != floorf((BQ.rame + 1.2f) / (2 * PI))) { sfx_eau(); for (int s = -1; s <= 1; s += 2) natureRond(b->x + cosf(b->a) * s * 1.3f, b->z - sinf(b->a) * s * 1.3f, .4f); } }
    if (b->v > .6f && (BQ.sillage -= dt) <= 0) { BQ.sillage = .35f; natureRond(b->x - sinf(b->a) * .9f, b->z - cosf(b->a) * .9f, .5f); }
    M.x = b->x; M.z = b->z; M.angle = b->a; M.vitesse = b->v > .05f ? b->v : 0; M.marche = 0; barqueRetenir(1);
    return 1;
}
static void barqueCloche(int i) {            /* la cloche du ponton : la barque revient toute seule */
    Barque *b = &BQ.b[i]; sfx_cloche(); BQ.clocheT = 1.2f; if (fabsf(b->x - b->x0) + fabsf(b->z - b->z0) < .3f) { infoBreve("Ding ding ! La barque t'attend déjà."); return; }
    b->x = b->x0; b->z = b->z0; b->a = b->a0; P.barque.carte[0] = 0; natureEclabousser(v3(b->x, -.1f, b->z), .8f, 1); infoBreve("Ding ding ! La barque revient à l'embarcadère.");
}
static void barqueDessinerUne(const Barque *b, int i, float rame) {       /* rame >= 0 : on y rame (où en est le geste) */
    V3 p = v3(b->x, barqueY(b), b->z); int moi = rame >= 0; M4 m = m4mul(trPlace(p, b->a), m4mul(m4rotZ(sinf(TEMPS * 1.3f + i) * .025f), m4rotX(moi ? -b->v * .012f : 0)));
    trModele("barque", m); float t = moi ? rame : .6f, lev = moi ? sinf(t) : -.2f, av = cosf(t) * .5f;
    for (int s = 0; s < 2; s++) { M4 r = m4mul(m, m4mul(m4trans(v3(s ? -.05f : .05f, .4f, .12f)), m4mul(m4rotY((s ? PI : 0) + (s ? -av : av)), m4rotZ(-.24f + lev * .2f)))); trModele("barque-rame", r); }
}

/* ================================================================ le petit train */
enum { TE_ATTENTE, TE_ARRIVE, TE_QUAI, TE_PART };                                 /* le train de la gare */
enum { TM_RIEN, TM_ATTEND, TM_SAUTE, TM_DEPART, TM_TRAJET, TM_ARRIVEE, TM_DESCEND };      /* notre voyage */
#define TR_Z -.95f
#define TR_ECART 2.12f         /* d'un wagon au suivant */
static struct { int gare, etat, moi, vers, qx, nvoie; float t, x, xb, x0, x1, roue, fondu, tm, tchou, fumee, cam, dx; Mesh voie[12]; int paysage; float vy, va, vp; Lecteur l; } TR = {.gare = -1};
static cJSON *trGares(void) { return cJSON_GetObjectItem(trBloc("train"), "gares"); }
static cJSON *gareDe(int i) { return cJSON_GetArrayItem(trGares(), i); }
static cJSON *trLigne(const char *id) { cJSON *l; cJSON_ArrayForEach(l, cJSON_GetObjectItem(trBloc("train"), "lignes")) if (!strcmp(jstr(l, "id", ""), id)) return l; return NULL; }
static int gareIci(const char *carte) { int i = 0; cJSON *g; if (!trOui(trBloc("train"))) return -1; cJSON_ArrayForEach(g, trGares()) { if (!strcmp(jstr(g, "carte", ""), carte) && !cJSON_IsFalse(cJSON_GetObjectItem(g, "actif"))) return i; i++; } return -1; }
/* peut-on y aller ? il faut y être déjà passé à pied (ou le drapeau « si » de la gare) */
static int gareOuverte(cJSON *g) {
    if (cJSON_IsFalse(cJSON_GetObjectItem(trBloc("train"), "visites"))) return 1;
    char d[80]; const char *si = jstr(g, "si", ""); snprintf(d, sizeof d, "visite:%.60s", jstr(g, "carte", "")); return aDrap(d) || (si[0] && aDrap(si));
}
static float voieZ(float x) { return TR.vy + .5f + TR.va * sinf(x * TR.vp); }
static float voieA(float x) { return atan2f(1, TR.va * TR.vp * cosf(x * TR.vp)); }
static void voieOublier(void) { for (int i = 0; i < TR.nvoie; i++) liberer(&TR.voie[i]); TR.nvoie = 0; }
/* un bout de rails, de x0 à x1 (z suit la voie du paysage, ou reste droit derrière le quai) */
static void voieRails(Constr *c, float x0, float x1) {
    V3 bois = couleurHex("#8a5a3a"), fer = couleurHex("#b8bcc8"), cail = couleurHex(TR.paysage ? "#c9bda6" : "#d8ccb4"); int n = (int)ceilf((x1 - x0) / .62f); float d = (x1 - x0) / n;
    for (int i = 0; i < n; i++) { float x = x0 + (i + .5f) * d, z = TR.paysage ? voieZ(x) : TR_Z, a = TR.paysage ? voieA(x) : PI / 2; M4 m = trPlace(v3(x, 0, z), a);
        cBoite(c, m4mul(m, transfo(v3(0, .02f, 0), v3(0, 0, 0), v3(.66f, .035f, d * .53f))), cail, 0); cBoite(c, m4mul(m, transfo(v3(0, .07f, 0), v3(0, 0, 0), v3(.52f, .035f, .11f))), bois, 0);
        for (int s = -1; s <= 1; s += 2) cBoite(c, m4mul(m, transfo(v3(s * .37f, .12f, 0), v3(0, 0, 0), v3(.028f, .035f, d * .515f))), fer, .05f); }
}
static void voieFaire(void) {
    voieOublier();
    if (TR.paysage) { for (float x = 0; x < C.L && TR.nvoie < 12; x += 12) { Constr c = {0}; voieRails(&c, x, fminf(x + 12, C.L)); TR.voie[TR.nvoie++] = envoyer(&c); } return; }
    if (TR.gare < 0) return;
    TR.x0 = -3.6f; TR.x1 = C.L + 3.6f; int neige = saisonNeigeAu(TR.qx, 1); V3 sol = neige ? couleurHex("#f4f9ff") : couleurSol(C.sol[1][TR.qx]);
    static const char *DEC[] = {"arbre", "sapin", "sapin-enneige", "palmier", "bambou", "cerisier", "arbre-mort", "arbre-tropical", "cactus", "arbre-fleuri", "rocher-noir"}; const char *deco = !strcmp(C.ambNom, "desert") ? "cactus" : !strcmp(C.ambNom, "neige") ? "sapin-enneige" : !strcmp(C.ambNom, "brumefer") ? "arbre-mort" : !strcmp(C.ambNom, "volcan") ? "rocher-noir" : DEC[0];
    for (float x = TR.x0 - 1; x < TR.x1 + 1 && TR.nvoie < 12; x += 10) { Constr c = {0}; float b = fminf(x + 10, TR.x1 + 1);
        cBoite(&c, transfo(v3((x + b) / 2, -.62f, -3.3f), v3(0, 0, 0), v3((b - x) / 2, .6f, 3.3f)), sol, 0); voieRails(&c, fmaxf(x, TR.x0 + .2f), fminf(b, TR.x1 - .2f));
        for (float t = x + 1.6f; t < b - .5f; t += 5.2f) { int v0 = c.n; float h = hachef((int)(t * 3), 7, 3); V3 p = v3(t + h * .8f, -.02f, -3.6f - hachef((int)(t * 3), 5, 1) * 1.6f); DECOR_ANGLE = h * 6; decorJSONDessiner(&c, deco, p, -1, -1, 1); DECOR_ANGLE = DECOR_SANS_ANGLE; saisonDecor(&c, v0, deco, p, 0, 0, 0); }
        TR.voie[TR.nvoie++] = envoyer(&c); }
}

/* ---------------------------------------------------------------- la carte, à sa lecture (carteCharger) : le quai, les cloches, le chemin du Grand Lac */
static void trCaseNiv(cJSON *j, int x, int y, char n) { cJSON *h = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "hauteurs"), y); if (cJSON_IsString(h) && (int)strlen(h->valuestring) > x) h->valuestring[x] = n; }
static char trCaseSol(cJSON *j, int x, int y) { cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y); return cJSON_IsString(l) && (int)strlen(l->valuestring) > x ? l->valuestring[x] : 0; }
static cJSON *trListe(cJSON *j, const char *k) { cJSON *l = cJSON_GetObjectItem(j, k); return l ? l : cJSON_AddArrayToObject(j, k); }
static cJSON *trObjet(cJSON *l, const char *cle, const char *v, int x, int y) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, cle, v); cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", y); cJSON_AddItemToArray(l, o); return o; }
static int trMaisonLa(cJSON *j, int x, int y) { cJSON *m; cJSON_ArrayForEach(m, cJSON_GetObjectItem(j, "maisons")) if (abs((int)jnum(m, "x", -9) - x) <= 1 && abs((int)jnum(m, "y", -9) - y) <= 1) return 1; return 0; }
#define GARE_ID 97060          /* les chefs de gare : 97060 à 97099 ; à partir de 97100 (VV_ID), c'est le marché et les fêtes, cachés quand ils sont fermés */
static void gareCarte(cJSON *j, int gi) {
    cJSON *g = gareDe(gi), *dec = trListe(j, "decor"), *hab = trListe(j, "habitants"); int L = (int)jnum(j, "largeur", 0), H = (int)jnum(j, "hauteur", 0);
    int n = (int)clampf((float)jnum(g, "largeur", 7), 6, 12), x0 = (int)clampf((float)jnum(g, "x", 13), 1, (float)(L - 1 - n)); if (L < n + 2 || H < 4) return;
    cJSON *o; cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "passages")) if ((int)jnum(o, "y", -1) == 0 && (int)jnum(o, "x", -1) >= x0 && (int)jnum(o, "x", -1) < x0 + n) { SDL_Log("gare de %s : un passage est sur le quai", jstr(g, "carte", "")); return; }
    for (int x = x0; x < x0 + n; x++) { fermeCaseSol(j, x, 0, 'p'); trCaseNiv(j, x, 0, '2'); fermeCaseSol(j, x, 1, 0); }
    int mieux = -1, long_ = 99;               /* un chemin, du quai au chemin du village le plus proche */
    for (int x = x0 + 3; x < x0 + n; x++) for (int y = 1; y < H - 1 && y < 9; y++) { if (trMaisonLa(j, x, y)) break; char c = trCaseSol(j, x, y); if (c == '~' || c == 'm') break; if (strchr("=PRo", c)) { if (y < long_) { long_ = y; mieux = x; } break; } }
    if (mieux >= 0) { char c = trCaseSol(j, mieux, long_); for (int y = 1; y < long_; y++) fermeCaseSol(j, mieux, y, c); }
    cJSON_AddTrueToObject(trObjet(dec, "type", "gare-abri", x0 + 1, 0), "traversable");      /* (plus large que sa case : transportsArrivee bloque les trois) */
    trObjet(dec, "type", "gare-horloge", x0 + n - 1, 0); trObjet(dec, "type", "gare-valises", x0 + n - 2, 0);
    o = trObjet(hab, "nom", jstr(g, "chef", "Chef de gare"), x0 + 3, 0); cJSON_AddNumberToObject(o, "id", GARE_ID + gi); cJSON_AddStringToObject(o, "role", "gare"); cJSON_AddNumberToObject(o, "angle", 0); cJSON_AddStringToObject(o, "cheveux", jstr(g, "cheveux", "#8a5a3a")); cJSON_AddStringToObject(o, "habit", jstr(g, "habit", "#4a5a8a"));
    cJSON_AddItemToArray(cJSON_AddArrayToObject(o, "texte"), cJSON_CreateString("En voiture ! Le petit train passe entre les villages."));
}
static int TR_RELIRE;          /* les tests relisent aussi les réglages, comme en vrai (étape 110) */
static void transportsCarte(const char *id, cJSON *j) {
    if (!AUTOTEST || TR_RELIRE) TRD.lu = 0;                    /* les réglages changés sur le NAS se voient à la prochaine carte */
    cJSON *o, *a = trBloc("acces"); if (cJSON_IsTrue(cJSON_GetObjectItem(j, "interieur"))) return;
    int gi = gareIci(id); if (gi >= 0) gareCarte(j, gi);
    if (trOui(trBloc("barque"))) cJSON_ArrayForEach(o, cJSON_GetObjectItem(trBloc("barque"), "lieux")) if (!strcmp(jstr(o, "carte", ""), id) && jnum(o, "clocheX", -1) >= 0) {
        int x = (int)jnum(o, "clocheX", 0), y = (int)jnum(o, "clocheY", 0); fermeCaseSol(j, x, y, 0); cJSON_AddFalseToObject(trObjet(trListe(j, "decor"), "type", "cloche-barque", x, y), "traversable"); }
    if (a && !strcmp(jstr(a, "carte", ""), id) && !cJSON_IsFalse(cJSON_GetObjectItem(a, "actif"))) {      /* le sentier du Grand Lac, au bas du Lac Miroir */
        int x = (int)jnum(a, "x", -1), y = (int)jnum(a, "y", -1), L = (int)jnum(j, "largeur", 0), H = (int)jnum(j, "hauteur", 0), deja = 0; const char *vers = jstr(a, "vers", "");
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "passages")) deja |= !strcmp(jstr(o, "carte", ""), vers);
        if (deja || x < 0 || y < 0 || x >= L || y >= H || !carteExiste(vers)) return;
        int dx = x <= 0 ? 1 : x >= L - 1 ? -1 : 0, dy = dx ? 0 : y <= 0 ? 1 : -1;
        for (int k = 0; k < 3; k++) fermeCaseSol(j, x + dx * k, y + dy * k, '=');
        o = trObjet(trListe(j, "passages"), "carte", vers, x, y); cJSON_AddNumberToObject(o, "vx", jnum(a, "arriveeX", 1)); cJSON_AddNumberToObject(o, "vy", jnum(a, "arriveeY", 1));
        int px = x + dx + (dx ? 0 : 1), py = y + dy + (dx ? 1 : 0); fermeCaseSol(j, px, py, 0); o = trObjet(trListe(j, "habitants"), "nom", "Panneau", px, py); cJSON_AddTrueToObject(o, "panneau"); cJSON_AddNumberToObject(o, "id", 97050);
        cJSON *t = cJSON_AddArrayToObject(o, "texte"); cJSON_AddItemToArray(t, cJSON_CreateString(jstr(a, "texte", "Par ici, le Grand Lac des Nénuphars : une barque t'y attend !")));
    }
}
/* on arrive sur une carte (vieCarte) : les barques, la gare, la voie du paysage */
static void transportsArrivee(void) {
    cJSON *o, *tr = trBloc("train"); int i = 0; BQ.n = 0; if (!BQ.dans) SAUT.duree = 0; BQ.dans = 0; TR.gare = -1; TR.paysage = 0; TR.etat = TE_ATTENTE; TR.t = fminf(12, (float)jnum(tr, "passages", 75) * .3f);
    if (trOui(trBloc("barque"))) cJSON_ArrayForEach(o, cJSON_GetObjectItem(trBloc("barque"), "lieux")) { int l = i++; if (strcmp(jstr(o, "carte", ""), C.id) || BQ.n >= MAX_BARQUES) continue;
        Barque *b = &BQ.b[BQ.n++]; memset(b, 0, sizeof *b); b->lieu = l; b->x = b->x0 = (float)jnum(o, "x", 1); b->z = b->z0 = (float)jnum(o, "y", 1); b->a = b->a0 = (float)jnum(o, "angle", 0) * PI / 180; b->cx = (int)jnum(o, "clocheX", -1); b->cz = (int)jnum(o, "clocheY", -1);
        if (P.barque.lieu == l && !strcmp(P.barque.carte, C.id) && eauIci(P.barque.x, P.barque.z)) { b->x = P.barque.x; b->z = P.barque.z; b->a = P.barque.a; } }
    if (!C.interieur) { TR.gare = gareIci(C.id); if (TR.gare >= 0) { cJSON *g = gareDe(TR.gare); int n = (int)clampf((float)jnum(g, "largeur", 7), 6, 12); TR.qx = (int)clampf((float)jnum(g, "x", 13), 1, (float)(C.L - 1 - n)); TR.xb = TR.qx + 4.5f; if (C.sol[0][TR.qx] != 'p') TR.gare = -1; else for (int x = TR.qx; x < TR.qx + 3; x++) C.bloque[0][x] = 1; } }
    cJSON *l; cJSON_ArrayForEach(l, cJSON_GetObjectItem(tr, "lignes")) if (!strcmp(jstr(l, "paysage", ""), C.id)) { cJSON *v = cJSON_GetObjectItem(l, "voie"); TR.paysage = 1; TR.vy = (float)jnum(v, "y", 13); TR.va = (float)jnum(v, "ampleur", 1.7); TR.vp = (float)jnum(v, "pas", .085); }
    voieFaire();
    for (int k = 0; k < C.npnj; k++) if (!strcmp(C.pnj[k].role, "gare")) { char t[200]; const char *h = jstr(gareDe(TR.gare), "habit", "#4a5a8a"); if (*h == '#') h++; snprintf(t, sizeof t, "%s", jstr(gareDe(TR.gare), "tenue", "")); if (!t[0]) snprintf(t, sizeof t, "haut:veste:%s,chapeau:casquette:%s,bas::%s", h, h, h); pnjSiNomme(&C.pnj[k], t); }
}
/* le héros vient d'être posé (mondeEntrer) : s'il était dans la barque, il y est encore ; sinon il ne reste pas dans l'eau */
static void transportsPose(int neuve) {
    if (P.barque.dedans && !strcmp(P.barque.carte, C.id) && (eauIci(M.x, M.z) || !neuve)) { for (int i = 0; i < BQ.n; i++) if (BQ.b[i].lieu == P.barque.lieu) { BQ.dans = i + 1; barqueAssis(); return; } }
    if (BQ.dans) BQ.dans = 0; P.barque.dedans = 0;
    if (TR.moi != TM_TRAJET && eauIci(M.x, M.z) && nageurDispo() < 0) for (int r = 1; r < 40; r++) for (int k = 0; k < 16; k++) { int x = (int)floorf(M.x + sinf(k * PI / 8) * r), z = (int)floorf(M.z + cosf(k * PI / 8) * r); if (x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1 && !C.bloque[z][x]) { trPoser(x + .5f, z + .5f, M.angle); return; } }
}

/* ---------------------------------------------------------------- le train roule */
static float trPlaceX(int i) { return TR.x - (i - 1) * TR_ECART; }      /* 0 : la locomotive, 1 : notre wagon, 2 : la voiture ; TR.x = notre wagon */
static V3 trVoiture(int i, float *angle) { float x = trPlaceX(i); if (TR.paysage) { *angle = voieA(x); return v3(x, .15f, voieZ(x)); } *angle = PI / 2; return v3(x, .15f, TR_Z); }
static void trFumee(float dt, float v) {
    if ((TR.fumee -= dt) > 0) return; TR.fumee = v > .3f ? .13f : .5f; float a; V3 p = trVoiture(0, &a); if (!TR.paysage && (p.x < TR.x0 || p.x > TR.x1)) return;
    particule(1, vadd(p, v3(sinf(a) * .66f, 1.5f, cosf(a) * .66f)), v3((natAlea() - .5f) * .25f, .75f + natAlea() * .3f, .1f), 1.5f, .1f, .38f, v3(1, 1, 1), .85f);
}
static void trVa(int e) { TR.etat = e; TR.t = 0; }
static void trainMaj(float dt) {              /* celui qui passe à la gare, avec ou sans nous */
    if (TR.gare < 0) return;
    cJSON *t = trBloc("train"); float x = TR.x, da = TR.xb - (TR.x0 - 4), dd = TR.x1 + 5 - TR.xb;
    switch (TR.etat) {
    case TE_ATTENTE: TR.x = TR.x0 - 30; x = TR.x; if ((TR.t -= dt) <= 0 || TR.moi == TM_ATTEND) { trVa(TE_ARRIVE); TR.x = x = TR.x0 - 4; if (TR.moi || fabsf(M.x - TR.xb) + M.z < 14) sfx_sifflet(); } break;
    case TE_ARRIVE: { float u = clampf((TR.t += dt) / 4.2f, 0, 1); TR.x = TR.xb - da * (1 - u) * (1 - u); if (u >= 1) { trVa(TE_QUAI); if (fabsf(M.x - TR.xb) + M.z < 12) sfx_cloche(); } break; }
    case TE_QUAI: TR.t += dt; if (!TR.moi && TR.t > (float)jnum(t, "arret", 7)) { trVa(TE_PART); if (fabsf(M.x - TR.xb) + M.z < 12) sfx_sifflet(); } break;
    default: { float u = clampf((TR.t += dt) / 4.2f, 0, 1); TR.x = TR.xb + dd * u * u; if (u >= 1) { TR.etat = TE_ATTENTE; TR.t = (float)jnum(t, "passages", 75); } } }
    float v = dt > 0 ? (TR.x - x) / dt : 0; TR.roue += (TR.x - x) / .18f; if (TR.etat) trFumee(dt, v);
    if (v > .5f && (TR.tchou -= dt * fminf(v, 6)) <= 0) { TR.tchou = 1.8f; float d = fabsf(M.x - TR.x) + M.z; if (d < 14 || TR.moi) sfx_tchou(TR.moi ? 1 : 1 - d / 14); }
}
/* le siège : le héros sur la banquette du wagon, son Animone sur le coussin devant lui */
static V3 trSiege(float av, float h) { float a; V3 p = trVoiture(1, &a); return vadd(p, v3(sinf(a) * av, h, cosf(a) * av)); }
static void trAssis(void) { TR.moi = TM_DEPART; TR.tm = 0; TR.l = lecteurNeuf(); trVa(TE_PART); sfx_sifflet(); }
static void trPied(void) { TR.moi = TM_RIEN; trPoser(SAUT.vers.x, SAUT.vers.z, 0); P.x = M.x; P.z = M.z; P.angle = 0; TR.t = 2; sauvegarder(); }
static void trLancer(int vers) {              /* la page de la gare : on a choisi */
    TR.vers = vers; TR.moi = TM_ATTEND; TR.tm = 0; M.monture = 0; MN.page = PG_AUCUNE; M.nlignes = 0; TR.cam = 0; if (TR.etat == TE_PART) TR.t = fmaxf(TR.t, 3);
}
static void trCarte(const char *id, float x, float z) { float a = M.camAngle; mondeEntrer(id, x, z); M.camAngle = a; M.banniere = 0; M.infoT = 0; }
static void trArriver(void) {
    cJSON *g = gareDe(TR.vers); trCarte(jstr(g, "carte", "bourg-trefle"), P.x, P.z); TR.fondu = 1; M.banniere = 3;
    if (TR.gare < 0) { TR.moi = TM_RIEN; trPoser(P.x, P.z, 0); return; }
    trPoser(TR.xb, .6f, 0); TR.moi = TM_ARRIVEE; TR.tm = 0; trVa(TE_ARRIVE); TR.x = TR.x0 - 4; sfx_sifflet();
}
static int trajetMaj(float dt) {              /* notre voyage ; renvoie 1 tant qu'il dure */
    TR.fondu = clampf(TR.fondu - dt * 1.6f, 0, 1);        /* même sans voyage : le noir ne reste jamais à l'écran */
    if (!TR.moi) return 0;
    TR.tm += dt; if (P.n) { lecteurJouer(&TR.l, &espece(P.equipe[vieSuiveur()].esp)->modele, "attente"); lecteurAvancer(&TR.l, dt); }
    if (TR.moi == TM_ATTEND) {                /* on rejoint le bord du quai, le train arrive */
        float dx = TR.xb - M.x, dz = .5f - M.z, d = sqrtf(dx * dx + dz * dz); TR.cam = clampf(TR.cam + dt * .9f, 0, 1);
        if (d > .08f && TR.tm < 3) { float v = fminf(d, 2.6f * dt); M.x += dx / d * v; M.z += dz / d * v; M.y = physHauteur(M.y, M.x, M.z, dt); M.angle = angleVers(M.angle, atan2f(dx, dz), clampf(dt * 10, 0, 1)); M.marche += dt * 11; M.vitesse = 3; }
        else { M.x = TR.xb; M.z = .5f; M.y = hauteurSol(M.x, M.z); M.marche = M.vitesse = 0; M.angle = angleVers(M.angle, PI, clampf(dt * 8, 0, 1));
            if (TR.etat == TE_QUAI && TR.t > .4f) { TR.moi = TM_SAUTE; sauter(trSiege(-.3f, .35f), PI / 2, trAssis); } }
        return 1; }
    if (TR.moi == TM_SAUTE || TR.moi == TM_DESCEND) return 1;
    if (TR.moi == TM_DEPART) { V3 p = trSiege(-.3f, 0); M.x = p.x; M.z = p.z; if (TR.tm > 2.4f) TR.fondu = clampf((TR.tm - 2.4f) / .8f, 0, 1);
        if (TR.tm > 3.3f) { cJSON *g = gareDe(TR.vers), *l = trLigne(jstr(g, "ligne", "")); const char *pa = jstr(l, "paysage", "");
            char ca[48]; snprintf(ca, sizeof ca, "%s", jstr(g, "carte", "")); P.x = (float)jnum(g, "x", 13) + 4.5f; P.z = .6f; float px = P.x; TR.moi = TM_TRAJET; TR.tm = 0; TR.fondu = 1;
            if (!pa[0] || !carteExiste(pa)) { trArriver(); return 1; }
            trCarte(pa, 5, 13); snprintf(P.carte, sizeof P.carte, "%s", ca); P.x = px; P.z = .6f; TR.x = 5; TR.dx = 0; sauvegarder(); }
        return 1; }
    if (TR.moi == TM_TRAJET) {
        float du = clampf((float)jnum(trBloc("train"), "duree", 14), 4, 90), v = (C.L - 14) / du, x = TR.x; TR.x += v * dt; TR.roue += (TR.x - x) / .18f; trFumee(dt, v); if ((TR.tchou -= dt * fminf(v, 6)) <= 0) { TR.tchou = 2.2f; sfx_tchou(.8f); }
        V3 p = trSiege(-.3f, 0); M.x = p.x; M.z = p.z; M.y = 0; float a; trVoiture(1, &a); M.angle = a; promeneursMaj(dt);
        if (IN.a && TR.tm > .5f) { sfx_sifflet(); persoGeste(&JOUEUR, GST_SALUE, 1.4f); } if ((IN.b || (IN.tap && TACTILE && touche(ECR_L - 220 * ECH, 0, 220 * ECH, 110 * ECH))) && TR.tm > .8f && TR.tm < du - 1) TR.tm = du - .9f;
        if (TR.tm > du - .9f) TR.fondu = clampf((TR.tm - du + .9f) / .8f, 0, 1);
        if (TR.tm >= du) trArriver();
        return 1; }
    { V3 p = trSiege(-.3f, 0); M.x = p.x; M.z = fmaxf(p.z, .3f); }                  /* TM_ARRIVEE */
    if (TR.etat == TE_QUAI && TR.t > .5f) { M.y = .67f; V3 s = trSiege(-.3f, .35f); M.x = s.x; M.z = s.z; M.y = s.y; TR.moi = TM_DESCEND; sauter(v3(TR.xb, hauteurSol(TR.xb, .6f), .6f), 0, trPied); }
    return 1;
}
static void trainDessiner(void) {
    static const char *V[3] = {"train-loco", "train-wagon", "train-voiture"};
    for (int i = 0; i < TR.nvoie; i++) dessinerM(&TR.voie[i], m4id());
    if (!TR.paysage && TR.gare < 0) return;
#define TR_VU(p) (TR.paysage || boiteVisible(vadd(p, v3(-1.6f, -.3f, -1.6f)), vadd(p, v3(1.6f, 2.8f, 1.6f))))
    if (!TR.paysage) { for (int k = 0; k < 2; k++) { M4 m = trPlace(v3(k ? TR.x1 : TR.x0, 0, TR_Z), k ? -PI / 2 : PI / 2); if (TR_VU(v3(m.m[12], m.m[13], m.m[14]))) trModele("train-tunnel", m); } if (!TR.etat) return; }
    for (int i = 0; i < 3; i++) { float a; V3 p = trVoiture(i, &a); if (!TR.paysage && (p.x < TR.x0 - 1.1f || p.x > TR.x1 + 1.1f)) continue;
        p.y += fabsf(sinf(TR.roue * .5f + i)) * .012f; M4 m = trPlace(p, a); if (!TR_VU(v3(m.m[12], m.m[13], m.m[14]))) continue; trModele(V[i], m);
        for (int k = -1; k <= 1; k++) if (k || !i) trModele("train-roues", m4mul(m, m4mul(m4trans(v3(0, .18f, k * .56f)), m4rotX(TR.roue)))); }
#undef TR_VU
}

/* ================================================================ la page : qui me porte, mes selles ; où va le train */
enum { TP_MONTURE, TP_GARE };
static struct { int mode, n, l[40]; } TPG;              /* l : TP_MONTURE : 0-5 l'équipe, 100 + k une selle ; TP_GARE : la gare */
static void trPreparer(int mode) {
    TPG.mode = mode; TPG.n = 0; transportsLire();
    if (mode == TP_MONTURE) { for (int i = 0; i < P.n; i++) if (monturePeut(P.equipe[i].esp)) TPG.l[TPG.n++] = i; for (int k = 0; k < TRD.nselle; k++) TPG.l[TPG.n++] = 100 + k; return; }
    const char *li = jstr(gareDe(TR.gare), "ligne", ""); int i = 0; cJSON *g; cJSON_ArrayForEach(g, trGares()) { if (i != TR.gare && TPG.n < 40 && !strcmp(jstr(g, "ligne", ""), li) && !cJSON_IsFalse(cJSON_GetObjectItem(g, "actif"))) TPG.l[TPG.n++] = i; i++; }
}
static void montureOuvrir(void) { trPreparer(TP_MONTURE); pageOuvrir(PG_TRANSPORT); int m = montureDispo(); for (int i = 0; i < TPG.n; i++) if (TPG.l[i] == m) MN.sel = i; }
static int transportsLignes(void) { return TPG.n; }
static const char *gareNom(cJSON *g, char *b, size_t n) {
    if (jstr(g, "nom", "")[0]) return jstr(g, "nom", ""); if (!MN.cartes) { char *t = lireContenu("cartes/liste.json", NULL); MN.cartes = t ? cJSON_Parse(t) : cJSON_CreateArray(); free(t); }
    cJSON *o; const char *id = jstr(g, "carte", ""); cJSON_ArrayForEach(o, MN.cartes) if (!strcmp(jstr(o, "id", ""), id)) { snprintf(b, n, "%s", jstr(o, "nom", id)); return b; } return id;
}
static const char *transportsBouton(void) {
    if (MN.sel >= TPG.n) return NULL; int q = TPG.l[MN.sel];
    if (TPG.mode == TP_GARE) return gareOuverte(gareDe(q)) ? "En voiture !" : NULL;
    if (q < 100) return M.monture && M.montureQui == q ? "Descendre" : P.equipe[q].pv > 0 ? "Monter" : NULL;
    const Selle *s = &TRD.selle[q - 100]; return !selleAMoi(s) ? "Acheter" : selleDe(P.selle) == s ? NULL : "La mettre";
}
static void transportsPageMaj(int retour) {
    if (retour) { if (TPG.mode == TP_MONTURE) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_MONTURE); } else MN.page = PG_AUCUNE; return; }
    if (!IN.a || MN.sel >= TPG.n) return;
    int q = TPG.l[MN.sel]; MN.msgT = 2.5f;
    if (TPG.mode == TP_GARE) { cJSON *g = gareDe(q); int prix = (int)jnum(trBloc("train"), "prix", 0);
        if (!gareOuverte(g)) { snprintf(MN.msg, sizeof MN.msg, "%s.", jstr(g, "aide", "")[0] ? jstr(g, "aide", "") : "Va d'abord à pied dans ce village : le train t'y conduira ensuite"); return; }
        if (P.argent < prix) { snprintf(MN.msg, sizeof MN.msg, "Il te manque %d pièces.", prix - P.argent); return; }
        P.argent -= prix; if (prix) sfx_achat(); else sfx_ok(); MN.msgT = 0; compter("petit-train", 1); trLancer(q); return; }
    if (q < 100) {
        if (M.monture && M.montureQui == q) { MN.msgT = 0; MN.page = PG_AUCUNE; montureBascule(); return; }
        if (P.equipe[q].pv <= 0) { snprintf(MN.msg, sizeof MN.msg, "%s est trop fatigué pour te porter.", P.equipe[q].surnom); return; }
        snprintf(P.monture, sizeof P.monture, "%s", ESP[P.equipe[q].esp].id); if (C.interieur || M.surf) { snprintf(MN.msg, sizeof MN.msg, "D'accord ! %s te portera dehors.", P.equipe[q].surnom); return; }
        MN.msgT = 0; MN.page = PG_AUCUNE; montureMonter(q); return; }
    const Selle *s = &TRD.selle[q - 100];
    if (!selleAMoi(s)) { if (P.argent < s->prix) { snprintf(MN.msg, sizeof MN.msg, "Il te manque %d pièces.", s->prix - P.argent); return; }
        char d[48]; snprintf(d, sizeof d, "selle:%s", s->id); P.argent -= s->prix; poserDrap(d); sfx_achat(); }
    else sfx_ok();
    snprintf(P.selle, sizeof P.selle, "%s", s->id); snprintf(MN.msg, sizeof MN.msg, "%s : c'est mis !", s->nom); P.x = M.x; P.z = M.z; sauvegarder();
}
static void transportsPageDessiner(void) {
    char b[240], c[60]; int s = MN.sel; if (TPG.mode == TP_GARE) { snprintf(b, sizeof b, "%s", jstr(trLigne(jstr(gareDe(TR.gare), "ligne", "")), "nom", "Le petit train")); cadre(b); } else cadre("À dos d'Animone");
    int prix = (int)jnum(trBloc("train"), "prix", 0);
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < TPG.n; k++) { int i = MN.premier + k, q = TPG.l[i]; b[0] = 0;
        if (TPG.mode == TP_GARE) { cJSON *g = gareDe(q); if (!gareOuverte(g)) snprintf(b, sizeof b, "pas encore visité"); else if (prix) snprintf(b, sizeof b, "%d pièces", prix); ligneIco("ui:carte"); ligneListe(k, i == s, gareNom(g, c, sizeof c), b); }
        else if (q < 100) { ligneEsp(P.equipe[q].esp); ligneListe(k, i == s, P.equipe[q].surnom, P.equipe[q].pv <= 0 ? "fatigué" : q == (M.monture ? M.montureQui : montureDispo()) ? "ta monture" : ""); }
        else { const Selle *se = &TRD.selle[q - 100]; if (!selleAMoi(se)) snprintf(b, sizeof b, "%d pièces", se->prix); ligneIco("ui:monture"); ligneListe(k, i == s, se->nom, selleDe(P.selle) == se ? "mise" : b); } }
    if (s >= TPG.n) { aide("B : retour"); return; }
    e2Toile(); float x = PAN_X + 16, y = PAN_Y + 14, w = W - PAN_X - 72, h = 290, cx = PAN_X + (W - PAN_X - 40) / 2; int q = TPG.l[s], m = q < 100 ? q : montureDispo(); if (TPG.mode == TP_MONTURE && q >= 100 && M.monture) m = M.montureQui;
    if (TPG.mode == TP_GARE) {
        if (apercuDebut(x, y, w, h, v3(3.1f, 2.1f, 4.3f), v3(0, .5f, -.2f))) { M4 t = m4rotY(.5f + sinf(TEMPS * .4f) * .35f); trModele("train-loco", m4mul(t, m4trans(v3(0, 0, .9f)))); trModele("train-wagon", m4mul(t, m4trans(v3(0, 0, -1.22f)))); for (int k = -1; k <= 1; k++) trModele("train-roues", m4mul(t, m4mul(m4trans(v3(0, .18f, .9f + k * .56f)), m4rotX(TEMPS * 4)))); apercuFin(); }
        cJSON *g = gareDe(q); e2Toile(); text(gareNom(g, c, sizeof c), cx, y + h + 34, 30, INK, 1, 0, INK);
        snprintf(b, sizeof b, "%s", gareOuverte(g) ? jstr(g, "texte", "Installe-toi bien : on admire le paysage, et on y est !") : jstr(g, "aide", "")[0] ? jstr(g, "aide", "") : "Va d'abord à pied dans ce village : le train t'y conduira ensuite"); wrapText(b, PAN_X + 40, y + h + 66, W - PAN_X - 120, 20, DOUX, 28, 9999, 1); }
    else {
        if (m >= 0 && m < P.n) { Espece *e = espece(P.equipe[m].esp); float t = montureTaille(e), hh = (e->modele.assise.y > .05f ? e->modele.assise.y : .6f) * t + 1.1f; static Lecteur l; static int le = -1; if (le != P.equipe[m].esp) { le = P.equipe[m].esp; l = lecteurNeuf(); } lecteurJouer(&l, &e->modele, "marche"); { static float av; lecteurAvancer(&l, clampf(TEMPS - av, 0, .05f)); av = TEMPS; }
            if (apercuDebut(x, y, w, h, v3(0, hh * .85f, hh * 2.15f), v3(0, hh * .52f, 0))) { joueurMaillage(); montureDessiner(&P.equipe[m], e, v3(0, 0, 0), .7f + TEMPS * .4f, &l, q >= 100 ? TRD.selle[q - 100].id : P.selle, 1, 0, &JOUEUR); apercuFin(); } }
        e2Toile(); text(q >= 100 ? TRD.selle[q - 100].nom : P.equipe[q].surnom, cx, y + h + 34, 30, INK, 1, 0, INK);
        wrapText(q >= 100 ? TRD.selle[q - 100].texte : "Il te portera partout dehors. En courant, il galope tant qu'il a de l'élan.", PAN_X + 40, y + h + 66, W - PAN_X - 120, 20, DOUX, 28, 9999, 1); }
    if (transportsBouton()) { snprintf(b, sizeof b, "A : %s    B : retour", transportsBouton()); aide(b); } else aide("B : retour");
}

/* ================================================================ les branchements (monde.h) */
/* ce qu'il y a à portée : 1 descendre de la barque, 2 y monter, 3 la cloche, 4 le chef de gare ; *i son index, (x, y, z) où montrer la bulle */
static int transportsPres(int *i, V3 *ou) {
    if (BQ.dans) { float x, z; if (!barqueRive(&BQ.b[BQ.dans - 1], &x, &z)) return 0; *ou = v3(x, hauteurSol(x, z) + .5f, z); return 1; }
    if (M.surf) return 0;
    for (int k = 0; k < C.npnj; k++) if (!C.pnj[k].cache && !strcmp(C.pnj[k].role, "gare") && fabsf(C.pnj[k].x - M.x) < 1.5f && fabsf(C.pnj[k].z - M.z) < 1.6f) { *i = k; *ou = v3(C.pnj[k].x, hauteurSol(C.pnj[k].x, C.pnj[k].z) + 1.4f, C.pnj[k].z); return 4; }
    for (int k = 0; k < BQ.n; k++) { const Barque *b = &BQ.b[k]; float dx = b->x - M.x, dz = b->z - M.z; if (dx * dx + dz * dz < 1.75f * 1.75f) { *i = k; *ou = v3(b->x, .75f, b->z); return 2; } }
    for (int k = 0; k < BQ.n; k++) { const Barque *b = &BQ.b[k]; float dx = b->cx + .5f - M.x, dz = b->cz + .5f - M.z; if (b->cx >= 0 && dx * dx + dz * dz < 1.35f * 1.35f) { *i = k; *ou = v3(b->cx + .5f, hauteurSol(b->cx + .5f, b->cz + .5f) + 1.35f, b->cz + .5f); return 3; } }
    return 0;
}
static int transportsInteragir(void) {        /* A */
    int i = 0; V3 ou; switch (transportsPres(&i, &ou)) {
    case 1: return barqueDescendre();
    case 2: barqueMonter(i); return 1;
    case 3: barqueCloche(i); return 1;
    case 4: { Habitant *h = &C.pnj[i]; h->angle = atan2f(M.x - h->x, M.z - h->z); trPreparer(TP_GARE); if (TR.gare < 0) return 0; if (!TPG.n) { snprintf(M.info, sizeof M.info, "Aucun train aujourd'hui."); M.infoT = 2; return 1; } pageOuvrir(PG_TRANSPORT); sfx_menu(); return 1; }
    }
    if (BQ.dans) { if (!pecheEssayer()) infoBreve("Approche-toi d'un bord pour descendre."); return 1; }
    return 0;
}
/* chaque image, avant tout le reste ; renvoie 1 quand le monde attend (un saut, un voyage en train) */
static int transportsMaj(float dt) {
    if (BQ.clocheT > 0) BQ.clocheT -= dt;
    if (BQ.dans && P.n) { lecteurJouer(&BQ.l, &espece(P.equipe[vieSuiveur()].esp)->modele, "attente"); lecteurAvancer(&BQ.l, dt); }
    trainMaj(dt); int s = sautMaj(dt); if (trajetMaj(dt)) return 1;
    return s;
}
static int transportsEnTrain(void) { return TR.moi != TM_RIEN; }
static int transportsOccupe(void) { return TR.moi || SAUT.duree > 0; }
static int transportsSansSuiveur(void) { return BQ.dans || TR.moi || (SAUT.duree > 0 && BQ_VERS); }
static int transportsCamera(V3 *oeil, V3 *cible) {
    if (!TR.moi) return 0;
    if (TR.moi == TM_TRAJET) { float a = -.35f + sinf(TR.tm * .28f) * .5f, d = 5.4f; V3 p = trSiege(.4f, .75f); *cible = p; *oeil = vadd(p, v3(sinf(a) * d, 1.75f + sinf(TR.tm * .5f) * .25f, cosf(a) * d)); return 1; }
    V3 q = v3(TR.xb, .95f, -.4f); if (TR.moi == TM_DEPART) q.x = lerpf(TR.xb, fminf(TR.x, TR.xb + 5), .6f); else if (TR.moi == TM_ARRIVEE) q.x = lerpf(TR.xb, fmaxf(TR.x, TR.xb - 5), .5f);
    V3 o = vadd(q, v3(1.9f, 2.0f, 5.6f));
    { V3 b = v3(TR.xb, 1.5f, .2f), d = vsub(vadd(b, v3(1.9f, 1.5f, 4.6f)), b); float l = vlen(d);      /* un bâtiment devant le quai (le musée de Bourg-Trèfle…) : on regarde depuis l'autre côté des rails */
      if (camLibre(b, vmul(d, 1 / l), l) < l - .3f) o = vadd(q, v3(3.6f, 1.75f, -3.4f)); } float k = TR.moi == TM_ATTEND ? TR.cam * TR.cam * (3 - 2 * TR.cam) : 1;
    if (k < 1) { V3 t = cameraCible(), c = cameraPosition(t, M.camAngle); q = vlerp(t, q, k); o = vlerp(c, o, k); }
    *cible = q; *oeil = o; return 1;
}
static int transportsPaysage(void) { return TR.paysage; }
/* un autre joueur en ligne (en_ligne.h) : à dos d'Animone, sur l'eau ou dans sa barque ; 0 : il est à pied */
static int transportsAutre(int i, PersoM *pm) {
    ElAutre *a = &EL.autres[i]; int s = espIdx(a->r.suit); PersoM *h = pm; if (!h) return 0;
    Mon sm; memset(&sm, 0, sizeof sm); sm.brillant = a->r.brillant; sm.teinte = a->r.tc; sm.variante = varianteIdx(a->r.va);
    if (a->r.monture == 3) {
        Barque b = {.x = a->x, .z = a->z, .a = a->angle, .v = a->r.marche}; barqueDessinerUne(&b, 100 + i, a->r.marche ? a->marcheT * .3f : -1);
        V3 p = v3(b.x, barqueY(&b), b.z), av = v3(sinf(b.a), 0, cosf(b.a)); PERSO_ASSIS = 1; dessinerPersoM(h, vadd(p, vadd(vmul(av, -.12f), v3(0, .02f, 0))), b.a, 0, TEMPS); PERSO_ASSIS = 0;
        if (s >= 0) { Espece *e = espece(s); float k = fminf(.46f * e->echelle, .5f); dessinerMon(&sm, e, m4mul(trPlace(vadd(p, vadd(vmul(av, .55f), v3(0, .13f, 0))), b.a), m4echelle(v3(k, k, k))), &a->lect, 1, 1, 1, 1, 1); }
        return 1; }
    if (s < 0) return 0;
    Espece *e = espece(s); int eau = a->r.monture == 2; V3 p = v3(a->x, eau ? -.18f + sinf(TEMPS * 2.2f + i) * .04f : hauteurSol(a->x, a->z), a->z);
    montureDessiner(&sm, e, p, a->angle, &a->lect, eau ? NULL : a->r.selle, eau ? 1.25f : 1, lodPourDistance(vlen(vsub(p, CAM))), h);
    if (!eau) dessinerOmbre(p, .45f * montureTaille(e)); return 1;
}
/* le héros quand quelque chose le porte ; renvoie 1 s'il est dessiné ici */
static int transportsHeros(void) {
    joueurMaillage();
    if (SAUT.duree > 0) { joueurDessiner(sautPlace(), M.angle, 0); return 1; }
    if (TR.moi == TM_DEPART || TR.moi == TM_TRAJET || TR.moi == TM_ARRIVEE) {
        float a; trVoiture(1, &a); PERSO_ASSIS = 1; joueurDessiner(trSiege(-.3f, .35f), a, 0); PERSO_ASSIS = 0;
        if (P.n) { int t = vieSuiveur(); Espece *e = espece(P.equipe[t].esp); float k = fminf(.5f * e->echelle, .55f); dessinerMon(&P.equipe[t], e, m4mul(trPlace(trSiege(.36f, .37f), a), m4echelle(v3(k, k, k))), &TR.l, 1, 1, 1, 1, 1); }
        return 1; }
    if (BQ.dans) { Barque *b = &BQ.b[BQ.dans - 1]; V3 p = v3(b->x, barqueY(b), b->z), av = v3(sinf(b->a), 0, cosf(b->a)); int peche = pecheActive();
        PERSO_ASSIS = !peche; joueurDessiner(vadd(p, vadd(vmul(av, peche ? .15f : -.12f), v3(0, peche ? .07f : .02f, 0))), b->a, 0); PERSO_ASSIS = 0;
        if (P.n) { int t = vieSuiveur(); Espece *e = espece(P.equipe[t].esp); float k = fminf(.46f * e->echelle, .5f); V3 d = vadd(p, vadd(vmul(av, peche ? -.6f : .55f), v3(0, .13f, 0))); dessinerMon(&P.equipe[t], e, m4mul(trPlace(d, b->a), m4echelle(v3(k, k, k))), &BQ.l, 1, 1, 1, 1, 1); }
        return 1; }
    if ((M.monture || M.surf) && M.montureQui >= 0 && M.montureQui < P.n) {     /* sur le dos d'un Animone : lui dessous, le joueur assis dessus */
        Espece *e = espece(P.equipe[M.montureQui].esp); V3 s = v3(M.x, M.surf ? -.18f + sinf(TEMPS * 2.2f) * .04f : M.y, M.z);
        montureDessiner(&P.equipe[M.montureQui], e, s, M.angle, &M.montLect, M.surf ? NULL : P.selle, M.surf ? 1.25f : 1, 0, &JOUEUR);
        if (!M.surf) dessinerOmbre(s, .45f * montureTaille(e)); return 1; }
    return 0;
}
static void transportsDessiner3D(void) { for (int i = 0; i < BQ.n; i++) barqueDessinerUne(&BQ.b[i], i, i == BQ.dans - 1 && M.vitesse > 0 ? BQ.rame : -1); trainDessiner(); }
static void transportsDessiner2D(void) {
    if (M.monture && TRD.galop && (GAL.elan < 1 || GAL.course) && !MN.page && !M.nlignes) {          /* l'élan du galop, sous les pieds du héros */
        float x, y; if (versEcran(v3(M.x, M.y, M.z), &x, &y)) { float w = 120 * ECH; y += 22 * ECH; rectR(x - w / 2 - 3 * ECH, y - 3 * ECH, w + 6 * ECH, 18 * ECH, 9 * ECH, C4(0x6b4229, .85f)); rectR(x - w / 2, y, w, 12 * ECH, 6 * ECH, C4(0xfff0d8, 1)); if (GAL.elan > .1f) rectR(x - w / 2, y, w * GAL.elan, 12 * ECH, 6 * ECH, C4(GAL.souffle ? 0xc9b8a0 : 0xffb84a, 1)); } }
    if (TR.moi == TM_TRAJET && TR.tm > .6f) { char b[120], c[60]; snprintf(b, sizeof b, "En route vers %s", gareNom(gareDe(TR.vers), c, sizeof c)); float w = largeurTexte(b, 26 * ECH) + 60 * ECH; rectR(ECR_L / 2 - w / 2, 20 * ECH, w, 48 * ECH, 24 * ECH, C4(0xf47a62, .95f)); texteC(b, ECR_L / 2, 28 * ECH, 26 * ECH, C4(0xffffff, 1));
        if (TACTILE) { rectR(ECR_L - 186 * ECH, 14 * ECH, 170 * ECH, 66 * ECH, 24 * ECH, C4(0xf6e1b5, .95f)); texteC("Passer", ECR_L - 101 * ECH, 30 * ECH, 28 * ECH, C4(0x5a3a1c, 1)); } else { const char *t = "A : siffler    B : passer"; w = largeurTexte(t, 20 * ECH) + 40 * ECH; rectR(ECR_L / 2 - w / 2, ECR_H - 60 * ECH, w, 38 * ECH, 19 * ECH, C4(0x2a2438, .7f)); texteC(t, ECR_L / 2, ECR_H - 54 * ECH, 20 * ECH, C4(0xffffff, 1)); } }
    if (!TR.moi && SAUT.duree <= 0 && enPromenade() && !pecheActive()) { int i = 0; V3 p; float x, y; static const char *T[] = {"", "Descendre", "Monter", "Sonner", "Le petit train"}; int q = transportsPres(&i, &p); if (q && versEcran(p, &x, &y)) bulleTexte(x, y, T[q], 0xfff6e6, 0x5a3a1c); }
    if (TR.fondu > .01f) rect(0, 0, ECR_L, ECR_H, C4(0x1c1628, TR.fondu));       /* le noir du tunnel */
}

/* ================================================================ la sauvegarde (vieSauver, vieCharger) */
static void transportsSauver(cJSON *j) {
    if (P.monture[0]) cJSON_AddStringToObject(j, "monture", P.monture); if (P.selle[0]) cJSON_AddStringToObject(j, "selle", P.selle);
    if (P.barque.carte[0]) { cJSON *b = cJSON_AddObjectToObject(j, "barque"); cJSON_AddStringToObject(b, "carte", P.barque.carte); cJSON_AddNumberToObject(b, "lieu", P.barque.lieu); cJSON_AddNumberToObject(b, "x", P.barque.x); cJSON_AddNumberToObject(b, "z", P.barque.z); cJSON_AddNumberToObject(b, "a", P.barque.a); if (P.barque.dedans) cJSON_AddNumberToObject(b, "dedans", 1); }
}
static void transportsCharger(cJSON *j) {
    cJSON *b = cJSON_GetObjectItem(j, "barque"); snprintf(P.monture, sizeof P.monture, "%s", jstr(j, "monture", "")); snprintf(P.selle, sizeof P.selle, "%s", jstr(j, "selle", "")); TR.moi = 0; TR.fondu = 0; SAUT.duree = 0; BQ.dans = 0;
    snprintf(P.barque.carte, sizeof P.barque.carte, "%s", jstr(b, "carte", "")); P.barque.lieu = (int)jnum(b, "lieu", 0); P.barque.x = (float)jnum(b, "x", 0); P.barque.z = (float)jnum(b, "z", 0); P.barque.a = (float)jnum(b, "a", 0); P.barque.dedans = (int)jnum(b, "dedans", 0);
}
