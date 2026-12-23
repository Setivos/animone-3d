/* duel_plus.h — ce que le Duel d'Animones a de plus dans la version 3D (idées choisies par steve, 2026-12-23), inclus après duel3d.h.
   Réglages : contenu/duel3d.json (D3).
   - les boosters gardés (P.boosters, page « Mes boosters ») : ceux des cadeaux, des défis, du club et du duel classé attendent là ;
   - les decks : les conseils pour le mien, un deck proposé par type avec mes cartes, les decks de départ ;
   - l'album : une carte en grand et en 3D, ses variantes rares, où la trouver, les récompenses par paliers ;
   - les défis du jour (P.dfJour, dfProg, dfPris) : defiEvent(« quoi », combien) là où les choses arrivent ;
   - dPick : choisir une carte dans une grille (la bourse d'échange, duel_club.h). */
#pragma once

/* ---------------------------------------------------------------- les boosters gardés */
static int boostersGardes(void) { int n = 0; for (int i = 0; i < P.nboosters; i++) n += P.boosters[i].n; return n; }
static void boosterGarder(int ext, int sorte, int type, int n) {
    duelCharger(); if (n <= 0 || !nexd) return; if (ext < 0 || ext >= nexd) ext = dDerniereActive(); if (sorte != BO_ELEMENTAIRE) type = -1;
    for (int i = 0; i < P.nboosters; i++) if (!strcmp(P.boosters[i].ext, EXD[ext].id) && P.boosters[i].sorte == sorte && P.boosters[i].type == type) { P.boosters[i].n = P.boosters[i].n + n > 99 ? 99 : P.boosters[i].n + n; return; }
    if (P.nboosters >= 24) { P.boosters[23].n += n; return; }
    snprintf(P.boosters[P.nboosters].ext, sizeof P.boosters[0].ext, "%s", EXD[ext].id); P.boosters[P.nboosters].sorte = sorte; P.boosters[P.nboosters].type = type; P.boosters[P.nboosters++].n = n;
}
/* des boosters gagnés : une édition active au hasard pour chacun */
static void boostersGagner(int n) { duelCharger(); int l[MAXEXD], k = dExtListe(0, l); for (int i = 0; i < n && k; i++) boosterGarder(l[varAlea(k)], BO_STANDARD, -1, 1); }
static int stSel = 0;
static void dStockRect(int k, float *x, float *y) { *x = W / 2.f - 540 + (k % 6) * 180.f; *y = 104 + (k / 6) * 262.f; }
static void dStockOuvrir(void) { DU.mode = DM_STOCK; stSel = 0; }
static int dStockUpdate(void) {
    int n = P.nboosters > 12 ? 12 : P.nboosters, pick = -1;
    if (n) { if (DIN.left) { stSel = (stSel + n - 1) % n; sfx_move(); } if (DIN.right) { stSel = (stSel + 1) % n; sfx_move(); }
        if (DIN.up && stSel >= 6) { stSel -= 6; sfx_move(); } if (DIN.down && stSel + 6 < n) { stSel += 6; sfx_move(); } if (stSel >= n) stSel = n - 1;
        if (DIN.ok) pick = stSel; for (int k = 0; k < n; k++) { float x, y; dStockRect(k, &x, &y); if (tapIn(x, y, 168, 250)) pick = k; } }
    if (pick >= 0) { int e = 0; for (int q = 0; q < nexd; q++) if (!strcmp(EXD[q].id, P.boosters[pick].ext)) e = q; int so = P.boosters[pick].sorte, ty = P.boosters[pick].type, ret = DU.retour;
        if (!--P.boosters[pick].n) { for (int q = pick; q < P.nboosters - 1; q++) P.boosters[q] = P.boosters[q + 1]; P.nboosters--; }
        duelBoosterSorte(e, so, ty, ret); DU.boDepuisMag = 2; sfx_ok(); return 0; }
    if (DIN.menu || DIN.y || tapIn(W - 300, DH - 88, 260, 66)) { DU.mode = DM_MAGASIN; sfx_ok(); return 0; }
    if (DIN.back || tapIn(40, DH - 88, 220, 66)) { DU.mode = DM_HUB; sfx_back(); }
    return 0;
}
static void dStockDraw(void) {
    dFond(); enTete("Mes boosters", 46); char b[80]; int n = P.nboosters > 12 ? 12 : P.nboosters;
    if (!n) { panel(W / 2.f - 380, 240, 760, 190, 26); text("Aucun booster en réserve", W / 2, 290, 30, INK, 1, 0, INK);
        wrapText("Tu en gagnes avec les défis du jour, le Club des Cartes, le duel classé et la coupe du week-end. La boutique en vend aussi.", W / 2.f - 330, 330, 660, 20, DOUX2, 26, -1, 1); }
    for (int k = 0; k < n; k++) { float x, y; dStockRect(k, &x, &y); int e = 0, f = k == stSel && !touchMode; for (int q = 0; q < nexd; q++) if (!strcmp(EXD[q].id, P.boosters[k].ext)) e = q;
        panelCol(x, y, 168, 250, 20, f ? SHADE(FOCUS, .55f) : HEX(0xf6eefa)); dSachet(P.boosters[k].sorte, e, x + 84, y + 100 + (f ? 4 * sinf(gTime * 4) : 0), 108, 0, 1);
        text(BO_NOM[P.boosters[k].sorte], x + 84, y + 198, 19, INK, 1, 0, INK); if (P.boosters[k].type >= 0 && P.boosters[k].type < NTYPES) text(TYPES[P.boosters[k].type].nom, x + 84, y + 222, 16, DOUX2, 1, 0, INK);
        snprintf(b, sizeof b, "x%d", P.boosters[k].n); pastille(b, x + 142, y + 22, 18, SUN); }
    button("Retour", 40, DH - 88, 220, 66, 0, GRIS); button(padLab(ACT_MENU, "La boutique"), W - 300, DH - 88, 260, 66, 0, SUN);
    if (n) text(touchMode ? "Touche un sachet pour l'ouvrir" : "A : ouvrir   B : retour", W / 2, DH - 54, 20, HEX(0xffffff), 1, 1.5f, INK);
}

static int d3Chance(void) { return D3.boVictoire > 0 && varAlea(D3.boVictoire) == 0; }            /* une victoire : parfois un booster */
static int d3BelleCarte(int c, int va) { duel3dCharger(); return D3.boScene && (va || (c >= 0 && CD[c].rarete == CR_LEGENDAIRE)); }
/* les variantes d'une carte en toutes lettres (« fleurie,royale ») : un échange, un deck en ligne */
static int cdVariantesTexte(const char *id, char *b, size_t n) { size_t l = 0; b[0] = 0; int m = cdVariantes(id); for (int q = 0; q < VARI.n; q++) if (m >> q & 1 && l + 26 < n) l += (size_t)snprintf(b + l, n - l, "%s%s", l ? "," : "", VARI.v[q].id); return l > 0; }
static void cdVariantesRecevoir(const char *id, const char *l) { char t[260]; snprintf(t, sizeof t, "%s", l ? l : ""); for (char *q = strtok(t, ","); q; q = strtok(NULL, ",")) cdVarianteDonner(id, varianteIdx(q)); }
static void dStylesVider(void) { memset(dStyleAdv, 0, sizeof dStyleAdv); }
static void dStylesLire(cJSON *o) { cJSON *x; cJSON_ArrayForEach(x, o) if (cJSON_IsString(x) && x->string) { int c = cdIdx(x->string); if (c >= 0) dStyleAdv[c] = (signed char)varianteIdx(x->valuestring); } }
static cJSON *dStylesTexte(void) {
    cJSON *o = NULL; for (int i = 0; i < P.ndeck; i++) { const Variante *v = varianteDeNum(cdStyle(P.deck[i])); if (!v) continue; if (!o) o = cJSON_CreateObject(); if (!cJSON_GetObjectItem(o, P.deck[i])) cJSON_AddStringToObject(o, P.deck[i], v->id); }
    if (!o) return NULL; cJSON *r = cJSON_CreateObject(); cJSON_AddItemToObject(r, "styles", o); return r;
}

/* ---------------------------------------------------------------- les défis du jour */
static int defiIdx(int k) {               /* le défi k du jour : tiré de la liste, sans doublon, le même pour tout le monde */
    static int l[8], fait = -1, g0 = 0; unsigned j = dJourGraine(); if (fait != D3.gen || g0 != (int)j) { fait = D3.gen; g0 = (int)j; int n = 0; unsigned g = j ^ 0x5bd1e995u;
        for (int essai = 0; essai < 200 && n < D3.dfNombre && D3.ndf; essai++) { g = g * 1103515245u + 12345u; int c = (int)((g >> 9) % (unsigned)D3.ndf), ok = 1;
            for (int q = 0; q < n; q++) if (l[q] == c) ok = 0; if ((!strcmp(D3.df[c].quoi, "club") && !D3.clubActif) || (!strcmp(D3.df[c].quoi, "classe") && !D3.classeActif)) ok = 0;
            if (ok) l[n++] = c; }
        for (; n < 8; n++) l[n] = -1; }
    return k >= 0 && k < 8 ? l[k] : -1;
}
static void defiJourMaj(void) { duel3dCharger(); char j[12]; dJourTexte(j, sizeof j); if (strcmp(j, P.dfJour)) { snprintf(P.dfJour, sizeof P.dfJour, "%s", j); memset(P.dfProg, 0, sizeof P.dfProg); P.dfPris = 0; } }
static int defisReussis(void) { defiJourMaj(); int n = 0; for (int k = 0; k < D3.dfNombre; k++) if (P.dfPris >> k & 1) n++; return n; }
static void defiEvent(const char *quoi, int n) {
    defiJourMaj(); if (!D3.dfActif) return;
    for (int k = 0; k < D3.dfNombre; k++) { int c = defiIdx(k); if (c < 0 || (P.dfPris >> k & 1) || strcmp(D3.df[c].quoi, quoi)) continue;
        P.dfProg[k] += n; if (P.dfProg[k] < D3.df[c].n) continue;
        P.dfPris |= 1 << k; P.argent += D3.df[c].pieces; boostersGagner(D3.df[c].boosters);
        char b[200]; size_t l = (size_t)snprintf(b, sizeof b, "Défi réussi : %s !", D3.df[c].texte); if (D3.df[c].pieces) l += (size_t)snprintf(b + l, sizeof b - l, " +%d pièces", D3.df[c].pieces); if (D3.df[c].boosters) snprintf(b + l, sizeof b - l, " +%d booster%s", D3.df[c].boosters, D3.df[c].boosters > 1 ? "s" : "");
        toast(b); sfx_item(); compter("defi-cartes", 1); }
}
static int d3NbDefis(void) { duel3dCharger(); int n = 0; if (D3.dfActif) for (int k = 0; k < D3.dfNombre; k++) if (defiIdx(k) >= 0) n++; return n; }
static int dDefisUpdate(void) {
    if (DIN.ok || tapIn(W / 2.f - 230, 548, 460, 76)) { if (duelDefiFait()) { sfx_back(); toast("Duel du jour réussi ! Reviens demain pour un nouveau."); } else duelDefiJour(); return 0; }
    if (DIN.back || tapIn(40, DH - 88, 220, 66)) { DU.mode = DM_HUB; sfx_back(); }
    return 0;
}
static void dDefisDraw(void) {
    dFond(); enTete("Les défis du jour", 46); defiJourMaj(); char b[160]; int n = 0;
    for (int k = 0; k < D3.dfNombre && D3.dfActif; k++) { int c = defiIdx(k); if (c < 0) continue; float y = 100 + n * (D3.dfNombre > 4 ? 70.f : 104.f), h = D3.dfNombre > 4 ? 62 : 92; n++; int pris = P.dfPris >> k & 1, p = P.dfProg[k] > D3.df[c].n || pris ? D3.df[c].n : P.dfProg[k];
        panelCol(W / 2.f - 460, y, 920, h, 20, pris ? HEX(0xdff2dc) : CREAM); if (pris) starShape(W / 2.f - 420, y + h / 2, 20, HEX(0xffc933)); else { fillCircle(W / 2.f - 420, y + h / 2, 19, SHADE(SUN, .4f)); snprintf(b, sizeof b, "%d", k + 1); text(b, W / 2.f - 420, y + h / 2, 22, INK, 1, 0, INK); }
        text(D3.df[c].texte, W / 2.f - 380, y + h * .33f, 23, INK, 0, 0, INK);
        fillRRect(W / 2.f - 380, y + h * .66f - 6, 480, 14, 7, HEX(0xe4d8e8)); if (p > 0) fillRRect(W / 2.f - 380, y + h * .66f - 6, 480.f * p / D3.df[c].n, 14, 7, pris ? MINT : SUN); snprintf(b, sizeof b, "%d / %d", p, D3.df[c].n); text(b, W / 2.f + 116, y + h * .66f, 17, DOUX2, 0, 0, INK);
        size_t l = 0; b[0] = 0; if (D3.df[c].pieces) l += (size_t)snprintf(b, sizeof b, "+%d pièces", D3.df[c].pieces); if (D3.df[c].boosters) snprintf(b + l, sizeof b - l, "%s%d booster%s", l ? " et " : "", D3.df[c].boosters, D3.df[c].boosters > 1 ? "s" : ""); pastille(pris ? "Réussi !" : b, W / 2.f + 340, y + h / 2, 19, pris ? MINT : SUN); }
    if (!n) text("Pas de petits défis aujourd'hui.", W / 2, 240, 24, HEX(0xffffff), 1, 1.5f, INK);
    int t1, t2; dDefiTypes(&t1, &t2); int fait = duelDefiFait(); button("", W / 2.f - 230, 548, 460, 76, !touchMode, fait ? HEX(0xd8e8d0) : MINT); text(fait ? "Duel du jour : réussi !" : "Jouer le duel du jour", W / 2, 574, 25, INK, 1, 0, INK);
    snprintf(b, sizeof b, "Un deck imposé, %s et %s : un booster à gagner", TYPES[t1].nom, TYPES[t2].nom); text(b, W / 2, 604, 16, DOUX2, 1, 0, INK);
    button("Retour", 40, DH - 88, 220, 66, 0, GRIS); if (!touchMode) text("A : le duel du jour   B : retour", W / 2, DH - 54, 18, HEX(0xffffff), 1, 1.5f, INK);
}

/* ---------------------------------------------------------------- les conseils et les decks proposés */
static char dkAvant[40][32]; static int ndkAvant = 0;             /* le deck d'avant une proposition : « Remettre mon deck » */
static void deckGarderAvant(void) { memcpy(dkAvant, P.deck, sizeof dkAvant); ndkAvant = P.ndeck; }
/* les types pour lesquels j'ai de quoi faire un deck, du meilleur au moins bon */
static int deckTypes(int *l, float *note, int max) {
    int n = 0;
    for (int t = 0; t < NTYPES; t++) { float v[8] = {0}; int k = 0;
        for (int i = 0; i < P.ncartes; i++) { int c = cdIdx(P.cartes[i].id); if (c < 0 || CD[c].sorte != CS_ANIMONE || CD[c].type != t) continue; float x = cdValeur(c) * (P.cartes[i].n > 1 ? 1.7f : 1); k++;
            for (int q = 0; q < 8; q++) if (x > v[q]) { for (int r = 7; r > q; r--) v[r] = v[r - 1]; v[q] = x; break; } }
        if (k < 2) continue; float s = 0; for (int q = 0; q < 8; q++) s += v[q];
        int p = 0; while (p < n && note[p] >= s) p++;
        if (p >= max) continue; if (n < max) n++;
        for (int q = n - 1; q > p; q--) { l[q] = l[q - 1]; note[q] = note[q - 1]; }
        l[p] = t; note[p] = s; }
    return n;
}
static void deckConseil(int type) { deckGarderAvant(); dDeckType = type; deckAuto(1); dDeckType = -1; }
/* les conseils pour le deck du moment : une ligne chacun ; bon[i] : 1 c'est bien, 0 à revoir */
static int deckAvis(char (*b)[150], int *bon, int max) {
    int an = 0, cout = 0, faible = 0, cher = 0, orph = 0, nt[MAX_TYPES] = {0}, terOk = 0, ter = 0, obj = 0, pg = 0, n = 0; char ex[40] = "";
    for (int i = 0; i < P.ndeck; i++) { int c = cdIdx(P.deck[i]); if (c < 0) continue; const CarteD *d = &CD[c]; cout += d->cout; if (d->cout <= 2) faible++; if (d->cout >= 4) cher++;
        if (d->sorte == CS_ANIMONE) { an++; if (d->type >= 0) nt[d->type]++; if (d->evoDe >= 0) { int ok = 0; for (int q = 0; q < P.ndeck; q++) { int k = cdIdx(P.deck[q]); if (k >= 0 && CD[k].esp == d->evoDe) ok = 1; } if (!ok) { orph++; snprintf(ex, sizeof ex, "%s", d->nom); } } }
        else if (d->sorte == CS_OBJET) obj++; else if (d->sorte == CS_PIEGE) pg++; }
    for (int i = 0; i < P.ndeck; i++) { int c = cdIdx(P.deck[i]); if (c >= 0 && CD[c].sorte == CS_TERRAIN) { ter++; if (CD[c].type >= 0 && nt[CD[c].type] >= 3) terOk++; } }
    int t1 = 0; for (int t = 1; t < NTYPES; t++) if (nt[t] > nt[t1]) t1 = t;
    #define AVIS(ok, ...) do { if (n < max) { snprintf(b[n], 150, __VA_ARGS__); bon[n++] = ok; } } while (0)
    if (P.ndeck < DR.deck) AVIS(0, "Il manque %d cartes : « Compléter » choisit pour toi.", DR.deck - P.ndeck);
    if (an < DR.animones - 3) AVIS(0, "Seulement %d Animones : vise %d ou plus, tu as trois places à tenir.", an, DR.animones - 2); else AVIS(1, "%d Animones : de quoi garder tes trois places occupées.", an);
    if (P.ndeck && cout > P.ndeck * 28 / 10) AVIS(0, "Beaucoup de cartes chères (%d) : mets-en à 1 ou 2 énergies pour bien démarrer.", cher);
    else if (faible >= P.ndeck / 3) AVIS(1, "Assez de cartes à petit prix (%d) pour jouer dès le premier tour.", faible); else AVIS(0, "Peu de cartes à petit prix (%d) : tes premiers tours seront lents.", faible);
    if (orph) AVIS(0, "%s n'a pas sa forme de base dans le deck : elle coûtera son plein prix.", ex);
    if (nt[t1] >= 5) AVIS(1, "Un deck %s bien uni : les terrains et la météo lui iront bien.", TYPES[t1].nom); else AVIS(0, "Tes types sont très mélangés : cinq Animones du même type profitent d'un terrain.");
    if (ter > terOk) AVIS(0, "%d terrain%s ne sert à presque personne dans ce deck.", ter - terOk, ter - terOk > 1 ? "s" : "");
    if (!obj && !pg) AVIS(0, "Ni objet ni piège : deux ou trois surprennent l'adversaire.");
    #undef AVIS
    return n;
}
static int coSel = 0;
static void dConseilRect(int k, float *x, float *y) { *x = W / 2.f + 60; *y = 164 + k * 82.f; }
static int dConseilsUpdate(void) {
    int l[6], n; float note[6]; for (int i = 0; i < 6; i++) { l[i] = -1; note[i] = 0; } n = deckTypes(l, note, 5); int tot = n + (ndkAvant > 0), pick = -1;
    if (tot) { if (DIN.up) { coSel = (coSel + tot - 1) % tot; sfx_move(); } if (DIN.down) { coSel = (coSel + 1) % tot; sfx_move(); } if (coSel >= tot) coSel = tot - 1; if (DIN.ok) pick = coSel; }
    for (int k = 0; k < tot; k++) { float x, y; dConseilRect(k, &x, &y); if (tapIn(x, y, 520, 74)) pick = k; }
    if (pick >= 0 && pick < n) { char b[120]; deckConseil(l[pick]); sfx_ok(); snprintf(b, sizeof b, "Un deck %s avec tes meilleures cartes ! « Remettre mon deck » reprend l'ancien.", TYPES[l[pick]].nom); toast(b); sauverTout(); }
    else if (pick == n && ndkAvant) { static char q[40][32]; int nq = P.ndeck; memcpy(q, P.deck, sizeof q); memcpy(P.deck, dkAvant, sizeof P.deck); P.ndeck = ndkAvant; memcpy(dkAvant, q, sizeof q); ndkAvant = nq; deckNettoyer(); sfx_ok(); toast("Ton deck d'avant est de retour."); sauverTout(); }
    if (DIN.back || tapIn(40, DH - 88, 220, 66)) { DU.mode = DM_DECK; sfx_back(); }
    return 0;
}
static void dConseilsDraw(void) {
    dFond(); enTete("Conseils pour mon deck", 46); char av[8][150], b[140]; int bon[8], na = deckAvis(av, bon, 7); float x = W / 2.f - 580, y = 112;
    panel(x, y, 600, 500, 26); text("Ton deck", x + 300, y + 32, 26, INK, 1, 0, INK); y += 70;
    for (int i = 0; i < na; i++) { fillCircle(x + 34, y, 13, bon[i] ? MINT : HEX(0xffc27a)); text(bon[i] ? "+" : "!", x + 34, y, 20, INK, 1, 0, INK); y += 24 * wrapText(av[i], x + 58, y, 520, 18, INK, 24, -1, 1) + 14; }
    int l[6], n; float note[6]; for (int i = 0; i < 6; i++) { l[i] = -1; note[i] = 0; } n = deckTypes(l, note, 5);
    text("Decks proposés avec tes cartes", W / 2.f + 320, 134, 24, HEX(0xffffff), 1, 1.5f, INK);
    for (int k = 0; k < n; k++) { float bx, by; dConseilRect(k, &bx, &by); int f = !touchMode && coSel == k, e = note[0] > 0 ? (int)(note[k] / note[0] * 5 + .5f) : 0; button("", bx, by, 520, 74, f, SHADE(typeCol(l[k]), .3f));
        snprintf(b, sizeof b, "Deck %s", TYPES[l[k]].nom); text(b, bx + 24, by + 35, 25, INK, 0, 0, INK); for (int q = 0; q < 5; q++) starShape(bx + 330 + q * 34, by + 35, 13, q < e ? HEX(0xffc933) : HEX(0xffffff)); }
    if (ndkAvant) { float bx, by; dConseilRect(n, &bx, &by); button("Remettre mon deck d'avant", bx, by, 520, 74, !touchMode && coSel == n, HEX(0xd6ecff)); }
    if (!n) text("Il te faut plus de cartes : ouvre des boosters !", W / 2.f + 320, 240, 20, HEX(0xffffff), 1, 1.5f, INK);
    button("Retour", 40, DH - 88, 220, 66, 0, GRIS); if (!touchMode) text("Haut / bas : choisir   A : prendre ce deck   B : retour", W / 2.f + 60, DH - 54, 18, HEX(0xffffff), 1, 1.5f, INK);
}

/* ---------------------------------------------------------------- les decks de départ, un par type */
static int dpSel = 0;
static int departA(int k) { char c[48]; snprintf(c, sizeof c, "deck-depart:%s", D3.dep[k].id); return hasDrap(c); }
static int departsPris(void) { int n = 0; for (int k = 0; k < D3.ndep; k++) if (departA(k)) n++; return n; }
static int departPrix(int k) { return departsPris() < D3.offerts ? 0 : D3.dep[k].prix; }
static void departJouer(int k) {          /* son deck devient le mien */
    deckGarderAvant(); P.ndeck = 0; char l[700]; snprintf(l, sizeof l, "%s", D3.dep[k].cartes);
    for (char *t = strtok(l, ","); t && P.ndeck < DR.deck; t = strtok(NULL, ",")) if (cdIdx(t) >= 0) snprintf(P.deck[P.ndeck++], sizeof P.deck[0], "%s", t);
    deckNettoyer(); if (P.ndeck < DR.deck) deckAuto(0);
}
static void departPrendre(int k) {
    char c[48], l[700]; snprintf(c, sizeof c, "deck-depart:%s", D3.dep[k].id); P.argent -= departPrix(k); setDrap(c); snprintf(l, sizeof l, "%s", D3.dep[k].cartes);
    for (char *t = strtok(l, ","); t; t = strtok(NULL, ",")) if (cdIdx(t) >= 0) cdAjouter(t, 1);
    departJouer(k); duelClasseurVerif(); sauverTout(); DSON(SN_DUEL_RARE, sfx_level()); snprintf(l, sizeof l, "« %s » est à toi : 20 cartes, et c'est ton deck !", D3.dep[k].nom); toast(l);
}
static void departChoisi(int r) { if (r == 0 && dpSel < D3.ndep) { if (departA(dpSel)) { departJouer(dpSel); sauverTout(); toast("Ce deck est maintenant le tien. L'ancien : Conseils → Remettre mon deck."); } else departPrendre(dpSel); } }
static void dDepartRect(int k, float *x, float *y) { *x = W / 2.f - 600 + (k % 4) * 302.f; *y = 100 + (k / 4) * 172.f; }
static int dDepartsUpdate(void) {
    int n = D3.ndep > 12 ? 12 : D3.ndep, pick = -1;
    if (n) { if (DIN.left) { dpSel = (dpSel + n - 1) % n; sfx_move(); } if (DIN.right) { dpSel = (dpSel + 1) % n; sfx_move(); } if (DIN.up && dpSel >= 4) { dpSel -= 4; sfx_move(); } if (DIN.down && dpSel + 4 < n) { dpSel += 4; sfx_move(); } if (dpSel >= n) dpSel = 0;
        if (DIN.ok) pick = dpSel; for (int k = 0; k < n; k++) { float x, y; dDepartRect(k, &x, &y); if (tapIn(x, y, 290, 160)) pick = k; } }
    if (pick >= 0) { dpSel = pick; int px = departPrix(pick); char b[300]; static const char *ch[2]; ch[1] = "Pas maintenant";
        if (departA(pick)) { snprintf(b, sizeof b, "Jouer avec « %s » ?", D3.dep[pick].nom); ch[0] = "En faire mon deck"; }
        else if (P.argent < px) { sfx_back(); toast("Tu n'as pas assez de pièces."); return 0; }
        else { if (px) snprintf(b, sizeof b, "« %s » : 20 cartes pour %d pièces.|%s", D3.dep[pick].nom, px, D3.dep[pick].texte); else snprintf(b, sizeof b, "« %s » : 20 cartes, offertes !|%s|Tu n'en as qu'un gratuit : choisis bien.", D3.dep[pick].nom, D3.dep[pick].texte); ch[0] = px ? "L'acheter" : "Le prendre"; }
        sfx_ok(); dlgChoix("Decks de départ", b, ch, 2, departChoisi); return 0; }
    if (DIN.back || tapIn(40, DH - 88, 220, 66)) { DU.mode = DM_DECK; sfx_back(); }
    return 0;
}
static void dDepartsDraw(void) {
    dFond(); enTete("Decks de départ", 46); char b[80], l[700]; snprintf(b, sizeof b, "%d pièces", P.argent); panelCol(W - 230, 22, 200, 46, 16, SUN); text(b, W - 130, 45, 24, INK, 1, 0, INK);
    for (int k = 0; k < D3.ndep && k < 12; k++) { float x, y; dDepartRect(k, &x, &y); int a = departA(k), px = departPrix(k), f = k == dpSel && !touchMode; Col c = D3.dep[k].type >= 0 ? typeCol(D3.dep[k].type) : SUN;
        panelCol(x, y, 290, 160, 20, f ? SHADE(FOCUS, .55f) : SHADE(c, .55f)); dTexteFit(D3.dep[k].nom, x + 124, y + 28, 22, 156, INK, 0, 0); wrapText(D3.dep[k].texte, x + 124, y + 56, 154, 14, DOUX2, 17, -1, 1);
        int q = 0; snprintf(l, sizeof l, "%s", D3.dep[k].cartes); for (char *t = strtok(l, ","); t && q < 3; t = strtok(NULL, ",")) { int ci = cdIdx(t); static int vu; if (ci < 0 || CD[ci].sorte != CS_ANIMONE || (q && ci == vu)) continue; vu = ci; dessinCarte(ci, x + 12 + q * 20, y + 18 + q * 10, 72, 90, NULL, 0, 1); q++; }
        snprintf(b, sizeof b, "%d pièces", px); pastille(a ? "À toi" : px ? b : "Offert !", x + 210, y + 138, 16, a ? MINT : px ? SUN : HEX(0xffb0cc)); }
    button("Retour", 40, DH - 88, 220, 66, 0, GRIS); text(departsPris() < D3.offerts ? "Le premier est offert : choisis ton type préféré !" : "Vingt cartes prêtes à jouer. Elles rejoignent aussi ta collection.", W / 2.f + 60, DH - 54, 19, HEX(0xffffff), 1, 1.5f, INK);
}

/* ---------------------------------------------------------------- l'album : les paliers, une carte en grand */
static void albumVerif(void) {
    duel3dCharger(); int n = cdDifferentes(-1);
    for (int k = 0; k < D3.nal; k++) { char c[40]; snprintf(c, sizeof c, "album-cartes:%d", D3.al[k].n); if (n < D3.al[k].n || hasDrap(c)) continue; setDrap(c); P.argent += D3.al[k].pieces; boostersGagner(D3.al[k].boosters);
        snprintf(dRecompTxt, sizeof dRecompTxt, "Album : %d cartes différentes ! +%d pièces, +%d booster%s", D3.al[k].n, D3.al[k].pieces, D3.al[k].boosters, D3.al[k].boosters > 1 ? "s" : ""); toast(dRecompTxt); DSON(SN_DUEL_CLASSEUR, sfx_level()); }
}
static int albumSuivant(void) { duel3dCharger(); int n = cdDifferentes(-1); for (int k = 0; k < D3.nal; k++) if (n < D3.al[k].n) return k; return -1; }
static void albumBandeau(void) {          /* en bas de l'album : où on en est, tout confondu */
    int b1 = 0, v = 0; for (int i = 0; i < P.ncartes; i++) { b1 += P.cartes[i].b > 0; for (int q = 0; q < VARI.n; q++) v += P.cartes[i].var >> q & 1; }
    char b[200]; int k = albumSuivant(), n = cdDifferentes(-1); size_t l = (size_t)snprintf(b, sizeof b, "%d cartes, %d brillante%s, %d variante%s", n, b1, b1 > 1 ? "s" : "", v, v > 1 ? "s" : "");
    if (k >= 0) snprintf(b + l, sizeof b - l, "  -  encore %d pour la prochaine récompense", D3.al[k].n - n); dTexteFit(b, W / 2, DH - 16, 15, 700, HEX(0xfff6e0), 1, 1.5f);
}
static int alVar = 0; static float alT = 0; static Lecteur alLect; static int alCarte = -1;
static int alListeVar(int c, int *l) { int n = 0; l[n++] = 0; variantesCharger(); if (CD[c].sorte == CS_ANIMONE) for (int q = 1; q <= VARI.n; q++) l[n++] = q; return n; }
static void alVarRect(int q, float *x, float *y) { *x = W / 2.f - 40 + (q % 5) * 126.f; *y = 556 + (q / 5) * 54.f; }
static int dAlbumDetailUpdate(void) {
    int c = DU.detail, l[MAX_VARIANTES + 1], n = alListeVar(c, l), i = cdRang(CD[c].id), pick = -1;
    if (DIN.left && n > 1) { alVar = (alVar + n - 1) % n; sfx_move(); } if (DIN.right && n > 1) { alVar = (alVar + 1) % n; sfx_move(); }
    if (DIN.ok && i >= 0) pick = alVar; for (int q = 0; q < n && n > 1; q++) { float x, y; alVarRect(q, &x, &y); if (tapIn(x, y, 118, 46)) pick = q; }
    if (pick >= 0 && n > 1) { alVar = pick; int v = l[pick]; if (i < 0 || (v && !(P.cartes[i].var >> (v - 1) & 1))) { sfx_back(); toast("Tu n'as pas encore cette variante : elle se cache dans les boosters."); } else { P.cartes[i].vc = v; BRUIT("carte-prendre", sfx_ok()); toast(v ? "Ta carte montre cette variante, même en duel." : "Ta carte reprend son aspect normal."); } return 0; }
    if (DIN.y && CD[c].esp >= 0) sfx_cri(ESP[CD[c].esp].id, CD[c].type >= 0 ? TYPES[CD[c].type].id : "");
    if (DIN.back || DIN.ok || DIN.tap) { DU.detail = -1; sfx_back(); sauverTout(); }
    return 0;
}
static void dAlbumDetailDraw(void) {
    int c = DU.detail, a = cdPossede(CD[c].id), i = cdRang(CD[c].id), l[MAX_VARIANTES + 1], n = alListeVar(c, l); char b[200]; if (alVar >= n) alVar = 0;
    if (alCarte != c) { alCarte = c; alT = gTime; alLect = lecteurNeuf(); alVar = i >= 0 ? P.cartes[i].vc : 0; }
    fillRect(0, 0, W, DH, RGBA(30, 20, 50, .82f)); int v = l[alVar], av = i >= 0 && (!v || P.cartes[i].var >> (v - 1) & 1), sil = !a; const CarteD *d = &CD[c];
    float cx = W / 2.f - 580;
    if (a) { dVarCarte = av ? v : 0; dessinCarteEx(c, cx, 90, 250, 313, NULL, 0, 1, P.cartes[i].b > 0); dVarCarte = 0; } else { dessinCarte(-1, cx, 90, 250, 313, NULL, 1, .8f); text("?", cx + 125, 246, 110, HEX(0xffffff), 1, 4, INK); }
    /* l'Animone en 3D, avec la variante choisie (une silhouette tant qu'on ne l'a pas) */
    if (d->esp >= 0) { float px = cx + 270, pw = 250; panelCol(px, 90, pw, 313, 22, SHADE(d->type >= 0 ? typeCol(d->type) : SKY, .6f)); Espece *e = CARTES3D_OPT > 0 || ESP[d->esp].charge ? espece(d->esp) : NULL;
        if (e && e->modele.mesh.n && apercuDebut(px + 6, 96, pw - 12, 301, v3(0, 1.2f, 3.3f), v3(0, .52f, 0))) {
            lecteurJouer(&alLect, &e->modele, "attente"); alLect.t = gTime - alT; dessinerOmbre(v3(0, -.02f, 0), .5f); float k = sil || !av ? .03f : 1; if (k < 1) { glUseProgram(P3OS); glUniform1f(U3OS.brut, 1); }
            dessinerVariante(e, k < 1 ? 0 : v, m4rotY(.4f + (gTime - alT) * .7f), &alLect, 0, k, k, k * 1.6f, 1); if (k < 1) { glUseProgram(P3OS); glUniform1f(U3OS.brut, 0); } apercuFin(); }
        else drawEsp(d->esp, px + pw / 2, 380, 230, 0, 1, sil ? HEX(0x3a3050) : HEX(0xffffff)); }
    float tx = W / 2.f - 40;
    if (a) { dCarteTexte(c, tx, 112, 600); snprintf(b, sizeof b, "Tu en as %d%s, %d dans ton deck", a, P.cartes[i].b ? " (dont une brillante)" : "", cdDansDeck(d->id)); text(b, tx, 520, 18, HEX(0xffe9b0), 0, 1.5f, INK); }
    else { snprintf(b, sizeof b, "Carte %03d  -  %s", d->num, RAR_NOM[d->rarete]); text(b, tx, 112, 26, HEX(0xffffff), 0, 1.5f, INK); snprintf(b, sizeof b, "Tu n'as pas encore cette carte. Elle se trouve dans les boosters « %s »%s, à la bourse d'échange, ou en battant des joueurs de cartes.", d->ext >= 0 ? EXD[d->ext].nom : "?", d->rarete == CR_LEGENDAIRE ? " (surtout les Premium)" : ""); wrapText(b, tx, 160, 560, 20, HEX(0xffffff), 27, -1, 1); }
    if (n > 1) for (int q = 0; q < n; q++) { float x, y; alVarRect(q, &x, &y); int va = l[q], ok = i >= 0 && (!va || P.cartes[i].var >> (va - 1) & 1), mis = i >= 0 && P.cartes[i].vc == va; button("", x, y, 118, 46, !touchMode && alVar == q, !ok ? HEX(0x8f86a0) : va ? SHADE(D3.cadre[va].c, .3f) : CREAM);
        dTexteFit(ok ? (va ? VARI.v[va - 1].nom : "Normale") : "?", x + 59, y + 21, 16, 106, INK, 1, 0); if (mis) starShape(x + 108, y + 6, 11, HEX(0xffc933)); }
    text(touchMode ? "Touche une variante pour la montrer, ailleurs pour fermer" : n > 1 ? "Gauche / droite : variante   A : la montrer   Y : son cri   B : fermer" : "B : fermer", W / 2, DH - 24, 17, HEX(0xffffff), 1, 1.5f, INK);
}

/* ---------------------------------------------------------------- choisir une carte dans une grille */
static struct { char titre[90]; void (*suite)(int c); int retour, tout, type, page, sel; } DPK;
static void dPickOuvrir(const char *titre, int tout, void (*suite)(int c)) { snprintf(DPK.titre, sizeof DPK.titre, "%s", titre); DPK.suite = suite; DPK.tout = tout; DPK.type = -1; DPK.page = DPK.sel = 0; DPK.retour = DU.mode; DU.mode = DM_CHOISIR; }
static int dPickListe(int *l) { int n = 0; for (int c = 0; c < ncd; c++) if ((DPK.tout ? !CD[c].vis && dExtActive(CD[c].ext) : cdPossede(CD[c].id) > 0 && strncmp(CD[c].id, "perso-", 6)) && (DPK.type < 0 || CD[c].type == DPK.type)) l[n++] = c; return n; }
static void dPickRect(int k, float *x, float *y) { *x = W / 2.f - 590 + (k % 10) * 119.f; *y = 100 + (k / 10) * 168.f; }
static int dPickUpdate(void) {
    static int l[MAXCD]; int n = dPickListe(l), pages = (n + 29) / 30, pick = -1; if (pages < 1) pages = 1;
    int g = DIN.lb ? -1 : DIN.rb ? 1 : 0; if (tapIn(W / 2.f - 250, DH - 86, 90, 62)) g = -1; if (tapIn(W / 2.f + 160, DH - 86, 90, 62)) g = 1;
    if (g) { DPK.page = (DPK.page + pages + g) % pages; DPK.sel = 0; sfx_move(); return 0; }
    int m = n - DPK.page * 30; if (m > 30) m = 30;
    if (m > 0) { if (DIN.left && DPK.sel > 0) { DPK.sel--; sfx_move(); } if (DIN.right && DPK.sel < m - 1) { DPK.sel++; sfx_move(); } if (DIN.up && DPK.sel >= 10) { DPK.sel -= 10; sfx_move(); } if (DIN.down && DPK.sel + 10 < m) { DPK.sel += 10; sfx_move(); }
        if (DIN.ok) pick = DPK.sel; for (int k = 0; k < m; k++) { float x, y; dPickRect(k, &x, &y); if (tapIn(x, y, 108, 136)) pick = k; } }
    if (DIN.menu || DIN.y || tapIn(W - 280, DH - 86, 240, 62)) { DPK.type = DPK.type + 1 >= NTYPES ? -1 : DPK.type + 1; DPK.page = DPK.sel = 0; sfx_move(); return 0; }
    if (pick >= 0) { sfx_ok(); DU.mode = DPK.retour; DPK.suite(l[DPK.page * 30 + pick]); return 0; }
    if (DIN.back || tapIn(40, DH - 86, 200, 62)) { DU.mode = DPK.retour; sfx_back(); }
    return 0;
}
static void dPickDraw(void) {
    static int l[MAXCD]; int n = dPickListe(l), pages = (n + 29) / 30; char b[80]; if (pages < 1) pages = 1; dFond(); enTete(DPK.titre, 40);
    for (int k = 0; k < 30 && DPK.page * 30 + k < n; k++) { float x, y; dPickRect(k, &x, &y); int c = l[DPK.page * 30 + k]; if (!touchMode && k == DPK.sel) fillRRect(x - 7, y - 7, 122, 150, 14, WITHA(FOCUS, .7f));
        if (DPK.tout) dessinCarte(c, x, y, 108, 135, NULL, 0, 1); else dessinCarteMoi(c, x, y, 108, 135, NULL, 1); int a = cdPossede(CD[c].id); if (a) { snprintf(b, sizeof b, "x%d", a); text(b, x + 54, y + 147, 14, HEX(0xffffff), 1, 1.3f, INK); } }
    if (!n) text("Aucune carte ici.", W / 2, 320, 24, HEX(0xffffff), 1, 1.5f, INK);
    button("Retour", 40, DH - 86, 200, 62, 0, GRIS); if (pages > 1) { button("<", W / 2.f - 250, DH - 86, 90, 62, 0, GRIS); button(">", W / 2.f + 160, DH - 86, 90, 62, 0, GRIS); } snprintf(b, sizeof b, "Page %d / %d", DPK.page + 1, pages); text(b, W / 2, DH - 55, 19, HEX(0xffffff), 1, 1.5f, INK);
    snprintf(b, sizeof b, "Type : %s", DPK.type < 0 ? "tous" : TYPES[DPK.type].nom); button(padLab(ACT_MENU, b), W - 280, DH - 86, 240, 62, 0, DPK.type < 0 ? HEX(0xd6ecff) : SHADE(typeCol(DPK.type), .35f));
}
