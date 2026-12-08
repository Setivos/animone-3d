/* modele.h — lire les modèles glTF 2.0 binaires (.glb) : maillages, couleurs, matériaux, nœuds.
   Le modèle est mis à plat dans le format de rendu.h (triangles : position, normale, couleur + « lumineux »).
   Pas encore lus : textures, squelettes, animations, niveaux de détail (prochaines étapes du lot 1).
   Voir tools/gen_animone3d.py pour ce qu'un .glb doit contenir. */
#pragma once
#include "cJSON.h"

typedef struct {
    cJSON *doc;
    const unsigned char *bin; size_t nbin;
    int triangles;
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

/* un « accesseur » : n éléments de k composantes (k = 1 à 4), lus en flottants ; renvoie le nombre d'éléments */
typedef struct { const unsigned char *p; int n, k, type, norm, pas; } Acces;
static int glbAcces(Glb *g, int idx, Acces *a) {
    memset(a, 0, sizeof *a);
    cJSON *acc = glbItem(cJSON_GetObjectItem(g->doc, "accessors"), idx);
    if (!acc) return glbErreur(g, "accesseur absent");
    const char *t = cJSON_GetStringValue(cJSON_GetObjectItem(acc, "type"));
    a->k = !t ? 0 : !strcmp(t, "SCALAR") ? 1 : !strcmp(t, "VEC2") ? 2 : !strcmp(t, "VEC3") ? 3 : !strcmp(t, "VEC4") ? 4 : 0;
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

/* la matrice locale d'un nœud : « matrix », sinon translation * rotation * scale */
static M4 glbLocale(cJSON *n) {
    cJSON *mat = cJSON_GetObjectItem(n, "matrix");
    if (cJSON_GetArraySize(mat) == 16) { M4 r; for (int i = 0; i < 16; i++) r.m[i] = glbNombre(mat, i, 0); return r; }
    cJSON *t = cJSON_GetObjectItem(n, "translation"), *q = cJSON_GetObjectItem(n, "rotation"), *s = cJSON_GetObjectItem(n, "scale");
    M4 r = m4trans(v3(glbNombre(t, 0, 0), glbNombre(t, 1, 0), glbNombre(t, 2, 0)));
    r = m4mul(r, m4quat(glbNombre(q, 0, 0), glbNombre(q, 1, 0), glbNombre(q, 2, 0), glbNombre(q, 3, 1)));
    return m4mul(r, m4echelle(v3(glbNombre(s, 0, 1), glbNombre(s, 1, 1), glbNombre(s, 2, 1))));
}

/* une primitive (des triangles) vers le constructeur, transformée par m */
static int glbPrimitive(Glb *g, cJSON *prim, M4 m, Constr *c) {
    int mode = glbEntier(prim, "mode", 4);
    if (mode != 4) return 1;                                   /* lignes, points : ignorés */
    cJSON *attr = cJSON_GetObjectItem(prim, "attributes");
    Acces pos, nrm, col, ind;
    if (!glbAcces(g, glbEntier(attr, "POSITION", -1), &pos) || pos.k != 3) return glbErreur(g, "primitive sans POSITION");
    int aNrm = cJSON_GetObjectItem(attr, "NORMAL") && glbAcces(g, glbEntier(attr, "NORMAL", -1), &nrm) && nrm.k == 3 && nrm.n == pos.n;
    int aCol = cJSON_GetObjectItem(attr, "COLOR_0") && glbAcces(g, glbEntier(attr, "COLOR_0", -1), &col) && col.k >= 3 && col.n == pos.n;
    int aInd = cJSON_GetObjectItem(prim, "indices") && glbAcces(g, glbEntier(prim, "indices", -1), &ind) && ind.k == 1;
    if (g->erreur[0]) return 0;
    /* le matériau : couleur de base (multipliée par COLOR_0) ; émissif = lumineux */
    cJSON *mat = glbItem(cJSON_GetObjectItem(g->doc, "materials"), glbEntier(prim, "material", -1));
    cJSON *bcf = cJSON_GetObjectItem(cJSON_GetObjectItem(mat, "pbrMetallicRoughness"), "baseColorFactor");
    V3 base = v3(glbNombre(bcf, 0, 1), glbNombre(bcf, 1, 1), glbNombre(bcf, 2, 1));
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
            cPoint(c, p[k], n, v3(versSRGB(lin.x), versSRGB(lin.y), versSRGB(lin.z)), lum);
        }
    }
    g->triangles += nt;
    return 1;
}
static int glbNoeud(Glb *g, int idx, M4 parent, Constr *c, int profondeur) {
    cJSON *n = glbItem(cJSON_GetObjectItem(g->doc, "nodes"), idx);
    if (!n || profondeur > 32) return glbErreur(g, "nœud absent ou arbre trop profond");
    M4 m = m4mul(parent, glbLocale(n));
    cJSON *mesh = glbItem(cJSON_GetObjectItem(g->doc, "meshes"), glbEntier(n, "mesh", -1)), *p;
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(mesh, "primitives")) if (!glbPrimitive(g, p, m, c)) return 0;
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(n, "children")) if (!cJSON_IsNumber(p) || !glbNoeud(g, p->valueint, m, c, profondeur + 1)) return 0;
    return 1;
}

/* lit contenu/<nom> (.glb) dans c ; renvoie le nombre de triangles, 0 si le fichier manque ou n'est pas lisible */
static int glbLireModele(const char *nom, Constr *c) {
    size_t n = 0; unsigned char *f = (unsigned char *)lireContenu(nom, &n);
    if (!f) return 0;
    Glb g; memset(&g, 0, sizeof g);
    Uint32 h[5] = {0};
    if (n >= 20) memcpy(h, f, 20);
    if (h[0] != 0x46546C67 || h[1] != 2) glbErreur(&g, "ce n'est pas un glTF 2.0 binaire");
    else if (h[2] > n || h[4] != 0x4E4F534A || 20 + (size_t)h[3] > n) glbErreur(&g, "en-tête ou bloc JSON abîmé");
    else {
        g.doc = cJSON_ParseWithLength((const char *)f + 20, h[3]);
        size_t b = 20 + (size_t)h[3];
        if (b + 8 <= n) {
            Uint32 bh[2]; memcpy(bh, f + b, 8);
            if (bh[1] == 0x004E4942 && b + 8 + bh[0] <= n) { g.bin = f + b + 8; g.nbin = bh[0]; }
        }
        if (!g.doc) glbErreur(&g, "JSON invalide");
    }
    Constr tmp = {0};
    if (!g.erreur[0]) {
        cJSON *scenes = cJSON_GetObjectItem(g.doc, "scenes"), *r;
        cJSON *scene = glbItem(scenes, glbEntier(g.doc, "scene", 0));
        if (scene) { cJSON_ArrayForEach(r, cJSON_GetObjectItem(scene, "nodes")) if (!cJSON_IsNumber(r) || !glbNoeud(&g, r->valueint, m4id(), &tmp, 0)) break; }
        else {   /* pas de scène : le premier maillage */
            cJSON *m = glbItem(cJSON_GetObjectItem(g.doc, "meshes"), 0), *p;
            cJSON_ArrayForEach(p, cJSON_GetObjectItem(m, "primitives")) if (!glbPrimitive(&g, p, m4id(), &tmp)) break;
        }
        if (!g.erreur[0] && !g.triangles) glbErreur(&g, "aucun triangle");
    }
    cJSON_Delete(g.doc); free(f);
    if (g.erreur[0]) { SDL_Log("modèle %s : %s", nom, g.erreur); free(tmp.v); return 0; }
    /* tout est bon : on ajoute au constructeur */
    for (int i = 0; i < tmp.n; i++) {
        float *d = tmp.v + i * 10;
        cPoint(c, v3(d[0], d[1], d[2]), v3(d[3], d[4], d[5]), v3(d[6], d[7], d[8]), d[9]);
    }
    free(tmp.v);
    return g.triangles;
}
