/* apparence.h — l'apparence du héros (demande de steve, 2026-12-14 ; comme « Mon apparence » et la garde-robe d'Animone 2D) :
   coiffure, barbe (barbes et moustaches, demande de steve 2026-12-21), haut, bas, chaussures, chapeau et accessoire, et une couleur pour chacun (et la peau).
   - contenu/apparence3d.json (page d'admin du NAS → Personnages 3D) : les couleurs proposées, les pièces en formes simples
     (comme meubles3d.json : boite, sphere, cylindre, cone ; « jambe » = sur chaque jambe ; couleur « teinte » = la couleur choisie) ;
   - le héros : un corps de base (tête, yeux, mains, torse et bras de la couleur du haut, jambes couleur peau) + les pièces choisies ;
     un maillage qui suit 15 os (persoPose), refait quand l'apparence change (joueurMaillage) ;
   - en ligne : l'apparence part avec la présence (« look », lookTexte) ; les autres joueurs sont dessinés avec la leur (apMaillageDe) ;
   - les pièces fermées (« verrou ») s'ouvrent par le drapeau « tenue:<id> » : une médaille (succes.json → « tenue », par son nom),
     la machine à coudre (recettes.json → « tenue ») ou l'achat dans la garde-robe (« prix »). La page : garde_robe.h ;
   - les tenues de saison (« saisons », et « saison » d'une pièce : en vente seulement entre ses dates) : la page des boutiques, tenues.h.
   Inclus après carte.h. */
#pragma once

static const char *AP_CLE[AP_N] = {"peau", "visage", "yeux", "nez", "joues", "cheveux", "barbe", "haut", "bas", "chaussures", "chapeau", "accessoire"};
static const char *AP_NOM[AP_N] = {"Peau", "Visage", "Yeux", "Nez", "Joues", "Coiffure", "Barbe", "Haut", "Bas", "Chaussures", "Chapeau", "Accessoire"};
#define AP_MAXP 300
#define AP_MAXC 24
typedef struct { char id[24], nom[40], aussi[40], succes[28]; int partie, prix, verrou, saison; unsigned conseil; float couvre; cJSON *formes; } Piece;      /* saison : son indice (-1 : toute l'année) ; conseil : la couleur à l'essayage */
#define SAISON_MAX 16
typedef struct { char id[24], nom[40], du[8], au[8], etat[12], texte[160]; int remise; } Saison;
static Saison SAISON[SAISON_MAX]; static int NSAISON;
static Piece APP[AP_MAXP]; static int APN = -1;
static unsigned APC[AP_N][AP_MAXC]; static int APNC[AP_N];
static char AP_DEPART[AP_N][24];
static cJSON *AP_J;
static cJSON *AP_CORPS;            /* le corps de base (la pièce de partie « corps ») : torse, bras, mains, cou, jambe nue */
static int AP_AVEC_VISAGE;         /* des pièces « visage » existent (sinon la tête, les yeux et les joues d'avant) */

static int apAucunPossible(int k) { return k == AP_CHAPEAU || k == AP_ACCESSOIRE || k == AP_BAS || k == AP_NEZ || k == AP_JOUES || k == AP_BARBE; }
#define AP_TAILLE_MIN 55      /* la taille d'un personnage, en % (55 : un petit enfant, 130 : un géant) */
#define AP_TAILLE_MAX 130
static float lookEchelle(const Look *l) { return l->taille >= AP_TAILLE_MIN && l->taille <= AP_TAILLE_MAX ? l->taille / 100.f : 1; }
static int lookTaillePct(const Look *l) { return (int)(lookEchelle(l) * 100 + .5f); }
static int apPartie(const char *cle) { for (int k = 0; k < AP_N; k++) if (!strcmp(cle, AP_CLE[k])) return k; return -1; }
static unsigned apHex(const char *h) { V3 c = couleurHex(h); return 0x1000000u | ((unsigned)(c.x * 255 + .5f) << 16) | ((unsigned)(c.y * 255 + .5f) << 8) | (unsigned)(c.z * 255 + .5f); }
static V3 apV3(unsigned c) { return v3(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f); }
static void apCharger(void) {
    if (APN >= 0) return;
    APN = 0; AP_J = lireJSON("apparence3d.json"); AP_CORPS = NULL; AP_AVEC_VISAGE = 0;
    cJSON *it, *cl = cJSON_GetObjectItem(AP_J, "couleurs");
    for (int k = 0; k < AP_N; k++) { APNC[k] = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(cl, AP_CLE[k])) if (cJSON_IsString(it) && APNC[k] < AP_MAXC) APC[k][APNC[k]++] = apHex(it->valuestring);
        if (!APNC[k]) APC[k][APNC[k]++] = apHex(k == AP_PEAU ? "#f2c9a0" : "#888888"); }
    cJSON *dep = cJSON_GetObjectItem(AP_J, "depart");
    for (int k = 0; k < AP_N; k++) snprintf(AP_DEPART[k], sizeof AP_DEPART[k], "%s", jstr(dep, AP_CLE[k], ""));
    NSAISON = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(AP_J, "saisons")) if (NSAISON < SAISON_MAX && it->string && cJSON_IsObject(it)) {
        Saison *s = &SAISON[NSAISON++]; memset(s, 0, sizeof *s); snprintf(s->id, sizeof s->id, "%s", it->string); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        snprintf(s->du, sizeof s->du, "%.5s", jstr(it, "du", "01-01")); snprintf(s->au, sizeof s->au, "%.5s", jstr(it, "au", "12-31")); snprintf(s->etat, sizeof s->etat, "%s", jstr(it, "etat", "auto"));
        snprintf(s->texte, sizeof s->texte, "%s", jstr(it, "texte", "")); s->remise = (int)clampf((float)jnum(it, "remise", 0), 0, 90);
    }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(AP_J, "pieces")) if (APN < AP_MAXP) {
        if (!strcmp(jstr(it, "partie", ""), "corps")) { if (!AP_CORPS) AP_CORPS = cJSON_GetObjectItem(it, "formes"); continue; }
        int k = apPartie(jstr(it, "partie", "")); if (k <= AP_PEAU) continue;
        if (k == AP_VISAGE) AP_AVEC_VISAGE = 1;
        Piece *p = &APP[APN++]; memset(p, 0, sizeof *p); p->partie = k;
        snprintf(p->id, sizeof p->id, "%s", jstr(it, "id", "")); snprintf(p->nom, sizeof p->nom, "%s", jstr(it, "nom", p->id));
        snprintf(p->aussi, sizeof p->aussi, "%s", jstr(it, "aussi", "")); snprintf(p->succes, sizeof p->succes, "%s", jstr(it, "succes", ""));
        p->prix = (int)jnum(it, "prix", 0); p->couvre = (float)jnum(it, "couvre", 0); p->verrou = cJSON_IsTrue(cJSON_GetObjectItem(it, "verrou")); p->formes = cJSON_GetObjectItem(it, "formes");
        const char *sa = jstr(it, "saison", ""), *co = jstr(it, "conseil", ""); p->saison = -1; for (int s = 0; s < NSAISON; s++) if (sa[0] && !strcmp(SAISON[s].id, sa)) p->saison = s;
        if (co[0] == '#') p->conseil = apHex(co);
    }
    /* la pièce de départ doit exister et être ouverte : sinon la première ouverte de sa partie */
    for (int k = AP_PEAU + 1; k < AP_N; k++) {
        int ok = !AP_DEPART[k][0] && apAucunPossible(k) && k != AP_BAS;
        for (int i = 0; i < APN && !ok; i++) if (APP[i].partie == k && !APP[i].verrou && !strcmp(APP[i].id, AP_DEPART[k])) ok = 1;
        for (int i = 0; i < APN && !ok; i++) if (APP[i].partie == k && !APP[i].verrou) { snprintf(AP_DEPART[k], sizeof AP_DEPART[k], "%s", APP[i].id); ok = 1; }
    }
}
/* les modèles prêts à porter (« modeles » : filles et garçons, demande de steve 2026-12-22) : une apparence complète, écrite comme lookTexte */
static int apModeles(void) { apCharger(); return cJSON_GetArraySize(cJSON_GetObjectItem(AP_J, "modeles")); }
static const char *apModele(int i, const char *cle) { return jstr(cJSON_GetArrayItem(cJSON_GetObjectItem(AP_J, "modeles"), i), cle, ""); }
static int apIdx(const char *id) { apCharger(); if (!id || !id[0]) return -1; for (int i = 0; i < APN; i++) if (!strcmp(APP[i].id, id)) return i; return -1; }
/* les choix d'une partie, dans l'ordre : -1 = aucun (chapeau, accessoire, bas), puis ses pièces */
static int apChoix(int k, int *l) { apCharger(); int n = 0; if (apAucunPossible(k)) l[n++] = -1; for (int i = 0; i < APN; i++) if (APP[i].partie == k) l[n++] = i; return n; }
/* ouverte : sans verrou, ou gagnée / achetée (« tenue:<id> »), ou sa médaille obtenue (« succes:<id> », comme les verrous d'Animone 2D) */
static int apLibre(int i) {
    if (i < 0 || !APP[i].verrou) return 1;
    char d[48]; snprintf(d, sizeof d, "tenue:%s", APP[i].id); if (aDrap(d)) return 1;
    if (APP[i].succes[0]) { snprintf(d, sizeof d, "succes:%s", APP[i].succes); if (aDrap(d)) return 1; }
    return 0;
}

/* une saison ouverte aujourd'hui ? (« etat » : auto = ses dates, même à cheval sur deux années ; ouverte ; fermee) */
static int apSaisonOuverte(int s) {
    if (s < 0 || s >= NSAISON || !strcmp(SAISON[s].etat, "fermee")) return 0;
    if (!strcmp(SAISON[s].etat, "ouverte")) return 1;
    char p[24]; snprintf(p, sizeof p, "%s..%s", SAISON[s].du, SAISON[s].au); return dateDans(p);
}
/* en vente aujourd'hui : un prix, et sa saison ouverte (sans saison : toute l'année) */
static int apEnVente(int i) { return i >= 0 && APP[i].prix > 0 && (APP[i].saison < 0 || apSaisonOuverte(APP[i].saison)); }
/* « En vente du 1er décembre au 6 janvier. » (rien pour une saison ouverte ou fermée à la main) */
static void apSaisonDates(int s, char *b, size_t n) {
    static const char *MOIS[12] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre", "novembre", "décembre"};
    int m1, j1, m2, j2; b[0] = 0; if (s < 0 || strcmp(SAISON[s].etat, "auto") || sscanf(SAISON[s].du, "%d-%d", &m1, &j1) != 2 || sscanf(SAISON[s].au, "%d-%d", &m2, &j2) != 2) return;
    if (m1 < 1 || m1 > 12 || m2 < 1 || m2 > 12) return;
    snprintf(b, n, "En vente du %d%s %s au %d%s %s.", j1, j1 == 1 ? "er" : "", MOIS[m1 - 1], j2, j2 == 1 ? "er" : "", MOIS[m2 - 1]);
}

/* « chapeau:Couronne », « bas:Bottes », « haut:Kimono » (les tenues des médailles et de la couture, noms d'Animone 2D) -> la pièce */
static int apTenueTrouver(const char *spec) {
    apCharger(); if (!spec || !spec[0]) return -1;
    char t[64]; snprintf(t, sizeof t, "%s", spec); char *nom = strchr(t, ':'); int k = -1;
    if (nom) { *nom++ = 0; k = apPartie(t); } else nom = t;
    for (int passe = 0; passe < 2; passe++)                    /* d'abord dans sa partie, puis partout (les bottes sont des chaussures en 3D) */
        for (int i = 0; i < APN; i++) if ((passe || APP[i].partie == k) && (!strcmp(APP[i].nom, nom) || !strcmp(APP[i].id, nom) || (APP[i].aussi[0] && !strcmp(APP[i].aussi, nom)))) return i;
    return -1;
}
static int apTenueDonner(const char *spec) {
    int i = apTenueTrouver(spec); if (i < 0) return -1;
    char d[48]; snprintf(d, sizeof d, "tenue:%s", APP[i].id); if (!aDrap(d)) poserDrap(d);
    return i;
}

/* ---------------------------------------------------------------- l'apparence (P.look) : pièce vide = celle de départ, « - » = aucune */
static int lookPiece(const Look *l, int k) {
    apCharger(); if (k == AP_PEAU) return -1;
    if (!strcmp(l->piece[k], "-")) return apAucunPossible(k) ? -1 : apIdx(AP_DEPART[k]);
    int i = apIdx(l->piece[k][0] ? l->piece[k] : AP_DEPART[k]);
    if (i >= 0 && APP[i].partie != k) i = -1;
    if (i < 0 && !apAucunPossible(k)) i = apIdx(AP_DEPART[k]);
    return i;
}
static unsigned lookCoul(const Look *l, int k) {
    apCharger();
    if (l->coul[k] & 0x1000000u) return l->coul[k];
    if (k == AP_BARBE) return lookCoul(l, AP_CHEVEUX);          /* la barbe sans couleur choisie : celle des cheveux */
    if (k == AP_CHEVEUX || k == AP_HAUT) {                      /* les couleurs de départ de jeu.json (« joueur ») */
        cJSON *jo = cJSON_GetObjectItem(JEU, "joueur"); const char *h = jstr(jo, k == AP_CHEVEUX ? "cheveux" : "habit", "");
        if (h[0]) return apHex(h);
    }
    return APC[k][0];
}
static void lookTexte(const Look *l, char *b, size_t n) {
    size_t o = 0; b[0] = 0;
    for (int k = 0; k < AP_N && o + 1 < n; k++) {
        if (!l->piece[k][0] && !(l->coul[k] & 0x1000000u)) continue;
        if (l->coul[k] & 0x1000000u) o += (size_t)snprintf(b + o, n - o, "%s%s:%s:%06x", o ? "," : "", AP_CLE[k], l->piece[k], l->coul[k] & 0xffffff);
        else o += (size_t)snprintf(b + o, n - o, "%s%s:%s:", o ? "," : "", AP_CLE[k], l->piece[k]);
    }
    if (l->taille && l->taille != 100 && o + 1 < n) snprintf(b + o, n - o, "%staille:%d", o ? "," : "", l->taille);
}
/* l'apparence telle qu'on la voit (pièces et couleurs de départ comprises) : envoyée aux autres joueurs */
static void lookResolu(const Look *l, Look *r) {
    memset(r, 0, sizeof *r);
    for (int k = 0; k < AP_N; k++) {
        r->coul[k] = lookCoul(l, k);
        if (k != AP_PEAU) { int i = lookPiece(l, k); snprintf(r->piece[k], sizeof r->piece[k], "%s", i >= 0 ? APP[i].id : "-"); }
    }
    r->taille = l->taille;
}
static void lookLire(Look *l, const char *t) {
    memset(l, 0, sizeof *l);
    char b[600]; snprintf(b, sizeof b, "%s", t ? t : "");
    for (char *s = strtok(b, ","); s; s = strtok(NULL, ",")) {
        char *p = strchr(s, ':'); if (!p) continue; *p++ = 0;
        char *c = strchr(p, ':'); if (c) *c++ = 0;
        if (!strcmp(s, "taille")) { int v = atoi(p); l->taille = v < AP_TAILLE_MIN ? AP_TAILLE_MIN : v > AP_TAILLE_MAX ? AP_TAILLE_MAX : v; continue; }
        int k = apPartie(s); if (k < 0) continue;
        snprintf(l->piece[k], sizeof l->piece[k], "%s", p);
        if (c && strlen(c) == 6) l->coul[k] = 0x1000000u | ((unsigned)strtoul(c, NULL, 16) & 0xffffff);
    }
}

/* ---------------------------------------------------------------- les maillages du héros */
static V3 apCouleur(const char *c, int k, const Look *l) {
    if (c[0] == '#') return couleurHex(c);
    if (!strncmp(c, "teinte", 6)) { V3 v = apV3(lookCoul(l, k));
        if (!strcmp(c, "teinte-sombre")) return vmul(v, .68f);
        if (!strcmp(c, "teinte-claire")) return v3(v.x + (1 - v.x) * .45f, v.y + (1 - v.y) * .45f, v.z + (1 - v.z) * .45f);
        if (!strcmp(c, "teinte-vive")) return v3(fminf(1, v.x * 1.3f + .025f), fminf(1, v.y * 1.3f + .025f), fminf(1, v.z * 1.3f + .025f));     /* un reflet (des mèches) */
        return v; }
    int q = apPartie(c); if (q >= 0) return apV3(lookCoul(l, q));
    return couleurHex(c);
}
/* une forme est-elle sur le bras (elle se balance en marchant) ? « bras » : true / false, sinon : sur le côté, entre l'épaule et la main
   (les manches, les poignets, les mains ; demande de steve 2026-12-14 : « les bras bougent quand on marche ») */
static int apSurBras(cJSON *f, V3 pos) {
    cJSON *b = cJSON_GetObjectItem(f, "bras"); if (cJSON_IsBool(b)) return cJSON_IsTrue(b);
    return fabsf(pos.x) >= .19f && pos.y >= .38f && pos.y <= .62f;
}
/* ---- le squelette des personnages (demande de steve, 2026-12-22 : « plus d'articulations ») : 15 os, le même pour tous.
   Les pièces sont dessinées dans le repère d'avant (hanches à 32 cm, épaules à 66, cou à 74) et chaque sommet suit ses os d'après sa place :
   n'importe quelle pièce de l'admin plie donc aux coudes, aux genoux et aux chevilles, sans rien y écrire. persoPose allonge les jambes et
   les bras et rapetisse un peu la tête (PM_*, les mêmes que habMorpho de habitants.js). */
enum { OSP_BASSIN, OSP_BUSTE, OSP_TETE, OSP_YEUX, OSP_MECHE, OSP_BRAS, OSP_AVBRAS = OSP_BRAS + 2, OSP_CUISSE = OSP_AVBRAS + 2, OSP_MOLLET = OSP_CUISSE + 2, OSP_PIED = OSP_MOLLET + 2, OSP_N = OSP_PIED + 2 };
enum { ZO_TRONC, ZO_TETE, ZO_YEUX, ZO_CHEVEUX, ZO_BRAS, ZO_JAMBE };      /* ce que porte une forme */
#define AP_EPAULE .66f            /* les hauteurs des articulations, dans le repère des pièces */
#define AP_COUDE .54f
#define AP_COU .74f
#define AP_TAILLE_Y .42f
#define AP_HANCHE .32f
#define AP_GENOU (-.15f)          /* sous la hanche */
#define AP_CHEVILLE (-.27f)
#define PM_JAMBE 1.42f            /* les jambes, les bras et la tête, par rapport aux pièces */
#define PM_BRAS 1.2f
#define PM_TETE .9f
#define PM_SEMELLE .08f           /* de la cheville au sol */
static float apDoux(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
/* jusqu'à 4 os et leurs poids pour un sommet en p (cote : 0 à gauche, x > 0 ; 1 à droite) */
static void apPoids(int zone, int cote, V3 p, float *o) {
    int os[4] = {0, 0, 0, 0}; float w[4] = {1, 0, 0, 0};
    if (zone == ZO_TETE) os[0] = OSP_TETE;
    else if (zone == ZO_YEUX) os[0] = OSP_YEUX;
    else if (zone == ZO_CHEVEUX) { os[0] = OSP_TETE; os[1] = OSP_MECHE; w[1] = p.z < .1f ? apDoux(.95f, .62f, p.y) : 0; w[0] = 1 - w[1]; }
    else if (zone == ZO_BRAS) { os[0] = OSP_BRAS + cote; os[1] = OSP_AVBRAS + cote; w[1] = apDoux(AP_COUDE + .035f, AP_COUDE - .035f, p.y); w[0] = 1 - w[1]; }
    else if (zone == ZO_JAMBE) { float y = p.y - AP_HANCHE;
        os[0] = OSP_CUISSE + cote; os[1] = OSP_MOLLET + cote; os[2] = OSP_PIED + cote;
        float g = apDoux(AP_GENOU + .04f, AP_GENOU - .04f, y), c = apDoux(AP_CHEVILLE + .025f, AP_CHEVILLE - .005f, y);
        w[2] = c; w[1] = g * (1 - c); w[0] = (1 - g) * (1 - c); }
    else {      /* le tronc : le bassin, le buste ; sous les hanches (une jupe, une robe), le tissu suit un peu les cuisses */
        os[0] = OSP_BASSIN; os[1] = OSP_BUSTE; os[2] = OSP_CUISSE + (p.x < 0);
        w[1] = apDoux(AP_TAILLE_Y - .05f, AP_TAILLE_Y + .07f, p.y);
        w[2] = apDoux(AP_HANCHE - .02f, AP_HANCHE - .2f, p.y) * .75f * apDoux(0, .09f, fabsf(p.x)); w[0] = 1 - w[1] - w[2];
    }
    for (int i = 0; i < 4; i++) { o[i] = (float)os[i]; o[4 + i] = w[i]; }
}
/* couper un triangle par des plans horizontaux, pour qu'un long morceau (une jambe de pantalon) plie bien ; puis l'ajouter avec ses os */
typedef struct { float *v; int n, cap; } PeauC;
static void apTriangle(PeauC *o, const float t[3][VF], int zone, int cote, const float *plans, int np) {
    for (int k = 0; k < np; k++) {
        float y = plans[k], d[3]; int haut = 0, bas = 0;
        for (int i = 0; i < 3; i++) { d[i] = t[i][1] - y; if (d[i] > .004f) haut++; else if (d[i] < -.004f) bas++; }
        if (!haut || !bas || fmaxf(d[0], fmaxf(d[1], d[2])) - fminf(d[0], fminf(d[1], d[2])) < .05f) continue;      /* (un petit triangle plie bien tout seul) */
        int s = 0; for (int i = 0; i < 3; i++) { int a = d[i] > 0, b = d[(i + 1) % 3] > 0, c = d[(i + 2) % 3] > 0; if (a != b && a != c) s = i; }    /* le sommet seul de son côté */
        const float *A = t[s], *B = t[(s + 1) % 3], *D = t[(s + 2) % 3]; float ab[VF], ad[VF];
        float u = (y - A[1]) / (B[1] - A[1]), v = (y - A[1]) / (D[1] - A[1]);
        for (int q = 0; q < VF; q++) { ab[q] = A[q] + (B[q] - A[q]) * u; ad[q] = A[q] + (D[q] - A[q]) * v; }
        ab[12] = ad[12] = A[12];                      /* la case de la texture */
        float x[3][3][VF];
#define M3(i, p, q, r) memcpy(x[i][0], p, sizeof ab); memcpy(x[i][1], q, sizeof ab); memcpy(x[i][2], r, sizeof ab)
        M3(0, A, ab, ad); M3(1, ab, B, D); M3(2, ab, D, ad);
#undef M3
        for (int i = 0; i < 3; i++) apTriangle(o, (const float (*)[VF])x[i], zone, cote, plans + k + 1, np - k - 1);
        return;
    }
    if (o->n + 3 > o->cap) { o->cap = o->cap ? o->cap * 2 : 4096; o->v = (float *)realloc(o->v, sizeof(float) * VFOS * o->cap); }
    for (int i = 0; i < 3; i++) { float *d = o->v + (size_t)o->n++ * VFOS; memcpy(d, t[i], sizeof(float) * VF); apPoids(zone, cote, v3(d[0], d[1], d[2]), d + VF); }
}
/* arrondir : une forme ronde a des normales partagées (la peau et le tissu sont lisses) ; les arêtes vives (plus de 50°) restent */
static void apArrondir(Constr *c) {
    static V3 *n; static int cap; if (c->n > 4000) return;
    if (c->n > cap) { cap = c->n + 1000; n = (V3 *)realloc(n, sizeof(V3) * cap); }
    for (int i = 0; i < c->n; i++) { const float *a = c->v + (size_t)i * VF; V3 s = v3(0, 0, 0);
        for (int j = 0; j < c->n; j++) { const float *b = c->v + (size_t)j * VF;
            if (fabsf(a[1] - b[1]) > 1e-4f || fabsf(a[0] - b[0]) > 1e-4f || fabsf(a[2] - b[2]) > 1e-4f) continue;
            if (a[3] * b[3] + a[4] * b[4] + a[5] * b[5] > .62f) s = vadd(s, v3(b[3], b[4], b[5])); }
        n[i] = vnorm(s); }
    for (int i = 0; i < c->n; i++) { float *a = c->v + (size_t)i * VF; a[3] = n[i].x; a[4] = n[i].y; a[5] = n[i].z; }
}
static void apPeau(PeauC *o, Constr *c, int zone, int cote) {
    static const float BRAS[] = {AP_COUDE + .035f, AP_COUDE, AP_COUDE - .035f}, TRONC[] = {AP_TAILLE_Y + .06f, AP_TAILLE_Y, AP_HANCHE - .04f, AP_HANCHE - .12f},
        JAMBE[] = {AP_HANCHE + AP_GENOU + .04f, AP_HANCHE + AP_GENOU, AP_HANCHE + AP_GENOU - .04f, AP_HANCHE + AP_CHEVILLE + .02f}, CHEV[] = {.86f, .74f};
    const float *pl = zone == ZO_BRAS ? BRAS : zone == ZO_JAMBE ? JAMBE : zone == ZO_TRONC ? TRONC : CHEV;
    int np = zone == ZO_BRAS ? 3 : zone == ZO_JAMBE || zone == ZO_TRONC ? 4 : zone == ZO_CHEVEUX ? 2 : 0;
    for (int i = 0; i + 2 < c->n; i += 3) apTriangle(o, (const float (*)[VF])(c->v + (size_t)i * VF), zone, cote, pl, np);
    c->n = 0;
}
/* où va une forme de la partie k : la tête, un bras, une jambe, le tronc */
static int apZone(cJSON *f, int k, V3 pos) {
    if (cJSON_IsTrue(cJSON_GetObjectItem(f, "jambe"))) return ZO_JAMBE;
    if (k == AP_YEUX) return ZO_YEUX;
    if (k == AP_CHEVEUX) return ZO_CHEVEUX;
    if (k == AP_VISAGE || k == AP_NEZ || k == AP_JOUES || k == AP_BARBE || k == AP_CHAPEAU) return ZO_TETE;
    if (apSurBras(f, pos)) return ZO_BRAS;
    return pos.y > .82f ? ZO_TETE : ZO_TRONC;       /* (des lunettes, un casque audio sur les oreilles) */
}
/* les cheveux sous un chapeau (« couvre » de sa pièce : une hauteur, dans le repère des pièces) : au-dessus, ce qui dépasse de la tête est rentré
   dessous, pour que n'importe quelle coiffure aille avec n'importe quel chapeau (steve, 2026-12-22 ; comme habCouvrir de habitants.js).
   De même un haut « couvre » le bas à partir d'une hauteur : ni ceinture ni jupe ne passent au travers */
static float AP_COUVRE, AP_COUVRE_BAS;            /* 0 : rien ne couvre */
static void apCouvrirBas(Constr *c) {
    for (int i = 0; i < c->n; i++) { float *a = c->v + (size_t)i * VF; float k = apDoux(AP_COUVRE_BAS - .012f, AP_COUVRE_BAS + .022f, a[1]), x = a[0] / .16f, z = a[2] / .14f, n = sqrtf(x * x + z * z);
        if (k > 0 && n > 1) { float q = 1 + (1 / n - 1) * k; a[0] *= q; a[2] *= q; } }
}
static void apCouvrir(Constr *c) {
    const V3 ce = v3(0, 1.0f, -.025f), ra = v3(.316f, .3f, .308f);
    for (int i = 0; i < c->n; i++) { float *a = c->v + (size_t)i * VF; float k = apDoux(AP_COUVRE - .07f, AP_COUVRE + .015f, a[1]);
        if (k <= 0) continue;
        V3 p = v3((a[0] - ce.x) / ra.x, (a[1] - ce.y) / ra.y, (a[2] - ce.z) / ra.z); float n = sqrtf(p.x * p.x + p.y * p.y + p.z * p.z); if (n <= 1) continue;
        float q = 1 + ((1 + (n - 1) * .04f) / n - 1) * k; a[0] = ce.x + p.x * q * ra.x; a[1] = ce.y + p.y * q * ra.y; a[2] = ce.z + p.z * q * ra.z; }
}
static int AP_LOIN;                /* on construit le maillage vu de loin : moins de côtés, sans les tout petits détails */
static int apCotes(int n, int mini) { return AP_LOIN ? (n * 11 / 20 > mini ? n * 11 / 20 : n < mini ? n : mini) : n; }
static int apFormesOs(PeauC *o, cJSON *formes, int k, const Look *l) {
    cJSON *f; int n = 0; static Constr c;
    cJSON_ArrayForEach(f, formes) {
        texForme(f);
        const char *forme = jstr(f, "forme", "boite");
        V3 pos = jv3(f, "pos", v3(0, 0, 0)), rot = jv3(f, "rot", v3(0, 0, 0)), t = jv3(f, "taille", v3(.1f, .1f, .1f));
        if (AP_LOIN && fmaxf(t.x, fmaxf(t.y, t.z)) < (k == AP_YEUX ? .014f : .024f)) continue;
        V3 col = apCouleur(jstr(f, "couleur", "#888888"), k, l); float lum = (float)jnum(f, "lum", 0);
        int seg = (int)jnum(f, "seg", 8); if (seg < 3) seg = 3; if (seg > 32) seg = 32;
        seg = apCotes(seg, 5); CTOUR_LOIN = AP_LOIN;
        int zone = apZone(f, k, pos), miroir = cJSON_IsTrue(cJSON_GetObjectItem(f, "miroir"));
        cJSON *profil = cJSON_GetObjectItem(f, "profil");
        for (int cote = 0; cote < (zone == ZO_JAMBE ? 2 : 1); cote++) for (int m = 0; m < (miroir ? 2 : 1); m++) {
            V3 p = pos, r = rot; if (m != cote) { p.x = -p.x; r.y = -r.y; r.z = -r.z; }    /* (la jambe droite est le reflet de la gauche) */
            int cc = zone == ZO_JAMBE ? cote : p.x < 0;
            if (zone == ZO_JAMBE) { p.x += cote ? -.09f : .09f; p.y += AP_HANCHE; }
            M4 mt = transfo(p, r, t);
            if (!strcmp(forme, "sphere")) { int so = (int)jnum(f, "seg", 10), la = (int)jnum(f, "lat", 6); cSphere(&c, mt, col, lum, apCotes(so < 3 ? 3 : so > 32 ? 32 : so, 6), apCotes(la < 2 ? 2 : la > 24 ? 24 : la, 4)); }
            else if (!strcmp(forme, "cylindre") || !strcmp(forme, "cone"))
                cTronc(&c, mt, (float)jnum(f, "bas", 1), (float)jnum(f, "haut", !strcmp(forme, "cone") ? 0 : 1), col, lum, seg);
            else if (!strcmp(forme, "tour") && cJSON_IsArray(profil)) cTour(&c, mt, profil, col, lum, seg);
            else if (!strcmp(forme, "prisme")) cPrisme(&c, mt, col, lum);
            else cBoite(&c, mt, col, lum);
            if (strcmp(forme, "boite") && strcmp(forme, "prisme")) apArrondir(&c);
            if (k == AP_CHEVEUX && AP_COUVRE > 0) apCouvrir(&c);
            if (k == AP_BAS && AP_COUVRE_BAS > 0 && zone == ZO_TRONC) apCouvrirBas(&c);
            apPeau(o, &c, zone, cc); n++;
        }
    }
    texFin(); CTOUR_LOIN = 0;
    return n;
}
static void persoMesh(const Look *l, Mesh *me) {
    PeauC o = {0}; Constr c = {0}; V3 peau = apV3(lookCoul(l, AP_PEAU)), habit = apV3(lookCoul(l, AP_HAUT));
    memset(me, 0, sizeof *me);
    if (AP_CORPS) apFormesOs(&o, AP_CORPS, AP_PEAU, l);   /* le corps de base (admin → Personnages → Corps) */
    else {                                     /* le corps d'avant : torse et bras (la couleur du haut), mains, cou, jambe nue */
        cTronc(&c, transfo(v3(0, .5f, 0), v3(0, 0, 0), v3(1, .42f, 1)), .21f, .15f, habit, 0, 10);
        cTronc(&c, transfo(v3(0, .74f, 0), v3(0, 0, 0), v3(1, .08f, 1)), .08f, .08f, peau, 0, 8);
        apPeau(&o, &c, ZO_TRONC, 0);
        for (int s = 0; s < 2; s++) { float x = s ? -1.f : 1.f;
            cSphere(&c, transfo(v3(x * .22f, .55f, 0), v3(0, 0, 0), v3(.07f, .14f, .07f)), habit, 0, 8, 5);
            cSphere(&c, transfo(v3(x * .23f, .41f, 0), v3(0, 0, 0), v3(.06f, .06f, .06f)), peau, 0, 6, 4);
            apPeau(&o, &c, ZO_BRAS, s);
            cTronc(&c, transfo(v3(x * .09f, .17f, 0), v3(0, 0, 0), v3(1, .3f, 1)), .06f, .06f, peau, 0, 8);
            apPeau(&o, &c, ZO_JAMBE, s); }
    }
    if (!AP_AVEC_VISAGE) {                     /* sans pièces « visage » : la tête, les yeux et les joues d'avant */
        cSphere(&c, transfo(v3(0, .98f, 0), v3(0, 0, 0), v3(.3f, .29f, .29f)), peau, 0, 14, 10);
        for (int s = -1; s <= 1; s += 2) {
            cSphere(&c, transfo(v3(s * .1f, .96f, .265f), v3(0, 0, 0), v3(.042f, .055f, .03f)), couleurHex("#2a1d16"), 0, 8, 5);
            cSphere(&c, transfo(v3(s * .17f, .89f, .24f), v3(0, 0, 0), v3(.045f, .03f, .02f)), couleurHex("#f2a0a0"), 0, 6, 4);
        }
        apPeau(&o, &c, ZO_TETE, 0);
    }
    { int i = lookPiece(l, AP_CHAPEAU); AP_COUVRE = i >= 0 ? APP[i].couvre : 0; i = lookPiece(l, AP_HAUT); AP_COUVRE_BAS = i >= 0 ? APP[i].couvre : 0; }
    for (int k = AP_PEAU + 1; k < AP_N; k++) { int i = lookPiece(l, k); if (i >= 0) apFormesOs(&o, APP[i].formes, k, l); }
    AP_COUVRE = AP_COUVRE_BAS = 0;
    free(c.v);
    me->n = o.n;
    glGenBuffers(1, &me->vbo); glBindBuffer(GL_ARRAY_BUFFER, me->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * VFOS * o.n, o.v, GL_STATIC_DRAW); free(o.v);
}
#define PERSO_LOIN 7.f
static void persoConstruire(const Look *l, PersoM *pm) {
    apCharger(); memset(pm, 0, sizeof *pm); pm->e = lookEchelle(l);
    persoMesh(l, &pm->c); AP_LOIN = 1; persoMesh(l, &pm->loin); AP_LOIN = 0;
}
static void persoLiberer(PersoM *m) { liberer(&m->c); liberer(&m->loin); }

/* la pose : la marche (genoux qui plient, talons qui se lèvent, bras et buste à l'opposé des jambes), la course (coudes pliés, penché en avant),
   le repos (la respiration, la tête qui regarde autour, les yeux qui clignent), assis (sur une monture). os : 12 flottants par os */
static void persoOs(float *os, int i, M4 g, V3 pivot, V3 ech) {
    M4 k = m4mul(g, m4mul(m4echelle(ech), m4trans(v3(-pivot.x, -pivot.y, -pivot.z))));
    for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) os[i * 12 + r * 4 + c] = k.m[c * 4 + r];
}
/* ---- les gestes : les mêmes pour le héros et les habitants (demande de steve, 2026-12-22). Un geste donne une pose (bras, buste, tête, genoux) qui se
   mélange en douceur à la marche ou au repos ; qui fait quoi, et quand : gestes.h. Un nouveau geste : son nom ici, sa pose dans gestePose. */
enum { GST_RIEN, GST_PARLE, GST_PARLE2, GST_QUESTION, GST_SALUE, GST_OUI, GST_DONNE, GST_SOIGNE, GST_DEFI, GST_JOIE, GST_DECU, GST_SURPRIS, GST_PENSE, GST_CROISE,
       GST_HANCHES, GST_ETIRE, GST_RAMASSE, GST_PECHE, GST_CALIN, GST_POUSSE, GST_FRAPPE, GST_N };
static const char *GST_NOMS[GST_N] = {"rien", "parle", "raconte", "demande", "salue", "oui", "donne", "soigne", "defi", "joie", "decu", "surpris", "pense", "bras-croises",
       "mains-hanches", "etire", "ramasse", "peche", "calin", "pousse", "frappe"};
/* la pose : poids du geste ; par bras (0 = gauche, 1 = droite) : A vers l'avant, Z écarté, D coude plié, Y avant-bras vers l'intérieur, E avant-bras vers l'extérieur ;
   buste (BX penché, BY tourné), tête (TX baissée, TY tournée, TZ inclinée), genoux pliés, saut */
enum { GP_W, GP_A, GP_Z = GP_A + 2, GP_D = GP_Z + 2, GP_Y = GP_D + 2, GP_E = GP_Y + 2, GP_BX = GP_E + 2, GP_BY, GP_TX, GP_TY, GP_TZ, GP_PLIE, GP_SAUT, GP_N };
static void gesteBras(float *g, int s, float avant, float ecart, float coude, float dedans, float dehors) {
    g[GP_A + s] = avant; g[GP_Z + s] = ecart; g[GP_D + s] = coude; g[GP_Y + s] = dedans; g[GP_E + s] = dehors;
}
static void gestePose(int geste, float t, float *g) {
    memset(g, 0, sizeof(float) * GP_N); g[GP_W] = 1;
    for (int s = 0; s < 2; s++) gesteBras(g, s, 0, .09f, .15f, 0, 0);         /* un bras qui n'a rien à faire pend */
    float a = sinf(t * 4.6f), b = sinf(t * 3.1f + 1);
    switch (geste) {
    case GST_PARLE: gesteBras(g, 1, .45f + .2f * a, .15f, 1.35f + .3f * b, -.15f + .3f * a, 0); g[GP_TX] = .05f * a; g[GP_TZ] = .05f * b; g[GP_BY] = .05f * b; break;
    case GST_PARLE2: for (int s = 0; s < 2; s++) gesteBras(g, s, .4f + .16f * (s ? a : -a), .2f, 1.3f + .25f * b, .1f - .35f * a, 0); g[GP_TX] = .06f * b; g[GP_BY] = .07f * a; break;
    case GST_QUESTION: for (int s = 0; s < 2; s++) gesteBras(g, s, .25f, .4f + .05f * a, 1.5f, -.75f, 0); g[GP_TZ] = .16f; g[GP_TX] = -.06f; break;
    case GST_SALUE: gesteBras(g, 1, 0, 2.05f, 0, 0, .55f + .5f * sinf(t * 11)); g[GP_TZ] = -.09f; g[GP_BY] = .06f; break;
    case GST_OUI: g[GP_TX] = .13f + .2f * sinf(t * 9); break;
    case GST_DONNE: for (int s = 0; s < 2; s++) gesteBras(g, s, 1.05f, 0, .45f, .35f, 0); g[GP_BX] = .14f; g[GP_TX] = .1f; break;
    case GST_SOIGNE: for (int s = 0; s < 2; s++) gesteBras(g, s, 1.75f + .14f * a, .2f + .12f * b, .3f, .15f, 0); g[GP_TX] = -.12f; break;
    case GST_DEFI: gesteBras(g, 1, 1.5f + .05f * a, -.08f, .06f, 0, 0); gesteBras(g, 0, -.2f, .75f, 0, 0, -1.6f); g[GP_BY] = .22f; g[GP_BX] = .08f; g[GP_TY] = -.2f; break;
    case GST_JOIE: for (int s = 0; s < 2; s++) gesteBras(g, s, 0, 2.55f + .2f * sinf(t * 9 + s), 0, 0, .25f); g[GP_SAUT] = .11f * fabsf(sinf(t * 6.5f)); g[GP_PLIE] = .3f * (1 - fabsf(sinf(t * 6.5f))); g[GP_TX] = -.14f; break;
    case GST_DECU: for (int s = 0; s < 2; s++) gesteBras(g, s, .22f, .02f, .15f, 0, 0); g[GP_BX] = .2f; g[GP_TX] = .38f; g[GP_TY] = .12f * sinf(t * 2.2f); break;
    case GST_SURPRIS: for (int s = 0; s < 2; s++) gesteBras(g, s, .3f, .75f, 1.5f, -.3f, 0); g[GP_BX] = -.12f; g[GP_TX] = -.12f; g[GP_SAUT] = t < .3f ? .12f * sinf(t / .3f * PI) : 0; break;
    case GST_PENSE: gesteBras(g, 1, .55f, 0, 2.15f, .5f, 0); gesteBras(g, 0, .3f, 0, 1.35f, 1.25f, 0); g[GP_TZ] = -.12f; g[GP_TX] = .05f + .04f * b; g[GP_TY] = .15f * sinf(t * .9f); break;
    case GST_CROISE: gesteBras(g, 0, .5f, .06f, 1.35f, 1.2f, 0); gesteBras(g, 1, .62f, .06f, 1.4f, 1.2f, 0); g[GP_BX] = -.04f; g[GP_TY] = .2f * sinf(t * .8f); break;
    case GST_HANCHES: for (int s = 0; s < 2; s++) gesteBras(g, s, -.2f, .75f, 0, 0, -1.6f); g[GP_TY] = .25f * sinf(t * .7f); g[GP_BX] = -.05f; break;
    case GST_ETIRE: { float m = apDoux(0, .8f, t); for (int s = 0; s < 2; s++) gesteBras(g, s, 0, .09f + 2.75f * m, 0, 0, .3f * m); g[GP_BX] = -.16f * m; g[GP_TX] = -.25f * m; break; }
    case GST_RAMASSE: { float m = sinf(clampf(t / 1.1f, 0, 1) * PI); gesteBras(g, 1, .1f + .8f * m, .06f, .25f, 0, 0); gesteBras(g, 0, .1f + .6f * m, .1f, 1.2f * m, .4f, 0); g[GP_PLIE] = 1.05f * m; g[GP_BX] = .5f * m; g[GP_TX] = .12f * m; break; }
    case GST_PECHE: gesteBras(g, 0, .85f + .05f * b, -.05f, .75f, .1f, 0); gesteBras(g, 1, .6f + .05f * b, -.05f, 1.0f, .75f, 0); g[GP_BY] = -.12f; g[GP_TX] = .12f; break;
    case GST_CALIN: gesteBras(g, 1, 1.05f + .22f * sinf(t * 5), .05f, .35f, .1f, 0); gesteBras(g, 0, .5f, .12f, .7f, .1f, 0); g[GP_PLIE] = .95f; g[GP_BX] = .22f; g[GP_TX] = .1f; g[GP_TZ] = .1f * sinf(t * 2); break;
    case GST_POUSSE: for (int s = 0; s < 2; s++) gesteBras(g, s, 1.3f, .02f, .25f, .05f, 0); g[GP_BX] = .34f; g[GP_TX] = -.12f; break;
    case GST_FRAPPE: { float m = .5f + .5f * cosf(t * 15.7f); for (int s = 0; s < 2; s++) gesteBras(g, s, .6f + 1.9f * m, -.05f, .5f, .35f, 0); g[GP_BX] = .3f - .35f * m; g[GP_PLIE] = .25f; break; }
    default: g[GP_W] = 0;
    }
}
/* faire un geste pendant « duree » secondes (il remplace le précédent) ; le tenir tant qu'on le redemande à chaque image (il attend la fin d'un geste bref) */
static void persoGeste(PersoM *m, int geste, float duree) { m->geste = geste; m->gDeb = TEMPS; m->gFin = TEMPS + duree; }
static void persoTenir(PersoM *m, int geste) {
    if (m->geste != geste) { if (m->geste && TEMPS < m->gFin) return; persoGeste(m, geste, .1f); }
    m->gFin = fmaxf(m->gFin, TEMPS + .1f);
}
/* la pose du moment : fondue vers celle du geste en cours (en marchant, on ne garde que « pousser ») */
static void persoGesteMaj(PersoM *m, float dt, int marche) {
    if (m->geste && TEMPS >= m->gFin) m->geste = GST_RIEN;
    int geste = marche && m->geste != GST_POUSSE ? GST_RIEN : m->geste; float b[GP_N], k = clampf(dt * 11, 0, 1);
    if (!geste) m->g[GP_W] -= m->g[GP_W] * k;
    else {
        gestePose(geste, TEMPS - m->gDeb, b);
        if (m->g[GP_W] < .02f) for (int i = 1; i < GP_N; i++) m->g[i] = b[i];       /* il part du repos : seul le poids monte */
        for (int i = 0; i < GP_N; i++) m->g[i] += (b[i] - m->g[i]) * k;
    }
    if (m->g[GP_W] < .005f) m->g[GP_W] = 0;
    m->tete += (clampf(m->teteBut, -1, 1) - m->tete) * clampf(dt * 6, 0, 1); m->teteBut = 0;
}
static void persoPose(const PersoM *m, float t, float *os) {
    const float *G = m->g; float W = G[GP_W], pl = W * G[GP_PLIE] * (1 - m->assis);
    float f = m->phase, A = m->pas, K = m->course, S = m->assis, R = 1 - fmaxf(A, S), sf = sinf(f), cf = cosf(f), un = 1;
    float L1 = -AP_GENOU * PM_JAMBE, L2 = (AP_GENOU - AP_CHEVILLE) * PM_JAMBE, h[2], g[2], haut = 0;
    for (int s = 0; s < 2; s++) { float c = s ? -1.f : 1.f;
        h[s] = A * ((.52f + .3f * K) * sf * c - .12f * K - .06f) - 1.35f * S - 1.1f * pl;           /* la cuisse : > 0 vers l'arrière */
        g[s] = A * ((.75f + .75f * K) * fmaxf(0, -cf * c) + .12f + .15f * K) + 1.3f * S + .03f * R + 2.0f * pl;     /* le genou plie quand la jambe revient */
        haut = fmaxf(haut, L1 * cosf(h[s]) + L2 * cosf(h[s] + g[s])); }                              /* le pied le plus bas touche le sol */
    haut = haut * (1 - S) + (L1 + L2) * S + PM_SEMELLE + A * K * .05f * fabsf(cf) + W * G[GP_SAUT] * (1 - S);
    float penche = A * (.03f + .17f * K) + sinf(t * 1.9f) * .012f * R + W * G[GP_BX], souffle = 1 + .012f * sinf(t * 1.9f);
    M4 b = m4mul(m4trans(v3(sinf(t * .7f) * .006f * R, haut, 0)), m4mul(m4rotY(A * .09f * sf), m4rotZ(A * .035f * cf)));
    persoOs(os, OSP_BASSIN, b, v3(0, AP_HANCHE, 0), v3(1, 1, 1));
    M4 u = m4mul(b, m4mul(m4trans(v3(0, AP_TAILLE_Y - AP_HANCHE, 0)), m4mul(m4rotY(-A * .24f * sf + W * G[GP_BY]), m4rotX(penche))));
    persoOs(os, OSP_BUSTE, u, v3(0, AP_TAILLE_Y, 0), v3(souffle, 1, souffle));
    float regard = R * (1 - W) * (1 - fminf(1, 3 * fabsf(m->tete))) * .22f * sinf(t * .43f) * apDoux(.2f, .8f, fabsf(sinf(t * .21f))) + m->tete * .8f + W * G[GP_TY];
    M4 tt = m4mul(u, m4mul(m4trans(v3(0, AP_COU - AP_TAILLE_Y, 0)), m4mul(m4rotY(A * .13f * sf + regard), m4mul(m4rotX(-penche * .7f + sinf(t * .9f) * .02f * R + W * G[GP_TX]), m4rotZ(sinf(t * .57f) * .025f * R + W * G[GP_TZ])))));
    V3 e = v3(PM_TETE, PM_TETE, PM_TETE);
    persoOs(os, OSP_TETE, tt, v3(0, AP_COU, 0), e);
    float cl = fmodf(t, 3.7f); un = cl > 3.5f && cl < 3.66f ? .12f : 1;                         /* un battement de paupières */
    persoOs(os, OSP_YEUX, m4mul(tt, m4trans(v3(0, (.965f - AP_COU) * PM_TETE, 0))), v3(0, .965f, 0), v3(PM_TETE, PM_TETE * un, PM_TETE));
    persoOs(os, OSP_MECHE, m4mul(tt, m4mul(m4trans(v3(0, (.95f - AP_COU) * PM_TETE, -.1f)), m4mul(m4rotX(A * (.1f + .22f * K + .05f * sinf(2 * f)) + .02f * sinf(t * 1.3f)), m4rotZ(A * .07f * sf)))),
            v3(0, .95f, -.1f / PM_TETE), e);
    for (int s = 0; s < 2; s++) { float c = s ? -1.f : 1.f, x = c * .19f;
        float a = A * (-(.45f + .35f * K) * sf * c + .1f * K) - .55f * S + sinf(t * 1.9f + s) * .025f * R;       /* le bras : à l'opposé de la jambe du même côté */
        float d = -(.12f + A * (.22f + 1.15f * K + .2f * fmaxf(0, sf * c)) + .55f * S);                    /* le coude plie vers l'avant */
        a += (-G[GP_A + s] - a) * W; d += (-G[GP_D + s] - d) * W;                                           /* le geste en cours */
        float ec = .07f + .06f * A * K; ec += (G[GP_Z + s] - ec) * W;
        M4 q = m4mul(u, m4mul(m4trans(v3(x, AP_EPAULE - AP_TAILLE_Y, 0)), m4mul(m4rotZ(c * ec), m4rotX(a))));
        persoOs(os, OSP_BRAS + s, q, v3(x, AP_EPAULE, 0), v3(1, PM_BRAS, 1));
        q = m4mul(q, m4mul(m4trans(v3(0, (AP_COUDE - AP_EPAULE) * PM_BRAS, 0)), m4mul(m4rotZ(c * W * G[GP_E + s]), m4mul(m4rotY(-c * W * G[GP_Y + s]), m4rotX(d)))));
        persoOs(os, OSP_AVBRAS + s, q, v3(x, AP_COUDE, 0), v3(1, PM_BRAS, 1));
        float hx = c * .09f; M4 j = m4mul(b, m4mul(m4trans(v3(hx, 0, 0)), m4mul(m4rotZ(c * .5f * S), m4rotX(h[s]))));
        persoOs(os, OSP_CUISSE + s, j, v3(hx, AP_HANCHE, 0), v3(1, PM_JAMBE, 1));
        j = m4mul(j, m4mul(m4trans(v3(0, -L1, 0)), m4rotX(g[s])));
        persoOs(os, OSP_MOLLET + s, j, v3(hx, AP_HANCHE + AP_GENOU, 0), v3(1, PM_JAMBE, 1));
        j = m4mul(j, m4mul(m4trans(v3(0, -L2, 0)), m4rotX(-(h[s] + g[s]) * (A > 0 ? .6f : 1))));
        persoOs(os, OSP_PIED + s, j, v3(hx, AP_HANCHE + AP_CHEVILLE, 0), v3(1, 1, 1));
    }
}
static int PERSO_ASSIS;            /* le prochain personnage est assis (le héros sur sa monture) */
static void dessinerPersoM(const PersoM *pm, V3 p, float angle, float marche, float tTemps) {
    PersoM *m = (PersoM *)pm; float e = m->e > 0 ? m->e : 1, dt = TEMPS - m->vu, but = marche != 0;
    if (m->vu <= 0 || dt < 0 || dt > .5f) { m->pas = but; m->assis = (float)PERSO_ASSIS; dt = 0; }     /* il vient d'apparaître : pas de fondu */
    float k = clampf(dt * 9, 0, 1);
    m->pas += (but - m->pas) * k; m->assis += (PERSO_ASSIS - m->assis) * k;
    if (marche != 0) {      /* la course se voit à la vitesse des pas (M.marche : 11 par seconde en marchant, 15 en courant) */
        if (dt > .001f) { float v = (marche - m->phase) / dt; if (v > 0 && v < 40) m->course += (apDoux(12, 14.5f, v) - m->course) * k; }
        m->phase = marche;
    }
    if (m->pas < .01f) m->pas = 0;
    persoGesteMaj(m, dt, marche != 0); m->vu = TEMPS;
    float os[OSP_N * 12]; persoPose(m, tTemps, os);
    M4 base = m4mul(m4mul(m4trans(p), m4rotY(angle)), m4echelle(v3(e, e, e)));
    if (DESSIN_AUTOUR_ON) base = m4mul(DESSIN_AUTOUR, base);
    float dx = base.m[12] - CAM.x, dy = base.m[13] - CAM.y, dz = base.m[14] - CAM.z;
    dessinerOs(m->loin.vbo && dx * dx + dy * dy + dz * dz > PERSO_LOIN * PERSO_LOIN ? &m->loin : &m->c, base, os, OSP_N, 1, 1, 1, 1);
    if (!PERSO_ASSIS) dessinerOmbre(v3(p.x, p.y, p.z), 0.33f * e);
}

/* le héros : ses maillages, refaits quand P.look change */
static PersoM JOUEUR; static char JOUEUR_CLE[600]; static int JOUEUR_FAIT;
static void joueurMaillage(void) {
    char k[600]; lookTexte(&P.look, k, sizeof k);
    if (JOUEUR_FAIT && !strcmp(k, JOUEUR_CLE)) return;
    persoLiberer(&JOUEUR); persoConstruire(&P.look, &JOUEUR);
    snprintf(JOUEUR_CLE, sizeof JOUEUR_CLE, "%s", k); JOUEUR_FAIT = 1;
}
static void joueurDessiner(V3 p, float angle, float marche) { joueurMaillage(); dessinerPersoM(&JOUEUR, p, angle, marche, TEMPS); }

/* les autres joueurs (en ligne) : leurs maillages d'après leur « look », les 12 derniers gardés */
static struct { char cle[600]; PersoM m; unsigned vu; } APM[12];
static const PersoM *apMaillageDe(const char *cle) {
    if (!cle || !cle[0]) return NULL;
    int vieux = 0;
    for (int i = 0; i < 12; i++) { if (APM[i].m.c.vbo && !strcmp(APM[i].cle, cle)) { APM[i].vu = IMAGE_NO; return &APM[i].m; }
        if (APM[i].vu < APM[vieux].vu) vieux = i; }
    persoLiberer(&APM[vieux].m);
    Look l; lookLire(&l, cle); persoConstruire(&l, &APM[vieux].m);
    snprintf(APM[vieux].cle, sizeof APM[vieux].cle, "%s", cle); APM[vieux].vu = IMAGE_NO;
    return &APM[vieux].m;
}

/* ---------------------------------------------------------------- l'apparence des habitants (atelier → Habitants, demande de steve 2026-12-14)
   contenu/pnj3d.json : « habitants » : "<carte>:<id>" -> une apparence (le texte de lookTexte : « cheveux:courts:6b3b1f,haut:robe:e5544b,… ») ;
   « noms » : "<nom>" -> une apparence pour tous les habitants de ce nom (les infirmières, le marchand ambulant…).
   Sans rien : les pièces de départ, avec les couleurs « cheveux » et « habit » de la carte (comme avant). */
static cJSON *PNJ_J; static int PNJ_LU;
static const char *pnjLookTexte(const char *carte, int id, const char *nom) {
    if (!PNJ_LU) { PNJ_LU = 1; PNJ_J = lireJSON("pnj3d.json"); }
    char k[80]; snprintf(k, sizeof k, "%s:%d", carte ? carte : "", id);
    const char *t = jstr(cJSON_GetObjectItem(PNJ_J, "habitants"), k, "");
    if (!t[0] && nom && nom[0]) t = jstr(cJSON_GetObjectItem(PNJ_J, "noms"), nom, "");
    return t;
}
static void pnjLook(const Habitant *h, const char *cheveux, const char *habit, Look *l) {
    const char *t = pnjLookTexte(C.id, h->id, h->nom);
    if (t[0]) { lookLire(l, t); return; }
    memset(l, 0, sizeof *l); l->coul[AP_CHEVEUX] = apHex(cheveux); l->coul[AP_HAUT] = apHex(habit);
}
static void pnjApparence(Habitant *h, const char *cheveux, const char *habit) {
    Look l; pnjLook(h, cheveux, habit, &l);
    persoConstruire(&l, &h->pm);
}
/* les habitants que le jeu ajoute lui-même (joueurs de cartes, marchands, fantômes) : l'apparence que l'atelier a donnée à leur nom, sinon « tenue » */
static void pnjSiNomme(Habitant *h, const char *tenue) {
    const char *t = pnjLookTexte("", -1, h->nom); if (!t[0]) t = tenue; if (!t || !t[0]) return;
    Look l; lookLire(&l, t); persoLiberer(&h->pm); persoConstruire(&l, &h->pm);
}
