/* tactile.h — les pages du menu au doigt (steve, 2026-12-22) : tout ce que font les boutons de la manette sur une page
   (A, Y, L / R, gauche / droite) a son bouton à l'écran, et on balaie l'écran pour tourner les pages.
   - tacBoutons : les boutons de la page ouverte ; un bouton touché devient la commande de la manette (tacAgir), la
     logique des pages (menus.h, vie.h, vivant.h…) ne change pas. Une nouvelle page, une nouvelle action : l'ajouter ici ;
   - tactileMaj : appelé par menusMaj avant la page ; tactileDessiner : par menusDessiner, par-dessus la page.
   Dans une liste, un premier toucher choisit la ligne, un deuxième (ou le bouton) agit ; là où l'on paie ou donne
   quelque chose (tacBoutonSeul), seul le bouton agit. Inclus après multi.h. */
#pragma once

enum { PB_A, PB_Y, PB_G, PB_D, PB_LB, PB_RB, PB_B, PB_CARNET, PB_TETE, PB_PARTIR, PB_MEDAILLES, PB_TITRES, PB_SAISON };
typedef struct { char nom[48]; int quoi, rang; Col c; float x, y, w, h; } BoutonT;     /* rang 1 : la rangée du dessus */
#define TAC_MAX 8
static void tacAjouter(BoutonT *b, int *n, const char *nom, int quoi, Col c) {
    if (*n >= TAC_MAX) return;
    BoutonT *t = &b[(*n)++]; snprintf(t->nom, sizeof t->nom, "%s", nom); t->quoi = quoi; t->rang = 0; t->c = c;
}
static int tacBoutonSeul(void) { return MN.page == PG_BOUTIQUE || MN.page == PG_TENUES || MN.page == PG_FERME || MN.page == PG_TRANSPORT || MN.page == PG_EVENEMENT || MN.page == PG_MARCHE || MN.page == PG_RESERVE || MN.page == PG_RELACHER || MN.page == PG_CADEAU || MN.page == PG_CONFIER || MN.page == PG_MAISON || MN.page == PG_FLUIDITE; }

/* les boutons de la page, à leur place */
static int tacBoutons(BoutonT *b) {
    int n = 0, s = MN.sel, nl = pageLignes(); char t[48];
    float x0 = PAN_X + 20, x1 = W - 60, y = DH - 118, h = 60;      /* d'habitude : en bas du panneau de droite */
#define TB(nom, quoi, coul) tacAjouter(b, &n, nom, quoi, coul)
    switch (MN.page) {
    case PG_EQUIPE:
        if (!P.n) break;
        x0 = PAN_X; x1 = W - 40; y = DH - 96; h = 64;
        if (s > 0 && s < P.n) TB("Mettre en tête", PB_TETE, SKY);
        snprintf(t, sizeof t, "Réserve (%d)", P.nres); TB(t, PB_Y, SUN); TB("Fiche", PB_A, MINT);
        break;
    case PG_FICHE:
        x0 = 110; x1 = W - 110; y = DH - 98; h = 62;
        if (P.n > 1) TB("<", PB_G, GRIS);
        TB(ficheCarnet ? "La fiche" : "Carnet de vie", PB_CARNET, SUN);
        if (MN.fiche > 0) TB("Mettre en tête", PB_A, MINT);
        if (MN.fiche < P.n && P.equipe[MN.fiche].tenu[0]) TB("Reprendre l'objet", PB_Y, SKY);
        if (P.n > 1) TB(">", PB_D, GRIS);
        break;
    case PG_DEX: x0 = 820; TB("< Page", PB_LB, GRIS); if (dexVu(s)) TB("Voir en 3D", PB_A, SUN); TB("Page >", PB_RB, MINT); break;
    case PG_APERCU: TB("<", PB_G, GRIS); TB("Rejouer", PB_A, MINT); TB("Son cri", PB_Y, SUN); TB(">", PB_D, GRIS); break;
    case PG_FLUIDITE:
        if (FLU.etat == 1) TB("Arrêter", PB_B, GRIS); else { if (FLU.etat == 2) TB(FLU.tous ? "Les trop lourds" : "Tous", PB_Y, SUN); TB(FLU.etat == 2 ? "Refaire le test" : "Lancer le test", PB_A, MINT); }
        break;
    case PG_BADGES: x0 = W / 2.f - 300; x1 = W / 2.f + 300; y = DH - 98; TB("< Région", PB_LB, GRIS); TB("Région >", PB_RB, MINT); break;
    case PG_SAC: if (MN.cible >= 0) TB("Utiliser", PB_A, MINT); break;
    case PG_BOUTIQUE: if (s < nl) TB(!strcmp(MN.marchand->vend[s], "booster-duel") ? "Ouvrir le magasin" : !strcmp(MN.marchand->vend[s], TENUES_LIGNE) ? "Essayer" : "Acheter", PB_A, MINT); break;
    case PG_TENUES: TB("De dos", PB_Y, GRIS); if (s < nl) TB(tenueAMoi(s) ? "La mettre" : "Acheter", PB_A, tenueAMoi(s) ? MINT : SUN); break;
    case PG_QUALITE: if (s == NQUALITE - 1) TB("Retour aux options", PB_A, MINT); else { TB("<", PB_G, GRIS); TB(">", PB_D, MINT); } break;
    case PG_OPTIONS:
        { int o = optDe(s); if (o < OPT_GUIDE || (o >= OPT_SAISON && o <= OPT_AMBIANCE)) { TB("<", PB_G, GRIS); TB(">", PB_D, MINT); } else TB(o == NOPT - 1 ? ETAT == E_TITRE ? "Retour au titre" : "Retour au menu" : "Ouvrir", PB_A, MINT); }
        break;
    case PG_APPARENCE: {
        if (s >= GR_HASARD) { TB(s == GR_HASARD ? "Au hasard" : "Terminé", PB_A, MINT); break; }
        int coul = 1, k = s < GR_TAILLE ? grPartie(s, &coul) : 0, i = coul ? -1 : lookPiece(&P.look, k);
        TB("<", PB_G, GRIS); if (i >= 0 && !apLibre(i) && apEnVente(i)) TB("Acheter", PB_A, SUN); TB(">", PB_D, MINT);
        break; }
    case PG_QUIJOUE: if (s > 0 && multiRejoignable(s - 1)) TB("Le rejoindre", PB_A, MINT); break;
    case PG_DUO: if (s == nl - 1) TB(duoActif() ? "Arrêter" : "C'est parti !", PB_A, MINT); else { TB("<", PB_G, GRIS); TB(">", PB_D, MINT); } break;
    case PG_GUIDE:
        if (nguide && guideNbPara(GUIDE[s % nguide].texte) > 1) { TB("<", PB_G, GRIS); TB("La suite >", PB_D, MINT); }
        break;
    case PG_TOUCHES: if (toucheAttend < 0) TB(s < ACT_N ? "Changer" : "Remettre", PB_A, MINT); break;
    case PG_VOYAGE: TB("Y aller", PB_A, MINT); break;
    case PG_NAS: x0 = W / 2.f - 300; x1 = W / 2.f + 300; y = 300; TB("Annuler", PB_B, GRIS); TB("Enregistrer", PB_A, MINT); break;     /* en haut : le clavier du téléphone prend le bas */
    case PG_RESERVE:
        if (V.resMode) { if (s < P.n) TB(V.resMode == 1 ? "L'échanger" : "Déposer", PB_A, MINT); break; }
        if (P.n > 1) TB("Déposer", PB_Y, SUN);
        if (s < P.nres) TB(P.n < 6 ? "Prendre" : "Échanger", PB_A, MINT);
        break;
    case PG_ATELIER:
        if (MX.on) { if (s < nl) TB(melDans(MX.l[s]) >= 0 ? "Enlever" : "Ajouter", PB_A, SUN); if (MX.n) TB("Cuisiner !", PB_Y, MINT); break; }
        if (V.carnet) { TB("<", PB_G, GRIS); TB(">", PB_D, GRIS); break; }
        if (s < nl) TB(V.liste[s] == MEL ? "Essayer" : REC[V.liste[s]].outil ? "Améliorer" : V.lieu ? "Fabriquer" : "Cuisiner", PB_A, MINT);
        break;
    case PG_TRANSPORT: if (transportsBouton()) TB(transportsBouton(), PB_A, MINT); break;
    case PG_COMMANDES: if (cmdPrete(s)) TB("Livrer", PB_A, MINT); break;
    case PG_COLLEC: { int tot = 0, vus = s < NCCAT ? collCatCompte(s, &tot) : 0;
        if (tot && vus >= tot && !collFinie(CCAT[s].id)) TB("La récompense !", PB_A, MINT); break; }
    case PG_MAISON:
        if (maisonVisite()) { if (s < nl) TB("Écrire ce mot", PB_A, MINT); break; }
        TB("<", PB_LB, GRIS); if (MP.onglet == MO_TRAVAUX && s < nl) TB("Construire", PB_A, MINT); if (MP.onglet == MO_NOTE && s < nl) TB("Ma récompense", PB_A, MINT); TB(">", PB_RB, GRIS);
        break;
    case PG_CONFIER: if (s < P.n) TB("Confier", PB_A, MINT); break;
    case PG_SUCCES: case PG_TITRES: case PG_SAISON:
        TB("Médailles", PB_MEDAILLES, MN.page == PG_SUCCES ? SHADE(PINK, 0.35f) : GRIS); TB("Titres", PB_TITRES, MN.page == PG_TITRES ? SHADE(PINK, 0.35f) : GRIS);
        TB("Saison", PB_SAISON, MN.page == PG_SAISON ? SHADE(PINK, 0.35f) : GRIS);
        if (s < nl && (MN.page != PG_SUCCES || (succesObtenu(&SU[s]) && SU[s].titre[0]))) { TB(MN.page == PG_SAISON ? "Prendre" : "Porter ce titre", PB_A, MINT); b[n - 1].rang = 1; }
        break;
    case PG_FERME: if (FM.mode == FP_VENTE && s < nl) TB("Tout vendre", PB_Y, SUN); if (s < nl && fermeBouton()) TB(fermeBouton(), PB_A, MINT); break;
    case PG_EVENEMENT: TB("<", PB_LB, GRIS); if (evtBouton()) TB(evtBouton(), PB_A, MINT); TB(">", PB_RB, GRIS); break;
    case PG_MUSEE: TB("<", PB_LB, GRIS); TB(MUS.moment ? "Tout voir" : "En ce moment", PB_Y, SUN); TB(">", PB_RB, GRIS); break;
    case PG_GRAINES: if (s < nl) TB("Planter", PB_A, MINT); break;
    case PG_CADEAU: if (s < nl) TB("Offrir", PB_A, MINT); break;
    case PG_AVENTURES: TB("Ouvrir", PB_A, MINT); break;
    case PG_MARCHE:
        if (MAR.mode) { if (s < nl) TB("Proposer", PB_A, MINT); break; }
        { cJSON *a = s < marcheNb() ? cJSON_GetArrayItem(cJSON_GetObjectItem(MAR.liste, "annonces"), s) : NULL;
          TB(!a ? "Poster une annonce" : (int)jnum(a, "mienne", 0) ? "La retirer" : "Accepter", PB_A, MINT); }
        break;
    case PG_RELACHER: if (s < nl) TB("Le relâcher", PB_A, SUN); break;
    case PG_EXPED:
        if (EXP.zone < 0) { if (s < nl) TB("Choisir", PB_A, MINT); break; }
        if (s < EXP.n) TB(EXP.coche[s] ? "Décocher" : "Cocher", PB_A, SKY);
        TB("Partir !", PB_PARTIR, MINT);
        break;
    }
#undef TB
    /* la place : « < » et « > » étroits, les autres se partagent la rangée */
    for (int r = 0; r < 2; r++) {
        int larges = 0, etroits = 0; for (int i = 0; i < n; i++) if (b[i].rang == r) { if (b[i].nom[1]) larges++; else etroits++; }
        if (!larges && !etroits) continue;
        float gap = 14, tot = x1 - x0 - (larges + etroits - 1) * gap, we = larges ? 96 : tot / etroits, wl = larges ? (tot - etroits * we) / larges : 0, x = x0;
        for (int i = 0; i < n; i++) if (b[i].rang == r) { b[i].x = x; b[i].y = y - r * (h + 10); b[i].w = b[i].nom[1] ? wl : we; b[i].h = h; x += b[i].w + gap; }
    }
    return n;
}
static void tacAgir(int quoi) {
    switch (quoi) {
    case PB_A: IN.a = 1; break;
    case PB_Y: IN.y = 1; break;
    case PB_G: IN.gauche = 1; break;
    case PB_D: IN.droite = 1; break;
    case PB_LB: IN.lb = 1; break;
    case PB_RB: IN.rb = 1; break;
    case PB_B: IN.b = 1; break;
    case PB_CARNET: IN.bas = 1; break;
    case PB_TETE: equipeEnTete(MN.sel); MN.sel = 0; break;
    case PB_PARTIR: MN.sel = EXP.n; IN.a = 1; break;
    case PB_MEDAILLES: pageOuvrir(PG_SUCCES); break;
    case PB_TITRES: pageOuvrir(PG_TITRES); break;
    case PB_SAISON: pageOuvrir(PG_SAISON); break;
    }
}
static void tactileMaj(void) {
    if (!TACTILE) return;
    e2Toile();
    if (IN.balaye) switch (MN.page) {          /* balayer : la page, l'Animone, la région, la poche d'après (vers la gauche) ou d'avant */
        case PG_FICHE: case PG_GUIDE: case PG_SAC: if (MN.page != PG_SAC || MN.cible < 0) { if (MN.page == PG_SAC) { if (IN.balaye > 0) IN.rb = 1; else IN.lb = 1; } else if (IN.balaye > 0) IN.droite = 1; else IN.gauche = 1; } break;
        case PG_DEX: case PG_MUSEE: case PG_BADGES: case PG_MAISON: case PG_EVENEMENT: case PG_SUCCES: case PG_TITRES: case PG_SAISON: case PG_CARTE: if (IN.balaye > 0) IN.rb = 1; else IN.lb = 1; break;
    }
    if (!IN.tap) return;
    BoutonT b[TAC_MAX]; int n = tacBoutons(b); float tx = TXv(IN.tx), ty = TYv(IN.ty);
    for (int i = 0; i < n; i++) if (tx >= b[i].x && tx <= b[i].x + b[i].w && ty >= b[i].y - 5 && ty <= b[i].y + b[i].h + 8) { IN.tap = 0; tacAgir(b[i].quoi); return; }
}
static void tactileDessiner(void) {
    if (!TACTILE) return;
    e2Toile(); BoutonT b[TAC_MAX]; int n = tacBoutons(b);
    for (int i = 0; i < n; i++) button(b[i].nom, b[i].x, b[i].y, b[i].w, b[i].h, 0, b[i].c);
    if (MN.page == PG_RANCH) text("Touche un Animone pour le choisir, encore une fois pour le changer de côté", W / 2.f, DH - 20, 18, DOUX2, 1, 0, INK);
}
