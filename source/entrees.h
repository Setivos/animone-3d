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
    float glisseX;           /* pareil, de gauche (-) à droite (+) : tourner la caméra du mode photo, un modèle (apercu3d.h) */
    int geste;               /* la roue des gestes (ZL, clic du stick gauche, G au clavier) */
    int fleches;             /* tenu : une flèche du clavier ou de la croix (elles règlent le mode photo, sans bouger la caméra) */
    int balaye;              /* un doigt a balayé l'écran à l'horizontale : 1 = vers la gauche (la page d'après), -1 = vers la droite */
    int zoom, recentrer;     /* caméra : changer de cran de zoom, revenir derrière le joueur (appuyés à cette image) */
    float zoomPlus;          /* zoom libre à cette image (molette, pincement) : > 0 plus loin, < 0 plus près (en log de la distance) */
    float zoomTenu;          /* zoom libre tenu (-1..1 : + / - du clavier, stick droit haut / bas, boutons à l'écran) : > 0 plus loin */
    int courir;              /* tenu : Maj, B, stick ou doigt poussé à fond */
    int quitter;
    int lb, rb;              /* L et R appuyés à cette image (Page préc. / Page suiv. au clavier) : changer de page, d'édition */
    char texte[32]; int ntexte, effacer;   /* une saisie de texte en cours (saisieStart, ecran2d.h) : les lettres tapées, la touche Effacer */
} Entrees;
static int SAISIE_ON;        /* une saisie de texte est ouverte : les lettres du clavier ne sont plus des commandes */
static Entrees IN;
static int MESURES; static float IPS;     /* les mesures à l'écran (main.c, mesuresDessiner) */
static int GAUCHER, GAUCHER_OPT;          /* Options : gaucher (au doigt, le bâton à droite et le bouton A à gauche) */
static int AUTOTEST;         /* un scénario de test joue à la place du joueur */

/* les touches de la manette (Options → Touches de la manette, comme Animone 2D) : chaque action a son bouton.
   « + » ouvre toujours le menu et « - » les mesures ; L et R tenus tournent toujours la caméra. */
enum { BT_A, BT_B, BT_X, BT_Y, BT_L, BT_R, BT_ZL, BT_ZR, BT_PLUS, BT_MOINS, BT_N };
static const char *BT_NOM[BT_N] = {"A", "B", "X", "Y", "L", "R", "ZL", "ZR", "+", "-"};
enum { ACT_OK, ACT_RETOUR, ACT_MENU, ACT_Y, ACT_LB, ACT_RB, ACT_COURIR, ACT_GESTE, ACT_N };
static const char *ACT_NOM[ACT_N] = {"Valider / parler", "Retour", "Menu", "Action Y", "Onglet gauche", "Onglet droit", "Courir (maintenu)", "Gestes"};
static const int ACT_DEFAUT[ACT_N] = {BT_A, BT_B, BT_X, BT_Y, BT_L, BT_R, BT_B, BT_ZL};
static int touches[ACT_N] = {BT_A, BT_B, BT_X, BT_Y, BT_L, BT_R, BT_B, BT_ZL};
static int toucheAttend = -1, toucheVue = -1;    /* on attend le nouveau bouton de cette action ; le dernier bouton appuyé */
static int btDepuisSDL(int b) {
    switch (b) {
    case SDL_CONTROLLER_BUTTON_A: return BT_A; case SDL_CONTROLLER_BUTTON_B: return BT_B; case SDL_CONTROLLER_BUTTON_X: return BT_X;
    case SDL_CONTROLLER_BUTTON_Y: return BT_Y; case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return BT_L; case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return BT_R;
    case SDL_CONTROLLER_BUTTON_START: return BT_PLUS; case SDL_CONTROLLER_BUTTON_BACK: return BT_MOINS;
    }
    return -1;
}
static int btTenu(int bt) {          /* ce bouton est-il tenu ? (ZL et ZR sont des gâchettes) */
    if (!MANETTE) return 0;
    if (bt == BT_ZL) return SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000;
    if (bt == BT_ZR) return SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
    static const int SDLB[BT_N] = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
        SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, -1, -1, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK};
    return bt >= 0 && bt < BT_N && SDLB[bt] >= 0 && SDL_GameControllerGetButton(MANETTE, SDLB[bt]);
}
/* les touches choisies avant la version où les boutons de la Switch ont repris leur vrai nom (manette.h) : elles restent sur le même
   bouton de la manette, donc A et B, X et Y changent de nom ; une touche de départ reste celle de départ */
static void touchesRenommer(int *t) {
    static const int VRAI[BT_N] = {BT_B, BT_A, BT_Y, BT_X, BT_L, BT_R, BT_ZL, BT_ZR, BT_PLUS, BT_MOINS};
    for (int k = 0; k < ACT_N; k++) if (t[k] != ACT_DEFAUT[k]) t[k] = VRAI[t[k]];
}
/* une action prend ce bouton ; l'action qui l'avait prend l'ancien (sinon un appui ferait les deux). Courir se tient : il peut partager. */
static void toucheChoisir(int act, int bt) {
    if (act != ACT_COURIR) for (int k = 0; k < ACT_N; k++) if (k != act && k != ACT_COURIR && touches[k] == bt) touches[k] = touches[act];
    touches[act] = bt;
}
static int gachettes[2];             /* ZL et ZR enfoncées à l'image d'avant (un appui = un passage du seuil) */
static void entreesBouton(int bt) {   /* un bouton appuyé : les actions qui l'ont */
    if (bt < 0) return;
    toucheVue = bt;
    if (toucheAttend >= 0) return;                 /* on choisit une touche : ce bouton ne fait rien d'autre */
    if (bt == touches[ACT_OK]) IN.a = 1;
    if (bt == touches[ACT_RETOUR]) IN.b = 1;
    if (bt == touches[ACT_MENU] || bt == BT_PLUS) IN.menu = 1;
    if (bt == touches[ACT_Y]) IN.y = 1;
    if (bt == touches[ACT_LB]) IN.lb = 1;
    if (bt == touches[ACT_RB]) IN.rb = 1;
    if (bt == touches[ACT_GESTE]) IN.geste = 1;
    if (bt == BT_MOINS) IN.mesures = 1;
}

/* le tactile : bâton virtuel à gauche, caméra à droite, et les touches brèves */
static struct { SDL_FingerID id; int actif, cote, pince; float x0, y0, x, y; Uint32 t0; float bouge; } DOIGTS[4];
static float PINCE_D;        /* l'écart des deux doigts qui pincent, à l'événement d'avant (pixels) */
/* deux doigts qui pincent : l'écart entre eux (0 s'il n'y en a pas deux) */
static float pinceEcart(void) {
    int a = -1, b = -1;
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].pince) { if (a < 0) a = i; else if (b < 0) b = i; }
    if (b < 0) return 0;
    float dx = DOIGTS[a].x - DOIGTS[b].x, dy = DOIGTS[a].y - DOIGTS[b].y;
    return sqrtf(dx * dx + dy * dy);
}
static int GRAND_OPT = -1;   /* Options → Taille de l'interface (0 normale, 1 grande, -1 pas choisie) : un doigt ne la change plus une fois choisie */
static int TACTILE;          /* un doigt a touché l'écran : on montre les boutons tactiles */
/* le jeu passe derrière une autre appli puis revient (Android : bouton Accueil, puis l'icône : le jeu reprend, il n'est pas
   relancé) : FOND_DEPUIS = quand il est parti, FOND_REVENU = combien de millisecondes il est resté derrière (nas.h, main.c) */
static Uint32 FOND_DEPUIS = 0, FOND_REVENU = 0;

static void entreesEvenement(SDL_Event *e) {
    switch (e->type) {
    case SDL_QUIT: IN.quitter = 1; break;
    case SDL_APP_WILLENTERBACKGROUND: FOND_DEPUIS = SDL_GetTicks(); if (!FOND_DEPUIS) FOND_DEPUIS = 1; break;
    case SDL_APP_DIDENTERFOREGROUND: if (FOND_DEPUIS) { FOND_REVENU = SDL_GetTicks() - FOND_DEPUIS; if (!FOND_REVENU) FOND_REVENU = 1; FOND_DEPUIS = 0; } break;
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
        case SDLK_g: IN.geste = 1; break;
        case SDLK_F3: IN.mesures = 1; break;
        }
        break;
    case SDL_TEXTINPUT:
        if (SAISIE_ON) { size_t l = strlen(e->text.text); if (IN.ntexte + (int)l < (int)sizeof IN.texte) { memcpy(IN.texte + IN.ntexte, e->text.text, l); IN.ntexte += (int)l; IN.texte[IN.ntexte] = 0; } }
        break;
    case SDL_CONTROLLERDEVICEADDED: manetteArrivee(e->cdevice.which); break;
    case SDL_CONTROLLERDEVICEREMOVED: manettePartie(e->cdevice.which); break;
    case SDL_CONTROLLERBUTTONDOWN:
        if (!manetteJoueur1(e->cbutton.which, 1) || (Sint32)(SDL_GetTicks() - e->cbutton.timestamp) > APPUI_VIEUX) break;
        switch (e->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: IN.zoom = 1; break;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: IN.geste = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: IN.haut = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: IN.bas = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: IN.gauche = 1; break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: IN.droite = 1; break;
        default: entreesBouton(btDepuisSDL(e->cbutton.button)); break;
        }
        break;
    case SDL_CONTROLLERAXISMOTION:
        if (!manetteJoueur1(e->caxis.which, abs(e->caxis.value) > 16000)) break;
        if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
            int k = e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT, en = e->caxis.value > 16000;
            if (en && !gachettes[k]) { entreesBouton(k ? BT_ZR : BT_ZL); if (k && toucheAttend < 0) IN.recentrer = 1; }   /* ZR : aussi recentrer la caméra */
            gachettes[k] = en;
        }
        break;
    case SDL_FINGERDOWN: {
        if (!TACTILE) { TACTILE = 1; UI_GRAND = GRAND_OPT != 0; }
        for (int i = 0; i < 4; i++) if (!DOIGTS[i].actif) {
            float x = e->tfinger.x * ECR_L, y = e->tfinger.y * ECR_H;
            DOIGTS[i].actif = 1; DOIGTS[i].id = e->tfinger.fingerId; DOIGTS[i].x0 = DOIGTS[i].x = x; DOIGTS[i].y0 = DOIGTS[i].y = y;
            DOIGTS[i].t0 = SDL_GetTicks(); DOIGTS[i].bouge = 0; DOIGTS[i].cote = GAUCHER ? (x > ECR_L * 0.55f ? 0 : 1) : (x < ECR_L * 0.45f ? 0 : 1);
            DOIGTS[i].pince = 0;
            /* un 2e doigt : pincer pour zoomer, si les deux sont du côté de la caméra ou posés presque ensemble */
            for (int j = 0; j < 4; j++) if (j != i && DOIGTS[j].actif && !DOIGTS[j].pince &&
                    ((DOIGTS[j].cote == 1 && DOIGTS[i].cote == 1) || DOIGTS[i].t0 - DOIGTS[j].t0 < 250)) {
                DOIGTS[i].pince = DOIGTS[j].pince = 1; PINCE_D = pinceEcart(); break;
            }
            break;
        }
        break; }
    case SDL_FINGERMOTION:
        for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].id == e->tfinger.fingerId) {
            float x = e->tfinger.x * ECR_L, y = e->tfinger.y * ECR_H;
            DOIGTS[i].bouge += fabsf(x - DOIGTS[i].x) + fabsf(y - DOIGTS[i].y); IN.glisse += y - DOIGTS[i].y; IN.glisseX += x - DOIGTS[i].x; DOIGTS[i].x = x; DOIGTS[i].y = y;
            if (DOIGTS[i].pince) {           /* pincer : les doigts s'écartent = plus près, se resserrent = plus loin */
                float d = pinceEcart();
                if (d > 1 && PINCE_D > 1) IN.zoomPlus -= logf(d / PINCE_D);
                PINCE_D = d;
            }
        }
        break;
    case SDL_FINGERUP:
        for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].id == e->tfinger.fingerId) {
            /* un toucher : le doigt n'a presque pas bougé (5 % de la hauteur de l'écran : un doigt tremble), pas trop long */
            if (!DOIGTS[i].pince && DOIGTS[i].bouge < ECR_H * .05f && SDL_GetTicks() - DOIGTS[i].t0 < 700) {
                IN.tap = 1; IN.tx = DOIGTS[i].x; IN.ty = DOIGTS[i].y;
                static Uint32 dernierDroite;   /* double toucher à droite : recentrer la caméra */
                if (DOIGTS[i].cote == 1) { if (SDL_GetTicks() - dernierDroite < 350) IN.recentrer = 1; dernierDroite = SDL_GetTicks(); }
            }
            { float dx = e->tfinger.x * ECR_L - DOIGTS[i].x0, dy = e->tfinger.y * ECR_H - DOIGTS[i].y0;
              if (!DOIGTS[i].pince && fabsf(dx) > ECR_H * .14f && fabsf(dx) > 2 * fabsf(dy) && SDL_GetTicks() - DOIGTS[i].t0 < 900) IN.balaye = dx < 0 ? 1 : -1; }
            DOIGTS[i].actif = 0;
        }
        break;
    case SDL_MOUSEWHEEL: IN.zoomPlus -= e->wheel.y * 0.12f; break;     /* la molette vers l'avant : plus près */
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
    IN.a = IN.b = IN.menu = IN.y = IN.haut = IN.bas = IN.gauche = IN.droite = IN.tap = 0; IN.glisse = IN.glisseX = 0; IN.balaye = 0; IN.geste = 0;
    IN.zoom = IN.recentrer = IN.mesures = 0; IN.zoomPlus = 0;
    IN.lb = IN.rb = 0; IN.ntexte = 0; IN.texte[0] = 0; IN.effacer = 0;
}
/* le stick gauche dans un menu : un coup de stick = un appui sur la croix, tenu = ça défile (le jeu ne lisait que la croix).
   « menu » : un menu est ouvert (stickMenu, main.c) ; ouvert avec le stick déjà poussé (on marchait), on attend qu'il revienne au milieu. */
static void entreesStick(float dt, int menu) {
    static int dir, bloque; static float rep;
    float x = 0, y = 0;
    if (MANETTE) { x = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f; y = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f; }
    float s = dir ? .4f : .6f;                    /* (deux seuils : un stick qui tremble ne compte pas deux fois) */
    int d = fabsf(x) > fabsf(y) ? (x < -s ? 3 : x > s ? 4 : 0) : (y < -s ? 1 : y > s ? 2 : 0);
    if (!menu) { bloque = d != 0; dir = d; return; }
    if (bloque) { if (!d) bloque = dir = 0; return; }
    int coup = 0;
    if (d != dir) { dir = d; rep = .38f; coup = d; }
    else if (d && (rep -= dt) <= 0) { rep = .12f; coup = d; }
    if (coup == 1) IN.haut = 1; if (coup == 2) IN.bas = 1; if (coup == 3) IN.gauche = 1; if (coup == 4) IN.droite = 1;
}
/* après les événements : les commandes « tenues » */
static void entreesTenues(void) {
    IN.mx = IN.my = IN.cam = 0; IN.courir = 0; IN.zoomTenu = 0;
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    if (k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT]) IN.courir = 1;
    if (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) IN.mx -= 1;
    if (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) IN.mx += 1;
    if (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) IN.my -= 1;
    if (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) IN.my += 1;
    if (k[SDL_SCANCODE_Q]) IN.cam -= 1;
    if (k[SDL_SCANCODE_E]) IN.cam += 1;
    if (!SAISIE_ON) {                /* + et - (aussi ceux du pavé numérique) : zoomer, dézoomer */
        if (k[SDL_GetScancodeFromKey(SDLK_EQUALS)] || k[SDL_GetScancodeFromKey(SDLK_PLUS)] || k[SDL_SCANCODE_KP_PLUS]) IN.zoomTenu -= 1;
        if (k[SDL_GetScancodeFromKey(SDLK_MINUS)] || k[SDL_SCANCODE_KP_MINUS]) IN.zoomTenu += 1;
    }
    IN.fleches = k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_A] || k[SDL_SCANCODE_D] || k[SDL_SCANCODE_W] || k[SDL_SCANCODE_S];
    if (MANETTE) for (int b = SDL_CONTROLLER_BUTTON_DPAD_UP; b <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT; b++) if (SDL_GameControllerGetButton(MANETTE, (SDL_GameControllerButton)b)) IN.fleches = 1;
    if (MANETTE) {
        for (int k = 0; k < 2; k++) if (!btTenu(k ? BT_ZR : BT_ZL)) gachettes[k] = 0;      /* (relâchée sans qu'on l'ait vu : le prochain appui compte) */
        float sx = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f, sy = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f;
        if (fabsf(sx) > 0.2f || fabsf(sy) > 0.2f) { IN.mx += sx; IN.my += sy; }
        if (sx * sx + sy * sy > 0.96f * 0.96f) IN.courir = 1;      /* stick poussé à fond */
        if (btTenu(touches[ACT_COURIR])) IN.courir = 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) IN.mx -= 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) IN.mx += 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_UP)) IN.my -= 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) IN.my += 1;
        float rx = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.f;
        if (fabsf(rx) > 0.2f) IN.cam += rx;
        float ry = SDL_GameControllerGetAxis(MANETTE, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.f;
        if (fabsf(ry) > 0.3f) IN.zoomTenu += ry;                   /* stick droit vers le haut : plus près ; vers le bas : plus loin */
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) IN.cam -= 1;
        if (SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) IN.cam += 1;
    }
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && !DOIGTS[i].pince && DOIGTS[i].bouge > 10 * ECH) {
        float dx = DOIGTS[i].x - DOIGTS[i].x0, dy = DOIGTS[i].y - DOIGTS[i].y0, r = 70 * ECH;
        if (DOIGTS[i].cote == 0) { IN.mx += clampf(dx / r, -1, 1); IN.my += clampf(dy / r, -1, 1); if (dx * dx + dy * dy > 1.6f * r * 1.6f * r) IN.courir = 1; }
        else IN.cam += clampf(dx / (120 * ECH), -1.5f, 1.5f);
    }
    float l = sqrtf(IN.mx * IN.mx + IN.my * IN.my); if (l > 1) { IN.mx /= l; IN.my /= l; }
    IN.cam = clampf(IN.cam, -1.5f, 1.5f); IN.zoomTenu = clampf(IN.zoomTenu, -1, 1);
}
/* faire défiler une liste au doigt : le nombre de lignes (hautes de « pas » pixels) à remonter (+) ou descendre (-) à cette image.
   Un doigt lent (des images sans mouvement) garde ce qu'il a déjà fait ; levé, on repart de zéro. */
static int glisseLignes(float pas) {
    static float acc; int pose = 0, n = 0;
    for (int i = 0; i < 4; i++) pose |= DOIGTS[i].actif;
    if (!pose && !IN.glisse) { acc = 0; return 0; }
    acc += IN.glisse;
    while (acc > pas) { acc -= pas; n++; }
    while (acc < -pas) { acc += pas; n--; }
    return n;
}
/* un toucher dans ce rectangle à cette image ? */
static int touche(float x, float y, float w, float h) {
    return IN.tap && IN.tx >= x && IN.tx <= x + w && IN.ty >= y && IN.ty <= y + h;
}
