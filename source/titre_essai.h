/* titre_essai.h — les essais de l'écran titre (titre.h) : le menu, les parties de cet appareil, les réglages ; et, avec un serveur, continuer sans lui */
#pragma once

static int teVue;
#define TE_SUITE (t0 = AT.t, teVue = 0, k++)
#define TE_CAP(nom) if (!teVue) { teVue = 1; capture(nom); break; }      /* l'image de cet écran, avant d'agir */
static void teLigne(int col, int ligne) { TI.choisi = 1; TI.col = col; TI.ligne[col] = ligne; IN.a = 1; }
static void teSauver(const char *f, const char *carte, const char *esp, int niv, double quand) {
    char t[400]; snprintf(t, sizeof t, "{\"version\":1,\"sauvee\":%.0f,\"carte\":\"%s\",\"equipe\":[{\"animone\":\"%s\",\"niveau\":%d}],\"drapeaux\":[\"badge-feuille\"]}", quand, carte, esp, niv); ecrireDonnee(f, t);
}
static void teOter(const char *f) { char s[700]; snprintf(s, sizeof s, "%s%s", DATA_DIR, f); remove(s); }
/* taper le nom t (majuscule d'abord) au clavier, puis OK : 1 = fini ; une touche par image */
static int teNom(const char *t) {
    static int i; int l = (int)strlen(t);
    if (i < l) { int k = (int)(strchr(ELU_TOUCHES, t[i] >= 'a' ? t[i] - 32 : t[i]) - ELU_TOUCHES); ELU.kr = k / 10; ELU.kc = k % 10; IN.a = 1; i++; return 0; }
    if (i++ == l) return 0;
    if (i == l + 2) { ELU.kr = 3; ELU.kc = 6; IN.a = 1; } i = 0; return 1;
}
/* étape 0 du scénario : d'une console neuve jusqu'au choix du premier Animone ; 1 = fini */
static int titreEssai(void) {
    static int k; static float t0; float t = AT.t - t0; double m = (double)time(NULL);

    switch (k) {
    case 0: if (t < 1.6f) break; TE_CAP("1-titre") verifier(ETAT == E_TITRE && TI.page == TP_MENU && TI.sel == TB_NOUVELLE && TI.logo && TI.logoL > 0, "écran titre : le logo, et « Nouvelle partie » choisi quand il n'y a pas de partie");
        TI.sel = TB_QUITTER; IN.a = 1; titreEcranMaj(0); verifier(IN.quitter, "Quitter ferme le jeu"); IN.quitter = 0; IN.a = 0;
        TI.sel = TB_JOUER; IN.b = 1; titreEcranMaj(0); verifier(TI.sel == TB_QUITTER && !IN.quitter, "B sur l'écran titre montre Quitter, sans quitter"); IN.b = 0; TI.sel = TB_REGLAGES; IN.a = 1; TE_SUITE; break;
    case 1: if (t < .5f) break; TE_CAP("1b-reglages") verifier(ETAT == E_TITRE && MN.page == PG_OPTIONS && pageLignes() == NREGLAGES, "Réglages : les options, sans celles d'une partie"); for (int i = 0; i < NREGLAGES; i++) if (REGLAGES[i] == OPT_QUALITE) MN.sel = i; IN.a = 1; TE_SUITE; break;
    case 2: if (t < .3f) break; verifier(MN.page == PG_QUALITE, "la qualité des graphismes depuis l'écran titre"); IN.b = 1; TE_SUITE; break;
    case 3: if (t < .3f) break; verifier(MN.page == PG_OPTIONS, "B revient aux réglages"); IN.b = 1; TE_SUITE; break;
    case 4: if (t < .3f) break; verifier(ETAT == E_TITRE && MN.page == PG_AUCUNE && TI.page == TP_MENU, "B revient à l'écran titre");
        teSauver("sauvegarde.json", "bourg-trefle", "braisou", 12, m - 90000); teSauver("sauvegarde-2.json", "bourg-trefle", "bulloutre", 31, m - 300); ecrireDonnee("sauvegarde-3.json", "{ abîmé"); 
        teSauver("enligne-abc.json", "bourg-trefle", "trefflin", 24, m - 40); ecrireDonnee("enligne.json", "{\"id\":\"abc\",\"jeton\":\"x\",\"nom\":\"Steve\",\"envoyees\":{}}"); titreEntrer(); IN.a = 1; TE_SUITE; break;
    case 5: if (t < .8f) break; TE_CAP("1c-jouer"); verifier(TI.page == TP_JOUER && TI.nloc == 3 && TI.loc[0].niv == 12 && TI.loc[1].badges == 1 && TI.loc[1].lieu[0] && TI.loc[2].illisible, "Jouer : les trois parties de cet appareil, une est abîmée");
        verifier(TI.serveur == SV_ABSENT && TI.nenl == 1 && TI.enl[0].attente && TI.col == 0, "sans serveur, la copie de la partie en ligne, la plus récente, est choisie"); teLigne(1, 2); TE_SUITE; break;
    case 6: if (t < .2f) break; verifier(ETAT == E_TITRE && TI.msgT > 0, "une partie abîmée ne s'ouvre pas"); teLigne(1, 1); TE_SUITE; break;
    case 7: if (t < .3f) break; verifier(ETAT == E_MONDE && P.n == 1 && P.equipe[0].niv == 31 && !strcmp(PARTIE_FICHIER, "sauvegarde-2.json") && !EN_LIGNE, "la partie 2 s'ouvre"); P.argent = 77; sauvegarder(); { char *s = lireDonnee("sauvegarde.json"); PartieC p; partieResume(s, &p); verifier(p.niv == 12, "les autres parties ne changent pas"); free(s); }
        M.nlignes = 0; titreEntrer(); titreJouer(); TI.choisi = 1; TI.col = 1; TI.ligne[1] = 1; IN.y = 1; TE_SUITE; k = 20; break;
    case 20: k = 21; t0 = AT.t; break;
    case 21: if (t < .5f) break; TE_CAP("1h-partie"); verifier(TI.page == TP_PARTIE && TI.place == 0, "Y : ce qu'on peut faire d'une partie de cet appareil"); TI.place = 2; IN.a = 1; TE_SUITE; break;
    case 22: if (t < .2f) break; verifier(TI.page == TP_PARTIE && ETAT == E_TITRE && TI.msgT > 0, "l'envoyer demande le serveur"); TI.place = 1; IN.a = 1; TE_SUITE; break;
    case 23: if (t < .2f) break; verifier(ETAT == E_ENLIGNE && ELU.but == ELB_NOM, "changer son nom : le clavier"); TE_SUITE; break;
    case 24: if (teNom("Vacances")) TE_SUITE; break;
    case 25: if (t < .3f) break; verifier(TI.page == TP_PARTIE && !strcmp(TI.loc[1].nom, "Vacances") && TI.loc[1].niv == 31, "la partie 2 s'appelle Vacances, le reste n'a pas changé"); TI.place = 0; IN.a = 1; TE_SUITE; break;
    case 26: if (t < .3f) break; verifier(ETAT == E_MONDE && P.argent == 77, "Jouer ouvre la partie nommée"); sauvegarder(); M.nlignes = 0; locauxLire(); verifier(!strcmp(TI.loc[1].nom, "Vacances"), "son nom reste après une sauvegarde");
        titreEntrer(); titreJouer(); teLigne(0, 0); TE_SUITE; k = 8; break;
    case 8: if (t < .3f) break; verifier(ETAT == E_MONDE && !EN_LIGNE && P.equipe[0].niv == 24 && !strcmp(PARTIE_FICHIER, "enligne-abc.json"), "sans serveur, la partie en ligne continue sur sa copie"); M.nlignes = 0; titreEntrer(); TI.sel = TB_NOUVELLE; IN.a = 1; TE_SUITE; break;
    case 9: if (t < .8f) break; TE_CAP("1d-nouvelle") verifier(TI.page == TP_NOUVELLE, "Nouvelle partie : en ligne ou sur cet appareil"); TI.place = 1; IN.a = 1; TE_SUITE; break;
    case 10: if (t < .5f) break; TE_CAP("1e-place") verifier(TI.page == TP_PLACE && !TI.confirme, "plus de place : quelle partie remplacer ?"); TI.place = 2; IN.a = 1; TE_SUITE; break;
    case 11: if (t < .3f) break; TE_CAP("1f-remplacer") verifier(TI.confirme && !TI.oui, "on demande avant de remplacer"); IN.b = 1; TE_SUITE; break;
    case 12: if (t < .2f) break; verifier(TI.page == TP_PLACE && !TI.confirme, "B : on ne remplace rien");
        memset(TI.conf, 0, sizeof TI.conf); snprintf(EL.nom, sizeof EL.nom, "Steve"); CONF.nas = lireDonnee("sauvegarde.json"); CONF.ici = lireDonnee("enligne-abc.json"); titreConflit(); TE_SUITE; break;
    case 13: if (t < .6f) break; TE_CAP("1g-deux-versions") verifier(TI.page == TP_CONFLIT && TI.place == 1, "deux versions : la plus récente est proposée"); IN.b = 1; TE_SUITE; break;
    case 14: if (t < .2f) break; verifier(TI.page == TP_JOUER && !CONF.nas, "B : on ne choisit pas encore");
        teOter("sauvegarde.json"); teOter("sauvegarde-2.json"); teOter("sauvegarde-3.json"); teOter("enligne-abc.json"); teOter("enligne.json"); EL.nom[0] = EL.id[0] = EL.jeton[0] = 0; memset(&P, 0, sizeof P); titreEntrer(); IN.a = 1; TE_SUITE; break;
    case 15: if (t < .3f) break; TI.place = 1; IN.a = 1; TE_SUITE; break;
    case 16: if (t < .4f) break; TE_CAP("1i-nom"); verifier(ETAT == E_ENLIGNE && ELU.but == ELB_ICI && !ELU.nom[0], "une nouvelle partie ici : son nom (vide : Partie 1)"); ELU.kr = 3; ELU.kc = 6; IN.a = 1; TE_SUITE; return 1;
    }
    return 0;
}
/* scénario « enligne » : la partie de Sam sans le serveur, puis le serveur revient ; 1 = fini (retour à l'écran titre, 4321 pièces des deux côtés) */
static int titreEssaiSansNas(void) {
    static char ad[sizeof NAS.adresse]; static int k;
    switch (k) {
    case 0: serveurAttendre(); snprintf(ad, sizeof ad, "%s", NAS.adresse); snprintf(NAS.adresse, sizeof NAS.adresse, "http://127.0.0.1:9"); titreEntrer(); titreJouer(); serveurAttendre(); verifier(TI.serveur == SV_ABSENT && TI.nenl == 1 && !strcmp(TI.enl[0].nom, "Sam") && !TI.enl[0].attente, "le serveur ne répond plus : la partie de Sam est toujours là"); teLigne(0, 0); k++; break;
    case 1: if (AT.t < .5f) break; TE_CAP("74b-sans-serveur") verifier(ETAT == E_MONDE && !EN_LIGNE && P.argent == 4321, "Sam joue sans le serveur"); M.nlignes = 0; SDL_Delay(1100); P.argent = 5000; sauvegarder(); titreEntrer(); titreJouer(); serveurAttendre(); verifier(TI.enl[0].attente, "elle attend d'être envoyée");
        snprintf(NAS.adresse, sizeof NAS.adresse, "%s", ad); titreEntrer(); titreJouer(); serveurAttendre(); verifier(TI.serveur == SV_OK && TI.nenl == 3, "le serveur est revenu"); teLigne(0, 0); AT.t = teVue = 0; k++; break;
    case 2: if (AT.t < .6f) break; TE_CAP("74c-deux-versions") verifier(TI.page == TP_CONFLIT && TI.place == 1, "on demande quelle version garder"); IN.a = 1; AT.t = teVue = 0; k++; break;
    case 3: if (AT.t < .5f) break; verifier(ETAT == E_MONDE && EN_LIGNE && P.argent == 5000, "la version de la console continue en ligne"); M.nlignes = 0; P.argent = 4321; SDL_Delay(1100); sauvegarder(); enligneQuitter(); titreEntrer(); titreJouer(); serveurAttendre(); verifier(!TI.enl[0].attente, "elle est envoyée au serveur"); teLigne(0, 0); AT.t = teVue = 0; k++; break;
    case 4: if (AT.t < .5f) break; verifier(ETAT == E_MONDE && EN_LIGNE && P.argent == 4321, "ensuite elle s'ouvre sans rien demander"); M.nlignes = 0; teOter("enligne.json"); titreEntrer(); teOter("enligne.json"); memset(&P, 0, sizeof P); titreJouer(); serveurAttendre(); k = 0; return 1;
    }
    return 0;
}
/* au doigt : les quatre boutons, Jouer, Retour, une nouvelle partie ici ; 1 = fini */
static void attTap(float x, float y);
static int titreEssaiDoigt(void) {
    static int k; static float t0; float t = AT.t - t0, x, y, w, h;
#define TE_TAP attTap(SXv(x + w / 2), SYv(y + h / 2))
    switch (k) {
    case 0: if (t < 1) break; TE_CAP("90-tactile-titre") menuRect(TB_REGLAGES, &x, &y, &w, &h); TE_TAP; TE_SUITE; break;
    case 1: if (t < .3f) break; verifier(MN.page == PG_OPTIONS, "au doigt : Réglages"); { float rx, ry, rw, rh; retourZone(&rx, &ry, &rw, &rh); attTap(rx + rw / 2, ry + rh / 2); } TE_SUITE; break;
    case 2: if (t < .3f) break; verifier(MN.page == PG_AUCUNE, "au doigt : Retour ferme les réglages"); teSauver("sauvegarde.json", "bourg-trefle", "braisou", 12, (double)time(NULL)); menuRect(TB_JOUER, &x, &y, &w, &h); TE_TAP; TE_SUITE; break;
    case 3: if (t < .7f) break; TE_CAP("90b-tactile-jouer") verifier(TI.page == TP_JOUER, "au doigt : Jouer"); plusRect(0, &x, &y, &w, &h); TE_TAP; TE_SUITE; k = 10; break;
    case 10: if (t < .5f) break; TE_CAP("90e-tactile-partie"); verifier(TI.page == TP_PARTIE, "au doigt : l'engrenage ouvre la page de la partie"); teOter("sauvegarde.json"); retourTitre(&x, &y, &w, &h); TE_TAP; TE_SUITE; break;
    case 11: if (t < .3f) break; verifier(TI.page == TP_JOUER, "au doigt : Retour revient à Jouer"); locauxLire(); TE_SUITE; k = 3; retourTitre(&x, &y, &w, &h); TE_TAP; TE_SUITE; break;
    case 4: if (t < .3f) break; verifier(TI.page == TP_MENU, "au doigt : Retour"); menuRect(TB_NOUVELLE, &x, &y, &w, &h); TE_TAP; TE_SUITE; break;
    case 5: if (t < .6f) break; TE_CAP("90c-tactile-nouvelle") verifier(TI.page == TP_NOUVELLE, "au doigt : Nouvelle partie"); grandeRect(1, &x, &y, &w, &h); TE_TAP; TE_SUITE; break;
    case 6: if (t < .5f) break; TE_CAP("90d-tactile-nom"); verifier(ETAT == E_ENLIGNE && ELU.but == ELB_ICI, "au doigt : le nom de la partie"); eluClavierZone(3, 6, &x, &y, &w, &h); attTap(x + w / 2, y + h / 2); TE_SUITE; break;
    case 7: if (t < .5f) break; verifier(ETAT == E_CHOIX, "au doigt : une partie sur cet appareil"); return 1;
    }
    return 0;
}
/* scénario « enligne », à la fin : une partie de cet appareil envoyée sur le serveur ; 1 = fini */
static int titreEssaiEnvoi(void) {
    static int k;
    switch (k) {
    case 0: teSauver("sauvegarde.json", "bourg-trefle", "bulloutre", 17, (double)time(NULL)); titreEntrer(); titreJouer(); serveurAttendre(); TI.choisi = 1; TI.col = 1; TI.ligne[1] = 0; IN.y = 1; AT.t = 0; k++; break;
    case 1: if (AT.t < .5f) break; TE_CAP("74d-envoyer"); verifier(TI.page == TP_PARTIE && TI.serveur == SV_OK, "la page de la partie d'ici, avec le serveur"); TI.place = 2; IN.a = 1; AT.t = teVue = 0; k++; break;
    case 2: if (AT.t < .3f) break; verifier(ETAT == E_ENLIGNE && ELU.but == ELB_ENVOI, "l'envoyer : le nom en ligne"); k++; break;
    case 3: if (teNom("Vic")) { AT.t = 0; k++; ATL.k = 0; } break;
    case 4: if (AT.t < .2f) break; if (atlCode("4321")) { AT.t = 0; k++; } break;
    case 5: if (AT.t < 1.5f) break; { verifier(ETAT == E_MONDE && EN_LIGNE && P.n == 1 && P.equipe[0].niv == 17 && !strcmp(EL.nom, "Vic"), "la partie d'ici continue en ligne"); enligneQuitter();
        cJSON *r = elDemande("reprendre", NULL, 1), *e = cJSON_GetArrayItem(cJSON_GetObjectItem(cJSON_GetObjectItem(r, "partie"), "equipe"), 0); verifier(jnum(e, "niveau", 0) == 17, "elle est sur le serveur"); cJSON_Delete(r);
        locauxLire(); verifier(TI.nloc == 1 && TI.loc[0].niv == 17, "celle d'ici reste sur l'appareil"); k = 0; return 1; }
    }
    return 0;
}
