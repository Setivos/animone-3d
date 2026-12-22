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
/* le portail sur la carte : un anneau de pierre et une lumière violette qui tourne, des étoiles qui montent */
static Mesh PORTAIL_M, PORTAIL_LUM;
static void raidDessinerObjet(Habitant *h, V3 p) {
    if (!PORTAIL_M.n) { Constr c = {0};
        for (int i = 0; i < 12; i++) { float a = i * PI / 11; cBoite(&c, transfo(v3(cosf(a) * .9f, sinf(a) * .9f + .05f, 0), v3(0, 0, a * 180 / PI), v3(.14f, .1f, .14f)), couleurHex(i & 1 ? "#8a8078" : "#a89a8a"), 0); }
        cBoite(&c, transfo(v3(0, .02f, 0), v3(0, 0, 0), v3(1.1f, .02f, .35f)), couleurHex("#6a5e52"), 0);
        PORTAIL_M = envoyer(&c);
        Constr d = {0}; cSphere(&d, transfo(v3(0, .75f, 0), v3(0, 0, 0), v3(.75f, .7f, .05f)), couleurHex("#b478ff"), 1, 14, 8);
        PORTAIL_LUM = envoyer(&d); }
    M4 m = m4mul(m4trans(p), m4rotY(h->angle)); dessinerM(&PORTAIL_M, m);
    float k = .6f + .4f * sinf(TEMPS * 2.2f);
    dessiner(&PORTAIL_LUM, m, k, k, k, 1);
}
static void raidCarte(void) {
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_RAID) continue;
        int x = (int)h->x, z = (int)h->z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) C.bloque[z][x] = 1;
        h->angle = 0; }
}
