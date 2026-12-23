/* boutiques.h (inclus plus loin) : les Jetons d'Exploit gagnés aux missions du jour, au raid et aux gardiens de la tour */
static void jetonsGagner(int n, char *msg, size_t cap); static int btqJetons(int quoi); static const char *btqJetonId(void);
#define BTQ_JMISSION() btqJetons(0)
#define BTQ_JRAID() btqJetons(1)
#define BTQ_JTOUR() btqJetons(2)
#define BTQ_JETON() btqJetonId()
/* succes.h — les compteurs, les missions du jour et de la semaine, les médailles (zone 1, étape 5), comme Animone 2D
   (quetes.h « les compteurs », missions.h, succes.h) :
   - les compteurs : P.st (attraper, vaincre, récolter, pêcher, cuisiner, marcher, câlin, jouer, fabriquer : missionEvent) et
     P.cpt (tous les autres, compter(« miner », 1)…) ; cptVal() les lit (les mêmes noms qu'Animone 2D : CPT_NOMS) ;
   - les missions (contenu/missions.json, copié par tools/copier_histoire.py) : le tableau de Bourg-Trèfle (objet « missions »
     des cartes, HB_MISSIONS) propose chaque jour 3 missions et chaque semaine 3 plus longues ; on y prend la récompense ;
   - les médailles (contenu/succes.json) : vérifiées chaque seconde dans le monde (succesVerifier) ; récompense, pièces, titre.
     Menu → Vie au village → Médailles. Une médaille peut donner une tenue (« tenue », apparence.h : la garde-robe).
   Sauvegarde : « stats », « compteurs », « missions », « titre », comme Animone 2D. */
#pragma once

static const char *MI_NOMS[MI_N] = {"attraper", "vaincre", "recolter", "pecher", "cuisiner", "marcher", "calin", "jouer", "fabriquer"};
#define MI_CPT 100           /* sorte « compteur » : la cible est le nom d'un compteur (compter()) */

/* ---------------------------------------------------------------- les compteurs */
static void missionCompteur(const char *quoi, int n);
static void compter(const char *quoi, int n) {
    if (n > 0) q3Fait(quoi, NULL);        /* une étape de quête « faire » (quetes3d.h) */
    if (n > 0) missionCompteur(quoi, n);
    for (int i = 0; i < P.ncpt; i++) if (!strcmp(P.cpt[i].id, quoi)) { P.cpt[i].n += n; return; }
    if (P.ncpt < 96) { snprintf(P.cpt[P.ncpt].id, sizeof P.cpt[0].id, "%s", quoi); P.cpt[P.ncpt++].n = n; }
}
static int nbAttrapesTous(void) { int n = 0; for (int i = 0; i < NESP; i++) n += P.attrapes[i] != 0; return n; }
static int nbVusTous(void) { int n = 0; for (int i = 0; i < NESP; i++) n += P.vus[i] != 0; return n; }
static int cptVal(const char *quoi) {
    for (int k = 0; k < MI_N; k++) if (!strcmp(quoi, MI_NOMS[k])) return P.st[k];
    if (!strcmp(quoi, "missions")) return P.misReussies;
    if (!strcmp(quoi, "terrain")) return P.terrain > 0;                       /* ce qui se lit dans la partie (comme Animone 2D) */
    if (!strcmp(quoi, "champs")) return P.terrain > 0 ? mesChamps() : 0;
    if (!strcmp(quoi, "ranch") || !strcmp(quoi, "enclos")) { int v = quoi[0] == 'r' ? 1 : 2, n = 0; for (int i = 0; i < P.nres; i++) if (P.reserve[i].ranch == v) n++; return n; }
    if (!strcmp(quoi, "equipe")) return P.n;
    for (int i = 0; i < P.ncpt; i++) if (!strcmp(P.cpt[i].id, quoi)) return P.cpt[i].n;
    return 0;
}

/* ---------------------------------------------------------------- les missions */
#define MAXMODELES 80
typedef struct { char id[28], texte[100], cible[28], recompense[40]; int sorte, min, max, argent, semaine; } MisModele;
static MisModele MOD[MAXMODELES]; static int nmod = -1;
static void modelesCharger(void) {
    if (nmod >= 0) return;
    nmod = 0;
    cJSON *j = lireJSON("missions.json"); if (!j) return;
    cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "missions")) if (nmod < MAXMODELES) {
        MisModele *m = &MOD[nmod]; memset(m, 0, sizeof *m);
        snprintf(m->id, sizeof m->id, "%s", jstr(it, "id", "")); snprintf(m->texte, sizeof m->texte, "%s", jstr(it, "texte", ""));
        snprintf(m->cible, sizeof m->cible, "%s", jstr(it, "cible", "")); snprintf(m->recompense, sizeof m->recompense, "%s", jstr(it, "recompense", ""));
        m->sorte = -1; for (int k = 0; k < MI_N; k++) if (!strcmp(jstr(it, "sorte", ""), MI_NOMS[k])) m->sorte = k;
        if (!strcmp(jstr(it, "sorte", ""), "compteur") && m->cible[0]) m->sorte = MI_CPT;
        m->min = (int)jnum(it, "min", 1); m->max = (int)jnum(it, "max", m->min); if (m->min < 1) m->min = 1; if (m->max < m->min) m->max = m->min;
        m->argent = (int)jnum(it, "argent", 0); { cJSON *sm = cJSON_GetObjectItem(it, "semaine"); m->semaine = cJSON_IsTrue(sm) || (cJSON_IsNumber(sm) && sm->valueint); }
        if (m->id[0] && m->sorte >= 0) nmod++;
    }
    cJSON_Delete(j);
}
static int modeleDe(const char *id) { modelesCharger(); for (int i = 0; i < nmod; i++) if (!strcmp(MOD[i].id, id)) return i; return -1; }
static int jourNo(void) { time_t t = time(NULL); struct tm *tm = localtime(&t); return (tm->tm_year + 1900) * 1000 + tm->tm_yday; }
static int semaineNo(void) { return (int)((time(NULL) / 86400 + 3) / 7); }      /* les semaines commencent le lundi */
/* tire n missions parmi celles du jour (semaine = 0) ou de la semaine (1), toujours les mêmes pour ce jour */
static int missionsTirer(MisSlot *L, int max, int quand, int semaine) {
    int cand[MAXMODELES], nc = 0; for (int i = 0; i < nmod; i++) if (MOD[i].semaine == semaine) cand[nc++] = i;
    unsigned h = (unsigned)quand * 2654435761u + (unsigned)semaine * 977u;
    int pris[MAXMODELES] = {0}, n = 0;
    for (int k = 0; k < max && k < nc; k++) {
        int c; do { h = h * 1103515245u + 12345u; c = (int)((h >> 8) % (unsigned)nc); } while (pris[c]);
        pris[c] = 1; h = h * 1103515245u + 12345u; int i = cand[c];
        snprintf(L[k].id, sizeof L[k].id, "%s", MOD[i].id); L[k].but = MOD[i].min + (int)((h >> 8) % (unsigned)(MOD[i].max - MOD[i].min + 1));
        L[k].prog = 0; L[k].fait = 0; n++;
    }
    return n;
}
static void missionsDuJour(void) {
    modelesCharger(); if (!nmod) return;
    int j = jourNo(); if (P.misJour != j) { P.misJour = j; P.nmis = missionsTirer(P.mis, 3, j, 0); }
    int s = semaineNo(); if (P.misSem != s) { P.misSem = s; P.nmisS = missionsTirer(P.misS, 3, s, 1); }
}
static void missionTexteL(const MisSlot *ms, char *out, size_t n) {
    int m = modeleDe(ms->id); if (m < 0) { snprintf(out, n, "?"); return; }
    char cible[48] = ""; const char *c = MOD[m].cible;
    if (c[0] && MOD[m].sorte != MI_CPT) { int t = typeIdx(c); snprintf(cible, sizeof cible, "%s", t >= 0 ? TYPES[t].nom : objetDe(c) ? objetNom(c) : c); }
    size_t l = 0; out[0] = 0;
    for (const char *p = MOD[m].texte; *p && l < n - 1; ) {
        if (!strncmp(p, "{n}", 3)) { l += (size_t)snprintf(out + l, n - l, "%d", ms->but); p += 3; }
        else if (!strncmp(p, "{cible}", 7)) { l += (size_t)snprintf(out + l, n - l, "%s", cible); p += 7; }
        else { out[l++] = *p++; out[l] = 0; }
    }
}
static void missionAvance(MisSlot *L, int nl, int sorte, const char *quoi, int n, int semaine) {
    for (int k = 0; k < nl; k++) {
        int m = modeleDe(L[k].id); if (m < 0 || MOD[m].sorte != sorte || L[k].prog >= L[k].but) continue;
        if (sorte == MI_CPT) { if (!quoi || strcmp(quoi, MOD[m].cible)) continue; }
        else if (MOD[m].cible[0] && (!quoi || !strstr(quoi, MOD[m].cible))) continue;
        L[k].prog += n; if (L[k].prog >= L[k].but) { L[k].prog = L[k].but;
            infoBreve(semaine ? "Mission de la semaine réussie ! Va chercher ta récompense au tableau." : "Mission du jour réussie ! Va chercher ta récompense au tableau."); }
    }
}
/* quelque chose s'est passé (quoi : les types de l'Animone, l'objet…) : les compteurs et les missions avancent */
static void missionEvent(int sorte, const char *quoi, int n) {
    if (sorte >= 0 && sorte < MI_N) P.st[sorte] += n;
    if (sorte == MI_VAINCRE) saisonGagner("vaincre", n); else if (sorte == MI_ATTRAPER) saisonGagner("attraper", n);   /* le carnet de saison (progression.h) */
    if (sorte != MI_VAINCRE && sorte != MI_ATTRAPER && sorte >= 0 && sorte < MI_N) { static const char *N[MI_N] = {"", "", "recolter", "pecher", "cuisiner", "marcher", "calin", "jouer", "fabriquer"}; q3Fait(N[sorte], NULL); }
    missionsDuJour();
    missionAvance(P.mis, P.nmis, sorte, quoi, n, 0);
    missionAvance(P.misS, P.nmisS, sorte, quoi, n, 1);
}
static void missionCompteur(const char *quoi, int n) { if (nmod == 0) return; missionAvance(P.mis, P.nmis, MI_CPT, quoi, n, 0); missionAvance(P.misS, P.nmisS, MI_CPT, quoi, n, 1); }
/* les types d'un Animone, en texte (« feuille,douceur »), pour les missions « attraper un Animone Feuille » */
static void missionTypes(int esp, char *out, size_t n) {
    out[0] = 0; for (int t = 0; t < ESP[esp].ntypes; t++) { size_t l = strlen(out); snprintf(out + l, n - l, "%s%s", t ? "," : "", ESP[esp].types[t]); }
}
static void missionAttraper(int esp) { char t[60]; missionTypes(esp, t, sizeof t); missionEvent(MI_ATTRAPER, t, 1); }
static void missionVaincre(int esp) { char t[60]; missionTypes(esp, t, sizeof t); missionEvent(MI_VAINCRE, t, 1); }

/* ---- le tableau des missions : deux onglets, « Du jour » et « De la semaine » (la toile de minijeux.h) */
static struct { int ouvert, sel, ong; char msg[160]; } MIS;
static int missionsActif(void) { return MIS.ouvert; }
static MisSlot *misListe(int *n) { if (MIS.ong) { *n = P.nmisS; return P.misS; } *n = P.nmis; return P.mis; }
static void missionsOuvrir(void) {
    compter("ouvrir-missions", 1);
    missionsDuJour();
    if (!P.nmis && !P.nmisS) { dire("Le tableau des missions est vide pour l'instant."); return; }
    MIS.sel = 0; MIS.ong = P.nmis ? 0 : 1; MIS.msg[0] = 0; MIS.ouvert = 1;
}
static void missionRecompense(int k) {
    int nl; MisSlot *L = misListe(&nl); if (k < 0 || k >= nl) return;
    int m = modeleDe(L[k].id); if (m < 0) return;
    if (L[k].fait) { snprintf(MIS.msg, sizeof MIS.msg, MIS.ong ? "Tu as déjà reçu cette récompense. Reviens la semaine prochaine !" : "Tu as déjà reçu cette récompense. Reviens demain !"); return; }
    if (L[k].prog < L[k].but) { snprintf(MIS.msg, sizeof MIS.msg, "Pas encore : %d / %d.", L[k].prog, L[k].but); return; }
    L[k].fait = 1; size_t l = (size_t)snprintf(MIS.msg, sizeof MIS.msg, "Bravo ! ");
    if (MOD[m].recompense[0]) { char id[40]; int q = lireDon(MOD[m].recompense, id, sizeof id); if (objetDe(id)) { sacAjouter(id, q); l += (size_t)snprintf(MIS.msg + l, sizeof MIS.msg - l, "%d x %s ", q, objetNom(id)); } }
    if (MOD[m].argent > 0) { P.argent += MOD[m].argent; snprintf(MIS.msg + l, sizeof MIS.msg - l, "%s%d pièces", MOD[m].recompense[0] ? "et " : "", MOD[m].argent); }
    jetonsGagner(BTQ_JMISSION(), MIS.msg, sizeof MIS.msg);      /* des Jetons d'Exploit (boutiques.h) */
    P.misReussies++; saisonGagner(MIS.ong ? "semaine" : "mission", 1); compter(MIS.ong ? "missions-semaine" : "missions-jour", 1);
    sauvegarder();
}
static float misCarteY(int k) { return 170.f + k * 130; }
static int missionsMaj(void) {
    if (!MIS.ouvert) return 0;
    mjToile(); M.vitesse = 0;
    float px = (VW - 820) / 2.f;
    if (IN.gauche || IN.droite || vTouche(px + 230, 104, 170, 46) || vTouche(px + 420, 104, 170, 46)) {
        int t = IN.gauche || IN.droite ? !MIS.ong : vTouche(px + 230, 104, 170, 46) ? 0 : 1;
        if (t != MIS.ong) { MIS.ong = t; MIS.sel = 0; MIS.msg[0] = 0; } return 1; }
    int nl; misListe(&nl);
    if (nl) { if (IN.haut) MIS.sel = (MIS.sel + nl - 1) % nl; if (IN.bas) MIS.sel = (MIS.sel + 1) % nl; }
    int pick = IN.a && nl ? MIS.sel : -1;
    for (int k = 0; k < nl; k++) if (vTouche(px + 24, misCarteY(k), 772, 116)) { if (MIS.sel == k || TACTILE) pick = k; MIS.sel = k; }
    if (pick >= 0) missionRecompense(pick);
    if (IN.b || vTouche(px + 24, VH - 96, 200, 64)) MIS.ouvert = 0;
    return 1;
}
static void missionsDessiner2D(void) {
    if (!MIS.ouvert) return;
    mjToile(); fin2D(); rect(0, 0, ECR_L, ECR_H, C4(0x281432, .45f));
    float px = (VW - 820) / 2.f; char b[160];
    vRectR(px - 6, 20, 832, VH - 36, 30, C4(0x8a5a32, 1)); vRectR(px, 26, 820, VH - 48, 26, C4(0xf6e2bf, 1));
    vTexte(MIS.ong ? "Missions de la semaine" : "Missions du jour", VW / 2, 70, 32, 0x2b2236);
    vBouton("Du jour", px + 230, 104, 170, 46, 0, MIS.ong == 0 ? 0xffd84a : 0xfff6e6);
    vBouton("Semaine", px + 420, 104, 170, 46, 0, MIS.ong == 1 ? 0xffd84a : 0xfff6e6);
    int nl; MisSlot *L = misListe(&nl);
    if (!nl) vTexte("Pas de mission ici pour l'instant.", VW / 2, 300, 22, 0x2b2236);
    for (int k = 0; k < nl; k++) {
        int m = modeleDe(L[k].id); float x = px + 24, y = misCarteY(k); int f = k == MIS.sel && !TACTILE, fini = L[k].prog >= L[k].but;
        vRectR(x - 3, y - 3, 778, 122, 18, C4(f ? 0xe8642c : 0x8a5a32, 1)); vRectR(x, y, 772, 116, 16, C4(L[k].fait ? 0xe6f4e6 : 0xfffaf0, 1));
        vRect(x + 380, y - 10, 14, 22, C4(MIS.ong ? 0x5a8ae8 : 0xe8506a, 1));           /* la punaise */
        missionTexteL(&L[k], b, sizeof b); texte(b, vx(x + 24), vy(y + 14), 23 * MJK, C4(0x2b2236, 1));
        float bw = 420; vRectR(x + 24, y + 62, bw, 24, 11, C4(0xd9d3c5, 1));
        if (L[k].but > 0) vRectR(x + 24, y + 62, fmaxf(22, bw * L[k].prog / L[k].but), 24, 11, C4(fini ? 0x7ed6a0 : 0xffd84a, 1));
        snprintf(b, sizeof b, "%d / %d", L[k].prog, L[k].but); vTexte(b, x + 24 + bw / 2, y + 74, 16, 0x2b2236);
        if (m >= 0) { char r[100] = ""; size_t l = 0;
            if (MOD[m].recompense[0]) { char id[40]; int q = lireDon(MOD[m].recompense, id, sizeof id); if (objetDe(id)) { l += (size_t)snprintf(r + l, sizeof r - l, "%d x %s", q, objetNom(id)); iconeObjet(id, vx(x + 496), vy(y + 32), 52 * MJK, 1); } }
            else if (MOD[m].argent > 0) uiIco("piece", vx(x + 496), vy(y + 32), 52 * MJK, 1);
            if (MOD[m].argent > 0) snprintf(r + l, sizeof r - l, "%s%d pièces", l ? " + " : "", MOD[m].argent);
            texte(r, vx(x + 470), vy(y + 64), 17 * MJK, C4(0x6d6077, 1)); }
        if (L[k].fait) vTexte("Reçue !", x + 700, y + 30, 20, 0x3d9a5a);
        else if (fini) { vRectR(x + 610, y + 12, 140, 38, 14, C4(0x7ed6a0, 1)); vTexte("Récompense !", x + 680, y + 31, 17, 0x2b2236); }
    }
    if (MIS.msg[0]) vTexte(MIS.msg, VW / 2 + 60, VH - 64, 20, 0x2b2236);
    vBouton("Retour", px + 24, VH - 96, 200, 64, 0, 0xd9d3c5);
}
/* le tableau sur la carte : un panneau de bois avec des feuilles épinglées, et un « ! » quand une récompense attend */
static Mesh TABLEAU_M;
static void missionsDessinerObjet(Habitant *h, V3 p) {
    if (!TABLEAU_M.n) { Constr c = {0};
        cBoite(&c, transfo(v3(-.42f, .55f, 0), v3(0, 0, 0), v3(.05f, .55f, .05f)), couleurHex("#6e4526"), 0);
        cBoite(&c, transfo(v3(.42f, .55f, 0), v3(0, 0, 0), v3(.05f, .55f, .05f)), couleurHex("#6e4526"), 0);
        cBoite(&c, transfo(v3(0, 1.2f, 0), v3(0, 0, 0), v3(.55f, .4f, .04f)), couleurHex("#b67b48"), 0);
        static const float F[3][2] = {{-.32f, 1.25f}, {0, 1.18f}, {.3f, 1.27f}};
        for (int i = 0; i < 3; i++) { cBoite(&c, transfo(v3(F[i][0], F[i][1], .05f), v3(0, 0, i * 4 - 4.f), v3(.12f, .15f, .01f)), couleurHex("#fff6e6"), .2f);
            cSphere(&c, transfo(v3(F[i][0], F[i][1] + .13f, .07f), v3(0, 0, 0), v3(.025f, .025f, .025f)), couleurHex("#e8506a"), .3f, 6, 4); }
        TABLEAU_M = envoyer(&c); }
    dessinerM(&TABLEAU_M, m4mul(m4trans(p), m4rotY(h->angle)));
    missionsDuJour(); int attend = 0;
    for (int k = 0; k < P.nmis; k++) if (!P.mis[k].fait && P.mis[k].prog >= P.mis[k].but) attend = 1;
    for (int k = 0; k < P.nmisS; k++) if (!P.misS[k].fait && P.misS[k].prog >= P.misS[k].but) attend = 1;
    if (attend) {              /* un « ! » doré qui flotte au-dessus */
        static Mesh EXCL_M; if (!EXCL_M.n) { Constr c = {0};
            cBoite(&c, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(.06f, .16f, .06f)), couleurHex("#ffd84a"), .4f);
            cSphere(&c, transfo(v3(0, -.06f, 0), v3(0, 0, 0), v3(.065f, .065f, .065f)), couleurHex("#ffd84a"), .4f, 8, 6);
            EXCL_M = envoyer(&c); }
        dessinerM(&EXCL_M, m4mul(m4trans(vadd(p, v3(0, 1.95f + .08f * sinf(TEMPS * 4), 0))), m4rotY(TEMPS * 2)));
    }
}
/* le tableau bloque sa case (histoire.h, histoireCarte) */
static void missionsCarte(void) {
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_MISSIONS) continue;
        int x = (int)h->x, z = (int)h->z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; C.haut[z][x] = 16; }
        h->angle = 0; }
}

/* ---------------------------------------------------------------- les médailles */
enum { SU_PRIS = MI_N, SU_ZONES, SU_GARDIENS, SU_MISSIONS, SU_NIVEAU, SU_DRAPEAU, SU_COMPTEUR, SU_BADGES, SU_VUS, SU_ARGENT, SU_N };
static const char *SU_NOMS[SU_N] = {"attraper", "vaincre", "recolter", "pecher", "cuisiner", "marcher", "calin", "jouer", "fabriquer", "pris", "zones", "gardiens", "missions", "niveau", "drapeau", "compteur", "badges", "vus", "argent"};
#define MAXSUCCES 80
typedef struct { char id[28], nom[40], desc[100], cible[40], recompense[40], titre[40], tenue[40]; int sorte, but, argent; } Succes;   /* tenue : « chapeau:Couronne » (apparence.h) */
static Succes SU[MAXSUCCES]; static int nsu = -1;
static void succesCharger(void) {
    if (nsu >= 0) return;
    nsu = 0; cJSON *j = lireJSON("succes.json"); if (!j) return;
    cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "succes")) if (nsu < MAXSUCCES) {
        Succes *s = &SU[nsu]; memset(s, 0, sizeof *s);
        snprintf(s->id, sizeof s->id, "%s", jstr(it, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        snprintf(s->desc, sizeof s->desc, "%s", jstr(it, "description", "")); snprintf(s->cible, sizeof s->cible, "%s", jstr(it, "cible", ""));
        snprintf(s->recompense, sizeof s->recompense, "%s", jstr(it, "recompense", "")); snprintf(s->titre, sizeof s->titre, "%s", jstr(it, "titre", "")); snprintf(s->tenue, sizeof s->tenue, "%s", jstr(it, "tenue", ""));
        s->sorte = -1; for (int k = 0; k < SU_N; k++) if (!strcmp(jstr(it, "sorte", ""), SU_NOMS[k])) s->sorte = k;
        s->but = (int)jnum(it, "but", 1); if (s->but < 1) s->but = 1; s->argent = (int)jnum(it, "argent", 0);
        if (s->id[0] && s->sorte >= 0) nsu++; }
    cJSON_Delete(j);
}
static int nbBadges(void);   /* histoire.h */
static int succesValeur(const Succes *s) {
    switch (s->sorte) {
    case SU_PRIS: return nbAttrapesTous();
    case SU_MISSIONS: return P.misReussies;
    case SU_ZONES: { int n = 0; for (int i = 0; i < P.ndrap; i++) if (!strncmp(P.drap[i], "zone-complete:", 14)) n++; return n; }
    case SU_GARDIENS: { int n = 0; for (int i = 0; i < P.ndrap; i++) if (!strncmp(P.drap[i], "gardien:", 8)) n++; return n; }
    case SU_NIVEAU: { int m = 0; for (int i = 0; i < P.n; i++) if (P.equipe[i].niv > m) m = P.equipe[i].niv; for (int i = 0; i < P.nres; i++) if (P.reserve[i].niv > m) m = P.reserve[i].niv; return m; }
    case SU_DRAPEAU: return aDrap(s->cible) ? s->but : 0;
    case SU_COMPTEUR: return cptVal(s->cible);
    case SU_BADGES: return nbBadges();
    case SU_VUS: return nbVusTous();
    case SU_ARGENT: return P.argent;
    default: return s->sorte >= 0 && s->sorte < MI_N ? P.st[s->sorte] : 0;
    }
}
static int succesObtenu(const Succes *s) { char k[48]; snprintf(k, sizeof k, "succes:%s", s->id); return aDrap(k); }
/* chaque seconde dans le monde : une médaille atteinte ? (une à la fois) */
static void succesVerifier(void) {
    static float t = 0; t += 1 / 60.f; if (t < 1) return; t = 0;
    succesCharger();
    for (int i = 0; i < nsu; i++) {
        Succes *s = &SU[i]; if (succesObtenu(s) || succesValeur(s) < s->but) continue;
        char k[48]; snprintf(k, sizeof k, "succes:%s", s->id); poserDrap(k);
        if (s->recompense[0]) { char id[40]; int q = lireDon(s->recompense, id, sizeof id); if (objetDe(id)) sacAjouter(id, q); }
        if (s->argent > 0) P.argent += s->argent;
        if (s->titre[0]) { char tt[64]; snprintf(tt, sizeof tt, "titre:%s", s->titre); poserDrap(tt); }
        int ti = s->tenue[0] ? apTenueDonner(s->tenue) : -1;       /* une tenue pour la garde-robe (apparence.h) */
        char b[200]; snprintf(b, sizeof b, s->titre[0] ? "Médaille « %s » ! Nouveau titre : %s" : "Médaille « %s » !", s->nom, s->titre);
        if (ti >= 0) snprintf(b + strlen(b), sizeof b - strlen(b), " Nouvelle tenue : %s", APP[ti].nom);
        saisonGagner("succes", 1); infoBreve(b); sauvegarder(); return;
    }
}
/* la page des médailles (Menu → Vie au village → Médailles) : une ligne par médaille, sa progression à droite */
static int succesLignes(void) { succesCharger(); return nsu; }
static void succesLigne(int i, char *nom, size_t nn, char *info, size_t ni) {
    Succes *s = &SU[i]; int v = succesValeur(s), ok = succesObtenu(s);
    snprintf(nom, nn, "%s", s->nom);
    if (ok) snprintf(info, ni, "obtenue"); else snprintf(info, ni, "%d / %d", v > s->but ? s->but : v, s->but);
}
static int succesNbObtenues(void) { succesCharger(); int n = 0; for (int i = 0; i < nsu; i++) n += succesObtenu(&SU[i]) != 0; return n; }
/* A sur une médaille obtenue qui donne un titre : on le prend (on le montre aux autres joueurs) ; encore A : on l'enlève */
static void succesChoisirTitre(int i) {
    succesCharger(); if (i < 0 || i >= nsu) return; Succes *s = &SU[i];
    if (!succesObtenu(s)) { snprintf(MN.msg, sizeof MN.msg, "Pas encore obtenue."); MN.msgT = 2; return; }
    if (!s->titre[0]) { snprintf(MN.msg, sizeof MN.msg, "Cette médaille ne donne pas de titre."); MN.msgT = 2; return; }
    if (!strcmp(P.titre, s->titre)) { P.titre[0] = 0; snprintf(MN.msg, sizeof MN.msg, "Titre enlevé."); }
    else { snprintf(P.titre, sizeof P.titre, "%s", s->titre); snprintf(MN.msg, sizeof MN.msg, "Nouveau titre : %s", s->titre); }
    MN.msgT = 2; sauvegarder();
}
static void succesAide(int i, char *b, size_t n) {
    Succes *s = &SU[i]; size_t l = (size_t)snprintf(b, n, "%s", s->desc);
    if (s->recompense[0]) { char id[40]; int q = lireDon(s->recompense, id, sizeof id); if (objetDe(id)) l += (size_t)snprintf(b + l, n - l, " Récompense : %d x %s.", q, objetNom(id)); }
    if (s->argent > 0) l += (size_t)snprintf(b + l, n - l, " %d pièces.", s->argent);
    if (s->titre[0]) l += (size_t)snprintf(b + l, n - l, " Titre : %s.", s->titre);
    { int ti = s->tenue[0] ? apTenueTrouver(s->tenue) : -1; if (ti >= 0 && l < n) snprintf(b + l, n - l, " Tenue : %s.", APP[ti].nom); }
}

/* ---------------------------------------------------------------- la sauvegarde (comme Animone 2D) */
static void succesSauver(cJSON *r) {
    cJSON *a = cJSON_AddArrayToObject(r, "stats"); for (int i = 0; i < MI_N; i++) cJSON_AddItemToArray(a, cJSON_CreateNumber(P.st[i]));
    { cJSON *c = cJSON_AddObjectToObject(r, "compteurs"); for (int i = 0; i < P.ncpt; i++) cJSON_AddNumberToObject(c, P.cpt[i].id, P.cpt[i].n); }
    { cJSON *mi = cJSON_AddObjectToObject(r, "missions"); cJSON_AddNumberToObject(mi, "jour", P.misJour); cJSON_AddNumberToObject(mi, "reussies", P.misReussies);
      cJSON *ml = cJSON_AddArrayToObject(mi, "liste");
      for (int i = 0; i < P.nmis; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", P.mis[i].id); cJSON_AddNumberToObject(o, "but", P.mis[i].but);
          cJSON_AddNumberToObject(o, "prog", P.mis[i].prog); cJSON_AddNumberToObject(o, "fait", P.mis[i].fait); cJSON_AddItemToArray(ml, o); }
      cJSON_AddNumberToObject(mi, "semaine", P.misSem); ml = cJSON_AddArrayToObject(mi, "listeS");
      for (int i = 0; i < P.nmisS; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", P.misS[i].id); cJSON_AddNumberToObject(o, "but", P.misS[i].but);
          cJSON_AddNumberToObject(o, "prog", P.misS[i].prog); cJSON_AddNumberToObject(o, "fait", P.misS[i].fait); cJSON_AddItemToArray(ml, o); } }
    if (P.titre[0]) cJSON_AddStringToObject(r, "titre", P.titre);
}
static void succesChargerPartie(cJSON *r) {
    cJSON *it;
    { int i = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "stats")) if (i < MI_N) P.st[i++] = it->valueint; }
    P.ncpt = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "compteurs")) if (cJSON_IsNumber(it) && it->string && P.ncpt < 96) {
        snprintf(P.cpt[P.ncpt].id, sizeof P.cpt[0].id, "%s", it->string); P.cpt[P.ncpt++].n = it->valueint; }
    cJSON *mi = cJSON_GetObjectItem(r, "missions");
    if (mi) { P.misJour = (int)jnum(mi, "jour", 0); P.misReussies = (int)jnum(mi, "reussies", 0); P.nmis = P.nmisS = 0;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(mi, "liste")) if (P.nmis < 3) { int k = P.nmis++; snprintf(P.mis[k].id, sizeof P.mis[k].id, "%s", jstr(it, "id", ""));
            P.mis[k].but = (int)jnum(it, "but", 1); P.mis[k].prog = (int)jnum(it, "prog", 0); P.mis[k].fait = (int)jnum(it, "fait", 0); }
        P.misSem = (int)jnum(mi, "semaine", 0);
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(mi, "listeS")) if (P.nmisS < 3) { int k = P.nmisS++; snprintf(P.misS[k].id, sizeof P.misS[k].id, "%s", jstr(it, "id", ""));
            P.misS[k].but = (int)jnum(it, "but", 1); P.misS[k].prog = (int)jnum(it, "prog", 0); P.misS[k].fait = (int)jnum(it, "fait", 0); } }
    snprintf(P.titre, sizeof P.titre, "%s", jstr(r, "titre", ""));
}
