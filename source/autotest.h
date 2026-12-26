/* autotest.h — un scénario qui joue tout seul et vérifie le jeu (ANIMONE3D_TEST=base) ; captures dans ANIMONE3D_CAPTURES */
#pragma once

static struct { int etape; float t; int erreurs; char dossier[300]; int combats; char attente[64]; int dansMur; float x0, z0; int vuAttaque, vuCoup, vuKo, planche; Mesh cache; float prom[12][2]; } AT;

/* la capture se fait à la fin de l'image (voir main.c) */
static void capture(const char *nom) { snprintf(AT.attente, sizeof AT.attente, "%s", nom); }
static void captureFaire(void) {
    const char *nom = AT.attente;
    int w = ECR_L, h = ECR_H; unsigned char *px = (unsigned char *)malloc((size_t)w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
    for (int y = 0; y < h; y++) memcpy((unsigned char *)s->pixels + (size_t)y * s->pitch, px + (size_t)(h - 1 - y) * w * 4, (size_t)w * 4);
    char p[400]; snprintf(p, sizeof p, "%s/%s.bmp", AT.dossier, nom);
    SDL_SaveBMP(s, p); SDL_FreeSurface(s); free(px);
    SDL_Log("[test] capture %s", p);
    AT.attente[0] = 0;
}
static void verifier(int ok, const char *quoi) {
    SDL_Log("[test] %s : %s", ok ? "OK    " : "ÉCHEC ", quoi);
    if (!ok) AT.erreurs++;
}
/* ANIMONE3D_JUSQUA=<n> : s'arrêter après cette étape (avec ANIMONE3D_ETAPE : le scénario en morceaux, plusieurs à la fois) */
static void suivante(void) { const char *j = getenv("ANIMONE3D_JUSQUA"); if (j && AT.etape >= atoi(j)) AT.etape = 9998; AT.etape++; AT.t = 0; }
/* la carte d'essai des décors (étape 82, lue par carteCharger) : herbe, chemins, sable, pavés ; les nouvelles maisons, haies,
   barrières, murets et petits décors */
static cJSON *essaiDecorsCarte(void) {
    enum { L = 34, H = 26 };
    char sol[H][L + 1], hh[H][L + 1];
    for (int y = 0; y < H; y++) { for (int x = 0; x < L; x++) {
        char c = '.';
        if (x < 6 && y < 3) c = 'f';
        if ((x + y * 3) % 11 == 0) c = ',';
        if (y == 12 || y == 13 || x == 16 || x == 17) c = '=';
        if (x >= 2 && x <= 6 && y >= 15 && y <= 19) c = ':';
        if (x >= 24 && x <= 29 && y >= 15 && y <= 20) c = 'P';
        if ((x == 22 || x == 23) && y >= 6 && y <= 11) c = '=';
        sol[y][x] = c; hh[y][x] = '1'; }
        sol[y][L] = hh[y][L] = 0; }
    cJSON *j = cJSON_CreateObject(); cJSON_AddStringToObject(j, "nom", "Essai des décors");
    cJSON_AddNumberToObject(j, "largeur", L); cJSON_AddNumberToObject(j, "hauteur", H); cJSON_AddStringToObject(j, "ambiance", "jour");
    cJSON *s = cJSON_AddArrayToObject(j, "sol"), *h = cJSON_AddArrayToObject(j, "hauteurs");
    for (int y = 0; y < H; y++) { cJSON_AddItemToArray(s, cJSON_CreateString(sol[y])); cJSON_AddItemToArray(h, cJSON_CreateString(hh[y])); }
    cJSON *d = cJSON_AddArrayToObject(j, "decor"), *m = cJSON_AddArrayToObject(j, "maisons");
    #define DEC(t, x, y) do { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "type", t); cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", y); cJSON_AddItemToArray(d, o); } while (0)
    const char *maisons[7] = {"maison-colombages", "maison-etage", "chaumiere-ronde", "maison-pilotis", "maison-japonaise", "maison-pierre", "pagode"};
    const int mx[7] = {2, 6, 10, 14, 20, 26, 30};
    for (int i = 0; i < 7; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "type", maisons[i]); cJSON_AddNumberToObject(o, "x", mx[i]); cJSON_AddNumberToObject(o, "y", 4); cJSON_AddItemToArray(m, o); }
    const char *petits[] = {"banc", "fontaine", "pot-de-fleurs", "charrette", "tas-de-bois", "boite-aux-lettres", "ruche", "arche-fleurie", "torii", "lanterne-japonaise", "lanterne-japonaise"};
    const int px[] = {1, 3, 5, 7, 9, 11, 13, 16, 22, 20, 25};
    for (size_t i = 0; i < sizeof px / sizeof *px; i++) DEC(petits[i], px[i], 9);
    for (int x = 1; x <= 6; x++) DEC("barriere", x, 22);                     /* une barrière en L */
    for (int y = 18; y < 22; y++) DEC("barriere", 1, y);
    for (int x = 8; x <= 13; x++) DEC("haie", x, 21);                        /* une haie en T, et épaisse au bout */
    for (int y = 16; y < 21; y++) DEC("haie", 10, y);
    DEC("haie", 12, 19); DEC("haie", 13, 19); DEC("haie", 12, 20); DEC("haie", 13, 20);
    for (int x = 8; x <= 14; x++) DEC("haie-fleurie", x, 24);
    for (int x = 19; x <= 23; x++) { DEC("muret", x, 15); DEC("muret", x, 19); DEC("cloture-fer", x, 23); }    /* un enclos de muret */
    for (int y = 16; y < 19; y++) { DEC("muret", 19, y); DEC("muret", 23, y); }
    DEC("cloture-fer", 21, 24); DEC("cloture-fer", 21, 25);
    for (int x = 24; x <= 29; x++) DEC("barriere-blanche", x, 22);
    for (int y = 19; y < 22; y++) DEC("barriere-blanche", 29, y);
    for (int x = 30; x <= 33; x++) DEC("palissade", x, 15);
    for (int y = 16; y <= 20; y++) DEC("palissade", 33, y);
    #undef DEC
    cJSON_AddArrayToObject(j, "habitants"); cJSON_AddArrayToObject(j, "passages"); cJSON_AddArrayToObject(j, "entrees");
    cJSON *dp = cJSON_AddArrayToObject(j, "depart"); cJSON_AddItemToArray(dp, cJSON_CreateNumber(16)); cJSON_AddItemToArray(dp, cJSON_CreateNumber(10));
    return j;
}

/* les cartes de la Vallée de Trèfle (lot 2), visitées une à une par les étapes 38 et 39 */
static const char *CARTES_VALLEE[] = {"arene-dunebourg", "arene-moussebourg", "arene-port-bleu", "arene-village-des-neiges", "arene-village-sakura", "bois-des-champignons", "bois-luciole", "bourg-trefle", "boutique", "boutique-dunebourg", "boutique-moussebourg", "boutique-port", "chalet-lina", "chalet-olaf", "champs-tournesols", "chateau-des-nuages", "chateau-nuages", "clairiere-fees", "col-des-neiges", "cote-du-phare", "crypte-sables", "desert-dore", "dunebourg", "foret-de-bambous", "grotte-cristaux", "grotte-givre", "jardin-zen", "laboratoire", "lac-cache", "lac-gele", "lac-miroir", "ligue-des-amis", "ma-maison", "ma-maison-etage", "ma-maison-sous-sol", "maison-dunebourg", "maison-moussebourg", "maison-port", "maison-rose", "maison-the", "marais-brumeux", "moulin-neiges", "moulin-tournesols", "moussebourg", "nid-douillet", "nid-dunebourg", "nid-moussebourg", "nid-neiges", "nid-port-bleu", "nid-sakura", "oasis-palmeraie", "pagode-sakura", "phare-port-bleu", "plage-coquillages", "port-bleu", "ranch", "route-1", "ruines-anciennes", "salle-dunebourg", "salle-moussebourg", "serre-du-village", "serre-est", "serre-ouest", "serres-fleuries", "temple-ruines", "tour-des-defis", "village-des-neiges", "village-joueurs", "village-sakura", "volcan-braise"};
#define NVALLEE ((int)(sizeof CARTES_VALLEE / sizeof CARTES_VALLEE[0]))
static struct { int i, pires[2], passagesKo, interieurs; char pire[40]; } ATV;
/* une case libre près du départ de la carte (ou de son centre) */
static void placerLibre(void) {
    int cx = C.aDepart ? (int)C.departX : C.L / 2, cz = C.aDepart ? (int)C.departZ : C.H / 2;
    for (int r = 0; r < CARTE_MAX; r++) for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
        int x = cx + dx, z = cz + dz;
        if ((abs(dx) != r && abs(dz) != r) || x < 0 || z < 0 || x >= C.L || z >= C.H || C.bloque[z][x] || C.herbe[z][x]) continue;
        M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z; return;
    }
}

/* la planche des animations : une ligne par Animone, une colonne par animation (à mi-parcours) */
static void autotestPlanche(void) {
    static const char *noms[12] = {"attente", "marche", "course", "saut-de-joie", "attaque-physique", "attaque-distance",
                                   "attaque-statut", "coup-recu", "ko", "entree-combat", "sortie-bulle", "calin"};
    Ambiance a = C.amb;
    glClearColor(0.93f, 0.9f, 0.84f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    V3 oeil = v3(5.5f, 3.3f, 12.5f), cible = v3(5.5f, 2.9f, 0);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(40 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
    for (int i = 0; i < NESP && i < 10; i++) for (int k = 0; k < 12; k++) {
        Modele *m = &espece(i)->modele; Lecteur l = lecteurNeuf(); l.anim = modeleAnimIdx(m, noms[k]);
        l.t = l.anim >= 0 ? m->anims[l.anim].duree * (k == 8 ? 1.0f : 0.4f) : 0;
        V3 p = v3(k * 1.0f, (9 - i) * 0.62f, 0);
        dessinerModele(m, m4mul(m4trans(p), m4mul(m4rotY(0.5f), m4echelle(v3(.36f, .36f, .36f)))), &l, 0, 1, 1, 1, 1);
    }
}
/* la planche des variantes rares (variantes_rares.json) : une colonne par variante (la première : sans), une ligne par squelette */
static int AT_VARLIGNES;            /* décale les espèces montrées */
static void autotestVariantes(void) {
    static const char *FAM[10] = {"bipede", "quadrupede", "oiseau", "slime", "poisson", "serpent", "insecte", "fantome", "dragon", "roulant"};
    variantesCharger(); Ambiance a = C.amb; a.brumeProche = 100; a.brumeLoin = 200; a.nuit = 0;
    glClearColor(0.93f, 0.9f, 0.84f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    V3 oeil = v3(0, 3.2f, 11.2f), cible = v3(0, 2.75f, 0);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(36 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
    for (int r = 0; r < 5; r++) { int i = 0, saut = r + AT_VARLIGNES * 3; const char *f = FAM[(r + AT_VARLIGNES * 5) % 10];
        for (int q = 0; q < NESP; q++) if (!strcmp(ESP[q].squelette, f) && saut-- <= 0) { i = q; break; }
        Espece *e = espece(i); Lecteur l = lecteurNeuf(); lecteurRelancer(&l, &e->modele, "attente");
        for (int v = 0; v <= VARI.n; v++) { Mon m; memset(&m, 0, sizeof m); m.esp = i; m.variante = v; float k = .72f;
            dessinerMon(&m, e, m4mul(m4trans(v3((v - VARI.n * .5f) * 1.18f, (4 - r) * 1.3f, 0)), m4mul(m4rotY(.45f), m4echelle(v3(k, k, k)))), &l, 0, 1, 1, 1, 1); } }
}
/* la planche des coiffures et des barbes (apparence3d.json, demande de steve 2026-12-21) : AT.planche = 4 (coiffures), 5 (barbes) ;
   deux rangées de têtes, vues de trois quarts */
static struct { PersoM m[40]; int n, sorte; } ATC;
static void autotestCoiffures(int sorte) {
    if (ATC.sorte != sorte) {
        for (int i = 0; i < ATC.n; i++) persoLiberer(&ATC.m[i]);
        ATC.n = 0; ATC.sorte = sorte;
        static const char *cheveux[] = {"rase", "brosse", "courts", "degarni", "samourai", "raie", "meche", "afro", "dreadlocks", "boucles"};
        if (sorte == 6) for (int i = 0; i < apModeles() && ATC.n < 40; i++) { Look l; lookLire(&l, apModele(i, "look")); persoConstruire(&l, &ATC.m[ATC.n++]); }   /* les modèles tout prêts, en entier */
        else if (sorte == 7) for (int g = 0; g < 14; g++) {      /* des mélanges de toute la garde-robe */
            Look l; memset(&l, 0, sizeof l);
            for (int k = AP_PEAU; k < AP_N; k++) { int nb = 0; for (int i = 0; i < APN; i++) if (APP[i].partie == k) nb++;
                int v = nb ? (g * 5 + k * 3 + g / 3) % nb : 0; if ((k == AP_BARBE && g % 4) || (k == AP_CHAPEAU && g % 3 == 0) || (k == AP_NEZ && g % 2)) { strcpy(l.piece[k], "-"); continue; }
                for (int i = 0; i < APN; i++) if (APP[i].partie == k && v-- == 0) snprintf(l.piece[k], 24, "%s", APP[i].id);
                l.coul[k] = APC[k][(g * 3 + k) % APNC[k]]; }
            persoConstruire(&l, &ATC.m[ATC.n++]); }
        else if (sorte == 8) for (int s = 0; s < NSAISON && ATC.n < 40; s++) for (int g = 0; g < 2; g++) {      /* les tenues de saison : deux par saison (les premières pièces, puis les dernières) */
            Look l; lookLire(&l, apModele((s * 2 + g) % (apModeles() ? apModeles() : 1), "look")); strcpy(l.piece[AP_CHAPEAU], "-"); strcpy(l.piece[AP_ACCESSOIRE], "-"); int mis[AP_N] = {0};
            for (int q = 0; q < APN; q++) { int i = g ? APN - 1 - q : q; if (APP[i].saison == s && !mis[APP[i].partie]) { mis[APP[i].partie] = 1; tenueMettre(&l, i); } }
            persoConstruire(&l, &ATC.m[ATC.n++]); }
        else for (int i = 0; i < APN && ATC.n < 40; i++) {
            Look l; memset(&l, 0, sizeof l);
            if (APP[i].partie != (sorte == 4 ? AP_CHEVEUX : AP_BARBE)) continue;
            snprintf(l.piece[sorte == 4 ? AP_CHEVEUX : AP_BARBE], 24, "%s", APP[i].id);
            if (sorte == 5) { snprintf(l.piece[AP_CHEVEUX], 24, "%s", cheveux[ATC.n % 10]); l.coul[AP_CHEVEUX] = APC[AP_CHEVEUX][ATC.n % APNC[AP_CHEVEUX]]; }
            else l.coul[AP_CHEVEUX] = APC[AP_CHEVEUX][ATC.n % APNC[AP_CHEVEUX]];
            l.coul[AP_PEAU] = APC[AP_PEAU][ATC.n % APNC[AP_PEAU]];
            persoConstruire(&l, &ATC.m[ATC.n++]);
        }
    }
    Ambiance a = C.amb; a.brumeProche = 100; a.brumeLoin = 200; a.nuit = 0;
    glClearColor(0.93f, 0.9f, 0.84f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    int parRang = ATC.n > 10 ? (ATC.n + 1) / 2 : ATC.n;
    float d = (parRang * .78f + .3f) / 1.1f, h = parRang < ATC.n ? 1.45f : ATC.sorte == 6 || ATC.sorte == 8 ? .65f : .8f;     /* toute la rangée dans l'image */
    V3 oeil = v3(0, h + .3f, d), cible = v3(0, h, 0);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(40 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
    for (int i = 0; i < ATC.n; i++) {
        int r = i / parRang, c = i % parRang;
        V3 p = v3((c - (parRang - 1) / 2.f) * .78f, r || parRang == ATC.n ? 0 : 1.05f, r ? .9f : 0);
        dessinerPersoM(&ATC.m[i], p, .55f, 0, 0);
    }
}
/* la planche des 21 effets d'attaque (effets.h) : 7 colonnes, 3 lignes ; de gauche (l'attaquant) à droite (la cible) */
static V3 effetCase(int i, float *u) {
    static const float moment[21] = {.6f, .7f, .6f, .45f, .5f, .7f, .6f, .45f, .4f, .7f, .55f, .6f, .6f, .6f, .55f, .55f, .65f, .5f, .5f, .45f, .45f};
    if (u) *u = moment[i];
    return v3((i % 7) * 2.6f - 7.8f, (2 - i / 7) * 2.3f - 1.6f, 0);
}
static void autotestEffets(void) {
    Ambiance a = C.amb; a.brumeProche = 100; a.brumeLoin = 200;
    glClearColor(0.16f, 0.14f, 0.22f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    V3 oeil = v3(0, .6f, 13), cible = v3(0, .3f, 0);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(45 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
    for (int i = 0; i < 21; i++) {
        float u; V3 c = effetCase(i, &u), de = vadd(c, v3(-.8f, 0, 0)), vers = vadd(c, v3(.8f, 0, 0));
        fx(FXM_BOULE, de, vk(.12f), 0, 0, v3(.5f, .5f, .6f), 1); fx(FXM_BOULE, vers, vk(.12f), 0, 0, v3(.6f, .5f, .5f), 1);
        effetDessiner(EFFETS[i], u, de, effetSurSoi(EFFETS[i]) ? de : vers, TYPES[i % (NTYPES > 0 ? NTYPES : 1)].couleur);
    }
}
/* la planche des Animones générés (tools/dessin3d.py) : 32 d'entre eux, 8 par ligne */
static void autotestGeneres(void) {
    Ambiance a = C.amb; a.brumeProche = 100; a.brumeLoin = 200;
    glClearColor(0.93f, 0.9f, 0.84f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    V3 oeil = v3(0, 2.6f, 11), cible = v3(0, 2.2f, 0);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(40 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
    for (int i = 0; i < 32 && 10 + i * 13 < NESP; i++) {
        Espece *e = espece(10 + i * 13); Lecteur l = lecteurNeuf(); lecteurJouer(&l, &e->modele, "attente");
        V3 p = v3((i % 8) * 1.75f - 6.1f, (3 - i / 8) * 1.3f + .3f, 0); float k = .85f * e->echelle;
        dessinerEspece(e, m4mul(m4trans(p), m4mul(m4rotY(.35f), m4echelle(v3(k, k, k)))), &l, 0, 1, 1, 1, 1);
    }
}
static void autotestEffets2D(void) {
    for (int i = 0; i < 21; i++) { float x, y; if (versEcran(vadd(effetCase(i, NULL), v3(0, -.95f, 0)), &x, &y)) texteC(EFFETS[i], x, y, 22 * ECH, C4(0xf4ead8, 1)); }
}
/* ---- lot 2, l'histoire : jouer une conversation et un combat jusqu'au bout (étapes 46 et suivantes) ---- */
static struct { int i, argent, vuCombat, phase; float k; } ATH;
/* l'attaque a figée à l'instant u, dans un combat (étape 88) ; cote : le lanceur */
static void atFigerAttaque(int a, float u, int cote, float dt) {
    Modele *m = bModele(cote); B.etat = B_MENU; B.nev = B.iev = 0; B.intro = 5; B.attCible = 0;
    B.attAtt = a; B.attCote = cote; B.attType = typeIdx(ATT[a].type); B.attPuis = ATT[a].puissance; B.attGeste = gesteAttaque(a, m->famille); B.attD = GESTES3D[B.attGeste].duree;
    snprintf(B.attFx, sizeof B.attFx, "%s", effetPour(&ATT[a])); B.attT = (1 - u) * B.attD + dt; B.coupJoue = u < .5f ? 0 : 2; B.tremble = 0;
    lecteurJouer(&B.lect[cote], m, GESTES3D[B.attGeste].anim); B.lect[cote].fondu = FONDU;
    if (u >= .5f && B.attPuis > 0) { Modele *c = bModele(!cote); lecteurJouer(&B.lect[!cote], c, B.attPuis >= 85 ? "coup-fort" : "coup-recu"); B.lect[!cote].fondu = FONDU; B.lect[!cote].t = (u - .5f) * B.attD; }
    else lecteurJouer(&B.lect[!cote], bModele(!cote), "attente");
}
/* une case de terre libre au bord de l'eau (et la direction de l'eau) */
static int atBordEau(int *lx, int *lz, int *dx, int *dz) {
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int z = 1; z < C.H - 1; z++) for (int x = 1; x < C.L - 1; x++) if (!C.bloque[z][x]) for (int k = 0; k < 4; k++) {
        int wx = x + D[k][0], wz = z + D[k][1], wx2 = x + 2 * D[k][0], wz2 = z + 2 * D[k][1];
        if (wx2 < 0 || wz2 < 0 || wx2 >= C.L || wz2 >= C.H || C.bloque[wz][wx] != 2 || C.bloque[wz2][wx2] != 2) continue;
        int pris = 0; for (int i = 0; i < C.npnj; i++) if (!C.pnj[i].cache && (int)C.pnj[i].x == x && (int)C.pnj[i].z == z) pris = 1;
        if (pris) continue;
        *lx = x; *lz = z; *dx = D[k][0]; *dz = D[k][1]; return 1;
    }
    return 0;
}
static int atEspece(const char *quoi) {      /* une espèce qui sait : « monture », « nage » ou un type */
    for (int i = 0; i < NESP; i++) {
        if (!strcmp(quoi, "monture") ? ESP[i].monture : !strcmp(quoi, "nage") ? ESP[i].nage : ESP[i].ntypes && !strcmp(ESP[i].types[0], quoi)) return i;
    }
    return -1;
}
static Habitant *atHabitant(const char *nom) { for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].nom, nom)) return &C.pnj[i]; return NULL; }
/* 1 tant qu'il reste à faire : passer les textes, choisir la première réponse, gagner le combat (l'adversaire est mis K.O. d'un coup) */
static Habitant *atRole(const char *r) { for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, r) && C.pnj[i].sorte == HB_PNJ) return &C.pnj[i]; return NULL; }
static Habitant *atSorte(int s) { for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == s) return &C.pnj[i]; return NULL; }
static void atDevant(Habitant *h) {            /* se placer juste devant un habitant (sur une case libre), tourné vers lui */
    static const int D[4][2] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}};
    for (int k = 0; k < 4; k++) { int x = (int)h->x + D[k][0], z = (int)h->z + D[k][1];
        if (x < 0 || z < 0 || x >= C.L || z >= C.H || C.bloque[z][x]) continue;
        M.x = x + .5f; M.z = z + .5f; break; }
    M.y = hauteurSol(M.x, M.z); M.angle = atan2f(h->x - M.x, h->z - M.z); M.camAngle = M.angle + PI + .7f; M.suiv = v3(M.x - sinf(M.angle) * .9f, M.y, M.z - cosf(M.angle) * .9f);
}
static void atCamLibre(void) {                  /* une caméra qui ne bute pas contre un mur (pour les captures) */
    for (int k = 0; k < 16; k++) { float an = M.angle + PI + .6f + k * PI / 8; if (camLibre(cameraCible(), camDirection(an), 9) > 6.5f) { M.camAngle = an; return; } }
}
static void atLignesFinir(void) {               /* lire toutes les lignes (et ce qui vient après) */
    for (int k = 0; k < 10 && M.nlignes; k++) { M.nlignes = 0; M.ligne = 0; if (M.apresLignes) { void (*f)(void) = M.apresLignes; M.apresLignes = NULL; f(); } }
}
static int atJouer(float dt) {
    ATH.k += dt;
    if (ETAT == E_EVOLUTION) return 1;          /* une évolution après le combat : elle se finit toute seule */
    if (ETAT == E_COMBAT) {
        if (B.etat == B_MENU) {
            if (!ATH.vuCombat) { ATH.vuCombat = 1; if (B.dresseur) capture("26-combat-dresseur"); return 1; }
            B.nev = B.iev = 0; B.tev = 0; B.sauvage.pv = 0; evAjout(EV_PV, 1, 0, NULL); evAjout(EV_KO, 1, 0, NULL); apresKO(); B.etat = B_SUITE;
        } else if (ATH.k > 0.1f) { ATH.k = 0; IN.a = 1; }
        return 1;
    }
    if (H.noeud || M.nlignes || H.approche >= 0) { if (ATH.k > 0.1f && (H.noeud || M.nlignes)) { ATH.k = 0; IN.a = 1; } return 1; }
    return 0;
}
/* se placer à côté d'un habitant, le regarder et appuyer sur A */
static int atParlerA(const char *carte, const char *nom) {
    if (strcmp(C.id, carte)) mondeEntrer(carte, 1.5f, 1.5f);
    Habitant *h = atHabitant(nom); if (!h || h->cache) return 0;
    static const int D[4][2] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}};
    for (int k = 0; k < 4; k++) {
        int x = (int)floorf(h->x) + D[k][0], z = (int)floorf(h->z) + D[k][1], libre = x >= 0 && z >= 0 && x < C.L && z < C.H && !C.bloque[z][x];
        for (int i = 0; i < C.npnj && libre; i++) if (&C.pnj[i] != h && !C.pnj[i].cache && C.pnj[i].sorte != HB_MESSAGE && C.pnj[i].sorte != HB_SCENE && C.pnj[i].sorte != HB_LUMIERE && (int)floorf(C.pnj[i].x) == x && (int)floorf(C.pnj[i].z) == z) libre = 0;
        if (!libre) continue;
        M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z;
        M.angle = atan2f(h->x - M.x, h->z - M.z); M.camAngle = M.angle + PI + 0.5f; ATH.vuCombat = 0;
        IN.a = 1; return 1;
    }
    return 0;
}
/* l'histoire du Baron Ronchon, dans l'ordre : à qui parler, et le drapeau qui doit être posé ensuite */
static const struct { const char *carte, *nom, *drap; } HISTOIRE_RONCHON[] = {
    {"phare-port-bleu", "Gardien Marius", "histoire-commencee"}, {"cote-du-phare", "Ronchon Grisou", "ronchon-cote"},
    {"phare-port-bleu", "Gardien Marius", "phare-rallume"}, {"pagode-sakura", "Ronchonne Brumette", "ronchon-pagode"},
    {"lac-gele", "Ronchon Frimas", "ronchon-lac"}, {"chateau-nuages", "Baron Ronchon", "baron-battu"},
    {"chateau-nuages", "Reine Céleste", "quete:nuages-ronchon:finie"}};
static const struct { const char *carte, *nom, *badge; } ARENES[] = {
    {"arene-port-bleu", "Capitaine Marine", "badge-vague"}, {"arene-moussebourg", "Champignonne Amanite", "badge-spore"},
    {"arene-dunebourg", "Champion Soraya", "badge-braise"}, {"arene-village-sakura", "Maîtresse Hanae", "badge-petale"},
    {"arene-village-des-neiges", "Championne Freya", "badge-flocon"}};

/* ---- tools/test_pc.sh enligne : un serveur local (serveur3d.py) et un faux joueur, « Lina » (un petit script Python
   qui se tient toujours à côté de nous) ; on crée une partie en ligne, on voit Lina, « Qui joue ? », la sauvegarde part
   au NAS, puis on rouvre la partie avec son code (un mauvais code d'abord). ---- */
static int AT_ENLIGNE;
static struct { int phase; Uint32 t0; int k, k2; } ATL;
static void atlSuite(void) { ATL.phase++; ATL.k = 0; ATL.t0 = SDL_GetTicks(); AT.t = 0; }
static int atlAttendu(int ms) { return SDL_GetTicks() - ATL.t0 > (Uint32)ms; }
static int atlTouche(const char *t, int i) {          /* taper le i-e caractère de t au clavier du nom : 1 quand c'est fini */
    if (!t[i]) return 1;
    const char *c = strchr(ELU_TOUCHES, t[i] >= 'a' && t[i] <= 'z' ? t[i] - 32 : t[i]);
    if (c) { int k = (int)(c - ELU_TOUCHES); ELU.kr = k / 10; ELU.kc = k % 10; IN.a = 1; }
    return 0;
}
static int atlCode(const char *code) {                /* taper un code au pavé, puis OK */
    if (ATL.k < 4) { int d = code[ATL.k] - '0'; int k = d ? d - 1 : 10; ELU.kr = k / 3; ELU.kc = k % 3; IN.a = 1; ATL.k++; return 0; }
    ELU.kr = 3; ELU.kc = 2; IN.a = 1; return 1;
}
static int atlMeilleure(void) { Mon *m = bMon(0); int b = m->att[0]; for (int k = 1; k < m->natt; k++) if (ATT[m->att[k]].puissance > ATT[b].puissance) b = m->att[k]; return b; }
static ElAutre *atlAutre(const char *nom) { for (int i = 0; i < EL.nautres; i++) if (!strcmp(EL.autres[i].r.nom, nom)) return &EL.autres[i]; return NULL; }
static void atdCarte(const char *id, int n, int b, int v);
/* le duel classé et la bourse d'échange entre Sam et Zoé (duel_club.h) : Sam pose une annonce, ils se trouvent en direct, Sam abandonne, Zoé fait l'échange ;
   zoe : la deuxième console. Renvoie 1 quand c'est fini. */
static int atlDuelClasse(int zoe) {
    static int ph; static Uint32 t0; static float tj; static char don[40]; int c; if (!t0) t0 = SDL_GetTicks();
    if (ph < 90 && SDL_GetTicks() - t0 > 240000) { SDL_Log("[test] duel classé : bloqué (%d) %s", ph, netErreur); verifier(0, "le duel classé avance"); ph = 90; }
    switch (ph) {
    case 0: M.nlignes = 0; MN.page = PG_AUCUNE; duelCharger(); duelDeckDepart();
        if (!zoe) { for (c = 0; c < ncd; c++) if (CD[c].sorte == CS_ANIMONE && CD[c].rarete == CR_RARE) break; snprintf(don, sizeof don, "%s", CD[c].id); atdCarte(don, 1, 1, 2);
            bourseOuvrir(); verifier(DU.mode == DM_BOURSE && !BO.nl, "la bourse d'échange, vide"); int v = -1; for (int k = 0; k < ncd && v < 0; k++) if (CD[k].sorte == CS_SORT && cdPossede(CD[k].id)) v = k; BO.pris = cdIdx(don); int q = cdPossede(don); boVeut(v);
            verifier(BO.nl == 1 && BO.a[0].mien && BO.a[0].b == (q == 1) && cdPossede(don) == q - 1, "ma carte brillante et sa variante sont à la bourse, plus dans ma collection"); capture("86-bourse"); }
        classeOuvrir(0); verifier(DU.mode == DM_CLASSE && CL.points == 900 && CL.rang[0], "le duel classé : mes points de départ et mon rang"); clChercher(); ph = 1; break;
    case 1: if (DU.enLigne && (DU.mode == DM_JEU || (zoe && DU.mode == DM_FIN))) {      /* (machine lente : Sam a pu abandonner avant que Zoé voie le duel) */
            SDL_Log("[test] en direct contre %s, spécial %d", DU.nom, DU.special); verifier(DU.special == 2 && !strcmp(DU.nom, zoe ? "Sam" : "Zoe"), "les deux joueurs se trouvent : le duel classé commence en direct"); t0 = SDL_GetTicks(); tj = gTime; ph = 2; }
        else if (DU.mode == DM_JEU) { verifier(0, "un duel en direct, pas contre l'ordinateur"); ph = 90; } break;
    case 2:      /* en temps du jeu, pas en vrai temps : sur une machine lente, Zoé met longtemps à voir que Sam l'a trouvée (elle demande toutes les 2 s du jeu) */
        if (!zoe && gTime - tj > 5) { capture("87-duel-classe-direct"); dAbandon(0); ph = 3; } if (zoe) ph = 3; break;
    case 3: if (DU.mode != DM_FIN) break; verifier(DU.gagnant == !zoe && CL.attG < 0, zoe ? "Sam abandonne : Zoé gagne" : "Sam abandonne : perdu"); SDL_Log("[test] %s", DU.gainTxt);
        if (zoe) dQuitterEnLigne(0); DU.special = 0; dQuitterEnLigne(0); classeOuvrir(0); verifier(zoe ? CL.points > 900 && CL.v == 1 : CL.points < 900 && CL.d == 1, "le classement a bougé"); ph = zoe ? 6 : 5; t0 = SDL_GetTicks(); tj = gTime; break;
    case 6:      /* Sam n'est au classement qu'une fois son résultat envoyé par sa console : sur une machine lente, Zoé le demande avant ; elle redemande chaque seconde du jeu */
        if (CL.nl < 2 && SDL_GetTicks() - t0 < 60000) { if (gTime - tj > 1) { tj = gTime; classeOuvrir(0); } break; }
        verifier(CL.nl == 2 && !strcmp(CL.l[0].nom, "Zoe"), "Zoé est devant Sam"); t0 = SDL_GetTicks(); ph = 4; break;
    case 4: bourseOuvrir(); c = BO.n ? BO.a[0].donne : -1; verifier(BO.n == 1 && boPrete(&BO.a[0]), "Zoé voit l'annonce de Sam et peut la faire"); if (c >= 0) { int q = cdPossede(CD[c].id); boChoisi = 0; boEchanger(0); verifier(cdPossede(CD[c].id) == q + 1 && cdVariantes(CD[c].id) && cdBrillantes(CD[c].id) && !BO.n, "l'échange est fait : la carte arrive brillante, avec sa variante"); } ph = 90; break;
    case 5: DU.mode = DM_HUB; sub = SUB_NONE; DLG.on = 0; if (M.nlignes) { int ok = 0; for (int k = 0; k < M.nlignes; k++) ok |= strstr(M.lignes[k], "Tu reçois la carte") != NULL; verifier(ok, "Sam reçoit la carte de Zoé par courrier"); M.nlignes = 0; ph = 90; } break;
    default: if (DU.enLigne) dQuitterEnLigne(1); DU.special = DU.specialVoulu = 0; sub = SUB_NONE; DLG.on = 0; M.nlignes = 0; return 1;
    }
    return 0;
}
static void evtEssaiPres(int i);          /* evenements3d_essai.h */
#include "titre_essai.h"
static int autotestEnLigne(float dt) {
    heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; VUE_DRESSEURS = 0;
    switch (ATL.phase) {
    case 0: if (AT.t > 0.5f) { serveurAttendre(); verifier(ETAT == E_TITRE && TI.serveur == SV_OK, "écran titre : le serveur répond"); TI.sel = TB_JOUER; IN.a = 1; atlSuite(); } break;
    case 1: if (AT.t < .6f) break; { serveurAttendre(); int lina = 0; for (int i = 0; i < TI.nenl; i++) lina |= !strcmp(TI.enl[i].nom, "Lina") && TI.enl[i].cadenas;
            verifier(TI.page == TP_JOUER && TI.nenl == 2 && lina, "la liste des parties du NAS (Lina et Zoé)"); }
            capture("70-enligne-parties"); atlSuite(); break;
    case 2: teLigne(0, TI.nenl); atlSuite(); break;          /* Nouvelle partie, en ligne */
    case 3: verifier(ELU.mode == ELU_NOM, "le clavier du nom"); atlSuite(); break;
    case 4: if (atlTouche("Sam", ATL.k)) atlSuite(); else ATL.k++; break;
    case 5: verifier(!strcmp(ELU.nom, "Sam"), "le nom tapé au clavier"); capture("71-enligne-nom"); atlSuite(); break;
    case 6: ELU.kr = 3; ELU.kc = 6; IN.a = 1; atlSuite(); break;            /* OK */
    case 7: if (atlCode("1234")) atlSuite(); break;
    case 8: verifier(EN_LIGNE && ETAT == E_CHOIX && EL.jeton[0], "la partie est créée sur le NAS, puis le choix du premier Animone"); IN.a = 1; atlSuite(); break;
    case 9: /* dans le monde : on attend Lina (le faux joueur se met à côté de nous) */
        if (ETAT != E_MONDE) break;
        if (!ATL.k && !EL.nautres) {                            /* une place bien dégagée (6 m autour), pour la capture */
            for (int z = 6; z < C.H - 6 && !ATL.k; z++) for (int x = 6; x < C.L - 6 && !ATL.k; x++) {
                int ok = 1; for (int dz = -6; dz <= 6 && ok; dz++) for (int dx = -6; dx <= 6 && ok; dx++) ok = !C.bloque[z + dz][x + dx] && !C.haut[z + dz][x + dx] && !C.herbe[z + dz][x + dx];
                if (ok) { M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z; M.suiv = v3(M.x, 0, M.z - 1); ATL.k = -1; }
            }
            ATL.k = 0;
        }
        if (EL.nautres >= 1 && EL.vNtous >= 1) {
            static int vuGeste; if (!vuGeste++) { ElAutre *li = atlAutre("Lina"); PersoM *pm = li ? joueurEnLigne(&li->r) : NULL; verifier(li && li->r.geste == GE_DANSER && (!li->r.look[0] || (pm && pm->geste == GE_DANSER)), "on voit le geste de Lina (elle danse)"); }
            ElAutre *a = &EL.autres[0];
            M.nlignes = 0;                                     /* (les textes du départ) */
            M.angle = atan2f(a->x - M.x, a->z - M.z); CAMERA.cran = 2;
            for (int k = 0; k < 9; k++) { float an = M.angle + PI + 0.9f * (k & 1 ? -1 : 1) + (k / 2) * 0.25f * (k & 1 ? -1 : 1);   /* derrière, un peu de côté, sans décor */
                if (camLibre(cameraCible(), camDirection(an), 9) > 8.5f) { M.camAngle = an; break; } }
            if (!ATL.k++) { verifier(!strcmp(a->r.nom, "Lina") && espIdx(a->r.suit) >= 0, "on voit Lina sur la carte, et l'Animone qui la suit"); }
            if (ATL.k > 15 && hypotf(a->x - M.x, a->z - M.z) < 3.5f) { capture("72-enligne-lina"); atlSuite(); }
            else if (atlAttendu(40000)) {     /* (sans carte graphique, la machine de GitHub ne fait que 3 images par seconde) */
                SDL_Log("[test] Lina : %d images, distance %.1f, %s", ATL.k, hypotf(a->x - M.x, a->z - M.z), a->r.nom); verifier(0, "Lina vient à côté de nous"); atlSuite(); }
        } else if (atlAttendu(10000)) { verifier(0, "on voit Lina sur la carte"); atlSuite(); }
        break;
    case 10: { static int mt; ElAutre *li = atlAutre("Lina");      /* à dos d'Animone, vu par les autres (transports.h) : on monte, Lina aussi */
        if (!mt) { mt = 1; AT.t = 0; snprintf(P.selle, sizeof P.selle, "fraise"); M.monture = 1; M.montureQui = 0; M.montLect = lecteurNeuf(); break; }
        if (mt == 1) { M.nlignes = 0; if (li && li->r.monture == 1) { mt = 2; AT.t = 0; verifier(joueurEnLigne(&li->r) && !strcmp(li->r.selle, "nuage") && !strcmp(li->r.suit, "pyrenard"), "Lina nous voit monter, et on la voit à dos d'Animone avec sa selle"); } else if (atlAttendu(20000)) { mt = 3; verifier(0, "on voit Lina à dos d'Animone"); } break; }
        if (mt == 2) { if (AT.t < .6f) break; capture("72c-enligne-monture"); mt = 3; break; }
        P.selle[0] = 0; M.monture = 0; M.nlignes = 0; menuOuvrir(); MN.sel = menuIdx(MN_QUIJOUE); verifier(menuIdx(MN_QUIJOUE) > 0, "« Qui joue ? » est dans le menu"); IN.a = 1; atlSuite(); break; }
    case 11: verifier(MN.page == PG_QUIJOUE && EL.vNtous >= 1 && !strcmp(EL.vTous[0][0], "Lina"), "« Qui joue ? » : Lina et son lieu"); capture("73-qui-joue"); atlSuite(); break;
    case 12: MN.page = PG_AUCUNE; P.argent = 4321; P.x = M.x; P.z = M.z; sauvegarder(); atlSuite(); break;
    case 13: { int vide; SDL_LockMutex(EL.mx); vide = !EL.aSauver; SDL_UnlockMutex(EL.mx);
        if (vide || atlAttendu(8000)) {
            cJSON *r = elDemande("reprendre", NULL, 1); cJSON *pt = cJSON_GetObjectItem(r, "partie");
            verifier(vide && jnum(pt, "argent", 0) == 4321 && cJSON_GetArraySize(cJSON_GetObjectItem(pt, "equipe")) == P.n, "la sauvegarde est sur le NAS");
            cJSON_Delete(r); atlSuite();
        } break; }
    case 14: titreEntrer(); verifier(!EN_LIGNE, "retour au titre : la partie en ligne se ferme"); atlSuite(); ATL.phase = 900; break;
    case 900: if (titreEssaiSansNas()) { ATL.phase = 14; atlSuite(); } break;
    case 15: { int i = 0; while (i < TI.nenl && strcmp(TI.enl[i].nom, "Sam")) i++;
        verifier(TI.nenl == 3 && i < 3 && TI.enl[i].cadenas && TI.enl[i].lieu[0], "la liste : 3 parties ; sur une autre console, Sam a un cadenas"); teLigne(0, i); atlSuite(); break; }
    case 16: verifier(ELU.mode == ELU_CODE && !ELU.creer, "Sam demande son code"); atlSuite(); break;
    case 17: if (atlCode("9999")) atlSuite(); break;
    case 18: verifier(ETAT == E_ENLIGNE && ELU.msgT > 0 && strstr(ELU.msg, "code"), "un mauvais code est refusé"); capture("74-enligne-code"); atlSuite(); break;
    case 19: if (atlCode("1234")) atlSuite(); break;
    case 20: verifier(ETAT == E_MONDE && EN_LIGNE && P.argent == 4321 && P.n >= 1, "le bon code rouvre la partie, telle qu'elle était sur le NAS");
        P.equipe[0] = nouveauMon(espIdx("braisou"), 40); atlSuite(); break;      /* (un Animone fort : le combat sera court) */
    /* ---- avec Zoé (une deuxième console : le scénario « enligne-zoe ») : un combat, puis un échange ---- */
    case 21: case 25: { ElAutre *z = atlAutre("Zoe");
        if (z && hypotf(z->x - M.x, z->z - M.z) < 2.5f && RC.etat == RC_RIEN && AT.t > 1) {
            M.angle = atan2f(z->x - M.x, z->z - M.z); M.camAngle = M.angle + PI + 0.6f; IN.a = 1; atlSuite();
        } else if (atlAttendu(60000)) { verifier(0, "Zoé arrive à côté de nous"); ATL.phase = 99; }
        break; }
    case 22: case 26: verifier(RC.etat == RC_CHOIX && !strcmp(RC.cibleNom, "Zoe"), "A devant Zoé : Combattre / Échanger / Rien");
        if (ATL.phase == 22) capture("75-inviter");
        RC.sel = ATL.phase == 22 ? 0 : 1; IN.a = 1; atlSuite(); break;
    case 23: if (ETAT == E_COMBAT && B.pvp == 1) { verifier(B.nadv == 2 && !strcmp(B.nomDr, "Zoe"), "Zoé accepte : le combat commence, avec son équipe"); atlSuite(); }
        else if (atlAttendu(20000)) { verifier(0, "Zoé accepte le combat"); ATL.phase = 99; }
        break;
    case 24:                                   /* le combat : toujours la première attaque */
        if (ETAT == E_COMBAT) {
            if (B.etat == B_MENU) { if (!ATL.k) { ATL.k = 1; capture("76-combat-en-ligne"); break; } pvpChoisir(atlMeilleure(), -1); }
            else if (B.etat == B_ATTENTE && ATL.k == 1) { ATL.k = 2; capture("77-combat-attente"); }
            else if ((B.etat == B_SUITE || B.etat == B_INTRO) && fmodf(AT.t, 0.2f) < dt) IN.a = 1;
            if (atlAttendu(90000)) { verifier(0, "le combat en ligne se finit"); ATL.phase = 99; }
        } else if (ETAT == E_MONDE) {
            verifier(B.issue == 1 && P.equipe[0].pv == P.equipe[0].pvmax && P.victoires >= 1, "combat en ligne gagné ; l'équipe revient comme avant");
            atlSuite();
        }
        break;
    case 27: if (RC.etat == RC_ECHANGE) { verifier(!strcmp(RC.nom, "Zoe"), "Zoé accepte l'échange"); RC.sel = 0; IN.a = 1; atlSuite(); }
        else if (atlAttendu(20000)) { verifier(0, "Zoé accepte l'échange"); ATL.phase = 99; }
        break;
    case 28: if (RC.sien && RC.mien == 0) { capture("78-echange"); atlSuite(); } else if (atlAttendu(20000)) { verifier(0, "Zoé propose un Animone"); ATL.phase = 99; } break;
    case 29: RC.sel = P.n; IN.a = 1; atlSuite(); break;            /* Valider */
    case 30: if (RC.etat == RC_RIEN) { verifier(P.equipe[0].esp == espIdx("bulloutre") && P.equipe[0].niv == 6, "échange fait : Bulloutre de Zoé arrive dans l'équipe"); atlSuite(); }
        else if (atlAttendu(20000)) { verifier(0, "l'échange se conclut"); ATL.phase = 99; }
        break;
    /* ---- à deux contre un : Sam propose à Zoé de l'aider contre un dresseur ---- */
    case 31: if (AT.t > 1) { ATL.k = P.argent; verifier(enligneProposerCoop(NULL, "Dresseur d'essai", "pioupette:3, champichou:3", 120) && RC.etat == RC_COOP, "devant un dresseur, Zoé tout près : « Avec Zoe / Tout seul »");
        capture("79-coop-proposer"); atlSuite(); ATL.k = P.argent; } break;
    case 32: RC.sel = 0; IN.a = 1; atlSuite(); ATL.k = P.argent; break;
    case 33: if (ETAT == E_COMBAT && B.coop && B.pvp == 1) { verifier(!strcmp(B.allieNom, "Zoe") && B.nadv == 2, "Zoé accepte : à deux contre le dresseur"); atlSuite(); ATL.k = P.argent; }
        else if (atlAttendu(20000)) { verifier(0, "Zoé accepte de combattre à deux"); ATL.phase = 99; }
        break;
    case 34: { static int argent0, vu; if (!argent0) argent0 = P.argent;
        if (ETAT == E_COMBAT) {
            if (B.etat == B_MENU) { if (!vu) { vu = 1; capture("79-coop-combat"); break; } pvpChoisir(atlMeilleure(), -1); }
            else if ((B.etat == B_SUITE || B.etat == B_INTRO) && fmodf(AT.t, 0.2f) < dt) IN.a = 1;
            if (atlAttendu(90000)) { verifier(0, "le combat à deux se finit"); ATL.phase = 99; }
        } else if (ETAT == E_MONDE) { verifier(B.issue == 1 && P.argent == argent0 + 120, "gagné à deux : les pièces du dresseur"); atlSuite(); }
        break; }
    /* ---- le Village des Joueurs, avec le NAS : Zoé a le terrain 2 (tools/test_pc.sh) ; Sam prend le 1, lui écrit, reçoit sa réponse ---- */
    case 35: { static int fait; if (!fait) { if (ETAT == E_MONDE && AT.t > 1 && atlDuelClasse(0)) { fait = 1; AT.t = 0; } break; } }
        if (ETAT == E_MONDE && AT.t > 1) {
        mondeEntrer(QUARTIER, 24.5f, 5.5f);
        verifier(!strcmp(C.id, QUARTIER) && VQ.connu && !VQ.t[2].libre && !strcmp(VQ.t[2].nom, "Zoe") && VQ.t[2].nenc == 1 && VQ.t[2].nj == 3 && VQ.t[2].aFerme, "au village, le NAS dit où habite Zoé (son enclos, son jardin)");
        Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PANNEAU && C.pnj[i].terrain == 1) h = &C.pnj[i];
        if (h) { atDevant(h); histoireParler(h); }
        verifier(h && V.choix, "le panneau du terrain 1"); V.choixSel = 0; IN.a = 1; atlSuite(); } break;
    case 36: { M.nlignes = 0;
        cJSON *r = elDemande("quartier", NULL, 1), *t; int moi = 0; cJSON_ArrayForEach(t, cJSON_GetObjectItem(r, "terrains")) if (jnum(t, "n", 0) == 1) moi = (int)jnum(t, "moi", 0); cJSON_Delete(r);
        verifier(P.terrain == 1 && moi, "Sam prend le terrain 1 : le NAS le garde");
        Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_BOITE && C.pnj[i].terrain == 2) h = &C.pnj[i];
        if (h) { atDevant(h); histoireParler(h); }
        verifier(h && V.choix && V.nchoix == 4, "la boîte aux lettres de Zoé"); V.choixSel = 2; IN.a = 1; atlSuite(); break; }     /* les deux */
    case 37: verifier(V.choix, "quel petit mot ?"); V.choixSel = 0; IN.a = 1; sacAjouter("baie-douce", 1); atlSuite(); ATL.k2 = sacCompte("baie-douce"); break;
    case 38: { verifier(MN.page == PG_CADEAU, "puis quel cadeau ?"); int i = 0; while (i < VQ.nliste && strcmp(VQ.liste[i], "baie-douce")) i++; MN.sel = i; atlSuite(); break; }
    case 39: if (AT.t > .3f) { capture("84-village-cadeau"); IN.a = 1; atlSuite(); } break;
    case 40: verifier(M.nlignes && strstr(M.lignes[0], "Tu glisses ta lettre et ton cadeau") && sacCompte("baie-douce") == ATL.k2 - 1, "la lettre et le cadeau partent chez Zoé"); M.nlignes = 0;
        { /* Zoé répond (comme si elle écrivait depuis sa console) */
          char *z = lireFichier("/tmp/animone3d/zoe.json", NULL); cJSON *zj = z ? cJSON_Parse(z) : NULL; free(z);
          cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "id", jstr(zj, "id", "")); cJSON_AddStringToObject(c, "jeton", jstr(zj, "jeton", ""));
          cJSON_AddNumberToObject(c, "terrain", 1); cJSON_AddStringToObject(c, "texte", "Bienvenue, voisin !"); cJSON_AddStringToObject(c, "objet", "graine-baie");
          cJSON *r = elDemande("quartier_lettre", c, 0); verifier(r && jnum(r, "ok", 0), "Zoé écrit à Sam"); cJSON_Delete(r); cJSON_Delete(zj); }
        ATL.k = sacCompte("graine-baie");
        { Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_BOITE && C.pnj[i].terrain == 1) h = &C.pnj[i];
          if (h) { atDevant(h); histoireParler(h); } }
        verifier(M.nlignes >= 2 && strstr(M.lignes[0], "Zoe") && strstr(M.lignes[0], "Bienvenue") && sacCompte("graine-baie") == ATL.k + 1, "Sam ouvre sa boîte : la lettre de Zoé et son cadeau");
        atCamLibre(); atlSuite(); break;
    case 41: if (AT.t > .4f) { capture("85-village-boite"); atlSuite(); } break;
    case 42: { M.nlignes = 0;
        /* sa ferme, par le panneau de son terrain : on y arrose pour elle, et on revient au village */
        { Habitant *pa = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].terrain == 2 && C.pnj[i].sorte != HB_BOITE) pa = &C.pnj[i];
          verifier(pa && villagePanneau(pa) && V.choix, "le panneau de Zoé propose de visiter sa ferme"); V.choix = 0; M.nlignes = 0; panneauChoix(0);
          int av = P.argent; verifier(fermeVisite() && fermeVue()->nbete == 1 && voisinArroser(2, "ferme:3") && P.argent > av, "à la ferme de Zoé, on arrose sa plante"); M.nlignes = 0;
          for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, QUARTIER)) { Passage q = C.pass[i]; if (!villagePassage(&q)) mondeEntrer(q.carte, q.vx + .5f, q.vy + .5f); break; }
          verifier(quartierIci() && !VQ.visite, "le chemin de la ferme ramène au village"); M.nlignes = 0; }
        Passage *p2 = NULL; for (int i = 0; i < C.npass; i++) if (C.pass[i].terrain == 2 && !strcmp(C.pass[i].carte, "ma-maison")) p2 = &C.pass[i];
        Passage a = p2 ? *p2 : (Passage){0};
        verifier(p2 && villagePassage(&a) == 0 && VQ.visite, "la porte de Zoé s'ouvre");
        mondeEntrer(a.carte, a.vx + .5f, a.vy + .5f);
        verifier(C.maison && strstr(M.info, "Zoe"), "en visite chez Zoé");
        /* un mot dans son livre d'or, et sa plante qui a soif (maison_plus.h) : le NAS les garde (vérifié par tools/test_pc.sh) */
        verifier(motLaisser(2) && motLaisser(0), "un mot dans le livre d'or de Zoé (le nouveau remplace l'ancien)");
        mondeEntrer("ma-maison-veranda", 3.5f, 2.6f); int ar = P.argent; verifier(C.maison && VQ.visite && voisinArroser(2, "ma-maison-veranda:101") && P.argent > ar, "on arrose sa plante, dans sa véranda");
        { cJSON *r = elDemande("quartier", NULL, 1), *t, *jj; int ok = 0; cJSON_ArrayForEach(t, cJSON_GetObjectItem(r, "terrains")) if (jnum(t, "n", 0) == 2) cJSON_ArrayForEach(jj, cJSON_GetObjectItem(t, "jardin")) ok |= !strcmp(jstr(jj, "ou", ""), "ma-maison-veranda:101") && jnum(jj, "arrose", 0) == 1; cJSON_Delete(r); verifier(ok, "le NAS la dit arrosée pour tout le monde"); }
        verifier(!voisinArroser(2, "ma-maison-veranda:101"), "pas deux fois la même"); M.nlignes = 0;
        mondeEntrer("bourg-trefle", 32.5f, 11.5f); atlSuite(); break; }
    /* ---- les concours des mini-jeux : le score part au NAS, le pupitre montre le classement de la semaine ---- */
    case 43: { int avant = P.argent; mondeEntrer("salle-dunebourg", 6.5f, 8.2f);
        Habitant *b = NULL, *pu = NULL; for (int i = 0; i < C.npnj; i++) { if (C.pnj[i].sorte == HB_MINIJEU && !strcmp(C.pnj[i].role, "course")) b = &C.pnj[i];
            if (C.pnj[i].sorte == HB_CONCOURS && !strcmp(C.pnj[i].role, "jeu:course")) pu = &C.pnj[i]; }
        if (b) { atDevant(b); histoireParler(b); }
        verifier(b && minijeuActif(), "la borne de la course");
        mjDemarrer(0); MG.pos[0] = 99; MG.t = 5; MJT.force = 1; MJT.a[0] = 1; minijeuMaj(1 / 30.f); MJT.force = 0;
        verifier(MG.etat == MJE_FIN && MG.score[0] == 55 && MG.envoye && P.argent > avant, "la course gagnée en 5 s : 55 points, le score part au concours");
        MG.etat = MJE_AUCUN;
        if (pu) { atDevant(pu); histoireParler(pu); }
        int vu = 0; for (int k = 0; k < M.nlignes; k++) if (strstr(M.lignes[k], "1. Sam : 55")) vu = 1;
        verifier(pu && vu, "au pupitre : Sam est premier de la semaine avec 55");
        M.nlignes = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); atlSuite(); break; }
    /* ---- les photos du village (album.h, proposition 9) : Sam partage une photo, le panneau du village la montre, un cœur ---- */
    case 44: if (AT.t > .5f) { mondeEntrer(QUARTIER, 24.5f, 5.5f);
        Habitant *pa = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PHOTOS) pa = &C.pnj[i];
        verifier(pa != NULL, "le panneau des photos est au Village des Joueurs");
        albumLire(); int avant = AL.n; photoPrendre(); verifier(AL.n == avant + 1 || AL.n == MAXPHOTOS, "une photo dans l'album");
        verifier(albumPartager(AL.n - 1), "la photo part au panneau du village (NAS)");
        if (pa) { atDevant(pa); histoireParler(pa); }
        verifier(AL.ouvert && AL.village && ALV.n >= 1 && !strcmp(ALV.p[0].nom, "Sam"), "au panneau : la photo de Sam");
        albumAimer(0); verifier(ALV.p[0].moi && ALV.p[0].aime == 1, "un cœur sur la photo");
        albumAimer(0); verifier(!ALV.p[0].moi && ALV.p[0].aime == 0, "le cœur s'enlève");
        albumAimer(0); verifier(albumVillageTex(0) != 0, "l'image de la photo vient du NAS");
        atlSuite(); } break;
    case 45: if (AT.t > .4f) { capture("99-photos-village"); atlSuite(); } break;
    case 46: ALV.vue = 0; atlSuite(); break;
    case 47: if (AT.t > .4f) { capture("99b-photo-village"); atlSuite(); } break;
    case 48: AL.ouvert = 0; ALV.vue = -1; mondeEntrer("bourg-trefle", 32.5f, 11.5f); atlSuite(); break;
    /* l'événement en ligne du 13 décembre (evenements3d.h) : ce que je trouve compte pour tous, Lina partage et cache une surprise, un panier pour elle */
    case 49: M.nlignes = 0;      /* on attend en temps du jeu : une machine lente fait peu d'images par seconde */
        if (!ATL.k) { ATL.k = 1; EV.force = 1; mondeEntrer("bourg-trefle", 31.5f, 10.5f); evtChoisir(); evtPlacerCarte(); verifier(evtOn() && !strcmp(EV.cle, "noel:2026") && EV.np > 0, "en ligne : la tournée des paquets"); sacAjouter("petit-paquet", 20); AT.t = 0; }
        else if (ATL.k == 1) { if (AT.t < 4) break; ATL.k = 2;      /* le NAS sait que je suis sur la carte de Lina */
            if (EV.np) { evtEssaiPres(0); EV.p[0].or = 0; evtInteragir(); } }
        else if (EV.commun >= 3 && P.evt.part > 0) { verifier(P.evt.n == 1 && EV.commun == 3, "ma trouvaille et celles de Lina s'ajoutent"); atlSuite(); } else if (AT.t > 40) { SDL_Log("[test] à tous %d, moi %d, reçu %d", EV.commun, P.evt.n, P.evt.part); verifier(0, "le NAS compte les trouvailles, Lina partage les siennes"); atlSuite(); } break;
    case 50: M.nlignes = 0; if (!ATL.k && EV.nc) { ATL.k = 1; ATL.k2 = P.evt.n; verifier(!strcmp(EV.c[0].nom, "Lina"), "Lina a caché une surprise ici"); mondeEntrer("bourg-trefle", EV.c[0].x + .5f, EV.c[0].z + 1.5f); M.angle = PI; M.camAngle = 0; AT.t = 0; } else if (ATL.k == 1 && AT.t > 1) { ATL.k = 2; capture("88-evenement-surprise"); }
        else if (ATL.k == 2) { M.x = EV.nc ? EV.c[0].x + .5f : M.x; M.z = EV.nc ? EV.c[0].z + 1.2f : M.z; int i = evtDevant(); verifier(i >= 100, "la surprise de Lina, devant moi"); if (i >= 100) evtSurprise(i - 100); verifier(P.evt.n > ATL.k2, "je la prends : des paquets pour moi"); M.nlignes = 0; atlSuite(); }
        else if (AT.t > 40) { verifier(0, "la surprise de Lina arrive"); atlSuite(); } break;
    case 51: M.nlignes = 0; if (!ATL.k) { ATL.k = 1; menuOuvrir(); evtPageOuvrir(); EV.onglet = EO_AMIS; evtAmisLire(); int l = -1; for (int i = 0; i < EV.nami; i++) if (!strcmp(EV.ami[i].nom, "Lina")) l = i; ATL.k2 = sacCompte("petit-paquet"); verifier(EV.nami == 2 && l >= 0, "la page : mes amis"); if (l >= 0) { MN.sel = l + 1; evtOffrir(l); verifier(EV.ami[l].fait && sacCompte("petit-paquet") == ATL.k2 - 3, "un panier surprise pour Lina"); } AT.t = 0; }
        else if (AT.t > .5f) { capture("89-evenement-amis"); atlSuite(); } break;
    case 52: if (!ATL.k) { ATL.k = 1; EV.onglet = EO_VILLAGE; MN.sel = 0; MN.msgT = 0; AT.t = 0; } else if (AT.t > .4f) { capture("89b-evenement-village"); atlSuite(); } break;
    case 53: MN.page = PG_AUCUNE; ATL.k = EV.caches; evtCacher(); verifier(EV.caches == ATL.k - 1, "cacher une surprise à mes pieds"); EV.force = 0; evtChoisir(); atlSuite(); break;
    case 54: if (titreEssaiEnvoi()) atlSuite(); break;
    default: enligneQuitter(); SDL_Log("[test] fini : %d erreur(s)", AT.erreurs); return 1;
    }
    return 0;
}
/* la deuxième console (Zoé, partie créée par tools/test_pc.sh) : elle rejoint Sam, accepte son combat et son échange */
static int autotestZoe(float dt) {
    heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; VUE_DRESSEURS = 0;
    if (ETAT == E_MONDE && ATL.phase >= 1 && ATL.phase < 12) {          /* toujours juste à côté de Sam */
        ElAutre *s = atlAutre("Sam");
        if (s && hypotf(s->x - M.x, s->z - M.z) > 2.2f) { M.x = s->x + 1.3f; M.z = s->z + .4f; M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; }
        if (s) M.angle = atan2f(s->x - M.x, s->z - M.z);
        M.nlignes = 0;
    }
    if (ATL.phase && SDL_GetTicks() - ATL.t0 > 120000) { verifier(0, "Zoé : le scénario avance"); ATL.phase = 99; }
    switch (ATL.phase) {
    case 0: if (AT.t > 0.5f) {
        cJSON *r = elDemande("parties", NULL, 0), *p; const char *id = "";
        cJSON_ArrayForEach(p, cJSON_GetObjectItem(r, "parties")) if (!strcmp(jstr(p, "nom", ""), "Zoe")) id = jstr(p, "id", "");
        cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "id", id); cJSON_AddStringToObject(c, "code", "1111");
        cJSON *o = elDemande("ouvrir", c, 0);
        verifier(o && jstr(o, "jeton", "")[0], "Zoé ouvre sa partie");
        if (o && jstr(o, "jeton", "")[0]) eluOuvert(o);
        cJSON_Delete(o); cJSON_Delete(r); atlSuite(); } break;
    case 1: if (RC.etat == RC_RECU) { verifier(RC.defiGenre == G_COMBAT && !strcmp(RC.defiNom, "Sam"), "Zoé : Sam veut combattre"); capture("80-zoe-invitation"); atlSuite(); } break;
    case 2: RC.sel = 0; IN.a = 1; atlSuite(); break;
    case 3: if (ETAT == E_COMBAT && B.pvp == 2) { verifier(!strcmp(B.nomDr, "Sam"), "Zoé : le combat commence (Sam calcule les tours)"); atlSuite(); } break;
    case 4:
        if (ETAT == E_COMBAT) {
            if (B.etat == B_MENU) pvpChoisir(atlMeilleure(), -1);
            else if ((B.etat == B_SUITE || B.etat == B_INTRO) && fmodf(AT.t, 0.2f) < dt) { if (!ATL.k && B.iev > 2 && B.ev[B.iev].type == EV_MSG && strstr(B.ev[B.iev].txt, "utilise")) { ATL.k = 1; capture("81-zoe-combat"); } else IN.a = 1; }
        } else if (ETAT == E_MONDE) { verifier(B.issue == 2 && P.equipe[0].pv == P.equipe[0].pvmax, "Zoé : combat perdu, équipe comme avant"); atlSuite(); }
        break;
    case 5: if (RC.etat == RC_RECU) { verifier(RC.defiGenre == G_ECHANGE, "Zoé : Sam veut échanger"); RC.sel = 0; IN.a = 1; atlSuite(); } break;
    case 6: if (RC.etat == RC_ECHANGE) { RC.sel = 0; IN.a = 1; atlSuite(); } break;
    case 7: if (RC.sien && RC.mien == 0 && RC.valSien) { RC.sel = P.n; IN.a = 1; atlSuite(); } break;
    case 8: if (RC.etat == RC_RIEN) { verifier(P.equipe[0].esp == espIdx("braisou"), "Zoé : échange fait, elle reçoit l'Animone de Sam"); atlSuite(); } break;
    case 9: if (RC.etat == RC_RECU) { verifier(RC.defiGenre == G_COOP && !strcmp(RC.defiContre, "Dresseur d'essai"), "Zoé : Sam demande de l'aide contre un dresseur"); capture("82-zoe-coop-invitation"); atlSuite(); } break;
    case 10: RC.sel = 0; IN.a = 1; ATL.k = P.argent; atlSuite(); ATL.k = P.argent; break;
    case 11:
        if (ETAT == E_COMBAT) {
            if (B.etat == B_MENU) { pvpChoisir(atlMeilleure(), -1); if (!ATL.k2++) capture("83-zoe-coop-combat"); }
            else if ((B.etat == B_SUITE || B.etat == B_INTRO) && fmodf(AT.t, 0.2f) < dt) IN.a = 1;
        } else if (ETAT == E_MONDE && AT.t > 1) { verifier(B.issue == 1 && P.argent == ATL.k + 120, "Zoé : gagné à deux, elle aussi reçoit les pièces"); atlSuite(); }
        break;
    case 12: ATL.t0 = SDL_GetTicks(); if (AT.t > 1 && atlDuelClasse(1)) atlSuite(); break;      /* (atlDuelClasse a son propre délai) */
    default: enligneQuitter(); SDL_Log("[test] fini : %d erreur(s)", AT.erreurs); return 1;
    }
    return 0;
}


/* ---- tools/test_pc.sh tactile : au doigt, sur un écran de téléphone (ANIMONE3D_ECRAN=1600x720, ANIMONE3D_TACTILE=1) :
   l'interface plus grande, les boutons Menu / A / Retour, deux touchers pour changer une option, l'astuce
   « Rencontres désactivées », le combat au doigt, puis les pages du menu. Captures 90 à 98. ---- */
static void attTap(float x, float y) { IN.tap = 1; IN.tx = x; IN.ty = y; }
static int ATL_ESP;
static void attLigne(int k) { float x, y, w, h; listeZone(&x, &y, &w, &h); attTap(x + w / 3, y + k * (h + 6 * ECH) + h / 2); }      /* la ligne k d'une liste */
static void attBouton(int quoi) {                 /* un bouton de la page (tactile.h) : il doit exister et tenir à l'écran */
    BoutonT b[TAC_MAX]; int n = tacBoutons(b);
    for (int i = 0; i < n; i++) if (b[i].quoi == quoi) {
        if (b[i].x < 0 || b[i].x + b[i].w > W || b[i].y < 0 || b[i].y + b[i].h > DH || textW(b[i].nom, 16) > b[i].w) verifier(0, "au doigt : un bouton sort de l'écran");
        attTap(SXv(b[i].x + b[i].w / 2), SYv(b[i].y + b[i].h / 2)); return; }
    SDL_Log("[test] bouton %d absent (page %d)", quoi, MN.page); verifier(0, "au doigt : le bouton existe");
}
/* un vrai doigt (les événements de SDL) : posé, il glisse, il se lève */
static void attDoigt(int type, float x, float y) { SDL_Event e; memset(&e, 0, sizeof e); e.type = type; e.tfinger.fingerId = 7; e.tfinger.x = x / ECR_L; e.tfinger.y = y / ECR_H; entreesEvenement(&e); }
static void attGeste(float x, float y, float dx, float dy) {
    attDoigt(SDL_FINGERDOWN, x, y); for (int i = 1; i <= 4; i++) attDoigt(SDL_FINGERMOTION, x + dx * i / 4, y + dy * i / 4); attDoigt(SDL_FINGERUP, x + dx, y + dy);
}
static void attBalaye(int sens) { attGeste(ECR_L / 2, ECR_H / 2, -sens * ECR_H * .3f, 6); }       /* 1 : vers la gauche */
#include "jeux3d_essai.h"
#include "quetes3d_essai.h"
#include "evenements3d_essai.h"
#include "musee_essai.h"
#include "domaine_essai.h"
#include "rocher_essai.h"
static void attGlisse(float dy) { attGeste(ECR_L / 4, ECR_H * .7f, 3, dy); }
static int autotestTactile(float dt) {
    heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); VUE_DRESSEURS = 0;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    switch (ATL.phase) {
    case 0: OPT.rencontres = 1; if (AT.t > 0.5f) {
            verifier(TACTILE && UI_GRAND && fabsf(ECH * 576 - ECR_H) < 2, "au doigt : l'interface est plus grande (576 de haut)");
            ATL.phase = 901; } break;
    case 901: if (titreEssaiDoigt()) { ATL.phase = 0; atlSuite(); } break;
    case 1: if (AT.t > 0.5f) { IN.a = 1; atlSuite(); } break;
    case 2: if (AT.t < 0.3f) break;
        if (M.nlignes) { if (fmodf(AT.t, 0.3f) < dt) attTap(ECR_L / 2, ECR_H / 2); break; }    /* toucher l'écran fait avancer le dialogue */
        verifier(ETAT == E_MONDE, "au doigt : le dialogue avance en touchant l'écran");
        M.camAngle = 0.8f; M.x = 30.5f; M.z = 11.5f; M.caseX = 30; M.caseZ = 11; M.y = hauteurSol(M.x, M.z); atlSuite();
        { const char *e = getenv("ANIMONE3D_ETAPE"); if (e && atoi(e) > 3) ATL.phase = atoi(e); } break;      /* essais : sauter à une étape (107 : la Place des Jeux) */
    case 3: if (AT.t > 0.6f) { capture("91-tactile-monde"); atlSuite(); } break;
    case 4: attTap(ECR_L - 90 * ECH, 50 * ECH); atlSuite(); break;                        /* le bouton Menu */
    case 5: if (AT.t > 0.3f) { verifier(MN.page == PG_MENU, "au doigt : le bouton Menu ouvre le menu"); capture("92-tactile-menu"); atlSuite(); } break;
    case 6: { float bx, by, bw, bh; menuBarreRect(1, &bx, &by, &bw, &bh);       /* toucher « Sac » (la barre du bas) */
        attTap(SXv(bx + bw / 2), SYv(by + bh / 2)); atlSuite(); break; }
    case 7: if (AT.t > 0.3f && !ATL.k) { verifier(MN.page == PG_SAC, "au doigt : toucher « Sac » ouvre le sac"); capture("96-tactile-sac"); ATL.k = 1; }
        else if (ATL.k) { float rx, ry, rw, rh; retourZone(&rx, &ry, &rw, &rh); attTap(rx + rw / 2, ry + rh / 2); atlSuite(); } break;
    case 8: verifier(MN.page == PG_MENU, "au doigt : le bouton Retour revient au menu"); attTap(20 * ECH, ECR_H / 2); ATL.phase = 30; ATL.t0 = SDL_GetTicks(); AT.t = 0; break;
    case 30: verifier(MN.page == PG_AUCUNE, "au doigt : toucher à côté du menu le ferme"); menuOuvrir(); pageOuvrir(PG_OPTIONS); OPT.rencontres = 1; ATL.phase = 9; AT.t = 0; break;
    case 9: attTap(lx + lw / 2, ly + 2 * (lh + 6 * ECH) + lh / 2); atlSuite(); break;         /* « Rencontres » : un premier toucher */
    case 10: if (AT.t > 0.3f) { verifier(MN.sel == 2 && OPT.rencontres == 1, "au doigt : un premier toucher choisit l'option sans la changer"); capture("93-tactile-options"); attTap(lx + lw / 2, ly + 2 * (lh + 6 * ECH) + lh / 2); atlSuite(); } break;
    case 11: verifier(OPT.rencontres == 0, "au doigt : un deuxième toucher la change"); MN.page = PG_AUCUNE;
        mondeEntrer("route-1", 1.5f, 1.5f); atlSuite(); break;
    case 12: { int ok = 0;                                                                        /* dans les herbes, rencontres coupées : l'astuce */
        for (int y = 1; y < C.H - 1 && !ok; y++) for (int x = 1; x < C.L - 1 && !ok; x++) if (C.herbe[y][x] && !C.bloque[y][x]) {
            M.x = x + .5f; M.z = y + .5f; M.caseX = x; M.caseZ = y; M.y = hauteurSol(M.x, M.z); ok = 1; }
        M.pasSansRencontre = 0; essayerRencontre();
        verifier(ETAT == E_MONDE && M.infoT > 0 && strstr(M.info, "Rencontres désactivées"), "dans les herbes, rencontres coupées : le jeu le dit");
        atlSuite(); break; }
    case 13: if (AT.t > 0.4f) { capture("94-tactile-astuce"); atlSuite(); } break;
    case 14: { OPT.rencontres = 1; C.taux = 100; M.pasSansRencontre = 0; essayerRencontre(); C.taux = 12;
            verifier(ETAT == E_COMBAT, "rencontres remises : un Animone sort des herbes"); atlSuite(); } break;
    case 15: if (B.etat == B_MENU && AT.t > 1.2f) { capture("95-tactile-combat"); atlSuite(); } else if (AT.t > 12) { verifier(0, "le menu du combat"); ATL.phase = 17; } break;
    case 16: { float w = 250 * ECH, h = 62 * ECH, x0 = ECR_L - 2 * w - 50 * ECH, y0 = ECR_H - 2 * h - 44 * ECH;   /* « Fuite » au doigt */
        if (B.etat == B_MENU) attTap(x0 + w + 12 * ECH + w / 2, y0 + h + 10 * ECH + h / 2);
        else if (B.etat == B_SUITE && fmodf(AT.t, 0.3f) < dt) attTap(ECR_L / 2, ECR_H / 2);
        if (ETAT == E_MONDE) { verifier(1, "au doigt : fuir le combat"); atlSuite(); } else if (AT.t > 8) { verifier(0, "au doigt : fuir le combat"); atlSuite(); } break; }
    case 17: if (AT.t > 0.3f) { MN.page = PG_AUCUNE; dire("Bonjour ! Au doigt, on touche l'écran pour lire la suite d'une conversation."); atlSuite(); } break;
    case 18: if (AT.t > 0.3f) { capture("97-tactile-dialogue"); M.nlignes = 0; atlSuite(); ATL.phase = getenv("ANIMONE3D_ETAPE") ? atoi(getenv("ANIMONE3D_ETAPE")) : 40; } break;      /* (essais : sauter plus loin) */
    /* les pages du menu au doigt (tactile.h) : chaque bouton, balayer, glisser (demande de steve, 2026-12-22). Captures 98. */
    case 40: if (!ATL.k) { ATL.k = 1; AT.t = 0; P.n = 0; for (int i = 0; i < 6; i++) P.equipe[P.n++] = nouveauMon(i * 3, 8 + i); P.nres = 0; for (int i = 0; i < 9; i++) P.reserve[P.nres++] = nouveauMon(30 + i, 5 + i);
            for (int i = 0; i < 60; i++) P.vus[i] = P.attrapes[i] = 1; snprintf(P.equipe[2].tenu, sizeof P.equipe[2].tenu, "baie-douce"); ATL_ESP = P.equipe[2].esp; menuOuvrir(); pageOuvrir(PG_EQUIPE); attLigne(2); }
        else if (AT.t > .25f) { verifier(MN.page == PG_EQUIPE && MN.sel == 2, "au doigt : un toucher dans l'équipe choisit un Animone"); capture("98a-tactile-equipe"); atlSuite(); } break;
    case 41: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_TETE); }
        else if (AT.t > .25f) { verifier(MN.page == PG_EQUIPE && P.equipe[0].esp == ATL_ESP && MN.sel == 0, "au doigt : le bouton « Mettre en tête » de l'équipe change l'Animone de tête"); atlSuite(); } break;
    case 42: if (!ATL.k) { ATL.k = 1; AT.t = 0; attLigne(0); }
        else if (AT.t > .25f) { verifier(MN.page == PG_FICHE && MN.fiche == 0, "au doigt : un deuxième toucher ouvre la fiche"); capture("98b-tactile-fiche"); atlSuite(); } break;
    case 43: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBalaye(1); }
        else if (AT.t > .25f) { verifier(MN.fiche == 1, "au doigt : balayer la fiche vers la gauche : l'Animone suivant"); atlSuite(); } break;
    case 44: if (!ATL.k) { ATL.k = 1; AT.t = 0; attTap(ECR_L / 2, ECR_H / 2); }
        else if (AT.t > .25f) { verifier(MN.page == PG_FICHE, "au doigt : toucher la fiche ne la ferme pas"); atlSuite(); } break;
    case 45: if (!ATL.k) { ATL.k = 1; AT.t = 0; ATL_ESP = P.equipe[1].esp; attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(P.equipe[0].esp == ATL_ESP && MN.fiche == 0, "au doigt : « Mettre en tête » de la fiche"); atlSuite(); } break;
    case 46: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_CARNET); }
        else if (AT.t > .25f) { verifier(ficheCarnet == 1, "au doigt : le bouton « Carnet de vie »"); capture("98c-tactile-carnet-de-vie"); atlSuite(); } break;
    case 47: if (!ATL.k) { ATL.k = 1; AT.t = 0; ficheCarnet = 0; MN.fiche = 1; attBouton(PB_Y); }
        else if (AT.t > .25f) { verifier(!P.equipe[1].tenu[0], "au doigt : le bouton « Reprendre l'objet »"); atlSuite(); } break;
    case 48: if (!ATL.k) { ATL.k = 1; AT.t = 0; menuOuvrir(); pageOuvrir(PG_DEX); attBouton(PB_RB); }
        else if (AT.t > .25f) { verifier(MN.premier == 20 && MN.sel == 20, "au doigt : le bouton « Page > » tourne la page de l'Animopédia"); capture("98d-tactile-animopedia"); atlSuite(); } break;
    case 49: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBalaye(1); }
        else if (AT.t > .25f) { verifier(MN.premier == 40 && MN.sel == 40, "au doigt : balayer tourne la page de l'Animopédia"); atlSuite(); } break;
    case 50: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBalaye(-1); }
        else if (AT.t > .25f) { verifier(MN.premier == 20, "au doigt : balayer dans l'autre sens : la page d'avant"); atlSuite(); } break;
    case 51: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_LB); }
        else if (AT.t > .25f) { verifier(MN.premier == 0, "au doigt : le bouton « < Page »"); atlSuite(); } break;
    case 52: if (!ATL.k) { ATL.k = 1; AT.t = 0; attGlisse(-200 * ECH); }
        else if (AT.t > .25f) { verifier(MN.premier == 10 && MN.sel == 10, "au doigt : glisser vers le haut fait défiler l'Animopédia (deux rangées)"); atlSuite(); } break;
    case 53: if (!ATL.k) { ATL.k = 1; AT.t = 0; MN.premier = 460 - 460 % 20; MN.sel = NESP - 1; attBouton(PB_RB); }
        else if (AT.t > .25f) { verifier(MN.sel == NESP - 1 && MN.premier == (NESP - 1) / 20 * 20, "au doigt : la dernière page : on ne va pas plus loin"); atlSuite(); } break;
    case 54: if (!ATL.k) { ATL.k = 1; AT.t = 0; float x, y, w, h; retourZone(&x, &y, &w, &h); attTap(x + w / 2, y + h / 2); }
        else if (AT.t > .25f) { verifier(MN.page == PG_MENU, "au doigt : le bouton Retour de l'Animopédia"); atlSuite(); } break;
    case 55: if (!ATL.k) { ATL.k = 1; AT.t = 0; menuOuvrir(); pageOuvrir(PG_BADGES); attBouton(PB_RB); }
        else if (AT.t > .25f) { verifier(BADGES[MN.sel].region == 2, "au doigt : les badges : le bouton « Région > »"); capture("98e-tactile-badges"); atlSuite(); } break;
    case 56: if (!ATL.k) { ATL.k = 1; AT.t = 0; float x0 = (W - 4 * 280 - 3 * 20) / 2.f; ATL.k2 = MN.sel; attTap(SXv(x0 + 2 * 300 + 100), SYv(180)); }
        else if (AT.t > .25f) { verifier(MN.sel == ATL.k2 + 2, "au doigt : toucher un badge le choisit"); atlSuite(); } break;
    case 57: if (!ATL.k) { ATL.k = 1; AT.t = 0; P.n = 0; for (int i = 0; i < 6; i++) P.equipe[P.n++] = nouveauMon(i * 3, 8 + i); P.nres = 0; for (int i = 0; i < 9; i++) P.reserve[P.nres++] = nouveauMon(30 + i, 5 + i);
            for (int i = 0; i < 60; i++) P.vus[i] = P.attrapes[i] = 1; snprintf(P.equipe[2].tenu, sizeof P.equipe[2].tenu, "baie-douce"); ATL_ESP = P.equipe[2].esp; menuOuvrir(); pageOuvrir(PG_SUCCES); attBouton(PB_TITRES); }
        else if (AT.t > .25f) { verifier(MN.page == PG_TITRES, "au doigt : les onglets Médailles, Titres, Saison"); capture("98f-tactile-titres"); atlSuite(); } break;
    case 58: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_SAISON); }
        else if (AT.t > .25f) { verifier(MN.page == PG_SAISON, "au doigt : l'onglet Saison"); capture("98g-tactile-saison"); atlSuite(); } break;
    case 59: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_MEDAILLES); }
        else if (AT.t > .25f) { verifier(MN.page == PG_SUCCES, "au doigt : l'onglet Médailles"); capture("98h-tactile-medailles"); atlSuite(); } break;
    case 60: if (!ATL.k) { ATL.k = 1; AT.t = 0; menuOuvrir(); pageOuvrir(PG_EQUIPE); attBouton(PB_Y); }
        else if (AT.t > .25f) { verifier(MN.page == PG_RESERVE && !V.resMode, "au doigt : le bouton « Réserve » de l'équipe"); capture("98i-tactile-reserve"); atlSuite(); } break;
    case 61: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_Y); }
        else if (AT.t > .25f) { verifier(V.resMode == 2, "au doigt : la réserve : le bouton « Déposer »"); atlSuite(); } break;
    case 62: if (!ATL.k) { ATL.k = 1; AT.t = 0; ATL.k2 = P.nres; attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(P.n == 5 && P.nres == ATL.k2 + 1, "au doigt : un Animone de l'équipe va dans la réserve"); atlSuite(); } break;
    case 63: if (!ATL.k) { ATL.k = 1; AT.t = 0; attLigne(1); }
        else if (AT.t > .25f) { verifier(MN.sel == 1 && P.n == 5, "au doigt : un toucher dans la réserve choisit sans rien déplacer"); atlSuite(); } break;
    case 64: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(P.n == 6 && P.nres == ATL.k2, "au doigt : le bouton « Prendre »"); atlSuite(); } break;
    case 65: if (!ATL.k) { ATL.k = 1; AT.t = 0; attGlisse(-130 * ECH); }
        else if (AT.t > .25f) { verifier(MN.premier > 0, "au doigt : glisser fait défiler la réserve"); atlSuite(); } break;
    case 66: if (!ATL.k) { ATL.k = 1; AT.t = 0; menuOuvrir(); pageOuvrir(PG_GUIDE); guideCharger(); MN.sel = 0; attBouton(PB_D); }
        else if (AT.t > .25f) { verifier(guideHaut == 1, "au doigt : le guide : « La suite »"); capture("98j-tactile-guide"); atlSuite(); } break;
    case 67: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_G); }
        else if (AT.t > .25f) { verifier(guideHaut == 0, "au doigt : le guide : « < » revient au paragraphe d'avant"); atlSuite(); } break;
    case 68: if (!ATL.k) { ATL.k = 1; AT.t = 0; menuOuvrir(); pageOuvrir(PG_OPTIONS); OPT.mus = 5; MN.sel = 6; attBouton(PB_G); }
        else if (AT.t > .25f) { verifier(OPT.mus == 4, "au doigt : les options : « < » baisse la musique"); capture("98k-tactile-options"); atlSuite(); } break;
    case 69: if (!ATL.k) { ATL.k = 1; AT.t = 0; OPT.grand = 0; optionsAppliquer(); attBalaye(1); }
        else if (AT.t > .25f) { verifier(UI_GRAND == 0, "au doigt : la taille « Normale » de l'interface reste quand on touche l'écran"); atlSuite(); } break;
    case 70: if (!ATL.k) { ATL.k = 1; AT.t = 0; OPT.grand = -1; UI_GRAND = 1; GRAND_OPT = -1; grOuvrir(); MN.sel = 2 * AP_CHEVEUX; ATL.k2 = lookPiece(&P.look, AP_CHEVEUX); attBouton(PB_D); }
        else if (AT.t > .25f) { verifier(lookPiece(&P.look, AP_CHEVEUX) != ATL.k2, "au doigt : Mon apparence : « > » change la coiffure"); capture("98l-tactile-apparence"); atlSuite(); } break;
    case 71: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_G); }
        else if (AT.t > .25f) { verifier(lookPiece(&P.look, AP_CHEVEUX) == ATL.k2, "au doigt : Mon apparence : « < » revient"); atlSuite(); } break;
    case 72: if (!ATL.k) { ATL.k = 1; AT.t = 0; menuOuvrir(); pageOuvrir(PG_SAC); P.nsac = 0; cJSON *o; cJSON_ArrayForEach(o, cJSON_GetObjectItem(OBJETS, "objets")) if (P.nsac < 40) sacAjouter(jstr(o, "id", ""), 2);
            sacOnglet(0); float fx, fy, fw, fh; e2Toile(); sacFlecheRect(1, &fx, &fy, &fw, &fh); attTap(SXv(fx + fw / 2), SYv(fy + fh / 2)); }
        else if (AT.t > .25f) { int l[MAX_SAC + 1]; sacListe(l); verifier(sacHaut == 1 && MN.sel == l[SAC_COLS], "au doigt : la flèche du sac fait défiler"); capture("98m-tactile-sac"); atlSuite(); } break;
    case 73: if (!ATL.k) { ATL.k = 1; AT.t = 0; MN.page = PG_AUCUNE; for (int i = 0; i < 12 && i < NQU; i++) { char d[64]; snprintf(d, sizeof d, "quete:%s", QU[i].id); poserDrap(d); } M.nlignes = 0; carnetOuvrir(); { int l[64]; ATL.k2 = carnetListe(l, 64); } attGlisse(-140 * ECH); }
        else if (AT.t > .25f) { verifier(H.carnet && (ATL.k2 <= 7 || H.carnetTop > 0), "au doigt : le carnet de quêtes défile au doigt"); capture("98n-tactile-carnet"); atlSuite(); } break;
    case 74: if (!ATL.k) { ATL.k = 1; AT.t = 0; attTap(SXv(135), SYv(48)); }
        else if (AT.t > .25f) { verifier(!H.carnet, "au doigt : le bouton Retour du carnet"); atlSuite(); } break;
    case 75: if (!ATL.k) { ATL.k = 1; AT.t = 0; M.nlignes = 0; ATL.k2 = 0; calinOuvrir(0); float x, y, w, h, e = ECH; ECH = saccEch(); calinFleche(1, &x, &y, &w, &h); ECH = e; attTap(x + w / 2, y + h / 2); }
        else if (AT.t > .25f) { verifier(V.calin && V.calinQui == 1, "au doigt : le câlin : un autre Animone"); capture("98o-tactile-calin"); atlSuite(); } break;
    case 76: if (!ATL.k) { ATL.k = 1; AT.t = 0; float x, y, w, h, e = ECH; ECH = saccEch(); calinBouton(3, &x, &y, &w, &h); ECH = e; attTap(x + w / 2, y + h / 2); }
        else if (AT.t > .25f) { verifier(!V.calin, "au doigt : le câlin : « Fini »"); atlSuite(); } break;
    case 77: if (!ATL.k) { ATL.k = 1; AT.t = 0; albumOuvrir(); AL.n = 8; for (int i = 0; i < 8; i++) { memset(&AL.ph[i], 0, sizeof AL.ph[i]); snprintf(AL.ph[i].lieu, sizeof AL.ph[i].lieu, "Photo %d", i + 1); } AL.sel = 0; mjToile(); attTap(vx(920), vy(VH - 60)); }
        else if (AT.t > .25f) { verifier(AL.sel == 6, "au doigt : l'album : la page de photos suivante"); capture("98p-tactile-album"); atlSuite(); } break;
    case 78: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBalaye(-1); }
        else if (AT.t > .25f) { verifier(AL.sel == 0, "au doigt : l'album : balayer revient à la page d'avant"); atlSuite(); } break;
    case 79: if (!ATL.k) { ATL.k = 1; AT.t = 0; attTap(vx(albumCaseX(1) + 100), vy(albumCaseY(1) + 100)); }
        else if (AT.t > .25f) { verifier(AL.vue == 1, "au doigt : toucher une photo l'ouvre en grand"); capture("98q-tactile-photo"); atlSuite(); } break;
    case 80: if (!ATL.k) { ATL.k = 1; AT.t = 0; AL.ouvert = 0; AL.n = 0; AL.vue = -1; memset(&MG, 0, sizeof MG); minijeuxCharger(); MG.jeu = mjIdx("puzzle"); if (MG.jeu < 0) MG.jeu = 0; mjDemarrer(0);  }
        else if (AT.t > .25f) { verifier(MG.etat == MJE_JEU, "au doigt : un mini-jeu commence"); capture("98r-tactile-minijeu"); atlSuite(); } break;
    case 81: if (!ATL.k) { ATL.k = 1; AT.t = 0; attTap(vx(MJ_QX + 80), vy(104)); }
        else if (AT.t > .25f) { verifier(MG.etat != MJE_JEU, "au doigt : le bouton « Quitter » d'un mini-jeu"); atlSuite(); } break;
    case 82: if (!ATL.k) { ATL.k = 1; AT.t = 0; memset(&MG, 0, sizeof MG); apCharger(); P.argent = 9000; for (int s = 0; s < NSAISON; s++) snprintf(SAISON[s].etat, sizeof SAISON[s].etat, "%s", s ? "fermee" : "ouverte"); menuOuvrir(); MN.marchand = NULL; tenuesOuvrir(); attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(MN.page == PG_TENUES && TEN.n && tenueAMoi(0) && P.argent < 9000, "au doigt : les tenues de saison : le bouton « Acheter »"); capture("98s-tactile-tenues"); atlSuite(); } break;
    case 83: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(tenuePortee(0), "au doigt : le bouton « La mettre »"); atlSuite(); } break;
    case 84: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_Y); }
        else if (AT.t > .25f) { verifier(TEN.dos, "au doigt : le bouton « De dos »"); atlSuite(); } break;
    /* l'Animopédia en 3D (apercu3d.h) et le test de fluidité (fluidite.h) */
    case 85: if (!ATL.k) { ATL.k = 1; AT.t = 0; MG.etat = 0; M.nlignes = 0; for (int i = 0; i < 60; i++) P.vus[i] = P.attrapes[i] = 1; menuOuvrir(); pageOuvrir(PG_DEX); MN.sel = 3; attBouton(PB_A); }
        else if (AT.t > .4f) { verifier(MN.page == PG_APERCU && APE.esp == 3, "au doigt : l'Animopédia : le bouton « Voir en 3D »"); capture("98t-tactile-apercu-3d"); atlSuite(); } break;
    case 86: if (!ATL.k) { ATL.k = 1; AT.t = 0; attLigne(1); }
        else if (AT.t > .25f) { verifier(MN.sel == 1 && !strcmp(APE.anim, "marche"), "au doigt : toucher une animation la joue"); atlSuite(); } break;
    case 87: if (!ATL.k) { ATL.k = 1; AT.t = 0; ATL.k2 = MN.premier; ATL_ESP = (int)(APE.angle * 100); attDoigt(SDL_FINGERDOWN, ECR_L * .75f, ECR_H * .5f); }
        else if (ATL.k < 5) { ATL.k++; attDoigt(SDL_FINGERMOTION, ECR_L * .75f + ECR_H * .05f * ATL.k, ECR_H * .5f + 12 * ATL.k); }
        else { attDoigt(SDL_FINGERUP, ECR_L * .75f + ECR_H * .25f, ECR_H * .5f + 60);
            verifier(APE.libre > 0 && abs((int)(APE.angle * 100) - ATL_ESP) > 60 && APE.esp == 3 && MN.premier == ATL.k2, "au doigt : glisser sur l'Animone le tourne"); atlSuite(); } break;
    case 88: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_D); }
        else if (AT.t > .25f) { verifier(APE.esp == 4 && !strcmp(APE.anim, "marche"), "au doigt : « > » : l'Animone suivant, avec la même animation"); atlSuite(); } break;
    case 89: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_A); }
        else { verifier(APE.lect.t < .2f, "au doigt : « Rejouer » reprend l'animation au début"); atlSuite(); } break;
    case 90: if (!ATL.k) { ATL.k = 1; AT.t = 0; float x, y, w, h; retourZone(&x, &y, &w, &h); attTap(x + w / 2, y + h / 2); }
        else if (AT.t > .25f) { verifier(MN.page == PG_DEX && MN.sel == 4, "au doigt : le bouton Retour de l'aperçu 3D"); atlSuite(); } break;
    case 91: if (!ATL.k) { ATL.k = 1; AT.t = 0; pageOuvrir(PG_FLUIDITE); attBouton(PB_A); }
        else if (FLU.etat == 1 && FLU.fait > 20) { attBouton(PB_B); ATL.k2 = 1; }
        else if (ATL.k2 == 1 && MN.page == PG_OPTIONS) { verifier(FLU.etat == 0 && MN.sel == OPT_FLUIDITE, "au doigt : le test de fluidité se lance et s'arrête"); atlSuite(); }
        else if (AT.t > 20) { verifier(0, "au doigt : le test de fluidité se lance et s'arrête"); atlSuite(); } break;
    case 92: if (!ATL.k) { ATL.k = 1; AT.t = 0; memset(&MG, 0, sizeof MG); MN.page = PG_AUCUNE; float x, y, r; gesteBoutonPos(&x, &y, &r); attTap(x, y); }
        else if (AT.t > .3f) { verifier(RG.on, "au doigt : le bouton au visage ouvre la roue des gestes"); capture("98u-tactile-roue"); atlSuite(); } break;
    case 93: if (!ATL.k) { ATL.k = 1; AT.t = 0; float x, y; mjToile(); rouePos(GE_SALUER, &x, &y); attTap(vx(x), vy(y)); }
        else if (AT.t > .25f) { verifier(!RG.on && JOUEUR.geste == GE_SALUER, "au doigt : toucher « Saluer »"); atlSuite(); } break;
    case 94: if (!ATL.k) { ATL.k = 1; AT.t = 0; RG.on = 1; RG.t = 1; mjToile(); attTap(vx(VW - 150), vy(VH - 58)); }
        else if (AT.t > .4f) { verifier(PHO.on && !RG.on, "au doigt : « Photo » ouvre le mode photo"); capture("98v-tactile-mode-photo"); atlSuite(); } break;
    case 95: if (!ATL.k) { ATL.k = 1; AT.t = 0; PHO.v[PL_POSE] = 0; mjToile(); attTap(vx(PH_X + PH_L - 30), vy(phY(PL_POSE) + 20)); }
        else if (AT.t > .25f) { verifier(PHO.v[PL_POSE] == 1 && JOUEUR.geste == 1, "au doigt : la pose d'après"); atlSuite(); } break;
    case 96: { static float az; if (!ATL.k) { ATL.k = 1; AT.t = 0; az = PHO.az; attBalaye(1); }
        else if (AT.t > .5f) { verifier(fabsf(PHO.az - az) > .1f, "au doigt : glisser tourne la caméra"); atlSuite(); } } break;
    case 97: { static int n; if (!ATL.k) { ATL.k = 1; AT.t = 0; albumLire(); n = AL.n; mjToile(); attTap(vx(VW - 98), vy(VH / 2 + 138)); }
        else if (AT.t > .4f) { verifier(PHO.fait && (AL.n == n + 1 || AL.n == MAXPHOTOS), "au doigt : le déclencheur prend la photo"); atlSuite(); } } break;
    case 98: if (!ATL.k) { ATL.k = 1; AT.t = 0; mjToile(); attTap(vx(VW - 110), vy(48)); }
        else if (AT.t > .25f) { verifier(!PHO.on && !JOUEUR.geste, "au doigt : « Sortir » du mode photo"); albumJeter(AL.n - 1); atlSuite(); } break;
    /* le craft (outils.h, commandes.h) : le carnet, la marmite, les commandes */
    case 99: if (!ATL.k) { ATL.k = 1; AT.t = 0; M.nlignes = 0; carnetRecettesOuvrir(0); attBouton(PB_D); }
        else if (AT.t > .3f) { verifier(MN.page == PG_ATELIER && V.carnet && V.lieu == 1, "au doigt : le carnet de recettes : « > » passe à l'établi"); capture("98w-tactile-carnet"); atlSuite(); } break;
    case 100: if (!ATL.k) { ATL.k = 1; AT.t = 0; P.nsac = 0; sacAjouter("baie-douce", 2); sacAjouter("lavande", 2); atelierOuvrir(0); MN.sel = 0; attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(MX.on && MX.nl == 2, "au doigt : « Essayer » ouvre la marmite"); atlSuite(); } break;
    case 101: if (!ATL.k) { ATL.k = 1; AT.t = 0; MN.sel = 1; attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(MX.n == 1, "au doigt : « Ajouter » un ingrédient"); capture("98x-tactile-marmite"); atlSuite(); } break;
    case 102: if (!ATL.k) { ATL.k = 1; AT.t = 0; ATL.k2 = sacCompte(MX.ing[0]); attBouton(PB_Y); }
        else if (AT.t > .25f) { verifier(sacCompte("potee-surprise") == 1, "au doigt : « Cuisiner ! » dans la marmite"); atlSuite(); } break;
    case 103: if (!ATL.k) { ATL.k = 1; AT.t = 0; P.cmdJour = 0; commandesOuvrir(); MN.sel = 0; if (P.ncmd) sacAjouter(jstr(cmdModele(P.cmd[0].id), "objet", ""), P.cmd[0].n); attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(P.ncmd && P.cmd[0].fait, "au doigt : « Livrer » une commande"); capture("98y-tactile-commandes"); atlSuite(); } break;
    /* la page « Ma maison » et « Tourner » dans Décorer (maison_plus.h, maison.h) */
    case 104: if (!ATL.k) { ATL.k = 1; AT.t = 0; M.nlignes = 0; VQ.visite = 0; P.travaux[0] = 0; P.argent = 90000; sacAjouter("planche", 6); oterDrap("maison-chambre"); mondeEntrer("ma-maison", 3.5f, 4.5f); menuOuvrir(); MP.onglet = MO_TRAVAUX; pageOuvrir(PG_MAISON); attBouton(PB_A); }
        else if (AT.t > .25f) { verifier(!strcmp(P.travaux, "chambre"), "au doigt : Ma maison : le bouton « Construire »"); capture("98za-tactile-maison"); atlSuite(); } break;
    case 105: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_RB); }
        else if (AT.t > .25f) { verifier(MN.page == PG_MAISON && MP.onglet == MO_ENSEMBLES, "au doigt : l'onglet d'après"); atlSuite(); } break;
    case 106: { static int r0; float x, w, by, bh, xx[8];
        if (!ATL.k) { ATL.k = 1; AT.t = 0; P.travaux[0] = 0; MN.page = PG_AUCUNE; ETAT = E_MONDE; decorOuvrir(); r0 = DEC.rot;
            float l = ECR_L, h = ECR_H, e = ECH; int ok = 1;                    /* téléphone large, puis 16:9 : grande interface et normale */
            for (int k = 0; k < 3; k++) { ECR_L = k ? 1280 : 1600; ECR_H = 720; ECH = k == 2 ? 1 : 1.25f;
                decorBoutons(&by, &bh, &xx[0], &xx[1], &xx[2], &xx[3], &xx[4], &xx[5], &xx[6], &xx[7]); decorBoutonTourner(&x, &w);
                if (xx[0] + 70 * ECH > xx[1] || xx[3] + 70 * ECH > xx[4] || xx[4] + xx[5] > x || x + w > xx[6] || xx[6] + xx[7] > ECR_L) ok = 0; }
            ECR_L = l; ECR_H = h; ECH = e; verifier(ok, "Décorer : aucun bouton n'en recouvre un autre, même en 16:9 et en grande interface");
            decorBoutons(&by, &bh, &xx[0], &xx[1], &xx[2], &xx[3], &xx[4], &xx[5], &xx[6], &xx[7]); decorBoutonTourner(&x, &w); attTap(x + w / 2, by + bh / 2); }
        else if (AT.t > .25f) { verifier(DEC.on && DEC.rot != r0, "au doigt : Décorer : « Tourner »"); capture("98zb-tactile-tourner"); atlSuite(); } } break;
    /* le sac en grille (menus2d.h) : une case, une poche, balayer */
    case 107: if (!ATL.k) { ATL.k = 1; AT.t = 0; decorFermer(); MN.page = PG_AUCUNE; menuOuvrir(); pageOuvrir(PG_SAC); P.nsac = 0; cJSON *o; cJSON_ArrayForEach(o, cJSON_GetObjectItem(OBJETS, "objets")) if (P.nsac < 40) sacAjouter(jstr(o, "id", ""), 2);
            sacOnglet(0); float x, y, w, h; e2Toile(); sacCaseRect(8, &x, &y, &w, &h); attTap(SXv(x + w / 2), SYv(y + h / 2)); }
        else if (AT.t > .25f) { int l[MAX_SAC + 1]; sacListe(l); verifier(MN.page == PG_SAC && MN.sel == l[8] && MN.cible < 0, "au doigt : toucher un objet du sac le choisit"); atlSuite(); } break;
    case 108: if (!ATL.k) { ATL.k = 1; AT.t = 0; float x, y, w, h; e2Toile(); sacOngletRect(2, &x, &y, &w, &h); attTap(SXv(x + w / 2), SYv(y + h / 2)); }
        else if (AT.t > .25f) { verifier(sacCat == 2, "au doigt : toucher une poche du sac"); atlSuite(); } break;
    case 109: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBalaye(1); }
        else if (AT.t > .25f) { verifier(sacCat == 3, "au doigt : balayer change de poche"); MN.page = PG_AUCUNE; atlSuite(); } break;
    case 110: if (jeux3dTactile()) atlSuite(); break;            /* la Place des Jeux (jeux3d_essai.h) */
    /* la ferme : tout se fait aussi au doigt (adopter un animal, tout vendre, présenter un légume au jury) */
    case 111: if (!ATL.k) { ATL.k = 1; AT.t = 0; P.argent = 5000; P.ferme.nbete = 0; fermeOuvrir(FP_ANIMAUX); MN.sel = 1; attBouton(PB_A); }
        else if (AT.t > .3f) { verifier(P.ferme.nbete == 1 && P.argent == 5000 - FE.bete[0].prix, "au doigt : « Adopter » une poule"); capture("98z-tactile-ferme"); atlSuite(); } break;
    case 112: if (!ATL.k) { ATL.k = 1; AT.t = 0; sacAjouter("salade", 3); fermeOuvrir(FP_VENTE); for (int i = 0; i < FM.n; i++) if (!strcmp(FM.id[i], "salade")) MN.sel = i; attBouton(PB_Y); }
        else if (AT.t > .3f) { verifier(!sacCompte("salade"), "au doigt : « Tout vendre » au stand de la ferme"); atlSuite(); } break;
    case 113: if (!ATL.k) { ATL.k = 1; AT.t = 0; sacAjouter("salade", 1); P.ferme.concLeg = 0; fermeOuvrir(FP_CONCOURS); attBouton(PB_A); }
        else if (AT.t > .3f) { verifier(MN.page == PG_FERME && FM.mode == FP_LEGUME, "au doigt : « Participer » au concours"); MN.page = PG_AUCUNE; atlSuite(); } break;
    /* le carnet de quêtes : « Suivre », puis l'onglet « Réussies » */
    case 114: if (!ATL.k) { ATL.k = 1; AT.t = 0; memset(&MN, 0, sizeof MN); M.nlignes = 0; int q = queteIdx("tarte-mamie"); ATL.k2 = q; q3Suivre(-1); poserDrap("quete:tarte-mamie"); M.nlignes = 0; H.carnet = 1; H.carnetCat = H.carnetSel = 0;
                int l[CARNET_MAX], n = carnetListe(l, CARNET_MAX); for (int i = 0; i < n; i++) if (l[i] == q) H.carnetSel = i; e2Toile(); attTap(SXv(760), SYv(604)); }
        else if (AT.t > .3f) { verifier(H.carnet && q3Suivie() == ATL.k2, "au doigt : « Suivre » dans le carnet de quêtes"); capture("98za-tactile-carnet"); atlSuite(); } break;
    case 115: if (!ATL.k) { ATL.k = 1; AT.t = 0; e2Toile(); attTap(SXv(carnetOngletX(2) + 100), SYv(101)); }
        else if (AT.t > .3f) { verifier(H.carnet && H.carnetCat == 2, "au doigt : les onglets du carnet"); H.carnet = 0; q3Suivre(-1); atlSuite(); } break;
    case 116: if (!ATL.k) { ATL.k = 1; AT.t = 0; fauneCharger(); museeOuvrir(0); attBouton(PB_RB); }       /* le carnet nature (musee.h) */
        else if (AT.t > .3f) { verifier(MN.page == PG_MUSEE && MUS.onglet == 1, "au doigt : le carnet nature : « > » passe aux insectes"); atlSuite(); } break;
    case 117: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_Y); }
        else if (AT.t > .3f) { verifier(MUS.moment == 1, "au doigt : « En ce moment »"); capture("109s-tactile-carnet"); atlSuite(); } break;
    case 118: if (!ATL.k) { ATL.k = 1; AT.t = 0; MN.page = PG_AUCUNE; M.monture = 0; P.equipe[0] = nouveauMon(espIdx("pyrenard"), 30); montureOuvrir(); attBouton(PB_A); }      /* les transports (transports.h) */
        else if (AT.t > .3f) { verifier(M.monture && MN.page != PG_TRANSPORT, "au doigt : « Monter » sur son Animone"); M.monture = 0; atlSuite(); } break;
    case 119: ATL.phase = 120; AT.t = 0; break;
    /* la salle d'arcade (arcade.h) : le menu, les boutons des gelées, la pince */
    case 120: if (!ATL.k) { ATL.k = 1; AT.t = 0; memset(&MN, 0, sizeof MN); M.nlignes = 0; memset(&MG, 0, sizeof MG); minijeuxCharger(); MG.etat = MJE_MENU; mjToile(); int g = mjIdx("gelees"); attTap(vx(amX(g) + 70), vy(amY(g) + 70)); }
        else if (AT.t > .25f) { verifier(MG.etat == MJE_MENU && !strcmp(MJ[MG.jeu].id, "gelees"), "au doigt : toucher un jeu d'arcade le choisit"); capture("105s-tactile-menu"); atlSuite(); } break;
    case 121: if (!ATL.k) { ATL.k = 1; AT.t = 0; mjToile(); attTap(vx(AM_BX[0] + 100), vy(AM_BY + 40)); }
        else if (AT.t > .25f) { verifier(MG.etat == MJE_JEU && !MG.deux, "au doigt : « 1 joueur » lance la partie"); atlSuite(); } break;
    case 122: if (!ATL.k) { ATL.k = 1; AT.t = 0; float x, y; mjToile(); glBouton(0, 2, &x, &y); attTap(vx(x), vy(y)); }
        else if (AT.t > .25f) { verifier(AR.rot[0] == 1, "au doigt : les gelées : le bouton « Tourner »"); capture("105t-tactile-gelees"); atlSuite(); } break;
    case 123: if (!ATL.k) { ATL.k = 1; AT.t = 0; MG.jeu = mjIdx("pince"); mjDemarrer(0); mjToile(); attTap(vx(700), vy(400)); }
        else if (AT.t > .25f) { verifier(AR.pc[0].etat != PC_BOUGE, "au doigt : toucher fait descendre la pince"); capture("105u-tactile-pince"); atlSuite(); } break;
    /* la page de l'événement (evenements3d.h) : prendre, changer d'onglet, échanger */
    case 124: if (!ATL.k) { ATL.k = 1; AT.t = 0; memset(&MG, 0, sizeof MG); ETAT = E_MONDE; EV.force = 1; mondeEntrer("bourg-trefle", 31.5f, 10.5f); evtChoisir(); evtPlacerCarte(); M.nlignes = 0; P.evt.n = 6; P.evt.pal = 0; sacAjouter(evtMonnaie(), 90); menuOuvrir(); evtPageOuvrir(); MN.sel = 0; attBouton(PB_A); }
        else if (AT.t > .3f) { verifier(MN.page == PG_EVENEMENT && P.evt.pal == 1, "au doigt : l'événement : « Prendre » une récompense"); capture("98zc-tactile-evenement"); atlSuite(); } break;
    case 125: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBalaye(1); }
        else if (AT.t > .3f) { verifier(EV.onglet == EO_VILLAGE, "au doigt : balayer change d'onglet"); atlSuite(); } break;
    case 126: if (!ATL.k) { ATL.k = 1; AT.t = 0; attBouton(PB_RB); }
        else if (AT.t > .3f) { verifier(EV.onglet == EO_ECHOPPE, "au doigt : « > » passe à l'échoppe"); atlSuite(); } break;
    case 127: if (!ATL.k) { ATL.k = 1; AT.t = 0; MN.sel = 0; ATL.k2 = sacCompte(evtMonnaie()); attBouton(PB_A); }
        else if (AT.t > .3f) { verifier(sacCompte(evtMonnaie()) < ATL.k2, "au doigt : « Échanger »"); capture("98zd-tactile-echoppe"); atlSuite(); } break;
    case 128: EV.force = 0; evtChoisir(); MN.page = PG_AUCUNE; atlSuite(); break;
    /* réaménager son domaine (domaine.h) : les onglets, peindre, la taille du pinceau, prendre et poser */
    case 129: { float x, y, w, h; if (!ATL.k) { ATL.k = 1; AT.t = 0; memset(&P.dom, 0, sizeof P.dom); VQ.visite = VQ.visiteF = 0; mondeEntrer(FERME, 30.5f, 19.5f); M.nlignes = 0; decorOuvrir(); DEC.x = 31; DEC.z = 19; decorOnglet(1, &x, &y, &w, &h); attTap(x + w / 2, y + h / 2); }
        else if (AT.t > .25f) { verifier(DEC.on && DEC.mode == 1, "au doigt : Décorer le domaine : l'onglet « Sols »"); atlSuite(); } } break;
    case 130: { float x, w, by, bh, b[8]; decorBoutons(&by, &bh, &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &b[6], &b[7]); decorBoutonTourner(&x, &w);
        if (!ATL.k) { ATL.k = 1; AT.t = 0; attTap(x + w / 2, by + bh / 2); }
        else if (ATL.k == 1 && AT.t > .2f) { ATL.k = 2; attTap(b[4] + b[5] / 2, by + bh / 2); }
        else if (AT.t > .5f) { verifier(DO.taille == 2 && P.dom.sol[19][31] && P.dom.sol[20][32], "au doigt : un gros pinceau, « Peindre »"); capture("98zd-tactile-sols"); atlSuite(); } } break;
    case 131: { float x, y, w, h; if (!ATL.k) { ATL.k = 1; AT.t = 0; decorOnglet(2, &x, &y, &w, &h); attTap(x + w / 2, y + h / 2); }
        else if (ATL.k == 1 && AT.t > .2f) { ATL.k = 2; float by, bh, b[7]; for (int i = 0; i < DM.n; i++) if (!strcmp(DM.p[i].id, "enclos-animones")) { DEC.x = DM.p[i].x; DEC.z = DM.p[i].y; } decorBoutons(&by, &bh, &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &b[6], &w); attTap(b[4] + b[5] / 2, by + bh / 2); }
        else if (ATL.k == 2 && AT.t > .5f) { verifier(DEC.mode == 2 && DO.pris >= 0, "au doigt : « Déplacer », puis « Prendre »"); DEC.z++; ATL.k = 3; }
        else if (ATL.k == 3 && AT.t > .9f) { ATL.k = 4; capture("98ze-tactile-deplacer"); float by, bh, b[7]; decorBoutons(&by, &bh, &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &b[6], &w); attTap(b[4] + b[5] / 2, by + bh / 2); }
        else if (ATL.k == 4 && AT.t > 1.4f) { Enclos *e = enclosDe(1); verifier(DO.pris < 0 && e && e->y0 == 10 && P.dom.n == 1, "au doigt : « Poser ici »"); decorFermer(); memset(&P.dom, 0, sizeof P.dom); C.id[0] = 0; mondeEntrer("bourg-trefle", 31.5f, 10.5f); atlSuite(); } } break;
    case 132: if (!ATL.k) { ATL.k = 1; AT.t = 0; menuOuvrir(); pageOuvrir(PG_QUALITE); MN.sel = 1; attBouton(PB_G); }
        else if (ATL.k == 1 && AT.t > .25f) { verifier(PERSO_DETAIL == PD_EQUILIBRE, "au doigt : Qualité des graphismes : « < » baisse le détail des personnages"); capture("98zq-tactile-qualite"); ATL.k = 2; AT.t = 0; MN.sel = NQUALITE - 1; attBouton(PB_A); }
        else if (ATL.k == 2 && AT.t > .25f) { verifier(MN.page == PG_OPTIONS && MN.sel == OPT_QUALITE, "au doigt : « Retour aux options »"); prereglageMettre(0); optionsSauver(); MN.page = PG_AUCUNE; atlSuite(); } break;
    case 133: if (rocherTactile()) atlSuite(); break;      /* tenir et lâcher un rocher (rocher_essai.h) */
    default: SDL_Log("[test] fini : %d erreur(s)", AT.erreurs); return 1;
    }
    return 0;
}

/* appelé à chaque image avant la mise à jour du jeu ; renvoie 1 quand le scénario est fini */
/* étape 102 : les cartes en 3D, les variantes, les boosters gardés, les decks, l'album, les défis, le club, le duel classé et la bourse (duel3d.h, duel_plus.h, duel_club.h) */
static void atdCarte(const char *id, int n, int b, int v) { cdAjouterB(id, n, b); if (v) cdVarianteDonner(id, v); }
static int atdPremiere(int sorte, int rar) { for (int c = 0; c < ncd; c++) if (CD[c].sorte == sorte && CD[c].rarete == rar) return c; return 0; }
static int autotestDuelCartes(float dt) {
    static __typeof__(P) garde; static int e, avant, n0, vu; static float tt; tt += dt; int c;
    #define ATD_FIN(...) do { __VA_ARGS__; e++; tt = 0; vu = 0; return 0; } while (0)
    #define ATD_VOIR(d, nom) do { if (tt < (d)) return 0; if (!vu) { vu = 1; capture(nom); return 0; } } while (0)      /* la capture se fait à la fin de l'image : on change après */
    switch (e) {
    case 0: garde = P; D3F = 1; duel3dCharger(); duelCharger(); snprintf(meteoForcee, sizeof meteoForcee, "beau"); heureForcee = 12; OPT.rencontres = 0; M.nlignes = 0; MN.page = PG_AUCUNE; CARTES3D_OPT = 2;
        verifier(D3.ndep >= 11 && D3.ndf >= 10 && D3.nclub >= 6 && D3.nal >= 3, "duel3d.json : decks de départ, défis, club, album");
        { int faux = 0; for (int k = 0; k < D3.ndep; k++) { char l[700]; int n = 0, an = 0; snprintf(l, sizeof l, "%s", D3.dep[k].cartes); for (char *t = strtok(l, ","); t; t = strtok(NULL, ",")) { int q = cdIdx(t); if (q < 0) faux++; else { n++; an += CD[q].sorte == CS_ANIMONE; } } if (n != DR.deck || an < 8) faux++; } verifier(!faux, "les decks de départ : 20 cartes qui existent"); }
        P.ncartes = P.ndeck = P.nboosters = 0; P.argent = 5000; P.dfJour[0] = 0; duelDeckDepart(); srand(7);
        for (int i = 0, n = 0; i < ncd && n < 90; i += 5) if (!CD[i].vis) { atdCarte(CD[i].id, 1 + i % 2, i % 45 == 0, CD[i].sorte == CS_ANIMONE && i % 4 == 0 ? 1 + i % VARI.n : 0); n++; }
        C.id[0] = 0; mondeEntrer("bourg-trefle", 38.5f, 12.f); M.x = 37.6f; M.z = 13.f; M.y = hauteurSol(M.x, M.z); M.caseX = 37; M.caseZ = 13; M.angle = 2.7f; M.camAngle = -.35f; CAMERA.cran = 1; CAMERA.voulu = 10; ATD_FIN();
    case 1: ATD_VOIR(.8f, "100a-club-dehors"); { int p = 0; for (int i = 0; i < C.npass; i++) p |= !strcmp(C.pass[i].carte, "club-cartes") && C.pass[i].x == 39 && C.pass[i].y == 10; verifier(p, "le Club des Cartes est dans Bourg-Trèfle, avec sa porte"); }
        C.id[0] = 0; mondeEntrer("club-cartes", 5, 7); CAMERA.voulu = 9; ATD_FIN();
    case 2: ATD_VOIR(.8f, "100b-club-dedans"); { int m = 0, ho = 0, sort = 0; for (int i = 0; i < C.npnj; i++) { m += !strcmp(C.pnj[i].role, "cartes-club"); ho += !strcmp(C.pnj[i].role, "cartes-hote"); } for (int i = 0; i < C.npass; i++) sort |= !strcmp(C.pass[i].carte, "bourg-trefle") && C.pass[i].vx == 39 && C.pass[i].vy == 11;
            verifier(m == 6 && ho == 1 && sort, "le club : cinq membres, le champion de la semaine, l'hôte, et la porte qui ramène à Bourg-Trèfle"); }
        for (int i = 0; i < C.npnj; i++) if (clubMembre(&C.pnj[i]) == clubChampion()) duelDresseur(&C.pnj[i]);
        verifier(DLG.on && !duelPnj, "le champion attend trois victoires"); DLG.on = 0; for (int k = 0, q = 0; k < D3.nclub && q < clubBut(); k++) if (!D3.club[k].champion) { char cl[64]; clubCle(k, cl, sizeof cl); poserDrap(cl); q++; }
        for (int i = 0; i < C.npnj; i++) if (clubMembre(&C.pnj[i]) == clubChampion()) duelDresseur(&C.pnj[i]);
        verifier(DLG.on && duelPnj, "trois membres battus : le champion accepte"); ATD_FIN();
    case 3: ATD_VOIR(.5f, "100c-champion"); DLG.on = 0; clubDuel(0); verifier(DU.special == 1 && DU.champion && DU.mode == DM_JEU, "le duel contre le champion commence");
        { int t = 0; for (int i = 0; i < DU.J[1].ndeck; i++) { int q = DU.J[1].deck[i]; t += CD[q].type == D3.club[clubChampion()].type; } verifier(t >= 5, "le champion joue surtout son type"); }
        avant = boostersGardes(); DU.fini = 1; DU.gagnant = 0; DU.J[0].pv = 15; duelTerminer(); verifier(boostersGardes() >= avant + D3.clubBoosters && clubBattu(clubChampion()), "champion battu : des boosters gardés, une fois par semaine"); ATD_FIN();
    case 4: ATD_VOIR(.4f, "100d-champion-battu"); duelOuvrir(SUB_NONE); touchMode = 0; ATD_FIN();
    case 5: ATD_VOIR(.4f, "100e-accueil"); dStockOuvrir(); boosterGarder(0, BO_PREMIUM, -1, 2); boosterGarder(1, BO_ELEMENTAIRE, 0, 1); ATD_FIN();
    case 6: ATD_VOIR(.4f, "100f-mes-boosters"); n0 = boostersGardes(); DIN.ok = 0; memset(&DIN, 0, sizeof DIN); DIN.ok = 1; dStockUpdate(); DIN.ok = 0; verifier(DU.mode == DM_BOOSTER && boostersGardes() == n0 - 1, "ouvrir un booster gardé"); 
        DU.bo[0] = atdPremiere(CS_ANIMONE, CR_LEGENDAIRE); DU.boVar[0] = 3; DU.boPhase = 2; ATD_FIN(d3Vitrine(DU.bo[0], DU.boVar[0]));
    case 7: ATD_VOIR(1.3f, "100g-vitrine"); d3Fin(); DU.mode = DM_DEFIS; ATD_FIN();
    case 8: ATD_VOIR(.3f, "100h-defis"); { P.dfPris = 0; memset(P.dfProg, 0, sizeof P.dfProg); int q = defiIdx(0); avant = P.argent; verifier(q >= 0, "les défis du jour"); if (q >= 0) { for (int i = 0; i < D3.df[q].n; i++) defiEvent(D3.df[q].quoi, 1); verifier((P.dfPris & 1) && P.argent == avant + D3.df[q].pieces, "un défi réussi : ses pièces, une fois"); defiEvent(D3.df[q].quoi, 9); verifier(P.argent == avant + D3.df[q].pieces, "pas deux fois"); } }
        DU.mode = DM_DECK; DU.gsel = 0; DU.detail = -1; ATD_FIN();
    case 9: ATD_VOIR(.3f, "100i-deck"); DU.mode = DM_CONSEILS; ATD_FIN();
    case 10: ATD_VOIR(.3f, "100j-conseils"); { int l[6]; float v[6] = {0}; int n = deckTypes(l, v, 5); verifier(n > 0, "des decks proposés"); if (n) { deckConseil(l[0]); verifier(P.ndeck == DR.deck, "le deck proposé est complet"); } } DU.mode = DM_DEPARTS; ATD_FIN();
    case 11: ATD_VOIR(.3f, "100k-departs"); dpSel = 0; avant = P.argent; { int ga = departsPris(); departPrendre(0); verifier(P.argent >= avant && departsPris() == ga + 1 && P.ndeck == DR.deck && departPrix(1) == D3.dep[1].prix, "le premier deck de départ est offert, le suivant se paie"); }
        DU.mode = DM_CLASSEUR; DU.ext = 0; DU.detail = -1; DU.classPage = 0; ATD_FIN();
    case 12: ATD_VOIR(.3f, "100l-album"); c = -1; for (int i = 0; i < P.ncartes && c < 0; i++) if (P.cartes[i].var) c = cdIdx(P.cartes[i].id); verifier(c >= 0, "une carte avec une variante rare"); DU.detail = c < 0 ? 0 : c; ATD_FIN();
    case 13: ATD_VOIR(.8f, "100m-album-carte"); for (c = 0; c < ncd; c++) if (!cdPossede(CD[c].id) && CD[c].sorte == CS_ANIMONE) break; DU.detail = c; ATD_FIN();
    case 14: ATD_VOIR(.6f, "100n-album-manquante"); DU.detail = -1; duelMagasin(SUB_NONE); ATD_FIN();
    case 15: ATD_VOIR(.3f, "100o-magasin"); DU.retour = SUB_NONE; duelNouveau("Pétronille", "", 3, 0, 100, "", "", 0);
        for (int s = 0; s < 2; s++) { int q = 0; for (int k = s * 7; k < ncd && q < 2; k++) if (CD[k].sorte == CS_ANIMONE && CD[k].cout <= 3 && CD[k].evoDe < 0) { DU.J[s].main[0] = k; if (!DU.J[s].nmain) DU.J[s].nmain = 1; DU.J[s].energie = 9; if (!s && !q) { atdCarte(CD[k].id, 1, 0, 2); } dPoser(s, 0, q); q++; k += 6; } }
        verifier(DU.J[0].pl[0].c >= 0 && DU.J[1].pl[0].c >= 0, "des Animones posés"); ATD_FIN();
    case 16: ATD_VOIR(.9f, "100p-entree-3d"); verifier(DS.genre == DS_ENTREE, "la carte posée : l'Animone en sort"); ATD_FIN();
    case 17: if (d3Maj(0) && tt < 20) return 0; ATD_VOIR(.6f, "100q-plateau-3d"); SDL_Log("[test] le plateau 3D : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 700 && STATS_IMAGE.triangles <= 150000, "le plateau en 3D tient le budget");
        DU.J[0].pl[0].pret = 1; DU.J[0].pl[0].aAttaque = 0; DU.J[1].pl[0].pv = DU.J[1].pl[0].max = 20; dAttaquerAvec(0, 0, 0); verifier(DS.genre == DS_ATTAQUE, "une attaque : les deux Animones face à face"); ATD_FIN();
    case 18: ATD_VOIR(.85f, "100r-attaque-3d"); ATD_FIN();
    case 19: if (d3Maj(0) && tt < 20) return 0; { int m = -1; for (int k = 0; k < ncd; k++) if (CD[k].sorte == CS_TERRAIN && !strcmp(EXD[CD[k].ext].id, "cocon")) m = k; if (m >= 0) { DU.J[0].main[0] = m; DU.J[0].energie = 9; dJouer(0, 0, -1); } for (int k = 0; k < ncd; k++) if (CD[k].effet == CE_ME_SOIN) { DU.J[0].main[0] = k; DU.J[0].energie = 9; dJouer(0, 0, -1); break; } } ATD_FIN();
    case 20: if (d3Maj(0) && tt < 20) return 0; ATD_VOIR(2.2f, "100s-terrain-meteo"); verifier(DU.meteo >= 0 && DU.J[0].terrain >= 0, "un terrain et une météo de la nouvelle édition"); d3Fin(); DU.fini = 0; DU.mode = DM_CLASSE;
        CL.ok = 1; CL.coupe = 0; CL.points = 1132; CL.v = 9; CL.d = 4; CL.manque = 118; CL.jours = 8; CL.place = 2; snprintf(CL.rang, sizeof CL.rang, "Tournesol"); snprintf(CL.suivant, sizeof CL.suivant, "Cristal"); snprintf(CL.saison, sizeof CL.saison, "décembre"); CL.c = HEX(0xf2c14e);
        { static const char *N[] = {"Zoé", "Sam", "Lila", "Tom"}; CL.nl = CL.ncl = 4; for (int k = 0; k < 4; k++) { snprintf(CL.l[k].nom, 24, "%s", N[k]); snprintf(CL.l[k].rang, 28, "Tournesol"); CL.l[k].points = 1210 - k * 78; CL.l[k].moi = k == 1; CL.cl[k] = CL.l[k]; CL.cl[k].rang[0] = 0; CL.cl[k].points = 13 - k * 3; CL.cl[k].n = 5 - k; } }
        CL.cOuverte = 1; CL.cReste = 2; CL.cDuels = 5; CL.cVict = 3; CL.cDef = 1; CL.cPoints = 10; snprintf(CL.cNom, sizeof CL.cNom, "La Coupe du week-end"); CL.nlot = 4; for (int k = 0; k < 4; k++) { CL.lot[k].place = k == 3 ? 99 : k + 1; CL.lot[k].pieces = 1500 - k * 450; CL.lot[k].boosters = 5 - k; } ATD_FIN();
    case 21: ATD_VOIR(.3f, "100t-duel-classe"); CL.coupe = 1; ATD_FIN();
    case 22: ATD_VOIR(.3f, "100u-coupe"); CL.cherche = 0; BO.n = 0; for (int k = 0; k < 6; k++) { AnnonceB *a = &BO.a[BO.n++]; memset(a, 0, sizeof *a); snprintf(a->nom, sizeof a->nom, "%s", k % 2 ? "Zoé" : "Lila"); a->donne = 12 + k * 31; a->veut = k == 1 ? cdIdx(P.cartes[3].id) : 300 + k * 7; a->b = k == 2; a->mien = k == 4; if (k == 3) snprintf(a->v, sizeof a->v, "%s", VARI.v[1].id); } BO.onglet = BO.page = BO.sel = 0; BO.max = 3; bourseFiltrer(); DU.mode = DM_BOURSE; ATD_FIN();
    case 23: ATD_VOIR(.3f, "100v-bourse"); dPickOuvrir("Quelle carte donnes-tu ?", 0, boDonne); ATD_FIN();
    case 24: ATD_VOIR(.3f, "100w-choisir"); DU.mode = DM_HUB; { char b[400]; const char *idv = NULL; for (int i = 0; i < P.ncartes; i++) if (P.cartes[i].var) idv = P.cartes[i].id; char t[64], v1[260], v2[260]; snprintf(t, sizeof t, "%s", idv ? idv : ""); cdVariantesTexte(t, v1, sizeof v1); int bo = boostersGardes();
            sauvegarder(); int nv = 0; for (int i = 0; i < P.ncartes; i++) nv += P.cartes[i].var != 0; P.ncartes = 0; P.nboosters = 0; int ok = charger(); int nv2 = 0; for (int i = 0; i < P.ncartes; i++) nv2 += P.cartes[i].var != 0; cdVariantesTexte(t, v2, sizeof v2); (void)b;
            verifier(ok && nv && nv == nv2 && !strcmp(v1, v2) && boostersGardes() == bo, "la sauvegarde garde les variantes et les boosters"); }
        ATD_FIN();
    default: D3F = 0; d3Fin(); DU.special = DU.specialVoulu = 0; DLG.on = 0; sub = SUB_NONE; CL.ok = 0; P = garde; sauvegarder(); OPT.rencontres = 1; heureForcee = -1; meteoForcee[0] = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); e = 0; suivante(); return 0;
    }
    #undef ATD_FIN
    #undef ATD_VOIR
}

/* étape 98 : le craft et la cuisine (steve, 2026-12-23, idées 6 à 10 ; outils.h, recolte.h, commandes.h) */
static int crPoint(const char *sorte) { int s = recSorte(sorte); for (int i = 0; i < RCO.n; i++) if (RCO.p[i].s == s && recAttend(i) <= 0) return i; return -1; }
static void crDevant(int i) {      /* juste devant un point de récolte, la caméra de trois quarts */
    static const int D[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
    for (int k = 0; k < 4; k++) { int x = RCO.p[i].x + D[k][0], z = RCO.p[i].z + D[k][1]; if (C.bloque[z][x]) continue;
        M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z; M.angle = atan2f((float)-D[k][0], (float)-D[k][1]); break; }
    M.camAngle = M.angle + PI + 1.25f; CAMERA.cran = CAMERA.cranVu = 1; CAMERA.voulu = 4.2f; M.nlignes = 0; M.suiv = v3(M.x + 1, M.y, M.z + 1); M.banniere = M.infoT = 0;
}
static int crRecette(const char *id) { int k = recetteIdx(id); for (int i = 0; i < V.nliste; i++) if (V.liste[i] == k) return i; return -1; }
/* les icônes des objets et le sac en grille (icones.h, menus2d.h ; demande de steve, 2026-12-23) : étape 101 */
static void autotestIcones(void) {
    static Partie garde;
    if (ATH.phase == 0) {
        garde = P; M.nlignes = 0; heureForcee = 11; OPT.rencontres = 0; int sans = 0, meubles = 0, noirs = 0; cJSON *o; size_t n;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(OBJETS, "objets")) { const char *id = jstr(o, "id", ""); char f[100];
            if (!strcmp(jstr(o, "type", ""), "meuble") || !strcmp(jstr(o, "type", ""), "faune")) { if (meubles++ % 12 == 0) { GLuint t = meubleIconeRendre(id); if (!t) { noirs++; SDL_Log("[test] meuble sans modèle : %s", id); } else glDeleteTextures(1, &t); } continue; }
            snprintf(f, sizeof f, "icones/%s.png", id); char *d = (char *)lireContenu(f, &n); if (!d) { sans++; SDL_Log("[test] objet sans icône : %s (node tools/icones_objets.js)", id); } free(d); }
        verifier(!sans, "les icônes : chaque objet a la sienne"); verifier(meubles > 100 && !noirs, "les icônes : un meuble montre son modèle 3D");
        verifier(glGetError() == GL_NO_ERROR, "les icônes : pas d'erreur OpenGL");
        const char *a = objetDuTexte("4 x Planche"), *b = objetDuTexte("Baie Douce"), *c = objetDuTexte("Bonjour toi");
        verifier(a && !strcmp(a, "planche") && b && !strcmp(b, "baie-douce") && !c, "les icônes : retrouver l'objet d'après son nom");
        P.nsac = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(OBJETS, "objets")) if (P.nsac < 60) sacAjouter(jstr(o, "id", ""), 1 + P.nsac % 9);
        menuOuvrir(); pageOuvrir(PG_SAC); sacOnglet(0); ATH.phase = 1; AT.t = 0; return; }
    int l[MAX_SAC + 1]; sacListe(l);
    if (ATH.phase == 1 && AT.t > .2f) { IN.droite = 1; ATH.phase = 2; AT.t = 0; return; }
    if (ATH.phase == 2 && AT.t > .1f) { verifier(MN.page == PG_SAC && MN.sel == l[1], "le sac en grille : à droite, l'objet d'à côté"); IN.bas = 1; ATH.phase = 3; AT.t = 0; return; }
    if (ATH.phase == 3 && AT.t > .1f) { verifier(MN.sel == l[1 + SAC_COLS], "le sac en grille : en bas, le rang d'après"); IN.rb = 1; ATH.phase = 4; AT.t = 0; capture("101a-sac-grille"); return; }
    if (ATH.phase == 4 && AT.t > .1f) { verifier(sacCat == 1 && sacCatDe(MN.sel) == 1, "le sac en grille : R, la poche d'après"); GLuint t = iconeObjetTex("baie-douce"); verifier(t != 0, "les icônes : l'image se charge"); ATH.phase = 5; AT.t = 0; return; }
    if (ATH.phase == 5 && AT.t > .1f) { nrecus = 0; MN.page = PG_AUCUNE; sacAjouter("baie-douce", 2); sacAjouter("meuble-lit-noel", 1); ATH.phase = 6; AT.t = 0; return; }
    if (ATH.phase == 6 && AT.t > .5f) { verifier(nrecus == 2, "les icônes : ce qu'on vient de recevoir s'affiche"); capture("101b-objets-recus"); ATH.phase = 7; AT.t = 0; return; }
    if (ATH.phase == 7 && AT.t > .1f) { P = garde; drapChange(); heureForcee = -1; ATH.phase = 0; suivante(); }
}
static void autotestCraft(void) {
    static Partie garde; static int n0, prix; int i;
#define CR(p, d) (ATH.phase == (p) && AT.t > (d))
#define CR_FIN(p) { ATH.phase = (p); AT.t = 0; return; }
    if (ATH.phase == 0) {
        garde = P; snprintf(meteoForcee, sizeof meteoForcee, "beau"); heureForcee = 11; OPT.rencontres = 0; M.nlignes = 0; MN.page = PG_AUCUNE; RCO.force = 1;
        P.nrecolte = P.ncmd = P.cmdJour = 0; memset(P.outil, 0, sizeof P.outil); P.nsac = 0; P.ncomp = 0;
        static const char *L[] = {"bourg-trefle", "route-1", "route-2", "grotte-cristaux", "plage-coquillages", "col-des-neiges"}; int tot = 0, mal = 0;
        for (int c = 0; c < 6; c++) { char ch[80]; snprintf(ch, sizeof ch, "cartes/%s.json", L[c]); size_t n; char *f = (char *)lireContenu(ch, &n); if (!f) continue; free(f);
            C.id[0] = 0; mondeEntrer(L[c], -1, -1); tot += RCO.n; int a = RCO.n, x = a ? RCO.p[0].x : 0, z = a ? RCO.p[0].z : 0;
            for (i = 0; i < RCO.n; i++) { mal += !recMesh(RSO[RCO.p[i].s].modele) || (RSO[RCO.p[i].s].reste[0] && !recMesh(RSO[RCO.p[i].s].reste)); for (int k = 0; k < C.npass; k++) mal += abs(C.pass[k].x - RCO.p[i].x) + abs(C.pass[k].y - RCO.p[i].z) < 3; }
            C.id[0] = 0; mondeEntrer(L[c], -1, -1); int m = a && RCO.n ? RCO.p[0].x == x && RCO.p[0].z == z : 1; if (!m || a != RCO.n) mal++;
            SDL_Log("[test] %s : %d points de récolte", L[c], RCO.n); }
        verifier(NRSO >= 11 && tot > 20 && !mal, "des arbres, des rochers et des fleurs sur les cartes, loin des passages, toujours aux mêmes endroits");
        C.id[0] = 0; mondeEntrer("route-1", -1, -1); i = crPoint("arbre"); verifier(i >= 0, "un arbre à couper sur la Route 1"); if (i >= 0) crDevant(i); CR_FIN(1); }
    if (CR(1, .7f)) { verifier(recDevant() >= 0, "« Couper » devant l'arbre"); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "la récolte tient le budget"); capture("99o1-arbre-a-couper"); CR_FIN(2); }
    if (CR(2, .1f)) { IN.a = 1; CR_FIN(3); }
    if (CR(3, .13f)) { verifier(RCO.qui >= 0 && RCO.coups == (int)outilVal("hache", "coups", 3), "A : le héros donne des coups de hache"); capture("99o2-coup-de-hache"); CR_FIN(4); }
    if (ATH.phase == 4 && (RCO.tombe > .35f || AT.t > 6)) { verifier(RCO.tombe > 0, "l'arbre tombe"); capture("99o3-arbre-tombe"); CR_FIN(5); }
    if (CR(5, .9f)) { verifier(RCO.qui < 0 && sacCompte("bois") >= 2 && P.nrecolte == 1 && compXp(RSO[recSorte("arbre")].comp) > 0, "du bois dans le sac, une souche à la place"); capture("99o4-souche-et-bois");
        n0 = P.nrecolte; char *t = sauvegardeTexte(); Partie av = P; int ok = chargerTexte(t); free(t); verifier(ok && P.nrecolte == n0 && !strcmp(P.recolte[0].ou, av.recolte[0].ou), "la partie retient ce qui est coupé"); P = av; CR_FIN(6); }
    if (CR(6, .1f)) { P.recolte[0].t = (double)time(NULL) + 60; CR_FIN(7); }
    if (CR(7, .5f)) { capture("99o5-repousse"); P.recolte[0].t = 1; CR_FIN(8); }
    if (CR(8, 1.2f)) { i = crPoint("arbre"); verifier(i >= 0 && recAttend(i) <= 0, "l'arbre a repoussé"); i = crPoint("rocher");
        if (i < 0) { C.id[0] = 0; mondeEntrer("grotte-cristaux", -1, -1); i = crPoint("rocher"); }
        verifier(i >= 0, "un rocher à casser"); if (i >= 0) { crDevant(i); recolteInteragir(); verifier(RCO.qui < 0 && M.nlignes == 1, "sans pioche, le rocher ne se casse pas"); M.nlignes = 0; sacAjouter("pioche", 1); } CR_FIN(9); }
    if (CR(9, .5f)) { IN.a = 1; CR_FIN(10); }
    if (CR(10, .12f)) { capture("99o6-coup-de-pioche"); CR_FIN(11); }
    if (CR(11, 3.f)) { verifier(sacCompte("pierre") >= 1, "avec la pioche : de la pierre"); i = crPoint("fleurs"); if (i < 0) { C.id[0] = 0; mondeEntrer("route-1", -1, -1); i = crPoint("fleurs"); }
        verifier(i >= 0, "des fleurs à cueillir"); if (i >= 0) crDevant(i); CR_FIN(12); }
    if (CR(12, .5f)) { capture("99o7-fleurs"); CR_FIN(13); }
    if (CR(13, .1f)) { IN.a = 1; CR_FIN(14); }
    if (CR(14, 1.f)) { verifier(sacCompte("fleur-des-champs") >= 1, "cueillir une fleur");
        /* l'établi : les outils s'améliorent, les plans */
        int h0 = (int)outilVal("hache", "coups", 9); Recette *r = &REC[recetteIdx("outil-hache-2")]; for (int g = 0; g < r->ning; g++) sacAjouter(r->ing[g], r->q[g]); P.ncomp = 0; compGagner("artisanat", 3000);
        atelierOuvrir(1); MN.sel = crRecette("outil-hache-2"); verifier(MN.sel >= 0 && crRecette("outil-hache-3") < 0, "l'établi propose la hache suivante, pas celle d'après"); if (MN.sel < 0) MN.sel = 0; n0 = h0; CR_FIN(15); }
    if (CR(15, .3f)) { capture("99p1-etabli-hache"); CR_FIN(16); }
    if (CR(16, .1f)) { IN.a = 1; CR_FIN(17); }
    if (CR(17, .1f)) { verifier(outilNiveau("hache") == 2 && outilVal("hache", "coups", 9) < n0 && crRecette("outil-hache-3") >= 0, "la hache s'améliore : moins de coups");
        Recette *c = &REC[recetteIdx("etabli-cheminee")]; for (int g = 0; g < c->ning; g++) sacAjouter(c->ing[g], c->q[g]); MN.sel = crRecette("etabli-cheminee"); verifier(!recetteConnue(c), "la cheminée demande un plan"); cuisiner(recetteIdx("etabli-cheminee")); verifier(!sacCompte("meuble-cheminee"), "sans plan, pas de cheminée");
        MN.msgT = 0; CR_FIN(18); }
    if (CR(18, .3f)) { capture("99p2-plan-a-trouver"); verifier(planDonner("etabli-cheminee") && !planDonner("etabli-cheminee"), "le plan reçu une fois"); cuisiner(recetteIdx("etabli-cheminee")); verifier(sacCompte("meuble-cheminee") == 1, "avec le plan, la cheminée se fabrique");
        P.ncomp = 0; MX.n = 0; atelierOuvrir(0); verifier(V.liste[0] == MEL, "la cuisinière propose d'essayer un mélange"); MN.sel = 0; MN.msgT = 0; CR_FIN(19); }
    if (CR(19, .3f)) { capture("99p3-cuisine"); 
        for (i = 0; i < NREC; i++) if (!REC[i].lieu && REC[i].niveau == 2 && !recetteConnue(&REC[i])) break;
        verifier(i < NREC, "un plat à découvrir"); if (i >= NREC) CR_FIN(23); n0 = i; compGagner("cuisine", COMP[compIdx("cuisine")].seuil[1]);
        for (int g = 0; g < REC[i].ning; g++) sacAjouter(REC[i].ing[g], REC[i].q[g]); sacAjouter("lavande", 2); verifier(!recetteConnue(&REC[i]), "au niveau 2, le plat reste à découvrir"); CR_FIN(20); }
    if (CR(20, .1f)) { IN.a = 1; CR_FIN(21); }
    if (CR(21, .1f)) { verifier(MX.on, "la marmite s'ouvre"); melChoisir("lavande"); melCuisiner(); verifier(sacCompte("potee-surprise") == 1, "un mélange raté : une potée surprise"); melChoisir("lavande");
        for (int g = 0; g < REC[n0].ning; g++) if (melDans(REC[n0].ing[g]) < 0) melChoisir(REC[n0].ing[g]); MN.msgT = 0; CR_FIN(22); }
    if (CR(22, .3f)) { capture("99p4-melange"); MX.n = 0; for (int g = 0; g < REC[n0].ning; g++) melChoisir(REC[n0].ing[g]); CR_FIN(24); }
    if (CR(24, .1f)) { IN.y = 1; CR_FIN(25); }
    if (CR(25, .2f)) { verifier(recetteConnue(&REC[n0]) && sacCompte(REC[n0].donne) >= 1, "le bon mélange : un plat de plus dans le carnet"); capture("99p5-nouvelle-recette"); CR_FIN(23); }
    if (CR(23, .1f)) { carnetRecettesOuvrir(0); int t, n = carnetCompte(0, &t); verifier(V.carnet && n > 0 && n < t, "le carnet de recettes : connues et à découvrir"); SDL_Log("[test] carnet de cuisine : %d / %d", n, t); MN.sel = V.nliste > 9 ? 9 : 0; MN.msgT = 0; CR_FIN(26); }
    if (CR(26, .3f)) { capture("99p6-carnet"); CR_FIN(27); }
    if (CR(27, .1f)) { IN.droite = 1; CR_FIN(28); }
    if (CR(28, .1f)) { verifier(V.lieu == 1, "droite : les recettes de l'établi"); MN.page = PG_AUCUNE;
        /* les commandes des habitants */
        C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); Habitant *h = atSorte(HB_COMMANDES), *e = NULL; for (i = 0; i < C.npnj; i++) if (C.pnj[i].id == 96031) e = &C.pnj[i];
        verifier(h && e && e->sorte == HB_ATELIER, "à Bourg-Trèfle : le tableau des commandes et un établi"); if (h) { atDevant(h); CAMERA.voulu = 5; } CR_FIN(29); }
    if (CR(29, .6f)) { M.banniere = M.infoT = 0; capture("99p7-tableau-des-commandes"); CR_FIN(30); }
    if (CR(30, .1f)) { Habitant *h = atSorte(HB_COMMANDES); if (h) histoireParler(h); verifier(MN.page == PG_COMMANDES && P.ncmd == 3, "trois commandes par jour");
        if (P.ncmd) { snprintf(P.cmd[0].plan, sizeof P.cmd[0].plan, "etabli-bibliotheque"); commandeLivrer(0); verifier(!P.cmd[0].fait, "il manque les objets : rien n'est livré"); sacAjouter(jstr(cmdModele(P.cmd[0].id), "objet", ""), P.cmd[0].n); prix = P.argent; } MN.msgT = 0; MN.sel = 0; CR_FIN(31); }
    if (CR(31, .3f)) { capture("99p8-commandes"); CR_FIN(32); }
    if (CR(32, .1f)) { IN.a = 1; CR_FIN(33); }
    if (CR(33, .2f)) { verifier(P.ncmd && P.cmd[0].fait && P.argent == prix + P.cmd[0].prix && aDrap("plan:etabli-bibliotheque"), "livrer : des pièces et un plan de meuble"); capture("99p9-commande-livree");
        char *t = sauvegardeTexte(); Partie av = P; int ok = chargerTexte(t); free(t); verifier(ok && P.ncmd == av.ncmd && P.cmd[0].fait && !strcmp(P.cmd[0].id, av.cmd[0].id) && P.outil[OU_HACHE] == 1, "commandes et outils sont dans la sauvegarde"); CR_FIN(34); }
    if (CR(34, .1f)) { MN.page = PG_AUCUNE; P = garde; P.drapVer++; RCO.force = 0; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
#undef CR
#undef CR_FIN
}
#include "autotest_arcade.h"
#include "autotest_transports.h"
#include "autotest_village.h"
#include "bourg_essai.h"
#include "qualite_essai.h"
#include "autotest_manette.h"
#include "ambiance_essai.h"
static int autotestMaj(float dt) {
    AT.t += dt;
    IN.a = IN.b = IN.menu = IN.y = IN.haut = IN.bas = IN.gauche = IN.droite = IN.tap = 0; IN.mx = IN.my = IN.cam = 0;
    IN.zoom = IN.recentrer = IN.courir = 0;
    if (AT_ENLIGNE == 1) return autotestEnLigne(dt);
    if (AT_ENLIGNE == 2) return autotestZoe(dt);
    if (AT_ENLIGNE == 3) return autotestTactile(dt);
    /* pendant tout le scénario, le joueur ne doit jamais se trouver dans une case bloquée */
    if (ETAT == E_MONDE && C.L && C.bloque[(int)clampf(floorf(M.z), 0, CARTE_MAX - 1)][(int)clampf(floorf(M.x), 0, CARTE_MAX - 1)] % 3) {   /* (un décor à formes : on peut être dans sa case) */ if (!AT.dansMur) SDL_Log("[test] dans un mur : étape %d, %s (%.2f, %.2f)", AT.etape, C.id, M.x, M.z); AT.dansMur++; }
    switch (AT.etape) {
    case 0: VUE_DRESSEURS = 0; heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); meteoMaj(); OPT.rencontres = 1; OPT.inverser = 0; if (titreEssai()) suivante(); break;
    case 1: if (fabsf(AT.t - 0.2f) < dt * 0.5f) { verifier(ETAT == E_CHOIX, "choix du premier Animone"); } if (AT.t > 1.0f) { capture("2-choix"); IN.a = 1; suivante(); } break;
    case 2:
        if (AT.t < 0.3f) break;
        verifier(ETAT == E_MONDE && P.n == 1 && !strcmp(C.id, "bourg-trefle"), "arrivée à Bourg-Trèfle avec un Animone");
        verifier(M.nlignes > 0, "le message de bienvenue");
        suivante(); break;
    case 3:   /* passer le message de bienvenue */
        if (M.nlignes) { if (fmodf(AT.t, 0.3f) < dt) IN.a = 1; break; }
        if (AT.t > 1) { M.camAngle = 0.8f; M.x = 30.5f; M.z = 11.5f; M.caseX = 30; M.caseZ = 11; suivante();   /* à côté de la porte de Mamie Rose, pas dessus */
            const char *e = getenv("ANIMONE3D_ETAPE"); if (e && atoi(e) > 4) AT.etape = atoi(e); }   /* essais : sauter à une étape (seule) */
        break;
    case 4:   /* marcher un peu, tourner la caméra */
        IN.my = -1; IN.mx = 0.3f; IN.cam = 0.4f;
        if (AT.t > 1.2f) {
            SDL_Log("[test] une image du village : %d appels de dessin, %d triangles, %d/%d blocs", STATS_IMAGE.appels, STATS_IMAGE.triangles, STATS_IMAGE.blocsVus, STATS_IMAGE.blocs);
            verifier(STATS_IMAGE.appels > 0 && STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "budget d'une image (300 appels, 150 000 triangles)");
            { GLint ech = 0; glGetIntegerv(GL_SAMPLES, &ech);     /* le lissage des bords (plat.h) : la fenêtre a bien ses échantillons */
              verifier(LISSAGE_OBTENU == LISSAGE && ech == LISSAGE_OBTENU, "lissage des bords (MSAA) : la console donne ce qui est demandé"); }
            capture("3-village"); verifier(!strcmp(lecteurNom(&M.suivLect, &espece(P.equipe[0].esp)->modele), "marche"), "l'Animone qui suit marche avec le joueur"); suivante(); }
        break;
    case 5: { /* parler à Mamie Rose (elle soigne) */
        Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].soigne) h = &C.pnj[i];
        verifier(h != NULL, "Mamie Rose est là");
        if (!h) { suivante(); break; }
        P.equipe[0].pv = 1;
        M.x = h->x; M.z = h->z + 1.0f; M.angle = PI; M.camAngle = 0.3f;
        IN.a = 1; suivante(); break; }
    case 6:
        if (AT.t < 0.3f) break;
        if (AT.t < 0.35f) { verifier(M.nlignes > 0, "parler à un habitant"); capture("4-dialogue"); }
        if (M.nlignes) { if (fmodf(AT.t, 0.3f) < dt) IN.a = 1; break; }
        verifier(P.equipe[0].pv == P.equipe[0].pvmax, "Mamie Rose soigne l'équipe");
        suivante(); break;
    case 7:   /* prendre le passage vers la Route 1 (au nord) */
        if (AT.t < dt * 1.5f) { M.x = 24.5f; M.z = 2.5f; M.caseX = 24; M.caseZ = 2; M.camAngle = 0; }
        IN.my = -1;
        if (!strcmp(C.id, "route-1")) { verifier(1, "passage vers la Route 1"); suivante(); }
        else if (AT.t > 4) { verifier(0, "passage vers la Route 1"); suivante(); }
        break;
    case 8: if (AT.t > 0.8f) { capture("5-route"); suivante(); } break;
    case 9: { /* les hautes herbes : une rencontre */
        int ok = 0;
        for (int y = 1; y < C.H - 1 && !ok; y++) for (int x = 1; x < C.L - 1 && !ok; x++) if (C.herbe[y][x] && C.herbe[y][x + 1] && !C.bloque[y][x]) {
            M.x = x + .5f; M.z = y + .5f; M.caseX = x; M.caseZ = y; M.camAngle = PI / 2; ok = 1;   /* caméra à droite : avancer = vers +x… */
        }
        verifier(ok, "des hautes herbes sur la Route 1");
        C.taux = 100; M.pasSansRencontre = 0; suivante(); break; }
    case 10:  /* avancer vers +x : on pousse le bâton dans ce sens, vu de la caméra */
        { float fx = -sinf(M.camAngle), rx = cosf(M.camAngle); IN.mx = rx; IN.my = -fx; }
        if (ETAT == E_COMBAT) { verifier(1, "rencontre dans les hautes herbes"); C.taux = 12; suivante(); }
        else if (AT.t > 3) { verifier(0, "rencontre dans les hautes herbes"); C.taux = 12; AT.etape = 13; AT.t = 0; }
        break;
    case 11: /* ce premier combat : on fuit */
        if (AT.t > 1.0f && AT.t < 1.0f + dt * 1.5f) capture("6-combat");
        if (B.etat == B_MENU && AT.t > 1.2f) { B.sel = 3; IN.a = 1; suivante(); }
        else if (AT.t > 12) { verifier(0, "le menu du combat"); suivante(); }
        break;
    case 12: if (ETAT == E_MONDE) { verifier(1, "fuir un combat"); suivante(); } else if (AT.t > 6) { verifier(0, "fuir un combat"); suivante(); } break;
    case 13: /* un combat jusqu'au K.O. */
        combatDemarrer(espIdx("pioupette"), 2); AT.combats = P.victoires; suivante(); break;
    case 14:
        MSG_DUREE = 0.4f;
        if (ETAT == E_COMBAT) {   /* les animations du combat */
            const char *a = lecteurNom(&B.lect[0], bModele(0)), *b = lecteurNom(&B.lect[1], bModele(1));
            if (!strncmp(a, "attaque-", 8) || !strncmp(b, "attaque-", 8)) AT.vuAttaque = 1;
            if (!strcmp(a, "coup-recu") || !strcmp(b, "coup-recu")) AT.vuCoup = 1;
            if (!strcmp(b, "ko")) AT.vuKo = 1;
        }
        if (ETAT != E_COMBAT) {
            verifier(AT.vuAttaque && AT.vuCoup && AT.vuKo, "combat animé : attaque, coup reçu, K.O."); verifier(P.victoires == AT.combats + 1 || P.equipe[0].pv == P.equipe[0].pvmax, "combat fini"); verifier(P.victoires == AT.combats + 1, "victoire et expérience"); suivante(); break; }
        if (B.etat == B_MENU) { B.sel = 0; IN.a = 1; }
        else if (B.etat == B_ATTAQUES) {
            int best = 0; for (int i = 0; i < bMon(0)->natt; i++) if (ATT[bMon(0)->att[i]].puissance > ATT[bMon(0)->att[best]].puissance) best = i;
            B.sel = best; IN.a = 1;
            if (AT.t > 0.5f && AT.t < 3) capture("7-attaque");
        }
        if (B.attT > 0.4f && B.attT < 0.45f) capture("7-attaque");
        if (AT.t > 60) { verifier(0, "combat fini"); suivante(); }
        break;
    case 15: /* attraper un Animone avec une Bulle */
        combatDemarrer(espIdx("lucioly"), 3); B.sauvage.pv = 1; B.pvCible[1] = B.pvAff[1] = 1; P.bulles = 20; suivante(); break;
    case 16:
        if (ETAT != E_COMBAT) { verifier(P.n == 2 && P.attrapes[espIdx("lucioly")], "attraper Lucioly avec une Bulle"); suivante(); break; }
        if (B.etat == B_MENU) { B.sauvage.pv = 1; B.pvCible[1] = 1; P.equipe[B.moi].pv = P.equipe[B.moi].pvmax; B.sel = 1; IN.a = 1; }
        else if (B.etat == B_SAC) { SACC.poche = 0; IN.a = 1; }      /* le sac : la Bulle */
        if (B.bulleVisible && B.secoue > 0.2f && B.secoue < 0.25f) capture("8-bulle");
        if (AT.t > 60) { verifier(0, "attraper Lucioly avec une Bulle"); suivante(); }
        break;
    case 17: /* le Bois des Lucioles */
        mondeEntrer("bois-luciole", 9.5f, 18.5f); M.camAngle = 2.6f; suivante(); break;
    case 18:
        IN.my = -0.6f;
        if (AT.t > 1.5f) { verifier(!strcmp(C.id, "bois-luciole"), "le Bois des Lucioles"); capture("9-bois"); suivante(); }
        break;
    case 19: /* le menu, puis sauvegarder et recharger */
        IN.menu = 1; suivante(); break;
    case 20:
        if (AT.t > 0.12f && AT.t < 0.12f + dt * 1.5f) { verifier(MN.page == PG_MENU && !menuTiroir, "le menu : la barre du bas (comme Animone 2D)"); capture("9b-menu"); }
        if (fabsf(AT.t - 0.3f) < dt * 0.5f) MN.sel = menuIdx(MN_SUCCES);          /* une case du tiroir : il s'ouvre sur son onglet */
        if (AT.t > 0.42f && AT.t < 0.42f + dt * 1.5f) { verifier(menuTiroir && menuOnglet == 1 && menuIdx(MN_BADGES) > 4, "le tiroir « Plus » s'ouvre sur l'onglet Collection"); capture("9c-menu-tiroir"); }
        if (fabsf(AT.t - 0.55f) < dt * 0.5f) { verifier(MN.page == PG_MENU, "ouvrir le menu"); MN.sel = 0; IN.a = 1; }
        if (AT.t > 0.8f && AT.t < 0.8f + dt * 1.5f) capture("10-equipe");
        if (AT.t > 1.0f) { IN.b = 1; suivante(); }
        break;
    case 21:
        if (fabsf(AT.t - 0.2f) < dt * 0.5f) { verifier(MN.page == PG_MENU, "revenir au menu"); MN.sel = menuIdx(MN_SAUVER); IN.a = 1; }
        if (AT.t > 0.6f) {
            verifier(!MN.page, "sauvegarder depuis le menu");
            Partie avant = P; memset(&P, 0, sizeof P);
            verifier(charger() && P.n == avant.n && !strcmp(P.carte, "bois-luciole") && P.equipe[1].esp == avant.equipe[1].esp, "recharger la sauvegarde");
            suivante();
        }
        break;
    case 22: { /* les modèles 3D lus dans les .glb (tools/gen_animone3d.py) : les mêmes que les formes simples */
        int tous = NESP > 0, pareil = 1;
        for (int i = 0; i < NESP; i++) {
            tous &= espece(i)->glb;
            char nom[80]; snprintf(nom, sizeof nom, "animones/%.31s.json", ESP[i].id);
            cJSON *j = lireJSON(nom); Constr f = {0}, g = {0};
            if (j) construireModele(&f, cJSON_GetObjectItem(j, "modele"), m4id());
            snprintf(nom, sizeof nom, "animones3d/%.31s.glb", ESP[i].id);
            int t = glbLireModele(nom, &g);
            /* même nombre de triangles, même boîte englobante, mêmes couleurs (à l'arrondi sRGB près) */
            float bf[6] = {1e9, 1e9, 1e9, -1e9, -1e9, -1e9}, bg[6] = {1e9, 1e9, 1e9, -1e9, -1e9, -1e9}, cf = 0, cg = 0;
            for (int k = 0; k < f.n; k++) for (int a = 0; a < 3; a++) { bf[a] = fminf(bf[a], f.v[k * VF + a]); bf[a + 3] = fmaxf(bf[a + 3], f.v[k * VF + a]); cf += f.v[k * VF + 6 + a] + f.v[k * VF + 9]; }
            for (int k = 0; k < g.n; k++) for (int a = 0; a < 3; a++) { bg[a] = fminf(bg[a], g.v[k * VF + a]); bg[a + 3] = fmaxf(bg[a + 3], g.v[k * VF + a]); cg += g.v[k * VF + 6 + a] + g.v[k * VF + 9]; }
            int ok = f.n > 0 && f.n == g.n && t * 3 == g.n && fabsf(cf - cg) < 0.01f * f.n;
            for (int a = 0; a < 6; a++) ok &= fabsf(bf[a] - bg[a]) < 1e-3f;
            if (!ok) SDL_Log("[test] %s : formes %d sommets, .glb %d sommets", ESP[i].id, f.n, g.n);
            if (i >= 10) especeOublier(&ESP[i]);     /* les 461 ne tiennent pas tous en mémoire */
            pareil &= ok; free(f.v); free(g.v); cJSON_Delete(j);
        }
        verifier(tous, "les modèles des Animones viennent des .glb");
        verifier(pareil, "les .glb donnent les mêmes modèles que les formes simples");
        Constr c = {0};
        verifier(!glbLireModele("animones3d/absent.glb", &c) && !glbLireModele("jeu.json", &c) && c.n == 0, "un .glb absent ou abîmé est refusé sans planter");
        suivante(); break; }
    case 23: /* la caméra : 3 crans de zoom, recentrer derrière le joueur */
        if (AT.t < dt * 1.5f) {
            mondeEntrer("bourg-trefle", 24.5f, 2.5f);
            M.nlignes = 0; verifier(CAMERA.cran == 1 && CAM_CRANS[1] == 6.0f, "la caméra commence à 6 m");
        }
        if (fabsf(AT.t - 0.1f) < dt * 0.5f) { IN.zoom = 1; }
        if (fabsf(AT.t - 0.2f) < dt * 0.5f) { verifier(CAMERA.cran == 2, "zoom : cran loin"); IN.zoom = 1; }
        if (fabsf(AT.t - 0.3f) < dt * 0.5f) { verifier(CAMERA.cran == 0, "zoom : cran proche"); IN.zoom = 1; }
        if (fabsf(AT.t - 0.4f) < dt * 0.5f) { verifier(CAMERA.cran == 1, "zoom : retour au cran normal"); M.angle = 1.0f; M.camAngle = 3.0f; IN.recentrer = 1; }
        /* le zoom libre (demande de steve, 2026-12-20) : molette, pincement, + / -, stick droit, boutons tactiles */
        if (fabsf(AT.t - 0.5f) < dt * 0.5f) IN.zoomPlus = -0.5f;
        if (fabsf(AT.t - 0.6f) < dt * 0.5f) { verifier(fabsf(CAMERA.voulu - 6 * expf(-0.5f)) < 0.01f, "zoom libre : plus près"); IN.zoomPlus = 5; }
        if (fabsf(AT.t - 0.7f) < dt * 0.5f) { verifier(CAMERA.voulu == CAM_ZMAX, "zoom libre : pas plus loin que 14 m"); IN.zoomTenu = -1; }
        if (fabsf(AT.t - 0.8f) < dt * 0.5f) { verifier(CAMERA.voulu < CAM_ZMAX - 0.1f, "zoom libre : tenir + rapproche"); M.nlignes = 1; IN.zoomPlus = -5; }
        if (fabsf(AT.t - 0.9f) < dt * 0.5f) { verifier(CAMERA.voulu > CAM_ZMIN + 1, "pas de zoom pendant un dialogue"); M.nlignes = 0; IN.zoom = 1; }
        if (fabsf(AT.t - 1.0f) < dt * 0.5f) { verifier(CAMERA.cran == 2 && CAMERA.voulu == CAM_CRANS[2], "un cran après le zoom libre"); IN.zoom = 1; }
        if (fabsf(AT.t - 1.05f) < dt * 0.5f) IN.zoom = 1;
        if (AT.t > 1.2f) {
            verifier(CAMERA.cran == 1 && CAMERA.voulu == 6.0f, "retour au cran normal (6 m)");
            float d = fabsf(fmodf(M.camAngle - (M.angle + PI) + 7 * PI, 2 * PI) - PI);
            verifier(d < 0.05f, "recentrer la caméra derrière le joueur");
            suivante();
        }
        break;
    case 24: { /* la caméra se rapproche quand une maison la cache */
        if (AT.t < dt * 1.5f) {
            int ok = 0;
            for (int z = 0; z + 3 < C.H && !ok; z++) for (int x = 0; x < C.L && !ok; x++)
                if (C.haut[z][x] == 35 && !C.bloque[z + 1][x] && !C.bloque[z + 2][x] && !C.bloque[z + 3][x]) {
                    M.x = x + .5f; M.z = z + 1.6f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z + 1; M.angle = 0; M.camAngle = PI; ok = 1;
                }
            verifier(ok, "une maison à Bourg-Trèfle");
            if (!ok) { suivante(); break; }
        }
        if (AT.t > 0.8f) {
            capture("11-camera-maison");
            verifier(CAMERA.libre < CAM_CRANS[1] - 1 && CAMERA.dist >= CAM_MIN - 0.01f && CAMERA.dist < CAM_CRANS[1] - 1, "la caméra se rapproche devant une maison");
            suivante();
        }
        break; }
    case 25:
        M.camAngle = 0;    /* dos à la maison : plus rien ne gêne */
        if (AT.t > 1.5f) { verifier(CAMERA.dist > CAM_CRANS[1] - 0.3f, "la caméra repart à 6 m quand plus rien ne gêne"); suivante(); }
        break;
    case 26: { /* les collisions : on glisse le long d'un mur sans y entrer */
        int ok = 0, cx = 0, cz = 0;
        for (int z = 1; z + 1 < C.H && !ok; z++) for (int x = 1; x + 1 < C.L && !ok; x++)
            if (C.bloque[z][x] && C.bloque[z][x] != 3 && !caseMur(x, z + 1, hauteurNiv(C.niv[z + 1][x])) && !caseMur(x + 1, z + 1, hauteurNiv(C.niv[z + 1][x])) && C.niv[z + 1][x] == C.niv[z + 1][x + 1]) { cx = x; cz = z; ok = 1; }
        verifier(ok, "un mur pour les collisions");
        if (ok) {
            float x = cx + .5f, z = cz + 1.5f;
            for (int i = 0; i < 60; i++) physDeplacer(&x, &z, 0.3f / 60, -1.0f / 60, 0.24f);
            verifier(z >= cz + 1 + 0.24f - 0.01f, "le mur arrête le joueur");
            verifier(x > cx + .5f + 0.25f, "le joueur glisse le long du mur");
            float a = x, b = z; physDeplacer(&a, &b, 0, -40, 0.24f);   /* un très grand pas ne traverse pas non plus */
            verifier(b >= cz + 1 + 0.24f - 0.01f, "un grand pas ne traverse pas le mur");
        }
        suivante(); break; }
    case 27: /* courir : plus vite que marcher */
        if (AT.t < dt * 1.5f) { mondeEntrer("route-1", 8.5f, 20.5f); M.camAngle = 0; AT.x0 = M.x; AT.z0 = M.z; }
        IN.my = -1; IN.courir = 1;
        if (AT.t > 0.5f) {
            verifier(M.course && vitesseDe("course", 0) > vitesseDe("marche", 0), "courir");
            verifier(!strcmp(lecteurNom(&M.suivLect, &espece(P.equipe[0].esp)->modele), "course"), "l'Animone qui suit court aussi");
            verifier(AT.dansMur == 0, "le joueur n'est jamais entré dans une case bloquée");
            suivante();
        }
        break;
    case 28: { /* les squelettes et les 12 animations du cahier des charges */
        static const char *noms[12] = {"attente", "marche", "course", "saut-de-joie", "attaque-physique", "attaque-distance",
                                       "attaque-statut", "coup-recu", "ko", "entree-combat", "sortie-bulle", "calin"};
        int tous = NESP > 0, repos = 1, joie = 1, ko = 1, boucle = 1;
        for (int i = 0; i < NESP; i++) {
            Modele *m = &espece(i)->modele;
            int ok = m->peau && m->nos >= 6;
            for (int k = 0; k < 12; k++) ok &= modeleAnimIdx(m, noms[k]) >= 0;
            if (!ok) SDL_Log("[test] %s : peau %d, %d os, %d animations", ESP[i].id, m->peau, m->nos, m->nanims);
            tous &= ok; if (!ok) continue;
            Pose p, q; float l[OS_MAX * 12]; M4 g[OS_MAX];
            /* au repos, les sommets ne bougent pas : chaque matrice d'os vaut l'identité */
            animPose(m, -1, 0, &p); poseMatrices(m, &p, l, g);
            for (int o = 0; o < m->nos; o++) for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) repos &= fabsf(l[o * 12 + r * 4 + c] - (r == c)) < 1e-4f;
            int rac = osIdx(m, "racine");
            /* au milieu du saut de joie, l'Animone est en l'air ; à la fin du K.O., il est couché */
            animPose(m, modeleAnimIdx(m, "saut-de-joie"), 0.5f, &p); poseMatrices(m, &p, l, g); joie &= rac >= 0 && g[rac].m[13] > 0.2f;
            animPose(m, modeleAnimIdx(m, "ko"), 5, &p); poseMatrices(m, &p, l, g); ko &= rac >= 0 && fabsf(g[rac].m[5]) < 0.2f;
            /* « attente » boucle : même pose une durée plus tard */
            int a = modeleAnimIdx(m, "attente"); float d = m->anims[a].duree;
            animPose(m, a, 0.3f, &p); animPose(m, a, 0.3f + d, &q);
            for (int o = 0; o < m->nos; o++) for (int k = 0; k < 4; k++) boucle &= fabsf(p.q[o][k] - q.q[o][k]) < 1e-3f;
            if (i >= 10) especeOublier(&ESP[i]);
        }
        verifier(tous, "chaque Animone a un squelette et les 12 animations");
        verifier(repos, "au repos, le squelette ne déforme pas le modèle");
        {   /* les squelettes ajoutés pour les Animones détaillés (tools/recettes3d.py) : chacun a ses os et sa façon de bouger */
            static const struct { const char *id, *fam, *os; } FA[9] = {{"dragonarc", "dragon", "aile.g"}, {"gouttox", "slime", "pied.g"}, {"koinou", "poisson", "queue2"},
                {"lampreviathan", "serpent", "anneau.3"}, {"araignette", "insecte", "patte.4.d"}, {"pieuvrette", "tentacules", "tentacule.8"}, {"fumichon", "fantome", "satellite"}, {"boulonnet", "roulant", "roue.ar.g"}, {"griffonroi", "griffon", "aile.g"}};
            int fam = 1, bouge = 1, mou = 0;
            for (int i = 0; i < 9; i++) {
                int e = espIdx(FA[i].id); if (e < 0) { fam = 0; continue; }
                Modele *m = &espece(e)->modele; int o = osIdx(m, FA[i].os), c = osIdx(m, "corps");
                if (strcmp(m->famille, FA[i].fam) || o < 0 || c < 0) { SDL_Log("[test] %s : squelette « %s », os %s : %d", FA[i].id, m->famille, FA[i].os, o); fam = 0; continue; }
                float ecart = 0; Pose p, r; poseRepos(m, &r);
                for (int k = 0; k < 8; k++) {
                    animPose(m, modeleAnimIdx(m, "marche"), k * 0.1f, &p);
                    for (int q = 0; q < 4; q++) ecart = fmaxf(ecart, fabsf(p.q[o][q] - r.q[o][q]));
                    if (!strcmp(m->famille, "slime")) { ecart = fmaxf(ecart, fabsf(p.s[c].y - 1)); if (p.s[c].y < 0.95f && p.s[c].x > 1.02f) mou = 1; }
                }
                if (ecart < 0.02f) { SDL_Log("[test] %s : %s ne bouge pas en marchant", FA[i].id, FA[i].os); bouge = 0; }
                if (e >= 10) especeOublier(&ESP[e]);
            }
            verifier(fam, "les 9 squelettes ajoutés : dragon, griffon, slime, poisson, serpent, insecte, tentacules, fantome, roulant");
            verifier(bouge && mou, "chacun bouge à sa façon en marchant, et le slime s'écrase");
        }
        verifier(joie, "saut de joie : l'Animone est en l'air");
        verifier(ko, "K.O. : l'Animone est couché");
        verifier(boucle, "l'attente boucle sans à-coup");
        /* le fondu entre deux animations */
        Modele *m = &espece(0)->modele; Lecteur l = lecteurNeuf();
        lecteurJouer(&l, m, "attente"); lecteurAvancer(&l, 0.5f); lecteurJouer(&l, m, "marche");
        int fondu = l.fondu < FONDU && l.avant == modeleAnimIdx(m, "attente");
        lecteurAvancer(&l, 0.3f);
        verifier(fondu && l.fondu >= FONDU && !strcmp(lecteurNom(&l, m), "marche"), "fondu d'une animation à l'autre");
        AT.planche = 1; suivante(); break; }
    case 29: /* une planche : les 12 animations de chaque Animone (voir autotestPlanche) */
        if (AT.t > 0.3f && AT.t < 0.3f + dt * 1.5f) capture("12-animations");
        if (AT.t > 0.5f) { AT.planche = 0; suivante(); }
        break;
    case 30: /* les blocs : seuls ceux qui sont dans le champ sont dessinés */
        if (AT.t < dt * 1.5f) { mondeEntrer("route-1", 4.5f, 15.5f); M.camAngle = PI / 2; M.angle = -PI / 2; }
        if (AT.t > 0.5f) {
            int tri = 0; for (int i = 0; i < C.nblocs; i++) tri += C.blocs[i].m.n / 3;
            SDL_Log("[test] Route 1 : %d blocs, %d vus, %d triangles de terrain", C.nblocs, STATS_IMAGE.blocsVus, tri);
            verifier(C.nblocs == 8 && tri > 0, "la Route 1 est découpée en 8 blocs de 8 m");
            verifier(STATS_IMAGE.blocsVus > 0 && STATS_IMAGE.blocsVus < C.nblocs, "les blocs hors du champ ne sont pas dessinés");
            suivante();
        }
        break;
    case 31: { /* les niveaux de détail */
        int ok = NESP > 0;
        for (int i = 0; i < NESP; i++) {
            Modele *m = &espece(i)->modele; int *t = m->trianglesLod;
            int bon = m->nlod == 2 && t[0] > t[1] && t[1] > t[2] && t[1] <= 1500 && t[2] >= 100 && t[2] <= 500;
            if (!bon) SDL_Log("[test] %s : %d niveaux, %d / %d / %d triangles", ESP[i].id, m->nlod + 1, t[0], t[1], t[2]);
            ok &= bon;
            if (i >= 10) especeOublier(&ESP[i]);
        }
        verifier(ok, "3 niveaux de détail pour chacun des 461 Animones (LOD 1 : 1 500 triangles au plus, LOD 2 : 500)");
        { int d = PERSO_DETAIL; PERSO_DETAIL = PD_EQUILIBRE; verifier(lodPourDistance(5) == 1 && lodPourDistance(20) == 2, "détail équilibré : LOD 1 près du joueur, LOD 2 de loin"); PERSO_DETAIL = PD_MAX; verifier(!lodPourDistance(5) && !lodPourDistance(20), "détail au maximum : le modèle entier, même de loin"); PERSO_DETAIL = d; LOD_BASE = 0; }
        suivante(); break; }
    case 32: { /* le repli 2D : un Animone sans modèle 3D est montré par son image */
        int ok = NESP > 0;
        for (int i = 0; i < NESP; i++) {
            Espece *e = espece(i); if (!(e->image.tex && e->image.l == 256)) { if (ok) SDL_Log("[test] %s : pas d'image 2D", e->id); ok = 0; }
            if (i >= 10) especeOublier(e);
        }
        verifier(ok, "chaque Animone a son image 2D (contenu/animones2d)");
        int e = espIdx("pioupette");
        AT.cache = espece(e)->modele.mesh; espece(e)->modele.mesh.n = 0;     /* comme si le modèle manquait */
        combatDemarrer(e, 3); suivante(); break; }
    case 33:
        if (AT.t > 1.5f) {
            capture("13-repli-2d");
            verifier(ETAT == E_COMBAT && STATS_IMAGE.panneaux >= 1, "un Animone sans modèle apparaît en image 2D en combat");
            suivante();
        }
        break;
    case 34: /* la capture est prise à l'image suivante : on attend avant de revenir au monde */
        if (AT.t > 0.2f) { espece(espIdx("pioupette"))->modele.mesh = AT.cache; ETAT = E_MONDE; suivante(); }
        break;
    case 35: { /* les règles d'Animone 2D (regles.h, copie automatique) : mêmes stats, mêmes dégâts */
        Mon m = P.equipe[0]; Espece *e = espece(m.esp);
        int ok = m.pvmax == carStat(m.car, ST_PV, reglePv(e->pv, m.niv)) && m.atq == carStat(m.car, ST_ATQ, regleStat(e->atq, m.niv)) && xpPourNiveau(10) == 1000;
        verifier(ok, "les stats suivent les règles d'Animone 2D (regles.h)");
        /* quelques valeurs calculées dans Animone 2D : un niveau 5 de base 45 PV, un coup de puissance 40 */
        int d = (int)regleDegats(5, 40, 10, 10, 1.5f, 2, 0.5f, 0);
        verifier(reglePv(45, 5) == 21 && regleStat(49, 5) == 9 && d == 14 && fabsf(regleCran(-1) - 2.f / 3) < 1e-6f
                 && regleXpGagnee(60, 5, 5, 1, 1) == 43 && regleCapture(10, 10, 255, 1) > 0.41f,
                 "les formules partagées donnent les mêmes nombres qu'Animone 2D");
        suivante(); break; }
    case 36: /* Porte A : Bourg-Trèfle et ses 10 Animones en liberté */
        if (AT.t < dt * 1.5f) {
            verifier(NESP >= 461, "les 461 Animones d'Animone sont là");
            int ok = 1; for (int i = 0; i < 10; i++) ok &= espece(i)->modele.mesh.n > 0 && espece(i)->modele.peau && espece(i)->modele.nlod == 2 && espece(i)->image.tex;
            verifier(ok, "chacun a son modèle 3D, son squelette, ses niveaux de détail et son image 2D");
            mondeEntrer("route-1", 8.5f, 20.5f); mondeEntrer("bourg-trefle", 24.5f, 2.5f);   /* on revient : les promeneurs sont replacés */
            verifier(NPROM == 10, "10 Animones se promènent à Bourg-Trèfle");
            for (int i = 0; i < NPROM; i++) { AT.prom[i][0] = PROM[i].x; AT.prom[i][1] = PROM[i].z; }
            M.camAngle = PI; CAMERA.cran = 2;
        }
        if (AT.t > 6) {
            int bouge = 0, libres = 1;
            for (int i = 0; i < NPROM; i++) {
                if (fabsf(PROM[i].x - AT.prom[i][0]) + fabsf(PROM[i].z - AT.prom[i][1]) > 0.5f) bouge++;
                libres &= !caseMur((int)floorf(PROM[i].x), (int)floorf(PROM[i].z), 0) && !C.herbe[(int)floorf(PROM[i].z)][(int)floorf(PROM[i].x)];
            }
            verifier(bouge >= 5, "ils se promènent (la moitié au moins a bougé en 6 s)");
            verifier(libres, "aucun n'est dans un mur ni dans les hautes herbes");
            /* on les range devant la caméra pour la photo et le budget : les 10 à la fois */
            for (int i = 0; i < NPROM; i++) { PROM[i].x = 21.3f + (i % 5) * 1.6f; PROM[i].z = 11.4f + (i / 5) * 1.2f; PROM[i].pause = 10; PROM[i].angle = 0; }
            M.x = 24.5f; M.z = 17.5f; M.y = hauteurSol(M.x, M.z); M.camAngle = 0; CAMERA.cran = 2;
            suivante();
        }
        break;
    case 37:
        if (fabsf(AT.t - 0.2f) < dt * 0.5f) IN.mesures = 1;            /* le bouton « - » : les mesures s'affichent */
        if (fabsf(AT.t - 0.5f) < dt * 0.5f) {
            verifier(MESURES && IPS > 0, "les mesures (images par seconde) s'affichent avec le bouton « - »");
            capture("14-porte-a");
            SDL_Log("[test] Porte A, les 10 Animones à l'image : %d appels de dessin, %d triangles, %d/%d blocs",
                    STATS_IMAGE.appels, STATS_IMAGE.triangles, STATS_IMAGE.blocsVus, STATS_IMAGE.blocs);
            verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "Porte A : budget d'une image avec les 10 Animones (300 appels, 150 000 triangles)");
            suivante();
        }
        break;
    case 38: /* lot 2 : chaque carte de la Vallée se charge et tient le budget */
        if (AT.t < dt * 1.5f) {
            verifier(NVALLEE >= 31, "les cartes extérieures de la Vallée sont converties");
            VQ.essai = 1;                 /* (le Village des Joueurs sans NAS : on le visite quand même) */
            mondeEntrer(CARTES_VALLEE[ATV.i], 1.5f, 1.5f); placerLibre(); M.camAngle = 0.4f; CAMERA.cran = 1;
            verifier(!strcmp(C.id, CARTES_VALLEE[ATV.i]) && C.nblocs > 0, CARTES_VALLEE[ATV.i]);
            if (C.interieur) { ATV.interieurs++; CAMERA.cran = 0; }
            for (int k = 0; k < C.npass; k++) {       /* chaque passage mène à une carte qui existe */
                char n[96]; snprintf(n, sizeof n, "cartes/%s.json", C.pass[k].carte); cJSON *j = lireJSON(n);   /* (les étages de la tour sont faits par tourGenerer) */
                if (!j && strncmp(C.pass[k].carte, "tour-etage-", 11)) { ATV.passagesKo++; SDL_Log("[test] %s : le passage vers « %s » ne mène nulle part", C.id, C.pass[k].carte); }
                cJSON_Delete(j);
            }
        }
        if (AT.t > 0.35f) {
            SDL_Log("[test] %s (%dx%d, %s) : %d appels, %d triangles, %d/%d blocs", C.id, C.L, C.H, M.x > 0 ? "ok" : "?", STATS_IMAGE.appels, STATS_IMAGE.triangles, STATS_IMAGE.blocsVus, STATS_IMAGE.blocs);
            if (STATS_IMAGE.triangles > ATV.pires[1]) { ATV.pires[0] = STATS_IMAGE.appels; ATV.pires[1] = STATS_IMAGE.triangles; snprintf(ATV.pire, sizeof ATV.pire, "%s", C.id); }
            if (STATS_IMAGE.appels > 300 || STATS_IMAGE.triangles > 150000) { char b[96]; snprintf(b, sizeof b, "budget d'une image à %s", C.id); verifier(0, b); }
            const char *photo = !strcmp(C.id, "desert-dore") ? "15-desert" : !strcmp(C.id, "col-des-neiges") ? "16-neige" :
                                !strcmp(C.id, "grotte-cristaux") ? "17-grotte" : !strcmp(C.id, "village-sakura") ? "18-sakura" :
                                !strcmp(C.id, "volcan-braise") ? "19-volcan" : !strcmp(C.id, "maison-rose") ? "20-interieur" :
                                !strcmp(C.id, "arene-village-sakura") ? "21-arene" : NULL;
            if (photo) capture(photo);
            if (++ATV.i < NVALLEE) AT.t = 0; else suivante();
        }
        break;
    case 39:
        VQ.essai = 0;
        SDL_Log("[test] la carte la plus lourde : %s, %d appels, %d triangles", ATV.pire, ATV.pires[0], ATV.pires[1]);
        verifier(ATV.passagesKo == 0, "tous les passages de la Vallée mènent à une carte");
        SDL_Log("[test] %d cartes dont %d intérieurs", NVALLEE, ATV.interieurs);
        verifier(ATV.interieurs >= 30, "les intérieurs de la Vallée (maisons, boutiques, arènes, nids…) sont là");
        verifier(ATV.pires[1] <= 150000, "toutes les cartes de la Vallée tiennent le budget (150 000 triangles)");
        mondeEntrer("bourg-trefle", 32.5f, 11.5f); M.camAngle = 0; CAMERA.cran = 1;
        suivante(); break;
    case 40: /* entrer chez Mamie Rose par la porte, puis ressortir */
        if (AT.t < dt * 1.5f) for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, "maison-rose")) { M.x = C.pass[i].porteX; M.z = C.pass[i].porteZ - .05f; }      /* sous la porte (devant, on n'entre plus : porteMaj) */
        if (fabsf(AT.t - 0.3f) < dt * 0.5f) {
            verifier(!strcmp(C.id, "maison-rose") && C.interieur, "la porte de la maison mène à l'intérieur");
            M.x = 3.5f; M.z = 4.5f; M.caseX = 3; M.caseZ = 4;
        }
        if (fabsf(AT.t - 0.4f) < dt * 0.5f) M.z = 5.5f;        /* et on ressort */
        if (AT.t > 0.7f) { verifier(!strcmp(C.id, "bourg-trefle") && (int)M.x == 32 && (int)M.z == 10, "on ressort devant la maison"); suivante(); }
        break;
    case 41: { /* le combat complet : les effets des attaques, les états, la priorité */
        int ok = 1, prio = 0;
        for (int i = 0; i < NATT; i++) { ok &= effetIdx(effetPour(&ATT[i])) >= 0; prio |= ATT[i].prio > 0; }
        verifier(NATT >= 150 && ok, "les 150 attaques d'Animone ont chacune un des 21 effets");
        verifier(prio, "des attaques rapides (priorité)");
        mondeEntrer("desert-dore", 20.5f, 17.5f); placerLibre();
        combatDemarrer(0, 8); B.etat = B_MENU; B.nev = B.iev = 0; B.intro = 5;
        Mon *s = &B.sauvage; int pv = s->pv;
        verifier(poserEtat(1, ET_POISON) && !poserEtat(1, ET_SOMMEIL), "un état à la fois");
        finDeTour(1); verifier(s->pv == pv - (s->pvmax / 16 > 0 ? s->pvmax / 16 : 1), "le poison fait perdre 1/16 des PV à la fin du tour");
        s->etat = ET_SOMMEIL; s->etatT = 3; B.nev = 0;
        verifier(!peutAgir(1) && s->etat == ET_SOMMEIL, "un Animone endormi ne peut pas attaquer");
        s->etat = ET_POISON; s->pv = pv; B.nev = B.iev = 0;
        /* une attaque de feu, pour la photo : l'effet « flammes » en plein vol */
        int fl = -1; for (int i = 0; i < NATT; i++) if (!strcmp(effetPour(&ATT[i]), "flammes") && ATT[i].puissance > 0) { fl = i; break; }
        if (fl >= 0) { snprintf(B.attFx, sizeof B.attFx, "flammes"); B.attAtt = -1; B.attGeste = -1; B.attD = 0.9f; B.attCote = 0; B.attType = typeIdx(ATT[fl].type); B.attPuis = 40; B.attT = 0.9f; B.coupJoue = 0; }
        B.nums[0].val = -12; B.nums[0].cote = 1; B.nums[0].t = 0.001f;
        verifier(!strcmp(C.ambNom, "desert"), "le combat dans le désert");
        suivante(); break; }
    case 42:
        if (fabsf(AT.t - 0.45f) < dt * 0.5f) { B.attT = 0.9f * (1 - 0.42f); capture("23-combat-desert"); }
        if (AT.t > 0.7f) { B.issue = 3; combatFinir(); verifier(ETAT == E_MONDE, "retour sur la carte"); AT.planche = 2; M.banniere = 0; suivante(); }
        break;
    case 43: /* la planche des 21 effets */
        if (AT.t > 0.3f && AT.t < 0.3f + dt * 1.5f) capture("22-effets");
        if (AT.t > 0.5f) { AT.planche = 3; suivante(); }
        break;
    case 44: /* les 461 Animones : une planche de 32 modèles générés */
        if (AT.t > 0.3f && AT.t < 0.3f + dt * 1.5f) capture("24-animones-generes");
        if (AT.t > 0.5f) { AT.planche = 0; AT.combats = 0; suivante(); }
        break;
    case 45: /* les modèles sont lus à la demande et oubliés quand ils ne servent plus */
        espece(100 + AT.combats++);                    /* un nouvel Animone à chaque image (comme des rencontres) */
        if (AT.combats >= 60) {
            SDL_Log("[test] %d modèles en mémoire après en avoir vu 60 de plus", ESP_LUS);
            verifier(ESP_LUS <= ESP_GARDES + 1, "au plus 24 modèles d'Animones en mémoire à la fois");
            verifier(espece(100 + 59)->modele.mesh.n > 0 && espece(0)->modele.mesh.n > 0, "un Animone oublié se relit quand il revient");
            suivante();
        }
        break;
    case 46: { /* lot 2 : un dresseur de la Route 1 voit le joueur, vient lui parler, et le combat commence */
        VUE_DRESSEURS = 1; soignerEquipe();
        for (int i = 0; i < P.n; i++) if (P.equipe[i].niv < 40) { P.equipe[i] = nouveauMon(P.equipe[i].esp, 40); }
        mondeEntrer("route-1", 1.5f, 1.5f); Habitant *h = atHabitant("Jules");
        verifier(h && h->sorte == HB_DRESSEUR && h->vue == 5 && h->rx == -1, "Jules, dresseur de la Route 1, regarde vers l'ouest (vue 5)");
        if (!h) { suivante(); break; }
        int x = (int)h->x0 - 3, z = (int)h->z0;
        verifier(!C.bloque[z][x], "une case libre devant Jules");
        M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z; M.camAngle = -PI / 2 + .5f;
        ATH.argent = P.argent; ATH.vuCombat = 0; ATH.phase = 0; suivante(); break; }
    case 47:
        if (AT.t > 0.45f && AT.t - dt <= 0.45f) { verifier(H.approche >= 0, "le dresseur a vu le joueur (« ! »)"); capture("25-dresseur-vu"); }
        if (AT.t < 0.5f || atJouer(dt)) { if (AT.t > 30) { SDL_Log("[test] Jules : %.2f %.2f joueur %.2f %.2f t %.2f ; ETAT %d, approche %d, lignes %d, noeud %d, B.etat %d", C.pnj[0].x, C.pnj[0].z, M.x, M.z, H.approcheT, ETAT, H.approche, M.nlignes, H.noeud != NULL, B.etat); verifier(0, "le combat contre Jules se termine"); suivante(); } break; }
        { Habitant *h = atHabitant("Jules"); char k[80]; if (h) cleDresseur(h, k, sizeof k);
          verifier(h && aDrap(k), "Jules est battu (drapeau « dresseur:route-1:<id> »)");
          verifier(P.argent == ATH.argent + 300, "Jules donne ses 300 pièces");
          verifier(ATH.vuCombat, "un vrai combat de dresseur"); }
        VUE_DRESSEURS = 0; ATH.i = 0; ATH.phase = 0; suivante(); break;
    case 48: { /* les 5 arènes de la Vallée : chaque champion donne son badge ; la Porte de la Ligue s'ouvre avec les cinq */
        if (ATH.phase == 0) {
            if (ATH.i == 0) {
                mondeEntrer("lac-miroir", 1.5f, 1.5f); Habitant *p = atHabitant("Porte de la Ligue 2");
                verifier(p && p->sorte == HB_BARRIERE && !p->cache && C.bloque[(int)p->z][(int)p->x], "la Porte de la Ligue est fermée sans les badges");
            }
            if (ATH.i == 5) { mondeEntrer("lac-miroir", 1.5f, 1.5f); Habitant *p = atHabitant("Porte de la Ligue 2");
                verifier(aDrap("badges-r1-5") && nbBadges() == 5, "les 5 badges de la Vallée");
                verifier(p && p->cache, "la Porte de la Ligue s'ouvre avec les 5 badges"); ATH.i = 0; suivante(); break; }
            soignerEquipe();
            int ok = atParlerA(ARENES[ATH.i].carte, ARENES[ATH.i].nom);
            verifier(ok, ARENES[ATH.i].nom);
            ATH.phase = 1; AT.t = 0; break;
        }
        if (ATH.i == 0 && AT.t > 1.0f && AT.t - dt <= 1.0f) capture("27-arene");
        if (AT.t < 0.3f || atJouer(dt)) { if (AT.t > 40) { verifier(0, "le combat d'arène se termine"); ATH.phase = 0; ATH.i++; } break; }
        { char b[120]; snprintf(b, sizeof b, "%s donne le %s", ARENES[ATH.i].nom, ARENES[ATH.i].badge); verifier(aDrap(ARENES[ATH.i].badge), b); }
        ATH.phase = 0; ATH.i++; break; }
    case 49: /* l'histoire du Baron Ronchon, de bout en bout (les mêmes répliques qu'Animone 2D) */
        if (ATH.phase == 0) {
            if (ATH.i == (int)(sizeof HISTOIRE_RONCHON / sizeof HISTOIRE_RONCHON[0])) {
                int q = queteIdx("nuages-ronchon");
                verifier(q >= 0 && queteEtat(q) == 3, "la quête « Les nuages du Baron Ronchon » est finie");
                verifier(aDrap("reine-merci"), "la Reine Céleste remercie le joueur");
                ATH.i = 0; suivante(); break;
            }
            if (ATH.i == 1) { mondeEntrer("cote-du-phare", 1.5f, 1.5f); Habitant *g = atHabitant("Ronchon Grisou"); verifier(g && !g->cache, "le voleur du cristal apparaît une fois l'histoire commencée"); }
            soignerEquipe();
            int ok = atParlerA(HISTOIRE_RONCHON[ATH.i].carte, HISTOIRE_RONCHON[ATH.i].nom);
            char b[120]; snprintf(b, sizeof b, "parler à %s (%s)", HISTOIRE_RONCHON[ATH.i].nom, HISTOIRE_RONCHON[ATH.i].carte); verifier(ok, b);
            ATH.phase = 1; AT.t = 0; break;
        }
        { static int vu; if (ATH.i == 0 && H.noeud && H.nrep && !M.nlignes && !vu) { vu = 1; capture("28-question"); } }
        if (ATH.phase == 2) { if (AT.t > 1.2f) { capture("29-baron"); ATH.phase = 0; ATH.i++; } break; }
        if (AT.t < 0.3f || atJouer(dt)) { if (AT.t > 40) { verifier(0, "l'étape de l'histoire se termine"); ATH.phase = 0; ATH.i++; } break; }
        { char b[120]; snprintf(b, sizeof b, "histoire : %s", HISTOIRE_RONCHON[ATH.i].drap); verifier(aDrap(HISTOIRE_RONCHON[ATH.i].drap), b); }
        if (ATH.i == 5 && ATH.phase == 1) { ATH.phase = 2; AT.t = 0; break; }
        ATH.phase = 0; ATH.i++; break;
    case 50: /* un gardien de la Vallée : Sylvaroi, au Bois Luciole */
        if (ATH.phase == 0) {
            ATH.argent = P.argent; soignerEquipe();
            verifier(atParlerA("bois-luciole", "Sylvaroi") || atParlerA("bois-luciole", "sylvaroi"), "le gardien Sylvaroi est là");
            capture("30-gardien"); ATH.phase = 1; AT.t = 0; break;
        }
        if (AT.t < 0.3f || atJouer(dt)) { if (AT.t > 30) { verifier(0, "le combat du gardien se termine"); suivante(); } break; }
        verifier(aDrap("gardien-bois") && P.argent == ATH.argent + 500, "le gardien vaincu : drapeau et 500 pièces");
        { Habitant *g = atHabitant("Sylvaroi"); if (!g) g = atHabitant("sylvaroi"); verifier(g && g->cache, "le gardien vaincu ne revient pas"); }
        ATH.phase = 0; suivante(); break;
    case 51: { /* un levier ouvre une barrière (Grotte des Cristaux) */
        if (ATH.phase == 0) {
            mondeEntrer("grotte-cristaux", 1.5f, 1.5f);
            Habitant *b = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_BARRIERE) b = &C.pnj[i];
            verifier(b && !b->cache, "la barrière de cristal est fermée");
            verifier(atParlerA("grotte-cristaux", "interrupteur"), "le levier");
            ATH.phase = 1; AT.t = 0; break;
        }
        if (AT.t < 0.3f || atJouer(dt)) break;
        Habitant *b = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_BARRIERE) b = &C.pnj[i];
        verifier(aDrap("grotte-levier") && b && b->cache && !C.bloque[(int)b->z][(int)b->x], "le levier ouvre la barrière");
        if (queteIdx("rival-kai") >= 0) poserDrap("quete:rival-kai");
        carnetOuvrir(); ATH.phase = 0; suivante(); break; }
    case 52:
        if (AT.t > 0.4f && AT.t - dt <= 0.4f) { capture("31-carnet"); verifier(H.carnet, "le carnet s'ouvre"); }
        if (AT.t > 0.6f) { H.carnet = 0; P.x = M.x; P.z = M.z; verifier(sauvegarder(), "sauvegarde avec les drapeaux"); suivante(); }
        break;
    case 53: { /* les drapeaux, les pièces et le sac sont gardés dans la sauvegarde */
        Partie avant = P; memset(&P, 0, sizeof P);
        verifier(charger() && P.ndrap == avant.ndrap && P.argent == avant.argent && aDrap("badge-flocon") && P.nsac == avant.nsac, "la sauvegarde garde drapeaux, pièces et sac");
        P = avant; suivante(); break; }
    case 54: { /* les menus : le sac (utiliser une baie), l'Animodex, la fiche, les options, le voyage rapide */
        if (ATH.phase == 0) {
            mondeEntrer("bourg-trefle", 1.5f, 1.5f); placerLibre(); M.nlignes = 0;
            sacAjouter("baie-douce", 3); P.equipe[0].pv = 1; ATH.argent = P.equipe[0].pv;
            menuOuvrir(); pageOuvrir(PG_SAC);
            for (int i = 0; i < sacLignes(); i++) if (!strcmp(sacId(i), "baie-douce")) MN.sel = i;
            ATH.phase = 1; AT.t = 0; break;
        }
        if (ATH.phase == 1 && AT.t > 0.3f) { capture("32-sac"); IN.rb = 1; ATH.phase = 12; AT.t = 0; break; }      /* R : la poche suivante (Soins) */
        if (ATH.phase == 12 && AT.t > 0.3f) {
            int l[MAX_SAC + 1], n = sacListe(l), ok = n > 0; for (int i = 0; i < n; i++) ok &= sacCatDe(l[i]) == 1;
            verifier(sacCat == 1 && ok && sacCatDe(MN.sel) == 1, "le sac : la poche Soins ne montre que les soins (comme Animone 2D)");
            capture("32b-sac-soins");
            for (int i = 0; i < n; i++) if (!strcmp(sacId(l[i]), "baie-douce")) MN.sel = l[i];
            ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > 0.1f) { IN.a = 1; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > 0.2f) { verifier(MN.cible >= 0, "choisir l'Animone à soigner"); MN.sel = 0; IN.a = 1; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > 0.2f) {
            verifier(P.equipe[0].pv == 31 || P.equipe[0].pv == P.equipe[0].pvmax, "une Baie Douce rend 30 PV");
            verifier(sacCompte("baie-douce") >= 2, "la baie est retirée du sac");
            pageOuvrir(PG_DEX); for (int i = 0; i < NESP; i++) if (P.attrapes[i] && i > 8) { MN.sel = i; break; }
            ATH.phase = 4; AT.t = 0; break;
        }
        if (ATH.phase == 4 && AT.t > 0.4f) { capture("33-animodex"); verifier(MN.page == PG_DEX, "l'Animodex"); ATH.phase = 41; AT.t = 0; break; }
        if (ATH.phase == 41 && AT.t > 0.1f) { pageOuvrir(PG_EQUIPE); MN.sel = 0; IN.a = 1; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > 0.4f) { verifier(MN.page == PG_FICHE, "la fiche d'un Animone"); capture("34-fiche"); ATH.phase = 51; AT.t = 0; break; }
        if (ATH.phase == 51 && AT.t > 0.1f) { pageOuvrir(PG_OPTIONS); MN.sel = 2; IN.a = 1; ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6 && AT.t > 0.3f) { capture("35-options"); ATH.phase = 61; AT.t = 0; break; }
        if (ATH.phase == 61 && AT.t > 0.1f) {
            char *t = lireDonnee("options.json");
            verifier(!OPT.rencontres && t && strstr(t, "\"rencontres\":\t0"), "option : plus de rencontres (gardée dans options.json)");
            free(t); OPT.rencontres = 1; optionsSauver();
            MN.sel = OPT_VOYAGE; IN.a = 1; ATH.phase = 7; AT.t = 0; break;
        }
        if (ATH.phase == 7 && AT.t > 0.3f) {
            verifier(MN.page == PG_VOYAGE && nbVoyages() >= 60, "le voyage rapide liste les cartes"); capture("38-voyage");
            for (int i = 0; i < nbVoyages(); i++) if (!strcmp(jstr(cJSON_GetArrayItem(MN.cartes, i), "id", ""), "port-bleu")) MN.sel = i;
            IN.a = 1; ATH.phase = 8; AT.t = 0; break;
        }
        if (ATH.phase == 8 && AT.t > 0.5f) {
            verifier(!strcmp(C.id, "port-bleu") && !MN.page && !C.bloque[M.caseZ][M.caseX], "voyage rapide jusqu'à Port-Bleu");
            ATH.phase = 0; suivante();
        }
        break; }
    case 55: /* une boutique : le Marchand Pistache */
        if (ATH.phase == 0) { ATH.argent = P.argent; ATH.i = P.bulles; verifier(atParlerA("boutique", "Marchand Pistache"), "le Marchand Pistache"); ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1) {
            if (MN.page == PG_BOUTIQUE) { ATH.phase = 2; AT.t = 0; break; }
            if (M.nlignes && fmodf(AT.t, 0.2f) < dt) IN.a = 1;
            if (AT.t > 8) { verifier(0, "la boutique s'ouvre"); ATH.phase = 0; suivante(); }
            break;
        }
        if (ATH.phase == 2 && AT.t > 0.3f) { capture("36-boutique"); MN.sel = 0; IN.a = 1; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > 0.2f) {
            verifier(P.bulles == ATH.i + 1 && P.argent == ATH.argent - 120, "acheter une Bulle (120 pièces)");
            IN.b = 1; ATH.phase = 0; suivante();
        }
        break;
    case 56: /* un coffre, un objet par terre, un arbuste à baies */
        if (ATH.phase == 0) { M.nlignes = 0; ATH.i = sacCompte("super-bulle"); ATH.argent = P.argent; verifier(atParlerA("bourg-trefle", "coffre"), "le coffre de Bourg-Trèfle"); ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1) { if (AT.t < 0.3f || atJouer(dt)) break;
            verifier(sacCompte("super-bulle") == ATH.i + 3 && P.argent == ATH.argent + 300, "le coffre donne 3 Super Bulles et 300 pièces");
            capture("37-coffre"); ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11) { if (AT.t < 0.9f) break;
            { Habitant *h = atHabitant("coffre"); verifier(h && h->cache && H.coffre < 0, "le coffre ouvert disparaît (demande de steve)"); }
            ATH.i = sacCompte("baie-douce"); verifier(atParlerA("plage-coquillages", "arbuste"), "un arbuste de la Plage"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) { if (AT.t < 0.3f || atJouer(dt)) break;
            verifier(sacCompte("baie-douce") == ATH.i + 2, "l'arbuste donne 2 Baies Douces");
            atParlerA("plage-coquillages", "arbuste"); ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3) { if (AT.t < 0.3f || atJouer(dt)) break;
            verifier(sacCompte("baie-douce") == ATH.i + 2, "pas deux fois le même jour");
            mondeEntrer("route-1", 1.5f, 1.5f); poserDrap("degage:route-1:10"); histoireCarte();      /* les ronces devant l'objet : l'étape 59 les essaie */
            ATH.i = P.bulles; verifier(atParlerA("route-1", "objet"), "un objet par terre sur la Route 1"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { if (AT.t < 0.3f || atJouer(dt)) break;
            Habitant *o = atHabitant("objet");
            verifier(P.bulles == ATH.i + 3 && o && o->cache, "ramasser 3 Bulles (l'objet disparaît)");
            ATH.phase = 0; suivante(); }
        break;
    case 57: { /* le combat complet : talents, objets tenus, météo, difficulté, 5e attaque, brillants, évolutions, amitié */
        static int es; static float t0;
        if (ATH.phase == 0) {
            mondeEntrer("route-1", 3.5f, 3.5f); M.nlignes = 0;
            verifier(ESP[espIdx("trefflin")].talent == T_REGEN && ESP[espIdx("goutelette")].evoAmi && !strcmp(ESP[espIdx("lucioly")].evoObjet, "pierre-soleil"),
                     "les talents et les évolutions viennent des fiches d'Animone 2D");
            /* la difficulté */
            combatCharger(); diffRegler(DIFF_DEFI); int d = diffNiveau(10); diffRegler(DIFF_FACILE); int f = diffNiveau(10); diffRegler(DIFF_NORMAL);
            verifier(d == 13 && f == 8 && diffNiveau(10) == 10, "la difficulté change le niveau des adversaires (Défi +3, Facile -2)");
            /* un Intimidant sauvage : l'attaque du joueur baisse (appliquée à l'affichage) */
            combatDemarrer(espIdx("gremlou"), 5); int intim = 0; for (int i = 0; i < B.nev; i++) if (B.ev[i].type == EV_INTIM && B.ev[i].cote == 0) intim = 1;
            verifier(intim, "un Animone Intimidant fait baisser l'attaque d'en face");
            /* la météo : la pluie renforce les attaques Onde */
            snprintf(C.meteo, sizeof C.meteo, "pluie"); B.met = meteoCombat();
            verifier(B.met && fabsf(meteoMult("onde") - 1.3f) < .01f && fabsf(meteoMult("flamme") - .7f) < .01f, "la pluie : Onde x1,3, Flamme x0,7");
            /* Absorbe-onde */
            B.sauvage = nouveauMon(espIdx("calmarin"), 10); int pv = B.sauvage.pv - 5; B.sauvage.pv = pv; B.nev = B.iev = 0;
            attaquer(0, attIdx("pistolet-a-bulles"));
            verifier(B.sauvage.pv > pv, "Absorbe-onde : une attaque Onde le soigne");
            /* les objets tenus : Miettes (un peu de PV chaque tour), Baie de Secours (une fois) */
            Mon *m = &P.equipe[B.moi]; snprintf(m->tenu, sizeof m->tenu, "miettes"); m->pv = m->pvmax / 3; pv = m->pv; B.nev = 0; finDeTour(0);
            verifier(m->pv > pv && !strcmp(m->tenu, "miettes"), "Miettes de Goûter : des PV à chaque tour");
            snprintf(m->tenu, sizeof m->tenu, "baie-secours"); m->pv = m->pvmax / 3; pv = m->pv; finDeTour(0);
            verifier(m->pv > pv && !m->tenu[0], "Baie de Secours : mangée à moitié des PV");
            m->pv = m->pvmax; C.meteo[0] = 0;
            /* la 5e attaque : laquelle oublier */
            es = espIdx("trefflin"); Espece *e = &ESP[es]; int nivApp = 0;
            for (int i = 0; i < e->natt; i++) if (e->att[i].niveau > 5) { nivApp = e->att[i].niveau; ATH.i = e->att[i].att; break; }
            Mon t = nouveauMon(es, nivApp - 1); t.natt = 4; for (int k = 0; k < 4; k++) t.att[k] = k == 0 ? attIdx("charge") >= 0 ? attIdx("charge") : 0 : k;
            P.equipe[B.moi] = t; B.nev = B.iev = 0; monterNiveau(B.moi, 1); B.etat = B_SUITE; B.issue = 0;
            ATH.phase = 1; AT.t = 0; break;
        }
        if (ATH.phase == 1) {
            if (B.etat == B_OUBLIER) { if (AT.t < .2f) break; capture("39-oublier-attaque"); ATH.phase = 2; AT.t = 0; break; }
            if (B.etat == B_SUITE && fmodf(AT.t, .2f) < dt) IN.a = 1;
            if (AT.t > 10) { verifier(0, "choisir l'attaque à oublier"); ATH.phase = 3; }
            break;
        }
        if (ATH.phase == 2 && AT.t > .1f) { B.sel = 1; IN.a = 1; ATH.phase = 21; AT.t = 0; break; }
        if (ATH.phase == 21 && AT.t > .1f) {
            verifier(P.equipe[B.moi].att[1] == ATH.i, "la nouvelle attaque prend la place de celle qu'on oublie");
            ATH.phase = 3; AT.t = 0; break;
        }
        if (ATH.phase == 3) {         /* un brillant, et les attaques : x2 et priorité */
            combatDemarrer(espIdx("galetou"), 6); B.sauvage.brillant = 1; B.nev = B.iev = 0; B.etat = B_ATTAQUES; B.sel = 0; B.intro = 5;
            Mon *m = &P.equipe[B.moi]; m->natt = 0; m->att[m->natt++] = attIdx("pistolet-a-bulles"); m->att[m->natt++] = attIdx("vaguelette");
            verifier(attMultContre(attIdx("pistolet-a-bulles")) > 1.9f, "x2 : une attaque Onde contre un Caillou");
            ATH.phase = 31; AT.t = 0; break;
        }
        if (ATH.phase == 31 && AT.t > .6f) { capture("40-brillant-x2"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .1f) {   /* une évolution au niveau voulu, après un combat gagné */
            P.equipe[0] = nouveauMon(espIdx("braisou"), 16); B.moi = 0; B.issue = 1; B.apres = NULL; t0 = 0;
            combatFinir(); verifier(ETAT == E_EVOLUTION, "après le combat : l'évolution commence");
            ATH.phase = 41; AT.t = 0; break;
        }
        if (ATH.phase == 41) {
            if (AT.t > 2.6f && !t0) { t0 = 1; capture("41-evolution"); }
            if (ETAT == E_MONDE) { verifier(P.equipe[0].esp == espIdx("pyrenard") && !strcmp(P.equipe[0].surnom, "Pyrenard"), "Braisou évolue en Pyrenard au niveau 16");
                ATH.phase = 5; AT.t = 0; }
            else if (AT.t > 12) { verifier(0, "l'évolution se finit"); ATH.phase = 5; }
            break;
        }
        if (ATH.phase == 5 && AT.t > .3f) {   /* le sac : donner un objet à tenir, une friandise, la Pierre Soleil */
            Mon *m = &P.equipe[0]; m->tenu[0] = 0;
            sacAjouter("plume-vive", 1); menuOuvrir(); pageOuvrir(PG_SAC); sacUtiliser("plume-vive", m);
            verifier(!strcmp(m->tenu, "plume-vive") && !sacCompte("plume-vive"), "donner un objet à tenir (Plume Vive)");
            int a0 = m->ami; sacAjouter("biscuit-calin", 1); sacUtiliser("biscuit-calin", m);
            verifier(m->ami == a0 + 25, "un Biscuit Câlin : l'amitié monte");
            if (P.n < 6) P.equipe[P.n++] = nouveauMon(espIdx("lucioly"), 8);
            sacAjouter("pierre-soleil", 1); sacUtiliser("pierre-soleil", &P.equipe[P.n - 1]);
            verifier(ETAT == E_EVOLUTION, "la Pierre Soleil fait évoluer Lucioly");
            ATH.phase = 51; AT.t = 0; break;
        }
        if (ATH.phase == 51) {
            if (ETAT == E_MONDE) { verifier(P.equipe[P.n - 1].esp == espIdx("solflamme"), "Lucioly devient Solflamme"); ATH.phase = 6; AT.t = 0; }
            else if (AT.t > 12) { verifier(0, "l'évolution par objet se finit"); ATH.phase = 6; }
            break;
        }
        if (ATH.phase == 6 && AT.t > .3f) {   /* la fiche : talent, objet tenu, amitié */
            P.equipe[0].ami = 160; MN.fiche = 0; MN.page = PG_FICHE; ATH.phase = 61; AT.t = 0; break;
        }
        if (ATH.phase == 61 && AT.t > .4f) { capture("42-fiche-talent"); ATH.phase = 62; AT.t = 0; break; }
        if (ATH.phase == 62 && AT.t > .1f) { IN.y = 1; ATH.phase = 63; AT.t = 0; break; }
        if (ATH.phase == 63 && AT.t > .1f) {
            verifier(!P.equipe[0].tenu[0] && sacCompte("plume-vive") == 1, "reprendre l'objet tenu (Y)");
            MN.page = PG_AUCUNE; sauvegarder(); Mon avant = P.equipe[0]; charger();
            verifier(P.equipe[0].ami == avant.ami && P.equipe[0].natt == avant.natt && P.equipe[0].att[0] == avant.att[0], "l'amitié et les attaques choisies sont gardées");
            ATH.phase = 0; suivante();
        }
        break; }
    case 58: { /* le jour et la nuit, la météo, les rencontres selon le moment (comme Animone 2D) */
        if (ATH.phase == 0) {
            OPT.rencontres = 0; heureForcee = 14; mondeEntrer("route-1", 1.5f, 1.5f);
            int rx = -1, rz = -1; for (int z = 0; z < C.H && rx < 0; z++) for (int x = 0; x < C.L; x++) if (C.herbe[z][x] == 2) { rx = x; rz = z; break; }
            verifier(rx >= 0, "des hautes herbes rares sur la Route 1");
            if (rx >= 0) { M.x = rx + .5f; M.z = rz + 1.5f; M.y = hauteurSol(M.x, M.z); M.caseX = rx; M.caseZ = rz + 1; M.angle = PI; M.camAngle = .6f; }
            int rare = -1, pluie = -1, nuit = -1;
            for (int i = 0; i < C.nrenc; i++) { if (C.renc[i].moment == RM_RARE) rare = i; if (C.renc[i].moment == RM_PLUIE) pluie = i; if (C.renc[i].moment == RM_NUIT) nuit = i; }
            verifier(rare >= 0 && !rencOk(rare, 0) && rencOk(rare, 1), "un Animone des herbes rares (seulement là)");
            verifier(pluie >= 0 && !rencOk(pluie, 0), "un Animone de pluie (pas par beau temps)");
            snprintf(meteoForcee, sizeof meteoForcee, "pluie"); meteoMaj();
            verifier(pluie >= 0 && rencOk(pluie, 0), "il sort quand il pleut");
            snprintf(meteoForcee, sizeof meteoForcee, "beau"); meteoMaj();
            heureForcee = 23; verifier(estNuit() && nuitFacteur() > .99f && (nuit < 0 || rencOk(nuit, 0)), "à 23 h il fait nuit");
            heureForcee = 14; verifier(!estNuit() && nuitFacteur() == 0 && (nuit < 0 || !rencOk(nuit, 0)), "à 14 h il fait jour");
            ATH.phase = 1; AT.t = 0; break;
        }
        /* une capture part à la fin de l'image : on change l'heure ou la carte à la phase suivante */
        if (ATH.phase == 1 && AT.t > .4f) { capture("43-jour"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) { heureForcee = 20.2f; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .3f) { capture("44-crepuscule"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { heureForcee = 23; M.camAngle = .6f + PI; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .3f) {
            verifier(C.amb.nuit > .99f && C.amb.ciel.z < C.ambBase.ciel.z, "la nuit, le ciel s'assombrit");
            capture("45-nuit"); ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6) { heureForcee = 14; M.camAngle = .6f; snprintf(meteoForcee, sizeof meteoForcee, "pluie"); ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > 1.2f) { verifier(!strcmp(C.meteo, "pluie"), "la pluie sur la Route 1"); capture("46-pluie"); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8) { snprintf(meteoForcee, sizeof meteoForcee, "neige"); mondeEntrer("col-des-neiges", 1.5f, 1.5f); ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9 && AT.t > .6f) { verifier(!strcmp(C.meteo, "neige"), "la neige au Col des Neiges"); capture("47-neige"); ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10) { snprintf(meteoForcee, sizeof meteoForcee, "petales"); mondeEntrer("village-sakura", 1.5f, 1.5f); ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > .6f) {
            capture("48-petales"); ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12) {
            snprintf(meteoForcee, sizeof meteoForcee, "beau"); meteoMaj();
            mondeEntrer("route-1", 1.5f, 1.5f);
            verifier(lancerRencontre(1) && ETAT == E_COMBAT, "une rencontre dans les herbes rares");
            ETAT = E_MONDE; M.versCombat = 0;
            OPT.rencontres = 1; ATH.phase = 0; suivante();
        }
        break; }
    case 59: { /* les obstacles, le rocher et la dalle, la source, les messages, une scène, les lumières (comme Animone 2D) */
        Habitant *h;
        if (ATH.phase == 0) {
            mondeEntrer("bourg-trefle", 1.5f, 1.5f); mondeEntrer("route-1", 1.5f, 1.5f);
            oterDrap("degage:route-1:10"); histoireCarte();
            h = atHabitant("obstacle"); verifier(h && !h->cache && C.bloque[14][14], "les ronces bouchent le recoin de la Route 1");
            int f = -1; for (int i = 0; i < NESP && f < 0; i++) if (ESP[i].ntypes && !strcmp(ESP[i].types[0], "feuille")) f = i;
            ATH.i = P.n; for (int i = 0; i < P.n; i++) for (int t = 0; t < ESP[P.equipe[i].esp].ntypes; t++) if (!strcmp(ESP[P.equipe[i].esp].types[t], "feuille")) ATH.i = -1;
            if (ATH.i >= 0 && f >= 0) { if (P.n >= 6) P.n = 5; ATH.i = P.n; P.equipe[P.n++] = nouveauMon(f, 10); }      /* un Animone Feuille dans l'équipe */
            verifier(atParlerA("route-1", "obstacle"), "parler aux ronces"); M.camAngle = atan2f(M.x - 14.5f, M.z - 14.5f) + .5f;
            ATH.phase = 1; AT.t = 0; break;
        }
        if (ATH.phase == 1) { if (AT.t < .3f) break; if (M.nlignes) { if (M.ligne == 0 && AT.t < .5f) break; IN.a = 1; break; }
            if (AT.t < .6f) break; capture("49-ronces"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > 1.2f) {
            h = atHabitant("obstacle"); verifier(h && h->cache && !C.bloque[14][14] && aDrap("degage:route-1:10"), "un Animone Feuille démêle les ronces");
            if (ATH.i >= 0 && ATH.i < P.n) P.n = ATH.i;           /* on rend l'Animone prêté */
            mondeEntrer("bourg-trefle", 41.5f, 31.5f); M.angle = 0; M.camAngle = atan2f(M.x - 41.5f, M.z - 33.5f) + .4f;
            h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_OBSTACLE && !strcmp(OBST[C.pnj[i].obst].id, "feu")) h = &C.pnj[i];
            verifier(h && !h->cache, "un feu de broussailles à Bourg-Trèfle");
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .5f) { capture("50-feu-grognon"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) {       /* le rocher de la Plage : on le pousse deux fois, il tombe sur la dalle */
            mondeEntrer("plage-coquillages", 1.5f, 1.5f); oterDrap("plage-dalle");
            for (int d = P.ndrap - 1; d >= 0; d--) if (!strncmp(P.drap[d], "rocher:plage-coquillages:", 25)) oterDrap(P.drap[d]);
            mondeEntrer("bourg-trefle", 1.5f, 1.5f); mondeEntrer("plage-coquillages", 13.5f, 2.5f); M.angle = PI / 2; M.camAngle = .5f;
            h = atHabitant("rocher"); verifier(h && (int)h->x == 14 && C.bloque[2][14], "un rocher à pousser sur la Plage");
            ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5) {
            h = atHabitant("rocher");
            if (h && (int)h->tx < 16) { IN.mx = cosf(M.camAngle); IN.my = sinf(M.camAngle); }     /* marcher vers x+, quel que soit l'angle de la caméra */
            else if (AT.t < 3.5f && h && !h->va) AT.t = 3.5f;
            if (AT.t > 3.5f) {
                verifier(h && (int)h->tx == 16 && aDrap("plage-dalle"), "le rocher poussé sur la dalle pose son drapeau");
                ATH.phase = 6; AT.t = 0; }
            break; }
        if (ATH.phase == 6 && AT.t > .3f) { capture("51-rocher-dalle"); ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7) {
            sauvegarder(); mondeEntrer("bourg-trefle", 1.5f, 1.5f); mondeEntrer("plage-coquillages", 12.5f, 4.5f);
            h = atHabitant("rocher"); verifier(h && (int)h->x == 16 && C.bloque[2][16] && !C.bloque[2][14], "le rocher garde sa place");
            P.equipe[0].pv = 1; verifier(atParlerA("bois-luciole", "source"), "la source du Bois Luciole"); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8) { if (AT.t < .3f || atJouer(dt)) break;
            verifier(P.equipe[0].pv == P.equipe[0].pvmax, "la source soigne l'équipe"); capture("52-source");
            ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9) {        /* un message (une fois) dans la Grotte aux Cristaux, et ses lumières */
            mondeEntrer("grotte-cristaux", 3.5f, 7.5f); oterDrap("vu:grotte-cristaux:6");
            for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_MESSAGE) { char k[80]; snprintf(k, sizeof k, "vu:grotte-cristaux:%d", C.pnj[i].id); oterDrap(k); }
            histoireCarte(); M.nlignes = 0; histoireCase(3, 8);
            verifier(M.nlignes >= 2 && strstr(M.lignes[0], "Brrr"), "un message quand on marche dessus");
            M.nlignes = 0; histoireCase(3, 8); verifier(M.nlignes == 0, "le message ne se lit qu'une fois");
            int lu = 0; for (int i = 0; i < C.npnj; i++) lu += C.pnj[i].sorte == HB_LUMIERE; verifier(lu == 2, "deux lumières dans la grotte");
            M.x = 6.5f; M.z = 6.5f; M.y = hauteurSol(M.x, M.z); M.camAngle = atan2f(M.x - 4.5f, M.z - 4.5f); ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && AT.t > .5f) { capture("53-grotte-lumieres"); ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11) {       /* la scène du laboratoire : Basile voit le joueur, vient, parle, puis retourne à sa place */
            mondeEntrer("bourg-trefle", 1.5f, 1.5f); oterDrap("vu:laboratoire:5");
            mondeEntrer("laboratoire", 1.5f, 6.5f); M.camAngle = .3f; ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12) {
            if (AT.t > .2f && AT.t < .3f) verifier(SC.on, "la scène du laboratoire commence toute seule");
            if (SC.on && M.nlignes && fmodf(AT.t, .25f) < dt) { if (!ATH.vuCombat) { capture("54-scene"); ATH.vuCombat = 1; } else IN.a = 1; }
            if (!SC.on && AT.t > .5f) { h = atHabitant("Assistant Basile");
                verifier(h && fabsf(h->x - 7.5f) < .05f && fabsf(h->z - 2.5f) < .05f && aDrap("vu:laboratoire:5"), "Basile est retourné à sa place");
                ATH.vuCombat = 0; ATH.phase = 0; suivante(); }
            else if (AT.t > 20) { verifier(0, "la scène du laboratoire se finit"); ATH.phase = 0; suivante(); }
            break; }
        break; }
    case 60: { /* monture, surf, pêche, grotte sombre, Répulsif, carte du monde (comme Animone 2D) */
        static Partie garde; static int lx, lz, ex, ez;
        if (ATH.phase == 0) {
            garde = P; P.n = 1; P.equipe[0].pv = P.equipe[0].pvmax;
            P.equipe[P.n++] = nouveauMon(atEspece("monture"), 30); P.equipe[P.n++] = nouveauMon(atEspece("nage"), 20);
            P.equipe[P.n++] = nouveauMon(atEspece("brise"), 20);
            mondeEntrer("bourg-trefle", 1.5f, 1.5f); mondeEntrer("route-1", 1.5f, 1.5f); voyager("route-1");
            menuOuvrir(); int l[24], n = menuListe(l), vu = 0; for (int i = 0; i < n; i++) vu |= l[i] == MN_MONTURE;
            verifier(vu, "« Monter » dans le menu (un Animone qui porte)");
            MN.sel = menuIdx(MN_MONTURE); IN.a = 1; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .2f) {
            if (MN.page) { verifier(MN.page == PG_TRANSPORT, "la page « Monture » du menu"); IN.a = 1; ATH.phase = 61; AT.t = 0; break; } }
        if (ATH.phase == 61 && AT.t > .2f) {
            verifier(M.monture && !MN.page, "monter sur son dos"); AT.x0 = M.x; AT.z0 = M.z; M.pasSansRencontre = 60; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) { IN.my = -1; if (AT.t > .8f) { float d = sqrtf((M.x - AT.x0) * (M.x - AT.x0) + (M.z - AT.z0) * (M.z - AT.z0));
            SDL_Log("[test] à dos d'Animone : %.1f m en 0,8 s", d); M.camAngle = M.angle + PI + .8f; ATH.phase = 3; AT.t = 0; } break; }
        if (ATH.phase == 3 && AT.t > .4f) { capture("55-monture"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { IN.y = 1; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .1f) {       /* le surf : au bord du lac, on marche vers l'eau */
            verifier(!M.monture, "descendre (Y)");
            mondeEntrer("lac-miroir", 1.5f, 1.5f); verifier(atBordEau(&lx, &lz, &ex, &ez), "un bord de l'eau au Lac Miroir");
            M.x = lx + .5f; M.z = lz + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = lx; M.caseZ = lz; M.angle = atan2f((float)ex, (float)ez); M.camAngle = M.angle + PI + .5f;
            ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6) {
            float rx = cosf(M.camAngle), rz = -sinf(M.camAngle), fx = -sinf(M.camAngle), fz = -cosf(M.camAngle);   /* l'entrée qui va vers (ex, ez) */
            float det = rx * (-fz) - (-fx) * rz; IN.mx = (ex * (-fz) - (-fx) * ez) / det; IN.my = (rx * ez - rz * ex) / det;
            if (AT.t > 1.0f) { verifier(M.surf && C.bloque[(int)M.z][(int)M.x] == 2, "un Animone qui nage te porte sur l'eau"); ATH.phase = 7; AT.t = 0; }
            break; }
        if (ATH.phase == 7 && AT.t > .3f) { capture("56-surf"); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8) {
            float rx = cosf(M.camAngle), rz = -sinf(M.camAngle), fx = -sinf(M.camAngle), fz = -cosf(M.camAngle);
            float det = rx * (-fz) - (-fx) * rz; IN.mx = (-ex * (-fz) - (-fx) * -ez) / det; IN.my = (rx * -ez - rz * -ex) / det;
            if (AT.t > 1.2f) { verifier(!M.surf && !C.bloque[(int)M.z][(int)M.x], "revenu sur la rive, on descend"); ATH.phase = 9; AT.t = 0; }
            break; }
        if (ATH.phase == 9) {       /* la pêche, à Bourg-Trèfle */
            mondeEntrer("bourg-trefle", 1.5f, 1.5f); verifier(atBordEau(&lx, &lz, &ex, &ez), "un bord de l'eau à Bourg-Trèfle");
            M.x = lx + .5f; M.z = lz + .5f; M.y = hauteurSol(M.x, M.z); M.angle = atan2f((float)ex, (float)ez); M.camAngle = M.angle + PI + .6f;
            verifier(pecheEssayer() && PE.etat == PE_ATTENTE, "lancer la ligne face à l'eau");
            PE.attente = .05f; ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && PE.etat == PE_TOUCHE) { IN.a = 1; ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11) {
            if (AT.t < .1f) break;
            verifier(PE.etat == PE_FERRER, "ça mord : on ferre");
            if (PE.objet) { PE.objet = 0; PE.esp = espIdx("goutelette"); PE.niv = 4; }
            ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12 && AT.t > .3f) { capture("57-peche"); ATH.i = 0; ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13) {
            if (ETAT == E_COMBAT) { verifier(B.sauvage.esp == PE.esp || PE.esp < 0, "un Animone pêché : le combat"); ETAT = E_MONDE; M.versCombat = 0; ATH.phase = 14; AT.t = 0; break; }
            if (AT.t > .15f && PE.etat == PE_FERRER) { PE.aiguille = PE.zone + PE.zoneL / 2; IN.a = 1; AT.t = 0; if (++ATH.i > 6) { verifier(0, "ferrer trois fois"); ATH.phase = 14; } }
            break; }
        if (ATH.phase == 14) {      /* une grotte sombre, sans puis avec un Animone qui éclaire */
            Mon lumiere = nouveauMon(atEspece("flamme"), 10); int n0 = P.n;
            for (int i = P.n - 1; i >= 0; i--) if (aLeType(&P.equipe[i], "flamme") || aLeType(&P.equipe[i], "etincelle")) { P.equipe[i] = P.equipe[--P.n]; }
            mondeEntrer("grotte-givre", 1.5f, 1.5f); voyager("grotte-givre"); M.camAngle = .4f; C.amb = ambianceMoment(C.ambBase);
            verifier(C.sombre && C.amb.brumeLoin < 5 && strstr(M.info, "tout noir"), "la Grotte de Givre est toute noire");
            if (P.n < 6) P.equipe[P.n++] = lumiere; C.amb = ambianceMoment(C.ambBase);
            verifier(C.amb.brumeLoin > 8 && P.n >= n0 - 1, "un Animone Flamme éclaire la grotte"); lampePoser(v3(M.x, M.y, M.z)); verifier(LAMPE_R > 15 && LAMPE_NOIR == 1, "sa lumière porte à 17 m autour du héros"); LAMPE_R = 0;
            ATH.phase = 15; AT.t = 0; break; }
        if (ATH.phase == 15 && AT.t > .4f) { capture("58-grotte-sombre"); ATH.phase = 151; AT.t = 0; break; }
        if (ATH.phase == 151) { combatDemarrer(espIdx("caillourson") >= 0 ? espIdx("caillourson") : 0, 8); ETAT = E_COMBAT; B.etat = B_MENU; B.nev = B.iev = 0; B.intro = 5; ATH.phase = 152; AT.t = 0; break; }
        if (ATH.phase == 152 && AT.t > .3f) { capture("58b-grotte-combat"); ATH.phase = 153; break; }
        if (ATH.phase == 153) { B.apres = NULL; ETAT = E_MONDE; ATH.phase = 16; AT.t = 0; break; }
        if (ATH.phase == 16) {      /* le Répulsif, depuis le sac */
            mondeEntrer("route-1", 1.5f, 1.5f); voyager("route-1"); sacAjouter("repulsif", 1); pageOuvrir(PG_SAC);
            for (int i = 0; i < sacLignes(); i++) if (!strcmp(sacId(i), "repulsif")) MN.sel = i;
            IN.a = 1; ATH.phase = 17; AT.t = 0; break; }
        if (ATH.phase == 17 && AT.t > .1f) {
            verifier(P.repousse == 100 && sacCompte("repulsif") == 0, "le Répulsif : 100 pas sans rencontre");
            MN.page = PG_AUCUNE; int t0 = C.taux; C.taux = 100; M.pasSansRencontre = 0;
            for (int z = 0; z < C.H; z++) for (int x = 0; x < C.L; x++) if (C.herbe[z][x] == 1) { M.caseX = x; M.caseZ = z; }
            OPT.rencontres = 1; essayerRencontre(); verifier(ETAT == E_MONDE && P.repousse == 99, "pas de rencontre dans les herbes");
            C.taux = t0; P.repousse = 0;
            menuOuvrir(); MN.sel = menuIdx(MN_CARTE); IN.a = 1; ATH.phase = 18; AT.t = 0; break; }
        if (ATH.phase == 18 && AT.t > .3f) {
            verifier(MN.page == PG_CARTE && CM.n >= 25 && CM.sel == cmMontree("route-1"), "la carte du monde s'ouvre sur la zone où l'on est");
            capture("59-carte-monde"); ATH.phase = 19; AT.t = 0; break; }
        if (ATH.phase == 19) {
            poserDrap("visite:port-bleu"); CM.sel = cmIdx("port-bleu");
            verifier(cmEscale(CM.sel) && cmVoleur() >= 0, "Port-Bleu est une escale, un Animone Brise vole");
            IN.a = 1; ATH.phase = 20; AT.t = 0; break; }
        if (ATH.phase == 20 && AT.t > .2f) {
            verifier(!strcmp(C.id, "port-bleu") && !MN.page && !C.bloque[(int)M.z][(int)M.x], "s'envoler jusqu'à Port-Bleu");
            P = garde; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 61: { /* la vie au village : réserve, ranch, pension et œufs, câlins, cuisine et plats, filon, collections, compétences */
        static Partie garde; Habitant *h;
        if (ATH.phase == 0) {
            garde = P; ATH.i = 0; P.nres = 0; P.npension = P.noeufs = 0; P.ncomp = 0; P.ncollec = P.ncollecPris = P.ncollecFini = 0; P.nranchObj = 0; P.ranchT = 0;
            while (P.n < 6) P.equipe[P.n++] = nouveauMon(espIdx("trefflin"), 12);
            Mon a = nouveauMon(espIdx("mimouton"), 10), b = nouveauMon(espIdx("mimouton"), 8);
            verifier(accueillir(&a) == 2 && accueillir(&b) == 2 && P.nres == 2, "équipe pleine : les nouveaux vont dans la réserve");
            mondeEntrer("ranch", 1.5f, 1.5f); voyager("ranch");
            h = atRole("ranch"); verifier(h && C.ranch, "le ranch et sa fermière");
            if (h) { atDevant(h); histoireParler(h); atLignesFinir(); }
            verifier(MN.page == PG_RANCH, "la fermière ouvre l'écran du ranch");
            V.col = 1; MN.sel = 0; IN.a = 1; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .1f) {
            verifier(P.reserve[0].ranch == 1 && ranchNb() == 1, "un Animone part vivre au ranch");
            MN.sel = 0; IN.a = 1; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .1f) {
            verifier(ranchNb() == 2, "un deuxième au ranch"); IN.b = 1; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .1f) {
            int n = 0, k = -1; for (int i = 0; i < NPROM; i++) if (PROM[i].res) { n++; k = i; }
            verifier(!MN.page && n == 2, "les Animones du ranch s'y promènent");
            if (k >= 0) { M.x = PROM[k].x; M.z = PROM[k].z + 2.2f; M.y = hauteurSol(M.x, M.z); M.angle = PI; M.camAngle = M.angle + PI + .7f; PROM[k].pause = 5; PROM[k].but = v3(PROM[k].x, 0, PROM[k].z); }
            ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .5f) { capture("60-ranch"); ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5) {        /* dix heures plus tard : ils ont grandi et produit de la laine */
            int niv = P.reserve[0].niv; P.ranchT -= 30 * 3600.0;
            h = atRole("ranch"); if (h) { atDevant(h); histoireParler(h); atLignesFinir(); }
            verifier(P.reserve[0].niv > niv && sacCompte("laine-douce") > 0 && compXp("elevage") > 0, "au ranch, le temps passe : niveaux, laine, Élevage");
            MN.page = PG_AUCUNE;
            h = atRole("pension"); verifier(h != NULL, "la pension");
            if (h) { atDevant(h); histoireParler(h); atLignesFinir(); }
            verifier(V.choix && V.nchoix == 2, "la pension propose de confier un Animone");
            V.choixSel = 0; IN.a = 1; ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6 && AT.t > .1f) {
            if (ATH.i < 2) { verifier(MN.page == PG_CONFIER, "choisir l'Animone à confier"); MN.sel = 0; IN.a = 1; ATH.i++;
                if (ATH.i < 2) { ATH.phase = 7; } AT.t = 0; break; }
            atLignesFinir(); verifier(P.npension == 2 && P.n == 4, "deux Animones à la pension");
            P.pensionPas = PENSION_PAS - 1; vieCase(); verifier(P.oeufPret, "en marchant, ils trouvent un œuf");
            h = atRole("pension"); if (h) { histoireParler(h); atLignesFinir(); } V.choix = 0;
            verifier(P.noeufs == 1, "la pension donne l'œuf");
            int base = espIdx(P.oeufs[0].esp), n0 = P.n; P.oeufs[0].pas = 1; M.nlignes = 0; vieCase();
            verifier(P.n == n0 + 1 && P.equipe[P.n - 1].esp == base && P.equipe[P.n - 1].niv == 1 && M.nlignes >= 2, "l'œuf éclot : un bébé au niveau 1");
            M.ligne = 1; atCamLibre(); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .1f) { atLignesFinir(); h = atRole("pension"); if (h) { histoireParler(h); atLignesFinir(); } V.choixSel = 0; IN.a = 1; ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 8 && AT.t > .6f) { capture("61-oeuf"); atLignesFinir(); ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9) {       /* un câlin à l'Animone qui suit */
            V.choix = 0; M.nlignes = 0;     /* un bébé d'une couleur neuve (couleurs.h) : la question de son nom prendrait le A du câlin */
            mondeEntrer("bourg-trefle", 32.5f, 11.5f); M.angle = 0; M.suiv = v3(M.x, M.y, M.z + 1);
            NBRI = 0;               /* les points brillants changent chaque jour : l'un d'eux devant nous prendrait le A */
            int caches[MAX_PNJ], nc = 0;     /* de même le marchand ambulant ou un joueur de cartes du jour, posés tout près */
            for (int i = 0; i < C.npnj && nc < MAX_PNJ; i++) { Habitant *hb = &C.pnj[i];
                if (!hb->cache && fabsf(hb->x - M.x) < 2.5f && fabsf(hb->z - M.z) < 2.5f) { hb->cache = 1; caches[nc++] = i; } }
            int a0 = P.equipe[0].ami; P.equipe[0].calinJour = 0;
            IN.a = 1; mondeMaj(1.f / 60); IN.a = 0;
            for (int i = 0; i < nc; i++) C.pnj[caches[i]].cache = 0;
            verifier(V.calin && V.calinQui == 0, "A devant l'Animone qui suit : un câlin");
            ATH.k = (float)a0; ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && AT.t > .1f) { IN.a = 1; ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > .1f) {
            verifier(P.equipe[0].ami > (int)ATH.k && (P.equipe[0].calinFait & CA_CARESSE), "une caresse : de l'amitié");
            IN.bas = 1; ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12 && AT.t > .05f) { IN.a = 1; ATH.phase = 13; AT.t = 0; M.camAngle = PI * .75f; break; }
        if (ATH.phase == 13 && AT.t > .35f) { verifier(P.equipe[0].calinFait & CA_BROSSE, "un brossage"); capture("62-calin"); ATH.phase = 14; AT.t = 0; break; }
        if (ATH.phase == 14) {
            IN.b = 1; ATH.phase = 15; AT.t = 0; break; }
        if (ATH.phase == 15 && AT.t > .1f) {        /* la réserve : prendre dans l'équipe */
            verifier(!V.calin, "fin du câlin (B)");
            int n0 = P.n, r0 = P.nres; reserveOuvrir(0); for (int i = 0; i < P.nres; i++) if (!P.reserve[i].ranch) MN.sel = i;
            IN.a = 1; ATH.i = n0 * 100 + r0; ATH.phase = 16; AT.t = 0; break; }
        if (ATH.phase == 16 && AT.t > .1f) {
            verifier(P.n == ATH.i / 100 + 1 && P.nres == ATH.i % 100 - 1, "prendre un Animone de la réserve");
            capture("63-reserve"); ATH.phase = 30; AT.t = 0; break; }
        if (ATH.phase == 30 && AT.t > .1f) {
            MN.page = PG_AUCUNE;
            mondeEntrer("maison-rose", 1.5f, 1.5f); voyager("maison-rose");
            h = atSorte(HB_ATELIER); verifier(h && !strcmp(h->role, "cuisine"), "une cuisinière chez Mamie Rose");
            sacAjouter("baie-douce", 3); ATH.i = sacCompte("baie-douce"); sacAjouter("tarte-baies", -sacCompte("tarte-baies"));
            if (h) { atDevant(h); histoireParler(h); }
            verifier(MN.page == PG_ATELIER && V.lieu == 0, "la cuisinière ouvre la cuisine");
            for (int i = 0; i < V.nliste; i++) if (!strcmp(REC[V.liste[i]].donne, "tarte-baies")) MN.sel = i;
            IN.a = 1; ATH.phase = 17; AT.t = 0; break; }
        if (ATH.phase == 17 && AT.t > .1f) {
            verifier(sacCompte("tarte-baies") == 1 && sacCompte("baie-douce") == ATH.i - 3 && compXp("cuisine") > 0, "cuisiner une Tarte aux baies (Cuisine)");
            capture("64-cuisine"); ATH.phase = 31; AT.t = 0; break; }
        if (ATH.phase == 31 && AT.t > .1f) {
            MN.page = PG_AUCUNE; pageOuvrir(PG_SAC); for (int i = 0; i < sacLignes(); i++) if (!strcmp(sacId(i), "tarte-baies")) MN.sel = i;
            IN.a = 1; ATH.phase = 18; AT.t = 0; break; }
        if (ATH.phase == 18 && AT.t > .1f) {
            verifier(P.platEffet == EP_XP && platBonus(EP_XP) > 1.2f && sacCompte("tarte-baies") == 0, "manger le plat : plus d'expérience pendant 20 minutes");
            MN.page = PG_AUCUNE;
            mondeEntrer("grotte-cristaux", 1.5f, 1.5f); voyager("grotte-cristaux");
            h = atSorte(HB_FILON); verifier(h != NULL, "un filon dans la Grotte des Cristaux");
            if (h) { atDevant(h); M.nlignes = 0; filonMiner(h); verifier(!filonMine(h) && M.nlignes, "sans pioche, on ne mine pas");
                sacAjouter("pioche", 1); M.nlignes = 0; int s0 = P.nsac; filonMiner(h);
                verifier(filonMine(h) && compXp("minage") > 0 && P.nsac > s0, "miner le filon avec une pioche");
                M.nlignes = 0; filonMiner(h); verifier(strstr(M.lignes[0], "épuisé") != NULL, "une fois par jour"); M.nlignes = 0; filonMiner(h); }
            ATH.phase = 19; AT.t = 0; break; }
        if (ATH.phase == 19 && AT.t > .3f) { M.ligne = M.nlignes ? M.nlignes - 1 : 0; capture("65-filon"); atLignesFinir(); ATH.phase = 20; AT.t = 0; break; }
        if (ATH.phase == 20) {      /* un point brillant sur la Route 1 */
            mondeEntrer("route-1", 1.5f, 1.5f); voyager("route-1"); M.nlignes = 0;
            verifier(NBRI >= 3, "des points brillants sur la Route 1");
            if (NBRI) { M.x = BRI[0].x + .5f; M.z = BRI[0].z + 1.7f; M.y = hauteurSol(M.x, M.z); M.angle = PI; M.camAngle = M.angle + PI + .6f; M.suiv = v3(M.x + 1, M.y, M.z + .5f); }
            ATH.phase = 21; AT.t = 0; break; }
        if (ATH.phase == 21 && AT.t > .5f) { capture("66-collection"); ATH.phase = 22; AT.t = 0; break; }
        if (ATH.phase == 22) {
            int pris = P.ncollecPris; IN.a = 1; mondeMaj(1.f / 60); IN.a = 0;
            verifier(P.ncollecPris == pris + 1 && M.nlignes, "fouiller le point brillant");
            atLignesFinir(); pageOuvrir(PG_COMPET); MN.sel = compIdx("cuisine"); ATH.phase = 23; AT.t = 0; break; }
        if (ATH.phase == 23 && AT.t > .3f) { capture("67-competences"); ATH.phase = 32; AT.t = 0; break; }
        if (ATH.phase == 32 && AT.t > .1f) { pageOuvrir(PG_COLLEC); ATH.phase = 24; AT.t = 0; break; }
        if (ATH.phase == 24 && AT.t > .3f) { capture("68-collections"); ATH.phase = 33; AT.t = 0; break; }
        if (ATH.phase == 33 && AT.t > .1f) {
            MN.page = PG_AUCUNE;
            /* tout est gardé dans la sauvegarde */
            char *t = sauvegardeTexte(); Partie avant = P; int ok = chargerTexte(t); free(t);
            verifier(ok && P.nres == avant.nres && P.reserve[0].ranch == avant.reserve[0].ranch && P.ncomp == avant.ncomp && compXp("cuisine") == compXp("cuisine")
                     && P.ncollecPris == avant.ncollecPris && P.platEffet == EP_XP && P.npension == avant.npension && P.n == avant.n, "la vie au village est gardée dans la sauvegarde");
            /* une boutique vend la pioche (objets selon les badges) */
            mondeEntrer("boutique", 1.5f, 1.5f); h = atHabitant("Capucine");
            if (h) { boutiqueOuvrir(h); int v = 0; for (int k = 0; k < h->nvend; k++) v |= !strcmp(h->vend[k], "pioche"); verifier(v, "la boutique vend une pioche"); MN.page = PG_AUCUNE; }
            P = garde; NBRI = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; ATH.i = 0; suivante(); }
        break; }
    case 62: { /* le Village des Joueurs, sans NAS (VQ.essai) : choisir un terrain, le jardin, l'enclos, les voisins, la visite, la serre */
        static Partie garde; Habitant *h; char k[48];
        if (ATH.phase == 0) {
            garde = P; P.terrain = 0; P.champs = 0; P.njardin = 0; P.nlaboure = 0; P.nres = 0; heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau");
            mondeEntrer("village-sakura", 4.5f, 16.5f);
            Passage *po = NULL; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, QUARTIER)) po = &C.pass[i];
            { Passage ps = po ? *po : (Passage){0}; verifier(po && villagePassage(&ps) == 1, "hors ligne, le portail du Village des Joueurs reste fermé"); M.nlignes = 0; }
            VQ.essai = 1; mondeEntrer(QUARTIER, 24.5f, 5.5f); int portes = 0, portails = 0; for (int i = 0; i < C.npass; i++) if (C.pass[i].terrain) { portes += !strcmp(C.pass[i].carte, "ma-maison"); portails += !strcmp(C.pass[i].carte, FERME); }
            verifier(!strcmp(C.id, QUARTIER) && portes == 15 && portails == 15 && C.nfac == 15 && !C.nparc && !C.nencl, "le Village des Joueurs : une rue, 15 maisons et leurs 15 portails");
            /* le village vu du NAS : Zoé au terrain 2, avec deux Animones dans son enclos et une plante mûre ; elle a déplacé sa maison, rangé sa mare et peint un chemin */
            char js[900]; snprintf(js, sizeof js, "{\"terrains\": [{\"n\": 1, \"libre\": 1}, {\"n\": 2, \"id\": \"zoe00001\", \"nom\": \"Zoe\", \"champs\": 4,"
                " \"maison\": {\"sol\": \"tatami\", \"mur\": \"shoji\", \"meubles\": [{\"id\": \"meuble-canape-asie\", \"x\": 2, \"y\": 1}, {\"id\": \"meuble-lampe-asie\", \"x\": 5, \"y\": 1},"
                " {\"id\": \"meuble-tapis-asie\", \"x\": 2, \"y\": 2}, {\"id\": \"meuble-deco-asie\", \"x\": 6, \"y\": 3}]},"
                " \"domaine\": {\"v\": 1, \"pieces\": [[\"maison\", 30, 17], [\"mare\", -1, -1]], \"sol\": [\"\", \"\", \"    PPP\"]},"
                " \"enclos\": [{\"animone\": \"bulloutre\"}, {\"animone\": \"pioupette\", \"brillant\": 1}], \"jardin\": [{\"ou\": \"ferme:1\", \"plante\": \"baie\", \"etape\": 3}]}]}");
            cJSON *j = cJSON_Parse(js); quartierLire(j); cJSON_Delete(j); enclosPlacer();
            verifier(VQ.connu && !VQ.t[2].libre && VQ.t[1].libre && VQ.t[2].nenc == 2 && VQ.t[2].dom.n == 2, "les voisins : leur domaine, comme ils l'ont arrangé");
            h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PANNEAU && C.pnj[i].terrain == 1) h = &C.pnj[i];
            if (h) { atDevant(h); histoireParler(h); }
            verifier(h && V.choix && V.nchoix == 2, "le panneau d'un terrain libre : « Je le prends ! »");
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .3f) { capture("69a-terrain"); V.choixSel = 0; IN.a = 1; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .1f) {
            atLignesFinir();
            verifier(P.terrain == 1 && VQ.t[1].moi, "le terrain 1 est à moi");
            Passage po = {0}; for (int i = 0; i < C.npass; i++) if (C.pass[i].terrain == 1 && !strcmp(C.pass[i].carte, FERME)) po = C.pass[i];
            verifier(villagePassage(&po) == 0 && !VQ.visite, "mon portail s'ouvre"); mondeEntrer(po.carte, po.vx + .5f, po.vy + .5f);
            Parcelle *q = NULL; int actives = 0; for (int i = 0; i < C.nparc; i++) { actives += parcelleActive(&C.parc[i]); if (C.parc[i].rang == 1) q = &C.parc[i]; }
            verifier(fermeIci() && C.nparc == 54 && actives == 10 && C.nencl == 2 && enclosDe(0) && enclosDe(1) && C.nfac == 1, "mon domaine : 10 parcelles au départ sur 54, deux enclos, ma maison");
            sacAjouter("graine-baie", 2);
            if (q) { M.x = q->x + .5f; M.z = q->y + .5f; M.caseX = q->x; M.caseZ = q->y; M.y = hauteurSol(M.x, M.z); M.angle = 0; }
            verifier(villageInteragir() && !MN.page && P.nlaboure == 1, "d'abord, A laboure la parcelle");
            verifier(villageInteragir() && MN.page == PG_GRAINES && VQ.nliste >= 1, "A sur une parcelle : quelle graine planter ?");
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .3f) { capture("69b-graines"); IN.a = 1; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .1f) {
            M.nlignes = 0;
            verifier(P.njardin == 1 && !strcmp(P.jardin[0].plante, "baie") && !P.jardin[0].arrose && sacCompte("graine-baie") == 1, "une baie plantée (elle a soif)");
            villageCase(M.caseX = (int)M.x, M.caseZ = (int)M.z);
            verifier(P.jardin[0].arrose, "en marchant dessus, on l'arrose");
            for (int e = 0; e < 3; e++) { P.jardin[0].t -= 3600; P.jardin[0].arrose = 1; parcellePousse(0); }
            verifier(P.jardin[0].etape == 3, "arrosée à chaque étape, elle pousse en trois étapes");
            /* la capture : chez Zoé, par son portail */
            mondeEntrer(QUARTIER, 24.5f, 5.5f); { Passage z2 = {0}; for (int i = 0; i < C.npass; i++) if (C.pass[i].terrain == 2 && !strcmp(C.pass[i].carte, FERME)) z2 = C.pass[i];
              verifier(villagePassage(&z2) == 0 && VQ.visite && VQ.visiteF, "le portail de Zoé : on entre dans son domaine"); mondeEntrer(z2.carte, z2.vx + .5f, z2.vy + .5f); }
            verifier(fermeVisite() && strstr(M.info, "Zoe") && VQ.nen == 2 && C.fac[0].x == 31 && C.sol[2][4] == 'P' && C.sol[15][5] == '.', "chez Zoé : sa maison déplacée, sa mare rangée, son chemin pavé, ses deux Animones");
            { Enclos *e2 = enclosDe(1); if (e2) { M.x = e2->x0 + 1.5f; M.z = e2->y1 + 3.2f; M.y = hauteurSol(M.x, M.z); M.angle = PI; M.camAngle = M.angle + PI + .35f; CAMERA.cran = 2; M.suiv = v3(M.x + .8f, M.y, M.z + .5f); } }
            M.infoT = 0;
            ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .5f) { capture("69c-village"); ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6) {
            Parcelle *z = NULL; for (int i = 0; i < C.nparc; i++) if (C.parc[i].rang == 1) z = &C.parc[i];
            int e = 0, ar = 1; verifier(z && parcelleVoisine(z) && parcelleChezVoisin(z, &e, &ar) == planteDe("baie") && e == 3, "on voit ce qui pousse chez Zoé");
            if (z) { M.x = z->x + .5f; M.z = z->y + .5f; villageInteragir(); }
            verifier(M.nlignes && strstr(M.lignes[0], "Ici pousse"), "chez un voisin, on regarde sans toucher");
            M.nlignes = 0;
            decorOuvrir(); verifier(!decorPossible(), "on n'arrange pas le domaine d'un voisin"); DEC.on = 0;
            { Passage s = {0}; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, QUARTIER)) s = C.pass[i]; villagePassage(&s); verifier(!strcmp(s.carte, QUARTIER) && s.vx == 16 && s.vy == 12, "on ressort devant le portail de Zoé"); mondeEntrer(s.carte, s.vx + .5f, s.vy + .5f); }
            domaineEntrer(1); verifier(fermeIci() && !fermeVisite(), "et de retour chez moi");
            Parcelle *q = NULL; for (int i = 0; i < C.nparc; i++) if (C.parc[i].rang == 1) q = &C.parc[i];
            int avant = sacCompte("baie-douce");
            if (q) { M.x = q->x + .5f; M.z = q->y + .5f; villageInteragir(); M.nlignes = 0; }
            verifier(P.njardin == 0 && sacCompte("baie-douce") >= avant + 3 && compXp("jardinage") > 0, "la récolte : des baies, et de l'expérience en Jardinage");
            /* l'enclos : un Animone de la réserve y part */
            Mon m = nouveauMon(espIdx("mimouton"), 9); P.reserve[P.nres++] = m;
            Enclos *e1 = enclosDe(1);
            if (e1) { M.x = e1->x - .5f; M.z = e1->y + .5f; M.y = hauteurSol(M.x, M.z); M.angle = PI / 2; villageInteragir(); atLignesFinir(); }
            verifier(MN.page == PG_RANCH && RVAL == 2, "le portillon de mon enclos ouvre l'écran de l'enclos");
            V.col = 1; MN.sel = 0; IN.a = 1; ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .1f) { verifier(P.reserve[0].ranch == 2, "un Animone part dans mon enclos"); ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > .3f) { capture("69d-enclos");
            /* une partie reprise dans son domaine : la production est lue avant tout le reste, l'enclos doit quand même donner (steve, 2026-12-23) */
            static cJSON *gardeO; gardeO = OBJETS; Terrain gt[NB_TERRAINS + 1]; memcpy(gt, VQ.t, sizeof gt); int cn = VQ.connu;
            OBJETS = NULL; NPRODU = -1; P.reserve[0].prodAcc = 0; P.ranchT = (double)time(NULL) - 9 * 3600; C.id[0] = 0; mondeEntrer(FERME, M.x, M.z);
            const char *ob; int q = productionPrete(&P.reserve[0], &ob); verifier(NPRODU > 50 && q == 2 && ob && !strcmp(ob, "laine-douce"), "partie reprise dans son domaine : l'enclos produit, et on voit quoi");
            int la = sacCompte("laine-douce"); char pr[300]; productionRamasser(pr, sizeof pr); verifier(sacCompte("laine-douce") == la + 2, "au portillon : 2 laines du Mimouton");
            P.reserve[0].prodAcc = 1.5f; cJSON_Delete(OBJETS); OBJETS = gardeO; memcpy(VQ.t, gt, sizeof gt); VQ.connu = cn; enclosPlacer(); M.infoT = 0; ATH.phase = 14; AT.t = 0; break; }
        if (ATH.phase == 14 && AT.t > .3f) { capture("69d2-enclos-production"); ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12 && AT.t > .1f) { IN.b = 1; ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8 && AT.t > .1f) {
            int miens = 0; for (int i = 0; i < VQ.nen; i++) miens += VQ.en[i].mien;
            verifier(!MN.page && RVAL == 1 && miens == 1 && VQ.nen == 1, "il se promène dans mon enclos"); mondeEntrer(QUARTIER, 24.5f, 5.5f);
            /* la boîte aux lettres de Zoé */
            h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_BOITE && C.pnj[i].terrain == 2) h = &C.pnj[i];
            if (h) { atDevant(h); histoireParler(h); }
            verifier(h && V.choix && V.nchoix == 4, "la boîte aux lettres de Zoé : un mot, un cadeau, les deux, rien");
            V.choix = 0;
            /* les portes : un terrain libre est fermé ; chez Zoé, on entre en visite, et on ressort devant sa porte */
            Passage *p3 = NULL, *p2 = NULL; for (int i = 0; i < C.npass; i++) { if (strcmp(C.pass[i].carte, "ma-maison")) continue; if (C.pass[i].terrain == 3) p3 = &C.pass[i]; if (C.pass[i].terrain == 2) p2 = &C.pass[i]; }
            Passage a = p3 ? *p3 : (Passage){0}, b = p2 ? *p2 : (Passage){0};
            verifier(p3 && villagePassage(&a) == 1, "la maison d'un terrain libre est fermée"); M.nlignes = 0;
            verifier(p2 && villagePassage(&b) == 0 && VQ.visite && !strcmp(VQ.visiteNom, "Zoe"), "la porte de Zoé : on entre chez elle");
            mondeEntrer(b.carte, b.vx + .5f, b.vy + .5f);
            verifier(C.maison && strstr(M.info, "Zoe"), "« La maison de Zoe »");
            verifier(meublesN() == 4 && C.sol[1][1] == 'C' && C.murMotif == 1 && C.bloque[1][2] && !C.bloque[2][2], "chez Zoé : ses meubles, son tatami, ses murs shoji (le tapis ne bloque pas)");
            verifier(!decorPossible(), "on ne décore pas chez les autres");
            atCamLibre(); ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9 && AT.t > .4f) { capture("69e-visite"); ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13 && AT.t > .1f) {
            Passage *s = NULL; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, QUARTIER)) s = &C.pass[i];
            Passage a = s ? *s : (Passage){0}; villagePassage(&a);
            verifier(s && a.vx == VQ.sortieX && a.vy == VQ.sortieZ + 1, "on ressort devant la porte de Zoé");
            Passage *et = NULL; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, "ma-maison-etage")) et = &C.pass[i];
            verifier(!et, "l'étage de Zoé n'est pas encore construit : pas d'escalier"); M.nlignes = 0;
            /* la serre : chacun ses parcelles, tout pousse toute l'année */
            mondeEntrer("serre-du-village", 5.5f, 6.5f);
            verifier(C.nparc == 8 && !VQ.visite, "la serre du village : 8 parcelles");
            sacAjouter("graine-baie", 1); M.x = C.parc[0].x + .5f; M.z = C.parc[0].y + .5f; villageInteragir(); villageInteragir(); IN.a = 1;
            ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && AT.t > .1f) {
            M.nlignes = 0; parcelleCle(&C.parc[0], k, sizeof k);
            verifier(P.njardin == 1 && !strcmp(P.jardin[0].ou, k), "on plante aussi dans la serre");
            char *t = sauvegardeTexte(); Partie avant = P; int ok = chargerTexte(t); free(t);
            verifier(ok && P.terrain == avant.terrain && P.njardin == 1 && !strcmp(P.jardin[0].ou, k) && P.reserve[0].ranch == 2, "le terrain, le jardin et l'enclos sont gardés dans la sauvegarde");
            P = garde; VQ.essai = 0; VQ.nen = 0; heureForcee = -1; meteoForcee[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 63: { /* décorer sa maison (comme Animone 2D) : poser et ranger des meubles, le sol, les murs ; les vitrines du sous-sol */
        static Partie garde;
        static const char *MEUBLES[] = {"meuble-canape-rustique", "meuble-tapis-standard", "meuble-lit-double-moderne", "meuble-baignoire-noel", "meuble-plante-asie",
                                        "meuble-bibliotheque", "meuble-chevet-standard", "meuble-deco-moderne", "meuble-frigo-standard", "meuble-chaise-rustique"};
        if (ATH.phase == 0) {
            garde = P; P.nmeubles = 0; P.maisonSol[0] = P.maisonMur[0] = 0; VQ.visite = 0; heureForcee = 14; M.infoT = 0;
            for (int i = 0; i < 10; i++) sacAjouter(MEUBLES[i], 1);
            mondeEntrer("ma-maison", 3.5f, 4.5f); M.angle = PI; M.camAngle = 0.35f;
            int l[24], n = menuListe(l), ok = 0; for (int i = 0; i < n; i++) ok |= l[i] == MN_DECORER;
            verifier(C.maison && ok, "dans ma maison, le menu propose « Décorer »");
            { /* les meubles viennent de contenu/meubles3d.json (page d'admin → Meubles 3D) : chaque meuble du jeu y a son modèle,
                 et ce fichier dessine les mêmes triangles que le dessin écrit dans decors.h */
              int manque = 0, diff = 0; cJSON *o, *obj = lireJSON("objets.json");
              cJSON_ArrayForEach(o, cJSON_GetObjectItem(obj, "objets")) if (!strcmp(jstr(o, "type", ""), "meuble")) {
                  char so[28]; int st; meubleSorte(jstr(o, "id", ""), so, sizeof so, &st);
                  if (!meubleJSON(so)) { manque++; SDL_Log("[test] meuble sans modèle : %s (%s)", jstr(o, "id", ""), so); } }
              cJSON_Delete(obj);
              for (size_t i = 0; i < sizeof MOBILIER_SORTES / sizeof *MOBILIER_SORTES; i++) {
                  Constr a = {0}, b = {0}; mobilier(&a, MOBILIER_SORTES[i], v3(0, 0, 0), 1, 0, 3, 3);
                  MEUBLES_C = 1; mobilier(&b, MOBILIER_SORTES[i], v3(0, 0, 0), 1, 0, 3, 3); MEUBLES_C = 0;
                  int d = a.n != b.n; for (int k = 0; !d && k < a.n * VF; k++) d = fabsf(a.v[k] - b.v[k]) > 2e-3f;
                  if (cJSON_IsTrue(cJSON_GetObjectItem(meubleJSON(MOBILIER_SORTES[i]), "seulJSON"))) d = 0;      /* redessiné seulement dans meubles3d.json (tools/meubles3d.py) */
                  if (d) { diff++; SDL_Log("[test] meuble différent de decors.h : %s (%d / %d sommets)", MOBILIER_SORTES[i], a.n, b.n); }
                  free(a.v); free(b.v); }
              verifier(!manque && !diff, "les meubles de meubles3d.json : tous là, comme dans decors.h"); }
            { /* les décors des cartes viennent de contenu/decors3d.json : le même nombre de triangles que le dessin en C,
                 et les mêmes triangles pour ceux qui ne tournent pas au hasard */
              int diff = 0, nd = 0; cJSON *d; int L0 = C.L, H0 = C.H, in0 = C.interieur; C.interieur = 0;
              cJSON_ArrayForEach(d, cJSON_GetObjectItem(decorJSON("arbre") ? DECORS_J : NULL, "decors")) {
                  const char *nom = jstr(d, "nom", ""); int x = 7, y = 5; nd++;
                  Constr a = {0}, b = {0}; decorEssai(&a, nom, x, y); DECORS_C = 1; decorEssai(&b, nom, x, y); DECORS_C = 0;
                  int dd = a.n != b.n;
                  if (cJSON_IsTrue(cJSON_GetObjectItem(d, "seulJSON"))) { free(a.v); free(b.v); continue; }   /* refait ou ajouté seulement dans decors3d.json */
                  if (!dd && !cJSON_GetObjectItem(d, "tourner")) for (int k = 0; !dd && k < a.n * VF; k++) { int f = k % VF; if (f < 3 || (f >= 6 && f < 9)) dd = fabsf(a.v[k] - b.v[k]) > 3e-3f; }   /* places et couleurs (la texture et l'arrondi du feuillage sont propres au fichier) */
                  if (dd) { diff++; SDL_Log("[test] décor différent du dessin en C : %s (%d / %d sommets)", nom, a.n, b.n); }
                  free(a.v); free(b.v); }
              C.L = L0; C.H = H0; C.interieur = in0;
              verifier(nd >= 100 && !diff, "les décors de decors3d.json (bâtiments et variantes compris) : comme le dessin en C"); }
            decorOuvrir(); verifier(DEC.on && DEC.nliste >= 10, "Décorer : les meubles du sac");
            /* poser les 10 meubles sur des cases libres, loin de la porte ; le premier avec le bouton A */
            int pose = 0;
            for (int z = 0; z < C.H && pose < 10; z++) for (int x = 0; x < C.L && pose < 10; x++) {
                if (!decorLibre(x, z) || (z == 2 && x >= 2 && x <= 4)) continue;
                DEC.x = x; DEC.z = z; for (int k = 0; k < DEC.nliste; k++) if (!strcmp(DEC.liste[k], MEUBLES[pose])) DEC.sel = k;
                if (!pose) { IN.a = 1; decorMaj(); } else decorPoser();
                pose++; }
            verifier(P.nmeubles == 10 && sacCompte("meuble-canape-rustique") == 0, "10 meubles posés (ils quittent le sac)");
            int bloc = 0, tapis = 0; for (int i = 0; i < P.nmeubles; i++) { Meuble *m = &P.meubles[i];
                if (!strcmp(m->id, "meuble-tapis-standard")) tapis = !C.bloque[m->z][m->x]; else bloc += C.bloque[m->z][m->x] == 1; }
            verifier(bloc == 9 && tapis, "les meubles bloquent leur case, pas le tapis");
            DEC.x = 3; DEC.z = 2; DEC.sel = 0; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .5f) { capture("71a-decorer"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) {
            Meuble m0 = P.meubles[0]; DEC.x = m0.x; DEC.z = m0.z; decorPoser();
            verifier(P.nmeubles == 9 && sacCompte(m0.id) == 1 && !C.bloque[m0.z][m0.x], "un meuble rangé retourne dans le sac");
            DEC.sel = 0; for (int k = 0; k < DEC.nliste; k++) if (!strcmp(DEC.liste[k], m0.id)) DEC.sel = k;
            decorPoser(); verifier(P.nmeubles == 10, "et on le repose");
            IN.y = 1; decorMaj(); verifier(DEC.mode == 1, "Y : le sol");
            for (int k = 0; k < 9; k++) decorStyle(1);     /* le 9e sol : le damier */
            verifier(!strcmp(P.maisonSol, "damier") && C.sol[1][1] == 'J' && C.bloque[P.meubles[2].z][P.meubles[2].x], "le sol change dans toute la pièce (les meubles restent)");
            DEC.mode = 2; for (int k = 0; k < 9; k++) decorStyle(1);       /* le 9e mur : le lambris */
            verifier(!strcmp(P.maisonMur, "lambris") && C.murMotif == 2, "les murs : couleurs et motif");
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .5f) { capture("71b-sol-murs"); IN.b = 1; decorMaj(); verifier(!DEC.on, "B : fini"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) {
            char *t = sauvegardeTexte(); Partie avant = P; int ok = chargerTexte(t); free(t);
            verifier(ok && P.nmeubles == avant.nmeubles && !strcmp(P.meubles[3].id, avant.meubles[3].id) && P.meubles[3].x == avant.meubles[3].x
                     && !strcmp(P.maisonSol, "damier") && !strcmp(P.maisonMur, "lambris"), "les meubles, le sol et les murs sont gardés dans la sauvegarde");
            C.id[0] = 0; mondeEntrer("ma-maison", 3.5f, 4.5f); M.angle = PI; M.camAngle = 0.35f;
            verifier(C.sol[1][1] == 'J' && C.bloque[P.meubles[2].z][P.meubles[2].x], "en revenant : la maison telle qu'on l'a laissée");
            ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .5f) { capture("71c-maison"); ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6) {
            collectionsCharger(); P.ncollec = 0;
            for (int i = 0; i < NCITEM && P.ncollec < 40; i++) if (i % 2 == 0) snprintf(P.collec[P.ncollec++], 28, "%s", CITEM[i].id);
            mondeEntrer("ma-maison-sous-sol", 2.5f, 2.5f); M.banniere = 0;
            Habitant *v = NULL; int nv = 0; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_VITRINE) { nv++; if (!v) v = &C.pnj[i]; }
            verifier(nv >= 5, "le sous-sol : les vitrines des collections");
            if (v) { atDevant(v); M.nlignes = 0; histoireParler(v); }
            verifier(v && M.nlignes >= 1 && strstr(M.lignes[0], "vitrine des"), "une vitrine : ce qu'on a trouvé de sa collection");
            M.nlignes = 0; if (v) { M.angle = atan2f(v->x - M.x, v->z - M.z); } atCamLibre(); ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .5f) { capture("71d-vitrines"); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8) { /* les petits objets (demande de steve, 2026-12-21) : sur une table, un comptoir ; la main vide pour ranger */
            mondeEntrer("ma-maison", 3.5f, 4.5f); M.angle = PI; M.camAngle = 0.35f; M.banniere = 0;
            P.nmeubles = 0; for (int z = 0; z < C.H; z++) for (int x = 0; x < C.L; x++) if (C.bloque[z][x] == 1 && C.haut[z][x] == 10) { C.bloque[z][x] = 0; C.haut[z][x] = 0; }
            static const char *PE[] = {"meuble-table", "meuble-commode-standard", "meuble-pot-fleurs", "meuble-tasse", "meuble-theiere", "meuble-corbeille-fruits",
                                       "meuble-bougies", "meuble-pile-livres", "meuble-cadre-photo", "meuble-cactus", "meuble-petit-vase"};
            for (int i = 0; i < 11; i++) sacAjouter(PE[i], 1);
            sacAjouter("meuble-tasse", 1);
            int manque = 0; for (int i = 2; i < 11; i++) manque += !meublePetit(PE[i]) || !objetDe(PE[i]);
            Dessus d; verifier(!manque && !meublePetit("meuble-table") && meubleDessus("meuble-table", &d) && d.h > .4f && d.places == 3
                     && meubleDessus("meuble-comptoir", &d) && meubleDessus("meuble-commode-noel", &d), "les petits objets et les plateaux (meubles3d.json)");
            decorOuvrir();
            #define CHOISIR(id) { DEC.vide = 0; for (int k = 0; k < DEC.nliste; k++) if (!strcmp(DEC.liste[k], id)) DEC.sel = k; }
            DEC.x = 2; DEC.z = 1; CHOISIR("meuble-table") decorPoser();
            DEC.x = 4; DEC.z = 1; CHOISIR("meuble-commode-standard") decorPoser();
            verifier(P.nmeubles == 2 && C.bloque[1][2] && C.bloque[1][4], "une table et une commode");
            DEC.x = 2; DEC.z = 1; CHOISIR("meuble-pot-fleurs")
            verifier(decorAction() == DA_DESSUS, "un pot de fleurs au-dessus de la table : « Poser dessus »");
            decorPoser(); CHOISIR("meuble-tasse") decorPoser(); CHOISIR("meuble-theiere") decorPoser();
            verifier(P.nmeubles == 5 && sacCompte("meuble-pot-fleurs") == 0 && strstr(DEC.msg, "sur"), "trois petits objets sur la table");
            CHOISIR("meuble-tasse") verifier(decorAction() == DA_PLEIN, "la table est pleine (3 places)");
            decorPoser(); verifier(P.nmeubles == 5 && sacCompte("meuble-tasse") == 1, "… on n'y pose plus rien");
            DEC.x = 4; CHOISIR("meuble-corbeille-fruits") decorPoser(); CHOISIR("meuble-bougies") decorPoser();
            DEC.x = 5; DEC.z = 2; CHOISIR("meuble-cactus") decorPoser();
            verifier(P.nmeubles == 8 && C.bloque[2][5], "deux sur la commode, un petit cactus par terre (il bloque sa case)");
            CHOISIR("meuble-petit-vase") decorPoser(); verifier(P.nmeubles == 9, "un 2e petit objet par terre, à côté du cactus");
            /* la main vide : X après le dernier meuble du sac */
            decorListe(); DEC.vide = 0; DEC.sel = DEC.nliste - 1; IN.menu = 1; decorMaj(); IN.menu = 0;
            verifier(DEC.vide && decorAction() == DA_RANGER, "X après le dernier meuble : la main vide (A range)");
            DEC.x = 2; DEC.z = 1; decorPoser();
            verifier(P.nmeubles == 8 && sacCompte("meuble-theiere") == 1 && C.bloque[1][2], "main vide sur la table : la théière (posée en dernier) revient dans le sac");
            decorPoser(); decorPoser(); decorPoser();
            verifier(P.nmeubles == 5 && sacCompte("meuble-table") == 1 && !C.bloque[1][2], "puis la tasse, le pot, et enfin la table : la case se libère");
            DEC.x = 5; DEC.z = 2; decorPoser(); decorPoser(); verifier(P.nmeubles == 3 && !C.bloque[2][5], "le vase et le cactus rangés : la case se libère");
            CHOISIR("meuble-table") DEC.x = 2; DEC.z = 1; decorPoser();
            static const char *PE2[] = {"meuble-pot-fleurs", "meuble-tasse", "meuble-pile-livres"};
            for (int i = 0; i < 3; i++) { CHOISIR(PE2[i]) decorPoser(); }
            DEC.x = 5; DEC.z = 2; CHOISIR("meuble-cadre-photo") decorPoser();
            char *t = sauvegardeTexte(); Partie avant = P; int ok = chargerTexte(t); free(t);
            verifier(ok && P.nmeubles == avant.nmeubles && P.nmeubles == 8, "les petits objets sont gardés dans la sauvegarde");
            M.x = 3.5f; M.z = 3.4f; M.angle = PI; M.camAngle = 0.25f; CAMERA.voulu = 3.4f;
            decorOuvrir(); DEC.x = 4; DEC.z = 1; CHOISIR("meuble-theiere")
            verifier(decorAction() == DA_DESSUS, "la théière au-dessus de la commode (2 objets) : « Poser dessus »");
            #undef CHOISIR
            ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9 && AT.t > .6f) { capture("71e-petits-objets"); ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10) {
            decorFermer(); P = garde; heureForcee = -1; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 64: { /* au Village des Joueurs (sans NAS, VQ.essai) : la façade, les décorations du terrain, les jardiniers de l'enclos */
        static Partie garde;
        if (ATH.phase == 0) {
            garde = P; heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); M.infoT = 0;
            P.terrain = 1; P.facade = 0; P.ndehors = 0; P.npanier = 0; P.njardin = 0; P.nres = 0; VQ.essai = 1;
            stylesCharger();
            char js[700]; snprintf(js, sizeof js, "{\"terrains\": [{\"n\": 1, \"id\": \"moi00001\", \"nom\": \"Toi\", \"moi\": 1, \"champs\": 4},"
                " {\"n\": 2, \"id\": \"zoe00001\", \"nom\": \"Zoe\", \"champs\": 4, \"facade\": 9, \"dehors\": [{\"id\": \"meuble-plante-asie\", \"x\": 30, \"y\": 18}, {\"id\": \"meuble-lampe-moderne\", \"x\": 32, \"y\": 18}]}]}");
            cJSON *j = cJSON_Parse(js); quartierLire(j); cJSON_Delete(j);
            mondeEntrer(QUARTIER, 6.5f, 14.5f); M.angle = PI; M.camAngle = 0.5f;
            /* la façade : au panneau de mon terrain, « Façade suivante » */
            Habitant *pa = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PANNEAU && C.pnj[i].terrain == 1) pa = &C.pnj[i];
            if (pa) { atDevant(pa); histoireParler(pa); }
            verifier(pa && V.choix && V.nchoix == 4 && !strcmp(V.choixL[0], "Façade suivante"), "le panneau de mon terrain : changer de façade");
            V.choix = 0; panneauChoix(0); V.choix = 0; M.nlignes = 0;
            int k1 = -1, k2 = -1; for (int k = 0; k < C.nfac; k++) { if (C.fac[k].terrain == 1) k1 = k; if (C.fac[k].terrain == 2) k2 = k; }
            verifier(C.nfac == 15 && P.facade == 1 && k1 >= 0 && !strcmp(facadeDe(k1), FACS[1].id), "ma maison prend la façade suivante (Maison verte)");
            verifier(k2 >= 0 && !strcmp(facadeDe(k2), FACS[9].id), "chez Zoé : la façade qu'elle a choisie (Igloo)");
            domaineEntrer(2); verifier(fermeVisite() && !strcmp(facadeDe(0), FACS[9].id) && C.bloque[18][30] == 1, "dans son domaine : sa maison en igloo et ses décorations");
            VQ.visite = VQ.visiteF = 0; mondeEntrer(QUARTIER, 24.5f, 5.5f); domaineEntrer(1);
            /* les décorations dehors : dans mon domaine, ni dans les enclos ni sur le potager */
            static const char *D[3] = {"meuble-plante-standard", "meuble-deco-noel", "meuble-lampe-rustique"};
            for (int i = 0; i < 3; i++) sacAjouter(D[i], 1);
            verifier(decorPossible(), "sur mon terrain, on peut décorer");
            decorOuvrir(); verifier(DEC.on && DEC.dehors, "Décorer : mon terrain");
            int pose = 0;
            for (int z = 17; z <= 22 && pose < 3; z++) for (int x = 28; x <= 35 && pose < 3; x++) if (decorLibre(x, z) && (x + z) % 3 == 0) {
                DEC.x = x; DEC.z = z; for (int k = 0; k < DEC.nliste; k++) if (!strcmp(DEC.liste[k], D[pose])) DEC.sel = k; decorPoser(); pose++; }
            verifier(P.ndehors == 3 && !strcmp(P.dehors[0].carte, FERME), "3 décorations posées dans mon domaine");
            sacAjouter("meuble-tapis-standard", 1); decorListe(); DEC.x = 30; DEC.z = 10; decorPoser();
            verifier(P.ndehors == 3 && strstr(DEC.msg, "place est prise"), "pas dans l'enclos");
            decorFermer();
            /* les jardiniers : un Animone Feuille dans mon enclos ; une baie plantée il y a 10 heures */
            int feu = -1; for (int e = 0; e < NESP && feu < 0; e++) { Mon m = nouveauMon(e, 5); if (jardinierEst(&m)) feu = e; }
            if (feu >= 0) { P.reserve[0] = nouveauMon(feu, 5); P.reserve[0].ranch = 2; P.nres = 1; }
            Parcelle *q = NULL; for (int i = 0; i < C.nparc; i++) if (C.parc[i].rang == 1) { q = &C.parc[i]; break; }
            int pl = planteDe("baie"); double now = (double)time(NULL);
            if (q && pl >= 0) { parcelleCle(q, P.jardin[0].ou, sizeof P.jardin[0].ou); snprintf(P.jardin[0].plante, 24, "baie"); P.jardin[0].etape = 0; P.jardin[0].arrose = 1; P.jardin[0].t = now - 10 * 3600; P.njardin = 1;
                sacAjouter(PLANTES[pl].graine, 1); }
            P.champsT = now - 10 * 3600;
            int rec = jardiniersMaj();
            verifier(feu >= 0 && jardiniersNb() == 1, "un Animone Feuille de l'enclos jardine");
            verifier(rec >= 2 && P.npanier >= 1, "les jardiniers ont arrosé, récolté et replanté pendant mon absence");
            Enclos *e = enclosDe(1);
            int avant = sacCompte(PLANTES[pl >= 0 ? pl : 0].recolte);
            if (e) enclosParler(e);
            verifier(M.nlignes >= 1 && strstr(M.lignes[0], "jardiniers") && P.npanier == 0 && sacCompte(PLANTES[pl >= 0 ? pl : 0].recolte) > avant, "au portillon, le panier des jardiniers");
            { void (*f)(void) = M.apresLignes; M.nlignes = 0; M.apresLignes = NULL; if (f) f();
              verifier(f && MN.page == PG_RANCH && RVAL == 2 && strstr(MN.msg, "1 jardinier s'occupe"), "puis l'enclos, qui dit combien de jardiniers s'occupent du jardin"); }
            M.nlignes = 0; M.apresLignes = NULL; MN.page = PG_AUCUNE; RVAL = 1;
            char *t = sauvegardeTexte(); Partie av = P; int ok = chargerTexte(t); free(t);
            verifier(ok && P.facade == 1 && P.ndehors == 3 && !strcmp(P.dehors[2].id, av.dehors[2].id) && P.champsT == av.champsT, "la façade, les décorations et les jardiniers sont gardés dans la sauvegarde");
            C.id[0] = 0; mondeEntrer(FERME, 31.5f, 21.5f); M.angle = PI; M.camAngle = 0.55f; M.banniere = 0;
            verifier(C.bloque[P.dehors[0].z][P.dehors[0].x] == 1, "les décorations bloquent leur case");
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .6f) { capture("72a-terrain"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) { P = garde; VQ.essai = 0; VQ.nen = 0; heureForcee = -1; meteoForcee[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 65: { /* les mini-jeux des salles de jeux (sans NAS) : les huit bornes, la mémoire résolue, deux joueurs, le pupitre */
        static Partie garde; static const char *JEUX[8] = {"baies", "bulles", "memoire", "course", "rythme", "peche", "cache", "puzzle"};
        if (ATH.phase == 0) {
            garde = P; heureForcee = 14; M.infoT = 0; srand(65);
            mondeEntrer("salle-dunebourg", 6.5f, 8.2f); M.angle = PI; M.camAngle = 0; M.banniere = 0;
            int nb = 0, np = 0; for (int i = 0; i < C.npnj; i++) { nb += C.pnj[i].sorte == HB_MINIJEU; np += C.pnj[i].sorte == HB_CONCOURS; }
            verifier(nb == 13 && np == 4, "la salle de jeux : 13 bornes et 4 pupitres");
            Habitant *b = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_MINIJEU && !strcmp(C.pnj[i].role, "memoire")) b = &C.pnj[i];
            verifier(b && C.bloque[(int)b->z][(int)b->x], "une borne bloque sa case");
            if (b) { atDevant(b); histoireParler(b); }
            verifier(minijeuActif() && MG.etat == MJE_MENU && !strcmp(MJ[MG.jeu].id, "memoire"), "devant la borne : le menu de la Mémoire des Animones");
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .3f) { capture("73a-borne-menu"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) {       /* la mémoire, résolue sans erreur : 8 coups, 100 points, un record */
            int avant = P.argent; mjDemarrer(0);
            for (int k = 0; k < 16 && MG.etat == MJE_JEU; k++) if (!MG.prise[k]) { int j = 0; while (j < 16 && (j == k || MG.carte[j] != MG.carte[k])) j++;
                memset(JI, 0, sizeof JI); JI[0].a = 1; MG.curseur[0] = k; mjMemoire(0); memset(JI, 0, sizeof JI); JI[0].a = 1; MG.curseur[0] = j; mjMemoire(0); }
            verifier(MG.etat == MJE_FIN && MG.coups == 8 && MG.score[0] == 100 && MG.record && mjRecord("memoire") == 100 && P.argent == avant + 300, "la mémoire sans erreur : 100 points, 300 pièces, un record");
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .3f) { capture("73b-memoire-fin"); ATH.phase = 4; ATH.i = 0; AT.t = 0; break; }
        if (ATH.phase == 4) {       /* chaque jeu : on joue un peu (au hasard), une capture, puis la fin */
            if (ATH.i >= 8) { ATH.phase = 6; AT.t = 0; break; }
            if (MG.etat != MJE_JEU) { MG.jeu = mjIdx(JEUX[ATH.i]); mjDemarrer(ATH.i == 4 || ATH.i == 7); MJT.force = 1; AT.t = 1 / 60.f; }
            MJT.mx[0] = sinf(AT.t * 3); MJT.my[0] = cosf(AT.t * 2.3f) * .6f; MJT.mx[1] = -MJT.mx[0]; MJT.my[1] = MJT.my[0];
            if (fmodf(AT.t, .2f) < 1 / 30.f) { MJT.a[0] = 1; MJT.a[1] = 1; }
            if (!strcmp(JEUX[ATH.i], "peche") && MG.pqMord[0] > 0) MJT.a[0] = 1;
            if (AT.t > 2.f) { char n[40]; snprintf(n, sizeof n, "73%c-%s", 'c' + ATH.i, JEUX[ATH.i]); capture(n); ATH.phase = 5; }
            break; }
        if (ATH.phase == 5) {
            int avant = P.argent; const char *id = JEUX[ATH.i];
            if (MG.etat == MJE_JEU) mjTerminer();
            verifier(MG.etat == MJE_FIN && P.argent >= avant && MG.score[0] >= 0, id);
            if (!strcmp(id, "course")) verifier(MG.pos[0] > 10, "la course : on avance en appuyant");
            if (!strcmp(id, "bulles") || !strcmp(id, "baies") || !strcmp(id, "cache")) verifier(MG.t > 1.5f, "le jeu tourne");
            MJT.force = 0; ATH.i++; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 6) {       /* le taquin : remis dans l'ordre, il finit ; puis le pupitre, sans NAS */
            MG.jeu = mjIdx("puzzle"); mjDemarrer(0); for (int k = 0; k < 9; k++) MG.tq[0][k] = k; MG.tq[0][7] = 8; MG.tq[0][8] = 7; MG.tqCoups[0] = 4;
            memset(JI, 0, sizeof JI); JI[0].mx = -1; mjPuzzle(1);
            verifier(MG.etat == MJE_FIN && MG.score[0] == 100, "le taquin rangé en 5 coups : 100 points");
            MG.etat = MJE_AUCUN;
            Habitant *pu = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_CONCOURS && !strcmp(C.pnj[i].role, "jeu:baies")) pu = &C.pnj[i];
            if (pu) { atDevant(pu); histoireParler(pu); }
            verifier(pu && M.nlignes >= 3 && strstr(M.lignes[0], "Coupe des baies") && strstr(M.lignes[1], "NAS"), "le pupitre de la Coupe des baies (sans NAS : pas de classement)");
            M.nlignes = 0; M.x = 6.5f; M.z = 8.2f; M.angle = PI; M.camAngle = 0; atCamLibre(); ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .5f) { capture("73k-salle-de-jeux"); ATH.phase = 8; break; }
        if (ATH.phase == 8) { P = garde; heureForcee = -1; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 66: { /* Mon apparence (apparence.h, garde_robe.h) : coiffure, haut, bas, chaussures, chapeau, accessoire, couleurs ; tenues fermées */
        static Partie garde, copie;
        if (ATH.phase == 0) {
            garde = P; heureForcee = 14; M.infoT = 0; srand(66);
            apCharger();
            int np[AP_N] = {0}; for (int i = 0; i < APN; i++) np[APP[i].partie]++;
            verifier(APN >= 40 && np[AP_CHEVEUX] >= 6 && np[AP_HAUT] >= 8 && np[AP_BAS] >= 3 && np[AP_CHAUSSURES] >= 4 && np[AP_CHAPEAU] >= 8 && np[AP_ACCESSOIRE] >= 5,
                     "apparence3d.json : des coiffures, hauts, bas, chaussures, chapeaux et accessoires");
            for (int k = 0; k < AP_N; k++) verifier(APNC[k] >= 6, AP_CLE[k]);
            memset(&P.look, 0, sizeof P.look);
            verifier(lookPiece(&P.look, AP_CHEVEUX) == apIdx("courts") && lookPiece(&P.look, AP_CHAPEAU) < 0 && lookPiece(&P.look, AP_CHAUSSURES) == apIdx("chaussures"), "le héros de départ : cheveux courts, sans chapeau");
            joueurMaillage(); int avant = JOUEUR.c.n;
            snprintf(P.look.piece[AP_CHAPEAU], 24, "casquette"); snprintf(P.look.piece[AP_ACCESSOIRE], 24, "sac-a-dos"); P.look.coul[AP_CHAPEAU] = APC[AP_CHAPEAU][2];
            joueurMaillage(); verifier(JOUEUR.c.n > avant, "une casquette et un sac à dos : le héros change");
            /* les tenues fermées : par une médaille, par son nom d'Animone 2D, en les achetant */
            int oreilles = apIdx("oreilles"), bandeau = apIdx("bandeau"), bottes = apTenueTrouver("bas:Bottes"), kimono = apTenueTrouver("haut:Kimono");
            verifier(oreilles >= 0 && !apLibre(oreilles), "les oreilles de chat sont fermées au début");
            poserDrap("succes:tendresse"); verifier(apLibre(oreilles), "la médaille Tendresse ouvre les oreilles de chat (comme Animone 2D)");
            verifier(bottes >= 0 && APP[bottes].partie == AP_CHAUSSURES && kimono >= 0 && APP[kimono].verrou, "« bas:Bottes » = des chaussures en 3D ; le kimono est fermé");
            verifier(apTenueDonner("haut:Kimono") == kimono && apLibre(kimono), "une médaille qui donne le kimono l'ouvre");
            recettesCharger(); int rk = -1; for (int r = 0; r < NREC; r++) if (!strcmp(REC[r].id, "couture-magicien")) rk = r;
            verifier(rk >= 0 && !strcmp(recetteNom(&REC[rk]), "Tenue : Chapeau de magicien"), "la machine à coudre propose les tenues");
            if (rk >= 0) { int mag = apIdx("magicien"); for (int g = 0; g < REC[rk].ning; g++) sacAjouter(REC[rk].ing[g], REC[rk].q[g]);
                compGagner("couture", 100000); cuisiner(rk); verifier(mag >= 0 && apLibre(mag), "coudre le chapeau de magicien l'ajoute à la garde-robe"); }
            grOuvrir(); MN.sel = 2 * AP_CHAPEAU;
            snprintf(P.look.piece[AP_CHAPEAU], 24, "bandeau"); P.argent = 1000; memset(&IN, 0, sizeof IN); IN.a = 1; grPageMaj(0);
            verifier(apLibre(bandeau) && P.argent == 400, "le bandeau étoile s'achète 600 pièces");
            memset(&IN, 0, sizeof IN); IN.droite = 1; grPageMaj(0); verifier(lookPiece(&P.look, AP_CHAPEAU) == bandeau + 1, "droite : le chapeau suivant");
            MN.sel = 2 * AP_CHAPEAU + 1; unsigned c0 = lookCoul(&P.look, AP_CHAPEAU); IN.droite = 1; grPageMaj(0); verifier(lookCoul(&P.look, AP_CHAPEAU) != c0, "droite : la couleur suivante");
            memset(&IN, 0, sizeof IN);
            /* la tenue choisie, une couleur de peau ; gardée dans la sauvegarde, envoyée aux autres joueurs */
            snprintf(P.look.piece[AP_CHEVEUX], 24, "couettes"); snprintf(P.look.piece[AP_HAUT], 24, "robe-volants"); snprintf(P.look.piece[AP_BAS], 24, "-");
            snprintf(P.look.piece[AP_CHAUSSURES], 24, "bottes"); snprintf(P.look.piece[AP_CHAPEAU], 24, "magicien"); snprintf(P.look.piece[AP_ACCESSOIRE], 24, "lunettes");
            P.look.coul[AP_HAUT] = APC[AP_HAUT][6]; P.look.coul[AP_CHEVEUX] = APC[AP_CHEVEUX][3]; P.look.coul[AP_CHAPEAU] = APC[AP_CHAPEAU][3]; P.look.coul[AP_PEAU] = APC[AP_PEAU][2];
            MN.sel = 2 * AP_CHAPEAU; MN.premier = MN.sel - 3;
            { char *t = sauvegardeTexte(); copie = P; chargerTexte(t); free(t);
              verifier(!memcmp(&P.look, &copie.look, sizeof P.look), "l'apparence est gardée dans la sauvegarde"); P = copie; }
            { Look r, l2; char t1[400], t2[400]; lookResolu(&P.look, &r); lookTexte(&r, t1, sizeof t1); lookLire(&l2, t1); lookTexte(&l2, t2, sizeof t2);
              verifier(!strcmp(t1, t2) && strstr(t1, "chapeau:magicien:") && strstr(t1, "bas:-:"), "l'apparence envoyée aux autres joueurs se relit");
              const PersoM *pm = apMaillageDe(t1); verifier(pm && pm->c.n > 0, "un autre joueur se dessine avec son apparence"); }
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .4f) { capture("74a-mon-apparence"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) {       /* une autre tenue, la ligne d'une pièce fermée */
            snprintf(P.look.piece[AP_CHEVEUX], 24, "petard"); snprintf(P.look.piece[AP_HAUT], 24, "cape"); oterDrap("tenue:cape"); oterDrap("succes:heros");
            snprintf(P.look.piece[AP_BAS], 24, "pantalon-large"); snprintf(P.look.piece[AP_CHAUSSURES], 24, "baskets");
            snprintf(P.look.piece[AP_CHAPEAU], 24, "casque"); snprintf(P.look.piece[AP_ACCESSOIRE], 24, "echarpe");
            P.look.coul[AP_HAUT] = APC[AP_HAUT][2]; P.look.coul[AP_CHEVEUX] = APC[AP_CHEVEUX][1]; P.look.coul[AP_PEAU] = APC[AP_PEAU][4]; P.look.coul[AP_ACCESSOIRE] = APC[AP_ACCESSOIRE][1];
            MN.sel = 2 * AP_HAUT; MN.premier = 0; GR.dos = 1; MN.msgT = 0;
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .4f) { capture("74b-piece-fermee"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) {
            memset(&IN, 0, sizeof IN); IN.b = 1; grPageMaj(1); memset(&IN, 0, sizeof IN);
            verifier(MN.page == PG_MENU && lookPiece(&P.look, AP_HAUT) != apIdx("cape"), "en sortant, la cape fermée n'est pas gardée");
            MN.page = PG_AUCUNE;
            mondeEntrer("bourg-trefle", 32.5f, 11.5f); M.angle = 0; M.camAngle = PI; CAMERA.cran = 0; atCamLibre();
            ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .6f) { capture("74c-heros-habille"); ATH.phase = 6; break; }
        if (ATH.phase == 6) { P = garde; heureForcee = -1; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 67: { /* les hauteurs du sol (atelier → Cartes, demande de steve) : chaque chiffre = un cran de 30 cm, plus seulement 0, 1 et 2 */
        verifier(hauteurNiv(1) == 0 && fabsf(hauteurNiv(2) - .3f) < 1e-4f && fabsf(hauteurNiv(3) - .6f) < 1e-4f && fabsf(hauteurNiv(9) - 2.4f) < 1e-4f && hauteurNiv(0) < 0,
                 "hauteurs : 1 = le sol, puis 30 cm par cran jusqu'à 9");
        int cx = -1, cz = -1;
        for (int z = 2; z < C.H - 2 && cx < 0; z++) for (int x = 2; x < C.L - 2; x++) if (!C.bloque[z][x] && C.niv[z][x] == 1) { cx = x; cz = z; break; }
        verifier(cx >= 0, "une case libre au sol");
        if (cx >= 0) {
            signed char avant = C.niv[cz][cx];
            C.niv[cz][cx] = 2; verifier(!caseMur(cx, cz, 0), "un cran (30 cm) : une marche qu'on monte à pied");
            C.niv[cz][cx] = 3; verifier(caseMur(cx, cz, 0) && !caseMur(cx, cz, hauteurNiv(2)), "deux crans d'un coup : une falaise ; depuis une marche, on monte");
            C.niv[cz][cx] = 6; verifier(fabsf(hauteurSol(cx + .5f, cz + .5f) - 1.5f) < 1e-4f, "le sol d'une case à 6 est à 1,50 m");
            C.niv[cz][cx] = avant;
        }
        suivante(); break; }
    case 68: { /* l'apparence des habitants (atelier → Habitants, pnj3d.json) : par habitant ("<carte>:<id>") et par nom */
        if (ATH.phase == 0) {
            heureForcee = 14; M.infoT = 0;
            C.id[0] = 0; mondeEntrer("bourg-trefle", 26.5f, 16.5f);
            int mr = habitantId(4), n0 = 0, tous = 1;      /* ceux de la carte (pas ceux que le jeu ajoute : joueurs de cartes, marchands, fantômes) */
            for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PNJ && C.pnj[i].id < 90000 && !C.pnj[i].role[0] && !C.pnj[i].pm.c.vbo) tous = 0;
            verifier(tous, "chaque habitant a un corps et des jambes");
            { int seuls = 1, tetes = 0; static Look ls[MAX_PNJ];       /* de vrais personnages (tools/habitants3d.py ; steve, 2026-12-24) : pas deux avec la même tête et les mêmes vêtements, la couleur ne compte pas */
              for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; ls[i].taille = -1; if (h->sorte != HB_PNJ || h->id >= 90000 || h->role[0]) continue;
                  if (!pnjLookTexte(C.id, h->id, h->nom)[0]) continue;       /* (un figurant que le jeu ajoute, sans tenue à lui) */
                  pnjLook(h, "#6b3b1f", "#4f7d3c", &ls[i]); if (ls[i].taille < 0) ls[i].taille = 0; tetes++;
                  for (int k = 0; k < i; k++) if (ls[k].taille >= 0) { int pareil = 1; for (int p = AP_CHEVEUX; p < AP_N; p++) if (p != AP_CHAUSSURES && lookPiece(&ls[i], p) != lookPiece(&ls[k], p)) pareil = 0;
                      if (pareil) { seuls = 0; SDL_Log("[test] %s et %s sont habillés pareil", C.pnj[k].nom, h->nom); } } }
              SDL_Log("[test] %d habitants de Bourg-Trèfle comparés", tetes); verifier(seuls && tetes >= 4, "pas deux habitants de Bourg-Trèfle avec la même tête et les mêmes vêtements");
              verifier(pnjLookTexte("", -1, "Champion des cartes@bourg-trefle")[0] && strcmp(pnjLookTexte("", -1, "Champion des cartes@bourg-trefle"), pnjLookTexte("", -1, "Champion des cartes@port-bleu")), "chaque champion des cartes a son apparence"); }
            if (mr >= 0) n0 = C.pnj[mr].pm.c.n;
            /* ce qu'écrirait l'atelier : Mamie Rose (bourg-trefle:4) en robe et chapeau de paille ; tous les « Archiviste Eloi » à lunettes */
            if (PNJ_J) cJSON_Delete(PNJ_J);
            PNJ_J = cJSON_Parse("{\"habitants\":{\"bourg-trefle:4\":\"peau::e0a87a,cheveux:chignon:e2e2e6,haut:robe:b49bff,bas:-:3d4f7a,chaussures:sandales:6b4426,chapeau:paille:d9c08a,accessoire:echarpe:e5544b\"},"
                                "\"noms\":{\"Archiviste Eloi\":\"cheveux:carre:4a3328,haut:veste:3b4b6b,bas:pantalon:2f3a4a,chaussures:bottes:2f3a4a,chapeau:haut-de-forme:2a2a33,accessoire:lunettes:2a2a33\"}}");
            PNJ_LU = 1;
            C.id[0] = 0; mondeEntrer("bourg-trefle", 28.3f, 16.6f);
            mr = habitantId(4); int el = habitantId(31);
            verifier(mr >= 0 && C.pnj[mr].pm.c.n != n0 && C.pnj[mr].pm.c.vbo, "Mamie Rose a l'apparence choisie dans l'atelier");
            { Look l; pnjLook(&C.pnj[mr], "#000000", "#000000", &l); verifier(lookPiece(&l, AP_CHAPEAU) == apIdx("paille") && lookPiece(&l, AP_BAS) < 0, "son chapeau de paille, sans bas (robe)"); }
            { Look l; verifier(el >= 0, "l'Archiviste Eloi est là"); if (el >= 0) { pnjLook(&C.pnj[el], "#000000", "#000000", &l);
              verifier(lookPiece(&l, AP_ACCESSOIRE) == apIdx("lunettes"), "l'apparence par le nom : l'Archiviste Eloi a ses lunettes"); } }
            { Habitant h; memset(&h, 0, sizeof h); snprintf(h.nom, sizeof h.nom, "Archiviste Eloi"); h.id = 999; h.corps = construirePerso(couleurHex("#000000"), couleurHex("#000000"));
              pnjSiNomme(&h, NULL); verifier(h.pm.c.vbo != 0, "un habitant ajouté par le jeu prend l'apparence de son nom"); liberer(&h.corps); persoLiberer(&h.pm); }
            M.angle = PI; M.camAngle = PI; CAMERA.cran = 0; atCamLibre();
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .6f) { capture("75-habitants"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { if (PNJ_J) cJSON_Delete(PNJ_J); PNJ_J = NULL; PNJ_LU = 0; heureForcee = -1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 69: { /* l'éditeur de cartes (atelier, demande de steve) : décors tournés, habitants qui marchent au hasard ou suivent un trajet, qui donnent un objet */
        mondeEntrer("bourg-trefle", 32.5f, 11.5f);
        {   /* collisions à la forme des modèles (steve) : on tourne autour du lampadaire (28, 13) ; on bute contre son poteau */
            int lx = 28, lz = 13, n = COLNB[lz][lx]; float r = 1;
            for (int k = COLDEB[lz][lx]; k < COLDEB[lz][lx] + n; k++) r = fminf(r, COLF[k].rond ? COLF[k].ex : 1);
            verifier(C.bloque[lz][lx] == 3 && n >= 1 && r < .15f, "le lampadaire ne bloque que son poteau");
            float x = lx - .1f, z = lz + .5f; physDeplacer(&x, &z, 1.2f, 0, .24f);
            verifier(x > lx + .15f && x < lx + .3f, "on bute contre le poteau");
            x = lx - .1f; z = lz + .15f; physDeplacer(&x, &z, 1.2f, 0, .24f);
            verifier(x > lx + 1 && fabsf(z - (lz + .15f)) < .02f, "on passe à côté du poteau, dans sa case");
            int dehors = 0, tot = 0; char quoi[64] = "";
            for (int cz = 0; cz < C.H; cz++) for (int cx = 0; cx < C.L; cx++) if (C.bloque[cz][cx] == 3)
                for (int k = COLDEB[cz][cx]; k < COLDEB[cz][cx] + COLNB[cz][cx]; k++) { const ColForme *f = &COLF[k]; tot++;
                    float e = f->rond ? f->ex : fabsf(f->ux) * f->ex + fabsf(f->uz) * f->ez, ez = f->rond ? f->ex : fabsf(f->uz) * f->ex + fabsf(f->ux) * f->ez;
                    if (f->cx - e < cx - .2f || f->cx + e > cx + 1.2f || f->cz - ez < cz - .2f || f->cz + ez > cz + 1.2f) { dehors++; snprintf(quoi, sizeof quoi, "%d,%d", cx, cz); } }
            SDL_Log("[test] %d empreintes à Bourg-Trèfle, %d débordent (%s)", tot, dehors, quoi);
            verifier(tot > 10 && dehors == 0, "les empreintes restent dans leur case");
        }
        { Constr c1 = {0}, c2 = {0};      /* « angle » d'un décor : DECOR_ANGLE remplace le hasard de « tourner » */
          DECOR_ANGLE = 0; decorJSONDessiner(&c1, "barriere", v3(5.5f, 0, 5.5f), 5, 5, 1);
          DECOR_ANGLE = PI / 2; decorJSONDessiner(&c2, "barriere", v3(5.5f, 0, 5.5f), 5, 5, 1); DECOR_ANGLE = DECOR_SANS_ANGLE;
          verifier(c1.n > 0 && c1.n == c2.n && (fabsf(c1.v[0] - c2.v[0]) > 1e-3f || fabsf(c1.v[2] - c2.v[2]) > 1e-3f), "un décor tourné dans l'atelier est dessiné tourné");
          free(c1.v); free(c2.v); }
        { Constr c1 = {0}, c2 = {0};      /* un décor dessiné en C (pas dans decors3d.json) : ses sommets sont tournés (cTourner) */
          decorPiece(&c1, "decor-inconnu-essai", 5, 5, NULL);
          DECOR_ANGLE = PI / 4; decorPiece(&c2, "decor-inconnu-essai", 5, 5, NULL); DECOR_ANGLE = DECOR_SANS_ANGLE;
          int diff = 0; for (int i = 0; i < c1.n && i < c2.n; i++) if (fabsf(c1.v[i * VF] - c2.v[i * VF]) > 1e-3f) diff = 1;
          verifier(c1.n > 0 && c1.n == c2.n && diff, "un décor dessiné en C est tourné aussi");
          free(c1.v); free(c2.v); }
        Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PNJ && C.pnj[i].id < 90000 && !C.pnj[i].role[0] && !C.pnj[i].cache) { h = &C.pnj[i]; break; }
        verifier(h != NULL, "un habitant ordinaire à Bourg-Trèfle");
        if (h) {
            float gx = M.x, gz = M.z; M.x = 1.5f; M.z = 1.5f; M.nlignes = 0;     /* le joueur loin de lui */
            float x0 = h->x, z0 = h->z;
            h->action = PA_HASARD; h->zone = 2; h->attT = 0; h->rx0 = (int)x0; h->rz0 = (int)z0;
            int bouge = 0, dedans = 1;
            for (int k = 0; k < 900; k++) { habitantAgir(h, 1.f / 30); if (fabsf(h->x - x0) + fabsf(h->z - z0) > .5f) bouge = 1;
                if (fabsf(floorf(h->x) - h->rx0) > 2 || fabsf(floorf(h->z) - h->rz0) > 2) dedans = 0; }
            verifier(bouge && dedans, "« marche au hasard » : il bouge sans aller plus loin que son rayon");
            /* un trajet : il arrive au point demandé */
            h->x = x0; h->z = z0; h->enRoute = 0; h->action = PA_TRAJET; h->npts = 2; h->ipt = 0; h->sens = 1; h->boucle = 1; h->attT = 0;
            h->pts[0][0] = (signed char)x0; h->pts[0][1] = (signed char)z0; int ax = -1, az = -1;
            for (int d = 3; d >= 1 && ax < 0; d--) for (int s = -1; s <= 1 && ax < 0; s += 2) {
                int cx = (int)x0 + s * d, ok = 1; for (int q = 1; q <= d; q++) if (!pnjCaseLibre(h, (int)x0 + s * q, (int)z0)) ok = 0;
                if (ok) { ax = cx; az = (int)z0; } }
            verifier(ax >= 0, "une case libre sur sa ligne pour le trajet");
            if (ax >= 0) { h->pts[1][0] = (signed char)ax; h->pts[1][1] = (signed char)az; int arrive = 0;
                for (int k = 0; k < 600 && !arrive; k++) { habitantAgir(h, 1.f / 30); if ((int)floorf(h->x) == ax && (int)floorf(h->z) == az) arrive = 1; }
                verifier(arrive, "« suit un trajet » : il marche jusqu'au point suivant"); }
            M.x = h->x + .5f; M.z = h->z; float xa = h->x; habitantAgir(h, .5f);
            verifier(h->x == xa, "il s'arrête quand le joueur est tout près");
            h->action = PA_IMMOBILE; h->x = x0; h->z = z0; h->enRoute = 0; M.x = gx; M.z = gz;
            /* « donne un objet » : une fois */
            snprintf(h->cadeau, sizeof h->cadeau, "baie-douce"); h->cadeauN = 2; free(h->repl); h->repl = NULL;
            char k[80]; cleObjet(h, "cadeau", k, sizeof k); oterDrap(k);
            int avant = sacCompte("baie-douce"); histoireParler(h); int apres = sacCompte("baie-douce"); M.nlignes = 0; M.apresLignes = NULL;
            histoireParler(h); M.nlignes = 0; M.apresLignes = NULL;
            verifier(apres == avant + 2 && sacCompte("baie-douce") == apres, "« donne un objet » : deux baies, une seule fois");
            donner("baie-douce", -2); oterDrap(k); M.nlignes = 0; h->cadeau[0] = 0;
        }
        C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); M.nlignes = 0;
        suivante(); break; }
    case 70: { /* le corps de base et le visage (admin → Personnages : corps, visage, yeux, nez, joues), pour le héros et les habitants */
        static Partie garde;
        if (ATH.phase == 0) {
            garde = P; heureForcee = 14; M.infoT = 0; apCharger();
            int np[AP_N] = {0}; for (int i = 0; i < APN; i++) np[APP[i].partie]++;
            verifier(AP_CORPS && cJSON_GetArraySize(AP_CORPS) >= 4, "apparence3d.json : le corps de base (pièce « corps »)");
            verifier(AP_AVEC_VISAGE && np[AP_VISAGE] >= 4 && np[AP_YEUX] >= 4 && np[AP_NEZ] >= 3 && np[AP_JOUES] >= 3, "des visages, des yeux, des nez et des joues");
            memset(&P.look, 0, sizeof P.look);
            verifier(lookPiece(&P.look, AP_VISAGE) == apIdx("rond") && lookPiece(&P.look, AP_YEUX) == apIdx("ronds") && lookPiece(&P.look, AP_NEZ) < 0
                     && lookPiece(&P.look, AP_JOUES) == apIdx("roses"), "au départ : visage rond, yeux ronds, pas de nez, des rougeurs (comme avant)");
            joueurMaillage(); int n0 = JOUEUR.c.n;
            snprintf(P.look.piece[AP_NEZ], 24, "nez-rond"); joueurMaillage(); verifier(JOUEUR.c.n > n0, "un nez rond : le héros change");
            int n1 = JOUEUR.c.n; snprintf(P.look.piece[AP_JOUES], 24, "rousseur"); P.look.coul[AP_JOUES] = APC[AP_JOUES][4];
            joueurMaillage(); verifier(JOUEUR.c.n != n1, "des taches de rousseur");
            snprintf(P.look.piece[AP_YEUX], 24, "grands"); P.look.coul[AP_YEUX] = APC[AP_YEUX][1]; snprintf(P.look.piece[AP_VISAGE], 24, "menton");
            snprintf(P.look.piece[AP_CHEVEUX], 24, "couettes"); P.look.coul[AP_CHEVEUX] = APC[AP_CHEVEUX][3];
            { Look r, l2; char t1[400], t2[400]; lookResolu(&P.look, &r); lookTexte(&r, t1, sizeof t1); lookLire(&l2, t1); lookTexte(&l2, t2, sizeof t2);
              verifier(!strcmp(t1, t2) && strstr(t1, "yeux:grands:") && strstr(t1, "nez:nez-rond:"), "le visage part avec l'apparence (autres joueurs, habitants)"); }
            { Habitant h; memset(&h, 0, sizeof h); snprintf(h.nom, sizeof h.nom, "Essai"); pnjApparence(&h, "#6b3b1f", "#4f7d3c");
              Look l; pnjLook(&h, "#6b3b1f", "#4f7d3c", &l); verifier(h.pm.c.vbo && lookPiece(&l, AP_YEUX) == apIdx("ronds"), "un habitant a le visage de départ");
              liberer(&h.corps); persoLiberer(&h.pm); }
            grOuvrir(); MN.sel = 2 * AP_YEUX; MN.premier = 0;
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .4f) { capture("76-visage"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { MN.page = PG_AUCUNE; P = garde; heureForcee = -1; ATH.phase = 0; suivante(); }
        break; }
    case 71: { /* la taille des personnages (Mon apparence → Taille, atelier → Habitants) et les bras qui bougent en marchant */
        static Partie garde;
        if (ATH.phase == 0) {
            garde = P; heureForcee = 14; M.infoT = 0; apCharger();
            { Look l; memset(&l, 0, sizeof l); char t[600]; lookTexte(&l, t, sizeof t);
              verifier(lookEchelle(&l) == 1 && !strstr(t, "taille"), "sans taille : 100 %, rien de plus dans le texte");
              lookLire(&l, "peau::e0a87a,taille:65"); lookTexte(&l, t, sizeof t);
              verifier(fabsf(lookEchelle(&l) - .65f) < 1e-3f && strstr(t, "taille:65"), "taille:65 : un enfant (lu et réécrit)");
              lookLire(&l, "taille:10"); verifier(lookTaillePct(&l) == AP_TAILLE_MIN, "une taille trop petite est ramenée au minimum"); }
            memset(&P.look, 0, sizeof P.look);
            grOuvrir(); MN.sel = GR_TAILLE; memset(&IN, 0, sizeof IN); IN.gauche = 1; grPageMaj(0); memset(&IN, 0, sizeof IN);
            verifier(lookTaillePct(&P.look) == 95, "Mon apparence → Taille : gauche = 5 % de moins");
            joueurMaillage(); verifier(fabsf(JOUEUR.e - .95f) < 1e-3f, "le héros est dessiné plus petit");
            {   /* le squelette : en marchant, le genou et le coude plient ; le pied le plus bas reste au sol */
                PersoM m = JOUEUR; float a[OSP_N * 12], b[OSP_N * 12]; int plie = 0, coude = 0; m.pas = m.course = m.assis = 0; persoPose(&m, 1, a);
                m.pas = 1; for (int k = 0; k < 12; k++) { m.phase = k * .52f; persoPose(&m, 1, b);
                    if (fabsf(b[OSP_MOLLET * 12 + 6] - b[OSP_CUISSE * 12 + 6]) > .4f) plie++;
                    if (fabsf(b[OSP_AVBRAS * 12 + 6] - b[OSP_BRAS * 12 + 6]) > .15f) coude++; }
                verifier(plie >= 3 && coude >= 3 && fabsf(a[OSP_MOLLET * 12 + 6] - a[OSP_CUISSE * 12 + 6]) < .1f, "en marchant, les genoux et les coudes plient ; au repos, les jambes sont droites"); }
            MN.page = PG_AUCUNE; P.look.taille = 0;
            if (PNJ_J) cJSON_Delete(PNJ_J);
            PNJ_J = cJSON_Parse("{\"habitants\":{\"bourg-trefle:4\":\"cheveux:couettes:e5b94a,haut:t-shirt:e5544b,bas:short:3d4f7a,taille:62\"}}"); PNJ_LU = 1;
            C.id[0] = 0; mondeEntrer("bourg-trefle", 28.3f, 16.6f);
            int mr = habitantId(4);
            verifier(mr >= 0 && fabsf(C.pnj[mr].pm.e - .62f) < 1e-3f && C.pnj[mr].pm.c.n > 0, "un habitant enfant (taille 62 %, atelier → Habitants)");
            if (mr >= 0) atDevant(&C.pnj[mr]);
            CAMERA.cran = 0; atCamLibre();
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1) {         /* marcher vers l'enfant (il bloque) : les jambes et les bras bougent sur place */
            float d = M.angle - M.camAngle; IN.mx = sinf(d); IN.my = cosf(d);    /* droit devant (le sens de monde.h) */
            if (AT.t > .45f) { verifier(M.marche > 0, "le héros marche"); capture("77-taille-bras"); ATH.phase = 2; }
            break; }
        if (ATH.phase == 2) { if (PNJ_J) cJSON_Delete(PNJ_J); PNJ_J = NULL; PNJ_LU = 0; P = garde; heureForcee = -1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 72: { /* les textures (admin → Modèles 3D → Textures, demande de steve) : l'atlas, les formes texturées, les .glb importés */
        if (ATH.phase == 0) {
            int bois = texTuile("bois"), brique = texTuile("brique");
            verifier(bois >= 0 && brique >= 0 && bois != brique && texTuile("bois") == bois, "textures/bois.png et brique.png : une case de l'atlas chacune");
            verifier(texTuile("texture-qui-n-existe-pas") < 0, "une texture absente : pas de case (la forme garde sa couleur)");
            cJSON *m = cJSON_Parse("{\"formes\":[{\"forme\":\"boite\",\"pos\":[0,0.5,0],\"taille\":[0.5,0.5,0.5],\"couleur\":\"#ffffff\",\"texture\":\"bois\",\"rep\":2},"
                                   "{\"forme\":\"sphere\",\"pos\":[0,1.5,0],\"taille\":[0.2,0.2,0.2],\"couleur\":\"#ff0000\"}]}");
            Constr c = {0}; MB = m4id(); meubleFormes(&c, m); cJSON_Delete(m);
            int texOk = 1, sansOk = 1; float umax = 0;
            for (int k = 0; k < c.n; k++) { float *d = c.v + (size_t)k * VF;
                if (d[1] < 1.1f) { if ((int)d[12] != bois) texOk = 0; umax = fmaxf(umax, d[10]); } else if (d[12] > -.5f) sansOk = 0; }
            verifier(c.n == 36 + 8 * 5 * 2 * 3 - 8 * 2 * 3 && texOk && fabsf(umax - 2) < 1e-3f, "une boîte en bois : texture sur chaque sommet, répétée 2 fois par mètre");
            verifier(sansOk && CTEX < -.5f, "la forme suivante, sans texture, reste en couleur");
            free(c.v);
            Constr g = {0}; char gl[64]; snprintf(gl, sizeof gl, "animones3d/%s.glb", ESP[0].id);
            verifier(glbAjouter(&g, gl, m4trans(v3(3, 0, 3))) > 0 && g.n > 0 && g.v[0] > 2, "un modèle .glb ajouté comme décor (placé, tourné)");
            free(g.v);
            /* un .glb exporté de Blender (tools/glb_essai.py, posé sur le « NAS » par test_pc.sh) : nœud tourné, image dans le .glb */
            int nasAvant = CONTENU_NAS; CONTENU_NAS = 1; Constr b = {0};
            int tb = glbAjouter(&b, "decors3d/essai-blender.glb", m4id()); CONTENU_NAS = nasAvant;
            if (tb > 0) {
                float ymin = 1e9f, ymax = -1e9f; int tx = 1;
                for (int k = 0; k < b.n; k++) { float *d = b.v + (size_t)k * VF; ymin = fminf(ymin, d[1]); ymax = fmaxf(ymax, d[1]); if (d[12] < 0) tx = 0; }
                verifier(tb == 12 && fabsf(ymin) < 1e-3f && fabsf(ymax - 1.2f) < 1e-3f && tx, "un .glb de Blender : 12 triangles, nœud agrandi (1,2 m de haut), texture de son image");
            } else verifier(0, "un .glb de Blender : decors3d/essai-blender.glb lu (tools/test_pc.sh le prépare)");
            free(b.v);
            /* un .glb téléchargé par la page d'admin (« Télécharger pour Blender », glbExporter de formes3d.js) : le cube texturé
               importé + une boîte en briques ; matériaux baseColorFactor + image dans le .glb, sommets partagés, sans normales */
            CONTENU_NAS = 1; Constr x = {0};
            int tx2 = glbAjouter(&x, "decors3d/telecharge-admin.glb", m4id()); CONTENU_NAS = nasAvant;
            { float ymax = -1e9f; int toutTex = tx2 > 0;
              for (int k = 0; k < x.n; k++) { float *d = x.v + (size_t)k * VF; ymax = fmaxf(ymax, d[1]); if (d[12] < 0) toutTex = 0; }
              verifier(tx2 == 24 && fabsf(ymax - 1.2f) < 1e-3f && toutTex, "un .glb de « Télécharger pour Blender » : relu par le jeu (24 triangles, textures)"); }
            free(x.v);
            /* un Animone passé par Blender (pourBlender / depuisBlender de gen_animone3d.py ; tools/essais/animone-blender.glb = trefflin
               importé puis exporté par Blender 5.3) : mêmes triangles, mêmes os, ses 12 animations, les os aux mêmes places en marchant */
            { Modele a, bl; int ta = modeleCharger("animones3d/trefflin.glb", &a);
              CONTENU_NAS = 1; int tbl = modeleCharger("animones3d/essai-blender.glb", &bl); CONTENU_NAS = nasAvant;
              float ecart = 0; int memes = ta > 0 && tbl == ta && bl.nos == a.nos && bl.peau && !strcmp(bl.famille, "bipede") && bl.nanims >= 12;
              const char *noms[] = {"marche", "attaque-physique", "ko"};
              for (int k = 0; memes && k < 3; k++) {
                  Pose pa, pb; float l[OS_MAX * 12]; M4 ga[OS_MAX], gb[OS_MAX];
                  int ia = modeleAnimIdx(&a, noms[k]), ib = modeleAnimIdx(&bl, noms[k]);
                  if (ia < 0 || ib < 0) { memes = 0; break; }
                  animPose(&a, ia, .3f, &pa); poseMatrices(&a, &pa, l, ga);
                  animPose(&bl, ib, .3f, &pb); poseMatrices(&bl, &pb, l, gb);
                  for (int o = 0; o < a.nos; o++) { int ob = osIdx(&bl, a.os[o].nom); if (ob < 0) { memes = 0; break; }
                      for (int c = 0; c < 16; c++) ecart = fmaxf(ecart, fabsf(ga[o].m[c] - gb[ob].m[c])); }
              }
              verifier(memes && ecart < 2e-2f, "un Animone passé par Blender : mêmes triangles, os et animations (les os aux mêmes places)");
              if (!memes || ecart >= 2e-2f) SDL_Log("  Blender : %d / %d triangles, %d / %d os, %d animations, famille %s, écart %.4f", ta, tbl, a.nos, bl.nos, bl.nanims, bl.famille, ecart);
              modeleLiberer(&a); modeleLiberer(&bl); }
            size_t n = 0; unsigned char *png = (unsigned char *)lireContenu("textures/tuiles.png", &n);
            int t = png ? texTuilePNG("essai.glb#0", png, n) : -1; free(png);
            verifier(t >= 0 && t != bois && texTuilePNG("essai.glb#0", NULL, 0) == t, "une image dans un .glb : rangée dans l'atlas une seule fois");
            /* la maison de Bourg-Trèfle en briques et en tuiles (ce que ferait la page d'admin) */
            cJSON *d; cJSON_ArrayForEach(d, cJSON_GetObjectItem(decorJSON("arbre") ? DECORS_J : NULL, "decors")) if (!strcmp(jstr(d, "nom", ""), "maison")) {
                int i = 0; cJSON *f; cJSON_ArrayForEach(f, cJSON_GetObjectItem(d, "formes")) {
                    if (i == 1) cJSON_AddStringToObject(f, "texture", "brique");
                    if (i == 10) { cJSON_AddStringToObject(f, "texture", "tuiles"); cJSON_ReplaceItemInObject(f, "couleur", cJSON_CreateString("#ffffff")); }
                    i++; } }
            heureForcee = 14; M.infoT = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 12.8f);
            M.angle = PI; M.camAngle = PI; CAMERA.cran = 0; atCamLibre();
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .6f) { capture("78-textures"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { cJSON_Delete(DECORS_J); DECORS_J = NULL; DECORS_LU = 0; heureForcee = -1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f);
            ATH.phase = 0; suivante(); }
        break; }
    case 73: { /* peindre sur les modèles (admin → Modèles 3D → Peindre sur le modèle, demande de steve 2026-12-15) : chaque face d'une
                  forme a sa place dans l'image peinte du modèle (« peinture », « ilots ») ; tools/peinture_essai.py prépare l'image et un .glb */
        if (ATH.phase == 0) {
            int nasAvant = CONTENU_NAS; CONTENU_NAS = 1;
            int tp = texTuile("peintures/essai.png");
            verifier(tp >= 256, "l'image peinte (256 x 256) : une grande case de l'atlas");
            /* le dépliage de l'essai : la face k de la forme i dans la case (i * 8 + k) % 64 de 32 x 32 (comme tools/peinture_essai.py) */
            const char *mod = "[{\"forme\":\"boite\",\"pos\":[0,0.3,0],\"taille\":[0.3,0.3,0.3],\"couleur\":\"#ff0000\",\"peinture\":\"peintures/essai.png\","
                              "\"ilots\":[[0,0,32,32],[32,0,32,32],[64,0,32,32],[96,0,32,32],[128,0,32,32],[160,0,32,32]]},"
                              "{\"forme\":\"sphere\",\"pos\":[0,0.85,0],\"taille\":[0.25,0.25,0.25],\"couleur\":\"#00ff00\",\"peinture\":\"peintures/essai.png\","
                              "\"ilots\":[[0,32,32,32],[32,32,32,32],[64,32,32,32],[96,32,32,32],[128,32,32,32],[160,32,32,32]]}]";
            cJSON *m = cJSON_Parse(mod); Constr c = {0}; construireModele(&c, m, m4id());
            int blanc = 1, tuile = 1, dedans = 1, faces = 0;
            for (int k = 0; k < c.n; k++) { float *d = c.v + (size_t)k * VF;
                if (d[6] < .999f || d[7] < .999f || d[8] < .999f) blanc = 0;
                if ((int)d[12] != tp) tuile = 0;
                float px = d[10] * PEINT_N, py = d[11] * PEINT_N; int cx = (int)(px / 32), cy = (int)(py / 32);
                if (px - cx * 32 < .49f || px - cx * 32 > 31.51f || py - cy * 32 < .49f || py - cy * 32 > 31.51f) dedans = 0;
                if (d[1] < .61f && cy == 0) faces |= 1 << cx; }
            verifier(c.n > 0 && blanc && tuile && dedans && faces == 63, "une boîte et une sphère peintes : chaque face dans sa place de l'image, couleur blanche (elle est dans l'image)");
            /* le même modèle fait par tools/gen_animone3d.py (un .glb) : les mêmes sommets, les mêmes coordonnées dans l'image */
            Constr g = {0}; int tg = glbAjouter(&g, "animones3d/essai-peint.glb", m4id());
            float ecart = tg > 0 && g.n == c.n ? 0 : 1e9f;     /* (le .glb arrondit u, v à 4 décimales : 0,013 point au plus) */ int tuileG = 1;
            for (int k = 0; k < g.n && k < c.n && ecart < 1; k++) { float *a = c.v + (size_t)k * VF, *b = g.v + (size_t)k * VF;
                for (int e = 0; e < 3; e++) ecart = fmaxf(ecart, fabsf(a[e] - b[e]));
                ecart = fmaxf(ecart, fabsf(a[10] - b[10]) * PEINT_N); ecart = fmaxf(ecart, fabsf(a[11] - b[11]) * PEINT_N);
                if ((int)b[12] != tp) tuileG = 0; }
            if (ecart >= .05f || !tuileG) { SDL_Log("[test] glb peint : %d triangles, %d / %d sommets, écart %.4f, case %d / %d", tg, g.n, c.n, ecart, g.n ? (int)g.v[12] : -9, tp);
                for (int k = 0; k < 3 && k < g.n && k < c.n; k++) { float *a = c.v + (size_t)k * VF, *b = g.v + (size_t)k * VF;
                    SDL_Log("[test]   %d : jeu %.3f %.3f %.3f (%.4f %.4f) / glb %.3f %.3f %.3f (%.4f %.4f)", k, a[0], a[1], a[2], a[10], a[11], b[0], b[1], b[2], b[10], b[11]); } }
            verifier(ecart < .05f && tuileG, "le .glb du générateur : les mêmes faces au même endroit de l'image que le jeu");
            free(c.v); free(g.v);
            /* une forme sans place pour une face (null) : cette face garde sa couleur */
            cJSON_ReplaceItemInArray(cJSON_GetObjectItem(cJSON_GetArrayItem(m, 0), "ilots"), 0, cJSON_CreateNull());
            Constr h = {0}; construireModele(&h, m, m4id()); int sans = 0;
            for (int k = 0; k < h.n; k++) if (h.v[(size_t)k * VF + 12] < -.5f && h.v[(size_t)k * VF + 6] > .99f && h.v[(size_t)k * VF + 7] < .01f) sans++;
            verifier(sans == 6, "une face sans place : sa couleur, sans image");
            free(h.v); cJSON_Delete(m);
            /* un personnage : une couleur du joueur (« teinte ») teinte l'image */
            cJSON *f = cJSON_Parse("{\"forme\":\"boite\",\"couleur\":\"teinte\",\"peinture\":\"peintures/essai.png\",\"ilots\":[[0,0,32,32]]}");
            texForme(f); verifier(CPEINT == tp && !CPBLANC, "une pièce de personnage peinte en « teinte » : la couleur du joueur reste"); texFin(); cJSON_Delete(f);
            verifier(CPEINT < -.5f, "après la forme peinte : plus de peinture");
            /* la maison de Bourg-Trèfle peinte (ce que ferait la page d'admin) */
            cJSON *d; cJSON_ArrayForEach(d, cJSON_GetObjectItem(decorJSON("arbre") ? DECORS_J : NULL, "decors")) if (!strcmp(jstr(d, "nom", ""), "maison")) {
                int i = 0; cJSON *fo; cJSON_ArrayForEach(fo, cJSON_GetObjectItem(d, "formes")) {
                    cJSON *il = cJSON_CreateArray();
                    for (int k = 0; k < 6; k++) { int cc = (i * 8 + k) % 64; int r[4] = {(cc % 8) * 32, (cc / 8) * 32, 32, 32}; cJSON_AddItemToArray(il, cJSON_CreateIntArray(r, 4)); }
                    cJSON_AddItemToObject(fo, "ilots", il); cJSON_AddStringToObject(fo, "peinture", "peintures/essai.png"); i++; } }
            CONTENU_NAS = nasAvant;
            heureForcee = 14; M.infoT = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 12.8f);
            M.angle = PI; M.camAngle = PI; CAMERA.cran = 0; atCamLibre();
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .6f) { capture("79-peinture"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { cJSON_Delete(DECORS_J); DECORS_J = NULL; DECORS_LU = 0; heureForcee = -1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f);
            ATH.phase = 0; suivante(); }
        break; }
    case 74: { /* les variantes (demande de steve, 2026-12-15) : un style de meuble ou une variante de décor a son propre modèle et ses textures */
        static Partie garde;
        if (ATH.phase == 0) {
            cJSON *lit = meubleJSON("lit");
            verifier(lit && !meubleAVariante("lit", 1), "le lit de Noël : sans variante, le modèle de base teinté");
            cJSON *va = cJSON_Parse("[{\"id\":\"noel\",\"formes\":[{\"forme\":\"boite\",\"pos\":[0,0.3,0],\"taille\":[0.35,0.3,0.45],\"couleur\":\"#ffffff\",\"texture\":\"brique\"},"
                                    "{\"forme\":\"cone\",\"pos\":[0,0.6,-0.35],\"taille\":[0.15,0.5,0.15],\"couleur\":\"#2f8a3c\"}]}]");
            cJSON *vd0 = cJSON_GetObjectItem(lit, "variantes");      /* (le lit a déjà ses styles : cottage, forêt… ; Noël s'y ajoute) */
            if (vd0) { cJSON_AddItemToArray(vd0, cJSON_DetachItemFromArray(va, 0)); cJSON_Delete(va); } else cJSON_AddItemToObject(lit, "variantes", va);
            verifier(meubleAVariante("lit", 1) && !meubleAVariante("lit", 2), "« variantes » : le style noel a son propre modèle, pas le style asie");
            Constr a = {0}, b = {0};
            mobilier(&a, "lit", v3(0, 0, 0), 1, 0, 3, 3);
            MEUBLE_VARIANTE = "noel"; mobilier(&b, "lit", v3(0, 0, 0), 1, 0, 3, 3); MEUBLE_VARIANTE = NULL;
            int brique = texTuile("brique"), tex = 0; for (int k = 0; k < b.n; k++) tex += (int)b.v[(size_t)k * VF + 12] == brique;
            verifier(b.n != a.n && tex == 36, "la variante noel : ses formes et sa texture (briques), pas celles du lit de base");
            free(a.v); free(b.v);
            verifier(meubleMesh("lit", 1) != meubleMesh("lit", 0) && meubleMesh("lit", 2) == meubleMesh("lit", 0), "un maillage pour la variante ; le style asie reprend celui de base");
            /* un décor : chaque case prend au hasard le modèle de base ou sa variante */
            cJSON *ro = decorJSON("rocher");
            cJSON *vd = cJSON_Parse("[{\"id\":\"menhir\",\"formes\":[{\"forme\":\"boite\",\"pos\":[0,0.8,0],\"taille\":[0.2,0.8,0.15],\"couleur\":\"#9a9a9a\",\"texture\":\"brique\"}]}]");
            if (ro) cJSON_AddItemToObject(ro, "variantes", vd); else cJSON_Delete(vd);
            int base = 0, var = 0, L0 = C.L, H0 = C.H, in0 = C.interieur; C.interieur = 0;
            for (int x = 1; x < 21; x++) { Constr c = {0}; decorEssai(&c, "rocher", x, 3); if (c.n == 36) var++; else if (c.n > 0) base++; free(c.v); }
            C.L = L0; C.H = H0; C.interieur = in0;
            verifier(ro && base > 2 && var > 2, "un décor avec une variante : sur 20 cases, les deux modèles");
            /* le lit de base et le lit de Noël côte à côte, dans ma maison */
            garde = P; P.nmeubles = 0; P.maisonSol[0] = P.maisonMur[0] = 0; VQ.visite = 0; heureForcee = 14; M.infoT = 0;
            const char *ids[3] = {"meuble-lit-standard", "meuble-lit-noel", "meuble-lit-asie"};
            for (int i = 0; i < 3; i++) { Meuble *m = &P.meubles[P.nmeubles++]; memset(m, 0, sizeof *m); snprintf(m->id, sizeof m->id, "%s", ids[i]); m->x = 2 + i * 2; m->z = 1; }
            C.id[0] = 0; mondeEntrer("ma-maison", 4.5f, 4.5f); M.angle = PI; M.camAngle = 0.35f;
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .6f) { capture("80-variantes"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { P = garde; cJSON_Delete(MEUBLES_J); MEUBLES_J = NULL; MEUBLES_LU = 0; cJSON_Delete(DECORS_J); DECORS_J = NULL; DECORS_LU = 0; NMEUB = 0;
            heureForcee = -1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 75: { /* une partie d'Animone 2D convertie (convertir2d.py, demande de steve, 2026-12-17) ; préparée par test_pc.sh : tools/sauvegarde2d_essai.py */
        static Partie garde;
        if (ATH.phase == 0) {
            garde = P; char *t = lireDonnee("partie-convertie.json");
            int ok = t && chargerTexte(t); free(t);
            verifier(ok && P.n == 2 && P.nres == 3 && P.argent == 4321 && P.bulles == 4 && sacCompte("super-bulle") == 3, "partie 2D convertie : l'équipe, la réserve, les pièces, les Bulles");
            Mon *m = &P.equipe[0];
            verifier(ok && !strcmp(ESP[m->esp].id, "trefflin") && m->niv == 22 && m->brillant && !strcmp(m->surnom, "Feuillu") && !strcmp(m->tenu, "bandeau-force") && m->natt == 2 && m->vict == 12
                     && P.equipe[1].pv == 0 && P.equipe[1].etat == ET_POISON && !strcmp(P.equipe[1].surnom, ESP[P.equipe[1].esp].nom), "ses Animones : niveau, brillant, surnom, objet tenu, attaques, carnet, état");
            verifier(ok && P.reserve[0].ranch == 1 && P.reserve[1].ranch == 2 && P.reserve[2].teinte == 0x5fa8d9, "la réserve : le ranch, l'enclos, les couleurs");
            verifier(ok && P.ndrap > 1400 && P.nsac == 91 && aDrap("badge-feuille") && aDrap("quete:farine-margot:finie") && aDrap("coffre:bois-des-champignons:11") && aDrap("tenue:kimono")
                     && !aDrap("cueilli:route-1:5:2026-12-16"), "plus de 1400 drapeaux et 90 objets (une partie avancée tient dans la sauvegarde)");
            verifier(ok && P.npension == 1 && P.noeufs == 1 && P.nmeubles == 1 && P.njardin == 1 && !P.champs && P.ferme.champs == 14 && P.tourPalier == 10 && cptVal("miner") == 7 && P.misReussies == 14 && P.ncartes == 1 && P.cartes[0].b == 1,
                     "la pension, les œufs, la maison, le jardin, la tour, les compteurs, les cartes du Duel");
            char lk[600]; lookTexte(&P.look, lk, sizeof lk); verifier(strstr(lk, "haut:robe-volants:ffb347") && strstr(lk, "cheveux:couettes:d9a441"), "l'apparence du héros");
            int nd = P.ndrap; char *t2 = sauvegardeTexte(); ok = chargerTexte(t2); free(t2); verifier(ok && P.ndrap == nd && P.nsac == 91, "sauvegardée puis relue par le jeu : rien ne se perd");
            oterDrap("badge-feuille"); verifier(!aDrap("badge-feuille") && aDrap("visite:route-1"), "un drapeau retiré ne se retrouve plus");
            P.look.taille = 100; C.id[0] = 0; mondeEntrer(P.carte, P.x, P.z); M.infoT = 0; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > 1.f) { capture("81-partie-2d"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { P = garde; verifier(aDrap("badge-flocon"), "la partie du scénario est revenue"); C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 76: { /* les régions 2 et 3, Brumefer et l'Archipel (demande de steve, 2026-12-17) : chaque carte, puis la glace, le bateau, les revanches, la carte du monde, les badges */
        static Partie garde; static cJSON *liste; static int i, vues, ko, pireT, pireA; static char pire[40];
        if (ATH.phase == 0) { garde = P; liste = lireJSON("cartes/liste.json"); i = -1; vues = ko = pireT = pireA = 0; ATH.phase = 1; AT.t = 1; heureForcee = 12; snprintf(meteoForcee, sizeof meteoForcee, "beau"); break; }
        if (ATH.phase == 1) {
            static int prise; if (AT.t <= .12f) break;
            if (i >= 0 && !prise) {
                if (STATS_IMAGE.triangles > pireT) { pireT = STATS_IMAGE.triangles; pireA = STATS_IMAGE.appels; snprintf(pire, sizeof pire, "%s", C.id); }
                if (STATS_IMAGE.appels > 300 || STATS_IMAGE.triangles > 150000) { char b[96]; snprintf(b, sizeof b, "budget d'une image à %s : %d appels, %d triangles", C.id, STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(0, b); }
                static const char *PH[] = {"port-rouille", "bourg-lanterne", "cite-engrenage", "mine-abandonnee", "citadelle-de-brume", "port-maree", "ile-volcan", "banquise", "abysses", "temple-du-ciel", "solaria", "arene-solaria"};
                for (int k = 0; k < 12; k++) if (!strcmp(PH[k], C.id)) { char b[64]; snprintf(b, sizeof b, "82-%s", C.id); M.infoT = 0; capture(b); prise = 1; }
                if (prise) break;      /* (la capture se fait à la fin de l'image) */
            }
            prise = 0;
            for (i++; i < cJSON_GetArraySize(liste); i++) { const char *id = jstr(cJSON_GetArrayItem(liste, i), "id", ""); int z1 = 0; for (int k = 0; k < NVALLEE; k++) z1 |= !strcmp(CARTES_VALLEE[k], id); if (!z1) break; }
            if (i < cJSON_GetArraySize(liste)) {
                const char *id = jstr(cJSON_GetArrayItem(liste, i), "id", ""); C.id[0] = 0; mondeEntrer(id, 1.5f, 1.5f); placerLibre(); M.camAngle = .4f; CAMERA.cran = C.interieur ? 0 : 1; M.nlignes = 0; vues++;
                if (strcmp(C.id, id) || !C.nblocs || (!C.npass && strncmp(id, "trajet-", 7))) { ko++; SDL_Log("[test] carte ratée : %s", id); }
                for (int k = 0; k < C.npass; k++) { Passage *q = &C.pass[k]; char n[96]; snprintf(n, sizeof n, "cartes/%s.json", q->carte); cJSON *j = lireJSON(n);   /* chaque passage : sa carte existe, on y arrive sur une case libre */
                    if (!j || q->vx >= jnum(j, "largeur", 0) || q->vy >= jnum(j, "hauteur", 0)) { ko++; SDL_Log("[test] %s : passage vers « %s » raté", C.id, q->carte); } cJSON_Delete(j); }
                AT.t = 0; break;
            }
            SDL_Log("[test] Brumefer et l'Archipel : %d cartes ; la plus lourde : %s, %d appels, %d triangles", vues, pire, pireA, pireT);
            cJSON_Delete(liste); liste = NULL; CAMERA.cran = 1;
            verifier(vues >= 109 && !ko, "les cartes de Brumefer et de l'Archipel se chargent, leurs passages mènent quelque part");
            /* la glace : un pas vers le nord, et on file jusqu'à la neige du fond */
            C.id[0] = 0; mondeEntrer("grotte-de-glace", 5.5f, 11.5f); M.nlignes = 0; verifier(C.glisse && C.region == 3, "la Grotte de Glace : on y glisse");
            glisser(0, -1, 1, .016f); for (int k = 0; k < 600 && GLI.on; k++) glisser(0, 0, 0, .016f);
            SDL_Log("[test] la glace : arrêt en %.2f, %.2f", M.x, M.z); verifier(!GLI.on && M.z < 9 && fabsf(M.x - 5.5f) < .3f, "un pas sur la glace : on glisse tout droit jusqu'à un obstacle");
            { M.x = 5.5f; M.z = 8.5f; float x = M.x; glisser(1, 0, 1, .016f); for (int k = 0; k < 600 && GLI.on; k++) glisser(0, 0, 0, .016f); verifier(M.x > x + 1, "puis on repart dans une autre direction"); }
            capture("83-glace"); ATH.phase = 2; AT.t = 0; break;      /* (la carte suivante : 0,2 s après) */
        }
        if (ATH.phase == 2) {      /* le bateau : la capitaine Ondine, une fois Brumefer sauvé */
            if (AT.t < .2f) break;
            poserDrap("r2-fin"); C.id[0] = 0; mondeEntrer("port-bleu", 11.5f, 10.5f); M.nlignes = 0;
            verifier(C.region == 1 && carteExiste("port-rouille") && carteExiste("port-maree"), "les bateaux ont où aller");
            cJSON *a = cJSON_Parse("{\"type\":\"aller\",\"carte\":\"port-maree\",\"x\":11,\"y\":12,\"voyage\":\"bateau\",\"texte\":\"Cap au sud, vers l'Archipel des Marées...\"}");
            H.finale = a; H.qui = 0; lancerFinale(); cJSON_Delete(a);
            verifier(VOY.on && !strcmp(C.id, "port-bleu"), "le voyage en bateau commence"); ATH.phase = 3; AT.t = 0; break;
        }
        if (ATH.phase == 3) {
            if (AT.t > 1 && VOY.on && AT.t < 1 + dt * 1.5f) capture("84-bateau");
            if (VOY.on && AT.t < 5) break;
            verifier(!strcmp(C.id, "port-maree") && C.region == 3 && mapSong() != SONG_BRUME, "on arrive à Port-Marée, dans l'Archipel");
            C.id[0] = 0; mondeEntrer("chemin-des-epaves", -1, -1); heureForcee = 12; verifier(C.region == 2 && mapSong() == SONG_BRUME, "la musique des routes de Brumefer"); M.nlignes = 0;
            /* une revanche : un dresseur battu, une fois la Ligue gagnée */
            int d = -1; for (int k = 0; k < C.npnj; k++) if (C.pnj[k].sorte == HB_DRESSEUR && C.pnj[k].revanche[0]) { d = k; break; }
            verifier(d >= 0, "les dresseurs ont une équipe de revanche");
            if (d >= 0) { char k[80]; cleDresseur(&C.pnj[d], k, sizeof k); poserDrap(k); char si[40]; snprintf(si, sizeof si, "%s", C.pnj[d].revancheSi); oterDrap(si);
                int non = proposerRevanche(&C.pnj[d], d); poserDrap(si); soignerEquipe(); int oui = proposerRevanche(&C.pnj[d], d);
                verifier(!non && oui && M.nlignes, "la revanche n'est proposée qu'une fois champion");
                M.nlignes = 0; M.apresLignes = NULL; replPoser(); verifier(H.nrep == 2, "oui ou non"); int ar = C.pnj[d].argent; (void)ar; replChoisir(0);
                verifier(B.dresseur && !strncmp(H.drapCombat, "revanche:", 9), "la revanche commence"); snprintf(k, sizeof k, "%s", H.drapCombat);
                finCombatHistoire(1); M.versCombat = 0; B.apres = NULL; M.nlignes = 0; M.flash = 0; ETAT = E_MONDE;
                verifier(aDrap(k) && !proposerRevanche(&C.pnj[d], d), "gagnée : à demain"); }
            menuOuvrir(); carteMondeOuvrir(); verifier(CM.region == 2 && CM.nreg >= 4 && CM.n >= 87, "la carte du monde : on est à Brumefer"); ATH.phase = 4; AT.t = 0; break;
        }
        if (ATH.phase == 4 && AT.t > .3f) { capture("85-carte-brumefer"); ATH.phase = 41; break; }
        if (ATH.phase == 41) { memset(&IN, 0, sizeof IN); IN.rb = 1; carteMondeMaj(dt); IN.rb = 0; verifier(CM.region == 3 && CM.z[CM.sel].region == 3, "R : l'Archipel des Marées"); ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .3f) { capture("86-carte-archipel"); ATH.phase = 51; break; }
        if (ATH.phase == 51) { poserDrap("badge-flocon"); MN.page = PG_BADGES; MN.sel = 0; memset(&IN, 0, sizeof IN); IN.rb = 1; menusMaj(dt); IN.rb = 0;
            verifier(BADGES[MN.sel].region == 2 && (!MN.sel || BADGES[MN.sel - 1].region == 1), "les badges : une page par région"); ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6 && AT.t > .3f) { capture("87-badges-brumefer"); ATH.phase = 7; break; }
        if (ATH.phase == 7) { MN.page = PG_AUCUNE; P = garde; drapChange(); heureForcee = -1; meteoForcee[0] = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 77: { /* le sac en combat (demande de steve, 2026-12-17) : les Bulles, les soins, pour qui */
        static Partie garde; int l[MAX_SAC + 1];
        if (ATH.phase == 0) { garde = P; soignerEquipe(); P.bulles = 5; sacAjouter("super-bulle", 3); sacAjouter("bulle-onde", 2); sacAjouter("baie-douce", 3); sacAjouter("etoile-reveil", 1);
            combatDemarrer(espIdx("bulloutre"), 12); ETAT = E_COMBAT; B.etat = B_MENU; B.nev = B.iev = 0; B.intro = 5; SACC.poche = 0; SACC.sel[0] = SACC.sel[1] = 0;
            verifier(bulleBonus("super-bulle") == 1.6f && bulleBonus("bulle-onde") == 3.5f && bulleBonus("bulle-flamme") == 1 && bulleBonus("bulle-rapide") == 3.5f, "chaque sorte de Bulle a sa force (une Bulle Onde contre un Animone Onde)");
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .3f) { B.sel = 1; IN.a = 1; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .2f) { verifier(B.etat == B_SAC && SACC.poche == 0 && saccListe(0, l) >= 3, "le bouton Sac ouvre la poche des Bulles"); capture("88-sac-bulles"); ATH.phase = 3; break; }
        if (ATH.phase == 3) { IN.b = 1; ATH.phase = 31; AT.t = 0; break; }      /* on en sort sans rien utiliser : B, puis le bouton Retour au doigt */
        if (ATH.phase == 31 && AT.t > .1f) { verifier(B.etat == B_MENU && P.bulles == 5 && B.tours == 0, "B : on sort du sac sans rien utiliser"); UI_GRAND = 1; B.sel = 1; IN.a = 1; ATH.phase = 32; AT.t = 0; break; }
        if (ATH.phase == 32 && AT.t > .2f) { capture("88b-sac-doigt"); float x, y, w, h, lx, ly, lw, lh; saccRetourZone(&x, &y, &w, &h); saccCadre(&lx, &ly, &lw, &lh);
            verifier(B.etat == B_SAC && x >= 0 && y >= 0 && ly + SACC_VUES * lh + 140 * saccEch() <= ECR_H, "interface agrandie : le sac tient en entier à l'écran"); ATH.phase = 33; break; }
        if (ATH.phase == 33) { float x, y, w, h; saccRetourZone(&x, &y, &w, &h); IN.tap = 1; IN.tx = x + w / 2; IN.ty = y + h / 2; ATH.phase = 34; AT.t = 0; break; }
        if (ATH.phase == 34 && AT.t > .1f) { verifier(B.etat == B_MENU && P.bulles == 5 && B.tours == 0, "le bouton Retour, au doigt : on sort du sac"); UI_GRAND = 0; B.sel = 1; IN.a = 1; ATH.phase = 35; AT.t = 0; break; }
        if (ATH.phase == 35 && AT.t > .1f) { IN.rb = 1; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .2f) { verifier(SACC.poche == 1 && saccListe(1, l) >= 2, "R : la poche des soins"); capture("89-sac-soins"); ATH.phase = 5; break; }
        if (ATH.phase == 5) { int n = saccListe(1, l); for (int i = 0; i < n; i++) if (!strcmp(saccId(l[i]), "baie-douce")) SACC.sel[1] = i;
            ATH.i = sacCompte("baie-douce"); P.equipe[B.moi].pv = P.equipe[B.moi].pvmax; IN.a = 1; ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6 && AT.t > .1f) { verifier(B.etat == B_SACQUI, "une baie : pour qui ?"); SACC.qui = B.moi; IN.a = 1; ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .1f) { verifier(B.etat == B_SACQUI && SACC.msgT > 0 && sacCompte("baie-douce") == ATH.i, "en pleine forme : la baie est gardée");
            P.equipe[B.moi].pv = 1; capture("90-sac-qui"); ATH.phase = 8; break; }
        if (ATH.phase == 8) { IN.a = 1; ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9 && AT.t > .1f) { int pv = 0, att = 0; for (int i = 0; i < B.nev; i++) { if (B.ev[i].type == EV_PV && !B.ev[i].cote && B.ev[i].val > 1) pv = 1; if (B.ev[i].type == EV_ATT && B.ev[i].cote == 1) att = 1; }
            verifier(B.etat == B_SUITE && pv && att && sacCompte("baie-douce") == ATH.i - 1 && B.tours == 1, "la baie soigne, puis l'adversaire joue");
            B.etat = B_MENU; B.nev = B.iev = 0; B.issue = 0; B.sauvage.pv = B.sauvage.pvmax; P.equipe[B.moi].pv = P.equipe[B.moi].pvmax; int b0 = P.bulles; ATH.i = sacCompte("bulle-onde"); lancerBulle("bulle-onde");
            verifier(sacCompte("bulle-onde") == ATH.i - 1 && P.bulles == b0 && strstr(B.ev[0].txt, "Bulle Onde"), "la Bulle Onde est lancée (les Bulles simples restent)");
            B.dresseur = 1; sacOuvrirCombat(); verifier(SACC.poche == 1 && bulleRefus() != NULL, "contre un dresseur : les soins tout de suite, pas de Bulle"); B.dresseur = 0;
            /* relever un Animone K.O. pendant le combat */
            if (P.n > 1) { int k = B.moi ? 0 : 1; P.equipe[k].pv = 0; B.etat = B_MENU; sacUtiliserCombat("etoile-reveil", k); verifier(P.equipe[k].pv > 0 && sacCompte("etoile-reveil") == 0, "l'Étoile Réveil relève un Animone K.O."); }
            B.apres = NULL; B.nev = B.iev = 0; B.issue = 0; ETAT = E_MONDE; P = garde; drapChange(); C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 78: { /* le temps du jeu donné par le NAS (admin → Temps et météo, demande de steve 2026-12-20) : plus vite que l'horloge, la même météo pour tous */
        static char envH[16]; static int rencontres;
        if (ATH.phase == 0) { rencontres = OPT.rencontres;
            const char *e = getenv("ANIMONE_HEURE"); snprintf(envH, sizeof envH, "%s", e ? e : ""); unsetenv("ANIMONE_HEURE");
            heureForcee = -1; meteoForcee[0] = 0; OPT.rencontres = 0; C.id[0] = 0; mondeEntrer("route-1", 1.5f, 1.5f);
            tempsLire("{\"s\":82800,\"v\":60}", 0);                     /* 23 h, une minute du jeu par seconde */
            verifier(TJ.ok && estNuit() && fabsf(heureJeu() - 23) < .05f, "le NAS dit 23 h : il fait nuit dans le jeu");
            /* deux consoles qui reçoivent le même temps tirent la même météo ; elle change toutes les 3 heures du jeu */
            meteoMaj(); char m1[16]; snprintf(m1, sizeof m1, "%s", C.meteo);
            tempsLire("{\"s\":82000,\"v\":60}", 0); meteoMaj(); int pareil = !strcmp(m1, C.meteo);
            int change = 0; char m0[16]; for (int k = 0; k < 40 && !change; k++) { char b[60]; snprintf(b, sizeof b, "{\"s\":%d,\"v\":60}", k * 10800 + 100); tempsLire(b, 0); meteoMaj();
                if (!k) snprintf(m0, sizeof m0, "%s", C.meteo); else if (strcmp(m0, C.meteo)) change = 1; }
            verifier(pareil && change, "la même météo pour le même temps du jeu, une autre quelques heures plus tard");
            tempsLire("{\"s\":82800,\"v\":60,\"m\":\"neige\",\"mr\":600}", 0); meteoMaj();
            verifier(!strcmp(C.meteo, "neige"), "une météo partout, choisie dans l'admin");
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && (Uint32)(SDL_GetTicks() - TJ.ticks) >= 1500) {    /* 1,5 s à l'horloge (AT.t suit les images, pas l'horloge) */
            float h = heureJeu(); verifier(h > 23 + 1.f / 60 && h < 23 + 3.f / 60, "x60 : en 1,5 s, une minute et demie passe dans le jeu");
            capture("98-temps-nuit-neige"); ATH.phase = 2; break; }
        if (ATH.phase == 2) {
            tempsLire("{\"s\":43200,\"v\":0}", 0); verifier(!estNuit() && fabsf(heureJeu() - 12) < .01f, "le temps arrêté à midi");
            TJ.ok = 0; TJ.meteo[0] = 0; OPT.rencontres = rencontres; if (envH[0]) setenv("ANIMONE_HEURE", envH, 1);
            meteoMaj(); C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 79: { /* le village qui grandit (proposition 10) : l'échafaudage du Grand Chantier monte ; fini, le pont est sur l'étang.
                  Et le panneau des photos du Village des Joueurs (proposition 9 ; sans NAS : il le dit) */
        if (ATH.phase == 0) { OPT.rencontres = 0; heureForcee = 12;
            cJSON *ch = cJSON_Parse("{\"id\":\"pont-riviere\",\"nom\":\"Le pont de la rivière\",\"avance\":60}"); chantier3dLire(ch); cJSON_Delete(ch);
            C.id[0] = 0; mondeEntrer("bourg-trefle", 18.5f, 14.5f);
            Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_CHANTIER) h = &C.pnj[i];
            verifier(h && h->rx0 == 20 && h->rz0 == 14 && C.bloque[14][20] && C.sol[15][22] == '~', "le chantier du pont en cours : l'échafaudage à sa place, l'étang encore sans pont");
            M.angle = PI / 2; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .5f) { capture("99c-chantier-en-cours"); ATH.phase = 2; break; }
        if (ATH.phase == 2) {
            poserDrap("chantier:pont-riviere"); CHT.connu = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 18.5f, 14.5f);
            int hab = 0; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_CHANTIER && !C.pnj[i].cache) hab = 1;
            verifier(!hab && C.sol[15][21] == 'p' && C.sol[15][26] == 'p', "le chantier fini : plus d'échafaudage, le pont traverse l'étang");
            M.x = 21.5f; M.z = 15.5f; M.y = hauteurSol(M.x, M.z); M.caseX = 21; M.caseZ = 15;
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .5f) { capture("99d-chantier-fini"); ATH.phase = 4; break; }
        if (ATH.phase == 4) {
            oterDrap("chantier:pont-riviere"); C.id[0] = 0; mondeEntrer(QUARTIER, 24.5f, 5.5f);
            Habitant *pa = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PHOTOS) pa = &C.pnj[i];
            if (pa) { atDevant(pa); histoireParler(pa); }
            verifier(pa && AL.ouvert && AL.village && ALV.n == 0 && strstr(ALV.msg, "en ligne"), "le panneau des photos du village (sans NAS, il demande de jouer en ligne)");
            ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .4f) { capture("99e-photos-hors-ligne"); ATH.phase = 6; break; }
        if (ATH.phase == 6) { AL.ouvert = 0; heureForcee = -1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 80: { /* l'Animone en liberté (proposition 11) : on s'arrête, il va cueillir l'arbuste, puis il flaire la cachette du jour */
        if (ATH.phase == 0) { CP.force = 1; OPT.rencontres = 0; heureForcee = 12; M.monture = 0; M.surf = 0; PHYS_EAU = 0; V.calin = 0; M.nlignes = 0; MN.page = PG_AUCUNE;
            for (int i = P.ndrap - 1; i >= 0; i--) if (!strncmp(P.drap[i], "arbuste:plage-coquillages:8", 27)) oterDrap(P.drap[i]);
            C.id[0] = 0; mondeEntrer("plage-coquillages", 6.5f, 4.5f); M.suiv = v3(6.5f, M.y, 5.5f); M.ntrace = 0; M.vitesse = 0;
            ATH.i = sacCompte("baie-douce"); ATH.phase = 1; AT.t = 0; ATH.k = 0; break; }
        if (ATH.phase == 1) {
            if (CP.etat == CP_MONTRE && CP.cible == 1 && !ATH.vuCombat) { ATH.vuCombat = 1; capture("99f-compagnon-baies"); }
            if (sacCompte("baie-douce") > ATH.i && CP.etat == CP_MONTRE) {
                verifier(sacCompte("baie-douce") == ATH.i + 2 && strstr(M.info, "a cueilli 2 x"), "arrêté, l'Animone part cueillir l'arbuste pour toi (2 Baies Douces)");
                verifier(CP.cache, "la cachette du jour est sur la plage");
                M.x = CP.cx + 2.5f; M.z = CP.cz + .5f; if (M.x >= C.L - 1) M.x = CP.cx - 1.5f;     /* on va près de la cachette */
                M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; M.suiv = v3(M.x, M.y, M.z + 1); ATH.i = NBRI;
                CP.etat = CP_SUIT; CP.attente = 0; ATH.phase = 2; AT.t = 0; ATH.vuCombat = 0; }
            else if (AT.t > 25) { verifier(0, "l'Animone cueille l'arbuste"); ATH.phase = 3; }
            break; }
        if (ATH.phase == 2) {
            if (CP.revele) {
                verifier(NBRI == ATH.i + 1 && BRI[NBRI - 1].x == CP.cx && BRI[NBRI - 1].z == CP.cz && strstr(M.info, "flairé une cachette"), "il flaire la cachette : un point brillant de plus");
                ATH.phase = 3; AT.t = 0; }
            else if (AT.t > 25) { verifier(0, "l'Animone trouve la cachette"); ATH.phase = 4; }
            break; }
        if (ATH.phase == 3 && AT.t > .3f) { capture("99g-compagnon-cachette"); ATH.phase = 4; break; }
        if (ATH.phase == 4) {
            int n0 = P.ncollecPris; M.x = CP.cx + .5f; M.z = CP.cz + .5f; M.caseX = CP.cx; M.caseZ = CP.cz; M.nlignes = 0;
            verifier(CP.revele && vieInteragir() && P.ncollecPris == n0 + 1, "le joueur fouille la cachette avec A");
            M.nlignes = 0; M.vitesse = 2; verifier(!compagnonMaj(1.f / 60) && CP.etat == CP_SUIT, "le joueur repart : l'Animone revient le suivre");
            CP.force = 0; heureForcee = -1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 81: { /* les coiffures homme et les barbes (demande de steve 2026-12-21) : partie « barbe », captures 99h à 99j */
        static Partie garde;
        if (ATH.phase == 0) {
            garde = P; heureForcee = 14; M.nlignes = 0; MN.page = PG_AUCUNE; apCharger();
            int np[AP_N] = {0}; for (int i = 0; i < APN; i++) np[APP[i].partie]++;
            verifier(np[AP_CHEVEUX] >= 20 && apIdx("undercut") >= 0 && apIdx("afro") >= 0 && apIdx("samourai") >= 0, "des coiffures homme (rasé, undercut, afro, chignon samouraï…)");
            verifier(np[AP_BARBE] >= 7 && APNC[AP_BARBE] >= 6 && apIdx("moustache") >= 0 && apIdx("collier") >= 0 && apIdx("barbe-longue") >= 0, "des barbes et des moustaches, avec leurs couleurs");
            memset(&P.look, 0, sizeof P.look);
            verifier(lookPiece(&P.look, AP_BARBE) < 0, "le héros de départ n'a pas de barbe");
            joueurMaillage(); int n0 = JOUEUR.c.n;
            snprintf(P.look.piece[AP_BARBE], 24, "barbe-courte"); P.look.coul[AP_CHEVEUX] = APC[AP_CHEVEUX][3];
            verifier(lookCoul(&P.look, AP_BARBE) == lookCoul(&P.look, AP_CHEVEUX), "sans couleur choisie, la barbe a la couleur des cheveux");
            joueurMaillage(); verifier(JOUEUR.c.n > n0, "une barbe courte : le héros change");
            P.look.coul[AP_BARBE] = APC[AP_BARBE][4];
            { Look r, l2; char t1[600], t2[600]; lookResolu(&P.look, &r); lookTexte(&r, t1, sizeof t1); lookLire(&l2, t1); lookTexte(&l2, t2, sizeof t2);
              verifier(!strcmp(t1, t2) && strstr(t1, "barbe:barbe-courte:"), "la barbe part avec l'apparence (autres joueurs, habitants)"); }
            { Look l; lookLire(&l, "cheveux:courts:6b3b1f"); verifier(lookPiece(&l, AP_BARBE) < 0, "une apparence d'avant (sans barbe) se relit sans barbe"); }
            grOuvrir(); int coul; MN.sel = 2 * AP_BARBE;
            verifier(grPartie(MN.sel, &coul) == AP_BARBE && !coul, "Mon apparence : la ligne Barbe");
            memset(&IN, 0, sizeof IN); IN.droite = 1; grPageMaj(0); memset(&IN, 0, sizeof IN);
            verifier(lookPiece(&P.look, AP_BARBE) != apIdx("barbe-courte"), "droite : la barbe suivante");
            snprintf(P.look.piece[AP_BARBE], 24, "guidon"); snprintf(P.look.piece[AP_CHEVEUX], 24, "banane"); MN.premier = MN.sel - 3;
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .4f) { capture("99h-apparence-barbe"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { MN.page = PG_AUCUNE; AT.planche = 4; ATH.phase = 3; AT.t = 0; break; }       /* (la capture se fait à la fin de l'image) */
        if (ATH.phase == 3 && AT.t > .3f) { capture("99i-coiffures"); ATH.phase = 4; break; }
        if (ATH.phase == 4) { AT.planche = 5; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .3f) { capture("99j-barbes"); ATH.phase = 6; break; }
        if (ATH.phase == 6) { AT.planche = 0; for (int i = 0; i < ATC.n; i++) persoLiberer(&ATC.m[i]); ATC.n = 0; ATC.sorte = 0;
            P = garde; heureForcee = -1; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 82: { /* décors, sol et maisons (demande de steve, 2026-12-21) : haies et barrières reliées à leurs voisines (coins, T),
                  l'herbe qui déborde sur les chemins, les nouveaux décors, les nouvelles maisons et la pagode */
        if (ATH.phase == 0) {
            /* les liens : une barrière seule (bras à droite et à gauche), en coin, en T */
            int L0 = C.L, H0 = C.H, in0 = C.interieur; C.interieur = 0; C.L = C.H = 16;
            static char ty[CARTE_MAX][CARTE_MAX][24]; memset(ty, 0, sizeof ty);
            int nb[4]; const int pos[4][2] = {{2, 2}, {6, 6}, {10, 10}, {13, 13}};
            strcpy(ty[2][2], "barriere");
            strcpy(ty[6][6], "barriere"); strcpy(ty[6][7], "barriere"); strcpy(ty[5][6], "barriere");                                   /* coin */
            strcpy(ty[10][10], "barriere"); strcpy(ty[10][9], "barriere"); strcpy(ty[10][11], "barriere"); strcpy(ty[11][10], "barriere"); /* T */
            strcpy(ty[13][13], "haie"); strcpy(ty[13][14], "haie"); strcpy(ty[12][13], "haie"); strcpy(ty[12][14], "haie");            /* haie épaisse */
            for (int i = 0; i < 4; i++) { Constr c = {0}; decorPiece(&c, ty[pos[i][1]][pos[i][0]], pos[i][0], pos[i][1], ty); nb[i] = c.n; free(c.v); }
            Constr h1 = {0}; strcpy(ty[13][13], "haie"); { static char t2[CARTE_MAX][CARTE_MAX][24]; memset(t2, 0, sizeof t2); strcpy(t2[13][13], "haie"); strcpy(t2[13][14], "haie"); decorPiece(&h1, "haie", 13, 13, t2); }
            C.L = L0; C.H = H0; C.interieur = in0;
            cJSON *bj = decorJSON("barriere"); int poteau = 0, bras = 0; cJSON *f;
            cJSON_ArrayForEach(f, cJSON_GetObjectItem(bj, "formes")) { if (!strcmp(jstr(f, "lien", ""), "bras")) bras++; else poteau++; }
            SDL_Log("[test] barrière : seule %d, coin %d, T %d sommets ; haie épaisse %d, en ligne %d", nb[0], nb[1], nb[2], nb[3], h1.n);
            verifier(bj && cJSON_IsTrue(cJSON_GetObjectItem(bj, "relier")) && bras > 0 && poteau > 0 && nb[0] > 0 && nb[1] == nb[0] && nb[2] > nb[1],
                     "barrière reliée : seule (2 bras), en coin (2 bras), en T (3 bras)");
            verifier(nb[3] > h1.n, "haie de deux cases d'épaisseur : le coin entre les quatre est rempli");
            free(h1.v);
            const char *nouveaux[] = {"barriere-blanche", "palissade", "muret", "haie-fleurie", "cloture-fer", "banc", "fontaine", "pot-de-fleurs", "charrette",
                "tas-de-bois", "boite-aux-lettres", "ruche", "arche-fleurie", "torii", "lanterne-japonaise",
                "maison-colombages", "maison-etage", "chaumiere-ronde", "maison-pilotis", "maison-japonaise", "maison-pierre", "pagode"};
            int manque = 0; for (size_t i = 0; i < sizeof nouveaux / sizeof *nouveaux; i++) if (!decorJSON(nouveaux[i])) { manque++; SDL_Log("[test] décor absent : %s", nouveaux[i]); }
            verifier(!manque, "les nouveaux décors, maisons et la pagode sont dans decors3d.json");
            verifier(estBatiment("maison-pilotis") == 2 && estBatiment("pagode") == 2 && !estBatiment("banc"), "les nouvelles maisons sont des bâtiments (3 x 3 cases)");
            heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); meteoMaj(); OPT.rencontres = 0; M.nlignes = 0; MN.page = PG_AUCUNE;
            C.id[0] = 0; mondeEntrer("essai-decors", 16.5f, 10.5f);
            /* la jointure : l'herbe déborde sur le chemin (des triangles de plus que les cases), et pas dans les intérieurs */
            verifier(!strcmp(C.id, "essai-decors") && solVoisinPousse(10, 12, 10, 11) && !solVoisinPousse(10, 11, 10, 12), "l'herbe déborde sur le chemin, pas l'inverse");
            ATH.phase = 1; AT.t = 0; ATH.i = 0; break; }
        /* les vues : la position du joueur, l'angle et la distance de la caméra, le nom de la capture */
        static const struct { float x, z, cam, dist; const char *nom; } VUES[] = {
            {8.5f, 9.5f, 0, 10, "82a-maisons"}, {24.5f, 9.5f, 0, 10, "82b-maisons-pagode"}, {11.5f, 15.5f, .5f, 9, "82c-haies-barrieres"},
            {26.5f, 17.5f, -.6f, 9, "82d-murets-clotures"}, {11.5f, 11.5f, .3f, 5.5f, "82e-sol-jointures"}, {18.5f, 10.5f, .4f, 6, "82f-petits-decors"}};
        if (ATH.phase == 1) {         /* aller à la vue suivante… */
            if (ATH.i >= (int)(sizeof VUES / sizeof *VUES)) { ATH.phase = 6; break; }
            M.x = VUES[ATH.i].x; M.z = VUES[ATH.i].z; M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; M.angle = PI;
            M.camAngle = VUES[ATH.i].cam; CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = VUES[ATH.i].dist; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .6f) { capture(VUES[ATH.i].nom); ATH.i++; ATH.phase = 1; break; }   /* … et la photographier */
        if (ATH.phase == 6) { heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 83: { /* les personnages améliorés (demande de steve, 2026-12-22) : squelette, corps articulé, trois filles et trois garçons tout prêts */
        static Partie garde;
        if (ATH.phase == 0) {
            garde = P; heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); meteoMaj(); M.nlignes = 0; MN.page = PG_AUCUNE; apCharger();
            int filles = 0, garcons = 0, bonnes = 1, gros = 0;
            for (int i = 0; i < apModeles(); i++) {
                Look l; lookLire(&l, apModele(i, "look")); PersoM m; memset(&m, 0, sizeof m); persoConstruire(&l, &m); if (m.c.n / 3 > gros) gros = m.c.n / 3; persoLiberer(&m);
                if (!strcmp(apModele(i, "genre"), "fille")) filles++; else garcons++;
                for (int k = AP_PEAU + 1; k < AP_N; k++) { if (!l.piece[k][0] || !strcmp(l.piece[k], "-")) continue;
                    int q = apIdx(l.piece[k]); if (q < 0 || APP[q].partie != k || !apLibre(q)) { bonnes = 0; SDL_Log("[test] modèle %s : pièce %s", apModele(i, "id"), l.piece[k]); } }
            }
            verifier(filles >= 3 && garcons >= 3, "trois modèles de filles et trois de garçons");
            verifier(bonnes, "toutes les pièces des modèles existent et sont dans la garde-robe dès le départ");
            verifier(gros > 5000 && gros < 24000, "les modèles sont détaillés, sans dépasser 24 000 triangles");
            /* le pied le plus bas touche le sol, en marchant comme au repos */
            joueurMaillage(); PersoM m = JOUEUR; float os[OSP_N * 12], pire = 0;
            for (int k = 0; k < 24; k++) { m.pas = k > 0; m.course = m.assis = 0; m.phase = k * .27f; persoPose(&m, 1, os); float bas = 9;
                for (int s = 0; s < 2; s++) { const float *o = os + (OSP_PIED + s) * 12; float x = s ? -.09f : .09f;
                    for (int t = 0; t < 2; t++) bas = fminf(bas, o[4] * x + o[5] * -.03f + o[6] * (t ? .12f : -.05f) + o[7]); }
                pire = fmaxf(pire, fabsf(bas)); }
            verifier(pire < .08f, "les pieds restent au sol en marchant");
            /* Mon apparence : la ligne Modèle change toute la tenue, et on retrouve la sienne en faisant le tour */
            Look avant = P.look; grOuvrir(); MN.sel = GR_MODELE; MN.premier = 0; memset(&IN, 0, sizeof IN); IN.droite = 1; grPageMaj(0);
            verifier(grModeleDe(&P.look) == 0 && lookPiece(&P.look, AP_HAUT) == apIdx("blouson-aventure"), "Mon apparence : la ligne Modèle met une tenue complète");
            for (int i = 0; i < apModeles(); i++) grPageMaj(0);
            verifier(!memcmp(&P.look, &avant, sizeof avant), "après le dernier modèle, on retrouve sa tenue");
            IN.droite = 0; IN.gauche = 1; for (int i = 0; i < 3; i++) grPageMaj(0);
            memset(&IN, 0, sizeof IN); verifier(grModeleDe(&P.look) == apModeles() - 3, "gauche : les modèles dans l'autre sens");
            ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .4f) { capture("83a-apparence-modele"); ATH.phase = 6; AT.t = 0; break; }       /* (la capture se fait à la fin de l'image) */
        if (ATH.phase == 6) { MN.page = PG_AUCUNE; AT.planche = 6; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .3f) { capture("83b-modeles"); ATH.phase = 7; break; }
        if (ATH.phase == 7) { AT.planche = 0; ATH.phase = 3; ATH.i = 0; AT.t = 0; break; }
        if (ATH.phase == 3) {        /* dans le village : chaque modèle (les deux derniers : assis sur une monture) */
            lookLire(&P.look, apModele(ATH.i, "look")); M.x = 30.5f; M.z = 12.5f; M.y = hauteurSol(M.x, M.z); M.angle = .7f; M.camAngle = 0; CAMERA.voulu = 3.2f; M.monture = P.n > 0 && ATH.i >= apModeles() - 2; M.montureQui = 0; CAMERA.cran = CAMERA.cranVu = 0;
            ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { if (AT.t < .7f) break;
            char n[40]; snprintf(n, sizeof n, "83c-%s-village", apModele(ATH.i, "id")); capture(n); ATH.phase = ++ATH.i < apModeles() ? 3 : 5; break; }
        if (ATH.phase == 5) { M.monture = 0; for (int i = 0; i < ATC.n; i++) persoLiberer(&ATC.m[i]); ATC.n = 0; ATC.sorte = 0;
            P = garde; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 84: { /* toute la garde-robe détaillée, et tout se mélange (demande de steve, 2026-12-22 : « ce niveau de détails, mais en adaptable ») */
        if (ATH.phase == 0) {
            apCharger(); int bonnes = 1, gros = 0, petit = 1 << 30, chap = 0, sous = 1, taille = 1;
            for (int g = 0; g < 60; g++) {      /* des mélanges : à la fin, chaque pièce a été portée */
                Look l; memset(&l, 0, sizeof l);
                for (int k = AP_PEAU; k < AP_N; k++) { int nb = 0, v = 0; for (int i = 0; i < APN; i++) if (APP[i].partie == k) nb++;
                    v = nb ? (g * (k % 3 + 1) + g / nb + k * 7) % nb : 0;
                    for (int i = 0; i < APN; i++) if (APP[i].partie == k && v-- == 0) snprintf(l.piece[k], 24, "%s", APP[i].id);
                    l.coul[k] = APC[k][(g + k) % APNC[k]]; }
                PersoM m; memset(&m, 0, sizeof m); persoConstruire(&l, &m); int t = m.c.n / 3; if (t > gros) gros = t; if (t < petit) petit = t; if (t < 3000) bonnes = 0; persoLiberer(&m); }
            verifier(bonnes && gros < 26000, "soixante mélanges au hasard : tous complets, aucun trop lourd"); SDL_Log("[test] mélanges : %d à %d triangles", petit, gros);
            /* une coiffure en pétard sous chaque chapeau qui couvre : rien ne dépasse ; une ceinture sous une robe */
            for (int i = 0; i < APN; i++) if (APP[i].partie == AP_CHAPEAU && APP[i].couvre > 0) { chap++; PeauC o; memset(&o, 0, sizeof o); Look l; memset(&l, 0, sizeof l);
                int q = apIdx("petard"); AP_COUVRE = APP[i].couvre; if (q >= 0) apFormesOs(&o, APP[q].formes, AP_CHEVEUX, &l); AP_COUVRE = 0;
                float haut = 0; for (int s = 0; s < o.n; s++) haut = fmaxf(haut, o.v[(size_t)s * VFOS + 1]); if (haut < 1.2f || haut > 1.34f) { sous = 0; SDL_Log("[test] %s : cheveux jusqu'à %.2f", APP[i].id, haut); } free(o.v); }
            verifier(chap >= 8 && sous, "les cheveux restent sous les chapeaux");
            { PeauC o; memset(&o, 0, sizeof o); Look l; memset(&l, 0, sizeof l); int q = apIdx("pantalon"), r = apIdx("robe"); AP_COUVRE_BAS = r >= 0 ? APP[r].couvre : 0; if (q >= 0) apFormesOs(&o, APP[q].formes, AP_BAS, &l); AP_COUVRE_BAS = 0;
              for (int s = 0; s < o.n; s++) { float *a = o.v + (size_t)s * VFOS; if (a[1] > .36f && (fabsf(a[0]) > .17f || fabsf(a[2]) > .15f)) taille = 0; }
              verifier(o.n > 0 && taille, "la ceinture reste sous une robe"); free(o.v); }
            AT.planche = 7; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .3f) { capture("84-melanges"); ATH.phase = 2; break; }
        if (ATH.phase == 2) { AT.planche = 0; for (int i = 0; i < ATC.n; i++) persoLiberer(&ATC.m[i]); ATC.n = 0; ATC.sorte = 0; ATH.phase = 0; suivante(); }
        break; }
    case 85: { /* les gestes des habitants et du héros (demande de steve, 2026-12-22 : « les mêmes mouvements pour leurs actions ») */
        static float poids; static int vus;
        Habitant *h = ATH.phase < 6 ? atHabitant("Lili") : atHabitant("Jules");
        if (ATH.phase == 0) {
            int sain = 1; for (int g = 1; g < GE_NB; g++) { float ecart = 0; for (int k = 0; k < 40; k++) { PoseP p, z; gestePose(g, k * .1f, &p); gestePose(0, k * .1f, &z); const float *q = (const float *)&p, *r = (const float *)&z; for (size_t i = 0; i < sizeof p / sizeof *q; i++) { if (!(fabsf(q[i]) < 6.9f)) sain = 0; ecart = fmaxf(ecart, fabsf(q[i] - r[i])); } } if (ecart < .1f) sain = 0; }
            verifier(sain, "chaque geste a sa pose");
            { int sansFin = 0, garde = 0, garde2; joueurMaillage();      /* aucune action ne continue sans fin (steve, 2026-12-23) */
              for (int g = 1; g < GE_NB; g++) { persoGeste(&JOUEUR, g, 0); if (g >= GST_PARLE && JOUEUR.gFin > TEMPS + 3) sansFin++; gesteMarche(); if (JOUEUR.geste) garde++; }
              persoTenir(&JOUEUR, GST_POUSSE); gesteMarche(); garde2 = JOUEUR.geste == GST_POUSSE; JOUEUR.geste = 0;
              verifier(!sansFin, "toutes les actions finissent d'elles-mêmes"); verifier(!garde && garde2, "marcher arrête tous les gestes, sauf pousser un rocher"); }
            heureForcee = 14; mondeEntrer("bourg-trefle", 24.5f, 8.6f); h = atHabitant("Lili");
            verifier(h && h->pm.c.vbo, "Lili est là"); if (!h) { ATH.phase = 0; suivante(); break; }
            h->action = PA_IMMOBILE; h->marche = 0; h->angle = 0; h->x = 24.5f; h->z = 6.5f; h->salue = 0; h->pm.geste = 0; M.angle = PI; poids = 0; ATH.phase = 1; AT.t = 0; break; }
        if (!h) { verifier(0, "l'habitant des gestes est là"); ATH.phase = 0; suivante(); break; }
        if (ATH.phase == 1) { if (h->pm.geste == GST_SALUE) poids = fmaxf(poids, h->pm.gw);
            M.camAngle = 1.15f; if (AT.t > .6f && AT.t - dt <= .6f) capture("85a-salue");
            if (AT.t < .8f) break;
            verifier(h->salue && poids > .8f, "le héros approche : elle salue de la main");
            ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) { if (AT.t < .2f) break;
            M.x = 24.5f; M.z = 7.7f; M.y = hauteurSol(M.x, M.z); M.angle = PI; M.marche = 3; h->marche = 2; h->pm.geste = 0;
            GES.qui = (int)(h - C.pnj); GES.num = 1; M.nlignes = 0; M.ligne = 0; dire("Lili : Les Animones de la forêt adorent les baies, surtout le matin !"); dire("Tu reçois 1 x Potion !"); dire("Lili : Tu reviendras me voir ?");
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3) { if (AT.t > .5f && AT.t - dt <= .5f) capture("85b-parle"); if (AT.t < .6f) break;
            verifier((h->pm.geste == GST_PARLE || h->pm.geste == GST_PARLE2) && h->pm.gw > .8f, "elle parle avec les mains");
            verifier(JOUEUR.geste == GST_OUI, "le héros l'écoute en hochant la tête"); verifier(M.marche == 0 && h->marche == 0, "personne ne reste un pied en l'air pendant qu'on parle");
            M.ligne = 1; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { if (AT.t > .5f && AT.t - dt <= .5f) capture("85c-donne"); if (AT.t < .6f) break;
            verifier(h->pm.geste == GST_DONNE && JOUEUR.geste == GST_DONNE, "elle tend l'objet, le héros le prend"); M.ligne = 2; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5) { if (AT.t < .6f) break;
            verifier(h->pm.geste == GST_QUESTION, "une question : les mains ouvertes"); M.nlignes = 0; M.ligne = 0;
            mondeEntrer("route-1", 12.5f, 5.5f); h = atHabitant("Jules"); if (!h) break;
            { char k[80]; cleDresseur(h, k, sizeof k); oterDrap(k); }
            h->x = 12.5f; h->z = 5.5f; M.x = 12.5f; M.z = 9.f; M.y = hauteurSol(M.x, M.z); M.angle = PI; M.camAngle = 1.15f; h->angle = 0; H.approche = (int)(h - C.pnj); H.approcheT = 0; vus = 0; ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6) {
            if (h->pm.geste == GST_DEFI && H.approche >= 0) vus |= 1;
            if (h->marche != 0 && h->pm.pas > .5f) vus |= 2;
            if (AT.t > .6f && AT.t - dt <= .6f) capture("85d-defi");
            if (!M.nlignes && AT.t < 6) break;
            verifier(vus & 1, "un dresseur montre le héros du doigt"); verifier(vus & 2, "puis il vient en marchant"); ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7) { if (AT.t < .4f) break;
            M.nlignes = 0; M.ligne = 0; M.apresLignes = NULL; H.approche = -1; char k[80]; cleDresseur(h, k, sizeof k); poserDrap(k); M.x = h->x; M.z = h->z + 1.2f; M.angle = PI; h->pm.geste = 0;
            verifier(parler(), "reparler à Jules"); ATH.phase = 8; AT.t = 0; break; }
        if (AT.t > .5f && AT.t - dt <= .5f) capture("85e-decu");
        if (AT.t < .6f) break;
        verifier(h->pm.geste == GST_DECU, "battu, il baisse la tête"); M.nlignes = 0; M.ligne = 0; M.apresLignes = NULL; H.noeud = NULL; ATH.phase = 0; suivante(); break; }
    case 86: { /* les tenues de saison (idée choisie par steve, 2026-12-22) : en vente entre leurs dates, dans chaque boutique (tenues.h) */
        static Partie garde; static char date[24];
        #define DATE(d) setenv("ANIMONE_DATE", d, 1)
        if (ATH.phase == 0) {
            garde = P; const char *e = getenv("ANIMONE_DATE"); snprintf(date, sizeof date, "%s", e ? e : ""); M.nlignes = 0; M.infoT = 0; apCharger();
            int noel = -1, ete = -1, nb[SAISON_MAX] = {0}, bonnes = 1;
            for (int s = 0; s < NSAISON; s++) { if (!strcmp(SAISON[s].id, "noel")) noel = s; if (!strcmp(SAISON[s].id, "ete")) ete = s; }
            for (int i = 0; i < APN; i++) if (APP[i].saison >= 0) { nb[APP[i].saison]++; if (!APP[i].verrou || APP[i].prix <= 0 || !APP[i].conseil) bonnes = 0; }
            verifier(NSAISON >= 4 && noel >= 0 && ete >= 0 && nb[noel] >= 6 && nb[ete] >= 6 && bonnes, "quatre saisons, leurs pièces ont un prix et une couleur conseillée");
            int manteau = apIdx("manteau-noel"), bouee = apIdx("bouee-canard"); char c[200]; oterDrap("tenue:manteau-noel");
            DATE("2027-01-06"); int janv = apEnVente(manteau); DATE("2027-01-07"); int apres = apEnVente(manteau); DATE("2026-12-01"); int debut = apEnVente(manteau); DATE("2027-07-14"); int juil = apEnVente(manteau), b14 = apEnVente(bouee);
            verifier(janv && debut && !apres && !juil && b14, "le manteau est en vente du 1er décembre au 6 janvier, la bouée en été");
            grCommentAvoir(manteau, c, sizeof c); verifier(strstr(c, "en vente du 1er décembre au 6 janvier") != NULL, "Mon apparence dit quand la tenue revient");
            P.argent = 5000; grAcheter(manteau); verifier(P.argent == 5000 && !apLibre(manteau), "hors saison, elle ne s'achète pas"); MN.msgT = 0;
            snprintf(SAISON[noel].etat, sizeof SAISON[noel].etat, "ouverte"); int force = apEnVente(manteau); snprintf(SAISON[noel].etat, sizeof SAISON[noel].etat, "fermee"); DATE("2026-12-24"); int ferme = apEnVente(manteau); snprintf(SAISON[noel].etat, sizeof SAISON[noel].etat, "auto");
            verifier(force && !ferme, "l'admin peut ouvrir ou fermer une saison à la main");
            /* l'annonce, une fois par saison (décembre et janvier : la même) */
            tenuesForce = 1; oterDrap("mode:noel:2026"); int a1 = tenuesAnnoncer(), a2 = tenuesAnnoncer(); DATE("2027-01-02"); int a3 = tenuesAnnoncer(); tenuesForce = 0; M.infoT = 0;
            verifier(a1 && !a2 && !a3 && aDrap("mode:noel:2026"), "la saison est annoncée une seule fois");
            /* la boutique : la ligne « Tenues » en deuxième, puis plus rien hors saison */
            mondeEntrer("boutique", 1.5f, 1.5f); Habitant *h = atHabitant("Marchand Pistache"); verifier(h != NULL, "le Marchand Pistache"); if (!h) { P = garde; suivante(); break; }
            DATE("2027-02-20"); boutiqueOuvrir(h); int n0 = h->nvend, la = 0; for (int k = 0; k < h->nvend; k++) la |= !strcmp(h->vend[k], TENUES_LIGNE);
            DATE("2026-12-24"); boutiqueOuvrir(h); boutiqueOuvrir(h); verifier(!la && h->nvend == n0 + 1 && !strcmp(h->vend[1], TENUES_LIGNE), "la boutique a une ligne « Tenues » pendant la saison, une seule");
            MN.sel = 1; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .3f) { capture("86a-boutique-noel"); ATH.phase = 15; AT.t = 0; break; }
        if (ATH.phase == 15 && AT.t > .1f) { IN.a = 1; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .3f) {
            verifier(MN.page == PG_TENUES && TEN.n >= 7, "A ouvre les tenues de Noël");
            for (int k = 0; k < TEN.n; k++) if (TEN.piece[k] == apIdx("manteau-noel")) MN.sel = k;
            ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .5f) { capture("86b-tenues-noel"); ATH.phase = 16; AT.t = 0; break; }
        if (ATH.phase == 16 && AT.t > .1f) { P.argent = 100; IN.a = 1; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .1f) { int m = apIdx("manteau-noel");
            verifier(P.argent == 100 && !apLibre(m), "pas assez de pièces : rien n'est acheté"); P.argent = 20000; ATH.argent = P.argent; IN.a = 1; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .1f) { int m = apIdx("manteau-noel");
            verifier(apLibre(m) && P.argent == ATH.argent - grPrix(m) && lookPiece(&P.look, AP_HAUT) != m, "le manteau rejoint la garde-robe"); IN.a = 1; ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6 && AT.t > .1f) { verifier(lookPiece(&P.look, AP_HAUT) == apIdx("manteau-noel") && lookCoul(&P.look, AP_HAUT) == APP[apIdx("manteau-noel")].conseil, "A encore : le héros le met, en rouge");
            for (int k = 0; k < TEN.n; k++) if (TEN.piece[k] < 0) MN.sel = k;
            MN.msgT = 0; ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .5f) { capture("86c-toute-la-tenue"); ATH.phase = 17; AT.t = 0; break; }
        if (ATH.phase == 17 && AT.t > .1f) { int s = TEN.saison[MN.sel], t = 0; for (int i = 0; i < APN; i++) if (APP[i].saison == s && !apLibre(i)) t += grPrix(i);
            ATH.argent = P.argent - t * (100 - SAISON[s].remise) / 100; IN.a = 1; ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8 && AT.t > .1f) { int tout = 1, s = TEN.saison[MN.sel]; for (int i = 0; i < APN; i++) if (APP[i].saison == s && !apLibre(i)) tout = 0;
            verifier(tout && P.argent == ATH.argent, "toute la tenue : ce qui manquait, avec la remise"); IN.a = 1; ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9 && AT.t > .1f) {
            verifier(lookPiece(&P.look, AP_CHAPEAU) == apIdx("bonnet-pere-noel") && lookPiece(&P.look, AP_ACCESSOIRE) == apIdx("hotte-cadeaux"), "toute la tenue est portée"); IN.b = 1; ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && AT.t > .1f) { verifier(MN.page == PG_BOUTIQUE && MN.sel == 1, "B : retour à la boutique"); MN.page = PG_AUCUNE; DATE("2027-07-14");
            verifier(apLibre(apIdx("manteau-noel")), "en été, le manteau acheté reste dans la garde-robe"); M.nlignes = 0; MN.msgT = 0; MN.marchand = NULL; tenuesOuvrir();
            for (int k = 0; k < TEN.n; k++) if (TEN.piece[k] < 0) MN.sel = k;
            ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > .5f) { capture("86d-tenues-ete"); ATH.phase = 12; break; }
        if (ATH.phase == 12) { MN.page = PG_AUCUNE; AT.planche = 8; ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13 && AT.t > .3f) { capture("86e-saisons"); ATH.phase = 14; break; }
        if (ATH.phase == 14) { AT.planche = 0; for (int i = 0; i < ATC.n; i++) persoLiberer(&ATC.m[i]); ATC.n = 0; ATC.sorte = 0;
            if (date[0]) DATE(date); else unsetenv("ANIMONE_DATE");
            P = garde; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        #undef DATE
        break; }
    case 87: { /* l'Animopédia en 3D et le test de fluidité (demande de steve, 2026-12-22) */
        static unsigned char vus[2][MAX_ESP];
        if (ATH.phase == 0) {
            for (int i = 0; i < NESP; i++) { vus[0][i] = P.vus[i] != 0; vus[1][i] = P.attrapes[i] != 0; P.vus[i] = P.attrapes[i] = i < 12; }
            P.vus[20] = 1; M.nlignes = 0; menuOuvrir(); pageOuvrir(PG_DEX); MN.sel = 8; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .8f) { capture("87a-animopedia-3d"); verifier(DEX3.esp == 8 && ESP[8].charge, "l'Animopédia : l'Animone choisi tourne en 3D"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .1f) { MN.sel = 30; IN.a = 1; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .1f) { verifier(MN.page == PG_DEX && MN.msgT > 0, "un Animone jamais vu ne se montre pas en 3D"); MN.sel = 8; IN.a = 1; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .3f) {
            verifier(MN.page == PG_APERCU && APE.esp == 8 && pageLignes() >= 12 && !strcmp(lecteurNom(&APE.lect, &espece(8)->modele), "attente"), "A : l'Animone en grand, avec ses 12 animations");
            ATH.i = 0; MN.sel = modeleAnimIdx(&espece(8)->modele, "saut-de-joie"); ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5) {            /* une animation qui ne boucle pas : jouée, puis rejouée toute seule */
            if (APE.lect.t > .35f && !ATH.i) { ATH.i = 1; capture("87b-apercu-3d"); }
            if (ATH.i && APE.lect.t < .2f) { verifier(!strcmp(APE.anim, "saut-de-joie"), "l'animation choisie se rejoue toute seule"); IN.cam = 1; IN.zoomPlus = -.4f; ATH.phase = 6; AT.t = 0; break; }
            if (AT.t > 8) { verifier(0, "l'animation choisie se rejoue toute seule"); ATH.phase = 6; AT.t = 0; }
            break; }
        if (ATH.phase == 6) {
            verifier(APE.libre > 0 && APE.zoom < 3 && APE.zoom > APERCU_ZMIN, "le stick droit tourne et zoome l'Animone"); IN.gauche = 1; MN.sel = 0; ATH.i = 0; ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7) {            /* onze autres vus avant lui, puis le n° 21 (seulement aperçu) */
            if (AT.t < .1f) break;
            if (APE.esp != 20 && ATH.i++ < 20) { IN.gauche = 1; AT.t = 0; break; }
            verifier(APE.esp == 20 && ATH.i == 8, "gauche / droite : seulement les Animones qu'on a vus"); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8 && AT.t > .3f) { capture("87c-apercu-silhouette"); ATH.phase = 81; AT.t = 0; break; }
        if (ATH.phase == 81) { IN.b = 1; ATH.phase = 9; AT.t = 0; break; }        /* (la capture se fait à la fin de l'image) */
        if (ATH.phase == 9 && AT.t > .1f) {
            verifier(MN.page == PG_DEX && MN.sel == 20 && MN.premier == 20, "B : retour à l'Animopédia, sur le même Animone");
            for (int i = 0; i < NESP; i++) { P.vus[i] = vus[0][i]; P.attrapes[i] = vus[1][i]; }
            pageOuvrir(PG_OPTIONS); MN.sel = OPT_FLUIDITE; IN.a = 1; ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && AT.t > .3f) { verifier(MN.page == PG_FLUIDITE && FLU.etat == 0, "Options : le test de fluidité"); capture("87d-fluidite"); ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > .1f) { ATH.argent = 0; IN.a = 1; ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12) {
            if (FLU.etat == 1 && FLU.fait > FLU.n / 2 && !ATH.argent) { capture("87e-fluidite-en-cours"); ATH.argent = 1; }
            if (FLU.etat != 2) { if (AT.t > 120) { verifier(0, "le test de fluidité se termine"); MN.page = PG_AUCUNE; ATH.phase = 0; suivante(); } break; }
            int nb[FLU_GENRES] = {0}, tri = 1, juste = 1, mesures = 1, lourds = 0;
            for (int i = 0; i < FLU.n; i++) { FluMod *f = &FLU.m[i]; nb[f->genre]++; int trop = 0;
                for (int k = 0; k < FM_N; k++) if (FLU_LIM[f->genre][k] > 0 && f->m[k] > FLU_LIM[f->genre][k]) trop = 1;
                lourds += trop; if (trop != (f->note > 1)) juste = 0;
                if (i && f->note > FLU.m[i - 1].note) tri = 0;
                if (f->genre == FLU_ANIMONE && (f->m[FM_PRES] < 100 || f->m[FM_MEMOIRE] <= 0 || f->m[FM_LIRE] <= 0 || f->m[FM_DESSIN] <= 0)) { mesures = 0; SDL_Log("[test] pas mesuré : %s", f->nom); } }
            verifier(nb[FLU_ANIMONE] == NESP && nb[FLU_MEUBLE] > 20 && nb[FLU_DECOR] > 50, "le test de fluidité passe tous les Animones, les meubles et les décors");
            verifier(mesures && juste && tri && lourds == FLU.lourds, "chaque modèle est mesuré, les trop lourds sont comptés, le pire en premier");
            verifier(ESP_LUS <= ESP_GARDES, "les modèles mesurés ne restent pas en mémoire");
            { char *t = lireDonnee("fluidite.txt"); verifier(t && strstr(t, "trop lourds"), "le bilan est écrit dans fluidite.txt"); free(t); }
            { float pm[FLU_GENRES] = {0}; for (int i = 0; i < FLU.n; i++) { FluMod *f = &FLU.m[i]; if (f->m[FM_CARTE] > pm[f->genre]) pm[f->genre] = f->m[FM_CARTE]; }
              SDL_Log("[test] fluidité : %.0f s, %d trop lourds ; le plus de triangles : meuble %.0f, décor %.0f", FLU.duree, FLU.lourds, pm[FLU_MEUBLE], pm[FLU_DECOR]); }
            MN.sel = 0; ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13 && AT.t > .6f) { capture("87f-fluidite-resultat"); ATH.phase = 131; AT.t = 0; break; }
        if (ATH.phase == 131) { ATH.i = FLU.tous; IN.y = 1; ATH.phase = 14; AT.t = 0; break; }
        if (ATH.phase == 14 && AT.t > .1f) {
            verifier(FLU.tous != ATH.i && pageLignes() == (FLU.tous ? FLU.n : FLU.lourds), "Y : seulement les trop lourds, ou tous"); FLU.tous = 1;
            for (int i = 0; i < FLU.n; i++) if (FLU.m[i].genre == FLU_DECOR) { MN.sel = i; break; }
            ATH.phase = 15; AT.t = 0; break; }
        if (ATH.phase == 15 && AT.t > .4f) { capture("87g-fluidite-decor"); ATH.phase = 151; AT.t = 0; break; }
        if (ATH.phase == 151) { IN.b = 1; ATH.phase = 16; AT.t = 0; break; }
        if (ATH.phase == 16 && AT.t > .1f) { verifier(MN.page == PG_OPTIONS && MN.sel == OPT_FLUIDITE, "B : retour aux options"); MN.page = PG_AUCUNE; ATH.phase = 0; suivante(); }
        break; }
    case 88: { /* chaque attaque a son geste et son effet (demande de steve, 2026-12-22) ; ANIMONE3D_ATTAQUES=toutes ou <id>,<id>… : les photographier */
        static const char *FAM[12] = {"bipede", "quadrupede", "oiseau", "dragon", "griffon", "slime", "poisson", "serpent", "insecte", "tentacules", "fantome", "roulant"};
        static const float MOM[4] = {.24f, .43f, .56f, .72f};
        static int esp[12], appels, tris, touche; static char pire[40]; const char *photos = getenv("ANIMONE3D_ATTAQUES");
        if (ATH.phase == 0) {
            int sans = 0, pareils = 0, gestes = 0, vols = 0, impacts = 0, ug[GE_N] = {0}, uv[VO_N] = {0}, ui[IM_N] = {0}, na = 1, contact = 1;
            for (int i = 0; i < NATT; i++) { const RecetteFx *q = recettePour(i); if (!q) { sans++; SDL_Log("[test] %s : pas de recette", ATT[i].id); continue; }
                ug[gesteAttaque(i, "bipede")] = uv[q->vol] = ui[q->impact] = 1;
                for (int k = 0; k < i; k++) { const RecetteFx *w = recettePour(k); if (w && w->geste == q->geste && w->charge == q->charge && w->vol == q->vol && w->impact == q->impact && w->forme == q->forme && !memcmp(&w->c1, &q->c1, sizeof w->c1)) { pareils++; SDL_Log("[test] %s et %s : le même effet", ATT[i].id, ATT[k].id); } } }
            for (int i = 0; i < GE_N; i++) gestes += ug[i];
            for (int i = 0; i < VO_N; i++) vols += uv[i];
            for (int i = 0; i < IM_N; i++) impacts += ui[i];
            SDL_Log("[test] %d attaques : %d gestes, %d trajets, %d arrivées", NRECFX, gestes, vols, impacts);
            verifier(NRECFX >= 150 && !sans && !pareils, "les 150 attaques ont chacune leur effet, tous différents"); verifier(gestes >= 18 && vols >= 25 && impacts >= 35, "au moins 18 gestes, 25 trajets et 35 arrivées");
            for (int f = 0; f < 12; f++) { esp[f] = 0; for (int i = 0; i < NESP; i++) { char n[96]; snprintf(n, sizeof n, "animones/%s.json", ESP[i].id); cJSON *j = lireJSON(n); int ok = !strcmp(jstr(j, "squelette", ""), FAM[f]); cJSON_Delete(j); if (ok) { esp[f] = i; break; } }
                Modele *m = &espece(esp[f])->modele; for (int g = 0; g < GE_N; g++) na &= modeleAnimIdx(m, GESTES3D[g].anim) >= 0;
                na &= modeleAnimIdx(m, "coup-fort") >= 0; }
            verifier(na, "les 12 squelettes ont tous les gestes");
            V3 de = v3(-1.4f, 0, 1.3f), vers = v3(1.5f, 0, -1.4f);
            for (int g = 0; g < GE_N; g++) { V3 p = gesteChemin(g, .5f, de, vers), q = gesteChemin(g, .999f, de, vers); float d = vlen(vsub(vers, p)); if (GESTES3D[g].chemin == GC_PLACE ? vlen(vsub(p, de)) > .01f : d > 1.1f) contact = 0; if (vlen(vsub(q, de)) > .05f) contact = 0; }
            verifier(contact, "au moment du coup, les attaques de près touchent la cible, puis le lanceur revient à sa place");
            { int a = attIdx("flocon"), g0 = RECFX_LUES; if (a < 0) a = 0; char garde[20]; snprintf(garde, sizeof garde, "%s", ATT[a].anim); snprintf(ATT[a].anim, sizeof ATT[a].anim, "vent"); RECFX_LUES = 0; verifier(g0 && !recettePour(a) && recettePour(attIdx("grele")), "un effet changé dans l'atelier passe avant la recette"); snprintf(ATT[a].anim, sizeof ATT[a].anim, "%s", garde); RECFX_LUES = 0; }
            /* une vraie attaque, jouée jusqu'au bout */
            C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); M.nlignes = 0; OPT.rencontres = 0; combatDemarrer(esp[1], 12); B.etat = B_SUITE; B.nev = B.iev = 0; B.tev = 0; B.intro = 5; B.sauvage.pv = B.sauvage.pvmax;
            evAjout(EV_ATT, 0, typeIdx("feuille"), "liane-fouet"); evMsg("…"); touche = 0; appels = tris = 0; ATH.i = 0; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1) { if (B.attT > 0 && ATT_U > .4f && ATT_U < .6f && B.attGeste == gesteAttaque(attIdx("liane-fouet"), bModele(0)->famille) && !strcmp(lecteurNom(&B.lect[0], bModele(0)), GESTES3D[B.attGeste].anim)) touche = 1;
            if (touche && B.attT <= 0) { verifier(!strcmp(lecteurNom(&B.lect[1], bModele(1)), "coup-recu") || B.coupJoue, "en combat : le geste, l'effet et le coup reçu s'enchaînent"); ATH.phase = 2; AT.t = 0; ATH.i = 0; }
            else if (AT.t > 5) { verifier(0, "en combat : le geste, l'effet et le coup reçu s'enchaînent"); ATH.phase = 2; ATH.i = 0; }
            break; }
        if (ATH.phase == 2) {      /* toutes les attaques, à quatre moments, par des Animones de toutes les familles */
            if (ATH.i > 1 && STATS_IMAGE.appels > appels) { appels = STATS_IMAGE.appels; snprintf(pire, sizeof pire, "%s", ATT[(ATH.i - 1) / 4].id); }
            if (ATH.i > 1 && STATS_IMAGE.triangles > tris) tris = STATS_IMAGE.triangles;
            int a = ATH.i / 4, k = ATH.i % 4;
            if (a >= NATT) { SDL_Log("[test] effets d'attaque : %d appels au plus (%s), %d triangles", appels, pire, tris); verifier(appels <= 300 && tris <= 150000, "le budget d'une image tient pendant toutes les attaques"); ATH.phase = 3; break; }
            if (!k) { P.equipe[B.moi].esp = esp[a % 12]; B.lect[0] = lecteurNeuf(); espece(esp[a % 12]); }
            { const char *c = getenv("ANIMONE3D_ATTAQUES_COTE"); atFigerAttaque(a, MOM[k], c ? atoi(c) : 0, dt); }      /* 1 : attaquées par l'adversaire */
            static const char *VUES[] = {"meteore", "arc-en-ciel", "raz-de-maree", "morsure-nocturne", "soleil-ardent", "zero-absolu", "orage-calin", "tempete-florale"};
            int voir = 0; if (photos && !strcmp(photos, "toutes")) voir = 1; else if (photos) { char l[400], c[48]; snprintf(l, sizeof l, ",%s,", photos); snprintf(c, sizeof c, ",%s,", ATT[a].id); voir = strstr(l, c) != NULL; }
            for (int i = 0; i < 8; i++) if (!strcmp(VUES[i], ATT[a].id) && k == (i == 0 || i == 1 ? 1 : 2)) voir |= 2;
            if (voir) { char n[60]; if (voir & 1) snprintf(n, sizeof n, "att-%s-%d", ATT[a].id, k); else snprintf(n, sizeof n, "88-%s", ATT[a].id); capture(n); }
            ATH.i++; break; }
        if (ATH.phase == 3) { P.equipe[B.moi].esp = 0; B.attT = 0; B.attAtt = -1; B.issue = 3; combatFinir(); C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 89: { /* celui qui parle : son visage au-dessus du dialogue (demande de steve, 2026-12-22 : « ajoute sur les dialogues les visages avec expression ») */
        Habitant *h = atHabitant("Lili");
        if (ATH.phase == 0) {
            verifier(exprDuTexte("Haha, trop drôle !") == EX_RIRE && exprDuTexte("Grr... Dégage !") == EX_COLERE && exprDuTexte("Snif... il est parti.") == EX_PLEURE && exprDuTexte("QUOI ?! Incroyable !") == EX_SURPRISE
                     && exprDuTexte("Je me demande où il va...") == EX_PENSIF && exprDuTexte("Merci beaucoup !") == EX_JOIE && exprDuTexte("La route est au nord.") == EX_NEUTRE, "l'expression se lit dans les mots");
            char e[60] = "Lili : [colere] Bonjour."; int x = exprEtiquette(e); verifier(x == EX_COLERE && !strcmp(e, "Lili : Bonjour."), "une étiquette choisit l'expression, et ne s'écrit pas"); snprintf(e, sizeof e, "Lili : [pas une expression] Oui"); verifier(exprEtiquette(e) == -1 && strstr(e, "[pas"), "un autre texte entre crochets reste");
            heureForcee = 14; mondeEntrer("bourg-trefle", 24.5f, 7.7f); h = atHabitant("Lili"); if (!h) { verifier(0, "Lili est là"); ATH.phase = 0; suivante(); break; }
            h->action = PA_IMMOBILE; h->marche = 0; h->angle = 0; h->x = 24.5f; h->z = 6.5f; h->salue = 1; M.angle = PI; M.camAngle = 1.f; M.nlignes = 0; M.ligne = 0;
            dire("Lili : Haha ! Ton Animone m'a chatouillé le nez, c'était trop drôle !"); dire("Lili : Grr ! Quelqu'un a marché sur mes fleurs. Ça suffit !"); dire("Lili : [pleure] Snif... Elles étaient si belles."); dire("Lili : Quoi ?! Tu m'en rapportes ? Incroyable !"); dire("Tu reçois 1 x Potion !");
            ATH.phase = 1; AT.t = 0; break; }
        if (!h) { verifier(0, "Lili est là"); ATH.phase = 0; suivante(); break; }
        if (ATH.phase >= 1 && ATH.phase <= 4) { static const int EX[4] = {EX_RIRE, EX_COLERE, EX_PLEURE, EX_SURPRISE}; static const char *NO[4] = {"89a-rire", "89b-colere", "89c-pleure", "89d-surprise"}; int k = ATH.phase - 1;
            if (AT.t > .7f && AT.t - dt <= .7f) { capture(NO[k]); verifier(DV.qui == &h->pm && DV.expr == EX[k] && h->pm.expr == EX[k] && !strncmp(M.lignes[k], "Lili : ", 7) && strncmp(DV.reste, "Lili", 4), k == 0 ? "Lili rit" : k == 1 ? "Lili se fâche" : k == 2 ? "Lili pleure (étiquette)" : "Lili est surprise");
                if (!k) verifier(h->pm.parle > 0 && JOUEUR.expr == EX_JOIE, "sa bouche bouge, et le héros sourit"); }
            if (AT.t < .9f) break;
            M.ligne++; ATH.phase++; AT.t = 0; break; }
        if (ATH.phase == 5) { if (AT.t < .2f) break; verifier(!DV.qui, "une ligne sans personne : pas de portrait"); M.nlignes = 0; M.ligne = 0; ATH.phase = 6; AT.t = 0; break; }
        if (AT.t < .2f) break;
        verifier(!DV.ligne[0] && h->pm.expr == 0 && JOUEUR.expr == 0, "le dialogue fini, chacun reprend son visage"); ATH.phase = 0; suivante(); break; }
    case 90: { /* la roue des gestes, et les habitants qui réagissent (demande de steve, 2026-12-22) */
        Habitant *h = atHabitant("Lili");
        if (ATH.phase == 0) { mondeEntrer("bourg-trefle", 24.5f, 8.4f); h = atHabitant("Lili"); if (!h) { ATH.phase = 0; suivante(); break; }
            h->action = PA_IMMOBILE; h->marche = 0; h->angle = 1.5f; h->x = 24.5f; h->z = 6.5f; h->salue = 0; RE.carte[0] = 0; RE.force = 1; M.angle = PI; M.camAngle = 1.15f; CAMERA.voulu = CAMERA.dist = 5; M.nlignes = 0; srand(3); IN.geste = 1; ATH.phase = 1; AT.t = 0; break; }
        if (!h) { ATH.phase = 0; suivante(); break; }
        if (ATH.phase == 1) { if (AT.t > .4f && AT.t - dt <= .4f) capture("90a-roue"); if (AT.t < .5f) break; verifier(RG.on, "la roue des gestes s'ouvre"); IN.mx = 1; ATH.phase = 2; break; }
        if (ATH.phase == 2) { verifier(RG.sel == GE_APPLAUDIR, "le stick choisit le geste"); RG.sel = GE_DANSER; IN.a = 1; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3) { if (AT.t > 1.4f && AT.t - dt <= 1.4f) capture("90b-danse"); if (AT.t < 1.5f) break;
            verifier(!RG.on && JOUEUR.geste == GE_DANSER && JOUEUR.gw > .9f, "le héros danse"); verifier(h->pm.geste == GE_DANSER && RE.h[h - C.pnj].bulle[0], "Lili danse aussi, et dit un mot");
            IN.my = -1; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { IN.my = -1; if (AT.t < .15f) break; verifier(!JOUEUR.geste && h->pm.geste != GE_DANSER, "marcher arrête la danse"); M.x = 24.5f; M.z = 8.3f; M.angle = PI; M.vitesse = 0; M.camAngle = 1.15f; h->angle = 1.5f; h->salue = 0; RE.carte[0] = 0; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5) { if (AT.t > .9f && AT.t - dt <= .9f) capture("90c-reaction"); if (AT.t < 1.f) break;
            verifier(RE.h[h - C.pnj].bulleT > 0 && fabsf(angleVers(0, reactAngle(h) - h->angle, 1)) < .6f, "Lili se tourne vers le héros et lui parle"); SDL_Log("[test] elle dit : %s", RE.h[h - C.pnj].bulle);
            { int vides = 0; char b[120]; for (int k = 0; k < 300; k++) { reactionTexte(b, sizeof b); if (!b[0] || strchr(b, '{')) vides++; } verifier(!vides, "ses phrases sont toutes complètes"); }
            { cJSON *g = cJSON_GetObjectItem(reactionsJSON(), "gestes"); int ok = 1; for (int k = 1; k < GE_EMOTES; k++) if (!cJSON_GetArraySize(cJSON_GetObjectItem(g, GESTES[k].nom))) ok = 0; verifier(ok, "une réponse pour chaque geste de la roue"); }
            M.x = 31.5f; M.z = 11.8f; ATH.phase = 6; AT.t = 0; break; }
        if (AT.t < 4.5f) break;
        verifier(fabsf(h->angle - 1.5f) < .1f, "le héros parti, elle reprend sa place"); RE.force = 0; RE.carte[0] = 0; ATH.phase = 0; suivante(); break; }
    case 91: { /* le mode photo : pose, visage, Animones, filtre, cadre (demande de steve, 2026-12-22) */
        static int n0; static const int REG[4][PL_N] = {{GE_VICTOIRE, 0, 0, 1, 1, 1, PF_CHAUD, PC_POLAROID}, {GE_COEUR, 0, 1, 1, 2, 0, PF_REVE, PC_COEURS}, {GE_ETOILE, 0, 0, 0, 2, 1, PF_BD, PC_ETOILES}, {GE_ASSIS, EX_CLIN + 1, 7, 1, 1, 2, PF_SEPIA, PC_CARTE}};
        if (ATH.phase == 0) { mondeEntrer("bourg-trefle", 33.5f, 30.5f); M.angle = PI; M.nlignes = 0; albumOuvrir(); n0 = AL.n; IN.y = 1; ATH.phase = 1; ATH.i = 0; AT.t = 0; break; }
        if (ATH.phase == 1) { if (AT.t < .3f) break; verifier(PHO.on && !AL.ouvert, "l'album : « Prendre une photo » ouvre le mode photo"); int s = PHO.v[PL_FILTRE]; PHO.sel = PL_FILTRE; IN.droite = 1; ATH.phase = 2; PHO.v[PL_FILTRE] = s; AT.t = 0; break; }
        if (ATH.phase == 2) { if (AT.t < .1f) break; verifier(PHO.v[PL_FILTRE] == 1, "la croix change le filtre"); ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3) { for (int l = 0; l < PL_N; l++) PHO.v[l] = REG[ATH.i][l]; PHO.cache = ATH.i > 0; if (AT.t > .7f && AT.t - dt <= .7f) { char b[20]; snprintf(b, sizeof b, "91%c-photo", 'a' + ATH.i); capture(b); }
            if (AT.t > .8f && AT.t - dt <= .8f) IN.a = 1;
            if (AT.t < 1.3f) break; if (++ATH.i < 4) { AT.t = 0; break; }
            verifier(AL.n == (n0 + 4 > MAXPHOTOS ? MAXPHOTOS : n0 + 4), "quatre photos dans l'album"); { GLenum er = glGetError(); verifier(!er, "les filtres se dessinent sans erreur"); }
            IN.menu = 1; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { if (AT.t < .3f) break; verifier(!PHO.on && AL.ouvert && AL.vue == AL.n - 1 && !JOUEUR.geste, "« Voir » ouvre la photo dans l'album"); capture("91e-album"); ATH.phase = 5; AT.t = 0; break; }
        if (AT.t < .2f) break;
        while (AL.n > n0) albumJeter(AL.n - 1); AL.ouvert = 0; AL.vue = -1; memset(PHO.v, 0, sizeof PHO.v); PHO.v[PL_SENS] = 0; PHO.v[PL_REGARD] = PHO.v[PL_ANIMONE] = 1; ATH.phase = 0; suivante(); break; }
    case 92: { /* le héros pêche pour de vrai ; les visages en combat (demandes de steve, 2026-12-22) */
        int lx, lz, ex, ez;
        if (ATH.phase == 0) { mondeEntrer("bourg-trefle", 1.5f, 1.5f); if (!atBordEau(&lx, &lz, &ex, &ez)) { verifier(0, "un bord de l'eau"); suivante(); break; }
            M.x = lx + .5f; M.z = lz + .5f; M.y = hauteurSol(M.x, M.z); M.angle = atan2f((float)ex, (float)ez); M.camAngle = M.angle + PI / 2 + .35f; M.nlignes = 0; MN.page = PG_AUCUNE;
            verifier(pecheEssayer() && JOUEUR.geste == GE_LANCE_LIGNE, "il lance la ligne"); PE.attente = 2.2f; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1) { if (AT.t > .35f && AT.t - dt <= .35f) capture("92a-lance"); if (AT.t > 1.7f && AT.t - dt <= 1.7f) { capture("92b-attend"); verifier(JOUEUR.geste == GE_PECHER, "il attend, la canne à la main"); }
            if (PE.etat != PE_TOUCHE && AT.t < 4) break; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2) { if (AT.t > .3f && AT.t - dt <= .3f) { capture("92c-mord"); verifier(JOUEUR.geste == GE_TOUCHE, "ça mord : il sursaute"); IN.a = 1; ATH.phase = 3; AT.t = 0; } break; }
        if (ATH.phase == 3) { if (AT.t < .6f) break; verifier(JOUEUR.geste == GE_FERRER, "il mouline, penché en arrière"); capture("92d-ferre"); PE.objet = 0; PE.esp = espIdx("goutelette"); PE.niv = 4; PE.reussis = 2; PE.aiguille = PE.zone + PE.zoneL / 2; ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4) { if (AT.t < .05f) break; PE.aiguille = PE.zone + PE.zoneL / 2; IN.a = 1; ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5) { if (AT.t > .55f && AT.t - dt <= .55f) { capture("92e-prise"); verifier(PE.etat == PE_SORT && JOUEUR.geste == GE_PRISE, "l'Animone bondit hors de l'eau"); }
            if (ETAT != E_COMBAT && AT.t < 3) break; verifier(ETAT == E_COMBAT && B.sauvage.esp == espIdx("goutelette"), "puis le combat commence"); ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6) { ETAT = E_MONDE; M.versCombat = 0; mondeEntrer("route-1", 12.5f, 8.5f); Habitant *h = atHabitant("Jules"); if (!h) { ATH.phase = 0; suivante(); break; }
            char k[80]; cleDresseur(h, k, sizeof k); oterDrap(k); atDevant(h); parler(); M.ligne = M.nlignes ? M.nlignes - 1 : 0; IN.a = 1; ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7) { if (M.nlignes && fmodf(AT.t, .3f) < dt) IN.a = 1; if ((ETAT != E_COMBAT || B.etat != B_MENU) && AT.t < 12) { if (ETAT == E_COMBAT && fmodf(AT.t, .3f) < dt) IN.a = 1; break; }
            verifier(ETAT == E_COMBAT && B.dresseur && combatVisageDe(1) == EX_DECIDE, "Jules a l'air décidé"); Ev e; memset(&e, 0, sizeof e); e.type = EV_KO; e.cote = 1; combatVisages(&e); ATH.phase = 8; AT.t = 0; break; }
        if (AT.t > .5f && AT.t - dt <= .5f) { capture("92f-visages-combat"); verifier(combatVisageDe(1) == EX_TRISTE && combatVisageDe(0) == EX_RIRE, "son Animone est K.O. : il est triste, le héros est ravi"); }
        if (AT.t < .7f) break;
        ETAT = E_MONDE; M.versCombat = 0; M.nlignes = 0; memset(&VISC, 0, sizeof VISC); H.noeud = NULL; H.approche = -1; ATH.phase = 0; suivante(); break; }
    case 93: { /* les Animones vivent sur les cartes (demande de steve, 2026-12-22) : sauvages visibles qu'on attaque en marchant dessus et qui
                  s'enfuient, chacun dans son milieu ; les variantes rares ; l'Animone qui suit se déplace selon son squelette */
        static Partie garde; static float d0; Sauvage *s = &SVG.s[0];
        int renard = espIdx("braisou"), oiseau = espIdx("plumin"), fantome = espIdx("fantochat"), poisson = espIdx("koimaje"), slime = -1;
        for (int i = 0; i < NESP && slime < 0; i++) if (!strcmp(ESP[i].squelette, "slime")) slime = i;
        if (ATH.phase == 0) {
            garde = P; SVG.force = 2; OPT.rencontres = 1; heureForcee = 12; snprintf(meteoForcee, sizeof meteoForcee, "beau"); M.monture = M.surf = 0; PHYS_EAU = 0; M.nlignes = 0; MN.page = PG_AUCUNE; V.calin = V.choix = 0;
            soignerEquipe(); CAMERA.voulu = 7; C.id[0] = 0; mondeEntrer("route-1", 8.5f, 15.5f); promeneursPlacer(M.x, M.z);   /* (l'étape d'avant finit sur la même carte) */
            verifier(NPROM == 0 && sauvagesActifs(), "sur une route, les sauvages remplacent les promeneurs de décor");
            verifier(habitatDe(&ESP[renard], 0) == HAB_SOL && habitatDe(&ESP[poisson], 0) == HAB_EAU && habitatDe(&ESP[oiseau], 0) == HAB_ARBRE && habitatDe(&ESP[fantome], 0) == HAB_NUIT
                     && habitatDe(&ESP[espIdx("pingouillet")], 0) == HAB_SOL && habitatDe(&ESP[renard], 2) == HAB_EAU, "l'habitat suit le squelette (sauf si la fiche en décide autrement)");
            { const Modele *mo = &espece(renard)->modele; verifier(mo->coiffe.y > .9f && fabsf(mo->coiffe.z - .2f) < .12f, "l'accessoire d'une variante se pose sur le crâne, pas sur le museau"); }
            verifier(!sauvageNaitre(s, fantome, 5, 0), "à midi, pas de fantôme dehors");
            heureForcee = 23; verifier(sauvageNaitre(s, fantome, 5, 0), "la nuit, les fantômes sortent"); heureForcee = 12;
            sauvagesMaj(.03f); verifier(s->etat == SV_PART, "le jour se lève : le fantôme s'efface");
            verifier(sauvageNaitre(s, oiseau, 5, 0) && s->etat == SV_PERCHE && s->y > hauteurSol(s->x, s->z) + .8f && C.cime[(int)s->z][(int)s->x] > 0, "un oiseau se pose en haut d'un arbre");
            int eau = 0; for (int k = 0; k < 8 && !eau; k++) for (int z = 0; z < C.H && !eau; z++) for (int x = 0; x < C.L && !eau; x++) if (svEau(x, z)) { M.x = x + .5f; M.z = z + 4.5f; eau = sauvageNaitre(s, poisson, 5, 0); }
            verifier(eau && C.bloque[(int)s->z][(int)s->x] == 2, "un poisson nage dans l'eau de la carte");
            { Mon v = nouveauMon(renard, 7), w; v.variante = varianteIdx("royale"); cJSON *j = monVersJSON(&v, 0); verifier(v.variante > 0 && monDeJSON(j, &w, 0) && w.variante == v.variante, "la variante est gardée dans la sauvegarde et les échanges"); cJSON_Delete(j); }
            { int n = 0; for (int i = 0; i < 6000; i++) n += varianteTirage() > 0; verifier(n > 50 && n < 160, "une variante rare sur soixante rencontres environ"); }
            /* un timide, sur le chemin, qui nous regarde arriver */
            memset(&SVG.s, 0, sizeof SVG.s); M.x = 8.5f; M.z = 15.5f; int ok = 0;
            for (int z = 6; z < C.H - 5 && !ok; z++) for (int x = 3; x < C.L - 3 && !ok; x++) { ok = 1; for (int q = -4; q <= 3; q++) if (!svSol(x, z + q) || C.niv[z + q][x] != C.niv[z][x]) ok = 0; if (ok) { M.x = x + .5f; M.z = z + 3.5f; } }
            verifier(ok, "une allée libre sur la Route 1"); M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; M.camAngle = 0; M.vitesse = 0; M.suiv = v3(M.x + .8f, M.y, M.z + .6f); M.ntrace = 0;
            sauvageNaitre(s, renard, 6, 0); s->x = M.x; s->z = M.z - 2.8f; s->angle = s->al.angle = 0; s->timide = 1; s->etat = SV_CALME; s->pause = 9; s->taille = 1; s->m.brillant = 0; s->m.teinte = 0; s->m.variante = varianteIdx("fleurie");
            d0 = svDist(s); ATH.vuCombat = 0; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1) {
            if (s->etat == SV_ALERTE && AT.t > .2f && !ATH.vuCombat) { ATH.vuCombat = 1; capture("93a-il-nous-voit"); }
            if (s->etat == SV_FUIT && s->t > .7f) { verifier(ATH.vuCombat && svDist(s) > d0 + 1, "un timide nous voit et s'enfuit"); capture("93b-il-s-enfuit"); ATH.phase = 2; AT.t = 0; }
            else if (AT.t > 6) { verifier(0, "un timide s'enfuit"); ATH.phase = 2; AT.t = 0; }
            break; }
        if (ATH.phase == 2) {        /* un curieux : on lui marche dessus */
            if (AT.t < .3f) break;
            sauvageNaitre(s, renard, 6, 0); s->x = M.x; s->z = M.z - 2.2f; s->angle = 0; s->timide = 0; s->etat = SV_CALME; s->pause = 9; s->taille = 1; s->m.brillant = 0; s->m.teinte = 0; s->m.variante = varianteIdx("fleurie");
            SVG.paix = 0; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3) {
            if (ETAT == E_COMBAT) { verifier(B.sauvage.esp == renard && B.sauvage.variante == varianteIdx("fleurie") && B.sauvage.niv == diffNiveau(6 + ngBonus(1)), "marcher sur un sauvage lance le combat, avec celui qu'on voyait");
                ATH.phase = 4; AT.t = 0; break; }
            IN.my = -1; if (AT.t > 4) { verifier(0, "marcher sur un sauvage lance le combat"); ATH.phase = 6; AT.t = 0; } break; }
        if (ATH.phase == 4) { if (B.etat == B_INTRO && fmodf(AT.t, .4f) < 1 / 30.f && AT.t > 2) IN.a = 1;
            if (AT.t > 1.8f && AT.t < 1.8f + 1.5f / 30) capture("93c-combat-variante");
            if (B.etat == B_MENU && AT.t > 2.2f) { B.issue = 3; combatFinir(); ATH.phase = 5; AT.t = 0; } else if (AT.t > 15) { verifier(0, "le menu du combat"); ATH.phase = 5; AT.t = 0; ETAT = E_MONDE; } break; }
        if (ATH.phase == 5) { if (AT.t < .2f) break; verifier(ETAT == E_MONDE && !s->on && SVG.combat < 0 && SVG.paix > 0, "de retour sur la carte, il n'est plus là"); ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6 || ATH.phase == 8) {      /* celui qui suit : un oiseau vole, un slime rebondit */
            int e = ATH.phase == 6 ? oiseau : slime; if (!AT.t || P.equipe[0].esp != e) { P.equipe[0] = nouveauMon(e, 8); P.n = 1; memset(&M.suivAl, 0, sizeof M.suivAl); M.suivLect = lecteurNeuf(); C.id[0] = 0; mondeEntrer("bourg-trefle", 26.5f, 18.5f); M.camAngle = 0.5f; CAMERA.voulu = 4.5f; AT.t = .01f; ATH.k = 0; break; }
            IN.mx = -1; float h = 0; allureMatrice(&M.suivAl, &ESP[e], &h); ATH.k = fmaxf(ATH.k, h);
            if (AT.t > 1.2f && (e != slime || h > .12f || AT.t > 3)) { verifier(e == oiseau ? h > .7f && !strcmp(lecteurNom(&M.suivLect, &espece(e)->modele), "course") : ATH.k > .12f, e == oiseau ? "l'oiseau qui nous suit vole" : "le slime qui nous suit rebondit");
                capture(e == oiseau ? "93d-suivi-oiseau" : "93e-suivi-slime"); ATH.phase++; AT.t = 0; }
            break; }
        if (ATH.phase == 7) { if (AT.t < .1f) break;
            M.vitesse = 0; for (int k = 0; k < 60; k++) allureMaj(&M.suivAl, &ESP[oiseau], 0, M.suivAl.angle, 1 / 30.f);
            float h; allureMatrice(&M.suivAl, &ESP[oiseau], &h); verifier(h < .01f, "à l'arrêt, il se repose par terre"); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 9) { if (AT.t < .1f) break;     /* défier un Animone du village */
            verifier(NPROM > 0, "les Animones du village sont là"); int n = NPROM; if (n) { PROM[0].x = M.x; PROM[0].z = M.z - 1; M.angle = PI; }
            verifier(n && promeneurParler() && V.choix && V.nchoix == 3, "A devant un Animone du village : le défier, le caresser, le laisser"); V.choix = 0; promeneurChoix(0);
            verifier(ETAT == E_COMBAT && NPROM == n - 1, "on peut le défier"); B.issue = 3; combatFinir(); M.infoT = M.banniere = 0; AT.planche = 9; AT_VARLIGNES = 0; ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && AT.t > .3f) { capture("93f-variantes"); ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > .1f) { AT_VARLIGNES = 1; ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12 && AT.t > .3f) { capture("93g-variantes"); ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13 && AT.t > .1f) { AT.planche = 0; SVG.force = 1; C.id[0] = 0; mondeEntrer("lac-cache", 11.5f, 10.5f);
            for (int k = 0; k < 400; k++) { int x = 4 + varAlea(C.L - 8), z = 6 + varAlea(C.H - 9); if (svSol(x, z) && !C.herbe[z][x] && svEau(x, z - 2)) { M.x = x + .5f; M.z = z + .5f; break; } }      /* au bord de l'eau */
            M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; M.suiv = v3(M.x + .8f, M.y, M.z + .4f); M.ntrace = 0; M.camAngle = 0;
            for (int k = 0; k < 30 && !SVG.s[0].on; k++) sauvageNaitre(&SVG.s[0], poisson, 5, 0); sauvageNaitre(&SVG.s[1], oiseau, 5, 0);
            CAMERA.voulu = 9; ATH.phase = 14; ATH.i = 0; AT.t = 0; break; }
        if (ATH.phase == 14) {       /* on les laisse vivre un moment : jamais dans un mur, et l'image reste légère */
            for (int i = 0; i < MAX_SAUV; i++) { Sauvage *q = &SVG.s[i]; if (!q->on || q->etat == SV_VOL || q->etat == SV_PERCHE) continue;
                int b = C.bloque[(int)q->z][(int)q->x]; if (q->hab == HAB_EAU ? b != 2 : b == 1 || b == 2) ATH.i++; }
            if (ETAT == E_COMBAT) { B.issue = 3; combatFinir(); }
            if (AT.t > 12) { int n = 0, dansEau = 0; for (int i = 0; i < MAX_SAUV; i++) if (SVG.s[i].on) { n++; dansEau += SVG.s[i].hab == HAB_EAU; }
                verifier(n >= 3 && ATH.i == 0, "plusieurs sauvages vivent autour du lac, chacun dans son milieu"); SDL_Log("[test] lac : %d sauvages dont %d dans l'eau, %d appels, %d triangles", n, dansEau, STATS_IMAGE.appels, STATS_IMAGE.triangles);
                verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "budget d'une image avec les sauvages (300 appels, 150 000 triangles)"); capture("93h-lac"); ATH.phase = 15; AT.t = 0; }
            break; }
        if (ATH.phase == 15 && AT.t > .1f) { SVG.force = 0; sauvagesCarte(); P = garde; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; CAMERA.voulu = CAM_CRANS[1]; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 94: { /* les vraies ombres et les lumières de la nuit (idées 3 et 4 choisies par steve, 2026-12-22 ; eclairage.h) */
        static const struct { const char *carte; float x, z, cam, dist, h; const char *nom; } V94[] = {
            {"bourg-trefle", 30.5f, 12.5f, .3f, 11, 8.5f, "94a-ombres-matin"}, {"bourg-trefle", 30.5f, 12.5f, .3f, 11, 13, "94b-ombres-midi"},
            {"bourg-trefle", 30.5f, 12.5f, .3f, 11, 18.3f, "94c-ombres-soir"}, {"bourg-trefle", 30.5f, 12.5f, .3f, 11, 22, "94d-village-nuit"},
            {"bourg-trefle", 30.5f, 12.5f, .3f, 5, 22, "94e-pres-nuit"},
            {"village-sakura", 8.5f, 5.5f, .2f, 9, 20.4f, "94f-sakura-crepuscule"}, {"noirmarais", 11.5f, 10.5f, .2f, 9, 22, "94g-marais-nuit"}, {"maison-rose", 4.5f, 3.5f, 0, 6, 21.9f, "94h-interieur-soir"}};
        #define NV94 (int)(sizeof V94 / sizeof *V94)
        if (ATH.phase == 0) { snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; M.nlignes = 0; MN.page = PG_AUCUNE; ATH.i = 0; ATH.phase = 1;
            verifier(EG.pret == 1, "les cartes d'ombre et de lumière sont prêtes");
            heureForcee = 8; float ox = soleilDirection(v3(0, 1, 0)).x; heureForcee = 18; float ox2 = soleilDirection(v3(0, 1, 0)).x;
            verifier(ox > .3f && ox2 < -.3f, "le soleil passe d'est en ouest : les ombres tournent avec l'heure");
            heureForcee = 13; float jour = allumeHeure(); heureForcee = 22; float soir = allumeHeure(); heureForcee = 2; float tard = allumeHeure();
            verifier(jour == 0 && soir > .99f && tard > .3f && tard < .9f, "les vitres : éteintes le jour, allumées le soir, quelques-unes seulement en pleine nuit");
            Mesh *lampe = meubleMesh("lampe", 0); NLUMP = 0; meubleLumiere(lampe, m4trans(v3(5, 0, 5))); meubleLumiere(meubleMesh("table", 0), m4id());
            verifier(NLUMP == 1 && fabsf(LUMP[0].p.x - 5) < .3f && LUMP[0].p.y > .5f, "une lampe posée chez soi éclaire, une table non"); NLUMP = 0; }
        if (ATH.phase == 1) {
            if (ATH.i >= NV94) { ATH.phase = 3; AT.t = 0; OPT_OMBRES = OPT_LUMIERES = 0; C.id[0] = 0; heureForcee = 22; mondeEntrer("bourg-trefle", 30.5f, 12.5f); break; }
            heureForcee = V94[ATH.i].h; int neuf = strcmp(C.id, V94[ATH.i].carte);
            if (neuf) { C.id[0] = 0; mondeEntrer(V94[ATH.i].carte, V94[ATH.i].x ? V94[ATH.i].x : 3.5f, V94[ATH.i].z ? V94[ATH.i].z : 3.5f); if (!V94[ATH.i].x) voyager(V94[ATH.i].carte); }
            if (V94[ATH.i].x) { M.x = V94[ATH.i].x; M.z = V94[ATH.i].z; M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; }
            M.angle = 0; M.camAngle = V94[ATH.i].cam; CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = V94[ATH.i].dist; M.nlignes = 0; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .8f) { M.banniere = M.infoT = 0;
            SDL_Log("[test] %s à %.1f h : %d appels, %d triangles ; ombres : %d appels, %d triangles ; %d lumières", C.id, heureForcee, STATS_IMAGE.appels, STATS_IMAGE.triangles, STATS_IMAGE.ombreA, STATS_IMAGE.ombreT, NLUM);
            if (!ATH.i) verifier(STATS_IMAGE.ombreA > 3 && ECL.force > .3f, "le jour : les ombres du décor et des personnages");
            if (heureForcee >= 20) { int n = 0; for (int i = 0; i < NLUM; i++) n += LUMI[i].seuil >= 0; verifier(NLUM > 0 && (C.interieur || n > 0), "la nuit : des lumières sur la carte"); }
            verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000 && STATS_IMAGE.ombreT <= 150000, "les ombres et les lumières tiennent le budget");
            capture(V94[ATH.i].nom); ATH.i++; ATH.phase = 1; break; }
        if (ATH.phase == 3 && AT.t > .4f) { verifier(STATS_IMAGE.ombreA == 0 && ECL.note == 0, "options : ombres simples et sans lumières de nuit, rien de plus à dessiner");
            capture("94i-sans-ombres-ni-lumieres"); ATH.phase = 4; break; }
        if (ATH.phase == 4) { OPT_OMBRES = 2; OPT_LUMIERES = 1; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 95: { /* le décor selon la saison (idée choisie par steve, 2026-12-22) : neige, feuilles mortes, fleurs, guirlandes (saisons3d.h) */
        static const struct { const char *f, *carte, *cap; float x, z, h, zoom; } S[] = {
            {"hiver,noel", "bourg-trefle", "95a-noel", 32.5f, 13.5f, 12, 11}, {"hiver,noel", "bourg-trefle", "95b-noel-nuit", 32.5f, 12.5f, 22, 8}, {"automne", "bourg-trefle", "95c-automne", 32.5f, 13.5f, 12, 11},
            {"automne,lanternes", "bourg-trefle", "95d-lanternes", 32.5f, 12.5f, 20.6f, 8}, {"printemps", "bourg-trefle", "95e-printemps", 32.5f, 13.5f, 12, 11}, {"ete", "bourg-trefle", "95f-ete", 32.5f, 13.5f, 12, 11},
            {"hiver,noel", "route-1", "95g-hiver-route", 8.5f, 16.5f, 12, 9}, {"automne", "route-1", "95h-automne-route", 8.5f, 16.5f, 12, 9}, {"hiver,noel", "village-joueurs", "95i-hiver-village", 14.5f, 14.5f, 12, 12}, {"hiver,noel", "bourg-lanterne", "95j-noel-bourg-lanterne", 0, 0, 19.8f, 10},
            {"automne,lanternes,halloween", "bourg-trefle", "95k-halloween", 32.5f, 12.5f, 12, 8}, {"automne,lanternes,halloween", "bourg-trefle", "95l-halloween-nuit", 32.5f, 12.5f, 21, 6.5f}, {"printemps,paques", "bourg-trefle", "95m-paques", 32.5f, 12.5f, 12, 8}, {"printemps,paques", "bourg-trefle", "95n-paques-pres", 32.5f, 12.5f, 12, 6},
            {"hiver,noel,nouvel-an", "bourg-trefle", "95o-nouvel-an", 32.5f, 12.5f, 23.9f, 9}, {"hiver,noel,nouvel-an", "bourg-trefle", "95p-nouvel-an-jour", 32.5f, 12.5f, 12, 6}, {"printemps,paques", "village-sakura", "95q-paques-sakura", 0, 0, 12, 10}};
        #define NSV ((int)(sizeof S / sizeof S[0]))
        #define SAISON_ALLER(ids, ca, px, pz) (snprintf(SD.force, sizeof SD.force, "%s", ids), C.id[0] = 0, mondeEntrer(ca, px, pz))
        if (ATH.phase == 0) {
            if (AT.t < .3f) break;
            ETAT = E_MONDE; MN.page = PG_AUCUNE; M.banniere = 0;
            /* les dates : l'hiver et Noël à cheval sur deux années, rien quand les tests n'en demandent pas */
            SD.force[0] = 0; saisonsLire(); cJSON *hv = NULL, *nl = NULL, *pq = NULL, *e; int ns = 0;
            cJSON_ArrayForEach(e, cJSON_GetObjectItem(SD.j, "saisons")) { ns++; if (!strcmp(jstr(e, "id", ""), "hiver")) hv = e; if (!strcmp(jstr(e, "id", ""), "noel")) nl = e; if (!strcmp(jstr(e, "id", ""), "paques")) pq = e; }
            #define DATE(d) setenv("ANIMONE_DATE", d, 1)
            char avant[24]; snprintf(avant, sizeof avant, "%s", getenv("ANIMONE_DATE") ? getenv("ANIMONE_DATE") : "2026-12-13");
            DATE("2027-01-03"); int a = hv && nl && saisonDateOuverte(hv) && saisonDateOuverte(nl); DATE("2027-02-10"); int b = hv && nl && saisonDateOuverte(hv) && !saisonDateOuverte(nl); DATE("2026-07-14"); int c2 = hv && !saisonDateOuverte(hv);
            cJSON_AddStringToObject(hv, "etat2", ""); cJSON_ReplaceItemInObject(hv, "etat", cJSON_CreateString("ouverte")); int d = saisonDateOuverte(hv); cJSON_ReplaceItemInObject(hv, "etat", cJSON_CreateString("fermee")); DATE("2027-01-03"); int f = !saisonDateOuverte(hv);
            cJSON_ReplaceItemInObject(hv, "etat", cJSON_CreateString("auto")); cJSON_DeleteItemFromObject(hv, "etat2");
            DATE("2027-03-18"); int p1 = pq && saisonDateOuverte(pq); DATE("2027-03-30"); int p2 = pq && !saisonDateOuverte(pq); DATE("2028-04-17"); int p3 = pq && saisonDateOuverte(pq); DATE("2028-04-05"); int p4 = pq && !saisonDateOuverte(pq); DATE(avant);
            verifier(p1 && p2 && p3 && p4 && paquesJour(2027) == jourAnnee(2027, 3, 28) && paquesJour(2028) == jourAnnee(2028, 4, 16), "Pâques : ses jours suivent sa date, qui change chaque année");
            #undef DATE
            verifier(ns >= 6 && a && b && c2 && d && f, "les saisons du décor : leurs dates, ouvertes ou fermées à la main");
            C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 13.5f); int nd = 0; for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) nd += C.bloque[y][x] != 0;
            verifier(!SD.sol && !SD.guir && !saisonNeigeAu(1, 1), "les autres étapes du test gardent le décor de tous les jours");
            SAISON_ALLER("hiver,noel", "bourg-trefle", 32.5f, 13.5f); int nd2 = 0; for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) nd2 += C.bloque[y][x] != 0;
            verifier(SD.neige && SD.guir && SD.lum[0].n > 100 && SD.lum[1].n > 100, "en décembre : la neige de l'hiver et les guirlandes de Noël ensemble");
            verifier(saisonNeigeAu(2, 10) && !saisonNeigeAu(24, 5) && C.bloque[8][22] && nd2 > nd, "l'herbe est enneigée, pas le chemin, et le sapin de Noël est posé");
            SAISON_OPT = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 13.5f); verifier(!SD.neige && !SD.guir && !SD.lum[0].n, "Options : décor de saison sur Non"); SAISON_OPT = 1;
            SAISON_ALLER("hiver,noel", "lagon-turquoise", 5, 5); verifier(!SD.neige && SD.guir, "dans l'Archipel : des guirlandes, mais pas de neige");
            SAISON_ALLER("automne,lanternes,halloween", "bourg-trefle", 32.5f, 13.5f); verifier(SD.fac && !strcmp(jstr(SD.guir, "forme", ""), "citrouilles") && C.bloque[8][22], "Halloween passe avant la Nuit des Lanternes : ses guirlandes, ses façades, le chaudron");
            SAISON_ALLER("hiver,noel,nouvel-an", "bourg-trefle", 32.5f, 13.5f); verifier(SD.feux && SD.neige && !strcmp(jstr(SD.guir, "forme", ""), "etoiles"), "le Nouvel An : des feux d'artifice, et la neige de l'hiver reste");
            SAISON_ALLER("hiver,noel", "maison-rose", 3.5f, 4.5f); verifier(!SD.neige && !SD.guir && !SD.lum[0].n, "dans une maison : rien ne change");
            ATH.i = 0; ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1) {
            int k = ATH.i; heureForcee = S[k].h; M.nlignes = 0;      /* le Village des Joueurs, fermé hors ligne, vient de nous renvoyer avec un message */
             strcpy(meteoForcee, "beau"); snprintf(SD.force, sizeof SD.force, "%s", S[k].f); C.id[0] = 0;
            mondeEntrer(S[k].carte, S[k].x, S[k].z); if (!S[k].x) { M.x = C.L / 2.f; M.z = C.H / 2.f; for (int q = 0; q < NSV * 40; q++) { int x = 4 + hache(q, 1, 2) % (C.L - 8), z = 6 + hache(q, 3, 4) % (C.H - 10); if (!C.bloque[z][x]) { M.x = x + .5f; M.z = z + .5f; break; } } }
            M.y = hauteurSol(M.x, M.z); M.suiv = v3(M.x + .8f, M.y, M.z + .5f); M.ntrace = 0; M.camAngle = 0; CAMERA.voulu = S[k].zoom; M.banniere = M.infoT = 0; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > 1.2f) {
            char b[160]; snprintf(b, sizeof b, "budget d'une image, %s : %d appels, %d triangles (300, 150 000 au plus)", S[ATH.i].cap, STATS_IMAGE.appels, STATS_IMAGE.triangles);
            verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, b); capture(S[ATH.i].cap); ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .1f) { if (++ATH.i < NSV) { ATH.phase = 1; break; }
            SD.force[0] = 0; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; CAMERA.voulu = CAM_CRANS[1]; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 96: { /* la nature qui vit (demande de steve, 2026-12-22) : le vent et l'herbe qui s'écarte, l'eau et ses reflets, les traces de pas,
                  oiseaux, papillons, poissons, nuages, flaques, brouillard réglable ; et les options pour alléger */
        static Partie garde; static int rq, rv, rb, k2;
#define NA_ALLER(carte, px, pz, cam, zoom) do { C.id[0] = 0; mondeEntrer(carte, px, pz); M.camAngle = cam; CAMERA.voulu = zoom; M.banniere = M.infoT = 0; M.nlignes = 0; M.suiv = v3(M.x + .8f, M.y, M.z + .6f); M.ntrace = 0; M.vitesse = 0; AT.t = 0; } while (0)
        if (ATH.phase == 0) {
            garde = P; rq = NAT_QUAL; rv = NAT_VENT; rb = NAT_BRUME; NAT_QUAL = NQ_HAUTE; NAT_VENT = 1; NAT_BRUME = NB_NORMAL; heureForcee = 11; snprintf(meteoForcee, sizeof meteoForcee, "beau"); M.monture = M.surf = 0; PHYS_EAU = 0; MN.page = PG_AUCUNE; ETAT = E_MONDE; OPT.rencontres = 0; soignerEquipe();
            verifier(natJ("vent") && natJ("eau") && natJ("traces") && natTuile("herbe", "texture", "") >= 0 && natTuile("eau", "texture", "") >= 0, "contenu/nature3d.json et ses textures");
            float d[VF] = {0}; d[9] = .6f; natureSommet(d, .5f); float s = floorf(d[9] / 2) / 50, lum = d[9] - 2 * floorf(d[9] / 2); verifier(fabsf(s - .5f) < .02f && fabsf(lum - .6f) < .01f, "la souplesse d'un sommet se range avec sa lumière");
            NA_ALLER("bourg-trefle", 17.5f, 12.5f, .3f, 6); verifier(natureSouple("hautes-herbes", 3, 3) > .9f && natureSouple("maison", 3, 3) == 0 && natureSouple("arbre-fleuri", 3, 3) > 0, "l'herbe et les arbres sont souples, pas les maisons");
            verifier(C.nbrins > 0, "des touffes d'herbe sur les pelouses"); VIE_FORCE = 1; for (int i = 0; i < MAX_OIS; i++) { OIS[i].etat = OI_RIEN; OIS[i].attente = 0; }
            ATH.phase = 1; break; }
        if (ATH.phase == 1 && AT.t > .5f) { int n = 0; for (int i = 0; i < MAX_OIS; i++) n += OIS[i].etat == OI_POSE; verifier(n >= 2 && VIE_M[VM_OISEAU].n > 0 && VIE_M[VM_PAPILLON_AILE].n > 0, "des oiseaux se posent autour de nous");
            SDL_Log("[test] nature, village : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "budget d'une image avec la nature (300 appels, 150 000 triangles)");
            capture("99n1-village"); ATH.phase = 23; AT.t = 0; break; }
        if (ATH.phase == 23 && AT.t > .1f) { for (int i = 0; i < MAX_OIS; i++) if (OIS[i].etat == OI_POSE && !OIS[i].perche) { M.x = OIS[i].p.x + .9f; M.z = OIS[i].p.z + .9f; ATH.i = i; break; } ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .3f) { verifier(OIS[ATH.i].etat == OI_PART, "quand on approche, l'oiseau s'envole"); VIE_FORCE = 0;
            int ok = 0; NA_ALLER("route-1", 8.5f, 15.5f, 0, 4.5f); for (int z = 4; z < C.H - 4 && !ok; z++) for (int x = 3; x < C.L - 3 && !ok; x++) if (C.herbe[z][x] && C.herbe[z][x + 1] && C.herbe[z + 1][x] && C.herbe[z][x - 1] && !C.bloque[z][x]) { M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z; M.suiv = v3(M.x + 1, M.y, M.z + .5f); ok = 1; }
            verifier(ok, "les hautes herbes de la Route 1"); ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .5f) { verifier(NPOUSSES[0][3] > .5f && fabsf(NPOUSSES[0][0] - M.x) < .1f, "l'herbe s'écarte autour du héros"); capture("99n2-hautes-herbes"); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .1f) { NA_ALLER("lac-cache", 11.5f, 10.5f, 0, 7); int ok = 0;
            for (int z = 6; z < C.H - 3 && !ok; z++) for (int x = 4; x < C.L - 4 && !ok; x++) if (svSol(x, z) && !C.herbe[z][x] && svEau(x, z - 1) && svEau(x, z - 3) && svEau(x + 2, z - 2)) { M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z; M.suiv = v3(M.x + .8f, M.y, M.z + .3f); ok = 1; }
            verifier(ok && C.eau.n > 0, "au bord du lac"); M.angle = PI; ATH.phase = 5; ATH.i = 0; AT.t = 0; break; }
        if (ATH.phase == 5) { if (MIROIR.l && MIROIR.tex) ATH.i = 1; if (AT.t > .9f && !k2) { k2 = 1; natureEclabousser(v3(M.x - 1, EAU_Y, M.z - 2), .8f, 1); }
            if (AT.t > 1.1f) { int n = 0; for (int i = 0; i < MAX_POI; i++) if (POI[i].on) { n++; if (!poissonEau(POI[i].x, POI[i].z)) n = -99; } verifier(n > 0, "des poissons nagent dans le lac, jamais sur la rive"); verifier(ATH.i, "le décor se reflète dans l'eau");
                SDL_Log("[test] nature, lac : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "budget au bord de l'eau, avec le reflet"); capture("99n3-lac"); k2 = 0; ATH.phase = 6; AT.t = 0; } break; }
        if (ATH.phase == 6 && AT.t > .1f) {      /* des pas dans la neige : la première carte enneigée avec une allée libre */
            int ok = 0; cJSON *l = lireJSON("cartes/liste.json"), *o;
            cJSON_ArrayForEach(o, l) { const char *id = cJSON_IsString(o) ? o->valuestring : jstr(o, "id", ""); char f[96]; snprintf(f, sizeof f, "cartes/%s.json", id); cJSON *j = lireJSON(f); if (!j) continue;
                int n = 0; cJSON *r; cJSON_ArrayForEach(r, cJSON_GetObjectItem(j, "sol")) for (const char *q = cJSON_GetStringValue(r); q && *q; q++) n += *q == 'n'; int in = cJSON_IsTrue(cJSON_GetObjectItem(j, "interieur")); cJSON_Delete(j); if (n < 200 || in) continue;
                NA_ALLER(id, 5.5f, 5.5f, .4f, 5); if (!natureDehors()) continue;
                for (int z = 4; z < C.H - 6 && !ok; z++) for (int x = 4; x < C.L - 4 && !ok; x++) { ok = 1; for (int q = 0; q < 5; q++) if (C.sol[z + q][x] != 'n' || !svSol(x, z + q) || C.herbe[z + q][x] || C.niv[z + q][x] != C.niv[z][x]) ok = 0; if (ok) { M.x = x + .5f; M.z = z + 4.5f; } }
                if (ok) break; }
            cJSON_Delete(l); verifier(ok, "une carte sous la neige"); M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; M.suiv = v3(M.x + .5f, M.y, M.z + .6f); M.ntrace = 0; M.camAngle = 0; ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7) { IN.my = -1; ETAT = E_MONDE; if (AT.t > 1.1f) { int a = 0, b = 0; for (int i = 0; i < NTRACES; i++) { a += !TRACES[i].patte; b += TRACES[i].patte; } verifier(a >= 5 && b >= 2, "des traces de chaussures et de pattes dans la neige"); capture("99n4-traces-neige"); ATH.phase = 8; AT.t = 0; } break; }
        if (ATH.phase == 8 && AT.t > .1f) { snprintf(meteoForcee, sizeof meteoForcee, "pluie"); NA_ALLER("bourg-trefle", 26.5f, 18.5f, .3f, 5); MOUILLE = 1; verifier(NFLAQ > 0 && C.flaques.n > 0, "des flaques sur les chemins");
            for (int i = 0; i < NFLAQ; i++) if (svSol((int)FLAQ[i].x, (int)FLAQ[i].z + 1)) { M.x = FLAQ[i].x; M.z = FLAQ[i].z + 1; break; } M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; M.suiv = v3(M.x + .8f, M.y, M.z + .5f); k2 = 0; ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9) { if (AT.t < .45f) IN.my = -1; if (natureFlaqueAu(M.x, M.z)) k2 = 1; if (AT.t > .5f) { verifier(k2, "on patauge dans une flaque"); capture("99n5-pluie-flaques"); ATH.phase = 10; AT.t = 0; } break; }
        if (ATH.phase == 10 && AT.t > .1f) { snprintf(meteoForcee, sizeof meteoForcee, "beau"); MOUILLE = 0; heureForcee = 7; NA_ALLER("bourg-trefle", 31.5f, 28.5f, .3f, 13); ATH.phase = 11; break; }
        if (ATH.phase == 11 && AT.t > .9f) { capture("99n6-matin-brume"); ATH.phase = 20; AT.t = 0; break; }
        if (ATH.phase == 20 && AT.t > .1f) { heureForcee = 11; NAT_BRUME = NB_AUCUN; ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12 && AT.t > .3f) { Ambiance a = C.amb; natureBrume(&a); verifier(a.brumeLoin > 200, "brouillard « Aucun » : on voit jusqu'au bout"); capture("99n7-sans-brouillard"); ATH.i = STATS_IMAGE.triangles; ATH.phase = 21; AT.t = 0; break; }
        if (ATH.phase == 21 && AT.t > .1f) { NAT_BRUME = NB_PROCHE; NAT_QUAL = NQ_LEGERE; NAT_VENT = 0; ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13 && AT.t > .3f) { verifier(STATS_IMAGE.triangles < ATH.i, "brouillard « Proche », détails « Légers » : moins à dessiner"); capture("99n8-leger"); ATH.phase = 22; AT.t = 0; break; }
        if (ATH.phase == 22 && AT.t > .1f) {
            pageOuvrir(PG_OPTIONS); MN.sel = OPT_VENT; IN.a = 1; ATH.phase = 14; AT.t = 0; break; }
        if (ATH.phase == 14 && AT.t > .2f) { char *t = lireDonnee("options.json"); verifier(NAT_VENT == 1 && t && strstr(t, "\"vent\":\t1") && strstr(t, "\"brouillard\":\t2"), "option « Herbe et feuillages » : changée et gardée"); free(t); capture("99n9-options"); ATH.phase = 15; AT.t = 0; break; }
        if (ATH.phase == 15 && AT.t > .1f) { MN.page = PG_AUCUNE; NAT_QUAL = rq; NAT_VENT = rv; NAT_BRUME = rb; optionsSauver(); P = garde; OPT.rencontres = 1; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; CAMERA.voulu = CAM_CRANS[1]; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
#undef NA_ALLER
        break; }
    case 97: { /* bâtiments, intérieurs et meubles animés (idées 5, 6 et 7 choisies par steve, 2026-12-22 ; anime3d.h, interieurs.h) */
        static const struct { const char *carte; float x, z, angle, cam, dist, h; const char *nom; } V97[] = {
            {"bourg-trefle", 10.5f, 17.7f, PI, .25f, 5, 12, "97a-boutique-porte-ouverte"}, {"bourg-trefle", 32.5f, 13.5f, PI, 0, 8, 17.5f, "97b-maison-cheminee-fume"},
            {"maison-rose", 6.5f, 1.8f, PI, .2f, 5.5f, 12, "97c-maison-rose-cheminee"}, {"maison-rose", 7.4f, 1.6f, PI, -.3f, 4.5f, 22, "97d-armoire-ouverte-nuit"},
            {"boutique", 4.5f, 5.5f, PI, 0, 7, 12, "97e-boutique"}, {"ma-maison", 3.5f, 4.5f, PI, .2f, 6, 12, "97f-ma-maison"},
            {"village-des-neiges", 0, 0, PI, .3f, 11, 12, "97g-village-des-neiges"}, {"dunebourg", 0, 0, PI, .3f, 11, 12, "97h-dunebourg"},
            {"ma-maison", 3.5f, 2.5f, 0, PI, 5, 12, "97j-mur-de-la-porte"}, {"ma-maison-chambre", 3.5f, 3.5f, PI / 2, -PI / 2, 4.5f, 12, "97k-porte-entre-deux-pieces"}};
        #define NV97 (int)(sizeof V97 / sizeof *V97)
        if (ATH.phase == 0) { snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; M.nlignes = 0; MN.page = PG_AUCUNE; ATH.i = 0; ATH.phase = 1; heureForcee = 12;
            int nb = 0, toits = 0, sans = 0, ens = 0, anim = 0; const char *L[2] = {"decors", "meubles"}; cJSON *m, *f; decorJSON("arbre"); meubleJSON("lit");
            for (int k = 0; k < 2; k++) cJSON_ArrayForEach(m, cJSON_GetObjectItem(k ? MEUBLES_J : DECORS_J, L[k])) {
                int toit = 0; cJSON_ArrayForEach(f, cJSON_GetObjectItem(m, "formes")) { const char *t = jstr(f, "texture", ""); char ch[96]; size_t n;
                    toit |= !strcmp(jstr(f, "role", ""), "toit"); anim += animSorte(f) != AN_RIEN;
                    if (t[0]) { snprintf(ch, sizeof ch, "textures/%s.png", t); char *o = (char *)lireContenu(ch, &n); if (!o) { sans++; SDL_Log("[test] texture absente : %s", t); } free(o); } }
                if (k) continue;
                if (cJSON_IsTrue(cJSON_GetObjectItem(m, "batiment"))) { nb++; toits += toit; }
                ens += !strncmp(jstr(m, "nom", ""), "enseigne-", 9); }
            SDL_Log("[test] %d bâtiments (%d avec un toit), %d enseignes, %d formes qui bougent", nb, toits, ens, anim);
            verifier(nb >= 38 && toits >= 34 && ens >= 10 && anim >= 60 && !sans, "bâtiments, enseignes et pièces qui bougent : tous là, avec leurs textures"); }
        if (ATH.phase == 1) {
            if (ATH.i >= NV97) { ATH.phase = 3; AT.t = 0; C.id[0] = 0; heureForcee = 12; mondeEntrer("bourg-trefle", 41.5f, 32.6f); M.angle = PI; M.camAngle = .3f; CAMERA.voulu = 4; break; }
            heureForcee = V97[ATH.i].h; C.id[0] = 0; mondeEntrer(V97[ATH.i].carte, V97[ATH.i].x ? V97[ATH.i].x : 3.5f, V97[ATH.i].x ? V97[ATH.i].z : 3.5f); if (!V97[ATH.i].x) voyager(V97[ATH.i].carte);
            else { M.x = V97[ATH.i].x; M.z = V97[ATH.i].z; M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; }
            M.angle = V97[ATH.i].angle; M.camAngle = V97[ATH.i].cam; CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = V97[ATH.i].dist; M.nlignes = 0; SON.feux = 0; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > 1.6f) { M.banniere = M.infoT = 0;
            float pres = 0; int loin = 0; for (int i = 0; i < NANI; i++) for (int k = 0; k < ANI[i].a->n; k++) { AnimG *g = &ANI[i].a->g[k]; if (g->sorte != AN_OUVRE) continue;
                V3 p = m4point(ANI[i].b, g->pivot); float o = animOuverture(p, g->rayon), d = hypotf(p.x - M.x, p.z - M.z); if (o > pres) pres = o; loin += o > .1f && d > g->rayon + .3f; }
            SDL_Log("[test] %s : %d exemplaires animés, ouverture %.2f, %d craquements ; %d appels, %d triangles", V97[ATH.i].nom, NANI, pres, SON.feux, STATS_IMAGE.appels, STATS_IMAGE.triangles);
            if (ATH.i == 0) { cJSON *j = lireJSON("cartes/bourg-trefle.json"), *b; int bo = 0, n = 0; cJSON_ArrayForEach(b, cJSON_GetObjectItem(j, "maisons")) { const char *e = enseigneDe(j, b); n += e[0] && strcmp(e, "maison"); bo |= !strcmp(e, "boutique"); }
                verifier(pres > .95f && !loin, "la porte de la boutique s'ouvre devant le héros, les autres restent fermées"); verifier(bo && n == 3, "les enseignes d'après la porte : la boutique, le nid et le laboratoire"); cJSON_Delete(j); }
            if (ATH.i == 1) verifier(pres < .05f, "loin des portes, tout est fermé");
            if (ATH.i == 2) verifier(SON.feux > 0, "la cheminée crépite tout près");
            if (ATH.i == 3) verifier(pres > .95f, "l'armoire s'ouvre devant le héros");
            if (C.interieur) { int murs = 0; for (int k = 0; k < 4; k++) murs += C.murs[k].n > 100; verifier(murs == 4 && intTenture(), "les murs de la pièce : lambris, papier peint, fenêtres"); verifier(MUR_PAN > .05f, "le mur continue au-dessus des portes"); }
            verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "les bâtiments et les intérieurs tiennent le budget");
            capture(V97[ATH.i].nom); ATH.i++; ATH.phase = 1; break; }
        if (ATH.phase == 3 && AT.t > .3f) { int c = -1; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_COFFRE) c = i;
            verifier(c >= 0, "un coffre à Bourg-Trèfle"); if (c < 0) { ATH.phase = 5; break; } H.coffre = c; H.coffreT = 0; H.coffreOuv = 0; { char k[80]; cleObjet(&C.pnj[c], "coffre", k, sizeof k); poserDrap(k); } ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .8f) { verifier(H.coffreOuv >= 1, "le couvercle du coffre se lève"); capture("97i-coffre-ouvert"); ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .2f) { H.coffre = -1; H.coffreOuv = 0; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        break; }
    case 98: autotestCraft(); break;
    case 99: { /* la ferme (idées 1 à 5 de steve, 2026-12-23) : labourer, semer, arroser, récolter ; aidants ; verger, ruches, élevage ; graines rares ; concours */
        static Partie garde; static int pris;      /* pris : l'image de cette phase est faite (elle montre l'écran d'avant) */
        #define FE_ICI(px, pz, a) (M.x = (px), M.z = (pz), M.y = hauteurSol(M.x, M.z), M.angle = (a), M.caseX = (int)M.x, M.caseZ = (int)M.z, M.infoT = 0, M.banniere = 0, M.nlignes = 0, M.suiv = v3(M.x + .7f, M.y, M.z + .7f))
        #define FE_VUE(px, pz, a, cam, dist) (FE_ICI(px, pz, a), M.camAngle = (cam), CAMERA.cran = CAMERA.cranVu = 2, CAMERA.voulu = (dist))
        if (ATH.phase == 0) {
            pris = -1; garde = P; P.njardin = P.nlaboure = P.npanier = P.nres = 0; memset(&P.ferme, 0, sizeof P.ferme); P.argent = 50000; heureForcee = 11; snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; MN.page = PG_AUCUNE; FE.lu = 0; NPLANTES = -1; setenv("ANIMONE_DATE", "2027-06-15", 1);
            C.id[0] = 0; mondeEntrer("ranch", 12.5f, 9.5f); Passage *p = NULL; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, FERME)) p = &C.pass[i];
            verifier(p && p->x == 12 && p->y == 11 && C.sol[8][12] == '=' && C.sol[11][12] == '=' && !C.bloque[11][12] && !C.bloque[10][12], "un chemin mène du ranch à la ferme"); FE_VUE(12.5f, 8.5f, 0, .2f, 9); ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .4f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101a-chemin-ranch"); break; }  int modeles = 0, manque = 0; plantesCharger(); fermeCharger();
            for (int i = 0; i < NPLANTES; i++) { char n[40]; snprintf(n, sizeof n, "culture-%s", PLANTES[i].id); if (decorJSON(n)) modeles++; else { manque++; SDL_Log("[test] pas de modèle : %s", n); } }
            for (int i = 0; i < FE.narbre; i++) manque += !decorJSON(FE.arbre[i].modele) || !decorJSON(FE.arbre[i].fruits); for (int i = 0; i < FE.nbete; i++) { char n[40]; snprintf(n, sizeof n, "animal-%s", FE.bete[i].id); manque += !decorJSON(n); }
            verifier(modeles >= 28 && !manque && FE.narbre == 4 && FE.nbete == 4 && FE.nrare == 3 && FE.nroles >= 8, "28 plantes, 4 arbres, 4 animaux : tous leurs modèles");
            mondeEntrer(FERME, 13.5f, 1.5f); int act = 0; for (int i = 0; i < C.nparc; i++) act += parcelleActive(&C.parc[i]); verifier(C.nparc == 54 && act == 10, "la ferme : 10 parcelles au départ sur 54");
            sacAjouter("graine-radis", 3); FE_ICI(4.5f, 8.5f, 0); villageInteragir(); verifier(P.nlaboure == 1 && !P.njardin && !MN.page, "A laboure la terre"); ATH.phase = 40; AT.t = 0; M.camAngle = 1.1f; CAMERA.voulu = 3.6f; break; }
        /* le geste de la houe (steve, 2026-12-23) : deux coups, puis il reprend son repos ; marcher l'arrête */
        if (ATH.phase == 40) {
            if (AT.t > .27f && AT.t - dt <= .27f) { verifier(JOUEUR.geste == GST_LABOURE && !JG.coups, "il lève la houe"); capture("101b1-houe-levee"); }
            if (AT.t > .52f && AT.t - dt <= .52f) { verifier(JG.coups == 1, "la houe touche la terre"); capture("101b2-houe-terre"); }
            if (AT.t < 1.9f) break;
            verifier(!JOUEUR.geste && !JG.geste && JOUEUR.gw < .01f, "après deux coups de houe, il reprend son repos"); capture("101b3-houe-repos"); ATH.phase = 43; AT.t = 0; break; }
        if (ATH.phase == 43) { if (AT.t < .1f) break; FE_ICI(5.5f, 8.5f, 0); villageInteragir(); verifier(P.nlaboure == 2 && JOUEUR.geste == GST_LABOURE, "la parcelle d'à côté"); ATH.phase = 41; AT.t = 0; break; }
        if (ATH.phase == 41) { if (AT.t > .6f) IN.my = -1; if (AT.t < .8f) break;
            verifier(!JOUEUR.geste && M.vitesse > 0, "marcher arrête le geste"); IN.my = 0; ATH.phase = 42; AT.t = 0; break; }
        if (ATH.phase == 42) { P.nlaboure = 1; FE_ICI(4.5f, 8.5f, 0); M.vitesse = 0; villageInteragir(); verifier(MN.page == PG_GRAINES, "puis A propose les graines"); ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .3f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101b-graines"); break; } int p = planteDe("radis"); verifier(p >= 0 && !planteDeSaison(&PLANTES[p]), "en été, ce n'est pas la saison des radis");  MN.page = PG_AUCUNE; VQ.parcelle = 0; planter(p); verifier(!P.njardin && M.nlignes, "hors saison, on ne plante pas"); M.nlignes = 0;
            sacAjouter("graine-salade", 1); planter(planteDe("salade")); verifier(P.njardin == 1 && !M.nlignes, "une salade est semée"); villageInteragir(); verifier(P.jardin[0].arrose == 1 && JOUEUR.geste == GST_ARROSE && JOUEUR.gFin < TEMPS + 2, "A arrose, un geste bref"); FE.force = 1;
            FE.nuisChance = 100; P.jardin[0].t -= 7200; parcellePousse(0); verifier(P.jardin[0].etape == 1 && P.jardin[0].nuis, "une chenille gourmande arrive"); villageInteragir(); verifier(!P.jardin[0].nuis && !P.jardin[0].arrose, "A la fait partir"); FE.nuisChance = 0; FE.doree = 100;
            for (int e = 0; e < 2; e++) { villageInteragir(); P.jardin[0].t -= 7200; parcellePousse(0); } verifier(P.jardin[0].etape == 3 && P.jardin[0].q == 2, "arrosée à chaque étape, elle mûrit (dorée !)");
            villageInteragir(); verifier(sacCompte("salade") >= 2 && sacCompte("legume-dore") == 1 && !P.njardin && !P.nlaboure, "la récolte dorée : des salades et un légume doré ; la terre est à labourer de nouveau"); M.nlignes = 0; FE.doree = 0; FE.force = 0;
            /* un beau potager pour la photo */
            P.ferme.champs = 54; for (int i = 0; i < C.nparc && P.njardin < JARDIN_MAX; i++) { int k = P.njardin++; memset(&P.jardin[k], 0, sizeof P.jardin[k]); parcelleCle(&C.parc[i], P.jardin[k].ou, 48); snprintf(P.jardin[k].plante, 24, "%s", PLANTES[i % NPLANTES].id); P.jardin[k].etape = i > 27 ? i - 28 : 3; P.jardin[k].q = i == 13 ? 3 : i == 7 ? 2 : 1; P.jardin[k].arrose = 1; P.jardin[k].t = (double)time(NULL); labourer(P.jardin[k].ou); }
            P.ferme.epouvantail = 1; FE_VUE(8.5f, 10.6f, PI, .0f, 6.5f); ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .6f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101c-potager"); break; } SDL_Log("[test] ferme pleine : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "le potager plein tient le budget");  FE_VUE(5.5f, 7.4f, .3f, .5f, 3.4f); ATH.phase = 4; AT.t = 0; break; }
        if (ATH.phase == 4 && AT.t > .5f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101d-potager-pres"); break; }  FE_VUE(9.2f, 13.6f, PI, .1f, 3.4f); ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .5f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101e-potager-pres2"); break; } 
            /* le verger, les ruches, les animaux */
            Habitant *ar = NULL, *ru = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_FERME) { if (!ar && !strcmp(C.pnj[i].role, "arbre")) ar = &C.pnj[i]; if (!ru && !strcmp(C.pnj[i].role, "ruche")) ru = &C.pnj[i]; }
            verifier(ar && ru, "des emplacements d'arbres et de ruches"); if (!ar || !ru) { P = garde; suivante(); break; }
            sacAjouter("plant-pommier", 1); FE_ICI(ar->x, ar->z + 1, PI); histoireParler(ar); verifier(MN.page == PG_FERME && FM.mode == FP_ARBRES && FM.n == 1, "un trou du verger : quel arbre planter ?"); IN.a = 1; ATH.phase = 6; AT.t = 0; break; }
        if (ATH.phase == 6 && AT.t > .1f) {
            Habitant *ar = NULL, *ru = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_FERME) { if (!ar && !strcmp(C.pnj[i].role, "arbre")) ar = &C.pnj[i]; if (!ru && !strcmp(C.pnj[i].role, "ruche")) ru = &C.pnj[i]; }
            verifier(P.ferme.narbre == 1 && !sacCompte("plant-pommier") && arbreEtat(0, NULL) == 0 && C.bloque[(int)ar->z][(int)ar->x] == 1, "le pommier est planté"); P.ferme.arbre[0].plante -= 30 * 3600; verifier(arbreEtat(0, NULL) == 2, "grand, il a des pommes en été"); histoireParler(ar); verifier(sacCompte("pomme") >= 4 && arbreEtat(0, NULL) == 1, "on cueille les pommes");
            P.ferme.arbre[0].cueilli -= 20 * 3600; static const char *AR[4] = {"pommier", "cerisier", "citronnier", "noisetier"}; for (int i = 0, n = 1; i < C.npnj; i++) if (C.pnj[i].sorte == HB_FERME && !strcmp(C.pnj[i].role, "arbre") && arbreDe(C.pnj[i].id) < 0 && n < 5) { int k = P.ferme.narbre++; P.ferme.arbre[k].id = C.pnj[i].id; snprintf(P.ferme.arbre[k].arbre, 24, "%s", AR[n % 4]); P.ferme.arbre[k].plante = (double)time(NULL) - (n == 4 ? 0 : 40 * 3600); n++; }
            histoireParler(ru); verifier(V.choix, "installer une ruche ?"); V.choix = 0; int av = P.argent; rucheChoix(0); verifier(P.ferme.nruche == 1 && P.argent == av - FE.ruPrix, "la ruche est installée"); P.ferme.vu = (double)time(NULL) - 13 * 3600; fermeTemps(); histoireParler(ru); verifier(sacCompte("miel-dore") >= 2, "du miel après quelques heures"); P.ferme.ruche[0].acc = 1; fermeBloquer();
            MN.page = PG_AUCUNE; M.infoT = 0; FE_VUE(19.5f, 10.7f, PI, .0f, 6.5f); ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .6f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101f-verger-ruches"); break; }  sacAjouter("foin", 12); fermeOuvrir(FP_ANIMAUX); MN.sel = 1; ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8 && AT.t > .3f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101g-animaux"); break; }  int av = P.argent; IN.a = 1; ATH.i = av; ATH.phase = 9; AT.t = 0; break; }
        if (ATH.phase == 9 && AT.t > .1f) { verifier(P.ferme.nbete == 1 && P.argent == ATH.i - FE.bete[0].prix, "une poule est adoptée"); for (int k = 1; k < 7; k++) { MN.sel = 1 + k % 4; IN.a = 1; fermePageMaj(0); } IN.a = 0; MN.sel = 0; IN.a = 1; fermePageMaj(0); IN.a = 0; verifier(P.ferme.nbete == 7 && P.ferme.foin == 10 && sacCompte("foin") == 2, "sept animaux, du foin dans la mangeoire");
            MN.page = PG_AUCUNE; P.ferme.vu = (double)time(NULL) - 9 * 3600; fermeTemps(); verifier(P.ferme.bete[0].acc >= 1 && P.ferme.foin < 10, "ils ont mangé et produit"); FE_ICI(FM.bete[0].x, FM.bete[0].z + .8f, PI); int o = sacCompte("oeuf-moelleux"); beteParler(0); verifier(sacCompte("oeuf-moelleux") > o, "la poule donne des œufs"); beteParler(0); verifier(P.ferme.bete[0].calin == jourDuJeu(), "et un câlin");
            FE_VUE(17.5f, 16.6f, .8f, .0f, 5); ATH.phase = 10; AT.t = 0; break; }
        if (ATH.phase == 10 && AT.t > .6f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101h-enclos"); break; } SDL_Log("[test] enclos : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); 
            /* les aidants */
            int deja[RA_N] = {0}; P.nres = 0; for (int e = 0; e < NESP && P.nres < 6; e++) { Mon m = nouveauMon(e, 12); int ro = aideRole(&m); if (deja[ro]) continue; deja[ro] = 1; m.ranch = 4; P.reserve[P.nres++] = m; }
            verifier(P.nres == 6, "un aidant pour chaque rôle"); fermeAidesPlacer(); verifier(FM.naide == 6 && aideCases(RA_ARROSE) == FE.cases, "les six aidants sont à la ferme");
            for (int k = 0; k < P.njardin; k++) { P.jardin[k].q = 0; P.jardin[k].etape = k % 3; P.jardin[k].arrose = 0; P.jardin[k].t = (double)time(NULL) - 12 * 3600; }
            P.npanier = 0; sacAjouter("graine-baie", 5); int rec = fermeAbsence((double)time(NULL) - 12 * 3600); int pa = 0; for (int i = 0; i < P.npanier; i++) pa += P.panier[i].n; SDL_Log("[test] absence : %d récoltes, %d dans le panier", rec, pa); verifier(rec >= 6 && pa >= 6, "pendant douze heures d'absence, ils arrosent et récoltent dans le panier");
            int hiver = planteDe("chou-givre"); verifier(hiver >= 0 && planteDeSaisonIci(&PLANTES[hiver], "ferme:1") && !planteDeSaisonIci(&PLANTES[hiver], "ferme:29"), "les parcelles réchauffées poussent toute l'année");
            for (int i = 0; i < 6; i++) FM.aide[i].t = .1f; FE_VUE(8.5f, 11.6f, PI, .0f, 6.5f); ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > 2.6f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101i-aidants"); break; } int w = 0; for (int i = 0; i < FM.naide; i++) w += FM.aide[i].etat > 0 || FM.aide[i].z > 7.6f; verifier(w > 0, "les aidants vont travailler"); M.infoT = 0;  fermeAidesOuvrir(); ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12 && AT.t > .3f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101j-cabane"); break; } verifier(MN.page == PG_RANCH && RVAL == 4 && ranchNb() == 6, "la cabane des aidants");  IN.b = 1; ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13 && AT.t > .1f) { verifier(!MN.page && RVAL == 1, "on referme la cabane"); FE.force = 1; for (int i = 0; i < FE.nrare; i++) FE.rare[i].explo = 100; fermeGraineTrouver(); verifier(sacCompte("graine-fruit-etoile") == 1, "une graine rare dans un point brillant"); FE.force = 0; M.nlignes = 0;
            fermeOuvrir(FP_TABLEAU); MN.sel = 3; ATH.phase = 14; AT.t = 0; break; }
        if (ATH.phase == 14 && AT.t > .3f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101k-tableau"); break; }  fermeOuvrir(FP_CONCOURS); ATH.phase = 15; AT.t = 0; break; }
        if (ATH.phase == 15 && AT.t > .3f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101l-concours"); break; }  P.ferme.concLeg = P.ferme.concJar = 0; IN.a = 1; ATH.phase = 16; AT.t = 0; break; }
        if (ATH.phase == 16 && AT.t > .3f) { verifier(FM.mode == FP_LEGUME && FM.n >= 2, "choisir le légume à présenter"); for (int i = 0; i < FM.n; i++) if (!strcmp(FM.id[i], "legume-dore")) MN.sel = i; ATH.i = P.argent; IN.a = 1; ATH.phase = 17; AT.t = 0; break; }
        if (ATH.phase == 17 && AT.t > .3f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101m-resultat"); break; } verifier(FM.mode == FP_RESULTAT && FM.rang == 0 && !sacCompte("legume-dore") && P.argent == ATH.i + FE.gain[0].argent, "le légume doré gagne le premier prix");  concoursJuger(1, NULL); verifier(P.ferme.concJar == concoursPeriode() && FM.concours == 1, "le concours du plus beau jardin");
            fermeOuvrir(FP_CONCOURS); int a = P.argent; IN.a = 1; fermePageMaj(0); IN.a = 0; verifier(FM.mode == FP_CONCOURS && P.argent == a && MN.msgT > 0, "une seule participation par concours"); fermeOuvrir(FP_VENTE); ATH.phase = 18; AT.t = 0; break; }
        if (ATH.phase == 18 && AT.t > .3f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101n-vente"); break; }  int a = P.argent, n = FM.n; IN.y = 1; fermePageMaj(0); IN.y = 0; verifier(P.argent > a && FM.n == n - 1, "Léonie achète la récolte"); MN.page = PG_AUCUNE;
            char *t = sauvegardeTexte(); Partie av = P; int ok = chargerTexte(t); free(t); verifier(ok && P.ferme.nbete == 7 && P.ferme.narbre == av.ferme.narbre && P.ferme.nruche == 1 && P.ferme.champs == 54 && P.njardin == av.njardin && P.nlaboure == av.nlaboure && P.ferme.concLeg == av.ferme.concLeg && P.reserve[0].ranch == 4, "toute la ferme est gardée dans la sauvegarde");
            Passage *p = NULL; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, "ma-maison")) p = &C.pass[i]; Passage q = p ? *p : (Passage){0}; verifier(p && !villagePassage(&q), "la porte de la ferme s'ouvre"); mondeEntrer("ma-maison", 3.5f, 5.5f); for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, QUARTIER)) { q = C.pass[i]; int f = villagePassage(&q); verifier(!f && !strcmp(q.carte, FERME) && q.vx == 6 && q.vy == 6, "ma maison, et on ressort à la ferme"); }
            C.id[0] = 0; mondeEntrer(FERME, 13.5f, 6.5f); FE_VUE(13.5f, 6.8f, 0, .0f, 14); ATH.phase = 19; AT.t = 0; break; }
        if (ATH.phase == 19 && AT.t > .6f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101o-ferme"); break; } SDL_Log("[test] ferme : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "la ferme entière tient le budget");  FE_VUE(6.5f, 7.f, PI, .15f, 7); ATH.phase = 20; AT.t = 0; break; }
        if (ATH.phase == 20 && AT.t > .5f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101p-maison"); break; }  FE_VUE(17.5f, 7.f, PI, -.1f, 7); ATH.phase = 21; AT.t = 0; break; }
        if (ATH.phase == 21 && AT.t > .5f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101q-grange-concours"); break; }
            /* la ferme d'une voisine (idée 15) : par le panneau de son terrain ; on arrose pour elle, on ne prend rien */
            P.terrain = 1; VQ.essai = 1; C.id[0] = 0; mondeEntrer(QUARTIER, 13.5f, 14.5f); Terrain *t = &VQ.t[2]; memset(t, 0, sizeof *t); snprintf(t->nom, sizeof t->nom, "Zoé"); VQ.connu = 1;
            cJSON *f = cJSON_Parse("{\"champs\":12,\"epouvantail\":1,\"foin\":5,\"ruches\":[],\"arbres\":[],\"animaux\":[{\"sorte\":\"poule\",\"nom\":\"Cocotte\",\"acc\":1},{\"sorte\":\"mouton\",\"nom\":\"Flocon\"}]}"); t->aFerme = 1; fermeLire(f, &t->ferme); cJSON_Delete(f);
            t->nj = 12; for (int i = 0; i < 12; i++) { snprintf(t->jar[i].ou, 48, "ferme:%d", i + 1); snprintf(t->jar[i].plante, 24, "baie"); t->jar[i].etape = i % 4; t->jar[i].arrose = i % 2; }
            Habitant *pa = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].terrain == 2 && C.pnj[i].sorte != HB_BOITE) pa = &C.pnj[i];
            verifier(pa && villagePanneau(pa) && V.choix && V.nchoix == 2, "le panneau d'une voisine propose de visiter son domaine"); V.choix = 0; panneauChoix(0);
            int act = 0; for (int i = 0; i < C.nparc; i++) act += parcelleActive(&C.parc[i]); verifier(fermeVisite() && strstr(M.info, "Zoé") && act == 12 && fermeVue()->nbete == 2 && !FM.naide, "chez Zoé : ses 12 parcelles, ses animaux, pas mes aidants");
            FE_VUE(8.5f, 11.6f, PI, .0f, 6.5f); ATH.phase = 22; AT.t = 0; break; }
        if (ATH.phase == 22 && AT.t > .5f) { if (pris != ATH.phase) { pris = ATH.phase; capture("101r-ferme-voisine"); break; }
            int nj = P.njardin, nb = P.ferme.nbete, ar = P.argent, oe = sacCompte("oeuf-moelleux"); double vu = P.ferme.vu; int soif = -1; for (int i = 0; i < C.nparc; i++) if (C.parc[i].id == 3) soif = i;
            jardinAction(soif); verifier(VQ.t[2].jar[2].arrose && P.argent > ar && P.njardin == nj, "on arrose la plante de Zoé, contre quelques pièces"); M.nlignes = 0;
            beteParler(0); verifier(sacCompte("oeuf-moelleux") == oe && P.ferme.nbete == nb && P.ferme.vu == vu, "on caresse sa poule sans prendre ses œufs, ma ferme ne bouge pas");
            for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_FERME && !strcmp(C.pnj[i].role, "arbre")) { fermeParler(&C.pnj[i]); break; } verifier(M.nlignes && !MN.page, "on ne plante pas dans son verger"); M.nlignes = 0;
            Passage q = {0}; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, "ma-maison")) q = C.pass[i];
            villagePassage(&q); mondeEntrer("ma-maison", 3.5f, 5.5f); verifier(maisonVisite(), "sa maison s'ouvre aussi depuis sa ferme");
            for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, QUARTIER)) { q = C.pass[i]; villagePassage(&q); mondeEntrer(q.carte, q.vx + .5f, q.vy + .5f); break; } verifier(fermeVisite(), "et on ressort dans sa ferme");
            for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, QUARTIER)) { q = C.pass[i]; villagePassage(&q); mondeEntrer(q.carte, q.vx + .5f, q.vy + .5f); break; } verifier(quartierIci() && !VQ.visite && (int)M.x == 16 && (int)M.z == 12, "le chemin ramène au village, devant son portail");
            mondeEntrer("ranch", 12.5f, 9.5f); mondeEntrer(FERME, 13.5f, 1.5f); verifier(!fermeVisite() && fermeVue() == &P.ferme, "par le ranch, c'est ma ferme");
            VQ.essai = 0; VQ.connu = 0; memset(VQ.t, 0, sizeof VQ.t); P = garde; FE.lu = 0; setenv("ANIMONE_DATE", "2026-12-13", 1); heureForcee = -1; meteoForcee[0] = 0; OPT.rencontres = 1; CAMERA.cran = 1; CAMERA.voulu = CAM_CRANS[1]; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        #undef FE_ICI
        #undef FE_VUE
        break; }
    case 100: { /* agrandir et aménager sa maison (idées 11 à 15 choisies par steve, 2026-12-23 ; maison_plus.h) : la cuisinière et l'établi bien droits,
                   les travaux de l'architecte, les ensembles de meubles, la note, le jardin, les visites */
        static Partie garde; static int pi, cap;
        static const struct { const char *carte; float x, z, a, cam, d; const char *nom; } V100[] = {
            {"ma-maison", 6.5f, 4.5f, PI, .15f, 9, "100d-grand-salon"}, {"ma-maison-chambre", 4.5f, 4.5f, PI, .2f, 6.5f, "100e-chambre-cottage"}, {"ma-maison-veranda", 5.5f, 4.6f, PI, .1f, 7.5f, "100f-veranda"},
            {"ma-maison-etage", 4.5f, 4.5f, PI, .1f, 7.5f, "100g-etage"}, {"ma-maison-etage-2", 4.5f, 4.5f, PI, .1f, 7.5f, "100h-etage-2-foret"}, {"ma-maison-grenier", 4.5f, 3.5f, PI, .1f, 6.5f, "100i-grenier-hiver"},
            {"ma-maison-sous-sol", 4.5f, 4.5f, PI, .1f, 7.5f, "100j-sous-sol"}, {"ma-maison-cave", 4.5f, 4.4f, PI, .1f, 7, "100k-cave-mer"}};
        #define CAP100(nom) if (cap != ATH.phase) { cap = ATH.phase; capture(nom); AT.t = .7f; break; }      /* (la capture est prise à la fin de l'image : la suite attend la prochaine) */
        #define NV100 (int)(sizeof V100 / sizeof *V100)
        #define A100(px, pz, pa, pc, pd) { M.x = px; M.z = pz; M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; M.angle = pa; M.camAngle = pc; CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = pd; M.banniere = M.infoT = 0; }
        #define DROIT(h) (fabsf(sinf(2 * (h)->angle)) < .01f)
        if (ATH.phase == 0) {
            garde = P; cap = -1; heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); VQ.visite = 0; M.nlignes = 0; MN.page = PG_AUCUNE; OPT.rencontres = 0;
            P.nmeubles = P.ndehors = 0; P.travaux[0] = P.maisonSol[0] = P.maisonMur[0] = 0; P.argent = 100; memset(MAISON_BONUS, 0, sizeof MAISON_BONUS);
            cJSON *a; cJSON_ArrayForEach(a, mpListe("agrandissements")) oterDrap(agrDrapeau(a));
            for (int i = 0; i < palNb(); i++) { char k[64]; palCle(i, k, sizeof k); oterDrap(k); }
            C.id[0] = 0; mondeEntrer("ma-maison", 3.5f, 4.5f); Habitant *cu = NULL, *li = NULL, *de = NULL;
            for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte == HB_ATELIER) cu = h; if (h->sorte == HB_LIVRE) li = h; if (!strcmp(h->role, "decoratrice")) de = h; }
            verifier(cu && DROIT(cu) && fabsf(cu->angle) < .01f, "la cuisinière est bien droite, dos au mur (plus en diagonale)");
            verifier(li && DROIT(li) && de && C.L == 8 && C.npass == 1, "le livre d'or, la décoratrice, et seulement la porte d'entrée");
            A100(3.5f, 2.6f, PI, .15f, 5) ATH.phase = 1; AT.t = 0; break; }
        if (ATH.phase == 1 && AT.t > .5f) { CAP100("100a-cuisiniere-droite") int ko = 0, n = 0;       /* tous les ateliers de toutes les cartes */
            cJSON *l = lireJSON("cartes/liste.json"), *o; cJSON_ArrayForEach(o, l) { char f[96]; snprintf(f, sizeof f, "cartes/%s.json", jstr(o, "id", "")); char *t = lireContenu(f, NULL); int y = t && strstr(t, "\"atelier\"") != NULL; free(t); if (!y) continue;
                carteCharger(jstr(o, "id", "")); for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_ATELIER) { n++; if (!DROIT(&C.pnj[i])) { ko++; SDL_Log("[test] atelier de travers : %s %s", C.id, C.pnj[i].role); } } }
            cJSON_Delete(l); SDL_Log("[test] %d ateliers", n); verifier(n >= 3 && !ko, "toutes les cuisinières, tous les établis et machines à coudre : bien droits");
            for (int i = 0; i < 2; i++) { int u = -1; const char *id = i ? FERME : "ma-maison-etage"; C.id[0] = 0; VQ.essai = i; mondeEntrer(id, i ? 14.5f : 4.5f, i ? 7.5f : 3.5f); for (int k = 0; k < C.npnj; k++) if (C.pnj[k].sorte == HB_ATELIER && u < 0) u = k; if (i && u >= 0) { A100(C.pnj[u].x + .2f, C.pnj[u].z + 1.6f, PI, .2f, 4.5f) } }
            ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .5f) { CAP100("100b-etabli-droit") VQ.essai = 0; C.id[0] = 0; mondeEntrer("ma-maison", 3.5f, 4.5f); Habitant *ar = NULL; for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].nom, artisanNom())) ar = &C.pnj[i];
            if (ar) { atDevant(ar); histoireParler(ar); } verifier(ar && MN.page == PG_MAISON && MP.onglet == MO_TRAVAUX && pageLignes() == 8, "l'architecte ouvre la page des travaux : 8 agrandissements");
            MN.sel = 0; verifier(!travauxLancer(agrDe("chambre")) && !P.travaux[0], "sans pièces, pas de chantier"); P.argent = 400000;
            cJSON *a; cJSON_ArrayForEach(a, mpListe("agrandissements")) { char t[200]; snprintf(t, sizeof t, "%s", jstr(a, "objets", "")); for (char *q = strtok(t, ","); q; q = strtok(NULL, ",")) { while (*q == ' ') q++; char id[40]; int nb = lireDon(q, id, sizeof id); if (objetDe(id)) sacAjouter(id, nb); } }
            verifier(!travauxLancer(agrDe("etage-2")) && strstr(MN.msg, "d'abord"), "le deuxième étage attend le premier");
            IN.a = 1; menusMaj(.016f); IN.a = 0; verifier(!strcmp(P.travaux, "chambre") && P.argent == 392000, "A : la chambre est payée, le chantier commence");
            verifier(!travauxLancer(agrDe("veranda")), "un seul chantier à la fois");
            { char *t = sauvegardeTexte(); double f = P.travauxFin; int ok = chargerTexte(t); free(t); verifier(ok && !strcmp(P.travaux, "chambre") && fabs(P.travauxFin - f) < 1.5, "le chantier est gardé dans la sauvegarde"); }
            pageOuvrir(PG_MAISON); ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .4f) { CAP100("100c-page-travaux") MN.page = PG_AUCUNE; P.travauxFin = 1; M.nlignes = 0; maisonPlusTic(2);
            int ch = 0; for (int i = 0; i < C.npass; i++) ch |= !strcmp(C.pass[i].carte, "ma-maison-chambre"); verifier(aDrap("maison-chambre") && !P.travaux[0] && ch, "le chantier est fini : la porte de la chambre est là");
            Meuble *g = &P.meubles[P.nmeubles++]; memset(g, 0, sizeof *g); snprintf(g->id, sizeof g->id, "meuble-lampe"); g->x = 7; g->z = 3;       /* juste à la place de la porte de la véranda */
            cJSON *a; cJSON_ArrayForEach(a, mpListe("agrandissements")) poserDrap(agrDrapeau(a));
            int n0 = sacCompte("meuble-lampe"); oterDrap("maison-grand-salon"); C.id[0] = 0; mondeEntrer("ma-maison", 3.5f, 4.5f); verifier(P.nmeubles == 0 && sacCompte("meuble-lampe") == n0 + 1, "un meuble devant une nouvelle porte revient dans le sac");
            poserDrap("maison-grand-salon"); C.id[0] = 0; mondeEntrer("ma-maison", 3.5f, 4.5f); int ve = 0; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, "ma-maison-veranda")) ve = C.pass[i].x;
            verifier(C.L == 12 && ve == 11 && C.npass == 5, "le grand salon : 12 cases de long, la porte de la véranda suit le mur");
            /* un ensemble par pièce */
            static const char *ENP[4][2] = {{"ma-maison-chambre", "cottage"}, {"ma-maison-etage-2", "foret"}, {"ma-maison-cave", "mer"}, {"ma-maison-grenier", "hiver"}}, *SO[6] = {"lit", "table", "chaise", "armoire", "lampe", "tapis"};
            static const signed char PX[6][2] = {{2, 1}, {4, 2}, {3, 2}, {5, 0}, {1, 0}, {3, 3}}; MP.connu = 1;
            for (int p = 0; p < 4; p++) for (int i = 0; i < 6; i++) { if (!p && i == 5) maisonPlusMaj(); if (!p && i == 5) verifier(!(MP.faits & 1) && platBonus(EP_XP) < 1.001f * (P.platEffet == EP_XP ? P.platMult : 1), "cinq meubles sur six : pas encore de bonus");
                Meuble *m = &P.meubles[P.nmeubles++]; memset(m, 0, sizeof *m); snprintf(m->id, sizeof m->id, "meuble-%s-%s", SO[i], ENP[p][1]); m->x = PX[i][0]; m->z = PX[i][1]; snprintf(m->carte, sizeof m->carte, "%s", ENP[p][0]); }
            maisonPlusMaj(); verifier(MP.faits == 15 && fabsf(MAISON_BONUS[EP_XP] - .05f) < .001f && fabsf(MAISON_BONUS[EP_ARGENT] - .1f) < .001f, "les quatre ensembles complets : leurs bonus");
            P.meubles[0].z = 5; snprintf(P.meubles[0].carte, 32, "ma-maison-cave"); maisonPlusMaj(); verifier(MP.faits == 14 && MAISON_BONUS[EP_XP] < .001f, "le lit dans une autre pièce : l'ensemble n'est plus complet"); P.meubles[0].z = 1; snprintf(P.meubles[0].carte, 32, "ma-maison-chambre"); maisonPlusMaj();
            P.njardin = 0; for (int i = 0; i < 4; i++) { snprintf(P.jardin[P.njardin].ou, 48, "ma-maison-veranda:%d", 101 + i); snprintf(P.jardin[P.njardin].plante, 24, "baie"); P.jardin[P.njardin].etape = i; P.jardin[P.njardin].arrose = i != 1; P.jardin[P.njardin].t = (double)time(NULL); P.njardin++; }
            pi = 0; ATH.phase = 4; break; }
        if (ATH.phase == 4) { if (pi >= NV100) { ATH.phase = 6; AT.t = 0; break; }
            C.id[0] = 0; mondeEntrer(V100[pi].carte, V100[pi].x, V100[pi].z); verifier(!strcmp(C.id, V100[pi].carte) && C.maison && C.npass >= 1, V100[pi].carte); A100(V100[pi].x, V100[pi].z, V100[pi].a, V100[pi].cam, V100[pi].d)
            for (int i = 0; i < C.npass; i++) { char f[96]; snprintf(f, sizeof f, "cartes/%s.json", C.pass[i].carte); cJSON *j = lireJSON(f); int l = !strcmp(C.pass[i].carte, "ma-maison") ? maisonLargeur() : (int)jnum(j, "largeur", 0);
                if (!j || C.pass[i].vx < 0 || (strcmp(C.pass[i].carte, QUARTIER) && (C.pass[i].vx >= l || C.pass[i].vy >= (int)jnum(j, "hauteur", 0)))) verifier(0, "une porte mène hors de la pièce"); cJSON_Delete(j); }
            ATH.phase = 5; AT.t = 0; break; }
        if (ATH.phase == 5 && AT.t > .6f) { M.banniere = M.infoT = 0; CAP100(V100[pi].nom) SDL_Log("[test] %s : %d appels, %d triangles", V100[pi].nom, STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "la pièce tient le budget"); pi++; cap = -1; ATH.phase = 4; break; }
        if (ATH.phase == 6 && AT.t > .1f) { MP.onglet = MO_ENSEMBLES; pageOuvrir(PG_MAISON); ATH.phase = 7; AT.t = 0; break; }
        if (ATH.phase == 7 && AT.t > .4f) { CAP100("100l-page-ensembles") IN.rb = 1; menusMaj(.016f); IN.rb = 0; verifier(MP.onglet == MO_NOTE, "R : la note de déco"); int no = maisonNote(), a = P.argent; SDL_Log("[test] note de la maison : %d", no);
            verifier(no >= 24 * 3 + 4 * 40 + 8 * 25 && palPrendre(0) && P.argent == a + 500 && !palPrendre(0), "une récompense par palier, une seule fois"); verifier(!palPrendre(99), "pas de palier inconnu"); ATH.phase = 8; AT.t = 0; break; }
        if (ATH.phase == 8 && AT.t > .4f) { CAP100("100m-page-note") MN.page = PG_AUCUNE;
            /* le jardin : clôtures reliées, chemin, fontaine, bancs, lampions ; on tourne un meuble */
            P.terrain = 1; P.ndehors = 0; P.facade = 0; VQ.essai = 1; P.njardin = 0; cJSON *j = cJSON_Parse("{\"terrains\": [{\"n\": 1, \"id\": \"moi00001\", \"nom\": \"Toi\", \"moi\": 1, \"champs\": 4},"
                " {\"n\": 2, \"id\": \"zoe00001\", \"nom\": \"Zoé\", \"champs\": 4, \"jardin\": [{\"ou\": \"ma-maison-veranda:101\", \"plante\": \"baie\", \"etape\": 1, \"arrose\": 0}], \"maison\": {\"travaux\": [\"maison-veranda\"], \"meubles\": []}}]}"); quartierLire(j); cJSON_Delete(j);
            C.id[0] = 0; mondeEntrer(FERME, 29.5f, 20.5f); decorOuvrir(); int lib = 0; for (int z = 0; z < C.H; z++) for (int x = 0; x < C.L; x++) lib += dehorsPermis(x, z);
            verifier(lib > 400 && !dehorsPermis(0, 5) && !dehorsPermis(6, 3) && !dehorsPermis(30, 10), "tout le domaine se décore, sauf là où il y a déjà quelque chose");
            #define JARD(so, X, Z, R) { sacAjouter("meuble-" so, 1); decorListe(); DEC.vide = 0; for (int k = 0; k < DEC.nliste; k++) if (!strcmp(DEC.liste[k], "meuble-" so)) DEC.sel = k; DEC.x = X; DEC.z = Z; DEC.rot = R; decorPoser(); }
            JARD("cloture-blanche", 30, 21, 0) JARD("cloture-blanche", 31, 21, 0) JARD("cloture-blanche", 32, 21, 0) JARD("cloture-blanche", 32, 20, 0) JARD("cloture-blanche", 32, 19, 0)
            verifier(P.ndehors == 5 && jardinLiens(P.dehors, 5, &P.dehors[1]) == (1 | 4) + 16 && (jardinLiens(P.dehors, 5, &P.dehors[2]) & 15) == (2 | 4), "les barrières se relient à leurs voisines, avec un angle");
            JARD("chemin-pierre", 31, 17, 0) JARD("chemin-pierre", 31, 18, 0) JARD("chemin-pierre", 31, 19, 0) verifier(!C.bloque[18][31], "on marche sur le chemin");
            JARD("fontaine", 33, 18, 0) JARD("banc-jardin", 33, 21, 0) JARD("lampion", 30, 18, 0) JARD("massif-fleuri", 30, 19, 0) JARD("arche-fleurie", 31, 20, 0) JARD("balancoire", 33, 20, 0) JARD("haie-taillee", 33, 22, 0) JARD("haie-taillee", 34, 22, 0) JARD("haie-taillee", 35, 22, 0) JARD("parasol", 34, 19, 0) JARD("mare", 34, 17, 0) JARD("nichoir", 35, 19, 0)
            #undef JARD
            verifier(P.ndehors == 20, "vingt décorations dans le jardin"); DEC.x = 33; DEC.z = 21; int m = -1; for (int i = 0; i < P.ndehors; i++) if (P.dehors[i].x == 33 && P.dehors[i].z == 21) m = i;
            IN.geste = 1; decorMaj(); IN.geste = 0; verifier(m >= 0 && P.dehors[m].r == 2 && fabsf(meubleTour(33, 21, 2) - PI / 2) < .01f, "ZL : un quart de tour"); decorTourner(); verifier(P.dehors[m].r == 3, "et encore un"); decorTourner(); decorTourner(); decorTourner(); verifier(P.dehors[m].r == 2, "et le tour complet"); P.dehors[m].r = 1;
            ATH.phase = 9; AT.t = 0; DEC.x = 29; DEC.z = 18; A100(33.5f, 21.5f, PI, .1f, 10) break; }
        if (ATH.phase == 9 && AT.t > .6f) { CAP100("100n-decorer-jardin") decorFermer(); { char *t = sauvegardeTexte(); int ok = chargerTexte(t); free(t); verifier(ok && P.ndehors == 20, "le jardin est gardé dans la sauvegarde"); }
            SDL_Log("[test] jardin : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "le jardin tient le budget"); ATH.phase = 10; AT.t = 0; A100(31.5f, 22.2f, PI, .12f, 5.5f) break; }
        if (ATH.phase == 10 && AT.t > .6f) { CAP100("100o-jardin") heureForcee = 21; ATH.phase = 11; AT.t = 0; break; }
        if (ATH.phase == 11 && AT.t > .6f) { CAP100("100p-jardin-nuit") heureForcee = 14;
            /* chez Zoé : sa véranda, sa plante qui a soif, son livre d'or */
            VQ.visite = 1; VQ.visiteT = 2; snprintf(VQ.visiteNom, sizeof VQ.visiteNom, "Zoé"); C.id[0] = 0; mondeEntrer("ma-maison", 3.5f, 4.5f); int ve = 0, et = 0; for (int i = 0; i < C.npass; i++) { ve |= !strcmp(C.pass[i].carte, "ma-maison-veranda"); et |= !strcmp(C.pass[i].carte, "ma-maison-etage"); }
            verifier(ve && !et && C.L == 8, "chez Zoé : ses travaux à elle (la véranda, pas l'étage)"); Habitant *li = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_LIVRE) li = &C.pnj[i]; if (li) histoireParler(li);
            verifier(li && MN.page == PG_MAISON && pageLignes() == motNb() && motNb() >= 6, "le livre d'or de Zoé : choisir un mot"); ATH.phase = 12; AT.t = 0; break; }
        if (ATH.phase == 12 && AT.t > .4f) { CAP100("100q-livre-or") IN.a = 1; menusMaj(.016f); IN.a = 0; verifier(MP.nlivre == 1 && strstr(MN.msg, "livre d'or"), "le mot est laissé"); MN.page = PG_AUCUNE;
            C.id[0] = 0; mondeEntrer("ma-maison-veranda", 3.5f, 2.6f); int a = P.argent; char b[80] = ""; jardinEtiquette(0, b, sizeof b); verifier(!strcmp(b, "Arroser pour Zoé"), "« Arroser pour Zoé »"); A100(3.5f, 2.6f, PI, .1f, 5) ATH.i = a; ATH.phase = 13; AT.t = 0; break; }
        if (ATH.phase == 13 && AT.t > .4f) { CAP100("100r-arroser-voisin") jardinAction(0); verifier(VQ.t[2].jar[0].arrose == 1 && P.argent == ATH.i + 20 && M.nlignes == 2, "arrosée : quelques pièces pour le service"); M.nlignes = 0; jardinAction(0); verifier(P.argent == ATH.i + 20, "une seule fois"); M.nlignes = 0;
            /* et ce que les autres ont fait chez moi */
            P.njardin = 1; memset(&P.jardin[0], 0, sizeof P.jardin[0]); snprintf(P.jardin[0].ou, 48, "ma-maison-veranda:102"); snprintf(P.jardin[0].plante, 24, "baie"); cJSON *j = cJSON_Parse("{\"arroses\": [{\"ou\": \"ma-maison-veranda:102\", \"plante\": \"baie\", \"etape\": 0, \"t\": 5, \"de\": \"Zoé\"}], \"mots\": 1}"); visitesRecues(j); cJSON_Delete(j);
            verifier(P.jardin[0].arrose == 1 && P.jardin[0].t == 5 && strstr(M.info, "Zoé a arrosé"), "Zoé a arrosé ma plante : elle pousse"); MP.nouveaux = 0;
            VQ.visite = 0; VQ.essai = 0; P = garde; maisonPlusMaj(); OPT.rencontres = 1; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
        #undef CAP100
        #undef A100
        #undef DROIT
        break; }
    case 101: autotestIcones(); break;
    case 102: return autotestDuelCartes(dt);      /* le Duel d'Animones, idées 7 à 15 (steve, 2026-12-23) */
    case 103: autotestAmbiance(); break;         /* les musiques et les sons d'ambiance (steve, 2026-12-23) : ambiance_essai.h */
    case 104:  /* la Place des Jeux (idées 1 à 6 choisies par steve, 2026-12-23) : une partie de chaque jeu, les tickets, l'échoppe (jeux3d_essai.h) */
        if (jeux3dEssai()) suivante();
        break;
    case 105: autotestArcade(); break;
    case 106: { /* les sols extérieurs en textures (demande de steve, 2026-12-23) : sols3d.json, l'atlas des sols, les jointures et les talus */
        static Partie garde; static int k; static const char *V[] = {"bourg-trefle", "plage-des-marees", "desert-dore", "village-des-neiges", "voltaville"};
        #define SO_ALLER(c) do { int px = 12, pz = 12; C.id[0] = 0; mondeEntrer(c, px + .5f, pz + .5f); for (int q = 0; q < C.L * C.H; q++) { int x = (q + 8 * C.L + 10) % (C.L * C.H) % C.L, y = (q + 8 * C.L + 10) % (C.L * C.H) / C.L; if (y > 5 && y < C.H - 4 && x > 4 && x < C.L - 5 && !C.bloque[y][x] && !C.bloque[y + 1][x] && !C.bloque[y + 2][x]) { px = x; pz = y; break; } } \
            M.x = px + .5f; M.z = pz + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = px; M.caseZ = pz; M.suiv = v3(M.x + .8f, M.y, M.z + .5f); M.camAngle = .3f; CAMERA.voulu = 8; M.banniere = M.infoT = 0; M.nlignes = 0; AT.t = 0; } while (0)
        if (ATH.phase == 0) {
            garde = P; heureForcee = 11; snprintf(meteoForcee, sizeof meteoForcee, "beau"); M.monture = M.surf = 0; PHYS_EAU = 0; MN.page = PG_AUCUNE; ETAT = E_MONDE; OPT.rencontres = 0; k = 0; SO_ALLER(V[0]);
            int ok = 1; for (const char *q = ".,hfoMkOni=trTGe:dz#PSgcvlRpxuN"; *q; q++) { const SolT *t = solT(*q); if (t->tuile < 0 || t->mur < 0) { ok = 0; SDL_Log("[test] sol sans image : %c", *q); } }
            verifier(ok, "chaque sol extérieur a son image et celle de ses côtés"); verifier(SOLA.n <= SOL_COLS * SOL_COLS && SOLA_TEX, "toutes tiennent dans l'atlas des sols"); solsFin();
            verifier(solT('.')->niveau > solT('=')->niveau && solT('p')->niveau == 0 && solT('~')->tuile < 0, "l'herbe déborde sur les chemins, un pont a un bord net, l'eau garde la sienne");
            Constr c = {0}; int tous = 1, bords = 0; for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) { int n0 = c.n; solJointures(&c, x, y); bords += c.n > n0; solCarre(&c, x, y, 0, C.sol[y][x]); }
            for (int i = 0; i < c.n; i++) { const float *d = c.v + (size_t)i * VF; if (d[12] >= SOL_CASE && (d[10] < -.05f || d[10] > 1.05f || d[11] < -.05f || d[11] > 1.05f || d[4] < .9f)) tous = 0; }
            verifier(bords > 20 && tous, "les festons entre l'herbe et les chemins ; chaque morceau du sol reste dans son image"); free(c.v);
            Constr m = {0}; int n1; solTalus(&m, 5, 5, 2, .6f, 0, 1); n1 = m.n; char s0 = C.sol[5][5]; C.sol[5][5] = '.'; solTalus(&m, 5, 5, 2, .6f, 0, 0); C.sol[5][5] = s0; verifier(m.n - n1 > n1, "l'herbe retombe sur les talus"); free(m.v);
            V3 a = couleurSol('.'), b = SOLA.moy[solT('.')->tuile]; SolD d = solD('.'); verifier(fabsf(a.x - b.x) + fabsf(a.y - b.y) + fabsf(a.z - b.z) < .01f && fabsf(d.teinte.y - 1) < .01f, "sans saison, l'image garde ses couleurs");
            cJSON *f = cJSON_GetObjectItem(cJSON_GetObjectItem(SOLA.j, "sols"), "herbe"); cJSON_ReplaceItemInObject(f, "couleur", cJSON_CreateString("#c86432")); SOLA.t['.'].lu = 0; a = couleurSol('.'); d = solD('.');
            verifier(fabsf(a.x - 200 / 255.f) < .01f && d.teinte.x > 1.2f && d.teinte.y < .8f, "une couleur choisie dans l'atelier teinte l'image"); SOLA.gen = -1; ATH.phase = 1; SO_ALLER(V[0]); break; }
        if (AT.t > .3f) { char n[60]; snprintf(n, sizeof n, "106%c-sols-%s", 'a' + k, V[k]); capture(n); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "budget d'une image avec les sols en textures");
            if (++k < 5) { SO_ALLER(V[k]); break; }
            int libre = 1; for (int q = 0; q < 6; q++) { SOLA.n = SOL_COLS * SOL_COLS - 3; solsDebut(); libre &= SOLA.n == 0; carteCharger(V[q % 5]); libre &= solT(C.sol[C.H / 2][C.L / 2])->tuile >= 0; } verifier(libre, "l'atlas des sols se vide quand il est presque plein");
            P = garde; heureForcee = -1; meteoForcee[0] = 0; mondeEntrer("bourg-trefle", 22.5f, 17.5f); ATH.phase = 0; suivante(); }
        #undef SO_ALLER
        } break;
    case 107: if (quetes3dEssai()) suivante(); break;      /* les quêtes de la 3D et le Val d'Aquarelle (steve, 2026-12-23) : quetes3d_essai.h */
    case 108: if (evtEssai()) suivante(); break;               /* les événements en ligne (evenements3d_essai.h) */
    case 109: autotestMusee(); break;      /* pêche, insectes, musée (idée 4 de steve, 2026-12-23 ; musee_essai.h) */
    case 110: autotestTransports(); break;      /* à dos d'Animone, la barque, le petit train (idée 7 de steve, 2026-12-23) */
    case 111: autotestVillage(dt); break;      /* une maison pour chaque habitant, ses journées, la pluie, le marché, les fêtes (steve, 2026-12-23 ; autotest_village.h) */
    case 112: autotestManette(); break;      /* les boutons de la manette de la Switch (bug signalé par steve, 2026-12-23) */
    case 113: domaineEssai(); break;      /* réaménager son domaine, reprendre une partie d'avant (steve, 2026-12-23 ; domaine_essai.h) */
    case 114: {  /* l'heure et la météo en haut à gauche (demande de steve, 2026-12-24) */
        static const struct { const char *carte, *meteo, *nom, *ico, *cap; float h; } V[] = {
            {"route-1", "beau", "Beau temps", "soleil", "beau", 9.1f}, {"route-1", "beau", "Nuit claire", "lune", "nuit", 23.5f}, {"route-1", "pluie", "Pluie", "meteo-pluie", "pluie", 14}, {"route-1", "orage", "Orage", "meteo-orage", "orage", 16.75f},
            {"col-des-neiges", "neige", "Neige", "meteo-neige", "neige", 10}, {"route-1", "brume", "Brume", "meteo-brume", "brume", 7}, {"route-1", "vent", "Vent", "meteo-vent", "vent", 12}, {"village-sakura", "petales", "Pétales", "meteo-petales", "petales", 15},
            {"route-1", "feuilles", "Feuilles", "meteo-feuilles", "feuilles", 17}, {"route-1", "lucioles", "Lucioles", "meteo-lucioles", "lucioles", 22}, {"ma-maison", "pluie", "", "soleil", "maison", 14}};
        const int n = (int)(sizeof V / sizeof *V); static int k; static float hAv;
        if (ATH.phase == 0) { hAv = heureForcee; k = 0; M.monture = M.surf = 0; PHYS_EAU = 0; MN.page = PG_AUCUNE; ETAT = E_MONDE; OPT.rencontres = 0; ATH.phase = 1; }
        if (ATH.phase == 1) { heureForcee = V[k].h; snprintf(meteoForcee, sizeof meteoForcee, "%s", V[k].meteo); C.id[0] = 0; mondeEntrer(V[k].carte, k == n - 1 ? 3.5f : 1.5f, k == n - 1 ? 4.5f : 1.5f); M.nlignes = 0; M.banniere = M.infoT = 0; ATH.phase = 2; AT.t = 0; break; }
        if (ATH.phase == 2 && AT.t > .4f) {
            const char *ico, *nom = meteoNom(&ico); char b[64], c[160], x[44]; snprintf(b, sizeof b, "114%c-meteo-%s", 'a' + k, V[k].cap); capture(b); heureTexte(b, sizeof b); snprintf(x, sizeof x, "ui-%s", ico);
            snprintf(c, sizeof c, "en haut à gauche : %s %s", b, nom); verifier(heureMeteoVisible() && !strcmp(nom, V[k].nom) && !strcmp(ico, V[k].ico) && iconeTex(x, NULL), c);
            if (++k < n) { ATH.phase = 1; break; }
            heureForcee = 9.1f; heureTexte(b, sizeof b); verifier(!strcmp(b, "9 h 06"), "9,1 heures s'écrit « 9 h 06 »"); heureForcee = 23.999f; heureTexte(b, sizeof b); verifier(!strcmp(b, "23 h 59"), "juste avant minuit : 23 h 59");
            MN.page = PG_MENU; verifier(!heureMeteoVisible(), "cachée quand un menu est ouvert"); MN.page = PG_AUCUNE; ATH.phase = 3; AT.t = 0; break; }
        if (ATH.phase == 3 && AT.t > .1f) {      /* (la capture de la maison est prise à la fin de l'image) */
            heureForcee = hAv; meteoForcee[0] = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 8.5f); ATH.phase = 0; suivante(); }
        break; }
    case 115: bourgEssai(); break;      /* le grand Bourg-Trèfle : trois portails écartés, musée, maisons (steve, 2026-12-24 ; bourg_essai.h) */
    case 116: qualiteEssai(); break;      /* les personnages au maximum, la page Qualité, B dans le menu « Plus » (steve, 2026-12-24 ; qualite_essai.h) */
    case 117: rocherEssai(); break;      /* tenir et tirer un rocher coincé (steve, 2026-12-26 ; rocher_essai.h) */
    default:
        SDL_Log("[test] fini : %d erreur(s)", AT.erreurs);
        return 1;
    }
    return 0;
}
