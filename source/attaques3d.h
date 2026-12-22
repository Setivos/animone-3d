/* attaques3d.h — chaque attaque a son geste et son effet à elle (demande de steve, 2026-12-22 : « améliore les effets visuels et les
   mouvements des attaques pour que cela soit plus diversifié »).
   contenu/effets3d.json donne une recette par attaque : le geste du lanceur (une animation de squelettes3d/, gen_animone3d.py : GESTES),
   puis trois temps : « charge » (il se prépare), « vol » (ce qui va vers la cible), « impact » (l'arrivée), avec des petites pièces
   (« forme »), deux couleurs, un nombre et une taille. Une attaque sans recette (créée dans l'atelier), ou dont on a changé l'effet
   visuel (« anim ») dans l'atelier, garde un des 21 effets simples d'effets.h.
   u va de 0 à 1 pendant l'attaque ; tout est calé sur le coup, à u = .5. */
#pragma once

/* ---------------------------------------------------------------- les noms des recettes */
enum { CH_RIEN, CH_ASPIRE, CH_HALO, CH_CERCLE, CH_AURA, CH_ECLAIRS, CH_POUSSIERE, CH_ECLAT, CH_ORBITE, CH_COURONNE, CH_LUNE, CH_COEURS, CH_NUAGE, CH_OMBRE, CH_CRISTAUX, CH_N };
static const char *CH_NOMS[CH_N] = {"rien", "aspire", "halo", "cercle", "aura", "eclairs", "poussiere", "eclat", "orbite", "couronne", "lune", "coeurs", "nuage", "ombre", "cristaux"};
enum { VO_RIEN, VO_SILLAGE, VO_JET, VO_BOULE, VO_SALVE, VO_RAYON, VO_SPIRALE, VO_PLUIE, VO_ONDE, VO_TORNADE, VO_VAGUE, VO_CLOCHE, VO_BOOMERANG, VO_FOUDRE, VO_CIEL, VO_RACINES,
       VO_METEORE, VO_NUAGE, VO_ANNEAUX, VO_ORBES, VO_ARCENCIEL, VO_FIL, VO_VOILE, VO_REBONDS, VO_FOUET, VO_ASTRE, VO_PILIER, VO_N };
static const char *VO_NOMS[VO_N] = {"rien", "sillage", "jet", "boule", "salve", "rayon", "spirale", "pluie", "onde", "tornade", "vague", "cloche", "boomerang", "foudre", "ciel", "racines",
       "meteore", "nuage", "anneaux", "orbes", "arcenciel", "fil", "voile", "rebonds", "fouet", "astre", "pilier"};
enum { IM_RIEN, IM_ETOILE, IM_COEURS, IM_FLAMMES, IM_YEUX, IM_ENTAILLES, IM_RACINES, IM_FLEURS, IM_BULLES, IM_COURONNE, IM_POING, IM_TOURBILLON, IM_MONTE, IM_ONDES, IM_ELECTRIQUE,
       IM_SOLEIL, IM_DESCEND, IM_SOIN, IM_POISON, IM_BOUCLIER, IM_ECLATS, IM_ECRASE, IM_CRISTAUX, IM_NUAGE, IM_EXPLOSION, IM_SOMMEIL, IM_FOUDRE, IM_FORET, IM_LAVE, IM_VOLCAN,
       IM_MARTEAU, IM_TAILLADE, IM_TROU, IM_MORSURE, IM_GEYSER, IM_GLACON, IM_FLASH, IM_CROIX, IM_ETOILES, IM_N };
static const char *IM_NOMS[IM_N] = {"rien", "etoile", "coeurs", "flammes", "yeux", "entailles", "racines", "fleurs", "bulles", "couronne", "poing", "tourbillon", "monte", "ondes", "electrique",
       "soleil", "descend", "soin", "poison", "bouclier", "eclats", "ecrase", "cristaux", "nuage", "explosion", "sommeil", "foudre", "foret", "lave", "volcan",
       "marteau", "taillade", "trou", "morsure", "geyser", "glacon", "flash", "croix", "etoiles"};
/* les petites pièces : leur taille (demi-largeur, en mètres), si elles brillent, et comment elles se tiennent
   (0 : elles culbutent, 1 : face à la caméra en tournant, 2 : face à la caméra, droites) */
enum { FO_ETOILE, FO_COEUR, FO_FEUILLE, FO_BRAISE, FO_FLAMME, FO_EPINE, FO_PETALE, FO_BULLE, FO_GOUTTE, FO_PLUME, FO_TRAIT, FO_ECLAIR, FO_NOTE, FO_ROCHE, FO_ANNEAU, FO_FLOCON, FO_CRISTAL,
       FO_CROIX, FO_LUNE, FO_SPORE, FO_GRAINE, FO_BAMBOU, FO_FLEUR, FO_BOULON, FO_ENGRENAGE, FO_VAPEUR, FO_LAME, FO_YEUX, FO_GRIFFE, FO_DENT, FO_AME, FO_PERLE, FO_GRELON, FO_GEMME, FO_N };
static const struct { const char *nom; float taille; int brille, tenue; } FORMES3D[FO_N] = {
    {"etoile", .1f, 1, 1}, {"coeur", .12f, 1, 2}, {"feuille", .13f, 0, 0}, {"braise", .055f, 1, 0}, {"flamme", .15f, 1, 2}, {"epine", .12f, 0, 0}, {"petale", .09f, 0, 0},
    {"bulle", .1f, 0, 2}, {"goutte", .08f, 0, 2}, {"plume", .15f, 0, 0}, {"trait", .13f, 1, 0}, {"eclair", .14f, 1, 2}, {"note", .13f, 1, 2}, {"roche", .1f, 0, 0},
    {"anneau", .16f, 1, 0}, {"flocon", .11f, 1, 1}, {"cristal", .13f, 0, 0}, {"croix", .11f, 1, 2}, {"lune", .15f, 1, 1}, {"spore", .06f, 0, 2}, {"graine", .08f, 0, 0},
    {"bambou", .2f, 0, 0}, {"fleur", .13f, 0, 1}, {"boulon", .08f, 0, 0}, {"engrenage", .13f, 0, 1}, {"vapeur", .15f, 0, 2}, {"lame", .22f, 1, 1}, {"yeux", .16f, 0, 2},
    {"griffe", .16f, 1, 1}, {"dent", .1f, 0, 0}, {"ame", .13f, 1, 2}, {"perle", .07f, 0, 2}, {"grelon", .08f, 0, 0}, {"gemme", .11f, 0, 0}};

/* ---------------------------------------------------------------- les gestes : combien de temps, et le chemin jusqu'à la cible */
enum { GC_PLACE, GC_COURSE, GC_LONG, GC_BOND, GC_PIQUE };       /* sur place ; il court à la cible ; il y reste plus longtemps ; il saute dessus ; il plonge du ciel */
enum { GE_MORSURE, GE_GRIFFE, GE_RAFALE, GE_POING, GE_CHARGE, GE_BOND, GE_ROULADE, GE_QUEUE, GE_PIQUE, GE_SOUFFLE, GE_LANCER, GE_SOL, GE_TOUPIE, GE_CANALISE,
       GE_GONFLE, GE_CHARME, GE_DANSE, GE_CALME, GE_MENACE, GE_N };
static const struct { const char *anim; float duree; int chemin; } GESTES3D[GE_N] = {
    {"attaque-morsure", 1.15f, GC_COURSE}, {"attaque-griffe", 1.1f, GC_COURSE}, {"attaque-rafale", 1.3f, GC_LONG}, {"attaque-poing", 1.15f, GC_COURSE}, {"attaque-charge", 1.1f, GC_COURSE},
    {"attaque-bond", 1.25f, GC_BOND}, {"attaque-roulade", 1.25f, GC_COURSE}, {"attaque-queue", 1.15f, GC_COURSE}, {"attaque-pique", 1.35f, GC_PIQUE}, {"attaque-souffle", 1.25f, GC_PLACE},
    {"attaque-lancer", 1.1f, GC_PLACE}, {"attaque-sol", 1.25f, GC_PLACE}, {"attaque-toupie", 1.25f, GC_PLACE}, {"attaque-canalise", 1.55f, GC_PLACE},
    {"statut-gonfle", 1.15f, GC_PLACE}, {"statut-charme", 1.15f, GC_PLACE}, {"statut-danse", 1.25f, GC_PLACE}, {"statut-calme", 1.25f, GC_PLACE}, {"statut-menace", 1.1f, GC_PLACE}};
#define GESTE_ECART .85f          /* il s'arrête à cette distance de la cible (m) */
static float gPas(float u, float a, float b) { float f = clampf((u - a) / (b - a), 0, 1); return f * f * (3 - 2 * f); }
/* le geste qui va à ce corps : chaque famille de squelette attaque avec ce qu'elle a (un poisson n'a pas de griffes : il donne un coup de queue) */
static int gestePourFamille(int g, const char *fam) {
    static const struct { const char *fam; signed char g[GE_N], naturel; } A[] = {      /* −1 : le geste lui va */
        /*              morsure griffe rafale poing charge bond roulade queue pique ... sol */
        {"bipede",     {-1, -1, -1, -1, -1, -1, -1, -1, GE_BOND, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_POING},
        {"quadrupede", {-1, -1, -1, GE_GRIFFE, -1, -1, -1, -1, GE_BOND, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_CHARGE},
        {"oiseau",     {-1, -1, -1, GE_PIQUE, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_PIQUE},
        {"dragon",     {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_GRIFFE},
        {"griffon",    {-1, -1, -1, GE_GRIFFE, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_PIQUE},
        {"slime",      {GE_BOND, GE_BOND, -1, GE_BOND, -1, -1, -1, GE_ROULADE, GE_BOND, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_BOND},
        {"poisson",    {-1, GE_QUEUE, GE_QUEUE, GE_QUEUE, -1, -1, GE_TOUPIE, -1, -1, -1, -1, GE_BOND, -1, -1, -1, -1, -1, -1, -1}, GE_QUEUE},
        {"serpent",    {-1, GE_QUEUE, GE_MORSURE, GE_QUEUE, -1, -1, -1, -1, GE_BOND, -1, -1, GE_BOND, -1, -1, -1, -1, -1, -1, -1}, GE_MORSURE},
        {"insecte",    {-1, -1, -1, GE_GRIFFE, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_CHARGE},
        {"tentacules", {GE_RAFALE, -1, -1, GE_RAFALE, -1, -1, GE_CHARGE, GE_GRIFFE, GE_BOND, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_RAFALE},
        {"fantome",    {-1, -1, -1, -1, -1, -1, GE_CHARGE, GE_GRIFFE, -1, -1, -1, GE_CANALISE, -1, -1, -1, -1, -1, -1, -1}, GE_GRIFFE},
        {"roulant",    {-1, -1, -1, -1, -1, GE_CHARGE, GE_CHARGE, GE_GRIFFE, GE_CHARGE, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, GE_CHARGE}};
    for (size_t i = 0; i < sizeof A / sizeof *A; i++) if (!strcmp(A[i].fam, fam)) return g < 0 || g >= GE_N ? A[i].naturel : A[i].g[g] >= 0 ? A[i].g[g] : g;
    return g < 0 || g >= GE_N ? GE_CHARGE : g;
}
/* où est le lanceur à l'instant u : de sa place (de) vers la cible (vers) et retour */
static V3 gesteChemin(int g, float u, V3 de, V3 vers) {
    int c = g >= 0 && g < GE_N ? GESTES3D[g].chemin : GC_PLACE;
    if (c == GC_PLACE || u <= 0 || u >= 1) return de;
    V3 d = vsub(vers, de); float l = vlen(d), k, y = 0; if (l < .01f) return de;
    V3 but = vadd(de, vmul(d, fmaxf(0, l - (c == GC_BOND ? .6f : GESTE_ECART)) / l));
    if (c == GC_BOND) { float a = clampf((u - .19f) / .29f, 0, 1); k = a; y = sinf(a * PI) * 1.5f; }
    else if (c == GC_PIQUE) {
        float m = gPas(u, .04f, .34f), p = clampf((u - .36f) / .13f, 0, 1); p *= p;
        k = -.1f * m * (1 - p) + p; y = 1.55f * m * (1 - p) + .15f * p * (1 - gPas(u, .52f, .6f));
    } else if (g == GE_CHARGE || g == GE_ROULADE) { k = clampf((u - .12f) / .36f, 0, 1); k *= k; }
    else k = gPas(u, .13f, .44f);
    float r0 = c == GC_LONG ? .77f : .62f, r = gPas(u, r0, .96f);
    if (r > 0) { k *= 1 - r; y += sinf(r * PI) * (c == GC_PIQUE ? .9f : .32f); }
    V3 p = vlerp(de, but, k); p.y += y;
    return p;
}

/* ---------------------------------------------------------------- lire les recettes */
static const char *animAttaque(const Attaque *a);        /* combat.h */
typedef struct { int geste, charge, vol, impact, forme, n, draine, sursoi; V3 c1, c2; float taille; int ok; } RecetteFx;
static RecetteFx RECFX[MAX_ATT]; static int RECFX_LUES, NRECFX;
static int nomIdx(const char *nom, const char *const *t, int n) { for (int i = 0; i < n; i++) if (!strcmp(t[i], nom)) return i; SDL_Log("effets3d.json : « %s » inconnu", nom); return -1; }
static void recettesFxCharger(void) {
    if (RECFX_LUES) return;
    RECFX_LUES = 1; NRECFX = 0; memset(RECFX, 0, sizeof RECFX);
    cJSON *j = lireJSON("effets3d.json"), *o;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "attaques")) {
        int a = attIdx(jstr(o, "id", "")); if (a < 0) continue;
        if (strcmp(jstr(o, "anim", ATT[a].anim), ATT[a].anim)) continue;           /* l'effet choisi dans l'atelier passe avant */
        RecetteFx r; memset(&r, 0, sizeof r); const char *g = jstr(o, "geste", "naturel"), *f = jstr(o, "forme", "etoile");
        r.geste = -1; for (int i = 0; i < GE_N; i++) if (!strcmp(GESTES3D[i].anim, g)) r.geste = i;
        r.charge = nomIdx(jstr(o, "charge", "rien"), CH_NOMS, CH_N); r.vol = nomIdx(jstr(o, "vol", "rien"), VO_NOMS, VO_N); r.impact = nomIdx(jstr(o, "impact", "rien"), IM_NOMS, IM_N);
        r.forme = -1; for (int i = 0; i < FO_N; i++) if (!strcmp(FORMES3D[i].nom, f)) r.forme = i;
        if (r.charge < 0 || r.vol < 0 || r.impact < 0 || r.forme < 0 || (r.geste < 0 && strcmp(g, "naturel"))) { SDL_Log("effets3d.json : recette de %s illisible", ATT[a].id); continue; }
        r.c1 = couleurHex(jstr(o, "c1", "#ffffff")); r.c2 = couleurHex(jstr(o, "c2", "#ffffff"));
        r.n = (int)clampf((float)jnum(o, "n", 10), 1, 28); r.taille = clampf((float)jnum(o, "taille", 1), .3f, 3) * (.95f + ATT[a].puissance / 260.f);
        r.draine = !strcmp(ATT[a].effet, "draine"); r.sursoi = effetSurSoi(effetPour(&ATT[a])); r.ok = 1;
        RECFX[a] = r; NRECFX++;
    }
    cJSON_Delete(j);
}
static const RecetteFx *recettePour(int a) { recettesFxCharger(); return a >= 0 && a < NATT && RECFX[a].ok ? &RECFX[a] : NULL; }
/* le geste d'une attaque pour ce corps ; sans recette : d'après l'ancienne règle (de loin, de près, statut) et sa famille */
static int gesteAttaque(int a, const char *fam) {
    const RecetteFx *r = recettePour(a);
    if (r) return gestePourFamille(r->geste, fam);
    if (a < 0) return gestePourFamille(-1, fam);
    const char *v = animAttaque(&ATT[a]); int h = 0; for (const char *c = ATT[a].id; *c; c++) h = h * 31 + (unsigned char)*c; h &= 0xffff;
    if (!strcmp(v, "attaque-statut")) return GE_GONFLE + h % 5;
    if (!strcmp(v, "attaque-distance")) { static const int L[3] = {GE_SOUFFLE, GE_LANCER, GE_CANALISE}; return ATT[a].puissance >= 90 ? GE_CANALISE : L[h % 2]; }
    return h % 3 ? gestePourFamille(-1, fam) : gestePourFamille(h % GE_SOUFFLE, fam);
}

/* ---------------------------------------------------------------- les maillages */
enum { LU_HALO, LU_ANNEAU, LU_TRAIT, LU_COMETE, LU_COLONNE, LU_CERCLE, LU_N };      /* de la lumière : du blanc au noir, ajoutée à l'image */
static Mesh FOM[FO_N], LUM[LU_N];
static void lPoint(Constr *c, float x, float y, float z, float k) { cPointT(c, v3(x, y, z), v3(0, 0, 1), v3(k, k, k), 1, 0, 0, -1); }
static void lQuad(Constr *c, const float a[4], const float b[4], const float d[4], const float e[4]) {   /* x, y, z, lumière */
    const float *q[6] = {a, b, d, a, d, e}; for (int i = 0; i < 6; i++) lPoint(c, q[i][0], q[i][1], q[i][2], q[i][3]);
}
/* un anneau de lumière entre deux rayons */
static void lCouronne(Constr *c, float r0, float k0, float r1, float k1, int seg, int plat) {
    for (int i = 0; i < seg; i++) { float a = 2 * PI * i / seg, b = 2 * PI * (i + 1) / seg, q[4][4];
        for (int k = 0; k < 4; k++) { float t = k == 0 || k == 1 ? a : b, r = k == 0 || k == 3 ? r0 : r1, x = sinf(t) * r, y = cosf(t) * r;
            q[k][0] = x; q[k][1] = plat ? 0 : y; q[k][2] = plat ? y : 0; q[k][3] = k == 0 || k == 3 ? k0 : k1; }
        lQuad(c, q[0], q[1], q[2], q[3]); }
}
/* une plaque découpée (vue de face, en étoile autour de son centre), des deux côtés */
static void cPlaque(Constr *c, const float (*p)[2], int n, float ep, float bombe, float lum) {
    V3 b = v3(1, 1, 1), av = v3(0, 0, ep + bombe), ar = v3(0, 0, -ep - bombe);
    for (int i = 0; i < n; i++) { const float *q = p[i], *s = p[(i + 1) % n];
        V3 a = v3(q[0], q[1], ep), d = v3(s[0], s[1], ep), a2 = v3(q[0], q[1], -ep), d2 = v3(s[0], s[1], -ep);
        cTri(c, av, a, d, b, lum); cTri(c, ar, d2, a2, b, lum); cQuad(c, a, a2, d2, d, b, lum); }
}
/* un croissant (lune, lame, griffe) : ouv = l'ouverture, creux = le rayon intérieur au milieu */
static void cCroissant(Constr *c, float ouv, float creux, float ep, float lum) {
    V3 b = v3(1, 1, 1); int n = 10;
    for (int i = 0; i < n; i++) { V3 o[2], d[2];
        for (int k = 0; k < 2; k++) { float a = -ouv + 2 * ouv * (i + k) / n, r = 1 - (1 - creux) * cosf(a / ouv * PI / 2); o[k] = v3(sinf(a), cosf(a), 0); d[k] = v3(sinf(a) * r, cosf(a) * r, 0); }
        V3 z = v3(0, 0, ep), mo = vlerp(o[0], d[0], .5f), mp = vlerp(o[1], d[1], .5f);
        for (int s = -1; s <= 1; s += 2) { V3 h = vmul(z, (float)s), m0 = vadd(mo, h), m1 = vadd(mp, h);
            if (s > 0) { cQuad(c, m0, m1, o[1], o[0], b, lum); cQuad(c, d[0], d[1], m1, m0, b, lum); } else { cQuad(c, o[0], o[1], m1, m0, b, lum); cQuad(c, m0, m1, d[1], d[0], b, lum); } } }
}
static void attaquesInit(void) {
    Constr c = {0}; V3 b = v3(1, 1, 1); M4 I = m4id();
#define F(i) FOM[i] = envoyer(&c)
#define T(px, py, pz, rx, ry, rz, tx, ty, tz) transfo(v3(px, py, pz), v3(rx, ry, rz), v3(tx, ty, tz))
    { float p[10][2]; for (int i = 0; i < 10; i++) { float a = i * PI / 5, r = i & 1 ? .48f : 1; p[i][0] = sinf(a) * r; p[i][1] = cosf(a) * r; } cPlaque(&c, p, 10, .06f, .18f, 1); F(FO_ETOILE); }
    { float p[16][2]; for (int i = 0; i < 16; i++) { float a = -i * 2 * PI / 16, s = sinf(a); p[i][0] = s * s * s; p[i][1] = (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 16; } 
      float q[16][2]; for (int i = 0; i < 16; i++) { q[i][0] = p[15 - i][0]; q[i][1] = p[15 - i][1]; } cPlaque(&c, q[1][0] > q[0][0] ? q : p, 16, .1f, .22f, .9f); F(FO_COEUR); }
    { static const float p[8][2] = {{0, 1}, {.3f, .55f}, {.4f, .1f}, {.25f, -.4f}, {.04f, -1}, {-.25f, -.4f}, {-.4f, .1f}, {-.3f, .55f}}; cPlaque(&c, p, 8, .015f, .1f, .25f); F(FO_FEUILLE); }
    cTronc(&c, T(0, .45f, 0, 0, 0, 0, 1, .9f, 1), .75f, 0, b, 1, 4); cTronc(&c, T(0, -.45f, 0, 180, 0, 0, 1, .9f, 1), .75f, 0, b, 1, 4); F(FO_BRAISE);
    cSphere(&c, T(0, -.45f, 0, 0, 0, 0, .52f, .5f, .52f), b, 1, 7, 4); cTronc(&c, T(0, .35f, 0, 0, 0, 0, 1, 1.35f, 1), .47f, 0, b, 1, 7); F(FO_FLAMME);
    cTronc(&c, T(0, -.3f, 0, 0, 0, 0, 1, 1.4f, 1), .3f, .13f, b, .1f, 6); cTronc(&c, T(.08f, .66f, 0, 0, 0, -14, 1, .7f, 1), .14f, 0, b, .1f, 6); F(FO_EPINE);
    { static const float p[7][2] = {{0, .7f}, {.32f, 1}, {.6f, .55f}, {.45f, -.2f}, {0, -1}, {-.45f, -.2f}, {-.4f, .75f}}; cPlaque(&c, p, 7, .02f, .12f, .35f); F(FO_PETALE); }
    cSphere(&c, I, b, .45f, 10, 7); F(FO_BULLE);
    cSphere(&c, T(0, -.35f, 0, 0, 0, 0, .55f, .55f, .55f), b, .5f, 8, 5); cTronc(&c, T(0, .4f, 0, 0, 0, 0, 1, 1.1f, 1), .47f, 0, b, .5f, 8); F(FO_GOUTTE);
    { static const float p[10][2] = {{0, 1}, {.2f, .75f}, {.3f, .3f}, {.18f, .1f}, {.28f, -.1f}, {.1f, -.55f}, {-.12f, -.5f}, {-.24f, 0}, {-.26f, .5f}, {-.14f, .85f}};
      cPlaque(&c, p, 10, .015f, .08f, .4f); cBoite(&c, T(0, -.7f, 0, 0, 0, 0, .035f, .34f, .035f), b, .4f); F(FO_PLUME); }
    cBoite(&c, T(0, 0, 0, 0, 0, 0, .09f, 1, .09f), b, 1); F(FO_TRAIT);
    { static const float p[2][3][2] = {{{-.1f, 1}, {-.45f, -.12f}, {.1f, .1f}}, {{.1f, -1}, {.45f, .12f}, {-.1f, -.1f}}};
      for (int k = 0; k < 2; k++) for (int s = 0; s < 2; s++) { float z = s ? -.08f : .08f; V3 a = v3(p[k][0][0], p[k][0][1], 0), d = v3(p[k][1][0], p[k][1][1], z), e = v3(p[k][2][0], p[k][2][1], z);
          cTri(&c, a, d, e, b, 1); cTri(&c, a, e, d, b, 1); }
      F(FO_ECLAIR); }
    cSphere(&c, T(-.35f, -.7f, 0, 0, 0, 20, .36f, .27f, .2f), b, 1, 7, 4); cBoite(&c, T(-.03f, .1f, 0, 0, 0, 0, .06f, .82f, .06f), b, 1); cBoite(&c, T(.24f, .72f, 0, 0, 0, -35, .3f, .13f, .05f), b, 1); F(FO_NOTE);
    cSphere(&c, T(0, 0, 0, 20, 30, 10, 1, .78f, .88f), b, .05f, 6, 4); F(FO_ROCHE);
    for (int i = 0; i < 14; i++) { float a = i * 2 * PI / 14; cBoite(&c, m4mul(m4rotZ(a), T(0, .88f, 0, 0, 0, 0, .21f, .1f, .1f)), b, 1); } F(FO_ANNEAU);
    for (int i = 0; i < 3; i++) { M4 r = m4rotZ(i * PI / 3); cBoite(&c, m4mul(r, T(0, 0, 0, 0, 0, 0, .07f, 1, .06f)), b, 1);
        for (int s = -1; s <= 1; s += 2) for (int k = -1; k <= 1; k += 2) cBoite(&c, m4mul(r, T(k * .17f, s * .66f, 0, 0, 0, -s * k * 48.f, .05f, .22f, .05f)), b, 1); } F(FO_FLOCON);
    cTronc(&c, T(0, .4f, 0, 0, 0, 0, 1, 1.2f, 1), .36f, 0, b, .45f, 6); cTronc(&c, T(0, -.55f, 0, 180, 0, 0, 1, .7f, 1), .36f, 0, b, .45f, 6); F(FO_CRISTAL);
    cBoite(&c, T(0, 0, 0, 0, 0, 0, .3f, 1, .2f), b, 1); cBoite(&c, T(0, 0, 0, 0, 0, 0, 1, .3f, .19f), b, 1); F(FO_CROIX);
    cCroissant(&c, 2.3f, .35f, .12f, 1); F(FO_LUNE);
    cSphere(&c, I, b, .5f, 7, 4); F(FO_SPORE);
    cSphere(&c, T(0, 0, 0, 0, 0, 0, .6f, 1, .5f), b, .15f, 7, 5); F(FO_GRAINE);
    for (int i = 0; i < 3; i++) { cTronc(&c, T(0, -.66f + i * .66f, 0, 0, 0, 0, 1, .62f, 1), .15f, .15f, b, .1f, 8); cTronc(&c, T(0, -.33f + i * .66f, 0, 0, 0, 0, 1, .07f, 1), .19f, .19f, vmul(b, .8f), .1f, 8); } F(FO_BAMBOU);
    for (int i = 0; i < 5; i++) { float a = i * 2 * PI / 5; cSphere(&c, m4mul(m4rotZ(a), T(0, .58f, 0, 0, 0, 0, .34f, .42f, .13f)), b, .35f, 7, 4); } cSphere(&c, T(0, 0, .06f, 0, 0, 0, .3f, .3f, .2f), v3(1, .85f, .3f), .5f, 7, 4); F(FO_FLEUR);
    cTronc(&c, T(0, .5f, 0, 0, 0, 0, 1, .5f, 1), .8f, .8f, b, .1f, 6); cTronc(&c, T(0, -.35f, 0, 0, 0, 0, 1, 1.2f, 1), .4f, .4f, vmul(b, .85f), .1f, 8); F(FO_BOULON);
    { float p[32][2]; for (int i = 0; i < 32; i++) { float a = (i + .5f) * 2 * PI / 32, r = (i / 2) & 1 ? .74f : 1; p[i][0] = sinf(a) * r; p[i][1] = cosf(a) * r; } cPlaque(&c, p, 32, .14f, 0, .1f);
      cTronc(&c, T(0, 0, 0, 90, 0, 0, 1, .4f, 1), .3f, .3f, vmul(b, .55f), .1f, 8); F(FO_ENGRENAGE); }
    cSphere(&c, T(-.35f, 0, 0, 0, 0, 0, .6f, .55f, .55f), b, .5f, 7, 5); cSphere(&c, T(.35f, .1f, .1f, 0, 0, 0, .62f, .6f, .55f), b, .5f, 7, 5); cSphere(&c, T(0, .35f, 0, 0, 0, 0, .55f, .5f, .5f), b, .5f, 7, 5); F(FO_VAPEUR);
    cCroissant(&c, 1.25f, .68f, .06f, 1); F(FO_LAME);
    cSphere(&c, T(0, 0, 0, 0, 0, 0, 1, .58f, .3f), b, .9f, 10, 6); cSphere(&c, T(0, 0, .22f, 0, 0, 0, .34f, .48f, .16f), v3(.12f, .05f, .16f), .9f, 8, 5); cSphere(&c, T(.12f, .16f, .38f, 0, 0, 0, .09f, .1f, .05f), b, 1, 5, 3); F(FO_YEUX);
    cCroissant(&c, .95f, .8f, .06f, 1); F(FO_GRIFFE);
    cTronc(&c, T(0, 0, 0, 0, 0, 0, 1, 2, .8f), .42f, 0, b, .5f, 6); F(FO_DENT);
    cSphere(&c, T(0, .3f, 0, 0, 0, 0, .6f, .6f, .5f), b, 1, 8, 5); cTronc(&c, T(.12f, -.5f, 0, 180, 0, 14, 1, 1.1f, .8f), .5f, 0, b, 1, 7);
    for (int s = -1; s <= 1; s += 2) cSphere(&c, T(s * .22f, .36f, .42f, 0, 0, 0, .1f, .16f, .1f), v3(.1f, .05f, .2f), 1, 5, 3); F(FO_AME);
    cSphere(&c, I, b, .3f, 9, 6); F(FO_PERLE);
    cSphere(&c, T(0, 0, 0, 10, 0, 25, 1, .85f, .9f), b, .4f, 6, 4); F(FO_GRELON);
    cTronc(&c, T(0, .45f, 0, 0, 0, 0, 1, .4f, 1), 1, .55f, b, .4f, 6); cTronc(&c, T(0, -.35f, 0, 180, 0, 0, 1, 1.2f, 1), 1, 0, b, .4f, 6); F(FO_GEMME);
#undef F
#undef T
    /* la lumière */
    lCouronne(&c, 0, 1, .22f, .62f, 14, 0); lCouronne(&c, .22f, .62f, .5f, .2f, 14, 0); lCouronne(&c, .5f, .2f, 1, 0, 14, 0); LUM[LU_HALO] = envoyer(&c);
    lCouronne(&c, .66f, 0, .88f, 1, 24, 0); lCouronne(&c, .88f, 1, 1, 0, 24, 0); LUM[LU_ANNEAU] = envoyer(&c);
    { static const float Y[2][4] = {{-1, -.6f, .6f, 1}, {-1, -.1f, .8f, 1}}, K[2][4] = {{0, 1, 1, 0}, {0, .4f, 1, 0}};
      for (int q = 0; q < 2; q++) { for (int j = 0; j < 3; j++) for (int s = -1; s <= 1; s += 2) {
            float a[4] = {0, Y[q][j], 0, K[q][j]}, d[4] = {(float)s, Y[q][j], 0, 0}, e[4] = {(float)s, Y[q][j + 1], 0, 0}, f[4] = {0, Y[q][j + 1], 0, K[q][j + 1]}; lQuad(&c, a, d, e, f); }
          LUM[LU_TRAIT + q] = envoyer(&c); } }
    { static const float CX[5] = {-1, -.5f, 0, .5f, 1}, KX[5] = {0, .55f, 1, .55f, 0}, CY[4] = {-.12f, .08f, .4f, 1}, KY[4] = {0, 1, .5f, 0};      /* une colonne qui s'éteint sur les bords et vers le haut */
      for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) { float q[4][4]; for (int k = 0; k < 4; k++) { int x = i + (k == 1 || k == 2), y = j + (k > 1); q[k][0] = CX[x]; q[k][1] = CY[y]; q[k][2] = 0; q[k][3] = KX[x] * KY[y]; } lQuad(&c, q[0], q[1], q[2], q[3]); } }
    LUM[LU_COLONNE] = envoyer(&c);
    /* un cercle magique, à plat : deux anneaux, une étoile à six branches, des petits ronds */
    lCouronne(&c, .93f, 1, 1, .5f, 32, 1); lCouronne(&c, .74f, .9f, .78f, .9f, 32, 1);
    for (int i = 0; i < 6; i++) { float a0 = i * PI / 3, a1 = a0 + 2 * PI / 3; V3 p = v3(sinf(a0) * .76f, 0, cosf(a0) * .76f), q = v3(sinf(a1) * .76f, 0, cosf(a1) * .76f), n = vmul(vnorm(vcross(vsub(q, p), v3(0, 1, 0))), .02f);
        float a[4] = {p.x - n.x, 0, p.z - n.z, .8f}, d[4] = {p.x + n.x, 0, p.z + n.z, .8f}, e[4] = {q.x + n.x, 0, q.z + n.z, .8f}, f[4] = {q.x - n.x, 0, q.z - n.z, .8f}; lQuad(&c, a, d, e, f);
        for (int k = 0; k < 6; k++) { float b0 = k * PI / 3, b1 = b0 + PI / 3, cx = sinf(a0 + PI / 6) * .855f, cz = cosf(a0 + PI / 6) * .855f; lPoint(&c, cx, 0, cz, 1); lPoint(&c, cx + sinf(b0) * .05f, 0, cz + cosf(b0) * .05f, .6f); lPoint(&c, cx + sinf(b1) * .05f, 0, cz + cosf(b1) * .05f, .6f); } }
    LUM[LU_CERCLE] = envoyer(&c);
}

/* ---------------------------------------------------------------- dessiner : la lumière (ajoutée), les pièces */
static int AL_MODE;            /* 0 : rien de posé, 1 : lumière, 2 : pièces */
static void alMode(int m) {
    if (m == AL_MODE) return;
    AL_MODE = m; glUseProgram(P3); glUniform1f(U3.brut, m == 1); glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, m == 1 ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
    if (m == 1) { glDisable(GL_CULL_FACE); glDepthMask(GL_FALSE); } else { glEnable(GL_CULL_FACE); glDepthMask(GL_TRUE); }
}
static void alFin(void) { alMode(2); AL_MODE = 0; glDisable(GL_BLEND); glDepthMask(GL_TRUE); }
static M4 m4axe(V3 x, V3 y, V3 z, V3 p) { M4 m = m4id(); m.m[0] = x.x; m.m[1] = x.y; m.m[2] = x.z; m.m[4] = y.x; m.m[5] = y.y; m.m[6] = y.z; m.m[8] = z.x; m.m[9] = z.y; m.m[10] = z.z; m.m[12] = p.x; m.m[13] = p.y; m.m[14] = p.z; return m; }
/* face à la caméra */
static M4 m4face(V3 p, float tour, float sx, float sy) {
    V3 z = vnorm(vsub(CAM, p)), x = vnorm(vcross(v3(0, 1, 0), z)), y = vcross(z, x); float c = cosf(tour), s = sinf(tour);
    V3 x2 = vadd(vmul(x, c), vmul(y, s)), y2 = vsub(vmul(y, c), vmul(x, s));
    return m4axe(vmul(x2, sx), vmul(y2, sy), vmul(z, (sx + sy) / 2), p);
}
static void lu(int m, V3 p, float sx, float sy, float tour, V3 c, float a) { if (a <= .01f || sx <= 0) return; alMode(1); dessiner(&LUM[m], m4face(p, tour, sx, sy), c.x, c.y, c.z, a); }
/* une lueur ronde ; avancée vers la caméra de son rayon (à la même taille à l'écran), pour que le sol ne la coupe pas net */
static void luHalo(V3 p, float r, V3 c, float a) { V3 z = vsub(CAM, p); float d = vlen(z), q = fminf(r, d * .4f); if (d < .1f || r <= 0) return; r *= (d - q) / d; lu(LU_HALO, vadd(p, vmul(z, q / d)), r, r, 0, c, a); }
/* à plat sur le sol (cercle, onde) ou debout (colonne) */
static void luSol(int m, V3 p, float r, float h, float tour, V3 c, float a) {
    if (a <= .01f || r <= 0) return;
    alMode(1);
    if (m == LU_COLONNE) { V3 z = v3(CAM.x - p.x, 0, CAM.z - p.z); z = vnorm(z); r *= 1.35f * (1 + .06f * sinf(tour * 9)); dessiner(&LUM[m], m4axe(v3(z.z * r, 0, -z.x * r), v3(0, h * 1.15f, 0), z, p), c.x, c.y, c.z, a); return; }
    dessiner(&LUM[m], m4mul(m4trans(p), m4mul(m4rotY(tour), m == LU_ANNEAU || m == LU_HALO ? m4mul(m4rotX(-PI / 2), m4echelle(v3(r, r, r))) : m4echelle(v3(r, h, r)))), c.x, c.y, c.z, a);
}
/* un trait de lumière de a vers b (m : LU_TRAIT, ou LU_COMETE : la tête en b) */
static void luTrait(int m, V3 a, V3 b, float larg, V3 c, float al) {
    V3 y = vsub(b, a), p = vlerp(a, b, .5f); if (al <= .01f || vlen(y) < 1e-3f) return;
    V3 x = vnorm(vcross(y, vsub(CAM, p)));
    alMode(1); dessiner(&LUM[m], m4axe(vmul(x, larg), vmul(y, .5f), vmul(vnorm(vcross(x, y)), larg), p), c.x, c.y, c.z, al);
}
/* un éclair en zigzag de a à b (deux traits par morceau : la lueur et le cœur blanc) */
static void luZigzag(V3 a, V3 b, int n, float amp, int graine, float larg, V3 c, float al) {
    V3 p = a, d = vsub(b, a), s1 = vnorm(vcross(d, v3(.3f, 1, .2f))), s2 = vnorm(vcross(d, s1));
    for (int i = 1; i <= n; i++) {
        V3 q = vlerp(a, b, (float)i / n); if (i < n) q = vadd(q, vadd(vmul(s1, (hs(i, graine) - .5f) * 2 * amp), vmul(s2, (hs(i + 40, graine) - .5f) * 2 * amp)));
        V3 e = vmul(vsub(q, p), .12f); luTrait(LU_TRAIT, vsub(p, e), vadd(q, e), larg * 2.6f, c, al * .7f); luTrait(LU_TRAIT, vsub(p, e), vadd(q, e), larg, v3(1, 1, .96f), al); p = q;
    }
}
/* la scène d'une attaque en cours */
static struct { const RecetteFx *r; float u, k; V3 de, vers, corps, dir, lat, c1, c2, sol, solV; float cap; int geste, n, img; } X;
static float ta(int i, int k) { return hachef(i, k, 57); }                              /* un hasard fixe par pièce, de 0 à 1 */
static V3 rond(V3 o, float a, float r, float y) { return v3(o.x + cosf(a) * r, o.y + y, o.z + sinf(a) * r); }
static V3 suiv(V3 o, float d, float l, float y) { return vadd(o, v3(X.dir.x * d + X.lat.x * l, y, X.dir.z * d + X.lat.z * l)); }   /* d vers la cible, l sur le côté */
static V3 couleurI(int i) { return i & 1 ? X.c2 : X.c1; }
/* une pièce de la recette ; k : sa taille, tour : sa rotation */
static void piece(int i, V3 p, float k, float tour, float a) {
    int f = X.r->forme; float t = FORMES3D[f].taille * k * X.k * (.8f + .4f * ta(i, 9)); V3 c = couleurI(i);
    if (a <= .02f || t <= .002f) return;
    if (FORMES3D[f].brille && !(i & 1)) luHalo(p, t * 2.4f, X.c1, a * .45f);
    alMode(2); if (f == FO_BULLE || f == FO_VAPEUR || f == FO_SPORE) a *= .62f;
    glDepthMask(a > .97f);
    M4 m = FORMES3D[f].tenue == 1 ? m4face(p, tour, t, t) : FORMES3D[f].tenue == 2 ? m4face(p, sinf(tour) * .3f, t, t) : m4mul(m4trans(p), m4mul(m4rotY(tour * 1.3f + i), m4mul(m4rotZ(tour + i * 2.1f), m4mul(m4rotX(tour * .7f), m4echelle(v3(t, t, t))))));
    float g = FORMES3D[f].brille ? 1.15f : 1; dessiner(&FOM[f], m, c.x * g, c.y * g, c.z * g, a); glDepthMask(GL_TRUE);
}
/* une pièce pointée dans une direction (salves, dents, pointes) */
static void pieceVers(int f, V3 p, V3 dir, float t, V3 c, float a) {
    if (a <= .02f || t <= .002f) return;
    V3 y = vnorm(dir), x = vnorm(vcross(y, fabsf(y.y) > .95f ? v3(1, 0, 0) : v3(0, 1, 0))), z = vcross(x, y);
    alMode(2); glDepthMask(a > .97f); dessiner(&FOM[f], m4axe(vmul(x, t), vmul(y, t), vmul(z, t), p), c.x, c.y, c.z, a); glDepthMask(GL_TRUE);
}
/* un petit nuage opaque (poussière, fumée, ombre) */
static void bouffee(V3 p, float r, V3 c, float a) { if (a <= .02f || r <= 0) return; alMode(2); glDepthMask(GL_FALSE); dessiner(&FOM[FO_SPORE], m4mul(m4trans(p), m4echelle(v3(r, r * .85f, r))), c.x, c.y, c.z, a); glDepthMask(GL_TRUE); }
static int estPointu(int f) { return f == FO_EPINE || f == FO_CRISTAL || f == FO_TRAIT || f == FO_BAMBOU || f == FO_DENT || f == FO_GOUTTE || f == FO_PLUME || f == FO_FEUILLE || f == FO_BOULON; }

/* ---- 1. la préparation (u de 0 à .36) ---- */
static void chargeDessiner(int ch) {
    float t = fenetre(X.u, 0, .36f), f = bosse(t); if (t <= 0 || t >= 1) return;
    V3 o = X.corps, s = v3(o.x, X.sol.y + .03f, o.z);
    switch (ch) {
    case CH_ASPIRE: for (int i = 0; i < 16; i++) { float q = fmodf(t * 1.6f + ta(i, 1), 1), r = (1 - q) * 1.3f + .12f; V3 d = vnorm(v3(ta(i, 2) - .5f, ta(i, 3) - .35f, ta(i, 4) - .5f)), p = vadd(o, vmul(d, r));
            luTrait(LU_COMETE, vadd(p, vmul(d, .3f * r)), p, .035f, couleurI(i), f * q); }
        luHalo(vadd(o, vmul(X.dir, .35f)), .15f + t * .4f, X.c1, f * .9f); break;
    case CH_HALO: { V3 p = vadd(o, vadd(vmul(X.dir, .45f), v3(0, .25f, 0))); float r = t * .42f * X.k * (1 + .08f * sinf(X.u * 90));
        luHalo(p, r * 2.4f, X.c1, f); luHalo(p, r, v3(1, 1, 1), f * .9f); luHalo(o, .9f, X.c2, f * .35f); for (int i = 0; i < 6; i++) { float a = i * PI / 3 + t * 9; luHalo(rond(p, a, r * 1.4f, sinf(a * 2) * r * .5f), .08f, X.c2, f); } break; }
    case CH_CERCLE: luSol(LU_CERCLE, s, .95f * gPas(t, 0, .3f), 1, X.u * 5, X.c1, f); luSol(LU_CERCLE, vadd(s, v3(0, .04f, 0)), .55f * gPas(t, .1f, .4f), 1, -X.u * 8, X.c2, f * .8f); luSol(LU_COLONNE, s, .9f, 1.1f * t, 0, X.c1, f * .3f);
        for (int i = 0; i < 9; i++) { float q = fmodf(t * 1.4f + ta(i, 1), 1); luHalo(rond(s, i * .7f + 1, .75f, q * 1.5f), .07f, couleurI(i), f * (1 - q)); } break;
    case CH_AURA: luHalo(o, 1.05f, X.c1, f * .55f); luSol(LU_COLONNE, s, .62f, 1.5f * t + .4f, X.u * 6, X.c1, f * .55f); luSol(LU_COLONNE, s, .45f, 1.1f * t + .3f, -X.u * 6, X.c2, f * .5f);
        for (int i = 0; i < 8; i++) { float q = fmodf(t * 2 + ta(i, 1), 1); piece(i, rond(s, i * .785f + q, .55f, q * 1.3f), .6f * (1 - q * .5f), q * 5, f * (1 - q)); } break;
    case CH_ECLAIRS: for (int i = 0; i < 4; i++) { int g = X.img * 7 + i; V3 a = vadd(o, vmul(v3(ta(g, 1) - .5f, ta(g, 2) - .5f, ta(g, 3) - .5f), 1.1f)), b = vadd(o, vmul(v3(ta(g, 4) - .5f, ta(g, 5) - .4f, ta(g, 6) - .5f), 1.3f)); luZigzag(a, b, 3, .12f, g, .02f, X.c1, f); }
        luHalo(o, .85f, X.c1, f * .4f); break;
    case CH_POUSSIERE: for (int i = 0; i < 9; i++) { float q = clampf(t * 1.3f - ta(i, 1) * .3f, 0, 1); bouffee(rond(s, i * .7f, .25f + q * .55f, .05f + q * .18f), .07f + q * .12f, v3(.86f, .78f, .64f), .55f * bosse(q)); } break;
    case CH_ECLAT: { V3 p = vadd(o, v3(0, .35f, 0)); p = vadd(p, vmul(vnorm(vsub(CAM, p)), .5f)); float g = bosse(fenetre(t, .3f, .9f)); lu(LU_TRAIT, p, .05f, .55f * g, .3f + t, X.c2, g); lu(LU_TRAIT, p, .05f, .55f * g, .3f + t + PI / 2, X.c2, g); luHalo(p, .4f * g, X.c1, g); break; }
    case CH_ORBITE: for (int i = 0; i < 7; i++) { float a = i * 2 * PI / 7 + t * t * 14; piece(i, rond(o, a, .85f - .35f * t, .25f * sinf(a * 2 + i) + t * .3f), .8f, a, f * 1.4f > 1 ? 1 : f * 1.4f); } luHalo(o, .7f, X.c1, f * .3f); break;
    case CH_COURONNE: for (int i = 0; i < 12; i++) { float a = i * PI / 6; V3 p = rond(s, a, .3f + t * .5f, bosse(t) * .8f); pieceVers(FO_GOUTTE, p, v3(0, 1, 0), .07f, couleurI(i), .9f); } luSol(LU_ANNEAU, s, .4f + t * .8f, 1, 0, X.c1, 1 - t); break;
    case CH_LUNE: { V3 p = vadd(o, v3(0, 1.35f + .1f * t, 0)); luHalo(p, 1.1f, X.c1, f * .7f); alMode(2); dessiner(&FOM[FO_LUNE], m4face(p, .5f, .36f * f, .36f * f), 1.1f, 1.08f, .9f, 1); break; }
    case CH_COEURS: for (int i = 0; i < 6; i++) { float q = clampf(t * 1.5f - i * .08f, 0, 1); if (q <= 0) continue; V3 p = rond(o, i * 1.05f, .45f, q * .8f); alMode(2); float z = .12f * bosse(q); if (z > .002f) dessiner(&FOM[FO_COEUR], m4face(p, sinf(q * 6 + i) * .3f, z, z), X.c1.x * 1.1f, X.c1.y * 1.1f, X.c1.z * 1.1f, 1); } break;
    case CH_NUAGE: for (int i = 0; i < 10; i++) { float a = i * .63f + t * 3; bouffee(rond(o, a, .55f, .35f * sinf(i * 2.f) + .1f), .24f * f, vlerp(X.c1, X.c2, ta(i, 3) * .5f), .5f * f); } break;
    case CH_OMBRE: alMode(2); glDepthMask(GL_FALSE); dessiner(&OMBRE, m4mul(m4trans(s), m4echelle(v3(1.1f * f, 1, 1.1f * f))), X.c1.x * .3f, X.c1.y * .3f, X.c1.z * .3f, .75f); glDepthMask(GL_TRUE);
        for (int i = 0; i < 8; i++) { float q = fmodf(t * 1.5f + ta(i, 1), 1); V3 p = rond(s, i * .785f, .7f - q * .3f, q * .9f); luTrait(LU_COMETE, vadd(p, v3(0, -.35f, 0)), p, .06f, X.c1, f * (1 - q)); } break;
    case CH_CRISTAUX: for (int i = 0; i < 6; i++) { float a = i * PI / 3 + .3f; pieceVers(FO_CRISTAL, rond(s, a, .62f, .22f * f), v3(cosf(a) * .35f, 1, sinf(a) * .35f), .3f * gPas(t, i * .06f, .3f + i * .06f) * (1 - gPas(t, .85f, 1)), couleurI(i), .9f); } luHalo(o, .8f, X.c1, f * .4f); break;
    }
}

/* ---- 2. le trajet (le départ vers .3, l'arrivée à .5) ---- */
static void volDessiner(int vo) {
    float u = X.u; V3 de = vadd(X.de, vadd(vmul(X.dir, .4f), v3(0, .1f, 0))), vers = X.vers; int n = X.n;
    float av = fenetre(u, .3f, .5f), fin = 1 - fenetre(u, .5f, .62f);
    switch (vo) {
    case VO_SILLAGE: {   /* ce qu'il laisse derrière lui en fonçant */
        if (u < .1f || u > .66f) break;
        float f = bosse(fenetre(u, .1f, .66f));
        for (int i = 1; i <= 9; i++) { V3 a = gesteChemin(X.geste, u - i * .016f, X.de, X.vers), b = gesteChemin(X.geste, u - (i - 1) * .016f, X.de, X.vers); if (vlen(vsub(a, b)) < .02f) continue;
            float g = 1 - i / 10.f; for (int k = -1; k <= 1; k++) { V3 o = v3(X.lat.x * k * .22f, k * .16f + .05f, X.lat.z * k * .22f); luTrait(LU_TRAIT, vadd(a, o), vadd(b, o), .1f * g, k ? X.c2 : X.c1, f * g * .8f); }
            piece(i, vadd(a, v3((ta(i, X.img / 2) - .5f) * .5f, (ta(i, X.img / 2 + 9) - .4f) * .5f, (ta(i, X.img / 2 + 20) - .5f) * .5f)), .75f * g, u * 20 + i, f); }
        break; }
    case VO_JET:         /* un souffle : un cône qui s'élargit */
        for (int i = 0; i < n + 8; i++) { float t = fenetre(u, .28f + i * .012f, .5f + i * .012f); if (t <= 0 || t >= 1) continue; float a = ta(i, 1) * 2 * PI, r = (.06f + t * .42f) * sqrtf(ta(i, 2)); V3 p = vlerp(de, vers, t); p = vadd(p, vadd(vmul(X.lat, cosf(a) * r), v3(0, sinf(a) * r, 0)));
            luHalo(p, (.14f + t * .3f) * X.k, i % 3 ? X.c1 : X.c2, .55f * (1 - t * .5f)); if (i < n) piece(i, p, .5f + t * .8f, t * 6 + i, 1 - t * .3f); }
        break;
    case VO_BOULE: if (av > 0 && av < 1) { V3 p = vlerp(de, vers, av * av * .5f + av * .5f); float r = .34f * X.k * (1 + .07f * sinf(u * 120));      /* une grosse boule qui grésille */
            for (int i = 6; i > 0; i--) { V3 q = vlerp(de, vers, fmaxf(0, av - i * .05f)); luHalo(q, r * (1.6f - i * .18f), X.c1, .35f); }
            luHalo(p, r * 2.4f, X.c1, .9f); alMode(2); dessiner(&FOM[FO_PERLE], m4mul(m4trans(p), m4echelle(vk(r * .72f))), X.c1.x, X.c1.y, X.c1.z, .85f); luHalo(p, r * .9f, X.c2, .9f);
            for (int i = 0; i < 7; i++) { float a = i * .9f + u * 40, b = i * 1.7f; piece(i, vadd(p, v3(cosf(a) * cosf(b) * r * 1.2f, sinf(b + u * 20) * r * 1.2f, sinf(a) * cosf(b) * r * 1.2f)), .7f, a, 1); } }
        break;
    case VO_SALVE:       /* des projectiles l'un après l'autre, en éventail */
        for (int i = 0; i < n; i++) { float d = i * .16f / n, t = fenetre(u, .28f + d, .46f + d); if (t <= 0 || t >= 1) continue; float l = (ta(i, 1) - .5f), h = ta(i, 2) - .4f; V3 a = suiv(de, 0, l * .5f, h * .4f), b = suiv(vers, 0, l * .7f, h * .7f), p = vlerp(a, b, t), dd = vsub(b, a); p.y += bosse(t) * .15f;
            luTrait(LU_COMETE, vsub(p, vmul(dd, .16f)), p, .07f * X.k, couleurI(i + 1), .75f);
            if (estPointu(X.r->forme)) pieceVers(X.r->forme, p, dd, FORMES3D[X.r->forme].taille * 1.35f * X.k, couleurI(i), 1); else piece(i, p, 1.2f, t * 16 + i, 1); }
        break;
    case VO_RAYON: { if (av <= 0 || u > .8f) break;      /* un faisceau continu, avec des anneaux qui courent dessus */
        float t = clampf(av * 2.2f, 0, 1), f = 1 - fenetre(u, .68f, .8f), r = .2f * fminf(X.k, 1.55f) * f * (1 + .12f * sinf(u * 140)); V3 b = vlerp(de, vers, t);
        luTrait(LU_TRAIT, de, b, r * 2.4f, X.c1, .7f); luTrait(LU_TRAIT, de, b, r * 1.1f, X.c1, .7f); luTrait(LU_TRAIT, de, b, r * .5f, X.c2, .8f); luHalo(de, r * 2.4f, X.c1, f * .7f); luHalo(b, r * 3.2f, X.c1, f * .8f);
        for (int i = 0; i < 7; i++) { float q = fmodf(u * 5 + i / 7.f, 1) * t; V3 p = vlerp(de, vers, q); alMode(1); dessiner(&LUM[LU_ANNEAU], m4axe(vmul(X.lat, r * 2.2f), v3(0, r * 2.2f, 0), vmul(X.dir, r), p), X.c1.x, X.c1.y, X.c1.z, f * .4f); }
        for (int i = 0; i < 8; i++) { float q = fmodf(u * 4 + ta(i, 1), 1) * t; V3 p = vlerp(de, vers, q); piece(i, rond(p, i * .8f + u * 30, r * 1.8f, sinf(i + u * 25) * r * 1.5f), .7f, u * 20 + i, f); }
        break; }
    case VO_SPIRALE: for (int s = 0; s < 2; s++) for (int i = 0; i < 12; i++) { float t = fenetre(u, .24f, .5f) * 1.35f - i * .03f; if (t <= 0 || t >= 1) continue; float a = t * 15 + s * PI, r = .34f * bosse(clampf(t * .9f + .08f, 0, 1)) + .05f; V3 p = suiv(vlerp(de, vers, t), 0, cosf(a) * r, sinf(a) * r);
            luHalo(p, .2f * (1 - i / 13.f), s ? X.c2 : X.c1, .8f); if (i % 3 == 0) piece(i / 3 + s, p, 1.1f, a, 1); }
        break;
    case VO_PLUIE:       /* cela tombe du ciel tout autour */
        for (int i = 0; i < n + 4; i++) { float d = ta(i, 5) * .26f, t = fenetre(u, .24f + d, .42f + d); if (t <= 0) continue; float a = ta(i, 1) * 2 * PI, r = .75f * sqrtf(ta(i, 2)); int mou = X.r->forme == FO_PETALE || X.r->forme == FO_FLOCON; V3 b = rond(X.solV, a, r, .08f), h = suiv(b, -.8f, 0, 3.1f); V3 p = vlerp(h, b, mou ? t : t * t); if (mou) p.x += sinf(t * 7 + i) * .18f;
            if (t < 1) { luTrait(LU_COMETE, vlerp(p, h, .12f), p, .05f, couleurI(i), mou ? .25f : .7f); piece(i, p, 1.35f, t * 9 + i, 1); } else { float q = fenetre(u, .42f + d, .56f + d); luSol(LU_ANNEAU, b, .08f + q * .25f, 1, 0, X.c2, (1 - q) * .8f); piece(i, b, 1.2f, 9.f + i, 1 - fenetre(u, .82f, .97f)); } }
        break;
    case VO_ONDE:        /* une vague de choc qui court sur le sol */
        for (int i = 0; i < 9; i++) { float t = fenetre(u, .3f, .5f) * 1.2f - i * .05f; if (t <= 0 || t > 1) continue; V3 s = vlerp(X.sol, X.solV, t); float h = 1 - i / 9.f; for (int k = -1; k <= 1; k++) { V3 p = suiv(s, 0, k * .28f * (1 + t), .06f); if (X.r->forme == FO_GOUTTE) pieceVers(FO_GOUTTE, vadd(p, v3(0, h * .25f, 0)), v3(0, 1, 0), .15f * h * X.k, couleurI(i + k + 1), .9f); else { bouffee(p, .13f * h, vlerp(X.c1, v3(.8f, .74f, .62f), .4f), .6f * h * fin); piece(i + k + 1, vadd(p, v3(0, h * .24f, 0)), h, t * 9 + i, fin); } } if (!(i % 3)) luSol(LU_ANNEAU, vadd(s, v3(0, .04f, 0)), .4f + .3f * t, 1, 0, X.c1, h * .8f * fin); }
        break;
    case VO_TORNADE: { float t = gPas(u, .24f, .5f), f = gPas(u, .2f, .3f) * (1 - gPas(u, .82f, .97f)); if (f <= 0) break; V3 s = vlerp(vadd(X.sol, vmul(X.dir, .5f)), X.solV, t);      /* un entonnoir qui avance et avale la cible */
        for (int i = 0; i < 9; i++) { float h = i / 8.f, r = (.16f + h * .62f) * X.k; V3 p = vadd(s, v3(sinf(u * 14 + h * 4) * .1f * h, h * 1.75f + .05f, cosf(u * 14 + h * 4) * .1f * h)); luSol(LU_ANNEAU, p, r * f, 1, 0, i & 1 ? X.c2 : X.c1, .5f * f); }
        for (int i = 0; i < n; i++) { float h = fmodf(ta(i, 1) + u * 1.3f, 1), a = i * 2.4f + u * (34 - h * 12), r = (.2f + h * .66f) * X.k; piece(i, vadd(s, v3(cosf(a) * r * f, h * 1.75f + .05f, sinf(a) * r * f)), 1, a, f); }
        break; }
    case VO_VAGUE: { float t = fenetre(u, .22f, .56f), f = 1 - fenetre(u, .56f, .72f); if (t <= 0 || f <= 0) break; V3 s = vlerp(X.sol, X.solV, t * 1.12f); float H = (.45f + .55f * gPas(t, 0, .7f)) * X.k * (.35f + .65f * f);      /* un mur d'eau qui déferle */
        for (int i = -4; i <= 4; i++) { float b = 1 - .06f * i * i, w = sinf(u * 30 + i * 1.3f) * .05f; V3 o = suiv(s, -.05f * i * i, i * .21f, 0);
            pieceVers(FO_PERLE, vadd(o, v3(0, H * b * .38f, 0)), v3(X.dir.x * .15f, 1, X.dir.z * .15f), .3f, X.c1, .8f * f); bouffee(vadd(suiv(o, .12f, 0, 0), v3(0, H * b * .75f + w, 0)), .22f, vlerp(X.c1, X.c2, .35f), .85f * f);
            bouffee(vadd(suiv(o, .28f, 0, 0), v3(0, H * b + w, 0)), .14f, X.c2, .95f * f); piece(i + 4, vadd(suiv(o, .42f, 0, 0), v3(0, H * b + w + .1f * ta(i + 5, X.img / 3), 0)), .9f, u * 15 + i, f); }
        break; }
    case VO_CLOCHE:      /* lancé en cloche */
        for (int i = 0; i < n; i++) { float d = i * .12f / n, t = fenetre(u, .27f + d, .46f + d); if (t <= 0 || t >= 1) continue; V3 b = suiv(vers, 0, (n > 1 ? (ta(i, 1) - .5f) * .6f : 0), 0); for (int k = 4; k >= 0; k--) { float q = t - k * .035f; if (q <= 0) continue; V3 p = vlerp(de, b, q); p.y += sinf(q * PI) * (1.1f + .4f * ta(i, 2)); if (k) luHalo(p, .2f * X.k * (1 - k * .18f), X.c2, .5f); else piece(i, p, 1.9f, t * 12 + i, 1); } }
        break;
    case VO_BOOMERANG:   /* il part, tourne autour de la cible et revient */
        for (int i = 0; i < n && i < 5; i++) { float t = fenetre(u, .26f + i * .03f, .84f + i * .03f); if (t <= 0 || t >= 1) continue; for (int k = 3; k >= 0; k--) { float q = clampf(t - k * .025f, 0, 1), a = q * 2 * PI; V3 p = suiv(vlerp(de, vers, (1 - cosf(a)) / 2 * 1.08f), 0, sinf(a) * (.75f + i * .16f) * (i & 1 ? -1 : 1), .1f * sinf(a * 2)); if (k) luHalo(p, .22f * X.k, X.c1, .4f); else piece(i, p, 2.1f, u * 45, 1); } }
        break;
    case VO_FOUDRE: if (u > .4f && u < .64f && X.img % 3) for (int i = 0; i < 2; i++) luZigzag(de, vers, 8, .2f + i * .14f, X.img + i * 9, .035f / (1 + i), X.c1, 1); break;
    case VO_CIEL: {      /* un nuage noir, puis la foudre */
        float f = gPas(u, .08f, .26f) * (1 - gPas(u, .8f, .96f)); V3 h = vadd(X.solV, v3(0, 2.75f, 0));
        for (int i = 0; i < 8; i++) bouffee(rond(h, i * .785f, .5f, .1f * sinf(i * 3.f)), .4f * f, v3(.3f, .3f, .4f), .8f * f);
        for (int i = 0; i < n; i++) { float t = u - (.42f + i * .09f); if (t < 0 || t > .1f || X.img % 4 == 3) continue; V3 b = rond(X.solV, i * 2.4f, i ? .3f : .05f, 0); luZigzag(vadd(h, v3(b.x - X.solV.x, 0, b.z - X.solV.z)), b, 7, .22f, X.img + i * 5, .05f * X.k, X.c1, 1); luHalo(b, .9f, X.c2, .8f); luSol(LU_ANNEAU, vadd(b, v3(0, .04f, 0)), .2f + t * 7, 1, 0, X.c1, .9f); }
        break; }
    case VO_RACINES:     /* des pointes sortent du sol, de plus en plus près */
        for (int i = 0; i < 11; i++) { float x = (i + 1) / 11.f, t = gPas(u, .26f + x * .2f, .32f + x * .2f) * (1 - gPas(u, .66f + x * .1f, .8f + x * .1f)); if (t <= 0) continue; V3 s = suiv(vlerp(X.sol, X.solV, x), 0, (i & 1 ? .16f : -.16f) * (1 + ta(i, 2)), 0); float h = (.22f + .3f * x) * X.k; int f = X.r->forme == FO_FEUILLE ? FO_EPINE : X.r->forme;
            pieceVers(f, vadd(s, v3(0, h * t - h * .5f, 0)), v3(X.dir.x * .5f + (ta(i, 3) - .5f) * .4f, 1, X.dir.z * .5f), h, couleurI(i), 1); bouffee(s, .13f * bosse(t * .6f + .1f), v3(.6f, .5f, .38f), .5f * (1 - t * .6f)); }
        break;
    case VO_METEORE: { float t = fenetre(u, .24f, .5f); if (t <= 0 || t >= 1) break; V3 h = suiv(X.solV, -2.4f, .5f, 4.6f), p = vlerp(h, vers, t * t); float r = .48f * X.k;      /* un rocher en feu, énorme */
        for (int i = 1; i < 9; i++) { V3 q = vlerp(p, h, i * .035f); luHalo(q, r * (1.9f - i * .16f), i & 1 ? X.c1 : v3(1, .8f, .3f), .55f); } alMode(2); dessiner(&FOM[FO_ROCHE], m4mul(m4trans(p), m4mul(m4rotY(u * 14), m4mul(m4rotX(u * 9), m4echelle(vk(r))))), X.c2.x, X.c2.y, X.c2.z, 1); luHalo(vadd(p, vmul(vnorm(vsub(vers, p)), r * .5f)), r * 1.6f, X.c1, .7f); break; }
    case VO_NUAGE:       /* un nuage qui dérive jusqu'à la cible */
        for (int i = 0; i < n; i++) { float t = gPas(u, .22f + ta(i, 1) * .12f, .52f + ta(i, 1) * .1f), f = gPas(u, .22f, .32f) * (1 - gPas(u, .78f, .95f)); if (t <= 0) continue; float a = i * 2.4f + u * 5, r = (.15f + .42f * t) * sqrtf(ta(i, 2)); V3 p = suiv(vlerp(de, vers, t), sinf(a) * r, cosf(a) * r, (ta(i, 3) - .5f) * .7f * t);
            if (i & 1) bouffee(p, .2f * X.k * (.6f + t * .6f), vlerp(X.c1, X.c2, ta(i, 4) * .4f), .42f * f); else piece(i / 2, p, 1.1f, a, f); }
        break;
    case VO_ANNEAUX:     /* des ondes en anneaux, comme un son */
        for (int i = 0; i < 6; i++) { float t = fenetre(u, .26f + i * .05f, .5f + i * .05f); if (t <= 0 || t >= 1) continue; V3 p = vlerp(de, vers, t); float r = (.12f + t * .5f) * X.k, a = 1 - fenetre(t, .8f, 1); alMode(1); dessiner(&LUM[LU_ANNEAU], m4axe(vmul(X.lat, r), v3(0, r, 0), X.dir, p), couleurI(i).x, couleurI(i).y, couleurI(i).z, a); if (!(i & 1)) piece(i / 2, p, 1, t * 6, a); }
        break;
    case VO_ORBES:       /* des pièces qui flottent vers la cible en serpentant */
        for (int i = 0; i < n && i < 12; i++) { float t = gPas(u, .22f + i * .02f, .54f + i * .02f), f = 1 - gPas(u, .56f + i * .02f, .7f); if (t <= 0 || f <= 0) continue; for (int k = 2; k >= 0; k--) { float q = clampf(t - k * .05f, 0, 1); V3 p = suiv(vlerp(de, vers, q), 0, sinf(q * 7 + i * 1.7f) * .45f * bosse(q), cosf(q * 6 + i) * .3f * bosse(q) + .15f * bosse(q)); if (k) luHalo(p, .16f * X.k, X.c1, .4f * f); else piece(i, p, 1.3f, u * 9 + i, f); } }
        break;
    case VO_ARCENCIEL: { static const float C7[7][3] = {{1, .3f, .3f}, {1, .6f, .2f}, {1, .95f, .3f}, {.4f, 1, .4f}, {.3f, .8f, 1}, {.4f, .45f, 1}, {.85f, .4f, 1}}; float t = gPas(u, .26f, .5f), f = 1 - gPas(u, .68f, .84f); if (t <= 0 || f <= 0) break;      /* sept rubans */
        for (int k = 0; k < 7; k++) for (int i = 0; i < 8; i++) { float a = i / 8.f, b = (i + 1) / 8.f; if (a > t) break; if (b > t) b = t; float o = .085f * (k - 3) * X.k, hh = 1.15f; V3 p = vlerp(de, vers, a), q = vlerp(de, vers, b); p.y += sinf(a * PI) * hh + o; q.y += sinf(b * PI) * hh + o; V3 e = vmul(vsub(q, p), .1f); luTrait(LU_TRAIT, vsub(p, e), vadd(q, e), .075f * X.k, v3(C7[6 - k][0], C7[6 - k][1], C7[6 - k][2]), .85f * f); }
        break; }
    case VO_FIL: {       /* un fil électrique tendu entre les deux, où courent des étincelles */
        float t = gPas(u, .26f, .42f), f = 1 - gPas(u, .7f, .82f); if (t <= 0 || f <= 0) break; V3 p = de; for (int i = 1; i <= 10; i++) { float q = i / 10.f * t; V3 b = suiv(vlerp(de, vers, q), 0, sinf(q * 9 + u * 40) * .1f, sinf(q * PI) * -.25f + cosf(q * 12 - u * 50) * .05f); luTrait(LU_TRAIT, p, b, .05f, X.c1, f); luTrait(LU_TRAIT, p, b, .02f, X.c2, f); p = b; }
        for (int i = 0; i < 4; i++) { float q = fmodf(u * 6 + i * .25f, 1) * t; luHalo(suiv(vlerp(de, vers, q), 0, 0, sinf(q * PI) * -.25f), .22f, X.c1, f); } if (u > .5f && X.img % 2) luZigzag(vadd(vers, v3(-.4f, .3f, 0)), vadd(vers, v3(.4f, -.3f, 0)), 4, .15f, X.img, .025f, X.c1, f); break; }
    case VO_VOILE:       /* un grand voile qui ondule et recouvre la cible */
        for (int i = 0; i < 12; i++) { float t = gPas(u, .22f, .52f), f = gPas(u, .22f, .34f) * (1 - gPas(u, .74f, .92f)); if (f <= 0) break; float l = (i - 5.5f) * .17f * X.k; V3 p = suiv(vlerp(de, vers, t), sinf(u * 12 + i * .6f) * .15f, l, 0), b = v3(p.x, X.solV.y, p.z), h = vadd(b, v3(sinf(u * 9 + i * .5f) * .08f, 1.55f + .16f * sinf(u * 14 + i * .7f), 0));
            luTrait(LU_TRAIT, b, h, .17f, vlerp(X.c1, X.c2, .5f + .5f * sinf(u * 10 + i * .55f)), .6f * f); if (X.c1.x + X.c1.y + X.c1.z < 1.3f) bouffee(vlerp(b, h, .2f + .6f * ta(i, 2)), .24f, vmul(X.c1, .7f), .45f * f); if (i % 3 == 0) piece(i / 3, vlerp(b, h, fmodf(u * 1.5f + ta(i, 1), 1)), 1, u * 8, f); }
        break;
    case VO_REBONDS:     /* des graines qui rebondissent */
        for (int i = 0; i < n; i++) { float d = i * .03f, t = fenetre(u, .24f + d, .5f + d); if (t <= 0 || t >= 1) continue; V3 p = vlerp(X.sol, X.solV, t); p = suiv(p, 0, (ta(i, 1) - .5f) * .6f, fabsf(cosf(t * PI * 2.5f)) * .75f * (1 - t * .3f) + .1f); piece(i, p, 1.6f, t * 18, 1); if (fabsf(cosf(t * PI * 2.5f)) < .25f) bouffee(v3(p.x, X.sol.y + .05f, p.z), .1f, v3(.8f, .74f, .6f), .5f); }
        break;
    case VO_FOUET: {     /* une longue liane qui claque */
        float t = gPas(u, .3f, .5f), f = 1 - gPas(u, .56f, .74f); if (u < .24f || f <= 0) break; V3 p = X.corps; for (int i = 1; i <= 14; i++) { float q = i / 14.f, a = (1 - t) * 2.6f * q; V3 but = suiv(vlerp(X.corps, vers, q * (.35f + .65f * t) * f), 0, sinf(a) * q * 1.5f, sinf(q * PI) * .5f * (1 - t) + sinf(q * 9 - u * 40) * .05f); pieceVers(FO_BAMBOU, vlerp(p, but, .5f), vsub(but, p), vlen(vsub(but, p)) * .62f, vmul(X.c1, .9f), 1); if (i % 3 == 0) piece(i / 3, but, .9f, i + u * 6, 1); p = but; }
        if (u > .46f && u < .6f) luHalo(p, .5f, X.c2, 1 - fenetre(u, .46f, .6f)); break; }
    case VO_ASTRE: {     /* un soleil (ou un astre noir) grandit au-dessus, puis s'abat */
        float g = gPas(u, .06f, .34f), t = fenetre(u, .36f, .5f); if (u >= .5f) break; V3 p = vlerp(vadd(X.de, v3(0, 1.75f, 0)), vers, t * t); float r = .55f * g * X.k; int noir = X.r->forme == FO_LUNE;
        luHalo(p, r * 2.7f, noir ? X.c2 : X.c1, .95f); alMode(2); dessiner(&FOM[FO_PERLE], m4mul(m4trans(p), m4echelle(vk(r * .85f))), noir ? .05f : X.c2.x * 1.2f, noir ? .02f : X.c2.y * 1.1f, noir ? .08f : X.c2.z, 1); if (noir) lu(LU_ANNEAU, p, r * 1.15f, r * 1.15f, 0, X.c2, 1);
        for (int i = 0; i < 9; i++) { float a = i * 2 * PI / 9 + u * 5; V3 z = vnorm(vsub(CAM, p)), x = vnorm(vcross(v3(0, 1, 0), z)), y = vcross(z, x), d = vadd(vmul(x, cosf(a)), vmul(y, sinf(a))); luTrait(LU_COMETE, vadd(p, vmul(d, r * (2 + .3f * sinf(u * 60 + i * 2)))), vadd(p, vmul(d, r * .8f)), .13f * X.k, noir ? X.c2 : X.c1, g * .8f); }
        break; }
    case VO_PILIER: {    /* une colonne de lumière tombe du ciel */
        float t = gPas(u, .36f, .48f), f = 1 - gPas(u, .74f, .92f); if (t <= 0 || f <= 0) break; V3 b = X.solV, h = vadd(b, v3(0, 4.2f, 0)), q = vlerp(h, b, t); float r = .5f * X.k * f; luTrait(LU_TRAIT, vadd(h, v3(0, 1, 0)), vadd(q, v3(0, -.6f, 0)), r * 1.7f, X.c1, .8f); luTrait(LU_TRAIT, vadd(h, v3(0, 1, 0)), vadd(q, v3(0, -.5f, 0)), r * .8f, X.c2, 1); if (t >= 1) { luSol(LU_CERCLE, vadd(b, v3(0, .04f, 0)), 1.05f, 1, u * 4, X.c1, f); luSol(LU_COLONNE, b, r * 1.6f, 1.6f, u * 3, X.c1, .6f * f); }
        for (int i = 0; i < 10; i++) { float y = fmodf(ta(i, 1) - u * 2 + 3, 1); piece(i, rond(b, i * .63f + u * 4, r * 1.1f, y * 2.6f), 1.1f, u * 10 + i, t * f); }
        break; }
    }
}

/* ---- 3. l'arrivée (à partir de .48) ---- */
/* des pièces qui jaillissent d'un point ; vite : la distance, chute : la gravité */
static void gerbe(V3 o, int n, float t, float vite, float chute, float haut, float k) {
    for (int i = 0; i < n; i++) { V3 d = vnorm(v3(ta(i, 11) - .5f, (ta(i, 12) - .5f) * .8f + haut, ta(i, 13) - .5f)); float q = 1 - (1 - t) * (1 - t); V3 p = vadd(o, vmul(d, q * vite * (.6f + .6f * ta(i, 14)))); p.y -= t * t * chute; if (p.y < X.solV.y + .05f) p.y = X.solV.y + .05f; piece(i, p, k * (1 - t * .5f), t * 9 + i, 1 - fenetre(t, .65f, 1)); }
}
static void eclatBlanc(V3 o, float t, float r) { if (t > .35f) return; float a = 1 - t / .35f; luHalo(o, r * (.7f + t * 2), v3(1, 1, 1), a); lu(LU_TRAIT, o, .07f * r, r * 1.5f * a, .5f, v3(1, 1, 1), a); lu(LU_TRAIT, o, .07f * r, r * 1.5f * a, 2.07f, v3(1, 1, 1), a); }
static void rayons(V3 o, int n, float r0, float r1, float larg, float tour, V3 c, float a) {
    V3 z = vnorm(vsub(CAM, o)), x = vnorm(vcross(v3(0, 1, 0), z)), y = vcross(z, x);
    for (int i = 0; i < n; i++) { float t = i * 2 * PI / n + tour, l = 1 - .3f * (i & 1); V3 d = vadd(vmul(x, cosf(t)), vmul(y, sinf(t))); luTrait(LU_COMETE, vadd(o, vmul(d, r1 * l)), vadd(o, vmul(d, r0)), larg, c, a); }
}
static void impactDessiner(int im) {
    float t = fenetre(X.u, .48f, .95f), k = X.k; if (t <= 0 || t >= 1) return;
    V3 o = X.vers, s = vadd(X.solV, v3(0, .04f, 0)); float f = 1 - t, b = bosse(t), tenu = gPas(t, 0, .18f) * (1 - gPas(t, .78f, 1)); int n = X.n;
    V3 av = vadd(o, vmul(vnorm(vsub(CAM, o)), .5f));              /* devant la cible, vers la caméra */
    switch (im) {
    case IM_ETOILE: eclatBlanc(av, t, .7f * k); rayons(av, 10, .15f + t * .5f, .5f + t * .9f, .07f, t, X.c1, f); gerbe(av, 8, t, 1.1f, .5f, .3f, 1.2f); break;
    case IM_POING: eclatBlanc(av, t, .9f * k); for (int i = 0; i < 3; i++) { float q = clampf(t * 1.7f - i * .18f, 0, 1); lu(LU_ANNEAU, av, q * (.9f - i * .15f) * k, q * (.9f - i * .15f) * k, 0, couleurI(i), 1 - q); } rayons(av, 7, .3f, .55f + t * .6f, .1f, .4f, X.c2, clampf(1 - t * 2, 0, 1)); gerbe(av, 7, t, 1, .8f, .3f, 1.1f); break;
    case IM_COEURS: eclatBlanc(av, t, .5f * k); luHalo(o, .9f * k, X.c1, b * .5f); for (int i = 0; i < n; i++) { float a = i * 2.4f, q = clampf(t * 1.25f - i * .015f, 0, 1); piece(i, rond(o, a + q, .3f + q * .55f, -.2f + q * 1.1f), 1.3f * bosse(clampf(q + .12f, 0, 1)) + .2f, q * 6 + i, 1 - q); } break;
    case IM_FLAMMES: luHalo(o, 1.1f * k, X.c1, tenu * .7f); luSol(LU_COLONNE, s, .55f * k, 1.4f * k * tenu, X.u * 5, X.c1, tenu * .8f); luSol(LU_COLONNE, s, .36f * k, 1.1f * k * tenu, -X.u * 7, X.c2, tenu * .8f);
        for (int i = 0; i < 14; i++) { float q = fmodf(t * 1.8f + ta(i, 1), 1), a = i * 2.4f; V3 p = rond(s, a, (.42f - q * .2f) * k, q * 1.25f * k); alMode(2); glDepthMask(GL_FALSE); V3 c = vlerp(X.c2, X.c1, q); float z = .17f * k * (1 - q * .7f) * tenu; if (z > .002f) dessiner(&FOM[FO_FLAMME], m4face(p, sinf(q * 7 + i) * .25f, z, z * 1.4f), c.x * 1.1f, c.y * 1.1f, c.z * 1.1f, .9f * (1 - q * .6f)); } break;
    case IM_YEUX: for (int i = 0; i < 2; i++) { V3 p = suiv(vadd(o, v3(0, .85f, 0)), .1f, (i ? .3f : -.3f) * k, .04f * sinf(X.u * 20)); float z = .24f * k * tenu; luHalo(p, z * 2.6f, X.c1, tenu * .7f); if (z > .01f) { alMode(2); dessiner(&FOM[FO_YEUX], m4face(p, i ? -.12f : .12f, z, z * (bosse(fenetre(t, .4f, .52f)) > .1f ? .12f : 1)), 1, 1, 1, 1); } } lu(LU_ANNEAU, av, b * .9f, b * .9f, 0, X.c1, f * .7f); gerbe(o, 6, t, 1, 0, .5f, 1); break;
    case IM_ENTAILLES: case IM_TAILLADE: {     /* des entailles de lumière ; la taillade : deux grandes, en croix */
        int m = im == IM_TAILLADE ? 2 : n < 3 ? n + 1 : n > 5 ? 3 : n; for (int i = 0; i < m; i++) { float q = fenetre(t, i * .07f, .16f + i * .07f), g = 1 - fenetre(t, .4f + i * .05f, .8f); V3 z = vnorm(vsub(CAM, av)), x = vnorm(vcross(v3(0, 1, 0), z)), y = vcross(z, x); float l = (im == IM_TAILLADE ? 1.05f : .62f) * k, an = im == IM_TAILLADE ? (i ? 2.35f : .8f) : .95f; V3 d = vadd(vmul(x, cosf(an)), vmul(y, sinf(an))), c = im == IM_TAILLADE ? av : vadd(av, vmul(x, (i - (m - 1) / 2.f) * .26f * k)), a = vadd(c, vmul(d, l)), e = vsub(c, vmul(d, l)), h = vlerp(a, e, q);
            luTrait(LU_TRAIT, a, h, .15f * k * g, X.c1, g); luTrait(LU_TRAIT, a, h, .05f * k * g, v3(1, 1, 1), g); if (q > 0 && q < 1) luHalo(h, .3f, X.c2, 1); }
        if (im == IM_TAILLADE) eclatBlanc(av, fenetre(t, .1f, 1), .9f * k); gerbe(av, im == IM_TAILLADE ? 5 : 7, t, .9f, .6f, .2f, .8f); break; }
    case IM_RACINES: case IM_FORET: for (int i = 0; i < 10; i++) { float a = i * 2 * PI / 10 + .2f, h = (.34f + .16f * ta(i, 1)) * k * gPas(t, i * .015f, .14f + i * .015f) * (1 - gPas(t, .8f, 1)); pieceVers(im == IM_FORET ? FO_BAMBOU : FO_EPINE, rond(s, a, .62f, h * .8f), v3(-cosf(a) * .45f, 1, -sinf(a) * .45f), h * (im == IM_FORET ? 1.7f : 1), im == IM_FORET ? v3(.5f, .36f, .22f) : couleurI(i), 1); if (im == IM_FORET && h > .02f) for (int j = 0; j < 2; j++) bouffee(rond(s, a, .5f - j * .06f, h * 2.4f + j * .2f), (.3f - j * .08f) * h * 2.2f, couleurI(i + j), 1); } gerbe(o, im == IM_FORET ? n : 6, t, 1.2f, .5f, .6f, 1.1f); luHalo(o, .9f, X.c2, b * .4f); break;
    case IM_FLEURS: luHalo(o, .95f * k, X.c1, b * .5f); for (int i = 0; i < 8; i++) { float a = i * PI / 4, q = gPas(t, .02f * i, .2f + .02f * i) * (1 - gPas(t, .82f, 1)); alMode(2); float z = .15f * k * q; V3 p = rond(s, a, .68f, .16f), c = couleurI(i); if (z > .002f) dessiner(&FOM[FO_FLEUR], m4face(p, t * 2 + i, z, z), c.x, c.y, c.z, 1); } gerbe(o, n < 14 ? n : 14, t, 1.15f, .1f, .5f, 1.2f); break;
    case IM_BULLES: for (int i = 0; i < 12; i++) { float q = clampf(t * 1.4f - ta(i, 1) * .4f, 0, 1); V3 p = rond(o, i * 2.4f + q, .2f + .45f * ta(i, 2), -.45f + q * 1.2f); if (q < .8f) piece(i, p, 1.1f + q, q * 4, 1); else lu(LU_ANNEAU, p, .12f + (q - .8f) * .7f, .12f + (q - .8f) * .7f, 0, X.c2, (1 - q) * 5); } break;
    case IM_COURONNE: case IM_GEYSER: { float H = (im == IM_GEYSER ? 2.3f : 1) * k; for (int i = 0; i < 18; i++) { float a = i * 2 * PI / 18, q = clampf(t * 1.2f - ta(i, 1) * .12f, 0, 1); V3 p = rond(s, a, .25f + q * .85f * k, sinf(q * PI) * H * (.55f + .2f * ta(i, 2))); pieceVers(FO_GOUTTE, p, v3(cosf(a) * .4f, cosf(q * PI), sinf(a) * .4f), .1f * k * (1 - q * .4f), couleurI(i), .92f * (1 - fenetre(q, .8f, 1))); }
        luSol(LU_ANNEAU, s, .35f + t * 1.2f * k, 1, 0, X.c1, f); luSol(LU_ANNEAU, s, .2f + t * .8f * k, 1, 0, X.c2, f);
        if (im == IM_GEYSER) for (int i = 0; i < 12; i++) { float q = fmodf(t * 2.4f + i / 12.f, 1); bouffee(vadd(s, v3((ta(i, 3) - .5f) * .3f, q * 2.1f * tenu, (ta(i, 4) - .5f) * .3f)), (.2f + q * .2f) * tenu, i & 1 ? X.c2 : X.c1, .8f * (1 - q * .5f)); } else bouffee(vadd(s, v3(0, .2f, 0)), .5f * b, X.c1, .5f * f); break; }
    case IM_TOURBILLON: for (int i = 0; i < 7; i++) { float h = i / 6.f; luSol(LU_ANNEAU, vadd(s, v3(0, h * 1.3f, 0)), (.75f - .3f * h) * k * tenu, 1, 0, couleurI(i), .55f * tenu); } for (int i = 0; i < 14; i++) { float h = fmodf(ta(i, 1) + t, 1), a = i * 2.4f + t * 16; V3 p = rond(s, a, .7f * k * tenu, h * 1.4f), q = rond(s, a - .5f, .7f * k * tenu, h * 1.4f - .03f); luTrait(LU_COMETE, q, p, .05f, X.c2, tenu); if (i & 1) piece(i / 2, p, 1, a, tenu); } break;
    case IM_MONTE: luSol(LU_COLONNE, s, .72f, 1.7f * tenu, X.u * 5, X.c1, .6f * tenu); for (int i = 0; i < 3; i++) { float q = fmodf(t * 1.6f + i / 3.f, 1); luSol(LU_ANNEAU, vadd(s, v3(0, q * 1.5f, 0)), .75f - q * .25f, 1, 0, couleurI(i), (1 - q) * tenu); } for (int i = 0; i < 9; i++) { float q = fmodf(t * 1.3f + i * .37f, 1), a = i * .7f + q * 4; piece(i, rond(s, a, .62f, q * 1.6f), 1.15f, a, tenu * (1 - q * .6f)); } break;
    case IM_ONDES: eclatBlanc(av, t, .7f * k); for (int i = 0; i < 4; i++) { float q = clampf(t * 1.5f - i * .16f, 0, 1); luSol(LU_ANNEAU, s, .3f + q * 1.6f * k, 1, 0, couleurI(i), 1 - q); lu(LU_ANNEAU, o, q * 1.1f * k, q * 1.1f * k, 0, couleurI(i + 1), (1 - q) * .5f); } for (int i = 0; i < 10; i++) { float a = i * .63f; bouffee(rond(s, a, .4f + t * .9f, .08f + b * .15f), .15f * b, v3(.85f, .8f, .7f), .45f); } gerbe(vadd(s, v3(0, .1f, 0)), 8, t, 1.1f, 1.1f, .9f, 1); break;
    case IM_ELECTRIQUE: case IM_FOUDRE: { luHalo(o, 1.1f * k, X.c1, tenu * (.5f + .4f * (X.img & 1))); int m = im == IM_FOUDRE ? 5 : 3; if (t < .8f) for (int i = 0; i < m; i++) { int g = X.img * 5 + i; float a = ta(g, 1) * 2 * PI, e = ta(g, 2) * 2 * PI; luZigzag(rond(o, a, .55f * k, ta(g, 3) * .8f - .4f), rond(o, e, .6f * k, ta(g, 4) * .8f - .4f), 4, .16f, g, .026f * k, X.c1, 1); } if (im == IM_FOUDRE && t < .5f && X.img % 3) for (int i = 0; i < 2; i++) luZigzag(vadd(s, v3(ta(X.img, 5 + i) - .5f, 3, 0)), s, 6, .25f, X.img + i, .05f, X.c1, 1); rayons(o, 6, .4f, .9f + t * .4f, .04f, X.img * 1.7f, X.c2, clampf(1 - t * 1.4f, 0, 1)); gerbe(o, 6, t, 1.2f, .6f, .2f, 1); break; }
    case IM_SOLEIL: luHalo(o, (1 + b * .5f) * k, X.c1, tenu * .8f); luHalo(o, .5f * k, X.c2, tenu * .5f); rayons(o, 12, .35f * k, (.9f + b * .6f) * k, .09f * k, t * 1.6f, X.c1, tenu); rayons(o, 8, .3f * k, (.6f + b * .5f) * k, .06f * k, -t * 2, X.c2, tenu); lu(LU_ANNEAU, o, (.4f + t) * k, (.4f + t) * k, 0, X.c2, f); gerbe(o, n < 10 ? n : 10, t, 1.3f, 0, .4f, 1); break;
    case IM_DESCEND: for (int i = 0; i < 3; i++) { float q = fmodf(t * 1.5f + i / 3.f, 1); luSol(LU_ANNEAU, vadd(s, v3(0, 1.5f * (1 - q), 0)), .5f + q * .3f, 1, 0, couleurI(i), (1 - q) * tenu); } for (int i = 0; i < 9; i++) { float q = fmodf(t * 1.2f + i * .37f, 1), a = i * .7f - q * 3; V3 p = rond(s, a, .58f, 1.5f * (1 - q)); luTrait(LU_COMETE, vadd(p, v3(0, .4f, 0)), p, .05f, X.c1, tenu * .7f); piece(i, p, 1.1f, a, tenu * (1 - q * .5f)); } break;
    case IM_SOIN: luSol(LU_CERCLE, s, .85f * tenu, 1, X.u * 2, X.c1, tenu * .8f); luSol(LU_COLONNE, s, .75f, 1.5f * tenu, 0, X.c1, .5f * tenu); luHalo(o, .95f, X.c2, tenu * .4f); for (int i = 0; i < 10; i++) { float q = fmodf(t * 1.1f + i * .31f, 1); V3 p = rond(s, i * .63f + sinf(q * 5 + i) * .3f, .6f - q * .2f, q * 1.6f); piece(i, p, 1.2f, q * 5 + i, tenu * (1 - q * .7f)); luHalo(vadd(p, v3(.1f, .12f, 0)), .06f, X.c2, tenu); } break;
    case IM_POISON: for (int i = 0; i < 14; i++) { float q = fmodf(t * 1.3f + ta(i, 1), 1); V3 p = rond(o, i * 2.4f, .15f + .4f * ta(i, 2), -.5f + q * 1.2f); if (i & 1) bouffee(p, .2f * tenu * (.6f + q * .5f), v3(.6f, .3f, .75f), .4f * (1 - q)); else { bouffee(p, (.05f + .06f * ta(i, 3)) * tenu, v3(.8f, .45f, 1), .85f); } } for (int i = 0; i < 7; i++) { float a = i * .9f; pieceVers(FO_GOUTTE, rond(s, a, .5f, .5f * (1 - fmodf(t * 1.5f + ta(i, 5), 1))), v3(0, 1, 0), .07f * tenu, X.c1, .9f); } luSol(LU_HALO, s, .95f, 1, 0, v3(.7f, .3f, .95f), tenu * .7f); break;
    case IM_BOUCLIER: { V3 d = suiv(o, 0, 0, 0); luHalo(d, 1.25f, X.c1, tenu * .35f); for (int i = 0; i < 9; i++) { float a = i * 2 * PI / 9 + X.u * 1.5f, h = i % 3 * .42f - .4f, q = gPas(t, i * .025f, .15f + i * .025f) * (1 - gPas(t, .84f, 1)), w = .75f + (1 - q) * .8f; V3 p = rond(d, a, w, h), e = v3(cosf(a), 0, sinf(a)), l = v3(-sinf(a), 0, cosf(a)); alMode(2); float z = .23f * q; if (z > .01f) { glDepthMask(GL_FALSE); dessiner(&FOM[X.r->forme], X.r->forme == FO_CRISTAL || X.r->forme == FO_ROCHE ? m4axe(vmul(l, z), v3(0, z * 1.2f, 0), vmul(e, -z * .6f), p) : m4axe(vmul(l, z), v3(0, z, 0), vmul(vcross(l, v3(0, 1, 0)), z), p), couleurI(i).x, couleurI(i).y, couleurI(i).z, .9f); glDepthMask(GL_TRUE); } }
        for (int i = 0; i < 2; i++) { float q = fenetre(t, .3f + i * .2f, .7f + i * .2f); if (q > 0 && q < 1) luSol(LU_ANNEAU, vadd(s, v3(0, q * 1.4f, 0)), .95f, 1, 0, X.c2, bosse(q)); } eclatBlanc(vadd(d, vmul(X.dir, .6f)), fenetre(t, .3f, .9f) > 0 ? fenetre(t, .3f, .9f) : 1, .5f); break; }
    case IM_ECLATS: eclatBlanc(av, t, .65f * k); gerbe(av, n > 16 ? 16 : n < 10 ? 10 : n, t, 1.4f * k, 1.3f, .5f, 1.1f); rayons(av, 9, .3f + t * .5f, .6f + t * 1.1f, .045f, .7f, X.c2, clampf(1 - t * 1.6f, 0, 1)); break;
    case IM_ECRASE: eclatBlanc(o, t, .7f * k); luSol(LU_ANNEAU, s, .3f + t * 1.5f * k, 1, 0, X.c2, f); for (int i = 0; i < 12; i++) { float a = i * PI / 6; bouffee(rond(s, a, .45f + t * .9f * k, .1f + b * .3f), (.12f + .16f * t) * k * (1 - t * .4f), v3(.8f, .73f, .6f), .6f * f); } gerbe(vadd(s, v3(0, .15f, 0)), n, t, 1.25f * k, 1.9f, 1.3f, 1.35f); break;
    case IM_CRISTAUX: luHalo(o, k, X.c1, tenu * .5f); for (int i = 0; i < 9; i++) { float a = i * 2 * PI / 9, h = (.28f + .16f * ta(i, 1)) * k * gPas(t, i * .012f, .1f + i * .012f) * (1 - gPas(t, .86f, 1)); pieceVers(FO_CRISTAL, rond(s, a, .55f + .1f * (i & 1), h * .7f), v3(cosf(a) * .5f, 1, sinf(a) * .5f), h, couleurI(i), .88f); } gerbe(o, n > 12 ? 12 : n, t, 1.1f, .4f, .4f, 1); luSol(LU_HALO, s, 1.1f * k, 1, 0, X.c1, tenu * .5f); break;
    case IM_GLACON: { float g = gPas(t, 0, .16f), c = gPas(t, .62f, .68f); if (c < 1) for (int i = 0; i < 3; i++) { M4 m = m4mul(m4trans(vadd(s, v3(0, .62f, 0))), m4mul(m4rotY(i * 1.05f + .3f), m4echelle(v3(.95f * g * k * .75f, .95f * g * k * .85f, .95f * g * k * .75f)))); alMode(2); glDepthMask(GL_FALSE); dessiner(&FOM[i ? FO_CRISTAL : FO_GRELON], m, X.c1.x, X.c1.y, X.c1.z, .42f); glDepthMask(GL_TRUE); } else { float q = fenetre(t, .66f, 1); gerbe(o, 14, q, 1.7f, .9f, .4f, 1.3f); eclatBlanc(o, q, 1.1f); } luHalo(o, 1.3f * k, X.c1, tenu * .5f); luSol(LU_ANNEAU, s, .4f + t * 1.6f, 1, 0, X.c2, f); break; }      /* pris dans la glace, qui éclate */
    case IM_NUAGE: for (int i = 0; i < 16; i++) { float a = i * 2.4f + t * 1.5f; bouffee(rond(o, a, (.2f + .5f * ta(i, 1)) * (.6f + t * .7f) * k, (ta(i, 2) - .5f) * .9f + t * .25f), (.18f + .14f * ta(i, 3)) * k * tenu, vlerp(X.c1, X.c2, ta(i, 4) * .5f), .45f * (1 - t * .5f)); } for (int i = 0; i < 8; i++) piece(i, rond(o, i * .8f + t * 3, .65f, .5f * sinf(i * 2.f + t * 4)), .9f, t * 6 + i, tenu); break;
    case IM_EXPLOSION: { eclatBlanc(o, t, 1.4f * k); float q = 1 - f * f; for (int i = 0; i < 12; i++) { V3 d = vnorm(v3(ta(i, 21) - .5f, ta(i, 22) - .35f, ta(i, 23) - .5f)), p = vadd(o, vmul(d, q * .85f * k)); float r = (.42f - t * .2f) * k; luHalo(p, r * 1.5f, t < .3f ? X.c2 : X.c1, f * .75f); if (i & 1) bouffee(vadd(p, v3(0, t * .4f, 0)), r * .62f, vlerp(X.c1, v3(.25f, .22f, .24f), gPas(t, .1f, .5f)), .7f * f); }
        luSol(LU_ANNEAU, s, .4f + q * 1.9f * k, 1, 0, X.c1, f); lu(LU_ANNEAU, o, q * 1.6f * k, q * 1.6f * k, 0, X.c2, f * .7f); gerbe(o, n > 14 ? 14 : n, t, 1.9f * k, 1.3f, .5f, 1.3f); break; }
    case IM_SOMMEIL: for (int i = 0; i < 8; i++) bouffee(rond(o, i * .8f + t, .6f, -.35f + .1f * sinf(i * 2.f)), .24f * tenu, vlerp(X.c1, v3(1, 1, 1), .3f), .35f); for (int i = 0; i < 5; i++) { float q = clampf(t * 1.35f - i * .09f, 0, 1); if (q <= 0) continue; V3 p = vadd(o, v3(.2f + sinf(q * 6 + i) * .18f, .3f + q * .95f, .1f)); alMode(2); glDepthMask(GL_FALSE); float z = .16f + q * .14f; dessiner(&FXM[FXM_Z], m4face(p, sinf(q * 6) * .3f, z, z), X.c1.x * 1.1f, X.c1.y * 1.1f, X.c1.z * 1.1f, 1 - q); glDepthMask(GL_TRUE); } for (int i = 0; i < 6; i++) piece(i, rond(o, i * 1.05f + t * 2, .7f, .3f + .3f * sinf(t * 4 + i)), 1, t * 4 + i, tenu); break;
    case IM_LAVE: case IM_VOLCAN: { int v = im == IM_VOLCAN; eclatBlanc(o, t, k); luSol(LU_HALO, s, 1.2f * k, 1, 0, X.c1, tenu); luSol(LU_COLONNE, s, .5f * k, (v ? 2.6f : 1) * tenu, X.u * 4, X.c1, tenu); if (v) luSol(LU_COLONNE, s, .3f * k, 2.9f * tenu, -X.u * 5, X.c2, tenu);
        for (int i = 0; i < (v ? 16 : 10); i++) { float q = fmodf(t * 1.25f + ta(i, 1) * .5f, 1), a = i * 2.4f; V3 p = rond(s, a, q * (.6f + .6f * ta(i, 2)) * k, sinf(q * PI) * (v ? 2.2f : .9f) * (.6f + .5f * ta(i, 3))); luHalo(p, .24f * k, X.c1, tenu); alMode(2); float z = .09f * k; V3 c = i & 1 ? v3(.3f, .2f, .18f) : X.c2; dessiner(&FOM[FO_ROCHE], m4mul(m4trans(p), m4mul(m4rotY(q * 9 + i), m4echelle(vk(z)))), c.x, c.y, c.z, tenu); } break; }
    case IM_MARTEAU: { V3 p = vadd(s, v3(0, .35f + 1.1f * (1 - gPas(t, 0, .07f)) + .5f * gPas(t, .6f, 1), 0)); alMode(2); float a = 1 - gPas(t, .7f, .95f); dessiner(&FOM[FO_BOULON], m4mul(m4trans(vadd(p, v3(0, .95f, 0))), m4mul(m4rotX(PI), m4echelle(vk(.55f * k)))), X.c1.x, X.c1.y, X.c1.z, a); luSol(LU_ANNEAU, s, .4f + t * 1.7f * k, 1, 0, X.c2, f); luSol(LU_ANNEAU, s, .2f + t * 1.1f * k, 1, 0, X.c1, f); eclatBlanc(vadd(s, v3(0, .3f, 0)), t, 1.1f * k); gerbe(vadd(s, v3(0, .1f, 0)), 10, t, 1.4f, 1.4f, 1, 1.1f); for (int i = 0; i < 10; i++) bouffee(rond(s, i * .63f, .5f + t, .1f), .18f * b, v3(.82f, .78f, .72f), .5f * f); break; }      /* un énorme piston s'abat */
    case IM_TROU: { float r = .62f * k * gPas(t, 0, .2f) * (1 - gPas(t, .72f, .95f)); luHalo(o, r * 2.6f, X.c2, .8f); alMode(2); glDepthMask(GL_FALSE); if (r > .01f) dessiner(&FOM[FO_PERLE], m4mul(m4trans(o), m4echelle(vk(r))), .06f, .02f, .1f, .82f); glDepthMask(GL_TRUE); lu(LU_ANNEAU, o, r * 1.25f, r * 1.25f, 0, X.c2, 1);      /* tout est aspiré */
        for (int i = 0; i < 14; i++) { float q = fmodf(t * 1.8f + ta(i, 1), 1), a = i * 2.4f + q * 3.5f, d = (1 - q) * 1.4f + .1f; V3 p = rond(o, a, d, (ta(i, 2) - .5f) * (1 - q) * 1.6f), e = rond(o, a - .35f, d + .22f, (ta(i, 2) - .5f) * (1 - q + .15f) * 1.6f); luTrait(LU_COMETE, e, p, .05f, couleurI(i), tenu * q); if (i % 3 == 0) piece(i / 3, p, 1 - q * .6f, a, tenu); } break; }
    case IM_MORSURE: { float q = gPas(t, 0, .1f), g = 1 - gPas(t, .5f, .75f), e = .62f * (1 - q) + .03f; V3 z = vnorm(vsub(CAM, av)), x = vnorm(vcross(v3(0, 1, 0), z)); for (int h = -1; h <= 1; h += 2) for (int i = -2; i <= 2; i++) { V3 p = vadd(vadd(av, vmul(x, i * .19f * k)), v3(0, h * (e + .17f + .03f * i * i) * k, 0)); pieceVers(FO_DENT, p, v3(0, (float)-h, 0), .19f * k * (1 - .1f * abs(i)), X.c2, g); luHalo(p, .3f * k, X.c1, g * .55f); } if (t > .08f) eclatBlanc(av, fenetre(t, .08f, 1), .8f * k); gerbe(av, 5, t, .9f, .8f, .3f, .7f); break; }      /* deux rangées de crocs se referment */
    case IM_FLASH: luHalo(av, 2.6f * clampf(1 - t * 1.3f, 0, 1), v3(1, 1, 1), 1); luHalo(av, 2 * k, X.c2, f); rayons(av, 14, .2f, 2 * (.5f + t), .1f, t, v3(1, 1, 1), f); gerbe(av, 8, t, 1.6f, 0, .3f, .9f); break;
    case IM_CROIX: { V3 p = vadd(av, v3(0, .1f, 0)); float h = .95f * k * gPas(t, 0, .15f); lu(LU_TRAIT, p, .2f * k * tenu, h * 1.35f, 0, X.c1, tenu); lu(LU_TRAIT, vadd(p, v3(0, .25f, 0)), .2f * k * tenu, h * .85f, PI / 2, X.c1, tenu); lu(LU_TRAIT, p, .07f * k, h * 1.3f, 0, v3(1, 1, 1), tenu); lu(LU_TRAIT, vadd(p, v3(0, .25f, 0)), .07f * k, h * .8f, PI / 2, v3(1, 1, 1), tenu); luHalo(p, 1.4f * k, X.c1, tenu * .6f); luSol(LU_CERCLE, s, 1.1f * k, 1, X.u * 3, X.c2, tenu); gerbe(o, n, t, 1.4f, -.4f, .6f, .9f); break; }
    case IM_ETOILES: luHalo(o, .8f, X.c1, b * .4f); for (int i = 0; i < 8; i++) { float a = i * PI / 4 + t * 9; piece(i, rond(o, a, .55f, .62f + .08f * sinf(a * 2)), 1.15f * tenu, a, 1); } lu(LU_ANNEAU, vadd(o, v3(0, .62f, 0)), .7f * tenu, .2f * tenu, 0, X.c2, .5f * tenu); if (n > 12) { eclatBlanc(av, t, .9f * k); gerbe(o, 10, t, 1.6f, .3f, .4f, 1.2f); } break;
    }
}

/* toute l'attaque ; de / vers : le centre des deux Animones à leur place (vers = de pour un effet sur soi) ; geste : celui du lanceur */
static void attaqueDessiner(const RecetteFx *r, int geste, float u, V3 de, V3 vers) {
    if (!r || u <= 0 || u >= 1) return;
    memset(&X, 0, sizeof X); X.r = r; X.u = u; X.k = r->taille; X.de = de; X.vers = vers; X.c1 = r->c1; X.c2 = r->c2; X.n = r->n; X.geste = geste; X.img = (int)(u * 34);
    V3 d = vsub(vers, de); d.y = 0; X.dir = vlen(d) > .01f ? vnorm(d) : v3(0, 0, 1); X.lat = v3(X.dir.z, 0, -X.dir.x);
    X.corps = gesteChemin(geste, u, de, vers); X.sol = vadd(de, v3(0, -.58f, 0)); X.solV = vadd(vers, v3(0, -.58f, 0));
    AL_MODE = 0;
    chargeDessiner(r->charge); volDessiner(r->vol); impactDessiner(r->impact);
    if (r->draine) for (int i = 0; i < 9; i++) {      /* il vole des PV : des perles de vie reviennent vers lui */
        float t = gPas(u, .58f + i * .015f, .82f + i * .015f); if (t <= 0 || t >= 1) continue;
        V3 p = vlerp(vers, X.corps, t); p = suiv(p, 0, sinf(t * 5 + i * 2) * .35f * bosse(t), bosse(t) * .4f); luHalo(p, .17f, i & 1 ? v3(.5f, 1, .5f) : X.c1, .9f); luHalo(p, .07f, v3(1, 1, 1), 1); }
    alFin();
}
