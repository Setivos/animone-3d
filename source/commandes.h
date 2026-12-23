/* commandes.h — les commandes des habitants (steve, 2026-12-23, idée 10) : le tableau « Commandes » des villages (HB_COMMANDES), avec un
   établi à côté. Chaque jour, quelques habitants demandent des plats, des matériaux ou des meubles ; ils paient en pièces, et parfois avec
   un plan de meuble ou une recette de cuisine (planDonner, outils.h). Réglages : contenu/craft3d.json → « commandes » (atelier → Craft et cuisine).
   Les commandes du jour sont les mêmes dans tous les villages (P.cmd). Page PG_COMMANDES. Inclus après recolte.h. */
#pragma once

static cJSON *cmdModele(const char *id) { cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(craftJ("commandes"), "modeles")) if (!strcmp(jstr(it, "id", ""), id)) return it; return NULL; }
/* peut-on déjà la faire ? (la recette de l'objet est connue ou presque) */
static int cmdPossible(cJSON *m) {
    const char *o = jstr(m, "objet", ""); if (!objetDe(o)) return 0;
    for (int i = 0; i < NREC; i++) if (!strcmp(REC[i].donne, o)) return compNiveau(LIEU_COMP[REC[i].lieu]) >= REC[i].niveau && (!REC[i].plan || recetteConnue(&REC[i]));
    return 1;
}
static void commandesDuJour(void) {
    int j = jourDuJeu(); if (P.cmdJour == j && P.ncmd) return;
    cJSON *c = craftJ("commandes"), *it; recettesCharger(); P.cmdJour = j; P.ncmd = 0; if (!c || cJSON_IsFalse(cJSON_GetObjectItem(c, "actif"))) return;
    cJSON *l[96]; int n = 0, voulu = (int)clampf((float)jnum(c, "parJour", 3), 1, MAX_CMD);
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(c, "modeles")) if (n < 96 && cmdPossible(it)) l[n++] = it;
    unsigned h = (unsigned)j * 2654435761u + 13u;
#define CMD_R(k) (h = h * 1103515245u + 12345u, (int)((h >> 8) % (unsigned)(k)))
    while (P.ncmd < voulu && n) {
        int k = CMD_R(n); cJSON *m = l[k]; l[k] = l[--n];
        int memeQui = 0; for (int i = 0; i < P.ncmd; i++) { cJSON *a = cmdModele(P.cmd[i].id); memeQui |= a && !strcmp(jstr(a, "qui", ""), jstr(m, "qui", "")); }
        if (memeQui && n > voulu) continue;                         /* des habitants différents, tant qu'il y a le choix */
        int a = (int)jnum(m, "min", 1), b = (int)jnum(m, "max", 1); if (a < 1) a = 1; if (b < a) b = a;
        memset(&P.cmd[P.ncmd], 0, sizeof P.cmd[0]); snprintf(P.cmd[P.ncmd].id, sizeof P.cmd[0].id, "%s", jstr(m, "id", ""));
        P.cmd[P.ncmd].n = a + CMD_R(b - a + 1); P.cmd[P.ncmd].prix = (int)(P.cmd[P.ncmd].n * jnum(m, "prix", 50) * jnum(c, "prix", 1));
        if (CMD_R(100) < (int)jnum(c, "chancePlan", 45)) {          /* un plan ou une recette qu'on ne connaît pas, pas trop difficile */
            int q[MAXRECETTES], nq = 0; for (int i = 0; i < NREC; i++) { if (REC[i].outil || recetteConnue(&REC[i]) || REC[i].niveau > compNiveau(LIEU_COMP[REC[i].lieu]) + 2) continue;
                int deja = 0; for (int p = 0; p < P.ncmd; p++) deja |= !strcmp(P.cmd[p].plan, REC[i].id); if (!deja) q[nq++] = i; }
            if (nq) snprintf(P.cmd[P.ncmd].plan, sizeof P.cmd[0].plan, "%s", REC[q[CMD_R(nq)]].id); }
        P.ncmd++;
    }
#undef CMD_R
}
static int cmdPrete(int i) { cJSON *m = i >= 0 && i < P.ncmd ? cmdModele(P.cmd[i].id) : NULL; return m && !P.cmd[i].fait && sacCompte(jstr(m, "objet", "")) >= P.cmd[i].n; }
static void commandesOuvrir(void) {
    commandesDuJour(); compter("ouvrir-commandes", 1);
    if (!P.ncmd) { dire("Le tableau des commandes est vide aujourd'hui."); return; }
    pageOuvrir(PG_COMMANDES);
}
static void commandeLivrer(int i) {
    cJSON *m = i >= 0 && i < P.ncmd ? cmdModele(P.cmd[i].id) : NULL; if (!m) return;
    if (P.cmd[i].fait) { snprintf(MN.msg, sizeof MN.msg, "C'est déjà livré. De nouvelles commandes arrivent demain !"); MN.msgT = 2.5f; return; }
    const char *o = jstr(m, "objet", ""); int a = sacCompte(o);
    if (a < P.cmd[i].n) { snprintf(MN.msg, sizeof MN.msg, "Il manque encore %d x %s.", P.cmd[i].n - a, nomObjet(o)); MN.msgT = 2.5f; return; }
    sacAjouter(o, -P.cmd[i].n); P.cmd[i].fait = 1; P.argent += P.cmd[i].prix; compter("commandes", 1); compGagner("artisanat", (int)jnum(craftJ("commandes"), "xp", 6)); sfx_quete();
    size_t l = (size_t)snprintf(MN.msg, sizeof MN.msg, "Merci ! %d pièces", P.cmd[i].prix);
    int k = P.cmd[i].plan[0] ? recetteIdx(P.cmd[i].plan) : -1;
    if (k >= 0 && planDonner(P.cmd[i].plan)) snprintf(MN.msg + l, sizeof MN.msg - l, " et %s : %s !", REC[k].lieu ? "un plan" : "une recette", recetteNom(&REC[k]));
    else snprintf(MN.msg + l, sizeof MN.msg - l, ", et un grand sourire !");
    MN.msgT = 3.5f; sauvegarder();
}
static void commandesPageDessiner(float lx, float ly, float lw, float lh, float dx, float dw) {
    char b[200]; (void)lx; (void)lw; (void)lh;
    int f = 0; for (int i = 0; i < P.ncmd; i++) f += P.cmd[i].fait; snprintf(b, sizeof b, "Commandes du jour : %d / %d", f, P.ncmd); cadre(b);
    for (int i = 0; i < P.ncmd && i < LIGNES_VUES; i++) { cJSON *m = cmdModele(P.cmd[i].id); if (!m) { ligneListe(i, i == MN.sel, "Commande annulée", ""); continue; }
        snprintf(b, sizeof b, "%d x %s", P.cmd[i].n, nomObjet(jstr(m, "objet", ""))); ligneListe(i, i == MN.sel, b, P.cmd[i].fait ? "livrée" : cmdPrete(i) ? "prête !" : ""); }
    cJSON *m = MN.sel < P.ncmd ? cmdModele(P.cmd[MN.sel].id) : NULL;
    if (m) { int s = MN.sel; const char *o = jstr(m, "objet", ""); int a = sacCompte(o); float y = ly;
        texte(jstr(m, "qui", "Un habitant"), dx, y, 28 * ECH, C4(0x2f4030, 1)); y += 46 * ECH;
        texteBloc(jstr(m, "texte", ""), dx, y, dw, 21 * ECH, C4(0x6c7f5f, 1)); y += 100 * ECH;
        snprintf(b, sizeof b, "%s : %d / %d", nomObjet(o), P.cmd[s].fait ? P.cmd[s].n : a, P.cmd[s].n); texte(b, dx, y, 23 * ECH, C4(P.cmd[s].fait || a >= P.cmd[s].n ? 0x3d9a5a : 0xd9534f, 1)); y += 44 * ECH;
        texte("Récompense :", dx, y, 21 * ECH, C4(0x8a5a2b, 1)); y += 32 * ECH;
        snprintf(b, sizeof b, "%d pièces", P.cmd[s].prix); texte(b, dx + 16 * ECH, y, 21 * ECH, C4(0x2f4030, 1)); y += 30 * ECH;
        int k = P.cmd[s].plan[0] ? recetteIdx(P.cmd[s].plan) : -1;
        if (k >= 0) { snprintf(b, sizeof b, "%s : %s", REC[k].lieu ? "Plan" : "Recette", recetteNom(&REC[k])); texteBloc(b, dx + 16 * ECH, y, dw - 16 * ECH, 21 * ECH, C4(0xb0508a, 1)); } }
    aide("A : livrer    B : retour");
}

/* ---------------------------------------------------------------- le coin des artisans sur la carte : le tableau et l'établi */
static int duelCaseLibre(int x, int y, int *ox, int *oy);   /* cartes.h */
static Habitant *cmdPoser(int id, int x, int z, int sorte, const char *nom, const char *role) {
    if (C.npnj >= MAX_PNJ) return NULL;
    Habitant *h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h); h->sorte = sorte; h->id = id; snprintf(h->nom, sizeof h->nom, "%s", nom); snprintf(h->role, sizeof h->role, "%s", role);
    h->x = h->x0 = x + .5f; h->z = h->z0 = z + .5f; h->rx0 = x; h->rz0 = z; h->lect = lecteurNeuf(); h->bloqueAvant = C.bloque[z][x]; C.bloque[z][x] = 1; C.haut[z][x] = 14;
    return h;
}
static void commandesPlacer(void) {
    cJSON *c = craftJ("commandes"), *it; if (!c || cJSON_IsFalse(cJSON_GetObjectItem(c, "actif"))) return;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(c, "cartes")) { if (strcmp(jstr(it, "carte", ""), C.id)) continue;
        int x, z, x2, z2, deja = 0; for (int i = 0; i < C.npnj; i++) deja |= C.pnj[i].sorte == HB_COMMANDES;
        if (deja || !duelCaseLibre(jnum(it, "x", -1) >= 0 ? (int)jnum(it, "x", 0) : C.L / 2 - 2, jnum(it, "y", -1) >= 0 ? (int)jnum(it, "y", 0) : C.H / 2 + 2, &x, &z)) return;
        cmdPoser(96030, x, z, HB_COMMANDES, "Tableau des commandes", "commandes");
        if (!cJSON_IsFalse(cJSON_GetObjectItem(c, "etabli")) && duelCaseLibre(x + 1, z, &x2, &z2)) cmdPoser(96031, x2, z2, HB_ATELIER, "Établi", "etabli");
        return; }
}
static void exclamation(V3 p);      /* compagnon.h */
static void commandesDessinerObjet(Habitant *h, V3 p) {
    const Mesh *m = recMesh("tableau-commandes"); if (m) dessinerM(m, m4mul(m4trans(p), m4rotY(h->angle)));
    commandesDuJour(); int prete = 0; for (int i = 0; i < P.ncmd; i++) prete |= cmdPrete(i);
    if (prete) exclamation(vadd(p, v3(0, 2.1f, 0)));
}

/* ---------------------------------------------------------------- la sauvegarde (vieSauver, vieCharger) */
static void craftSauver(cJSON *j) {
    int o = 0; for (int i = 0; i < OU_N; i++) o |= P.outil[i];
    if (o) { cJSON *a = cJSON_AddObjectToObject(j, "outils"); for (int i = 0; i < OU_N; i++) if (P.outil[i]) cJSON_AddNumberToObject(a, OUTIL_ID[i], P.outil[i] + 1); }
    if (P.nrecolte) { cJSON *a = cJSON_AddObjectToObject(j, "recolte"); double t = (double)time(NULL); for (int i = 0; i < P.nrecolte; i++) if (P.recolte[i].t > t) cJSON_AddNumberToObject(a, P.recolte[i].ou, P.recolte[i].t); }
    if (P.ncmd) { cJSON *a = cJSON_AddObjectToObject(j, "commandes"), *l; cJSON_AddNumberToObject(a, "jour", P.cmdJour); l = cJSON_AddArrayToObject(a, "liste");
        for (int i = 0; i < P.ncmd; i++) { cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "id", P.cmd[i].id); cJSON_AddNumberToObject(c, "n", P.cmd[i].n); cJSON_AddNumberToObject(c, "prix", P.cmd[i].prix);
            if (P.cmd[i].plan[0]) cJSON_AddStringToObject(c, "plan", P.cmd[i].plan); if (P.cmd[i].fait) cJSON_AddNumberToObject(c, "fait", 1); cJSON_AddItemToArray(l, c); } }
}
static void craftCharger(cJSON *j) {
    cJSON *a = cJSON_GetObjectItem(j, "outils"), *o;
    for (int i = 0; i < OU_N; i++) { int n = (int)jnum(a, OUTIL_ID[i], 1) - 1; P.outil[i] = n < 0 ? 0 : n > 9 ? 9 : n; }
    P.nrecolte = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "recolte")) if (cJSON_IsNumber(o) && o->string && P.nrecolte < MAX_RECOLTE) { snprintf(P.recolte[P.nrecolte].ou, sizeof P.recolte[0].ou, "%s", o->string); P.recolte[P.nrecolte++].t = o->valuedouble; }
    a = cJSON_GetObjectItem(j, "commandes"); P.cmdJour = (int)jnum(a, "jour", 0); P.ncmd = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(a, "liste")) if (P.ncmd < MAX_CMD) { snprintf(P.cmd[P.ncmd].id, sizeof P.cmd[0].id, "%s", jstr(o, "id", "")); snprintf(P.cmd[P.ncmd].plan, sizeof P.cmd[0].plan, "%s", jstr(o, "plan", ""));
        P.cmd[P.ncmd].n = (int)jnum(o, "n", 1); P.cmd[P.ncmd].prix = (int)jnum(o, "prix", 0); P.cmd[P.ncmd].fait = (int)jnum(o, "fait", 0); P.ncmd++; }
}
