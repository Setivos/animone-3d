/* raid.h — le raid du week-end, comme Animone 2D (source/raid.h) : un Animone géant (contenu/raid.json) apparaît au portail
   de Bourg-Trèfle (objet « raid » des cartes, HB_RAID). Ses PV sont partagés par tous les joueurs, sur le NAS
   (/api/jeu/raid*, serveur3d.py, donnees/raid.json) : chaque combat les fait baisser, et quand il est vaincu, chacun de ceux
   qui l'ont combattu reçoit la récompense. Il faut être en ligne (hors ligne, le portail reste calme).
   L'écran du portail est une toile 2D (minijeux.h) par-dessus le monde. */
#pragma once

static struct { int ok, actif, esp, niveau, pv, pvMax, moi, recu, argent, nj, jdeg[6]; char texte[200], recompense[40], jnom[6][28]; } RA;
static struct { int ouvert, sel, combat, pvDebut; char msg[160]; } RAI;
static void raidLire(cJSON *j) {
    memset(&RA, 0, sizeof RA); RA.esp = -1; if (!j) return;
    RA.ok = 1; RA.actif = cJSON_IsTrue(cJSON_GetObjectItem(j, "actif")); RA.esp = espIdx(jstr(j, "espece", "")); RA.niveau = (int)jnum(j, "niveau", 40);
    RA.pv = (int)jnum(j, "pv", 0); RA.pvMax = (int)jnum(j, "pvMax", 1); RA.moi = (int)jnum(j, "moi", 0); RA.recu = cJSON_IsTrue(cJSON_GetObjectItem(j, "recu"));
    RA.argent = (int)jnum(j, "argent", 0);
    snprintf(RA.texte, sizeof RA.texte, "%s", jstr(j, "texte", "")); snprintf(RA.recompense, sizeof RA.recompense, "%s", jstr(j, "recompense", ""));
    cJSON *it; cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "joueurs")) if (RA.nj < 6) { snprintf(RA.jnom[RA.nj], 28, "%s", jstr(it, "nom", "?")); RA.jdeg[RA.nj++] = (int)jnum(it, "degats", 0); }
}
/* une demande au NAS ; 0 et RAI.msg si ça n'a pas marché */
static int raidAppel(const char *quoi, cJSON *corps) {
    if (!EN_LIGNE) { cJSON_Delete(corps); snprintf(RAI.msg, sizeof RAI.msg, "Le portail ne s'ouvre qu'avec le NAS (ta partie est hors ligne)."); return 0; }
    cJSON *j = quartierAppel(quoi, corps);
    if (!j) { snprintf(RAI.msg, sizeof RAI.msg, "Le NAS ne répond pas."); return 0; }
    if (cJSON_GetObjectItem(j, "erreur")) { snprintf(RAI.msg, sizeof RAI.msg, "%s", jstr(j, "erreur", "")); cJSON_Delete(j); return 0; }
    if (!strcmp(quoi, "raid_recompense")) {
        char id[40]; int q = lireDon(jstr(j, "recompense", ""), id, sizeof id), a = (int)jnum(j, "argent", 0); int ob = objetDe(id) != NULL;
        size_t l = (size_t)snprintf(RAI.msg, sizeof RAI.msg, "Bravo à tous les joueurs ! ");
        if (ob) { sacAjouter(id, q); l += (size_t)snprintf(RAI.msg + l, sizeof RAI.msg - l, "%d x %s ", q, objetNom(id)); }
        if (a > 0) { P.argent += a; snprintf(RAI.msg + l, sizeof RAI.msg - l, "%s%d pièces", ob ? "et " : "", a); }
        jetonsGagner(BTQ_JRAID(), RAI.msg, sizeof RAI.msg);     /* des Jetons d'Exploit (boutiques.h) */
        cJSON_Delete(j); sauvegarder(); return raidAppel("raid", NULL);
    }
    raidLire(j); cJSON_Delete(j); return 1;
}
static int raidActif(void) { return RAI.ouvert; }
/* A devant le portail */
static void raidOuvrir(void) {
    RAI.msg[0] = 0; RAI.sel = 0; memset(&RA, 0, sizeof RA); RA.esp = -1;
    M.nlignes = 0; M.ligne = 0;
    if (!raidAppel("raid", NULL)) { dire(RAI.msg); return; }
    if (!RA.actif || RA.esp < 0) { dire(RA.esp < 0 ? "Le portail est calme... (le raid se règle dans l'atelier)." : "Le portail est calme pour l'instant.");
        if (RA.esp >= 0) dire("Un Animone géant y apparaît le week-end : reviens à ce moment-là avec tous les joueurs !"); return; }
    RAI.ouvert = 1;
}
/* fin du combat : les dégâts faits partent sur le NAS */
static void raidApresCombat(int issue) {
    (void)issue; if (!RAI.combat) return;
    RAI.combat = 0; int d = RAI.pvDebut - (B.sauvage.pv > 0 ? B.sauvage.pv : 0); if (d < 0) d = 0;
    cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "degats", d);
    char b[120]; if (raidAppel("raid_coup", c)) { snprintf(b, sizeof b, "Tu as fait %d dégâts à l'Animone géant !", d); infoBreve(b); } else infoBreve(RAI.msg);
    M.infoT = 4; if (d > 0) compter("raid", 1);
}
static void raidCombattre(void) {
    RAI.ouvert = 0;
    combatDemarrer(RA.esp, RA.niveau);
    Mon *g = &B.sauvage; g->pvmax = g->pvmax * 5 / 2 * 2; g->pv = g->pvmax;      /* un géant : PV d'un gardien, encore doublés (comme Animone 2D) */
    g->atq = g->atq * 6 / 5; g->def = g->def * 6 / 5; g->vit = g->vit * 11 / 10; g->brillant = 0; g->teinte = 0; g->variante = 0;
    B.pvAff[1] = B.pvCible[1] = (float)g->pv; B.geant = 1;
    RAI.pvDebut = g->pv; RAI.combat = 1;
    B.apres = raidApresCombat; M.versCombat = 1; M.fondu = 0; M.flash = .6f;
}
/* la toile : 0 combattre, 1 récompense (quand il est vaincu), le dernier : retour */
static int raidMaj(void) {
    if (!RAI.ouvert) return 0;
    mjToile(); M.vitesse = 0;
    int nb = RA.pv <= 0 ? 2 : 1, pick = -1;
    if (IN.gauche || IN.haut) RAI.sel = (RAI.sel + nb) % (nb + 1);
    if (IN.droite || IN.bas) RAI.sel = (RAI.sel + 1) % (nb + 1);
    if (IN.a) pick = RAI.sel;
    if (vTouche(VW / 2 - 330, VH - 100, 300, 70)) pick = 0;
    if (nb == 2 && vTouche(VW / 2 + 30, VH - 100, 300, 70)) pick = 1;
    if (vTouche(50, VH - 100, 180, 70) || IN.b) pick = nb;
    if (pick < 0) return 1;
    if (pick == nb) { RAI.ouvert = 0; return 1; }
    if (pick == 0) {
        if (RA.pv <= 0) { snprintf(RAI.msg, sizeof RAI.msg, "Il est déjà vaincu ! Prends ta récompense."); return 1; }
        if (premierDebout() < 0) { snprintf(RAI.msg, sizeof RAI.msg, "Tes Animones sont trop fatigués."); return 1; }
        raidCombattre(); return 1;
    }
    raidAppel("raid_recompense", NULL); return 1;
}
static void raidDessiner2D(void) {
    if (!RAI.ouvert) return;
    mjToile(); fin2D(); rect(0, 0, ECR_L, ECR_H, C4(0x1e0a32, .6f));
    float k = .5f + .5f * sinf(TEMPS * 2); char b[160];
    vDisque(VW * .3f, VH * .58f, 200 + 15 * k, C4(0xb478ff, .22f + .08f * k));
    if (RA.esp >= 0) vAnimone(RA.esp, VW * .3f, VH * .62f, 340 + 8 * k, 1);
    snprintf(b, sizeof b, "Raid : %s géant", RA.esp >= 0 ? ESP[RA.esp].nom : "?"); vTexte(b, VW * .3f, 60, 34, 0xfff6e6);
    snprintf(b, sizeof b, "Niveau %d", RA.niveau); vTexte(b, VW * .3f, 100, 20, 0xfff6e6);
    /* les PV partagés */
    float bx = 80, by = VH * .62f + 60, bw = VW * .6f - 160;
    vRectR(bx - 3, by - 3, bw + 6, 32, 14, C4(0x2b2236, 1)); vRectR(bx, by, bw, 26, 12, C4(0xd9d3c5, 1));
    if (RA.pvMax > 0 && RA.pv > 0) vRectR(bx, by, fmaxf(20, bw * RA.pv / RA.pvMax), 26, 12, C4(RA.pv * 4 < RA.pvMax ? 0xff7b7b : 0x7ed6a0, 1));
    snprintf(b, sizeof b, "%d / %d PV (pour tous les joueurs)", RA.pv, RA.pvMax); vTexte(b, bx + bw / 2, by + 13, 17, 0x2b2236);
    /* qui a combattu */
    float px = VW * .62f, pw = VW - px - 40;
    vRectR(px, 60, pw, VH - 190, 24, C4(0xf6e2bf, 1));
    vTexte(RA.pv <= 0 ? "Vaincu ! Bravo à tous :" : "Ils l'ont combattu :", px + pw / 2, 96, 22, 0x2b2236);
    for (int i = 0; i < RA.nj; i++) { texte(RA.jnom[i], vx(px + 30), vy(128 + i * 40), 20 * MJK, C4(0x2b2236, 1));
        snprintf(b, sizeof b, "%d", RA.jdeg[i]); texte(b, vx(VW - 80) - largeurTexte(b, 20 * MJK), vy(128 + i * 40), 20 * MJK, C4(0x6d6077, 1)); }
    if (!RA.nj) vTexte("Personne encore. Sois le premier !", px + pw / 2, 150, 18, 0x6d6077);
    snprintf(b, sizeof b, "Toi : %d dégâts", RA.moi); vTexte(b, px + pw / 2, VH - 170, 20, 0x2b2236);
    if (RA.texte[0]) texteBloc(RA.texte, vx(60), vy(130), VW * .5f * MJK, 19 * MJK, C4(0xfff6e6, 1));
    if (RAI.msg[0]) vTexte(RAI.msg, VW / 2, VH - 128, 19, 0xfff6e6);
    int nb = RA.pv <= 0 ? 2 : 1;
    vBouton("Retour", 50, VH - 100, 180, 70, RAI.sel == nb && !TACTILE, 0xd9d3c5);
    vBouton(RA.pv <= 0 ? "Il est vaincu" : "Combattre !", VW / 2 - 330, VH - 100, 300, 70, RAI.sel == 0 && !TACTILE, RA.pv <= 0 ? 0xd9d3c5 : 0xff8ab0);
    if (RA.pv <= 0) vBouton(RA.recu ? "Déjà reçue" : RA.moi > 0 ? "Récompense" : "Pas combattu", VW / 2 + 30, VH - 100, 300, 70, RAI.sel == 1 && !TACTILE, !RA.recu && RA.moi > 0 ? 0xffd84a : 0xd9d3c5);
}
/* le portail sur la carte (redessiné à la demande de steve, 2026-12-24 ; cosy et chibi) : une arche de grosses pierres rondes sur deux marches, une
   petite tête de géant endormi en clé de voûte, des cristaux et des fleurs au pied ; dedans, un tourbillon d'étoiles qui tourne ; autour, des cailloux
   qui flottent. Il occupe trois cases (raidCarte). Une étincelle monte de temps en temps. */
static Mesh PORTAIL_M, PORTAIL_FOND, PORTAIL_TOUR[2], PORTAIL_CAILLOU, PORTAIL_ETOILE;
#define PORTAIL_Y 1.32f          /* le milieu du tourbillon */
static void portailCristal(Constr *c, float x, float z, float h, float r, float penche, const char *coul) {
    M4 m = transfo(v3(x, .12f, z), v3(0, 0, penche), v3(1, 1, 1));
    cTronc(c, m4mul(m, m4mul(m4trans(v3(0, h * .36f, 0)), m4echelle(v3(1, h * .72f, 1)))), r * .8f, r, couleurHex(coul), .75f, 6);
    cTronc(c, m4mul(m, m4mul(m4trans(v3(0, h * .86f, 0)), m4echelle(v3(1, h * .28f, 1)))), r, 0, couleurHex(coul), .95f, 6);
}
static void portailEtoile(Constr *c, M4 m, const char *coul) {      /* cinq petites pointes autour d'un cœur rond */
    cSphere(c, m4mul(m, m4echelle(v3(.5f, .5f, .3f))), couleurHex(coul), 1, 6, 3);
    for (int k = 0; k < 5; k++) cTronc(c, m4mul(m, m4mul(m4rotZ(k * 2 * PI / 5), m4mul(m4trans(v3(0, .66f, 0)), m4echelle(v3(1, .7f, .6f))))), .3f, 0, couleurHex(coul), 1, 4);
}
static void portailConstruire(void) {
    static const char *PIERRE[4] = {"#fff0dc", "#e0ccf4", "#ffe4d0", "#cdb6ea"};
    Constr c = {0};
    cTronc(&c, transfo(v3(0, .05f, 0), v3(0, 0, 0), v3(1.75f, .1f, .85f)), 1, .96f, couleurHex("#c4b2d2"), 0, 24);
    cTronc(&c, transfo(v3(0, .15f, 0), v3(0, 0, 0), v3(1.52f, .1f, .62f)), 1, .95f, couleurHex("#f2e4e6"), 0, 24);
    for (int i = 0; i < 15; i++) {                       /* l'arche : des pierres joufflues, une sur deux plus grosse */
        float a = (-28 + i * 236 / 14.f) * PI / 180, r = 1.2f, g = i & 1 ? .2f : .235f; if (i == 7) continue;
        cSphere(&c, transfo(v3(cosf(a) * r, PORTAIL_Y + sinf(a) * r, 0), v3(0, 0, a * 180 / PI), v3(g * 1.05f, g * 1.12f, g * 1.15f)), couleurHex(PIERRE[i % 4]), 0, 10, 7);
        if (i % 3 == 1) cSphere(&c, transfo(v3(cosf(a) * r, PORTAIL_Y + sinf(a) * r, .2f), v3(0, 0, 0), v3(.07f, .07f, .05f)), couleurHex(i % 2 ? "#ffd45e" : "#8fe0ff"), .8f, 8, 5); }     /* des perles de lumière */
    for (int s = -1; s <= 1; s += 2) {                    /* les deux socles */
        cTronc(&c, transfo(v3(s * 1.08f, .36f, 0), v3(0, 0, 0), v3(1, .4f, 1)), .36f, .28f, couleurHex("#ffeedd"), 0, 10);
        cTronc(&c, transfo(v3(s * 1.08f, .57f, 0), v3(0, 0, 0), v3(1, .08f, 1)), .31f, .31f, couleurHex("#f2b63a"), 0, 12); }
    /* le petit géant de pierre qui dort au-dessus */
    { V3 o = v3(0, PORTAIL_Y + 1.3f, .02f); V3 roche = couleurHex("#fff0dc"), nuit = couleurHex("#4a3a5e");
      cSphere(&c, transfo(o, v3(0, 0, 0), v3(.4f, .33f, .3f)), roche, 0, 14, 10);
      for (int s = -1; s <= 1; s += 2) {
          cTronc(&c, transfo(vadd(o, v3(s * .29f, .27f, 0)), v3(0, 0, -s * 28), v3(1, .3f, 1)), .1f, .02f, couleurHex("#f2b63a"), 0, 8);      /* les cornes */
          cSphere(&c, transfo(vadd(o, v3(s * .15f, .0f, .275f)), v3(0, 0, s * 8), v3(.075f, .018f, .02f)), nuit, 0, 8, 4);                      /* les yeux fermés */
          cSphere(&c, transfo(vadd(o, v3(s * .25f, -.09f, .235f)), v3(0, s * 30, 0), v3(.06f, .04f, .02f)), couleurHex("#ff9fb8"), .15f, 8, 4); }
      cSphere(&c, transfo(vadd(o, v3(0, -.1f, .29f)), v3(0, 0, 0), v3(.035f, .02f, .02f)), nuit, 0, 7, 4);
      for (int k = 0; k < 3; k++) cSphere(&c, transfo(vadd(o, v3(-.12f + k * .13f, .3f - (k != 1) * .03f, 0)), v3(0, 0, 0), v3(.12f, .06f, .14f)), couleurHex("#8fcf7a"), 0, 8, 5);      /* de la mousse sur la tête */
      cSphere(&c, transfo(vadd(o, v3(.12f, .39f, .05f)), v3(0, 0, 0), v3(.045f, .03f, .045f)), couleurHex("#ffb3d0"), 0, 7, 4); }
    /* les cristaux et la mousse au pied */
    portailCristal(&c, -1.5f, .18f, .72f, .12f, 14, "#b98cff"); portailCristal(&c, -1.33f, .36f, .44f, .09f, -10, "#8fe0ff"); portailCristal(&c, -1.63f, .0f, .4f, .08f, 26, "#ff9fd0");
    portailCristal(&c, 1.5f, .16f, .6f, .11f, -16, "#8fe0ff"); portailCristal(&c, 1.34f, .36f, .5f, .09f, 10, "#ff9fd0"); portailCristal(&c, 1.64f, -.04f, .42f, .08f, -26, "#b98cff");
    static const float F[7][3] = {{-1.0f, .52f, 0}, {-.8f, .6f, 1}, {.86f, .58f, 2}, {1.06f, .5f, 0}, {-1.2f, -.45f, 1}, {1.15f, -.46f, 2}, {.62f, .64f, 1}}; static const char *K[3] = {"#ffb3d0", "#ffe27a", "#ffffff"};
    for (int i = 0; i < 7; i++) { V3 o = v3(F[i][0], .14f, F[i][1]); cSphere(&c, transfo(o, v3(0, 0, 0), v3(.13f, .07f, .1f)), couleurHex("#7cc46a"), 0, 8, 5);
        cSphere(&c, transfo(vadd(o, v3(.03f, .08f, .03f)), v3(0, 0, 0), v3(.045f, .035f, .045f)), couleurHex(K[(int)F[i][2]]), 0, 7, 4); }
    PORTAIL_M = envoyer(&c);
    /* le fond du tourbillon : trois disques, du plus sombre au plus clair vers le milieu */
    Constr d = {0};
    cSphere(&d, transfo(v3(0, 0, -.04f), v3(0, 0, 0), v3(1.04f, 1.04f, .04f)), couleurHex("#5a3f9e"), .8f, 20, 3);
    cSphere(&d, transfo(v3(0, 0, -.01f), v3(0, 0, 0), v3(.74f, .74f, .04f)), couleurHex("#7f5ad0"), .9f, 16, 3);
    cSphere(&d, transfo(v3(0, 0, .02f), v3(0, 0, 0), v3(.42f, .42f, .04f)), couleurHex("#b98cff"), 1, 14, 3);
    cSphere(&d, transfo(v3(0, 0, .05f), v3(0, 0, 0), v3(.16f, .16f, .04f)), couleurHex("#fff3ff"), 1, 10, 3);
    PORTAIL_FOND = envoyer(&d);
    /* deux tours de bras en spirale, qui ne tournent pas à la même vitesse */
    for (int q = 0; q < 2; q++) { Constr t = {0}; static const char *B[2][3] = {{"#ffb3e6", "#a8ecff", "#fff0b0"}, {"#d8b8ff", "#ffffff", "#ffc9ec"}};
        for (int b = 0; b < 3; b++) for (int k = 0; k < (q ? 5 : 13); k++) { float u = q ? .15f + k * .19f : k / 12.f, r = .16f + u * .78f, a = b * 2 * PI / 3 + u * 2.6f + q * 1.05f;
            float e = q ? .03f : .034f + .05f * sinf(PI * (.12f + u * .82f)), l = q ? .03f : .06f + .11f * u;      /* chaque goutte suit la courbe et touche la suivante : un ruban */
            cSphere(&t, transfo(v3(cosf(a) * r, sinf(a) * r, .05f + q * .03f), v3(0, 0, (a + atanf(3.3f * r)) * 180 / PI), v3(l, e, .025f)), couleurHex(B[q][b]), 1, 8, 3); }
        for (int k = 0; k < 6; k++) { float a = k * 1.9f + q, r = .3f + .1f * k; portailEtoile(&t, m4mul(m4trans(v3(cosf(a) * r, sinf(a) * r, .08f)), m4echelle(v3(.055f, .055f, .055f))), "#fff6c8"); }
        PORTAIL_TOUR[q] = envoyer(&t); }
    Constr r = {0}; cSphere(&r, transfo(v3(0, 0, 0), v3(0, 20, 12), v3(.13f, .1f, .12f)), couleurHex("#cbbcd8"), 0, 7, 5); cSphere(&r, transfo(v3(0, .06f, 0), v3(0, 0, 0), v3(.1f, .05f, .09f)), couleurHex("#8fcf7a"), 0, 7, 4);
    PORTAIL_CAILLOU = envoyer(&r);
    Constr e = {0}; portailEtoile(&e, m4echelle(v3(.11f, .11f, .11f)), "#ffe27a"); PORTAIL_ETOILE = envoyer(&e);
}
static void raidDessinerObjet(Habitant *h, V3 p) {
    if (!PORTAIL_M.n) portailConstruire();
    M4 m = m4mul(m4trans(p), m4rotY(h->angle)), o = m4mul(m, m4trans(v3(0, PORTAIL_Y, 0))); dessinerM(&PORTAIL_M, m);
    float s = 1 + .02f * sinf(TEMPS * 2.2f), k = 1 + .08f * sinf(TEMPS * 1.7f); dessiner(&PORTAIL_FOND, m4mul(o, m4echelle(v3(s, s, 1))), k, k, k, 1);
    for (int c = 0; c < 2; c++) for (int q = 0; q < 2; q++)      /* la face qui regarde la caméra */
        if ((cosf(h->angle) * (CAM.z - p.z) + sinf(h->angle) * (CAM.x - p.x) < 0) == c) dessinerM(&PORTAIL_TOUR[q], m4mul(o, m4mul(m4rotY(c * PI), m4rotZ(-TEMPS * (q ? .9f : .45f)))));
    for (int i = 0; i < 6; i++) { float a = TEMPS * .28f + i * PI / 3, x = cosf(a) * 1.72f, y = 1.45f + sinf(a) * .85f + .07f * sinf(TEMPS * 1.6f + i * 2);      /* des cailloux et des étoiles qui flottent */
        dessinerM(i & 1 ? &PORTAIL_ETOILE : &PORTAIL_CAILLOU, m4mul(m, m4mul(m4trans(v3(x, y, .12f * sinf(a * 2))), m4rotY(TEMPS * .8f + i)))); }
    static float suite; if (TEMPS < suite - 2) suite = 0;
    if (TEMPS > suite && fabsf(M.x - p.x) + fabsf(M.z - p.z) < 14) { suite = TEMPS + .35f; float a = natAlea() * 2 * PI, r = .3f + natAlea() * .6f; V3 q = m4point(o, v3(cosf(a) * r, sinf(a) * r, .1f));
        particule(1, q, v3((natAlea() - .5f) * .2f, .35f + natAlea() * .3f, .25f), 1.4f, .035f, .01f, natAlea() < .5f ? v3(1, .85f, .97f) : v3(.8f, .93f, 1), .95f); }
}
static void raidCarte(void) {
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_RAID) continue;
        int x = (int)h->x, z = (int)h->z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; for (int k = -1; k <= 1; k += 2) if (x + k > 0 && x + k < C.L - 1 && !C.bloque[z][x + k]) C.bloque[z][x + k] = 1; }
        h->angle = 0; }
}
