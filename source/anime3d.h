/* anime3d.h — les pièces qui bougent des bâtiments, des décors et des meubles (demande de steve, 2026-12-22 : « portes et coffres
   qui s'ouvrent, horloge qui tourne, cheminée qui crépite », cheminées qui fument).
   Dans decors3d.json et meubles3d.json, une forme peut avoir (page d'admin → Modèles 3D → « Mouvement ») :
     "anim"    : "ouvre"      tourne autour de son pivot quand le héros est devant et la regarde (porte, couvercle)
                 "coulisse"   glisse de « axe » x « angle » cm, de la même façon (tiroir, porte coulissante)
                 "tourne"     tourne sans arrêt (ailes de moulin) ; "balance" va et vient (enseigne, balancier)
                 "heures", "minutes"   une aiguille d'horloge, à l'heure du jeu
                 "flamme"     vacille ; "fumee", "etincelles"   la forme est l'endroit d'où ça sort (sa taille, sa couleur)
     "pivot"   : [x, y, z], le point autour duquel elle tourne (sinon son centre ; une flamme : son pied)
     "axe"     : "x", "y" (par défaut) ou "z" ; "angle" : degrés (ouvre, balance) ou centimètres (coulisse)
     "vitesse" : degrés par seconde (tourne), rythme (1 = normal) pour les autres ; "rayon" : à combien de mètres ça s'ouvre
   Une forme animée n'est pas dans les blocs de la carte (carte.h) ni dans le maillage du meuble (maison.h) : les formes d'un modèle
   qui bougent ensemble font un maillage (AnimG), partagé par tous les exemplaires du modèle. */
#pragma once
enum { AN_RIEN, AN_OUVRE, AN_COULISSE, AN_TOURNE, AN_BALANCE, AN_HEURES, AN_MINUTES, AN_FLAMME, AN_FUMEE, AN_ETINCELLES, AN_N };
static const char *AN_NOMS[AN_N] = {"", "ouvre", "coulisse", "tourne", "balance", "heures", "minutes", "flamme", "fumee", "etincelles"};
static int animSorte(cJSON *f) { const char *a = jstr(f, "anim", ""); if (a[0]) for (int i = 1; i < AN_N; i++) if (!strcmp(a, AN_NOMS[i])) return i; return AN_RIEN; }

#define ANIM_G 16          /* mouvements différents par modèle */
#define ANIM_M 256         /* modèles animés */
#define ANIM_I 700         /* exemplaires sur une carte */
typedef struct { int sorte, axe; V3 pivot, taille, col; float angle, vitesse, rayon, lum; Mesh m; } AnimG;
typedef struct { cJSON *modele; int n; AnimG g[ANIM_G]; } AnimM;
typedef struct { AnimM *a; M4 b; V3 p; short lot, mur; } AnimI;      /* lot : 0 la carte, 1 + k la façade k du village ; mur : caché avec ce mur (-1 : jamais) */
static AnimM *ANM[ANIM_M]; static int NANM;
static AnimI ANI[ANIM_I]; static int NANI;
/* ce que fait meubleFormes d'une forme animée : 0 la dessine avec les autres, au repos (aperçus, exports) ; 1 la note sur la carte
   (animeNoter) ; 2 la saute (le maillage d'un meuble posé : maison.h la dessine à part) */
static int ANIM_MODE; static short ANIM_LOT, ANIM_MUR = -1;
/* le héros : posé à chaque image par monde.h */
static struct { float x, z, angle; } ANH = {-99, -99, 0};

static void formeDessiner(Constr *c, cJSON *f, M4 base, int copie);      /* decors.h */
static int meublePoser(const char *sorte, M4 m, float alpha, float force);   /* maison.h : un meuble de meubles3d.json, ses mouvements ouverts à « force » */

static void animesVider(int lot) { int n = 0; for (int i = 0; i < NANI; i++) if (lot >= 0 && ANI[i].lot != lot) ANI[n++] = ANI[i]; NANI = n; }
/* les fichiers de modèles ont été relus : tout refaire */
static int ANIM_RELU;            /* combien de fois : la liste des meubles (MEUB, maison.h) garde des adresses d'ici et se refait aussi */
static void animesOublier(void) {
    ANIM_RELU++;
    for (int i = 0; i < NANM; i++) { for (int k = 0; k < ANM[i]->n; k++) liberer(&ANM[i]->g[k].m); free(ANM[i]); }
    NANM = NANI = 0;
}
static AnimG *animGroupe(AnimM *a, const AnimG *q) {
    for (int k = 0; k < a->n; k++) { AnimG *g = &a->g[k];
        if (g->sorte == q->sorte && g->sorte < AN_FLAMME && g->axe == q->axe && vlen(vsub(g->pivot, q->pivot)) < 1e-3f && fabsf(g->angle - q->angle) < 1e-3f
            && fabsf(g->vitesse - q->vitesse) < 1e-3f && fabsf(g->rayon - q->rayon) < 1e-3f) return g; }
    if (a->n >= ANIM_G) return NULL;
    a->g[a->n] = *q; return &a->g[a->n++];
}
/* les mouvements d'un modèle (NULL : rien ne bouge) */
static AnimM *animeModele(cJSON *modele) {
    if (!modele || !P3) return NULL;
    for (int i = 0; i < NANM; i++) if (ANM[i]->modele == modele) return ANM[i];
    int n = 0; cJSON *f; cJSON_ArrayForEach(f, cJSON_GetObjectItem(modele, "formes")) n += animSorte(f) != AN_RIEN;
    if (!n || NANM >= ANIM_M) return NULL;
    AnimM *a = (AnimM *)calloc(1, sizeof *a); a->modele = modele; ANM[NANM++] = a;
    static Constr parts[ANIM_G]; memset(parts, 0, sizeof parts);
    int note = COL_NOTE; COL_NOTE = 0; float (*lumn)(M4, V3, float) = LUMN; LUMN = NULL;      /* (son empreinte et sa lumière sont notées par meubleFormes) */
    cJSON_ArrayForEach(f, cJSON_GetObjectItem(modele, "formes")) {
        int s = animSorte(f); if (!s) continue;
        int miroir = cJSON_IsTrue(cJSON_GetObjectItem(f, "miroir")), rond = !strcmp(jstr(f, "forme", "boite"), "cylindre") || !strcmp(jstr(f, "forme", "boite"), "cone");
        for (int k = 0; k <= miroir; k++) {
            AnimG q = {0}; q.sorte = s; const char *ax = jstr(f, "axe", s == AN_HEURES || s == AN_MINUTES ? "z" : "y"); q.axe = ax[0] == 'x' ? 0 : ax[0] == 'z' ? 2 : 1;
            V3 pos = jv3(f, "pos", v3(0, 0, 0)); q.taille = jv3(f, "taille", v3(.1f, .1f, .1f));
            q.pivot = jv3(f, "pivot", s == AN_FLAMME ? v3(pos.x, pos.y - q.taille.y * (rond ? .5f : 1), pos.z) : pos);
            q.angle = (float)jnum(f, "angle", s == AN_OUVRE ? 100 : s == AN_COULISSE ? 20 : 8); q.vitesse = (float)jnum(f, "vitesse", s == AN_TOURNE ? 40 : 1);
            q.rayon = (float)jnum(f, "rayon", 1.4); q.col = couleurHex(jstr(f, "couleur", "#ffffff")); q.lum = (float)jnum(f, "lum", 0);
            if (k) { q.pivot.x = -q.pivot.x; if (q.axe != 0 || s == AN_COULISSE) q.angle = -q.angle; if (q.axe != 0) q.vitesse *= s == AN_TOURNE ? -1 : 1; if (s == AN_COULISSE && q.axe != 0) q.angle = -q.angle; }
            AnimG *g = animGroupe(a, &q); if (!g || s >= AN_FUMEE) continue;
            formeDessiner(&parts[g - a->g], f, m4id(), miroir ? k : -1);
        }
    }
    COL_NOTE = note; LUMN = lumn;
    for (int k = 0; k < a->n; k++) if (parts[k].n) a->g[k].m = envoyer(&parts[k]);
    return a;
}
/* un exemplaire de ce modèle sur la carte, au repère b (meubleFormes, ANIM_MODE 1) */
static void animeNoter(cJSON *modele, M4 b) {
    AnimM *a = animeModele(modele); if (!a || NANI >= ANIM_I) return;
    AnimI *i = &ANI[NANI++]; i->a = a; i->b = b; i->p = m4point(b, v3(0, 0, 0)); i->lot = ANIM_LOT; i->mur = ANIM_MUR;
}

/* ---------------------------------------------------------------- l'ouverture : de 0 à 1, selon le héros ; gardée d'une image à l'autre par place */
static struct { int cle; float v, t; } ANO[256];
static float animOuverture(V3 p, float rayon) {
    int cle = ((int)floorf(p.x * 5) * 7919 ^ (int)floorf(p.z * 5) * 104729 ^ (int)floorf(p.y * 5) * 31) | 1, k = (cle & 0x7fffffff) % 256;
    for (int n = 0; n < 8 && ANO[k].cle != cle && ANO[k].cle && TEMPS - ANO[k].t < 2 && TEMPS >= ANO[k].t; n++) k = (k + 1) & 255;
    if (ANO[k].cle != cle || TEMPS < ANO[k].t || TEMPS - ANO[k].t > 2) { ANO[k].cle = cle; ANO[k].v = 0; ANO[k].t = TEMPS; }
    float dx = p.x - ANH.x, dz = p.z - ANH.z, d = sqrtf(dx * dx + dz * dz);
    int but = d < rayon && (d < .3f || (dx * sinf(ANH.angle) + dz * cosf(ANH.angle)) / d > .25f);
    float dt = TEMPS - ANO[k].t; ANO[k].t = TEMPS; ANO[k].v = clampf(ANO[k].v + (but ? dt * 3.2f : -dt * 2.2f), 0, 1);
    float v = ANO[k].v; return v * v * (3 - 2 * v);
}
/* ---------------------------------------------------------------- la fumée et les étincelles : de petites boules rondes, toutes dans un seul dessin par image */
static Constr ANF; static GLuint ANF_VBO;
static float ANIM_FEU = 99;      /* le feu à étincelles le plus près du héros, cette image (sons3d.h : il crépite) */
#define BOUF_N 108
static V3 BOUF[BOUF_N];
static void animBouffee(V3 p, float r, V3 col, float lum) {
    if (!BOUF[0].y) { int n = 0; const int lon = 6, lat = 4;          /* une boule unité (rayon 1), faite une fois */
        for (int j = 0; j < lat; j++) for (int i = 0; i < lon; i++) {
            #define SP(t, q) v3(sinf(t) * sinf(q), cosf(t), sinf(t) * cosf(q))
            float t0 = PI * j / lat, t1 = PI * (j + 1) / lat, a0 = 2 * PI * i / lon, a1 = 2 * PI * (i + 1) / lon; V3 a = SP(t0, a0), b = SP(t1, a0), d = SP(t1, a1), e = SP(t0, a1);
            #undef SP
            if (j > 0) { BOUF[n++] = a; BOUF[n++] = b; BOUF[n++] = e; }
            if (j < lat - 1) { BOUF[n++] = b; BOUF[n++] = d; BOUF[n++] = e; } } }
    CU = CV = 0; CTEX = -1;
    for (int i = 0; i < BOUF_N; i++) cPoint(&ANF, vadd(p, vmul(BOUF[i], r)), BOUF[i], col, lum);
}
static void animSouffle(const AnimG *g, V3 p, float ech, float ph) {
    if (vlen(vsub(p, CAM)) > 26 || ANF.n > 40000) return;
    if (!boiteVisible(vadd(p, v3(-.6f, -.2f, -.6f)), vadd(p, v3(.9f, 2.2f, .6f)))) return;
    float t = g->taille.x * ech * (g->sorte == AN_FUMEE ? 1.7f : 1), h = g->taille.y * ech * 12;
    if (g->sorte == AN_FUMEE) for (int i = 0; i < 6; i++) {
        float f = fmodf(TEMPS * .16f * g->vitesse + i / 6.f + ph, 1), s = sinf(f * PI * .5f), gros = t * (.55f + 1.5f * f) * powf(1 - f, .4f) * clampf(f * 8, 0, 1);
        if (gros > .004f) animBouffee(vadd(p, v3(h * .28f * f * f + sinf(f * 7 + i * 2 + ph) * t * .5f, h * s, cosf(f * 5 + i + ph) * t * .4f)), gros, g->col, .35f); }
    else for (int i = 0; i < 6; i++) {          /* des étincelles qui sautent de la braise */
        float f = fmodf(TEMPS * (.7f + .13f * i) * g->vitesse + i * .37f + ph, 1); int n = (int)(TEMPS * (.7f + .13f * i) * g->vitesse + i * .37f + ph);
        float a = hachef(n, i, 3) * 6.28f, q = hachef(i, n, 5); if (q < .3f) continue;
        animBouffee(vadd(p, v3(cosf(a) * t * 3 * f, h * (f * 1.6f - f * f), sinf(a) * t * 1.5f * f)), t * .5f * (1 - f), g->col, 1); }
}
static void animesSoufflesDessiner(void) {
    if (!ANF.n) return;
    if (!ANF_VBO) glGenBuffers(1, &ANF_VBO);
    glBindBuffer(GL_ARRAY_BUFFER, ANF_VBO); glBufferData(GL_ARRAY_BUFFER, sizeof(float) * VF * ANF.n, ANF.v, GL_STREAM_DRAW);
    Mesh m = {ANF_VBO, ANF.n}; int autour = DESSIN_AUTOUR_ON; DESSIN_AUTOUR_ON = 0;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    dessiner(&m, m4id(), 1, 1, 1, .82f);
    glDisable(GL_BLEND); DESSIN_AUTOUR_ON = autour; ANF.n = 0;
}
/* ---------------------------------------------------------------- dessiner les mouvements d'un exemplaire ; force : l'ouverture voulue (0 à 1), -1 : selon le héros */
static M4 animRot(int axe, float a) { return axe == 0 ? m4rotX(a) : axe == 2 ? m4rotZ(a) : m4rotY(a); }
static void animeDessiner(AnimM *a, M4 b, V3 teinte, float alpha, float force) {
    if (!a) return;
    float ech = vlen(v3(b.m[0], b.m[1], b.m[2]));
    for (int k = 0; k < a->n; k++) {
        AnimG *g = &a->g[k]; V3 p = m4point(b, g->pivot); float ph = fmodf(fabsf(p.x * 3.7f + p.z * 5.3f), 1); M4 r;
        switch (g->sorte) {
        case AN_OUVRE: r = animRot(g->axe, g->angle * PI / 180 * (force >= 0 ? force : animOuverture(p, g->rayon))); break;
        case AN_COULISSE: { float d = g->angle / 100 * (force >= 0 ? force : animOuverture(p, g->rayon)); r = m4trans(v3(g->axe == 0 ? d : 0, g->axe == 1 ? d : 0, g->axe == 2 ? d : 0)); break; }
        case AN_TOURNE: r = animRot(g->axe, fmodf(TEMPS * g->vitesse, 360) * PI / 180); break;
        case AN_BALANCE: r = animRot(g->axe, g->angle * PI / 180 * sinf(TEMPS * 2.6f * g->vitesse + ph * 6)); break;
        case AN_HEURES: r = m4rotZ(-fmodf(heureJeu(), 12) * PI / 6); break;
        case AN_MINUTES: r = m4rotZ(-fmodf(heureJeu(), 1) * 2 * PI); break;
        case AN_FLAMME: { float t = TEMPS * g->vitesse + ph * 9 + k * 2.1f; r = m4mul(m4rotZ(.09f * sinf(t * 5.1f)), m4echelle(v3(1 + .08f * sinf(t * 11), 1 + .14f * sinf(t * 8.3f) + .1f * sinf(t * 19), 1))); break; }
        default: if (g->sorte == AN_ETINCELLES) { float d = hypotf(p.x - ANH.x, p.z - ANH.z); if (d < ANIM_FEU) ANIM_FEU = d; }
            animSouffle(g, p, ech, ph); continue;
        }
        if (!g->m.n) continue;
        dessiner(&g->m, m4mul(b, m4mul(m4trans(g->pivot), m4mul(r, m4trans(vmul(g->pivot, -1))))), teinte.x, teinte.y, teinte.z, alpha);
    }
}
/* tous ceux de la carte (monde.h, à chaque image) ; murs[k] : le mur k est caché (maison de poupée) */
static void animesDessiner(const int *mursCaches) {
    for (int i = 0; i < NANI; i++) { AnimI *q = &ANI[i];
        if (q->mur >= 0 && mursCaches && mursCaches[q->mur]) continue;
        if (vlen(vsub(q->p, CAM)) > 42 || !boiteVisible(vadd(q->p, v3(-2.2f, -.5f, -2.2f)), vadd(q->p, v3(2.2f, 6.5f, 2.2f)))) continue;
        animeDessiner(q->a, q->b, v3(1, 1, 1), 1, -1); }
}
