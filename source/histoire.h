/* histoire.h — l'histoire de la Vallée (lot 2) : les dresseurs (combats, vue, revanche du « ! »), les répliques des habitants
   (le même JSON qu'Animone 2D : conditions, questions, actions), les quêtes et le carnet, les badges des arènes, les barrières,
   les interrupteurs, les plaques et les gardiens.
   Tout repose sur les drapeaux de la partie (jeu.h), avec les mêmes noms que dans Animone 2D. */
#pragma once

/* ---------------------------------------------------------------- les quêtes (contenu/quetes.json, copié par tools/copier_histoire.py) */
enum { QO_DRAPEAU, QO_OBJET, QO_ATTRAPER, QO_ESPECES };
typedef struct { int type, nombre; char id[48], texte[160], carte[40]; } EtapeQ;
typedef struct { char id[32], nom[64], desc[420], apres[32], recObjet[40], recDrap[48]; int recArgent, prendre, net; EtapeQ et[20]; } Quete;
static Quete *QU; static int NQU = -1;
typedef struct { char id[24], nom[32], ville[32]; int region; V3 couleur, couleur2; } Badge;
static Badge BADGES[24]; static int NBADGES;
static cJSON *OBJETS;

static void etapeLire(EtapeQ *e, cJSON *o, const char *carte) {
    const char *t = jstr(o, "type", "drapeau");
    e->type = !strcmp(t, "objet") ? QO_OBJET : !strcmp(t, "attraper") ? QO_ATTRAPER : !strcmp(t, "especes") ? QO_ESPECES : QO_DRAPEAU;
    snprintf(e->id, sizeof e->id, "%s", jstr(o, e->type == QO_OBJET ? "objet" : e->type == QO_ATTRAPER ? "espece" : "drapeau", ""));
    e->nombre = (int)jnum(o, "nombre", 1);
    snprintf(e->texte, sizeof e->texte, "%s", jstr(o, "texte", ""));
    snprintf(e->carte, sizeof e->carte, "%s", jstr(o, "carte", carte));
}
static void histoireCharger(void) {
    if (NQU >= 0) return;
    NQU = 0;
    cJSON *j = lireJSON("quetes.json"), *q;
    int n = cJSON_GetArraySize(cJSON_GetObjectItem(j, "quetes"));
    QU = (Quete *)calloc(n > 0 ? (size_t)n : 1, sizeof(Quete));
    cJSON_ArrayForEach(q, cJSON_GetObjectItem(j, "quetes")) {
        Quete *u = &QU[NQU++];
        snprintf(u->id, sizeof u->id, "%s", jstr(q, "id", "")); snprintf(u->nom, sizeof u->nom, "%s", jstr(q, "nom", u->id));
        snprintf(u->desc, sizeof u->desc, "%s", jstr(q, "description", "")); snprintf(u->apres, sizeof u->apres, "%s", jstr(q, "apres", ""));
        u->prendre = cJSON_IsTrue(cJSON_GetObjectItem(q, "prendre"));
        cJSON *r = cJSON_GetObjectItem(q, "recompense");
        snprintf(u->recObjet, sizeof u->recObjet, "%s", jstr(r, "objet", "")); snprintf(u->recDrap, sizeof u->recDrap, "%s", jstr(r, "drapeau", ""));
        u->recArgent = (int)jnum(r, "argent", 0);
        cJSON *e; cJSON_ArrayForEach(e, cJSON_GetObjectItem(q, "etapes")) if (u->net < 20) etapeLire(&u->et[u->net++], e, jstr(q, "carte", ""));
        if (!u->net && cJSON_GetObjectItem(q, "objectif")) etapeLire(&u->et[u->net++], cJSON_GetObjectItem(q, "objectif"), jstr(q, "carte", ""));
    }
    cJSON_Delete(j);
    j = lireJSON("badges.json");
    cJSON_ArrayForEach(q, cJSON_GetObjectItem(j, "badges")) if (NBADGES < 24) {
        Badge *b = &BADGES[NBADGES++];
        snprintf(b->id, sizeof b->id, "%s", jstr(q, "id", "")); snprintf(b->nom, sizeof b->nom, "%s", jstr(q, "nom", b->id));
        snprintf(b->ville, sizeof b->ville, "%s", jstr(q, "ville", "")); b->region = (int)jnum(q, "region", 1);
        b->couleur = couleurHex(jstr(q, "couleur", "#f2c53d")); b->couleur2 = couleurHex(jstr(q, "couleur2", "#ffffff"));
    }
    cJSON_Delete(j);
    OBJETS = lireJSON("objets.json");
}
static int queteIdx(const char *id) { histoireCharger(); for (int i = 0; i < NQU; i++) if (!strcmp(QU[i].id, id)) return i; return -1; }
static const char *objetNom(const char *id) {
    cJSON *o; cJSON_ArrayForEach(o, cJSON_GetObjectItem(OBJETS, "objets")) if (!strcmp(jstr(o, "id", ""), id)) return jstr(o, "nom", id);
    return id;
}
/* « bonbon-dore:3 » : l'objet et le nombre */
static int lireDon(const char *s, char *id, size_t cap) {
    snprintf(id, cap, "%s", s); char *p = strchr(id, ':'); int n = 1;
    if (p) { *p = 0; n = atoi(p + 1); }
    return n < 1 ? 1 : n;
}
static int nbAttrapes(void) { int n = 0; for (int i = 0; i < NESP; i++) n += P.attrapes[i] != 0; return n; }
static int queteAvance(const EtapeQ *e) {
    switch (e->type) {
    case QO_OBJET: return sacCompte(e->id);
    case QO_ATTRAPER: { int k = espIdx(e->id); return k >= 0 && P.attrapes[k]; }
    case QO_ESPECES: return nbAttrapes();
    default: return aDrap(e->id);
    }
}
static int queteBut(const EtapeQ *e) { return e->type == QO_OBJET || e->type == QO_ESPECES ? e->nombre : 1; }
static int queteEtape(const Quete *q) { for (int k = 0; k < q->net; k++) if (queteAvance(&q->et[k]) < queteBut(&q->et[k])) return k; return q->net; }
/* 0 pas encore commencée, 1 en cours, 2 tout est fait (il reste à la rendre), 3 finie — comme Animone 2D */
static int queteEtat(int i) {
    char k[64]; snprintf(k, sizeof k, "quete:%s:finie", QU[i].id); if (aDrap(k)) return 3;
    snprintf(k, sizeof k, "quete:%s", QU[i].id); if (!aDrap(k)) return 0;
    return queteEtape(&QU[i]) >= QU[i].net ? 2 : 1;
}
static int queteDispo(int i) { if (!QU[i].apres[0]) return 1; char k[64]; snprintf(k, sizeof k, "quete:%s:finie", QU[i].apres); return aDrap(k); }
static void queteTexteEtape(const Quete *q, int k, char *b, size_t n) {
    const EtapeQ *e = &q->et[k];
    if (e->texte[0]) snprintf(b, n, "%s", e->texte);
    else if (e->type == QO_OBJET) snprintf(b, n, "Avoir %d x %s (tu en as %d)", e->nombre, objetNom(e->id), sacCompte(e->id));
    else if (e->type == QO_ATTRAPER) { int s = espIdx(e->id); snprintf(b, n, "Attraper %s", s >= 0 ? ESP[s].nom : e->id); }
    else if (e->type == QO_ESPECES) snprintf(b, n, "%d Animones différents (tu en as %d)", e->nombre, nbAttrapes());
    else snprintf(b, n, "Voir ce que dit le carnet");
}
static void queteCommencer(int i) {
    char k[64]; snprintf(k, sizeof k, "quete:%s", QU[i].id);
    if (aDrap(k) || queteEtat(i) == 3) return;
    poserDrap(k);
    char b[160]; snprintf(b, sizeof b, "Nouvelle quête : %s ! Elle est notée dans ton carnet (menu).", QU[i].nom); dire(b);
}
static void donner(const char *id, int n) {
    char b[160]; sacAjouter(id, n);
    snprintf(b, sizeof b, n > 0 ? "Tu reçois %d x %s !" : "Tu donnes %d x %s.", n > 0 ? n : -n, objetNom(id)); dire(b);
}
static int queteFinir(int i) {
    Quete *q = &QU[i];
    if (queteEtat(i) != 2) return 0;
    if (q->prendre) for (int e = 0; e < q->net; e++) if (q->et[e].type == QO_OBJET) donner(q->et[e].id, -q->et[e].nombre);
    char k[64], b[160]; snprintf(k, sizeof k, "quete:%s", q->id); oterDrap(k);
    snprintf(k, sizeof k, "quete:%s:finie", q->id); poserDrap(k);
    snprintf(b, sizeof b, "Quête réussie : %s !", q->nom); dire(b);
    if (q->recObjet[0]) { char id[40]; int n = lireDon(q->recObjet, id, sizeof id); donner(id, n); }
    if (q->recArgent > 0) { P.argent += q->recArgent; snprintf(b, sizeof b, "Et %d pièces !", q->recArgent); dire(b); }
    if (q->recDrap[0]) poserDrap(q->recDrap);
    return 1;
}

/* ---------------------------------------------------------------- les badges */
static int badgeIdx(const char *drap) { histoireCharger(); if (strncmp(drap, "badge-", 6)) return -1; for (int i = 0; i < NBADGES; i++) if (!strcmp(BADGES[i].id, drap + 6)) return i; return -1; }
/* à chaque badge, « badges-r<région>-<n> » pour n = 1 au nombre de badges de la région (la Porte de la Ligue attend « badges-r1-5 ») */
static void badgesCompter(const char *d) {
    int b = badgeIdx(d); if (b < 0) return;
    int n = 0; char k[48];
    for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == BADGES[b].region) { snprintf(k, sizeof k, "badge-%s", BADGES[i].id); n += aDrap(k); }
    for (int i = 1; i <= n; i++) { snprintf(k, sizeof k, "badges-r%d-%d", BADGES[b].region, i); if (!aDrap(k) && P.ndrap < MAX_DRAP) snprintf(P.drap[P.ndrap++], 48, "%s", k); }
}
static int nbBadges(void) { histoireCharger(); int n = 0; char k[48]; for (int i = 0; i < NBADGES; i++) { snprintf(k, sizeof k, "badge-%s", BADGES[i].id); n += aDrap(k); } return n; }

/* ---------------------------------------------------------------- la conversation en cours */
static struct {
    cJSON *racine; int qui;                       /* les répliques lues, et l'habitant (index dans C.pnj) */
    const cJSON *noeud;                           /* une question à l'écran (sinon NULL) */
    int nrep, idx[4], sel;
    const cJSON *actions, *suite;                 /* après « dit » : les actions d'une réponse, puis sa suite */
    const cJSON *finale;                          /* une action qui change d'écran (combat, aller), jouée à la fin */
    int cible; char carteCible[40];               /* l'habitant qu'on affronte (dresseur, gardien, combat d'une réplique) */
    char drapCombat[96]; int argentCombat;
    int approche; float approcheT;                /* un dresseur qui a vu le joueur : « ! », puis il vient lui parler */
    int carnet, carnetSel;
    int marque[MAX_PNJ];                          /* au-dessus d'un habitant : 1 une quête à prendre, 2 une quête à rendre */
} H = {.approche = -1};
static int VUE_DRESSEURS = 1;                     /* les dresseurs qui regardent le chemin (l'autotest les endort, sauf à son étape) */

static void conversationFin(void) {
    if (H.racine) { cJSON_Delete(H.racine); H.racine = NULL; }
    H.noeud = NULL; H.actions = H.suite = H.finale = NULL;
    histoireCarte();
}
static int condRepl(const cJSON *si) {
    if (!cJSON_IsObject(si)) return 1;
    cJSON *s = (cJSON *)si; const char *t = jstr(s, "type", "toujours");
    if (!strcmp(t, "drapeau")) return aDrap(jstr(s, "drapeau", ""));
    if (!strcmp(t, "pasdrapeau")) return !aDrap(jstr(s, "drapeau", ""));
    if (!strcmp(t, "objet")) return sacCompte(jstr(s, "objet", "")) >= (int)jnum(s, "nombre", 1);
    if (!strcmp(t, "quete")) {
        int q = queteIdx(jstr(s, "quete", "")); if (q < 0) return 0;
        const char *e = jstr(s, "etat", "nouvelle"); int st = queteEtat(q);
        if (!strcmp(e, "etape")) return st == 1 && queteEtape(&QU[q]) == (int)jnum(s, "etape", 1) - 1;
        return !strcmp(e, "nouvelle") ? st == 0 && queteDispo(q) : !strcmp(e, "encours") ? st == 1 : !strcmp(e, "prete") ? st == 2 : !strcmp(e, "finie") ? st == 3 : 0;
    }
    if (!strcmp(t, "nuit")) return 0;                 /* pas encore de nuit en 3D */
    return !strcmp(t, "toujours") || !strcmp(t, "jour");
}
static const cJSON *repliqueChoisie(const cJSON *r) {
    const cJSON *n; cJSON_ArrayForEach(n, r) if (condRepl(cJSON_GetObjectItem(n, "si"))) return n;
    return NULL;
}
static int carteExiste(const char *id) { char n[80]; snprintf(n, sizeof n, "cartes/%s.json", id); char *t = lireContenu(n, NULL); if (!t) return 0; free(t); return 1; }
static void actionsJouer(const cJSON *acts) {
    const cJSON *a; char b[200];
    cJSON_ArrayForEach(a, acts) {
        cJSON *x = (cJSON *)a; const char *t = jstr(x, "type", "");
        if (!strcmp(t, "payer")) {
            int n = (int)jnum(x, "nombre", 0);
            if (P.argent < n) { dire(jstr(x, "refus", "Tu n'as pas assez de pièces...")); break; }
            P.argent -= n; if (n > 0) { snprintf(b, sizeof b, "Tu paies %d pièces.", n); dire(b); }
        } else if (!strcmp(t, "drapeau")) poserDrap(jstr(x, "drapeau", ""));
        else if (!strcmp(t, "enlever")) oterDrap(jstr(x, "drapeau", ""));
        else if (!strcmp(t, "donner")) donner(jstr(x, "objet", ""), (int)jnum(x, "nombre", 1));
        else if (!strcmp(t, "prendre")) { const char *id = jstr(x, "objet", ""); int n = (int)jnum(x, "nombre", 1); if (sacCompte(id) < n) n = sacCompte(id); if (n > 0) donner(id, -n); }
        else if (!strcmp(t, "argent")) {
            int n = (int)jnum(x, "nombre", 0); if (n < 0 && P.argent < -n) n = -P.argent;
            P.argent += n; if (n) { snprintf(b, sizeof b, n > 0 ? "Tu reçois %d pièces !" : "Tu donnes %d pièces.", n > 0 ? n : -n); dire(b); }
        } else if (!strcmp(t, "soigner")) { soignerEquipe(); dire("Tes Animones sont en pleine forme !"); }
        else if (!strcmp(t, "quete")) { int q = queteIdx(jstr(x, "quete", "")); if (q >= 0) queteCommencer(q); }
        else if (!strcmp(t, "finir")) { int q = queteIdx(jstr(x, "quete", "")); if (q >= 0) queteFinir(q); }
        else if (!strcmp(t, "animone")) {
            int e = espIdx(jstr(x, "espece", "")), n = (int)jnum(x, "niveau", 5); if (e < 0 || P.n >= 6) continue;
            P.equipe[P.n++] = nouveauMon(e, n < 1 ? 1 : n > 100 ? 100 : n); P.attrapes[e] = P.vus[e] = 1;
            snprintf(b, sizeof b, "%s rejoint ton équipe !", ESP[e].nom); dire(b);
        } else if (!strcmp(t, "combat") || !strcmp(t, "aller")) H.finale = a;
    }
}
static void lancerFinale(void);
static void replNoeud(const cJSON *n);
static void replApresSuite(void) {
    const cJSON *s = H.suite; H.suite = NULL;
    if (s && cJSON_IsObject(s) && !H.finale) { replNoeud(s); return; }
    if (H.finale) { lancerFinale(); return; }
    conversationFin();
}
static void replApresTexte(void) {            /* après le texte : les actions, et ce qu'elles ont donné */
    M.nlignes = 0; M.ligne = 0;
    actionsJouer(H.actions); H.actions = NULL;
    if (M.nlignes) M.apresLignes = replApresSuite; else replApresSuite();
}
static void replPoser(void);
/* une réplique : son texte, puis sa question (et ses réponses), ou ses actions */
static void replNoeud(const cJSON *n) {
    Habitant *h = &C.pnj[H.qui];
    M.nlignes = 0; M.ligne = 0;
    direTexte(h->nom, jstr((cJSON *)n, "texte", ""));
    if (cJSON_GetObjectItem(n, "question")) { H.noeud = n; if (M.nlignes) M.apresLignes = replPoser; else replPoser(); return; }
    H.actions = cJSON_GetObjectItem(n, "actions"); H.suite = NULL;
    if (M.nlignes) M.apresLignes = replApresTexte; else replApresTexte();
}
static void replPoser(void) {                 /* la question : les réponses dont la condition est vraie (4 au plus) */
    H.nrep = 0; H.sel = 0; int i = 0; const cJSON *r;
    cJSON_ArrayForEach(r, cJSON_GetObjectItem(H.noeud, "reponses")) { if (H.nrep < 4 && condRepl(cJSON_GetObjectItem(r, "si"))) H.idx[H.nrep++] = i; i++; }
    if (!H.nrep) { H.noeud = NULL; conversationFin(); }
}
static void replChoisir(int i) {
    const cJSON *r = cJSON_GetArrayItem(cJSON_GetObjectItem(H.noeud, "reponses"), H.idx[i]);
    H.noeud = NULL; H.actions = cJSON_GetObjectItem(r, "actions"); H.suite = cJSON_GetObjectItem(r, "suite");
    M.nlignes = 0; M.ligne = 0;
    const char *dit = jstr((cJSON *)r, "dit", "");
    if (dit[0]) { direTexte(C.pnj[H.qui].nom, dit); M.apresLignes = replApresTexte; } else replApresTexte();
}

/* ---------------------------------------------------------------- les combats de l'histoire */
static void cleDresseur(const Habitant *h, char *k, size_t n) { snprintf(k, n, "dresseur:%s:%d", C.id, h->id); }
static void finCombatHistoire(int issue) {
    if (issue != 1 && issue != 4) return;             /* perdu ou fui : rien ne change, on peut revenir */
    Habitant *h = strcmp(H.carteCible, C.id) || H.cible < 0 || H.cible >= C.npnj ? NULL : &C.pnj[H.cible];
    M.nlignes = 0; M.ligne = 0; char b[200];
    if (h && h->sorte == HB_DRESSEUR && !H.drapCombat[0]) {   /* un dresseur de la carte */
        char k[80]; cleDresseur(h, k, sizeof k); poserDrap(k);
        for (int i = 0; i < h->nvaincu; i++) { snprintf(b, sizeof b, "%s : %s", h->nom, h->vaincu[i]); dire(b); }
        if (h->drapeau[0]) {
            poserDrap(h->drapeau);
            int bg = badgeIdx(h->drapeau);
            if (bg >= 0) { snprintf(b, sizeof b, "Tu reçois le %s ! (%d badge%s)", BADGES[bg].nom, nbBadges(), nbBadges() > 1 ? "s" : ""); dire(b); }
        }
    } else if (h && h->sorte == HB_ANIMONE) {          /* un gardien (ou un Animone caché) : il ne revient pas */
        char k[80]; snprintf(k, sizeof k, "animone:%s:%d", C.id, h->id); poserDrap(h->drapeau[0] ? h->drapeau : k);
        if (h->gardien) {
            snprintf(b, sizeof b, issue == 4 ? "Le gardien %s t'a rejoint !" : "Le gardien %s s'incline et retourne dans la nature.", ESP[h->esp].nom); dire(b);
            if (h->donne[0]) { char id[40]; int n = lireDon(h->donne, id, sizeof id); donner(id, n); }
            if (h->argent > 0) { P.argent += h->argent; snprintf(b, sizeof b, "Et %d pièces !", h->argent); dire(b); }
        }
    } else if (H.drapCombat[0]) poserDrap(H.drapCombat);   /* un combat lancé par une réplique (le Baron Ronchon) */
    H.drapCombat[0] = 0;
    histoireCarte();
}
static int combatHistoire(Habitant *h, const char *equipe, int argent) {
    if (premierDebout() < 0) { M.nlignes = 0; dire("Tes Animones sont trop fatigués pour se battre. Va les soigner !"); return 0; }
    H.cible = (int)(h - C.pnj); snprintf(H.carteCible, sizeof H.carteCible, "%s", C.id);
    if (h->sorte == HB_ANIMONE) { combatDemarrer(h->esp, h->niv); if (h->gardien) B.sauvage.pv = B.sauvage.pvmax; }
    else if (!combatDresseur(h->nom, equipe, argent)) return 0;
    B.apres = finCombatHistoire; M.versCombat = 1; M.fondu = 0; M.flash = 0.6f;
    return 1;
}
static void lancerCombatCible(void) {
    Habitant *h = &C.pnj[H.cible];
    H.drapCombat[0] = 0;
    combatHistoire(h, h->equipe, h->argent);
}
static void lancerFinale(void) {
    cJSON *a = (cJSON *)H.finale; H.finale = NULL;
    const char *t = jstr(a, "type", "");
    if (!strcmp(t, "combat")) {
        Habitant *h = &C.pnj[H.qui];
        snprintf(H.drapCombat, sizeof H.drapCombat, "%s", jstr(a, "drapeau", "")); if (!H.drapCombat[0]) snprintf(H.drapCombat, sizeof H.drapCombat, "combat:%s:%d", C.id, h->id);
        char eq[220]; snprintf(eq, sizeof eq, "%s", jstr(a, "equipe", ""));
        int arg = (int)jnum(a, "argent", 0);
        conversationFin();
        if (!combatHistoire(h, eq, arg)) H.drapCombat[0] = 0;
        return;
    }
    if (!strcmp(t, "aller")) {
        char carte[40]; snprintf(carte, sizeof carte, "%s", jstr(a, "carte", C.id));
        float x = (float)jnum(a, "x", -1), z = (float)jnum(a, "y", -1);
        conversationFin();
        if (!carteExiste(carte)) { M.nlignes = 0; M.ligne = 0; dire("(Ce voyage arrive dans un prochain lot du jeu.)"); return; }
        mondeEntrer(carte, x + .5f, z + .5f); P.x = M.x; P.z = M.z; sauvegarder();
        return;
    }
    conversationFin();
}

/* ---------------------------------------------------------------- parler */
static void boutiqueOuvrir(Habitant *h);          /* menus.h */
static int jourDuJeu(void) { return (int)(time(NULL) / 86400); }   /* les baies repoussent chaque jour */
static void cleObjet(const Habitant *h, const char *quoi, char *k, size_t n) { snprintf(k, n, "%s:%s:%d", quoi, C.id, h->id); }
static void ouvrirBoutique(void) { if (H.cible >= 0 && H.cible < C.npnj) boutiqueOuvrir(&C.pnj[H.cible]); }
static void histoireParler(Habitant *h) {
    histoireCharger();
    char b[220]; int i = (int)(h - C.pnj);
    M.nlignes = 0; M.ligne = 0; M.apresLignes = NULL;
    switch (h->sorte) {
    case HB_PANNEAU: for (int k = 0; k < h->ntexte; k++) dire(h->texte[k]); return;
    case HB_INTERRUPTEUR:
        if (aDrap(h->drapeau)) { dire("Le levier est déjà baissé."); return; }
        poserDrap(h->drapeau);
        for (int k = 0; k < h->ntexte; k++) dire(h->texte[k]);
        if (!M.nlignes) dire("Clac !");
        histoireCarte(); return;
    case HB_BARRIERE:
        for (int k = 0; k < h->ntexte; k++) dire(h->texte[k]);
        if (!M.nlignes) dire("Le passage est fermé.");
        return;
    case HB_COFFRE: {
        char k[80]; cleObjet(h, "coffre", k, sizeof k);
        if (aDrap(k)) { dire("Le coffre est vide."); return; }
        if (h->cle[0] && sacCompte(h->cle) < 1) { snprintf(b, sizeof b, "Le coffre est fermé à clé. Il faudrait : %s.", objetNom(h->cle)); dire(b); return; }
        poserDrap(k); dire("Tu ouvres le coffre...");
        for (int n = 0; n < h->ntexte; n++) dire(h->texte[n]);
        { char id[40]; int n = lireDon(h->donne, id, sizeof id); donner(id, n); }
        if (h->argent > 0) { P.argent += h->argent; snprintf(b, sizeof b, "Et %d pièces !", h->argent); dire(b); }
        return; }
    case HB_OBJET: {
        char k[80], id[40]; cleObjet(h, "objet", k, sizeof k); int n = lireDon(h->donne, id, sizeof id);
        poserDrap(k); for (int t = 0; t < h->ntexte; t++) dire(h->texte[t]);
        snprintf(b, sizeof b, "Tu ramasses %d x %s !", n, objetNom(id)); dire(b); sacAjouter(id, n);
        if (h->argent > 0) { P.argent += h->argent; snprintf(b, sizeof b, "Et %d pièces !", h->argent); dire(b); }
        histoireCarte(); return; }
    case HB_ARBUSTE: {
        char k[80], p[80], id[40]; cleObjet(h, "arbuste", p, sizeof p); snprintf(k, sizeof k, "%s:%d", p, jourDuJeu());
        if (aDrap(k)) { dire("Il n'y a plus de baies. Elles repoussent chaque jour !"); return; }
        for (int i = P.ndrap - 1; i >= 0; i--) if (!strncmp(P.drap[i], p, strlen(p))) oterDrap(P.drap[i]);   /* la cueillette d'hier */
        poserDrap(k);
        int n = lireDon(h->donne, id, sizeof id); snprintf(b, sizeof b, "Tu cueilles %d x %s !", n, objetNom(id)); dire(b); sacAjouter(id, n);
        return; }
    case HB_ANIMONE:
        for (int k = 0; k < h->ntexte; k++) dire(h->texte[k]);
        if (!M.nlignes) { snprintf(b, sizeof b, "%s %s te barre la route !", h->gardien ? "Le gardien" : "Un", ESP[h->esp].nom); dire(b); }
        H.cible = i; M.apresLignes = lancerCombatCible; return;
    case HB_DRESSEUR: {
        char k[80]; cleDresseur(h, k, sizeof k);
        if (aDrap(k)) { for (int n = 0; n < h->nvaincu; n++) { snprintf(b, sizeof b, "%s : %s", h->nom, h->vaincu[n]); dire(b); } return; }
        for (int n = 0; n < h->ntexte; n++) { snprintf(b, sizeof b, "%s : %s", h->nom, h->texte[n]); dire(b); }
        H.cible = i; M.apresLignes = lancerCombatCible; return; }
    default: break;
    }
    if (h->repl) {           /* les répliques : la première dont la condition est vraie */
        cJSON *r = cJSON_Parse(h->repl); const cJSON *n = repliqueChoisie(r);
        const char *st = n ? jstr(cJSON_GetObjectItem(n, "si"), "type", "toujours") : "toujours";
        if (n && !(h->soigne && !strcmp(st, "toujours"))) {   /* une soigneuse soigne, sauf si elle a quelque chose à dire pour une quête */
            H.racine = r; H.qui = i; replNoeud(n); return;
        }
        cJSON_Delete(r);
    }
    for (int k = 0; k < h->ntexte; k++) { snprintf(b, sizeof b, "%s : %s", h->nom, h->texte[k]); dire(b); }
    M.soigneApres = h->soigne;
    if (h->nvend) { H.cible = i; M.apresLignes = ouvrirBoutique; }   /* un marchand : sa boutique, après son bonjour */
}

/* ---------------------------------------------------------------- l'état de la carte : qui est là, quelles barrières sont fermées */
static int marqueDe(const Habitant *h) {
    if (!h->repl) return 0;
    cJSON *r = cJSON_Parse(h->repl); const cJSON *n = repliqueChoisie(r); int m = 0;
    cJSON *si = n ? cJSON_GetObjectItem(n, "si") : NULL;
    if (si && !strcmp(jstr(si, "type", ""), "quete")) {
        const char *e = jstr(si, "etat", ""); int q = queteIdx(jstr(si, "quete", ""));
        if (!strcmp(e, "nouvelle")) m = 1;
        else if (q >= 0 && queteEtat(q) == 2) { char *t = cJSON_PrintUnformatted(n); if (t && strstr(t, "\"finir\"")) m = 2; free(t); }
    }
    cJSON_Delete(r);
    return m;
}
static void histoireCarte(void) {
    histoireCharger();
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i]; int avant = h->cache;
        h->cache = !condition(h->si);
        if (h->sorte == HB_BARRIERE) h->cache = condition(h->drapeau);      /* ouverte quand sa condition est vraie */
        if (h->sorte == HB_OBJET) { char k[80]; cleObjet(h, "objet", k, sizeof k); h->cache = h->cache || aDrap(k); }
        if (h->sorte == HB_ANIMONE) { char k[80]; snprintf(k, sizeof k, "animone:%s:%d", C.id, h->id); h->cache = h->cache || aDrap(h->drapeau[0] ? h->drapeau : k); }
        int x = (int)h->x, z = (int)h->z;
        if (h->sorte == HB_BARRIERE && x >= 0 && z >= 0 && x < C.L && z < C.H) C.bloque[z][x] = h->cache ? (unsigned char)h->bloqueAvant : 1;
        if (avant != h->cache && h->sorte == HB_DRESSEUR) { h->x = h->x0; h->z = h->z0; }
        H.marque[i] = h->cache ? 0 : marqueDe(h);
    }
    if (H.approche >= C.npnj) H.approche = -1;
}
static void histoireCase(int x, int z) {
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        if (h->sorte != HB_PLAQUE || h->cache || (int)h->x != x || (int)h->z != z || aDrap(h->drapeau)) continue;
        poserDrap(h->drapeau); infoBreve("Clic ! La dalle s'enfonce sous tes pieds.");
        histoireCarte();
    }
}

/* ---------------------------------------------------------------- les dresseurs qui regardent le chemin */
static int dresseurVoit(const Habitant *h) {
    if (h->sorte != HB_DRESSEUR || h->cache || h->vue <= 0) return 0;
    char k[80]; cleDresseur(h, k, sizeof k); if (aDrap(k)) return 0;
    int x = (int)floorf(h->x0), z = (int)floorf(h->z0), px = (int)floorf(M.x), pz = (int)floorf(M.z);
    for (int s = 1; s <= h->vue; s++) {
        int cx = x + h->rx * s, cz = z + h->rz * s;
        if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.bloque[cz][cx]) return 0;
        if (cx == px && cz == pz) return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- le carnet (menu) : quêtes en cours, badges, pièces */
static int carnetListe(int *l, int max) {
    histoireCharger(); int n = 0;
    for (int i = 0; i < NQU && n < max; i++) { int e = queteEtat(i); if (e == 1 || e == 2) l[n++] = i; }
    return n;
}
static void carnetOuvrir(void) { H.carnet = 1; H.carnetSel = 0; }

/* ---------------------------------------------------------------- chaque image */
static int histoireMaj(float dt) {
    if (H.carnet) {
        int l[64], n = carnetListe(l, 64);
        if (IN.haut && n) H.carnetSel = (H.carnetSel + n - 1) % n;
        if (IN.bas && n) H.carnetSel = (H.carnetSel + 1) % n;
        if (IN.b || IN.menu || IN.a || IN.tap) H.carnet = 0;
        return 1;
    }
    if (H.noeud) {           /* une question : choisir une réponse */
        if (!H.nrep) { H.noeud = NULL; return 1; }
        if (IN.haut) H.sel = (H.sel + H.nrep - 1) % H.nrep;
        if (IN.bas) H.sel = (H.sel + 1) % H.nrep;
        float w = 460 * ECH, x = ECR_L - w - 60 * ECH, y = ECR_H - 170 * ECH - H.nrep * 58 * ECH;
        if (IN.tap) for (int i = 0; i < H.nrep; i++) if (touche(x, y + i * 58 * ECH, w, 52 * ECH)) { H.sel = i; IN.a = 1; }
        if (IN.a) replChoisir(H.sel);
        return 1;
    }
    if (H.approche >= 0) {   /* un dresseur a vu le joueur : « ! », puis il vient */
        Habitant *h = &C.pnj[H.approche]; H.approcheT += dt;
        M.vitesse = 0; M.marche = 0;
        if (H.approcheT > 0.8f) {
            float dx = M.x - h->x, dz = M.z - h->z, d = sqrtf(dx * dx + dz * dz);
            h->angle = atan2f(dx, dz);
            if (d > 1.1f) { float v = fminf(3.2f * dt, d - 1.05f); h->x += dx / d * v; h->z += dz / d * v; }
            else { M.angle = atan2f(-dx, -dz); int i = H.approche; H.approche = -1; histoireParler(&C.pnj[i]); }
        }
        return 1;
    }
    if (VUE_DRESSEURS && !M.nlignes) for (int i = 0; i < C.npnj; i++) if (dresseurVoit(&C.pnj[i])) { H.approche = i; H.approcheT = 0; return 1; }
    return 0;
}

/* ---------------------------------------------------------------- dessin */
static Mesh BARRIERE_M, LEVIER_M, LEVIER_BAS_M, DALLE_M, COFFRE_M, COUVERCLE_M, OBJET_M, ARBUSTE_M, BAIES_M;
static void histoireInit(void) {
    Constr c = {0};
    for (int k = -1; k <= 1; k++) cBoite(&c, transfo(v3(k * .32f, .45f, 0), v3(0, 0, 0), v3(.12f, .9f, .12f)), couleurHex("#7a5230"), 0);
    cBoite(&c, transfo(v3(0, .62f, 0), v3(0, 0, 0), v3(.9f, .1f, .06f)), couleurHex("#a8743f"), 0);
    cBoite(&c, transfo(v3(0, .32f, 0), v3(0, 0, 0), v3(.9f, .1f, .06f)), couleurHex("#a8743f"), 0);
    cBoite(&c, transfo(v3(0, .47f, .04f), v3(0, 0, 45), v3(.95f, .07f, .03f)), couleurHex("#c84a3a"), 0);
    BARRIERE_M = envoyer(&c);
    cBoite(&c, transfo(v3(0, .12f, 0), v3(0, 0, 0), v3(.36f, .24f, .24f)), couleurHex("#6d6a75"), 0);
    cTronc(&c, transfo(v3(0, .24f, 0), v3(0, 0, -35), v3(1, .45f, 1)), .03f, .03f, couleurHex("#4a3a2a"), 0, 6);
    cSphere(&c, transfo(v3(-.26f, .62f, 0), v3(0, 0, 0), v3(.07f, .07f, .07f)), couleurHex("#e0533d"), 0, 8, 5);
    LEVIER_M = envoyer(&c);
    cBoite(&c, transfo(v3(0, .12f, 0), v3(0, 0, 0), v3(.36f, .24f, .24f)), couleurHex("#6d6a75"), 0);
    cTronc(&c, transfo(v3(0, .24f, 0), v3(0, 0, 35), v3(1, .45f, 1)), .03f, .03f, couleurHex("#4a3a2a"), 0, 6);
    cSphere(&c, transfo(v3(.26f, .62f, 0), v3(0, 0, 0), v3(.07f, .07f, .07f)), couleurHex("#4cbf7a"), 0, 8, 5);
    LEVIER_BAS_M = envoyer(&c);
    cBoite(&c, transfo(v3(0, .03f, 0), v3(0, 0, 0), v3(.8f, .06f, .8f)), couleurHex("#b7ab95"), 0);
    cBoite(&c, transfo(v3(0, .065f, 0), v3(0, 0, 0), v3(.5f, .02f, .5f)), couleurHex("#d8c79a"), .2f);
    DALLE_M = envoyer(&c);
    cBoite(&c, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(.62f, .4f, .42f)), couleurHex("#9a6a3a"), 0);
    cBoite(&c, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(.64f, .08f, .44f)), couleurHex("#d9a63a"), 0);
    cBoite(&c, transfo(v3(0, .26f, .215f), v3(0, 0, 0), v3(.1f, .12f, .03f)), couleurHex("#f2d25a"), .3f);
    COFFRE_M = envoyer(&c);
    cBoite(&c, transfo(v3(0, .06f, .21f), v3(0, 0, 0), v3(.64f, .12f, .44f)), couleurHex("#a8743f"), 0);   /* le couvercle tourne autour de son arrière */
    COUVERCLE_M = envoyer(&c);
    cSphere(&c, transfo(v3(0, .16f, 0), v3(0, 0, 0), v3(.14f, .14f, .14f)), couleurHex("#ff8a5c"), .25f, 10, 6);
    cBoite(&c, transfo(v3(0, .16f, 0), v3(0, 0, 0), v3(.29f, .03f, .29f)), couleurHex("#ffffff"), .4f);
    OBJET_M = envoyer(&c);
    cSphere(&c, transfo(v3(0, .32f, 0), v3(0, 0, 0), v3(.42f, .34f, .42f)), couleurHex("#3f8f45"), 0, 10, 6);
    cSphere(&c, transfo(v3(.18f, .5f, .1f), v3(0, 0, 0), v3(.24f, .2f, .24f)), couleurHex("#4f9f4f"), 0, 8, 5);
    ARBUSTE_M = envoyer(&c);
    for (int k = 0; k < 7; k++) { float a = k * 2.4f, y = .25f + (k % 3) * .12f;
        cSphere(&c, transfo(v3(cosf(a) * .4f, y, sinf(a) * .4f), v3(0, 0, 0), v3(.06f, .06f, .06f)), couleurHex(k % 2 ? "#d8325a" : "#4a6ae0"), .15f, 6, 4); }
    BAIES_M = envoyer(&c);
}
static void histoireDessiner3D(void) {
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        V3 p = v3(h->x, hauteurSol(h->x, h->z), h->z);
        switch (h->sorte) {
        case HB_BARRIERE: if (!h->cache) dessinerM(&BARRIERE_M, m4mul(m4trans(p), m4rotY(fabsf(h->rx) > 0 ? PI / 2 : 0))); break;
        case HB_INTERRUPTEUR: dessinerM(aDrap(h->drapeau) ? &LEVIER_BAS_M : &LEVIER_M, m4trans(p)); break;
        case HB_COFFRE: if (!h->cache) { char k[80]; cleObjet(h, "coffre", k, sizeof k);
            M4 m = m4trans(p); dessinerM(&COFFRE_M, m);
            dessinerM(&COUVERCLE_M, m4mul(m, m4mul(m4trans(v3(0, .4f, -.21f)), m4rotX(aDrap(k) ? -1.9f : 0)))); } break;
        case HB_OBJET: if (!h->cache) dessinerM(&OBJET_M, m4mul(m4trans(vadd(p, v3(0, .05f * sinf(TEMPS * 3 + i), 0))), m4rotY(TEMPS + i))); break;
        case HB_ARBUSTE: if (!h->cache) { char k[80], q[80]; cleObjet(h, "arbuste", q, sizeof q); snprintf(k, sizeof k, "%s:%d", q, jourDuJeu());
            dessinerM(&ARBUSTE_M, m4trans(p)); if (!aDrap(k)) dessinerM(&BAIES_M, m4trans(p)); } break;
        case HB_PLAQUE: if (!h->cache) dessiner(&DALLE_M, m4trans(p), 1, 1, aDrap(h->drapeau) ? .8f : 1, 1); break;
        case HB_ANIMONE: if (!h->cache) {
            Espece *e = espece(h->esp); float k = (h->gardien ? 1.25f : .7f) * e->echelle;   /* un gardien est plus grand */
            lecteurJouer(&h->lect, &e->modele, "attente"); lecteurAvancer(&h->lect, 1.f / 60);
            h->angle = angleVers(h->angle, atan2f(M.x - h->x, M.z - h->z), .03f);
            dessinerEspece(e, m4mul(m4trans(p), m4mul(m4rotY(h->angle), m4echelle(v3(k, k, k)))), &h->lect, lodPourDistance(vlen(vsub(p, CAM))), 1, 1, 1, 1);
            dessinerOmbre(p, .45f * k);
        } break;
        default: break;
        }
    }
}
static void bulleTexte(float x, float y, const char *t, unsigned fond, unsigned coul) {
    float w = largeurTexte(t, 30 * ECH) + 26 * ECH;
    rectR(x - w / 2, y - 46 * ECH, w, 44 * ECH, 14 * ECH, C4(0x2b2236, .9f));
    rectR(x - w / 2 + 3 * ECH, y - 43 * ECH, w - 6 * ECH, 38 * ECH, 12 * ECH, C4(fond, 1));
    texteC(t, x, y - 42 * ECH, 30 * ECH, C4(coul, 1));
}
static void histoireDessiner2D(void) {
    float x, y;
    for (int i = 0; i < C.npnj; i++) {      /* les bulles : « ! » d'un dresseur qui a vu le joueur, quête à prendre ou à rendre */
        Habitant *h = &C.pnj[i]; if (h->cache) continue;
        int m = H.approche == i && H.approcheT < 1.4f ? 3 : H.marque[i];
        if (!m || !versEcran(v3(h->x, hauteurSol(h->x, h->z) + 1.45f, h->z), &x, &y)) continue;
        float d = vlen(vsub(v3(h->x, 0, h->z), v3(M.x, 0, M.z))); if (d > 16) continue;
        bulleTexte(x, y - (m == 3 ? fabsf(sinf(H.approcheT * 9)) * 8 * ECH : 0), m == 2 ? "?" : "!", m == 3 ? 0xffffff : 0xffe27a, m == 3 ? 0xe0533d : 0x5a3a1c);
    }
    if (H.noeud && H.nrep && !M.nlignes) {
        Habitant *h = &C.pnj[H.qui];
        boiteDialogue(""); (void)h;
        float bx = 60 * ECH, bh = 130 * ECH, by = ECR_H - bh - 24 * ECH;
        texteBloc(jstr((cJSON *)H.noeud, "question", ""), bx + 28 * ECH, by + 22 * ECH, ECR_L - 176 * ECH, 27 * ECH, C4(0x2b2236, 1));
        float w = 460 * ECH, qx = ECR_L - w - 60 * ECH, qy = ECR_H - 170 * ECH - H.nrep * 58 * ECH;
        panneau(qx - 14 * ECH, qy - 14 * ECH, w + 28 * ECH, H.nrep * 58 * ECH + 22 * ECH);
        for (int i = 0; i < H.nrep; i++) {
            const cJSON *r = cJSON_GetArrayItem(cJSON_GetObjectItem(H.noeud, "reponses"), H.idx[i]); int sel = i == H.sel;
            rectR(qx, qy + i * 58 * ECH, w, 52 * ECH, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (sel) rectR(qx, qy + i * 58 * ECH, 8 * ECH, 52 * ECH, 4 * ECH, C4(0xe8642c, 1));
            texte(jstr((cJSON *)r, "texte", "?"), qx + 24 * ECH, qy + i * 58 * ECH + 12 * ECH, 25 * ECH, C4(0x2b2236, 1));
        }
    }
    if (H.carnet) {
        int l[64], n = carnetListe(l, 64); char b[200];
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .35f));
        float w = ECR_L - 200 * ECH, px = 100 * ECH, py = 60 * ECH, ph = ECR_H - 120 * ECH;
        panneau(px, py, w, ph);
        texteC("Carnet", ECR_L / 2, py + 16 * ECH, 32 * ECH, C4(0x5a3a1c, 1));
        snprintf(b, sizeof b, "%d pièces   -   %d badge%s", P.argent, nbBadges(), nbBadges() > 1 ? "s" : "");
        texte(b, px + 30 * ECH, py + 62 * ECH, 22 * ECH, C4(0x6d6077, 1));
        for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == 1) {    /* les badges de la Vallée, en couleur quand on les a */
            char k[48]; snprintf(k, sizeof k, "badge-%s", BADGES[i].id); int a = aDrap(k); float cx = px + w - 50 * ECH - (4 - i) * 40 * ECH, cy = py + 74 * ECH;
            disque(cx, cy, 16 * ECH, C4(0x2b2236, .5f));
            disque(cx, cy, 13 * ECH, a ? (Coul){BADGES[i].couleur.x, BADGES[i].couleur.y, BADGES[i].couleur.z, 1} : C4(0xd9d3c5, 1));
            if (a) disque(cx - 4 * ECH, cy - 4 * ECH, 4 * ECH, C4(0xffffff, .8f));
        }
        if (!n) texteC("Aucune quête en cours. Parle aux habitants marqués d'un « ! ».", ECR_L / 2, py + 130 * ECH, 24 * ECH, C4(0x2b2236, 1));
        if (H.carnetSel >= n) H.carnetSel = 0;
        int premier = H.carnetSel > 4 ? H.carnetSel - 4 : 0;
        for (int k = premier; k < n && k < premier + 5; k++) {
            Quete *q = &QU[l[k]]; float yy = py + 110 * ECH + (k - premier) * 52 * ECH; int sel = k == H.carnetSel;
            rectR(px + 24 * ECH, yy, w * .42f, 46 * ECH, 12 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            texte(q->nom, px + 40 * ECH, yy + 10 * ECH, 23 * ECH, C4(0x2b2236, 1));
            if (queteEtat(l[k]) == 2) texte("fini", px + w * .42f - 40 * ECH, yy + 8 * ECH, 26 * ECH, C4(0x4cbf7a, 1));
        }
        if (n) {
            Quete *q = &QU[l[H.carnetSel]]; float dx = px + w * .42f + 50 * ECH, dw = w - (dx - px) - 30 * ECH;
            texte(q->nom, dx, py + 112 * ECH, 26 * ECH, C4(0x5a3a1c, 1));
            texteBloc(q->desc, dx, py + 150 * ECH, dw, 21 * ECH, C4(0x2b2236, 1));
            int e = queteEtape(q);
            if (e < q->net) { queteTexteEtape(q, e, b, sizeof b); char t[240]; snprintf(t, sizeof t, "À faire : %s", b); texteBloc(t, dx, py + ph - 120 * ECH, dw, 22 * ECH, C4(0xc8553d, 1)); }
            else texteBloc("Tout est fait : va la rendre !", dx, py + ph - 120 * ECH, dw, 22 * ECH, C4(0x4cbf7a, 1));
        }
        texteC("B : fermer", ECR_L / 2, py + ph - 36 * ECH, 18 * ECH, C4(0x6d6077, 1));
    }
}
