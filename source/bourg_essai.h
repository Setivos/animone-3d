/* bourg_essai.h — l'étape 115 du scénario (autotest.h) : le grand Bourg-Trèfle (steve, 2026-12-24 : « plus grande et mieux disposée entre le portail du raid,
   la zone de jeu et le monde peinture ») ; tools/bourg3d.py écrit la carte. */
#pragma once

static struct { int phase, vue, fete; char vu[CARTE_MAX][CARTE_MAX]; } BGE;
/* toutes les cases où l'on va à pied depuis (x, z) */
static void bgMarcher(int x, int z) {
    static short file[CARTE_MAX * CARTE_MAX][2]; int n = 0, k = 0; memset(BGE.vu, 0, sizeof BGE.vu); BGE.vu[z][x] = 1; file[n][0] = (short)x; file[n++][1] = (short)z;
    while (k < n) { int cx = file[k][0], cz = file[k++][1]; static const int V[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int v = 0; v < 4; v++) { int a = cx + V[v][0], b = cz + V[v][1]; if (a < 0 || b < 0 || a >= C.L || b >= C.H || BGE.vu[b][a] || C.bloque[b][a] || solEau(C.sol[b][a])) continue;
            BGE.vu[b][a] = 1; file[n][0] = (short)a; file[n++][1] = (short)b; } }
}
/* on arrive jusqu'à cette case, ou juste à côté (un portail, une porte) */
static int bgPres(int x, int z) { for (int b = z - 1; b <= z + 1; b++) for (int a = x - 1; a <= x + 1; a++) if (a >= 0 && b >= 0 && a < C.L && b < C.H && BGE.vu[b][a]) return 1; return 0; }
static Passage *bgVers(const char *carte) { for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, carte)) return &C.pass[i]; return NULL; }
/* les portes de la carte (steve, 2026-12-25) : passer devant ne fait pas entrer, aller dessous si ; renvoie celles qui ratent */
static int bgPortes(int *nb) {
    int ko = 0;
    for (int i = 0; i < C.npass; i++) { const Passage *p = &C.pass[i]; if (p->porteL <= 0) continue; if (nb) ++*nb;
        int devant = porteDessous(p, p->x + .5f, p->y + .5f), dessous = 0; float x = p->porteX, z = p->y + .5f;
        for (int k = -10; k <= 10; k++) devant |= porteDessous(p, p->x + .5f + k * .1f, p->y + .2f);
        for (int k = 0; k < 60 && !dessous; k++) { physDeplacer(&x, &z, 0, -.03f, .24f); dessous = porteDessous(p, x, z); }
        if (devant || !dessous) { ko++; SDL_Log("[test] %s : la porte vers %s (%d, %d) : devant %d, dessous %d, arrêté en %.2f %.2f", C.id, p->carte, p->x, p->y, devant, dessous, x, z); } }
    return ko;
}
static void bgPlan(const char *quoi) {
    static const char *VERS[] = {"laboratoire", "musee", "maison-rose", "club-cartes", "boutique", "nid-douillet", "place-des-jeux", "sentier-des-pinceaux", "route-1", "ranch",
        "chez-bourg-trefle-lili", "chez-bourg-trefle-archiviste-eloi", "chez-bourg-trefle-facteur-emile"};
    int manque = 0, loin = 0, ferme = 0; Habitant *r = NULL; char b[200]; bgMarcher(32, 11);
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_RAID) r = &C.pnj[i];
    for (int i = 0; i < (int)(sizeof VERS / sizeof *VERS); i++) { Passage *p = bgVers(VERS[i]); if (!p) { manque++; SDL_Log("[test] %s : pas de passage vers %s", quoi, VERS[i]); } else if (!bgPres(p->x, p->y)) { ferme++; SDL_Log("[test] %s : %s est hors d'atteinte", quoi, VERS[i]); } }
    snprintf(b, sizeof b, "%s : 50 x 38 cases, le musée, les maisons des habitants et les trois portails sont là", quoi); verifier(C.L == 50 && C.H == 38 && !manque && r, b);
    snprintf(b, sizeof b, "%s : on va partout à pied", quoi); verifier(!ferme && r && bgPres((int)r->x, (int)r->z), b);
    { int nb = 0, ko = bgPortes(&nb); snprintf(b, sizeof b, "%s : on entre sous les %d portes, pas en passant devant", quoi, nb); verifier(nb >= 9 && !ko, b); }
    Passage *j = bgVers("place-des-jeux"), *t = bgVers("sentier-des-pinceaux");
    if (r && j && t) loin = hypotf(r->x - j->x, r->z - j->y) >= 14 && hypotf(r->x - t->x, r->z - t->y) >= 14 && hypotf((float)(j->x - t->x), (float)(j->y - t->y)) >= 14;
    snprintf(b, sizeof b, "%s : au moins 14 cases entre le raid, l'arche des Jeux et le tableau des peintres", quoi); verifier(loin, b);
}
static void bourgEssai(void) {
    static Partie garde; static char date[24];
    static const struct { const char *nom; float x, z, recul; } VUES[] = {{"raid", 24.5f, 30.5f, 6}, {"raid-large", 27.5f, 30.5f, 9}, {"grande-rue", 16.5f, 12.5f, 8}, {"peintres", 45.5f, 9.5f, 8}, {"arche", 9.5f, 33.f, 8}, {"quartier", 42.5f, 20.5f, 9}, {"etang", 24.5f, 22.f, 12}};
    const int nv = (int)(sizeof VUES / sizeof *VUES);
    if (BGE.phase == 0) { garde = P; snprintf(date, sizeof date, "%s", getenv("ANIMONE_DATE") ? getenv("ANIMONE_DATE") : ""); memset(&BGE, 0, sizeof BGE); VV.force = 1; vvCharger(); q3Recharger(1); poserDrap("badges-r1-1");      /* le tableau des peintres est une porte des quêtes 3D */
        /* une partie laissée là où il y a maintenant un mur ou de l'eau */
        snprintf(P.carte, sizeof P.carte, "bourg-trefle"); P.x = 24.5f; P.z = 15.5f; continuerMonde(); verifier(!C.bloque[(int)M.z][(int)M.x] && !solEau(C.sol[(int)M.z][(int)M.x]), "une partie laissée au milieu de l'étang d'aujourd'hui reprend sur la rive");
        P.x = 16.5f; P.z = 8.5f; continuerMonde(); verifier(!C.bloque[(int)M.z][(int)M.x], "... et une partie laissée dans les murs du musée, dehors"); BGE.phase = 1; return; }
    if (BGE.phase == 1) { if (BGE.vue == 0 || BGE.vue == nv) { if (BGE.vue) { BGE.fete++; BGE.vue = 0; } if (BGE.fete == 2) { BGE.phase = 3; return; } if (BGE.fete) poserDrap("champion"); }
        vvtAller("bourg-trefle", VUES[BGE.vue].x, VUES[BGE.vue].z, 11, "beau", BGE.fete ? "2027-01-01" : "2026-12-13"); CAMERA.voulu = CAMERA.dist = VUES[BGE.vue].recul;
        if (!BGE.vue) bgPlan(BGE.fete ? "Bourg-Trèfle en fête" : "Bourg-Trèfle"); BGE.phase = 2; return; }
    if (BGE.phase == 2) { M.banniere = 0; M.nlignes = 0; if (AT.t < .6f) return; char n[60], b[120]; snprintf(n, sizeof n, "115-%s%s", VUES[BGE.vue].nom, BGE.fete ? "-fete" : ""); capture(n);
        snprintf(b, sizeof b, "%s : l'image reste légère (%d appels, %d triangles)", n + 4, STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, b); BGE.vue++; BGE.phase = 1; return; }
    if (AT.attente[0]) return;
    q3Recharger(0); P = garde; P.drapVer++; drapChange(); PEINT.on = 0; VV.force = 0; heureForcee = -1; meteoForcee[0] = 0; setenv("ANIMONE_DATE", date, 1); OPT.rencontres = 1; CAMERA.voulu = CAM_CRANS[CAMERA.cran]; C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 11.8f); memset(&BGE, 0, sizeof BGE); suivante();
}
