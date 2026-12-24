/* qualite_essai.h — l'étape 116 du scénario (autotest.h) : les personnages et les Animones au détail maximum, la page Qualité des graphismes, et le
   bouton B dans le menu « Plus » (steve, 2026-12-24). Une fête est ouverte (EV.force) : la tuile « Événement » est là.
   ANIMONE3D_ETAPE=116 tools/test_pc.sh base : elle seule. */
#pragma once

static struct { int phase, t, k, evt, simple, plein; } QE; static char qeDate[24];
static const int QE_SORT[] = {MN_DECORER, MN_SAUVER};      /* ces tuiles quittent le menu */
static int qeSort(int m) { for (int i = 0; i < 2; i++) if (QE_SORT[i] == m) return 1; return 0; }
static void qualiteEssai(void) {
    char b[160]; int l[8]; if (QE.phase && QE.phase < 9) M.nlignes = 0;      /* (une médaille ou un conseil gagné par une étape d'avant prendrait le bouton A) */
    if (QE.phase == 0) { memset(&QE, 0, sizeof QE); QE.phase = 1; M.nlignes = 0; M.monture = M.surf = 0; ETAT = E_MONDE; OPT.rencontres = 0; if (!P.n) P.equipe[P.n++] = nouveauMon(0, 10); 
        snprintf(qeDate, sizeof qeDate, "%s", getenv("ANIMONE_DATE") ? getenv("ANIMONE_DATE") : ""); setenv("ANIMONE_DATE", "2026-12-24", 1); EV.force = 1; C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 11.8f); M.nlignes = 0; M.banniere = 0; return; }
    /* chaque tuile du tiroir : l'ouvrir, B revient dessus, B ferme le tiroir, B ferme le menu */
    if (QE.phase == 1) {
        int n = menuOngletListe(QE.t, l); if (QE.k >= n) { QE.k = 0; if (++QE.t >= 3) { if (!QE.evt) verifier(0, "la tuile « Événement » pendant une fête"); QE.phase = 9; return; } return; }
        if (l[QE.k] == MN_EVENEMENT) QE.evt = 1;
        if (qeSort(l[QE.k])) { QE.k++; return; }
        menuOuvrir(); menuBSel = 4; MN.sel = menuSelVu = MN_PLUS; IN.a = 1; AT.t = 0; QE.phase = 2; return; }
    if (QE.phase == 2 && AT.t > .1f) { if (!menuTiroir) verifier(0, "A sur « Plus » ouvre le tiroir"); menuOnglet = QE.t; menuTSel = QE.k; IN.a = 1; AT.t = 0; QE.phase = 3; return; }
    if (QE.phase == 3 && AT.t > .3f) { IN.b = 1; AT.t = 0; QE.phase = 4; return; }
    if (QE.phase == 4 && AT.t > .3f) { menuOngletListe(QE.t, l); snprintf(b, sizeof b, "Plus > %s : B revient au tiroir (page %d, tiroir %d, onglet %d, case %d)", menuNom2(l[QE.k]), MN.page, menuTiroir, menuOnglet, menuTSel);
        verifier(MN.page == PG_MENU && menuTiroir && menuOnglet == QE.t && menuTSel == QE.k, b); IN.b = 1; AT.t = 0; QE.phase = 5; return; }
    if (QE.phase == 5 && AT.t > .1f) { menuOngletListe(QE.t, l); snprintf(b, sizeof b, "... %s : B ferme le tiroir (page %d, tiroir %d)", menuNom2(l[QE.k]), MN.page, menuTiroir); verifier(MN.page == PG_MENU && !menuTiroir, b); IN.b = 1; AT.t = 0; QE.phase = 6; return; }
    if (QE.phase == 6 && AT.t > .1f) { if (MN.page) verifier(0, "B ferme le menu"); QE.k++; QE.phase = 1; return; }
    if (QE.phase == 9) {      /* ouvert autrement que par le menu : B ferme, sans ouvrir le menu */
        MN.page = PG_AUCUNE; MENU_VERS = MN_SAC; albumOuvrir(); IN.b = 1; albumMaj(); IN.b = 0; verifier(!AL.ouvert && !MN.page, "l'album ouvert devant le panneau : B revient au village");
        setenv("ANIMONE_DATE", qeDate, 1); EV.force = 0;
        /* la page Qualité */
        verifier(PERSO_DETAIL == PD_MAX && prereglage() == 0, "au départ, tous les graphismes sont au maximum");
        menuOuvrir(); pageOuvrir(PG_OPTIONS); MN.sel = OPT_QUALITE; IN.a = 1; menusMaj(.016f); IN.a = 0; verifier(MN.page == PG_QUALITE, "Options > Qualité des graphismes"); QE.phase = 10; AT.t = 0; return; }
    if (QE.phase == 10 && AT.t > .3f) { capture("116a-qualite"); QE.phase = 11; AT.t = 0; return; }
    if (QE.phase == 11 && AT.t > .1f) {
        IN.a = IN.b = 0; MN.sel = 0; IN.droite = 1; menusMaj(.016f); verifier(prereglage() == 1 && PERSO_DETAIL == PD_EQUILIBRE, "tous équilibrés"); menusMaj(.016f); verifier(prereglage() == 2 && !OPT_OMBRES && NAT_QUAL == NQ_LEGERE, "tous fluides"); IN.droite = 0;
        MN.sel = 1; IN.a = 1; menusMaj(.016f); IN.a = 0; verifier(PERSO_DETAIL == PD_MAX && prereglage() < 0, "une seule ligne changée : personnalisés");
        optionsSauver(); PERSO_DETAIL = 0; optionsCharger(); verifier(PERSO_DETAIL == PD_MAX && NAT_QUAL == NQ_LEGERE, "les réglages sont gardés");
        ecrireDonnee("options.json", "{\"nature\": 0, \"ombres\": 1}"); optionsCharger(); verifier(PERSO_DETAIL == PD_MAX && NAT_QUAL == NQ_HAUTE && OPT_OMBRES == 1, "des options d'avant : l'herbe « automatique » passe au maximum, un choix fait est gardé");
        prereglageMettre(0); optionsSauver(); IN.b = 1; menusMaj(.016f); IN.b = 0; verifier(MN.page == PG_OPTIONS && MN.sel == OPT_QUALITE, "B : retour aux options"); MN.page = PG_AUCUNE;
        VV.force = 1; vvCharger(); vvtAller("bourg-trefle", 24.5f, 30.5f, 11, "beau", "2026-12-13"); CAMERA.voulu = CAMERA.dist = 13; PERSO_DETAIL = PD_LEGER; QE.phase = 12; AT.t = 0; return; }
    /* le village vu de loin (13 m) : en léger, puis au maximum */
    if (QE.phase == 12 || QE.phase == 13) { M.banniere = 0; M.nlignes = 0; if (AT.t < .8f) return;
        int max = QE.phase == 13, pleins = 0, vus = 0; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].pm.c.vbo && C.pnj[i].pm.vu > TEMPS - .1f) { vus++; pleins += C.pnj[i].pm.pres; }
        SDL_Log("[test] %s : %d personnages dont %d entiers, %d appels, %d triangles + %d de détail, ombres %d", max ? "maximum" : "léger", vus, pleins, STATS_IMAGE.appels, STATS_IMAGE.triangles, STATS_IMAGE.detail, STATS_IMAGE.ombreT);
        capture(max ? "116c-maximum" : "116b-leger"); if (!max) { verifier(vus > 0 && !pleins && !JOUEUR.pres, "détail léger : plus simples de loin"); PERSO_DETAIL = PD_MAX; QE.phase = 13; AT.t = 0; return; }
        verifier(vus > 0 && pleins == vus && JOUEUR.pres && JOUEUR.c.ibo, "au maximum : tous les personnages gardent tous leurs détails, même de loin");
        verifier(STATS_IMAGE.detail > 0 && STATS_IMAGE.triangles + STATS_IMAGE.detail <= 400000, "les détails en plus restent sous 400 000 triangles par image"); QE.phase = 14; return; }
    if (QE.phase == 14 && !AT.attente[0]) { VV.force = 0; heureForcee = -1; meteoForcee[0] = 0; setenv("ANIMONE_DATE", qeDate, 1); OPT.rencontres = 1; CAMERA.voulu = CAM_CRANS[CAMERA.cran]; C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 11.8f); memset(&QE, 0, sizeof QE); suivante(); }
}
