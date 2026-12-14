/* duel_ligue.h — la campagne et le draft du Duel d'Animones (grande mise à jour, points 41 et 42 ; inclus par menus.h après duel.h).
   Tout se règle dans contenu/duel-ligue.json (atelier : « Ligue et draft du Duel ») :
   - la ligue des cartes : 8 badges de cartes, chacun tenu par le champion des cartes d'une ville (« ville » = la carte du monde) ;
     on affronte d'abord le joueur de cartes de la ville, puis son champion, qui donne le badge (drapeau « duel-badge-<id> »).
     Avec les 8 badges, le Grand Maître des cartes (« maitre » : sa carte, sa place, son deck) accepte un duel : le titre de joueur
     « Maître du Duel » et le drapeau « duel-maitre » ;
   - le draft entre amis : 2 à 8 joueurs (sur le NAS : /api/draft/...) ouvrent chacun « boosters » paquets de « cartes » cartes ;
     chacun prend une carte et passe le reste au voisin, jusqu'à la dernière ; puis chacun joue son paquet de cartes contre celui
     de chaque autre joueur (l'adversaire est joué par l'ordinateur avec le deck draftée par son ami), et le NAS tient le classement. */
#pragma once

/* ---------------------------------------------------------------- les réglages */
#define MAXLGB 12
static struct {
    int nb; struct { char id[24], nom[40], ville[48]; Col c; } b[MAXLGB];
    char mNom[40], mCarte[48], mSprite[32], mTexte[300], mDeck[400], mTitre[40]; int mX, mY, mNiv, mArgent, mPv;
    int drBoosters, drCartes, drGagne, drJoue;
} LGD; static int lgdGen = -1;
static void ligueCharger(void) {
    if (lgdGen == contenuGen) return;
    lgdGen = contenuGen; memset(&LGD, 0, sizeof LGD);
    snprintf(LGD.mNom, sizeof LGD.mNom, "Grand Maître des cartes"); snprintf(LGD.mTitre, sizeof LGD.mTitre, "Maître du Duel");
    LGD.mNiv = 5; LGD.mArgent = 3000; LGD.mPv = 30; LGD.mX = LGD.mY = -1; LGD.drBoosters = 3; LGD.drCartes = 8; LGD.drGagne = 200; LGD.drJoue = 50;
    cJSON *j = lireJSON("duel-ligue.json"); if (!j) return;
    cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "badges")) if (LGD.nb < MAXLGB) {
        int k = LGD.nb; snprintf(LGD.b[k].id, 24, "%s", jstr(it, "id", "")); snprintf(LGD.b[k].nom, 40, "%s", jstr(it, "nom", LGD.b[k].id));
        snprintf(LGD.b[k].ville, 48, "%s", jstr(it, "ville", "")); LGD.b[k].c = dCouleurHex(jstr(it, "couleur", ""), k);
        if (LGD.b[k].id[0] && LGD.b[k].ville[0]) LGD.nb++; }
    cJSON *m = cJSON_GetObjectItem(j, "maitre");
    if (m) { snprintf(LGD.mNom, 40, "%s", jstr(m, "nom", LGD.mNom)); snprintf(LGD.mCarte, 48, "%s", jstr(m, "carte", ""));
        snprintf(LGD.mSprite, 32, "%s", jstr(m, "sprite", "pnj-dresseur-d-animones")); snprintf(LGD.mTexte, 300, "%s", jstr(m, "texte", ""));
        snprintf(LGD.mTitre, 40, "%s", jstr(m, "titre", LGD.mTitre));
        LGD.mX = (int)jnum(m, "x", -1); LGD.mY = (int)jnum(m, "y", -1); LGD.mNiv = (int)jnum(m, "niveau", 5); LGD.mArgent = (int)jnum(m, "argent", 3000); LGD.mPv = (int)jnum(m, "pv", 30);
        cJSON *dk = cJSON_GetObjectItem(m, "deck"); size_t l = 0;
        cJSON_ArrayForEach(it, dk) if (cJSON_IsString(it) && l < sizeof LGD.mDeck - 34) l += (size_t)snprintf(LGD.mDeck + l, sizeof LGD.mDeck - l, "%s%s", l ? "," : "", it->valuestring); }
    cJSON *d = cJSON_GetObjectItem(j, "draft");
    if (d) { LGD.drBoosters = (int)jnum(d, "boosters", 3); LGD.drCartes = (int)jnum(d, "cartes", 8); LGD.drGagne = (int)jnum(d, "gagne", 200); LGD.drJoue = (int)jnum(d, "joue", 50); }
    cJSON_Delete(j);
}
static int ligueBadge(int k) { char b[48]; snprintf(b, sizeof b, "duel-badge-%s", LGD.b[k].id); return hasDrap(b); }
static int ligueNbBadges(void) { ligueCharger(); int n = 0; for (int k = 0; k < LGD.nb; k++) n += ligueBadge(k); return n; }
static int ligueBadgeDe(const char *carte) { ligueCharger(); for (int k = 0; k < LGD.nb; k++) if (!strcmp(LGD.b[k].ville, carte)) return k; return -1; }
#define DUEL_MAITRE_ID 90060
/* le Grand Maître sur sa carte : ligueMaitreAjouter (cartes.h) */
/* avant un duel contre un joueur de cartes (duelDresseur) : la ligue a ses règles. Renvoie 0 (et parle) si le duel n'a pas lieu. */
static int ligueAccepte(MObj *o) {
    ligueCharger();
    if (!strcmp(o->role, "cartes-maitre")) {
        int n = ligueNbBadges();
        if (n < LGD.nb) { char t[300]; snprintf(t, sizeof t, "Je n'affronte que ceux qui ont les %d badges de la ligue des cartes.|Tu en as %d. Les champions des cartes t'attendent dans les villes !", LGD.nb, n);
            dlgStart(o->nom, t, NULL); return 0; }
        return 1;
    }
    if (strcmp(o->role, "cartes-champion")) return 1;
    int b = ligueBadgeDe(C.id); if (b < 0) return 1;
    /* le champion d'une ville à badge : il faut d'abord battre le joueur de cartes de la ville */
    for (int k = 0; k < ndd; k++) if (!strcmp(DD[k].carte, C.id) && !DD[k].champion) {
        char cle[96]; snprintf(cle, sizeof cle, "duel:%s:%d", C.id, 90000 + k);
        if (!hasDrap(cle)) { char t[300]; snprintf(t, sizeof t, "Le badge %s se mérite !|Bats d'abord %s, ici même, puis reviens me voir.", LGD.b[b].nom, DD[k].nom); dlgStart(o->nom, t, NULL); return 0; }
    }
    return 1;
}
/* après un duel gagné contre un joueur de cartes (duelTerminer) : un badge, ou le titre du Grand Maître */
static void ligueApresVictoire(void) {
    ligueCharger(); size_t l = strlen(DU.gainTxt);
    if (DU.ddIdx == DUEL_MAITRE_ID - 90000) {
        if (!hasDrap("duel-maitre")) { setDrap("duel-maitre"); char t[64]; snprintf(t, sizeof t, "titre:%s", LGD.mTitre); setDrap(t);
            snprintf(DU.gainTxt + l, sizeof DU.gainTxt - l, "  -  Tu es %s !", LGD.mTitre); }
        return;
    }
    if (DU.ddIdx < 0 || DU.ddIdx >= ndd || !DD[DU.ddIdx].champion) return;
    int b = ligueBadgeDe(DD[DU.ddIdx].carte); if (b < 0 || ligueBadge(b)) return;
    char k[48]; snprintf(k, sizeof k, "duel-badge-%s", LGD.b[b].id); setDrap(k); compter("badges-duel", 1);
    snprintf(DU.gainTxt + l, sizeof DU.gainTxt - l, "  -  Badge %s ! (%d / %d)", LGD.b[b].nom, ligueNbBadges(), LGD.nb);
}
/* l'écran de la ligue (hub → Ligue des cartes) */
static int ligueUpdate(void) {
    if (DIN.back || DIN.ok || tapIn(50, DH - 96, 200, 64)) { sfx_back(); DU.mode = DM_HUB; }
    return 0;
}
static void ligueDraw(void) {
    ligueCharger(); dFond(); enTete("La ligue des cartes", 52); char b[200];
    int n = ligueNbBadges();
    snprintf(b, sizeof b, "%d / %d badges de cartes", n, LGD.nb); text(b, W / 2, 112, 24, HEX(0xffffff), 1, 1.5f, INK);
    for (int k = 0; k < LGD.nb; k++) {
        float x = W / 2.f - 4 * 150 + (k % 4) * 300 + 150, y = 230 + (k / 4) * 170.f; int g = ligueBadge(k);
        panelCol(x - 135, y - 70, 270, 150, 20, g ? RGBA(255, 248, 220, 0.95f) : RGBA(230, 225, 240, 0.85f));
        fillCircle(x, y - 18, 34, g ? LGD.b[k].c : GRIS); strokeCircle(x, y - 18, 34, 3, INK);
        if (g) starShape(x, y - 18, 20, CREAM); else text("?", x, y - 18, 30, DOUX2, 1, 0, INK);
        text(LGD.b[k].nom, x, y + 32, 19, INK, 1, 0, INK);
        const char *v = LGD.b[k].ville; carteMondeCharger(); for (int z = 0; z < CM.n; z++) if (!strcmp(CM.z[z].carte, v)) v = CM.z[z].nom;
        text(v, x, y + 56, 15, DOUX2, 1, 0, INK);
    }
    if (n >= LGD.nb && LGD.nb) snprintf(b, sizeof b, hasDrap("duel-maitre") ? "Tu es %s ! Le Grand Maître accepte toujours une revanche." : "Tous les badges ! Le %s t'attend.", hasDrap("duel-maitre") ? LGD.mTitre : LGD.mNom);
    else snprintf(b, sizeof b, "Dans chaque ville à badge : bats le joueur de cartes, puis son champion. Avec tous les badges, affronte le %s.", LGD.mNom);
    int nl = wrapText(b, 0, 0, W - 360, 19, INK, 24, -1, 0); panelCol(150, DH - 190, W - 300, nl * 24 + 30, 16, RGBA(255, 250, 235, 0.94f));
    wrapText(b, 170, DH - 168, W - 340, 19, INK, 24, -1, 1);
    button("Retour", 50, DH - 96, 200, 64, !touchMode, GRIS);
}

/* ---------------------------------------------------------------- le draft entre amis */
enum { DF_MENU, DF_CODE, DF_SALLE, DF_CHOIX, DF_DUELS };
static struct {
    int etat, sel, hote, nb, tour, total, attend, n, paquet[16], npaquet, pool[48], npool, dsel, adv, enDuel;
    char code[8], noms[8][28], ids[8][20], msg[160]; int vict[8], def[8], joue[8], fait[8];
    int advDeck[48], nadv; float pollT;
} DFT;
static void draftLire(cJSON *r) {
    if (!r) return;
    const char *e = jstr(r, "etat", "");
    if (jstr(r, "erreur", "")[0]) { snprintf(DFT.msg, sizeof DFT.msg, "%s", jstr(r, "erreur", "")); return; }
    snprintf(DFT.code, sizeof DFT.code, "%s", jstr(r, "code", DFT.code)); DFT.hote = (int)jnum(r, "hote", 0);
    DFT.nb = 0; cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "joueurs")) if (DFT.nb < 8) { int k = DFT.nb++;
        snprintf(DFT.noms[k], 28, "%s", jstr(it, "nom", "?")); snprintf(DFT.ids[k], 20, "%s", jstr(it, "id", ""));
        DFT.vict[k] = (int)jnum(it, "v", 0); DFT.def[k] = (int)jnum(it, "d", 0); DFT.joue[k] = (int)jnum(it, "contreMoi", 0); DFT.fait[k] = (int)jnum(it, "fait", 0); }
    DFT.tour = (int)jnum(r, "tour", 0); DFT.total = (int)jnum(r, "total", 0); DFT.attend = (int)jnum(r, "attend", 0);
    DFT.npaquet = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "paquet")) if (cJSON_IsString(it) && DFT.npaquet < 16) { int k = cdIdx(it->valuestring); if (k >= 0) DFT.paquet[DFT.npaquet++] = k; }
    DFT.npool = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "pool")) if (cJSON_IsString(it) && DFT.npool < 48) { int k = cdIdx(it->valuestring); if (k >= 0) DFT.pool[DFT.npool++] = k; }
    int av = DFT.etat;
    if (!strcmp(e, "attente")) DFT.etat = DF_SALLE; else if (!strcmp(e, "choix")) DFT.etat = DF_CHOIX; else if (!strcmp(e, "duels") || !strcmp(e, "fini")) DFT.etat = DF_DUELS;
    if (av != DFT.etat) { DFT.sel = 0; if (DFT.etat == DF_CHOIX) sfx_level(); }
}
static void draftAppel(const char *quoi, const char *extra) {
    char c[400]; snprintf(c, sizeof c, "{\"jeton\":\"%s\",\"code\":\"%s\"%s%s}", EL.jeton, DFT.code, extra && extra[0] ? "," : "", extra ? extra : "");
    char ch[40]; snprintf(ch, sizeof ch, "draft/%s", quoi);
    cJSON *r = netCall(ch, c, 5); if (!r) { snprintf(DFT.msg, sizeof DFT.msg, "%s", netErreur); return; }
    DFT.msg[0] = 0; draftLire(r); cJSON_Delete(r);
}
static void draftOuvrir(void) {
    if (!EL.jeton[0]) { sfx_back(); toast("Le draft se joue en ligne : ouvre ta partie sur le NAS."); return; }
    memset(&DFT, 0, sizeof DFT); DFT.etat = DF_MENU; DU.mode = DM_DRAFT; sfx_ok();
}
/* un duel du draft : mon paquet contre celui d'un ami (joué par l'ordinateur) */
static void draftDuel(int k) {
    char c[200]; snprintf(c, sizeof c, "\"contre\":\"%s\"", DFT.ids[k]);
    char corps[400]; snprintf(corps, sizeof corps, "{\"jeton\":\"%s\",\"code\":\"%s\",%s}", EL.jeton, DFT.code, c);
    cJSON *r = netCall("draft/deck", corps, 5); if (!r) { snprintf(DFT.msg, sizeof DFT.msg, "%s", netErreur); return; }
    DFT.nadv = 0; cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "deck")) if (cJSON_IsString(it) && DFT.nadv < 48) { int q = cdIdx(it->valuestring); if (q >= 0) DFT.advDeck[DFT.nadv++] = q; }
    cJSON_Delete(r);
    if (DFT.nadv < 5 || DFT.npool < 5) { snprintf(DFT.msg, sizeof DFT.msg, "Ce paquet n'est pas encore prêt."); return; }
    DFT.adv = k; DFT.enDuel = 1; DU.draft = 1;
    duelNouveau(DFT.noms[k], "", 3, 0, 0, "", "", 1);
}
static void draftDuelDecks(void) {                      /* duelNouveau : mon paquet du draft, et celui de l'ami */
    Camp *c = &DU.J[0]; c->ndeck = 0; for (int i = 0; i < DFT.npool && c->ndeck < 48; i++) c->deck[c->ndeck++] = DFT.pool[i];
    Camp *a = &DU.J[1]; a->ndeck = 0; for (int i = 0; i < DFT.nadv && a->ndeck < 48; i++) a->deck[a->ndeck++] = DFT.advDeck[i];
    c->pv = a->pv = DR.pv;
}
static void draftApresDuel(void) {                      /* duelTerminer */
    int g = DU.gagnant == 0; char e[80]; snprintf(e, sizeof e, "\"contre\":\"%s\",\"gagne\":%d", DFT.ids[DFT.adv], g);
    draftAppel("resultat", e);
    int pc = g ? LGD.drGagne : LGD.drJoue; if (pc > 0) { P.argent += pc; DU.gainPieces = pc; }
    snprintf(DU.gainTxt, sizeof DU.gainTxt, g ? "Draft : victoire contre %s ! +%d pièces" : "Draft : %s gagne cette fois. +%d pièces", DFT.noms[DFT.adv], pc);
    P.st[MI_JOUER]++;
}
static int draftUpdate(float dt) {
    ligueCharger();
    if (DFT.etat == DF_MENU) {
        if (DIN.up || DIN.down) { DFT.sel ^= 1; sfx_move(); }
        int pick = DIN.ok ? DFT.sel : -1;
        if (tapIn(W / 2.f - 200, 250, 400, 80)) pick = 0; if (tapIn(W / 2.f - 200, 350, 400, 80)) pick = 1;
        if (pick == 0) { DFT.code[0] = 0; draftAppel("creer", ""); }
        else if (pick == 1) { DFT.etat = DF_CODE; codeReset(); sfx_ok(); }
        if (DIN.back || tapIn(50, DH - 96, 200, 64)) { sfx_back(); DU.mode = DM_HUB; }
        return 0;
    }
    if (DFT.etat == DF_CODE) {
        int r = codeUpdate();
        if (r < 0) { DFT.etat = DF_MENU; sfx_back(); }
        else if (r > 0) { snprintf(DFT.code, sizeof DFT.code, "%s", CODE.code); draftAppel("rejoindre", ""); if (DFT.etat == DF_CODE) { DFT.etat = DF_MENU; } }
        return 0;
    }
    /* on demande des nouvelles au NAS toutes les 2 secondes (sauf pendant qu'on choisit) */
    if ((DFT.pollT -= dt) <= 0) { DFT.pollT = 2; if (!(DFT.etat == DF_CHOIX && !DFT.attend && DFT.npaquet)) draftAppel("etat", ""); }
    if (DFT.etat == DF_SALLE) {
        if (DFT.hote && DFT.nb >= 2 && (DIN.ok || tapIn(W / 2.f - 160, DH - 190, 320, 72))) { draftAppel("lancer", ""); sfx_ok(); }
        if (DIN.back || tapIn(50, DH - 96, 200, 64)) { draftAppel("quitter", ""); sfx_back(); DU.mode = DM_HUB; }
        return 0;
    }
    if (DFT.etat == DF_CHOIX) {
        int n = DFT.npaquet;
        if (n && !DFT.attend) {
            if (DIN.left) { DFT.sel = (DFT.sel + n - 1) % n; sfx_move(); } if (DIN.right) { DFT.sel = (DFT.sel + 1) % n; sfx_move(); }
            if (DIN.up && DFT.sel >= 6) { DFT.sel -= 6; sfx_move(); } if (DIN.down && DFT.sel + 6 < n) { DFT.sel += 6; sfx_move(); }
            int pick = DIN.ok ? DFT.sel : -1;
            for (int k = 0; k < n; k++) { float x = W / 2.f - 3 * 150 + (k % 6) * 150, y = 150 + (k / 6) * 210.f; if (tapIn(x, y, 140, 175)) { if (DFT.sel == k) pick = k; else { DFT.sel = k; sfx_move(); } } }
            if (pick >= 0) { char e[80]; snprintf(e, sizeof e, "\"carte\":\"%s\"", CD[DFT.paquet[pick]].id); draftAppel("choisir", e); sfx_item(); DFT.sel = 0; DFT.pollT = 1; }
        }
        if (DIN.back || tapIn(50, DH - 96, 200, 64)) { sfx_back(); DU.mode = DM_HUB; }     /* on peut revenir : le draft continue sur le NAS */
        return 0;
    }
    /* les duels : contre chaque autre joueur */
    { int l[8], n = 0; for (int k = 0; k < DFT.nb; k++) if (strcmp(DFT.ids[k], EL.id)) l[n++] = k;
      if (n) { if (DIN.up) { DFT.dsel = (DFT.dsel + n - 1) % n; sfx_move(); } if (DIN.down) { DFT.dsel = (DFT.dsel + 1) % n; sfx_move(); } }
      int pick = DIN.ok && n ? DFT.dsel : -1;
      for (int q = 0; q < n; q++) if (tapIn(W / 2.f + 40, 150 + q * 62.f, 420, 54)) pick = q;
      if (pick >= 0) { int k = l[pick]; if (DFT.joue[k]) { sfx_back(); snprintf(DFT.msg, sizeof DFT.msg, "Tu as déjà joué contre %s.", DFT.noms[k]); } else draftDuel(k); }
      if (DIN.back || tapIn(50, DH - 96, 200, 64)) { sfx_back(); DU.mode = DM_HUB; } }
    return 0;
}
static void draftDraw(void) {
    dFond(); enTete("Draft entre amis", 52); char b[200];
    if (DFT.etat == DF_MENU || DFT.etat == DF_CODE) {
        text("2 à 8 joueurs ouvrent des boosters ensemble, prennent une carte chacun leur tour, puis s'affrontent avec ce qu'ils ont pris.", W / 2, 170, 18, HEX(0xffffff), 1, 1.5f, INK);
        button("Créer une salle", W / 2.f - 200, 250, 400, 80, DFT.sel == 0 && !touchMode, MINT);
        button("Rejoindre avec un code", W / 2.f - 200, 350, 400, 80, DFT.sel == 1 && !touchMode, HEX(0xd6ecff));
        if (DFT.etat == DF_CODE) codeDraw("Code de la salle", "les 4 chiffres donnés par l'ami qui l'a créée");
    } else if (DFT.etat == DF_SALLE) {
        snprintf(b, sizeof b, "Salle %s", DFT.code); text(b, W / 2, 130, 40, HEX(0xffffff), 1, 2, INK);
        text("Donne ce code à tes amis : ils le tapent dans Draft entre amis → Rejoindre.", W / 2, 176, 18, HEX(0xffffff), 1, 1.5f, INK);
        for (int k = 0; k < DFT.nb; k++) { float x = W / 2.f - 300 + (k % 2) * 310, y = 210 + (k / 2) * 70.f; panelCol(x, y, 290, 58, 16, CREAM); text(DFT.noms[k], x + 145, y + 29, 22, INK, 1, 0, INK); }
        snprintf(b, sizeof b, "%d boosters de %d cartes chacun", LGD.drBoosters, LGD.drCartes); text(b, W / 2, DH - 230, 18, HEX(0xffffff), 1, 1.5f, INK);
        if (DFT.hote) button(DFT.nb >= 2 ? "Lancer le draft" : "Il faut au moins 2 joueurs", W / 2.f - 160, DH - 190, 320, 72, !touchMode, DFT.nb >= 2 ? SUN : GRIS);
        else text("L'ami qui a créé la salle lance le draft.", W / 2, DH - 154, 20, HEX(0xffffff), 1, 1.5f, INK);
    } else if (DFT.etat == DF_CHOIX) {
        snprintf(b, sizeof b, "Choix %d / %d   -   tes cartes : %d", DFT.tour + 1, DFT.total, DFT.npool); text(b, W / 2, 112, 22, HEX(0xffffff), 1, 1.5f, INK);
        if (DFT.attend || !DFT.npaquet) text("Tes amis choisissent... le paquet suivant arrive.", W / 2, 320, 26, HEX(0xffffff), 1, 2, INK);
        else for (int k = 0; k < DFT.npaquet; k++) { float x = W / 2.f - 3 * 150 + (k % 6) * 150, y = 150 + (k / 6) * 210.f;
            if (k == DFT.sel) fillRRect(x - 8, y - 8, 156, 191, 18, WITHA(FOCUS, 0.6f + 0.2f * sinf(gTime * 6)));
            dessinCarte(DFT.paquet[k], x, y, 140, 175, NULL, 0, 1); }
        if (DFT.npaquet && !DFT.attend && DFT.sel < DFT.npaquet) { const CarteD *d = &CD[DFT.paquet[DFT.sel]];
            snprintf(b, sizeof b, "%s : %s", d->nom, d->sorte == CS_ANIMONE ? (d->cap ? CA_AIDE[d->cap] : (d->type >= 0 ? TYPES[d->type].nom : "")) : d->texte);
            text(b, W / 2, DH - 140, 17, HEX(0xffffff), 1, 1.5f, INK); }
    } else {
        text("Le classement", W / 2.f - 260, 130, 26, HEX(0xffffff), 1, 1.5f, INK);
        int ord[8]; for (int k = 0; k < DFT.nb; k++) ord[k] = k;
        for (int a = 0; a < DFT.nb; a++) for (int c = a + 1; c < DFT.nb; c++) if (DFT.vict[ord[c]] > DFT.vict[ord[a]]) { int t = ord[a]; ord[a] = ord[c]; ord[c] = t; }
        for (int q = 0; q < DFT.nb; q++) { int k = ord[q]; float y = 160 + q * 54.f; panelCol(W / 2.f - 470, y, 420, 46, 14, !strcmp(DFT.ids[k], EL.id) ? HEX(0xfff4c8) : CREAM);
            snprintf(b, sizeof b, "%d. %s", q + 1, DFT.noms[k]); text(b, W / 2.f - 450, y + 23, 20, INK, 0, 0, INK);
            snprintf(b, sizeof b, "%d V - %d D", DFT.vict[k], DFT.def[k]); text(b, W / 2.f - 70, y + 23, 18, DOUX, 2, 0, INK); }
        text("Tes duels", W / 2.f + 250, 130, 26, HEX(0xffffff), 1, 1.5f, INK);
        int n = 0; for (int k = 0; k < DFT.nb; k++) if (strcmp(DFT.ids[k], EL.id)) { float y = 150 + n * 62.f;
            snprintf(b, sizeof b, DFT.joue[k] ? "%s : joué" : "Affronter %s", DFT.noms[k]);
            button(b, W / 2.f + 40, y, 420, 54, n == DFT.dsel && !touchMode, DFT.joue[k] ? GRIS : MINT); n++; }
        snprintf(b, sizeof b, "Ton paquet : %d cartes", DFT.npool); text(b, W / 2.f + 250, DH - 150, 18, HEX(0xffffff), 1, 1.5f, INK);
    }
    if (DFT.msg[0]) text(DFT.msg, W / 2, DH - 116, 18, HEX(0xffd0d0), 1, 1.5f, INK);
    button("Retour", 50, DH - 96, 200, 64, 0, GRIS);
}
