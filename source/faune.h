/* faune.h — les poissons et les insectes à collectionner (steve, 2026-12-23, idée 4 : « saisons de pêche et insectes : une collection à
   remplir selon le mois et l'heure, avec un musée au village »). Les espèces sont dans contenu/musee3d.json (« especes », atelier → Musée) :
   mois, heures, météo, où, rareté, taille, famille de modèle et couleurs ; chacune est aussi un objet du même id (type « faune »).
   - la pêche (peche.h) sort un poisson de saison ou un Animone (faunePecher, faunePrendre) ;
   - les insectes vivent autour du joueur (INS) : sur les fleurs, par terre, sur les arbres, au-dessus de l'eau ; ils ont peur quand on court ;
     A avec le filet à insectes, que donne le conservateur du musée : un coup de filet ;
   - leurs modèles : « faune-<famille> » de decors3d.json, avec « -queue » (elle bat de gauche à droite) et « -aile » (dessinée aussi en miroir) ;
     blanc, #cccccc et #999999 prennent les trois couleurs de l'espèce ; tous dans un seul maillage par image (faVider) ;
   - P.faune : combien on en a attrapé, le plus grand, et ce qui est offert au musée (musee.h).
   Le hasard : natAlea, jamais rand(). Dort pendant les tests sauf FA.force. Inclus après commandes.h. */
#pragma once

#define MAX_FAMILLE 40
#define MAX_INS 10
#define FILET_T .5f                /* un coup de filet */
#define MONTRE_T 2.f               /* on montre sa prise */
enum { EA_RIVIERE = 1, EA_LAC = 2, EA_MER = 4 };
enum { LI_FLEUR, LI_SOL, LI_ARBRE, LI_EAU, LI_VOLE, LI_N };
static const char *EAU_ID[3] = {"riviere", "lac", "mer"}, *EAU_NOM[3] = {"rivière", "lac", "mer"};
static const char *LIEU_FA[LI_N] = {"fleur", "sol", "arbre", "eau", "vole"}, *LIEU_FNOM[LI_N] = {"sur les fleurs", "par terre", "sur les arbres", "au-dessus de l'eau", "en l'air"};
typedef struct { char id[32], nom[40], texte[200], meteo[12]; int poisson, mois, nh, milieux, eaux, lieu, rarete, fam; float h[4][2], tmin, tmax; V3 c[3]; } Faune;
static Faune FAU[MAX_FAUNE]; static int NFAU = -1, fauGen = -1; static cJSON *FAU_J, *fauObj;
typedef struct { char nom[24]; Constr m[3]; signed char *k[3]; float pz, py; int vole; } Famille;      /* m : corps, queue, aile ; k : la couleur de chaque sommet ; pz : l'axe de la queue, py : celui de l'aile */
static Famille FAM[MAX_FAMILLE]; static int NFAM;
typedef struct { int on, esp, etat, ax, az; float x, z, y, bx, bz, angle, t, peur, pause; V3 p; } Insecte;
enum { IN_CALME, IN_FUIT };
static struct {
    int force, actif, chance, nombre; float cadence, mefiance, portee, raretes[5]; char objet[32]; const char *mer, *sauf;
    Insecte i[MAX_INS]; float attente; char carte[40];
    float coup; int touche, pris;                         /* le coup de filet en cours */
    int montre; float montreT, taille; char dire1[160], dire2[160];      /* la prise qu'on montre (1 + espèce) */
    Constr lot; GLuint vbo;
} FA;

/* ---------------------------------------------------------------- les espèces (musee3d.json) */
static cJSON *faJ(const char *a, const char *b) { return cJSON_GetObjectItem(cJSON_GetObjectItem(FAU_J, a), b); }
static int faDans(cJSON *l, const char *s) { cJSON *o; cJSON_ArrayForEach(o, l) if (cJSON_IsString(o) && !strcmp(o->valuestring, s)) return 1; return 0; }
static int familleIdx(const char *nom) {
    if (!strncmp(nom, "faune-", 6)) nom += 6;
    for (int i = 0; i < NFAM; i++) if (!strcmp(FAM[i].nom, nom)) return i;
    if (NFAM >= MAX_FAMILLE) return 0;
    Famille *f = &FAM[NFAM]; memset(f, 0, sizeof *f); snprintf(f->nom, sizeof f->nom, "%s", nom);
    static const char *SUITE[3] = {"", "-queue", "-aile"}; V3 M0 = couleurHex("#ffffff"), M1 = couleurHex("#cccccc"), M2 = couleurHex("#999999");
    for (int q = 0; q < 3; q++) { char n[48]; snprintf(n, sizeof n, "faune-%s%s", nom, SUITE[q]); cJSON *d = decorJSON(n); if (!d) continue;
        M4 garde = MB; MB = m4id(); meubleFormes(&f->m[q], d); MB = garde; Constr *c = &f->m[q]; if (!c->n) continue;
        f->k[q] = (signed char *)calloc((size_t)c->n, 1); float zx = -9, xn = 9;
        for (int i = 0; i < c->n; i++) { const float *v = c->v + (size_t)i * VF;
            #define PRES(m) (fabsf(v[6] - m.x) + fabsf(v[7] - m.y) + fabsf(v[8] - m.z) < .03f)
            f->k[q][i] = PRES(M0) ? 1 : PRES(M1) ? 2 : PRES(M2) ? 3 : 0;
            #undef PRES
            zx = fmaxf(zx, v[2]); if (v[0] < xn) { xn = v[0]; if (q == 2) f->py = v[1]; } }
        if (q == 1) f->pz = zx; else if (q == 2) f->vole = 1; }
    return NFAM++;
}
static void fauneCharger(void) {
    if (fauGen == contenuGen && fauObj == OBJETS && NFAU >= 0) return;
    fauGen = contenuGen; fauObj = OBJETS; NFAU = 0; if (FAU_J) cJSON_Delete(FAU_J); FAU_J = lireJSON("musee3d.json");
    for (int i = 0; i < NFAM; i++) for (int q = 0; q < 3; q++) { free(FAM[i].m[q].v); free(FAM[i].k[q]); }
    memset(FAM, 0, sizeof FAM); NFAM = 0; memset(FA.i, 0, sizeof FA.i);
    cJSON *in = cJSON_GetObjectItem(FAU_J, "insectes"), *it, *o; FA.actif = FAU_J && !cJSON_IsFalse(cJSON_GetObjectItem(FAU_J, "actif"));
    FA.chance = (int)jnum(cJSON_GetObjectItem(FAU_J, "peche"), "chancePoisson", 65); FA.nombre = (int)clampf((float)jnum(in, "nombre", 5), 0, MAX_INS);
    FA.cadence = fmaxf(.5f, (float)jnum(in, "cadence", 5)); FA.mefiance = (float)jnum(in, "mefiance", 100) / 100; FA.portee = (float)jnum(in, "portee", 100) / 100;
    snprintf(FA.objet, sizeof FA.objet, "%s", jstr(in, "objet", "filet-insectes"));
    { cJSON *r = cJSON_GetObjectItem(FAU_J, "raretes"); static const float D[5] = {100, 45, 18, 7, 2.5f}; for (int k = 0; k < 5; k++) { cJSON *v = cJSON_GetArrayItem(r, k); FA.raretes[k] = cJSON_IsNumber(v) ? fmaxf(0, (float)v->valuedouble) : D[k]; } }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(FAU_J, "especes")) if (NFAU < MAX_FAUNE) {
        Faune *f = &FAU[NFAU]; memset(f, 0, sizeof *f); snprintf(f->id, sizeof f->id, "%s", jstr(it, "id", "")); if (!f->id[0] || !objetDe(f->id)) continue;
        snprintf(f->nom, sizeof f->nom, "%s", jstr(it, "nom", objetNom(f->id))); snprintf(f->texte, sizeof f->texte, "%s", jstr(it, "texte", "")); snprintf(f->meteo, sizeof f->meteo, "%s", jstr(it, "meteo", ""));
        f->poisson = strcmp(jstr(it, "sorte", "poisson"), "insecte") != 0; f->rarete = (int)clampf((float)jnum(it, "rarete", 1), 1, 5); f->fam = familleIdx(jstr(it, "modele", "fin"));
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(it, "mois")) if (cJSON_IsNumber(o) && o->valuedouble >= 1 && o->valuedouble <= 12) f->mois |= 1 << (int)o->valuedouble;
        if (!f->mois) f->mois = 0x1ffe;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(it, "heures")) if (f->nh < 4 && cJSON_GetArraySize(o) == 2) { f->h[f->nh][0] = (float)cJSON_GetArrayItem(o, 0)->valuedouble; f->h[f->nh++][1] = (float)cJSON_GetArrayItem(o, 1)->valuedouble; }
        f->milieux = milieuMasque(cJSON_GetObjectItem(it, "milieux")); for (int k = 0; k < 3; k++) if (faDans(cJSON_GetObjectItem(it, "eaux"), EAU_ID[k])) f->eaux |= 1 << k;
        for (int k = 0; k < LI_N; k++) if (!strcmp(jstr(it, "lieu", ""), LIEU_FA[k])) f->lieu = k;
        o = cJSON_GetObjectItem(it, "taille"); f->tmin = cJSON_GetArraySize(o) == 2 ? (float)cJSON_GetArrayItem(o, 0)->valuedouble : 5; f->tmax = cJSON_GetArraySize(o) == 2 ? fmaxf(f->tmin, (float)cJSON_GetArrayItem(o, 1)->valuedouble) : 10;
        for (int k = 0; k < 3; k++) { cJSON *c = cJSON_GetArrayItem(cJSON_GetObjectItem(it, "couleurs"), k); f->c[k] = cJSON_IsString(c) ? couleurHex(c->valuestring) : v3(.8f, .8f, .8f); }
        NFAU++; }
}
static int fauneIdx(const char *id) { fauneCharger(); for (int i = 0; i < NFAU; i++) if (!strcmp(FAU[i].id, id)) return i; return -1; }
static int fauneActive(void) { fauneCharger(); return FA.actif && NFAU > 0 && (!AUTOTEST || FA.force); }

/* ---------------------------------------------------------------- quand et où */
static int fauneMoisOk(const Faune *f, int m) { return f->mois >> m & 1; }
static int fauneHeureOk(const Faune *f, float h) {
    if (!f->nh) return 1;
    for (int k = 0; k < f->nh; k++) { float a = f->h[k][0], b = f->h[k][1]; if (a <= b ? h >= a && h < b : h >= a || h < b) return 1; }
    return 0;
}
static int fauneMeteoOk(const Faune *f) {
    int pluie = !strcmp(C.meteo, "pluie") || !strcmp(C.meteo, "orage"), neige = !strcmp(C.meteo, "neige");
    return !f->meteo[0] || (!strcmp(f->meteo, "pluie") ? pluie : !strcmp(f->meteo, "neige") ? neige : !pluie && !neige);
}
static int fauneMaintenant(const Faune *f) { int m; dateJeu(&m, NULL, NULL); return fauneMoisOk(f, m) && fauneHeureOk(f, heureJeu()) && fauneMeteoOk(f); }
/* l'eau d'une case : la mer (son sol, ou une carte de « mer »), un lac (lac, forêt, marais), sinon une rivière */
static int fauneEau(int x, int z) {
    char s = x >= 0 && z >= 0 && x < C.L && z < C.H ? C.sol[z][x] : '~'; if (s == 'm' || faDans(faJ("peche", "mer"), C.id)) return EA_MER;
    int mi = milieuIci(); return s == 'w' || s == 'W' || (mi >= 0 && (!strcmp(MILIEUX[mi], "lac") || !strcmp(MILIEUX[mi], "foret"))) ? EA_LAC : EA_RIVIERE;
}
/* une espèce au hasard parmi celles d'ici et de maintenant (les rares le sont) ; -1 : aucune. lieu : pour les insectes, -1 = tous */
static int fauneTirer(int poisson, int eau, int milieu, int lieu) {
    float p[MAX_FAUNE], tot = 0; fauneCharger();
    for (int i = 0; i < NFAU; i++) { Faune *f = &FAU[i]; p[i] = 0; if (f->poisson != poisson || (poisson ? !(f->eaux & eau) : milieu < 0 || !(f->milieux >> milieu & 1) || (lieu >= 0 && f->lieu != lieu)) || !fauneMaintenant(f)) continue;
        p[i] = FA.raretes[f->rarete - 1]; tot += p[i]; }
    if (tot <= 0) return -1;
    float r = natAlea() * tot; for (int i = 0; i < NFAU; i++) if (p[i] > 0 && (r -= p[i]) <= 0) return i;
    return -1;
}
static float fauneTaille(const Faune *f) { float u = (natAlea() + natAlea()) / 2; return roundf((f->tmin + (f->tmax - f->tmin) * u) * 10) / 10; }
static void tailleTexte(float cm, char *b, size_t n) { if (cm >= 100) { int r = (int)roundf(cm); snprintf(b, n, "%d,%02d m", r / 100, r % 100); } else if (cm >= 10) snprintf(b, n, "%d cm", (int)roundf(cm)); else { snprintf(b, n, "%.1f cm", cm); for (char *c = b; *c; c++) if (*c == '.') *c = ','; } }

/* ---------------------------------------------------------------- le carnet : P.faune */
static int faunePart(const char *id, int creer) {
    for (int i = 0; i < P.nfaune; i++) if (!strcmp(P.faune[i].id, id)) return i;
    if (!creer || P.nfaune >= MAX_FAUNE) return -1;
    memset(&P.faune[P.nfaune], 0, sizeof P.faune[0]); snprintf(P.faune[P.nfaune].id, sizeof P.faune[0].id, "%s", id); return P.nfaune++;
}
static int fauneVue(int e) { int k = faunePart(FAU[e].id, 0); return k >= 0 ? P.faune[k].n : 0; }
static int fauneOfferte(int e) { int k = faunePart(FAU[e].id, 0); return k >= 0 && P.faune[k].don; }
/* on vient d'attraper une espèce : le sac, le carnet, et le héros la montre */
static void faunePrendre(int e, const char *verbe) {
    if (e < 0 || e >= NFAU) return;
    Faune *f = &FAU[e]; int k = faunePart(f->id, 1); if (k < 0) return; float t = fauneTaille(f); char b[24]; tailleTexte(t, b, sizeof b);
    int neuf = !P.faune[k].n, record = !neuf && t > P.faune[k].best + .05f; P.faune[k].n++; if (t > P.faune[k].best) P.faune[k].best = t;
    int off = RECUS_OFF; RECUS_OFF = 1; sacAjouter(f->id, 1); RECUS_OFF = off;
    snprintf(FA.dire1, sizeof FA.dire1, "%s : %s ! %s%s", verbe, f->nom, b, neuf ? ". Une nouvelle espèce !" : record ? ". Ton nouveau record !" : ".");
    snprintf(FA.dire2, sizeof FA.dire2, "%s", neuf ? f->texte : ""); FA.montre = e + 1; FA.montreT = MONTRE_T; FA.taille = t;
    persoGeste(&JOUEUR, f->poisson ? GE_PRISE : GE_VICTOIRE, MONTRE_T); if (neuf) sfx_succes(); else sfx_item();
    compter(f->poisson ? "pecher-poisson" : "attraper-insecte", 1); if (neuf) compter("nouvelle-espece", 1);
}
static void fauneSauver(cJSON *j) {
    if (!P.nfaune && !P.museePalier) return;
    cJSON *a = cJSON_AddObjectToObject(j, "musee"), *l = cJSON_AddArrayToObject(a, "especes"); if (P.museePalier) cJSON_AddNumberToObject(a, "palier", P.museePalier);
    for (int i = 0; i < P.nfaune; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", P.faune[i].id); cJSON_AddNumberToObject(o, "n", P.faune[i].n); cJSON_AddNumberToObject(o, "taille", roundf(P.faune[i].best * 10) / 10.0);
        if (P.faune[i].don) cJSON_AddNumberToObject(o, "offert", 1); cJSON_AddItemToArray(l, o); }
}
static void fauneChargerPartie(cJSON *j) {
    cJSON *a = cJSON_GetObjectItem(j, "musee"), *o; P.nfaune = 0; P.museePalier = (int)jnum(a, "palier", 0);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(a, "especes")) { const char *id = jstr(o, "id", ""); int k = id[0] ? faunePart(id, 1) : -1; if (k < 0) continue;
        P.faune[k].n = (int)jnum(o, "n", 1); P.faune[k].best = (float)jnum(o, "taille", 0); P.faune[k].don = (int)jnum(o, "offert", 0); }
}

/* ---------------------------------------------------------------- le dessin : corps, queue et ailes de chaque animal, dans un seul maillage */
static void faMorceau(const Famille *f, int q, M4 m, const V3 *col, int retourne, float sombre) {
    const Constr *s = &f->m[q];
    for (int i = 0; i < s->n; i++) { int j = retourne ? i - i % 3 + 2 - i % 3 : i; const float *d = s->v + (size_t)j * VF; int k = f->k[q][j]; V3 c = k ? col[k - 1] : v3(d[6], d[7], d[8]); if (sombre > 0) c = v3(.06f, .12f, .2f);
        cPointT(&FA.lot, m4point(m, v3(d[0], d[1], d[2])), vnorm(m4dir(m, v3(d[3], d[4], d[5]))), c, sombre > 0 ? 0 : d[9], d[10], d[11], d[12]); }
}
/* t : son temps (la queue et les ailes bougent) ; vol : il bat des ailes, sinon elles se reposent ; sombre : une ombre sous l'eau */
static void faAjouter(int e, M4 m, float t, int vol, float sombre) {
    if (e < 0 || e >= NFAU) return;
    const Famille *f = &FAM[FAU[e].fam]; const V3 *c = FAU[e].c; faMorceau(f, 0, m, c, 0, sombre);
    if (f->m[1].n) faMorceau(f, 1, m4mul(m, m4mul(m4trans(v3(0, 0, f->pz)), m4mul(m4rotY(sinf(t * 7) * (f->pz > 0 ? .2f : .5f)), m4trans(v3(0, 0, -f->pz))))), c, 0, sombre);
    if (f->m[2].n) { int vite = !strcmp(f->nom, "abeille") || !strcmp(f->nom, "libellule") || !strcmp(f->nom, "luciole"); float b = vite ? .15f + sinf(t * 60) * .3f : vol ? .35f + sinf(t * 15) * .85f : .85f + sinf(t * 1.8f) * .35f;
        M4 a = m4mul(m4trans(v3(0, f->py, 0)), m4mul(m4rotZ(b), m4trans(v3(0, -f->py, 0)))); faMorceau(f, 2, m4mul(m, a), c, 0, sombre); faMorceau(f, 2, m4mul(m, m4mul(m4echelle(v3(-1, 1, 1)), a)), c, 1, sombre); }
}
static void faVider(float alpha) {
    if (!FA.lot.n) return;
    if (!FA.vbo) glGenBuffers(1, &FA.vbo); glBindBuffer(GL_ARRAY_BUFFER, FA.vbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(float) * VF * (size_t)FA.lot.n), FA.lot.v, GL_STREAM_DRAW);
    Mesh m = {FA.vbo, FA.lot.n}; if (alpha < 1) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); }
    dessiner(&m, m4id(), 1, 1, 1, alpha); if (alpha < 1) { glDepthMask(GL_TRUE); glDisable(GL_BLEND); } FA.lot.n = 0;
}
/* sa taille dans le monde : un petit reste visible, un géant reste raisonnable (tout mignon) */
static float fauneEchelle(int e, float cm) { return FAU[e].poisson ? clampf(.4f + .17f * log2f(fmaxf(cm, 1) / 8), .4f, 1.35f) : clampf(1.f + .12f * log2f(fmaxf(cm, .5f) / 3), .8f, 1.4f); }
/* un maillage de l'espèce posé à l'origine (son icône : meubleIconeRendre de maison.h) */
static int fauneMaille(const char *id, Mesh *me, V3 *mn, V3 *mx) {
    int e = fauneIdx(id); if (e < 0) return 0;
    FA.lot.n = 0; faAjouter(e, FAU[e].poisson ? m4rotY(1.35f) : m4id(), FAU[e].poisson ? .1f : .03f, 0, 0); if (!FA.lot.n) return 0;
    *mn = v3(9, 9, 9); *mx = v3(-9, -9, -9); for (int i = 0; i < FA.lot.n; i++) { const float *q = FA.lot.v + (size_t)i * VF; *mn = v3(fminf(mn->x, q[0]), fminf(mn->y, q[1]), fminf(mn->z, q[2])); *mx = v3(fmaxf(mx->x, q[0]), fmaxf(mx->y, q[1]), fmaxf(mx->z, q[2])); }
    if (!FA.vbo) glGenBuffers(1, &FA.vbo); glBindBuffer(GL_ARRAY_BUFFER, FA.vbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(float) * VF * (size_t)FA.lot.n), FA.lot.v, GL_STREAM_DRAW);
    me->vbo = FA.vbo; me->n = FA.lot.n; FA.lot.n = 0; return 1;
}

/* ---------------------------------------------------------------- la pêche (peche.h) */
static int poissonEau(float x, float z);      /* vie_nature.h */
static int faunePecheIci(int x, int z) { if (!fauneActive() || faDans(faJ("peche", "sauf"), C.id)) return 0; int ea = fauneEau(x, z); for (int i = 0; i < NFAU; i++) if (FAU[i].poisson && (FAU[i].eaux & ea) && fauneMaintenant(&FAU[i])) return 1; return 0; }
/* ce qui va mordre : un poisson de saison (son numéro), ou -1 : comme avant, un Animone ou un objet */
static int faunePecher(int x, int z, int animones) { if (!faunePecheIci(x, z) || (animones && natAlea() * 100 >= FA.chance)) return -1; return fauneTirer(1, fauneEau(x, z), -1, -1); }
static int fauneRare(int e) { return e < 0 || e >= NFAU ? 0 : FAU[e].rarete >= 4 ? 2 : FAU[e].rarete == 3 ? 1 : 0; }
/* au bout de la ligne, pendant qu'il saute : k de 0 (l'eau) à 1 (la rive) */
static float fauneSaut(int e, V3 p, float angle, float k) { float s = fauneEchelle(e, (FAU[e].tmin + FAU[e].tmax) / 2) * 1.15f; faAjouter(e, m4mul(m4trans(p), m4mul(m4rotY(angle + (1 - k) * 5), m4mul(m4rotX(-1.1f + k * .6f), m4echelle(v3(s, s, s))))), TEMPS * 2.5f, 1, 0); faVider(1); return s; }
/* pendant l'attente, son ombre tourne sous l'eau et vient vers le bouchon ; pres : 0 loin, 1 dessus */
static void fauneOmbre(int e, V3 bouchon, float t, float pres) {
    float r = lerpf(1.5f, .22f, pres), a = t * (.9f - .4f * pres) + e, s = fauneEchelle(e, (FAU[e].tmin + FAU[e].tmax) / 2) * 1.1f; V3 p = v3(bouchon.x + cosf(a) * r, bouchon.y + .035f, bouchon.z + sinf(a) * r);
    if (!poissonEau(p.x, p.z)) { p.x = lerpf(p.x, bouchon.x, .7f); p.z = lerpf(p.z, bouchon.z, .7f); }
    float cap = atan2f(-sinf(a), cosf(a)); if (pres > .6f) cap = angleVers(cap, atan2f(bouchon.x - p.x, bouchon.z - p.z), (pres - .6f) * 2.5f);
    faAjouter(e, m4mul(m4trans(p), m4mul(m4rotY(cap), m4echelle(v3(s, .03f, s)))), t, 1, 1); faVider(.42f);
}

/* ---------------------------------------------------------------- les insectes autour du joueur */
static float insDist(const Insecte *s) { return hypotf(s->p.x - M.x, s->p.z - M.z); }
static int insSol(int x, int z) { return x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1 && !C.bloque[z][x]; }
static int insEau(int x, int z) { return x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1 && C.bloque[z][x] == 2; }
static int insLibre(int x, int z) {
    for (int k = 0; k < C.npass; k++) if (abs(C.pass[k].x - x) + abs(C.pass[k].y - z) < 3) return 0;
    for (int k = 0; k < C.npnj; k++) if (fabsf(C.pnj[k].x - x - .5f) + fabsf(C.pnj[k].z - z - .5f) < 1.6f) return 0;
    for (int k = 0; k < MAX_INS; k++) if (FA.i[k].on && fabsf(FA.i[k].x - x - .5f) + fabsf(FA.i[k].z - z - .5f) < 2.2f) return 0;
    return 1;
}
/* une place pour lui, entre « pres » et « loin » mètres du joueur ; 0 si on n'en trouve pas */
static int insPlace(Insecte *s, int lieu, float pres, float loin) {
    for (int k = 0; k < 70; k++) {
        float a = natAlea() * 2 * PI, d = pres + natAlea() * (loin - pres); int x = (int)floorf(M.x + sinf(a) * d), z = (int)floorf(M.z + cosf(a) * d); if (!insLibre(x, z)) continue;
        if (lieu == LI_ARBRE) { static const int V[4][2] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}}; if (x < 1 || z < 1 || x >= C.L - 1 || z >= C.H - 1 || C.cime[z][x] < 16) continue;
            for (int q = 0; q < 3; q++) if (insSol(x + V[q][0], z + V[q][1])) { s->ax = V[q][0]; s->az = V[q][1]; s->x = x + .5f + s->ax * .5f; s->z = z + .5f + s->az * .5f; s->y = hauteurSol(x + .5f + s->ax, z + .5f + s->az) + .62f; s->angle = atan2f((float)s->ax, (float)s->az); return 1; }
            continue; }
        if (lieu == LI_EAU) { if (!insEau(x, z) || !(insSol(x + 1, z) || insSol(x - 1, z) || insSol(x, z + 1) || insSol(x, z - 1))) continue; }
        else { if (!insSol(x, z) || C.herbe[z][x]) continue; if (lieu == LI_FLEUR && k < 45 && !strchr(",h", C.sol[z][x])) continue; }
        s->x = s->bx = x + .5f; s->z = s->bz = z + .5f; s->y = hauteurSol(s->x, s->z); s->angle = natAlea() * 6; return 1; }
    return 0;
}
static int insNaitre(Insecte *s, int e, float pres, float loin) { memset(s, 0, sizeof *s); if (e < 0 || !insPlace(s, FAU[e].lieu, pres, loin)) return 0; s->on = 1; s->esp = e; s->t = natAlea() * 40; s->p = v3(s->x, s->y, s->z); return 1; }
static int insActifs(void) { return fauneActive() && !C.interieur && !MN.page && !faDans(faJ("insectes", "sauf"), C.id); }
static void insectesMaj(float dt) {
    if (strcmp(FA.carte, C.id)) { snprintf(FA.carte, sizeof FA.carte, "%s", C.id); memset(FA.i, 0, sizeof FA.i); FA.attente = .5f; FA.coup = 0; }
    if (!insActifs()) { if (!fauneActive() || C.interieur) memset(FA.i, 0, sizeof FA.i); return; }
    int nb = 0; for (int i = 0; i < MAX_INS; i++) nb += FA.i[i].on;
    if (nb < FA.nombre && !FA.force && (FA.attente -= dt) <= 0) { FA.attente = nb ? FA.cadence * (.6f + natAlea() * .8f) : .8f;
        for (int i = 0; i < MAX_INS; i++) if (!FA.i[i].on) { insNaitre(&FA.i[i], fauneTirer(0, 0, milieuIci(), -1), nb ? 9 : 5, 14); break; } }
    for (int i = 0; i < MAX_INS; i++) { Insecte *s = &FA.i[i]; if (!s->on) continue;
        const Faune *f = &FAU[s->esp]; const Famille *fa = &FAM[f->fam]; s->t += dt; float d = insDist(s), t = s->t;
        if (d > 20) { s->on = 0; continue; }
        if (s->etat == IN_FUIT) { s->pause += dt; float v = fa->vole ? 3.2f : 2.4f; s->x += sinf(s->angle) * v * dt; s->z += cosf(s->angle) * v * dt; float sol = hauteurSol(s->x, s->z);
            s->p = fa->vole || f->lieu == LI_ARBRE ? v3(s->x, s->p.y + dt * (1.2f + s->pause * 1.6f), s->z) : v3(s->x, sol + fabsf(sinf(s->pause * 9)) * .3f, s->z); if (s->pause > 2.2f) s->on = 0; continue; }
        /* il a peur : en courant on l'effraie de loin, en marchant de plus près ; immobile, il se rassure */
        float bouge = M.monture ? 2.6f : M.course && M.vitesse > .2f ? 2.2f : M.vitesse > .2f || M.marche > 0 ? .55f : -.5f, r = bouge > 2 ? 4.6f : 2.1f; if (FA.coup > 0 || FA.montre) bouge = -.5f;
        s->peur = clampf(s->peur + (d < r ? (bouge > 0 ? bouge * FA.mefiance * (.7f + .15f * f->rarete) : bouge) : -.6f) * dt, 0, 1);
        if (s->peur >= 1 && FA.mefiance > 0) { s->etat = IN_FUIT; s->pause = 0; s->angle = atan2f(s->p.x - M.x, s->p.z - M.z) + (natAlea() - .5f) * .8f; continue; }
        switch (f->lieu) {
        case LI_ARBRE: s->p = v3(s->x, s->y + sinf(t * .4f) * .12f, s->z); break;
        case LI_SOL: {         /* il marche un peu, s'arrête ; une sauterelle fait des bonds */
            float dx = s->bx - s->x, dz = s->bz - s->z, l = hypotf(dx, dz); int saute = !strcmp(fa->nom, "sauterelle"); float v = saute ? 1.1f : !strcmp(fa->nom, "escargot") || !strcmp(fa->nom, "chenille") ? .09f : .32f;
            if ((s->pause -= dt) > 0) { s->p = v3(s->x, hauteurSol(s->x, s->z), s->z); break; }
            if (l < .08f) { s->pause = .8f + natAlea() * 2.5f; float a = natAlea() * 2 * PI, q = .4f + natAlea() * .9f; if (insSol((int)floorf(s->x + sinf(a) * q), (int)floorf(s->z + cosf(a) * q))) { s->bx = s->x + sinf(a) * q; s->bz = s->z + cosf(a) * q; } break; }
            s->angle = angleVers(s->angle, atan2f(dx, dz), clampf(dt * 7, 0, 1)); float pas = fminf(l, v * dt); s->x += dx / l * pas; s->z += dz / l * pas; s->p = v3(s->x, hauteurSol(s->x, s->z) + (saute ? fabsf(sinf(t * 7)) * .22f : 0), s->z); break; }
        default: { float am = f->lieu == LI_EAU ? .5f : .7f, vi = f->lieu == LI_EAU ? 1.5f : 1, ht = f->lieu == LI_FLEUR ? .5f : f->lieu == LI_EAU ? .55f : .95f; V3 a = s->p;
            s->p = v3(s->bx + (sinf(t * .7f * vi) * .9f + sinf(t * 2.1f) * .2f) * am, s->y + ht + .14f * sinf(t * 1.7f) + (fa->vole ? .04f * sinf(t * 8) : 0), s->bz + (cosf(t * .55f * vi) * .8f + sinf(t * 1.6f) * .25f) * am);
            if (fabsf(s->p.x - a.x) + fabsf(s->p.z - a.z) > 1e-5f) s->angle = angleVers(s->angle, atan2f(s->p.x - a.x, s->p.z - a.z), clampf(dt * 5, 0, 1)); } } }
}
static int insDevant(float portee) {       /* l'insecte le plus proche devant le héros */
    float fx = sinf(M.angle), fz = cosf(M.angle), best = portee; int b = -1; if (M.monture || M.surf) return -1;
    for (int i = 0; i < MAX_INS; i++) { Insecte *s = &FA.i[i]; if (!s->on || s->etat) continue; float dx = s->p.x - M.x, dz = s->p.z - M.z, d = hypotf(dx, dz); if (d < best && (d < .5f || (dx * fx + dz * fz) / d > .25f)) { best = d; b = i; } }
    return b;
}
static float filetPortee(void) { return 1.75f * FA.portee * outilVal("filet", "portee", 1); }
static int fauneInteragir(void) {
    if (!insActifs()) return 0;
    int i = insDevant(filetPortee() + .5f); if (i < 0) return 0;
    if (sacCompte(FA.objet) < 1) { char b[200]; M.nlignes = 0; M.ligne = 0; snprintf(b, sizeof b, "Oh, un insecte ! Il te faudrait un filet. %s, au musée du village, en prête un aux curieux.", jstr(cJSON_GetObjectItem(FAU_J, "musee"), "conservateur", "Le conservateur")); dire(b); return 1; }
    M.angle = atan2f(FA.i[i].p.x - M.x, FA.i[i].p.z - M.z); FA.coup = .001f; FA.touche = 0; FA.pris = -1; persoGeste(&JOUEUR, GST_FRAPPE, FILET_T); return 1;
}
/* chaque image ; 1 : on donne un coup de filet, ou on montre sa prise */
static int fauneMaj(float dt) {
    insectesMaj(dt);
    if (FA.montre) { M.vitesse = 0; M.marche = 0; float av = FA.montreT; FA.montreT -= dt; if (av > .3f && FA.montreT <= .3f) { M.nlignes = 0; M.ligne = 0; dire(FA.dire1); if (FA.dire2[0]) dire(FA.dire2); }
        if (FA.montreT <= 0) FA.montre = 0; else return 1; }
    if (FA.coup <= 0) return 0;
    M.vitesse = 0; M.marche = 0; FA.coup += dt;
    if (!FA.touche && FA.coup > FILET_T * .5f) { FA.touche = 1; int i = insDevant(filetPortee()); if (i >= 0) { FA.pris = FA.i[i].esp; FA.i[i].on = 0; } else for (int k = 0; k < MAX_INS; k++) if (FA.i[k].on && insDist(&FA.i[k]) < 2.6f) FA.i[k].peur = 1; }
    if (FA.coup < FILET_T) return 1;
    FA.coup = 0; if (FA.pris >= 0) { faunePrendre(FA.pris, "Attrapé"); compGagner("exploration", 4 + 3 * FAU[FA.pris].rarete); } else infoBreve("Raté ! Approche-toi plus doucement.");
    return 1;
}
static void fauneDessiner3D(void) {
    if (!fauneActive()) return;
    if (!C.interieur) for (int i = 0; i < MAX_INS; i++) { Insecte *s = &FA.i[i]; if (!s->on || insDist(s) > 17 || !boiteVisible(vadd(s->p, v3(-.3f, -.1f, -.3f)), vadd(s->p, v3(.3f, .5f, .3f)))) continue;
        const Faune *f = &FAU[s->esp]; float e = fauneEchelle(s->esp, (f->tmin + f->tmax) / 2) * (s->etat ? 1 : clampf(s->t, .3f, 1)); int pose = f->lieu == LI_ARBRE && !s->etat;
        M4 r = pose ? m4mul(m4rotY(s->angle + PI), m4rotX(-PI / 2)) : m4rotY(s->angle); if (s->peur > .55f && !s->etat) r = m4mul(r, m4rotZ(sinf(TEMPS * 40) * .12f));
        faAjouter(s->esp, m4mul(m4trans(s->p), m4mul(r, m4echelle(v3(e, e, e)))), s->t, !pose && f->lieu != LI_SOL, 0); }
    float av = JOUEUR.e > 0 ? JOUEUR.e : 1;
    if (FA.montre) { int e = FA.montre - 1; float t = MONTRE_T - FA.montreT, s = fauneEchelle(e, FA.taille) * clampf(t * 5, .1f, 1) * 1.1f; V3 p = v3(M.x, M.y + 1.55f * av + .18f + fabsf(sinf(t * 5)) * .05f, M.z);
        faAjouter(e, m4mul(m4trans(p), m4mul(m4rotY(M.camAngle + 1.2f + sinf(t * 2.2f) * .5f), m4echelle(v3(s, s, s)))), TEMPS * 1.6f, 1, 0); }
    faVider(1);
    if (FA.coup > 0) { const Mesh *m = recMesh("outil-filet"); float u = clampf(FA.coup / FILET_T, 0, 1), k = cLisse(u, .2f, .55f), n = 1 + .06f * (outilNiveau("filet") - 1);
        if (m) dessinerM(m, m4mul(m4trans(JOUEUR.main[1]), m4mul(m4rotY(M.angle + (.5f - k) * .9f), m4mul(m4rotX(-.7f + 2.1f * k), m4echelle(v3(av * n, av * n, av * n)))))); }
}
static void fauneDessiner2D(void) {
    float x, y; if (!insActifs() || M.nlignes || FA.coup > 0 || FA.montre) return;
    for (int i = 0; i < MAX_INS; i++) { Insecte *s = &FA.i[i]; if (s->on && !s->etat && s->peur > .55f && insDist(s) < 6 && versEcran(vadd(s->p, v3(0, .45f, 0)), &x, &y)) bulleTexte(x, y, "!", 0xffffff, 0xe0533d); }
    int i = insDevant(filetPortee()); if (i >= 0 && FA.i[i].peur <= .55f && versEcran(vadd(FA.i[i].p, v3(0, .5f, 0)), &x, &y)) bulleTexte(x, y + sinf(TEMPS * 4) * 3 * ECH, "Attraper", 0xfff0b8, 0x5a3a1c);
}
