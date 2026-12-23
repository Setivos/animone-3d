#pragma once
/* sons3d.h — les bruitages et musiques d'Animone 2D branchés sur le monde 3D (audio.h, audio3d.h).
   Animone 2D appelle sfx_* à chaque endroit ; ici on garde un seul point d'appui par sorte de chose :
   - l'interface : une touche dans un menu, une question, un dialogue (sonsInterface, avant la mise à jour) ;
   - ce qui change d'une image à l'autre (sonsApres) : la carte (porte + musique), le début et la fin d'un combat,
     la victoire, l'évolution, l'écran titre, les pas, les herbes, l'eau ;
   - les événements du combat (combatSon, appelé par combatMaj) ;
   - les drapeaux posés (sonDrapeau, appelé par poserDrap) : quête finie, médaille, coffre, objet ramassé, badge.
   Les écrans recopiés d'Animone 2D (Duel, dialogues de ecran2d.h) jouent leurs sons eux-mêmes. */

/* un menu, une liste ou une question est à l'écran : les flèches, A et B font leur petit bruit */
static int uiOuverte(void) {
    if (cartesActif()) return 0;                 /* le Duel (recopié d'Animone 2D) a ses sons */
    switch (ETAT) {
    case E_TITRE: case E_CHOIX: case E_ENLIGNE: return 1;
    case E_COMBAT: return B.etat == B_MENU || B.etat == B_ATTAQUES || B.etat == B_EQUIPE || B.etat == B_OUBLIER || B.etat == B_DUO || B.etat == B_RENFORT;
    case E_MONDE: return MN.page || albumActif() || missionsActif() || raidActif() || H.carnet || H.noeud || V.choix || V.calin || DEC.on || RC.etat != RC_RIEN;
    }
    return 0;
}
/* le stick gauche choisit-il dans un menu ? (sinon il fait marcher le héros, ou l'écran le lit lui-même : roue des gestes, mode photo, une partie) */
static int stickMenu(void) {
    if (ETAT != E_MONDE) return 1;
    if (cartesActif()) return 1;
    if (photoActif() || emotesActif()) return 0;
    if (minijeuActif()) return MG.etat != MJE_JEU;
    if (jeux3dActif()) return JX.etat != JX_JEU;
    return uiOuverte();
}
static void sonsInterface(void) {
    if (ETAT == E_MONDE && M.nlignes && !cartesActif()) { if (IN.a || IN.tap) sfx_text(); return; }   /* la ligne suivante */
    if (ETAT == E_MONDE && !MN.page && IN.menu && !uiOuverte()) { sfx_menu(); return; }               /* le menu s'ouvre */
    if (!uiOuverte()) return;
    if (IN.b) sfx_back();
    else if (IN.a || IN.tap) sfx_ok();
    else if (IN.haut || IN.bas || IN.gauche || IN.droite) sfx_move();
}

/* le cri d'un Animone (son espèce, son premier type) */
static void sonCri(int esp) { if (esp >= 0 && esp < NESP) sfx_cri(ESP[esp].id, ESP[esp].ntypes ? ESP[esp].types[0] : ""); }

/* les événements du combat, au moment où ils se montrent */
static void combatSon(const Ev *e) {
    combatVisages(e);                /* les visages du héros et du dresseur (voix.h) */
    switch (e->type) {
    case EV_COUP: sfx_hit(e->val); if (e->cote == 0) vibrer(e->val ? 0.8f : 0.45f, e->val ? 0.25f : 0.12f); break;
    case EV_PV: if (e->val > (int)(B.pvCible[e->cote] + .5f)) sfx_heal(); break;
    case EV_KO: sfx_faint(); break;
    case EV_BULLE: sfx_throw(); break;
    case EV_SECOUE: sfx_wobble(); break;
    case EV_PRIS: sfx_capture(); vibrer(0.9f, 0.35f); setSong(SONG_VICTOIRE); break;
    case EV_RATE: sfx_pop(); break;
    case EV_ETAT: sfx_stat(e->val == 0); break;
    case EV_INTIM: sfx_stat(0); break;
    case EV_CHANGE: sfx_pop(); sonCri(P.equipe[e->val].esp); break;
    case EV_ENVOI: sfx_pop(); sonCri(B.adv[e->val].esp); break;
    case EV_ALLIE: sfx_pop(); sonCri(B.allies[e->val].esp); break;
    case EV_APPREND: sfx_level(); break;
    case EV_MSG:
        if (strstr(e->txt, "monte au niveau")) { sfx_level(); vibrer(0.4f, 0.15f); }
        else if (strstr(e->txt, "prends la fuite")) sfx_run();
        else if (strstr(e->txt, "ça rate") || strstr(e->txt, "évite")) sfx_miss();
        else if (strstr(e->txt, " augmente !") || strstr(e->txt, " monte beaucoup")) sfx_stat(1);
        else if (strstr(e->txt, " baisse !")) sfx_stat(0);
        break;
    }
}

/* un drapeau posé : ce qui vient d'arriver dans le monde */
static void sonDrapeau(const char *d) {
    if (AUTOTEST) return;
    size_t n = strlen(d);
    if (!strncmp(d, "quete:", 6) && n > 6 && !strcmp(d + n - 6, ":finie")) sfx_quete();
    else if (!strncmp(d, "succes:", 7)) sfx_succes();
    else if (!strncmp(d, "coffre:", 7)) sfx_coffre();
    else if (!strncmp(d, "objet:", 6) || !strncmp(d, "arbuste:", 8)) sfx_item();
    else if (!strncmp(d, "badge-", 6)) sfx_capture();
}

/* ce qui a changé pendant l'image : musiques et bruits du monde */
static struct { int etat, init, caseX, caseZ, issue, surf, feux; char carte[40]; float pas; } SON = {.etat = -1};
/* un jeu, un duel ou un mini-jeu est en cours : sa musique à lui reste (il rappelle celle de la carte en partant) */
static int sonsJeuEnCours(void) { return cartesActif() || JX.etat != JX_RIEN || MG.etat != MJE_AUCUN; }
static void sonsApres(float dt) {
    if (ETAT != E_MONDE || cartesActif()) ambianceMaj(dt, 0, 0, 0, 0);      /* en combat, au titre : l'ambiance s'efface */
    else ambianceMaj(dt, MG.etat != MJE_AUCUN ? .35f : MN.page || JX.etat != JX_RIEN ? .6f : 1, !MN.page && !sonsJeuEnCours(), M.x, M.z);
    if (!SON.init) { SON.init = 1; SON.etat = -1; }
    if (ETAT != SON.etat) {
        int avant = SON.etat; SON.etat = ETAT;
        if (ETAT == E_TITRE && avant != E_CHOIX) setSong(SONG_TITRE);
        if (ETAT == E_COMBAT) { sfx_encounter(); setSong(SONG_COMBAT); sonCri(B.sauvage.esp); SON.issue = 0; }
        if (ETAT == E_EVOLUTION) sfx_evo();
        if (ETAT == E_MONDE && avant != E_MONDE) { toWorldSong(); snprintf(SON.carte, sizeof SON.carte, "%s", C.id); SON.caseX = M.caseX; SON.caseZ = M.caseZ; }
    }
    if (ETAT == E_COMBAT) {          /* la victoire : sa petite musique (Animone 2D : SONG_VICTOIRE) */
        if (B.issue && !SON.issue) { SON.issue = B.issue; if ((B.issue == 1 || B.issue == 4) && !B.pvp) setSong(SONG_VICTOIRE); else if (B.issue == 3) sfx_run(); }
        return;
    }
    if (ETAT != E_MONDE) return;
    if (strcmp(SON.carte, C.id)) {   /* une autre carte : la porte, et sa musique */
        snprintf(SON.carte, sizeof SON.carte, "%s", C.id); sfx_door(); toWorldSong();
        SON.caseX = M.caseX; SON.caseZ = M.caseZ; return;
    }
    { static float tm = 0; if ((tm -= dt) <= 0) { tm = 1; if (!sonsJeuEnCours()) musiqueMondeMaj(); } }    /* la nuit tombe : la musique change */
    if (M.surf != SON.surf) { SON.surf = M.surf; if (M.surf) sfx_eau(); }
    if (M.caseX != SON.caseX || M.caseZ != SON.caseZ) {     /* une case de plus : les herbes bruissent */
        SON.caseX = M.caseX; SON.caseZ = M.caseZ;
        int cx = M.caseX, cz = M.caseZ;
        if (!M.surf && !M.monture && cx >= 0 && cz >= 0 && cx < C.L && cz < C.H && C.herbe[cz][cx]) sfx_grass();
    }
    { static float tf; float d = ANIM_FEU; ANIM_FEU = 99;           /* une cheminée tout près crépite (anime3d.h) */
      if ((tf -= dt) <= 0 && d < 4) { tf = .12f + (rand() % 100) / 160.f; sfx_feu(1 - d / 4); SON.feux++; } }
    /* les pas (Options : bruits de pas), au rythme de la marche */
    if (M.vitesse > 0 && !M.surf) {
        SON.pas -= dt * M.vitesse;
        if (SON.pas <= 0) { SON.pas = 1.1f; sfx_pas(M.monture ? 0 : C.interieur ? 3 : !strcmp(C.ambNom, "grotte") ? 1 : !strcmp(C.ambNom, "desert") || !strcmp(C.ambNom, "plage") ? 2 : 0); }
    } else if (M.surf && M.vitesse > 0) { SON.pas -= dt; if (SON.pas <= 0) { SON.pas = 1.4f; sfx_eau(); } }
    else SON.pas = 0;
}
