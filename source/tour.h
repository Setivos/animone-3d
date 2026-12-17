/* tour.h — la Tour des défis, comme Animone 2D (source/tour.h) : des étages fabriqués par le jeu à chaque visite
   (cartes « tour-etage-N », écrites ici au format des cartes 3D et lues par carteCharger).
   On part de l'entrée (la veilleuse, role « tour »), chaque étage est un petit labyrinthe de grotte, de forêt ou de cristaux
   avec des Animones de plus en plus forts, un coffre, et l'escalier vers l'étage suivant ; un gardien tous les 5 étages.
   Le gardien barre l'escalier : il faut le battre pour monter. Chaque gardien battu devient un palier (P.tourPalier) :
   à la visite suivante, la veilleuse propose de reprendre juste après lui. Le meilleur étage atteint est gardé (P.tourMax),
   et le NAS fait le classement des joueurs (/api/jeu/tour_classement). */
#pragma once

static unsigned tourR;
static int tourRand(int a, int b) { tourR = tourR * 1103515245u + 12345u; return a + (int)((tourR >> 8) % (unsigned)(b - a + 1)); }
static int tourNiveau(int etage) { int n = 6 + etage * 3; return n > 100 ? 100 : n; }
/* peut-on aller du départ à l'escalier ? (dec : 0 vide, 1 mur, 2 herbe) */
static int tourChemin(const unsigned char *dec, int w, int h, int sx, int sy, int ex, int ey) {
    unsigned char vu[CARTE_MAX * CARTE_MAX] = {0}; static int f[CARTE_MAX * CARTE_MAX]; int n = 0;
    f[n++] = sy * w + sx; vu[sy * w + sx] = 1;
    while (n) { int j = f[--n], x = j % w, y = j / w; if (x == ex && y == ey) return 1;
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int d = 0; d < 4; d++) { int nx = x + D4[d][0], ny = y + D4[d][1]; if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue; int q = ny * w + nx;
            if (vu[q] || dec[q] == 1) continue; vu[q] = 1; f[n++] = q; } }
    return 0;
}
static cJSON *tourHab(cJSON *hab, int id, const char *nom, int x, int y) {
    cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "nom", nom); cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", y);
    cJSON_AddNumberToObject(o, "id", id); cJSON_AddItemToArray(hab, o); return o;
}
static cJSON *tourPassage(cJSON *pa, int x, int y, const char *carte) {
    cJSON *o = cJSON_CreateObject(); cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", y); cJSON_AddStringToObject(o, "carte", carte);
    cJSON_AddNumberToObject(o, "vx", -1); cJSON_AddNumberToObject(o, "vy", -1); cJSON_AddItemToArray(pa, o); return o;
}
/* l'étage en cours : où sont l'escalier et la sortie (pour les dessiner, tourDessiner3D) */
static struct { char carte[24]; int ex, ey, sx, sy, theme; } TOUR;
/* fabrique l'étage n (toujours le même pendant une visite : la graine change à chaque nouvelle montée) */
static cJSON *tourGenerer(int etage) {
    if (etage < 1) etage = 1;
    tourR = P.tourGraine * 2654435761u + (unsigned)etage * 40503u + 7u;
    int w = 13 + (etage < 12 ? etage : 12), h = w, theme = (etage - 1) % 3;
    if (w > CARTE_MAX) w = h = CARTE_MAX;
    static const char SOLS[3][2] = {{'g', 'c'}, {'f', 't'}, {'c', 'g'}};
    static const char *MURS[3][2] = {{"rocher", "stalagmite"}, {"sapin", "souche"}, {"cristaux", "stalagmite"}}, *HERBE[3] = {"hautes-herbes-foret", "hautes-herbes-foret", "hautes-herbes-rares"};
    static unsigned char dec[CARTE_MAX * CARTE_MAX], var[CARTE_MAX * CARTE_MAX]; static char sol[CARTE_MAX * CARTE_MAX];
    for (int i = 0; i < w * h; i++) { sol[i] = SOLS[theme][tourRand(0, 4) == 0]; dec[i] = 1; var[i] = tourRand(0, 3) == 0; }
    /* on creuse : un chemin tortueux du bas (départ) vers le haut (escalier), puis quelques salles */
    int sx = w / 2, sy = h - 2, ex = tourRand(2, w - 3), ey = 1, x = sx, y = sy;
    for (int pas = 0; pas < w * h * 4 && (x != ex || y != ey); pas++) {
        dec[y * w + x] = 0;
        int r = tourRand(0, 9);
        if (r < 4 && y > ey) y--; else if (r < 7) { int nx = x + (tourRand(0, 1) ? 1 : -1); if (nx >= 1 && nx <= w - 2) x = nx; }
        else x += ex > x ? 1 : ex < x ? -1 : 0;
        if (y < 1) y = 1;
    }
    dec[ey * w + ex] = 0;
    for (int k = 0; k < 3 + etage / 3; k++) {            /* des salles, reliées au chemin */
        int cx = tourRand(2, w - 3), cy = tourRand(2, h - 3), rw = tourRand(1, 2), rh = tourRand(1, 2);
        for (int yy = cy - rh; yy <= cy + rh; yy++) for (int xx = cx - rw; xx <= cx + rw; xx++) if (xx >= 1 && yy >= 1 && xx <= w - 2 && yy <= h - 2) dec[yy * w + xx] = 0;
        int px = cx, py = cy; while (dec[py * w + px] == 0 && py < h - 2) py++;
        for (int yy = cy; yy <= py && yy <= h - 2; yy++) dec[yy * w + px] = 0;
    }
    if (!tourChemin(dec, w, h, sx, sy, ex, ey)) {          /* au cas où : un couloir droit jusqu'à l'escalier */
        int xx = sx, yy = sy; while (yy != ey) { dec[yy * w + xx] = 0; yy--; } while (xx != ex) { dec[yy * w + xx] = 0; xx += ex > xx ? 1 : -1; } }
    for (int i = 0; i < w; i++) { dec[i] = 1; dec[(h - 1) * w + i] = 1; }
    for (int i = 0; i < h; i++) { dec[i * w] = 1; dec[i * w + w - 1] = 1; }
    dec[sy * w + sx] = 0; dec[sy * w + sx - 1] = 0; dec[(sy - 1) * w + sx] = 0;
    /* des hautes herbes dans les creux (pas sur le départ ni l'escalier) */
    for (int yy = 1; yy < h - 1; yy++) for (int xx = 1; xx < w - 1; xx++)
        if (!dec[yy * w + xx] && tourRand(0, 99) < 35 && !(yy >= sy - 1 && abs(xx - sx) <= 1) && !(xx == ex && yy == ey)) dec[yy * w + xx] = 2;
    /* un gardien tous les 5 étages, devant l'escalier : l'escalier n'est accessible qu'en passant par lui */
    int bx = ex, by = ey + 1 < h - 1 ? ey + 1 : ey;
    if (etage % 5 == 0) { int gx = bx, gy = by; dec[gy * w + gx] = 0;
        if (gy != ey) { if (ex > 1) dec[ey * w + ex - 1] = 1; if (ex < w - 2) dec[ey * w + ex + 1] = 1;
            if (gy + 1 < h - 1) dec[(gy + 1) * w + gx] = 0;
            if (!tourChemin(dec, w, h, sx, sy, gx, gy)) { int xx = sx, yy = sy; while (xx != gx) { dec[yy * w + xx] = 0; xx += gx > xx ? 1 : -1; } while (yy != gy) { dec[yy * w + xx] = 0; yy--; } } } }
    /* la carte, au format des cartes 3D (tools/convertir_cartes.py) */
    cJSON *m = cJSON_CreateObject(); char b[400];
    static const char *THN[3] = {"Grotte", "Forêt", "Cristaux"};
    int niv = tourNiveau(etage);
    snprintf(b, sizeof b, "Tour - étage %d (%s) - niv. %d-%d", etage, THN[theme], niv > 2 ? niv - 2 : 1, niv); cJSON_AddStringToObject(m, "nom", b);
    cJSON_AddNumberToObject(m, "largeur", w); cJSON_AddNumberToObject(m, "hauteur", h);
    cJSON *ls = cJSON_AddArrayToObject(m, "sol"), *lh = cJSON_AddArrayToObject(m, "hauteurs");
    for (int yy = 0; yy < h; yy++) { char l[CARTE_MAX + 1], lt[CARTE_MAX + 1];
        for (int xx = 0; xx < w; xx++) { l[xx] = sol[yy * w + xx]; lt[xx] = (xx == 0 || yy == 0 || xx == w - 1 || yy == h - 1) ? '2' : '1'; }
        l[w] = lt[w] = 0; cJSON_AddItemToArray(ls, cJSON_CreateString(l)); cJSON_AddItemToArray(lh, cJSON_CreateString(lt)); }
    cJSON *ld = cJSON_AddArrayToObject(m, "decor");
    for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < w; xx++) if (dec[yy * w + xx]) {
        cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "type", dec[yy * w + xx] == 2 ? HERBE[theme] : MURS[theme][var[yy * w + xx]]);
        cJSON_AddNumberToObject(o, "x", xx); cJSON_AddNumberToObject(o, "y", yy); cJSON_AddItemToArray(ld, o); }
    cJSON *dd = cJSON_AddObjectToObject(m, "decors");
    for (int k = 0; k < 2; k++) cJSON_AddNumberToObject(cJSON_AddObjectToObject(dd, MURS[theme][k]), "bloque", 1);
    { cJSON *hh = cJSON_AddObjectToObject(dd, HERBE[theme]); cJSON_AddNumberToObject(hh, "herbe", 1); if (theme == 2) cJSON_AddNumberToObject(hh, "rare", 1); }
    if (theme == 2) cJSON_AddNumberToObject(cJSON_GetObjectItem(dd, "cristaux"), "lumiere", 1);
    cJSON_AddStringToObject(m, "ambiance", theme == 1 ? "foret" : "grotte");
    if (theme == 0 && etage >= 6) cJSON_AddBoolToObject(m, "sombre", 1);
    cJSON_AddNumberToObject(m, "taux", 14);
    /* les Animones : des espèces tirées au hasard, au niveau de l'étage (même tirage qu'Animone 2D) */
    cJSON *lr = cJSON_AddArrayToObject(m, "rencontres");
    for (int k = 0; k < 6 && NESP > 0; k++) { int e = tourRand(0, NESP - 1); cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "animone", ESP[e].id); cJSON_AddNumberToObject(o, "min", niv > 2 ? niv - 2 : 1); cJSON_AddNumberToObject(o, "max", niv);
        cJSON_AddNumberToObject(o, "poids", 30 - k * 4);
        cJSON_AddItemToArray(lr, o); }
    { cJSON *dp = cJSON_AddArrayToObject(m, "depart"); cJSON_AddItemToArray(dp, cJSON_CreateNumber(sx)); cJSON_AddItemToArray(dp, cJSON_CreateNumber(sy)); }
    cJSON *pa = cJSON_AddArrayToObject(m, "passages"), *hab = cJSON_AddArrayToObject(m, "habitants");
    tourPassage(pa, sx - 1, sy, "tour-des-defis");                                   /* la sortie : on redescend à l'entrée */
    snprintf(b, sizeof b, "tour-etage-%d", etage + 1); tourPassage(pa, ex, ey, b);  /* l'escalier */
    int id = 1;
    /* un coffre, avec un cadeau qui grandit avec les étages (jamais au milieu du seul chemin) */
    { int cx = -1, cy = -1; for (int essai = 0; essai < 300 && cx < 0; essai++) { int xx = tourRand(1, w - 2), yy = tourRand(1, h - 4);
          if (dec[yy * w + xx] == 1 || (xx == ex && yy == ey) || (etage % 5 == 0 && xx == bx && yy == by) || (yy >= sy - 1 && abs(xx - sx) <= 1)) continue;
          unsigned char sauve = dec[yy * w + xx]; dec[yy * w + xx] = 1;
          if (tourChemin(dec, w, h, sx, sy, etage % 5 == 0 ? bx : ex, etage % 5 == 0 ? by : ey)) { cx = xx; cy = yy; } dec[yy * w + xx] = sauve; }
      if (cx >= 0) { static const char *DONS[] = {"baie-douce:3", "super-bulle:2", "grande-baie:2", "biscuit-calin:2", "nectar:1", "etoile-reveil:1", "bonbon-dore:1"};
          int k = etage / 2; if (k > 6) k = 6; k = tourRand(k > 2 ? k - 2 : 0, k);
          cJSON *o = tourHab(hab, id++, "Coffre", cx, cy); cJSON_AddBoolToObject(o, "coffre", 1); cJSON_AddStringToObject(o, "donne", DONS[k]); cJSON_AddNumberToObject(o, "argent", 50 * etage); } }
    /* le gardien, devant l'escalier */
    if (etage % 5 == 0 && NESP > 0) {
        int e = tourRand(0, NESP - 1); cJSON *o = tourHab(hab, id++, ESP[e].nom, bx, by);
        cJSON_AddStringToObject(o, "animone", ESP[e].id); cJSON_AddNumberToObject(o, "niveau", niv + 4 > 100 ? 100 : niv + 4); cJSON_AddBoolToObject(o, "gardien", 1);
        snprintf(b, sizeof b, "Le gardien de l'étage %d garde l'escalier !", etage); cJSON *t = cJSON_AddArrayToObject(o, "texte"); cJSON_AddItemToArray(t, cJSON_CreateString(b));
        { char dj[48]; int jt = BTQ_JTOUR(); snprintf(dj, sizeof dj, "%s:%d", BTQ_JETON(), jt + etage / 10);   /* des Jetons d'Exploit (boutiques.h) */
          cJSON_AddStringToObject(o, "donne", objetDe(BTQ_JETON()) && jt > 0 ? dj : "super-bulle:3"); } cJSON_AddNumberToObject(o, "argent", 200 * etage);
    }
    snprintf(TOUR.carte, sizeof TOUR.carte, "tour-etage-%d", etage); TOUR.ex = ex; TOUR.ey = ey; TOUR.sx = sx - 1; TOUR.sy = sy; TOUR.theme = theme;
    return m;
}
/* les niveaux des Animones d'un étage, en texte (« niv. 31-33, gardien niv. 37 ») */
static void tourPuissance(int etage, char *o, size_t cap) {
    int n = tourNiveau(etage), g = n + 4 > 100 ? 100 : n + 4;
    if (etage % 5 == 0) snprintf(o, cap, "niv. %d-%d, gardien niv. %d", n > 2 ? n - 2 : 1, n, g); else snprintf(o, cap, "niv. %d-%d", n > 2 ? n - 2 : 1, n);
}
/* on entre dans un étage : record, et le niveau des Animones */
static void tourEntree(void) {
    int e = atoi(C.id + 11);
    char pw[48], b[120]; tourPuissance(e, pw, sizeof pw);
    if (e > P.tourMax) { P.tourMax = e; if (e > 1) { snprintf(b, sizeof b, "Nouveau record : étage %d ! Animones %s", e, pw); infoBreve(b); M.infoT = 3.5f; return; } }
    snprintf(b, sizeof b, "Étage %d : Animones %s", e, pw); infoBreve(b); M.infoT = 3.5f;
}
/* une nouvelle montée : une autre tour, et les coffres et gardiens de la visite d'avant sont oubliés */
static void tourNouvelleVisite(void) {
    P.tourGraine = (unsigned)time(NULL) ^ (unsigned)rand();
    for (int i = 0; i < P.ndrap; ) if (strstr(P.drap[i], ":tour-etage-")) { memmove(P.drap[i], P.drap[i + 1], (size_t)(P.ndrap - i - 1) * sizeof P.drap[0]); P.ndrap--; drapChange(); } else i++;
}
/* monde.h, mondeEntrer : avant de lire la carte (de l'entrée vers un étage : une nouvelle montée) et après */
static void tourAvantCarte(const char *carte) {
    if (!strncmp(carte, "tour-etage-", 11) && !strcmp(C.id, "tour-des-defis")) tourNouvelleVisite();
}
static void tourApresCarte(void) { if (!strncmp(C.id, "tour-etage-", 11)) tourEntree(); }
/* histoire.h : un gardien de la tour battu, un nouveau palier */
static void tourGardienBattu(void) {
    if (strncmp(C.id, "tour-etage-", 11)) return;
    int et = atoi(C.id + 11); char b[160];
    if (et % 5 == 0 && et > P.tourPalier) { P.tourPalier = et; snprintf(b, sizeof b, "Palier %d franchi ! À ta prochaine visite, tu pourras reprendre à l'étage %d.", et, et + 1); dire(b); }
}
/* le classement des joueurs (sur le NAS : le meilleur étage de chacun), ajouté à ce que dit la veilleuse */
static void tourClassement(const char *nom) {
    cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "etage", P.tourMax);
    cJSON *r = quartierAppel("tour_classement", c); if (!r) return;
    int n = (int)jnum(r, "joueurs", 0), rang = (int)jnum(r, "rang", 0);
    if (n > 1) {
        char b[300]; size_t l = (size_t)snprintf(b, sizeof b, "Le classement des joueurs :"); int k = 0; cJSON *it;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "classement")) if (k < 5) { k++;
            l += (size_t)snprintf(b + l, sizeof b - l, "%s %d. %s : étage %d", k == 1 ? "" : " /", k, jstr(it, "nom", "?"), (int)jnum(it, "etage", 0)); }
        direTexte(nom, b);
        if (rang == 1) direTexte(nom, "Tu es en tête, bravo !");
        else if (rang > 5) { snprintf(b, sizeof b, "Tu es %de sur %d.", rang, n); direTexte(nom, b); }
    }
    cJSON_Delete(r);
}
static int tourChoixEtage[3];
static void tourChoisi(int i) {
    if (i < 0 || i > 2 || tourChoixEtage[i] <= 0) return;
    char c[24]; snprintf(c, sizeof c, "tour-etage-%d", tourChoixEtage[i]);
    float a = M.camAngle; mondeEntrer(c, -1, -1); M.camAngle = a;
}
static char tourVeilleuse[40];
static void tourQuestion(void) {
    char p1[48], p2[48]; int reprise = P.tourPalier >= 5 ? P.tourPalier + 1 : 0;
    tourPuissance(1, p1, sizeof p1); tourPuissance(reprise, p2, sizeof p2);
    static char ch[3][64]; const char *cp[3];
    snprintf(ch[0], sizeof ch[0], "Étage %d (%s)", reprise, p2); snprintf(ch[1], sizeof ch[1], "Étage 1 (%s)", p1); snprintf(ch[2], sizeof ch[2], "Plus tard");
    tourChoixEtage[0] = reprise; tourChoixEtage[1] = 1; tourChoixEtage[2] = 0;
    for (int i = 0; i < 3; i++) cp[i] = ch[i];
    vieQuestion("Par où veux-tu commencer ?", cp, 3, tourChoisi);
}
/* la veilleuse de l'entrée */
static void tourVeilleur(Habitant *h) {
    char b[400], p1[48], p2[48]; snprintf(tourVeilleuse, sizeof tourVeilleuse, "%s", h->nom);
    int reprise = P.tourPalier >= 5 ? P.tourPalier + 1 : 0;
    tourPuissance(1, p1, sizeof p1); M.nlignes = 0; M.ligne = 0;
    if (!reprise) {
        direTexte(h->nom, "Bienvenue à la Tour des défis !");
        direTexte(h->nom, "Chaque montée est différente : des étages de plus en plus difficiles, un coffre à chaque étage, un gardien tous les 5 étages.");
        direTexte(h->nom, "Bats un gardien et tu pourras reprendre juste après lui à ta prochaine visite.");
        snprintf(b, sizeof b, "Ton record : étage %d. Le premier étage : Animones %s.", P.tourMax, p1); direTexte(h->nom, b);
        tourClassement(h->nom); return;
    }
    tourPuissance(reprise, p2, sizeof p2);
    snprintf(b, sizeof b, "Te revoilà ! Ton record : étage %d%s", P.tourMax, P.tourMax >= 10 ? ", impressionnant !" : "."); direTexte(h->nom, b);
    snprintf(b, sizeof b, "Tu as battu le gardien de l'étage %d : tu peux reprendre à l'étage %d (Animones %s).", P.tourPalier, reprise, p2); direTexte(h->nom, b);
    tourClassement(h->nom);
    M.apresLignes = tourQuestion;
}
/* l'escalier (des marches qui montent, une lueur) et la sortie (un trou avec des marches qui descendent) */
static Mesh TOUR_ESC, TOUR_SORTIE;
static void tourDessiner3D(void) {
    if (strncmp(C.id, "tour-etage-", 11) || strcmp(C.id, TOUR.carte)) return;
    if (!TOUR_ESC.n) { Constr c = {0};
        for (int k = 0; k < 4; k++) cBoite(&c, transfo(v3(0, .08f + k * .16f, .3f - k * .2f), v3(0, 0, 0), v3(.42f, .08f + k * .08f, .1f)), couleurHex(k & 1 ? "#a89a8a" : "#bcae9c"), 0);
        cSphere(&c, transfo(v3(0, 1.0f, -.3f), v3(0, 0, 0), v3(.12f, .12f, .12f)), couleurHex("#ffe68a"), 1, 8, 6);
        TOUR_ESC = envoyer(&c);
        Constr d = {0};
        cBoite(&d, transfo(v3(0, .01f, 0), v3(0, 0, 0), v3(.45f, .01f, .45f)), couleurHex("#2a2230"), 0);
        for (int k = 0; k < 3; k++) cBoite(&d, transfo(v3(0, .02f, -.25f + k * .17f), v3(0, 0, 0), v3(.36f, .015f, .06f)), couleurHex("#6a5e52"), 0);
        TOUR_SORTIE = envoyer(&d); }
    float k = .85f + .15f * sinf(TEMPS * 3);
    dessiner(&TOUR_ESC, m4trans(v3(TOUR.ex + .5f, hauteurSol(TOUR.ex + .5f, TOUR.ey + .5f), TOUR.ey + .5f)), k, k, k, 1);
    dessinerM(&TOUR_SORTIE, m4trans(v3(TOUR.sx + .5f, hauteurSol(TOUR.sx + .5f, TOUR.sy + .5f), TOUR.sy + .5f)));
}
