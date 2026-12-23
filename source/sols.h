/* sols.h — les sols extérieurs des cartes en vraies textures (demande de steve, 2026-12-23 ; style « cosy, chibi ») :
     - contenu/sols3d.json (atelier → Sols extérieurs) : pour chaque sol, son image en couleurs (contenu/textures/terrain-….png,
       écrites par tools/textures_sols.py), les mètres qu'elle couvre, une couleur si on veut la teinter, et son « niveau » ;
     - un atlas à part (SOLA, 7 x 7 images de 256 px, avec des mipmaps : les sols se voient de loin et de biais) : case 512 et plus
       dans le shader (FS3D). Un carré du sol reste dans son image : u et v entre 0 et 1, rien ne boucle dans le shader ;
     - les jointures : le sol de plus haut niveau (l'herbe) déborde en festons ronds sur l'autre (le chemin), avec une petite ombre ;
     - les talus : le côté des marches et des falaises, avec l'herbe (ou la neige) qui retombe.
   La couleur de la saison teinte l'image (couleurSol / sa couleur moyenne). Même dessin dans carte3d.js (atelier) : garder les deux pareils. */
#pragma once
#define SOL_PX 256
#define SOL_PAS 272            /* une case et son bord de 8 px (l'image y continue : rien ne déborde de la voisine en réduisant) */
#define SOL_COLS 7
#define SOL_CASE 512           /* numéro de texture d'un sommet : SOL_CASE + la case */
#define SOL_POUSSE 11          /* à partir de ce niveau : un sol qui pousse ou se pose (herbes, mousses, neige), il retombe sur les talus */
typedef struct { int lu, tuile, metres, niveau, mur, murM; float lum; V3 moy; } SolT;
static struct { int n, sale, gen; char nom[SOL_COLS * SOL_COLS][64]; V3 moy[SOL_COLS * SOL_COLS]; SolT t[128]; cJSON *j; } SOLA = {.gen = -1};

/* « terrain-herbe » → sa case (−1 : illisible, pas d'OpenGL, plus de place : la couleur seule) */
static int solTuile(const char *nom) {
    if (!nom || !nom[0] || !P3) return -1;
    for (int i = 0; i < SOLA.n; i++) if (!strcmp(SOLA.nom[i], nom)) return i;
    if (SOLA.n >= SOL_COLS * SOL_COLS) return -1;
    char ch[96]; snprintf(ch, sizeof ch, "textures/%s.png", nom);
    size_t n = 0; unsigned char *f = (unsigned char *)lireContenu(ch, &n); if (!f) { SDL_Log("sol %s : fichier absent", ch); return -1; }
    int l, h, c; unsigned char *px = stbi_load_from_memory(f, (int)n, &l, &h, &c, 4); free(f);
    if (!px) { SDL_Log("sol %s : %s", ch, stbi_failure_reason()); return -1; }
    unsigned char *q = texReduire(px, l, h, SOL_PX), *b = (unsigned char *)malloc((size_t)SOL_PAS * SOL_PAS * 4); stbi_image_free(px);
    double s[3] = {0, 0, 0}; for (int i = 0; i < SOL_PX * SOL_PX; i++) for (int k = 0; k < 3; k++) s[k] += q[i * 4 + k];
    for (int y = 0; y < SOL_PAS; y++) for (int x = 0; x < SOL_PAS; x++) memcpy(b + ((size_t)y * SOL_PAS + x) * 4, q + ((size_t)((y - 8) & (SOL_PX - 1)) * SOL_PX + ((x - 8) & (SOL_PX - 1))) * 4, 4);
    int i = SOLA.n++; snprintf(SOLA.nom[i], sizeof SOLA.nom[i], "%s", nom);
    SOLA.moy[i] = vmul(v3((float)s[0], (float)s[1], (float)s[2]), 1.f / (255.f * SOL_PX * SOL_PX));
    glActiveTexture(GL_TEXTURE3);
    if (!SOLA_TEX) {
        glGenTextures(1, &SOLA_TEX); glBindTexture(GL_TEXTURE_2D, SOLA_TEX);
        unsigned char *vide = (unsigned char *)malloc(2048 * 2048 * 4); memset(vide, 128, 2048 * 2048 * 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2048, 2048, 0, GL_RGBA, GL_UNSIGNED_BYTE, vide); free(vide);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        const char *ext = (const char *)glGetString(GL_EXTENSIONS);
        if (ext && strstr(ext, "GL_EXT_texture_filter_anisotropic")) glTexParameteri(GL_TEXTURE_2D, 0x84FE /* TEXTURE_MAX_ANISOTROPY_EXT */, 4);      /* net même vu de biais */
    }
    glBindTexture(GL_TEXTURE_2D, SOLA_TEX); glTexSubImage2D(GL_TEXTURE_2D, 0, i % SOL_COLS * SOL_PAS, i / SOL_COLS * SOL_PAS, SOL_PAS, SOL_PAS, GL_RGBA, GL_UNSIGNED_BYTE, b);
    glActiveTexture(GL_TEXTURE0); SOLA.sale = 1; free(q); free(b);
    return i;
}
/* au début de la lecture d'une carte : tout est relu si le NAS a changé quelque chose, ou si l'atlas se remplit */
static void solsDebut(void) {
    if (SOLA.gen == contenuGen && SOLA.j && SOLA.n < SOL_COLS * SOL_COLS - 12) return;
    SOLA.gen = contenuGen; SOLA.n = 0; memset(SOLA.t, 0, sizeof SOLA.t); cJSON_Delete(SOLA.j); SOLA.j = lireJSON("sols3d.json");
}
/* à la fin (carte, arène du combat) : les mipmaps des images ajoutées */
static void solsFin(void) {
    if (!SOLA.sale) return;
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, SOLA_TEX); glGenerateMipmap(GL_TEXTURE_2D); glActiveTexture(GL_TEXTURE0); SOLA.sale = 0;
}
static float solRegle(const char *partie, const char *cle, float def) { return (float)jnum(cJSON_GetObjectItem(SOLA.j, partie), cle, def); }
static int solMetres(cJSON *o) { return (int)clampf(floorf((float)jnum(o, "metres", 3) + .5f), 1, 12); }
static const SolT *solT(char s) {
    static const SolT rien = {1, -1, 1, 0, -1, 1, 0, {1, 1, 1}};
    if ((unsigned char)s >= 128 || C.interieur) return &rien;
    SolT *t = &SOLA.t[(int)s]; if (t->lu) return t;
    if (!SOLA.j) solsDebut();
    *t = rien; cJSON *o, *f = NULL; cJSON_ArrayForEach(o, cJSON_GetObjectItem(SOLA.j, "sols")) if (strchr(jstr(o, "lettres", ""), s)) { f = o; break; }
    if (!s || !f) return t;
    t->tuile = solTuile(jstr(f, "texture", "")); t->metres = solMetres(f); t->niveau = (int)jnum(f, "niveau", 0); t->lum = clampf((float)jnum(f, "brille", 0), 0, .95f);
    const char *te = jstr(f, "couleur", ""); t->moy = te[0] == '#' ? couleurHex(te) : t->tuile >= 0 ? SOLA.moy[t->tuile] : couleurSolNom(s);
    cJSON *tal = cJSON_GetObjectItem(SOLA.j, "talus"); const char *m = jstr(f, "mur", ""); t->mur = solTuile(m[0] ? m : jstr(tal, "texture", "")); t->murM = m[0] ? t->metres : solMetres(tal);
    return t;
}
/* la couleur d'un sol (la moyenne de son image, ou celle choisie dans l'atelier), à la saison d'aujourd'hui */
static V3 couleurSol(char c) { const SolT *t = solT(c); return saisonSol(c, t->tuile >= 0 ? t->moy : couleurSolNom(c)); }
/* un sol prêt à dessiner : son image (celle de la saison sous la neige), les mètres qu'elle couvre, et la teinte qui lui donne sa couleur */
typedef struct { int tuile, metres; V3 teinte; float lum; } SolD;
static SolD solD(char s) {
    const SolT *t = solT(s); SolD d = {t->tuile, t->metres, couleurSol(s), t->lum};
    if (SD.sol && SD.s.tex[0] && SD.s.force >= .5f && !C.interieur && s && strchr(SOL_HERBE, s)) {
        int n = solTuile(SD.s.tex); if (n >= 0) { d.tuile = n; d.metres = (int)clampf(floorf(1 / fmaxf((float)jnum(SD.sol, "rep", .5), .05f) + .5f), 1, 12); } }
    if (d.tuile >= 0) { V3 m = SOLA.moy[d.tuile]; d.teinte = v3(fminf(d.teinte.x / fmaxf(m.x, .04f), 3), fminf(d.teinte.y / fmaxf(m.y, .04f), 3), fminf(d.teinte.z / fmaxf(m.z, .04f), 3)); }
    return d;
}
/* de grandes plages un peu plus claires ou plus sombres, qui se suivent d'une case à l'autre (plus de damier) */
static float solNuance(float x, float z) {
    float k = (float)jnum(SOLA.j, "nuances", .5) * .16f;
    return 1 + k * .5f * (sinf(x * .55f + 1.3f * sinf(z * .31f)) + sinf(z * .47f + 1.7f * sinf(x * .23f) + 2));
}
/* un sommet du sol, dans la case (x, y) (il peut en dépasser de quelques cm) ; k : plus clair ou plus sombre */
static void solPoint(Constr *c, const SolD *d, int x, int y, V3 p, float k) {
    float m = (float)d->metres; k *= solNuance(p.x, p.z);
    cPointT(c, p, v3(0, 1, 0), vmul(d->teinte, k), d->lum, (x % d->metres + p.x - x) / m, (y % d->metres + p.z - y) / m, d->tuile >= 0 ? (float)(SOL_CASE + d->tuile) : -1);
}
static void solTri(Constr *c, const SolD *d, int x, int y, V3 a, V3 b, V3 e, float ka, float kb, float ke) {      /* tourné vers le haut quel que soit l'ordre */
    if (vcross(vsub(b, a), vsub(e, a)).y < 0) { V3 t = b; b = e; e = t; float k = kb; kb = ke; ke = k; }
    solPoint(c, d, x, y, a, ka); solPoint(c, d, x, y, b, kb); solPoint(c, d, x, y, e, ke);
}
static void solCarre(Constr *c, int x, int y, float h, char s) {
    SolD d = solD(s); V3 a = v3(x, h, y + 1), b = v3(x + 1, h, y + 1), e = v3(x + 1, h, y), f = v3(x, h, y);
    solTri(c, &d, x, y, a, b, e, 1, 1, 1); solTri(c, &d, x, y, a, e, f, 1, 1, 1);
}

/* ---- les festons : 2 ou 3 ronds par mètre, tirés d'après la place sur la carte (g : le côté) ; u et p (0 à 1) de chaque point ---- */
#define FESTON_MAX 13
static int solFeston(int x, int y, int g, float *u, float *p) {
    static const float U[4] = {0, .16f, .5f, .84f}, R[4] = {0, .8f, 1, .8f}; int n = 2 + (int)(hache(x, y, 81 + g) & 1), k = 0; float a = 0;
    for (int i = 0; i < n; i++) {
        float b = i == n - 1 ? 1 : (i + 1 + (hachef(x * 5 + i, y, 91 + g) - .5f) * .4f) / n, r = .62f + .38f * hachef(x, y * 5 + i, 101 + g);
        for (int q = 0; q < 4; q++) { u[k] = a + (b - a) * U[q]; p[k++] = q ? .34f + (r - .34f) * R[q] : .34f; }
        a = b;
    }
    u[k] = 1; p[k++] = .34f; return k;
}
/* ---- les jointures entre les sols (demande de steve, 2026-12-21 : « créer des jointures entre l'herbe et les chemins ») ---- */
static int solVoisinPousse(int x, int y, int nx, int ny) {
    if (nx < 0 || ny < 0 || nx >= C.L || ny >= C.H || C.niv[ny][nx] != C.niv[y][x]) return 0;
    int a = solT(C.sol[y][x])->niveau, b = solT(C.sol[ny][nx])->niveau; return a > 0 && b > a;
}
static void solJointures(Constr *c, int x, int y) {
    int nv = solT(C.sol[y][x])->niveau; float large = solRegle("bords", "largeur", 1) * .26f, ombre = clampf(solRegle("bords", "ombre", .3f), 0, .9f);
    if (nv <= 0 || large <= .01f) return;
    float h = hauteurNiv(C.niv[y][x]); SolD ici = solD(C.sol[y][x]);
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; k++) {
        int nx = x + DX[k], ny = y + DY[k]; if (!solVoisinPousse(x, y, nx, ny)) continue;
        int nn = solT(C.sol[ny][nx])->niveau, om = ombre > 0 && nv < SOL_POUSSE; SolD d = solD(C.sol[ny][nx]);
        float ox = DX[k] > 0 ? x + 1 : x, oz = DY[k] > 0 ? y + 1 : y, tx = DY[k] ? 1 : 0, tz = DX[k] ? 1 : 0, ix = -DX[k], iz = -DY[k], u[FESTON_MAX], p[FESTON_MAX], hh = h + .009f + nn * .0004f;
        int n = solFeston(x, y, k, u, p); V3 av[2];
        #define SF(q, y) v3(ox + tx * u[i] + ix * (q), y, oz + tz * u[i] + iz * (q))
        for (int l = 0; l + 4 < n; l += 4) {      /* un feston = un éventail (peu de triangles : le budget des grandes places) ; un peu sur le voisin : pas de fente */
            int i = l; V3 o = SF(-.03f, hh), a = SF(p[i] * large, hh);
            for (int q = 1; q <= 5; q++) { i = l + (q < 5 ? q : 4); V3 b = SF(q < 5 ? p[i] * large : -.03f, hh); solTri(c, &d, x, y, o, a, b, 1, 1.04f, q < 5 ? 1.04f : 1); a = b; }
        }
        if (om) for (int i = 0; i < n; i += i && i < n - 2 ? 2 : 1) {      /* son ombre : par les épaules des festons */
            V3 a = SF(p[0] * large, h + .005f), b = SF(p[i] * large + .12f, h + .005f);
            if (i) { solTri(c, &ici, x, y, av[0], a, b, 1 - ombre, 1 - ombre, 1); solTri(c, &ici, x, y, av[0], b, av[1], 1 - ombre, 1, 1); }
            av[0] = a; av[1] = b;
        }
        #undef SF
    }
    for (int k = 0; k < 4; k++) {        /* les coins : un voisin en diagonale qui pousse, sans voisin des deux côtés */
        int sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1;
        if (!solVoisinPousse(x, y, x + sx, y + sy) || solVoisinPousse(x, y, x + sx, y) || solVoisinPousse(x, y, x, y + sy)) continue;
        SolD d = solD(C.sol[y + sy][x + sx]); float cx = sx > 0 ? x + 1 : x, cz = sy > 0 ? y + 1 : y, r = large * (.6f + hachef(x, y, 85 + k) * .3f), hh = h + .009f + solT(C.sol[y + sy][x + sx])->niveau * .0004f;
        V3 o = v3(cx, hh, cz), a = o, a2 = o;
        for (int i = 0; i <= 3; i++) { float t = i * PI / 6, ca = cosf(t) * sx, sa = sinf(t) * sy; V3 b = v3(cx - ca * r, hh, cz - sa * r), b2 = v3(cx - ca * (r + .1f), h + .005f, cz - sa * (r + .1f));
            if (i) { solTri(c, &d, x, y, o, a, b, 1, 1.04f, 1.04f);
                if (ombre > 0 && nv < SOL_POUSSE) { V3 e = a, f = b; e.y = f.y = h + .005f; solTri(c, &ici, x, y, e, f, b2, 1 - ombre, 1 - ombre, 1); solTri(c, &ici, x, y, e, b2, a2, 1 - ombre, 1, 1); } }
            a = b; a2 = b2; }
    }
}

/* ---- les talus : le côté k d'une case (0 : +x, 1 : −x, 2 : +y, 3 : −y), de sa hauteur h à celle de la voisine nh ; bord : au bord de la carte (jamais vu de près) ---- */
static void solMurPoint(Constr *c, const SolD *d, V3 p, V3 n, float u, float v, float k) {
    cPointT(c, p, n, vmul(d->teinte, k * solNuance(p.x, p.z)), d->lum, u, v, d->tuile >= 0 ? (float)(SOL_CASE + d->tuile) : -1);
}
static void solTalus(Constr *c, int x, int y, int k, float h, float nh, int bord) {
    static const int AX[4] = {1, 0, 0, 1}, AZ[4] = {1, 0, 1, 0}, TX[4] = {0, 0, 1, -1}, TZ[4] = {-1, 1, 0, 0}, NX[4] = {1, -1, 0, 0}, NZ[4] = {0, 0, 1, -1};
    const SolT *t = solT(C.sol[y][x]); SolD haut = solD(C.sol[y][x]), mur = {t->mur, t->murM, t->mur >= 0 ? v3(1, 1, 1) : couleurHex("#8a5a34"), 0}; if (t->mur == t->tuile) mur = haut;
    V3 a = v3(x + AX[k], 0, y + AZ[k]), dir = v3(TX[k], 0, TZ[k]), n = v3(NX[k], 0, NZ[k]);
    int pend = !bord && t->niveau >= SOL_POUSSE && solRegle("talus", "retombe", 1) > 0; float dh = h - nh, lev = pend ? h : fmaxf(h - .08f, nh);
    #define MP(D, uu, yy, dec, kk) do { V3 q = vadd(vadd(a, vmul(dir, uu)), vmul(n, dec)); q.y = yy; float M = fmaxf((float)(D)->metres, dh); int g = TX[k] ? x : y; float w = TX[k] ? q.x - x : q.z - y; \
        solMurPoint(c, D, q, n, (g % (D)->metres + w) / (D)->metres, (h - (yy)) / M, kk); } while (0)
    #define MQ(D, u0, u1, ya0, ya1, yb0, yb1, dec, kb, kh) do { MP(D, u0, ya0, dec, kb); MP(D, u1, ya1, dec, kb); MP(D, u1, yb1, dec, kh); MP(D, u0, ya0, dec, kb); MP(D, u1, yb1, dec, kh); MP(D, u0, yb0, dec, kh); } while (0)
    MQ(&mur, 0, 1, nh, nh, lev, lev, 0, .82f, 1);
    if (lev < h) MQ(&haut, 0, 1, lev, lev, h, h, 0, .86f, .86f);
    if (pend) { float u[FESTON_MAX], p[FESTON_MAX], L = fminf(solRegle("talus", "retombe", 1) * .2f, dh * .75f); int m = solFeston(x, y, k + 4, u, p);
        for (int i = 1; i < m; i++) MQ(&haut, u[i - 1], u[i], h - p[i - 1] * L, h - p[i] * L, h + .001f, h + .001f, .014f, .84f, .98f); }
    #undef MQ
    #undef MP
}
