/* textures.h — les textures des modèles (demande de steve, 2026-12-14) : contenu/textures/<nom>.png (page d'admin du NAS →
   Modèles 3D → Textures : importer une image, en créer, la peindre) et les images des .glb (Blender : baseColorTexture).
   Toutes sont rangées dans un seul atlas de 2048 x 2048 (16 x 16 cases de 128 px), lu par FS3D (rendu.h) : chaque sommet
   porte u, v (en répétitions : la texture se répète) et sa case. Une image plus grande est réduite (moyenne), une plus petite
   agrandie (au plus proche : les textures en pixel art restent nettes). Un pixel transparent (alpha < 0,5) n'est pas dessiné.
   Une image d'au moins 256 x 256 (l'image peinte d'un modèle, une grande image de .glb) prend une grande case de 256 x 256
   (4 cases, prises depuis la fin de l'atlas ; son numéro : 256 + la grande case) ; s'il n'y en a plus, une case de 128. */
#pragma once
#define TEX_CASES 256
#define TEX_PX 128
typedef struct { char cle[128]; int tuile; } TexCle;     /* tuile : la case, −1 : illisible */
static TexCle TEXC[TEX_CASES * 2]; static int TEXN; static unsigned char TEX_PRISE[TEX_CASES];
/* une case libre (la première), ou une grande case libre (la dernière) : −1 si l'atlas est plein */
static int texCaseLibre(void) { for (int i = 0; i < TEX_CASES; i++) if (!TEX_PRISE[i]) return i; return -1; }
static int texGrandeLibre(void) {
    for (int g = 63; g >= 0; g--) { int c0 = (g / 8) * 32 + (g % 8) * 2;
        if (!TEX_PRISE[c0] && !TEX_PRISE[c0 + 1] && !TEX_PRISE[c0 + 16] && !TEX_PRISE[c0 + 17]) return g; }
    return -1;
}

/* une image l x h (RGBA) à la taille N x N : réduite (moyenne) ou agrandie (au plus proche) ; à libérer */
static unsigned char *texReduire(const unsigned char *px, int l, int h, int N) {
    unsigned char *q = (unsigned char *)malloc((size_t)N * N * 4);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        int x0 = x * l / N, x1 = (x + 1) * l / N, y0 = y * h / N, y1 = (y + 1) * h / N;
        if (x1 <= x0) x1 = x0 + 1; if (y1 <= y0) y1 = y0 + 1;
        unsigned s[4] = {0, 0, 0, 0}, k = 0;
        for (int yy = y0; yy < y1 && yy < h; yy++) for (int xx = x0; xx < x1 && xx < l; xx++, k++)
            for (int c4 = 0; c4 < 4; c4++) s[c4] += px[((size_t)yy * l + xx) * 4 + c4];
        for (int c4 = 0; c4 < 4; c4++) q[(y * N + x) * 4 + c4] = (unsigned char)(k ? s[c4] / k : 255);
    }
    return q;
}
static int texRanger(const char *cle, const unsigned char *png, size_t n) {
    if (!P3) return -1;                                   /* pas encore d'OpenGL (export, outils) */
    if (TEXN >= TEX_CASES * 2) return -1;
    TexCle *t = &TEXC[TEXN++]; snprintf(t->cle, sizeof t->cle, "%s", cle); t->tuile = -1;
    if (!png) return -1;
    int l, h, c; unsigned char *px = stbi_load_from_memory(png, (int)n, &l, &h, &c, 4);
    if (!px) { SDL_Log("texture %s : %s", cle, stbi_failure_reason()); return -1; }
    int grande = l >= 256 && h >= 256 ? texGrandeLibre() : -1, tu = grande >= 0 ? -1 : texCaseLibre();
    if (grande < 0 && tu < 0) { SDL_Log("texture %s : l'atlas est plein (%d textures)", cle, TEX_CASES); stbi_image_free(px); return -1; }
    if (!TEX_MODELES) {
        glGenTextures(1, &TEX_MODELES); glBindTexture(GL_TEXTURE_2D, TEX_MODELES);
        unsigned char *vide = (unsigned char *)calloc(16 * TEX_PX * 16 * TEX_PX, 4);
        for (size_t i = 0; i < (size_t)16 * TEX_PX * 16 * TEX_PX; i++) memset(vide + i * 4, 255, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 16 * TEX_PX, 16 * TEX_PX, 0, GL_RGBA, GL_UNSIGNED_BYTE, vide); free(vide);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);   /* lissé : le shader ne lit qu'entre les centres des pixels de la case (rendu.h), rien ne déborde de la case voisine */
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    int N = grande >= 0 ? 2 * TEX_PX : TEX_PX;
    unsigned char *q = texReduire(px, l, h, N);
    stbi_image_free(px);
    glBindTexture(GL_TEXTURE_2D, TEX_MODELES);
    if (grande >= 0) {
        int c0 = (grande / 8) * 32 + (grande % 8) * 2; TEX_PRISE[c0] = TEX_PRISE[c0 + 1] = TEX_PRISE[c0 + 16] = TEX_PRISE[c0 + 17] = 1;
        glTexSubImage2D(GL_TEXTURE_2D, 0, (grande % 8) * N, (grande / 8) * N, N, N, GL_RGBA, GL_UNSIGNED_BYTE, q);
        free(q);
        return t->tuile = 256 + grande;
    }
    TEX_PRISE[tu] = 1;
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
    /* peinte (« peinture » : l'image du modèle, « ilots » : la place de chaque face dans l'image ; rendu.h, cTriUV) */
    const char *p = cJSON_GetStringValue(cJSON_GetObjectItem(f, "peinture")); cJSON *il = cJSON_GetObjectItem(f, "ilots");
    CPEINT = -1; memset(CPR, 0, sizeof CPR); CIL = 0;
    if (p && p[0] && cJSON_IsArray(il)) {
        int k = 0; cJSON *e;
        cJSON_ArrayForEach(e, il) { if (k >= 8) break;
            if (cJSON_GetArraySize(e) == 4) for (int j = 0; j < 4; j++) CPR[k][j] = (float)cJSON_GetArrayItem(e, j)->valuedouble;
            k++; }
        CPEINT = (float)texTuile(p);
        const char *c = cJSON_GetStringValue(cJSON_GetObjectItem(f, "couleur"));
        CPBLANC = !c || c[0] == '#';                /* une couleur du joueur (« teinte »…) teinte l'image ; une couleur fixe est dans l'image */
    }
}
static void texFin(void) { CTEX = -1; CREP = 1; CPEINT = -1; }
