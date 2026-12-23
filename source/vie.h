/* vie.h — la vie au village (zone 1, étape 4), comme Animone 2D (calins.h, ranch.h, pension.h, cuisine.h, vie.h, village.h) :
   - la réserve : les Animones attrapés quand l'équipe est pleine (menu → Vie au village → Réserve, ou Y dans l'équipe) ;
   - les câlins : A devant l'Animone qui suit : le caresser, le brosser, lui donner une friandise (de l'amitié, une fois par jour) ;
   - le ranch (carte « ranch ») : jusqu'à 10 Animones de la réserve y vivent et s'y promènent ; ils grandissent avec le temps,
     trouvent des objets et produisent (production.json) ; la fermière (rôle « ranch ») donne tout ça et ouvre l'écran du ranch ;
   - la pension (rôle « pension ») : deux Animones confiés jouent ensemble et trouvent un œuf, qui éclot en marchant ;
   - les ateliers des cartes (cuisinière, établi) : les recettes (recettes.json) ; les plats soignent ou donnent un bonus ;
   - les compétences (competences.json) : de l'expérience à chaque action, des niveaux, des recettes réservées ;
   - les collections (collections.json) : des points brillants sur les cartes, différents chaque jour, selon le milieu ;
   - le minage : un filon (objet « filon ») se mine une fois par jour avec une pioche (village.json → minage) ;
   - les boutiques vendent en plus, selon les badges, ce que dit boutiques.json (parBadges).
   Les fichiers viennent d'Animone 2D (tools/copier_histoire.py). */
#pragma once

/* le Village des Joueurs (village.h, inclus après) */
static int RVAL = 1;          /* l'écran du ranch montre le ranch (Mon.ranch = 1) ou l'enclos de mon terrain (2) */
static void enclosPlacer(void); static int enclosMax(void); static int villageInteragir(void); static void villageCarte(void); static void villageMaj(float dt); static int jardinGesteMaj(float dt);
static void villageCase(int x, int z); static void villageSauver(cJSON *j); static void villageChargerPartie(cJSON *j);
static int villageLignes(void); static int villageMajPage(int retour); static int villageDessinerPage(void); static void villageDessiner3D(void); static void villageDessiner2D(void);

/* l'état des écrans de la vie au village (les pages du menu sont dans MN, menus.h) */
enum { CA_CARESSE = 1, CA_BROSSE = 2, CA_FRIANDISE = 4 };
static struct {
    int calin, calinQui, calinSel; float calinT, joie, brosse; char calinMsg[160];   /* un câlin à l'Animone qui suit */
    struct { V3 p, v; float t; int sorte; } part[40];                               /* cœurs (0), étoiles (1), poils brossés (2) */
    int choix, choixSel, nchoix; char choixQ[400], choixL[4][48]; void (*choixFait)(int);   /* une question (la pension) */
    Habitant *hab;                     /* l'habitant à qui l'on parle (fermière, pension) */
    int col, resMode, resQui;          /* ranch : la colonne ; réserve : 0 la liste, 1 échanger avec, 2 déposer */
    int lieu, carnet, liste[242], nliste;      /* l'atelier ouvert (0 cuisine, 1 établi) et ses recettes */
    float mineT; int mineQui;          /* un filon qu'on vient de miner (des éclats) */
    int init; Mesh etoile, cuisiniere, etabli, filon, cristaux;
} V = {.resQui = -1};

/* ---------------------------------------------------------------- les saisons (comme Animone 2D, carte.h) */
static const char *SAISON_ID[4] = {"hiver", "printemps", "ete", "automne"};
static int saisonIdx(void) { int m; dateJeu(&m, NULL, NULL); return m == 12 || m <= 2 ? 0 : m <= 5 ? 1 : m <= 8 ? 2 : 3; }
static int saisonsMasque(cJSON *v) {
    int m = 0; cJSON *it;
    if (cJSON_IsArray(v)) cJSON_ArrayForEach(it, v) if (cJSON_IsString(it)) for (int k = 0; k < 4; k++) if (!strcmp(it->valuestring, SAISON_ID[k])) m |= 1 << k;
    return m;
}

/* ---------------------------------------------------------------- les compétences (competences.json) */
#define MAXCOMP 10
#define MAXNIV 12
typedef struct { char id[24], nom[32], desc[140]; int gain, nouveau, nniv; int seuil[MAXNIV]; char titre[MAXNIV][28]; } Competence;
static Competence COMP[MAXCOMP]; static int NCOMP = -1;
static void competencesCharger(void) {
    if (NCOMP >= 0) return;
    NCOMP = 0; cJSON *j = lireJSON("competences.json"); cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "competences")) if (NCOMP < MAXCOMP) {
        Competence *c = &COMP[NCOMP]; memset(c, 0, sizeof *c);
        snprintf(c->id, sizeof c->id, "%s", jstr(it, "id", "")); if (!c->id[0]) continue;
        snprintf(c->nom, sizeof c->nom, "%s", jstr(it, "nom", c->id)); snprintf(c->desc, sizeof c->desc, "%s", jstr(it, "description", ""));
        c->gain = (int)jnum(it, "gain", 5); c->nouveau = (int)jnum(it, "nouveau", 10);
        cJSON *n; int prec = -1;
        cJSON_ArrayForEach(n, cJSON_GetObjectItem(it, "niveaux")) if (c->nniv < MAXNIV) {
            int s = (int)jnum(n, "xp", 0); if (s <= prec) s = prec + 1; prec = s;
            c->seuil[c->nniv] = c->nniv == 0 ? 0 : s; snprintf(c->titre[c->nniv], 28, "%s", jstr(n, "titre", "")); c->nniv++; }
        if (!c->nniv) { c->nniv = 1; c->seuil[0] = 0; }
        NCOMP++;
    }
    cJSON_Delete(j);
}
static int compIdx(const char *id) { competencesCharger(); for (int i = 0; i < NCOMP; i++) if (!strcmp(COMP[i].id, id)) return i; return -1; }
static int *compXpPtr(const char *id, int cree) {
    for (int i = 0; i < P.ncomp; i++) if (!strcmp(P.comp[i].id, id)) return &P.comp[i].xp;
    if (!cree || P.ncomp >= 12) return NULL;
    snprintf(P.comp[P.ncomp].id, 24, "%s", id); P.comp[P.ncomp].xp = 0; return &P.comp[P.ncomp++].xp;
}
static int compXp(const char *id) { int *x = compXpPtr(id, 0); return x ? *x : 0; }
static int compNiveauXp(int c, int xp) { int n = 1; for (int k = 1; k < COMP[c].nniv; k++) if (xp >= COMP[c].seuil[k]) n = k + 1; return n; }
static int compNiveau(const char *id) { int c = compIdx(id); return c < 0 ? 1 : compNiveauXp(c, compXp(id)); }
/* gagner de l'expérience (xp < 0 : le gain habituel de la compétence) ; un petit mot quand on monte de niveau */
static void compGagner(const char *id, int xp) {
    int c = compIdx(id); if (c < 0) return;
    if (xp < 0) xp = COMP[c].gain; if (xp <= 0) return;
    int *p = compXpPtr(id, 1); if (!p) return;
    int avant = compNiveauXp(c, *p); *p += xp; int apres = compNiveauXp(c, *p);
    if (apres > avant) { char b[120]; const char *t = COMP[c].titre[apres - 1];
        snprintf(b, sizeof b, "%s : niveau %d !%s%s", COMP[c].nom, apres, t[0] ? " " : "", t); infoBreve(b); M.infoT = 3.5f; }
}

/* ---------------------------------------------------------------- la production (production.json) */
#define MAXPRODU 200
typedef struct { char esp[32], donne[32]; float heures; int quantite; } Producteur;
static Producteur PRODU[MAXPRODU]; static int NPRODU = -1, PROD_PLAFOND = 6;
static void productionCharger(void) {
    if (NPRODU >= 0) return;
    NPRODU = 0; cJSON *j = lireJSON("production.json"); cJSON *it; if (!j) return;
    PROD_PLAFOND = (int)jnum(j, "plafond", 6); if (PROD_PLAFOND < 1) PROD_PLAFOND = 1;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "producteurs")) if (NPRODU < MAXPRODU) {
        Producteur *p = &PRODU[NPRODU];
        snprintf(p->esp, sizeof p->esp, "%s", jstr(it, "espece", "")); snprintf(p->donne, sizeof p->donne, "%s", jstr(it, "donne", ""));
        p->heures = (float)jnum(it, "heures", 4); if (p->heures < 0.1f) p->heures = 0.1f;
        p->quantite = (int)jnum(it, "quantite", 1); if (p->quantite < 1) p->quantite = 1;
        if (p->esp[0] && objetDe(p->donne)) NPRODU++;
    }
    cJSON_Delete(j);
}
static int producteurDe(const Mon *m) { productionCharger(); for (int i = 0; i < NPRODU; i++) if (!strcmp(PRODU[i].esp, ESP[m->esp].id)) return i; return -1; }
/* le temps passe pour un Animone du ranch (h heures) : sa production avance (un ami très proche produit plus vite) */
static void productionAvance(Mon *m, double h) {
    int p = producteurDe(m); if (p < 0 || h <= 0) return;
    m->prodAcc += (float)(h / PRODU[p].heures) * (m->ami >= 200 ? 1.25f : 1.f);
    if (m->prodAcc > PROD_PLAFOND) m->prodAcc = (float)PROD_PLAFOND;
}
/* une liste « 2 x Laine, 1 x Miel » (pour les dialogues) */
typedef struct { char id[32]; int q; } Lot;
static int lotAjout(Lot *l, int n, int max, const char *id, int q) {
    for (int k = 0; k < n; k++) if (!strcmp(l[k].id, id)) { l[k].q += q; return n; }
    if (n < max) { snprintf(l[n].id, sizeof l[n].id, "%s", id); l[n].q = q; n++; }
    return n;
}
static void lotTexte(const Lot *l, int n, char *b, size_t cap) {
    size_t u = 0; b[0] = 0;
    for (int k = 0; k < n && u + 60 < cap; k++) u += (size_t)snprintf(b + u, cap - u, "%s%d x %s", k ? ", " : "", l[k].q, objetNom(l[k].id));
}
/* ramasser ce qu'ont produit les Animones du ranch ; renvoie le nombre d'objets */
static int productionRamasser(char *b, size_t cap) {
    Lot vu[24]; int nv = 0, total = 0; b[0] = 0; memset(vu, 0, sizeof vu);
    for (int i = 0; i < P.nres; i++) {
        Mon *m = &P.reserve[i]; if (m->ranch != RVAL) continue;
        int p = producteurDe(m), f = (int)m->prodAcc; if (p < 0 || f < 1) continue;
        m->prodAcc -= (float)f; int q = f * PRODU[p].quantite;
        sacAjouter(PRODU[p].donne, q); total += q; amiGain(m, 1); nv = lotAjout(vu, nv, 24, PRODU[p].donne, q);
    }
    lotTexte(vu, nv, b, cap);
    if (total) { int e = compIdx("elevage"); compGagner("elevage", e >= 0 ? COMP[e].gain * total : 0); }
    return total;
}
static int productionPrete(const Mon *m, const char **obj) {
    int p = producteurDe(m); *obj = p >= 0 ? PRODU[p].donne : NULL;
    return p >= 0 ? (int)m->prodAcc * PRODU[p].quantite : 0;
}

/* ---------------------------------------------------------------- le ranch */
#define RANCH_MAX 10
static const char *RANCH_TROUVAILLES[] = {"baie-douce", "baie-douce", "graine-baie", "bulle", "biscuit-calin", "graine-biscuit", "grande-baie"};
static int ranchNb(void) { int n = 0; for (int i = 0; i < P.nres; i++) if (P.reserve[i].ranch == RVAL) n++; return n; }
static int fermePlaces(void); static const char *fermeRoleNom(const Mon *m); static void fermeAidesPlacer(void);   /* ferme.h : la cabane des aidants (RVAL = 4) */
static int ranchCap(void) { return RVAL == 4 ? fermePlaces() : RVAL == 2 ? enclosMax() : RANCH_MAX; }
static int irand(int a, int b) { return b <= a ? a : a + rand() % (b - a + 1); }
/* le temps passé depuis la dernière visite : de l'expérience, des trouvailles, la production ; renvoie combien ont grandi */
static int ranchMaj(void) {
    double now = (double)time(NULL);
    if (P.ranchT <= 0 || now < P.ranchT) { P.ranchT = now; return 0; }
    double h = (now - P.ranchT) / 3600.0; if (h < 0.05) return 0;
    if (h > 48) h = 48;
    P.ranchT = now; int monte = 0;
    for (int i = 0; i < P.nres; i++) { Mon *m = &P.reserve[i]; if (m->ranch < 1) continue;      /* le ranch, et l'enclos de mon terrain */
        productionAvance(m, h);
        int pas = xpPourNiveau(m->niv + 1) - xpPourNiveau(m->niv); m->xp += (int)(pas * 0.06 * h);
        int grandi = 0;
        while (m->niv < 100 && m->xp >= xpPourNiveau(m->niv + 1)) {       /* il grandit tout seul (pas de 5e attaque au ranch) */
            int x = m->xp; m->niv++; calculerStats(m); m->pv = m->pvmax; m->xp = x; grandi = 1;
            Espece *e = &ESP[m->esp];
            for (int k = 0; k < e->natt; k++) if (e->att[k].niveau == m->niv && m->natt < 4) {
                int a = e->att[k].att, connu = 0; for (int q = 0; q < m->natt; q++) if (m->att[q] == a) connu = 1;
                if (!connu) m->att[m->natt++] = a; }
        }
        monte += grandi;
        for (double t = 0; t + 2 <= h && m->ranch == 1; t += 2) if (irand(1, 100) <= 30 && P.nranchObj < 10) {    /* une trouvaille toutes les 2 heures, parfois */
            const char *id = RANCH_TROUVAILLES[irand(0, (int)(sizeof RANCH_TROUVAILLES / sizeof *RANCH_TROUVAILLES) - 1)];
            if (objetDe(id) || strstr(id, "bulle")) snprintf(P.ranchObj[P.nranchObj++], 28, "%s", id); }
    }
    return monte;
}
/* les Animones du ranch se promènent sur la carte du ranch (promeneurs.h : PROM[].res = leur place dans la réserve + 1) */
static void vieRanchPromeneurs(float jx, float jz) {
    if (!C.ranch) return;
    for (int i = 0; i < P.nres && NPROM < MAX_PROM; i++) if (P.reserve[i].ranch == 1) {
        for (int essai = 0; essai < 200; essai++) {
            int x = 1 + rand() % (C.L - 2), z = 1 + rand() % (C.H - 2);
            if (!promCaseLibre(x, z) || fabsf(x + .5f - jx) + fabsf(z + .5f - jz) < 2) continue;
            Promeneur *p = &PROM[NPROM++]; memset(p, 0, sizeof *p);
            p->esp = P.reserve[i].esp; p->res = i + 1; p->x = x + .5f; p->z = z + .5f; p->angle = hasard() * 2 * PI;
            p->pause = hasard() * 2; p->but = v3(p->x, 0, p->z); p->l = lecteurNeuf();
            break;
        }
    }
}
static void ranchReplacer(void) { if (C.ranch) promeneursPlacer(M.x, M.z); }

/* ---------------------------------------------------------------- les recettes (recettes.json) : cuisinière et établi */
#define MAXRECETTES 240
typedef struct { char id[32], ing[4][32], donne[32], tenue[40]; int q[4], ning, nd, lieu, niveau, xp, plan, outil, outilNiv; } Recette;   /* lieu : 0 cuisine, 1 établi, 2 couture ; tenue : « haut:Kimono » (apparence.h) */
/* plan : cachée tant qu'on n'a pas le plan ; outil (1…OU_N), outilNiv : une amélioration d'outil (outils.h) */
static Recette REC[MAXRECETTES + 1]; static int NREC = -1;
static void craftRecettes(void); static int recetteConnue(const Recette *r); static const char *outilNom(int o, int n);      /* outils.h */
static const char *LIEU_NOM[3] = {"Cuisine", "Artisanat", "Couture"}, *LIEU_COMP[3] = {"cuisine", "artisanat", "couture"};
static void recettesCharger(void) {
    if (NREC >= 0) return;
    NREC = 0; cJSON *j = lireJSON("recettes.json"); cJSON *it; if (!j) return;
    int plein = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "recettes")) if (NREC < MAXRECETTES) {
        Recette *r = &REC[NREC]; memset(r, 0, sizeof *r);
        snprintf(r->id, sizeof r->id, "%s", jstr(it, "id", ""));
        char l[200]; snprintf(l, sizeof l, "%s", jstr(it, "ingredients", ""));
        for (char *t = strtok(l, ","); t && r->ning < 4; t = strtok(NULL, ",")) { while (*t == ' ') t++; char id[40]; int q = lireDon(t, id, sizeof id);
            if (objetDe(id) || strstr(id, "bulle")) { snprintf(r->ing[r->ning], 32, "%s", id); r->q[r->ning++] = q; } else plein = 1; }
        char id[40]; r->nd = lireDon(jstr(it, "donne", ""), id, sizeof id); snprintf(r->donne, sizeof r->donne, "%s", id);
        { const char *lieu = jstr(it, "lieu", "cuisine"); r->lieu = !strcmp(lieu, "etabli") ? 1 : !strcmp(lieu, "couture") ? 2 : 0; }
        r->niveau = (int)jnum(it, "niveau", 1); if (r->niveau < 1) r->niveau = 1;
        r->xp = (int)jnum(it, "xp", 0); if (r->xp <= 0) r->xp = 4 + 4 * r->niveau;
        snprintf(r->tenue, sizeof r->tenue, "%s", jstr(it, "tenue", "")); r->plan = cJSON_IsTrue(cJSON_GetObjectItem(it, "plan"));
        if (plein) { plein = 0; continue; }                /* un ingrédient n'existe pas : pas de recette au rabais */
        if (r->ning && (r->tenue[0] ? apTenueTrouver(r->tenue) >= 0 : objetDe(r->donne) || strstr(r->donne, "bulle") != NULL)) NREC++;   /* une tenue : une pièce de l'apparence (apparence.h) */
    }
    cJSON_Delete(j); craftRecettes();
}
static int recetteDebloquee(const Recette *r) { return compNiveau(LIEU_COMP[r->lieu]) >= r->niveau; }
static int recettePossible(const Recette *r) { if (!recetteDebloquee(r)) return 0; for (int i = 0; i < r->ning; i++) if (sacCompte(r->ing[i]) < r->q[i]) return 0; return 1; }
static const char *nomObjet(const char *id) { return strstr(id, "bulle") && !objetDe(id) ? "Bulle" : objetNom(id); }
/* l'icône d'une recette (icones.h) : l'objet, l'outil à son niveau, ou la bobine de la couture */
static const char *OUTIL_ID[];      /* outils.h */
static const char *recetteIco(const Recette *r) { static char b[64]; if (r->outil) { snprintf(b, sizeof b, "ui:outil-%s-%d", OUTIL_ID[r->outil - 1], r->outilNiv); return b; } return r->tenue[0] ? "ui:couture" : r->donne; }
/* ce que donne une recette : un objet, ou une tenue (apparence.h) */
static const char *recetteNom(const Recette *r) { if (r->outil) return outilNom(r->outil - 1, r->outilNiv);
    static char b[64]; int i = r->tenue[0] ? apTenueTrouver(r->tenue) : -1;
    if (i < 0) return nomObjet(r->donne); snprintf(b, sizeof b, "Tenue : %s", APP[i].nom); return b; }

/* ---------------------------------------------------------------- les collections (collections.json) */
#define MAXCCAT 8
#define MAXCOLL 128
static const char *MILIEUX[] = {"village", "foret", "route", "grotte", "lac", "montagne", "plage", "ligue"};
#define NMILIEUX 8
typedef struct { char id[24], nom[32], desc[120], objet[32]; int argent; V3 coul; } CollCat;
typedef struct { char id[32]; int cat, milieux, moment, saisons, rarete; } CollItem;   /* moment : 0 toujours, 1 le jour, 2 la nuit */
static CollCat CCAT[MAXCCAT]; static int NCCAT = -1;
static CollItem CITEM[MAXCOLL]; static int NCITEM, COLL_PAR_CARTE = 3;
static int milieuMasque(cJSON *a) {
    int m = 0; cJSON *it;
    cJSON_ArrayForEach(it, a) if (cJSON_IsString(it)) for (int k = 0; k < NMILIEUX; k++) if (!strcmp(it->valuestring, MILIEUX[k])) m |= 1 << k;
    return m;
}
static void collectionsCharger(void) {
    if (NCCAT >= 0) return;
    NCCAT = NCITEM = 0; COLL_PAR_CARTE = 3;
    cJSON *j = lireJSON("collections.json"); if (!j) return;
    COLL_PAR_CARTE = (int)clampf((float)jnum(j, "parCarte", 3), 0, 8);
    cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "categories")) if (NCCAT < MAXCCAT) {
        CollCat *c = &CCAT[NCCAT]; memset(c, 0, sizeof *c);
        snprintf(c->id, sizeof c->id, "%s", jstr(it, "id", "")); if (!c->id[0]) continue;
        snprintf(c->nom, sizeof c->nom, "%s", jstr(it, "nom", c->id)); snprintf(c->desc, sizeof c->desc, "%s", jstr(it, "description", ""));
        c->coul = couleurHex(jstr(it, "couleur", "#ffe27a"));
        cJSON *r = cJSON_GetObjectItem(it, "recompense"); c->argent = (int)jnum(r, "argent", 0); snprintf(c->objet, sizeof c->objet, "%s", jstr(r, "objet", ""));
        NCCAT++;
    }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "trouvailles")) if (NCITEM < MAXCOLL) {
        CollItem *c = &CITEM[NCITEM]; memset(c, 0, sizeof *c);
        snprintf(c->id, sizeof c->id, "%s", jstr(it, "id", "")); if (!objetDe(c->id)) continue;
        const char *cat = jstr(it, "categorie", ""); c->cat = -1; for (int k = 0; k < NCCAT; k++) if (!strcmp(CCAT[k].id, cat)) c->cat = k;
        if (c->cat < 0) continue;
        c->milieux = milieuMasque(cJSON_GetObjectItem(it, "milieux")); if (!c->milieux) c->milieux = (1 << NMILIEUX) - 1;
        const char *mo = jstr(it, "moment", ""); c->moment = !strcmp(mo, "jour") ? 1 : !strcmp(mo, "nuit") ? 2 : 0;
        c->saisons = saisonsMasque(cJSON_GetObjectItem(it, "saisons"));
        c->rarete = (int)clampf((float)jnum(it, "rarete", 1), 1, 5);
        NCITEM++;
    }
    cJSON_Delete(j);
}
static int collConnu(const char *id) { for (int i = 0; i < P.ncollec; i++) if (!strcmp(P.collec[i], id)) return 1; return 0; }
static int collCatCompte(int c, int *total) { int n = 0, t = 0; for (int i = 0; i < NCITEM; i++) if (CITEM[i].cat == c) { t++; if (collConnu(CITEM[i].id)) n++; } if (total) *total = t; return n; }
static int collFinie(const char *cat) { for (int i = 0; i < P.ncollecFini; i++) if (!strcmp(P.collecFini[i], cat)) return 1; return 0; }
/* les points brillants de la carte : quelques-uns par jour, toujours aux mêmes endroits ce jour-là */
typedef struct { int x, z, cat; } Brillant;
static Brillant BRI[8]; static int NBRI;
static int milieuIci(void) {
    if (C.interieur) return -1;
    carteMondeCharger(); int z = cmIdx(C.id); if (z < 0) return -1;
    for (int k = 0; k < NMILIEUX; k++) if (!strcmp(CM.z[z].icone, MILIEUX[k])) return k;
    return -1;
}
static unsigned briHash(const char *s, unsigned h) { while (*s) h = h * 31u + (unsigned char)*s++; return h; }
static void briCle(int x, int z, char *k, size_t n) { snprintf(k, n, "%.28s:%d:%d", C.id, x, z); }
static int briPris(int x, int z) { char k[40]; briCle(x, z, k, sizeof k); for (int i = 0; i < P.ncollecPris; i++) if (!strcmp(P.collecPris[i], k)) return 1; return 0; }
static void collectionsPlacer(void) {
    NBRI = 0; collectionsCharger(); if (!NCITEM || !COLL_PAR_CARTE) return;
    int mi = milieuIci(); if (mi < 0) return;
    int j = jourDuJeu(); if (P.collecJour != j) { P.collecJour = j; P.ncollecPris = 0; }
    int cats[MAXCCAT], nc = 0;
    for (int c = 0; c < NCCAT; c++) { int ok = 0; for (int i = 0; i < NCITEM; i++) if (CITEM[i].cat == c && (CITEM[i].milieux >> mi & 1)) ok = 1; if (ok) cats[nc++] = c; }
    if (!nc) return;
    unsigned h = briHash(C.id, (unsigned)j * 2654435761u); int voulu = COLL_PAR_CARTE + (C.L * C.H > 1600 ? 1 : 0);
    for (int essai = 0; essai < 400 && NBRI < voulu; essai++) {
        h = h * 1103515245u + 12345u; int x = 1 + (int)((h >> 8) % (unsigned)(C.L > 2 ? C.L - 2 : 1));
        h = h * 1103515245u + 12345u; int z = 1 + (int)((h >> 8) % (unsigned)(C.H > 2 ? C.H - 2 : 1));
        h = h * 1103515245u + 12345u; int cat = cats[(h >> 8) % (unsigned)nc];
        if (C.bloque[z][x] || C.herbe[z][x]) continue;
        int pres = 0; for (int k = 0; k < NBRI; k++) if (abs(BRI[k].x - x) + abs(BRI[k].z - z) < 4) pres = 1;
        for (int k = 0; k < C.npass; k++) if (abs(C.pass[k].x - x) + abs(C.pass[k].y - z) < 2) pres = 1;
        for (int k = 0; k < C.npnj; k++) if ((int)C.pnj[k].x == x && (int)C.pnj[k].z == z) pres = 1;
        if (pres) continue;
        BRI[NBRI].x = x; BRI[NBRI].z = z; BRI[NBRI].cat = cat; NBRI++;
    }
}
/* tirer la trouvaille : selon le milieu, l'heure et la saison ; la rareté pèse sur le tirage */
static int collTirer(int cat, int mi) {
    static const int POIDS[6] = {0, 60, 26, 10, 4, 1};
    int cand[MAXCOLL], poids[MAXCOLL], n = 0, tot = 0, nuit = estNuit(), sa = saisonIdx();
    for (int pass = 0; pass < 2 && !n; pass++)
        for (int i = 0; i < NCITEM; i++) { CollItem *c = &CITEM[i];
            if (c->cat != cat || !(c->milieux >> mi & 1)) continue;
            if (pass == 0 && ((c->moment == 1 && nuit) || (c->moment == 2 && !nuit) || (c->saisons && !(c->saisons >> sa & 1)))) continue;
            if (pass == 1 && c->rarete >= 4) continue;           /* rien de ce moment-ci : un commun d'un autre moment */
            cand[n] = i; poids[n] = POIDS[c->rarete] * (compNiveau("exploration") >= 5 && c->rarete >= 3 ? 2 : 1); tot += poids[n]; n++; }
    if (!n) return -1;
    int r = irand(1, tot); for (int k = 0; k < n; k++) { r -= poids[k]; if (r <= 0) return cand[k]; }
    return cand[n - 1];
}
static void fermeGraineTrouver(void);    /* ferme.h : parfois, une graine rare */
static void briRamasser(int k) {
    int mi = milieuIci(); if (mi < 0 || k < 0 || k >= NBRI) return;
    int i = collTirer(BRI[k].cat, mi);
    if (P.ncollecPris < 48) briCle(BRI[k].x, BRI[k].z, P.collecPris[P.ncollecPris++], 40);
    if (i < 0) { dire("Ce n'était qu'un reflet..."); return; }
    int nouveau = !collConnu(CITEM[i].id);
    sacAjouter(CITEM[i].id, 1);
    if (nouveau && P.ncollec < 128) snprintf(P.collec[P.ncollec++], 28, "%s", CITEM[i].id);
    int ec = compIdx("exploration"); compGagner("exploration", ec >= 0 ? COMP[ec].gain + (nouveau ? COMP[ec].nouveau : 0) : 0);
    int f = premierDebout(); if (f >= 0) amiGain(&P.equipe[f], 1);
    static const char *ETOILES[6] = {"", "commun", "peu commun", "rare", "très rare", "légendaire"};
    char b[220]; snprintf(b, sizeof b, "Tu as trouvé : %s ! (%s)", objetNom(CITEM[i].id), ETOILES[CITEM[i].rarete]); dire(b); fermeGraineTrouver();
    if (nouveau) { int tot, vus = collCatCompte(CITEM[i].cat, &tot);
        snprintf(b, sizeof b, "Nouveau dans ta collection « %s » : %d sur %d.", CCAT[CITEM[i].cat].nom, vus, tot); dire(b); }
}

/* ---------------------------------------------------------------- le minage (village.json → minage) */
static struct { int charge, xp; char pioche[32], objets[400]; } MINE;
static void minageCharger(void) {
    if (MINE.charge) return;
    MINE.charge = 1; MINE.xp = 6; snprintf(MINE.pioche, sizeof MINE.pioche, "pioche");
    snprintf(MINE.objets, sizeof MINE.objets, "charbon:30, minerai-fer:25, minerai-cuivre:20, quartz-brut:12, minerai-argent:8, cristal-givre:5, minerai-or:4, eclat-solaire:3");
    cJSON *j = lireJSON("village.json"), *mi = cJSON_GetObjectItem(j, "minage"), *it;
    if (mi) {
        snprintf(MINE.pioche, sizeof MINE.pioche, "%s", jstr(mi, "pioche", "pioche")); MINE.xp = (int)jnum(mi, "xp", 6);
        size_t l = 0; MINE.objets[0] = 0;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(mi, "objets")) if (cJSON_IsString(it) && l + 40 < sizeof MINE.objets) l += (size_t)snprintf(MINE.objets + l, sizeof MINE.objets - l, "%s%s", l ? ", " : "", it->valuestring);
    }
    cJSON_Delete(j);
}
static void filonCle(const Habitant *h, char *k, size_t n) { snprintf(k, n, "mine:%s:%d:%d", C.id, h->id, jourDuJeu()); }
static int filonMine(const Habitant *h) { char k[96]; filonCle(h, k, sizeof k); return aDrap(k); }
static void filonMiner(Habitant *h) {
    minageCharger(); char b[220];
    if (filonMine(h)) { dire("Le filon est épuisé pour aujourd'hui. Il brillera de nouveau demain !"); return; }
    if (sacCompte(MINE.pioche) < 1) { snprintf(b, sizeof b, "Un filon brille dans la roche... Avec %s, on pourrait en tirer des minerais.", objetDe(MINE.pioche) ? objetNom(MINE.pioche) : "une pioche"); dire(b); return; }
    /* le tirage : « objet:poids, … » ; plus on est habile, plus les minerais rares sortent souvent */
    char l[400]; snprintf(l, sizeof l, "%s", h->donne[0] ? h->donne : MINE.objets);
    char ids[16][32]; int pds[16], n = 0, tot = 0, nv = compNiveau("minage");
    for (char *t = strtok(l, ","); t && n < 16; t = strtok(NULL, ",")) { while (*t == ' ') t++; char id[40]; int p = lireDon(t, id, sizeof id); if (!objetDe(id)) continue;
        if (n >= 3) p += nv - 1;
        snprintf(ids[n], 32, "%s", id); pds[n] = p < 1 ? 1 : p; tot += pds[n]; n++; }
    if (!n) { dire("Ce filon ne donne rien."); return; }
    int r = irand(0, tot - 1), c = 0; while (c < n - 1 && r >= pds[c]) { r -= pds[c]; c++; }
    int q = 1 + (nv >= 5 && irand(0, 2) == 0) + (nv >= 8 && irand(0, 3) == 0) + (irand(0, 1) ? (int)outilVal("pioche", "bonus", 0) : 0);
    { char pre[64]; snprintf(pre, sizeof pre, "mine:%s:%d:", C.id, h->id);        /* le minage d'hier s'oublie */
      for (int i = P.ndrap - 1; i >= 0; i--) if (!strncmp(P.drap[i], pre, strlen(pre))) oterDrap(P.drap[i]); }
    { char k[96]; filonCle(h, k, sizeof k); poserDrap(k); }
    sacAjouter(ids[c], q); compGagner("minage", MINE.xp); compter("miner", 1);
    if (q > 1) snprintf(b, sizeof b, "Tchac, tchac ! Tu mines %d x %s !", q, objetNom(ids[c])); else snprintf(b, sizeof b, "Tchac, tchac ! Tu mines : %s !", objetNom(ids[c]));
    dire(b); V.mineT = 0.8f; V.mineQui = (int)(h - C.pnj);
}

static int fauneMaj(float dt); static int fauneInteragir(void); static void fauneDessiner3D(void); static void fauneDessiner2D(void); static void fauneSauver(cJSON *j); static void fauneChargerPartie(cJSON *j);   /* faune.h */
static void museeCarte(void); static int museeInteragir(void); static void museeDessiner3D(void); static int museeParler(Habitant *h);   /* musee.h */
#include "outils.h"        /* les outils à améliorer, les plans, le carnet de cuisine */

/* ---------------------------------------------------------------- les boutiques : des objets en plus selon les badges */
static void boutiqueEnPlus(Habitant *h) {
    if (!strcmp(h->role, "fermiere")) return;          /* Léonie ne vend que ce qui sert à la ferme */
    cJSON *j = lireJSON("boutiques.json"), *pb; int nb = nbBadges();
    cJSON_ArrayForEach(pb, cJSON_GetObjectItem(j, "parBadges")) if (nb >= (int)jnum(pb, "badges", 99)) {
        char l[400]; snprintf(l, sizeof l, "%s", jstr(pb, "objets", ""));
        for (char *t = strtok(l, ","); t; t = strtok(NULL, ",")) { while (*t == ' ') t++; char id[40]; lireDon(t, id, sizeof id);
            if (!objetDe(id) || h->nvend >= VEND_MAX) continue;
            int deja = 0; for (int k = 0; k < h->nvend; k++) if (!strcmp(h->vend[k], id)) deja = 1;
            if (!deja) snprintf(h->vend[h->nvend++], 32, "%s", id); }
    }
    cJSON_Delete(j);
    tenuesBoutique(h);                                 /* « Tenues de Noël »… pendant la saison (tenues.h) */
    if (duelNbBoosters() && h->nvend < VEND_MAX) { int deja = 0; for (int k = 0; k < h->nvend; k++) if (!strcmp(h->vend[k], "booster-duel")) deja = 1;   /* duel.h */
        if (!deja) snprintf(h->vend[h->nvend++], 32, "booster-duel"); }
}

/* ---------------------------------------------------------------- une question à choix (la pension) */
static void vieQuestion(const char *q, const char **lignes, int n, void (*fait)(int)) {
    V.choix = 1; V.choixSel = 0; V.nchoix = n > 4 ? 4 : n; V.choixFait = fait;
    snprintf(V.choixQ, sizeof V.choixQ, "%s", q);
    for (int i = 0; i < V.nchoix; i++) snprintf(V.choixL[i], 48, "%s", lignes[i]);
}

/* ---------------------------------------------------------------- la pension et les œufs */
#define PENSION_PAS 300
#define OEUF_PAS 600
#define OEUF_BRILLANT 64
#define OEUF_AMI 120
static int especeDeBase(int e) {       /* la forme de base d'une famille : on remonte les évolutions */
    for (int tour = 0; tour < 4 && e >= 0; tour++) {
        int parent = -1;
        for (int i = 0; i < NESP; i++) if (ESP[i].evoVers[0] && !strcmp(ESP[i].evoVers, ESP[e].id)) { parent = i; break; }
        if (parent < 0) break;
        e = parent;
    }
    return e;
}
static int ecranLibre(void) { return ETAT == E_MONDE && !M.nlignes && !MN.page && !V.choix && !V.calin && !H.noeud && !SC.on; }
static void albumOuvrir(void); static void couleursCatalogue(void);   /* album.h, couleurs.h */
static void couleurOeuf(int k, const Mon *a, const Mon *b); static int couleurEclosion(Mon *m, int k); static void couleurEclosionDire(const Mon *m, int bapt);   /* couleurs.h */
/* un pas de plus (à chaque nouvelle case, monde.h) : la pension trouve un œuf, un œuf éclot */
static void vieCase(void) {
    missionEvent(MI_MARCHER, "", 1);           /* les missions « marcher » (succes.h) */
    villageCase(M.caseX, M.caseZ);              /* le jardin : on arrose en marchant dessus (village.h) */
    if (P.npension == 2 && !P.oeufPret && ++P.pensionPas >= PENSION_PAS) { P.pensionPas = 0; P.oeufPret = 1; infoBreve("La pension a quelque chose pour toi !"); }
    for (int i = 0; i < P.noeufs; i++) {
        if (--P.oeufs[i].pas > 0) continue;
        if (!ecranLibre()) { P.oeufs[i].pas = 1; continue; }      /* on attend que l'écran soit libre */
        int e = espIdx(P.oeufs[i].esp), br = P.oeufs[i].brillant; Mon m = nouveauMon(e < 0 ? 0 : e, 1); int bapt = couleurEclosion(&m, i);
        memmove(&P.oeufs[i], &P.oeufs[i + 1], sizeof P.oeufs[0] * (size_t)(P.noeufs - i - 1)); P.noeufs--;
        if (e < 0) return;
        m.brillant = br; m.ami = OEUF_AMI;
        char b[200]; M.nlignes = 0; M.ligne = 0;
        dire("Oh ? Un de tes œufs bouge...");
        snprintf(b, sizeof b, "Crac ! Il en sort un petit %s%s !", ESP[e].nom, br ? ", et il brille de mille feux" : ""); dire(b);
        int ou = accueillir(&m); if (ou) P.attrapes[e] = P.vus[e] = 1;
        if (ou == 2) dire("Ton équipe est complète : il t'attend dans la réserve.");
        couleurEclosionDire(&m, bapt);
        sauvegarder();
        return;
    }
}
static void pensionMenu(void);
static void pensionConfier(int i) {
    if (i < 0 || i >= P.n || P.npension >= 2) return;
    M.nlignes = 0; M.ligne = 0;
    if (P.n <= 1) { direTexte(V.hab ? V.hab->nom : "", "Il faut garder au moins un Animone avec toi !"); return; }
    P.pension[P.npension++] = P.equipe[i];
    memmove(&P.equipe[i], &P.equipe[i + 1], sizeof(Mon) * (size_t)(P.n - i - 1)); P.n--;
    char b[300]; snprintf(b, sizeof b, "Je m'occupe bien de %s !|%s", P.pension[P.npension - 1].surnom,
        P.npension == 2 ? "Tes deux Animones vont pouvoir jouer ensemble. Reviens me voir de temps en temps !" : "Avec un deuxième Animone, il aurait un copain de jeu...");
    direTexte(V.hab ? V.hab->nom : "", b); sauvegarder();
}
static void pensionReprendre(void) {
    char b[240]; size_t l = (size_t)snprintf(b, sizeof b, "Et voilà, tes Animones sont de retour :");
    for (int k = 0; k < P.npension; k++) { l += (size_t)snprintf(b + l, sizeof b - l, "%s %s", k ? "," : "", P.pension[k].surnom); accueillir(&P.pension[k]); }
    snprintf(b + l, sizeof b - l, " !");
    P.npension = 0; P.pensionPas = 0; M.nlignes = 0; M.ligne = 0; direTexte(V.hab ? V.hab->nom : "", b); sauvegarder();
}
static int pensionQuoi[3];
static void pensionChoix(int c) {
    int a = c >= 0 && c < 3 ? pensionQuoi[c] : 2;
    if (a == 0) pageOuvrir(PG_CONFIER);
    else if (a == 1) pensionReprendre();
}
static void pensionMenu(void) {
    char b[400]; size_t l = 0;
    if (!P.npension) l += (size_t)snprintf(b + l, sizeof b - l, "Bienvenue à la pension ! Confie-moi deux Animones : ils joueront ensemble, et parfois ils trouvent un œuf...");
    else { l += (size_t)snprintf(b + l, sizeof b - l, "En ce moment, je garde %s%s%s.", P.pension[0].surnom, P.npension == 2 ? " et " : "", P.npension == 2 ? P.pension[1].surnom : "");
        if (P.npension == 2) l += (size_t)snprintf(b + l, sizeof b - l, " Ils s'amusent bien !"); }
    if (P.noeufs) { int m = P.oeufs[0].pas; for (int i = 1; i < P.noeufs; i++) if (P.oeufs[i].pas < m) m = P.oeufs[i].pas;
        snprintf(b + l, sizeof b - l, " Tu portes %d œuf%s : le prochain éclora %s.", P.noeufs, P.noeufs > 1 ? "s" : "", m > 400 ? "dans longtemps" : m > 150 ? "dans quelques centaines de pas" : "très bientôt !"); }
    const char *ch[3]; int n = 0;
    if (P.npension < 2 && P.n > 1) { pensionQuoi[n] = 0; ch[n++] = "Confier un Animone"; }
    if (P.npension > 0) { pensionQuoi[n] = 1; ch[n++] = "Reprendre mes Animones"; }
    pensionQuoi[n] = 2; ch[n++] = "Au revoir";
    vieQuestion(b, ch, n, pensionChoix);
}
static void pensionParler(void) {
    if (P.oeufPret && P.npension) {
        const char *nom = V.hab ? V.hab->nom : "";
        if (P.noeufs >= 3) { direTexte(nom, "Tes Animones ont trouvé un œuf !|Mais tu en portes déjà trois : fais d'abord éclore ceux-là, je te le garde."); M.apresLignes = pensionMenu; return; }
        int e = especeDeBase(P.pension[rand() % P.npension].esp);
        int k = P.noeufs++; memset(&P.oeufs[k], 0, sizeof P.oeufs[k]); snprintf(P.oeufs[k].esp, sizeof P.oeufs[k].esp, "%s", ESP[e].id);
        P.oeufs[k].pas = OEUF_PAS; P.oeufs[k].brillant = irand(1, OEUF_BRILLANT) == 1; P.oeufPret = 0;
        couleurOeuf(k, &P.pension[0], P.npension > 1 ? &P.pension[1] : NULL); sauvegarder();
        direTexte(nom, "Oh, te voilà ! Tes Animones ont trouvé ça en jouant :|Un œuf tout chaud ! Garde-le bien avec toi : il éclora quand tu auras assez marché.");
        M.apresLignes = pensionMenu; return;
    }
    pensionMenu();
}

/* ---------------------------------------------------------------- la fermière du ranch */
static void ranchOuvrir(void) { if (RVAL == 1) compter("ouvrir-ranch", 1); V.col = 0; pageOuvrir(PG_RANCH); }
static void fermiereParler(void) {
    int monte = ranchMaj(); const char *nom = V.hab ? V.hab->nom : "";
    char prod[300], b[700]; int np = productionRamasser(prod, sizeof prod);
    if (np) { missionEvent(MI_RECOLTER, "", np); compter("ranch-produit", np); }
    M.nlignes = 0; M.ligne = 0;
    if (P.nranchObj > 0) {               /* d'abord, les trouvailles */
        Lot l[10]; int n = 0; for (int i = 0; i < P.nranchObj; i++) { n = lotAjout(l, n, 10, P.ranchObj[i], 1); sacAjouter(P.ranchObj[i], 1); }
        char t[300]; lotTexte(l, n, t, sizeof t); snprintf(b, sizeof b, "Regarde ce que tes Animones ont trouvé en jouant : %s !", t); direTexte(nom, b);
        P.nranchObj = 0;
    }
    if (np) { snprintf(b, sizeof b, "Tes Animones ont bien travaillé ! Voilà ce qu'ils ont produit : %s.", prod); direTexte(nom, b); }
    if (monte) direTexte(nom, "Tes Animones ont bien grandi depuis ta dernière visite !");
    if (!M.nlignes) for (int k = 0; k < (V.hab ? V.hab->ntexte : 0); k++) direTexte(nom, V.hab->texte[k]);
    sauvegarder();
    if (M.nlignes) M.apresLignes = ranchOuvrir; else ranchOuvrir();
}
/* parler à un habitant qui a un rôle (histoire.h) ; 0 : rien de spécial */
static void fermeMarchande(Habitant *h);
static int vieParler(Habitant *h) {
    V.hab = h;
    if (!strcmp(h->role, "ranch")) { fermiereParler(); return 1; }
    if (!strcmp(h->role, "pension")) { pensionParler(); return 1; }
    if (!strcmp(h->role, "conservateur")) return museeParler(h);           /* le conservateur du musée (musee.h) */
    if (!strcmp(h->role, "fermiere")) { fermeMarchande(h); return 1; }      /* Léonie, à la ferme (ferme.h) */
    if (!strcmp(h->role, "tour")) { tourVeilleur(h); return 1; }      /* la veilleuse de la Tour des défis (tour.h) */
    return 0;
}
/* saluer un Animone du ranch : il est content de te voir (un peu d'amitié, une fois par jour) */
static int vieRanchSaluer(Promeneur *p) {
    int i = p->res - 1; if (i < 0 || i >= P.nres) return 0;
    Mon *m = &P.reserve[i]; int j = jourDuJeu(); char b[200];
    if (m->calinJour != j) { m->calinJour = j; m->calinFait = 0; }
    M.nlignes = 0; M.ligne = 0;
    if (!(m->calinFait & CA_CARESSE)) { m->calinFait |= CA_CARESSE; amiGain(m, 2); snprintf(b, sizeof b, "%s accourt vers toi, tout content ! (Niveau %d : il grandit tranquillement au ranch.)", m->surnom, m->niv); }
    else snprintf(b, sizeof b, "%s gambade dans l'herbe. (Niveau %d.)", m->surnom, m->niv);
    dire(b); p->pause = 3; p->angle = atan2f(M.x - p->x, M.z - p->z);
    return 1;
}

/* ---------------------------------------------------------------- les ateliers : cuisinière, établi */
static void atelierLister(int lieu) {      /* « Essayer un mélange », les améliorations d'outils, ce qu'on sait faire, puis ce qui reste à découvrir */
    recettesCharger(); V.lieu = lieu; V.nliste = 0; MX.on = 0;
    if (!lieu && !V.carnet && !cJSON_IsFalse(cJSON_GetObjectItem(craftJ("cuisine"), "decouverte"))) V.liste[V.nliste++] = MEL;
    for (int i = 0; i < NREC && !V.carnet; i++) if (REC[i].outil && lieu == 1 && recetteConnue(&REC[i])) V.liste[V.nliste++] = i;
    for (int connue = 1; connue >= 0; connue--) for (int nv = 1; nv <= 20; nv++) for (int i = 0; i < NREC; i++)
        if (!REC[i].outil && REC[i].lieu == lieu && recetteConnue(&REC[i]) == connue && (REC[i].niveau == nv || (nv == 20 && REC[i].niveau > 20))) V.liste[V.nliste++] = i;
}
static void carnetRecettesOuvrir(int lieu) { compter("ouvrir-recettes", 1); pageOuvrir(PG_ATELIER); V.carnet = 1; atelierLister(lieu); }
static void atelierOuvrir(int lieu) {
    if (lieu < 2) compter(lieu ? "ouvrir-etabli" : "ouvrir-cuisine", 1);
    V.carnet = 0; atelierLister(lieu);
    if (!V.nliste) { dire(lieu == 2 ? "Une machine à coudre." : lieu ? "Un bel établi." : "Une jolie cuisinière."); return; }
    pageOuvrir(PG_ATELIER);
}
static void vieAtelier(Habitant *h) { atelierOuvrir(!strcmp(h->role, "etabli") ? 1 : !strcmp(h->role, "couture") ? 2 : 0); }
static void cuisiner(int k) {
    Recette *r = &REC[k];
    if (!recetteConnue(r)) { snprintf(MN.msg, sizeof MN.msg, r->lieu ? "Il te faut d'abord le plan. Les commandes des habitants en donnent !" : "Tu ne connais pas encore ce plat : essaie des mélanges !"); MN.msgT = 2.5f; return; }
    if (!recetteDebloquee(r)) { snprintf(MN.msg, sizeof MN.msg, "Il faut le niveau %d de %s.", r->niveau, LIEU_NOM[r->lieu]); MN.msgT = 2; return; }
    if (!recettePossible(r)) { snprintf(MN.msg, sizeof MN.msg, "Il manque des ingrédients."); MN.msgT = 2; return; }
    int ti = r->tenue[0] ? apTenueTrouver(r->tenue) : -1;      /* une tenue : elle va dans la garde-robe (apparence.h) */
    if (ti >= 0 && apLibre(ti)) { snprintf(MN.msg, sizeof MN.msg, "Tu as déjà cette tenue : mets-la dans Menu → Plus → Mon apparence."); MN.msgT = 3; return; }
    for (int i = 0; i < r->ning; i++) sacAjouter(r->ing[i], -r->q[i]);
    if (ti >= 0) {
        apTenueDonner(r->tenue); compGagner(LIEU_COMP[r->lieu], r->xp); compter("coudre", 1); missionEvent(MI_FABRIQUER, APP[ti].id, 1);
        snprintf(MN.msg, sizeof MN.msg, "Et voilà ! Tu as cousu : %s. Mets-la dans Menu → Plus → Mon apparence.", APP[ti].nom); MN.msgT = 3; return;
    }
    if (r->outil) {                                            /* une amélioration : l'outil passe au niveau suivant (outils.h) */
        P.outil[r->outil - 1]++; compGagner("artisanat", r->xp); compter("outils", 1); sfx_succes(); atelierLister(1);
        snprintf(MN.msg, sizeof MN.msg, "Et voilà ! Ton outil devient : %s.", recetteNom(r)); MN.msgT = 3; return;
    }
    sacAjouter(r->donne, r->nd); compGagner(LIEU_COMP[r->lieu], r->xp);
    if (r->lieu == 2) compter("coudre", 1);
    missionEvent(r->lieu ? MI_FABRIQUER : MI_CUISINER, r->donne, 1);
    snprintf(MN.msg, sizeof MN.msg, r->lieu ? "Et voilà ! Tu as fabriqué %d x %s." : "Miam ! Tu as préparé %d x %s.", r->nd, nomObjet(r->donne)); MN.msgT = 2.5f;
}
/* manger un plat (depuis le sac) */
static void platManger(const char *id) {
    cJSON *o = objetDe(id); if (!o) return;
    static const char *EFF[EP_N] = {"soin", "xp", "argent", "chance", "vitesse", "force", "garde"};
    const char *e = jstr(o, "effet", "soin"); int ef = EP_SOIN; for (int k = 0; k < EP_N; k++) if (!strcmp(e, EFF[k])) ef = k;
    sacAjouter(id, -1);
    if (ef == EP_SOIN) { soignerEquipe(); for (int i = 0; i < P.n; i++) amiGain(&P.equipe[i], 1);
        snprintf(MN.msg, sizeof MN.msg, "Toute l'équipe se régale de %s : tout le monde est en pleine forme !", objetNom(id)); }
    else {
        int mn = (int)jnum(o, "minutes", 15);
        P.platEffet = ef; P.platMult = (float)jnum(o, "bonus", 1.5); P.platFin = (double)time(NULL) + mn * 60.0;
        static const char *QUOI[EP_N] = {"", "plus d'expérience", "plus de pièces", "plus de chance de croiser un brillant", "tu marches plus vite", "tes Animones frappent plus fort", "tes Animones encaissent mieux"};
        snprintf(MN.msg, sizeof MN.msg, "Tu manges %s : pendant %d minutes, %s !", objetNom(id), mn, QUOI[ef]);
    }
    MN.msgT = 3;
}

/* ---------------------------------------------------------------- les câlins (A devant l'Animone qui suit) */
static int calinFriandise(const char **id) {
    static const char *F[] = {"biscuit-calin", "bonbon-calin", "baie-douce"};
    for (int i = 0; i < 3; i++) if (sacCompte(F[i]) > 0) { *id = F[i]; return 1; }
    *id = NULL; return 0;
}
static void calinParticules(int sorte, int n) {
    V3 c = v3(M.suiv.x, hauteurSol(M.suiv.x, M.suiv.z) + .6f, M.suiv.z);
    for (int k = 0, i = 0; i < 40 && k < n; i++) if (V.part[i].t <= 0) {
        V.part[i].p = vadd(c, v3(hasard() * .6f - .3f, hasard() * .3f, hasard() * .6f - .3f));
        V.part[i].v = sorte == 2 ? v3(hasard() * 1.6f - .8f, .4f, hasard() * 1.6f - .8f) : v3(hasard() * .4f - .2f, .8f + hasard() * .6f, hasard() * .4f - .2f);
        V.part[i].t = 1.4f; V.part[i].sorte = sorte; k++; }
}
static int carReplique(const Mon *m, char *out, size_t n);   /* vivant.h */
static void calinOuvrir(int qui) {
    if (qui < 0 || qui >= P.n) return;
    V.calin = 1; V.calinQui = qui; { const Espece *ce = &ESP[P.equipe[qui].esp]; sfx_cri(ce->id, ce->ntypes ? ce->types[0] : ""); } V.calinSel = 0; V.calinT = 0; V.joie = 0; V.brosse = 0; V.calinMsg[0] = 0;
    if (rand() % 2) carReplique(&P.equipe[qui], V.calinMsg, sizeof V.calinMsg);     /* son caractère parle (vivant.h) */
}
static void calinAction(int a) {
    Mon *m = &P.equipe[V.calinQui]; int j = jourDuJeu();
    if (m->calinJour != j) { m->calinJour = j; m->calinFait = 0; }
    if (a == CA_FRIANDISE) {
        const char *f; if (!calinFriandise(&f)) { snprintf(V.calinMsg, sizeof V.calinMsg, "Tu n'as pas de friandise (Baie Douce, Biscuit Câlin...)."); return; }
        sacAjouter(f, -1); snprintf(V.calinMsg, sizeof V.calinMsg, "%s croque %s : miam !", m->surnom, objetNom(f));
        if (m->pv > 0 && m->pv < m->pvmax) { m->pv += m->pvmax / 5; if (m->pv > m->pvmax) m->pv = m->pvmax; }
    } else snprintf(V.calinMsg, sizeof V.calinMsg, a == CA_CARESSE ? "%s ferme les yeux et ronronne..." : "%s adore être tout beau, tout doux !", m->surnom);
    if (!(m->calinFait & a)) { m->calinFait |= a; amiGain(m, (a == CA_FRIANDISE ? 3 : 2) * (carAime(m->car, a == CA_FRIANDISE ? AI_FRIANDISE : AI_CALIN) ? 2 : 1));   /* son caractère (vivant_donnees.h) */ missionEvent(MI_CALIN, "", 1); calinParticules(0, 8); }
    else { size_t l = strlen(V.calinMsg); snprintf(V.calinMsg + l, sizeof V.calinMsg - l, " (déjà fait aujourd'hui : il est content quand même)"); calinParticules(1, 4); }
    if (a == CA_BROSSE) { V.brosse = .9f; calinParticules(2, 10); }
    V.joie = 1.2f;
}
/* le panneau du câlin (la même géométrie pour toucher et dessiner) */
static void calinBouton(int i, float *x, float *y, float *w, float *h) { *w = 330 * ECH; *h = 62 * ECH; *x = ECR_L - *w - 70 * ECH; *y = ECR_H - 330 * ECH + i * 72 * ECH; if (i == 3) *h = 50 * ECH; }     /* i = 3 : « Fini », au doigt */
/* au doigt : « < » et « > », un autre Animone de l'équipe */
static void calinFleche(int i, float *x, float *y, float *w, float *h) { *w = 90 * ECH; *h = 62 * ECH; *x = ECR_L / 2 - 200 * ECH + (i ? 130 : -220) * ECH; *y = 24 * ECH; }
static int calinMajE(float dt) {
    if (V.calinQui >= P.n) { V.calin = 0; return 0; }
    V.calinT += dt; if (V.joie > 0) V.joie -= dt; if (V.brosse > 0) V.brosse -= dt;
    for (int i = 0; i < 40; i++) if (V.part[i].t > 0) { V.part[i].t -= dt; V.part[i].p = vadd(V.part[i].p, vmul(V.part[i].v, dt)); if (V.part[i].sorte == 2) V.part[i].v.y -= 3 * dt; }
    /* l'Animone regarde le joueur, sautille de joie */
    { Mon *m = &P.equipe[V.calinQui]; float dx = M.x - M.suiv.x, dz = M.z - M.suiv.z; M.suivAngle = angleVers(M.suivAngle, atan2f(dx, dz), clampf(dt * 8, 0, 1));
      lecteurJouer(&M.suivLect, &espece(m->esp)->modele, V.joie > 0 ? "saut-de-joie" : "attente"); lecteurAvancer(&M.suivLect, dt); }
    if (IN.tap && TACTILE) { float x, y, w, h; calinBouton(3, &x, &y, &w, &h); if (touche(x, y, w, h)) IN.b = 1;
        for (int i = 0; i < 2; i++) { calinFleche(i, &x, &y, &w, &h); if (touche(x, y, w, h)) { if (i) IN.droite = 1; else IN.gauche = 1; } } }
    if (IN.b || IN.menu) { V.calin = 0; return 1; }
    if (IN.gauche && P.n > 1) { V.calinQui = (V.calinQui + P.n - 1) % P.n; V.calinMsg[0] = 0; }
    if (IN.droite && P.n > 1) { V.calinQui = (V.calinQui + 1) % P.n; V.calinMsg[0] = 0; }
    if (IN.haut) V.calinSel = (V.calinSel + 2) % 3;
    if (IN.bas) V.calinSel = (V.calinSel + 1) % 3;
    int pick = IN.a ? V.calinSel : -1;
    if (IN.tap) { float x, y, w, h; int dedans = 0;
        for (int i = 0; i < 3; i++) { calinBouton(i, &x, &y, &w, &h); if (touche(x, y, w, h)) { pick = i; V.calinSel = i; dedans = 1; } }
        calinBouton(0, &x, &y, &w, &h); if (!TACTILE && !dedans && IN.tx < x - 40 * ECH) { V.calin = 0; return 1; } }
    if (pick >= 0) calinAction(pick == 0 ? CA_CARESSE : pick == 1 ? CA_BROSSE : CA_FRIANDISE);
    return 1;
}
/* le câlin tient en entier à l'écran, même avec l'interface agrandie (au doigt) : l'échelle du sac en combat, 720 de haut */
static int calinMaj(float dt) {
    if (!V.calin) return 0;
    float e = ECH; ECH = saccEch(); int r = calinMajE(dt); ECH = e; return r;
}
static void coeur2D(float x, float y, float s, Coul c) {
    disque(x - s * .25f, y - s * .1f, s * .33f, c); disque(x + s * .25f, y - s * .1f, s * .33f, c);
    for (int r = 0; r < 8; r++) rect(x - s * (.55f - r * .068f), y + r * s * .07f, s * (1.1f - r * .136f), s * .08f, c);
}
static void calinDessinerE(void) {
    Mon *m = &P.equipe[V.calinQui]; char b[120]; float x, y;
    for (int i = 0; i < 40; i++) if (V.part[i].t > 0 && versEcran(V.part[i].p, &x, &y)) {    /* les cœurs, les étoiles, les poils */
        float a = clampf(V.part[i].t, 0, 1);
        if (V.part[i].sorte == 0) coeur2D(x, y, 28 * ECH, C4(0xff6f9f, a));
        else if (V.part[i].sorte == 1) disque(x, y, 7 * ECH, C4(0xffdc78, a));
        else disque(x, y, 3 * ECH, C4(0xffffff, a));
    }
    if (V.brosse > 0 && versEcran(v3(M.suiv.x, hauteurSol(M.suiv.x, M.suiv.z) + .9f, M.suiv.z), &x, &y)) {   /* la brosse qui va et vient */
        float bx = x - 60 * ECH + fmodf(V.calinT * 200 * ECH, 120 * ECH);
        rectR(bx - 30 * ECH, y - 10 * ECH, 60 * ECH, 22 * ECH, 9 * ECH, C4(0xc58b5a, 1));
        for (int k = 0; k < 6; k++) rect(bx - 26 * ECH + k * 10 * ECH, y + 10 * ECH, 4 * ECH, 14 * ECH, C4(0x7a5230, 1));
    }
    float w = 380 * ECH, px = ECR_L - w - 46 * ECH, py = 110 * ECH, ph = ECR_H - 160 * ECH;
    panneau(px, py, w, ph);
    snprintf(b, sizeof b, "Un moment avec %s", m->surnom); texteC(b, px + w / 2, py + 18 * ECH, 25 * ECH, C4(0x5a3a1c, 1));
    for (int k = 0; k < 5; k++) {               /* l'amitié : 5 cœurs (255 = tous pleins) */
        float f = clampf((m->ami - k * 51) / 51.f, 0, 1), hx = px + w / 2 + (k - 2) * 60 * ECH, hy = py + 84 * ECH;
        coeur2D(hx, hy, 40 * ECH, C4(0xe2d8c8, 1)); if (f > 0) coeur2D(hx, hy, 40 * ECH * (.6f + .4f * f), C4(0xff6f9f, f < 1 ? .35f + .65f * f : 1));
    }
    int fait = m->calinJour == jourDuJeu() ? m->calinFait : 0;
    static const char *NOMS[3] = {"Caresse", "Brossage", "Friandise"};
    for (int k = 0; k < 3; k++) {
        float yy = py + 140 * ECH + k * 34 * ECH; int ok = fait & (1 << k);
        disque(px + 40 * ECH, yy + 12 * ECH, 11 * ECH, ok ? C4(0x7fd6a8, 1) : C4(0xd9d3c5, 1));
        texte(NOMS[k], px + 62 * ECH, yy, 21 * ECH, C4(0x2f4030, 1)); texte(ok ? "fait aujourd'hui" : "à faire", px + w - 40 * ECH - largeurTexte(ok ? "fait aujourd'hui" : "à faire", 18 * ECH), yy + 2 * ECH, 18 * ECH, C4(0x6c7f5f, 1));
    }
    const char *f; char fr[48]; snprintf(fr, sizeof fr, "Friandise (%d)", calinFriandise(&f) ? sacCompte(f) : 0);
    const char *lab[3] = {"Caresser", "Brosser", fr}; unsigned cc[3] = {0xffc6dc, 0xd7c6ff, 0xffe27a};
    for (int i = 0; i < 3; i++) { float bx, by, bw, bh; calinBouton(i, &bx, &by, &bw, &bh);
        rectR(bx, by, bw, bh, 16 * ECH, C4(cc[i], 1)); if (i == V.calinSel) rectR(bx, by, 8 * ECH, bh, 4 * ECH, C4(0xe8642c, 1));
        texteC(lab[i], bx + bw / 2, by + 15 * ECH, 25 * ECH, C4(0x2f4030, 1)); }
    if (V.calinMsg[0]) { float tw = largeurTexte(V.calinMsg, 22 * ECH) + 50 * ECH; if (tw > ECR_L - 100 * ECH) tw = ECR_L - 100 * ECH;
        rectR(ECR_L / 2 - tw / 2 - 200 * ECH, ECR_H - 90 * ECH, tw, 48 * ECH, 22 * ECH, C4(0x2a2438, .88f));
        texteC(V.calinMsg, ECR_L / 2 - 200 * ECH, ECR_H - 80 * ECH, 22 * ECH, C4(0xffffff, 1)); }
    if (TACTILE) { float bx, by, bw, bh; calinBouton(3, &bx, &by, &bw, &bh);
        rectR(bx, by, bw, bh, 16 * ECH, C4(0xe6d8c0, 1)); texteC("Fini", bx + bw / 2, by + 10 * ECH, 24 * ECH, C4(0x2f4030, 1));
        if (P.n > 1) { for (int i = 0; i < 2; i++) { calinFleche(i, &bx, &by, &bw, &bh); rectR(bx, by, bw, bh, 18 * ECH, C4(0xf6e1b5, .95f)); texteC(i ? ">" : "<", bx + bw / 2, by + 12 * ECH, 32 * ECH, C4(0x5a3a1c, 1)); }
            texteC("Un autre Animone", ECR_L / 2 - 200 * ECH, 44 * ECH, 21 * ECH, C4(0xffffff, 1)); }
        return; }
    texteC(P.n > 1 ? "A : choisir    Gauche, droite : un autre Animone    B : fini" : "A : choisir    B : fini", ECR_L / 2 - 200 * ECH, 40 * ECH, 19 * ECH, C4(0xffffff, .9f));
}
static void calinDessiner(void) {
    if (!V.calin || V.calinQui >= P.n) return;
    float e = ECH; ECH = saccEch(); calinDessinerE(); ECH = e;
}
/* l'Animone qui suit (pendant un câlin : celui qu'on câline) */
static int vieSuiveur(void) { if (V.calin && V.calinQui < P.n) return V.calinQui; int t = premierDebout(); return t < 0 ? 0 : t; }

/* ---------------------------------------------------------------- A dans le monde : un point brillant, l'Animone qui suit, un Animone du ranch */
static int sauvageParler(void); static int promeneurParler(void);   /* sauvages.h */
static void recolteCarte(void); static int recolteMaj(float dt); static void recolteDessiner3D(void); static void recolteDessiner2D(void);   /* recolte.h */
static void evtPlacerCarte(void); static void evtMaj(float dt); static int evtInteragir(void); static void evtDessiner3D(void); static void evtDessiner2D(void);   /* evenements3d.h */
static void craftSauver(cJSON *j); static void craftCharger(cJSON *j); static void commandeLivrer(int i); static void commandesPageDessiner(float lx, float ly, float lw, float lh, float dx, float dw);   /* commandes.h */
static int vieInteragir(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle);
    for (int k = 0; k < NBRI; k++) if (!briPris(BRI[k].x, BRI[k].z)) {
        float dx = BRI[k].x + .5f - M.x, dz = BRI[k].z + .5f - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d < .7f || (d < 1.5f && (dx * fx + dz * fz) / d > .3f)) { M.nlignes = 0; M.ligne = 0; briRamasser(k); return 1; }
    }
    for (int i = 0; i < NPROM; i++) if (PROM[i].res) {
        float dx = PROM[i].x - M.x, dz = PROM[i].z - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d < 1.5f && (dx * fx + dz * fz) / (d + 1e-4f) > .3f && vieRanchSaluer(&PROM[i])) return 1;
    }
    if (evtInteragir()) return 1;                           /* un œuf, une citrouille : l'événement en ligne (evenements3d.h) */
    if (fauneInteragir() || museeInteragir()) return 1;     /* un coup de filet (faune.h), un bassin du musée (musee.h) */
    if (recolteInteragir()) return 1;                       /* un arbre, un rocher, des fleurs (recolte.h) */
    if (sauvageParler() || promeneurParler()) return 1;      /* un sauvage, un Animone en liberté (sauvages.h) */
    if (villageInteragir()) return 1;          /* une parcelle du jardin, le portillon d'un enclos (village.h) */
    if (P.n && !M.monture && !M.surf) {
        float dx = M.suiv.x - M.x, dz = M.suiv.z - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d < 1.6f && (dx * fx + dz * fz) / (d + 1e-4f) > .2f) { calinOuvrir(premierDebout() < 0 ? 0 : premierDebout()); return 1; }
    }
    return 0;
}

/* ---------------------------------------------------------------- chaque image */
static void maisonPlusCarte(void); static int maisonPlusLignes(void); static int maisonPlusMajPage(int retour); static int maisonPlusDessinerPage(void);   /* maison_plus.h */
static void maisonCarte(void); static int maisonMaj(float dt); static void maisonDessiner3D(void); static void maisonDessiner2D(void);   /* maison.h */
static void maisonSauver(cJSON *j); static void maisonCharger(cJSON *j);
static void compagnonCarte(void);   /* compagnon.h */
static void transportsArrivee(void); static void transportsSauver(cJSON *j); static void transportsCharger(cJSON *j);   /* transports.h */
static void vieCarte(void) { collectionsPlacer(); villageCarte(); maisonPlusCarte(); maisonCarte(); compagnonCarte(); transportsArrivee(); recolteCarte(); evtPlacerCarte(); museeCarte(); }      /* à l'arrivée sur une nouvelle carte (monde.h) */
static int vieMaj(float dt) {
    if (V.mineT > 0) V.mineT -= dt;
    villageMaj(dt);
    if (maisonMaj(dt)) return 1;     /* décorer la maison */
    if (calinMaj(dt)) return 1;
    evtMaj(dt);                      /* l'événement en ligne (evenements3d.h) */
    if (fauneMaj(dt)) return 1;      /* les insectes, le coup de filet, la prise qu'on montre */
    if (jardinGesteMaj(dt)) return 1;    /* la houe se lève (village.h) */
    if (recolteMaj(dt)) return 1;    /* couper, casser, cueillir */
    if (V.choix) {
        if (IN.haut) V.choixSel = (V.choixSel + V.nchoix - 1) % V.nchoix;
        if (IN.bas) V.choixSel = (V.choixSel + 1) % V.nchoix;
        float w = 460 * ECH, x = ECR_L - w - 60 * ECH, y = ECR_H - 170 * ECH - V.nchoix * 58 * ECH;
        if (IN.tap) for (int i = 0; i < V.nchoix; i++) if (touche(x, y + i * 58 * ECH, w, 52 * ECH)) { V.choixSel = i; IN.a = 1; }
        if (IN.b) { V.choixSel = V.nchoix - 1; IN.a = 1; }
        if (IN.a) { V.choix = 0; M.nlignes = 0; M.ligne = 0; if (V.choixFait) V.choixFait(V.choixSel); }
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- les pages du menu (menus.h les appelle) */
/* l'écran du ranch et de l'enclos : le titre de chaque colonne d'abord, puis les lignes, un peu moins hautes */
static void ranchZone(float *ly, float *lh) { float t = 36 * ECH; *ly += t; *lh -= t / LIGNES_VUES; }
static int ranchListe(int col, int *l) { int n = 0; for (int i = 0; i < P.nres; i++) if (col == 0 ? P.reserve[i].ranch == RVAL : !P.reserve[i].ranch) l[n++] = i; return n; }
static int succesLignes(void); static int succesNbObtenues(void); static void succesLigne(int i, char *nom, size_t nn, char *info, size_t ni);
static void succesAide(int i, char *b, size_t n); static void succesChoisirTitre(int i);   /* succes.h */
static int progLignes(void); static int progMajPage(int retour); static int progDessinerPage(void);
static int vivantLignes(void); static int vivantMajPage(int retour); static int vivantDessinerPage(void); static void expeditionsOuvrir(void);   /* vivant.h */
static int saisonAttend(void); static int ngPossible(void); static void ngProposer(void);   /* progression.h */
static int vieLignes(void) {
    static int l[MAX_RESERVE];
    switch (MN.page) {
    case PG_VIE: return 10;
    case PG_SUCCES: return succesLignes();
    case PG_RESERVE: return V.resMode ? P.n : P.nres;
    case PG_RANCH: return ranchListe(V.col, l);
    case PG_ATELIER: return MX.on ? MX.nl : V.nliste;
    case PG_COMMANDES: return P.ncmd;
    case PG_COMPET: competencesCharger(); return NCOMP;
    case PG_COLLEC: collectionsCharger(); return NCCAT;
    case PG_CONFIER: return P.n;
    }
    { int n = maisonPlusLignes(); if (n >= 0) return n; }   /* ma maison : travaux, ensembles, note, livre d'or (maison_plus.h) */
    { int n = progLignes(); if (n >= 0) return n; }
    { int n = vivantLignes(); if (n >= 0) return n; }   /* les expéditions (vivant.h) */     /* le carnet de saison, les titres (progression.h) */
    return villageLignes();
}
static void reserveOuvrir(int depuisEquipe) { pageOuvrir(PG_RESERVE); V.resMode = 0; V.resQui = depuisEquipe ? -2 : -1; }
static void collRecompense(int c) {
    if (collFinie(CCAT[c].id)) return;
    int tot, vus = collCatCompte(c, &tot); if (!tot || vus < tot) { snprintf(MN.msg, sizeof MN.msg, "Encore %d à trouver.", tot - vus); MN.msgT = 2; return; }
    if (P.ncollecFini < 8) snprintf(P.collecFini[P.ncollecFini++], 24, "%s", CCAT[c].id);
    size_t l = (size_t)snprintf(MN.msg, sizeof MN.msg, "Collection complète, bravo !");
    if (CCAT[c].argent > 0) { P.argent += CCAT[c].argent; l += (size_t)snprintf(MN.msg + l, sizeof MN.msg - l, " %d pièces", CCAT[c].argent); }
    if (CCAT[c].objet[0]) { sacAjouter(CCAT[c].objet, 1); snprintf(MN.msg + l, sizeof MN.msg - l, "%s %s !", CCAT[c].argent > 0 ? " et" : "", nomObjet(CCAT[c].objet)); }
    MN.msgT = 3;
}
static int vieMajPage(int retour) {
    static int l[MAX_RESERVE];
    switch (MN.page) {
    case PG_VIE:
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_VIE); return 1; }
        if (IN.a) { if (MN.sel == 0) reserveOuvrir(0); else if (MN.sel == 1) { compter("ouvrir-competences", 1); pageOuvrir(PG_COMPET); } else if (MN.sel == 2) { compter("ouvrir-collections", 1); pageOuvrir(PG_COLLEC); }
            else if (MN.sel == 3) albumOuvrir(); else if (MN.sel == 4) couleursCatalogue(); else if (MN.sel == 5) { compter("ouvrir-succes", 1); pageOuvrir(PG_SUCCES); }
            else if (MN.sel == 6) pageOuvrir(PG_SAISON); else if (MN.sel == 7) pageOuvrir(PG_TITRES); else if (MN.sel == 8) ngProposer(); else pageOuvrir(PG_AVENTURES); }
        return 1;
    case PG_RESERVE: {
        if (V.resMode) {
            if (retour) { MN.sel = V.resMode == 1 && V.resQui >= 0 ? V.resQui : 0; V.resMode = 0; if (V.resQui >= 0) V.resQui = -1; return 1; }
            if (!IN.a || MN.sel >= P.n) return 1;
            if (V.resMode == 1 && V.resQui >= 0 && V.resQui < P.nres) {          /* échanger */
                Mon t = P.equipe[MN.sel]; P.equipe[MN.sel] = P.reserve[V.resQui]; P.equipe[MN.sel].ranch = 0; P.equipe[MN.sel].prodAcc = 0; P.reserve[V.resQui] = t;
                snprintf(MN.msg, sizeof MN.msg, "%s rejoint l'équipe, %s va dans la réserve.", P.equipe[MN.sel].surnom, t.surnom);
            } else if (V.resMode == 2) {                                        /* déposer */
                if (P.n <= 1) { snprintf(MN.msg, sizeof MN.msg, "Il faut garder au moins un Animone avec toi !"); MN.msgT = 2; return 1; }
                if (P.nres >= MAX_RESERVE) { snprintf(MN.msg, sizeof MN.msg, "La réserve est pleine."); MN.msgT = 2; return 1; }
                snprintf(MN.msg, sizeof MN.msg, "%s va dans la réserve.", P.equipe[MN.sel].surnom);
                P.reserve[P.nres] = P.equipe[MN.sel]; P.reserve[P.nres].ranch = 0; P.nres++;
                memmove(&P.equipe[MN.sel], &P.equipe[MN.sel + 1], sizeof(Mon) * (size_t)(P.n - MN.sel - 1)); P.n--;
            }
            MN.msgT = 2.5f; V.resMode = 0; V.resQui = V.resQui == -2 ? -2 : -1; MN.sel = 0; MN.premier = 0; ranchReplacer(); return 1;
        }
        if (retour) { if (V.resQui == -2) { pageOuvrir(PG_EQUIPE); } else { pageOuvrir(PG_VIE); MN.sel = 0; } return 1; }
        if (IN.y && P.n > 1) { V.resMode = 2; MN.sel = 0; MN.premier = 0; return 1; }
        if (!IN.a || MN.sel >= P.nres) return 1;
        if (P.reserve[MN.sel].ranch == 3) { snprintf(MN.msg, sizeof MN.msg, "%s est en expédition !", P.reserve[MN.sel].surnom); MN.msgT = 2; return 1; }
        if (P.n < 6) {                                                          /* prendre dans l'équipe */
            Mon m = P.reserve[MN.sel]; m.ranch = 0; m.prodAcc = 0; P.equipe[P.n++] = m;
            memmove(&P.reserve[MN.sel], &P.reserve[MN.sel + 1], sizeof(Mon) * (size_t)(P.nres - MN.sel - 1)); P.nres--;
            snprintf(MN.msg, sizeof MN.msg, "%s rejoint ton équipe !", m.surnom); MN.msgT = 2.5f; ranchReplacer();
        } else { if (V.resQui != -2) V.resQui = MN.sel; else V.resQui = MN.sel; V.resMode = 1; MN.sel = 0; MN.premier = 0; }
        return 1; }
    case PG_RANCH: {
        int n = ranchListe(V.col, l);
        if (retour) { MN.page = PG_AUCUNE; ranchReplacer(); if (RVAL == 4) { RVAL = 1; fermeAidesPlacer(); } if (RVAL == 2) { RVAL = 1; enclosPlacer(); } sauvegarder(); return 1; }
        if (IN.gauche || IN.droite) { V.col ^= 1; MN.sel = 0; MN.premier = 0; return 1; }
        float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); ranchZone(&ly, &lh); float dx = lx + lw + dxEcart();
        if (IN.tap) for (int c = 0; c < 2; c++) { int lc[MAX_RESERVE]; int nc = ranchListe(c, lc); (void)lc;
            for (int k = 0; k < LIGNES_VUES; k++) if (touche(c ? dx : lx, ly + k * (lh + 6 * ECH), lw * (c ? .92f : 1), lh)) {
                int q = (c == V.col ? MN.premier : 0) + k; if (q >= nc) break;
                if (c == V.col && q == MN.sel) IN.a = 1; else { if (c != V.col) MN.premier = 0; V.col = c; MN.sel = q; } IN.tap = 0; } }
        n = ranchListe(V.col, l);
        if (!IN.a || MN.sel >= n) return 1;
        Mon *m = &P.reserve[l[MN.sel]];
        if (!m->ranch && ranchNb() >= ranchCap()) { snprintf(MN.msg, sizeof MN.msg, RVAL == 4 ? "La cabane est pleine : %d aidants au maximum." : RVAL == 2 ? "L'enclos est plein : %d Animones au maximum." : "Le ranch est plein : %d Animones au maximum.", ranchCap()); MN.msgT = 2; return 1; }
        m->ranch = m->ranch ? 0 : RVAL; if (P.ranchT <= 0) P.ranchT = (double)time(NULL);
        if (m->ranch) compter(RVAL == 4 ? "aidant-placer" : RVAL == 1 ? "ranch-placer" : "enclos-placer", 1);
        snprintf(MN.msg, sizeof MN.msg, m->ranch ? (RVAL == 4 ? "%s va aider à la ferme !" : RVAL == 2 ? "%s part dans ton enclos !" : "%s part vivre au ranch !") : "%s revient dans la réserve.", m->surnom); MN.msgT = 2;
        if (MN.sel >= ranchListe(V.col, l) && MN.sel > 0) MN.sel--;
        return 1; }
    case PG_ATELIER:
        if (MX.on) {                                             /* la marmite : on choisit ses ingrédients */
            if (retour) { atelierLister(0); MN.sel = MN.premier = 0; return 1; }
            if (IN.y) { melCuisiner(); if (MN.sel >= MX.nl) MN.sel = MX.nl ? MX.nl - 1 : 0; return 1; }
            if (IN.a && MN.sel < MX.nl) melChoisir(MX.l[MN.sel]);
            return 1; }
        if (V.carnet) {
            if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_RECETTES); return 1; }
            if (IN.gauche || IN.droite) { atelierLister((V.lieu + (IN.droite ? 1 : 2)) % 3); MN.sel = MN.premier = 0; }
            if (IN.a) { snprintf(MN.msg, sizeof MN.msg, V.lieu == 2 ? "Ça se coud à la machine à coudre." : V.lieu ? "Ça se fabrique devant un établi." : "Ça se prépare devant une cuisinière."); MN.msgT = 2; }
            return 1; }
        if (retour) { MN.page = PG_AUCUNE; return 1; }
        if (IN.a && MN.sel < V.nliste) {
            if (V.liste[MN.sel] == MEL) { melListe(); if (!MX.nl) { snprintf(MN.msg, sizeof MN.msg, "Ton sac n'a rien à cuisiner. Cueille, récolte, pêche !"); MN.msgT = 2.5f; } else { MX.on = 1; MX.n = 0; MN.sel = MN.premier = 0; } }
            else cuisiner(V.liste[MN.sel]); }
        return 1;
    case PG_COMMANDES:
        if (retour) { MN.page = PG_AUCUNE; return 1; }
        if (IN.a && MN.sel < P.ncmd) commandeLivrer(MN.sel);
        return 1;
    case PG_COMPET:
        if (retour) { pageOuvrir(PG_VIE); MN.sel = 1; }
        return 1;
    case PG_SUCCES:
        if (retour) { pageOuvrir(PG_VIE); MN.sel = 5; return 1; }
        if (IN.a) succesChoisirTitre(MN.sel);
        return 1;
    case PG_COLLEC:
        if (retour) { pageOuvrir(PG_VIE); MN.sel = 2; return 1; }
        if (IN.a && MN.sel < NCCAT) collRecompense(MN.sel);
        return 1;
    case PG_CONFIER:
        if (retour) { MN.page = PG_AUCUNE; return 1; }
        if (IN.a && MN.sel < P.n) { int i = MN.sel; MN.page = PG_AUCUNE; pensionConfier(i); }
        return 1;
    }
    { int r = maisonPlusMajPage(retour); if (r >= 0) return r; }
    { int r = progMajPage(retour); if (r >= 0) return r; }
    { int r = vivantMajPage(retour); if (r >= 0) return r; }
    return villageMajPage(retour);
}
/* une ligne avec la petite image d'un Animone */
static void ligneMon(float x, float y, float w, float h, int sel, const Mon *m, const char *droite) {
    ligneFond(x, y, w, h, sel);                       /* une carte de liste d'Animone 2D (menus2d.h) */
    image2D(icone(m->esp), x + 18 * ECH, y + 4 * ECH, h - 8 * ECH, h - 8 * ECH, 1);
    texte(m->surnom, x + h + 26 * ECH, y + h / 2 - 15 * ECH, 24 * ECH, C4(0x2f4030, 1));
    if (droite && droite[0]) texte(droite, x + w - largeurTexte(droite, 19 * ECH) - 20 * ECH, y + h / 2 - 12 * ECH, 19 * ECH, C4(0x6c7f5f, 1));
}
static const char *compIco(const char *id) {      /* l'icône d'une compétence */
    static const char *K[][2] = {{"artisanat", "ui:etabli"}, {"cuisine", "ui:cuisine"}, {"jardinage", "ui:jardin"}, {"elevage", "ui:coeur"}, {"peche", "ui:outil-canne-2"},
        {"exploration", "ui:aventures"}, {"minage", "ui:outil-pioche-3"}, {"couture", "ui:couture"}};
    for (size_t i = 0; i < sizeof K / sizeof K[0]; i++) if (!strcmp(K[i][0], id)) return K[i][1];
    return "ui:competences";
}
static void marmiteDessiner(void); static void collecDessiner(int cat);      /* menus2d.h */
static int vieDessinerPage(void) {
    static int l[MAX_RESERVE];
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); char b[220];
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx;
    switch (MN.page) {
    case PG_VIE: {
        cadre("Vie au village");
        snprintf(b, sizeof b, "Réserve (%d)", P.nres); ligneListe(0, MN.sel == 0, b, P.npension ? "2 à la pension" : "");
        ligneListe(1, MN.sel == 1, "Compétences", ""); ligneListe(2, MN.sel == 2, "Collections", "");
        ligneListe(3, MN.sel == 3, "Album photo", "");
        ligneListe(4, MN.sel == 4, "Couleurs des joueurs", EN_LIGNE ? "" : "en ligne");
        snprintf(b, sizeof b, "%d / %d", succesNbObtenues(), succesLignes()); ligneListe(5, MN.sel == 5, "Médailles", b);
        { int a = saisonAttend(); snprintf(b, sizeof b, a ? "%d à prendre !" : "", a); ligneListe(6, MN.sel == 6, "Carnet de saison", b); }
        ligneListe(7, MN.sel == 7, "Titres", P.titre); ligneListe(8, MN.sel == 8, "Nouvelle partie+", ngPossible() ? "possible !" : "");
        ligneListe(9, MN.sel == 9, "Aventures", P.expActive && (double)time(NULL) >= P.expFin ? "Expédition de retour !" : "");
        static const char *AIDE[10] = {"Les Animones attrapés quand l'équipe est pleine. Au ranch de Bourg-Trèfle, ils peuvent vivre en liberté.",
            "Cuisine, artisanat, élevage, pêche, exploration, minage : chaque action donne de l'expérience, et les niveaux ouvrent de nouvelles recettes.",
            "Les trouvailles des points brillants, sur les routes et dans les forêts. Une collection complète donne une récompense.",
            "Tes photos du monde (24 au plus). Dans l'album : prendre une photo, la regarder en grand, la jeter.",
            "Les lignées de couleur nées à la pension, baptisées par tous les joueurs du NAS. Deux Animones colorés à la pension peuvent en créer une nouvelle !",
            "Les médailles : attraper, gagner, pêcher, cuisiner, finir des missions... Certaines donnent un titre, à choisir ici.",
            "Chaque mois, des points gagnés en jouant (missions, médailles, quêtes, combats) ouvrent des paliers de récompenses.",
            "Les titres gagnés (médailles, Ligue, carnet de saison) : les autres joueurs voient celui que tu portes au-dessus de ton nom.",
            "Une fois la Ligue gagnée : recommencer l'histoire avec ses Animones (dans la réserve), son sac et ses médailles, contre des Animones plus forts.",
            "Le monde vivant, avec tous les joueurs : les nouvelles de la vallée, le Légendaire errant, les expéditions, le Grand Chantier, la place du marché, les codes trésor."};
        texteBloc(AIDE[MN.sel % 10], dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1));
        float yy = ly + 150 * ECH;
        if (P.platFin > (double)time(NULL) && P.platEffet > EP_SOIN) { static const char *N[EP_N] = {"", "Expérience", "Pièces", "Chance", "Vitesse", "Force", "Garde"};
            snprintf(b, sizeof b, "Plat : %s x%.1f, encore %d min", N[P.platEffet], P.platMult, (int)((P.platFin - (double)time(NULL)) / 60) + 1); texte(b, dx, yy, 21 * ECH, C4(0x8a5a2b, 1)); yy += 34 * ECH; }
        if (P.noeufs) { snprintf(b, sizeof b, "Œufs portés : %d", P.noeufs); texte(b, dx, yy, 21 * ECH, C4(0x8a5a2b, 1)); }
        aide("A : ouvrir    B : retour");
        return 1; }
    case PG_RESERVE: {
        if (V.resMode) {
            cadre(V.resMode == 1 ? "Échanger avec qui ?" : "Qui va dans la réserve ?");
            for (int k = 0; k < LIGNES_VUES && MN.premier + k < P.n; k++) { int i = MN.premier + k; snprintf(b, sizeof b, "Nv %d", P.equipe[i].niv);
                ligneMon(lx, ly + k * (lh + 6 * ECH), lw, lh, i == MN.sel, &P.equipe[i], b); }
            if (V.resMode == 1 && V.resQui >= 0 && V.resQui < P.nres) { snprintf(b, sizeof b, "Ton équipe est complète : choisis qui laisse sa place à %s.", P.reserve[V.resQui].surnom); texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1)); }
            else if (MN.sel < P.n) ficheDessiner(&P.equipe[MN.sel], dx, ly, dw);
            aide("A : choisir    B : retour");
            return 1;
        }
        cadre("Réserve");
        snprintf(b, sizeof b, "%d Animone%s", P.nres, P.nres > 1 ? "s" : ""); texte(b, lx, 102 * ECH, 20 * ECH, C4(0x8a5a2b, 1));
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < P.nres; k++) { int i = MN.premier + k; Mon *m = &P.reserve[i];
            snprintf(b, sizeof b, "%sNv %d", m->ranch == 1 ? "au ranch  -  " : m->ranch == 2 ? "dans l'enclos  -  " : m->ranch == 3 ? "en expédition  -  " : m->ranch == 4 ? "à la ferme  -  " : "", m->niv); ligneMon(lx, ly + k * (lh + 6 * ECH), lw, lh, i == MN.sel, m, b); }
        if (!P.nres) texteBloc("La réserve est vide. Quand l'équipe est pleine (6 Animones), ceux que tu attrapes arrivent ici.", lx, ly + 20 * ECH, lw, 21 * ECH, C4(0x6c7f5f, 1));
        else if (MN.sel < P.nres) ficheDessiner(&P.reserve[MN.sel], dx, ly, dw);
        aide(P.n > 1 ? (P.n < 6 ? "A : prendre dans l'équipe    Y : déposer un Animone de l'équipe    B : retour" : "A : échanger avec l'équipe    Y : déposer un Animone de l'équipe    B : retour")
                     : "A : prendre dans l'équipe    B : retour");
        return 1; }
    case PG_RANCH: {
        cadre(RVAL == 4 ? "La cabane des aidants" : RVAL == 2 ? "Mon enclos" : "Le ranch"); float haut = ly + 6 * ECH; ranchZone(&ly, &lh);
        for (int c = 0; c < 2; c++) {
            int n = ranchListe(c, l); float x = c ? dx : lx, w = c ? lw * .92f : lw; int prem = c == V.col ? MN.premier : 0;
            if (c == 0) snprintf(b, sizeof b, RVAL == 4 ? "À la ferme (%d / %d)" : RVAL == 2 ? "Dans l'enclos (%d / %d)" : "Au ranch (%d / %d)", n, ranchCap()); else snprintf(b, sizeof b, "Dans la réserve (%d)", n);
            texte(b, x + 10 * ECH, haut, 21 * ECH, C4(V.col == c ? 0x5a3a1c : 0x8a7a6a, 1));
            if (!n) texte(c == 0 ? "Personne pour l'instant." : "La réserve est vide.", x + 10 * ECH, ly + 14 * ECH, 20 * ECH, C4(0x6c7f5f, 1));
            for (int k = 0; k < LIGNES_VUES && prem + k < n; k++) {
                Mon *m = &P.reserve[l[prem + k]]; const char *ob; int q = productionPrete(m, &ob);
                if (ob && q > 0) snprintf(b, sizeof b, "%d %s  -  Nv %d", q, objetNom(ob), m->niv); else if (ob) snprintf(b, sizeof b, "%s  -  Nv %d", objetNom(ob), m->niv); else snprintf(b, sizeof b, "Nv %d", m->niv);
                if (RVAL == 4) snprintf(b, sizeof b, "%s", fermeRoleNom(m));
                ligneMon(x, ly + k * (lh + 6 * ECH), w, lh, c == V.col && prem + k == MN.sel, m, b);
                if (ob) iconeObjet(ob, x + lh + 4 * ECH, ly + k * (lh + 6 * ECH) + lh - 18 * ECH, 36 * ECH, q > 0 ? 1 : .5f);
            }
        }
        aide("A : déplacer    Gauche, droite : l'autre colonne    B : fini");
        return 1; }
    case PG_ATELIER: {
        if (MX.on) {                                             /* la marmite */
            cadre("Essayer un mélange");
            for (int k = 0; k < LIGNES_VUES && MN.premier + k < MX.nl; k++) { const char *id = MX.l[MN.premier + k]; char g[24];
                snprintf(g, sizeof g, melDans(id) >= 0 ? "dans la marmite" : "x%d", sacCompte(id)); ligneListe(k, MN.premier + k == MN.sel, nomObjet(id), g); }
            marmiteDessiner();
            texteBloc("Le bon mélange fait un nouveau plat, noté dans ton carnet (dans le menu : Collection, Recettes). Raté : tu perds un ingrédient de chaque.", dx, ly + 400 * ECH, dw, 19 * ECH, C4(0x6c7f5f, 1));
            aide("A : ajouter ou enlever    Y : cuisiner    B : retour");
            return 1; }
        { int tot, n = carnetCompte(V.lieu, &tot); snprintf(b, sizeof b, "%s%s niv. %d : %d / %d", V.carnet ? "Carnet, " : "", V.lieu == 2 ? "Couture" : V.lieu ? "Établi" : "Cuisine", compNiveau(LIEU_COMP[V.lieu]), n, tot); cadre(b); }
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < V.nliste; k++) {
            Recette *r = &REC[V.liste[MN.premier + k]]; char g[80];
            if (V.liste[MN.premier + k] == MEL) { ligneIco("ui:recettes"); ligneListe(k, MN.premier + k == MN.sel, "Essayer un mélange", "nouveau plat ?"); continue; }
            if (!recetteConnue(r)) { ligneIco("ui:inconnu"); ligneListe(k, MN.premier + k == MN.sel, "???", r->lieu ? "plan à trouver" : "à découvrir"); continue; }
            if (r->nd > 1 && !r->tenue[0]) snprintf(g, sizeof g, "%s x%d", nomObjet(r->donne), r->nd); else snprintf(g, sizeof g, "%s", recetteNom(r));
            ligneIco(recetteIco(r)); ligneListe(k, MN.premier + k == MN.sel, g, !recetteDebloquee(r) ? "verrouillé" : recettePossible(r) ? "prêt !" : "");
        }
        if (MN.sel < V.nliste && V.liste[MN.sel] == MEL) {
            pageObjet("ui:recettes", "Essayer un mélange", "Un nouveau plat ?", "Mets des ingrédients de ton sac dans la marmite et regarde ce que ça donne. Chaque plat trouvé remplit ton carnet de recettes !");
        } else if (MN.sel < V.nliste && !recetteConnue(&REC[V.liste[MN.sel]])) {
            Recette *r = &REC[V.liste[MN.sel]];
            if (r->lieu) snprintf(b, sizeof b, "Un plan à trouver. Livre les commandes des habitants : certaines donnent un plan de meuble.");
            else snprintf(b, sizeof b, "Un plat à %d ingrédient%s, niveau %d. On dit qu'il y a dedans : %s.", r->ning, r->ning > 1 ? "s" : "", r->niveau, nomObjet(r->ing[r->ning - 1]));
            pageObjet("ui:inconnu", "???", r->lieu ? "Plan à trouver" : "À découvrir", b);
        } else if (MN.sel < V.nliste) {
            Recette *r = &REC[V.liste[MN.sel]]; int ti = r->tenue[0] ? apTenueTrouver(r->tenue) : -1; char so[80];
            if (!recetteDebloquee(r)) snprintf(so, sizeof so, "Il faut le niveau %d de %s", r->niveau, LIEU_NOM[V.lieu]); else if (r->outil) snprintf(so, sizeof so, "Outil"); else if (r->tenue[0]) snprintf(so, sizeof so, "Tenue"); else snprintf(so, sizeof so, "Dans ton sac : %d", sacCompte(r->donne));
            float y = pageObjet(recetteIco(r), recetteNom(r), so, r->outil ? jstr(outilFiche(r->outil - 1), "description", "") : !r->tenue[0] ? NULL
                                : ti >= 0 && apLibre(ti) ? "Déjà cousue : elle est dans ta garde-robe (Menu → Plus → Mon apparence)." : "Une tenue pour ton héros (Menu → Plus → Mon apparence).");
            const char *ids[4]; for (int g = 0; g < r->ning; g++) ids[g] = r->ing[g];
            pageBesoins(r->lieu == 2 ? "Il faut" : r->lieu ? "Matériaux" : "Ingrédients", y + 6 * ECH, r->ning, ids, r->q);
        }
        aide(V.carnet ? "Gauche, droite : cuisine, établi, couture    B : retour" : V.lieu ? "A : fabriquer    B : fini" : "A : cuisiner    B : fini");
        return 1; }
    case PG_COMMANDES: commandesPageDessiner(lx, ly, lw, lh, dx, dw); return 1;
    case PG_COMPET: {
        cadre("Compétences");
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < NCOMP; k++) {
            Competence *c = &COMP[MN.premier + k]; int nv = compNiveauXp(MN.premier + k, compXp(c->id));
            snprintf(b, sizeof b, "Niveau %d", nv); ligneIco(compIco(c->id)); ligneListe(k, MN.premier + k == MN.sel, c->nom, b);
        }
        if (MN.sel < NCOMP) {
            Competence *c = &COMP[MN.sel]; int xp = compXp(c->id), nv = compNiveauXp(MN.sel, xp);
            char so[80]; snprintf(so, sizeof so, "Niveau %d%s%s", nv, c->titre[nv - 1][0] ? " : " : "", c->titre[nv - 1]); float y = pageObjet(compIco(c->id), c->nom, so, c->desc) + 14 * ECH;
            float fr = 1;
            if (nv < c->nniv) { int a = c->seuil[nv - 1], s = c->seuil[nv]; fr = s > a ? (float)(xp - a) / (float)(s - a) : 1; snprintf(b, sizeof b, "%d / %d XP", xp, s); }
            else snprintf(b, sizeof b, "%d XP : au plus haut !", xp);
            barre(dx, y, dw - 20 * ECH, 14 * ECH, fmaxf(.02f, fr), 0xf2845c); texte(b, dx, y + 24 * ECH, 19 * ECH, C4(0x6c7f5f, 1));
        }
        aide("B : retour");
        return 1; }
    case PG_SUCCES: {
        cadre("Médailles");
        int ns = succesLignes(); char nom[80], info[40];
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < ns; k++) { succesLigne(MN.premier + k, nom, sizeof nom, info, sizeof info); ligneIco("ui:succes"); ligneListe(k, MN.premier + k == MN.sel, nom, info); }
        if (MN.sel < ns) { succesAide(MN.sel, b, sizeof b); succesLigne(MN.sel, nom, sizeof nom, info, sizeof info); pageObjet("ui:succes", nom, info[0] ? info : "Médaille", b); }
        if (P.titre[0]) { snprintf(b, sizeof b, "Ton titre : %s", P.titre); texte(b, dx, ECR_H - 170 * ECH, 22 * ECH, C4(0x8a5a2b, 1)); }
        aide("A : prendre ce titre    B : retour");
        return 1; }
    case PG_COLLEC: {
        cadre("Collections");
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < NCCAT; k++) {
            int c = MN.premier + k, tot, vus = collCatCompte(c, &tot);
            snprintf(b, sizeof b, "%d / %d%s", vus, tot, collFinie(CCAT[c].id) ? "  fini" : ""); for (int i = 0; i < NCITEM; i++) if (CITEM[i].cat == c) { ligneIco(CITEM[i].id); break; }
            ligneListe(k, c == MN.sel, CCAT[c].nom, b);
        }
        if (MN.sel < NCCAT) {
            collecDessiner(MN.sel);
        }
        { int tot, vus = MN.sel < NCCAT ? collCatCompte(MN.sel, &tot) : 0; if (MN.sel >= NCCAT) tot = 1;
          aide(vus >= tot && MN.sel < NCCAT && !collFinie(CCAT[MN.sel].id) ? "A : la récompense !    B : retour" : "B : retour"); }
        return 1; }
    case PG_CONFIER: {
        cadre("Confier quel Animone ?");
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < P.n; k++) { int i = MN.premier + k; snprintf(b, sizeof b, "Nv %d", P.equipe[i].niv);
            ligneMon(lx, ly + k * (lh + 6 * ECH), lw, lh, i == MN.sel, &P.equipe[i], b); }
        if (MN.sel < P.n) ficheDessiner(&P.equipe[MN.sel], dx, ly, dw);
        aide("A : confier    B : retour");
        return 1; }
    }
    { int r = maisonPlusDessinerPage(); if (r >= 0) return r; }
    { int r = progDessinerPage(); if (r >= 0) return r; }
    { int r = vivantDessinerPage(); if (r >= 0) return r; }
    return villageDessinerPage();
}

/* ---------------------------------------------------------------- la sauvegarde */
static void vieSauver(cJSON *j) {
    if (P.nres || duoMonOn) { cJSON *a = cJSON_AddArrayToObject(j, "reserve"); for (int i = 0; i < P.nres; i++) cJSON_AddItemToArray(a, monVersJSON(&P.reserve[i], 0));
                              if (duoMonOn) cJSON_AddItemToArray(a, monVersJSON(&duoMon, 0)); }   /* l'Animone du joueur 2 est rangé dans la réserve (multi.h) */
    if (P.ranchT > 0) cJSON_AddNumberToObject(j, "ranchT", P.ranchT);
    if (P.nranchObj) { cJSON *a = cJSON_AddArrayToObject(j, "ranchObj"); for (int i = 0; i < P.nranchObj; i++) cJSON_AddItemToArray(a, cJSON_CreateString(P.ranchObj[i])); }
    if (P.npension || P.noeufs) {
        cJSON *pe = cJSON_AddObjectToObject(j, "pension"), *a = cJSON_AddArrayToObject(pe, "animones");
        for (int i = 0; i < P.npension; i++) cJSON_AddItemToArray(a, monVersJSON(&P.pension[i], 0));
        cJSON_AddNumberToObject(pe, "pas", P.pensionPas); cJSON_AddNumberToObject(pe, "oeufPret", P.oeufPret);
        cJSON *oe = cJSON_AddArrayToObject(pe, "oeufs");
        for (int i = 0; i < P.noeufs; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "espece", P.oeufs[i].esp);
            cJSON_AddNumberToObject(o, "pas", P.oeufs[i].pas); if (P.oeufs[i].brillant) cJSON_AddNumberToObject(o, "brillant", 1);
            if (P.oeufs[i].teinte) { cJSON_AddNumberToObject(o, "tc", P.oeufs[i].teinte); cJSON_AddStringToObject(o, "lg", P.oeufs[i].lignee); if (P.oeufs[i].nouveau) cJSON_AddNumberToObject(o, "nouveau", 1); }
            cJSON_AddItemToArray(oe, o); }
    }
    if (P.ncomp) { cJSON *c = cJSON_AddObjectToObject(j, "competences"); for (int i = 0; i < P.ncomp; i++) cJSON_AddNumberToObject(c, P.comp[i].id, P.comp[i].xp); }
    if (P.platFin > (double)time(NULL)) { cJSON *p = cJSON_AddObjectToObject(j, "plat"); cJSON_AddNumberToObject(p, "effet", P.platEffet); cJSON_AddNumberToObject(p, "mult", P.platMult); cJSON_AddNumberToObject(p, "fin", P.platFin); }
    if (P.ncollec || P.ncollecPris) {
        cJSON *c = cJSON_AddObjectToObject(j, "collections"), *a;
        a = cJSON_AddArrayToObject(c, "vues"); for (int i = 0; i < P.ncollec; i++) cJSON_AddItemToArray(a, cJSON_CreateString(P.collec[i]));
        a = cJSON_AddArrayToObject(c, "finies"); for (int i = 0; i < P.ncollecFini; i++) cJSON_AddItemToArray(a, cJSON_CreateString(P.collecFini[i]));
        a = cJSON_AddArrayToObject(c, "pris"); for (int i = 0; i < P.ncollecPris; i++) cJSON_AddItemToArray(a, cJSON_CreateString(P.collecPris[i]));
        cJSON_AddNumberToObject(c, "jour", P.collecJour);
    }
    { cJSON *vi = cJSON_AddObjectToObject(j, "vivant");       /* vivant.h : l'expédition en cours, comme Animone 2D */
      if (P.expActive) { cJSON *e = cJSON_AddObjectToObject(vi, "expedition"); cJSON_AddNumberToObject(e, "duree", P.expDuree); cJSON_AddNumberToObject(e, "debut", P.expDebut);
          cJSON_AddNumberToObject(e, "fin", P.expFin); cJSON_AddStringToObject(e, "carte", P.expCarte); cJSON_AddStringToObject(e, "nom", P.expNom); }
      if (P.route[0]) { cJSON *ro = cJSON_Parse(P.route); if (ro) cJSON_AddItemToObject(vi, "route", ro); }        /* route.h */
      cJSON_AddNumberToObject(vi, "routeMeilleur", P.routeMeilleur); cJSON_AddNumberToObject(vi, "routeJour", P.routeJourFait);
      cJSON_AddNumberToObject(vi, "cpSemaine", P.cpSemaine); cJSON_AddNumberToObject(vi, "cpNb", P.cpNb); cJSON_AddNumberToObject(vi, "scelleSem", P.scelleSem);
      if (P.cpDefs[0]) { cJSON *cp = cJSON_Parse(P.cpDefs); if (cp) cJSON_AddItemToObject(vi, "cartesPerso", cp); } }
    if (P.ncartes) { cJSON *cj = cJSON_AddObjectToObject(j, "cartesDuel"), *a; for (int i = 0; i < P.ncartes; i++) cJSON_AddNumberToObject(cj, P.cartes[i].id, P.cartes[i].n);   /* duel.h */
        cj = cJSON_AddObjectToObject(j, "cartesBrillantes"); for (int i = 0; i < P.ncartes; i++) if (P.cartes[i].b > 0) cJSON_AddNumberToObject(cj, P.cartes[i].id, P.cartes[i].b);
        cj = cJSON_AddObjectToObject(j, "cartesVariantes"); a = cJSON_AddObjectToObject(j, "cartesStyle");      /* leurs variantes rares, par leur nom */
        for (int i = 0; i < P.ncartes; i++) { char t[260]; size_t l = 0; t[0] = 0; if (P.cartes[i].var) variantesCharger();
            for (int k = 0; k < VARI.n; k++) if (P.cartes[i].var >> k & 1) l += (size_t)snprintf(t + l, l < sizeof t ? sizeof t - l : 0, "%s%s", l ? "," : "", VARI.v[k].id);
            if (t[0]) cJSON_AddStringToObject(cj, P.cartes[i].id, t); const Variante *q = t[0] ? varianteDeNum(P.cartes[i].vc) : NULL; if (q) cJSON_AddStringToObject(a, P.cartes[i].id, q->id); }
        a = cJSON_AddArrayToObject(j, "deckDuel"); for (int i = 0; i < P.ndeck; i++) cJSON_AddItemToArray(a, cJSON_CreateString(P.deck[i]));
        a = cJSON_AddArrayToObject(j, "decksDuel"); for (int i = 0; i < 10; i++) { cJSON *o = cJSON_CreateObject();
            cJSON_AddStringToObject(o, "nom", P.dkNom[i]); cJSON_AddStringToObject(o, "cartes", P.dkCartes[i]); cJSON_AddItemToArray(a, o); } }
    if (P.nboosters) { cJSON *a = cJSON_AddArrayToObject(j, "boostersDuel"); for (int i = 0; i < P.nboosters; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "ext", P.boosters[i].ext);
        cJSON_AddNumberToObject(o, "sorte", P.boosters[i].sorte); cJSON_AddNumberToObject(o, "type", P.boosters[i].type); cJSON_AddNumberToObject(o, "n", P.boosters[i].n); cJSON_AddItemToArray(a, o); } }
    if (P.dfJour[0]) { cJSON *o = cJSON_AddObjectToObject(j, "defisDuel"); cJSON_AddStringToObject(o, "jour", P.dfJour); cJSON_AddNumberToObject(o, "pris", P.dfPris); cJSON_AddItemToObject(o, "prog", cJSON_CreateIntArray(P.dfProg, 8)); }
    craftSauver(j); transportsSauver(j); fauneSauver(j); villageSauver(j); maisonSauver(j); succesSauver(j);
}
static void vieCharger(cJSON *j) {
    cJSON *o, *x;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "reserve")) if (P.nres < MAX_RESERVE && monDeJSON(o, &P.reserve[P.nres], 0)) { P.reserve[P.nres].ranch = (int)jnum(o, "ranch", 0); P.nres++; }
    P.ranchT = jnum(j, "ranchT", 0);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "ranchObj")) if (cJSON_IsString(o) && P.nranchObj < 10) snprintf(P.ranchObj[P.nranchObj++], 28, "%s", o->valuestring);
    if ((x = cJSON_GetObjectItem(j, "pension"))) {
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(x, "animones")) if (P.npension < 2 && monDeJSON(o, &P.pension[P.npension], 0)) P.npension++;
        P.pensionPas = (int)jnum(x, "pas", 0); P.oeufPret = (int)jnum(x, "oeufPret", 0);
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(x, "oeufs")) if (P.noeufs < 3) { snprintf(P.oeufs[P.noeufs].esp, 32, "%s", jstr(o, "espece", ""));
            P.oeufs[P.noeufs].pas = (int)jnum(o, "pas", OEUF_PAS); P.oeufs[P.noeufs].brillant = (int)jnum(o, "brillant", 0);
            P.oeufs[P.noeufs].teinte = (int)jnum(o, "tc", 0) & 0xffffff; snprintf(P.oeufs[P.noeufs].lignee, 20, "%s", jstr(o, "lg", "")); P.oeufs[P.noeufs].nouveau = (int)jnum(o, "nouveau", 0) != 0; P.noeufs++; }
    }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "competences")) if (cJSON_IsNumber(o) && o->string && P.ncomp < 12) { snprintf(P.comp[P.ncomp].id, 24, "%s", o->string); P.comp[P.ncomp++].xp = o->valueint; }
    if ((x = cJSON_GetObjectItem(j, "plat"))) { P.platEffet = (int)jnum(x, "effet", 0); P.platMult = (float)jnum(x, "mult", 1); P.platFin = jnum(x, "fin", 0); }
    if ((x = cJSON_GetObjectItem(j, "collections"))) {
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(x, "vues")) if (cJSON_IsString(o) && P.ncollec < 128) snprintf(P.collec[P.ncollec++], 28, "%s", o->valuestring);
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(x, "finies")) if (cJSON_IsString(o) && P.ncollecFini < 8) snprintf(P.collecFini[P.ncollecFini++], 24, "%s", o->valuestring);
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(x, "pris")) if (cJSON_IsString(o) && P.ncollecPris < 48) snprintf(P.collecPris[P.ncollecPris++], 40, "%s", o->valuestring);
        P.collecJour = (int)jnum(x, "jour", 0);
    }
    { cJSON *e = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "vivant"), "expedition");
      if (cJSON_IsObject(e)) { P.expActive = 1; P.expDuree = (int)jnum(e, "duree", 2); P.expDebut = jnum(e, "debut", 0); P.expFin = jnum(e, "fin", 0);
          snprintf(P.expCarte, sizeof P.expCarte, "%s", jstr(e, "carte", "")); snprintf(P.expNom, sizeof P.expNom, "%s", jstr(e, "nom", "")); }
      cJSON *vi = cJSON_GetObjectItem(j, "vivant"), *ro = cJSON_GetObjectItem(vi, "route");
      if (cJSON_IsObject(ro)) { char *t = cJSON_PrintUnformatted(ro); if (t && strlen(t) < sizeof P.route) snprintf(P.route, sizeof P.route, "%s", t); free(t); }
      P.routeMeilleur = (int)jnum(vi, "routeMeilleur", 0); P.routeJourFait = (int)jnum(vi, "routeJour", 0);
      P.cpSemaine = (int)jnum(vi, "cpSemaine", 0); P.cpNb = (int)jnum(vi, "cpNb", 0); P.scelleSem = (int)jnum(vi, "scelleSem", 0);
      cJSON *cp = cJSON_GetObjectItem(vi, "cartesPerso"); if (cJSON_IsArray(cp)) { char *t = cJSON_PrintUnformatted(cp); if (t && strlen(t) < sizeof P.cpDefs) snprintf(P.cpDefs, sizeof P.cpDefs, "%s", t); free(t); } }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "cartesDuel")) if (cJSON_IsNumber(o) && o->string && o->valueint > 0 && P.ncartes < MAXCARTES) {
        snprintf(P.cartes[P.ncartes].id, sizeof P.cartes[0].id, "%s", o->string); P.cartes[P.ncartes].b = 0; P.cartes[P.ncartes++].n = o->valueint; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "cartesBrillantes")) if (cJSON_IsNumber(o) && o->string && o->valueint > 0)
        for (int i = 0; i < P.ncartes; i++) if (!strcmp(P.cartes[i].id, o->string)) { P.cartes[i].b = o->valueint > P.cartes[i].n ? P.cartes[i].n : o->valueint; break; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "cartesVariantes")) if (cJSON_IsString(o) && o->string)
        for (int i = 0; i < P.ncartes; i++) if (!strcmp(P.cartes[i].id, o->string)) { char t[260]; snprintf(t, sizeof t, "%s", o->valuestring);
            for (char *q = strtok(t, ","); q; q = strtok(NULL, ",")) { int k = varianteIdx(q); if (k) P.cartes[i].var |= 1 << (k - 1); }
            int k = varianteIdx(jstr(cJSON_GetObjectItem(j, "cartesStyle"), o->string, "")); P.cartes[i].vc = k && P.cartes[i].var >> (k - 1) & 1 ? k : 0; break; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "boostersDuel")) if (P.nboosters < 24 && jnum(o, "n", 0) > 0) { snprintf(P.boosters[P.nboosters].ext, sizeof P.boosters[0].ext, "%s", jstr(o, "ext", ""));
        P.boosters[P.nboosters].sorte = (int)jnum(o, "sorte", 0); P.boosters[P.nboosters].type = (int)jnum(o, "type", -1); P.boosters[P.nboosters++].n = (int)jnum(o, "n", 1); }
    if ((x = cJSON_GetObjectItem(j, "defisDuel"))) { snprintf(P.dfJour, sizeof P.dfJour, "%s", jstr(x, "jour", "")); P.dfPris = (int)jnum(x, "pris", 0);
        int k = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(x, "prog")) if (k < 8) P.dfProg[k++] = o->valueint; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "deckDuel")) if (cJSON_IsString(o) && P.ndeck < 40) snprintf(P.deck[P.ndeck++], sizeof P.deck[0], "%s", o->valuestring);
    { int dk = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "decksDuel")) if (dk < 10) { snprintf(P.dkNom[dk], sizeof P.dkNom[0], "%s", jstr(o, "nom", ""));
          snprintf(P.dkCartes[dk], sizeof P.dkCartes[0], "%s", jstr(o, "cartes", "")); dk++; } }
    craftCharger(j); transportsCharger(j); fauneChargerPartie(j); villageChargerPartie(j); maisonCharger(j); succesChargerPartie(j);
}

/* ---------------------------------------------------------------- dessin dans le monde */
static void vieInit(void) {
    if (V.init) return;
    V.init = 1; Constr c = {0};
    /* un point brillant : un losange doré (on le colore à la couleur de sa collection) */
    cBoite(&c, transfo(v3(0, 0, 0), v3(45, 0, 45), v3(.16f, .16f, .16f)), couleurHex("#ffffff"), 1);
    V.etoile = envoyer(&c);
    /* la cuisinière : un fourneau crème, deux feux, une porte de four */
    cBoite(&c, transfo(v3(0, .4f, 0), v3(0, 0, 0), v3(.8f, .8f, .6f)), couleurHex("#f1e6cf"), 0);
    cBoite(&c, transfo(v3(0, .81f, 0), v3(0, 0, 0), v3(.82f, .04f, .62f)), couleurHex("#3a3440"), 0);
    for (int k = -1; k <= 1; k += 2) cTronc(&c, transfo(v3(k * .2f, .84f, 0), v3(0, 0, 0), v3(1, .02f, 1)), .12f, .12f, couleurHex("#6d6a75"), 0, 10);
    cBoite(&c, transfo(v3(0, .35f, .31f), v3(0, 0, 0), v3(.56f, .36f, .02f)), couleurHex("#5a4a3a"), 0);
    cBoite(&c, transfo(v3(0, .55f, .33f), v3(0, 0, 0), v3(.4f, .03f, .03f)), couleurHex("#d9a63a"), .3f);
    cTronc(&c, transfo(v3(.18f, .9f, 0), v3(0, 0, 0), v3(1, .16f, 1)), .1f, .12f, couleurHex("#c8553d"), 0, 10);   /* une marmite */
    V.cuisiniere = envoyer(&c);
    /* l'établi : un plateau de bois, quatre pieds, un marteau */
    cBoite(&c, transfo(v3(0, .72f, 0), v3(0, 0, 0), v3(1.1f, .08f, .6f)), couleurHex("#a8743f"), 0);
    for (int k = 0; k < 4; k++) cBoite(&c, transfo(v3((k % 2 ? .48f : -.48f), .35f, (k / 2 ? .24f : -.24f)), v3(0, 0, 0), v3(.08f, .7f, .08f)), couleurHex("#7a5230"), 0);
    cBoite(&c, transfo(v3(.2f, .79f, 0), v3(0, 30, 0), v3(.34f, .04f, .05f)), couleurHex("#6b4424"), 0);
    cBoite(&c, transfo(v3(.34f, .8f, .07f), v3(0, 30, 0), v3(.08f, .07f, .14f)), couleurHex("#8a8f96"), .1f);
    V.etabli = envoyer(&c);
    /* un filon : une roche sombre ; ses cristaux à part (ils s'éteignent quand on l'a miné) */
    cSphere(&c, transfo(v3(0, .35f, 0), v3(0, 20, 0), v3(.55f, .45f, .5f)), couleurHex("#6e665c"), 0, 9, 6);
    cSphere(&c, transfo(v3(.25f, .2f, .2f), v3(0, 0, 0), v3(.25f, .2f, .25f)), couleurHex("#5d564d"), 0, 7, 4);
    V.filon = envoyer(&c);
    for (int k = 0; k < 6; k++) { float a = k * 1.05f;
        cBoite(&c, transfo(v3(cosf(a) * .32f, .45f + (k % 3) * .1f, sinf(a) * .3f), v3(k * 30, k * 50, 20), v3(.07f, .2f, .07f)), couleurHex(k % 2 ? "#8fd6ff" : "#ffd36a"), .6f); }
    V.cristaux = envoyer(&c);
}
/* un atelier ou un filon (histoire.h) */
static void vieDessinerObjet(Habitant *h, V3 p) {
    vieInit();
    if (h->sorte == HB_ATELIER && meublePoser(!strcmp(h->role, "cuisine") ? "atelier-cuisine" : !strcmp(h->role, "couture") ? "atelier-couture" : "atelier-etabli", m4mul(m4trans(p), m4rotY(h->angle)), 1, -1)) return;
    if (h->sorte == HB_ATELIER) dessinerM(strcmp(h->role, "cuisine") ? &V.etabli : &V.cuisiniere, m4mul(m4trans(p), m4rotY(h->angle)));
    else if (h->sorte == HB_FILON) {
        int fini = filonMine(h); M4 m = m4mul(m4trans(p), m4rotY(h->id * .9f));
        dessinerM(&V.filon, m);
        dessiner(&V.cristaux, m, fini ? .45f : 1, fini ? .45f : 1, fini ? .5f : 1, 1);
        if (V.mineT > 0 && V.mineQui == (int)(h - C.pnj)) for (int k = 0; k < 6; k++) {     /* des éclats qui volent */
            float t = .8f - V.mineT, a = k * 1.05f; V3 q = vadd(p, v3(cosf(a) * t * 1.2f, .6f + t * 1.5f - t * t * 3, sinf(a) * t * 1.2f));
            dessiner(&HALO_M, m4mul(m4trans(q), m4echelle(v3(.04f, .04f, .04f))), 1, .9f, .6f, 1); }
    }
}
static void vieDessiner3D(void) {
    vieInit(); villageDessiner3D(); maisonDessiner3D(); recolteDessiner3D(); evtDessiner3D(); museeDessiner3D(); fauneDessiner3D();
    for (int k = 0; k < NBRI; k++) if (!briPris(BRI[k].x, BRI[k].z)) {      /* les points brillants : un losange qui tourne et flotte, une lueur au sol */
        V3 c = CCAT[BRI[k].cat].coul, p = v3(BRI[k].x + .5f, hauteurSol(BRI[k].x + .5f, BRI[k].z + .5f), BRI[k].z + .5f);
        float t = TEMPS * 3 + k * 1.7f, pu = .5f + .5f * sinf(t);
        dessiner(&V.etoile, m4mul(m4trans(vadd(p, v3(0, .55f + .08f * sinf(TEMPS * 2 + k), 0))), m4mul(m4rotY(TEMPS * 1.5f + k), m4echelle(v3(1, 1.3f, 1)))), c.x * 1.3f, c.y * 1.3f, c.z * 1.3f, 1);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
        dessiner(&HALO_M, m4mul(m4trans(vadd(p, v3(0, .55f, 0))), m4echelle(v3(.32f + .06f * pu, .32f + .06f * pu, .32f + .06f * pu))), c.x, c.y, c.z, .25f + .15f * pu);
        dessiner(&HALO_M, m4mul(m4trans(vadd(p, v3(0, .03f, 0))), m4echelle(v3(.45f, .02f, .45f))), c.x, c.y, c.z, .3f);
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    }
}
static void vieDessiner2D(void) {
    float x, y; recolteDessiner2D(); evtDessiner2D(); fauneDessiner2D();
    if (!MN.page && !V.calin) for (int k = 0; k < NBRI; k++) if (!briPris(BRI[k].x, BRI[k].z)) {     /* « Fouiller » quand on est tout près */
        float dx = BRI[k].x + .5f - M.x, dz = BRI[k].z + .5f - M.z; if (dx * dx + dz * dz > 2.4f) continue;
        if (!versEcran(v3(BRI[k].x + .5f, hauteurSol(BRI[k].x + .5f, BRI[k].z + .5f) + 1.1f, BRI[k].z + .5f), &x, &y)) continue;
        bulleTexte(x, y + sinf(TEMPS * 4) * 3 * ECH, "Fouiller", 0xffe27a, 0x5a3a1c);
    }
    if (P.platFin > (double)time(NULL) && P.platEffet > EP_SOIN && P.platEffet < EP_N && !MN.page) {   /* le bonus du plat, en haut à gauche */
        static const char *N[EP_N] = {"", "XP", "Pièces", "Chance", "Vitesse", "Force", "Garde"}; char b[48];
        snprintf(b, sizeof b, "%s x%.1f  %d min", N[P.platEffet], P.platMult, (int)((P.platFin - (double)time(NULL)) / 60) + 1);
        for (char *c = b; *c; c++) if (*c == '.') *c = ',';
        float w = largeurTexte(b, 19 * ECH) + 30 * ECH; rectR(16 * ECH, ECR_H - 60 * ECH, w, 38 * ECH, 18 * ECH, C4(0xffe7c2, .94f));
        texte(b, 31 * ECH, ECR_H - 53 * ECH, 19 * ECH, C4(0x5a3a1c, 1));
    }
    villageDessiner2D(); maisonDessiner2D();
    calinDessiner();
    if (V.choix && !M.nlignes) {           /* une question : comme celles des habitants (histoire.h) */
        boiteDialogue("");
        float bx = 60 * ECH, bh = 130 * ECH, by = ECR_H - bh - 24 * ECH;
        char q[460]; snprintf(q, sizeof q, "%s%s%s", V.hab ? V.hab->nom : "", V.hab ? " : " : "", V.choixQ);
        texteBloc(q, bx + 28 * ECH, by + 18 * ECH, ECR_L - 176 * ECH, 23 * ECH, C4(0x2f4030, 1));
        float w = 460 * ECH, qx = ECR_L - w - 60 * ECH, qy = ECR_H - 170 * ECH - V.nchoix * 58 * ECH;
        panneau(qx - 14 * ECH, qy - 14 * ECH, w + 28 * ECH, V.nchoix * 58 * ECH + 22 * ECH);
        for (int i = 0; i < V.nchoix; i++) { int sel = i == V.choixSel;
            rectR(qx, qy + i * 58 * ECH, w, 52 * ECH, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (sel) rectR(qx, qy + i * 58 * ECH, 8 * ECH, 52 * ECH, 4 * ECH, C4(0xe8642c, 1));
            texte(V.choixL[i], qx + 24 * ECH, qy + i * 58 * ECH + 12 * ECH, 25 * ECH, C4(0x2f4030, 1)); }
    }
}
