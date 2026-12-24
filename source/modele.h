/* modele.h — lire les modèles glTF 2.0 binaires (.glb) : maillages, couleurs, matériaux, nœuds, peau (squelette) et animations.
   Un modèle sans peau est mis à plat dans le format de rendu.h (triangles : position, normale, couleur + « lumineux »).
   Un modèle avec peau garde ses sommets dans la pose de repos, avec 4 os et 4 poids par sommet ; le shader VS3D_OS
   les place selon la pose de l'animation (32 os au plus).
   Les animations viennent du .glb lui-même, puis de squelettes3d/<famille>.glb (le nom de skins[0]) : elles sont
   reliées aux os par leur nom, pour servir à tous les Animones d'une famille.
   Textures : baseColorTexture + TEXCOORD_n (image dans le .glb ou à côté), rangées dans l'atlas de textures.h. Voir tools/gen_animone3d.py. */
#pragma once
#include "cJSON.h"

/* ---- le modèle en mémoire ---- */
typedef struct { char nom[32]; int parent; V3 t, s; float q[4]; M4 inv; } Os;       /* la pose de repos d'un os */
typedef struct { int os, chemin, n, marche; float *temps, *val; } Canal;            /* chemin : 0 translation, 1 rotation, 2 échelle */
typedef struct { char nom[32]; float duree; int boucle, ncanaux; Canal *canaux; } Anim;
#define LOD_MAX 3
typedef struct {
    Mesh mesh; int peau;            /* peau : le maillage suit les os (VFOS flottants par sommet) */
    Mesh lod[LOD_MAX - 1]; int nlod; int trianglesLod[LOD_MAX];   /* niveaux de détail 1 et 2 (MSFT_lod) */
    Os os[OS_MAX]; int nos;
    Anim *anims; int nanims;
    int triangles; char famille[32];
    V3 coiffe; float coiffeR; int coiffeOs;   /* où poser un accessoire (variantes.h) : le haut du crâne en pose de repos, la demi-largeur de la tête, son os */
    V3 assise; float assiseR; int assiseOs;   /* où s'assoit le héros (transports.h) : le creux du dos, la demi-largeur du dos, l'os du corps */
} Modele;
static int modeleAnimIdx(const Modele *m, const char *nom) { for (int i = 0; i < m->nanims; i++) if (!strcmp(m->anims[i].nom, nom)) return i; return -1; }
static void modeleLiberer(Modele *m) {
    for (int i = 0; i < m->nanims; i++) {
        for (int c = 0; c < m->anims[i].ncanaux; c++) { free(m->anims[i].canaux[c].temps); free(m->anims[i].canaux[c].val); }
        free(m->anims[i].canaux);
    }
    free(m->anims); liberer(&m->mesh); for (int i = 0; i < m->nlod; i++) liberer(&m->lod[i]);
    memset(m, 0, sizeof *m);
}

/* ---- lecture du .glb ---- */
typedef struct {
    cJSON *doc;
    const unsigned char *bin; size_t nbin;
    int triangles, peau;            /* peau : le nœud qui porte skins[0], sinon -1 */
    int lodDe;                      /* le nœud qui a l'extension MSFT_lod, sinon -1 */
    float *v; int n, cap;           /* les sommets lus, VFOS flottants chacun */
    char nom[96];                   /* le fichier (pour les textures : leur chemin, leur clé) */
    char erreur[120];
} Glb;

static int glbErreur(Glb *g, const char *msg) { if (!g->erreur[0]) snprintf(g->erreur, sizeof g->erreur, "%s", msg); return 0; }
static cJSON *glbItem(cJSON *tab, int i) { return i >= 0 ? cJSON_GetArrayItem(tab, i) : NULL; }
static int glbEntier(cJSON *o, const char *k, int def) { cJSON *v = cJSON_GetObjectItem(o, k); return cJSON_IsNumber(v) ? v->valueint : def; }
static float glbNombre(cJSON *a, int i, float def) { cJSON *v = cJSON_GetArrayItem(a, i); return cJSON_IsNumber(v) ? (float)v->valuedouble : def; }

/* sRGB <-> linéaire : les couleurs d'un glTF sont linéaires, le shader du jeu travaille en sRGB */
static float versSRGB(float c) {
    c = clampf(c, 0, 1);
    return c <= 0.0031308f ? c * 12.92f : 1.055f * powf(c, 1 / 2.4f) - 0.055f;
}

/* un « accesseur » : n éléments de k composantes (k = 1 à 16), lus en flottants */
typedef struct { const unsigned char *p; int n, k, type, norm, pas; } Acces;
static int glbAcces(Glb *g, int idx, Acces *a) {
    memset(a, 0, sizeof *a);
    cJSON *acc = glbItem(cJSON_GetObjectItem(g->doc, "accessors"), idx);
    if (!acc) return glbErreur(g, "accesseur absent");
    const char *t = cJSON_GetStringValue(cJSON_GetObjectItem(acc, "type"));
    a->k = !t ? 0 : !strcmp(t, "SCALAR") ? 1 : !strcmp(t, "VEC2") ? 2 : !strcmp(t, "VEC3") ? 3 : !strcmp(t, "VEC4") ? 4 : !strcmp(t, "MAT4") ? 16 : 0;
    a->type = glbEntier(acc, "componentType", 0); a->n = glbEntier(acc, "count", 0);
    a->norm = cJSON_IsTrue(cJSON_GetObjectItem(acc, "normalized"));
    int taille = a->type == 5126 || a->type == 5125 ? 4 : a->type == 5123 || a->type == 5122 ? 2 : a->type == 5121 || a->type == 5120 ? 1 : 0;
    if (!a->k || !taille || a->n <= 0) return glbErreur(g, "accesseur d'un type inconnu");
    cJSON *vue = glbItem(cJSON_GetObjectItem(g->doc, "bufferViews"), glbEntier(acc, "bufferView", -1));
    if (!vue) return glbErreur(g, "accesseur sans bufferView (non pris en charge)");
    if (glbEntier(vue, "buffer", 0) != 0) return glbErreur(g, "un seul buffer (celui du .glb) est pris en charge");
    size_t debut = (size_t)glbEntier(vue, "byteOffset", 0) + (size_t)glbEntier(acc, "byteOffset", 0);
    size_t fin = (size_t)glbEntier(vue, "byteOffset", 0) + (size_t)glbEntier(vue, "byteLength", 0);
    a->pas = glbEntier(vue, "byteStride", 0); if (!a->pas) a->pas = taille * a->k;
    if (fin > g->nbin || debut + (size_t)(a->n - 1) * a->pas + (size_t)taille * a->k > fin) return glbErreur(g, "accesseur hors du fichier");
    a->p = g->bin + debut;
    return a->n;
}
static float glbLire(const Acces *a, int i, int c) {
    const unsigned char *q = a->p + (size_t)i * a->pas;
    switch (a->type) {
    case 5126: { float f; memcpy(&f, q + 4 * c, 4); return f; }
    case 5125: { Uint32 v; memcpy(&v, q + 4 * c, 4); return a->norm ? v / 4294967295.f : (float)v; }
    case 5123: { Uint16 v; memcpy(&v, q + 2 * c, 2); return a->norm ? v / 65535.f : (float)v; }
    case 5122: { Sint16 v; memcpy(&v, q + 2 * c, 2); return a->norm ? fmaxf(v / 32767.f, -1) : (float)v; }
    case 5121: { Uint8 v = q[c]; return a->norm ? v / 255.f : (float)v; }
    case 5120: { Sint8 v = (Sint8)q[c]; return a->norm ? fmaxf(v / 127.f, -1) : (float)v; }
    }
    return 0;
}
static V3 glbV3(const Acces *a, int i) { return v3(glbLire(a, i, 0), glbLire(a, i, 1), glbLire(a, i, 2)); }

/* la place d'un nœud : translation, rotation (quaternion), échelle ; ou « matrix » */
static void glbTRS(cJSON *n, V3 *t, float q[4], V3 *s) {
    cJSON *tt = cJSON_GetObjectItem(n, "translation"), *qq = cJSON_GetObjectItem(n, "rotation"), *ss = cJSON_GetObjectItem(n, "scale");
    *t = v3(glbNombre(tt, 0, 0), glbNombre(tt, 1, 0), glbNombre(tt, 2, 0));
    q[0] = glbNombre(qq, 0, 0); q[1] = glbNombre(qq, 1, 0); q[2] = glbNombre(qq, 2, 0); q[3] = glbNombre(qq, 3, 1);
    *s = v3(glbNombre(ss, 0, 1), glbNombre(ss, 1, 1), glbNombre(ss, 2, 1));
}
static M4 trsMatrice(V3 t, const float q[4], V3 s) { return m4mul(m4trans(t), m4mul(m4quat(q[0], q[1], q[2], q[3]), m4echelle(s))); }
static M4 glbLocale(cJSON *n) {
    cJSON *mat = cJSON_GetObjectItem(n, "matrix");
    if (cJSON_GetArraySize(mat) == 16) { M4 r; for (int i = 0; i < 16; i++) r.m[i] = glbNombre(mat, i, 0); return r; }
    V3 t, s; float q[4]; glbTRS(n, &t, q, &s);
    return trsMatrice(t, q, s);
}

static void glbSommet(Glb *g, V3 p, V3 n, V3 c, float lum, float u, float v, float tex, const float j[4], const float w[4]) {
    if (g->n == g->cap) { g->cap = g->cap ? g->cap * 2 : 1024; g->v = (float *)realloc(g->v, sizeof(float) * VFOS * g->cap); }
    float *d = g->v + (size_t)g->n++ * VFOS;
    d[0] = p.x; d[1] = p.y; d[2] = p.z; d[3] = n.x; d[4] = n.y; d[5] = n.z; d[6] = c.x; d[7] = c.y; d[8] = c.z; d[9] = lum;
    d[10] = u; d[11] = v; d[12] = tex;
    for (int k = 0; k < 4; k++) { d[13 + k] = j[k]; d[17 + k] = w[k]; }
}
/* la texture d'un matériau (baseColorTexture) : son image, dans le .glb (bufferView) ou à côté (uri, relative au .glb) ;
   renvoie sa case dans l'atlas (textures.h), −1 sans texture ; *uvSet : le TEXCOORD_n à lire */
static int glbTexture(Glb *g, cJSON *mat, int *uvSet) {
    cJSON *bt = cJSON_GetObjectItem(cJSON_GetObjectItem(mat, "pbrMetallicRoughness"), "baseColorTexture");
    if (!bt) return -1;
    *uvSet = glbEntier(bt, "texCoord", 0);
    cJSON *tx = glbItem(cJSON_GetObjectItem(g->doc, "textures"), glbEntier(bt, "index", -1));
    int si = glbEntier(tx, "source", -1);
    cJSON *im = glbItem(cJSON_GetObjectItem(g->doc, "images"), si);
    if (!im) return -1;
    const char *uri = cJSON_GetStringValue(cJSON_GetObjectItem(im, "uri"));
    if (uri && strncmp(uri, "data:", 5)) {                     /* un fichier : chemin relatif au .glb, « ../ » compris */
        char ch[160]; snprintf(ch, sizeof ch, "%s", g->nom);
        char *b = strrchr(ch, '/'); if (b) b[1] = 0; else ch[0] = 0;
        while (!strncmp(uri, "../", 3)) { uri += 3; size_t l = strlen(ch); if (l) { ch[l - 1] = 0; b = strrchr(ch, '/'); if (b) b[1] = 0; else ch[0] = 0; } }
        if (!strncmp(uri, "./", 2)) uri += 2;
        snprintf(ch + strlen(ch), sizeof ch - strlen(ch), "%s", uri);
        return texTuile(ch);
    }
    cJSON *vue = glbItem(cJSON_GetObjectItem(g->doc, "bufferViews"), glbEntier(im, "bufferView", -1));
    if (!vue) return -1;
    size_t debut = (size_t)glbEntier(vue, "byteOffset", 0), n = (size_t)glbEntier(vue, "byteLength", 0);
    if (debut + n > g->nbin) return -1;
    char cle[128]; snprintf(cle, sizeof cle, "%s#%d", g->nom, si);
    return texTuilePNG(cle, g->bin + debut, n);
}

/* une primitive (des triangles), transformée par m ; avecPeau : sommets en pose de repos, avec leurs os */
static int glbPrimitive(Glb *g, cJSON *prim, M4 m, int avecPeau) {
    int mode = glbEntier(prim, "mode", 4);
    if (mode != 4) return 1;                                   /* lignes, points : ignorés */
    cJSON *attr = cJSON_GetObjectItem(prim, "attributes");
    Acces pos, nrm, col, ind, jts, pds;
    if (!glbAcces(g, glbEntier(attr, "POSITION", -1), &pos) || pos.k != 3) return glbErreur(g, "primitive sans POSITION");
    int aNrm = cJSON_GetObjectItem(attr, "NORMAL") && glbAcces(g, glbEntier(attr, "NORMAL", -1), &nrm) && nrm.k == 3 && nrm.n == pos.n;
    int aCol = cJSON_GetObjectItem(attr, "COLOR_0") && glbAcces(g, glbEntier(attr, "COLOR_0", -1), &col) && col.k >= 3 && col.n == pos.n;
    int aInd = cJSON_GetObjectItem(prim, "indices") && glbAcces(g, glbEntier(prim, "indices", -1), &ind) && ind.k == 1;
    int aOs = avecPeau && cJSON_GetObjectItem(attr, "JOINTS_0") && cJSON_GetObjectItem(attr, "WEIGHTS_0")
              && glbAcces(g, glbEntier(attr, "JOINTS_0", -1), &jts) && glbAcces(g, glbEntier(attr, "WEIGHTS_0", -1), &pds)
              && jts.k == 4 && pds.k == 4 && jts.n == pos.n && pds.n == pos.n;
    if (g->erreur[0]) return 0;
    if (aOs) m = m4id();                                       /* glTF : un maillage avec peau ignore la place de son nœud */
    /* le matériau : couleur de base (multipliée par COLOR_0) ; émissif = lumineux */
    cJSON *mat = glbItem(cJSON_GetObjectItem(g->doc, "materials"), glbEntier(prim, "material", -1));
    cJSON *bcf = cJSON_GetObjectItem(cJSON_GetObjectItem(mat, "pbrMetallicRoughness"), "baseColorFactor");
    V3 base = v3(glbNombre(bcf, 0, 1), glbNombre(bcf, 1, 1), glbNombre(bcf, 2, 1));
    int uvSet = 0, tex = glbTexture(g, mat, &uvSet); Acces uvs; char nuv[16]; snprintf(nuv, sizeof nuv, "TEXCOORD_%d", uvSet);
    if (tex >= 0 && !(cJSON_GetObjectItem(attr, nuv) && glbAcces(g, glbEntier(attr, nuv, -1), &uvs) && uvs.k == 2 && uvs.n == pos.n)) { tex = -1; g->erreur[0] = 0; }
    cJSON *em = cJSON_GetObjectItem(mat, "emissiveFactor");
    float lum = fmaxf(glbNombre(em, 0, 0), fmaxf(glbNombre(em, 1, 0), glbNombre(em, 2, 0))) > 0.01f ? 1.f : 0.f;
    /* les normales suivent l'inverse transposée (à un facteur près : les cofacteurs) */
    V3 ca = v3(m.m[0], m.m[1], m.m[2]), cb = v3(m.m[4], m.m[5], m.m[6]), cc = v3(m.m[8], m.m[9], m.m[10]);
    V3 n0 = vcross(cb, cc), n1 = vcross(cc, ca), n2 = vcross(ca, cb);
    int retourne = vdot(ca, n0) < 0;                         /* miroir : on garde les faces avant devant */
    int nt = (aInd ? ind.n : pos.n) / 3;
    for (int t = 0; t < nt; t++) {
        int id[3];
        for (int k = 0; k < 3; k++) {
            id[k] = aInd ? (int)glbLire(&ind, 3 * t + k, 0) : 3 * t + k;
            if (id[k] < 0 || id[k] >= pos.n) return glbErreur(g, "indice hors des sommets");
        }
        if (retourne) { int x = id[1]; id[1] = id[2]; id[2] = x; }
        V3 p[3]; for (int k = 0; k < 3; k++) p[k] = m4point(m, glbV3(&pos, id[k]));
        V3 face = vnorm(vcross(vsub(p[1], p[0]), vsub(p[2], p[0])));
        for (int k = 0; k < 3; k++) {
            V3 n = face;
            if (aNrm) { V3 l = glbV3(&nrm, id[k]); n = vnorm(vadd(vadd(vmul(n0, l.x), vmul(n1, l.y)), vmul(n2, l.z))); if (retourne) n = vmul(n, -1); }
            V3 lin = aCol ? v3(glbLire(&col, id[k], 0) * base.x, glbLire(&col, id[k], 1) * base.y, glbLire(&col, id[k], 2) * base.z) : base;
            float j[4] = {0, 0, 0, 0}, w[4] = {0, 0, 0, 0};
            if (aOs) for (int c = 0; c < 4; c++) {
                j[c] = glbLire(&jts, id[k], c); w[c] = glbLire(&pds, id[k], c);
                if (j[c] < 0 || j[c] >= OS_MAX) { j[c] = 0; w[c] = 0; }
            }
            float u = tex >= 0 ? glbLire(&uvs, id[k], 0) : 0, v = tex >= 0 ? glbLire(&uvs, id[k], 1) : 0;
            glbSommet(g, p[k], n, v3(versSRGB(lin.x), versSRGB(lin.y), versSRGB(lin.z)), lum, u, v, (float)tex, j, w);
        }
    }
    g->triangles += nt;
    return 1;
}
static int glbNoeud(Glb *g, int idx, M4 parent, int profondeur) {
    cJSON *n = glbItem(cJSON_GetObjectItem(g->doc, "nodes"), idx);
    if (!n || profondeur > 32) return glbErreur(g, "nœud absent ou arbre trop profond");
    M4 m = m4mul(parent, glbLocale(n));
    int avecPeau = glbEntier(n, "skin", -1) == 0;
    if (avecPeau) g->peau = idx;
    if (g->lodDe < 0 && cJSON_GetObjectItem(cJSON_GetObjectItem(n, "extensions"), "MSFT_lod")) g->lodDe = idx;
    cJSON *mesh = glbItem(cJSON_GetObjectItem(g->doc, "meshes"), glbEntier(n, "mesh", -1)), *p;
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(mesh, "primitives")) if (!glbPrimitive(g, p, m, avecPeau)) return 0;
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(n, "children")) if (!cJSON_IsNumber(p) || !glbNoeud(g, p->valueint, m, profondeur + 1)) return 0;
    return 1;
}

/* ouvre un .glb : en-tête, JSON, binaire ; renvoie le fichier, à rendre avec glbFermer */
static unsigned char *glbOuvrir(const char *nom, Glb *g) {
    memset(g, 0, sizeof *g); g->peau = -1; g->lodDe = -1; snprintf(g->nom, sizeof g->nom, "%s", nom);
    size_t n = 0; unsigned char *f = (unsigned char *)lireContenu(nom, &n);
    if (!f) { glbErreur(g, "fichier absent"); return NULL; }
    Uint32 h[5] = {0};
    if (n >= 20) memcpy(h, f, 20);
    if (h[0] != 0x46546C67 || h[1] != 2) glbErreur(g, "ce n'est pas un glTF 2.0 binaire");
    else if (h[2] > n || h[4] != 0x4E4F534A || 20 + (size_t)h[3] > n) glbErreur(g, "en-tête ou bloc JSON abîmé");
    else {
        g->doc = cJSON_ParseWithLength((const char *)f + 20, h[3]);
        size_t b = 20 + (size_t)h[3];
        if (b + 8 <= n) {
            Uint32 bh[2]; memcpy(bh, f + b, 8);
            if (bh[1] == 0x004E4942 && b + 8 + bh[0] <= n) { g->bin = f + b + 8; g->nbin = bh[0]; }
        }
        if (!g->doc) glbErreur(g, "JSON invalide");
    }
    return f;
}
static void glbFermer(Glb *g, unsigned char *f) { cJSON_Delete(g->doc); free(f); free(g->v); g->doc = NULL; g->v = NULL; }

/* tous les triangles de la scène */
static int glbScene(Glb *g) {
    cJSON *scene = glbItem(cJSON_GetObjectItem(g->doc, "scenes"), glbEntier(g->doc, "scene", 0)), *r;
    if (scene) { cJSON_ArrayForEach(r, cJSON_GetObjectItem(scene, "nodes")) if (!cJSON_IsNumber(r) || !glbNoeud(g, r->valueint, m4id(), 0)) break; }
    else {   /* pas de scène : le premier maillage */
        cJSON *m = glbItem(cJSON_GetObjectItem(g->doc, "meshes"), 0), *p;
        cJSON_ArrayForEach(p, cJSON_GetObjectItem(m, "primitives")) if (!glbPrimitive(g, p, m4id(), 0)) break;
    }
    if (!g->erreur[0] && !g->triangles) glbErreur(g, "aucun triangle");
    return !g->erreur[0];
}

/* le modèle à plat, en pose de repos, dans le constructeur c (format de rendu.h) ; renvoie le nombre de triangles */
static int glbLireModele(const char *nom, Constr *c) {
    Glb g; unsigned char *f = glbOuvrir(nom, &g);
    if (f && !g.erreur[0]) glbScene(&g);
    if (g.erreur[0]) { if (f) SDL_Log("modèle %s : %s", nom, g.erreur); glbFermer(&g, f); return 0; }
    for (int i = 0; i < g.n; i++) { float *d = g.v + (size_t)i * VFOS; cPointT(c, v3(d[0], d[1], d[2]), v3(d[3], d[4], d[5]), v3(d[6], d[7], d[8]), d[9], d[10], d[11], d[12]); }
    int t = g.triangles; glbFermer(&g, f);
    return t;
}

/* ---- squelette et animations ---- */
static int osIdx(const Modele *m, const char *nom) { for (int i = 0; i < m->nos; i++) if (!strcmp(m->os[i].nom, nom)) return i; return -1; }

/* les os de skins[0] : noms, parents, pose de repos, matrices inverses */
static int glbOs(Glb *g, Modele *m) {
    cJSON *skin = glbItem(cJSON_GetObjectItem(g->doc, "skins"), 0), *nodes = cJSON_GetObjectItem(g->doc, "nodes"), *j;
    cJSON *joints = cJSON_GetObjectItem(skin, "joints");
    int n = cJSON_GetArraySize(joints), idx[OS_MAX];
    if (n <= 0 || n > OS_MAX) return glbErreur(g, "squelette vide ou de plus de 32 os");
    const char *fam = cJSON_GetStringValue(cJSON_GetObjectItem(skin, "name"));
    snprintf(m->famille, sizeof m->famille, "%s", fam ? fam : "");
    Acces inv; int aInv = cJSON_GetObjectItem(skin, "inverseBindMatrices") && glbAcces(g, glbEntier(skin, "inverseBindMatrices", -1), &inv) && inv.k == 16 && inv.n >= n;
    if (g->erreur[0]) return 0;
    m->nos = 0;
    cJSON_ArrayForEach(j, joints) {
        cJSON *nd = cJSON_IsNumber(j) ? glbItem(nodes, j->valueint) : NULL;
        if (!nd) return glbErreur(g, "os sans nœud");
        Os *o = &m->os[m->nos]; idx[m->nos] = j->valueint;
        const char *nn = cJSON_GetStringValue(cJSON_GetObjectItem(nd, "name"));
        snprintf(o->nom, sizeof o->nom, "%s", nn ? nn : "");
        glbTRS(nd, &o->t, o->q, &o->s);
        o->inv = m4id(); if (aInv) for (int k = 0; k < 16; k++) o->inv.m[k] = glbLire(&inv, m->nos, k);
        o->parent = -1; m->nos++;
    }
    /* les parents : l'os dont les enfants contiennent celui-ci ; un parent doit venir avant ses enfants */
    for (int a = 0; a < m->nos; a++) {
        cJSON *e;
        cJSON_ArrayForEach(e, cJSON_GetObjectItem(glbItem(nodes, idx[a]), "children"))
            for (int b = 0; b < m->nos; b++) if (cJSON_IsNumber(e) && e->valueint == idx[b]) m->os[b].parent = a;
    }
    for (int b = 0; b < m->nos; b++) if (m->os[b].parent >= b) return glbErreur(g, "un os vient avant son parent");
    return 1;
}
/* les animations du document, reliées aux os de m par leur nom ; ajoutées à m->anims si le nom n'y est pas déjà */
static void glbAnims(Glb *g, Modele *m) {
    cJSON *a, *nodes = cJSON_GetObjectItem(g->doc, "nodes");
    cJSON_ArrayForEach(a, cJSON_GetObjectItem(g->doc, "animations")) {
        const char *nom = cJSON_GetStringValue(cJSON_GetObjectItem(a, "name"));
        if (!nom || modeleAnimIdx(m, nom) >= 0) continue;
        Anim an; memset(&an, 0, sizeof an); snprintf(an.nom, sizeof an.nom, "%s", nom);
        cJSON *ex = cJSON_GetObjectItem(cJSON_GetObjectItem(a, "extras"), "boucle");
        an.boucle = ex ? cJSON_IsTrue(ex) : (!strcmp(nom, "attente") || !strcmp(nom, "marche") || !strcmp(nom, "course") || !strcmp(nom, "calin"));
        cJSON *c, *samplers = cJSON_GetObjectItem(a, "samplers");
        an.canaux = (Canal *)calloc((size_t)cJSON_GetArraySize(cJSON_GetObjectItem(a, "channels")) + 1, sizeof(Canal));
        cJSON_ArrayForEach(c, cJSON_GetObjectItem(a, "channels")) {
            cJSON *cible = cJSON_GetObjectItem(c, "target"), *smp = glbItem(samplers, glbEntier(c, "sampler", -1));
            const char *chemin = cJSON_GetStringValue(cJSON_GetObjectItem(cible, "path"));
            const char *nn = cJSON_GetStringValue(cJSON_GetObjectItem(glbItem(nodes, glbEntier(cible, "node", -1)), "name"));
            int os = nn ? osIdx(m, nn) : -1, ch = !chemin ? -1 : !strcmp(chemin, "translation") ? 0 : !strcmp(chemin, "rotation") ? 1 : !strcmp(chemin, "scale") ? 2 : -1;
            if (os < 0 || ch < 0 || !smp) continue;
            Acces ti, to;
            if (!glbAcces(g, glbEntier(smp, "input", -1), &ti) || !glbAcces(g, glbEntier(smp, "output", -1), &to)) { g->erreur[0] = 0; continue; }
            int k = ch == 1 ? 4 : 3;
            const char *interp = cJSON_GetStringValue(cJSON_GetObjectItem(smp, "interpolation"));
            int cubique = interp && !strcmp(interp, "CUBICSPLINE");
            if (ti.k != 1 || to.k != k || to.n != ti.n * (cubique ? 3 : 1)) continue;
            Canal *cn = &an.canaux[an.ncanaux++];
            cn->os = os; cn->chemin = ch; cn->n = ti.n; cn->marche = interp && !strcmp(interp, "STEP");
            cn->temps = (float *)malloc(sizeof(float) * ti.n); cn->val = (float *)malloc(sizeof(float) * k * ti.n);
            for (int i = 0; i < ti.n; i++) {
                cn->temps[i] = glbLire(&ti, i, 0);
                for (int q = 0; q < k; q++) cn->val[i * k + q] = glbLire(&to, cubique ? 3 * i + 1 : i, q);   /* spline : sans les tangentes */
            }
            if (cn->temps[ti.n - 1] > an.duree) an.duree = cn->temps[ti.n - 1];
        }
        if (!an.ncanaux) { free(an.canaux); continue; }
        m->anims = (Anim *)realloc(m->anims, sizeof(Anim) * (m->nanims + 1));
        m->anims[m->nanims++] = an;
    }
}

/* les sommets lus vers la carte graphique : VFOS flottants avec peau, sinon le format à VF flottants de rendu.h */
static Mesh glbEnvoyer(Glb *g, int peau) {
    if (peau) return envoyerOs(g->v, g->n);
    Mesh m = {0, g->n};
    for (int i = 0; i < g->n; i++) memmove(g->v + (size_t)i * VF, g->v + (size_t)i * VFOS, sizeof(float) * VF);
    glGenBuffers(1, &m.vbo); glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * VF * g->n, g->v, GL_STATIC_DRAW);
    return m;
}
/* où poser un chapeau (variantes.h) : au-dessus du milieu de la surface de l'os (-1 : toute la surface). Le milieu est pesé par l'aire des
   triangles : les yeux et le museau, faits de beaucoup de petits sommets, ne le tirent pas vers le visage. Autour de ce milieu on mesure la
   hauteur du crâne dans huit directions et on en prend une plutôt basse : une corne ou une antenne n'en occupe qu'une ou deux.
   Renvoie la demi-largeur, 0 sans surface. */
static float glbCoiffe(const Glb *g, int os, V3 *place) {
    V3 c = v3(0, 0, 0); float aire = 0, r = 0, tri[8]; int nh = 0;
    #define SOMMET(i) (g->v + (size_t)(i) * VFOS)
    #define DE_L_OS(d) (os < 0 || ((d)[17] > .5f && (int)((d)[13] + .5f) == os))
    for (int p = 0; p < 2; p++) { if (p) { if (aire <= 1e-9f) return 0; c = vmul(c, 1 / aire); } for (int i = 0; i + 2 < g->n; i += 3) {
        const float *q = SOMMET(i), *s = SOMMET(i + 1), *t = SOMMET(i + 2); if (!DE_L_OS(q)) continue;
        V3 u = v3(s[0] - q[0], s[1] - q[1], s[2] - q[2]), w = v3(t[0] - q[0], t[1] - q[1], t[2] - q[2]), m = v3((q[0] + s[0] + t[0]) / 3, (q[1] + s[1] + t[1]) / 3, (q[2] + s[2] + t[2]) / 3);
        float a = vlen(vcross(u, w));
        if (!p) { c = vadd(c, vmul(m, a)); aire += a; } else r += a * sqrtf((m.x - c.x) * (m.x - c.x) + (m.z - c.z) * (m.z - c.z));
    } }
    r /= aire;
    for (int k = 0; k < 8; k++) {        /* le triangle le plus haut à la verticale de chaque point */
        float x = c.x + sinf(k * PI / 4) * r * .6f, z = c.z + cosf(k * PI / 4) * r * .6f, haut = -1e9f;
        for (int i = 0; i + 2 < g->n; i += 3) {
            const float *q = SOMMET(i), *s = SOMMET(i + 1), *t = SOMMET(i + 2); if (!DE_L_OS(q)) continue;
            float d = (s[0] - q[0]) * (t[2] - q[2]) - (t[0] - q[0]) * (s[2] - q[2]); if (fabsf(d) < 1e-9f) continue;
            float a = ((x - q[0]) * (t[2] - q[2]) - (t[0] - q[0]) * (z - q[2])) / d, b = ((s[0] - q[0]) * (z - q[2]) - (x - q[0]) * (s[2] - q[2])) / d;
            if (a >= 0 && b >= 0 && a + b <= 1) haut = fmaxf(haut, q[1] + a * (s[1] - q[1]) + b * (t[1] - q[1]));
        }
        if (haut > -1e8f) { int q = nh++; while (q > 0 && tri[q - 1] > haut) { tri[q] = tri[q - 1]; q--; } tri[q] = haut; }
    }
    #undef DE_L_OS
    #undef SOMMET
    *place = v3(0, nh ? tri[nh / 3] : c.y, c.z);
    return r;
}
static void modeleCoiffe(const Glb *g, Modele *m) {
    int tete = m->peau ? osIdx(m, "tete") : -1, corps = m->peau ? osIdx(m, "corps") : -1; V3 pt, pc;
    float rt = tete >= 0 ? glbCoiffe(g, tete, &pt) : 0, rc = glbCoiffe(g, corps, &pc);
    if (rt > rc * .45f) { m->coiffeOs = tete; m->coiffe = pt; m->coiffeR = rt; }      /* sinon la « tête » n'est qu'une houppe ou une flamme : on coiffe le corps */
    else { m->coiffeOs = corps; m->coiffe = pc; m->coiffeR = rc; }
    m->coiffeR = clampf(m->coiffeR * 1.25f, 0, .5f);
}
/* où s'asseoir (transports.h) : sur la ligne du milieu, là où le dessus du corps est à découvert (ni tête, ni bosse, ni aile au-dessus), plutôt plat,
   et juste derrière la tête ; la demi-largeur du dos à cet endroit */
static void modeleAssise(const Glb *g, Modele *m) {
    enum { N = 33 }; int corps = m->peau ? osIdx(m, "corps") : -1; float z0 = 1e9f, z1 = -1e9f, hc[N], ht[N];
    m->assiseOs = corps; m->assise = v3(0, m->coiffe.y, 0); m->assiseR = m->coiffeR;
    #define SOMMET(i) (g->v + (size_t)(i) * VFOS)
    #define DU_CORPS(d) (corps < 0 || ((d)[17] > .5f && (int)((d)[13] + .5f) == corps))
    for (int i = 0; i < g->n; i++) { const float *q = SOMMET(i); if (DU_CORPS(q)) { z0 = fminf(z0, q[2]); z1 = fmaxf(z1, q[2]); } }
    if (z1 - z0 < .02f) return;
    for (int k = 0; k < N; k++) { hc[k] = ht[k] = -1e9f; float z = lerpf(z0, z1, (k + .5f) / N), x = .004f;
        for (int i = 0; i + 2 < g->n; i += 3) {
            const float *q = SOMMET(i), *s = SOMMET(i + 1), *t = SOMMET(i + 2); if (fminf(q[2], fminf(s[2], t[2])) > z || fmaxf(q[2], fmaxf(s[2], t[2])) < z) continue;
            float d = (s[0] - q[0]) * (t[2] - q[2]) - (t[0] - q[0]) * (s[2] - q[2]); if (fabsf(d) < 1e-9f) continue;
            float a = ((x - q[0]) * (t[2] - q[2]) - (t[0] - q[0]) * (z - q[2])) / d, b = ((s[0] - q[0]) * (z - q[2]) - (x - q[0]) * (s[2] - q[2])) / d;
            if (a < 0 || b < 0 || a + b > 1) continue;
            float y = q[1] + a * (s[1] - q[1]) + b * (t[1] - q[1]); ht[k] = fmaxf(ht[k], y); if (DU_CORPS(q)) hc[k] = fmaxf(hc[k], y); } }
    float hmax = -1e9f; for (int k = 0; k < N; k++) hmax = fmaxf(hmax, hc[k]);
    int mieux = -1; float note = 1e9f;
    for (int k = 2; k < N - 2; k++) { if (hc[k] < -1e8f) continue;
        float u = (k + .5f) / N, couvert = fmaxf(ht[k] - hc[k], 0) + .5f * fmaxf(fmaxf(ht[k + 1] - hc[k], ht[k - 1] - hc[k]), 0), pente = hc[k + 2] > -1e8f && hc[k - 2] > -1e8f ? fabsf(hc[k + 2] - hc[k - 2]) : .5f;
        float n = couvert * 3 + pente * .6f + fabsf(u - .45f) * .35f + (hmax - hc[k]) * .5f; if (n < note) { note = n; mieux = k; } }
    if (mieux < 0) return;
    float z = lerpf(z0, z1, (mieux + .5f) / N), r = 0;
    for (int i = 0; i < g->n; i++) { const float *q = SOMMET(i); if (DU_CORPS(q) && fabsf(q[2] - z) < (z1 - z0) * .14f && q[1] > hc[mieux] - .22f) r = fmaxf(r, fabsf(q[0])); }
    #undef DU_CORPS
    #undef SOMMET
    m->assise = v3(0, hc[mieux], z); m->assiseR = clampf(r, .05f, .6f);
}
/* lit contenu/<nom> ; renvoie le nombre de triangles, 0 si le fichier manque ou n'est pas lisible */
static int modeleCharger(const char *nom, Modele *m) {
    memset(m, 0, sizeof *m);
    Glb g; unsigned char *f = glbOuvrir(nom, &g);
    if (f && !g.erreur[0] && glbScene(&g) && g.peau >= 0 && glbOs(&g, m)) {
        m->peau = 1;
        glbAnims(&g, m);                                    /* les animations du modèle d'abord */
    }
    if (g.erreur[0]) {
        if (f) SDL_Log("modèle %s : %s", nom, g.erreur);
        glbFermer(&g, f); modeleLiberer(m); return 0;
    }
    m->triangles = m->trianglesLod[0] = g.triangles;
    modeleCoiffe(&g, m); modeleAssise(&g, m);
    m->mesh = glbEnvoyer(&g, m->peau);
    /* les niveaux de détail : les nœuds de MSFT_lod, du plus fin au plus simple */
    cJSON *ids = cJSON_GetObjectItem(cJSON_GetObjectItem(cJSON_GetObjectItem(glbItem(cJSON_GetObjectItem(g.doc, "nodes"), g.lodDe), "extensions"), "MSFT_lod"), "ids"), *id;
    cJSON_ArrayForEach(id, ids) if (m->nlod < LOD_MAX - 1 && cJSON_IsNumber(id)) {
        g.n = 0; g.triangles = 0;
        if (!glbNoeud(&g, id->valueint, m4id(), 0) || !g.triangles) { SDL_Log("modèle %s : niveau de détail illisible (%s)", nom, g.erreur); g.erreur[0] = 0; break; }
        m->trianglesLod[m->nlod + 1] = g.triangles;
        m->lod[m->nlod++] = glbEnvoyer(&g, m->peau);
    }
    glbFermer(&g, f);
    /* puis celles de la famille (squelettes3d/<famille>.glb), par le nom des os */
    if (m->peau && m->famille[0]) {
        char s[96]; snprintf(s, sizeof s, "squelettes3d/%.40s.glb", m->famille);
        unsigned char *fs = glbOuvrir(s, &g);
        if (fs && !g.erreur[0]) glbAnims(&g, m); else SDL_Log("squelette %s : %s", s, g.erreur);
        glbFermer(&g, fs);
    }
    return m->triangles;
}

/* ---- la pose : où sont les os à l'instant t d'une animation ---- */
typedef struct { V3 t[OS_MAX], s[OS_MAX]; float q[OS_MAX][4]; } Pose;

static void poseRepos(const Modele *m, Pose *p) {
    for (int i = 0; i < m->nos; i++) { p->t[i] = m->os[i].t; p->s[i] = m->os[i].s; memcpy(p->q[i], m->os[i].q, sizeof p->q[i]); }
}
static void qNormer(float q[4]) { float l = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]); if (l > 1e-6f) for (int k = 0; k < 4; k++) q[k] /= l; }
/* entre deux rotations : le plus court chemin, puis normé (nlerp) */
static void qMelanger(float r[4], const float a[4], const float b[4], float u) {
    float sg = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0 ? -1.f : 1.f;
    for (int k = 0; k < 4; k++) r[k] = a[k] + (b[k] * sg - a[k]) * u;
    qNormer(r);
}
static void animPose(const Modele *m, int ia, float t, Pose *p) {
    poseRepos(m, p);
    if (ia < 0 || ia >= m->nanims) return;
    const Anim *a = &m->anims[ia];
    if (a->duree > 0) t = a->boucle ? fmodf(fmaxf(t, 0), a->duree) : clampf(t, 0, a->duree);
    for (int c = 0; c < a->ncanaux; c++) {
        const Canal *cn = &a->canaux[c]; int k = cn->chemin == 1 ? 4 : 3, i = 0;
        while (i + 1 < cn->n && cn->temps[i + 1] <= t) i++;
        int j = i + 1 < cn->n ? i + 1 : i;
        float u = j > i && cn->temps[j] > cn->temps[i] && !cn->marche ? clampf((t - cn->temps[i]) / (cn->temps[j] - cn->temps[i]), 0, 1) : 0;
        const float *va = cn->val + i * k, *vb = cn->val + j * k;
        if (cn->chemin == 1) qMelanger(p->q[cn->os], va, vb, u);
        else {
            V3 v = v3(lerpf(va[0], vb[0], u), lerpf(va[1], vb[1], u), lerpf(va[2], vb[2], u));
            if (cn->chemin == 0) p->t[cn->os] = v; else p->s[cn->os] = v;
        }
    }
}
static void poseMelanger(const Modele *m, Pose *r, const Pose *a, const Pose *b, float u) {
    for (int i = 0; i < m->nos; i++) { r->t[i] = vlerp(a->t[i], b->t[i], u); r->s[i] = vlerp(a->s[i], b->s[i], u); qMelanger(r->q[i], a->q[i], b->q[i], u); }
}
/* les matrices des os pour le shader : (place de l'os) × (inverse de la pose de repos), 3 lignes de 4 par os */
static void poseMatrices(const Modele *m, const Pose *p, float *lignes, M4 *globales) {
    M4 g[OS_MAX];
    for (int i = 0; i < m->nos; i++) {
        M4 l = trsMatrice(p->t[i], p->q[i], p->s[i]);
        g[i] = m->os[i].parent >= 0 ? m4mul(g[m->os[i].parent], l) : l;
        M4 k = m4mul(g[i], m->os[i].inv);
        for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) lignes[i * 12 + r * 4 + c] = k.m[c * 4 + r];
        if (globales) globales[i] = g[i];
    }
}

/* ---- jouer les animations d'un modèle, avec un fondu quand on change ---- */
typedef struct { int anim, avant; float t, tAvant, fondu; } Lecteur;
#define FONDU 0.2f
static Lecteur lecteurNeuf(void) { Lecteur l = {-1, -1, 0, 0, FONDU}; return l; }
/* passe à l'animation nom (sans rien faire si c'est déjà elle) ; sinon « attente » */
static void lecteurJouer(Lecteur *l, const Modele *m, const char *nom) {
    int a = modeleAnimIdx(m, nom);
    if (a < 0) a = modeleAnimIdx(m, "attente");
    if (a == l->anim) return;
    l->avant = l->anim; l->tAvant = l->t; l->anim = a; l->t = 0; l->fondu = l->avant >= 0 ? 0 : FONDU;
}
/* rejoue l'animation depuis le début, même si c'est déjà elle */
static void lecteurRelancer(Lecteur *l, const Modele *m, const char *nom) { l->anim = -2; lecteurJouer(l, m, nom); l->fondu = FONDU; }
static void lecteurAvancer(Lecteur *l, float dt) { l->t += dt; l->tAvant += dt; if (l->fondu < FONDU) l->fondu += dt; }
/* l'animation en cours est-elle finie (pour celles qui ne bouclent pas) ? */
static int lecteurFini(const Lecteur *l, const Modele *m) {
    return l->anim < 0 || l->anim >= m->nanims || (!m->anims[l->anim].boucle && l->t >= m->anims[l->anim].duree);
}
static const char *lecteurNom(const Lecteur *l, const Modele *m) { return l->anim >= 0 && l->anim < m->nanims ? m->anims[l->anim].nom : ""; }

/* le niveau de détail selon la distance à la caméra (en mètres) : au maximum, toujours 0 (le modèle entier) ; sinon LOD 1 sur la carte, LOD 2
   au-delà de 14 m (de 9 m en léger). LOD_BASE : celui d'avant, pour compter à part ce que le maximum ajoute (STATS.detail). */
static int LOD_BASE;
static int lodPourDistance(float d) { int b = d > (PERSO_DETAIL == PD_LEGER ? 9 : 14) ? 2 : 1; if (PERSO_DETAIL < PD_MAX) return b; LOD_BASE = b; return 0; }
static M4 MODELE_TETE;      /* où est la tête du dernier modèle dessiné (sa pose x l'inverse du repos) : ses accessoires la suivent (variantes.h) */
static M4 MODELE_DOS;       /* pareil pour l'os du corps : la selle et le héros assis dessus (transports.h) */
/* niveau : 0 (combat, gros plan), 1 (carte), 2 (loin) ; s'il n'existe pas, le plus proche qui existe */
static void dessinerModele(const Modele *m, M4 monde, const Lecteur *l, int niveau, float r, float g, float b, float alpha) {
    if (niveau > m->nlod) niveau = m->nlod;
    const Mesh *me = niveau > 0 ? &m->lod[niveau - 1] : &m->mesh;
    if (!niveau && LOD_BASE && m->nlod) { int k = LOD_BASE < m->nlod ? LOD_BASE : m->nlod, plus = (me->n - m->lod[k - 1].n) / 3; STATS.detail += plus; STATS.triangles -= plus; }
    LOD_BASE = 0;
    MODELE_TETE = MODELE_DOS = m4id();
    if (!m->peau) { dessiner(me, monde, r, g, b, alpha); return; }
    Pose p; float lignes[OS_MAX * 12];
    animPose(m, l ? l->anim : -1, l ? l->t : 0, &p);
    if (l && l->fondu < FONDU && l->avant >= 0) { Pose q, mel; animPose(m, l->avant, l->tAvant, &q); poseMelanger(m, &mel, &q, &p, l->fondu / FONDU); p = mel; }
    poseMatrices(m, &p, lignes, NULL);
    if (m->coiffeOs >= 0) for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) MODELE_TETE.m[c * 4 + r] = lignes[m->coiffeOs * 12 + r * 4 + c];
    if (m->assiseOs >= 0) for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) MODELE_DOS.m[c * 4 + r] = lignes[m->assiseOs * 12 + r * 4 + c];
    dessinerOs(me, monde, lignes, m->nos, r, g, b, alpha);
}
