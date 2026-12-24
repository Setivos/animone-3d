/* jeux3d_essai.h — l'étape 104 du scénario (autotest.h) : un petit robot joue une partie courte de chaque jeu de la Place des Jeux, puis achète à l'échoppe.
   ANIMONE3D_JEUX=<course|peche|cuisine|cache|danse|vues|echoppe> : cela seulement ; ANIMONE3D_JEUX_NIVEAU=0|1|2 ; ANIMONE3D_JEUX_ENTIER=1 : la partie entière. */
#pragma once
static struct { int phase, jeu, pris, tickets, i, max, maxA; float t, avant; } JT;
static void jtCourse(void) {
    Coureur *c = &CR.c[0]; float vise = 0, adr = 1; JXT.in.mx = 0;
    for (int k = 0; k < CR.nob; k++) { float e = fmodf(CR.ob[k].s - fmodf(c->s, CR.L) + CR.L, CR.L); if (e > 7) continue; int so = CR.ob[k].sorte; if (so >= OB_TAPIS) { vise = CR.ob[k].d; continue; }
        if (fabsf(CR.ob[k].d - c->d) < OB_R[so] + .2f && e < c->v * .3f && e > .3f && so != OB_FLAQUE) JXT.in.a = 1; }
    JXT.in.mx = clampf((vise * adr - c->d) * 1.5f, -1, 1); JXT.in.y = c->elan > 0;
}
static void jtPeche(void) {
    if (PQ.etat == PQ_VISE && PQ.t > .3f) { int m = 0; float md = 1e9f; for (int i = 0; i < PQ.n; i++) { float d = hypotf(PQ.o[i].x - PQ.px, PQ.o[i].z - PQ.pz); if (d < md) { md = d; m = i; } } PQ.vx = PQ.o[m].x + sinf(PQ.o[m].angle) * .6f; PQ.vz = PQ.o[m].z + cosf(PQ.o[m].angle) * .6f; JXT.in.a = 1; }
    if (PQ.etat == PQ_MORD && PQ.t > .25f) JXT.in.a = 1;
    if (PQ.etat == PQ_ATTEND && PQ.t > 9) JXT.in.a = 1;
    static int lache; if (PQ.tension > .75f) lache = 1; if (PQ.tension < .35f) lache = 0; JXT.in.tenu = PQ.etat == PQ_TIRE && !lache;
}
static void jtCuisine(void) {
    static float pause; pause -= .025f; if (pause > 0 || CUI.faire >= 0) return; int m = -1; for (int k = 0; k < CUI.ncl; k++) if (CUI.cl[k].etat == CL_ATTEND && (m < 0 || CUI.cl[k].patience < CUI.cl[m].patience)) m = k; if (m < 0) return;
    for (int k = 0; k < CUI.ncl; k++) if (CUI.cl[k].etat == CL_ATTEND && cuPareil(&CUI.a, &CUI.rec[CUI.cl[k].rec].a)) { JXT.in.y = 1; pause = .5f; return; }
    Assiette *r = &CUI.rec[CUI.cl[m].rec].a; int c[CU_ING] = {0}, but = -1; if (CUI.enCuisson) { if (CUI.cuit <= 0) but = CUI.ning; }
    else { for (int i = 0; i < r->n; i++) c[r->ing[i]]++; for (int i = 0; i < CUI.a.n; i++) c[CUI.a.ing[i]]--; for (int i = 0; i < CUI.ning; i++) { if (c[i] > 0) but = i; if (c[i] < 0) { JXT.in.dir = 4; return; } } if (but < 0) but = CUI.ning; }
    if (but >= 0) { CUI.but = CUI.faire = but; pause = .35f; }
}
static void jtCache(void) { static float n; if ((n += 1 / 20.f) < 1.4f) return; n = 0; for (int i = 0; i < KC.n; i++) if (!KC.c[i].trouve) { M.x = KC.c[i].dehors.x; M.z = KC.c[i].dehors.z; M.y = KC.c[i].dehors.y; JXT.in.a = 1; return; } }
static void jtDanse(void) { for (int i = 0; i < DA.nb; i++) if (DA.n[i].etat == DN_VIENT && fabsf(DA.t - DA.n[i].t) < .06f && (i % 9 || JT.jeu < 0)) { JXT.in.dir = DA.n[i].dir; return; } }
static void jtMesure(const char *quoi) { if (STATS_IMAGE.triangles > JT.max) JT.max = STATS_IMAGE.triangles; if (STATS_IMAGE.appels > JT.maxA) JT.maxA = STATS_IMAGE.appels; (void)quoi; }
static void jtAller(const char *carte, float x, float z, float angle, float cam, float dist) { C.id[0] = 0; mondeEntrer(carte, x, z); M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)x; M.caseZ = (int)z; M.angle = angle; M.camAngle = cam; CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = dist; M.nlignes = 0; }
/* au doigt (autotestTactile) : le panneau, le saut, la pause, les flèches, un ingrédient, l'échoppe ; 1 : fini */
static void jtDoigt(int type, float x, float y) { SDL_Event e; memset(&e, 0, sizeof e); e.type = type; e.tfinger.fingerId = 9; mjToile(); e.tfinger.x = vx(x) / ECR_L; e.tfinger.y = vy(y) / ECR_H; entreesEvenement(&e); }
static void jtTap(float x, float y) { mjToile(); IN.tap = 1; IN.tx = vx(x); IN.ty = vy(y); }
static int jeux3dTactile(void) {
    int p = JT.phase; float t = AT.t; M.banniere = M.infoT = 0;
    #define JTS do { JT.phase++; JT.i = 0; AT.t = 0; } while (0)
    #define JTC(nom) if (t > .12f && !JT.i) { JT.i = 1; capture(nom); break; }      /* l'image d'abord, l'essai à l'image suivante */
    switch (p) {
    case 0: jtAller("place-des-jeux", 24.5f, 27.5f, PI, 0, 6); jxOuvrir(JC_COURSE); JTS; break;
    case 1: if (t > .4f) { capture("104w-tactile-jeux-panneau"); jtTap(640, 330); JTS; } break;                    /* le niveau, à droite */
    case 2: if (t > .2f) { verifier(JX.niv == 1, "au doigt : toucher la ligne change le niveau"); jtTap(450, 597); JTS; } break;
    case 3: if (t > .1f) { verifier(JX.etat == JX_DEPART, "au doigt : « Jouer » lance la course"); JX.compte = .1f; JTS; } break;
    case 4: if (JX.etat == JX_JEU && t > 1) { jtDoigt(SDL_FINGERDOWN, JX_AX, JX_AY); JTS; } break;
    case 5: if (t > .08f) { verifier(CR.c[0].y > 0 || CR.c[0].vy > 0, "au doigt : le bouton « Saut » saute"); capture("104w-tactile-course"); jtDoigt(SDL_FINGERUP, JX_AX, JX_AY); JTS; } break;
    case 6: if (t > .2f) { jtTap(90, 44); JTS; } break;
    case 7: JTC("104w-tactile-pause") if (t > .2f) { verifier(JX.etat == JX_PAUSE, "au doigt : « Pause »"); jtTap(640, 458); JTS; } break;
    case 8: if (t > .2f) { verifier(JX.etat == JX_RIEN, "au doigt : on arrête la partie depuis la pause"); jxOuvrir(JC_CUISINE); jxLancer(); JX.compte = .1f; JTS; } break;
    case 9: if (JX.etat == JX_JEU && t > .5f) { jtTap(CU_BX(1), 660); JTS; } break;
    case 10: if (t > 1.6f && !JT.i) { JT.i = 1; capture("104w-tactile-cuisine"); break; } if (t > 2) { verifier(CUI.a.n == 1 && CUI.a.ing[0] == 1, "au doigt : toucher un ingrédient le met dans l'assiette"); jxQuitter(); jxOuvrir(JC_DANSE); jxLancer(); JX.compte = .1f; JTS; } break;
    case 11: if (JX.etat == JX_JEU && t > 1) { jtDoigt(SDL_FINGERDOWN, 250, 620); JTS; } break;
    case 12: if (t > .06f) { verifier(DA.flash[2] > 0, "au doigt : une flèche de danse"); capture("104w-tactile-danse"); jtDoigt(SDL_FINGERUP, 250, 620); JTS; } break;
    case 13: if (t > .2f) { jxQuitter(); jxOuvrir(JC_PECHE); jxLancer(); JX.compte = .1f; JTS; } break;
    case 14: if (JX.etat == JX_JEU && t > .8f) { float x, y; if (m4ecran(VP, v3(PQ.cx, -.1f, PQ.cz), &x, &y)) { IN.tap = 1; IN.tx = x; IN.ty = y; } JTS; } break;
    case 15: JTC("104w-tactile-peche") if (t > .2f) { verifier(hypotf(PQ.vx - PQ.cx, PQ.vz - PQ.cz) < .5f, "au doigt : toucher l'eau pour viser"); jxQuitter(); echoppeOuvrir(); JTS; } break;
    case 16: if (t > .3f) { jtTap(300, 126 + 2 * 66 + 30); JTS; } break;
    case 17: JTC("104w-tactile-echoppe") if (t > .3f) { verifier(JX.sel == 2, "au doigt : choisir un lot de l'échoppe"); jtTap(1130, 55); JTS; } break;
    case 18: if (t > .3f) { verifier(JX.etat == JX_RIEN, "au doigt : « Retour » de l'échoppe"); JTS; } break;
    default: memset(&JT, 0, sizeof JT); return 1;
    }
    #undef JTS
    #undef JTC
    return 0;
}
/* 1 : fini */
static int jeux3dEssai(void) {
    static const struct { const char *carte; float x, z, angle, cam, dist; const char *nom; } V[] = {
        {"bourg-trefle", 11.5f, 28.5f, 0, 0, 7, "104a-arche-entree"}, {"place-des-jeux", 23, 29, PI, 0, 12, "104b-place-des-jeux"}, {"place-des-jeux", 23, 16, PI, 0, 9, "104c-scene"},
        {"place-des-jeux", 33, 17.6f, PI, .2f, 8, "104d-cuisine"}, {"place-des-jeux", 18.6f, 18.5f, -PI / 2, -.4f, 9, "104e-mare"}, {"place-des-jeux", 30.5f, 27, PI, .1f, 8, "104f-echoppe"}};
    const char *seul = getenv("ANIMONE3D_JEUX"), *niv = getenv("ANIMONE3D_JEUX_NIVEAU"); int entier = getenv("ANIMONE3D_JEUX_ENTIER") != NULL; char b[80]; int nv = (int)(sizeof V / sizeof *V);
    M.banniere = M.infoT = 0; jtMesure("");
    switch (JT.phase) {
    case 0: snprintf(meteoForcee, sizeof meteoForcee, "beau"); heureForcee = 12; OPT.rencontres = 0; MN.page = PG_AUCUNE; JXT.force = 1; if (!P.n) { Mon m = nouveauMon(espIdx("trefflin"), 12); accueillir(&m); }
        JT.i = seul && strcmp(seul, "vues") ? nv : 0; JT.phase = 1; AT.t = 0; return 0;
    case 1: if (JT.i >= nv) { JT.phase = 3; JT.jeu = 0; jtAller("place-des-jeux", 24.5f, 27.5f, PI, 0, 6); return 0; } jtAller(V[JT.i].carte, V[JT.i].x, V[JT.i].z, V[JT.i].angle, V[JT.i].cam, V[JT.i].dist); JT.phase = 2; JT.max = JT.maxA = 0; AT.t = 0; return 0;
    case 2: if (AT.t < 1) { if (AT.t < .5f) JT.max = JT.maxA = 0; return 0; } SDL_Log("[test] %s : %d appels, %d triangles", V[JT.i].nom, JT.maxA, JT.max); verifier(JT.maxA <= 300 && JT.max <= 150000, "la Place des Jeux tient le budget"); capture(V[JT.i].nom); JT.i++; JT.phase = 1; return 0;
    case 3: { /* on parle à celui qui tient le jeu : le panneau */
        if (JT.jeu >= JC_N) { JT.phase = 8; AT.t = 0; return 0; } if (seul && strcmp(seul, JC_ID[JT.jeu])) { JT.jeu++; return 0; }
        int h = -1; char r[24]; snprintf(r, sizeof r, "fete-%s", JC_ID[JT.jeu]); for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, r)) h = i; snprintf(b, sizeof b, "quelqu'un tient le jeu « %s »", JC_ID[JT.jeu]); verifier(h >= 0, b);
        if (h >= 0) jeux3dParler(&C.pnj[h]); verifier(JX.etat == JX_ACCUEIL && JX.jeu == JT.jeu, "son panneau s'ouvre"); JT.phase = 4; AT.t = 0; return 0; }
    case 4: if (AT.t < .4f) return 0; if (JT.jeu == 0 || JT.jeu == JC_DANSE) { snprintf(b, sizeof b, "104g-panneau-%s", JC_ID[JT.jeu]); capture(b); }
        JX.sel = 3; JX.niv = niv ? atoi(niv) : JT.jeu == JC_CUISINE ? 0 : 1; JX_NIV[JT.jeu] = JX.niv; JT.tickets = sacCompte(jxTicket()); JT.phase = 5; return 0;
    case 5: jxLancer(); if (!entier) { if (JT.jeu == JC_PECHE) JX.reste = 45; if (JT.jeu == JC_CUISINE) JX.reste = 32; if (JT.jeu == JC_DANSE) { while (DA.nb && DA.n[DA.nb - 1].t > 15) DA.nb--; DA.fin = 16; } } JT.phase = 6; JT.pris = 0; JT.t = 0; JT.max = JT.maxA = 0; AT.t = 0; return 0;
    case 6: { static const float T[JC_N][3] = {{1.2f, 6, 12}, {2, 0, 0}, {5, 13, 22}, {1, 5, 9}, {4, 8, 13}};
        for (int pas = 0; pas < 5; pas++) {          /* cinq pas de jeu par image dessinée : le dessin est lent sans carte graphique */
            JT.t += 1 / 60.f; memset(&JXT.in, 0, sizeof JXT.in);
            if (JX.etat == JX_JEU) { switch (JT.jeu) { case JC_COURSE: jtCourse(); break; case JC_PECHE: jtPeche(); break; case JC_CUISINE: jtCuisine(); break; case JC_CACHE: jtCache(); break; case JC_DANSE: jtDanse(); break; }
                if (!entier && JT.jeu == JC_COURSE && CR.tours > 1) CR.tours = 1; }
            int c = 0; if (JX.etat == JX_JEU && JT.jeu == JC_PECHE) c = (JT.pris == 0 && PQ.etat == PQ_VISE) || (JT.pris == 1 && PQ.etat == PQ_MORD && PQ.t > .1f) || (JT.pris == 2 && PQ.etat == PQ_TIRE && PQ.t > .7f) || (JT.pris == 3 && PQ.etat == PQ_PRISE && PQ.t > .6f); else if (JX.etat == JX_JEU && JT.pris < 3) c = JX.t > T[JT.jeu][JT.pris];
            if (c && !AT.attente[0]) { snprintf(b, sizeof b, "104%c-%s-%d", 'h' + JT.jeu, JC_ID[JT.jeu], ++JT.pris); capture(b); }
            if (JX.etat == JX_FIN && JX.t > 1.2f) { snprintf(b, sizeof b, "104%c-%s-fin", 'h' + JT.jeu, JC_ID[JT.jeu]); capture(b); JT.phase = 7; AT.t = 0; return 0; }
            if (JX.etat == JX_RIEN || AT.t > 240) { verifier(0, "la partie va jusqu'au bout"); if (JX.etat) jxQuitter(); JT.jeu++; JT.phase = 3; return 0; }
            if (AT.attente[0] || JT.jeu == JC_CACHE || pas == 4) return 0;
            jeux3dMaj(1 / 40.f); }
        return 0; }
    case 7: if (AT.t < .3f) return 0; SDL_Log("[test] %s (%s) : score %d, médaille %d, %d tickets ; %s ; au plus %d appels, %d triangles", JC_ID[JT.jeu], JX_NIVEAUX[JX.niv], JX.score, JX.medaille, JX.tickets, JX.detail, JT.maxA, JT.max);
        snprintf(b, sizeof b, "%s : une médaille et des tickets", JC_ID[JT.jeu]); verifier(JX.medaille > 0 && sacCompte(jxTicket()) == JT.tickets + JX.tickets && JX.tickets > 0, b); verifier(JT.maxA <= 300 && JT.max <= 150000, "le jeu tient le budget");
        jxQuitter(); verifier(!strcmp(C.id, "place-des-jeux") && !jeux3dActif() && C.npass > 0, "on revient sur la place"); JT.jeu++; JT.phase = 3; return 0;
    case 8: { if (seul && strcmp(seul, "echoppe") && strcmp(seul, "vues")) { JT.phase = 11; return 0; } int h = -1; for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, "fete-echoppe")) h = i; if (h >= 0) jeux3dParler(&C.pnj[h]); int L[64], n = efListe(L, 64); SDL_Log("[test] échoppe : %d lots sur %d", n, cJSON_GetArraySize(efLots())); verifier(JX.etat == JX_ECHOPPE && n == cJSON_GetArraySize(efLots()) && n >= 8, "l'échoppe : tous ses lots existent"); sacAjouter(jxTicket(), 100); JT.phase = 9; JT.i = 0; AT.t = 0; return 0; }
    case 9: { if (AT.t < .6f) return 0; int L[64], n = efListe(L, 64), t = -1; for (int i = 0; i < n; i++) if (efTenue(cJSON_GetArrayItem(efLots(), L[i])) >= 0) { t = i; break; }
        if (!JT.i) { capture("104m-echoppe"); JT.i = 1; AT.t = 0; return 0; } if (JT.i == 1) { JX.sel = t < 0 ? 0 : t; JX.premier = 0; JT.i = 2; AT.t = 0; return 0; } if (JT.i == 2) { capture("104n-echoppe-tenue"); JT.i = 3; AT.t = 0; return 0; }
        cJSON *l = cJSON_GetArrayItem(efLots(), L[0]), *lt = t < 0 ? NULL : cJSON_GetArrayItem(efLots(), L[t]); int av = sacCompte(jxTicket()), o = sacCompte(jstr(l, "objet", "")); efAcheter(l); verifier(sacCompte(jxTicket()) == av - (int)jxN(l, "prix", 0) && sacCompte(jstr(l, "objet", "")) > o, "un meuble échangé contre des tickets");
        if (lt) { efAcheter(lt); verifier(efPris(lt), "une tenue échangée contre des tickets"); } JT.phase = 10; AT.t = 0; return 0; }
    case 10: if (AT.t < .3f) return 0; JX.etat = JX_RIEN; JT.phase = 11; return 0;
    }
    JXT.force = 0; heureForcee = -1; meteoForcee[0] = 0; CAMERA.cran = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 32.5f, 11.5f); memset(&JT, 0, sizeof JT); return 1;
}
