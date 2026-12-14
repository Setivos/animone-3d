/* textures.h — les textures des modèles (demande de steve, 2026-12-14) : contenu/textures/<nom>.png (page d'admin du NAS →
   Modèles 3D → Textures : importer une image, en créer, la peindre) et les images des .glb (Blender : baseColorTexture).
   Toutes sont rangées dans un seul atlas de 2048 x 2048 (16 x 16 cases de 128 px), lu par FS3D (rendu.h) : chaque sommet
   porte u, v (en répétitions : la texture se répète) et sa case. Une image plus grande est réduite (moyenne), une plus petite
   agrandie (au plus proche : les textures en pixel art restent nettes). Un pixel transparent (alpha < 0,5) n'est pas dessiné. */
#pragma once
#define TEX_CASES 256
#define TEX_PX 128
typedef struct { char cle[128]; int tuile; } TexCle;     /* tuile : la case, −1 : illisible */
static TexCle TEXC[TEX_CASES * 2]; static int TEXN, TEX_LIBRE;

static int texRanger(const char *cle, const unsigned char *png, size_t n) {
    if (!P3) return -1;                                   /* pas encore d'OpenGL (export, outils) */
    if (TEXN >= TEX_CASES * 2) return -1;
    TexCle *t = &TEXC[TEXN++]; snprintf(t->cle, sizeof t->cle, "%s", cle); t->tuile = -1;
    if (!png) return -1;
    int l, h, c; unsigned char *px = stbi_load_from_memory(png, (int)n, &l, &h, &c, 4);
    if (!px) { SDL_Log("texture %s : %s", cle, stbi_failure_reason()); return -1; }
    if (TEX_LIBRE >= TEX_CASES) { SDL_Log("texture %s : l'atlas est plein (%d textures)", cle, TEX_CASES); stbi_image_free(px); return -1; }
    if (!TEX_ATLAS) {
        glGenTextures(1, &TEX_ATLAS); glBindTexture(GL_TEXTURE_2D, TEX_ATLAS);
        unsigned char *vide = (unsigned char *)calloc(16 * TEX_PX * 16 * TEX_PX, 4);
        for (size_t i = 0; i < (size_t)16 * TEX_PX * 16 * TEX_PX; i++) memset(vide + i * 4, 255, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 16 * TEX_PX, 16 * TEX_PX, 0, GL_RGBA, GL_UNSIGNED_BYTE, vide); free(vide);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    unsigned char *q = (unsigned char *)malloc(TEX_PX * TEX_PX * 4);
    for (int y = 0; y < TEX_PX; y++) for (int x = 0; x < TEX_PX; x++) {
        int x0 = x * l / TEX_PX, x1 = (x + 1) * l / TEX_PX, y0 = y * h / TEX_PX, y1 = (y + 1) * h / TEX_PX;
        if (x1 <= x0) x1 = x0 + 1; if (y1 <= y0) y1 = y0 + 1;
        unsigned s[4] = {0, 0, 0, 0}, k = 0;
        for (int yy = y0; yy < y1 && yy < h; yy++) for (int xx = x0; xx < x1 && xx < l; xx++, k++)
            for (int c4 = 0; c4 < 4; c4++) s[c4] += px[((size_t)yy * l + xx) * 4 + c4];
        for (int c4 = 0; c4 < 4; c4++) q[(y * TEX_PX + x) * 4 + c4] = (unsigned char)(k ? s[c4] / k : 255);
    }
    stbi_image_free(px);
    int tu = TEX_LIBRE++;
    glBindTexture(GL_TEXTURE_2D, TEX_ATLAS);
    glTexSubImage2D(GL_TEXTURE_2D, 0, (tu % 16) * TEX_PX, (tu / 16) * TEX_PX, TEX_PX, TEX_PX, GL_RGBA, GL_UNSIGNED_BYTE, q);
    free(q);
    return t->tuile = tu;
}
/* une image (PNG ou JPEG) déjà en mémoire, sous une clé (« animones3d/x.glb#0 ») */
static int texTuilePNG(const char *cle, const unsigned char *png, size_t n) {
    for (int i = 0; i < TEXN; i++) if (!strcmp(TEXC[i].cle, cle)) return TEXC[i].tuile;
    return texRanger(cle, png, n);
}
/* « bois » → contenu/textures/bois.png (la copie du NAS d'abord) ; un chemin (« textures/x.png ») tel quel */
static int texTuile(const char *nom) {
    if (!nom || !nom[0]) return -1;
    char ch[128];
    if (strchr(nom, '/') || strchr(nom, '.')) snprintf(ch, sizeof ch, "%s", nom); else snprintf(ch, sizeof ch, "textures/%s.png", nom);
    for (int i = 0; i < TEXN; i++) if (!strcmp(TEXC[i].cle, ch)) return TEXC[i].tuile;
    if (!P3) return -1;
    size_t n = 0; unsigned char *f = (unsigned char *)lireContenu(ch, &n);
    if (!f) SDL_Log("texture %s : fichier absent", ch);
    int t = texRanger(ch, f, n); free(f);
    return t;
}
/* la texture d'une forme (« texture », « rep » : répétitions par mètre) → CTEX, CREP ; texFin() les remet */
static void texForme(cJSON *f) {
    const char *t = cJSON_GetStringValue(cJSON_GetObjectItem(f, "texture"));
    CTEX = t && t[0] ? (float)texTuile(t) : -1;
    cJSON *r = cJSON_GetObjectItem(f, "rep"); CREP = cJSON_IsNumber(r) && r->valuedouble > 0 ? (float)r->valuedouble : 1;
}
static void texFin(void) { CTEX = -1; CREP = 1; }
