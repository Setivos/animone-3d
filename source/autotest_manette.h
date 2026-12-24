/* autotest_manette.h — étape 112 du scénario : une fausse manette rangée comme celle de la Switch (manette.h, entrees.h). Inclus par autotest.h.
   Les numéros des boutons sont ceux du pilote de la Switch : 0 A, 1 B, 2 X, 3 Y, 4-5 sticks, 6 L, 7 R, 8 ZL, 9 ZR, 10 +, 11 -, 12 à 15 la croix. */
#pragma once
#if !defined(__SWITCH__) && !defined(__ANDROID__) && SDL_VERSION_ATLEAST(2, 0, 14)
static SDL_Joystick *MTJ[2]; static int MTN;
static void mtLire(void) { SDL_Event e; entreesDebut(); while (SDL_PollEvent(&e)) entreesEvenement(&e); entreesTenues(); }
static void mtBouton(int j, int b, int tenu) { SDL_JoystickSetVirtualButton(MTJ[j], b, (Uint8)tenu); SDL_JoystickUpdate(); }
/* un appui bref : enfoncé et relâché avant que le jeu lise ses événements (une image longue) */
static void mtAppui(int j, int b) { mtBouton(j, b, 1); mtBouton(j, b, 0); mtLire(); }
static int mtBrancher(void) {
    int d = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 4, 28, 0); if (d < 0) return 0;
    if (manetteNommer(d) < 0) return 0;
    MTJ[MTN++] = SDL_JoystickOpen(d); mtLire(); return manetteDe(SDL_JoystickInstanceID(MTJ[MTN - 1])) != NULL;
}
#define MT_SUITE() do { ATH.phase++; AT.t = 0; return; } while (0)
static void autotestManette(void) {
    static Partie garde; static int rapide, debut;
    if (!debut) { debut = 1; ATH.phase = 0; AT.t = 0; }      /* (l'étape d'avant finit sur une phase à elle) */
    switch (ATH.phase) {
    case 0: {
        garde = P; rapide = OPT.rapide; MN.page = PG_AUCUNE; M.nlignes = 0; M.monture = M.surf = 0; manettesFermer();
        if (!mtBrancher()) { SDL_Log("[test] pas de fausse manette ici (%s) : essai passé", SDL_GetError()); suivante(); return; }
        int ok = 1;
        #define MT_VOIT(b, champ) do { mtAppui(0, b); if (!IN.champ) { ok = 0; SDL_Log("[test] manette : le bouton %d ne donne pas « %s »", b, #champ); } } while (0)
        MT_VOIT(0, a); MT_VOIT(1, b); MT_VOIT(2, menu); MT_VOIT(3, y); MT_VOIT(4, geste); MT_VOIT(5, zoom); MT_VOIT(6, lb); MT_VOIT(7, rb); MT_VOIT(8, geste); MT_VOIT(9, recentrer);
        MT_VOIT(10, menu); MT_VOIT(11, mesures); MT_VOIT(12, gauche); MT_VOIT(13, haut); MT_VOIT(14, droite); MT_VOIT(15, bas);
        verifier(ok, "manette de la Switch : chaque bouton fait ce que dit son nom, même appuyé très vite");
        mtAppui(0, 3); verifier(!IN.menu && !IN.a && !IN.b, "Y n'ouvre plus le menu (X et Y étaient inversés)");
        mtAppui(0, 8); int un = IN.geste; mtAppui(0, 8); verifier(un && IN.geste, "ZL deux fois de suite : deux appuis");
        mtBouton(0, 1, 1); mtLire(); verifier(IN.courir, "B tenu : courir"); mtBouton(0, 1, 0); mtLire(); verifier(!IN.courir, "B relâché : on marche");
        /* une 2e manette */
        verifier(mtBrancher() && MANETTE == manetteDe(SDL_JoystickInstanceID(MTJ[0])), "une 2e manette branchée ne prend pas la place de la première");
        mtAppui(1, 3); verifier(IN.y && MANETTE == manetteDe(SDL_JoystickInstanceID(MTJ[1])), "seul, la manette qu'on touche est la bonne");
        A_DEUX = 1; mtAppui(0, 0); verifier(!IN.a && MANETTE2 == manetteDe(SDL_JoystickInstanceID(MTJ[0])), "à deux, le A du joueur 2 ne valide pas pour le joueur 1");
        mtAppui(1, 0); verifier(IN.a, "à deux, celui du joueur 1 oui"); A_DEUX = 0;
        mtAppui(0, 0); verifier(IN.a && MANETTE != MANETTE2, "de nouveau seul, chaque manette marche");
        /* les touches choisies */
        int av[ACT_N]; memcpy(av, touches, sizeof av); memcpy(touches, ACT_DEFAUT, sizeof touches);
        toucheChoisir(ACT_Y, BT_X); verifier(touches[ACT_Y] == BT_X && touches[ACT_MENU] == BT_Y, "choisir un bouton déjà pris : les deux actions s'échangent");
        memcpy(touches, ACT_DEFAUT, sizeof touches); touches[ACT_OK] = BT_B; touches[ACT_RETOUR] = BT_A; touches[ACT_GESTE] = BT_ZR; touchesRenommer(touches);
        verifier(touches[ACT_OK] == BT_A && touches[ACT_RETOUR] == BT_B && touches[ACT_COURIR] == BT_B && touches[ACT_GESTE] == BT_ZR, "les touches choisies avant restent sur le même bouton de la manette");
        memcpy(touches, av, sizeof av); mtLire(); MT_SUITE(); }
    case 1:                    /* dans le jeu : X ouvre le menu, le stick y choisit */
        mtAppui(0, 2); if (AT.t < .1f) { IN.menu = 0; return; }
        MT_SUITE();
    case 2: { if (AT.t < .2f) return; verifier(MN.page == PG_MENU, "X ouvre le menu"); pageOuvrir(PG_OPTIONS); MN.sel = 0;
        entreesDebut(); entreesStick(.03f, 0); SDL_JoystickSetVirtualAxis(MTJ[0], 1, 32000); mtLire(); entreesStick(.03f, 1); int s1 = IN.bas; mtLire(); entreesStick(.03f, 1); int s2 = IN.bas, n = 0;
        for (int k = 0; k < 30; k++) { mtLire(); entreesStick(.033f, 1); n += IN.bas; }
        verifier(s1 && !s2 && n >= 4 && n <= 7, "le stick dans un menu : un coup = une ligne, tenu = ça défile"); SDL_Log("[test] stick tenu une seconde : %d lignes", n);
        SDL_JoystickSetVirtualAxis(MTJ[0], 1, 0); mtLire(); entreesStick(.03f, 1);
        SDL_JoystickSetVirtualAxis(MTJ[0], 0, 32000); mtLire(); entreesStick(.03f, 0); verifier(!IN.droite && IN.mx > .9f, "en se promenant, le stick fait marcher");
        mtLire(); entreesStick(.5f, 1); verifier(!IN.droite, "un menu ouvert en marchant : le stick attend de revenir au milieu");
        SDL_JoystickSetVirtualAxis(MTJ[0], 0, 0); mtLire(); entreesStick(.03f, 1); MT_SUITE(); }
    case 3:                    /* le stick, dans la vraie boucle du jeu */
        SDL_JoystickSetVirtualAxis(MTJ[0], 1, 32000); mtLire(); entreesStick(.03f, stickMenu()); verifier(IN.bas, "le stick choisit dans les options"); MT_SUITE();
    case 4: if (AT.t < .1f) return; verifier(MN.page == PG_OPTIONS && MN.sel == 1, "la ligne suivante des options est choisie"); SDL_JoystickSetVirtualAxis(MTJ[0], 1, 0); mtLire(); MN.page = PG_AUCUNE; MT_SUITE();
    case 5: mtAppui(0, 8); verifier(IN.geste, "ZL appuyé en se promenant"); MT_SUITE();
    case 6: if (AT.t < .15f) return; verifier(RG.on, "ZL ouvre la roue des gestes"); mtAppui(0, 3); MT_SUITE();
    case 7: if (AT.t < .15f) return; verifier(!RG.on && photoActif(), "puis Y : le mode photo"); PHO.on = 0;
        combatDemarrer(espIdx("caillourson") >= 0 ? espIdx("caillourson") : 0, 8); ETAT = E_COMBAT; B.etat = B_MENU; B.nev = B.iev = 0; B.intro = 5; OPT.rapide = 0; mtAppui(0, 7); MT_SUITE();
    case 8: if (AT.t < .15f) return; verifier(OPT.rapide == 1, "R en combat : combats rapides"); capture("112a-combat-manette"); MT_SUITE();
    case 9: if (AT.t < .15f) return;
        OPT.rapide = rapide; optionsSauver(); manettesFermer(); for (int i = 0; i < MTN; i++) SDL_JoystickClose(MTJ[i]);
        for (int d = SDL_NumJoysticks() - 1; d >= 0; d--) if (SDL_JoystickIsVirtual(d)) SDL_JoystickDetachVirtual(d);
        MTN = 0; mtLire(); P = garde; P.drapVer++; ETAT = E_MONDE; C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 11.8f); ATH.phase = 0; suivante(); return;
    }
}
#undef MT_SUITE
#undef MT_VOIT
#else
static void autotestManette(void) { suivante(); }
#endif
