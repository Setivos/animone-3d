/* visage.h — les visages qui changent d'expression et le portrait de celui qui parle (demande de steve, 2026-12-22) :
   - visageDessiner : par-dessus la tête (persoPose a déjà bougé les sourcils et caché la bouche ou les yeux de la pièce), la bouche
     de l'expression, les yeux plissés, fermés ou en cœur, les larmes, les joues rouges. Sans effet de loin (PERSO_LOIN) ;
   - portraitDessiner : la tête d'un personnage en 3D dans un cadre de l'interface ;
   - exprEtiquette, exprDuTexte : l'expression d'une réplique, d'après son étiquette au début (« [colere] Sors d'ici ! », une des clés
     d'EX_CLE), sinon d'après ses mots. Qui parle, et où le montrer : voix.h.
   Inclus après apparence.h (avant monde.h). */
#pragma once

static Mesh BO_M[BOU_N], YE_M[YE_N], LARME_M, ROUGE_M, COEUR_M; static int VISAGE_FAIT;
/* un point du visage : il suit l'arrondi de la tête (x, y en mètres autour de la bouche ou de l'œil) */
static V3 viP(float x, float y, float z) { return v3(x, y, z - x * x * 1.8f - y * y * 1.2f); }
/* une forme pleine (un éventail autour du milieu), n points dans le sens inverse des aiguilles d'une montre */
static void viPlein(Constr *c, const float (*p)[2], int n, float z, V3 col) {
    float mx = 0, my = 0; for (int i = 0; i < n; i++) { mx += p[i][0] / n; my += p[i][1] / n; }
    for (int i = 0; i < n; i++) { const float *a = p[i], *b = p[(i + 1) % n]; cTri(c, viP(mx, my, z), viP(a[0], a[1], z), viP(b[0], b[1], z), col, .35f); }
}
/* un trait épais le long de n points (de gauche à droite), arrondi aux bouts */
static void viTrait(Constr *c, const float (*p)[2], int n, float ep, float z, V3 col) {
    for (int i = 0; i + 1 < n; i++) { float dx = p[i + 1][0] - p[i][0], dy = p[i + 1][1] - p[i][1], l = sqrtf(dx * dx + dy * dy), nx = -dy / l * ep, ny = dx / l * ep;
        cQuad(c, viP(p[i][0] - nx, p[i][1] - ny, z), viP(p[i + 1][0] - nx, p[i + 1][1] - ny, z), viP(p[i + 1][0] + nx, p[i + 1][1] + ny, z), viP(p[i][0] + nx, p[i][1] + ny, z), col, .35f); }
    for (int i = 0; i < n; i++) { float r[8][2]; for (int k = 0; k < 8; k++) { r[k][0] = p[i][0] + cosf(k * PI / 4) * ep; r[k][1] = p[i][1] + sinf(k * PI / 4) * ep; } viPlein(c, (const float (*)[2])r, 8, z, col); }
}
static void viOvale(Constr *c, float x, float y, float rx, float ry, float z, V3 col) {
    float p[16][2]; for (int k = 0; k < 16; k++) { p[k][0] = x + cosf(k * PI / 8) * rx; p[k][1] = y + sinf(k * PI / 8) * ry; } viPlein(c, (const float (*)[2])p, 16, z, col);
}
/* une bouche ouverte qui sourit : le haut presque droit, le bas rond ; les dents et la langue */
static void viSourire(Constr *c, float l, float h) {
    float p[20][2]; int n = 0;
    for (int k = 0; k <= 13; k++) { float a = PI + PI * k / 13; p[n][0] = cosf(a) * l; p[n++][1] = sinf(a) * h * (1 - .12f * fabsf(cosf(a))); }
    p[n][0] = l * .5f; p[n++][1] = -h * .1f; p[n][0] = -l * .5f; p[n++][1] = -h * .1f;
    viPlein(c, (const float (*)[2])p, n, 0, couleurHex("#6e2430"));
    float d[4][2] = {{-l * .72f, -h * .3f}, {l * .72f, -h * .3f}, {l * .8f, -h * .06f}, {-l * .8f, -h * .06f}}; viPlein(c, (const float (*)[2])d, 4, .0015f, couleurHex("#ffffff"));
    viOvale(c, 0, -h * .74f, l * .42f, h * .2f, .0015f, couleurHex("#ef8088"));
}
static void viCoeur(Constr *c, float r, float z, V3 col) {
    float p[24][2]; for (int k = 0; k < 24; k++) { float a = 2 * PI * k / 24, s = sinf(a); p[k][0] = r * s * s * s; p[k][1] = r * (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 16; }
    float q[24][2]; for (int k = 0; k < 24; k++) { q[k][0] = p[23 - k][0]; q[k][1] = p[23 - k][1]; }
    viPlein(c, (const float (*)[2])q, 24, z, col);
}
static void visageFaire(void) {
    if (VISAGE_FAIT) return;
    VISAGE_FAIT = 1; Constr c = {0}; V3 blanc = v3(1, 1, 1);
    viSourire(&c, .052f, .04f); BO_M[BO_SOURIRE] = envoyer(&c);
    viSourire(&c, .066f, .058f); BO_M[BO_RIRE] = envoyer(&c);
    viOvale(&c, 0, -.004f, .021f, .027f, 0, couleurHex("#6e2430")); viOvale(&c, 0, -.018f, .012f, .009f, .0015f, couleurHex("#ef8088")); BO_M[BO_O] = envoyer(&c);
    { float p[7][2]; for (int i = 0; i < 7; i++) { float x = (i - 3) / 3.f; p[i][0] = x * .034f; p[i][1] = -.016f * x * x + .004f; } viTrait(&c, (const float (*)[2])p, 7, .0055f, 0, blanc); BO_M[BO_TRISTE] = envoyer(&c); }
    { float a[4][2] = {{-.05f, -.022f}, {.05f, -.022f}, {.04f, .014f}, {-.04f, .014f}}, b[4][2] = {{-.042f, -.016f}, {.042f, -.016f}, {.034f, .008f}, {-.034f, .008f}};      /* les dents serrées */
      viPlein(&c, (const float (*)[2])a, 4, 0, couleurHex("#6e2430")); viPlein(&c, (const float (*)[2])b, 4, .0012f, couleurHex("#ffffff"));
      for (int i = -1; i <= 1; i++) { float d[2][2] = {{i * .02f, -.016f}, {i * .017f, .008f}}; viTrait(&c, (const float (*)[2])d, 2, .0012f, .0024f, couleurHex("#6e2430")); }
      float m[2][2] = {{-.04f, -.004f}, {.04f, -.004f}}; viTrait(&c, (const float (*)[2])m, 2, .0012f, .0024f, couleurHex("#6e2430")); BO_M[BO_DENTS] = envoyer(&c); }
    { float p[3][2] = {{-.022f, -.003f}, {0, 0}, {.024f, .006f}}; viTrait(&c, (const float (*)[2])p, 3, .0052f, 0, blanc); BO_M[BO_TRAIT] = envoyer(&c); }
    { float p[13][2]; for (int i = 0; i < 13; i++) { p[i][0] = (i - 6) * .006f; p[i][1] = .006f * sinf(i * PI / 3); } viTrait(&c, (const float (*)[2])p, 13, .0048f, 0, blanc); BO_M[BO_VAGUE] = envoyer(&c); }
    { float p[9][2]; for (int i = 0; i < 9; i++) { float x = (i - 4) / 4.f; p[i][0] = x * .044f; p[i][1] = .02f - .038f * x * x; } viTrait(&c, (const float (*)[2])p, 9, .0088f, 0, blanc); YE_M[YE_PLISSES] = envoyer(&c);
      for (int i = 0; i < 9; i++) { float x = (i - 4) / 4.f; p[i][1] = -.022f + .026f * x * x; } viTrait(&c, (const float (*)[2])p, 9, .0072f, 0, blanc); YE_M[YE_FERMES] = envoyer(&c); }
    viCoeur(&c, .062f, 0, couleurHex("#e8405c")); viOvale(&c, .022f, .026f, .011f, .013f, .002f, blanc); YE_M[YE_COEUR] = envoyer(&c);
    cSphere(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(.014f, .014f, .009f)), couleurHex("#8fd4ff"), .5f, 8, 5); cTronc(&c, transfo(v3(0, .014f, 0), v3(0, 0, 0), v3(1, .022f, .65f)), .0115f, .001f, couleurHex("#8fd4ff"), .5f, 8); LARME_M = envoyer(&c);
    viOvale(&c, 0, 0, .042f, .024f, 0, couleurHex("#ff7f8a")); ROUGE_M = envoyer(&c);
    /* un vrai cœur en volume (il s'envole pendant le geste « Cœur ») */
    { V3 k = couleurHex("#ff5a78"); viCoeur(&c, .1f, .03f, k); int n = c.n; for (int i = 0; i < n; i += 3) { V3 a[3]; for (int j = 0; j < 3; j++) { float *v = c.v + (size_t)(i + j) * VF; a[j] = v3(v[0], v[1], -v[2]); } cTri(&c, a[0], a[2], a[1], k, .35f); } COEUR_M = envoyer(&c); }
}
/* ce qui s'envole pendant un geste : des cœurs (Cœur), des Z (Dormir), des notes (Danser) */
static Mesh ZED_M, NOTE_M;
static void gesteEnvol(const PersoM *m) {
    int g = m->geste; if ((g != GE_COEUR && g != GE_DORMIR && g != GE_DANSER) || m->gw < .5f) return;
    visageFaire();
    if (!ZED_M.n) { Constr c = {0}; V3 b = couleurHex("#7fb4f0"), r = couleurHex("#ff8a3c");
        cBoite(&c, transfo(v3(0, .06f, 0), v3(0, 0, 0), v3(.055f, .012f, .012f)), b, .4f); cBoite(&c, transfo(v3(0, -.06f, 0), v3(0, 0, 0), v3(.055f, .012f, .012f)), b, .4f); cBoite(&c, transfo(v3(0, 0, 0), v3(0, 0, 48), v3(.07f, .012f, .012f)), b, .4f); ZED_M = envoyer(&c);
        cSphere(&c, transfo(v3(-.02f, -.06f, 0), v3(0, 0, 20), v3(.034f, .025f, .02f)), r, .4f, 10, 6); cBoite(&c, transfo(v3(.008f, .01f, 0), v3(0, 0, 0), v3(.007f, .07f, .007f)), r, .4f); cBoite(&c, transfo(v3(.03f, .065f, 0), v3(0, 0, -25), v3(.03f, .013f, .007f)), r, .4f); NOTE_M = envoyer(&c); }
    float a = atan2f(CAM.x - m->tete.x, CAM.z - m->tete.z); const Mesh *q = g == GE_COEUR ? &COEUR_M : g == GE_DORMIR ? &ZED_M : &NOTE_M;
    for (int i = 0; i < 3; i++) { float t = m->gesteT * (g == GE_DORMIR ? .4f : .6f) + i / 3.f, f = t - floorf(t), cote = g == GE_DORMIR ? .3f + .25f * f : (i - 1) * .34f, k = sinf(f * PI) * (g == GE_DORMIR ? .7f + .7f * f : 1.f);
        if (t < 1.f * i / 3 + .02f) continue;
        V3 p = v3(m->tete.x + cosf(a) * (cote + .05f * sinf(f * 7 + i)), m->tete.y + .22f + f * .55f, m->tete.z - sinf(a) * (cote + .05f * sinf(f * 7 + i)));
        dessinerM(q, m4mul(m4trans(p), m4mul(m4rotY(a), m4mul(m4rotZ(.25f * sinf(f * 6 + i)), m4echelle(v3(k, k, k)))))); }
}
static void visageDessiner(const PersoM *m, M4 base, const float *os) {
    if (m->loin.vbo) gesteEnvol(m);
    int ex = exprDe(m); if (ex == EX_NEUTRE && m->parle <= 0) return;
    visageFaire(); Visage v; visageDe(ex, &v); M4 t = m4mul(base, persoOsM4(os, OSP_TETE)); float ap = m->exprT < .12f ? .5f + .5f * m->exprT / .12f : 1;
    /* la bouche : celle de l'expression ; quand il parle, elle s'ouvre et se ferme */
    float o = boucheOuvre(m); int bo = v.bouche; float h = ap;
    if (m->parle > 0 && (o > .25f || (bo && bo != BO_TRISTE && bo != BO_TRAIT && bo != BO_VAGUE))) { bo = boucheParle(ex); h = .35f + .75f * o; }
    if (bo) { int trait = bo == BO_TRISTE || bo == BO_TRAIT || bo == BO_VAGUE; V3 k = trait ? m->cBouche : v3(1, 1, 1); float l = m->parle > 0 && ex == EX_NEUTRE ? .62f : 1;
        dessiner(&BO_M[bo], m4mul(t, m4mul(m4trans(vadd(m->bouche, v3(0, bo == BO_SOURIRE || bo == BO_RIRE ? .016f : 0, .0085f))), m4mul(m4rotX(.36f), m4echelle(v3(l, l * h, 1))))), k.x, k.y, k.z, 1); }
    for (int s = 0; s < 2; s++) { float c = s ? -1.f : 1.f;
        M4 q = m4mul(t, m4mul(m4trans(v3(c * m->oeil.x, m->oeil.y, m->oeil.z + .004f)), m4mul(m4rotY(c * .37f), m4rotX(.05f))));
        if (v.yeux[s]) { V3 k = v.yeux[s] == YE_COEUR ? v3(1, 1, 1) : vmul(m->cOeil, .8f); float b = v.yeux[s] == YE_COEUR ? 1 + .1f * sinf(TEMPS * 9) : 1; dessiner(&YE_M[v.yeux[s]], m4mul(q, m4echelle(v3(b, b * ap, 1))), k.x, k.y, k.z, 1); }
        if (v.larmes) for (int i = 0; i < 2; i++) { float f = fmodf(TEMPS * 1.1f + i * .5f + s * .27f, 1), y = -.03f - f * .13f;     /* les larmes roulent sur les joues */
            dessinerM(&LARME_M, m4mul(q, m4mul(m4trans(v3(c * .012f, y, .006f - y * y * .9f)), m4echelle(v3(1, 1, 1))))); }
    }
    if (v.rouge) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        for (int s = 0; s < 2; s++) { float c = s ? -1.f : 1.f; dessiner(&ROUGE_M, m4mul(t, m4mul(m4trans(v3(c * .176f, .878f, .226f)), m4mul(m4rotY(c * .66f), m4rotX(.26f)))), 1, 1, 1, .55f); }
        glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
}

/* ---------------------------------------------------------------- le portrait : la tête d'un personnage dans un cadre (pixels de l'écran) */
static void portraitDessiner(const PersoM *pm, float x, float y, float w, float h, int ex, float parle, float tourne, unsigned fond) {
    int vx = (int)x, vy = (int)y, vw = (int)w, vh = (int)h; if (!pm || !pm->c.vbo || vw < 8 || vh < 8) return;
    PersoM m = *pm; m.geste = 0; if (parle < 0) parle = 0; m.gw = 0; m.pas = m.course = m.assis = 0; m.expr = ex; m.parle = parle; m.regard = m.regardA = 0; m.pres = 1;      /* sa tête, au repos : le corps garde son geste dans le monde */
    if (pm->exprVu != ex) { Visage v; visageDe(ex, &v); for (int s = 0; s < 2; s++) { m.sMonte[s] = v.monte[s]; m.sIncl[s] = v.incline[s]; } }
    m.exprT = 1;
    float r = 18 * ECH;
    rectR(x - 5 * ECH, y - 3 * ECH, w + 10 * ECH, h + 10 * ECH, r + 4 * ECH, C4(0x000000, .22f)); rectR(x - 5 * ECH, y - 5 * ECH, w + 10 * ECH, h + 10 * ECH, r + 4 * ECH, C4(0xb98448, 1));
    rectR(x, y, w, h, r, C4(fond, 1)); fin2D();
    M4 gVP = VP; V3 gCAM = CAM;                         /* la caméra du monde sert encore après (les bulles au-dessus des têtes) */
    int b = (int)(4 * ECH); glViewport(vx, ECR_H - vy - vh, vw, vh); glEnable(GL_SCISSOR_TEST); glScissor(vx + b, ECR_H - vy - vh + b, vw - 2 * b, vh - 2 * b); glClear(GL_DEPTH_BUFFER_BIT);
    Ambiance a = C.amb; a.nuit = 0; a.brumeProche = 50; a.brumeLoin = 100; a.soleil = vnorm(v3(.4f, .8f, .6f)); a.soleilC = v3(1, .97f, .9f); a.ciel = v3(.75f, .82f, .9f); a.sol = v3(.55f, .5f, .45f);
    V3 cible = v3(0, 1.055f, 0), oeil = v3(0, 1.08f, 2.5f);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(17.5f * PI / 180, (float)vw / vh, .1f, 50), oeil, &a);
    M4 base = m4mul(m4rotY(tourne), m4rotX(.03f)); float os[OSP_N * 12]; persoPose(&m, TEMPS, os);
    dessinerOs(&m.c, base, os, OSP_N, 1, 1, 1, 1); visageDessiner(&m, base, os);
    glDisable(GL_SCISSOR_TEST); glViewport(0, 0, ECR_L, ECR_H); glDisable(GL_DEPTH_TEST);
    VP = gVP; CAM = gCAM;
}

/* ---------------------------------------------------------------- l'expression d'un texte */
static int exprMot(const char *t, const char *const *mots) { for (; *mots; mots++) if (strstr(t, *mots)) return 1; return 0; }
static int exprDuTexte(const char *s) {
    char t[260]; size_t n = 0;                         /* en minuscules (les lettres accentuées aussi : « É » = C3 89, « é » = C3 A9) */
    for (const char *c = s; *c && n + 2 < sizeof t; c++) { unsigned char u = (unsigned char)*c; if (u == 0xE2 && (unsigned char)c[1] == 0x80 && (unsigned char)c[2] == 0xA6) { t[n++] = '.'; t[n++] = '.'; c += 2; continue; }
        if (u >= 'A' && u <= 'Z') u += 32; else if (n && (unsigned char)t[n - 1] == 0xC3 && u >= 0x80 && u <= 0x9E) u += 32; t[n++] = (char)u; }
    t[n] = 0;
    static const char *const AMOUR[] = {"<3", "je t'aime", "mon amour", "bisou", NULL};
    static const char *const RIRE[] = {"haha", "ha ha", "hihi", "hi hi", "héhé", "hé hé", "hahaha", "mdr", "trop drôle", "quelle blague", NULL};
    static const char *const COLERE[] = {"grr", "grmbl", "en colère", "furieu", "ça suffit", "interdit", "n'approche", "dégage", "va-t'en", "insolent", "gare à toi", "vous allez voir", "tu vas voir", "comment oses", "voleur", "je vais t'écraser", "maudit", "saleté", NULL};
    static const char *const PLEURE[] = {"snif", "bouh", "ouin", "je pleure", "en larmes", NULL};
    static const char *const TRISTE[] = {"hélas", "triste", "dommage", "désolé", "malheur", "inquiet", "inquiète", "j'ai perdu", "a disparu", "ont disparu", "me manque", "j'ai peur", "malade", "blessé", "tout seul", "toute seule", "pauvre", NULL};
    static const char *const SURPRISE[] = {"!?", "?!", "quoi !", "quoi ?", "incroyable", "ça alors", "oh là là", "oh !", "hein", "wouah", "waouh", "ouah", "pas possible", "aaah", "au secours", "attention", NULL};
    static const char *const GENE[] = {"euh", "hum", "oups", "pardon", "excuse", "je suis timide", "zut", NULL};
    static const char *const JOIE[] = {"merci", "bravo", "super", "génial", "bienvenue", "bonjour", "bonsoir", "salut", "coucou", "content", "heureu", "félicitation", "magnifique", "adore", "parfait", "youpi", "formidable", "chouette", "quel plaisir", "ravi", "sourire", "délicieux", "fier", NULL};
    static const char *const PENSIF[] = {"hmm", "peut-être", "je me demande", "bizarre", "étrange", "on dit que", "on raconte", "mystère", "mystérieu", "je crois", "si seulement", "réfléchi", "il paraît", "autrefois", "légende", NULL};
    if (exprMot(t, AMOUR)) return EX_AMOUR;
    if (exprMot(t, RIRE)) return EX_RIRE;
    if (exprMot(t, COLERE)) return EX_COLERE;
    if (exprMot(t, PLEURE)) return EX_PLEURE;
    if (exprMot(t, SURPRISE)) return EX_SURPRISE;
    if (exprMot(t, TRISTE)) return EX_TRISTE;
    if (exprMot(t, GENE)) return EX_GENE;
    if (exprMot(t, JOIE)) return EX_JOIE;
    if (exprMot(t, PENSIF) || (n > 3 && !strcmp(t + n - 3, "..."))) return EX_PENSIF;
    return n && t[n - 1] == '!' ? EX_JOIE : EX_NEUTRE;
}
/* l'étiquette d'une ligne : « [joie] … » ou « Nom : [joie] … » ; elle est ôtée du texte. -1 : pas d'étiquette */
static int exprEtiquette(char *s) {
    char *c = s; if (*c != '[') { c = strstr(s, " : ["); if (!c || c - s > 60) return -1; c += 3; }
    char *f = strchr(c, ']'); if (!f) return -1;
    int e = exprLire(c + 1, (size_t)(f - c - 1)); if (e < 0) return -1;
    f++; while (*f == ' ') f++;
    memmove(c, f, strlen(f) + 1); return e;
}
