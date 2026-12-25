/* autotest_transports.h — étape 110 du scénario : à dos d'Animone (selles, galop), la barque, le petit train (transports.h). Inclus par autotest.h. */
#pragma once
/* pousser le stick vers (dx, dz), quel que soit le sens de la caméra */
static void trStick(float dx, float dz) {
    float rx = cosf(M.camAngle), rz = -sinf(M.camAngle), fx = -sinf(M.camAngle), fz = -cosf(M.camAngle), det = rx * -fz + fx * rz, l = sqrtf(dx * dx + dz * dz); if (l < 1e-4f) return; dx /= l; dz /= l;
    IN.mx = (dx * -fz + fx * dz) / det; IN.my = (rx * dz - rz * dx) / det;
}
static void autotestTransports(void) {
    static Partie garde; static int budgetA, budgetT; static float v0; 
    #define TRT_SUITE(...) do { __VA_ARGS__; ATH.phase++; AT.t = 0; return; } while (0)
    #define TRT_BUDGET() do { if (STATS_IMAGE.appels > budgetA) budgetA = STATS_IMAGE.appels; if (STATS_IMAGE.triangles > budgetT) { budgetT = STATS_IMAGE.triangles; if (budgetT > 140000) SDL_Log("[test] transports : phase %d (%s), %d triangles (reflet %d, promeneurs %d, sauvages %d, zoom %.1f, angle %.1f, en %.1f, %.1f)", ATH.phase, C.id, budgetT, MIROIR.tri, C.nprom, SVG.force, CAMERA.voulu, M.camAngle, M.x, M.z); } } while (0)
    if (ATH.phase > 1 && AT.t > .3f) TRT_BUDGET();      /* (pas l'image où la caméra vient de sauter : les touffes et les reflets se règlent sur l'image d'avant) */
    switch (ATH.phase) {
    case 0: {
        garde = P; heureForcee = 11; snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; M.monture = M.surf = 0; PHYS_EAU = 0; MN.page = PG_AUCUNE; ETAT = E_MONDE; M.nlignes = 0; TR.moi = 0; budgetA = budgetT = 0; V.calin = 0; CP.force = 0;
        int n = 0, tout = 1; for (int i = 0; i < NESP; i++) { n += monturePeut(i); if (ESP[i].monture && !monturePeut(i)) { tout = 0; SDL_Log("[test] ne porte plus : %s", ESP[i].id); } }
        verifier(tout && n > 45 && n < 160, "ceux qui portaient portent encore, et les évolués des bonnes familles aussi"); SDL_Log("[test] %d Animones peuvent porter le héros", n);
        int ok = 1; for (int i = 0; i < TRD.nselle; i++) if (!decorJSON(TRD.selle[i].modele)) ok = 0; verifier(ok && TRD.nselle >= 6, "chaque selle a son modèle");
        ok = 1; int ng = 0; cJSON *g; cJSON_ArrayForEach(g, trGares()) { const char *id = jstr(g, "carte", ""); C.id[0] = 0; if (!carteCharger(id)) { ok = 0; continue; } snprintf(C.id, sizeof C.id, "%s", id); M.x = M.z = 5; transportsArrivee(); ng++;
            int libre = TR.gare >= 0 && !C.bloque[0][(int)TR.xb] && !C.bloque[1][(int)TR.xb], larg = 0; for (int x = TR.qx + 3; x < TR.qx + 7; x++) for (int y = 1, l = 1; y < 7 && l; y++) { l = C.bloque[y][x] == 0; if (y == 6 && l) larg = 1; if (!l && y > 2 && (!C.bloque[y - 1][x + 1] || !C.bloque[y - 1][x - 1])) larg = 1; }
            if (!libre || !larg) { ok = 0; SDL_Log("[test] gare fermée : %s (x %d)", id, TR.qx); } }
        verifier(ok && ng >= 12, "chaque gare a son quai, libre et relié au village");
        P.n = 1; P.equipe[0].pv = P.equipe[0].pvmax; P.equipe[P.n++] = nouveauMon(espIdx("pyrenard"), 30); P.equipe[P.n++] = nouveauMon(espIdx("sylvaroi"), 30); P.argent = 5000; P.monture[0] = P.selle[0] = 0; P.barque.carte[0] = 0; P.barque.dedans = 0; memset(P.equipe[1].tenu, 0, sizeof P.equipe[1].tenu);
        C.id[0] = 0; mondeEntrer("grand-lac", 8.5f, 6.5f); M.angle = PI / 2; M.camAngle = -PI / 2 + .9f; CAMERA.voulu = 5; montureOuvrir(); verifier(MN.page == PG_TRANSPORT && transportsLignes() == 2 + TRD.nselle, "la page des montures : deux Animones et les selles"); MN.sel = 2 + 3;
        TRT_SUITE(); }
    case 1: if (AT.t < .5f) return; capture("111a-montures"); TRT_SUITE();
    case 2: if (AT.t < .1f) return; IN.a = 1; TRT_SUITE();
    case 3: if (AT.t < .1f) return; verifier(P.selle[0] && !strcmp(P.selle, TRD.selle[3].id) && P.argent == 5000 - TRD.selle[3].prix && selleAMoi(&TRD.selle[3]), "acheter une selle, et la mettre"); MN.sel = 1; IN.a = 1; TRT_SUITE();
    case 4: if (AT.t < .1f) return; verifier(M.monture && M.montureQui == 2 && !MN.page && !strcmp(P.monture, "sylvaroi"), "monter sur celui qu'on a choisi"); AT.x0 = M.x; AT.z0 = M.z; M.infoT = 0; TRT_SUITE();
    case 5: trStick(1, 0); if (AT.t < .4f) return; v0 = M.vitesse; IN.courir = 1; TRT_SUITE();
    case 6: trStick(1, 0); IN.courir = 1; M.camAngle = angleVers(M.camAngle, M.angle + PI - .9f, .1f); { static int vu; if (AT.t < .2f) vu = 0; else if (AT.t > .3f && !vu) { vu = 1; capture("111b-galop"); } } if (AT.t < .5f) return; verifier(M.vitesse > v0 * 1.2f && GAL.elan < 1 && GAL.course, "au galop : plus vite, et l'élan baisse"); GAL.elan = .01f; TRT_SUITE();
    case 7: trStick(1, 0); IN.courir = 1; if (AT.t < .3f) return; verifier(GAL.souffle && M.vitesse < v0 * 1.05f && M.vitesse > 3, "essoufflé, il repasse au trot"); IN.y = 1; TRT_SUITE();
    case 8: if (AT.t < .1f) return; verifier(!M.monture, "descendre (Y)");
        mondeEntrer("grand-lac", 25.6f, 13.5f); verifier(BQ.n == 1 && !barqueDans(), "la barque attend au bout du ponton du Grand Lac"); M.angle = PI / 2; M.camAngle = PI - .8f; CAMERA.voulu = 6; M.banniere = M.infoT = 0; TRT_SUITE();
    case 9: if (AT.t < .5f) return; capture("111c-embarcadere"); TRT_SUITE();
    case 10: if (AT.t < .1f) return; IN.a = 1; TRT_SUITE();
    case 11: if (AT.t < .9f) return; verifier(barqueDans() && M.surf && !suiveurVisible(), "A : monter dans la barque, son Animone avec"); AT.x0 = M.x; AT.z0 = M.z; M.infoT = 0; TRT_SUITE();
    case 12: trStick(.7f, .7f); if (AT.t < 1.8f) return; capture("111d-barque"); verifier(sqrtf((M.x - AT.x0) * (M.x - AT.x0) + (M.z - AT.z0) * (M.z - AT.z0)) > 1.6f && eauIci(M.x, M.z), "on rame"); M.camAngle += .8f; TRT_SUITE();
    case 13: if (AT.t < 1.2f) return; { float x = M.x, z = M.z; P.x = M.x; P.z = M.z; sauvegarder(); C.id[0] = 0; charger(); mondeEntrer(P.carte, P.x, P.z); verifier(barqueDans() && fabsf(M.x - x) + fabsf(M.z - z) < .2f, "la partie reprise au milieu du lac : toujours dans la barque"); } heureForcee = 20.5f;
        IN.a = 1; TRT_SUITE();
    case 14: if (AT.t < .7f) return; verifier(pecheActive(), "pêcher depuis la barque"); capture("111e-peche-barque"); TRT_SUITE();
    case 15: if (AT.t < .2f) return; memset(&PE, 0, sizeof PE); JOUEUR.geste = 0; M.nlignes = 0; heureForcee = 11; { Barque *b = &BQ.b[BQ.dans - 1]; b->x = 25.5f; b->z = 20.3f; b->a = 0; b->v = 0; } TRT_SUITE();
    case 16: if (AT.t < .2f) return; IN.a = 1; TRT_SUITE();
    case 17: if (AT.t < .9f) return; verifier(!barqueDans() && !M.surf && !C.bloque[(int)M.z][(int)M.x], "A près de l'île : on descend, et la barque reste là"); verifier(fabsf(BQ.b[0].z - 20.3f) < .4f && !P.barque.dedans && P.barque.carte[0], "sa place est retenue"); M.camAngle = 2.6f; TRT_SUITE();
    case 18: if (AT.t < .4f) return; capture("111f-ile"); TRT_SUITE();
    case 19: if (AT.t < .1f) return; { Barque *b = &BQ.b[0]; M.x = b->cx + .5f; M.z = b->cz + 1.3f; M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; } IN.a = 1; TRT_SUITE();
    case 20: if (AT.t < .1f) return; verifier(BQ.b[0].z == BQ.b[0].z0 && BQ.b[0].x == BQ.b[0].x0, "la cloche rappelle la barque"); P.ndrap = 0; drapChange(); poserDrap("visite:grand-lac"); poserDrap("visite:village-des-neiges");
        mondeEntrer("bourg-trefle", 15.5f, 6.5f); for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, "gare")) { M.x = C.pnj[i].x; M.z = C.pnj[i].z + 1; M.y = hauteurSol(M.x, M.z); M.caseX = (int)M.x; M.caseZ = (int)M.z; } M.angle = PI; M.camAngle = .35f; CAMERA.voulu = 5; M.banniere = M.infoT = 0; TRT_SUITE();
    case 21: if (AT.t < .4f) return; capture("111g-gare"); TRT_SUITE();
    case 22: if (AT.t < .1f) return; IN.a = 1; TRT_SUITE();
    case 23: if (AT.t < .5f) return; { int o = 0; for (int i = 0; i < TPG.n; i++) o += gareOuverte(gareDe(TPG.l[i])); verifier(MN.page == PG_TRANSPORT && TPG.mode == TP_GARE && TPG.n == 6 && o == 2, "le chef de gare : six destinations, dont deux déjà visitées"); } capture("111h-destinations"); TRT_SUITE();
    case 24: if (AT.t < .1f) return; TR_RELIRE = 1; MN.sel = 1; IN.a = 1; TRT_SUITE();
    case 25: if (AT.t < .1f) return; verifier(!TR.moi && MN.page == PG_TRANSPORT, "pas de train vers un village où l'on n'est jamais allé"); for (int i = 0; i < TPG.n; i++) if (!strcmp(jstr(gareDe(TPG.l[i]), "carte", ""), "village-des-neiges")) MN.sel = i; IN.a = 1; TRT_SUITE();
    case 26: if (TR.moi != TM_SAUTE && AT.t < 9) return; verifier(TR.etat == TE_QUAI, "le train entre en gare et s'arrête devant nous"); capture("111i-quai"); TRT_SUITE();
    case 27: if (TR.moi != TM_DEPART || TR.tm < 1.4f) { if (AT.t < 5) return; } verifier(TR.moi == TM_DEPART, "on s'installe dans le wagon"); capture("111j-depart"); TRT_SUITE();
    case 28: if (TR.moi != TM_TRAJET && AT.t < 5) return; verifier(TR.moi == TM_TRAJET && TR.paysage && !strcmp(P.carte, "village-des-neiges"), "le paysage défile ; la partie est déjà rangée à l'arrivée"); TRT_SUITE();
    case 29: if (AT.t < 3) return; capture("111k-trajet"); IN.a = 1; TRT_SUITE();
    case 30: if (AT.t < 3.2f) return; capture("111l-trajet-etang"); TRT_SUITE();
    case 31: if (AT.t < 2.4f) return; capture("111m-trajet-hameau"); IN.b = 1; TRT_SUITE();
    case 32: if (TR.moi != TM_ARRIVEE && AT.t < 4) return; verifier(TR.moi == TM_ARRIVEE && !strcmp(C.id, "village-des-neiges"), "B : on passe la fin du trajet"); TRT_SUITE();
    case 33: { static int vu; if (AT.t < 1) vu = 0; else if (AT.t > 2.6f && !vu) { vu = 1; capture("111n-arrivee"); } } if (TR.moi && AT.t < 9) return; verifier(!TR.moi && !transportsOccupe() && !C.bloque[(int)M.z][(int)M.x] && fabsf(M.x - TR.xb) < .1f, "arrivé : on descend sur le quai"); verifier(TR.fondu <= .01f, "plus de noir à l'écran après le voyage"); TR_RELIRE = 0; M.camAngle = .3f; CAMERA.voulu = 7; TRT_SUITE();
    case 34: trStick(0, 1); if (AT.t < .7f) return; verifier(M.z > 1.3f, "du quai au village, à pied"); capture("111o-village"); TRT_SUITE();
    case 35: if (AT.t < .1f) return; { char *t = sauvegardeTexte(); snprintf(P.monture, sizeof P.monture, "?"); P.selle[0] = 0; chargerTexte(t); free(t); verifier(!strcmp(P.monture, "sylvaroi") && !strcmp(P.selle, TRD.selle[3].id), "la sauvegarde garde la monture et la selle"); }
        C.id[0] = 0; mondeEntrer("lac-miroir", 4.5f, 17.5f); { int o = 0; for (int i = 0; i < C.npass; i++) o |= !strcmp(C.pass[i].carte, "grand-lac"); verifier(o && BQ.n == 1, "le Lac Miroir : sa barque, et le sentier du Grand Lac"); } M.camAngle = .5f; M.banniere = 0; CAMERA.voulu = 9; TRT_SUITE();
    case 36: if (AT.t < .5f) return; capture("111p-lac-miroir"); TRT_SUITE();
    case 37: if (AT.t < .1f) return; C.id[0] = 0; mondeEntrer("port-rouille", 18.5f, 1.5f); TR.t = 0; M.camAngle = .3f; M.banniere = 0; CAMERA.voulu = 8; TRT_SUITE();
    case 38: if (TR.etat != TE_QUAI && AT.t < 9) return; capture("111q-port-rouille"); verifier(TR.etat == TE_QUAI && !TR.moi, "le train passe tout seul, de temps en temps"); TRT_SUITE();
    case 39: if (AT.t < .1f) return; SDL_Log("[test] transports : au plus %d appels, %d triangles", budgetA, budgetT); verifier(budgetA <= 300 && budgetT <= 150000, "budget d'une image avec les transports"); 
        P = garde; sauvegarder(); heureForcee = -1; meteoForcee[0] = 0; OPT.rencontres = 1; CAMERA.voulu = CAM_CRANS[CAMERA.cran]; C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 11.8f); suivante(); return;
    }
    #undef TRT_SUITE
    #undef TRT_BUDGET
}
