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
    texte(m->surnom, x + 130 * ECH, y + 10 * ECH, 30 * ECH, C4(0x2b2236, 1));
    texte("Carnet de vie", x + 130 * ECH, y + 52 * ECH, 21 * ECH, C4(0x8a5a2b, 1));
    float yy = y + 130 * ECH;
    for (char *p = b; p && *p; ) { char *f = strchr(p, '|'); if (f) *f++ = 0;
        yy += texteBloc(p, x, yy, w, 22 * ECH, C4(0x2b2236, 1)) * 22 * ECH * 1.3f + 12 * ECH; p = f; }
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
static void vivantApresCombat(int issue) {
    Mon *m = B.moi >= 0 && B.moi < P.n ? &P.equipe[B.moi] : NULL;
    if (m && issue == 1) { m->vict++; rubansVictoire(m); if (carAime(m->car, AI_VICTOIRE)) amiGain(m, 4); }
    if (issue == 4) monArriveTous();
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
    /* (une carte du Duel, comme Animone 2D, quand le Duel d'Animones sera là : VIV.expCarte) */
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
static int vivantLignes(void) {
    if (MN.page != PG_EXPED) return -1;
    if (EXP.zone < 0) { int l[CM_MAX]; return expZones(l); }
    return EXP.n + 1;          /* la dernière ligne : « Partir » */
}
static int vivantMajPage(int retour) {
    if (MN.page != PG_EXPED) return -1;
    if (EXP.zone < 0) {
        int l[CM_MAX], n = expZones(l);
        if (retour) { pageOuvrir(PG_VIE); MN.sel = 9; return 1; }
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
    if (MN.page != PG_EXPED) return -1;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); float dx = lx + lw + 40 * ECH, dw = ECR_L - 110 * ECH - dx; char b[160];
    if (EXP.zone < 0) {
        int l[CM_MAX], n = expZones(l);
        cadre("Où vont-ils ?");
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k; ZoneM *z = &CM.z[l[i]];
            snprintf(b, sizeof b, "%d Animones", z->nesp); ligneListe(k, i == MN.sel, z->nom, b); }
        snprintf(b, sizeof b, "Une zone que tu as déjà visitée. Ils partent %d heure%s.", VIV.expDurees[EXP.duree], VIV.expDurees[EXP.duree] > 1 ? "s" : "");
        texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x6d6077, 1));
        aide("A : choisir    B : retour");
        return 1;
    }
    cadre("Qui part en expédition ?");
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < EXP.n + 1; k++) { int i = MN.premier + k;
        if (i == EXP.n) { snprintf(b, sizeof b, "%d / %d", expCochees(), VIV.expEquipe); ligneListe(k, i == MN.sel, "Partir !", b); continue; }
        Mon *m = &P.reserve[EXP.liste[i]]; snprintf(b, sizeof b, "%sNv %d", EXP.coche[i] ? "[x]  " : "[  ]  ", m->niv); ligneListe(k, i == MN.sel, m->surnom, b); }
    snprintf(b, sizeof b, "Vers %s. Choisis jusqu'à %d Animones de ta réserve : des types variés et des amis trouvent plus de choses.", CM.z[EXP.zone].nom, VIV.expEquipe);
    texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x6d6077, 1));
    aide("A : cocher (ou partir)    B : retour");
    return 1;
}

/* ---------------------------------------------------------------- chaque image, dans le monde (monde.h) */
static void vivantMaj(float dt) {
    static float ta = 0; if ((ta += dt) < 1) return; ta = 0;
    monArriveTous();                                 /* un nouvel Animone (œuf, cadeau, échange) : son carnet commence */
    if (expTerminee() && !EXP.annonce && ecranLibre()) { EXP.annonce = 1; infoBreve("Ton équipe est rentrée d'expédition ! (menu, Vie au village)"); }
}
