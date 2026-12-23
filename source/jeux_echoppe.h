/* jeux_echoppe.h — l'échoppe aux tickets (jeux3d.h) : les lots de jeux3d.json → echoppe → lots, à gauche ; à droite, le lot choisi en 3D (un meuble qui
   tourne, le héros qui essaie la tenue) et l'échange. Un lot : « objet » (et « nombre ») ou « tenue » (une pièce de apparence3d.json), « prix » en
   tickets, « si » (un drapeau, ex. jeux:tout-or : l'or à tous les jeux). */
#pragma once
static struct { PersoM pm; int essai; float t, merci; } EF = {.essai = -1};
static cJSON *efLots(void) { return cJSON_GetObjectItem(cJSON_GetObjectItem(jxJ(), "echoppe"), "lots"); }
static int efTenue(cJSON *l) { return apTenueTrouver(jstr(l, "tenue", "")); }
/* les lots qui existent vraiment (un objet ou une tenue retirés de l'atelier ne se montrent pas) */
static int efListe(int *L, int max) { int n = 0, i = 0; cJSON *l; cJSON_ArrayForEach(l, efLots()) { const char *o = jstr(l, "objet", ""); if (n < max && ((o[0] && objetDe(o)) || (jstr(l, "tenue", "")[0] && efTenue(l) >= 0))) L[n++] = i; i++; } return n; }
static const char *efNom(cJSON *l) { return jstr(l, "tenue", "")[0] ? APP[efTenue(l)].nom : objetNom(jstr(l, "objet", "")); }
static int efPris(cJSON *l) { return jstr(l, "tenue", "")[0] && apLibre(efTenue(l)); }
static void echoppeOuvrir(void) { memset(&JX, 0, sizeof JX); JX.etat = JX_ECHOPPE; M.nlignes = 0; EF.essai = -1; EF.t = 0; EF.merci = 0; sfx_menu(); }
static void efAcheter(cJSON *l) {
    int prix = (int)jxN(l, "prix", 10); char b[80];
    if (efPris(l)) { jxMot("Tu l'as déjà !", 0xffe0b0, 1); sfx_miss(); return; }
    if (!condition(jstr(l, "si", ""))) { jxMot(!strcmp(jstr(l, "si", ""), "jeux:tout-or") ? "Gagne l'or aux cinq jeux !" : "Pas encore...", 0xffe0b0, 1.4f); sfx_miss(); return; }
    if (sacCompte(jxTicket()) < prix) { jxMot("Il te manque des tickets", 0xffc0a0, 1.2f); sfx_miss(); return; }
    sacAjouter(jxTicket(), -prix); if (jstr(l, "tenue", "")[0]) apTenueDonner(jstr(l, "tenue", "")); else sacAjouter(jstr(l, "objet", ""), (int)fmaxf(jxN(l, "nombre", 1), 1));
    snprintf(b, sizeof b, "%s, c'est à toi !", efNom(l)); jxMot(b, 0xffe07a, 1.6f); EF.merci = 1.6f; sfx_achat(); sfx_succes(); vibrer(.4f, .15f); P.x = M.x; P.z = M.z; sauvegarder();
}
#define EF_LIGNES 8
static int echoppeMaj(float dt) {
    int L[64], n = efListe(L, 64); EF.t += dt; if (EF.merci > 0) EF.merci -= dt;
    if (IN.b || IN.menu || vTouche(1040, 24, 200, 64)) { sfx_back(); JX.etat = JX_RIEN; persoLiberer(&EF.pm); EF.essai = -1; return 1; }
    if (!n) return 1;
    int d = IN.bas ? 1 : IN.haut ? -1 : IN.droite || IN.rb ? EF_LIGNES : IN.gauche || IN.lb ? -EF_LIGNES : 0, a = IN.a; int g = glisseLignes(66 * MJK); JX.premier -= g;
    if (vTouche(60, 664, 180, 48)) { JX.premier -= EF_LIGNES; } if (vTouche(420, 664, 180, 48)) JX.premier += EF_LIGNES;
    if (d) { JX.sel = (int)clampf(JX.sel + d, 0, n - 1); sfx_move(); if (JX.sel < JX.premier) JX.premier = JX.sel; if (JX.sel >= JX.premier + EF_LIGNES) JX.premier = JX.sel - EF_LIGNES + 1; }
    JX.premier = (int)clampf(JX.premier, 0, n > EF_LIGNES ? n - EF_LIGNES : 0);
    for (int k = 0; k < EF_LIGNES && JX.premier + k < n; k++) if (vTouche(50, 126 + k * 66, 560, 62)) { JX.sel = JX.premier + k; sfx_move(); a = 0; }
    if (vTouche(770, 616, 340, 72)) a = 1;
    if (a) efAcheter(cJSON_GetArrayItem(efLots(), L[JX.sel])); return 1;
}
static void echoppeDessiner(void) {
    int L[64], n = efListe(L, 64); char b[200]; fin2D(); rect(0, 0, ECR_L, ECR_H, C4(0x2b2236, .5f)); vPanneau(24, 14, 1232, 700, 0xfff3dc);
    vRectR(50, 30, 520, 64, 32, C4(0xf47a62, 1)); vTexte(jstr(cJSON_GetObjectItem(jxJ(), "echoppe"), "nom", "Échoppe aux tickets"), 310, 62, 34, 0xffffff); vTicket(660, 62, 28); snprintf(b, sizeof b, "%d", sacCompte(jxTicket())); vGauche(b, 704, 64, 36, 0x3a2c3a); vBouton("Retour", 1040, 24, 180, 62, 0, 0xe8dcc8);
    if (!n) { vTexte("L'échoppe est vide pour l'instant.", 640, 360, 30, 0x6b4229); return; } if (JX.sel >= n) JX.sel = n - 1;
    for (int k = 0; k < EF_LIGNES && JX.premier + k < n; k++) { int i = JX.premier + k; cJSON *l = cJSON_GetArrayItem(efLots(), L[i]); float y = 126 + k * 66; int s = i == JX.sel, pris = efPris(l), ferme = !condition(jstr(l, "si", ""));
        vRectR(50, y, 560, 58, 22, C4(s ? 0xe8642c : 0xe2c9a0, 1)); vRectR(54, y + 4, 552, 50, 18, C4(s ? 0xfff0c0 : 0xfffaf0, 1)); int nb = (int)jxN(l, "nombre", 1); if (nb > 1) snprintf(b, sizeof b, "%s x%d", efNom(l), nb); else snprintf(b, sizeof b, "%s", efNom(l)); if (jstr(l, "tenue", "")[0]) uiIco("apparence", vx(92), vy(y + 29), 44 * MJK, pris || ferme ? .5f : 1); else iconeObjet(jstr(l, "objet", ""), vx(92), vy(y + 29), 48 * MJK, pris || ferme ? .5f : 1);
        vGauche(b, 124, y + 30, 25, pris || ferme ? 0xa8937a : 0x3a2c3a);
        if (pris) vTexte("à toi", 545, y + 30, 22, 0x5f9e4a); else { vTicket(520, y + 29, 17); snprintf(b, sizeof b, "%d", (int)jxN(l, "prix", 10)); vGauche(b, 546, y + 30, 25, sacCompte(jxTicket()) >= jxN(l, "prix", 10) ? 0x3a2c3a : 0xd0604e); } }
    if (n > EF_LIGNES) { vBouton("Avant", 60, 662, 180, 44, 0, JX.premier ? 0xbfe3d0 : 0xe8dcc8); vBouton("Suite", 420, 662, 180, 44, 0, JX.premier + EF_LIGNES < n ? 0xbfe3d0 : 0xe8dcc8); }
    cJSON *l = cJSON_GetArrayItem(efLots(), L[JX.sel]); int t = jstr(l, "tenue", "")[0] ? efTenue(l) : -1; const char *o = jstr(l, "objet", "");
    vRectR(640, 112, 590, 420, 26, C4(0xe2c9a0, 1)); vRectR(645, 117, 580, 410, 22, C4(0xd8eef0, 1));
    e2Toile(); float X = (vx(650) - X2) / K2, Y = (vy(122) - Y2) / K2, k = MJK / K2;
    if (t >= 0) { if (EF.essai != JX.sel) { Look lk = P.look; int p = APP[t].partie; snprintf(lk.piece[p], sizeof lk.piece[p], "%s", APP[t].id); lk.coul[p] = 0; persoLiberer(&EF.pm); persoConstruire(&lk, &EF.pm); EF.essai = JX.sel; EF.t = 0; }
        int tete = APP[t].partie == AP_CHAPEAU; if (apercuDebut(X, Y, 570 * k, 400 * k, v3(0, tete ? 1.35f : 1.0f, tete ? 2.2f : 3.1f), v3(0, tete ? 1.12f : .72f, 0))) { dessinerOmbre(v3(0, 0, 0), .35f); if (EF.merci > 0) persoTenir(&EF.pm, GE_VICTOIRE); dessinerPersoM(&EF.pm, v3(0, 0, 0), sinf(EF.t * .8f) * .9f, 0, TEMPS); apercuFin(); } }
    else if (!strncmp(o, "meuble-", 7)) { char so[28]; int st; meubleSorte(o, so, sizeof so, &st); if (apercuDebut(X, Y, 570 * k, 400 * k, v3(0, 1.35f, 2.9f), v3(0, .6f, 0))) { dessinerOmbre(v3(0, 0, 0), .5f); meublePoser(so, m4rotY(EF.t * .7f), 1, -1); apercuFin(); } }
    else { vDisque(935, 310, 110, C4(0xffffff, .7f)); iconeObjet(o, vx(935), vy(310), 180 * MJK, 1); snprintf(b, sizeof b, "x%d", (int)jxN(l, "nombre", 1)); vTitre(b, 1030, 390, 44, 0xffffff); }
    vTexte(efNom(l), 935, 556, 30, 0x3a2c3a); const char *desc = t >= 0 ? "Une tenue pour Mon apparence." : jstr(objetDe(o), "description", ""); if (!condition(jstr(l, "si", ""))) desc = !strcmp(jstr(l, "si", ""), "jeux:tout-or") ? "Réservé à ceux qui ont l'or aux cinq jeux." : "Pas encore disponible."; { float w = largeurTexte(desc, 18 * MJK) / MJK, tt = w > 570 ? 18 * 570 / w : 18; vTexte(desc, 935, 592, tt, 0x9a7a5a); }
    vBouton(efPris(l) ? "Déjà à toi" : "Échanger", 770, 616, 340, 68, 1, efPris(l) ? 0xe8dcc8 : 0xffd45e);
    if (JX.msgT > 0) vTitre(JX.msg, 935, 480, 34, JX.msgC);
}
