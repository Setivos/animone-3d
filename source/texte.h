/* texte.h — le dessin 2D par-dessus la 3D : rectangles arrondis, texte (police Fredoka, stb_truetype) */
#pragma once
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#define ATLAS 1024
#define TAILLE_POLICE 48.f
static GLuint TEX_ATLAS;
static stbtt_bakedchar GLYPHES[256];            /* les caractères 32 à 255 (Latin-1 : é, è, à, ç…) */
static stbtt_bakedchar GLYPHE_OE[2];            /* œ et Œ */
static float *LOT; static int LOT_N, LOT_CAP;   /* les sommets 2D en attente : x, y, u, v, r, g, b, a */
static float ECH = 1;                           /* échelle de l'interface (1 = 720 pixels de haut) */

static void texteInit(void) {
    size_t n; unsigned char *ttf = (unsigned char *)lireContenu("police/Fredoka-Medium.ttf", &n);
    unsigned char *pix = (unsigned char *)calloc(ATLAS, ATLAS);
    if (ttf) {
        stbtt_BakeFontBitmap(ttf, 0, TAILLE_POLICE, pix, ATLAS, ATLAS - 64, 32, 224, GLYPHES + 32);
        stbtt_BakeFontBitmap(ttf, 0, TAILLE_POLICE, pix + ATLAS * (ATLAS - 60), ATLAS, 60, 0x152, 2, GLYPHE_OE);   /* Œ œ */
        for (int i = 0; i < 2; i++) { GLYPHE_OE[i].y0 += ATLAS - 60; GLYPHE_OE[i].y1 += ATLAS - 60; }
        free(ttf);
    } else SDL_Log("police introuvable : %spolice/Fredoka-Medium.ttf", CONTENU);
    for (int y = ATLAS - 4; y < ATLAS; y++) for (int x = ATLAS - 4; x < ATLAS; x++) pix[y * ATLAS + x] = 255;   /* un coin blanc pour les aplats */
    unsigned char *rgba = (unsigned char *)malloc(ATLAS * ATLAS * 4);
    for (int i = 0; i < ATLAS * ATLAS; i++) { rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = pix[i]; }
    glGenTextures(1, &TEX_ATLAS); glBindTexture(GL_TEXTURE_2D, TEX_ATLAS);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ATLAS, ATLAS, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    free(pix); free(rgba);
}

typedef struct { float r, g, b, a; } Coul;
/* les textes des pages suivent le thème de l'interface (theme.json, themeCharger d'ecran2d.h) : l'encre et sa version douce */
static unsigned UI_ENCRE = 0x5b3a29, UI_DOUCE = 0x8a6a52;
static Coul C4(unsigned hex, float a) {
    if (hex == 0x2f4030 || hex == 0x2b2236) hex = UI_ENCRE; else if (hex == 0x6c7f5f || hex == 0x6d6077) hex = UI_DOUCE;
    Coul c = {((hex >> 16) & 255) / 255.f, ((hex >> 8) & 255) / 255.f, (hex & 255) / 255.f, a}; return c; }
static void lotPoint(float x, float y, float u, float v, Coul c) {
    if (LOT_N + 1 > LOT_CAP) { LOT_CAP = LOT_CAP ? LOT_CAP * 2 : 4096; LOT = (float *)realloc(LOT, sizeof(float) * 8 * LOT_CAP); }
    float *d = LOT + LOT_N * 8; LOT_N++;
    d[0] = x; d[1] = y; d[2] = u; d[3] = v; d[4] = c.r; d[5] = c.g; d[6] = c.b; d[7] = c.a;
}
static void lotTri(float x0, float y0, float x1, float y1, float x2, float y2, Coul c) {
    float u = (ATLAS - 2) / (float)ATLAS;
    lotPoint(x0, y0, u, u, c); lotPoint(x1, y1, u, u, c); lotPoint(x2, y2, u, u, c);
}
static void rect(float x, float y, float w, float h, Coul c) { lotTri(x, y, x + w, y, x + w, y + h, c); lotTri(x, y, x + w, y + h, x, y + h, c); }
/* rectangle aux coins arrondis */
static void rectR(float x, float y, float w, float h, float r, Coul c) {
    if (r * 2 > h) r = h / 2;
    if (r * 2 > w) r = w / 2;
    rect(x + r, y, w - 2 * r, h, c); rect(x, y + r, r, h - 2 * r, c); rect(x + w - r, y + r, r, h - 2 * r, c);
    float cx[4] = {x + r, x + w - r, x + w - r, x + r}, cy[4] = {y + r, y + r, y + h - r, y + h - r};
    for (int k = 0; k < 4; k++) for (int i = 0; i < 6; i++) {
        float a0 = PI + k * PI / 2 + i * PI / 12, a1 = a0 + PI / 12;
        lotTri(cx[k], cy[k], cx[k] + cosf(a0) * r, cy[k] + sinf(a0) * r, cx[k] + cosf(a1) * r, cy[k] + sinf(a1) * r, c);
    }
}
static void disque(float x, float y, float r, Coul c) {
    for (int i = 0; i < 24; i++) { float a0 = 2 * PI * i / 24, a1 = 2 * PI * (i + 1) / 24;
        lotTri(x, y, x + cosf(a0) * r, y + sinf(a0) * r, x + cosf(a1) * r, y + sinf(a1) * r, c); }
}
/* un panneau de l'interface : fond crème, bord brun, petite ombre (comme Animone) */
static void panneau(float x, float y, float w, float h) {
    float r = 14 * ECH;
    rectR(x, y + 4 * ECH, w, h, r, C4(0x000000, 0.25f));
    rectR(x, y, w, h, r, C4(0xb98448, 1));
    rectR(x + 3 * ECH, y + 3 * ECH, w - 6 * ECH, h - 6 * ECH, r - 3 * ECH, C4(0xfffaf0, 0.98f));
    if (h > 80 * ECH) {                              /* un point de couture, comme les menus (ecran2d.h) */
        float m = 9 * ECH, p = 19 * ECH, l = 11 * ECH, e = 1.6f * ECH; Coul k = C4(0xe3cba6, 1);
        for (float a = x + r + 4 * ECH; a + l < x + w - r; a += p) { rect(a, y + m, l, e, k); rect(a, y + h - m - e, l, e, k); }
        for (float a = y + r + 4 * ECH; a + l < y + h - r; a += p) { rect(x + m, a, e, l, k); rect(x + w - m - e, a, e, l, k); }
    }
}

/* un bouton des écrans du monde et du combat : bombé, bord brun ; choisi : bord orange et halo */
static void boutonR(float x, float y, float w, float h, float r, unsigned fond, int sel) {
    float b = 2.5f * ECH;
    if (sel) rectR(x - 3 * b, y - 3 * b, w + 6 * b, h + 6 * b, r + 3 * b, C4(0xf2845c, .4f));
    rectR(x - b, y - b, w + 2 * b, h + 2 * b + 4 * ECH, r + b, sel ? C4(0xc4583a, 1) : C4(UI_ENCRE, 1));
    rectR(x, y + 3 * ECH, w, h, r, C4(0x000000, .2f)); rectR(x, y, w, h, r, C4(fond, 1));
    rectR(x + r * .6f, y + 4 * ECH, w - r * 1.2f, h * .34f, h * .17f, C4(0xffffff, .28f));
}

/* UTF-8 → un caractère */
static int utf8(const char **s) {
    const unsigned char *p = (const unsigned char *)*s; int c = *p;
    if (c < 0x80) { *s += 1; return c; }
    if ((c & 0xe0) == 0xc0 && p[1]) { *s += 2; return ((c & 0x1f) << 6) | (p[1] & 0x3f); }
    if ((c & 0xf0) == 0xe0 && p[1] && p[2]) { *s += 3; return ((c & 0x0f) << 12) | ((p[1] & 0x3f) << 6) | (p[2] & 0x3f); }
    *s += 1; return '?';
}
static stbtt_bakedchar *glyphe(int c) {
    if (c == 0x2019) c = '\'';
    if (c == 0x152 || c == 0x153) return &GLYPHE_OE[c - 0x152];
    if (c == 0x2026) c = '.';
    if (c < 32 || c > 255) c = '?';
    return &GLYPHES[c];
}
static float largeurTexte(const char *s, float taille) {
    float k = taille / TAILLE_POLICE, w = 0;
    while (*s) { int c = utf8(&s); if (c == '\n') break; w += glyphe(c)->xadvance * k; }
    return w;
}
/* écrit du texte ; (x, y) = coin haut gauche ; renvoie la largeur */
static float texte(const char *s, float x, float y, float taille, Coul c) {
    float k = taille / TAILLE_POLICE, x0 = x; y += taille * 0.78f;
    while (*s) {
        int ch = utf8(&s);
        stbtt_bakedchar *g = glyphe(ch);
        float gx = x + g->xoff * k, gy = y + g->yoff * k, gw = (g->x1 - g->x0) * k, gh = (g->y1 - g->y0) * k;
        float u0 = g->x0 / (float)ATLAS, v0 = g->y0 / (float)ATLAS, u1 = g->x1 / (float)ATLAS, v1 = g->y1 / (float)ATLAS;
        if (gw > 0) {
            lotPoint(gx, gy, u0, v0, c); lotPoint(gx + gw, gy, u1, v0, c); lotPoint(gx + gw, gy + gh, u1, v1, c);
            lotPoint(gx, gy, u0, v0, c); lotPoint(gx + gw, gy + gh, u1, v1, c); lotPoint(gx, gy + gh, u0, v1, c);
        }
        x += g->xadvance * k;
    }
    return x - x0;
}
static void texteC(const char *s, float cx, float y, float taille, Coul c) { texte(s, cx - largeurTexte(s, taille) / 2, y, taille, c); }
/* texte coupé en lignes de largeur max ; renvoie le nombre de lignes */
static int texteBloc(const char *s, float x, float y, float largeur, float taille, Coul c) {
    char ligne[512]; int n = 0, lignes = 0; const char *mot = s;
    ligne[0] = 0;
    while (*mot) {
        const char *fin = mot; while (*fin && *fin != ' ') fin++;
        char essai[512]; snprintf(essai, sizeof essai, "%s%s%.*s", ligne, n ? " " : "", (int)(fin - mot), mot);
        if (n && largeurTexte(essai, taille) > largeur) {
            texte(ligne, x, y + lignes * taille * 1.3f, taille, c); lignes++;
            snprintf(ligne, sizeof ligne, "%.*s", (int)(fin - mot), mot);
        } else snprintf(ligne, sizeof ligne, "%s", essai);
        n = 1; mot = *fin ? fin + 1 : fin;
    }
    if (ligne[0]) { texte(ligne, x, y + lignes * taille * 1.3f, taille, c); lignes++; }
    return lignes;
}

static int UI_GRAND;      /* au doigt (téléphone) : l'interface est plus grande (comme un écran de 576 de haut au lieu de 720) */
static void debut2D(void) {
    float h = UI_GRAND ? 576.f : 720.f, l = UI_GRAND ? 1024.f : 1280.f;
    LOT_N = 0; ECH = ECR_H / h; if (ECR_L / l < ECH) ECH = ECR_L / l; if (ECH < 0.5f) ECH = 0.5f;
}
static void fin2D(void) {
    if (!LOT_N) return;
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(P2);
    M4 p = m4ortho(0, ECR_L, ECR_H, 0, -1, 1); glUniformMatrix4fv(U2proj, 1, GL_FALSE, p.m);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, TEX_ATLAS);
    static GLuint vbo; if (!vbo) glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 8 * LOT_N, LOT, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 32, (void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 32, (void *)8);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 32, (void *)16);
    glDrawArrays(GL_TRIANGLES, 0, LOT_N); STATS.appels++; STATS.triangles += LOT_N / 3;
    glDisable(GL_BLEND); LOT_N = 0;
}
/* une image (une texture entière) dans l'interface : le lot en cours est dessiné d'abord, pour garder l'ordre */
static void image2D(GLuint tex, float x, float y, float w, float h, float a) {
    if (!tex) return;
    fin2D();
    Coul c = {1, 1, 1, a};
    lotPoint(x, y, 0, 0, c); lotPoint(x + w, y, 1, 0, c); lotPoint(x + w, y + h, 1, 1, c);
    lotPoint(x, y, 0, 0, c); lotPoint(x + w, y + h, 1, 1, c); lotPoint(x, y + h, 0, 1, c);
    GLuint garde = TEX_ATLAS; TEX_ATLAS = tex; fin2D(); TEX_ATLAS = garde;
}
/* le ciel : un dégradé dessiné avant la 3D */
static void ciel(V3 haut, V3 bas) {
    LOT_N = 0;
    Coul h = {haut.x, haut.y, haut.z, 1}, b = {bas.x, bas.y, bas.z, 1};
    float u = (ATLAS - 2) / (float)ATLAS;
    lotPoint(0, 0, u, u, h); lotPoint(ECR_L, 0, u, u, h); lotPoint(ECR_L, ECR_H, u, u, b);
    lotPoint(0, 0, u, u, h); lotPoint(ECR_L, ECR_H, u, u, b); lotPoint(0, ECR_H, u, u, b);
    fin2D();
}
