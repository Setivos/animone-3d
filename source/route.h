/* route.h — la Route des Cartes, le scellé du samedi et les cartes de mes Animones (une partie de menus.h, incluse par lui).
   Les réglages : contenu/vivant.json, « route », « cartesPerso » (onglet « Monde vivant » de l'atelier) ; le tournoi scellé :
   onglet « 🏆 Tournoi scellé » de l'atelier (réglages sur le NAS, donnees/tournoi/).

   La Route des Cartes : une aventure du Duel d'Animones en étapes. On part avec un petit deck (10 cartes au hasard),
   on choisit son chemin à chaque étape (combat, combat corsé, feu de camp, marchand, événement), un boss toutes les
   5 étapes. Après une victoire : une carte à choisir parmi 3 et des éclats (la monnaie de la route). Les PV se gardent
   d'un duel à l'autre ; à 0, la route s'arrête. Les reliques donnent un petit avantage pour toute la route.
   La route du jour : la même pour tous les joueurs (même graine), un seul essai par jour, classement sur le NAS.

   Le tournoi scellé : on s'inscrit pendant la semaine (en pièces) ; le jour du tournoi (le samedi par défaut), on ouvre ses
   boosters (on garde les cartes), le deck est fait seulement avec elles, et on joue ses rondes « à la suisse » : à chaque
   ronde, le NAS donne un adversaire qui a autant de victoires (le deck scellé d'un autre joueur, joué par l'ordinateur, ou
   un joueur IA, qui complètent quand on est moins de 10). Le lendemain, les lots arrivent par courrier. Tout est réglé et
   décidé sur le NAS (serveur.py « le tournoi scellé », atelier tournoi.js) : le jeu demande, montre et joue les duels.

   Les cartes de mes Animones (Studio photo) : un Animone de l'équipe devient une carte du Duel (son surnom, un bonus selon
   son niveau et votre amitié). Elles coûtent des pièces et sont limitées à « parSemaine » par semaine. */
#pragma once

enum { RN_COMBAT, RN_ELITE, RN_FEU, RN_MARCHAND, RN_EVENEMENT, RN_BOSS, RN_N };
static const char *RN_NOM[RN_N] = {"Combat", "Combat corsé", "Feu de camp", "Marchand", "Événement", "Boss"};
static const char *RN_AIDE[RN_N] = {"Un duel. Une carte à gagner.", "Plus dur, mais une carte rare et une relique.", "Se reposer, ou alléger son deck.",
                                    "Des cartes et des reliques, contre des éclats.", "Une surprise... bonne ou pas.", "Le gardien de la route !"};
static const unsigned RN_COUL[RN_N] = {0xffd2a8, 0xff9f9f, 0xffe08a, 0xc8f0c8, 0xd8c8ff, 0xff7f7f};
enum { RQ_CRISTAL, RQ_BOUCLIER, RQ_TREFLE, RQ_LOUPE, RQ_BRAISE, RQ_SABLIER, RQ_N };
static const char *RQ_NOM[RQ_N] = {"Cristal d'énergie", "Bouclier ancien", "Trèfle à quatre feuilles", "Loupe", "Cœur de braise", "Sablier"};
static const char *RQ_AIDE[RQ_N] = {"+1 énergie au début de chaque duel.", "+5 PV maximum.", "+50 % d'éclats.", "4 cartes au choix au lieu de 3.",
                                    "+3 PV après chaque victoire.", "Une carte de plus en main au début de chaque duel."};
enum { RE_CHOIX, RE_RECOMP, RE_MARCHE, RE_FIN };
#define RT_DECK 60
static struct {
    int actif, mode;                          /* mode : 1 route libre, 2 route du jour, 3 tournoi scellé */
    unsigned graine; int etape, etapes, pv, pvMax, eclats, victoires, fini, gagne;
    int deck[RT_DECK], ndeck; int rel[RQ_N];
    int choix[3], nchoix, ecran, sel, enCours;
    int offre[4], noffre;                     /* les cartes à choisir après une victoire */
    int marche[3], prix[3], vendu[3], mrel, mrelPrix, mrelVendu;
    char msg[240], classement[600];
    char cle[12]; int res[8], pvr[8];         /* le tournoi : sa date, mes résultats (1 gagné) et mes PV restants, ronde par ronde */
    char advNom[48]; int advDeck[48], nadv, advNiv, advGraine, advRonde;   /* l'adversaire de la ronde (donné par le NAS) */
    char advCombat[20];                       /* en direct : le duel en ligne contre l'autre joueur (vide : contre l'ordi) */
    int attente, seul, directRate; float attT, attPoll; int attReste; char attAvec[120];   /* on attend un adversaire en direct */
} RT;
/* le tournoi scellé, tel que le NAS le décrit (tnEtat) */
enum { TN_OFF, TN_INSCRIPTIONS, TN_JEU, TN_ANNULE, TN_CLOS };
static struct {
    int ok, actif, phase, tarif, min, max, inscrits, ia, rondes, boosters, parVictoire, inscrit, paye, commence, jourJ, joues, victoires, place, participants;
    char cle[12], date[40], jour[16], raison[100], lots[600], dernier[300], classement[700], noms[400];
} TN;
static void tnEnvoyer(int attente); static int tnAdversaire(void); static void tnFin(void);
static unsigned rtRand(unsigned *g) { *g = *g * 1103515245u + 12345u; return (*g >> 8) & 0xffffff; }
static int rtScore(void) { return RT.mode == 3 ? RT.victoires : RT.etape * 100 + RT.victoires * 50 + (RT.pv > 0 ? RT.pv * 5 : 0) + (RT.gagne ? 1000 : 0); }

/* ---------------------------------------------------------------- sauver / reprendre (P.route) */
static void routeSauver(void) {
    if (!RT.actif) { P.route[0] = 0; return; }
    cJSON *o = cJSON_CreateObject();
    cJSON_AddNumberToObject(o, "mode", RT.mode); cJSON_AddNumberToObject(o, "graine", RT.graine); cJSON_AddNumberToObject(o, "etape", RT.etape);
    cJSON_AddNumberToObject(o, "etapes", RT.etapes); cJSON_AddNumberToObject(o, "pv", RT.pv); cJSON_AddNumberToObject(o, "pvMax", RT.pvMax);
    cJSON_AddNumberToObject(o, "eclats", RT.eclats); cJSON_AddNumberToObject(o, "victoires", RT.victoires);
    cJSON *d = cJSON_AddArrayToObject(o, "deck"); for (int i = 0; i < RT.ndeck; i++) cJSON_AddItemToArray(d, cJSON_CreateString(CD[RT.deck[i]].id));
    cJSON *r = cJSON_AddArrayToObject(o, "reliques"); for (int k = 0; k < RQ_N; k++) if (RT.rel[k]) cJSON_AddItemToArray(r, cJSON_CreateNumber(k));
    if (RT.mode == 3) {
        cJSON_AddStringToObject(o, "cle", RT.cle);
        cJSON *a = cJSON_AddArrayToObject(o, "res"), *b = cJSON_AddArrayToObject(o, "pvr");
        for (int i = 0; i < RT.etape && i < 8; i++) { cJSON_AddItemToArray(a, cJSON_CreateNumber(RT.res[i])); cJSON_AddItemToArray(b, cJSON_CreateNumber(RT.pvr[i])); }
        if (RT.advRonde) { cJSON *v = cJSON_AddObjectToObject(o, "adv"); cJSON_AddStringToObject(v, "nom", RT.advNom); cJSON_AddNumberToObject(v, "niveau", RT.advNiv);
            cJSON_AddNumberToObject(v, "graine", RT.advGraine); cJSON_AddNumberToObject(v, "ronde", RT.advRonde);
            cJSON *d = cJSON_AddArrayToObject(v, "deck"); for (int i = 0; i < RT.nadv; i++) cJSON_AddItemToArray(d, cJSON_CreateString(CD[RT.advDeck[i]].id)); }
    }
    char *t = cJSON_PrintUnformatted(o); cJSON_Delete(o);
    if (t && strlen(t) < sizeof P.route) snprintf(P.route, sizeof P.route, "%s", t); free(t);
}
static void routeGenChoix(void);
static int routeReprendre(void) {
    if (!P.route[0]) return 0;
    cJSON *o = cJSON_Parse(P.route); if (!o) return 0;
    duelCharger(); memset(&RT, 0, sizeof RT);
    RT.mode = (int)jnum(o, "mode", 1); RT.graine = (unsigned)jnum(o, "graine", 1); RT.etape = (int)jnum(o, "etape", 0); RT.etapes = (int)jnum(o, "etapes", 15);
    RT.pv = (int)jnum(o, "pv", 20); RT.pvMax = (int)jnum(o, "pvMax", 20); RT.eclats = (int)jnum(o, "eclats", 0); RT.victoires = (int)jnum(o, "victoires", 0);
    cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(o, "deck")) if (cJSON_IsString(it) && RT.ndeck < RT_DECK) { int k = cdIdx(it->valuestring); if (k >= 0) RT.deck[RT.ndeck++] = k; }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(o, "reliques")) if (cJSON_IsNumber(it) && it->valueint >= 0 && it->valueint < RQ_N) RT.rel[it->valueint] = 1;
    if (RT.mode == 3) {
        snprintf(RT.cle, sizeof RT.cle, "%s", jstr(o, "cle", "")); int k = 0;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(o, "res")) if (k < 8) RT.res[k++] = it->valueint ? 1 : 0;
        k = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(o, "pvr")) if (k < 8) RT.pvr[k++] = it->valueint;
        cJSON *v = cJSON_GetObjectItem(o, "adv");
        if (cJSON_IsObject(v)) { snprintf(RT.advNom, sizeof RT.advNom, "%s", jstr(v, "nom", "")); RT.advNiv = (int)jnum(v, "niveau", 3); RT.advGraine = (int)jnum(v, "graine", 7); RT.advRonde = (int)jnum(v, "ronde", 0);
            cJSON_ArrayForEach(it, cJSON_GetObjectItem(v, "deck")) if (cJSON_IsString(it) && RT.nadv < 48) { int c = cdIdx(it->valuestring); if (c >= 0) RT.advDeck[RT.nadv++] = c; } }
    }
    cJSON_Delete(o);
    if (!RT.ndeck) return 0;
    RT.actif = 1; routeGenChoix(); return 1;
}

/* ---------------------------------------------------------------- les cartes */
static int rtCarteHasard(unsigned *g, int rarMax) {
    for (int essai = 0; essai < 400 && ncd; essai++) {
        int k = (int)(rtRand(g) % (unsigned)ncd); const CarteD *d = &CD[k];
        if (!dExtActive(d->ext) || d->rarete > rarMax) continue;
        int r = (int)(rtRand(g) % 100); if (d->rarete == CR_RARE && r < 50 && rarMax > CR_RARE) continue; if (d->rarete == CR_LEGENDAIRE && r < 80) continue;
        return k;
    }
    return ncd ? 0 : -1;
}
static void routeDeckDepart(void) {
    unsigned g = RT.graine * 7 + 3; RT.ndeck = 0; int an = 0, n = VIV.routeDeck > 4 ? VIV.routeDeck : 10;
    for (int essai = 0; essai < 3000 && RT.ndeck < n; essai++) {
        int k = rtCarteHasard(&g, CR_COMMUNE); if (k < 0) break; const CarteD *d = &CD[k];
        if (d->cout > 3) continue;
        int deja = 0; for (int i = 0; i < RT.ndeck; i++) if (RT.deck[i] == k) deja++; if (deja >= 2) continue;
        if (d->sorte == CS_ANIMONE) { if (an >= n * 7 / 10) continue; if (d->evoDe >= 0) continue; an++; }
        else if (an < n / 2 || d->sorte == CS_TERRAIN || d->sorte == CS_METEO) continue;
        RT.deck[RT.ndeck++] = k;
    }
}

/* ---------------------------------------------------------------- le chemin */
static int rtBossIci(void) { int b = VIV.routeBoss > 1 ? VIV.routeBoss : 5; return (RT.etape + 1) % b == 0 || RT.etape + 1 == RT.etapes; }
static void routeGenChoix(void) {
    RT.ecran = RE_CHOIX; RT.sel = 0;
    if (RT.mode == 3) { RT.nchoix = 1; RT.choix[0] = RN_COMBAT; return; }
    if (rtBossIci()) { RT.nchoix = 1; RT.choix[0] = RN_BOSS; return; }
    if (RT.etape == 0) { RT.nchoix = 1; RT.choix[0] = RN_COMBAT; return; }
    unsigned g = RT.graine ^ (unsigned)(RT.etape * 2654435761u);
    RT.nchoix = 2 + (int)(rtRand(&g) % 2);
    for (int i = 0; i < RT.nchoix; i++) {
        int r = (int)(rtRand(&g) % 100), t = r < 38 ? RN_COMBAT : r < 50 ? RN_ELITE : r < 66 ? RN_FEU : r < 80 ? RN_MARCHAND : RN_EVENEMENT;
        for (int q = 0; q < i; q++) if (RT.choix[q] == t) t = (t + 1) % RN_BOSS;
        RT.choix[i] = t;
    }
}
static void routeEtapeSuivante(void) {
    RT.etape++;
    if (RT.etape >= RT.etapes) { RT.fini = 1; RT.gagne = 1; RT.ecran = RE_FIN; }
    else routeGenChoix();
    routeSauver(); sauverTout();
}
static void routeOffre(int rarMin) {
    unsigned g = RT.graine ^ (unsigned)(RT.etape * 40503u + 99);
    RT.noffre = RT.rel[RQ_LOUPE] ? 4 : 3; RT.sel = 0;
    for (int i = 0; i < RT.noffre; i++) {
        int k = -1;
        for (int essai = 0; essai < 60; essai++) { k = rtCarteHasard(&g, rarMin >= CR_RARE ? CR_LEGENDAIRE : CR_RARE); if (k < 0) break;
            if (CD[k].rarete < rarMin && essai < 50) continue; int d = 0; for (int q = 0; q < i; q++) if (RT.offre[q] == k) d = 1; if (!d) break; }
        RT.offre[i] = k;
    }
    RT.ecran = RE_RECOMP;
}
static int rtGainEclats(int n) { if (RT.rel[RQ_TREFLE]) n = n * 3 / 2; RT.eclats += n; return n; }
static int rtReliqueHasard(unsigned *g) {
    int l[RQ_N], n = 0; for (int k = 0; k < RQ_N; k++) if (!RT.rel[k]) l[n++] = k;
    return n ? l[rtRand(g) % (unsigned)n] : -1;
}
static void rtDonnerRelique(int k) { if (k < 0) return; RT.rel[k] = 1; if (k == RQ_BOUCLIER) { RT.pvMax += 5; RT.pv += 5; } }

/* ---------------------------------------------------------------- les duels de la route (duel.h appelle ces trois fonctions) */
static int rtNoeud = RN_COMBAT;
static void routeDuelDecks(void) {                  /* duelNouveau : nos cartes, nos PV, et l'adversaire de l'étape */
    Camp *c = &DU.J[0]; c->ndeck = 0;
    for (int i = 0; i < RT.ndeck && c->ndeck < 48; i++) c->deck[c->ndeck++] = RT.deck[i];
    c->pv = RT.mode == 3 ? DR.pv : RT.pv;
    int boss = rtNoeud == RN_BOSS, elite = rtNoeud == RN_ELITE;
    int niv = RT.mode == 3 ? RT.advNiv : 1 + RT.etape * 4 / (RT.etapes > 1 ? RT.etapes - 1 : 1) + (boss || elite ? 1 : 0); if (niv > 5) niv = 5; if (niv < 1) niv = 1;
    if (RT.mode == 3) {                     /* le tournoi : le deck scellé d'un autre joueur, ou celui d'un joueur IA (même graine pour tous) */
        dGraine = RT.graine * 31 + (unsigned)RT.etape * 977u + 5;
        if (RT.nadv >= 8) { Camp *a = &DU.J[1]; a->ndeck = 0; for (int i = 0; i < RT.nadv && a->ndeck < 48; i++) a->deck[a->ndeck++] = RT.advDeck[i]; }
        else { dGraine = (unsigned)RT.advGraine * 2654435761u + 11; dDeckIA(&DU.J[1], "", niv, RT.advGraine % 997); }
    } else if (RT.mode == 2) { dGraine = RT.graine * 31 + (unsigned)RT.etape * 977u + 5; dDeckIA(&DU.J[1], "", niv, (int)((RT.graine / 7 + (unsigned)RT.etape) % 997)); }
    else dDeckIA(&DU.J[1], "", niv, rand() % 997);
    DU.J[1].pv = RT.mode == 3 ? DR.pv : boss ? 14 + RT.etape : 6 + RT.etape + (elite ? 5 : 0);
}
static void routeDebutDuel(void) {                  /* duelNouveau, après le premier tour donné : les reliques */
    if (RT.rel[RQ_CRISTAL]) DU.J[0].energie++;
    if (RT.rel[RQ_SABLIER]) dPioche(0);
}
static int routeRemelanger(void) {                  /* dPioche : notre deck est vide, on remélange toute la route (pas de défaite) */
    Camp *c = &DU.J[0]; c->ndeck = 0;
    for (int i = 0; i < RT.ndeck && c->ndeck < 48; i++) c->deck[c->ndeck++] = RT.deck[i];
    dMelanger(c); duelBan("Ton deck se remélange !"); return c->ndeck > 0;
}
static void routeApresDuel(void) {                  /* duelTerminer */
    int gagne = DU.gagnant == 0; char b[160];
    RT.enCours = 0;
    if (RT.mode == 3) {
        if (RT.etape < 8) { RT.res[RT.etape] = gagne; RT.pvr[RT.etape] = gagne && DU.J[0].pv > 0 ? DU.J[0].pv : 0; }
        if (gagne) { RT.victoires++; P.argent += TN.parVictoire; }
        if (gagne && TN.parVictoire > 0) snprintf(DU.gainTxt, sizeof DU.gainTxt, "Ronde %d sur %d gagnée : +%d pièces", RT.etape + 1, RT.etapes, TN.parVictoire);
        else snprintf(DU.gainTxt, sizeof DU.gainTxt, gagne ? "Ronde %d sur %d gagnée !" : "Ronde %d sur %d perdue", RT.etape + 1, RT.etapes);
        RT.etape++; RT.advRonde = 0; RT.nadv = 0; RT.advCombat[0] = 0;
        if (RT.etape >= RT.etapes) { RT.fini = 1; RT.gagne = RT.victoires == RT.etapes; RT.ecran = RE_FIN; } else routeGenChoix();
        routeSauver(); tnEnvoyer(0); return;
    }
    RT.pv = DU.J[0].pv > 0 ? DU.J[0].pv : 0;
    if (!gagne || RT.pv <= 0) { RT.pv = 0; RT.fini = 1; RT.ecran = RE_FIN; snprintf(DU.gainTxt, sizeof DU.gainTxt, "La route s'arrête ici..."); routeSauver(); return; }
    RT.victoires++;
    if (RT.rel[RQ_BRAISE]) { RT.pv += 3; if (RT.pv > RT.pvMax) RT.pv = RT.pvMax; }
    int ec = rtGainEclats(rtNoeud == RN_BOSS ? 60 : rtNoeud == RN_ELITE ? 35 : 20);
    unsigned g = RT.graine ^ (unsigned)(RT.etape * 7919u);
    int rq = rtNoeud == RN_BOSS || rtNoeud == RN_ELITE ? rtReliqueHasard(&g) : -1; rtDonnerRelique(rq);
    snprintf(b, sizeof b, "+%d éclats%s%s", ec, rq >= 0 ? " · relique : " : "", rq >= 0 ? RQ_NOM[rq] : "");
    snprintf(DU.gainTxt, sizeof DU.gainTxt, "%s", b);
    routeOffre(rtNoeud == RN_COMBAT ? CR_COMMUNE : CR_RARE);
    if (rtNoeud == RN_BOSS && RT.etape + 1 >= RT.etapes) { RT.etape++; RT.fini = 1; RT.gagne = 1; }
    routeSauver();
}
static void routeDirectRate(void) {               /* duel.h : le duel en direct n'a pas commencé (l'autre ne répond pas) */
    RT.enCours = 0; RT.advCombat[0] = 0; RT.advRonde = 0; RT.directRate = 1; sub = SUB_ROUTE; routeSauver();
}
static void routeLancerDuel(int noeud) {
    rtNoeud = noeud;
    if (RT.mode == 3) {                            /* le tournoi : le NAS donne l'adversaire de la ronde */
        int a = tnAdversaire();
        if (a == 2) { if (!RT.attente) { RT.attente = 1; RT.attT = 0; } RT.attPoll = 0; return; }
        if (!a) return;
        if (RT.advCombat[0]) {                     /* en direct contre l'autre joueur : le duel en ligne (duel.h) */
            char deck[sizeof dMonDeck]; snprintf(deck, sizeof deck, "%s", dMonDeck);
            RT.enCours = 1; DU.route = 1;
            duelLancerNet(RT.advCombat, RT.advNom, 0);
            snprintf(dMonDeck, sizeof dMonDeck, "%s", deck); DU.retour = SUB_ROUTE;
            return; }
    }
    RT.enCours = 1;
    static const char *NOMS[] = {"Voyageur", "Gardienne des ponts", "Collectionneur", "Rôdeuse des sentiers", "Vieux joueur", "Apprentie"};
    char nom[40]; unsigned g = RT.graine + (unsigned)RT.etape * 13u;
    if (RT.mode == 3) snprintf(nom, sizeof nom, "%s", RT.advNom[0] ? RT.advNom : "Adversaire");
    else if (noeud == RN_BOSS) snprintf(nom, sizeof nom, "%s", "Gardien de la route");
    else snprintf(nom, sizeof nom, "%s%s", NOMS[rtRand(&g) % 6], noeud == RN_ELITE ? " (corsé)" : "");
    DU.route = 1; DU.retour = SUB_ROUTE; DU.mode = DM_JEU;
    duelNouveau(nom, "", RT.mode == 3 ? RT.advNiv : 3, noeud == RN_BOSS && RT.mode != 3, 0, "", "", 0);
}

/* ---------------------------------------------------------------- feu de camp, événements, marchand */
static void rtRetirerChoisi(int c) {
    sub = SUB_ROUTE;
    if (c < 0 || LI.val[c] < 0 || LI.val[c] >= RT.ndeck) return;
    int i = LI.val[c]; char b[120]; snprintf(b, sizeof b, "%s quitte ton deck.", CD[RT.deck[i]].nom); toast(b);
    memmove(&RT.deck[i], &RT.deck[i + 1], sizeof(int) * (size_t)(RT.ndeck - i - 1)); RT.ndeck--;
    if (RT.ecran == RE_CHOIX) routeEtapeSuivante(); else routeSauver();
}
static void rtRetirerOuvrir(void) {
    if (RT.ndeck <= 6) { toast("Ton deck est déjà tout petit !"); sub = SUB_ROUTE; return; }
    listeOuvrir("Retirer une carte", "Un deck plus petit pioche plus souvent ses meilleures cartes.", 0, 0, "Retirer", rtRetirerChoisi);
    for (int i = 0; i < RT.ndeck; i++) { const CarteD *d = &CD[RT.deck[i]]; char inf[40]; snprintf(inf, sizeof inf, "%s · coût %d", CS_NOM[d->sorte], d->cout); listeAjout(d->nom, inf, i, NULL, 0); }
    listeMontrer();
}
static void rtFeuChoisi(int c) {
    sub = SUB_ROUTE;
    if (c == 0) { int s = RT.pvMax * 3 / 10; RT.pv += s; if (RT.pv > RT.pvMax) RT.pv = RT.pvMax; char b[80]; snprintf(b, sizeof b, "Bonne nuit... +%d PV.", s); toast(b); routeEtapeSuivante(); }
    else if (c == 1) rtRetirerOuvrir();
}
static int rtEvt = 0;
static void rtEvtChoisi(int c) {
    sub = SUB_ROUTE; unsigned g = RT.graine ^ (unsigned)(RT.etape * 31337u); char b[200] = "";
    if (c == 0) switch (rtEvt) {
        case 0: RT.pv -= 3; if (RT.pv < 1) RT.pv = 1; { int k = rtCarteHasard(&g, CR_LEGENDAIRE); if (k >= 0 && RT.ndeck < RT_DECK) { RT.deck[RT.ndeck++] = k; snprintf(b, sizeof b, "Il te remercie et rejoint ton deck : %s !", CD[k].nom); } } break;
        case 1: if (rtRand(&g) % 2) { RT.pvMax += 3; RT.pv += 3; snprintf(b, sizeof b, "Délicieuse ! +3 PV maximum."); } else { RT.pv -= 4; if (RT.pv < 1) RT.pv = 1; snprintf(b, sizeof b, "Beurk... -4 PV."); } break;
        case 2: if (rtRand(&g) % 3) snprintf(b, sizeof b, "Le coffre contenait %d éclats !", rtGainEclats(30)); else { RT.pv -= 5; if (RT.pv < 1) RT.pv = 1; snprintf(b, sizeof b, "C'était un piège ! -5 PV."); } break;
        case 3: if (RT.pv > 6) { RT.pv -= 6; int k = rtReliqueHasard(&g); rtDonnerRelique(k); snprintf(b, sizeof b, "Marché conclu : %s !", k >= 0 ? RQ_NOM[k] : "rien du tout"); } else snprintf(b, sizeof b, "Tu es trop fatigué pour ça."); break;
    }
    else snprintf(b, sizeof b, "Tu continues ta route.");
    if (b[0]) toast(b);
    routeEtapeSuivante();
}
static void rtEvenement(void) {
    static const char *T[4] = {"Un Animone blessé te regarde. L'aider te coûtera 3 PV...", "Une source qui pétille. En boire ?",
                               "Un coffre abandonné au bord du chemin. L'ouvrir ?", "Une marchande louche propose une relique contre 6 PV."};
    static const char *O[4] = {"L'aider", "Boire", "L'ouvrir", "Accepter"};
    unsigned g = RT.graine ^ (unsigned)(RT.etape * 2246822519u); rtEvt = (int)(rtRand(&g) % 4);
    static const char *ch[2]; ch[0] = O[rtEvt]; ch[1] = "Passer son chemin";
    dlgChoix("Événement", T[rtEvt], ch, 2, rtEvtChoisi);
}
static void rtMarchand(void) {
    unsigned g = RT.graine ^ (unsigned)(RT.etape * 69069u);
    for (int i = 0; i < 3; i++) { RT.marche[i] = rtCarteHasard(&g, CR_LEGENDAIRE); RT.vendu[i] = 0;
        RT.prix[i] = RT.marche[i] >= 0 ? (CD[RT.marche[i]].rarete == CR_LEGENDAIRE ? 90 : CD[RT.marche[i]].rarete == CR_RARE ? 55 : 30) : 0; }
    RT.mrel = rtReliqueHasard(&g); RT.mrelPrix = 80; RT.mrelVendu = 0; RT.ecran = RE_MARCHE; RT.sel = 0;
}
static void routeNoeud(int t) {
    switch (t) {
    case RN_COMBAT: case RN_ELITE: case RN_BOSS: routeLancerDuel(t); break;
    case RN_FEU: { static const char *ch[3] = {"Se reposer (+30 % PV)", "Retirer une carte", "Repartir"};
        dlgChoix("Feu de camp", "Un feu crépite. Le temps d'une pause...", ch, 3, rtFeuChoisi); } break;
    case RN_MARCHAND: rtMarchand(); break;
    case RN_EVENEMENT: rtEvenement(); break;
    }
}

/* ---------------------------------------------------------------- commencer, finir */
static void routeFin(void) {
    if (RT.mode == 3) { tnFin(); return; }
    int sc = rtScore(), pieces = RT.mode == 3 ? 0 : sc / 4; char b[400];
    P.argent += pieces;
    if (RT.mode != 3 && sc > P.routeMeilleur) P.routeMeilleur = sc;
    if (RT.gagne && RT.mode != 3) { duelCharger(); int c = cdHasard(-1, CR_LEGENDAIRE, 1); if (c >= 0) cdAjouter(CD[c].id, 1); }
    if (enLigneNAS()) { char c[200];
        if (RT.mode == 2) snprintf(c, sizeof c, "{\"jeton\":\"%s\",\"jour\":%d,\"score\":%d,\"etape\":%d}", EL.jeton, dateInt(), sc, RT.etape), netPousser("route/score", c); }
    snprintf(b, sizeof b, "%s|Étapes : %d sur %d · score %d (record : %d).|Tu gagnes %d pièces%s.", RT.gagne ? "Bravo, tu as fini la Route des Cartes !" : "Ta route s'arrête ici.",
                  RT.etape, RT.etapes, sc, P.routeMeilleur, pieces, RT.gagne ? " et une carte légendaire" : "");
    RT.actif = 0; P.route[0] = 0; P.st[MI_JOUER]++; compter("route-cartes", 1); sauverTout(); sub = SUB_NONE; sfx_level();
    dlgStart("Route des Cartes", b, NULL);
}
static void routeCommencer(int mode) {
    duelCharger(); memset(&RT, 0, sizeof RT);
    RT.mode = mode; RT.actif = 1;
    RT.graine = mode == 2 ? (unsigned)dateInt() * 2654435761u + 17 : (unsigned)rand() * 2654435761u + (unsigned)time(NULL);
    RT.etapes = VIV.routeEtapes > 2 ? VIV.routeEtapes : 15; RT.pvMax = RT.pv = VIV.routePv > 4 ? VIV.routePv : 20;
    routeDeckDepart();
    if (mode == 2) P.routeJourFait = dateInt();
    routeGenChoix(); routeSauver(); sauverTout(); sub = SUB_ROUTE;
}
static void routeClassement(const char *chemin) {
    RT.classement[0] = 0; if (!enLigneNAS()) return;
    char c[160]; snprintf(c, sizeof c, "{\"jeton\":\"%s\",\"jour\":%d,\"semaine\":%d}", EL.jeton, dateInt(), semaineNo());
    cJSON *r = netCall(chemin, c, 4); if (!r) return;
    size_t l = 0; cJSON *it; int k = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "classement")) if (k < 5) l += (size_t)snprintf(RT.classement + l, sizeof RT.classement - l, "%s%d. %s : %d", k ? "   " : "", k + 1, jstr(it, "nom", "?"), (int)jnum(it, "score", 0)), k++;
    cJSON_Delete(r);
}

/* ---------------------------------------------------------------- l'écran de la route (SUB_ROUTE) */
static void rtNoeudRect(int i, int n, float *x, float *y, float *w, float *h) { *w = 300; *h = 170; float gap = 40; *x = W / 2.f - (n * *w + (n - 1) * gap) / 2 + i * (*w + gap); *y = 250; }
static void rtCarteRect(int i, int n, float *x, float *y, float *w, float *h) { *w = 180; *h = 236; float gap = 30; *x = W / 2.f - (n * *w + (n - 1) * gap) / 2 + i * (*w + gap); *y = 200; }
static void rtAbandon(int c) { if (c == 0) { RT.fini = 1; RT.ecran = RE_FIN; routeSauver(); } }
static void rtDeckVoir(int c) { (void)c; sub = SUB_ROUTE; }
/* on attend un autre joueur du tournoi pour jouer en direct : le NAS est interrogé toutes les 2 secondes */
static void rtAttenteRect(float *x, float *y, float *w, float *h) { *w = 340; *h = 70; *x = W / 2.f - *w / 2; *y = 470; }
static void rtAttenteUpdate(float dt) {
    float x, y, w, h; rtAttenteRect(&x, &y, &w, &h); (void)dt;
    /* le vrai temps (pas le nombre d'images : sur un appareil lent, 2 s d'images peuvent durer bien plus, et le NAS
       ferme un duel en direct si un joueur ne s'y montre pas dans les 25 s) */
    static Uint32 avant = 0; Uint32 now = SDL_GetTicks(); float ecoule = avant ? fminf((now - avant) / 1000.f, 2.0f) : 0; avant = now;
    RT.attT += ecoule; RT.attPoll += ecoule;
    if (DIN.back || DIN.ok || tapIn(x, y, w, h)) { sfx_ok(); RT.seul = 1; RT.attente = 0; routeLancerDuel(rtNoeud); RT.seul = 0; return; }
    if (RT.attPoll >= 2.0f) routeLancerDuel(rtNoeud);
}
static void rtAttenteDraw(void) {
    float x, y, w, h; char b[220];
    fillRect(0, 0, W, DH, RGBA(20, 14, 40, 0.6f)); panel(W / 2.f - 360, 200, 720, 370, 26);
    snprintf(b, sizeof b, "Ronde %d : on cherche un joueur", RT.etape + 1); text(b, W / 2, 250, 28, INK, 1, 0, INK);
    snprintf(b, sizeof b, "%s %s aussi le tournoi en ce moment : vous allez peut-être jouer l'un contre l'autre, pour de vrai !",
             RT.attAvec[0] ? RT.attAvec : "Un autre joueur", strchr(RT.attAvec, ',') ? "jouent" : "joue");
    wrapText(b, W / 2.f - 320, 300, 640, 22, DOUX, 30, -1, 1);
    for (int i = 0; i < 3; i++) fillCircle(W / 2.f - 30 + i * 30, 420, 8 + 4 * sinf(gTime * 5 - i), PINK);
    rtAttenteRect(&x, &y, &w, &h); button("Jouer contre l'ordi", x, y, w, h, !touchMode, GRIS);
}
static void routeUpdate(float dt) {
    if (!RT.actif) { sub = SUB_NONE; return; }
    if (RT.attente) { rtAttenteUpdate(dt); return; }
    float x, y, w, h;
    if (DIN.y || tapIn(W - 250, 20, 210, 56)) {     /* voir le deck (Y à la manette) */
        listeOuvrir("Ton deck de route", "", 0, 0, "OK", rtDeckVoir);
        for (int i = 0; i < RT.ndeck; i++) { const CarteD *d = &CD[RT.deck[i]]; char inf[40]; snprintf(inf, sizeof inf, "%s · coût %d", CS_NOM[d->sorte], d->cout); listeAjout(d->nom, inf, i, NULL, 0); }
        listeMontrer(); return; }
    switch (RT.ecran) {
    case RE_CHOIX:
        if (DIN.left) { RT.sel = (RT.sel + RT.nchoix - 1) % RT.nchoix; sfx_move(); } if (DIN.right) { RT.sel = (RT.sel + 1) % RT.nchoix; sfx_move(); }
        for (int i = 0; i < RT.nchoix; i++) { rtNoeudRect(i, RT.nchoix, &x, &y, &w, &h); if (tapIn(x, y, w, h)) { if (RT.sel == i || touchMode) { RT.sel = i; DIN.ok = 1; } else { RT.sel = i; sfx_move(); } } }
        if (DIN.ok) { sfx_ok(); routeNoeud(RT.choix[RT.sel]); return; }
        if (DIN.back || tapIn(40, DH - 96, 260, 64)) { sfx_back(); sauverTout(); sub = SUB_NONE; toast("La route t'attend : reprends-la depuis Aventures."); }
        if ((DIN.menu && !DIN.y) || tapIn(W - 300, DH - 96, 260, 64)) { static const char *ch[2] = {"Oui, abandonner", "Non"}; dlgChoix("", RT.mode == 3 ? "Abandonner le tournoi ? Les rondes pas jouées comptent perdues." : "Abandonner la route ? Tu gardes les pièces de ton score.", ch, 2, rtAbandon); }
        break;
    case RE_RECOMP: {
        int n = RT.noffre + 1;
        if (DIN.left) { RT.sel = (RT.sel + n - 1) % n; sfx_move(); } if (DIN.right) { RT.sel = (RT.sel + 1) % n; sfx_move(); }
        int pick = DIN.ok ? RT.sel : -1;
        for (int i = 0; i < RT.noffre; i++) { rtCarteRect(i, RT.noffre, &x, &y, &w, &h); if (tapIn(x, y, w, h)) { if (RT.sel == i) pick = i; else { RT.sel = i; sfx_move(); } } }
        if (tapIn(W / 2.f - 130, DH - 110, 260, 64)) pick = RT.noffre;
        if (pick < 0) break;
        if (pick < RT.noffre && RT.offre[pick] >= 0 && RT.ndeck < RT_DECK) { RT.deck[RT.ndeck++] = RT.offre[pick]; sfx_item(); char b[90]; snprintf(b, sizeof b, "%s rejoint ton deck !", CD[RT.offre[pick]].nom); toast(b); }
        else { sfx_ok(); toast("+10 éclats"); rtGainEclats(10); }
        if (RT.fini) { RT.ecran = RE_FIN; routeSauver(); } else routeEtapeSuivante();
    } break;
    case RE_MARCHE: {
        int n = 5;                                  /* 3 cartes, la relique, retirer une carte ; puis « Repartir » en bas */
        if (DIN.left) { RT.sel = (RT.sel + n) % (n + 1); sfx_move(); } if (DIN.right) { RT.sel = (RT.sel + 1) % (n + 1); sfx_move(); }
        int pick = DIN.ok ? RT.sel : -1;
        for (int i = 0; i < 3; i++) { rtCarteRect(i, 4, &x, &y, &w, &h); if (tapIn(x, y, w, h)) pick = i; }
        rtCarteRect(3, 4, &x, &y, &w, &h); if (tapIn(x, y, w, h)) pick = 3;
        if (tapIn(W / 2.f - 420, DH - 110, 260, 64)) pick = 4;
        if (tapIn(W / 2.f + 160, DH - 110, 260, 64) || DIN.back) pick = 5;
        if (pick < 0) break;
        if (pick < 3) { if (RT.vendu[pick] || RT.marche[pick] < 0) break; if (RT.eclats < RT.prix[pick]) { sfx_back(); toast("Pas assez d'éclats."); break; }
            RT.eclats -= RT.prix[pick]; RT.vendu[pick] = 1; if (RT.ndeck < RT_DECK) RT.deck[RT.ndeck++] = RT.marche[pick]; sfx_item(); routeSauver(); }
        else if (pick == 3) { if (RT.mrelVendu || RT.mrel < 0) break; if (RT.eclats < RT.mrelPrix) { sfx_back(); toast("Pas assez d'éclats."); break; }
            RT.eclats -= RT.mrelPrix; RT.mrelVendu = 1; rtDonnerRelique(RT.mrel); sfx_item(); routeSauver(); }
        else if (pick == 4) { if (RT.eclats < 25) { sfx_back(); toast("Il faut 25 éclats."); break; } RT.eclats -= 25; rtRetirerOuvrir(); }
        else { sfx_ok(); routeEtapeSuivante(); }
    } break;
    case RE_FIN:
        if (DIN.ok || DIN.back || DIN.tap) { sfx_ok(); routeFin(); }
        break;
    }
}
static void routeDraw(void) {
    dFond(); char b[200]; float x, y, w, h;
    enTete(RT.mode == 3 ? "Tournoi scellé" : RT.mode == 2 ? "Route du jour" : "Route des Cartes", 46);
    snprintf(b, sizeof b, "Étape %d / %d     PV %d / %d     Éclats %d     Deck %d cartes", RT.etape + (RT.ecran == RE_FIN ? 0 : 1), RT.etapes, RT.pv, RT.pvMax, RT.eclats, RT.ndeck);
    if (RT.mode == 3) snprintf(b, sizeof b, "Ronde %d / %d     Victoires %d     Deck %d cartes", RT.etape + (RT.ecran == RE_FIN ? 0 : 1), RT.etapes, RT.victoires, RT.ndeck);
    text(b, W / 2, 100, 24, HEX(0xffffff), 1, 2, INK);
    /* la frise des étapes */
    float fx0 = W / 2.f - (RT.etapes - 1) * 22.f;
    for (int i = 0; i < RT.etapes; i++) { int b5 = VIV.routeBoss > 1 ? VIV.routeBoss : 5; int boss = RT.mode == 3 ? i == RT.etapes - 1 : (i + 1) % b5 == 0 || i == RT.etapes - 1;
        fillRRect(fx0 + i * 44 - (boss ? 11 : 8), 140 - (boss ? 11 : 8), boss ? 22 : 16, boss ? 22 : 16, 8, i < RT.etape ? MINT : i == RT.etape ? SUN : RGBA(255, 255, 255, 0.4f)); }
    { size_t l = 0; b[0] = 0; for (int k = 0; k < RQ_N; k++) if (RT.rel[k]) l += (size_t)snprintf(b + l, sizeof b - l, "%s%s", l ? ", " : "Reliques : ", RQ_NOM[k]);
      if (b[0]) text(b, W / 2, 180, 18, HEX(0xfff0c0), 1, 1.5f, INK); }
    button(padLab(ACT_Y, "Mon deck"), W - 250, 20, 210, 56, 0, HEX(0xd6ecff));
    switch (RT.ecran) {
    case RE_CHOIX:
        text(RT.nchoix > 1 ? "Choisis ton chemin" : "La suite du chemin", W / 2, 226, 26, HEX(0xffffff), 1, 2, INK);
        for (int i = 0; i < RT.nchoix; i++) { rtNoeudRect(i, RT.nchoix, &x, &y, &w, &h); int f = i == RT.sel && !touchMode; int t = RT.choix[i];
            carteListe(x, y, w, h, 22, f, HEX(RN_COUL[t]));
            if (RT.mode == 3) { char rn[40]; snprintf(rn, sizeof rn, "Ronde %d", RT.etape + 1); text(rn, x + w / 2, y + 50, 30, INK, 1, 0, INK);
                wrapText(RT.advRonde == RT.etape + 1 && RT.advNom[0] ? RT.advNom : "Un adversaire qui a autant de victoires que toi.", x + 20, y + 90, w - 40, 20, DOUX, 25, -1, 1); continue; }
            text(RN_NOM[t], x + w / 2, y + 50, 30, INK, 1, 0, INK); wrapText(RN_AIDE[t], x + 20, y + 90, w - 40, 20, DOUX, 25, -1, 1); }
        button(padLab(ACT_RETOUR, "Pause"), 40, DH - 96, 260, 64, 0, GRIS); button(padLab(ACT_MENU, "Abandonner"), W - 300, DH - 96, 260, 64, 0, HEX(0xffc6c6));
        if (RT.mode == 2 && RT.classement[0]) text(RT.classement, W / 2, DH - 140, 18, HEX(0xffffff), 1, 1.5f, INK);
        break;
    case RE_RECOMP:
        if (DU.gainTxt[0]) text(DU.gainTxt, W / 2, 180, 20, HEX(0xfff0c0), 1, 1.5f, INK);
        for (int i = 0; i < RT.noffre; i++) { rtCarteRect(i, RT.noffre, &x, &y, &w, &h);
            if (i == RT.sel && !touchMode) fillRRect(x - 8, y - 8, w + 16, h + 16, 18, WITHA(FOCUS, 0.6f));
            if (RT.offre[i] >= 0) dessinCarte(RT.offre[i], x, y, w, h, NULL, 0, 1); }
        text("Choisis une carte pour ton deck (ou passe : 10 éclats)", W / 2, 470, 20, HEX(0xffffff), 1, 1.5f, INK);
        button("Passer", W / 2.f - 130, DH - 110, 260, 64, RT.sel == RT.noffre && !touchMode, GRIS);
        break;
    case RE_MARCHE:
        text("Le marchand de la route", W / 2, 186, 24, HEX(0xffffff), 1, 2, INK);
        for (int i = 0; i < 3; i++) { rtCarteRect(i, 4, &x, &y, &w, &h);
            if (i == RT.sel && !touchMode) fillRRect(x - 8, y - 8, w + 16, h + 16, 18, WITHA(FOCUS, 0.6f));
            if (RT.marche[i] >= 0) dessinCarte(RT.marche[i], x, y, w, h, NULL, 0, RT.vendu[i] ? 0.3f : 1);
            snprintf(b, sizeof b, RT.vendu[i] ? "Vendu" : "%d éclats", RT.prix[i]); text(b, x + w / 2, y + h + 22, 22, HEX(0xffffff), 1, 1.5f, INK); }
        rtCarteRect(3, 4, &x, &y, &w, &h);
        if (RT.sel == 3 && !touchMode) fillRRect(x - 8, y - 8, w + 16, h + 16, 18, WITHA(FOCUS, 0.6f));
        carteListe(x, y, w, h, 18, 0, RT.mrelVendu || RT.mrel < 0 ? GRIS : HEX(0xfff0c0));
        if (RT.mrel >= 0) { text("Relique", x + w / 2, y + 30, 20, DOUX, 1, 0, INK); wrapText(RQ_NOM[RT.mrel], x + 12, y + 70, w - 24, 22, INK, 26, -1, 1); wrapText(RQ_AIDE[RT.mrel], x + 12, y + 140, w - 24, 17, DOUX, 21, -1, 1);
            snprintf(b, sizeof b, RT.mrelVendu ? "Vendu" : "%d éclats", RT.mrelPrix); text(b, x + w / 2, y + h + 22, 22, HEX(0xffffff), 1, 1.5f, INK); }
        button("Retirer une carte (25)", W / 2.f - 420, DH - 110, 260, 64, RT.sel == 4 && !touchMode, HEX(0xd8c8ff));
        button("Repartir", W / 2.f + 160, DH - 110, 260, 64, RT.sel == 5 && !touchMode, MINT);
        break;
    case RE_FIN:
        panel(W / 2 - 360, 230, 720, 260, 28);
        text(RT.gagne ? "Route terminée !" : RT.mode == 3 ? "Rondes terminées" : "Fin de la route", W / 2, 290, 38, INK, 1, 0, INK);
        snprintf(b, sizeof b, RT.mode == 3 ? "%d victoire(s) sur %d" : "Score : %d", RT.mode == 3 ? RT.victoires : rtScore(), RT.etapes); text(b, W / 2, 350, 28, DOUX2, 1, 0, INK);
        text(touchMode ? "Touche pour continuer" : "A : continuer", W / 2, 430, 20, DOUX, 1, 0, INK);
        break;
    }
    if (RT.attente) rtAttenteDraw();
}

/* ---------------------------------------------------------------- les menus (Aventures) */
static void routeChoisie(int c) {
    if (c == 0) { if (!routeReprendre()) routeCommencer(1); else sub = SUB_ROUTE; }
    else if (c == 1) { if (P.routeJourFait == dateInt()) { dlgStart("Route du jour", "Tu as déjà fait la route du jour. Reviens demain !", NULL); return; }
        if (P.route[0]) { dlgStart("Route du jour", "Finis d'abord ta route en cours.", NULL); return; }
        routeCommencer(2); routeClassement("route/classement"); }
}
static void routeOuvrir(void) {
    vivantCharger(); duelCharger();
    if (!VIV.routeActif) { dlgStart("", "La Route des Cartes est fermée pour le moment.", NULL); return; }
    if (P.route[0] && routeReprendre()) { if (RT.mode == 3) { sub = SUB_ROUTE; return; } }
    static char l0[60]; snprintf(l0, sizeof l0, "%s", P.route[0] ? "Reprendre ma route" : "Une nouvelle route");
    static const char *ch[3]; ch[0] = l0; ch[1] = "La route du jour"; ch[2] = "Plus tard";
    char b[260]; snprintf(b, sizeof b, "Une aventure de cartes en %d étapes : un petit deck, des chemins à choisir, des cartes à gagner. Ton record : %d.|La route du jour est la même pour tous les joueurs, un essai par jour !", VIV.routeEtapes, P.routeMeilleur);
    dlgChoix("Route des Cartes", b, ch, 3, routeChoisie);
}
/* ---------------------------------------------------------------- le tournoi scellé (tout se décide sur le NAS : /api/tournoi/…) */
/* ce que le NAS dit du tournoi (tnEtat) */
static void tnLire(cJSON *r) {
    memset(&TN, 0, sizeof TN); TN.ok = 1;
    TN.actif = (int)jnum(r, "actif", 0);
    const char *ph = jstr(r, "phase", "off");
    TN.phase = !strcmp(ph, "inscriptions") ? TN_INSCRIPTIONS : !strcmp(ph, "jeu") ? TN_JEU : !strcmp(ph, "annule") ? TN_ANNULE : !strcmp(ph, "clos") ? TN_CLOS : TN_OFF;
    snprintf(TN.cle, sizeof TN.cle, "%s", jstr(r, "cle", "")); snprintf(TN.date, sizeof TN.date, "%s", jstr(r, "date", ""));
    snprintf(TN.jour, sizeof TN.jour, "%s", jstr(r, "jour", "samedi")); snprintf(TN.raison, sizeof TN.raison, "%s", jstr(r, "raison", ""));
    snprintf(TN.lots, sizeof TN.lots, "%s", jstr(r, "lots", "")); snprintf(TN.dernier, sizeof TN.dernier, "%s", jstr(r, "dernier", ""));
    TN.tarif = (int)jnum(r, "tarif", 0); TN.min = (int)jnum(r, "min", 10); TN.max = (int)jnum(r, "max", 32); TN.inscrits = (int)jnum(r, "inscrits", 0);
    TN.ia = (int)jnum(r, "ia", 0); TN.rondes = (int)jnum(r, "rondes", 4); TN.boosters = (int)jnum(r, "boosters", 6); TN.parVictoire = (int)jnum(r, "parVictoire", 0);
    TN.inscrit = (int)jnum(r, "inscrit", 0); TN.paye = (int)jnum(r, "paye", 0); TN.commence = (int)jnum(r, "commence", 0); TN.jourJ = (int)jnum(r, "jourJ", 0);
    TN.joues = (int)jnum(r, "joues", 0); TN.victoires = (int)jnum(r, "victoires", 0); TN.place = (int)jnum(r, "place", 0); TN.participants = (int)jnum(r, "participants", 0);
    if (TN.rondes < 1) TN.rondes = 1; if (TN.rondes > 7) TN.rondes = 7; if (TN.boosters < 1) TN.boosters = 1; if (TN.boosters > 12) TN.boosters = 12;
    size_t l = 0; cJSON *it; int k = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "classement")) if (k < 10 && l < sizeof TN.classement - 80)
        l += (size_t)snprintf(TN.classement + l, sizeof TN.classement - l, "%s%d. %s%s : %d v.%s", k ? "|" : "", k + 1, jnum(it, "moi", 0) ? "► " : "", jstr(it, "nom", "?"), (int)jnum(it, "v", 0), (int)jnum(it, "j", 0) < TN.rondes ? " (en cours)" : ""), k++;
    l = 0; k = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "noms")) if (cJSON_IsString(it) && l < sizeof TN.noms - 40) l += (size_t)snprintf(TN.noms + l, sizeof TN.noms - l, "%s%s", k++ ? ", " : "", it->valuestring);
}
static int tnEtat(void) {
    TN.ok = 0; if (!enLigneNAS()) return 0;
    char c[160]; snprintf(c, sizeof c, "{\"jeton\":\"%s\"}", EL.jeton);
    cJSON *r = netCall("tournoi/etat", c, 5); if (!r) return 0;
    tnLire(r); cJSON_Delete(r); return 1;
}
/* mes résultats (toute la liste, à chaque fois : le NAS garde ce qu'il a déjà) et mon deck ; « suivante » : l'adversaire de la ronde suivante */
static cJSON *tnRonde(int suivante, int attente) {
    if (!enLigneNAS()) { snprintf(netErreur, sizeof netErreur, "Le tournoi se joue relié au NAS."); return NULL; }
    cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "jeton", EL.jeton); cJSON_AddStringToObject(o, "cle", RT.cle);
    if (suivante) cJSON_AddNumberToObject(o, "suivante", 1);
    if (suivante && RT.seul) cJSON_AddNumberToObject(o, "seul", 1);              /* « Jouer contre l'ordi » : on n'attend plus */
    if (suivante && RT.directRate) cJSON_AddNumberToObject(o, "direct_rate", 1);  /* le duel en direct n'a pas commencé */
    cJSON *a = cJSON_AddArrayToObject(o, "res"), *b = cJSON_AddArrayToObject(o, "pv"), *d = cJSON_AddArrayToObject(o, "deck");
    for (int i = 0; i < RT.etape && i < 8; i++) { cJSON_AddItemToArray(a, cJSON_CreateNumber(RT.res[i])); cJSON_AddItemToArray(b, cJSON_CreateNumber(RT.pvr[i])); }
    for (int i = 0; i < RT.ndeck; i++) cJSON_AddItemToArray(d, cJSON_CreateString(CD[RT.deck[i]].id));
    char *t = cJSON_PrintUnformatted(o); cJSON_Delete(o); if (!t) return NULL;
    cJSON *r = NULL;
    if (attente) r = netCall("tournoi/ronde", t, 6); else netPousser("tournoi/ronde", t);
    free(t); return r;
}
static void tnEnvoyer(int attente) { cJSON *r = tnRonde(0, attente); if (r) cJSON_Delete(r); }
/* l'adversaire de la ronde : 1 reçu, 0 erreur, 2 on attend un autre joueur pour jouer en direct (le NAS le dit) */
static int tnAdversaire(void) {
    if (RT.advRonde == RT.etape + 1 && RT.advNom[0] && !RT.advCombat[0]) return 1;      /* déjà reçu (on avait fait une pause) */
    cJSON *r = tnRonde(1, 1); RT.directRate = 0;
    if (!r) { char b[300]; snprintf(b, sizeof b, "Impossible d'avoir ton adversaire : %s|Le tournoi se joue relié au NAS. Réessaie dans un moment !", netErreur);
        RT.attente = 0; dlgStart("Tournoi scellé", b, NULL);
        if (strstr(netErreur, "terminé") || strstr(netErreur, "annulé")) { RT.fini = 1; RT.ecran = RE_FIN; routeSauver(); }
        return 0; }
    if (jnum(r, "attente", 0)) {          /* un autre joueur joue le tournoi en ce moment : on l'attend pour un duel en direct */
        RT.attReste = (int)jnum(r, "reste", 0); RT.attAvec[0] = 0; size_t l = 0; cJSON *it; int k = 0;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "avec")) if (cJSON_IsString(it) && l < sizeof RT.attAvec - 30) l += (size_t)snprintf(RT.attAvec + l, sizeof RT.attAvec - l, "%s%s", k++ ? ", " : "", it->valuestring);
        cJSON_Delete(r); return 2; }
    cJSON *v = cJSON_GetObjectItem(r, "adversaire");
    if (!cJSON_IsObject(v)) { cJSON_Delete(r); RT.attente = 0; RT.fini = 1; RT.ecran = RE_FIN; routeSauver(); return 0; }
    snprintf(RT.advNom, sizeof RT.advNom, "%s", jstr(v, "nom", "Adversaire")); RT.advNiv = (int)jnum(v, "niveau", 3); RT.advGraine = (int)jnum(v, "graine", 7);
    RT.advRonde = RT.etape + 1; RT.nadv = 0; cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(v, "deck")) if (cJSON_IsString(it) && RT.nadv < 48) { int k = cdIdx(it->valuestring); if (k >= 0) RT.advDeck[RT.nadv++] = k; }
    RT.advCombat[0] = 0;
    if (jnum(v, "direct", 0)) {           /* en direct : le duel en ligne, avec le deck que le NAS a donné à l'autre joueur */
        snprintf(RT.advCombat, sizeof RT.advCombat, "%s", jstr(v, "combat", ""));
        snprintf(dMonDeck, sizeof dMonDeck, "%s", jstr(v, "deckMoi", "")); }
    RT.attente = 0; cJSON_Delete(r); routeSauver(); return 1;
}
static void tnFin(void) {
    tnEnvoyer(1); tnEtat();
    char b[1400]; size_t l = 0;
    l += (size_t)snprintf(b + l, sizeof b - l, "Tes rondes sont finies : %d victoire%s sur %d. Les cartes ouvertes restent dans ta collection !", RT.victoires, RT.victoires > 1 ? "s" : "", RT.etapes);
    if (TN.ok && TN.place) l += (size_t)snprintf(b + l, sizeof b - l, "|Pour l'instant, tu es %d%s sur %d. Les autres joueurs ont jusqu'à ce soir pour finir.", TN.place, TN.place == 1 ? "er" : "e", TN.participants);
    l += (size_t)snprintf(b + l, sizeof b - l, "|Le classement final et les lots arrivent demain par courrier.");
    if (TN.ok && TN.classement[0]) l += (size_t)snprintf(b + l, sizeof b - l, "|%s", TN.classement);
    RT.actif = 0; P.route[0] = 0; P.st[MI_JOUER]++; compter("route-cartes", 1); sauverTout(); sub = SUB_NONE; sfx_level();
    dlgStart("Tournoi scellé", b, NULL);
}

/* le jour du tournoi : ouvrir les boosters, faire le deck avec ces cartes seulement */
static void scelleCommencer(void) {
    char c[160]; snprintf(c, sizeof c, "{\"jeton\":\"%s\",\"commencer\":1}", EL.jeton);
    cJSON *r = netCall("tournoi/ronde", c, 6);
    if (!r) { char b[300]; snprintf(b, sizeof b, "%s", netErreur); dlgStart("Tournoi scellé", b, NULL); return; }
    int rondes = (int)jnum(r, "rondes", TN.rondes), nb = (int)jnum(r, "boosters", TN.boosters); unsigned g = (unsigned)jnum(r, "graine", 1);
    cJSON_Delete(r);
    if (rondes < 1) rondes = 1; if (rondes > 7) rondes = 7; if (nb < 1) nb = 1; if (nb > 12) nb = 12;
    duelCharger(); memset(&RT, 0, sizeof RT);
    RT.mode = 3; RT.actif = 1; RT.graine = g * 2654435761u + 77; RT.etapes = rondes; RT.pvMax = RT.pv = DR.pv;
    snprintf(RT.cle, sizeof RT.cle, "%s", TN.cle);
    int ouv[96], no = 0, ext = dDerniereActive();
    for (int b = 0; b < nb; b++) for (int k = 0; k < DR.boosterN && no < 96; k++) {
        int rr = k == DR.boosterN - 1 ? (rand() % 8 ? CR_RARE : CR_LEGENDAIRE) : CR_COMMUNE;
        int cc = cdHasard(ext, rr, 0); if (cc >= 0) { ouv[no++] = cc; cdAjouter(CD[cc].id, 1); } }
    /* le deck : les meilleures, en respectant les règles (copies, nombre d'Animones) */
    int pris[96] = {0}, an = 0;
    for (int tour = 0; tour < DR.deck && RT.ndeck < DR.deck; tour++) {
        int best = -1; float bv = -1;
        for (int i = 0; i < no; i++) { if (pris[i]) continue; const CarteD *d = &CD[ouv[i]];
            int n = 0; for (int q = 0; q < RT.ndeck; q++) if (RT.deck[q] == ouv[i]) n++; if (n >= DR.copies) continue;
            if (d->sorte == CS_ANIMONE && an >= DR.animones) continue;
            float v = cdValeur(ouv[i]) + (d->sorte == CS_ANIMONE && an < DR.animones / 2 ? 1 : 0); if (v > bv) { bv = v; best = i; } }
        if (best < 0) break;
        pris[best] = 1; RT.deck[RT.ndeck++] = ouv[best]; if (CD[ouv[best]].sorte == CS_ANIMONE) an++;
    }
    P.scelleSem = semaineNo(); TN.commence = 1;
    routeGenChoix(); routeSauver(); sauverTout(); sub = SUB_ROUTE;
    tnEnvoyer(0);                         /* mon deck part au NAS : d'autres joueurs l'affronteront */
    char b[300]; snprintf(b, sizeof b, "Tu ouvres %d boosters : %d cartes rejoignent ta collection.|Ton deck du tournoi est fait avec elles. %d rondes t'attendent, chacune contre un adversaire qui a autant de victoires que toi !", nb, no, rondes);
    dlgStart("Tournoi scellé", b, NULL);
}

/* ---------------------------------------------------------------- l'écran du tournoi (Aventures → Tournoi scellé) */
static void tnInscrire(int quitter) {
    if (!quitter && P.argent < TN.tarif) { char b[120]; snprintf(b, sizeof b, "Il te faut %d pièces pour t'inscrire.", TN.tarif); dlgStart("Tournoi scellé", b, NULL); return; }
    char c[200]; snprintf(c, sizeof c, "{\"jeton\":\"%s\",\"argent\":%d%s}", EL.jeton, P.argent, quitter ? ",\"quitter\":1" : "");
    cJSON *r = netCall("tournoi/inscrire", c, 6);
    if (!r) { dlgStart("Tournoi scellé", netErreur, NULL); return; }
    char b[300];
    if (quitter) { int rendu = (int)jnum(r, "rendu", 0); P.argent += rendu; snprintf(b, sizeof b, "Tu es désinscrit. On te rend tes %d pièces.", rendu); }
    else { int paye = (int)jnum(r, "paye", TN.tarif); P.argent -= paye; if (P.argent < 0) P.argent = 0;
        snprintf(b, sizeof b, "Tu es inscrit au tournoi scellé du %s ! (-%d pièces)|Reviens ce jour-là : tu ouvriras %d boosters et joueras %d rondes.", TN.date, paye, TN.boosters, TN.rondes); }
    cJSON *v = cJSON_GetObjectItem(r, "vue"); if (cJSON_IsObject(v)) tnLire(v);
    cJSON_Delete(r); sauverTout(); sfx_item();
    dlgStart("Tournoi scellé", b, NULL);
}
static void tnLotsVoir(void) {
    static char b[900]; size_t l = 0; char t[sizeof TN.lots]; snprintf(t, sizeof t, "%s", TN.lots);
    l += (size_t)snprintf(b + l, sizeof b - l, "En plus des cartes de tes boosters, les lots :");
    for (char *q = strtok(t, "|"); q; q = strtok(NULL, "|")) l += (size_t)snprintf(b + l, sizeof b - l, "|• %s", q);
    if (TN.parVictoire > 0) l += (size_t)snprintf(b + l, sizeof b - l, "|• Et %d pièces par ronde gagnée, tout de suite.", TN.parVictoire);
    dlgStart("Les lots du tournoi", b, NULL);
}
static void tnChoisi(int c) {
    if (TN.phase == TN_INSCRIPTIONS || (TN.phase == TN_JEU && TN.jourJ && !TN.inscrit)) {
        if (c == 0) tnInscrire(TN.inscrit);
        else if (c == 1) tnLotsVoir();
    } else if (TN.phase == TN_JEU && TN.inscrit && !TN.commence) {
        if (c == 0) scelleCommencer();
        else if (c == 1) tnLotsVoir();
    } else if (c == 0) tnLotsVoir();
}
static void scelleOuvrir(void) {
    vivantCharger(); duelCharger();
    if (P.route[0] && routeReprendre() && RT.mode == 3) { sub = SUB_ROUTE; return; }
    if (P.route[0]) { dlgStart("Tournoi scellé", "Finis d'abord ta Route des Cartes en cours.", NULL); return; }
    if (!enLigneNAS()) { dlgStart("Tournoi scellé", "Le tournoi scellé se joue avec tous les joueurs : relie-toi au NAS pour t'inscrire et jouer.", NULL); return; }
    if (!tnEtat()) { char b[260]; snprintf(b, sizeof b, "Le NAS ne répond pas : %s", netErreur); dlgStart("Tournoi scellé", b, NULL); return; }
    if (!TN.actif || TN.phase == TN_OFF) { dlgStart("Tournoi scellé", "Le tournoi scellé n'a pas lieu en ce moment.", NULL); return; }
    static char b[1400]; size_t l = 0; static const char *ch[3]; int n = 0;
    int remplis = TN.inscrits < TN.min ? TN.min - TN.inscrits : 0;
    if (TN.phase == TN_ANNULE) {
        l += (size_t)snprintf(b + l, sizeof b - l, "Le tournoi du %s est annulé%s%s%s. Les inscriptions ont été rendues par courrier.", TN.date, TN.raison[0] ? " (" : "", TN.raison, TN.raison[0] ? ")" : "");
        ch[n++] = "Voir les lots"; ch[n++] = "OK";
    } else if (TN.phase == TN_CLOS) {
        l += (size_t)snprintf(b + l, sizeof b - l, "Le tournoi du %s est terminé : les lots sont partis par courrier. Les inscriptions pour le prochain ouvrent demain !", TN.date);
        ch[n++] = "Voir les lots"; ch[n++] = "OK";
    } else if (TN.phase == TN_INSCRIPTIONS || (TN.phase == TN_JEU && TN.jourJ && !TN.inscrit)) {
        l += (size_t)snprintf(b + l, sizeof b - l, "Prochain tournoi : %s. Inscription : %d pièces.|Ce jour-là, chacun ouvre %d boosters (les cartes sont à lui), fait son deck avec, et joue %d rondes contre des adversaires de son niveau.",
                              TN.date, TN.tarif, TN.boosters, TN.rondes);
        l += (size_t)snprintf(b + l, sizeof b - l, "|Inscrits : %d%s%s%s.", TN.inscrits, TN.noms[0] ? " (" : "", TN.noms, TN.noms[0] ? ")" : "");
        if (remplis) l += (size_t)snprintf(b + l, sizeof b - l, " Il faut %d joueurs : s'il en manque, des joueurs IA complètent.", TN.min);
        if (TN.inscrit) l += (size_t)snprintf(b + l, sizeof b - l, "|Tu es inscrit ! Reviens le %s.", TN.jour);
        ch[n++] = TN.inscrit ? "Me désinscrire" : "M'inscrire"; ch[n++] = "Voir les lots"; ch[n++] = "Plus tard";
    } else if (TN.phase == TN_JEU && !TN.inscrit) {
        l += (size_t)snprintf(b + l, sizeof b - l, "Le tournoi se joue aujourd'hui, mais tu n'es pas inscrit. Les inscriptions pour le prochain ouvrent demain !");
        ch[n++] = "Voir les lots"; ch[n++] = "OK";
    } else if (TN.phase == TN_JEU && !TN.commence) {
        l += (size_t)snprintf(b + l, sizeof b - l, "C'est le jour du tournoi ! %d joueurs%s.|Ouvre tes %d boosters : ton deck sera fait avec ces cartes, puis joue tes %d rondes avant ce soir.",
                              TN.inscrits + TN.ia, TN.ia ? " (avec les IA)" : "", TN.boosters, TN.rondes);
        ch[n++] = "Ouvrir mes boosters"; ch[n++] = "Voir les lots"; ch[n++] = "Plus tard";
    } else {
        l += (size_t)snprintf(b + l, sizeof b - l, "Tu as joué %d ronde%s sur %d : %d victoire%s.%s", TN.joues, TN.joues > 1 ? "s" : "", TN.rondes, TN.victoires, TN.victoires > 1 ? "s" : "",
                              TN.joues < TN.rondes ? "|Tes rondes sont sur un autre appareil ? Elles comptent perdues si elles ne sont pas jouées ce soir." : "|Les lots arrivent demain par courrier.");
        ch[n++] = "Voir les lots"; ch[n++] = "OK";
    }
    if (TN.classement[0] && l < sizeof b - 100) l += (size_t)snprintf(b + l, sizeof b - l, "|Classement :|%s", TN.classement);
    if (TN.dernier[0] && TN.phase != TN_JEU && l < sizeof b - 100) l += (size_t)snprintf(b + l, sizeof b - l, "|%s", TN.dernier);
    dlgChoix("Tournoi scellé", b, ch, n, tnChoisi);
}

/* ---------------------------------------------------------------- les cartes de mes Animones (Studio photo) */
#define CP_EXT (MAXEXD - 1)
static unsigned cpVu = 0; static int cpGen = -2;
static void cpCharger(void) {             /* duelCharger : ajoute les cartes de la partie (P.cpDefs) */
    unsigned h = 2166136261u; for (const char *q = P.cpDefs; *q; q++) h = (h ^ (unsigned char)*q) * 16777619u;
    if (h == cpVu && cpGen == cdGen) return;
    cpVu = h; cpGen = cdGen; if (!P.cpDefs[0]) return;
    if (nexd < CP_EXT) { snprintf(EXD[CP_EXT].id, sizeof EXD[CP_EXT].id, "perso"); snprintf(EXD[CP_EXT].nom, sizeof EXD[CP_EXT].nom, "Mes Animones"); EXD[CP_EXT].coul = HEX(0xe8b23a); EXD[CP_EXT].symbole = 0; }
    cJSON *a = cJSON_Parse(P.cpDefs); cJSON *it;
    cJSON_ArrayForEach(it, a) if (cdIdx(jstr(it, "id", "")) < 0) duelLireCarte(it, CP_EXT);
    cJSON_Delete(a);
}
/* la fiche d'une carte perso (l'échange et le duel en ligne l'envoient : l'autre jeu ne la connaît pas) ; NULL sinon */
static cJSON *cpDef(const char *id) {
    if (strncmp(id, "perso-", 6) || !P.cpDefs[0]) return NULL;
    cJSON *a = cJSON_Parse(P.cpDefs), *r = NULL; cJSON *it;
    cJSON_ArrayForEach(it, a) if (!strcmp(jstr(it, "id", ""), id)) { r = cJSON_Duplicate(it, 1); break; }
    cJSON_Delete(a); return r;
}
/* la carte perso d'un ami : chargée pour ce duel ou cet échange, sans entrer dans ma collection */
static int cpVisiteur(cJSON *def) {
    if (!cJSON_IsObject(def)) return -1;
    const char *id = jstr(def, "id", ""); if (strncmp(id, "perso-", 6)) return -1;
    int k = cdIdx(id); if (k >= 0) return k;
    k = duelLireCarte(def, CP_EXT); if (k >= 0) CD[k].vis = 1;
    return k;
}
/* une carte perso reçue (échange) : sa fiche rejoint celles de ma partie */
static void cpImporter(cJSON *def) {
    const char *id = jstr(def, "id", ""); if (strncmp(id, "perso-", 6)) return;
    cJSON *a = P.cpDefs[0] ? cJSON_Parse(P.cpDefs) : NULL; if (!a) a = cJSON_CreateArray();
    int deja = 0; cJSON *it; cJSON_ArrayForEach(it, a) if (!strcmp(jstr(it, "id", ""), id)) deja = 1;
    if (!deja) { cJSON_AddItemToArray(a, cJSON_Duplicate(def, 1)); char *t = cJSON_PrintUnformatted(a);
        if (t && strlen(t) < sizeof P.cpDefs) snprintf(P.cpDefs, sizeof P.cpDefs, "%s", t); free(t); }
    cJSON_Delete(a);
    int k = cdIdx(id); if (k >= 0) CD[k].vis = 0; else cpCharger();
}
static int cpRestant(void) { if (P.cpSemaine != semaineNo()) { P.cpSemaine = semaineNo(); P.cpNb = 0; } return VIV.cpSemaine - P.cpNb; }
/* l'Animone choisi : 0..5 l'équipe, 100+ la réserve (et le ranch) */
static int cpQui = -1;
static Mon *cpMon(int q) { return q >= 100 ? (q - 100 < P.nres ? &P.reserve[q - 100] : NULL) : (q >= 0 && q < P.n ? &P.equipe[q] : NULL); }
/* ce que vaudrait la carte de cet Animone : la carte de son espèce (s'il y en a une), plus un bonus (niveau, amitié) */
typedef struct { int base, bonus, cout, atq, pv; const char *rar; } CpCalc;
static CpCalc cpCalculer(const Mon *m) {
    CpCalc r; r.base = -1;
    for (int k = 0; k < ncd; k++) if (CD[k].sorte == CS_ANIMONE && CD[k].esp == m->esp && CD[k].ext != CP_EXT) { r.base = k; break; }
    r.bonus = m->niv / 25 + m->ami / 128; if (r.bonus > VIV.cpBonusMax) r.bonus = VIV.cpBonusMax;
    r.cout = r.base >= 0 ? CD[r.base].cout : 1 + m->niv / 25; r.atq = r.base >= 0 ? CD[r.base].atq : 1 + r.cout; r.pv = r.base >= 0 ? CD[r.base].pv : 2 + r.cout;
    r.atq += r.bonus / 2; r.pv += r.bonus - r.bonus / 2; if (r.cout > 9) r.cout = 9;
    r.rar = m->brillant || r.bonus >= 3 ? "rare" : r.base >= 0 ? (CD[r.base].rarete == CR_LEGENDAIRE ? "legendaire" : CD[r.base].rarete == CR_RARE ? "rare" : "commune") : "commune";
    return r;
}
static void cpConfirme(int c) {
    Mon *m = cpMon(cpQui);
    if (c != 0 || !m) return;
    if (cpRestant() <= 0) { dlgStart("Studio photo", "Tu as déjà fait toutes tes cartes de la semaine. Reviens la semaine prochaine !", NULL); return; }
    if (P.argent < VIV.cpPrix) { dlgStart("Studio photo", "Tu n'as pas assez de pièces.", NULL); return; }
    duelCharger();
    CpCalc k = cpCalculer(m); int base = k.base;
    char id[32]; snprintf(id, sizeof id, "perso-%08x", (unsigned)(time(NULL) * 2654435761u) ^ (unsigned)rand());
    char d[40]; dateTexte(dateInt(), d, sizeof d);
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "id", id); cJSON_AddStringToObject(o, "sorte", "animone"); cJSON_AddStringToObject(o, "espece", ESP[m->esp].id);
    cJSON_AddStringToObject(o, "nom", monNom(m)); cJSON_AddNumberToObject(o, "cout", k.cout); cJSON_AddNumberToObject(o, "attaque", k.atq); cJSON_AddNumberToObject(o, "pv", k.pv);
    cJSON_AddStringToObject(o, "rarete", k.rar);
    if (base >= 0 && CD[base].cap) cJSON_AddStringToObject(o, "capacite", CA_ID[CD[base].cap]);
    char t[140]; snprintf(t, sizeof t, "La carte de %s, Nv %d. Photo prise %s par %s.", monNom(m), m->niv, d, EL.nom[0] ? EL.nom : "son dresseur"); cJSON_AddStringToObject(o, "texte", t);
    if (base >= 0 && CD[base].natt > 1) { cJSON *at = cJSON_AddArrayToObject(o, "attaques"); for (int q = 0; q < CD[base].natt; q++) { cJSON *x = cJSON_CreateObject();
        cJSON_AddStringToObject(x, "nom", CD[base].att[q].nom); cJSON_AddNumberToObject(x, "cout", CD[base].att[q].cout); cJSON_AddNumberToObject(x, "degats", CD[base].att[q].deg);
        if (CD[base].att[q].effet) cJSON_AddStringToObject(x, "effet", AE_ID[CD[base].att[q].effet]); cJSON_AddNumberToObject(x, "valeur", CD[base].att[q].val); cJSON_AddItemToArray(at, x); } }
    cJSON *a = P.cpDefs[0] ? cJSON_Parse(P.cpDefs) : NULL; if (!a) a = cJSON_CreateArray();
    cJSON_AddItemToArray(a, o);
    char *s = cJSON_PrintUnformatted(a); cJSON_Delete(a);
    if (!s || strlen(s) >= sizeof P.cpDefs) { free(s); dlgStart("Studio photo", "Ton album de cartes est plein ! Jette une carte perso (Studio photo → Mes cartes perso).", NULL); return; }
    snprintf(P.cpDefs, sizeof P.cpDefs, "%s", s); free(s);
    cpCharger(); cdAjouterB(id, 1, m->brillant);
    P.argent -= VIV.cpPrix; P.cpNb++; compter("carte-photo", 1); sauverTout(); sfx_level();
    char b[300]; snprintf(b, sizeof b, "Clic ! Voilà la carte de %s : %d d'attaque, %d PV, pour %d d'énergie.|Elle est dans ta collection du Duel. Encore %d carte%s possible%s cette semaine.",
                          monNom(m), k.atq, k.pv, k.cout, cpRestant(), cpRestant() > 1 ? "s" : "", cpRestant() > 1 ? "s" : "");
    dlgStart("Studio photo", b, NULL);
}
static void cpChoisi(int c) {
    if (c < 0) return; cpQui = LI.val[c];
    Mon *m = cpMon(cpQui); if (!m) return;
    duelCharger(); CpCalc k = cpCalculer(m);
    char b[320]; snprintf(b, sizeof b, "La carte de %s aurait %d d'attaque et %d PV, pour %d d'énergie (carte %s%s).|La faire pour %d pièces ?",
                          monNom(m), k.atq, k.pv, k.cout, !strcmp(k.rar, "legendaire") ? "légendaire" : k.rar, m->brillant ? ", brillante" : "", VIV.cpPrix);
    static const char *ch[2] = {"Clic !", "Non"}; dlgChoix("Studio photo", b, ch, 2, cpConfirme);
}
static void cpPhotographier(void) {
    int r = cpRestant();
    if (r <= 0) { dlgStart("Studio photo", "Tu as déjà fait toutes tes cartes de la semaine. Reviens la semaine prochaine !", NULL); return; }
    char aide[220]; snprintf(aide, sizeof aide, "Un de tes Animones devient une carte du Duel (plus forte s'il est grand et ton ami). %d pièces ; encore %d cette semaine.", VIV.cpPrix, r);
    listeOuvrir("Studio photo", aide, 0, 0, "Photographier", cpChoisi);
    for (int i = 0; i < P.n; i++) { char inf[40]; snprintf(inf, sizeof inf, "Nv %d", P.equipe[i].niv); listeAjout(monNom(&P.equipe[i]), inf, i, &P.equipe[i], 0); }
    if (VIV.cpRanch) for (int i = 0; i < P.nres && LI.n < LI_MAX; i++) { char inf[40]; snprintf(inf, sizeof inf, "Nv %d, %s", P.reserve[i].niv, P.reserve[i].ranch ? "ranch" : "réserve");
        listeAjout(monNom(&P.reserve[i]), inf, 100 + i, &P.reserve[i], 0); }
    listeMontrer();
}
/* mes cartes perso : les renommer, les jeter */
static char cpSel[32];
static int cpRendu(void) { return VIV.cpPrix * VIV.cpRendu / 100; }
static void cpJeterOK(int c) {
    if (c != 0) return;
    cJSON *a = P.cpDefs[0] ? cJSON_Parse(P.cpDefs) : NULL; if (!a) return;
    int n = cJSON_GetArraySize(a);
    for (int i = n - 1; i >= 0; i--) if (!strcmp(jstr(cJSON_GetArrayItem(a, i), "id", ""), cpSel)) cJSON_DeleteItemFromArray(a, i);
    char *t = cJSON_PrintUnformatted(a); cJSON_Delete(a);
    if (t) { snprintf(P.cpDefs, sizeof P.cpDefs, "%s", strcmp(t, "[]") ? t : ""); free(t); }
    while (cdPossede(cpSel)) { int avant = cdPossede(cpSel); cdEnlever(cpSel, cdBrillantes(cpSel) > 0); if (cdPossede(cpSel) == avant) break; }
    cdGen = -1; duelCharger(); deckNettoyer();
    P.argent += cpRendu(); sauverTout(); sfx_ok();
    char b[120]; snprintf(b, sizeof b, "La carte est jetée.%s", cpRendu() > 0 ? " Le studio te rend quelques pièces." : ""); toast(b);
}
static void cpRenommerFin(void) {
    char *s = SAI.buf; while (*s == ' ') s++;
    if (!*s) return;
    cJSON *a = P.cpDefs[0] ? cJSON_Parse(P.cpDefs) : NULL; if (!a) return;
    cJSON *it; cJSON_ArrayForEach(it, a) if (!strcmp(jstr(it, "id", ""), cpSel)) { cJSON_DeleteItemFromObject(it, "nom"); cJSON_AddStringToObject(it, "nom", s); }
    char *t = cJSON_PrintUnformatted(a); cJSON_Delete(a);
    if (t && strlen(t) < sizeof P.cpDefs) snprintf(P.cpDefs, sizeof P.cpDefs, "%s", t); free(t);
    int k = cdIdx(cpSel); if (k >= 0) snprintf(CD[k].nom, sizeof CD[k].nom, "%s", s);
    sauverTout(); sfx_ok(); toast("La carte a un nouveau nom.");
}
static int cartesPersoNomUpdate(void) {        /* SUB_CPNOM : la saisie du nouveau nom */
    int r = saisieUpdate(); if (!r) return 0;
    sub = SUB_NONE; if (r > 0) cpRenommerFin(); return 1;
}
static void cpCarteAction(int c) {
    if (c == 0 && VIV.cpRenommer) { int k = cdIdx(cpSel); saisieStart("Le nom de la carte", k >= 0 ? CD[k].nom : "", 20); sub = SUB_CPNOM; return; }
    if (c == (VIV.cpRenommer ? 1 : 0)) {
        char b[220]; snprintf(b, sizeof b, "Jeter cette carte (tous ses exemplaires) ?%s", cpRendu() > 0 ? "" : " Le studio ne rend rien.");
        if (cpRendu() > 0) snprintf(b + strlen(b), sizeof b - strlen(b), " Le studio te rend %d pièces.", cpRendu());
        static const char *ch[2] = {"Jeter", "Garder"}; dlgChoix("Studio photo", b, ch, 2, cpJeterOK);
    }
}
static void cpCarteChoisie(int c) {
    if (c < 0) return;
    int k = LI.val[c]; if (k < 0 || k >= ncd) return; snprintf(cpSel, sizeof cpSel, "%s", CD[k].id);
    char b[200]; snprintf(b, sizeof b, "%s : %d d'attaque, %d PV, %d d'énergie. Tu en as %d.", CD[k].nom, CD[k].atq, CD[k].pv, CD[k].cout, cdPossede(CD[k].id));
    static const char *ch3[3] = {"Renommer", "Jeter", "Rien"}; static const char *ch2[2] = {"Jeter", "Rien"};
    if (VIV.cpRenommer) dlgChoix("Ma carte perso", b, ch3, 3, cpCarteAction); else dlgChoix("Ma carte perso", b, ch2, 2, cpCarteAction);
}
static void cpMesCartes(void) {
    duelCharger();
    listeOuvrir("Mes cartes perso", "Les cartes faites au Studio photo (ou reçues d'un ami).", 0, 0, "Choisir", cpCarteChoisie);
    for (int k = 0; k < ncd; k++) if (CD[k].ext == CP_EXT && !CD[k].vis && cdPossede(CD[k].id)) {
        char inf[48]; snprintf(inf, sizeof inf, "%d/%d, x%d", CD[k].atq, CD[k].pv, cdPossede(CD[k].id)); listeAjout(CD[k].nom, inf, k, NULL, 0); }
    listeMontrer();
}
static void cpMenuChoisi(int c) { if (c == 0) cpPhotographier(); else if (c == 1) cpMesCartes(); }
static void cartesPersoOuvrir(void) {
    vivantCharger();
    if (!VIV.cpActif) { dlgStart("", "Le Studio photo est fermé pour le moment.", NULL); return; }
    char b[200]; snprintf(b, sizeof b, "Bienvenue au Studio photo ! Encore %d carte%s cette semaine.", cpRestant() > 0 ? cpRestant() : 0, cpRestant() > 1 ? "s" : "");
    static const char *ch[3] = {"Photographier", "Mes cartes perso", "Au revoir"}; dlgChoix("Studio photo", b, ch, 3, cpMenuChoisi);
}

/* ---------------------------------------------------------------- Mes decks : plusieurs decks enregistrés (DR.decks places, réglé dans l'atelier) */
static int dkSel = 0;
static int dkTaille(int i) { int n = 0; if (P.dkCartes[i][0]) { n = 1; for (const char *q = P.dkCartes[i]; *q; q++) n += *q == ','; } return n; }
static void dkNomDefaut(int i, char *b, size_t cap) { if (P.dkNom[i][0]) snprintf(b, cap, "%s", P.dkNom[i]); else snprintf(b, cap, "Deck %d", i + 1); }
static void dkEnregistrer(int i) {
    size_t l = 0; P.dkCartes[i][0] = 0;
    for (int k = 0; k < P.ndeck && l < sizeof P.dkCartes[0] - 40; k++) l += (size_t)snprintf(P.dkCartes[i] + l, sizeof P.dkCartes[0] - l, "%s%s", k ? "," : "", P.deck[k]);
    if (!P.dkNom[i][0]) snprintf(P.dkNom[i], sizeof P.dkNom[0], "Deck %d", i + 1);
}
/* prend un deck enregistré (sans les cartes qu'on n'a plus) ; renvoie le nombre de cartes gardées */
static int dkCharger(int i) {
    char l[1400]; snprintf(l, sizeof l, "%s", P.dkCartes[i]); P.ndeck = 0;
    for (char *t = strtok(l, ","); t && P.ndeck < 40; t = strtok(NULL, ",")) snprintf(P.deck[P.ndeck++], sizeof P.deck[0], "%s", t);
    deckNettoyer(); return P.ndeck;
}
static void dkRetour(void) { sub = SUB_DUEL; DU.mode = DM_DECK; }
static void dkAction(int c) {
    dkRetour(); int i = dkSel, plein = P.dkCartes[i][0] != 0; char b[120];
    if (plein && c == 0) { int n = dkCharger(i); dkNomDefaut(i, b, sizeof b); char t[200];
        snprintf(t, sizeof t, "%s est ton deck (%d cartes)%s", b, n, n < DR.deck ? " : il en manque, complète-le !" : " !"); toast(t); sauverTout(); return; }
    if (c == (plein ? 1 : 0)) { dkEnregistrer(i); dkNomDefaut(i, b, sizeof b); char t[160]; snprintf(t, sizeof t, "Deck enregistré dans « %s ».", b); toast(t); sauverTout(); return; }
    if (c == (plein ? 2 : 1)) { dkNomDefaut(i, b, sizeof b); saisieStart("Le nom du deck", b, 20); sub = SUB_DECKNOM; return; }
    if (plein && c == 3) { P.dkCartes[i][0] = 0; P.dkNom[i][0] = 0; toast("Place libérée."); sauverTout(); }
}
static void dkChoisi(int c) {
    if (c < 0) { dkRetour(); return; }
    dkSel = LI.val[c]; dkRetour(); char b[160], n[24]; dkNomDefaut(dkSel, n, sizeof n);
    if (P.dkCartes[dkSel][0]) { static const char *ch[4] = {"Le prendre", "Y mettre mon deck", "Renommer", "Effacer"};
        snprintf(b, sizeof b, "%s : %d cartes. Que faire ?", n, dkTaille(dkSel)); dlgChoix("Mes decks", b, ch, 4, dkAction); }
    else { static const char *ch[3] = {"Y mettre mon deck", "Le nommer", "Rien"}; snprintf(b, sizeof b, "%s est libre.", n); dlgChoix("Mes decks", b, ch, 3, dkAction); }
}
static void dkOuvrir(void) {
    char aide[200]; snprintf(aide, sizeof aide, "Garde jusqu'à %d decks (un pour les dresseurs, un pour les amis...) et change en un instant.", DR.decks);
    listeOuvrir("Mes decks", aide, 0, 0, "Choisir", dkChoisi);
    for (int i = 0; i < DR.decks; i++) { char n[24], inf[40]; dkNomDefaut(i, n, sizeof n);
        if (P.dkCartes[i][0]) snprintf(inf, sizeof inf, "%d cartes", dkTaille(i)); else snprintf(inf, sizeof inf, "libre");
        listeAjout(n, inf, i, NULL, 0); }
    listeMontrer();
}
static int dkNomUpdate(void) {        /* SUB_DECKNOM : la saisie du nom d'un deck */
    int r = saisieUpdate(); if (!r) return 0;
    if (r > 0) { char *s = SAI.buf; while (*s == ' ') s++; if (*s) { snprintf(P.dkNom[dkSel], sizeof P.dkNom[0], "%s", s); sauverTout(); toast("Deck renommé."); } }
    dkRetour(); return 1;
}

/* ---------------------------------------------------------------- le courrier du NAS : ce que le Duel y met (courrierMaj, vivant.h)
   « cartes » : { id: nombre } ; « boosters » : un nombre de boosters, gardés dans « Mes boosters » ;
   « cartesPlus » : [{id, b, v}] */
static void courrierCartes(cJSON *m, char *msg, size_t cap) {
    size_t l = strlen(msg);
    cJSON *cs = cJSON_GetObjectItem(m, "cartes");
    if (cJSON_IsObject(cs) && cs->child) { duelCharger(); int n = 0;
        for (cJSON *x = cs->child; x; x = x->next) { int k = cdIdx(x->string); int q = cJSON_IsNumber(x) && x->valueint > 0 ? x->valueint : 1; if (k >= 0) { cdAjouter(CD[k].id, q); n += q; } }
        if (n && l < cap) l += (size_t)snprintf(msg + l, cap - l, "|%d carte%s du Duel rejoigne%s ta collection !", n, n > 1 ? "s" : "", n > 1 ? "nt" : ""); }
    int nb = (int)jnum((cJSON *)m, "boosters", 0);
    if (nb > 0) { if (nb > 20) nb = 20; boostersGagner(nb);          /* gardés : on les ouvre quand on veut (« Mes boosters », duel_plus.h) */
        if (l < cap) l += (size_t)snprintf(msg + l, cap - l, "|%d booster%s de cartes t'attend%s : menu Cartes, puis Boosters !", nb, nb > 1 ? "s" : "", nb > 1 ? "ent" : ""); }
    cJSON *x; int np = 0; cJSON_ArrayForEach(x, cJSON_GetObjectItem(m, "cartesPlus")) { duelCharger(); int k = cdIdx(jstr(x, "id", "")); if (k < 0) continue;      /* la bourse d'échange : une carte avec ses brillants et ses variantes */
        cdAjouterB(CD[k].id, 1, (int)jnum(x, "b", 0)); cdVariantesRecevoir(CD[k].id, jstr(x, "v", "")); np++; if (l < cap) l += (size_t)snprintf(msg + l, cap - l, "|Tu reçois la carte %s !", CD[k].nom); }
    if (np) duelClasseurVerif();
}
