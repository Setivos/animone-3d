/* vivant.h — le monde vivant, comme Animone 2D (vivant.h) : ce qui ne demande pas le NAS.
   Le caractère et le carnet de vie de chaque Animone (arrivé le…, à…, ses victoires, ses rubans, inséparables depuis…),
   ses répliques quand on lui fait un câlin, les trouvailles des curieux en marchant, les rubans (un exploit : toute l'équipe ;
   100 victoires…), les variantes de cartes après un exploit, et les expéditions (menu → Vie au village → Expéditions).
   Les réglages sont dans vivant_donnees.h (contenu/vivant.json). Inclus après tutos.h. */
#pragma once

/* ---------------------------------------------------------------- petits outils */
static int dateInt(void) { char j[12]; jourCourant(j, sizeof j); int a = 0, m = 0, d = 0; sscanf(j, "%d-%d-%d", &a, &m, &d); return a * 10000 + m * 100 + d; }
static void dateTexte(int d, char *out, size_t n) {
    static const char *MOIS[12] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre", "novembre", "décembre"};
    int m = (d / 100) % 100; if (d <= 0 || m < 1 || m > 12) { snprintf(out, n, "un jour"); return; }
    snprintf(out, n, "le %d %s %d", d % 100, MOIS[m - 1], d / 10000);
}

/* ---------------------------------------------------------------- un Animone nous rejoint : caractère, date, lieu */
static void monArrive(Mon *m, const char *lieu) {
    if (!m || m->nee) return;
    m->car = carHasard(); m->nee = dateInt(); snprintf(m->lieu, sizeof m->lieu, "%s", lieu && lieu[0] ? lieu : C.nom);
    int pv = m->pv, plein = m->pv >= m->pvmax; calculerStats(m); m->pv = plein ? m->pvmax : pv > m->pvmax ? m->pvmax : pv;
}
/* tous ceux qui n'ont pas encore de carnet (après une capture, un œuf, un cadeau, un échange…) */
static void monArriveTous(void) {
    for (int i = 0; i < P.n; i++) if (!P.equipe[i].nee) monArrive(&P.equipe[i], NULL);
    if (P.nres && !P.reserve[P.nres - 1].nee) monArrive(&P.reserve[P.nres - 1], NULL);
}

/* ---------------------------------------------------------------- les rubans */
static int rubA(const Mon *m, const char *id) { char k[40]; snprintf(k, sizeof k, ",%s,", id); char l[140]; snprintf(l, sizeof l, ",%s,", m->rub); return strstr(l, k) != NULL; }
static int rubDonner(Mon *m, int r) {
    if (r < 0 || r >= VIV.nrub || rubA(m, VIV.rub[r].id)) return 0;
    size_t l = strlen(m->rub); if (l + strlen(VIV.rub[r].id) + 2 >= sizeof m->rub) return 0;
    snprintf(m->rub + l, sizeof m->rub - l, "%s%s", l ? "," : "", VIV.rub[r].id);
    char b[140]; snprintf(b, sizeof b, "%s reçoit le ruban « %s » !", m->surnom, VIV.rub[r].nom); infoBreve(b); return 1;
}
static void rubansDrapeau(const char *d) {
    vivantCharger();
    for (int r = 0; r < VIV.nrub; r++) if (VIV.rub[r].drapeau[0] && !strcmp(VIV.rub[r].drapeau, d))
        for (int i = 0; i < P.n; i++) rubDonner(&P.equipe[i], r);
}
static void rubansVictoire(Mon *m) {
    vivantCharger();
    for (int r = 0; r < VIV.nrub; r++) if (VIV.rub[r].victoires > 0 && m->vict >= VIV.rub[r].victoires) rubDonner(m, r);
}
static const char *rubNom(const char *id) { for (int r = 0; r < VIV.nrub; r++) if (!strcmp(VIV.rub[r].id, id)) return VIV.rub[r].nom; return id; }

/* ---------------------------------------------------------------- le carnet de vie (Équipe → fiche → haut / bas) */
static void carnetTexte(const Mon *m, char *b, size_t n) {
    size_t l = 0; char d[40]; const Caractere *c = carDe(m->car);
    #define AJ(...) do { if (l < n) l += (size_t)snprintf(b + l, n - l, __VA_ARGS__); } while (0)
    dateTexte(m->nee, d, sizeof d);
    if (m->nee > 0) AJ("%s est arrivé %s, à %s.", m->surnom, d, m->lieu[0] ? m->lieu : "un endroit oublié");
    else AJ("%s t'accompagne depuis le tout début de l'aventure.", m->surnom);
    if (c) { static const char *SN[ST_N] = {"des PV", "de l'attaque", "de la défense", "de la vitesse"};
        AJ("|Caractère : %s. Il a un peu plus %s", c->nom, c->plus >= 0 ? SN[c->plus] : "de tout");
        AJ("%s%s.", c->moins >= 0 ? " et un peu moins " : "", c->moins >= 0 ? SN[c->moins] : "");
        if (c->aime > 0) AJ(" %s", AI_TXT[c->aime]); }
    AJ("|Victoires : %d.", m->vict);
    if (m->ami5) { dateTexte(m->ami5, d, sizeof d); AJ(" Vous êtes inséparables depuis %s.", d); }
    if (m->rub[0]) {
        AJ("|Ses rubans :"); char t[140]; snprintf(t, sizeof t, "%s", m->rub); int k = 0;
        for (char *r = strtok(t, ","); r; r = strtok(NULL, ",")) AJ("%s %s", k++ ? "," : "", rubNom(r));
        AJ(".");
    } else AJ("|Pas encore de ruban : les grands exploits en donnent un à toute l'équipe.");
    if (m->teinte) AJ("|Sa couleur : %s.", m->lignee[0] ? m->lignee : "une couleur rare");
    #undef AJ
}
static void carnetDessiner(const Mon *m, float x, float y, float w) {
    char b[1800]; carnetTexte(m, b, sizeof b);
    rectR(x, y, 110 * ECH, 110 * ECH, 18 * ECH, C4(0xf3ead9, 1)); image2D(icone(m->esp), x + 5 * ECH, y + 5 * ECH, 100 * ECH, 100 * ECH, 1);
    texte(m->surnom, x + 130 * ECH, y + 10 * ECH, 30 * ECH, C4(0x2f4030, 1));
    texte("Carnet de vie", x + 130 * ECH, y + 52 * ECH, 21 * ECH, C4(0x8a5a2b, 1));
    float yy = y + 130 * ECH;
    for (char *p = b; p && *p; ) { char *f = strchr(p, '|'); if (f) *f++ = 0;
        yy += texteBloc(p, x, yy, w, 22 * ECH, C4(0x2f4030, 1)) * 22 * ECH * 1.3f + 12 * ECH; p = f; }
}

/* ---------------------------------------------------------------- le caractère : ce qu'il dit, ce qu'il aime */
static int carReplique(const Mon *m, char *out, size_t n) {
    const Caractere *c = carDe(m->car); if (!c || !c->nrepl) return 0;
    snprintf(out, n, c->repl[rand() % c->nrepl], m->surnom); return 1;
}
/* à chaque pas : un Animone « trouvaille » ramasse parfois quelque chose */
static void vivantPas(void) {
    int sv = premierDebout(); if (sv < 0 || !ecranLibre()) return;
    Mon *m = &P.equipe[sv];
    if (carAime(m->car, AI_TROUVAILLE) && rand() % 400 == 0) {
        static const char *T[] = {"baie-douce", "bulle", "baie-douce", "super-bulle"};
        const char *id = T[rand() % 4]; sacAjouter(id, 1);
        char b[120]; snprintf(b, sizeof b, "%s a trouvé : %s !", m->surnom, nomObjet(id)); infoBreve(b);
    }
}

/* ---------------------------------------------------------------- après chaque combat (combat.h, combatFinir) */
static void legApresCombat(int issue); static void vivPousser(const char *quoi, cJSON *corps);
static void vivantApresCombat(int issue) {
    Mon *m = B.moi >= 0 && B.moi < P.n ? &P.equipe[B.moi] : NULL;
    if (m && issue == 1) { m->vict++; rubansVictoire(m); if (carAime(m->car, AI_VICTOIRE)) amiGain(m, 4); }
    if (issue == 4) {
        monArriveTous();
        if (!B.leg && !B.dresseur) { cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "carte", C.id); cJSON_AddStringToObject(c, "esp", ESP[B.sauvage.esp].id);
            vivPousser("vivant_capture", c); }       /* l'écosystème : il se fait un peu plus rare ici */
    }
    legApresCombat(issue);                           /* le Légendaire errant */
}

/* ---------------------------------------------------------------- une variante de carte (après un exploit) : cartes/<variante>.json, si elle existe (carte.h) */
static int carteVariante(const char *id, char *out, size_t n) {
    vivantCharger();
    for (int k = VIV.nvar - 1; k >= 0; k--) if (!strcmp(VIV.var[k].carte, id) && VIV.var[k].drapeau[0] && aDrap(VIV.var[k].drapeau) && VIV.var[k].variante[0]) {
        char rel[160]; snprintf(rel, sizeof rel, "cartes/%s.json", VIV.var[k].variante);
        cJSON *j = lireJSON(rel); if (!j) continue; cJSON_Delete(j);
        snprintf(out, n, "%s", rel); return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- les expéditions (menu → Vie au village → Expéditions) */
static const char *EXP_CARTES[] = {
    "%s a eu peur d'un rocher, mais %s l'a consolé.", "%s et %s ont fait la course jusqu'au sommet. Égalité !",
    "%s a trouvé un trésor sous une souche, pendant que %s faisait le guet.", "La nuit, %s a raconté des histoires ; %s s'est endormi le premier.",
    "%s voulait goûter toutes les baies. %s l'en a empêché, ouf !", "%s a montré le chemin, %s a porté les provisions.",
    "%s a fait un nouvel ami dans les herbes. %s était un peu jaloux.", "%s et %s ont regardé le coucher de soleil, sans rien dire."};
static struct { int duree, zone, coche[MAX_RESERVE]; int liste[MAX_RESERVE], n; int annonce; } EXP;
static int expDuree(void) { return P.expDuree > 0 ? P.expDuree : 2; }
static int expQui(int *l) { int n = 0; for (int i = 0; i < P.nres && n < 6; i++) if (P.reserve[i].ranch == 3) l[n++] = i; return n; }
static int expTerminee(void) { return P.expActive && (double)time(NULL) >= P.expFin; }
static int duelCarteTrouvee(char *nom, size_t n);   /* cartes.h : une carte commune du Duel, ajoutée à la collection */
static void expRetour(void) {
    int l[6], n = expQui(l);
    unsigned g = (unsigned)P.expDebut * 2654435761u + 7;
    #define EXR() (g = g * 1103515245u + 12345u, (int)((g >> 8) & 0x7fffff))
    int h = expDuree(); int rolls = h <= 2 ? 2 : h <= 8 ? 4 : 7;
    int types[MAX_TYPES] = {0}, nt = 0, amis = 0;
    for (int k = 0; k < n; k++) { Mon *m = &P.reserve[l[k]]; Espece *e = &ESP[m->esp];
        for (int q = 0; q < e->ntypes; q++) { int t = typeIdx(e->types[q]); if (t >= 0 && !types[t]) { types[t] = 1; nt++; } } amis += m->ami; }
    rolls += nt / 2 + (n ? amis / n : 0) / 120;
    char b[1600]; size_t lb = 0; int pieces = 60 * h * (n ? n : 1);
    #define AJ(...) do { if (lb < sizeof b) lb += (size_t)snprintf(b + lb, sizeof b - lb, __VA_ARGS__); } while (0)
    AJ("Ton équipe est rentrée de %s !", P.expNom[0] ? P.expNom : "son expédition");
    if (n >= 2) { char t[200]; snprintf(t, sizeof t, EXP_CARTES[EXR() % 8], P.reserve[l[0]].surnom, P.reserve[l[1]].surnom); AJ("|Sur la carte postale : « %s »", t); }
    else if (n == 1) { char t[200]; if (!carReplique(&P.reserve[l[0]], t, sizeof t)) snprintf(t, sizeof t, "%s a bien profité du voyage.", P.reserve[l[0]].surnom); AJ("|Sur la carte postale : « %s »", t); }
    static const char *DEF[] = {"baie-douce", "bulle", "super-bulle", "baie-douce", "biscuit-calin"};
    char trouve[400] = ""; size_t lt = 0;
    for (int r = 0; r < rolls; r++) {
        const char *id = VIV.nexpObj ? VIV.expObj[EXR() % VIV.nexpObj] : DEF[EXR() % 5];
        if (!objetDe(id) && !strstr(id, "bulle")) continue; sacAjouter(id, 1);
        if (lt < sizeof trouve - 40) lt += (size_t)snprintf(trouve + lt, sizeof trouve - lt, "%s%s", lt ? ", " : "", nomObjet(id));
    }
    P.argent += pieces;
    AJ("|Ils rapportent %d pièces%s%s.", pieces, trouve[0] ? " et : " : "", trouve);
    carteMondeCharger(); int z = cmIdx(P.expCarte);
    if (z >= 0 && CM.z[z].nesp && P.noeufs < 3 && EXR() % 100 < VIV.expOeuf * h / 8 + 1) {
        int e = especeDeBase(CM.z[z].esp[EXR() % CM.z[z].nesp]);
        if (e >= 0) { int k = P.noeufs++; memset(&P.oeufs[k], 0, sizeof P.oeufs[k]); snprintf(P.oeufs[k].esp, sizeof P.oeufs[k].esp, "%s", ESP[e].id);
            P.oeufs[k].pas = OEUF_PAS; P.oeufs[k].brillant = EXR() % OEUF_BRILLANT == 0;
            AJ("|Et... un œuf ! Garde-le avec toi, il éclora en marchant."); }
    }
    if (EXR() % 100 < VIV.expCarte) { char cn[48]; if (duelCarteTrouvee(cn, sizeof cn)) AJ("|Ils ont aussi trouvé une carte du Duel : %s !", cn); }   /* cartes.h */
    for (int k = 0; k < n; k++) { Mon *m = &P.reserve[l[k]]; m->ranch = 0;
        if (m->niv < 100) { m->xp += h * m->niv * 6; while (m->niv < 100 && m->xp >= xpPourNiveau(m->niv + 1)) { m->niv++; calculerStats(m); } m->pv = m->pvmax; }
        amiGain(m, 2 + h / 4); }
    #undef EXR
    #undef AJ
    P.expActive = 0; P.st[MI_JOUER]++; EXP.annonce = 0; sauvegarder();
    MN.page = PG_AUCUNE; M.nlignes = 0; M.ligne = 0; direTexte("Expédition", b);
}
static void expRappel(int c) {
    if (c != 0) return;
    int l[6], n = expQui(l); for (int k = 0; k < n; k++) P.reserve[l[k]].ranch = 0;
    P.expActive = 0; sauvegarder(); infoBreve("Ton équipe est rentrée, sans rien rapporter.");
}
/* la liste des zones où partir : déjà visitées, avec des Animones */
static int expZones(int *l) {
    carteMondeCharger(); int n = 0;
    for (int i = 0; i < CM.n && n < CM_MAX; i++) if (!CM.z[i].parent[0] && CM.z[i].nesp && cmVisitee(i)) l[n++] = i;
    return n;
}
static void expDureeChoisie(int c) {
    if (c < 0 || c > 2) return;
    EXP.duree = c;
    int l[CM_MAX]; if (!expZones(l)) { M.nlignes = 0; dire("Il faut d'abord visiter une zone où vivent des Animones."); return; }
    menuOuvrir(); pageOuvrir(PG_EXPED); EXP.zone = -1; EXP.n = 0;
}
static void expeditionsOuvrir(void) {
    vivantCharger(); MN.page = PG_AUCUNE; M.nlignes = 0; M.ligne = 0;
    if (!VIV.expActif) { dire("Les expéditions ne sont pas ouvertes pour le moment."); return; }
    if (P.expActive) {
        if (expTerminee()) { expRetour(); return; }
        int reste = (int)(P.expFin - (double)time(NULL)); char b[240];
        snprintf(b, sizeof b, "Ton équipe explore %s. Retour dans %dh%02d.", P.expNom, reste / 3600, (reste / 60) % 60);
        static const char *ch[2] = {"Les rappeler (sans rien)", "Attendre"};
        vieQuestion(b, ch, 2, expRappel); return;
    }
    int libres = 0; for (int i = 0; i < P.nres; i++) if (!P.reserve[i].ranch) libres++;
    if (!libres) { dire("Il faut des Animones dans ta réserve (pas au ranch) pour partir en expédition."); return; }
    static char d[3][40]; static const char *ch[4];
    for (int k = 0; k < 3; k++) { snprintf(d[k], sizeof d[k], "%d heure%s", VIV.expDurees[k], VIV.expDurees[k] > 1 ? "s" : ""); ch[k] = d[k]; } ch[3] = "Annuler";
    dire("Envoie des Animones de ta réserve explorer le monde : ils rapportent des objets, des pièces, parfois un œuf, et une carte postale.");
    vieQuestion("Combien de temps ?", ch, 4, expDureeChoisie);
}
static void expPartir(void) {
    int n = 0;
    for (int k = 0; k < EXP.n; k++) if (EXP.coche[k]) { int r = EXP.liste[k]; if (r >= 0 && r < P.nres) { P.reserve[r].ranch = 3; n++; } }
    if (!n) return;
    compter("expedition", 1);
    P.expActive = 1; P.expDebut = (double)time(NULL); P.expDuree = VIV.expDurees[EXP.duree]; P.expFin = P.expDebut + P.expDuree * 3600.0;
    snprintf(P.expCarte, sizeof P.expCarte, "%s", CM.z[EXP.zone].carte); snprintf(P.expNom, sizeof P.expNom, "%s", CM.z[EXP.zone].nom);
    sauvegarder(); MN.page = PG_AUCUNE;
    char b[220]; snprintf(b, sizeof b, "Bon voyage ! Ton équipe part pour %s. Retour dans %d heure%s (même jeu éteint).", P.expNom, P.expDuree, P.expDuree > 1 ? "s" : "");
    M.nlignes = 0; M.ligne = 0; direTexte("Expédition", b);
}
static int expCochees(void) { int n = 0; for (int k = 0; k < EXP.n; k++) n += EXP.coche[k]; return n; }

/* la page des expéditions : d'abord la zone, puis qui part (plusieurs à cocher) ; X / + : partir */
enum { AV_NOUVELLES, AV_LEGENDE, AV_EXPEDITION, AV_CHANTIER, AV_MARCHE, AV_TRESOR, AV_RELACHER, AV_ROUTE, AV_SCELLE, AV_STUDIO, AV_COULEURS, AV_N };
static void routeOuvrir(void); static void scelleOuvrir(void); static void cartesPersoOuvrir(void); static int cartesAventureInfo(int quoi, char *b, size_t n);   /* route.h, cartes.h */
static int aventuresLignes(void); static int aventuresMaj(int retour); static int aventuresDessiner(void);
static int vivantLignes(void) {
    { int n = aventuresLignes(); if (n >= 0) return n; }
    if (MN.page != PG_EXPED) return -1;
    if (EXP.zone < 0) { int l[CM_MAX]; return expZones(l); }
    return EXP.n + 1;          /* la dernière ligne : « Partir » */
}
static int vivantMajPage(int retour) {
    { int r = aventuresMaj(retour); if (r >= 0) return r; }
    if (MN.page != PG_EXPED) return -1;
    if (EXP.zone < 0) {
        int l[CM_MAX], n = expZones(l);
        if (retour) { pageOuvrir(PG_AVENTURES); MN.sel = AV_EXPEDITION; return 1; }
        if (IN.a && MN.sel < n) {
            EXP.zone = l[MN.sel]; EXP.n = 0; memset(EXP.coche, 0, sizeof EXP.coche);
            for (int i = 0; i < P.nres && EXP.n < MAX_RESERVE; i++) if (!P.reserve[i].ranch) EXP.liste[EXP.n++] = i;
            MN.sel = 0; MN.premier = 0;
        }
        return 1;
    }
    if (retour) { EXP.zone = -1; MN.sel = 0; MN.premier = 0; return 1; }
    if (!IN.a) return 1;
    if (MN.sel >= EXP.n) {     /* Partir */
        if (!expCochees()) { snprintf(MN.msg, sizeof MN.msg, "Choisis au moins un Animone."); MN.msgT = 2; return 1; }
        expPartir(); return 1;
    }
    if (!EXP.coche[MN.sel] && expCochees() >= VIV.expEquipe) { snprintf(MN.msg, sizeof MN.msg, "%d Animones au plus.", VIV.expEquipe); MN.msgT = 2; return 1; }
    EXP.coche[MN.sel] ^= 1;
    return 1;
}
static int vivantDessinerPage(void) {
    { int r = aventuresDessiner(); if (r >= 0) return r; }
    if (MN.page != PG_EXPED) return -1;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx; char b[160];
    if (EXP.zone < 0) {
        int l[CM_MAX], n = expZones(l);
        cadre("Où vont-ils ?");
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k; ZoneM *z = &CM.z[l[i]];
            snprintf(b, sizeof b, "%d Animones", z->nesp); ligneListe(k, i == MN.sel, z->nom, b); }
        snprintf(b, sizeof b, "Une zone que tu as déjà visitée. Ils partent %d heure%s.", VIV.expDurees[EXP.duree], VIV.expDurees[EXP.duree] > 1 ? "s" : "");
        texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1));
        aide("A : choisir    B : retour");
        return 1;
    }
    cadre("Qui part en expédition ?");
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < EXP.n + 1; k++) { int i = MN.premier + k;
        if (i == EXP.n) { snprintf(b, sizeof b, "%d / %d", expCochees(), VIV.expEquipe); ligneListe(k, i == MN.sel, "Partir !", b); continue; }
        Mon *m = &P.reserve[EXP.liste[i]]; snprintf(b, sizeof b, "%sNv %d", EXP.coche[i] ? "[x]  " : "[  ]  ", m->niv); ligneEsp(m->esp); ligneListe(k, i == MN.sel, m->surnom, b); }
    snprintf(b, sizeof b, "Vers %s. Choisis jusqu'à %d Animones de ta réserve : des types variés et des amis trouvent plus de choses.", CM.z[EXP.zone].nom, VIV.expEquipe);
    texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1));
    aide("A : cocher (ou partir)    B : retour");
    return 1;
}

/* =====================================================================================================================
   Le monde partagé (reçu du NAS avec la présence, serveur3d.py « le monde vivant partagé ») : l'écosystème des zones,
   les migrations de la semaine, les événements de zone, la météo du Maître du jeu, les fantômes des autres joueurs,
   les chantiers finis, le Légendaire errant ; et le courrier (lettres et cadeaux). Hors ligne : rien de tout ça. */
#define VS_ESP 40
#define VS_FANT 3
static struct {
    char carte[48];
    int neco; short ecoEsp[VS_ESP]; unsigned char ecoPop[VS_ESP];
    int nmig; struct { short esp; int nmin, nmax, poids; } mig[6]; char migTxt[160];
    int evt; char evtId[24], evtNom[48], evtTexte[200], evtCarte[48], evtCarteNom[48]; double evtFin; int evtTypes[MAX_TYPES], evtSeul; float evtBrillant, evtTaux;
    char meteoCarte[48], meteo[16]; double meteoFin;
    int nfant; struct { char id[24], nom[28], equipe[200]; } fant[VS_FANT];
    char annonceVue[200];
    int nzt; char zt[40][48]; signed char ztT[40];       /* la tendance des Animones de chaque zone */
    char battus[16][24]; int nbattus;                    /* les fantômes battus (cette fois-ci) */
    int legPend, legTour;                                /* la prochaine rencontre est le Légendaire ; ses tours en combat */
} VS;
static int vivVuN = -1, courVuN = -1;
/* -1 : les Animones se font rares, 1 : nombreux, 2 : un événement (carte du monde), 0 sinon */
static int vsTendance(const char *carte) {
    if (VS.evt && VS.evtFin > (double)time(NULL) && !strcmp(VS.evtCarte, carte)) return 2;
    for (int i = 0; i < VS.nzt; i++) if (!strcmp(VS.zt[i], carte)) return VS.ztT[i];
    return 0;
}
static int vsEcoPop(int esp) { if (strcmp(VS.carte, C.id)) return -1; for (int i = 0; i < VS.neco; i++) if (VS.ecoEsp[i] == esp) return VS.ecoPop[i]; return -1; }
/* le poids d'une rencontre, selon l'écosystème et l'événement en cours (monde.h, tirerRencontre) */
static int rencPoids(int k) {
    int p = C.renc[k].poids, e = C.renc[k].esp; float f = 1;
    int pop = vsEcoPop(e); if (pop >= 0) f *= vivBorne(pop / 100.f, 0.08f, 1.6f);
    if (VS.evt && VS.evtFin > (double)time(NULL) && !strcmp(VS.evtCarte, C.id) && e >= 0) {
        int bon = 0, untype = 0;
        for (int t = 0; t < MAX_TYPES; t++) if (VS.evtTypes[t]) { untype = 1; for (int q = 0; q < ESP[e].ntypes; q++) if (typeIdx(ESP[e].types[q]) == t) bon = 1; }
        if (untype && bon) f *= 4; else if (untype && VS.evtSeul) f = 0;
    }
    int r = (int)(p * f + 0.5f); return p > 0 && f > 0 && r < 1 ? 1 : r;
}
static int evtIci(void) { return VS.evt && VS.evtFin > (double)time(NULL) && !strcmp(VS.evtCarte, C.id); }
static int brillantsIci(void) { int b = C.brillants; if (evtIci() && VS.evtBrillant > 1) b = (int)(b / VS.evtBrillant); return b < 1 ? 1 : b; }
static int tauxIci(void) { int t = C.taux; if (evtIci() && VS.evtTaux > 0) t = (int)(t * VS.evtTaux + 0.5f); return t; }
/* les Animones de passage (la migration de la semaine) rejoignent les rencontres de la carte */
static void vsMigrationsAppliquer(void) {
    if (strcmp(VS.carte, C.id)) return;
    for (int i = 0; i < VS.nmig && C.nrenc < MAX_RENC; i++) {
        int deja = 0; for (int k = 0; k < C.nrenc; k++) if (C.renc[k].esp == VS.mig[i].esp && C.renc[k].moment == RM_TOUJOURS) deja = 1;
        if (deja || VS.mig[i].esp < 0) continue;
        Rencontre *r = &C.renc[C.nrenc++]; memset(r, 0, sizeof *r); r->esp = VS.mig[i].esp; r->min = VS.mig[i].nmin; r->max = VS.mig[i].nmax; r->poids = VS.mig[i].poids; r->moment = RM_TOUJOURS;
    }
}

/* ---- le Légendaire errant : un seul pour tous ; dans sa zone, une rencontre sur LG.chance est lui ---- */
static void legLire(cJSON *o) {
    memset(&LG, 0, sizeof LG); LG.esp = -1;
    if (!cJSON_IsObject(o)) return;
    LG.cycle = (int)jnum(o, "cycle", 0); snprintf(LG.espId, sizeof LG.espId, "%s", jstr(o, "esp", "")); LG.esp = espIdx(LG.espId);
    LG.niv = (int)vivBorne((float)jnum(o, "niv", 45), 1, 100); LG.ici = vivOui(o, "ici", 0);
    LG.chance = (int)vivBorne((float)jnum(o, "chance", 12), 1, 1000); LG.tours = (int)vivBorne((float)jnum(o, "tours", 8), 2, 50);
    LG.capture = vivBorne((float)jnum(o, "capture", 0.4), 0.01f, 5); LG.reste = (int)jnum(o, "reste", 0); LG.retour = (int)jnum(o, "retour", 0);
    snprintf(LG.indice, sizeof LG.indice, "%s", jstr(o, "indice", "")); snprintf(LG.region, sizeof LG.region, "%s", jstr(o, "region", ""));
    snprintf(LG.pris, sizeof LG.pris, "%s", jstr(o, "pris", ""));
    cJSON *v = cJSON_GetObjectItem(o, "vu");
    if (cJSON_IsObject(v)) { snprintf(LG.vuNom, sizeof LG.vuNom, "%s", jstr(v, "nom", "")); snprintf(LG.vuLieu, sizeof LG.vuLieu, "%s", jstr(v, "lieu", "")); LG.vuIl = (int)jnum(v, "il", 0); }
    LG.ok = LG.esp >= 0;
}
static int legIci(void) { return EN_LIGNE && LG.ok && LG.ici && !LG.pris[0] && !C.interieur; }
/* monde.h, lancerRencontre : est-ce lui ? */
static int legRencontre(int mode, int *esp, int *niv) {
    if (mode == 2 || !legIci() || rand() % LG.chance) return 0;
    *esp = LG.esp; *niv = LG.niv; VS.legPend = 1; return 1;
}

/* ---- les petites demandes au NAS, sans attendre (une à la fois, la réponse est jetée) ---- */
static struct { char quoi[8][20]; cJSON *corps[8]; int n; char enCours[20]; } VPOUSSE;
static void vivPousser(const char *quoi, cJSON *corps) {
    if (!EN_LIGNE || VPOUSSE.n >= 8) { cJSON_Delete(corps); return; }
    snprintf(VPOUSSE.quoi[VPOUSSE.n], 20, "%s", quoi); VPOUSSE.corps[VPOUSSE.n++] = corps;
}
static void vivPousserMaj(void) {
    if (VPOUSSE.enCours[0]) { cJSON *r = elRecu(VPOUSSE.enCours); if (!r && EL.reqEnCours) return; cJSON_Delete(r); VPOUSSE.enCours[0] = 0; }
    if (!VPOUSSE.n || !EN_LIGNE || EL.reqEnCours) return;
    if (!elEnvoyer(VPOUSSE.quoi[0], VPOUSSE.corps[0])) return;
    snprintf(VPOUSSE.enCours, sizeof VPOUSSE.enCours, "%s", VPOUSSE.quoi[0]);
    memmove(VPOUSSE.quoi, VPOUSSE.quoi + 1, sizeof VPOUSSE.quoi[0] * (size_t)(VPOUSSE.n - 1)); memmove(VPOUSSE.corps, VPOUSSE.corps + 1, sizeof VPOUSSE.corps[0] * (size_t)(VPOUSSE.n - 1)); VPOUSSE.n--;
}

/* ---- les fantômes des autres joueurs : l'équipe d'un joueur, restée sur la carte qu'il a quittée ---- */
static int fantomeBattuIci(const char *fid) { for (int i = 0; i < VS.nbattus; i++) if (!strcmp(VS.battus[i], fid)) return 1; return 0; }
static int fantomeCache(const Habitant *h) { return !strcmp(h->role, "fantome") && fantomeBattuIci(h->donne); }
static void fantomesPlacer(void) {
    vivantCharger(); if (!VIV.faActif || !EN_LIGNE || strcmp(VS.carte, C.id) || C.interieur) return;
    for (int k = 0; k < VS.nfant && C.npnj < MAX_PNJ; k++) {
        int deja = 0; for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, "fantome") && !strcmp(C.pnj[i].donne, VS.fant[k].id)) deja = 1;
        if (deja || fantomeBattuIci(VS.fant[k].id)) continue;
        int cx = C.aDepart ? (int)C.departX : C.L / 2, cz = C.aDepart ? (int)C.departZ : C.H / 2, fx = -1, fz = -1;   /* une case libre, pas trop loin de l'arrivée */
        for (int r = 3 + k * 2; r < 20 && fx < 0; r++) for (int t = 0; t < 16 && fx < 0; t++) {
            int x = cx + (int)lroundf(cosf(t * 0.3927f + k) * r), z = cz + (int)lroundf(sinf(t * 0.3927f + k) * r);
            if (x < 1 || z < 1 || x >= C.L - 1 || z >= C.H - 1 || C.bloque[z][x]) continue;
            int pris = 0; for (int i = 0; i < C.npnj; i++) if ((int)C.pnj[i].x == x && (int)C.pnj[i].z == z) pris = 1;
            if (!pris) { fx = x; fz = z; }
        }
        if (fx < 0) continue;
        Habitant *h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h);
        h->sorte = HB_DRESSEUR; h->id = 95000 + k; snprintf(h->role, sizeof h->role, "fantome"); snprintf(h->donne, sizeof h->donne, "%s", VS.fant[k].id);
        snprintf(h->nom, sizeof h->nom, "Fantôme de %s", VS.fant[k].nom); snprintf(h->equipe, sizeof h->equipe, "%s", VS.fant[k].equipe);
        h->argent = VIV.faRecompense; h->x = h->x0 = fx + .5f; h->z = h->z0 = fz + .5f; h->angle = 0; h->rx0 = fx; h->rz0 = fz;
        snprintf(h->texte[0], 200, "Une silhouette un peu transparente... C'est le souvenir de %s, passé par ici avec son équipe.", VS.fant[k].nom);
        snprintf(h->texte[1], 200, "Si tu le bats, %s le saura en lisant son courrier !", VS.fant[k].nom); h->ntexte = 2;
        h->corps = construirePerso(couleurHex("#c9c3e6"), couleurHex("#9a92c8"));
        pnjSiNomme(h, "peau::d8d4f0,yeux:ronds:6a62a0,joues:roses:b8b0e0,cheveux:courts:c9c3e6,haut:sweat:9a92c8,bas:pantalon:8a82b8,chaussures:chaussures:7a72a8"); h->lect = lecteurNeuf(); h->bloqueAvant = C.bloque[fz][fx];
    }
}
/* un fantôme battu (histoire.h, finCombatHistoire) : son joueur reçoit un mot */
static void fantomeBattu(Habitant *h) {
    if (VS.nbattus < 16) snprintf(VS.battus[VS.nbattus++], 24, "%s", h->donne);
    h->cache = 1;
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "fantome", h->donne); vivPousser("vivant_fantome", c);
    M.nlignes = 0; M.ligne = 0; dire("Le fantôme s'efface en souriant. Son joueur recevra un mot !");
}

static void chantier3dLire(cJSON *ch); static void chantier3dPlacer(void);   /* plus bas : le village qui grandit */
/* ---- ce que le NAS dit du monde (à chaque changement) ---- */
static void vsLire(const char *txt) {
    cJSON *j = cJSON_Parse(txt); if (!j) return;
    char vue[200], battus[16][24]; int nb = VS.nbattus, lp = VS.legPend, lt = VS.legTour;
    snprintf(vue, sizeof vue, "%s", VS.annonceVue); memcpy(battus, VS.battus, sizeof battus);
    memset(&VS, 0, sizeof VS); snprintf(VS.annonceVue, sizeof VS.annonceVue, "%s", vue); memcpy(VS.battus, battus, sizeof battus); VS.nbattus = nb; VS.legPend = lp; VS.legTour = lt;
    snprintf(VS.carte, sizeof VS.carte, "%s", jstr(j, "carte", ""));
    cJSON *e = cJSON_GetObjectItem(j, "eco"), *it;
    if (cJSON_IsObject(e)) for (cJSON *x = e->child; x && VS.neco < VS_ESP; x = x->next) { int es = espIdx(x->string); if (es < 0 || !cJSON_IsNumber(x)) continue;
        VS.ecoEsp[VS.neco] = (short)es; VS.ecoPop[VS.neco] = (unsigned char)vivBorne((float)x->valuedouble, 0, 200); VS.neco++; }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "migr")) if (VS.nmig < 6) { int es = espIdx(jstr(it, "esp", "")); if (es < 0) continue;
        int k = VS.nmig++; VS.mig[k].esp = (short)es; VS.mig[k].nmin = (int)jnum(it, "nmin", 5); VS.mig[k].nmax = (int)jnum(it, "nmax", VS.mig[k].nmin + 3); VS.mig[k].poids = (int)jnum(it, "poids", 12); }
    snprintf(VS.migTxt, sizeof VS.migTxt, "%s", jstr(j, "migrTexte", ""));
    { cJSON *z = cJSON_GetObjectItem(j, "zones"); if (cJSON_IsObject(z)) for (cJSON *x = z->child; x && VS.nzt < 40; x = x->next) if (cJSON_IsNumber(x) && x->valueint) {
        snprintf(VS.zt[VS.nzt], 48, "%s", x->string); VS.ztT[VS.nzt++] = (signed char)(x->valueint > 0 ? 1 : -1); } }
    cJSON *ev = cJSON_GetObjectItem(j, "evt");
    if (cJSON_IsObject(ev)) { VS.evt = 1; snprintf(VS.evtId, sizeof VS.evtId, "%s", jstr(ev, "id", "")); snprintf(VS.evtNom, sizeof VS.evtNom, "%s", jstr(ev, "nom", "Événement"));
        snprintf(VS.evtTexte, sizeof VS.evtTexte, "%s", jstr(ev, "texte", "")); snprintf(VS.evtCarte, sizeof VS.evtCarte, "%s", jstr(ev, "carte", ""));
        snprintf(VS.evtCarteNom, sizeof VS.evtCarteNom, "%s", jstr(ev, "carteNom", VS.evtCarte)); VS.evtFin = (double)time(NULL) + jnum(ev, "reste", 0);
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(ev, "types")) if (cJSON_IsString(it)) { int t = typeIdx(it->valuestring); if (t >= 0) VS.evtTypes[t] = 1; }
        VS.evtSeul = vivOui(ev, "seul", 0); VS.evtBrillant = (float)jnum(ev, "brillant", 1); VS.evtTaux = (float)jnum(ev, "taux", 1); }
    cJSON *me = cJSON_GetObjectItem(j, "meteo");
    if (cJSON_IsObject(me)) { snprintf(VS.meteoCarte, sizeof VS.meteoCarte, "%s", jstr(me, "carte", "")); snprintf(VS.meteo, sizeof VS.meteo, "%s", jstr(me, "meteo", ""));
        VS.meteoFin = (double)time(NULL) + jnum(me, "reste", 0); }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "fant")) if (VS.nfant < VS_FANT) { int k = VS.nfant++;
        snprintf(VS.fant[k].id, 24, "%s", jstr(it, "id", "")); snprintf(VS.fant[k].nom, 28, "%s", jstr(it, "nom", "?")); snprintf(VS.fant[k].equipe, 200, "%s", jstr(it, "equipe", "")); }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "chFinis")) if (cJSON_IsString(it)) { char d[64]; snprintf(d, sizeof d, "chantier:%s", it->valuestring); poserDrap(d); }
    chantier3dLire(cJSON_GetObjectItem(j, "chantier"));
    legLire(cJSON_GetObjectItem(j, "leg"));
    cJSON_Delete(j);
    if (!strcmp(VS.carte, C.id)) { vsMigrationsAppliquer(); fantomesPlacer(); }
    chantier3dPlacer();
}
/* le bandeau des nouvelles (un événement, le Légendaire ici, une migration ici) */
static void vsAnnonces(void) {
    if (!ecranLibre()) return;
    char cle[200] = "", b[300];
    if (VS.evt && VS.evtFin > (double)time(NULL)) {
        snprintf(cle, sizeof cle, "evt:%s:%s", VS.evtId, VS.evtCarte);
        if (strcmp(cle, VS.annonceVue)) { snprintf(VS.annonceVue, sizeof VS.annonceVue, "%s", cle);
            snprintf(b, sizeof b, "%s : %s", VS.evtNom, VS.evtTexte[0] ? VS.evtTexte : VS.evtCarteNom); infoBreve(b); return; }
    }
    if (legIci()) { static char vue[80] = ""; snprintf(cle, sizeof cle, "leg:%d:%s:%d", LG.cycle, C.id, LG.reste / 600);
        if (strcmp(cle, vue)) { snprintf(vue, sizeof vue, "%s", cle); infoBreve("Des traces immenses dans l'herbe... Le Légendaire errant rôde ici ! Cherche-le dans les herbes."); return; } }
    if (VS.nmig && !strcmp(VS.carte, C.id) && VS.migTxt[0]) {
        snprintf(cle, sizeof cle, "migr:%s:%d", C.id, semaineNo());
        if (!aDrap(cle)) { poserDrap(cle); infoBreve(VS.migTxt); }
    }
}

/* ---- le courrier : une lettre (et ses cadeaux) arrive dès que l'écran est libre ; « courrier:<id> » : pas deux fois ---- */
static void courrierCartes(cJSON *m, char *msg, size_t cap);   /* route.h */
static int courrierMaj(void) {
    if (!EN_LIGNE || !EL.mx || !ecranLibre()) return 0;
    char *txt = NULL; int n;
    SDL_LockMutex(EL.mx); n = EL.courN; if (n != courVuN && EL.courTxt) txt = strdup(EL.courTxt); SDL_UnlockMutex(EL.mx);
    if (!txt) return 0;
    cJSON *arr = cJSON_Parse(txt), *m; free(txt);
    cJSON *lus = cJSON_CreateArray(); int lance = 0;
    cJSON_ArrayForEach(m, arr) {
        const char *id = jstr(m, "id", ""); char dr[64]; if (!id[0]) continue;
        snprintf(dr, sizeof dr, "courrier:%s", id);
        if (!aDrap(dr) && !lance) {
            char msg[1600]; size_t l = 0;
            #define AJ(...) do { if (l < sizeof msg) l += (size_t)snprintf(msg + l, sizeof msg - l, __VA_ARGS__); } while (0)
            AJ("Une lettre de %s !|%s", jstr(m, "de", "La Poste"), jstr(m, "texte", ""));
            cJSON *o;
            cJSON_ArrayForEach(o, cJSON_GetObjectItem(m, "objets")) if (o->string && cJSON_IsNumber(o)) { int q = o->valueint > 0 ? o->valueint : 1; char qx[16] = "";
                if (q > 1) snprintf(qx, sizeof qx, " x%d", q);
                sacAjouter(o->string, q); AJ("|Tu reçois %s%s !", nomObjet(o->string), qx); }
            int ar = (int)jnum(m, "argent", 0); if (ar > 0) { P.argent += ar; AJ("|Et %d pièces !", ar); }
            cJSON *an = cJSON_GetObjectItem(m, "animone");
            if (cJSON_IsObject(an)) { int e = espIdx(jstr(an, "espece", ""));
                if (e >= 0) { Mon nm = nouveauMon(e, (int)vivBorne((float)jnum(an, "niveau", 5), 1, 100)); nm.brillant = (int)jnum(an, "brillant", 0) != 0;
                    const char *sn = jstr(an, "surnom", ""); if (sn[0]) snprintf(nm.surnom, sizeof nm.surnom, "%s", sn);
                    if (accueillir(&nm)) { P.vus[e] = P.attrapes[e] = 1; AJ("|%s te rejoint !", nm.surnom); } } }
            cJSON *mo = cJSON_GetObjectItem(m, "mon");
            if (cJSON_IsObject(mo)) { Mon nm; if (monDeJSON(mo, &nm, 0)) { nm.ranch = 0; if (accueillir(&nm)) { P.vus[nm.esp] = P.attrapes[nm.esp] = 1; AJ("|%s te rejoint !", nm.surnom); } } }
            const char *oe = jstr(m, "oeuf", "");
            if (oe[0] && P.noeufs < 3) { int e = espIdx(oe); if (e >= 0) { e = especeDeBase(e); int k = P.noeufs++; memset(&P.oeufs[k], 0, sizeof P.oeufs[k]);
                snprintf(P.oeufs[k].esp, sizeof P.oeufs[k].esp, "%s", ESP[e].id); P.oeufs[k].pas = OEUF_PAS; P.oeufs[k].brillant = rand() % OEUF_BRILLANT == 0;
                AJ("|Il y a aussi un œuf ! Il éclora quand tu auras assez marché."); } }
            courrierCartes(m, msg, sizeof msg); l = strlen(msg);       /* des cartes et des boosters du Duel (route.h) */
            const char *ti = jstr(m, "titre", "");
            if (ti[0]) { char t[64]; snprintf(t, sizeof t, "titre:%s", ti); poserDrap(t); AJ("|Nouveau titre : « %s » (menu, Vie au village, Titres).", ti); }
            #undef AJ
            poserDrap(dr); sauvegarder();
            M.nlignes = 0; M.ligne = 0; direTexte("", msg);
            lance = 1;
        }
        if (aDrap(dr)) cJSON_AddItemToArray(lus, cJSON_CreateString(id));
    }
    cJSON_Delete(arr);
    if (cJSON_GetArraySize(lus)) { cJSON *c = cJSON_CreateObject(); cJSON_AddItemToObject(c, "ids", lus); vivPousser("courrier_lu", c); } else cJSON_Delete(lus);
    if (!lance) courVuN = n;      /* une autre lettre attend peut-être : on y revient après celle-ci */
    return lance;
}

/* ---- le combat contre le Légendaire, et après chaque combat ---- */
static void legDebut(void) {
    if (!VS.legPend) return;
    VS.legPend = 0; B.leg = 1; VS.legTour = 0;
    evMsg("C'est le Légendaire errant ! Il ne restera pas longtemps : à toi de jouer !");
    vivPousser("legendaire_vu", cJSON_CreateObject());
}
static int legFuite(void) {
    if (!B.leg || B.sauvage.pv <= 0 || ++VS.legTour < LG.tours) return 0;
    evMsg("%s s'élance dans le ciel et disparaît !", ESP[B.sauvage.esp].nom); evAjout(EV_FIN, 0, 3, NULL); return 1;
}
static void legApresCombat(int issue) {
    if (!B.leg) return;
    B.leg = 0; if (!EN_LIGNE) return;
    if (issue != 4) {         /* il a filé (ou il est K.O.) : il part tout de suite ailleurs */
        cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "cycle", LG.cycle); vivPousser("legendaire_fuite", c); LG.ici = 0;
        infoBreve("Le Légendaire errant s'est envolé vers une autre zone... La chasse continue !"); return;
    }
    cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "cycle", LG.cycle);
    cJSON *r = quartierAppel("legendaire_capture", c);
    if (r && (int)jnum(r, "ok", 0)) { snprintf(LG.pris, sizeof LG.pris, "%s", EL.nom); LG.ici = 0; infoBreve("Ton nom est gravé au Panthéon ! Une récompense t'attend dans ton courrier."); }
    else if (r) {               /* quelqu'un l'a attrapé juste avant : il s'évapore de la bulle */
        int fait = 0;
        for (int i = P.n - 1; i >= 0 && !fait; i--) if (P.equipe[i].esp == LG.esp && P.equipe[i].niv == LG.niv) { memmove(&P.equipe[i], &P.equipe[i + 1], sizeof(Mon) * (size_t)(P.n - i - 1)); P.n--; fait = 1; }
        for (int i = P.nres - 1; i >= 0 && !fait; i--) if (P.reserve[i].esp == LG.esp && P.reserve[i].niv == LG.niv) { memmove(&P.reserve[i], &P.reserve[i + 1], sizeof(Mon) * (size_t)(P.nres - i - 1)); P.nres--; fait = 1; }
        if (P.n == 0 && P.nres > 0) { P.equipe[P.n++] = P.reserve[0]; memmove(&P.reserve[0], &P.reserve[1], sizeof(Mon) * (size_t)(P.nres - 1)); P.nres--; }
        M.nlignes = 0; M.ligne = 0; dire("La bulle s'est mise à briller... et le Légendaire s'est évaporé !"); dire(jstr(r, "message", "")); sauvegarder();
    }
    cJSON_Delete(r);
}

/* =====================================================================================================================
   Aventures (menu → Vie au village → Aventures), comme Animone 2D : tout le monde vivant en une liste. */
static void vivDuree(int s, char *b, size_t n) {
    if (s >= 86400) snprintf(b, n, "%d jour%s", s / 86400, s >= 2 * 86400 ? "s" : "");
    else if (s >= 3600) snprintf(b, n, "%d h %02d", s / 3600, (s % 3600) / 60);
    else snprintf(b, n, "%d min", s / 60 > 0 ? s / 60 : 1);
}
static void vivFermerMenu(void) { MN.page = PG_AUCUNE; M.nlignes = 0; M.ligne = 0; }
static void vivantNouvelles(void) {
    char b[1200]; size_t l = 0;
    #define AJ(...) do { if (l < sizeof b) l += (size_t)snprintf(b + l, sizeof b - l, __VA_ARGS__); } while (0)
    if (VS.evt && VS.evtFin > (double)time(NULL)) AJ("%s à %s : %s (encore %d min).", VS.evtNom, VS.evtCarteNom, VS.evtTexte, (int)(VS.evtFin - (double)time(NULL)) / 60);
    if (VS.nmig) { AJ("%sCette semaine, de passage ici :", l ? "|" : ""); for (int i = 0; i < VS.nmig; i++) AJ("%s %s", i ? "," : "", ESP[VS.mig[i].esp].nom); AJ("."); }
    if (VS.neco && !strcmp(VS.carte, C.id)) { int peu = -1, bcp = -1;
        for (int i = 0; i < VS.neco; i++) { if (VS.ecoPop[i] < 50 && (peu < 0 || VS.ecoPop[i] < VS.ecoPop[peu])) peu = i; if (VS.ecoPop[i] > 120 && (bcp < 0 || VS.ecoPop[i] > VS.ecoPop[bcp])) bcp = i; }
        if (peu >= 0) AJ("%sIci, les %s se font rares : les joueurs en ont beaucoup attrapé. Relâcher les leurs ici les aide.", l ? "|" : "", ESP[VS.ecoEsp[peu]].nom);
        if (bcp >= 0) AJ("%sLes %s sont nombreux par ici en ce moment !", l ? "|" : "", ESP[VS.ecoEsp[bcp]].nom); }
    if (LG.ok && !LG.pris[0]) AJ("%sLe Légendaire errant rôde %s%s%s", l ? "|" : "", LG.region[0] ? "dans la région : " : "dans la vallée", LG.region, LG.ici ? ". Il est ICI, dans cette zone !" : ".");
    if (!l) AJ("%s", EN_LIGNE ? "Rien de spécial dans la vallée pour le moment." : "Les nouvelles du monde arrivent par le NAS : joue en ligne pour les recevoir.");
    #undef AJ
    vivFermerMenu(); direTexte("", b);
}
static void legOuvrir(void) {
    vivFermerMenu();
    if (!EN_LIGNE) { dire("Le Légendaire errant se traque avec tous les joueurs : il faut jouer en ligne."); return; }
    cJSON *r = quartierAppel("legendaire_etat", cJSON_CreateObject());
    if (!r || cJSON_GetObjectItem(r, "erreur")) { dire(r ? jstr(r, "erreur", "Le NAS ne répond pas.") : "Le NAS ne répond pas."); cJSON_Delete(r); return; }
    legLire(r);
    char b[1600], d[40]; size_t l = 0;
    #define AJ(...) do { if (l < sizeof b) l += (size_t)snprintf(b + l, sizeof b - l, __VA_ARGS__); } while (0)
    if (!LG.ok) AJ("Aucun Légendaire ne rôde dans la vallée pour le moment.");
    else if (LG.pris[0]) { vivDuree(LG.retour, d, sizeof d); AJ("%s a attrapé le Légendaire ! Un autre reviendra rôder dans environ %s.", LG.pris, d); }
    else {
        vivDuree(LG.reste, d, sizeof d);
        AJ("Un seul pour tous les joueurs : %s, niveau %d.", P.vus[LG.esp] ? ESP[LG.esp].nom : "un Animone légendaire encore inconnu", LG.niv);
        AJ("|%s%s%s", LG.region[0] ? "Il rôde dans la région : " : "Il rôde quelque part dans la vallée.", LG.region, LG.region[0] ? "." : "");
        if (LG.indice[0]) AJ(" Indice : %s", LG.indice);
        AJ("|%s Il changera de place dans %s.", LG.ici ? "Il est ICI, dans cette zone ! Fouille les herbes." : "Il n'est pas dans cette zone.", d);
        if (LG.vuNom[0]) { vivDuree(LG.vuIl, d, sizeof d); AJ("|Dernière piste : %s l'a croisé à %s, il y a %s.", LG.vuNom, LG.vuLieu, d); }
        AJ("|Attention : il se laisse mal attraper et s'enfuit vite. Le premier qui l'attrape entre au Panthéon !");
    }
    cJSON *it; int n = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "pantheon")) { if (n >= 6) break; int e = espIdx(jstr(it, "esp", ""));
        AJ("%s%s : %s (%s, %s)", n ? "|" : "|Le Panthéon :|", jstr(it, "nom", "?"), e >= 0 ? ESP[e].nom : "?", jstr(it, "lieu", ""), jstr(it, "date", "")); n++; }
    #undef AJ
    cJSON_Delete(r); direTexte("", b);
}

/* ---- le Grand Chantier : tous les joueurs apportent pièces et objets ; fini, chacun reçoit sa récompense par courrier ---- */
static struct { char obj[4][32]; int n; } CHV;
static void chantierChoisi(int c) {
    if (c < 0 || c >= CHV.n) return;
    const char *k = CHV.obj[c]; int ai = !strcmp(k, "pieces") ? P.argent : sacCompte(k);
    cJSON *co = cJSON_CreateObject(); cJSON_AddStringToObject(co, "objet", k); cJSON_AddNumberToObject(co, "nombre", ai);
    cJSON *r = quartierAppel("chantier_deposer", co);
    M.nlignes = 0; M.ligne = 0;
    if (!r || cJSON_GetObjectItem(r, "erreur")) { dire(r ? jstr(r, "erreur", "Le NAS ne répond pas.") : "Le NAS ne répond pas."); cJSON_Delete(r); return; }
    int pris = (int)jnum(r, "pris", 0);
    if (pris > 0) { if (!strcmp(k, "pieces")) P.argent -= pris; else sacAjouter(k, -pris); compter("chantier", pris); sauvegarder(); }
    direTexte("Grand Chantier", jstr(r, "message", "Merci !")); cJSON_Delete(r);
}
static void chantierOuvrir(void) {
    vivFermerMenu();
    if (!EN_LIGNE) { dire("Le Grand Chantier se construit avec tous les joueurs : il faut jouer en ligne."); return; }
    cJSON *r = quartierAppel("chantier_etat", cJSON_CreateObject());
    if (!r || cJSON_GetObjectItem(r, "erreur")) { dire(r ? jstr(r, "erreur", "Le NAS ne répond pas.") : "Le NAS ne répond pas."); cJSON_Delete(r); return; }
    cJSON *ch = cJSON_GetObjectItem(r, "chantier");
    if (!ch) { direTexte("Grand Chantier", jstr(r, "message", "Pas de chantier en ce moment.")); cJSON_Delete(r); return; }
    char b[900]; size_t l = 0; cJSON *it;
    l += (size_t)snprintf(b + l, sizeof b - l, "%s : %s|Avancement : %d %%.", jstr(ch, "nom", "Grand Chantier"), jstr(ch, "texte", ""), (int)jnum(ch, "avance", 0));
    CHV.n = 0; static char lig[4][48]; static const char *L[4];
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "besoins")) {
        const char *k = jstr(it, "objet", ""); int manque = (int)jnum(it, "manque", 0), ai = !strcmp(k, "pieces") ? P.argent : sacCompte(k);
        if (l < sizeof b) l += (size_t)snprintf(b + l, sizeof b - l, "|%s : %d / %d (tu en as %d)", !strcmp(k, "pieces") ? "Pièces" : nomObjet(k), (int)jnum(it, "donne", 0), (int)jnum(it, "total", 0), ai);
        if (manque > 0 && ai > 0 && CHV.n < 3) { snprintf(CHV.obj[CHV.n], 32, "%s", k); snprintf(lig[CHV.n], 48, "Donner : %s", !strcmp(k, "pieces") ? "des pièces" : nomObjet(k)); L[CHV.n] = lig[CHV.n]; CHV.n++; }
    }
    cJSON_Delete(r);
    direTexte("Grand Chantier", b);
    if (CHV.n) { snprintf(lig[CHV.n], 48, "Rien pour l'instant"); L[CHV.n] = lig[CHV.n]; vieQuestion("Qu'apportes-tu ?", L, CHV.n + 1, chantierChoisi); }
}

/* ---- le village qui grandit (proposition 10 de steve, 2026-12-21) : contenu/chantiers3d.json dit où se voit chaque Grand Chantier.
   En cours (« chantier » de la présence : id, nom, avance), un échafaudage HB_CHANTIER à sa case, qui monte avec l'avancement ;
   A devant lui = chantierOuvrir. Fini (drapeau « chantier:<id> », chFinis), carteCharger ajoute ses décors et ses sols (chantier3dCarte). */
static struct { char id[40], nom[48]; int avance, connu; Mesh m; int mAvance; } CHT = {.mAvance = -1};
static void chantier3dLire(cJSON *ch) {
    if (!cJSON_IsObject(ch)) { CHT.connu = 0; return; }
    snprintf(CHT.id, sizeof CHT.id, "%s", jstr(ch, "id", "")); snprintf(CHT.nom, sizeof CHT.nom, "%s", jstr(ch, "nom", "Grand Chantier"));
    CHT.avance = (int)clampf((float)jnum(ch, "avance", 0), 0, 100); CHT.connu = CHT.id[0] != 0;
}
static cJSON *chantier3dLieu(const char *id) {
    static cJSON *J; static int lu;
    if (!lu) { lu = 1; J = lireJSON("chantiers3d.json"); }
    cJSON *o = cJSON_GetObjectItem(J, id); return cJSON_IsObject(o) ? o : NULL;
}
static void chantier3dPlacer(void) {
    Habitant *h = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_CHANTIER) h = &C.pnj[i];
    cJSON *l = CHT.connu ? chantier3dLieu(CHT.id) : NULL;
    char d[64]; snprintf(d, sizeof d, "chantier:%s", CHT.id);
    int ici = l && !strcmp(jstr(l, "carte", ""), C.id) && !aDrap(d);
    if (h) { if (!ici || strcmp(h->role, CHT.id)) { h->cache = 1; C.bloque[h->rz0][h->rx0] = (unsigned char)h->bloqueAvant; h->sorte = HB_PNJ; h->role[0] = 0; } else return; }
    if (!ici || C.npnj >= MAX_PNJ) return;
    int x = (int)jnum(l, "x", 0), z = (int)jnum(l, "y", 0); if (x < 0 || z < 0 || x >= C.L || z >= C.H) return;
    h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h);
    h->sorte = HB_CHANTIER; h->id = 96020; snprintf(h->nom, sizeof h->nom, "%s", CHT.nom); snprintf(h->role, sizeof h->role, "%s", CHT.id);
    h->x = h->x0 = x + .5f; h->z = h->z0 = z + .5f; h->rx0 = x; h->rz0 = z; h->bloqueAvant = C.bloque[z][x]; C.bloque[z][x] = 1;
}
/* l'échafaudage : quatre poteaux, des planchers et un mur de pierres qui montent avec l'avancement, un tas de planches, un fanion */
static void chantier3dDessiner(Habitant *h, V3 p) {
    int a = CHT.avance / 10 * 10;
    if (a != CHT.mAvance || !CHT.m.n) {
        liberer(&CHT.m); CHT.mAvance = a; Constr c = {0};
        V3 bois = couleurHex("#a8794a"), fonce = couleurHex("#6e4526"), pierre = couleurHex("#c9c1b0");
        float haut = .5f + 1.5f * a / 100.f;
        for (int k = 0; k < 4; k++) cBoite(&c, transfo(v3(k & 1 ? .42f : -.42f, 1.f, k & 2 ? .42f : -.42f), v3(0, 0, 0), v3(.04f, 1.f, .04f)), fonce, 0);
        for (float y = .5f; y <= haut + .01f; y += .5f) cBoite(&c, transfo(v3(0, y, .46f), v3(0, 0, 0), v3(.48f, .03f, .1f)), bois, 0);
        cBoite(&c, transfo(v3(0, 1, 0), v3(0, 0, 50), v3(.03f, .62f, .03f)), fonce, 0);       /* la croix de Saint-André */
        if (a > 0) cBoite(&c, transfo(v3(0, haut * .45f, -.05f), v3(0, 0, 0), v3(.36f, haut * .45f, .3f)), pierre, .1f);
        for (int k = 0; k < 4; k++) cBoite(&c, transfo(v3(.75f, .05f + k * .07f, -.2f + (k & 1) * .04f), v3(0, 15.f * k, 0), v3(.35f, .03f, .07f)), bois, 0);
        cTronc(&c, transfo(v3(-.42f, 2.f, -.42f), v3(0, 0, 0), v3(1, .4f, 1)), .015f, .015f, fonce, 0, 6);
        cBoite(&c, transfo(v3(-.3f, 2.25f, -.42f), v3(0, 0, 0), v3(.12f, .07f, .01f)), couleurHex("#e8506a"), .2f);
        CHT.m = envoyer(&c);
    }
    dessinerM(&CHT.m, m4mul(m4trans(p), m4rotY(h->angle)));
}
/* carteCharger : les chantiers finis ajoutent leurs décors et leurs sols à la carte (une case de « fini » remplace son décor) */
static void chantier3dCarte(const char *id, cJSON *j) {
    cJSON *J = lireJSON("chantiers3d.json"); if (!J) return;
    for (cJSON *ch = J->child; ch; ch = ch->next) {
        if (!cJSON_IsObject(ch) || strcmp(jstr(ch, "carte", ""), id)) continue;
        char d[64]; snprintf(d, sizeof d, "chantier:%s", ch->string); if (!aDrap(d)) continue;
        cJSON *dec = cJSON_GetObjectItem(j, "decor"); if (!dec) { dec = cJSON_CreateArray(); cJSON_AddItemToObject(j, "decor", dec); }
        cJSON *f;
        cJSON_ArrayForEach(f, cJSON_GetObjectItem(ch, "fini")) {
            int x = (int)jnum(f, "x", -1), y = (int)jnum(f, "y", -1); if (x < 0 || y < 0) continue;
            const char *sol = jstr(f, "sol", "");
            if (sol[0]) { cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y);
                if (cJSON_IsString(l) && (int)strlen(l->valuestring) > x) l->valuestring[x] = sol[0]; }
            int niv = cJSON_IsNumber(cJSON_GetObjectItem(f, "niv")) ? (int)jnum(f, "niv", 1) : sol[0] == 'p' ? 1 : -1;     /* un pont : au niveau du sol */
            if (niv >= 0) { cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "hauteurs"), y);
                if (cJSON_IsString(l) && (int)strlen(l->valuestring) > x && (sol[0] != 'p' || l->valuestring[x] < '1' || cJSON_GetObjectItem(f, "niv"))) l->valuestring[x] = (char)('0' + (niv > 9 ? 9 : niv)); }
            for (int k = cJSON_GetArraySize(dec) - 1; k >= 0; k--) { cJSON *o = cJSON_GetArrayItem(dec, k);
                if ((int)jnum(o, "x", -1) == x && (int)jnum(o, "y", -1) == y) cJSON_DeleteItemFromArray(dec, k); }
            if (jstr(f, "type", "")[0]) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "type", jstr(f, "type", ""));
                cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", y);
                if (cJSON_IsNumber(cJSON_GetObjectItem(f, "angle"))) cJSON_AddNumberToObject(o, "angle", jnum(f, "angle", 0));
                cJSON_AddItemToArray(dec, o); }
        }
    }
    cJSON_Delete(J);
}

/* ---- la place du marché : une annonce (ce que je donne, ce que je veux) ; qui l'accepte paie, et chacun reçoit par courrier ---- */
static struct { cJSON *liste; int mode, idx; char id[32]; } MAR;      /* mode 0 : les annonces ; 1 : un objet à proposer ; 2 : un Animone */
static int marcheNb(void) { return cJSON_GetArraySize(cJSON_GetObjectItem(MAR.liste, "annonces")); }
static void marcheCharger(void) {
    cJSON_Delete(MAR.liste); MAR.liste = quartierAppel("marche_liste", cJSON_CreateObject());
    if (MAR.liste && cJSON_GetObjectItem(MAR.liste, "erreur")) { snprintf(MN.msg, sizeof MN.msg, "%s", jstr(MAR.liste, "erreur", "")); MN.msgT = 2.5f; }
}
static void marcheOuvrir(void) {
    if (!EN_LIGNE) { vivFermerMenu(); dire("La place du marché réunit tous les joueurs : il faut jouer en ligne."); return; }
    MAR.mode = 0; marcheCharger(); pageOuvrir(PG_MARCHE);
}
static void marchePrix(int c) {
    static const int PRIX[4] = {100, 500, 1000, 5000};
    if (c < 0 || c > 3) { menuOuvrir(); pageOuvrir(PG_MARCHE); MAR.mode = 0; return; }
    cJSON *co = cJSON_CreateObject(), *d = cJSON_AddObjectToObject(co, "donne"), *v = cJSON_AddObjectToObject(co, "veut"); char t[64];
    cJSON_AddStringToObject(v, "genre", "pieces"); cJSON_AddNumberToObject(v, "nombre", PRIX[c]);
    Mon garde; int estMon = MAR.mode == 2 && MAR.idx >= 0 && MAR.idx < P.nres;
    if (estMon) { garde = P.reserve[MAR.idx]; snprintf(t, sizeof t, "%s, Nv %d", garde.surnom, garde.niv);
        cJSON_AddStringToObject(d, "genre", "animone"); cJSON_AddItemToObject(d, "mon", monVersJSON(&garde, 0)); }
    else { snprintf(t, sizeof t, "%s", nomObjet(MAR.id)); cJSON_AddStringToObject(d, "genre", "objet"); cJSON_AddStringToObject(d, "id", MAR.id); cJSON_AddNumberToObject(d, "nombre", 1); }
    cJSON_AddStringToObject(d, "texte", t);
    cJSON *r = quartierAppel("marche_poster", co);
    if (r && !cJSON_GetObjectItem(r, "erreur")) {
        if (estMon) { memmove(&P.reserve[MAR.idx], &P.reserve[MAR.idx + 1], sizeof(Mon) * (size_t)(P.nres - MAR.idx - 1)); P.nres--; } else sacAjouter(MAR.id, -1);
        sauvegarder(); snprintf(MN.msg, sizeof MN.msg, "Ton annonce est au tableau : %s contre %d pièces.", t, PRIX[c]);
    } else snprintf(MN.msg, sizeof MN.msg, "%s", r ? jstr(r, "erreur", "") : "Le NAS ne répond pas.");
    cJSON_Delete(r); MN.msgT = 3;
    menuOuvrir(); pageOuvrir(PG_MARCHE); MAR.mode = 0; marcheCharger();
}
static void marcheGenre(int c) {
    menuOuvrir(); pageOuvrir(PG_MARCHE);
    if (c == 0) MAR.mode = 1; else if (c == 1) MAR.mode = 2; else MAR.mode = 0;
}
static int marcheSacObjet(int i) { int n = 0; for (int k = 0; k < P.nsac; k++) { cJSON *o = objetDe(P.sac[k].id); if (!o || !strcmp(jstr(o, "type", ""), "cle")) continue; if (n++ == i) return k; } return -1; }
static int marcheSacNb(void) { int n = 0; while (marcheSacObjet(n) >= 0) n++; return n; }
static int marcheResIdx(int i) { int n = 0; for (int k = 0; k < P.nres; k++) { if (P.reserve[k].ranch) continue; if (n++ == i) return k; } return -1; }
static int marcheResNb(void) { int n = 0; while (marcheResIdx(n) >= 0) n++; return n; }
static void marcheAccepter(cJSON *a) {
    cJSON *v = cJSON_GetObjectItem(a, "veut"); const char *g = jstr(v, "genre", ""); int n = (int)jnum(v, "nombre", 1); const char *id = jstr(v, "id", "");
    if (!strcmp(g, "pieces") ? P.argent < n : sacCompte(id) < n) { snprintf(MN.msg, sizeof MN.msg, "Il te faut %s.", jstr(a, "veutTexte", "")); MN.msgT = 2.5f; return; }
    cJSON *co = cJSON_CreateObject(); cJSON_AddStringToObject(co, "id", jstr(a, "id", ""));
    cJSON *r = quartierAppel("marche_accepter", co);
    if (!r || cJSON_GetObjectItem(r, "erreur")) { snprintf(MN.msg, sizeof MN.msg, "%s", r ? jstr(r, "erreur", "") : "Le NAS ne répond pas."); MN.msgT = 2.5f; cJSON_Delete(r); marcheCharger(); return; }
    if (!strcmp(g, "pieces")) P.argent -= n; else sacAjouter(id, -n);
    cJSON *d = cJSON_GetObjectItem(r, "donne"); char b[200];
    if (!strcmp(jstr(d, "genre", ""), "animone")) { Mon nm; if (monDeJSON(cJSON_GetObjectItem(d, "mon"), &nm, 0)) { nm.ranch = 0; accueillir(&nm); P.vus[nm.esp] = P.attrapes[nm.esp] = 1; } }
    else sacAjouter(jstr(d, "id", ""), (int)jnum(d, "nombre", 1));
    compter("marche", 1); sauvegarder();
    snprintf(b, sizeof b, "Marché conclu ! Tu reçois %s.", jstr(d, "texte", "?")); snprintf(MN.msg, sizeof MN.msg, "%s", b); MN.msgT = 3;
    cJSON_Delete(r); marcheCharger();
}

/* ---- un code trésor (écrit sur un papier, ou sous le QR code) : 9 cases, lettres et chiffres ---- */
static const char TR_CAR[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static struct { int c[9]; } TRE;
static void tresorEnvoyer(void) {
    char code[12]; int n = 0; for (int i = 0; i < 9; i++) if (TRE.c[i]) code[n++] = TR_CAR[TRE.c[i]]; code[n] = 0;
    if (n < 3) { snprintf(MN.msg, sizeof MN.msg, "Écris le code du trésor."); MN.msgT = 2; return; }
    cJSON *co = cJSON_CreateObject(); cJSON_AddStringToObject(co, "code", code);
    cJSON *r = quartierAppel("tresor_code", co);
    vivFermerMenu();
    dire(!r ? "Le NAS ne répond pas." : cJSON_GetObjectItem(r, "erreur") ? jstr(r, "erreur", "") : jstr(r, "message", "Bravo !"));
    if (r && !cJSON_GetObjectItem(r, "erreur")) compter("tresor", 1);
    cJSON_Delete(r);
}
/* ---- relâcher un Animone de la réserve, ici : l'écosystème de la zone s'en porte mieux ---- */
static int relQui = -1;
static void relacherChoisi(int c) {
    if (c != 0 || relQui < 0 || relQui >= P.nres) return;
    Mon m = P.reserve[relQui];
    memmove(&P.reserve[relQui], &P.reserve[relQui + 1], sizeof(Mon) * (size_t)(P.nres - relQui - 1)); P.nres--;
    cJSON *co = cJSON_CreateObject(); cJSON_AddStringToObject(co, "carte", C.id); cJSON_AddStringToObject(co, "esp", ESP[m.esp].id); vivPousser("vivant_relacher", co);
    compter("relacher", 1); sauvegarder();
    char b[160]; snprintf(b, sizeof b, "%s retourne vivre en liberté, ici à %s. Au revoir, et merci !", m.surnom, C.nom); M.nlignes = 0; M.ligne = 0; dire(b);
}

static const char *AV_NOMS[AV_N] = {"Nouvelles du monde", "Légendaire errant", "Expéditions", "Grand Chantier", "Place du marché", "Code trésor", "Relâcher un Animone", "Route des Cartes", "Tournoi scellé", "Studio photo (cartes)", "Couleurs des joueurs"};
static const char *AV_AIDE[AV_N] = {
    "Ce qui se passe dans la vallée : un événement, les Animones de passage, ceux qui se font rares ici.",
    "Un seul Légendaire pour tous les joueurs : il change de zone souvent. Le premier qui l'attrape entre au Panthéon !",
    "Envoie des Animones de ta réserve explorer une zone déjà visitée, quelques heures (même jeu éteint) : objets, pièces, parfois un œuf, et une carte postale.",
    "Un grand projet pour toute la vallée : chacun apporte des pièces et des objets. Fini, tout le monde reçoit une récompense.",
    "Propose un objet ou un Animone de ta réserve contre des pièces, ou accepte l'annonce d'un autre joueur.",
    "Un code trouvé sur un papier (ou sous un QR code caché dans la maison) : le trésor arrive dans ton courrier.",
    "Un Animone de ta réserve retourne vivre en liberté, ici. Là où les joueurs en ont trop attrapé, ça aide les autres à revenir.",
    "Une aventure du Duel d'Animones en étapes : un petit deck, un chemin à choisir, des cartes et des reliques à gagner, un boss toutes les 5 étapes. La route du jour est la même pour tous.",
    "Le tournoi du samedi : on s'inscrit dans la semaine, on ouvre ses boosters le jour du tournoi et on joue ses rondes avec ces cartes seulement. Les lots arrivent par courrier.",
    "Un Animone de ton équipe devient une carte du Duel (son surnom, plus forte s'il est grand et ton ami). Quelques-unes par semaine.",
    "Les lignées de couleur nées à la pension, baptisées par tous les joueurs du NAS. Deux Animones colorés à la pension peuvent en créer une nouvelle !"};
static int aventuresLignes(void) {
    switch (MN.page) {
    case PG_AVENTURES: return AV_N;
    case PG_MARCHE: return MAR.mode == 1 ? marcheSacNb() : MAR.mode == 2 ? marcheResNb() : marcheNb() + 1;
    case PG_TRESOR: return 10;
    case PG_RELACHER: return marcheResNb();
    default: return -1;
    }
}
static int aventuresMaj(int retour) {
    switch (MN.page) {
    case PG_AVENTURES:
        if (retour) { pageOuvrir(PG_VIE); MN.sel = 9; return 1; }
        if (!IN.a) return 1;
        compter("ouvrir-aventures", 1);
        switch (MN.sel) {
        case AV_NOUVELLES: vivantNouvelles(); break;
        case AV_LEGENDE: legOuvrir(); break;
        case AV_EXPEDITION: expeditionsOuvrir(); break;
        case AV_CHANTIER: chantierOuvrir(); break;
        case AV_MARCHE: marcheOuvrir(); break;
        case AV_TRESOR: if (!EN_LIGNE) { vivFermerMenu(); dire("Les trésors arrivent par le NAS : il faut jouer en ligne."); break; }
            memset(&TRE, 0, sizeof TRE); pageOuvrir(PG_TRESOR); break;
        case AV_RELACHER: pageOuvrir(PG_RELACHER); break;
        case AV_ROUTE: MN.page = PG_AUCUNE; routeOuvrir(); break;            /* la Route des Cartes (route.h) */
        case AV_SCELLE: MN.page = PG_AUCUNE; scelleOuvrir(); break;          /* le tournoi scellé */
        case AV_STUDIO: MN.page = PG_AUCUNE; cartesPersoOuvrir(); break;     /* le Studio photo : les cartes de mes Animones */
        case AV_COULEURS: couleursCatalogue(); break;                        /* les lignées de couleur (couleurs.h), comme les Aventures d'Animone 2D */
        }
        return 1;
    case PG_MARCHE: {
        if (retour) { if (MAR.mode) { MAR.mode = 0; MN.sel = 0; MN.premier = 0; } else { cJSON_Delete(MAR.liste); MAR.liste = NULL; pageOuvrir(PG_AVENTURES); MN.sel = AV_MARCHE; } return 1; }
        if (!IN.a) return 1;
        if (MAR.mode == 1) { int k = marcheSacObjet(MN.sel); if (k < 0) return 1; snprintf(MAR.id, sizeof MAR.id, "%s", P.sac[k].id); MAR.idx = -1; }
        else if (MAR.mode == 2) { MAR.idx = marcheResIdx(MN.sel); if (MAR.idx < 0) return 1; }
        if (MAR.mode) { static const char *L[4] = {"100 pièces", "500 pièces", "1000 pièces", "5000 pièces"}; vivFermerMenu(); vieQuestion("Contre combien de pièces ?", L, 4, marchePrix); return 1; }
        if (MN.sel >= marcheNb()) { static const char *L[3] = {"Un objet du sac", "Un Animone de la réserve", "Rien"}; vivFermerMenu(); vieQuestion("Que proposes-tu ?", L, 3, marcheGenre); return 1; }
        cJSON *a = cJSON_GetArrayItem(cJSON_GetObjectItem(MAR.liste, "annonces"), MN.sel); if (!a) return 1;
        if ((int)jnum(a, "mienne", 0)) {
            cJSON *co = cJSON_CreateObject(); cJSON_AddStringToObject(co, "id", jstr(a, "id", ""));
            cJSON *r = quartierAppel("marche_retirer", co);
            snprintf(MN.msg, sizeof MN.msg, "%s", r && !cJSON_GetObjectItem(r, "erreur") ? "Annonce retirée : ce que tu proposais revient par courrier." : r ? jstr(r, "erreur", "") : "Le NAS ne répond pas.");
            MN.msgT = 3; cJSON_Delete(r); marcheCharger(); if (MN.sel > 0 && MN.sel >= marcheNb()) MN.sel--;
        } else marcheAccepter(a);
        return 1; }
    case PG_TRESOR:
        if (retour) { pageOuvrir(PG_AVENTURES); MN.sel = AV_TRESOR; return 1; }
        if (IN.tap) { float x0 = ECR_L / 2 - 9 * 74 * ECH / 2, y0 = 250 * ECH;
            for (int i = 0; i < 9; i++) { if (touche(x0 + i * 74 * ECH, y0 - 60 * ECH, 64 * ECH, 50 * ECH)) { MN.sel = i; TRE.c[i] = (TRE.c[i] + (int)sizeof TR_CAR - 2) % ((int)sizeof TR_CAR - 1); }
                if (touche(x0 + i * 74 * ECH, y0 + 90 * ECH, 64 * ECH, 50 * ECH)) { MN.sel = i; TRE.c[i] = (TRE.c[i] + 1) % ((int)sizeof TR_CAR - 1); } }
            if (touche(ECR_L / 2 - 150 * ECH, y0 + 180 * ECH, 300 * ECH, 64 * ECH)) tresorEnvoyer(); return 1; }
        if (MN.sel > 8) MN.sel = 8;
        if (IN.gauche && MN.sel > 0) MN.sel--;
        if (IN.droite && MN.sel < 8) MN.sel++;
        return 1;
    case PG_RELACHER: {
        if (retour) { pageOuvrir(PG_AVENTURES); MN.sel = AV_RELACHER; return 1; }
        if (!IN.a) return 1;
        relQui = marcheResIdx(MN.sel); if (relQui < 0) return 1;
        static char q[120]; snprintf(q, sizeof q, "Relâcher %s ici ? Il ne reviendra pas.", P.reserve[relQui].surnom);
        static const char *L[2] = {"Oui, le relâcher", "Non"}; vivFermerMenu(); vieQuestion(q, L, 2, relacherChoisi);
        return 1; }
    default: return -1;
    }
}
/* le code trésor : haut / bas changent la lettre (la page les reçoit avant la liste) */
static int aventuresTouches(void) {
    if (MN.page != PG_TRESOR) return 0;
    int nc = (int)sizeof TR_CAR - 1;
    if (IN.haut) { TRE.c[MN.sel] = (TRE.c[MN.sel] + nc - 1) % nc; IN.haut = 0; }
    if (IN.bas) { TRE.c[MN.sel] = (TRE.c[MN.sel] + 1) % nc; IN.bas = 0; }
    if (IN.a) { IN.a = 0; tresorEnvoyer(); return 1; }
    return 0;
}
static int aventuresDessiner(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx; char b[200];
    switch (MN.page) {
    case PG_AVENTURES: {
        static const char *AV_ICO[AV_N] = {"ui:carnet", "ui:quete", "ui:aventures", "ui:etabli", "ui:piece", "ui:cadeau", "ui:coeur", "ui:cartes", "ui:coupe", "ui:album", "ui:decorer"};
        cadre("Aventures");
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < AV_N; k++) { int i = MN.premier + k; const char *info = "";
            if (i == AV_NOUVELLES && VS.evt && VS.evtFin > (double)time(NULL)) info = VS.evtNom;
            if (i == AV_LEGENDE) info = !LG.ok ? "" : LG.pris[0] ? "Attrapé !" : LG.ici ? "Il est ICI !" : LG.region[0] ? LG.region : "Il rôde...";
            if (i == AV_EXPEDITION) info = P.expActive ? ((double)time(NULL) >= P.expFin ? "De retour !" : "En route...") : "";
            char ci[48]; if (i >= AV_ROUTE && cartesAventureInfo(i - AV_ROUTE, ci, sizeof ci)) info = ci;
            if (!EN_LIGNE && (i == AV_LEGENDE || i == AV_CHANTIER || i == AV_MARCHE || i == AV_TRESOR || i == AV_SCELLE)) info = "en ligne";
            ligneIco(AV_ICO[i]); ligneListe(k, i == MN.sel, AV_NOMS[i], info); }
        pageObjet(AV_ICO[MN.sel % AV_N], AV_NOMS[MN.sel % AV_N], "Aventure", AV_AIDE[MN.sel % AV_N]);
        aide("A : ouvrir    B : retour");
        return 1; }
    case PG_MARCHE: {
        if (MAR.mode == 1) { cadre("Quel objet proposer ?"); int n = marcheSacNb();
            for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k, s = marcheSacObjet(i); snprintf(b, sizeof b, "x %d", P.sac[s].n); ligneIco(P.sac[s].id); ligneListe(k, i == MN.sel, nomObjet(P.sac[s].id), b); }
            if (!n) texte("Ton sac est vide.", lx, ly + 20 * ECH, 21 * ECH, C4(0x6c7f5f, 1)); }
        else if (MAR.mode == 2) { cadre("Quel Animone proposer ?"); int n = marcheResNb();
            for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k, r = marcheResIdx(i); snprintf(b, sizeof b, "Nv %d", P.reserve[r].niv); ligneMon(lx, ly + k * (lh + 6 * ECH), lw, lh, i == MN.sel, &P.reserve[r], b); }
            if (!n) texteBloc("Ta réserve est vide (ceux du ranch et de l'enclos ne se vendent pas).", lx, ly + 20 * ECH, lw, 21 * ECH, C4(0x6c7f5f, 1)); }
        else { cadre("Place du marché"); int n = marcheNb(); cJSON *an = cJSON_GetObjectItem(MAR.liste, "annonces");
            for (int k = 0; k < LIGNES_VUES && MN.premier + k < n + 1; k++) { int i = MN.premier + k;
                if (i == n) { ligneIco("ui:plus"); ligneListe(k, i == MN.sel, "Poster une annonce", ""); continue; }
                cJSON *a = cJSON_GetArrayItem(an, i); char t[120]; snprintf(t, sizeof t, "%s : %s", jstr(a, "nom", "?"), jstr(a, "donneTexte", "?"));
                { const char *od = objetDuTexte(jstr(a, "donneTexte", "?")); ligneIco(od ? od : "ui:cadeau"); }
                ligneListe(k, i == MN.sel, t, (int)jnum(a, "mienne", 0) ? "la tienne" : jstr(a, "veutTexte", "")); }
            cJSON *a = MN.sel < n ? cJSON_GetArrayItem(an, MN.sel) : NULL;
            if (a) snprintf(b, sizeof b, (int)jnum(a, "mienne", 0) ? "Ton annonce : %s contre %s. La retirer : ce que tu proposais revient par courrier." : "%s contre %s. Accepter : tu paies, et tu reçois tout de suite.",
                            jstr(a, "donneTexte", "?"), jstr(a, "veutTexte", "?"));
            else snprintf(b, sizeof b, "Propose un objet de ton sac ou un Animone de ta réserve, contre des pièces. Tu es payé par courrier quand quelqu'un accepte.");
            texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1)); }
        aide("A : choisir    B : retour");
        return 1; }
    case PG_TRESOR: {
        cadre("Code trésor");
        float x0 = ECR_L / 2 - 9 * 74 * ECH / 2, y0 = 250 * ECH;
        texteC("Le code écrit sur le papier du trésor (les cases vides ne comptent pas)", ECR_L / 2, 150 * ECH, 22 * ECH, C4(0x6c7f5f, 1));
        for (int i = 0; i < 9; i++) { float x = x0 + i * 74 * ECH; char c[4] = {TR_CAR[TRE.c[i]], 0};
            rectR(x, y0 - 60 * ECH, 64 * ECH, 50 * ECH, 12 * ECH, C4(0xf3ead9, 1)); texteC("+", x + 32 * ECH, y0 - 52 * ECH, 26 * ECH, C4(0x8a5a2b, 1));
            rectR(x, y0, 64 * ECH, 80 * ECH, 14 * ECH, i == MN.sel ? C4(0xffd6b8, 1) : C4(0xfff6e6, 1));
            if (i == MN.sel) rectR(x, y0 + 72 * ECH, 64 * ECH, 8 * ECH, 4 * ECH, C4(0xe8642c, 1));
            texteC(c, x + 32 * ECH, y0 + 18 * ECH, 40 * ECH, C4(0x2f4030, 1));
            rectR(x, y0 + 90 * ECH, 64 * ECH, 50 * ECH, 12 * ECH, C4(0xf3ead9, 1)); texteC("-", x + 32 * ECH, y0 + 98 * ECH, 26 * ECH, C4(0x8a5a2b, 1)); }
        rectR(ECR_L / 2 - 150 * ECH, y0 + 180 * ECH, 300 * ECH, 64 * ECH, 16 * ECH, C4(0xc5ecd0, 1)); texteC("Chercher le trésor", ECR_L / 2, y0 + 196 * ECH, 25 * ECH, C4(0x2f4030, 1));
        aide("Gauche, droite : la case    Haut, bas : la lettre    A : chercher    B : retour");
        return 1; }
    case PG_RELACHER: {
        cadre("Relâcher un Animone"); int n = marcheResNb();
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k, r = marcheResIdx(i); snprintf(b, sizeof b, "Nv %d", P.reserve[r].niv); ligneMon(lx, ly + k * (lh + 6 * ECH), lw, lh, i == MN.sel, &P.reserve[r], b); }
        if (!n) texteBloc("Ta réserve est vide (ceux du ranch et de l'enclos restent où ils sont).", lx, ly + 20 * ECH, lw, 21 * ECH, C4(0x6c7f5f, 1));
        snprintf(b, sizeof b, "Il retournera vivre en liberté ici, à %s.", C.nom); texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1));
        aide("A : relâcher    B : retour");
        return 1; }
    default: return -1;
    }
}
/* ---------------------------------------------------------------- chaque image, dans le monde (monde.h) */
static void vivantMaj(float dt) {
    vivPousserMaj();
    if (EN_LIGNE && EL.mx) {                          /* ce que le NAS dit du monde */
        char *v = NULL; SDL_LockMutex(EL.mx); if (EL.vivN != vivVuN && EL.vivTxt) { v = strdup(EL.vivTxt); vivVuN = EL.vivN; } SDL_UnlockMutex(EL.mx);
        if (v) { vsLire(v); free(v); }
        { static int tempsVu = 0; static double garde = 0; char t[160] = ""; SDL_LockMutex(EL.mx); if (EL.tempsN != tempsVu) { snprintf(t, sizeof t, "%s", EL.temps); tempsVu = EL.tempsN; } SDL_UnlockMutex(EL.mx);
          if (t[0]) { int g = (double)time(NULL) - garde > 60; if (g) garde = (double)time(NULL); tempsLire(t, g && !AUTOTEST); } }   /* le temps du jeu du NAS (carte.h) */
        if (VS.meteo[0] && !strcmp(VS.meteoCarte, C.id) && VS.meteoFin > (double)time(NULL)) snprintf(C.meteo, sizeof C.meteo, "%s", strcmp(VS.meteo, "beau") ? VS.meteo : "");
        if (courrierMaj()) return;
        vsAnnonces();
    }
    { static char vuCarte[40] = ""; if (strcmp(vuCarte, C.id)) { snprintf(vuCarte, sizeof vuCarte, "%s", C.id); vsMigrationsAppliquer(); fantomesPlacer(); } }   /* une nouvelle carte */
    static float ta = 0; if ((ta += dt) < 1) return; ta = 0;
    monArriveTous();                                 /* un nouvel Animone (œuf, cadeau, échange) : son carnet commence */
    if (expTerminee() && !EXP.annonce && ecranLibre()) { EXP.annonce = 1; infoBreve("Ton équipe est rentrée d'expédition ! (menu, Vie au village)"); }
}

