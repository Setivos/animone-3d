/* village.h — le Village des Joueurs et ce qui pousse au jardin (zone 1, étape 4 ; refait pour steve, 2026-12-23 : un seul domaine par joueur) :
   - la carte « village-joueurs » (portail au Village Sakura) : une rue, 15 terrains partagés entre les parties du NAS. Chacun a sa maison (la
     porte mène à « ma-maison » : la sienne, ou celle d'un voisin en visite), un panneau, une boîte aux lettres et un portail ;
   - le portail ouvre le domaine (carte « ferme », domaine.h et ferme.h) : le mien, ou celui du voisin tel que le NAS le connaît (VQ.visiteF).
     Mon domaine s'ouvre aussi depuis le Ranch des Prés : sans NAS, c'est par là ;
   - le panneau d'un terrain libre : on le choisit (le NAS le garde : /api/jeu/quartier_choisir) ; tout le domaine suit si l'on déménage ;
   - la boîte aux lettres : la sienne, on l'ouvre (lettres et cadeaux) ; celle d'un voisin, on y laisse un mot, un cadeau ou les deux ;
   - le jardin (objets « jardin » des cartes : le domaine, la véranda, la serre) : labourer, planter, arroser, récolter (contenu/jardin.json) ;
   - l'enclos des Animones du domaine : jusqu'à 6 Animones de la réserve (Mon.ranch = 2) s'y promènent, produisent et jardinent.
   Le village a besoin du NAS (une partie en ligne, en_ligne.h) : sans lui, le portail reste fermé, et si le NAS ne répond
   plus pendant qu'on y est, on revient au Village Sakura. Réglages : village.json → terrains (tools/copier_histoire.py). */
#pragma once

#define NB_TERRAINS 15
#define QUARTIER "village-joueurs"
#define ENCLOS_CAP 6
#define MAX_PLANTES 48

/* ---------------------------------------------------------------- les réglages (village.json → terrains) */
static struct { int charge, depart, pack, max, nprix, enclos, parJardinier; int prix[8]; } VIL;
static void villageCharger(void) {
    if (VIL.charge) return;
    VIL.charge = 1; VIL.depart = 4; VIL.pack = 4; VIL.max = 20; VIL.enclos = 6; VIL.parJardinier = 4;
    VIL.nprix = 4; VIL.prix[0] = 50000; VIL.prix[1] = 100000; VIL.prix[2] = 150000; VIL.prix[3] = 200000;
    cJSON *j = lireJSON("village.json"), *v = cJSON_GetObjectItem(j, "terrains");
    if (cJSON_IsObject(v)) {
        VIL.depart = (int)jnum(v, "parcellesDepart", 4); VIL.pack = (int)jnum(v, "parcellesParLot", 4); VIL.max = (int)jnum(v, "parcellesMax", 20);
        VIL.enclos = (int)jnum(v, "enclos", 6); VIL.parJardinier = (int)jnum(v, "parcellesParJardinier", 4);
        cJSON *it; int n = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(v, "prix")) if (cJSON_IsNumber(it) && n < 8) VIL.prix[n++] = it->valueint;
        if (n) VIL.nprix = n;
    }
    cJSON_Delete(j);
    VIL.max = VIL.max > 20 ? 20 : VIL.max < 1 ? 1 : VIL.max; VIL.depart = VIL.depart < 1 ? 1 : VIL.depart > VIL.max ? VIL.max : VIL.depart;
    if (VIL.pack < 1) VIL.pack = 1;
    VIL.enclos = VIL.enclos < 1 ? 1 : VIL.enclos > ENCLOS_CAP ? ENCLOS_CAP : VIL.enclos;
}
static int enclosMax(void) { villageCharger(); return VIL.enclos; }
static int mesChamps(void) { return fermeChamps(); }      /* les parcelles de mon domaine (achetées à la ferme) */

/* ---------------------------------------------------------------- les plantes (jardin.json) */
typedef struct { char id[24], nom[40], graine[32], recolte[32], aussi[32]; int quantite, saisons, rare; float minutes; V3 couleur; } Plante;
static Plante PLANTES[MAX_PLANTES]; static int NPLANTES = -1;
static void plantesCharger(void) {
    if (NPLANTES >= 0) return;
    NPLANTES = 0;
    /* jardin.json (celles d'Animone 2D), puis ferme3d.json (atelier → Ferme : de nouvelles, ou le même id pour en changer une) */
    for (int f = 0; f < 2; f++) {
    cJSON *j = lireJSON(f ? "ferme3d.json" : "jardin.json"), *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "plantes")) if (NPLANTES < MAX_PLANTES) {
        int k = 0; while (k < NPLANTES && strcmp(PLANTES[k].id, jstr(it, "id", ""))) k++;
        Plante *p = &PLANTES[k], garde = *p; memset(p, 0, sizeof *p);
        snprintf(p->id, sizeof p->id, "%s", jstr(it, "id", "")); snprintf(p->nom, sizeof p->nom, "%s", jstr(it, "nom", p->id));
        snprintf(p->graine, sizeof p->graine, "%s", jstr(it, "graine", "")); snprintf(p->recolte, sizeof p->recolte, "%s", jstr(it, "recolte", ""));
        p->quantite = (int)jnum(it, "quantite", 2); if (p->quantite < 1) p->quantite = 1;
        p->minutes = (float)jnum(it, "minutes", 30); if (p->minutes < 1) p->minutes = 1;
        p->saisons = saisonsMasque(cJSON_GetObjectItem(it, "saisons"));
        p->couleur = couleurHex(jstr(it, "couleur", "#e8506a"));
        p->rare = cJSON_IsTrue(cJSON_GetObjectItem(it, "rare")); snprintf(p->aussi, sizeof p->aussi, "%s", jstr(it, "aussi", "")); if (!objetDe(p->aussi)) p->aussi[0] = 0;
        if (!p->id[0] || !objetDe(p->graine) || !objetDe(p->recolte)) { *p = garde; continue; }
        if (k == NPLANTES) NPLANTES++;
    }
    cJSON_Delete(j); }
}
static int planteDe(const char *id) { plantesCharger(); for (int i = 0; i < NPLANTES; i++) if (!strcmp(PLANTES[i].id, id)) return i; return -1; }
static const char *SAISON_NOM[4] = {"hiver", "printemps", "été", "automne"};
/* dedans (une serre, la maison), tout pousse toute l'année */
static int planteDeSaison(const Plante *p) { return !p->saisons || C.interieur || (p->saisons >> saisonIdx() & 1); }
static void saisonsTexte(int m, char *b, size_t n) {
    b[0] = 0; if (!m || m == 15) { snprintf(b, n, "toute l'année"); return; }
    for (int k = 0; k < 4; k++) if (m >> k & 1) { size_t l = strlen(b); snprintf(b + l, n - l, "%s%s", l ? ", " : "", SAISON_NOM[k]); }
}
/* un Animone Feuille dans l'équipe chante pour les plantes : elles poussent plus vite */
static int jardinAide(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0 && aLeType(&P.equipe[i], "feuille")) return i; return -1; }
/* ou : la parcelle (NULL : on ne sait pas encore) ; à la ferme, les aidants Feuille aussi (ferme_donnees.h) */
static double etapeSecondes(const Plante *p, const char *ou) { fermeCharger();
    return p->minutes * 60.0 / 3.0 * 100 / FE.vitesse * (jardinAide() >= 0 ? 0.75 : 1.0) * (ou && aideSuit(RA_POUSSE, ou) ? 1 - FE.pousse / 100.0 : 1.0); }
/* à la ferme, un aidant Flamme réchauffe des parcelles : tout y pousse toute l'année */
static int planteDeSaisonIci(const Plante *p, const char *ou) { return planteDeSaison(p) || aideSuit(RA_CHAUFFE, ou); }

/* ---------------------------------------------------------------- l'état du village (le NAS le donne) */
typedef struct {
    int libre, moi, champs, nenc, nj, lettres;
    char id[12], nom[20];
    struct { int esp, brillant; } enc[ENCLOS_CAP];                 /* son enclos */
    struct { char ou[48], plante[24]; int etape, arrose; } jar[JARDIN_MAX];        /* son jardin */
    int aFerme; struct FermeP ferme;                               /* sa ferme, si elle a commencé (ferme.h : on la voit en visite) */
    char sol[32], mur[32]; Meuble meub[MAX_MEUBLES]; int nmeub;     /* sa maison (maison.h : on la voit en visite) */
    int facade; Meuble deh[MAX_DEHORS]; int ndeh; char travaux[240]; struct DomP dom;                           /* sa façade (-1 : celle de la carte), ses décorations dehors */
} Terrain;
typedef struct { int esp, brillant, terrain, mien; float x, z, angle, pause, x0, z0, x1, z1; V3 but; Lecteur l; } Pensionnaire;
static struct {
    Terrain t[NB_TERRAINS + 1]; int connu;                        /* connu : le NAS a répondu */
    int sortieX, sortieZ;                                          /* devant quelle porte on ressortira de la maison */
    int visite, visiteT; char visiteNom[20];                       /* on entre (ou on est) chez un voisin : son terrain */
    int visiteF, fermeX, fermeZ, parRanch;                         /* la visite est dans son domaine ; le portail où l'on ressort au village (0 : pas encore su) ; entré par le ranch */
    int relire;                                                    /* on relit la carte sur place (domaine.h) : rien à redemander au NAS */
    int dest, avecCadeau; char mot[100];                           /* la lettre qu'on écrit */
    char liste[64][32]; int nliste;                                /* les graines, ou les cadeaux possibles (pages du menu) */
    int parcelle;                                                  /* la parcelle où l'on plante */
    Pensionnaire en[ENCLOS_CAP]; int nen;                          /* les Animones de l'enclos du domaine où l'on est */
    float tic, horsT; int retour;
    int essai;                                                     /* les tests sans NAS (autotest.h) : le village fait « comme si » */
    int init; Mesh terre, friche, pousse[4], fruits, goutte, poteau, caisse, drapeau;
} VQ = {.sortieX = -1};

static int quartierIci(void) { return !strcmp(C.id, QUARTIER); }
static int fermeVisite(void) { return VQ.visite && VQ.visiteF && fermeIci(); }      /* on se promène dans la ferme d'un voisin */
static struct FermeP *fermeVue(void) { return fermeVisite() ? &VQ.t[VQ.visiteT].ferme : &P.ferme; }      /* la ferme sous nos yeux */
static int voisinIci(void) { return VQ.visite && (C.maison || fermeVisite()); }      /* chez un voisin : sa maison ou sa ferme */
static int jardiniersMaj(void);   /* les jardiniers de l'enclos (plus bas) */
/* une parcelle existe-t-elle ? (au domaine : celles qui sont achetées) */
static int parcelleActive(const Parcelle *q) { if (fermeIci()) return FE.actif && (!q->rang || q->rang <= fermeChampsDe(fermeVue())); return 1; }
/* une parcelle d'un autre terrain : on regarde sans toucher */
static int parcelleTerrain(const Parcelle *q) { return voisinIci() ? VQ.visiteT : q->terrain; }      /* (la véranda ou la ferme d'un voisin : son terrain à lui) */
static int parcelleVoisine(const Parcelle *q) { return voisinIci() || (q->terrain && quartierIci() && q->terrain != P.terrain); }
static void parcelleCle(const Parcelle *q, char *k, size_t n) { snprintf(k, n, "%.40s:%d", C.id, q->id); }
static int jardinDe(const Parcelle *q) { char k[48]; parcelleCle(q, k, sizeof k); for (int i = 0; i < P.njardin; i++) if (!strcmp(P.jardin[i].ou, k)) return i; return -1; }
static void jardinOter(int k) { if (k < 0 || k >= P.njardin) return; memmove(&P.jardin[k], &P.jardin[k + 1], sizeof P.jardin[0] * (size_t)(P.njardin - k - 1)); P.njardin--; }
/* ce qui pousse dans la parcelle d'un voisin (vu du NAS) ; -1 : rien */
static int parcelleChezVoisin(const Parcelle *q, int *etape, int *arrose) {
    int n = parcelleTerrain(q); if (n < 1 || n > NB_TERRAINS) return -1;
    char k[48]; parcelleCle(q, k, sizeof k); Terrain *t = &VQ.t[n]; *arrose = 1;
    for (int i = 0; i < t->nj; i++) if (!strcmp(t->jar[i].ou, k)) { *etape = t->jar[i].etape; *arrose = t->jar[i].arrose; return planteDe(t->jar[i].plante); }
    return -1;
}
static int meublesLire(cJSON *a, Meuble *L, int max); static int facadeNb(void);   /* maison.h */
static void fermeLire(cJSON *f, struct FermeP *F);      /* ferme.h */
static void domaineLire(cJSON *d, struct DomP *D);      /* domaine.h */
static void visitesRecues(cJSON *v);      /* maison_plus.h : ce que les visiteurs ont arrosé, les mots du livre d'or */
static int quartierLire(cJSON *j) {
    memset(VQ.t, 0, sizeof VQ.t); VQ.connu = 0;
    for (int t = 1; t <= NB_TERRAINS; t++) VQ.t[t].libre = 1;
    cJSON *it, *e; if (!cJSON_GetObjectItem(j, "terrains")) return 0;
    VQ.connu = 1; int mien = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "terrains")) {
        int n = (int)jnum(it, "n", 0); if (n < 1 || n > NB_TERRAINS) continue;
        Terrain *t = &VQ.t[n]; t->libre = (int)jnum(it, "libre", 0); if (t->libre) continue;
        t->moi = (int)jnum(it, "moi", 0); t->champs = (int)jnum(it, "champs", 0); t->lettres = (int)jnum(it, "lettres", 0);
        snprintf(t->id, sizeof t->id, "%s", jstr(it, "id", "")); snprintf(t->nom, sizeof t->nom, "%s", jstr(it, "nom", "?"));
        cJSON_ArrayForEach(e, cJSON_GetObjectItem(it, "enclos")) if (t->nenc < ENCLOS_CAP) {
            int s = espIdx(jstr(e, "animone", "")); if (s < 0) continue;
            t->enc[t->nenc].esp = s; t->enc[t->nenc].brillant = (int)jnum(e, "brillant", 0); t->nenc++; }
        cJSON_ArrayForEach(e, cJSON_GetObjectItem(it, "jardin")) if (t->nj < JARDIN_MAX) {
            snprintf(t->jar[t->nj].ou, 48, "%s", jstr(e, "ou", "")); snprintf(t->jar[t->nj].plante, 24, "%s", jstr(e, "plante", ""));
            t->jar[t->nj].etape = (int)jnum(e, "etape", 0); t->jar[t->nj].arrose = (int)jnum(e, "arrose", 1); t->nj++; }
        t->aFerme = cJSON_IsObject(cJSON_GetObjectItem(it, "ferme")); fermeLire(cJSON_GetObjectItem(it, "ferme"), &t->ferme); domaineLire(cJSON_GetObjectItem(it, "domaine"), &t->dom);
        cJSON *mo = cJSON_GetObjectItem(it, "maison");          /* sa maison : ses meubles, son sol, ses murs */
        snprintf(t->sol, sizeof t->sol, "%s", jstr(mo, "sol", "")); snprintf(t->mur, sizeof t->mur, "%s", jstr(mo, "mur", ""));
        t->nmeub = meublesLire(cJSON_GetObjectItem(mo, "meubles"), t->meub, MAX_MEUBLES);
        t->facade = (int)jnum(it, "facade", -1); t->ndeh = meublesLire(cJSON_GetObjectItem(it, "dehors"), t->deh, MAX_DEHORS);
        { cJSON *tr; snprintf(t->travaux, sizeof t->travaux, ","); cJSON_ArrayForEach(tr, cJSON_GetObjectItem(mo, "travaux")) if (cJSON_IsString(tr)) {      /* ses agrandissements (maison_plus.h) */
            size_t l = strlen(t->travaux); if (l + strlen(tr->valuestring) + 2 < sizeof t->travaux) snprintf(t->travaux + l, sizeof t->travaux - l, "%s,", tr->valuestring); } }
        if (t->moi) mien = n;
    }
    if (mien) P.terrain = mien;
    visitesRecues(cJSON_GetObjectItem(j, "visites"));
    return 1;
}
/* une demande au NAS (bloquante, quelques secondes au plus) ; NULL hors ligne */
static cJSON *quartierAppel(const char *quoi, cJSON *corps) {
    if (!EN_LIGNE) { cJSON_Delete(corps); return NULL; }
    return elDemande(quoi, corps, 1);
}

/* ---------------------------------------------------------------- les enclos : leurs Animones se promènent dans le pré */
static Enclos *enclosDe(int animones) { for (int k = 0; k < C.nencl; k++) if (C.encl[k].animones == animones) return &C.encl[k]; return NULL; }
static void enclosPlacer(void) {
    VQ.nen = 0; Enclos *e = fermeIci() ? enclosDe(1) : NULL; if (!e) return;
    int liste[ENCLOS_CAP][2], n = 0, visite = fermeVisite(); Terrain *t = &VQ.t[VQ.visiteT];
    if (!visite) { for (int i = 0; i < P.nres && n < enclosMax(); i++) if (P.reserve[i].ranch == 2) { liste[n][0] = P.reserve[i].esp; liste[n][1] = P.reserve[i].brillant; n++; } }
    else for (int i = 0; i < t->nenc; i++) { liste[n][0] = t->enc[i].esp; liste[n][1] = t->enc[i].brillant; n++; }
    for (int i = 0; i < n; i++) {
        Pensionnaire *p = &VQ.en[VQ.nen++]; memset(p, 0, sizeof *p);
        p->esp = liste[i][0]; p->brillant = liste[i][1]; p->terrain = visite ? VQ.visiteT : P.terrain; p->mien = !visite;
        p->x0 = e->x0 + .3f; p->z0 = e->y0 + .3f; p->x1 = e->x1 + .7f; p->z1 = e->y1 + .7f;
        p->x = p->x0 + hasard() * (p->x1 - p->x0); p->z = p->z0 + hasard() * (p->z1 - p->z0);
        p->angle = hasard() * 2 * PI; p->pause = hasard() * 3; p->but = v3(p->x, 0, p->z); p->l = lecteurNeuf();
    }
}
static void enclosMaj(float dt) {
    for (int k = 0; k < VQ.nen; k++) {
        Pensionnaire *p = &VQ.en[k]; Modele *mo = &espece(p->esp)->modele;
        float dx = p->but.x - p->x, dz = p->but.z - p->z, d = sqrtf(dx * dx + dz * dz);
        if (d < .05f) {
            if ((p->pause -= dt) <= 0) { p->pause = 1.5f + hasard() * 3.5f; p->but = v3(p->x0 + hasard() * (p->x1 - p->x0), 0, p->z0 + hasard() * (p->z1 - p->z0)); }
            lecteurJouer(&p->l, mo, "attente");
        } else {
            float v = fminf(d, 1.1f * dt); p->x += dx / d * v; p->z += dz / d * v;
            p->angle = angleVers(p->angle, atan2f(dx, dz), clampf(dt * 8, 0, 1));
            lecteurJouer(&p->l, mo, "marche");
        }
        lecteurAvancer(&p->l, dt);
    }
}

/* ---------------------------------------------------------------- arriver au village, en partir */
static void quartierChoisir(int t);
static void villageArrivee(void) {
    cJSON *r = quartierAppel("quartier", cJSON_CreateObject());
    quartierLire(r); cJSON_Delete(r);
    if (VQ.connu && P.terrain >= 1 && P.terrain <= NB_TERRAINS && !VQ.t[P.terrain].moi && VQ.t[P.terrain].libre) {     /* le NAS ne connaît plus mon terrain : je le reprends */
        cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "terrain", P.terrain);
        r = quartierAppel("quartier_choisir", c); quartierLire(r); cJSON_Delete(r);
    }
    if (P.terrain && VQ.connu && !VQ.t[P.terrain].moi) P.terrain = 0;      /* (pris par quelqu'un d'autre entre-temps) */
    if (P.terrain && VQ.t[P.terrain].lettres > 0) { char b[96]; int n = VQ.t[P.terrain].lettres;
        snprintf(b, sizeof b, "Tu as %d lettre%s dans ta boîte aux lettres !", n, n > 1 ? "s" : ""); infoBreve(b); M.infoT = 4; }
}
/* à l'arrivée sur une carte (vie.h → vieCarte) */
static void villageCarte(void) {
    if (fermeIci() && !VQ.visiteF) {                    /* mon domaine : ce que les visiteurs y ont arrosé, avant de faire pousser */
        VQ.visite = 0; if (!VQ.relire && EN_LIGNE && P.terrain && !VQ.essai) { cJSON *r = quartierAppel("quartier", cJSON_CreateObject()); quartierLire(r); cJSON_Delete(r); }
        ranchMaj(); if (jardiniersMaj()) { infoBreve("Tes jardiniers ont travaillé : un panier t'attend au portillon de l'enclos !"); M.infoT = 4; } }
    else if (!C.maison && !fermeIci()) VQ.visite = VQ.visiteF = 0;
    fermeCarte();
    VQ.nen = 0; VQ.horsT = 0;
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_BOITE) {      /* une boîte aux lettres : on ne passe pas au travers */
        int x = (int)C.pnj[i].x, z = (int)C.pnj[i].z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; C.haut[z][x] = 12; } }
    enclosPlacer();
    if (fermeIci() && !fermeVisite() && !AUTOTEST && !aDrap("domaine:vu")) {      /* la première fois : ce qui a changé */
        poserDrap("domaine:vu"); M.nlignes = 0; M.ligne = 0;
        dire("Bienvenue dans ton domaine ! Ta maison, ton potager, ton verger et tes deux enclos sont réunis ici.");
        dire("Tout se réaménage : Menu, puis Décorer. Déplace la maison, les enclos ou les arbres, et repeins les chemins comme tu veux !"); }
    if (quartierIci()) {
        if (VQ.essai) return;
        if (!EN_LIGNE) { VQ.retour = 1; return; }
        villageArrivee();
    } else if (fermeVisite()) { char b[80]; snprintf(b, sizeof b, "Le domaine de %s", VQ.visiteNom); infoBreve(b); M.infoT = 4; }
    else if (C.maison && VQ.visite) { char b[80]; snprintf(b, sizeof b, "La maison de %s", VQ.visiteNom); infoBreve(b); M.infoT = 4; }
}
/* devant le portail du terrain n, au village (une partie reprise dans son domaine ne l'a pas encore passé) */
static int portailDe(int n) {
    cJSON *j = lireJSON("cartes/" QUARTIER ".json"), *o; int ok = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "passages")) if ((int)jnum(o, "terrain", 0) == n && !strcmp(jstr(o, "carte", ""), FERME)) { VQ.fermeX = (int)jnum(o, "x", 0); VQ.fermeZ = (int)jnum(o, "y", 0) + 1; ok = 1; }
    cJSON_Delete(j); return ok;
}
/* un passage (monde.h) : 1 s'il est fermé ; il peut aussi changer l'arrivée (en sortant de la maison : devant sa porte) */
static int maisonCondition(const char *si);      /* maison_plus.h : chez un voisin, ses agrandissements à lui */
static int voisinArroser(int terrain, const char *ou);      /* maison_plus.h */
static int villagePassage(Passage *ps) {
    if (ps->si[0] && !maisonCondition(ps->si)) { M.nlignes = 0; M.ligne = 0; dire(ps->refus[0] ? ps->refus : "Il n'y a rien par ici... pour l'instant."); return 1; }
    if (!strcmp(ps->carte, QUARTIER) && !C.maison && strcmp(C.id, "serre-du-village") && !fermeIci() && !EN_LIGNE) {
        M.nlignes = 0; M.ligne = 0;
        dire("Le portail du Village des Joueurs ne s'ouvre qu'en ligne : le village vit sur le NAS de la maison.");
        dire("Joue une partie en ligne (écran titre, « Jouer en ligne ») pour y avoir ta maison et tes voisins.");
        return 1;
    }
    if (quartierIci() && ps->terrain >= 1 && ps->terrain <= NB_TERRAINS) {      /* la porte d'une maison */
        Terrain *t = &VQ.t[ps->terrain];
        int dom = !strcmp(ps->carte, FERME);
        if (t->libre) { M.nlignes = 0; M.ligne = 0; dire(dom ? "Le portail est fermé : ce domaine n'a pas encore d'habitant." : "La porte est fermée : cette maison n'a pas encore d'habitant."); dire("Lis le panneau du terrain pour le choisir."); return 1; }
        VQ.sortieX = ps->x; VQ.sortieZ = ps->y; P.ferme.maison = 0;
        VQ.visite = !t->moi; VQ.visiteF = dom && !t->moi; VQ.visiteT = ps->terrain; if (dom) { VQ.fermeX = ps->x; VQ.fermeZ = ps->y + 1; VQ.parRanch = 0; if (!t->moi) compter("visiter-ferme", 1); } snprintf(VQ.visiteNom, sizeof VQ.visiteNom, "%s", t->nom);
        return 0;
    }
    if (fermeIci() && !strcmp(ps->carte, "ma-maison")) { P.ferme.maison = ps->y * 100 + ps->x + 1; return 0; }     /* la maison de la ferme : la mienne, ou celle du voisin en visite */
    if (!strcmp(C.id, "ranch") && !strcmp(ps->carte, FERME)) { VQ.visite = VQ.visiteF = 0; VQ.parRanch = 1; return 0; }
    if (fermeIci() && !strcmp(ps->carte, QUARTIER)) {                      /* sortir du domaine : devant son portail, ou au ranch (hors ligne, ou si l'on en vient) */
        if (!fermeVisite() && (VQ.parRanch || !P.terrain || !(EN_LIGNE || VQ.essai))) { cJSON *J = lireJSON("ferme3d.json"), *a = cJSON_GetObjectItem(J, "acces");
            snprintf(ps->carte, sizeof ps->carte, "%s", jstr(a, "carte", "ranch")); int ay = (int)jnum(a, "y", 11); ps->vx = (int)jnum(a, "x", 12); ps->vy = ay > 0 ? ay - 1 : 1; cJSON_Delete(J); return 0; }
        if (!fermeVisite() && !portailDe(P.terrain)) return 0;
        ps->vx = VQ.fermeX; ps->vy = VQ.fermeZ; return 0; }
    if (C.maison && !strcmp(ps->carte, QUARTIER) && P.ferme.maison) { int k = P.ferme.maison - 1; P.ferme.maison = 0; snprintf(ps->carte, sizeof ps->carte, FERME); ps->vx = k % 100; ps->vy = k / 100 + 1; return 0; }
    if (C.maison && !strcmp(ps->carte, QUARTIER) && VQ.sortieX >= 0) { ps->vx = VQ.sortieX; ps->vy = VQ.sortieZ + 1; }
    return 0;
}

/* ---------------------------------------------------------------- le panneau d'un terrain */
static int panneauT;
static int villagePanneau(Habitant *h); static Habitant *panneauH;
static const char *facadeNom(int f); static void decorOuvrir(void);   /* maison.h */
static void domaineEntrer(int n) {      /* par le panneau : comme par le portail */
    if (!portailDe(n)) return;
    Passage p = {.terrain = n, .x = VQ.fermeX, .y = VQ.fermeZ - 1, .vx = 13, .vy = 1}; snprintf(p.carte, sizeof p.carte, FERME);
    M.nlignes = 0; M.ligne = 0; if (!villagePassage(&p)) { mondeEntrer(FERME, p.vx + .5f, p.vy + .5f); M.angle = 0; }
}
static int chezMoi(int n) { return n == DOM_MOI || (P.terrain && n == P.terrain && (fermeIci() || VQ.t[n].moi)); }
static void panneauChoix(int r) {
    if (chezMoi(panneauT)) {
        if (r == 0 || r == 1) { int n = facadeNb(); if (n) P.facade = (P.facade + (r == 0 ? 1 : n - 1)) % n; sauvegarder(); if (panneauH) villagePanneau(panneauH); return; }
        if (r == 2) { if (fermeIci()) decorOuvrir(); else domaineEntrer(panneauT); }
        return; }
    if (VQ.t[panneauT].libre) { if (r == 0) quartierChoisir(panneauT); }
    else if (r == 0) domaineEntrer(panneauT);
}
static int villagePanneau(Habitant *h) {
    int n = h->terrain; char b[300]; if ((n < 1 || n > NB_TERRAINS) && n != DOM_MOI) return 0;
    panneauT = n; V.hab = NULL; panneauH = h;
    if (chezMoi(n)) {
        int nf = facadeNb(), prix = fermeChampsPrix(); compter("ouvrir-panneau", 1); char d[40] = "Ton domaine"; if (n != DOM_MOI) snprintf(d, sizeof d, "Domaine %d : chez toi", n);
        size_t l = (size_t)snprintf(b, sizeof b, "%s ! Façade : %s (%d sur %d). Ton potager a %d parcelles.", d, facadeNom(P.facade), P.facade % (nf ? nf : 1) + 1, nf, mesChamps());
        if (prix && fermeIci()) snprintf(b + l, sizeof b - l, " Pour l'agrandir : le tableau de la ferme.");
        static const char *L[2][4] = {{"Façade suivante", "Façade d'avant", "Entrer", "C'est parfait"}, {"Façade suivante", "Façade d'avant", "Réaménager", "C'est parfait"}};
        vieQuestion(b, L[fermeIci()], 4, panneauChoix); return 1; }
    if (n == DOM_MOI) return 0;
    Terrain *t = &VQ.t[n];
    if (fermeVisite()) { snprintf(b, sizeof b, "Le domaine de %s. Regarde, caresse, arrose : tout ce qui pousse reste à son jardinier.", VQ.visiteNom); dire(b); return 1; }
    if (!VQ.connu) { snprintf(b, sizeof b, "Domaine %d.", n); dire(b); return 1; }
    if (t->libre) {
        if (P.terrain) snprintf(b, sizeof b, "Domaine %d : libre. Tu habites déjà au %d. Tu veux déménager ici ? (Tout ton domaine te suit.)", n, P.terrain);
        else snprintf(b, sizeof b, "Domaine %d : libre ! Une maison, un potager, un verger et deux enclos, à arranger comme tu veux. Tu le choisis ?", n);
        const char *L[2] = {P.terrain ? "Je déménage ici" : "Je le prends !", P.terrain ? "Je reste chez moi" : "Pas maintenant"};
        vieQuestion(b, L, 2, panneauChoix); return 1; }
    snprintf(b, sizeof b, "Domaine %d : chez %s. Envie de visiter ?", n, t->nom);
    static const char *L[2] = {"Entrer", "Pas maintenant"}; vieQuestion(b, L, 2, panneauChoix); return 1;
}
static void quartierChoisir(int n) {
    M.nlignes = 0; M.ligne = 0;
    if (VQ.essai) {                     /* (les tests sans NAS) */
        for (int t = 1; t <= NB_TERRAINS; t++) if (VQ.t[t].moi) { VQ.t[t].moi = 0; VQ.t[t].libre = 1; }
        VQ.t[n].libre = 0; VQ.t[n].moi = 1; snprintf(VQ.t[n].nom, sizeof VQ.t[n].nom, "Toi");
    } else {
        cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "terrain", n);
        cJSON *r = quartierAppel("quartier_choisir", c); const char *err = r ? jstr(r, "erreur", "") : "Le NAS ne répond pas : réessaie dans un moment.";
        if (err[0]) { dire(err); cJSON_Delete(r); return; }
        quartierLire(r); cJSON_Delete(r);
    }
    P.terrain = n; sauvegarder();
    char b[200]; snprintf(b, sizeof b, "Le domaine %d est à toi ! Passe le portail : ta maison, ton potager et tes enclos t'attendent.", n); dire(b);
}

/* ---------------------------------------------------------------- la boîte aux lettres */
static const char *MOTS[4] = {"Coucou, voisin !", "Ton jardin est superbe !", "Merci pour tout !", "Viens jouer avec moi !"};
static void lettreEnvoyer(const char *objet) {
    cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "terrain", VQ.dest); cJSON_AddStringToObject(c, "texte", VQ.mot);
    if (objet) cJSON_AddStringToObject(c, "objet", objet);
    cJSON *r = quartierAppel("quartier_lettre", c); const char *err = r ? jstr(r, "erreur", "") : "Le NAS ne répond pas : ta lettre n'est pas partie.";
    M.nlignes = 0; M.ligne = 0; char b[220];
    if (err[0]) dire(err);
    else {
        if (objet) sacAjouter(objet, -1);
        sauvegarder();
        snprintf(b, sizeof b, "Tu glisses ta lettre%s dans la boîte de %s. Elle la trouvera en passant chez elle !", objet ? " et ton cadeau" : "", VQ.t[VQ.dest].nom); dire(b);
    }
    cJSON_Delete(r);
}
static void cadeauOuvrir(void) {
    VQ.nliste = 0;
    for (int i = 0; i < P.nsac && VQ.nliste < 64; i++) { cJSON *o = objetDe(P.sac[i].id);
        if (o && P.sac[i].n > 0 && strcmp(jstr(o, "type", ""), "cle")) snprintf(VQ.liste[VQ.nliste++], 32, "%s", P.sac[i].id); }
    if (!VQ.nliste) { M.nlignes = 0; M.ligne = 0; dire("Ton sac est vide : rien à offrir pour l'instant."); return; }
    pageOuvrir(PG_CADEAU);
}
static void motChoisi(int k) {
    snprintf(VQ.mot, sizeof VQ.mot, "%s", MOTS[k & 3]);
    if (VQ.avecCadeau) cadeauOuvrir(); else lettreEnvoyer(NULL);
}
static void boiteChoix(int r) {
    if (r >= 3) return;
    VQ.avecCadeau = r >= 1; VQ.mot[0] = 0;
    if (r == 1) { cadeauOuvrir(); return; }
    vieQuestion("Quel petit mot ?", MOTS, 4, motChoisi);
}
static void villageBoite(Habitant *h) {
    int n = h->terrain; char b[400];
    if (n < 1 || n > NB_TERRAINS || !VQ.connu) { dire("Une boîte aux lettres."); return; }
    Terrain *t = &VQ.t[n]; V.hab = NULL;
    if (t->libre && !fermeIci()) { dire("Une boîte aux lettres toute neuve... mais personne n'habite encore ici."); return; }
    if (t->moi) {
        cJSON *r = quartierAppel("quartier_releve", cJSON_CreateObject()), *it; int nl = 0;
        if (!r || jstr(r, "erreur", "")[0]) { dire("Le NAS ne répond pas : reviens plus tard."); cJSON_Delete(r); return; }
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "lettres")) {
            const char *de = jstr(it, "de", "?"), *tx = jstr(it, "texte", ""), *ob = jstr(it, "objet", "");
            if (tx[0]) snprintf(b, sizeof b, "Une lettre de %s : « %s »", de, tx); else snprintf(b, sizeof b, "Un paquet de %s !", de);
            dire(b);
            if (ob[0] && objetDe(ob)) { sacAjouter(ob, 1); snprintf(b, sizeof b, "Avec un cadeau : %s !", objetNom(ob)); dire(b); }
            nl++;
        }
        cJSON_Delete(r); t->lettres = 0;
        if (!nl) dire("Ta boîte aux lettres est vide pour l'instant.");
        else sauvegarder();
        return;
    }
    VQ.dest = n; snprintf(b, sizeof b, "La boîte aux lettres de %s.", t->nom);
    const char *L[4] = {"Un petit mot", "Un cadeau", "Les deux", "Rien"};
    vieQuestion(b, L, 4, boiteChoix);
}
/* l'établi d'un terrain : seulement le sien */
static int villageEtabli(Habitant *h) {
    (void)h; if (!fermeVisite()) return 0;
    char b[120]; snprintf(b, sizeof b, "C'est l'établi de %s.", VQ.visiteNom); dire(b);
    return 1;
}

/* ---------------------------------------------------------------- le jardin */
static int feHasard(int pour100) { return (!AUTOTEST || FE.force) && rand() % 1000 < pour100 * 10; }
/* une étape de plus : la plante a de nouveau soif ; mûre, elle est parfois dorée ou géante ; à la ferme, une chenille arrive parfois */
static void etapeAvance(int k) {
    fermeCharger(); P.jardin[k].etape++; P.jardin[k].arrose = 0;
    if (P.jardin[k].etape >= 3) { P.jardin[k].nuis = 0; if (!P.jardin[k].q) P.jardin[k].q = feHasard(FE.doree) ? 2 : feHasard(FE.geante) ? 3 : 1; return; }
    if (fermeNum(P.jardin[k].ou) && FE.nuis && !aideCases(RA_CHASSE) && feHasard(FE.nuisChance) && !(P.ferme.epouvantail && rand() % 100 < FE.epouProtege)) P.jardin[k].nuis = 1;
}
static void parcellePousse(int k) {
    int pl = planteDe(P.jardin[k].plante); if (pl < 0) return;
    if (P.jardin[k].arrose && P.jardin[k].etape < 3 && (double)time(NULL) - P.jardin[k].t >= etapeSecondes(&PLANTES[pl], P.jardin[k].ou)) { etapeAvance(k); P.jardin[k].t = (double)time(NULL); }
}
static void panierAjout(const char *id, int n);
/* la récolte de la parcelle k (dans le sac, ou dans le panier des aidants) : la quantité ; *q : sa qualité ; la parcelle est libre (à labourer de nouveau) */
static int recolteFaire(int k, int panier, int *q) {
    Plante *p = &PLANTES[planteDe(P.jardin[k].plante)]; int ql = P.jardin[k].q, n = p->quantite + (!panier && rand() % 3 == 0); char ou[48]; snprintf(ou, sizeof ou, "%s", P.jardin[k].ou);
    void (*don)(const char *, int) = panier ? panierAjout : sacAjouter;
    if (ql == 3) n *= FE.geanteFois;
    don(p->recolte, n); if (p->aussi[0]) don(p->aussi, 1);
    if (ql == 2 && objetDe("legume-dore")) don("legume-dore", 1);
    if (ql == 3 && objetDe("legume-geant")) don("legume-geant", 1);
    jardinOter(k); laboureOter(ou); if (aideSuit(RA_LABOURE, ou)) labourer(ou);
    if (q) *q = ql;
    return n;
}
static int pluieIci(void) { return !C.interieur && (!strcmp(C.meteo, "pluie") || !strcmp(C.meteo, "orage")); }
static void jardinMaj(float dt) {
    if ((VQ.tic += dt) < 1) return;
    VQ.tic = 0;
    for (int i = 0; i < C.nparc; i++) { int k = jardinDe(&C.parc[i]); if (k < 0) continue;
        if (!P.jardin[k].arrose && !P.jardin[k].nuis && P.jardin[k].etape < 3 && pluieIci()) { P.jardin[k].arrose = 1; P.jardin[k].t = (double)time(NULL); }
        parcellePousse(k); }
}
/* la parcelle visée : celle sous les pieds, sinon celle juste devant */
static int parcelleCible(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle); int best = -1; float bd = 1e9f;
    for (int i = 0; i < C.nparc; i++) { Parcelle *q = &C.parc[i]; if (!parcelleActive(q)) continue;
        float dx = q->x + .5f - M.x, dz = q->y + .5f - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d < .6f) return i;
        if (d < 1.3f && (dx * fx + dz * fz) / d > .5f && d < bd) { bd = d; best = i; } }
    return best;
}
static V3 parcelleP(const Parcelle *q) { return v3(q->x + .5f, hauteurSol(q->x + .5f, q->y + .5f), q->y + .5f); }
/* le geste du jardinier : toujours bref, puis il reprend son repos ou sa marche (steve, 2026-12-23) ; marcher l'arrête (gesteMarche, emotes.h) */
static struct { int geste, parc, coups; float t; } JG = {0, -1, 0, 0};       /* parc : la parcelle qu'on laboure (la terre change au premier coup) */
static void jardinGeste(int g) {
    joueurMaillage(); persoGeste(&JOUEUR, g, g == GST_SURPRIS ? 1 : 0); JG.geste = g; JG.parc = -1; JG.coups = 0; JG.t = 0;
}
static int jardinGesteEnCours(void) { return JG.geste && JOUEUR.geste == JG.geste; }
/* la houe et l'arrosoir dans la main de celui qui jardine (d'après son geste) ; aussi pour les joueurs en ligne */
static void jardinOutil(const PersoM *m, float angle) {
    if (m->geste != GST_LABOURE && m->geste != GST_ARROSE) return;
    float e = m->e > 0 ? m->e : 1, k = e * clampf(m->gw * 2, 0, 1); M4 q = m4mul(m4trans(m->main[1]), m4rotY(angle));
    const Mesh *o = recMesh(m->geste == GST_LABOURE ? "outil-houe" : "arrosoir-habitant"); if (!o) return;
    dessinerM(o, m4mul(q, m4mul(m4rotX(m->geste == GST_LABOURE ? 2.05f - 2.0f * houeLeve(m->gesteT) : .55f), m4echelle(v3(k, k, k)))));
}
/* chaque image ; 1 tant que la houe n'a pas touché la terre (on ne marche pas encore) */
static int jardinGesteMaj(float dt) {
    if (!JG.geste) return 0;
    JG.t += dt; int fini = !jardinGesteEnCours();
    if (JG.geste == GST_LABOURE && JG.parc >= 0 && JG.parc < C.nparc) { V3 p = parcelleP(&C.parc[JG.parc]);
        if (!fini && JG.coups < 2 && JG.t >= HOUE_COUP + HOUE_T * JG.coups) { JG.coups++; if (JG.coups == 1) BRUIT("ferme-labourer", sfx_grass()); fermeEclats(p, 0x7a5232, JG.coups == 1 ? 7 : 5); } }
    else if (JG.geste == GST_ARROSE && !fini && JG.t < 1.2f && natAlea() < dt * 30) { V3 av = v3(sinf(M.angle), 0, cosf(M.angle));
        particule(0, vadd(JOUEUR.main[1], vmul(av, .26f)), vadd(vmul(av, .35f + natAlea() * .3f), v3((natAlea() - .5f) * .2f, -.2f, (natAlea() - .5f) * .2f)), .45f, .022f, .012f, v3(.55f, .8f, 1), .85f); }
    if (fini) { JG.geste = 0; JG.parc = -1; return 0; }
    if (JG.geste == GST_LABOURE && !JG.coups && !MN.page && !M.nlignes && !V.choix) { M.vitesse = 0; M.marche = 0; return 1; }
    return 0;
}
static void planter(int pl) {
    Plante *p = &PLANTES[pl]; Parcelle *q = &C.parc[VQ.parcelle]; char b[240];
    M.nlignes = 0; M.ligne = 0;
    char ou[48]; parcelleCle(q, ou, sizeof ou);
    if (P.njardin >= JARDIN_MAX || sacCompte(p->graine) <= 0) return;
    if (!planteDeSaisonIci(p, ou)) { char s[60]; saisonsTexte(p->saisons, s, sizeof s);
        snprintf(b, sizeof b, "Ce n'est pas la saison : %s ne pousse pas en %s. Elle se plante : %s.", p->nom, SAISON_NOM[saisonIdx()], s); dire(b); return; }
    int k = P.njardin++; memset(&P.jardin[k], 0, sizeof P.jardin[k]);
    parcelleCle(q, P.jardin[k].ou, sizeof P.jardin[k].ou); snprintf(P.jardin[k].plante, sizeof P.jardin[k].plante, "%s", p->id);
    P.jardin[k].t = (double)time(NULL); P.jardin[k].arrose = pluieIci();
    sacAjouter(p->graine, -1); compter("planter", 1); BRUIT("ferme-planter", sfx_grass()); jardinGeste(GST_RAMASSE); fermeEclats(parcelleP(q), 0x8a5a34, 5); sauvegarder();
    snprintf(b, sizeof b, "Tu plantes : %s. %s", p->nom, P.jardin[k].arrose ? "La pluie l'arrose déjà !" : "N'oublie pas de l'arroser !"); infoBreve(b);
}
/* arroser : la case visée, et ses voisines avec un meilleur arrosoir (arrosoirNiveau) ; renvoie combien de plantes ont bu */
static int parcelleArroser(int i) {
    Parcelle *q = &C.parc[i]; if (!parcelleActive(q) || parcelleVoisine(q)) return 0;
    int k = jardinDe(q); if (k < 0 || planteDe(P.jardin[k].plante) < 0) return 0;
    parcellePousse(k); if (P.jardin[k].arrose || P.jardin[k].nuis || P.jardin[k].etape >= 3) return 0;
    P.jardin[k].arrose = 1; P.jardin[k].t = (double)time(NULL); compter("arroser", 1); fermeEclats(vadd(parcelleP(q), v3(0, .5f, 0)), 0x8fc8ff, 5); return 1;
}
static int jardinArroser(int i) {
    int n = parcelleArroser(i), niv = arrosoirNiveau(); Parcelle *q = &C.parc[i]; if (niv < 2) return n;
    int sx = fabsf(sinf(M.angle)) > .7f ? (sinf(M.angle) > 0 ? 1 : -1) : 0, sz = sx ? 0 : cosf(M.angle) > 0 ? 1 : -1, r = niv - 2;
    for (int o = 0; o < C.nparc; o++) if (o != i) { int dx = C.parc[o].x - q->x, dz = C.parc[o].y - q->y;
        if (niv == 2 ? (dx == sx && dz == sz) || (dx == 2 * sx && dz == 2 * sz) : abs(dx) <= r && abs(dz) <= r) n += parcelleArroser(o); }
    return n;
}
static void jardinAction(int i) {
    Parcelle *q = &C.parc[i]; char b[260]; plantesCharger();
    M.nlignes = 0; M.ligne = 0;
    if (parcelleVoisine(q)) {
        int e = 0, ar = 1, pl = parcelleChezVoisin(q, &e, &ar);
        if (pl >= 0 && e < 3 && !ar) { char k[48]; parcelleCle(q, k, sizeof k); voisinArroser(parcelleTerrain(q), k); return; }      /* arroser pour lui (steve, 2026-12-23) */
        if (pl >= 0) { snprintf(b, sizeof b, "Ici pousse : %s.", PLANTES[pl].nom); dire(b); if (e >= 3) dire("Elle est prête à être récoltée... par son jardinier !"); }
        else dire("Cette parcelle ne t'appartient pas : chacun cultive son domaine.");
        return;
    }
    int k = jardinDe(q);
    if (k >= 0 && planteDe(P.jardin[k].plante) < 0) { jardinOter(k); k = -1; }       /* une plante retirée du contenu */
    char ou[48]; parcelleCle(q, ou, sizeof ou); fermeCharger();
    if (k < 0 && FE.labourer && laboureDe(ou) < 0) {                                 /* labourer */
        labourer(ou); compter("labourer", 1); if (hypotf(q->x + .5f - M.x, q->y + .5f - M.z) > .5f) M.angle = atan2f(q->x + .5f - M.x, q->y + .5f - M.z);       /* tourné vers elle */
        jardinGeste(GST_LABOURE); JG.parc = i;
        infoBreve("Tu laboures la terre : elle est prête à semer !"); sauvegarder(); return; }
    if (k < 0) {                                                                     /* choisir la graine */
        VQ.parcelle = i; VQ.nliste = 0;
        for (int p = 0; p < NPLANTES && VQ.nliste < 64; p++) if (sacCompte(PLANTES[p].graine) > 0) snprintf(VQ.liste[VQ.nliste++], 32, "%s", PLANTES[p].id);
        if (!VQ.nliste) { dire("Une parcelle de terre toute prête."); dire("Il te faut des graines pour y planter quelque chose : on en vend à la boutique."); return; }
        pageOuvrir(PG_GRAINES); return;
    }
    parcellePousse(k);
    Plante *p = &PLANTES[planteDe(P.jardin[k].plante)];
    if (P.jardin[k].etape >= 3) {                                                    /* la récolte */
        int ql, n = recolteFaire(k, 0, &ql); compGagner("jardinage", -1); missionEvent(MI_RECOLTER, p->recolte, n); compter("recolte-jardin", 1);
        int f = premierDebout(); if (f >= 0) amiGain(&P.equipe[f], 1);
        jardinGeste(GST_RAMASSE); BRUIT(ql ? "ferme-dore" : "ferme-recolter", sfx_item()); fermeEclats(vadd(parcelleP(q), v3(0, .4f, 0)), ql == 2 ? 0xffd84a : 0x8fd46a, 8);
        snprintf(b, sizeof b, "Tu récoltes %d x %s !", n, objetNom(p->recolte)); infoBreve(b);
        if (ql == 2) { compter("recolte-doree", 1); dire("Oh ! Une récolte toute dorée !"); dire("Tu gardes précieusement ce légume doré : le jury du concours de la ferme va l'adorer."); }
        if (ql == 3) { compter("recolte-geante", 1); snprintf(b, sizeof b, "Ça alors, une plante géante ! Tu récoltes %d x %s d'un coup, et un légume géant.", n, objetNom(p->recolte)); dire(b); }
        sauvegarder(); return;
    }
    if (P.jardin[k].nuis) {                                                          /* une chenille gourmande : la faire partir */
        P.jardin[k].nuis = 0; compter("chasser-nuisible", 1); jardinGeste(GST_SURPRIS); BRUIT("ferme-nuisible", sfx_pop()); fermeEclats(vadd(parcelleP(q), v3(0, .4f, 0)), 0xb8d84a, 6);
        infoBreve("Ouste ! La petite chenille s'en va grignoter ailleurs."); sauvegarder(); return; }
    if (!P.jardin[k].arrose) {                                                       /* arroser */
        int a = jardinAide(), nb = jardinArroser(i); jardinGeste(GST_ARROSE); BRUIT("ferme-arroser", sfx_eau());
        if (nb > 1) snprintf(b, sizeof b, "Tu arroses %d plantes d'un coup !", nb);
        else if (a >= 0) snprintf(b, sizeof b, "Tu arroses. %s chante doucement : elle poussera plus vite !", P.equipe[a].surnom);
        else snprintf(b, sizeof b, "Tu arroses : %s. Elle va pouvoir pousser.", p->nom);
        infoBreve(b); sauvegarder(); return;
    }
    double reste = etapeSecondes(p, P.jardin[k].ou) - ((double)time(NULL) - P.jardin[k].t); int mn = (int)ceil(reste / 60); if (mn < 1) mn = 1;
    static const char *ETAPES[3] = {"La graine se repose sous la terre.", "Une petite pousse sort de terre !", "Le plant grandit bien."};
    dire(ETAPES[P.jardin[k].etape]);
    snprintf(b, sizeof b, "%s : encore %d minute%s environ avant l'étape suivante.", p->nom, mn, mn > 1 ? "s" : ""); dire(b);
}
/* ce que fera le bouton A sur cette parcelle (l'étiquette au-dessus) */
static void jardinEtiquette(int i, char *b, size_t n) {
    Parcelle *q = &C.parc[i];
    if (parcelleVoisine(q)) { int e = 0, ar = 1, pl = parcelleChezVoisin(q, &e, &ar);
        if (pl >= 0 && e < 3 && !ar) snprintf(b, n, "Arroser pour %s", VQ.t[parcelleTerrain(q)].nom); else snprintf(b, n, "Jardin d'un voisin");
        return; }
    int k = jardinDe(q), pl = k >= 0 ? planteDe(P.jardin[k].plante) : -1;
    char ou[48]; parcelleCle(q, ou, sizeof ou); fermeCharger();
    if (pl < 0) { snprintf(b, n, FE.labourer && laboureDe(ou) < 0 ? "Labourer" : "Planter"); return; }
    if (P.jardin[k].etape >= 3) { snprintf(b, n, "Récolter : %s%s", PLANTES[pl].nom, P.jardin[k].q == 2 ? " (dorée !)" : P.jardin[k].q == 3 ? " (géante !)" : ""); return; }
    if (P.jardin[k].nuis) { snprintf(b, n, "Chasser la chenille"); return; }
    if (!P.jardin[k].arrose) { snprintf(b, n, "Arroser : %s", PLANTES[pl].nom); return; }
    double reste = etapeSecondes(&PLANTES[pl], P.jardin[k].ou) - ((double)time(NULL) - P.jardin[k].t); int mn = (int)ceil(reste / 60); if (mn < 1) mn = 1;
    snprintf(b, n, "%s : %d/3, %d min", PLANTES[pl].nom, P.jardin[k].etape + 1, mn);
}
/* en marchant sur une parcelle qui a soif, on l'arrose au passage */
static void villageCase(int x, int z) {
    for (int i = 0; i < C.nparc; i++) { Parcelle *q = &C.parc[i]; if (q->x != x || q->y != z || !parcelleActive(q) || parcelleVoisine(q)) continue;
        int k = jardinDe(q), pl = k >= 0 ? planteDe(P.jardin[k].plante) : -1; if (pl < 0 || !parcelleArroser(i)) return;
        char b[120]; snprintf(b, sizeof b, "Tu arroses %s au passage.", PLANTES[pl].nom); infoBreve(b); return; }
}


/* ---------------------------------------------------------------- les jardiniers de l'enclos (comme Animone 2D) :
   les Animones de mon enclos d'un type jardinier (production.json → jardiniers : Feuille, Onde) s'occupent de mon jardin
   du village pendant que je n'y suis pas : ils arrosent, récoltent ce qui est mûr (dans un panier, au portillon) et
   replantent la même graine si le sac en a. Chacun s'occupe de « parcellesParJardinier » parcelles (village.json). */
static struct { int charge, ntypes, nesp; char types[8][16], esp[16][32]; } JARD;
static int jardinierEst(const Mon *m) {
    if (!JARD.charge) { JARD.charge = 1; cJSON *j = lireJSON("production.json"), *g = cJSON_GetObjectItem(j, "jardiniers"), *it;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(g, "types")) if (cJSON_IsString(it) && JARD.ntypes < 8) snprintf(JARD.types[JARD.ntypes++], 16, "%s", it->valuestring);
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(g, "especes")) if (cJSON_IsString(it) && JARD.nesp < 16) snprintf(JARD.esp[JARD.nesp++], 32, "%s", it->valuestring);
        cJSON_Delete(j); }
    for (int i = 0; i < JARD.nesp; i++) if (!strcmp(JARD.esp[i], ESP[m->esp].id)) return 1;
    for (int i = 0; i < JARD.ntypes; i++) if (aLeType(m, JARD.types[i])) return 1;
    return 0;
}
static int jardiniersNb(void) { int n = 0; for (int i = 0; i < P.nres; i++) if (P.reserve[i].ranch == 2 && jardinierEst(&P.reserve[i])) n++; return n; }
static void panierAjout(const char *id, int n) {
    for (int i = 0; i < P.npanier; i++) if (!strcmp(P.panier[i].id, id)) { P.panier[i].n += n; return; }
    if (P.npanier < 32) { snprintf(P.panier[P.npanier].id, 32, "%s", id); P.panier[P.npanier++].n = n; }
}
/* un jardinier ou un aidant récolte la parcelle k (dans le panier) et replante la même graine si le sac en a (saison : la vérifier) ;
   0 : la parcelle est vide, et la plante k n'existe plus */
static int jardinReplanter(int k, int saison) {
    char ou[48], pl[24]; snprintf(ou, sizeof ou, "%s", P.jardin[k].ou); snprintf(pl, sizeof pl, "%s", P.jardin[k].plante); double t = P.jardin[k].t;
    Plante *p = &PLANTES[planteDe(pl)]; recolteFaire(k, 1, NULL);
    if (sacCompte(p->graine) <= 0 || (saison && p->saisons && !(p->saisons >> saisonIdx() & 1))) return 0;
    sacAjouter(p->graine, -1); labourer(ou);
    memmove(&P.jardin[k + 1], &P.jardin[k], sizeof P.jardin[0] * (size_t)(P.njardin - k)); P.njardin++; memset(&P.jardin[k], 0, sizeof P.jardin[k]);
    snprintf(P.jardin[k].ou, sizeof P.jardin[k].ou, "%s", ou); snprintf(P.jardin[k].plante, sizeof P.jardin[k].plante, "%s", pl); P.jardin[k].t = t; P.jardin[k].arrose = 1;
    return 1;
}
/* les jardiniers passent (à l'arrivée au village) : renvoie le nombre de récoltes */
static int jardiniersMaj(void) {
    double now = (double)time(NULL);
    if (P.champsT <= 0 || P.champsT > now) { P.champsT = now; return 0; }
    int nj = jardiniersNb(); double depuis = P.champsT; P.champsT = now;
    if (!nj) return 0;
    villageCharger(); plantesCharger(); fermeCharger();
    int capa = nj * VIL.parJardinier, vu = 0, recoltes = 0;
    for (int k = 0; k < P.njardin && vu < capa; k++) {
        if (!fermeNum(P.jardin[k].ou)) continue;
        vu++;
        for (int tour = 0; tour < 200; tour++) {
            int pl = planteDe(P.jardin[k].plante); if (pl < 0) break;
            Plante *p = &PLANTES[pl]; double d = p->minutes * 60.0 / 3.0 * 100 / FE.vitesse;
            if (P.jardin[k].etape >= 3) {                                   /* mûre : ils récoltent, et replantent si le sac a la graine */
                recoltes++;
                if (jardinReplanter(k, 1)) continue;
                k--; break;
            }
            if (!P.jardin[k].arrose) { P.jardin[k].arrose = 1; if (P.jardin[k].t < depuis) P.jardin[k].t = depuis; }
            if (now - P.jardin[k].t >= d) { etapeAvance(k); P.jardin[k].t += d; }
            else break;
        }
    }
    return recoltes;
}
/* le panier du portillon : tout va dans le sac ; le texte « 3 x Baie, 2 x Pomme » dans b */
static int panierRamasser(char *b, size_t n) {
    size_t l = 0; int tot = 0; b[0] = 0;
    for (int i = 0; i < P.npanier; i++) { sacAjouter(P.panier[i].id, P.panier[i].n); tot += P.panier[i].n;
        if (l + 50 < n) l += (size_t)snprintf(b + l, n - l, "%s%d x %s", i ? ", " : "", P.panier[i].n, nomObjet(P.panier[i].id)); }
    P.npanier = 0; return tot;
}

/* ---------------------------------------------------------------- l'enclos (le portillon) */
/* l'écran de l'enclos, avec ses jardiniers (comme le message du ranch d'Animone 2D) */
static void enclosOuvrir(void) {
    RVAL = 2; ranchOuvrir();
    int nj = jardiniersNb();
    if (nj) snprintf(MN.msg, sizeof MN.msg, "%d jardinier%s s'occupe%s de ton jardin. (Feuille et Onde aiment jardiner.)", nj, nj > 1 ? "s" : "", nj > 1 ? "nt" : "");
    else snprintf(MN.msg, sizeof MN.msg, "Jusqu'à %d Animones. Les Feuille et les Onde s'occupent du jardin !", enclosMax());
    MN.msgT = 4;
}
static void enclosParler(Enclos *e) {
    Terrain *t = &VQ.t[VQ.visiteT]; char b[300]; (void)e;
    M.nlignes = 0; M.ligne = 0;
    if (!fermeVisite()) {          /* mon enclos : l'écran du ranch, pour l'enclos (RVAL = 2 jusqu'à sa fermeture) */
        RVAL = 2; ranchMaj(); jardiniersMaj();          /* comme Animone 2D : les jardiniers passent aussi au portillon */
        char l[300];
        if (P.npanier) { char j[300]; panierRamasser(j, sizeof j); snprintf(b, sizeof b, "Tes jardiniers ont récolté pendant ton absence : %s !", j); dire(b); sauvegarder(); }
        if (productionRamasser(l, sizeof l)) { snprintf(b, sizeof b, "Tes Animones t'attendaient au portillon avec un panier : %s !", l); dire(b); sauvegarder(); M.apresLignes = enclosOuvrir; return; }
        if (M.nlignes) { M.apresLignes = enclosOuvrir; return; }    /* le panier des jardiniers d'abord, puis l'enclos */
        enclosOuvrir(); return;
    }
    size_t n = (size_t)snprintf(b, sizeof b, "L'enclos de %s", t->nom);
    if (!t->nenc) snprintf(b + n, sizeof b - n, " est vide pour l'instant.");
    else { n += (size_t)snprintf(b + n, sizeof b - n, " :");
        for (int i = 0; i < t->nenc && n < sizeof b - 60; i++) n += (size_t)snprintf(b + n, sizeof b - n, "%s %s%s", i ? "," : "", ESP[t->enc[i].esp].nom, t->enc[i].brillant ? " (brillant !)" : "");
        snprintf(b + n, sizeof b - n, ". Ils ont l'air heureux !"); }
    dire(b);
}

/* ---------------------------------------------------------------- A dans le monde (vie.h → vieInteragir) */
static int villageInteragir(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle);
    if (fermeIci()) for (int k = 0; k < C.nencl; k++) {
        Enclos *e = &C.encl[k]; if (!e->animones) continue; float dx = e->x + .5f - M.x, dz = e->y + .5f - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d < .6f || (d < 1.4f && (dx * fx + dz * fz) / d > .3f)) { M.angle = atan2f(dx, dz); enclosParler(e); return 1; }
    }
    int i = parcelleCible(); if (i < 0) return fermeInteragir();
    jardinAction(i); return 1;
}

/* ---------------------------------------------------------------- chaque image */
static void villageMaj(float dt) {
    jardinMaj(dt); fermeMaj(dt);
    if (fermeIci()) enclosMaj(dt);
    if (VQ.retour && ETAT == E_MONDE && !M.nlignes) {          /* hors ligne au village : retour au Village Sakura */
        VQ.retour = 0;
        float x = 4.5f, z = 16.5f;
        mondeEntrer("village-sakura", x, z); P.x = M.x; P.z = M.z; sauvegarder();
        dire("Le portail du Village des Joueurs s'est refermé : il ne s'ouvre qu'en ligne. Te voilà au Village Sakura.");
        return;
    }
    if (quartierIci() && EN_LIGNE && EL.mx) {                  /* le NAS ne répond plus : le portail se referme */
        int hors; SDL_LockMutex(EL.mx); hors = EL.horsLigne; SDL_UnlockMutex(EL.mx);
        VQ.horsT = hors ? VQ.horsT + dt : 0;
        if (VQ.horsT > 15 && !M.nlignes && !MN.page) { VQ.horsT = 0; VQ.retour = 1; }
    }
}

/* ---------------------------------------------------------------- les pages du menu : les graines, les cadeaux */
static int villageLignes(void) { return MN.page == PG_GRAINES || MN.page == PG_CADEAU ? VQ.nliste : 0; }
static int villageMajPage(int retour) {
    if (MN.page != PG_GRAINES && MN.page != PG_CADEAU) return 0;
    if (retour) { MN.page = PG_AUCUNE; return 1; }
    if (!IN.a || MN.sel >= VQ.nliste) return 1;
    char id[32]; snprintf(id, sizeof id, "%s", VQ.liste[MN.sel]);
    int pg = MN.page; MN.page = PG_AUCUNE;
    if (pg == PG_GRAINES) { int p = planteDe(id); if (p >= 0) planter(p); }
    else lettreEnvoyer(id);
    return 1;
}
static int villageDessinerPage(void) {
    if (MN.page != PG_GRAINES && MN.page != PG_CADEAU) return 0;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); char b[200];
    if (MN.page == PG_GRAINES) {
        char ou[48]; parcelleCle(&C.parc[VQ.parcelle], ou, sizeof ou); cadre("Que veux-tu planter ?");
        snprintf(b, sizeof b, "Saison : %s%s", SAISON_NOM[saisonIdx()], C.interieur ? " (à l'abri : tout pousse)" : ""); texte(b, lx, 102 * ECH, 20 * ECH, C4(0x8a5a2b, 1));
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < VQ.nliste; k++) { int p = planteDe(VQ.liste[MN.premier + k]); if (p < 0) continue;
            snprintf(b, sizeof b, "x%d%s", sacCompte(PLANTES[p].graine), planteDeSaisonIci(&PLANTES[p], ou) ? "" : "  (pas de saison)");
            ligneIco(PLANTES[p].recolte); ligneListe(k, MN.premier + k == MN.sel, PLANTES[p].nom, b); }
        int p = MN.sel < VQ.nliste ? planteDe(VQ.liste[MN.sel]) : -1;
        if (p >= 0) { char s[60]; saisonsTexte(PLANTES[p].saisons, s, sizeof s);
            snprintf(b, sizeof b, "Donne %d x %s, en %d minutes environ (trois étapes, à arroser à chaque fois).", PLANTES[p].quantite, objetNom(PLANTES[p].recolte), (int)PLANTES[p].minutes);
            char so[48]; snprintf(so, sizeof so, "%d graine%s", sacCompte(PLANTES[p].graine), sacCompte(PLANTES[p].graine) > 1 ? "s" : ""); float y = pageObjet(PLANTES[p].recolte, PLANTES[p].nom, so, b);
            snprintf(b, sizeof b, "Se plante : %s.", s); y = pageLigneIco(saisonIdx() == 0 ? "ui:printemps" : saisonIdx() == 1 ? "ui:ete" : saisonIdx() == 2 ? "ui:automne" : "ui:hiver", b, y + 10 * ECH, planteDeSaisonIci(&PLANTES[p], ou) ? 0x3d9a5a : 0xd9534f);
            if (jardinAide() >= 0) { snprintf(b, sizeof b, "%s chante pour les plantes : elles poussent plus vite.", P.equipe[jardinAide()].surnom); pageLigneIco("ui:coeur", b, y, 0x8a5a2b); } }
        aide("A : planter    B : retour");
    } else {
        snprintf(b, sizeof b, "Un cadeau pour %s", VQ.t[VQ.dest].nom); cadre(b);
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < VQ.nliste; k++) { const char *id = VQ.liste[MN.premier + k];
            snprintf(b, sizeof b, "x%d", sacCompte(id)); ligneIco(id); ligneListe(k, MN.premier + k == MN.sel, objetNom(id), b); }
        if (MN.sel < VQ.nliste) { float y = pageObjet(VQ.liste[MN.sel], NULL, NULL, NULL);
            if (VQ.mot[0]) { snprintf(b, sizeof b, "Avec ton mot : « %s »", VQ.mot); pageLigneIco("ui:carnet", b, y + 12 * ECH, 0x8a5a2b); } }
        aide("A : offrir    B : retour");
    }
    return 1;
}

/* ---------------------------------------------------------------- la sauvegarde */
static void domaineSauver(cJSON *j); static void domaineMigrer(void);   /* domaine.h */
static void evtSauver(cJSON *j); static void evtChargerPartie(cJSON *j);   /* evenements3d.h */
static void villageSauver(cJSON *j) {
    if (P.terrain) cJSON_AddNumberToObject(j, "terrain", P.terrain);
    if (P.champsT > 0) cJSON_AddNumberToObject(j, "champsT", P.champsT);
    if (P.npanier) { cJSON *a = cJSON_AddArrayToObject(j, "panier");
        for (int i = 0; i < P.npanier; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", P.panier[i].id); cJSON_AddNumberToObject(o, "n", P.panier[i].n); cJSON_AddItemToArray(a, o); } }
    if (P.champs) cJSON_AddNumberToObject(j, "champs", P.champs);
    if (P.njardin) { cJSON *a = cJSON_AddArrayToObject(j, "jardin");
        for (int i = 0; i < P.njardin; i++) { cJSON *o = cJSON_CreateObject();
            cJSON_AddStringToObject(o, "ou", P.jardin[i].ou); cJSON_AddStringToObject(o, "plante", P.jardin[i].plante);
            cJSON_AddNumberToObject(o, "etape", P.jardin[i].etape); cJSON_AddNumberToObject(o, "arrose", P.jardin[i].arrose); cJSON_AddNumberToObject(o, "t", P.jardin[i].t);
            if (P.jardin[i].q) cJSON_AddNumberToObject(o, "q", P.jardin[i].q);
            if (P.jardin[i].nuis) cJSON_AddNumberToObject(o, "nuis", 1);
            cJSON_AddItemToArray(a, o); } }
    if (P.nlaboure) { cJSON *a = cJSON_AddArrayToObject(j, "laboure"); for (int i = 0; i < P.nlaboure; i++) cJSON_AddItemToArray(a, cJSON_CreateString(P.laboure[i])); }
    fermeSauver(j); domaineSauver(j); evtSauver(j);
}
static void villageChargerPartie(cJSON *j) {
    P.terrain = (int)jnum(j, "terrain", 0); P.champs = (int)jnum(j, "champs", 0); cJSON *o;
    P.champsT = jnum(j, "champsT", 0);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "panier")) if (P.npanier < 32 && objetDe(jstr(o, "id", ""))) {
        snprintf(P.panier[P.npanier].id, 32, "%s", jstr(o, "id", "")); P.panier[P.npanier].n = (int)jnum(o, "n", 1); P.npanier++; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "jardin")) if (P.njardin < JARDIN_MAX) {
        snprintf(P.jardin[P.njardin].ou, 48, "%s", jstr(o, "ou", "")); snprintf(P.jardin[P.njardin].plante, 24, "%s", jstr(o, "plante", ""));
        P.jardin[P.njardin].etape = (int)jnum(o, "etape", 0); P.jardin[P.njardin].arrose = (int)jnum(o, "arrose", 0); P.jardin[P.njardin].t = jnum(o, "t", 0);
        P.jardin[P.njardin].q = (int)jnum(o, "q", 0); P.jardin[P.njardin].nuis = (int)jnum(o, "nuis", 0);
        if (P.jardin[P.njardin].ou[0]) P.njardin++; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "laboure")) if (P.nlaboure < JARDIN_MAX && cJSON_IsString(o)) snprintf(P.laboure[P.nlaboure++], 48, "%s", o->valuestring);
    fermeChargerPartie(j); domaineLire(cJSON_GetObjectItem(j, "domaine"), &P.dom); if (!cJSON_GetObjectItem(j, "domaine")) domaineMigrer();      /* une partie d'avant le domaine */
    VQ.fermeX = VQ.fermeZ = VQ.parRanch = 0; evtChargerPartie(j);
}

/* ---------------------------------------------------------------- le dessin */
static void villageInit(void) {
    if (VQ.init) return;
    VQ.init = 1; Constr c = {0};
    /* une parcelle : de la terre retournée, trois sillons */
    cBoite(&c, transfo(v3(0, .02f, 0), v3(0, 0, 0), v3(.46f, .05f, .46f)), couleurHex("#7a5232"), 0);
    for (int k = -1; k <= 1; k++) cBoite(&c, transfo(v3(0, .06f, k * .29f), v3(0, 0, 0), v3(.42f, .045f, .09f)), couleurHex("#5e3d22"), 0);
    VQ.terre = envoyer(&c);
    /* pas encore labourée : de la terre tassée, quelques herbes et des cailloux */
    cBoite(&c, transfo(v3(0, .01f, 0), v3(0, 0, 0), v3(.45f, .035f, .45f)), couleurHex("#a98a5c"), 0);
    for (int k = 0; k < 5; k++) { float a = k * 1.3f, x = cosf(a) * (.14f + .05f * k), z = sinf(a) * (.12f + .05f * k);
        for (int h = -1; h <= 1; h++) cTronc(&c, transfo(v3(x + h * .03f, .08f, z), v3(0, 0, -h * 22), v3(1, .12f, 1)), .014f, .003f, couleurHex(k % 2 ? "#7fbf5a" : "#6aa94c"), 0, 4); }
    cSphere(&c, transfo(v3(.22f, .05f, .26f), v3(0, 0, 0), v3(.07f, .045f, .06f)), couleurHex("#c4baa8"), 0, 6, 4); cSphere(&c, transfo(v3(-.28f, .05f, -.2f), v3(0, 0, 0), v3(.05f, .035f, .05f)), couleurHex("#b5ab9a"), 0, 6, 4);
    VQ.friche = envoyer(&c);
    /* les quatre étapes : la graine sous un petit tas de terre, la pousse, le plant, le plant fini (ses fruits à part) */
    cSphere(&c, transfo(v3(0, .08f, 0), v3(0, 0, 0), v3(.18f, .06f, .18f)), couleurHex("#6a4528"), 0, 8, 4);
    cSphere(&c, transfo(v3(.03f, .14f, .02f), v3(0, 0, 0), v3(.04f, .03f, .04f)), couleurHex("#d9b571"), 0, 6, 3);
    VQ.pousse[0] = envoyer(&c);
    cTronc(&c, transfo(v3(0, .16f, 0), v3(0, 0, 0), v3(1, .2f, 1)), .015f, .015f, couleurHex("#4f8f2f"), 0, 5);
    for (int k = -1; k <= 1; k += 2) cSphere(&c, transfo(v3(k * .07f, .25f, 0), v3(0, 0, k * 30), v3(.08f, .025f, .05f)), couleurHex("#6cc04a"), 0, 6, 3);
    VQ.pousse[1] = envoyer(&c);
    cTronc(&c, transfo(v3(0, .25f, 0), v3(0, 0, 0), v3(1, .4f, 1)), .02f, .015f, couleurHex("#4f8f2f"), 0, 5);
    for (int k = 0; k < 4; k++) { float a = k * PI / 2 + .4f;
        cSphere(&c, transfo(v3(cosf(a) * .1f, .22f + k * .06f, sinf(a) * .1f), v3(0, -a * 57.3f, 25), v3(.12f, .03f, .07f)), couleurHex("#5fb43e"), 0, 6, 3); }
    VQ.pousse[2] = envoyer(&c);
    cSphere(&c, transfo(v3(0, .34f, 0), v3(0, 0, 0), v3(.32f, .28f, .32f)), couleurHex("#4f9f36"), 0, 10, 7);
    cSphere(&c, transfo(v3(.1f, .5f, -.05f), v3(0, 0, 0), v3(.2f, .18f, .2f)), couleurHex("#62b847"), 0, 8, 5);
    cTronc(&c, transfo(v3(0, .06f, 0), v3(0, 0, 0), v3(1, .12f, 1)), .04f, .03f, couleurHex("#5a3f24"), 0, 6);
    VQ.pousse[3] = envoyer(&c);
    static const float FX[6][3] = {{-.2f, .42f, .18f}, {.22f, .5f, .1f}, {.05f, .62f, .22f}, {-.12f, .55f, -.2f}, {.2f, .36f, -.18f}, {-.25f, .3f, -.05f}};
    for (int k = 0; k < 6; k++) cSphere(&c, transfo(v3(FX[k][0], FX[k][1], FX[k][2]), v3(0, 0, 0), v3(.075f, .075f, .075f)), couleurHex("#ffffff"), .35f, 7, 5);
    VQ.fruits = envoyer(&c);
    /* une goutte : la plante a soif */
    cSphere(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(.08f, .1f, .08f)), couleurHex("#8fc8ff"), .7f, 8, 5);
    cTronc(&c, transfo(v3(0, .12f, 0), v3(0, 0, 0), v3(1, .1f, 1)), .05f, .0f, couleurHex("#8fc8ff"), .7f, 8);
    VQ.goutte = envoyer(&c);
    /* la boîte aux lettres : un poteau, la boîte (à la couleur du terrain), un petit drapeau rouge */
    cBoite(&c, transfo(v3(0, .45f, 0), v3(0, 0, 0), v3(.1f, .9f, .1f)), couleurHex("#9a6a45"), 0);
    VQ.poteau = envoyer(&c);
    cBoite(&c, transfo(v3(0, 1.0f, 0), v3(0, 0, 0), v3(.36f, .26f, .5f)), couleurHex("#ffffff"), 0);
    cTronc(&c, transfo(v3(0, 1.13f, 0), v3(90, 0, 0), v3(1, .5f, 1)), .18f, .18f, couleurHex("#ffffff"), 0, 10);
    cBoite(&c, transfo(v3(0, 1.0f, .255f), v3(0, 0, 0), v3(.2f, .04f, .01f)), couleurHex("#3a3440"), 0);
    VQ.caisse = envoyer(&c);
    cBoite(&c, transfo(v3(.2f, 1.2f, 0), v3(0, 0, 0), v3(.03f, .36f, .03f)), couleurHex("#3a3440"), 0);
    cBoite(&c, transfo(v3(.2f, 1.33f, .1f), v3(0, 0, 0), v3(.02f, .12f, .18f)), couleurHex("#ff5050"), .2f);
    VQ.drapeau = envoyer(&c);
}
/* une boîte aux lettres (histoire.h) : rose, la mienne ; bleue, un voisin ; grise, un terrain libre */
static void villageDessinerBoite(Habitant *h, V3 p) {
    villageInit();
    Terrain *t = h->terrain >= 1 && h->terrain <= NB_TERRAINS ? &VQ.t[h->terrain] : NULL;
    V3 c = t && t->moi ? couleurHex("#ff8fb8") : t && !t->libre ? couleurHex("#8fc8ff") : couleurHex("#d9cdd6");
    M4 m = m4trans(p);
    dessinerM(&VQ.poteau, m); dessiner(&VQ.caisse, m, c.x, c.y, c.z, 1);
    if (t && t->moi && t->lettres > 0) dessinerM(&VQ.drapeau, m4mul(m, m4rotY(sinf(TEMPS * 5) * .15f)));
    dessinerOmbre(p, .3f);
}
static void villageDessiner3D(void) {
    fermeDessiner3D();
    if (!C.nparc && !VQ.nen) return;
    villageInit(); plantesCharger(); fermeCharger();
    int cible = !M.nlignes && !MN.page ? parcelleCible() : -1;
    for (int i = 0; i < C.nparc; i++) {
        Parcelle *q = &C.parc[i]; if (!parcelleActive(q)) continue;
        V3 p = v3(q->x + .5f, hauteurSol(q->x + .5f, q->y + .5f), q->y + .5f);
        if (vlen(vsub(p, CAM)) > 34 || !boiteVisible(vadd(p, v3(-.5f, 0, -.5f)), vadd(p, v3(.5f, 1, .5f)))) continue;
        int pl = -1, e = 0, arrose = 0, ql = 1, nuis = 0, terre = 1;
        if (parcelleVoisine(q)) { pl = parcelleChezVoisin(q, &e, &arrose); }
        else { int k = jardinDe(q); char ou[48]; parcelleCle(q, ou, sizeof ou); terre = k >= 0 || !FE.labourer || (laboureDe(ou) >= 0 && (JG.parc != i || JG.coups));
            if (k >= 0) { pl = planteDe(P.jardin[k].plante); e = P.jardin[k].etape; arrose = P.jardin[k].arrose; ql = P.jardin[k].q; nuis = P.jardin[k].nuis; }
            if (fermeIci() && aideSuit(RA_CHAUFFE, ou)) dessinerM(fermeModele("ferme-serre"), m4trans(p)); }
        float f = pl >= 0 && arrose && e < 3 ? .62f : 1, s = i == cible ? 1.1f + .08f * sinf(TEMPS * 6) : 1;    /* mouillée : plus sombre ; visée : elle pulse */
        dessiner(terre ? &VQ.terre : &VQ.friche, m4trans(p), f * s, f * s, f * (i == cible ? 1.2f : 1), 1);
        if (pl < 0) continue;
        float bal = sinf(TEMPS * 2 + i) * .03f; M4 m = m4mul(m4trans(p), m4mul(m4rotY(q->id * .7f), m4rotZ(bal)));
        /* le modèle de la plante (culture-<id>, admin → Décors) : plus petite et plus verte à la 3e étape, puis mûre ; de loin ou sans modèle, l'ancien plant */
        char nm[40]; snprintf(nm, sizeof nm, "culture-%s", PLANTES[pl].id); Mesh *cu = e >= 2 && vlen(vsub(p, CAM)) < 17 ? fermeModele(nm) : NULL;
        if (cu && cu->n) { float t = e == 2 ? .66f : ql == 3 ? 1.9f : 1.18f; M4 mc = m4mul(m, m4echelle(v3(t, t, t)));
            if (e == 2) dessiner(cu, mc, .72f, .95f, .66f, 1); else if (ql == 2) dessiner(cu, mc, 1.45f, 1.15f, .5f, 1); else dessinerM(cu, mc);
            if (e >= 3 && ql == 2) for (int b = 0; b < 3; b++) { float a = TEMPS * 1.3f + b * 2.1f; dessiner(&VQ.goutte, m4mul(m4trans(vadd(p, v3(sinf(a) * .38f, .35f + .25f * sinf(a * 1.7f), cosf(a) * .38f))), m4echelle(v3(.35f, .35f, .35f))), 2, 1.4f, .5f, 1); } }
        else { dessinerM(&VQ.pousse[e > 3 ? 3 : e], m); if (e >= 3) { V3 c = PLANTES[pl].couleur; dessiner(&VQ.fruits, m, c.x, c.y, c.z, 1); } }
        if (nuis) { float a = TEMPS * .9f + i; dessinerM(fermeModele("ferme-nuisible"), m4mul(m4trans(vadd(p, v3(sinf(a) * .27f, .08f, cosf(a) * .27f))), m4rotY(a + PI / 2))); }
        else if (e < 3 && !arrose) dessinerM(&VQ.goutte, m4trans(vadd(p, v3(.2f, .75f + .06f * sinf(TEMPS * 4 + i), 0))));
    }
    for (int k = 0; k < VQ.nen; k++) {                      /* les Animones des enclos */
        Pensionnaire *p = &VQ.en[k]; Espece *e = espece(p->esp); V3 s = v3(p->x, hauteurSol(p->x, p->z), p->z);
        float d = vlen(vsub(s, CAM)); if (d > 40 || !boiteVisible(vadd(s, v3(-.6f, 0, -.6f)), vadd(s, v3(.6f, 1.2f, .6f)))) continue;
        float k2 = .62f * e->echelle;
        dessinerEspece(e, m4mul(m4trans(s), m4mul(m4rotY(p->angle), m4echelle(v3(k2, k2, k2)))), &p->l, lodPourDistance(d), 1, 1, 1, 1);
        dessinerOmbre(s, .3f);
    }
}
static void villageDessiner2D(void) {
    fermeDessiner2D();
    float x, y; char b[80];
    if (M.nlignes || MN.page || V.choix || V.calin) return;
    int i = parcelleCible();
    if (i >= 0 && !jardinGesteEnCours()) { Parcelle *q = &C.parc[i];
        if (versEcran(v3(q->x + .5f, hauteurSol(q->x + .5f, q->y + .5f) + 1.1f, q->y + .5f), &x, &y)) { jardinEtiquette(i, b, sizeof b); bulleTexte(x, y, b, 0xeaf6d8, 0x2b4a1c); } }
    if (quartierIci()) for (int k = 0; k < C.npnj; k++) {     /* le nom de l'habitant, au-dessus de sa boîte aux lettres, quand on passe près */
        Habitant *h = &C.pnj[k]; if (h->sorte != HB_BOITE || h->terrain < 1 || h->terrain > NB_TERRAINS) continue;
        Terrain *t = &VQ.t[h->terrain]; if (t->libre) continue;
        float dx = h->x - M.x, dz = h->z - M.z; if (dx * dx + dz * dz > 40) continue;
        if (!versEcran(v3(h->x, hauteurSol(h->x, h->z) + 1.7f, h->z), &x, &y)) continue;
        bulleTexte(x, y, t->moi ? "Chez moi" : t->nom, t->moi ? 0xffd6e6 : 0xf3ead9, 0x5a3a1c);
    }
}
