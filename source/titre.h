/* titre.h — l'écran titre (steve, 2026-12-26 : « refait un beau titre ») : le logo (contenu/titre/logo.png, dessiné par tools/logo_titre.js), le village
   vivant derrière avec le héros et les trois premiers Animones, et quatre boutons : Jouer, Nouvelle partie, Réglages, Quitter.
   - Jouer : deux colonnes, les parties du serveur (icône du serveur) et celles de cet appareil (icône de la Switch, du téléphone ou de l'ordinateur) ;
     la liste du serveur arrive dans un fil : l'écran ne se fige pas quand il ne répond pas. Sans serveur, on continue la partie en ligne de cette
     console sur sa copie (eluSansNas, en_ligne.h) ; quand il revient, TP_CONFLIT demande quelle version garder.
   - TP_PARTIE (Y ou le bouton à l'engrenage d'une partie de cet appareil) : jouer, changer son nom, l'envoyer sur le serveur (eluEnvoyer).
   - Nouvelle partie : en ligne ou ici ; NLOCAL parties par appareil (sauvegarde.json, sauvegarde-2.json, sauvegarde-3.json), sinon TP_PLACE en remplace une.
   - Réglages : les options du jeu sans celles d'une partie (REGLAGES, menus.h).
   Inclus par ecrans.h ; l'état E_TITRE, TI.page dit quel écran. */
#pragma once

enum { TP_MENU, TP_JOUER, TP_NOUVELLE, TP_PLACE, TP_CONFLIT, TP_PARTIE };
enum { TB_JOUER, TB_NOUVELLE, TB_REGLAGES, TB_QUITTER, TB_N };
enum { SV_CHERCHE, SV_OK, SV_ABSENT };                /* le serveur : on lui demande, il a répondu, il ne répond pas */
#define NLOCAL 3
#define NENLIGNE 200
#define TI_VUES 4                                     /* les cartes visibles d'une colonne */
typedef struct {
    char nom[32], id[12], lieu[48]; int fichier;      /* fichier : le numéro de la partie de cet appareil */
    int esp[3], nesp, niv, badges, commencee, illisible;
    int cadenas, attente;                             /* demande son code ; jouée sans le serveur, pas encore envoyée */
    double quand;
} PartieC;
static struct {
    int page, sel, col, ligne[2], haut[2], place, confirme, oui; float t;
    PartieC enl[NENLIGNE], loc[NLOCAL]; int nenl, nloc;
    int serveur, choisi; SDL_Thread *fil; SDL_atomic_t fini; cJSON *rep, *liste;      /* liste : la dernière réponse du serveur */
    char msg[160]; float msgT;
    GLuint logo; int logoL, logoH; int modele; Lecteur lect[3]; float salue; PartieC conf[2];
} TI;

/* ---------------------------------------------------------------- l'appareil */
static const char *appareil(int quoi) {               /* 0 : l'icône, 1 : « Sur cette Switch », 2 : « cette Switch » */
    static const char *A[3][3] = {{"switch", "Sur cette Switch", "cette Switch"}, {"telephone", "Sur ce téléphone", "ce téléphone"}, {"ordinateur", "Sur cet ordinateur", "cet ordinateur"}};
#ifdef __SWITCH__
    int k = 0;
#elif defined(__ANDROID__)
    int k = 1;
#else
    const char *e = getenv("ANIMONE3D_APPAREIL"); int k = e && !strcmp(e, "switch") ? 0 : e && !strcmp(e, "telephone") ? 1 : 2;      /* (pour regarder les autres) */
#endif
    return A[k][quoi];
}

/* ---------------------------------------------------------------- les parties */
static void localFichier(char *b, size_t n, int k) { if (k) snprintf(b, n, "sauvegarde-%d.json", k + 1); else snprintf(b, n, "sauvegarde.json"); }
static void lieuNom(const char *carte, char *b, size_t n) {
    b[0] = 0; int nc = nbVoyages(); for (int i = 0; i < nc; i++) { cJSON *c = cJSON_GetArrayItem(MN.cartes, i); if (!strcmp(jstr(c, "id", ""), carte)) snprintf(b, n, "%s", jstr(c, "nom", "")); }
}
/* ce que dit une sauvegarde : l'équipe, le lieu, les badges, quand ; 0 : illisible */
static int partieResume(const char *t, PartieC *p) {
    cJSON *j = t ? cJSON_Parse(t) : NULL, *o; p->nesp = p->niv = p->badges = p->commencee = 0; p->lieu[0] = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "equipe")) { int e = espIdx(jstr(o, "animone", "")); if (e >= 0 && p->nesp < 3) { if (!p->nesp) p->niv = (int)jnum(o, "niveau", 0); p->esp[p->nesp++] = e; } }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "drapeaux")) if (cJSON_IsString(o) && !strncmp(o->valuestring, "badge-", 6)) p->badges++;
    if (j) lieuNom(jstr(j, "carte", ""), p->lieu, sizeof p->lieu);
    if (jstr(j, "nomPartie", "")[0]) snprintf(p->nom, sizeof p->nom, "%s", jstr(j, "nomPartie", ""));
    p->quand = jnum(j, "sauvee", 0); p->commencee = p->nesp > 0; cJSON_Delete(j); return p->commencee;
}
static void locauxLire(void) {
    TI.nloc = 0;
    for (int k = 0; k < NLOCAL; k++) { char f[40]; localFichier(f, sizeof f, k); char *t = lireDonnee(f); if (!t) continue;
        PartieC *p = &TI.loc[TI.nloc++]; memset(p, 0, sizeof *p); p->fichier = k; snprintf(p->nom, sizeof p->nom, "Partie %d", k + 1); p->illisible = !partieResume(t, p); free(t); }
}
static int localLibre(void) { int pris = 0; for (int i = 0; i < TI.nloc; i++) pris |= 1 << TI.loc[i].fichier; for (int k = 0; k < NLOCAL; k++) if (!(pris >> k & 1)) return k; return -1; }

/* ---- la liste du serveur, dans un fil ---- */
static int tiFil(void *u) { (void)u; TI.rep = elDemandeTexte("parties", "{}", 5); SDL_AtomicSet(&TI.fini, 1); return 0; }
static void serveurDemander(void) {
    if (TI.fil) return;
    if (!NAS.adresse[0]) nasAdresse();
    if (!NAS.adresse[0]) { TI.serveur = SV_ABSENT; return; }
    SDL_AtomicSet(&TI.fini, 0); TI.rep = NULL; if (TI.serveur != SV_OK) TI.serveur = SV_CHERCHE;
    TI.fil = SDL_CreateThread(tiFil, "parties", NULL); if (!TI.fil) TI.serveur = SV_ABSENT;
}
/* les parties en ligne : celle de cette console d'abord (elle s'ouvre sans son code), puis les autres ; rep = NULL : seulement la copie */
static void enligneLister(cJSON *rep) {
    char *t = lireDonnee("enligne.json"); cJSON *moi = t ? cJSON_Parse(t) : NULL, *l = cJSON_GetObjectItem(rep, "parties"), *o; free(t);
    const char *mid = jstr(moi, "jeton", "")[0] ? jstr(moi, "id", "") : ""; TI.nenl = 0;
    if (mid[0]) {
        PartieC *p = &TI.enl[0]; memset(p, 0, sizeof *p); snprintf(p->id, sizeof p->id, "%s", mid); snprintf(p->nom, sizeof p->nom, "%s", jstr(moi, "nom", "?"));
        char *c = elCopieLire(mid); int lue = partieResume(c, p); free(c); double envoyee = jnum(cJSON_GetObjectItem(moi, "envoyees"), mid, 0);
        p->attente = lue && p->quand > 0 && p->quand != envoyee; int la = 0;
        cJSON_ArrayForEach(o, l) if (!strcmp(jstr(o, "id", ""), mid)) la = 1;
        if (rep ? la : lue) TI.nenl = 1;
    }
    cJSON_ArrayForEach(o, l) {
        int k = !strcmp(jstr(o, "id", ""), mid) && TI.nenl ? 0 : TI.nenl; if (k >= NENLIGNE) break;
        PartieC *p = &TI.enl[k]; if (k) { memset(p, 0, sizeof *p); TI.nenl = k + 1; p->cadenas = 1; } else if (!TI.nenl) { memset(p, 0, sizeof *p); TI.nenl = 1; p->cadenas = 1; } else if (p->attente) continue;
        snprintf(p->id, sizeof p->id, "%s", jstr(o, "id", "")); snprintf(p->nom, sizeof p->nom, "%s", jstr(o, "nom", "?"));
        int e = espIdx(jstr(o, "animone", "")); if (!p->cadenas && p->nesp && p->esp[0] == e) {} else { p->nesp = e >= 0; p->esp[0] = e; }
        p->niv = (int)jnum(o, "niveau", 0); p->badges = (int)jnum(o, "badges", 0); p->commencee = e >= 0; p->quand = jnum(o, "vu", 0);
        if (jstr(o, "carte", "")[0]) lieuNom(jstr(o, "carte", ""), p->lieu, sizeof p->lieu);
    }
    cJSON_Delete(moi);
}
static int colLignes(int c);
/* au départ, la partie la plus récente de cet appareil ou de ce joueur est choisie : A, A et on joue */
static void jouerChoisir(void) {
    double q = -1; TI.ligne[0] = TI.ligne[1] = TI.haut[0] = TI.haut[1] = 0; TI.col = 0;
    if (TI.nenl && !TI.enl[0].cadenas) q = TI.enl[0].quand; else if (TI.nloc || TI.serveur == SV_ABSENT) TI.col = 1;
    for (int i = 0; i < TI.nloc; i++) if (TI.loc[i].quand > q) { q = TI.loc[i].quand; TI.col = 1; TI.ligne[1] = i; }
}
static void serveurMaj(void) {
    if (!TI.fil || !SDL_AtomicGet(&TI.fini)) return;
    SDL_WaitThread(TI.fil, NULL); TI.fil = NULL; cJSON *r = TI.rep; TI.rep = NULL;
    int ok = cJSON_IsArray(cJSON_GetObjectItem(r, "parties")); TI.serveur = ok ? SV_OK : SV_ABSENT; cJSON_Delete(TI.liste); TI.liste = ok ? r : NULL; if (!ok) cJSON_Delete(r); enligneLister(TI.liste);
    if (!TI.choisi) jouerChoisir();                   /* (rien n'a encore été touché) */
    for (int c = 0; c < 2; c++) if (TI.ligne[c] >= colLignes(c)) TI.ligne[c] = colLignes(c) - 1;
}
/* en quittant le jeu : la demande en route se finit avant de fermer le réseau */
static void titreFermer(void) { if (TI.fil) { SDL_WaitThread(TI.fil, NULL); TI.fil = NULL; cJSON_Delete(TI.rep); TI.rep = NULL; } }
static void serveurAttendre(void) { while (TI.fil && !SDL_AtomicGet(&TI.fini)) SDL_Delay(5); serveurMaj(); }      /* (les tests) */

/* ---------------------------------------------------------------- passer d'un écran à l'autre */
static void titrePage(int p) { TI.page = p; TI.t = TI.msgT = 0; TI.confirme = 0; ETAT = E_TITRE; }
static void titreMsg(const char *m) { snprintf(TI.msg, sizeof TI.msg, "%s", m); TI.msgT = 3; }
static void titreJouer(void) { locauxLire(); TI.choisi = 0; enligneLister(TI.serveur == SV_OK ? TI.liste : NULL); serveurDemander(); jouerChoisir(); titrePage(TP_JOUER); }
static void titreRetour(void) { if (ELU.but == ELB_NOM || ELU.but == ELB_ENVOI) titrePage(TP_PARTIE); else if (ELU.creer || ELU.but == ELB_ICI) titrePage(TP_NOUVELLE); else titrePage(TP_JOUER); }      /* B dans le nom ou le code */
static void titreConflit(void) { memset(TI.conf, 0, sizeof TI.conf); partieResume(CONF.nas, &TI.conf[0]); partieResume(CONF.ici, &TI.conf[1]); TI.place = TI.conf[1].quand > TI.conf[0].quand; titrePage(TP_CONFLIT); }
static void localNommer(int but, int k, const char *nom) { eluNomOuvrir(); ELU.but = but; ELU.creer = but == ELB_ENVOI; ELU.fichier = k; snprintf(ELU.nom, 13, "%s", nom); if (nom[0]) { ELU.kr = 3; ELU.kc = 6; } }      /* (un nom déjà là : le curseur sur OK) */
static void localNouvelle(int k) { localNommer(ELB_ICI, k, ""); }
/* OK sur le clavier du nom d'une partie de cet appareil */
static void titreNomFini(void) {
    char f[40]; localFichier(f, sizeof f, ELU.fichier);
    if (ELU.but == ELB_ICI) { snprintf(PARTIE_FICHIER, sizeof PARTIE_FICHIER, "%s", f); snprintf(PARTIE_NOM, sizeof PARTIE_NOM, "%s", ELU.nom); nouvellePartie(); return; }
    char *t = lireDonnee(f); cJSON *j = t ? cJSON_Parse(t) : NULL; free(t);
    if (j) { cJSON_DeleteItemFromObject(j, "nomPartie"); if (ELU.nom[0]) cJSON_AddStringToObject(j, "nomPartie", ELU.nom); t = cJSON_PrintUnformatted(j); if (t) ecrireDonnee(f, t); free(t); cJSON_Delete(j); }
    locauxLire(); titrePage(TP_PARTIE);
}
static const char *localNom(int i) { char d[16]; snprintf(d, sizeof d, "Partie %d", TI.loc[i].fichier + 1); return strcmp(d, TI.loc[i].nom) ? TI.loc[i].nom : ""; }      /* vide : pas encore nommée */
static void nouvelleIci(void) { locauxLire(); int k = localLibre(); if (k >= 0) localNouvelle(k); else { TI.place = 0; titrePage(TP_PLACE); } }
static void nouvelleEnLigne(void) { if (TI.serveur == SV_ABSENT) { titreMsg("Le serveur ne répond pas : commence sur cet appareil, ou réessaie."); serveurDemander(); } else eluNomOuvrir(); }
static void localContinuer(int i) {
    localFichier(PARTIE_FICHIER, sizeof PARTIE_FICHIER, TI.loc[i].fichier);
    if (TI.loc[i].illisible || !charger()) { titreMsg("Cette partie ne s'ouvre pas : son fichier est abîmé."); return; }
    continuerMonde();
}

/* ---------------------------------------------------------------- les places, sur la toile (W x 720) */
static float tiEntre(float t, float d) { t = clampf((t - d) / .38f, 0, 1); float u = t - 1; return 1 + 2.2f * u * u * u + 1.2f * u * u; }      /* arrive, dépasse un peu, se pose */
static void menuRect(int i, float *x, float *y, float *w, float *h) { *w = 372; *h = i ? 70 : 84; *x = 84; *y = i ? 384 + i * 82 : 366; }
static void colRect(int c, float *x, float *y, float *w, float *h) { float m = fmaxf(36, (W - 1500) / 2.f); *w = (W - 2 * m - 28) / 2; *x = m + c * (*w + 28); *y = 92; *h = 566; }
static void carteRect(int c, int k, float *x, float *y, float *w, float *h) { float q; colRect(c, x, y, w, &q); *x += 22; *w -= 44; *y += 104 + k * 111; *h = 98; }
static void grandeRect(int c, float *x, float *y, float *w, float *h) { *w = 440; *h = 420; *x = W / 2.f + (c ? 20 : -460); *y = 138; }
static void placeRect(int i, float *x, float *y, float *w, float *h) { *w = 700; *h = 98; *x = (W - 700) / 2.f; *y = 220 + i * 116; }
static void ouiRect(int i, float *x, float *y, float *w, float *h) { *w = 280; *h = 66; *x = W / 2.f + (i ? 14 : -294); *y = 416; }
static void retourTitre(float *x, float *y, float *w, float *h) { *x = 40; *y = 18; *w = 170; *h = 56; }
static void actionRect(int i, float *x, float *y, float *w, float *h) { *w = 560; *h = 76; *x = (W - 560) / 2.f; *y = 292 + i * 92; }
/* au doigt : le bouton à l'engrenage d'une partie de cet appareil, au bout de sa carte */
static void plusRect(int k, float *x, float *y, float *w, float *h) { float cw; carteRect(1, k, x, y, &cw, h); *x += cw - 74; *y += 14; *w = 60; *h = 68; }
#define TI_TAP(f, i) (f(i, &x, &y, &w, &h), tapIn(x, y, w, h))
/* les lignes d'une colonne : les parties, puis « Nouvelle partie » (ou « Réessayer » sans serveur) */
static int colLignes(int c) { return c ? TI.nloc + (TI.nloc < NLOCAL) : TI.nenl + (TI.serveur != SV_CHERCHE || !TI.nenl); }

/* ---------------------------------------------------------------- les commandes */
static void partieOuvrir(int i) { if (TI.loc[i].illisible) { titreMsg("Cette partie ne s'ouvre pas : son fichier est abîmé."); return; } TI.ligne[1] = i; TI.place = 0; titrePage(TP_PARTIE); }
static void jouerAgir(int c, int i) {
    if (c) { if (i < TI.nloc) localContinuer(i); else nouvelleIci(); return; }
    if (i >= TI.nenl) { if (TI.serveur == SV_OK) eluNomOuvrir(); else if (TI.serveur == SV_ABSENT) { TI.serveur = SV_CHERCHE; serveurDemander(); } return; }
    PartieC *p = &TI.enl[i];
    if (p->cadenas) { eluCodeOuvrir(p->id, p->nom); return; }
    if (TI.serveur == SV_OK) { if (!eluReprendre()) { if (!strcmp(ELU.msg, "Le serveur ne répond pas.") || !ELU.msg[0]) { TI.serveur = SV_ABSENT; enligneLister(NULL); TI.ligne[0] = 0; titreMsg("Le serveur ne répond plus : tu peux continuer sans lui."); } else eluCodeOuvrir(p->id, p->nom); } return; }
    if (TI.serveur == SV_CHERCHE) { titreMsg("On cherche encore le serveur…"); return; }
    if (!eluSansNas()) titreMsg("Il n'y a pas de copie de cette partie ici : il faut le serveur.");
}
static void jouerMaj(void) {
    float x, y, w, h; int touche = 0;
    if (IN.haut || IN.bas || IN.gauche || IN.droite || IN.tap) TI.choisi = 1;
    if (IN.gauche) TI.col = 0;
    if (IN.droite) TI.col = 1;
    int c = TI.col, n = colLignes(c); if (n < 1) n = 1;
    if (IN.haut) TI.ligne[c] = (TI.ligne[c] + n - 1) % n;
    if (IN.bas) TI.ligne[c] = (TI.ligne[c] + 1) % n;
    if (IN.y && c && TI.ligne[1] < TI.nloc) { partieOuvrir(TI.ligne[1]); return; }
    if (TACTILE) for (int k = 0; k < TI_VUES && TI.haut[1] + k < TI.nloc; k++) if (TI_TAP(plusRect, k)) { partieOuvrir(TI.haut[1] + k); return; }
    if (IN.y) { TI.serveur = SV_CHERCHE; serveurDemander(); locauxLire(); }
    { int d = TACTILE ? glisseLignes(111 * K2) : 0; if (d) { int q = DIN.hx > W / 2.f, m = colLignes(q) - TI_VUES; if (m < 0) m = 0; TI.haut[q] = (int)clampf((float)(TI.haut[q] - d), 0, (float)m); TI.ligne[q] = (int)clampf((float)TI.ligne[q], (float)TI.haut[q], (float)(TI.haut[q] + TI_VUES - 1)); } }
    for (int q = 0; q < 2; q++) { if (TI.ligne[q] < TI.haut[q]) TI.haut[q] = TI.ligne[q]; if (TI.ligne[q] >= TI.haut[q] + TI_VUES) TI.haut[q] = TI.ligne[q] - TI_VUES + 1;
        for (int k = 0; k < TI_VUES && TI.haut[q] + k < colLignes(q); k++) { carteRect(q, k, &x, &y, &w, &h); if (tapIn(x, y, w, h)) { TI.col = c = q; TI.ligne[q] = TI.haut[q] + k; touche = 1; } } }
    if (IN.a || touche) jouerAgir(c, TI.ligne[c]);
}
static void titreEcranMaj(float dt) {
    e2Toile(); e2Entrees(); gTime += dt; TI.t += dt; if (TI.msgT > 0) TI.msgT -= dt;
    serveurMaj(); float x, y, w, h;
    if (MN.page) { menusMaj(dt); if (SAISON_RELIRE) { SAISON_RELIRE = 0; carteCharger("bourg-trefle"); } return; }      /* Réglages */
    int retour = IN.b; if (TACTILE && TI.page != TP_MENU) { retourTitre(&x, &y, &w, &h); if (tapIn(x, y, w, h)) { retour = 1; IN.tap = DIN.tap = 0; } }
    switch (TI.page) {
    case TP_MENU: {
        if (IN.haut) TI.sel = (TI.sel + TB_N - 1) % TB_N;
        if (IN.bas) TI.sel = (TI.sel + 1) % TB_N;
        if (retour) TI.sel = TB_QUITTER;
        for (int i = 0; i < TB_N; i++) if (TI_TAP(menuRect, i)) { TI.sel = i; IN.a = 1; }
        if (!IN.a) return;
        switch (TI.sel) {
        case TB_JOUER: titreJouer(); break;
        case TB_NOUVELLE: serveurDemander(); TI.place = TI.serveur == SV_ABSENT; titrePage(TP_NOUVELLE); break;
        case TB_REGLAGES: pageOuvrir(PG_OPTIONS); break;
        case TB_QUITTER: IN.quitter = 1; break;
        }
        return; }
    case TP_JOUER: if (retour) { TI.sel = TB_JOUER; titrePage(TP_MENU); return; } jouerMaj(); return;
    case TP_NOUVELLE:
        if (retour) { TI.sel = TB_NOUVELLE; titrePage(TP_MENU); return; }
        if (IN.gauche || IN.droite || IN.haut || IN.bas) TI.place = !TI.place;
        for (int i = 0; i < 2; i++) if (TI_TAP(grandeRect, i)) { TI.place = i; IN.a = 1; }
        if (IN.a) { if (TI.place) nouvelleIci(); else nouvelleEnLigne(); }
        return;
    case TP_PLACE:
        if (TI.confirme) {
            if (retour) { TI.confirme = 0; return; }
            if (IN.gauche || IN.droite) TI.oui = !TI.oui;
            for (int i = 0; i < 2; i++) if (TI_TAP(ouiRect, i)) { TI.oui = i; IN.a = 1; }
            if (IN.a) { if (TI.oui) localNouvelle(TI.loc[TI.place].fichier); else TI.confirme = 0; }
            return;
        }
        if (retour) { TI.place = 1; titrePage(TP_NOUVELLE); TI.place = 1; return; }
        if (IN.haut) TI.place = (TI.place + TI.nloc - 1) % TI.nloc;
        if (IN.bas) TI.place = (TI.place + 1) % TI.nloc;
        for (int i = 0; i < TI.nloc; i++) if (TI_TAP(placeRect, i)) { TI.place = i; IN.a = 1; }
        if (IN.a) { TI.confirme = 1; TI.oui = 0; }
        return;
    case TP_PARTIE:
        if (retour) { titrePage(TP_JOUER); return; }
        if (IN.haut) TI.place = (TI.place + 2) % 3;
        if (IN.bas) TI.place = (TI.place + 1) % 3;
        for (int i = 0; i < 3; i++) if (TI_TAP(actionRect, i)) { TI.place = i; IN.a = 1; }
        if (!IN.a) return;
        if (TI.place == 0) localContinuer(TI.ligne[1]);
        else if (TI.place == 1) localNommer(ELB_NOM, TI.loc[TI.ligne[1]].fichier, localNom(TI.ligne[1]));
        else if (TI.serveur == SV_ABSENT) { titreMsg("Le serveur ne répond pas : réessaie dans un moment."); serveurDemander(); }
        else localNommer(ELB_ENVOI, TI.loc[TI.ligne[1]].fichier, localNom(TI.ligne[1]));
        return;
    case TP_CONFLIT:
        if (retour) { confVider(); titreJouer(); return; }
        if (IN.gauche || IN.droite || IN.haut || IN.bas) TI.place = !TI.place;
        for (int i = 0; i < 2; i++) if (TI_TAP(grandeRect, i)) { TI.place = i; if (!TACTILE) IN.a = 1; }      /* au doigt : on choisit, puis le bouton */
        if (TACTILE && tapIn(W / 2.f - 190, 590, 380, 66)) IN.a = 1;
        if (IN.a) eluChoisir(TI.place);
        return;
    }
}

/* ---------------------------------------------------------------- le dessin */
static void quandTexte(double q, char *b, size_t n) {
    static const char *MO[12] = {"janv.", "févr.", "mars", "avril", "mai", "juin", "juil.", "août", "sept.", "oct.", "nov.", "déc."};
    b[0] = 0; if (q < 1e6) return; time_t t = (time_t)q, m = time(NULL); struct tm a, c; { struct tm *l = localtime(&t); if (!l) return; a = *l; l = localtime(&m); if (!l) return; c = *l; }
    int d = (c.tm_year - a.tm_year) * 365 + c.tm_yday - a.tm_yday;
    if (m - t >= 0 && m - t < 120) snprintf(b, n, "à l'instant"); else if (!d) snprintf(b, n, "aujourd'hui, %02d:%02d", a.tm_hour, a.tm_min); else if (d == 1) snprintf(b, n, "hier, %02d:%02d", a.tm_hour, a.tm_min);
    else if (a.tm_year == c.tm_year) snprintf(b, n, "%d %s, %02d:%02d", a.tm_mday, MO[a.tm_mon], a.tm_hour, a.tm_min); else snprintf(b, n, "%d %s %d", a.tm_mday, MO[a.tm_mon], a.tm_year + 1900);
}
static float textAjuste(const char *s, float x, float y, float t, float max, Col c, int align) { while (t > 12 && textW(s, t) > max) t -= .5f; text(s, x, y, t, c, align, 0, INK); return textW(s, t); }
static void titreVoile(float a) { fillRect(-X2 / K2, -Y2 / K2, ECR_L / K2, ECR_H / K2, WITHA(CLAIR, a)); }
static void bouton2(const char *ico, const char *nom, float x, float y, float w, float h, int f, Col c) {      /* un gros bouton avec son icône */
    button("", x, y, w, h, f, c); float cy = y + h * .47f - (f ? 2 : 0), t = h > 76 ? 36 : 29;
    uiNom(ico, x + h * .62f, cy, h * (f ? .84f : .76f)); texteRelief(nom, x + h * 1.2f, cy, t, 0);
}
/* une partie, sur une carte */
static void partieDessiner(const PartieC *p, const char *ico, float x, float y, float w, float h, int f, float place) {      /* place : ce qu'on laisse libre au bout */
    char b[120], q[40]; carteListe(x, y, w, h, 20, f, f ? CLAIR : CREAM); uiNom(ico, x + 54, y + h / 2, 70);
    float xt = x + 102, xd = x + w - 18 - place; 
    if (p->nesp) { snprintf(b, sizeof b, "niv. %d", p->niv); for (int i = p->nesp - 1; i >= 0; i--) drawEsp(p->esp[i], xd - 40 - i * 52, y + h - (i ? 14 : 8), i ? 58 : 78, 0, 1, HEX(0xffffff)); xd -= 84 + (p->nesp - 1) * 50; }
    if (p->cadenas) { uiNom("cadenas", xd - 14, y + 30, 32); }
    textAjuste(p->nom, xt, y + 27, 26, xd - xt - (p->cadenas ? 36 : 0), INK, 0);
    if (p->illisible) { text("fichier abîmé", xt, y + 58, 18, DOUX2, 0, 0, INK); return; }
    if (!p->commencee) { text("pas encore commencée", xt, y + 58, 18, DOUX2, 0, 0, INK); return; }
    snprintf(b, sizeof b, "niv. %d%s%s", p->niv, p->lieu[0] ? "  ·  " : "", p->lieu); textAjuste(b, xt, y + 54, 18, xd - xt, DOUX2, 0);
    quandTexte(p->quand, q, sizeof q); int n = snprintf(b, sizeof b, "%s", p->attente ? "jouée sans serveur" : q);
    if (p->badges) snprintf(b + n, sizeof b - n, "%s%d badge%s", n ? "  ·  " : "", p->badges, p->badges > 1 ? "s" : "");
    textAjuste(b, xt, y + 78, 17, xd - xt, p->attente ? SHADE(FOCUS, -.2f) : DOUX, 0);
}
static void jouerDessiner(void) {
    float x, y, w, h; enTete("Jouer", 46);
    for (int c = 0; c < 2; c++) {
        int absent = !c && TI.serveur == SV_ABSENT; const char *ico = c ? appareil(0) : absent ? "serveur-coupe" : "serveur"; Col k = c ? SHADE(SUN, .35f) : absent ? GRIS : SHADE(SKY, .25f);
        colRect(c, &x, &y, &w, &h); float e = tiEntre(TI.t, c * .06f); y += (1 - e) * 60; panel(x, y, w, h, 28);
        fillRRect(x + 14, y + 14, w - 28, 76, 20, WITHA(k, .75f)); uiNom(ico, x + 60, y + 51, 74);
        text(c ? appareil(1) : "En ligne", x + 108, y + 38, 27, INK, 0, 0, INK);
        text(c ? "sans serveur, seulement ici" : TI.serveur == SV_OK ? "sur le serveur, avec les autres joueurs" : absent ? "le serveur ne répond pas" : "on cherche le serveur…", x + 108, y + 68, 17, DOUX2, 0, 0, INK);
        if (!c) { float a = TI.serveur == SV_CHERCHE ? .5f + .5f * sinf(gTime * 6) : 1; fillCircle(x + w - 40, y + 51, 11, INK); fillCircle(x + w - 40, y + 51, 8, WITHA(TI.serveur == SV_OK ? HEX(0x5fcf6a) : absent ? HEX(0xe8604a) : SUN, a)); }
        int n = colLignes(c), nb = c ? TI.nloc : TI.nenl;
        for (int i = 0; i < TI_VUES && TI.haut[c] + i < n; i++) {
            int l = TI.haut[c] + i, f = c == TI.col && l == TI.ligne[c] && !(touchMode && !TI.choisi); float cx, cy, cw, ch; carteRect(c, i, &cx, &cy, &cw, &ch); cy += (1 - e) * 60;
            if (l < nb) { int plus = c && touchMode; partieDessiner(c ? &TI.loc[l] : &TI.enl[l], ico, cx, cy, cw, ch, f, plus ? 66 : 0); if (plus) { float bx, by, bw, bh; plusRect(i, &bx, &by, &bw, &bh); button("", bx, by + (1 - e) * 60, bw, bh, 0, SUN); uiNom("options", bx + bw / 2, by + (1 - e) * 60 + bh * .47f, 44); } continue; }
            if (!c && TI.serveur == SV_CHERCHE) { text("Un instant…", cx + cw / 2, cy + ch / 2, 22, DOUX, 1, 0, INK); continue; }
            if (f) fillRRect(cx - 6, cy - 6, cw + 12, ch + 12, 26, WITHA(FOCUS, .3f + .15f * sinf(gTime * 6)));
            fillRRect(cx, cy, cw, ch, 20, WITHA(f ? HEX(0xffffff) : DOUX, f ? .9f : .10f)); couture(cx + 7, cy + 7, cw - 14, ch - 14, 14, WITHA(DOUX, .5f));
            uiNom(absent ? "serveur" : "nouvelle", cx + 54, cy + ch / 2, 58); text(absent ? "Réessayer le serveur" : "Nouvelle partie", cx + 102, cy + ch / 2, 25, INK, 0, 0, INK);
        }
        if (TI.haut[c] > 0) tri(x + w / 2 - 12, y + 101, DOUX, x + w / 2 + 12, y + 101, DOUX, x + w / 2, y + 93, DOUX);
        if (TI.haut[c] + TI_VUES < n) tri(x + w / 2 - 12, y + h - 18, DOUX, x + w / 2 + 12, y + h - 18, DOUX, x + w / 2, y + h - 8, DOUX);
    }
    if (TI.serveur == SV_ABSENT && TI.col == 0 && TI.ligne[0] < TI.nenl) aide("A : continuer sans serveur, sur la copie gardée ici    Y : réessayer    B : retour"); else if (TI.col == 1 && TI.ligne[1] < TI.nloc) aide("A : jouer    Y : nom, envoyer sur le serveur    Gauche / droite : en ligne ou ici    B : retour"); else aide("A : choisir    Gauche / droite : en ligne ou ici    Y : actualiser    B : retour");
}
static void nouvelleDessiner(void) {
    float x, y, w, h; enTete("Nouvelle partie", 46); text("Où veux-tu la garder ?", W / 2.f, 104, 25, INK, 1, 0, INK);
    for (int c = 0; c < 2; c++) {
        int absent = !c && TI.serveur == SV_ABSENT, f = TI.place == c && !touchMode; grandeRect(c, &x, &y, &w, &h); y += (1 - tiEntre(TI.t, c * .06f)) * 60;
        if (f) fillRRect(x - 9, y - 9, w + 18, h + 18, 37, WITHA(FOCUS, .75f + .2f * sinf(gTime * 6)));
        panel(x, y, w, h, 28); float cx = x + w / 2; fillCircle(cx, y + 122, 92, WITHA(c ? SUN : absent ? GRIS : SKY, .4f)); uiNom(c ? appareil(0) : absent ? "serveur-coupe" : "serveur", cx, y + 122 + (f ? 4 * sinf(gTime * 3) : 0), 150);
        text(c ? appareil(1) : "En ligne", cx, y + 246, 34, INK, 1, 0, INK);
        const char *L[2][2] = {{absent ? "Le serveur ne répond pas" : "Tu vois les autres joueurs et tu", absent ? "pour l'instant." : "retrouves ta partie sur tes consoles."}, {"Pour jouer sans serveur.", "Trois parties au plus."}};
        for (int i = 0; i < 2; i++) text(L[c][i], cx, y + 292 + i * 27, 20, DOUX2, 1, 0, INK);
        if (c) { char b[40]; int n = NLOCAL - TI.nloc; if (n) snprintf(b, sizeof b, n > 1 ? "%d places libres" : "%d place libre", n); else snprintf(b, sizeof b, "plus de place libre"); pastille(b, cx, y + 372, 18, n ? MINT : SUN); }
        else pastille("un nom et un code à 4 chiffres", cx, y + 372, 18, absent ? GRIS : SKY);
    }
    aide("Gauche / droite : changer    A : choisir    B : retour");
}
static void placeDessiner(void) {
    float x, y, w, h; enTete("Quelle partie remplacer ?", 46); panel((W - 780) / 2.f, 110, 780, 484, 30);
    char b[120]; snprintf(b, sizeof b, "Il y a déjà %d parties sur %s : la nouvelle prend la place d'une ancienne.", NLOCAL, appareil(2)); textAjuste(b, W / 2.f, 164, 21, 700, DOUX2, 1);
    for (int i = 0; i < TI.nloc; i++) { placeRect(i, &x, &y, &w, &h); partieDessiner(&TI.loc[i], appareil(0), x, y, w, h, i == TI.place && !TI.confirme && !touchMode, 0); }
    aide("A : choisir    B : retour");
    if (!TI.confirme) return;
    fillRect(-X2 / K2, -Y2 / K2, ECR_L / K2, ECR_H / K2, RGBA(70, 36, 18, .4f)); panel(W / 2.f - 350, 200, 700, 310, 28);
    snprintf(b, sizeof b, "Remplacer « %s » ?", TI.loc[TI.place].nom); text(b, W / 2.f, 256, 32, INK, 1, 0, INK);
    text("Elle sera effacée dès que tu auras choisi ton", W / 2.f, 314, 22, DOUX2, 1, 0, INK); text("premier Animone. On ne pourra pas la retrouver.", W / 2.f, 344, 22, DOUX2, 1, 0, INK);
    for (int i = 0; i < 2; i++) { ouiRect(i, &x, &y, &w, &h); button(i ? "Remplacer" : "Garder", x, y, w, h, TI.oui == i && !touchMode, i ? PINK : MINT); }
}
static void actionsDessiner(void) {
    static const char *N[3] = {"Jouer", "Changer son nom", "Envoyer sur le serveur"}, *I[3] = {"jouer", "nom", "serveur"}; Col k[3] = {MINT, SUN, SKY}; float x, y, w, h; const PartieC *p = &TI.loc[TI.ligne[1]];
    enTete(p->nom, 46); panel((W - 780) / 2.f, 110, 780, 552, 30); partieDessiner(p, appareil(0), (W - 700) / 2.f, 146, 700, 98, 0, 0);
    for (int i = 0; i < 3; i++) { actionRect(i, &x, &y, &w, &h); int non = i == 2 && TI.serveur == SV_ABSENT; bouton2(non ? "serveur-coupe" : I[i], N[i], x, y, w, h, i == TI.place && !touchMode, non ? GRIS : k[i]); }
    text(TI.serveur == SV_ABSENT ? "Le serveur ne répond pas pour l'instant." : "Tu la continues en ligne, avec un nom et un code.", W / 2.f, 586, 20, DOUX2, 1, 0, INK); if (TI.serveur != SV_ABSENT) text("Celle d'ici reste sur l'appareil, comme elle est.", W / 2.f, 614, 20, DOUX2, 1, 0, INK);
    aide("A : choisir    B : retour");
}
static void conflitDessiner(void) {
    float x, y, w, h; char b[120], q[40]; enTete("Quelle version garder ?", 46); snprintf(b, sizeof b, "Tu as joué « %s » sans serveur : il y a maintenant deux versions.", EL.nom); textAjuste(b, W / 2.f, 104, 22, W - 200, INK, 1);
    for (int c = 0; c < 2; c++) {
        const PartieC *p = &TI.conf[c]; int f = TI.place == c, neuve = p->quand > TI.conf[!c].quand; grandeRect(c, &x, &y, &w, &h);
        if (f) fillRRect(x - 9, y - 9, w + 18, h + 18, 37, WITHA(FOCUS, .75f + .2f * sinf(gTime * 6)));
        panel(x, y, w, h, 28); float cx = x + w / 2; fillCircle(cx, y + 88, 66, WITHA(c ? SUN : SKY, .4f)); uiNom(c ? appareil(0) : "serveur", cx, y + 88, 108); text(c ? appareil(1) : "Sur le serveur", cx, y + 180, 29, INK, 1, 0, INK);
        quandTexte(p->quand, q, sizeof q); pastille(q[0] ? q : "date inconnue", cx, y + 220, 19, neuve ? MINT : GRIS); if (neuve) text("la plus récente", cx, y + 251, 17, DOUX2, 1, 0, INK);
        for (int i = 0; i < p->nesp; i++) drawEsp(p->esp[i], cx + (i - (p->nesp - 1) / 2.f) * 100, y + 352, 90, 0, 1, HEX(0xffffff));
        snprintf(b, sizeof b, "niv. %d  ·  %s%s%d badge%s", p->niv, p->lieu, p->lieu[0] ? "  ·  " : "", p->badges, p->badges > 1 ? "s" : ""); textAjuste(b, cx, y + 382, 18, w - 50, DOUX2, 1);
    }
    if (touchMode) button(TI.place ? "Garder celle d'ici" : "Garder celle du serveur", W / 2.f - 190, 590, 380, 66, 0, MINT); else text("L'autre version sera remplacée.", W / 2.f, 606, 20, DOUX2, 1, 0, INK);
    aide("Gauche / droite : changer    A : garder celle-ci    B : retour");
}
static void menuTitreDessiner(void) {
    static const char *N[TB_N] = {"Jouer", "Nouvelle partie", "Réglages", "Quitter"}, *I[TB_N] = {"jouer", "nouvelle", "options", "quitter"}; float x, y, w, h;
    if (!TI.logo) { Image im = imageCharger("titre/logo.png"); TI.logo = im.tex; TI.logoL = im.l; TI.logoH = im.h; iconeLisse(im.tex); if (!im.tex) TI.logoL = -1; }
    float k = tiEntre(TI.t, .05f) * (1 + .008f * sinf(gTime * 1.7f)), l = 760; 
    if (TI.logo) { h = l * TI.logoH / TI.logoL; Tex2 t = {TI.logo, TI.logoL, TI.logoH}; texDessiner(t, 0, 0, t.w, t.h, 36 + l * (1 - k) / 2, 44 + 5 * sinf(gTime * 1.3f) + h * (1 - k) / 2, l * k, h * k, clampf(TI.t / .2f, 0, 1), HEX(0xffffff)); }
    else text("Animone 3D", 90, 160, 90, HEX(0xffffff), 0, 5, INK);
    Col C4B[TB_N] = {MINT, SUN, SHADE(THEME.menu[5], 0), GRIS};
    for (int i = 0; i < TB_N; i++) { menuRect(i, &x, &y, &w, &h); x -= (1 - tiEntre(TI.t, .15f + i * .07f)) * 480; bouton2(I[i], N[i], x, y, w, h, i == TI.sel && !touchMode, C4B[i]); }
    /* en bas à droite : la version, et si le serveur est là */
    char b[80]; int v = majVersionJeu(); const char *s = TI.serveur == SV_OK ? "serveur connecté" : TI.serveur == SV_ABSENT ? "serveur absent" : "on cherche le serveur…"; if (v > 0) snprintf(b, sizeof b, "v0.1.%d  ·  %s", v, s); else snprintf(b, sizeof b, "%s", s);
    float lb = textW(b, 17) + 62; fillRRect(W - lb - 22, DH - 52, lb, 34, 17, RGBA(60, 36, 24, .55f)); uiNom(TI.serveur == SV_ABSENT ? "serveur-coupe" : "serveur", W - lb - 2, DH - 35, 32); text(b, W - 40, DH - 35, 17, HEX(0xfff8ea), 2, 0, INK);
}
static void titreEcranDessiner(void) {
    e2Toile();
    if (MN.page) { menusDessiner(); return; }
    if (TI.page != TP_MENU) titreVoile(.62f);
    switch (TI.page) { case TP_MENU: menuTitreDessiner(); break; case TP_JOUER: jouerDessiner(); break; case TP_NOUVELLE: nouvelleDessiner(); break; case TP_PLACE: placeDessiner(); break; case TP_CONFLIT: conflitDessiner(); break; case TP_PARTIE: actionsDessiner(); break; }
    if (touchMode && TI.page != TP_MENU && !TI.confirme) button("Retour", 40, 18, 170, 56, 0, GRIS);
    if (TI.msgT > 0) { float a = clampf(TI.msgT, 0, 1), w = textW(TI.msg, 21) + 56; fillRRect((W - w) / 2, DH - 104, w, 48, 24, RGBA(138, 44, 44, .95f * a)); text(TI.msg, W / 2.f, DH - 80, 21, RGBA(255, 255, 255, a), 1, 0, INK); }
}
/* les écrans du nom et du code (en_ligne.h) */
static void eluCadre(const char *titre, const char *sous) {
    e2Toile(); titreVoile(.62f); float lp = fmaxf(960, 780 * ECH / K2 + 70); panel((W - lp) / 2, 92, lp, 584, 30); enTete(titre, 46); uiNom(ELU.but == ELB_ICI || ELU.but == ELB_NOM ? appareil(0) : "serveur", W / 2.f - 420, 142, 72); textAjuste(sous, W / 2.f + 20, 146, 20, 740, DOUX2, 1);
    if (touchMode) button("Retour", 40, 18, 170, 56, 0, GRIS);
}
static void eluTouche(const char *t, float x, float y, float w, float h, int sel, int ok) { e2Toile(); x = TXv(x); y = TYv(y); button(t, x, y, w / K2, h / K2, sel && !touchMode, ok ? MINT : t[1] && t[1] != 0 && strlen(t) > 1 ? GRIS : CREAM); }

/* ---------------------------------------------------------------- le village derrière : le héros et les trois premiers Animones dans le pré */
static const char *departs(int i);
#define TI_X 36.1f
#define TI_Z 22.7f
static void titreScene(float dt) {
    static const float PL[3][3] = {{-2.25f, .3f, .4f}, {1.3f, .1f, -.3f}, {-1.1f, .65f, .2f}};      /* de part et d'autre du héros, sans se cacher */
    float ap = (float)ECR_L / ECR_H, o = T.t * .22f; V3 cible = v3(TI_X - 2.6f * clampf(ap / 1.78f, .6f, 1.3f) + .25f * sinf(o), 1.25f + hauteurSol(TI_X, TI_Z), TI_Z - .4f), oeil = vadd(cible, v3(.9f * sinf(o), 1.5f + .15f * sinf(o * 1.7f), 7.4f));
    V3 ici = v3(TI_X, hauteurSol(TI_X, TI_Z), TI_Z); C.amb = ambianceMoment(C.ambBase); Ambiance a = C.amb; natureBrume(&a); eclairagePreparer(ici, a.soleil, 0);
    ciel(a.cielHaut, a.ciel); etoiles(nuitFacteur()); natureScene(); scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(46 * PI / 180, ap, .1f, 120), oeil, &a);
    natureCiel(); dessinerCarte();
    /* le héros : celui de la dernière partie jouée, sinon un des modèles tout prêts */
    PersoM *pm; if (P.n) { joueurMaillage(); pm = &JOUEUR; } else { int n = apModeles(); pm = n ? apMaillageDe(apModele(TI.modele % n, "look")) : NULL; }
    if (pm) { TI.salue -= dt; if (TI.salue <= 0) { static const int G[3] = {GE_SALUER, GE_JOIE, GE_HEROS}; static int g; persoGeste(pm, G[g++ % 3], 0); TI.salue = 7; } dessinerPersoM(pm, ici, .12f, 0, TEMPS); dessinerOmbre(ici, .32f); }
    for (int i = 0; i < 3; i++) { int e = espIdx(departs(i)); if (e < 0) continue; Espece *s = espece(e); float k = .95f * s->echelle; V3 p = v3(TI_X + PL[i][0], 0, TI_Z + PL[i][1]); p.y = hauteurSol(p.x, p.z);
        if (TI.salue < 6.2f - i * .25f && TI.salue + dt >= 6.2f - i * .25f) lecteurRelancer(&TI.lect[i], &s->modele, "saut-de-joie");      /* quand le héros salue, ils sautent de joie */
        if (lecteurFini(&TI.lect[i], &s->modele)) lecteurJouer(&TI.lect[i], &s->modele, "attente");
        lecteurAvancer(&TI.lect[i], dt); dessinerEspece(s, m4mul(m4trans(p), m4mul(m4rotY(PL[i][2]), m4echelle(v3(k, k, k)))), &TI.lect[i], 0, 1, 1, 1, 1); dessinerOmbre(p, .34f * k); }
    dessinerEau(); animesSoufflesDessiner(); halosDessiner(ici); dessinerMeteo();
}
