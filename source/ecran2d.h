/* ecran2d.h — les écrans plein écran d'Animone 2D dans la version 3D (le Duel d'Animones, la Route des Cartes, le tournoi
   scellé, la ligue et le draft des cartes) : les mêmes fonctions de dessin et d'interface qu'Animone 2D (gfx.h, ui.h :
   fillRRect, text, panel, button, enTete, pastille, dlgStart, dlgChoix, listeOuvrir, saisieStart, toast…), pour que ces
   écrans soient recopiés tels quels d'Animone 2D.
   On dessine sur une toile de 1280 x 720 (plus large sur un écran plus large, comme Animone 2D : W), mise à l'échelle,
   par-dessus le monde 3D (le lot 2D de texte.h). Les commandes d'Animone 2D (IN.ok, IN.back…) sont dans DIN, recopiées
   des commandes du jeu 3D (entrees.h) au début de chaque image ; les touchers sont ramenés aux points de la toile.
   Les sons d'Animone 2D (sfx_*) viennent de source/audio.h (recopié d'Animone 2D). */
#pragma once

/* ---------------------------------------------------------------- la toile */
static int W = 1280;                 /* la largeur logique (plus grande sur un écran plus large que 16/9) */
#define DH 720                       /* la hauteur logique (« H » dans Animone 2D) */
static float K2 = 1, X2 = 0, Y2 = 0; /* l'échelle et le décalage de la toile à l'écran */
static float GA = 1.f;               /* l'alpha global (comme Animone 2D) */
static float gTime = 0;              /* le temps qui passe (les animations) */
static int touchMode = 0;            /* au doigt : pas de pointeur de manette, pas de « A : … » */
static void themeCharger(void);
static void e2Toile(void) {
    static int themeLu; if (!themeLu) { themeLu = 1; themeCharger(); }
    K2 = ECR_H / (float)DH; W = (int)(ECR_L / K2 + 0.5f); X2 = 0; Y2 = 0;
    if (W < 1280) { W = 1280; K2 = ECR_L / 1280.f; Y2 = (ECR_H - DH * K2) / 2; }
    touchMode = TACTILE;
}

/* ---------------------------------------------------------------- les couleurs (gfx.h et ui.h d'Animone 2D) */
#ifndef TAU
#define TAU 6.28318530717958f
#endif
typedef struct { unsigned char r, g, b, a; } Col;
static inline Col HEX(unsigned int h) { Col c = {(h >> 16) & 255, (h >> 8) & 255, h & 255, 255}; return c; }
static inline Col HEXA(unsigned int h, float a) { Col c = HEX(h); c.a = (unsigned char)(a < 0 ? 0 : a > 1 ? 255 : a * 255); return c; }
static inline Col RGBA(int r, int g, int b, float a) { Col c = {(unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)(a < 0 ? 0 : a > 1 ? 255 : a * 255)}; return c; }
static inline Col WITHA(Col c, float a) { c.a = (unsigned char)(a < 0 ? 0 : a > 1 ? 255 : a * 255); return c; }
static inline Col SHADE(Col c, float a) {
    Col o = c;
    if (a < 0) { o.r = (unsigned char)(c.r * (1 + a)); o.g = (unsigned char)(c.g * (1 + a)); o.b = (unsigned char)(c.b * (1 + a)); }
    else { o.r = (unsigned char)(c.r + (255 - c.r) * a); o.g = (unsigned char)(c.g + (255 - c.g) * a); o.b = (unsigned char)(c.b + (255 - c.b) * a); }
    return o;
}
/* le thème d'Animone 2D (contenu/theme.json, copié par tools/copier_histoire.py ; gfx.h et contenu.h d'Animone 2D) :
   les couleurs de l'interface, l'arrondi des coins, les ombres, les couleurs des boutons du menu, l'habillage en pixel art */
typedef struct { Col encre, creme, rose, menthe, ciel, soleil, focus, gris, doux, doux2, clair, menu[8]; float coins; int ombres, pixel; } Theme2;      /* pixel : l'habillage en pixel art d'Animone 2D (« style » : "pixel") ; sinon le style cosy */
static Theme2 THEME = {
    {0x5b, 0x3a, 0x29, 255}, {0xff, 0xf8, 0xea, 255}, {0xf7, 0xa1, 0xa8, 255}, {0xa5, 0xd6, 0xa0, 255},
    {0xa3, 0xd5, 0xec, 255}, {0xff, 0xd3, 0x7a, 255}, {0xf2, 0x84, 0x5c, 255}, {0xe9, 0xdc, 0xc8, 255},
    {0xa0, 0x7d, 0x62, 255}, {0x7b, 0x5a, 0x45, 255}, {0xff, 0xf1, 0xd9, 255},
    {{0xb5, 0xdf, 0xa6, 255}, {0xff, 0xd8, 0x8a, 255}, {0xf9, 0xb9, 0xb7, 255}, {0xf6, 0xc4, 0x9a, 255},
     {0xb4, 0xdd, 0xee, 255}, {0xc3, 0xcf, 0xf0, 255}, {0xd9, 0xc6, 0xec, 255}, {0xe9, 0xdc, 0xc8, 255}},
    1.f, 1, 0 };
#define INK (THEME.encre)
#define CREAM (THEME.creme)
#define PINK (THEME.rose)
#define MINT (THEME.menthe)
#define SKY (THEME.ciel)
#define SUN (THEME.soleil)
#define FOCUS (THEME.focus)
#define GRIS (THEME.gris)
#define DOUX (THEME.doux)
#define DOUX2 (THEME.doux2)
#define CLAIR (THEME.clair)
#define COIN(r) ((r) * THEME.coins)
static void themeCharger(void) {            /* comme contenu.h d'Animone 2D (seulement ce qui sert à l'interface) */
    cJSON *j = lireJSON("theme.json"); if (!j) return;
    const cJSON *c = cJSON_GetObjectItem(j, "couleurs");
    struct { const char *k; Col *c; } T[] = {{"encre", &THEME.encre}, {"creme", &THEME.creme}, {"rose", &THEME.rose}, {"menthe", &THEME.menthe},
        {"ciel", &THEME.ciel}, {"soleil", &THEME.soleil}, {"focus", &THEME.focus}, {"gris", &THEME.gris}, {"doux", &THEME.doux},
        {"doux2", &THEME.doux2}, {"clair", &THEME.clair}};
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) { const char *h = jstr((cJSON *)c, T[i].k, ""); if (h[0] == '#' && strlen(h) == 7) *T[i].c = HEX((unsigned)strtoul(h + 1, NULL, 16)); }
    int k = 0; const cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "menu")) if (k < 8 && cJSON_IsString(it) && it->valuestring[0] == '#' && strlen(it->valuestring) == 7) THEME.menu[k++] = HEX((unsigned)strtoul(it->valuestring + 1, NULL, 16));
    THEME.coins = (float)jnum(j, "coins", 1); if (THEME.coins < 0.2f) THEME.coins = 0.2f; if (THEME.coins > 1.6f) THEME.coins = 1.6f;
    const cJSON *o = cJSON_GetObjectItem(j, "ombres"); if (o) THEME.ombres = cJSON_IsTrue(o);
    THEME.pixel = !strcmp(jstr(j, "style", "cosy"), "pixel");
    cJSON_Delete(j);
    UI_ENCRE = (unsigned)(INK.r << 16 | INK.g << 8 | INK.b); UI_DOUCE = (unsigned)(DOUX2.r << 16 | DOUX2.g << 8 | DOUX2.b);      /* les textes des pages (C4, texte.h) */
}
/* la couleur d'un type (types.json) */
static Col typeCol(int t) { if (t < 0 || t >= NTYPES) return GRIS; V3 c = TYPES[t].couleur; return RGBA((int)(c.x * 255), (int)(c.y * 255), (int)(c.z * 255), 1); }

/* ---------------------------------------------------------------- les formes (gfx.h) */
static inline Coul e2c(Col c) { Coul k = {c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f * GA}; return k; }
static inline void e2pt(float x, float y, Col c) { float u = (ATLAS - 2) / (float)ATLAS; lotPoint(X2 + x * K2, Y2 + y * K2, u, u, e2c(c)); }
static inline void tri(float x1, float y1, Col c1, float x2, float y2, Col c2, float x3, float y3, Col c3) { e2pt(x1, y1, c1); e2pt(x2, y2, c2); e2pt(x3, y3, c3); }
static void gflush(void) {}         /* le lot 2D est dessiné d'un coup (texte.h) ; une image le dessine d'abord, pour garder l'ordre */
static void fillPoly(const float *xs, const float *ys, int n, float cx, float cy, Col c) {
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; tri(cx, cy, c, xs[i], ys[i], c, xs[j], ys[j], c); }
}
static int segsFor(float r) { int n = (int)(r * K2 * 0.5f + 10); return n < 10 ? 10 : n > 64 ? 64 : n; }
static void fillCircle(float x, float y, float r, Col c) {
    int n = segsFor(r);
    for (int i = 0; i < n; i++) { float a0 = TAU * i / n, a1 = TAU * (i + 1) / n; tri(x, y, c, x + cosf(a0) * r, y + sinf(a0) * r, c, x + cosf(a1) * r, y + sinf(a1) * r, c); }
}
static void fillRect(float x, float y, float w, float h, Col c) { tri(x, y, c, x + w, y, c, x + w, y + h, c); tri(x, y, c, x + w, y + h, c, x, y + h, c); }
static void gradRectV(float x, float y, float w, float h, Col top, Col bot) { tri(x, y, top, x + w, y, top, x + w, y + h, bot); tri(x, y, top, x + w, y + h, bot, x, y + h, bot); }
static void gradRectH(float x, float y, float w, float h, Col l, Col r) { tri(x, y, l, x + w, y, r, x + w, y + h, r); tri(x, y, l, x + w, y + h, r, x, y + h, l); }
static int rrPts(float x, float y, float w, float h, float r, float *xs, float *ys) {
    if (r > w / 2) r = w / 2; if (r > h / 2) r = h / 2; if (r < 0) r = 0;
    int n = 0; const int k = 6;
    float cx[4] = {x + w - r, x + w - r, x + r, x + r}, cy[4] = {y + r, y + h - r, y + h - r, y + r};
    float st[4] = {-PI / 2, 0, PI / 2, PI};
    for (int q = 0; q < 4; q++) for (int i = 0; i <= k; i++) { float a = st[q] + (PI / 2) * i / k; xs[n] = cx[q] + cosf(a) * r; ys[n] = cy[q] + sinf(a) * r; n++; }
    return n;
}
static void fillRRect(float x, float y, float w, float h, float r, Col c) { float xs[32], ys[32]; int n = rrPts(x, y, w, h, r, xs, ys); fillPoly(xs, ys, n, x + w / 2, y + h / 2, c); }
static void line(float x1, float y1, float x2, float y2, float w, Col c) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy); if (l < 0.001f) return;
    float nx = -dy / l * w / 2, ny = dx / l * w / 2;
    tri(x1 + nx, y1 + ny, c, x2 + nx, y2 + ny, c, x2 - nx, y2 - ny, c); tri(x1 + nx, y1 + ny, c, x2 - nx, y2 - ny, c, x1 - nx, y1 - ny, c);
}
static void strokeRRect(float x, float y, float w, float h, float r, float lw, Col c) {
    float xs[32], ys[32]; int n = rrPts(x, y, w, h, r, xs, ys);
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; line(xs[i], ys[i], xs[j], ys[j], lw, c); }
}
static void arcStroke(float x, float y, float r, float a0, float a1, float lw, Col c) {
    int n = (int)(segsFor(r) * fabsf(a1 - a0) / TAU) + 2; float r0 = r - lw / 2, r1 = r + lw / 2;
    for (int i = 0; i < n; i++) {
        float b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n, c0 = cosf(b0), s0 = sinf(b0), c1 = cosf(b1), s1 = sinf(b1);
        tri(x + c0 * r0, y + s0 * r0, c, x + c0 * r1, y + s0 * r1, c, x + c1 * r1, y + s1 * r1, c);
        tri(x + c0 * r0, y + s0 * r0, c, x + c1 * r1, y + s1 * r1, c, x + c1 * r0, y + s1 * r0, c);
    }
}
static void strokeCircle(float x, float y, float r, float lw, Col c) { arcStroke(x, y, r, 0, TAU, lw, c); }
static void starShape(float x, float y, float r, Col c) {
    float xs[10], ys[10];
    for (int i = 0; i < 10; i++) { float a = -PI / 2 + i * PI / 5, rr = (i % 2) ? r * 0.45f : r; xs[i] = x + cosf(a) * rr; ys[i] = y + sinf(a) * rr; }
    fillPoly(xs, ys, 10, x, y, c);
}
static void heartShape(float x, float y, float s, Col c) {
    fillCircle(x - s * 0.5f, y - s * 0.2f, s * 0.55f, c); fillCircle(x + s * 0.5f, y - s * 0.2f, s * 0.55f, c);
    tri(x - s * 1.02f, y, c, x + s * 1.02f, y, c, x, y + s * 1.05f, c);
}
static void gradRRect(float x, float y, float w, float h, float r, Col top, Col bot) {
    float xs[32], ys[32]; int n = rrPts(x, y, w, h, r, xs, ys);
    Col cs[32]; for (int i = 0; i < n; i++) { float t = (ys[i] - y) / h; cs[i] = RGBA((int)(top.r + (bot.r - top.r) * t), (int)(top.g + (bot.g - top.g) * t), (int)(top.b + (bot.b - top.b) * t), (top.a + (bot.a - top.a) * t) / 255.f); }
    Col cc = RGBA((top.r + bot.r) / 2, (top.g + bot.g) / 2, (top.b + bot.b) / 2, (top.a + bot.a) / 510.f);
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; tri(x + w / 2, y + h / 2, cc, xs[i], ys[i], cs[i], xs[j], ys[j], cs[j]); }
}
static void ombreDouce(float x, float y, float w, float h, float r) {
    if (!THEME.ombres) return;
    fillRRect(x + 1, y + 9, w + 2, h, r + 6, RGBA(70, 36, 18, 0.08f));
    fillRRect(x + 1, y + 5, w, h, r + 3, RGBA(70, 36, 18, 0.13f));
}

/* ---------------------------------------------------------------- le texte (gfx.h) : y est le milieu de la ligne, comme Animone 2D */
static float taillePolice(float s) { return s < 24 ? s + (24 - s) * 0.4f : s; }
static float textW(const char *s, float size) { return largeurTexte(s, taillePolice(size)); }
static void textBrut(const char *s, float x, float y, float size, Col c) {
    float t = taillePolice(size);
    texte(s, X2 + x * K2, Y2 + (y - t * 0.42f) * K2, t * K2, e2c(c));
}
/* align : 0 gauche, 1 centre, 2 droite. outline : épaisseur du contour (0 = aucun) */
static void text(const char *s, float x, float y, float size, Col c, int align, float outline, Col oc) {
    float w = textW(s, size); x -= align == 1 ? w / 2 : align == 2 ? w : 0;
    if (outline > 0) for (int i = 0; i < 8; i++) { float a = i * TAU / 8; textBrut(s, x + cosf(a) * outline, y + sinf(a) * outline, size, oc); }
    textBrut(s, x, y, size, c);
}
static int utf8len(const char *s) { int n = 0; while (*s) { if ((*s & 0xC0) != 0x80) n++; s++; } return n; }
/* texte avec retour à la ligne. maxChars < 0 = tout. Renvoie le nombre de lignes. */
static int wrapText(const char *s, float x, float y, float w, float size, Col c, float lh, int maxChars, int draw) {
    char line_[512]; int ln = 0, lines = 0, shown = 0; const char *p = s; line_[0] = 0;
    while (*p) {
        const char *q = p; while (*q && *q != ' ' && *q != '\n') q++;
        char word[200]; int wl = (int)(q - p); if (wl > 199) wl = 199; memcpy(word, p, wl); word[wl] = 0;
        char trial[720]; snprintf(trial, sizeof trial, "%s%s%s", line_, ln ? " " : "", word);
        if (ln && textW(trial, size) > w) {
            if (draw) { char out[512]; snprintf(out, sizeof out, "%s", line_);
                if (maxChars >= 0) { int rest = maxChars - shown; if (rest <= 0) out[0] = 0; else { char *e = out; int k = 0; while (*e && k < rest) { e++; while ((*e & 0xC0) == 0x80) e++; k++; } *e = 0; } }
                text(out, x, y + lines * lh, size, c, 0, 0, c); }
            shown += utf8len(line_) + 1; lines++; snprintf(line_, sizeof line_, "%s", word); ln = 1;
        } else { snprintf(line_, sizeof line_, "%s", trial); ln = 1; }
        p = q;
        if (*p == '\n') {
            if (draw) { char out[512]; snprintf(out, sizeof out, "%s", line_);
                if (maxChars >= 0) { int rest = maxChars - shown; if (rest <= 0) out[0] = 0; else { char *e = out; int k = 0; while (*e && k < rest) { e++; while ((*e & 0xC0) == 0x80) e++; k++; } *e = 0; } }
                text(out, x, y + lines * lh, size, c, 0, 0, c); }
            shown += utf8len(line_) + 1; lines++; line_[0] = 0; ln = 0; p++;
        } else if (*p == ' ') p++;
    }
    if (ln) {
        if (draw) { char out[512]; snprintf(out, sizeof out, "%s", line_);
            if (maxChars >= 0) { int rest = maxChars - shown; if (rest <= 0) out[0] = 0; else { char *e = out; int k = 0; while (*e && k < rest) { e++; while ((*e & 0xC0) == 0x80) e++; k++; } *e = 0; } }
            text(out, x, y + lines * lh, size, c, 0, 0, c); }
        lines++;
    }
    return lines;
}

/* ---------------------------------------------------------------- les images : une partie d'une texture, teintée */
typedef struct { GLuint tex; int w, h; } Tex2;
static Tex2 loadTex(const char *rel, int *w, int *h) {
    Image im = imageCharger(rel); Tex2 t = {im.tex, im.l, im.h};
    if (w) *w = im.l;
    if (h) *h = im.h;
    return t;
}
static void texNette(Tex2 t) { if (!t.tex) return; glBindTexture(GL_TEXTURE_2D, t.tex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); }
static void texDessiner(Tex2 t, int sx, int sy, int sw, int sh, float x, float y, float w, float h, float alpha, Col teinte) {
    if (!t.tex || t.w <= 0 || t.h <= 0) return;
    fin2D();
    Coul c = {teinte.r / 255.f, teinte.g / 255.f, teinte.b / 255.f, alpha * GA};
    float u0 = sx / (float)t.w, v0 = sy / (float)t.h, u1 = (sx + sw) / (float)t.w, v1 = (sy + sh) / (float)t.h;
    float X = X2 + x * K2, Y = Y2 + y * K2, L = w * K2, Hh = h * K2;
    lotPoint(X, Y, u0, v0, c); lotPoint(X + L, Y, u1, v0, c); lotPoint(X + L, Y + Hh, u1, v1, c);
    lotPoint(X, Y, u0, v0, c); lotPoint(X + L, Y + Hh, u1, v1, c); lotPoint(X, Y + Hh, u0, v1, c);
    GLuint garde = TEX_ATLAS; TEX_ATLAS = t.tex; fin2D(); TEX_ATLAS = garde;
}
/* l'image d'un Animone (animones2d/<id>.png, menus.h) centrée en cx, posée sur by, haute de size */
static void drawEsp(int e, float cx, float by, float size, int flip, float alpha, Col tint) {
    if (e < 0 || e >= NESP) return; (void)flip;
    GLuint t = icone(e); if (!t) return;
    Tex2 x = {t, 1, 1}; texDessiner(x, 0, 0, 1, 1, cx - size / 2, by - size, size, size, alpha, tint);
}
/* les icônes de l'interface (persos/icones-ui-pxl.png d'Animone 2D : des cases de 96 x 96) */
enum { UI_EQUIPE, UI_SAC, UI_PEDIA, UI_CARNET, UI_CARTE, UI_MONTURE, UI_JOUEURS, UI_SAUVER, UI_OPTIONS, UI_FERMER, UI_DECORER, UI_ALBUM,
       UI_SUCCES, UI_VISITER, UI_CADEAU, UI_RENTRER, UI_ATTAQUE, UI_FUITE, UI_PIECE, UI_SOLEIL, UI_LUNE, UI_QUETE, UI_COEUR, UI_RETOUR,
       UI_BADGES, UI_MINIJEU, UI_ETABLI, UI_PRINTEMPS, UI_ETE, UI_AUTOMNE, UI_HIVER, UI_COUPE,
       UI_APPARENCE, UI_AVENTURES, UI_RECETTES, UI_CARTES, UI_DUO, UI_PLUS, UI_COMPETENCES, UI_COLLECTIONS, UI_EVENEMENT, UI_NATURE, UI_NB };
/* les mêmes en icônes cosy : contenu/icones/ui-<nom>.png (icones.h) */
static const char *UI_NOMS[UI_NB] = {"equipe", "sac", "pedia", "carnet", "carte", "monture", "joueurs", "sauver", "options", "fermer", "decorer", "album",
    "succes", "visiter", "cadeau", "rentrer", "attaque", "fuite", "piece", "soleil", "lune", "quete", "coeur", "retour",
    "badges", "minijeu", "etabli", "printemps", "ete", "automne", "hiver", "coupe",
    "apparence", "aventures", "recettes", "cartes", "duo", "plus", "competences", "collections", "evenement", "nature"};
static Tex2 uiTex; static int uiTexLu;
static void uiNom(const char *nom, float cx, float cy, float size) { uiIco(nom, X2 + cx * K2, Y2 + cy * K2, size * K2, GA); }
static void objIco(const char *id, float cx, float cy, float size, float alpha) { iconeObjet(id, X2 + cx * K2, Y2 + cy * K2, size * K2, alpha * GA); }
static void drawUI(int idx, float cx, float cy, float size) {
    if (idx < 0 || idx >= UI_NB) return;
    if ((!THEME.pixel || idx > UI_COUPE) && uiIco(UI_NOMS[idx], X2 + cx * K2, Y2 + cy * K2, size * K2, GA)) return;
    if (!uiTexLu) { uiTexLu = 1; uiTex = loadTex("duel/icones-ui-pxl.png", NULL, NULL); texNette(uiTex); }
    if (!uiTex.tex || idx > UI_COUPE) return;
    texDessiner(uiTex, idx * 96, 0, 96, 96, cx - size / 2, cy - size / 2, size, size, 1, HEX(0xffffff));
}

/* ---------------------------------------------------------------- l'interface (ui.h d'Animone 2D, recopiée)
   Le style « doux et moelleux » et, avec duel/habillage-ui.png (persos/habillage-ui.png d'Animone 2D, copié par
   tools/copier_histoire.py) et "pixel": true dans theme.json, l'habillage en pixel art : des « 9-tranches » à 3 calques
   (le fond teinté de la couleur du panneau, le trait teinté de l'encre, la lumière telle quelle). */
enum { HAB_PANNEAU, HAB_BOUTON, HAB_CARTE, HAB_PILULE, HAB_RUBAN };
static const int HAB_N[5] = {17, 13, 11, 13, 14};     /* la taille de chaque morceau (n = 2c + 1, le ruban : 14×14 sans tranches) */
#define HAB_PX 3.f                                    /* un pixel du dessin = 3 pixels de la toile (comme les cartes du duel) */
static Tex2 habTex; static int habLu;
static int habOk(void) {
    if (!habLu) { habLu = 1; habTex = loadTex("duel/habillage-ui.png", NULL, NULL); texNette(habTex); }
    return habTex.tex && THEME.pixel;
}
/* un morceau de la planche (sx, sy, sw, sh) étiré sur un rectangle de l'écran (déjà en pixels de l'écran) */
static void habBout(int sx, int sy, int sw, int sh, float X0, float Y0, float X1, float Y1, Coul c, int miroir) {
    float u0 = sx / (float)habTex.w, v0 = sy / (float)habTex.h, u1 = (sx + sw) / (float)habTex.w, v1 = (sy + sh) / (float)habTex.h;
    if (miroir) { float t = u0; u0 = u1; u1 = t; }
    lotPoint(X0, Y0, u0, v0, c); lotPoint(X1, Y0, u1, v0, c); lotPoint(X1, Y1, u1, v1, c);
    lotPoint(X0, Y0, u0, v0, c); lotPoint(X1, Y1, u1, v1, c); lotPoint(X0, Y1, u0, v1, c);
}
static Coul habCoul(Col c, float a) { Coul k = {c.r / 255.f, c.g / 255.f, c.b / 255.f, GA * a * (c.a / 255.f)}; return k; }
/* un calque l d'un morceau m, étiré sur (x, y, w, h) avec des pixels de taille p (en points de la toile ; arrondis aux pixels de l'écran) */
static void habCalque(int m, int l, float x, float y, float w, float h, float p, Coul c) {
    int n = HAB_N[m], k = n / 2, sx = l * 20, sy = m * 20;
    float X[4] = {x, x + k * p, x + w - k * p, x + w}, Y[4] = {y, y + k * p, y + h - k * p, y + h};
    for (int i = 0; i < 4; i++) { X[i] = roundf(X2 + X[i] * K2); Y[i] = roundf(Y2 + Y[i] * K2); }
    const int S0[3] = {0, k, k + 1}, SL[3] = {k, 1, k};
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
        if (X[i + 1] <= X[i] || Y[j + 1] <= Y[j]) continue;
        habBout(sx + S0[i], sy + S0[j], SL[i], SL[j], X[i], Y[j], X[i + 1], Y[j + 1], c, 0);
    }
}
/* un morceau entier : le contour est à l'extérieur de (x, y, w, h), comme les formes douces ; fond, trait : les teintes */
static int habDessin(int m, float x, float y, float w, float h, Col fond, Col trait, float a) {
    if (!habOk()) return 0;
    int n = HAB_N[m];
    float p = fminf(HAB_PX, (fminf(w, h) + 2) / (n - 1));    /* un petit bouton : des pixels plus petits pour que les coins tiennent */
    if (p < 1) p = 1;
    x -= p; y -= p; w += 2 * p; h += 2 * p;
    fin2D(); GLuint garde = TEX_ATLAS; TEX_ATLAS = habTex.tex;
    habCalque(m, 0, x, y, w, h, p, habCoul(fond, a));
    habCalque(m, 1, x, y, w, h, p, habCoul(trait, a));
    habCalque(m, 2, x, y, w, h, p, habCoul(RGBA(255, 255, 255, 1), a));
    fin2D(); TEX_ATLAS = garde;
    return 1;
}
/* le bout d'un ruban (s = -1 à gauche, 1 à droite), haut de h */
static void habRuban(float x, float y, float h, int s, Col c) {
    float p = h / 14.f, X0 = roundf(X2 + x * K2), Y0 = roundf(Y2 + y * K2), X1 = roundf(X2 + (x + 14 * p) * K2), Y1 = roundf(Y2 + (y + 14 * p) * K2);
    fin2D(); GLuint garde = TEX_ATLAS; TEX_ATLAS = habTex.tex;
    for (int l = 0; l < 3; l++) habBout(l * 20, HAB_RUBAN * 20, 14, 14, X0, Y0, X1, Y1, habCoul(l == 0 ? c : l == 1 ? INK : RGBA(255, 255, 255, 1), 1), s > 0);
    fin2D(); TEX_ATLAS = garde;
}
/* l'ombre portée d'un morceau en pixel art : un bloc décalé, bords nets */
static void habOmbre(float x, float y, float w, float h, float dy, float a) {
    if (!THEME.ombres) return;
    fillRRect(x + 3, y + dy, w, h, 6, RGBA(30, 20, 40, a));
}

/* le style cosy : un point de couture tout autour, juste à l'intérieur d'un panneau */
static void couture(float x, float y, float w, float h, float r, Col c) {
    float xs[32], ys[32], reste = 0; int n = rrPts(x, y, w, h, r, xs, ys), plein = 1;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n; float dx = xs[j] - xs[i], dy = ys[j] - ys[i], l = sqrtf(dx * dx + dy * dy), a = 0; if (l < .01f) continue;
        while (a < l) { float pas = (plein ? 11 : 8) - reste, b = fminf(l, a + pas);
            if (plein) line(xs[i] + dx * a / l, ys[i] + dy * a / l, xs[i] + dx * b / l, ys[i] + dy * b / l, 2, c);
            if (a + pas <= l) { plein = !plein; reste = 0; } else reste += l - a;
            a += pas; }
    }
}
/* une empreinte de patte (le fond des pages) */
static void patte(float x, float y, float r, float a, Col c) {
    float ca = cosf(a), sa = sinf(a); static const float D[4][2] = {{-.95f, -.55f}, {-.35f, -1.15f}, {.35f, -1.15f}, {.95f, -.55f}};
    fillCircle(x, y + r * .15f, r * .62f, c);
    for (int i = 0; i < 4; i++) fillCircle(x + (D[i][0] * ca - D[i][1] * sa) * r, y + (D[i][0] * sa + D[i][1] * ca) * r, r * .27f, c);
}
/* le fond d'une page : du papier crème semé d'empreintes, et le store d'une petite boutique en haut (de la couleur de la page) */
static void fondPage(Col c) {
    if (habOk()) { fillRect(0, 0, W, DH, WITHA(CLAIR, 0.96f)); return; }
    fillRect(-X2 / K2, -Y2 / K2, ECR_L / K2, ECR_H / K2, CLAIR);
    Col p = WITHA(SHADE(c, -0.12f), 0.13f);
    for (int j = 0; j < 6; j++) for (int i = 0; i * 150 < W + 60; i++) patte(40 + i * 150 + (j & 1) * 75, 120 + j * 118, 17, ((i * 7 + j * 5) % 9 - 4) * .14f, p);
    int n = (int)(W / 64) + 1; float l = W / (float)n, h = 16 - Y2 / K2, y0 = Y2 / K2;
    for (int i = 0; i < n; i++) fillCircle(i * l + l / 2, h + y0 + 5, l / 2 + 1, RGBA(70, 36, 18, 0.1f));
    for (int i = 0; i < n; i++) { Col k = i & 1 ? CREAM : c;
        fillRect(i * l, -y0, l + .5f, h + 2 * y0, k); fillCircle(i * l + l / 2, h + y0, l / 2, k); }
    fillRect(0, -y0, W, 5 + y0, RGBA(70, 36, 18, 0.10f));
}

static void panelCol(float x, float y, float w, float h, float r, Col c) {
    if (habOk()) { habOmbre(x, y, w, h, 6, 0.18f); habDessin(HAB_PANNEAU, x, y, w, h, c, INK, 1); return; }
    r = COIN(r);
    ombreDouce(x, y, w, h, r);
    fillRRect(x - 2.5f, y - 2.5f, w + 5, h + 5, r + 2.5f, INK);
    gradRRect(x, y, w, h, r, SHADE(c, 0.45f), SHADE(c, -0.04f));
    if (h > 24) fillRRect(x + r * 0.7f + 4, y + 4, w - r * 1.4f - 8, 3, 1.5f, RGBA(255, 255, 255, 0.7f));     /* le reflet du haut */
    if (h > 110 && w > 150) couture(x + 9, y + 9, w - 18, h - 18, fmaxf(4, r - 9), WITHA(SHADE(DOUX, 0.25f), 0.55f));
}
static void panel(float x, float y, float w, float h, float r) { panelCol(x, y, w, h, r, CREAM); }
/* le texte d'un bouton, un peu en relief */
static void texteRelief(const char *s, float x, float y, float size, int align) {
    text(s, x, y + 1.5f, size, RGBA(255, 255, 255, 0.6f), align, 0, INK);
    text(s, x, y, size, INK, align, 0, INK);
}
static int tapIn(float x, float y, float w, float h);
/* un bouton bombé, avec une icône (ico >= 0) ou non ; renvoie 1 s'il est touché */
static int buttonIco(const char *label, int ico, float x, float y, float w, float h, int focus, Col c) {
    float r = COIN(fminf(18, h / 2)), pul = focus ? 0.5f + 0.5f * sinf(gTime * 6) : 0, lev = focus ? 2 + pul * 1.5f : 0;
    float lip = fminf(6, h * 0.1f);                                    /* la tranche, sous la face */
    if (habOk()) {
        lev = focus ? 3 : 0;                                           /* en pixel art, le choisi se soulève d'un cran, sans flotter */
        habOmbre(x, y, w, h, 6 + lev, focus ? 0.14f : 0.2f);
        y -= lev;
        if (focus) {                                                   /* un cadre qui clignote doucement, en pixels */
            float g = 6 + roundf(pul * 2) * 1.5f;
            fillRect(x - g, y - g + 3, w + 2 * g, h + 2 * g - 6, WITHA(FOCUS, 0.45f + 0.25f * pul));
            fillRect(x - g + 3, y - g, w + 2 * g - 6, h + 2 * g, WITHA(FOCUS, 0.45f + 0.25f * pul));
        }
        habDessin(HAB_BOUTON, x, y, w, h, focus ? SHADE(c, 0.12f) : c, focus ? SHADE(FOCUS, -0.45f) : INK, 1);
        lip = fminf(HAB_PX, (fminf(w, h) + 2) / 12.f) * 3;
    } else {
        if (THEME.ombres) fillRRect(x + 2, y + 6 + lev * 0.5f, w, h, r, RGBA(70, 36, 18, focus ? 0.16f : 0.2f));
        y -= lev;
        if (focus) fillRRect(x - 7 - pul * 2, y - 7 - pul * 2, w + 14 + pul * 4, h + 14 + pul * 4, r + 7, WITHA(FOCUS, 0.35f + 0.2f * pul));
        fillRRect(x - 2.5f, y - 2.5f, w + 5, h + 5, r + 2.5f, focus ? SHADE(FOCUS, -0.35f) : INK);
        fillRRect(x, y, w, h, r, SHADE(c, -0.3f));
        float fh = h - lip, k = focus ? 0.12f : 0;
        gradRRect(x, y, w, fh, r, SHADE(c, 0.5f + k), SHADE(c, k));
        fillRRect(x + r * 0.55f + 3, y + 4, w - r * 1.1f - 6, fh * 0.36f, fminf(r * 0.6f, fh * 0.18f), RGBA(255, 255, 255, 0.34f));   /* le brillant */
    }
    float fh = h - lip;
    float ts = h > 60 ? 30 : h > 44 ? 26 : h * 0.55f, cy = y + fh / 2;
    if (ico >= 0) {
        float ir = fh * 0.4f, ix = x + 10 + ir;
        if (habOk()) { fillRect(roundf(ix - ir), roundf(cy - ir + 3), roundf(ir * 2), roundf(ir * 2 - 6), RGBA(255, 255, 255, 0.55f));
                       fillRect(roundf(ix - ir + 3), roundf(cy - ir), roundf(ir * 2 - 6), roundf(ir * 2), RGBA(255, 255, 255, 0.55f)); }
        else if (THEME.pixel) fillCircle(ix, cy, ir, RGBA(255, 255, 255, 0.7f));
        drawUI(ico, ix, cy, ir * (THEME.pixel ? 2.1f : 2.5f));
        texteRelief(label, ix + ir + 14, cy, ts, 0);
        if (focus) { float b = pul * 4; tri(x + w - 26 + b, cy - 9, INK, x + w - 26 + b, cy + 9, INK, x + w - 14 + b, cy, INK); }
    } else texteRelief(label, x + w / 2, cy, ts, 1);
    return tapIn(x, y, w, h + lev);
}
static int button(const char *label, float x, float y, float w, float h, int focus, Col c) { return buttonIco(label, -1, x, y, w, h, focus, c); }
/* le nom d'un bouton avec, à la manette, la touche qui le fait (« Y : Carnet ») */
static const char *padLab(int act, const char *s) {        /* la touche choisie dans les options (entrees.h) */
    static char b[4][64]; static int k = 0;
    if (touchMode || act < 0 || act >= ACT_N) return s;
    k = (k + 1) % 4; snprintf(b[k], sizeof b[k], "%s : %s", BT_NOM[touches[act]], s); return b[k];
}
/* une carte de liste (un Animone, un objet, une quête...) : choisie, elle luit et une petite barre rose la marque */
static void carteListe(float x, float y, float w, float h, float r, int f, Col c) {
    if (habOk()) {
        habOmbre(x, y, w, h, 4, 0.14f);
        if (f) { float a = 0.35f + 0.2f * sinf(gTime * 6); fillRect(x - 6, y - 3, w + 12, h + 6, WITHA(FOCUS, a)); fillRect(x - 3, y - 6, w + 6, h + 12, WITHA(FOCUS, a)); }
        habDessin(HAB_CARTE, x, y, w, h, f ? SHADE(c, 0.25f) : c, f ? SHADE(FOCUS, -0.45f) : INK, 1);
        if (f && h > 30) { fillRect(x + 6, y + h * 0.22f, 6, h * 0.56f, PINK); fillRect(x + 6, y + h * 0.22f, 6, 3, RGBA(255, 255, 255, 0.5f)); }
        return;
    }
    r = COIN(r);
    if (THEME.ombres) fillRRect(x + 1, y + 4, w, h, r + 2, RGBA(70, 36, 18, 0.12f));
    if (f) fillRRect(x - 6, y - 6, w + 12, h + 12, r + 6, WITHA(FOCUS, 0.3f + 0.15f * sinf(gTime * 6)));
    fillRRect(x - 2.5f, y - 2.5f, w + 5, h + 5, r + 2.5f, f ? SHADE(FOCUS, -0.2f) : SHADE(DOUX, 0.25f));
    Col c2 = f ? SHADE(c, 0.25f) : c;
    gradRRect(x, y, w, h, r, SHADE(c2, 0.55f), c2);
    if (h > 30) fillRRect(x + r * 0.6f + 2, y + 3, w - r * 1.2f - 4, 2.5f, 1.2f, RGBA(255, 255, 255, 0.75f));
    if (f && h > 30) fillRRect(x + 5, y + h * 0.22f, 6, h * 0.56f, 3, PINK);
}
/* une étiquette arrondie (niveau, prix, nom...) */
static void pastille(const char *s, float cx, float cy, float size, Col c) {
    float w = textW(s, size) + size * 1.2f, h = size * 1.45f;
    if (!habDessin(HAB_PILULE, cx - w / 2, cy - h / 2, w, h, c, INK, 1)) {
        fillRRect(cx - w / 2 - 2, cy - h / 2 - 2, w + 4, h + 4, h / 2 + 2, INK);
        gradRRect(cx - w / 2, cy - h / 2, w, h, h / 2, SHADE(c, 0.45f), c);
    }
    text(s, cx, cy, size, INK, 1, 0, INK);
}
/* le titre d'un écran : un ruban en haut, au centre */
static void enTete(const char *t, float cy) {
    float w = textW(t, 30) + 90, x = (W - w) / 2, h = 54, y = cy - h / 2;
    if (habOk()) {
        habOmbre(x - 30, y + 10, w + 60, h, 6, 0.16f);
        habRuban(x - 33, y + 15, 48, -1, SHADE(PINK, -0.1f));
        habRuban(x + w - 15, y + 15, 48, 1, SHADE(PINK, -0.1f));
        habDessin(HAB_PILULE, x, y, w, h, SHADE(PINK, 0.25f), INK, 1);
        texteRelief(t, W / 2.f, cy - 1, 30, 1);
        return;
    }
    ombreDouce(x, y, w, h, 27);
    for (int s = -1; s <= 1; s += 2) {                                 /* les bouts du ruban, repliés derrière */
        float bx = s < 0 ? x - 26 : x + w - 14;
        float xs[5] = {bx, bx + 40, bx + 40, bx, bx + (s < 0 ? 14 : 26)}, ys[5] = {y + 12, y + 12, y + h + 8, y + h + 8, y + h / 2 + 10};
        Col c = SHADE(PINK, -0.18f); fillPoly(xs, ys, 5, bx + 20, y + h / 2 + 10, INK);
        for (int i = 0; i < 5; i++) { xs[i] += (i == 0 || i == 3) ? 2.5f * -s : (i == 1 || i == 2) ? -2.5f * -s : 0; ys[i] += i < 2 ? 2.5f : i < 4 ? -2.5f : 0; }
        fillPoly(xs, ys, 5, bx + 20, y + h / 2 + 10, c);
    }
    fillRRect(x - 2.5f, y - 2.5f, w + 5, h + 5, h / 2 + 2.5f, INK);
    gradRRect(x, y, w, h, h / 2, SHADE(PINK, 0.45f), PINK);
    fillRRect(x + 22, y + 5, w - 44, 4, 2, RGBA(255, 255, 255, 0.6f));
    texteRelief(t, W / 2.f, cy, 30, 1);
}
/* une barre de vie : un creux sombre, un remplissage (vert, jaune, rouge) et son reflet (« barre » d'Animone 2D) */
static Col couleurPV(float f) {
    Col v = HEX(0x5fd47a), j = HEX(0xffc94a), r = HEX(0xff6b6b);
    if (f > 0.5f) return v; if (f > 0.2f) return j; return r;
}
static void barreUI(float x, float y, float w, float h, float frac, Col c) {
    frac = clampf(frac, 0, 1);
    if (habOk()) {                                     /* en pixel art : un cadre aux coins entaillés, une bande claire en haut */
        float u = fmaxf(2, roundf(h / 5)); x = roundf(x); y = roundf(y); w = roundf(w); h = roundf(h);
        fillRect(x - u, y, w + 2 * u, h, INK); fillRect(x, y - u, w, h + 2 * u, INK);
        fillRect(x, y, w, h, SHADE(GRIS, -0.12f)); fillRect(x, y, w, u, SHADE(GRIS, -0.3f));
        if (frac > 0.005f) {
            float fw = roundf(fmaxf(u * 2, w * frac));
            fillRect(x, y, fw, h, c); fillRect(x, y, fw, u, SHADE(c, 0.4f)); fillRect(x, y + h - u, fw, u, SHADE(c, -0.15f));
            if (fw > 4 * u) fillRect(x + u, y + u, u, u, RGBA(255, 255, 255, 0.7f));
        }
        return;
    }
    fillRRect(x - 2.5f, y - 2.5f, w + 5, h + 5, h / 2 + 2.5f, INK);
    gradRRect(x, y, w, h, h / 2, SHADE(GRIS, -0.18f), SHADE(GRIS, 0.2f));
    if (frac > 0.005f) {
        float fw = fmaxf(h, w * frac);
        gradRRect(x, y, fw, h, h / 2, SHADE(c, 0.35f), SHADE(c, -0.12f));
        if (fw > h) fillRRect(x + h * 0.4f, y + h * 0.16f, fw - h * 0.8f, h * 0.28f, h * 0.14f, RGBA(255, 255, 255, 0.5f));
    }
}
static void hpBar(float x, float y, float w, float h, float frac) { barreUI(x, y, w, h, frac, couleurPV(frac)); }
static void typeBadge(int t, float x, float y, float w) {
    if (t < 0 || t >= NTYPES) return;
    if (habDessin(HAB_PILULE, x, y, w, 26, typeCol(t), INK, 1)) { text(TYPES[t].nom, x + w / 2, y + 13, 20, INK, 1, 0, INK); return; }
    fillRRect(x - 2, y - 2, w + 4, 30, 15, INK);
    gradRRect(x, y, w, 26, 13, SHADE(typeCol(t), 0.4f), typeCol(t));
    fillRRect(x + 8, y + 3, w - 16, 6, 3, RGBA(255, 255, 255, 0.4f));
    text(TYPES[t].nom, x + w / 2, y + 13, 20, INK, 1, 0, INK);
}

/* ---------------------------------------------------------------- les sons : audio.h (sfx_*, setSong) et audio3d.h (la musique de la carte) */
static void toWorldSong(void);       /* audio3d.h : la musique de la carte */

/* ---------------------------------------------------------------- les commandes (comme IN d'Animone 2D) */
static struct { int ok, back, menu, y, up, down, left, right, lb, rb, tap, held; float tx, ty, hx, hy, glisseY; } DIN;
static void e2Entrees(void) {
    memset(&DIN, 0, sizeof DIN);
    DIN.ok = IN.a; DIN.back = IN.b; DIN.menu = IN.menu; DIN.y = IN.y;
    DIN.up = IN.haut; DIN.down = IN.bas; DIN.left = IN.gauche; DIN.right = IN.droite; DIN.lb = IN.lb; DIN.rb = IN.rb;
    if (IN.tap) { DIN.tap = 1; DIN.tx = (IN.tx - X2) / K2; DIN.ty = (IN.ty - Y2) / K2; }
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif) { DIN.held = 1; DIN.hx = (DOIGTS[i].x - X2) / K2; DIN.hy = (DOIGTS[i].y - Y2) / K2; break; }
    DIN.glisseY = IN.glisse / K2;
}
static int tapIn(float x, float y, float w, float h) { return DIN.tap && DIN.tx >= x && DIN.tx <= x + w && DIN.ty >= y && DIN.ty <= y + h; }

/* ---------------------------------------------------------------- le petit message en haut (toast) */
static char toastMsg[160]; static float toastT = 0;
static void toast(const char *m) { snprintf(toastMsg, sizeof toastMsg, "%s", m); toastT = 3.2f; }
static void toastDraw(float dt) {
    if (toastT <= 0) return; toastT -= dt;
    float a = clampf(toastT, 0, 0.4f) / 0.4f; float w = textW(toastMsg, 24) + 50; GA = a;
    panel((W - w) / 2, 22, w, 46, 20); text(toastMsg, W / 2.f, 45, 24, INK, 1, 0, INK); GA = 1;
}

/* ---------------------------------------------------------------- les dialogues (dlgStart, dlgChoix) */
static struct { int on; char nom[40]; char pages[10][420]; int np, page; float chars; void (*done)(void);
                int nch, sel; char ch[4][64]; void (*choisi)(int); } DLG;
static void dlgStart(const char *nom, const char *texte_, void (*done)(void)) {
    memset(&DLG, 0, sizeof DLG); DLG.on = 1; DLG.done = done; snprintf(DLG.nom, sizeof DLG.nom, "%s", nom ? nom : "");
    const char *p = texte_;
    while (*p && DLG.np < 10) { const char *q = strchr(p, '|'); size_t n = q ? (size_t)(q - p) : strlen(p); if (n > 419) n = 419; memcpy(DLG.pages[DLG.np], p, n); DLG.pages[DLG.np][n] = 0; DLG.np++; if (!q) break; p = q + 1; }
    if (!DLG.np) { DLG.pages[0][0] = 0; DLG.np = 1; }
}
static void dlgChoix(const char *nom, const char *texte_, const char *const *choix, int n, void (*choisi)(int)) {
    dlgStart(nom, texte_, NULL);
    DLG.nch = n < 1 ? 1 : n > 4 ? 4 : n; DLG.sel = 0; DLG.choisi = choisi;
    for (int i = 0; i < DLG.nch; i++) snprintf(DLG.ch[i], sizeof DLG.ch[i], "%s", choix[i]);
}
#define DLG_TAILLE 30.f
#define DLG_LIGNE 40.f
static float dlgHaut(void) {
    float w = fminf(W - 80, 1100); int n = wrapText(DLG.pages[DLG.page], 0, 0, w - 68, DLG_TAILLE, INK, DLG_LIGNE, -1, 0);
    return fmaxf(170, 44 + n * DLG_LIGNE);
}
static float dlgChoixX(int *w) {
    float lw = 0; for (int i = 0; i < DLG.nch; i++) { float t = textW(DLG.ch[i], 26); if (t > lw) lw = t; }
    *w = (int)lw + 90; float wb = fminf(W - 80, 1100);
    return (W - wb) / 2 + wb - *w;
}
static void dlgUpdate(float dt) {
    if (!DLG.on) return;
    int len = utf8len(DLG.pages[DLG.page]);
    DLG.chars += dt * 90;
    if (DLG.nch && DLG.page == DLG.np - 1 && DLG.chars >= len) {
        if (DIN.up) { DLG.sel = (DLG.sel + DLG.nch - 1) % DLG.nch; sfx_move(); }
        if (DIN.down) { DLG.sel = (DLG.sel + 1) % DLG.nch; sfx_move(); }
        int w, pick = DIN.ok ? DLG.sel : -1; float x = dlgChoixX(&w), y0 = DH - 222 - (dlgHaut() - 170) - DLG.nch * 62.f;
        for (int i = 0; i < DLG.nch; i++) if (tapIn(x, y0 + 14 + i * 62, (float)w, 56)) pick = i;
        if (pick >= 0) { sfx_ok(); DLG.on = 0; void (*cb)(int) = DLG.choisi; DLG.choisi = NULL; DLG.nch = 0; if (cb) cb(pick); }
        return;
    }
    if (DIN.ok || DIN.tap || DIN.back) {
        if (DLG.chars < len) DLG.chars = (float)len;
        else { sfx_move(); DLG.page++; DLG.chars = 0; if (DLG.page >= DLG.np) { DLG.on = 0; void (*cb)(void) = DLG.done; DLG.done = NULL; if (cb) cb(); } }
    }
}
static void dlgDraw(void) {
    if (!DLG.on) return;
    float w = fminf(W - 80, 1100), x = (W - w) / 2, h = dlgHaut(), y = DH - h - 26;
    panel(x, y, w, h, 26);
    if (DLG.nom[0]) {
        float nw = textW(DLG.nom, 26) + 48, ny = y - 30;
        fillRRect(x + 26 - 2.5f, ny - 2.5f, nw + 5, 49, 24, INK);
        gradRRect(x + 26, ny, nw, 44, 22, SHADE(PINK, 0.45f), PINK);
        fillRRect(x + 40, ny + 5, nw - 28, 4, 2, RGBA(255, 255, 255, 0.6f));
        texteRelief(DLG.nom, x + 26 + nw / 2, ny + 22, 26, 1);
    }
    wrapText(DLG.pages[DLG.page], x + 34, y + 44, w - 68, DLG_TAILLE, INK, DLG_LIGNE, (int)DLG.chars, 1);
    int fini = DLG.chars >= utf8len(DLG.pages[DLG.page]);
    if (fini && DLG.nch && DLG.page == DLG.np - 1) {
        int cw; float cx = dlgChoixX(&cw), cy = DH - 222 - (h - 170) - DLG.nch * 62.f;
        panel(cx, cy, (float)cw, DLG.nch * 62.f + 16, 20);
        for (int i = 0; i < DLG.nch; i++) {
            float yy = cy + 14 + i * 62; int f = i == DLG.sel && !touchMode;
            if (f) { fillRRect(cx + 10, yy, cw - 20.f, 54, 16, HEX(0xffd9e8)); fillRRect(cx + 16, yy + 4, cw - 32.f, 4, 2, RGBA(255, 255, 255, 0.7f)); }
            if (f) { float b = sinf(gTime * 7) * 3; tri(cx + 26 + b, yy + 16, PINK, cx + 26 + b, yy + 38, PINK, cx + 42 + b, yy + 27, PINK); }
            text(DLG.ch[i], cx + 54, yy + 28, 26, INK, 0, 0, INK);
        }
    } else if (fini) { float b = sinf(gTime * 7) * 4; tri(x + w - 52, y + h - 38 + b, PINK, x + w - 28, y + h - 38 + b, PINK, x + w - 40, y + h - 22 + b, PINK); }
}

/* ---------------------------------------------------------------- les sous-écrans (« sub » d'Animone 2D) */
enum { SUB_NONE, SUB_MENU, SUB_BOUTIQUE, SUB_DUEL, SUB_ROUTE, SUB_LISTE, SUB_CPNOM, SUB_DECKNOM, SUB_CODE };
static int sub = SUB_NONE;

/* ---------------------------------------------------------------- le pavé à 4 chiffres (codeReset, codeUpdate, codeDraw) */
static struct { char code[8]; int sel, n; } CODE;
static const char CODEK[12] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', 'x', '0', 'v'};
static void codeReset(void) { memset(&CODE, 0, sizeof CODE); CODE.sel = 1; }
static void codeTouche(char k) {
    int n = (int)strlen(CODE.code);
    if (k == 'x') { if (n) CODE.code[n - 1] = 0; sfx_back(); }
    else if (k == 'v') { if (n == 4) sfx_ok(); else { sfx_back(); toast("Il faut 4 chiffres."); } }
    else if (n < 4) { CODE.code[n] = k; CODE.code[n + 1] = 0; sfx_move(); }
}
static int codeUpdate(void) {
    if (DIN.left && CODE.sel % 3 > 0) { CODE.sel--; sfx_move(); }
    if (DIN.right && CODE.sel % 3 < 2) { CODE.sel++; sfx_move(); }
    if (DIN.up && CODE.sel >= 3) { CODE.sel -= 3; sfx_move(); }
    if (DIN.down && CODE.sel < 9) { CODE.sel += 3; sfx_move(); }
    float px = W / 2.f - 171, py = 250;
    int pick = DIN.ok ? CODE.sel : -1;
    for (int i = 0; i < 12; i++) if (tapIn(px + (i % 3) * 114, py + (i / 3) * 86, 104, 76)) { CODE.sel = i; pick = i; }
    if (pick >= 0) { codeTouche(CODEK[pick]); if (CODEK[pick] == 'v' && strlen(CODE.code) == 4) return 1; }
    if (DIN.back) return -1;
    return 0;
}
static void codeDraw(const char *titre, const char *sous) {
    fillRect(0, 0, W, DH, RGBA(70, 36, 18, 0.45f));
    panel(W / 2.f - 240, 60, 480, DH - 130, 26);
    text(titre, W / 2.f, 110, 32, INK, 1, 0, INK);
    if (sous) text(sous, W / 2.f, 148, 21, DOUX, 1, 0, INK);
    int n = (int)strlen(CODE.code);
    for (int i = 0; i < 4; i++) {
        float x = W / 2.f - 118 + i * 62;
        panelCol(x, 176, 52, 58, 14, i < n ? CLAIR : HEX(0xece4ef));
        if (i < n) { char d[2] = {CODE.code[i], 0}; text(d, x + 26, 205, 34, INK, 1, 0, INK); }
    }
    float px = W / 2.f - 171, py = 250;
    for (int i = 0; i < 12; i++) {
        char lab[8]; snprintf(lab, sizeof lab, "%c", CODEK[i]);
        Col c = CODEK[i] == 'v' ? MINT : CODEK[i] == 'x' ? HEX(0xffd0d8) : CREAM;
        if (CODEK[i] == 'x') snprintf(lab, sizeof lab, "<");
        if (CODEK[i] == 'v') snprintf(lab, sizeof lab, "OK");
        button(lab, px + (i % 3) * 114, py + (i / 3) * 86, 104, 76, i == CODE.sel && !touchMode, c);
    }
}

/* ---------------------------------------------------------------- la saisie d'un mot (le clavier du système) */
static struct { char buf[100]; int cap, actif, fini; char titre[80]; } SAI;
static void saisieStart(const char *titre, const char *init, int cap) {
    memset(&SAI, 0, sizeof SAI);
    snprintf(SAI.titre, sizeof SAI.titre, "%s", titre);
    snprintf(SAI.buf, sizeof SAI.buf, "%s", init ? init : "");
    SAI.cap = cap > 0 && cap < (int)sizeof SAI.buf ? cap : (int)sizeof SAI.buf - 1;
    SAI.actif = 1;
#ifdef __SWITCH__
    SwkbdConfig kbd; SAI.fini = -1;
    if (R_SUCCEEDED(swkbdCreate(&kbd, 0))) {
        swkbdConfigMakePresetDefault(&kbd); swkbdConfigSetGuideText(&kbd, titre); swkbdConfigSetInitialText(&kbd, SAI.buf);
        swkbdConfigSetStringLenMax(&kbd, SAI.cap);
        char tmp[256] = {0}; Result rc = swkbdShow(&kbd, tmp, sizeof tmp); swkbdClose(&kbd);
        SDL_JoystickUpdate(); SDL_FlushEvent(SDL_CONTROLLERBUTTONDOWN);      /* les boutons appuyés dans le clavier de la console ne sont pas pour le jeu */
        if (R_SUCCEEDED(rc)) { snprintf(SAI.buf, sizeof SAI.buf, "%s", tmp); SAI.fini = 1; }
    }
#else
    SAISIE_ON = 1; SDL_StartTextInput();
#endif
}
static void saisieFin(void) { SAI.actif = 0; SAISIE_ON = 0; SDL_StopTextInput(); }
/* 1 = validé, -1 = annulé */
static int saisieUpdate(void) {
    if (SAI.fini) { int r = SAI.fini; saisieFin(); return r; }
    size_t l = strlen(SAI.buf);
    for (int i = 0; i < IN.ntexte; i++) { unsigned char c = (unsigned char)IN.texte[i]; if (c >= ' ' && l < (size_t)SAI.cap) { SAI.buf[l++] = (char)c; SAI.buf[l] = 0; } }
    if (IN.effacer && l > 0) { do { l--; } while (l > 0 && (SAI.buf[l] & 0xC0) == 0x80); SAI.buf[l] = 0; }
    if (DIN.ok || tapIn(W / 2.f + 20, 330, 220, 64)) { saisieFin(); return 1; }
    if (DIN.back || tapIn(W / 2.f - 240, 330, 220, 64)) { saisieFin(); return -1; }
    return 0;
}
static void saisieDraw(void) {
    fillRect(0, 0, W, DH, RGBA(70, 36, 18, 0.45f));
    panel(W / 2.f - 320, 140, 640, 280, 26);
    text(SAI.titre, W / 2.f, 196, 30, INK, 1, 0, INK);
    panelCol(W / 2.f - 270, 232, 540, 68, 16, HEX(0xffffff));
    char t[110]; snprintf(t, sizeof t, "%s%s", SAI.buf, ((int)(gTime * 2) & 1) ? "|" : "");
    float ts = 30; while (ts > 16 && textW(t, ts) > 510) ts -= 2;
    text(t, W / 2.f, 266, ts, INK, 1, 0, INK);
    button("Annuler", W / 2.f - 240, 330, 220, 64, 0, GRIS);
    button("Valider", W / 2.f + 20, 330, 220, 64, !touchMode, MINT);
}

/* ---------------------------------------------------------------- une liste à choisir ou à cocher (listeOuvrir, vivant.h d'Animone 2D) */
#define LI_MAX 240
#define LI_LIGNES 6
static struct {
    char titre[80], aide[220], ok[24]; int n, sel, haut, multi, max, retour;
    char txt[LI_MAX][80], info[LI_MAX][64]; int coche[LI_MAX], val[LI_MAX]; const Mon *mon[LI_MAX]; int obj[LI_MAX];
    void (*fin)(int choix);       /* choix : la ligne choisie, -1 si on annule, -3 si on valide une liste à cocher */
} LI;
static void listeOuvrir(const char *titre, const char *aide, int multi, int max, const char *ok, void (*fin)(int)) {
    memset(&LI, 0, sizeof LI); snprintf(LI.titre, sizeof LI.titre, "%s", titre); snprintf(LI.aide, sizeof LI.aide, "%s", aide ? aide : "");
    snprintf(LI.ok, sizeof LI.ok, "%s", ok ? ok : "Choisir"); LI.multi = multi; LI.max = max; LI.fin = fin; LI.retour = sub;
}
static int listeAjout(const char *txt, const char *info, int val, const Mon *m, int obj) {
    if (LI.n >= LI_MAX) return -1;
    int k = LI.n++; snprintf(LI.txt[k], sizeof LI.txt[k], "%s", txt); snprintf(LI.info[k], sizeof LI.info[k], "%s", info ? info : "");
    LI.val[k] = val; LI.mon[k] = m; LI.obj[k] = obj; return k;
}
static int listeCochees(void) { int n = 0; for (int i = 0; i < LI.n; i++) n += LI.coche[i]; return n; }
static void listeMontrer(void) { sub = SUB_LISTE; }
static float liX(void) { return (W - 900) / 2.f; }
static void listeFinir(int c) { void (*f)(int) = LI.fin; sub = LI.retour == SUB_LISTE ? SUB_NONE : LI.retour; if (f) f(c); }
static void listeUpdate(void) {
    int n = LI.n; float x = liX();
    if (n && DIN.up) { LI.sel = (LI.sel + n - 1) % n; sfx_move(); }
    if (n && DIN.down) { LI.sel = (LI.sel + 1) % n; sfx_move(); }
    if (LI.sel < LI.haut) LI.haut = LI.sel;
    if (LI.sel >= LI.haut + LI_LIGNES) LI.haut = LI.sel - LI_LIGNES + 1;
    if (n > LI_LIGNES) {
        if (LI.haut > 0 && tapIn(x + 820, 150, 60, 40)) { LI.haut--; if (LI.sel >= LI.haut + LI_LIGNES) LI.sel--; sfx_move(); return; }
        if (LI.haut + LI_LIGNES < n && tapIn(x + 820, 160 + LI_LIGNES * 76, 60, 40)) { LI.haut++; if (LI.sel < LI.haut) LI.sel++; sfx_move(); return; }
    }
    { int d = touchMode && n > LI_LIGNES ? glisseLignes(76 * K2) : 0;            /* au doigt : glisser fait défiler */
      if (d) { LI.haut -= d; if (LI.haut > n - LI_LIGNES) LI.haut = n - LI_LIGNES; if (LI.haut < 0) LI.haut = 0;
          if (LI.sel < LI.haut) LI.sel = LI.haut; if (LI.sel >= LI.haut + LI_LIGNES) LI.sel = LI.haut + LI_LIGNES - 1; } }
    int pick = DIN.ok && n ? LI.sel : -1;
    for (int k = 0; k < LI_LIGNES && LI.haut + k < n; k++) if (tapIn(x + 30, 160 + k * 76, 780, 68)) { int i = LI.haut + k; if (LI.sel == i || LI.multi) pick = i; else { LI.sel = i; sfx_move(); } }
    if (LI.multi && (tapIn(W - 290, DH - 96, 250, 64) || DIN.menu)) { sfx_ok(); listeFinir(-3); return; }
    if (!LI.multi && n && tapIn(W - 290, DH - 96, 250, 64)) pick = LI.sel;
    if (DIN.back || tapIn(40, DH - 96, 200, 64)) { sfx_back(); listeFinir(-1); return; }
    if (pick < 0) return;
    LI.sel = pick;
    if (LI.multi) {
        if (!LI.coche[pick] && LI.max > 0 && listeCochees() >= LI.max) { sfx_back(); char b[80]; snprintf(b, sizeof b, "%d au plus !", LI.max); toast(b); return; }
        LI.coche[pick] = !LI.coche[pick]; sfx_move(); return;
    }
    sfx_ok(); listeFinir(pick);
}
static void listeDraw(void) {
    fillRect(0, 0, W, DH, WITHA(CLAIR, 0.96f));
    float x = liX(); enTete(LI.titre, 46);
    if (LI.aide[0]) wrapText(LI.aide, x + 30, 104, 840, 21, DOUX, 26, -1, 1);
    if (!LI.n) text("Rien pour le moment.", W / 2.f, 300, 26, DOUX2, 1, 0, INK);
    for (int k = 0; k < LI_LIGNES && LI.haut + k < LI.n; k++) {
        int i = LI.haut + k; float y = 160 + k * 76; int f = i == LI.sel && !(touchMode && LI.multi);
        carteListe(x + 30, y, 780, 68, 16, f, LI.coche[i] ? SHADE(MINT, 0.3f) : f ? CLAIR : HEX(0xfff6ea));
        float tx = x + 54;
        if (LI.mon[i]) { drawEsp(LI.mon[i]->esp, x + 74, y + 64, 60, 0, 1, HEX(0xffffff)); tx = x + 118; }
        if (LI.multi) { fillRRect(x + 772, y + 20, 28, 28, 8, LI.coche[i] ? MINT : HEX(0xe6dccc)); if (LI.coche[i]) text("v", x + 786, y + 34, 22, INK, 1, 0, INK); }
        text(LI.txt[i], tx, y + 34, 25, INK, 0, 0, INK);
        if (LI.info[i][0]) text(LI.info[i], x + (LI.multi ? 760 : 796), y + 34, 20, DOUX, 2, 0, INK);
    }
    if (LI.n > LI_LIGNES) {
        char b[24]; snprintf(b, sizeof b, "%d / %d", LI.haut + 1, LI.n); text(b, x + 850, 160 + 2.5f * 76, 16, DOUX2, 1, 0, INK);
        if (LI.haut > 0) tri(x + 850, 152, INK, x + 830, 180, INK, x + 870, 180, INK);
        if (LI.haut + LI_LIGNES < LI.n) { float y = 170 + LI_LIGNES * 76; tri(x + 850, y + 26, INK, x + 830, y, INK, x + 870, y, INK); }
    }
    button("Retour", 40, DH - 96, 200, 64, 0, GRIS);
    if (LI.multi) { char b[48]; snprintf(b, sizeof b, "%s (%d)", LI.ok, listeCochees()); button(b, W - 290, DH - 96, 250, 64, !touchMode, MINT); }
    else if (LI.n) button(LI.ok, W - 290, DH - 96, 250, 64, 0, MINT);
}

/* ---------------------------------------------------------------- le NAS, comme reseau.h d'Animone 2D
   netCall : une demande qui attend la réponse ; netPousser : sans attendre ; netMode(2 ou 3, id) : on interroge sans arrêt le
   duel de cartes (2) ou l'échange de cartes (3) en cours, la dernière réponse est dans NET.combatJSON (NET.combatMaj augmente).
   Les chemins d'Animone 2D (tournoi/etat, draft/deck, combat/<id>…) vont à POST /api/jeu/cartes/<chemin> du serveur 3D,
   avec l'id et le jeton de la partie en ligne (EL). */
static char netErreur[200];
static int enLigneNAS(void) { return EN_LIGNE && EL.jeton[0]; }
static char *netCorps(const char *corps) {
    cJSON *j = corps && *corps ? cJSON_Parse(corps) : NULL; if (!j) j = cJSON_CreateObject();
    if (!cJSON_GetObjectItem(j, "id")) cJSON_AddStringToObject(j, "id", EL.id);
    if (!cJSON_GetObjectItem(j, "jeton")) cJSON_AddStringToObject(j, "jeton", EL.jeton);
    char *t = cJSON_PrintUnformatted(j); cJSON_Delete(j); return t;
}
static char *netBrut(const char *chemin, const char *corps, int delai) {
    if (!NAS.adresse[0]) nasAdresse();
    if (!NAS.adresse[0]) return NULL;
    char url[500]; snprintf(url, sizeof url, "%s/api/jeu/cartes/%s", NAS.adresse, chemin);
    char *c = netCorps(corps); unsigned char *r = httpRequete(url, c, NULL, delai); free(c);
    return (char *)r;
}
static cJSON *netCall(const char *chemin, const char *corps, int timeout) {
    char *d = netBrut(chemin, corps, timeout);
    if (!d) { snprintf(netErreur, sizeof netErreur, "Le NAS ne répond pas."); return NULL; }
    cJSON *j = cJSON_Parse(d); free(d);
    if (!j) { snprintf(netErreur, sizeof netErreur, "Réponse incompréhensible du NAS."); return NULL; }
    const char *e = cJSON_GetStringValue(cJSON_GetObjectItem(j, "erreur"));
    if (e) { snprintf(netErreur, sizeof netErreur, "%s", e); cJSON_Delete(j); return NULL; }
    netErreur[0] = 0; return j;
}
typedef struct { char chemin[96]; char *corps; } NetPousse;
static int netPousserFil(void *u) {
    NetPousse *p = (NetPousse *)u; char *d = netBrut(p->chemin, p->corps, 8); free(d); free(p->corps); free(p); return 0;
}
static void netPousser(const char *chemin, const char *corps) {
    NetPousse *p = (NetPousse *)calloc(1, sizeof *p); if (!p) return;
    snprintf(p->chemin, sizeof p->chemin, "%s", chemin); p->corps = strdup(corps ? corps : "{}");
    SDL_Thread *t = SDL_CreateThread(netPousserFil, "netPousser", p);
    if (t) SDL_DetachThread(t); else { free(p->corps); free(p); }
}
static struct { SDL_mutex *mx; int mode, combatMaj, fil; char combatId[24]; char combatJSON[65536]; } NET;
static int netModeFil(void *u) {
    (void)u;
    for (;;) {
        char ch[64]; int mode;
        SDL_LockMutex(NET.mx); mode = NET.mode; snprintf(ch, sizeof ch, "%s/%s", mode == 3 ? "troc" : "combat", NET.combatId); SDL_UnlockMutex(NET.mx);
        if (mode < 2) { SDL_LockMutex(NET.mx); NET.fil = 0; SDL_UnlockMutex(NET.mx); return 0; }
        char *d = netBrut(ch, "{}", 8);
        if (d) { SDL_LockMutex(NET.mx); if (NET.mode == mode) { snprintf(NET.combatJSON, sizeof NET.combatJSON, "%s", d); NET.combatMaj++; } SDL_UnlockMutex(NET.mx); free(d); SDL_Delay(450); }
        else SDL_Delay(1500);
    }
}
static void netMode(int mode, const char *combatId) {
    if (!NET.mx) NET.mx = SDL_CreateMutex();
    SDL_LockMutex(NET.mx);
    NET.mode = mode;
    if (combatId) snprintf(NET.combatId, sizeof NET.combatId, "%s", combatId);
    if (mode != 2) { NET.combatJSON[0] = 0; NET.combatMaj = 0; }
    int lancer = mode >= 2 && !NET.fil; if (lancer) NET.fil = 1;
    SDL_UnlockMutex(NET.mx);
    if (lancer) { SDL_Thread *t = SDL_CreateThread(netModeFil, "netMode", NULL); if (t) SDL_DetachThread(t); else NET.fil = 0; }
}
/* les autres joueurs de la carte (en_ligne.h), comme AUTRES / nautres d'Animone 2D */

#define AUTRES_NOM(i) (EL.autres[i].r.nom)
static void sauverTout(void) { sauvegarder(); }
#define autoSauver(x) sauvegarder()
#define SA_ECHANGE 0
#define hasDrap(d) aDrap(d)
#define setDrap(d) poserDrap(d)
static const char *monNom(const Mon *m) { return m->surnom[0] ? m->surnom : ESP[m->esp].nom; }
static void defiEnvoyer(int i, int genre);      /* cartes.h : inviter un joueur de la carte à un duel de cartes (3) ou un échange de cartes (4) */
