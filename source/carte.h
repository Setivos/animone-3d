/* carte.h — une carte (contenu/cartes/<nom>.json) : terrain en blocs, eau, décors, maisons, habitants, passages */
#pragma once

#define MAX_DECOR 600
#define MAX_PNJ 64
#define MAX_PASS 24
#define MAX_RENC 12
#define CARTE_MAX 96
#define MAX_BLOCS 160
#define MAX_PARC 320           /* les parcelles de jardin (le Village des Joueurs en a 300) */
#define MAX_ENCLOS 16
#define DETAIL_LOIN 15
#define BLOC 8                 /* côté d'un bloc de terrain, en cases (mètres) */
/* ce qu'on trouve sur une carte et à qui l'on parle (voir histoire.h) */
enum { HB_PNJ, HB_DRESSEUR, HB_PANNEAU, HB_ANIMONE, HB_BARRIERE, HB_INTERRUPTEUR, HB_PLAQUE, HB_COFFRE, HB_OBJET, HB_ARBUSTE,
       HB_OBSTACLE, HB_SOURCE, HB_ROCHER, HB_MESSAGE, HB_SCENE, HB_LUMIERE,     /* ces 6 : comme les objets d'Animone 2D (monde.h « actionObjet ») */
       HB_LIVRE,                   /* le livre d'or de la maison (maison_plus.h) */
       HB_ATELIER, HB_FILON,        /* la vie au village (vie.h) : cuisinière, établi ou machine à coudre (role) ; un filon à miner */
       HB_BOITE,                    /* la boîte aux lettres d'un terrain du Village des Joueurs (village.h) */
       HB_VITRINE,                  /* une vitrine de collection (maison.h) : role = la collection */
       HB_MINIJEU, HB_CONCOURS,     /* une borne de mini-jeu (role = le jeu), le pupitre d'un concours (role) : minijeux.h */
       HB_MISSIONS,                 /* le tableau des missions du jour (succes.h) */
       HB_RAID,                     /* le portail du raid du week-end (raid.h) */
       HB_PHOTOS,                   /* le panneau des photos du Village des Joueurs (album.h) */
       HB_FERME,                    /* un objet de la ferme (ferme.h ; role : tableau, aides, panier, concours, epouvantail, mangeoire, arbre, ruche) */
       HB_COMMANDES,                /* le tableau des commandes des habitants (commandes.h) */
       HB_RECOLTE,                  /* un arbre à couper, un rocher à casser… posé dans l'éditeur de cartes (role = la sorte, recolte.h) */
       HB_CHANTIER };               /* l'échafaudage du Grand Chantier en cours (vivant.h, chantiers3d.json) */
static void boutiquesPlacer(void);    /* boutiques.h */
static void duelPnjAjouter(void);     /* cartes.h : les joueurs de cartes du Duel sur cette carte */
static void maisonStyleCarte(void);   /* maison.h : le sol et les murs choisis, à la lecture de la carte */

#define VEND_MAX 56      /* ce que vend un marchand au plus (les meubles de Capucine et ses petits objets, les objets selon les badges) */
typedef struct {
    char nom[40]; float x, z, angle; char texte[6][200]; int ntexte, soigne, panneau, dresseur; Mesh corps; PersoM pm;   /* pm : son apparence (pnj3d.json, apparence.h) ; sinon corps (l'ancien dessin) */
    int id, sorte, cache;                    /* cache : sa condition « si » est fausse, ou c'est une barrière ouverte, un gardien vaincu */
    char si[96], drapeau[96]; char *repl;    /* repl : ses répliques (le JSON d'Animone 2D), alloué */
    char equipe[220]; int argent, vue, rx, rz; char vaincu[4][200]; int nvaincu; char duo[40];   /* duo : le nom de son partenaire (combat en duo, multi.h) */   /* dresseur : son équipe, ses pièces, sa vue */
    int esp, niv, gardien; char donne[40];   /* un Animone à affronter (les gardiens) */
    char ouverte[2][200]; int nouverte;      /* une barrière : ce qu'on lit quand elle est ouverte */
    char cle[32]; char vend[VEND_MAX][32]; int nvend;   /* un coffre fermé à clé ; ce que vend un marchand */
    float x0, z0; int bloqueAvant; Lecteur lect;
    int obst, unefois, appelle, autoScene;   /* un obstacle (OBST, histoire.h) ; un message ou une scène vus une fois ; l'habitant qu'un message fait venir */
    int va; float tx, tz, marche;            /* pendant une scène : il marche vers (tx, tz) ; va = 2 : vers le joueur */
    char emote[4]; float emoteT;             /* sa petite bulle (« ! », « ? », cœur) */
    V3 lum; float rayon; int vacille;        /* une lumière : sa couleur */
    int rx0, rz0; float poussee;             /* un rocher : sa case de départ ; la poussée du joueur contre lui */
    char role[16];                           /* « ranch » (la fermière), « pension » ; un atelier : « cuisine », « etabli », « couture » */
    int terrain;                             /* au Village des Joueurs : le terrain (1 à 15) de ce panneau, de cette boîte, de cet établi */
    /* ce qu'il fait tout seul (éditeur de cartes de l'atelier, demande de steve 2026-12-14) : PA_IMMOBILE, PA_HASARD (dans un rayon
       autour de sa case : « rayon » des cartes, gardé dans zone), PA_TRAJET (suit ses points, en boucle ou aller-retour), PA_REGARDE (tourne la tête de temps en temps) */
    int action, zone, npts, ipt, sens, boucle, enRoute; float attT, angle0; signed char pts[16][2]; int tourne;   /* tourne : « angle » donné dans l'atelier */
    int salue;                               /* il a déjà dit bonjour de la main (gestes.h) */
    char revanche[220], revancheSi[40];      /* un dresseur battu : son équipe plus forte, et quand il propose une revanche (une par jour) */
    char cadeau[32]; int cadeauN;            /* « donne un objet » : une fois, après ses répliques */
} Habitant;
enum { PA_IMMOBILE, PA_HASARD, PA_TRAJET, PA_REGARDE };
static void pnjApparence(Habitant *h, const char *cheveux, const char *habit);   /* apparence.h : son apparence (atelier → Habitants) */
static void dessinerPersoM(const PersoM *m, V3 p, float angle, float marche, float tTemps);
static void persoLiberer(PersoM *m);
/* les obstacles : la sorte, le type d'Animone qui sait faire (comme Animone 2D, carte.h « OBST ») */
static const struct { const char *id, *type, *nom, *quoi, *verbe; } OBST[] = {
    {"ronces", "feuille", "Ronces", "Des ronces piquantes bouchent le passage.", "%s démêle les ronces avec ses feuilles : le chemin est libre !"},
    {"rocher-fissure", "caillou", "Rocher fissuré", "Un gros rocher fissuré bloque le passage.", "%s fonce dedans : le rocher se casse en mille morceaux !"},
    {"glace", "flamme", "Bloc de glace", "Un gros bloc de glace bloque le passage.", "%s souffle tout chaud : la glace fond !"},
    {"feu", "onde", "Feu de broussailles", "Un petit feu de broussailles barre la route.", "%s arrose les flammes : le feu s'éteint !"},
    {"feuilles", "brise", "Tas de feuilles", "Un énorme tas de feuilles cache quelque chose.", "%s souffle un grand coup : les feuilles s'envolent !"},
    {"machine", "etincelle", "Machine éteinte", "Une vieille machine toute éteinte.", "%s envoie une petite étincelle : la machine se rallume !"},
    {"grognon", "douceur", "Animone grognon", "Un Animone grognon boude au milieu du chemin.", "%s lui fait un gros câlin : il sourit et s'en va !"},
    {"voile", "lumiere", "Voile d'ombre", "Un voile d'ombre si épais qu'on ne voit rien au travers.", "%s brille de toutes ses forces : l'ombre se dissipe !"},
    {"ferraille", "metal", "Tas de ferraille", "Un tas de vieille ferraille bouche le passage.", "%s attire toute la ferraille d'un coup : le chemin est libre !"},
    {"lave", "givre", "Coulée de lave", "Une coulée de lave bouillante coupe le chemin.", "%s souffle un vent glacé : la lave refroidit et devient de la pierre !"},
    {"sceau", "ombre", "Sceau ancien", "Un sceau ancien brille d'une lumière dorée. Seule une ombre peut s'y glisser.", "%s se glisse dans le sceau : il s'ouvre sans un bruit !"},
};
#define NOBST ((int)(sizeof OBST / sizeof OBST[0]))
static int obstSorte(const char *id) { for (int i = 0; i < NOBST; i++) if (!strcmp(OBST[i].id, id)) return i; return 0; }
typedef struct { int x, y; char carte[40]; int vx, vy; char porte[4]; int terrain; char si[48]; } Passage;   /* terrain : la porte d'une maison du village ; si : fermé tant que c'est faux */
typedef struct { int id, x, y, terrain, rang; } Parcelle;                        /* une parcelle de jardin (village.h) */
typedef struct { int id, x, y, terrain, x0, y0, x1, y1; } Enclos;               /* l'enclos d'un terrain : son portillon, son pré */
typedef struct { int esp, min, max, poids, moment; char date[24]; } Rencontre;   /* moment : RM_JOUR… (comme Animone 2D) ; date : « 10-25..11-02 » */
enum { RM_TOUJOURS, RM_JOUR, RM_NUIT, RM_PLUIE, RM_NEIGE, RM_PECHE, RM_RARE, RM_DATE };
static const char *RM_NOMS[7] = {"", "jour", "nuit", "pluie", "neige", "eau", "rare"};
typedef struct {
    char id[40], nom[48];
    char musique[48];          /* sa musique (musiques/<nom>.ogg de l'atelier), sinon celle du moment (audio3d.h) */
    int L, H; char sol[CARTE_MAX][CARTE_MAX + 1]; signed char niv[CARTE_MAX][CARTE_MAX];
    unsigned char bloque[CARTE_MAX][CARTE_MAX], herbe[CARTE_MAX][CARTE_MAX];
    unsigned char cime[CARTE_MAX][CARTE_MAX];     /* le haut d'un arbre au milieu de sa case, en 5 cm au-dessus du sol (0 : pas un arbre) : les oiseaux s'y posent (sauvages.h) */
    unsigned char haut[CARTE_MAX][CARTE_MAX];     /* hauteur du décor en décimètres (la caméra s'en écarte) */
    Habitant pnj[MAX_PNJ]; int npnj;
    Passage pass[MAX_PASS]; int npass;
    Rencontre renc[MAX_RENC]; int nrenc; int taux;
    int prom[12], nprom;                 /* les Animones en liberté qui se promènent (« promeneurs », voir promeneurs.h) */
    float departX, departZ; int aDepart;
    Mesh eau;
    Bloc details[MAX_BLOCS]; int ndetails;      /* les petits détails des bâtiments (DETAILS de decors.h), dessinés à moins de DETAIL_LOIN m */
    Bloc blocs[MAX_BLOCS]; int nblocs;          /* le terrain et le décor, en blocs de BLOC m (voir decouperEnBlocs) */
    Bloc brins[MAX_BLOCS]; int nbrins; Mesh flaques;      /* la nature (nature.h) : les touffes d'herbe, les flaques de la pluie */
    unsigned char eauLa[CARTE_MAX / BLOC + 1][CARTE_MAX / BLOC + 1]; float vent, brumeK;      /* les blocs où il y a de l'eau ; « vent » et « brouillard » de la carte (1 = normal) */
    Ambiance amb, ambBase; int lucioles; char ambNom[16];   /* ambBase : celle de la carte ; amb : avec l'heure et la météo (ambianceMoment) ; ambNom : jour, foret, grotte, neige… (le combat en tire son arène) */
    struct { int x, y, terrain; char orig[24], type[24]; Mesh m; } fac[16]; int nfac;   /* le Village des Joueurs : la maison de chaque terrain (sa façade, maison.h) */
    int interieur; V3 mur, mur2; int murMotif; Mesh murs[4];      /* un intérieur : 4 murs (nord, sud, ouest, est), cachés quand la caméra est derrière */
    char meteos[100], meteoDate[48], meteo[16]; int brillants;
    int ranch;                                /* le ranch : les Animones qui y vivent s'y promènent (vie.h) */
    Parcelle parc[MAX_PARC]; int nparc; Enclos encl[MAX_ENCLOS]; int nencl;   /* le jardin et les enclos (village.h) */
    int maison;                               /* une pièce de ma maison (en visite : celle d'un voisin) */
    int region, glisse;                       /* sa région (1 : la Vallée, 2 : Brumefer, 3 : l'Archipel ; la musique des routes) ; on glisse sur sa glace (monde.h) */
    float ombres, lumieres;                   /* « eclairage » de la carte (atelier) : la force de ses ombres et de ses lumières, 1 = normale */
    int sombre;                               /* une grotte toute noire : il faut un Animone Flamme ou Étincelle qui éclaire */   /* la météo (« pluie », « beau:60, pluie:30 », « 12-01..12-31:neige ») ; 1 brillant sur N */
} Carte;
static Carte C;
/* la date du jeu (ANIMONE_DATE=2026-12-24 pour essayer) : mois et jour */
static void dateJeu(int *mois, int *jour, int *heure) {
    time_t t = time(NULL); struct tm *lt = localtime(&t); int mo = lt ? lt->tm_mon + 1 : 1, jo = lt ? lt->tm_mday : 1, he = lt ? lt->tm_hour : 12;
    const char *f = getenv("ANIMONE_DATE"); int a, m, d; if (f && sscanf(f, "%d-%d-%d", &a, &m, &d) == 3) { mo = m; jo = d; }
    if (mois) *mois = mo; if (jour) *jour = jo; if (heure) *heure = he;
}
/* le dimanche de Pâques : son jour dans l'année (1 = 1er janvier) ; et celui d'aujourd'hui, avec l'année */
static int jourAnnee(int a, int m, int j) { static const int C0[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334}; return C0[m < 1 ? 0 : m > 12 ? 11 : m - 1] + j + (m > 2 && ((a % 4 == 0 && a % 100) || a % 400 == 0)); }
static int paquesJour(int a) {
    int c = a / 100, n = a % 19, h = (19 * n + c - c / 4 - (c - (c + 8) / 25 + 1) / 3 + 15) % 30, l = (32 + 2 * (c % 4) + 2 * (a % 100 / 4) - h - a % 100 % 4) % 7, m = (n + 11 * h + 22 * l) / 451, k = h + l - 7 * m + 114;
    return jourAnnee(a, k / 31, k % 31 + 1);
}
static int anneeJeu(void) { const char *f = getenv("ANIMONE_DATE"); int a = f ? atoi(f) : 0; if (a > 1999) return a; time_t t = time(NULL); struct tm *lt = localtime(&t); return lt ? lt->tm_year + 1900 : 2026; }
/* « 12-01..01-15 » : aujourd'hui est-il dans cette période (elle peut passer le nouvel an) ? */
static int dateDans(const char *p) {
    int m1, d1, m2, d2, mo, jo; if (sscanf(p, "%d-%d..%d-%d", &m1, &d1, &m2, &d2) != 4) return 0;
    dateJeu(&mo, &jo, NULL); int x = mo * 100 + jo, a = m1 * 100 + d1, b = m2 * 100 + d2;
    return a <= b ? x >= a && x <= b : x >= a || x <= b;
}
/* le temps du jeu, donné par le NAS (admin → Temps et météo, demande de steve 2026-12-20 ; temps_vue de serveur3d.py) : l'heure du NAS,
   ou plus vite (une journée en 20 min…), ou arrêtée. Le même pour toutes les consoles, donc la même météo (meteoMaj).
   s = le temps du jeu en secondes à la réception, v = sa vitesse, m = une météo partout pendant mr secondes.
   Reçu au lancement (tempsDemander, /api/temps), puis avec chaque présence en ligne (en_ligne.h) ; gardé dans <données>/temps.json
   pour jouer sans le NAS. Sans rien reçu : l'horloge de la console. */
static struct { int ok; double base, v; Uint32 ticks; char meteo[16]; double meteoFin; } TJ;
static double tempsJeuSec(void) {
    if (TJ.ok) return TJ.base + (double)(Uint32)(SDL_GetTicks() - TJ.ticks) / 1000.0 * TJ.v;
    time_t t = time(NULL); struct tm *lt = localtime(&t); if (!lt) return (double)t;
    return (double)(lt->tm_year * 366 + lt->tm_yday) * 86400 + lt->tm_hour * 3600 + lt->tm_min * 60 + lt->tm_sec;
}
/* {"s":…, "v":…, "m":…, "mr":…} du NAS (garder = 1 : l'écrire dans <données>/temps.json) */
static void tempsLire(const char *txt, int garder) {
    cJSON *j = cJSON_Parse(txt); if (!j) return;
    cJSON *s = cJSON_GetObjectItem(j, "s");
    if (cJSON_IsNumber(s)) {
        TJ.base = s->valuedouble; TJ.v = jnum(j, "v", 1); if (TJ.v < 0) TJ.v = 0; TJ.ticks = SDL_GetTicks(); TJ.ok = 1;
        snprintf(TJ.meteo, sizeof TJ.meteo, "%s", jstr(j, "m", "")); TJ.meteoFin = (double)time(NULL) + jnum(j, "mr", 0);
        if (garder) { char b[200]; snprintf(b, sizeof b, "{\"s\":%.2f,\"v\":%g,\"m\":\"%s\",\"fin\":%.0f,\"recu\":%.0f}", TJ.base, TJ.v, TJ.meteo, TJ.meteoFin, (double)time(NULL));
                      ecrireDonnee("temps.json", b); }
    }
    cJSON_Delete(j);
}
/* sans le NAS : le temps gardé la dernière fois, qui a continué de passer à sa vitesse */
static void tempsCharger(void) {
    char *d = lireDonnee("temps.json"); if (!d) return;
    cJSON *j = cJSON_Parse(d); free(d); if (!j) return;
    double recu = jnum(j, "recu", 0), ecart = (double)time(NULL) - recu;
    if (recu > 0 && ecart >= 0 && cJSON_IsNumber(cJSON_GetObjectItem(j, "s"))) {
        TJ.v = jnum(j, "v", 1); TJ.base = jnum(j, "s", 0) + ecart * TJ.v; TJ.ticks = SDL_GetTicks(); TJ.ok = 1;
        snprintf(TJ.meteo, sizeof TJ.meteo, "%s", jstr(j, "m", "")); TJ.meteoFin = jnum(j, "fin", 0);
    }
    cJSON_Delete(j);
}
/* au lancement, après la synchro du contenu : l'heure du jeu du NAS (sinon celle gardée) */
static void tempsDemander(void) {
    if (AUTOTEST) return;
    tempsCharger();
    if (!NAS.adresse[0] || NAS.etat == NAS_HORS_LIGNE || NAS.etat == NAS_AUCUN) return;
    char url[700]; snprintf(url, sizeof url, "%s/api/temps", NAS.adresse);
    size_t n = 0; unsigned char *d = httpGet(url, &n, 3); if (!d) return;
    tempsLire((const char *)d, 1); free(d);
}
/* l'heure du jeu (0 à 24) : heureForcee ou ANIMONE_HEURE=23 pour essayer, sinon le temps du jeu */
static float heureForcee = -1;
static float heureJeu(void) {
    if (heureForcee >= 0) return heureForcee;
    const char *f = getenv("ANIMONE_HEURE"); if (f && *f) return (float)atof(f);
    double s = fmod(tempsJeuSec(), 86400.0); if (s < 0) s += 86400;
    return (float)(s / 3600.0);
}
static int estNuit(void) { float h = heureJeu(); return h < 6.f || h >= 21.f; }
/* 0 en plein jour, 1 en pleine nuit (avec l'aube et le crépuscule entre les deux) */
static float nuitFacteur(void) {
    float h = heureJeu();
    if (h >= 21.5f || h < 5.5f) return 1;
    if (h < 7.5f) return (7.5f - h) / 2.f;
    if (h >= 19.f) return (h - 19.f) / 2.5f;
    return 0;
}
/* dans une grotte, un Animone Flamme ou Étincelle de l'équipe éclaire pour de vrai (demande de steve, 2026-12-17) : une grande lumière
   chaude (Flamme, qui danse un peu) ou jaune pâle (Étincelle) autour de ou ; à appeler juste avant scene3D */
#define LAMPE_RAYON 17.f
static void lampePoser(V3 ou) {
    LAMPE_R = 0; int e = !strcmp(C.ambNom, "grotte") || !strcmp(C.ambNom, "abysses") || C.sombre ? eclaireur() : 0; if (!e) return;
    int feu = aLeType(&P.equipe[e - 1], "flamme"); float v = feu ? 1 + .035f * sinf(TEMPS * 7.3f) + .025f * sinf(TEMPS * 11.9f) : 1;
    LAMPE = ou; LAMPE_R = LAMPE_RAYON * v; LAMPE_NOIR = C.sombre ? 1 : 0;
    LAMPE_C = vmul(feu ? v3(1.15f, .86f, .56f) : v3(1.08f, 1.02f, .74f), (C.sombre ? .85f : .45f) * v);
}
static V3 soleilDirection(V3 base); static void ambianceEclairage(Ambiance *a);   /* eclairage.h */
/* la lumière du moment : la nuit (bleue, sombre ; les lampes et les fenêtres restent allumées) et la météo, dehors seulement */
static Ambiance ambianceMoment(Ambiance a) {
    if (C.sombre) {          /* une grotte sombre : on ne voit qu'autour de soi (bien plus loin avec un Animone qui éclaire) */
        int e = eclaireur(); a.brumeProche = e ? 3.5f : 1.2f; a.brumeLoin = e ? 9 : 4.2f; a.brume = couleurHex("#05040a");
        a.ciel = a.cielHaut = a.brume; a.nuit = 1; a.soleilC = vmul(a.soleilC, e ? .8f : .55f);
        return a;
    }
    if (C.interieur || !strcmp(C.ambNom, "grotte") || !strcmp(C.ambNom, "abysses")) { if (C.interieur) ambianceEclairage(&a); return a; }
    a.soleil = soleilDirection(a.soleil);          /* le soleil (la lune) tourne avec l'heure */
    const char *m = C.meteo;
    if (!strcmp(m, "pluie") || !strcmp(m, "orage")) {
        V3 g = couleurHex(m[0] == 'o' ? "#5a6270" : "#8a96a4");
        a.ciel = vlerp(a.ciel, g, .7f); a.cielHaut = vlerp(a.cielHaut, vmul(g, .75f), .7f); a.brume = vlerp(a.brume, g, .7f);
        a.soleilC = vmul(a.soleilC, .72f); a.brumeProche *= .7f; a.brumeLoin *= .75f;
    } else if (!strcmp(m, "neige")) {
        V3 b = couleurHex("#e8eef4");
        a.ciel = vlerp(a.ciel, b, .6f); a.cielHaut = vlerp(a.cielHaut, couleurHex("#b8c6d4"), .6f); a.brume = vlerp(a.brume, b, .7f);
        a.brumeProche *= .8f; a.brumeLoin *= .85f;
    } else if (!strcmp(m, "brume")) {
        V3 b = couleurHex("#dfe6ea"); a.brume = vlerp(a.brume, b, .8f); a.ciel = vlerp(a.ciel, b, .6f);
        a.brumeProche *= .35f; a.brumeLoin *= .5f;
    }
    float n = nuitFacteur(); if (n <= 0) return a;
    float aube = 1 - fabsf(n - .5f) * 2;     /* au lever et au coucher : un ciel orangé */
    a.cielHaut = vlerp(vlerp(a.cielHaut, couleurHex("#e07a4a"), aube * .5f), couleurHex("#0c1530"), n);
    a.ciel = vlerp(vlerp(a.ciel, couleurHex("#f2a86a"), aube * .6f), couleurHex("#1c2a4e"), n);
    a.brume = vlerp(vlerp(a.brume, couleurHex("#d89a78"), aube * .4f), couleurHex("#141d38"), n);
    a.soleilC = vlerp(vlerp(a.soleilC, couleurHex("#ffb070"), aube * .5f), couleurHex("#5a6aa8"), n * .85f);
    a.sol = vlerp(a.sol, couleurHex("#141a2a"), n * .8f);
    if (n > a.nuit) a.nuit = n;
    ambianceEclairage(&a);
    return a;
}
/* la météo du moment, comme Animone 2D : une de saison, sinon tirée parmi « beau:60, pluie:30 » (la même toutes les 3 heures du jeu :
   le tirage ne dépend que de la carte et du temps du jeu donné par le NAS, donc tous les joueurs en ligne ont la même) ;
   l'admin peut mettre une météo partout (TJ.meteo), le Maître du jeu une météo sur une carte (vivantMaj) */
static char meteoForcee[16];     /* pour les tests : « beau », « pluie »… à la place du tirage */
static void meteoMaj(void) {
    C.meteo[0] = 0;
    if (meteoForcee[0]) { snprintf(C.meteo, sizeof C.meteo, "%s", strcmp(meteoForcee, "beau") ? meteoForcee : ""); return; }
    if (TJ.meteo[0] && TJ.meteoFin > (double)time(NULL)) { snprintf(C.meteo, sizeof C.meteo, "%s", strcmp(TJ.meteo, "beau") ? TJ.meteo : ""); return; }
    if (C.meteoDate[0]) {
        char p[48]; snprintf(p, sizeof p, "%s", C.meteoDate); char *c = strrchr(p, ':');
        if (c) { *c = 0; if (dateDans(p)) { snprintf(C.meteo, sizeof C.meteo, "%s", c + 1); return; } }
    }
    if (!strchr(C.meteos, ':')) { snprintf(C.meteo, sizeof C.meteo, "%s", strcmp(C.meteos, "beau") ? C.meteos : ""); return; }
    long long cycle = (long long)floor(tempsJeuSec() / 10800.0);        /* 3 heures du jeu */
    unsigned h = 2166136261u; char cle[120]; snprintf(cle, sizeof cle, "%s|%lld", C.id, cycle);
    for (const char *q = cle; *q; q++) { h ^= (unsigned char)*q; h *= 16777619u; }
    char l[100]; snprintf(l, sizeof l, "%s", C.meteos);
    int tot = 0; for (char *t = strtok(l, ","); t; t = strtok(NULL, ",")) { char *c = strchr(t, ':'); tot += c ? atoi(c + 1) : 1; }
    if (tot <= 0) return;
    int r = (int)(h % (unsigned)tot); snprintf(l, sizeof l, "%s", C.meteos);
    for (char *t = strtok(l, ","); t; t = strtok(NULL, ",")) {
        char *c = strchr(t, ':'); int w = c ? atoi(c + 1) : 1; if (c) *c = 0;
        while (*t == ' ') t++;
        if (r < w) { snprintf(C.meteo, sizeof C.meteo, "%s", strcmp(t, "beau") ? t : ""); return; }
        r -= w;
    }
}
static Mesh JAMBE;

static int solEau(char c);
/* la hauteur d'une case : 0 = un creux (eau), 1 = le sol, puis un cran de 30 cm par chiffre (2 = 30 cm … 9 = 2,40 m).
   Un cran se monte en marchant (PAS_MAX de physique.h) ; deux crans d'un coup font une falaise. */
#define NIV_CRAN 0.3f
/* les empreintes des décors de chaque case (COLF de rendu.h) : C.bloque = 3 → le joueur ne bute que contre elles (physique.h) */
static unsigned short COLDEB[CARTE_MAX][CARTE_MAX]; static unsigned char COLNB[CARTE_MAX][CARTE_MAX];
static float hauteurNiv(int n) { return n <= 0 ? -0.35f : (n > 9 ? 8 : n - 1) * NIV_CRAN; }
static float hauteurSol(float x, float z) {
    int tx = (int)floorf(x), tz = (int)floorf(z);
    if (tx < 0 || tz < 0 || tx >= C.L || tz >= C.H) return 0;
    return solEau(C.sol[tz][tx]) ? -0.12f : hauteurNiv(C.niv[tz][tx]);
}
static unsigned hache(int x, int y, int k) { unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ (unsigned)k * 83492791u; h ^= h >> 13; h *= 0x5bd1e995; return h ^ (h >> 15); }
static float hachef(int x, int y, int k) { return (hache(x, y, k) & 0xffff) / 65535.f; }
static V3 varier(V3 c, int x, int y, float k) { float f = 1 + (hachef(x, y, 7) - 0.5f) * k; return v3(c.x * f, c.y * f, c.z * f); }

#include "anime3d.h"       /* les pièces qui bougent : portes, coffres, horloges, feux, fumée */
#include "decors.h"
#include "eclairage.h"   /* les vraies ombres, les lumières de la nuit */
#include "saisons3d.h"     /* le décor selon la saison : neige, feuilles mortes, fleurs, guirlandes */
static V3 couleurSol(char c) { return saisonSol(c, couleurSolNom(c)); }
#include "nature.h"
/* ---- les jointures entre les sols (demande de steve, 2026-12-21 : « créer des jointures entre l'herbe et les chemins ») ----
   Un sol qui pousse (herbe, mousse, neige) déborde sur son voisin plus « nu » (chemin, sable, terre, pavés) : un bord irrégulier
   de sa couleur, un fondu entre les deux couleurs en dessous, et quelques brins d'herbe ; aussi dans les coins (voisin en diagonale).
   Seulement entre deux cases de même hauteur, hors de l'eau et des intérieurs. Même dessin dans carte3d.js (atelier). */
static int solPrio(char c) {
    if (strchr(".,fhoMOkn", c)) return 3;              /* herbes, mousses, neige */
    if (strchr("=:tdzrTeGaS#P", c)) return 1;          /* chemins, sables, terres, dalles, pavés */
    return 0;                                           /* l'eau, la lave, le métal, les ponts… : pas de jointure */
}
static int solVoisinPousse(int x, int y, int nx, int ny) {
    if (nx < 0 || ny < 0 || nx >= C.L || ny >= C.H || C.niv[ny][nx] != C.niv[y][x]) return 0;
    int a = solPrio(C.sol[y][x]), b = solPrio(C.sol[ny][nx]);
    return a >= 1 && b == 3 && b > a;
}
/* un triangle ou un quadrilatère à plat, tourné vers le haut quel que soit l'ordre de ses sommets */
static void triHaut(Constr *c, V3 a, V3 b, V3 d, V3 col) { if (vcross(vsub(b, a), vsub(d, a)).y < 0) { V3 t = b; b = d; d = t; } cTri(c, a, b, d, col, 0); }
static void quadHaut(Constr *c, V3 a, V3 b, V3 d, V3 e, V3 col) { triHaut(c, a, b, d, col); triHaut(c, a, d, e, col); }
static void solJointures(Constr *c, int x, int y) {
    if (!solPrio(C.sol[y][x]) || solPrio(C.sol[y][x]) == 3) return;
    float h = hauteurNiv(C.niv[y][x]);
    V3 ici = varier(couleurSol(C.sol[y][x]), x, y, .08f);
    if (((x + y) & 1)) ici = vmul(ici, .97f);
    /* les 4 côtés : (dx, dy) vers le voisin ; le bord va de o à o + t, et rentre dans la case selon -d */
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; k++) {
        int nx = x + DX[k], ny = y + DY[k];
        if (!solVoisinPousse(x, y, nx, ny)) continue;
        V3 herbe = varier(couleurSol(C.sol[ny][nx]), nx, ny, .08f); if (((nx + ny) & 1)) herbe = vmul(herbe, .97f);
        V3 fondu = vadd(vmul(herbe, .45f), vmul(ici, .55f));
        float ox = DX[k] > 0 ? x + 1 : x, oz = DY[k] > 0 ? y + 1 : y;          /* un coin du côté */
        float tx = DY[k] ? 1 : 0, tz = DX[k] ? 1 : 0;                          /* le long du côté */
        float ix = -DX[k], iz = -DY[k];                                        /* vers l'intérieur de la case */
        enum { N = 6 };
        V3 bord[N + 1], dent[N + 1], fond[N + 1];
        for (int i = 0; i <= N; i++) {
            float u = (float)i / N;
            /* les points du bord sont tirés d'après la place sur la carte : deux cases voisines se rejoignent */
            int gx = (int)floorf((ox + tx * u) * N + .5f), gz = (int)floorf((oz + tz * u) * N + .5f);
            float r1 = hachef(gx + k * 977, gz, 81), r2 = hachef(gx, gz + k * 613, 82);
            float p1 = ((i == 0 || i == N) ? .05f : .07f + r1 * .16f) + .04f, p2 = p1 + .1f + r2 * .12f;
            bord[i] = v3(ox + tx * u - ix * .04f, h + .012f, oz + tz * u - iz * .04f);    /* (un peu sur le voisin : pas de fente vue de biais) */
            dent[i] = v3(bord[i].x + ix * p1, h + .012f, bord[i].z + iz * p1);
            fond[i] = v3(bord[i].x + ix * p2, h + .006f, bord[i].z + iz * p2);
        }
        for (int i = 0; i < N; i++) {
            V3 g = v3(dent[i].x, h + .006f, dent[i].z), j = v3(dent[i + 1].x, h + .006f, dent[i + 1].z);
            quadHaut(c, bord[i], bord[i + 1], dent[i + 1], dent[i], herbe);
            quadHaut(c, g, j, fond[i + 1], fond[i], fondu);
        }
        for (int i = 1; i < N; i++) if (hachef(x * 7 + i, y * 5 + k, 83) < .3f) {   /* quelques brins d'herbe sur le bord */
            V3 q = v3((bord[i].x + dent[i].x) / 2, h, (bord[i].z + dent[i].z) / 2); V3 hc = vmul(herbe, .82f);
            for (int b = 0; b < 2; b++)
                cTronc(c, transfo(vadd(q, v3((b - .5f) * .05f, .05f, 0)), v3((hachef(x, y, 84 + i + b) - .5f) * 40, 0, (b - .5f) * 30), v3(1, .1f, 1)), .025f, 0, hc, 0, 3);
        }
    }
    /* les coins : un voisin en diagonale qui pousse, sans voisin des deux côtés */
    for (int k = 0; k < 4; k++) {
        int sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1;
        if (!solVoisinPousse(x, y, x + sx, y + sy) || solVoisinPousse(x, y, x + sx, y) || solVoisinPousse(x, y, x, y + sy)) continue;
        V3 herbe = varier(couleurSol(C.sol[y + sy][x + sx]), x + sx, y + sy, .08f); if (((x + sx + y + sy) & 1)) herbe = vmul(herbe, .97f);
        float cx = sx > 0 ? x + 1 : x, cz = sy > 0 ? y + 1 : y, r = .14f + hachef(x, y, 85 + k) * .08f;
        V3 o = v3(cx, h + .012f, cz), a = v3(cx - sx * r, h + .012f, cz), b = v3(cx, h + .012f, cz - sy * r), m = v3(cx - sx * r * .55f, h + .012f, cz - sy * r * .55f);
        triHaut(c, o, a, m, herbe); triHaut(c, o, m, b, herbe);
    }
}

/* ---- les personnages : corps + jambes (les jambes bougent en marchant) ---- */
static Mesh construirePerso(V3 cheveux, V3 habit) {
    Constr c = {0}; V3 peau = couleurHex("#f2c9a0");
    cTronc(&c, transfo(v3(0, .5f, 0), v3(0, 0, 0), v3(1, .42f, 1)), .21f, .15f, habit, 0, 10);
    cSphere(&c, transfo(v3(.22f, .55f, 0), v3(0, 0, 0), v3(.07f, .14f, .07f)), habit, 0, 8, 5);
    cSphere(&c, transfo(v3(-.22f, .55f, 0), v3(0, 0, 0), v3(.07f, .14f, .07f)), habit, 0, 8, 5);
    cSphere(&c, transfo(v3(.23f, .41f, 0), v3(0, 0, 0), v3(.06f, .06f, .06f)), peau, 0, 6, 4);
    cSphere(&c, transfo(v3(-.23f, .41f, 0), v3(0, 0, 0), v3(.06f, .06f, .06f)), peau, 0, 6, 4);
    cSphere(&c, transfo(v3(0, .98f, 0), v3(0, 0, 0), v3(.3f, .29f, .29f)), peau, 0, 14, 10);
    cSphere(&c, transfo(v3(0, 1.06f, -.04f), v3(0, 0, 0), v3(.32f, .27f, .3f)), cheveux, 0, 12, 8);
    cSphere(&c, transfo(v3(0, 1.13f, .12f), v3(-15, 0, 0), v3(.27f, .11f, .17f)), cheveux, 0, 10, 6);
    for (int s = -1; s <= 1; s += 2) {
        cSphere(&c, transfo(v3(s * .1f, .96f, .265f), v3(0, 0, 0), v3(.042f, .055f, .03f)), couleurHex("#2a1d16"), 0, 8, 5);
        cSphere(&c, transfo(v3(s * .17f, .89f, .24f), v3(0, 0, 0), v3(.045f, .03f, .02f)), couleurHex("#f2a0a0"), 0, 6, 4);
    }
    return envoyer(&c);
}
static void dessinerPerso(const Mesh *corps, V3 p, float angle, float marche, float tTemps) {
    float bob = fabsf(sinf(marche)) * 0.05f * (marche != 0);
    M4 base = m4mul(m4trans(v3(p.x, p.y + bob + sinf(tTemps * 2) * 0.008f, p.z)), m4rotY(angle));
    dessinerM(corps, base);
    for (int s = -1; s <= 1; s += 2) {
        float a = marche != 0 ? sinf(marche) * 0.7f * s : 0;
        dessinerM(&JAMBE, m4mul(base, m4mul(m4trans(v3(s * .09f, .32f, 0)), m4rotX(a))));
    }
    dessinerOmbre(v3(p.x, p.y, p.z), 0.33f);
}

/* ---- les décors ---- */
static void decorArbre(Constr *c, V3 p, int x, int y, int fleuri) {
    float k = 0.9f + hachef(x, y, 1) * 0.3f, r = hachef(x, y, 2) * 360;
    M4 b = m4mul(m4trans(p), m4mul(m4rotY(r * PI / 180), m4echelle(v3(k, k, k))));
    cTronc(c, m4mul(b, transfo(v3(0, .45f, 0), v3(0, 0, 0), v3(1, .9f, 1))), .13f, .09f, couleurHex("#7a4a26"), 0, 7);
    V3 f1 = fleuri ? couleurHex("#f3a6c3") : couleurHex("#5aa83c"), f2 = fleuri ? couleurHex("#e98fb4") : couleurHex("#4c9634"), f3 = fleuri ? couleurHex("#ffc4d8") : couleurHex("#6cbb45");
    cSphere(c, m4mul(b, transfo(v3(0, 1.15f, 0), v3(0, 0, 0), v3(.5f, .45f, .5f))), f1, 0, 7, 5);
    cSphere(c, m4mul(b, transfo(v3(.28f, .95f, .1f), v3(0, 0, 0), v3(.34f, .3f, .34f))), f2, 0, 7, 5);
    cSphere(c, m4mul(b, transfo(v3(-.26f, 1.0f, -.12f), v3(0, 0, 0), v3(.36f, .32f, .36f))), f3, 0, 7, 5);
    cSphere(c, m4mul(b, transfo(v3(.04f, 1.45f, -.06f), v3(0, 0, 0), v3(.3f, .28f, .3f))), f3, 0, 7, 5);
}
static void decorSapin(Constr *c, V3 p, int x, int y) {
    float k = 0.85f + hachef(x, y, 1) * 0.35f;
    M4 b = m4mul(m4trans(p), m4echelle(v3(k, k, k)));
    cTronc(c, m4mul(b, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(1, .4f, 1))), .1f, .08f, couleurHex("#6b4022"), 0, 6);
    V3 v = varier(couleurHex("#2f7a46"), x, y, .2f);
    for (int i = 0; i < 3; i++) cTronc(c, m4mul(b, transfo(v3(0, .65f + i * .38f, 0), v3(0, i * 20.f, 0), v3(1, .6f, 1))), .48f - i * .12f, 0, i ? v : vmul(v, .85f), 0, 7);
}
static void decorHerbes(Constr *c, V3 p, int x, int y, int foret) {
    V3 v1 = couleurHex(foret ? "#2f6e2c" : "#3f8f2f"), v2 = couleurHex(foret ? "#3d8a36" : "#58ad3c");
    for (int i = 0; i < 9; i++) {
        float ox = hachef(x, y, 10 + i) - .5f, oz = hachef(x, y, 30 + i) - .5f, h = .45f + hachef(x, y, 50 + i) * .3f;
        cTronc(c, transfo(vadd(p, v3(ox * .85f, h / 2, oz * .85f)), v3((hachef(x, y, 70 + i) - .5f) * 30, 0, (hachef(x, y, 90 + i) - .5f) * 30), v3(1, h, 1)), .09f, 0, i & 1 ? v1 : v2, 0, 4);
    }
}
static void decorFleurs(Constr *c, V3 p, int x, int y, V3 col) {
    for (int i = 0; i < 6; i++) {
        float ox = (hachef(x, y, 10 + i) - .5f) * .8f, oz = (hachef(x, y, 30 + i) - .5f) * .8f;
        cTronc(c, transfo(vadd(p, v3(ox, .08f, oz)), v3(0, 0, 0), v3(1, .16f, 1)), .015f, .015f, couleurHex("#3f8f2f"), 0, 4);
        cSphere(c, transfo(vadd(p, v3(ox, .18f, oz)), v3(0, 0, 0), v3(.06f, .04f, .06f)), col, 0, 6, 3);
        cSphere(c, transfo(vadd(p, v3(ox, .2f, oz)), v3(0, 0, 0), v3(.025f, .02f, .025f)), couleurHex("#ffe27a"), 0, 5, 3);
    }
}
static int estDecor(int x, int y, const char *type, char (*types)[CARTE_MAX][24]) {
    return x >= 0 && y >= 0 && x < C.L && y < C.H && !strcmp(types[y][x], type);
}
static void decorAncien(Constr *c, const char *t, V3 p, int x, int y, char (*types)[CARTE_MAX][24]);
static void decorPiece(Constr *c, const char *t, int x, int y, char (*types)[CARTE_MAX][24]) {
    V3 p = v3(x + .5f, hauteurSol(x + .5f, y + .5f), y + .5f);
    if (C.interieur && mobilier(c, t, p, x, y, C.L, C.H)) return;
    DECOR_LIENS = !types ? -1 : estDecor(x + 1, y, t, types) | estDecor(x, y - 1, t, types) << 1 | estDecor(x - 1, y, t, types) << 2 | estDecor(x, y + 1, t, types) << 3
        | estDecor(x + 1, y - 1, t, types) << 4 | estDecor(x - 1, y - 1, t, types) << 5 | estDecor(x - 1, y + 1, t, types) << 6 | estDecor(x + 1, y + 1, t, types) << 7;
    int dj = decorJSONDessiner(c, t, p, x, y, !types || estDecor(x - 1, y, t, types) || estDecor(x + 1, y, t, types));   /* contenu/decors3d.json (decors.h) */
    DECOR_LIENS = -1;
    if (dj) return;
    int n0 = c->n;          /* un décor dessiné en C : tourné après coup s'il a un « angle » (atelier) */
    if (!strcmp(t, "arbre")) decorArbre(c, p, x, y, 0);
    else if (!strcmp(t, "arbre-fleuri")) decorArbre(c, p, x, y, 1);
    else if (!strcmp(t, "sapin")) decorSapin(c, p, x, y);
    else if (!strcmp(t, "herbes")) decorHerbes(c, p, x, y, C.sol[y][x] == 'f');
    else if (!strcmp(t, "lampadaire") || !strcmp(t, "panneau") || !strcmp(t, "barriere") || !strcmp(t, "buisson") || !strcmp(t, "rocher")
             || !strncmp(t, "fleurs-", 7) || !strcmp(t, "champignons") || !strcmp(t, "souche") || !strcmp(t, "nenuphar")) decorAncien(c, t, p, x, y, types);
    else if (!decorNom(c, t, p, x, y, C.bloque[y][x])) decorRepli(c, p, x, y, C.bloque[y][x]);
    if (DECOR_ANGLE > DECOR_SANS_ANGLE) cTourner(c, n0, p, DECOR_ANGLE);
}
static void decorAncien(Constr *c, const char *t, V3 p, int x, int y, char (*types)[CARTE_MAX][24]) {
    if (0) {}
    else if (!strcmp(t, "buisson")) {
        cSphere(c, transfo(vadd(p, v3(0, .25f, 0)), v3(0, 0, 0), v3(.38f, .3f, .38f)), couleurHex("#4f9a34"), 0, 7, 5);
        cSphere(c, transfo(vadd(p, v3(.18f, .35f, .1f)), v3(0, 0, 0), v3(.22f, .2f, .22f)), couleurHex("#62b040"), 0, 6, 4);
    } else if (!strcmp(t, "rocher")) {
        cSphere(c, transfo(vadd(p, v3(0, .18f, 0)), v3(0, hachef(x, y, 3) * 90, 10), v3(.4f, .3f, .34f)), varier(couleurHex("#9a958c"), x, y, .15f), 0, 6, 4);
    } else if (!strcmp(t, "fleurs-roses")) decorFleurs(c, p, x, y, couleurHex("#f08cb4"));
    else if (!strcmp(t, "fleurs-bleues")) decorFleurs(c, p, x, y, couleurHex("#6fa8f0"));
    else if (!strcmp(t, "fleurs-jaunes")) decorFleurs(c, p, x, y, couleurHex("#f7d04a"));
    else if (!strcmp(t, "barriere")) {
        int lelongX = !types || estDecor(x - 1, y, "barriere", types) || estDecor(x + 1, y, "barriere", types);
        V3 bois = couleurHex("#c9925a");
        cBoite(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, 0, 0), v3(.07f, .3f, .07f)), bois, 0);
        for (int r = 0; r < 2; r++)
            cBoite(c, transfo(vadd(p, v3(0, .22f + r * .22f, 0)), v3(0, 0, 0), lelongX ? v3(.5f, .04f, .03f) : v3(.03f, .04f, .5f)), vmul(bois, .9f), 0);
    } else if (!strcmp(t, "panneau")) {
        cBoite(c, transfo(vadd(p, v3(0, .3f, 0)), v3(0, 0, 0), v3(.05f, .3f, .05f)), couleurHex("#7a4a26"), 0);
        cBoite(c, transfo(vadd(p, v3(0, .62f, .03f)), v3(0, 0, 0), v3(.32f, .18f, .04f)), couleurHex("#c9925a"), 0);
    } else if (!strcmp(t, "lampadaire")) {
        cTronc(c, transfo(vadd(p, v3(0, .7f, 0)), v3(0, 0, 0), v3(1, 1.4f, 1)), .05f, .04f, couleurHex("#3a3f4a"), 0, 6);
        cSphere(c, transfo(vadd(p, v3(0, 1.48f, 0)), v3(0, 0, 0), v3(.13f, .15f, .13f)), couleurHex("#ffd27a"), 1, 8, 6);
        cTronc(c, transfo(vadd(p, v3(0, 1.66f, 0)), v3(0, 0, 0), v3(1, .14f, 1)), .16f, 0, couleurHex("#3a3f4a"), 0, 6);
    } else if (!strcmp(t, "champignons")) {
        for (int i = 0; i < 3; i++) {
            V3 q = vadd(p, v3((hachef(x, y, i) - .5f) * .6f, 0, (hachef(x, y, i + 5) - .5f) * .6f)); float s = .6f + hachef(x, y, i + 9) * .5f;
            cTronc(c, transfo(vadd(q, v3(0, .1f * s, 0)), v3(0, 0, 0), v3(s, .2f * s, s)), .05f, .06f, couleurHex("#f3ead8"), 0, 6);
            cSphere(c, transfo(vadd(q, v3(0, .2f * s, 0)), v3(0, 0, 0), v3(.15f * s, .09f * s, .15f * s)), couleurHex(C.lucioles ? "#7fd0ff" : "#d9473a"), C.lucioles ? 1 : 0, 8, 4);
        }
    } else if (!strcmp(t, "souche")) {
        cTronc(c, transfo(vadd(p, v3(0, .12f, 0)), v3(0, 0, 0), v3(1, .24f, 1)), .26f, .23f, couleurHex("#7a4a26"), 0, 8);
        cTronc(c, transfo(vadd(p, v3(0, .245f, 0)), v3(0, 0, 0), v3(1, .01f, 1)), .22f, .22f, couleurHex("#d9b27a"), 0, 8);
    } else if (!strcmp(t, "nenuphar")) {
        cTronc(c, transfo(v3(p.x + .1f, -.1f, p.z), v3(0, 0, 0), v3(1, .02f, 1)), .22f, .22f, couleurHex("#4f9a34"), 0, 8);
        cSphere(c, transfo(v3(p.x + .1f, -.06f, p.z), v3(0, 0, 0), v3(.07f, .05f, .07f)), couleurHex("#f5a3c7"), 0, 6, 3);
    }
}
static void maison(Constr *c, const char *type, int cx, int cy) {
    V3 o = v3(cx + .5f, hauteurSol(cx + .5f, cy + .5f), cy + .5f);
    if (decorJSONDessiner(c, type, o, cx, cy, 1)) return;       /* contenu/decors3d.json (decors.h) */
    int labo = !strcmp(type, "laboratoire");
    V3 mur = couleurHex(labo ? "#eef3f7" : !strcmp(type, "nid-douillet") ? "#f1dfba" : "#efe0c4");
    V3 toit = couleurHex(!strcmp(type, "maison") ? "#c8553d" : !strcmp(type, "nid-douillet") ? "#e0a83a" : !strcmp(type, "maison-verte") ? "#5d8a3c" : "#cfdbe4");
    cBoite(c, transfo(vadd(o, v3(0, .05f, 0)), v3(0, 0, 0), v3(1.45f, .06f, 1.45f)), couleurHex("#cfc6b4"), 0);
    cBoite(c, transfo(vadd(o, v3(0, .75f, 0)), v3(0, 0, 0), v3(1.15f, .7f, 1.15f)), mur, 0);
    if (!labo) {   /* colombages */
        for (int s = -1; s <= 1; s += 2) cBoite(c, transfo(vadd(o, v3(s * 1.13f, .75f, 1.13f)), v3(0, 0, 0), v3(.05f, .7f, .05f)), couleurHex("#7a4f2c"), 0);
        cBoite(c, transfo(vadd(o, v3(0, 1.42f, 1.16f)), v3(0, 0, 0), v3(1.17f, .04f, .03f)), couleurHex("#7a4f2c"), 0);
    } else cBoite(c, transfo(vadd(o, v3(0, 1.0f, 0)), v3(0, 0, 0), v3(1.16f, .1f, 1.16f)), couleurHex("#3d8fd6"), 0);
    cBoite(c, transfo(vadd(o, v3(0, .42f, 1.17f)), v3(0, 0, 0), v3(.22f, .37f, .03f)), couleurHex(labo ? "#2f7fc4" : "#8a5630"), 0);
    for (int s = -1; s <= 1; s += 2) {
        cBoite(c, transfo(vadd(o, v3(s * .62f, .85f, 1.17f)), v3(0, 0, 0), v3(.2f, .17f, .03f)), couleurHex(labo ? "#9fdcff" : "#ffd98a"), 1);
        cBoite(c, transfo(vadd(o, v3(1.17f, .85f, s * .5f)), v3(0, 0, 0), v3(.03f, .17f, .2f)), couleurHex(labo ? "#9fdcff" : "#ffd98a"), 1);
    }
    if (labo) {
        cBoite(c, transfo(vadd(o, v3(0, 1.48f, 0)), v3(0, 0, 0), v3(1.22f, .06f, 1.22f)), couleurHex("#cfdbe4"), 0);
        cSphere(c, transfo(vadd(o, v3(-.2f, 1.5f, -.2f)), v3(0, 0, 0), v3(.75f, .7f, .75f)), couleurHex("#7fd0ff"), .5f, 14, 10);
        cTronc(c, transfo(vadd(o, v3(.75f, 1.9f, .6f)), v3(0, 0, 0), v3(1, .8f, 1)), .2f, .2f, couleurHex("#b7c2cc"), 0, 10);
        return;
    }
    cPrisme(c, transfo(vadd(o, v3(0, 1.935f, 0)), v3(0, 0, 0), v3(1.42f, .515f, 1.44f)), toit, 0);           /* le toit */
    for (int s = -1; s <= 1; s += 2)                                                                              /* ses pignons */
        cPrisme(c, transfo(vadd(o, v3(0, 1.935f, s * 1.445f)), v3(0, 0, 0), v3(1.42f, .515f, .005f)), mur, 0);
    cBoite(c, transfo(vadd(o, v3(.6f, 2.2f, -.5f)), v3(0, 0, 0), v3(.15f, .4f, .15f)), couleurHex("#b9a88f"), 0);
}

static Ambiance ambianceDe(const char *id, const char *nom) {
    Ambiance a;
    a.ciel = couleurHex("#bfe3ff"); a.cielHaut = couleurHex("#7cc0f2"); a.sol = couleurHex("#5d7a3a");
    a.soleil = vnorm(v3(-0.45f, 0.8f, 0.4f)); a.soleilC = couleurHex("#fff1d6"); a.brume = couleurHex("#cfe8f7");
    a.brumeProche = 14; a.brumeLoin = 34; a.nuit = 0;
    ambianceNom(&a, nom && nom[0] ? nom : strstr(id, "bois") ? "foret" : "jour");
    return a;
}

/* les murs d'un intérieur, autour de la carte, avec une ouverture à chaque porte */
static int estPorte(int k, int i) {
    static const char *cote[4] = {"y-", "y+", "x-", "x+"};
    for (int n = 0; n < C.npass; n++) if (!strcmp(C.pass[n].porte, cote[k]) && (k < 2 ? C.pass[n].x : C.pass[n].y) == i) return 1;
    return 0;
}
#include "interieurs.h"    /* les intérieurs : sols et murs texturés, tapis, fenêtres, porte ; les enseignes des bâtiments */
static cJSON *tourGenerer(int etage);   /* tour.h */
static cJSON *essaiDecorsCarte(void);   /* autotest.h : la carte d'essai des décors (étape 82) */
static int carteVariante(const char *id, char *out, size_t n);   /* vivant.h : une variante après un exploit (vivant.json) */
static void fermeAcces(const char *id, cJSON *j);                 /* ferme.h : le chemin de la ferme, depuis le ranch */
static void chantier3dCarte(const char *id, cJSON *j);            /* vivant.h : les Grands Chantiers finis ajoutent leurs décors */
static void clubCarte(const char *id, cJSON *j);                  /* duel_club.h : le Club des Cartes dans sa ville */
static float meubleAngle(int x, int z);                           /* maison.h : dos au mur le plus proche */
static void maison3dCarte(const char *id, cJSON *j);              /* maison_plus.h : les agrandissements de la maison */
static int carteCharger(const char *id) {
    char nom[96]; snprintf(nom, sizeof nom, "cartes/%s.json", id);
    carteVariante(id, nom, sizeof nom);                 /* la carte reste « id » : seul son contenu change */
    cJSON *j = !strncmp(id, "tour-etage-", 11) ? tourGenerer(atoi(id + 11)) : AUTOTEST && !strcmp(id, "essai-decors") ? essaiDecorsCarte() : lireJSON(nom); if (!j) return 0;   /* les étages de la tour sont fabriqués par le jeu (tour.h) */
    chantier3dCarte(id, j); maison3dCarte(id, j); fermeAcces(id, j); clubCarte(id, j);
    liberer(&C.eau); for (int i = 0; i < C.nblocs; i++) liberer(&C.blocs[i].m);
    for (int i = 0; i < C.ndetails; i++) liberer(&C.details[i].m);
    C.ndetails = 0;
    liberer(&C.flaques); for (int i = 0; i < C.nbrins; i++) liberer(&C.brins[i].m);
    for (int k = 0; k < 4; k++) liberer(&C.murs[k]);
    for (int k = 0; k < C.nfac; k++) liberer(&C.fac[k].m);
    for (int i = 0; i < C.npnj; i++) { liberer(&C.pnj[i].corps); persoLiberer(&C.pnj[i].pm); free(C.pnj[i].repl); }
    memset(&C, 0, sizeof C);
    decorJSON(""); meubleJSON(""); animesVider(-1);          /* les modèles sont lus avant de noter leurs pièces qui bougent (anime3d.h) */
    snprintf(C.id, sizeof C.id, "%s", id); snprintf(C.nom, sizeof C.nom, "%s", jstr(j, "nom", id));
    snprintf(C.musique, sizeof C.musique, "%s", jstr(j, "musique", ""));
    C.L = (int)clampf((float)jnum(j, "largeur", 10), 1, CARTE_MAX); C.H = (int)clampf((float)jnum(j, "hauteur", 10), 1, CARTE_MAX);
    C.taux = (int)jnum(j, "taux", 12);
    char amb[16]; snprintf(amb, sizeof amb, "%s", jstr(j, "ambiance", strstr(id, "bois") ? "foret" : "jour"));
    C.lucioles = !strcmp(amb, "foret") || strstr(jstr(j, "meteo", ""), "lucioles") != NULL; snprintf(C.ambNom, sizeof C.ambNom, "%s", amb);
    C.interieur = cJSON_IsTrue(cJSON_GetObjectItem(j, "interieur")); C.mur = couleurHex(jstr(j, "mur", "#efe0c4"));
    snprintf(C.meteos, sizeof C.meteos, "%s", jstr(j, "meteo", "")); snprintf(C.meteoDate, sizeof C.meteoDate, "%s", jstr(j, "meteoDate", ""));
    C.brillants = (int)jnum(j, "brillants", 200); if (C.brillants < 1) C.brillants = 1;
    C.region = (int)jnum(j, "region", 1); C.glisse = cJSON_IsTrue(cJSON_GetObjectItem(j, "glisse"));
    C.sombre = cJSON_IsTrue(cJSON_GetObjectItem(j, "sombre"));
    { cJSON *e = cJSON_GetObjectItem(j, "eclairage"); C.ombres = clampf((float)jnum(e, "ombres", 100) / 100, 0, 1.3f); C.lumieres = clampf((float)jnum(e, "lumieres", 100) / 100, 0, 2); }
    NLUM = 0; EC_LU = 0;                                /* (eclairage.json est relu à chaque carte : un changement venu du NAS se voit) */
    C.ranch = cJSON_IsTrue(cJSON_GetObjectItem(j, "ranch")); C.maison = cJSON_IsTrue(cJSON_GetObjectItem(j, "maison"));
    C.vent = clampf((float)jnum(j, "vent", 1), 0, 3); C.brumeK = clampf((float)jnum(j, "brouillard", 1), .2f, 4);
    meteoMaj();
    saisonCarte(j);                     /* ce que la saison change ici (saisons3d.h) */
    for (int y = 0; y < C.H; y++) {
        cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y), *h = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "hauteurs"), y);
        for (int x = 0; x < C.L; x++) {
            C.sol[y][x] = cJSON_IsString(l) && (int)strlen(l->valuestring) > x ? l->valuestring[x] : '.';
            C.niv[y][x] = cJSON_IsString(h) && (int)strlen(h->valuestring) > x ? (signed char)(h->valuestring[x] - '0') : 1;
            if (solEau(C.sol[y][x])) { C.niv[y][x] = 0; C.bloque[y][x] = 2; }     /* 2 : de l'eau (on peut y surfer) */
            if (C.sol[y][x] == 'l') C.bloque[y][x] = 1;     /* la lave */
        }
    }
    static char types[CARTE_MAX][CARTE_MAX][24]; memset(types, 0, sizeof types);
    memset(MUR_PLEIN, 0, sizeof MUR_PLEIN); MUR_NOM[0] = 0;
    static unsigned char bloqDecor[CARTE_MAX][CARTE_MAX]; memset(bloqDecor, 0, sizeof bloqDecor);
    NCOLF = 0; memset(COLDEB, 0, sizeof COLDEB); memset(COLNB, 0, sizeof COLNB);
    static float angles[CARTE_MAX][CARTE_MAX]; for (int y = 0; y < CARTE_MAX; y++) for (int x = 0; x < CARTE_MAX; x++) angles[y][x] = DECOR_SANS_ANGLE;
    cJSON *o;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "decor")) {
        int x = (int)jnum(o, "x", -1), y = (int)jnum(o, "y", -1); const char *t = jstr(o, "type", "");
        if (x < 0 || y < 0 || x >= C.L || y >= C.H) continue;
        snprintf(types[y][x], 24, "%s", t);
        if (cJSON_IsNumber(cJSON_GetObjectItem(o, "angle"))) angles[y][x] = (float)jnum(o, "angle", 0) * PI / 180;   /* tourné dans l'atelier */
        int avant = C.bloque[y][x];
        cJSON *f = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "decors"), t);   /* les propriétés des tuiles d'Animone 2D */
        if (f) {
            if (jnum(f, "herbe", 0)) C.herbe[y][x] = jnum(f, "rare", 0) ? 2 : 1;      /* 2 : les hautes herbes rares */
            if (jnum(f, "bloque", 0)) C.bloque[y][x] = 1;
        } else if (!strcmp(t, "herbes") || !strncmp(t, "hautes-herbes", 13)) C.herbe[y][x] = 1;
        else if (strncmp(t, "fleurs-", 7) && strcmp(t, "champignons") && strcmp(t, "nenuphar")) C.bloque[y][x] = 1;
        {   /* « traversable » : sur l'objet de la carte (atelier), sinon sur le modèle (decors3d.json) ; sinon les règles ci-dessus */
            cJSON *tr = cJSON_GetObjectItem(o, "traversable"); cJSON *dj = decorJSONIci(t, x, y);
            if (!cJSON_IsBool(tr) && dj) tr = cJSON_GetObjectItem(dj, "traversable");
            if (cJSON_IsTrue(tr)) C.bloque[y][x] = (unsigned char)avant;
            else if (cJSON_IsFalse(tr) && !avant) C.bloque[y][x] = 1;
        }
        bloqDecor[y][x] = !avant && C.bloque[y][x] == 1;      /* bloqué par ce décor seulement : ses formes diront où (COLF) */
        if (!strncmp(t, "arbre", 5) || !strcmp(t, "cerisier") || !strcmp(t, "saule") || !strcmp(t, "palmier") || !strcmp(t, "bambou")) C.haut[y][x] = 40;
        else if (!strncmp(t, "sapin", 5) || !strcmp(t, "statue") || !strcmp(t, "colonne")) C.haut[y][x] = 45;
        else if (C.bloque[y][x]) C.haut[y][x] = 8;
    }
    if (C.maison) maisonStyleCarte();      /* la maison : le sol et les murs choisis (maison.h) */
    Constr cd = {0}; ANIM_MODE = 1; ANIM_LOT = 0; ANIM_MUR = -1;
    for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) if (types[y][x][0]) {
        DECOR_ANGLE = angles[y][x];
        COL_NOTE = bloqDecor[y][x]; COL_K0 = NCOLF; COL_SOL = hauteurSol(x + .5f, y + .5f);     /* les formes notent leur empreinte (rendu.h) */
        int v0 = cd.n;
        lumDebut(types[y][x], v3(x + .5f, 0, y + .5f), 0, 0);        /* ce qui brille éclaire autour (eclairage.h) */
        decorPiece(&cd, types[y][x], x, y, types); lumFin();
        if (C.haut[y][x] >= 40 && strcmp(types[y][x], "statue") && strcmp(types[y][x], "colonne")) {     /* un arbre : sa vraie hauteur, même redessiné dans l'admin */
            float h = 0; for (int i = v0; i < cd.n; i++) { const float *d = cd.v + (size_t)i * VF; if (fabsf(d[0] - x - .5f) < .4f && fabsf(d[2] - y - .5f) < .4f) h = fmaxf(h, d[1] - COL_SOL); }
            C.cime[y][x] = (unsigned char)clampf(h * 20, 0, 255); }
        if (C.interieur) for (int i = v0; i < cd.n && !MUR_PLEIN[y][x]; i++) MUR_PLEIN[y][x] = cd.v[(size_t)i * VF + 1] - COL_SOL > .95f;      /* trop haut pour une fenêtre derrière */
        COL_NOTE = 0;
        saisonDecor(&cd, v0, types[y][x], v3(x + .5f, hauteurSol(x + .5f, y + .5f), y + .5f), x, y, 0);
        natureAssouplir(&cd, v0, hauteurSol(x + .5f, y + .5f), natureSouple(types[y][x], x, y), x + .5f, y + .5f);      /* le vent (nature.h) */
        if (NCOLF > COL_K0) { COLDEB[y][x] = (unsigned short)COL_K0; COLNB[y][x] = (unsigned char)(NCOLF - COL_K0 > 255 ? 255 : NCOLF - COL_K0); C.bloque[y][x] = 3; }
    }
    DECOR_ANGLE = DECOR_SANS_ANGLE; Constr cdet = {0}; DETAILS = &cdet;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "maisons")) {
        int x = (int)jnum(o, "x", 0), y = (int)jnum(o, "y", 0);
        const char *ty = jstr(o, "type", "maison");
        DECOR_ANGLE = cJSON_IsNumber(cJSON_GetObjectItem(o, "angle")) ? (float)jnum(o, "angle", 0) * PI / 180 : DECOR_SANS_ANGLE;   /* tourné dans l'atelier */
        lumDebut(ty, v3(x + .5f, 0, y + .5f), 1, 0);
        if (!strcmp(id, "village-joueurs") && strcmp(ty, "serre") && C.nfac < 16) {     /* la maison d'un terrain : dessinée à part, avec sa façade */
            C.fac[C.nfac].x = x; C.fac[C.nfac].y = y; snprintf(C.fac[C.nfac].orig, 24, "%s", ty); C.nfac++; }
        else {
            int v0 = cd.n;
            if (!strcmp(ty, "maison") || !strcmp(ty, "laboratoire") || !strcmp(ty, "nid-douillet") || !strcmp(ty, "maison-verte")) maison(&cd, ty, x, y); else batiment(&cd, ty, x, y);
            if (strcmp(id, "village-joueurs")) enseignePoser(&cd, j, o);
            lumFin(); saisonBatiment(&cd, v0, ty, x, y, 0);
        }
        lumFin();
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
            if (x + dx >= 0 && y + dy >= 0 && x + dx < C.L && y + dy < C.H) { C.bloque[y + dy][x + dx] = 1; C.haut[y + dy][x + dx] = 35; }
    }
    DECOR_ANGLE = DECOR_SANS_ANGLE; ANIM_MODE = 0; DETAILS = NULL;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "entrees")) entreeGrotte(&cd, jstr(o, "type", ""), (int)jnum(o, "x", 0), (int)jnum(o, "y", 0));
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "habitants")) if (cJSON_IsTrue(cJSON_GetObjectItem(o, "panneau")))
        panneauLisible(&cd, (float)jnum(o, "x", 0) + .5f, (float)jnum(o, "y", 0) + .5f);
    static unsigned char parcIci[CARTE_MAX][CARTE_MAX]; memset(parcIci, 0, sizeof parcIci);      /* pas de touffes d'herbe dans un potager */
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "parcelles")) { int x = (int)jnum(o, "x", -1), y = (int)jnum(o, "y", -1); if (x >= 0 && y >= 0 && x < C.L && y < C.H) parcIci[y][x] = 1; }
    /* le terrain : un bloc par case, avec ses côtés quand la case voisine est plus basse */
    Constr ct = {0}, ce = {0}, cb = {0}, cf = {0}; V3 terre = couleurHex("#8a5a34");
    if (!C.interieur) for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) solJointures(&ct, x, y);   /* l'herbe déborde sur les chemins */
    if (C.interieur) { interieurSolPreparer(); interieurTapis(&ct); }
    for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) {
        float h = hauteurNiv(C.niv[y][x]);
        V3 col = varier(couleurSol(C.sol[y][x]), x, y, .08f);
        if (((x + y) & 1) && !solEau(C.sol[y][x])) col = vmul(col, C.sol[y][x] == 'J' ? .45f : .97f);   /* J : le damier */
        if (C.interieur) interieurSolCase(&ct, x, y, h);
        else natureSolCarre(&ct, x, y, h, col, C.sol[y][x]);
        if (!parcIci[y][x]) natureTouffes(&cb, x, y, types[y][x], col);
        if (C.sol[y][x] == ',' && hachef(x, y, 6) < .6f && !saisonNeigeAu(x, y)) {   /* l'herbe fleurie : quelques fleurs légères (des cartes en ont des centaines de cases) */
            V3 fc = hachef(x, y, 4) < .5f ? couleurHex("#ffffff") : couleurHex("#f7d04a");
            int f0 = ct.n;
            for (int i = 0; i < 3; i++) {
                V3 q = v3(x + .5f + (hachef(x, y, 10 + i) - .5f) * .8f, h, y + .5f + (hachef(x, y, 30 + i) - .5f) * .8f);
                cTronc(&ct, transfo(vadd(q, v3(0, .07f, 0)), v3(0, 0, 0), v3(1, .14f, 1)), .015f, .015f, couleurHex("#3f8f2f"), 0, 3);
                cSphere(&ct, transfo(vadd(q, v3(0, .16f, 0)), v3(0, 0, 0), v3(.06f, .04f, .06f)), fc, 0, 5, 2);
            }
            natureAssouplir(&ct, f0, h, .7f, x + .5f, y + .5f);
        }
        int vx[4] = {1, -1, 0, 0}, vy[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; k++) {
            int nx = x + vx[k], ny = y + vy[k];
            float nh = (nx < 0 || ny < 0 || nx >= C.L || ny >= C.H) ? -1.6f : hauteurNiv(C.niv[ny][nx]);
            if (nh >= h) continue;
            V3 a, b; /* le bord de la case, vu de l'extérieur, de gauche à droite */
            if (k == 0) { a = v3(x + 1, 0, y + 1); b = v3(x + 1, 0, y); }
            else if (k == 1) { a = v3(x, 0, y); b = v3(x, 0, y + 1); }
            else if (k == 2) { a = v3(x, 0, y + 1); b = v3(x + 1, 0, y + 1); }
            else { a = v3(x + 1, 0, y); b = v3(x, 0, y); }
            V3 s = varier(terre, x + k, y, .1f), herbe = vmul(couleurSol(C.sol[y][x]), .85f);
            float lev = h - 0.08f > nh ? h - 0.08f : nh;
            cQuad(&ct, v3(a.x, nh, a.z), v3(b.x, nh, b.z), v3(b.x, lev, b.z), v3(a.x, lev, a.z), s, 0);
            if (lev < h) cQuad(&ct, v3(a.x, lev, a.z), v3(b.x, lev, b.z), v3(b.x, h, b.z), v3(a.x, h, a.z), herbe, 0);
        }
        if (solEau(C.sol[y][x])) {
            natureEauCase(&ce, x, y, couleurHex(C.sol[y][x] == 'm' ? "#2f86d8" : C.sol[y][x] == 'w' ? "#5a8a6a" : C.sol[y][x] == 'W' ? "#2a4a6a" : "#4aa3e8")); C.eauLa[y / BLOC][x / BLOC] = 1; }
    }
    saisonSolTexture(&ct); saisonTerrain(&cd);
    /* le décor rejoint le terrain, puis tout est découpé en blocs */
    for (int i = 0; i < cd.n; i++) { float *d = cd.v + (size_t)i * VF; cPointT(&ct, v3(d[0], d[1], d[2]), v3(d[3], d[4], d[5]), v3(d[6], d[7], d[8]), d[9], d[10], d[11], d[12]); }
    free(cd.v);
    C.nblocs = decouperEnBlocs(&ct, BLOC, C.blocs, MAX_BLOCS, (C.L + BLOC - 1) / BLOC, (C.H + BLOC - 1) / BLOC);
    if (cdet.n) C.ndetails = decouperEnBlocs(&cdet, BLOC, C.details, MAX_BLOCS, (C.L + BLOC - 1) / BLOC, (C.H + BLOC - 1) / BLOC);
    C.eau = envoyer(&ce);
    if (cb.n) C.nbrins = decouperEnBlocs(&cb, BLOC, C.brins, MAX_BLOCS, (C.L + BLOC - 1) / BLOC, (C.H + BLOC - 1) / BLOC);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "habitants")) if (C.npnj < MAX_PNJ) {
        Habitant *h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h);
        snprintf(h->nom, sizeof h->nom, "%s", jstr(o, "nom", "Habitant"));
        h->x = h->x0 = (float)jnum(o, "x", 0) + .5f; h->z = h->z0 = (float)jnum(o, "y", 0) + .5f; h->angle = 0.6f;
        h->soigne = cJSON_IsTrue(cJSON_GetObjectItem(o, "soigne"));
        h->panneau = cJSON_IsTrue(cJSON_GetObjectItem(o, "panneau")); h->dresseur = cJSON_IsTrue(cJSON_GetObjectItem(o, "dresseur"));
        h->sorte = h->dresseur ? HB_DRESSEUR : h->panneau ? HB_PANNEAU : cJSON_GetObjectItem(o, "animone") ? HB_ANIMONE
                 : cJSON_IsTrue(cJSON_GetObjectItem(o, "barriere")) ? HB_BARRIERE : cJSON_IsTrue(cJSON_GetObjectItem(o, "interrupteur")) ? HB_INTERRUPTEUR
                 : cJSON_IsTrue(cJSON_GetObjectItem(o, "plaque")) ? HB_PLAQUE : cJSON_IsTrue(cJSON_GetObjectItem(o, "coffre")) ? HB_COFFRE
                 : cJSON_IsTrue(cJSON_GetObjectItem(o, "objet")) ? HB_OBJET : cJSON_IsTrue(cJSON_GetObjectItem(o, "arbuste")) ? HB_ARBUSTE
                 : cJSON_GetObjectItem(o, "obstacle") ? HB_OBSTACLE : cJSON_IsTrue(cJSON_GetObjectItem(o, "source")) ? HB_SOURCE
                 : cJSON_IsTrue(cJSON_GetObjectItem(o, "rocher")) ? HB_ROCHER : cJSON_IsTrue(cJSON_GetObjectItem(o, "message")) ? HB_MESSAGE
                 : cJSON_GetObjectItem(o, "scene") ? HB_SCENE : cJSON_GetObjectItem(o, "lumiere") ? HB_LUMIERE
                 : cJSON_GetObjectItem(o, "atelier") ? HB_ATELIER : cJSON_IsTrue(cJSON_GetObjectItem(o, "filon")) ? HB_FILON
                 : cJSON_IsTrue(cJSON_GetObjectItem(o, "boite")) ? HB_BOITE : cJSON_GetObjectItem(o, "vitrine") ? HB_VITRINE
                 : cJSON_GetObjectItem(o, "minijeu") ? HB_MINIJEU : cJSON_GetObjectItem(o, "concours") ? HB_CONCOURS
                 : cJSON_GetObjectItem(o, "recolte") ? HB_RECOLTE : cJSON_IsTrue(cJSON_GetObjectItem(o, "missions")) ? HB_MISSIONS : cJSON_IsTrue(cJSON_GetObjectItem(o, "raid")) ? HB_RAID : cJSON_IsTrue(cJSON_GetObjectItem(o, "livreOr")) ? HB_LIVRE
                 : cJSON_GetObjectItem(o, "ferme") ? HB_FERME : HB_PNJ;
        h->terrain = (int)jnum(o, "terrain", 0);
        snprintf(h->role, sizeof h->role, "%s", jstr(o, h->sorte == HB_ATELIER ? "atelier" : h->sorte == HB_RECOLTE ? "recolte" : h->sorte == HB_VITRINE ? "vitrine" : h->sorte == HB_MINIJEU ? "minijeu" : h->sorte == HB_CONCOURS ? "concours" : h->sorte == HB_FERME ? "ferme" : "role", ""));
        h->id = (int)jnum(o, "id", C.npnj);
        snprintf(h->si, sizeof h->si, "%s", jstr(o, "si", "")); snprintf(h->drapeau, sizeof h->drapeau, "%s", jstr(o, "drapeau", ""));
        cJSON *t; cJSON_ArrayForEach(t, cJSON_GetObjectItem(o, "texte")) if (h->ntexte < 6 && cJSON_IsString(t)) snprintf(h->texte[h->ntexte++], 200, "%s", t->valuestring);
        cJSON_ArrayForEach(t, cJSON_GetObjectItem(o, "vaincu")) if (h->nvaincu < 4 && cJSON_IsString(t)) snprintf(h->vaincu[h->nvaincu++], 200, "%s", t->valuestring);
        snprintf(h->revanche, sizeof h->revanche, "%s", jstr(o, "revanche", "")); snprintf(h->revancheSi, sizeof h->revancheSi, "%s", jstr(o, "revancheSi", "champion"));
        snprintf(h->duo, sizeof h->duo, "%s", jstr(o, "duo", ""));
        cJSON_ArrayForEach(t, cJSON_GetObjectItem(o, "ouverte")) if (h->nouverte < 2 && cJSON_IsString(t)) snprintf(h->ouverte[h->nouverte++], 200, "%s", t->valuestring);
        cJSON *r = cJSON_GetObjectItem(o, h->sorte == HB_SCENE ? "scene" : "repliques"); if (cJSON_IsArray(r)) h->repl = cJSON_PrintUnformatted(r);   /* une scène : ses étapes */
        h->obst = obstSorte(jstr(o, "obstacle", "")); h->unefois = !cJSON_IsFalse(cJSON_GetObjectItem(o, "unefois")); h->appelle = (int)jnum(o, "appelle", 0);
        h->autoScene = cJSON_IsTrue(cJSON_GetObjectItem(o, "auto"));
        if (h->sorte == HB_LUMIERE) { h->lum = couleurHex(jstr(o, "lumiere", "#ffd890")); h->rayon = (float)jnum(o, "rayon", 180); h->vacille = cJSON_IsTrue(cJSON_GetObjectItem(o, "vacille")); }
        snprintf(h->equipe, sizeof h->equipe, "%s", jstr(o, "equipe", "")); h->argent = (int)jnum(o, "argent", 0); h->vue = (int)jnum(o, "vue", 0);
        { const char *rg = jstr(o, "regard", "y+");      /* comme Animone 2D : il regarde vers le bas (y+) si rien n'est dit */
          h->rx = !strcmp(rg, "x+") ? 1 : !strcmp(rg, "x-") ? -1 : 0; h->rz = h->rx ? 0 : !strcmp(rg, "y-") ? -1 : 1; }
        if (cJSON_IsNumber(cJSON_GetObjectItem(o, "angle"))) {     /* tourné dans l'atelier (degrés ; 0 = vers le bas de la carte) */
            h->angle = (float)jnum(o, "angle", 0) * PI / 180; h->tourne = 1;
            if (!cJSON_GetObjectItem(o, "regard")) {               /* un dresseur regarde où il est tourné */
                float sx = sinf(h->angle), cz = cosf(h->angle);
                if (fabsf(sx) > fabsf(cz)) { h->rx = sx > 0 ? 1 : -1; h->rz = 0; } else { h->rx = 0; h->rz = cz > 0 ? 1 : -1; } }
        } else if (h->sorte == HB_DRESSEUR) h->angle = atan2f((float)h->rx, (float)h->rz);
        else if (h->sorte != HB_PNJ && h->sorte != HB_ANIMONE) h->angle = C.interieur ? meubleAngle((int)h->x, (int)h->z) : 0;      /* un objet (cuisinière, établi…) : bien droit, dos au mur (steve, 2026-12-23) */
        h->angle0 = h->angle;
        { const char *ac = jstr(o, "action", "");
          h->action = !strcmp(ac, "hasard") ? PA_HASARD : !strcmp(ac, "trajet") ? PA_TRAJET : !strcmp(ac, "regarde") ? PA_REGARDE : PA_IMMOBILE;
          h->zone = (int)jnum(o, "rayon", 3); h->boucle = !cJSON_IsFalse(cJSON_GetObjectItem(o, "boucle")); h->sens = 1;
          cJSON *pt; cJSON_ArrayForEach(pt, cJSON_GetObjectItem(o, "trajet")) if (h->npts < 16 && cJSON_GetArraySize(pt) >= 2) {
              h->pts[h->npts][0] = (signed char)cJSON_GetArrayItem(pt, 0)->valuedouble; h->pts[h->npts][1] = (signed char)cJSON_GetArrayItem(pt, 1)->valuedouble; h->npts++; }
          if (h->action == PA_TRAJET && !h->npts) h->action = PA_IMMOBILE;
          h->attT = 1 + (h->id % 5) * .4f; }
        { const char *cd = jstr(o, "cadeau", ""); snprintf(h->cadeau, sizeof h->cadeau, "%s", cd); h->cadeauN = (int)jnum(o, "cadeauNombre", 1); }
        h->esp = espIdx(jstr(o, "animone", "")); h->niv = (int)jnum(o, "niveau", 10); h->gardien = cJSON_IsTrue(cJSON_GetObjectItem(o, "gardien"));
        snprintf(h->donne, sizeof h->donne, "%s", jstr(o, "donne", "")); snprintf(h->cle, sizeof h->cle, "%s", jstr(o, "cle", ""));
        cJSON_ArrayForEach(t, cJSON_GetObjectItem(o, "vend")) if (h->nvend < VEND_MAX && cJSON_IsString(t)) snprintf(h->vend[h->nvend++], 32, "%s", t->valuestring);
        if (h->sorte == HB_ANIMONE && h->esp < 0) { C.npnj--; continue; }
        if (h->sorte == HB_PNJ || h->sorte == HB_DRESSEUR) pnjApparence(h, jstr(o, "cheveux", "#6b3b1f"), jstr(o, "habit", "#4f7d3c"));
        h->lect = lecteurNeuf();
        { int bx = (int)h->x, bz = (int)h->z; h->bloqueAvant = bx >= 0 && bz >= 0 && bx < C.L && bz < C.H ? C.bloque[bz][bx] : 1; }
        h->rx0 = (int)h->x; h->rz0 = (int)h->z;
    }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "passages")) if (C.npass < MAX_PASS) {
        Passage *p = &C.pass[C.npass++];
        p->x = (int)jnum(o, "x", 0); p->y = (int)jnum(o, "y", 0); p->vx = (int)jnum(o, "vx", 0); p->vy = (int)jnum(o, "vy", 0);
        snprintf(p->carte, sizeof p->carte, "%s", jstr(o, "carte", "")); snprintf(p->porte, sizeof p->porte, "%s", jstr(o, "porte", ""));
        p->terrain = (int)jnum(o, "terrain", 0); snprintf(p->si, sizeof p->si, "%s", jstr(o, "si", ""));
        if (p->x >= 0 && p->y >= 0 && p->x < C.L && p->y < C.H) C.bloque[p->y][p->x] = 0;
    }
    for (int k = 0; k < C.nfac; k++) for (int i = 0; i < C.npass; i++)     /* la maison d'un terrain : celle juste derrière sa porte */
        if (C.pass[i].terrain && abs(C.pass[i].x - C.fac[k].x) <= 1 && C.pass[i].y - C.fac[k].y >= 1 && C.pass[i].y - C.fac[k].y <= 3) C.fac[k].terrain = C.pass[i].terrain;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "parcelles")) if (C.nparc < MAX_PARC) {
        Parcelle *q = &C.parc[C.nparc++];
        q->id = (int)jnum(o, "id", C.nparc); q->x = (int)jnum(o, "x", 0); q->y = (int)jnum(o, "y", 0); q->terrain = (int)jnum(o, "terrain", 0); q->rang = (int)jnum(o, "rang", 0);
    }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "enclos")) if (C.nencl < MAX_ENCLOS) {
        Enclos *e = &C.encl[C.nencl++];
        e->id = (int)jnum(o, "id", 0); e->x = (int)jnum(o, "x", 0); e->y = (int)jnum(o, "y", 0); e->terrain = (int)jnum(o, "terrain", 0);
        e->x0 = (int)jnum(o, "x0", e->x); e->y0 = (int)jnum(o, "y0", e->y); e->x1 = (int)jnum(o, "x1", e->x0); e->y1 = (int)jnum(o, "y1", e->y0);
    }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "rencontres")) if (C.nrenc < MAX_RENC) {
        int e = espIdx(jstr(o, "animone", "")); if (e < 0) continue;
        Rencontre *r = &C.renc[C.nrenc++];
        r->esp = e; r->min = (int)jnum(o, "min", 2); r->max = (int)jnum(o, "max", r->min); r->poids = (int)jnum(o, "poids", 10);
        const char *mo = jstr(o, "moment", ""), *da = jstr(o, "date", ""); r->moment = RM_TOUJOURS; r->date[0] = 0;   /* comme Animone 2D */
        if (da[0]) { r->moment = RM_DATE; snprintf(r->date, sizeof r->date, "%s", da); }
        else if (mo[0]) { for (int k = 1; k < 7; k++) if (strstr(mo, RM_NOMS[k])) r->moment = k;
            if (strstr(mo, "peche") || strstr(mo, "pêche")) r->moment = RM_PECHE; }
    }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "promeneurs")) if (C.nprom < 12) {
        int e = espIdx(cJSON_GetStringValue(o) ? cJSON_GetStringValue(o) : ""); if (e >= 0) C.prom[C.nprom++] = e;
    }
    cJSON *dep = cJSON_GetObjectItem(j, "depart");
    if (cJSON_IsArray(dep)) { C.aDepart = 1; C.departX = (float)cJSON_GetArrayItem(dep, 0)->valuedouble + .5f; C.departZ = (float)cJSON_GetArrayItem(dep, 1)->valuedouble + .5f; }
    C.amb = ambianceDe(id, amb);
    if (C.interieur) { ambianceInterieur(&C.amb, C.mur); construireMurs(); }
    C.ambBase = C.amb; C.amb = ambianceMoment(C.ambBase);
    cJSON_Delete(j);
    natureFlaques(&cf); if (cf.n) C.flaques = envoyer(&cf);
    natureCarte();
    duelPnjAjouter(); boutiquesPlacer();      /* les joueurs de cartes (cartes.h), les vendeurs des Exploits et le marchand ambulant (boutiques.h) */
    SDL_Log("carte %s : %dx%d, %d habitants, %d passages", C.id, C.L, C.H, C.npnj, C.npass);
    return 1;
}
static void dessinerCarte(void) {
    STATS.blocs += C.nblocs;
    if (C.interieur) {     /* une maison de poupée : le mur entre la caméra et la pièce n'est pas dessiné */
        int cache[4] = {CAM.z < 0, CAM.z > C.H, CAM.x < 0, CAM.x > C.L};
        for (int k = 0; k < 4; k++) if (!cache[k]) dessinerM(&C.murs[k], m4id());
        animesDessiner(cache);
    } else animesDessiner(NULL);
    for (int i = 0; i < C.nblocs; i++) if (!natureBlocCache(&C.blocs[i]) && boiteVisible(C.blocs[i].mn, C.blocs[i].mx)) { dessinerM(&C.blocs[i].m, m4id()); STATS.blocsVus++; }
    for (int i = 0; i < C.ndetails; i++) { const Bloc *b = &C.details[i]; if (!b->m.n) continue;
        V3 p = v3(clampf(CAM.x, b->mn.x, b->mx.x), clampf(CAM.y, b->mn.y, b->mx.y), clampf(CAM.z, b->mn.z, b->mx.z));
        if (vlen(vsub(p, CAM)) < DETAIL_LOIN && boiteVisible(b->mn, b->mx)) dessinerM(&b->m, m4id()); }
    natureTouffesDessiner();
    saisonDessiner();
    for (int i = 0; i < C.npnj; i++) if ((C.pnj[i].sorte == HB_PNJ || C.pnj[i].sorte == HB_DRESSEUR) && !C.pnj[i].cache) {
        V3 p = v3(C.pnj[i].x, hauteurSol(C.pnj[i].x, C.pnj[i].z), C.pnj[i].z);
        if (!boiteVisible(vadd(p, v3(-1.6f, -.3f, -1.6f)), vadd(p, v3(1.6f, 2.6f, 1.6f)))) continue;      /* hors de l'image (avec la place de son ombre) */
        if (C.pnj[i].pm.c.vbo) dessinerPersoM(&C.pnj[i].pm, p, C.pnj[i].angle, C.pnj[i].marche, TEMPS + i);
        else dessinerPerso(&C.pnj[i].corps, p, C.pnj[i].angle, C.pnj[i].marche, TEMPS + i);
    }
}
static void dessinerEau(void) {
    natureFlaquesDessiner();
    if (C.eau.n) eauDessiner(&C.eau, 1, MIROIR.pret, 1, 1);
    MIROIR.pret = 0;
}
/* ---- la météo en 3D : pluie, neige, pétales (un maillage de particules fixe, posé en damier autour de la caméra et qui défile) ---- */
#define MET_T 14.f      /* le côté d'une case de particules (en mètres) */
#define MET_H 9.f       /* sa hauteur */
static Mesh MET_PLUIE, MET_NEIGE, MET_PETALES;
static void meteoInit(void) {
    Constr c = {0};
    for (int i = 0; i < 450; i++) {      /* la pluie : des traits fins (deux plans croisés, visibles de partout) */
        float x = hachef(i, 11, 12) * MET_T, z = hachef(i, 13, 14) * MET_T, y = hachef(i, 15, 16) * MET_H, l = .35f + .2f * hachef(i, 17, 18), e = .012f;
        V3 col = couleurHex("#cfe0f4");
        cQuad(&c, v3(x - e, y, z), v3(x + e, y, z), v3(x + e - .06f, y + l, z), v3(x - e - .06f, y + l, z), col, 1);
        cQuad(&c, v3(x, y, z - e), v3(x, y, z + e), v3(x - .06f, y + l, z + e), v3(x - .06f, y + l, z - e), col, 1);
    }
    MET_PLUIE = envoyer(&c);
    for (int i = 0; i < 200; i++) {      /* la neige : de petits flocons */
        float x = hachef(i, 21, 22) * MET_T, z = hachef(i, 23, 24) * MET_T, y = hachef(i, 25, 26) * MET_H, e = .035f + .02f * hachef(i, 27, 28);
        V3 col = couleurHex("#ffffff");
        cQuad(&c, v3(x - e, y - e, z), v3(x + e, y - e, z), v3(x + e, y + e, z), v3(x - e, y + e, z), col, 1);
        cQuad(&c, v3(x, y - e, z - e), v3(x, y - e, z + e), v3(x, y + e, z + e), v3(x, y + e, z - e), col, 1);
    }
    MET_NEIGE = envoyer(&c);
    for (int i = 0; i < 180; i++) {      /* les pétales roses (et quelques feuilles) */
        float x = hachef(i, 31, 32) * MET_T, z = hachef(i, 33, 34) * MET_T, y = hachef(i, 35, 36) * MET_H, e = .09f, r = hachef(i, 37, 38) * 6.28f;
        V3 col = couleurHex(i % 5 ? "#ffb0cc" : "#f7d36a"), a = v3(cosf(r) * e, 0, sinf(r) * e), b = v3(-sinf(r) * e * .6f, e * .5f, cosf(r) * e * .6f);
        V3 o = v3(x, y, z);
        cQuad(&c, vsub(o, a), vsub(o, b), vadd(o, a), vadd(o, b), col, .6f);
    }
    MET_PETALES = envoyer(&c);
}
static void dessinerMeteo(void) {
    if (C.interieur || (!C.meteo[0] && !SD.vole.n)) return;
    const char *m = C.meteo; Mesh *me = NULL; float v = 0, ondule = 0, a = .55f;
    if (!strcmp(m, "pluie") || !strcmp(m, "orage")) { me = &MET_PLUIE; v = 11; }
    else if (!strcmp(m, "neige")) { me = &MET_NEIGE; v = 1.1f; ondule = .5f; a = .9f; }
    else if (!strcmp(m, "petales") || !strcmp(m, "feuilles")) { me = &MET_PETALES; v = .7f; ondule = 1.2f; a = .95f; }
    if (!me && SD.vole.n) { me = &SD.vole; v = .55f; ondule = 1.1f; a = 1; }      /* il fait beau : les feuilles ou les pétales de la saison */
    if (!me) return;
    float dy = fmodf(TEMPS * v, MET_H), ox = sinf(TEMPS * .7f) * ondule, oz = cosf(TEMPS * .5f) * ondule * .6f;
    float bx = floorf((CAM.x - MET_T / 2) / MET_T) * MET_T, bz = floorf((CAM.z - MET_T / 2) / MET_T) * MET_T, sol = CAM.y - 6;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE);
    for (int i = 0; i < 2; i++) for (int k = 0; k < 2; k++) for (int h = 0; h < 2; h++)
        dessiner(me, m4trans(v3(bx + i * MET_T + ox, sol - dy + h * MET_H, bz + k * MET_T + oz)), 1, 1, 1, a);
    glEnable(GL_CULL_FACE); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
/* les étoiles, sur le ciel de la nuit (en 2D, avant la scène) */
static void etoiles(float n) {
    if (n < .3f || C.interieur || !strcmp(C.ambNom, "grotte") || (C.meteo[0] && strcmp(C.meteo, "lucioles"))) return;
    debut2D();
    for (int i = 0; i < 90; i++) {
        float x = hachef(i, 41, 42) * ECR_L, y = hachef(i, 43, 44) * ECR_H * .55f, r = (1 + 1.6f * hachef(i, 45, 46)) * ECH;
        float sc = .5f + .5f * sinf(TEMPS * (1 + hachef(i, 47, 48) * 2) + i);
        rect(x - r / 2, y - r / 2, r, r, C4(0xfff6d8, (n - .3f) / .7f * (.4f + .6f * sc)));
    }
    fin2D();
}
static void carteInit(void) {
    Constr c = {0};
    cTronc(&c, transfo(v3(0, -.15f, 0), v3(0, 0, 0), v3(1, .3f, 1)), .075f, .07f, couleurHex("#4a3a2a"), 0, 8);
    cSphere(&c, transfo(v3(0, -.3f, .03f), v3(0, 0, 0), v3(.085f, .055f, .11f)), couleurHex("#5a3a22"), 0, 8, 4);
    JAMBE = envoyer(&c);
    meteoInit(); natureInit();
}
