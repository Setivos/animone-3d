/* manette.h — les manettes branchées : le bon nom des boutons sur Switch, laquelle mène le joueur 1 ou le joueur 2, et les appuis
   brefs qui ne se perdent plus quand une image est longue (bug signalé par steve, 2026-12-23 : « les touches raccourci marchent
   presque jamais »). Inclus avant entrees.h, qui lit ces manettes. */
#pragma once

#define MAX_MANETTES 8
static SDL_GameController *MANETTE, *MANETTE2;          /* celle du joueur 1 ; celle du joueur 2 (minijeux.h, multi.h) */
static SDL_GameController *MANETTES[MAX_MANETTES];      /* toutes celles qui sont branchées, ouvertes une seule fois ici */
static int A_DEUX;           /* on joue à deux sur la console (main.c) : chacun garde sa manette */

/* ---------------------------------------------------------------- le nom des boutons
   Le SDL de la Switch (devkitPro, 2.28.5) range les boutons d'après leur place sur une manette Xbox : son « A » est le bouton B de la
   Switch, son « X » le bouton Y. Le jeu écrit « Y : photo », « X : la boutique » : on remet chaque nom sur le bouton qui le porte. Les numéros
   sont ceux de son pilote (SDL_sysjoystick.c), les mêmes pour la console, une manette Pro et un Joy-Con seul. */
#define MANETTE_SWITCH "Switch Controller,a:b0,b:b1,x:b2,y:b3,back:b11,start:b10,leftshoulder:b6,rightshoulder:b7,lefttrigger:b8,righttrigger:b9," \
    "leftstick:b4,rightstick:b5,dpleft:b12,dpup:b13,dpright:b14,dpdown:b15,leftx:a0,lefty:a1,rightx:a2,righty:a3,"
static int manetteNommer(int i) {        /* la manette n° i (avant de l'ouvrir) ; < 0 : refusé par SDL */
    char g[40], m[400]; SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(i), g, sizeof g);
    snprintf(m, sizeof m, "%s,%s", g, MANETTE_SWITCH);
    int r = SDL_GameControllerAddMapping(m); if (r < 0) SDL_Log("Manette %d : %s", i, SDL_GetError());
    return r;
}

/* ---------------------------------------------------------------- qui tient quelle manette */
static SDL_JoystickID manetteId(SDL_GameController *g) { return g ? SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g)) : -1; }
static SDL_GameController *manetteDe(SDL_JoystickID id) { for (int i = 0; i < MAX_MANETTES; i++) if (MANETTES[i] && manetteId(MANETTES[i]) == id) return MANETTES[i]; return NULL; }
static void manetteArrivee(int i) {
    if (manetteDe(SDL_JoystickGetDeviceInstanceID(i))) return;
#ifdef __SWITCH__
    static int nommees; if (!nommees) nommees = manetteNommer(i) >= 0;      /* (les 8 ont le même nom) */
#endif
    for (int k = 0; k < MAX_MANETTES; k++) if (!MANETTES[k]) { MANETTES[k] = SDL_GameControllerOpen(i); if (!MANETTE) MANETTE = MANETTES[k]; return; }
}
static void manettePartie(SDL_JoystickID id) {
    SDL_GameController *g = manetteDe(id); if (!g) return;
    for (int i = 0; i < MAX_MANETTES; i++) if (MANETTES[i] == g) MANETTES[i] = NULL;
    if (MANETTE2 == g) MANETTE2 = NULL;
    if (MANETTE == g) { MANETTE = NULL; for (int i = 0; i < MAX_MANETTES && !MANETTE; i++) if (MANETTES[i] != MANETTE2) MANETTE = MANETTES[i]; }
    SDL_GameControllerClose(g);
}
static void manettesFermer(void) { for (int i = 0; i < MAX_MANETTES; i++) if (MANETTES[i]) { SDL_GameControllerClose(MANETTES[i]); MANETTES[i] = NULL; } MANETTE = MANETTE2 = NULL; }
/* la manette du joueur 2 : la première qui n'est pas celle du joueur 1 */
static void manette2Chercher(void) { for (int i = 0; i < MAX_MANETTES && !MANETTE2; i++) if (MANETTES[i] && MANETTES[i] != MANETTE) MANETTE2 = MANETTES[i]; }
/* un événement de cette manette compte-t-il pour le joueur 1 ? « vrai » : un vrai geste (un bouton, un stick bien poussé), pas un stick qui
   tremble. Seul, la dernière manette touchée est la bonne (la Switch en annonce toujours 8, branchées ou non : une manette Pro
   reconnue comme joueur 2 ne faisait rien du tout). À deux, celle du joueur 2 ne touche plus aux menus ni au héros du joueur 1. */
static int manetteJoueur1(SDL_JoystickID id, int vrai) {
    SDL_GameController *g = manetteDe(id);
    if (!g) return 0;
    if (g == MANETTE) return 1;
    if (!vrai) return 0;
    if (A_DEUX) { MANETTE2 = g; return 0; }
    if (g == MANETTE2) MANETTE2 = MANETTE;
    MANETTE = g; return 1;
}

/* ---------------------------------------------------------------- les appuis brefs
   La Switch ne donne que l'état des boutons au moment où on le demande : un appui commencé et fini pendant une longue image n'existait pas.
   Un petit fil le demande 125 fois par seconde ; SDL garde les appuis dans sa file jusqu'à l'image suivante. */
#define APPUI_VIEUX 600      /* (ms) un appui plus vieux (pendant qu'une carte se charge) est oublié */
#ifdef __SWITCH__
static Thread manettesT; static int manettesFil; static SDL_atomic_t manettesArret;
static void manettesBoucle(void *a) { (void)a; while (!SDL_AtomicGet(&manettesArret)) { SDL_JoystickUpdate(); svcSleepThread(8000000); } }
static void manettesLancer(void) {      /* priorité juste au-dessus du jeu : il passe pendant le calcul d'une image */
    if (R_SUCCEEDED(threadCreate(&manettesT, manettesBoucle, NULL, NULL, 0x8000, 0x2B, -2))) { if (R_SUCCEEDED(threadStart(&manettesT))) manettesFil = 1; else threadClose(&manettesT); }
}
static void manettesArreter(void) { if (!manettesFil) return; manettesFil = 0; SDL_AtomicSet(&manettesArret, 1); threadWaitForExit(&manettesT); threadClose(&manettesT); }
#else
static void manettesLancer(void) {}
static void manettesArreter(void) {}
#endif
