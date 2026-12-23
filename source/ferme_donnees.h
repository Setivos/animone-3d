/* ferme_donnees.h — la ferme du Trèfle (idées 1 à 5 de steve, 2026-12-23 : agriculture, style cosy et chibi) : ses réglages.
   Tout vient de contenu/ferme3d.json (atelier → Ferme) : plantes en plus, prix, vitesse, aidants, verger, ruches, élevage, graines rares,
   concours. Le jardin lui-même (labourer, semer, arroser, récolter) est dans village.h, le reste de la ferme dans ferme.h.
   Inclus avant village.h, qui s'en sert pour toutes les parcelles du jeu. */
#pragma once

#define FERME "ferme"
#define FE_ARBRES 12
#define FE_BETES 8
#define FE_ROLES 20
enum { RA_ARROSE, RA_CHAUFFE, RA_POUSSE, RA_CHASSE, RA_LABOURE, RA_RECOLTE, RA_N };
static const char *RA_ID[RA_N] = {"arrose", "chauffe", "pousse", "chasse", "laboure", "recolte"};
static const char *RA_NOM[RA_N] = {"arrose le potager", "réchauffe les serres", "fait pousser plus vite", "chasse les nuisibles", "laboure la terre", "récolte ce qui est mûr"};
typedef struct { char id[24], nom[40], plant[32], fruit[32], modele[40], fruits[40]; int quantite, saisons; float hPousse, hFruits; } ArbreF;
typedef struct { char id[24], nom[32], noms[8][24], donne[32], cri[32]; int nnoms, prix, quantite; float heures, taille; } BeteF;
static struct {
    int lu, actif, vitesse;
    int depart, lot, max, nprix, prix[8], labourer, geante, doree, geanteFois, vente;
    int nuis, nuisChance, epouPrix, epouProtege;
    int places, cases, pousse, nroles; struct { char type[16]; int role; } role[FE_ROLES];
    ArbreF arbre[FE_ARBRES]; int narbre;
    int ruPrix, ruPlafond, ruFleurs; float ruHeures; char ruObjet[32];
    int elPlaces, nbete; float repas; char foin[32]; BeteF bete[FE_BETES];
    struct { char id[32]; float combat, explo; } rare[8]; int nrare;
    int coJours, njury, ncand, ngain, coParti; char jury[3][32], cand[10][32]; struct { int argent, n; char objet[32]; } gain[3];
    int force;                              /* les tests : les légumes géants et dorés, les nuisibles… dorment sauf si force */
} FE;
static int feListe(cJSON *l, char *t, int max, int taille) { int n = 0; cJSON *o; cJSON_ArrayForEach(o, l) if (n < max && cJSON_IsString(o)) snprintf(t + n++ * taille, (size_t)taille, "%s", o->valuestring); return n; }
static float feNum(cJSON *j, const char *k, float d, float min, float max) { return clampf((float)jnum(j, k, d), min, max); }
static void fermeCharger(void) {
    if (FE.lu) return;
    int force = FE.force; memset(&FE, 0, sizeof FE); FE.lu = OBJETS != NULL;      /* (avant objets.json : à relire) */ FE.force = force;
    cJSON *j = lireJSON("ferme3d.json"), *g, *o; if (!j) j = cJSON_CreateObject();
    FE.actif = !cJSON_IsFalse(cJSON_GetObjectItem(j, "actif")); FE.vitesse = (int)feNum(j, "vitesse", 100, 10, 1000); FE.vente = (int)feNum(j, "vente", 100, 0, 200);
    g = cJSON_GetObjectItem(j, "potager");
    FE.lot = (int)feNum(g, "parcellesParLot", 6, 1, 60); FE.max = (int)feNum(g, "parcellesMax", 30, 1, 60); FE.depart = (int)feNum(g, "parcellesDepart", 6, 1, (float)FE.max);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(g, "prix")) if (FE.nprix < 8 && cJSON_IsNumber(o)) FE.prix[FE.nprix++] = o->valueint;
    if (!FE.nprix) { FE.nprix = 1; FE.prix[0] = 2000; }
    FE.labourer = !cJSON_IsFalse(cJSON_GetObjectItem(g, "labourer")); FE.geante = (int)feNum(g, "geante", 4, 0, 100); FE.doree = (int)feNum(g, "doree", 3, 0, 100); FE.geanteFois = (int)feNum(g, "geanteFois", 4, 1, 20);
    g = cJSON_GetObjectItem(j, "nuisibles"); FE.nuis = !cJSON_IsFalse(cJSON_GetObjectItem(g, "actif")); FE.nuisChance = (int)feNum(g, "chance", 12, 0, 100);
    g = cJSON_GetObjectItem(j, "epouvantail"); FE.epouPrix = (int)feNum(g, "prix", 1200, 0, 1e7f); FE.epouProtege = (int)feNum(g, "protege", 80, 0, 100);
    g = cJSON_GetObjectItem(j, "aides"); FE.places = (int)feNum(g, "places", 6, 0, 8); FE.cases = (int)feNum(g, "casesParAide", 6, 1, 60); FE.pousse = (int)feNum(g, "pousse", 25, 0, 90);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(g, "roles")) if (FE.nroles < FE_ROLES) for (int r = 0; r < RA_N; r++) if (!strcmp(jstr(o, "role", ""), RA_ID[r])) {
        snprintf(FE.role[FE.nroles].type, 16, "%s", jstr(o, "type", "")); FE.role[FE.nroles++].role = r; break; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(cJSON_GetObjectItem(j, "verger"), "arbres")) if (FE.narbre < FE_ARBRES) {
        ArbreF *a = &FE.arbre[FE.narbre]; snprintf(a->id, sizeof a->id, "%s", jstr(o, "id", "")); snprintf(a->nom, sizeof a->nom, "%s", jstr(o, "nom", a->id));
        snprintf(a->plant, sizeof a->plant, "%s", jstr(o, "plant", "")); snprintf(a->fruit, sizeof a->fruit, "%s", jstr(o, "fruit", ""));
        snprintf(a->modele, sizeof a->modele, "%s", jstr(o, "modele", "")); snprintf(a->fruits, sizeof a->fruits, "%s", jstr(o, "fruits", ""));
        a->quantite = (int)feNum(o, "quantite", 3, 1, 99); a->hPousse = feNum(o, "heuresPousse", 24, 0, 10000); a->hFruits = feNum(o, "heuresFruits", 12, .1f, 10000); a->saisons = saisonsMasque(cJSON_GetObjectItem(o, "saisons"));
        if (a->id[0] && objetDe(a->plant) && objetDe(a->fruit)) FE.narbre++; }
    g = cJSON_GetObjectItem(j, "ruches"); FE.ruPrix = (int)feNum(g, "prix", 900, 0, 1e7f); FE.ruHeures = feNum(g, "heures", 6, .1f, 10000); FE.ruPlafond = (int)feNum(g, "plafond", 4, 1, 99);
    FE.ruFleurs = (int)feNum(g, "fleurs", 50, 0, 500); snprintf(FE.ruObjet, sizeof FE.ruObjet, "%s", jstr(g, "objet", "miel-dore"));
    g = cJSON_GetObjectItem(j, "elevage"); FE.elPlaces = (int)feNum(g, "places", 8, 0, 12); FE.repas = feNum(g, "heuresRepas", 24, .1f, 10000); snprintf(FE.foin, sizeof FE.foin, "%s", jstr(g, "nourriture", "foin"));
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(g, "animaux")) if (FE.nbete < FE_BETES) {
        BeteF *b = &FE.bete[FE.nbete]; snprintf(b->id, sizeof b->id, "%s", jstr(o, "id", "")); snprintf(b->nom, sizeof b->nom, "%s", jstr(o, "nom", b->id)); snprintf(b->cri, sizeof b->cri, "%s", jstr(o, "cri", ""));
        b->nnoms = feListe(cJSON_GetObjectItem(o, "noms"), b->noms[0], 8, 24); snprintf(b->donne, sizeof b->donne, "%s", jstr(o, "donne", ""));
        b->prix = (int)feNum(o, "prix", 500, 0, 1e7f); b->quantite = (int)feNum(o, "quantite", 1, 1, 99); b->heures = feNum(o, "heures", 6, .1f, 10000); b->taille = feNum(o, "taille", 100, 30, 250) / 100;
        if (b->id[0] && objetDe(b->donne)) FE.nbete++; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "grainesRares")) if (FE.nrare < 8 && objetDe(jstr(o, "graine", ""))) {
        snprintf(FE.rare[FE.nrare].id, 32, "%s", jstr(o, "graine", "")); FE.rare[FE.nrare].combat = feNum(o, "combat", 1, 0, 100); FE.rare[FE.nrare++].explo = feNum(o, "exploration", 4, 0, 100); }
    g = cJSON_GetObjectItem(j, "concours"); FE.coJours = (int)feNum(g, "jours", 7, 1, 60); FE.coParti = (int)feNum(g, "participation", 100, 0, 1e6f);
    FE.njury = feListe(cJSON_GetObjectItem(g, "jury"), FE.jury[0], 3, 32); FE.ncand = feListe(cJSON_GetObjectItem(g, "candidats"), FE.cand[0], 10, 32);
    while (FE.njury < 3) { static const char *N[3] = {"Mamie Lilas", "Oncle Théo", "Capucine"}; snprintf(FE.jury[FE.njury], 32, "%s", N[FE.njury]); FE.njury++; }
    if (FE.ncand < 2) { snprintf(FE.cand[0], 32, "Gaspard"); snprintf(FE.cand[1], 32, "Rosalie"); FE.ncand = 2; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(g, "prix")) if (FE.ngain < 3) { FE.gain[FE.ngain].argent = (int)feNum(o, "argent", 0, 0, 1e7f); FE.gain[FE.ngain].n = (int)feNum(o, "nombre", 1, 0, 99);
        snprintf(FE.gain[FE.ngain++].objet, 32, "%s", jstr(o, "objet", "")); }
    cJSON_Delete(j);
}
static int fermeIci(void) { return !strcmp(C.id, FERME); }
static int fermeChampsDe(const struct FermeP *F) { fermeCharger(); int c = F->champs < FE.depart ? FE.depart : F->champs; int m = FE.max > F->champs ? FE.max : F->champs; m = m > DOM_PARC ? DOM_PARC : m; return c > m ? m : c; }      /* (des parcelles réunies avec celles du village : gardées, même au-dessus du maximum réglé) */
static int fermeChamps(void) { return fermeChampsDe(&P.ferme); }
static int fermeChampsPrix(void) { int c = fermeChamps(); if (c >= FE.max) return 0; int k = (c - FE.depart) / FE.lot; return FE.prix[k < 0 ? 0 : k >= FE.nprix ? FE.nprix - 1 : k]; }
/* « ferme:<id> » : le numéro de la parcelle ; 0 : une parcelle d'ailleurs */
static int fermeNum(const char *ou) { return !strncmp(ou, FERME ":", sizeof FERME) ? atoi(ou + sizeof FERME) : 0; }

/* ---------------------------------------------------------------- les Animones aidants (réserve, Mon.ranch = 4) : leur rôle vient de leur type */
static int aideRole(const Mon *m) { fermeCharger(); const Espece *e = &ESP[m->esp];
    for (int t = 0; t < e->ntypes; t++) for (int r = 0; r < FE.nroles; r++) if (!strcmp(FE.role[r].type, e->types[t])) return FE.role[r].role;
    return RA_RECOLTE; }
/* combien de parcelles de la ferme ce rôle peut suivre */
static int aideCases(int role) { int n = 0; for (int i = 0; i < P.nres; i++) if (P.reserve[i].ranch == 4 && aideRole(&P.reserve[i]) == role) n++; return n * FE.cases; }
static int aideSuit(int role, const char *ou) { int n = fermeNum(ou); return n > 0 && n <= aideCases(role); }

/* ---------------------------------------------------------------- la terre labourée */
static int laboureDe(const char *ou) { for (int i = 0; i < P.nlaboure; i++) if (!strcmp(P.laboure[i], ou)) return i; return -1; }
static void labourer(const char *ou) { if (laboureDe(ou) >= 0) return; if (P.nlaboure >= JARDIN_MAX) { memmove(P.laboure[0], P.laboure[1], sizeof P.laboure[0] * (JARDIN_MAX - 1)); P.nlaboure--; } snprintf(P.laboure[P.nlaboure++], 48, "%s", ou); }
static void laboureOter(const char *ou) { int i = laboureDe(ou); if (i >= 0) { memmove(P.laboure[i], P.laboure[i + 1], sizeof P.laboure[0] * (size_t)(P.nlaboure - i - 1)); P.nlaboure--; } }
/* le niveau de l'arrosoir (1 : une case, 2 : trois en ligne, 3 : 3 x 3, 4 : 5 x 5) */
static int arrosoirNiveau(void) { int n = outilNiveau("arrosoir"); return n < 1 ? 1 : n; }

/* ferme.h */
static Mesh *fermeModele(const char *nom); static float fermeApercu(const char *m1, const char *m2, float haut); static void fermeEclats(V3 p, unsigned coul, int n);
static void fermeCarte(void); static void fermeMaj(float dt); static void fermeDessiner3D(void); static void fermeDessiner2D(void); static int fermeInteragir(void);
static void fermeSauver(cJSON *j); static void fermeChargerPartie(cJSON *j); static void fermeAgrandir(void);
