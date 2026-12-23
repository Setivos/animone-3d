/* progression.h — la progression et la rejouabilité, comme Animone 2D (source/progression.h) :
   - le carnet de saison gratuit : chaque mois, des points gagnés en jouant (missions, médailles, combats, quêtes…)
     ouvrent des paliers de récompenses (contenu/progression.json → saison) ;
   - les titres de joueur : gagnés par les médailles, par un drapeau (progression.json → titres : Champion de la Ligue…),
     ou par un palier ; on en porte un (P.titre), que les autres joueurs voient au-dessus de son nom ;
   - la Nouvelle partie+ : une fois la Ligue gagnée, on recommence l'histoire avec ses médailles, son Animodex, son sac et ses
     Animones (rangés dans la réserve), avec un nouveau compagnon, et des Animones sauvages et des dresseurs plus forts.
   Les compteurs (P.cpt) gardent le mois de la saison (« saison-mois »), ses points (« saison-pts »), les paliers reçus
   (« saison-pris », un bit par palier) et le nombre de Nouvelles parties+ (« ngplus »), comme Animone 2D.
   Pages du menu : Vie au village → Carnet de saison, Titres, Nouvelle partie+ (PG_SAISON, PG_TITRES). */
#pragma once

#define MAXPALIERS 30
#define MAXTITRES 24
static struct {
    int ok, actif; char nom[40];
    int npts; struct { char quoi[24]; int pts; } pts[20];
    int npal; struct { int points, argent; char recompense[40], titre[40]; } pal[MAXPALIERS];
    int ntit; struct { char nom[40], drapeau[48]; } tit[MAXTITRES];
    int ngNivSauvage, ngNivDresseurs, ngMax, ngArgent; char ngDrapeau[48];
    int ngarder; char garder[24][24];
} PRG;
static void progressionCharger(void) {
    if (PRG.ok) return;
    memset(&PRG, 0, sizeof PRG); PRG.ok = 1; PRG.actif = 1; snprintf(PRG.nom, sizeof PRG.nom, "Carnet de saison");
    PRG.ngNivSauvage = 8; PRG.ngNivDresseurs = 6; PRG.ngMax = 5; PRG.ngArgent = 50; snprintf(PRG.ngDrapeau, sizeof PRG.ngDrapeau, "champion");
    static const char *GARDER[] = {"tenue:", "succes:", "titre:", "ruban-", "courrier:", "diff:", "maison-", "tuto", "terrain", "zone-complete:"};
    for (int i = 0; i < (int)(sizeof GARDER / sizeof *GARDER); i++) snprintf(PRG.garder[PRG.ngarder++], 24, "%s", GARDER[i]);
    cJSON *j = lireJSON("progression.json"); if (!j) return;
    cJSON *s = cJSON_GetObjectItem(j, "saison"), *it;
    if (s) {
        PRG.actif = (int)jnum(s, "actif", 1) != 0; snprintf(PRG.nom, sizeof PRG.nom, "%s", jstr(s, "nom", PRG.nom));
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(s, "points")) if (it->string && cJSON_IsNumber(it) && PRG.npts < 20) {
            snprintf(PRG.pts[PRG.npts].quoi, 24, "%s", it->string); PRG.pts[PRG.npts++].pts = it->valueint; }
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(s, "paliers")) if (PRG.npal < MAXPALIERS) {
            int k = PRG.npal; PRG.pal[k].points = (int)jnum(it, "points", 0); PRG.pal[k].argent = (int)jnum(it, "argent", 0);
            snprintf(PRG.pal[k].recompense, 40, "%s", jstr(it, "recompense", "")); snprintf(PRG.pal[k].titre, 40, "%s", jstr(it, "titre", ""));
            if (PRG.pal[k].points > 0) PRG.npal++; }
    }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "titres")) if (PRG.ntit < MAXTITRES) {
        snprintf(PRG.tit[PRG.ntit].nom, 40, "%s", jstr(it, "nom", "")); snprintf(PRG.tit[PRG.ntit].drapeau, 48, "%s", jstr(it, "drapeau", ""));
        if (PRG.tit[PRG.ntit].nom[0] && PRG.tit[PRG.ntit].drapeau[0]) PRG.ntit++; }
    cJSON *n = cJSON_GetObjectItem(j, "ngplus");
    if (n) {
        PRG.ngNivSauvage = (int)jnum(n, "niveauSauvage", PRG.ngNivSauvage); PRG.ngNivDresseurs = (int)jnum(n, "niveauDresseurs", PRG.ngNivDresseurs);
        PRG.ngMax = (int)jnum(n, "maximum", PRG.ngMax); PRG.ngArgent = (int)jnum(n, "garderArgent", PRG.ngArgent);
        snprintf(PRG.ngDrapeau, sizeof PRG.ngDrapeau, "%s", jstr(n, "drapeau", PRG.ngDrapeau));
        cJSON *g = cJSON_GetObjectItem(n, "garder");
        if (cJSON_IsArray(g)) { PRG.ngarder = 0; cJSON_ArrayForEach(it, g) if (cJSON_IsString(it) && it->valuestring[0] && PRG.ngarder < 24) snprintf(PRG.garder[PRG.ngarder++], 24, "%s", it->valuestring); }
    }
    cJSON_Delete(j);
}
static void cptMettre(const char *quoi, int v) {
    for (int i = 0; i < P.ncpt; i++) if (!strcmp(P.cpt[i].id, quoi)) { P.cpt[i].n = v; return; }
    if (P.ncpt < 96) { snprintf(P.cpt[P.ncpt].id, sizeof P.cpt[0].id, "%s", quoi); P.cpt[P.ncpt++].n = v; }
}

/* ---------------------------------------------------------------- le carnet de saison */
static int saisonMois(void) { char j[12]; jourCourant(j, sizeof j); return atoi(j) * 100 + atoi(j + 5); }
static void saisonAJour(void) { int m = saisonMois(); if (cptVal("saison-mois") != m) { cptMettre("saison-mois", m); cptMettre("saison-pts", 0); cptMettre("saison-pris", 0); } }
static int saisonPts(void) { saisonAJour(); return cptVal("saison-pts"); }
static int saisonPris(int k) { return (cptVal("saison-pris") >> k) & 1; }
static int saisonAtteints(void) { int p = saisonPts(), n = 0; for (int k = 0; k < PRG.npal; k++) if (p >= PRG.pal[k].points) n++; return n; }
static int saisonAttend(void) { progressionCharger(); if (!PRG.actif) return 0; int p = saisonPts(), n = 0; for (int k = 0; k < PRG.npal; k++) if (p >= PRG.pal[k].points && !saisonPris(k)) n++; return n; }
/* des points gagnés (« mission », « succes », « quete », « vaincre »…, les noms de progression.json → saison → points) */
static void saisonGagner(const char *pourquoi, int n) {
    progressionCharger(); if (!PRG.actif || !PRG.npal || n <= 0) return;
    int pts = 0; for (int i = 0; i < PRG.npts; i++) if (!strcmp(PRG.pts[i].quoi, pourquoi)) pts = PRG.pts[i].pts;
    if (pts <= 0) return;
    int avant = saisonAtteints(); cptMettre("saison-pts", saisonPts() + pts * n);
    if (saisonAtteints() > avant) { char b[120]; snprintf(b, sizeof b, "%s : palier %d atteint ! (Menu → Vie au village)", PRG.nom, saisonAtteints()); infoBreve(b); M.infoT = 4; }
}
static void saisonPrendre(int k) {
    char *msg = MN.msg; size_t n = sizeof MN.msg; MN.msgT = 3;
    if (k < 0 || k >= PRG.npal) return;
    if (saisonPris(k)) { snprintf(msg, n, "Déjà reçu."); return; }
    if (saisonPts() < PRG.pal[k].points) { snprintf(msg, n, "Encore %d points pour ce palier.", PRG.pal[k].points - saisonPts()); return; }
    cptMettre("saison-pris", cptVal("saison-pris") | (1 << k));
    size_t l = (size_t)snprintf(msg, n, "Palier %d : ", k + 1);
    if (PRG.pal[k].recompense[0]) { char id[40]; int q = lireDon(PRG.pal[k].recompense, id, sizeof id); if (objetDe(id)) { sacAjouter(id, q); l += (size_t)snprintf(msg + l, n - l, "%d x %s ", q, objetNom(id)); } }
    if (PRG.pal[k].argent > 0) { P.argent += PRG.pal[k].argent; l += (size_t)snprintf(msg + l, n - l, "%d pièces ", PRG.pal[k].argent); }
    if (PRG.pal[k].titre[0]) { char t[64]; snprintf(t, sizeof t, "titre:%s", PRG.pal[k].titre); poserDrap(t); snprintf(msg + l, n - l, "titre « %s »", PRG.pal[k].titre); }
    sauvegarder();
}
static const char *MOIS_NOMS[12] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre", "novembre", "décembre"};

/* ---------------------------------------------------------------- les titres (drapeaux « titre:<nom> ») */
static int titresListe(const char **out, int max) {
    int n = 0; for (int i = 0; i < P.ndrap && n < max; i++) if (!strncmp(P.drap[i], "titre:", 6) && P.drap[i][6]) out[n++] = P.drap[i] + 6;
    return n;
}
/* chaque seconde dans le monde : les titres donnés par un drapeau */
static void progressionMaj(void) {
    static float t = 0; t += 1 / 60.f; if (t < 1) return; t = 0;
    progressionCharger();
    for (int i = 0; i < PRG.ntit; i++) if (aDrap(PRG.tit[i].drapeau)) {
        char k[64]; snprintf(k, sizeof k, "titre:%s", PRG.tit[i].nom);
        if (!aDrap(k)) { poserDrap(k); char b[120]; snprintf(b, sizeof b, "Nouveau titre : %s (Menu → Vie au village → Titres)", PRG.tit[i].nom); infoBreve(b); M.infoT = 4; }
    }
}

/* ---------------------------------------------------------------- la Nouvelle partie+ */
static int ngNombre(void) { return cptVal("ngplus"); }
static int ngBonus(int sauvage) { progressionCharger(); int n = ngNombre(); return n <= 0 ? 0 : n * (sauvage ? PRG.ngNivSauvage : PRG.ngNivDresseurs); }
static int ngPossible(void) { progressionCharger(); return PRG.ngMax > 0 && ngNombre() < PRG.ngMax && aDrap(PRG.ngDrapeau); }
static int ngGarde(const char *d) { for (int i = 0; i < PRG.ngarder; i++) if (!strncmp(d, PRG.garder[i], strlen(PRG.garder[i]))) return 1; return 0; }
/* la partie gardée pendant qu'on choisit son nouveau compagnon (ecrans.h, commencer) */
static Partie NG_ANCIENNE; static int ngEnCours = 0;
static void ngConfirme(int c) {
    if (c != 0) return;
    progressionCharger();
    Partie *a = &NG_ANCIENNE; *a = P;
    for (int i = 0; i < a->n && a->nres < MAX_RESERVE; i++) { Mon m = a->equipe[i]; m.ranch = 0; a->reserve[a->nres++] = m; }   /* l'équipe va dans la réserve */
    a->n = 0;
    int n = 0; for (int i = 0; i < a->ndrap; i++) if (ngGarde(a->drap[i])) { if (n != i) memcpy(a->drap[n], a->drap[i], sizeof a->drap[0]); n++; }
    a->ndrap = n; a->drapVer = ++DRAP_COMPTE;
    a->argent = a->argent * (PRG.ngArgent < 0 ? 0 : PRG.ngArgent > 100 ? 100 : PRG.ngArgent) / 100;
    a->nmis = a->nmisS = a->misJour = a->misSem = 0; a->tourGraine = 0;
    ngEnCours = 1; MN.page = PG_AUCUNE;
    nouvellePartie();             /* le choix du compagnon (ecrans.h), puis ngReprendre */
}
/* ecrans.h, commencer : la partie neuve garde son compagnon et reprend tout le reste de l'ancienne */
static void ngReprendre(void) {
    if (!ngEnCours) return;
    ngEnCours = 0;
    Mon compagnon = P.equipe[0]; char carte[40]; float x = P.x, z = P.z; snprintf(carte, sizeof carte, "%s", P.carte);
    P = NG_ANCIENNE; P.equipe[0] = compagnon; P.n = 1; P.vus[compagnon.esp] = P.attrapes[compagnon.esp] = 1;
    snprintf(P.carte, sizeof P.carte, "%s", carte); P.x = x; P.z = z;
    compter("ngplus", 1);
    char t[64]; snprintf(t, sizeof t, "titre:Nouvelle partie+ %d", ngNombre()); poserDrap(t);
    char b[300]; snprintf(b, sizeof b, "Nouvelle partie+ n°%d ! Tes Animones t'attendent dans la réserve ; ton sac, tes médailles et ton Animodex sont gardés.", ngNombre()); dire(b);
    snprintf(b, sizeof b, "Les Animones sauvages ont %d niveaux de plus, les dresseurs %d. Bonne aventure !", ngBonus(1), ngBonus(0)); dire(b);
    sauvegarder();
}
static void ngProposer(void) {
    M.nlignes = 0; M.ligne = 0;
    if (!ngPossible()) { MN.page = PG_AUCUNE; dire(aDrap(PRG.ngDrapeau) ? "Tu as déjà fait toutes les Nouvelles parties+." : "Gagne d'abord la Ligue pour recommencer en Nouvelle partie+."); return; }
    MN.page = PG_AUCUNE;
    dire("Recommencer l'histoire depuis le début ? Tu gardes tes Animones (dans la réserve), ton sac, tes médailles, tes titres et ton Animodex. Les badges et les quêtes repartent à zéro.");
    static const char *ch[] = {"Oui, recommencer", "Non"};
    vieQuestion("Nouvelle partie+ ?", ch, 2, ngConfirme);
}

/* ---------------------------------------------------------------- les pages du menu (vie.h les appelle) */
static int progLignes(void) {
    if (MN.page == PG_SAISON) { progressionCharger(); return PRG.npal; }
    if (MN.page == PG_TITRES) { const char *L[64]; return titresListe(L, 64) + 1; }
    return -1;
}
static int progMajPage(int retour) {
    if (MN.page == PG_SAISON) {
        if (retour) { pageOuvrir(PG_VIE); MN.sel = 6; return 1; }
        if (IN.a && PRG.npal) saisonPrendre(MN.sel);
        return 1;
    }
    if (MN.page == PG_TITRES) {
        if (retour) { pageOuvrir(PG_VIE); MN.sel = 7; return 1; }
        if (IN.a) { const char *L[64]; int n = titresListe(L, 64);
            if (MN.sel == 0) { P.titre[0] = 0; snprintf(MN.msg, sizeof MN.msg, "Tu ne portes plus de titre."); }
            else if (MN.sel - 1 < n) { snprintf(P.titre, sizeof P.titre, "%s", L[MN.sel - 1]); snprintf(MN.msg, sizeof MN.msg, "Titre choisi : les autres joueurs le voient au-dessus de ton nom."); }
            MN.msgT = 2.5f; sauvegarder(); }
        return 1;
    }
    return -1;
}
static int progDessinerPage(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); char b[220];
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx;
    if (MN.page == PG_SAISON) {
        progressionCharger();
        int pts = saisonPts(), m = saisonMois() % 100;
        snprintf(b, sizeof b, "%s de %s", PRG.nom, MOIS_NOMS[(m + 11) % 12]); cadre(b);
        if (!PRG.actif || !PRG.npal) { texteBloc("Pas de carnet de saison en ce moment.", dx, ly, dw, 22 * ECH, C4(0x6c7f5f, 1)); aide("B : retour"); return 1; }
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < PRG.npal; k++) { int i = MN.premier + k;
            snprintf(b, sizeof b, "Palier %d : %d points", i + 1, PRG.pal[i].points);
            { char id[40] = ""; if (PRG.pal[i].recompense[0]) lireDon(PRG.pal[i].recompense, id, sizeof id); ligneIco(id[0] && objetDe(id) ? id : PRG.pal[i].titre[0] ? "ui:titres" : "ui:piece"); }
            ligneListe(k, i == MN.sel, b, saisonPris(i) ? "reçu" : pts >= PRG.pal[i].points ? "à prendre !" : ""); }
        snprintf(b, sizeof b, "%d points ce mois-ci", pts); texte(b, dx, ly, 26 * ECH, C4(0x2f4030, 1));
        int maxp = PRG.pal[PRG.npal - 1].points; barre(dx, ly + 44 * ECH, dw, 14 * ECH, maxp > 0 ? fmaxf(.02f, fminf(1, (float)pts / maxp)) : 0, 0xffc93f);
        if (MN.sel < PRG.npal) { int i = MN.sel; float y = ly + 84 * ECH; texte("Récompense :", dx, y, 22 * ECH, C4(0x8a5a2b, 1)); y += 44 * ECH;
            if (PRG.pal[i].recompense[0]) { char id[40]; int q = lireDon(PRG.pal[i].recompense, id, sizeof id); if (objetDe(id)) { snprintf(b, sizeof b, "%d x %s", q, objetNom(id)); y = pageLigneIco(id, b, y, 0x5b3a29); } }
            if (PRG.pal[i].argent > 0) { snprintf(b, sizeof b, "%d pièces", PRG.pal[i].argent); y = pageLigneIco("ui:piece", b, y, 0x5b3a29); }
            if (PRG.pal[i].titre[0]) { snprintf(b, sizeof b, "Le titre « %s »", PRG.pal[i].titre); pageLigneIco("ui:titres", b, y, 0x5b3a29); } }
        if (!TACTILE) texteBloc("Missions, médailles, quêtes et combats donnent des points. Les paliers repartent à zéro chaque mois.", dx, ly + 330 * ECH, dw, 19 * ECH, C4(0x6c7f5f, 1));
        aide("A : prendre    B : retour");
        return 1;
    }
    if (MN.page == PG_TITRES) {
        cadre("Titres");
        const char *L[64]; int n = titresListe(L, 64) + 1;
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k; const char *t = i == 0 ? "Aucun titre" : L[i - 1];
            int porte = i == 0 ? !P.titre[0] : !strcmp(P.titre, t); ligneListe(k, i == MN.sel, t, porte ? "porté" : ""); }
        texteBloc(n == 1 ? "Gagne des titres avec les médailles, la Ligue ou le carnet de saison." : "Ton titre s'affiche au-dessus de ton nom, chez les autres joueurs.", dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1));
        aide("A : porter ce titre    B : retour");
        return 1;
    }
    return -1;
}
