/* tenues.h — les tenues de saison dans les boutiques (idée choisie par steve, 2026-12-22 : Noël, printemps, été, Nuit des Lanternes).
   - contenu/apparence3d.json : « saisons » (nom, dates « MM-JJ », etat auto / ouverte / fermee, remise de la tenue complète, texte) et, sur
     une pièce, « saison » et « conseil » (la couleur à l'essayage) ; réglées dans l'admin → Modèles 3D → Personnages (apSaison… de apparence.h) ;
   - pendant une saison, chaque boutique a une ligne « Tenues de… » (TENUES_LIGNE, posée par tenuesBoutique dans boutiqueEnPlus, vie.h)
     qui ouvre la page PG_TENUES : on essaie chaque pièce sur le héros, on l'achète, on la met ; « Toute la tenue » avec sa remise ;
   - une pièce achetée (« tenue:<id> ») reste dans la garde-robe toute l'année ; Mon apparence la vend aussi pendant sa saison ;
   - la première fois de l'année, un petit mot annonce la saison (tenuesAnnoncer, appelé par fetesMaj).
   Inclus après garde_robe.h. */
#pragma once

#define TEN_MAX 64
/* vue, t0 : la ligne essayée, et depuis quand (le héros commence de face, puis tourne) */
static struct { int n, piece[TEN_MAX], saison[TEN_MAX], dos, vue; float t0; } TEN;      /* piece : l'indice dans APP ; -1 : toute la tenue de la saison */

/* les lignes de la page : les pièces de chaque saison ouverte, puis « Toute la tenue » */
static void tenuesLister(void) {
    apCharger(); TEN.n = 0;
    for (int s = 0; s < NSAISON; s++) if (apSaisonOuverte(s)) {
        int avant = TEN.n;
        for (int i = 0; i < APN && TEN.n < TEN_MAX - 1; i++) if (APP[i].saison == s && APP[i].verrou && APP[i].prix > 0) { TEN.piece[TEN.n] = i; TEN.saison[TEN.n++] = s; }
        if (TEN.n - avant > 1) { TEN.piece[TEN.n] = -1; TEN.saison[TEN.n++] = s; }
    }
}
static int tenuesSaison(void) { for (int s = 0; s < NSAISON; s++) if (apSaisonOuverte(s)) for (int i = 0; i < APN; i++) if (APP[i].saison == s && APP[i].verrou && APP[i].prix > 0) return s; return -1; }
/* la ligne « Tenues de… » d'une boutique, en deuxième (la première reste l'article habituel) ; enlevée hors saison */
static void tenuesBoutique(Habitant *h) {
    apCharger();
    for (int k = 0; k < h->nvend; k++) if (!strcmp(h->vend[k], TENUES_LIGNE)) { memmove(h->vend[k], h->vend[k + 1], (size_t)(h->nvend - k - 1) * sizeof h->vend[0]); h->nvend--; break; }
    if (tenuesSaison() < 0 || h->nvend >= VEND_MAX) return;
    int k = h->nvend ? 1 : 0; memmove(h->vend[k + 1], h->vend[k], (size_t)(h->nvend - k) * sizeof h->vend[0]); h->nvend++;
    snprintf(h->vend[k], sizeof h->vend[k], "%s", TENUES_LIGNE);
}
static const char *tenuesTitre(void) {
    static char b[64]; int s = tenuesSaison(), n = 0; for (int i = 0; i < NSAISON; i++) n += apSaisonOuverte(i);
    if (s < 0 || n > 1) return "Tenues de saison";
    snprintf(b, sizeof b, "Tenues : %s", SAISON[s].nom); return b;
}
static void tenuesOuvrir(void) { tenuesLister(); TEN.dos = 0; TEN.vue = -1; pageOuvrir(PG_TENUES); }
static int tenuesLignes(void) { return TEN.n; }

/* toute la tenue : le prix de ce qui manque, avec la remise de la saison ; combien de pièces manquent */
static int tenueLot(int s, int *manque) {
    int t = 0, n = 0; for (int i = 0; i < APN; i++) if (APP[i].saison == s && APP[i].verrou && APP[i].prix > 0 && !apLibre(i)) { t += grPrix(i); n++; }
    if (manque) *manque = n;
    t = t * (100 - SAISON[s].remise) / 100; return n && t < 1 ? 1 : t;
}
static void tenueMettre(Look *l, int i) {
    int k = APP[i].partie; snprintf(l->piece[k], sizeof l->piece[k], "%s", APP[i].id);
    if (APP[i].conseil) l->coul[k] = APP[i].conseil;
}
/* le héros avec la ligne k : une pièce, ou toute la tenue (la première pièce de chaque partie) */
static void tenueEssai(int k, Look *l) {
    *l = P.look; if (k < 0 || k >= TEN.n) return;
    if (TEN.piece[k] >= 0) { tenueMettre(l, TEN.piece[k]); return; }
    int mis[AP_N] = {0}; for (int i = 0; i < APN; i++) if (APP[i].saison == TEN.saison[k] && APP[i].verrou && APP[i].prix > 0 && !mis[APP[i].partie]) { mis[APP[i].partie] = 1; tenueMettre(l, i); }
}
static int tenuePortee(int k) { Look l; tenueEssai(k, &l); return !memcmp(&l, &P.look, sizeof l); }
static int tenueAMoi(int k) { int m; if (TEN.piece[k] >= 0) return apLibre(TEN.piece[k]); tenueLot(TEN.saison[k], &m); return !m; }
static void tenuesGarder(void) { P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder(); }
static void tenuesPageMaj(int retour) {
    if (retour) { if (MN.marchand) { pageOuvrir(PG_BOUTIQUE); for (int k = 0; k < MN.marchand->nvend; k++) if (!strcmp(MN.marchand->vend[k], TENUES_LIGNE)) MN.sel = k; } else MN.page = PG_AUCUNE; return; }
    if (IN.y) TEN.dos ^= 1;
    if (IN.tap) { e2Toile(); if (touche(SXv(PAN_X), SYv(PAN_Y), (W - PAN_X - 40) * K2, (DH - PAN_Y - 200 - panBas()) * K2)) { TEN.dos ^= 1; return; } }
    int k = MN.sel; if (!IN.a || k >= TEN.n) return;
    MN.msgT = 2.5f;
    if (tenueAMoi(k)) {
        if (tenuePortee(k)) { snprintf(MN.msg, sizeof MN.msg, "Tu la portes déjà."); return; }
        tenueEssai(k, &P.look); snprintf(MN.msg, sizeof MN.msg, "Ça te va très bien !"); tenuesGarder(); return; }
    int i = TEN.piece[k], prix = i >= 0 ? grPrix(i) : tenueLot(TEN.saison[k], NULL);
    if (P.argent < prix) { snprintf(MN.msg, sizeof MN.msg, "Il te manque %d pièces.", prix - P.argent); return; }
    P.argent -= prix; sfx_achat(); compter("acheter", 1); char d[48];
    if (i >= 0) { snprintf(d, sizeof d, "tenue:%s", APP[i].id); poserDrap(d); snprintf(MN.msg, sizeof MN.msg, "%s rejoint ta garde-robe !", APP[i].nom); }
    else { for (int q = 0; q < APN; q++) if (APP[q].saison == TEN.saison[k] && APP[q].verrou && APP[q].prix > 0 && !apLibre(q)) { snprintf(d, sizeof d, "tenue:%s", APP[q].id); poserDrap(d); }
        snprintf(MN.msg, sizeof MN.msg, "Toute la tenue rejoint ta garde-robe !"); }
    tenuesGarder();
}
static void tenuesPageDessiner(void) {
    char b[240]; cadre(tenuesTitre());
    for (int r = 0; r < LIGNES_VUES && MN.premier + r < TEN.n; r++) {
        int k = MN.premier + r, i = TEN.piece[k];
        if (tenueAMoi(k)) snprintf(b, sizeof b, "%s", tenuePortee(k) ? "portée" : "à toi"); else snprintf(b, sizeof b, "%d pièces", i >= 0 ? grPrix(i) : tenueLot(TEN.saison[k], NULL));
        ligneListe(r, k == MN.sel, i >= 0 ? APP[i].nom : "Toute la tenue", b);
    }
    defilement(TEN.n);
    e2Toile(); if (MN.sel >= TEN.n) return;
    int k = MN.sel, i = TEN.piece[k], s = TEN.saison[k];
    float px = PAN_X + 16, py = PAN_Y + 16, pw = W - PAN_X - 40 - 32, ph = DH - PAN_Y - 44 - 32 - 120 - panBas();
    Look l, res; char cle[600]; tenueEssai(k, &l); lookResolu(&l, &res); lookTexte(&res, cle, sizeof cle);      /* le même maillage que les autres joueurs (gardé d'une image à l'autre) */
    if (TEN.vue != k) { TEN.vue = k; TEN.t0 = TEMPS; }
    grApercuDe(apMaillageDe(cle), .35f + fmaxf(TEMPS - TEN.t0 - 1.2f, 0) * .8f + (TEN.dos ? PI : 0), px, py, pw, ph);
    float ty = py + ph + 22; char q[80]; apSaisonDates(s, q, sizeof q);
    text(i >= 0 ? APP[i].nom : "Toute la tenue", px + 10, ty, 26, INK, 0, 0, INK);
    if (i >= 0) snprintf(b, sizeof b, "%s · %s. %s", SAISON[s].nom, AP_NOM[APP[i].partie], q);
    else if (SAISON[s].remise > 0) snprintf(b, sizeof b, "Tout ce qui te manque pour « %s », %d %% moins cher. %s", SAISON[s].nom, SAISON[s].remise, q);
    else snprintf(b, sizeof b, "Tout ce qui te manque pour « %s ». %s", SAISON[s].nom, q);
    wrapText(b, px + 10, ty + 34, pw - 20, 18, DOUX, 24, -1, 1);
    aide(tenueAMoi(k) ? "A : la mettre    Y : de dos    B : retour" : "A : acheter    Y : de dos    B : retour");
}

/* l'annonce de la saison, une fois par an (dort pendant les tests automatiques, sauf tenuesForce) */
static int tenuesForce = 0;
static int tenuesAnnoncer(void) {
    if (AUTOTEST && !tenuesForce) return 0;
    apCharger(); char j[12], k[48]; jourCourant(j, sizeof j);
    for (int s = 0; s < NSAISON; s++) { if (!apSaisonOuverte(s) || !SAISON[s].texte[0]) continue;
        int an = atoi(j); if (!strcmp(SAISON[s].etat, "auto") && strcmp(SAISON[s].du, SAISON[s].au) > 0 && strcmp(j + 5, SAISON[s].du) < 0) an--;      /* Noël commence en décembre : en janvier, c'est la même saison */
        snprintf(k, sizeof k, "mode:%.24s:%d", SAISON[s].id, an); if (aDrap(k)) continue;
        int dedans = 0; for (int i = 0; i < APN; i++) dedans |= APP[i].saison == s && APP[i].verrou && APP[i].prix > 0;
        if (!dedans) continue;
        poserDrap(k); infoBreve(SAISON[s].texte); M.infoT = 5; return 1; }
    return 0;
}
