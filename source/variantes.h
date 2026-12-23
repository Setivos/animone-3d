/* variantes.h — les variantes rares des Animones (demande de steve, 2026-12-22 : « variantes rares, couleurs ou accessoires ») :
   contenu/variantes_rares.json. Une variante change les couleurs de l'Animone (tourner le cercle des couleurs, saturation, clarté,
   teinte : une matrice 3 x 3, uCouleur du shader VS3D_OS) et lui pose un accessoire sur la tête, fait de formes simples.
   L'accessoire suit l'os « tete » (Modele.coiffe, modele.h) : il marche pour les 461 Animones sans rien dessiner de plus.
   Mon.variante = 1 + son index dans VARI.v (0 : aucune) ; son nom (« va ») dans la sauvegarde, les échanges et la présence. */
#pragma once
#define MAX_VARIANTES 32
typedef struct { char id[24], nom[32]; int commune, poids, couleur; float m[9]; Mesh acc; } Variante;
static struct { int charge, actif, chance, n; Variante v[MAX_VARIANTES]; } VARI;
/* les variantes propres à la carte où l'on est (« variantes » d'une carte : chance sur 100, liste, conditions) : lues par carteCharger */
static struct { int n, chance, v[12], p[12]; char si[12][48]; } VZONE;
static int condition(const char *s);   /* jeu.h */

/* la matrice des couleurs (par colonnes, comme glUniformMatrix3fv) : tourner autour des gris, saturer, éclaircir, teinter */
static void varianteMatrice(float *m, float deg, float sat, float clarte, V3 t) {
    float a = deg * PI / 180, c = cosf(a), s = sinf(a), k = (1 - c) / 3, q = s * .57735f;
    float rot[3][3] = {{c + k, k - q, k + q}, {k + q, c + k, k - q}, {k - q, k + q, c + k}};     /* [ligne][colonne] */
    float lum[3] = {.3f, .59f, .11f}, te[3] = {t.x, t.y, t.z};
    for (int l = 0; l < 3; l++) for (int o = 0; o < 3; o++) {
        float g = lum[0] * rot[0][o] + lum[1] * rot[1][o] + lum[2] * rot[2][o];
        m[o * 3 + l] = (g + (rot[l][o] - g) * sat) * clarte * te[l];
    }
}
static void variantesCharger(void) {
    if (VARI.charge) return;
    VARI.charge = 1; VARI.actif = 0;
    cJSON *j = lireJSON("variantes_rares.json"), *o; if (!j) return;
    VARI.actif = !cJSON_IsFalse(cJSON_GetObjectItem(j, "actif")); VARI.chance = (int)clampf((float)jnum(j, "chance", 60), 0, 100000);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "variantes")) if (VARI.n < MAX_VARIANTES && jstr(o, "id", "")[0]) {
        Variante *v = &VARI.v[VARI.n++]; memset(v, 0, sizeof *v);
        snprintf(v->id, sizeof v->id, "%s", jstr(o, "id", "")); snprintf(v->nom, sizeof v->nom, "%s", jstr(o, "nom", v->id));
        v->commune = cJSON_IsTrue(cJSON_GetObjectItem(o, "commune")); v->poids = (int)clampf((float)jnum(o, "poids", 10), 0, 10000);
        float r = (float)jnum(o, "rotation", 0), s = (float)jnum(o, "saturation", 1), c = (float)jnum(o, "clarte", 1); const char *t = jstr(o, "teinte", "");
        v->couleur = r != 0 || s != 1 || c != 1 || t[0]; varianteMatrice(v->m, r, s, c, t[0] ? couleurHex(t) : v3(1, 1, 1));
        cJSON *f = cJSON_GetObjectItem(o, "formes");
        if (cJSON_GetArraySize(f) > 0) { Constr k = {0}; construireModele(&k, f, m4id()); v->acc = envoyer(&k); }
    }
    cJSON_Delete(j);
}
static int varianteIdx(const char *id) { if (!id || !id[0]) return 0; variantesCharger(); for (int i = 0; i < VARI.n; i++) if (!strcmp(VARI.v[i].id, id)) return i + 1; return 0; }
static const Variante *varianteDeNum(int n) { variantesCharger(); return n > 0 && n <= VARI.n ? &VARI.v[n - 1] : NULL; }
/* un tirage à part (pas rand) : les variantes ne changent pas la suite des tirages du jeu (scénarios de test) ; 0 à n - 1 */
static int varAlea(int n) { static unsigned x = 0; if (!x) x = AUTOTEST ? 4242 : (unsigned)time(NULL) * 2246822519u | 1u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return n > 1 ? (int)(x % (unsigned)n) : 0; }
/* une rencontre sauvage : 0 presque toujours, parfois une variante */
static int varianteTirage(void) {
    if (VZONE.n && varAlea(100) < VZONE.chance) {        /* dans ce pays, les Animones ont souvent une autre couleur */
        int t = 0; for (int i = 0; i < VZONE.n; i++) if (condition(VZONE.si[i])) t += VZONE.p[i];
        int r = varAlea(t); if (t > 0) for (int i = 0; i < VZONE.n; i++) if (condition(VZONE.si[i]) && (r -= VZONE.p[i]) < 0) return VZONE.v[i]; }
    variantesCharger(); if (!VARI.actif || VARI.chance <= 0 || varAlea(VARI.chance)) return 0;
    int t = 0; for (int i = 0; i < VARI.n; i++) t += VARI.v[i].poids; if (t <= 0) return 0;
    int r = varAlea(t); for (int i = 0; i < VARI.n; i++) if ((r -= VARI.v[i].poids) < 0) return i + 1;
    return 0;
}
/* dessinerEspece, avec les couleurs et l'accessoire de la variante */
static void dessinerVariante(const Espece *e, int variante, M4 m, const Lecteur *l, int niveau, float r, float g, float b, float a) {
    const Variante *v = varianteDeNum(variante);
    if (v && v->couleur) couleurMatrice(v->m);
    dessinerEspece(e, m, l, niveau, r, g, b, a);
    if (!v) return;
    if (v->couleur) couleurMatrice(NULL);
    if (!v->acc.n || !e->modele.mesh.n || e->modele.coiffeR <= 0) return;
    V3 c = e->modele.coiffe; float k = e->modele.coiffeR;
    dessiner(&v->acc, m4mul(m, m4mul(MODELE_TETE, m4mul(m4trans(c), m4echelle(v3(k, k, k))))), 1, 1, 1, a);
}
