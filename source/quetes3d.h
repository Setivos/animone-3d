/* quetes3d.h — les quêtes de la 3D (steve, 2026-12-23 : « une nouvelle zone avec son champion, des quêtes d'habitants et une fin de chapitre »,
   « accent sur ajouter des quêtes ou améliorer celles qui existent »). quetes.json reste la copie d'Animone 2D ; contenu/quetes3d.json y ajoute :
   - « quetes » : des quêtes nouvelles, écrites en un seul endroit : qui la donne (donneur), ce qu'il dit (debut, attente, fin), ses étapes, ses récompenses ;
   - « ameliorations » : les mêmes champs, posés par-dessus une quête d'Animone 2D (par son id) ;
   - des étapes de plus : parler (à quelqu'un : une question, un combat, un objet à donner ou à recevoir), aller (à un endroit), chercher (des choses
     cachées sur une carte), faire (photographier, attraper, danser… compté pendant l'étape) ;
   - « acteurs » : des habitants que les quêtes ajoutent aux cartes ; « acces » : une porte ajoutée à une carte ; sans changer les fichiers des cartes ;
   - « chapitres » : l'écran « Fin du chapitre » ; « couleurs » : un pays sans couleurs, qui les retrouve (PEINT de rendu.h) ;
     « niveaux » : une région dont les niveaux suivent ceux de l'équipe.
   Une étape faite reste faite : drapeau « etape:<quête>:<n> » (n depuis 0). Une quête est suivie : « qsuivie:<id> » (« qsuivie:non » : aucune).
   Pendant les tests, seulement si Q3.force (q3Recharger). Inclus après jeux3d.h. */
#pragma once

#define Q3_ID 98000                 /* les habitants ajoutés par les quêtes : Q3_ID + leur rang dans « acteurs » */
#define Q3_LIEUX 24
static struct {
    cJSON *j; int lu, force;
    float t, bravoT; char bravo[200];                    /* le prochain coup d'œil aux étapes ; « Étape réussie » */
    int refus;                                           /* 1 + la quête qu'on vient de refuser : cet habitant reprend sa conversation habituelle */
    int chap; float chapT;                               /* 1 + le chapitre qu'on vient de finir (l'écran de fin) */
    unsigned suivVu; int suivie, suivNon;                /* la quête suivie (-1 : aucune) */
    char lieuCle[96]; int nlieu; struct { int x, z; } lieu[Q3_LIEUX];      /* les choses à trouver sur cette carte */
    char routeCle[96], routeNom[48]; int routeOk; float routeX, routeZ;    /* par où aller vers une autre carte */
    int ecartNiv; float peint[3]; int peintIci;
} Q3 = {.suivie = -1};

static cJSON *q3J(void) {
    if (!Q3.lu) { Q3.lu = 1; Q3.j = AUTOTEST && !Q3.force ? NULL : lireJSON("quetes3d.json"); }
    return Q3.j;
}
static cJSON *q3Reg(const char *k) { return cJSON_GetObjectItem(cJSON_GetObjectItem(q3J(), "reglages"), k); }
/* relire les quêtes (les tests ; avec ou sans quetes3d.json) */
static void q3Recharger(int force) {
    Q3.force = force; Q3.lu = 0; Q3.j = NULL; Q3.suivVu = 0; Q3.suivie = -1; Q3.lieuCle[0] = Q3.routeCle[0] = 0; Q3.chap = 0; Q3.refus = 0;
    NQU = -1; NTUTO = NBADGES = 0; histoireCharger();
}

/* ---------------------------------------------------------------- lire les quêtes (appelé par histoireCharger) */
static void q3Fusionner(cJSON *j) {
    cJSON *J = q3J(), *l = cJSON_GetObjectItem(j, "quetes"), *q, *a, *c; if (!J || !l) return;
    cJSON_ArrayForEach(q, l) if ((a = cJSON_GetObjectItem(cJSON_GetObjectItem(J, "ameliorations"), jstr(q, "id", "?"))) != NULL && !cJSON_IsFalse(cJSON_GetObjectItem(a, "actif"))) {
        cJSON_ArrayForEach(c, a) { cJSON_DeleteItemFromObject(q, c->string); cJSON_AddItemToObject(q, c->string, cJSON_Duplicate(c, 1)); }
        cJSON_AddTrueToObject(q, "riche");
    }
    cJSON_ArrayForEach(q, cJSON_GetObjectItem(J, "quetes")) if (!cJSON_IsFalse(cJSON_GetObjectItem(q, "actif"))) {
        cJSON *n = cJSON_Duplicate(q, 1); cJSON_AddTrueToObject(n, "riche"); cJSON_AddItemToArray(l, n); }
}
static void q3Lire(Quete *u, cJSON *q) {
    int i = (int)(u - QU); cJSON *d = cJSON_GetObjectItem(q, "donneur"), *e;
    u->riche = cJSON_IsTrue(cJSON_GetObjectItem(q, "riche"));
    snprintf(u->genre, sizeof u->genre, "%s", jstr(q, "genre", "habitant")); snprintf(u->si, sizeof u->si, "%s", jstr(q, "si", ""));
    snprintf(u->donCarte, sizeof u->donCarte, "%s", jstr(d, "carte", "")); snprintf(u->donQui, sizeof u->donQui, "%s", jstr(d, "qui", ""));
    if (!u->riche || !cJSON_GetObjectItem(q, "etapes")) return;
    int k = 0; cJSON_ArrayForEach(e, cJSON_GetObjectItem(q, "etapes")) if (k < u->net) {
        EtapeQ *t = &u->et[k]; t->j = e; t->q = i; t->k = k++;
        if (t->type == QO_CHERCHER && cJSON_IsArray(cJSON_GetObjectItem(e, "lieux"))) t->nombre = (int)jnum(e, "nombre", cJSON_GetArraySize(cJSON_GetObjectItem(e, "lieux")));
        if (t->type == QO_CHERCHER && t->nombre > Q3_LIEUX) t->nombre = Q3_LIEUX;
        if (t->type == QO_FAIRE && t->nombre > 30) t->nombre = 30;      /* un drapeau par fois */
    }
}

/* ---------------------------------------------------------------- où en est une étape */
static void q3Cle(const EtapeQ *e, char *b, size_t n) { snprintf(b, n, "etape:%s:%d", QU[e->q].id, e->k); }
static int q3Faite(const EtapeQ *e) { char k[64]; q3Cle(e, k, sizeof k); return aDrap(k); }
static int q3Compte(const EtapeQ *e) { int n = 0; char k[64]; for (int i = 0; i < e->nombre && i < 30; i++) { snprintf(k, sizeof k, "et:%s:%d:%d", QU[e->q].id, e->k, i); n += aDrap(k); } return n; }
static int q3Avance(const EtapeQ *e) {
    if (q3Faite(e)) return queteBut(e);
    switch (e->type) {
    case QO_PARLER: case QO_ALLER: return 0;
    case QO_CHERCHER: case QO_FAIRE: return q3Compte(e);
    default: { EtapeQ s = *e; s.j = NULL; return queteAvance(&s); }
    }
}
static void q3Texte(const EtapeQ *e, char *b, size_t n) {
    if (e->texte[0]) snprintf(b, n, "%s", e->texte);
    else if (e->type == QO_PARLER) snprintf(b, n, "Parler à %s", e->id);
    else if (e->type == QO_OBJET) snprintf(b, n, "Avoir %d x %s", e->nombre, objetNom(e->id));
    else if (e->type == QO_ATTRAPER) { int s = espIdx(e->id); snprintf(b, n, "Attraper %s", s >= 0 ? ESP[s].nom : e->id); }
    else if (e->type == QO_ESPECES) snprintf(b, n, "Attraper %d Animones différents", e->nombre);
    else snprintf(b, n, "Voir ce que dit le carnet");
    if (queteBut(e) > 1 && !q3Faite(e) && queteEtat(e->q) != 3) { size_t l = strlen(b); int a = queteAvance(e); snprintf(b + l, n - l, " (%d / %d)", a > queteBut(e) ? queteBut(e) : a, queteBut(e)); }
}
static const EtapeQ *q3Courante(int i) { if (i < 0 || i >= NQU || queteEtat(i) != 1) return NULL; int k = queteEtape(&QU[i]); return k < QU[i].net ? &QU[i].et[k] : NULL; }
static int q3Moment(cJSON *j) { const char *m = jstr(j, "moment", ""); return !m[0] || (!strcmp(m, "nuit") ? estNuit() : !strcmp(m, "jour") ? !estNuit() : 1); }
/* une étape se garde pour toujours dès qu'elle est faite, sauf les objets que l'on rend à la fin (« prendre ») */
static int q3SeGarde(const EtapeQ *e) { return !(e->type == QO_OBJET && QU[e->q].prendre); }
static void q3Bravo(const char *t) { snprintf(Q3.bravo, sizeof Q3.bravo, "%s", t); Q3.bravoT = 3.2f; }
static void q3Regarder(void) {
    for (int i = 0; i < NQU; i++) {
        Quete *q = &QU[i]; if (!q->riche) continue;
        char d[64]; snprintf(d, sizeof d, "quete:%s", q->id); if (!aDrap(d)) continue;
        for (int k = 0; k < q->net; k++) {
            EtapeQ *e = &q->et[k]; if (!e->j || q3Faite(e)) continue;
            if (queteAvance(e) < queteBut(e)) break;
            if (!q3SeGarde(e)) continue;
            char c[64], b[200], x[170]; q3Cle(e, c, sizeof c); poserDrap(c); sfx_succes();
            if (k + 1 < q->net) { queteTexteEtape(q, k + 1, x, sizeof x); snprintf(b, sizeof b, "%s", x); } else snprintf(b, sizeof b, "Retourne voir %s.", q->donQui[0] ? q->donQui : "la personne qui te l'a demandé");
            q3Bravo(b); histoireCarte();
        }
    }
}
static void q3EtapeFaite(const char *quete, int k) {
    int i = queteIdx(quete); if (i < 0 || k < 0 || k >= QU[i].net) return;
    char c[64]; snprintf(c, sizeof c, "etape:%s:%d", quete, k); poserDrap(c); Q3.t = 0;
}
/* quelque chose vient d'arriver : « photo », « attraper », « vaincre », « geste:danser », un compteur de succes.h… (m : l'Animone concerné) */
static void q3Fait(const char *quoi, const Mon *m) {
    if (!q3J()) return;
    for (int i = 0; i < NQU; i++) {
        const EtapeQ *e = QU[i].riche ? q3Courante(i) : NULL; if (!e || e->type != QO_FAIRE || !e->j || strcmp(e->id, quoi)) continue;
        const char *ca = jstr(e->j, "carte", ""), *ty = jstr(e->j, "typeAnimone", ""), *es = jstr(e->j, "espece", ""), *va = jstr(e->j, "variante", ""), *pr = jstr(e->j, "pres", "");
        if (ca[0] && strcmp(ca, C.id)) continue;
        if (cJSON_GetObjectItem(e->j, "region") && (int)jnum(e->j, "region", 0) != C.region) continue;
        if (!q3Moment(e->j)) continue;
        if ((ty[0] && (!m || !aLeType(m, ty))) || (es[0] && (!m || strcmp(ESP[m->esp].id, es)))) continue;
        if (va[0] && (!m || !m->variante || (strcmp(va, "toutes") && varianteIdx(va) != m->variante))) continue;
        if (pr[0]) { int ok = 0; for (int h = 0; h < C.npnj; h++) if (!C.pnj[h].cache && !strcmp(C.pnj[h].nom, pr) && hypotf(C.pnj[h].x - M.x, C.pnj[h].z - M.z) < 4.5f) ok = 1; if (!ok) continue; }
        char k[64]; for (int n = 0; n < e->nombre; n++) { snprintf(k, sizeof k, "et:%s:%d:%d", QU[i].id, e->k, n); if (!aDrap(k)) { ajouterDrap(k); break; } }
        Q3.t = 0;
    }
}
static void q3Geste(int g) {
    static const char *N[GE_EMOTES] = {"", "saluer", "danser", "assis", "applaudir", "joie", "rire", "pleurer", "colere", "coeur", "dormir", "victoire", "penser"};
    char b[32]; if (g <= 0 || g >= GE_EMOTES) return; snprintf(b, sizeof b, "geste:%s", N[g]); q3Fait(b, NULL);
}

/* ---------------------------------------------------------------- la quête suivie */
static void q3Suivre(int i) {       /* -1 : plus aucune */
    for (int d = P.ndrap - 1; d >= 0; d--) if (!strncmp(P.drap[d], "qsuivie:", 8)) oterDrap(P.drap[d]);
    char k[64]; snprintf(k, sizeof k, "qsuivie:%s", i >= 0 ? QU[i].id : "non"); ajouterDrap(k); Q3.suivVu = 0;
}
static int q3Suivie(void) {
    if (NQU <= 0) return -1;
    if (Q3.suivVu != P.drapVer || !P.drapVer) {
        Q3.suivVu = P.drapVer; Q3.suivie = -1; Q3.suivNon = 0;
        for (int d = P.ndrap - 1; d >= 0; d--) if (!strncmp(P.drap[d], "qsuivie:", 8)) { if (!strcmp(P.drap[d] + 8, "non")) Q3.suivNon = 1; else Q3.suivie = queteIdx(P.drap[d] + 8); break; }
        int e = Q3.suivie >= 0 ? queteEtat(Q3.suivie) : 0;
        if (!Q3.suivNon && e != 1 && e != 2) { Q3.suivie = -1; for (int i = 0; i < NQU && Q3.suivie < 0; i++) if (!QU[i].tuto) { e = queteEtat(i); if (e == 1 || e == 2) Q3.suivie = i; } }
    }
    return Q3.suivie;
}
static void q3SuivreBascule(int i) { int s = q3Suivie(); q3Suivre(s == i ? -1 : i); sfx_ok(); }
static const char *q3NomCarte(const char *id) { carteMondeCharger(); int i = cmMontree(id), k = cmIdx(id); return i >= 0 && strcmp(CM.z[i].carte, id) && CM.z[k].nom[0] && strcmp(CM.z[k].nom, "Maison") ? CM.z[k].nom : i >= 0 ? CM.z[i].nom : id; }
static void q3Commencee(int i) {      /* une quête qui commence : on la suit, sauf si une autre de l'histoire est suivie */
    if (!q3J()) return;
    int s = q3Suivie(); if (s < 0 || s == i || strcmp(QU[s].genre, "histoire") || !strcmp(QU[i].genre, "histoire")) q3Suivre(i);
}

/* ---------------------------------------------------------------- parler : donner une quête, une étape, la rendre */
/* (chez lui la nuit, un habitant reste celui de son village : h->orig, vie_village.h) */
static int q3Lui(const Habitant *h, const char *carte, const char *qui) { return qui[0] && !strcmp(h->nom, qui) && (!carte[0] || !strcmp(carte, C.id) || !strcmp(carte, h->orig)); }
static int vvOuEst(const char *qui, const char *carte, float *x, float *z);      /* vie_village.h */
static void q3Jouer(cJSON *n, Habitant *h) { H.racine = n; H.qui = h ? (int)(h - C.pnj) : -1; replNoeud(n); }
static cJSON *q3Action(cJSON *n, const char *type) {
    cJSON *l = cJSON_GetObjectItem(n, "actions"), *a = cJSON_CreateObject(); if (!l) l = cJSON_AddArrayToObject(n, "actions");
    cJSON_AddStringToObject(a, "type", type); cJSON_AddItemToArray(l, a); return a;
}
static void q3Don(cJSON *n, const char *type, const char *don) { char id[40]; int nb = lireDon(don, id, sizeof id); cJSON *a = q3Action(n, type); cJSON_AddStringToObject(a, "objet", id); cJSON_AddNumberToObject(a, "nombre", nb); }
/* ce qu'il demande est-il là ? (un objet, un Animone dans l'équipe, la nuit) ; sinon ce qu'il répond */
static int q3Manque(cJSON *j, char *b, size_t n) {
    const char *pr = jstr(j, "prendre", ""), *av = jstr(j, "avec", ""); char id[40]; int nb;
    if (!q3Moment(j)) { snprintf(b, n, "%s", !strcmp(jstr(j, "moment", ""), "nuit") ? "Reviens me voir quand il fera nuit." : "Reviens me voir quand il fera jour."); return 1; }
    nb = pr[0] ? lireDon(pr, id, sizeof id) : 0;
    if (nb && sacCompte(id) < nb) { snprintf(b, n, "Il me faudrait %d x %s.", nb, objetNom(id)); return 1; }
    if (!av[0]) return 0;
    for (int i = 0; i < P.n; i++) { const Mon *m = &P.equipe[i];
        if (!strncmp(av, "type:", 5) ? aLeType(m, av + 5) : !strncmp(av, "variante:", 9) ? m->variante && (!strcmp(av + 9, "toutes") || m->variante == varianteIdx(av + 9)) : !strcmp(ESP[m->esp].id, av)) return 0; }
    int e = espIdx(av), t = !strncmp(av, "type:", 5) ? typeIdx(av + 5) : -1;
    snprintf(b, n, "Reviens avec %s dans ton équipe.", e >= 0 ? ESP[e].nom : t >= 0 ? TYPES[t].nom : "le bon Animone"); return 1;
}
static int q3JouerEtape(const EtapeQ *e, Habitant *h) {
    cJSON *j = e->j, *n, *r; char b[160];
    if (q3Manque(j, b, sizeof b)) { direTexte(h ? h->nom : "", jstr(j, "sans", b)); return 1; }
    n = cJSON_CreateObject(); cJSON_AddStringToObject(n, "texte", jstr(j, "dit", "..."));
    const char *eq = jstr(j, "equipe", ""); cJSON *rs = cJSON_GetObjectItem(j, "reponses");
    cJSON *a = cJSON_GetObjectItem(j, "actions"); if (a) cJSON_AddItemToObject(n, "actions", cJSON_Duplicate(a, 1));
    if (jstr(j, "prendre", "")[0]) q3Don(n, "prendre", jstr(j, "prendre", ""));
    if (jstr(j, "donne", "")[0]) q3Don(n, "donner", jstr(j, "donne", ""));
    if (eq[0]) {              /* un combat : l'étape est faite si on le gagne */
        char k[64]; q3Cle(e, k, sizeof k); cJSON *c = q3Action(n, "combat"); cJSON_AddStringToObject(c, "equipe", eq); cJSON_AddNumberToObject(c, "argent", jnum(j, "argent", 0)); cJSON_AddStringToObject(c, "drapeau", k);
    } else { cJSON *c = q3Action(n, "etape"); cJSON_AddStringToObject(c, "quete", QU[e->q].id); cJSON_AddNumberToObject(c, "etape", e->k); }
    if (cJSON_IsArray(rs)) {  /* une question : seules les bonnes réponses (« bon ») font avancer */
        cJSON *acts = cJSON_DetachItemFromObject(n, "actions"); cJSON *l = cJSON_Duplicate(rs, 1); cJSON_AddStringToObject(n, "question", jstr(j, "question", "Alors ?")); cJSON_AddItemToObject(n, "reponses", l);
        cJSON_ArrayForEach(r, l) if (cJSON_IsTrue(cJSON_GetObjectItem(r, "bon"))) {
            cJSON *la = cJSON_GetObjectItem(r, "actions"), *c; if (!la) la = cJSON_AddArrayToObject(r, "actions");
            cJSON_ArrayForEach(c, acts) cJSON_AddItemToArray(la, cJSON_Duplicate(c, 1)); }
        cJSON_Delete(acts);
    }
    q3Jouer(n, h); return 1;
}
static int q3Parler(Habitant *h) {
    if (!q3J() || (h->sorte != HB_PNJ && h->sorte != HB_DRESSEUR)) return 0;
    if (h->sorte == HB_DRESSEUR) { char k[80]; cleDresseur(h, k, sizeof k); if (!aDrap(k)) return 0; }
    q3Regarder(); int s = q3Suivie();
    for (int p = -1; p < NQU; p++) {          /* une étape « parler » : la quête suivie d'abord */
        int i = p < 0 ? s : p; const EtapeQ *e = i >= 0 && QU[i].riche ? q3Courante(i) : NULL;
        if (e && e->type == QO_PARLER && e->j && q3Lui(h, e->carte, e->id)) return q3JouerEtape(e, h); }
    for (int i = 0; i < NQU; i++) if (QU[i].riche && q3Lui(h, QU[i].donCarte, QU[i].donQui)) {
        const char *fin = jstr(QU[i].j, "fin", ""); if (queteEtat(i) != 2 || !fin[0]) continue;
        cJSON *n = cJSON_CreateObject(); cJSON_AddStringToObject(n, "texte", fin); cJSON_AddStringToObject(q3Action(n, "finir"), "quete", QU[i].id);
        q3Jouer(n, h); return 1; }
    for (int i = 0; i < NQU; i++) if (QU[i].riche && q3Lui(h, QU[i].donCarte, QU[i].donQui)) {
        const char *deb = jstr(QU[i].j, "debut", ""); if (!deb[0] || queteEtat(i) || !queteDispo(i)) continue;
        if (Q3.refus == i + 1) { Q3.refus = 0; continue; }
        cJSON *n = cJSON_CreateObject(), *rs, *r; cJSON_AddStringToObject(n, "texte", deb);
        cJSON_AddStringToObject(n, "question", jstr(QU[i].j, "question", "Tu veux bien m'aider ?")); rs = cJSON_AddArrayToObject(n, "reponses");
        cJSON_AddItemToArray(rs, r = cJSON_CreateObject()); cJSON_AddStringToObject(r, "texte", jstr(QU[i].j, "oui", "Oui, bien sûr !")); cJSON_AddStringToObject(r, "dit", jstr(QU[i].j, "merci", "[joie] Merci ! Je compte sur toi."));
        cJSON_AddStringToObject(q3Action(r, "quete"), "quete", QU[i].id);
        cJSON *d = cJSON_GetObjectItem(QU[i].j, "auDebut"), *c; if (d) cJSON_ArrayForEach(c, d) cJSON_AddItemToArray(cJSON_GetObjectItem(r, "actions"), cJSON_Duplicate(c, 1));      /* (« auDebut » : des actions, un objet à porter) */
        cJSON_AddItemToArray(rs, r = cJSON_CreateObject()); cJSON_AddStringToObject(r, "texte", "Pas maintenant"); cJSON_AddStringToObject(r, "dit", "Pas de souci. Reviens quand tu veux !");
        Q3.refus = i + 1; q3Jouer(n, h); return 1; }
    if (h->nvend || h->soigne || h->role[0]) return 0;       /* un marchand, une infirmière : leur métier d'abord */
    for (int i = 0; i < NQU; i++) if (QU[i].riche && queteEtat(i) == 1 && q3Lui(h, QU[i].donCarte, QU[i].donQui)) {
        const char *att = jstr(QU[i].j, "attente", ""); if (!att[0]) continue; direTexte(h->nom, att); return 1; }
    return 0;
}
static int q3Marque(const Habitant *h) {
    if (!q3J() || (h->sorte != HB_PNJ && h->sorte != HB_DRESSEUR)) return 0;
    int neuve = 0; if (h->sorte == HB_DRESSEUR) { char k[80]; cleDresseur(h, k, sizeof k); if (!aDrap(k)) return 0; }
    for (int i = 0; i < NQU; i++) if (QU[i].riche) {
        const EtapeQ *e = q3Courante(i); if (e && e->type == QO_PARLER && q3Lui(h, e->carte, e->id)) return 2;
        if (!q3Lui(h, QU[i].donCarte, QU[i].donQui)) continue;
        int et = queteEtat(i); if (et == 2) return 2;
        if (et == 0 && jstr(QU[i].j, "debut", "")[0] && queteDispo(i)) neuve = 1; }
    return neuve;
}
/* les récompenses de plus : plusieurs objets, des drapeaux, un Animone (avec sa variante) */
static void q3Recompense(Quete *q) {
    if (!q->riche) return;
    cJSON *r = cJSON_GetObjectItem(q->j, "recompense"), *o; char id[40], b[160];
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "objets")) if (cJSON_IsString(o)) { int n = lireDon(o->valuestring, id, sizeof id); donner(id, n); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "drapeaux")) if (cJSON_IsString(o)) poserDrap(o->valuestring);
    o = cJSON_GetObjectItem(r, "animone"); int e = o ? espIdx(jstr(o, "espece", "")) : -1;
    if (e >= 0) {
        int niv = (int)jnum(o, "niveau", 0); if (niv <= 0) { niv = 5; for (int i = 0; i < P.n; i++) if (P.equipe[i].niv > niv) niv = P.equipe[i].niv; niv = niv > 7 ? niv - 2 : 5; }
        Mon m = nouveauMon(e, niv > 100 ? 100 : niv); m.variante = varianteIdx(jstr(o, "variante", "")); int ou = accueillir(&m);
        if (ou) { P.attrapes[e] = P.vus[e] = 1; snprintf(b, sizeof b, ou == 1 ? "%s rejoint ton équipe !" : "%s rejoint ta réserve (ton équipe est complète).", ESP[e].nom); dire(b); } }
    const char *t = jstr(r, "dit", ""); if (t[0]) direTexte("", t);
    int k = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(q3J(), "chapitres")) { k++; if (!strcmp(jstr(o, "quete", ""), q->id)) { Q3.chap = k; Q3.chapT = 0; } }
    Q3.suivVu = 0;
}

/* ---------------------------------------------------------------- ce que les quêtes ajoutent aux cartes (appelé par carteCharger, sur le JSON) */
/* une case où poser quelqu'un : du sol ferme, sans rien dessus ni juste à côté d'un passage */
static int q3CaseLibre(cJSON *j, int x, int y, int large) {
    int L = (int)jnum(j, "largeur", 0), HH = (int)jnum(j, "hauteur", 0); if (x < 1 || y < 1 || x >= L - 1 || y >= HH - 1) return 0;
    cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y), *o; if (!cJSON_IsString(l) || (int)strlen(l->valuestring) <= x || strchr("~mwWlpP=iB", l->valuestring[x])) return 0;
    int inte = cJSON_IsTrue(cJSON_GetObjectItem(j, "interieur"));
    cJSON *hs = cJSON_GetObjectItem(j, "hauteurs"), *h0 = cJSON_GetArrayItem(hs, y), *h1 = cJSON_GetArrayItem(hs, y + 1);
    if (cJSON_IsString(h0) && cJSON_IsString(h1) && (int)strlen(h0->valuestring) > x && (int)strlen(h1->valuestring) > x && h0->valuestring[x] != h1->valuestring[x]) return 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "decor")) if (abs((int)jnum(o, "x", -9) - x) <= large && (int)jnum(o, "y", -9) == y) return 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "maisons")) if (abs((int)jnum(o, "x", -9) - x) <= 1 + large && abs((int)jnum(o, "y", -9) - y) <= 1) return 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "habitants")) if (abs((int)jnum(o, "x", -9) - x) <= large && (int)jnum(o, "y", -9) == y) return 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "parcelles")) if ((int)jnum(o, "x", -9) == x && (int)jnum(o, "y", -9) == y) return 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "passages")) if (abs((int)jnum(o, "x", -9) - x) + abs((int)jnum(o, "y", -9) - y) <= (inte ? 1 : 2)) return 0;
    return 1;
}
static int q3Place(cJSON *j, int *x, int *y, int large) {      /* la plus proche de celle demandée */
    int x0 = *x, y0 = *y;
    for (int r = 0; r < 12; r++) for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
        if (abs(dx) != r && abs(dy) != r) continue;
        if (!q3CaseLibre(j, x0 + dx, y0 + dy, large) || (large && !q3CaseLibre(j, x0 + dx, y0 + dy + 1, 0))) continue;
        *x = x0 + dx; *y = y0 + dy; return 1; }
    return 0;
}
static cJSON *q3Liste(cJSON *j, const char *k) { cJSON *l = cJSON_GetObjectItem(j, k); return l ? l : cJSON_AddArrayToObject(j, k); }
static void quetes3dCarte(const char *id, cJSON *j) {
    cJSON *J = q3J(), *o; Q3.lieuCle[0] = Q3.routeCle[0] = 0; Q3.refus = 0; if (!J) return;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(J, "acces")) if (!strcmp(jstr(o, "carte", ""), id)) {      /* une porte de plus : son décor, et le passage juste devant */
        int x = (int)jnum(o, "x", 2), y = (int)jnum(o, "y", 2); if (!q3Place(j, &x, &y, 1)) continue;
        cJSON *d = cJSON_CreateObject(), *p = cJSON_CreateObject();
        cJSON_AddStringToObject(d, "type", jstr(o, "decor", "")); cJSON_AddNumberToObject(d, "x", x); cJSON_AddNumberToObject(d, "y", y); cJSON_AddItemToArray(q3Liste(j, "decor"), d);
        cJSON_AddStringToObject(p, "carte", jstr(o, "vers", "")); cJSON_AddNumberToObject(p, "x", x); cJSON_AddNumberToObject(p, "y", y + 1); cJSON_AddNumberToObject(p, "vx", jnum(o, "vx", -1)); cJSON_AddNumberToObject(p, "vy", jnum(o, "vy", -1));
        cJSON_AddStringToObject(p, "si", jstr(o, "si", "")); cJSON_AddStringToObject(p, "refus", jstr(o, "refus", "")); cJSON_AddItemToArray(q3Liste(j, "passages"), p);
    }
    int k = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(J, "acteurs")) { k++;
        if (strcmp(jstr(o, "carte", ""), id)) continue;
        cJSON *h = cJSON_Duplicate(o, 1); int x = (int)jnum(o, "x", 5), y = (int)jnum(o, "y", 5); if (!q3Place(j, &x, &y, 0)) { cJSON_Delete(h); continue; }
        cJSON_DeleteItemFromObject(h, "x"); cJSON_DeleteItemFromObject(h, "y"); cJSON_DeleteItemFromObject(h, "id");
        cJSON_AddNumberToObject(h, "x", x); cJSON_AddNumberToObject(h, "y", y); cJSON_AddNumberToObject(h, "id", Q3_ID + k - 1); cJSON_AddItemToArray(q3Liste(j, "habitants"), h);
    }
    /* une région dont les niveaux suivent ceux de l'équipe : l'écart avec les niveaux écrits dans ses cartes */
    o = cJSON_GetObjectItem(J, "niveaux"); Q3.ecartNiv = 0;
    if (o && !cJSON_IsFalse(cJSON_GetObjectItem(o, "actif")) && (int)jnum(o, "region", 4) == (int)jnum(j, "region", 1) && P.n) {
        int t[6], n = 0; for (int i = 0; i < P.n; i++) { int v = P.equipe[i].niv, p = n++; while (p > 0 && t[p - 1] < v) { t[p] = t[p - 1]; p--; } t[p] = v; }
        int m = n > 3 ? 3 : n, s = 0; for (int i = 0; i < m; i++) s += t[i];
        Q3.ecartNiv = (int)clampf((float)(s / m) + (float)jnum(o, "ecart", -2), (float)jnum(o, "min", 8), (float)jnum(o, "max", 85)) - (int)jnum(o, "base", 30);
    }
}
static int q3Niveau(int niv) { return Q3.ecartNiv ? (int)clampf((float)(niv + Q3.ecartNiv), 2, 100) : niv; }
/* après la lecture : la tenue des acteurs, les niveaux, les variantes de la carte */
static void quetes3dPlacer(void) {
    if (!q3J()) return;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i];
        if (h->id >= Q3_ID && h->id < Q3_ID + 900 && (h->sorte == HB_PNJ || h->sorte == HB_DRESSEUR)) pnjSiNomme(h, jstr(cJSON_GetArrayItem(cJSON_GetObjectItem(q3J(), "acteurs"), h->id - Q3_ID), "tenue", ""));
        if (Q3.ecartNiv && h->sorte == HB_ANIMONE) h->niv = q3Niveau(h->niv); }
    if (Q3.ecartNiv) for (int i = 0; i < C.nrenc; i++) { C.renc[i].min = q3Niveau(C.renc[i].min); C.renc[i].max = q3Niveau(C.renc[i].max); }
}

/* ---------------------------------------------------------------- les endroits d'une étape « chercher » ou « aller » sur cette carte */
static int q3Pose(int x, int z) { return x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1 && !C.bloque[z][x] && !solEau(C.sol[z][x]); }
static void q3Lieux(const EtapeQ *e) {
    char cle[96]; snprintf(cle, sizeof cle, "%s/%s/%d", C.id, QU[e->q].id, e->k); if (!strcmp(cle, Q3.lieuCle)) return;
    snprintf(Q3.lieuCle, sizeof Q3.lieuCle, "%s", cle); Q3.nlieu = 0; int but = e->type == QO_ALLER ? 1 : e->nombre;
    static unsigned char vu[CARTE_MAX][CARTE_MAX]; static short f[CARTE_MAX * CARTE_MAX][2]; memset(vu, 0, sizeof vu); int n = 0, t = 0;
    for (int i = 0; i < C.npass; i++) { int x = C.pass[i].x, z = C.pass[i].y; if (x >= 0 && z >= 0 && x < C.L && z < C.H && !vu[z][x]) { vu[z][x] = 1; f[n][0] = (short)x; f[n++][1] = (short)z; } }
    if (!n) { int x = (int)M.x, z = (int)M.z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { vu[z][x] = 1; f[n][0] = (short)x; f[n++][1] = (short)z; } }
    while (t < n) { int x = f[t][0], z = f[t++][1]; static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};      /* tout ce qu'on atteint à pied depuis les passages */
        for (int k = 0; k < 4; k++) { int a = x + D[k][0], b = z + D[k][1]; if (!q3Pose(a, b) || vu[b][a] || abs(C.niv[b][a] - C.niv[z][x]) > 1) continue; vu[b][a] = 1; f[n][0] = (short)a; f[n++][1] = (short)b; } }
    cJSON *l = cJSON_GetObjectItem(e->j, "lieux"), *p; int nx = (int)jnum(e->j, "x", -1), ny = (int)jnum(e->j, "y", -1);
    unsigned g = 2166136261u; for (const char *s = cle; *s; s++) g = (g ^ (unsigned char)*s) * 16777619u;
    for (int i = 0; i < but && i < Q3_LIEUX && n; i++) {
        int x = -1, z = -1; if (e->type == QO_ALLER && nx >= 0) { x = nx; z = ny; } else if ((p = cJSON_GetArrayItem(l, i)) != NULL && cJSON_GetArraySize(p) >= 2) { x = cJSON_GetArrayItem(p, 0)->valueint; z = cJSON_GetArrayItem(p, 1)->valueint; }
        float best = -1e9f; int bx = 0, bz = 0;
        for (int k = 0; k < (x >= 0 ? n : 24); k++) {        /* un endroit donné : la case atteignable la plus proche ; sinon au hasard, loin des autres */
            int c = k; if (x < 0) { g = g * 1664525u + 1013904223u; c = (int)((g >> 8) % (unsigned)n); }
            int a = f[c][0], b = f[c][1]; if (!q3Pose(a, b)) continue; float s;
            int pris = 0; for (int q = 0; q < Q3.nlieu; q++) pris |= Q3.lieu[q].x == a && Q3.lieu[q].z == b;
            for (int q = 0; q < C.npnj && !pris; q++) pris |= !C.pnj[q].cache && (int)C.pnj[q].x == a && (int)C.pnj[q].z == b;
            for (int q = 0; q < C.npass && !pris; q++) pris |= C.pass[q].x == a && C.pass[q].y == b;
            if (pris) continue;
            if (x >= 0) s = -hypotf(a - x, b - z);
            else { s = 9; for (int q = 0; q < Q3.nlieu; q++) s = fminf(s, hypotf(a - Q3.lieu[q].x, b - Q3.lieu[q].z)); for (int q = 0; q < C.npass; q++) s = fminf(s, .8f * hypotf(a - C.pass[q].x, b - C.pass[q].y)); if (C.sol[b][a] == '=' || C.sol[b][a] == 'P') s -= 2; }
            if (s > best) { best = s; bx = a; bz = b; } }
        if (best > -1e8f) { Q3.lieu[Q3.nlieu].x = bx; Q3.lieu[Q3.nlieu++].z = bz; }
    }
}
static int q3LieuPris(const EtapeQ *e, int i) { char k[64]; snprintf(k, sizeof k, "et:%s:%d:%d", QU[e->q].id, e->k, i); return aDrap(k); }
/* A devant une chose à trouver : on la ramasse */
static int q3Fouiller(void) {
    if (!q3J()) return 0;
    for (int i = 0; i < NQU; i++) { const EtapeQ *e = QU[i].riche ? q3Courante(i) : NULL; if (!e || e->type != QO_CHERCHER || !e->j || strcmp(e->carte, C.id) || !q3Moment(e->j)) continue;
        q3Lieux(e);
        for (int k = 0; k < Q3.nlieu; k++) { if (q3LieuPris(e, k)) continue;
            float dx = Q3.lieu[k].x + .5f - M.x, dz = Q3.lieu[k].z + .5f - M.z; if (hypotf(dx, dz) > 1.35f) continue;
            char c[64], b[200]; snprintf(c, sizeof c, "et:%s:%d:%d", QU[i].id, e->k, k); poserDrap(c); int n = q3Compte(e);
            M.angle = atan2f(dx, dz); persoGeste(&JOUEUR, GST_RAMASSE, 1.1f); sfx_item(); M.nlignes = 0; M.ligne = 0;
            cJSON *t = cJSON_GetArrayItem(cJSON_GetObjectItem(e->j, "textes"), n - 1);
            if (cJSON_IsString(t)) direTexte("", t->valuestring);
            snprintf(b, sizeof b, "%s (%d / %d)", jstr(e->j, "trouve", "Tu ramasses quelque chose !"), n, e->nombre); dire(b);
            if (jstr(e->j, "donne", "")[0]) { char id[40]; int nb = lireDon(jstr(e->j, "donne", ""), id, sizeof id); donner(id, nb); }
            Q3.t = 0; return 1; } }
    return 0;
}

/* ---------------------------------------------------------------- par où aller : le but de la quête suivie */
static int q3Chemin(const char *vers) {         /* la première porte à prendre pour rejoindre une autre carte (par les passages des cartes) */
    char cle[96]; snprintf(cle, sizeof cle, "%s>%s", C.id, vers); if (!strcmp(cle, Q3.routeCle)) return Q3.routeOk;
    snprintf(Q3.routeCle, sizeof Q3.routeCle, "%s", cle); Q3.routeOk = 0; Q3.routeNom[0] = 0; carteMondeCharger();
    static int portes; if (!portes) { portes = 1; cJSON *o; cJSON_ArrayForEach(o, cJSON_GetObjectItem(q3J(), "acces")) { int x = cmIdx(jstr(o, "carte", "")), y = cmIdx(jstr(o, "vers", "")); if (x >= 0 && y >= 0 && CM.z[x].nvois < 20) CM.z[x].vois[CM.z[x].nvois++] = (unsigned char)y; } }
    int a = cmIdx(C.id), b = cmIdx(vers); if (b < 0) return 0;
    if (a < 0 && !strncmp(C.id, "chez-", 5) && C.npass) {      /* dans la maison d'un habitant : d'abord sortir (elles ne sont pas sur la carte du monde) */
        int v = cmMontree(C.id); Q3.routeX = C.pass[0].x + .5f; Q3.routeZ = C.pass[0].y + .5f; snprintf(Q3.routeNom, sizeof Q3.routeNom, "%s", CM.z[v >= 0 ? v : b].nom); return Q3.routeOk = 1; }
    snprintf(Q3.routeNom, sizeof Q3.routeNom, "%s", CM.z[b].nom); if (a < 0) return 0;
    static short av[CM_MAX], f[CM_MAX]; for (int i = 0; i < CM_MAX; i++) av[i] = -1; int n = 0, t = 0; f[n++] = (short)b; av[b] = (short)b;
    /* depuis le but, à l'envers : les passages vont presque toujours dans les deux sens, mais on ne suit que ceux qui existent vraiment */
    while (t < n && av[a] < 0) { int z = f[t++]; for (int i = 0; i < CM.n; i++) if (av[i] < 0) for (int k = 0; k < CM.z[i].nvois; k++) if (CM.z[i].vois[k] == z) { av[i] = (short)z; f[n++] = (short)i; break; } }
    if (av[a] < 0) return 0;
    float md = 1e9f; for (int i = 0; i < C.npass; i++) if (!strcmp(C.pass[i].carte, CM.z[av[a]].carte)) { float d = hypotf(C.pass[i].x + .5f - M.x, C.pass[i].y + .5f - M.z); if (d < md) { md = d; Q3.routeX = C.pass[i].x + .5f; Q3.routeZ = C.pass[i].y + .5f; Q3.routeOk = 1; } }
    if (Q3.routeOk) snprintf(Q3.routeNom, sizeof Q3.routeNom, "%s", CM.z[av[a]].nom);
    return Q3.routeOk;
}
static const char *q3CarteBut(int i) {
    if (i < 0) return ""; if (queteEtat(i) == 2) return QU[i].donCarte;
    const EtapeQ *e = q3Courante(i); return e ? e->carte : "";
}
/* où aller, sur cette carte : 1 le but lui-même, 2 la porte à prendre, 0 on ne sait pas (lieu : le nom à écrire) */
static int q3But(int i, float *x, float *z, char *lieu, size_t n) {
    const EtapeQ *e = q3Courante(i); const char *ca = q3CarteBut(i), *qui = !e ? QU[i].donQui : e->type == QO_PARLER ? e->id : ""; lieu[0] = 0;
    if (!ca[0]) return 0;
    { int o = qui[0] ? vvOuEst(qui, ca, x, z) : 0; if (o) { if (o == 2) snprintf(lieu, n, "Chez %s", qui); return o; } }      /* rentré chez lui : sa porte ; dans sa maison : lui */
    if (strcmp(ca, C.id)) { int ok = q3Chemin(ca); *x = Q3.routeX; *z = Q3.routeZ; snprintf(lieu, n, ok ? "Vers : %s" : "Lieu : %s", Q3.routeNom); return ok ? 2 : 0; }
    if (qui[0]) for (int k = 0; k < C.npnj; k++) if (!C.pnj[k].cache && !strcmp(C.pnj[k].nom, qui)) { *x = C.pnj[k].x; *z = C.pnj[k].z; return 1; }
    if (e && e->j && e->type == QO_ALLER && (cJSON_GetObjectItem(e->j, "x") || cJSON_GetObjectItem(e->j, "lieu"))) { q3Lieux(e); if (Q3.nlieu) { *x = Q3.lieu[0].x + .5f; *z = Q3.lieu[0].z + .5f; return 1; } }
    if (e && e->j && e->type == QO_CHERCHER && !cJSON_IsFalse(cJSON_GetObjectItem(e->j, "fleche"))) { q3Lieux(e); float md = 1e9f; for (int k = 0; k < Q3.nlieu; k++) if (!q3LieuPris(e, k)) { float d = hypotf(Q3.lieu[k].x + .5f - M.x, Q3.lieu[k].z + .5f - M.z); if (d < md) { md = d; *x = Q3.lieu[k].x + .5f; *z = Q3.lieu[k].z + .5f; } } return md < 1e8f; }
    if (e && e->type == QO_DRAPEAU) for (int k = 0; k < C.npnj; k++) if (!C.pnj[k].cache && C.pnj[k].drapeau[0] && !strcmp(C.pnj[k].drapeau, e->id)) { *x = C.pnj[k].x; *z = C.pnj[k].z; return 1; }
    snprintf(lieu, n, "C'est ici !"); return 0;
}
static void q3Carte(void) { Q3.routeCle[0] = 0; }      /* quelque chose a changé sur la carte (histoireCarte) */

/* ---------------------------------------------------------------- un pays sans couleurs (quetes3d.json « couleurs ») */
static void q3Peinture(float dt) {
    cJSON *c = cJSON_GetObjectItem(q3J(), "couleurs"); int ici = c && !cJSON_IsFalse(cJSON_GetObjectItem(c, "actif")) && (int)jnum(c, "region", 4) == C.region;
    static const char *N[3] = {"rouge", "jaune", "bleu"};
    for (int k = 0; k < 3; k++) { const char *d = jstr(c, N[k], ""); float v = !ici || !d[0] || aDrap(d) ? 1 : clampf((float)jnum(c, "reste", .12), 0, 1);
        if (ici != Q3.peintIci) Q3.peint[k] = v; else Q3.peint[k] += clampf(v - Q3.peint[k], -dt * .4f, dt * .4f); }      /* la couleur revient doucement, sous les yeux du joueur */
    Q3.peintIci = ici; PEINT.r = Q3.peint[0]; PEINT.j = Q3.peint[1]; PEINT.b = Q3.peint[2]; PEINT.on = ici && (PEINT.r < .995f || PEINT.j < .995f || PEINT.b < .995f);
}

/* ---------------------------------------------------------------- chaque image (mondeMaj) : 1 = l'écran de fin de chapitre est ouvert */
static int quetes3dMaj(float dt) {
    if (!q3J()) { PEINT.on = 0; return 0; }
    q3Peinture(dt); if (Q3.bravoT > 0) Q3.bravoT -= dt;
    if (Q3.chap && !M.nlignes && !H.racine) {
        if (Q3.chapT == 0) sfx_evo(); Q3.chapT += dt;
        if (Q3.chapT > 1.2f && (IN.a || IN.b || IN.tap)) { Q3.chap = 0; sfx_ok(); IN.a = IN.b = IN.tap = 0; }
        return 1; }
    if ((Q3.t -= dt) > 0) return 0;
    Q3.t = .25f; if (M.nlignes || H.racine || H.carnet || MN.page || SC.on) return 0;
    q3Regarder();
    for (int i = 0; i < NQU; i++) {             /* arrivé quelque part */
        const EtapeQ *e = QU[i].riche ? q3Courante(i) : NULL; if (!e || e->type != QO_ALLER || !e->j || strcmp(e->carte, C.id) || !q3Moment(e->j)) continue;
        if (cJSON_GetObjectItem(e->j, "x") || cJSON_GetObjectItem(e->j, "lieu")) { q3Lieux(e); if (!Q3.nlieu || hypotf(Q3.lieu[0].x + .5f - M.x, Q3.lieu[0].z + .5f - M.z) > (float)jnum(e->j, "rayon", 1.6)) continue; }
        if (jstr(e->j, "dit", "")[0] || cJSON_GetObjectItem(e->j, "reponses")) { M.nlignes = 0; M.ligne = 0; M.vitesse = 0; q3JouerEtape(e, NULL); return 0; }
        q3EtapeFaite(QU[i].id, e->k); }
    return 0;
}

/* ---------------------------------------------------------------- dessin dans le monde : les choses à trouver, l'endroit où aller */
static void quetes3dDessiner3D(void) {
    if (!q3J() || photoActif()) return;
    for (int i = 0; i < NQU; i++) { const EtapeQ *e = QU[i].riche ? q3Courante(i) : NULL; if (!e || !e->j || strcmp(e->carte, C.id) || !q3Moment(e->j)) continue;
        int va = e->type == QO_ALLER && (cJSON_GetObjectItem(e->j, "x") || cJSON_GetObjectItem(e->j, "lieu")); if (e->type != QO_CHERCHER && !va) continue;
        q3Lieux(e); const Mesh *m = recMesh(jstr(e->j, "modele", ""));
        for (int k = 0; k < Q3.nlieu; k++) { if (!va && q3LieuPris(e, k)) continue;
            V3 p = v3(Q3.lieu[k].x + .5f, hauteurSol(Q3.lieu[k].x + .5f, Q3.lieu[k].z + .5f), Q3.lieu[k].z + .5f); if (!boiteVisible(vadd(p, v3(-1, 0, -1)), vadd(p, v3(1, 2, 1)))) continue;
            float t = TEMPS + k * 1.7f, r = va ? .75f : .32f; int n = va ? 7 : 4;
            if (m) dessinerM(m, m4mul(m4trans(vadd(p, v3(0, .04f + .04f * sinf(t * 2.2f), 0))), m4rotY(t * .6f)));
            for (int s = 0; s < n; s++) { float a = t * 1.3f + s * 2 * PI / n, y = va ? .12f + .1f * sinf(t * 2 + s) : .15f + fmodf(t * .35f + s / (float)n, 1) * .7f, g = va ? .055f : .035f * (1.15f - (y - .15f));
                dessiner(&HALO_M, m4mul(m4trans(vadd(p, v3(cosf(a) * r, y, sinf(a) * r))), m4echelle(v3(g, g, g))), 1, s % 2 ? .86f : .95f, s % 2 ? .35f : .7f, 1); } } }
}
/* ---------------------------------------------------------------- dessin par-dessus : la quête suivie, sa flèche, l'écran de fin de chapitre */
static Col q3GenreCol(const char *g) { return !strcmp(g, "histoire") ? HEX(0xffcf5c) : !strcmp(g, "defi") ? HEX(0xf6a3a0) : HEX(0xa9dcae); }
static const char *q3GenreNom(const char *g) { return !strcmp(g, "histoire") ? "Histoire" : !strcmp(g, "defi") ? "Défi" : "Entraide"; }
static void q3Fleche(float x, float y, float r, float a, Col c) {
    float s = sinf(a), k = cosf(a);
#define PT(u, v) x + ((u) * k + (v) * s) * r, y + ((u) * s - (v) * k) * r
    for (int p = 0; p < 2; p++) { float o = p ? 1 : 1.28f; Col q = p ? c : INK; tri(PT(0, 1 * o), q, PT(-.78f * o, -.75f * o), q, PT(0, -.36f * o), q); tri(PT(0, 1 * o), q, PT(0, -.36f * o), q, PT(.78f * o, -.75f * o), q); }
#undef PT
}
static void q3Suivi(void) {
    int i = q3Suivie(); if (i < 0 || !cJSON_IsTrue(q3Reg("suivi")) || !enPromenade() || H.carnet || H.noeud || SC.on || H.approche >= 0) return;
    char t[200], lieu[70]; float x = 0, z = 0; int et = queteEtat(i), b = q3But(i, &x, &z, lieu, sizeof lieu);
    e2Toile(); float X = 18, Y = 150, L = 330;
    if (et == 2) snprintf(t, sizeof t, "Retourne voir %s.", QU[i].donQui[0] ? QU[i].donQui : "la personne qui te l'a demandé"); else queteTexteEtape(&QU[i], queteEtape(&QU[i]), t, sizeof t);
    int nl = wrapText(t, 0, 0, L - 74, 18, INK, 22, -1, 0); float h = 40 + nl * 22 + (lieu[0] ? 22 : 0); if (h < 72) h = 72;
    RECUS_BAS = Y2 + (Y + h + 12) * K2;          /* les objets reçus s'affichent dessous (icones.h) */
    fillRRect(X - 2, Y - 2, L + 4, h + 4, 18, WITHA(INK, .75f)); fillRRect(X, Y, L, h, 16, WITHA(CREAM, .93f)); fillRRect(X, Y, 9, h, 5, q3GenreCol(QU[i].genre));
    text(QU[i].nom, X + 22, Y + 19, textW(QU[i].nom, 21) > L - 80 ? 17 : 21, INK, 0, 0, INK);
    wrapText(t, X + 22, Y + 43, L - 74, 18, DOUX2, 22, -1, 1);
    if (lieu[0]) text(lieu, X + 22, Y + h - 15, 17, HEX(0xc8642c), 0, 0, INK);
    if (b) { float dx = x - M.x, dz = z - M.z, d = hypotf(dx, dz), a = atan2f(dx * cosf(M.camAngle) - dz * sinf(M.camAngle), -dx * sinf(M.camAngle) - dz * cosf(M.camAngle));
        fillCircle(X + L - 32, Y + 34, 21, INK); fillCircle(X + L - 32, Y + 34, 19, WITHA(SKY, 1)); q3Fleche(X + L - 32, Y + 34, 12 + sinf(TEMPS * 4) * .8f, a, HEX(0xff9a3c));
        snprintf(t, sizeof t, "%d m", (int)(d + .5f)); text(t, X + L - 32, Y + 64, 15, DOUX2, 1, 0, INK);
        float ex, ey; if (d < 18 && versEcran(v3(x, hauteurSol(x, z) + (b == 1 ? 2.05f : 1.5f), z), &ex, &ey)) q3Fleche((ex - X2) / K2, (ey - Y2) / K2 - fabsf(sinf(TEMPS * 3.2f)) * 9, 13, PI, HEX(0xffc23c)); }
}
static void q3ChapitreDessiner(void) {
    cJSON *c = cJSON_GetArrayItem(cJSON_GetObjectItem(q3J(), "chapitres"), Q3.chap - 1), *o; if (!c) return;
    e2Toile(); float a = clampf(Q3.chapT * 1.6f, 0, 1), b = clampf(Q3.chapT * 1.4f - .4f, 0, 1); b = b * b * (3 - 2 * b);
    fillRect(-X2 / K2, -Y2 / K2, ECR_L / K2, ECR_H / K2, HEXA(0x3a2a4a, .72f * a));
    static const unsigned AR[6] = {0xff7d7d, 0xffb25c, 0xffe066, 0x86d98a, 0x74b9ff, 0xb58cf0};                      /* un arc-en-ciel qui se peint de gauche à droite */
    for (int k = 0; k < 6; k++) arcStroke(W / 2.f, 560, 520 - k * 26, PI, PI + PI * b, 24, HEXA(AR[k], .95f * a));
    for (int k = 0; k < 46; k++) { float t = fmodf(Q3.chapT * (.10f + hachef(k, 3, 1) * .1f) + hachef(k, 1, 2), 1); fillCircle(hachef(k, 5, 6) * W + sinf(Q3.chapT + k) * 20, t * 760 - 20, 4 + hachef(k, 8, 9) * 6, HEXA(AR[k % 6], .85f * a)); }
    float y = 214 + (1 - b) * 40, l = 860, x = (W - l) / 2; if (b < .05f) return;
    panel(x, y, l, 392, 30); enTete(jstr(c, "numero", "Fin du chapitre"), y);
    text(jstr(c, "titre", ""), W / 2.f, y + 66, 46, INK, 1, 0, INK); text("Fin du chapitre", W / 2.f, y + 108, 22, HEX(0xc8642c), 1, 0, INK);
    float ty = y + 152; cJSON_ArrayForEach(o, cJSON_GetObjectItem(c, "texte")) if (cJSON_IsString(o)) ty += wrapText(o->valuestring, x + 60, ty, l - 120, 24, DOUX2, 31, -1, 1) * 31 + 6;
    int fin = 0, tot = 0, pris = 0; for (int i = 0; i < NQU; i++) if (!QU[i].tuto) { tot++; fin += queteEtat(i) == 3; } for (int i = 0; i < NESP; i++) pris += P.attrapes[i] != 0;
    char t[160]; snprintf(t, sizeof t, "Quêtes réussies : %d / %d      Badges : %d      Animones amis : %d", fin, tot, nbBadges(), pris); text(t, W / 2.f, y + 318, 21, INK, 1, 0, INK);
    const char *s = jstr(c, "suite", ""); if (s[0]) text(s, W / 2.f, y + 350, 19, HEX(0x3f8a5a), 1, 0, INK);
    if (Q3.chapT > 1.2f) button(touchMode ? "Continuer" : "A : continuer", W / 2.f - 130, y + 410, 260, 58, 1, MINT);
}
static void quetes3dDessiner2D(void) {
    if (!q3J() || photoActif()) return;
    q3Suivi();
    if (Q3.bravoT > 0 && !M.nlignes && !MN.page && !Q3.chap) { e2Toile(); float a = clampf(Q3.bravoT, 0, 1) * clampf((3.2f - Q3.bravoT) * 5, 0, 1), l = fmaxf(textW(Q3.bravo, 21), 190) + 90, x = (W - l) / 2, y = 96;
        fillRRect(x - 2, y - 2, l + 4, 68, 24, WITHA(INK, .8f * a)); fillRRect(x, y, l, 64, 22, WITHA(HEX(0xfff4d2), .97f * a)); starShape(x + 34, y + 32, 17, WITHA(HEX(0xffb02e), a));
        text("Étape réussie !", x + 64, y + 20, 18, WITHA(HEX(0xc8642c), a), 0, 0, INK); text(Q3.bravo, x + 64, y + 44, 21, WITHA(INK, a), 0, 0, INK); }
    if (Q3.chap && !M.nlignes) q3ChapitreDessiner();
}
