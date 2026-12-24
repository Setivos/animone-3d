#pragma once
/* Le Duel d'Animones dans le monde 3D : les écrans d'Animone 2D (duel.h, route.h, duel_ligue.h, sur la toile d'ecran2d.h)
   branchés au jeu : les joueurs de cartes des cartes (contenu/duel.json, « dresseurs »), le Grand Maître de la ligue,
   les cartes trouvées en expédition, les lignes de la page Aventures, l'invitation d'un joueur depuis l'écran « Amis » du Duel.
   Le monde appelle cartesMaj (monde.h, avant tout le reste) et cartesDessiner2D (à la fin du dessin 2D). */

/* ---------------------------------------------------------------- les joueurs de cartes du monde */
/* une case libre et dégagée (ses 8 voisines aussi), la plus proche d'un point de départ */
static int duelCaseLibre(int x, int y, int *ox, int *oy) {
    int best = 1 << 30;
    for (int zz = 1; zz < C.H - 1; zz++) for (int xx = 1; xx < C.L - 1; xx++) {
        int d = (xx - x) * (xx - x) + (zz - y) * (zz - y); if (d >= best || d < 4) continue;
        int ok = 1;
        for (int dz = -1; dz <= 1 && ok; dz++) for (int dx = -1; dx <= 1 && ok; dx++) {
            int cx = xx + dx, cz = zz + dz;
            if (C.bloque[cz][cx] || C.herbe[cz][cx]) ok = 0;
            for (int i = 0; i < C.npnj && ok; i++) if ((int)C.pnj[i].x == cx && (int)C.pnj[i].z == cz) ok = 0; }
        if (ok) { best = d; *ox = xx; *oy = zz; } }
    return best < (1 << 30);
}
/* un joueur de cartes, ajouté aux habitants de la carte (un habitant ordinaire, role « cartes… », id 90000 et plus) */
static Habitant *cartesHabitant(int id, int x, int z, const char *nom, const char *role, const char *texte, int niv, int argent, int champion) {
    if (C.npnj >= MAX_PNJ) return NULL;
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].id == id && !strncmp(C.pnj[i].role, "cartes", 6)) return NULL;   /* déjà là */
    Habitant *h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h);
    h->sorte = HB_PNJ; h->id = id; snprintf(h->role, sizeof h->role, "%s", role); snprintf(h->nom, sizeof h->nom, "%s", nom);
    h->niv = niv; h->argent = argent;
    h->x = h->x0 = x + .5f; h->z = h->z0 = z + .5f; h->angle = 0; h->rx0 = x; h->rz0 = z;
    if (texte && texte[0]) { snprintf(h->texte[0], 200, "%s", texte); h->ntexte = 1; }
    /* une tenue qui se reconnaît : violet (joueur de cartes), or (champion), nuit étoilée (le Grand Maître) */
    h->corps = !strcmp(role, "cartes-maitre") ? construirePerso(couleurHex("#e8e0ff"), couleurHex("#3b2a6b"))
             : champion ? construirePerso(couleurHex("#5a3a1c"), couleurHex("#e0a92a")) : construirePerso(couleurHex("#2b2236"), couleurHex("#8a5ad6"));
    pnjSiNomme(h, !strcmp(role, "cartes-maitre") ? "yeux:malins:5a4ac8,cheveux:longs:e8e0ff,barbe:barbe-longue:e8e0ff,haut:kimono:3b2a6b,bas:pantalon-large:2a2f4a,chaussures:sandales:8a5a34,chapeau:magicien:3b2a6b"
        : champion ? "yeux:malins:6b4a1f,cheveux:banane:5a3a1c,haut:champion:e0a92a,bas:pantalon:2a2f3a,chaussures:bottes-champion:e0a92a"
        : id % 2 ? "yeux:petillants:5a3a8a,cheveux:queue:2b2236,haut:teddy:8a5ad6,bas:short-jean:3d4f7a,chaussures:montantes:8a5ad6,accessoire:sacoche:e0a92a"
        : "yeux:malins:3a2a5a,cheveux:undercut:2b2236,haut:teddy:8a5ad6,bas:jean:2a2f3a,chaussures:baskets:8a5ad6,accessoire:lunettes:2b2236");
    h->lect = lecteurNeuf(); h->bloqueAvant = C.bloque[z][x];
    return h;
}
#include "duel_club.h"      /* le Club des Cartes, le duel classé, la coupe, la bourse (il lui faut cartesHabitant) */
static void ligueMaitreAjouter(void) {
    ligueCharger(); if (!LGD.mCarte[0] || strcmp(LGD.mCarte, C.id)) return;
    int x = LGD.mX, y = LGD.mY;
    if (x < 1 || y < 1 || x >= C.L - 1 || y >= C.H - 1 || C.bloque[y][x]) { if (!duelCaseLibre(C.L / 2, C.H / 2, &x, &y)) return; }
    cartesHabitant(DUEL_MAITRE_ID, x, y, LGD.mNom, "cartes-maitre", LGD.mTexte, LGD.mNiv, LGD.mArgent, 1);
}
/* appelé par carteCharger (carte.h) une fois la carte lue */
static void duelPnjAjouter(void) {
    clubHabitants();                        /* le Club des Cartes (duel_club.h) */
    if (C.interieur && !C.npnj) return;
    duelCharger();
    for (int k = 0; k < ndd; k++) { DresD *d = &DD[k]; if (strcmp(d->carte, C.id)) continue;
        int x = d->x, y = d->y;
        if (x < 1 || y < 1 || x >= C.L - 1 || y >= C.H - 1 || C.bloque[y][x]) {
            int ax = C.aDepart ? (int)C.departX : C.L / 2, ay = C.aDepart ? (int)C.departZ : C.H / 2;   /* près des habitants, sinon de l'arrivée */
            for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PNJ && C.pnj[i].id < 90000) { ax = (int)C.pnj[i].x; ay = (int)C.pnj[i].z; break; }
            if (!duelCaseLibre(ax, ay, &x, &y)) continue; }
        cartesHabitant(90000 + k, x, y, d->nom, d->champion ? "cartes-champion" : "cartes", d->texte, d->niveau, d->argent, d->champion);
    }
    ligueMaitreAjouter();                   /* le Grand Maître des cartes, sur sa carte (duel_ligue.h) */
}
/* les joueurs de duel.json (id 90000 et plus), et ceux posés dans l'éditeur de cartes (rôle « cartes » ou « cartes-champion ») */
static int cartesEstJoueur(const Habitant *h) { return h->sorte == HB_PNJ && !strncmp(h->role, "cartes", 6); }
static void duelPnjChoisi(int pick) {
    Habitant *o = duelPnj; duelPnj = NULL; if (!o) return;
    if (pick != 0) { dlgStart(o->nom, "Reviens quand tu veux ! Mes cartes t'attendent.", NULL); return; }
    char cle[96]; snprintf(cle, sizeof cle, "duel:%s:%d", C.id, o->id);
    int k = o->id - 90000; const char *deck = o->id == DUEL_MAITRE_ID ? LGD.mDeck : k >= 0 && k < ndd ? DD[k].deck : "";
    const char *sprite = o->id == DUEL_MAITRE_ID ? LGD.mSprite : k >= 0 && k < ndd ? DD[k].sprite : "";
    DU.retour = SUB_NONE;
    duelNouveau(o->nom, sprite, o->niv, !strcmp(o->role, "cartes-champion") || !strcmp(o->role, "cartes-maitre"), o->argent, deck, cle, 0);
    DU.ddIdx = k;
}
/* A devant un joueur de cartes (histoireParler) */
static void duelDresseur(Habitant *o) {
    duelCharger(); if (clubParler(o)) return;                /* quelqu'un du Club des Cartes (duel_club.h) */
    duelPnj = o;
    if (!ligueAccepte(o)) { duelPnj = NULL; return; }       /* la ligue des cartes : dans l'ordre (duel_ligue.h) */
    int neuf = duelDeckDepart();
    static char t[400]; static const char *ch[2] = {"Un duel !", "Pas maintenant"};
    char cle[96]; snprintf(cle, sizeof cle, "duel:%s:%d", C.id, o->id);
    snprintf(t, sizeof t, "%s%s%s", neuf ? "Tu n'as pas encore de cartes ? Tiens, voici ton premier deck de 20 cartes !|" : "",
             hasDrap(cle) ? "Une revanche ?" : !strcmp(o->role, "cartes-champion") ? "Si tu gagnes, une carte légendaire est pour toi. Prêt ?" : "On fait un duel ? Si tu gagnes, je te donne une carte rare !",
             neuf ? "|(Ton deck se règle dans le menu : Cartes, puis Deck.)" : "");
    if (neuf) { sfx_item(); sauverTout(); }
    if (o->ntexte && !hasDrap(cle) && !neuf) { char t2[400]; snprintf(t2, sizeof t2, "%s|%s", o->texte[0], t); snprintf(t, sizeof t, "%s", t2); }
    dlgChoix(o->nom, t, ch, 2, duelPnjChoisi);
}

/* ---------------------------------------------------------------- ce que d'autres parties du jeu demandent */
/* une expédition (vivant.h) : une carte commune du Duel, ajoutée à la collection */
static int duelCarteTrouvee(char *nom, size_t n) {
    duelCharger(); int c = cdHasard(-1, CR_COMMUNE, 0); if (c < 0) return 0;
    cdAjouter(CD[c].id, 1); snprintf(nom, n, "%s", CD[c].nom[0] ? CD[c].nom : "une carte"); return 1;
}
/* la page Aventures (vivant.h) : une petite info à droite des lignes Route des Cartes (0), Tournoi scellé (1), Studio photo (2) */
static int cartesAventureInfo(int quoi, char *b, size_t n) {
    vivantCharger();
    if (quoi == 0) { if (P.route[0]) snprintf(b, n, "En cours"); else if (P.routeMeilleur > 0) snprintf(b, n, "Record : %d", P.routeMeilleur); else return 0; return 1; }
    if (quoi == 1) { snprintf(b, n, "%s", enLigneNAS() ? "Le samedi" : "En ligne"); return 1; }
    if (quoi == 2) { int r = cpRestant(); snprintf(b, n, "%d cette semaine", r > 0 ? r : 0); return 1; }
    return 0;
}
/* l'écran « Amis » du Duel : inviter un joueur en ligne à un duel (3) ou un échange de cartes (4), comme devant lui dans le monde */
static void defiEnvoyer(int i, int genre) {
    if (i < 0 || i >= EL.nautres) return;
    if (!enLigneNAS()) { toast("Il faut une partie enregistrée sur le NAS."); return; }
    if (genre == 3 && !duelDeckPret()) { toast("Il te faut un deck complet pour un duel de cartes."); return; }
    snprintf(RC.cible, sizeof RC.cible, "%s", EL.autres[i].r.id); snprintf(RC.cibleNom, sizeof RC.cibleNom, "%s", EL.autres[i].r.nom);
    sub = SUB_NONE; DU.mode = DM_HUB;
    inviter(genre == 4 ? G_TROC_CARTES : G_DUEL);
    if (RC.etat == RC_INVITE) sfx_ok(); else toast(M.info[0] ? M.info : "L'invitation n'est pas partie.");
}

/* ---------------------------------------------------------------- l'écran du Duel par-dessus le monde */
static int cartesActif(void) { return sub != SUB_NONE || DLG.on; }
static int cartesMaj(float dt) {
    if (!cartesActif()) return 0;
    e2Toile(); e2Entrees(); gTime += dt;
    if (DLG.on) { dlgUpdate(dt); return 1; }
    switch (sub) {
    case SUB_DUEL: if (duelUpdate(dt) && sub == SUB_DUEL) sub = DU.retour; break;
    case SUB_ROUTE: routeUpdate(dt); break;
    case SUB_LISTE: listeUpdate(); break;
    case SUB_CPNOM: cartesPersoNomUpdate(); break;
    case SUB_DECKNOM: dkNomUpdate(); break;
    case SUB_MENU: sub = SUB_NONE; if (!menuRevenir(MN_CARTES)) menuOuvrir(); break;               /* retour au menu du jeu 3D */
    case SUB_BOUTIQUE: sub = SUB_NONE; pageOuvrir(PG_BOUTIQUE); break;  /* retour à la boutique */
    default: sub = SUB_NONE; break;
    }
    if (sub == SUB_NONE && !DLG.on) toWorldSong();
    return 1;
}
static void cartesDessiner2D(void) {
    float dt = 1 / 60.f;
    if (cartesActif()) {
        e2Toile();
        switch (sub) {
        case SUB_DUEL: duelDraw(); break;
        case SUB_ROUTE: routeDraw(); break;
        case SUB_LISTE: listeDraw(); break;
        case SUB_CPNOM: case SUB_DECKNOM: saisieDraw(); break;
        default: break;
        }
        dlgDraw();
    }
    toastDraw(dt);
}
