/* histoire.h — l'histoire de la Vallée (lot 2) : les dresseurs (combats, vue, revanche du « ! »), les répliques des habitants
   (le même JSON qu'Animone 2D : conditions, questions, actions), les quêtes et le carnet, les badges des arènes, les barrières,
   les interrupteurs, les plaques et les gardiens.
   Tout repose sur les drapeaux de la partie (jeu.h), avec les mêmes noms que dans Animone 2D. */
#pragma once
static void tourGardienBattu(void); static void tourVeilleur(Habitant *h);   /* tour.h */

/* ---------------------------------------------------------------- les quêtes (contenu/quetes.json, copié par tools/copier_histoire.py) */
enum { QO_DRAPEAU, QO_OBJET, QO_ATTRAPER, QO_ESPECES, QO_COMPTEUR,   /* compteur : compter() / cptVal() de succes.h (les tutoriels) */
       QO_PARLER, QO_ALLER, QO_CHERCHER, QO_FAIRE };                 /* les étapes de quetes3d.json (quetes3d.h) */
typedef struct { int type, nombre; char id[48], texte[160], carte[40]; int q, k; cJSON *j; } EtapeQ;      /* q, k, j : sa quête, son rang, son JSON (une quête de quetes3d.json) */
typedef struct { char id[32], nom[64], desc[420], apres[32], recObjet[40], recDrap[48]; int recArgent, prendre, net, tuto; EtapeQ et[20];
    cJSON *j; int riche; char genre[12], donCarte[40], donQui[40], si[96]; } Quete;      /* riche : écrite ou améliorée dans quetes3d.json ; qui la donne, et où */   /* tuto : 1 + le tutoriel (tutos.h) */
/* un tutoriel (contenu/tutoriels.json, comme Animone 2D) : une quête qui commence et finit toute seule */
#define MAXTUTOS 40
typedef struct { char qui[40], si[200], debut[300], fin[300], cadeau[40], aide[20][200]; } Tuto;
static Tuto TUTO[MAXTUTOS]; static int NTUTO;
static struct { int actif, max, bandeau, passer, pause; char qui[40]; } TUTOR = {1, 3, 1, 1, 4, "Professeur Tilleul"};
static int cptVal(const char *quoi);   /* succes.h */
static Quete *QU; static int NQU = -1;
typedef struct { char id[24], nom[32], ville[32]; int region; V3 couleur, couleur2; char forme[16]; } Badge;
static Badge BADGES[24]; static int NBADGES;

static void q3Fusionner(cJSON *j); static void q3Lire(Quete *u, cJSON *q); static int q3Avance(const EtapeQ *e); static void q3Texte(const EtapeQ *e, char *b, size_t n); static void q3Recompense(Quete *q); static void q3Commencee(int i);   /* quetes3d.h */
static int q3Parler(Habitant *h); static int q3Marque(const Habitant *h); static void q3EtapeFaite(const char *quete, int k); static void q3Carte(void);
static void etapeLire(EtapeQ *e, cJSON *o, const char *carte) {
    const char *t = jstr(o, "type", "drapeau");
    e->type = !strcmp(t, "parler") ? QO_PARLER : !strcmp(t, "aller") ? QO_ALLER : !strcmp(t, "chercher") ? QO_CHERCHER : !strcmp(t, "faire") ? QO_FAIRE : !strcmp(t, "objet") ? QO_OBJET : !strcmp(t, "attraper") ? QO_ATTRAPER : !strcmp(t, "especes") ? QO_ESPECES : !strcmp(t, "compteur") ? QO_COMPTEUR : QO_DRAPEAU;
    snprintf(e->id, sizeof e->id, "%s", jstr(o, e->type == QO_OBJET ? "objet" : e->type == QO_ATTRAPER ? "espece" : e->type == QO_COMPTEUR ? "compteur" : e->type == QO_FAIRE ? "quoi" : e->type == QO_PARLER ? "qui" : "drapeau", ""));
    e->nombre = (int)jnum(o, "nombre", 1);
    snprintf(e->texte, sizeof e->texte, "%s", jstr(o, "texte", ""));
    snprintf(e->carte, sizeof e->carte, "%s", jstr(o, "carte", carte));
}
static void histoireCharger(void) {
    if (NQU >= 0) return;
    NQU = 0;
    cJSON *j = lireJSON("quetes.json"), *q; q3Fusionner(j);       /* les quêtes améliorées et nouvelles (quetes3d.json) */
    cJSON *jt = lireJSON("tutoriels.json");      /* les tutoriels sont des quêtes aussi (après celles de l'histoire) */
    int n = cJSON_GetArraySize(cJSON_GetObjectItem(j, "quetes")) + cJSON_GetArraySize(cJSON_GetObjectItem(jt, "tutoriels"));
    QU = (Quete *)calloc(n > 0 ? (size_t)n : 1, sizeof(Quete));
    cJSON_ArrayForEach(q, cJSON_GetObjectItem(j, "quetes")) {
        Quete *u = &QU[NQU++]; u->j = q;
        snprintf(u->id, sizeof u->id, "%s", jstr(q, "id", "")); snprintf(u->nom, sizeof u->nom, "%s", jstr(q, "nom", u->id));
        snprintf(u->desc, sizeof u->desc, "%s", jstr(q, "description", "")); snprintf(u->apres, sizeof u->apres, "%s", jstr(q, "apres", ""));
        u->prendre = cJSON_IsTrue(cJSON_GetObjectItem(q, "prendre"));
        cJSON *r = cJSON_GetObjectItem(q, "recompense");
        snprintf(u->recObjet, sizeof u->recObjet, "%s", jstr(r, "objet", "")); snprintf(u->recDrap, sizeof u->recDrap, "%s", jstr(r, "drapeau", ""));
        u->recArgent = (int)jnum(r, "argent", 0);
        cJSON *e; cJSON_ArrayForEach(e, cJSON_GetObjectItem(q, "etapes")) if (u->net < 20) etapeLire(&u->et[u->net++], e, jstr(q, "carte", ""));
        if (!u->net && cJSON_GetObjectItem(q, "objectif")) etapeLire(&u->et[u->net++], cJSON_GetObjectItem(q, "objectif"), jstr(q, "carte", ""));
        q3Lire(u, q);
    }
    /* (j reste en mémoire : les étapes et les récompenses de quetes3d.json y sont relues) */
    cJSON *rg = cJSON_GetObjectItem(jt, "reglages");
    if (rg) { TUTOR.actif = !cJSON_IsFalse(cJSON_GetObjectItem(rg, "actif")); TUTOR.max = (int)jnum(rg, "en_meme_temps", 3); TUTOR.bandeau = !cJSON_IsFalse(cJSON_GetObjectItem(rg, "bandeau"));
        TUTOR.passer = !cJSON_IsFalse(cJSON_GetObjectItem(rg, "passer")); TUTOR.pause = (int)jnum(rg, "pause", 4); snprintf(TUTOR.qui, sizeof TUTOR.qui, "%s", jstr(rg, "qui", TUTOR.qui)); }
    cJSON_ArrayForEach(q, cJSON_GetObjectItem(jt, "tutoriels")) if (NTUTO < MAXTUTOS) {
        Quete *u = &QU[NQU++]; Tuto *t = &TUTO[NTUTO]; u->tuto = ++NTUTO;
        snprintf(u->id, sizeof u->id, "%s", jstr(q, "id", "")); snprintf(u->nom, sizeof u->nom, "%s", jstr(q, "nom", u->id));
        snprintf(u->desc, sizeof u->desc, "%s", jstr(q, "description", "")); snprintf(u->apres, sizeof u->apres, "%s", jstr(q, "apres", ""));
        cJSON *r = cJSON_GetObjectItem(q, "recompense");
        snprintf(u->recObjet, sizeof u->recObjet, "%s", jstr(r, "objet", "")); u->recArgent = (int)jnum(r, "argent", 0);
        snprintf(t->qui, sizeof t->qui, "%s", jstr(q, "qui", "")); snprintf(t->debut, sizeof t->debut, "%s", jstr(q, "debut", ""));
        snprintf(t->fin, sizeof t->fin, "%s", jstr(q, "fin", "")); snprintf(t->cadeau, sizeof t->cadeau, "%s", jstr(q, "cadeau", ""));
        cJSON *si = cJSON_GetObjectItem(q, "si"); if (cJSON_IsObject(si)) { char *x = cJSON_PrintUnformatted(si); snprintf(t->si, sizeof t->si, "%s", x); free(x); }
        cJSON *e; cJSON_ArrayForEach(e, cJSON_GetObjectItem(q, "etapes")) if (u->net < 20) { snprintf(t->aide[u->net], 200, "%s", jstr(e, "aide", "")); etapeLire(&u->et[u->net++], e, ""); }
    }
    cJSON_Delete(jt);
    j = lireJSON("badges.json");
    cJSON_ArrayForEach(q, cJSON_GetObjectItem(j, "badges")) if (NBADGES < 24) {
        Badge *b = &BADGES[NBADGES++];
        snprintf(b->id, sizeof b->id, "%s", jstr(q, "id", "")); snprintf(b->nom, sizeof b->nom, "%s", jstr(q, "nom", b->id));
        snprintf(b->ville, sizeof b->ville, "%s", jstr(q, "ville", "")); b->region = (int)jnum(q, "region", 1);
        b->couleur = couleurHex(jstr(q, "couleur", "#f2c53d")); b->couleur2 = couleurHex(jstr(q, "couleur2", "#ffffff")); snprintf(b->forme, sizeof b->forme, "%s", jstr(q, "forme", "etoile"));
    }
    cJSON_Delete(j);
    objetsCharger();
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
    if (e->j) return q3Avance(e);
    switch (e->type) {
    case QO_OBJET: return sacCompte(e->id);
    case QO_ATTRAPER: { int k = espIdx(e->id); return k >= 0 && P.attrapes[k]; }
    case QO_ESPECES: return nbAttrapes();
    case QO_COMPTEUR: return cptVal(e->id);
    default: return aDrap(e->id);
    }
}
static int queteBut(const EtapeQ *e) { return e->type == QO_OBJET || e->type == QO_ESPECES || e->type == QO_COMPTEUR || e->type == QO_CHERCHER || e->type == QO_FAIRE ? e->nombre : 1; }
static int queteEtape(const Quete *q) { for (int k = 0; k < q->net; k++) if (queteAvance(&q->et[k]) < queteBut(&q->et[k])) return k; return q->net; }
/* 0 pas encore commencée, 1 en cours, 2 tout est fait (il reste à la rendre), 3 finie — comme Animone 2D */
static int queteEtat(int i) {
    char k[64]; snprintf(k, sizeof k, "quete:%s:finie", QU[i].id); if (aDrap(k)) return 3;
    snprintf(k, sizeof k, "quete:%s", QU[i].id); if (!aDrap(k)) return 0;
    return queteEtape(&QU[i]) >= QU[i].net ? 2 : 1;
}
static int queteDispo(int i) { if (QU[i].si[0] && !condition(QU[i].si)) return 0; if (!QU[i].apres[0]) return 1; char k[64]; snprintf(k, sizeof k, "quete:%s:finie", QU[i].apres); return aDrap(k); }
static void queteTexteEtape(const Quete *q, int k, char *b, size_t n) {
    const EtapeQ *e = &q->et[k];
    if (e->j) q3Texte(e, b, n);
    else if (e->texte[0]) snprintf(b, n, "%s", e->texte);
    else if (e->type == QO_OBJET) snprintf(b, n, "Avoir %d x %s (tu en as %d)", e->nombre, objetNom(e->id), sacCompte(e->id));
    else if (e->type == QO_ATTRAPER) { int s = espIdx(e->id); snprintf(b, n, "Attraper %s", s >= 0 ? ESP[s].nom : e->id); }
    else if (e->type == QO_ESPECES) snprintf(b, n, "%d Animones différents (tu en as %d)", e->nombre, nbAttrapes());
    else if (e->type == QO_COMPTEUR) snprintf(b, n, "%s : %d / %d", e->id, cptVal(e->id), e->nombre);
    else snprintf(b, n, "Voir ce que dit le carnet");
}
static void queteCommencer(int i) {
    char k[64]; snprintf(k, sizeof k, "quete:%s", QU[i].id);
    if (aDrap(k) || queteEtat(i) == 3) return;
    poserDrap(k);
    char b[160]; snprintf(b, sizeof b, "Nouvelle quête : %s ! Elle est notée dans ton carnet (menu).", QU[i].nom); dire(b); q3Commencee(i);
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
    snprintf(b, sizeof b, q->tuto ? "Tutoriel réussi : %s !" : "Quête réussie : %s !", q->nom); dire(b); if (!q->tuto) { saisonGagner("quete", 1); compter("quetes", 1); }
    if (q->recObjet[0]) { char id[40]; int n = lireDon(q->recObjet, id, sizeof id); donner(id, n); }
    if (q->recArgent > 0) { P.argent += q->recArgent; snprintf(b, sizeof b, "Et %d pièces !", q->recArgent); dire(b); }
    if (q->recDrap[0]) poserDrap(q->recDrap);
    q3Recompense(q);
    return 1;
}

/* ---------------------------------------------------------------- les badges */
static int badgeIdx(const char *drap) { histoireCharger(); if (strncmp(drap, "badge-", 6)) return -1; for (int i = 0; i < NBADGES; i++) if (!strcmp(BADGES[i].id, drap + 6)) return i; return -1; }
/* à chaque badge, « badges-r<région>-<n> » pour n = 1 au nombre de badges de la région (la Porte de la Ligue attend « badges-r1-5 ») */
static void badgesCompter(const char *d) {
    int b = badgeIdx(d); if (b < 0) return;
    int n = 0; char k[48];
    for (int i = 0; i < NBADGES; i++) if (BADGES[i].region == BADGES[b].region) { snprintf(k, sizeof k, "badge-%s", BADGES[i].id); n += aDrap(k); }
    for (int i = 1; i <= n; i++) { snprintf(k, sizeof k, "badges-r%d-%d", BADGES[b].region, i); ajouterDrap(k); }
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
    int carnet, carnetSel, carnetTop, carnetCat;  /* carnetCat : 0 en cours, 1 à découvrir, 2 réussies */
    int marque[MAX_PNJ];                          /* au-dessus d'un habitant : 1 une quête à prendre, 2 une quête à rendre */
    int degage, degageQui; float degageT;         /* un obstacle qui disparaît (après le texte) */
    int coffre; float coffreT, coffreOuv;                    /* un coffre ouvert : il reste ouvert pendant le texte, puis disparaît (demande de steve) */
} H = {.approche = -1, .degage = -1, .coffre = -1};
/* une scène (comme Animone 2D, scenes.h) : une suite d'étapes : dire, marcher, venir, bulle, attendre, tourner, actions, animone */
static struct { int on, i, attendLignes, pnj; float attente; cJSON *racine; } SC = {.pnj = -1};
static int VUE_DRESSEURS = 1;                     /* les dresseurs qui regardent le chemin (l'autotest les endort, sauf à son étape) */

static int jourDuJeu(void) { return (int)(time(NULL) / 86400); }   /* les baies repoussent chaque jour */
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
    if (!strcmp(t, "nuit")) return estNuit();
    if (!strcmp(t, "visite")) { char k[72]; snprintf(k, sizeof k, "visite:%s", jstr(s, "carte", "")); return aDrap(k); }
    if (!strcmp(t, "studio") || !strcmp(t, "talkie")) return 0;      /* le Studio photo (pas encore) et le talkie-walkie (retiré, steve 2026-12-15) */
    if (!strcmp(t, "jour")) return !estNuit();
    return !strcmp(t, "toujours");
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
            int e = espIdx(jstr(x, "espece", "")), n = (int)jnum(x, "niveau", 5); if (e < 0) continue;
            Mon nm = nouveauMon(e, n < 1 ? 1 : n > 100 ? 100 : n); nm.variante = varianteIdx(jstr(x, "variante", "")); int ou = accueillir(&nm); if (!ou) continue;
            P.attrapes[e] = P.vus[e] = 1;
            snprintf(b, sizeof b, ou == 1 ? "%s rejoint ton équipe !" : "%s rejoint ta réserve (ton équipe est complète).", ESP[e].nom); dire(b);
        } else if (!strcmp(t, "etape")) q3EtapeFaite(jstr(x, "quete", ""), (int)jnum(x, "etape", 0));
        else if (!strcmp(t, "combat") || !strcmp(t, "aller")) H.finale = a;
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
    M.nlignes = 0; M.ligne = 0;
    direTexte(H.qui >= 0 ? C.pnj[H.qui].nom : "", jstr((cJSON *)n, "texte", ""));      /* (-1 : personne ne parle, une quête raconte) */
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
    if (dit[0]) { direTexte(H.qui >= 0 ? C.pnj[H.qui].nom : "", dit); M.apresLignes = replApresTexte; } else replApresTexte();
}

/* ---------------------------------------------------------------- les combats de l'histoire */
static int fantomeCache(const Habitant *h); static void fantomeBattu(Habitant *h);   /* vivant.h : les fantômes des autres joueurs */
static void cleDresseur(const Habitant *h, char *k, size_t n) { snprintf(k, n, "dresseur:%s:%d", C.id, h->id); }
static void finCombatHistoire(int issue) {
    if (issue != 1 && issue != 4) return;             /* perdu ou fui : rien ne change, on peut revenir */
    Habitant *h = strcmp(H.carteCible, C.id) || H.cible < 0 || H.cible >= C.npnj ? NULL : &C.pnj[H.cible];
    M.nlignes = 0; M.ligne = 0; char b[200];
    if (h && issue == 1 && !strcmp(h->role, "fantome")) { fantomeBattu(h); H.drapCombat[0] = 0; histoireCarte(); return; }   /* un fantôme (vivant.h) */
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
            if (issue == 1) tourGardienBattu();     /* la Tour des défis : un nouveau palier (tour.h) */
        }
    } else if (H.drapCombat[0]) poserDrap(H.drapCombat);   /* un combat lancé par une réplique (le Baron Ronchon) */
    H.drapCombat[0] = 0;
    histoireCarte();
}
static int combatHistoireSeul(Habitant *h, const char *equipe, int argent);
static int enligneProposerCoop(Habitant *h, const char *nom, const char *equipe, int argent);   /* en_ligne.h : à deux contre un */
static int combatHistoire(Habitant *h, const char *equipe, int argent) {
    if (premierDebout() < 0) { M.nlignes = 0; dire("Tes Animones sont trop fatigués pour se battre. Va les soigner !"); return 0; }
    H.cible = (int)(h - C.pnj); snprintf(H.carteCible, sizeof H.carteCible, "%s", C.id);
    if (h->sorte == HB_DRESSEUR && enligneProposerCoop(h, h->nom, equipe, argent)) return 1;     /* un joueur tout près : ensemble ? */
    return combatHistoireSeul(h, equipe, argent);
}
static int combatHistoireSeul(Habitant *h, const char *equipe, int argent) {
    H.cible = (int)(h - C.pnj); snprintf(H.carteCible, sizeof H.carteCible, "%s", C.id);
    if (h->sorte == HB_ANIMONE) { combatDemarrer(h->esp, h->niv); if (h->variante) B.sauvage.variante = h->variante; if (h->gardien) B.sauvage.pv = B.sauvage.pvmax; }
    else if (!combatDresseurD(h->nom, equipe, argent, h->drapeau)) return 0;
    if (h->sorte != HB_ANIMONE && h->duo[0]) snprintf(B.duoPart, sizeof B.duoPart, "%s", h->duo);     /* deux dresseurs ensemble (multi.h) */
    if (h->sorte == HB_ANIMONE && h->gardien) B.gardien = 1;   /* un gardien ne se laisse pas apprivoiser */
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
        Habitant *h = &C.pnj[H.qui < 0 ? 0 : H.qui];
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
        char voyage[12], texte[120]; snprintf(voyage, sizeof voyage, "%s", jstr(a, "voyage", "")); snprintf(texte, sizeof texte, "%s", jstr(a, "texte", ""));
        conversationFin();
        if (!carteExiste(carte)) { M.nlignes = 0; M.ligne = 0; dire("(Ce voyage arrive dans un prochain lot du jeu.)"); return; }
        if (voyage[0]) { voyageLancer(voyage, texte, carte, x + .5f, z + .5f); return; }      /* en bateau, en train (voyage.h) */
        mondeEntrer(carte, x + .5f, z + .5f); P.x = M.x; P.z = M.z; sauvegarder();
        return;
    }
    conversationFin();
}

/* un dresseur déjà battu propose une revanche (avec une équipe plus forte), une fois par jour, comme Animone 2D : une question
   ordinaire, dont la réponse « oui » est un combat (le drapeau « revanche:<carte>:<id>:<jour> » : posé seulement si on gagne) */
static int proposerRevanche(Habitant *h, int i) {
    if (!h->revanche[0] || (h->revancheSi[0] && !condition(h->revancheSi))) return 0;
    char pre[80], k[96]; snprintf(pre, sizeof pre, "revanche:%s:%d:", C.id, h->id); snprintf(k, sizeof k, "%s%d", pre, jourDuJeu());
    if (aDrap(k)) return 0;
    for (int d = P.ndrap - 1; d >= 0; d--) if (!strncmp(P.drap[d], pre, strlen(pre))) oterDrap(P.drap[d]);      /* celle d'un autre jour */
    cJSON *n = cJSON_CreateObject(), *rs = cJSON_AddArrayToObject(n, "reponses"), *r = cJSON_CreateObject(), *a;
    cJSON_AddStringToObject(n, "texte", "Te revoilà ! Je me suis beaucoup entraîné depuis la dernière fois."); cJSON_AddStringToObject(n, "question", "Tu veux une revanche ?");
    cJSON_AddStringToObject(r, "texte", "Oui, une revanche !"); cJSON_AddItemToArray(cJSON_AddArrayToObject(r, "actions"), a = cJSON_CreateObject()); cJSON_AddItemToArray(rs, r);
    cJSON_AddStringToObject(a, "type", "combat"); cJSON_AddStringToObject(a, "equipe", h->revanche); cJSON_AddNumberToObject(a, "argent", h->argent * 2); cJSON_AddStringToObject(a, "drapeau", k);
    cJSON_AddItemToArray(rs, r = cJSON_CreateObject()); cJSON_AddStringToObject(r, "texte", "Pas maintenant"); cJSON_AddStringToObject(r, "dit", "Quand tu veux ! Je m'entraîne en attendant.");
    H.racine = n; H.qui = i; replNoeud(n); return 1;
}
/* ---------------------------------------------------------------- parler */
static void boutiqueOuvrir(Habitant *h);          /* menus.h */
static void commandesOuvrir(void); static int recolteInteragir(void); static void commandesDessinerObjet(Habitant *h, V3 p);   /* commandes.h, recolte.h */
static void vieAtelier(Habitant *h); static void filonMiner(Habitant *h); static int vieParler(Habitant *h); static void vieDessinerObjet(Habitant *h, V3 p);   /* vie.h */
static int villagePanneau(Habitant *h); static void villageBoite(Habitant *h); static int villageEtabli(Habitant *h); static void villageDessinerBoite(Habitant *h, V3 p);   /* village.h */
static void vitrineVoir(Habitant *h); static void vitrineDessiner(Habitant *h);   /* maison.h */
static void livreParler(Habitant *h); static void livreDessiner(Habitant *h, V3 p); static int maisonParler(Habitant *h);   /* maison_plus.h */
static void minijeuBorne(Habitant *h); static void concoursPupitre(Habitant *h); static void minijeuDessinerObjet(Habitant *h, V3 p); static void minijeuxCarte(void);   /* minijeux.h */
static void missionsOuvrir(void); static void missionsDessinerObjet(Habitant *h, V3 p); static void missionsCarte(void);   /* succes.h */
static void raidOuvrir(void); static void raidDessinerObjet(Habitant *h, V3 p); static void raidCarte(void);   /* raid.h */
static void albumVillageOuvrir(void); static void albumPanneauDessiner(Habitant *h, V3 p);   /* album.h */
static void chantierOuvrir(void); static void chantier3dDessiner(Habitant *h, V3 p);         /* vivant.h */
static void cleObjet(const Habitant *h, const char *quoi, char *k, size_t n) { snprintf(k, n, "%s:%s:%d", quoi, h->orig[0] ? h->orig : C.id, h->id); }
static void ouvrirBoutique(void) { if (H.cible >= 0 && H.cible < C.npnj) boutiqueOuvrir(&C.pnj[H.cible]); }
static void obstacleDegager(void) {
    if (H.degage < 0 || H.degage >= C.npnj) return;
    Habitant *h = &C.pnj[H.degage]; char k[80]; cleObjet(h, "degage", k, sizeof k);
    poserDrap(k); if (h->drapeau[0]) poserDrap(h->drapeau);
    if (H.degageQui >= 0 && H.degageQui < P.n) amiGain(&P.equipe[H.degageQui], 1);      /* il est fier de t'avoir aidé */
    H.degageT = 1; histoireCarte();
}
static void coffreDisparaitre(void) { if (H.coffre >= 0) H.coffreT = 1; }     /* après le texte : le coffre s'efface (histoireMaj) */
/* ---------------------------------------------------------------- les rochers qu'on pousse et les dalles (comme Animone 2D) */
static void rocherCle(const Habitant *h, char *pre, size_t n) { snprintf(pre, n, "rocher:%s:%d:", C.id, h->id); }
static int rocherIci(int x, int z) { for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_ROCHER && (int)C.pnj[i].tx == x && (int)C.pnj[i].tz == z) return 1; return 0; }
static void plaquesMaj(void) {           /* une dalle sous un rocher pose son drapeau (et l'enlève quand le rocher s'en va) */
    for (int i = 0; i < C.npnj; i++) {
        Habitant *p = &C.pnj[i]; if (p->sorte != HB_PLAQUE || !p->drapeau[0]) continue;
        int dessus = rocherIci((int)p->x, (int)p->z);
        if (dessus && !aDrap(p->drapeau)) { poserDrap(p->drapeau); infoBreve("Clac ! Le rocher s'enfonce dans la dalle."); }
        if (!dessus && aDrap(p->drapeau)) oterDrap(p->drapeau);
    }
}
static void rochersCharger(void) {        /* les rochers poussés gardent leur place (drapeau « rocher:<carte>:<id>:x:y ») */
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i]; if (h->sorte != HB_ROCHER) continue;
        char pre[64]; rocherCle(h, pre, sizeof pre); int x = h->rx0, z = h->rz0;
        for (int d = 0; d < P.ndrap; d++) if (!strncmp(P.drap[d], pre, strlen(pre))) sscanf(P.drap[d] + strlen(pre), "%d:%d", &x, &z);
        if (x < 0 || z < 0 || x >= C.L || z >= C.H) { x = h->rx0; z = h->rz0; }
        if (h->rx0 >= 0 && h->rz0 >= 0 && h->rx0 < C.L && h->rz0 < C.H) C.bloque[h->rz0][h->rx0] = (unsigned char)h->bloqueAvant;
        h->x = h->tx = x + .5f; h->z = h->tz = z + .5f; h->va = 0;
        h->bloqueAvant = C.bloque[z][x]; C.bloque[z][x] = 1;
    }
    plaquesMaj();
}
/* un rocher peut aller sur cette case : libre, à la même hauteur, sans personne, et pas sur une sortie (il la boucherait) */
static int sortieIci(int x, int z) { for (int i = 0; i < C.npass; i++) if (C.pass[i].porteL <= 0 && C.pass[i].x == x && C.pass[i].y == z) return 1; return 0; }
static int rocherLibre(const Habitant *h, int nx, int nz) {
    int x = (int)h->tx, z = (int)h->tz;
    if (nx < 0 || nz < 0 || nx >= C.L || nz >= C.H || C.bloque[nz][nx] || C.niv[nz][nx] != C.niv[z][x] || sortieIci(nx, nz)) return 0;
    for (int k = 0; k < C.npnj; k++) { const Habitant *o = &C.pnj[k]; if (o == h || o->cache || o->sorte == HB_PLAQUE || o->sorte == HB_MESSAGE || o->sorte == HB_SCENE || o->sorte == HB_LUMIERE) continue;
        if ((int)o->x == nx && (int)o->z == nz) return 0; }
    return 1;
}
static void rocherGlisser(Habitant *h, int nx, int nz) {      /* il glisse vers cette case, et la partie retient sa place */
    int x = (int)h->tx, z = (int)h->tz;
    C.bloque[z][x] = (unsigned char)h->bloqueAvant; h->bloqueAvant = C.bloque[nz][nx]; C.bloque[nz][nx] = 1;
    h->tx = nx + .5f; h->tz = nz + .5f; h->va = 3;
    char pre[64], k[96]; rocherCle(h, pre, sizeof pre);
    for (int d = P.ndrap - 1; d >= 0; d--) if (!strncmp(P.drap[d], pre, strlen(pre))) oterDrap(P.drap[d]);
    snprintf(k, sizeof k, "%s%d:%d", pre, nx, nz); poserDrap(k);
    plaquesMaj(); histoireCarte();
}
/* le joueur marche contre un rocher (direction dx, dz) : après un petit moment, il glisse d'une case si derrière c'est libre */
static void rocherPousser(float dx, float dz, float dt) {
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i]; if (h->sorte != HB_ROCHER || h->cache || h->va) continue;
        float rx = h->x - M.x, rz = h->z - M.z; int ax = fabsf(rx) > fabsf(rz);
        int sx = ax ? (rx > 0 ? 1 : -1) : 0, sz = ax ? 0 : (rz > 0 ? 1 : -1);
        if (fabsf(ax ? rx : rz) > 1.0f || fabsf(ax ? rz : rx) > .45f || dx * sx + dz * sz < .75f) { h->poussee = 0; continue; }
        if ((h->poussee += dt) < .35f) continue;
        h->poussee = 0;
        int nx = (int)h->tx + sx, nz = (int)h->tz + sz;
        if (!rocherLibre(h, nx, nz)) { if (M.infoT <= 0) infoBreve("Il est coincé ! Appuie sur A pour tenir le rocher, puis recule."); continue; }
        rocherGlisser(h, nx, nz);
        return;
    }
}
/* tenir un rocher (demande de steve, 2026-12-26 : un rocher poussé dans un angle ne pouvait plus bouger) : A devant lui le tient ; reculer le tire,
   avancer le pousse, A ou B le lâche. Tirer est l'inverse exact de pousser : une énigme ne peut donc plus se bloquer. */
#define ROC_BRAS .76f        /* du rocher au joueur, les mains dessus */
#define ROC_VITE 2.2f        /* cases par seconde quand on le tient */
static struct { int on, i, sx, sz, tire; float bute; char carte[40]; } ROC;       /* sx, sz : du joueur vers le rocher */
static int rocherTenu(void) { return ROC.on; }
static void rocherLacher(void) { ROC.on = 0; }
/* le joueur peut-il se tenir sur la case (x, z), les mains sur un rocher posé dans la case d'à côté (sens sx, sz) ? */
static int rocherAppui(int x, int z, int sx, int sz) {
    int rx = x + sx, rz = z + sz;
    if (x < 0 || z < 0 || x >= C.L || z >= C.H || rx < 0 || rz < 0 || rx >= C.L || rz >= C.H || sortieIci(x, z) || abs(C.niv[z][x] - C.niv[rz][rx]) > 1) return 0;
    float px = rx + .5f - sx * ROC_BRAS, pz = rz + .5f - sz * ROC_BRAS, h = hauteurNiv(C.niv[rz][rx]);
    return !caseMur(x, z, h) && !physRepousser(&px, &pz, .23f, h);
}
static int rocherPrendre(int i) {
    Habitant *h = &C.pnj[i]; if (h->va || M.monture || M.surf) return 0;
    float rx = h->x - M.x, rz = h->z - M.z; int ax = fabsf(rx) > fabsf(rz);
    for (int k = 0; k < 2; k++, ax = !ax) {          /* de face d'abord ; en diagonale, l'autre côté si le premier est pris */
        int sx = ax ? (rx > 0 ? 1 : -1) : 0, sz = ax ? 0 : (rz > 0 ? 1 : -1);
        if (fabsf(ax ? rx : rz) < .3f || !rocherAppui((int)h->tx - sx, (int)h->tz - sz, sx, sz)) continue;
        memset(&ROC, 0, sizeof ROC); ROC.on = 1; ROC.i = i; ROC.sx = sx; ROC.sz = sz; h->poussee = 0; snprintf(ROC.carte, sizeof ROC.carte, "%s", C.id);
        M.infoT = 0; return 1;
    }
    return 0;
}
/* à chaque image, à la place de la marche ; (vx, vz) : où le stick veut aller, l : sa force. 0 : on ne tient rien */
static int rocherTenirMaj(float vx, float vz, float l, float dt) {
    if (!ROC.on) return 0;
    Habitant *h = ROC.i < C.npnj ? &C.pnj[ROC.i] : NULL;
    if (!h || strcmp(ROC.carte, C.id) || h->sorte != HB_ROCHER || h->cache || M.monture || M.surf || hypotf(h->x - M.x, h->z - M.z) > 1.8f) { ROC.on = 0; return 0; }
    if (ROC.bute > 0) ROC.bute -= dt;
    float vers = l > .3f ? (vx * ROC.sx + vz * ROC.sz) / l : 0;
    if (!h->va && fabsf(vers) > .7f) {
        int s = vers > 0 ? 1 : -1, x = (int)h->tx, z = (int)h->tz, nx = x + s * ROC.sx, nz = z + s * ROC.sz;
        /* en tirant, le rocher vient sur la case du joueur, qui recule d'une case : elle doit être libre aussi */
        if (rocherLibre(h, nx, nz) && (s > 0 || rocherAppui(nx - ROC.sx, nz - ROC.sz, ROC.sx, ROC.sz))) { ROC.tire = s < 0; rocherGlisser(h, nx, nz); }
        else if (ROC.bute <= 0) { ROC.bute = 2.5f; infoBreve(s > 0 ? "Ça bloque derrière le rocher !" : "Pas la place de reculer !"); }
    }
    float dx = h->x - ROC.sx * ROC_BRAS - M.x, dz = h->z - ROC.sz * ROC_BRAS - M.z, d = hypotf(dx, dz), v = 2 * ROC_VITE * dt;
    if (d > v) { dx *= v / d; dz *= v / d; }
    M.x += dx; M.z += dz; M.angle = angleVers(M.angle, atan2f((float)ROC.sx, (float)ROC.sz), clampf(dt * 14, 0, 1));
    if (h->va || d > .01f) { M.marche += dt * 9; M.vitesse = ROC_VITE; } else { M.marche = 0; M.vitesse = 0; }
    M.course = 0;
    return 1;
}
static void rocherAide(void) {           /* ce qu'on peut faire, en bas de l'écran */
    if (!ROC.on || !enPromenade()) return;
    char b[120]; snprintf(b, sizeof b, "Recule : tirer     Avance : pousser     %s : lâcher", TACTILE ? "A" : BT_NOM[touches[ACT_OK]]);
    float w = largeurTexte(b, 22 * ECH) + 44 * ECH, y = ECR_H - 62 * ECH;
    rectR(ECR_L / 2 - w / 2, y, w, 44 * ECH, 22 * ECH, C4(0x8a5a2b, .95f)); rectR(ECR_L / 2 - w / 2 + 3 * ECH, y + 3 * ECH, w - 6 * ECH, 38 * ECH, 19 * ECH, C4(0xfffaf0, .95f));
    texteC(b, ECR_L / 2, y + 9 * ECH, 22 * ECH, C4(0x5a3a1c, 1));
}
/* ---------------------------------------------------------------- les scènes */
static int habitantId(int id) { for (int i = 0; i < C.npnj; i++) if (C.pnj[i].id == id && (C.pnj[i].sorte == HB_PNJ || C.pnj[i].sorte == HB_DRESSEUR)) return i; return -1; }
static void sceneFin(void) { if (SC.racine) cJSON_Delete(SC.racine); memset(&SC, 0, sizeof SC); SC.pnj = -1; histoireCarte(); }
static void sceneEtape(void) {
    for (;;) {
        cJSON *e = cJSON_GetArrayItem(SC.racine, SC.i);
        if (!e) { sceneFin(); sauvegarder(); return; }
        const char *t = jstr(e, "type", ""); int q = habitantId((int)jnum(e, "qui", 0)); Habitant *o = q >= 0 ? &C.pnj[q] : NULL;
        if (!strcmp(t, "dire")) {
            const char *nom = jstr(e, "nom", ""); if (!nom[0] && o) nom = o->nom;
            M.nlignes = 0; M.ligne = 0; direTexte(nom, jstr(e, "texte", "..."));
            if (M.nlignes) { SC.attendLignes = 1; return; }
        } else if (!strcmp(t, "marcher") && o) { o->va = 1; o->tx = (float)jnum(e, "x", o->x) + .5f; o->tz = (float)jnum(e, "y", o->z) + .5f; SC.pnj = q; return; }
        else if (!strcmp(t, "venir") && o) { o->va = 2; SC.pnj = q; return; }
        else if (!strcmp(t, "bulle") && o) { snprintf(o->emote, sizeof o->emote, "%s", jstr(e, "bulle", "!")); o->emoteT = 1.6f; SC.attente = .9f; return; }
        else if (!strcmp(t, "attendre")) { SC.attente = (float)jnum(e, "secondes", 1); if (SC.attente <= 0) SC.attente = .1f; return; }
        else if (!strcmp(t, "tourner")) {
            const char *d = jstr(e, "vers", "y+"); M.angle = d[0] == 'x' ? (d[1] == '+' ? PI / 2 : -PI / 2) : (d[1] == '+' ? 0 : PI);
        } else if (!strcmp(t, "actions")) {
            M.nlignes = 0; M.ligne = 0; H.qui = q >= 0 ? q : 0;
            actionsJouer(cJSON_GetObjectItem(e, "actions"));
            if (H.finale) { sceneFin(); if (M.nlignes) M.apresLignes = lancerFinale; else lancerFinale(); return; }   /* combat, aller : la scène s'arrête là */
            if (M.nlignes) { SC.attendLignes = 1; return; }
        } else if (!strcmp(t, "animone")) {
            int es = espIdx(jstr(e, "espece", ""));
            if (es >= 0 && premierDebout() >= 0) { int niv = (int)jnum(e, "niveau", 5); sceneFin(); combatDemarrer(es, niv); return; }
        }
        SC.i++;
    }
}
static void scenesCarte(void) { if (SC.on) sceneFin(); H.approche = -1; H.degage = -1; H.degageT = 0; H.coffre = -1; H.coffreT = 0; }
static void sceneLancer(Habitant *h) {
    if (SC.on || !h->repl) return;
    cJSON *r = cJSON_Parse(h->repl); if (!cJSON_IsArray(r)) { cJSON_Delete(r); return; }
    char k[80]; cleObjet(h, "vu", k, sizeof k);
    if (h->unefois) poserDrap(k);
    if (h->drapeau[0]) poserDrap(h->drapeau);
    memset(&SC, 0, sizeof SC); SC.on = 1; SC.racine = r; SC.pnj = -1;
    sceneEtape();
}
/* une case où un habitant peut aller : libre, pas d'eau, pas une marche de plus d'un cran, personne dessus */
static int pnjCaseLibre(const Habitant *h, int x, int z) {
    if (x < 0 || z < 0 || x >= C.L || z >= C.H || C.bloque[z][x] || solEau(C.sol[z][x])) return 0;
    if (fabsf(hauteurNiv(C.niv[z][x]) - hauteurSol(h->x, h->z)) > PAS_MAX) return 0;
    if ((int)floorf(M.x) == x && (int)floorf(M.z) == z) return 0;
    for (int i = 0; i < C.npnj; i++) { const Habitant *o = &C.pnj[i];
        if (o != h && !o->cache && (int)floorf(o->x) == x && (int)floorf(o->z) == z) return 0; }
    return 1;
}
/* ce que font les habitants tout seuls (« action » des cartes) : marcher au hasard, suivre un trajet, regarder autour */
static void habitantAgir(Habitant *h, float dt) {
    if (h->cache || h->sorte != HB_PNJ || h->action == PA_IMMOBILE) return;
    float dj = hypotf(M.x - h->x, M.z - h->z);
    if (M.nlignes || SC.on || dj < 1.3f || reactionOccupe(h)) { h->marche = 0; h->enRoute = 0; return; }      /* il s'arrête quand on lui parle ou qu'on est tout près */
    if (h->action == PA_REGARDE) {
        if ((h->attT -= dt) <= 0) { h->attT = 2 + (rand() % 30) / 10.f; h->tx = h->angle0 + ((rand() % 3) - 1) * .9f; }
        h->angle = angleVers(h->angle, h->tx, clampf(dt * 4, 0, 1)); return;
    }
    if (!h->enRoute) {
        if ((h->attT -= dt) > 0) { h->marche = 0; return; }
        int nx = (int)floorf(h->x), nz = (int)floorf(h->z);
        if (h->action == PA_HASARD) {         /* une case voisine, sans s'éloigner de plus de « rayon » de sa case de départ */
            static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; int k = rand() % 4;
            nx += D[k][0]; nz += D[k][1];
            if (abs(nx - h->rx0) > h->zone || abs(nz - h->rz0) > h->zone || !pnjCaseLibre(h, nx, nz)) { h->attT = .5f; return; }
            h->attT = 1 + (rand() % 25) / 10.f;
        } else {                              /* le trajet : le point suivant, en boucle ou aller-retour */
            int s = h->ipt + h->sens;
            if (s >= h->npts || s < 0) { if (h->boucle) s = (s + h->npts) % h->npts; else { h->sens = -h->sens; s = h->ipt + h->sens; } }
            if (s < 0 || s >= h->npts) return;
            int px = h->pts[s][0], pz = h->pts[s][1];      /* vers ce point, une case à la fois */
            int sx = (px > nx) - (px < nx), sz = (pz > nz) - (pz < nz);
            if (!sx && !sz) { h->ipt = s; h->attT = .6f; return; }
            if (sx && sz) { if (abs(px - nx) >= abs(pz - nz)) sz = 0; else sx = 0; }
            if (!pnjCaseLibre(h, nx + sx, nz + sz)) {
                if (sx && pnjCaseLibre(h, nx, nz + (pz > nz) - (pz < nz)) && pz != nz) { sz = (pz > nz) - (pz < nz); sx = 0; }
                else if (sz && px != nx && pnjCaseLibre(h, nx + (px > nx) - (px < nx), nz)) { sx = (px > nx) - (px < nx); sz = 0; }
                else { h->attT = .8f; return; } }
            nx += sx; nz += sz; h->attT = 0;
        }
        h->tx = nx + .5f; h->tz = nz + .5f; h->enRoute = 1;
    }
    float dx = h->tx - h->x, dz = h->tz - h->z, d = sqrtf(dx * dx + dz * dz), v = 1.6f * dt;
    if (d <= v) { h->x = h->tx; h->z = h->tz; h->enRoute = 0; if (h->action == PA_HASARD) h->marche = 0; return; }
    h->x += dx / d * v; h->z += dz / d * v; h->marche += dt * 9;
    h->angle = angleVers(h->angle, atan2f(dx, dz), clampf(dt * 10, 0, 1));
}
/* les habitants qui marchent pendant une scène, et les rochers qui glissent */
static int vvMaj(int i, Habitant *h, float dt); static void vieVillageMaj(float dt); static int vvCache(int i); static int vvParler(Habitant *h);      /* vie_village.h */
static void habitantsMaj(float dt) {
    vieVillageMaj(dt);
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        if (h->emoteT > 0) h->emoteT -= dt;
        if (!h->va) { if (!vvMaj(i, h, dt)) habitantAgir(h, dt); continue; }
        float tx = h->tx, tz = h->tz, arret = .02f, v = 2.6f * dt;
        if (h->va == 2) { tx = M.x; tz = M.z; arret = 1.1f; }
        if (h->va == 3) v = (ROC.on && ROC.i == i ? ROC_VITE : 5.f) * dt;      /* un rocher glisse vite ; tenu, au pas du joueur */
        float dx = tx - h->x, dz = tz - h->z, d = sqrtf(dx * dx + dz * dz);
        if (d <= arret + v) {
            if (h->va != 2) { h->x = tx; h->z = tz; }
            if (h->va == 2) { h->angle = atan2f(dx, dz); M.angle = atan2f(-dx, -dz); }
            h->va = 0; h->marche = 0; continue;
        }
        h->x += dx / d * v; h->z += dz / d * v;
        if (h->va != 3) { h->angle = angleVers(h->angle, atan2f(dx, dz), clampf(dt * 10, 0, 1)); h->marche += dt * 11; }
    }
}
static int cartesEstJoueur(const Habitant *h); static void duelDresseur(Habitant *o);   /* cartes.h */
static int boutiquesParler(Habitant *h);   /* boutiques.h */
/* un arbuste à baies : plein aujourd'hui ? le cueillir (le joueur, ou l'Animone en liberté : compagnon.h) ; 0 s'il est vide */
static int arbustePlein(const Habitant *h) { char k[80], p[80]; cleObjet(h, "arbuste", p, sizeof p); snprintf(k, sizeof k, "%s:%d", p, jourDuJeu()); return !aDrap(k); }
static int arbusteCueillir(Habitant *h, char *id, size_t cap) {
    char k[80], p[80]; cleObjet(h, "arbuste", p, sizeof p); snprintf(k, sizeof k, "%s:%d", p, jourDuJeu());
    if (aDrap(k)) return 0;
    for (int i = P.ndrap - 1; i >= 0; i--) if (!strncmp(P.drap[i], p, strlen(p))) oterDrap(P.drap[i]);   /* la cueillette d'hier */
    poserDrap(k);
    int n = lireDon(h->donne, id, cap); sacAjouter(id, n); return n;
}
static void fermeParler(Habitant *h); static void fermeDessinerObjet(Habitant *h, V3 p);      /* ferme.h */
static int evtHabitant(Habitant *h);      /* evenements3d.h */
static void museeBac(Habitant *h);      /* musee.h */
static void histoireParler(Habitant *h) {
    histoireCharger(); gestesDebut(h);
    char b[220]; int i = (int)(h - C.pnj);
    M.nlignes = 0; M.ligne = 0; M.apresLignes = NULL;
    if (cartesEstJoueur(h)) { duelDresseur(h); return; }      /* un joueur de cartes du Duel (cartes.h) */
    if (vvParler(h)) return;                                  /* le marché, l'hôte d'une fête ; un habitant qui dormait se lève (vie_village.h) */
    if (boutiquesParler(h)) return;                           /* Boutique des Exploits, marchand ambulant (boutiques.h) */
    if (evtHabitant(h)) return;                               /* « Des bonbons ou un sort ! » : une fois par jour, pendant un événement */
    switch (h->sorte) {
    case HB_PANNEAU: if (h->terrain && villagePanneau(h)) return;     /* le panneau d'un terrain du Village des Joueurs */
        for (int k = 0; k < h->ntexte; k++) dire(h->texte[k]); return;
    case HB_BOITE: villageBoite(h); return;
    case HB_VITRINE: vitrineVoir(h); return;
    case HB_MINIJEU: minijeuBorne(h); return;
    case HB_CONCOURS: concoursPupitre(h); return;
    case HB_MISSIONS: missionsOuvrir(); return;
    case HB_RAID: raidOuvrir(); return;
    case HB_PHOTOS: albumVillageOuvrir(); return;
    case HB_CHANTIER: chantierOuvrir(); return;
    case HB_COMMANDES: commandesOuvrir(); return;
    case HB_RECOLTE: recolteInteragir(); return;
    case HB_FERME: fermeParler(h); return;
    case HB_MUSEE: museeBac(h); return;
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
        H.coffre = i; H.coffreT = 0; H.coffreOuv = 0; M.apresLignes = coffreDisparaitre;      /* ouvert : il disparaîtra après le texte */
        for (int n = 0; n < h->ntexte; n++) dire(h->texte[n]);
        { char id[40]; int n = lireDon(h->donne, id, sizeof id); donner(id, n); }
        if (h->argent > 0) { P.argent += h->argent; snprintf(b, sizeof b, "Et %d pièces !", h->argent); dire(b); }
        return; }
    case HB_OBJET: {
        char k[80], id[40]; cleObjet(h, "objet", k, sizeof k); int n = lireDon(h->donne, id, sizeof id);
        poserDrap(k); if (h->drapeau[0]) poserDrap(h->drapeau);
        for (int t = 0; t < h->ntexte; t++) dire(h->texte[t]);
        snprintf(b, sizeof b, "Tu ramasses %d x %s !", n, objetNom(id)); dire(b); sacAjouter(id, n);
        if (h->argent > 0) { P.argent += h->argent; snprintf(b, sizeof b, "Et %d pièces !", h->argent); dire(b); }
        histoireCarte(); return; }
    case HB_ARBUSTE: {
        char id[40]; int n = arbusteCueillir(h, id, sizeof id);
        if (!n) { dire("Il n'y a plus de baies. Elles repoussent chaque jour !"); return; }
        snprintf(b, sizeof b, "Tu cueilles %d x %s !", n, objetNom(id)); dire(b);
        return; }
    case HB_ANIMONE:
        for (int k = 0; k < h->ntexte; k++) dire(h->texte[k]);
        if (!M.nlignes) { snprintf(b, sizeof b, "%s %s te barre la route !", h->gardien ? "Le gardien" : "Un", ESP[h->esp].nom); dire(b); }
        H.cible = i; M.apresLignes = lancerCombatCible; return;
    case HB_OBSTACLE: {          /* un Animone du bon type le dégage (comme Animone 2D) */
        char k[80]; cleObjet(h, "degage", k, sizeof k); int s = h->obst, qui = -1;
        if (aDrap(k)) { dire("La machine ronronne doucement."); return; }      /* la machine, déjà rallumée */
        for (int m = 0; m < P.n && qui < 0; m++) { if (P.equipe[m].pv <= 0) continue; Espece *e = &ESP[P.equipe[m].esp];
            for (int t = 0; t < e->ntypes; t++) if (!strcmp(e->types[t], OBST[s].type)) qui = m; }
        for (int n = 0; n < h->ntexte; n++) dire(h->texte[n]);
        if (!h->ntexte) dire(OBST[s].quoi);
        if (qui < 0) { int ty = typeIdx(OBST[s].type); snprintf(b, sizeof b, "Un Animone de type %s saurait sûrement s'en occuper...", ty >= 0 ? TYPES[ty].nom : OBST[s].type); dire(b); return; }
        snprintf(b, sizeof b, OBST[s].verbe, P.equipe[qui].surnom); dire(b);
        H.degage = i; H.degageQui = qui; M.apresLignes = obstacleDegager;
        return; }
    case HB_SOURCE:
        soignerEquipe();
        for (int n = 0; n < h->ntexte; n++) dire(h->texte[n]);
        if (!h->ntexte) dire("L'eau fraîche de la source redonne des forces à tes Animones !");
        return;
    case HB_ROCHER:
        for (int n = 0; n < h->ntexte; n++) dire(h->texte[n]);
        if (rocherPrendre(i)) return;            /* on le tient : le tirer, le pousser (rocherTenirMaj) */
        if (M.monture) { infoBreve("Descends d'abord de ta monture (Y)."); return; }
        if (!h->ntexte) { dire("Un gros rocher tout rond."); dire("En marchant dedans, on le pousse. En le tenant avec A, on le tire."); }
        return;
    case HB_MESSAGE: case HB_SCENE: case HB_LUMIERE: return;
    case HB_ATELIER: if (villageEtabli(h)) return; vieAtelier(h); return;                 /* vie.h : cuisinière, établi */
    case HB_FILON: filonMiner(h); return;
    case HB_LIVRE: livreParler(h); return;                                                /* maison_plus.h : le livre d'or */
    case HB_DRESSEUR: {
        char k[80]; cleDresseur(h, k, sizeof k);
        if (aDrap(k) && proposerRevanche(h, i)) return;
        if (aDrap(k)) { for (int n = 0; n < h->nvaincu; n++) { snprintf(b, sizeof b, "%s : %s", h->nom, h->vaincu[n]); dire(b); } return; }
        for (int n = 0; n < h->ntexte; n++) { snprintf(b, sizeof b, "%s : %s", h->nom, h->texte[n]); dire(b); }
        H.cible = i; M.apresLignes = lancerCombatCible; return; }
    default: break;
    }
    if (q3Parler(h)) return;                    /* une étape de quête, une quête à donner ou à rendre (quetes3d.h) */
    if (maisonParler(h)) return;                /* l'architecte, la décoratrice (maison_plus.h) */
    if (h->role[0] && vieParler(h)) return;     /* la fermière du ranch, la pension (vie.h) */
    if (h->repl) {           /* les répliques : la première dont la condition est vraie */
        cJSON *r = cJSON_Parse(h->repl); const cJSON *n = repliqueChoisie(r);
        const char *st = n ? jstr(cJSON_GetObjectItem(n, "si"), "type", "toujours") : "toujours";
        if (n && !(h->soigne && !strcmp(st, "toujours"))) {   /* une soigneuse soigne, sauf si elle a quelque chose à dire pour une quête */
            H.racine = r; H.qui = i; replNoeud(n); return;
        }
        cJSON_Delete(r);
    }
    for (int k = 0; k < h->ntexte; k++) { snprintf(b, sizeof b, "%s : %s", h->nom, h->texte[k]); dire(b); }
    if (h->cadeau[0]) {      /* « donne un objet » (éditeur de cartes) : une seule fois */
        char k[80]; cleObjet(h, "cadeau", k, sizeof k);
        if (!aDrap(k)) { poserDrap(k); donner(h->cadeau, h->cadeauN > 0 ? h->cadeauN : 1); }
    }
    M.soigneApres = h->soigne;
    if (h->nvend) { H.cible = i; M.apresLignes = ouvrirBoutique; }   /* un marchand : sa boutique, après son bonjour */
}

/* ---------------------------------------------------------------- l'état de la carte : qui est là, quelles barrières sont fermées */
static int marqueDe(const Habitant *h) {
    { int m = q3Marque(h); if (m) return m; }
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
        if (vvCache(i)) h->cache = 1;                                       /* il est chez lui, le marché est fermé (vie_village.h) */
        if (fantomeCache(h)) h->cache = 1;                                  /* un fantôme déjà battu (vivant.h) */
        if (h->sorte == HB_COFFRE) { char k[80]; cleObjet(h, "coffre", k, sizeof k); h->cache = h->cache || (aDrap(k) && H.coffre != i); }   /* ouvert : disparu */
        if (h->sorte == HB_OBJET) { char k[80]; cleObjet(h, "objet", k, sizeof k); h->cache = h->cache || aDrap(k); }
        if (h->sorte == HB_ANIMONE) { char k[80]; snprintf(k, sizeof k, "animone:%s:%d", C.id, h->id); h->cache = h->cache || aDrap(h->drapeau[0] ? h->drapeau : k); }
        if (h->sorte == HB_OBSTACLE && strcmp(OBST[h->obst].id, "machine")) { char k[80]; cleObjet(h, "degage", k, sizeof k); h->cache = h->cache || (aDrap(k) && H.degageT <= 0); }
        if ((h->sorte == HB_MESSAGE || h->sorte == HB_SCENE) && h->unefois) { char k[80]; cleObjet(h, "vu", k, sizeof k); h->cache = h->cache || aDrap(k); }
        int x = (int)h->x, z = (int)h->z;
        if ((h->sorte == HB_BARRIERE || h->sorte == HB_OBSTACLE) && x >= 0 && z >= 0 && x < C.L && z < C.H) C.bloque[z][x] = h->cache ? (unsigned char)h->bloqueAvant : 1;
        if (avant != h->cache && h->sorte == HB_DRESSEUR) { h->x = h->x0; h->z = h->z0; }
        H.marque[i] = h->cache ? 0 : marqueDe(h);
    }
    if (H.approche >= C.npnj) H.approche = -1;
    minijeuxCarte(); missionsCarte(); raidCarte(); q3Carte();
}
static void histoireCase(int x, int z) {
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        if (h->cache || (int)h->x != x || (int)h->z != z) continue;
        if (h->sorte == HB_SCENE && !h->autoScene) { sceneLancer(h); if (SC.on) return; }
        if (h->sorte == HB_MESSAGE) {         /* un texte, ou un habitant qui vient nous voir */
            char k[80]; cleObjet(h, "vu", k, sizeof k);
            if (h->unefois) poserDrap(k);
            if (h->drapeau[0]) poserDrap(h->drapeau);
            if (h->appelle) { int q = habitantId(h->appelle); if (q >= 0 && !C.pnj[q].cache && H.approche < 0) { H.approche = q; H.approcheT = .4f; } }
            M.nlignes = 0; M.ligne = 0;
            for (int n = 0; n < h->ntexte; n++) dire(h->texte[n]);
            histoireCarte(); return;
        }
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
#define CARNET_MAX 200
/* une quête qu'on pourrait commencer : elle a un donneur, dans un endroit déjà visité (ses autres conditions sont remplies) */
static int queteADecouvrir(int i) {
    char k[64]; if (QU[i].tuto || !QU[i].donCarte[0] || queteEtat(i) || !queteDispo(i)) return 0;
    snprintf(k, sizeof k, "visite:%s", QU[i].donCarte); return aDrap(k);
}
static int carnetListe(int *l, int max) {
    histoireCharger(); int n = 0;
    static const char *G[3] = {"histoire", "", "defi"};      /* l'histoire d'abord, puis l'entraide, puis les défis ; ce qui est à rendre en tête */
    for (int pass = 0; pass < 7; pass++) for (int i = 0; i < NQU && n < max; i++) {
        int e = queteEtat(i), g = !strcmp(QU[i].genre, G[0]) ? 0 : !strcmp(QU[i].genre, G[2]) ? 2 : 1;
        if (H.carnetCat == 0) { if (pass == 0 ? e == 2 : e == 1 && pass == 1 + g + (QU[i].tuto ? 3 : 0)) l[n++] = i; }
        else if (H.carnetCat == 1) { if (pass == g && queteADecouvrir(i)) l[n++] = i; }
        else if (pass == (QU[i].tuto ? 1 : 0) && e == 3) l[n++] = i; }
    return n;
}
static void carnetOuvrir(void) { H.carnet = 1; H.carnetSel = 0; H.carnetTop = 0; H.carnetCat = 0; }
static void carnetOnglet(int d) { H.carnetCat = (H.carnetCat + d + 3) % 3; H.carnetSel = H.carnetTop = 0; sfx_move(); }
static int carnetOngletX(int k) { return 610 + k * 212; }      /* les trois onglets, en haut à droite (toile) */
static void q3SuivreBascule(int i);     /* quetes3d.h */
/* la première quête affichée (7 à l'écran) : la quête choisie reste visible, sans faire sauter la liste */
static int carnetHaut(int n) {
    if (H.carnetTop > n - 7) H.carnetTop = n - 7;
    if (H.carnetTop < 0) H.carnetTop = 0;
    if (H.carnetSel < H.carnetTop) H.carnetTop = H.carnetSel;
    if (H.carnetSel >= H.carnetTop + 7) H.carnetTop = H.carnetSel - 6;
    return H.carnetTop;
}
static void carnetDessiner2D(void); static void carnetToile(float x, float y, float *tx, float *ty);   /* menus2d.h */

/* ---------------------------------------------------------------- chaque image */
static int histoireMaj(float dt) {
    habitantsMaj(dt);
    if (H.degageT > 0 && (H.degageT -= dt * 1.4f) <= 0) { H.degage = -1; histoireCarte(); }     /* l'obstacle s'efface, puis disparaît */
    if (H.coffre >= 0 && H.coffreOuv < 1) H.coffreOuv = fminf(1, H.coffreOuv + dt * 2.2f);
    if (H.coffreT > 0 && (H.coffreT -= dt * 1.6f) <= 0) { H.coffre = -1; H.coffreT = 0; histoireCarte(); }   /* le coffre ouvert rapetisse, puis disparaît */
    if (SC.on) {
        M.vitesse = 0; M.marche = 0;
        if (SC.attendLignes) { SC.attendLignes = 0; SC.i++; sceneEtape(); return SC.on; }   /* (mondeMaj attend la fin des lignes) */
        if (SC.attente > 0) { if ((SC.attente -= dt) <= 0) { SC.i++; sceneEtape(); } return SC.on; }
        if (SC.pnj >= 0) { if (!C.pnj[SC.pnj].va) { SC.pnj = -1; SC.i++; sceneEtape(); } return SC.on; }
        return 1;
    }
    if (!M.nlignes && !MN.page && H.approche < 0) for (int i = 0; i < C.npnj; i++) {   /* une scène qui se lance toute seule */
        Habitant *h = &C.pnj[i]; if (h->sorte == HB_SCENE && h->autoScene && !h->cache) { sceneLancer(h); if (SC.on) return 1; }
    }
    if (H.carnet) {
        int l[CARNET_MAX], n = carnetListe(l, CARNET_MAX), rien = 0;
        if (IN.haut && n) H.carnetSel = (H.carnetSel + n - 1) % n;
        if (IN.bas && n) H.carnetSel = (H.carnetSel + 1) % n;
        if (IN.lb || IN.rb || IN.gauche || IN.droite) { carnetOnglet(IN.lb || IN.gauche ? -1 : 1); return 1; }
        if (TACTILE && IN.balaye) { carnetOnglet(IN.balaye > 0 ? 1 : -1); return 1; }
        if (IN.tap) { float tx, ty; carnetToile(IN.tx, IN.ty, &tx, &ty);     /* au doigt : toucher une quête la choisit */
            if (TACTILE && tx >= 50 && tx <= 220 && ty <= 84) { H.carnet = 0; return 1; }      /* le bouton Retour */
            for (int k = 0; k < 3; k++) if (tx >= carnetOngletX(k) && tx < carnetOngletX(k) + 202 && ty >= 78 && ty <= 122) { carnetOnglet(k - H.carnetCat); return 1; }
            int top = carnetHaut(n), k = (int)((ty - 110) / 78);
            if (tx >= 50 && tx <= 570 && ty >= 110 && k >= 0 && k < 7 && top + k < n) { H.carnetSel = top + k; return 1; }
            if (tx >= 610 && ty >= 128) rien = 1; }
        if (H.carnetCat == 0 && n && H.carnetSel < n && !QU[l[H.carnetSel]].tuto) { float tx = -1, ty = -1; if (IN.tap) carnetToile(IN.tx, IN.ty, &tx, &ty);
            if (IN.a || (tx >= 640 && tx <= 900 && ty >= 572 && ty <= 634)) { q3SuivreBascule(l[H.carnetSel]); return 1; } }
        int d = TACTILE && n > 7 ? glisseLignes(62 * ECH) : 0;                /* glisser : les quêtes d'avant, d'après */
        if (d) { H.carnetTop -= d; if (H.carnetTop > n - 7) H.carnetTop = n - 7; if (H.carnetTop < 0) H.carnetTop = 0;
            if (H.carnetSel < H.carnetTop) H.carnetSel = H.carnetTop; if (H.carnetSel >= H.carnetTop + 7) H.carnetSel = H.carnetTop + 6; }
        if (IN.b || IN.menu || IN.a || (IN.tap && !TACTILE && !rien)) H.carnet = 0;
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
            if (d > 1.1f) { float v = fminf(3.2f * dt, d - 1.05f); h->x += dx / d * v; h->z += dz / d * v; h->marche += dt * 11; }
            else { h->marche = 0; M.angle = atan2f(-dx, -dz); int i = H.approche; H.approche = -1; histoireParler(&C.pnj[i]); }
        }
        return 1;
    }
    if (VUE_DRESSEURS && !M.nlignes) for (int i = 0; i < C.npnj; i++) if (dresseurVoit(&C.pnj[i])) { H.approche = i; H.approcheT = 0; return 1; }
    return 0;
}

/* ---------------------------------------------------------------- dessin */
static Mesh BARRIERE_M, LEVIER_M, LEVIER_BAS_M, DALLE_M, COFFRE_M, COUVERCLE_M, OBJET_M, ARBUSTE_M, BAIES_M;
static Mesh OBST_M[NOBST], FLAMME_M, SOURCE_M, EAU_SOURCE_M, ROCHER_M, HALO_M;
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
    /* les obstacles (comme les dessins d'Animone 2D) */
    for (int k = 0; k < 7; k++) { float a = k * 0.9f, r = k ? .3f : 0;      /* ronces : des buissons sombres hérissés d'épines */
        cSphere(&c, transfo(v3(cosf(a) * r, .3f + (k % 2) * .12f, sinf(a) * r * .7f), v3(0, 0, 0), v3(.3f, .26f, .3f)), couleurHex(k % 2 ? "#2f5a2a" : "#3c6b34"), 0, 8, 5); }
    for (int k = 0; k < 16; k++) { float a = k * 2.4f, y = .2f + (k % 4) * .12f;
        cTronc(&c, transfo(v3(cosf(a) * .42f, y, sinf(a) * .34f), v3(sinf(a) * 70, 0, cosf(a) * 70), v3(1, .16f, 1)), .025f, 0, couleurHex("#8a3a3a"), 0, 4); }
    OBST_M[0] = envoyer(&c);
    cSphere(&c, transfo(v3(0, .42f, 0), v3(0, 20, 0), v3(.52f, .44f, .48f)), couleurHex("#8d877c"), 0, 9, 6);   /* rocher fissuré */
    cSphere(&c, transfo(v3(.2f, .7f, .1f), v3(0, 0, 0), v3(.22f, .16f, .22f)), couleurHex("#9a948a"), 0, 7, 4);
    for (int k = 0; k < 4; k++) cBoite(&c, transfo(v3(-.05f + k * .06f, .45f + (k % 2 ? .1f : -.08f), .47f), v3(0, 0, 50 - k * 35), v3(.12f, .015f, .02f)), couleurHex("#3a332c"), 0);
    OBST_M[1] = envoyer(&c);
    cBoite(&c, transfo(v3(0, .45f, 0), v3(0, 15, 0), v3(.45f, .45f, .4f)), couleurHex("#bfe6f7"), .35f);         /* glace */
    cBoite(&c, transfo(v3(.15f, .95f, .05f), v3(0, 40, 0), v3(.22f, .12f, .2f)), couleurHex("#d8f2ff"), .35f);
    OBST_M[2] = envoyer(&c);
    for (int k = 0; k < 3; k++) cTronc(&c, transfo(v3(0, .1f, 0), v3(90, k * 60, 0), v3(1, .8f, 1)), .07f, .07f, couleurHex("#6b4424"), 0, 6);   /* feu : des bûches */
    cSphere(&c, transfo(v3(0, .03f, 0), v3(0, 0, 0), v3(.45f, .04f, .45f)), couleurHex("#3a2a20"), 0, 10, 3);
    OBST_M[3] = envoyer(&c);
    for (int k = 0; k < 5; k++) { float a = k * 1.26f;                    /* les flammes (elles dansent) */
        cTronc(&c, transfo(v3(cosf(a) * .15f * (k > 0), .35f, sinf(a) * .15f * (k > 0)), v3(0, 0, 0), v3(1, k ? .45f : .7f, 1)), k ? .1f : .16f, 0, couleurHex(k % 2 ? "#ffb02e" : "#ff6a1e"), 1, 6); }
    FLAMME_M = envoyer(&c);
    for (int k = 0; k < 22; k++) { float a = k * 2.4f, r = (k % 5) * .1f, y = .12f + (4 - k % 5) * .1f;   /* un tas de feuilles */
        cSphere(&c, transfo(v3(cosf(a) * r, y, sinf(a) * r), v3(k * 17, k * 40, 0), v3(.2f, .06f, .13f)), couleurHex(k % 3 == 0 ? "#e08a2e" : k % 3 == 1 ? "#d0632a" : "#c9a23a"), 0, 6, 3); }
    OBST_M[4] = envoyer(&c);
    cBoite(&c, transfo(v3(0, .45f, 0), v3(0, 0, 0), v3(.4f, .45f, .3f)), couleurHex("#6f7682"), 0);               /* machine */
    cBoite(&c, transfo(v3(0, .6f, .31f), v3(0, 0, 0), v3(.22f, .14f, .02f)), couleurHex("#22303a"), 0);
    cTronc(&c, transfo(v3(.25f, 1.0f, 0), v3(0, 0, 0), v3(1, .2f, 1)), .03f, .03f, couleurHex("#4a4f58"), 0, 5);
    OBST_M[5] = envoyer(&c);
    cSphere(&c, transfo(v3(0, .32f, 0), v3(0, 0, 0), v3(.34f, .3f, .34f)), couleurHex("#9a7cc4"), 0, 10, 6);     /* l'Animone grognon */
    for (int k = -1; k <= 1; k += 2) {
        cSphere(&c, transfo(v3(k * .12f, .4f, .29f), v3(0, 0, 0), v3(.06f, .05f, .03f)), couleurHex("#ffffff"), 0, 6, 4);
        cSphere(&c, transfo(v3(k * .12f, .39f, .31f), v3(0, 0, 0), v3(.03f, .03f, .02f)), couleurHex("#1a1420"), 0, 6, 4);
        cBoite(&c, transfo(v3(k * .12f, .48f, .3f), v3(0, 0, k * 25), v3(.08f, .015f, .015f)), couleurHex("#3a2a4a"), 0);
        cSphere(&c, transfo(v3(k * .22f, .58f, 0), v3(0, 0, 0), v3(.07f, .12f, .07f)), couleurHex("#8a6cb4"), 0, 6, 4); }
    cBoite(&c, transfo(v3(0, .24f, .3f), v3(0, 0, 0), v3(.07f, .012f, .01f)), couleurHex("#3a2a4a"), 0);
    OBST_M[6] = envoyer(&c);
    cSphere(&c, transfo(v3(0, .6f, 0), v3(0, 0, 0), v3(.55f, .6f, .55f)), couleurHex("#1a1424"), 0, 10, 6);       /* voile d'ombre */
    OBST_M[7] = envoyer(&c);
    for (int k = 0; k < 9; k++) cBoite(&c, transfo(v3((k % 3 - 1) * .2f, .1f + (k / 3) * .14f, ((k * 7) % 3 - 1) * .15f), v3(k * 23, k * 41, k * 11), v3(.16f, .05f, .1f)), couleurHex(k % 2 ? "#7a6a5a" : "#8a8f96"), 0);
    OBST_M[8] = envoyer(&c);                                                                                     /* ferraille */
    cSphere(&c, transfo(v3(0, .04f, 0), v3(0, 0, 0), v3(.5f, .08f, .5f)), couleurHex("#ff5a1e"), .9f, 10, 3);     /* lave */
    OBST_M[9] = envoyer(&c);
    cTronc(&c, transfo(v3(0, .03f, 0), v3(0, 0, 0), v3(1, .06f, 1)), .48f, .48f, couleurHex("#e8c24a"), .8f, 16);   /* sceau */
    cBoite(&c, transfo(v3(0, .07f, 0), v3(0, 45, 0), v3(.22f, .02f, .22f)), couleurHex("#fff2b0"), 1);
    OBST_M[10] = envoyer(&c);
    for (int k = 0; k < 10; k++) { float a = k * PI / 5;                  /* la source : un cercle de pierres et l'eau qui brille */
        cSphere(&c, transfo(v3(cosf(a) * .45f, .08f, sinf(a) * .45f), v3(0, k * 30, 0), v3(.13f, .1f, .11f)), couleurHex(k % 2 ? "#9a948a" : "#857f75"), 0, 6, 4); }
    SOURCE_M = envoyer(&c);
    cTronc(&c, transfo(v3(0, .06f, 0), v3(0, 0, 0), v3(1, .02f, 1)), .4f, .4f, couleurHex("#7fd6ff"), .6f, 14);
    EAU_SOURCE_M = envoyer(&c);
    cSphere(&c, transfo(v3(0, .4f, 0), v3(0, 0, 0), v3(.42f, .4f, .42f)), couleurHex("#a39b8d"), 0, 10, 7);       /* un rocher rond, qu'on pousse */
    cSphere(&c, transfo(v3(-.15f, .62f, .2f), v3(0, 0, 0), v3(.12f, .08f, .1f)), couleurHex("#7f9a5a"), 0, 6, 4);   /* un peu de mousse */
    ROCHER_M = envoyer(&c);
    cSphere(&c, m4id(), couleurHex("#ffffff"), 1, 10, 6); HALO_M = envoyer(&c);
}
static void histoireDessiner3D(void) {
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        V3 p = v3(h->x, hauteurSol(h->x, h->z), h->z);
        DESSIN_AUTOUR_ON = h->tourne && h->sorte != HB_ANIMONE && h->sorte != HB_BARRIERE && h->sorte != HB_ATELIER && h->sorte != HB_LIVRE;
        if (DESSIN_AUTOUR_ON) DESSIN_AUTOUR = m4mul(m4trans(p), m4mul(m4rotY(h->angle), m4trans(vmul(p, -1))));
        switch (h->sorte) {
        case HB_BARRIERE: if (!h->cache) dessinerM(&BARRIERE_M, m4mul(m4trans(p), m4rotY(h->tourne ? h->angle : fabsf(h->rx) > 0 ? PI / 2 : 0))); break;
        case HB_INTERRUPTEUR: dessinerM(aDrap(h->drapeau) ? &LEVIER_BAS_M : &LEVIER_M, m4trans(p)); break;
        case HB_COFFRE: if (!h->cache) { char k[80]; cleObjet(h, "coffre", k, sizeof k);
            float f = H.coffre == i && H.coffreT > 0 ? H.coffreT : 1;      /* ouvert : il rapetisse en tournant, puis disparaît */
            M4 m = m4mul(m4trans(p), m4mul(m4rotY((1 - f) * 4), m4echelle(v3(f, f, f)))); 
            if (meublePoser("coffre-carte", m, 1, aDrap(k) ? H.coffreOuv : 0)) break;      /* son modèle (admin → Meubles 3D), son couvercle qui se lève */
            dessinerM(&COFFRE_M, m);
            dessinerM(&COUVERCLE_M, m4mul(m, m4mul(m4trans(v3(0, .4f, -.21f)), m4rotX(aDrap(k) ? -1.9f : 0)))); } break;
        case HB_OBJET: if (!h->cache) dessinerM(&OBJET_M, m4mul(m4trans(vadd(p, v3(0, .05f * sinf(TEMPS * 3 + i), 0))), m4rotY(TEMPS + i))); break;
        case HB_ARBUSTE: if (!h->cache) { char k[80], q[80]; cleObjet(h, "arbuste", q, sizeof q); snprintf(k, sizeof k, "%s:%d", q, jourDuJeu());
            dessinerM(&ARBUSTE_M, m4trans(p)); if (!aDrap(k)) dessinerM(&BAIES_M, m4trans(p)); } break;
        case HB_PLAQUE: if (!h->cache) dessiner(&DALLE_M, m4trans(p), 1, 1, aDrap(h->drapeau) ? .8f : 1, 1); break;
        case HB_ANIMONE: if (!h->cache) {
            Espece *e = espece(h->esp); float k = (h->gardien ? 1.25f : .7f) * e->echelle;   /* un gardien est plus grand */
            lecteurJouer(&h->lect, &e->modele, "attente"); lecteurAvancer(&h->lect, 1.f / 60);
            h->angle = angleVers(h->angle, atan2f(M.x - h->x, M.z - h->z), .03f);
            dessinerVariante(e, h->variante, m4mul(m4trans(p), m4mul(m4rotY(h->angle), m4echelle(v3(k, k, k)))), &h->lect, lodPourDistance(vlen(vsub(p, CAM))), 1, 1, 1, 1);
            dessinerOmbre(p, .45f * k);
        } break;
        case HB_OBSTACLE: if (!h->cache) {
            float f = H.degage == i && H.degageT > 0 ? H.degageT : 1;      /* il s'efface quand on le dégage */
            int so = h->obst; char k[80]; cleObjet(h, "degage", k, sizeof k); int allume = so == 5 && aDrap(k);
            M4 m = m4mul(m4trans(p), m4echelle(v3(f, f, f)));
            if (so == 6) m = m4mul(m4trans(vadd(p, v3(0, fabsf(sinf(TEMPS * 2.5f)) * .05f, 0))), m4mul(m4rotY(atan2f(M.x - h->x, M.z - h->z)), m4echelle(v3(f, f, f))));
            if (so == 2 || so == 7) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); dessiner(&OBST_M[so], m, 1, 1, 1, (so == 2 ? .8f : .9f) * f); glDisable(GL_BLEND); }
            else dessiner(&OBST_M[so], m, 1, 1, 1, 1);
            if (so == 3) { float t = 1 + .15f * sinf(TEMPS * 13 + i) + .08f * sinf(TEMPS * 21); dessinerM(&FLAMME_M, m4mul(m, m4echelle(v3(1, t, 1)))); }
            if (allume) dessiner(&HALO_M, m4mul(m4trans(vadd(p, v3(0, .6f, .32f))), m4echelle(v3(.08f, .08f, .08f))), .5f, 2, .6f, 1);
        } break;
        case HB_SOURCE: {
            dessinerM(&SOURCE_M, m4trans(p));
            dessiner(&EAU_SOURCE_M, m4mul(m4trans(p), m4echelle(v3(1 + .03f * sinf(TEMPS * 2), 1, 1 + .03f * sinf(TEMPS * 2)))), 1, 1, 1, 1);
            for (int b = 0; b < 3; b++) { float t = fmodf(TEMPS * .7f + b * .33f, 1);   /* de petites bulles brillantes qui montent */
                dessiner(&HALO_M, m4mul(m4trans(vadd(p, v3(sinf(b * 2.1f) * .2f, .1f + t * .7f, cosf(b * 2.1f) * .2f))), m4echelle(v3(.035f, .035f, .035f))), .8f, 1, 1.2f, 1); }
        } break;
        case HB_ATELIER: case HB_FILON: vieDessinerObjet(h, p); break;
        case HB_LIVRE: livreDessiner(h, p); break;
        case HB_BOITE: villageDessinerBoite(h, p); break;
        case HB_VITRINE: vitrineDessiner(h); break;
        case HB_MINIJEU: case HB_CONCOURS: minijeuDessinerObjet(h, p); break;
        case HB_MISSIONS: missionsDessinerObjet(h, p); break;
        case HB_RAID: raidDessinerObjet(h, p); break;
        case HB_PHOTOS: albumPanneauDessiner(h, p); break;
        case HB_CHANTIER: chantier3dDessiner(h, p); break;
        case HB_COMMANDES: commandesDessinerObjet(h, p); break;
        case HB_RECOLTE: break;                /* recolte.h */
        case HB_FERME: fermeDessinerObjet(h, p); break;
        case HB_MUSEE: break;                  /* musee.h (museeDessiner3D) */
        case HB_ROCHER: dessinerM(&ROCHER_M, m4mul(m4trans(p), m4rotY(h->id * 1.3f))); break;
        case HB_LUMIERE: {      /* une lumière qui s'allume le soir (toujours dans une grotte ou une maison) */
            float n = C.interieur || C.amb.nuit > .5f ? 1 : nuitFacteur(); if (n < .05f) break;      /* (sa lumière et son halo : eclairage.h) */
            if (C.maison || h->id >= 97100) break;       /* chez soi, la lumière suffit : pas de boule dans la pièce */
            V3 q = vadd(p, v3(0, 1.4f, 0)); dessiner(&HALO_M, m4mul(m4trans(q), m4echelle(v3(.1f, .1f, .1f))), h->lum.x * 1.3f, h->lum.y * 1.3f, h->lum.z * 1.3f, 1);
        } break;
        default: break;
        }
        DESSIN_AUTOUR_ON = 0;
    }
}
static void bulleTexte(float x, float y, const char *t, unsigned fond, unsigned coul) {
    float w = largeurTexte(t, 30 * ECH) + 26 * ECH;
    rectR(x - w / 2, y - 46 * ECH, w, 44 * ECH, 14 * ECH, C4(0x2b2236, .9f));
    rectR(x - w / 2 + 3 * ECH, y - 43 * ECH, w - 6 * ECH, 38 * ECH, 12 * ECH, C4(fond, 1));
    texteC(t, x, y - 42 * ECH, 30 * ECH, C4(coul, 1));
}
static void histoireDessiner2D(void) {
    float x, y; rocherAide();
    for (int i = 0; i < C.npnj; i++) {      /* les bulles : « ! » d'un dresseur qui a vu le joueur, quête à prendre ou à rendre */
        Habitant *h = &C.pnj[i]; if (h->cache) continue;
        int m = H.approche == i && H.approcheT < 1.4f ? 3 : H.marque[i];
        if (!m || !versEcran(v3(h->x, hauteurSol(h->x, h->z) + 1.45f, h->z), &x, &y)) continue;
        float d = vlen(vsub(v3(h->x, 0, h->z), v3(M.x, 0, M.z))); if (d > 16) continue;
        bulleTexte(x, y - (m == 3 ? fabsf(sinf(H.approcheT * 9)) * 8 * ECH : 0), m == 2 ? "?" : "!", m == 3 ? 0xffffff : 0xffe27a, m == 3 ? 0xe0533d : 0x5a3a1c);
    }
    for (int i = 0; i < C.npnj; i++) {      /* la petite bulle d'une scène (« ! », « ? », cœur) */
        Habitant *h = &C.pnj[i]; if (h->emoteT <= 0 || !versEcran(v3(h->x, hauteurSol(h->x, h->z) + 1.45f, h->z), &x, &y)) continue;
        const char *t = h->emote; if (!strcmp(t, "<3") || !strcmp(t, "coeur") || !strcmp(t, "cœur") || !strcmp(t, "♥")) t = "<3";
        bulleTexte(x, y - fabsf(sinf(h->emoteT * 8)) * 6 * ECH, t, 0xffffff, t[0] == '<' ? 0xe0533d : 0x5a3a1c);
    }
    if (H.noeud && H.nrep && !M.nlignes) {
        const char *qui = H.qui >= 0 ? C.pnj[H.qui].nom : "";
        boiteDialogue("");
        float bx = 60 * ECH, bh = 130 * ECH, by = ECR_H - bh - 24 * ECH;
        char qt[240]; snprintf(qt, sizeof qt, "%s", jstr((cJSON *)H.noeud, "question", "")); int qe = exprEtiquette(qt);
        texteBloc(qt[0] ? dialogueDessiner(qt, qe, qui, bx, by) : "", bx + 28 * ECH, by + 22 * ECH, ECR_L - 176 * ECH, 27 * ECH, C4(0x2b2236, 1));
        float w = 460 * ECH, qx = ECR_L - w - 60 * ECH, qy = ECR_H - 170 * ECH - H.nrep * 58 * ECH;
        panneau(qx - 14 * ECH, qy - 14 * ECH, w + 28 * ECH, H.nrep * 58 * ECH + 22 * ECH);
        for (int i = 0; i < H.nrep; i++) {
            const cJSON *r = cJSON_GetArrayItem(cJSON_GetObjectItem(H.noeud, "reponses"), H.idx[i]); int sel = i == H.sel;
            rectR(qx, qy + i * 58 * ECH, w, 52 * ECH, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (sel) rectR(qx, qy + i * 58 * ECH, 8 * ECH, 52 * ECH, 4 * ECH, C4(0xe8642c, 1));
            texte(jstr((cJSON *)r, "texte", "?"), qx + 24 * ECH, qy + i * 58 * ECH + 12 * ECH, 25 * ECH, C4(0x2b2236, 1));
        }
    }
    if (H.carnet) carnetDessiner2D();       /* le carnet d'Animone 2D (menus2d.h) */
}
