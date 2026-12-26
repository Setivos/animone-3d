/* maison.h — décorer sa maison (zone 1, étape 4), comme Animone 2D (maison.h, village.h) :
   - les meubles : les objets « meuble » du sac (boutiques, coffres, cadeaux) se posent sur une case de la maison
     (Menu → Décorer, seulement chez soi). On les range dans le sac d'un autre appui. Chaque étage a les siens.
     L'image d'un meuble vient de son nom : « meuble-<sorte>[-<style>] » (lit, chaise, baignoire… ; standard, noel, asie,
     rustique, moderne), dessiné par mobilier() de decors.h et teinté selon le style, ou avec la variante du style
     (son modèle et ses textures, « variantes » de meubles3d.json) quand il en a une ;
   - le sol et les murs : un choix de contenu/maison.json (sols : une tuile de l'intérieur ; murs : deux couleurs et un motif),
     gratuit, sur toute la maison (étage et sous-sol compris) ;
   - les vitrines (objets « vitrine » des cartes, au sous-sol) : les trouvailles d'une collection, exposées ;
   - en visite chez un voisin (village.h) : ses meubles, son sol et ses murs, que le NAS donne avec le village. */
#pragma once

#define MAX_STYLES 40
typedef struct { char id[32], nom[40], mot[24]; char sol; V3 c1, c2; int motif; } StyleMaison;
static StyleMaison SOLS[MAX_STYLES], MURS[MAX_STYLES], FACS[MAX_STYLES]; static int NSOLS = -1, NMURS, NFACS;
/* les sols des intérieurs : leur caractère dans les cartes (le même tableau que SOL_CAR de tools/convertir_cartes.py) */
static const struct { const char *nom; char c; } SOLS_INT[] = {
    {"parquet", 'a'}, {"parquet-clair", 'b'}, {"carrelage", 'j'}, {"carrelage-bleu", 'q'}, {"tapis-rose", 's'}, {"tapis-bleu", 'y'},
    {"tapis-vert", 'A'}, {"paillasson", 'B'}, {"tatami", 'C'}, {"pierre", 'D'}, {"parquet-sombre", 'E'}, {"marbre", 'F'},
    {"terre-battue", 'G'}, {"parquet-blanc", 'H'}, {"parquet-acajou", 'I'}, {"damier", 'J'}, {"carrelage-vert", 'K'},
    {"moquette-grise", 'L'}, {"moquette-violette", 'Q'}, {"tomettes", 'U'}, {"tapis-noel", 'V'}, {"moquette-arcade", 'Y'}};
static const char *solNomInt(char c) { for (size_t i = 0; i < sizeof SOLS_INT / sizeof *SOLS_INT; i++) if (SOLS_INT[i].c == c) return SOLS_INT[i].nom; return NULL; }
/* le motif des murs d'Animone 2D, en 3D : 0 uni, 1 des rayures, 2 un lambris en bas, 3 une frise (carte.h, construireMurs) */
static int motifMur(const char *m) {
    if (!strcmp(m, "uni")) return 0;
    if (!strcmp(m, "rayures") || !strcmp(m, "shoji") || !strcmp(m, "bande")) return 1;
    if (!strcmp(m, "lambris") || !strcmp(m, "planches") || !strcmp(m, "briques") || !strcmp(m, "pierre")) return 2;
    return 3;
}
static void stylesCharger(void) {
    if (NSOLS >= 0) return;
    NSOLS = NMURS = NFACS = 0;
    cJSON *j = lireJSON("maison.json"), *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "facades")) if (NFACS < MAX_STYLES) {      /* les façades : un bâtiment de decors.h */
        StyleMaison *s = &FACS[NFACS]; memset(s, 0, sizeof *s);
        snprintf(s->id, sizeof s->id, "%s", jstr(it, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        if (s->id[0]) NFACS++;
    }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "sols")) if (NSOLS < MAX_STYLES) {
        StyleMaison *s = &SOLS[NSOLS]; memset(s, 0, sizeof *s);
        snprintf(s->id, sizeof s->id, "%s", jstr(it, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        const char *t = jstr(it, "tuile", s->id);
        for (size_t k = 0; k < sizeof SOLS_INT / sizeof *SOLS_INT; k++) if (!strcmp(SOLS_INT[k].nom, t)) s->sol = SOLS_INT[k].c;
        if (s->id[0] && s->sol) NSOLS++;
    }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "murs")) if (NMURS < MAX_STYLES) {
        StyleMaison *s = &MURS[NMURS]; memset(s, 0, sizeof *s);
        snprintf(s->id, sizeof s->id, "%s", jstr(it, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        s->c1 = couleurHex(jstr(it, "couleur", "#f3e6d0")); s->c2 = couleurHex(jstr(it, "couleur2", "#e6d4b8")); s->motif = motifMur(jstr(it, "motif", "rayures")); snprintf(s->mot, sizeof s->mot, "%s", jstr(it, "motif", "rayures"));
        if (s->id[0]) NMURS++;
    }
    cJSON_Delete(j);
}
static int facadeNb(void) { stylesCharger(); return NFACS; }
static const char *facadeNom(int f) { stylesCharger(); return NFACS ? FACS[(f % NFACS + NFACS) % NFACS].nom : "Maison"; }
static int styleIdx(StyleMaison *L, int n, const char *id) { for (int i = 0; i < n; i++) if (!strcmp(L[i].id, id)) return i; return -1; }

/* ---------------------------------------------------------------- les meubles de la maison où l'on est (la mienne, ou celle du voisin) */
static int maisonVisite(void) { return VQ.visite && VQ.visiteT >= 1 && VQ.visiteT <= NB_TERRAINS; }
static const char *maisonSol(void) { return maisonVisite() ? VQ.t[VQ.visiteT].sol : P.maisonSol; }
static const char *maisonMur(void) { return maisonVisite() ? VQ.t[VQ.visiteT].mur : P.maisonMur; }
static int meublesN(void) { return maisonVisite() ? VQ.t[VQ.visiteT].nmeub : P.nmeubles; }
static Meuble *meubleK(int i) { return maisonVisite() ? &VQ.t[VQ.visiteT].meub[i] : &P.meubles[i]; }
/* la carte d'un meuble : « » pour le rez-de-chaussée (comme Animone 2D), sinon la pièce : étage, chambre, véranda… */
static const char *carteMeuble(void) { return strcmp(C.id, "ma-maison") ? C.id : ""; }
static int meubleIci(const Meuble *m) { return C.maison && !strcmp(m->carte, carteMeuble()); }

/* la sorte d'un meuble (pour mobilier()) et son style (une teinte), d'après l'identifiant de l'objet */
#define NSTYLES 9
static const char *STYLES_MEUBLE[NSTYLES] = {"standard", "noel", "asie", "rustique", "moderne", "cottage", "foret", "mer", "hiver"};   /* les 4 derniers : les ensembles (maison_plus.h) */
static void meubleSorte(const char *id, char *sorte, size_t n, int *style) {
    *style = 0;
    const char *s = strncmp(id, "meuble-", 7) ? id : id + 7; snprintf(sorte, n, "%s", s);
    for (int k = 0; k < NSTYLES; k++) { size_t l = strlen(sorte), ls = strlen(STYLES_MEUBLE[k]);
        if (l > ls + 1 && sorte[l - ls - 1] == '-' && !strcmp(sorte + l - ls, STYLES_MEUBLE[k])) { sorte[l - ls - 1] = 0; *style = k; } }
    if (!strcmp(sorte, "etagere") && *style == 0 && !strcmp(s, "etagere")) snprintf(sorte, n, "etagere-pots");   /* l'étagère d'origine */
    if (!strcmp(sorte, "lampe") && *style == 2) snprintf(sorte, n, "lanterne-papier");
    if (!strcmp(sorte, "etabli")) snprintf(sorte, n, "comptoir");
}
static const float TEINTES[NSTYLES][3] = {{1, 1, 1}, {1.12f, .86f, .86f}, {1.08f, .9f, .8f}, {.86f, .76f, .66f}, {.9f, .97f, 1.08f},
    {1.1f, .98f, .92f}, {.86f, 1.02f, .8f}, {.86f, 1, 1.12f}, {1, 1.05f, 1.14f}};
/* un meuble qui ne bloque pas le passage : on marche dessus (ou dessous, pour une arche) ; « plat » dans meubles3d.json : un chemin du jardin */
static int meublePlat(const char *sorte) { return !strcmp(sorte, "tapis") || !strcmp(sorte, "coussin") || cJSON_IsTrue(cJSON_GetObjectItem(meubleFiche(sorte), "plat")); }
/* l'orientation : dos au mur le plus proche (comme mobilier() pour les meubles des cartes) */
static float meubleAngle(int x, int z) {
    int dh = z, db = C.H - 1 - z, dg = x, dd = C.L - 1 - x, m = dh; float a = 0;
    if (db < m) { m = db; a = PI; }
    if (dg < m) { m = dg; a = PI / 2; }
    if (dd < m) { a = -PI / 2; }
    return a;
}

/* comment un meuble posé est tourné : le choix du joueur (r : 1 à 4), sinon dos au mur ; dehors : vers le chemin (+z) */
static float meubleTour(int x, int z, int r) { return r >= 1 && r <= 4 ? (r - 1) * PI / 2 : C.maison ? meubleAngle(x, z) : 0; }
/* le tour suivant, en partant de l'orientation que l'on voit */
static int meubleTourSuivant(int x, int z, int r) { if (r < 1 || r > 4) r = 1 + ((int)lroundf(meubleTour(x, z, 0) / (PI / 2)) + 4) % 4; return r % 4 + 1; }
/* une clôture, un muret, une haie du jardin (« relier » dans meubles3d.json) : le centre, puis un bras vers chaque voisin de la même
   sorte (même règle que decorJSONDessiner, decors.h) ; liens : 1 à droite, 2 en haut, 4 à gauche, 8 en bas, 16 à 128 en diagonale */
static int meubleRelie(const char *sorte) { return cJSON_IsTrue(cJSON_GetObjectItem(meubleFiche(sorte), "relier")); }
static void meubleRelier(Constr *c, cJSON *d, M4 base, int liens) {
    M4 garde = MB; if (liens <= 0) liens = 1 | 4;
    FORMES_BRAS = 0; MB = base; meubleFormes(c, d);
    FORMES_BRAS = 1; for (int i = 0; i < 4; i++) if (liens & (1 << i)) { MB = m4mul(base, m4rotY(i * PI / 2)); meubleFormes(c, d); }
    FORMES_BRAS = 2; for (int i = 0; i < 4; i++) if ((liens & (1 << i)) && (liens & (1 << ((i + 1) & 3))) && (liens & (16 << i))) { MB = m4mul(base, m4rotY(i * PI / 2)); meubleFormes(c, d); }
    FORMES_BRAS = -1; MB = garde;
}

/* le style a-t-il sa propre variante (son modèle, ses textures) dans meubles3d.json ? sinon : le modèle de base, teinté */
static int meubleAVariante(const char *sorte, int st) { return st > 0 && varianteDe(meubleJSON(sorte), STYLES_MEUBLE[st]) != NULL; }
/* les maillages des meubles : un par sorte (et par style qui a sa variante), faits à la demande */
static struct { char sorte[28]; int st; Mesh m; AnimM *a; Lumiere lum; V3 mn, mx; } MEUB[320];     /* a : ses pièces qui bougent (anime3d.h) ; lum : la lumière qu'il fait (r = 0 : aucune ; eclairage.h) */
static int NMEUB;
static int meubleMaille(const char *sorte, int st) {
    if (!meubleAVariante(sorte, st)) st = 0;
    for (int i = 0; i < NMEUB; i++) if (!strcmp(MEUB[i].sorte, sorte) && MEUB[i].st == st) return i;
    if (NMEUB >= 320) return 0;
    Constr c = {0};
    MEUBLE_VARIANTE = st ? STYLES_MEUBLE[st] : NULL;
    int nl = NLUM; if (NLUM < MAX_LUM) { lumDebut(sorte, v3(0, 0, 0), 0, 0); LN.soir = 0; }      /* une lampe, une cheminée : sa lumière, posée avec lui (meubleLumiere) */
    ANIM_MODE = 2; int ok = 1; if (meubleRelie(sorte) && meubleJSON(sorte)) meubleRelier(&c, meubleJSON(sorte), m4id(), 0); else ok = mobilier(&c, sorte, v3(0, 0, 0), 1, 0, 3, 3); ANIM_MODE = 0;      /* sans ses pièces qui bougent : MEUB[].a (anime3d.h) */
    lumFin(); memset(&MEUB[NMEUB].lum, 0, sizeof MEUB[NMEUB].lum); if (NLUM > nl) MEUB[NMEUB].lum = LUMI[nl]; NLUM = nl;
    MEUBLE_VARIANTE = NULL;
    { cJSON *mj = meubleJSON(sorte), *v = varianteDe(mj, st ? STYLES_MEUBLE[st] : NULL); MEUB[NMEUB].a = animeModele(v ? v : mj); }
    if (!ok)       /* une sorte inconnue : une caisse en bois */
        { cBoite(&c, transfo(v3(0, .25f, 0), v3(0, 0, 0), v3(.3f, .25f, .3f)), couleurHex("#a8743e"), 0);
          cBoite(&c, transfo(v3(0, .25f, .301f), v3(0, 0, 0), v3(.22f, .17f, .001f)), couleurHex("#6b4426"), 0); }
    snprintf(MEUB[NMEUB].sorte, sizeof MEUB[NMEUB].sorte, "%s", sorte); MEUB[NMEUB].st = st;
    { V3 mn = v3(9, 9, 9), mx = v3(-9, -9, -9); for (int i = 0; i < c.n; i++) { const float *q = c.v + i * VF; mn = v3(fminf(mn.x, q[0]), fminf(mn.y, q[1]), fminf(mn.z, q[2])); mx = v3(fmaxf(mx.x, q[0]), fmaxf(mx.y, q[1]), fmaxf(mx.z, q[2])); }
      MEUB[NMEUB].mn = mn; MEUB[NMEUB].mx = mx; }      /* sa taille : pour cadrer son icône (meubleIconeRendre) */
    MEUB[NMEUB].m = envoyer(&c);
    return NMEUB++;
}
static Mesh *meubleMesh(const char *sorte, int st) { return &MEUB[meubleMaille(sorte, st)].m; }
/* un meuble hors de la maison (le coffre d'une carte, la cuisinière…) : 0 s'il n'est pas dans meubles3d.json */
static int meublePoser(const char *sorte, M4 m, float alpha, float force) {
    if (!meubleJSON(sorte)) return 0;
    int k = meubleMaille(sorte, 0); dessiner(&MEUB[k].m, m, 1, 1, 1, alpha); animeDessiner(MEUB[k].a, m, v3(1, 1, 1), alpha, force);
    return 1;
}
/* la lumière d'un meuble posé chez soi ou sur son terrain : retenue pour l'image suivante (lumPosee, eclairage.h) */
static void meubleLumiere(const Mesh *me, M4 m) {
    for (int i = 0; i < NMEUB; i++) if (&MEUB[i].m == me) { if (MEUB[i].lum.r > 0) { Lumiere l = MEUB[i].lum; l.p = m4point(m, l.p); lumPosee(l); } return; }
}
/* un meuble dessiné au repère m (posé au centre de sa case, ou sur un autre meuble pour un petit objet) */
static void meubleDessinerM(const char *id, M4 m, float alpha, float pulse) {
    char sorte[28]; int st; meubleSorte(id, sorte, sizeof sorte, &st);
    V3 p = m4point(m, v3(0, 0, 0)); Mesh *me = meubleMesh(sorte, st);
    if (alpha >= 1) meubleLumiere(me, m);
    if (!boiteVisible(vadd(p, v3(-.6f, 0, -.6f)), vadd(p, v3(.6f, 2.2f, .6f)))) return;
    const float *t = TEINTES[meubleAVariante(sorte, st) ? 0 : st];      /* une variante a ses couleurs : pas de teinte */
    if (alpha < 1) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
    int k = meubleMaille(sorte, st);
    dessiner(&MEUB[k].m, m, t[0] * pulse, t[1] * pulse, t[2] * pulse, alpha);
    animeDessiner(MEUB[k].a, m, v3(t[0] * pulse, t[1] * pulse, t[2] * pulse), alpha, alpha < 1 ? 0 : -1);
    if (alpha < 1) glDisable(GL_BLEND);
}
/* l'icône d'un meuble (icones.h) : son modèle, vu de trois quarts, avec un contour foncé comme les icônes dessinées */
static GLuint meubleIconeRendre(const char *id) {
    enum { T_MI = 256 };
    char sorte[28]; int st; Mesh ma; V3 mn, mx; AnimM *anim = NULL; const float *t = TEINTES[0];
    if (!fauneMaille(id, &ma, &mn, &mx)) {                 /* un poisson, un insecte (faune.h) ; sinon un meuble */
        meubleSorte(id, sorte, sizeof sorte, &st); if (!meubleJSON(sorte)) return 0;
        int k = meubleMaille(sorte, st); if (!MEUB[k].m.n) return 0;
        ma = MEUB[k].m; mn = MEUB[k].mn; mx = MEUB[k].mx; anim = MEUB[k].a; t = TEINTES[meubleAVariante(sorte, st) ? 0 : st]; }
    GLint avant = 0, vue[4]; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &avant); glGetIntegerv(GL_VIEWPORT, vue); GLboolean ciseaux = glIsEnabled(GL_SCISSOR_TEST);
    GLuint tex, prof, fbo;
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, T_MI, T_MI, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenRenderbuffers(1, &prof); glBindRenderbuffer(GL_RENDERBUFFER, prof); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, T_MI, T_MI);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, prof);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
        M4 vp0 = VP; V3 cam0 = CAM; Ambiance amb0 = SCENE_A, a = C.amb; int note0;
        if (ciseaux) glDisable(GL_SCISSOR_TEST);
        a.nuit = 0; a.brumeProche = 50; a.brumeLoin = 100; a.soleil = v3(.4f, .8f, .6f); a.soleilC = v3(1, .97f, .9f); a.ciel = v3(.78f, .82f, .88f); a.sol = v3(.6f, .54f, .48f);
        V3 c = v3((mn.x + mx.x) / 2, (mn.y + mx.y) / 2, (mn.z + mx.z) / 2); float r = fmaxf(.12f, vlen(vsub(mx, mn)) / 2);
        V3 oeil = vadd(c, vmul(vnorm(v3(.75f, .62f, 1.1f)), r * 3.35f));
        glViewport(0, 0, T_MI, T_MI); glDepthMask(GL_TRUE); glClearColor(.36f, .2f, .12f, 0); glClear(GL_COLOR_BUFFER_BIT);
        for (int p = 0; p < 9; p++) {                 /* huit fois en foncé, un peu décalé, puis pour de vrai ; à l'envers, comme une image lue d'un fichier */
            float an = p * 2 * PI / 8; int dx = p < 8 ? (int)roundf(cosf(an) * 5) : 0, dy = p < 8 ? (int)roundf(sinf(an) * 5) : 0;
            glViewport(dx, dy, T_MI, T_MI); glClear(GL_DEPTH_BUFFER_BIT);
            scene3D(m4regard(oeil, c, v3(0, 1, 0)), m4mul(m4echelle(v3(1, -1, 1)), m4persp(36 * PI / 180, 1, .05f, 40)), oeil, &a); glFrontFace(GL_CW); note0 = ECL.note; ECL.note = 0;
            float s = p < 8 ? .22f : 1; if (p < 8) glUniform1f(U3.brut, 1);
            dessiner(&ma, m4id(), t[0] * s, t[1] * s * (p < 8 ? .8f : 1), t[2] * s * (p < 8 ? .7f : 1), 1);
            animeDessiner(anim, m4id(), v3(t[0] * s, t[1] * s, t[2] * s), 1, 0);
            if (p < 8) glUniform1f(U3.brut, 0);
            ECL.note = note0;
        }
        glFrontFace(GL_CCW);
        VP = vp0; CAM = cam0; SCENE_A = amb0; plansCalculer();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)avant); glDeleteFramebuffers(1, &fbo); glDeleteRenderbuffers(1, &prof);
    glViewport(vue[0], vue[1], vue[2], vue[3]); if (ciseaux) glEnable(GL_SCISSOR_TEST);
    return tex;
}
static M4 meubleRepere(int x, int z, int r) { return m4mul(m4trans(v3(x + .5f, hauteurSol(x + .5f, z + .5f), z + .5f)), m4rotY(meubleTour(x, z, r))); }
static void meubleDessiner(const char *id, int x, int z, int r, float alpha, float pulse) { meubleDessinerM(id, meubleRepere(x, z, r), alpha, pulse); }

/* ---------------------------------------------------------------- les petits objets (demande de steve, 2026-12-21)
   Un pot de fleurs, une tasse… se pose sur une table, un comptoir, une commode. Dans meubles3d.json (page d'admin → Meubles 3D) :
   « petit » : true = un petit objet ; « dessus » : {"haut": m, "centre": [x, z], "place": [demi-largeur, demi-profondeur], "places": n}
   = le plateau d'un meuble où l'on en pose (n au plus, PETITS_MAX sans « places »). Les petits objets sont des meubles comme les autres
   (P.meubles, la sauvegarde, la visite) : ceux d'une case vont sur le meuble de la case, en rang le long du plateau ; sans meuble
   (ou sur un tapis), par terre. */
#define PETITS_MAX 3
static int meublePetit(const char *id) { char so[28]; int st; meubleSorte(id, so, sizeof so, &st); return cJSON_IsTrue(cJSON_GetObjectItem(meubleFiche(so), "petit")); }
typedef struct { float h, cx, cz, dx, dz; int places; } Dessus;
static float jIdx(cJSON *a, int i, float def) { cJSON *v = cJSON_GetArrayItem(a, i); return cJSON_IsNumber(v) ? (float)v->valuedouble : def; }
static int meubleDessus(const char *id, Dessus *d) {
    char so[28]; int st; meubleSorte(id, so, sizeof so, &st);
    cJSON *j = cJSON_GetObjectItem(meubleFiche(so), "dessus"); if (!cJSON_IsObject(j)) return 0;
    cJSON *c = cJSON_GetObjectItem(j, "centre"), *pl = cJSON_GetObjectItem(j, "place");
    d->h = (float)jnum(j, "haut", .45); d->cx = jIdx(c, 0, 0); d->cz = jIdx(c, 1, 0); d->dx = jIdx(pl, 0, .3f); d->dz = jIdx(pl, 1, .2f);
    d->places = (int)jnum(j, "places", PETITS_MAX); if (d->places < 1) d->places = 1; if (d->places > PETITS_MAX) d->places = PETITS_MAX;
    return 1;
}
/* combien de petits objets sur ce meuble (sup : son id, NULL = par terre ; 0 = on n'y pose rien) */
static int petitsPlaces(const char *sup) {
    if (!sup) return PETITS_MAX;
    char so[28]; int st; meubleSorte(sup, so, sizeof so, &st); if (meublePlat(so)) return PETITS_MAX;    /* sur un tapis : par terre */
    Dessus d; return meubleDessus(sup, &d) ? d.places : 0;
}
/* le repère du k-ième des np petits objets de la case (x, z), sur le meuble sup (son id) ou par terre */
static M4 petitRepere(int x, int z, int r, const char *sup, int k, int np) {
    Dessus d = {0, 0, 0, .3f, .2f, PETITS_MAX};
    if (sup && petitsPlaces(sup) && !meubleDessus(sup, &d)) d.h = 0;
    float t = np > 1 ? -1 + 2 * (k + .5f) / np : 0;
    return m4mul(meubleRepere(x, z, r), m4trans(v3(d.cx + t * d.dx * .75f, d.h, d.cz)));
}
/* dessiner une liste de meubles : les petits objets sur le meuble de leur case */
/* le repère du i-ème meuble d'une liste : les petits objets sur le meuble de leur case (pt : ceux qui sont petits) */
static M4 meubleListeRepere(Meuble **L, int n, const signed char *pt, int i) {
    if (!pt[i]) return meubleRepere(L[i]->x, L[i]->z, L[i]->r);
    const char *sup = NULL; int k = 0, np = 0, tour = L[i]->r;
    for (int j = 0; j < n; j++) if (L[j]->x == L[i]->x && L[j]->z == L[i]->z && !strcmp(L[j]->carte, L[i]->carte)) {
        if (!pt[j]) { if (!sup) { sup = L[j]->id; tour = L[j]->r; } } else { if (j < i) k++; np++; } }
    return petitRepere(L[i]->x, L[i]->z, tour, sup, k, np);
}
static void meublesDessinerListe(Meuble **L, int n) {
    static signed char pt[MAX_MEUBLES]; if (n > MAX_MEUBLES) n = MAX_MEUBLES;
    for (int i = 0; i < n; i++) pt[i] = (signed char)meublePetit(L[i]->id);
    for (int i = 0; i < n; i++) meubleDessinerM(L[i]->id, meubleListeRepere(L, n, pt, i), 1, 1);
}

/* ---------------------------------------------------------------- le jardin d'un terrain (idée 12, steve 2026-12-23) : toutes ses
   décorations dans un seul maillage, refait quand on en pose ou en range une ; les clôtures, murets et haies se relient ; ce qui bouge
   (balançoire, eau de la fontaine) et les lumières sont dessinés à part, de près seulement. */
static struct { unsigned cle; Mesh m; V3 mn, mx; struct { AnimM *a; M4 b; int lum; } v[MAX_DEHORS]; int nv; } TJAR[NB_TERRAINS + 1];
static unsigned jardinCle(const Meuble *L, int n) {
    unsigned h = 2166136261u ^ (unsigned)n; const char *q;
    for (int i = 0; i < n; i++) { for (q = L[i].id; *q; q++) h = (h ^ (unsigned char)*q) * 16777619u; h = (h ^ (unsigned)(L[i].x * 512 + L[i].z * 8 + L[i].r)) * 16777619u; }
    return h ? h : 1;
}
static int jardinMeme(const Meuble *L, int n, const char *id, int x, int z) { for (int i = 0; i < n; i++) if (L[i].x == x && L[i].z == z && !strcmp(L[i].id, id)) return 1; return 0; }
static int jardinLiens(const Meuble *L, int n, const Meuble *m) {
    static const int D[8][2] = {{1, 0}, {0, -1}, {-1, 0}, {0, 1}, {1, -1}, {-1, -1}, {-1, 1}, {1, 1}};
    int b = 0; for (int i = 0; i < 8; i++) if (jardinMeme(L, n, m->id, m->x + D[i][0], m->z + D[i][1])) b |= 1 << i;
    return b;
}
static void jardinConstruire(int t, Meuble *L, int n) {
    liberer(&TJAR[t].m); TJAR[t].nv = 0; TJAR[t].mn = v3(1e6f, -1, 1e6f); TJAR[t].mx = v3(-1e6f, 6, -1e6f);
    Constr c = {0}; static signed char pt[MAX_DEHORS]; static Meuble *LP[MAX_DEHORS]; if (n > MAX_DEHORS) n = MAX_DEHORS;
    for (int i = 0; i < n; i++) { LP[i] = &L[i]; pt[i] = (signed char)meublePetit(L[i].id); }
    for (int i = 0; i < n; i++) {
        char so[28]; int st; meubleSorte(L[i].id, so, sizeof so, &st); int k = meubleMaille(so, st); M4 b = meubleListeRepere(LP, n, pt, i);
        cJSON *d = meubleJSON(so), *va = varianteDe(d, st ? STYLES_MEUBLE[st] : NULL); if (va) d = va;
        TJAR[t].mn.x = fminf(TJAR[t].mn.x, L[i].x - .5f); TJAR[t].mn.z = fminf(TJAR[t].mn.z, L[i].z - .5f); TJAR[t].mx.x = fmaxf(TJAR[t].mx.x, L[i].x + 1.5f); TJAR[t].mx.z = fmaxf(TJAR[t].mx.z, L[i].z + 1.5f);
        int n0 = c.n; ANIM_MODE = 2;
        if (d && meubleRelie(so)) { int li = jardinLiens(L, n, &L[i]); meubleRelier(&c, d, li & 15 ? m4trans(m4point(b, v3(0, 0, 0))) : b, li); }
        else if (d) { M4 garde = MB; MB = b; meubleFormes(&c, d); MB = garde; }
        ANIM_MODE = 0;
        const float *te = TEINTES[va ? 0 : st]; if (st && !va) for (int v = n0; v < c.n; v++) for (int q = 0; q < 3; q++) c.v[(size_t)v * VF + 6 + q] *= te[q];
        if (TJAR[t].nv < MAX_DEHORS && (MEUB[k].a || MEUB[k].lum.r > 0)) { int v = TJAR[t].nv++; TJAR[t].v[v].a = MEUB[k].a; TJAR[t].v[v].b = b; TJAR[t].v[v].lum = MEUB[k].lum.r > 0 ? k + 1 : 0; }
    }
    if (c.n) TJAR[t].m = envoyer(&c); else { free(c.v); memset(&TJAR[t].m, 0, sizeof TJAR[t].m); }
}
static void jardinDessiner(int t, Meuble *L, int n) {
    unsigned cle = jardinCle(L, n); if (TJAR[t].cle != cle) { jardinConstruire(t, L, n); TJAR[t].cle = cle; }
    if (!n || !TJAR[t].m.n) return;
    V3 ce = vmul(vadd(TJAR[t].mn, TJAR[t].mx), .5f); if (vlen(vsub(ce, CAM)) > 60 || !boiteVisible(TJAR[t].mn, TJAR[t].mx)) return;
    dessinerM(&TJAR[t].m, m4id());
    for (int i = 0; i < TJAR[t].nv; i++) { V3 p = m4point(TJAR[t].v[i].b, v3(0, 0, 0)); if (vlen(vsub(p, CAM)) > 26) continue;
        if (TJAR[t].v[i].lum) { Lumiere l = MEUB[TJAR[t].v[i].lum - 1].lum; l.p = m4point(TJAR[t].v[i].b, l.p); lumPosee(l); }
        if (TJAR[t].v[i].a && boiteVisible(vadd(p, v3(-.8f, 0, -.8f)), vadd(p, v3(.8f, 2.4f, .8f)))) animeDessiner(TJAR[t].v[i].a, TJAR[t].v[i].b, v3(1, 1, 1), 1, -1); }
}
static void jardinsOublier(void) { for (int t = 0; t <= NB_TERRAINS; t++) { liberer(&TJAR[t].m); TJAR[t].cle = 0; TJAR[t].nv = 0; } }      /* (une autre carte : les hauteurs du sol ont changé) */

/* ---------------------------------------------------------------- à la lecture de la carte (carte.h) : le sol et les murs */
static void maisonStyleCarte(void) {
    stylesCharger();
    int s = styleIdx(SOLS, NSOLS, maisonSol());
    if (s >= 0) for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) if (C.sol[y][x] != 'B') C.sol[y][x] = SOLS[s].sol;   /* (pas le paillasson) */
    int m = styleIdx(MURS, NMURS, maisonMur());
    if (m >= 0) { C.mur = MURS[m].c1; C.mur2 = MURS[m].c2; C.murMotif = MURS[m].motif; snprintf(MUR_NOM, sizeof MUR_NOM, "%s", MURS[m].mot); }
}
static Meuble *dehorsVus(int *n);
/* à l'arrivée (vie.h, vieCarte) : les meubles bloquent leur case */
static void maisonCarte(void) {
    jardinsOublier();
    if (fermeIci()) { int n; Meuble *L = dehorsVus(&n);       /* les décorations du domaine bloquent leur case */
        for (int i = 0; i < n; i++) { char so[28]; int st; meubleSorte(L[i].id, so, sizeof so, &st);
            if (!meublePlat(so) && L[i].x >= 0 && L[i].z >= 0 && L[i].x < C.L && L[i].z < C.H) { C.bloque[L[i].z][L[i].x] = 1; C.haut[L[i].z][L[i].x] = 10; } }
        return; }
    if (!C.maison) return;
    for (int i = 0; i < meublesN(); i++) { Meuble *m = meubleK(i); if (!meubleIci(m) || m->x < 0 || m->z < 0 || m->x >= C.L || m->z >= C.H) continue;
        char sorte[28]; int st; meubleSorte(m->id, sorte, sizeof sorte, &st);
        if (!meublePlat(sorte)) { C.bloque[m->z][m->x] = 1; C.haut[m->z][m->x] = 10; } }
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_VITRINE) {     /* une vitrine : on ne passe pas au travers */
        int x = (int)C.pnj[i].x, z = (int)C.pnj[i].z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; C.haut[z][x] = 14; } }
}
/* recharger la carte (le sol ou les murs ont changé) sans bouger le joueur */
static void maisonRecharger(void) {
    float x = M.x, z = M.z, a = M.angle, ca = M.camAngle; char id[40]; snprintf(id, sizeof id, "%s", C.id);
    C.id[0] = 0; mondeEntrer(id, x, z);       /* (C.id vidé : mondeEntrer relit la carte) */
    M.angle = a; M.camAngle = ca; M.banniere = 0;
}

/* ---------------------------------------------------------------- décorer (Menu → Décorer, chez soi) */
static struct {
    int on, mode;                 /* mode : 0 les meubles, 1 le sol, 2 les murs */
    int dehors;                   /* on arrange son domaine : décorations, sols, éléments à déplacer (domaine.h) */
    int x, z, sel;                /* le curseur ; le meuble choisi dans la liste */
    int rot;                      /* le tour du prochain meuble posé (0 : tout seul, dos au mur ; ZL, G ou le bouton « Tourner ») */
    char liste[200][32]; int nliste;
    int vide;                     /* la main vide : A range ce qui est sur la case (le petit objet du dessus d'abord) */
    char msg[120];
} DEC;
/* les meubles du sac ; dans son jardin : ce qui est fait pour lui (« jardin » dans meubles3d.json) d'abord, dans la maison : à la fin */
static void decorListe(void) {
    char avant[32]; snprintf(avant, sizeof avant, "%s", DEC.sel < DEC.nliste ? DEC.liste[DEC.sel] : ""); DEC.nliste = 0;
    for (int tour = 0; tour < 2; tour++) for (int i = 0; i < P.nsac && DEC.nliste < 200; i++) if (P.sac[i].n > 0 && !strcmp(jstr(objetDe(P.sac[i].id), "type", ""), "meuble")) {
        char so[28]; int st; meubleSorte(P.sac[i].id, so, sizeof so, &st); int j = cJSON_IsTrue(cJSON_GetObjectItem(meubleFiche(so), "jardin"));
        if (j == (DEC.dehors ? !tour : tour)) snprintf(DEC.liste[DEC.nliste++], 32, "%s", P.sac[i].id); }
    for (int i = 0; i < DEC.nliste; i++) if (!strcmp(DEC.liste[i], avant)) DEC.sel = i;
    if (DEC.sel >= DEC.nliste) DEC.sel = DEC.nliste ? DEC.nliste - 1 : 0;
}
static int monTerrainIci(void) { return fermeIci() && !fermeVisite(); }
static int decorPossible(void) { return (C.maison && !maisonVisite()) || monTerrainIci(); }
static int jardinMax(void);      /* maison_plus.h : maison3d.json → jardin → max */
/* les meubles qu'on décore : ceux de la maison, ou les décorations du domaine */
static Meuble *decorL(int **n, int *max) {
    if (DEC.dehors) { *n = &P.ndehors; *max = jardinMax(); return P.dehors; }
    *n = &P.nmeubles; *max = MAX_MEUBLES; return P.meubles;
}
/* domaine.h */
static int domPieceIci(int x, int y); static void domaineAgir(void); static void domaineSuivant(int d); static void domaineBouton(void); static void domaineTic(float dt); static void domaineFermer(void);
static const char *domaineActionNom(void); static const char *domaineBoutonNom(void); static void domaineChoixNom(char *b, size_t n, char *b2, size_t n2); static void domaineDecorDessiner3D(void);
/* une case de mon domaine où poser une décoration : pas dans un enclos (on s'y promène), pas sur un élément (il se déplace d'un bloc), pas devant l'entrée */
static int dehorsPermis(int x, int z) {
    if (x < 1 || z < 1 || x >= C.L - 1 || z >= C.H - 1) return 0;
    return domPieceIci(x, z) < 0;
}
static void decorOuvrir(void) {
    memset(&DEC, 0, sizeof DEC); DEC.on = 1; DEC.dehors = fermeIci();
    DEC.x = (int)floorf(M.x + sinf(M.angle)); DEC.z = (int)floorf(M.z + cosf(M.angle));     /* la case devant le joueur */
    if (DEC.x < 0 || DEC.z < 0 || DEC.x >= C.L || DEC.z >= C.H) { DEC.x = (int)M.x; DEC.z = (int)M.z; }
    decorListe();
    snprintf(DEC.msg, sizeof DEC.msg, "%s", DEC.dehors ? "Pose des décorations, repeins le sol ou déplace la maison et les enclos !" : !DEC.nliste ? "Tu n'as pas de meuble dans ton sac : on en vend à la boutique !" : "Choisis un meuble et une place.");
}
/* ce qu'il y a sur une case (dans la liste qu'on décore) : le meuble (*sup, -1 = aucun) et les petits objets (pe, dans l'ordre) */
static int decorCase(int x, int z, int *sup, int *pe) {
    int *n, max, np = 0; Meuble *L = decorL(&n, &max); *sup = -1;
    for (int i = 0; i < *n; i++) if ((DEC.dehors || meubleIci(&L[i])) && L[i].x == x && L[i].z == z) {
        if (meublePetit(L[i].id)) { if (np < PETITS_MAX * 2) pe[np++] = i; } else if (*sup < 0) *sup = i; }
    return np;
}
/* une place libre : pas un mur, pas un meuble de la carte, pas devant une porte, pas sous les pieds du joueur */
static int decorLibre(int x, int z) {
    if (x < 0 || z < 0 || x >= C.L || z >= C.H || C.bloque[z][x]) return 0;
    if (DEC.dehors && !dehorsPermis(x, z)) return 0;
    if (x == (int)floorf(M.x) && z == (int)floorf(M.z)) return 0;
    for (int i = 0; i < C.npass; i++) if (abs(C.pass[i].x - x) + abs(C.pass[i].y - z) <= 1) return 0;
    for (int i = 0; i < C.npnj; i++) if ((int)C.pnj[i].x == x && (int)C.pnj[i].z == z && C.pnj[i].sorte != HB_LUMIERE) return 0;
    return 1;
}
/* ce que fait A sur la case du curseur */
enum { DA_POSER, DA_DESSUS, DA_RANGER, DA_PLEIN, DA_RIEN };
static const char *decorChoix(void) { return DEC.vide || !DEC.nliste ? NULL : DEC.liste[DEC.sel]; }
static int decorAction(void) {
    int sup, pe[PETITS_MAX * 2], np = decorCase(DEC.x, DEC.z, &sup, pe), *n, max; Meuble *L = decorL(&n, &max);
    const char *id = decorChoix();
    if (id && meublePetit(id) && (sup >= 0 || np)) {
        int pl = petitsPlaces(sup >= 0 ? L[sup].id : NULL), parTerre = sup < 0 || !meubleDessus(L[sup].id, &(Dessus){0});
        if (pl && np < pl && (np || !parTerre || decorLibre(DEC.x, DEC.z))) return DA_DESSUS;
        if (pl && sup >= 0 && np >= pl) return DA_PLEIN;
    }
    if (sup >= 0 || np) return DA_RANGER;
    return id ? DA_POSER : DA_RIEN;
}
/* la case se libère quand il n'y reste rien qui bloque */
static void decorCaseMaj(int x, int z) {
    int *n, max, b = 0; Meuble *L = decorL(&n, &max);
    for (int i = 0; i < *n; i++) if ((DEC.dehors || meubleIci(&L[i])) && L[i].x == x && L[i].z == z) {
        char so[28]; int st; meubleSorte(L[i].id, so, sizeof so, &st); b |= !meublePlat(so); }
    C.bloque[z][x] = b; C.haut[z][x] = b ? 10 : 0;
}
static void maisonPlusMaj(void);      /* maison_plus.h : les ensembles complets, la note */
static void decorPoser(void) {
    int *n, max; Meuble *L = decorL(&n, &max);
    int sup, pe[PETITS_MAX * 2], np = decorCase(DEC.x, DEC.z, &sup, pe), a = decorAction();
    if (a == DA_RANGER) {                           /* on range dans le sac : le dernier petit objet posé d'abord, puis le meuble */
        int m = np ? pe[np - 1] : sup;
        sacAjouter(L[m].id, 1); snprintf(DEC.msg, sizeof DEC.msg, "%s rangé dans le sac.", nomObjet(L[m].id));
        memmove(&L[m], &L[m + 1], sizeof(Meuble) * (size_t)(*n - m - 1)); (*n)--;
        decorCaseMaj(DEC.x, DEC.z); decorListe(); maisonPlusMaj(); sauvegarder(); return;
    }
    if (a == DA_PLEIN) { snprintf(DEC.msg, sizeof DEC.msg, "Plus de place sur %s. Main vide (X) pour ranger.", nomObjet(L[sup].id)); return; }
    if (a == DA_RIEN) { snprintf(DEC.msg, sizeof DEC.msg, DEC.nliste ? "Tu as la main vide : X pour choisir un meuble." : "Tu n'as plus de meuble dans ton sac."); return; }
    if (*n >= max) { snprintf(DEC.msg, sizeof DEC.msg, DEC.dehors ? "Ton domaine est déjà bien décoré (%d au plus) !" : "Ta maison est pleine (%d meubles au plus) !", max); return; }
    if (a == DA_POSER && !decorLibre(DEC.x, DEC.z)) { snprintf(DEC.msg, sizeof DEC.msg, DEC.dehors && !dehorsPermis(DEC.x, DEC.z) ? "La place est prise : onglet « Déplacer » pour la libérer." : "Pas de place ici."); return; }
    const char *id = DEC.liste[DEC.sel]; Meuble *k = &L[(*n)++];
    snprintf(k->id, sizeof k->id, "%s", id); k->x = DEC.x; k->z = DEC.z; snprintf(k->carte, sizeof k->carte, "%s", DEC.dehors ? FERME : carteMeuble());
    k->r = a == DA_DESSUS ? 0 : DEC.rot;
    decorCaseMaj(DEC.x, DEC.z);
    sacAjouter(id, -1); compter("meuble", 1);
    if (a == DA_DESSUS && sup >= 0 && petitsPlaces(L[sup].id) && meubleDessus(L[sup].id, &(Dessus){0}))
        snprintf(DEC.msg, sizeof DEC.msg, "%s posé sur %s !", nomObjet(id), nomObjet(L[sup].id));
    else snprintf(DEC.msg, sizeof DEC.msg, "%s posé !", nomObjet(id));
    decorListe(); maisonPlusMaj(); sauvegarder();
}
/* tourner d'un quart de tour : le meuble sous le curseur, sinon celui que l'on tient */
static void decorTourner(void) {
    int *n, max, sup, pe[PETITS_MAX * 2]; Meuble *L = decorL(&n, &max); decorCase(DEC.x, DEC.z, &sup, pe);
    if (sup >= 0) { L[sup].r = meubleTourSuivant(L[sup].x, L[sup].z, L[sup].r); snprintf(DEC.msg, sizeof DEC.msg, "%s : un quart de tour.", nomObjet(L[sup].id)); sauvegarder(); return; }
    DEC.rot = meubleTourSuivant(DEC.x, DEC.z, DEC.rot);
}
/* le meuble suivant (d = 1) ou précédent ; après le dernier : la main vide */
static void decorSuivant(int d) {
    if (!DEC.nliste) { DEC.vide = 1; return; }
    int i = DEC.vide ? DEC.nliste : DEC.sel; i = (i + d + DEC.nliste + 1) % (DEC.nliste + 1);
    DEC.vide = i == DEC.nliste; if (!DEC.vide) DEC.sel = i;
}
static void decorStyle(int d) {
    stylesCharger();
    StyleMaison *L = DEC.mode == 1 ? SOLS : MURS; int n = DEC.mode == 1 ? NSOLS : NMURS; if (!n) return;
    char *cur = DEC.mode == 1 ? P.maisonSol : P.maisonMur; int i = styleIdx(L, n, cur);
    i = i < 0 ? (d > 0 ? 0 : n - 1) : (i + d + n) % n;
    snprintf(cur, 32, "%s", L[i].id);
    snprintf(DEC.msg, sizeof DEC.msg, "%s : %s (%d/%d)", DEC.mode == 1 ? "Sol" : "Murs", L[i].nom, i + 1, n);
    maisonRecharger(); DEC.on = 1;
}
/* les boutons du bas (au doigt aussi) : « < », le choix, « > », « Poser », « Fini » ; les onglets en haut */
static void decorBoutons(float *y, float *h, float *xg, float *xc, float *wc, float *xd, float *xp, float *wp, float *xf, float *wf) {
    *h = 76 * ECH; *y = ECR_H - *h - 24 * ECH;
    int etroit = ECR_L < 1260 * ECH;                   /* un écran 16:9 au doigt : des boutons plus courts, sinon « Fini » recouvre « Tourner » */
    *wp = (etroit ? 180 : 250) * ECH; *wf = (etroit ? 120 : 190) * ECH; *xf = ECR_L - 40 * ECH - *wf;
    *xg = 40 * ECH; *xc = *xg + 80 * ECH; *wc = etroit ? *xf - *xc - *wp - 264 * ECH : 380 * ECH; *xd = *xc + *wc + 10 * ECH; *xp = *xd + 90 * ECH;
}
static void decorBoutonTourner(float *x, float *w) {      /* sur la même rangée, après « Poser » */
    float y, h, xg, xc, wc, xd, xp, wp, xf, wf; decorBoutons(&y, &h, &xg, &xc, &wc, &xd, &xp, &wp, &xf, &wf);
    *x = xp + wp + 12 * ECH; *w = (ECR_L < 1260 * ECH ? 140 : 172) * ECH;
}
static void decorOnglet(int k, float *x, float *y, float *w, float *h) { *w = 170 * ECH; *h = 58 * ECH; *x = ECR_L - 40 * ECH - (3 - k) * (*w + 10 * ECH); *y = 30 * ECH; }
static int decorOuvert(void) { return DEC.on; }
static void decorFermer(void) { if (DEC.dehors) domaineFermer(); DEC.on = 0; sauvegarder(); }
/* la case visée au doigt : celle dont le centre, à l'écran, est le plus près du toucher */
static int decorCaseTouchee(float tx, float ty, int *rx, int *rz) {
    float best = 1e9f; int ok = 0;
    for (int z = 0; z < C.H; z++) for (int x = 0; x < C.L; x++) { float sx, sy;
        if (!versEcran(v3(x + .5f, hauteurSol(x + .5f, z + .5f), z + .5f), &sx, &sy)) continue;
        float d = (sx - tx) * (sx - tx) + (sy - ty) * (sy - ty); if (d < best) { best = d; *rx = x; *rz = z; ok = 1; } }
    return ok && best < (90 * ECH) * (90 * ECH);
}
static int decorMaj(void) {
    if (!DEC.on) return 0;
    float by, bh, xg, xc, wc, xd, xp, wp, xf, wf; decorBoutons(&by, &bh, &xg, &xc, &wc, &xd, &xp, &wp, &xf, &wf);
    if (IN.y) { if (DEC.dehors) domaineFermer(); DEC.mode = (DEC.mode + 1) % 3; return 1; }
    for (int k = 0; k < 3; k++) { float x, y, w, h; decorOnglet(k, &x, &y, &w, &h); if (touche(x, y, w, h)) { if (DEC.dehors) domaineFermer(); DEC.mode = k; return 1; } }
    if (IN.b || touche(xf, by, wf, bh)) { decorFermer(); return 1; }
    if (DEC.mode && !DEC.dehors) {                   /* le sol ou les murs */
        if (IN.gauche || IN.haut || touche(xg, by, 70 * ECH, bh)) decorStyle(-1);
        else if (IN.droite || IN.bas || IN.a || touche(xd, by, 70 * ECH, bh)) decorStyle(1);
        return 1;
    }
    /* les flèches suivent la caméra : « haut » = s'éloigner de la caméra */
    int dx = 0, dz = 0;
    if (IN.haut || IN.bas || IN.gauche || IN.droite) {
        float fx = -sinf(M.camAngle), fz = -cosf(M.camAngle), rx = cosf(M.camAngle), rz = -sinf(M.camAngle), vx = 0, vz = 0;
        if (IN.haut) { vx += fx; vz += fz; } if (IN.bas) { vx -= fx; vz -= fz; }
        if (IN.droite) { vx += rx; vz += rz; } if (IN.gauche) { vx -= rx; vz -= rz; }
        if (fabsf(vx) > fabsf(vz)) dx = vx > 0 ? 1 : -1; else dz = vz > 0 ? 1 : -1;
    }
    if ((dx || dz) && DEC.x + dx >= 0 && DEC.z + dz >= 0 && DEC.x + dx < C.L && DEC.z + dz < C.H) { DEC.x += dx; DEC.z += dz; }
    if (DEC.dehors && DEC.mode) {                    /* repeindre, déplacer (domaine.h) */
        float xt, wt; decorBoutonTourner(&xt, &wt);
        if (IN.geste || touche(xt, by, wt, bh)) { IN.geste = 0; domaineBouton(); }
        else if (touche(xg, by, 70 * ECH, bh)) domaineSuivant(-1); else if (IN.menu || touche(xd, by, 70 * ECH, bh)) domaineSuivant(1);
        else if (IN.a || touche(xp, by, wp, bh)) domaineAgir();
        else if (IN.tap && IN.ty < by - 10 * ECH && IN.ty > 100 * ECH) { int x = 0, z = 0; if (decorCaseTouchee(IN.tx, IN.ty, &x, &z)) { if (x == DEC.x && z == DEC.z) domaineAgir(); else { DEC.x = x; DEC.z = z; } } }
        return 1; }
    { float xt, wt; decorBoutonTourner(&xt, &wt); if (IN.geste || touche(xt, by, wt, bh)) { IN.geste = 0; decorTourner(); return 1; } }
    if (IN.menu) decorSuivant(1);          /* (manette : + ou X change de meuble ; après le dernier, la main vide) */
    if (touche(xg, by, 70 * ECH, bh)) { decorSuivant(-1); return 1; }
    if (touche(xd, by, 70 * ECH, bh)) { decorSuivant(1); return 1; }
    if (IN.a || touche(xp, by, wp, bh)) { decorPoser(); return 1; }
    if (IN.tap && IN.ty < by - 10 * ECH && IN.ty > 100 * ECH) {            /* toucher une case : le curseur y va ; une 2e fois : poser */
        int x = 0, z = 0; if (decorCaseTouchee(IN.tx, IN.ty, &x, &z)) { if (x == DEC.x && z == DEC.z) decorPoser(); else { DEC.x = x; DEC.z = z; } }
    }
    return 1;
}
static void decorDessiner3D(void) {
    if (DEC.on && DEC.dehors && DEC.mode) { domaineDecorDessiner3D(); return; }
    if (!DEC.on || DEC.mode) return;
    int a = decorAction(), ok = (a == DA_POSER && decorLibre(DEC.x, DEC.z)) || a == DA_DESSUS;
    V3 c = a == DA_RANGER ? couleurHex("#78aaff") : ok ? couleurHex("#78e6a0") : couleurHex("#ff6e6e");
    float pu = .85f + .15f * sinf(TEMPS * 6);
    V3 p = v3(DEC.x + .5f, hauteurSol(DEC.x + .5f, DEC.z + .5f) + .02f, DEC.z + .5f);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    dessiner(&HALO_M, m4mul(m4trans(p), m4echelle(v3(.5f * pu, .01f, .5f * pu))), c.x, c.y, c.z, .55f);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    if (!ok) return;
    const char *id = DEC.liste[DEC.sel]; float al = .55f + .2f * sinf(TEMPS * 4);
    if (!meublePetit(id)) { meubleDessiner(id, DEC.x, DEC.z, DEC.rot, al, 1.1f); return; }
    int *n, max, sup, pe[PETITS_MAX * 2], np = decorCase(DEC.x, DEC.z, &sup, pe); Meuble *L = decorL(&n, &max);
    meubleDessinerM(id, petitRepere(DEC.x, DEC.z, sup >= 0 ? L[sup].r : 0, sup >= 0 ? L[sup].id : NULL, np, np + 1), al, 1.1f);     /* (au bout du rang) */
}
static void bouton2D(const char *t, float x, float y, float w, float h, unsigned fond, int actif) {
    rectR(x, y, w, h, 18 * ECH, C4(actif ? 0xe8642c : fond, 1)); texteC(t, x + w / 2, y + h / 2 - 15 * ECH, 28 * ECH, C4(actif ? 0xffffff : 0x2b2236, 1));
}
static void decorDessiner2D(void) {
    if (!DEC.on) return;
    float by, bh, xg, xc, wc, xd, xp, wp, xf, wf; decorBoutons(&by, &bh, &xg, &xc, &wc, &xd, &xp, &wp, &xf, &wf);
    static const char *NN[2][3] = {{"Meubles", "Sol", "Murs"}, {"Décorations", "Sols", "Déplacer"}}; const char **N = NN[DEC.dehors != 0];
    texte(DEC.dehors ? "Arranger ton domaine" : "Décorer ta maison", 40 * ECH, 40 * ECH, 32 * ECH, C4(0xffffff, 1));
    for (int k = 0; k < 3; k++) { float x, y, w, h; decorOnglet(k, &x, &y, &w, &h); bouton2D(N[k], x, y, w, h, 0xfff6ea, k == DEC.mode); }
    float mw = largeurTexte(DEC.msg, 22 * ECH) + 50 * ECH;
    rectR(ECR_L / 2 - mw / 2, by - 66 * ECH, mw, 48 * ECH, 22 * ECH, C4(0xfff8ec, .95f)); texteC(DEC.msg, ECR_L / 2, by - 56 * ECH, 22 * ECH, C4(0x2b2236, 1));
    bouton2D("<", xg, by, 70 * ECH, bh, 0xfff6ea, 0); bouton2D(">", xd, by, 70 * ECH, bh, 0xfff6ea, 0);
    rectR(xc, by, wc, bh, 18 * ECH, C4(0xfff8ec, .97f));
    char b[96];
    if (DEC.dehors && DEC.mode) {
        char b2[48]; domaineChoixNom(b, sizeof b, b2, sizeof b2);
        texte(b, xc + 20 * ECH, by + 12 * ECH, fminf(25 * ECH, 25 * ECH * (wc - 32 * ECH) / fmaxf(1, largeurTexte(b, 25 * ECH))), C4(0x2b2236, 1)); texte(b2, xc + 20 * ECH, by + 46 * ECH, 18 * ECH, C4(0x6d6077, 1));
        bouton2D(domaineActionNom(), xp, by, wp, bh, 0xbff0d0, 0); float xt, wt; decorBoutonTourner(&xt, &wt); if (domaineBoutonNom()) bouton2D(domaineBoutonNom(), xt, by, wt, bh, 0xffe9b0, 0);
    } else if (DEC.mode) {
        stylesCharger(); StyleMaison *L = DEC.mode == 1 ? SOLS : MURS; int n = DEC.mode == 1 ? NSOLS : NMURS, i = styleIdx(L, n, DEC.mode == 1 ? P.maisonSol : P.maisonMur);
        if (i >= 0) { V3 c1 = DEC.mode == 1 ? couleurSolNom(L[i].sol) : L[i].c1, c2 = L[i].c2;
            rectR(xc + 14 * ECH, by + 14 * ECH, 48 * ECH, 48 * ECH, 10 * ECH, (Coul){c1.x, c1.y, c1.z, 1});
            if (DEC.mode == 2 && L[i].motif) rectR(xc + 14 * ECH, by + 46 * ECH, 48 * ECH, 16 * ECH, 6 * ECH, (Coul){c2.x, c2.y, c2.z, 1}); }
        texte(i >= 0 ? L[i].nom : "D'origine", xc + 76 * ECH, by + 22 * ECH, 25 * ECH, C4(0x2b2236, 1));
        texte("gratuit", xc + 76 * ECH, by + 50 * ECH, 17 * ECH, C4(0x6d6077, 1));
    } else if (DEC.vide) {
        texte("Main vide", xc + 20 * ECH, by + 12 * ECH, 25 * ECH, C4(0x2b2236, 1));
        texte("pour ranger ce qui est posé", xc + 20 * ECH, by + 46 * ECH, 18 * ECH, C4(0x6d6077, 1));
    } else if (DEC.nliste) {
        snprintf(b, sizeof b, "%s", nomObjet(DEC.liste[DEC.sel])); iconeObjet(DEC.liste[DEC.sel], xc + 44 * ECH, by + bh / 2, 76 * ECH, 1); texte(b, xc + 88 * ECH, by + 12 * ECH, fminf(25 * ECH, 25 * ECH * (wc - 100 * ECH) / fmaxf(1, largeurTexte(b, 25 * ECH))), C4(0x2b2236, 1));
        snprintf(b, sizeof b, "x%d  (%d/%d)", sacCompte(DEC.liste[DEC.sel]), DEC.sel + 1, DEC.nliste); texte(b, xc + 88 * ECH, by + 46 * ECH, 18 * ECH, C4(0x6d6077, 1));
    } else texteC("Aucun meuble", xc + wc / 2, by + 24 * ECH, 25 * ECH, C4(0x6d6077, 1));
    if (!DEC.mode) { int a = decorAction();
        bouton2D(a == DA_RANGER ? "Ranger" : a == DA_DESSUS ? "Poser dessus" : a == DA_PLEIN ? "Plein" : "Poser", xp, by, wp, bh,
                 a == DA_RANGER ? 0xc9dcff : a == DA_PLEIN || a == DA_RIEN ? 0xe2dcd2 : 0xbff0d0, 0);
        float xt, wt; decorBoutonTourner(&xt, &wt); bouton2D("Tourner", xt, by, wt, bh, 0xffe9b0, 0); }
    bouton2D("Fini", xf, by, wf, bh, 0xe2dcd2, 0);
    if (!TACTILE) { const char *a = DEC.dehors && DEC.mode == 1 ? "Flèches : la case    A : peindre    X : autre sol    ZL : taille du pinceau    Y : déplacer    B : fini" : DEC.dehors && DEC.mode ? "Flèches : la case    A : prendre / poser    X : élément suivant    ZL : ranger    Y : décorations    B : fini" : DEC.mode ? "Gauche / droite : changer    Y : meubles, sol, murs    B : fini" : "Flèches : la case    A : poser / ranger    X : meuble suivant (ou main vide)    ZL : tourner    Y : sol, murs    B : fini";
        texteC(a, ECR_L / 2, by - 96 * ECH, 18 * ECH, C4(0xffffff, 1)); }
}

/* ---------------------------------------------------------------- les vitrines de collection */
static int vitrineCat(const Habitant *h) { collectionsCharger(); for (int c = 0; c < NCCAT; c++) if (!strcmp(CCAT[c].id, h->role)) return c; return -1; }
static void vitrineVoir(Habitant *h) {
    int c = vitrineCat(h); M.nlignes = 0; M.ligne = 0;
    if (c < 0) { dire("Une vitrine vide, qui attend une collection."); return; }
    int t = 0, n = collCatCompte(c, &t); char b[200];
    snprintf(b, sizeof b, "La vitrine des %s : %d trouvaille%s sur %d.", CCAT[c].nom, n, n > 1 ? "s" : "", t); dire(b);
    dire(n >= t && t ? "Elle est complète : bravo !" : "Explore pour la remplir : les points brillants des cartes cachent des trouvailles.");
}
static Mesh VIT_SOCLE, VIT_VITRE, VIT_OBJ; static int VIT_INIT;
static void vitrineDessiner(Habitant *h) {
    if (!VIT_INIT) { VIT_INIT = 1; Constr c = {0};
        cBoite(&c, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(.4f, .2f, .3f)), couleurHex("#a0704a"), 0);
        cBoite(&c, transfo(v3(0, 1.32f, 0), v3(0, 0, 0), v3(.42f, .04f, .32f)), couleurHex("#6b4426"), 0);
        for (int i = 0; i < 4; i++) cBoite(&c, transfo(v3(i & 1 ? .39f : -.39f, .86f, i & 2 ? .29f : -.29f), v3(0, 0, 0), v3(.025f, .46f, .025f)), couleurHex("#6b4426"), 0);
        VIT_SOCLE = envoyer(&c);
        cBoite(&c, transfo(v3(0, .86f, 0), v3(0, 0, 0), v3(.38f, .44f, .28f)), couleurHex("#d2f0ff"), .3f); VIT_VITRE = envoyer(&c);
        cSphere(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(.08f, .08f, .08f)), couleurHex("#ffffff"), .2f, 8, 5); VIT_OBJ = envoyer(&c); }
    V3 p = v3(h->x, hauteurSol(h->x, h->z), h->z);
    if (!boiteVisible(vadd(p, v3(-.5f, 0, -.5f)), vadd(p, v3(.5f, 1.4f, .5f)))) return;
    M4 m = m4mul(m4trans(p), m4rotY(meubleAngle((int)h->x, (int)h->z)));
    dessinerM(&VIT_SOCLE, m);
    int c = vitrineCat(h), k = 0;
    if (c >= 0) { V3 col = CCAT[c].coul;
        for (int i = 0; i < NCITEM && k < 6; i++) if (CITEM[i].cat == c && collConnu(CITEM[i].id)) {      /* les trouvailles : sur deux étagères */
            V3 q = v3(-.24f + (k % 3) * .24f, .55f + (k / 3) * .42f, 0);
            float v = .8f + .2f * (float)(i % 3) / 2;
            dessiner(&VIT_OBJ, m4mul(m, m4mul(m4trans(q), m4rotY(TEMPS + i))), col.x * v, col.y * v, col.z * v, 1); k++; } }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    dessiner(&VIT_VITRE, m, 1, 1, 1, .3f);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}

/* ---------------------------------------------------------------- chaque image, dessin, sauvegarde (vie.h les appelle) */
static void maisonPlusTic(float dt); static void maisonPlusDessiner(void);      /* maison_plus.h */
static int maisonMaj(float dt) { maisonPlusTic(dt); if (DEC.on && ((!C.maison && !monTerrainIci()) || M.nlignes || MN.page)) DEC.on = 0; if (DEC.on && DEC.dehors) domaineTic(dt); return decorMaj(); }

/* ---------------------------------------------------------------- au Village des Joueurs : les façades, les décorations des terrains */
/* la façade d'un terrain : la mienne, celle qu'un voisin a choisie (le NAS la donne), sinon celle de la carte */
static const char *facadeDe(int k) {
    stylesCharger(); int t = C.fac[k].terrain, f = -1;
    if (t == DOM_MOI || (t && t == P.terrain)) f = P.facade; else if (t >= 1 && t <= NB_TERRAINS && !VQ.t[t].libre) f = VQ.t[t].facade;
    return f >= 0 && f < NFACS ? FACS[f].id : C.fac[k].orig;
}
static void facadesDessiner(void) {
    for (int k = 0; k < C.nfac; k++) {
        const char *ty = facadeDe(k);
        if (strcmp(ty, C.fac[k].type) || !C.fac[k].m.n) {        /* une nouvelle façade : on refait la maison */
            liberer(&C.fac[k].m); Constr c = {0}; lumOublier(k + 1); animesVider(k + 1); ANIM_MODE = 1; ANIM_LOT = (short)(k + 1); lumDebut(ty, v3(C.fac[k].x + .5f, 0, C.fac[k].y + .5f), 1, k + 1); EG.refaits++;
            if (!strcmp(ty, "maison") || !strcmp(ty, "maison-verte")) maison(&c, ty, C.fac[k].x, C.fac[k].y); else batiment(&c, ty, C.fac[k].x, C.fac[k].y);
            lumFin(); saisonBatiment(&c, 0, ty, C.fac[k].x, C.fac[k].y, k + 1); ANIM_MODE = 0; ANIM_LOT = 0;
            C.fac[k].m = envoyer(&c); snprintf(C.fac[k].type, sizeof C.fac[k].type, "%s", ty); portePoser(ty, C.fac[k].x, C.fac[k].y); }      /* sa porte n'est pas toujours au même endroit */
        V3 o = v3(C.fac[k].x + .5f, 0, C.fac[k].y + .5f);
        if (boiteVisible(vadd(o, v3(-1.6f, -1, -1.6f)), vadd(o, v3(1.6f, 5, 1.6f)))) dessinerM(&C.fac[k].m, m4id());
    }
}
/* les décorations du domaine où l'on est : les miennes, ou celles du voisin en visite */
static Meuble *dehorsVus(int *n) { Terrain *t = &VQ.t[VQ.visiteT]; if (fermeVisite()) { *n = t->ndeh; return t->deh; } *n = P.ndehors; return P.dehors; }
static void maisonDessiner3D(void) {
    if (quartierIci()) { facadesDessiner(); return; }
    if (fermeIci()) { int n; Meuble *L = dehorsVus(&n); facadesDessiner(); jardinDessiner(0, L, n); decorDessiner3D(); return; }
    if (!C.maison) return;
    Meuble *L[MAX_MEUBLES]; int n = 0;
    for (int i = 0; i < meublesN() && n < MAX_MEUBLES; i++) { Meuble *m = meubleK(i); if (meubleIci(m)) L[n++] = m; }
    meublesDessinerListe(L, n);
    maisonPlusDessiner();
    decorDessiner3D();
}
static void maisonDessiner2D(void) { decorDessiner2D(); }
static void maisonSauver(cJSON *j) {
    if (P.nmeubles) { cJSON *a = cJSON_AddArrayToObject(j, "meubles");
        for (int i = 0; i < P.nmeubles; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", P.meubles[i].id);
            cJSON_AddNumberToObject(o, "x", P.meubles[i].x); cJSON_AddNumberToObject(o, "y", P.meubles[i].z);
            if (P.meubles[i].carte[0]) cJSON_AddStringToObject(o, "c", P.meubles[i].carte);
            if (P.meubles[i].r) cJSON_AddNumberToObject(o, "r", P.meubles[i].r); cJSON_AddItemToArray(a, o); } }
    if (P.ndehors) { cJSON *a = cJSON_AddArrayToObject(j, "dehors");
        for (int i = 0; i < P.ndehors; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", P.dehors[i].id);
            cJSON_AddNumberToObject(o, "x", P.dehors[i].x); cJSON_AddNumberToObject(o, "y", P.dehors[i].z);
            if (P.dehors[i].r) cJSON_AddNumberToObject(o, "r", P.dehors[i].r); cJSON_AddItemToArray(a, o); } }
    if (P.travaux[0]) { cJSON *o = cJSON_AddObjectToObject(j, "travaux"); cJSON_AddStringToObject(o, "id", P.travaux); cJSON_AddNumberToObject(o, "fin", P.travauxFin); }
    if (P.facade) cJSON_AddNumberToObject(j, "facade", P.facade);
    if (P.maisonSol[0]) cJSON_AddStringToObject(j, "maisonSol", P.maisonSol);
    if (P.maisonMur[0]) cJSON_AddStringToObject(j, "maisonMur", P.maisonMur);
}
/* les meubles d'une sauvegarde (la mienne, ou celle d'un voisin que le NAS donne) */
static int meublesLire(cJSON *a, Meuble *L, int max) {
    int n = 0; cJSON *o;
    cJSON_ArrayForEach(o, a) if (n < max) { Meuble *m = &L[n];
        snprintf(m->id, sizeof m->id, "%s", jstr(o, "id", "")); m->x = (int)jnum(o, "x", 0); m->z = (int)jnum(o, "y", 0);
        snprintf(m->carte, sizeof m->carte, "%s", jstr(o, "c", "")); m->r = (int)jnum(o, "r", 0); if (m->r < 0 || m->r > 4) m->r = 0;
        if (m->id[0] && objetDe(m->id)) n++; }
    return n;
}
/* une partie d'avant le domaine : les décorations de l'ancien terrain reviennent dans le sac (les places ne sont plus les mêmes) */
static void dehorsRanger(void) { for (int i = 0; i < P.ndehors; i++) sacAjouter(P.dehors[i].id, 1); P.ndehors = 0; }
static void maisonCharger(cJSON *j) {
    P.nmeubles = meublesLire(cJSON_GetObjectItem(j, "meubles"), P.meubles, MAX_MEUBLES);
    P.ndehors = meublesLire(cJSON_GetObjectItem(j, "dehors"), P.dehors, MAX_DEHORS); P.facade = (int)jnum(j, "facade", 0);
    for (int i = 0; i < P.ndehors; i++) snprintf(P.dehors[i].carte, sizeof P.dehors[i].carte, "%s", FERME);
    if (!cJSON_GetObjectItem(j, "domaine")) { int garde = RECUS_OFF; RECUS_OFF = 1; dehorsRanger(); RECUS_OFF = garde; }
    { cJSON *t = cJSON_GetObjectItem(j, "travaux"); snprintf(P.travaux, sizeof P.travaux, "%s", jstr(t, "id", "")); P.travauxFin = jnum(t, "fin", 0); }
    snprintf(P.maisonSol, sizeof P.maisonSol, "%s", jstr(j, "maisonSol", "")); snprintf(P.maisonMur, sizeof P.maisonMur, "%s", jstr(j, "maisonMur", ""));
}
