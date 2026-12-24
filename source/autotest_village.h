/* autotest_village.h — l'étape 111 du scénario : la vie du village (vie_village.h), inclus par autotest.h.
   Pour regarder : ANIMONE3D_ETAPE=111 et ANIMONE3D_VILLAGES="<carte>@<heure>@<météo>@<date>@<x>@<z>@<recul>;…" (une capture 112v-… par endroit, sans vérifications ;
   sans x et z : devant la place du quartier). */
#pragma once

static struct { int n, phase; float t; char v[90]; } ATVV;
static void vvtAller(const char *carte, float x, float z, float heure, const char *meteo, const char *date) {
    heureForcee = heure; snprintf(meteoForcee, sizeof meteoForcee, "%s", meteo[0] ? meteo : "beau"); if (date[0]) setenv("ANIMONE_DATE", date, 1);
    ETAT = E_MONDE; MN.page = PG_AUCUNE; OPT.rencontres = 0; M.monture = M.surf = 0; PHYS_EAU = 0; M.nlignes = 0; M.banniere = M.infoT = 0; C.id[0] = 0; mondeEntrer(carte, 3.5f, 3.5f);
    if (x < 0) { x = VV.place ? VV.cx + .5f : C.L / 2; z = VV.place ? VV.cz + 1.2f : C.H / 2; }
    M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)x; M.caseZ = (int)z; M.suiv = v3(x + .9f, M.y, z + .3f); M.angle = PI; M.camAngle = 0; AT.t = 0;
}
static int vvtDe(const char *cle) { for (int i = 0; i < C.npnj; i++) if (VHB[i].r && !strcmp(VV.r[VHB[i].r - 1].cle, cle)) return i; return -1; }
/* regarder : la liste d'endroits */
static int vvtRegarder(void) {
    const char *l = getenv("ANIMONE3D_VILLAGES"); if (!l) return 0;
    if (ATVV.n && AT.t < .5f) { M.banniere = 0; return 1; }
    if (ATVV.n && ATVV.t < 1) { ATVV.t = 1; char n[60]; snprintf(n, sizeof n, "112v-%02d-%s", ATVV.n, C.id); capture(n); SDL_Log("[test] %s : %d appels, %d triangles", n, STATS_IMAGE.appels, STATS_IMAGE.triangles); return 1; }
    if (AT.attente[0]) return 1;
    const char *p = l; for (int k = 0; k < ATVV.n; k++) { p = strchr(p, ';'); if (!p) { suivante(); return 1; } p++; }
    ATVV.t = 0; char c[200], *q[7] = {"bourg-trefle", "12", "", "", "-1", "-1", "8"}; snprintf(c, sizeof c, "%s", p); char *f = strchr(c, ';'); if (f) *f = 0;
    char *s = c; for (int k = 0; k < 7 && s; k++) { char *a = strchr(s, '@'); if (a) *a++ = 0; if (*s) q[k] = s; s = a; }
    ATVV.n++; vvtAller(q[0], (float)atof(q[4]), (float)atof(q[5]), (float)atof(q[1]), q[2], q[3]); CAMERA.voulu = (float)atof(q[6]); return 1;
}
/* faire passer du temps sans dessiner */
static void vvtTemps(float sec) { for (float t = 0; t < sec; t += .1f) { TEMPS += .1f; habitantsMaj(.1f); } }
static void vvtMeteo(const char *m) { snprintf(meteoForcee, sizeof meteoForcee, "%s", m); snprintf(C.meteo, sizeof C.meteo, "%s", strcmp(m, "beau") ? m : ""); }
static struct { int k, loges, sansPorte, sansMaison, coinces, dehors, dedans, mouilles, murs, act[VA_SORTIR + 1]; } VT;
/* une journée entière dans chaque village */
static void vvtJournee(const char *v) {
    vvtAller(v, 1.5f, 1.5f, 12, "beau", "2026-12-14"); M.x = M.z = -50; int ici = 0, n = (int)strlen(v);
    for (int r = 0; r < VV.nr; r++) if (!strncmp(VV.r[r].cle, v, (size_t)n) && VV.r[r].cle[n] == ':') { ici++; int x, z, i = vvtDe(VV.r[r].cle); char f[100]; snprintf(f, sizeof f, "cartes/%s.json", VV.r[r].chez); cJSON *j = lireJSON(f); if (!j) VT.sansMaison++; cJSON_Delete(j);
        if (!vvPorte(&VV.r[r], &x, &z) || i < 0) { VT.sansPorte++; SDL_Log("[test] pas de porte pour %s", VV.r[r].cle); } }
    VT.loges += ici;
    for (int t = 0; t < 60; t++) { vvtTemps(2); for (int i = 0; i < C.npnj; i++) if (VHB[i].r) { if (VHB[i].etat == VE_FAIT) VT.act[VHB[i].act]++;
        const Habitant *h = &C.pnj[i]; int x = (int)h->x, z = (int)h->z; if (!h->cache && VHB[i].etat == VE_VA && VHB[i].i > 0 && VHB[i].i < VHB[i].n && (C.bloque[z][x] == 1 || solEau(C.sol[z][x]))) { VT.murs++; SDL_Log("[test] %s : %s dans le décor en %d,%d", v, h->nom, x, z); } } }
    heureForcee = 1; vvtTemps(120); for (int i = 0; i < C.npnj; i++) if (VHB[i].r && !vvDebout(&VV.r[VHB[i].r - 1]) && !C.pnj[i].cache) { VT.dehors++; SDL_Log("[test] %s : %s est encore dehors la nuit (%d, en %.1f,%.1f)", v, C.pnj[i].nom, VHB[i].act, C.pnj[i].x, C.pnj[i].z); }
    heureForcee = 17; for (int i = 0; i < C.npnj; i++) VHB[i].fin = fminf(VHB[i].fin, 1); int so = 0; vvtTemps(12); for (int i = 0; i < C.npnj; i++) so += VHB[i].r && VHB[i].etat != VE_DEDANS; if (ici && !so) { VT.dedans++; SDL_Log("[test] %s : personne dehors le jour", v); }
    vvtMeteo("pluie"); vvtTemps(60); for (int i = 0; i < C.npnj; i++) if (VHB[i].r && !C.pnj[i].cache && !VHB[i].parapluie && VHB[i].act != VA_ABRI && vvDebout(&VV.r[VHB[i].r - 1])) { VT.mouilles++; SDL_Log("[test] %s : %s reste sous la pluie (%d)", v, C.pnj[i].nom, VHB[i].act); }
}
static void autotestVillage(float dt) {
    (void)dt; VV.force = 1; OPT.rencontres = 0; if (vvtRegarder()) return;
    static Partie garde; static char date[24]; cJSON *vs = cJSON_GetObjectItem(VV.j, "villages");
    #define VV_CAP(q) { M.banniere = 0; if (!ATVV.n) { ATVV.n = 1; capture(q); return; } ATVV.n = 0; }
    #define VV_BUDGET(q) verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, q)
    switch (ATVV.phase) {
    case 0: garde = P; snprintf(date, sizeof date, "%s", getenv("ANIMONE_DATE") ? getenv("ANIMONE_DATE") : ""); memset(&VT, 0, sizeof VT); vvCharger(); ATVV.phase = 1; break;
    case 1: { cJSON *v = cJSON_GetArrayItem(vs, VT.k); if (v) { char id[56]; snprintf(id, sizeof id, "%s", v->string); vvtJournee(id); VT.k++; break; }
        SDL_Log("[test] %d villages, %d habitants logés ; activités vues : poste %d, banc %d, arroser %d, balayer %d, bavarder %d, pêcher %d, promenade %d, lire %d, gym %d", VT.k, VT.loges, VT.act[0], VT.act[1], VT.act[2], VT.act[3], VT.act[4], VT.act[5], VT.act[7], VT.act[8], VT.act[9]);
        verifier(VT.k >= 21 && VT.loges == VV.nr && VV.nr >= 100, "chaque habitant des villages a sa maison"); verifier(!VT.sansPorte && !VT.sansMaison, "une porte du village y mène, et la carte de la maison existe");
        verifier(!VT.murs, "ils marchent sans traverser les murs ni l'eau"); verifier(!VT.dehors, "la nuit, tout le monde est rentré"); verifier(!VT.dedans, "le jour, ils sortent"); verifier(!VT.mouilles, "sous la pluie : un parapluie, ou à l'abri");
        int tout = 1; for (int k = 0; k < VA_N; k++) if (k != VA_COURSES && k != VA_MAISON) tout &= VT.act[k] > 0; verifier(tout, "chaque activité est faite par quelqu'un");
        vvtAller("bourg-trefle", -1, -1, 12, "beau", "2026-12-13"); verifier(jourSemaine() == 0 && VV.marche && VV.netal == 3 && !C.pnj[VV.etal[0].pnj].cache && C.bloque[VV.etal[0].z][VV.etal[0].x] == 1, "dimanche : trois étals sur la place"); ATVV.phase = 2; break; }
    case 2: if (AT.t < .5f) break; VV_BUDGET("le marché tient le budget"); VV_CAP("112a-marche") {
        Habitant *h = &C.pnj[VV.etal[0].pnj]; histoireParler(h); verifier(M.nlignes == 1 && M.apresLignes == vvMarcheOuvrir, "le vendeur dit un mot"); M.nlignes = 0; M.apresLignes = NULL; vvMarcheOuvrir();
        const char *o = vvJ("marche") ? jstr(cJSON_GetArrayItem(cJSON_GetObjectItem(vvJ("marche"), "stands"), 0), "id", "") : ""; (void)o; int prix = atoi(strrchr(strtok(strdup(VV.etal[0].objets), ","), ':') + 1);
        verifier(MN.page == PG_BOUTIQUE && h->nvend >= 4 && BTQ.prix[0] == prix * (100 - (int)jnum(vvJ("marche"), "remise", 0)) / 100, "il vend moins cher que le prix affiché"); ATVV.phase = 3; AT.t = 0; } break;
    case 3: if (AT.t < .4f) break; VV_CAP("112b-marche-achats") MN.page = PG_AUCUNE; heureForcee = 20; vvtTemps(2); verifier(!VV.marche && C.pnj[VV.etal[0].pnj].cache && C.bloque[VV.etal[0].z][VV.etal[0].x] != 1, "le soir, le marché est rangé");
        vvtAller("bourg-trefle", -1, -1, 17, "beau", "2026-12-16"); verifier(VV.feteOuv && VV.hote >= 0 && !C.pnj[VV.hote].cache, "mercredi : le goûter des voisins"); ATVV.phase = 4; break;
    case 4: if (AT.t < 1) break; VV_BUDGET("la fête tient le budget"); VV_CAP("112c-fete") { Habitant *h = &C.pnj[VV.hote]; char id[40]; lireDon(jstr(VV.fete, "cadeau", ""), id, sizeof id); int a = sacCompte(id); histoireParler(h); int b = sacCompte(id); M.nlignes = 0; M.apresLignes = NULL; histoireParler(h); M.nlignes = 0; M.apresLignes = NULL;
        verifier(b == a + 1 && sacCompte(id) == b, "l'hôte offre un cadeau, une seule fois par fête"); int n = 0; for (int i = 0; i < C.npnj; i++) n += VHB[i].r && VHB[i].act == VA_FETE; verifier(n >= 2, "les habitants y vont danser"); }
        vvtAller("village-sakura", -1, -1, 13, "pluie", "2026-12-15"); ATVV.phase = 5; break;
    case 5: if (AT.t < .6f) break; VV_BUDGET("la pluie tient le budget"); VV_CAP("112d-pluie") { int p = 0, a = 0; for (int i = 0; i < C.npnj; i++) if (VHB[i].r && !C.pnj[i].cache) { p += VHB[i].parapluie; a += VHB[i].act == VA_ABRI; } verifier(p + a > 0, "un parapluie, un abri"); }
        vvtAller("bourg-trefle", -1, -1, 23.5f, "beau", "2026-12-14"); { int i = vvtDe("bourg-trefle:4"); verifier(i < 0 || C.pnj[i].cache, "la nuit, Bourg-Trèfle dort"); float x = -1, z = -1; verifier(i >= 0 && vvOuEst(C.pnj[i].nom, "bourg-trefle", &x, &z) == 2 && vvEstPassage((int)x, (int)z), "une quête qui le demande : la flèche montre sa porte"); } M.x = VV.cx - 2; M.z = VV.cz; ATVV.phase = 6; break;
    case 6: if (AT.t < .5f) break; VV_CAP("112e-nuit") { char c[56] = "", o[56] = ""; for (int r = 0; r < VV.nr; r++) if (!strncmp(VV.r[r].chez, "chez-bourg-trefle-", 18) && strstr(VV.r[r].chez, "lili")) { snprintf(c, sizeof c, "%s", VV.r[r].chez); snprintf(o, sizeof o, "%s", VV.r[r].cle); }
        vvtAller(c, 2.6f, 3.2f, 23.5f, "beau", "2026-12-14"); int i = vvtDe(o); char k[80] = ""; if (i >= 0) cleObjet(&C.pnj[i], "x", k, sizeof k); verifier(i >= 0 && !C.pnj[i].cache && VHB[i].act == VA_DORMIR, "chez Lili, la nuit : elle dort dans son lit"); verifier(i >= 0 && strstr(k, o) != NULL, "ses drapeaux restent ceux du village");
        float x = -1, z = -1; verifier(i >= 0 && q3Lui(&C.pnj[i], "bourg-trefle", C.pnj[i].nom) && vvOuEst(C.pnj[i].nom, "bourg-trefle", &x, &z) == 1 && q3Chemin("bourg-trefle"), "chez Lili : ses quêtes sont là, et la flèche sait ressortir"); }
        verifier(cmMontree("chez-bourg-trefle-lili") >= 0 && cmMontree("chez-bourg-trefle-lili") == cmMontree("bourg-trefle"), "la carte du monde montre son village"); ATVV.phase = 7; break;
    case 7: if (AT.t < .6f) break; VV_CAP("112f-chez-lili") { int i = -1; for (int k = 0; k < C.npnj; k++) if (VHB[k].r) i = k; histoireParler(&C.pnj[i]); verifier(VHB[i].act != VA_DORMIR && M.nlignes > 0, "on la réveille : elle se lève et répond"); M.nlignes = 0; M.apresLignes = NULL; vvtTemps(25); verifier(VHB[i].act == VA_DORMIR || VHB[i].etat == VE_VA, "puis elle retourne au lit");
        char c[56]; snprintf(c, sizeof c, "%s", C.id); for (int r = 0; r < VV.nr; r++) VV.r[r].quitte = -999; vvtAller(c, 2.6f, 3.2f, 14, "beau", "2026-12-14"); vvtTemps(3); for (int k = 0; k < C.npnj; k++) if (VHB[k].r) i = k; verifier(C.pnj[i].cache, "le jour, sa maison est vide"); }
        { int la = 1, ng = 0; cJSON *g; cJSON_ArrayForEach(g, trGares()) { if (cJSON_IsFalse(cJSON_GetObjectItem(g, "actif"))) continue; char c[56]; snprintf(c, sizeof c, "%s", jstr(g, "carte", ""));      /* steve, 2026-12-24 : « le pnj de gare est pas là » */
            for (int k = 0; k < 2; k++) { vvtAller(c, -1, -1, k ? 21 : 11, "beau", "2026-12-14"); vvtTemps(1); int vu = 0; for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, "gare") && !C.pnj[i].cache) vu = 1; if (!vu) { la = 0; SDL_Log("[test] %s : pas de chef de gare à %d h", c, k ? 21 : 11); } }
            ng++; }
          verifier(la && ng >= 12, "chaque chef de gare est sur son quai, jour et soir, même sans marché"); }
        P = garde; VV.force = 0; heureForcee = -1; meteoForcee[0] = 0; if (date[0]) setenv("ANIMONE_DATE", date, 1); CAMERA.voulu = 5; ATVV.phase = 0; ATVV.n = 0; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); verifier(!VV.actif, "sans la vie du village, tout est comme avant"); suivante(); break;
    }
    #undef VV_CAP
    #undef VV_BUDGET
}
