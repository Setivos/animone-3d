#pragma once
/* La vie du village (idée 8 choisie par steve, 2026-12-23 : « une maison pour chaque villageois, la nuit ils rentrent, le jour ils sortent faire leur activité » ;
   style cosy et chibi). Réglages : contenu/vie3d.json (atelier → Vie du village). Les maisons « chez-<village>-<nom> », les métiers et le quartier de chaque
   village sont écrits par tools/vie3d.py.
   - chaque habitant a une maison, des horaires (lever, coucher, dodo) et des activités tirées au sort selon son métier : rester à sa place, s'asseoir, arroser,
     balayer, bavarder, pêcher, faire ses courses, se promener, lire, s'étirer, passer un moment chez soi ;
   - la nuit il est dans sa maison : on peut entrer lui parler, il dort dans son lit (sa quête, son cadeau restent les siens : Habitant.orig = son village) ;
   - sous la pluie : un parapluie, ou il court s'abriter (sous le kiosque, chez lui, devant une façade) ;
   - le marché (le dimanche) et les fêtes de quartier (un jour de la semaine par village), sur la place du quartier.
   Un village sans la porte d'un habitant (une vieille carte gardée sur le NAS) : il vit dehors, comme avant. Dort pendant les tests sauf VV.force. Hasard : natAlea(). */

enum { VA_POSTE, VA_BANC, VA_JARDINER, VA_BALAYER, VA_DISCUTER, VA_PECHER, VA_COURSES, VA_PROMENADE, VA_LIRE, VA_GYM, VA_MAISON, VA_N,
       VA_ABRI = VA_N, VA_MARCHE, VA_FETE, VA_RENTRER, VA_DORMIR, VA_TABLE, VA_SORTIR };
static const char *VA_CLE[VA_N] = {"poste", "banc", "jardiner", "balayer", "discuter", "pecher", "courses", "promenade", "lire", "gym", "maison"};      /* « activites » de vie3d.json */
enum { VE_RIEN, VE_VA, VE_FAIT, VE_DEDANS };            /* où il en est : rien (comme avant), il marche vers son activité, il la fait, il est à l'intérieur */
#define VV_RESI 240
#define VV_PAS 200
#define VV_ID 97100            /* les habitants ajoutés par le marché et les fêtes : 97100 et plus */
#define VV_ETALS 6
typedef struct { char cle[56], chez[56]; float lever, coucher; int metier, rapide, dedans; float quitte; unsigned aime; } VResi;
typedef struct { int r, etat, act, n, i, banc, avec, parapluie, marque, court, px0, pz0; float fin, but[2], ang, parle; unsigned char ch[VV_PAS][2]; } VHab;
static struct {
    cJSON *j; int actif, force, nr; VResi r[VV_RESI]; char carte[40]; int chez;                   /* chez : on est dans la maison de quelqu'un (son numéro + 1) */
    float poids[VA_N], dmin[VA_N], dmax[VA_N], dodo, vitesse; int parapluies;
    int nbanc; struct { int x, z; float a; } banc[24]; int nfleur; int fleur[80][2]; int nabri; float abri[24][2]; int lit[2], aLit;
    int place, cx, cz;                                                                            /* la place du quartier */
    int netal; struct { int x, z, pnj, avant; char modele[32], objets[600]; } etal[VV_ETALS]; int marche;     /* le marché d'aujourd'hui ; ouvert ? */
    cJSON *fete; int feteOuv, hote, bx, bz, bAvant; float tic; Habitant *marchand;
} VV;
static VHab VHB[MAX_PNJ];

/* ---------------------------------------------------------------- les réglages */
static int jourSemaine(void) {          /* 0 = dimanche, 1 = lundi… (la date du jeu) */
    static const int T[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4}; int m, d, a = anneeJeu(); dateJeu(&m, &d, NULL); if (m < 3) a--;
    return (a + a / 4 - a / 100 + a / 400 + T[(m < 1 ? 1 : m > 12 ? 12 : m) - 1] + d) % 7;
}
static int vvOn(cJSON *o) { cJSON *a = cJSON_GetObjectItem(o, "actif"); return o && !cJSON_IsFalse(a) && !(cJSON_IsNumber(a) && a->valuedouble == 0); }
static cJSON *vvJ(const char *k) { return cJSON_GetObjectItem(VV.j, k); }
static int vvDansListe(cJSON *l, const char *mot) {       /* une liste d'identifiants ; vide : tous */
    int n = 0; cJSON *o; cJSON_ArrayForEach(o, l) if (cJSON_IsString(o) && o->valuestring[0]) { if (!strcmp(o->valuestring, mot)) return 1; n++; } return !n;
}
static float vvAlea(float a, float b) { return a + (b - a) * natAlea(); }
static void vvCharger(void) {
    cJSON_Delete(VV.j); VV.j = lireJSON("vie3d.json"); VV.nr = 0; VV.actif = vvOn(VV.j) && (!AUTOTEST || VV.force); if (!VV.actif) return;
    cJSON *h = vvJ("horaires"), *p = vvJ("pluie"), *o, *q;
    float lever = (float)jnum(h, "lever", 7), coucher = (float)jnum(h, "coucher", 21), dec = (float)jnum(h, "decalage", 50) / 60;
    VV.dodo = (float)jnum(h, "dodo", 22.5); VV.vitesse = clampf((float)jnum(h, "vitesse", 1.6), .4f, 4);
    VV.parapluies = (int)jnum(p, "parapluies", 45);
    for (int k = 0; k < VA_N; k++) { VV.poids[k] = 0; VV.dmin[k] = 10; VV.dmax[k] = 25; }
    cJSON_ArrayForEach(o, vvJ("activites")) for (int k = 0; k < VA_N; k++) if (!strcmp(jstr(o, "id", ""), VA_CLE[k])) { VV.poids[k] = fmaxf(0, (float)jnum(o, "poids", 10)); VV.dmin[k] = fmaxf(1, (float)jnum(o, "min", 10)); VV.dmax[k] = fmaxf(VV.dmin[k], (float)jnum(o, "max", 25)); }
    cJSON_ArrayForEach(o, vvJ("habitants")) { if (VV.nr >= VV_RESI || !o->string) break;
        VResi *r = &VV.r[VV.nr]; char avant[56]; snprintf(avant, sizeof avant, "%s", r->cle);
        if (strcmp(avant, o->string)) { r->dedans = 0; r->quitte = -999; }                      /* (qui était chez lui y reste un moment : on relit le fichier à chaque carte) */
        snprintf(r->cle, sizeof r->cle, "%s", o->string); snprintf(r->chez, sizeof r->chez, "%s", jstr(o, "chez", "")); r->aime = 0; r->rapide = 0;
        float l = lever, c = coucher; const char *m = jstr(o, "metier", "");
        cJSON_ArrayForEach(q, vvJ("metiers")) if (!strcmp(jstr(q, "id", ""), m)) { l = (float)jnum(q, "lever", l); c = (float)jnum(q, "coucher", c); cJSON *a; r->rapide = !strcmp(m, "enfant");
            cJSON_ArrayForEach(a, cJSON_GetObjectItem(q, "aime")) for (int k = 0; k < VA_N; k++) if (cJSON_IsString(a) && !strcmp(a->valuestring, VA_CLE[k])) r->aime |= 1u << k; }
        l = (float)jnum(o, "lever", l); c = (float)jnum(o, "coucher", c); unsigned g = ambHash(r->cle);      /* chacun son petit décalage */
        r->lever = fmodf(l + (hachef((int)(g & 0xffff), 1, 1) - .5f) * dec + 24, 24); r->coucher = fmodf(c + (hachef((int)(g & 0xffff), 2, 2) - .5f) * dec + 24, 24); VV.nr++; }
}
static int vvDebout(const VResi *r) { float h = heureJeu(); return r->lever < r->coucher ? h >= r->lever && h < r->coucher : h >= r->lever || h < r->coucher; }
/* chez lui, il est couché : une fois passée l'heure du dodo (ou 1 h 30 après être rentré, pour qui vit la nuit) */
static int vvAuLit(const VResi *r) { if (vvDebout(r)) return 0; float depuis = fmodf(heureJeu() - r->coucher + 24, 24), d = r->lever < r->coucher ? fmodf(VV.dodo - r->coucher + 24, 24) : 1.5f; return depuis >= (d > 12 ? 0 : d); }
static int vvPleut(void) { return C.meteo[0] && !C.interieur && vvDansListe(cJSON_GetObjectItem(vvJ("pluie"), "meteos"), C.meteo); }
static int vvEntre(cJSON *o) { float h = heureJeu(), a = (float)jnum(o, "de", 0), b = (float)jnum(o, "a", 24); return a <= b ? h >= a && h < b : h >= a || h < b; }
/* « chez-<village>-… » : le village (la carte du monde le montre ; carte_monde.h) */
static const char *vvVillageDe(const char *chez) {
    static char v[56]; cJSON *o, *j = VV.j ? VV.j : (VV.j = lireJSON("vie3d.json"));
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "habitants")) if (o->string && !strcmp(jstr(o, "chez", ""), chez)) { snprintf(v, sizeof v, "%s", o->string); char *c = strchr(v, ':'); if (c) *c = 0; return v; }
    return "";
}

/* ---------------------------------------------------------------- à la lecture de la carte (carteCharger) */
static void vieVillageCarte(const char *id, cJSON *j) {          /* avant de construire : les bancs, les fleurs ; et l'habitant dans sa maison */
    vvCharger(); memset(VHB, 0, sizeof VHB); snprintf(VV.carte, sizeof VV.carte, "%s", id);
    VV.chez = VV.nbanc = VV.nfleur = VV.nabri = VV.aLit = VV.place = VV.netal = VV.marche = VV.feteOuv = 0; VV.fete = NULL; VV.hote = -1; VV.marchand = NULL; if (!VV.actif) return;
    cJSON *o; cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "decor")) {
        const char *t = jstr(o, "type", ""); int x = (int)jnum(o, "x", 0), z = (int)jnum(o, "y", 0);
        if (!strcmp(t, "banc") && VV.nbanc < 24) { VV.banc[VV.nbanc].x = x; VV.banc[VV.nbanc].z = z; VV.banc[VV.nbanc++].a = (float)jnum(o, "angle", 0) * PI / 180; }
        else if ((!strncmp(t, "fleurs-", 7) || !strncmp(t, "pot-de", 6) || !strncmp(t, "touffe", 6) || !strncmp(t, "buisson-f", 9) || !strncmp(t, "bac-pl", 6) || !strncmp(t, "plante", 6)) && VV.nfleur < 80) { VV.fleur[VV.nfleur][0] = x; VV.fleur[VV.nfleur++][1] = z; }
        else if (!strcmp(t, "kiosque-quartier")) for (int k = 0; k < 5 && VV.nabri < 24; k++) { float a = k * 2 * PI / 5; VV.abri[VV.nabri][0] = x + .5f + sinf(a) * .62f; VV.abri[VV.nabri++][1] = z + .5f + cosf(a) * .62f; }
        else if (!strncmp(t, "lit", 3) && !VV.aLit) { VV.aLit = 1; VV.lit[0] = x; VV.lit[1] = z; }
    }
    for (int k = 0; k < VV.nr; k++) if (!strcmp(VV.r[k].chez, id)) {
        char v[56], f[96]; snprintf(v, sizeof v, "%s", VV.r[k].cle); char *c = strchr(v, ':'); if (!c) return; *c = 0; int n = atoi(c + 1);
        snprintf(f, sizeof f, "cartes/%s.json", v); cJSON *vj = lireJSON(f), *h;
        cJSON_ArrayForEach(h, cJSON_GetObjectItem(vj, "habitants")) if ((int)jnum(h, "id", -1) == n && !cJSON_IsTrue(cJSON_GetObjectItem(h, "dresseur"))) {
            cJSON *d = cJSON_Duplicate(h, 1); cJSON_DeleteItemFromObject(d, "action"); cJSON_DeleteItemFromObject(d, "x"); cJSON_DeleteItemFromObject(d, "y");
            int l = (int)jnum(j, "largeur", 8), ht = (int)jnum(j, "hauteur", 6); cJSON_AddNumberToObject(d, "x", l / 2); cJSON_AddNumberToObject(d, "y", ht / 2 - 1); cJSON_AddStringToObject(d, "orig", v);
            cJSON *hs = cJSON_GetObjectItem(j, "habitants"); if (!hs) hs = cJSON_AddArrayToObject(j, "habitants");
            cJSON_AddItemToArray(hs, d); VV.chez = k + 1; break; }
        cJSON_Delete(vj); return; }
}
static int vvLibre(int x, int z) { return x >= 0 && z >= 0 && x < C.L && z < C.H && !C.bloque[z][x] && !solEau(C.sol[z][x]); }
static int vvPorte(const VResi *r, int *x, int *z) { for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, r->chez)) { *x = C.pass[i].x; *z = C.pass[i].y; return 1; } return 0; }
static int vvEstPassage(int x, int z) { for (int i = 0; i < C.npass; i++) if (C.pass[i].x == x && C.pass[i].y == z) return 1; return 0; }
/* un vendeur du marché, l'hôte d'une fête : un habitant de plus (son apparence : atelier → Habitants, par son nom) */
static int vvPnj(int id, float x, float z, const char *nom, const char *role, const char *cheveux, const char *habit) {
    if (C.npnj >= MAX_PNJ) return -1;
    Habitant *h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h); h->sorte = HB_PNJ; h->id = id; snprintf(h->nom, sizeof h->nom, "%s", nom); snprintf(h->role, sizeof h->role, "%s", role);
    h->x = h->x0 = x; h->z = h->z0 = z; h->rx0 = (int)x; h->rz0 = (int)z; h->rz = 1; pnjApparence(h, cheveux, habit); h->lect = lecteurNeuf(); h->cache = 1; h->bloqueAvant = C.bloque[(int)z][(int)x];
    return C.npnj - 1;
}
/* une petite lumière chaude à côté d'un lampion (HB_LUMIERE : eclairage.h) */
static void vvLumiere(int id, float x, float z, const char *c) { int i = vvPnj(id, x, z, "lumiere", "", "#000000", "#000000"); if (i < 0) return; Habitant *h = &C.pnj[i]; persoLiberer(&h->pm); h->sorte = HB_LUMIERE; h->lum = couleurHex(c); h->rayon = 190; h->vacille = 1; }
static void vvMarchePreparer(void) {
    cJSON *m = vvJ("marche"), *s, *o; if (!vvOn(m) || (int)jnum(m, "jour", 0) != jourSemaine() || !vvDansListe(cJSON_GetObjectItem(m, "villages"), C.id)) return;
    int n = cJSON_GetArraySize(cJSON_GetObjectItem(m, "stands")), nb = (int)clampf((float)jnum(m, "nombre", 3), 1, VV_ETALS); if (!n) return;
    char g[64]; int mo, jo; dateJeu(&mo, &jo, NULL); snprintf(g, sizeof g, "%s:%d:%d", C.id, mo, jo); unsigned k0 = ambHash(g);      /* pas les mêmes stands partout, ni chaque semaine */
    static const int DX[VV_ETALS] = {0, -3, 3, -6, 6, 9};
    for (int k = 0, e = 0; e < VV_ETALS && VV.netal < nb && VV.netal < n; e++) { int x = VV.cx + DX[e], z = VV.cz - 1; if (!vvLibre(x, z) || !vvLibre(x, z + 1) || !vvLibre(x, z - 1)) continue;
        s = cJSON_GetArrayItem(cJSON_GetObjectItem(m, "stands"), (int)((k0 + (unsigned)k++) % (unsigned)n));
        int i = vvPnj(VV_ID + VV.netal, x + .5f, z + .06f, jstr(s, "nom", "Marchand"), "vv-marche", jstr(s, "cheveux", "#6b3b1f"), jstr(s, "habit", "#4f7d3c")); if (i < 0) return;
        Habitant *h = &C.pnj[i]; snprintf(h->texte[0], 200, "%s", jstr(s, "texte", "Bonjour !")); h->ntexte = 1; h->bloqueAvant = 0;
        int q = VV.netal++; VV.etal[q].x = x; VV.etal[q].z = z; VV.etal[q].pnj = i; VV.etal[q].objets[0] = 0; char d[40]; snprintf(d, sizeof d, "etal-%.24s", jstr(s, "id", "")); snprintf(VV.etal[q].modele, sizeof VV.etal[q].modele, "%s", decorJSON(d) ? d : "etal-primeur");
        size_t l = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(s, "objets")) if (cJSON_IsString(o) && l + strlen(o->valuestring) + 2 < sizeof VV.etal[q].objets) l += (size_t)snprintf(VV.etal[q].objets + l, sizeof VV.etal[q].objets - l, "%s,", o->valuestring); }
}
static void vvFetePreparer(void) {
    cJSON *f = vvJ("fetes"), *o; if (!vvOn(f)) return; int js = jourSemaine();
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(f, "liste")) if ((int)jnum(o, "jour", -1) == js && vvDansListe(cJSON_GetObjectItem(o, "villages"), C.id)) { VV.fete = o; break; }
    if (!VV.fete) return;
    VV.bx = VV.cx; VV.bz = VV.cz - 1; int i = vvPnj(VV_ID + 20, VV.bx + 1.45f, VV.bz + .5f, jstr(VV.fete, "hote", "Voisine Cannelle"), "vv-fete", "#a8552f", "#f49ac1"); if (i < 0) { VV.fete = NULL; return; }
    VV.hote = i; snprintf(C.pnj[i].texte[0], 200, "%s", jstr(VV.fete, "texte", "Bienvenue à la fête !")); C.pnj[i].ntexte = 1;
    vvLumiere(VV_ID + 21, VV.cx - 2.f, VV.cz + .5f, "#ffc070"); vvLumiere(VV_ID + 22, VV.cx + 3.f, VV.cz + .5f, "#ffb080");
}
static void vvPlacer(int i); static void vvOuvrir(void);
static void vieVillagePlacer(void) {            /* après la lecture : qui a sa maison ici, le marché, la fête ; chacun déjà à son activité */
    if (!VV.actif) return;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_PNJ) continue; char k[64]; snprintf(k, sizeof k, "%s:%d", h->orig[0] ? h->orig : C.id, h->id); int x, z;
        for (int r = 0; r < VV.nr; r++) if (!strcmp(VV.r[r].cle, k) && (VV.chez ? h->orig[0] : vvPorte(&VV.r[r], &x, &z))) { VHB[i].r = r + 1; VHB[i].px0 = VV.chez ? 0 : x; VHB[i].pz0 = VV.chez ? 0 : z;
            VHB[i].parapluie = (int)(hachef(r, 5, 5) * 100) < VV.parapluies; } }
    cJSON *p = cJSON_GetObjectItem(cJSON_GetObjectItem(vvJ("villages"), C.id), "place");
    if (!C.interieur && cJSON_GetArraySize(p) >= 2) { VV.cx = (int)cJSON_GetArrayItem(p, 0)->valuedouble; VV.cz = (int)cJSON_GetArrayItem(p, 1)->valuedouble; VV.place = vvLibre(VV.cx, VV.cz); }
    if (VV.place) { vvMarchePreparer(); vvFetePreparer(); }
    if (!C.interieur) for (int i = 0; i < C.npass && VV.nabri < 24; i++) for (int s = -1; s <= 1; s += 2) if (C.pass[i].x > 0 && C.pass[i].x < C.L - 1 && C.pass[i].y > 0 && C.pass[i].y < C.H - 1 && C.bloque[C.pass[i].y - 1][C.pass[i].x] && vvLibre(C.pass[i].x + s, C.pass[i].y) && VV.nabri < 24) {
        VV.abri[VV.nabri][0] = C.pass[i].x + s + .5f; VV.abri[VV.nabri++][1] = C.pass[i].y + .3f; }      /* contre une façade, sous le bord du toit */
    VV.tic = 0; vvOuvrir();
    for (int i = 0; i < C.npnj; i++) if (VHB[i].r) vvPlacer(i);
    if (VV.place && !M.infoT) { cJSON *m = vvJ("marche"); char b[160] = "";
        if (VV.marche) snprintf(b, sizeof b, "%s", jstr(m, "annonce", "Le marché est ouvert !")); else if (VV.feteOuv) snprintf(b, sizeof b, "%s : ça se passe sur la place !", jstr(VV.fete, "nom", "La fête"));
        else if (VV.fete && heureJeu() < jnum(VV.fete, "de", 18)) snprintf(b, sizeof b, "Aujourd'hui, à %d h : %s !", (int)jnum(VV.fete, "de", 18), jstr(VV.fete, "nom", "la fête"));
        if (b[0]) { infoBreve(b); M.infoT = 4.5f; } }
}

/* ---------------------------------------------------------------- le chemin : la recherche part du but, une case à la fois */
static int vvChemin(const Habitant *h, int bx, int bz, unsigned char ch[][2]) {
    static short vu[CARTE_MAX][CARTE_MAX]; static short f[CARTE_MAX * CARTE_MAX][2]; static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int sx = (int)floorf(h->x), sz = (int)floorf(h->z), a = 0, b = 0; if (bx < 0 || bz < 0 || bx >= C.L || bz >= C.H || sx < 0 || sz < 0 || sx >= C.L || sz >= C.H) return -1;
    if (sx == bx && sz == bz) return 0;
    for (int z = 0; z < C.H; z++) for (int x = 0; x < C.L; x++) vu[z][x] = -1;
    f[b][0] = (short)bx; f[b++][1] = (short)bz; vu[bz][bx] = 0;
    while (a < b && vu[sz][sx] < 0) { int x = f[a][0], z = f[a++][1];
        for (int k = 0; k < 4; k++) { int X = x + D[k][0], Z = z + D[k][1]; if (X < 0 || Z < 0 || X >= C.L || Z >= C.H || vu[Z][X] >= 0) continue;
            if (!(X == sx && Z == sz) && (!vvLibre(X, Z) || vvEstPassage(X, Z))) continue;
            if (fabsf(hauteurNiv(C.niv[Z][X]) - hauteurNiv(C.niv[z][x])) > PAS_MAX) continue;
            vu[Z][X] = (short)(vu[z][x] + 1); f[b][0] = (short)X; f[b++][1] = (short)Z; } }
    if (vu[sz][sx] < 0) return -1;
    int n = 0, x = sx, z = sz; while ((x != bx || z != bz) && n < VV_PAS) { int k0 = (int)(natAlea() * 3.99f), ok = 0;
        for (int q = 0; q < 4 && !ok; q++) { int k = (k0 + q) % 4, X = x + D[k][0], Z = z + D[k][1]; if (X >= 0 && Z >= 0 && X < C.L && Z < C.H && vu[Z][X] >= 0 && vu[Z][X] == vu[z][x] - 1) { x = X; z = Z; ok = 1; } }
        if (!ok) return -1;
        ch[n][0] = (unsigned char)x; ch[n++][1] = (unsigned char)z; }
    return x == bx && z == bz ? n : -1;
}
/* la ligne droite entre deux points est-elle dégagée ? (il coupe les virages au lieu de suivre les cases) */
static int vvDroit(float x0, float z0, float x1, float z1) {
    float dx = x1 - x0, dz = z1 - z0, d = hypotf(dx, dz); int n = (int)(d / .2f) + 1; float px = d > .01f ? -dz / d * .3f : 0, pz = d > .01f ? dx / d * .3f : 0, h0 = hauteurSol(x0, z0);
    for (int i = 1; i <= n; i++) for (int s = -1; s <= 1; s += 2) { float x = x0 + dx * i / n + px * s, z = z0 + dz * i / n + pz * s; if (!vvLibre((int)floorf(x), (int)floorf(z)) || fabsf(hauteurSol(x, z) - h0) > .05f) return 0; }
    return 1;
}

/* ---------------------------------------------------------------- choisir une activité */
static int vvPris(int moi, int x, int z) {      /* quelqu'un y est déjà, ou y va */
    for (int k = 0; k < C.npnj; k++) { const Habitant *o = &C.pnj[k]; if (k == moi || o->cache) continue;
        if ((int)o->x == x && (int)o->z == z) return 1;
        if (VHB[k].etat == VE_VA && (int)VHB[k].but[0] == x && (int)VHB[k].but[1] == z) return 1; }
    return 0;
}
/* y aller : la case à atteindre, la place exacte une fois arrivé, le côté où regarder (-100 : comme il arrive), combien de temps y rester ; 0 si on ne peut pas */
static int vvVers(int i, int act, int x, int z, float bx, float bz, float ang, float duree) {
    VHab *v = &VHB[i]; int n = vvChemin(&C.pnj[i], x, z, v->ch); if (n < 0) return 0;
    if (v->etat == VE_FAIT && v->act == VA_DISCUTER && v->avec >= 0 && v->avec < C.npnj && VHB[v->avec].avec == i) VHB[v->avec].avec = -1;
    v->etat = VE_VA; v->act = act; v->n = n; v->i = 0; v->but[0] = bx; v->but[1] = bz; v->ang = ang; v->fin = duree; v->banc = -1; v->avec = -1; v->court = 0; v->parle = vvAlea(1, 4); return 1;
}
static int vvCote(int i, int x, int z, int *ox, int *oz) {      /* une case libre à côté de celle-ci */
    static const int D[4][2] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}}; int k0 = (int)(natAlea() * 3.99f);
    for (int q = 0; q < 4; q++) { int k = (k0 + q) % 4, X = x + D[k][0], Z = z + D[k][1]; if (vvLibre(X, Z) && !vvEstPassage(X, Z) && !vvPris(i, X, Z) && fabsf(hauteurNiv(C.niv[Z][X]) - hauteurNiv(C.niv[z][x])) <= PAS_MAX + .2f) { *ox = X; *oz = Z; return 1; } }
    return 0;
}
static int vvEssayer(int i, int act) {
    Habitant *h = &C.pnj[i]; VHab *v = &VHB[i]; int x, z; float d = vvAlea(act < VA_N ? VV.dmin[act] : 8, act < VA_N ? VV.dmax[act] : 20);
    switch (act) {
    case VA_POSTE: return vvVers(i, act, (int)h->x0, (int)h->z0, h->x0, h->z0, h->angle0, d);
    case VA_BANC: case VA_LIRE: { if (!VV.nbanc) return act == VA_LIRE && vvVers(i, act, (int)h->x0, (int)h->z0, h->x0, h->z0, h->angle0, d); int k = (int)(natAlea() * (VV.nbanc - .01f)); for (int q = 0; q < C.npnj; q++) if (q != i && VHB[q].r && VHB[q].banc == k && VHB[q].etat != VE_RIEN && (VHB[q].act == VA_BANC || VHB[q].act == VA_LIRE)) return 0;
        float a = VV.banc[k].a, bx = VV.banc[k].x + .5f, bz = VV.banc[k].z + .5f; x = (int)floorf(bx + sinf(a) * .95f); z = (int)floorf(bz + cosf(a) * .95f);
        if (!vvLibre(x, z) || !vvVers(i, act, x, z, bx + sinf(a) * .02f, bz + cosf(a) * .02f, a, d)) return 0; v->banc = k; return 1; }
    case VA_JARDINER: { if (!VV.nfleur) return 0; int k = (int)(natAlea() * (VV.nfleur - .01f)), fx = VV.fleur[k][0], fz = VV.fleur[k][1]; if (hypotf(fx - h->x, fz - h->z) > 22 || !vvCote(i, fx, fz, &x, &z)) return 0;
        return vvVers(i, act, x, z, x + .5f, z + .5f, atan2f((float)(fx - x), (float)(fz - z)), d); }
    case VA_BALAYER: x = VV.chez ? 2 + (int)(natAlea() * 2.9f) : v->px0 + (int)(natAlea() * 2.9f) - 1; z = VV.chez ? 2 : v->pz0 + 1; return vvLibre(x, z) && !vvPris(i, x, z) && vvVers(i, act, x, z, x + .5f, z + .5f, -100, d);
    case VA_DISCUTER: { int k = (int)(natAlea() * (C.npnj - .01f)); Habitant *o = &C.pnj[k]; VHab *w = &VHB[k];
        if (k == i || !w->r || o->cache || w->etat != VE_FAIT || (w->act != VA_POSTE && w->act != VA_BALAYER && w->act != VA_JARDINER && w->act != VA_PROMENADE) || w->avec >= 0 || hypotf(o->x - h->x, o->z - h->z) > 18 || !vvCote(i, (int)o->x, (int)o->z, &x, &z)) return 0;
        float a = atan2f(o->x - x - .5f, o->z - z - .5f); if (!vvVers(i, act, x, z, o->x - sinf(a) * .92f, o->z - cosf(a) * .92f, a, d)) return 0; v->avec = k; return 1; }
    case VA_PECHER: for (int q = 0; q < 40; q++) { x = 1 + (int)(natAlea() * (C.L - 2.01f)); z = 1 + (int)(natAlea() * (C.H - 2.01f)); static const int D[4][2] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}};
            if (!vvLibre(x, z) || vvEstPassage(x, z) || vvPris(i, x, z)) continue;
            for (int k = 0; k < 4; k++) if (solEau(C.sol[z + D[k][1]][x + D[k][0]]) && C.bloque[z + D[k][1]][x + D[k][0]] == 2) return vvVers(i, act, x, z, x + .5f + D[k][0] * .3f, z + .5f + D[k][1] * .3f, atan2f((float)D[k][0], (float)D[k][1]), d); }
        return 0;
    case VA_COURSES: for (int k = 0; k < C.npass; k++) if (!strncmp(C.pass[k].carte, "boutique", 8) || !strcmp(C.pass[k].carte, "chalet-olaf")) return vvVers(i, act, C.pass[k].x, C.pass[k].y, C.pass[k].x + .5f, C.pass[k].y + .5f, PI, d);
        return 0;
    case VA_PROMENADE: for (int q = 0; q < 30; q++) { x = 1 + (int)(natAlea() * (C.L - 2.01f)); z = 1 + (int)(natAlea() * (C.H - 2.01f)); if (vvLibre(x, z) && strchr("=PtxRS", C.sol[z][x]) && !vvEstPassage(x, z) && !vvPris(i, x, z) && !C.herbe[z][x]) return vvVers(i, act, x, z, x + .5f, z + .5f, -100, d); }
        return 0;
    case VA_GYM: if (!VV.place || VV.marche || VV.feteOuv) return 0; x = VV.cx - 2 + (int)(natAlea() * 4.9f); z = VV.cz + 1; return vvLibre(x, z) && !vvPris(i, x, z) && vvVers(i, act, x, z, x + .5f, z + .5f, 0, d);
    case VA_MAISON: case VA_RENTRER: return !VV.chez && vvVers(i, act, v->px0, v->pz0, v->px0 + .5f, v->pz0 + .5f, PI, act == VA_MAISON ? d : 1);
    case VA_MARCHE: { if (!VV.marche || !VV.netal) return 0; int k = (int)(natAlea() * (VV.netal - .01f)); x = VV.etal[k].x + (int)(natAlea() * 2.9f) - 1; z = VV.etal[k].z + 1; if (!vvLibre(x, z) || vvPris(i, x, z)) return 0;
        return vvVers(i, act, x, z, x + .5f, z + .2f, atan2f(VV.etal[k].x - (float)x, -1), d); }
    case VA_FETE: { if (!VV.feteOuv) return 0; int k = 0, n = 0; for (int q = 0; q < C.npnj; q++) if (VHB[q].r) { if (q == i) k = n; n++; }
        float a = 2 * PI * k / (n ? n : 1) + .4f, X = VV.cx + .5f + cosf(a) * 2.3f, Z = VV.cz + .95f + sinf(a) * .95f; x = (int)X; z = (int)Z; if (!vvLibre(x, z)) return 0;
        return vvVers(i, act, x, z, X, Z, atan2f(VV.cx + .5f - X, VV.cz + .9f - Z), vvAlea(20, 40)); }
    case VA_ABRI: { int m = -1; float md = 1e9f; for (int k = 0; k < VV.nabri; k++) { float e = hypotf(VV.abri[k][0] - h->x, VV.abri[k][1] - h->z); int pris = 0; for (int q = 0; q < C.npnj; q++) if (q != i && VHB[q].r && VHB[q].act == VA_ABRI && hypotf(VHB[q].but[0] - VV.abri[k][0], VHB[q].but[1] - VV.abri[k][1]) < .4f) pris = 1; if (e < md && !pris) { md = e; m = k; } }
        float chez = hypotf(v->px0 + .5f - h->x, v->pz0 + .5f - h->z); int ok = 0;
        if (m < 0 || chez < md + 3) ok = vvEssayer(i, VA_MAISON); else ok = vvVers(i, act, (int)VV.abri[m][0], (int)VV.abri[m][1], VV.abri[m][0], VV.abri[m][1], 0, 1e6f) || vvEssayer(i, VA_MAISON);
        v->court = 1; return ok; }
    case VA_TABLE: for (int q = 0; q < 20; q++) { x = (int)(natAlea() * (C.L - .01f)); z = 1 + (int)(natAlea() * (C.H - 1.01f)); if (vvLibre(x, z) && !vvEstPassage(x, z) && z < C.H - 1) return vvVers(i, act, x, z, x + .5f, z + .5f, vvAlea(-1.2f, 1.2f), vvAlea(5, 14)); }
        return 0;
    case VA_DORMIR: return VV.aLit && vvCote(i, VV.lit[0], VV.lit[1], &x, &z) && vvVers(i, act, x, z, VV.lit[0] + .5f, VV.lit[1] + .5f, 0, 1e6f);
    case VA_SORTIR: for (int k = 0; k < C.npass; k++) return vvVers(i, act, C.pass[k].x, C.pass[k].y, C.pass[k].x + .5f, C.pass[k].y + .5f, 0, 1);
        return 0;
    }
    return 0;
}
static void vvMarqueMaj(int i) { VHB[i].marque = VHB[i].etat == VE_DEDANS && !VV.chez && condition(C.pnj[i].si) ? marqueDe(&C.pnj[i]) : 0; }
static void vvRentre(int i, float duree) {        /* la porte se referme derrière lui */
    VHab *v = &VHB[i]; v->etat = VE_DEDANS; v->fin = duree; C.pnj[i].cache = 1; C.pnj[i].marche = 0; H.marque[i] = 0;
    if (v->act != VA_COURSES) { VV.r[v->r - 1].dedans = 1; VV.r[v->r - 1].quitte = TEMPS; }
    vvMarqueMaj(i);
}
static void vvSort(int i, int x, int z) {
    Habitant *h = &C.pnj[i]; VHB[i].etat = VE_FAIT; VHB[i].marque = 0; h->x = x + .5f; h->z = z + .5f; h->angle = VV.chez ? PI : 0; h->marche = 0; h->cache = !condition(h->si); H.marque[i] = h->cache ? 0 : marqueDe(h); VV.r[VHB[i].r - 1].dedans = VV.chez > 0;
}
static void vvChoisir(int i) {
    VHab *v = &VHB[i]; VResi *r = &VV.r[v->r - 1]; v->avec = -1; v->banc = -1;
    if (VV.chez) {
        if (vvAuLit(r)) { if (v->act == VA_DORMIR && v->etat == VE_FAIT) return; if (vvEssayer(i, VA_DORMIR)) return; }
        else if (vvDebout(r) && natAlea() < .25f && vvEssayer(i, VA_SORTIR)) return;
        if (natAlea() < .2f && vvEssayer(i, VA_BALAYER)) return;
        if (natAlea() < .3f && vvEssayer(i, VA_JARDINER)) return;
        if (vvEssayer(i, VA_TABLE)) return;
    } else {
        if (!vvDebout(r) && !(VV.feteOuv && natAlea() < .9f)) { if (vvEssayer(i, VA_RENTRER)) return; }
        else {
            if (vvPleut() && !v->parapluie) { if (vvEssayer(i, VA_ABRI)) return; }
            if (VV.feteOuv && natAlea() < .92f && vvEssayer(i, VA_FETE)) return;
            if (VV.marche && natAlea() < .5f && vvEssayer(i, VA_MARCHE)) return;
            float tot = 0, p[VA_N]; for (int k = 0; k < VA_N; k++) tot += p[k] = VV.poids[k] * (r->aime >> k & 1 ? 3 : 1) * (vvPleut() && (k == VA_BANC || k == VA_JARDINER || k == VA_LIRE || k == VA_GYM) ? 0 : 1) * (k == v->act && k != VA_POSTE ? .3f : 1);
            for (int q = 0; q < 8 && tot > 0; q++) { float t = natAlea() * tot; int k = 0; while (k < VA_N - 1 && (t -= p[k]) >= 0) k++; if (p[k] > 0 && vvEssayer(i, k)) return; }
            if (vvEssayer(i, VA_POSTE)) return;
        }
    }
    v->etat = VE_FAIT; v->act = VA_PROMENADE; v->fin = vvAlea(3, 8); v->but[0] = C.pnj[i].x; v->but[1] = C.pnj[i].z; v->ang = -100;      /* nulle part où aller : il attend un peu */
}
static void vvArriver(int i) {
    VHab *v = &VHB[i]; Habitant *h = &C.pnj[i]; h->marche = 0; v->court = 0;
    if (v->act == VA_MAISON || v->act == VA_RENTRER || v->act == VA_COURSES || v->act == VA_SORTIR) { vvRentre(i, v->fin); if (v->act == VA_SORTIR) VV.r[v->r - 1].dedans = 0; return; }
    v->etat = VE_FAIT; h->x = v->but[0]; h->z = v->but[1]; if (v->ang > -99) h->angle = v->ang;
    if (v->act == VA_DISCUTER) { int k = v->avec; if (k < 0 || VHB[k].etat != VE_FAIT || VHB[k].avec >= 0 || C.pnj[k].cache || hypotf(C.pnj[k].x - h->x, C.pnj[k].z - h->z) > 1.8f) { v->avec = -1; v->fin = 1; v->act = VA_PROMENADE; return; }
        VHB[k].act = VA_DISCUTER; VHB[k].avec = i; VHB[k].fin = v->fin + .5f; VHB[k].parle = 99; v->parle = .6f; }
}
/* à l'arrivée sur la carte : il est déjà à ce qu'il fait (sinon tout le village partirait en même temps) */
static void vvPlacer(int i) {
    VHab *v = &VHB[i]; Habitant *h = &C.pnj[i]; VResi *r = &VV.r[v->r - 1]; v->avec = v->banc = -1; v->etat = VE_FAIT; v->act = VA_N;
    if (VV.chez) {
        if (vvDebout(r) && !(r->dedans && TEMPS - r->quitte < 90)) { v->etat = VE_DEDANS; v->act = VA_SORTIR; v->fin = 2; h->cache = 1; r->dedans = 0; return; }      /* (dans sa maison, « dedans » veut dire : pas là) */
        for (int k = 0; k < 30 && !vvLibre((int)h->x, (int)h->z); k++) { h->x = (int)(natAlea() * (C.L - .01f)) + .5f; h->z = 1.5f + (int)(natAlea() * (C.H - 2.01f)); }
        if (vvAuLit(r) && VV.aLit) { v->act = VA_DORMIR; v->fin = 1e6f; v->but[0] = VV.lit[0] + .5f; v->but[1] = VV.lit[1] + .5f; v->ang = 0; h->x = v->but[0]; h->z = v->but[1]; h->angle = 0; return; }
        vvChoisir(i); return;
    }
    if (r->dedans && TEMPS - r->quitte < 60) { v->act = VA_MAISON; vvRentre(i, vvAlea(5, 20)); return; }
    r->dedans = 0; if (!vvDebout(r) && !VV.feteOuv) { v->act = VA_RENTRER; vvRentre(i, 1); return; }
    vvChoisir(i); if (v->etat != VE_VA) return;
    if (v->n) { h->x = v->ch[v->n - 1][0] + .5f; h->z = v->ch[v->n - 1][1] + .5f; }
    vvArriver(i); if (v->etat == VE_FAIT) v->fin *= vvAlea(.3f, 1);
}

/* ---------------------------------------------------------------- chaque image */
static void vvBulle(int i, const char *cle) {        /* un petit mot, quand le héros est assez près pour l'entendre */
    cJSON *l = cJSON_GetObjectItem(vvJ("phrases"), cle); int n = cJSON_GetArraySize(l); const char *t = n > 0 ? cJSON_GetStringValue(cJSON_GetArrayItem(l, (int)(natAlea() * (n - .01f)))) : NULL; if (!t || M.nlignes || SC.on || hypotf(M.x - C.pnj[i].x, M.z - C.pnj[i].z) > 8 || strcmp(RE.carte, C.id)) return;
    for (int k = 0; k < C.npnj; k++) if (RE.h[k].bulleT > 0 && hypotf(C.pnj[k].x - C.pnj[i].x, C.pnj[k].z - C.pnj[i].z) < 6) return;      /* chacun son tour */
    reactionBulle(i, t);
}
/* les gestes de ce qu'il fait */
static void vvGestes(int i, float dt) {
    VHab *v = &VHB[i]; Habitant *h = &C.pnj[i]; float t = TEMPS + i * 1.7f; int ph = (int)(t / 3.4f); v->parle -= dt;
    switch (v->act) {
    case VA_JARDINER: persoTenir(&h->pm, GST_ARROSE); if (natAlea() < dt * 26 && hypotf(M.x - h->x, M.z - h->z) < 14) { V3 p = h->pm.main[1], av = v3(sinf(h->angle), 0, cosf(h->angle)); particule(0, vadd(p, vadd(vmul(av, .26f), v3(0, .0f, 0))), vadd(vmul(av, .35f + natAlea() * .3f), v3((natAlea() - .5f) * .2f, -.2f, (natAlea() - .5f) * .2f)), .45f, .022f, .012f, v3(.55f, .8f, 1), .85f); } break;
    case VA_BALAYER: persoTenir(&h->pm, GST_BALAYE); break;
    case VA_LIRE: persoTenir(&h->pm, GST_LIT); break;
    case VA_PECHER: persoTenir(&h->pm, GE_PECHER); break;
    case VA_GYM: persoTenir(&h->pm, ph % 3 == 0 ? GST_ETIRE : ph % 3 == 1 ? GE_JOIE : GE_HEROS); break;
    case VA_FETE: { static const int G[] = {GE_DANSER, GE_DANSER, GE_APPLAUDIR, GE_DANSER, GE_RIRE, GE_JOIE}; persoTenir(&h->pm, G[((int)(t / 5) + i) % 6]); if (v->parle < 0) { v->parle = vvAlea(7, 16); vvBulle(i, "fete"); } break; }
    case VA_MARCHE: if (ph % 3 == 0) persoTenir(&h->pm, GST_QUESTION); if (v->parle < 0) { v->parle = vvAlea(6, 14); vvBulle(i, "marche"); } break;
    case VA_ABRI: persoTenir(&h->pm, ph % 4 == 0 ? GE_PENSER : GE_BRAS_CROISES); if (v->parle < 0) { v->parle = vvAlea(9, 20); vvBulle(i, "pluie"); } break;
    case VA_DISCUTER: if (v->avec < 0) break; if (v->parle < 0 && v->parle > -50) { v->parle = 99; VHB[v->avec].parle = vvAlea(2.4f, 4.2f); persoGeste(&h->pm, natAlea() < .2f ? GE_RIRE : natAlea() < .5f ? GST_PARLE : GST_PARLE2, 2.4f); h->pm.parle = 1.8f; vvBulle(i, "bavardage"); }
        else if (!h->pm.geste && ph % 2) persoGeste(&h->pm, GST_OUI, .9f);
        break;
    case VA_DORMIR: h->pm.expr = EX_DORT; break;
    default: break;
    }
}
static void vvGesteFin(int i) { if (C.pnj[i].pm.geste && GESTES[C.pnj[i].pm.geste].duree <= 0) C.pnj[i].pm.geste = 0; if (VHB[i].act == VA_DORMIR) C.pnj[i].pm.expr = 0; }
/* appelé pour chaque habitant (habitantsMaj, histoire.h) : 1 = il s'en occupe, 0 = comme avant (à sa place, ses mouvements de la carte) */
static int vvMaj(int i, Habitant *h, float dt) {
    if (!VV.actif || !VHB[i].r || strcmp(VV.carte, C.id)) return 0;
    VHab *v = &VHB[i]; VResi *r = &VV.r[v->r - 1];
    if (v->etat == VE_DEDANS) {
        if (M.nlignes || (v->fin -= dt) > 0) return 1;
        v->fin = 1.5f; int x, z;
        if (VV.chez) { if (vvDebout(r)) return 1; x = C.npass ? C.pass[0].x : 3; z = C.npass ? C.pass[0].y - 1 : 3; }       /* il rentre à la maison, le soir */
        else if (v->act == VA_COURSES) { for (x = z = 0; z < C.npass; z++) if (!strncmp(C.pass[z].carte, "boutique", 8) || !strcmp(C.pass[z].carte, "chalet-olaf")) break; if (z >= C.npass) return 1; x = C.pass[z].x; z = C.pass[z].y; }
        else { if ((!vvDebout(r) && !VV.feteOuv) || (vvPleut() && !v->parapluie)) return 1; x = v->px0; z = v->pz0; }
        if (hypotf(M.x - x - .5f, M.z - z - .5f) < .8f) return 1;       /* quelqu'un est devant la porte */
        vvSort(i, x, z); vvChoisir(i); return 1;
    }
    if (h->cache) return 1;
    if (M.nlignes || SC.on) { h->marche = 0; return 1; }
    int seul = v->act == VA_FETE || v->act == VA_MARCHE;
    if (!VV.chez && v->act != VA_ABRI && v->act != VA_MAISON && v->act != VA_RENTRER && v->act != VA_COURSES && vvPleut() && !v->parapluie) { vvGesteFin(i); if (natAlea() < .7f) { h->emoteT = 1.1f; snprintf(h->emote, sizeof h->emote, "!"); } vvEssayer(i, VA_ABRI); }      /* il se met à pleuvoir : vite ! */
    else if (!VV.chez && v->act != VA_RENTRER && !vvDebout(r) && !(VV.feteOuv && seul)) { vvGesteFin(i); vvEssayer(i, VA_RENTRER); }                                  /* il est l'heure de rentrer */
    else if (VV.chez && v->act != VA_DORMIR && vvAuLit(r) && v->etat == VE_FAIT) { vvEssayer(i, VA_DORMIR); }
    if (v->etat == VE_VA) {
        if ((hypotf(M.x - h->x, M.z - h->z) < 1.15f && !v->court) || reactionOccupe(h)) { h->marche = 0; return 1; }      /* on est tout près : il s'arrête un instant */
        float bx, bz; int der = v->i >= v->n;
        if (der) { bx = v->but[0]; bz = v->but[1]; } else { int k = v->i; while (k + 1 < v->n && k < v->i + 5 && vvDroit(h->x, h->z, v->ch[k + 1][0] + .5f, v->ch[k + 1][1] + .5f)) k++; v->i = k; bx = v->ch[k][0] + .5f; bz = v->ch[k][1] + .5f; }
        float dx = bx - h->x, dz = bz - h->z, d = hypotf(dx, dz), vit = VV.vitesse * (r->rapide ? 1.3f : 1) * (v->court ? 2.1f : 1), pas = vit * dt;
        if (d <= pas + .02f) { h->x = bx; h->z = bz; if (der) vvArriver(i); else v->i++; return 1; }
        h->x += dx / d * pas; h->z += dz / d * pas; h->marche += dt * (v->court ? 15 : 9 * vit / 1.6f); h->angle = angleVers(h->angle, atan2f(dx, dz), clampf(dt * 9, 0, 1));
        return 1;
    }
    /* il fait ce qu'il a choisi */
    if ((v->fin -= dt) <= 0 || (v->act == VA_ABRI && !vvPleut()) || (v->act == VA_FETE && !VV.feteOuv) || (v->act == VA_MARCHE && !VV.marche) || (v->act == VA_DORMIR && !vvAuLit(r))) {
        vvGesteFin(i); if (v->act == VA_DORMIR) { int x, z; if (vvCote(i, VV.lit[0], VV.lit[1], &x, &z)) { h->x = x + .5f; h->z = z + .5f; } v->act = VA_TABLE; }
        vvChoisir(i); return 1; }
    if (v->act == VA_POSTE) return 0;
    if (reactionOccupe(h)) return 1;
    if (v->act == VA_DISCUTER && v->avec >= 0) { Habitant *o = &C.pnj[v->avec]; if (o->cache || VHB[v->avec].etat != VE_FAIT) { v->avec = -1; v->fin = 0; return 1; } h->angle = angleVers(h->angle, atan2f(o->x - h->x, o->z - h->z), clampf(dt * 6, 0, 1)); }
    else if (v->ang > -99) h->angle = angleVers(h->angle, v->ang, clampf(dt * 6, 0, 1));
    vvGestes(i, dt); return 1;
}
/* ouvrir et fermer le marché et la fête, selon l'heure */
static void vvOuvrir(void) {
    int m = VV.netal && vvEntre(vvJ("marche")), f = VV.fete && vvEntre(VV.fete);
    if (m != VV.marche) { VV.marche = m; for (int k = 0; k < VV.netal; k++) { C.pnj[VV.etal[k].pnj].cache = !m; if (m) { VV.etal[k].avant = C.bloque[VV.etal[k].z][VV.etal[k].x]; C.bloque[VV.etal[k].z][VV.etal[k].x] = 1; } else C.bloque[VV.etal[k].z][VV.etal[k].x] = (unsigned char)VV.etal[k].avant; } }
    if (f != VV.feteOuv) { VV.feteOuv = f; if (VV.hote >= 0) C.pnj[VV.hote].cache = !f; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].id == VV_ID + 21 || C.pnj[i].id == VV_ID + 22) C.pnj[i].cache = !f;
        if (f) { VV.bAvant = C.bloque[VV.bz][VV.bx]; C.bloque[VV.bz][VV.bx] = 1; } else C.bloque[VV.bz][VV.bx] = (unsigned char)VV.bAvant; }
}
static void vieVillageMaj(float dt) { if (VV.actif && !strcmp(VV.carte, C.id) && (VV.tic -= dt) <= 0) { VV.tic = 1; vvOuvrir(); } }
/* histoireCarte (histoire.h) recalcule qui est là : ceux qui sont chez eux, les vendeurs quand le marché est fermé */
/* quetes3d.h : où trouver cet habitant de ce village ? 1 il est là, dans sa maison où l'on vient d'entrer ; 2 il est rentré : sa porte ; 0 rien de spécial */
static int vvOuEst(const char *qui, const char *carte, float *x, float *z) {
    if (!VV.actif) return 0;
    for (int i = 0; i < C.npnj; i++) { const Habitant *h = &C.pnj[i]; if (!VHB[i].r || strcmp(h->nom, qui) || strcmp(h->orig[0] ? h->orig : C.id, carte)) continue;
        if (VV.chez) { if (h->cache) continue; *x = h->x; *z = h->z; return 1; }
        if (VHB[i].etat == VE_DEDANS && condition(h->si)) { *x = VHB[i].px0 + .5f; *z = VHB[i].pz0 + .5f; return 2; } }
    return 0;
}
static int vvCache(int i) {
    if (!VV.actif || strcmp(VV.carte, C.id)) return 0;
    if (VHB[i].r) { vvMarqueMaj(i); return VHB[i].etat == VE_DEDANS; }
    int id = C.pnj[i].id; return id >= VV_ID && id < VV_ID + 20 ? !VV.marche : id >= VV_ID + 20 && id < VV_ID + 30 ? !VV.feteOuv : 0;
}
static int vvOccupe(int i) { return VV.actif && VHB[i].r && !(VHB[i].etat == VE_FAIT && (VHB[i].act == VA_POSTE || VHB[i].act == VA_PROMENADE || VHB[i].act == VA_TABLE)); }      /* gestes.h : pas de petit geste d'attente */

/* ---------------------------------------------------------------- parler */
static void vvMarcheOuvrir(void) {
    if (!VV.marchand) return; Habitant *h = VV.marchand; btqFermer(); int q = -1; for (int k = 0; k < VV.netal; k++) if (&C.pnj[VV.etal[k].pnj] == h) q = k;
    if (q < 0) return;
    btqRemplir(h, VV.etal[q].objets, 0); int r = (int)clampf((float)jnum(vvJ("marche"), "remise", 10) + calRemise(), 0, 90);
    for (int k = 0; k < h->nvend; k++) { BTQ.prix[k] = BTQ.prix[k] * (100 - r) / 100; if (BTQ.prix[k] < 1) BTQ.prix[k] = 1; }
    if (h->nvend) { MN.marchand = h; pageOuvrir(PG_BOUTIQUE); }
}
static int vvParler(Habitant *h) {          /* 1 : c'est fait ; 0 : ses répliques habituelles */
    int i = (int)(h - C.pnj); char b[260]; if (!VV.actif) return 0;
    if (!strcmp(h->role, "vv-marche")) { snprintf(b, sizeof b, "%s : %s", h->nom, h->texte[0]); dire(b); VV.marchand = h; M.apresLignes = vvMarcheOuvrir; return 1; }
    if (!strcmp(h->role, "vv-fete")) {
        snprintf(b, sizeof b, "%s : %s", h->nom, h->texte[0]); dire(b); int m, j; dateJeu(&m, &j, NULL); char k[80], pre[40], id[40]; snprintf(pre, sizeof pre, "vvfete:%.24s:", jstr(VV.fete, "id", "")); snprintf(k, sizeof k, "%s%d-%d-%d", pre, anneeJeu(), m, j);
        if (aDrap(k)) { snprintf(b, sizeof b, "%s : Amuse-toi bien !", h->nom); dire(b); return 1; }
        const char *c = jstr(VV.fete, "cadeau", ""); if (!c[0]) return 1;
        for (int q = P.ndrap - 1; q >= 0; q--) if (!strncmp(P.drap[q], pre, strlen(pre))) oterDrap(P.drap[q]);      /* le cadeau de la semaine d'avant s'oublie */
        poserDrap(k); int n = lireDon(c, id, sizeof id); donner(id, n > 0 ? n : 1); return 1; }
    if (VHB[i].r && VHB[i].act == VA_DORMIR && VHB[i].etat == VE_FAIT) {      /* on le réveille : il se lève, un peu perdu */
        int x, z; if (vvCote(i, VV.lit[0], VV.lit[1], &x, &z)) { h->x = x + .5f; h->z = z + .5f; h->angle = atan2f(M.x - h->x, M.z - h->z); }
        h->pm.expr = 0; VHB[i].act = VA_TABLE; VHB[i].fin = 14; VHB[i].but[0] = h->x; VHB[i].but[1] = h->z; VHB[i].ang = -100; persoGeste(&h->pm, GST_ETIRE, 1.4f); infoBreve("Tu réveilles quelqu'un... Chut !"); }
    return 0;
}

/* ---------------------------------------------------------------- le dessin */
static void vvObjet(const char *nom, M4 m, V3 c) { const Mesh *q = recMesh(nom); if (q) dessiner(q, m, c.x, c.y, c.z, 1); }
static V3 vvTeinte(int i) { static const unsigned T[] = {0xff8f9f, 0xffd45e, 0x8fd0a8, 0x8fc8ee, 0xb89ae0, 0xffb07a}; unsigned c = T[(unsigned)(VHB[i].r * 7 + i) % 6]; return v3((c >> 16) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f); }
/* un habitant (dessinerCarte, carte.h) : assis, couché, et ce qu'il tient ; 0 = le dessin habituel */
static int vvDessiner(int i, V3 p) {
    if (!VV.actif || !VHB[i].r || strcmp(VV.carte, C.id)) return 0;
    VHab *v = &VHB[i]; Habitant *h = &C.pnj[i]; PersoM *m = &h->pm; if (!m->c.vbo) return 0; V3 un = v3(1, 1, 1);
    if (v->etat == VE_FAIT && v->act == VA_DORMIR) {
        float e = m->e, k = .74f; m->e = (e > 0 ? e : 1) * k; PERSO_COUCHE = 1; dessinerPersoM(m, v3(p.x, p.y + .40f, p.z + .47f), 0, 0, TEMPS * .6f + i); PERSO_COUCHE = 0; m->e = e;
        vvObjet("couette", m4trans(p), un); if (m->pres) { int g = m->geste; float w = m->gw, t = m->gesteT; m->geste = GE_DORMIR; m->gw = 1; m->gesteT = TEMPS; gesteEnvol(m); m->geste = g; m->gw = w; m->gesteT = t; } return 1; }
    int assis = v->etat == VE_FAIT && (v->act == VA_BANC || (v->act == VA_LIRE && v->banc >= 0)), pluie = vvPleut() && v->parapluie && !assis;
    if (pluie) persoTenir(m, GST_PARAPLUIE); else if (v->etat == VE_VA && v->act == VA_MARCHE) persoTenir(m, GST_PANIER);
    PERSO_ASSIS = assis; dessinerPersoM(m, p, h->angle, h->marche, TEMPS + i); PERSO_ASSIS = 0;
    if (!m->pres && !pluie) return 1;
    M4 main = m4mul(m4trans(m->main[1]), m4rotY(h->angle)); int fait = v->etat == VE_FAIT;
    if (pluie) vvObjet("parapluie", m4mul(main, m4mul(m4rotZ(.1f), m4echelle(v3(.95f, .95f, .95f)))), vvTeinte(i));
    else if (fait && v->act == VA_BALAYER) vvObjet("balai", m4mul(main, m4mul(m4rotX(-.42f), m4rotZ(.3f))), un);
    else if (v->act == VA_JARDINER) vvObjet("arrosoir-habitant", m4mul(main, m4rotX(fait ? .55f : 0)), un);
    else if (fait && v->act == VA_LIRE) { V3 c = vmul(vadd(m->main[0], m->main[1]), .5f); vvObjet("livre-ouvert", m4mul(m4trans(vadd(c, v3(0, .04f, 0))), m4mul(m4rotY(h->angle), m4rotX(.6f))), un); }
    else if (v->act == VA_MARCHE || (v->act == VA_COURSES && v->etat == VE_VA)) vvObjet("panier-courses", main, un);
    else if (fait && v->act == VA_PECHER) peCanne(m, h->angle);
    return 1;
}
static void vieVillageDessiner3D(void) {        /* les étals, la fête */
    if (!VV.actif || strcmp(VV.carte, C.id) || !VV.place) return; V3 un = v3(1, 1, 1);
#define VV_VU(q) boiteVisible(vadd(q, v3(-2.2f, 0, -2.2f)), vadd(q, v3(2.2f, 2.9f, 2.2f)))
    if (VV.marche) for (int k = 0; k < VV.netal; k++) { V3 q = v3(VV.etal[k].x + .5f, hauteurSol(VV.etal[k].x + .5f, VV.etal[k].z + .5f), VV.etal[k].z + .5f); if (VV_VU(q)) vvObjet(VV.etal[k].modele, m4trans(q), un); }
    if (VV.feteOuv) { float y = hauteurSol(VV.cx + .5f, VV.cz + .5f), x0 = VV.cx + .5f, z0 = VV.cz - 1.9f; V3 q = v3(VV.bx + .5f, y, VV.bz + .5f); if (VV_VU(q)) vvObjet("buffet-fete", m4trans(q), un);
        for (int s = 0; s < 6; s++) { V3 a = v3(x0 + (s % 3 - 1) * 4, y, z0 + (s / 3) * 4); if (VV_VU(a)) vvObjet("poteau-lampion", m4trans(a), un); }
        for (int s = 0; s < 4; s++) { V3 a = v3(x0 + (s % 2 ? 2 : -2), y, z0 + (s / 2) * 4); if (VV_VU(a)) vvObjet("guirlande-lampions", m4trans(a), un); }
        for (int s = -1; s <= 1; s++) { V3 a = v3(x0 + s * 4, y, z0 + 2); if (VV_VU(a)) vvObjet("guirlande-lampions", m4mul(m4trans(a), m4rotY(PI / 2)), un); } }
#undef VV_VU
}
static void vieVillageDessiner2D(void) {        /* « Chez … » au-dessus d'une porte quand on passe devant ; sa quête, s'il est à l'intérieur */
    if (!VV.actif || strcmp(VV.carte, C.id) || VV.chez || M.nlignes || MN.page) return;
    int m = -1; float md = 2.6f, x, y;
    for (int i = 0; i < C.npnj; i++) { VHab *v = &VHB[i]; if (!v->r || !condition(C.pnj[i].si)) continue; float d = hypotf(v->px0 + .5f - M.x, v->pz0 + .5f - M.z);
        if (v->marque && v->act != VA_COURSES && d < 16 && d > 2.6f && versEcran(v3(v->px0 + .5f, hauteurSol(v->px0 + .5f, v->pz0 + .5f) + 1.6f, v->pz0 + .2f), &x, &y)) bulleTexte(x, y, v->marque == 2 ? "?" : "!", 0xffe27a, 0x5a3a1c);
        if (d < md) { md = d; m = i; } }
    if (m < 0 || !versEcran(v3(VHB[m].px0 + .5f, hauteurSol(VHB[m].px0 + .5f, VHB[m].pz0 + .5f) + 1.6f, VHB[m].pz0 + .2f), &x, &y)) return;
    y = fmaxf(y, 90 * ECH); char b[80]; VResi *r = &VV.r[VHB[m].r - 1]; int la = VHB[m].etat == VE_DEDANS && VHB[m].act != VA_COURSES;
    snprintf(b, sizeof b, "Chez %s%s", C.pnj[m].nom, !la ? "" : vvAuLit(r) ? "  zzz..." : VHB[m].marque == 2 ? "  ?" : VHB[m].marque ? "  !" : ""); bulleTexte(x, y, b, 0xfff3dc, 0x5a3a1c);
}
