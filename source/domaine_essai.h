/* domaine_essai.h — l'étape 113 du scénario (autotest.h) : réaménager son domaine (domaine.h ; steve, 2026-12-23 : « dans le domaine on doit pouvoir
   tout réaménager », « le sol aussi, changer l'herbe par un chemin ») : déplacer la maison et l'enclos, ranger la mare, repeindre, tout garder dans la
   sauvegarde, et reprendre une partie d'avant (une ferme et un jardin au village). ANIMONE3D_ETAPE=113 tools/test_pc.sh base : elle seule. */
#pragma once

static int doPieceDe(const char *id) { for (int i = 0; i < DM.n; i++) if (!strcmp(DM.p[i].id, id)) return i; return -1; }
static void doVue(float x, float z, float cam, float dist) { M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)x; M.caseZ = (int)z; M.angle = PI; M.camAngle = cam; M.suiv = v3(x + .8f, M.y, z + .5f); CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = dist; M.infoT = M.banniere = 0; }
/* prendre la pièce, viser une case, poser : comme avec A */
static void doDeplacer(const char *id, int x, int z) { int i = doPieceDe(id); if (i < 0) return; DEC.mode = 2; DEC.x = DM.p[i].x; DEC.z = DM.p[i].y; IN.a = 1; decorMaj(); IN.a = 0; DEC.x = x; DEC.z = z; IN.a = 1; decorMaj(); IN.a = 0; }
#define DO_CAPTURE(n, nom) if (ATH.phase == n && AT.t > .6f && vue != n) { vue = n; capture(nom); return; }      /* l'image est prise à la fin de celle-ci : la suite attend la prochaine */
static void domaineEssai(void) {
    static Partie garde; static int vue; int i;
    if (ATH.phase == 0) {
        garde = P; vue = 0; heureForcee = 14; snprintf(meteoForcee, sizeof meteoForcee, "beau"); P.terrain = 0; P.ndehors = P.njardin = P.nlaboure = P.nres = P.npanier = 0; memset(&P.ferme, 0, sizeof P.ferme); memset(&P.dom, 0, sizeof P.dom);
        P.reserve[0] = nouveauMon(espIdx("bulloutre"), 8); P.reserve[1] = nouveauMon(espIdx("bulloutre"), 8); P.reserve[0].ranch = P.reserve[1].ranch = 2; P.nres = 2;
        snprintf(P.ferme.bete[0].sorte, 24, "poule"); snprintf(P.ferme.bete[0].nom, 24, "Cocotte"); P.ferme.nbete = 1; VQ.visite = VQ.visiteF = 0;
        C.id[0] = 0; mondeEntrer(FERME, 13.5f, 2.5f); doVue(13.5f, 8.5f, .1f, 13); ATH.phase = 1; AT.t = 0; return; }
    DO_CAPTURE(1, "113g-domaine")
    if (ATH.phase == 1 && AT.t > .6f) { SDL_Log("[test] domaine : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "le domaine tient le budget");
        verifier(VQ.nen == 2 && DM.n > 40 && C.nfac == 1, "sans terrain au village aussi : mon domaine, ses deux enclos");
        { Habitant *h = NULL; for (int k = 0; k < C.npnj; k++) if (C.pnj[k].sorte == HB_PANNEAU) h = &C.pnj[k]; if (h) { atDevant(h); histoireParler(h); } verifier(h && V.choix && V.nchoix == 4 && !strcmp(V.choixL[2], "Réaménager"), "le panneau du domaine propose de réaménager"); V.choix = 0; M.nlignes = 0; panneauChoix(2); }
        verifier(DEC.on && DEC.dehors && !DEC.mode, "on arrange son domaine"); IN.y = 1; decorMaj(); IN.y = 0; verifier(DEC.mode == 1, "Y : les sols");
        /* un chemin pavé de l'entrée à l'enclos des Animones, au pinceau de 2 */
        for (int k = 0; k < DOM_NSOLS; k++) if (DOM_SOLS[k].c == 'P') DO.sol = k; IN.geste = 1; decorMaj(); IN.geste = 0; verifier(DO.taille == 2, "ZL : un pinceau plus gros");
        for (int x = 28; x < 36; x += 2) { DEC.x = x; DEC.z = 17; domaineAgir(); } for (int z = 19; z < 23; z += 2) { DEC.x = 32; DEC.z = z; domaineAgir(); }
        doVue(31.5f, 19.5f, .1f, 7); DEC.x = 32; DEC.z = 19; ATH.phase = 2; AT.t = 0; return; }
    if (ATH.phase == 2 && AT.t > .3f && DO.sale > 0) { capture("113h-peindre"); return; }
    if (ATH.phase == 2 && AT.t > 1.4f && vue != 2) { vue = 2; capture("113i-chemin-pave"); return; }
    if (ATH.phase == 2 && AT.t > 1.4f) { verifier(DO.sale <= 0 && DEC.on && DEC.mode == 1 && C.sol[17][29] == 'P' && C.sol[20][32] == 'P' && C.sol[17][20] == '.', "l'herbe devient un chemin pavé, là où l'on a peint");
        DO.taille = 1; DEC.x = 5; DEC.z = 15; domaineAgir(); verifier(C.sol[15][5] == '~' && strstr(DEC.msg, "reste"), "on ne peint pas l'eau de la mare");
        /* déplacer : la maison, avec sa porte, sa boîte et sa façade ; l'enclos avec ses barrières ; un carré du potager garde sa plante */
        P.njardin = 1; memset(&P.jardin[0], 0, sizeof P.jardin[0]); snprintf(P.jardin[0].ou, 48, FERME ":1"); snprintf(P.jardin[0].plante, 24, "baie"); P.jardin[0].etape = 1; P.jardin[0].arrose = 1; P.jardin[0].t = (double)time(NULL);
        doDeplacer("maison", 30, 19); { Passage *p = NULL; for (int k = 0; k < C.npass; k++) if (!strcmp(C.pass[k].carte, "ma-maison")) p = &C.pass[k];
            verifier(p && p->x == 31 && p->y == 22 && C.fac[0].x == 31 && C.fac[0].y == 20 && DEC.on, "la maison, sa façade et sa porte, à leur nouvelle place"); }
        doDeplacer("enclos-animones", 14, 14); verifier(strstr(DEC.msg, "Pas la place") && DO.pris >= 0, "pas sur l'enclos des animaux"); IN.b = 1; decorMaj(); IN.b = 0; verifier(!DEC.on && DO.pris < 0, "B : on arrête sans rien casser"); decorOuvrir();
        doDeplacer("mare", 0, 0); DO.pris = -1; i = doPieceDe("mare"); if (i >= 0) { DEC.x = DM.p[i].x + 1; DEC.z = DM.p[i].y + 1; IN.geste = 1; decorMaj(); IN.geste = 0; }
        i = doPieceDe("mare"); verifier(i >= 0 && DM.p[i].range && C.sol[15][4] == '.', "ZL : la mare est rangée, l'herbe revient");
        doDeplacer("potager-1", 3, 14); verifier(C.parc[0].id == 1 && C.parc[0].x == 3 && C.parc[0].y == 14 && jardinDe(&C.parc[0]) == 0, "un carré du potager bouge avec ce qui y pousse");
        doDeplacer("maison", 0, 0); DO.pris = -1; i = doPieceDe("enclos-animones"); doDeplacer("enclos-animones", 27, 7); { Enclos *e = enclosDe(1); int dedans = 1; for (int k = 0; k < VQ.nen; k++) dedans &= e && VQ.en[k].z >= e->y0 && VQ.en[k].z <= e->y1 + 1; verifier(e && e->y0 == 8 && VQ.nen == 2 && dedans, "l'enclos bouge avec ses Animones"); }
        i = -1; for (int k = 0; k < DM.n; k++) if (DM.p[k].id[0] == 'h' && !strcmp(DM.p[k].nom, "Établi")) i = k; if (i >= 0) { char id[20]; snprintf(id, sizeof id, "%s", DM.p[i].id); doDeplacer(id, 28, 18); }
        i = -1; for (int k = 0; k < C.npnj; k++) if (C.pnj[k].sorte == HB_ATELIER) i = k; verifier(i >= 0 && (int)C.pnj[i].x == 28 && (int)C.pnj[i].z == 18, "un atelier aussi");
        domaineSuivant(1); verifier(DO.pris >= 0 || strstr(DEC.msg, "déplacer"), "X passe d'un élément à l'autre"); DO.pris = -1; DEC.x = 27; DEC.z = 15; CAMERA.voulu = 9; ATH.phase = 3; AT.t = 0; return; }
    DO_CAPTURE(3, "113j-deplacer")
    if (ATH.phase == 3 && AT.t > .6f) { SDL_Log("[test] domaine vu de haut : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "de haut aussi, il tient le budget"); decorFermer();
        /* tout est gardé, et le NAS le montre aux voisins de la même façon (domaineLire) */
        { char *t = sauvegardeTexte(); struct DomP d = P.dom; int ok = chargerTexte(t); free(t); verifier(ok && !memcmp(&d.sol, &P.dom.sol, sizeof d.sol) && d.n == P.dom.n && !strcmp(d.p[0].id, P.dom.p[0].id), "l'arrangement est gardé dans la sauvegarde"); }
        C.id[0] = 0; mondeEntrer(FERME, 13.5f, 2.5f); verifier(C.fac[0].x == 31 && C.sol[17][29] == 'P', "et on retrouve son domaine comme on l'a laissé"); doVue(29.5f, 16.5f, -.5f, 9); ATH.phase = 4; AT.t = 0; return; }
    DO_CAPTURE(4, "113k-domaine-arrange")
    if (ATH.phase == 4 && AT.t > .6f) {
        /* une partie d'avant : 12 parcelles à la ferme, 8 au village (terrain 2 : ses numéros commencent à 33), des plantes des deux côtés */
        cJSON *j; char *t; int fo = sacCompte("meuble-fontaine"); { Partie av = P; P.terrain = 2; P.champs = 8; P.ferme.champs = 12; memset(&P.dom, 0, sizeof P.dom); snprintf(P.carte, sizeof P.carte, QUARTIER); P.x = 70; P.z = 40; P.njardin = 2; P.nlaboure = 1; memset(&P.dehors[0], 0, sizeof P.dehors[0]); snprintf(P.dehors[0].id, sizeof P.dehors[0].id, "meuble-fontaine"); snprintf(P.dehors[0].carte, sizeof P.dehors[0].carte, QUARTIER); P.dehors[0].x = 9; P.dehors[0].z = 14; P.ndehors = 1; P.jardin[1] = P.jardin[0];
            snprintf(P.jardin[0].ou, 48, FERME ":3"); snprintf(P.jardin[1].ou, 48, QUARTIER ":37"); snprintf(P.laboure[0], 48, QUARTIER ":33"); t = sauvegardeTexte(); P = av; }
        j = cJSON_Parse(t); free(t); cJSON_DeleteItemFromObject(j, "domaine"); if (!cJSON_GetObjectItem(j, "champs")) cJSON_AddNumberToObject(j, "champs", 8); domPoserNb(j, "x", 70); domPoserNb(j, "z", 40); cJSON_ReplaceItemInObject(j, "carte", cJSON_CreateString(QUARTIER)); t = cJSON_PrintUnformatted(j); cJSON_Delete(j);
        verifier(chargerTexte(t) && fermeChamps() == 20 && P.njardin == 2 && !strcmp(P.jardin[0].ou, FERME ":3") && !strcmp(P.jardin[1].ou, FERME ":17") && !strcmp(P.laboure[0], FERME ":13"), "une partie d'avant : 12 + 8 parcelles, et toutes les plantes au même endroit"); free(t);
        verifier(!P.ndehors && sacCompte("meuble-fontaine") == fo + 1, "ses décorations du terrain reviennent dans le sac"); verifier(P.x == 24.5f && P.z == 5.5f && P.terrain == 2 && P.nres == 2, "elle reprend à l'entrée du village, avec son terrain et son enclos");
        { char *u = sauvegardeTexte(); chargerTexte(u); free(u); } verifier(fermeChamps() == 20 && P.njardin == 2 && !strcmp(P.jardin[1].ou, FERME ":17"), "la conversion ne se fait qu'une fois");
        VQ.essai = 1; C.id[0] = 0; mondeEntrer(QUARTIER, 24.5f, 13.8f); doVue(24.5f, 14.5f, .1f, 13); ATH.phase = 5; AT.t = 0; return; }
    DO_CAPTURE(5, "113l-rue")
    if (ATH.phase == 5 && AT.t > .6f) { SDL_Log("[test] la rue : %d appels, %d triangles", STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "la rue du village tient le budget");
        VQ.essai = 0; VQ.nen = 0; VQ.sortieX = -1; P = garde; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; CAMERA.voulu = CAM_CRANS[1]; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
}
#undef DO_CAPTURE
