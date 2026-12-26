/* interieurs.h — des intérieurs chaleureux (demande de steve, 2026-12-22) : sols, tapis et murs avec leurs textures, lambris,
   fenêtres à rideaux, cadres et étagères aux murs, porte. Tout se règle dans contenu/interieurs3d.json (atelier → Intérieurs) :
     "sols"   : <nom du sol> → {"texture", "rep"} (la couleur reste celle du sol, couleurSolNom)
     "tapis"  : <nom du sol> → {"texture", "rep", "couleur", "bord"} : ses cases forment un seul tapis posé par terre (rond s'il est carré)
     "murs"   : <motif de maison.json> → une tenture (les murs choisis dans « Décorer »)
     "pieces" : [{"cartes": "boutique", …}], la première dont le nom de la carte commence par « cartes » habille la pièce
   Une tenture : "haut" (texture), "hautCouleur" (vide : la couleur du mur de la carte), "hautRep", "bas" (texture ; vide : pas de lambris), "basCouleur",
   "basRep", "basHauteur", "baguette" (couleur), "fenetre" / "porte" (modèles de meubles3d.json, vide : aucun), "decors" (modèles posés aux murs).
   Les modèles des murs (fenetre, fenetre-nuit, porte-interieur, cadre-mur…) sont dans meubles3d.json : page d'admin → Meubles 3D. */
#pragma once
static cJSON *INT_J; static int INT_LU;
static cJSON *intJSON(void) { if (!INT_LU) { INT_LU = 1; INT_J = lireJSON("interieurs3d.json"); } return INT_J; }
static unsigned char MUR_PLEIN[CARTE_MAX][CARTE_MAX];      /* un meuble haut sur cette case : pas de fenêtre derrière (carteCharger) */
static char MUR_NOM[24];                                   /* le motif du mur choisi dans la maison (maison.h) ; vide : la pièce de la carte */

static const char *solNomInt(char c);                      /* maison.h (SOLS_INT) */
static cJSON *solFiche(const char *liste, char c) { const char *n = solNomInt(c); return n ? cJSON_GetObjectItem(cJSON_GetObjectItem(intJSON(), liste), n) : NULL; }
/* un carré du sol, avec sa texture (u, v = les mètres de la carte) */
static void solQuad(Constr *c, float x0, float z0, float x1, float z1, float h, V3 col, const char *tex, float rep) {
    float t = tex && tex[0] ? (float)texTuile(tex) : -1; V3 n = v3(0, 1, 0), p[4] = {v3(x0, h, z1), v3(x1, h, z1), v3(x1, h, z0), v3(x0, h, z0)};
    const int o[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) { V3 q = p[o[i]]; cPointT(c, q, n, col, 0, q.x * rep, q.z * rep, t); }
}
/* le sol d'une case de tapis : celui de la pièce, dessous (le plus courant hors tapis) ; 0 : toute la pièce est un tapis (moquette) */
static char INT_FOND;
static void interieurSolPreparer(void) {
    int nb[128] = {0}, best = 0; INT_FOND = 0;
    for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) { int c = C.sol[y][x] & 127; if (c != 'B' && !solFiche("tapis", (char)c) && ++nb[c] > best) { best = nb[c]; INT_FOND = (char)c; } }
    if (best * 4 < C.L * C.H) INT_FOND = 0;
}
static void interieurSolCase(Constr *c, int x, int y, float h) {
    char s = C.sol[y][x]; if (INT_FOND && (s == 'B' || solFiche("tapis", s))) s = INT_FOND;
    V3 col = couleurSol(s); if (s == 'J' && ((x + y) & 1)) col = vmul(col, .5f);
    cJSON *f = solFiche("sols", s); solQuad(c, x, y, x + 1, y + 1, h, col, jstr(f, "texture", ""), (float)jnum(f, "rep", 1));
}
/* les tapis : chaque groupe de cases de tapis (même en diagonale : le tapis passe sous la table) devient un seul grand tapis, un peu épais */
static void interieurTapis(Constr *c) {
    static unsigned char vu[CARTE_MAX][CARTE_MAX]; memset(vu, 0, sizeof vu); if (!INT_FOND) return;
    for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) {
        cJSON *f = vu[y][x] ? NULL : solFiche("tapis", C.sol[y][x]); if (!f && C.sol[y][x] != 'B') continue;
        if (C.sol[y][x] == 'B') { float h = hauteurSol(x + .5f, y + .5f); cJSON *p = cJSON_GetObjectItem(intJSON(), "paillasson");       /* le paillasson de la porte */
            CTEX = (float)texTuile(jstr(p, "texture", "tricot")); CREP = (float)jnum(p, "rep", 2);
            cBoite(c, transfo(v3(x + .5f, h + .015f, y + .62f), v3(0, 0, 0), v3(.4f, .018f, .26f)), couleurHex(jstr(p, "couleur", "#c89a66")), 0); texFin();
            cBoite(c, transfo(v3(x + .5f, h + .01f, y + .62f), v3(0, 0, 0), v3(.44f, .012f, .3f)), couleurHex(jstr(p, "bord", "#8a5a3a")), 0); continue; }
        int x0 = x, x1 = x, y0 = y, y1 = y, n = 0, tete = 0; static short file[CARTE_MAX * CARTE_MAX][2]; char s = C.sol[y][x];
        file[n][0] = (short)x; file[n++][1] = (short)y; vu[y][x] = 1;
        while (tete < n) { int a = file[tete][0], b = file[tete++][1]; if (a < x0) x0 = a; if (a > x1) x1 = a; if (b < y0) y0 = b; if (b > y1) y1 = b;
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int u = a + dx, v = b + dy;
                if (u >= 0 && v >= 0 && u < C.L && v < C.H && !vu[v][u] && C.sol[v][u] == s) { vu[v][u] = 1; file[n][0] = (short)u; file[n++][1] = (short)v; } } }
        V3 col = couleurHex(jstr(f, "couleur", "#ffffff")), bord = couleurHex(jstr(f, "bord", "#c86a5a")); float rep = (float)jnum(f, "rep", .5), h = hauteurSol(x + .5f, y + .5f);
        float cx = (x0 + x1 + 1) / 2.f, cz = (y0 + y1 + 1) / 2.f, rx = (x1 - x0 + 1) / 2.f - .06f, rz = (y1 - y0 + 1) / 2.f - .06f, tex = (float)texTuile(jstr(f, "texture", "")), fr = (float)texTuile("frange");
        if (x1 - x0 == y1 - y0 && x1 > x0) {            /* rond, avec un bourrelet */
            cTronc(c, transfo(v3(cx, h + .015f, cz), v3(0, 0, 0), v3(1, .03f, 1)), rx, rx - .02f, bord, 0, 28);
            CTEX = tex; CREP = rep; cTronc(c, transfo(v3(cx, h + .024f, cz), v3(0, 0, 0), v3(1, .03f, 1)), rx - .1f, rx - .11f, col, 0, 28); texFin();
        } else {
            cBoite(c, transfo(v3(cx, h + .015f, cz), v3(0, 0, 0), v3(rx, .015f, rz)), bord, 0);
            CTEX = tex; CREP = rep; cBoite(c, transfo(v3(cx, h + .024f, cz), v3(0, 0, 0), v3(rx - .09f, .015f, rz - .09f)), col, 0);
            int long_x = rx > rz; CTEX = fr; CREP = 1;                                          /* les franges, aux deux bouts */
            for (int k = -1; k <= 1; k += 2) cBoite(c, long_x ? transfo(v3(cx + k * (rx + .04f), h + .012f, cz), v3(0, 90, 0), v3(rz - .02f, .004f, .05f)) : transfo(v3(cx, h + .012f, cz + k * (rz + .04f)), v3(0, 0, 0), v3(rx - .02f, .004f, .05f)), v3(1, 1, 1), 0);
            texFin(); } }
}

/* ---------------------------------------------------------------- les murs */
static cJSON *intTenture(void) {
    cJSON *j = intJSON(), *p;
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(j, "pieces")) { const char *n = jstr(p, "cartes", ""); if (cJSON_IsTrue(cJSON_GetObjectItem(p, "toujours")) && !strncmp(C.id, n, strlen(n))) return p; }      /* (la véranda garde ses vitres, quel que soit le papier peint choisi) */
    if (C.maison && MUR_NOM[0] && (p = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "murs"), MUR_NOM))) return p;
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(j, "pieces")) { const char *n = jstr(p, "cartes", ""); if (!strncmp(C.id, n, strlen(n))) return p; }
    return NULL;
}
static V3 intCoul(cJSON *t, const char *cle, V3 def) { const char *s = jstr(t, cle, ""); return s[0] == '#' ? couleurHex(s) : def; }
/* un modèle de meubles3d.json posé contre le mur k, à la case i (origine : au pied du mur, face à la pièce) */
static void murPoser(Constr *c, int k, float i, const char *modele) {
    cJSON *m = meubleJSON(modele); if (!m) return;
    const float ax[4] = {0, PI, PI / 2, -PI / 2}; V3 p = k == 0 ? v3(i, 0, 0) : k == 1 ? v3(i, 0, (float)C.H) : k == 2 ? v3(0, 0, i) : v3((float)C.L, 0, i);
    M4 garde = MB; MB = m4mul(m4trans(p), m4rotY(ax[k])); ANIM_MODE = 1; ANIM_MUR = (short)k; meubleFormes(c, m); ANIM_MODE = 0; ANIM_MUR = -1; MB = garde;
}
static float MUR_PAN;                                      /* la demi-largeur du plus petit pan de mur (étape 97 : aucun pan vide, comme celui du dessus des portes) */
static void construireMurs(void) {
    MUR_PAN = 99;
    cJSON *t = intTenture(); const char *haut = jstr(t, "haut", ""), *bas = jstr(t, "bas", ""), *porteM = jstr(t, "porte", ""), *fen = jstr(t, "fenetre", ""); char nuit[48];
    if (estNuit()) { snprintf(nuit, sizeof nuit, "%s-nuit", fen); if (fen[0] && meubleJSON(nuit)) fen = nuit; }
    V3 cHaut = intCoul(t, "hautCouleur", C.maison && MUR_NOM[0] ? C.mur : vlerp(C.mur, couleurHex("#fff0d8"), .4f)), cBas = intCoul(t, "basCouleur", C.murMotif ? C.mur2 : vmul(C.mur, .9f)), baguette = intCoul(t, "baguette", vmul(cBas, .85f)), plinthe = vmul(baguette, .82f);
    float yb = bas[0] ? (float)jnum(t, "basHauteur", .72) : .12f, rh = (float)jnum(t, "hautRep", 1), rb = (float)jnum(t, "basRep", 1);
    int pas = (int)jnum(t, "fenetrePas", 3);      /* une fenêtre toutes les combien de cases */
    cJSON *deco = cJSON_GetObjectItem(t, "decors"); int nd = cJSON_GetArraySize(deco);
    for (int k = 0; k < 4; k++) {
        Constr c = {0}; int n = k < 2 ? C.L : C.H, depuis = 2; float e = k == 0 || k == 2 ? -.1f : (k == 1 ? C.H : C.L) + .1f;
        #define PAN(a0, a1, y0, y1, col, tex, rep, ep) do { float l_ = ((a1) - (a0)) / 2.f, m_ = ((a1) + (a0)) / 2.f; MUR_PAN = fminf(MUR_PAN, l_); CTEX = (tex)[0] ? (float)texTuile(tex) : -1; CREP = rep; \
            cBoite(&c, k < 2 ? transfo(v3(m_, ((y0) + (y1)) / 2, e), v3(0, 0, 0), v3(l_, ((y1) - (y0)) / 2, .1f + (ep))) : transfo(v3(e, ((y0) + (y1)) / 2, m_), v3(0, 90, 0), v3(l_, ((y1) - (y0)) / 2, .1f + (ep))), col, 0); texFin(); } while (0)
        float a0 = -.2f, a1 = n + .2f; PAN(a0, a1, 2.1f, 2.24f, baguette, "", 1, .025f);
        for (int i = 0; i <= n; i++) {            /* de longs pans de mur, coupés par les portes */
            if (i < n && !estPorte(k, i)) continue;
            a1 = i < n ? i : n + .2f;
            if (a1 > a0) { PAN(a0, a1, -.4f, .12f, plinthe, "", 1, .03f); PAN(a0, a1, yb, 2.1f, cHaut, haut, rh, 0);
                if (bas[0]) { PAN(a0, a1, .12f, yb, cBas, bas, rb, .012f); PAN(a0, a1, yb, yb + .06f, baguette, "", 1, .035f); } }
            if (i < n) { PAN(i, i + 1, 1.5f, 2.1f, cHaut, haut, rh, 0); if (porteM[0]) murPoser(&c, k, i + .5f, porteM); a0 = i + 1; }
        }
        #undef PAN
        for (int i = 0; i < n && k != 1; i++) {   /* les fenêtres et ce qui est accroché (le mur du bas est presque toujours caché : rien dessus) */
            if (estPorte(k, i)) { depuis = 0; continue; }
            depuis++; int x = k < 2 ? i : (k == 2 ? 0 : C.L - 1), y = k < 2 ? (k == 0 ? 0 : C.H - 1) : i; float a = i + .5f;
            if (MUR_PLEIN[y][x] || i == 0 || i == n - 1 || estPorte(k, i + 1)) continue;
            if (fen[0] && depuis >= pas - 1) { if (!estNuit()) lumDebut(fen, k < 2 ? v3(a, 0, e) : v3(e, 0, a), 0, 0);      /* le jour entre par la fenêtre */
                murPoser(&c, k, a, fen); lumFin(); depuis = -1; }
            else if (nd && depuis >= 1 && hachef(i, k, C.L + C.H) < .75f) { const char *d = cJSON_GetStringValue(cJSON_GetArrayItem(deco, (int)(hachef(i, k, 3) * nd) % nd)); if (d) murPoser(&c, k, a, d); }
        }
        C.murs[k] = envoyer(&c);
    }
}

/* ---------------------------------------------------------------- les enseignes des bâtiments : le modèle « enseigne-<sorte> » de decors3d.json,
   accroché au point « enseigne » de la fiche du bâtiment. La sorte : « enseigne » du bâtiment sur la carte (atelier → Cartes ; « - » : aucune), sinon ce qu'il y a derrière la porte. */
static const char *enseigneDe(cJSON *carte, cJSON *b) {
    static const char *T[][2] = {{"boutique", "boutique"}, {"nid-", "nid"}, {"arene-", "arene"}, {"laboratoire", "labo"}, {"salle-", "jeux"}, {"serre-", "serre"}, {"maison-the", "the"}, {"chalet-olaf", "boutique"}, {"club-cartes", "cartes"}, {"chez-", "maison"}};
    const char *e = jstr(b, "enseigne", ""), *t = jstr(b, "type", ""); if (e[0]) return strcmp(e, "-") ? e : "";
    int x = (int)jnum(b, "x", 0), y = (int)jnum(b, "y", 0); cJSON *p;
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(carte, "passages")) { int dx = (int)jnum(p, "x", 0) - x, dy = (int)jnum(p, "y", 0) - y; if (abs(dx) > 1 || dy < 1 || dy > 3) continue;
        const char *c = jstr(p, "carte", ""); for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strncmp(c, T[i][0], strlen(T[i][0]))) return T[i][1]; }
    return !strcmp(t, "gare") ? "gare" : !strcmp(t, "auberge") ? "auberge" : !strcmp(t, "arene") ? "arene" : !strcmp(t, "boutique") ? "boutique" : "";
}
/* juste après le dessin du bâtiment : MB est encore son repère */
static void enseignePoser(Constr *c, cJSON *carte, cJSON *b) {
    const char *s = enseigneDe(carte, b), *type = jstr(b, "type", ""); if (!s[0]) return;
    char n[48]; snprintf(n, sizeof n, "enseigne-%s", s); cJSON *m = decorJSON(n), *f = decorJSON(type); if (!m) return;
    if (!f) { snprintf(n, sizeof n, "%s", type); char *q = strrchr(n, '-'); if (q) *q = 0; f = decorJSON(n); }       /* « chateau-16 » */
    if (cJSON_GetArraySize(cJSON_GetObjectItem(f, "enseigne")) < 3) return;
    M4 garde = MB; MB = m4mul(MB, m4trans(jv3(f, "enseigne", v3(0, 1.4f, 1.3f)))); meubleFormes(c, m); MB = garde;
}
