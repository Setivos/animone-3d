/* outils.h — le craft et la cuisine (steve, 2026-12-23, idées 6 à 8), réglés dans contenu/craft3d.json (atelier → Craft et cuisine) :
   - les outils du héros : hache, pioche, arrosoir, canne à pêche, de 1 à 4 (outilNiveau) ; ils s'améliorent à l'établi : chaque
     amélioration est une recette comme les autres (craftRecettes, ajoutée à REC de vie.h) ;
   - les plans : une recette « plan » : true de recettes.json reste cachée tant que le drapeau « plan:<id> » n'est pas posé (planDonner) ;
   - le carnet de cuisine : un plat inconnu se découvre en mélangeant des ingrédients (melCuisiner), en le recevant d'une commande
     (commandes.h), ou tout seul quand on a « offertes » niveaux de Cuisine de plus que lui ; drapeau « recette:<id> ».
   La ferme (arrosoir) et la maison (plans) s'en servent aussi. Inclus par vie.h, juste après les recettes. */
#pragma once

static cJSON *CRAFT_J; static int CRAFT_LU;
static cJSON *craftJ(const char *k) { if (!CRAFT_LU) { CRAFT_LU = 1; CRAFT_J = lireJSON("craft3d.json"); } return cJSON_GetObjectItem(CRAFT_J, k); }

/* ---------------------------------------------------------------- les outils */
static const char *OUTIL_ID[OU_N] = {"hache", "pioche", "arrosoir", "canne", "filet"};
static int outilIdx(const char *id) { for (int i = 0; i < OU_N; i++) if (!strcmp(OUTIL_ID[i], id)) return i; return -1; }
static cJSON *outilFiche(int o) { cJSON *it; if (o >= 0 && o < OU_N) cJSON_ArrayForEach(it, craftJ("outils")) if (!strcmp(jstr(it, "id", ""), OUTIL_ID[o])) return it; return NULL; }
static int outilMax(int o) { int n = cJSON_GetArraySize(cJSON_GetObjectItem(outilFiche(o), "niveaux")); return n < 1 ? 1 : n; }
/* le niveau d'un outil : 1 = celui du départ ; 0 = pas encore (la pioche se fabrique ou s'achète) */
static int outilNiveau(const char *id) {
    int o = outilIdx(id); if (o < 0) return 1;
    if (o == OU_PIOCHE) { minageCharger(); if (sacCompte(MINE.pioche) < 1) return 0; }
    if (o == OU_FILET && sacCompte("filet-insectes") < 1) return 0;      /* le conservateur du musée en donne un (musee.h) */
    int n = 1 + P.outil[o], m = outilMax(o); return n < 1 ? 1 : n > m ? m : n;
}
static cJSON *outilNiv(int o, int n) { return cJSON_GetArrayItem(cJSON_GetObjectItem(outilFiche(o), "niveaux"), n - 1); }
/* un réglage de l'outil à son niveau (« coups », « bonus », « zone »…) */
static float outilVal(const char *id, const char *cle, float def) { int n = outilNiveau(id); return n < 1 ? def : (float)jnum(outilNiv(outilIdx(id), n), cle, def); }
static const char *outilNom(int o, int n) { return jstr(outilNiv(o, n), "nom", jstr(outilFiche(o), "nom", OUTIL_ID[o])); }

/* ---------------------------------------------------------------- les recettes : les améliorations, les plans, le carnet */
#define MEL MAXRECETTES                     /* la ligne « Essayer un mélange » de la cuisinière (REC[MEL], vide) */
static int recetteIng(Recette *r, const char *txt) {       /* « bois:2, resine:1 » ; 0 si un ingrédient n'existe pas */
    char l[200]; snprintf(l, sizeof l, "%s", txt); r->ning = 0;
    for (char *t = strtok(l, ","); t && r->ning < 4; t = strtok(NULL, ",")) { while (*t == ' ') t++; char id[40]; int q = lireDon(t, id, sizeof id);
        if (!objetDe(id) && !strstr(id, "bulle")) return 0;
        snprintf(r->ing[r->ning], 32, "%s", id); r->q[r->ning++] = q; }
    return r->ning > 0;
}
static void craftRecettes(void) {
    snprintf(REC[MEL].id, sizeof REC[MEL].id, "melange"); REC[MEL].niveau = 1;
    for (int o = 0; o < OU_N; o++) for (int n = 2; n <= outilMax(o) && NREC < MAXRECETTES; n++) {
        cJSON *v = outilNiv(o, n); Recette *r = &REC[NREC]; memset(r, 0, sizeof *r);
        if (!recetteIng(r, jstr(v, "ingredients", ""))) continue;
        snprintf(r->id, sizeof r->id, "outil-%s-%d", OUTIL_ID[o], n); r->lieu = 1; r->outil = o + 1; r->outilNiv = n; r->nd = 1;
        r->niveau = (int)jnum(v, "artisanat", 1); if (r->niveau < 1) r->niveau = 1; r->xp = 6 + 6 * n; NREC++;
    }
}
/* la connaît-on ? (un plan reçu, un plat découvert) ; une amélioration : seulement celle qui suit */
static int recetteConnue(const Recette *r) {
    char d[48];
    if (r->outil) return P.outil[r->outil - 1] + 2 == r->outilNiv && outilNiveau(OUTIL_ID[r->outil - 1]) > 0;
    snprintf(d, sizeof d, "%s:%s", r->lieu ? "plan" : "recette", r->id);
    if (r->plan) return aDrap(d);
    if (r->lieu || r->niveau <= 1) return 1;
    cJSON *cu = craftJ("cuisine"); if (cJSON_IsFalse(cJSON_GetObjectItem(cu, "decouverte"))) return 1;
    return compNiveau("cuisine") >= r->niveau + (int)jnum(cu, "offertes", 2) || aDrap(d);
}
static int recetteIdx(const char *id) { recettesCharger(); for (int i = 0; i < NREC; i++) if (!strcmp(REC[i].id, id)) return i; return -1; }
/* apprendre une recette (plan de meuble ou plat) ; 0 si on la connaît déjà */
static int planDonner(const char *id) {
    int i = recetteIdx(id); if (i < 0 || REC[i].outil || recetteConnue(&REC[i])) return 0;
    char d[48]; snprintf(d, sizeof d, "%s:%s", REC[i].lieu ? "plan" : "recette", id); poserDrap(d); return 1;
}

/* ---------------------------------------------------------------- « Essayer un mélange » : jusqu'à 4 ingrédients du sac */
#define MEL_MAX 96
static struct { int on, n, nl; char ing[4][32], l[MEL_MAX][32]; } MX;
static int melDans(const char *id) { for (int i = 0; i < MX.n; i++) if (!strcmp(MX.ing[i], id)) return i; return -1; }
static void melListe(void) {
    MX.nl = 0;
    for (int s = 0; s < P.nsac && MX.nl < MEL_MAX; s++) { if (P.sac[s].n < 1) continue; int ok = 0;
        for (int i = 0; i < NREC && !ok; i++) if (!REC[i].lieu) for (int g = 0; g < REC[i].ning; g++) if (!strcmp(REC[i].ing[g], P.sac[s].id)) ok = 1;
        if (ok) snprintf(MX.l[MX.nl++], 32, "%s", P.sac[s].id); }
    for (int i = MX.n - 1; i >= 0; i--) if (sacCompte(MX.ing[i]) < 1) { memmove(MX.ing[i], MX.ing[i + 1], sizeof MX.ing[0] * (size_t)(MX.n - 1 - i)); MX.n--; }
}
static void melChoisir(const char *id) {
    int i = melDans(id);
    if (i >= 0) { memmove(MX.ing[i], MX.ing[i + 1], sizeof MX.ing[0] * (size_t)(MX.n - 1 - i)); MX.n--; return; }
    if (MX.n >= 4) { snprintf(MN.msg, sizeof MN.msg, "La marmite est pleine : quatre ingrédients au plus."); MN.msgT = 2; return; }
    char t[32]; snprintf(t, sizeof t, "%s", id); memcpy(MX.ing[MX.n++], t, sizeof t);
}
/* la recette qui demande exactement ces ingrédients (d'abord une qu'on ne connaît pas) ; -1 si aucune */
static int melTrouver(void) {
    int t = -1;
    for (int i = 0; i < NREC; i++) { if (REC[i].lieu || REC[i].ning != MX.n || !MX.n) continue;
        int ok = 1; for (int g = 0; g < REC[i].ning; g++) if (melDans(REC[i].ing[g]) < 0) ok = 0;
        if (ok && (t < 0 || !recetteConnue(&REC[i]))) { t = i; if (!recetteConnue(&REC[i])) break; } }
    return t;
}
static void cuisiner(int k);
static void melCuisiner(void) {
    if (!MX.n) { snprintf(MN.msg, sizeof MN.msg, "Choisis d'abord des ingrédients."); MN.msgT = 2; return; }
    int k = melTrouver();
    if (k < 0) {
        const char *rate = jstr(craftJ("cuisine"), "rate", "potee-surprise");
        for (int i = 0; i < MX.n; i++) sacAjouter(MX.ing[i], -1);
        compGagner("cuisine", 1); if (objetDe(rate)) sacAjouter(rate, 1);
        snprintf(MN.msg, sizeof MN.msg, "Oups, ça n'a pas donné ce que tu voulais... Tu obtiens : %s.", objetNom(rate)); MN.msgT = 3; melListe(); return;
    }
    Recette *r = &REC[k];
    if (!recetteDebloquee(r)) { snprintf(MN.msg, sizeof MN.msg, "Quelle bonne odeur ! Mais il faut le niveau %d de Cuisine pour réussir ce plat.", r->niveau); MN.msgT = 3; return; }
    for (int g = 0; g < r->ning; g++) if (sacCompte(r->ing[g]) < r->q[g]) { snprintf(MN.msg, sizeof MN.msg, "Tu tiens quelque chose ! Il faudrait %d x %s.", r->q[g], nomObjet(r->ing[g])); MN.msgT = 3; return; }
    int neuf = planDonner(r->id); cuisiner(k); MX.n = 0; melListe();
    if (neuf) { int c = compIdx("cuisine"); if (c >= 0) compGagner("cuisine", COMP[c].nouveau); compter("recettes", 1); sfx_succes();
        snprintf(MN.msg, sizeof MN.msg, "Nouvelle recette dans ton carnet : %s !", recetteNom(r)); MN.msgT = 3.5f; }
}
/* combien de recettes connues à cet atelier (sans les outils) */
static int carnetCompte(int lieu, int *total) { int n = 0, t = 0; for (int i = 0; i < NREC; i++) if (REC[i].lieu == lieu && !REC[i].outil) { t++; n += recetteConnue(&REC[i]); } if (total) *total = t; return n; }
