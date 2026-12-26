/* monde.h — l'exploration : le joueur, la caméra qui tourne, l'Animone qui suit, parler, les passages, les rencontres, le menu */
#pragma once

enum { E_TITRE, E_CHOIX, E_MONDE, E_COMBAT, E_EVOLUTION, E_ENLIGNE };
static int ETAT = E_TITRE;

static struct {
    float x, y, z, angle, marche, vitesse;   /* y : la hauteur des pieds (suit le sol en douceur) */
    float camAngle;                      /* la caméra tourne autour du joueur (voir camera.h) */
    int course;                          /* le joueur court */
    Lecteur suivLect;                    /* les animations de l'Animone qui suit */
    V3 trace[64]; int ntrace;           /* le chemin récent du joueur : l'Animone de tête le suit */
    V3 suiv; float suivAngle, suivMarche, suivRepos; Allure suivAl;      /* suivAl : sa façon de se déplacer (allures.h) ; suivRepos : depuis quand on est arrêté */
    int caseX, caseZ, pasSansRencontre;
    float banniere;                     /* le nom de la carte s'affiche à l'arrivée */
    char lignes[16][220]; signed char exprs[16]; int nlignes, ligne; int soigneApres; void (*apresLignes)(void);   /* apresLignes : la suite (histoire.h) */
    float fondu; int versCombat; float flash;
    char info[120]; float infoT;
    int monture, surf, montureQui; Lecteur montLect;   /* sur le dos d'un Animone (Y), ou sur l'eau (surf) : lequel, et ses animations */
} M;
/* l'état des menus et les options (le code est dans menus.h) */
enum { PG_AUCUNE, PG_MENU, PG_EQUIPE, PG_FICHE, PG_SAC, PG_DEX, PG_OPTIONS, PG_VOYAGE, PG_BOUTIQUE, PG_CARTE, PG_QUIJOUE,
       PG_VIE, PG_RESERVE, PG_RANCH, PG_ATELIER, PG_COMPET, PG_COLLEC, PG_CONFIER, PG_SUCCES, PG_SAISON, PG_TITRES, PG_EXPED, PG_AVENTURES, PG_MARCHE, PG_TRESOR, PG_RELACHER,     /* la vie au village (vie.h) */
       PG_GRAINES, PG_CADEAU, PG_DUO, PG_GUIDE, PG_TOUCHES, PG_NAS, PG_BADGES, PG_APPARENCE, PG_TENUES, PG_APERCU, PG_FLUIDITE, PG_MAISON, PG_COMMANDES, PG_FERME, PG_EVENEMENT, PG_MUSEE, PG_TRANSPORT, PG_QUALITE };   /* PG_QUALITE : les réglages des graphismes (menus.h) */   /* PG_TRANSPORT : les montures et leurs selles, la gare (transports.h) */   /* PG_MUSEE : le carnet nature (musee.h) */   /* PG_FERME : les pages de la ferme (ferme.h) */   /* PG_MAISON : les travaux, les ensembles, la note et le livre d'or de ma maison (maison_plus.h) */   /* PG_APERCU : l'Animone en 3D (apercu3d.h) ; PG_FLUIDITE : fluidite.h */   /* PG_TENUES : les tenues de saison d'une boutique (tenues.h) */   /* PG_APPARENCE : Mon apparence (garde_robe.h) */   /* PG_GUIDE : le guide du joueur (menus.h) */   /* PG_DUO : « Jouer à deux » (multi.h) */                                                         /* le jardin, la boîte aux lettres (village.h) */
static struct {
    int page, sel, premier;          /* la ligne choisie, et la première ligne visible (listes qui défilent) */
    int cible;                       /* sac : l'objet à utiliser, en attente du choix d'un Animone (-1 sinon) */
    int fiche;                       /* l'Animone de la fiche */
    Habitant *marchand;
    char msg[160]; float msgT;
    cJSON *cartes;                   /* cartes/liste.json */
} MN = {.cible = -1};
static struct { int ips, texte, rencontres, inverser, mus, fx, rapide, grand; } OPT = {0, 1, 1, 0, 5, 8, 0, -1};   /* rapide : combats x2 ; grand : interface plus grande (-1 : selon l'appareil) */   /* mus, fx : volumes sur 10 (audio.h) */   /* texte : 0 lent, 1 normal, 2 rapide */


static void combatDemarrer(int esp, int niv);
/* histoire.h (inclus après combat.h) : parler aux habitants et aux dresseurs, les quêtes, le carnet */
static void sauvagesCarte(void); static void sauvagesMaj(float dt); static void sauvagesDessiner(void); static int sauvagesActifs(void);   /* sauvages.h : les Animones sauvages visibles */
static void histoireParler(Habitant *h); static int histoireMaj(float dt); static void histoireCarte(void); static void histoireCase(int x, int z);
static void histoireDessiner3D(void); static void histoireDessiner2D(void); static void carnetOuvrir(void);
static void rochersCharger(void); static void scenesCarte(void);
static void enligneMaj(float dt); static void enligneDessiner3D(void); static void enligneDessiner2D(void);   /* en_ligne.h */
static int enligneInteraction(float dt); static int enligneParler(void); static void enligneInteractionDessiner(void);
static int pecheEssayer(void); static int pecheMaj(float dt); static int pecheActive(void); static void pecheDessiner3D(void); static void pecheDessiner2D(void);   /* peche.h */ static void rocherPousser(float dx, float dz, float dt); static int rocherTenu(void); static void rocherLacher(void); static int rocherTenirMaj(float vx, float vz, float l, float dt);
/* transports.h : à dos d'Animone, la barque, le petit train */
static int transportsMaj(float dt); static int transportsInteragir(void); static void transportsPose(int neuve); static int transportsOccupe(void); static int transportsSansSuiveur(void); static int domaineCamera(V3 *o, V3 *t);   /* domaine.h */
static int transportsCamera(V3 *oeil, V3 *cible);
static int transportsHeros(void); static void transportsDessiner3D(void); static void transportsDessiner2D(void); static float montureAllure(float dt, int bouge); static void montureMonter(int m); static int barqueMaj(float vx, float vz, float l, float dt); static int barqueDans(void); static int barqueTranquille(void);
static void apercuEntrees(void);   /* apercu3d.h */
static void menuOuvrir(void); static void menusMaj(float dt); static void menusDessiner(void);   /* menus.h */
static int vieMaj(float dt); static void vieCase(void); static void vieCarte(void); static int vieInteragir(void);   /* vie.h : la vie au village */
static void vieDessiner3D(void); static void vieDessiner2D(void); static void vieVillageDessiner3D(void); static void vieVillageDessiner2D(void); static int vieSuiveur(void);
static int compagnonMaj(float dt); static const char *compagnonAnim(void); static void compagnonDessiner3D(void);   /* compagnon.h */
static Mon duoMon; static int duoMonOn;     /* à deux sur la même console : l'Animone du joueur 2, hors de l'équipe (multi.h) */
static void duoMaj(float dt); static void duoDessiner3D(void); static void duoDessiner2D(void);   /* multi.h */
static int minijeuMaj(float dt); static void minijeuDessiner2D(void); static int minijeuActif(void);   /* minijeux.h */
static int jeux3dMaj(float dt); static int jeux3dActif(void); static int jeux3dEnJeu(void); static int jeux3dCamera(V3 *oeil, V3 *cible); static int jeux3dSansHeros(void); static int jeux3dSansSuiveur(void); static void jeux3dDessiner3D(void); static void jeux3dApresEau(void); static void jeux3dDessiner2D(void); static void jeux3dPlacer(void);   /* jeux3d.h : la Place des Jeux */
static int cartesMaj(float dt); static void cartesDessiner2D(void); static int cartesActif(void);   /* cartes.h */
static int voyageMaj(float dt); static void voyageDessiner2D(void);   /* voyage.h */
static void voyageLancer(const char *type, const char *texte, const char *carte, float x, float z);
static int albumMaj(void); static int albumActif(void); static void albumApres3D(void); static void albumDessiner2D(void);   /* album.h */
static int missionsMaj(void); static void missionsDessiner2D(void); static int missionsActif(void); static void succesVerifier(void);   /* succes.h */
static void progressionMaj(void);   /* progression.h */
static void tutoMaj(float dt); static void tutoDessiner2D(void);   /* tutos.h */
static void fetesMaj(float dt); static void feteDessiner2D(void); static void feteRencontre(int *esp);   /* fetes.h */
static int raidMaj(void); static void raidDessiner2D(void); static int raidActif(void);   /* raid.h */
static void vivantMaj(float dt); static void vivantPas(void); static void vivantApresCombat(int issue);   /* vivant.h */
static void tourAvantCarte(const char *carte); static void tourApresCarte(void); static void tourDessiner3D(void);   /* tour.h */
static int villagePassage(Passage *ps);   /* village.h : une porte fermée, la sortie de la maison */

/* voix.h (le visage de celui qui parle), emotes.h (la roue des gestes), reactions.h (les habitants réagissent), mode_photo.h */
static const char *dialogueDessiner(const char *s, int expr, const char *nomForce, float x, float y); static void dialogueMaj(void); static void combatVisagesDessiner(void);
static int emotesMaj(float dt); static void emotesDessiner2D(void); static int emotesActif(void); static void gesteMarche(void); static void jardinOutil(const PersoM *m, float angle); static void gesteBoutonDessiner(float x, float y, float r);
static void reactionsMaj(float dt); static void reactionsDessiner2D(void); static int reactionOccupe(const Habitant *h);
static int photoModeMaj(float dt); static int photoActif(void); static void photoCamera(V3 *oeil, V3 *cible); static void photoDessiner3D(void); static void photoApres3D(void); static void photoDessiner2D(void);
static void gesteQui(int geste, float duree); static void gestesDebut(Habitant *h);   /* gestes.h */

static void dire(const char *s) {
    if (M.nlignes >= 16) return;
    char *l = M.lignes[M.nlignes]; snprintf(l, 220, "%s", s);
    M.exprs[M.nlignes++] = (signed char)exprEtiquette(l);        /* « [colere] … » : le visage de celui qui parle (visage.h) */
}
/* dire un texte d'Animone 2D : « ligne 1|ligne 2 », avec le nom de celui qui parle (sauf s'il est vide) */
static void direTexte(const char *nom, const char *t) {
    char b[1200]; snprintf(b, sizeof b, "%s", t);
    for (char *l = b; l; ) {
        char *f = strchr(l, '|'); if (f) *f++ = 0;
        if (*l) { char x[240]; if (nom && nom[0]) snprintf(x, sizeof x, "%s : %s", nom, l); else snprintf(x, sizeof x, "%s", l); dire(x); }
        l = f;
    }
}
static void infoBreve(const char *s) { snprintf(M.info, sizeof M.info, "%s", s); M.infoT = 2.5f; }

static void promeneursPlacer(float jx, float jz); static void promeneursMaj(float dt); static void promeneursDessiner(void);
static struct { int on; float dx, dz; } GLI;      /* on glisse sur la glace (glisser) */
static int quetes3dMaj(float dt); static void quetes3dDessiner3D(void); static void quetes3dDessiner2D(void); static int q3Fouiller(void); static void q3Fait(const char *quoi, const Mon *m);   /* quetes3d.h */
static void mondeEntrer(const char *carte0, float x, float z) {
    char carte[64]; snprintf(carte, sizeof carte, "%s", carte0);      /* une copie, comme dans carteCharger */
    static char promCarte[40];          /* la carte où les promeneurs sont placés (au retour d'un combat, ils restent) */
    int neuve = strcmp(C.id, carte) != 0;
    if (neuve) tourAvantCarte(carte);   /* la Tour des défis : une nouvelle montée (tour.h) */
    if (neuve && !carteCharger(carte)) { infoBreve("Carte introuvable"); return; }
    if (x < 0 && C.aDepart) { x = C.departX; z = C.departZ; }   /* un passage sans case d'arrivée : le départ de la carte */
    if (neuve) { sauvagesCarte(); rochersCharger(); scenesCarte(); vieCarte(); tourApresCarte(); }   /* les rochers poussés reprennent leur place ; une scène en cours s'arrête */
    if (strcmp(promCarte, C.id)) { promeneursPlacer(x, z); snprintf(promCarte, sizeof promCarte, "%s", C.id); }
    snprintf(P.carte, sizeof P.carte, "%s", carte);
    if (x >= C.L) x = C.L - 1.5f;       /* une vieille carte gardée sur le NAS est plus petite que la nouvelle : on arrive quand même à sa sortie est */
    if (z >= C.H) z = C.H - 1.5f;
    M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)floorf(x); M.caseZ = (int)floorf(z);
    M.ntrace = 0; M.suiv = v3(x, hauteurSol(x, z), z + 0.8f); M.banniere = 3.0f; M.pasSansRencontre = 2;
    M.surf = 0; PHYS_EAU = 0; GLI.on = 0; if (C.interieur) M.monture = 0;
    if (neuve && C.sombre) { int e = eclaireur(); char b[120];       /* une grotte sombre (comme Animone 2D) */
        if (e) snprintf(b, sizeof b, "Il fait noir... %s éclaire le chemin !", P.equipe[e - 1].surnom); else snprintf(b, sizeof b, "Il fait tout noir ! Un Animone Flamme ou Étincelle t'aiderait à y voir.");
        infoBreve(b); M.infoT = 4; }
    { char v[48]; snprintf(v, sizeof v, "visite:%s", C.id); poserDrap(v); }   /* « visite:<carte> » ouvre certaines barrières */
    histoireCarte(); transportsPose(neuve);      /* encore dans la barque ? (transports.h) */
    ETAT = E_MONDE;
}
/* où et comment se dessine l'Animone qui suit : pas s'il nous porte ; sur l'eau, seuls ceux qui nagent, volent ou planent viennent */
static int suiveurVisible(void) {
    if (!P.n || jeux3dSansSuiveur() || transportsSansSuiveur()) return 0;
    int t = vieSuiveur(); if ((M.monture || M.surf) && t == M.montureQui) return 0;
    if (!M.surf) return 1;
    int a = allureDe(&ESP[P.equipe[t].esp]); return ESP[P.equipe[t].esp].nage || a == AL_VOLE || a == AL_PLANE || a == AL_NAGE || a == AL_AILES;
}
static V3 cameraCible(void) { return v3(M.x, M.y + 0.8f, M.z); }
static V3 cameraOeil(V3 *cible) {
    V3 t = cameraCible();
    if (photoActif()) { V3 o; photoCamera(&o, &t); if (cible) *cible = t; return o; }      /* le mode photo a sa caméra */
    { V3 o; if (jeux3dCamera(&o, &t)) { if (cible) *cible = t; return o; } }      /* un jeu de la Place des Jeux (jeux3d.h) */
    { V3 o; if (domaineCamera(&o, &t)) { if (cible) *cible = t; return o; } }      /* on arrange son domaine (domaine.h) */
    { V3 o; if (transportsCamera(&o, &t)) { if (cible) *cible = t; return o; } }  /* en petit train (transports.h) */
    if (cible) *cible = t;
    return cameraPosition(t, M.camAngle);
}
/* les vitesses (m/s) : jeu.json « deplacement » */
static float vitesseDe(const char *k, float def) { return (float)jnum(cJSON_GetObjectItem(JEU, "deplacement"), k, def); }
static int parler(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle);
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        if (h->cache || h->sorte == HB_PLAQUE || h->sorte == HB_MESSAGE || h->sorte == HB_SCENE || h->sorte == HB_LUMIERE) continue;
        float dx = h->x - M.x, dz = h->z - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d > (h->sorte == HB_BARRIERE ? 1.6f : 1.4f) || (dx * fx + dz * fz) / (d + 1e-4f) < 0.2f) continue;
        if (h->sorte == HB_PNJ || h->sorte == HB_DRESSEUR) h->angle = atan2f(-dx, -dz);
        M.angle = atan2f(dx, dz);
        M.nlignes = 0; M.ligne = 0;
        histoireParler(h);
        return 1;
    }
    return 0;
}
static int diffNiveau(int niv);
/* une rencontre peut-elle sortir maintenant ? mode : 0 dans les herbes, 1 dans les herbes rares, 2 à la pêche (comme Animone 2D) */
static int rencOk(int k, int mode) {
    int m = C.renc[k].moment;
    if (mode == 2) return m == RM_PECHE;
    switch (m) {
    case RM_TOUJOURS: return 1;
    case RM_JOUR: return !estNuit();
    case RM_NUIT: return estNuit();
    case RM_PLUIE: return !strcmp(C.meteo, "pluie") || !strcmp(C.meteo, "orage");
    case RM_NEIGE: return !strcmp(C.meteo, "neige");
    case RM_RARE: return mode == 1;
    case RM_DATE: return dateDans(C.renc[k].date);
    default: return 0;
    }
}
static int RENC_MODE = 0;      /* le mode de la rencontre en cours (combatDemarrer : plus de brillants dans les herbes rares) */
/* tire un Animone (comme Animone 2D, tirerRencontre) : son espèce et son niveau ; renvoie sa part sur 100 (petite = rare), 0 si personne */
static int rencPoids(int k); static int tauxIci(void); static int legRencontre(int mode, int *esp, int *niv); static void legDebut(void);   /* vivant.h */
static int tirerRencontre(int mode, int *esp, int *niv) {
    int total = 0; for (int i = 0; i < C.nrenc; i++) if (rencOk(i, mode)) total += rencPoids(i);     /* l'écosystème, l'événement en cours (vivant.h) */
    if (total <= 0) return 0;
    int r = rand() % total;
    for (int i = 0; i < C.nrenc; i++) {
        if (!rencOk(i, mode) || (r -= rencPoids(i)) >= 0) continue;
        *esp = C.renc[i].esp; if (mode != 2) feteRencontre(esp);   /* une fête : parfois un de ses Animones (fetes.h) */
        *niv = C.renc[i].min + (C.renc[i].max > C.renc[i].min ? rand() % (C.renc[i].max - C.renc[i].min + 1) : 0);
        int part = rencPoids(i) * 100 / total; return part < 1 ? 1 : part;
    }
    return 0;
}
/* tire un Animone et lance le combat (renvoie 1), sinon 0 */
static int lancerRencontre(int mode) {
    int esp, niv, leg = legRencontre(mode, &esp, &niv);     /* le Légendaire errant, dans sa zone (vivant.h) */
    if (!leg && !tirerRencontre(mode, &esp, &niv)) return 0;
    M.versCombat = 1; M.fondu = 0; M.flash = 0.6f; RENC_MODE = mode;
    combatDemarrer(esp, leg ? niv : diffNiveau(niv + ngBonus(1)));      /* la difficulté ajoute (ou ôte) des niveaux ; la Nouvelle partie+ aussi */
    if (leg) legDebut();
    RENC_MODE = 0;
    return 1;
}
static void essayerRencontre(void) {
    if (!C.herbe[M.caseZ][M.caseX] || !C.nrenc) return;
    if (!OPT.rencontres) {          /* coupées dans les options (souvent sans le vouloir, au doigt) : on le dit, une fois par carte */
        static char dit[48]; if (strcmp(dit, C.id)) { snprintf(dit, sizeof dit, "%s", C.id); infoBreve("Rencontres désactivées : Menu > Options > Rencontres"); }
        return;
    }
    if (M.pasSansRencontre > 0) { M.pasSansRencontre--; return; }
    if (P.repousse > 0) { if (--P.repousse == 0) infoBreve("L'effet du Répulsif s'est dissipé."); return; }
    if (rand() % 100 >= tauxIci()) return;
    lancerRencontre(C.herbe[M.caseZ][M.caseX] == 2 ? 1 : 0);
}

/* monter sur un Animone (Y), en descendre (comme Animone 2D : « Monter » dans le menu) */
static void montureBascule(void) {
    if (M.surf) return;
    if (M.monture) { M.monture = 0; infoBreve("Tu descends."); M.ntrace = 0; M.suiv = v3(M.x, M.y, M.z + .6f); return; }
    if (C.interieur) { infoBreve("Pas dans une maison !"); return; }
    int m = montureDispo(); if (m < 0) { infoBreve("Aucun Animone de ton équipe ne peut te porter."); return; }
    montureMonter(m);
}
/* le joueur marche vers (dx, dz) : une case d'eau juste devant, et un Animone qui nage ? */
static void surfEssayer(float dx, float dz) {
    if (M.surf) return;
    int x = (int)floorf(M.x + dx * .55f), z = (int)floorf(M.z + dz * .55f);
    if (x < 0 || z < 0 || x >= C.L || z >= C.H || C.bloque[z][x] != 2) return;
    int q = nageurDispo(); if (q < 0) return;
    M.surf = 1; PHYS_EAU = 1; M.monture = 0; M.montureQui = q; M.montLect = lecteurNeuf();
    char b[96]; snprintf(b, sizeof b, "%s te porte sur l'eau !", P.equipe[q].surnom); infoBreve(b);
}

/* sur la glace d'une carte « glisse » (la Grotte de Glace, comme Animone 2D) : un pas et on file tout droit, dans une des 8
   directions, jusqu'à ce qu'un obstacle nous arrête ou qu'on quitte la glace */
static int surGlace(void) { int x = (int)floorf(M.x), z = (int)floorf(M.z); return C.glisse && !M.surf && x >= 0 && z >= 0 && x < C.L && z < C.H && C.sol[z][x] == 'i'; }
static int glisser(float vx, float vz, float l, float dt) {
    if (!surGlace()) { GLI.on = 0; return 0; }
    if (!GLI.on) {
        if (l < .35f) return 0;
        float a = floorf(atan2f(vz, vx) / (PI / 4) + .5f) * (PI / 4); GLI.on = 1; GLI.dx = cosf(a); GLI.dz = sinf(a);
        if (fabsf(GLI.dx) < .01f) GLI.dx = 0; if (fabsf(GLI.dz) < .01f) GLI.dz = 0;
    }
    float pas = 6.f * dt, x0 = M.x, z0 = M.z, cx = 0, cz = 0;
    if (!GLI.dx) cx = clampf(floorf(M.x) + .5f - M.x, -pas * .4f, pas * .4f);      /* on se recentre sur la rangée */
    if (!GLI.dz) cz = clampf(floorf(M.z) + .5f - M.z, -pas * .4f, pas * .4f);
    physDeplacer(&M.x, &M.z, GLI.dx * pas + cx, GLI.dz * pas + cz, 0.24f);
    M.angle = angleVers(M.angle, atan2f(GLI.dx, GLI.dz), clampf(dt * 12, 0, 1)); M.marche = 0; M.vitesse = 6;
    if ((M.x - x0) * GLI.dx + (M.z - z0) * GLI.dz < pas * .3f) { GLI.on = 0; M.vitesse = 0; }      /* arrêté par un obstacle */
    return 1;
}

/* on se promène : rien n'est ouvert par-dessus le monde (les boutons tactiles sont là) */
static int enPromenade(void) {
    return !M.nlignes && !MN.page && !minijeuActif() && !albumActif() && !missionsActif() && !raidActif() && !cartesActif() && !emotesActif() && !photoActif() && !jeux3dActif() && !transportsOccupe();
}
/* les boutons tactiles du zoom, sous « Menu » : k = 0 (+ : plus près) ou 1 (- : plus loin) */
static void zoomBoutonPos(int k, float *x, float *y, float *r) { *r = 34 * ECH; *x = ECR_L - (k ? 52 : 130) * ECH; *y = 136 * ECH; }
/* le bouton tactile des gestes (un visage), sous le zoom */
static void gesteBoutonPos(float *x, float *y, float *r) { *r = 34 * ECH; *x = ECR_L - 91 * ECH; *y = 214 * ECH; }
static void zoomBoutons(void) {
    if (photoActif()) return;
    if (!enPromenade()) { IN.zoomPlus = IN.zoomTenu = 0; return; }
    if (!TACTILE) return;
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && !DOIGTS[i].pince)       /* tenu : le zoom continue */
        for (int k = 0; k < 2; k++) {
            float x, y, r; zoomBoutonPos(k, &x, &y, &r);
            float dx = DOIGTS[i].x0 - x, dy = DOIGTS[i].y0 - y;
            if (dx * dx + dy * dy < r * r * 1.4f) IN.zoomTenu = k ? 1 : -1;
        }
}
/* prendre un passage ; fermé : on recule sur la case (ax, az) */
static void passagePrendre(int i, int ax, int az) {
    Passage ps = C.pass[i];
    if (villagePassage(&ps)) { M.x = ax + .5f; M.z = az + .5f; M.caseX = ax; M.caseZ = az; M.y = hauteurSol(M.x, M.z); return; }
    float a = M.camAngle;
    mondeEntrer(ps.carte, ps.vx + .5f, ps.vy + .5f);
    M.camAngle = a;
    P.x = M.x; P.z = M.z; sauvegarder();
}
/* la porte d'un bâtiment : on n'entre que sous la porte elle-même, pas en passant devant (portePoser, carte.h) */
static int porteDessous(const Passage *p, float x, float z) { return p->porteL > 0 && fabsf(x - p->porteX) < p->porteL && z <= p->porteZ && z > p->y - .8f; }
static int porteMaj(void) {
    for (int i = 0; i < C.npass; i++) if (porteDessous(&C.pass[i], M.x, M.z)) { passagePrendre(i, C.pass[i].x, C.pass[i].y); return 1; }
    return 0;
}
static void mondeMaj(float dt) {
    { static float tm = 0; if ((tm -= dt) <= 0) { tm = 1; meteoMaj(); } }      /* la météo change toutes les 3 heures (meteoMaj) */
    C.amb = ambianceMoment(C.ambBase);                                          /* l'heure qui passe : le soir, la nuit, l'aube */
    enligneMaj(dt);                                                             /* en ligne : où l'on est, et les autres joueurs */
    if (M.banniere > 0) M.banniere -= dt;
    if (M.infoT > 0) M.infoT -= dt;
    if (OPT.inverser) IN.cam = -IN.cam;
    if (MN.page == PG_APERCU) apercuEntrees();      /* l'Animopédia en 3D : tourner et zoomer l'Animone, pas la caméra (apercu3d.h) */
    zoomBoutons();                   /* zoomer, dézoomer : seulement en se promenant (pas dans un menu, un dialogue, un mini-jeu…) */
    cameraMaj(dt, &M.camAngle, cameraCible(), M.angle);
    if (voyageMaj(dt)) return;       /* en bateau ou en train (voyage.h) */
    if (transportsMaj(dt)) return;   /* un saut dans la barque, le petit train (transports.h) */
    if (cartesMaj(dt)) return;       /* le Duel d'Animones, par-dessus le monde (cartes.h) */
    dialogueMaj(); reactionsMaj(dt);  /* celui qui a fini de parler reprend son visage ; les habitants tout près réagissent */
    /* une conversation en cours */
    if (M.nlignes) {
        if (IN.a || IN.tap) {
            if (++M.ligne >= M.nlignes) {
                M.nlignes = 0;
                if (M.soigneApres) { gesteQui(GST_SOIGNE, 1.8f); soignerEquipe(); M.soigneApres = 0; infoBreve("Ton équipe est en pleine forme !"); }
                if (M.apresLignes) { void (*f)(void) = M.apresLignes; M.apresLignes = NULL; f(); }
            }
        }
        return;
    }
    if (minijeuMaj(dt)) return;      /* une borne de mini-jeu (minijeux.h) */
    if (jeux3dMaj(dt)) return;       /* un jeu de la Place des Jeux (jeux3d.h) */
    if (albumMaj()) return;          /* l'album photo (album.h) */
    if (photoModeMaj(dt)) return;    /* le mode photo (mode_photo.h) */
    if (emotesMaj(dt)) return;       /* la roue des gestes (emotes.h) */
    if (missionsMaj()) return;       /* le tableau des missions (succes.h) */
    if (raidMaj()) return;           /* le portail du raid (raid.h) */
    fetesMaj(dt);                    /* le cadeau de la fête, les événements du calendrier (fetes.h) */
    vivantMaj(dt);                   /* le monde vivant : le carnet des nouveaux, le retour des expéditions (vivant.h) */
    succesVerifier();                /* une médaille atteinte ? (succes.h) */
    progressionMaj();                /* les titres donnés par un drapeau (progression.h) */
    tutoMaj(dt);                     /* les tutoriels commencent et finissent tout seuls (tutos.h) */
    if (quetes3dMaj(dt)) return;     /* les étapes des quêtes, l'écran de fin de chapitre (quetes3d.h) */
    if (vieMaj(dt)) return;          /* un câlin, une question de la pension (vie.h) */
    if (histoireMaj(dt)) return;     /* une question, le carnet, un dresseur qui arrive */
    if (pecheMaj(dt)) return;        /* la pêche (peche.h) */
    if (enligneInteraction(dt)) return;   /* en ligne : inviter un joueur, une invitation reçue, un échange */
    /* les menus (menus.h) */
    if (MN.page) { menusMaj(dt); return; }
    if (IN.menu || (TACTILE && touche(ECR_L - 180 * ECH, 0, 180 * ECH, 100 * ECH))) { menuOuvrir(); return; }
    int actionA = IN.a || (TACTILE && touche(GAUCHER ? 0 : ECR_L - 230 * ECH, ECR_H - 230 * ECH, 230 * ECH, 230 * ECH));
    if (rocherTenu()) { if (actionA || IN.b) rocherLacher(); }      /* on tient un rocher : A ou B le lâche (histoire.h) */
    else if (actionA) { if (transportsInteragir()) return; if (enligneParler()) return; if (q3Fouiller()) return; if (parler() || M.nlignes || MN.page || pecheActive()) return; if (vieInteragir()) return; if (pecheEssayer()) return; }
    if (IN.y && !rocherTenu() && !barqueDans() && (M.monture || montureDispo() >= 0)) montureBascule();
    /* marcher, dans le sens de la caméra */
    float rx = cosf(M.camAngle), rz = -sinf(M.camAngle), fx = -sinf(M.camAngle), fz = -cosf(M.camAngle);
    float vx = rx * IN.mx - fx * IN.my, vz = rz * IN.mx - fz * IN.my, l = sqrtf(vx * vx + vz * vz);
    if (!M.monture || l <= .05f) montureAllure(dt, 0);      /* l'élan du galop revient */
    if (rocherTenirMaj(vx, vz, l, dt)) {}    /* les mains sur un rocher : le tirer, le pousser (histoire.h) */
    else if (barqueMaj(vx, vz, l, dt)) {}    /* on rame (transports.h) */
    else if (glisser(vx, vz, l, dt)) M.course = 0;
    else if (l > 0.05f) {
        M.course = IN.courir; gesteMarche();      /* marcher arrête le geste (emotes.h) */
        float v = (M.surf ? vitesseDe("surf", 4.2f) : M.monture ? vitesseDe("monture", 7.6f) * montureAllure(dt, 1) : vitesseDe(M.course ? "course" : "marche", M.course ? 5.6f : 3.4f)) * (l > 1 ? 1 : l) * platBonus(EP_VITESSE);
        surfEssayer(vx / l, vz / l);       /* de l'eau devant, et un Animone qui nage : il nous porte */
        M.angle = angleVers(M.angle, atan2f(vx, vz), clampf(dt * 12, 0, 1));
        physDeplacer(&M.x, &M.z, vx / (l > 1 ? l : 1) * v * dt, vz / (l > 1 ? l : 1) * v * dt, 0.24f);
        M.marche += dt * (M.course ? 15 : 11); M.vitesse = v;
        rocherPousser(vx / l, vz / l, dt);      /* contre un rocher : on le pousse */
    } else { M.marche = 0; M.vitesse = 0; M.course = 0; }
    M.y = physHauteur(M.y, M.x, M.z, dt);
    { int cx = (int)floorf(M.x), cz = (int)floorf(M.z);       /* revenu sur la terre ferme : on descend */
      if (M.surf && cx >= 0 && cz >= 0 && cx < C.L && cz < C.H && C.bloque[cz][cx] != 2) { M.surf = 0; PHYS_EAU = 0; M.ntrace = 0; M.suiv = v3(M.x, M.y, M.z); } }
    if ((M.monture || M.surf) && M.montureQui >= 0 && M.montureQui < P.n) {
        lecteurJouer(&M.montLect, &espece(P.equipe[M.montureQui].esp)->modele, M.vitesse <= 0 ? "attente" : M.monture || M.vitesse > 4 ? "course" : "marche");
        lecteurAvancer(&M.montLect, dt);
    }
    promeneursMaj(dt);
    duoMaj(dt);                      /* le joueur 2, à deux sur la même console (multi.h) */
    if (P.n) {   /* l'Animone qui suit : attente, marche ou course */
        int t = vieSuiveur(); Modele *mo = &espece(P.equipe[t].esp)->modele;
        const char *an = compagnonAnim();       /* en liberté (compagnon.h) */
        const char *al = allureMaj(&M.suivAl, &ESP[P.equipe[t].esp], an ? (!strcmp(an, "marche") ? 1.5f : 0) : M.vitesse, M.suivAngle, dt);      /* l'oiseau vole, le slime rebondit… (allures.h) */
        if (!an && M.vitesse > 0 && !M.course && !M.monture && strcmp(al, "course")) al = "marche";
        lecteurJouer(&M.suivLect, mo, an && M.suivAl.vol < .15f ? an : al);
        lecteurAvancer(&M.suivLect, dt);
    }
    /* la trace pour l'Animone qui suit */
    V3 p = v3(M.x, M.y, M.z);
    if (!M.ntrace || vlen(vsub(p, M.trace[M.ntrace - 1])) > 0.08f) {
        if (M.ntrace == 64) { memmove(M.trace, M.trace + 1, sizeof(V3) * 63); M.ntrace = 63; }
        M.trace[M.ntrace++] = p;
    }
    if (compagnonMaj(dt)) {}            /* l'Animone en liberté quand on s'arrête (compagnon.h) */
    else if (M.ntrace > (M.monture || M.surf ? 20 : 12)) {
        V3 but = M.trace[M.ntrace - (M.monture || M.surf ? 20 : 12)], d = vsub(but, M.suiv);
        if (vlen(d) > 0.02f) { M.suivAngle = angleVers(M.suivAngle, atan2f(d.x, d.z), clampf(dt * 10, 0, 1)); M.suivMarche += dt * 12; }
        M.suiv = vlerp(M.suiv, but, clampf(dt * 8, 0, 1));
        if (M.vitesse > 0) M.suivRepos = 0;                       /* arrêtés : il se tourne vers nous */
        else if ((M.suivRepos += dt) > .7f) M.suivAngle = angleVers(M.suivAngle, atan2f(M.x - M.suiv.x, M.z - M.suiv.z), clampf(dt * 5, 0, 1));
    }
    if (porteMaj()) return;             /* sous la porte d'un bâtiment : on entre */
    /* une nouvelle case : passage vers une autre carte, ou rencontre dans les hautes herbes */
    int cx = (int)floorf(M.x), cz = (int)floorf(M.z);
    if (cx != M.caseX || cz != M.caseZ) {
        int ax = M.caseX, az = M.caseZ;
        M.caseX = cx; M.caseZ = cz;
        histoireCase(cx, cz);
        vieCase();                   /* la pension, les œufs qui éclosent */
        vivantPas();                 /* le caractère « trouvaille » (vivant.h) */
        { static int pas = 0; if (++pas >= 60) { pas = 0; for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0) amiGain(&P.equipe[i], 1); } }   /* marcher ensemble rapproche */
        for (int i = 0; i < C.npass; i++) if (C.pass[i].porteL <= 0 && C.pass[i].x == cx && C.pass[i].y == cz) { passagePrendre(i, ax, az); return; }
        essayerRencontre();
    }
    if (ETAT == E_MONDE) sauvagesMaj(dt);      /* les Animones sauvages de la carte ; en toucher un lance le combat (sauvages.h) */
}

static void natureMaj(void); static void natureMiroir(M4 vue, M4 proj, V3 oeil, const Ambiance *a); static void natureDessiner3D(void); static void natureDessinerApres(void);   /* vie_nature.h */
static void gestesMaj(void);   /* gestes.h */
static void mondeDessiner3D(void) {
    gestesMaj();
    V3 cible, oeil = cameraOeil(&cible);
    Ambiance am = C.amb, *a = &am; natureBrume(a);      /* le brouillard au loin (nature.h) */
    if (PEINT.on) { am.ciel = peindre(am.ciel); am.cielHaut = peindre(am.cielHaut); am.brume = peindre(am.brume); }      /* un pays sans couleurs (quetes3d.h) */
    natureMaj();
    { Mon *q = P.n && EC.suiv && suiveurVisible() && nuitFacteur() > 0 ? &P.equipe[vieSuiveur()] : NULL;      /* le soir, un Animone Flamme, Étincelle ou Lumière qui suit éclaire un peu */
      int fl = q && aLeType(q, "flamme"), et = q && (aLeType(q, "etincelle") || aLeType(q, "lumiere"));
      LUM_SUIV = M.suiv; LUM_SUIVF = fl || et ? EC.suivF * nuitFacteur() * (fl ? lumVacille(3, 1) : 1) : 0; LUM_SUIVC = fl ? v3(1, .66f, .36f) : v3(1, .93f, .62f); }
    eclairagePreparer(v3(M.x, M.y, M.z), a->soleil, 0);      /* les ombres et les lumières (eclairage.h) */
    M4 proj = m4persp(50 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), vue = m4regard(oeil, cible, v3(0, 1, 0));
    natureMiroir(vue, proj, oeil, a);              /* le reflet dans l'eau, avant l'image */
    ciel(a->cielHaut, a->ciel); etoiles(nuitFacteur());
    lampePoser(v3(M.x, M.y + 1.7f, M.z));          /* l'Animone qui éclaire les grottes */
    natureScene(); scene3D(vue, proj, oeil, a);
    ANH.x = M.x; ANH.z = M.z; ANH.angle = M.angle;     /* les portes s'ouvrent devant lui (anime3d.h) */
    natureCiel(); dessinerCarte(); natureDessiner3D();
    if (jeux3dSansHeros() || transportsHeros()) {}      /* à dos d'Animone, en barque ou en train : dessiné par transports.h */
    else { joueurDessiner(v3(M.x, M.y, M.z), M.angle, M.marche); jardinOutil(&JOUEUR, M.angle); }
    promeneursDessiner(); sauvagesDessiner();
    enligneDessiner3D();
    duoDessiner3D();
    histoireDessiner3D();
    tourDessiner3D();
    quetes3dDessiner3D();
    jeux3dDessiner3D();
    vieDessiner3D(); compagnonDessiner3D(); transportsDessiner3D(); vieVillageDessiner3D();
    int t = vieSuiveur();
    photoDessiner3D();
    if (suiveurVisible() && !photoActif()) {
        Espece *e = espece(P.equipe[t].esp); float k = 0.62f * e->echelle, bob = e->modele.peau ? 0 : M.vitesse > 0 ? fabsf(sinf(M.suivMarche)) * 0.06f : sinf(TEMPS * 2.5f) * 0.015f;
        V3 s = v3(M.suiv.x, hauteurSol(M.suiv.x, M.suiv.z) + bob, M.suiv.z); float haut = 0; M4 al = allureMatrice(&M.suivAl, e, &haut);
        int ici = (int)floorf(M.suiv.x), la = (int)floorf(M.suiv.z), nage = M.surf && ici >= 0 && la >= 0 && ici < C.L && la < C.H && C.bloque[la][ici] == 2 && haut < .3f;
        if (nage) s.y -= .22f + haut;                /* il nage à côté de nous */
        dessinerMon(&P.equipe[t], e, m4mul(m4trans(s), m4mul(m4rotY(M.suivAngle), m4mul(al, m4echelle(v3(k, k, k))))), &M.suivLect, lodPourDistance(vlen(vsub(s, CAM))), 1, 1, 1, 1);
        if (!nage) dessinerOmbre(v3(s.x, s.y - bob, s.z), 0.3f * (1 - clampf(haut, 0, 1) * .3f));
    }
    dessinerEau(); natureDessinerApres();
    animesSoufflesDessiner();        /* la fumée des cheminées, les étincelles */
    pecheDessiner3D(); jeux3dApresEau();
    halosDessiner(v3(M.x, M.y, M.z));      /* les halos des lampes, les lucioles */
    dessinerMeteo();
    photoApres3D();                  /* le mode photo : le filtre et le cadre */
    albumApres3D();                  /* une photo : le monde seul, avant l'interface */
}
static void boiteDialogue(const char *s) {
    float w = ECR_L - 120 * ECH, h = 130 * ECH, x = 60 * ECH, y = ECR_H - h - 24 * ECH;
    if (*s) s = dialogueDessiner(s, M.nlignes && s == M.lignes[M.ligne] ? M.exprs[M.ligne] : -1, NULL, x, y);      /* le visage et le nom de celui qui parle (voix.h) */
    panneau(x, y, w, h);
    texteBloc(s, x + 28 * ECH, y + 22 * ECH, w - 56 * ECH, 27 * ECH, C4(0x2b2236, 1));
    if (fmodf(TEMPS, 1) < 0.6f) disque(x + w - 30 * ECH, y + h - 26 * ECH, 7 * ECH, C4(0xe8642c, 1));
}
static void barrePV(float x, float y, float w, float h, float f) {
    rectR(x, y, w, h, h / 2, C4(0xd9d3c5, 1));
    unsigned c = f > .5f ? 0x4cbf7a : f > .2f ? 0xf2c53d : 0xe0533d;
    if (f > 0) rectR(x, y, w * clampf(f, 0, 1), h, h / 2, C4(c, 1));
}
static int decorOuvert(void);      /* maison.h */
/* en haut à gauche : l'heure du jeu et le temps qu'il fait (demande de steve, 2026-12-24). Dans une maison ou une grotte : l'heure seule. */
static int heureMeteoVisible(void) { return enPromenade() && !decorOuvert(); }
static const char *meteoNom(const char **ico) {
    static const char *T[][3] = {{"pluie", "Pluie", "meteo-pluie"}, {"orage", "Orage", "meteo-orage"}, {"neige", "Neige", "meteo-neige"}, {"brume", "Brume", "meteo-brume"}, {"vent", "Vent", "meteo-vent"},
        {"petales", "Pétales", "meteo-petales"}, {"feuilles", "Feuilles", "meteo-feuilles"}, {"lucioles", "Lucioles", "meteo-lucioles"}, {"soleil", "Grand soleil", "soleil"}};
    *ico = estNuit() ? "lune" : "soleil";
    if (!natureDehors()) return "";
    for (int i = 0; i < (int)(sizeof T / sizeof *T); i++) if (!strcmp(C.meteo, T[i][0])) { *ico = T[i][2]; return T[i][1]; }
    return estNuit() ? "Nuit claire" : "Beau temps";
}
static void heureTexte(char *b, size_t n) { int m = (int)(heureJeu() * 60 + .01f) % 1440; snprintf(b, n, "%d h %02d", m / 60, m % 60); }
static void heureMeteoDessiner(void) {
    if (!heureMeteoVisible()) return;
    const char *ico, *nom = meteoNom(&ico); char h[16]; heureTexte(h, sizeof h);
    float x = 12 * ECH, y = 10 * ECH, ht = 46 * ECH, lh = largeurTexte("00 h 00", 24 * ECH), w = 50 * ECH + lh + (nom[0] ? 24 * ECH + largeurTexte(nom, 20 * ECH) : 0) + 16 * ECH;
    rectR(x, y + 3 * ECH, w, ht, ht / 2, C4(0x000000, .2f)); rectR(x, y, w, ht, ht / 2, C4(0xb98448, .95f)); rectR(x + 2.5f * ECH, y + 2.5f * ECH, w - 5 * ECH, ht - 5 * ECH, ht / 2 - 2.5f * ECH, C4(0xfffaf0, .95f));
    uiIco(ico, x + 27 * ECH, y + ht / 2, 36 * ECH, 1);
    texteC(h, x + 50 * ECH + lh / 2, y + 9 * ECH, 24 * ECH, C4(0x5a3a1c, 1));
    if (nom[0]) { float s = x + 50 * ECH + lh + 12 * ECH; disque(s, y + ht / 2, 2.6f * ECH, C4(0xd9a877, 1)); texte(nom, s + 12 * ECH, y + 11 * ECH, 20 * ECH, C4(0x8a5a2b, 1)); }
}
static void mondeDessiner2D(void) {
    if (M.banniere > 0 && !photoActif()) {
        float a = clampf(M.banniere, 0, 1), w = largeurTexte(C.nom, 30 * ECH) + 70 * ECH;
        rectR(ECR_L / 2 - w / 2, 18 * ECH, w, 52 * ECH, 26 * ECH, C4(0x8a5a2b, a));
        rectR(ECR_L / 2 - w / 2 + 3 * ECH, 18 * ECH, w - 6 * ECH, 48 * ECH, 24 * ECH, C4(0xf3d49a, a));
        texteC(C.nom, ECR_L / 2, 26 * ECH, 30 * ECH, C4(0x5a3a1c, a));
    }
    if (M.infoT > 0) {
        float a = clampf(M.infoT, 0, 1), w = largeurTexte(M.info, 24 * ECH) + 50 * ECH;
        rectR(ECR_L / 2 - w / 2, 86 * ECH, w, 44 * ECH, 22 * ECH, C4(0x2a2438, .85f * a));
        texteC(M.info, ECR_L / 2, 94 * ECH, 24 * ECH, C4(0xffffff, a));
    }
    recusDessiner(ETAT == E_MONDE && !MN.page && !minijeuActif() && !albumActif() && !missionsActif() && !raidActif() && !cartesActif() && !photoActif());      /* ce qu'on vient de recevoir (icones.h) */
    if (TACTILE && enPromenade()) {
        float ax = GAUCHER ? 115 * ECH : ECR_L - 115 * ECH;     /* gaucher : le bouton A à gauche, le bâton à droite */
        int deco = decorOuvert();                                 /* en décorant : ses propres boutons sont à ces places, seul le zoom reste */
        if (!deco) {
        disque(ax, ECR_H - 115 * ECH, 78 * ECH, C4(0x5a3a1c, .35f)); disque(ax, ECR_H - 115 * ECH, 72 * ECH, C4(0xf6e1b5, .9f));
        texteC("A", ax, ECR_H - 145 * ECH, 50 * ECH, C4(0x5a3a1c, 1));
        rectR(ECR_L - 166 * ECH, 14 * ECH, 150 * ECH, 74 * ECH, 24 * ECH, C4(0xf6e1b5, .9f)); texteC("Menu", ECR_L - 91 * ECH, 32 * ECH, 32 * ECH, C4(0x5a3a1c, 1)); }
        for (int k = 0; k < 2; k++) {                             /* zoomer, dézoomer (tenir le bouton) */
            float x, y, r; zoomBoutonPos(k, &x, &y, &r);
            disque(x, y, r + 3 * ECH, C4(0x5a3a1c, .35f)); disque(x, y, r, C4(0xf6e1b5, .9f));
            texteC(k ? "-" : "+", x, y - 24 * ECH, 44 * ECH, C4(0x5a3a1c, 1));
        }
        if (!deco) { float x, y, r; gesteBoutonPos(&x, &y, &r); disque(x, y, r + 3 * ECH, C4(0x5a3a1c, .35f)); disque(x, y, r, C4(0xf6e1b5, .9f)); gesteBoutonDessiner(x, y, r); }
        for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].cote == 0) {
            disque(DOIGTS[i].x0, DOIGTS[i].y0, 70 * ECH, C4(0xffffff, .18f)); disque(DOIGTS[i].x, DOIGTS[i].y, 30 * ECH, C4(0xffffff, .45f));
        }
    }
    heureMeteoDessiner();            /* l'heure et la météo, en haut à gauche */
    feteDessiner2D();                /* le bandeau de la fête du moment (fetes.h) */
    enligneDessiner2D();
    duoDessiner2D();
    histoireDessiner2D();
    pecheDessiner2D();
    vieDessiner2D(); transportsDessiner2D(); vieVillageDessiner2D();
    reactionsDessiner2D();           /* les bulles des habitants (reactions.h) */
    quetes3dDessiner2D();            /* la quête suivie, « Étape réussie », la fin d'un chapitre (quetes3d.h) */
    if (M.nlignes) boiteDialogue(M.lignes[M.ligne]);
    menusDessiner();
    enligneInteractionDessiner();
    minijeuDessiner2D(); jeux3dDessiner2D();
    photoDessiner2D(); emotesDessiner2D();
    albumDessiner2D();
    missionsDessiner2D();
    raidDessiner2D();
    tutoDessiner2D();
    voyageDessiner2D();              /* le voyage en bateau ou en train (voyage.h) */
    cartesDessiner2D();              /* le Duel d'Animones (cartes.h) : par-dessus tout */
}
#include "promeneurs.h"
