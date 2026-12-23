#pragma once
#include "ambiance3d.h"
/* Les musiques du monde 3D (comme mapSong / toWorldSong d'Animone 2D) : bois et grottes, villages, routes, la nuit dehors ;
   une carte peut avoir sa propre musique (« musique » dans contenu/cartes/<id>.json : musiques/<nom>.ogg de l'atelier).
   Avant ces moments d'Animone 2D : les règles par lieu, saison, heure et météo de sons3d.json (ambiance3d.h). */
static int mondeSong = -1;     /* la musique de carte en cours : on la change quand la nuit tombe ou se lève */
static int mapSong(void) {
    int bois = strstr(C.id, "bois") || strstr(C.id, "foret") || strstr(C.id, "grotte"),
        village = strstr(C.id, "bourg") || strstr(C.id, "ville") || strstr(C.id, "village");
    if (bois) return SONG_BOIS;
    if (!C.interieur && estNuit()) return SONG_NUIT;
    if (village || C.interieur) return SONG_VILLAGE;
    return C.region == 3 ? SONG_ARCHIPEL : C.region == 2 ? SONG_BRUME : SONG_ROUTE;      /* les routes de chaque région */
}
static char mondeMus[48];      /* … et celle des règles */
static void toWorldSong(void) {
    mondeSong = mapSong(); snprintf(mondeMus, sizeof mondeMus, "%s", musiqueRegle()); sonsCharger();
    musReprendre = 1;
    if (C.musique[0] || musPerso[mondeSong][0]) setSongNom(C.musique, mondeSong); else setSongNom(mondeMus, mondeSong);
    musReprendre = 0;
}
/* chaque seconde dans le monde : la nuit tombe, il se met à pleuvoir, la saison change → la musique suit */
static void musiqueMondeMaj(void) { if (mondeSong >= 0 && (mapSong() != mondeSong || strcmp(musiqueRegle(), mondeMus))) toWorldSong(); }

/* ---- les vibrations (comme Animone 2D) : Joy-Con sur Switch, manette ou vibreur du téléphone ailleurs */
static float vibreFin = 0;
#ifdef __SWITCH__
static HidVibrationDeviceHandle vibH[2][2]; static int vibPret = 0;
static void vibreEnvoyer(float a) {
    if (!vibPret) { vibPret = 1; hidInitializeVibrationDevices(vibH[0], 2, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld);
        hidInitializeVibrationDevices(vibH[1], 2, HidNpadIdType_No1, HidNpadStyleSet_NpadStandard); }
    HidVibrationValue v[2]; for (int i = 0; i < 2; i++) { v[i].amp_low = a; v[i].freq_low = 160.f; v[i].amp_high = a; v[i].freq_high = 320.f; }
    hidSendVibrationValues(vibH[0], v, 2); hidSendVibrationValues(vibH[1], v, 2);
}
#else
static SDL_Haptic *vibHap = NULL; static int vibPret = 0;
static void vibreEnvoyer(float a) {
    if (a <= 0) return;
    if (MANETTE && SDL_GameControllerRumble(MANETTE, (Uint16)(a * 0xffff), (Uint16)(a * 0xffff), 180) == 0) return;
    if (!vibPret) { vibPret = 1; if (SDL_InitSubSystem(SDL_INIT_HAPTIC) == 0 && SDL_NumHaptics() > 0) { vibHap = SDL_HapticOpen(0); if (vibHap && SDL_HapticRumbleInit(vibHap) != 0) { SDL_HapticClose(vibHap); vibHap = NULL; } } }
    if (vibHap) SDL_HapticRumblePlay(vibHap, a, 160);
}
#endif
/* une petite secousse : force 0 à 1, durée en secondes (capture, coup critique, montée de niveau…) */
static void vibrer(float force, float duree) {
    if (!vibreOn || force <= 0 || AUTOTEST) return;
    float a = force * vibreForce; if (a > 1) a = 1;
    vibreEnvoyer(a); vibreFin = duree;
}
static void vibreMaj(float dt) {        /* chaque image : on arrête la vibration à la fin (Switch : il faut l'arrêter soi-même) */
    if (vibreFin <= 0) return;
    vibreFin -= dt;
#ifdef __SWITCH__
    if (vibreFin <= 0) vibreEnvoyer(0);
#endif
}
