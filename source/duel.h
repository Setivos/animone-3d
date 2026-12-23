/* duel.h — le mini-jeu de cartes à collectionner « Duel d'Animones » (une partie de menus.h, incluse par lui : même unité de compilation).
   Tout se règle dans contenu/duel.json (fabriqué par tools/gen_cartes_duel.py, modifiable dans l'atelier) :
   { "regles": { "pv", "main", "deck", "copies", "energieTour", "energieMax", "posesParTour", "animonesMax", "decks" },
     "booster": { "prix", "cartes" },
     "extensions": [ { "id", "nom", "cartes": [ carte... ] } ],      les paquets de cartes (le premier : 100 cartes)
     "dresseurs": [ { "carte", "nom", "sprite", "niveau", "champion", "texte", "argent", "deck", "x", "y" } ] }
   Une carte Animone : { "id", "sorte": "animone", "espece", "type", "cout", "attaque", "pv", "capacite", "rarete",
                         "evolueDe" (l'espèce de sa forme de base), "coutEvo" (son coût quand elle évolue) }
   Les autres cartes : { "id", "sorte": "sort" | "objet" | "piege" | "terrain", "nom", "cout", "effet", "valeur", "texte", "rarete", "type" (terrain) }

   Les règles : deck de 20 cartes (2 exemplaires au plus de chaque, 12 Animones au plus), 20 PV chacun, 4 cartes en main au début.
   À chaque tour : on pioche 1 carte et on gagne 2 énergies (1 au tout premier tour), qui se gardent d'un tour à l'autre
   (7 au plus) ; jouer une carte enlève son coût. On ne pose qu'une Animone par tour. Trois emplacements par joueur :
   une Animone attaque celle d'en face (dégâts x2 / x½ selon la table des types), ou le joueur si la place est vide.
   Une Animone qui vient d'être posée ne peut pas attaquer ce tour-là (sauf « Premier coup »).
   Évolution : une carte « evolueDe » peut se poser sur sa forme de base (là depuis un tour) pour « coutEvo » : elle est soignée.
   Objets (un par Animone), pièges (un caché à la fois, il se déclenche chez l'adversaire), terrains (un par camp).
   On gagne quand l'adversaire tombe à 0 PV, ou quand il doit piocher dans un deck vide.

   Dans le jeu : des joueurs de cartes et un champion dans chaque ville (ajoutés aux cartes du monde d'après « dresseurs »),
   des boosters dans toutes les boutiques, la carte d'un Animone offerte la première fois qu'on l'attrape,
   et le menu « Cartes » (onglet Collection) : la collection, le deck, et un duel d'entraînement. */
#pragma once

enum { CS_ANIMONE, CS_SORT, CS_OBJET, CS_PIEGE, CS_TERRAIN, CS_METEO, CS_N };
static const char *CS_ID[CS_N] = {"animone", "sort", "objet", "piege", "terrain", "meteo"};
static const char *CS_NOM[CS_N] = {"Animone", "Action", "Objet", "Piège", "Terrain", "Météo"};
enum { CR_COMMUNE, CR_RARE, CR_LEGENDAIRE };
static const char *RAR_NOM[3] = {"Commune", "Rare", "Légendaire"};
/* les capacités : celles du premier pack (d'après le talent de l'Animone), puis les mécaniques des extensions */
enum { CA_AUCUNE, CA_PREMIER, CA_BOUCLIER, CA_REGEN, CA_PIQUANT, CA_INTIMIDANT, CA_CROISSANCE, CA_FUREUR, CA_PLONGEE, CA_BATTERIE, CA_HARMONIE, CA_MAREE, CA_N };
static const char *CA_ID[CA_N] = {"", "premier-coup", "bouclier", "regeneration", "piquant", "intimidant", "croissance", "fureur", "plongee", "batterie", "harmonie", "maree"};
static const char *CA_NOM[CA_N] = {"", "Premier coup", "Bouclier", "Régénération", "Piquant", "Intimidant", "Croissance", "Fureur", "Plongée", "Batterie", "Harmonie", "Enfant des marées"};
static const char *CA_AIDE[CA_N] = {"", "Peut attaquer dès qu'il est posé.", "Le premier coup reçu ne lui fait rien.",
                                    "Regagne 1 PV au début de ton tour.", "Celui qui l'attaque perd 1 PV.", "En arrivant, l'Animone d'en face perd 1 attaque.",
                                    "Au début de ton tour : +1 attaque et +1 PV (3 fois au plus).", "+3 attaque quand il lui reste la moitié de ses PV ou moins.",
                                    "Sous l'eau tant qu'il n'a pas attaqué : on ne peut ni le viser ni l'attaquer.",
                                    "À la fin de ton tour, s'il te reste de l'énergie : +1 attaque et +1 PV (3 fois au plus).",
                                    "+1 attaque pour chaque autre Animone sur ton tapis.",
                                    "Quand la marée porte son type : +2 attaque (au lieu de +1), et il regagne 1 PV au début de ton tour."};
/* les effets des attaques spéciales (la 2e attaque d'une carte, qui coûte de l'énergie) */
enum { AE_AUCUN, AE_BRULURE, AE_POISON, AE_SOMMEIL, AE_DRAINE, AE_SOIN, AE_AFFAIBLIR, AE_RENFORT, AE_DOUBLE, AE_PERCER, AE_N };
static const char *AE_ID[AE_N] = {"", "brulure", "poison", "sommeil", "draine", "soin", "affaiblir", "renfort", "double", "percer"};
static const char *AE_NOM[AE_N] = {"", "brûlure", "poison", "sommeil", "draine", "soin", "affaiblit", "renforce", "2 cibles", "perce"};
/* les pouvoirs (passifs) : des rares et des légendaires */
enum { PO_AUCUN, PO_MENEUR, PO_GARDIEN, PO_GUERISSEUR, PO_SOURCE, PO_SAGE, PO_N };
static const char *PO_ID[PO_N] = {"", "meneur", "gardien", "guerisseur", "source", "sage"};
static const char *PO_NOM[PO_N] = {"", "Meneur", "Gardien", "Guérisseur", "Source", "Sage"};
static const char *PO_AIDE[PO_N] = {"", "+1 attaque à tes autres Animones du même type.", "Tes autres Animones subissent 1 dégât de moins.",
                                    "Au début de ton tour, tes autres Animones regagnent 1 PV.", "+1 énergie au début de ton tour.",
                                    "En arrivant, tu pioches 1 carte."};
typedef struct { char nom[24]; int cout, deg, effet, val; } AttD;
/* les effets : ceux des actions, puis ceux des objets, des pièges et des terrains (CE_SORTE : la sorte de carte de chaque effet) */
enum { CE_SOIN, CE_DEGATS, CE_DEGATS_TOUS, CE_SOIN_ANIMONES, CE_PIOCHE, CE_ATTAQUE, CE_BOUCLIER, CE_ECHANGE, CE_CAPTURE,
       CE_OB_PV, CE_OB_ATTAQUE, CE_OB_CAPE, CE_OB_PLUME, CE_OB_COURONNE,
       CE_PG_FILET, CE_PG_CONTRE, CE_PG_EMBUSCADE, CE_PG_MIROIR, CE_TERRAIN,
       /* les extensions */
       CE_ENDORMIR, CE_EMPOISONNER, CE_BRULER_TOUS, CE_GRANDIR, CE_ENERGIE, CE_PG_TOURBILLON, CE_METEO,
       /* le Cocon des Saisons (2026-12-23) : objets, terrains, météos, actions et pièges de plus */
       CE_OB_EPINES, CE_OB_REGENERE, CE_OB_LANTERNE, CE_OB_DOUDOU, CE_TE_SOIN, CE_TE_ABRI, CE_TE_SOURCE, CE_ME_SOIN, CE_ME_TEMPETE, CE_ME_ENERGIE,
       CE_GUERIR, CE_VOL_ENERGIE, CE_DISSIPER, CE_PG_BERCEUSE, CE_PG_VOLEUR, CE_N };
static const char *CE_ID[CE_N] = {"soin", "degats", "degats-tous", "soin-animones", "pioche", "attaque", "bouclier", "echange", "capture",
                                  "pv", "attaque", "cape", "plume", "couronne", "filet", "contre", "embuscade", "miroir", "terrain",
                                  "endormir", "empoisonner", "bruler-tous", "grandir", "energie", "tourbillon", "meteo",
                                  "epines", "regenere", "lanterne", "doudou", "terrain-soin", "terrain-abri", "terrain-source", "meteo-soin", "meteo-tempete", "meteo-energie",
                                  "guerir", "voler-energie", "dissiper", "berceuse", "voleur"};
static const int CE_SORTE[CE_N] = {CS_SORT, CS_SORT, CS_SORT, CS_SORT, CS_SORT, CS_SORT, CS_SORT, CS_SORT, CS_SORT,
                                   CS_OBJET, CS_OBJET, CS_OBJET, CS_OBJET, CS_OBJET, CS_PIEGE, CS_PIEGE, CS_PIEGE, CS_PIEGE, CS_TERRAIN,
                                   CS_SORT, CS_SORT, CS_SORT, CS_SORT, CS_SORT, CS_PIEGE, CS_METEO,
                                   CS_OBJET, CS_OBJET, CS_OBJET, CS_OBJET, CS_TERRAIN, CS_TERRAIN, CS_TERRAIN, CS_METEO, CS_METEO, CS_METEO,
                                   CS_SORT, CS_SORT, CS_SORT, CS_PIEGE, CS_PIEGE};
static int ceDefaut(int sorte) { for (int k = 0; k < CE_N; k++) if (CE_SORTE[k] == sorte) return k; return CE_SOIN; }

typedef struct { char id[32], nom[36], texte[140]; int ext, num, sorte, esp, type, cout, atq, pv, cap, effet, val, rarete, evoDe, coutEvo, malus, natt, pouvoir;
                 int vis;          /* 1 = la carte perso d'un ami, chargée pour un duel ou un échange (pas dans ma collection) */
                 AttD att[2]; } CarteD;
#define MAXCD 900
static CarteD CD[MAXCD]; static int ncd = 0, cdGen = -1;
#define MAXEXD 16
static struct { char id[20], nom[40], theme[200], meca[440]; int n, symbole, actif, maree[6], nmaree; Col coul; } EXD[MAXEXD];   /* maree : le cycle des types portés par la marée (édition Marées) */ static int nexd = 0;
/* les boosters : Standard, Élémentaire (les cartes d'un seul type), Premium ; brille : une carte brillante sur « brille » */
enum { BO_STANDARD, BO_ELEMENTAIRE, BO_PREMIUM, BO_N };
static const char *BO_ID[BO_N] = {"standard", "elementaire", "premium"};
static const char *BO_NOM[BO_N] = {"Standard", "Élémentaire", "Premium"};
static const char *BO_AIDE[BO_N] = {"5 cartes, dont au moins une rare.", "5 cartes d'un seul type, au choix.", "5 cartes : 3 rares au moins, plus de légendaires et de brillantes."};
static struct { int pv, main, deck, copies, energie, gain, poses, animones, decks, boosterPrix, boosterN, boPrix[BO_N], boN[BO_N], boActif[BO_N], brille, recompense; } DR =
    {20, 4, 20, 2, 7, 2, 1, 12, 5, 300, 5, {300, 450, 800}, {5, 5, 5}, {1, 1, 1}, 20, 50};
typedef struct { char carte[64], nom[40], sprite[32], texte[300], deck[400]; int niveau, champion, argent, x, y; } DresD;
#define MAXDD 64
static DresD DD[MAXDD]; static int ndd = 0;

/* la couleur d'une édition (« #e0a92a »), sinon une couleur selon son rang */
static Col dCouleurHex(const char *h, int e) {
    static const unsigned P[8] = {0xe0a92a, 0x6a5acd, 0x3f9a52, 0xe0612f, 0x2f6fb0, 0x8a97a8, 0xe85d9a, 0x4fa8f0};
    unsigned v = P[e & 7]; if (h && h[0] == '#' && strlen(h) == 7) v = (unsigned)strtoul(h + 1, NULL, 16);
    return HEX(v);
}
static int cdIdx(const char *id) { for (int i = 0; i < ncd; i++) if (!strcmp(CD[i].id, id)) return i; return -1; }
static int duelLireCarte(cJSON *it, int ext) {
    if (ncd >= MAXCD) return -1;
    CarteD *c = &CD[ncd]; memset(c, 0, sizeof *c); c->evoDe = -1;
    snprintf(c->id, sizeof c->id, "%s", jstr(it, "id", "")); if (!c->id[0] || cdIdx(c->id) >= 0) return -1;
    c->ext = ext; c->sorte = CS_ANIMONE;
    { const char *so = jstr(it, "sorte", "animone"); for (int k = 0; k < CS_N; k++) if (!strcmp(so, CS_ID[k])) c->sorte = k; }
    c->cout = (int)jnum(it, "cout", 1); if (c->cout < 0) c->cout = 0; if (c->cout > 9) c->cout = 9;
    const char *r = jstr(it, "rarete", "commune"); c->rarete = !strcmp(r, "legendaire") ? CR_LEGENDAIRE : !strcmp(r, "rare") ? CR_RARE : CR_COMMUNE;
    snprintf(c->texte, sizeof c->texte, "%s", jstr(it, "texte", ""));
    if (c->sorte == CS_ANIMONE) {
        c->esp = espIdx(jstr(it, "espece", c->id)); if (c->esp < 0) return -1;      /* un Animone qui n'est pas (encore) dans le contenu */
        snprintf(c->nom, sizeof c->nom, "%s", jstr(it, "nom", ESP[c->esp].nom));
        c->type = typeIdx(jstr(it, "type", "")); if (c->type < 0) c->type = ESP[c->esp].ntypes ? typeIdx(ESP[c->esp].types[0]) : 0;
        c->atq = (int)jnum(it, "attaque", 2); c->pv = (int)jnum(it, "pv", 2); if (c->atq < 0) c->atq = 0; if (c->pv < 1) c->pv = 1;
        const char *ca = jstr(it, "capacite", ""); for (int k = 1; k < CA_N; k++) if (!strcmp(ca, CA_ID[k])) c->cap = k;
        const char *po = jstr(it, "pouvoir", ""); for (int k = 1; k < PO_N; k++) if (!strcmp(po, PO_ID[k])) c->pouvoir = k;
        /* les attaques : la 1re est gratuite (ses dégâts : l'attaque de la carte), la 2e coûte de l'énergie et ajoute un effet */
        cJSON *at; cJSON_ArrayForEach(at, cJSON_GetObjectItem(it, "attaques")) if (c->natt < 2) {
            AttD *a = &c->att[c->natt]; memset(a, 0, sizeof *a);
            snprintf(a->nom, sizeof a->nom, "%s", jstr(at, "nom", "Attaque"));
            a->cout = (int)jnum(at, "cout", 0); if (a->cout < 0) a->cout = 0; if (a->cout > 9) a->cout = 9;
            a->deg = (int)jnum(at, "degats", 0); if (a->deg < 0) a->deg = 0; if (a->deg > 20) a->deg = 20;
            const char *ef = jstr(at, "effet", ""); for (int k = 1; k < AE_N; k++) if (!strcmp(ef, AE_ID[k])) a->effet = k;
            a->val = (int)jnum(at, "valeur", 1); if (a->val < 1) a->val = 1; if (a->val > 9) a->val = 9;
            if (c->natt == 0) { a->cout = 0; a->deg = 0; a->effet = 0; }          /* la 1re attaque est toujours gratuite */
            c->natt++; }
        if (!c->natt) { c->natt = 1; snprintf(c->att[0].nom, sizeof c->att[0].nom, "Charge"); }
        const char *ev = jstr(it, "evolueDe", ""); if (ev[0]) c->evoDe = espIdx(ev);
        c->coutEvo = (int)jnum(it, "coutEvo", c->cout > 2 ? c->cout - 2 : 1); if (c->coutEvo < 0) c->coutEvo = 0; if (c->coutEvo > c->cout) c->coutEvo = c->cout;
    } else {
        c->esp = -1; c->malus = -1; c->type = c->sorte == CS_TERRAIN || c->sorte == CS_METEO ? typeIdx(jstr(it, "type", "")) : -1;
        if ((c->sorte == CS_TERRAIN || c->sorte == CS_METEO) && c->type < 0) return -1;
        if (c->sorte == CS_METEO) c->malus = typeIdx(jstr(it, "malus", ""));
        snprintf(c->nom, sizeof c->nom, "%s", jstr(it, "nom", c->id));
        const char *e = jstr(it, "effet", ""); c->effet = ceDefaut(c->sorte);
        for (int k = 0; k < CE_N; k++) if (CE_SORTE[k] == c->sorte && !strcmp(e, CE_ID[k])) c->effet = k;
        c->val = (int)jnum(it, "valeur", 1); if (c->val < 1) c->val = 1;
    }
    return ncd++;
}
/* sans duel.json (NAS pas encore à jour) : une extension calculée à partir des Animones, comme tools/gen_cartes_duel.py */
static void duelParDefaut(void) {
    memset(&EXD[0], 0, sizeof EXD[0]); snprintf(EXD[0].id, sizeof EXD[0].id, "pack-1"); snprintf(EXD[0].nom, sizeof EXD[0].nom, "Origines"); EXD[0].actif = 1; nexd = 1;
    EXD[0].coul = dCouleurHex("", 0);
    int l[MAX_ESP], n = 0; for (int i = 0; i < NESP && n < 70; i++) if (ESP[i].ntypes) l[n++] = i;
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) {      /* du plus faible au plus fort */
        int fa = ESP[l[a]].pv + ESP[l[a]].atq + ESP[l[a]].def + ESP[l[a]].vit, fb = ESP[l[b]].pv + ESP[l[b]].atq + ESP[l[b]].def + ESP[l[b]].vit;
        if (fb < fa) { int t = l[a]; l[a] = l[b]; l[b] = t; } }
    for (int k = 0; k < n && ncd < MAXCD; k++) {
        Espece *e = &ESP[l[k]]; CarteD *c = &CD[ncd]; memset(c, 0, sizeof *c); float q = n > 1 ? k / (float)(n - 1) : 0; c->evoDe = -1;
        snprintf(c->id, sizeof c->id, "%s", e->id); snprintf(c->nom, sizeof c->nom, "%s", e->nom); c->esp = l[k]; c->type = typeIdx(e->types[0]);
        c->cout = q < 0.2f ? 1 : q < 0.45f ? 2 : q < 0.7f ? 3 : q < 0.88f ? 4 : 5;
        c->rarete = k >= n - n / 10 ? CR_LEGENDAIRE : k >= n - n * 35 / 100 ? CR_RARE : CR_COMMUNE;
        int b = 3 * c->cout + 1; float part = e->atq / (e->atq + (e->pv + e->def) / 2.f);
        c->atq = (int)(b * part + 0.5f); if (c->atq < 1) c->atq = 1; if (c->atq > b - 1) c->atq = b - 1; c->pv = b - c->atq; ncd++;
    }
    for (int c = 0; c < ncd; c++) for (int q = 0; q < ncd; q++)                 /* les évolutions dont la forme de base a aussi sa carte */
        if (!strcmp(ESP[CD[q].esp].evoVers, ESP[CD[c].esp].id)) { CD[c].evoDe = CD[q].esp; CD[c].coutEvo = CD[c].cout > 2 ? CD[c].cout - 2 : 1; break; }
    static const struct { const char *id, *nom, *texte; int sorte, cout, effet, val, rar; } S[] = {
        {"sort-baie-de-soin", "Baie de soin", "Tu regagnes 4 PV.", CS_SORT, 1, CE_SOIN, 4, CR_COMMUNE},
        {"sort-petit-eclair", "Petit éclair", "2 dégâts à l'Animone adverse de ton choix (sinon à l'adversaire).", CS_SORT, 1, CE_DEGATS, 2, CR_COMMUNE},
        {"sort-carte-au-tresor", "Repli", "Tu pioches 2 cartes.", CS_SORT, 2, CE_PIOCHE, 2, CR_COMMUNE},
        {"sort-echange", "Échange", "Une de tes Animones revient dans ta main, toute soignée.", CS_SORT, 1, CE_ECHANGE, 1, CR_COMMUNE},
        {"sort-capture", "Capture", "Vole une Animone adverse qui a 3 PV ou moins.", CS_SORT, 4, CE_CAPTURE, 3, CR_RARE},
        {"sort-tempete", "Tempête", "3 dégâts à toutes les Animones adverses.", CS_SORT, 5, CE_DEGATS_TOUS, 3, CR_LEGENDAIRE},
        {"objet-griffe", "Griffe", "+2 attaque à l'Animone qui la porte.", CS_OBJET, 2, CE_OB_ATTAQUE, 2, CR_COMMUNE},
        {"objet-baie-geante", "Baie géante", "+3 PV à l'Animone qui la porte.", CS_OBJET, 1, CE_OB_PV, 3, CR_COMMUNE},
        {"objet-cape", "Cape", "L'Animone esquive la prochaine attaque.", CS_OBJET, 2, CE_OB_CAPE, 1, CR_COMMUNE},
        {"piege-filet", "Filet", "Bloque la prochaine attaque de l'adversaire.", CS_PIEGE, 2, CE_PG_FILET, 1, CR_COMMUNE},
        {"piege-embuscade", "Embuscade", "La prochaine Animone que pose l'adversaire perd 2 PV.", CS_PIEGE, 1, CE_PG_EMBUSCADE, 2, CR_COMMUNE},
        {"piege-miroir", "Miroir", "La prochaine attaque adverse se retourne contre l'attaquant.", CS_PIEGE, 3, CE_PG_MIROIR, 1, CR_RARE}};
    for (int k = 0; k < (int)(sizeof S / sizeof S[0]) && ncd < MAXCD; k++) { CarteD *c = &CD[ncd++]; memset(c, 0, sizeof *c); c->sorte = S[k].sorte; c->esp = c->type = c->evoDe = -1;
        snprintf(c->id, sizeof c->id, "%s", S[k].id); snprintf(c->nom, sizeof c->nom, "%s", S[k].nom); snprintf(c->texte, sizeof c->texte, "%s", S[k].texte);
        c->cout = S[k].cout; c->effet = S[k].effet; c->val = S[k].val; c->rarete = S[k].rar; }
    for (int t = 0; t < NTYPES && t < 9 && ncd < MAXCD; t++) { CarteD *c = &CD[ncd++]; memset(c, 0, sizeof *c); c->sorte = CS_TERRAIN; c->esp = c->evoDe = -1; c->type = t;
        snprintf(c->id, sizeof c->id, "terrain-%s", TYPES[t].id); snprintf(c->nom, sizeof c->nom, "Terrain %s", TYPES[t].nom);
        snprintf(c->texte, sizeof c->texte, "+1 attaque à tes Animones %s.", TYPES[t].nom); c->cout = 1; c->effet = CE_TERRAIN; c->val = 1; }
    for (int c = 0; c < ncd; c++) { CD[c].num = c + 1; if (CD[c].sorte == CS_ANIMONE) { CD[c].natt = 1; snprintf(CD[c].att[0].nom, sizeof CD[c].att[0].nom, "Charge"); } }
    EXD[0].n = ncd;
}
/* les éditions actives (vendues, données en récompense, jouées par les joueurs de cartes) ; « vues » : actives, ou dont on a des cartes */
static int cdPossede(const char *id); static int cdDifferentes(int ext);
static int dExtListe(int vues, int *l) { int n = 0; for (int e = 0; e < nexd; e++) if (EXD[e].actif || (vues && cdDifferentes(e) > 0)) l[n++] = e; return n; }
static int dExtActive(int e) { return e >= 0 && e < nexd && EXD[e].actif; }
static int dDerniereActive(void) { for (int e = nexd - 1; e >= 0; e--) if (EXD[e].actif) return e; return nexd - 1; }
static int dSortesActives(int *l) { int n = 0; for (int k = 0; k < BO_N; k++) if (DR.boActif[k]) l[n++] = k; return n; }
typedef Habitant MObj;      /* un joueur de cartes du monde : un habitant de la carte 3D (cartes.h) */
static int duelNbBoosters(void); static void duelBoosterInfo(int e, char *nom, size_t n, int *prix); static void duelBooster(int ext, int retour); static void duelMagasin(int retour);
static void cpCharger(void); static cJSON *cpDef(const char *id); static int cpVisiteur(cJSON *def); static void cpImporter(cJSON *def);
static void draftDuelDecks(void); static void draftApresDuel(void); static void ligueApresVictoire(void); static void ligueMaitreAjouter(void); static int ligueAccepte(MObj *o);
static int ligueUpdate(void); static void ligueDraw(void); static int draftUpdate(float dt); static void draftDraw(void); static void draftOuvrir(void);
static void routeDuelDecks(void); static void routeDebutDuel(void); static int routeRemelanger(void); static void routeApresDuel(void); static void routeDirectRate(void);
static void duelCharger(void) {
    if (cdGen == contenuGen) { cpCharger(); return; }
    cdGen = contenuGen; ncd = nexd = ndd = 0;
    DR.pv = 20; DR.main = 4; DR.deck = 20; DR.copies = 2; DR.energie = 7; DR.gain = 2; DR.poses = 1; DR.animones = 12; DR.boosterPrix = 300; DR.boosterN = 5;
    DR.boPrix[0] = 300; DR.boPrix[1] = 450; DR.boPrix[2] = 800; DR.boN[0] = DR.boN[1] = DR.boN[2] = 5; DR.brille = 20; DR.recompense = 50;
    cJSON *j = lireJSON("duel.json"); cJSON *it, *c;
    if (j) {
        cJSON *r = cJSON_GetObjectItem(j, "regles");
        DR.pv = (int)jnum(r, "pv", 20); DR.main = (int)jnum(r, "main", 4); DR.deck = (int)jnum(r, "deck", 20);
        DR.copies = (int)jnum(r, "copies", 2); DR.energie = (int)jnum(r, "energieMax", 7); DR.gain = (int)jnum(r, "energieTour", 2);
        DR.poses = (int)jnum(r, "posesParTour", 1); DR.animones = (int)jnum(r, "animonesMax", 12);
        DR.decks = (int)jnum(r, "decks", 5); if (DR.decks < 1) DR.decks = 1; if (DR.decks > 10) DR.decks = 10;
        if (DR.gain < 1) DR.gain = 1; if (DR.gain > 9) DR.gain = 9; if (DR.poses < 1) DR.poses = 1; if (DR.poses > 3) DR.poses = 3;
        if (DR.pv < 1) DR.pv = 1; if (DR.main < 1) DR.main = 1; if (DR.main > 8) DR.main = 8; if (DR.deck < 8) DR.deck = 8; if (DR.deck > 40) DR.deck = 40;
        if (DR.copies < 1) DR.copies = 1; if (DR.copies > 4) DR.copies = 4; if (DR.energie < 1) DR.energie = 1; if (DR.energie > 9) DR.energie = 9;
        if (DR.animones > DR.deck) DR.animones = DR.deck; if (DR.animones < 4) DR.animones = 4;
        cJSON *b = cJSON_GetObjectItem(j, "booster");
        DR.boosterPrix = (int)jnum(b, "prix", 300); DR.boosterN = (int)jnum(b, "cartes", 5); if (DR.boosterN < 1) DR.boosterN = 1; if (DR.boosterN > 8) DR.boosterN = 8;
        /* « boosters » : { "standard": {prix, cartes}, "elementaire": {...}, "premium": {...}, "brillante": 20, "recompense": 50 } */
        cJSON *bs = cJSON_GetObjectItem(j, "boosters"); static const int PX[BO_N] = {300, 450, 800};
        for (int k = 0; k < BO_N; k++) { cJSON *o = cJSON_GetObjectItem(bs, BO_ID[k]);
            DR.boPrix[k] = (int)jnum(o, "prix", k == BO_STANDARD ? DR.boosterPrix : PX[k] * DR.boosterPrix / 300);
            DR.boN[k] = (int)jnum(o, "cartes", DR.boosterN); if (DR.boN[k] < 3) DR.boN[k] = 3; if (DR.boN[k] > 8) DR.boN[k] = 8;
            DR.boActif[k] = !cJSON_IsFalse(cJSON_GetObjectItem(o, "actif")); }       /* « actif » : false = pas vendu (atelier) */
        DR.boosterPrix = DR.boPrix[BO_STANDARD]; DR.boosterN = DR.boN[BO_STANDARD];
        DR.brille = (int)jnum(bs, "brillante", 20); if (DR.brille < 2) DR.brille = 2;
        DR.recompense = (int)jnum(bs, "recompense", 50); if (DR.recompense < 0) DR.recompense = 0;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "extensions")) if (nexd < MAXEXD) {
            int e = nexd; snprintf(EXD[e].id, sizeof EXD[e].id, "%s", jstr(it, "id", "pack")); snprintf(EXD[e].nom, sizeof EXD[e].nom, "%s", jstr(it, "nom", EXD[e].id));
            snprintf(EXD[e].theme, sizeof EXD[e].theme, "%s", jstr(it, "theme", "")); snprintf(EXD[e].meca, sizeof EXD[e].meca, "%s", jstr(it, "mecanique", ""));
            EXD[e].symbole = (int)jnum(it, "symbole", e); EXD[e].actif = !cJSON_IsFalse(cJSON_GetObjectItem(it, "active"));   /* false : édition retirée (atelier) */ EXD[e].coul = dCouleurHex(jstr(it, "couleur", ""), e);
            EXD[e].nmaree = 0; { cJSON *mt; cJSON_ArrayForEach(mt, cJSON_GetObjectItem(it, "maree")) if (cJSON_IsString(mt) && EXD[e].nmaree < 6) { int t = typeIdx(mt->valuestring); if (t >= 0) EXD[e].maree[EXD[e].nmaree++] = t; } }
            int avant = ncd; cJSON_ArrayForEach(c, cJSON_GetObjectItem(it, "cartes")) { int k = duelLireCarte(c, e); if (k >= 0) CD[k].num = ncd - avant; }
            EXD[e].n = ncd - avant; if (EXD[e].n) nexd++; }
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "dresseurs")) if (ndd < MAXDD) {
            DresD *d = &DD[ndd]; memset(d, 0, sizeof *d);
            snprintf(d->carte, sizeof d->carte, "%s", jstr(it, "carte", "")); if (!d->carte[0]) continue;
            snprintf(d->nom, sizeof d->nom, "%s", jstr(it, "nom", "Joueur de cartes")); snprintf(d->sprite, sizeof d->sprite, "%s", jstr(it, "sprite", "garcon"));
            snprintf(d->texte, sizeof d->texte, "%s", jstr(it, "texte", "Un petit duel de cartes ?"));
            d->niveau = (int)jnum(it, "niveau", 1); if (d->niveau < 1) d->niveau = 1; if (d->niveau > 5) d->niveau = 5;
            d->champion = cJSON_IsTrue(cJSON_GetObjectItem(it, "champion")); d->argent = (int)jnum(it, "argent", 60 * d->niveau);
            d->x = (int)jnum(it, "x", -1); d->y = (int)jnum(it, "y", -1);
            cJSON *dk = cJSON_GetObjectItem(it, "deck"); int l = 0;
            cJSON_ArrayForEach(c, dk) if (cJSON_IsString(c)) l += snprintf(d->deck + l, sizeof d->deck - (size_t)l, "%s%s", l ? "," : "", c->valuestring);
            if (l >= (int)sizeof d->deck) d->deck[sizeof d->deck - 1] = 0;
            ndd++; }
        cJSON_Delete(j);
    }
    if (!ncd) duelParDefaut();
    cpCharger();                          /* les cartes de mes Animones (route.h) */
}

/* ---------------------------------------------------------------- la collection (dans la partie) */
static int cdPossede(const char *id) { for (int i = 0; i < P.ncartes; i++) if (!strcmp(P.cartes[i].id, id)) return P.cartes[i].n; return 0; }
/* ajouter n cartes à la collection (brille : dont n brillantes) */
static void cdAjouterB(const char *id, int n, int brille) {
    for (int i = 0; i < P.ncartes; i++) if (!strcmp(P.cartes[i].id, id)) { P.cartes[i].n += n; if (P.cartes[i].n > 99) P.cartes[i].n = 99;
        P.cartes[i].b += brille; if (P.cartes[i].b > P.cartes[i].n) P.cartes[i].b = P.cartes[i].n; return; }
    if (P.ncartes >= MAXCARTES || n <= 0) return;
    snprintf(P.cartes[P.ncartes].id, sizeof P.cartes[0].id, "%s", id); P.cartes[P.ncartes].var = P.cartes[P.ncartes].vc = 0; P.cartes[P.ncartes].n = n > 99 ? 99 : n; P.cartes[P.ncartes++].b = brille > n ? n : brille;
}
static void cdAjouter(const char *id, int n) { cdAjouterB(id, n, 0); }
static int cdBrillantes(const char *id) { for (int i = 0; i < P.ncartes; i++) if (!strcmp(P.cartes[i].id, id)) return P.cartes[i].b; return 0; }
/* enlever une carte (un échange) ; brille : une brillante */
static void cdEnlever(const char *id, int brille) {
    for (int i = 0; i < P.ncartes; i++) if (!strcmp(P.cartes[i].id, id)) { if (P.cartes[i].n <= 0) return; P.cartes[i].n--;
        if (brille && P.cartes[i].b > 0) P.cartes[i].b--; if (P.cartes[i].b > P.cartes[i].n) P.cartes[i].b = P.cartes[i].n;
        if (!P.cartes[i].n) { P.cartes[i] = P.cartes[--P.ncartes]; } return; }
}
static int cdDansDeck(const char *id) { int n = 0; for (int i = 0; i < P.ndeck; i++) if (!strcmp(P.deck[i], id)) n++; return n; }
static int cdDifferentes(int ext) { int n = 0; for (int i = 0; i < ncd; i++) if ((ext < 0 || CD[i].ext == ext) && cdPossede(CD[i].id)) n++; return n; }
static int cdTotalExt(int ext) { int n = 0; for (int i = 0; i < ncd; i++) if ((ext < 0 || CD[i].ext == ext) && !CD[i].vis) n++; return n; }
static int cdDeckAnimones(void) { int n = 0; for (int i = 0; i < P.ndeck; i++) { int c = cdIdx(P.deck[i]); if (c >= 0 && CD[c].sorte == CS_ANIMONE) n++; } return n; }
/* le deck du joueur sans les cartes qu'il n'a plus (contenu modifié), ni les Animones en trop */
static void deckNettoyer(void) {
    int k = 0, an = 0;
    for (int i = 0; i < P.ndeck; i++) { int c = cdIdx(P.deck[i]); if (c < 0) continue;
        int deja = 0; for (int q = 0; q < k; q++) if (!strcmp(P.deck[q], P.deck[i])) deja++;
        if (deja >= cdPossede(P.deck[i]) || deja >= DR.copies) continue;
        if (CD[c].sorte == CS_ANIMONE) { if (an >= DR.animones) continue; an++; }
        if (k != i) memcpy(P.deck[k], P.deck[i], sizeof P.deck[0]); k++; }
    P.ndeck = k > DR.deck ? DR.deck : k;
}
/* la « valeur » d'une carte pour construire un deck tout seul */
static float cdValeur(int c) {
    const CarteD *d = &CD[c]; float v;
    if (d->sorte == CS_ANIMONE) v = (d->atq * 1.1f + d->pv + (d->cap ? 1.2f : 0)) / (d->cout + 1.5f) + (d->evoDe >= 0 ? 0.25f : 0);
    else if (d->sorte == CS_TERRAIN) v = 1.1f;
    else v = 1.0f + d->val * 0.25f / (d->cout + 1) + (d->effet == CE_CAPTURE || d->effet == CE_PG_MIROIR || d->effet == CE_OB_COURONNE ? 0.4f : 0);
    return v + d->rarete * 0.15f;
}
/* complète le deck avec les meilleures cartes de la collection (garde ce qui y est déjà) : 12 Animones au plus, le reste en autres cartes */
static int dDeckType = -1;               /* un deck proposé pour ce type (duel_plus.h) ; -1 : les meilleures cartes */
static void deckAuto(int vider) {
    duelCharger(); if (vider) P.ndeck = 0; deckNettoyer();
    int types[MAX_TYPES] = {0};                       /* les terrains suivent les types des Animones du deck */
    while (P.ndeck < DR.deck) {
        int best = -1; float bv = -99;
        int chers = 0, an = 0, autres[CS_N] = {0};
        for (int t = 0; t < MAX_TYPES; t++) types[t] = 0;
        for (int i = 0; i < P.ndeck; i++) { int c = cdIdx(P.deck[i]); if (c < 0) continue; if (CD[c].cout >= 4) chers++;
            if (CD[c].sorte == CS_ANIMONE) { an++; if (CD[c].type >= 0 && CD[c].type < MAX_TYPES) types[CD[c].type]++; } else autres[CD[c].sorte]++; }
        for (int c = 0; c < ncd; c++) {
            const CarteD *d = &CD[c];
            int n = cdDansDeck(d->id); if (n >= cdPossede(d->id) || n >= DR.copies) continue;
            if (d->sorte == CS_ANIMONE && an >= DR.animones) continue;
            float v = cdValeur(c) - n * 0.05f;
            if (d->cout >= 4 && chers >= DR.deck * 3 / 10) v -= 2;                  /* pas trop de cartes chères */
            if (d->sorte == CS_ANIMONE) {
                v += 0.6f + (dDeckType >= 0 && d->type == dDeckType ? 1.4f : 0);     /* d'abord les Animones */
                if (d->evoDe >= 0) for (int i = 0; i < P.ndeck; i++) { int q = cdIdx(P.deck[i]); if (q >= 0 && CD[q].esp == d->evoDe) { v += 0.5f; break; } }
            } else if (d->sorte == CS_TERRAIN) { if (autres[CS_TERRAIN] >= 2 || d->type < 0 || types[d->type] < 3) continue; v += types[d->type] * 0.1f; }
            else if (autres[d->sorte] >= 4) v -= 0.6f;                              /* de tout un peu */
            if (v > bv) { bv = v; best = c; } }
        if (best < 0) break;
        snprintf(P.deck[P.ndeck++], sizeof P.deck[0], "%s", CD[best].id);
    }
}
/* les autres cartes du deck de départ : 2 actions, 1 objet, 1 piège (deux exemplaires de chaque) */
static void duelDepartAutres(void) {
    static const char *L[] = {"sort-baie-de-soin", "sort-petit-eclair", "objet-griffe", "piege-filet"};
    for (int k = 0; k < 4; k++) if (cdIdx(L[k]) >= 0) cdAjouter(L[k], 2);
    int n = 0; for (int c = 0; c < ncd && n < 4; c++) if (CD[c].sorte != CS_ANIMONE && CD[c].sorte != CS_TERRAIN && CD[c].rarete == CR_COMMUNE && CD[c].cout <= 2 && !cdPossede(CD[c].id)) {
        int deja = 0; for (int k = 0; k < 4; k++) if (cdIdx(L[k]) >= 0) deja++; if (deja + n >= 4) break; cdAjouter(CD[c].id, 2); n++; }
}
/* le premier deck : 20 cartes faciles, avec les types des Animones de l'équipe d'abord.
   Une collection d'avant les objets, pièges et terrains (« duel-v2 ») reçoit les autres cartes du deck de départ. */
static int duelDeckDepart(void) {
    duelCharger();
    if (P.ncartes) { if (!hasDrap("duel-v2")) { setDrap("duel-v2"); duelDepartAutres(); deckAuto(1); } return 0; }
    setDrap("duel-v2");
    /* 6 Animones communs (coût 1 à 3), deux exemplaires de chaque : ceux des types de l'équipe d'abord, puis les meilleurs */
    int nAn = DR.animones / 2; if (nAn > 6) nAn = 6;
    for (int pris = 0; pris < nAn; pris++) {
        int best = -1; float bv = -99;
        for (int c = 0; c < ncd; c++) { CarteD *d = &CD[c];
            if (d->sorte != CS_ANIMONE || d->rarete != CR_COMMUNE || d->cout > 3 || cdPossede(d->id)) continue;
            float v = cdValeur(c) + (d->cout >= 2 ? 0.3f : 0);
            for (int k = 0; k < P.n; k++) { int e = P.equipe[k].esp; if (e >= 0 && e < NESP && ESP[e].ntypes && typeIdx(ESP[e].types[0]) == d->type) v += 0.4f; }
            int memeCout = 0; for (int i = 0; i < P.ncartes; i++) { int q = cdIdx(P.cartes[i].id); if (q >= 0 && CD[q].cout == d->cout) memeCout++; }
            v -= memeCout * 0.15f;                                     /* une bonne courbe : des coûts variés */
            if (v > bv) { bv = v; best = c; } }
        if (best < 0) break;
        cdAjouter(CD[best].id, 2); }
    duelDepartAutres();
    deckAuto(1); return 1;
}
/* une carte au hasard d'une rareté (ext < 0 : toutes les extensions) ; pasEncore : de préférence une qu'on n'a pas */
static int cdHasardType(int ext, int rarete, int pasEncore, int type) {
    int l[MAXCD], n = 0;
    for (int pass = 0; pass < 2 && !n; pass++) for (int c = 0; c < ncd; c++)
        if ((ext < 0 ? dExtActive(CD[c].ext) : CD[c].ext == ext) && (type < 0 || CD[c].type == type) && CD[c].rarete == rarete && (pass || !pasEncore || !cdPossede(CD[c].id))) l[n++] = c;
    if (!n) for (int c = 0; c < ncd; c++) if ((ext < 0 ? dExtActive(CD[c].ext) : CD[c].ext == ext) && (type < 0 || CD[c].type == type) && CD[c].rarete <= rarete) l[n++] = c;
    if (!n) for (int c = 0; c < ncd; c++) if ((ext < 0 || CD[c].ext == ext) && !CD[c].vis) l[n++] = c;
    return n ? l[rand() % n] : -1;
}
static int cdHasard(int ext, int rarete, int pasEncore) { return cdHasardType(ext, rarete, pasEncore, -1); }
/* la première fois qu'on attrape un Animone : sa carte (ou une carte rare au hasard s'il n'en a pas) ; renvoie son nom */
static const char *duelPremiereCapture(const char *esp) {
    duelCharger(); if (!ncd) return NULL;
    static char nom[80];
    int c = cdIdx(esp); if (c < 0 || CD[c].sorte != CS_ANIMONE) c = cdHasard(-1, CR_RARE, 1);
    if (c < 0) return NULL;
    cdAjouter(CD[c].id, 1); snprintf(nom, sizeof nom, "%s (%s)", CD[c].nom, RAR_NOM[CD[c].rarete]); return nom;
}

/* ---------------------------------------------------------------- une partie */
#define D_PL 3
/* une Animone posée. brule : tours de brûlure qui restent ; poison : empoisonnée ; dort : tours où elle n'attaque pas ;
   bloque : elle dort ce tour-ci ; croit / batt : bonus déjà gagnés (Croissance, Batterie) ; plonge : sous l'eau (Plongée) */
typedef struct { int c, atq, pv, max, bouclier, pret, aAttaque, objet, tours, brule, poison, dort, bloque, croit, batt, plonge; float coup, choc, arrive; } PoseD;
typedef struct { int pv, energie, deck[48], ndeck, main[10], nmain, piege, terrain, poses; PoseD pl[D_PL]; float choc, piegeT; } Camp;
enum { DM_HUB, DM_DECK, DM_JEU, DM_FIN, DM_BOOSTER, DM_REGLES, DM_MAGASIN, DM_CLASSEUR, DM_EDITIONS, DM_AMIS, DM_TROC, DM_ATTENTE, DM_LIGUE, DM_DRAFT,
       DM_STOCK, DM_DEFIS, DM_CONSEILS, DM_DEPARTS, DM_CHOISIR, DM_CLASSE, DM_BOURSE };      /* duel_plus.h, duel_club.h */
typedef struct { float x, y, t; char s[24]; Col c; } DPop;
static struct {
    int mode, retour;                       /* retour : le sub où revenir en quittant (SUB_NONE, SUB_MENU, SUB_BOUTIQUE) */
    int hubSel;
    /* le duel */
    Camp J[2]; int tour, num, fini, gagnant, sel, zone, cur, aDecide, meteo; float iaT, debutT, banT; char ban[80];
    int mareeN, mareeT[6];                  /* la marée (édition Marées) : le cycle des types qu'elle porte, un par tour ; 0 = pas de marée */
    int choixAtt, choixSel;                 /* le choix de l'attaque (place, ou -1) quand une Animone en a deux */
    int defiJour;                           /* le défi du jour : un deck imposé, un booster à gagner */
    int route;                              /* un duel de la Route des Cartes ou du scellé (route.h) */
    int draft, ddIdx;                       /* un duel du draft entre amis ; le joueur de cartes affronté (DD, ou le Grand Maître) : duel_ligue.h */
    /* le duel contre un joueur (via le NAS) : chacun envoie ses actions, l'autre les rejoue à l'identique */
    int enLigne, hote, netEnvoi, netVu, netMaj; float netT; char netId[20];
    char nom[40], sprite[32], cle[96]; int niveau, champion, argent, entrainement;
    int gainPieces, gainCarte, premiere, amiSel; char gainTxt[160];
    int revele, reveleCote; float reveleT;  /* le piège qui vient de se déclencher (montré en grand un instant) */
    DPop pop[16];
    /* le deck */
    int page, gsel, detail, dsel, ext;
    int dz, fsel, fpop, fpSel, bsel, dlSel, dlHaut;     /* la zone choisie à la manette, le filtre, sa fenêtre de choix (+1), le bouton, la ligne du deck */
    int fSorte, fCout, fType, fCartes; float dlGl, viderT; /* les filtres (0 : tout) ; le glissé de la liste ; « Vider » armé à ce moment */
    /* le booster */
    int bo[8], bn, boNouv[8], boBrille[8], boRet[8], boPhase, boSorte, boExt; float boT, boOuvT;
    /* le magasin de boosters, le classeur, les éditions */
    int magExt, magSel, magType, magChoixType, classExt, classPage, boDepuisMag; float boFlipT[8];
    /* l'échange de cartes */
    int trSel, trPage, trValide, trSien, trSienB, trValideSien; float trRenvoi; char trSienV[260];
    int special, specialVoulu;              /* un duel du Club des Cartes (1), classé (2), de la coupe (3) : duel_club.h ; « voulu » : pour le duel qui va commencer */
    int fRare, boVar[8];                    /* le filtre « Rareté » ; les variantes rares du booster ouvert */
} DU;
static char dRecompTxt[200]; static float dRecompT = 0;          /* une édition complète : le message de la récompense */
/* le hasard du duel : à part, pour qu'un duel en ligne se joue à l'identique chez les deux joueurs */
static uint32_t dGraine = 1;
static int dRand(int n) { dGraine = dGraine * 1103515245u + 12345u; return n > 0 ? (int)((dGraine >> 8) % (unsigned)n) : 0; }
/* les cartes en 3D (duel3d.h) : la carte posée, l'attaque montrée, le tapis ; les boosters gardés, les défis, le club… (duel_plus.h, duel_club.h) */
static int dVarCarte = 0, dSansImage = 0;                /* pour dessinCarteEx : la variante rare à montrer ; sans l'image de l'Animone (il est debout en 3D) */
static void d3Entree(int s, int i, int c); static void d3Attaque(int s, int i, int k, int n, float mult, int bloque, int piege); static int d3Maj(float dt); static void d3Fin(void); static void d3Avancer(float dt);
static void d3Plateau(void); static void d3SceneDessiner(void); static void d3TapisAvant(void); static int d3Debout(int s, int i); static void dVarianteCadre(int v, float x, float y, float w, float h, float alpha);
static int dStyleDe(int s, int c); static int cdStyle(const char *id); static int cdVariantes(const char *id); static void cdVarianteDonner(const char *id, int v); static void cdVarianteOter(const char *id, int v); static int dVarianteTirer(int c, int premium);
static void defiEvent(const char *quoi, int n); static void d3Vitrine(int c, int va); static void duel3dCharger(void);
static int dStockUpdate(void); static void dStockDraw(void); static void dStockOuvrir(void); static int boostersGardes(void); static void boostersGagner(int n);
static int dDefisUpdate(void); static void dDefisDraw(void); static int defisReussis(void); static int dConseilsUpdate(void); static void dConseilsDraw(void); static int dDepartsUpdate(void); static void dDepartsDraw(void);
static int dPickUpdate(void); static void dPickDraw(void); static int dAlbumDetailUpdate(void); static void dAlbumDetailDraw(void); static void albumVerif(void); static void albumBandeau(void);
static void dTexteFit(const char *s, float x, float y, float size, float maxW, Col c, int align, float contour);;
static int classeUpdate(float dt); static void classeDraw(void); static void classeOuvrir(int coupe); static void classeApres(void); static int classeHub(int coupe, char *b, size_t n); static void classeRatee(void);
static int bourseUpdate(void); static void bourseDraw(void); static void bourseOuvrir(void); static void clubApres(void); static int d3NbDefis(void); static int cdVariantesTexte(const char *id, char *b, size_t n); static void cdVariantesRecevoir(const char *id, const char *l); static int d3BelleCarte(int c, int va); static int d3Chance(void); static void dStylesVider(void); static void dStylesLire(cJSON *o); static cJSON *dStylesTexte(void); static int cdRang(const char *id); static void scelleOuvrir(void);
static void duelPop(float x, float y, const char *s, Col c) {
    for (int i = 0; i < 16; i++) if (DU.pop[i].t <= 0) { DU.pop[i].x = x; DU.pop[i].y = y; DU.pop[i].t = 1.2f; snprintf(DU.pop[i].s, sizeof DU.pop[i].s, "%s", s); DU.pop[i].c = c; return; }
}
/* un bruitage du duel (contenu/sons/duel-*.wav sur le NAS), sinon celui que le jeu fabrique */
#define DSON(k, repli) do { if (!sonPerso(k)) { repli; } } while (0)
static void duelBan(const char *s) { snprintf(DU.ban, sizeof DU.ban, "%s", s); DU.banT = 1.6f; }
/* où sont les choses (en coordonnées logiques) */
#define DCW 150
#define DCH 188
static float dLaneX(int i) { return W / 2.f + (i - 1) * 178.f; }
static float dLaneY(int side) { return side ? 88.f : 300.f; }                 /* le haut de la carte posée (1 : en face) */
static float dMainX(int k, int n) { float pas = n > 1 ? fminf(150.f, (W - 600.f) / (n - 1)) : 0; return W / 2.f - pas * (n - 1) / 2.f + k * pas; }
#define D_MAIN_Y 520.f
static void dFinRect(float *x, float *y, float *w, float *h) { *x = W - 250; *y = 400; *w = 220; *h = 90; }
/* le terrain et le piège d'un camp : entre son panneau et ses places */
static float dCoinX(void) { return (250 + dLaneX(0) - DCW / 2.f) / 2.f; }

static float dMult(int ta, int td) {
    if (ta < 0 || td < 0 || ta >= MAX_TYPES || td >= MAX_TYPES) return 1;
    float m = TABLE[ta][td]; return m > 1.01f ? 2 : m < 0.99f ? 0.5f : 1;
}
/* l'attaque du moment : celle de la carte, des objets et des sorts, plus le terrain */
/* l'attaque du moment : celle de la carte, des objets et des sorts, plus le terrain, la météo, la Fureur, l'Harmonie et les Meneurs */
/* le type que porte la marée ce tour-ci (-1 : pas de marée) : il change à chaque tour, pareil chez les deux joueurs */
static int dMaree(void) { return DU.mareeN > 0 ? DU.mareeT[(DU.num > 0 ? DU.num - 1 : 0) % DU.mareeN] : -1; }
static int dAtq(int s, int i) {
    const PoseD *p = &DU.J[s].pl[i]; if (p->c < 0) return 0;
    const CarteD *d = &CD[p->c]; int t = DU.J[s].terrain, a = p->atq;
    if (d->type >= 0 && d->type == dMaree()) a += d->cap == CA_MAREE ? 2 : 1;
    if (t >= 0 && CD[t].effet == CE_TERRAIN && CD[t].type == d->type) a += CD[t].val;
    if (DU.meteo >= 0 && CD[DU.meteo].effet == CE_METEO) { if (CD[DU.meteo].type == d->type) a += CD[DU.meteo].val; else if (CD[DU.meteo].malus == d->type) a -= 1; }
    if (d->cap == CA_FUREUR && p->pv * 2 <= p->max) a += 3;
    for (int q = 0; q < D_PL; q++) { const PoseD *o = &DU.J[s].pl[q]; if (q == i || o->c < 0) continue;
        if (d->cap == CA_HARMONIE) a++;                                  /* la fête : toutes les Animones ensemble */
        if (CD[o->c].type == d->type && CD[o->c].pouvoir == PO_MENEUR) a++; }
    return a < 0 ? 0 : a;
}
/* l'Animone (s, i) est-elle là pour l'adversaire ? (sous l'eau : non) */
static int dVisible(int s, int i) { const PoseD *p = &DU.J[s].pl[i]; return p->c >= 0 && !p->plonge; }
/* les dégâts que ferait l'Animone (s, i) en attaquant maintenant ; *mult : x2, x½ ou 1 ; *bloque : un bouclier les arrête */
static int dGardien(int s, int i) { for (int q = 0; q < D_PL; q++) if (q != i && DU.J[s].pl[q].c >= 0 && CD[DU.J[s].pl[q].c].pouvoir == PO_GARDIEN) return 1; return 0; }
/* un terrain « abri » : les Animones de son type y perdent moins (1 dégât au moins) */
static int dTerrainPour(int s, int i, int effet) { int t = DU.J[s].terrain, c = DU.J[s].pl[i].c; return t >= 0 && c >= 0 && CD[t].effet == effet && CD[t].type == CD[c].type ? CD[t].val : 0; }
static int dAbri(int s, int i, int n) { int v = dTerrainPour(s, i, CE_TE_ABRI); return n > 1 && v > 0 ? (n - v < 1 ? 1 : n - v) : n; }
static int dDegatsAvec(int s, int i, int k, float *mult, int *bloque) {
    const PoseD *a = &DU.J[s].pl[i], *d = &DU.J[1 - s].pl[i]; int n = dAtq(s, i); float m = 1;
    const AttD *at = a->c >= 0 && k > 0 && k < CD[a->c].natt ? &CD[a->c].att[k] : NULL;
    if (at) n += at->deg;
    int face = dVisible(1 - s, i);
    if (a->c >= 0 && face) { m = dMult(CD[a->c].type, CD[d->c].type); n = m > 1 ? n * 2 : m < 1 ? (n + 1) / 2 : n;
        if (n > 1 && dGardien(1 - s, i)) n--;
        n = dAbri(1 - s, i, n); }
    if (mult) *mult = m; if (bloque) *bloque = a->c >= 0 && face && d->bouclier && !(at && at->effet == AE_PERCER);
    return n;
}
static int dDegatsPrevus(int s, int i, float *mult, int *bloque) { return dDegatsAvec(s, i, 0, mult, bloque); }
static void dPioche(int s) {
    Camp *c = &DU.J[s];
    if (!c->ndeck && DU.route && s == 0 && !DU.enLigne && routeRemelanger()) {}    /* la route : on remélange (route.h) ; pas en direct (les deux jeux doivent rester pareils) */
    if (!c->ndeck) { if (!DU.fini) { DU.fini = 1; DU.gagnant = 1 - s; } return; }
    int carte = c->deck[--c->ndeck];
    if (c->nmain < 10) c->main[c->nmain++] = carte;         /* main pleine : la carte est perdue */
}
static void dMelanger(Camp *c) { for (int k = c->ndeck - 1; k > 0; k--) { int r = dRand(k + 1), t = c->deck[k]; c->deck[k] = c->deck[r]; c->deck[r] = t; } }
static void dRetirer(int s, int i) { PoseD *p = &DU.J[s].pl[i]; p->c = -1; p->objet = -1; p->brule = p->poison = p->dort = p->bloque = p->croit = p->batt = p->plonge = 0; }
/* K.O. : son doudou fait piocher (sauf un deck vide : on ne perd pas à cause de lui) */
static void dKO(int s, int i) {
    int o = DU.J[s].pl[i].objet, n = o >= 0 && CD[o].effet == CE_OB_DOUDOU ? CD[o].val : 0; dRetirer(s, i); bruit("carte-ko");
    for (int k = 0; k < n && DU.J[s].ndeck > 0; k++) { dPioche(s); if (!k) duelPop(dLaneX(i), dLaneY(s) + 90, "Doudou : +1 carte", HEX(0x3f7fe0)); }
}
/* l'effet de l'objet que porte l'Animone (0 : il n'a pas celui-là) */
static int dObjetVal(const PoseD *p, int effet) { return p->c >= 0 && p->objet >= 0 && CD[p->objet].effet == effet ? CD[p->objet].val : 0; }
static void dOterMain(int s, int k) { Camp *c = &DU.J[s]; for (int q = k; q < c->nmain - 1; q++) c->main[q] = c->main[q + 1]; c->nmain--; }
static void dBlesser(int s, int i, int n);
static void dVerifFin(void);
static void dSoigner(int s, int i, int n) { PoseD *p = &DU.J[s].pl[i]; if (p->c < 0 || n <= 0 || p->pv >= p->max) return; char b[8];
    p->pv += n; if (p->pv > p->max) p->pv = p->max; snprintf(b, sizeof b, "+%d", n); duelPop(dLaneX(i), dLaneY(s) + 40, b, HEX(0x3f9a52)); }
/* la fin du tour du camp s : la Batterie se charge s'il reste de l'énergie */
static void dFinTourCamp(int s) {
    Camp *c = &DU.J[s];
    for (int i = 0; i < D_PL; i++) { PoseD *p = &c->pl[i]; if (p->c < 0 || CD[p->c].cap != CA_BATTERIE || c->energie <= 0 || p->batt >= 3) continue;
        p->batt++; p->atq++; p->max++; p->pv++; duelPop(dLaneX(i), dLaneY(s) + 40, "+1 / +1", HEX(0xe0a92a)); }
}
static void dDebutTour(int s) {
    Camp *c = &DU.J[s]; if (DU.num > 0) dFinTourCamp(1 - s);
    if (DU.num == 0) {     /* la marée : dès qu'une carte d'une édition à marée est dans un des decks */
        DU.mareeN = 0;
        for (int j = 0; j < 2 && !DU.mareeN; j++) { Camp *k = &DU.J[j];
            for (int q = 0; q < k->ndeck + k->nmain && !DU.mareeN; q++) { int cc = q < k->ndeck ? k->deck[q] : k->main[q - k->ndeck];
                if (cc >= 0 && CD[cc].ext >= 0 && CD[cc].ext < nexd && EXD[CD[cc].ext].nmaree) { DU.mareeN = EXD[CD[cc].ext].nmaree; memcpy(DU.mareeT, EXD[CD[cc].ext].maree, sizeof DU.mareeT); } } }
    }
    DU.tour = s; DU.num++; if (!s && DU.num > 1) bruit("carte-tour");
    c->energie += DU.num == 1 ? 1 : DR.gain;
    for (int i = 0; i < D_PL; i++) if (c->pl[i].c >= 0 && CD[c->pl[i].c].pouvoir == PO_SOURCE) c->energie++;
    int source = 0; for (int i = 0; i < D_PL; i++) { c->energie += dObjetVal(&c->pl[i], CE_OB_LANTERNE); int v = dTerrainPour(s, i, CE_TE_SOURCE); if (v > source) source = v; }
    int me = DU.meteo >= 0 ? CD[DU.meteo].effet : -1, mv = DU.meteo >= 0 ? CD[DU.meteo].val : 0;
    c->energie += source + (me == CE_ME_ENERGIE ? mv : 0);
    if (c->energie > DR.energie) c->energie = DR.energie;   /* l'énergie se garde d'un tour à l'autre */
    c->poses = 0;
    int guerisseur[D_PL] = {0}; for (int i = 0; i < D_PL; i++) if (c->pl[i].c >= 0 && CD[c->pl[i].c].pouvoir == PO_GUERISSEUR) for (int q = 0; q < D_PL; q++) if (q != i) guerisseur[q]++;
    for (int i = 0; i < D_PL; i++) { PoseD *p = &c->pl[i]; if (p->c < 0) continue; p->pret = 1; p->aAttaque = 0; p->tours++;
        const CarteD *d = &CD[p->c];
        if (d->cap == CA_REGEN) dSoigner(s, i, 1);
        if (d->cap == CA_MAREE && d->type == dMaree()) dSoigner(s, i, 1);
        if (guerisseur[i]) dSoigner(s, i, guerisseur[i]);
        { int v = dObjetVal(p, CE_OB_REGENERE) + dTerrainPour(s, i, CE_TE_SOIN) + (me == CE_ME_SOIN ? mv : 0); if (v) dSoigner(s, i, v); }
        if (d->cap == CA_CROISSANCE && p->croit < 3) { p->croit++; p->atq++; p->max++; p->pv++; duelPop(dLaneX(i), dLaneY(s) + 70, "+1 / +1", HEX(0x3f9a52)); }
        p->bloque = p->dort > 0; if (p->dort > 0) p->dort--;
        /* la brûlure et le poison : -1 PV au début du tour */
        if (p->brule > 0) { p->brule--; p->pv--; p->choc = 1; duelPop(dLaneX(i), dLaneY(s) + 100, "Brûlure -1", HEX(0xe0612f)); }
        else if (p->poison) { p->pv--; p->choc = 1; duelPop(dLaneX(i), dLaneY(s) + 100, "Poison -1", HEX(0x9b59b6)); }
        if (me == CE_ME_TEMPETE && d->type != CD[DU.meteo].type && p->pv > 0) { p->pv -= mv; p->choc = 1; char b[40]; snprintf(b, sizeof b, "%.24s -%d", CD[DU.meteo].nom, mv); duelPop(dLaneX(i), dLaneY(s) + 130, b, HEX(0x6a8ad0)); }
        if (p->pv <= 0) dKO(s, i); }
    dPioche(s); if (s == 0) sonPerso(SN_DUEL_PIOCHE);
    DU.sel = -1; DU.iaT = 0.9f;
    duelBan(s == 0 ? "À toi de jouer !" : "Au tour de l'adversaire...");
}
static void dVerifFin(void) {
    if (DU.fini) return;
    if (DU.J[1].pv <= 0) { DU.fini = 1; DU.gagnant = 0; } else if (DU.J[0].pv <= 0) { DU.fini = 1; DU.gagnant = 1; }
}
static void dBlesser(int s, int i, int n) {
    PoseD *p = &DU.J[s].pl[i]; if (p->c < 0 || n <= 0) return;
    char b[16];
    if (p->bouclier) { p->bouclier = 0; duelPop(dLaneX(i), dLaneY(s) + 60, "Esquivé !", HEX(0x3f7fe0)); return; }
    p->pv -= n; p->choc = 1; snprintf(b, sizeof b, "-%d", n); duelPop(dLaneX(i), dLaneY(s) + 60, b, HEX(0xd9534f));
    if (p->pv <= 0) dKO(s, i);
}
static void dBlesserJoueur(int s, int n) {
    Camp *c = &DU.J[s]; char b[16]; c->pv -= n; c->choc = 1;
    snprintf(b, sizeof b, "-%d", n); duelPop(135, s ? 150 : 400, b, HEX(0xd9534f));
}
/* le piège du camp s se déclenche */
static void dPiegeRevele(int s) {
    Camp *c = &DU.J[s]; char b[60]; int p = c->piege; if (p < 0) return;
    snprintf(b, sizeof b, "Piège : %s !", CD[p].nom); duelBan(b);
    DU.revele = p; DU.reveleCote = s; DU.reveleT = 1.4f; c->piege = -1; c->piegeT = 1;
    DSON(SN_DUEL_SORT, sfx_stat(0));
}

/* ---- jouer une carte de la main. Une cible : t = côté * 3 + place (côté 0 : mon camp, 1 : en face) ; -1 : sans cible */
static int dCoutPour(int s, int k, int t) {
    const CarteD *d = &CD[DU.J[s].main[k]];
    if (d->sorte == CS_ANIMONE && t >= 0 && t < D_PL && DU.J[s].pl[t].c >= 0) return d->coutEvo;
    return d->cout;
}
static int dPlaceLibre(int s) { for (int i = 0; i < D_PL; i++) if (DU.J[s].pl[i].c < 0) return i; return -1; }
static int dCibleOk(int s, int k, int t) {
    Camp *c = &DU.J[s], *e = &DU.J[1 - s]; if (k < 0 || k >= c->nmain || t < 0 || t >= 2 * D_PL) return 0;
    const CarteD *d = &CD[c->main[k]]; int cote = t / D_PL, i = t % D_PL;
    PoseD *p = cote ? &e->pl[i] : &c->pl[i];
    if (dCoutPour(s, k, t) > c->energie) return 0;
    switch (d->sorte) {
    case CS_ANIMONE:
        if (cote) return 0;
        if (p->c < 0) return c->poses < DR.poses;
        return d->evoDe >= 0 && CD[p->c].esp == d->evoDe && p->tours >= 1;        /* évoluer : la forme de base est là depuis un tour */
    case CS_OBJET: return !cote && p->c >= 0 && p->objet < 0;
    case CS_SORT:
        if (d->effet == CE_DEGATS || d->effet == CE_ENDORMIR || d->effet == CE_EMPOISONNER) return cote && p->c >= 0 && !p->plonge;
        if (d->effet == CE_ECHANGE) return !cote && p->c >= 0 && c->nmain < 10;
        if (d->effet == CE_CAPTURE) return cote && p->c >= 0 && !p->plonge && p->pv <= d->val && dPlaceLibre(s) >= 0;
        return 0;
    }
    return 0;
}
static int dBesoinCible(int s, int k) {
    const CarteD *d = &CD[DU.J[s].main[k]];
    if (d->sorte == CS_ANIMONE || d->sorte == CS_OBJET) return 1;
    if (d->sorte == CS_SORT && (d->effet == CE_ECHANGE || d->effet == CE_CAPTURE || d->effet == CE_ENDORMIR || d->effet == CE_EMPOISONNER)) return 1;
    if (d->sorte == CS_SORT && d->effet == CE_DEGATS) { for (int i = 0; i < D_PL; i++) if (dVisible(1 - s, i)) return 1; }
    return 0;
}
/* les cibles possibles d'une carte (renvoie leur nombre) */
static int dCibles(int s, int k, int *l) { int n = 0; for (int t = 0; t < 2 * D_PL; t++) if (dCibleOk(s, k, t)) l[n++] = t; return n; }
static int dJouable(int s, int k) {
    Camp *c = &DU.J[s]; if (k < 0 || k >= c->nmain) return 0;
    const CarteD *d = &CD[c->main[k]]; int l[2 * D_PL];
    if (dBesoinCible(s, k)) return dCibles(s, k, l) > 0;
    if (d->cout > c->energie) return 0;
    if (d->sorte == CS_PIEGE) return c->piege < 0;
    if (d->sorte == CS_TERRAIN) return c->terrain < 0 || CD[c->terrain].type != d->type || CD[c->terrain].effet != d->effet;
    if (d->sorte == CS_METEO) return DU.meteo != c->main[k];
    return 1;
}
/* le camp s prend jusqu'à v énergies à l'autre */
static void dVolerEnergie(int s, int v) {
    Camp *c = &DU.J[s], *e = &DU.J[1 - s]; if (v > e->energie) v = e->energie; if (v <= 0) return; char b[24];
    e->energie -= v; c->energie += v; if (c->energie > DR.energie) c->energie = DR.energie;
    snprintf(b, sizeof b, "+%d énergie", v); duelPop(135, s ? 150 : 400, b, HEX(0x4fa8f0)); snprintf(b, sizeof b, "-%d énergie", v); duelPop(135, s ? 400 : 150, b, HEX(0x7a6a8a));
}
/* poser un Animone de la main (k) à l'emplacement libre i */
static int dPoser(int s, int k, int i) {
    Camp *c = &DU.J[s]; if (!dCibleOk(s, k, i) || c->pl[i].c >= 0) return 0;
    CarteD *d = &CD[c->main[k]];
    PoseD *p = &c->pl[i]; memset(p, 0, sizeof *p); p->c = c->main[k]; p->atq = d->atq; p->pv = p->max = d->pv; p->objet = -1;
    p->bouclier = d->cap == CA_BOUCLIER; p->pret = d->cap == CA_PREMIER; p->arrive = 1; p->plonge = d->cap == CA_PLONGEE;
    int carte = c->main[k];
    c->energie -= d->cout; c->poses++; dOterMain(s, k);
    if (d->pouvoir == PO_SAGE && !DU.fini) { dPioche(s); duelPop(dLaneX(i), dLaneY(s) + 70, "+1 carte", HEX(0x3f7fe0)); }
    if (d->cap == CA_INTIMIDANT) { PoseD *e = &DU.J[1 - s].pl[i]; if (e->c >= 0 && e->atq > 0) { e->atq--; duelPop(dLaneX(i), dLaneY(1 - s) + 40, "-1 attaque", HEX(0x8a4fb0)); } }
    sonPerso(SN_DUEL_POSER); sfx_cri(ESP[d->esp].id, d->type >= 0 ? TYPES[d->type].id : "");
    d3Entree(s, i, carte); if (!s) defiEvent("animone", 1);
    Camp *e = &DU.J[1 - s];                                                    /* une embuscade l'attendait */
    if (e->piege >= 0 && CD[e->piege].effet == CE_PG_EMBUSCADE) { int v = CD[e->piege].val; dPiegeRevele(1 - s); dBlesser(s, i, v); }
    else if (e->piege >= 0 && CD[e->piege].effet == CE_PG_TOURBILLON && c->nmain < 10) {       /* le tourbillon la renvoie dans la main */
        dPiegeRevele(1 - s); dRetirer(s, i); c->main[c->nmain++] = carte; duelPop(dLaneX(i), dLaneY(s) + 60, "Emportée !", HEX(0x3f7fe0)); }
    else if (e->piege >= 0 && CD[e->piege].effet == CE_PG_VOLEUR && c->energie > 0) { int v = CD[e->piege].val; dPiegeRevele(1 - s); dVolerEnergie(1 - s, v); }
    return 1;
}
/* faire évoluer l'Animone (place i) avec la carte k : il garde ses bonus et repart avec tous ses PV */
static int dEvoluer(int s, int k, int i) {
    Camp *c = &DU.J[s]; if (!dCibleOk(s, k, i) || c->pl[i].c < 0) return 0;
    CarteD *d = &CD[c->main[k]]; PoseD *p = &c->pl[i]; const CarteD *v = &CD[p->c]; char b[80];
    int datq = p->atq - v->atq, dmax = p->max - v->pv;
    snprintf(b, sizeof b, "%s évolue en %s !", v->nom, d->nom);
    p->c = c->main[k]; p->atq = d->atq + datq; if (p->atq < 0) p->atq = 0; p->max = d->pv + dmax; if (p->max < 1) p->max = 1; p->pv = p->max;
    if (d->cap == CA_BOUCLIER) p->bouclier = 1;
    p->brule = p->poison = p->dort = p->bloque = 0;                       /* l'évolution guérit de tout */
    p->plonge = d->cap == CA_PLONGEE && !p->aAttaque;
    p->arrive = 1; c->energie -= d->coutEvo; dOterMain(s, k);
    duelBan(b); duelPop(dLaneX(i), dLaneY(s) + 40, "Évolution !", HEX(0xe0a92a));
    DSON(SN_DUEL_RARE, sfx_level()); sfx_cri(ESP[d->esp].id, d->type >= 0 ? TYPES[d->type].id : "");
    d3Entree(s, i, p->c); if (!s) defiEvent("evoluer", 1);
    return 1;
}
/* équiper un objet sur l'Animone de la place i */
static int dEquiper(int s, int k, int i) {
    Camp *c = &DU.J[s]; if (!dCibleOk(s, k, i)) return 0;
    CarteD *d = &CD[c->main[k]]; PoseD *p = &c->pl[i]; char b[24]; float py = dLaneY(s) + 40;
    p->objet = c->main[k]; c->energie -= d->cout; dOterMain(s, k);
    switch (d->effet) {
    case CE_OB_PV: p->max += d->val; p->pv += d->val; snprintf(b, sizeof b, "+%d PV", d->val); duelPop(dLaneX(i), py, b, HEX(0x3f9a52)); break;
    case CE_OB_ATTAQUE: p->atq += d->val; snprintf(b, sizeof b, "+%d attaque", d->val); duelPop(dLaneX(i), py, b, HEX(0xe07a2f)); break;
    case CE_OB_CAPE: p->bouclier = 1; duelPop(dLaneX(i), py, "Cape !", HEX(0x3f7fe0)); break;
    case CE_OB_PLUME: if (!p->aAttaque) p->pret = 1; duelPop(dLaneX(i), py, "Prêt !", HEX(0x3f7fe0)); break;
    case CE_OB_COURONNE: p->atq += d->val; p->max += d->val; p->pv += d->val; snprintf(b, sizeof b, "+%d / +%d", d->val, d->val); duelPop(dLaneX(i), py, b, HEX(0xe0a92a)); break;
    case CE_OB_EPINES: case CE_OB_REGENERE: case CE_OB_LANTERNE: case CE_OB_DOUDOU: duelPop(dLaneX(i), py, d->nom, HEX(0x3f9a52)); break;
    }
    DSON(SN_DUEL_SORT, sfx_stat(1)); return 1;
}
/* jouer une action (sort) de la main ; t : sa cible s'il en faut une */
static int dSort(int s, int k, int t) {
    Camp *c = &DU.J[s], *e = &DU.J[1 - s]; if (k < 0 || k >= c->nmain) return 0;
    CarteD *d = &CD[c->main[k]]; if (d->sorte != CS_SORT || d->cout > c->energie) return 0;
    if (dBesoinCible(s, k) && !dCibleOk(s, k, t)) return 0;
    int carte = c->main[k], i = t >= 0 ? t % D_PL : -1;
    c->energie -= d->cout; dOterMain(s, k);
    char b[24]; float py = s ? 150 : 400;
    switch (d->effet) {
    case CE_SOIN: c->pv += d->val; if (c->pv > DR.pv + 10) c->pv = DR.pv + 10; snprintf(b, sizeof b, "+%d PV", d->val); duelPop(135, py, b, HEX(0x3f9a52)); BRUIT("carte-soin", DSON(SN_DUEL_SORT, sfx_heal())); break;
    case CE_DEGATS:
        if (i >= 0) dBlesser(1 - s, i, d->val); else dBlesserJoueur(1 - s, d->val);
        DSON(SN_DUEL_SORT, sfx_hit(1)); break;
    case CE_DEGATS_TOUS: for (int q = 0; q < D_PL; q++) if (dVisible(1 - s, q)) dBlesser(1 - s, q, d->val); DSON(SN_DUEL_SORT, sfx_hit(1)); break;
    case CE_GUERIR: for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0) { PoseD *p = &c->pl[q]; p->brule = p->poison = p->dort = p->bloque = 0; dSoigner(s, q, d->val); duelPop(dLaneX(q), dLaneY(s) + 70, "Tout va bien !", HEX(0x3f9a52)); } DSON(SN_DUEL_SORT, sfx_heal()); break;
    case CE_VOL_ENERGIE: dVolerEnergie(s, d->val); BRUIT("carte-energie", DSON(SN_DUEL_SORT, sfx_item())); break;
    case CE_DISSIPER: DU.meteo = -1; e->terrain = -1; if (d->val > 1) e->piege = -1; DSON(SN_DUEL_SORT, sfx_stat(0)); break;
    case CE_ENDORMIR: if (i >= 0 && e->pl[i].c >= 0) { e->pl[i].dort = d->val; duelPop(dLaneX(i), dLaneY(1 - s) + 60, "Endormie !", HEX(0x7a6a8a)); } BRUIT("carte-dodo", DSON(SN_DUEL_SORT, sfx_stat(0))); break;
    case CE_EMPOISONNER: if (i >= 0 && e->pl[i].c >= 0) { e->pl[i].poison = 1; duelPop(dLaneX(i), dLaneY(1 - s) + 60, "Empoisonnée !", HEX(0x9b59b6)); } DSON(SN_DUEL_SORT, sfx_stat(0)); break;
    case CE_BRULER_TOUS: for (int q = 0; q < D_PL; q++) if (dVisible(1 - s, q)) { e->pl[q].brule = d->val; duelPop(dLaneX(q), dLaneY(1 - s) + 60, "Brûlée !", HEX(0xe0612f)); } DSON(SN_DUEL_SORT, sfx_hit(1)); break;
    case CE_GRANDIR: for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0) { PoseD *p = &c->pl[q]; p->atq += d->val; p->max += d->val; p->pv += d->val;
        snprintf(b, sizeof b, "+%d / +%d", d->val, d->val); duelPop(dLaneX(q), dLaneY(s) + 40, b, HEX(0x3f9a52)); } DSON(SN_DUEL_SORT, sfx_stat(1)); break;
    case CE_ENERGIE: c->energie += d->val; if (c->energie > DR.energie) c->energie = DR.energie; snprintf(b, sizeof b, "+%d énergie", d->val); duelPop(135, py, b, HEX(0x4fa8f0)); BRUIT("carte-energie", DSON(SN_DUEL_SORT, sfx_item())); break;
    case CE_SOIN_ANIMONES: for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0) { c->pl[q].pv += d->val; if (c->pl[q].pv > c->pl[q].max) c->pl[q].pv = c->pl[q].max;
        snprintf(b, sizeof b, "+%d", d->val); duelPop(dLaneX(q), dLaneY(s) + 40, b, HEX(0x3f9a52)); } DSON(SN_DUEL_SORT, sfx_heal()); break;
    case CE_PIOCHE: for (int n = 0; n < d->val && !DU.fini; n++) dPioche(s); DSON(SN_DUEL_SORT, sfx_item()); break;
    case CE_ATTAQUE: for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0) { c->pl[q].atq += d->val; snprintf(b, sizeof b, "+%d attaque", d->val); duelPop(dLaneX(q), dLaneY(s) + 40, b, HEX(0xe07a2f)); } DSON(SN_DUEL_SORT, sfx_stat(1)); break;
    case CE_BOUCLIER: for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0) c->pl[q].bouclier = 1; BRUIT("carte-bouclier", DSON(SN_DUEL_SORT, sfx_stat(1))); break;
    case CE_ECHANGE: if (i >= 0 && c->pl[i].c >= 0) { c->main[c->nmain++] = c->pl[i].c; dRetirer(s, i); duelPop(dLaneX(i), dLaneY(s) + 40, "Retour en main", HEX(0x3f7fe0)); } BRUIT("carte-echange", DSON(SN_DUEL_SORT, sfx_item())); break;
    case CE_CAPTURE: if (i >= 0 && e->pl[i].c >= 0) { int q = c->pl[i].c < 0 ? i : dPlaceLibre(s);
        if (q >= 0) { c->pl[q] = e->pl[i]; c->pl[q].pret = 0; c->pl[q].dort = c->pl[q].bloque = 0; c->pl[q].aAttaque = 0; c->pl[q].tours = 0; c->pl[q].arrive = 1; e->pl[i].c = -1; e->pl[i].objet = -1;
            duelPop(dLaneX(q), dLaneY(s) + 40, "Capturé !", HEX(0xe0a92a)); } } DSON(SN_DUEL_SUPER, sfx_item()); break;
    }
    snprintf(b, sizeof b, "%s", CD[carte].nom); duelBan(b);
    dVerifFin(); return 1;
}
/* jouer la carte k de la main (t : la cible, ou -1) ; renvoie 1 si elle a été jouée */
static int dJouerIci(int s, int k, int t) {
    Camp *c = &DU.J[s]; if (k < 0 || k >= c->nmain || DU.fini) return 0;
    const CarteD *d = &CD[c->main[k]]; char b[80];
    if (dBesoinCible(s, k)) { if (!dCibleOk(s, k, t)) return 0; } else t = -1;
    switch (d->sorte) {
    case CS_ANIMONE: return c->pl[t % D_PL].c < 0 ? dPoser(s, k, t % D_PL) : dEvoluer(s, k, t % D_PL);
    case CS_OBJET: return dEquiper(s, k, t % D_PL);
    case CS_SORT: return dSort(s, k, t);
    case CS_PIEGE:
        if (!dJouable(s, k)) return 0;
        c->piege = c->main[k]; c->piegeT = 1; c->energie -= d->cout; dOterMain(s, k);
        duelBan(s ? "L'adversaire pose un piège..." : "Piège posé, face cachée."); BRUIT("carte-piege", DSON(SN_DUEL_POSER, sfx_ok())); return 1;
    case CS_TERRAIN:
        if (!dJouable(s, k)) return 0;
        c->terrain = c->main[k]; c->energie -= d->cout; dOterMain(s, k);
        snprintf(b, sizeof b, "Terrain : %s", d->nom); duelBan(b); BRUIT("carte-terrain", DSON(SN_DUEL_SORT, sfx_stat(1))); return 1;
    case CS_METEO:                          /* la météo : pour les deux joueurs, elle remplace la précédente */
        if (!dJouable(s, k)) return 0;
        DU.meteo = c->main[k]; c->energie -= d->cout; dOterMain(s, k);
        snprintf(b, sizeof b, "Météo : %s", d->nom); duelBan(b); BRUIT("carte-meteo", DSON(SN_DUEL_SORT, sfx_stat(1))); return 1;
    }
    return 0;
}
static int dPeutAttaquer(int s, int i) { PoseD *p = &DU.J[s].pl[i]; return p->c >= 0 && p->pret && !p->aAttaque && !p->bloque && dAtq(s, i) > 0; }
/* l'attaque k (0 : la gratuite, 1 : la spéciale) est-elle possible ? */
static int dAttaqueOk(int s, int i, int k) {
    if (!dPeutAttaquer(s, i)) return 0; const CarteD *d = &CD[DU.J[s].pl[i].c];
    return k == 0 || (k < d->natt && d->att[k].cout <= DU.J[s].energie);
}
/* attaquer avec l'Animone (s, i) et son attaque k */
static void dAttaquerIci(int s, int i, int k) {
    if (!dAttaqueOk(s, i, k)) return;
    PoseD *a = &DU.J[s].pl[i], *d = &DU.J[1 - s].pl[i]; Camp *c = &DU.J[s], *e = &DU.J[1 - s]; a->aAttaque = 1; a->coup = 1;
    const AttD *at = k > 0 ? &CD[a->c].att[k] : NULL; int ae = at ? at->effet : AE_AUCUN;
    if (at) { c->energie -= at->cout; char b[60]; snprintf(b, sizeof b, "%s !", at->nom); duelBan(b); }
    a->plonge = 0;                                                  /* une Animone qui attaque remonte à la surface */
    float m; int bloque; int n = dDegatsAvec(s, i, k, &m, &bloque);
    /* les pièges de l'adversaire (une attaque qui perce les ignore) */
    int pg = e->piege >= 0 && ae != AE_PERCER ? CD[e->piege].effet : -1, pv = e->piege >= 0 ? CD[e->piege].val : 0;
    d3Attaque(s, i, k, n, m, bloque, pg == CE_PG_FILET || pg == CE_PG_MIROIR || pg == CE_PG_BERCEUSE ? pg : -1);
    if (!s && m > 1 && !bloque) defiEvent("super", 1);
    if (pg == CE_PG_FILET) { dPiegeRevele(1 - s); duelPop(dLaneX(i), dLaneY(s) + 60, "Bloqué !", HEX(0x7a6a8a)); return; }
    if (pg == CE_PG_BERCEUSE) { dPiegeRevele(1 - s); a->dort = pv; duelPop(dLaneX(i), dLaneY(s) + 60, "Endormie !", HEX(0x7a6a8a)); return; }    /* l'attaque s'arrête, et elle dort */
    if (pg == CE_PG_MIROIR) { dPiegeRevele(1 - s); dBlesser(s, i, n); dVerifFin(); return; }
    int face = dVisible(1 - s, i);
    if (face) {
        int piquant = (CD[d->c].cap == CA_PIQUANT) + dObjetVal(d, CE_OB_EPINES);
        if (ae == AE_PERCER) d->bouclier = 0;
        if (m > 1 && !d->bouclier) duelPop(dLaneX(i), dLaneY(1 - s) + 120, "Super efficace !", HEX(0xe07a2f));
        if (m < 1 && !d->bouclier) duelPop(dLaneX(i), dLaneY(1 - s) + 120, "Peu efficace...", HEX(0x7a6a8a));
        int touche = !bloque && n > 0;
        dBlesser(1 - s, i, n);
        /* l'effet de l'attaque spéciale sur l'Animone d'en face (si elle tient encore debout) */
        if (touche && d->c >= 0 && at) switch (ae) {
            case AE_BRULURE: d->brule = at->val; duelPop(dLaneX(i), dLaneY(1 - s) + 30, "Brûlée !", HEX(0xe0612f)); break;
            case AE_POISON: d->poison = 1; duelPop(dLaneX(i), dLaneY(1 - s) + 30, "Empoisonnée !", HEX(0x9b59b6)); break;
            case AE_SOMMEIL: d->dort = at->val; duelPop(dLaneX(i), dLaneY(1 - s) + 30, "Endormie !", HEX(0x7a6a8a)); break;
            case AE_AFFAIBLIR: d->atq -= at->val; if (d->atq < 0) d->atq = 0; duelPop(dLaneX(i), dLaneY(1 - s) + 30, "-1 attaque", HEX(0x8a4fb0)); break;
        }
        if (piquant && a->c >= 0) { char b[24]; a->pv -= piquant; snprintf(b, sizeof b, "Aïe ! -%d", piquant); duelPop(dLaneX(i), dLaneY(s) + 60, b, HEX(0xd9534f)); if (a->pv <= 0) dKO(s, i); }
        if (m > 1) DSON(SN_DUEL_SUPER, sfx_hit(1)); else DSON(SN_DUEL_ATTAQUE, sfx_hit(0));
    } else { dBlesserJoueur(1 - s, n); DSON(SN_DUEL_ATTAQUE, sfx_hit(1)); }
    /* les effets pour l'attaquant et les autres cibles */
    if (at && a->c >= 0) switch (ae) {
        case AE_DRAINE: dSoigner(s, i, at->val); break;
        case AE_SOIN: for (int q = 0; q < D_PL; q++) dSoigner(s, q, at->val); break;
        case AE_RENFORT: a->atq += at->val; duelPop(dLaneX(i), dLaneY(s) + 30, "+1 attaque", HEX(0xe07a2f)); break;
    }
    if (ae == AE_DOUBLE) {                  /* une voisine d'en face prend aussi la moitié des dégâts */
        for (int dq = -1; dq <= 1; dq += 2) { int q = i + dq; if (q >= 0 && q < D_PL && dVisible(1 - s, q)) { dBlesser(1 - s, q, (n + 1) / 2); break; } } }
    if (pg == CE_PG_CONTRE && a->c >= 0) { dPiegeRevele(1 - s); dBlesser(s, i, pv); }
    dVerifFin();
}
/* jouer et attaquer : en ligne, ce que fait le joueur d'ici (côté 0) part aussi chez l'autre, qui le rejoue (côté 1) */
static void dEnvoyerAction(const char *a);
static int dJouer(int s, int k, int t) {
    int carte = k >= 0 && k < DU.J[s].nmain ? DU.J[s].main[k] : -1;
    if (!dJouerIci(s, k, t)) return 0;
    if (!s && carte >= 0 && CD[carte].sorte != CS_ANIMONE) defiEvent(CD[carte].sorte == CS_SORT ? "action" : CS_ID[CD[carte].sorte], 1);
    if (s == 0 && DU.enLigne) { char a[24]; snprintf(a, sizeof a, "j%d,%d", k, t); dEnvoyerAction(a); }
    return 1;
}
static void dAttaquerAvec(int s, int i, int k) {
    if (!dAttaqueOk(s, i, k)) return;
    dAttaquerIci(s, i, k);
    if (s == 0 && DU.enLigne) { char a[24]; snprintf(a, sizeof a, "a%d,%d", i, k); dEnvoyerAction(a); }
}
static void dAttaquer(int s, int i) { dAttaquerAvec(s, i, 0); }

/* ---------------------------------------------------------------- l'adversaire (l'ordinateur) */
/* son deck : celui du dresseur (« deck »), ou fabriqué selon son niveau (1 à 5) et deux types préférés */
static int dIAType = -1;                 /* le type préféré de l'adversaire (le Club des Cartes, duel_club.h) ; -1 : tiré au sort */
static void dDeckIA(Camp *c, const char *liste, int niveau, int graine) {
    c->ndeck = 0; int an = 0;
    if (liste && liste[0]) { char l[1400]; snprintf(l, sizeof l, "%s", liste);
        for (char *t = strtok(l, ", "); t && c->ndeck < DR.deck; t = strtok(NULL, ", ")) { int k = cdIdx(t); if (k >= 0) c->deck[c->ndeck++] = k; } }
    for (int q = 0; q < c->ndeck; q++) if (CD[c->deck[q]].sorte == CS_ANIMONE) an++;
    int t1 = NTYPES ? graine % NTYPES : 0, t2 = NTYPES ? (graine * 7 + 3) % NTYPES : 0, coutMax = niveau <= 1 ? 2 : niveau == 2 ? 3 : niveau == 3 ? 4 : 5;
    if (dIAType >= 0 && dIAType < NTYPES) { t1 = dIAType; if (t2 == t1) t2 = (t1 + 3) % NTYPES; }
    int rarMax = niveau <= 1 ? CR_COMMUNE : niveau <= 3 ? CR_RARE : CR_LEGENDAIRE;
    for (int essai = 0; essai < 6000 && c->ndeck < DR.deck; essai++) {
        int k = dRand(ncd ? ncd : 1); if (!ncd) break; CarteD *d = &CD[k];
        if (d->cout > coutMax || d->rarete > rarMax) continue;
        if (!dExtActive(d->ext) && essai < 5500) continue;                                              /* les éditions retirées : non */
        if (niveau <= 2 && dIAType < 0 && d->ext > 0 && essai < 5000) continue;                                       /* les débutants jouent les Origines */
        int n = 0; for (int q = 0; q < c->ndeck; q++) if (c->deck[q] == k) n++; if (n >= DR.copies) continue;
        if (d->sorte == CS_ANIMONE) {
            if (an >= DR.animones) continue;
            if (dIAType >= 0 && an < 8 && essai < 2500 && d->type != t1) continue;                         /* le club : d'abord son type préféré, même s'il a peu de cartes */
            if (d->type != t1 && d->type != t2 && essai < 3500 && dRand(3)) continue;                       /* surtout ses deux types */
            if (niveau >= 4 && cdValeur(k) < (niveau == 5 ? 2.1f : 1.9f) && essai < 4000) continue;          /* les forts gardent les bonnes cartes */
            if (niveau <= 1 && d->cap && dRand(2)) continue;
            an++;
        } else {
            if (an < DR.animones && essai < 3000 && dRand(3)) continue;                                    /* d'abord les Animones */
            if (d->sorte == CS_TERRAIN && d->type != t1 && d->type != t2) continue;
            if (niveau <= 1 && (d->sorte == CS_PIEGE || d->sorte == CS_OBJET)) continue;                     /* les débutants : pas de pièges ni d'objets */
        }
        c->deck[c->ndeck++] = k;
        /* une évolution vient avec sa forme de base (les bons joueurs) */
        if (niveau >= 3 && d->evoDe >= 0 && c->ndeck < DR.deck && an < DR.animones)
            for (int q = 0; q < ncd; q++) if (CD[q].sorte == CS_ANIMONE && CD[q].esp == d->evoDe && CD[q].cout <= coutMax) {
                int m = 0; for (int r = 0; r < c->ndeck; r++) if (c->deck[r] == q) m++;
                if (m < DR.copies) { c->deck[c->ndeck++] = q; an++; } break; }
    }
    for (int essai = 0; c->ndeck < DR.deck && ncd && essai < 4000; essai++) { int k = dRand(ncd); if (CD[k].sorte == CS_ANIMONE && an >= DR.animones) continue;
        if (CD[k].sorte == CS_ANIMONE) an++; c->deck[c->ndeck++] = k; }
}
/* ce que vaut, pour l'ordinateur, jouer la carte k sur la cible t (moins de 0 : ne pas la jouer) */
static float dIAScore(int s, int k, int t, int niv) {
    Camp *c = &DU.J[s], *e = &DU.J[1 - s]; const CarteD *d = &CD[c->main[k]];
    int i = t >= 0 ? t % D_PL : -1, nEnn = 0, nMoi = 0; for (int q = 0; q < D_PL; q++) { if (e->pl[q].c >= 0) nEnn++; if (c->pl[q].c >= 0) nMoi++; }
    const PoseD *moi = i >= 0 ? &c->pl[i] : NULL, *face = i >= 0 ? &e->pl[i] : NULL;
    switch (d->sorte) {
    case CS_ANIMONE:
        if (moi->c >= 0) return 4 + (d->atq + d->pv - moi->atq - moi->pv) * 0.4f + (moi->pv < moi->max ? 1.5f : 0);     /* évoluer */
        { float v = 3 + d->cout;
          if (face->c >= 0) { v += 2 + face->atq * 0.3f;
              if (niv >= 3) v += (dMult(d->type, CD[face->c].type) - 1) * 2 - (dMult(CD[face->c].type, d->type) - 1) * 1.5f; }
          return v; }
    case CS_OBJET:
        switch (d->effet) {
        case CE_OB_PLUME: return !moi->pret && !moi->aAttaque ? 2.5f : -1;
        case CE_OB_DOUDOU: return 1.6f; case CE_OB_REGENERE: return 1.4f + moi->max * 0.12f; case CE_OB_LANTERNE: return 2.4f;
        case CE_OB_EPINES: return face->c >= 0 ? 2.2f : 1;
        case CE_OB_CAPE: return face->c >= 0 ? 1.5f + face->atq * 0.2f : 0.3f;
        default: return 2 + dAtq(s, i) * 0.2f + CD[moi->c].cout * 0.2f;
        }
    case CS_PIEGE: return niv >= 2 ? 2 : 1;
    case CS_METEO: { float v = -0.5f;
        if (d->effet == CE_ME_ENERGIE) return c->energie < DR.energie - 2 ? 1.2f : -1;
        if (d->effet == CE_ME_SOIN) { for (int q = 0; q < D_PL; q++) { if (c->pl[q].c >= 0) v += .5f + (c->pl[q].max - c->pl[q].pv) * .3f; if (e->pl[q].c >= 0) v -= .5f + (e->pl[q].max - e->pl[q].pv) * .3f; } return v; }
        if (d->effet == CE_ME_TEMPETE) { for (int q = 0; q < D_PL; q++) { if (c->pl[q].c >= 0 && CD[c->pl[q].c].type != d->type) v -= 1.2f; if (e->pl[q].c >= 0 && CD[e->pl[q].c].type != d->type) v += 1.2f; } return v; } for (int q = 0; q < D_PL; q++) { if (c->pl[q].c >= 0) { if (CD[c->pl[q].c].type == d->type) v += 1.2f; if (CD[c->pl[q].c].type == d->malus) v -= 0.8f; }
            if (e->pl[q].c >= 0) { if (CD[e->pl[q].c].type == d->type) v -= 1.2f; if (CD[e->pl[q].c].type == d->malus) v += 0.8f; } }
        for (int q = 0; q < c->nmain; q++) if (CD[c->main[q]].sorte == CS_ANIMONE && CD[c->main[q]].type == d->type) v += 0.4f;
        return v; }
    case CS_TERRAIN: { int n = 0; for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0 && CD[c->pl[q].c].type == d->type) n++;
        for (int q = 0; q < c->nmain; q++) if (CD[c->main[q]].sorte == CS_ANIMONE && CD[c->main[q]].type == d->type) n++;
        return n ? 0.8f + n * 0.7f : -1; }
    }
    switch (d->effet) {                     /* les actions */
    case CE_SOIN: return c->pv <= DR.pv - d->val ? 1 + (c->pv <= 8 ? 3 : 0) : -1;
    case CE_DEGATS:
        if (i < 0) return e->pv <= d->val ? 9 : niv >= 2 ? 0.5f : 1;
        if (face->bouclier) return 0.4f;
        return face->pv <= d->val ? 4 + CD[face->c].cout : 1 + dAtq(1 - s, i) * 0.3f;
    case CE_DEGATS_TOUS: { float v = -1.5f; for (int q = 0; q < D_PL; q++) if (e->pl[q].c >= 0 && !e->pl[q].bouclier) v += e->pl[q].pv <= d->val ? 3 : 1; return v; }
    case CE_SOIN_ANIMONES: { float v = -1; for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0) v += fminf(d->val, c->pl[q].max - c->pl[q].pv) * 0.5f; return v; }
    case CE_PIOCHE: return c->nmain <= 3 && c->ndeck > d->val + 2 ? 2 : -1;
    case CE_ATTAQUE: return nMoi * 1.2f - 1;
    case CE_BOUCLIER: return nMoi - 1.f;
    case CE_ECHANGE: return niv >= 4 && moi->pv * 3 <= moi->max && CD[moi->c].cout >= 3 ? 1.5f : -1;
    case CE_GUERIR: { float v = -1; for (int q = 0; q < D_PL; q++) if (c->pl[q].c >= 0) { const PoseD *p = &c->pl[q]; v += fminf(d->val, p->max - p->pv) * .5f + (p->brule || p->poison ? 1.5f : 0) + (p->dort || p->bloque ? 1.5f : 0); } return v; }
    case CE_VOL_ENERGIE: return e->energie >= d->val ? 1.5f + d->val * .4f : -1;
    case CE_DISSIPER: return (e->terrain >= 0 ? 1.6f : 0) + (DU.meteo >= 0 ? .6f : 0) + (e->piege >= 0 && d->val > 1 ? 1.2f : 0) - .8f;
    case CE_CAPTURE: return 5 + CD[face->c].cout;
    case CE_ENDORMIR: return face->dort || face->c < 0 ? -1 : 0.5f + dAtq(1 - s, i) * 0.5f;
    case CE_EMPOISONNER: return face->poison || face->c < 0 ? -1 : 0.8f + face->pv * 0.25f;
    case CE_BRULER_TOUS: { float v = -1.f; for (int q = 0; q < D_PL; q++) if (dVisible(1 - s, q) && !e->pl[q].brule) v += 1.3f; return v; }
    case CE_GRANDIR: return nMoi * (1.f + d->val) - 1.5f;
    case CE_ENERGIE: { int mieux = 0; for (int q = 0; q < c->nmain; q++) if (q != k && CD[c->main[q]].cout > c->energie && CD[c->main[q]].cout <= c->energie + d->val) mieux = 1;
        return mieux && c->energie < DR.energie ? 2.5f : -1; }
    }
    return -1;
}
/* une action de l'ordinateur ; renvoie 0 quand il a fini son tour */
static int dIAAction(int s) {
    Camp *c = &DU.J[s], *e = &DU.J[1 - s]; int niv = DU.niveau; if (s == 0) niv = 3;   /* (essais : le joueur joué par l'ordinateur) */
    /* 1. la carte qui vaut le plus (les petits niveaux se trompent un peu) */
    int bk = -1, bt = -1; float bv = 0;
    for (int k = 0; k < c->nmain; k++) { if (!dJouable(s, k)) continue;
        int l[2 * D_PL], n = 0; if (dBesoinCible(s, k)) n = dCibles(s, k, l); else { l[0] = -1; n = 1; }
        for (int q = 0; q < n; q++) { float v = dIAScore(s, k, l[q], niv);
            if (niv <= 2) v += (rand() % 100) / 100.f * (niv == 1 ? 2.f : 1.f) - (niv == 1 ? 1.f : 0.5f);
            if (v > bv) { bv = v; bk = k; bt = l[q]; } } }
    if (bk >= 0 && (niv >= 2 || rand() % 4)) return dJouer(s, bk, bt);
    /* 2. attaquer avec chacun (sauf contre un Piquant qui le mettrait K.O. pour rien) */
    for (int i = 0; i < D_PL; i++) if (dPeutAttaquer(s, i)) {
        PoseD *a = &c->pl[i], *d = &e->pl[i];
        if (niv <= 2 && rand() % 100 < (niv == 1 ? 22 : 8)) { a->aAttaque = 1; continue; }        /* les débutants oublient d'attaquer */
        if (niv >= 3 && d->c >= 0 && CD[d->c].cap == CA_PIQUANT && a->pv <= 1 && !d->bouclier && dAtq(s, i) < d->pv) { a->aAttaque = 1; continue; }
        /* l'attaque spéciale, si l'énergie restante le permet (les débutants l'oublient souvent) */
        int k = dAttaqueOk(s, i, 1) && (niv >= 3 || dRand(3) == 0) ? 1 : 0;
        dAttaquerAvec(s, i, k); return 1; }
    return 0;
}

/* ---------------------------------------------------------------- commencer, finir */
static unsigned dJourGraine(void);
/* le deck imposé du défi du jour : ses Animones des deux types du jour (toutes les éditions), puis des actions, objets, terrains */
static void dDeckDefi(Camp *c, int graine) {
    c->ndeck = 0; int an = 0, t1 = NTYPES ? graine % NTYPES : 0, t2 = NTYPES ? (graine * 7 + 3) % NTYPES : 0;
    for (int essai = 0; essai < 20000 && c->ndeck < DR.deck && ncd; essai++) {
        int k = dRand(ncd); const CarteD *d = &CD[k];
        if (d->cout > 5 || d->rarete == CR_LEGENDAIRE || (!dExtActive(d->ext) && essai < 15000)) continue;
        int n = 0; for (int q = 0; q < c->ndeck; q++) if (c->deck[q] == k) n++; if (n >= DR.copies) continue;
        if (d->sorte == CS_ANIMONE) { if (an >= DR.animones || (d->type != t1 && d->type != t2) || (d->evoDe >= 0 && essai < 8000)) continue; an++; }
        else { if (an < DR.animones && essai < 12000) continue; if ((d->sorte == CS_TERRAIN || d->sorte == CS_METEO) && d->type != t1 && d->type != t2) continue; }
        c->deck[c->ndeck++] = k; }
}
static void duelNouveau(const char *nom, const char *sprite, int niveau, int champion, int argent, const char *deckIA, const char *cle, int entrainement) {
    duelCharger(); duelDeckDepart(); deckNettoyer(); if (P.ndeck < DR.deck) deckAuto(0);
    int mode = DU.mode, ret = DU.retour; (void)mode;
    memset(&DU.J, 0, sizeof DU.J); DU.tour = DU.num = DU.fini = DU.gagnant = DU.aDecide = 0; DU.sel = -1; DU.zone = 0; DU.cur = 0;
    DU.meteo = -1; DU.choixAtt = -1; DU.choixSel = 0; DU.ddIdx = -1; DU.special = DU.specialVoulu; DU.specialVoulu = 0; dStylesVider();
    if (!DU.enLigne) dGraine = (uint32_t)rand() * 2654435761u + 1;
    memset(DU.pop, 0, sizeof DU.pop);
    snprintf(DU.nom, sizeof DU.nom, "%s", nom); snprintf(DU.sprite, sizeof DU.sprite, "%s", sprite ? sprite : "");
    snprintf(DU.cle, sizeof DU.cle, "%s", cle ? cle : ""); DU.niveau = niveau; DU.champion = champion; DU.argent = argent; DU.entrainement = entrainement;
    for (int s = 0; s < 2; s++) { Camp *c = &DU.J[s]; c->pv = DR.pv + (s && niveau >= 3 && !DU.defiJour ? (niveau - 3) * 3 + 2 : 0); c->piege = c->terrain = -1;   /* les plus forts ont quelques PV de plus */ for (int i = 0; i < D_PL; i++) { c->pl[i].c = -1; c->pl[i].objet = -1; } }
    DU.revele = -1; DU.reveleT = 0;
    for (int i = 0; i < P.ndeck && DU.J[0].ndeck < 48; i++) { int k = cdIdx(P.deck[i]); if (k >= 0) DU.J[0].deck[DU.J[0].ndeck++] = k; }
    unsigned g = 0; for (const char *p = nom; *p; p++) g = g * 31 + (unsigned char)*p;
    if (DU.defiJour) {                    /* le défi du jour : le même deck imposé pour tout le monde, et un adversaire du jour */
        unsigned j = dJourGraine(); dGraine = j; dDeckDefi(&DU.J[0], (int)(j % 997));
        dGraine = j * 3 + 1; dDeckIA(&DU.J[1], "", 4, (int)((j / 997 + 5) % 997));
        dGraine = (uint32_t)rand() * 2654435761u + 1;
    } else dDeckIA(&DU.J[1], deckIA, niveau, (int)(g % 997));
    if (DU.route) routeDuelDecks();       /* la Route des Cartes : notre deck de route, nos PV, l'adversaire de l'étape */
    if (DU.draft) draftDuelDecks();       /* le draft : mon paquet contre celui d'un ami (duel_ligue.h) */
    for (int s = 0; s < 2; s++) { dMelanger(&DU.J[s]); for (int k = 0; k < DR.main; k++) dPioche(s); }
    DU.fini = 0; DU.mode = DM_JEU; DU.retour = ret; DU.debutT = 0; d3Fin();
    dDebutTour(0);
    if (DU.route) routeDebutDuel();
    sub = SUB_DUEL; musiqueMoment("duel", SONG_COMBAT); BRUIT("carte-melanger", sfx_encounter());
}
static void duelClasseurVerif(void);
static void duelTerminer(void) {
    DU.mode = DM_FIN; DU.gainPieces = 0; DU.gainCarte = -1; DU.gainTxt[0] = 0; DU.premiere = 0;
    if (DU.special >= 2) classeApres();   /* le duel classé, la coupe du week-end (duel_club.h) */
    else if (DU.route) routeApresDuel();       /* la Route des Cartes : ses propres récompenses */
    else if (DU.draft) draftApresDuel();  /* le draft entre amis (duel_ligue.h) */
    else if (DU.defiJour) {                    /* le défi du jour : gagné, un booster (ouvert en sortant) ; perdu, on peut réessayer */
        if (DU.gagnant == 0) { char j[16], cle[40]; jourCourant(j, sizeof j); snprintf(cle, sizeof cle, "defi-jour:%s", j); setDrap(cle); P.st[MI_JOUER]++;
            snprintf(DU.gainTxt, sizeof DU.gainTxt, "Défi réussi : un booster gratuit !"); }
    } else if (DU.enLigne) {              /* contre un ami : des pièces, pas de carte (on peut s'échanger les siennes) */
        if (DU.gagnant == 0) { DU.gainPieces = 100; P.argent += 100; P.st[MI_JOUER]++; snprintf(DU.gainTxt, sizeof DU.gainTxt, "+%d pièces", DU.gainPieces); }
    } else if (DU.gagnant == 0 && !DU.entrainement) {
        DU.premiere = DU.cle[0] && !hasDrap(DU.cle);
        DU.gainPieces = DU.argent > 0 ? DU.argent : 50 * DU.niveau; P.argent += DU.gainPieces;
        int r = DU.champion ? (DU.premiere ? CR_LEGENDAIRE : CR_RARE) : (DU.premiere ? CR_RARE : (rand() % 3 ? CR_COMMUNE : CR_RARE));
        DU.gainCarte = cdHasard(-1, r, 1);
        if (DU.gainCarte >= 0) { cdAjouter(CD[DU.gainCarte].id, 1); duelClasseurVerif(); }
        if (DU.cle[0]) setDrap(DU.cle);
        if (DU.champion && DU.premiere) setDrap("duel-champion");
        ligueApresVictoire();                 /* un badge de cartes, ou le titre du Grand Maître (duel_ligue.h) */
        P.st[MI_JOUER]++;
        snprintf(DU.gainTxt, sizeof DU.gainTxt, "+%d pièces", DU.gainPieces);
        if (DU.special == 1) clubApres();     /* le Club des Cartes (duel_club.h) */
    }
    if (DU.gagnant == 0 && !DU.entrainement && !DU.draft) { duel3dCharger(); size_t l = strlen(DU.gainTxt);
        if (d3Chance()) { boostersGagner(1); snprintf(DU.gainTxt + l, sizeof DU.gainTxt - l, "  -  et un booster !"); }
        defiEvent("gagner", 1); if (DU.J[0].pv >= 10) defiEvent("en-forme", 1); if (DU.special == 1) defiEvent("club", 1); }
    defiEvent("jouer", 1); if (DU.special == 2) defiEvent("classe", 1);
    if (!DU.route && !DU.draft) { compter("duel-joue", 1); if (DU.gagnant == 0) compter("duel-gagne", 1); }
    if (DU.gagnant == 0) DSON(SN_DUEL_VICTOIRE, sfx_level()); else DSON(SN_DUEL_DEFAITE, sfx_faint());
    toWorldSong(); sauverTout();
}

/* ---------------------------------------------------------------- le booster */
/* ouvrir un booster : sorte (BO_*), type (Élémentaire : le type choisi) ; il s'ouvre sur l'écran (sachet, puis cartes à retourner) */
static void duelBoosterSorte(int ext, int sorte, int type, int retour) {
    duelCharger(); if (ext < 0 || ext >= nexd) ext = dDerniereActive(); if (sorte < 0 || sorte >= BO_N) sorte = BO_STANDARD;
    if (sorte != BO_ELEMENTAIRE) type = -1;
    int n = DR.boN[sorte];
    DU.bn = 0; DU.boT = 0; DU.boOuvT = 0; DU.boPhase = 0; DU.boSorte = sorte; DU.boExt = ext; DU.magType = type; DU.retour = retour; DU.mode = DM_BOOSTER;
    for (int k = 0; k < n; k++) {
        int r, t = rand() % 100;
        if (sorte == BO_PREMIUM) r = k >= n - 3 ? (t < (k == n - 1 ? 40 : 15) ? CR_LEGENDAIRE : CR_RARE) : CR_COMMUNE;   /* 3 rares au moins */
        else if (k == n - 2) r = t < 12 ? CR_LEGENDAIRE : CR_RARE;                 /* l'avant-dernière : au moins rare */
        else if (k == n - 1) r = t < 5 ? CR_LEGENDAIRE : t < 30 ? CR_RARE : CR_COMMUNE;
        else r = CR_COMMUNE;
        int c = cdHasardType(ext, r, 0, type); if (c < 0) continue;
        int brille = rand() % DR.brille < (sorte == BO_PREMIUM ? 3 : 1);             /* une brillante : 1 sur 20 (3 sur 20 en Premium) */
        DU.boNouv[DU.bn] = !cdPossede(CD[c].id); DU.boBrille[DU.bn] = brille; DU.boRet[DU.bn] = 0; cdAjouterB(CD[c].id, 1, brille);
        DU.boVar[DU.bn] = dVarianteTirer(c, sorte == BO_PREMIUM); if (DU.boVar[DU.bn]) cdVarianteDonner(CD[c].id, DU.boVar[DU.bn]);      /* une variante rare (duel3d.h) */
        DU.bo[DU.bn++] = c;
    }
    compter("booster", 1); defiEvent("booster", 1);
    duelDeckDepart();             /* un tout premier booster acheté avant d'avoir des cartes : on reçoit aussi le deck de départ */
    sub = SUB_DUEL; sauverTout();
}
static void duelBooster(int ext, int retour) { duelBoosterSorte(ext, BO_STANDARD, -1, retour); }

/* ---------------------------------------------------------------- les joueurs de cartes du monde : cartes.h (des habitants HB_CARTES) */
static void duelPnjAjouter(void); static void duelDresseur(MObj *o);
static void duelOuvrir(int retour) { compter("ouvrir-cartes", 1); duelCharger(); int neuf = duelDeckDepart(); DU.retour = retour; DU.mode = DM_HUB; DU.hubSel = 0; sub = SUB_DUEL; sfx_ok();
    if (neuf) { toast("Tu reçois ton premier deck de 20 cartes !"); sauverTout(); } }

/* ---------------------------------------------------------------- dessin d'une carte */
static Col cdCouleur(int c) { return c >= 0 && (CD[c].sorte == CS_ANIMONE || CD[c].sorte == CS_TERRAIN) && CD[c].type >= 0 ? typeCol(CD[c].type)
                                   : c >= 0 && CD[c].sorte == CS_OBJET ? HEX(0xf2d49a) : c >= 0 && CD[c].sorte == CS_PIEGE ? HEX(0xb88ad6) : HEX(0xc9b8f0); }
static Col cdCadre(int r) { return r == CR_LEGENDAIRE ? HEX(0xe0a92a) : r == CR_RARE ? HEX(0x5b8fd6) : INK; }
/* les forces d'un type, en toutes lettres : « Super efficace contre : … », « Craint : … » */
static void dForces(int t, char *b, size_t n) {
    size_t l = 0; int k = 0; b[0] = 0; if (t < 0) return;
    l += snprintf(b + l, n - l, "Super efficace contre : ");
    for (int o = 0; o < NTYPES && l < n; o++) if (dMult(t, o) > 1) l += snprintf(b + l, n - l, "%s%s", k++ ? ", " : "", TYPES[o].nom);
    if (!k && l < n) l += snprintf(b + l, n - l, "rien");
    k = 0; if (l < n) l += snprintf(b + l, n - l, ".  Craint : ");
    for (int o = 0; o < NTYPES && l < n; o++) if (dMult(o, t) > 1) l += snprintf(b + l, n - l, "%s%s", k++ ? ", " : "", TYPES[o].nom);
    if (!k && l < n) l += snprintf(b + l, n - l, "rien");
    if (l < n) snprintf(b + l, n - l, ".");
}
/* ---------------------------------------------------------------- les images du duel (sur le NAS, comme toutes les images)
   persos/cartes-duel.png : la planche en pixel art (tools/art/cartes-duel.px.js, ×4) : en haut 9 cases 160×200
   (cadres commune, rare, légendaire, action, dos, place vide, objet, piège, terrain), puis les icônes 64×64, 12 par ligne.
   fonds/tapis-duel.png : la feutrine du tapis (tools/art/tapis-duel.tx.js), répétée en mosaïque.
   Sans ces fichiers (NAS pas à jour), le duel garde ses dessins en formes simples ; avec une ancienne planche (6 cases,
   22 icônes), les nouvelles cartes prennent le cadre des actions et des icônes proches. */
enum { DK_COMMUNE, DK_RARE, DK_LEGENDAIRE, DK_SORT, DK_DOS, DK_PLACE, DK_OBJET, DK_PIEGE, DK_TERRAIN, DK_METEO };
enum { IC_COUT, IC_ATTAQUE, IC_PV, IC_BOUCLIER, IC_PREMIER, IC_REGEN, IC_PIQUANT, IC_INTIMIDANT, IC_SOIN, IC_DEGATS, IC_DEGATS_TOUS,
       IC_SOIN_ANIMONES, IC_PIOCHE, IC_BOOST, IC_BULLE, IC_ENERGIE, IC_ENERGIE_VIDE, IC_ETOILE, IC_GEMME, IC_ZZZ, IC_PASTILLE_ATQ, IC_PASTILLE_PV,
       /* la deuxième planche (objets, pièges, terrains, évolutions) */
       IC_GRIFFE, IC_CAPE, IC_BAIE, IC_PLUME, IC_CARAPACE, IC_COURONNE, IC_FILET, IC_CONTRE, IC_EMBUSCADE, IC_MIROIR, IC_TERRAIN,
       IC_EVOLUTION, IC_ECHANGE, IC_CAPTURE, IC_PIEGE, IC_FORT, IC_FAIBLE,
       /* la troisième série (les extensions : états, mécaniques, pouvoirs) */
       IC_BRULURE, IC_POISON, IC_CROISSANCE, IC_FUREUR, IC_PLONGEE, IC_BATTERIE, IC_HARMONIE, IC_METEO, IC_GRANDIR, IC_ENERGIE_PLUS,
       IC_TOURBILLON, IC_POUVOIR, IC_N };
/* persos/cartes-brillantes.png : le cadre animé des cartes brillantes (des images 160×200 côte à côte) ;
   persos/symboles-editions.png : les symboles des éditions (carrés, côte à côte) ; persos/boosters-duel.png : les sachets (3 de 160×224) */
static Tex2 *dCartesTex = NULL, *dTapisTex = NULL, *dBrilleTex = NULL, *dSymbTex = NULL, *dSachetTex = NULL;     /* NULL : l'image manque */
static Tex2 dTexMem[5];
static int dTexGen = -1, dTapisW = 0, dTapisH = 0, dCartesW = 0, dCartesH = 0, dBrilleW = 0, dBrilleH = 0, dSymbW = 0, dSymbH = 0, dSachetW = 0, dSachetH = 0;
/* dans la version 3D, ces images sont dans contenu/duel/ (copiées d'Animone 2D par tools/copier_histoire.py) */
static Tex2 *dTexLire(int k, const char *nom, int *w, int *h, int nette) {
    if (dTexMem[k].tex) glDeleteTextures(1, &dTexMem[k].tex);
    dTexMem[k] = loadTex(nom, w, h); if (!dTexMem[k].tex) return NULL;
    if (nette) texNette(dTexMem[k]);       /* le pixel art reste net */
    return &dTexMem[k];
}
static void dTextures(void) {
    if (dTexGen == contenuGen) return;
    dTexGen = contenuGen;
    dCartesW = dCartesH = 0; dCartesTex = dTexLire(0, "duel/cartes-duel.png", &dCartesW, &dCartesH, 1);
    dTapisTex = dTexLire(1, "duel/tapis-duel.png", &dTapisW, &dTapisH, 0);
    dBrilleTex = dTexLire(2, "duel/cartes-brillantes.png", &dBrilleW, &dBrilleH, 1);
    dSymbTex = dTexLire(3, "duel/symboles-editions.png", &dSymbW, &dSymbH, 1);
    dSachetTex = dTexLire(4, "duel/boosters-duel.png", &dSachetW, &dSachetH, 1);
}
static void dImage(Tex2 *t, int sx, int sy, int sw, int sh, float x, float y, float w, float h, float alpha, Col teinte) {
    if (!t) return; texDessiner(*t, sx, sy, sw, sh, x, y, w, h, alpha, teinte);
}
/* le symbole d'une édition (centré en cx, cy) */
static void dSymbole(int e, float cx, float cy, float size, float alpha) {
    if (e < 0 || e >= nexd) return; dTextures(); int k = EXD[e].symbole;
    if (dSymbTex && dSymbH > 0 && (k + 1) * dSymbH <= dSymbW) { dImage(dSymbTex, k * dSymbH, 0, dSymbH, dSymbH, cx - size / 2, cy - size / 2, size, size, alpha, HEX(0xffffff)); return; }
    float ga = GA; GA = alpha * ga; fillCircle(cx, cy, size / 2, INK); fillCircle(cx, cy, size / 2 - size * 0.1f, EXD[e].coul);
    char b[4]; snprintf(b, sizeof b, "%d", e + 1); text(b, cx, cy, size * 0.6f, HEX(0xffffff), 1, size * 0.06f, INK); gflush(); GA = ga;
}
static void dPlanche(int sx, int sy, int sw, int sh, float x, float y, float w, float h, float alpha) {
    if (dCartesTex) texDessiner(*dCartesTex, sx, sy, sw, sh, x, y, w, h, alpha, HEX(0xffffff));
}
static void dCase(int k, float x, float y, float w, float h, float alpha) {
    if (k >= DK_OBJET && dCartesW < (k + 1) * 160) k = DK_SORT;                       /* ancienne planche : le cadre des actions */
    dPlanche(k * 160, 0, 160, 200, x, y, w, h, alpha);
}
static void dIcone(int i, float cx, float cy, float size, float alpha) {
    if (i >= IC_GRIFFE && dCartesH < 200 + (i / 12 + 1) * 64) {                    /* ancienne planche : une icône proche */
        static const int ANC[IC_N - IC_GRIFFE] = {IC_BOOST, IC_BULLE, IC_SOIN, IC_PREMIER, IC_BOUCLIER, IC_ETOILE, IC_BOUCLIER, IC_PIQUANT,
                                                  IC_DEGATS, IC_BULLE, IC_GEMME, IC_ETOILE, IC_PIOCHE, IC_ETOILE, IC_GEMME, IC_BOOST, IC_ZZZ,
                                                  IC_DEGATS, IC_PIQUANT, IC_REGEN, IC_BOOST, IC_BULLE, IC_ENERGIE, IC_ETOILE, IC_GEMME, IC_BOOST, IC_ENERGIE,
                                                  IC_BULLE, IC_ETOILE};
        i = ANC[i - IC_GRIFFE];
        if (i >= IC_GRIFFE && dCartesH < 200 + (i / 12 + 1) * 64) i = IC_ETOILE; }
    dPlanche((i % 12) * 64, 200 + (i / 12) * 64, 64, 64, cx - size / 2, cy - size / 2, size, size, alpha);
}
static int dIconeCap(int cap) { static const int T[CA_N] = {-1, IC_PREMIER, IC_BOUCLIER, IC_REGEN, IC_PIQUANT, IC_INTIMIDANT,
                                                              IC_CROISSANCE, IC_FUREUR, IC_PLONGEE, IC_BATTERIE, IC_HARMONIE, IC_PLONGEE}; return cap > 0 && cap < CA_N ? T[cap] : -1; }
static int dIconeEffet(const CarteD *d) {
    static const int T[CE_N] = {IC_SOIN, IC_DEGATS, IC_DEGATS_TOUS, IC_SOIN_ANIMONES, IC_PIOCHE, IC_BOOST, IC_BULLE, IC_ECHANGE, IC_CAPTURE,
                                IC_BAIE, IC_GRIFFE, IC_CAPE, IC_PLUME, IC_COURONNE, IC_FILET, IC_CONTRE, IC_EMBUSCADE, IC_MIROIR, IC_TERRAIN,
                                IC_ZZZ, IC_POISON, IC_BRULURE, IC_GRANDIR, IC_ENERGIE_PLUS, IC_TOURBILLON, IC_METEO,
                                IC_PIQUANT, IC_REGEN, IC_ENERGIE_PLUS, IC_PIOCHE, IC_TERRAIN, IC_TERRAIN, IC_TERRAIN, IC_METEO, IC_METEO, IC_METEO,
                                IC_SOIN_ANIMONES, IC_ENERGIE, IC_TOURBILLON, IC_ZZZ, IC_ENERGIE_PLUS};
    if (d->effet == CE_OB_PV && d->val >= 5) return IC_CARAPACE;
    return d->effet >= 0 && d->effet < CE_N ? T[d->effet] : IC_SOIN;
}
static int dCaseSorte(int sorte) { return sorte == CS_OBJET ? DK_OBJET : sorte == CS_PIEGE ? DK_PIEGE : sorte == CS_TERRAIN ? DK_TERRAIN : sorte == CS_METEO ? DK_METEO : DK_SORT; }
/* un nombre sur une icône (coût, attaque, PV) : blanc bordé d'encre */
static void dNombre(int v, float cx, float cy, float size, Col c) { char b[8]; snprintf(b, sizeof b, "%d", v); text(b, cx, cy, size, c, 1, size * 0.11f, INK); }
/* une petite pastille ×2 (orange) ou ×½ (bleu-gris) */
static void dBadgeMult(float m, float cx, float cy, float size) {
    if (m > 1) pastille("x2", cx, cy, size, HEX(0xff9a3d)); else if (m < 1) pastille("x1/2", cx, cy, size, HEX(0xa8b4cc));
}

/* la carte dessinée en formes simples (sans la planche cartes-duel.png sur le NAS). Une carte (x, y : en haut à gauche). p : l'Animone posé (attaque et PV du moment), ou NULL. cachee : le dos. */
static void dessinCarteSimple(int c, float x, float y, float w, float h, const PoseD *p, int cachee, float alpha) {
    float k = w / 150.f; GA = alpha;
    if (cachee) {
        fillRRect(x - 3 * k, y - 3 * k, w + 6 * k, h + 6 * k, 14 * k, INK);
        gradRRect(x, y, w, h, 12 * k, HEX(0x9b8cff), HEX(0x6a5acd));
        strokeRRect(x + 8 * k, y + 8 * k, w - 16 * k, h - 16 * k, 10 * k, 3 * k, RGBA(255, 255, 255, 0.6f));
        starShape(x + w / 2, y + h / 2, 26 * k, HEX(0xffe39a)); gflush(); GA = 1; return;
    }
    if (c < 0 || c >= ncd) { GA = 1; return; }
    CarteD *d = &CD[c]; Col tc = cdCouleur(c), cadre = cdCadre(d->rarete);
    fillRRect(x - 4 * k, y - 4 * k, w + 8 * k, h + 8 * k, 15 * k, cadre);
    gradRRect(x, y, w, h, 12 * k, SHADE(tc, 0.55f), SHADE(tc, 0.1f));
    fillRRect(x + 6 * k, y + 30 * k, w - 12 * k, h * 0.5f, 10 * k, RGBA(255, 255, 255, 0.55f));
    /* le nom, en haut */
    float ts = 17 * k; char nom[40]; snprintf(nom, sizeof nom, "%s", d->nom);
    while (textW(nom, ts) > w - 44 * k && ts > 11 * k) ts -= 1;
    text(nom, x + w / 2 + 10 * k, y + 17 * k, ts, INK, 1, 0, INK);
    /* le coût, en haut à gauche */
    fillCircle(x + 14 * k, y + 15 * k, 17 * k, INK); fillCircle(x + 14 * k, y + 15 * k, 14.5f * k, HEX(0x4fa8f0));
    char b[16]; snprintf(b, sizeof b, "%d", d->cout); text(b, x + 14 * k, y + 15 * k, 21 * k, HEX(0xffffff), 1, 1.5f * k, INK);
    if (d->rarete == CR_LEGENDAIRE) starShape(x + w - 12 * k, y + 34 * k, 9 * k, HEX(0xffd23f));
    else if (d->rarete == CR_RARE) fillCircle(x + w - 12 * k, y + 34 * k, 5 * k, HEX(0x5b8fd6));
    if (d->sorte == CS_ANIMONE) {
        drawEsp(d->esp, x + w / 2, y + h * 0.63f, h * 0.42f, 0, alpha, HEX(0xffffff));
        if (d->cap) { pastille(CA_NOM[d->cap], x + w / 2, y + h * 0.7f, 12.5f * k, p && p->bouclier && d->cap == CA_BOUCLIER ? SHADE(SKY, 0.2f) : CREAM); }
        else if (d->type >= 0 && k > 0.8f) text(TYPES[d->type].nom, x + w / 2, y + h * 0.7f, 13 * k, DOUX2, 1, 0, INK);
        if (d->evoDe >= 0 && !p) { snprintf(b, sizeof b, "Évol. %d", d->coutEvo); pastille(b, x + w / 2, y + 40 * k, 11 * k, HEX(0xffe39a)); }
        int atq = p ? p->atq : d->atq, pv = p ? p->pv : d->pv;
        fillCircle(x + 18 * k, y + h - 18 * k, 18 * k, INK); fillCircle(x + 18 * k, y + h - 18 * k, 15.5f * k, atq > d->atq ? HEX(0xff9a3d) : HEX(0xf2c53d));
        snprintf(b, sizeof b, "%d", atq); text(b, x + 18 * k, y + h - 18 * k, 22 * k, INK, 1, 0, INK);
        fillCircle(x + w - 18 * k, y + h - 18 * k, 18 * k, INK); fillCircle(x + w - 18 * k, y + h - 18 * k, 15.5f * k, p && p->pv < p->max ? HEX(0xf08a8a) : HEX(0x7fd6a8));
        snprintf(b, sizeof b, "%d", pv); text(b, x + w - 18 * k, y + h - 18 * k, 22 * k, INK, 1, 0, INK);
        if (p && p->bouclier) strokeRRect(x - 2 * k, y - 2 * k, w + 4 * k, h + 4 * k, 13 * k, 4 * k, RGBA(120, 190, 255, 0.9f));
        text("ATQ", x + 18 * k, y + h - 42 * k, 10 * k, DOUX2, 1, 0, INK); text("PV", x + w - 18 * k, y + h - 42 * k, 10 * k, DOUX2, 1, 0, INK);
    } else {
        drawUI(d->effet == CE_SOIN || d->effet == CE_SOIN_ANIMONES || d->effet == CE_OB_PV ? UI_COEUR : d->effet == CE_PIOCHE || d->effet == CE_ECHANGE ? UI_CARNET
               : d->effet == CE_BOUCLIER || d->sorte == CS_PIEGE || d->effet == CE_OB_CAPE ? UI_SAUVER : UI_ATTAQUE, x + w / 2, y + h * 0.36f, 56 * k);
        GA = alpha; wrapText(d->texte, x + 10 * k, y + h * 0.6f, w - 20 * k, 13.5f * k, INK, 16 * k, -1, 1);
        text(CS_NOM[d->sorte], x + w / 2, y + h - 14 * k, 12 * k, DOUX2, 1, 0, INK);
    }
    gflush(); GA = 1;
}

/* une carte (x, y : en haut à gauche). p : l'Animone posé (attaque et PV du moment), ou NULL. cachee : le dos.
   Le cadre en pixel art fait 40×50 « pixels » : u est la taille d'un de ces pixels à l'écran. */
/* le reflet d'une carte brillante : le cadre animé (persos/cartes-brillantes.png), sinon un arc-en-ciel qui tourne autour */
static void dBrillance(float x, float y, float w, float h, float alpha) {
    dTextures(); int n = dBrilleTex && dBrilleH > 0 ? dBrilleW / (dBrilleH * 4 / 5) : 0;
    if (n > 0) { int fw = dBrilleW / n, f = (int)(gTime * 8) % n; dImage(dBrilleTex, f * fw, 0, fw, dBrilleH, x, y, w, h, alpha, HEX(0xffffff)); return; }
    static const unsigned C[6] = {0xff6b8a, 0xffb34d, 0xfff06b, 0x6bf0a0, 0x6bc8ff, 0xb98aff};
    float ga = GA; float k = w / 150.f;
    for (int q = 0; q < 6; q++) { GA = alpha * ga; strokeRRect(x - (2 + q * 0.6f) * k, y - (2 + q * 0.6f) * k, w + (4 + q * 1.2f) * k, h + (4 + q * 1.2f) * k, 14 * k, 1.6f * k,
                                                   WITHA(HEX(C[(q + (int)(gTime * 6)) % 6]), 0.75f)); }
    for (int q = 0; q < 4; q++) { float t = fmodf(gTime * 0.7f + q * 0.25f, 1.f), px = x + w * (0.15f + 0.7f * fmodf(q * 0.37f + t * 0.3f, 1.f)), py = y + h * (0.1f + 0.8f * t);
        GA = alpha * ga * sinf(t * 3.14159f); starShape(px, py, 7 * k, HEX(0xfffbe0)); }
    gflush(); GA = ga;
}
/* la ligne de la plaque du bas : l'attaque spéciale (énergie + nom), sinon le pouvoir, sinon l'attaque */
static void dPlaqueAttaque(const CarteD *d, float x, float y, float w, float u, float k) {
    int ic; char nom[40]; int cout = -1;
    if (d->natt >= 2) { ic = IC_ENERGIE; cout = d->att[1].cout; snprintf(nom, sizeof nom, "%s", d->att[1].nom); }
    else if (d->pouvoir) { ic = IC_POUVOIR; snprintf(nom, sizeof nom, "%s", PO_NOM[d->pouvoir]); }
    else { ic = IC_ATTAQUE; snprintf(nom, sizeof nom, "%s", d->att[0].nom); }
    float ts = 12 * k, place = w - 14 * u; while (textW(nom, ts) > place && ts > 7 * k) ts -= 0.5f;
    float tw = textW(nom, ts), x0 = x + w / 2 - (tw + 6 * u) / 2;
    float ga = GA; dIcone(ic, x0 + 2.2f * u, y, 5.2f * u, ga); GA = ga;
    if (cout >= 0) { char b[4]; snprintf(b, sizeof b, "%d", cout); dNombre(cout, x0 + 2.2f * u, y + 0.2f * u, 10 * k, HEX(0xffffff)); (void)b; }
    text(nom, x0 + 5.5f * u, y + 0.1f * u, ts, INK, 0, 0, INK);
}
static void dessinCarteEx(int c, float x, float y, float w, float h, const PoseD *p, int cachee, float alpha, int brille); static void dessinCarteMoi(int c, float x, float y, float w, float h, const PoseD *p, float alpha);
static Col dVarTeinte(int v);       /* la teinte de l'image 2D d'une variante */
static void dessinCarte(int c, float x, float y, float w, float h, const PoseD *p, int cachee, float alpha) { dessinCarteEx(c, x, y, w, h, p, cachee, alpha, 0); }
static void dessinCarteEx(int c, float x, float y, float w, float h, const PoseD *p, int cachee, float alpha, int brille) {
    dTextures();
    if (!dCartesTex) { dessinCarteSimple(c, x, y, w, h, p, cachee, alpha); if (brille && !cachee) dBrillance(x, y, w, h, alpha); return; }
    float u = w / 40.f, k = w / 150.f;
    if (cachee) { GA = 1; dCase(DK_DOS, x, y, w, h, alpha); return; }
    if (c < 0 || c >= ncd) return;
    CarteD *d = &CD[c]; Col tc = cdCouleur(c);
    GA = alpha;
    /* le fond de la fenêtre : la couleur du type (un dégradé), puis le cadre par-dessus */
    gradRRect(x + 3 * u, y + 3 * u, w - 6 * u, h - 6 * u, 2 * u, SHADE(tc, 0.5f), SHADE(tc, -0.05f));
    fillCircle(x + w / 2, y + 26 * u, 11 * u, RGBA(255, 255, 255, 0.28f));         /* une lueur derrière l'Animone */
    gflush();
    dCase(d->sorte == CS_ANIMONE ? d->rarete : dCaseSorte(d->sorte), x, y, w, h, 1);
    /* le nom, dans le bandeau du haut */
    float ts = 16 * k; char nom[40]; snprintf(nom, sizeof nom, "%s", d->nom);
    while (textW(nom, ts) > w - 22 * u && ts > 10 * k) ts -= 1;
    text(nom, x + w / 2 + 3 * u, y + 7.5f * u, ts, INK, 1, 0, INK);
    if (d->sorte == CS_ANIMONE) {
        if (!dSansImage) drawEsp(d->esp, x + w / 2, y + (d->cap ? 33 : 36) * u, (d->cap ? 20 : 22) * u, 0, alpha, dVarTeinte(dVarCarte));
        /* la capacité : une étiquette (icône + nom) en bas du dessin ; le type : sur la plaque du bas */
        int ic = dIconeCap(d->cap);
        if (ic >= 0) {
            float ts2 = 12 * k, place = w - 10 * u; while (textW(CA_NOM[d->cap], ts2) + 7 * u > place && ts2 > 8 * k) ts2 -= 0.5f;
            float tw = textW(CA_NOM[d->cap], ts2), lw = tw + 8 * u, x0 = x + w / 2 - lw / 2;
            GA = alpha; fillRRect(x0 - 0.5f * u, y + 30.5f * u, lw + u, 6 * u, 3 * u, INK);
            fillRRect(x0, y + 31 * u, lw, 5 * u, 2.5f * u, p && p->bouclier && d->cap == CA_BOUCLIER ? HEX(0xcfe6ff) : HEX(0xfff6e0));
            dIcone(ic, x0 + 3.2f * u, y + 33.5f * u, 5.5f * u, 1);
            text(CA_NOM[d->cap], x0 + 6.5f * u, y + 33.6f * u, ts2, INK, 0, 0, INK);
        }
        /* la plaque du bas : l'attaque spéciale, le pouvoir ou l'attaque (le détail : au toucher) */
        GA = alpha; dPlaqueAttaque(d, x, y + 41.7f * u, w, u, k);
        /* les états de l'Animone posée : brûlée, empoisonnée, endormie, sous l'eau */
        if (p) { float ix = x + 6.5f * u, iy = y + 16 * u; GA = 1;
            if (p->brule > 0) { dIcone(IC_BRULURE, ix, iy, 8 * u, alpha); iy += 7 * u; }
            if (p->poison) { dIcone(IC_POISON, ix, iy, 8 * u, alpha); iy += 7 * u; }
            if (p->dort > 0 || p->bloque) { dIcone(IC_ZZZ, ix, iy, 8 * u, alpha); iy += 7 * u; }
            if (p->plonge) { GA = alpha * 0.35f; fillRRect(x + 4 * u, y + 12 * u, w - 8 * u, 25 * u, 2 * u, HEX(0x2f6fb0)); gflush(); GA = 1;
                dIcone(IC_PLONGEE, x + w / 2, y + 24 * u, 10 * u, alpha); }
            if (d->pouvoir && d->cap) dIcone(IC_POUVOIR, x + w - 6 * u, y + 35 * u, 6 * u, alpha); }
        else if (d->pouvoir && d->cap) { GA = 1; dIcone(IC_POUVOIR, x + w - 6 * u, y + 15 * u, 6 * u, alpha); }
        /* une évolution : son petit coût d'évolution sous la gemme */
        if (d->evoDe >= 0 && !p) { char ev[8]; snprintf(ev, sizeof ev, "%d", d->coutEvo);
            GA = alpha; fillRRect(x + 1.2f * u, y + 12.4f * u, 9.6f * u, 5.6f * u, 2.8f * u, INK); fillRRect(x + 1.7f * u, y + 12.9f * u, 8.6f * u, 4.6f * u, 2.3f * u, HEX(0xfff1c0));
            GA = 1; dIcone(IC_EVOLUTION, x + 4.3f * u, y + 15.2f * u, 6 * u, alpha);
            GA = alpha; text(ev, x + 8.1f * u, y + 15.3f * u, 15 * k, INK, 1, 0, INK); }
        /* l'attaque (épée, en bas à gauche) et les PV (cœur, en bas à droite) */
        int atq = p ? p->atq : d->atq, pv = p ? p->pv : d->pv;
        if (p) for (int s = 0; s < 2; s++) for (int i = 0; i < D_PL; i++) if (&DU.J[s].pl[i] == p) atq = dAtq(s, i);   /* avec le terrain */
        dIcone(IC_PASTILLE_ATQ, x + 4.5f * u, y + 45 * u, 12 * u, 1); dIcone(IC_ATTAQUE, x + 1.5f * u, y + 41.5f * u, 6 * u, 1);
        dNombre(atq, x + 4.7f * u, y + 45.3f * u, 24 * k, atq > d->atq ? HEX(0xffb060) : atq < d->atq ? HEX(0xc0c8d8) : HEX(0xffffff));
        dIcone(IC_PASTILLE_PV, x + w - 4.5f * u, y + 45 * u, 12 * u, 1);
        dNombre(pv, x + w - 4.5f * u, y + 44.8f * u, 24 * k, p && p->pv < p->max ? HEX(0xffd0d0) : HEX(0xffffff));
        if (p && p->objet >= 0) { GA = 1; dIcone(dIconeEffet(&CD[p->objet]), x + w - 6 * u, y + 26 * u, 9 * u, alpha); }
        if (p && p->bouclier) { dIcone(IC_BULLE, x + w - 6 * u, y + 17 * u, 9 * u, 0.9f);
            GA = alpha; strokeRRect(x - u, y - u, w + 2 * u, h + 2 * u, 3 * u, u, RGBA(140, 200, 255, 0.9f)); gflush(); }
    } else {
        dIcone(dIconeEffet(d), x + w / 2, y + 18.5f * u, 11 * u, 1);
        /* le texte de la carte, centré dans un cadre clair en bas du dessin (plus petit s'il est long) */
        float ts2 = 12.5f * k, lh = ts2 * 1.15f; int n = wrapText(d->texte, 0, 0, w - 12 * u, ts2, INK, lh, -1, 0);
        while (n * lh > 11.5f * u && ts2 > 8 * k) { ts2 -= 0.5f; lh = ts2 * 1.15f; n = wrapText(d->texte, 0, 0, w - 12 * u, ts2, INK, lh, -1, 0); }
        GA = alpha; fillRRect(x + 5 * u, y + 25 * u, w - 10 * u, 11.5f * u, 2 * u, RGBA(255, 250, 235, 0.92f));
        wrapText(d->texte, x + 6 * u, y + 30.75f * u - (n - 1) * lh / 2, w - 12 * u, ts2, INK, lh, -1, 1);
        text((d->sorte == CS_TERRAIN || d->sorte == CS_METEO) && d->type >= 0 ? TYPES[d->type].nom : CS_NOM[d->sorte], x + w / 2, y + 41.7f * u, 12 * k, DOUX2, 1, 0, INK);
    }
    /* le symbole de l'édition et le numéro (« 042/100 ») sur la bordure du bas, si la carte est assez grande */
    if (w >= 140 && !p && d->ext >= 0 && d->ext < nexd) { char nb[16]; snprintf(nb, sizeof nb, "%03d/%03d", d->num, EXD[d->ext].n);
        float tw = textW(nb, 8.5f * k); GA = alpha; fillRRect(x + w / 2 - tw / 2 - 5 * u, y + 46.4f * u, tw + 8 * u, 3.4f * u, 1.7f * u, RGBA(27, 22, 48, 0.85f));
        dSymbole(d->ext, x + w / 2 - tw / 2 - 2.6f * u, y + 48.1f * u, 3 * u, alpha); GA = alpha;
        text(nb, x + w / 2 + 1.5f * u, y + 48.1f * u, 8.5f * k, HEX(0xfff6e0), 1, 0, INK); }
    /* le coût : la gemme bleue en haut à gauche */
    GA = 1; dIcone(IC_COUT, x + 4.5f * u, y + 5 * u, 11 * u, alpha);
    GA = alpha; dNombre(d->cout, x + 4.5f * u, y + 5.2f * u, 21 * k, HEX(0xffffff));
    /* la rareté, sur le côté droit du bandeau */
    if (d->rarete == CR_LEGENDAIRE) { GA = 1; dIcone(IC_ETOILE, x + w - 5 * u, y + 7.5f * u, 7 * u, alpha); }
    else if (d->rarete == CR_RARE) { GA = 1; dIcone(IC_GEMME, x + w - 5 * u, y + 7.5f * u, 6 * u, alpha); }
    gflush(); GA = 1;
    if (brille) dBrillance(x, y, w, h, alpha);
    if (dVarCarte) dVarianteCadre(dVarCarte, x, y, w, h, alpha);
}

/* ---------------------------------------------------------------- l'écran : mise à jour */
static int dMainJouable(int k) { return dJouable(0, k); }
/* pourquoi une carte de la main ne se joue pas (un petit message) */
static const char *dPourquoi(int k) {
    Camp *c = &DU.J[0]; const CarteD *d = &CD[c->main[k]]; int evo = 0;
    if (d->sorte == CS_ANIMONE && d->evoDe >= 0) for (int i = 0; i < D_PL; i++) if (c->pl[i].c >= 0 && CD[c->pl[i].c].esp == d->evoDe) evo = 1 + (c->pl[i].tours >= 1);
    if (evo == 2 && d->coutEvo > c->energie) return "Pas assez d'énergie pour la faire évoluer.";
    if (d->cout > c->energie && !(evo == 2 && d->coutEvo <= c->energie)) return "Pas assez d'énergie pour cette carte.";
    switch (d->sorte) {
    case CS_ANIMONE: if (evo == 1) return "Sa forme de base doit rester un tour sur le tapis avant d'évoluer.";
        return dPlaceLibre(0) < 0 ? "Tes trois places sont prises." : c->poses >= DR.poses ? "Une seule Animone posée par tour !" : "Pas de place pour elle.";
    case CS_OBJET: return "Il faut une de tes Animones sans objet.";
    case CS_PIEGE: return "Tu as déjà un piège posé.";
    case CS_TERRAIN: return "Ce terrain est déjà en place.";
    }
    if (d->effet == CE_CAPTURE) return dPlaceLibre(0) < 0 ? "Il te faut une place libre." : "Aucune Animone adverse assez faible.";
    if (d->effet == CE_ECHANGE) return "Aucune Animone à reprendre.";
    return "Tu ne peux pas la jouer maintenant.";
}
/* les actions du joueur (côté 0) : jouées ici, et envoyées à l'autre joueur quand on joue en ligne */
static void dEnvoyerAction(const char *a); static void dQuitterEnLigne(int abandon);
static int dMoiJouer(int k, int t) { return dJouer(0, k, t); }
static void dMoiAttaquer(int i, int k) {
    if (!dAttaqueOk(0, i, k)) { sfx_back(); toast("Pas assez d'énergie pour cette attaque."); return; }
    dAttaquerAvec(0, i, k); DU.choixAtt = -1;
}
/* toucher une Animone prête : une seule attaque, elle part ; deux, on choisit */
static void dMoiAttaque(int i) {
    const CarteD *d = &CD[DU.J[0].pl[i].c];
    if (d->natt > 1) { DU.choixAtt = i; DU.choixSel = dAttaqueOk(0, i, 1) ? 1 : 0; sfx_move(); return; }
    dMoiAttaquer(i, 0);
}
/* la fenêtre du choix de l'attaque */
#define D_CH_X (W / 2.f - 280)
#define D_CH_Y 200.f
static void dChoixRect(int k, float *x, float *y, float *w, float *h) {
    if (k < 2) { *x = D_CH_X + 30; *y = D_CH_Y + 70 + k * 104.f; *w = 500; *h = 92; }
    else { *x = W / 2.f - 110; *y = D_CH_Y + 292; *w = 220; *h = 56; }
}
static void dChoixUpdate(void) {
    int i = DU.choixAtt;
    if (!dPeutAttaquer(0, i)) { DU.choixAtt = -1; return; }
    if (DIN.up || DIN.left) { DU.choixSel = (DU.choixSel + 2) % 3; sfx_move(); }
    if (DIN.down || DIN.right) { DU.choixSel = (DU.choixSel + 1) % 3; sfx_move(); }
    int pick = DIN.ok ? DU.choixSel : -1;
    for (int k = 0; k < 3; k++) { float x, y, w, h; dChoixRect(k, &x, &y, &w, &h); if (tapIn(x, y, w, h)) pick = k; }
    if (pick == 2 || DIN.back || (DIN.tap && pick < 0)) { DU.choixAtt = -1; sfx_back(); return; }
    if (pick >= 0) dMoiAttaquer(i, pick);
}
static void dChoixDraw(void) {
    int i = DU.choixAtt; if (i < 0 || DU.J[0].pl[i].c < 0) return;
    const CarteD *d = &CD[DU.J[0].pl[i].c]; char b[160];
    fillRect(0, 0, W, DH, RGBA(20, 14, 40, 0.55f));
    panel(D_CH_X, D_CH_Y, 560, 370, 26);
    snprintf(b, sizeof b, "%s attaque :", d->nom); text(b, W / 2, D_CH_Y + 36, 24, INK, 1, 0, INK);
    for (int k = 0; k < 2; k++) { float x, y, w, h; dChoixRect(k, &x, &y, &w, &h); float m; int bl;
        int n = dDegatsAvec(0, i, k, &m, &bl), ok = dAttaqueOk(0, i, k);
        button("", x, y, w, h, DU.choixSel == k && !touchMode, !ok ? GRIS : k ? HEX(0xffd6a0) : HEX(0xd6ecff));
        const AttD *a = &d->att[k];
        if (k == 0) snprintf(b, sizeof b, "%s", a->nom[0] ? a->nom : "Attaque");
        else snprintf(b, sizeof b, "%s  (%d énergie)", a->nom, a->cout);
        text(b, x + w / 2, y + 30, 22, INK, 1, 0, INK);
        if (bl) snprintf(b, sizeof b, "Le bouclier arrête le coup");
        else { int l = snprintf(b, sizeof b, "%d dégâts%s", n, m > 1 ? " (x2)" : m < 1 ? " (x1/2)" : "");
            if (k && a->effet) snprintf(b + l, sizeof b - l, ", %s", AE_NOM[a->effet]); }
        text(b, x + w / 2, y + 64, 17, ok ? DOUX2 : HEX(0x8a8296), 1, 0, INK); }
    float x, y, w, h; dChoixRect(2, &x, &y, &w, &h); button("Annuler", x, y, w, h, DU.choixSel == 2 && !touchMode, GRIS);
}
static void dChoisirMain(int k) {           /* toucher (ou A) sur une carte de la main */
    Camp *c = &DU.J[0]; if (k < 0 || k >= c->nmain) return;
    if (!dJouable(0, k)) { sfx_back(); toast(dPourquoi(k)); DU.sel = -1; return; }
    int l[2 * D_PL], n = dBesoinCible(0, k) ? dCibles(0, k, l) : 0;
    if (!dBesoinCible(0, k) || (n == 1 && DU.sel == k)) { if (dMoiJouer(k, n ? l[0] : -1)) sfx_ok(); DU.sel = -1; DU.zone = 0; DU.cur = 0; return; }
    if (DU.sel == k) { toast("Choisis où la jouer : les places qui brillent."); return; }
    DU.sel = k; BRUIT("carte-prendre", sfx_move());
}
static void dFinTour(void) { if (DU.tour != 0 || DU.fini) return; BRUIT("carte-tour-adverse", sfx_ok()); DU.sel = -1; DU.choixAtt = -1; if (DU.enLigne) dEnvoyerAction("f"); DU.iaT = 0.6f; dDebutTour(1); }
static void dAbandon(int pick) { if (pick == 0) { DU.fini = 1; DU.gagnant = 1; if (DU.enLigne) dEnvoyerAction("x"); } }
/* le petit mot sur une Animone posée : sa capacité, son objet, et ses forces contre celle d'en face */
static void dInfoPose(int s, int i) {
    const PoseD *p = &DU.J[s].pl[i]; if (p->c < 0) return;
    const CarteD *d = &CD[p->c]; char b[240]; int l = snprintf(b, sizeof b, "%s", d->nom);
    if (d->cap) l += snprintf(b + l, sizeof b - l, " - %s : %s", CA_NOM[d->cap], CA_AIDE[d->cap]);
    if (p->objet >= 0 && l < (int)sizeof b) l += snprintf(b + l, sizeof b - l, " - Objet : %s", CD[p->objet].nom);
    if (s == 0 && !p->pret && l < (int)sizeof b) l += snprintf(b + l, sizeof b - l, " - Il attaquera au prochain tour.");
    else if (s == 0 && p->aAttaque && l < (int)sizeof b) l += snprintf(b + l, sizeof b - l, " - Il a déjà attaqué.");
    toast(b);
}
/* le tour du joueur : au doigt et à la manette */
static void dJoueur(void) {
    Camp *c = &DU.J[0];
    float fx, fy, fw, fh; dFinRect(&fx, &fy, &fw, &fh);
    if (DU.sel >= c->nmain) DU.sel = -1;
    if (DU.choixAtt >= 0) { dChoixUpdate(); return; }
    /* au doigt */
    if (DIN.tap) {
        if (tapIn(fx, fy, fw, fh)) { dFinTour(); return; }
        if (tapIn(20, 20, 150, 52)) { static const char *ch[2] = {"Abandonner", "Continuer"}; dlgChoix("", "Abandonner le duel ?", ch, 2, dAbandon); return; }
        for (int k = c->nmain - 1; k >= 0; k--) { float x = dMainX(k, c->nmain) - 65, y = D_MAIN_Y - (DU.sel == k ? 30 : 0);
            if (tapIn(x, y, 130, 175)) { DU.zone = 0; DU.cur = k; dChoisirMain(k); return; } }
        for (int cote = 0; cote < 2; cote++) for (int i = 0; i < D_PL; i++) {
            if (!tapIn(dLaneX(i) - DCW / 2, dLaneY(cote), DCW, DCH)) continue;
            int t = cote * D_PL + i;
            if (DU.sel >= 0 && dCibleOk(0, DU.sel, t)) { if (dMoiJouer(DU.sel, t)) sfx_ok(); DU.sel = -1; return; }
            DU.sel = -1;
            if (!cote && dPeutAttaquer(0, i)) { dMoiAttaque(i); return; }
            dInfoPose(cote, i); return; }
        DU.sel = -1; return;
    }
    /* à la manette : zone 0 la main, 1 les places (ou les cibles de la carte choisie), 2 « Fin du tour » */
    if (DIN.menu) { dFinTour(); return; }
    if (DU.zone == 0) {
        if (c->nmain) { if (DIN.left) { DU.cur = (DU.cur + c->nmain - 1) % c->nmain; BRUIT("carte-choisir", sfx_move()); } if (DIN.right) { DU.cur = (DU.cur + 1) % c->nmain; BRUIT("carte-choisir", sfx_move()); } }
        if (DU.cur >= c->nmain) DU.cur = c->nmain ? c->nmain - 1 : 0;
        if (DIN.up) { DU.zone = 1; DU.cur = 1; DU.sel = -1; sfx_move(); return; }
        if (DIN.ok && c->nmain) { int k = DU.cur; dChoisirMain(k); if (DU.sel == k) { DU.zone = 1; DU.cur = 0; } }
        if (DIN.back) { static const char *ch[2] = {"Abandonner", "Continuer"}; dlgChoix("", "Abandonner le duel ?", ch, 2, dAbandon); }
    } else if (DU.zone == 1 && DU.sel >= 0) {               /* choisir la cible de la carte */
        int l[2 * D_PL], n = dCibles(0, DU.sel, l);
        if (!n) { DU.zone = 0; DU.cur = DU.sel; DU.sel = -1; return; }
        if (DU.cur >= n) DU.cur = 0;
        if (DIN.left || DIN.up) { DU.cur = (DU.cur + n - 1) % n; sfx_move(); } if (DIN.right || DIN.down) { DU.cur = (DU.cur + 1) % n; sfx_move(); }
        if (DIN.ok) { int k = DU.sel; if (dMoiJouer(k, l[DU.cur])) sfx_ok(); DU.sel = -1; DU.zone = 0; DU.cur = 0; }
        if (DIN.back) { DU.zone = 0; DU.cur = DU.sel; DU.sel = -1; BRUIT("carte-ranger", sfx_back()); }
    } else if (DU.zone == 1) {
        if (DIN.left) { DU.cur = (DU.cur + 2) % 3; sfx_move(); } if (DIN.right) { if (DU.cur == 2) { DU.zone = 2; } else DU.cur = (DU.cur + 1) % 3; sfx_move(); }
        if (DIN.down) { DU.zone = 0; DU.cur = 0; sfx_move(); return; }
        if (DIN.up) { dInfoPose(1, DU.cur); }
        if (DIN.ok) { if (dPeutAttaquer(0, DU.cur)) dMoiAttaque(DU.cur); else if (c->pl[DU.cur].c >= 0) dInfoPose(0, DU.cur); else sfx_back(); }
        if (DIN.back) { DU.zone = 0; DU.cur = 0; sfx_back(); }
    } else {
        if (DIN.left || DIN.back) { DU.zone = 1; DU.cur = 2; sfx_move(); }
        if (DIN.down) { DU.zone = 0; DU.cur = 0; sfx_move(); }
        if (DIN.ok) { dFinTour(); DU.zone = 0; DU.cur = 0; }
    }
}
/* ---------------------------------------------------------------- l'écran du deck : des filtres, la collection, la liste du deck
   À la manette, quatre zones (DU.dz) : 0 les filtres, 1 la grille de la collection, 2 la liste du deck, 3 les boutons du deck.
   Grille : A ajoute la carte au deck, Y la montre en grand. Liste : A retire un exemplaire, Y la montre en grand. B revient à la grille, puis quitte.
   Au doigt : toucher une carte l'ajoute, « Voir » la montre en grand, « - » la retire du deck, toucher un filtre ouvre ses choix. */
enum { DFI_SORTE, DFI_COUT, DFI_TYPE, DFI_EDITION, DFI_CARTES, DFI_RARETE, DFI_N };
static const char *DFI_NOM[DFI_N] = {"Sorte", "Coût", "Type", "Édition", "Cartes", "Rareté"};
static const char *DFI_RARES[6] = {"Toutes", "Communes", "Rares", "Légendaires", "Brillantes", "Variantes"};
static const char *DFI_CARTESN[4] = {"Les miennes", "Toutes", "Dans le deck", "Hors du deck"};
static const char *DFI_SORTES[CS_N] = {"Animones", "Actions", "Objets", "Pièges", "Terrains", "Météo"};
#define D_PANW 330.f
#define D_DL_Y 252.f                  /* la liste du deck : première ligne, pas, lignes visibles */
#define D_DL_PAS 48.f
#define D_DL_N 6
static float dPanX(void) { return W - D_PANW - 20; }
static int dGrilleCols(void) { int n = (int)((dPanX() - 40 + 2) / 172); return n < 3 ? 3 : n > 7 ? 7 : n; }
#define D_G_LIGNES 2
static void dGrilleRect(int k, float *x, float *y) { int cols = dGrilleCols(); *x = 40 + (k % cols) * 172.f; *y = 168 + (k / cols) * 236.f; }
static void dFiltreRect(int f, float *x, float *w) { *w = (dPanX() - 40 - 20 - 10 * (DFI_N - 1)) / DFI_N; *x = 40 + f * (*w + 10); }
#define D_F_Y 86.f
static int dFiltreN(int f) { return f == DFI_SORTE ? CS_N + 1 : f == DFI_COUT ? 7 : f == DFI_TYPE ? NTYPES + 1 : f == DFI_EDITION ? nexd + 1 : f == DFI_RARETE ? 6 : 4; }
static int dFiltreVal(int f) { return f == DFI_SORTE ? DU.fSorte : f == DFI_COUT ? DU.fCout : f == DFI_TYPE ? DU.fType : f == DFI_EDITION ? DU.ext + 1 : f == DFI_RARETE ? DU.fRare : DU.fCartes; }
static int dFiltreDefaut(int f) { (void)f; return 0; }     /* 0 : tout (« Cartes » : les miennes) */
static void dFiltreMettre(int f, int v) {
    if (v < 0 || v >= dFiltreN(f)) v = 0;
    if (f == DFI_SORTE) DU.fSorte = v; else if (f == DFI_COUT) DU.fCout = v; else if (f == DFI_TYPE) DU.fType = v; else if (f == DFI_EDITION) DU.ext = v - 1; else if (f == DFI_RARETE) DU.fRare = v; else DU.fCartes = v;
    DU.page = 0; DU.gsel = 0;
}
static void dFiltreTexte(int f, int v, char *b, size_t n) {
    if (f == DFI_SORTE) snprintf(b, n, "%s", v > 0 && v <= CS_N ? DFI_SORTES[v - 1] : "Toutes");
    else if (f == DFI_COUT) { if (!v) snprintf(b, n, "Tous"); else if (v == 6) snprintf(b, n, "5 et plus"); else snprintf(b, n, "%d", v - 1); }
    else if (f == DFI_TYPE) snprintf(b, n, "%s", v > 0 && v <= NTYPES ? TYPES[v - 1].nom : "Tous");
    else if (f == DFI_EDITION) snprintf(b, n, "%s", v > 0 && v <= nexd ? EXD[v - 1].nom : "Toutes");
    else if (f == DFI_RARETE) snprintf(b, n, "%s", DFI_RARES[v >= 0 && v < 6 ? v : 0]);
    else snprintf(b, n, "%s", DFI_CARTESN[v & 3]);
}
/* une carte passe-t-elle les filtres ? */
static int dGarde(int c) {
    const CarteD *d = &CD[c]; int a = cdPossede(d->id);
    if (d->vis && !a) return 0;
    if (DU.ext >= 0 && d->ext != DU.ext) return 0;
    if (DU.fSorte && d->sorte != DU.fSorte - 1) return 0;
    if (DU.fCout && (DU.fCout == 6 ? d->cout < 5 : d->cout != DU.fCout - 1)) return 0;
    if (DU.fType && d->type != DU.fType - 1) return 0;
    if (DU.fCartes != 1 && !a) return 0;
    if (DU.fRare && (DU.fRare <= 3 ? d->rarete != DU.fRare - 1 : DU.fRare == 4 ? !cdBrillantes(d->id) : !cdVariantes(d->id))) return 0;
    if (DU.fCartes == 2 && !cdDansDeck(d->id)) return 0;
    if (DU.fCartes == 3 && cdDansDeck(d->id)) return 0;
    return 1;
}
static int dListe(int *l) { int n = 0; for (int c = 0; c < ncd; c++) if (dGarde(c)) l[n++] = c; return n; }
/* le deck, une ligne par carte (et son nombre d'exemplaires), rangé par coût, puis par sorte, puis par nom */
static int dDeckLignes(int *l, int *nb) {
    int n = 0;
    for (int i = 0; i < P.ndeck; i++) { int c = cdIdx(P.deck[i]); if (c < 0) continue;
        int q = 0; while (q < n && l[q] != c) q++;
        if (q < n) { nb[q]++; continue; }
        l[n] = c; nb[n++] = 1; }
    for (int i = 1; i < n; i++) for (int j = i; j > 0; j--) {
        const CarteD *a = &CD[l[j - 1]], *b = &CD[l[j]];
        int avant = a->cout != b->cout ? a->cout > b->cout : a->sorte != b->sorte ? a->sorte > b->sorte : strcmp(a->nom, b->nom) > 0;
        if (!avant) break;
        int t = l[j]; l[j] = l[j - 1]; l[j - 1] = t; t = nb[j]; nb[j] = nb[j - 1]; nb[j - 1] = t; }
    return n;
}
static int dDeckAjouter(int c) {
    if (P.ndeck >= DR.deck) { sfx_back(); toast("Ton deck est complet. Retire d'abord une carte (liste à droite)."); return 0; }
    int n = cdDansDeck(CD[c].id);
    if (n >= cdPossede(CD[c].id)) { sfx_back(); toast(cdPossede(CD[c].id) ? "Tu n'en as pas d'autre exemplaire." : "Tu n'as pas encore cette carte."); return 0; }
    char b[80];
    if (n >= DR.copies) { sfx_back(); snprintf(b, sizeof b, "Pas plus de %d exemplaires d'une carte dans le deck.", DR.copies); toast(b); return 0; }
    if (CD[c].sorte == CS_ANIMONE && cdDeckAnimones() >= DR.animones) { sfx_back(); snprintf(b, sizeof b, "Pas plus de %d Animones dans le deck : ajoute des objets, pièges, actions ou terrains.", DR.animones); toast(b); return 0; }
    snprintf(P.deck[P.ndeck++], sizeof P.deck[0], "%s", CD[c].id); BRUIT("carte-prendre", sfx_ok()); return 1;
}
static int dDeckRetirer(int c) {
    for (int i = P.ndeck - 1; i >= 0; i--) if (!strcmp(P.deck[i], CD[c].id)) { for (int q = i; q < P.ndeck - 1; q++) memcpy(P.deck[q], P.deck[q + 1], sizeof P.deck[0]); P.ndeck--; BRUIT("carte-ranger", sfx_back()); return 1; }
    return 0;
}
/* les six boutons du deck (2 × 3) */
#define DB_H 44.f
enum { DB_COMPLETER, DB_CONSEILS, DB_DEPARTS, DB_DECKS, DB_VIDER, DB_RETOUR, DB_N };
static void dBoutonRect(int k, float *x, float *y, float *w) { *w = (D_PANW - 50) / 2; *x = dPanX() + 20 + (k % 2) * (*w + 10); *y = DH - 158 + (k / 2) * 49.f; }
/* la fenêtre des choix d'un filtre : 4 colonnes */
static void dFChoixRect(int v, int nv, float *x, float *y) { int lignes = (nv + 3) / 4; *x = W / 2.f - 490 + (v % 4) * 245.f; *y = DH / 2.f - lignes * 40.f + 20 + (v / 4) * 80.f; }
static void dkOuvrir(void);          /* Mes decks (route.h : il faut la liste de vivant.h) */
static void dDeckQuitter(void) {
    if (P.ndeck < DR.deck) { deckAuto(0); toast(P.ndeck < DR.deck ? "Ton deck n'a pas 20 cartes : il te faut plus de cartes (boosters, duels)." : "Ton deck n'avait pas 20 cartes : il a été complété."); }
    sauverTout(); DU.mode = DM_HUB; DU.fpop = 0; sfx_back();
}
static void dDeckBouton(int k) {
    if (k == DB_COMPLETER) { if (P.ndeck >= DR.deck) { sfx_back(); toast("Ton deck est déjà complet."); return; }
        int avant = P.ndeck; deckAuto(0); sfx_ok();
        char b[120]; snprintf(b, sizeof b, P.ndeck > avant ? "%d carte%s ajoutée%s parmi tes meilleures." : "Plus aucune carte à ajouter : il t'en faut d'autres (boosters, duels).", P.ndeck - avant, P.ndeck - avant > 1 ? "s" : "", P.ndeck - avant > 1 ? "s" : ""); toast(b); }
    else if (k == DB_VIDER) {
        if (!P.ndeck) { sfx_back(); return; }
        if (gTime - DU.viderT > 3) { DU.viderT = gTime; sfx_move(); toast("Encore une fois pour vider tout le deck."); return; }
        P.ndeck = 0; DU.viderT = -10; DU.dlSel = 0; DU.dlHaut = 0; sfx_back(); toast("Deck vidé : « Compléter » le refait avec tes meilleures cartes."); }
    else if (k == DB_DECKS) { sfx_ok(); dkOuvrir(); }
    else if (k == DB_CONSEILS) { sfx_ok(); DU.mode = DM_CONSEILS; }
    else if (k == DB_DEPARTS) { sfx_ok(); DU.mode = DM_DEPARTS; }
    else dDeckQuitter();
}
static int dDeckUpdate(void) {
    static int l[MAXCD], dl[MAXCD], dnb[MAXCD];
    int n = dListe(l), nl = dDeckLignes(dl, dnb), cols = dGrilleCols(), parPage = cols * D_G_LIGNES, pages = (n + parPage - 1) / parPage; if (pages < 1) pages = 1;
    if (DU.page >= pages) DU.page = pages - 1;
    float rx = dPanX();
    if (DU.detail >= 0) {         /* la carte en grand : ajouter / retirer */
        int c = DU.detail;
        if (DIN.left || DIN.right || DIN.up || DIN.down) { DU.dsel ^= 1; sfx_move(); }
        if (tapIn(W / 2 + 40, 250, 300, 80) || (DIN.ok && DU.dsel == 0)) { dDeckAjouter(c); return 0; }
        if (tapIn(W / 2 + 40, 350, 300, 80) || (DIN.ok && DU.dsel == 1)) { dDeckRetirer(c); return 0; }
        if (DIN.back || DIN.y || DIN.tap) { DU.detail = -1; sfx_back(); }
        return 0;
    }
    if (DU.fpop) {                /* les choix d'un filtre */
        int f = DU.fpop - 1, nv = dFiltreN(f);
        if (DIN.left && DU.fpSel > 0) { DU.fpSel--; sfx_move(); } if (DIN.right && DU.fpSel < nv - 1) { DU.fpSel++; sfx_move(); }
        if (DIN.up && DU.fpSel >= 4) { DU.fpSel -= 4; sfx_move(); } if (DIN.down && DU.fpSel + 4 < nv) { DU.fpSel += 4; sfx_move(); }
        int pick = DIN.ok ? DU.fpSel : -1;
        for (int v = 0; v < nv; v++) { float x, y; dFChoixRect(v, nv, &x, &y); if (tapIn(x, y, 230, 64)) pick = v; }
        if (pick >= 0) { dFiltreMettre(f, pick); DU.fpop = 0; sfx_ok(); return 0; }
        if (DIN.back || DIN.tap) { DU.fpop = 0; sfx_back(); }
        return 0;
    }
    if (DU.dlSel >= nl) DU.dlSel = nl - 1; if (DU.dlSel < 0) DU.dlSel = 0;
    if (DU.dlHaut > nl - D_DL_N) DU.dlHaut = nl - D_DL_N; if (DU.dlHaut < 0) DU.dlHaut = 0;
    int k0 = DU.page * parPage;
    /* ---- au doigt */
    for (int f = 0; f < DFI_N; f++) { float x, w; dFiltreRect(f, &x, &w); if (tapIn(x, D_F_Y, w, 64)) { DU.dz = 0; DU.fsel = f; DU.fpop = f + 1; DU.fpSel = dFiltreVal(f); sfx_ok(); return 0; } }
    for (int k = 0; k < parPage && k0 + k < n; k++) { float x, y; dGrilleRect(k, &x, &y);
        if (tapIn(x + 150 - 64, y - 6, 70, 48)) { DU.gsel = k; DU.detail = l[k0 + k]; DU.dsel = 0; sfx_ok(); return 0; }        /* « Voir » */
        if (tapIn(x, y, 150, 232)) { DU.gsel = k; if (dDeckAjouter(l[k0 + k])) duelPop(x + 75, y + 60, "+1", MINT); return 0; } }
    for (int i = 0; i < D_DL_N && DU.dlHaut + i < nl; i++) { float y = D_DL_Y + i * D_DL_PAS;
        if (tapIn(rx + D_PANW - 88, y - 2, 70, D_DL_PAS)) { DU.dlSel = DU.dlHaut + i; dDeckRetirer(dl[DU.dlHaut + i]); return 0; }
        if (tapIn(rx + 14, y, D_PANW - 100, D_DL_PAS - 4)) { DU.dlSel = DU.dlHaut + i; DU.detail = dl[DU.dlHaut + i]; DU.dsel = 1; sfx_ok(); return 0; } }
    if (DIN.held && DIN.hx > rx && DIN.hy > D_DL_Y && DIN.hy < D_DL_Y + D_DL_N * D_DL_PAS && DIN.glisseY) {      /* glisser la liste du deck */
        DU.dlGl += DIN.glisseY;
        while (DU.dlGl > D_DL_PAS * 0.6f && DU.dlHaut > 0) { DU.dlHaut--; DU.dlGl -= D_DL_PAS * 0.6f; }
        while (DU.dlGl < -D_DL_PAS * 0.6f && DU.dlHaut < nl - D_DL_N) { DU.dlHaut++; DU.dlGl += D_DL_PAS * 0.6f; } }
    else if (!DIN.held) DU.dlGl = 0;
    if (nl > D_DL_N && tapIn(rx + 14, D_DL_Y + D_DL_N * D_DL_PAS, D_PANW - 28, 30)) { DU.dlHaut = DU.dlHaut + D_DL_N >= nl ? 0 : DU.dlHaut + D_DL_N; sfx_move(); }
    for (int k = 0; k < DB_N; k++) { float x, y, w; dBoutonRect(k, &x, &y, &w); if (tapIn(x, y, w, DB_H)) { DU.dz = 3; DU.bsel = k; dDeckBouton(k); return 0; } }
    if (DU.page > 0 && tapIn(40, DH - 76, 100, 64)) { DU.page--; DU.gsel = 0; BRUIT("carte-page", sfx_move()); }
    if (DU.page < pages - 1 && tapIn(rx - 120 - 20, DH - 76, 100, 64)) { DU.page++; DU.gsel = 0; BRUIT("carte-page", sfx_move()); }
    if (DIN.tap) return 0;
    /* ---- à la manette */
    if (DIN.lb && DU.page > 0) { DU.page--; DU.gsel = 0; DU.dz = 1; BRUIT("carte-page", sfx_move()); }
    if (DIN.rb && DU.page < pages - 1) { DU.page++; DU.gsel = 0; DU.dz = 1; BRUIT("carte-page", sfx_move()); }
    if (DU.dz == 0) {             /* les filtres */
        if (DIN.left && DU.fsel > 0) { DU.fsel--; sfx_move(); } if (DIN.right && DU.fsel < DFI_N - 1) { DU.fsel++; sfx_move(); }
        if (DIN.down) { DU.dz = 1; DU.gsel = DU.fsel < cols ? DU.fsel : cols - 1; sfx_move(); }
        if (DIN.ok) { DU.fpop = DU.fsel + 1; DU.fpSel = dFiltreVal(DU.fsel); sfx_ok(); }
        if (DIN.y) { int f = DU.fsel; if (dFiltreVal(f) != dFiltreDefaut(f)) { dFiltreMettre(f, dFiltreDefaut(f)); sfx_back(); } }
        if (DIN.back) { DU.dz = 1; sfx_back(); }
    } else if (DU.dz == 1) {      /* la grille */
        if (DIN.left) { if (DU.gsel % cols) DU.gsel--; else if (DU.page > 0) { DU.page--; DU.gsel += cols - 1; } sfx_move(); }
        if (DIN.right) { if (DU.gsel % cols < cols - 1 && k0 + DU.gsel + 1 < n) DU.gsel++; else { DU.dz = nl ? 2 : 3; DU.bsel = 0; } sfx_move(); }
        if (DIN.up) { if (DU.gsel >= cols) DU.gsel -= cols; else { DU.dz = 0; DU.fsel = DU.gsel % cols < DFI_N ? DU.gsel % cols : DFI_N - 1; } sfx_move(); }
        if (DIN.down && DU.gsel + cols < parPage && k0 + DU.gsel + cols < n) { DU.gsel += cols; sfx_move(); }
        if (DU.gsel < 0) DU.gsel = 0; if (k0 + DU.gsel >= n) DU.gsel = n - k0 - 1; if (DU.gsel < 0) DU.gsel = 0;
        if (DIN.ok && n) { float x, y; dGrilleRect(DU.gsel, &x, &y); if (dDeckAjouter(l[k0 + DU.gsel])) duelPop(x + 75, y + 60, "+1", MINT); }
        if (DIN.y && n) { DU.detail = l[k0 + DU.gsel]; DU.dsel = 0; sfx_ok(); }
        if (DIN.back) dDeckQuitter();
    } else if (DU.dz == 2) {      /* la liste du deck */
        if (DIN.up) { if (DU.dlSel > 0) DU.dlSel--; else DU.dz = 0; sfx_move(); }
        if (DIN.down) { if (DU.dlSel < nl - 1) DU.dlSel++; else { DU.dz = 3; DU.bsel = 0; } sfx_move(); }
        if (DIN.left) { DU.dz = 1; sfx_move(); }
        if (DIN.ok && nl) { dDeckRetirer(dl[DU.dlSel]); }
        if (DIN.y && nl) { DU.detail = dl[DU.dlSel]; DU.dsel = 1; sfx_ok(); }
        if (DIN.back) { DU.dz = 1; sfx_back(); }
        if (!nl && DU.dz == 2) DU.dz = 3;
        if (DU.dlSel < DU.dlHaut) DU.dlHaut = DU.dlSel; if (DU.dlSel >= DU.dlHaut + D_DL_N) DU.dlHaut = DU.dlSel - D_DL_N + 1;
    } else {                      /* les boutons du deck */
        if (DIN.left) { if (DU.bsel % 2) DU.bsel--; else DU.dz = 1; sfx_move(); }
        if (DIN.right && DU.bsel % 2 == 0) { DU.bsel++; sfx_move(); }
        if (DIN.up) { if (DU.bsel >= 2) DU.bsel -= 2; else if (nl) { DU.dz = 2; DU.dlSel = nl - 1; } sfx_move(); }
        if (DIN.down && DU.bsel < DB_N - 2) { DU.bsel += 2; sfx_move(); }
        if (DIN.ok) dDeckBouton(DU.bsel);
        else if (DIN.back) { DU.dz = 1; sfx_back(); }
    }
    return 0;
}
static int dMagasinUpdate(void); static int dBoosterUpdate(float dt); static int dClasseurUpdate(void); static int dEditionsUpdate(void);
static int dAmisUpdate(void); static int dTrocUpdate(float dt); static int dAttenteUpdate(float dt); static void dEnLigneMaj(float dt);
static void dMagasinDraw(void); static void dBoosterDraw(void); static void dClasseurDraw(void); static void dEditionsDraw(void);
static void dAmisDraw(void); static void dTrocDraw(void); static void dAttenteDraw(void); static void duelDefiJour(void); static int duelDefiFait(void);
static void duelClasseurVerif(void); static void dDefiTypes(int *t1, int *t2); static void dNetTour(float dt);
static void dEnvoyerAction(const char *a); static void dQuitterEnLigne(int abandon);
/* le hub : les entrées du menu des cartes */
enum { HB_DECK, HB_CLASSEUR, HB_BOOSTERS, HB_DEFI, HB_CLASSE, HB_COUPE, HB_AMIS, HB_BOURSE, HB_ENTRAINEMENT, HB_LIGUE, HB_DRAFT, HB_SCELLE, HB_EDITIONS, HB_REGLES, HB_QUITTER, HB_N };
static const char *HB_NOM[HB_N] = {"Mes cartes et mon deck", "Mon album", "Boosters", "Défis du jour", "Duel classé", "Coupe du week-end", "Jouer contre un ami", "Bourse d'échange", "Entraînement",
                                   "La ligue des cartes", "Draft entre amis", "Tournoi scellé", "Les éditions", "Les règles", "Quitter"};
#define HB_L 272.f
#define HB_H 88.f
static void dHubRect(int k, float *x, float *y) { *x = W / 2.f - 1.5f * HB_L - 12 + (k % 3) * (HB_L + 12); *y = 106 + (k / 3) * (HB_H + 12); }
static int dReglesPage = 0;      /* les règles : 2 pages (le duel, puis les attaques, pouvoirs et éditions) */
/* renvoie 1 quand on quitte l'écran des cartes */
static int duelUpdate(float dt) {
    duelCharger();
    for (int i = 0; i < 16; i++) if (DU.pop[i].t > 0) { DU.pop[i].t -= dt; DU.pop[i].y -= 40 * dt; }
    if (DU.banT > 0) DU.banT -= dt;
    if (dRecompT > 0) dRecompT -= dt;
    if (DU.enLigne) dEnLigneMaj(dt);
    switch (DU.mode) {
    case DM_HUB: {
        if (DIN.up) { DU.hubSel = (DU.hubSel + HB_N - 3) % HB_N; sfx_move(); } if (DIN.down) { DU.hubSel = (DU.hubSel + 3) % HB_N; sfx_move(); }
        if (DIN.left) { DU.hubSel = (DU.hubSel + HB_N - 1) % HB_N; sfx_move(); } if (DIN.right) { DU.hubSel = (DU.hubSel + 1) % HB_N; sfx_move(); }
        int pick = DIN.ok ? DU.hubSel : -1;
        for (int k = 0; k < HB_N; k++) { float x, y; dHubRect(k, &x, &y); if (tapIn(x, y, HB_L, HB_H)) pick = k; }
        if (pick >= 0) DU.hubSel = pick;
        if (pick == HB_DECK) { compter("ouvrir-deck", 1); DU.mode = DM_DECK; DU.page = 0; DU.gsel = 0; DU.detail = -1; DU.ext = -1; DU.fSorte = DU.fCout = DU.fType = DU.fCartes = DU.fRare = 0; DU.dz = 1; DU.fpop = 0; DU.dlSel = 0; DU.dlHaut = 0; DU.viderT = -10; sfx_ok(); }
        else if (pick == HB_CLASSEUR) { DU.mode = DM_CLASSEUR; DU.detail = -1; DU.classPage = 0; DU.gsel = 0; sfx_ok(); }
        else if (pick == HB_BOOSTERS) { if (boostersGardes()) { sfx_ok(); dStockOuvrir(); } else duelMagasin(DU.retour); }
        else if (pick == HB_DEFI) { DU.mode = DM_DEFIS; sfx_ok(); }
        else if (pick == HB_CLASSE || pick == HB_COUPE) classeOuvrir(pick == HB_COUPE);
        else if (pick == HB_BOURSE) bourseOuvrir();
        else if (pick == HB_SCELLE) scelleOuvrir();
        else if (pick == HB_AMIS) { DU.mode = DM_AMIS; DU.amiSel = 0; sfx_ok(); }
        else if (pick == HB_ENTRAINEMENT) duelNouveau("Partenaire d'entraînement", "", 1 + (P.ndeck % 2), 0, 0, "", "", 1);
        else if (pick == HB_EDITIONS) { DU.mode = DM_EDITIONS; sfx_ok(); }
        else if (pick == HB_LIGUE) { DU.mode = DM_LIGUE; sfx_ok(); }
        else if (pick == HB_DRAFT) draftOuvrir();
        else if (pick == HB_REGLES) { DU.mode = DM_REGLES; sfx_ok(); }
        else if (pick == HB_QUITTER || DIN.back || tapIn(50, 20, 170, 56)) { sfx_back(); return 1; }
        return 0; }
    case DM_MAGASIN: return dMagasinUpdate();
    case DM_CLASSEUR: return dClasseurUpdate();
    case DM_EDITIONS: return dEditionsUpdate();
    case DM_AMIS: return dAmisUpdate();
    case DM_TROC: return dTrocUpdate(dt);
    case DM_ATTENTE: return dAttenteUpdate(dt);
    case DM_LIGUE: return ligueUpdate();
    case DM_DRAFT: return draftUpdate(dt);
    case DM_REGLES: if (DIN.back || ((DIN.ok || DIN.tap) && dReglesPage)) { DU.mode = DM_HUB; dReglesPage = 0; sfx_back(); } else if (DIN.ok || DIN.tap || DIN.right) { dReglesPage = 1; sfx_move(); } return 0;
    case DM_DECK: return dDeckUpdate();
    case DM_BOOSTER: return dBoosterUpdate(dt);
    case DM_STOCK: return dStockUpdate();
    case DM_DEFIS: return dDefisUpdate();
    case DM_CONSEILS: return dConseilsUpdate();
    case DM_DEPARTS: return dDepartsUpdate();
    case DM_CHOISIR: return dPickUpdate();
    case DM_CLASSE: return classeUpdate(dt);
    case DM_BOURSE: return bourseUpdate();
    case DM_FIN:
        if (DIN.ok || DIN.tap || DIN.back) { sfx_ok();
            if (DU.special >= 2) { int cp = DU.special == 3; if (DU.enLigne) dQuitterEnLigne(0); DU.special = 0; classeOuvrir(cp); return 0; }      /* le duel classé, la coupe */
            if (DU.route) { if (DU.enLigne) dQuitterEnLigne(0); DU.route = 0; sub = SUB_ROUTE; return 0; }
            if (DU.draft) { DU.draft = 0; DU.mode = DM_DRAFT; return 0; }      /* retour au draft (duel_ligue.h) */   /* une ronde du tournoi en direct : on quitte le duel en ligne */
            if (DU.defiJour) { int gagne = DU.gagnant == 0; DU.defiJour = 0; if (gagne) { duelBoosterSorte(dDerniereActive(), BO_STANDARD, -1, DU.retour); DU.defiJour = 1; return 0; } DU.mode = DM_HUB; return 0; }
            if (DU.enLigne) { dQuitterEnLigne(0); return 1; }
            if (DU.entrainement) { DU.mode = DM_HUB; return 0; } return 1; }
        return 0;
    }
    /* DM_JEU */
    d3Avancer(dt); if (d3Maj(dt)) return 0;                /* une scène 3D (carte posée, attaque) : le duel attend qu'elle finisse */
    DU.debutT += dt;
    for (int s = 0; s < 2; s++) { Camp *c = &DU.J[s]; c->choc = fmaxf(0, c->choc - dt * 3);
        c->piegeT = fmaxf(0, c->piegeT - dt * 3);
        for (int i = 0; i < D_PL; i++) { PoseD *p = &c->pl[i]; p->coup = fmaxf(0, p->coup - dt * 3); p->choc = fmaxf(0, p->choc - dt * 3); p->arrive = fmaxf(0, p->arrive - dt * 4); } }
    if (DU.reveleT > 0) DU.reveleT -= dt;
    if (DU.fini) { if (!DU.aDecide) { DU.aDecide = 1; DU.iaT = 1.0f; } DU.iaT -= dt; if (DU.iaT <= 0) duelTerminer(); return 0; }
    if (DU.tour == 1 && DU.enLigne) { dNetTour(dt); return 0; }    /* l'ami joue chez lui : on rejoue ses actions */
    if (DU.tour == 1) {               /* l'ordinateur prend son temps, pour qu'on voie ce qu'il fait */
        DU.iaT -= dt; if (DU.iaT > 0) return 0;
        DU.iaT = 0.7f;
        if (!dIAAction(1) && !DU.fini) dDebutTour(0);
        return 0;
    }
    dJoueur();
    return 0;
}

/* ---------------------------------------------------------------- l'écran : dessin */
static void dFond(void) {
    dTextures();
    if (dTapisTex && dTapisW > 0 && dTapisH > 0) {                       /* la feutrine, en mosaïque, puis un peu d'ombre sur les bords */
        float tw = dTapisW * 1.f, th = dTapisH * 1.f;
        for (float y = 0; y < DH; y += th) for (float x = 0; x < W; x += tw) texDessiner(*dTapisTex, 0, 0, dTapisW, dTapisH, x, y, tw, th, 1, HEX(0xffffff));
        gradRectV(0, 0, W, 110, RGBA(20, 14, 40, 0.55f), RGBA(20, 14, 40, 0));
        gradRectV(0, DH - 120, W, 120, RGBA(20, 14, 40, 0), RGBA(20, 14, 40, 0.5f));
        return;
    }
    gradRectV(0, 0, W, DH, HEX(0x2f2a55), HEX(0x5a4a8a));
    for (int k = 0; k < 16; k++) { float x = fmodf(k * 173 + gTime * 12, W + 100) - 50, y = 40 + (k * 97) % (DH - 80); fillCircle(x, y, 3, RGBA(255, 255, 255, 0.35f)); }
}
static void dCamp(int s) {
    Camp *c = &DU.J[s]; float y = s ? 90 : 300, ch = c->choc * 8 * sinf(gTime * 60); char b[64];
    panelCol(20 + ch, y, 230, 186, 22, s ? HEX(0xe6defa) : HEX(0xffeef4));
    text(s ? DU.nom : (EL.nom[0] ? EL.nom : "Toi"), 135 + ch, y + 24, textW(s ? DU.nom : EL.nom, 20) > 210 ? 15 : 20, INK, 1, 0, INK);
    drawUI(UI_COEUR, 62 + ch, y + 74, 52);
    snprintf(b, sizeof b, "%d", c->pv < 0 ? 0 : c->pv); text(b, 150 + ch, y + 74, 46, c->pv <= 5 ? HEX(0xd9534f) : INK, 1, 0, INK);
    snprintf(b, sizeof b, "Deck : %d", c->ndeck); text(b, 135, y + 116, 17, DOUX2, 1, 0, INK);
    if (s) { snprintf(b, sizeof b, "Main : %d", c->nmain); text(b, 135, y + 138, 17, DOUX2, 1, 0, INK); }
    else { snprintf(b, sizeof b, "Énergie %d / %d (+%d par tour)", c->energie, DR.energie, DR.gain); text(b, 135, y + 138, 14, DOUX2, 1, 0, INK); }
    /* l'énergie : des petits cristaux (elle se garde d'un tour à l'autre) */
    float pas = DR.energie > 7 ? 196.f / DR.energie : 28.f;
    for (int k = 0; k < DR.energie; k++) { float ex = 135 - pas * (DR.energie - 1) / 2.f + k * pas, ey = y + 164;
        if (dCartesTex) { dIcone(k < c->energie ? IC_ENERGIE : IC_ENERGIE_VIDE, ex, ey, 28, k < c->energie ? 1 : 0.45f); continue; }
        fillCircle(ex, ey, 11, INK); fillCircle(ex, ey, 9, k < c->energie ? HEX(0x4fa8f0) : HEX(0xd8d0e6)); }
    /* entre le panneau et les places : le piège (face cachée) et le terrain */
    float cx = dCoinX();
    if (c->piege >= 0) { float sc = 1 + c->piegeT * 0.3f, w = 58 * sc, h = 72 * sc;
        dessinCarte(-1, cx - w / 2, y + 12 - (h - 72) / 2, w, h, NULL, 1, 1);
        if (dCartesTex) dIcone(IC_PIEGE, cx, y + 48, 30, 1); else text("?", cx, y + 48, 30, HEX(0xffffff), 1, 2, INK);
        text(s ? "Piège ?" : CD[c->piege].nom, cx, y + 98, 14, HEX(0xffffff), 1, 1.5f, INK); }
    if (c->terrain >= 0) { const CarteD *t = &CD[c->terrain]; Col tc = t->type >= 0 ? typeCol(t->type) : CREAM;
        float ty = y + 116; panelCol(cx - 62, ty, 124, 62, 14, SHADE(tc, 0.35f));
        if (dCartesTex) dIcone(IC_TERRAIN, cx - 42, ty + 31, 32, 1);
        float ts = 14; while (textW(t->nom, ts) > 80 && ts > 10) ts -= 0.5f;
        text(t->nom, cx + 14, ty + 20, ts, INK, 1, 0, INK);
        snprintf(b, sizeof b, t->effet == CE_TE_SOIN ? "+%d PV %s" : t->effet == CE_TE_ABRI ? "-%d dégât %s" : t->effet == CE_TE_SOURCE ? "+%d énergie %s" : "+%d %s", t->val, t->type >= 0 ? TYPES[t->type].nom : ""); dTexteFit(b, cx + 16, ty + 42, 13, 82, DOUX2, 1, 0); }
}
/* la carte choisie dans la main, et la cible t (côté * 3 + place) : est-ce une cible possible ? */
static int dEstCible(int cote, int i) { return DU.sel >= 0 && DU.tour == 0 && !DU.fini && dCibleOk(0, DU.sel, cote * D_PL + i); }
static void dPlace(int s, int i) {
    float x = dLaneX(i) - DCW / 2.f, y = dLaneY(s); PoseD *p = &DU.J[s].pl[i]; char b[60];
    int vise = dEstCible(s, i);
    int focus = 0;
    if (DU.zone == 1 && !touchMode && DU.tour == 0) {
        if (DU.sel >= 0) { int l[2 * D_PL], n = dCibles(0, DU.sel, l); focus = n && DU.cur < n && l[DU.cur] == s * D_PL + i; }
        else focus = s == 0 && DU.cur == i; }
    fillRRect(x - 4, y - 4, DCW + 8, DCH + 8, 16, vise ? WITHA(FOCUS, 0.45f + 0.25f * sinf(gTime * 6)) : RGBA(255, 255, 255, 0.12f));
    strokeRRect(x - 4, y - 4, DCW + 8, DCH + 8, 16, focus ? 5 : 3, focus ? FOCUS : RGBA(255, 255, 255, 0.35f));
    const CarteD *sel = DU.sel >= 0 && DU.sel < DU.J[0].nmain ? &CD[DU.J[0].main[DU.sel]] : NULL;
    if (p->c < 0) {
        if (dCartesTex) dCase(DK_PLACE, x, y, DCW, DCH, 0.55f);
        /* une Animone choisie dans la main : ce qu'elle ferait ici contre celle d'en face */
        if (vise && sel && sel->sorte == CS_ANIMONE) { const PoseD *f = &DU.J[1].pl[i];
            if (f->c >= 0) { float m = dMult(sel->type, CD[f->c].type), m2 = dMult(CD[f->c].type, sel->type);
                text(m > 1 ? "Super efficace !" : m < 1 ? "Peu efficace" : "Normal", x + DCW / 2, y + DCH - 50, 17, m > 1 ? HEX(0xffb060) : HEX(0xffffff), 1, 1.5f, INK);
                snprintf(b, sizeof b, "Elle subit : %s", m2 > 1 ? "x2" : m2 < 1 ? "x1/2" : "normal"); text(b, x + DCW / 2, y + DCH - 26, 15, m2 > 1 ? HEX(0xffc0c0) : HEX(0xffffff), 1, 1.5f, INK); }
            else text("Attaque directe", x + DCW / 2, y + DCH - 40, 17, HEX(0xffffff), 1, 1.5f, INK); }
        return; }
    float dy = (s ? 1 : -1) * p->coup * 60, dx = p->choc * 6 * sinf(gTime * 70), sc = 1 + p->arrive * 0.25f;
    float w = DCW * sc, h = DCH * sc;
    dSansImage = d3Debout(s, i); dVarCarte = dStyleDe(s, p->c);
    dessinCarte(p->c, x + dx - (w - DCW) / 2, y + dy - (h - DCH) / 2, w, h, p, 0, 1); dSansImage = dVarCarte = 0;
    /* la force contre celle d'en face : x2 ou x1/2, sur le bord qui la regarde */
    const PoseD *f = &DU.J[1 - s].pl[i];
    if (f->c >= 0) dBadgeMult(dMult(CD[p->c].type, CD[f->c].type), s ? x + DCW / 2 : x + DCW - 26, s ? y + DCH + 10 : y + 4, 15);
    if (vise && sel) { const char *q = sel->sorte == CS_ANIMONE ? "Évoluer ici" : sel->sorte == CS_OBJET ? "Équiper" : sel->effet == CE_CAPTURE ? "Capturer" : sel->effet == CE_ECHANGE ? "Reprendre" : "Viser";
        pastille(q, x + DCW / 2, y + DCH / 2, 18, SHADE(SUN, 0.1f)); }
    if (s == 0 && dPeutAttaquer(0, i) && DU.tour == 0 && !DU.fini) {
        float m; int bl; int n = dDegatsPrevus(0, i, &m, &bl);
        if (bl) snprintf(b, sizeof b, "Attaque : bouclier");
        else snprintf(b, sizeof b, "%s : %d%s%s", CD[p->c].natt > 1 ? "2 attaques" : "Attaque", n, f->c < 0 ? " direct" : "", m > 1 ? " (x2)" : m < 1 ? " (x1/2)" : "");
        pastille(b, dLaneX(i), y + DCH + 4, 15, m > 1 && !bl ? HEX(0xffb060) : SHADE(SUN, 0.2f)); }
    else if (s == 0 && !p->pret && DU.tour == 0) {
        if (dCartesTex) dIcone(IC_ZZZ, x + DCW - 22, y + 58 - 4 * sinf(gTime * 3), 36, 1);
        else text("Zzz", x + DCW - 18, y + 52, 16, HEX(0xffffff), 1, 1.5f, INK); }
}
static void dTexteFit(const char *s, float x, float y, float size, float maxW, Col c, int align, float contour);
static void dJeuDraw(void) {
    dFond(); char b[300];
    button("Abandonner", 20, 20, 150, 52, 0, GRIS);
    if (dMaree() >= 0) {      /* la marée : le type qu'elle porte ce tour-ci, et le suivant */
        int t = dMaree(), u = DU.mareeT[DU.num % DU.mareeN]; float vx = 20, vy = 84, vh = 6 * sinf(gTime * 2);
        panelCol(vx, vy, 200, 58, 16, RGBA(90, 170, 230, 0.9f));
        snprintf(b, sizeof b, "Marée : %s +1", TYPES[t].nom); text(b, vx + 100, vy + 20 + vh * 0.2f, 18, HEX(0xffffff), 1, 1, INK);
        snprintf(b, sizeof b, "ensuite : %s", TYPES[u].nom); text(b, vx + 100, vy + 42, 14, HEX(0xe8f6ff), 1, 0, INK); }
    if (DU.meteo >= 0) {      /* la météo : pour les deux joueurs */
        const CarteD *m = &CD[DU.meteo]; float vx = W - 252, vy = 20; panelCol(vx, vy, 232, 74, 16, SHADE(m->type >= 0 ? typeCol(m->type) : SKY, 0.45f));
        dIcone(IC_METEO, vx + 32, vy + 37, 44, 1); dTexteFit(m->nom, vx + 62, vy + 22, 18, 160, INK, 0, 0);
        if (m->effet == CE_ME_SOIN) snprintf(b, sizeof b, "+%d PV à tous", m->val); else if (m->effet == CE_ME_ENERGIE) snprintf(b, sizeof b, "+%d énergie par tour", m->val);
        else if (m->effet == CE_ME_TEMPETE) snprintf(b, sizeof b, "-%d PV, sauf %s", m->val, m->type >= 0 ? TYPES[m->type].nom : "");
        else snprintf(b, sizeof b, m->malus >= 0 ? "+%d %s, -1 %s" : "+%d %s", m->val, m->type >= 0 ? TYPES[m->type].nom : "", m->malus >= 0 ? TYPES[m->malus].nom : "");
        dTexteFit(b, vx + 62, vy + 50, 15, 162, DOUX2, 0, 0); }
    dCamp(1); dCamp(0);
    for (int i = 0; i < D_PL; i++) { dPlace(1, i); dPlace(0, i); }
    d3Plateau();                              /* les Animones debout sur leur carte (duel3d.h) */
    /* la main de l'adversaire (le dos des cartes), en haut */
    Camp *e = &DU.J[1]; for (int k = 0; k < e->nmain; k++) dessinCarte(-1, W / 2.f - (e->nmain - 1) * 22.f + k * 44.f - 30, 8, 60, 74, NULL, 1, 1);
    /* ma main */
    Camp *c = &DU.J[0];
    for (int k = 0; k < c->nmain; k++) { if (k == DU.sel) continue;
        float x = dMainX(k, c->nmain) - 65, y = D_MAIN_Y; int f = DU.zone == 0 && DU.cur == k && !touchMode && DU.tour == 0;
        if (f) { y -= 14; fillRRect(x - 9, y - 9, 148, 193, 18, WITHA(FOCUS, 0.5f)); }
        dVarCarte = dStyleDe(0, c->main[k]); dessinCarte(c->main[k], x, y, 130, 163, NULL, 0, DU.tour || dMainJouable(k) ? 1 : 0.6f); dVarCarte = 0; }
    if (DU.sel >= 0 && DU.sel < c->nmain) { float x = dMainX(DU.sel, c->nmain) - 80, y = D_MAIN_Y - 60;   /* la carte choisie : plus grande, levée */
        fillRRect(x - 10, y - 10, 180, 228, 20, WITHA(FOCUS, 0.6f + 0.2f * sinf(gTime * 6))); dessinCarte(c->main[DU.sel], x, y, 160, 200, NULL, 0, 1);
        /* à droite : ce que fait la carte, et ses forces */
        const CarteD *d = &CD[c->main[DU.sel]]; float hx = W - 262, hy = 168; int l = 0;
        if (d->sorte == CS_ANIMONE) { char f[200]; dForces(d->type, f, sizeof f);
            l = snprintf(b, sizeof b, "%s (%s). %s", d->nom, d->type >= 0 ? TYPES[d->type].nom : "", f);
            if (d->cap) l += snprintf(b + l, sizeof b - l, " %s : %s", CA_NOM[d->cap], CA_AIDE[d->cap]);
            if (d->evoDe >= 0 && l < (int)sizeof b) snprintf(b + l, sizeof b - l, " Évolue depuis %s pour %d.", ESP[d->evoDe].nom, d->coutEvo); }
        else snprintf(b, sizeof b, "%s : %s", CS_NOM[d->sorte], d->texte);
        int n = wrapText(b, 0, 0, 240, 15, INK, 19, -1, 0);
        panelCol(hx - 10, hy - 10, 260, n * 19 + 50, 16, RGBA(255, 250, 235, 0.94f));
        wrapText(b, hx, hy + 10, 240, 15, INK, 19, -1, 1);
        text(touchMode ? "Touche une place qui brille." : "Choisis la cible, puis A.", hx + 120, hy + n * 19 + 24, 14, DOUX2, 1, 0, INK); }
    /* le bouton « Fin du tour » et le bandeau */
    float fx, fy, fw, fh; dFinRect(&fx, &fy, &fw, &fh);
    if (DU.tour == 0 && !DU.fini) {
        int rien = 1; for (int k = 0; k < c->nmain; k++) if (dMainJouable(k)) rien = 0; for (int i = 0; i < D_PL; i++) if (dPeutAttaquer(0, i)) rien = 0;
        button("Fin du tour", fx, fy, fw, fh, DU.zone == 2 && !touchMode, rien ? HEX(0xffd23f) : MINT);
        if (!touchMode) text("X / Y : fin du tour", fx + fw / 2, fy + fh + 26, 15, HEX(0xffffff), 1, 1, INK);
    } else if (!DU.fini) { panelCol(fx, fy, fw, fh, 22, HEX(0xd8d0e6)); text(DU.enLigne ? "À son tour..." : "Il réfléchit...", fx + fw / 2, fy + fh / 2, 22, DOUX2, 1, 0, INK); }
    snprintf(b, sizeof b, "Tour %d", (DU.num + 1) / 2); text(b, W - 140, 130, 22, HEX(0xffffff), 1, 1.5f, INK);
    /* un piège qui se déclenche : la carte retournée, en grand */
    if (DU.reveleT > 0 && DU.revele >= 0) { GA = fminf(1, DU.reveleT * 3); float w = 150, h = 188, rx = W / 2.f - w / 2, ry = 200;
        fillRect(0, 0, W, DH, RGBA(20, 14, 40, 0.35f * GA)); dessinCarte(DU.revele, rx, ry, w, h, NULL, 0, GA); GA = 1; }
    if (DU.banT > 0) { GA = fminf(1, DU.banT * 2); float w = textW(DU.ban, 30) + 80; panelCol(W / 2 - w / 2, 276, w, 48, 24, SHADE(SUN, 0.35f)); text(DU.ban, W / 2, 300, 30, INK, 1, 0, INK); GA = 1; }
    for (int i = 0; i < 16; i++) if (DU.pop[i].t > 0) { GA = fminf(1, DU.pop[i].t * 2); text(DU.pop[i].s, DU.pop[i].x, DU.pop[i].y, 28, DU.pop[i].c, 1, 2.5f, HEX(0xffffff)); GA = 1; }
    if (DU.choixAtt >= 0 && DU.tour == 0 && !DU.fini) dChoixDraw();
}
static void dJeuTout(void) { d3TapisAvant(); dJeuDraw(); d3TapisAvant(); d3SceneDessiner(); }      /* le tapis (celui d'avant le coup), puis la scène 3D */
/* un texte qui rétrécit pour tenir dans sa largeur */
static void dTexteFit(const char *s, float x, float y, float size, float maxW, Col c, int align, float contour) {
    while (size > 13 && textW(s, size) > maxW) size -= 1;
    text(s, x, y, size, c, align, contour, INK);
}
static void dDeckDraw(void) {
    dFond(); char b[160];
    static int l[MAXCD], dl[MAXCD], dnb[MAXCD];
    int n = dListe(l), nl = dDeckLignes(dl, dnb), cols = dGrilleCols(), parPage = cols * D_G_LIGNES, pages = (n + parPage - 1) / parPage; if (pages < 1) pages = 1;
    int pad = !touchMode && DU.detail < 0 && !DU.fpop;
    float rx = dPanX();
    enTete("Mes cartes et mon deck", 44);
    /* les filtres */
    for (int f = 0; f < DFI_N; f++) { float x, w; dFiltreRect(f, &x, &w); int v = dFiltreVal(f), actif = v != dFiltreDefaut(f);
        button("", x, D_F_Y, w, 64, pad && DU.dz == 0 && DU.fsel == f, actif ? SUN : HEX(0xd6ecff));
        text(DFI_NOM[f], x + w / 2, D_F_Y + 15, 15, DOUX2, 1, 0, INK);
        dFiltreTexte(f, v, b, sizeof b); dTexteFit(b, x + w / 2, D_F_Y + 38, 20, w - 16, INK, 1, 0); }
    /* la collection */
    int k0 = DU.page * parPage;
    if (!n) { const char *m = DU.fCartes == 2 ? "Ton deck est vide." : "Aucune carte avec ces filtres.";
        text(m, 40 + cols * 86.f, 340, 24, HEX(0xffffff), 1, 1.5f, INK);
        text(touchMode ? "Touche un filtre pour le changer." : "Y sur un filtre le remet à zéro.", 40 + cols * 86.f, 380, 18, HEX(0xffffff), 1, 1.5f, INK); }
    for (int k = 0; k < parPage && k0 + k < n; k++) {
        int c = l[k0 + k]; float x, y; dGrilleRect(k, &x, &y); int a = cdPossede(CD[c].id), dd = cdDansDeck(CD[c].id);
        int plein = dd >= a || dd >= DR.copies;
        if (pad && DU.dz == 1 && DU.gsel == k) fillRRect(x - 10, y - 10, 170, 248, 20, WITHA(FOCUS, 0.6f));
        if (a) dessinCarteMoi(c, x, y, 150, 188, NULL, plein ? 0.55f : 1);
        else { fillRRect(x, y, 150, 188, 14, RGBA(255, 255, 255, 0.12f)); strokeRRect(x, y, 150, 188, 14, 2, RGBA(255, 255, 255, 0.3f)); text("?", x + 75, y + 94, 60, RGBA(255, 255, 255, 0.4f), 1, 0, INK); }
        if (a) { snprintf(b, sizeof b, "x%d", a); text(b, x + 4, y + 206, 18, HEX(0xffffff), 0, 1.5f, INK); }
        if (dd) { snprintf(b, sizeof b, "Deck : %d", dd); pastille(b, x + 102, y + 206, 15, MINT); }
        if (touchMode) pastille("Voir", x + 150 - 26, y + 14, 14, HEX(0xd6ecff));
    }
    /* les pages et l'aide */
    float gw = cols * 172.f - 22;
    if (DU.page > 0) button("<", 40, DH - 76, 100, 64, 0, GRIS);
    if (DU.page < pages - 1) button(">", rx - 140, DH - 76, 100, 64, 0, GRIS);
    snprintf(b, sizeof b, "Page %d / %d  -  %d carte%s", DU.page + 1, pages, n, n > 1 ? "s" : ""); text(b, 40 + gw / 2, DH - 58, 20, HEX(0xffffff), 1, 1.5f, INK);
    dTexteFit(touchMode ? "Touche une carte pour l'ajouter, « - » pour la retirer" : "A : ajouter / retirer   Y : voir   L R : pages   B : retour",
              40 + gw / 2, DH - 30, 16, rx - 300, HEX(0xffffff), 1, 1.5f);
    /* le deck, à droite */
    panel(rx, 84, D_PANW, DH - 96, 26);
    snprintf(b, sizeof b, "Mon deck : %d / %d", P.ndeck, DR.deck); text(b, rx + D_PANW / 2, 112, 24, P.ndeck == DR.deck ? HEX(0x3f8a42) : HEX(0xd9534f), 1, 0, INK);
    int parCout[6] = {0}, sorts = 0;
    for (int i = 0; i < P.ndeck; i++) { int c = cdIdx(P.deck[i]); if (c < 0) continue; parCout[CD[c].cout > 5 ? 5 : CD[c].cout]++; if (CD[c].sorte != CS_ANIMONE) sorts++; }
    snprintf(b, sizeof b, "%d Animones (%d au plus), %d autres", P.ndeck - sorts, DR.animones, sorts);
    text(b, rx + D_PANW / 2, 140, 16, P.ndeck - sorts > DR.animones ? HEX(0xd9534f) : DOUX2, 1, 0, INK);
    /* les coûts, en petites barres */
    for (int k = 0; k <= 5; k++) { float bx = rx + 34 + k * 46.f, hh = parCout[k] * 6.f; if (hh > 48) hh = 48;
        fillRRect(bx, 214 - hh, 30, hh + 2, 4, HEX(0x4fa8f0));
        snprintf(b, sizeof b, "%d", parCout[k]); text(b, bx + 15, 204 - hh, 13, DOUX2, 1, 0, INK);
        snprintf(b, sizeof b, k == 5 ? "5+" : "%d", k); text(b, bx + 15, 230, 15, INK, 1, 0, INK); }
    /* la liste */
    if (!nl) text("Vide : ajoute des cartes", rx + D_PANW / 2, D_DL_Y + 40, 18, DOUX2, 1, 0, INK);
    for (int i = 0; i < D_DL_N && DU.dlHaut + i < nl; i++) {
        int q = DU.dlHaut + i, c = dl[q]; float y = D_DL_Y + i * D_DL_PAS, cy = y + (D_DL_PAS - 4) / 2;
        int f = pad && DU.dz == 2 && DU.dlSel == q;
        carteListe(rx + 16, y, D_PANW - 40, D_DL_PAS - 4, 10, f, CD[c].sorte == CS_ANIMONE ? CREAM : HEX(0xf0e6ff));
        fillCircle(rx + 36, cy, 15, SKY); snprintf(b, sizeof b, "%d", CD[c].cout); text(b, rx + 36, cy, 17, INK, 1, 0, INK);
        dTexteFit(CD[c].nom, rx + 58, cy, 18, D_PANW - 180, INK, 0, 0);
        snprintf(b, sizeof b, "x%d", dnb[q]); text(b, rx + D_PANW - 98, cy, 18, DOUX2, 2, 0, INK);
        button("-", rx + D_PANW - 84, y + 3, 52, D_DL_PAS - 10, 0, HEX(0xffd9a8));
    }
    if (nl > D_DL_N) { snprintf(b, sizeof b, "%d - %d sur %d cartes différentes", DU.dlHaut + 1, DU.dlHaut + D_DL_N > nl ? nl : DU.dlHaut + D_DL_N, nl);
        text(b, rx + D_PANW / 2, D_DL_Y + D_DL_N * D_DL_PAS + 10, 14, DOUX2, 1, 0, INK); }
    static const char *DB_NOM[DB_N] = {"Compléter", "Conseils", "Tout prêts", "Mes decks", "Vider", "Retour"};
    for (int k = 0; k < DB_N; k++) { float x, y, w; dBoutonRect(k, &x, &y, &w);
        const char *nm = k == DB_VIDER && gTime - DU.viderT <= 3 ? "Sûr ?" : DB_NOM[k];
        Col c = k == DB_COMPLETER ? MINT : k == DB_VIDER ? HEX(0xffd9a8) : k == DB_RETOUR ? GRIS : k == DB_CONSEILS ? SUN : HEX(0xd6ecff);
        button(nm, x, y, w, DB_H, pad && DU.dz == 3 && DU.bsel == k, c); }
    /* les choix d'un filtre */
    if (DU.fpop) {
        int f = DU.fpop - 1, nv = dFiltreN(f), v0 = dFiltreVal(f); fillRect(0, 0, W, DH, RGBA(30, 20, 50, 0.75f));
        float x, y; dFChoixRect(0, nv, &x, &y); snprintf(b, sizeof b, "Filtrer : %s", DFI_NOM[f]); text(b, W / 2, y - 44, 28, HEX(0xffffff), 1, 1.5f, INK);
        for (int v = 0; v < nv; v++) { dFChoixRect(v, nv, &x, &y); dFiltreTexte(f, v, b, sizeof b);
            Col c = v == v0 ? MINT : f == DFI_TYPE && v > 0 ? SHADE(typeCol(v - 1), 0.35f) : HEX(0xd6ecff);
            button("", x, y, 230, 64, !touchMode && DU.fpSel == v, c); dTexteFit(b, x + 115, y + 30, 22, 210, INK, 1, 0); }
        text(touchMode ? "Touche ailleurs pour fermer" : "A : choisir   B : fermer", W / 2, DH - 40, 18, HEX(0xffffff), 1, 1.5f, INK);
    }
    if (DU.detail >= 0) {
        int c = DU.detail; fillRect(0, 0, W, DH, RGBA(30, 20, 50, 0.7f));
        if (cdPossede(CD[c].id)) dessinCarteMoi(c, W / 2 - 330, 120, 300, 376, NULL, 1);
        else { fillRRect(W / 2 - 330, 120, 300, 376, 24, RGBA(255, 255, 255, 0.15f)); text("?", W / 2 - 180, 308, 120, RGBA(255, 255, 255, 0.5f), 1, 0, INK); }
        const CarteD *d = &CD[c];
        snprintf(b, sizeof b, "%s  -  %s", cdPossede(d->id) ? d->nom : "Carte inconnue", RAR_NOM[d->rarete]); text(b, W / 2 + 40, 150, 26, HEX(0xffffff), 0, 1.5f, INK);
        snprintf(b, sizeof b, "Tu en as %d, %d dans le deck", cdPossede(d->id), cdDansDeck(d->id)); text(b, W / 2 + 40, 190, 20, HEX(0xffffff), 0, 1.5f, INK);
        if (cdPossede(d->id)) { char f[200]; int l = 0; float yy = 450;
            if (d->sorte == CS_ANIMONE) { dForces(d->type, f, sizeof f); l = snprintf(b, sizeof b, "%s", f);
                if (d->cap) l += snprintf(b + l, sizeof b - l, "  %s : %s", CA_NOM[d->cap], CA_AIDE[d->cap]);
                if (d->evoDe >= 0 && l < (int)sizeof b) snprintf(b + l, sizeof b - l, "  Évolution : pose-la sur %s (là depuis un tour) pour %d énergie.", ESP[d->evoDe].nom, d->coutEvo); }
            else snprintf(b, sizeof b, "%s : %s", CS_NOM[d->sorte], d->texte);
            wrapText(b, W / 2 + 40, yy, W - 40 - (W / 2 + 40), 17, HEX(0xffffff), 22, -1, 1); }
        button("Ajouter au deck", W / 2 + 40, 250, 300, 80, DU.dsel == 0 && !touchMode, MINT);
        button("Retirer du deck", W / 2 + 40, 350, 300, 80, DU.dsel == 1 && !touchMode, HEX(0xffd9a8));
        text(touchMode ? "Touche ailleurs pour fermer" : "B : fermer", W / 2, DH - 50, 18, HEX(0xffffff), 1, 1.5f, INK);
    }
}
static void duelDraw(void) {
    duelCharger(); char b[200];
    switch (DU.mode) {
    case DM_HUB: {
        dFond(); enTete("Duel d'Animones", 52);
        button("Retour", 50, 20, 170, 56, 0, GRIS);
        {   /* le décor : à gauche la plus belle carte de la collection, à droite la pioche (le dos) */
            int best = -1; float bv = -99;
            for (int i = 0; i < P.ncartes; i++) { int c = cdIdx(P.cartes[i].id); if (c < 0) continue; float v = CD[c].rarete * 10 + cdValeur(c) + (P.cartes[i].b ? 20 : 0) + (P.cartes[i].vc ? 30 : 0); if (v > bv) { bv = v; best = c; } }
            float by = 270 + 6 * sinf(gTime * 1.5f);
            if (best >= 0) dessinCarteMoi(best, 26, by, 160, 200, NULL, 1);
            for (int q = 0; q < 3; q++) dessinCarte(-1, W - 200 + q * 8.f, 290 - q * 8.f + 6 * sinf(gTime * 1.5f + 1), 150, 188, NULL, 1, 1);
        }
        for (int k = 0; k < HB_N; k++) { float x, y; dHubRect(k, &x, &y); char s[80] = "";
            Col c = k == HB_DEFI || k == HB_ENTRAINEMENT ? MINT : k == HB_BOOSTERS ? SUN : k == HB_CLASSE || k == HB_COUPE ? HEX(0xffd0a0) : k == HB_AMIS || k == HB_BOURSE ? HEX(0xffc8d8) : k == HB_QUITTER ? GRIS : HEX(0xd6ecff);
            /* sous chaque nom, où on en est */
            if (k == HB_DECK) snprintf(s, sizeof s, "Deck : %d / %d", P.ndeck, DR.deck); else if (k == HB_CLASSEUR) snprintf(s, sizeof s, "%d / %d cartes", cdDifferentes(-1), cdTotalExt(-1));
            else if (k == HB_BOOSTERS) { int n = boostersGardes(); if (n) snprintf(s, sizeof s, "%d à ouvrir !", n); else snprintf(s, sizeof s, "La boutique"); }
            else if (k == HB_DEFI) snprintf(s, sizeof s, "%d / %d réussis", defisReussis() + duelDefiFait(), d3NbDefis() + 1);
            else if (k == HB_CLASSE || k == HB_COUPE) { if (!classeHub(k == HB_COUPE, s, sizeof s)) c = HEX(0xd8d0dc); }
            else if (k == HB_AMIS) snprintf(s, sizeof s, EL.nautres ? "%d joueur%s près de toi" : "Duel ou échange", EL.nautres, EL.nautres > 1 ? "s" : "");
            else if (k == HB_BOURSE) snprintf(s, sizeof s, "Échanger ses doubles"); else if (k == HB_ENTRAINEMENT) snprintf(s, sizeof s, "Contre l'ordinateur"); else if (k == HB_SCELLE) snprintf(s, sizeof s, "Le samedi");
            button("", x, y, HB_L, HB_H, DU.hubSel == k && !touchMode, c); dTexteFit(HB_NOM[k], x + HB_L / 2, y + (s[0] ? 32 : 42), 23, HB_L - 24, INK, 1, 0); if (s[0]) dTexteFit(s, x + HB_L / 2, y + 60, 15, HB_L - 24, DOUX2, 1, 0); }
        snprintf(b, sizeof b, "Collection : %d / %d cartes   -   Deck : %d / %d", cdDifferentes(-1), ncd, P.ndeck, DR.deck);
        text(b, W / 2, DH - 32, 18, HEX(0xffffff), 1, 1.5f, INK);
        if (dRecompT > 0) { GA = fminf(1, dRecompT); float w = textW(dRecompTxt, 22) + 60; panelCol(W / 2 - w / 2, DH - 110, w, 48, 20, SHADE(SUN, 0.3f)); text(dRecompTxt, W / 2, DH - 86, 22, INK, 1, 0, INK); GA = 1; }
        return; }
    case DM_MAGASIN: dMagasinDraw(); return;
    case DM_CLASSEUR: dClasseurDraw(); return;
    case DM_EDITIONS: dEditionsDraw(); return;
    case DM_AMIS: dAmisDraw(); return;
    case DM_TROC: dTrocDraw(); return;
    case DM_ATTENTE: dAttenteDraw(); return;
    case DM_LIGUE: ligueDraw(); return;
    case DM_DRAFT: draftDraw(); return;
    case DM_REGLES: {
        dFond(); enTete("Les règles", 60); panel(W / 2 - 520, 104, 1040, 596, 28);
        if (dReglesPage) { float y = 132; const float lh = 28, ts = 20, lw = 980;
            y += lh * wrapText("Attaques : une Animone commune a une attaque ; une rare en a deux (ou une et un pouvoir) ; une légendaire en a deux et un pouvoir. La 2e, l'attaque spéciale, coûte 1 à 3 énergie et peut brûler, empoisonner, endormir, drainer, soigner, affaiblir, renforcer, toucher deux cibles ou percer les boucliers et les pièges. Touche une Animone qui en a deux pour choisir.", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
            y += lh * wrapText("Brûlure et poison : -1 PV au début de chaque tour de l'Animone touchée (la brûlure s'arrête après quelques tours, le poison non). Sommeil : elle n'attaque pas à son prochain tour. Une évolution guérit tout.", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
            y += lh * wrapText("Pouvoirs : Meneur (+1 attaque aux autres de son type), Gardien (tes autres Animones subissent 1 dégât de moins), Guérisseur (elles regagnent 1 PV par tour), Source (+1 énergie par tour), Sage (tu pioches une carte quand il arrive).", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
            y += lh * wrapText("Les éditions : Ombres et Tempêtes (Météo : un temps pour les deux joueurs, qui renforce un type et en affaiblit un autre), Forêt Éternelle (Croissance : +1/+1 à chaque tour), Cœur de Volcan (Fureur : +3 attaque à mi-PV), Abysses (Plongée : sous l'eau tant qu'elle n'a pas attaqué, on ne peut ni la viser ni l'attaquer), Rouages et Étincelles (Batterie : +1/+1 si tu gardes de l'énergie), Festival des Étoiles (Harmonie : +1 attaque par autre Animone sur ton tapis), Marées (la marée porte un type différent à chaque tour : +1 attaque ; Enfant des marées : +2 et 1 PV par tour).", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
            wrapText("Les cartes brillantes sont les mêmes cartes, avec un reflet en plus : à collectionner !", W / 2 - 490, y, lw, ts, INK, lh, -1, 1);
            return; }
        text(touchMode ? "Touche pour la suite" : "A : la suite", W / 2 + 500, 92, 16, HEX(0xffffff), 2, 1.5f, INK);
        snprintf(b, sizeof b, "Chaque joueur a %d PV et un deck de %d cartes : %d exemplaires au plus de chaque, %d Animones au plus (le reste : actions, objets, pièges, terrains). On commence avec %d cartes en main.", DR.pv, DR.deck, DR.copies, DR.animones, DR.main);
        float y = 132; const float lh = 29, ts = 21, lw = 980;
        y += lh * wrapText(b, W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
        snprintf(b, sizeof b, "À chaque tour, tu pioches 1 carte et tu gagnes %d énergies, qui se gardent d'un tour à l'autre (%d au plus). Jouer une carte enlève son coût (le rond bleu). Tu ne poses qu'une Animone par tour.", DR.gain, DR.energie);
        y += lh * wrapText(b, W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
        y += lh * wrapText("Tu as trois places. Chaque Animone attaque celle d'en face, ou directement l'adversaire si la place d'en face est vide. Une Animone qui vient d'arriver attend le tour suivant pour attaquer.", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
        y += lh * wrapText("Les types comptent : un coup super efficace (x2, en orange) fait deux fois plus de dégâts, un coup peu efficace (x1/2) deux fois moins. Les dégâts prévus sont écrits sous tes Animones.", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
        y += lh * wrapText("Évolution : une carte avec la petite flèche se pose sur sa forme de base (là depuis un tour) pour moins cher, et repart avec tous ses PV. Objets : un par Animone. Piège : posé face cachée, il se déclenche pendant le tour de l'adversaire. Terrain : +1 attaque à tes Animones de son type. Météo : un temps pour les deux joueurs.", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
        y += lh * wrapText("Capacités : Premier coup (attaque tout de suite), Bouclier (le premier coup ne fait rien), Régénération (+1 PV par tour), Piquant (qui l'attaque perd 1 PV), Intimidant (l'Animone d'en face perd 1 attaque).", W / 2 - 490, y, lw, ts, INK, lh, -1, 1) + 8;
        wrapText("Tu gagnes quand l'adversaire tombe à 0 PV, ou quand il doit piocher alors que son deck est vide.", W / 2 - 490, y, lw, ts, INK, lh, -1, 1);
        return; }
    case DM_DECK: dDeckDraw(); return;
    case DM_BOOSTER: dBoosterDraw(); return;
    case DM_STOCK: dStockDraw(); return;
    case DM_DEFIS: dDefisDraw(); return;
    case DM_CONSEILS: dConseilsDraw(); return;
    case DM_DEPARTS: dDepartsDraw(); return;
    case DM_CHOISIR: dPickDraw(); return;
    case DM_CLASSE: classeDraw(); return;
    case DM_BOURSE: bourseDraw(); return;
    case DM_FIN: {
        dJeuDraw(); fillRect(0, 0, W, DH, RGBA(40, 20, 50, 0.55f));
        panel(W / 2 - 400, 120, 800, 470, 30);
        drawUI(DU.gagnant == 0 ? UI_COUPE : UI_COEUR, W / 2, 200, 100);
        text(DU.gagnant == 0 ? "Victoire !" : "Perdu...", W / 2, 290, 44, INK, 1, 0, INK);
        if (DU.route || DU.special >= 2) dTexteFit(DU.gainTxt, W / 2, 350, 24, 760, DOUX2, 1, 0);
        else if (DU.gagnant == 0 && !DU.entrainement) {
            dTexteFit(DU.gainTxt, W / 2, 340, 24, 760, DOUX2, 1, 0);
            if (DU.gainCarte >= 0) { snprintf(b, sizeof b, "Nouvelle carte : %s (%s)", CD[DU.gainCarte].nom, RAR_NOM[CD[DU.gainCarte].rarete]); text(b, W / 2, 380, 24, INK, 1, 0, INK);
                dessinCarte(DU.gainCarte, W / 2 - 60, 404, 120, 150, NULL, 0, 1); }
        } else if (DU.gagnant != 0) text("Change ton deck et retente ta chance !", W / 2, 350, 24, DOUX2, 1, 0, INK);
        else text("Bien joué ! (un entraînement ne rapporte rien)", W / 2, 350, 22, DOUX2, 1, 0, INK);
        text(touchMode ? "Touche pour continuer" : "A : continuer", W / 2, DH - 70, 20, HEX(0xffffff), 1, 1.5f, INK);
        return; }
    default: dJeuTout(); return;
    }
}

static Col HSV(float h, float s, float v) {
    float r = fabsf(h * 6 - 3) - 1, g = 2 - fabsf(h * 6 - 2), b = 2 - fabsf(h * 6 - 4);
    r = fminf(1, fmaxf(0, r)); g = fminf(1, fmaxf(0, g)); b = fminf(1, fmaxf(0, b));
    Col c = {(unsigned char)(255 * v * (1 - s + s * r)), (unsigned char)(255 * v * (1 - s + s * g)), (unsigned char)(255 * v * (1 - s + s * b)), 255}; return c;
}
/* tout ce que fait une carte, en toutes lettres (le détail « au toucher ») ; renvoie la hauteur écrite */
static void dCarteDetail(int c, char *b, size_t n) {
    const CarteD *d = &CD[c]; size_t l = 0; b[0] = 0;
    if (d->sorte != CS_ANIMONE) { snprintf(b, n, "%s : %s", CS_NOM[d->sorte], d->texte); return; }
    l += snprintf(b + l, n - l, "%s (%s).", d->nom, d->type >= 0 ? TYPES[d->type].nom : "");
    for (int k = 0; k < d->natt && l < n; k++) { const AttD *a = &d->att[k];
        if (!k) l += snprintf(b + l, n - l, "  Attaque : %s, %d dégâts.", a->nom, d->atq);
        else { l += snprintf(b + l, n - l, "  Spéciale : %s (%d énergie%s), %d dégâts", a->nom, a->cout, a->cout > 1 ? "s" : "", d->atq + a->deg);
            if (l < n) switch (a->effet) {
                case AE_BRULURE: l += snprintf(b + l, n - l, ", brûle (-1 PV à ses %d prochains tours)", a->val); break;
                case AE_POISON: l += snprintf(b + l, n - l, ", empoisonne (-1 PV à chacun de ses tours)"); break;
                case AE_SOMMEIL: l += snprintf(b + l, n - l, ", endort (elle n'attaque pas au prochain tour)"); break;
                case AE_DRAINE: l += snprintf(b + l, n - l, ", et elle regagne %d PV", a->val); break;
                case AE_SOIN: l += snprintf(b + l, n - l, ", et tes Animones regagnent %d PV", a->val); break;
                case AE_AFFAIBLIR: l += snprintf(b + l, n - l, ", et la cible perd %d attaque", a->val); break;
                case AE_RENFORT: l += snprintf(b + l, n - l, ", et elle gagne +%d attaque", a->val); break;
                case AE_DOUBLE: l += snprintf(b + l, n - l, ", et la moitié à une voisine"); break;
                case AE_PERCER: l += snprintf(b + l, n - l, ", traverse boucliers et pièges"); break; }
            if (l < n) l += snprintf(b + l, n - l, "."); } }
    if (d->cap && l < n) l += snprintf(b + l, n - l, "  %s : %s", CA_NOM[d->cap], CA_AIDE[d->cap]);
    if (d->pouvoir && l < n) l += snprintf(b + l, n - l, "  Pouvoir %s : %s", PO_NOM[d->pouvoir], PO_AIDE[d->pouvoir]);
    if (d->evoDe >= 0 && l < n) l += snprintf(b + l, n - l, "  Évolution : sur %s (là depuis un tour) pour %d énergie.", ESP[d->evoDe].nom, d->coutEvo);
}
static void dCarteTexte(int c, float x, float y, float w) {
    char b[900], f[200]; const CarteD *d = &CD[c];
    snprintf(b, sizeof b, "%s  -  %s", d->nom, RAR_NOM[d->rarete]); text(b, x, y, 26, HEX(0xffffff), 0, 1.5f, INK);
    if (d->ext >= 0 && d->ext < nexd) { snprintf(b, sizeof b, "%s  %03d/%03d", EXD[d->ext].nom, d->num, EXD[d->ext].n); dSymbole(d->ext, x + 12, y + 36, 24, 1); text(b, x + 30, y + 36, 17, HEX(0xfff6e0), 0, 1.5f, INK); }
    dCarteDetail(c, b, sizeof b);
    int n = wrapText(b, x, y + 70, w, 17, HEX(0xffffff), 22, -1, 1);
    if (d->sorte == CS_ANIMONE) { dForces(d->type, f, sizeof f); wrapText(f, x, y + 80 + n * 22, w, 15, HEX(0xd6ecff), 19, -1, 1); }
}

/* ---------------------------------------------------------------- le classeur : la récompense d'une édition complète */
static void duelClasseurVerif(void) {
    duelCharger(); albumVerif();
    for (int e = 0; e < nexd; e++) {
        char cle[48]; snprintf(cle, sizeof cle, "classeur:%s", EXD[e].id);
        if (hasDrap(cle) || cdDifferentes(e) < cdTotalExt(e) || !cdTotalExt(e)) continue;
        setDrap(cle);
        int gain = DR.recompense * cdTotalExt(e); P.argent += gain;
        /* et une carte légendaire de l'édition, en brillante */
        int c = -1, n = 0; for (int q = 0; q < ncd; q++) if (CD[q].ext == e && CD[q].rarete == CR_LEGENDAIRE && rand() % (++n) == 0) c = q;
        if (c >= 0) cdAjouterB(CD[c].id, 1, 1);
        snprintf(dRecompTxt, sizeof dRecompTxt, "Édition « %s » complète ! +%d pièces%s%s%s", EXD[e].nom, gain, c >= 0 ? " et " : "", c >= 0 ? CD[c].nom : "", c >= 0 ? " brillante" : "");
        dRecompT = 5; toast(dRecompTxt); DSON(SN_DUEL_CLASSEUR, sfx_level()); sauverTout();
    }
}
static int duelEditionComplete(int e) { char cle[48]; snprintf(cle, sizeof cle, "classeur:%s", EXD[e].id); return hasDrap(cle); }

/* ---------------------------------------------------------------- le défi du jour : un duel avec un deck imposé, un booster à gagner */
static void dJourTexte(char *j, size_t n) { jourCourant(j, n); }
static unsigned dJourGraine(void) { char j[16]; dJourTexte(j, sizeof j); unsigned g = 2166136261u; for (const char *p = j; *p; p++) g = (g ^ (unsigned char)*p) * 16777619u; return g ? g : 1; }
static int duelDefiFait(void) { char j[16], cle[40]; dJourTexte(j, sizeof j); snprintf(cle, sizeof cle, "defi-jour:%s", j); return hasDrap(cle); }
/* les deux types du défi du jour (pour l'annoncer) */
static void dDefiTypes(int *t1, int *t2) { unsigned g = dJourGraine() % 997; *t1 = NTYPES ? (int)(g % NTYPES) : 0; *t2 = NTYPES ? (int)((g * 7 + 3) % NTYPES) : 0; }
static void duelNouveau(const char *nom, const char *sprite, int niveau, int champion, int argent, const char *deckIA, const char *cle, int entrainement);
static void duelDefiJour(void) {
    DU.defiJour = 1;
    duelNouveau("Champion du jour", "", 4, 0, 0, "", "", 0);
}

/* ---------------------------------------------------------------- le magasin de boosters */
/* la place du booster de sorte k parmi les sortes vendues */
static float dMagX(int k) { int l[BO_N], n = dSortesActives(l), p = 0; for (int q = 0; q < n; q++) if (l[q] == k) p = q; return W / 2.f - n * 145.f + 15 + p * 290; }
/* les onglets des éditions (vente : les actives ; sinon aussi celles dont on a des cartes) */
static void dOngletsRect(int n, float cmax, float *cw, float *x0) { *cw = (W - 80.f) / (n ? n : 1); if (*cw > cmax) *cw = cmax; *x0 = W / 2.f - *cw * n / 2.f; }
static int dOngletPos(const int *l, int n, int e) { for (int q = 0; q < n; q++) if (l[q] == e) return q; return 0; }
#define D_MAG_Y 300.f
static void dAcheter(int sorte, int type) {
    int prix = DR.boPrix[sorte];
    if (P.argent < prix) { sfx_back(); toast("Tu n'as pas assez de pièces."); return; }
    P.argent -= prix; int ret = DU.retour; duelBoosterSorte(DU.magExt, sorte, type, ret); DU.retour = ret; DU.boDepuisMag = 1; sfx_ok();
}
/* les types qu'un booster Élémentaire de l'édition e peut donner : ceux d'au moins 5 de ses cartes */
static int dMagTypes(int e, int *l) {
    int n = 0; for (int t = 0; t < NTYPES && n < 10; t++) { int k = 0; for (int c = 0; c < ncd; c++) if (CD[c].ext == e && CD[c].type == t) k++; if (k >= 5) l[n++] = t; }
    return n;
}
static void dMagTypeRect(int q, int n, float *x, float *y) { int par = n < 5 ? n : 5, lig = q / 5, dans = lig == n / 5 && n % 5 ? n % 5 : par;
    *x = W / 2.f - dans * 95.f + (q % 5) * 190 + 10; *y = 300 + lig * 100; }
static int dMagasinUpdate(void) {
    if (DU.magType >= 0 && DU.magChoixType) {                           /* le choix du type d'un booster Élémentaire */
        int l[16], n = dMagTypes(DU.magExt, l), p = 0; for (int q = 0; q < n; q++) if (l[q] == DU.magType) p = q;
        if (DIN.left) { p = (p + n - 1) % n; sfx_move(); } if (DIN.right) { p = (p + 1) % n; sfx_move(); }
        if (DIN.up && p >= 5) { p -= 5; sfx_move(); } if (DIN.down && p + 5 < n) { p += 5; sfx_move(); }
        DU.magType = n ? l[p] : 0;
        int pick = DIN.ok && n ? l[p] : -1;
        for (int q = 0; q < n; q++) { float x, y; dMagTypeRect(q, n, &x, &y); if (tapIn(x, y, 170, 80)) pick = l[q]; }
        if (pick >= 0) { DU.magChoixType = 0; dAcheter(BO_ELEMENTAIRE, pick); return 0; }
        if (DIN.back || (DIN.tap && pick < 0)) { DU.magChoixType = 0; DU.magType = -1; sfx_back(); }
        return 0;
    }
    int le[MAXEXD], ne = dExtListe(0, le), ls[BO_N], ns = dSortesActives(ls);
    if (!ne || !ns) { if (DIN.back || DIN.ok || DIN.tap) { sfx_back(); if (DU.retour == SUB_BOUTIQUE) sub = SUB_BOUTIQUE; else DU.mode = DM_HUB; } return 0; }
    if (!dExtActive(DU.magExt)) DU.magExt = le[ne - 1];
    if (!DR.boActif[DU.magSel]) DU.magSel = ls[0];
    { int p = dOngletPos(le, ne, DU.magExt); if (DIN.lb) { DU.magExt = le[(p + ne - 1) % ne]; sfx_move(); } if (DIN.rb) { DU.magExt = le[(p + 1) % ne]; sfx_move(); } }
    { int p = dOngletPos(ls, ns, DU.magSel); if (DIN.left) { DU.magSel = ls[(p + ns - 1) % ns]; sfx_move(); } if (DIN.right) { DU.magSel = ls[(p + 1) % ns]; sfx_move(); } }
    float cw, x0; dOngletsRect(ne, 180, &cw, &x0);
    for (int q = 0; q < ne; q++) if (tapIn(x0 + q * cw, 92, cw - 8, 70)) { DU.magExt = le[q]; sfx_move(); return 0; }
    int pick = DIN.ok ? DU.magSel : -1;
    for (int q = 0; q < ns; q++) if (tapIn(dMagX(ls[q]), D_MAG_Y, 260, 330)) pick = ls[q];
    if (pick >= 0) { DU.magSel = pick;
        if (pick == BO_ELEMENTAIRE) { if (P.argent < DR.boPrix[pick]) { sfx_back(); toast("Tu n'as pas assez de pièces."); } else { int l[16]; DU.magChoixType = 1; DU.magType = dMagTypes(DU.magExt, l) ? l[0] : 0; sfx_ok(); } }
        else dAcheter(pick, -1);
        return 0; }
    if (DIN.menu || DIN.y || tapIn(W - 206, DH - 92, 190, 70)) { sfx_ok(); dStockOuvrir(); return 0; }
    if (DIN.back || tapIn(40, DH - 92, 220, 70)) { sfx_back(); if (DU.retour == SUB_BOUTIQUE) { sub = SUB_BOUTIQUE; return 0; } DU.mode = DM_HUB; return 0; }
    return 0;
}
/* un sachet de booster (sorte, édition) : l'image en pixel art, sinon un sachet dessiné ; ouvert : 0 à 1 (la déchirure) */
static void dSachet(int sorte, int e, float cx, float cy, float w, float ouvert, float alpha) {
    dTextures(); float h = w * 1.4f; Col ec = e >= 0 && e < nexd ? EXD[e].coul : SUN;
    float ga = GA; GA = alpha * ga;
    if (dSachetTex && dSachetW >= 3 * dSachetH * 160 / 224) {
        int fw = dSachetW / 3, coupe = (int)(dSachetH * 0.16f);
        float hc = h * 0.16f, dy = ouvert * -80, rot = ouvert;
        /* le haut (qui s'envole à l'ouverture) et le bas, teintés par la couleur de l'édition sur leur partie claire */
        dImage(dSachetTex, sorte * fw, 0, fw, coupe, cx - w / 2 + rot * 30, cy - h / 2 + dy, w, hc, alpha * (1 - ouvert), HEX(0xffffff));
        dImage(dSachetTex, sorte * fw, coupe, fw, dSachetH - coupe, cx - w / 2, cy - h / 2 + hc, w, h - hc, alpha, HEX(0xffffff));
        GA = alpha * ga * 0.85f; fillRRect(cx - w * 0.33f, cy + h * 0.06f, w * 0.66f, h * 0.2f, w * 0.06f, WITHA(ec, 0.9f)); gflush();
    } else {
        Col c = sorte == BO_PREMIUM ? HEX(0x2a2340) : sorte == BO_ELEMENTAIRE ? SHADE(ec, 0.2f) : ec;
        fillRRect(cx - w / 2 - 3, cy - h / 2 + h * 0.08f - 3, w + 6, h * 0.92f + 6, 10, INK);
        gradRRect(cx - w / 2, cy - h / 2 + h * 0.08f, w, h * 0.92f, 8, SHADE(c, 0.35f), SHADE(c, -0.15f));
        if (ouvert < 1) { GA = alpha * ga * (1 - ouvert); fillRRect(cx - w / 2 - 3 + ouvert * 30, cy - h / 2 - 3 - ouvert * 80, w + 6, h * 0.1f + 6, 6, INK);
            gradRRect(cx - w / 2 + ouvert * 30, cy - h / 2 - ouvert * 80, w, h * 0.1f, 4, SHADE(c, 0.5f), c); GA = alpha * ga; }
        for (int q = 0; q < 5; q++) fillRect(cx - w / 2 + 6 + q * (w - 12) / 5.f, cy - h / 2 + h * 0.08f + 4, (w - 12) / 10.f, 3, RGBA(255, 255, 255, 0.5f));
        if (sorte == BO_PREMIUM) starShape(cx, cy - h * 0.12f, w * 0.18f, HEX(0xffd23f));
        else dessinCarte(-1, cx - w * 0.22f, cy - h * 0.3f, w * 0.44f, w * 0.55f, NULL, 1, alpha);
        gflush();
    }
    GA = ga;
    dSymbole(e, cx, cy + h * 0.16f, w * 0.26f, alpha);
    if (e >= 0 && e < nexd) { float ts = w * 0.11f; while (textW(EXD[e].nom, ts) > w * 0.86f && ts > 9) ts -= 0.5f;
        GA = alpha * ga; text(EXD[e].nom, cx, cy + h * 0.33f, ts, HEX(0xffffff), 1, 1.5f, INK); GA = ga; }
}
static void dMagasinDraw(void) {
    dFond(); char b[200];
    enTete("Boosters", 46);
    snprintf(b, sizeof b, "%d pièces", P.argent); panelCol(W - 230, 22, 200, 46, 16, SUN); text(b, W - 130, 45, 24, INK, 1, 0, INK);
    /* les éditions, en onglets */
    int le[MAXEXD], ne = dExtListe(0, le), ls[BO_N], ns = dSortesActives(ls);
    if (!ne || !ns) { panel(W / 2.f - 360, 260, 720, 140, 26); text("Pas de boosters en vente pour l'instant.", W / 2, 330, 26, INK, 1, 0, INK); button("Retour", 40, DH - 92, 220, 70, 0, GRIS); return; }
    float cw, x0; dOngletsRect(ne, 180, &cw, &x0);
    for (int q = 0; q < ne; q++) { int e = le[q], on = e == DU.magExt; float x = x0 + q * cw;
        panelCol(x, 92, cw - 8, 70, 14, on ? SHADE(EXD[e].coul, 0.45f) : RGBA(255, 255, 255, 0.55f));
        dSymbole(e, x + 26, 127, 34, 1);
        float ts = 15; while (textW(EXD[e].nom, ts) > cw - 66 && ts > 9) ts -= 0.5f;
        wrapText(EXD[e].nom, x + 48, 116, cw - 60, ts, INK, ts * 1.1f, -1, 1);
        if (duelEditionComplete(e)) starShape(x + cw - 20, 100, 9, HEX(0xffd23f)); }
    if (!touchMode) text("LB / RB : changer d'édition", W / 2, 180, 16, HEX(0xffffff), 1, 1.5f, INK);
    int e = DU.magExt;
    if (e >= 0 && e < nexd) { snprintf(b, sizeof b, "%s  -  %d / %d cartes", EXD[e].nom, cdDifferentes(e), cdTotalExt(e)); text(b, W / 2, 210, 24, HEX(0xffffff), 1, 1.5f, INK);
        if (EXD[e].meca[0]) wrapText(EXD[e].meca, W / 2.f - 470, 236, 940, 16, HEX(0xfff6e0), 20, -1, 1); }
    for (int q = 0; q < ns; q++) { int k = ls[q]; float x = dMagX(k), y = D_MAG_Y; int f = DU.magSel == k && !touchMode, cher = P.argent < DR.boPrix[k];
        panelCol(x, y, 260, 340, 22, f ? SHADE(FOCUS, 0.55f) : HEX(0xf6eefa));
        dSachet(k, e, x + 130, y + 120, 110 + 6 * f * sinf(gTime * 4), 0, 1);
        text(BO_NOM[k], x + 130, y + 222, 26, INK, 1, 0, INK);
        wrapText(BO_AIDE[k], x + 16, y + 250, 228, 15, DOUX2, 18, -1, 1);
        snprintf(b, sizeof b, "%d pièces", DR.boPrix[k]); pastille(b, x + 130, y + 312, 20, cher ? HEX(0xf0b0b0) : SUN); }
    button("Retour", 40, DH - 92, 220, 70, 0, GRIS);
    snprintf(b, sizeof b, "Ma réserve (%d)", boostersGardes()); button("", W - 206, DH - 92, 190, 70, 0, boostersGardes() ? MINT : HEX(0xd6ecff)); dTexteFit(padLab(ACT_MENU, b), W - 111, DH - 58, 21, 172, INK, 1, 0);
    if (DU.magChoixType) {
        fillRect(0, 0, W, DH, RGBA(30, 20, 50, 0.7f)); panel(W / 2.f - 500, 220, 1000, 310, 26);
        text("Booster Élémentaire : quel type ?", W / 2, 260, 28, INK, 1, 0, INK);
        int l[16], n = dMagTypes(DU.magExt, l);
        for (int q = 0; q < n; q++) { float x, y; dMagTypeRect(q, n, &x, &y);
            button(TYPES[l[q]].nom, x, y, 170, 80, DU.magType == l[q] && !touchMode, typeCol(l[q])); }
    }
}

/* ---------------------------------------------------------------- l'ouverture d'un booster
   0 : le sachet (le toucher l'ouvre) ; 1 : il se déchire ; 2 : les cartes, face cachée, à retourner une à une (A : la suivante) ; 3 : tout est retourné */
#define D_RET 0.4f
static float dBoX(int k) { float pas = fminf(220, (W - 80.f) / (DU.bn ? DU.bn : 1)); return W / 2.f - pas * (DU.bn - 1) / 2.f + k * pas; }
static void dRetourner(int k) {
    if (k < 0 || k >= DU.bn || DU.boRet[k]) return;
    DU.boRet[k] = 1; DU.boFlipT[k] = 0;
    const CarteD *d = &CD[DU.bo[k]];
    if (DU.boBrille[k]) { if (!sonPerso(SN_DUEL_BRILLANTE) && !sonPerso(SN_DUEL_RARE)) sfx_level(); }
    else if (d->rarete >= CR_RARE) { if (!sonPerso(SN_DUEL_RARE)) sfx_level(); }
    else sfx_move();
    if (d3BelleCarte(DU.bo[k], DU.boVar[k])) d3Vitrine(DU.bo[k], DU.boVar[k]);          /* une légendaire ou une variante : l'Animone sort de sa carte */
}
static int dBoosterUpdate(float dt) {
    if (d3Maj(dt)) return 0;
    DU.boT += dt;
    for (int k = 0; k < DU.bn; k++) if (DU.boRet[k]) DU.boFlipT[k] += dt;
    if (DU.boPhase == 0) { if (DIN.ok || DIN.tap) { DU.boPhase = 1; DU.boOuvT = 0; if (!sonPerso(SN_DUEL_OUVRIR)) DSON(SN_DUEL_BOOSTER, sfx_item()); } return 0; }
    if (DU.boPhase == 1) { DU.boOuvT += dt; if (DU.boOuvT > 0.9f) { DU.boPhase = 2; DU.boT = 0; } return 0; }
    int reste = 0; for (int k = 0; k < DU.bn; k++) if (!DU.boRet[k]) reste++;
    if (DU.boPhase == 2) {
        if (!reste) { DU.boPhase = 3; DU.boT = 0; return 0; }
        if (DU.boT < 0.5f) return 0;                                      /* les cartes se posent */
        if (DIN.menu || tapIn(W - 290, DH - 92, 250, 70)) { for (int k = 0; k < DU.bn; k++) dRetourner(k); return 0; }
        if (DIN.ok) { for (int k = 0; k < DU.bn; k++) if (!DU.boRet[k]) { dRetourner(k); break; } return 0; }
        if (DIN.tap) { for (int k = 0; k < DU.bn; k++) if (tapIn(dBoX(k) - 95, 200, 190, 238)) { dRetourner(k); return 0; } }
        return 0;
    }
    if (DU.boT < 0.4f) return 0;
    if (DIN.ok || DIN.tap || DIN.back) {
        sfx_ok(); duelClasseurVerif();
        if (DU.boDepuisMag == 2) { DU.boDepuisMag = 0; dStockOuvrir(); return 0; }           /* un booster gardé */
        if (DU.boDepuisMag) { DU.boDepuisMag = 0; DU.mode = DM_MAGASIN; return 0; }
        if (DU.retour == SUB_BOUTIQUE) { sub = SUB_BOUTIQUE; return 0; }
        if (DU.defiJour) { DU.defiJour = 0; DU.mode = DM_HUB; return 0; }
        return 1; }
    return 0;
}
static void dBoosterDraw(void) {
    dFond(); char b[80];
    snprintf(b, sizeof b, "Booster %s", BO_NOM[DU.boSorte]); enTete(b, 46);
    if (DU.boPhase <= 1) {
        float o = DU.boPhase ? fminf(1, DU.boOuvT / 0.5f) : 0, sh = DU.boPhase == 0 ? 4 * sinf(gTime * 9) * (fmodf(gTime, 1.6f) < 0.5f) : 0;
        if (DU.boPhase) { GA = fminf(1, DU.boOuvT * 2) * (1 - fminf(1, DU.boOuvT)); fillCircle(W / 2.f, 330, 60 + DU.boOuvT * 260, RGBA(255, 246, 200, 0.5f)); gflush(); GA = 1; }
        dSachet(DU.boSorte, DU.boExt, W / 2.f + sh, 360, 220, o, DU.boPhase ? 1 - fmaxf(0, DU.boOuvT - 0.5f) * 2.5f : 1);
        if (DU.boSorte == BO_ELEMENTAIRE && DU.magType >= 0 && DU.magType < NTYPES) typeBadge(DU.magType, W / 2.f - 60, 560, 120);
        if (!DU.boPhase) text(touchMode ? "Touche le sachet pour l'ouvrir !" : "A : ouvrir le sachet", W / 2, DH - 60, 24, HEX(0xffffff), 1, 1.5f, INK);
        return; }
    for (int k = 0; k < DU.bn; k++) {
        float cx = dBoX(k), arrivee = fminf(1, fmaxf(0, (DU.boPhase == 2 ? DU.boT : 1) * 3 - k * 0.3f));
        float y = 200 + (1 - arrivee) * 300, w = 190, h = 238; if (arrivee <= 0) continue;
        const CarteD *d = &CD[DU.bo[k]];
        float t = DU.boRet[k] ? DU.boFlipT[k] / D_RET : 0, sx = t < 0.5f ? 1 - t * 2 : t < 1 ? t * 2 - 1 : 1;
        int face = DU.boRet[k] && t >= 0.5f;
        /* la lueur des rares, plus grande pour les légendaires, arc-en-ciel pour les brillantes */
        if (face && (d->rarete >= CR_RARE || DU.boBrille[k])) { float g = fminf(1, DU.boFlipT[k] * 2), r = (d->rarete == CR_LEGENDAIRE ? 150 : 115) * g;
            Col lc = DU.boBrille[k] ? HSV(fmodf(gTime * 0.3f, 1), 0.5f, 1) : d->rarete == CR_LEGENDAIRE ? HEX(0xffd23f) : HEX(0x8ac0ff);
            GA = 0.45f; fillCircle(cx, y + h / 2, r + 8 * sinf(gTime * 4), lc); GA = 0.25f; fillCircle(cx, y + h / 2, r * 1.35f, lc); gflush(); GA = 1;
            if (d->rarete == CR_LEGENDAIRE || DU.boBrille[k]) for (int q = 0; q < 8; q++) { float a = q * 0.785f + gTime, rr = r * 1.1f; starShape(cx + cosf(a) * rr, y + h / 2 + sinf(a) * rr, 7, HEX(0xfffbe0)); } }
        float ww = w * sx;
        if (!face) { dessinCarte(-1, cx - ww / 2, y, ww, h, NULL, 1, 1);
            if (DU.boPhase == 2 && !DU.boRet[k] && !touchMode) { int prochaine = 1; for (int q = 0; q < k; q++) if (!DU.boRet[q]) prochaine = 0;
                if (prochaine) strokeRRect(cx - w / 2 - 6, y - 6, w + 12, h + 12, 14, 4, WITHA(FOCUS, 0.6f + 0.3f * sinf(gTime * 6))); } }
        else { dVarCarte = DU.boVar[k]; dessinCarteEx(DU.bo[k], cx - ww / 2, y, ww, h, NULL, 0, 1, DU.boBrille[k]); dVarCarte = 0;
            if (t >= 1) { if (DU.boNouv[k]) pastille("Nouvelle !", cx, y + h + 22, 17, SHADE(SUN, 0.2f));
                text(DU.boVar[k] ? "Variante rare !" : DU.boBrille[k] ? "Brillante !" : RAR_NOM[d->rarete], cx, y + h + 54, 19, DU.boBrille[k] ? HSV(fmodf(gTime * 0.3f, 1), 0.4f, 1) : d->rarete ? HEX(0xffe39a) : HEX(0xffffff), 1, 1.5f, INK); } }
    }
    if (DU.boPhase == 2) { text(touchMode ? "Touche une carte pour la retourner" : "A : retourner la carte suivante", W / 2, DH - 56, 22, HEX(0xffffff), 1, 1.5f, INK);
        button(padLab(ACT_MENU, "Tout retourner"), W - 290, DH - 92, 250, 70, 0, HEX(0xd6ecff)); }
    else text(touchMode ? "Touche pour continuer" : "A : continuer", W / 2, DH - 56, 22, HEX(0xffffff), 1, 1.5f, INK);
    d3SceneDessiner();
}

/* ---------------------------------------------------------------- le classeur : un par édition, les cases vides à compléter */
#define D_CL_W 96.f
#define D_CL_H 120.f
static int dClCols(void) { int n = (int)((W - 80) / (D_CL_W + 12)); return n < 4 ? 4 : n > 12 ? 12 : n; }
static void dClRect(int k, float *x, float *y) { int cols = dClCols(); float pas = D_CL_W + 12, x0 = W / 2.f - pas * cols / 2.f + 6; *x = x0 + (k % cols) * pas; *y = 192 + (k / cols) * (D_CL_H + 22); }
static int dClListe(int e, int *l) { int n = 0; for (int c = 0; c < ncd; c++) if (CD[c].ext == e && (!CD[c].vis || cdPossede(CD[c].id))) l[n++] = c; return n; }
static int dClasseurUpdate(void) {
    int e = DU.classExt; if (e < 0 || e >= nexd) e = DU.classExt = 0;
    int l[MAXCD], n = dClListe(e, l), parPage = dClCols() * 3, pages = (n + parPage - 1) / parPage; if (pages < 1) pages = 1;
    if (DU.detail >= 0) return dAlbumDetailUpdate();
    int le[MAXEXD], ne = dExtListe(1, le), p = dOngletPos(le, ne, e); if (!ne) { le[0] = 0; ne = 1; }
    if (DIN.lb) { DU.classExt = le[(p + ne - 1) % ne]; DU.classPage = 0; BRUIT("carte-page", sfx_move()); return 0; }
    if (DIN.rb) { DU.classExt = le[(p + 1) % ne]; DU.classPage = 0; BRUIT("carte-page", sfx_move()); return 0; }
    int cols = dClCols(), ici = n - DU.classPage * parPage; if (ici > parPage) ici = parPage;          /* à la manette : une case, et les pages au bout des lignes */
    if (DIN.left) { if (DU.gsel % cols) DU.gsel--; else if (DU.classPage > 0) { DU.classPage--; DU.gsel += cols - 1; } sfx_move(); }
    if (DIN.right) { if (DU.gsel % cols < cols - 1 && DU.gsel + 1 < ici) DU.gsel++; else if (DU.classPage < pages - 1) { DU.classPage++; DU.gsel -= DU.gsel % cols; } sfx_move(); }
    if (DIN.up && DU.gsel >= cols) { DU.gsel -= cols; sfx_move(); } if (DIN.down && DU.gsel + cols < ici) { DU.gsel += cols; sfx_move(); }
    ici = n - DU.classPage * parPage; if (ici > parPage) ici = parPage; if (DU.gsel >= ici) DU.gsel = ici - 1; if (DU.gsel < 0) DU.gsel = 0;
    if (DIN.ok && ici > 0) { DU.detail = l[DU.classPage * parPage + DU.gsel]; sfx_ok(); return 0; }
    float cw, x0; dOngletsRect(ne, 90, &cw, &x0);
    for (int q = 0; q < ne; q++) if (tapIn(x0 + q * cw, 84, cw - 6, 60)) { DU.classExt = le[q]; DU.classPage = 0; BRUIT("carte-page", sfx_move()); return 0; }
    if (DU.classPage > 0 && tapIn(W / 2.f - 330, DH - 84, 120, 66)) { DU.classPage--; BRUIT("carte-page", sfx_move()); }
    if (DU.classPage < pages - 1 && tapIn(W / 2.f + 210, DH - 84, 120, 66)) { DU.classPage++; BRUIT("carte-page", sfx_move()); }
    int k0 = DU.classPage * parPage;
    for (int k = 0; k < parPage && k0 + k < n; k++) { float x, y; dClRect(k, &x, &y); if (tapIn(x, y, D_CL_W, D_CL_H)) { DU.gsel = k; DU.detail = l[k0 + k]; sfx_ok(); return 0; } }
    if (DIN.back || tapIn(40, DH - 84, 200, 66)) { sfx_back(); DU.mode = DM_HUB; }
    return 0;
}
static void dClasseurDraw(void) {
    dFond(); char b[200];
    int e = DU.classExt; if (e < 0 || e >= nexd) e = 0;
    int l[MAXCD], n = dClListe(e, l), parPage = dClCols() * 3, pages = (n + parPage - 1) / parPage; if (pages < 1) pages = 1;
    enTete("Mon album", 40);
    int le[MAXEXD], ne = dExtListe(1, le); float cw, x0; dOngletsRect(ne, 90, &cw, &x0);
    for (int i = 0; i < ne; i++) { int q = le[i], on = q == e; panelCol(x0 + i * cw, 84, cw - 6, 60, 14, on ? SHADE(EXD[q].coul, 0.4f) : RGBA(255, 255, 255, 0.45f));
        dSymbole(q, x0 + i * cw + (cw - 6) / 2, 114, 40, on ? 1 : 0.7f); if (duelEditionComplete(q)) starShape(x0 + i * cw + cw - 18, 90, 8, HEX(0xffd23f)); }
    int a = cdDifferentes(e), tot = cdTotalExt(e);
    snprintf(b, sizeof b, "%s : %d / %d", EXD[e].nom, a, tot); text(b, 60, 166, 22, HEX(0xffffff), 0, 1.5f, INK);
    float bx = 60 + textW(b, 22) + 20, bw = W - bx - 380; if (bw > 60) { fillRRect(bx, 158, bw, 16, 8, RGBA(0, 0, 0, 0.35f)); fillRRect(bx, 158, bw * a / (tot ? tot : 1), 16, 8, EXD[e].coul); }
    if (duelEditionComplete(e)) text("Édition complète !", W - 60, 166, 20, HEX(0xffe39a), 2, 1.5f, INK);
    else { snprintf(b, sizeof b, "Complète : +%d pièces et une légendaire brillante", DR.recompense * tot); text(b, W - 60, 166, 16, HEX(0xfff6e0), 2, 1.5f, INK); }
    int k0 = DU.classPage * parPage;
    for (int k = 0; k < parPage && k0 + k < n; k++) { int c = l[k0 + k]; float x, y; dClRect(k, &x, &y);
        if (!touchMode && k == DU.gsel && DU.detail < 0) fillRRect(x - 7, y - 7, D_CL_W + 14, D_CL_H + 14, 14, WITHA(FOCUS, 0.7f));
        if (cdPossede(CD[c].id)) { dessinCarteMoi(c, x, y, D_CL_W, D_CL_H, NULL, 1);
            snprintf(b, sizeof b, "%03d", CD[c].num); text(b, x + D_CL_W / 2, y + D_CL_H + 11, 13, HEX(0xffffff), 1, 1.2f, INK); }
        else { fillRRect(x, y, D_CL_W, D_CL_H, 10, RGBA(255, 255, 255, 0.08f)); strokeRRect(x, y, D_CL_W, D_CL_H, 10, 2, RGBA(255, 255, 255, 0.28f));
            if (CD[c].esp >= 0) drawEsp(CD[c].esp, x + D_CL_W / 2, y + D_CL_H * .74f, D_CL_H * .5f, 0, .55f, HEX(0x181228));      /* une silhouette, comme dans l'Animopédia */
            else dIcone(dIconeEffet(&CD[c]), x + D_CL_W / 2, y + D_CL_H * .46f, 34, .25f);
            snprintf(b, sizeof b, "%03d", CD[c].num); text(b, x + D_CL_W / 2, y + D_CL_H * .87f, 18, RGBA(255, 255, 255, 0.45f), 1, 0, INK); } }
    button("Retour", 40, DH - 84, 200, 66, 0, GRIS);
    if (DU.classPage > 0) button("<", W / 2.f - 330, DH - 84, 120, 66, 0, GRIS);
    if (DU.classPage < pages - 1) button(">", W / 2.f + 210, DH - 84, 120, 66, 0, GRIS);
    snprintf(b, sizeof b, "Page %d / %d", DU.classPage + 1, pages); text(b, W / 2, DH - 51, 20, HEX(0xffffff), 1, 1.5f, INK);
    if (!touchMode) text("LB / RB : édition   A : voir", W - 40, DH - 46, 16, HEX(0xffffff), 2, 1.5f, INK);
    albumBandeau();
    if (DU.detail >= 0) dAlbumDetailDraw();
}

/* ---------------------------------------------------------------- les éditions : leur thème, leur mécanique, où on en est */
static int dEditionsUpdate(void) {
    int le[MAXEXD], ne = dExtListe(1, le);
    for (int i = 0; i < ne; i++) { int e = le[i]; float x = i % 2 ? W / 2.f + 10 : 40, y = 92 + (i / 2) * 146.f; if (tapIn(x, y, W / 2.f - 50, 134)) { DU.classExt = e; DU.classPage = 0; DU.detail = -1; DU.mode = DM_CLASSEUR; sfx_ok(); return 0; } }
    if (DIN.ok || DIN.back || DIN.tap) { DU.mode = DM_HUB; sfx_back(); }
    return 0;
}
static void dEditionsDraw(void) {
    dFond(); enTete("Les éditions", 40); char b[120];
    int le[MAXEXD], ne = dExtListe(1, le);
    for (int i = 0; i < ne; i++) { int e = le[i]; float x = i % 2 ? W / 2.f + 10 : 40, y = 92 + (i / 2) * 146.f, w = W / 2.f - 50;
        panelCol(x, y, w, 134, 18, SHADE(EXD[e].coul, 0.6f));
        dSymbole(e, x + 44, y + 50, 56, 1);
        snprintf(b, sizeof b, "Édition %d : %s", e + 1, EXD[e].nom); text(b, x + 84, y + 22, 21, INK, 0, 0, INK);
        snprintf(b, sizeof b, "%d / %d", cdDifferentes(e), cdTotalExt(e)); text(b, x + w - 16, y + 22, 18, DOUX2, 2, 0, INK);
        wrapText(EXD[e].meca[0] ? EXD[e].meca : EXD[e].theme, x + 84, y + 48, w - 100, 14, INK, 17, -1, 1);
        if (duelEditionComplete(e)) starShape(x + 44, y + 104, 12, HEX(0xffd23f)); }
}

/* ---------------------------------------------------------------- jouer contre un ami (via le NAS)
   Le duel : chacun envoie ses actions (« j k,t » jouer une carte, « a i,k » attaquer, « f » fin du tour) numérotées ;
   l'autre les rejoue telles quelles. Les deux decks sont mélangés avec la même graine des deux côtés : la partie est identique.
   L'échange : chacun choisit une carte de sa collection, voit celle de l'autre, et l'échange se fait quand les deux ont validé. */
/* le deck envoyé : « id,id,... », puis, s'il a des cartes perso, une ligne avec leurs fiches (l'autre jeu ne les connaît pas) */
static char dMonDeck[16000];
static const char *duelDeckTexte(void) {
    duelCharger(); deckNettoyer(); if (P.ndeck < DR.deck) deckAuto(0);
    size_t l = 0; dMonDeck[0] = 0;
    for (int i = 0; i < P.ndeck && l < 1400; i++) l += snprintf(dMonDeck + l, sizeof dMonDeck - l, "%s%s", i ? "," : "", P.deck[i]);
    cJSON *defs = cJSON_CreateArray();
    for (int i = 0; i < P.ndeck; i++) { int deja = 0; for (int q = 0; q < i; q++) if (!strcmp(P.deck[q], P.deck[i])) deja = 1;
        cJSON *d = deja ? NULL : cpDef(P.deck[i]); if (d) cJSON_AddItemToArray(defs, d); }
    { cJSON *st = dStylesTexte(); if (st) cJSON_AddItemToArray(defs, st); }              /* les variantes rares que je montre (un jeu plus ancien les ignore) */
    if (cJSON_GetArraySize(defs)) { char *t = cJSON_PrintUnformatted(defs);
        if (t && l + strlen(t) + 2 < sizeof dMonDeck) snprintf(dMonDeck + l, sizeof dMonDeck - l, "\n%s", t); free(t); }
    cJSON_Delete(defs);
    return dMonDeck;
}
static int duelDeckPret(void) { duelCharger(); duelDeckDepart(); deckNettoyer(); if (P.ndeck < DR.deck) deckAuto(0); return P.ndeck >= DR.deck; }
#define D_NETMAX 600
static char dNetAct[D_NETMAX][24]; static int dNetN = 0;          /* les actions reçues de l'autre joueur (par numéro) */
static char dMesAct[D_NETMAX][24];                                 /* les miennes (pour les renvoyer si besoin) */
static int dNetAbandon = 0; static float dNetSilence = 0; static char dTrocNom[40];
static void dEnvoyer(const char *corpsSuite) {
    char ch[48]; snprintf(ch, sizeof ch, "%s/%s", DU.mode == DM_TROC ? "troc" : "combat", DU.netId);
    size_t cap = strlen(corpsSuite) + 200; char *corps = (char *)malloc(cap); if (!corps) return;
    snprintf(corps, cap, "{\"jeton\":\"%s\"%s}", EL.jeton, corpsSuite); netPousser(ch, corps); free(corps);
}
static void dEnvoyerAction(const char *a) {
    if (!DU.enLigne || DU.netEnvoi >= D_NETMAX - 1) return;
    DU.netEnvoi++; snprintf(dMesAct[DU.netEnvoi], sizeof dMesAct[0], "%s", a);
    char b[96]; snprintf(b, sizeof b, ",\"tour\":%d,\"action\":\"%s\"", DU.netEnvoi, a); dEnvoyer(b);
}
static void dQuitterEnLigne(int abandon) {
    if (!DU.enLigne) return;
    dEnvoyer(abandon ? ",\"abandon\":1" : ",\"fin\":1");
    DU.enLigne = 0; netMode(1, NULL);
}
/* le duel ou l'échange est proposé et accepté : on attend la réponse du NAS (le deck de l'autre) */
static void duelLancerNet(const char *cid, const char *nom, int troc) {
    duelCharger(); duelDeckPret();
    memset(dNetAct, 0, sizeof dNetAct); dNetN = 0; dNetAbandon = 0; dNetSilence = 0;
    DU.enLigne = 1; DU.netEnvoi = DU.netVu = 0; DU.netMaj = -1; DU.netT = 0; snprintf(DU.netId, sizeof DU.netId, "%s", cid);
    snprintf(dTrocNom, sizeof dTrocNom, "%s", nom && *nom ? nom : "Joueur");
    DU.retour = SUB_NONE; sub = SUB_DUEL; DU.defiJour = 0;
    if (troc) { autoSauver(SA_ECHANGE); DU.mode = DM_TROC; DU.trSel = 0; DU.trPage = 0; DU.trValide = 0; DU.trSien = -1; DU.trSienB = 0; DU.trValideSien = 0; DU.trRenvoi = 0; netMode(3, cid); }
    else { DU.mode = DM_ATTENTE; netMode(2, cid); }
    sfx_encounter();
}
/* lit ce que le NAS a renvoyé ; renvoie le JSON (à libérer) s'il a changé */
static cJSON *dNetLire(void) {
    char *js = NULL; int maj;
    SDL_LockMutex(NET.mx); maj = NET.combatMaj; if (maj != DU.netMaj && NET.combatJSON[0]) js = strdup(NET.combatJSON); SDL_UnlockMutex(NET.mx);
    if (!js) return NULL;
    DU.netMaj = maj; cJSON *j = cJSON_Parse(js); free(js); return j;
}
static void dNetActions(cJSON *j) {
    cJSON *a; cJSON_ArrayForEach(a, cJSON_GetObjectItem(j, "actions")) if (a->string && cJSON_IsString(a)) {
        int n = atoi(a->string); if (n >= 1 && n < D_NETMAX) { snprintf(dNetAct[n], sizeof dNetAct[0], "%s", a->valuestring); if (n > dNetN) dNetN = n; } }
    if ((int)jnum(j, "abandon", 0) || !strcmp(jstr(j, "etat", ""), "fini")) dNetAbandon = 1;
}
/* le duel en ligne commence : mon deck (celui envoyé) et le sien, mélangés avec la graine du NAS */
static void dNetDeck(Camp *c, const char *liste) {
    char l[1600]; snprintf(l, sizeof l, "%s", liste); c->ndeck = 0;
    const char *nl = strchr(liste, '\n');                       /* les fiches de ses cartes perso */
    if (nl) { cJSON *a = cJSON_Parse(nl + 1); cJSON *it; cJSON_ArrayForEach(it, a) { cJSON *st = cJSON_GetObjectItem(it, "styles"); if (!st) cpVisiteur(it); else if (c == &DU.J[1]) dStylesLire(st); } cJSON_Delete(a); }
    char *coupe = strchr(l, '\n'); if (coupe) *coupe = 0;
    for (char *t = strtok(l, ","); t && c->ndeck < 40; t = strtok(NULL, ",")) { int k = cdIdx(t); if (k >= 0) c->deck[c->ndeck++] = k; }
}
static int dAttenteUpdate(float dt) {
    DU.netT += dt;
    cJSON *j = dNetLire();
    if (j) {
        const char *eq = jstr(j, "equipe", "");
        if (eq[0]) {
            int hote = (int)jnum(j, "hote", 0); unsigned graine = (unsigned)jnum(j, "graine", 1);
            char nom[40]; snprintf(nom, sizeof nom, "%s", jstr(j, "adversaire", dTrocNom));
            int ret = DU.retour; duelNouveau(nom, "", 3, 0, 100, "", "", 0); DU.retour = ret;
            /* les decks : le mien (tel qu'envoyé) et le sien, chacun mélangé avec sa graine ; l'hôte commence */
            for (int s = 0; s < 2; s++) { Camp *c = &DU.J[s]; memset(c, 0, sizeof *c); c->pv = DR.pv; c->piege = c->terrain = -1;
                for (int i = 0; i < D_PL; i++) { c->pl[i].c = -1; c->pl[i].objet = -1; } }
            DU.meteo = -1;
            dNetDeck(&DU.J[0], dMonDeck); dNetDeck(&DU.J[1], eq);
            dGraine = graine * 2 + (hote ? 1 : 2); dMelanger(&DU.J[0]);
            dGraine = graine * 2 + (hote ? 2 : 1); dMelanger(&DU.J[1]);
            dGraine = graine * 7 + 3;                 /* la même suite de hasard des deux côtés pour le reste du duel */
            DU.num = 0; DU.hote = hote;
            for (int k = 0; k < DR.main; k++) { dPioche(0); dPioche(1); }
            dDebutTour(hote ? 0 : 1);
            dNetActions(j);
        }
        cJSON_Delete(j);
    }
    if (DU.mode == DM_ATTENTE && (DU.netT > 25 || DIN.back)) { toast(DU.netT > 25 ? "L'autre joueur ne répond pas." : "Duel annulé."); dQuitterEnLigne(1);
        if (DU.specialVoulu >= 2) { classeRatee(); return 0; }
        if (DU.route) { DU.route = 0; routeDirectRate(); }      /* le tournoi : la ronde se jouera contre un autre adversaire */
        return 1; }
    return 0;
}
static void dAttenteDraw(void) {
    dFond(); panel(W / 2.f - 300, 250, 600, 180, 26); char b[120];
    snprintf(b, sizeof b, "Duel de cartes avec %s", dTrocNom); text(b, W / 2, 300, 28, INK, 1, 0, INK);
    text("On mélange les cartes...", W / 2, 344, 22, DOUX, 1, 0, INK);
    for (int i = 0; i < 3; i++) fillCircle(W / 2.f - 30 + i * 30, 390, 8 + 4 * sinf(gTime * 5 - i), PINK);
}
/* rejoue une action de l'autre joueur (côté 1) ; renvoie 0 si elle est illisible */
static int dNetRejouer(const char *a) {
    int x = -1, y = -1;
    if (a[0] == 'f') { dDebutTour(0); return 1; }
    if (a[0] == 'x') { DU.fini = 1; DU.gagnant = 0; return 1; }
    if (sscanf(a + 1, "%d,%d", &x, &y) != 2) return 0;
    if (a[0] == 'j') { dJouer(1, x, y); return 1; }
    if (a[0] == 'a') { dAttaquerAvec(1, x, y); return 1; }
    return 0;
}
static void dEnLigneMaj(float dt) {
    if (DU.mode != DM_JEU && DU.mode != DM_FIN) return;
    cJSON *j = dNetLire(); if (j) { dNetActions(j); cJSON_Delete(j); dNetSilence = 0; } else dNetSilence += dt;
    /* mes actions, renvoyées de temps en temps (un envoi a pu se perdre) */
    DU.netT += dt;
    if (DU.netT > 2.0f && DU.netEnvoi > 0) { DU.netT = 0; for (int n = DU.netEnvoi > 4 ? DU.netEnvoi - 4 : 1; n <= DU.netEnvoi; n++) {
        char b[96]; snprintf(b, sizeof b, ",\"tour\":%d,\"action\":\"%s\"", n, dMesAct[n]); dEnvoyer(b); } }
    /* l'autre abandonne pendant mon tour : on le sait tout de suite, sans attendre que je finisse mon tour */
    if (DU.mode == DM_JEU && !DU.fini && DU.tour == 0 && DU.netVu < dNetN && dNetAct[DU.netVu + 1][0] == 'x') { DU.netVu++; DU.fini = 1; DU.gagnant = 0; duelBan("L'autre joueur abandonne."); }
    if (DU.mode == DM_JEU && !DU.fini && dNetAbandon && DU.netVu >= dNetN) { DU.fini = 1; DU.gagnant = 0; duelBan("L'autre joueur a quitté le duel."); }
}
/* au tour de l'autre joueur : ses actions, une à une (pour qu'on voie ce qu'il fait) ; renvoie 1 s'il en reste à attendre */
static void dNetTour(float dt) {
    DU.iaT -= dt; if (DU.iaT > 0) return;
    if (DU.netVu < dNetN && dNetAct[DU.netVu + 1][0]) { DU.netVu++; dNetRejouer(dNetAct[DU.netVu]); DU.iaT = 0.6f; }
}

/* l'écran « Jouer contre un ami » : les joueurs sur la même carte du monde */
static int dAmisUpdate(void) {
    if (DIN.up && DU.amiSel > 0) { DU.amiSel--; sfx_move(); } if (DIN.down && DU.amiSel < EL.nautres - 1) { DU.amiSel++; sfx_move(); }
    for (int i = 0; i < EL.nautres && i < 5; i++) { float y = 170 + i * 96.f;
        if (tapIn(W / 2.f + 40, y, 200, 76) || (DIN.ok && DU.amiSel == i && !DIN.menu)) { defiEnvoyer(i, 3); return 0; }
        if (tapIn(W / 2.f + 250, y, 200, 76) || (DIN.menu && DU.amiSel == i)) { defiEnvoyer(i, 4); return 0; } }
    if (DIN.back || tapIn(40, DH - 92, 220, 70)) { DU.mode = DM_HUB; sfx_back(); }
    return 0;
}
static void dAmisDraw(void) {
    dFond(); enTete("Jouer contre un ami", 46); char b[120];
    if (!EL.jeton[0]) wrapText("Pour jouer avec un ami, il faut une partie enregistrée sur le NAS (au démarrage du jeu).", W / 2.f - 400, 200, 800, 24, HEX(0xffffff), 32, -1, 1);
    else if (!EL.nautres) wrapText("Personne près de toi pour l'instant. Retrouve un ami sur la même carte du monde, puis reviens ici (ou va le voir et choisis « Duel de cartes »).", W / 2.f - 420, 200, 840, 24, HEX(0xffffff), 32, -1, 1);
    for (int i = 0; i < EL.nautres && i < 5; i++) { float y = 170 + i * 96.f; int f = DU.amiSel == i && !touchMode;
        carteListe(W / 2.f - 460, y, 920, 76, 16, f, CREAM);
        text(AUTRES_NOM(i), W / 2.f - 430, y + 38, 26, INK, 0, 0, INK);
        button("Duel", W / 2.f + 40, y + 4, 200, 68, 0, HEX(0xd6c6ff));
        button("Échange", W / 2.f + 250, y + 4, 200, 68, 0, HEX(0xc6ecff)); }
    snprintf(b, sizeof b, "Ton deck : %d / %d cartes", P.ndeck, DR.deck); text(b, W / 2, DH - 120, 20, HEX(0xffffff), 1, 1.5f, INK);
    if (!touchMode && EL.nautres) text("A : duel   -   X : échange", W / 2, DH - 150, 18, HEX(0xffffff), 1, 1.5f, INK);
    button("Retour", 40, DH - 92, 220, 70, 0, GRIS);
}

/* ---- l'échange de cartes */
static int dTrocListe(int *l) { int n = 0; for (int c = 0; c < ncd; c++) if (cdPossede(CD[c].id)) l[n++] = c; return n; }
#define D_TR_COLS 4
#define D_TR_LIG 3
static void dTrocEnvoyer(void) {
    int l[MAXCD], n = dTrocListe(l); if (DU.trSel >= n) DU.trSel = n - 1; if (DU.trSel < 0) return;
    const char *id = CD[l[DU.trSel]].id; int b = cdBrillantes(id) >= cdPossede(id);   /* une brillante seulement s'il n'a que ça */
    cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "carte", id); cJSON_AddNumberToObject(o, "b", b);
    { char v[260]; if (cdPossede(id) == 1 && cdVariantesTexte(id, v, sizeof v)) cJSON_AddStringToObject(o, "v", v); }      /* le dernier exemplaire part avec ses variantes */
    cJSON *df = cpDef(id); if (df) cJSON_AddItemToObject(o, "def", df);      /* une carte perso : sa fiche voyage avec elle */
    char *ms = cJSON_PrintUnformatted(o); cJSON_Delete(o); if (!ms) return;
    cJSON *w = cJSON_CreateObject(); cJSON_AddStringToObject(w, "mon", ms); cJSON_AddNumberToObject(w, "valide", DU.trValide); free(ms);
    char *ws = cJSON_PrintUnformatted(w); cJSON_Delete(w); if (!ws) return;
    size_t wl = strlen(ws); if (wl >= 2) { ws[0] = ','; ws[wl - 1] = 0; dEnvoyer(ws); }      /* « {a,b} » -> « ,a,b » */
    free(ws); DU.trRenvoi = 0;
}
static int dTrocUpdate(float dt) {
    int l[MAXCD], n = dTrocListe(l), parPage = D_TR_COLS * D_TR_LIG, pages = (n + parPage - 1) / parPage; if (pages < 1) pages = 1;
    DU.trRenvoi += dt; if (DU.trRenvoi > 2.5f) dTrocEnvoyer();
    cJSON *j = dNetLire();
    if (j) { const char *etat = jstr(j, "etat", "encours");
        DU.trValideSien = (int)jnum(j, "valideSien", 0);
        const char *sien = jstr(j, "sien", ""); DU.trSien = -1;
        int fini = !strcmp(etat, "fini"), annule = !strcmp(etat, "annule");
        if (sien[0]) { cJSON *sj = cJSON_Parse(sien); if (sj) { cJSON *df = cJSON_GetObjectItem(sj, "def");
            DU.trSien = cdIdx(jstr(sj, "carte", "")); if (DU.trSien < 0) DU.trSien = cpVisiteur(df);
            if (fini && DU.trSien >= 0 && CD[DU.trSien].vis) cpImporter(df);          /* sa carte perso entre dans mes cartes */
            DU.trSienB = (int)jnum(sj, "b", 0); snprintf(DU.trSienV, sizeof DU.trSienV, "%s", jstr(sj, "v", "")); cJSON_Delete(sj); } } char raison[140]; snprintf(raison, sizeof raison, "%s", jstr(j, "raison", ""));
        cJSON_Delete(j);
        if (fini && DU.trSien >= 0 && DU.trSel < n) {
            const char *mien = CD[l[DU.trSel]].id; int b = cdBrillantes(mien) >= cdPossede(mien); char msg[200];
            cdEnlever(mien, b); cdAjouterB(CD[DU.trSien].id, 1, DU.trSienB); cdVariantesRecevoir(CD[DU.trSien].id, DU.trSienV); deckNettoyer();
            snprintf(msg, sizeof msg, "Tu as donné %s et tu reçois %s%s !", CD[l[DU.trSel]].nom, CD[DU.trSien].nom, DU.trSienB ? " (brillante)" : "");
            toast(msg); sfx_capture(); duelClasseurVerif(); autoSauver(SA_ECHANGE); DU.enLigne = 0; netMode(1, NULL); return 1; }
        if (fini || annule) { toast(raison[0] ? raison : "Échange annulé."); DU.enLigne = 0; netMode(1, NULL); return 1; } }
    if (!n) { toast("Tu n'as pas encore de cartes à échanger."); dEnvoyer(",\"annule\":1"); DU.enLigne = 0; netMode(1, NULL); return 1; }
    int avant = DU.trSel;
    if (DIN.left && DU.trSel > 0) DU.trSel--; if (DIN.right && DU.trSel < n - 1) DU.trSel++;
    if (DIN.up && DU.trSel >= D_TR_COLS) DU.trSel -= D_TR_COLS; if (DIN.down && DU.trSel + D_TR_COLS < n) DU.trSel += D_TR_COLS;
    if (DIN.lb && DU.trPage > 0) { DU.trPage--; DU.trSel = DU.trPage * parPage; } if (DIN.rb && DU.trPage < pages - 1) { DU.trPage++; DU.trSel = DU.trPage * parPage; }
    DU.trPage = DU.trSel / parPage;
    int k0 = DU.trPage * parPage;
    for (int k = 0; k < parPage && k0 + k < n; k++) if (tapIn(40 + (k % D_TR_COLS) * 118.f, 110 + (k / D_TR_COLS) * 158.f, 104, 130)) DU.trSel = k0 + k;
    if (DU.trPage > 0 && tapIn(40, DH - 92, 100, 70)) { DU.trPage--; DU.trSel = DU.trPage * parPage; }
    if (DU.trPage < pages - 1 && tapIn(370, DH - 92, 100, 70)) { DU.trPage++; DU.trSel = DU.trPage * parPage; }
    if (DU.trSel != avant) { sfx_move(); DU.trValide = 0; dTrocEnvoyer(); }
    if (DIN.ok || tapIn(W - 340, DH - 100, 300, 76)) {
        if (!DU.trValide && DU.trSien < 0) { sfx_back(); toast("Attends de voir la carte de ton ami (sa version du jeu est peut-être trop vieille)."); }
        else { DU.trValide = !DU.trValide; sfx_ok(); dTrocEnvoyer(); } }
    if (DIN.back || tapIn(W - 560, DH - 100, 200, 76)) { sfx_back(); dEnvoyer(",\"annule\":1"); DU.enLigne = 0; netMode(1, NULL); return 1; }
    return 0;
}
static void dTrocDraw(void) {
    dFond(); char b[120];
    snprintf(b, sizeof b, "Échange de cartes avec %s", dTrocNom); enTete(b, 46);
    int l[MAXCD], n = dTrocListe(l), parPage = D_TR_COLS * D_TR_LIG, k0 = DU.trPage * parPage, pages = (n + parPage - 1) / parPage; if (pages < 1) pages = 1;
    for (int k = 0; k < parPage && k0 + k < n; k++) { float x = 40 + (k % D_TR_COLS) * 118.f, y = 110 + (k / D_TR_COLS) * 158.f; int c = l[k0 + k];
        if (k0 + k == DU.trSel) fillRRect(x - 7, y - 7, 118, 144, 14, WITHA(FOCUS, 0.7f));
        dessinCarteMoi(c, x, y, 104, 130, NULL, 1);
        snprintf(b, sizeof b, "x%d", cdPossede(CD[c].id)); text(b, x + 52, y + 142, 14, HEX(0xffffff), 1, 1.2f, INK); }
    if (DU.trPage > 0) button("<", 40, DH - 92, 100, 70, 0, GRIS);
    if (DU.trPage < pages - 1) button(">", 370, DH - 92, 100, 70, 0, GRIS);
    snprintf(b, sizeof b, "%d / %d", DU.trPage + 1, pages); text(b, 255, DH - 57, 20, HEX(0xffffff), 1, 1.5f, INK);
    float cx = 560, cw = (W - cx - 40) / 2.f;
    for (int cote = 0; cote < 2; cote++) { float x = cx + cote * cw;
        panelCol(x, 110, cw - 20, 440, 22, RGBA(255, 250, 235, 0.92f));
        text(cote ? "tu reçois" : "tu donnes", x + (cw - 20) / 2, 140, 22, DOUX2, 1, 0, INK);
        int c = cote ? DU.trSien : (DU.trSel < n ? l[DU.trSel] : -1);
        if (c >= 0) dessinCarteEx(c, x + (cw - 20) / 2 - 110, 170, 220, 276, NULL, 0, 1, cote ? DU.trSienB : cdBrillantes(CD[c].id) >= cdPossede(CD[c].id));
        else text("...", x + (cw - 20) / 2, 300, 40, HEX(0xcbbfd3), 1, 0, INK);
        int ok = cote ? DU.trValideSien : DU.trValide;
        pastille(ok ? "d'accord !" : "réfléchit...", x + (cw - 20) / 2, 500, 19, ok ? MINT : HEX(0xece4ef)); }
    button(DU.trValide ? "Attendre..." : "Échanger !", W - 340, DH - 100, 300, 76, !touchMode, DU.trValide ? GRIS : MINT);
    button("Annuler", W - 560, DH - 100, 200, 76, 0, GRIS);
}

/* ---------------------------------------------------------------- les boosters en boutique (options.h) */
/* une seule ligne dans chaque boutique : elle ouvre le magasin de boosters (édition et sorte au choix) */
static int duelNbBoosters(void) { duelCharger(); int l[MAXEXD], s[BO_N]; return dExtListe(0, l) && dSortesActives(s) ? 1 : 0; }
static void duelBoosterInfo(int e, char *nom, size_t n, int *prix) {
    (void)e; duelCharger(); snprintf(nom, n, "Boosters de cartes");
    *prix = 0; for (int k = 0; k < BO_N; k++) if (DR.boActif[k] && (!*prix || DR.boPrix[k] < *prix)) *prix = DR.boPrix[k];   /* « dès » le moins cher en vente */
}
static void duelMagasin(int retour) {
    static int vu = 0; duelCharger(); DU.retour = retour; DU.mode = DM_MAGASIN; DU.magSel = 0; DU.magType = -1; DU.magChoixType = 0; DU.boDepuisMag = 0;
    if (!vu || !dExtActive(DU.magExt)) DU.magExt = dDerniereActive();               /* la première fois : la dernière édition sortie */
    vu = 1; sub = SUB_DUEL; sfx_ok();
}
static void duelBoosterIcone(float cx, float cy, float size) {
    float w = size * 0.62f, h = size * 0.82f;
    dessinCarte(-1, cx - w / 2 - 5, cy - h / 2 + 3, w, h, NULL, 1, 1);
    dessinCarte(-1, cx - w / 2 + 5, cy - h / 2 - 3, w, h, NULL, 1, 1);
}
