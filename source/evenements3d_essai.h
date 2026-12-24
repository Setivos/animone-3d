/* evenements3d_essai.h — l'essai des événements en ligne (evenements3d.h) : étape 108 du scénario (captures 110a à 110p) et la fin du
   parcours au doigt. Inclus par autotest.h. */
#pragma once

static const struct { const char *id, *date, *saison, *cle; } EVE[5] = {{"noel", "2026-12-23", "noel", "noel:2026"}, {"paques", "2027-03-27", "paques", "paques:2027"},
    {"halloween", "2026-10-31", "halloween", "halloween:2026"}, {"nouvel-an", "2027-01-01", "nouvel-an", "nouvel-an:2026"}, {"coeurs", "2027-02-14", "hiver", "coeurs:2027"}};
static void evtEssaiDate(const char *d) { setenv("ANIMONE_DATE", d, 1); }
static void evtEssaiAller(const char *carte, float x, float z, float cam, float dist) {
    C.id[0] = 0; mondeEntrer(carte, x, z); M.angle = 0; M.camAngle = cam; CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = dist; M.nlignes = 0; M.ligne = 0; MN.page = PG_AUCUNE; M.monture = M.surf = 0; PHYS_EAU = 0; AT.t = 0;
}
/* se mettre à un pas de la trouvaille i, sur une case libre */
static void evtEssaiPres(int i) {
    static const int D[8][2] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
    for (int k = 0; k < 8; k++) { int x = EV.p[i].x + D[k][0], z = EV.p[i].z + D[k][1]; if (C.bloque[z][x]) continue;
        M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.angle = atan2f((float)-D[k][0], (float)-D[k][1]); M.suiv = v3(M.x + D[k][0] * .8f, M.y, M.z + D[k][1] * .8f); M.caseX = x; M.caseZ = z; M.camAngle = 0; return; }
}
/* pour la photo : une trouvaille que rien ne cache de la caméra, le héros à côté d'elle */
static void evtEssaiPhoto(void) {
    for (int f = 5; f > 0; f -= 2) for (int i = 0; i < EV.np; i++) for (int s = -1; s <= 1; s += 2) {
        int x = EV.p[i].x, z = EV.p[i].z, libre = 1; for (int dz = 0; dz < f; dz++) for (int dx = -1; dx <= 1; dx++) if (z + dz < C.H && x + dx >= 0 && x + dx < C.L && (dz || dx == s) && C.bloque[z + dz][x + dx]) libre = 0;
        if (!libre) continue;
        evtEssaiPres(i); M.x = x + s + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.angle = atan2f((float)-s, 0); M.suiv = v3(M.x + s * .9f, M.y, M.z); M.caseX = x + s; M.caseZ = z; CAMERA.voulu = 3.6f; return; }
    evtEssaiPres(0);
}
static int evtEssai(void) {
    static Partie garde; static int k, vu; static char date0[16]; char b[80]; M.infoT = 0; if (ATH.phase < 6) { M.nlignes = 0; M.banniere = 0; feteBandeauT = 0; nrecus = 0; }
    /* la capture montre l'image d'avant : on ne change rien pendant qu'elle se fait */
    #define EVE_IMAGE(n) if (!vu) { vu = 1; snprintf(b, sizeof b, "110%s", n); capture(b); break; } vu = 0
    switch (ATH.phase) {
    case 0: {
        garde = P; snprintf(date0, sizeof date0, "%s", getenv("ANIMONE_DATE") ? getenv("ANIMONE_DATE") : ""); heureForcee = 11; snprintf(meteoForcee, sizeof meteoForcee, "beau"); OPT.rencontres = 0; ETAT = E_MONDE;
        evtChoisir(); verifier(!evtOn(), "les événements dorment pendant les autres essais"); EV.force = 1; int ok = 1;
        for (int i = 0; i < 5; i++) { evtEssaiDate(EVE[i].date); evtChoisir(); if (!evtOn() || strcmp(EV.cle, EVE[i].cle)) { ok = 0; SDL_Log("[test] %s : %s", EVE[i].date, EV.cle); } }
        verifier(ok, "cinq événements, chacun à ses dates (la pluie d'étoiles du 1er janvier est celle de 2026)");
        evtEssaiDate("2027-06-15"); evtChoisir(); verifier(!evtOn(), "pas d'événement en juin"); evtEssaiDate("2027-04-10"); evtChoisir(); verifier(!evtOn(), "Pâques est passé"); k = 0; ATH.phase = 1; }
        /* fallthrough */
    case 1: {                                                   /* l'hôte et son étal, avec le décor de la fête */
        evtEssaiDate(EVE[k].date); snprintf(SD.force, sizeof SD.force, "%s", EVE[k].saison); memset(&P.evt, 0, sizeof P.evt); evtEssaiAller("bourg-trefle", 17.6f, 23.6f, 0, 4.5f); M.angle = PI;
        Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].id == EVT_ID) h = &C.pnj[i];
        cJSON *q; int manque = 0; cJSON_ArrayForEach(q, evtListe("modeles")) manque += !decorJSON(q->valuestring); manque += !decorJSON(evtS("dore", "?")) || !objetDe(evtMonnaie());
        cJSON_ArrayForEach(q, evtListe("paliers")) manque += jstr(q, "tenue", "")[0] ? evtTenue(q) < 0 : !objetDe(jstr(q, "objet", "")); cJSON_ArrayForEach(q, evtListe("echoppe")) manque += jstr(q, "tenue", "")[0] ? evtTenue(q) < 0 : !objetDe(jstr(q, "objet", ""));
        snprintf(b, sizeof b, "%s : l'hôte, son étal, ses modèles et ses lots", evtS("nom", "?")); verifier(h && EV.etal && !manque && h->pm.c.n, b); ATH.phase = 2; } break;
    case 2: if (AT.t > .5f) { if (!vu) { vu = 1; snprintf(b, sizeof b, "110%c-hote-%s", 'a' + k, EVE[k].id); capture(b); break; } vu = 0; evtEssaiAller("bourg-trefle", 32.5f, 11.5f, 0, 5); ATH.phase = 3; } break;
    case 3: {
        int ok = EV.np >= 4, dedans = 1; for (int i = 0; i < EV.np; i++) dedans &= !C.bloque[EV.p[i].z][EV.p[i].x]; SDL_Log("[test] %s : %d trouvailles", C.id, EV.np);
        snprintf(b, sizeof b, "%s : des trouvailles cachées, sur des cases libres", evtS("nom", "?")); verifier(ok && dedans, b); evtEssaiPhoto(); AT.t = 0; ATH.phase = 4; } break;
    case 4: if (AT.t > .7f) { if (!vu) { vu = 1; snprintf(b, sizeof b, "110%c-cherche-%s", 'f' + k, EVE[k].id); capture(b); break; } vu = 0; SDL_Log("[test] %s : %d appels, %d triangles (reflet %d)", EVE[k].id, STATS_IMAGE.appels, STATS_IMAGE.triangles, MIROIR.tri); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "budget d'une image pendant l'événement");
        if (++k < 5) { ATH.phase = 1; break; } k = 0; ATH.phase = 5; } break;
    case 5: {                                                   /* ramasser */
        evtEssaiDate(EVE[1].date); snprintf(SD.force, sizeof SD.force, "paques"); memset(&P.evt, 0, sizeof P.evt); evtEssaiAller("bourg-trefle", 32.5f, 11.5f, 0, 5); int x0 = EV.p[0].x, z0 = EV.p[0].z, n = EV.np, av = sacCompte("oeuf-peint");
        evtEssaiPres(0); EV.p[0].or = 0; verifier(evtDevant() == 0, "l'œuf est à portée de main"); vieInteragir(); verifier(EV.p[0].prise && P.evt.n == 1 && sacCompte("oeuf-peint") == av + 1, "A : ramassé, un œuf peint dans le sac");
        EV.p[1].or = 1; evtEssaiPres(1); vieInteragir(); verifier(P.evt.n == 6, "un œuf doré en vaut cinq");
        evtEssaiAller("bourg-trefle", 23.5f, 23.5f, 0, 5); int pris = 0; for (int i = 0; i < EV.np; i++) pris += EV.p[i].prise; verifier(EV.np == n && EV.p[0].x == x0 && EV.p[0].z == z0 && pris == 2, "en revenant, d'où que l'on arrive : les mêmes cachettes, moins ce qu'on a pris");
        unsigned v = EV.p[2].h; evtEssaiDate("2027-03-28"); evtChoisir(); evtPlacerCarte(); verifier(!P.evt.npris && EV.p[2].h != v && P.evt.n == 6, "le lendemain, de nouveaux œufs partout"); evtEssaiDate(EVE[1].date); evtChoisir(); evtPlacerCarte();
        Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].nom, "Lili")) h = &C.pnj[i];
        if (h) { int n0 = P.evt.n; histoireParler(h); verifier(P.evt.n == n0 + 1 && M.nlignes == 2 && strstr(M.lignes[0], "Pâques"), "« Joyeuses Pâques ! » : Lili donne un œuf"); histoireParler(h); verifier(P.evt.n == n0 + 1, "une fois par jour"); }
        AT.t = 0; ATH.phase = 6; } break;
    case 6: if (AT.t > .2f) { M.nlignes = 0; cJSON *j = cJSON_CreateObject(); evtSauver(j); int n = P.evt.n, q = P.evt.npris; memset(&P.evt, 0, sizeof P.evt); evtChargerPartie(j); cJSON_Delete(j); verifier(P.evt.n == n && P.evt.npris == q && q > 0 && !strcmp(P.evt.cle, EV.cle), "la chasse est dans la sauvegarde");
        Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].id == EVT_ID) h = &C.pnj[i]; if (h) histoireParler(h); verifier(h && M.nlignes >= 1 && M.apresLignes == evtPageOuvrir, "Madame Lapinou accueille");
        M.nlignes = 0; M.apresLignes = NULL; P.evt.n = 52; P.evt.part = 3; evtPageOuvrir(); MN.sel = 1; MN.msgT = 0; AT.t = 0; ATH.phase = 7; } break;
    case 7: if (AT.t > .3f) { EVE_IMAGE("k-ma-chasse"); verifier(MN.page == PG_EVENEMENT && evtAPrendre() == 4, "la page : quatre récompenses à prendre"); int av = sacCompte("meuble-lampe-oeuf"); evtPalierPrendre(1); evtPalierPrendre(1); verifier(sacCompte("meuble-lampe-oeuf") == av + 1, "la récompense, une seule fois");
        evtPalierPrendre(3); verifier(apTenueTrouver("oreilles-lapin") >= 0 && apLibre(apTenueTrouver("oreilles-lapin")), "les oreilles de lapin sont dans la garde-robe"); evtPalierPrendre(5); verifier(!(P.evt.pal >> 5 & 1), "pas avant de l'avoir gagnée"); MN.msgT = 0; MN.sel = 3; AT.t = 0; ATH.phase = 8; } break;
    case 8: if (AT.t > .3f) { EVE_IMAGE("l-tenue"); EV.onglet = EO_VILLAGE; MN.sel = 0; AT.t = 0; ATH.phase = 9; } break;
    case 9: if (AT.t > .3f) { EVE_IMAGE("m-village-seul"); EV.onglet = EO_ECHOPPE; MN.sel = 1; sacAjouter("oeuf-peint", 60); AT.t = 0; ATH.phase = 10; } break;
    case 10: if (AT.t > .3f) { EVE_IMAGE("n-echoppe"); int av = sacCompte("oeuf-peint"); evtEchanger(1); verifier(sacCompte("oeuf-peint") == av - 35 && sacCompte("meuble-panier-geant") == 1, "l'échoppe : le grand panier contre 35 œufs"); evtEchanger(2); verifier(sacCompte("oeuf-peint") == av - 35, "les oreilles de lapin, on les a déjà");
        MN.page = PG_AUCUNE; menuOuvrir(); int l[24], n = menuListe(l), y = 0; for (int i = 0; i < n; i++) y |= l[i] == MN_EVENEMENT; verifier(y, "le menu a sa case Événement"); MN.sel = menuIdx(MN_EVENEMENT); AT.t = 0; ATH.phase = 11; } break;
    case 11: if (AT.t > .3f) { EVE_IMAGE("o-menu"); MN.page = PG_AUCUNE; P.meubles[0].id[0] = 0; ATH.phase = 12; } break;
    default:
        P = garde; EV.force = 0; SD.force[0] = 0; evtEssaiDate(date0); evtChoisir(); verifier(!evtOn(), "la fête est finie"); heureForcee = -1; meteoForcee[0] = 0; mondeEntrer("bourg-trefle", 22.5f, 17.5f); return 1;
    }
    #undef EVE_IMAGE
    return 0;
}
