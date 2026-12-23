/* duel_club.h — jouer aux cartes avec les autres (idées 11 à 13 choisies par steve, 2026-12-23), inclus après duel_plus.h.
   Réglages : contenu/duel3d.json (« classe », « coupe », « club », « bourse »). Côté NAS : classe/… et bourse/… de serveur3d.py (CARTES_NAS).
   - le duel classé et la coupe du week-end (DM_CLASSE) : le NAS cherche un joueur en direct ; personne : le deck d'un autre joueur, ou un
     adversaire du club, mené par l'ordinateur. Le résultat est envoyé une fois (« ticket ») ; sans réponse du NAS, il repart plus tard ;
   - le Club des Cartes : le bâtiment ajouté à la ville (clubCarte, appelé par carteCharger), ses membres, son champion de la semaine ;
   - la bourse d'échange (DM_BOURSE) : poser une carte et dire laquelle on veut ; l'autre carte arrive par courrier (« cartesPlus »). */
#pragma once

/* ---------------------------------------------------------------- le duel classé et la coupe du week-end */
typedef struct { char nom[24], rang[28]; Col c; int points, n, moi; } LigneCl;
static struct {
    int coupe, ok, points, v, d, niveau, manque, jours, place, reste, sel; char rang[28], suivant[28], saison[16]; Col c;
    int cActif, cOuverte, cDans, cReste, cDuels, cVict, cDef, cPoints, nlot; char cNom[44]; struct { int place, pieces, boosters; } lot[5];
    LigneCl l[10], cl[10]; int nl, ncl;
    int cherche; float t, poll; char ticket[24];      /* je cherche un adversaire */
    int attG; char attT[24];                          /* un résultat pas encore reçu par le NAS (attG : 1 gagné, 0 perdu, -1 rien) */
    int monte;
} CL = {.attG = -1};
static cJSON *clAppel(const char *quoi, const char *suite, int t) {
    size_t n = strlen(suite) + 200; char *b = (char *)malloc(n), c[64]; if (!b) return NULL;
    snprintf(b, n, "{\"jeton\":\"%s\"%s}", EL.jeton, suite); snprintf(c, sizeof c, "%s", quoi); cJSON *r = netCall(c, b, t); free(b); return r;
}
static void clEnvoyerResultat(void) {
    if (CL.attG < 0 || !enLigneNAS()) return;
    char b[80]; snprintf(b, sizeof b, ",\"ticket\":\"%s\",\"gagne\":%d", CL.attT, CL.attG); cJSON *r = clAppel("classe/resultat", b, 5); if (!r) return;
    CL.attG = -1; CL.monte = (int)jnum(r, "monte", 0); int g = (int)jnum(r, "gagne", 0), px = (int)jnum(r, "pieces", 0); char *o = DU.gainTxt; size_t on = sizeof DU.gainTxt;
    if ((int)jnum(r, "deja", 0)) snprintf(o, on, "Résultat déjà compté.");
    else if ((int)jnum(r, "finie", 0)) snprintf(o, on, "La coupe est finie : ce duel ne compte plus.");
    else if ((int)jnum(r, "coupe", 0)) snprintf(o, on, "+%d point%s de coupe : %d en tout, place %d", (int)jnum(r, "delta", 0), jnum(r, "delta", 0) > 1 ? "s" : "", (int)jnum(r, "points", 0), (int)jnum(r, "place", 1));
    else { P.argent += px; DU.gainPieces = px; size_t l = (size_t)snprintf(o, on, "%s%d points : %d", jnum(r, "delta", 0) >= 0 ? "+" : "", (int)jnum(r, "delta", 0), (int)jnum(r, "points", 0));
        if (px && l < on) l += (size_t)snprintf(o + l, on - l, ", +%d pièces", px); if (CL.monte && l < on) snprintf(o + l, on - l, ". Nouveau rang : %s !", jstr(r, "rang", "")); if (CL.monte) BRUIT("carte-rang", DSON(SN_DUEL_RARE, sfx_level())); }
    (void)g; cJSON_Delete(r);
}
/* duelTerminer : le duel classé ou de la coupe est fini */
static void classeApres(void) {
    CL.attG = DU.gagnant == 0; snprintf(CL.attT, sizeof CL.attT, "%s", CL.ticket); P.st[MI_JOUER] += DU.gagnant == 0;
    snprintf(DU.gainTxt, sizeof DU.gainTxt, "Le NAS ne répond pas : ton résultat partira à la prochaine visite."); clEnvoyerResultat();
}
static void clLignes(cJSON *a, LigneCl *l, int *n) {
    cJSON *o; *n = 0; cJSON_ArrayForEach(o, a) if (*n < 10) { LigneCl *x = &l[(*n)++]; snprintf(x->nom, sizeof x->nom, "%s", jstr(o, "nom", "?")); snprintf(x->rang, sizeof x->rang, "%s", jstr(o, "rang", ""));
        x->c = dCouleurHex(jstr(o, "couleur", ""), 0); x->points = (int)jnum(o, "points", 0); x->n = (int)jnum(o, "n", 0); x->moi = (int)jnum(o, "moi", 0); }
}
static int classeEtat(void) {
    cJSON *r = clAppel("classe/etat", "", 5); CL.ok = r != NULL; if (!r) return 0;
    CL.points = (int)jnum(r, "points", 0); CL.v = (int)jnum(r, "v", 0); CL.d = (int)jnum(r, "d", 0); CL.niveau = (int)jnum(r, "niveau", 0); CL.manque = (int)jnum(r, "manque", 0); CL.jours = (int)jnum(r, "jours", 0); CL.place = (int)jnum(r, "place", 1);
    snprintf(CL.rang, sizeof CL.rang, "%s", jstr(r, "rang", "")); snprintf(CL.suivant, sizeof CL.suivant, "%s", jstr(r, "suivant", "")); snprintf(CL.saison, sizeof CL.saison, "%s", jstr(r, "saison", "")); CL.c = dCouleurHex(jstr(r, "couleur", ""), 0);
    clLignes(cJSON_GetObjectItem(r, "classement"), CL.l, &CL.nl);
    cJSON *c = cJSON_GetObjectItem(r, "coupe"), *o; CL.cActif = (int)jnum(c, "actif", 0); CL.cOuverte = (int)jnum(c, "ouverte", 0); CL.cDans = (int)jnum(c, "dans", 0); CL.cReste = (int)jnum(c, "reste", 0); CL.cDuels = (int)jnum(c, "duels", 5);
    CL.cVict = (int)jnum(c, "victoire", 3); CL.cDef = (int)jnum(c, "defaite", 1); CL.cPoints = (int)jnum(c, "points", 0); snprintf(CL.cNom, sizeof CL.cNom, "%s", jstr(c, "nom", "La coupe du week-end")); clLignes(cJSON_GetObjectItem(c, "classement"), CL.cl, &CL.ncl);
    CL.nlot = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(c, "lots")) if (CL.nlot < 5) { CL.lot[CL.nlot].place = (int)jnum(o, "place", 1); CL.lot[CL.nlot].pieces = (int)jnum(o, "argent", 0); CL.lot[CL.nlot++].boosters = (int)jnum(o, "boosters", 0); }
    cJSON_Delete(r); return 1;
}
/* sous les boutons du hub ; 0 : fermé (grisé) */
static int classeHub(int coupe, char *b, size_t n) {
    duel3dCharger();
    if (!(coupe ? D3.coupeActif : D3.classeActif)) { snprintf(b, n, "Fermé"); return 0; }
    if (!enLigneNAS()) { snprintf(b, n, "En ligne seulement"); return 0; }
    if (coupe) { if (CL.ok) { if (CL.cOuverte) snprintf(b, n, "Encore %d duel%s", CL.cReste, CL.cReste > 1 ? "s" : ""); else snprintf(b, n, "Dans %d jour%s", CL.cDans, CL.cDans > 1 ? "s" : ""); } else snprintf(b, n, "Des lots pour tous"); }
    else if (CL.ok) snprintf(b, n, "%s, %d points", CL.rang, CL.points); else snprintf(b, n, "Contre les autres joueurs");
    return 1;
}
static void classeOuvrir(int coupe) {
    duel3dCharger(); if (sub != SUB_DUEL) sub = SUB_DUEL; DU.mode = DM_HUB;
    if (!(coupe ? D3.coupeActif : D3.classeActif)) { sfx_back(); toast("C'est fermé pour le moment."); return; }
    if (!enLigneNAS()) { sfx_back(); dlgStart(coupe ? "Coupe du week-end" : "Duel classé", "On y joue avec tous les joueurs : ouvre une partie enregistrée sur le NAS.", NULL); return; }
    clEnvoyerResultat(); if (!classeEtat()) { sfx_back(); char b[160]; snprintf(b, sizeof b, "Le club ne répond pas : %s", netErreur); toast(b); return; }
    CL.coupe = coupe; CL.cherche = 0; CL.sel = 0; DU.mode = DM_CLASSE; sfx_ok();
}
static void classeRatee(void) {           /* le duel en direct n'a pas commencé : rien n'est compté */
    int c = DU.specialVoulu == 3; DU.specialVoulu = 0; cJSON_Delete(clAppel("classe/annuler", "", 4)); classeOuvrir(c);
}
static void clChercher(void) {
    char *q = NULL, *b; const char *deck = duelDeckTexte(); cJSON *s = cJSON_CreateString(deck); q = cJSON_PrintUnformatted(s); cJSON_Delete(s); if (!q) return;
    size_t n = strlen(q) + 80; b = (char *)malloc(n); snprintf(b, n, ",\"coupe\":%d%s,\"deck\":%s", CL.coupe, CL.cherche ? ",\"suite\":1" : "", q); free(q);
    cJSON *r = clAppel("classe/chercher", b, 5); free(b); CL.poll = 0;
    if (!r) { CL.cherche = 0; sfx_back(); toast(netErreur); return; }
    if ((int)jnum(r, "attente", 0)) { if (!CL.cherche) { CL.cherche = 1; CL.t = 0; sfx_ok(); } cJSON_Delete(r); return; }
    char nom[40]; snprintf(nom, sizeof nom, "%s", jstr(r, "nom", "Joueur")); snprintf(CL.ticket, sizeof CL.ticket, "%s", jstr(r, "ticket", "")); CL.cherche = 0; DU.specialVoulu = CL.coupe ? 3 : 2;
    if (jstr(r, "combat", "")[0]) { duelLancerNet(jstr(r, "combat", ""), nom, 0); DU.retour = SUB_NONE; toast("Un joueur en direct ! Bon duel !"); }
    else { char d[1500]; snprintf(d, sizeof d, "%s", jstr(r, "deck", "")); if ((int)jnum(r, "ombre", 0)) { char t[90]; snprintf(t, sizeof t, "Personne en direct : voici le deck de %s, joué par le club.", nom); toast(t); }
        DU.retour = SUB_NONE; duelNouveau(nom, "", (int)jnum(r, "niveau", 3), 0, 0, d, "", 0); }
    cJSON_Delete(r);
}
static int classeUpdate(float dt) {
    if (CL.cherche) { CL.t += dt; CL.poll += dt;
        if (DIN.back || DIN.ok || tapIn(W / 2.f - 150, 470, 300, 66)) { CL.cherche = 0; sfx_back(); cJSON_Delete(clAppel("classe/annuler", "", 4)); return 0; }
        if (CL.poll > 2) clChercher(); return 0; }
    if (DIN.ok || tapIn(W / 2.f - 190, DH - 96, 380, 74)) { if (CL.coupe && !CL.cOuverte) { sfx_back(); toast("La coupe se joue le week-end !"); } else if (CL.coupe && !CL.cReste) { sfx_back(); toast("Tu as joué tous tes duels de la coupe."); } else clChercher(); return 0; }
    if (DIN.menu || DIN.y || DIN.lb || DIN.rb || tapIn(W - 300, DH - 92, 260, 66)) { if (CL.coupe ? D3.classeActif : D3.coupeActif) { CL.coupe = !CL.coupe; sfx_move(); } else sfx_back(); return 0; }
    if (DIN.back || tapIn(40, DH - 92, 220, 66)) { DU.mode = DM_HUB; sfx_back(); }
    return 0;
}
static void classeDraw(void) {
    dFond(); enTete(CL.coupe ? CL.cNom : "Le duel classé", 46); char b[160]; float x = W / 2.f - 580, y = 96;
    panel(x, y, 540, 500, 26);
    if (!CL.coupe) {
        for (int k = 0; k < 8; k++) fillCircle(x + 270 + cosf(k * PI / 4 + gTime * .2f) * 62, y + 106 + sinf(k * PI / 4 + gTime * .2f) * 62, 20, SHADE(CL.c, .35f));      /* une cocarde à la couleur du rang */
        fillCircle(x + 270, y + 106, 62, CL.c); fillCircle(x + 270, y + 106, 50, CREAM); starShape(x + 270, y + 104, 34, CL.c);
        text(CL.rang, x + 270, y + 212, 34, INK, 1, 0, INK); snprintf(b, sizeof b, "%d points", CL.points); text(b, x + 270, y + 252, 26, DOUX2, 1, 0, INK);
        if (CL.suivant[0]) { snprintf(b, sizeof b, "Encore %d points pour %s", CL.manque, CL.suivant); text(b, x + 270, y + 288, 19, INK, 1, 0, INK); }
        snprintf(b, sizeof b, "%d", CL.v); pastille(b, x + 150, y + 340, 26, MINT); text("gagnés", x + 150, y + 378, 17, DOUX2, 1, 0, INK); snprintf(b, sizeof b, "%d", CL.d); pastille(b, x + 270, y + 340, 26, HEX(0xffc8d8)); text("perdus", x + 270, y + 378, 17, DOUX2, 1, 0, INK);
        snprintf(b, sizeof b, "%d%s", CL.place, CL.place == 1 ? "er" : "e"); pastille(b, x + 390, y + 340, 26, SUN); text("ma place", x + 390, y + 378, 17, DOUX2, 1, 0, INK);
        if (CL.jours) snprintf(b, sizeof b, "Saison de %s : encore %d jour%s. À la fin, ton meilleur rang te vaut des pièces et des boosters, par courrier.", CL.saison, CL.jours, CL.jours > 1 ? "s" : ""); else snprintf(b, sizeof b, "Gagne des duels pour monter de rang.");
        wrapText(b, x + 40, y + 422, 460, 18, DOUX2, 24, -1, 1);
    } else {
        if (CL.cOuverte) snprintf(b, sizeof b, "Encore %d duel%s sur %d", CL.cReste, CL.cReste > 1 ? "s" : "", CL.cDuels); else snprintf(b, sizeof b, "Elle ouvre dans %d jour%s", CL.cDans, CL.cDans > 1 ? "s" : "");
        text(b, x + 270, y + 48, 28, INK, 1, 0, INK); for (int k = 0; k < CL.cDuels && k < 12; k++) starShape(x + 270 + (k - (CL.cDuels - 1) / 2.f) * 42, y + 96, 17, CL.cOuverte && k < CL.cDuels - CL.cReste ? HEX(0xffc933) : HEX(0xe4d8e8));
        snprintf(b, sizeof b, "%d point%s", CL.cPoints, CL.cPoints > 1 ? "s" : ""); text(b, x + 270, y + 142, 26, DOUX2, 1, 0, INK);
        snprintf(b, sizeof b, "Une victoire : %d points. Une défaite : %d.", CL.cVict, CL.cDef); text(b, x + 270, y + 178, 18, DOUX2, 1, 0, INK); text("Les lots", x + 270, y + 226, 24, INK, 1, 0, INK);
        for (int k = 0; k < CL.nlot; k++) { float yy = y + 262 + k * 44; if (CL.lot[k].place >= 99) snprintf(b, sizeof b, "Tous les autres"); else snprintf(b, sizeof b, k && CL.lot[k].place > CL.lot[k - 1].place + 1 ? "Jusqu'à la %de place" : CL.lot[k].place == 1 ? "%dre place" : "%de place", CL.lot[k].place);
            fillRRect(x + 40, yy - 18, 460, 38, 14, k == 0 ? HEX(0xfff0c0) : HEX(0xf3ebf6)); text(b, x + 58, yy, 19, INK, 0, 0, INK); snprintf(b, sizeof b, "%d pièces, %d booster%s", CL.lot[k].pieces, CL.lot[k].boosters, CL.lot[k].boosters > 1 ? "s" : ""); text(b, x + 482, yy, 18, DOUX2, 2, 0, INK); }
    }
    x = W / 2.f - 20; panel(x, y, 600, 500, 26); text(CL.coupe ? (CL.cOuverte ? "Le classement" : "La dernière coupe") : "Les meilleurs de la saison", x + 300, y + 34, 24, INK, 1, 0, INK); LigneCl *l = CL.coupe ? CL.cl : CL.l; int n = CL.coupe ? CL.ncl : CL.nl;
    for (int k = 0; k < n; k++) { float yy = y + 78 + k * 42; if (l[k].moi) fillRRect(x + 20, yy - 19, 560, 38, 12, SHADE(SUN, .5f)); snprintf(b, sizeof b, "%d", k + 1); if (k < 3) { starShape(x + 48, yy, 17, k == 0 ? HEX(0xffc933) : k == 1 ? HEX(0xc8d0dc) : HEX(0xe0a070)); } text(b, x + 48, yy, 17, INK, 1, 0, INK);
        dTexteFit(l[k].nom, x + 84, yy, 21, 210, INK, 0, 0); if (l[k].rang[0]) dTexteFit(l[k].rang, x + 300, yy, 16, 150, DOUX2, 0, 0); else { snprintf(b, sizeof b, "%d duel%s", l[k].n, l[k].n > 1 ? "s" : ""); text(b, x + 300, yy, 16, DOUX2, 0, 0, INK); }
        snprintf(b, sizeof b, "%d", l[k].points); text(b, x + 560, yy, 21, INK, 2, 0, INK); }
    if (!n) text("Personne encore : à toi de commencer !", x + 300, y + 240, 21, DOUX2, 1, 0, INK);
    int peut = !CL.coupe || (CL.cOuverte && CL.cReste); button("Retour", 40, DH - 92, 220, 66, 0, GRIS); button("Chercher un duel", W / 2.f - 190, DH - 96, 380, 74, !touchMode, peut ? MINT : HEX(0xd8d0dc)); button(padLab(ACT_MENU, CL.coupe ? "Duel classé" : "La coupe"), W - 300, DH - 92, 260, 66, 0, HEX(0xd6ecff));
    if (CL.cherche) { fillRect(0, 0, W, DH, RGBA(30, 20, 50, .72f)); panel(W / 2.f - 320, 210, 640, 350, 28); text("On cherche un joueur...", W / 2, 262, 30, INK, 1, 0, INK);
        for (int i = 0; i < 3; i++) dessinCarte(-1, W / 2.f - 122 + i * 84, 306 + 10 * sinf(gTime * 4 - i), 76, 95, NULL, 1, 1); text("Sinon, un adversaire du club prendra sa place.", W / 2, 438, 18, DOUX2, 1, 0, INK); button("Annuler", W / 2.f - 150, 470, 300, 66, !touchMode, GRIS); }
}

/* ---------------------------------------------------------------- la bourse d'échange */
typedef struct { char id[16], nom[24], v[130]; int donne, b, veut, mien; } AnnonceB;
static struct { AnnonceB a[120]; int n, max, page, sel, onglet, pris; int l[120], nl; } BO;
static int boPrete(const AnnonceB *a) { return !a->mien && cdPossede(CD[a->veut].id) > 0; }
static void bourseFiltrer(void) {         /* onglets : toutes, celles que je peux faire, les miennes */
    BO.nl = 0; for (int i = 0; i < BO.n; i++) if (BO.onglet == 0 || (BO.onglet == 1 ? boPrete(&BO.a[i]) : BO.a[i].mien)) BO.l[BO.nl++] = i;
    if (BO.page * 8 >= BO.nl) BO.page = 0; if (BO.sel >= 8) BO.sel = 0;
}
static int bourseLire(void) {
    cJSON *r = clAppel("bourse/liste", "", 5), *o; if (!r) return 0; BO.n = 0; BO.max = (int)jnum(r, "max", 3);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "annonces")) if (BO.n < 120) { AnnonceB *a = &BO.a[BO.n]; cJSON *d = cJSON_GetObjectItem(o, "donne"); a->donne = cdIdx(jstr(d, "id", "")); a->veut = cdIdx(jstr(o, "veut", "")); if (a->donne < 0 || a->veut < 0) continue;
        snprintf(a->id, sizeof a->id, "%s", jstr(o, "id", "")); snprintf(a->nom, sizeof a->nom, "%s", jstr(o, "nom", "?")); snprintf(a->v, sizeof a->v, "%s", jstr(d, "v", "")); a->b = (int)jnum(d, "b", 0); a->mien = (int)jnum(o, "mien", 0); BO.n++; }
    cJSON_Delete(r); bourseFiltrer(); return 1;
}
static void bourseOuvrir(void) {
    duel3dCharger(); duelCharger(); if (!D3.bourseActif) { sfx_back(); toast("La bourse est fermée pour le moment."); return; }
    if (!enLigneNAS()) { sfx_back(); dlgStart("Bourse d'échange", "On y échange des cartes avec tous les joueurs : ouvre une partie enregistrée sur le NAS.", NULL); return; }
    if (!bourseLire()) { sfx_back(); toast(netErreur); return; }
    sub = SUB_DUEL; DU.mode = DM_BOURSE; sfx_ok();
}
/* une carte quitte ma collection : le JSON {id, b, v} ; le dernier exemplaire part avec sa brillance et ses variantes */
static void boDonner(int c, char *o, size_t n) { const char *id = CD[c].id; char v[260] = ""; int der = cdPossede(id) == 1, b = der && cdBrillantes(id) > 0; if (der) cdVariantesTexte(id, v, sizeof v); snprintf(o, n, ",\"donne\":{\"id\":\"%s\",\"b\":%d,\"v\":\"%.119s\"}", id, b, v); }
static void boOter(int c) { const char *id = CD[c].id; cdEnlever(id, cdPossede(id) == 1 && cdBrillantes(id) > 0); deckNettoyer(); }
static void boVeut(int c) {
    if (c == BO.pris) { toast("Choisis une autre carte que celle que tu donnes."); sfx_back(); return; }
    char d[460], b[560]; boDonner(BO.pris, d, sizeof d); snprintf(b, sizeof b, "%s,\"veut\":\"%s\"", d, CD[c].id); cJSON *r = clAppel("bourse/poser", b, 6);
    if (!r) { sfx_back(); toast(netErreur); return; } cJSON_Delete(r); boOter(BO.pris); sauverTout(); sfx_item(); toast("Ta carte est à la bourse. L'autre arrivera par courrier !"); bourseLire();
}
static void boDonne(int c) { BO.pris = c; dPickOuvrir("Contre quelle carte ?", 1, boVeut); }
static int boChoisi = -1;
static void boEchanger(int r) {
    if (r != 0 || boChoisi < 0 || boChoisi >= BO.n) return; AnnonceB *a = &BO.a[boChoisi]; char d[460] = "", b[520]; if (!a->mien) { if (!cdPossede(CD[a->veut].id)) return; boDonner(a->veut, d, sizeof d); }
    snprintf(b, sizeof b, ",\"annonce\":\"%s\"%s", a->id, d); cJSON *j = clAppel("bourse/prendre", b, 6); if (!j) { sfx_back(); toast(netErreur); bourseLire(); return; }
    if (!a->mien) boOter(a->veut); cJSON *k = cJSON_GetObjectItem(j, "carte"); int c = cdIdx(jstr(k, "id", "")); if (c >= 0) { cdAjouterB(CD[c].id, 1, (int)jnum(k, "b", 0)); cdVariantesRecevoir(CD[c].id, jstr(k, "v", "")); }
    char t[120]; snprintf(t, sizeof t, a->mien ? "Tu reprends %s." : "Échange fait : %s est à toi !", CD[a->donne].nom); cJSON_Delete(j); toast(t); BRUIT("carte-echange", DSON(SN_DUEL_RARE, sfx_item())); duelClasseurVerif(); sauverTout(); bourseLire();
}
static void boRect(int k, float *x, float *y) { *x = W / 2.f - 600 + (k % 4) * 302.f; *y = 142 + (k / 4) * 232.f; }
static void boOnglet(int k) { BO.onglet = (k + 3) % 3; BO.page = BO.sel = 0; bourseFiltrer(); sfx_move(); }
static int bourseUpdate(void) {
    int n = BO.nl - BO.page * 8, pick = -1, pages = (BO.nl + 7) / 8; if (n > 8) n = 8;
    for (int k = 0; k < 3; k++) if (tapIn(W / 2.f - 390 + k * 262, 78, 254, 48)) { boOnglet(k); return 0; }
    if (DIN.lb) boOnglet(BO.onglet - 1); if (DIN.rb) boOnglet(BO.onglet + 1);
    if (n > 0) { if (DIN.left) { if (BO.sel > 0) BO.sel--; else if (BO.page > 0) { BO.page--; BO.sel = 7; } sfx_move(); } if (DIN.right) { if (BO.sel < n - 1) BO.sel++; else if (BO.page < pages - 1) { BO.page++; BO.sel = 0; } sfx_move(); }
        if (DIN.up && BO.sel >= 4) { BO.sel -= 4; sfx_move(); } if (DIN.down && BO.sel + 4 < n) { BO.sel += 4; sfx_move(); }
        if (DIN.ok) pick = BO.sel; for (int k = 0; k < n; k++) { float x, y; boRect(k, &x, &y); if (tapIn(x, y, 292, 222)) pick = k; } }
    if (pages > 1) { if (tapIn(280, DH - 86, 80, 62) && BO.page > 0) { BO.page--; sfx_move(); return 0; } if (tapIn(370, DH - 86, 80, 62) && BO.page < pages - 1) { BO.page++; sfx_move(); return 0; } }
    if (pick >= 0 && BO.page * 8 + pick < BO.nl) { BO.sel = pick; boChoisi = BO.l[BO.page * 8 + pick]; AnnonceB *a = &BO.a[boChoisi]; char b[260]; static const char *ch[2]; ch[1] = "Pas maintenant";
        if (a->mien) { ch[0] = "La reprendre"; snprintf(b, sizeof b, "Retirer ton annonce et reprendre %s ?", CD[a->donne].nom); }
        else if (!boPrete(a)) { sfx_back(); snprintf(b, sizeof b, "Il faut avoir la carte %s.", CD[a->veut].nom); toast(b); return 0; }
        else { int q = cdPossede(CD[a->veut].id); ch[0] = "Échanger"; snprintf(b, sizeof b, "Donner %s (tu en as %d) et recevoir %s ?%s", CD[a->veut].nom, q, CD[a->donne].nom, q == 1 ? "|Attention : c'est ta seule !" : ""); }
        sfx_ok(); dlgChoix("Bourse d'échange", b, ch, 2, boEchanger); return 0; }
    if (DIN.menu || DIN.y || tapIn(W / 2.f - 160, DH - 90, 340, 70)) { int m = 0; for (int i = 0; i < BO.n; i++) m += BO.a[i].mien; if (m >= BO.max) { sfx_back(); char b[80]; snprintf(b, sizeof b, "Tu as déjà %d annonces : c'est le maximum.", m); toast(b); } else { sfx_ok(); dPickOuvrir("Quelle carte donnes-tu ?", 0, boDonne); } return 0; }
    if (DIN.back || tapIn(40, DH - 86, 220, 62)) { DU.mode = DM_HUB; sfx_back(); }
    return 0;
}
static void bourseDraw(void) {
    dFond(); enTete("La bourse d'échange", 40); static const char *ON[3] = {"Toutes", "Je peux les faire", "Mes annonces"}; char b[90]; int pages = (BO.nl + 7) / 8;
    for (int k = 0; k < 3; k++) button(ON[k], W / 2.f - 390 + k * 262, 78, 254, 48, 0, k == BO.onglet ? SUN : GRIS);
    for (int k = 0; k < 8 && BO.page * 8 + k < BO.nl; k++) { float x, y; boRect(k, &x, &y); const AnnonceB *a = &BO.a[BO.l[BO.page * 8 + k]]; int f = !touchMode && k == BO.sel, pr = boPrete(a);
        panelCol(x, y, 292, 222, 20, f ? SHADE(FOCUS, .55f) : a->mien ? HEX(0xfff0c0) : pr ? HEX(0xdff2dc) : HEX(0xf3ebf6)); dTexteFit(a->mien ? "Mon annonce" : a->nom, x + 146, y + 22, 18, 260, INK, 1, 0);
        char v[130]; snprintf(v, sizeof v, "%s", a->v); char *vg = strchr(v, ','); if (vg) *vg = 0; dVarCarte = varianteIdx(v); dessinCarteEx(a->donne, x + 14, y + 40, 116, 145, NULL, 0, 1, a->b); dVarCarte = 0;
        dessinCarte(a->veut, x + 162, y + 40, 116, 145, NULL, 0, a->mien || pr ? 1 : .55f); text(">", x + 146, y + 112, 26, INK, 1, 0, INK); text(a->mien ? "je donne" : "à prendre", x + 72, y + 202, 15, DOUX2, 1, 0, INK); int q = cdPossede(CD[a->veut].id); if (a->mien) snprintf(b, sizeof b, "je veux"); else if (q) snprintf(b, sizeof b, "tu en as %d", q); else snprintf(b, sizeof b, "tu ne l'as pas"); text(b, x + 220, y + 202, 15, DOUX2, 1, 0, INK); }
    if (!BO.nl) text(BO.onglet == 1 ? "Rien à échanger avec tes cartes pour l'instant." : BO.onglet == 2 ? "Tu n'as rien posé à la bourse." : "La bourse est vide : pose la première annonce !", W / 2, 330, 24, HEX(0xffffff), 1, 1.5f, INK);
    button("Retour", 40, DH - 86, 220, 62, 0, GRIS); if (pages > 1) { button("<", 280, DH - 86, 80, 62, 0, GRIS); button(">", 370, DH - 86, 80, 62, 0, GRIS); } button(padLab(ACT_MENU, "Poser une annonce"), W / 2.f - 160, DH - 90, 340, 70, 0, SUN);
    if (!touchMode) text("LB / RB : onglet   A : échanger", W - 40, DH - 54, 17, HEX(0xffffff), 2, 1.5f, INK);
}

/* ---------------------------------------------------------------- le Club des Cartes */
#define CLUB_ID 92000
#define CLUB_HOTE 92090
static Habitant *duelPnj = NULL;          /* le joueur de cartes à qui je parle (aussi cartes.h) */
static int clubNeuf = 0;
static int clubMembre(const Habitant *o) { return o->id >= CLUB_ID && o->id < CLUB_ID + D3.nclub && !strcmp(o->role, "cartes-club") ? o->id - CLUB_ID : -1; }
static void clubCle(int k, char *b, size_t n) { snprintf(b, n, "club:%d:%s", semaineNo(), D3.club[k].id); }
static int clubBattu(int k) { char c[64]; clubCle(k, c, sizeof c); return hasDrap(c); }
static int clubVictoires(void) { int n = 0; for (int k = 0; k < D3.nclub; k++) if (!D3.club[k].champion && clubBattu(k)) n++; return n; }
static int clubBut(void) { int n = 0; for (int k = 0; k < D3.nclub; k++) n += !D3.club[k].champion; return D3.clubBattre < n ? D3.clubBattre : n; }
static int clubChampion(void) {           /* celui de la semaine : chacun son tour */
    int l[D3_CLUB], n = 0; for (int k = 0; k < D3.nclub; k++) if (D3.club[k].champion) l[n++] = k; return n ? l[semaineNo() % n] : -1;
}
/* la place du club dans sa ville : celle demandée, sinon la plus proche où un bâtiment et sa porte tiennent (3 x 4 cases) */
static int clubPlace(cJSON *j, int vx, int vy, int *ox, int *oy) {      /* aussi pour le musée (musee.h) */
    int L = (int)jnum(j, "largeur", 0), H = (int)jnum(j, "hauteur", 0), best = 1 << 30; cJSON *o, *sol = cJSON_GetObjectItem(j, "sol"), *niv = cJSON_GetObjectItem(j, "hauteurs"); static const char *LISTES[] = {"passages", "habitants", "entrees", "depart"};
    for (int y = 2; y < H - 4; y++) for (int x = 2; x < L - 2; x++) {
        int d = (x - vx) * (x - vx) + (y - vy) * (y - vy), ok = 1; if (d >= best) continue;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "maisons")) if (abs((int)jnum(o, "x", 0) - x) < 3 && abs((int)jnum(o, "y", 0) - y) < 4) ok = 0;
        for (int q = 0; q < 4 && ok; q++) { cJSON *l = cJSON_GetObjectItem(j, LISTES[q]); if (cJSON_IsArray(l) && !cJSON_IsNumber(l->child)) cJSON_ArrayForEach(o, l) { int dx = abs((int)jnum(o, "x", -9) - x), dy = (int)jnum(o, "y", -9) - y; if (dx < 2 && dy > -2 && dy < 4) ok = 0; } }
        char n0 = 0; for (int b = y - 1; b <= y + 3 && ok; b++) { const char *s = cJSON_GetStringValue(cJSON_GetArrayItem(sol, b)), *h = cJSON_GetStringValue(cJSON_GetArrayItem(niv, b));
            for (int a = x - 1; a <= x + 1 && ok; a++) { if (!s || (int)strlen(s) <= a || solEau(s[a])) { ok = 0; break; } char hh = h && (int)strlen(h) > a ? h[a] : '1'; if (!n0) n0 = hh; if (hh != n0) ok = 0; } }
        if (ok) cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "decor")) { int dx = (int)jnum(o, "x", -9) - x, dy = (int)jnum(o, "y", -9) - y; const char *t = jstr(o, "type", ""); if (abs(dx) < 2 && dy > -2 && dy < 4 && (!strncmp(t, "arbre", 5) || !strncmp(t, "barriere", 8) || !strncmp(t, "sapin", 5))) ok = 0; }      /* les buissons et les fleurs s'effacent, pas les arbres */
        if (ok) { best = d; *ox = x; *oy = y; } }
    return best < 1 << 30;
}
static cJSON *clListe(cJSON *j, const char *n) { cJSON *l = cJSON_GetObjectItem(j, n); if (!l) { l = cJSON_CreateArray(); cJSON_AddItemToObject(j, n, l); } return l; }
static void clubCarte(const char *id, cJSON *j) {
    duel3dCharger(); if (!D3.clubActif) return; int x, y;
    if (!strcmp(id, "club-cartes")) {     /* l'intérieur : la porte ramène là où est le bâtiment */
        char nom[96]; snprintf(nom, sizeof nom, "cartes/%s.json", D3.clubCarte); cJSON *v = lireJSON(nom), *p; if (!v) return;
        if (clubPlace(v, D3.clubX, D3.clubY, &x, &y)) cJSON_ArrayForEach(p, cJSON_GetObjectItem(j, "passages")) { cJSON_ReplaceItemInObject(p, "carte", cJSON_CreateString(D3.clubCarte)); cJSON_ReplaceItemInObject(p, "vx", cJSON_CreateNumber(x)); cJSON_ReplaceItemInObject(p, "vy", cJSON_CreateNumber(y + 3)); }
        cJSON_Delete(v); if (D3.clubNom[0]) cJSON_ReplaceItemInObject(j, "nom", cJSON_CreateString(D3.clubNom)); return; }
    if (strcmp(id, D3.clubCarte)) return;
    cJSON *p; cJSON_ArrayForEach(p, cJSON_GetObjectItem(j, "passages")) if (!strcmp(jstr(p, "carte", ""), "club-cartes")) return;       /* déjà posé dans l'atelier */
    if (!clubPlace(j, D3.clubX, D3.clubY, &x, &y)) return;
    cJSON *dec = clListe(j, "decor"); for (int k = cJSON_GetArraySize(dec) - 1; k >= 0; k--) { cJSON *o = cJSON_GetArrayItem(dec, k); int dx = (int)jnum(o, "x", -9) - x, dy = (int)jnum(o, "y", -9) - y; if ((abs(dx) < 2 && abs(dy) < 2) || (!dx && dy >= 2 && dy <= 3)) cJSON_DeleteItemFromArray(dec, k); }
    cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y + 2); if (cJSON_IsString(l) && (int)strlen(l->valuestring) > x) l->valuestring[x] = '=';
    cJSON *m = cJSON_CreateObject(); cJSON_AddStringToObject(m, "type", decorJSON(D3.clubBat) ? D3.clubBat : "boutique"); cJSON_AddNumberToObject(m, "x", x); cJSON_AddNumberToObject(m, "y", y); cJSON_AddItemToArray(clListe(j, "maisons"), m);
    p = cJSON_CreateObject(); cJSON_AddNumberToObject(p, "x", x); cJSON_AddNumberToObject(p, "y", y + 2); cJSON_AddStringToObject(p, "carte", "club-cartes"); cJSON_AddNumberToObject(p, "vx", 5); cJSON_AddNumberToObject(p, "vy", 7); cJSON_AddItemToArray(clListe(j, "passages"), p);
}
/* duelPnjAjouter : les membres du club, dans leur salle */
static void clubHabitants(void) {
    duel3dCharger(); if (strcmp(C.id, "club-cartes")) return;
    static const int PL[8][2] = {{2, 3}, {8, 3}, {2, 6}, {8, 6}, {4, 5}, {6, 5}, {1, 5}, {9, 5}}; int n = 0, ch = clubChampion();
    for (int k = 0; k < D3.nclub; k++) { MembreC *m = &D3.club[k]; if (m->champion && k != ch) continue; int x = 5, y = 2; if (!m->champion) { if (n >= 8) continue; x = PL[n][0]; y = PL[n++][1]; }
        if ((x >= C.L || y >= C.H || C.bloque[y][x]) && !duelCaseLibre(C.L / 2, C.H / 2, &x, &y)) continue;
        Habitant *h = cartesHabitant(CLUB_ID + k, x, y, m->nom, "cartes-club", m->texte, m->niveau, m->pieces, m->champion); if (h && m->tenue[0]) pnjSiNomme(h, m->tenue); }
    int x = 3, y = 1; if (C.bloque[y][x]) duelCaseLibre(3, 2, &x, &y);
    Habitant *h = cartesHabitant(CLUB_HOTE, x, y, D3.hote, "cartes-hote", D3.hoteTexte, 1, 0, 0); if (h && D3.hoteTenue[0]) pnjSiNomme(h, D3.hoteTenue);
}
static void clubDuel(int r) {
    Habitant *o = duelPnj; duelPnj = NULL; int k = o ? clubMembre(o) : -1; if (k < 0) return; MembreC *m = &D3.club[k];
    if (r != 0) { dlgStart(m->nom, "Quand tu veux ! La table est toujours prête.", NULL); return; }
    char cle[64]; clubCle(k, cle, sizeof cle); clubNeuf = !hasDrap(cle); DU.retour = SUB_NONE; DU.specialVoulu = 1; dIAType = m->type; duelNouveau(m->nom, "", m->niveau, m->champion, m->pieces, m->deck, cle, 0); dIAType = -1;
}
static void clubHote(int r) {
    if (r == 0) { duelOuvrir(SUB_NONE); }
    else if (r == 1) bourseOuvrir();
    else if (r == 2) { int c = clubChampion(), v = clubVictoires(), n = clubBut(); char b[420]; if (c < 0) snprintf(b, sizeof b, "Pas de champion cette semaine : joue avec les membres !");
        else if (clubBattu(c)) snprintf(b, sizeof b, "Tu as battu %s cette semaine. Bravo ! Lundi, un autre champion prendra sa place.", D3.club[c].nom);
        else snprintf(b, sizeof b, "Cette semaine, c'est %s%s%s.|Bats %d membres du club pour pouvoir jouer contre un champion. Tu en es à %d.|À gagner : une carte légendaire et %d boosters !", D3.club[c].nom, D3.club[c].titre[0] ? ", " : "", D3.club[c].titre, n, v, D3.clubBoosters);
        dlgStart(D3.hote, b, NULL); }
}
/* A devant quelqu'un du club ; 0 : ce n'est pas du club */
static int clubParler(Habitant *o) {
    duel3dCharger(); static char t[640]; int neuf;
    if (!strcmp(o->role, "cartes-hote")) { neuf = duelDeckDepart(); if (neuf) { sfx_item(); sauverTout(); } static const char *ch[4] = {"Mes cartes", "La bourse d'échange", "Le champion", "Au revoir"};
        snprintf(t, sizeof t, "%s%s", neuf ? "Tu n'as pas encore de cartes ? Tiens, voici ton premier deck de 20 cartes !|" : "", o->ntexte ? o->texte[0] : "Bienvenue au club !"); dlgChoix(o->nom, t, ch, 4, clubHote); return 1; }
    int k = clubMembre(o); if (k < 0) return 0; MembreC *m = &D3.club[k]; neuf = duelDeckDepart(); if (neuf) { sfx_item(); sauverTout(); } int battu = clubBattu(k), v = clubVictoires(), but = clubBut();
    if (m->champion && v < but && !battu) { snprintf(t, sizeof t, "%s|Bats d'abord %d membres du club cette semaine : tu en es à %d.", m->texte, but, v); dlgStart(m->nom, t, NULL); return 1; }
    static const char *ch[2] = {"Un duel !", "Pas maintenant"}; duelPnj = o;
    snprintf(t, sizeof t, "%s%s|%s", neuf ? "Tiens, voici un premier deck de 20 cartes pour jouer !|" : "", battu ? "Te revoilà !" : m->texte, battu ? "Une revanche, pour le plaisir ?" : m->champion ? "Si tu gagnes : une carte légendaire et des boosters. Prêt ?" : "On joue ? Une carte rare est à gagner, une fois par semaine.");
    dlgChoix(m->nom, t, ch, 2, clubDuel); return 1;
}
/* duelTerminer : gagné contre un membre du club */
static void clubApres(void) {
    if (!clubNeuf) return; clubNeuf = 0; size_t l = strlen(DU.gainTxt); int n = DU.champion ? D3.clubBoosters : 0, v = clubVictoires(), but = clubBut();
    if (n) { boostersGagner(n); snprintf(DU.gainTxt + l, sizeof DU.gainTxt - l, ", +%d booster%s", n, n > 1 ? "s" : ""); setDrap("club-champion"); compter("club-champion", 1); }
    else if (v == but) snprintf(DU.gainTxt + l, sizeof DU.gainTxt - l, "  -  le champion t'attend !"); else if (v < but) snprintf(DU.gainTxt + l, sizeof DU.gainTxt - l, "  -  %d membre%s sur %d battu%s", v, v > 1 ? "s" : "", but, v > 1 ? "s" : "");
}
