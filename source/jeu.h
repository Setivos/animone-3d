/* jeu.h — la partie : l'équipe d'Animones, les Bulles, où l'on est ; la sauvegarde (sauvegarde.json) */
#pragma once

/* un meuble posé dans la maison (maison.h) : l'objet du sac, sa case, sa carte (« » : le rez-de-chaussée, comme Animone 2D) */
#define MAX_MEUBLES 240     /* (petits objets compris, toutes les pièces de la maison) */
#define MAX_DEHORS 80       /* les décorations du jardin (maison3d.json → jardin → « max » en choisit moins) */
typedef struct { char id[40]; int x, z; char carte[32]; int r; } Meuble;      /* r : tourné par le joueur (1 à 4 : 0, 90, 180, 270 degrés ; 0 : tout seul, dos au mur) */
/* les missions et les médailles (succes.h) : les sortes de choses que l'on compte, une mission du tableau */
enum { MI_ATTRAPER, MI_VAINCRE, MI_RECOLTER, MI_PECHER, MI_CUISINER, MI_MARCHER, MI_CALIN, MI_JOUER, MI_FABRIQUER, MI_N };
typedef struct { char id[28]; int but, prog, fait; } MisSlot;
typedef struct {
    int esp, niv, xp, pv, pvmax, atq, def, vit;
    int att[4], natt;
    char surnom[32];
    int etat, etatT;       /* un état (ET_POISON…) qui reste après le combat ; etatT : les tours de sommeil ou de confusion */
    char tenu[32];         /* l'objet tenu (« bandeau-force »…), vide sinon */
    int ami; float amiReste; /* l'amitié (0 à 255, 5 cœurs) ; amiReste : ce qui dépasse, gardé pour la prochaine fois */
    int brillant;          /* un Animone brillant, très rare, d'une autre couleur */
    int calinJour, calinFait;   /* les câlins du jour (vie.h : CA_CARESSE, CA_BROSSE, CA_FRIANDISE) */
    int ranch; float prodAcc;   /* dans la réserve : 1 il vit au ranch ; ce qu'il a produit (en fournées, vie.h) */
    int teinte; char lignee[20];   /* l'élevage de couleurs (couleurs.h) : sa couleur 0xRRGGBB (0 : la sienne) et le nom de sa lignée */
    /* le monde vivant (vivant.h, comme Animone 2D) : son caractère (1 + index dans VIV.car, 0 : aucun), ses victoires,
       son carnet de vie (arrivé le AAAAMMJJ, à tel endroit ; inséparables depuis le AAAAMMJJ), ses rubans (« ligue,cent ») */
    int variante;          /* une variante rare (variantes.h) : 1 + son index, 0 : aucune */
    int car, vict, nee, ami5; char lieu[40], rub[130];
} Mon;
enum { ET_AUCUN, ET_POISON, ET_SOMMEIL, ET_PARA, ET_BRULURE, ET_GEL, ET_CONFUS };
#define MAX_DRAP 5000                       /* comme Animone 2D : une partie avancée en a des centaines (et les sauvegardes converties de la 2D) */
#define DRAP_LONG 64
#define MAX_SAC 400
enum { OU_HACHE, OU_PIOCHE, OU_ARROSOIR, OU_CANNE, OU_FILET, OU_N };      /* les outils du héros (outils.h) */
#define MAX_FAUNE 160                                            /* les espèces du musée au plus (faune.h) */
#define MAX_RECOLTE 160
#define MAX_EVT_PRIS 400            /* les trouvailles d'un événement ramassées dans la journée (evenements3d.h) */
#define MAX_CMD 6
#define JARDIN_MAX 96                      /* les parcelles où quelque chose pousse, ou labourées */
#define DOM_NOTES 140                      /* le domaine (domaine.h) : les pièces déplacées, les sols repeints */
#define DOM_L 48
#define DOM_H 32
#define DOM_PARC 54                        /* les parcelles du domaine */
#define DOM_MOI 99                         /* le « terrain » de mon domaine quand je n'ai pas de maison au village */
#define MAX_RESERVE 600
#define MAXCARTES 900                      /* les cartes du Duel d'Animones qu'une partie peut collectionner (duel.h) */
/* l'apparence du héros (apparence.h) : une pièce (id de contenu/apparence3d.json, vide = aucune) et une couleur (0x1RRGGBB, 0 = celle de départ) par partie */
enum { AP_PEAU, AP_VISAGE, AP_YEUX, AP_NEZ, AP_JOUES, AP_CHEVEUX, AP_BARBE, AP_HAUT, AP_BAS, AP_CHAUSSURES, AP_CHAPEAU, AP_ACCESSOIRE, AP_N };   /* visage, yeux, nez, joues : demande de steve 2026-12-14 ; barbe : 2026-12-21 */
typedef struct { char piece[AP_N][24]; unsigned coul[AP_N]; int taille; } Look;   /* taille : en %, 0 = 100 (60 : un enfant ; demande de steve 2026-12-14) */
/* une pose : les angles des articulations d'un personnage (gestes.h, persoPose), côté 0 = gauche, 1 = droite */
typedef struct { float dx, saut; V3 bassin, buste, tete, bras[2], cuisse[2]; float coude[2], avbras[2], avY[2], genou[2], pied[2]; } PoseP;
/* un personnage dessiné : un maillage qui suit ses 19 os (apparence.h, persoPose), son échelle ; puis où en est son mouvement (fondus) */
typedef struct { Mesh c, loin, fond;     /* le maillage, le même en plus simple (vu à plus de PERSO_LOIN mètres), et une petite silhouette (au fond de l'image, PERSO_FOND) */
    float e, pas, course, assis, phase, vu;
    int geste, gesteVu; float gesteT, gFin, gw; PoseP gp;       /* le geste en cours (GE_*, GST_*, poses.h), son temps, son poids, la pose adoucie */
    int expr, exprVu; float exprT, parle;                 /* l'expression voulue (EX_*, 0 : celle du geste), depuis quand ; parle : encore tant de secondes à parler */
    float regard, regardA;                                /* la tête tournée vers quelqu'un (radians, par rapport au corps), et adoucie */
    float sMonte[2], sIncl[2];                            /* les sourcils, adoucis */
    V3 bouche, oeil, cBouche, cOeil; int pres;            /* où sont la bouche et l'œil gauche (repère des pièces), leurs couleurs ; pres : vu de près */
    V3 main[2], tete; } PersoM;                           /* où sont les mains et la tête dans le monde, à la dernière image */
typedef struct {
    Mon equipe[6]; int n;
    int bulles;
    char carte[40]; float x, z, angle;
    int vus[MAX_ESP], attrapes[MAX_ESP];
    int combats, victoires;
    int argent;
    char drap[MAX_DRAP][DRAP_LONG]; int ndrap; unsigned drapVer;          /* les drapeaux : ce que le joueur a fait (histoire.h) */
    struct { char id[32]; int n; } sac[MAX_SAC]; int nsac;   /* le sac : les objets reçus (récompenses, quêtes) */
    int repousse;                                /* les pas qui restent sans rencontre (Répulsif) */
    /* la vie au village (vie.h, comme Animone 2D) */
    Mon reserve[MAX_RESERVE]; int nres;          /* la réserve : les Animones attrapés quand l'équipe est pleine */
    double ranchT; char ranchObj[10][28]; int nranchObj;   /* le ranch : la dernière visite, les trouvailles qui attendent */
    Mon pension[2]; int npension, pensionPas, oeufPret;    /* la pension : deux Animones qui jouent ensemble */
    struct { char esp[32]; int pas, brillant, teinte, nouveau; char lignee[20]; } oeufs[3]; int noeufs;   /* les œufs qu'on porte (ils éclosent en marchant) */
    struct { char id[24]; int xp; } comp[12]; int ncomp;   /* les compétences : l'expérience de chacune */
    int platEffet; float platMult; double platFin;         /* le plat mangé : son effet (EP_XP…), sa force, sa fin */
    char collec[128][28]; int ncollec;                     /* les trouvailles des collections déjà vues */
    char collecFini[8][24]; int ncollecFini;               /* les collections complètes (récompense reçue) */
    /* le craft (outils.h, recolte.h, commandes.h) : les améliorations de chaque outil, ce qui est récolté et quand ça repousse, les commandes du jour */
    int outil[OU_N];
    /* les poissons et les insectes (faune.h, musee.h) : combien, le plus grand (cm), offert au musée ; les récompenses déjà reçues */
    struct { char id[32]; int n, don; float best; } faune[MAX_FAUNE]; int nfaune, museePalier;
    struct { char ou[44]; double t; } recolte[MAX_RECOLTE]; int nrecolte;
    struct { char id[32], plan[32]; int n, prix, fait; } cmd[MAX_CMD]; int ncmd, cmdJour;
    char collecPris[48][40]; int ncollecPris, collecJour;  /* les points brillants ramassés aujourd'hui */
    /* le Village des Joueurs et le jardin (village.h) */
    int terrain, champs;                                   /* mon terrain (1 à 15, 0 : aucun) ; mes parcelles achetées */
    struct { char ou[48], plante[24]; int etape, arrose; double t; int q, nuis; }   /* q : 1 normale, 2 dorée, 3 géante (0 : pas encore mûre) ; nuis : une chenille gourmande */
        jardin[JARDIN_MAX]; int njardin;   /* ce qui pousse : « <carte>:<id> » */
    char laboure[JARDIN_MAX][48]; int nlaboure;             /* les parcelles labourées, prêtes à semer (ferme_donnees.h) */
    /* la ferme (ferme.h) : parcelles achetées, épouvantail, ruches, arbres du verger, animaux, foin de la mangeoire, derniers concours */
    struct FermeP { int champs, epouvantail, maison; double vu; float foin; int concLeg, concJar, nruche, narbre, nbete;
        struct { int id; float acc; } ruche[6]; struct { int id; char arbre[24]; double plante, cueilli; } arbre[16];
        struct { char sorte[24], nom[24]; float acc; int calin; } bete[12]; } ferme;
    struct DomP { struct { char id[20]; signed char x, y; } p[DOM_NOTES]; int n; char sol[DOM_H][DOM_L]; } dom;      /* mon domaine réaménagé (x = -1 : rangé) */
    /* l'événement en ligne (evenements3d.h) : sa clé « id:année », ce que j'ai trouvé, ce que mes amis ont partagé, les récompenses prises (un bit par
       palier), le dernier petit mot lu, la dernière surprise trouvée ; et ce qui est pris aujourd'hui */
    struct { char cle[40]; int n, part, pal, mot, surprise, donnes, npris; unsigned jour, pris[MAX_EVT_PRIS]; } evt;
    /* la maison (maison.h) : les meubles posés, le sol et les murs choisis */
    Meuble meubles[MAX_MEUBLES]; int nmeubles;
    char maisonSol[32], maisonMur[32];
    char travaux[24]; double travauxFin;                  /* l'agrandissement en cours chez l'artisan, et quand il sera fini (maison_plus.h) */
    int facade;                                            /* la façade de ma maison au Village des Joueurs (maison.json → facades) */
    Meuble dehors[MAX_DEHORS]; int ndehors;                        /* les décorations posées sur mon terrain */
    double champsT; struct { char id[32]; int n; } panier[32]; int npanier;   /* les jardiniers : leur dernier passage, leurs récoltes */
    /* les missions et les médailles (succes.h) */
    int st[MI_N];                                          /* ce que l'on a fait en tout (attrapé, vaincu, pêché…) */
    struct { char id[24]; int n; } cpt[96]; int ncpt;      /* les autres compteurs (« miner », « coudre »…, comme Animone 2D) */
    MisSlot mis[3], misS[3]; int nmis, nmisS, misJour, misSem, misReussies;   /* les missions du jour, de la semaine */
    char titre[40];                                        /* le titre choisi (une médaille) */
    /* les expéditions (vivant.h) : l'équipe partie (réserve, ranch = 3), où, combien d'heures, le départ et le retour */
    int expActive, expDuree; double expDebut, expFin; char expCarte[40], expNom[48];
    /* le Duel d'Animones (duel.h, route.h) : la collection (b : dont brillantes), le deck, les decks enregistrés, la Route des Cartes,
       les cartes de mes Animones et le tournoi scellé (mêmes clés qu'Animone 2D : cartesDuel, deckDuel, decksDuel, vivant.route…) */
    struct { char id[32]; int n, b, var, vc; } cartes[MAXCARTES]; int ncartes;    /* var : les variantes rares qu'on a (un bit par index de VARI), vc : celle qu'on montre (1 + index, 0 : la carte normale) */
    struct { char ext[20]; int sorte, type, n; } boosters[24]; int nboosters;    /* les boosters gardés, à ouvrir quand on veut (duel_plus.h) */
    char dfJour[12]; int dfProg[8], dfPris;                /* les défis du jour des cartes (duel_plus.h) : le jour, où on en est, ceux déjà payés */
    char deck[40][32]; int ndeck;
    char dkNom[10][24], dkCartes[10][1400];
    char route[6000]; int routeMeilleur, routeJourFait;
    int cpSemaine, cpNb; char cpDefs[16000];
    int scelleSem;
    Look look;                                             /* l'apparence du héros (apparence.h) */
    char monture[32], selle[24];                           /* l'Animone qui nous porte de préférence et sa selle (transports.h) */
    struct { char carte[40]; int lieu, dedans; float x, z, a; } barque;      /* où l'on a laissé la barque ; dedans : on rame encore */
    unsigned tourGraine; int tourMax, tourPalier;          /* la Tour des défis (tour.h) : la visite en cours, le record, le dernier gardien battu */
} Partie;
static Partie P;

/* ---- les drapeaux (les mêmes noms qu'Animone 2D : « badge-vague », « quete:<id> », « dresseur:<carte>:<id> »…) ---- */
/* une table de hachage (comme Animone 2D) : chaque objet d'une carte demande ses drapeaux à chaque image. Elle est refaite quand la liste
   change : P.drapVer (copié avec la partie) et P.ndrap disent si elle est à jour. */
#define DRAP_HACHE 16384
static short DRAPH[DRAP_HACHE]; static unsigned DRAPH_VER, DRAP_COMPTE; static int DRAPH_N = -1;
static unsigned drapHache(const char *s) { unsigned h = 2166136261u; while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; } return h & (DRAP_HACHE - 1); }
static void drapRanger(int i) { unsigned k = drapHache(P.drap[i]); while (DRAPH[k] >= 0) k = (k + 1) & (DRAP_HACHE - 1); DRAPH[k] = (short)i; }
static void drapChange(void) { P.drapVer = ++DRAP_COMPTE; }       /* après tout changement de la liste fait sans ajouterDrap */
static int aDrap(const char *d) {
    if (DRAPH_N != P.ndrap || DRAPH_VER != P.drapVer) {
        if (!P.drapVer) drapChange();
        memset(DRAPH, 0xff, sizeof DRAPH); for (int i = 0; i < P.ndrap; i++) drapRanger(i);
        DRAPH_N = P.ndrap; DRAPH_VER = P.drapVer; }
    for (unsigned k = drapHache(d); DRAPH[k] >= 0; k = (k + 1) & (DRAP_HACHE - 1)) if (!strcmp(P.drap[DRAPH[k]], d)) return 1;
    return 0;
}
static void ajouterDrap(const char *d) {        /* tout court : sans ruban, sans son */
    char b[DRAP_LONG]; snprintf(b, sizeof b, "%s", d);
    if (!b[0] || aDrap(b) || P.ndrap >= MAX_DRAP) return;
    memcpy(P.drap[P.ndrap], b, sizeof b); drapRanger(P.ndrap++); DRAPH_N = P.ndrap; drapChange(); DRAPH_VER = P.drapVer;
}
static void badgesCompter(const char *d);    /* histoire.h : « badges-r<région>-<n> » */
static void rubansDrapeau(const char *d);      /* vivant.h */
static void sonDrapeau(const char *d);         /* sons3d.h */
static void poserDrap(const char *d) {
    if (!d[0] || aDrap(d) || P.ndrap >= MAX_DRAP) return;
    ajouterDrap(d);
    if (!strncmp(d, "badge-", 6)) badgesCompter(d);
    rubansDrapeau(d);                     /* un ruban pour l'équipe (vivant.h) */
    sonDrapeau(d);                        /* quête finie, médaille, coffre… : son bruitage (sons3d.h) */
}
static void oterDrap(const char *d) { for (int i = 0; i < P.ndrap; i++) if (!strcmp(P.drap[i], d)) { memmove(P.drap[i], P.drap[i + 1], (size_t)(P.ndrap - i - 1) * DRAP_LONG); P.ndrap--; drapChange(); return; } }
/* une condition d'Animone 2D : « a & b | c », « !a » (« | » : l'une ou l'autre ; « & » : toutes) ; vide = vraie */
static int condition(const char *s) {
    if (!s || !s[0]) return 1;
    char b[160]; snprintf(b, sizeof b, "%s", s);
    for (char *ou = b; ou; ) {
        char *fin = strchr(ou, '|'); if (fin) *fin++ = 0;
        int ok = 1;
        for (char *et = ou; et && ok; ) {
            char *f2 = strchr(et, '&'); if (f2) *f2++ = 0;
            while (*et == ' ') et++;
            char *e = et + strlen(et); while (e > et && e[-1] == ' ') *--e = 0;
            int non = *et == '!'; if (non) et++;
            if (*et && aDrap(et) == non) ok = 0;
            et = f2;
        }
        if (ok) return 1;
        ou = fin;
    }
    return 0;
}
/* ---- le sac ---- */
/* « bulle » (la Bulle simple) est comptée dans P.bulles ; les autres sortes (Super Bulle, Bulle Onde…) sont des objets du sac */
static int sacCompte(const char *id) { if (!strcmp(id, "bulle")) return P.bulles; for (int i = 0; i < P.nsac; i++) if (!strcmp(P.sac[i].id, id)) return P.sac[i].n; return 0; }
static void objetRecu(const char *id, int n);          /* icones.h : « + 2 Planche » à l'écran, avec son icône */
static void sacAjouter(const char *id, int n) {
    objetRecu(id, n);
    if (!strcmp(id, "bulle")) { P.bulles += n; if (P.bulles < 0) P.bulles = 0; return; }
    for (int i = 0; i < P.nsac; i++) if (!strcmp(P.sac[i].id, id)) { P.sac[i].n += n; if (P.sac[i].n <= 0) { P.sac[i] = P.sac[--P.nsac]; } return; }
    if (n > 0 && P.nsac < MAX_SAC) { snprintf(P.sac[P.nsac].id, 32, "%s", id); P.sac[P.nsac++].n = n; }
}

/* l'amitié grandit (deux fois plus vite avec le talent Affectueux ou le Nœud Tendresse) ; 255 au plus */
static cJSON *OBJETS;      /* objets.json */
/* lu au premier besoin : une partie reprise au village s'en sert avant l'histoire (sans lui, la table de production restait vide, et l'enclos ne donnait rien) */
static void objetsCharger(void) { if (!OBJETS) OBJETS = lireJSON("objets.json"); }
static cJSON *objetDe(const char *id) { cJSON *o; if (!id || !id[0]) return NULL; objetsCharger(); cJSON_ArrayForEach(o, cJSON_GetObjectItem(OBJETS, "objets")) if (!strcmp(jstr(o, "id", ""), id)) return o; return NULL; }
/* l'objet tenu : son effet (« attaque », « restes »…) et sa force */
static const char *tenuEffet(const Mon *m) { cJSON *o = objetDe(m->tenu); return o && !strcmp(jstr(o, "type", ""), "tenu") ? jstr(o, "effet", "") : ""; }
static float tenuBonus(const Mon *m, const char *effet) { cJSON *o = objetDe(m->tenu); return o && !strcmp(tenuEffet(m), effet) ? (float)jnum(o, "bonus", 1.2) : 1.f; }
static const char *tenuNom(const Mon *m) { return jstr(objetDe(m->tenu), "nom", ""); }
static void amiGain(Mon *m, int n) {
    if (n > 0) {
        if (ESP[m->esp].talent == T_AFFECTUEUX) n *= 2;
        m->amiReste += n * (tenuBonus(m, "amitie") - 1);
        int k = (int)m->amiReste; m->amiReste -= k; n += k;
    }
    int avant = m->ami;
    m->ami += n; if (m->ami > 255) m->ami = 255; if (m->ami < 0) m->ami = 0;
    if (m->ami >= 255 && avant < 255 && !m->ami5) { time_t t = time(NULL); struct tm *lt = localtime(&t); if (lt) m->ami5 = (lt->tm_year + 1900) * 10000 + (lt->tm_mon + 1) * 100 + lt->tm_mday; }   /* le carnet de vie */
}
static int coeurs(const Mon *m) { return m->ami >= 255 ? 5 : m->ami / 51; }
static int xpPourNiveau(int n) { return regleXpNiveau(n); }   /* regles.h : les règles d'Animone 2D */
static void calculerStats(Mon *m) {
    Espece *e = &ESP[m->esp];
    int ancien = m->pvmax;
    m->pvmax = reglePv(e->pv, m->niv);
    m->atq = regleStat(e->atq, m->niv); m->def = regleStat(e->def, m->niv); m->vit = regleStat(e->vit, m->niv);
    m->pvmax = carStat(m->car, ST_PV, m->pvmax); m->atq = carStat(m->car, ST_ATQ, m->atq);       /* son caractère (vivant_donnees.h) */
    m->def = carStat(m->car, ST_DEF, m->def); m->vit = carStat(m->car, ST_VIT, m->vit);
    m->pv += m->pvmax - ancien; if (m->pv > m->pvmax) m->pv = m->pvmax; if (m->pv < 0) m->pv = 0;
}
/* les 4 dernières attaques apprises à ce niveau */
static void apprendre(Mon *m) {
    Espece *e = &ESP[m->esp]; m->natt = 0;
    for (int i = 0; i < e->natt; i++) if (e->att[i].niveau <= m->niv) {
        if (m->natt == 4) { memmove(m->att, m->att + 1, sizeof(int) * 3); m->natt = 3; }
        m->att[m->natt++] = e->att[i].att;
    }
}
/* la couleur d'un Animone au dessin (un multiplicateur) : doré s'il est brillant, sa couleur s'il en a une (l'élevage, couleurs.h) */
static void monTeinteRGB(const Mon *m, float *r, float *g, float *b) {
    if (m->teinte) {
        float c[3] = {((m->teinte >> 16) & 255) / 255.f, ((m->teinte >> 8) & 255) / 255.f, (m->teinte & 255) / 255.f};
        if (m->brillant) { c[0] = (c[0] + 1) / 2; c[1] = (c[1] + .89f) / 2; c[2] = (c[2] + .63f) / 2; }
        *r *= .3f + .85f * c[0]; *g *= .3f + .85f * c[1]; *b *= .3f + .85f * c[2];
    } else if (m->brillant) { *r *= 1.25f; *g *= 1.05f; *b *= .45f; }
}
/* un Animone en 3D avec ce qui lui est propre : doré, sa couleur, sa variante ; r, g, b : ce qui multiplie déjà sa couleur (1 : rien) */
static void dessinerMon(const Mon *m, const Espece *e, M4 mat, const Lecteur *l, int niveau, float r, float g, float b, float a) {
    monTeinteRGB(m, &r, &g, &b); dessinerVariante(e, m->variante, mat, l, niveau, r, g, b, a);
}
static void couleurSauvage(void);   /* couleurs.h */
static Mon nouveauMon(int esp, int niv) {
    Mon m; memset(&m, 0, sizeof m);
    m.esp = esp; m.niv = niv; m.xp = xpPourNiveau(niv); calculerStats(&m); m.pv = m.pvmax; apprendre(&m); m.ami = 70;
    snprintf(m.surnom, sizeof m.surnom, "%s", ESP[esp].nom);
    return m;
}
static void soignerEquipe(void) { for (int i = 0; i < P.n; i++) { P.equipe[i].pv = P.equipe[i].pvmax; P.equipe[i].etat = 0; } }
/* un nouvel Animone : dans l'équipe s'il y a de la place, sinon dans la réserve (0 si tout est plein) */
static int accueillir(const Mon *m) {
    if (P.n < 6) { P.equipe[P.n++] = *m; return 1; }
    if (P.nres < MAX_RESERVE) { Mon r = *m; r.ranch = 0; P.reserve[P.nres++] = r; return 2; }
    return 0;
}
static int premierDebout(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0) return i; return -1; }

/* ---- qui peut nous aider dans le monde (comme Animone 2D) ---- */
static int aLeType(const Mon *m, const char *t) { const Espece *e = &ESP[m->esp]; for (int k = 0; k < e->ntypes; k++) if (!strcmp(e->types[k], t)) return 1; return 0; }
/* le premier Animone en forme qui peut nous porter (sur terre / sur l'eau), sinon -1 */
static int montureDispo(void) {      /* celui qu'on a choisi (P.monture, transports.h) s'il est là, sinon le premier */
    int m = -1; for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0 && monturePeut(P.equipe[i].esp)) { if (!strcmp(ESP[P.equipe[i].esp].id, P.monture)) return i; if (m < 0) m = i; }
    return m;
}
static int nageurDispo(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0 && ESP[P.equipe[i].esp].nage) return i; return -1; }
/* un Animone Flamme ou Étincelle en forme éclaire les grottes sombres (son index + 1, 0 sinon) */
static int eclaireur(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0 && (aLeType(&P.equipe[i], "flamme") || aLeType(&P.equipe[i], "etincelle"))) return i + 1; return 0; }

/* un Animone en JSON (sauvegarde, échanges et combats en ligne) ; etatT : aussi les tours de sommeil (combat en ligne) */
static cJSON *monVersJSON(const Mon *m, int etatT) {
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "animone", ESP[m->esp].id); cJSON_AddStringToObject(o, "surnom", m->surnom);
    cJSON_AddNumberToObject(o, "niveau", m->niv); cJSON_AddNumberToObject(o, "xp", m->xp); cJSON_AddNumberToObject(o, "pv", m->pv);
    if (m->etat) cJSON_AddNumberToObject(o, "etat", m->etat);
    if (etatT && m->etatT) cJSON_AddNumberToObject(o, "etatT", m->etatT);
    if (m->tenu[0]) cJSON_AddStringToObject(o, "tenu", m->tenu);
    cJSON_AddNumberToObject(o, "amitie", m->ami);
    if (m->brillant) cJSON_AddNumberToObject(o, "brillant", 1);
    if (m->teinte) { cJSON_AddNumberToObject(o, "tc", m->teinte & 0xffffff); if (m->lignee[0]) cJSON_AddStringToObject(o, "lg", m->lignee); }
    { const Variante *v = varianteDeNum(m->variante); if (v) cJSON_AddStringToObject(o, "va", v->id); }
    if (m->calinJour) { cJSON_AddNumberToObject(o, "calinJour", m->calinJour); cJSON_AddNumberToObject(o, "calinFait", m->calinFait); }
    if (m->ranch) cJSON_AddNumberToObject(o, "ranch", m->ranch);
    if (m->prodAcc > 0) cJSON_AddNumberToObject(o, "prod", m->prodAcc);
    { vivantCharger(); const Caractere *c = m->car > 0 && m->car <= VIV.ncar ? &VIV.car[m->car - 1] : NULL; if (c) cJSON_AddStringToObject(o, "car", c->id); }   /* le monde vivant (mêmes clés qu'Animone 2D) */
    if (m->nee) { cJSON_AddNumberToObject(o, "nee", m->nee); cJSON_AddStringToObject(o, "lieu", m->lieu); }
    if (m->vict) cJSON_AddNumberToObject(o, "vic", m->vict);
    if (m->ami5) cJSON_AddNumberToObject(o, "ami5", m->ami5);
    if (m->rub[0]) cJSON_AddStringToObject(o, "rub", m->rub);
    cJSON *at = cJSON_AddArrayToObject(o, "attaques"); for (int k = 0; k < m->natt; k++) cJSON_AddItemToArray(at, cJSON_CreateString(ATT[m->att[k]].id));
    return o;
}
static int monDeJSON(cJSON *o, Mon *out, int etatT) {
    int e = espIdx(jstr(o, "animone", "")); if (e < 0) return 0;
    Mon m = nouveauMon(e, (int)clampf((float)jnum(o, "niveau", 5), 1, 100));
    m.xp = (int)jnum(o, "xp", m.xp); m.pv = (int)clampf((float)jnum(o, "pv", m.pvmax), 0, (float)m.pvmax);
    m.etat = (int)clampf((float)jnum(o, "etat", 0), 0, ET_CONFUS);
    if (etatT) m.etatT = (int)jnum(o, "etatT", 0); else if (m.etat == ET_SOMMEIL || m.etat == ET_CONFUS) m.etat = 0;
    snprintf(m.surnom, sizeof m.surnom, "%s", jstr(o, "surnom", ESP[e].nom));
    snprintf(m.tenu, sizeof m.tenu, "%s", jstr(o, "tenu", ""));
    m.ami = (int)clampf((float)jnum(o, "amitie", 70), 0, 255); m.brillant = jnum(o, "brillant", 0) != 0;
    m.calinJour = (int)jnum(o, "calinJour", 0); m.calinFait = (int)jnum(o, "calinFait", 0); m.ranch = (int)jnum(o, "ranch", 0); m.prodAcc = (float)jnum(o, "prod", 0);
    m.variante = varianteIdx(jstr(o, "va", "")); m.teinte = (int)jnum(o, "tc", 0) & 0xffffff; snprintf(m.lignee, sizeof m.lignee, "%s", jstr(o, "lg", ""));
    m.car = carIdx(jstr(o, "car", "")); m.nee = (int)jnum(o, "nee", 0); m.vict = (int)jnum(o, "vic", 0); m.ami5 = (int)jnum(o, "ami5", 0);
    snprintf(m.lieu, sizeof m.lieu, "%s", jstr(o, "lieu", "")); snprintf(m.rub, sizeof m.rub, "%s", jstr(o, "rub", ""));
    if (m.car) { int pv = m.pv; calculerStats(&m); m.pv = pv < m.pvmax ? pv : m.pvmax; }   /* le caractère change les statistiques */
    { cJSON *at = cJSON_GetObjectItem(o, "attaques"), *a; int n = 0, l[4];       /* les attaques choisies (la 5e : on en oublie une) */
      cJSON_ArrayForEach(a, at) if (cJSON_IsString(a) && n < 4) { int k = attIdx(a->valuestring); if (k >= 0) l[n++] = k; }
      if (n) { memcpy(m.att, l, sizeof(int) * n); m.natt = n; } }
    *out = m; return 1;
}
/* ---- sauvegarde ----
   PARTIE_FICHIER = le fichier de la partie en cours, dans les données : une partie de cette console (sauvegarde.json, sauvegarde-2.json,
   sauvegarde-3.json : partiesLocales de titre.h), ou enligne-<id>.json, la copie d'une partie en ligne (elle est aussi envoyée au NAS ;
   sans lui, on continue sur la copie). « sauvee » = quand elle a été enregistrée. */
static char PARTIE_FICHIER[64] = "sauvegarde.json";
static char PARTIE_NOM[17];      /* le nom donné à la partie de cet appareil (« nomPartie » ; vide : « Partie 1 »…) */
static double partieDate(const char *t) { const char *p = t ? strstr(t, "\"sauvee\":") : NULL; return p ? strtod(p + 9, NULL) : 0; }
static int EN_LIGNE;                          /* la partie est celle du NAS (en_ligne.h) */
static void enligneSauver(const char *texte);  /* en_ligne.h */
static void vieSauver(cJSON *j); static void vieCharger(cJSON *j);
static int outilNiveau(const char *id); static float outilVal(const char *id, const char *cle, float def);      /* outils.h */
static void lookTexte(const Look *l, char *b, size_t n); static void lookLire(Look *l, const char *t);   /* apparence.h */
static void saisonGagner(const char *pourquoi, int n); static int ngBonus(int sauvage);   /* progression.h */
static float calMult(const char *sorte); static float feteMult(const char *sorte); static int prixBoutique(const char *id);   /* fetes.h */
static void succesSauver(cJSON *r); static void succesChargerPartie(cJSON *r);   /* succes.h */
static void compter(const char *quoi, int n); static void missionEvent(int sorte, const char *quoi, int n);
static void missionAttraper(int esp); static void missionVaincre(int esp);
/* les plats (vie.h, comme Animone 2D) : soigner, ou un bonus pendant quelques minutes */
enum { EP_SOIN, EP_XP, EP_ARGENT, EP_CHANCE, EP_VITESSE, EP_FORCE, EP_GARDE, EP_N };
static float MAISON_BONUS[EP_N];      /* en plus (.05 = + 5 %) : les ensembles de meubles complets de la maison (maison_plus.h) */
static float platBonus(int effet) { return (P.platEffet == effet && effet > EP_SOIN && P.platFin > (double)time(NULL) ? P.platMult : 1.f) * (1 + (effet > EP_SOIN && effet < EP_N ? MAISON_BONUS[effet] : 0)); }   /* vie.h : la réserve, le ranch, la pension, les compétences… */
static char *sauvegardeTexte(void) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "version", 1);
    cJSON_AddNumberToObject(j, "sauvee", (double)time(NULL));
    if (PARTIE_NOM[0] && !EN_LIGNE) cJSON_AddStringToObject(j, "nomPartie", PARTIE_NOM);
    cJSON_AddStringToObject(j, "carte", P.carte);
    cJSON_AddNumberToObject(j, "x", P.x); cJSON_AddNumberToObject(j, "z", P.z); cJSON_AddNumberToObject(j, "angle", P.angle);
    cJSON_AddNumberToObject(j, "bulles", P.bulles);
    cJSON_AddNumberToObject(j, "combats", P.combats); cJSON_AddNumberToObject(j, "victoires", P.victoires);
    cJSON_AddNumberToObject(j, "tourGraine", P.tourGraine); cJSON_AddNumberToObject(j, "tourMax", P.tourMax); cJSON_AddNumberToObject(j, "tourPalier", P.tourPalier);
    cJSON_AddNumberToObject(j, "argent", P.argent);
    if (P.repousse > 0) cJSON_AddNumberToObject(j, "repousse", P.repousse);
    cJSON *dr = cJSON_AddArrayToObject(j, "drapeaux"); for (int i = 0; i < P.ndrap; i++) cJSON_AddItemToArray(dr, cJSON_CreateString(P.drap[i]));
    cJSON *sc = cJSON_AddObjectToObject(j, "sac"); for (int i = 0; i < P.nsac; i++) cJSON_AddNumberToObject(sc, P.sac[i].id, P.sac[i].n);
    cJSON *eq = cJSON_AddArrayToObject(j, "equipe");
    for (int i = 0; i < P.n; i++) cJSON_AddItemToArray(eq, monVersJSON(&P.equipe[i], 0));
    cJSON *vu = cJSON_AddArrayToObject(j, "vus"), *pris = cJSON_AddArrayToObject(j, "attrapes");
    for (int i = 0; i < NESP; i++) {
        if (P.vus[i]) cJSON_AddItemToArray(vu, cJSON_CreateString(ESP[i].id));
        if (P.attrapes[i]) cJSON_AddItemToArray(pris, cJSON_CreateString(ESP[i].id));
    }
    { char lk[600]; lookTexte(&P.look, lk, sizeof lk); cJSON_AddStringToObject(j, "apparence", lk); }   /* l'apparence du héros (apparence.h) */
    vieSauver(j);                                  /* la vie au village (vie.h) */
    char *t = cJSON_PrintUnformatted(j); cJSON_Delete(j);
    return t;
}
static int sauvegarder(void) {
    char *t = sauvegardeTexte(); if (!t) return 0;
    if (EN_LIGNE) enligneSauver(t);
    int ok = ecrireDonnee(PARTIE_FICHIER, t);
    free(t); return ok;
}
static int chargerTexte(const char *t) {
    cJSON *j = t ? cJSON_Parse(t) : NULL; if (!j) return 0;
    memset(&P, 0, sizeof P); snprintf(PARTIE_NOM, sizeof PARTIE_NOM, "%s", jstr(j, "nomPartie", ""));
    snprintf(P.carte, sizeof P.carte, "%s", jstr(j, "carte", "bourg-trefle"));
    P.x = (float)jnum(j, "x", 10); P.z = (float)jnum(j, "z", 10); P.angle = (float)jnum(j, "angle", 0);
    P.bulles = (int)jnum(j, "bulles", 5); P.combats = (int)jnum(j, "combats", 0); P.victoires = (int)jnum(j, "victoires", 0);
    P.tourGraine = (unsigned)jnum(j, "tourGraine", 0); P.tourMax = (int)jnum(j, "tourMax", 0); P.tourPalier = (int)jnum(j, "tourPalier", P.tourMax > 5 ? (P.tourMax - 1) / 5 * 5 : 0);
    P.argent = (int)jnum(j, "argent", 0); P.repousse = (int)jnum(j, "repousse", 0);
    cJSON *o;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "drapeaux")) if (cJSON_IsString(o)) ajouterDrap(o->valuestring);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "sac")) if (cJSON_IsNumber(o) && o->string && P.nsac < MAX_SAC) { snprintf(P.sac[P.nsac].id, 32, "%s", o->string); P.sac[P.nsac++].n = (int)o->valuedouble; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "equipe")) if (P.n < 6 && monDeJSON(o, &P.equipe[P.n], 0)) P.n++;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "vus")) { int e = espIdx(o->valuestring ? o->valuestring : ""); if (e >= 0) P.vus[e] = 1; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "attrapes")) { int e = espIdx(o->valuestring ? o->valuestring : ""); if (e >= 0) P.attrapes[e] = 1; }
    lookLire(&P.look, jstr(j, "apparence", ""));
    vieCharger(j);
    cJSON_Delete(j);
    return P.n > 0;
}
static int charger(void) { char *t = lireDonnee(PARTIE_FICHIER); int ok = chargerTexte(t); free(t); return ok; }
