/* decors.h — les sols, décors et bâtiments des cartes de la Vallée, dessinés en 3D d'après leur nom
   (les noms des jeux de tuiles d'Animone 2D : tuiles/sol.tsj, decor.tsj, batiments.tsj, entrees.tsj).
   Tout est fait de formes simples (cSphere, cTronc, cBoite) assemblées dans les blocs de terrain (carte.h).
   Un nom inconnu reçoit une forme de repli : un rocher s'il bloque, une touffe sinon. */

/* l'angle choisi dans l'éditeur de cartes de l'atelier (« angle » en degrés d'un décor ou d'un bâtiment, demande de steve
   2026-12-14) ; DECOR_SANS_ANGLE : le décor tourne comme avant (« tourner », « aligner », dos au mur pour un meuble) */
#define DECOR_SANS_ANGLE -1000.f
static float DECOR_ANGLE = DECOR_SANS_ANGLE;
/* le sol : un caractère par nom de tuile (le même tableau que SOL_CAR dans tools/convertir_cartes.py) */
static int solEau(char c) { return c == '~' || c == 'm' || c == 'w' || c == 'W'; }
static V3 couleurSolNom(char c) {
    switch (c) {
    case ',': return couleurHex("#86c95a");  case '=': return couleurHex("#d9b571");  case ':': return couleurHex("#ecd69c");
    case '~': return couleurHex("#3d7fb8");  case '#': return couleurHex("#bdb6a8");  case 'f': return couleurHex("#4e9a3e");
    case 't': return couleurHex("#9a7448");  case 'p': return couleurHex("#a8794a");  case 'g': return couleurHex("#6f6a73");
    case 'c': return couleurHex("#9a8fc4");  case 'm': return couleurHex("#2f74b8");  case 'n': return couleurHex("#f2f6fa");
    case 'i': return couleurHex("#bfe3f2");  case 'd': return couleurHex("#e8c98a");  case 'P': return couleurHex("#b3a998");
    case 'r': return couleurHex("#b8673e");  case 'v': return couleurHex("#4a3f3d");  case 'l': return couleurHex("#ff6a1f");
    case 'M': return couleurHex("#5f7a4a");  case 'o': return couleurHex("#5c9a48");  case 'z': return couleurHex("#e3d6b8");
    case 'w': return couleurHex("#4f6f5a");  case 'h': return couleurHex("#9ccf6a");  case 'S': return couleurHex("#6f6a66");
    case 'x': return couleurHex("#8f99a3");  case 'u': return couleurHex("#9a5a34");  case 'e': return couleurHex("#7a7470");
    case 'k': return couleurHex("#a8a05a");  case 'T': return couleurHex("#3f342e");  case 'W': return couleurHex("#2a3f52");
    case 'N': return couleurHex("#5a4f8a");  case 'O': return couleurHex("#3f4f36");  case 'R': return couleurHex("#7a6a5a");
    /* les sols des intérieurs */
    case 'a': return couleurHex("#c08a52");  case 'b': return couleurHex("#dcb07a");  case 'j': return couleurHex("#e8e4dc");
    case 'q': return couleurHex("#a8c8e0");  case 's': return couleurHex("#e89ab4");  case 'y': return couleurHex("#6a8fd0");
    case 'A': return couleurHex("#6ab06a");  case 'B': return couleurHex("#a87a4a");  case 'C': return couleurHex("#d8cc8a");
    case 'D': return couleurHex("#a8a29a");  case 'E': return couleurHex("#7a4f30");  case 'F': return couleurHex("#efeae4");
    case 'G': return couleurHex("#b8916a");  case 'H': return couleurHex("#efe4d0");  case 'I': return couleurHex("#8a3f2a");
    case 'J': return couleurHex("#d8d4cc");  case 'K': return couleurHex("#8ac0a0");  case 'L': return couleurHex("#9a9a9e");
    case 'Q': return couleurHex("#8a6ab0");  case 'U': return couleurHex("#c8704a");  case 'V': return couleurHex("#c83a3a");
    case 'Y': return couleurHex("#f4ecff");     /* la moquette des salles d'arcade : ses couleurs sont dans la texture */
    default: return couleurHex("#7cc24f");
    }
}

/* ---- des pièces réutilisées ---- */
static void dArbreRond(Constr *c, V3 p, int x, int y, V3 tronc, V3 f1, V3 f2, V3 f3, float taille) {
    float k = (0.9f + hachef(x, y, 1) * 0.3f) * taille, r = hachef(x, y, 2) * 360;
    M4 b = m4mul(m4trans(p), m4mul(m4rotY(r * PI / 180), m4echelle(v3(k, k, k))));
    cTronc(c, m4mul(b, transfo(v3(0, .45f, 0), v3(0, 0, 0), v3(1, .9f, 1))), .13f, .09f, tronc, 0, 6);
    cSphere(c, m4mul(b, transfo(v3(0, 1.15f, 0), v3(0, 0, 0), v3(.5f, .45f, .5f))), f1, 0, 7, 4);
    cSphere(c, m4mul(b, transfo(v3(.28f, .95f, .1f), v3(0, 0, 0), v3(.34f, .3f, .34f))), f2, 0, 6, 4);
    cSphere(c, m4mul(b, transfo(v3(-.26f, 1.0f, -.12f), v3(0, 0, 0), v3(.36f, .32f, .36f))), f3, 0, 6, 4);
}
static void dPalmier(Constr *c, V3 p, int x, int y, float h) {
    float a = hachef(x, y, 3) * 360;
    M4 b = m4mul(m4trans(p), m4rotY(a * PI / 180));
    for (int i = 0; i < 4; i++) cTronc(c, m4mul(b, transfo(v3(i * .04f, .25f + i * .42f * h, 0), v3(0, 0, -4), v3(1, .42f * h, 1))), .1f - i * .01f, .09f - i * .01f, couleurHex(i & 1 ? "#a07a4a" : "#8a6a3e"), 0, 6);
    V3 haut = v3(.16f, .1f + 1.7f * h, 0);
    for (int i = 0; i < 6; i++) cSphere(c, m4mul(b, transfo(vadd(haut, v3(cosf(i * 1.05f) * .4f, -.05f, sinf(i * 1.05f) * .4f)), v3(0, -i * 60.f, 25), v3(.5f, .05f, .14f))), couleurHex(i & 1 ? "#4f9a34" : "#62b040"), 0, 6, 3);
}
static void dRocher(Constr *c, V3 p, int x, int y, V3 col, float t) {
    cSphere(c, transfo(vadd(p, v3(0, .18f * t, 0)), v3(0, hachef(x, y, 3) * 90, 10), v3(.4f * t, .3f * t, .34f * t)), varier(col, x, y, .15f), 0, 6, 4);
}
static void dTouffe(Constr *c, V3 p, int x, int y, V3 v1, V3 v2, int n, float hmin, float hvar) {
    for (int i = 0; i < n; i++) {
        float ox = hachef(x, y, 10 + i) - .5f, oz = hachef(x, y, 30 + i) - .5f, h = hmin + hachef(x, y, 50 + i) * hvar;
        cTronc(c, transfo(vadd(p, v3(ox * .85f, h / 2, oz * .85f)), v3((hachef(x, y, 70 + i) - .5f) * 30, 0, (hachef(x, y, 90 + i) - .5f) * 30), v3(1, h, 1)), .08f, 0, i & 1 ? v1 : v2, 0, 4);
    }
}
static void dFleurs(Constr *c, V3 p, int x, int y, V3 col, int n, float h) {
    for (int i = 0; i < n; i++) {
        float ox = (hachef(x, y, 10 + i) - .5f) * .8f, oz = (hachef(x, y, 30 + i) - .5f) * .8f;
        cTronc(c, transfo(vadd(p, v3(ox, h / 2, oz)), v3(0, 0, 0), v3(1, h, 1)), .015f, .015f, couleurHex("#3f8f2f"), 0, 4);
        cSphere(c, transfo(vadd(p, v3(ox, h + .02f, oz)), v3(0, 0, 0), v3(.07f, .045f, .07f)), col, 0, 6, 3);
    }
}
static void dLampe(Constr *c, V3 p, V3 pied, V3 lumiere, float h) {
    cTronc(c, transfo(vadd(p, v3(0, h / 2, 0)), v3(0, 0, 0), v3(1, h, 1)), .05f, .04f, pied, 0, 6);
    cSphere(c, transfo(vadd(p, v3(0, h + .08f, 0)), v3(0, 0, 0), v3(.13f, .15f, .13f)), lumiere, 1, 8, 5);
}

/* ---- un décor d'après son nom ; renvoie 0 s'il ne le connaît pas ---- */
static int decorJSONDessiner(Constr *c, const char *t, V3 p, int x, int y, int lelongX);
static int decorNom(Constr *c, const char *t, V3 p, int x, int y, int bloque) {
    if (decorJSONDessiner(c, t, p, x, y, 1)) return 1;
    V3 bois = couleurHex("#7a4a26");
    if (!strcmp(t, "cerisier")) dArbreRond(c, p, x, y, couleurHex("#6b3a2a"), couleurHex("#f6b3cd"), couleurHex("#ef9cbf"), couleurHex("#ffd0e0"), 1.05f);
    else if (!strcmp(t, "arbre-fruitier")) {
        dArbreRond(c, p, x, y, bois, couleurHex("#5aa83c"), couleurHex("#4c9634"), couleurHex("#6cbb45"), 1);
        for (int i = 0; i < 4; i++) cSphere(c, transfo(vadd(p, v3(cosf(i * 1.6f) * .4f, 1.0f + hachef(x, y, i) * .3f, sinf(i * 1.6f) * .4f)), v3(0, 0, 0), v3(.07f, .07f, .07f)), couleurHex("#e8453a"), 0, 6, 4);
    } else if (!strcmp(t, "arbre-a-bonbons")) dArbreRond(c, p, x, y, couleurHex("#f2e6d0"), couleurHex("#ff9ad0"), couleurHex("#9ad8ff"), couleurHex("#fff09a"), 1);
    else if (!strcmp(t, "saule")) {
        dArbreRond(c, p, x, y, couleurHex("#6b4a2a"), couleurHex("#7fb84a"), couleurHex("#6aa83c"), couleurHex("#8fc85a"), 1.1f);
        for (int i = 0; i < 6; i++) cTronc(c, transfo(vadd(p, v3(cosf(i * 1.05f) * .5f, .75f, sinf(i * 1.05f) * .5f)), v3(0, 0, 0), v3(1, .7f, 1)), .06f, .1f, couleurHex("#8fc85a"), 0, 4);
    } else if (!strcmp(t, "arbre-mort")) {
        cTronc(c, transfo(vadd(p, v3(0, .6f, 0)), v3(0, 0, 4), v3(1, 1.2f, 1)), .12f, .05f, couleurHex("#5a4a3e"), 0, 6);
        for (int i = 0; i < 3; i++) cTronc(c, transfo(vadd(p, v3(cosf(i * 2.1f) * .2f, 1.0f + i * .12f, sinf(i * 2.1f) * .2f)), v3(sinf(i * 2.1f) * 40, 0, cosf(i * 2.1f) * -40), v3(1, .5f, 1)), .04f, .015f, couleurHex("#5a4a3e"), 0, 4);
    } else if (!strcmp(t, "sapin-enneige")) {
        float k = 0.85f + hachef(x, y, 1) * 0.35f; M4 b = m4mul(m4trans(p), m4echelle(v3(k, k, k)));
        cTronc(c, m4mul(b, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(1, .4f, 1))), .1f, .08f, couleurHex("#6b4022"), 0, 6);
        for (int i = 0; i < 3; i++) {
            cTronc(c, m4mul(b, transfo(v3(0, .65f + i * .38f, 0), v3(0, i * 20.f, 0), v3(1, .6f, 1))), .48f - i * .12f, 0, couleurHex("#2f6a46"), 0, 7);
            cTronc(c, m4mul(b, transfo(v3(0, .8f + i * .38f, 0), v3(0, i * 20.f, 0), v3(1, .3f, 1))), .3f - i * .08f, 0, couleurHex("#f4f8fb"), 0, 7);
        }
    } else if (!strcmp(t, "palmier") || !strcmp(t, "arbre-tropical")) dPalmier(c, p, x, y, !strcmp(t, "palmier") ? 1 : .8f);
    else if (!strcmp(t, "bambou")) {
        for (int i = 0; i < 4; i++) {
            float ox = (hachef(x, y, i) - .5f) * .6f, oz = (hachef(x, y, i + 4) - .5f) * .6f, h = 1.6f + hachef(x, y, i + 8) * .9f;
            cTronc(c, transfo(vadd(p, v3(ox, h / 2, oz)), v3(0, 0, 0), v3(1, h, 1)), .05f, .045f, couleurHex(i & 1 ? "#7cb84a" : "#6aa83c"), 0, 5);
            cSphere(c, transfo(vadd(p, v3(ox + .1f, h * .8f, oz)), v3(0, 0, 30), v3(.2f, .03f, .07f)), couleurHex("#5a9a34"), 0, 5, 3);
        }
    } else if (!strcmp(t, "cactus")) {
        cTronc(c, transfo(vadd(p, v3(0, .5f, 0)), v3(0, 0, 0), v3(1, 1.0f, 1)), .16f, .14f, couleurHex("#4f9a4a"), 0, 7);
        cSphere(c, transfo(vadd(p, v3(0, 1.0f, 0)), v3(0, 0, 0), v3(.14f, .1f, .14f)), couleurHex("#4f9a4a"), 0, 7, 4);
        for (int s = -1; s <= 1; s += 2) cTronc(c, transfo(vadd(p, v3(s * .22f, .65f, 0)), v3(0, 0, 0), v3(1, .35f, 1)), .07f, .07f, couleurHex("#5aa84f"), 0, 5);
        cSphere(c, transfo(vadd(p, v3(0, 1.1f, 0)), v3(0, 0, 0), v3(.06f, .05f, .06f)), couleurHex("#ff8fb0"), 0, 6, 3);
    } else if (!strcmp(t, "champignon-geant")) {
        cTronc(c, transfo(vadd(p, v3(0, .5f, 0)), v3(0, 0, 0), v3(1, 1.0f, 1)), .18f, .2f, couleurHex("#f3ead8"), 0, 8);
        cSphere(c, transfo(vadd(p, v3(0, 1.1f, 0)), v3(0, 0, 0), v3(.65f, .35f, .65f)), couleurHex("#d9473a"), 0, 10, 5);
        for (int i = 0; i < 4; i++) cSphere(c, transfo(vadd(p, v3(cosf(i * 1.6f) * .35f, 1.32f, sinf(i * 1.6f) * .35f)), v3(0, 0, 0), v3(.08f, .04f, .08f)), couleurHex("#fff6e8"), 0, 6, 3);
    } else if (!strcmp(t, "champi-lumineux")) {
        for (int i = 0; i < 3; i++) {
            V3 q = vadd(p, v3((hachef(x, y, i) - .5f) * .5f, 0, (hachef(x, y, i + 5) - .5f) * .5f));
            cTronc(c, transfo(vadd(q, v3(0, .08f, 0)), v3(0, 0, 0), v3(1, .16f, 1)), .04f, .05f, couleurHex("#e8f4ff"), 0, 5);
            cSphere(c, transfo(vadd(q, v3(0, .17f, 0)), v3(0, 0, 0), v3(.12f, .07f, .12f)), couleurHex("#7fd0ff"), 1, 7, 4);
        }
    } else if (!strcmp(t, "cristaux") || !strcmp(t, "cristal-noir") || !strcmp(t, "glacons") || !strcmp(t, "stalagmite")) {
        V3 col = couleurHex(!strcmp(t, "cristaux") ? "#b59cf0" : !strcmp(t, "cristal-noir") ? "#4a3a6a" : !strcmp(t, "glacons") ? "#cdeefa" : "#8a8078");
        float lum = !strcmp(t, "cristaux") || !strcmp(t, "cristal-noir") ? .6f : 0;
        for (int i = 0; i < 4; i++) {
            float ox = (hachef(x, y, i) - .5f) * .5f, oz = (hachef(x, y, i + 4) - .5f) * .5f, h = .5f + hachef(x, y, i + 8) * .7f;
            cTronc(c, transfo(vadd(p, v3(ox, h / 2, oz)), v3((hachef(x, y, i + 12) - .5f) * 30, 0, (hachef(x, y, i + 16) - .5f) * 30), v3(1, h, 1)), .14f, 0, i ? col : vmul(col, .85f), lum, 5);
        }
    } else if (!strcmp(t, "rocher-zen") || !strcmp(t, "rocher-noir") || !strcmp(t, "rocher-fumant")) {
        dRocher(c, p, x, y, couleurHex(!strcmp(t, "rocher-zen") ? "#a8a29a" : !strcmp(t, "rocher-noir") ? "#3f3a3a" : "#5a4a44"), 1.1f);
        if (!strcmp(t, "rocher-fumant")) cSphere(c, transfo(vadd(p, v3(0, .45f, 0)), v3(0, 0, 0), v3(.12f, .06f, .12f)), couleurHex("#ff8a3a"), 1, 6, 3);
    } else if (!strcmp(t, "colonne") || !strcmp(t, "stele") || !strcmp(t, "statue")) {
        V3 pierre = couleurHex("#d6cfc2");
        if (!strcmp(t, "colonne")) { cTronc(c, transfo(vadd(p, v3(0, .9f, 0)), v3(0, 0, 0), v3(1, 1.8f, 1)), .2f, .18f, pierre, 0, 8); cBoite(c, transfo(vadd(p, v3(0, 1.82f, 0)), v3(0, 0, 0), v3(.28f, .06f, .28f)), pierre, 0); }
        else if (!strcmp(t, "stele")) cBoite(c, transfo(vadd(p, v3(0, .55f, 0)), v3(0, 0, 0), v3(.3f, .55f, .1f)), couleurHex("#9a948a"), 0);
        else { cBoite(c, transfo(vadd(p, v3(0, .25f, 0)), v3(0, 0, 0), v3(.3f, .25f, .3f)), pierre, 0); cSphere(c, transfo(vadd(p, v3(0, .85f, 0)), v3(0, 0, 0), v3(.22f, .35f, .2f)), pierre, 0, 8, 5); cSphere(c, transfo(vadd(p, v3(0, 1.3f, 0)), v3(0, 0, 0), v3(.15f, .15f, .15f)), pierre, 0, 7, 4); }
    } else if (!strcmp(t, "lanterne-pierre")) {
        V3 pierre = couleurHex("#b8b2a6");
        cTronc(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, 0, 0), v3(1, .6f, 1)), .08f, .08f, pierre, 0, 6);
        cBoite(c, transfo(vadd(p, v3(0, .7f, 0)), v3(0, 0, 0), v3(.15f, .12f, .15f)), couleurHex("#ffd27a"), 1);
        cTronc(c, transfo(vadd(p, v3(0, .9f, 0)), v3(0, 45, 0), v3(1, .15f, 1)), .26f, 0, pierre, 0, 4);
    } else if (!strcmp(t, "lampadaire-gaz")) dLampe(c, p, couleurHex("#2a2a2a"), couleurHex("#ffb84a"), 1.4f);
    else if (!strcmp(t, "tonneau")) cTronc(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, 0, 0), v3(1, .6f, 1)), .22f, .22f, couleurHex("#9a6a3a"), 0, 8);
    else if (!strcmp(t, "caisse")) cBoite(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, hachef(x, y, 1) * 30, 0), v3(.3f, .3f, .3f)), couleurHex("#b98a52"), 0);
    else if (!strcmp(t, "puits")) {
        cTronc(c, transfo(vadd(p, v3(0, .25f, 0)), v3(0, 0, 0), v3(1, .5f, 1)), .4f, .4f, couleurHex("#a8a29a"), 0, 10);
        cTronc(c, transfo(v3(p.x, p.y + .51f, p.z), v3(0, 0, 0), v3(1, .01f, 1)), .32f, .32f, couleurHex("#2f5f8f"), 0, 10);
        for (int s = -1; s <= 1; s += 2) cBoite(c, transfo(vadd(p, v3(s * .35f, .8f, 0)), v3(0, 0, 0), v3(.04f, .35f, .04f)), bois, 0);
        cTronc(c, transfo(vadd(p, v3(0, 1.25f, 0)), v3(0, 0, 0), v3(1, .25f, 1)), .5f, 0, couleurHex("#c8553d"), 0, 4);
    } else if (!strcmp(t, "haie")) cBoite(c, transfo(vadd(p, v3(0, .35f, 0)), v3(0, 0, 0), v3(.5f, .35f, .4f)), varier(couleurHex("#3f8a34"), x, y, .1f), 0);
    else if (!strcmp(t, "ronces")) dTouffe(c, p, x, y, couleurHex("#4a3a2e"), couleurHex("#3f5a2e"), 8, .4f, .4f);
    else if (!strcmp(t, "buisson-fleuri")) {
        cSphere(c, transfo(vadd(p, v3(0, .25f, 0)), v3(0, 0, 0), v3(.38f, .3f, .38f)), couleurHex("#4f9a34"), 0, 7, 4);
        for (int i = 0; i < 5; i++) cSphere(c, transfo(vadd(p, v3(cosf(i * 1.3f) * .3f, .35f + hachef(x, y, i) * .15f, sinf(i * 1.3f) * .3f)), v3(0, 0, 0), v3(.06f, .06f, .06f)), couleurHex("#ff8fb0"), 0, 5, 3);
    } else if (!strcmp(t, "fleurs-bleues")) dFleurs(c, p, x, y, couleurHex("#6aa8f0"), 6, .16f);
    else if (!strcmp(t, "touffe-de-fleurs")) dFleurs(c, p, x, y, couleurHex(hachef(x, y, 9) < .5f ? "#f08cb4" : "#f7d04a"), 7, .2f);
    else if (!strcmp(t, "tournesols")) {
        for (int i = 0; i < 3; i++) {
            V3 q = vadd(p, v3((hachef(x, y, i) - .5f) * .6f, 0, (hachef(x, y, i + 5) - .5f) * .6f));
            cTronc(c, transfo(vadd(q, v3(0, .5f, 0)), v3(0, 0, 0), v3(1, 1.0f, 1)), .03f, .03f, couleurHex("#4f8f2f"), 0, 4);
            cSphere(c, transfo(vadd(q, v3(0, 1.02f, .03f)), v3(20, 0, 0), v3(.2f, .2f, .05f)), couleurHex("#f7c62a"), 0, 8, 3);
            cSphere(c, transfo(vadd(q, v3(0, 1.02f, .07f)), v3(20, 0, 0), v3(.09f, .09f, .03f)), couleurHex("#6a3a1a"), 0, 6, 2);
        }
    } else if (!strcmp(t, "lotus")) {
        cTronc(c, transfo(v3(p.x, -.1f, p.z), v3(0, 0, 0), v3(1, .02f, 1)), .22f, .22f, couleurHex("#4f9a34"), 0, 8);
        cSphere(c, transfo(v3(p.x, -.02f, p.z), v3(0, 0, 0), v3(.12f, .08f, .12f)), couleurHex("#ffb3d0"), 0, 7, 4);
    } else if (!strcmp(t, "roseaux") || !strcmp(t, "algues")) dTouffe(c, p, x, y, couleurHex(!strcmp(t, "algues") ? "#2f7a5a" : "#7a8a3a"), couleurHex("#5a7a2e"), 7, .6f, .5f);
    else if (!strcmp(t, "fougere") || !strcmp(t, "plante-grimpante-su") || !strcmp(t, "plante-grimpante-sur-u") || !strcmp(t, "plante-carnivore-rigol")) {
        for (int i = 0; i < 6; i++) cSphere(c, transfo(vadd(p, v3(cosf(i * 1.05f) * .2f, .2f, sinf(i * 1.05f) * .2f)), v3(0, -i * 60.f, 35), v3(.28f, .03f, .09f)), couleurHex(i & 1 ? "#3f8f2f" : "#58ad3c"), 0, 5, 3);
        if (!strcmp(t, "plante-carnivore-rigol")) cSphere(c, transfo(vadd(p, v3(0, .45f, 0)), v3(0, 0, 0), v3(.16f, .12f, .16f)), couleurHex("#d94a6a"), 0, 7, 4);
    } else if (!strcmp(t, "coquillages")) {
        for (int i = 0; i < 4; i++) cSphere(c, transfo(vadd(p, v3((hachef(x, y, i) - .5f) * .7f, .03f, (hachef(x, y, i + 4) - .5f) * .7f)), v3(0, hachef(x, y, i + 8) * 180, 0), v3(.07f, .035f, .05f)), couleurHex(i & 1 ? "#ffd8c8" : "#f4ead8"), 0, 6, 3);
    } else if (!strcmp(t, "citrouille") || !strcmp(t, "citrouille-lanterne")) {
        int lum = !strcmp(t, "citrouille-lanterne");
        cSphere(c, transfo(vadd(p, v3(0, .18f, 0)), v3(0, 0, 0), v3(.26f, .18f, .26f)), couleurHex("#f08a2a"), lum ? .5f : 0, 8, 5);
        cTronc(c, transfo(vadd(p, v3(0, .4f, 0)), v3(0, 0, 0), v3(1, .1f, 1)), .03f, .02f, couleurHex("#4f7a2f"), 0, 4);
    } else if (!strcmp(t, "bonhomme-de-neige")) {
        V3 b = couleurHex("#f4f8fb");
        cSphere(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, 0, 0), v3(.32f, .3f, .32f)), b, 0, 8, 5);
        cSphere(c, transfo(vadd(p, v3(0, .78f, 0)), v3(0, 0, 0), v3(.22f, .2f, .22f)), b, 0, 8, 5);
        cTronc(c, transfo(vadd(p, v3(0, .8f, .26f)), v3(90, 0, 0), v3(1, .14f, 1)), .035f, 0, couleurHex("#f08a2a"), 0, 5);
    } else if (!strcmp(t, "epave")) {
        cBoite(c, transfo(vadd(p, v3(0, .2f, 0)), v3(0, 30, 12), v3(.5f, .2f, .25f)), couleurHex("#6a4a2e"), 0);
        cTronc(c, transfo(vadd(p, v3(.1f, .7f, 0)), v3(0, 0, 18), v3(1, .9f, 1)), .04f, .03f, couleurHex("#5a3e26"), 0, 4);
    } else if (!strcmp(t, "grille") || !strcmp(t, "tuyau") || !strcmp(t, "engrenage-geant")) {
        V3 metal = couleurHex(!strcmp(t, "tuyau") ? "#8a6a4a" : "#6f7780");
        if (!strcmp(t, "engrenage-geant")) cTronc(c, transfo(vadd(p, v3(0, .6f, 0)), v3(90, 0, 0), v3(1, .15f, 1)), .6f, .6f, metal, 0, 12);
        else if (!strcmp(t, "tuyau")) cTronc(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, 0, 90), v3(1, 1.0f, 1)), .18f, .18f, metal, 0, 8);
        else for (int i = -2; i <= 2; i++) cBoite(c, transfo(vadd(p, v3(i * .2f, .45f, 0)), v3(0, 0, 0), v3(.025f, .45f, .025f)), metal, 0);
    } else if (!strcmp(t, "tente")) {
        cPrisme(c, transfo(vadd(p, v3(0, .4f, 0)), v3(0, 0, 0), v3(.5f, .4f, .49f)), couleurHex("#d9553d"), 0);       /* la toile */
        for (int s = -1; s <= 1; s += 2)                                                                                 /* les deux bouts */
            cPrisme(c, transfo(vadd(p, v3(0, .4f, s * .495f)), v3(0, 0, 0), v3(.5f, .4f, .005f)), couleurHex("#e8d6a8"), 0);
    } else if (!strcmp(t, "epouvantail")) {
        cBoite(c, transfo(vadd(p, v3(0, .6f, 0)), v3(0, 0, 0), v3(.04f, .6f, .04f)), bois, 0);
        cBoite(c, transfo(vadd(p, v3(0, .85f, 0)), v3(0, 0, 0), v3(.45f, .04f, .04f)), bois, 0);
        cBoite(c, transfo(vadd(p, v3(0, .8f, 0)), v3(0, 0, 0), v3(.22f, .22f, .1f)), couleurHex("#4f7dc8"), 0);
        cSphere(c, transfo(vadd(p, v3(0, 1.18f, 0)), v3(0, 0, 0), v3(.14f, .14f, .14f)), couleurHex("#e8d6a8"), 0, 7, 4);
        cTronc(c, transfo(vadd(p, v3(0, 1.32f, 0)), v3(0, 0, 0), v3(1, .2f, 1)), .26f, .0f, couleurHex("#c9a04a"), 0, 7);
    } else if (!strcmp(t, "feu-de-camp")) {
        for (int i = 0; i < 4; i++) cTronc(c, transfo(vadd(p, v3(0, .06f, 0)), v3(0, i * 45.f, 80), v3(1, .5f, 1)), .04f, .04f, bois, 0, 4);
        cTronc(c, transfo(vadd(p, v3(0, .25f, 0)), v3(0, 0, 0), v3(1, .4f, 1)), .16f, 0, couleurHex("#ff8a2a"), 1, 6);
    } else if (!strncmp(t, "escalier", 8)) cBoite(c, transfo(vadd(p, v3(0, .05f, 0)), v3(0, 0, 0), v3(.45f, .05f, .45f)), couleurHex("#b8b2a6"), 0);
    else if (!strncmp(t, "herbes-", 7) || !strncmp(t, "hautes-herbes", 13)) {
        const char *k = t + (t[0] == 'h' && t[1] == 'a' ? 13 : 6);
        V3 v1 = couleurHex("#3f8f2f"), v2 = couleurHex("#58ad3c");
        if (strstr(k, "foret")) { v1 = couleurHex("#2f6e2c"); v2 = couleurHex("#3d8a36"); }
        else if (strstr(k, "neige")) { v1 = couleurHex("#c8dcd0"); v2 = couleurHex("#e8f2ee"); }
        else if (strstr(k, "desert")) { v1 = couleurHex("#c8a85a"); v2 = couleurHex("#d9bf72"); }
        else if (strstr(k, "volcan") || strstr(k, "cendre")) { v1 = couleurHex("#5a4a3e"); v2 = couleurHex("#8a5a3a"); }
        else if (strstr(k, "mortes") || strstr(k, "rouille")) { v1 = couleurHex("#8a7a4a"); v2 = couleurHex("#a8904a"); }
        else if (strstr(k, "rares")) { v1 = couleurHex("#3f8f6f"); v2 = couleurHex("#6ac89a"); }
        dTouffe(c, p, x, y, v1, v2, 9, .45f, .3f);
    } else return 0;
    (void)bloque;
    return 1;
}
/* la forme de repli d'un décor inconnu */
static void decorRepli(Constr *c, V3 p, int x, int y, int bloque) {
    if (bloque) dRocher(c, p, x, y, couleurHex("#8a857c"), 1);
    else dTouffe(c, p, x, y, couleurHex("#3f8f2f"), couleurHex("#58ad3c"), 4, .2f, .15f);
}

/* ---- les bâtiments, d'après leur nom (3 x 3 cases) ---- */
typedef struct { const char *nom, *mur, *toit; int forme; } StyleBat;   /* forme : 0 maison, 1 tour, 2 dôme, 3 grand bâtiment, 4 bateau */
static const StyleBat STYLES_BAT[] = {
    {"maison", "#efe0c4", "#c8553d", 0}, {"nid-douillet", "#f1dfba", "#e0a83a", 0}, {"maison-verte", "#efe0c4", "#5d8a3c", 0},
    {"pagode", "#f4e8d8", "#a83a3a", 0}, {"moulin", "#f1e6d0", "#8a5a34", 1}, {"serre", "#cfeee0", "#9fe0c8", 3},
    {"phare", "#f4f4f4", "#d9473a", 1}, {"chalet", "#b98a5a", "#5a3e2e", 0}, {"maison-sable", "#e8d2a0", "#d9b571", 3},
    {"temple", "#e8e0d0", "#8a7a6a", 3}, {"chateau", "#d6d0c8", "#4f6fa8", 1}, {"cabane", "#a8794a", "#6a4a2e", 0},
    {"tour-defis", "#d6d0e8", "#6a5ac8", 1}, {"maison-champignon", "#f3ead8", "#d9473a", 2}, {"igloo", "#f4f8fb", "#dfeef6", 2},
    {"maison-arbre", "#a8794a", "#4f9a34", 0}, {"manoir", "#8a7a8a", "#4a3a5a", 3}, {"maison-moderne", "#f4f4f4", "#5a6a7a", 3},
    {"chaumiere", "#efe0c4", "#c9a85a", 0}, {"tour-magique", "#b8a8e0", "#5a3a9a", 1}, {"arene", "#e8d8c0", "#d9473a", 2},
    {"bateau", "#8a5a34", "#f4f4f4", 4}, {"usine", "#9a8a7a", "#5a5a5a", 3}, {"maison-brique", "#b8603e", "#5a3e2e", 0},
    {"maison-sombre", "#5a5068", "#3a2e40", 0}, {"tour-metal", "#8f99a3", "#5a6470", 1}, {"entrepot", "#a89a8a", "#6a7a8a", 3},
    {"chapelle", "#f0ece4", "#6a7aa8", 1}, {"gare", "#e0c8a8", "#4f6a8a", 3}, {"auberge", "#efe0c4", "#8a4a2e", 0},
    {"boutique", "#eef3f7", "#3d8fd6", 3},
};
static void batiment(Constr *c, const char *type, int cx, int cy) {
    const StyleBat *s = NULL;
    for (size_t i = 0; i < sizeof STYLES_BAT / sizeof STYLES_BAT[0]; i++) if (!strcmp(STYLES_BAT[i].nom, type)) { s = &STYLES_BAT[i]; break; }   /* le nom exact d'abord (« maison-sable » n'est pas une « maison ») */
    if (!s) for (size_t i = 0; i < sizeof STYLES_BAT / sizeof STYLES_BAT[0]; i++) if (!strncmp(type, STYLES_BAT[i].nom, strlen(STYLES_BAT[i].nom)) && type[strlen(STYLES_BAT[i].nom)] == '-') { s = &STYLES_BAT[i]; break; }
    V3 o = v3(cx + .5f, hauteurSol(cx + .5f, cy + .5f), cy + .5f);
    if (decorJSONDessiner(c, type, o, cx, cy, 1) || (s && decorJSONDessiner(c, s->nom, o, cx, cy, 1))) return;   /* contenu/decors3d.json */
    if (!s) s = &STYLES_BAT[0];
    V3 mur = couleurHex(s->mur), toit = couleurHex(s->toit);
    V3 vitre = couleurHex("#ffd98a"), porte = couleurHex("#8a5630");
    cBoite(c, transfo(vadd(o, v3(0, .05f, 0)), v3(0, 0, 0), v3(1.45f, .06f, 1.45f)), couleurHex("#cfc6b4"), 0);
    if (s->forme == 2) {                      /* dôme : igloo, maison-champignon, arène */
        cSphere(c, transfo(vadd(o, v3(0, .1f, 0)), v3(0, 0, 0), v3(1.3f, 1.3f, 1.3f)), mur, 0, 14, 8);
        if (!strcmp(type, "maison-champignon")) cSphere(c, transfo(vadd(o, v3(0, 1.5f, 0)), v3(0, 0, 0), v3(1.55f, .7f, 1.55f)), toit, 0, 14, 7);
        if (!strcmp(type, "arene")) cTronc(c, transfo(vadd(o, v3(0, 1.3f, 0)), v3(0, 0, 0), v3(1, .25f, 1)), 1.35f, 1.35f, toit, 0, 14);
        cBoite(c, transfo(vadd(o, v3(0, .4f, 1.25f)), v3(0, 0, 0), v3(.25f, .35f, .12f)), porte, 0);
        return;
    }
    if (s->forme == 4) {                      /* bateau */
        cBoite(c, transfo(vadd(o, v3(0, .35f, 0)), v3(0, 0, 0), v3(.8f, .3f, 1.4f)), mur, 0);
        cTronc(c, transfo(vadd(o, v3(0, 1.4f, 0)), v3(0, 0, 0), v3(1, 2.0f, 1)), .06f, .05f, couleurHex("#5a3e26"), 0, 6);
        cBoite(c, transfo(vadd(o, v3(0, 1.5f, .05f)), v3(0, 0, 0), v3(.03f, .6f, .7f)), toit, 0);
        return;
    }
    if (s->forme == 1) {                      /* tour : phare, moulin, château, tour magique… */
        cTronc(c, transfo(vadd(o, v3(0, 1.4f, 0)), v3(0, 0, 0), v3(1, 2.8f, 1)), .95f, .75f, mur, 0, 12);
        if (!strcmp(type, "phare")) for (int i = 0; i < 3; i++) cTronc(c, transfo(vadd(o, v3(0, .4f + i * .9f, 0)), v3(0, 0, 0), v3(1, .3f, 1)), .93f - i * .07f, .9f - i * .07f, toit, 0, 12);
        cTronc(c, transfo(vadd(o, v3(0, 3.0f, 0)), v3(0, 0, 0), v3(1, .4f, 1)), .55f, .55f, couleurHex("#ffd98a"), 1, 10);
        cTronc(c, transfo(vadd(o, v3(0, 3.6f, 0)), v3(0, 0, 0), v3(1, .9f, 1)), .85f, 0, toit, 0, 12);
        if (!strcmp(type, "moulin")) for (int i = 0; i < 4; i++) cBoite(c, transfo(vadd(o, v3(0, 2.2f, 1.0f)), v3(0, 0, i * 90.f + 20), v3(.12f, 1.1f, .02f)), couleurHex("#f4ead8"), 0);
        cBoite(c, transfo(vadd(o, v3(0, .4f, .88f)), v3(0, 0, 0), v3(.22f, .37f, .05f)), porte, 0);
        return;
    }
    int grand = s->forme == 3;
    float hm = grand ? .85f : .7f;
    cBoite(c, transfo(vadd(o, v3(0, .05f + hm, 0)), v3(0, 0, 0), v3(1.15f, hm, 1.15f)), mur, 0);
    cBoite(c, transfo(vadd(o, v3(0, .42f, 1.17f)), v3(0, 0, 0), v3(.22f, .37f, .03f)), porte, 0);
    for (int k = -1; k <= 1; k += 2) {
        cBoite(c, transfo(vadd(o, v3(k * .62f, .85f, 1.17f)), v3(0, 0, 0), v3(.2f, .17f, .03f)), vitre, 1);
        cBoite(c, transfo(vadd(o, v3(1.17f, .85f, k * .5f)), v3(0, 0, 0), v3(.03f, .17f, .2f)), vitre, 1);
    }
    if (grand) {                              /* toit plat avec un rebord coloré */
        cBoite(c, transfo(vadd(o, v3(0, .1f + 2 * hm, 0)), v3(0, 0, 0), v3(1.22f, .08f, 1.22f)), toit, 0);
        if (!strcmp(type, "serre")) cSphere(c, transfo(vadd(o, v3(0, 2 * hm, 0)), v3(0, 0, 0), v3(1.1f, .6f, 1.1f)), couleurHex("#bff0e0"), .3f, 12, 6);
        return;
    }
    float w = 1.42f, d = 1.45f, yb = .05f + 2 * hm, yt = yb + 1.03f;
    if (!strcmp(type, "pagode")) yt = yb + .7f;
    cPrisme(c, transfo(vadd(o, v3(0, (yb + yt) / 2, 0)), v3(0, 0, 0), v3(w, (yt - yb) / 2, d - .01f)), toit, 0);     /* le toit */
    for (int k = -1; k <= 1; k += 2)                                                                                  /* ses pignons */
        cPrisme(c, transfo(vadd(o, v3(0, (yb + yt) / 2, k * (d - .005f))), v3(0, 0, 0), v3(w, (yt - yb) / 2, .005f)), mur, 0);
    cBoite(c, transfo(vadd(o, v3(.6f, yt - .25f, -.5f)), v3(0, 0, 0), v3(.15f, .4f, .15f)), couleurHex("#b9a88f"), 0);
}
/* l'entrée d'une grotte, d'une mine… : une arche de rochers autour d'un trou sombre */
static void entreeGrotte(Constr *c, const char *type, int x, int y) {
    V3 p = v3(x + .5f, hauteurSol(x + .5f, y + .5f), y + .5f);
    V3 roc = couleurHex(strstr(type, "neige") ? "#dfe8ee" : strstr(type, "sable") ? "#d9b571" : strstr(type, "cristal") ? "#9a8fc4" : "#7a736a");
    for (int i = 0; i < 7; i++) {
        float a = PI * i / 6;
        cSphere(c, transfo(vadd(p, v3(cosf(a) * .8f, sinf(a) * .9f, -.2f)), v3(0, i * 40.f, 0), v3(.35f, .32f, .35f)), varier(roc, x + i, y, .15f), 0, 6, 4);
    }
    cBoite(c, transfo(vadd(p, v3(0, .45f, -.3f)), v3(0, 0, 0), v3(.6f, .45f, .1f)), couleurHex(strstr(type, "sortie") || strstr(type, "montee") ? "#fff2c8" : "#151218"), strstr(type, "sortie") || strstr(type, "montee") ? 1 : 0);
}
/* un panneau qu'on peut lire (A) */
static void panneauLisible(Constr *c, float x, float z) {
    V3 p = v3(x, hauteurSol(x, z), z);
    cBoite(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, 0, 0), v3(.05f, .3f, .05f)), couleurHex("#7a4a26"), 0);
    cBoite(c, transfo(vadd(p, v3(0, .62f, .03f)), v3(0, 0, 0), v3(.32f, .18f, .04f)), couleurHex("#c9925a"), 0);
}
/* l'ambiance d'une carte d'après son nom (« ambiance » écrit par tools/convertir_cartes.py) */
static void ambianceNom(Ambiance *a, const char *n) {
    if (!strcmp(n, "foret")) {
        a->ciel = couleurHex("#6fa0b8"); a->cielHaut = couleurHex("#1f3a5a"); a->sol = couleurHex("#2a3d2a");
        a->soleilC = couleurHex("#b8c8ff"); a->brume = couleurHex("#3f6a72"); a->brumeProche = 8; a->brumeLoin = 24; a->nuit = 1;
        a->soleil = vnorm(v3(0.3f, 0.7f, -0.5f));
    } else if (!strcmp(n, "grotte")) {
        a->ciel = couleurHex("#2a2430"); a->cielHaut = couleurHex("#0f0c14"); a->sol = couleurHex("#2a2430");
        a->soleilC = couleurHex("#c8b8ff"); a->brume = couleurHex("#1f1a26"); a->brumeProche = 6; a->brumeLoin = 20; a->nuit = 1;
    } else if (!strcmp(n, "neige")) {
        a->ciel = couleurHex("#e4eef6"); a->cielHaut = couleurHex("#9cc0de"); a->brume = couleurHex("#eef4f8"); a->brumeProche = 10; a->brumeLoin = 28;
        a->soleilC = couleurHex("#f4f8ff");
    } else if (!strcmp(n, "desert")) {
        a->ciel = couleurHex("#ffe8c0"); a->cielHaut = couleurHex("#f2b86a"); a->brume = couleurHex("#f6dfb0"); a->soleilC = couleurHex("#fff0c8");
    } else if (!strcmp(n, "volcan")) {
        a->ciel = couleurHex("#c86a4a"); a->cielHaut = couleurHex("#4a2a2a"); a->brume = couleurHex("#6a3a2e"); a->brumeProche = 8; a->brumeLoin = 26;
        a->soleilC = couleurHex("#ffb88a");
    } else if (!strcmp(n, "marais")) {
        a->ciel = couleurHex("#a8b8a0"); a->cielHaut = couleurHex("#6a7a6a"); a->brume = couleurHex("#9aa894"); a->brumeProche = 6; a->brumeLoin = 20;
    } else if (!strcmp(n, "brumefer")) {     /* les Terres de Brumefer : un ciel gris violet, une lumière pâle */
        a->ciel = couleurHex("#a8a6b8"); a->cielHaut = couleurHex("#5c5a74"); a->brume = couleurHex("#9c9aac"); a->brumeProche = 9; a->brumeLoin = 28;
        a->soleilC = couleurHex("#e0d8e4");
    } else if (!strcmp(n, "abysses")) {      /* sous la mer */
        a->ciel = couleurHex("#12406a"); a->cielHaut = couleurHex("#2a7ab0"); a->sol = couleurHex("#123048"); a->soleilC = couleurHex("#8ad0f0");
        a->brume = couleurHex("#12406a"); a->brumeProche = 5; a->brumeLoin = 20; a->nuit = 1;
    } else if (!strcmp(n, "nuages")) {
        a->ciel = couleurHex("#f4f0ff"); a->cielHaut = couleurHex("#a8c8ff"); a->brume = couleurHex("#f4f4ff"); a->brumeProche = 12; a->brumeLoin = 32;
    } else if (!strcmp(n, "mer")) {
        a->ciel = couleurHex("#c8ecff"); a->cielHaut = couleurHex("#5ab0f0"); a->brume = couleurHex("#d8f0ff");
    }
}

/* ---- les meubles des intérieurs (tuiles/interieur.tsj d'Animone 2D) ----
   Chaque meuble est construit face à +z puis tourné dos au mur le plus proche. */
static M4 MB;     /* le repère du meuble en cours */
/* tools : ANIMONE3D_MEUBLES_EXPORT=<fichier> écrit les meubles ci-dessous en formes simples (contenu/meubles3d.json) */
static cJSON *MREC;
static void mRec(const char *forme, V3 pos, V3 rot, V3 taille, float bas, float haut, const char *col, float lum, int seg) {
    cJSON *f = cJSON_CreateObject(); char hx[8]; snprintf(hx, sizeof hx, "%s", col); for (char *q = hx; *q; q++) if (*q >= 'A' && *q <= 'F') *q += 32;
    #define R4(v) (round((double)(v) * 10000) / 10000)
    double a[3] = {R4(pos.x), R4(pos.y), R4(pos.z)}, b[3] = {R4(taille.x), R4(taille.y), R4(taille.z)}, r[3] = {R4(rot.x), R4(rot.y), R4(rot.z)};
    cJSON_AddStringToObject(f, "forme", forme);
    cJSON_AddItemToObject(f, "pos", cJSON_CreateDoubleArray(a, 3)); cJSON_AddItemToObject(f, "taille", cJSON_CreateDoubleArray(b, 3));
    if (r[0] || r[1] || r[2]) cJSON_AddItemToObject(f, "rot", cJSON_CreateDoubleArray(r, 3));
    cJSON_AddStringToObject(f, "couleur", hx);
    if (lum) cJSON_AddNumberToObject(f, "lum", R4(lum));
    if (fabsf(bas - 1) > 1e-4f) cJSON_AddNumberToObject(f, "bas", R4(bas));
    if (fabsf(haut - 1) > 1e-4f) cJSON_AddNumberToObject(f, "haut", R4(haut));
    if (seg && seg != 8) cJSON_AddNumberToObject(f, "seg", seg);
    #undef R4
    cJSON_AddItemToArray(MREC, f);
}
static void mB(Constr *c, float x, float y, float z, float lx, float ly, float lz, const char *col, float lum) {
    if (MREC) { mRec("boite", v3(x, y, z), v3(0, 0, 0), v3(lx, ly, lz), 1, 1, col, lum, 0); return; }
    cBoite(c, m4mul(MB, transfo(v3(x, y, z), v3(0, 0, 0), v3(lx, ly, lz))), couleurHex(col), lum);
}
/* un tronc de cône : pos, rotation, échelle, rayons du bas et du haut (cTronc) */
static void mTr(Constr *c, V3 pos, V3 rot, V3 ech, float rb, float rh, const char *col, float lum, int seg) {
    if (MREC) { float r = rb > rh ? rb : rh; if (r <= 0) return;
        mRec("cylindre", pos, rot, v3(ech.x * r, ech.y, ech.z * r), rb / r, rh / r, col, lum, seg); return; }
    cTronc(c, m4mul(MB, transfo(pos, rot, ech)), rb, rh, couleurHex(col), lum, seg);
}
static void mT(Constr *c, float x, float y, float z, float h, float rb, float rh, const char *col, float lum) {
    mTr(c, v3(x, y + h / 2, z), v3(0, 0, 0), v3(1, h, 1), rb, rh, col, lum, 8);
}
static void mS(Constr *c, float x, float y, float z, float rx, float ry, float rz, const char *col, float lum) {
    if (MREC) { mRec("sphere", v3(x, y, z), v3(0, 0, 0), v3(rx, ry, rz), 1, 1, col, lum, 0); return; }
    cSphere(c, m4mul(MB, transfo(v3(x, y, z), v3(0, 0, 0), v3(rx, ry, rz))), couleurHex(col), lum, 8, 5);
}
static void mPieds(Constr *c, float lx, float lz, float h, const char *col) {
    for (int i = 0; i < 4; i++) mB(c, (i & 1 ? lx : -lx), h / 2, (i & 2 ? lz : -lz), .03f, h / 2, .03f, col, 0);
}

/* ---- les meubles en formes simples : contenu/meubles3d.json (page d'admin → Meubles 3D, la copie du NAS d'abord) ----
   « formes » : boite (taille = demi-côtés), sphere (taille = rayons), cylindre / cone (taille = rayon, hauteur, rayon ;
   « bas » / « haut » : rayons du bas et du haut, 1 = le rayon), pos, rot (degrés, Z·Y·X comme les Animones), couleur, lum (0 à 1 :
   brille), miroir (une copie en x → −x), seg (côtés d'un cylindre), prisme (toit, tente : taille = demi-côtés, arête en haut le long de z),
   texture (contenu/textures/<nom>.png, textures.h) et rep (répétitions par mètre). « glb » : un modèle fait dans Blender, en plus des formes. Face à +z, posé sur y = 0.
   Une sorte absente du fichier garde le dessin écrit plus bas (mobilier), une sorte inconnue partout est une caisse (maison.h). */
static cJSON *MEUBLES_J; static int MEUBLES_LU, MEUBLES_C;      /* MEUBLES_C : le dessin écrit en C (tests) */
static cJSON *meubleJSON(const char *sorte) {
    if (MREC || MEUBLES_C) return NULL;
    if (!MEUBLES_LU) { MEUBLES_LU = 1; animesOublier(); MEUBLES_J = lireJSON("meubles3d.json"); }
    cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(MEUBLES_J, "meubles")) if (!strcmp(jstr(it, "sorte", ""), sorte)) return it;
    return NULL;
}
/* la fiche d'un meuble, même pendant l'export ou le dessin en C (maison.h : « petit », « dessus ») */
static cJSON *meubleFiche(const char *sorte) {
    if (!MEUBLES_LU) { MEUBLES_LU = 1; animesOublier(); MEUBLES_J = lireJSON("meubles3d.json"); }
    cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(MEUBLES_J, "meubles")) if (!strcmp(jstr(it, "sorte", ""), sorte)) return it;
    return NULL;
}
/* un modèle .glb (fait dans Blender, importé par la page d'admin : « glb » d'un meuble ou d'un décor), ajouté à c par la
   matrice m ; ses sommets sont gardés en mémoire (lus une fois). Renvoie 0 s'il n'est pas lisible. */
typedef struct { char nom[96]; Constr c; } GlbGarde;
static GlbGarde GLBG[96]; static int GLBGN;
static int glbAjouter(Constr *c, const char *nom, M4 m) {
    GlbGarde *k = NULL;
    for (int i = 0; i < GLBGN; i++) if (!strcmp(GLBG[i].nom, nom)) k = &GLBG[i];
    if (!k) {
        if (GLBGN >= 96 || !P3) return 0;
        k = &GLBG[GLBGN++]; memset(k, 0, sizeof *k); snprintf(k->nom, sizeof k->nom, "%s", nom);
        float t = CTEX; CTEX = -1; glbLireModele(nom, &k->c); CTEX = t;
    }
    if (!k->c.n) return 0;
    float *col = COL_NOTE ? (float *)malloc(sizeof(float) * 3 * k->c.n) : NULL;     /* les collisions : l'empreinte du .glb (rendu.h) */
    for (int i = 0; i < k->c.n; i++) {
        const float *d = k->c.v + (size_t)i * VF;
        if (col) { V3 q = m4point(m, v3(d[0], d[1], d[2])); col[i * 3] = q.x; col[i * 3 + 1] = q.y; col[i * 3 + 2] = q.z; }
        V3 n = vnorm(v3(m.m[0] * d[3] + m.m[4] * d[4] + m.m[8] * d[5], m.m[1] * d[3] + m.m[5] * d[4] + m.m[9] * d[5], m.m[2] * d[3] + m.m[6] * d[4] + m.m[10] * d[5]));
        cPointT(c, m4point(m, v3(d[0], d[1], d[2])), n, v3(d[6], d[7], d[8]), d[9], d[10], d[11], d[12]);
    }
    if (col) { colNoterSommets(col, k->c.n, m4point(m, v3(0, 0, 0))); free(col); }
    return k->c.n / 3;
}
/* les variantes d'un meuble ou d'un décor (demande de steve, 2026-12-15) : « variantes » = [{"id", "nom", "formes", "glb"}, …],
   chacune avec son propre modèle (formes ou .glb) et ses propres textures / peinture. Meuble : id = un style (noel, asie…) ; un style
   sans variante garde le modèle de base, teinté (maison.h). Décor : chaque case prend au hasard le modèle de base ou une variante. */
static cJSON *varianteDe(cJSON *m, const char *id) {
    if (!m || !id || !id[0]) return NULL;
    cJSON *v; cJSON_ArrayForEach(v, cJSON_GetObjectItem(m, "variantes")) if (!strcmp(jstr(v, "id", ""), id)) return v;
    return NULL;
}
static const char *MEUBLE_VARIANTE;      /* le style du meuble que mobilier() dessine (maison.h, meubleMesh) */
/* les formes d'un décor à « relier » (haie, barrière : decorJSONDessiner) selon leur « lien » : -1 toutes,
   0 celles du centre (sans « lien »), 1 les « bras », 2 les « coin » */
static int FORMES_BRAS = -1;
/* une forme au repère base ; copie : -1 elle et son reflet (« miroir »), 0 elle seule, 1 son reflet seul */
/* pendant la pose des bâtiments d'une carte (carteCharger) : leurs petits détails (fleurs, poignées, clous…) vont à part, dessinés seulement de près (C.details) */
static Constr *DETAILS;
static void formeDessiner(Constr *c, cJSON *f, M4 base, int copie) {
    texForme(f);
    const char *forme = jstr(f, "forme", "boite");
    V3 pos = jv3(f, "pos", v3(0, 0, 0)), rot = jv3(f, "rot", v3(0, 0, 0)), t = jv3(f, "taille", v3(.1f, .1f, .1f));
    if (DETAILS && !animSorte(f)) { int rond = !strcmp(forme, "cylindre") || !strcmp(forme, "cone"); if (fmaxf(fmaxf(t.x, t.z), rond ? t.y / 2 : t.y) <= .1f) c = DETAILS; }
    V3 col = couleurHex(jstr(f, "couleur", "#888888")); float lum = (float)jnum(f, "lum", 0);
    int seg = (int)jnum(f, "seg", 8); if (seg < 3) seg = 3; if (seg > 32) seg = 32;
    for (int k = 0; k < (cJSON_IsTrue(cJSON_GetObjectItem(f, "miroir")) ? 2 : 1); k++) {
        if (copie >= 0 && k != copie) continue;
        V3 p = pos, r = rot; if (k) { p.x = -p.x; r.y = -r.y; r.z = -r.z; }
        M4 m = m4mul(base, transfo(p, r, t));
        if (!strcmp(forme, "sphere")) { int lat = (int)jnum(f, "lat", 5); cSphere(c, m, col, lum, seg, lat < 2 ? 2 : lat > 16 ? 16 : lat); }
        else if (!strcmp(forme, "cylindre") || !strcmp(forme, "cone"))
            cTronc(c, m, (float)jnum(f, "bas", 1), (float)jnum(f, "haut", !strcmp(forme, "cone") ? 0 : 1), col, lum, seg);
        else if (!strcmp(forme, "prisme")) cPrisme(c, m, col, lum);
        else cBoite(c, m, col, lum);
    }
    texFin();
}
static int meubleFormes(Constr *c, cJSON *m) {
    cJSON *f; int n = 0, anime = 0;
    const char *glb = jstr(m, "glb", "");
    if (glb[0] && !CREC && FORMES_BRAS != 1 && glbAjouter(c, glb, MB)) n++;
    cJSON_ArrayForEach(f, cJSON_GetObjectItem(m, "formes")) {
        if (FORMES_BRAS >= 0) { const char *l = jstr(f, "lien", ""); if ((!strcmp(l, "bras") ? 1 : !strcmp(l, "coin") ? 2 : 0) != FORMES_BRAS) continue; }
        n++;
        if (ANIM_MODE && FORMES_BRAS < 0) { int a = animSorte(f);           /* elle bouge : dessinée à part (anime3d.h) */
            if (a) { anime = 1; if (a < AN_FUMEE) { Constr rien = {0}; formeDessiner(&rien, f, MB, -1); free(rien.v); }   /* (son empreinte au sol et sa lumière, au repos) */
                     continue; } }
        formeDessiner(c, f, MB, -1);
    }
    if (anime && ANIM_MODE == 1) animeNoter(m, MB);
    return n;
}
/* toutes les sortes dessinées par mobilier() (pour l'export) */
static const char *MOBILIER_SORTES[] = {"lit", "lit-double", "table", "table-basse", "bureau", "bibliotheque", "bibliotheque-meuble", "etagere",
    "plante", "plante-en-pot", "bonsai", "cheminee", "poele", "comptoir", "etagere-pots", "lampe", "cuisiniere", "frigo", "machine", "armoire",
    "commode", "canape", "fauteuil", "pouf", "trone", "panier", "sacs-farine", "statue-chat", "colonne-int", "bac-plantes", "paravent",
    "lanterne-papier", "autel", "coffre-tresor", "coffre", "aquarium", "armure", "longue-vue", "cordages", "meule", "tableau", "horloge",
    "piano", "tabouret", "chaise", "coussin", "chevet", "lavabo", "evier", "baignoire", "douche", "toilettes", "miroir", "plan", "tapis", "deco"};
static int mobilier(Constr *c, const char *t, V3 p, int x, int y, int L, int H) {
    int dh = y, db = H - 1 - y, dg = x, dd = L - 1 - x, m = dh;
    float a = 0;                                     /* dos au mur du haut : face à +z */
    if (db < m) { m = db; a = PI; }
    if (dg < m) { m = dg; a = PI / 2; }
    if (dd < m) { m = dd; a = -PI / 2; }
    if (DECOR_ANGLE > DECOR_SANS_ANGLE) a = DECOR_ANGLE;
    MB = m4mul(m4trans(p), m4rotY(a));
    { cJSON *mj = meubleJSON(t); if (mj) { cJSON *v = varianteDe(mj, MEUBLE_VARIANTE); return meubleFormes(c, v ? v : mj) >= 0; } }
    const char *bois = "#a8743e", *fonce = "#6b4426";
    if (!strcmp(t, "lit") || !strcmp(t, "lit-double")) {
        float l = !strcmp(t, "lit") ? .32f : .44f;
        mB(c, 0, .18f, 0, l, .1f, .45f, bois, 0); mB(c, 0, .3f, .02f, l - .02f, .05f, .42f, "#f4f0e8", 0);
        mB(c, 0, .33f, .12f, l - .01f, .04f, .3f, "#e8789a", 0); mS(c, 0, .38f, -.32f, l * .6f, .06f, .1f, "#ffffff", 0);
        mB(c, 0, .35f, -.46f, l, .3f, .03f, fonce, 0);
    } else if (!strcmp(t, "table") || !strcmp(t, "table-basse") || !strcmp(t, "bureau")) {
        float h = !strcmp(t, "table-basse") ? .22f : .42f;
        mB(c, 0, h, 0, .42f, .03f, .32f, bois, 0); mPieds(c, .36f, .26f, h, fonce);
        if (!strcmp(t, "table")) mS(c, .1f, h + .06f, 0, .08f, .05f, .08f, "#e8453a", 0);
    } else if (!strcmp(t, "bibliotheque") || !strcmp(t, "bibliotheque-meuble") || !strcmp(t, "etagere")) {
        mB(c, 0, .6f, -.3f, .42f, .6f, .15f, fonce, 0);
        const char *livres[4] = {"#c8553d", "#3d6fa8", "#5d8a3c", "#e0a83a"};
        for (int r = 0; r < 3; r++) for (int k = 0; k < 4; k++) mB(c, -.27f + k * .18f, .3f + r * .36f, -.2f, .07f, .12f, .06f, livres[(k + r) & 3], 0);
    } else if (!strcmp(t, "plante") || !strcmp(t, "plante-en-pot") || !strcmp(t, "bonsai")) {
        int b = !strcmp(t, "bonsai");
        mT(c, 0, 0, 0, .25f, .13f, .17f, b ? "#4a5a6a" : "#c8703e", 0);
        if (b) { mT(c, 0, .25f, 0, .2f, .04f, .03f, fonce, 0); mS(c, .05f, .5f, 0, .22f, .1f, .18f, "#4f8a3a", 0); }
        else for (int i = 0; i < 4; i++) mS(c, cosf(i * 1.6f) * .1f, .4f + i * .06f, sinf(i * 1.6f) * .1f, .14f, .12f, .14f, i & 1 ? "#4f9a34" : "#62b040", 0);
    } else if (!strncmp(t, "cheminee", 8) || !strcmp(t, "poele")) {
        int poele = !strcmp(t, "poele");
        if (poele) { mT(c, 0, 0, 0, .5f, .22f, .2f, "#3a3a40", 0); mT(c, 0, .5f, 0, .9f, .05f, .05f, "#3a3a40", 0); mB(c, 0, .22f, .2f, .1f, .08f, .02f, "#ff8a2a", 1); }
        else { mB(c, 0, .5f, -.3f, .45f, .5f, .18f, "#b8a898", 0); mB(c, 0, .25f, -.12f, .22f, .2f, .02f, "#2a1a14", 0);
               mS(c, 0, .18f, -.15f, .14f, .12f, .06f, "#ff8a2a", 1); mB(c, 0, .98f, -.25f, .5f, .04f, .22f, fonce, 0); }
    } else if (!strcmp(t, "comptoir")) {
        mB(c, 0, .38f, 0, .5f, .38f, .28f, bois, 0); mB(c, 0, .78f, 0, .52f, .03f, .3f, "#e8e0d0", 0);
    } else if (!strcmp(t, "etagere-pots")) {
        mB(c, 0, .55f, -.3f, .42f, .55f, .14f, fonce, 0);
        for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) mT(c, -.25f + k * .25f, .15f + r * .35f, -.22f, .16f, .06f, .05f, k == 1 ? "#7fd0ff" : r & 1 ? "#f2a0c0" : "#a0e080", 0);
    } else if (!strcmp(t, "lampe")) {
        mT(c, 0, 0, 0, .05f, .14f, .14f, fonce, 0); mT(c, 0, .05f, 0, .7f, .025f, .025f, fonce, 0); mT(c, 0, .72f, 0, .22f, .2f, .1f, "#ffe8a0", 1);
    } else if (!strcmp(t, "cuisiniere") || !strcmp(t, "frigo") || !strcmp(t, "machine")) {
        int fr = !strcmp(t, "frigo"), ma = !strcmp(t, "machine");
        float h = fr ? .85f : .42f;
        mB(c, 0, h, -.05f, .36f, h, .3f, ma ? "#8f99a3" : "#eef0f2", 0);
        if (fr) mB(c, .28f, h * 1.2f, .26f, .02f, .12f, .02f, "#8f99a3", 0);
        else if (ma) { mB(c, 0, .55f, .26f, .2f, .14f, .02f, "#7fe0ff", 1); mS(c, -.2f, .95f, 0, .08f, .08f, .08f, "#ff5a5a", 1); }
        else { for (int k = 0; k < 2; k++) mT(c, -.15f + k * .3f, .85f, -.05f, .02f, .1f, .1f, "#3a3a40", 0); mB(c, 0, .35f, .26f, .28f, .2f, .02f, "#3a3a40", 0); }
    } else if (!strcmp(t, "armoire") || !strcmp(t, "commode")) {
        float h = !strcmp(t, "armoire") ? .85f : .4f;
        mB(c, 0, h, -.15f, .42f, h, .28f, bois, 0); mB(c, 0, h, .14f, .01f, h * .95f, .01f, fonce, 0);
        mS(c, -.06f, h, .15f, .025f, .025f, .025f, "#e0c060", 0); mS(c, .06f, h, .15f, .025f, .025f, .025f, "#e0c060", 0);
    } else if (!strcmp(t, "canape") || !strcmp(t, "fauteuil") || !strcmp(t, "pouf") || !strcmp(t, "trone")) {
        int tr = !strcmp(t, "trone"); float l = !strcmp(t, "canape") ? .45f : .25f;
        const char *tissu = tr ? "#c8443a" : !strcmp(t, "pouf") ? "#e8a03a" : "#5a7ab8";
        mB(c, 0, .18f, 0, l, .14f, .28f, tissu, 0);
        if (strcmp(t, "pouf")) { mB(c, 0, .45f + tr * .3f, -.25f, l, .3f + tr * .3f, .07f, tissu, 0); mB(c, -l, .3f, 0, .06f, .14f, .28f, tissu, 0); mB(c, l, .3f, 0, .06f, .14f, .28f, tissu, 0); }
        if (tr) mS(c, 0, 1.4f, -.25f, .12f, .1f, .05f, "#e0c060", 1);
    } else if (!strcmp(t, "panier") || !strcmp(t, "sacs-farine")) {
        int sac = !strcmp(t, "sacs-farine");
        for (int i = 0; i < (sac ? 3 : 1); i++) {
            if (sac) mS(c, -.2f + i * .2f, .18f + (i == 1) * .2f, 0, .17f, .2f, .15f, "#efe6d0", 0);
            else { mT(c, 0, 0, 0, .22f, .22f, .26f, "#c9925a", 0); mS(c, 0, .24f, 0, .2f, .06f, .2f, "#e8453a", 0); }
        }
    } else if (!strcmp(t, "statue-chat")) {
        mB(c, 0, .12f, 0, .2f, .12f, .2f, "#b8b0a0", 0); mS(c, 0, .45f, 0, .15f, .22f, .13f, "#e0c060", 0); mS(c, 0, .72f, .02f, .11f, .1f, .1f, "#e0c060", 0);
        mT(c, -.06f, .78f, 0, .08f, .04f, 0, "#e0c060", 0); mT(c, .06f, .78f, 0, .08f, .04f, 0, "#e0c060", 0);
    } else if (!strcmp(t, "colonne-int")) {
        mB(c, 0, .06f, 0, .25f, .06f, .25f, "#e8e0d0", 0); mT(c, 0, .1f, 0, 2.0f, .17f, .15f, "#efe8dc", 0); mB(c, 0, 2.14f, 0, .25f, .06f, .25f, "#e8e0d0", 0);
    } else if (!strcmp(t, "bac-plantes")) {
        mB(c, 0, .15f, 0, .42f, .15f, .2f, bois, 0);
        for (int i = 0; i < 5; i++) mS(c, -.32f + i * .16f, .36f, 0, .1f, .12f, .1f, i & 1 ? "#f08cb4" : "#4f9a34", 0);
    } else if (!strcmp(t, "paravent")) {
        for (int i = 0; i < 3; i++) mB(c, -.3f + i * .3f, .6f, (i & 1) * .06f, .15f, .6f, .015f, "#f4ead8", 0);
    } else if (!strcmp(t, "lanterne-papier")) {
        mT(c, 0, 0, 0, 1.0f, .02f, .02f, fonce, 0); mS(c, 0, 1.1f, 0, .2f, .26f, .2f, "#ff9a6a", 1);
    } else if (!strcmp(t, "autel")) {
        mB(c, 0, .3f, -.1f, .42f, .3f, .25f, "#8a3a3a", 0); mT(c, -.2f, .6f, -.1f, .2f, .04f, .04f, "#fff2c8", 0); mT(c, .2f, .6f, -.1f, .2f, .04f, .04f, "#fff2c8", 0);
        mS(c, -.2f, .84f, -.1f, .03f, .05f, .03f, "#ffb84a", 1); mS(c, .2f, .84f, -.1f, .03f, .05f, .03f, "#ffb84a", 1);
    } else if (!strcmp(t, "coffre-tresor") || !strcmp(t, "coffre")) {
        mB(c, 0, .2f, 0, .3f, .2f, .2f, bois, 0); mB(c, 0, .43f, 0, .31f, .05f, .21f, fonce, 0); mB(c, 0, .3f, .21f, .05f, .06f, .01f, "#e0c060", 0);
    } else if (!strcmp(t, "aquarium")) {
        mB(c, 0, .2f, 0, .42f, .2f, .24f, fonce, 0); mB(c, 0, .65f, 0, .4f, .25f, .22f, "#7fd0ff", .3f);
        mS(c, -.1f, .65f, .05f, .06f, .04f, .03f, "#ff8a2a", 0); mS(c, .15f, .72f, -.05f, .05f, .03f, .03f, "#ffd040", 0);
    } else if (!strcmp(t, "armure")) {
        mB(c, 0, .08f, 0, .2f, .08f, .2f, fonce, 0); mT(c, 0, .16f, 0, .6f, .13f, .16f, "#b8c0c8", 0); mS(c, 0, .95f, 0, .13f, .15f, .13f, "#b8c0c8", 0);
    } else if (!strcmp(t, "longue-vue")) {
        for (int i = 0; i < 3; i++) mTr(c, v3(cosf(i * 2.1f) * .12f, .3f, sinf(i * 2.1f) * .12f), v3(sinf(i * 2.1f) * 15, 0, -cosf(i * 2.1f) * 15), v3(1, .6f, 1), .02f, .02f, fonce, 0, 4);
        mTr(c, v3(0, .7f, .1f), v3(70, 0, 0), v3(1, .6f, 1), .07f, .05f, "#c8a040", 0, 8);
    } else if (!strcmp(t, "cordages")) {
        for (int i = 0; i < 3; i++) mT(c, -.15f + i * .15f, i * .08f, (i & 1) * .1f, .1f, .16f, .16f, "#c9a86a", 0);
    } else if (!strcmp(t, "meule")) {
        mT(c, 0, 0, 0, .3f, .32f, .32f, "#9a958c", 0); mT(c, 0, .3f, 0, .15f, .3f, .3f, "#b8b0a0", 0); mT(c, 0, .45f, 0, .4f, .03f, .03f, fonce, 0);
    } else if (!strcmp(t, "tableau")) {
        mB(c, 0, 1.2f, -.45f, .3f, .22f, .02f, "#c9925a", 0); mB(c, 0, 1.2f, -.43f, .26f, .18f, .01f, "#7fb0e0", 0); mB(c, 0, 1.12f, -.42f, .26f, .08f, .01f, "#5d8a3c", 0);
    } else if (!strcmp(t, "horloge")) {
        mB(c, 0, .8f, -.3f, .18f, .8f, .12f, fonce, 0); mT(c, 0, 1.3f, -.17f, .02f, .12f, .12f, "#f4ead8", 0);
    } else if (!strcmp(t, "piano")) {
        mB(c, 0, .5f, -.2f, .45f, .5f, .2f, "#2a2228", 0); mB(c, 0, .62f, .05f, .43f, .03f, .08f, "#f4f4f4", 0);
    } else if (!strcmp(t, "tabouret")) {
        mT(c, 0, 0, 0, .35f, .04f, .04f, fonce, 0); mT(c, 0, .35f, 0, .05f, .14f, .14f, bois, 0);
    } else if (!strcmp(t, "chaise")) {
        mB(c, 0, .26f, 0, .2f, .03f, .2f, bois, 0); mPieds(c, .17f, .17f, .26f, fonce); mB(c, 0, .5f, -.18f, .2f, .22f, .025f, bois, 0);
    } else if (!strcmp(t, "coussin")) {
        mS(c, 0, .08f, 0, .26f, .08f, .26f, "#e8789a", 0); mS(c, 0, .15f, 0, .06f, .03f, .06f, "#f4d0dc", 0);
    } else if (!strcmp(t, "chevet")) {
        mB(c, 0, .22f, -.15f, .2f, .22f, .18f, bois, 0); mS(c, .1f, .46f, -.15f, .025f, .025f, .025f, "#e0c060", 0);
        mT(c, -.06f, .44f, -.15f, .14f, .03f, .03f, fonce, 0); mT(c, -.06f, .58f, -.15f, .1f, .09f, .05f, "#ffe8a0", 1);
    } else if (!strcmp(t, "lavabo") || !strcmp(t, "evier")) {
        int ev = !strcmp(t, "evier");
        if (ev) mB(c, 0, .38f, -.1f, .42f, .38f, .28f, bois, 0); else mT(c, 0, 0, -.2f, .55f, .08f, .1f, "#eef0f2", 0);
        mB(c, 0, ev ? .78f : .6f, -.1f, ev ? .44f : .26f, .05f, ev ? .3f : .2f, "#eef0f2", 0);
        mB(c, 0, ev ? .8f : .62f, -.08f, ev ? .3f : .18f, .02f, ev ? .2f : .13f, "#8fc8e8", 0);
        mT(c, 0, ev ? .82f : .64f, -.32f, .18f, .02f, .02f, "#b8c0c8", 0);
    } else if (!strcmp(t, "baignoire")) {
        mB(c, 0, .22f, 0, .46f, .22f, .3f, "#f4f4f4", 0); mB(c, 0, .43f, 0, .4f, .02f, .24f, "#8fd0f0", .2f);
        mT(c, .4f, .44f, -.26f, .2f, .02f, .02f, "#b8c0c8", 0);
    } else if (!strcmp(t, "douche")) {
        mB(c, 0, .03f, 0, .42f, .03f, .42f, "#e8eef2", 0); mB(c, 0, .9f, -.42f, .42f, .9f, .02f, "#b0d8ec", .2f); mB(c, -.42f, .9f, 0, .02f, .9f, .42f, "#b0d8ec", .2f);
        mT(c, .2f, .06f, -.36f, 1.7f, .02f, .02f, "#b8c0c8", 0); mT(c, .2f, 1.7f, -.3f, .04f, .08f, .08f, "#b8c0c8", 0);
    } else if (!strcmp(t, "toilettes")) {
        mT(c, 0, 0, 0, .38f, .16f, .2f, "#f4f4f4", 0); mB(c, 0, .55f, -.28f, .2f, .2f, .08f, "#f4f4f4", 0); mT(c, 0, .38f, 0, .03f, .21f, .21f, "#e8e4dc", 0);
    } else if (!strcmp(t, "miroir")) {
        mB(c, 0, .8f, -.4f, .24f, .8f, .03f, bois, 0); mB(c, 0, .95f, -.36f, .2f, .55f, .01f, "#d8eef8", .35f);
    } else if (!strcmp(t, "plan")) {
        mB(c, 0, .38f, -.1f, .45f, .38f, .3f, bois, 0); mB(c, 0, .78f, -.1f, .47f, .03f, .32f, "#e8e0d0", 0);
        mS(c, -.2f, .84f, -.1f, .08f, .04f, .08f, "#e8453a", 0); mB(c, .15f, .82f, -.1f, .12f, .02f, .08f, "#c9925a", 0);
    } else if (!strcmp(t, "tapis")) {
        mB(c, 0, .015f, 0, .46f, .015f, .34f, "#c8553d", 0); mB(c, 0, .032f, 0, .36f, .005f, .24f, "#e0a83a", 0);
    } else if (!strcmp(t, "deco")) {
        mT(c, 0, 0, 0, .2f, .1f, .13f, "#5a8ac8", 0); mT(c, 0, .2f, 0, .1f, .13f, .06f, "#5a8ac8", 0);
        for (int i = 0; i < 3; i++) { mT(c, (i - 1) * .05f, .3f, 0, .2f, .01f, .01f, "#4f8a3a", 0); mS(c, (i - 1) * .07f, .52f + (i & 1) * .05f, 0, .05f, .05f, .05f, i == 1 ? "#ffd040" : "#f08cb4", 0); }
    } else return 0;
    return 1;
}
/* ANIMONE3D_MEUBLES_EXPORT=<fichier> (PC) : les meubles de mobilier() en formes simples, avec le nom de leur objet */
static int meublesExporter(const char *chemin) {
    cJSON *racine = cJSON_CreateObject(), *L = cJSON_AddArrayToObject(racine, "meubles"), *obj = lireJSON("objets.json");
    cJSON_AddStringToObject(racine, "_aide", "Les meubles en formes simples (page d'admin du NAS → Meubles 3D). Voir source/decors.h.");
    int n = 0;
    for (size_t i = 0; i < sizeof MOBILIER_SORTES / sizeof *MOBILIER_SORTES; i++) {
        Constr c = {0}; MREC = cJSON_CreateArray(); MB = m4id();
        mobilier(&c, MOBILIER_SORTES[i], v3(0, 0, 0), 1, 0, 3, 3);
        char id[48], id2[60]; snprintf(id, sizeof id, "meuble-%s", MOBILIER_SORTES[i]); snprintf(id2, sizeof id2, "%s-standard", id);
        const char *nom = NULL; cJSON *o;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(obj, "objets")) if (!nom && (!strcmp(jstr(o, "id", ""), id) || !strcmp(jstr(o, "id", ""), id2))) nom = jstr(o, "nom", NULL);
        cJSON *m = cJSON_CreateObject(); cJSON_AddStringToObject(m, "sorte", MOBILIER_SORTES[i]);
        if (nom) cJSON_AddStringToObject(m, "nom", nom);
        cJSON_AddItemToObject(m, "formes", MREC); MREC = NULL; cJSON_AddItemToArray(L, m); n++;
    }
    char *t = cJSON_Print(racine); FILE *f = fopen(chemin, "wb");
    if (f) { fputs(t, f); fputc('\n', f); fclose(f); }
    free(t); cJSON_Delete(racine); cJSON_Delete(obj);
    return f ? n : 0;
}
/* ---- les décors des cartes en formes simples : contenu/decors3d.json (page d'admin → Modèles 3D → Décors), la copie du NAS d'abord ----
   Mêmes formes que les meubles (meubleFormes), posées au centre de la case ; « tourner » : chaque case le tourne au hasard,
   « varier » : sa taille change au hasard de ± cette part (0,15 = ± 15 %) ; « aligner » : fait le long de x, tourné quand ses voisins
   du même nom sont en haut ou en bas (barrière) ; « surleau » : posé à la hauteur 0 (la surface de l'eau). Un nom absent du fichier garde son dessin écrit en C
   (decorNom, decorPiece et maison de carte.h). Les bâtiments (maison, laboratoire…) aussi : leur place sur la carte (3 x 3 cases) ne change pas. */
static cJSON *DECORS_J; static int DECORS_LU, DECORS_C;
static cJSON *decorJSON(const char *nom) {
    if (CREC || DECORS_C) return NULL;
    if (!DECORS_LU) { DECORS_LU = 1; animesOublier(); DECORS_J = lireJSON("decors3d.json"); }
    cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(DECORS_J, "decors")) if (!strcmp(jstr(it, "nom", ""), nom)) return it;
    return NULL;
}
/* le décor d'une case : d'abord sa variante « <nom>@lucioles » (bois à lucioles : les champignons brillent) ou « <nom>@foret »
   (sol de forêt : herbes plus sombres), sinon le nom seul */
static cJSON *decorJSONIci(const char *t, int x, int y) {
    char v[48]; cJSON *d = NULL;
    if (C.lucioles) { snprintf(v, sizeof v, "%s@lucioles", t); d = decorJSON(v); }
    if (!d && x >= 0 && y >= 0 && x < CARTE_MAX && y < CARTE_MAX && C.sol[y][x] == 'f') { snprintf(v, sizeof v, "%s@foret", t); d = decorJSON(v); }
    return d ? d : decorJSON(t);
}
/* les voisins du même nom d'un décor à « relier » (demande de steve, 2026-12-21 : haies et barrières avec des angles) :
   1 à droite (x + 1), 2 en haut (y - 1), 4 à gauche, 8 en bas ; en diagonale 16 en haut à droite, 32 en haut à gauche,
   64 en bas à gauche, 128 en bas à droite ; -1 : pas connus (export, essai) = seul, fait le long de x.
   Posé par decorPiece (carte.h) avant decorJSONDessiner. */
static int DECOR_LIENS = -1;
/* lelongX : un voisin du même nom à gauche ou à droite (carte.h) ; « aligner » : le décor est fait le long de x (barrière, clôture)
   et tourne d'un quart de tour quand ses voisins sont en haut ou en bas.
   « relier » : les formes de « lien » « bras » vont du centre au bord de droite de la case (x de 0 à 0,5) ; elles sont dessinées
   une fois vers chaque voisin du même nom (coins, T, croisements), les autres formes (le poteau) une fois au centre.
   Celles de « lien » « coin » remplissent le quart en haut à droite (x de 0 à 0,5, z de -0,5 à 0) ; elles sont dessinées dans
   chaque quart où les deux voisins et celui en diagonale sont du même nom (une haie de plusieurs cases d'épaisseur).
   Sans voisin, ou tourné dans l'atelier (« angle »), les bras vont à droite et à gauche. */
static int decorJSONDessiner(Constr *c, const char *t, V3 p, int x, int y, int lelongX) {
    cJSON *d = decorJSONIci(t, x, y); if (!d) return 0;
    float a = cJSON_IsTrue(cJSON_GetObjectItem(d, "tourner")) ? hachef(x, y, 61) * 2 * PI : 0;
    int relier = cJSON_IsTrue(cJSON_GetObjectItem(d, "relier"));
    if (cJSON_IsTrue(cJSON_GetObjectItem(d, "aligner")) && !lelongX && !relier) a += PI / 2;
    int liens = DECOR_LIENS;
    if (DECOR_ANGLE > DECOR_SANS_ANGLE) { a = DECOR_ANGLE; liens = -1; }
    float k = 1 + (hachef(x, y, 62) - .5f) * 2 * (float)jnum(d, "varier", 0);
    if (cJSON_IsTrue(cJSON_GetObjectItem(d, "surleau"))) p.y = 0;          /* nénuphar, lotus : à la surface de l'eau */
    M4 base = m4mul(m4trans(p), m4mul(m4rotY(a), m4echelle(v3(k, k, k))));
    MB = base;
    int nv = cJSON_GetArraySize(cJSON_GetObjectItem(d, "variantes"));     /* au hasard : le modèle de base ou une de ses variantes */
    if (nv > 0) { int i = (int)(hachef(x, y, 63) * (nv + 1)); if (i > nv) i = nv; if (i > 0) d = cJSON_GetArrayItem(cJSON_GetObjectItem(d, "variantes"), i - 1); }
    if (!relier) { meubleFormes(c, d); return 1; }
    if (liens <= 0) liens = 1 | 4;
    FORMES_BRAS = 0; meubleFormes(c, d);
    FORMES_BRAS = 1;
    for (int i = 0; i < 4; i++) if (liens & (1 << i)) { MB = m4mul(base, m4rotY(i * PI / 2)); meubleFormes(c, d); }   /* m4rotY(90°) : +x vers -z (y - 1) */
    FORMES_BRAS = 2;
    for (int i = 0; i < 4; i++) { int a1 = 1 << i, a2 = 1 << ((i + 1) & 3), dg = 16 << i;
        if ((liens & a1) && (liens & a2) && (liens & dg)) { MB = m4mul(base, m4rotY(i * PI / 2)); meubleFormes(c, d); } }
    FORMES_BRAS = -1; MB = base;
    return 1;
}
/* les noms exportés (ANIMONE3D_DECORS_EXPORT) : ceux de decorNom et de decorPiece (carte.h), sauf les meubles d'intérieur */
static const char *DECORS_NOMS[] = {"arbre", "arbre-fleuri", "sapin", "buisson", "rocher", "fleurs-roses", "fleurs-bleues", "fleurs-jaunes",
    "souche", "nenuphar", "barriere", "lampadaire", "panneau", "cerisier", "arbre-fruitier", "arbre-a-bonbons", "saule", "arbre-mort", "sapin-enneige",
    "palmier", "arbre-tropical", "bambou", "cactus", "champignon-geant", "champi-lumineux", "cristaux", "cristal-noir", "glacons", "stalagmite",
    "rocher-zen", "rocher-noir", "rocher-fumant", "colonne", "stele", "statue", "lanterne-pierre", "lampadaire-gaz", "tonneau", "caisse", "puits",
    "haie", "ronces", "buisson-fleuri", "touffe-de-fleurs", "tournesols", "lotus", "roseaux", "algues", "fougere", "plante-grimpante-sur-u",
    "plante-carnivore-rigol", "coquillages", "citrouille", "citrouille-lanterne", "bonhomme-de-neige", "epave", "grille", "tuyau",
    "engrenage-geant", "epouvantail", "feu-de-camp", "escalier-ne", "hautes-herbes", "hautes-herbes-foret", "hautes-herbes-rares",
    "herbes-desert", "herbes-neige", "herbes-volcan", "herbes", "herbes@foret", "champignons", "champignons@lucioles", "tente",
    "maison", "nid-douillet", "maison-verte", "laboratoire"};
static void maison(Constr *c, const char *type, int cx, int cy);
static void decorPiece(Constr *c, const char *t, int x, int y, char (*types)[CARTE_MAX][24]);
/* 1 : dessiné par maison() de carte.h ; 2 : par batiment() (les autres bâtiments de STYLES_BAT) */
static int estBatiment(const char *t) {
    if (!strcmp(t, "maison") || !strcmp(t, "laboratoire") || !strcmp(t, "nid-douillet") || !strcmp(t, "maison-verte")) return 1;
    for (size_t i = 0; i < sizeof STYLES_BAT / sizeof STYLES_BAT[0]; i++) if (!strcmp(STYLES_BAT[i].nom, t)) return 2;
    if (cJSON_IsTrue(cJSON_GetObjectItem(decorJSON(t), "batiment"))) return 2;     /* un bâtiment fait seulement dans decors3d.json */
    return 0;
}
/* dessine un nom de decors3d.json comme sur une carte, variante comprise (« champignons@lucioles ») : export, test */
static void decorEssai(Constr *c, const char *nom, int x, int y) {
    char base[48]; snprintf(base, sizeof base, "%s", nom); char *at = strchr(base, '@');
    int luc = C.lucioles; char sol = C.sol[y][x]; C.lucioles = 0; C.sol[y][x] = '.';
    if (at) { *at++ = 0; if (!strcmp(at, "lucioles")) C.lucioles = 1; else if (!strcmp(at, "foret")) C.sol[y][x] = 'f'; }
    int bat = estBatiment(base);
    if (bat == 1) maison(c, base, x, y); else if (bat == 2) batiment(c, base, x, y); else decorPiece(c, base, x, y, NULL);
    C.lucioles = luc; C.sol[y][x] = sol;
}
static cJSON *DREC_L; static V3 DREC_P;
/* une forme dessinée par cBoite / cTronc / cSphere → position, rotation (Z·Y·X), taille ; 0 si la matrice n'est pas de ce genre */
static void decorNoter(const char *forme, M4 m, float rb, float rt, V3 col, float lum, int seg, int lat) {
    V3 cx = v3(m.m[0], m.m[1], m.m[2]), cy = v3(m.m[4], m.m[5], m.m[6]), cz = v3(m.m[8], m.m[9], m.m[10]);
    float sx = vlen(cx), sy = vlen(cy), sz = vlen(cz);
    if (sx < 1e-6f || sy < 1e-6f || sz < 1e-6f) return;
    cx = vmul(cx, 1 / sx); cy = vmul(cy, 1 / sy); cz = vmul(cz, 1 / sz);
    if (fabsf(vdot(cx, cy)) > 1e-3f || fabsf(vdot(cx, cz)) > 1e-3f || fabsf(vdot(cy, cz)) > 1e-3f || vdot(vcross(cx, cy), cz) < 0) { CREC_AUTRE++; return; }
    /* R = Rz(c)·Ry(b)·Rx(a) ; r_ij = ligne i, colonne j */
    float r20 = cx.z, r21 = cy.z, r22 = cz.z, r10 = cx.y, r00 = cx.x;
    float b = asinf(fmaxf(-1, fminf(1, -r20))), a = atan2f(r21, r22), cc = atan2f(r10, r00);
    if (fabsf(cosf(b)) < 1e-4f) { a = atan2f(-cz.y, cy.y); cc = 0; }       /* (b = ± 90° : on met tout sur a) */
    if (fabsf(a) > PI / 2 + 1e-3f && fabsf(cc) > PI / 2 + 1e-3f)          /* la même rotation, écrite plus simplement */
        { a -= copysignf(PI, a); b = copysignf(PI, b) - b; cc -= copysignf(PI, cc); }
    V3 pos = vsub(v3(m.m[12], m.m[13], m.m[14]), DREC_P), rot = v3(a * 180 / PI, b * 180 / PI, cc * 180 / PI), t = v3(sx, sy, sz);
    float bas = 1, haut = 1;
    if (!strcmp(forme, "cylindre")) { float r = rb > rt ? rb : rt; if (r <= 0) return; t.x *= r; t.z *= r; bas = rb / r; haut = rt / r; }
    char hx[8]; snprintf(hx, sizeof hx, "#%02x%02x%02x", (int)roundf(fminf(1, fmaxf(0, col.x)) * 255), (int)roundf(fminf(1, fmaxf(0, col.y)) * 255), (int)roundf(fminf(1, fmaxf(0, col.z)) * 255));
    cJSON *sauve = MREC; MREC = DREC_L;
    mRec(forme, pos, rot, t, bas, haut, hx, lum, !strcmp(forme, "boite") || !strcmp(forme, "prisme") ? 0 : seg);
    MREC = sauve;
    if (!strcmp(forme, "sphere")) { cJSON *f = cJSON_GetArrayItem(DREC_L, cJSON_GetArraySize(DREC_L) - 1);
        if (!cJSON_GetObjectItem(f, "seg")) cJSON_AddNumberToObject(f, "seg", 8);
        if (lat != 5) cJSON_AddNumberToObject(f, "lat", lat); }
}
static int decorsExporter(const char *chemin) {
    cJSON *racine = cJSON_CreateObject(), *L = cJSON_AddArrayToObject(racine, "decors");
    int n = 0; DECORS_C = 1; C.interieur = 0; C.lucioles = 0; C.L = C.H = 16;
    size_t nn = sizeof DECORS_NOMS / sizeof *DECORS_NOMS, nb = sizeof STYLES_BAT / sizeof STYLES_BAT[0];
    for (size_t ii = 0; ii < nn + nb; ii++) {
        const char *nom = ii < nn ? DECORS_NOMS[ii] : STYLES_BAT[ii - nn].nom;
        if (ii >= nn && estBatiment(nom) == 1) continue;          /* (déjà dans DECORS_NOMS) */
        cJSON *f[2]; int autre = 0;
        for (int k = 0; k < 2; k++) {        /* deux cases : si le dessin change, le décor varie d'une case à l'autre */
            Constr c = {0}; f[k] = DREC_L = cJSON_CreateArray(); CREC_AUTRE = 0; CREC = decorNoter;
            int x = k ? 11 : 7, y = k ? 2 : 5; C.sol[y][x] = '.';
            DREC_P = v3(x + .5f, hauteurSol(x + .5f, y + .5f), y + .5f);
            if (!strcmp(nom, "nenuphar") || !strcmp(nom, "lotus")) DREC_P.y = 0;
            decorEssai(&c, nom, x, y);
            CREC = NULL; autre += CREC_AUTRE;
        }
        cJSON *g[2]; for (int k = 0; k < 2; k++) { g[k] = cJSON_Duplicate(f[k], 1); cJSON *e; cJSON_ArrayForEach(e, g[k]) cJSON_DeleteItemFromObject(e, "couleur"); }
        char *a = cJSON_PrintUnformatted(g[0]), *b = cJSON_PrintUnformatted(g[1]); int varie = strcmp(a, b) != 0;   /* (la forme, pas la couleur) */
        free(a); free(b); cJSON_Delete(g[0]); cJSON_Delete(g[1]);
        cJSON_Delete(f[1]);
        if (autre || !cJSON_GetArraySize(f[0])) { SDL_Log("décor %s : pas en formes simples, gardé en C", nom); cJSON_Delete(f[0]); continue; }
        cJSON *d = cJSON_CreateObject(); cJSON_AddStringToObject(d, "nom", nom);
        if (varie) { cJSON_AddTrueToObject(d, "tourner"); cJSON_AddNumberToObject(d, "varier", .15); }
        if (!strcmp(nom, "nenuphar") || !strcmp(nom, "lotus")) cJSON_AddTrueToObject(d, "surleau");
        if (!strcmp(nom, "barriere")) cJSON_AddTrueToObject(d, "aligner");
        if (!strncmp(nom, "fleurs-", 7) || !strncmp(nom, "champignons", 11) || !strcmp(nom, "nenuphar") || !strncmp(nom, "herbes", 6) || !strncmp(nom, "hautes-herbes", 13)) cJSON_AddTrueToObject(d, "traversable");
        cJSON_AddItemToObject(d, "formes", f[0]); cJSON_AddItemToArray(L, d); n++;
    }
    DECORS_C = 0;
    char *t = cJSON_Print(racine); FILE *fi = fopen(chemin, "wb");
    if (fi) { fputs(t, fi); fputc('\n', fi); fclose(fi); }
    free(t); cJSON_Delete(racine);
    return fi ? n : 0;
}
/* l'ambiance d'un intérieur : lumière chaude, sans brume, fond de la couleur des murs assombrie */
static void ambianceInterieur(Ambiance *a, V3 mur) {
    V3 chaud = vlerp(mur, couleurHex("#ffd8b0"), .65f);      /* une lumière de maison, chaude quel que soit le mur */
    a->ciel = vmul(chaud, .5f); a->cielHaut = vmul(chaud, .3f); a->brume = vmul(chaud, .35f);
    a->brumeProche = 30; a->brumeLoin = 60; a->nuit = 0; a->soleilC = couleurHex("#fff0dc");
    a->soleil = vnorm(v3(-0.3f, 0.9f, 0.35f));
}
