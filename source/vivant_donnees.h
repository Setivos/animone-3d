/* vivant_donnees.h — les réglages du « monde vivant » (contenu/vivant.json, le même fichier qu'Animone 2D, copié par
   tools/copier_histoire.py). Tout a une valeur par défaut ici : sans le fichier, le jeu marche pareil.
   Inclus juste après contenu.h (avant jeu.h) : le caractère d'un Animone compte dans ses statistiques (calculerStats).
   La météo des combats reste celle de combat.json (combat.h) ; les couleurs, celles de couleurs.json (couleurs.h). */
#pragma once

enum { ST_PV, ST_ATQ, ST_DEF, ST_VIT, ST_N };
static const char *ST_IDS[ST_N] = {"pv", "atq", "def", "vit"};
/* ce qu'aime un caractère (son petit effet en dehors des statistiques) */
enum { AI_AUCUN, AI_FRIANDISE, AI_CALIN, AI_TROUVAILLE, AI_RANCH, AI_VICTOIRE, AI_FUITE, AI_N };
static const char *AI_IDS[AI_N] = {"", "friandise", "calin", "trouvaille", "ranch", "victoire", "fuite"};
static const char *AI_TXT[AI_N] = {"", "Les friandises lui font deux fois plus plaisir.", "Les câlins comptent double pour lui.",
                                   "Il trouve parfois un objet en te suivant.", "Il devient ton ami en se reposant au ranch.",
                                   "Chaque victoire le rapproche deux fois plus de toi.", "Il arrive toujours à fuir un combat sauvage."};
typedef struct { char id[20], nom[24]; int plus, moins, aime; char repl[3][120]; int nrepl; } Caractere;
#define MAXCAR 24
#define MAXRUB 32
#define MAXEVOB 96
#define MAXGOUT 96
/* les conditions d'une évolution à embranchements */
enum { EC_AUCUNE, EC_JOUR, EC_NUIT, EC_PLUIE, EC_NEIGE, EC_CARTE, EC_OBJET, EC_CARACTERE, EC_AMITIE, EC_COMPETENCE, EC_N };
static const char *EC_IDS[EC_N] = {"", "jour", "nuit", "pluie", "neige", "carte", "objet", "caractere", "amitie", "competence"};
/* les styles des dresseurs */
enum { SY_NORMAL, SY_FONCEUR, SY_RUSE, SY_PRUDENT, SY_CHAMPION, SY_N };
static const char *SY_IDS[SY_N] = {"normal", "fonceur", "ruse", "prudent", "champion"};
#define MAXMETEOC 6
static struct {
    int gen;
    int carActif; float carBonus; Caractere car[MAXCAR]; int ncar;
    struct { char id[24], nom[48], drapeau[64]; int victoires; } rub[MAXRUB]; int nrub;
    struct { char esp[32], vers[32], val[40]; int niveau, cond; } evo[MAXEVOB]; int nevo;
    int eveilActif, eveilAmi, eveilTours, eveilPuis; float eveilBonus;
    int meteoActif; struct { char id[16], texte[140]; float mult[MAX_TYPES]; float degats; int immun[MAX_TYPES]; } met[MAXMETEOC]; int nmet;
    int apActif, apMax, apAmi; struct { char esp[32], obj[28]; } gout[MAXGOUT]; int ngout; char goutType[MAX_TYPES][28]; char seul[32][32]; int nseul;
    int styDefaut, styChampion; struct { char nom[28]; int style; } sty[64]; int nsty;
    int expActif, expEquipe, expDurees[3], expOeuf, expCarte; char expObj[16][28]; int nexpObj;
    struct { char carte[48], drapeau[64], variante[64]; } var[32]; int nvar;
    int routeActif, routeDeck, routeEtapes, routeBoss, routePv;
    int cpActif, cpSemaine, cpPrix, cpBonusMax, cpRanch, cpRenommer, cpRendu;
    int scActif, scJour, scBoosters;
    int faActif, faRecompense, maActif, chActif;
    int coActif, coSauvage, coHeritage, coMutation, ncoPal; unsigned coPal[16];   /* l'élevage de couleurs (couleurs.h) */
} VIV;

static void vivAjoutCar(const char *id, const char *nom, int plus, int moins, int aime, const char *r1, const char *r2, const char *r3) {
    if (VIV.ncar >= MAXCAR) return;
    Caractere *c = &VIV.car[VIV.ncar++]; memset(c, 0, sizeof *c);
    snprintf(c->id, sizeof c->id, "%s", id); snprintf(c->nom, sizeof c->nom, "%s", nom); c->plus = plus; c->moins = moins; c->aime = aime;
    const char *r[3] = {r1, r2, r3}; for (int k = 0; k < 3; k++) if (r[k] && r[k][0]) snprintf(c->repl[c->nrepl++], 120, "%s", r[k]);
}
static void vivDefauts(void) {
    int g = VIV.gen; memset(&VIV, 0, sizeof VIV); VIV.gen = g;
    VIV.carActif = 1; VIV.carBonus = 0.1f;
    vivAjoutCar("gourmand", "Gourmand", ST_PV, ST_VIT, AI_FRIANDISE, "%s renifle ta poche : il sent une friandise !", "%s se lèche les babines en pensant au goûter.", "%s regarde les baies avec envie.");
    vivAjoutCar("peureux", "Peureux", ST_VIT, ST_ATQ, AI_FUITE, "%s se cache derrière toi... puis ressort, rassuré.", "%s sursaute au moindre bruit.", "%s te tient compagnie, tout près.");
    vivAjoutCar("fier", "Fier", ST_ATQ, ST_DEF, AI_VICTOIRE, "%s bombe le torse : il est sûr de gagner le prochain combat !", "%s prend la pose. Il veut que tout le monde le voie.", "%s marche devant, la tête haute.");
    vivAjoutCar("curieux", "Curieux", ST_VIT, ST_DEF, AI_TROUVAILLE, "%s fouille partout. Qu'est-ce qu'il a trouvé ?", "%s regarde chaque fleur de très près.", "%s veut aller voir ce qu'il y a là-bas !");
    vivAjoutCar("calin", "Câlin", ST_PV, ST_ATQ, AI_CALIN, "%s se frotte contre ta jambe.", "%s tend la tête pour une caresse.", "%s ne te quitte pas d'une semelle.");
    vivAjoutCar("dormeur", "Dormeur", ST_DEF, ST_VIT, AI_RANCH, "%s bâille... Une petite sieste ?", "%s s'est presque endormi en marchant !", "%s rêve sûrement d'un bon coussin.");
    vivAjoutCar("taquin", "Taquin", ST_ATQ, ST_PV, AI_TROUVAILLE, "%s t'a chipé ton chapeau ! Non, c'était pour rire.", "%s fait des grimaces aux passants.", "%s rit tout seul.");
    vivAjoutCar("calme", "Calme", ST_DEF, ST_ATQ, AI_CALIN, "%s regarde les nuages passer.", "%s respire tranquillement.", "%s n'est jamais pressé.");
    vivAjoutCar("hardi", "Hardi", ST_ATQ, ST_VIT, AI_VICTOIRE, "%s cherche un adversaire à sa taille.", "%s n'a peur de rien.", "%s fonce le premier, comme toujours.");
    vivAjoutCar("malin", "Malin", ST_VIT, ST_PV, AI_TROUVAILLE, "%s a l'air de préparer un plan...", "%s connaît un raccourci, il en est sûr.", "%s te fait un clin d'œil.");
    vivAjoutCar("joueur", "Joueur", ST_VIT, ST_DEF, AI_CALIN, "%s veut jouer à chat !", "%s saute dans les flaques.", "%s court en rond autour de toi.");
    vivAjoutCar("sage", "Sage", ST_DEF, ST_ATQ, AI_RANCH, "%s écoute le vent, très sérieux.", "%s a l'air de tout savoir.", "%s hoche la tête doucement.");
    vivAjoutCar("reveur", "Rêveur", ST_PV, ST_VIT, AI_RANCH, "%s regarde les étoiles, même en plein jour.", "%s pense à quelque chose de joli.", "%s fredonne une petite chanson.");
    vivAjoutCar("vaillant", "Vaillant", ST_ATQ, ST_DEF, AI_VICTOIRE, "%s te protège, quoi qu'il arrive.", "%s est prêt pour l'aventure !", "%s ne lâche jamais rien.");
    vivAjoutCar("tetu", "Têtu", ST_PV, ST_DEF, AI_FRIANDISE, "%s refuse d'avancer... puis change d'avis.", "%s n'en fait qu'à sa tête.", "%s veut passer par là, et pas autrement.");
    /* les rubans par défaut */
    static const char *RUB[][3] = {{"ligue", "Champion de la Ligue", "champion"}, {"baron", "A battu le Baron", "baron-battu"}, {"duel", "Champion de cartes", "duel-champion"}};
    for (int k = 0; k < 3; k++) { snprintf(VIV.rub[k].id, 24, "%s", RUB[k][0]); snprintf(VIV.rub[k].nom, 48, "%s", RUB[k][1]); snprintf(VIV.rub[k].drapeau, 64, "%s", RUB[k][2]); }
    VIV.nrub = 3;
    snprintf(VIV.rub[3].id, 24, "cent"); snprintf(VIV.rub[3].nom, 48, "100 victoires"); VIV.rub[3].victoires = 100; VIV.nrub = 4;
    VIV.eveilActif = 1; VIV.eveilAmi = 255; VIV.eveilTours = 3; VIV.eveilPuis = 110; VIV.eveilBonus = 1.3f;
    VIV.meteoActif = 1;
    VIV.apActif = 1; VIV.apMax = 100; VIV.apAmi = 100;
    VIV.styDefaut = SY_NORMAL; VIV.styChampion = SY_CHAMPION;
    VIV.expActif = 1; VIV.expEquipe = 3; VIV.expDurees[0] = 2; VIV.expDurees[1] = 8; VIV.expDurees[2] = 24; VIV.expOeuf = 8; VIV.expCarte = 15;
    VIV.routeActif = 1; VIV.routeDeck = 10; VIV.routeEtapes = 15; VIV.routeBoss = 5; VIV.routePv = 20;
    VIV.cpActif = 1; VIV.cpSemaine = 2; VIV.cpPrix = 500; VIV.cpBonusMax = 4; VIV.cpRanch = 1; VIV.cpRenommer = 1; VIV.cpRendu = 50;
    VIV.scActif = 1; VIV.scJour = 6; VIV.scBoosters = 6;
    VIV.faActif = 1; VIV.faRecompense = 300; VIV.maActif = 1; VIV.chActif = 1;
    { static const unsigned PAL[12] = {0xff9a9a, 0xffc36b, 0xfff27a, 0x9cf08a, 0x7fe8d8, 0x8ccfff, 0xa59cff, 0xe39cff, 0xff9cd2, 0xc8c8c8, 0x9a7cff, 0x7cffb0};
      VIV.coActif = 1; VIV.coSauvage = 80; VIV.coHeritage = 60; VIV.coMutation = 10; VIV.ncoPal = 12; memcpy(VIV.coPal, PAL, sizeof PAL); }
}
static int vivStat(const char *s, int def) { for (int k = 0; k < ST_N; k++) if (s && !strcmp(s, ST_IDS[k])) return k; return def; }
static int vivIdx(const char *s, const char **ids, int n, int def) { for (int k = 0; k < n; k++) if (s && !strcmp(s, ids[k])) return k; return def; }
static int vivOui(cJSON *o, const char *k, int def) { cJSON *v = cJSON_GetObjectItem(o, k); return v ? (cJSON_IsTrue(v) || (cJSON_IsNumber(v) && v->valueint)) : def; }
static float vivBorne(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
/* les météos par défaut (si le fichier n'en dit rien) */
static void vivMeteoDefaut(void) {
    static const struct { const char *id, *texte, *plus, *moins; float deg; } M[] = {
        {"pluie", "Il pleut : les attaques Onde sont plus fortes, les Flamme plus faibles.", "onde", "flamme", 0},
        {"neige", "Il neige : le froid pique un peu chaque tour (sauf les Caillou et les Métal).", "", "", 0.0625f},
        {"orage", "L'orage gronde : les attaques Étincelle sont plus fortes.", "etincelle", "", 0},
        {"soleil", "Grand soleil : les attaques Flamme sont plus fortes, les Onde plus faibles.", "flamme", "onde", 0}};
    VIV.nmet = 0;
    for (int k = 0; k < 4; k++) { int i = VIV.nmet++; snprintf(VIV.met[i].id, 16, "%s", M[k].id); snprintf(VIV.met[i].texte, 140, "%s", M[k].texte);
        for (int t = 0; t < MAX_TYPES; t++) VIV.met[i].mult[t] = 1;
        int a = typeIdx(M[k].plus), b = typeIdx(M[k].moins); if (a >= 0) VIV.met[i].mult[a] = 1.3f; if (b >= 0) VIV.met[i].mult[b] = 0.7f;
        VIV.met[i].degats = M[k].deg;
        if (M[k].deg > 0) { int c = typeIdx("caillou"), m = typeIdx("metal"); if (c >= 0) VIV.met[i].immun[c] = 1; if (m >= 0) VIV.met[i].immun[m] = 1; } }
}
static void vivantCharger(void) {
    if (VIV.gen) return;
    VIV.gen = 1; vivDefauts(); vivMeteoDefaut();
    cJSON *j = lireJSON("vivant.json"); if (!j) return;
    cJSON *o, *it;
    if ((o = cJSON_GetObjectItem(j, "caracteres"))) {
        VIV.carActif = vivOui(o, "actif", 1); VIV.carBonus = vivBorne((float)jnum(o, "bonus", 10) / 100.f, 0, 0.5f);
        cJSON *l = cJSON_GetObjectItem(o, "liste");
        if (cJSON_GetArraySize(l) > 0) { VIV.ncar = 0;
            cJSON_ArrayForEach(it, l) { cJSON *r = cJSON_GetObjectItem(it, "repliques");
                const char *rp[3] = {"", "", ""}; for (int k = 0; k < 3 && k < cJSON_GetArraySize(r); k++) { cJSON *s = cJSON_GetArrayItem(r, k); if (cJSON_IsString(s)) rp[k] = s->valuestring; }
                vivAjoutCar(jstr(it, "id", "?"), jstr(it, "nom", jstr(it, "id", "?")), vivStat(jstr(it, "plus", ""), -1), vivStat(jstr(it, "moins", ""), -1),
                            vivIdx(jstr(it, "aime", ""), AI_IDS, AI_N, AI_AUCUN), rp[0], rp[1], rp[2]); } }
    }
    if (cJSON_IsArray(o = cJSON_GetObjectItem(j, "rubans"))) { VIV.nrub = 0;
        cJSON_ArrayForEach(it, o) if (VIV.nrub < MAXRUB) { int k = VIV.nrub++;
            snprintf(VIV.rub[k].id, 24, "%s", jstr(it, "id", "?")); snprintf(VIV.rub[k].nom, 48, "%s", jstr(it, "nom", VIV.rub[k].id));
            snprintf(VIV.rub[k].drapeau, 64, "%s", jstr(it, "drapeau", "")); VIV.rub[k].victoires = (int)jnum(it, "victoires", 0); } }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "evolutions")) if (VIV.nevo < MAXEVOB) { int k = VIV.nevo++;
        snprintf(VIV.evo[k].esp, 32, "%s", jstr(it, "espece", "")); snprintf(VIV.evo[k].vers, 32, "%s", jstr(it, "vers", ""));
        snprintf(VIV.evo[k].val, 40, "%s", jstr(it, "valeur", "")); VIV.evo[k].niveau = (int)jnum(it, "niveau", 0);
        VIV.evo[k].cond = vivIdx(jstr(it, "condition", ""), EC_IDS, EC_N, EC_AUCUNE); }
    if ((o = cJSON_GetObjectItem(j, "eveil"))) { VIV.eveilActif = vivOui(o, "actif", 1); VIV.eveilAmi = (int)vivBorne((float)jnum(o, "amitie", 255), 0, 255);
        VIV.eveilTours = (int)vivBorne((float)jnum(o, "tours", 3), 1, 10); VIV.eveilBonus = vivBorne((float)jnum(o, "bonus", 30) / 100.f + 1, 1, 3);
        VIV.eveilPuis = (int)vivBorne((float)jnum(o, "puissance", 110), 10, 250); }
    if ((o = cJSON_GetObjectItem(j, "meteoCombat"))) { VIV.meteoActif = vivOui(o, "actif", 1);
        cJSON *l = cJSON_GetObjectItem(o, "meteos");
        if (cJSON_GetArraySize(l) > 0) { VIV.nmet = 0;
            cJSON_ArrayForEach(it, l) if (VIV.nmet < MAXMETEOC) { int i = VIV.nmet++; memset(&VIV.met[i], 0, sizeof VIV.met[i]);
                snprintf(VIV.met[i].id, 16, "%s", jstr(it, "id", "")); snprintf(VIV.met[i].texte, 140, "%s", jstr(it, "texte", ""));
                for (int t = 0; t < MAX_TYPES; t++) VIV.met[i].mult[t] = 1;
                cJSON *m = cJSON_GetObjectItem(it, "multiplicateurs");
                if (cJSON_IsObject(m)) for (cJSON *x = m->child; x; x = x->next) { int t = typeIdx(x->string); if (t >= 0 && cJSON_IsNumber(x)) VIV.met[i].mult[t] = vivBorne((float)x->valuedouble, 0, 3); }
                VIV.met[i].degats = vivBorne((float)jnum(it, "degats", 0) / 100.f, 0, 0.5f);
                cJSON *s; cJSON_ArrayForEach(s, cJSON_GetObjectItem(it, "immunes")) if (cJSON_IsString(s)) { int t = typeIdx(s->valuestring); if (t >= 0) VIV.met[i].immun[t] = 1; } } } }
    if ((o = cJSON_GetObjectItem(j, "apprivoisement"))) { VIV.apActif = vivOui(o, "actif", 1); VIV.apMax = (int)vivBorne((float)jnum(o, "confiance", 100), 20, 500);
        VIV.apAmi = (int)vivBorne((float)jnum(o, "amitie", 100), 0, 255);
        cJSON *g = cJSON_GetObjectItem(o, "gouts");
        if (cJSON_IsObject(g)) for (cJSON *x = g->child; x && VIV.ngout < MAXGOUT; x = x->next) if (cJSON_IsString(x)) {
            snprintf(VIV.gout[VIV.ngout].esp, 32, "%s", x->string); snprintf(VIV.gout[VIV.ngout].obj, 28, "%s", x->valuestring); VIV.ngout++; }
        g = cJSON_GetObjectItem(o, "goutsTypes");
        if (cJSON_IsObject(g)) for (cJSON *x = g->child; x; x = x->next) { int t = typeIdx(x->string); if (t >= 0 && cJSON_IsString(x)) snprintf(VIV.goutType[t], 28, "%s", x->valuestring); }
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(o, "seulement")) if (cJSON_IsString(it) && VIV.nseul < 32) snprintf(VIV.seul[VIV.nseul++], 32, "%s", it->valuestring); }
    if ((o = cJSON_GetObjectItem(j, "styles"))) { VIV.styDefaut = vivIdx(jstr(o, "defaut", "normal"), SY_IDS, SY_N, SY_NORMAL);
        VIV.styChampion = vivIdx(jstr(o, "champions", "champion"), SY_IDS, SY_N, SY_CHAMPION);
        cJSON *d = cJSON_GetObjectItem(o, "dresseurs");
        if (cJSON_IsObject(d)) for (cJSON *x = d->child; x && VIV.nsty < 64; x = x->next) if (cJSON_IsString(x)) {
            snprintf(VIV.sty[VIV.nsty].nom, 28, "%s", x->string); VIV.sty[VIV.nsty].style = vivIdx(x->valuestring, SY_IDS, SY_N, SY_NORMAL); VIV.nsty++; } }
    if ((o = cJSON_GetObjectItem(j, "expeditions"))) { VIV.expActif = vivOui(o, "actif", 1); VIV.expEquipe = (int)vivBorne((float)jnum(o, "equipe", 3), 1, 6);
        cJSON *d = cJSON_GetObjectItem(o, "durees"); for (int k = 0; k < 3 && k < cJSON_GetArraySize(d); k++) VIV.expDurees[k] = (int)vivBorne((float)cJSON_GetArrayItem(d, k)->valuedouble, 0.25f, 72);
        VIV.expOeuf = (int)vivBorne((float)jnum(o, "oeuf", 8), 0, 100); VIV.expCarte = (int)vivBorne((float)jnum(o, "carte", 15), 0, 100);
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(o, "objets")) if (cJSON_IsString(it) && VIV.nexpObj < 16) snprintf(VIV.expObj[VIV.nexpObj++], 28, "%s", it->valuestring); }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "variantes")) if (VIV.nvar < 32) { int k = VIV.nvar++;
        snprintf(VIV.var[k].carte, 48, "%s", jstr(it, "carte", "")); snprintf(VIV.var[k].drapeau, 64, "%s", jstr(it, "drapeau", "")); snprintf(VIV.var[k].variante, 64, "%s", jstr(it, "variante", "")); }
    if ((o = cJSON_GetObjectItem(j, "route"))) { VIV.routeActif = vivOui(o, "actif", 1); VIV.routeDeck = (int)vivBorne((float)jnum(o, "deck", 10), 6, 20);
        VIV.routeEtapes = (int)vivBorne((float)jnum(o, "etapes", 15), 5, 40); VIV.routeBoss = (int)vivBorne((float)jnum(o, "boss", 5), 2, 20); VIV.routePv = (int)vivBorne((float)jnum(o, "pv", 20), 5, 60); }
    if ((o = cJSON_GetObjectItem(j, "cartesPerso"))) { VIV.cpActif = vivOui(o, "actif", 1); VIV.cpSemaine = (int)vivBorne((float)jnum(o, "parSemaine", 2), 0, 50);
        VIV.cpPrix = (int)vivBorne((float)jnum(o, "prix", 500), 0, 1000000); VIV.cpBonusMax = (int)vivBorne((float)jnum(o, "bonusMax", 4), 0, 10);
        VIV.cpRanch = vivOui(o, "ranch", 1); VIV.cpRenommer = vivOui(o, "renommer", 1); VIV.cpRendu = (int)vivBorne((float)jnum(o, "rendu", 50), 0, 100); }
    if ((o = cJSON_GetObjectItem(j, "scelle"))) { VIV.scActif = vivOui(o, "actif", 1); VIV.scJour = (int)vivBorne((float)jnum(o, "jour", 6), 0, 7); VIV.scBoosters = (int)vivBorne((float)jnum(o, "boosters", 6), 2, 12); }
    if ((o = cJSON_GetObjectItem(j, "fantomes"))) { VIV.faActif = vivOui(o, "actif", 1); VIV.faRecompense = (int)vivBorne((float)jnum(o, "recompense", 300), 0, 100000); }
    if ((o = cJSON_GetObjectItem(j, "marche"))) VIV.maActif = vivOui(o, "actif", 1);
    if ((o = cJSON_GetObjectItem(j, "couleurs"))) { VIV.coActif = vivOui(o, "actif", 1); VIV.coSauvage = (int)vivBorne((float)jnum(o, "sauvage", 80), 0, 100000);
        VIV.coHeritage = (int)vivBorne((float)jnum(o, "heritage", 60), 0, 100); VIV.coMutation = (int)vivBorne((float)jnum(o, "mutation", 10), 0, 100);
        cJSON *pl = cJSON_GetObjectItem(o, "palette"); int n = 0;
        cJSON_ArrayForEach(it, pl) if (cJSON_IsString(it) && n < 16) { const char *h = it->valuestring; if (*h == '#') h++; unsigned v = (unsigned)strtoul(h, NULL, 16); if (v) VIV.coPal[n++] = v; }
        if (n) VIV.ncoPal = n; }
    if ((o = cJSON_GetObjectItem(j, "chantiers"))) VIV.chActif = vivOui(o, "actif", 1);
    cJSON_Delete(j);
}
/* le caractère d'un Animone (NULL s'il n'en a pas, ou si les caractères sont éteints) */
static const Caractere *carDe(int car) { vivantCharger(); return VIV.carActif && car > 0 && car <= VIV.ncar ? &VIV.car[car - 1] : NULL; }
static int carAime(int car, int quoi) { const Caractere *c = carDe(car); return c && c->aime == quoi; }
static int carHasard(void) { vivantCharger(); return VIV.ncar ? 1 + rand() % VIV.ncar : 0; }
static int carIdx(const char *id) { vivantCharger(); for (int i = 0; i < VIV.ncar; i++) if (!strcmp(VIV.car[i].id, id)) return i + 1; return 0; }
/* ×(1 + bonus) sur la statistique « plus », ×(1 − bonus) sur « moins » */
static int carStat(int car, int st, int v) {
    const Caractere *c = carDe(car); if (!c) return v;
    if (c->plus == st) v = (int)(v * (1 + VIV.carBonus) + 0.5f); else if (c->moins == st) v = (int)(v * (1 - VIV.carBonus) + 0.5f);
    return v < 1 ? 1 : v;
}


/* ---------------------------------------------------------------- le Légendaire errant (vivant.h), reçu du NAS avec la présence
   Déclaré ici pour que les combats (combat.h) connaissent ses règles : la bulle marche moins bien, il s'enfuit au bout de quelques tours. */
static struct {
    int ok, cycle, esp, niv, ici, chance, tours, reste, retour, vuIl;
    float capture;
    char espId[32], indice[200], region[48], pris[28], vuNom[28], vuLieu[48];
} LG;
