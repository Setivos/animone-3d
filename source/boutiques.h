#pragma once
/* Les boutiques de la grande mise à jour, comme Animone 2D (boutiques.h ; contenu/boutiques.json copié par copier_histoire.py) :
   - « parBadges » : des objets en plus dans toutes les boutiques selon les badges (boutiqueEnPlus, vie.h) ;
   - la Boutique des Exploits (habitant au rôle « exploits ») : on paie en Jetons d'Exploit, gagnés aux gardiens de la tour,
     au raid du week-end et aux missions du jour (« jetons ») ;
   - le marchand ambulant : chaque jour sur une autre carte de sa liste, avec quelques objets tirés au sort pour la journée.
   La page Boutique (menus.h) demande le prix et la monnaie à btqPrix / btqJeton. */

static int jeux3dParler(Habitant *h);   /* jeux3d.h */
static void evtPlacer(void); static int evtParler(Habitant *h);   /* evenements3d.h */
static struct {
    int charge;
    char exNom[40], exObjets[800], jeton[28], exCarte[64]; int jTour, jRaid, jMission, exX, exY;
    int amActif, amNb; char amNom[40], amTexte[200], amObjets[1200], amCartes[800];
    Habitant *h; int prix[VEND_MAX]; int enJetons;     /* la boutique ouverte : ses prix (dans l'ordre de h->vend), payée en jetons ? */
} BTQ;

static void boutiquesCharger(void) {
    if (BTQ.charge) return;
    BTQ.charge = 1; snprintf(BTQ.jeton, sizeof BTQ.jeton, "jeton-exploit"); BTQ.jTour = 2; BTQ.jRaid = 3; BTQ.jMission = 1;
    snprintf(BTQ.exNom, sizeof BTQ.exNom, "Boutique des Exploits"); snprintf(BTQ.amNom, sizeof BTQ.amNom, "Marchand ambulant"); BTQ.amNb = 4;
    cJSON *j = lireJSON("boutiques.json"); if (!j) return;
    cJSON *ex = cJSON_GetObjectItem(j, "exploits");
    if (ex) { snprintf(BTQ.exNom, sizeof BTQ.exNom, "%s", jstr(ex, "nom", BTQ.exNom)); snprintf(BTQ.exObjets, sizeof BTQ.exObjets, "%s", jstr(ex, "objets", ""));
              snprintf(BTQ.jeton, sizeof BTQ.jeton, "%s", jstr(ex, "jeton", BTQ.jeton)); snprintf(BTQ.exCarte, sizeof BTQ.exCarte, "%s", jstr(ex, "carte", ""));
              BTQ.exX = (int)jnum(ex, "x", -1); BTQ.exY = (int)jnum(ex, "y", -1); }
    cJSON *je = cJSON_GetObjectItem(j, "jetons");
    if (je) { BTQ.jTour = (int)jnum(je, "tour", BTQ.jTour); BTQ.jRaid = (int)jnum(je, "raid", BTQ.jRaid); BTQ.jMission = (int)jnum(je, "mission", BTQ.jMission); }
    cJSON *am = cJSON_GetObjectItem(j, "ambulant");
    if (am) { BTQ.amActif = !cJSON_IsFalse(cJSON_GetObjectItem(am, "actif")); BTQ.amNb = (int)jnum(am, "nb", 4);
              snprintf(BTQ.amNom, sizeof BTQ.amNom, "%s", jstr(am, "nom", BTQ.amNom)); snprintf(BTQ.amTexte, sizeof BTQ.amTexte, "%s", jstr(am, "texte", ""));
              snprintf(BTQ.amObjets, sizeof BTQ.amObjets, "%s", jstr(am, "objets", ""));
              size_t l = 0; cJSON *c; cJSON_ArrayForEach(c, cJSON_GetObjectItem(am, "cartes")) if (cJSON_IsString(c) && l + strlen(c->valuestring) + 2 < sizeof BTQ.amCartes)
                  l += (size_t)snprintf(BTQ.amCartes + l, sizeof BTQ.amCartes - l, "%s,", c->valuestring); }
    cJSON_Delete(j);
}
/* « a:prix, b » : remplit la liste de l'habitant (et les prix : sans prix, celui de l'objet, ou 1 jeton par tranche de 1000) */
static void btqRemplir(Habitant *h, const char *liste, int jetons) {
    char l[1200]; snprintf(l, sizeof l, "%s", liste); h->nvend = 0;
    for (char *tok = strtok(l, ",;"); tok && h->nvend < VEND_MAX; tok = strtok(NULL, ",;")) {
        while (*tok == ' ') tok++;
        int prix = -1; char *c = strchr(tok, ':'); if (c) { *c = 0; prix = atoi(c + 1); }
        char *e = tok + strlen(tok); while (e > tok && e[-1] == ' ') *--e = 0;
        cJSON *o = objetDe(tok); if (!o) continue;
        int deja = 0; for (int k = 0; k < h->nvend; k++) if (!strcmp(h->vend[k], tok)) deja = 1;
        if (deja) continue;
        int base = (int)jnum(o, "prix", 0);
        if (prix < 0) prix = jetons ? 1 + base / 1000 : base;
        if (prix > 0) { BTQ.prix[h->nvend] = prix; snprintf(h->vend[h->nvend++], 32, "%s", tok); }
    }
    BTQ.h = h; BTQ.enJetons = jetons;
}
/* la page Boutique (menus.h) : le prix de la ligne k (-1 : le prix habituel), et la monnaie (NULL : des pièces) */
static int btqPrix(Habitant *h, int k) { return h && h == BTQ.h && k >= 0 && k < VEND_MAX && BTQ.prix[k] > 0 ? BTQ.prix[k] : -1; }
static const char *btqJeton(Habitant *h) { return h && h == BTQ.h && BTQ.enJetons ? BTQ.jeton : NULL; }
static void btqFermer(void) { BTQ.h = NULL; BTQ.enJetons = 0; }

static void ouvrirExploits(Habitant *h) {
    boutiquesCharger(); btqFermer();
    btqRemplir(h, BTQ.exObjets, 1);
    if (!h->nvend) { M.nlignes = 0; dire("Je n'ai rien à échanger aujourd'hui..."); return; }
    MN.marchand = h; pageOuvrir(PG_BOUTIQUE);
}
/* des jetons pour un exploit (tour, raid, mission) : ajoute « + n Jetons » au message */
static void jetonsGagner(int n, char *msg, size_t cap) {
    boutiquesCharger(); if (n <= 0 || !objetDe(BTQ.jeton)) return;
    sacAjouter(BTQ.jeton, n);
    if (msg) { size_t l = strlen(msg); snprintf(msg + l, cap > l ? cap - l : 0, " + %d %s", n, objetNom(BTQ.jeton)); }
}

static int btqJetons(int quoi) { boutiquesCharger(); return quoi == 0 ? BTQ.jMission : quoi == 1 ? BTQ.jRaid : BTQ.jTour; }
static const char *btqJetonId(void) { boutiquesCharger(); return BTQ.jeton; }

/* ---------------------------------------------------------------- le marchand ambulant */
static unsigned ambHash(const char *s) { unsigned h = 2166136261u; while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; } return h; }
static void ambulantCarte(char *out, size_t n) {       /* la carte du jour (vide s'il n'y en a pas) */
    out[0] = 0; boutiquesCharger(); if (!BTQ.amActif || !BTQ.amCartes[0]) return;
    int nc = 0; for (const char *p = BTQ.amCartes; *p; p++) if (*p == ',') nc++;
    if (!nc) return;
    char j[12]; jourCourant(j, sizeof j); int k = (int)(ambHash(j) % (unsigned)nc);
    const char *p = BTQ.amCartes; while (k-- > 0) p = strchr(p, ',') + 1;
    const char *f = strchr(p, ','); size_t l = (size_t)(f - p); if (l >= n) l = n - 1;
    memcpy(out, p, l); out[l] = 0;
}
static void btqPnj(int id, int x, int z, const char *nom, const char *role, V3 cheveux, V3 habit) {
    if (C.npnj >= MAX_PNJ) return;
    Habitant *h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h);
    h->sorte = HB_PNJ; h->id = id; snprintf(h->nom, sizeof h->nom, "%s", nom); snprintf(h->role, sizeof h->role, "%s", role);
    h->x = h->x0 = x + .5f; h->z = h->z0 = z + .5f; h->rx0 = x; h->rz0 = z;
    h->corps = construirePerso(cheveux, habit); pnjSiNomme(h, !strcmp(role, "exploits")
        ? "yeux:grands-cils:5a3a8a,cheveux:chignon:e8e4dc,haut:veste:6b4fa0,bas:jupe-plissee:3a2c5a,chaussures:babies:2a2430,accessoire:lunettes:e0a92a"
        : "yeux:malins:5a3a1c,cheveux:milongs:7a4a22,barbe:guidon:7a4a22,haut:blouson-aventure:3f7d5c,bas:pantalon-cargo:8a6a44,chaussures:randonnee:7a4a22,chapeau:explorateur:8a6a44,accessoire:sac-aventure:c8553c");
    h->lect = lecteurNeuf(); h->bloqueAvant = C.bloque[z][x];
}
static int btqRole(const char *role) { for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].role, role)) return 1; return 0; }
/* appelé par carteCharger (après les joueurs de cartes) : le vendeur des Exploits sur sa carte, le marchand ambulant du jour */
static void boutiquesPlacer(void) {
    boutiquesCharger(); int x, z;
    albumPanneauPlacer();                 /* le panneau des photos du village (album.h) */
    commandesPlacer();                    /* le tableau des commandes et l'établi des villages (commandes.h) */
    jeux3dPlacer();                       /* l'arche de la Place des Jeux (jeux3d.h) */
    evtPlacer();                          /* l'hôte de l'événement en ligne et son étal (evenements3d.h) */
    chantier3dPlacer();                   /* l'échafaudage du Grand Chantier en cours (vivant.h) */
    if (BTQ.exCarte[0] && !strcmp(BTQ.exCarte, C.id) && !btqRole("exploits")
        && duelCaseLibre(BTQ.exX >= 0 ? BTQ.exX : C.L / 2 + 1, BTQ.exY >= 0 ? BTQ.exY : C.H / 2, &x, &z))
        btqPnj(96001, x, z, BTQ.exNom, "exploits", couleurHex("#e8e4dc"), couleurHex("#6b4fa0"));
    char c[64]; ambulantCarte(c, sizeof c);
    if (c[0] && !strcmp(c, C.id) && !btqRole("ambulant") && duelCaseLibre(C.L / 2, C.H / 2 + 1, &x, &z))
        btqPnj(96000, x, z, BTQ.amNom, "ambulant", couleurHex("#7a4a22"), couleurHex("#3f7d5c"));
}
static void ouvrirAmbulant(Habitant *h) {
    boutiquesCharger(); btqFermer();
    char l[1200]; snprintf(l, sizeof l, "%s", BTQ.amObjets);       /* les objets du jour : amNb tirés dans la liste, les mêmes toute la journée */
    char *tous[64]; int n = 0;
    for (char *tok = strtok(l, ",;"); tok && n < 64; tok = strtok(NULL, ",;")) { while (*tok == ' ') tok++; if (*tok) tous[n++] = tok; }
    char j[12]; jourCourant(j, sizeof j); unsigned g = ambHash(j) * 2654435761u + 7;
    for (int k = n - 1; k > 0; k--) { g = g * 1103515245u + 12345u; int r = (int)((g >> 8) % (unsigned)(k + 1)); char *t = tous[k]; tous[k] = tous[r]; tous[r] = t; }
    char choix[1200] = ""; size_t cl = 0;
    for (int k = 0; k < n && k < BTQ.amNb; k++) cl += (size_t)snprintf(choix + cl, sizeof choix - cl, "%s,", tous[k]);
    btqRemplir(h, choix, 0);
    { int r = calRemise(); if (r > 0) for (int k = 0; k < h->nvend; k++) { BTQ.prix[k] = BTQ.prix[k] * (100 - r) / 100; if (BTQ.prix[k] < 1) BTQ.prix[k] = 1; } }   /* une remise du calendrier */
    if (!h->nvend) { M.nlignes = 0; dire("J'ai tout vendu ! Reviens demain, je serai ailleurs."); return; }
    if (BTQ.amTexte[0] && !aDrap("ambulant:vu")) { poserDrap("ambulant:vu"); infoBreve(BTQ.amTexte); }
    MN.marchand = h; pageOuvrir(PG_BOUTIQUE);
}
/* A devant un habitant : la Boutique des Exploits ou le marchand ambulant ? (histoireParler) */
static int boutiquesParler(Habitant *h) {
    if (jeux3dParler(h)) return 1;                                /* la Place des Jeux (jeux3d.h) */
    if (evtParler(h)) return 1;                                   /* l'hôte de l'événement en ligne (evenements3d.h) */
    if (!strcmp(h->role, "exploits")) { ouvrirExploits(h); return 1; }
    if (!strcmp(h->role, "ambulant")) { ouvrirAmbulant(h); return 1; }
    return 0;
}
