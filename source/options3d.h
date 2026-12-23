/* options3d.h — les pages des options qui ont besoin de la saisie d'ecran2d.h : touches de la manette, adresse du NAS (comme Animone 2D) */
#pragma once

/* ---------------------------------------------------------------- les touches de la manette (Options → Touches de la manette, comme Animone 2D) */
static void touchesPageMaj(int retour) {
    if (toucheAttend >= 0) {          /* on attend le nouveau bouton (entrees.h ne fait rien d'autre de ce bouton) */
        if (toucheVue >= 0) { toucheChoisir(toucheAttend, toucheVue); toucheAttend = -1; toucheVue = -1; optionsSauver(); }
        else if (IN.tap || IN.b) toucheAttend = -1;
        return;
    }
    if (retour) { pageOuvrir(PG_OPTIONS); MN.sel = OPT_TOUCHES; return; }
    if (!IN.a) return;
    if (MN.sel < ACT_N) { toucheAttend = MN.sel; toucheVue = -1; }
    else { for (int k = 0; k < ACT_N; k++) touches[k] = ACT_DEFAUT[k]; optionsSauver(); snprintf(MN.msg, sizeof MN.msg, "Les touches de départ sont remises."); MN.msgT = 2.5f; }
}
static void touchesPageDessiner(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx;
    cadre("Touches de la manette");
    for (int k = MN.premier; k <= ACT_N && k < MN.premier + LIGNES_VUES; k++) {      /* (la liste défile) */
        if (k == ACT_N) { ligneListe(k - MN.premier, MN.sel == k, "Remettre les touches de départ", ""); continue; }
        char b[48]; snprintf(b, sizeof b, "%s%s", toucheAttend == k ? "appuie sur un bouton…" : BT_NOM[touches[k]], touches[k] != ACT_DEFAUT[k] && toucheAttend != k ? " *" : "");
        ligneListe(k - MN.premier, MN.sel == k, ACT_NOM[k], b);
    }
    texteBloc(toucheAttend >= 0 ? "Appuie sur le nouveau bouton de cette action (B ou un toucher : annuler)."
              : "A : changer le bouton de l'action choisie. « + » ouvre toujours le menu et « - » montre les mesures ; L et R tenus tournent la caméra, ZR la remet derrière toi.",
              dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1));
    aide(toucheAttend >= 0 ? "Appuie sur un bouton" : "A : changer    B : retour");
}

/* ---------------------------------------------------------------- l'adresse du NAS (Options → Adresse du NAS) : écrite dans <données>/serveur.txt */
static void nasSaisieOuvrir(void) { saisieStart("Adresse du NAS (ex. http://192.168.1.169:8886)", NAS.adresse, 200); pageOuvrir(PG_NAS); }
static void nasPageMaj(int retour) {
    int r = SAI.fini;
    if (!r) {
        size_t l = strlen(SAI.buf);
        for (int i = 0; i < IN.ntexte; i++) { unsigned char c = (unsigned char)IN.texte[i]; if (c > ' ' && l < (size_t)SAI.cap) { SAI.buf[l++] = (char)c; SAI.buf[l] = 0; } }
        if (IN.effacer && l > 0) SAI.buf[--l] = 0;
        if (IN.a) r = 1; else if (IN.b || retour) r = -1;
    }
    if (!r) return;
    saisieFin();
    if (r > 0) {
        char t[260]; t[0] = 0;
        if (SAI.buf[0]) snprintf(t, sizeof t, "%s%s", strstr(SAI.buf, "://") ? "" : "http://", SAI.buf);
        ecrireDonnee("serveur.txt", t); nasAdresse();
        snprintf(MN.msg, sizeof MN.msg, "Adresse enregistrée : %s. Relance le jeu pour prendre le contenu de ce NAS.", NAS.adresse[0] ? NAS.adresse : "aucune"); MN.msgT = 4;
    }
    pageOuvrir(PG_OPTIONS); MN.sel = OPT_NAS;
}
static void nasPageDessiner(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    cadre("Adresse du NAS");
    char b[300]; snprintf(b, sizeof b, "%s%s", SAI.buf, ((SDL_GetTicks() / 500) & 1) ? "_" : "");
    texte(b, lx, ly + 20 * ECH, 30 * ECH, C4(0x2f4030, 1));
    texteBloc("Tape l'adresse du serveur d'Animone 3D (le port 8886 du NAS). Vide : l'adresse par défaut, http://192.168.1.169:8886.",
              lx, ly + (TACTILE ? 220 : 90) * ECH, ECR_L - 2 * lx, 21 * ECH, C4(0x6c7f5f, 1));
    aide("Entrée : enregistrer    Échap : annuler");
}
