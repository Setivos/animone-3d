/* combat.h — les combats contre un Animone sauvage ou un dresseur, en 3D : attaques, Bulle (capture), changer d'Animone, fuir */
#pragma once
#include "attaques3d.h"    /* le geste et l'effet de chaque attaque */

enum { B_INTRO, B_MENU, B_ATTAQUES, B_EQUIPE, B_SUITE, B_FIN, B_OUBLIER, B_ATTENTE, B_DUO, B_RENFORT, B_SAC, B_SACQUI };   /* B_SAC : le sac (Bulles, soins) ; B_SACQUI : sur quel Animone */   /* B_DUO : le joueur 2 choisit ; B_RENFORT : quel ami appeler (multi.h) */   /* B_ATTENTE : le coup de l'autre joueur (en ligne) */
enum { EV_MSG, EV_ATT, EV_PV, EV_KO, EV_BULLE, EV_SECOUE, EV_PRIS, EV_RATE, EV_CHANGE, EV_FIN, EV_CHOISIR, EV_COUP, EV_ETAT, EV_ENVOI, EV_INTIM, EV_APPREND,
       EV_ALLIE, EV_CIBLE, EV_RFFIN };   /* EV_RFFIN : le renfort s'en va (multi.h) */   /* à deux contre un : l'allié envoie un Animone ; qui l'adversaire vise */
typedef struct { int type, cote, val; char txt[160]; } Ev;
static struct {
    Mon sauvage; int moi;                  /* moi = l'index dans l'équipe */
    int etat, sel, selEq;
    Ev ev[48]; int nev, iev; float tev;    /* la file des choses à montrer */
    float pvAff[3], pvCible[3];            /* les barres de PV, qui descendent doucement (côté 2 : l'allié, à deux contre un) */
    int mods[3][3];                        /* attaque, défense, vitesse : crans (0 à -4, comme dans Animone 2D) */
    float t, intro, koT[3], bulleT, secoue; int bulleVisible, pris, issue;  /* issue : 0 en cours, 1 gagné, 2 perdu, 3 fui, 4 attrapé */
    int attCote, attType; float attT; int coupJoue;
    Lecteur lect[3];                       /* les animations des Animones */
    Mesh arene; Mesh bulle;
    char attFx[20]; int attPuis;                        /* l'effet visuel de l'attaque en cours (effets.h) */
    int attAtt, attGeste; float attD;      /* l'attaque montrée (−1 : un effet simple, attFx), le geste du lanceur (attaques3d.h), sa durée */
    float tremble;                         /* l'écran qui tremble (un coup fort) */
    struct { int val, cote; float t; } nums[6];   /* les chiffres de dégâts qui montent */
    float rateT;                           /* l'éclat de la Bulle qui s'ouvre */
    int dresseur; Mon adv[6]; int nadv, iadv, argent; char nomDr[40];
    int geant;             /* le géant du raid (raid.h) : pas de Bulle */   /* contre un dresseur : son équipe, l'Animone en jeu, ses pièces */
    void (*apres)(int issue);              /* ce qui se passe une fois revenu sur la carte (histoire.h : drapeaux, récompenses) */
    cJSON *met;                            /* la météo du combat (combat.json → meteo), NULL par beau temps */
    int appQui, appAtt;                    /* une 5e attaque à apprendre : qui (index dans l'équipe), laquelle ; B_OUBLIER pour choisir */
    int pvp;                               /* contre un autre joueur (en_ligne.h) : 1 = on calcule les tours, 2 = on rejoue ceux de l'autre */
    int coop;                              /* à deux contre un (avec B.pvp pour qui calcule) : l'allié est le côté 2 */
    Mon allie, allies[6]; int nallie, iallie; char allieNom[20]; int horsJeu[3];   /* son équipe, celui en jeu ; horsJeu : plus d'Animone */
    int cible, attCible;                   /* qui l'adversaire vise (0 ou 2) : au calcul, et pour l'attaque qu'on montre */
    /* le monde vivant (vivant_donnees.h, comme Animone 2D) : l'Éveil du lien, l'apprivoisement, le style du dresseur, son soin, un gardien */
    int eveilFait, eveilT, conf, style, soinFait, gardien;
    int leg;                               /* le Légendaire errant (vivant.h) : la Bulle marche moins bien, il s'enfuit vite */
    int duo, duoXp, duoVu; char duoMien[40];
    char duoPart[40]; int foeDouble, duoEquipe, duoEquipeIdx;   /* combat en duo contre deux dresseurs (multi.h) : le partenaire, il joue deux fois ; mon 2e Animone en allié */   /* à deux sur la même console (multi.h) : le joueur 2 est le côté 2, avec coopTour */
    int tours; char sacObj[32]; int sacQui; V3 bulleCoul;   /* les tours joués (Bulle Rapide) ; l'objet de soin choisi et pour qui ; la couleur de la Bulle lancée */
    int rf, rfT;                           /* le renfort d'un ami (multi.h) : son Animone (côté 2) aide rfT tours sans être visé */
} B;
#define ATT_U (B.attT > 0 ? 1 - B.attT / B.attD : 1)      /* où en est l'attaque montrée (0 à 1 ; le coup porte à .5) */
static int brillantsIci(void); static int legFuite(void); static void legDebut(void);   /* vivant.h */
#define ADV(c) ((c) == 1 ? B.cible : 1)     /* la cible de ce côté (sans allié : 0 et 1 face à face) */
/* le combat contre un autre joueur (en_ligne.h) */
static int renfortPossible(void); static void renfortOuvrir(void); static void renfortMaj(void); static void renfortDessiner(void); static void renfortTour(void);   /* multi.h */
static void combatEnDuo(const char *partenaire); static void duoCombat(void); static void duoChoisir(int att); static void duoEntreesCombat(void); static void duoAttaqueChoisie(int att); static void duoApresKO(void); static void duoApresCombat(void);
static void pvpChoisir(int att, int chg); static void pvpAttente(float dt); static void pvpFinir(void); static void pvpApresKO(void);
static void pvpFinEvenements(void); static void pvpAbandon(void); static const char *pvpNomJoueur(void); static void coopFinir(void);
/* ---------------------------------------------------------------- la difficulté et la météo (combat.json, copie d'Animone 2D) */
enum { DIFF_FACILE, DIFF_NORMAL, DIFF_DEFI, DIFF_N };
static const char *DIFF_NOMS[DIFF_N] = {"Facile", "Normal", "Défi"};
static struct { float recus, faits, xp, argent; int niveaux, plafond, soinsDresseur; } DIFF[DIFF_N] = {
    {0.7f, 1.15f, 1.25f, 1.2f, -2, 0, 0}, {1, 1, 1, 1, 0, 0, 0}, {1.15f, 0.95f, 0.9f, 1, 3, 1, 1}};
static int DIFF_PLAF[33], ndiffPlaf; static cJSON *COMBATJ;
static Mon *bMon(int cote); static const char *bNom(int cote, char *b, int n);
static Ev *evAjout(int type, int cote, int val, const char *txt); static void evMsg(const char *fmt, ...); static float facteur(int cran);
static void combatCharger(void) {
    if (COMBATJ) return;
    COMBATJ = lireJSON("combat.json"); if (!COMBATJ) COMBATJ = cJSON_CreateObject();
    static const char *K[DIFF_N] = {"facile", "normal", "defi"};
    cJSON *d = cJSON_GetObjectItem(COMBATJ, "difficulte");
    for (int k = 0; k < DIFF_N; k++) { cJSON *o = cJSON_GetObjectItem(d, K[k]); if (!o) continue;
        DIFF[k].recus = clampf((float)jnum(o, "degatsRecus", DIFF[k].recus), .2f, 3); DIFF[k].faits = clampf((float)jnum(o, "degatsFaits", DIFF[k].faits), .2f, 3);
        DIFF[k].xp = clampf((float)jnum(o, "xp", DIFF[k].xp), .1f, 5); DIFF[k].argent = clampf((float)jnum(o, "argent", DIFF[k].argent), 0, 5);
        DIFF[k].niveaux = (int)clampf((float)jnum(o, "niveaux", DIFF[k].niveaux), -20, 20);
        DIFF[k].plafond = jnum(o, "plafond", DIFF[k].plafond) != 0; DIFF[k].soinsDresseur = jnum(o, "soinsDresseur", DIFF[k].soinsDresseur) != 0; }
    cJSON *it; ndiffPlaf = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(d, "plafonds")) if (cJSON_IsNumber(it) && ndiffPlaf < 33) DIFF_PLAF[ndiffPlaf++] = it->valueint;
}
/* la difficulté choisie dans les options : un drapeau, comme Animone 2D (« diff:facile », « diff:defi ») */
static int diffIdx(void) { return aDrap("diff:facile") ? DIFF_FACILE : aDrap("diff:defi") ? DIFF_DEFI : DIFF_NORMAL; }
static void diffRegler(int d) { oterDrap("diff:facile"); oterDrap("diff:defi"); if (d == DIFF_FACILE) poserDrap("diff:facile"); else if (d == DIFF_DEFI) poserDrap("diff:defi"); }
static int diffNiveau(int niv) { combatCharger(); niv += DIFF[diffIdx()].niveaux; return niv < 1 ? 1 : niv > 100 ? 100 : niv; }
static int badgesGagnes(void) { int n = 0; for (int i = 0; i < P.ndrap; i++) if (!strncmp(P.drap[i], "badge-", 6)) n++; return n; }
/* le plafond de niveau du mode Défi (selon les badges) */
static int diffPlafond(void) {
    combatCharger(); if (!DIFF[diffIdx()].plafond || !ndiffPlaf) return 100;
    int b = badgesGagnes(); if (b >= ndiffPlaf) b = ndiffPlaf - 1; return DIFF_PLAF[b] < 1 ? 100 : DIFF_PLAF[b];
}
static cJSON *meteoCombat(void) {
    combatCharger(); cJSON *m = cJSON_GetObjectItem(COMBATJ, "meteo"), *it;
    if (!C.meteo[0] || cJSON_IsFalse(cJSON_GetObjectItem(m, "actif"))) return NULL;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(m, "meteos")) if (!strcmp(jstr(it, "id", ""), C.meteo)) return it;
    return NULL;
}
static float meteoMult(const char *type) { return B.met ? (float)jnum(cJSON_GetObjectItem(B.met, "multiplicateurs"), type, 1) : 1.f; }
static int talent(const Mon *m) { return ESP[m->esp].talent; }
/* ce que vaut une attaque contre l'Animone d'en face (types et météo) : pour l'afficher (x2, x½) */
static float attMultContre(int a) { if (a < 0 || ATT[a].puissance <= 0) return 1; return efficacite(ATT[a].type, &ESP[B.sauvage.esp]) * meteoMult(ATT[a].type); }
static float vitesse(int cote) { Mon *m = bMon(cote); return m->vit * facteur(B.mods[cote][2]) * (m->etat == ET_PARA ? .5f : 1) * (talent(m) == T_VIF ? 1.2f : 1) * tenuBonus(m, "vitesse"); }
/* un Animone Intimidant qui arrive fait baisser l'attaque d'en face (appliqué à l'affichage : EV_INTIM) */
static void entree(int cote) {
    Mon *m = bMon(cote); if (m->pv <= 0 || talent(m) != T_INTIMIDANT) return;
    char a[64], b[64]; snprintf(a, sizeof a, "%s", cote ? ESP[m->esp].nom : m->surnom);
    if (B.pvp && B.mods[ADV(cote)][0] > -4) B.mods[ADV(cote)][0]--;      /* en ligne : compté tout de suite (le tour se calcule chez un seul joueur) */
    if (B.pvp) bNom(cote, a, sizeof a);
    evAjout(EV_INTIM, ADV(cote), 0, NULL); evMsg("%s intimide %s : son attaque baisse !", a, bNom(ADV(cote), b, sizeof b));
}
/* l'animation d'une attaque : de statut (sans puissance), à distance (les types qui lancent quelque chose), physique */
static const char *animAttaque(const Attaque *a) {
    if (a->puissance <= 0) return "attaque-statut";
    static const char *loin[] = {"flamme", "onde", "etincelle", "lumiere", "givre", "ombre"};
    for (int i = 0; i < 6; i++) if (!strcmp(a->type, loin[i])) return "attaque-distance";
    return "attaque-physique";
}
static Modele *bModele(int cote);

static Mon *bMon(int cote) { return cote == 2 ? &B.allie : cote ? &B.sauvage : &P.equipe[B.moi]; }
static const char *bNom(int cote, char *b, int n) {
    if (cote == 2) { snprintf(b, n, "%s de %s", B.allie.surnom, B.allieNom); return b; }
    if (B.pvp && !B.coop) { if (cote) snprintf(b, n, "%s de %s", B.sauvage.surnom, B.nomDr); else snprintf(b, n, "%s de %s", P.equipe[B.moi].surnom, pvpNomJoueur()); return b; }
    if (B.coop && !B.duo && !cote) { snprintf(b, n, "%s de %s", P.equipe[B.moi].surnom, pvpNomJoueur()); return b; }
    if (cote && B.dresseur) snprintf(b, n, "%s de %s", ESP[B.sauvage.esp].nom, B.nomDr);   /* l'Animone d'un dresseur n'est pas sauvage */
    else if (cote) snprintf(b, n, "%s sauvage", ESP[B.sauvage.esp].nom); else snprintf(b, n, "%s", P.equipe[B.moi].surnom);
    return b;
}
static Ev *evAjout(int type, int cote, int val, const char *txt) {
    if (B.nev >= 48) return &B.ev[47];
    Ev *e = &B.ev[B.nev++]; e->type = type; e->cote = cote; e->val = val; snprintf(e->txt, sizeof e->txt, "%s", txt ? txt : "");
    return e;
}
static void evMsg(const char *fmt, ...) {
    char b[160]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); evAjout(EV_MSG, 0, 0, b);
}
static float facteur(int cran) { return regleCran(cran); }

/* l'arène du combat, tirée du lieu (cahier des charges : herbe, eau, grotte, arène de ville…) : le sol, deux ronds sous les
   Animones et un décor tout autour, d'après l'ambiance de la carte (C.ambNom) */
static void construireArene(void) {
    liberer(&B.arene);
    Constr c = {0};
    const char *a = C.ambNom; int ville = !strncmp(C.id, "arene-", 6), interieur = C.interieur && !ville;
    char sol = !strcmp(a, "foret") ? 'f' : !strcmp(a, "grotte") ? 'g' : !strcmp(a, "neige") ? 'n' : !strcmp(a, "desert") ? 'd'
             : !strcmp(a, "volcan") ? 'v' : !strcmp(a, "marais") ? 'M' : !strcmp(a, "mer") ? ':' : !strcmp(a, "nuages") ? 'F' : !strcmp(a, "brumefer") ? 'k' : !strcmp(a, "abysses") ? 'g' : ville ? '#' : '.';
    if (interieur) sol = C.sol[C.H / 2][C.L / 2];
    V3 fond = couleurSol(sol), terre = couleurHex(sol == 'f' ? "#7d6040" : sol == 'g' ? "#4a4450" : sol == 'n' ? "#d8e4ec" : sol == 'v' ? "#2e2624"
                                              : sol == 'M' ? "#4a5a3a" : sol == '#' ? "#c9b48a" : interieur ? "#8a5a34" : "#d6b06e");
    if (solT(sol)->tuile >= 0) { for (int z = -16; z < 16; z++) for (int x = -16; x < 16; x++) if (x * x + z * z < 250) solCarre(&c, x + 240, z + 240, 0, sol); }      /* le même sol que les cartes (sols.h) ; replacé au milieu juste après */
    for (int i = 0; i < c.n; i++) { c.v[(size_t)i * VF] -= 240; c.v[(size_t)i * VF + 2] -= 240; }
    if (!c.n) for (int i = 0; i < 40; i++) {     /* le sol : un grand disque */
        float a0 = 2 * PI * i / 40, a1 = 2 * PI * (i + 1) / 40;
        cTri(&c, v3(0, 0, 0), v3(sinf(a0) * 16, 0, cosf(a0) * 16), v3(sinf(a1) * 16, 0, cosf(a1) * 16), varier(fond, i, 0, .06f), 0);
    }
    V3 pos[2] = {v3(-1.4f, 0, 1.3f), v3(1.5f, 0, -1.4f)};
    for (int k = 0; k < 2; k++) for (int i = 0; i < 24; i++) {   /* deux ronds sous les Animones */
        float a0 = 2 * PI * i / 24, a1 = 2 * PI * (i + 1) / 24, r = 1.25f;
        cTri(&c, vadd(pos[k], v3(0, .01f, 0)), vadd(pos[k], v3(sinf(a0) * r, .01f, cosf(a0) * r * .8f)), vadd(pos[k], v3(sinf(a1) * r, .01f, cosf(a1) * r * .8f)), terre, 0);
    }
    if (ville) {    /* l'arène de ville : un cercle peint, des gradins et des colonnes */
        for (int i = 0; i < 48; i++) {
            float a0 = 2 * PI * i / 48, a1 = 2 * PI * (i + 1) / 48;
            for (int k = 0; k < 2; k++) { float r0 = k ? 1.0f : 3.6f, r1 = r0 + .12f;
                cQuad(&c, v3(sinf(a0) * r0, .015f, cosf(a0) * r0), v3(sinf(a0) * r1, .015f, cosf(a0) * r1), v3(sinf(a1) * r1, .015f, cosf(a1) * r1), v3(sinf(a1) * r0, .015f, cosf(a1) * r0), couleurHex("#f4f0e8"), 0); }
        }
        for (int i = 0; i < 30; i++) {
            float an = 2 * PI * i / 30; V3 p = v3(sinf(an) * 8, 0, cosf(an) * 8); if (p.z > 3 && fabsf(p.x) < 6) continue;
            for (int g = 0; g < 3; g++) cBoite(&c, transfo(vadd(p, v3(sinf(an) * g * .8f, .3f + g * .5f, cosf(an) * g * .8f)), v3(0, an * 180 / PI, 0), v3(.9f, .3f + g * .5f, .4f)), varier(couleurHex("#c8b8a0"), i, g, .08f), 0);
            if (i % 5 == 0) cTronc(&c, transfo(vadd(p, v3(sinf(an) * 3, 2, cosf(an) * 3)), v3(0, 0, 0), v3(1, 4, 1)), .3f, .28f, couleurHex("#efe8dc"), 0, 10);
        }
    } else if (interieur) {   /* dans une maison : les murs de la pièce, loin */
        for (int i = 0; i < 16; i++) {
            float an = 2 * PI * i / 16; V3 p = v3(sinf(an) * 7, 1.5f, cosf(an) * 7); if (p.z > 2) continue;
            cBoite(&c, transfo(p, v3(0, an * 180 / PI, 0), v3(1.5f, 1.6f, .15f)), C.mur, 0);
        }
    } else for (int i = 0; i < 26; i++) {     /* un décor tout autour, d'après le lieu */
        float an = 2 * PI * i / 26 + hachef(i, 2, 3) * .2f, r = 7 + hachef(i, 4, 5) * 4;
        V3 p = v3(sinf(an) * r, 0, cosf(an) * r);
        if (p.z > 3 && fabsf(p.x) < 6) continue;   /* rien entre la caméra et les Animones */
        const char *d = sol == 'f' ? (i % 3 ? "sapin" : "champignon-geant") : sol == 'g' ? (i & 1 ? "stalagmite" : "cristaux") : sol == 'n' ? "sapin-enneige"
                      : sol == 'd' ? (i % 3 ? "cactus" : "rocher") : sol == 'v' ? (i & 1 ? "rocher-fumant" : "rocher-noir") : sol == 'M' ? (i & 1 ? "arbre-mort" : "roseaux")
                      : sol == ':' ? "palmier" : sol == 'F' ? "colonne" : sol == 'k' ? (i % 3 ? "arbre-mort" : "rocher") : (i % 3 == 0 ? "sapin" : i % 5 == 1 ? "arbre-fleuri" : "arbre");
        int n0 = c.n;
        if (!strcmp(d, "sapin")) decorSapin(&c, p, i, 9); else if (!strcmp(d, "arbre")) decorArbre(&c, p, i, 9, 0); else if (!strcmp(d, "arbre-fleuri")) decorArbre(&c, p, i, 9, 1);
        else if (!decorNom(&c, d, p, i, 9, 1)) decorRepli(&c, p, i, 9, 1);
        saisonDecor(&c, n0, d, p, i, 9, 1);      /* le décor de la saison, comme sur la carte */
    }
    if (sol == ':') for (int i = 0; i < 48; i++) {   /* la mer : de l'eau au loin */
        float a0 = 2 * PI * i / 48, a1 = 2 * PI * (i + 1) / 48;
        if (cosf(a0) > .2f) continue;
        cQuad(&c, v3(sinf(a0) * 12, .02f, cosf(a0) * 12), v3(sinf(a0) * 40, .02f, cosf(a0) * 40), v3(sinf(a1) * 40, .02f, cosf(a1) * 40), v3(sinf(a1) * 12, .02f, cosf(a1) * 12), couleurHex("#3d8fd6"), 0);
    }
    if (!ville && !interieur) for (int i = 0; i < 14; i++) {
        float an = hachef(i, 8, 1) * 2 * PI, r = 3.5f + hachef(i, 9, 1) * 3;
        V3 p = v3(sinf(an) * r, 0, cosf(an) * r); if (p.z > 2) continue;
        if (sol == '.' || sol == 'f') decorHerbes(&c, p, i, 77, sol == 'f');
        else if (sol == 'n') dTouffe(&c, p, i, 77, couleurHex("#c8d8e0"), couleurHex("#e8f0f4"), 5, .2f, .15f);
        else if (sol == 'd') dTouffe(&c, p, i, 77, couleurHex("#b8a060"), couleurHex("#d8c080"), 5, .25f, .2f);
        else if (sol == 'g') dRocher(&c, p, i, 77, couleurHex("#5a5460"), .6f);
    }
    B.arene = envoyer(&c);
    if (!B.bulle.n) {
        cSphere(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(1, 1, 1)), couleurHex("#e8473d"), 0, 12, 8);
        cSphere(&c, transfo(v3(0, -.02f, 0), v3(0, 0, 0), v3(1.01f, .55f, 1.01f)), couleurHex("#f5f2ea"), 0, 12, 4);
        cTronc(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(1, .12f, 1)), 1.02f, 1.02f, couleurHex("#2a2438"), 0, 14);
        cSphere(&c, transfo(v3(0, 0, 1.0f), v3(0, 0, 0), v3(.22f, .22f, .1f)), couleurHex("#ffffff"), 1, 8, 4);
        B.bulle = envoyer(&c);
    }
}

static void debutCombat(void);
/* un brillant ? 1 sur 200 (un plat porte-bonheur : plus souvent, vie.h) ; « brillants » de la carte, deux fois plus dans les herbes rares */
static int brillantTirage(int mode) {
    int bc = mode == 1 ? (brillantsIci() + 1) / 2 : brillantsIci(); bc = (int)(bc / platBonus(EP_CHANCE) / calMult("brillant")); if (bc < 1) bc = 1;
    return rand() % bc == 0;
}
static int sauvageRarete(void);       /* sauvages.h : celui qu'on a touché sur la carte garde ce qu'on voyait (1) ; sinon on tire (0) */
static void combatSon(const Ev *e);   /* sons3d.h */
static void combatDemarrer(int esp, int niv) {
    memset(B.ev, 0, sizeof B.ev); B.nev = B.iev = 0; B.tev = 0;
    B.sauvage = nouveauMon(esp, niv);
    B.moi = premierDebout(); if (B.moi < 0) B.moi = 0;
    B.etat = B_INTRO; B.sel = 0; B.t = 0; B.intro = 0; B.koT[0] = B.koT[1] = B.koT[2] = 0; B.coop = 0; B.cible = 0; B.attCible = 0; memset(B.horsJeu, 0, sizeof B.horsJeu); B.bulleVisible = 0; B.pris = 0; B.issue = 0; B.attT = 0;
    memset(B.mods, 0, sizeof B.mods); B.tours = 0; B.sacObj[0] = 0; B.dresseur = 0; B.geant = 0; B.eveilFait = B.eveilT = B.conf = B.soinFait = B.gardien = B.leg = 0; B.style = SY_NORMAL; B.nadv = B.iadv = 0; B.apres = NULL; B.pvp = 0; B.duo = B.duoVu = B.rf = B.rfT = 0; B.duoPart[0] = 0; B.foeDouble = B.duoEquipe = 0;
    B.lect[0] = lecteurNeuf(); B.lect[1] = lecteurNeuf(); B.lect[2] = lecteurNeuf(); B.coupJoue = 0; B.attT = 0; B.attD = .9f; B.attAtt = -1; B.attGeste = -1; B.tremble = 0; B.rateT = 0; memset(B.nums, 0, sizeof B.nums);
    lecteurRelancer(&B.lect[0], bModele(0), "sortie-bulle"); lecteurRelancer(&B.lect[1], bModele(1), "entree-combat");
    B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv;
    P.vus[esp] = 1; P.combats++;
    construireArene();
    B.met = meteoCombat(); B.appQui = -1;
    int vu = sauvageRarete(); if (!vu && brillantTirage(RENC_MODE)) B.sauvage.brillant = 1;
    char n[64]; evMsg("Un %s sauvage apparaît !", ESP[esp].nom);
    if (B.sauvage.brillant) evMsg("Oh ! Il brille de mille feux !");
    if (!vu) { couleurSauvage(); B.sauvage.variante = varianteTirage(); }      /* parfois une couleur inhabituelle (couleurs.h), une variante rare (variantes.h) */
    else if (B.sauvage.teinte) evMsg("Tiens ? Sa couleur est inhabituelle...");
    if (varianteDeNum(B.sauvage.variante) && varianteDeNum(B.sauvage.variante)->commune) evMsg("Il a la couleur « %s » !", varianteDeNum(B.sauvage.variante)->nom);
    else if (varianteDeNum(B.sauvage.variante)) evMsg("Une variante rare ! %s, version « %s » !", ESP[esp].nom, varianteDeNum(B.sauvage.variante)->nom);
    evMsg("Vas-y, %s !", bNom(0, n, sizeof n));
    debutCombat();
    ETAT = E_COMBAT;
}
/* ce qui se dit au début de chaque combat : la météo, les Animones Intimidants */
static void debutCombat(void) {
    if (B.met) evMsg("%s", jstr(B.met, "texte", ""));
    entree(0); entree(1);
}
/* un combat contre un dresseur : son équipe s'écrit comme dans Animone 2D, « pioupette:5, champichou:6 » */
static int q3Niveau(int niv);            /* quetes3d.h : une région dont les niveaux suivent ceux de l'équipe */
static int equipeLire(const char *equipe, Mon *adv) {
    int n = 0; char b[240]; snprintf(b, sizeof b, "%s", equipe);
    for (char *t = strtok(b, ","); t && n < 6; t = strtok(NULL, ",")) {
        while (*t == ' ') t++;
        char *dp = strchr(t, ':'), *va = dp ? strchr(dp + 1, ':') : NULL; int niv = dp ? atoi(dp + 1) : 5; if (dp) *dp = 0;      /* « espèce:niveau:variante » */
        if (va) { va++; char *f = va + strlen(va); while (f > va && f[-1] == ' ') *--f = 0; }
        char *e = t + strlen(t); while (e > t && e[-1] == ' ') *--e = 0;
        int esp = espIdx(t); if (esp < 0) continue;
        adv[n++] = nouveauMon(esp, diffNiveau(q3Niveau(niv < 1 ? 1 : niv > 100 ? 100 : niv) + ngBonus(0))); if (va) adv[n - 1].variante = varianteIdx(va);   /* et la Nouvelle partie+ (progression.h) */   /* la difficulté ajoute (ou ôte) des niveaux */
    }
    return n;
}
/* le style du dresseur (fonceur, rusé, prudent, champion ; vivant.json) : d'après son nom, sinon s'il garde un badge, sinon par défaut */
static void styleDebut(const char *drapeau) {
    vivantCharger(); B.style = SY_NORMAL; if (!B.dresseur || B.pvp) return;
    for (int k = 0; k < VIV.nsty; k++) if (!strcmp(VIV.sty[k].nom, B.nomDr)) { B.style = VIV.sty[k].style; return; }
    if (drapeau && drapeau[0] && (strstr(drapeau, "badge") || strstr(drapeau, "champion"))) { B.style = VIV.styChampion; return; }
    B.style = VIV.styDefaut;
}
static int combatDresseurD(const char *nom, const char *equipe, int argent, const char *drapeau);
static int combatDresseur(const char *nom, const char *equipe, int argent) { return combatDresseurD(nom, equipe, argent, ""); }
static int combatDresseurD(const char *nom, const char *equipe, int argent, const char *drapeau) {
    Mon adv[6]; int n = equipeLire(equipe, adv); if (!n) return 0;
    combatDemarrer(adv[0].esp, adv[0].niv);
    memcpy(B.adv, adv, sizeof adv); B.nadv = n; B.iadv = 0; B.sauvage = adv[0]; B.dresseur = 1; B.argent = argent;
    snprintf(B.nomDr, sizeof B.nomDr, "%s", nom);
    B.nev = B.iev = 0; char b[64];
    evMsg("%s veut se battre !", nom);
    styleDebut(drapeau);
    { static const char *SYT[SY_N] = {"", "%s fonce toujours tête baissée !", "%s a plus d'un tour dans son sac...", "%s joue la prudence.", "%s est un adversaire redoutable !"};
      if (B.style > 0 && B.style < SY_N) evMsg(SYT[B.style], nom); } evMsg("%s envoie %s !", nom, ESP[adv[0].esp].nom); evMsg("Vas-y, %s !", bNom(0, b, sizeof b));
    debutCombat();
    return 1;
}

/* un état posé sur un Animone (0 s'il en a déjà un) */
static int poserEtat(int cote, int etat) {
    Mon *m = bMon(cote); if (m->pv <= 0 || m->etat) return 0;
    if (talent(m) == T_IMMUNITE && etat <= ET_BRULURE) return 0;     /* Immunité : ni poison, ni sommeil, ni paralysie, ni brûlure */
    m->etat = etat; m->etatT = etat == ET_SOMMEIL ? 1 + rand() % 3 : etat == ET_CONFUS ? 2 + rand() % 3 : 0;
    return 1;
}
/* comme peutAgir d'Animone 2D : 0 si l'Animone ne peut pas agir ce tour-ci */
static int peutAgir(int cote) {
    Mon *m = bMon(cote); char n[64]; bNom(cote, n, sizeof n);
    if (m->etat == ET_SOMMEIL) {
        if (m->etatT > 0) m->etatT--;
        if (m->etatT <= 0 && rand() % 2) { m->etat = 0; evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s se réveille !", n); return 1; }
        evMsg("%s dort à poings fermés…", n); return 0;
    }
    if (m->etat == ET_PARA && rand() % 4 == 0) { evMsg("%s est paralysé : il ne peut pas bouger !", n); return 0; }
    if (m->etat == ET_GEL) {
        if (rand() % 5 == 0) { m->etat = 0; evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s dégèle !", n); return 1; }
        evMsg("%s est gelé : il ne peut pas bouger !", n); return 0;
    }
    if (m->etat == ET_CONFUS) {
        if (m->etatT > 0) m->etatT--;
        if (m->etatT <= 0) { m->etat = 0; evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s n'est plus confus.", n); return 1; }
        evMsg("%s est confus…", n);
        if (rand() % 3 == 0) {
            int d = (int)(((2.f * m->niv / 5 + 2) * 40 * m->atq / (float)(m->def > 0 ? m->def : 1)) / 50 + 2); if (d < 1) d = 1; if (d > m->pv) d = m->pv;
            m->pv -= d; evAjout(EV_COUP, cote, 0, NULL); evAjout(EV_PV, cote, m->pv, NULL); evMsg("Il se fait mal dans sa confusion !");
            if (m->pv == 0) { evAjout(EV_KO, cote, 0, NULL); evMsg("%s est K.O. !", n); }
            return 0;
        }
    }
    return 1;
}
/* la fin du tour : Régénération, les objets tenus (miettes, baie, trèfle), Petit soin, la météo qui pique, puis le poison et la brûlure */
static void finDeTour(int cote) {
    Mon *m = bMon(cote); char n[64]; bNom(cote, n, sizeof n);
    if (m->pv <= 0) return;
    int tal = talent(m); const char *te = tenuEffet(m);
    if (tal == T_REGEN && m->pv < m->pvmax) { int g = m->pvmax / 16; if (g < 1) g = 1; m->pv += g; if (m->pv > m->pvmax) m->pv = m->pvmax;
        evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s récupère un peu de forces (Régénération).", n); }
    if (!strcmp(te, "restes") && m->pv < m->pvmax) { int g = (int)(m->pvmax * tenuBonus(m, "restes") / 4); if (g < 1) g = 1; m->pv += g; if (m->pv > m->pvmax) m->pv = m->pvmax;
        evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s grignote ses %s et récupère un peu.", n, tenuNom(m)); }
    if (!strcmp(te, "baie") && m->pv * 2 <= m->pvmax) { char nb[40]; snprintf(nb, sizeof nb, "%s", tenuNom(m)); int g = (int)(m->pvmax * tenuBonus(m, "baie")); if (g < 1) g = 1;
        m->pv += g; if (m->pv > m->pvmax) m->pv = m->pvmax; m->tenu[0] = 0;
        evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s mange sa %s et reprend des forces !", n, nb); }
    if (!strcmp(te, "remede") && m->etat) { char nb[40]; snprintf(nb, sizeof nb, "%s", tenuNom(m)); m->etat = 0; m->tenu[0] = 0;
        evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s utilise son %s : il est guéri !", n, nb); return; }
    if (tal == T_GUERISON && m->etat && rand() % 3 == 0) { m->etat = 0; evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s se soigne tout seul (Petit soin) !", n); return; }
    if (B.met && jnum(B.met, "degats", 0) > 0) {              /* la neige pique un peu, sauf les types « immunes » */
        int immun = 0; cJSON *t; Espece *e = &ESP[m->esp];
        cJSON_ArrayForEach(t, cJSON_GetObjectItem(B.met, "immunes")) for (int q = 0; q < e->ntypes; q++) if (cJSON_IsString(t) && !strcmp(t->valuestring, e->types[q])) immun = 1;
        if (!immun) { float f = (float)jnum(B.met, "degats", 0); int d = (int)(m->pvmax * clampf(f / 100, 0, .5f));     /* en % des PV, comme Animone 2D */ if (d < 1) d = 1; if (d > m->pv) d = m->pv; m->pv -= d;
            evAjout(EV_COUP, cote, 0, NULL); evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s est malmené par le temps.", n);
            if (m->pv == 0) { evAjout(EV_KO, cote, 0, NULL); evMsg("%s est K.O. !", n); return; } }
    }
    if (m->etat != ET_POISON && m->etat != ET_BRULURE) return;
    int d = m->pvmax / 16; if (d < 1) d = 1; if (d > m->pv) d = m->pv;
    m->pv -= d; evAjout(EV_COUP, cote, 0, NULL); evAjout(EV_PV, cote, m->pv, NULL);
    evMsg(m->etat == ET_POISON ? "%s souffre du poison." : "%s souffre de sa brûlure.", n);
    if (m->pv == 0) { evAjout(EV_KO, cote, 0, NULL); evMsg("%s est K.O. !", n); }
}
/* une attaque de « cote » : calcule tout de suite et met dans la file ce qu'il faut montrer (comme doAttack d'Animone 2D,
   sans les talents, objets tenus ni météo) ; renvoie 1 si l'adversaire est K.O. */
static int attaquer(int cote, int a) {
    Mon *m = bMon(cote), *cible = bMon(ADV(cote)); Attaque *at = &ATT[a]; char n1[64], n2[64];
    if (m->pv <= 0) return 0;
    if (!peutAgir(cote)) return m->pv <= 0;     /* K.O. dans sa confusion : l'autre n'attaque plus */
    evMsg("%s utilise %s !", bNom(cote, n1, sizeof n1), at->nom);
    int talA = talent(m), talD = talent(cible);
    if (rand() % 100 >= at->precision - (talD == T_EBLOUISSANT && at->puissance > 0 ? 12 : 0)) { evMsg("Mais ça rate !"); return 0; }
    if (at->puissance > 0 && talD == T_ABSORBE && !strcmp(at->type, "onde")) {          /* Absorbe-onde : l'eau le soigne */
        evAjout(EV_ATT, cote, typeIdx(at->type), at->id);
        if (cible->pv < cible->pvmax) { cible->pv += cible->pvmax / 4; if (cible->pv > cible->pvmax) cible->pv = cible->pvmax; evAjout(EV_PV, ADV(cote), cible->pv, NULL); }
        evMsg("%s absorbe l'eau : ça le soigne !", bNom(ADV(cote), n2, sizeof n2)); return 0;
    }
    evAjout(EV_ATT, cote, typeIdx(at->type), at->id);
    if (at->puissance > 0) {
        combatCharger();
        float atq = m->atq * facteur(B.mods[cote][0]) * (m->etat == ET_BRULURE ? 0.65f : 1.f) * (talA == T_COURAGE && m->pv * 3 <= m->pvmax ? 1.5f : 1.f) * tenuBonus(m, "attaque")
                    * (!B.pvp && cote == 0 ? platBonus(EP_FORCE) : 1.f)        /* un plat qui donne de la force (vie.h) */
                    * (B.eveilT > 0 && cote == 0 ? VIV.eveilBonus : 1.f);       /* l'Éveil du lien (vivant.json) */
        float def = cible->def * facteur(talA == T_PERCE && B.mods[ADV(cote)][1] > 0 ? 0 : B.mods[ADV(cote)][1]) * tenuBonus(cible, "defense")
                    * (!B.pvp && cote == 1 && ADV(cote) == 0 ? platBonus(EP_GARDE) : 1.f) * (B.eveilT > 0 && ADV(cote) == 0 ? VIV.eveilBonus : 1.f); if (def < 1) def = 1;
        Espece *ec = &ESP[cible->esp], *ea = &ESP[m->esp];
        float eff = efficacite(at->type, ec), stab = 1, mult = eff;
        for (int i = 0; i < ea->ntypes; i++) if (!strcmp(ea->types[i], at->type)) stab = talA == T_SPECIALISTE ? 1.8f : 1.5f;
        int critDe = talA == T_CHANCEUX ? 8 : 16; if (!strcmp(tenuEffet(m), "critique")) critDe /= 2;
        int crit = talD != T_SANGFROID && rand() % critDe == 0;
        { float mm = meteoMult(at->type); mult *= mm; if (talA == T_METEO && mm > 1) mult *= mm; }        /* la météo ; Adepte du temps */
        if (!strcmp(tenuEffet(m), "type") && !strcmp(jstr(objetDe(m->tenu), "type_bonus", ""), at->type)) mult *= tenuBonus(m, "type");   /* une amulette */
        if (talD == T_FOURRURE && (!strcmp(at->type, "flamme") || !strcmp(at->type, "givre"))) mult *= .5f;
        if (!B.pvp) mult *= cote == 1 ? DIFF[diffIdx()].recus : DIFF[diffIdx()].faits;                                   /* la difficulté */
        int d = (int)regleDegats(m->niv, at->puissance, atq, def, stab, mult, hasard(), crit);     /* regles.h */
        if (eff == 0) d = 0; else if (d < 1) d = 1;
        if (d > cible->pv) d = cible->pv;
        int robuste = talD == T_ROBUSTE && cible->pv == cible->pvmax && d >= cible->pv && cible->pv > 1;
        int tient = !robuste && cote == 1 && !B.pvp && d >= cible->pv && cible->pv > 1 && cible->ami >= 200 && rand() % 100 < 15;   /* l'amitié donne du courage */
        int ceint = !robuste && !tient && d >= cible->pv && cible->pv == cible->pvmax && cible->pv > 1 && !strcmp(tenuEffet(cible), "ceinture");
        if (robuste || tient || ceint) d = cible->pv - 1;
        cible->pv -= d;
        evAjout(EV_COUP, ADV(cote), eff > 1.5f || crit, NULL); evAjout(EV_PV, ADV(cote), cible->pv, NULL);
        bNom(ADV(cote), n2, sizeof n2);
        if (tient) evMsg("%s tient bon, par amitié pour toi !", n2);
        if (robuste) evMsg("%s tient bon grâce à son talent Robuste !", n2);
        if (ceint) { evMsg("%s tient bon grâce à sa %s !", n2, tenuNom(cible)); cible->tenu[0] = 0; }
        if (crit && d > 0) evMsg("Coup critique !");
        if (crit && talD == T_RANCUNIER && cible->pv > 0 && B.mods[ADV(cote)][0] < 4) { B.mods[ADV(cote)][0] += 2; if (B.mods[ADV(cote)][0] > 4) B.mods[ADV(cote)][0] = 4; evMsg("%s est en colère : son attaque monte beaucoup !", n2); }
        if (eff > 1.5f) evMsg("C'est super efficace !"); else if (eff == 0) evMsg("Ça n'a aucun effet…"); else if (eff < 0.75f) evMsg("Ce n'est pas très efficace…");
        if (talD == T_PIQUANT && d > 0 && m->pv > 0) {
            int pq = m->pvmax / 16; if (pq < 1) pq = 1; if (pq > m->pv) pq = m->pv; m->pv -= pq;
            evAjout(EV_COUP, cote, 0, NULL); evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s se pique sur %s !", bNom(cote, n1, sizeof n1), n2);
            if (m->pv == 0 && cible->pv > 0) { evAjout(EV_KO, cote, 0, NULL); evMsg("%s est K.O. !", n1); return 1; }
        }
        if (cible->etat == ET_GEL && !strcmp(at->type, "flamme") && cible->pv > 0) { cible->etat = 0; evAjout(EV_ETAT, ADV(cote), 0, NULL); evMsg("La chaleur fait dégeler %s !", bNom(ADV(cote), n2, sizeof n2)); }
        if (!strcmp(at->effet, "draine") && d > 0 && m->pv < m->pvmax) {
            m->pv += (d + 1) / 2; if (m->pv > m->pvmax) m->pv = m->pvmax;
            evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s récupère un peu d'énergie.", bNom(cote, n1, sizeof n1));
        }
        if (cible->pv == 0) { evAjout(EV_KO, ADV(cote), 0, NULL); evMsg("%s est K.O. !", bNom(ADV(cote), n2, sizeof n2)); return 1; }
    }
    const char *ef = at->effet;
    /* les forces : atq- def- vit- sur l'adversaire, atq+ def+ vit+ sur soi */
    if (ef[0] && (ef[3] == '-' || ef[3] == '+') && (!strncmp(ef, "atq", 3) || !strncmp(ef, "def", 3) || !strncmp(ef, "vit", 3))
        && (at->puissance <= 0 || rand() % 100 < at->chance)) {
        int st = ef[0] == 'a' ? 0 : ef[0] == 'd' ? 1 : 2, haut = ef[3] == '+', qui = haut ? cote : ADV(cote);
        static const char *nm[3] = {"L'attaque", "La défense", "La vitesse"};
        int *v = &B.mods[qui][st]; char wn[64]; bNom(qui, wn, sizeof wn);
        if ((haut && *v >= 4) || (!haut && *v <= -4)) evMsg("%s de %s ne peut plus %s.", nm[st], wn, haut ? "monter" : "baisser");
        else { *v += haut ? 1 : -1; evMsg("%s de %s %s !", nm[st], wn, haut ? "augmente" : "baisse"); }
    }
    /* les états */
    static const char *etats[6] = {"poison", "sommeil", "para", "brulure", "gel", "confusion"};
    static const char *verbe[6] = {"est empoisonné", "s'endort", "est paralysé", "est brûlé", "est gelé", "est tout confus"};
    for (int k = 0; k < 6; k++) if (!strcmp(ef, etats[k]) && rand() % 100 < at->chance * (talA == T_SEREIN ? 2 : 1)) {
        if (poserEtat(ADV(cote), ET_POISON + k)) { evAjout(EV_ETAT, ADV(cote), ET_POISON + k, NULL); evMsg("%s %s !", bNom(ADV(cote), n2, sizeof n2), verbe[k]); }
        else if (at->puissance <= 0) evMsg("Ça n'a aucun effet de plus.");
    }
    if (!strcmp(ef, "soin")) {
        if (m->pv >= m->pvmax) evMsg("%s est déjà en pleine forme.", bNom(cote, n1, sizeof n1));
        else { m->pv += m->pvmax / 2; if (m->pv > m->pvmax) m->pv = m->pvmax; evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s récupère des forces !", bNom(cote, n1, sizeof n1)); }
    }
    return 0;
}
static int attaqueSauvage(void) {
    Mon *s = &B.sauvage; int choix[4], n = 0;
    for (int i = 0; i < s->natt; i++) if (ATT[s->att[i]].puissance > 0 || hasard() < 0.3f) choix[n++] = s->att[i];
    int auHasard = n ? choix[rand() % n] : s->att[0];
    /* un dresseur choisit mieux, selon son style (vivant.json, comme foeChoix d'Animone 2D) */
    int malin = B.style == SY_FONCEUR || B.style == SY_CHAMPION ? 100 : B.style == SY_RUSE ? 85 : 70;
    if (!B.dresseur || B.pvp || rand() % 100 >= malin) return auHasard;
    Mon *m = bMon(B.coop ? B.cible : 0); int best = auHasard; float bestSc = -1;
    for (int i = 0; i < s->natt; i++) {
        int a = s->att[i]; Attaque *at = &ATT[a]; const char *fx = at->effet;
        float sc = at->puissance * at->precision / 100.f * efficacite(at->type, &ESP[m->esp]) * meteoMult(at->type);
        if (at->puissance <= 0) {
            int etatFx = !strcmp(fx, "poison") || !strcmp(fx, "sommeil") || !strcmp(fx, "para") || !strcmp(fx, "brulure") || !strcmp(fx, "gel") || !strcmp(fx, "confusion");
            int monte = !strcmp(fx, "atq+") || !strcmp(fx, "def+") || !strcmp(fx, "vit+");
            sc = B.style == SY_FONCEUR ? 0 : B.style == SY_RUSE && !m->etat && etatFx ? 400 : B.style == SY_PRUDENT && (monte || !strcmp(fx, "soin")) ? 60 : 12;
            if (etatFx && !m->etat && m->pv * 2 > m->pvmax && sc < 70) sc = 70;
            if (!strcmp(fx, "soin")) sc = s->pv * 3 < s->pvmax ? 300 : 0;
        }
        if (sc > bestSc) { bestSc = sc; best = a; }
    }
    return best;
}
/* un dresseur prudent (ou un champion) se soigne une fois quand ça va mal (1 : son tour est passé) */
static int dresseurSoin(void) {
    if (!B.dresseur || B.pvp || B.soinFait || (B.style != SY_PRUDENT && B.style != SY_CHAMPION && !DIFF[diffIdx()].soinsDresseur) || B.sauvage.pv * 10 > B.sauvage.pvmax * 3 || B.sauvage.pv <= 0) return 0;
    B.soinFait = 1; B.sauvage.pv += B.sauvage.pvmax / 2; if (B.sauvage.pv > B.sauvage.pvmax) B.sauvage.pv = B.sauvage.pvmax;
    if (B.dresseur && B.iadv < B.nadv) B.adv[B.iadv].pv = B.sauvage.pv;
    evAjout(EV_PV, 1, B.sauvage.pv, NULL); evMsg("%s soigne %s avec une potion !", B.nomDr, ESP[B.sauvage.esp].nom); return 1;
}
/* un niveau de plus : les attaques de ce niveau (une 5e : EV_APPREND, le joueur choisit laquelle oublier) */
static void monterNiveau(int qui, int enCombat) {
    Mon *m = &P.equipe[qui]; Espece *e = &ESP[m->esp];
    m->niv++; calculerStats(m); amiGain(m, 2);
    if (enCombat && qui == B.moi) evAjout(EV_PV, 0, m->pv, NULL);
    evMsg("%s monte au niveau %d !", m->surnom, m->niv);
    for (int i = 0; i < e->natt; i++) if (e->att[i].niveau == m->niv) {
        int a = e->att[i].att, connu = 0; for (int k = 0; k < m->natt; k++) if (m->att[k] == a) connu = 1;
        if (connu) continue;
        if (m->natt < 4) { m->att[m->natt++] = a; evMsg("%s apprend %s !", m->surnom, ATT[a].nom); }
        else { evMsg("%s veut apprendre %s, mais connaît déjà 4 attaques.", m->surnom, ATT[a].nom); Ev *v = evAjout(EV_APPREND, 0, a, NULL); snprintf(v->txt, sizeof v->txt, "%d", qui); }
    }
}
static void gagnerXP(void) {
    Mon *m = &P.equipe[B.moi]; char b[64];
    combatCharger();
    if (m->niv >= diffPlafond()) { evMsg("%s a atteint le niveau maximum du mode Défi pour l'instant (gagne des badges !).", m->surnom); return; }
    int gain = regleXpGagnee(ESP[B.sauvage.esp].xp, B.sauvage.niv, m->niv, DIFF[diffIdx()].xp * tenuBonus(m, "xp") * platBonus(EP_XP) * feteMult("xp"), 1);   /* fetes.h : la fête, le calendrier */   /* regles.h ; difficulté, Lunettes de Savant */
    m->xp += gain; evMsg("%s gagne %d points d'expérience.", bNom(0, b, sizeof b), gain);
    while (m->niv < 100 && m->niv < diffPlafond() && m->xp >= xpPourNiveau(m->niv + 1)) monterNiveau(B.moi, 1);
}
static void fermeGraineCombat(void);     /* ferme.h : un sauvage laisse parfois une graine rare */
static void apresKO(void) {
    if (B.pvp) { pvpApresKO(); return; }
    if (B.duo) { duoApresKO(); return; }     /* à deux sur la même console (multi.h) */
    if (B.sauvage.pv <= 0) {
        gagnerXP(); if (!B.dresseur) fermeGraineCombat();
        if (B.dresseur && B.iadv + 1 < B.nadv) {      /* le dresseur envoie l'Animone suivant */
            B.iadv++; evMsg("%s envoie %s !", B.nomDr, ESP[B.adv[B.iadv].esp].nom); evAjout(EV_ENVOI, 1, B.iadv, NULL);
            if (talent(&B.adv[B.iadv]) == T_INTIMIDANT && P.equipe[B.moi].pv > 0) { char b[64]; evAjout(EV_INTIM, 0, 0, NULL); evMsg("%s intimide %s : son attaque baisse !", ESP[B.adv[B.iadv].esp].nom, bNom(0, b, sizeof b)); }
            if (P.equipe[B.moi].pv <= 0) { if (premierDebout() >= 0) evAjout(EV_CHOISIR, 0, 0, NULL); else { evMsg("Tu n'as plus d'Animone en forme…"); evMsg("Tu cours te reposer à Bourg-Trèfle."); evAjout(EV_FIN, 0, 2, NULL); } }
            return;
        }
        P.victoires++; missionEvent(MI_VAINCRE, "", 1); q3Fait(B.dresseur ? "dresseur" : "vaincre", &B.sauvage);     /* les missions et les médailles (succes.h) */
        if (B.dresseur) { evMsg("Tu as battu %s !", B.nomDr); int g = (int)(B.argent * DIFF[diffIdx()].argent * platBonus(EP_ARGENT) * feteMult("argent")); if (g > 0) { P.argent += g; evMsg("Tu gagnes %d pièces.", g); } }
        evAjout(EV_FIN, 0, 1, NULL); return;
    }
    if (P.equipe[B.moi].pv <= 0) {
        if (premierDebout() >= 0) { evAjout(EV_CHOISIR, 0, 0, NULL); return; }
        evMsg("Tu n'as plus d'Animone en forme…"); evMsg("Tu cours te reposer à Bourg-Trèfle."); evAjout(EV_FIN, 0, 2, NULL);
    }
}
/* un tour : l'action du joueur (attaque a, ou -1 si son action est déjà dans la file), puis l'Animone sauvage */
static int agir(int cote, int a) { if (cote == 1 && dresseurSoin()) return 0; return attaquer(cote, a); }   /* un dresseur prudent se soigne au lieu d'attaquer */
static void tour(int a) {
    B.nev = B.iev = 0; B.tev = 0; B.tours++;
    int as = attaqueSauvage();
    if (a >= 0) {     /* qui joue en premier : la priorité de l'attaque d'abord, puis la vitesse (la paralysie la divise par deux) */
        float v0 = vitesse(0), v1 = vitesse(1);     /* Vif, Plume Vive */
        int p0 = ATT[a].prio, p1 = ATT[as].prio;
        int premier = p0 != p1 ? (p0 > p1 ? 0 : 1) : v0 > v1 || (v0 == v1 && rand() % 2) ? 0 : 1;
        if (!agir(premier, premier ? as : a)) agir(!premier, premier ? a : as);
    } else agir(1, as);
    renfortTour();                                   /* l'Animone d'un ami venu en renfort (multi.h) */
    if (B.sauvage.pv > 0 && bMon(0)->pv > 0) { finDeTour(0); finDeTour(1); }
    if (B.eveilT > 0 && --B.eveilT == 0) evMsg("L'Éveil du lien s'apaise.");
    if (legFuite()) { B.etat = B_SUITE; return; }            /* le Légendaire errant ne reste pas (vivant.h) */
    apresKO();
    B.etat = B_SUITE;
}
/* ---- le monde vivant en combat (vivant.json, comme Animone 2D) ---- */
/* l'Éveil du lien : une fois par combat, quand on est inséparables ; une attaque de lien, et plus fort pendant quelques tours */
static int attaqueLien(const Mon *m) {
    if (NATT >= MAX_ATT) return m->att[0];
    Attaque *a = &ATT[MAX_ATT - 1]; memset(a, 0, sizeof *a);          /* une place réservée au bout du tableau des attaques */
    snprintf(a->id, sizeof a->id, "lien"); snprintf(a->nom, sizeof a->nom, "Élan du lien"); snprintf(a->desc, sizeof a->desc, "Toute la force de votre amitié.");
    snprintf(a->type, sizeof a->type, "%s", ESP[m->esp].ntypes ? ESP[m->esp].types[0] : "normal"); snprintf(a->anim, sizeof a->anim, "lumiere");
    a->puissance = VIV.eveilPuis; a->precision = 100; a->prio = 1;
    return MAX_ATT - 1;
}
static int eveilPossible(void) {
    vivantCharger(); if (!VIV.eveilActif || B.pvp || B.coop || B.eveilFait || B.issue) return 0;
    Mon *m = &P.equipe[B.moi]; return m->pv > 0 && m->ami >= VIV.eveilAmi;
}
static void actEveil(void) {
    Mon *m = &P.equipe[B.moi]; char n[64];
    B.eveilFait = 1; B.eveilT = VIV.eveilTours + 1;
    int a = attaqueLien(m);
    tour(a);
    /* le message d'abord : on insère en tête de la file */
    if (B.nev < 48) { memmove(B.ev + 1, B.ev, sizeof(Ev) * (size_t)B.nev); B.nev++; memset(&B.ev[0], 0, sizeof B.ev[0]); B.ev[0].type = EV_MSG;
        snprintf(B.ev[0].txt, sizeof B.ev[0].txt, "%s et toi ne faites plus qu'un : l'Éveil du lien !", bNom(0, n, sizeof n)); }
}
/* apprivoiser : un Animone sauvage qu'on approche doucement (avec sa friandise préférée, c'est plus facile) */
static int apprivoisable(void) { vivantCharger(); return VIV.apActif && !B.pvp && !B.coop && !B.dresseur && !B.gardien && !B.geant && !B.leg && !B.issue; }
static int seulementApprivoise(int e) { vivantCharger(); if (e < 0) return 0; for (int k = 0; k < VIV.nseul; k++) if (!strcmp(VIV.seul[k], ESP[e].id)) return 1; return 0; }
static const char *goutDe(const Mon *m) {
    for (int k = 0; k < VIV.ngout; k++) if (!strcmp(VIV.gout[k].esp, ESP[m->esp].id)) return VIV.gout[k].obj;
    for (int q = 0; q < ESP[m->esp].ntypes; q++) { int t = typeIdx(ESP[m->esp].types[q]); if (t >= 0 && t < MAX_TYPES && VIV.goutType[t][0]) return VIV.goutType[t]; }
    return NULL;
}
static void actApprocher(void) {
    B.nev = B.iev = 0; B.tev = 0;
    Mon *m = &P.equipe[B.moi], *f = &B.sauvage; const char *g = goutDe(f); int gain; const char *fn = ESP[f->esp].nom;
    if (g && sacCompte(g) > 0) { sacAjouter(g, -1); gain = 45; evMsg("Tu tends %s à %s... C'est son préféré !", jstr(objetDe(g), "nom", g), fn); }
    else { const char *fr = NULL; for (int i = 0; i < P.nsac && !fr; i++) if (!strcmp(jstr(objetDe(P.sac[i].id), "type", ""), "friandise")) fr = P.sac[i].id;
        if (fr) { char id[32]; snprintf(id, sizeof id, "%s", fr); evMsg("Tu tends %s à %s. Il renifle, intéressé.", jstr(objetDe(id), "nom", id), fn); sacAjouter(id, -1); gain = 25; }
        else { gain = 12; evMsg("Tu t'approches doucement de %s, la main tendue...", fn); } }
    if (carAime(m->car, AI_CALIN)) gain += 5;
    gain = gain * (80 + rand() % 41) / 100; B.conf += gain;
    int pct = B.conf * 100 / (VIV.apMax > 0 ? VIV.apMax : 100); if (pct > 100) pct = 100;
    if (B.conf >= VIV.apMax) {
        evMsg("%s vient se blottir contre toi : il te fait confiance !", fn);
        if (f->ami < VIV.apAmi) f->ami = VIV.apAmi;
        evMsg(P.n < 6 ? "%s rejoint ton équipe." : "Ton équipe est complète : %s part dans la réserve.", fn);
        evAjout(EV_FIN, 0, 4, NULL); B.etat = B_SUITE; return;
    }
    evMsg(pct >= 70 ? "%s n'a presque plus peur (confiance %d %%)." : pct >= 35 ? "%s hésite... (confiance %d %%)" : "%s reste méfiant (confiance %d %%).", fn, pct);
    if (rand() % 100 < 40) {
        evMsg("%s se défend !", fn);
        int n0 = B.nev; Ev copie[48]; memcpy(copie, B.ev, sizeof copie);
        tour(-1);
        memmove(B.ev + n0, B.ev, sizeof(Ev) * B.nev); memcpy(B.ev, copie, sizeof(Ev) * n0); B.nev += n0; if (B.nev > 48) B.nev = 48;
    } else evMsg("%s te regarde sans bouger.", fn);
    B.etat = B_SUITE;
}
/* les boutons en plus, au-dessus des 4 cases : l'Éveil du lien (4), Approcher (5) */
static int menuPlus(int *ids) { int n = 0; if (eveilPossible()) ids[n++] = 4; if (apprivoisable()) ids[n++] = 5; if (n < 2 && renfortPossible()) ids[n++] = 6; return n; }
/* ---- le sac en combat (demande de steve, 2026-12-17 ; comme Animone 2D) : deux poches, les Bulles et les soins ---- */
/* applique un objet de soin ou de rappel (règles d'Animone 2D, useHeal) ; 0 s'il ne sert à rien ; b : ce qu'on en dit */
static int soinAppliquer(const char *id, Mon *m, char *b, size_t cap) {
    cJSON *o = objetDe(id); int pv = (int)jnum(o, "pv", 0), soigne = cJSON_IsTrue(cJSON_GetObjectItem(o, "soigne")), etat = 0, avant = m->pv;
    if (!strcmp(jstr(o, "type", ""), "rappel")) {
        if (m->pv > 0) { snprintf(b, cap, "%s n'est pas K.O.", m->surnom); return 0; }
        m->pv = m->pvmax * (pv > 0 ? pv : 50) / 100; if (m->pv < 1) m->pv = 1; m->etat = 0;
        snprintf(b, cap, "%s revient à lui !", m->surnom); return 1;
    }
    if (m->pv <= 0) { snprintf(b, cap, "%s est K.O. : il lui faut un objet qui relève.", m->surnom); return 0; }
    if (soigne && m->etat) { m->etat = 0; etat = 1; }
    if ((!soigne || pv) && m->pv < m->pvmax) { m->pv = pv > 0 ? m->pv + pv : m->pvmax; if (m->pv > m->pvmax) m->pv = m->pvmax; }
    if (m->pv > avant) snprintf(b, cap, etat ? "%s récupère %d PV et se sent mieux !" : "%s récupère %d PV !", m->surnom, m->pv - avant);
    else if (etat) snprintf(b, cap, "%s se sent beaucoup mieux !", m->surnom);
    else { snprintf(b, cap, "%s n'en a pas besoin.", m->surnom); return 0; }
    return 1;
}
static struct { int poche, sel[2], haut, qui; char msg[120]; float msgT; } SACC;      /* poche : 0 les Bulles, 1 les soins ; le choix est gardé d'un combat à l'autre */
#define SACC_VUES 6
/* les objets de cette poche : -1 = la Bulle simple (P.bulles), sinon la place dans P.sac */
static int saccListe(int poche, int *l) {
    int n = 0; if (!poche && P.bulles > 0) l[n++] = -1;
    for (int i = 0; i < P.nsac; i++) { const char *t = jstr(objetDe(P.sac[i].id), "type", "");
        if (poche ? !strcmp(t, "soin") || !strcmp(t, "rappel") : !strcmp(t, "capture")) l[n++] = i; }
    return n;
}
static const char *saccId(int i) { return i < 0 ? "bulle" : P.sac[i].id; }
/* la force d'une Bulle contre l'Animone d'en face (bulleBonus d'Animone 2D) : un type, la nuit, la pluie, le premier tour… */
static float bulleBonus(const char *id) {
    cJSON *o = objetDe(id); float b = (float)jnum(o, "bonus", 1), f = (float)jnum(o, "bonus_type", 1); Espece *e = &ESP[B.sauvage.esp];
    const char *t = jstr(o, "type_bonus", ""), *c = jstr(o, "condition", "");
    if (t[0]) for (int k = 0; k < e->ntypes; k++) if (!strcmp(e->types[k], t)) return f;
    if (cJSON_IsTrue(cJSON_GetObjectItem(o, "nuit")) && estNuit()) return f;
    if (!strcmp(c, "pluie") && (strstr(C.meteo, "pluie") || strstr(C.meteo, "orage"))) return f;
    if (!strcmp(c, "rapide") && B.tours <= 0) return f;
    if (!strcmp(c, "sombre") && (C.sombre || estNuit())) return f;
    if (!strcmp(c, "niveau")) { int n = P.equipe[B.moi].niv; if (n >= B.sauvage.niv * 2) return f; if (n > B.sauvage.niv) return (b + f) / 2; }
    return b;
}
/* pourquoi on ne peut pas lancer de Bulle ici (NULL : on peut) */
static const char *bulleRefus(void) {
    static char b[160];
    if (B.pvp) return "Pas de Bulle contre l'Animone d'un autre joueur !";
    if (B.dresseur) return "On n'attrape pas l'Animone d'un dresseur !";
    if (B.geant) return "Le géant du raid ne veut pas entrer dans une Bulle !";
    if (seulementApprivoise(B.sauvage.esp)) { snprintf(b, sizeof b, "%s ne veut pas entrer dans une Bulle... Essaie plutôt de l'approcher doucement !", ESP[B.sauvage.esp].nom); return b; }
    if (P.n >= 6 && P.nres >= MAX_RESERVE) return "Ton équipe et ta réserve sont pleines : pas de place pour un autre Animone.";
    return NULL;
}
static void sacOuvrirCombat(void) {
    int l[MAX_SAC + 1]; B.etat = B_SAC; SACC.msgT = 0; SACC.haut = 0;
    if (bulleRefus()) SACC.poche = 1; else if (saccListe(0, l)) SACC.poche = 0;      /* contre un dresseur : les soins tout de suite */
}
static void saccDire(const char *t) { snprintf(SACC.msg, sizeof SACC.msg, "%s", t); SACC.msgT = 2.2f; }
/* le soin choisi (B.sacObj, B.sacQui) : appliqué, et raconté dans la file */
static void sacSoigner(void) {
    char id[32], b[160]; snprintf(id, sizeof id, "%s", B.sacObj); B.sacObj[0] = 0;
    Mon *m = &P.equipe[B.sacQui]; if (sacCompte(id) <= 0 || !soinAppliquer(id, m, b, sizeof b)) return;
    sacAjouter(id, -1); evMsg("Tu donnes %s à %s.", jstr(objetDe(id), "nom", id), m->surnom);
    if (B.sacQui == B.moi) evAjout(EV_PV, 0, m->pv, NULL);
    evMsg("%s", b);
}
static void sacUtiliserCombat(const char *id, int qui) {
    snprintf(B.sacObj, sizeof B.sacObj, "%s", id); B.sacQui = qui;
    if (B.duo) { duoChoisir(-2); return; }           /* à deux sur la même console : le joueur 2 choisit, puis le tour se joue (coopTour) */
    B.nev = B.iev = 0; B.tev = 0; sacSoigner();
    int n0 = B.nev; Ev copie[48]; memcpy(copie, B.ev, sizeof copie);
    tour(-1);                                        /* l'adversaire joue */
    if (B.nev > 48 - n0) B.nev = 48 - n0;
    memmove(B.ev + n0, B.ev, sizeof(Ev) * B.nev); memcpy(B.ev, copie, sizeof(Ev) * n0); B.nev += n0;
    B.etat = B_SUITE;
}
static void lancerBulle(const char *quelle) {
    char bid[32]; snprintf(bid, sizeof bid, "%s", quelle); cJSON *bo = objetDe(bid);
    B.nev = B.iev = 0; B.tev = 0;
    if (P.n >= 6 && P.nres >= MAX_RESERVE) { evMsg("Ton équipe et ta réserve sont pleines : pas de place pour un autre Animone."); B.etat = B_SUITE; return; }
    sacAjouter(bid, -1); { const char *co = jstr(bo, "couleur", ""); B.bulleCoul = !strcmp(bid, "super-bulle") ? v3(.62f, .78f, 1.25f) : co[0] ? vadd(vmul(couleurHex(co), .85f), v3(.25f, .25f, .25f)) : v3(1, 1, 1); }
    evMsg("Tu lances une %s !", jstr(bo, "nom", "Bulle")); evAjout(EV_BULLE, 1, 0, NULL);
    Mon *s = &B.sauvage;
    float p = clampf(regleCapture(s->pv, s->pvmax, ESP[s->esp].capture, bulleBonus(bid)), 0.03f, 1);   /* regles.h ; la force de la Bulle : bulleBonus */
    if (B.leg) p = clampf(p * LG.capture, 0.01f, 1);       /* le Légendaire errant se laisse moins faire */
    int ok = hasard() < p, sec = ok ? 3 : rand() % 3;
    for (int i = 0; i < sec; i++) evAjout(EV_SECOUE, 1, i, NULL);
    if (ok) {
        evAjout(EV_PRIS, 1, 0, NULL); evMsg("Bravo ! %s est attrapé !", ESP[s->esp].nom);
        if (!strcmp(jstr(bo, "condition", ""), "luxe")) { s->ami += 60; if (s->ami > 255) s->ami = 255; evMsg("Il se sent tout de suite bien avec toi (Bulle Luxe)."); }
        if (!strcmp(jstr(bo, "condition", ""), "soin")) { s->pv = s->pvmax; s->etat = 0; evMsg("La Bulle Soin le remet en pleine forme."); }
        evMsg(P.n < 6 ? "%s rejoint ton équipe." : "Ton équipe est complète : %s part dans la réserve.", ESP[s->esp].nom); evAjout(EV_FIN, 0, 4, NULL);
    } else {
        evAjout(EV_RATE, 1, 0, NULL); evMsg("Oh non ! Il s'est échappé de la Bulle !");
        int n0 = B.nev; Ev copie[48]; memcpy(copie, B.ev, sizeof copie);
        tour(-1);                                     /* l'Animone sauvage attaque */
        memmove(B.ev + n0, B.ev, sizeof(Ev) * B.nev); memcpy(B.ev, copie, sizeof(Ev) * n0); B.nev += n0;
        if (B.nev > 48) B.nev = 48;
    }
    B.etat = B_SUITE;
}
static void changerPour(int i, int force) {
    char a[64], b[64];
    B.nev = B.iev = 0; B.tev = 0;
    if (!force) evMsg("Reviens, %s !", bNom(0, a, sizeof a));
    evAjout(EV_CHANGE, 0, i, NULL); evMsg("Vas-y, %s !", P.equipe[i].surnom);
    if (talent(&P.equipe[i]) == T_INTIMIDANT) { char c[64]; evAjout(EV_INTIM, 1, 0, NULL); evMsg("%s intimide %s : son attaque baisse !", P.equipe[i].surnom, bNom(1, c, sizeof c)); }
    (void)b;
    if (!force) {
        int n0 = B.nev; Ev copie[48]; memcpy(copie, B.ev, sizeof copie);
        int moiAvant = B.moi; B.moi = i;            /* l'attaque sauvage vise le nouveau */
        tour(-1);
        B.moi = moiAvant;
        memmove(B.ev + n0, B.ev, sizeof(Ev) * B.nev); memcpy(B.ev, copie, sizeof(Ev) * n0); B.nev += n0;
        if (B.nev > 48) B.nev = 48;
    }
    B.etat = B_SUITE;
}
static void evoChercher(void); static int evoLancer(void);
static const char *duelPremiereCapture(const char *esp);   /* duel.h : la carte offerte à la première capture */
static void combatFinir(void) {
    if (B.pvp && !B.coop) { pvpFinir(); return; }
    duoApresCombat();                   /* à deux sur la même console : le joueur 2 reprend son Animone (multi.h) */
    B.rf = 0;
    if (B.coop) coopFinir();            /* à deux contre un : pièces, expérience, drapeaux ; puis comme un combat seul */
    if (B.issue == 4) { Mon m = B.sauvage; snprintf(m.surnom, sizeof m.surnom, "%s", ESP[m.esp].nom); int neuf = !P.attrapes[m.esp];
        if (accueillir(&m)) P.attrapes[m.esp] = 1; missionAttraper(m.esp); if (m.variante) compter("variantes", 1); q3Fait("attraper", &m);
        if (neuf) { const char *cd = duelPremiereCapture(ESP[m.esp].id); if (cd) { char b[120]; snprintf(b, sizeof b, "Une carte pour ta collection : %s !", cd); infoBreve(b); } } }   /* duel.h */
    if (B.issue == 2) {
        soignerEquipe();
        cJSON *d = cJSON_GetObjectItem(JEU, "depart");
        mondeEntrer(jstr(d, "carte", "bourg-trefle"), 0, 0);
        if (C.aDepart) { M.x = C.departX; M.z = C.departZ; M.caseX = (int)M.x; M.caseZ = (int)M.z; M.suiv = v3(M.x, 0, M.z + .8f); }
    }
    if (!B.pvp) vivantApresCombat(B.issue);      /* les victoires, les rubans, le carnet du nouveau (vivant.h) */
    if (B.issue == 1 || B.issue == 4) {           /* une victoire, ça rapproche ; Ramasseur trouve parfois une baie */
        for (int i = 0; i < P.n; i++) { Mon *m = &P.equipe[i]; if (m->pv <= 0) continue;
            amiGain(m, i == B.moi ? 4 : 1);
            if (talent(m) == T_RAMASSEUR && rand() % 100 < 15) { sacAjouter("baie-douce", 1); char b[90]; snprintf(b, sizeof b, "%s a trouvé une Baie Douce !", m->surnom); infoBreve(b); } }
        evoChercher();
    }
    ETAT = E_MONDE; M.pasSansRencontre = 3; M.fondu = 1;
    if (B.apres) { void (*f)(int) = B.apres; B.apres = NULL; f(B.issue); }
    evoLancer();
    P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder();
}

/* le sac tient toujours en entier à l'écran, même avec l'interface agrandie (au doigt) : sa propre échelle, 720 de haut */
static float saccEch(void) { float e = fminf(ECR_H / 720.f, ECR_L / 1280.f); return ECH < e ? ECH : e; }
static void saccCadre(float *x, float *y, float *w, float *h) { float e = saccEch(); *w = 640 * e; *h = 60 * e; *x = ECR_L / 2 - *w / 2; *y = 150 * e; }
static void saccRetourZone(float *x, float *y, float *w, float *h) { float e = saccEch(); *w = 150 * e; *h = 50 * e; *x = ECR_L / 2 - 330 * e; *y = 32 * e; }      /* le bouton Retour, en haut à gauche de la fenêtre */
static int saccRetour(void) { float x, y, w, h; saccRetourZone(&x, &y, &w, &h); return IN.b || IN.menu || touche(x, y, w, h); }
static GLuint icone(int e);      /* menus.h : la petite image d'un Animone */
static void saccRetourDessiner(void) { float x, y, w, h, e = saccEch(); saccRetourZone(&x, &y, &w, &h); rectR(x, y, w, h, 14 * e, C4(0xe6d8c0, 1)); texteC(TACTILE ? "Retour" : "B  Retour", x + w / 2, y + 11 * e, 22 * e, C4(0x5a3a1c, 1)); }
/* ---- chaque image ---- */
static float MSG_DUREE = 1.6f;
static void optionsSauver(void);
static void combatMaj(float dt) {
    if (IN.rb && B.etat != B_SAC && B.etat != B_SACQUI && B.etat != B_RENFORT) { OPT.rapide = !OPT.rapide; optionsSauver(); sfx_move(); }      /* R : combats rapides, comme Animone 2D */
    if (OPT.rapide) dt *= 2;           /* Options : combats rapides (x2) : textes, barres de vie, animations */
    B.t += dt; B.intro += dt;
    if (!B.duoVu) { B.duoVu = 1; if (B.duoPart[0]) combatEnDuo(B.duoPart); else duoCombat(); }    /* le joueur 2 (à deux sur la même console) entre en jeu (multi.h) */
    if (B.etat == B_RENFORT) { renfortMaj(); return; }
    if (B.etat == B_DUO) duoEntreesCombat();
    if (B.tremble > 0) B.tremble -= dt;
    if (B.rateT > 0) { B.rateT += dt; if (B.rateT > 0.6f) B.rateT = 0; }
    for (int k = 0; k < 6; k++) if (B.nums[k].t > 0) { B.nums[k].t += dt; if (B.nums[k].t > 1.3f) B.nums[k].t = 0; }
    for (int k = 0; k < 3; k++) B.pvAff[k] += (B.pvCible[k] - B.pvAff[k]) * clampf(dt * 4, 0, 1);
    if (B.attT > 0) B.attT -= dt;
    /* les animations : celle du coup reçu au milieu de l'attaque ; « attente » quand une animation est finie */
    if (B.attT > 0 && ATT_U >= 0.5f && !B.coupJoue && B.attPuis > 0) {
        B.coupJoue = 1; int c = B.attCote == 1 ? B.attCible : 1, fort = B.attPuis >= 85 && modeleAnimIdx(bModele(c), "coup-fort") >= 0;
        lecteurRelancer(&B.lect[c], bModele(c), fort ? "coup-fort" : "coup-recu");
        const RecetteFx *re = recettePour(B.attAtt); int lourd = re && (re->impact == IM_EXPLOSION || re->impact == IM_ECRASE || re->impact == IM_ONDES || re->impact == IM_MARTEAU || re->impact == IM_VOLCAN || re->impact == IM_FOUDRE);
        if (fort || lourd) B.tremble = fmaxf(B.tremble, .12f + B.attPuis * .0014f);          /* l'écran tremble avec la grosse attaque */
    }
    for (int k = 0; k < (B.coop || B.rf ? 3 : 2); k++) {
        lecteurAvancer(&B.lect[k], dt);
        if (B.attT > 0 && k == B.attCote && B.attGeste >= 0 && B.lect[k].anim >= 0 && !strcmp(lecteurNom(&B.lect[k], bModele(k)), GESTES3D[B.attGeste].anim))
            B.lect[k].t = ATT_U * bModele(k)->anims[B.lect[k].anim].duree;                  /* le geste est calé sur l'effet */
        if (lecteurFini(&B.lect[k], bModele(k)) && strcmp(lecteurNom(&B.lect[k], bModele(k)), "ko")) lecteurJouer(&B.lect[k], bModele(k), "attente");
    }
    if (B.etat == B_INTRO || B.etat == B_SUITE) {
        if (B.iev >= B.nev) {
            if (B.pvp) pvpFinEvenements();          /* en ligne : l'état final du tour (calculé chez l'autre) */
            if (B.etat == B_INTRO || !B.issue) { B.etat = B_MENU; B.sel = 0; B.nev = B.iev = 0; }
            return;
        }
        Ev *e = &B.ev[B.iev]; B.tev += dt;
        float duree = e->type == EV_MSG ? MSG_DUREE : e->type == EV_ATT ? (B.tev < dt * 1.5f ? 9 : B.attD) : e->type == EV_COUP || e->type == EV_ETAT ? 0 : e->type == EV_PV ? 0.5f : e->type == EV_KO ? 0.7f :
                      e->type == EV_BULLE ? 0.9f : e->type == EV_SECOUE ? 0.7f : e->type == EV_PRIS || e->type == EV_RATE ? 0.5f : e->type == EV_ENVOI ? 0.6f : 0;
        if (B.tev < dt * 1.5f) {   /* le début de l'événement */
            combatSon(e);             /* les bruitages d'Animone 2D (sons3d.h) */
            if (e->type == EV_CIBLE) B.attCible = e->cote;
            if (e->type == EV_RFFIN) { B.rf = 0; B.allie.pv = 0; }
            if (e->type == EV_ALLIE) { memset(B.nums, 0, sizeof B.nums); B.iallie = e->val; B.allie = B.allies[e->val]; B.pvAff[2] = B.pvCible[2] = (float)B.allie.pv;
                                       memset(B.mods[2], 0, sizeof B.mods[2]); B.koT[2] = 0; lecteurRelancer(&B.lect[2], bModele(2), "sortie-bulle"); }
            if (e->type == EV_ATT) {
                if (e->cote != 1) B.attCible = 1;
                B.attCote = e->cote; B.attType = e->val; B.coupJoue = 0;
                int a = attIdx(e->txt); Modele *mo = bModele(e->cote);
                B.attAtt = a; B.attGeste = gesteAttaque(a, mo->famille); B.attT = B.attD = GESTES3D[B.attGeste].duree;
                lecteurRelancer(&B.lect[e->cote], mo, modeleAnimIdx(mo, GESTES3D[B.attGeste].anim) >= 0 ? GESTES3D[B.attGeste].anim : a >= 0 ? animAttaque(&ATT[a]) : "attaque-physique");
                snprintf(B.attFx, sizeof B.attFx, "%s", a >= 0 ? effetPour(&ATT[a]) : "coup"); B.attPuis = a >= 0 ? ATT[a].puissance : 0;
            }
            if (e->type == EV_PV) {      /* un chiffre qui monte : les dégâts (rouge) ou les PV rendus (vert) */
                int dv = e->val - (int)(B.pvCible[e->cote] + .5f);
                if (dv) { for (int k = 5; k > 0; k--) B.nums[k] = B.nums[k - 1]; B.nums[0].val = dv; B.nums[0].cote = e->cote; B.nums[0].t = 0.001f; }
                B.pvCible[e->cote] = (float)e->val;
            }
            if (e->type == EV_COUP && e->val) B.tremble = 0.35f;
            if (e->type == EV_COUP && !e->val && B.attT <= 0) lecteurRelancer(&B.lect[e->cote], bModele(e->cote), "coup-recu");
            if (e->type == EV_KO) { B.koT[e->cote] = 0.001f; lecteurRelancer(&B.lect[e->cote], bModele(e->cote), "ko"); }
            if (e->type == EV_BULLE) { B.bulleVisible = 1; B.bulleT = 0; }
            if (e->type == EV_RATE) { B.bulleVisible = 0; B.pris = 0; B.rateT = 0.001f; lecteurRelancer(&B.lect[1], bModele(1), "entree-combat"); }
            if (e->type == EV_PRIS) B.pris = 2;
            if (e->type == EV_CHANGE) { memset(B.nums, 0, sizeof B.nums); B.moi = e->val; B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; memset(B.mods[0], 0, sizeof B.mods[0]); B.koT[0] = 0; lecteurRelancer(&B.lect[0], bModele(0), "sortie-bulle"); }
            if (e->type == EV_ENVOI) { memset(B.nums, 0, sizeof B.nums); B.sauvage = B.adv[e->val]; P.vus[B.sauvage.esp] = 1; B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv;
                                       memset(B.mods[1], 0, sizeof B.mods[1]); B.koT[1] = 0; lecteurRelancer(&B.lect[1], bModele(1), "entree-combat"); }
            if (e->type == EV_CHOISIR) { B.etat = B_EQUIPE; B.selEq = premierDebout(); B.iev++; B.tev = 0; return; }
            if (e->type == EV_INTIM && !B.pvp && B.mods[e->cote][0] > -4) B.mods[e->cote][0]--;   /* (en ligne : déjà compté au calcul) */
            if (e->type == EV_APPREND) { B.appQui = atoi(e->txt); B.appAtt = e->val; B.etat = B_OUBLIER; B.sel = 0; B.iev++; B.tev = 0; return; }
            if (e->type == EV_FIN) { B.issue = e->val; }
        }
        if (e->type == EV_BULLE) B.bulleT += dt;
        if (e->type == EV_SECOUE) B.secoue = B.tev;
        if (e->type == EV_FIN) { B.etat = B_FIN; B.tev = 0; return; }
        if (B.tev >= duree || (e->type == EV_MSG && (IN.a || IN.tap) && B.tev > 0.15f)) { B.iev++; B.tev = 0; B.secoue = 0; }
        return;
    }
    if (B.etat == B_FIN) { B.tev += dt; if (B.tev > 0.5f) combatFinir(); return; }
    if (B.etat == B_ATTENTE) { pvpAttente(dt); return; }
    /* les menus : 4 cases en 2 x 2 */
    float w = 250 * ECH, h = 62 * ECH, x0 = ECR_L - 2 * w - 50 * ECH, y0 = ECR_H - 2 * h - 44 * ECH;
    int tapIdx = -1;
    if (IN.tap) for (int i = 0; i < 4; i++) if (touche(x0 + (i % 2) * (w + 12 * ECH), y0 + (i / 2) * (h + 10 * ECH), w, h)) tapIdx = i;
    if (TACTILE && B.etat == B_ATTAQUES && touche(x0 + w + 12 * ECH, y0 - h - 22 * ECH, w, h)) { B.etat = B_MENU; B.sel = 0; return; }        /* « Retour », au doigt */
    if (B.etat == B_MENU && B.duo && B.horsJeu[0]) { duoChoisir(-2); return; }        /* plus d'Animone : le joueur 2 joue seul */
    if (B.etat == B_MENU && B.coop && B.horsJeu[0]) { pvpChoisir(-2, -1); return; }    /* plus d'Animone : on encourage l'allié */
    if (B.etat == B_MENU) {                  /* les boutons en plus (Éveil, Approcher) : au-dessus, ou Y */
        int ids[2], nx = menuPlus(ids);
        if (IN.tap) for (int k = 0; k < nx; k++) if (touche(x0 + k * (w + 12 * ECH), y0 - h - 22 * ECH, w, h)) { B.sel = ids[k]; IN.a = 1; }
        if (IN.y && nx) { B.sel = ids[nx - 1]; IN.a = 1; }
        if (IN.menu && renfortPossible()) { B.sel = 0; renfortOuvrir(); return; }      /* X : le renfort, comme Animone 2D */
        if (B.sel >= 4) {
            int k = 0; for (int i = 0; i < nx; i++) if (ids[i] == B.sel) k = i;
            if (!nx) { B.sel = 0; return; }
            if (IN.gauche && k > 0) B.sel = ids[k - 1];
            if (IN.droite && k + 1 < nx) B.sel = ids[k + 1];
            if (IN.bas) { B.sel = k < 2 ? k : 0; return; }
            if (!IN.a) return;
            if (B.sel == 4 && eveilPossible()) actEveil(); else if (B.sel == 5 && apprivoisable()) actApprocher(); else if (B.sel == 6 && renfortPossible()) { B.sel = 0; renfortOuvrir(); return; }
            B.sel = 0; return;
        }
        if (IN.haut && B.sel < 2 && nx) { B.sel = ids[B.sel < nx ? B.sel : nx - 1]; return; }
    }
    if (B.etat == B_MENU || B.etat == B_ATTAQUES || B.etat == B_DUO) {
        Mon *qm = B.etat == B_DUO ? &B.allie : bMon(0);          /* B_DUO : les attaques de l'Animone du joueur 2 */
        int n = B.etat == B_MENU ? 4 : qm->natt;
        if (IN.gauche && B.sel % 2) B.sel--;
        if (IN.droite && !(B.sel % 2) && B.sel + 1 < n) B.sel++;
        if (IN.haut && B.sel >= 2) B.sel -= 2;
        if (IN.bas && B.sel + 2 < n) B.sel += 2;
        if (tapIdx >= 0 && tapIdx < n) { B.sel = tapIdx; IN.a = 1; }
        if ((B.etat == B_ATTAQUES || (B.etat == B_DUO && !B.horsJeu[0])) && (IN.b || (IN.tap && tapIdx < 0 && IN.ty < ECR_H * 0.6f))) { B.etat = B_MENU; B.sel = 0; return; }
        if (!IN.a) return;
        if (B.etat == B_DUO) { duoAttaqueChoisie(qm->att[B.sel]); return; }
        if (B.etat == B_ATTAQUES) { if (B.duo) duoChoisir(bMon(0)->att[B.sel]); else if (B.pvp) pvpChoisir(bMon(0)->att[B.sel], -1); else tour(bMon(0)->att[B.sel]); return; }
        switch (B.sel) {
        case 0: B.etat = B_ATTAQUES; B.sel = 0; break;
        case 1:
            if (B.pvp) { B.nev = B.iev = 0; evMsg("Le sac reste fermé quand on joue en ligne avec quelqu'un !"); B.etat = B_SUITE; }
            else sacOuvrirCombat();
            break;
        case 2: B.etat = B_EQUIPE; B.selEq = B.moi; break;
        case 3: if (B.pvp) { pvpAbandon(); break; }
            if (B.dresseur) { B.nev = B.iev = 0; evMsg("Impossible de fuir un combat de dresseur !"); B.etat = B_SUITE; break; }
            B.nev = B.iev = 0; if (carAime(P.equipe[B.moi].car, AI_FUITE)) evMsg("%s connaît un passage : vous filez sans bruit !", P.equipe[B.moi].surnom); else evMsg("Tu prends la fuite !"); evAjout(EV_FIN, 0, 3, NULL); B.etat = B_SUITE; break;
        }
        return;
    }
    if (SACC.msgT > 0) SACC.msgT -= dt;
    if (B.etat == B_SAC) {           /* le sac : L / R (ou gauche / droite) change de poche */
        int l[MAX_SAC + 1], po = SACC.poche, n = saccListe(po, l), *s = &SACC.sel[po]; float lx, ly, lw, lh; saccCadre(&lx, &ly, &lw, &lh);
        if (saccRetour()) { B.etat = B_MENU; B.sel = 1; return; }
        if (*s >= n) *s = n ? n - 1 : 0;
        if (IN.lb || IN.rb || IN.gauche || IN.droite) { SACC.poche = !po; SACC.haut = 0; return; }
        if (n && IN.haut) *s = (*s + n - 1) % n;
        if (n && IN.bas) *s = (*s + 1) % n;
        if (*s < SACC.haut) SACC.haut = *s;
        if (*s >= SACC.haut + SACC_VUES) SACC.haut = *s - SACC_VUES + 1;
        if (IN.tap) {
            for (int k = 0; k < 2; k++) if (touche(lx + k * lw / 2, ly - 62 * saccEch(), lw / 2, 54 * saccEch())) { SACC.poche = k; SACC.haut = 0; return; }
            int t = -1; for (int k = 0; k < SACC_VUES && SACC.haut + k < n; k++) if (touche(lx, ly + k * lh, lw, lh)) t = SACC.haut + k;
            if (t >= 0) { if (t == *s) IN.a = 1; *s = t; }         /* un premier toucher choisit, un deuxième utilise */
            else if (n > SACC_VUES && touche(lx, ly + SACC_VUES * lh, lw, 34 * saccEch())) { *s = (*s + SACC_VUES) % n; SACC.haut = *s > n - SACC_VUES ? n - SACC_VUES : *s; }
            else if (!touche(lx - 20 * saccEch(), ly - 130 * saccEch(), lw + 40 * saccEch(), SACC_VUES * lh + 260 * saccEch())) IN.b = 1;
        }
        if (IN.b) { B.etat = B_MENU; B.sel = 1; return; }
        if (!IN.a || !n) return;
        char id[32]; snprintf(id, sizeof id, "%s", saccId(l[*s]));
        if (po) { snprintf(B.sacObj, sizeof B.sacObj, "%s", id); B.etat = B_SACQUI; SACC.qui = B.moi; if (!strcmp(jstr(objetDe(id), "type", ""), "rappel")) for (int i = 0; i < P.n; i++) if (P.equipe[i].pv <= 0) { SACC.qui = i; break; } }
        else { const char *r = bulleRefus(); if (r) saccDire(r); else lancerBulle(id); }
        return;
    }
    if (B.etat == B_SACQUI) {        /* sur quel Animone */
        if (saccRetour()) { B.sacObj[0] = 0; B.etat = B_SAC; return; }
        float lw = 460 * saccEch(), lx = ECR_L / 2 - lw / 2, ly = 120 * saccEch();
        if (IN.haut) SACC.qui = (SACC.qui + P.n - 1) % P.n;
        if (IN.bas) SACC.qui = (SACC.qui + 1) % P.n;
        if (IN.tap) { int t = -1; for (int i = 0; i < P.n; i++) if (touche(lx, ly + i * 66 * saccEch(), lw, 60 * saccEch())) t = i; if (t >= 0) { SACC.qui = t; IN.a = 1; } else IN.b = 1; }
        if (IN.b) { B.sacObj[0] = 0; B.etat = B_SAC; return; }
        if (!IN.a) return;
        char id[32], b[160]; snprintf(id, sizeof id, "%s", B.sacObj);
        Mon essai = P.equipe[SACC.qui]; if (!soinAppliquer(id, &essai, b, sizeof b)) { saccDire(b); return; }      /* il ne servirait à rien : on le garde */
        sacUtiliserCombat(id, SACC.qui); return;
    }
    if (B.etat == B_OUBLIER) {       /* une 5e attaque : laquelle oublier (ou ne pas l'apprendre) */
        Mon *m = &P.equipe[B.appQui];
        float lw = 520 * ECH, lx = ECR_L / 2 - lw / 2, ly = 150 * ECH;
        if (IN.haut) B.sel = (B.sel + 4) % 5;
        if (IN.bas) B.sel = (B.sel + 1) % 5;
        if (IN.tap) for (int i = 0; i < 5; i++) if (touche(lx, ly + i * 62 * ECH, lw, 56 * ECH)) { B.sel = i; IN.a = 1; }
        if (IN.b) { B.sel = 4; IN.a = 1; }
        if (!IN.a) return;
        char t[160];
        if (B.sel < 4 && B.sel < m->natt) { snprintf(t, sizeof t, "1, 2 et… hop ! %s oublie %s et apprend %s !", m->surnom, ATT[m->att[B.sel]].nom, ATT[B.appAtt].nom); m->att[B.sel] = B.appAtt; }
        else snprintf(t, sizeof t, "%s n'apprend pas %s.", m->surnom, ATT[B.appAtt].nom);
        if (B.nev < 48) { memmove(B.ev + B.iev + 1, B.ev + B.iev, sizeof(Ev) * (size_t)(B.nev - B.iev)); B.nev++;
                          Ev *v = &B.ev[B.iev]; memset(v, 0, sizeof *v); v->type = EV_MSG; snprintf(v->txt, sizeof v->txt, "%s", t); }
        B.etat = B_SUITE; B.tev = 0; return;
    }
    if (B.etat == B_EQUIPE) {
        int force = P.equipe[B.moi].pv <= 0;
        if (IN.haut) B.selEq = (B.selEq + P.n - 1) % P.n;
        if (IN.bas) B.selEq = (B.selEq + 1) % P.n;
        float lw = 460 * ECH, lx = ECR_L / 2 - lw / 2, ly = 120 * ECH;
        if (IN.tap) for (int i = 0; i < P.n; i++) if (touche(lx, ly + i * 66 * ECH, lw, 60 * ECH)) { B.selEq = i; IN.a = 1; }
        if ((IN.b || (IN.tap && !touche(lx, ly, lw, P.n * 66 * ECH))) && !force) { B.etat = B_MENU; B.sel = 2; return; }   /* au doigt : toucher à côté = retour */
        if (IN.a) {
            Mon *m = &P.equipe[B.selEq];
            if (B.selEq == B.moi || m->pv <= 0) return;
            if (B.coop) { B.nev = B.iev = 0; evMsg("À deux contre un, on garde son Animone jusqu'au bout !"); B.etat = B_SUITE; }
            else if (B.pvp) pvpChoisir(-1, B.selEq); else changerPour(B.selEq, force);
        }
    }
}

static Modele *bModele(int cote) { return &espece(bMon(cote)->esp)->modele; }
/* où se tient chaque Animone (à deux contre un, le nôtre et celui de l'allié côte à côte) */
static V3 bPos(int cote) { return cote == 1 ? v3(1.5f, 0, -1.4f) : !B.coop && !B.rf ? v3(-1.4f, 0, 1.3f) : cote ? v3(-.3f, 0, 2.0f) : v3(-2.2f, 0, .6f); }
static int bVise(int cote) { return cote == 1 ? B.attCible : 1; }    /* qui reçoit l'attaque montrée */
static void dessinerAnimone(int cote, V3 pos, float angle, float k) {
    Mon *m = bMon(cote); Espece *e = espece(m->esp); int anime = e->modele.peau; V3 teinteCoup = v3(1, 1, 1);
    float s = k * e->echelle, saut = 0, flash = 0;
    if (B.etat == B_INTRO && cote == 1) s *= clampf(B.intro * 2.5f, 0, 1);
    if (B.koT[cote] > 0) { B.koT[cote] += 1.f / 60; s *= clampf(1 - (B.koT[cote] - (anime ? 1.1f : 0)) * 1.6f, 0, 1); }   /* avec squelette : il tombe d'abord */
    float aspire = cote == 1 && B.bulleVisible ? fenetre(B.bulleT, .55f, .85f) : 0;     /* aspiré dans la Bulle, en lumière */
    if (cote == 1 && (B.pris || aspire >= 1)) s = 0;
    s *= 1 - aspire;
    if (cote == 1 && B.rateT > 0) s *= clampf(B.rateT / .35f, 0, 1);                      /* il ressort de la Bulle */
    if (s <= 0.001f) return;
    V3 p = pos;
    if (B.attT > 0) {
        float u = ATT_U; const RecetteFx *re = recettePour(B.attAtt);
        if (B.attCote == cote) p = gesteChemin(B.attGeste, u, pos, bPos(bVise(cote)));      /* il court, saute ou plonge vers sa cible, et revient */
        if (B.attCote == cote && GESTES3D[B.attGeste < 0 ? 0 : B.attGeste].chemin == GC_PLACE && u > 0.15f && u < 0.55f && !anime) saut = sinf((u - .15f) / .4f * PI) * 0.25f;
        if (bVise(B.attCote) == cote && cote != B.attCote && B.attPuis > 0 && u > 0.5f && u < 0.95f) {
            V3 d = vnorm(vsub(pos, bPos(B.attCote))); float recul = (.06f + B.attPuis * .0028f) * bosse(fenetre(u, .5f, .95f)); p = vadd(p, vmul(d, recul));    /* repoussé, plus loin si le coup est fort */
            flash = ((int)(u * 30)) & 1;
            int im = re ? re->impact : IM_RIEN; float vif = im == IM_ELECTRIQUE || im == IM_FOUDRE ? .09f : im == IM_GLACON || im == IM_CRISTAUX ? .015f : .05f; p.x += sinf(u * (vif > .06f ? 160 : 70)) * vif;    /* électrisé, gelé… */
            if (re) teinteCoup = re->c1;
        }
    }
    if (!anime) p.y += saut + sinf(TEMPS * 2.4f + cote) * 0.02f;
    float r = flash ? 3 : 1 + aspire * 4, respire = anime ? 1 : 1 + sinf(TEMPS * 2.4f + cote) * 0.02f;
    float g = r, bl = r; if (flash) { r *= .35f + .65f * teinteCoup.x; g *= .35f + .65f * teinteCoup.y; bl *= .35f + .65f * teinteCoup.z; } else monTeinteRGB(m, &r, &g, &bl);     /* un brillant : doré ; une couleur de l'élevage (couleurs.h) */
    dessinerVariante(e, m->variante, m4mul(m4trans(p), m4mul(m4rotY(angle), m4echelle(v3(s, s * respire, s)))), &B.lect[cote], 0, r, g, bl, 1);
    if (m->brillant && m->pv > 0) {     /* et des étincelles autour */
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
        for (int i = 0; i < 4; i++) { float ph = TEMPS * 1.6f + i * 1.6f, al = .5f + .5f * sinf(ph * 2.3f);
            fx(FXM_ETOILE, vadd(p, v3(sinf(ph) * .55f * s, (.3f + .5f * fmodf(ph * .3f, 1)) * s, cosf(ph) * .4f * s)), vk(.06f), ph, ph * .7f, v3(1.7f, 1.5f, .7f), al); }
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    }
    dessinerOmbre(v3(p.x, 0, p.z), 0.55f * s * clampf(1 - (p.y - pos.y) * .3f, .3f, 1));
    if (m->pv > 0) etatDessiner(m->etat, vadd(p, v3(0, 1.1f * s, 0)), TEMPS + cote);
}
static void combatDessiner3D(void) {
    Ambiance a = C.amb; const RecetteFx *re = B.attT > 0 ? recettePour(B.attAtt) : NULL; float au = ATT_U;
    if (re) {      /* la scène s'assombrit un peu pendant l'attaque (beaucoup pour les plus fortes) : les lumières ressortent */
        float k = 1 - (B.attPuis >= 90 ? .55f : B.attPuis >= 60 ? .44f : .36f) * gPas(au, 0, .22f) * (1 - gPas(au, .78f, 1));
        a.ciel = vmul(a.ciel, k); a.cielHaut = vmul(a.cielHaut, k); a.soleilC = vmul(a.soleilC, k); a.sol = vmul(a.sol, k); a.brume = vmul(a.brume, k);
    }
    if (!C.interieur) eclairagePreparer(v3(0, 0, 0), a.soleil, 1);      /* les ombres des combattants et de l'arène */
    ciel(a.cielHaut, a.ciel); etoiles(nuitFacteur());
    V3 moi = bPos(0), lui = bPos(1);
    float sw = sinf(B.t * 0.35f) * 0.6f, intro = clampf(1 - B.intro / 1.2f, 0, 1);
    V3 oeil = v3(-3.9f + sw, 2.3f + intro * 3, 5.6f + intro * 2), cible = v3(0.2f, 0.55f, -0.3f);
    if (B.tremble > 0) { float k = B.tremble * .35f; V3 d = v3(sinf(B.t * 90) * k, cosf(B.t * 70) * k * .6f, 0); oeil = vadd(oeil, d); cible = vadd(cible, d); }   /* l'écran tremble */
    if (B.attT > 0) {
        float u = sinf(au * PI); V3 vise = bPos(re && re->sursoi ? B.attCote : bVise(B.attCote)); cible = vlerp(cible, vadd(vise, v3(0, .5f, 0)), u * 0.25f);
        if (re) {      /* la caméra tourne sur le côté : on voit le lanceur et sa cible face à face (de près : tout à fait ; de loin : un peu) */
            int pres = B.attGeste >= 0 && GESTES3D[B.attGeste].chemin != GC_PLACE; int haut = pres && GESTES3D[B.attGeste].chemin >= GC_BOND; float w = gPas(au, haut ? .34f : .08f, haut ? .48f : .36f) * (1 - gPas(au, .74f, 1)) * (re->sursoi || re->vol == VO_RIEN ? 0 : pres ? 1 : .5f);
            V3 v = bPos(bVise(B.attCote)), o = B.attCote == 1 ? v3(1.3f, 1.8f, 5.3f) : v3(1.5f, 1.75f, 3.5f), c = vadd(vlerp(v, bPos(B.attCote), pres ? .22f : .4f), v3(.3f, .5f, 0));
            oeil = vlerp(oeil, o, w); cible = vlerp(cible, c, w);
        }
        if (re && B.attPuis >= 90 && GESTES3D[B.attGeste].chemin == GC_PLACE) {      /* les plus fortes : la caméra se rapproche du lanceur, puis recule d'un coup à l'impact */
            float z = gPas(au, .03f, .34f) * (1 - gPas(au, .36f, .47f)); V3 l = vadd(bPos(B.attCote), v3(0, .7f, 0)); cible = vlerp(cible, l, z * .45f); oeil = vlerp(oeil, l, z * .26f); oeil.y -= z * .35f;
            oeil = vadd(oeil, vmul(vsub(oeil, cible), .12f * gPas(au, .42f, .52f) * (1 - gPas(au, .8f, 1))));
        }
    }
    M4 proj = m4persp(45 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), vue = m4regard(oeil, cible, v3(0, 1, 0));
    lampePoser(v3(0, 2.2f, .6f));                  /* dans une grotte, il éclaire aussi le combat */
    scene3D(vue, proj, oeil, &a);
    dessinerM(&B.arene, m4id());
    dessinerAnimone(0, moi, atan2f(lui.x - moi.x, lui.z - moi.z), 1.35f);
    dessinerAnimone(1, lui, atan2f(moi.x - lui.x, moi.z - lui.z), 1.2f);
    if (B.coop || B.rf) { V3 al = bPos(2); dessinerAnimone(2, al, atan2f(lui.x - al.x, lui.z - al.z), 1.3f); }
    dessinerMeteo();      /* la pluie ou la neige tombent aussi pendant le combat */
    /* l'attaque : son effet (effets.h), de l'un vers l'autre ou sur soi */
    if (B.attT > 0) {
        float u = au; V3 de = vadd(bPos(B.attCote), v3(0, .6f, 0)), vers = vadd(bPos(bVise(B.attCote)), v3(0, .6f, 0));
        V3 col = B.attType >= 0 ? TYPES[B.attType].couleur : v3(1, 1, 1);
        if (re) attaqueDessiner(re, B.attGeste, u, de, re->sursoi ? de : vers);
        else effetDessiner(B.attFx, u, de, effetSurSoi(B.attFx) ? de : vers, col);
    }
    /* la capture : un fil de lumière de l'Animone vers la Bulle ; l'éclat quand il en ressort */
    if (B.bulleVisible && B.bulleT > .5f && B.bulleT < .9f) {
        V3 q = vadd(lui, v3(0, .25f, 0));
        for (int i = 0; i < 10; i++) { float t = fmodf(B.t * 3 + i * .1f, 1); fx(FXM_BOULE, vlerp(vadd(lui, v3(sinf(i * 2.1f) * .5f, .7f + cosf(i * 1.3f) * .3f, 0)), q, t), vk(.06f), 0, 0, v3(1.6f, 1.6f, 1.4f), 1); }
    }
    if (B.rateT > 0) {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        float t = B.rateT / .6f;
        fx(FXM_BOULE, vadd(lui, v3(0, .3f, 0)), vk(.3f + t * 1.2f), 0, 0, v3(1.7f, 1.7f, 1.5f), (1 - t) * .8f);
        for (int i = 0; i < 8; i++) fx(FXM_TRAIT, vadd(lui, v3(0, .3f, 0)), v3(.03f, .2f + t, .03f), 0, i * PI / 4, v3(1.7f, 1.6f, 1.2f), 1 - t);
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    }
    /* la Bulle */
    if (B.bulleVisible) {
        float u = clampf(B.bulleT / 0.55f, 0, 1);
        V3 q = vlerp(v3(-2.5f, 1.2f, 3.5f), vadd(lui, v3(0, .25f, 0)), u); q.y += sinf(u * PI) * 1.6f;
        float rz = B.secoue > 0 ? sinf(B.secoue / 0.7f * PI * 2) * 0.5f * (B.secoue < 0.5f) : 0;
        dessiner(&B.bulle, m4mul(m4trans(q), m4mul(m4rotY(-0.6f), m4mul(m4rotZ(rz), m4echelle(v3(.25f, .25f, .25f))))), B.bulleCoul.x, B.bulleCoul.y, B.bulleCoul.z, 1);      /* sa couleur : la sorte de Bulle */
        if (B.pris) for (int i = 0; i < 6; i++) {    /* attrapé : des étoiles qui jaillissent */
            float t = fmodf(B.t * 1.2f + i / 6.f, 1);
            V3 s = vadd(q, v3(sinf(i * 1.05f) * t * .9f, .3f + t * .7f - t * t * .4f, cosf(i * 1.05f) * t * .9f));
            fx(FXM_ETOILE, s, vk(.09f * (1 - t * .5f)), t * 6, t * 4, v3(1.6f, 1.45f, .4f), 1);
        }
    }
}
static void boiteInfo(int cote, float x, float y) {
    Mon *m = bMon(cote); char b[64];
    float w = 330 * ECH, h = cote ? 78 * ECH : 100 * ECH;
    if (cote == 2 && B.horsJeu[2]) return;
    panneau(x, y, w, h);
    snprintf(b, sizeof b, "Nv %d", m->niv); texte(b, x + w - 80 * ECH, y + 14 * ECH, 21 * ECH, C4(0x6d6077, 1));
    Espece *e = espece(m->esp); float gauche = x + w - 92 * ECH;     /* les types, de droite à gauche */
    for (int i = 0; i < e->ntypes; i++) { int t = typeIdx(e->types[i]); if (t < 0) continue;
        V3 c = TYPES[t].couleur; float tw = largeurTexte(TYPES[t].nom, 15 * ECH) + 16 * ECH; gauche -= tw + (i ? 6 * ECH : 0);
        rectR(gauche, y + 15 * ECH, tw, 22 * ECH, 11 * ECH, (Coul){c.x, c.y, c.z, 1}); texte(TYPES[t].nom, gauche + 8 * ECH, y + 17 * ECH, 15 * ECH, C4(0x2b2236, 1)); }
    { char nb[64]; const char *nm = cote == 1 ? ESP[m->esp].nom : cote == 2 ? (snprintf(nb, sizeof nb, "%s (%s)", m->surnom, B.allieNom), nb) : m->surnom; float tn = 25 * ECH, lw = largeurTexte(nm, tn), place = gauche - x - 28 * ECH;   /* un long nom rapetisse */
      if (lw > place) tn *= place / lw;
      texte(nm, x + 20 * ECH, y + 12 * ECH + (25 * ECH - tn) * .5f, tn, C4(0x2b2236, 1)); }
    barrePV(x + 20 * ECH, y + 48 * ECH, w - 40 * ECH, 12 * ECH, B.pvAff[cote] / m->pvmax);
    if (cote == 1 && B.conf > 0 && VIV.apMax > 0) { float c = fminf(1.f, B.conf / (float)VIV.apMax);     /* la confiance (apprivoisement) */
        rectR(x + 20 * ECH, y + 64 * ECH, w - 40 * ECH, 7 * ECH, 3.5f * ECH, C4(0xf3dde6, 1)); rectR(x + 20 * ECH, y + 64 * ECH, (w - 40 * ECH) * c, 7 * ECH, 3.5f * ECH, C4(0xff7fae, 1)); }
    if (m->etat && m->pv > 0) {     /* l'état (poison, sommeil…) */
        float tw = largeurTexte(ETATS_NOM[m->etat], 15 * ECH) + 16 * ECH;
        rectR(x + 20 * ECH, y - 12 * ECH, tw, 22 * ECH, 11 * ECH, C4(ETATS_COUL[m->etat], 1)); texte(ETATS_NOM[m->etat], x + 28 * ECH, y - 10 * ECH, 15 * ECH, C4(0x2b2236, 1));
    }
    if (!cote) {
        snprintf(b, sizeof b, "%d / %d", (int)(B.pvAff[0] + .5f), m->pvmax); texte(b, x + w - 110 * ECH, y + 64 * ECH, 18 * ECH, C4(0x6d6077, 1));
        float f = (float)(m->xp - xpPourNiveau(m->niv)) / (xpPourNiveau(m->niv + 1) - xpPourNiveau(m->niv));
        rectR(x + 20 * ECH, y + 72 * ECH, 170 * ECH, 7 * ECH, 3 * ECH, C4(0xd9d3c5, 1)); rectR(x + 20 * ECH, y + 72 * ECH, 170 * ECH * clampf(f, 0, 1), 7 * ECH, 3 * ECH, C4(0x4fa8f0, 1));
    }
}
static void combatDessiner2D(void) {
    for (int k = 0; k < 6; k++) if (B.nums[k].t > 0) {     /* les chiffres de dégâts au-dessus des Animones */
        float x, y, t = B.nums[k].t; V3 p = vadd(bPos(B.nums[k].cote), v3(0, 1.45f, 0));
        if (!versEcran(vadd(p, v3(0, t * .5f, 0)), &x, &y)) continue;
        char b[16]; snprintf(b, sizeof b, "%+d", B.nums[k].val); float a = 1 - fenetre(t, .9f, 1.3f), tz = 38 * ECH * (1 + .4f * bosse(fenetre(t, 0, .25f)));
        texteC(b, x + 2 * ECH, y + 2 * ECH, tz, C4(0x2b2236, a * .6f));
        texteC(b, x, y, tz, C4(B.nums[k].val < 0 ? 0xff5a4a : 0x5ad06a, a));
    }
    boiteInfo(1, 30 * ECH, 30 * ECH);
    combatVisagesDessiner();         /* les têtes du héros et du dresseur en face, qui réagissent (voix.h) */
    if (B.dresseur) for (int i = 0; i < B.nadv; i++) {      /* l'équipe du dresseur : un rond par Animone, gris quand il est K.O. */
        int ko = i < B.iadv || (i == B.iadv && B.sauvage.pv <= 0); float cx = 46 * ECH + i * 26 * ECH, cy = 124 * ECH;
        disque(cx, cy, 10 * ECH, C4(0x2b2236, .8f)); disque(cx, cy, 7.5f * ECH, ko ? C4(0x8a8494, 1) : C4(0xe8642c, 1));
        if (!ko) rect(cx - 7.5f * ECH, cy - 1 * ECH, 15 * ECH, 2 * ECH, C4(0xffffff, .9f));
    }
    boiteInfo(0, ECR_L - 360 * ECH, ECR_H * 0.42f);
    if (B.coop || B.rf) boiteInfo(2, ECR_L - 360 * ECH, ECR_H * 0.42f - 92 * ECH);
    float bh = 170 * ECH, by = ECR_H - bh - 20 * ECH;
    panneau(20 * ECH, by, ECR_L - 40 * ECH, bh);
    float w = 250 * ECH, h = 62 * ECH, x0 = ECR_L - 2 * w - 50 * ECH, y0 = ECR_H - 2 * h - 44 * ECH;
    if ((B.etat == B_INTRO || B.etat == B_SUITE || B.etat == B_FIN) && B.iev < B.nev && B.ev[B.iev].type == EV_MSG)
        texteBloc(B.ev[B.iev].txt, 50 * ECH, by + 30 * ECH, ECR_L - 120 * ECH, 28 * ECH, C4(0x2b2236, 1));
    if (B.etat == B_MENU || B.etat == B_ATTAQUES || B.etat == B_DUO) {
        Mon *qm = B.etat == B_DUO ? &B.allie : bMon(0);
        char q[96]; if (B.etat == B_DUO) snprintf(q, sizeof q, "%s : que doit faire %s ?", B.allieNom, B.allie.surnom);
        else snprintf(q, sizeof q, B.etat == B_MENU ? "Que doit faire %s ?" : "Quelle attaque ?", P.equipe[B.moi].surnom);
        texteBloc(q, 50 * ECH, by + 30 * ECH, x0 - 80 * ECH, 28 * ECH, C4(0x2b2236, 1));
        if (!TACTILE) { char r[80]; snprintf(r, sizeof r, "%s : combats rapides (%s)", BT_NOM[touches[ACT_RB]], OPT.rapide ? "oui" : "non"); texte(r, 50 * ECH, by + bh - 36 * ECH, 18 * ECH, C4(0x6d6077, 1)); }
        int n = B.etat == B_MENU ? 4 : qm->natt;
        if (B.etat == B_MENU) { int ids[2], nx = menuPlus(ids);          /* l'Éveil du lien, Approcher (vivant.json) */
            for (int k = 0; k < nx; k++) { float x = x0 + k * (w + 12 * ECH), y = y0 - h - 22 * ECH; unsigned fond = ids[k] == 4 ? 0xffd86b : 0xffc6dc; char lab[64];
                if (ids[k] == 5) snprintf(lab, sizeof lab, B.conf > 0 ? "Approcher (en cours)" : "Approcher"); else if (ids[k] == 6) snprintf(lab, sizeof lab, "Renfort"); else snprintf(lab, sizeof lab, "Éveil du lien");
                if (!TACTILE && (ids[k] == 6 || k == nx - 1)) { char t[64]; snprintf(t, sizeof t, "%s : %s", BT_NOM[touches[ids[k] == 6 ? ACT_MENU : ACT_Y]], lab); snprintf(lab, sizeof lab, "%s", t); }
                if (ids[k] == 6) fond = 0xb8e6c8;
                boutonR(x, y, w, h, 18 * ECH, fond, B.sel == ids[k]); uiIco(ids[k] == 4 ? "quete" : ids[k] == 5 ? "coeur" : "duo", x + 34 * ECH, y + h / 2 - 2 * ECH, 50 * ECH, 1);
                texteC(lab, x + w / 2 + 22 * ECH, y + 18 * ECH, 22 * ECH, C4(0x2b2236, 1)); } }
        for (int i = 0; i < n; i++) {
            float x = x0 + (i % 2) * (w + 12 * ECH), y = y0 + (i / 2) * (h + 10 * ECH); char lab[64]; unsigned fond;
            if (B.etat == B_MENU) {
                const char *it[4] = {"Attaque", "Sac", "Équipe", "Fuite"}; unsigned f[4] = {0xffc2b0, 0xffe3a3, 0xc5ecd0, 0xc6e0ff};
                snprintf(lab, sizeof lab, "%s", B.pvp && i == 3 ? "Abandon" : it[i]);
                fond = f[i];
            } else {
                Attaque *at = &ATT[qm->att[i]]; int t = typeIdx(at->type); V3 c = t >= 0 ? TYPES[t].couleur : v3(.8f, .8f, .8f);
                snprintf(lab, sizeof lab, "%s", at->nom);
                fond = ((unsigned)(lerpf(c.x, 1, .45f) * 255) << 16) | ((unsigned)(lerpf(c.y, 1, .45f) * 255) << 8) | (unsigned)(lerpf(c.z, 1, .45f) * 255);
            }
            boutonR(x, y, w, h, 18 * ECH, fond, i == B.sel);
            if (B.etat == B_MENU) { static const char *IC[4] = {"attaque", "sac", "equipe", "fuite"}; uiIco(IC[i], x + 40 * ECH, y + h / 2 - 3 * ECH, (i == B.sel ? 66 : 58) * ECH, 1); texteC(lab, x + w / 2 + 24 * ECH, y + 16 * ECH, 25 * ECH, C4(0x2b2236, 1)); }
            else texteC(lab, x + w / 2, y + 16 * ECH, 25 * ECH, C4(0x2b2236, 1));
            if (B.etat != B_MENU) {        /* ce que vaut l'attaque contre lui (x2, x0,5) et sa priorité */
                int a = qm->att[i]; if (a < 0) a = 0; float mu = attMultContre(a); char tag[24] = "";
                if (ATT[a].puissance > 0 && (mu > 1.05f || mu < .95f)) snprintf(tag, sizeof tag, mu == 0 ? "x0" : mu >= 1.95f ? "x%.0f" : mu > 1 ? "x%.1f" : mu >= .45f && mu <= .55f ? "x0,5" : "x%.2f", mu);
                if (tag[0]) { float tw = largeurTexte(tag, 16 * ECH) + 14 * ECH; rectR(x + w - tw - 6 * ECH, y - 10 * ECH, tw, 22 * ECH, 11 * ECH, C4(mu > 1 ? 0x3f9d5c : 0x8a8494, 1));
                    texte(tag, x + w - tw + 1 * ECH, y - 8 * ECH, 16 * ECH, C4(0xffffff, 1)); }
                if (ATT[a].prio) { char pr[8]; snprintf(pr, sizeof pr, "%+d", ATT[a].prio); rectR(x + 6 * ECH, y - 10 * ECH, 34 * ECH, 22 * ECH, 11 * ECH, C4(0x4f7fd0, 1)); texte(pr, x + 13 * ECH, y - 8 * ECH, 16 * ECH, C4(0xffffff, 1)); }
            }
        }
        if (TACTILE && B.etat == B_ATTAQUES) { float x = x0 + w + 12 * ECH, y = y0 - h - 22 * ECH; rectR(x, y + 4 * ECH, w, h, 14 * ECH, C4(0x000000, .18f));
            rectR(x, y, w, h, 14 * ECH, C4(0xe6d8c0, 1)); texteC("Retour", x + w / 2, y + 16 * ECH, 25 * ECH, C4(0x2b2236, 1)); }
        if (B.etat != B_MENU) {
            Attaque *at = &ATT[qm->att[B.sel]]; char d[96];
            snprintf(d, sizeof d, at->puissance ? "Puissance %d   Précision %d" : "Change les forces", at->puissance, at->precision);
            if (B.met) { snprintf(d + strlen(d), sizeof d - strlen(d), "   Météo : %s", C.meteo); }
            texte(d, 50 * ECH, by + bh - 50 * ECH, 20 * ECH, C4(0x6d6077, 1));
        }
    }
    if (B.etat == B_SAC) {
        int l[MAX_SAC + 1], po = SACC.poche, n = saccListe(po, l), sel = SACC.sel[po] < n ? SACC.sel[po] : n - 1; float lx, ly, lw, lh; char b[96]; saccCadre(&lx, &ly, &lw, &lh);
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .4f));
        panneau(lx - 20 * saccEch(), ly - 124 * saccEch(), lw + 40 * saccEch(), SACC_VUES * lh + 264 * saccEch());
        saccRetourDessiner();
        texteC("Sac", ECR_L / 2, ly - 112 * saccEch(), 30 * saccEch(), C4(0x5a3a1c, 1));
        for (int k = 0; k < 2; k++) { float x = lx + k * lw / 2; rectR(x + 4 * saccEch(), ly - 62 * saccEch(), lw / 2 - 8 * saccEch(), 48 * saccEch(), 14 * saccEch(), C4(k == po ? 0xf7a1a8 : 0xe9dcc8, 1));
            uiIco(k ? "soins" : "bulles", x + lw / 4 - 62 * saccEch(), ly - 38 * saccEch(), 44 * saccEch(), 1); texteC(k ? "Soins" : "Bulles", x + lw / 4 + 8 * saccEch(), ly - 52 * saccEch(), 24 * saccEch(), C4(0x5a3a1c, 1)); }
        if (!n) texteC(po ? "Pas d'objet de soin dans ton sac." : "Tu n'as plus de Bulles !", ECR_L / 2, ly + 130 * saccEch(), 24 * saccEch(), C4(0x6d6077, 1));
        for (int k = 0; k < SACC_VUES && SACC.haut + k < n; k++) {
            int i = SACC.haut + k; const char *id = saccId(l[i]); cJSON *o = objetDe(id); float y = ly + k * lh;
            rectR(lx, y, lw, lh - 6 * saccEch(), 14 * saccEch(), C4(i == sel ? 0xffd6b8 : 0xf3ead9, 1));
            if (i == sel) rectR(lx, y, 8 * saccEch(), lh - 6 * saccEch(), 4 * saccEch(), C4(0xe8642c, 1));
            iconeObjet(id, lx + 40 * saccEch(), y + (lh - 6 * saccEch()) / 2, (i == sel ? 58 : 52) * saccEch(), 1);
            texte(jstr(o, "nom", l[i] < 0 ? "Bulle" : id), lx + 78 * saccEch(), y + 13 * saccEch(), 24 * saccEch(), C4(0x2b2236, 1));
            if (!po && !bulleRefus()) { float f = bulleBonus(id); if (f >= 2) texte("Efficace !", lx + lw - 220 * saccEch(), y + 17 * saccEch(), 18 * saccEch(), C4(0x2f7d4f, 1)); }
            snprintf(b, sizeof b, "x %d", sacCompte(id)); texte(b, lx + lw - 84 * saccEch(), y + 14 * saccEch(), 22 * saccEch(), C4(0x6d6077, 1));
        }
        float yb = ly + SACC_VUES * lh;
        if (n > SACC_VUES) { snprintf(b, sizeof b, "%d / %d", sel + 1, n); texteC(b, ECR_L / 2, yb, 17 * saccEch(), C4(0x6d6077, 1)); }
        if (SACC.msgT > 0) texteBloc(SACC.msg, lx + 8 * saccEch(), yb + 28 * saccEch(), lw - 16 * saccEch(), 21 * saccEch(), C4(0xc0392b, 1));
        else if (n) texteBloc(jstr(objetDe(saccId(l[sel])), "description", ""), lx + 8 * saccEch(), yb + 28 * saccEch(), lw - 16 * saccEch(), 21 * saccEch(), C4(0x6d6077, 1));
        texteC(TACTILE ? "Touche un objet pour le choisir, encore une fois pour l'utiliser" : "A : utiliser    L / R : poche    B : retour", ECR_L / 2, yb + 100 * saccEch(), 18 * saccEch(), C4(0x8a5a2b, 1));
    }
    if (B.etat == B_SACQUI) {
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .4f));
        float lw = 460 * saccEch(), lx = ECR_L / 2 - lw / 2, ly = 120 * saccEch(); char b[96];
        panneau(ECR_L / 2 - 340 * saccEch(), ly - 98 * saccEch(), 680 * saccEch(), P.n * 66 * saccEch() + 158 * saccEch());
        saccRetourDessiner();
        snprintf(b, sizeof b, "%s : pour qui ?", jstr(objetDe(B.sacObj), "nom", B.sacObj)); texteC(b, ECR_L / 2 + 30 * saccEch(), ly - 56 * saccEch(), 28 * saccEch(), C4(0x5a3a1c, 1));
        iconeObjet(B.sacObj, ECR_L / 2 - largeurTexte(b, 28 * saccEch()) / 2 - 8 * saccEch(), ly - 40 * saccEch(), 56 * saccEch(), 1);
        for (int i = 0; i < P.n; i++) {
            Mon *m = &P.equipe[i]; float yy = ly + i * 66 * saccEch();
            rectR(lx, yy, lw, 60 * saccEch(), 14 * saccEch(), i == SACC.qui ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            image2D(icone(m->esp), lx + 8 * saccEch(), yy + 2 * saccEch(), 56 * saccEch(), 56 * saccEch(), m->pv > 0 ? 1 : .5f);
            texte(m->surnom, lx + 72 * saccEch(), yy + 6 * saccEch(), 24 * saccEch(), C4(0x2b2236, 1));
            if (m->pv <= 0) snprintf(b, sizeof b, "K.O."); else snprintf(b, sizeof b, "%d / %d PV", m->pv, m->pvmax);
            texte(b, lx + lw - 170 * saccEch(), yy + 8 * saccEch(), 19 * saccEch(), C4(0x6d6077, 1));
            barrePV(lx + 72 * saccEch(), yy + 40 * saccEch(), lw - 92 * saccEch(), 10 * saccEch(), (float)m->pv / m->pvmax);
        }
        if (SACC.msgT > 0) texteC(SACC.msg, ECR_L / 2, ly + P.n * 66 * saccEch() + 14 * saccEch(), 19 * saccEch(), C4(0xc0392b, 1));
    }
    if (B.etat == B_EQUIPE) {
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .4f));
        float lw = 460 * ECH, lx = ECR_L / 2 - lw / 2, ly = 120 * ECH;
        panneau(lx - 20 * ECH, ly - 70 * ECH, lw + 40 * ECH, P.n * 66 * ECH + 90 * ECH);
        texteC(P.equipe[B.moi].pv <= 0 ? "Qui envoyer maintenant ?" : "Changer d'Animone", ECR_L / 2, ly - 56 * ECH, 28 * ECH, C4(0x5a3a1c, 1));
        if (TACTILE && P.equipe[B.moi].pv > 0) { rectR(lx - 8 * ECH, ly - 60 * ECH, 104 * ECH, 44 * ECH, 14 * ECH, C4(0xe6d8c0, 1)); texteC("Retour", lx + 44 * ECH, ly - 51 * ECH, 21 * ECH, C4(0x5a3a1c, 1)); }     /* (toucher à côté de la liste) */
        for (int i = 0; i < P.n; i++) {
            Mon *m = &P.equipe[i]; float yy = ly + i * 66 * ECH; char b[48];
            rectR(lx, yy, lw, 60 * ECH, 14 * ECH, i == B.selEq ? C4(0xffd6b8, 1) : C4(0xf3ead9, m->pv > 0 ? 1 : .5f));
            image2D(icone(m->esp), lx + 8 * ECH, yy + 2 * ECH, 56 * ECH, 56 * ECH, m->pv > 0 ? 1 : .5f);
            texte(m->surnom, lx + 72 * ECH, yy + 6 * ECH, 24 * ECH, C4(0x2b2236, m->pv > 0 ? 1 : .5f));
            snprintf(b, sizeof b, i == B.moi ? "Nv %d  (au combat)" : "Nv %d", m->niv); texte(b, lx + lw - 200 * ECH, yy + 8 * ECH, 19 * ECH, C4(0x6d6077, 1));
            barrePV(lx + 72 * ECH, yy + 40 * ECH, lw - 92 * ECH, 10 * ECH, (float)m->pv / m->pvmax);
        }
    }
    if (B.etat == B_OUBLIER) {
        Mon *m = &P.equipe[B.appQui]; char b[120];
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .4f));
        float lw = 520 * ECH, lx = ECR_L / 2 - lw / 2, ly = 150 * ECH;
        panneau(lx - 20 * ECH, ly - 100 * ECH, lw + 40 * ECH, 5 * 62 * ECH + 150 * ECH);
        snprintf(b, sizeof b, "%s veut apprendre %s", m->surnom, ATT[B.appAtt].nom); texteC(b, ECR_L / 2, ly - 86 * ECH, 25 * ECH, C4(0x5a3a1c, 1));
        texteC("Laquelle oublier ?", ECR_L / 2, ly - 50 * ECH, 21 * ECH, C4(0x6d6077, 1));
        for (int i = 0; i < 5; i++) {
            float yy = ly + i * 62 * ECH; int a = i < 4 && i < m->natt ? m->att[i] : -1;
            rectR(lx, yy, lw, 56 * ECH, 14 * ECH, i == B.sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (i == B.sel) rectR(lx, yy, 8 * ECH, 56 * ECH, 4 * ECH, C4(0xe8642c, 1));
            if (a >= 0) { texte(ATT[a].nom, lx + 22 * ECH, yy + 14 * ECH, 23 * ECH, C4(0x2b2236, 1));
                { int t = typeIdx(ATT[a].type); snprintf(b, sizeof b, ATT[a].puissance ? "%s, %d" : "%s", t >= 0 ? TYPES[t].nom : "", ATT[a].puissance); } texte(b, lx + lw - 200 * ECH, yy + 18 * ECH, 18 * ECH, C4(0x6d6077, 1)); }
            else texte(i < 4 ? "—" : "Ne pas l'apprendre", lx + 22 * ECH, yy + 14 * ECH, 23 * ECH, C4(0x2b2236, 1));
        }
        Attaque *na = &ATT[B.appAtt]; snprintf(b, sizeof b, na->puissance ? "Nouvelle : %s, puissance %d" : "Nouvelle : %s", na->nom, na->puissance);
        texteC(b, ECR_L / 2, ly + 5 * 62 * ECH + 8 * ECH, 19 * ECH, C4(0x6d6077, 1));
    }
    if (B.etat == B_ATTENTE) {
        char q[96]; snprintf(q, sizeof q, "En attente de %s…", B.coop ? B.allieNom : B.nomDr);
        texteBloc(q, 50 * ECH, by + 30 * ECH, ECR_L - 120 * ECH, 28 * ECH, C4(0x2b2236, 1));
        for (int k = 0; k < 3; k++) disque(60 * ECH + k * 24 * ECH, by + bh - 40 * ECH, 7 * ECH, C4(0xe8642c, fmodf(B.t * 2 - k * .3f, 1.5f) < .75f ? 1 : .3f));
    }
    if (B.etat == B_RENFORT) renfortDessiner();     /* quel ami appeler (multi.h) */
    if (B.etat == B_FIN) rect(0, 0, ECR_L, ECR_H, C4(0xffffff, clampf(B.tev * 2, 0, 1)));
}
