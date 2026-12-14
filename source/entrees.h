/* entrees.h — clavier, manette (Switch, PC), écran tactile (téléphone) : tout devient les mêmes commandes */
#pragma once

typedef struct {
    float mx, my;            /* se déplacer (-1..1) */
    float cam;               /* tourner la caméra (-1..1) */
    int a, b, menu, y;       /* appuyés à cette image (y : la touche Y de la manette, E au clavier) */
    int mesures;             /* afficher/cacher les mesures (images par seconde, dessin) : bouton « - » ou F3 */
    int haut, bas, gauche, droite;   /* flèches appuyées à cette image (menus) */
    int tap; float tx, ty;   /* un toucher bref à cette image (pixels) */
    float glisse;            /* un doigt qui glisse vers le bas (+) ou le haut (-) à cette image (pixels) : faire défiler une liste */
    int zoom, recentrer;     /* caméra : changer de cran de zoom, revenir derrière le joueur (appuyés à cette image) */
    int courir;              /* tenu : Maj, B, stick ou doigt poussé à fond */
    int quitter;
    int lb, rb;              /* L et R appuyés à cette image (Page préc. / Page suiv. au clavier) : changer de page, d'édition */
    char texte[32]; int ntexte, effacer;   /* une saisie de texte en cours (saisieStart, ecran2d.h) : les lettres tapées, la touche Effacer */
} Entrees;
static int SAISIE_ON;        /* une saisie de texte est ouverte : les lettres du clavier ne sont plus des commandes */
static Entrees IN;
static int MESURES; static float IPS;     /* les mesures à l'écran (main.c, mesuresDessiner) */
static SDL_GameController *MANETTE;
static int GAUCHER, GAUCHER_OPT;          /* Options : gaucher (au doigt, le bâton à droite et le bouton A à gauche) */
static int AUTOTEST;         /* un scénario de test joue à la place du joueur */

/* le tactile : bâton virtuel à gauche, caméra à droite, et les touches brèves */
static struct { SDL_FingerID id; int actif, cote; float x0, y0, x, y; Uint32 t0; float bouge; } DOIGTS[4];
static int TACTILE;          /* un doigt a touché l'écran : on montre les boutons tactiles */

static void entreesEvenement(SDL_Event *e) {
    switch (e->type) {
    case SDL_QUIT: IN.quitter = 1; break;
    case SDL_WINDOWEVENT:
        if (e->window.event == SDL_WINDOWEVENT_SIZE_CHANGED) SDL_GL_GetDrawableSize(WIN, &ECR_L, &ECR_H);
        break;
    case SDL_KEYDOWN:
        if (SAISIE_ON && e->key.keysym.sym == SDLK_BACKSPACE) { IN.effacer = 1; break; }
        if (e->key.repeat) break;
        if (SAISIE_ON && e->key.keysym.sym != SDLK_RETURN && e->key.keysym.sym != SDLK_ESCAPE && e->key.keysym.sym != SDLK_KP_ENTER) break;
        switch (e->key.keysym.sym) {
        case SDLK_PAGEUP: IN.lb = 1; break;
        case SDLK_PAGEDOWN: IN.rb = 1; break;
        case SDLK_RETURN: case SDLK_SPACE: case SDLK_z: IN.a = 1; break;
        case SDLK_ESCAPE: case SDLK_BACKSPACE: case SDLK_x: IN.b = 1; break;
        case SDLK_m: case SDLK_TAB: IN.menu = 1; break;
        case SDLK_UP: case SDLK_w: IN.haut = 1; break;
        case SDLK_DOWN: case SDLK_s: IN.bas = 1; break;
        case SDLK_LEFT: case SDLK_a: IN.gauche = 1; break;
        case SDLK_RIGHT: case SDLK_d: IN.droite = 1; break;
        case SDLK_AC_BACK: IN.b = 1; break;
        case SDLK_c: IN.recentrer = 1; break;
        case SDLK_e: IN.y = 1; break;
        case SDLK_r: IN.zoom = 1; break;
        case SDLK_F3: IN.mesures = 1; break;
        }
        break;
    case SDL_TEXTINPUT:
        if (SAISIE_ON) { size_t l = strlen(e->text.text); if (IN.ntexte + (int)l < (int)sizeof IN.texte) { memcpy(IN.texte + IN.ntexte, e->text.text, l); IN.ntexte += (int)l; IN.texte[IN.ntexte] = 0; } }
        break;
    case SDL_CONTROLLERDEVICEADDED: if (!MANETTE) MANETTE = SDL_GameControllerOpen(e->cdevice.which); break;
    case SDL_CONTROLLERDEVICEREMOVED:
        if (MANETTE && !SDL_GameControllerGetAttached(MANETTE)) { SDL_GameControllerClose(MANETTE); MANETTE = NULL; }
        break;
    case SDL_CONTROLLERBUTTONDOWN:
        switch (e->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_A: IN.a = 1; break;
        case SDL_CONTROLLER_BUTTON_BACK: IN.mesures = 1; break;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: IN.zoom = 1; break;
        case SDL_CONTROLLER_BUTTON_B: IN.b = 1; break;
        case SDL_CONTROLLER_BUTTON_Y: IN.y = 1; break;
        case SDL_CONTROLLER_BUTTON_START: case SDL_CONTROLLER_BUTTON_X: IN.menu = 1; break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: IN.lb = 1; break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: IN.rb = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: IN.haut = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: IN.bas = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: IN.gauche = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: IN.droite = 1; break;
        }
        break;
    case SDL_FINGERDOWN: {
        TACTILE = 1; UI_GRAND = 1;
        for (int i = 0; i < 4; i++) if (!DOIGTS[i].actif) {
            float x = e->tfinger.x * ECR_L, y = e->tfinger.y * ECR_H;
            DOIGTS[i].actif = 1; DOIGTS[i].id = e->tfinger.fingerId; DOIGTS[i].x0 = DOIGTS[i].x = x; DOIGTS[i].y0 = DOIGTS[i].y = y;
            DOIGTS[i].t0 = SDL_GetTicks(); DOIGTS[i].bouge = 0; DOIGTS[i].cote = GAUCHER ? (x > ECR_L * 0.55f ? 0 : 1) : (x < ECR_L * 0.45f ? 0 : 1);
            break;
        }
        break; }
    case SDL_FINGERMOTION:
        for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].id == e->tfinger.fingerId) {
            float x = e->tfinger.x * ECR_L, y = e->tfinger.y * ECR_H;
            DOIGTS[i].bouge += fabsf(x - DOIGTS[i].x) + fabsf(y - DOIGTS[i].y); IN.glisse += y - DOIGTS[i].y; DOIGTS[i].x = x; DOIGTS[i].y = y;
        }
        break;
    case SDL_FINGERUP:
        for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].id == e->tfinger.fingerId) {
            /* un toucher : le doigt n'a presque pas bougé (5 % de la hauteur de l'écran : un doigt tremble), pas trop long */
            if (DOIGTS[i].bouge < ECR_H * .05f && SDL_GetTicks() - DOIGTS[i].t0 < 700) {
                IN.tap = 1; IN.tx = DOIGTS[i].x; IN.ty = DOIGTS[i].y;
                static Uint32 dernierDroite;   /* double toucher à droite : recentrer la caméra */
                if (DOIGTS[i].cote == 1) { if (SDL_GetTicks() - dernierDroite < 350) IN.recentrer = 1; dernierDroite = SDL_GetTicks(); }
            }
            DOIGTS[i].actif = 0;
        }
        break;
    case SDL_MOUSEWHEEL: if (e->wheel.y) IN.zoom = 1; break;
    case SDL_CONTROLLERAXISMOTION:   /* ZR : recentrer la caméra (au moment où on l'enfonce) */
        if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
            static int enfonce; int maintenant = e->caxis.value > 16000;
            if (maintenant && !enfonce) IN.recentrer = 1;
            enfonce = maintenant;
        }
        break;
    case SDL_MOUSEBUTTONUP:
        if (e->button.which != SDL_TOUCH_MOUSEID && e->button.button == SDL_BUTTON_LEFT) {
            int w, h; SDL_GetWindowSize(WIN, &w, &h);
            IN.tap = 1; IN.tx = e->button.x * (float)ECR_L / w; IN.ty = e->button.y * (float)ECR_H / h;
        }
        break;
    }
}
/* au début de chaque image */
static void entreesDebut(void) {
    IN.a = IN.b = IN.menu = IN.y = IN.haut = IN.bas = IN.gauche = IN.droite = IN.tap = 0; IN.glisse = 0;
    IN.zoom = IN.recentrer = IN.mesures = 0;
    IN.lb = IN.rb = 0; IN.ntexte = 0; IN.texte[0] = 0; IN.effacer = 0;
}
/* après les événements : les commandes « tenues » */
static void entreesTenues(void) {
    IN.mx = IN.my = IN.cam = 0; IN.courir = 0;
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    if (k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT]) IN.courir = 1;
    if (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) IN.mx -= 1;
    if (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) IN.mx += 1;
    if (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) IN.my -= 1;
    if (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) IN.my += 1;
    if (k[SDL_SCANCODE_Q]) IN.cam -= 1;
    if (k[SDL_SCANCODE_E]) IN.cam += 1;
    if (MANETTE) {
        float sx = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f, sy = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f;
        if (fabsf(sx) > 0.2f || fabsf(sy) > 0.2f) { IN.mx += sx; IN.my += sy; }
        if (sx * sx + sy * sy > 0.96f * 0.96f) IN.courir = 1;      /* stick poussé à fond */
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_B)) IN.courir = 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) IN.mx -= 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) IN.mx += 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_UP)) IN.my -= 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) IN.my += 1;
        float rx = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.f;
        if (fabsf(rx) > 0.2f) IN.cam += rx;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) IN.cam -= 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) IN.cam += 1;
    }
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].bouge > 10 * ECH) {
        float dx = DOIGTS[i].x - DOIGTS[i].x0, dy = DOIGTS[i].y - DOIGTS[i].y0, r = 70 * ECH;
        if (DOIGTS[i].cote == 0) { IN.mx += clampf(dx / r, -1, 1); IN.my += clampf(dy / r, -1, 1); if (dx * dx + dy * dy > 1.6f * r * 1.6f * r) IN.courir = 1; }
        else IN.cam += clampf(dx / (120 * ECH), -1.5f, 1.5f);
    }
    float l = sqrtf(IN.mx * IN.mx + IN.my * IN.my); if (l > 1) { IN.mx /= l; IN.my /= l; }
    IN.cam = clampf(IN.cam, -1.5f, 1.5f);
}
/* un toucher dans ce rectangle à cette image ? */
static int touche(float x, float y, float w, float h) {
    return IN.tap && IN.tx >= x && IN.tx <= x + w && IN.ty >= y && IN.ty <= y + h;
}
