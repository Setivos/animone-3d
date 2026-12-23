/* minijeux.h — les mini-jeux des bornes et les concours (zone 1, étape 4), comme Animone 2D (minijeux.h) :
   contenu/minijeux.json (copié par tools/copier_histoire.py) :
   { "jeux": [ { "id", "nom", "aide", "secondes", "pieces" } ],
     "concours": [ { "id", "nom", "jeu", "du", "au", "prix": ["objet:n", ...] } ] }

   Dans les salles de jeux (salle-dunebourg, salle-moussebourg) : une borne par jeu (HB_MINIJEU, role = le jeu) et
   devant, le pupitre de son concours (HB_CONCOURS, role = « jeu:<jeu> » ou l'identifiant du concours).
   Chaque borne ouvre le menu de la salle (arcade.h) : on y choisit n'importe quel jeu ; celui de la borne est déjà choisi.
   Cinq jeux de plus, leurs réglages et le menu : source/arcade.h et contenu/arcade3d.json. Ici, huit jeux, à 1 joueur ou à 2 sur la même console (deux manettes, ou le clavier coupé en deux : J1 flèches + Entrée,
   J2 ZQSD/WASD + F ; ou au doigt, chacun sa moitié d'écran) :
   baies (attrape-baies), bulles (tir aux bulles), memoire (les paires), course, rythme (la danse), peche (pêche éclair),
   cache (cache-cache), puzzle (le taquin).
   Le jeu se joue sur un écran à lui, dessiné en 2D par-dessus le monde (une toile de 1280 x 720, mise à l'échelle).
   À la fin : des pièces selon le score, le record (drapeau « record-<jeu>-<score> »), et seul, le score part au concours
   de la semaine sur le NAS (/api/jeu/concours_score). Au pupitre : le classement de la semaine (/api/jeu/concours_classement),
   et le prix si l'on était sur le podium la semaine passée. */
#pragma once

#define MJ_MAX 15
#define MJ_CONC 32
typedef struct { char id[16], nom[40], aide[160], genre[32]; int secondes, pieces, paliers[3], arcade; unsigned couleur; Image img; } MiniJeu;   /* arcade : le jeu d'arcade.h, ou -1 ; img : son affiche (textures/arcade-<id>.png) */
typedef struct { char id[24], nom[48], jeu[16], du[8], au[8], prix[3][40]; } Concours;
static MiniJeu MJ[MJ_MAX]; static int nmj = 0, mjCharge = -1;
static cJSON *arJ(void); static cJSON *arFiche(const char *id); static int arcadeIdx(const char *id);      /* arcade.h */
static Concours CO[MJ_CONC]; static int nco = 0;

static void mjLire(MiniJeu *m, cJSON *it) {      /* minijeux.json, puis arcade3d.json (seulement ce qu'il dit) */
    const char *t; if ((t = jstr(it, "nom", ""))[0]) snprintf(m->nom, sizeof m->nom, "%s", t); if ((t = jstr(it, "aide", ""))[0]) snprintf(m->aide, sizeof m->aide, "%s", t);
    if ((t = jstr(it, "genre", ""))[0]) snprintf(m->genre, sizeof m->genre, "%s", t); if ((t = jstr(it, "couleur", ""))[0] == '#') m->couleur = (unsigned)strtoul(t + 1, NULL, 16);
    m->secondes = (int)clampf((float)jnum(it, "secondes", m->secondes), 10, 600); m->pieces = (int)jnum(it, "pieces", m->pieces);
    cJSON *l = cJSON_GetObjectItem(it, "paliers"); for (int k = 0; k < 3; k++) if (cJSON_IsNumber(cJSON_GetArrayItem(l, k))) m->paliers[k] = cJSON_GetArrayItem(l, k)->valueint;
}
static void minijeuxCharger(void) {
    if (mjCharge == contenuGen) return;      /* (relu quand le contenu a changé sur le NAS) */
    mjCharge = contenuGen; for (int i = 0; i < nmj; i++) if (MJ[i].img.tex) glDeleteTextures(1, &MJ[i].img.tex);
    memset(MJ, 0, sizeof MJ); nmj = nco = 0;
    cJSON *j = lireJSON("minijeux.json"), *it, *ar = cJSON_GetObjectItem(arJ(), "jeux"), *lus[MJ_MAX]; int nl = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "jeux")) if (nl < MJ_MAX && jstr(it, "id", "")[0]) lus[nl++] = it;
    /* l'ordre du menu : celui d'arcade3d.json, puis ceux de minijeux.json qui n'y sont pas ; « cache » : pas dans la salle */
    for (int tour = 0; tour < 2; tour++) { cJSON *l = tour ? cJSON_GetObjectItem(j, "jeux") : ar;
        cJSON_ArrayForEach(it, l) if (nmj < MJ_MAX) {
            const char *id = jstr(it, "id", ""); int deja = !id[0], base = -1; for (int i = 0; i < nmj; i++) deja |= !strcmp(MJ[i].id, id);
            for (int i = 0; i < nl; i++) if (!strcmp(jstr(lus[i], "id", ""), id)) base = i;
            if (tour) { cJSON *x; cJSON_ArrayForEach(x, ar) deja |= !strcmp(jstr(x, "id", ""), id); }
            if (deja || (!tour && (cJSON_IsTrue(cJSON_GetObjectItem(it, "cache")) || (base < 0 && arcadeIdx(id) < 0)))) continue;
            MiniJeu *m = &MJ[nmj++]; memset(m, 0, sizeof *m); snprintf(m->id, sizeof m->id, "%s", id); snprintf(m->nom, sizeof m->nom, "%s", id); m->secondes = 45; m->pieces = 4; m->couleur = 0xffb3cf; m->arcade = arcadeIdx(id);
            if (base >= 0) mjLire(m, lus[base]); mjLire(m, it); } }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "concours")) if (nco < MJ_CONC) {
        Concours *c = &CO[nco]; memset(c, 0, sizeof *c); snprintf(c->id, sizeof c->id, "%s", jstr(it, "id", "")); if (!c->id[0]) continue;
        snprintf(c->nom, sizeof c->nom, "%s", jstr(it, "nom", c->id)); snprintf(c->jeu, sizeof c->jeu, "%s", jstr(it, "jeu", "baies"));
        snprintf(c->du, sizeof c->du, "%s", jstr(it, "du", "")); snprintf(c->au, sizeof c->au, "%s", jstr(it, "au", ""));
        int k = 0; cJSON *p; cJSON_ArrayForEach(p, cJSON_GetObjectItem(it, "prix")) if (k < 3 && cJSON_IsString(p)) snprintf(c->prix[k++], 40, "%s", p->valuestring);
        nco++; }
    /* le classement de la semaine des jeux d'arcade : « arcade-<jeu> », ses prix dans arcade3d.json (serveur3d.py, _concours_connus) */
    cJSON_ArrayForEach(it, ar) if (nco < MJ_CONC && arcadeIdx(jstr(it, "id", "")) >= 0 && cJSON_GetArraySize(cJSON_GetObjectItem(it, "prix"))) {
        Concours *c = &CO[nco++]; memset(c, 0, sizeof *c); snprintf(c->id, sizeof c->id, "arcade-%s", jstr(it, "id", "")); snprintf(c->jeu, sizeof c->jeu, "%s", jstr(it, "id", "")); snprintf(c->nom, sizeof c->nom, "Semaine %.38s", jstr(it, "nom", ""));
        int k = 0; cJSON *p; cJSON_ArrayForEach(p, cJSON_GetObjectItem(it, "prix")) if (k < 3 && cJSON_IsString(p)) snprintf(c->prix[k++], 40, "%s", p->valuestring); }
    if (j) cJSON_Delete(j);
    if (!nmj) {                              /* sans fichier : les huit jeux, réglés par défaut */
        static const char *ID[8] = {"baies", "bulles", "memoire", "course", "rythme", "peche", "cache", "puzzle"},
                          *NOM[8] = {"Attrape-baies", "Tir aux bulles", "Mémoire des Animones", "Course des Animones", "Danse des Animones", "Pêche éclair", "Cache-cache", "Taquin des Animones"};
        for (int k = 0; k < 8; k++) { snprintf(MJ[k].id, 16, "%s", ID[k]); snprintf(MJ[k].nom, 40, "%s", NOM[k]); MJ[k].secondes = 45; MJ[k].pieces = 4; MJ[k].arcade = -1; MJ[k].couleur = 0xffb3cf; } nmj = 8; }
}
static int mjIdx(const char *id) { minijeuxCharger(); for (int i = 0; i < nmj; i++) if (!strcmp(MJ[i].id, id)) return i; return -1; }
/* le concours en cours pour ce jeu (dans ses dates, ou toute l'année s'il n'en a pas) */
static int concoursDe(const char *jeu) {
    minijeuxCharger();
    int toujours = -1;                   /* un concours de saison en cours passe avant celui de toute l'année */
    for (int i = 0; i < nco; i++) { if (strcmp(CO[i].jeu, jeu)) continue;
        if (!CO[i].du[0]) { if (toujours < 0) toujours = i; continue; }
        char p[24]; snprintf(p, sizeof p, "%s..%s", CO[i].du, CO[i].au[0] ? CO[i].au : CO[i].du); if (dateDans(p)) return i; }
    return toujours;
}
/* le record d'un jeu : drapeau « record-<jeu>-<score> », remplacé à chaque nouveau record */
static const char *mjRecordDrap(const char *jeu) {
    char pre[40]; snprintf(pre, sizeof pre, "record-%s-", jeu); size_t l = strlen(pre);
    for (int i = 0; i < P.ndrap; i++) if (!strncmp(P.drap[i], pre, l)) return P.drap[i];
    return NULL;
}
static int mjRecord(const char *jeu) { const char *d = mjRecordDrap(jeu); return d ? atoi(d + strlen(jeu) + 8) : 0; }
static void mjRecordPoser(const char *jeu, int s) {
    const char *d = mjRecordDrap(jeu); if (d) { char old[48]; snprintf(old, sizeof old, "%s", d); oterDrap(old); }
    char n[48]; snprintf(n, sizeof n, "record-%s-%d", jeu, s); poserDrap(n);
}

/* ---------------------------------------------------------------- la toile : 1280 x 720, mise à l'échelle au milieu de l'écran */
#define VW 1280.f
#define VH 720.f
static float MJK = 1, MJX = 0, MJY = 0;
static void mjToile(void) { MJK = fminf(ECR_L / VW, ECR_H / VH); MJX = (ECR_L - VW * MJK) / 2; MJY = (ECR_H - VH * MJK) / 2; }
static float vx(float x) { return MJX + x * MJK; }
static float vy(float y) { return MJY + y * MJK; }
static void vRect(float x, float y, float w, float h, Coul c) { rect(vx(x), vy(y), w * MJK, h * MJK, c); }
static void vRectR(float x, float y, float w, float h, float r, Coul c) { rectR(vx(x), vy(y), w * MJK, h * MJK, r * MJK, c); }
static void vDisque(float x, float y, float r, Coul c) { disque(vx(x), vy(y), r * MJK, c); }
static void vAnneau(float x, float y, float r, float ep, Coul c) {
    float X = vx(x), Y = vy(y), R = r * MJK, r0 = (r - ep / 2) * MJK, r1 = (r + ep / 2) * MJK; (void)R;
    for (int i = 0; i < 32; i++) { float a0 = 2 * PI * i / 32, a1 = 2 * PI * (i + 1) / 32;
        lotTri(X + cosf(a0) * r0, Y + sinf(a0) * r0, X + cosf(a0) * r1, Y + sinf(a0) * r1, X + cosf(a1) * r1, Y + sinf(a1) * r1, c);
        lotTri(X + cosf(a0) * r0, Y + sinf(a0) * r0, X + cosf(a1) * r1, Y + sinf(a1) * r1, X + cosf(a1) * r0, Y + sinf(a1) * r0, c); }
}
static void vEtoile(float x, float y, float r, Coul c) {
    float X = vx(x), Y = vy(y);
    for (int i = 0; i < 10; i++) { float a0 = -PI / 2 + i * PI / 5, a1 = a0 + PI / 5, r0 = (i & 1 ? r * .45f : r) * MJK, r1 = (i & 1 ? r : r * .45f) * MJK;
        lotTri(X, Y, X + cosf(a0) * r0, Y + sinf(a0) * r0, X + cosf(a1) * r1, Y + sinf(a1) * r1, c); }
}
/* un texte centré sur (x, y) */
static void vTexte(const char *s, float x, float y, float t, unsigned c) { texteC(s, vx(x), vy(y - t * .62f), t * MJK, C4(c, 1)); }
static void vPastille(const char *s, float x, float y, float t, unsigned fond) {
    float w = largeurTexte(s, t * MJK) / MJK + t * 1.4f;
    vRectR(x - w / 2 - 3, y - t * .8f - 3, w + 6, t * 1.6f + 6, t, C4(0x2b2236, 1)); vRectR(x - w / 2, y - t * .8f, w, t * 1.6f, t, C4(fond, 1));
    vTexte(s, x, y, t, 0x2b2236);
}
static void vBouton(const char *s, float x, float y, float w, float h, int choisi, unsigned fond) {
    vRectR(x, y + 5, w, h, 22, C4(0x000000, .25f)); vRectR(x, y, w, h, 22, C4(choisi ? 0xe8642c : 0x2b2236, 1));
    vRectR(x + 4, y + 4, w - 8, h - 8, 18, C4(fond, 1)); vTexte(s, x + w / 2, y + h / 2, 30, 0x2b2236);
}
/* l'image d'un Animone, posée sur (x, y) : y est le bas */
static void vAnimone(int e, float x, float y, float s, float a) { if (e >= 0 && e < NESP) image2D(icone(e), vx(x - s / 2), vy(y - s), s * MJK, s * MJK, a); }
static int vTouche(float x, float y, float w, float h) { return IN.tap && IN.tx >= vx(x) && IN.tx <= vx(x + w) && IN.ty >= vy(y) && IN.ty <= vy(y + h); }
static float vTapX(void) { return (IN.tx - MJX) / MJK; }
static float vTapY(void) { return (IN.ty - MJY) / MJK; }

/* ---------------------------------------------------------------- les deux joueurs */
typedef struct { float mx, my; int a, tenu; } JIn;
static JIn JI[2]; static int jAvant[2];
static SDL_GameController *MANETTE2;
static struct { int force; float mx[2], my[2]; int a[2]; } MJT;      /* les scénarios de test jouent à la place des joueurs */
static void mjManette(SDL_GameController *g, JIn *j, int *a) {
    if (!g) return;
    float sx = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f, sy = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f;
    if (sx * sx + sy * sy > 0.16f) { j->mx = sx; j->my = sy; }
    if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) j->mx = -1; if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) j->mx = 1;
    if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_UP)) j->my = -1; if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) j->my = 1;
    *a |= SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_A);
}
static void mjEntrees(int deux) {
    memset(JI, 0, sizeof JI);
    int a[2] = {0, 0};
    if (MJT.force) {
        for (int p = 0; p < 2; p++) { JI[p].mx = MJT.mx[p]; JI[p].my = MJT.my[p]; JI[p].a = MJT.a[p]; MJT.a[p] = 0; }
        return;
    }
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    if (deux) {        /* J1 : flèches + Entrée/Espace ; J2 : Z Q S D (ou W A S D) + F */
        JI[0].mx = (float)(ks[SDL_SCANCODE_RIGHT] - ks[SDL_SCANCODE_LEFT]); JI[0].my = (float)(ks[SDL_SCANCODE_DOWN] - ks[SDL_SCANCODE_UP]);
        a[0] |= ks[SDL_SCANCODE_RETURN] | ks[SDL_SCANCODE_SPACE] | ks[SDL_SCANCODE_KP_ENTER];
        JI[1].mx = (float)(ks[SDL_SCANCODE_D] - (ks[SDL_SCANCODE_A] | ks[SDL_SCANCODE_Q])); JI[1].my = (float)(ks[SDL_SCANCODE_S] - (ks[SDL_SCANCODE_W] | ks[SDL_SCANCODE_Z]));
        a[1] |= ks[SDL_SCANCODE_F] | ks[SDL_SCANCODE_E];
        mjManette(MANETTE, &JI[0], &a[0]);
        if (!MANETTE2) for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) {
            SDL_GameController *g = SDL_GameControllerOpen(i); if (g && g != MANETTE) { MANETTE2 = g; break; } }
        if (MANETTE2 && !SDL_GameControllerGetAttached(MANETTE2)) { SDL_GameControllerClose(MANETTE2); MANETTE2 = NULL; }
        mjManette(MANETTE2, &JI[1], &a[1]);
    } else {
        JI[0].mx = IN.mx; JI[0].my = IN.my;
        if (IN.haut) JI[0].my = -1; if (IN.bas) JI[0].my = 1; if (IN.gauche) JI[0].mx = -1; if (IN.droite) JI[0].mx = 1;
    }
    /* au doigt : à deux, chaque joueur a sa moitié d'écran (le doigt posé dirige, toucher = bouton) */
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif) { int p = deux && DOIGTS[i].x >= ECR_L / 2.f; JI[p].tenu = 1; }
    for (int p = 0; p < 2; p++) { JI[p].a = a[p] && !jAvant[p]; jAvant[p] = a[p]; }
    if (!deux && IN.a) JI[0].a = 1;
    if (IN.tap) JI[deux && IN.tx >= ECR_L / 2.f].a = 1;
    for (int p = 0; p < 2; p++) { JI[p].mx = clampf(JI[p].mx, -1, 1); JI[p].my = clampf(JI[p].my, -1, 1); }
    if (!deux) { JI[0].mx = clampf(JI[0].mx, -1, 1); }
}
/* la position du doigt d'un joueur, sur la toile */
static int mjDoigt(int p, int deux, float *x, float *y) {
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && (!deux || (DOIGTS[i].x >= ECR_L / 2.f) == p)) { *x = (DOIGTS[i].x - MJX) / MJK; *y = (DOIGTS[i].y - MJY) / MJK; return 1; }
    return 0;
}

/* ---------------------------------------------------------------- une partie */
enum { MJE_AUCUN, MJE_MENU, MJE_JEU, MJE_FIN };
static struct {
    int jeu, deux, etat, sel, score[2], esp[2]; float t, fin;
    /* baies */ float panier[2]; struct { float x, y, v; int sorte, on; } chute[40]; float pluie;
    /* bulles */ float cx[2], cy[2]; struct { float x, y, v, r; int e, on, or_; } bl[24]; float apparait;
    /* mémoire */ int carte[16], vue[16], prise[16], curseur[2], tour, prem, deuxi, coups; float retourne, memRep[2];
    /* course */ float pos[2], cpu, cpuT;
    /* rythme */ struct { float t; int on; } note[2][16]; float prochaine; int combo[2];
    /* pêche éclair */ float pqAttente[2], pqMord[2], pqPeur[2]; int pqTaille[2];
    /* cache-cache */ int cacheOu, cacheEsp, cacheCur[2]; float cacheBouge, cacheRep[2], cacheVu;
    /* taquin */ int tq[2][9], tqCur[2], tqCoups[2], tqFini[2]; float tqRep[2];
    char msg[160]; int pieces, record, concours, envoye, medaille, tickets, vainqueur, foc; float finT;      /* vainqueur : 1 ou 2, si le score ne le dit pas (gelées) ; foc : 0 les jeux, 1 les boutons */
} MG;
static void arcadeDebut(int k); static void arcadeMaj(int k, float dt); static void arcadeDessiner(int k); static void arcadeMenuMaj(void); static void arcadeMenuDessiner(void); static void arcadeFinDessiner(void);   /* arcade.h */
static int arcadeTickets(int medaille, int jeu);
static int MJ_VU = -1;                   /* le dernier jeu joué : une borne sans jeu à elle le propose */
static int minijeuActif(void) { return MG.etat != MJE_AUCUN; }
static void minijeuBorne(Habitant *h) {
    minijeuxCharger();
    int j = mjIdx(h->role); if (j < 0) j = MJ_VU >= 0 && MJ_VU < nmj ? MJ_VU : 0;
    memset(&MG, 0, sizeof MG); MG.jeu = j; MG.etat = MJE_MENU; MG.sel = 0; BRUIT("arcade-allumer", sfx_menu());
}
static int mjEspAuHasard(int k) {           /* un Animone déjà vu (pour les cartes et les bulles) */
    int n = 0, l[64]; for (int i = 0; i < NESP && n < 64; i++) if (P.vus[i]) l[n++] = i;
    if (n < 8) for (int i = 0; i < NESP && n < 64; i++) l[n++] = i;
    return n ? l[(k * 7 + rand()) % n] : 0;
}
static float mjAlea(void) { return (float)rand() / (float)RAND_MAX; }
static void mjDemarrer(int deux) {
    int j = MG.jeu; MJ_VU = j; memset(&MG, 0, sizeof MG); MG.jeu = j; MG.deux = deux; MG.etat = MJE_JEU; bruit("arcade-depart");
    MG.fin = (float)MJ[j].secondes; MG.panier[0] = deux ? VW * 0.25f : VW * 0.5f; MG.panier[1] = VW * 0.75f;
    MG.cx[0] = VW * 0.35f; MG.cx[1] = VW * 0.65f; MG.cy[0] = MG.cy[1] = VH * 0.5f;
    MG.esp[0] = P.n ? P.equipe[0].esp : mjEspAuHasard(0); MG.esp[1] = P.n > 1 ? P.equipe[1].esp : mjEspAuHasard(1);
    const char *id = MJ[j].id;
    if (MJ[j].arcade >= 0) { arcadeDebut(MJ[j].arcade); return; }
    if (!strcmp(id, "memoire")) {       /* 8 paires, mélangées */
        int e[8]; for (int k = 0; k < 8; k++) { e[k] = mjEspAuHasard(k); for (int q = 0; q < k; q++) if (e[q] == e[k]) { e[k] = (e[k] + 1 + k) % (NESP ? NESP : 1); q = -1; } }
        for (int k = 0; k < 16; k++) MG.carte[k] = e[k / 2];
        for (int k = 15; k > 0; k--) { int r = rand() % (k + 1), t = MG.carte[k]; MG.carte[k] = MG.carte[r]; MG.carte[r] = t; }
        MG.prem = MG.deuxi = -1; MG.fin = 999;
    }
    if (!strcmp(id, "course")) MG.fin = 999;
    if (!strcmp(id, "peche")) for (int p = 0; p < 2; p++) MG.pqAttente[p] = 1.5f + mjAlea() * 2.5f;
    if (!strcmp(id, "cache")) { MG.cacheOu = rand() % 9; MG.cacheEsp = mjEspAuHasard(3); MG.cacheCur[0] = 3; MG.cacheCur[1] = 5; }
    if (!strcmp(id, "puzzle")) {       /* un taquin mélangé par des coups au hasard (il reste toujours faisable) */
        for (int k = 0; k < 9; k++) MG.tq[0][k] = k;
        int v = 8; for (int n = 0; n < 160; n++) { int x = v % 3, y = v / 3, d = rand() % 4, nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);
            if (nx < 0 || nx > 2 || ny < 0 || ny > 2) continue; int w = ny * 3 + nx; MG.tq[0][v] = MG.tq[0][w]; MG.tq[0][w] = 8; v = w; }
        memcpy(MG.tq[1], MG.tq[0], sizeof MG.tq[0]); MG.fin = 999; }
}
static cJSON *quartierAppel(const char *quoi, cJSON *corps);   /* village.h */
static void mjTerminer(void) {
    MG.etat = MJE_FIN; MG.finT = 0; MG.sel = 0;
    const char *id = MJ[MG.jeu].id; int best = MG.score[0] > MG.score[1] || !MG.deux ? MG.score[0] : MG.score[1];
    MG.pieces = best * MJ[MG.jeu].pieces; if (MG.pieces > 2000) MG.pieces = 2000;
    P.argent += MG.pieces;
    if (!MG.deux) missionEvent(MI_JOUER, id, 1);      /* les missions (succes.h) */
    MG.medaille = 0; for (int k = 0; k < 3; k++) if (MJ[MG.jeu].paliers[k] > 0 && best >= MJ[MG.jeu].paliers[k]) MG.medaille = k + 1;
    MG.tickets = MG.deux ? 0 : arcadeTickets(MG.medaille, MG.jeu);
    MG.record = best > mjRecord(id); if (MG.record) mjRecordPoser(id, best);
    /* le concours : seul, on envoie son score (le NAS garde le meilleur de la semaine) */
    MG.concours = concoursDe(id); MG.envoye = 0;
    if (MG.concours >= 0 && !MG.deux) { cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "concours", CO[MG.concours].id); cJSON_AddNumberToObject(c, "score", MG.score[0]);
        cJSON *r = quartierAppel("concours_score", c); MG.envoye = r && cJSON_GetObjectItem(r, "ok"); cJSON_Delete(r); }
    if (MG.deux) {
        if (MG.vainqueur) snprintf(MG.msg, sizeof MG.msg, "Joueur %d gagne ! (%d et %d points)", MG.vainqueur, MG.score[0], MG.score[1]);
        else if (MG.score[0] == MG.score[1]) snprintf(MG.msg, sizeof MG.msg, "Égalité ! %d partout.", MG.score[0]);
        else snprintf(MG.msg, sizeof MG.msg, "Joueur %d gagne, %d à %d !", MG.score[0] > MG.score[1] ? 1 : 2, MG.score[0] > MG.score[1] ? MG.score[0] : MG.score[1], MG.score[0] > MG.score[1] ? MG.score[1] : MG.score[0]);
    } else snprintf(MG.msg, sizeof MG.msg, "Score : %d", MG.score[0]);
    if (MG.record || MG.medaille) BRUIT("arcade-record", sfx_succes()); else BRUIT("arcade-fin", sfx_item());
    sauvegarder();
}

/* ---- les règles de chaque jeu (les mêmes qu'Animone 2D) */
static void mjBaies(float dt) {
    for (int p = 0; p <= MG.deux; p++) {
        float lo = MG.deux ? p * VW / 2.f + 60 : 60, hi = MG.deux ? (p + 1) * VW / 2.f - 60 : VW - 60, fx, fy;
        if (mjDoigt(p, MG.deux, &fx, &fy)) MG.panier[p] += clampf(fx - MG.panier[p], -900 * dt, 900 * dt);
        else MG.panier[p] += JI[p].mx * 760 * dt;
        MG.panier[p] = clampf(MG.panier[p], lo, hi);
    }
    MG.pluie -= dt;
    if (MG.pluie <= 0) { MG.pluie = 0.42f - fminf(0.24f, MG.t * 0.004f);
        for (int k = 0; k < 40; k++) if (!MG.chute[k].on) { int s = rand() % 20; MG.chute[k].on = 1; MG.chute[k].sorte = s < 11 ? 0 : s < 15 ? 1 : s < 17 ? 2 : 3;
            MG.chute[k].x = 70 + (float)(rand() % (int)(VW - 140)); MG.chute[k].y = -30; MG.chute[k].v = 220 + (float)(rand() % 160) + MG.t * 4; break; } }
    for (int k = 0; k < 40; k++) if (MG.chute[k].on) {
        MG.chute[k].y += MG.chute[k].v * dt;
        for (int p = 0; p <= MG.deux; p++) if (MG.chute[k].on && MG.chute[k].y > VH - 150 && MG.chute[k].y < VH - 100 && fabsf(MG.chute[k].x - MG.panier[p]) < 70) {
            static const int PTS[4] = {1, 3, 5, -2}; MG.score[p] += PTS[MG.chute[k].sorte]; if (MG.score[p] < 0) MG.score[p] = 0;
            MG.chute[k].on = 0; }
        if (MG.chute[k].y > VH + 40) MG.chute[k].on = 0;
    }
}
static void mjBulles(float dt) {
    for (int p = 0; p <= MG.deux; p++) { MG.cx[p] = clampf(MG.cx[p] + JI[p].mx * 700 * dt, 40, VW - 40); MG.cy[p] = clampf(MG.cy[p] + JI[p].my * 700 * dt, 120, VH - 40); }
    MG.apparait -= dt;
    if (MG.apparait <= 0) { MG.apparait = 0.55f;
        for (int k = 0; k < 24; k++) if (!MG.bl[k].on) { MG.bl[k].on = 1; MG.bl[k].x = 80 + (float)(rand() % (int)(VW - 160)); MG.bl[k].y = VH + 50; MG.bl[k].v = 120 + (float)(rand() % 120);
            MG.bl[k].r = 34 + (float)(rand() % 22); MG.bl[k].e = mjEspAuHasard(k); MG.bl[k].or_ = rand() % 9 == 0; break; } }
    for (int k = 0; k < 24; k++) if (MG.bl[k].on) {
        MG.bl[k].y -= MG.bl[k].v * dt; MG.bl[k].x += sinf(MG.t * 2 + k) * 30 * dt;
        if (MG.bl[k].y < 100) MG.bl[k].on = 0;
    }
    for (int p = 0; p <= MG.deux; p++) {
        float px = MG.cx[p], py = MG.cy[p];
        if (!JI[p].a) continue;
        if (IN.tap) { px = vTapX(); py = vTapY(); }
        for (int k = 0; k < 24; k++) if (MG.bl[k].on && (MG.bl[k].x - px) * (MG.bl[k].x - px) + (MG.bl[k].y - py) * (MG.bl[k].y - py) < MG.bl[k].r * MG.bl[k].r * 1.3f) {
            MG.bl[k].on = 0; MG.score[p] += MG.bl[k].or_ ? 3 : 1; break; }
    }
}
static float mjCarteX(int k) { return VW / 2.f - 3 * 118 / 2.f - 59 + (k % 4) * 118 + 59; }
static float mjCarteY(int k) { return 170 + (k / 4) * 132 + 60; }
static void mjMemoire(float dt) {
    if (MG.retourne > 0) { MG.retourne -= dt;
        if (MG.retourne <= 0) { MG.vue[MG.prem] = MG.vue[MG.deuxi] = 0; MG.prem = MG.deuxi = -1; if (MG.deux) MG.tour ^= 1; }
        return; }
    int p = MG.deux ? MG.tour : 0, c = MG.curseur[p];
    MG.memRep[p] -= dt;
    if ((fabsf(JI[p].mx) > 0.5f || fabsf(JI[p].my) > 0.5f) && MG.memRep[p] <= 0) {
        MG.memRep[p] = 0.18f; int x = c % 4, y = c / 4;
        if (JI[p].mx > 0.5f) x = (x + 1) % 4; else if (JI[p].mx < -0.5f) x = (x + 3) % 4; else if (JI[p].my > 0.5f) y = (y + 1) % 4; else y = (y + 3) % 4;
        MG.curseur[p] = y * 4 + x; }
    int pick = JI[p].a ? MG.curseur[p] : -1;
    if (IN.tap) { pick = -1; for (int k = 0; k < 16; k++) if (fabsf(vTapX() - mjCarteX(k)) < 54 && fabsf(vTapY() - mjCarteY(k)) < 60) { pick = k; MG.curseur[p] = k; } }
    if (pick < 0 || MG.prise[pick] || MG.vue[pick]) return;
    MG.vue[pick] = 1;
    if (MG.prem < 0) { MG.prem = pick; return; }
    MG.deuxi = pick; MG.coups++;
    if (MG.carte[MG.prem] == MG.carte[MG.deuxi]) {
        MG.prise[MG.prem] = MG.prise[MG.deuxi] = 1 + p; MG.score[p] += MG.deux ? 1 : 0; MG.prem = MG.deuxi = -1;
        int fini = 1; for (int k = 0; k < 16; k++) if (!MG.prise[k]) fini = 0;
        if (fini) { if (!MG.deux) MG.score[0] = MG.coups <= 8 ? 100 : (MG.coups > 28 ? 10 : 100 - (MG.coups - 8) * 4); mjTerminer(); }
    } else MG.retourne = 0.9f;
}
static void mjCourse(float dt) {
    for (int p = 0; p <= MG.deux; p++) if (JI[p].a) MG.pos[p] += 1.6f;
    if (!MG.deux) { MG.cpuT -= dt; if (MG.cpuT <= 0) { MG.cpuT = 0.14f + 0.05f * (float)(rand() % 3); MG.cpu += 1.6f; } }
    float autre = MG.deux ? MG.pos[1] : MG.cpu;
    if (MG.pos[0] >= 100 || autre >= 100) {
        int t = (int)MG.t;
        if (MG.deux) { MG.score[0] = MG.pos[0] >= 100 ? 1 : 0; MG.score[1] = MG.pos[1] >= 100 ? 1 : 0; }
        else MG.score[0] = MG.pos[0] >= 100 ? (t < 10 ? 60 - t : 50 - t > 10 ? 50 - t : 10) : 2;
        mjTerminer();
    }
}
/* ---- rythme : les notes glissent vers le cercle ; A quand elle est dedans */
static void mjRythme(float dt) {
    MG.prochaine -= dt;
    if (MG.prochaine <= 0) { float tempo = fmaxf(0.38f, 0.8f - MG.t * 0.008f); MG.prochaine = tempo * (1 + (rand() % 3 == 0));
        for (int p = 0; p < 2; p++) for (int k = 0; k < 16; k++) if (!MG.note[p][k].on) { MG.note[p][k].on = 1; MG.note[p][k].t = 0; break; } }
    for (int p = 0; p <= MG.deux; p++) {
        int meilleur = -1; float ecart = 9;
        for (int k = 0; k < 16; k++) if (MG.note[p][k].on) { MG.note[p][k].t += dt;
            float e = fabsf(MG.note[p][k].t - 2.0f); if (e < ecart) { ecart = e; meilleur = k; }
            if (MG.note[p][k].t > 2.35f) { MG.note[p][k].on = 0; MG.combo[p] = 0; } }
        if (!JI[p].a) continue;
        if (meilleur >= 0 && ecart < 0.3f) { int pts = ecart < 0.1f ? 3 : 1; MG.combo[p]++; MG.score[p] += pts + MG.combo[p] / 10; MG.note[p][meilleur].on = 0; }
        else MG.combo[p] = 0;
    }
}
/* ---- la pêche éclair : on attend que ça morde, on ferre vite */
static void mjPeche(float dt) {
    for (int p = 0; p <= MG.deux; p++) {
        if (MG.pqPeur[p] > 0) { MG.pqPeur[p] -= dt; if (MG.pqPeur[p] <= 0) MG.pqAttente[p] = 1.2f + mjAlea() * 2.5f; continue; }
        if (MG.pqMord[p] > 0) { MG.pqMord[p] -= dt;
            if (JI[p].a) { MG.score[p] += MG.pqTaille[p]; MG.pqMord[p] = 0; MG.pqAttente[p] = 1.2f + mjAlea() * 3; continue; }
            if (MG.pqMord[p] <= 0) MG.pqAttente[p] = 1.2f + mjAlea() * 2.5f;
            continue; }
        MG.pqAttente[p] -= dt;
        if (JI[p].a) { MG.pqPeur[p] = 1.0f; continue; }          /* trop tôt : le poisson a peur */
        if (MG.pqAttente[p] <= 0) { MG.pqMord[p] = fmaxf(0.32f, 0.7f - MG.t * 0.006f); MG.pqTaille[p] = 1 + (rand() % 10 == 0 ? 4 : rand() % 3); }
    }
}
/* ---- cache-cache : 9 buissons ; celui qui cache l'Animone frémit de temps en temps */
static float mjBuissonX(int k) { return VW / 2.f + (k % 3 - 1) * 230; }
static float mjBuissonY(int k) { return 230 + (k / 3) * 150; }
static void mjCache(float dt) {
    MG.cacheBouge -= dt; if (MG.cacheBouge <= -0.4f) MG.cacheBouge = 1.4f + mjAlea() * 1.6f - fminf(0.8f, MG.t * 0.01f);
    if (MG.cacheVu > 0) { MG.cacheVu -= dt; if (MG.cacheVu <= 0) { int o = MG.cacheOu; while (MG.cacheOu == o) MG.cacheOu = rand() % 9; MG.cacheEsp = mjEspAuHasard((int)MG.t); } return; }
    for (int p = 0; p <= MG.deux; p++) {
        MG.cacheRep[p] -= dt;
        if (MG.cacheRep[p] <= 0 && (fabsf(JI[p].mx) > 0.5f || fabsf(JI[p].my) > 0.5f)) { int x = MG.cacheCur[p] % 3, y = MG.cacheCur[p] / 3;
            if (JI[p].mx > 0.5f) x = (x + 1) % 3; else if (JI[p].mx < -0.5f) x = (x + 2) % 3; else if (JI[p].my > 0.5f) y = (y + 1) % 3; else y = (y + 2) % 3;
            MG.cacheCur[p] = y * 3 + x; MG.cacheRep[p] = 0.18f; }
        int pick = JI[p].a ? MG.cacheCur[p] : -1;
        if (IN.tap && JI[p].a) for (int k = 0; k < 9; k++) if (fabsf(vTapX() - mjBuissonX(k)) < 90 && fabsf(vTapY() - mjBuissonY(k)) < 60) pick = k;
        if (pick < 0) continue;
        if (pick == MG.cacheOu) { MG.score[p] += 1; MG.cacheVu = 1.0f; return; }
        MG.score[p] = MG.score[p] > 0 ? MG.score[p] - 1 : 0;
    }
}
/* ---- le taquin : la case vide (8) échange avec sa voisine */
static int mjTaquinFini(int p) { for (int k = 0; k < 9; k++) if (MG.tq[p][k] != k) return 0; return 1; }
static void mjTaquinBouge(int p, int dx, int dy) {
    int v = 0; for (int k = 0; k < 9; k++) if (MG.tq[p][k] == 8) v = k;
    int x = v % 3 + dx, y = v / 3 + dy; if (x < 0 || x > 2 || y < 0 || y > 2) return;
    int w = y * 3 + x; MG.tq[p][v] = MG.tq[p][w]; MG.tq[p][w] = 8; MG.tqCoups[p]++;
}
static float mjTqX(int p, int k) { return (MG.deux ? (p ? VW * 0.75f : VW * 0.25f) : VW / 2.f) + (k % 3 - 1) * 130; }
static float mjTqY(int k) { return 270 + (k / 3) * 130; }
static void mjPuzzle(float dt) {
    for (int p = 0; p <= MG.deux; p++) { if (MG.tqFini[p]) continue;
        MG.tqRep[p] -= dt;
        if (MG.tqRep[p] <= 0 && (fabsf(JI[p].mx) > 0.5f || fabsf(JI[p].my) > 0.5f)) {     /* la flèche pousse une case vers le trou */
            if (JI[p].mx > 0.5f) mjTaquinBouge(p, -1, 0); else if (JI[p].mx < -0.5f) mjTaquinBouge(p, 1, 0); else if (JI[p].my > 0.5f) mjTaquinBouge(p, 0, -1); else mjTaquinBouge(p, 0, 1);
            MG.tqRep[p] = 0.2f; }
        if (IN.tap) for (int k = 0; k < 9; k++) if (fabsf(vTapX() - mjTqX(p, k)) < 62 && fabsf(vTapY() - mjTqY(k)) < 62) {   /* au doigt : la case touchée glisse dans le trou */
            int v = 0; for (int q = 0; q < 9; q++) if (MG.tq[p][q] == 8) v = q;
            if (abs(v % 3 - k % 3) + abs(v / 3 - k / 3) == 1) mjTaquinBouge(p, k % 3 - v % 3, k / 3 - v / 3); }
        if (mjTaquinFini(p)) { MG.tqFini[p] = 1; MG.score[p] = MG.tqCoups[p] <= 20 ? 100 : MG.tqCoups[p] >= 120 ? 10 : 100 - (MG.tqCoups[p] - 20) * 9 / 10;
            if (MG.deux) { MG.score[p] = 1; MG.score[1 - p] = 0; }
            mjTerminer(); return; }
    }
}
/* chaque image : 1 tant que le mini-jeu est ouvert (monde.h) */
#define MJ_QX 20.f         /* le bouton « Quitter », au doigt, sous le score */
static int minijeuMaj(float dt) {
    if (!MG.etat) return 0;
    mjToile(); M.vitesse = 0; M.marche = 0;
    if (MG.etat == MJE_MENU) {
        arcadeMenuMaj(); return 1;
    }
    if (MG.etat == MJE_FIN) {                /* rejouer, ou un autre jeu (les appuis de la fin de partie ne comptent pas) */
        MG.finT += dt; if (MG.finT < .7f) return 1;
        if (IN.gauche || IN.droite) { MG.sel ^= 1; sfx_move(); }
        if (vTouche(VW / 2 - 320, 520, 300, 76)) { mjDemarrer(MG.deux); return 1; }
        if (IN.b || vTouche(VW / 2 + 20, 520, 300, 76) || (IN.a && MG.sel)) { int j = MG.jeu, d = MG.deux; memset(&MG, 0, sizeof MG); MG.jeu = j; MG.etat = MJE_MENU; MG.sel = d; IN.b = 0; sfx_back(); return 1; }
        if (IN.a) mjDemarrer(MG.deux);
        return 1;
    }
    if (TACTILE && vTouche(MJ_QX, 78, 170, 52)) { IN.tap = 0; IN.b = 1; }       /* au doigt : « Quitter » */
    mjEntrees(MG.deux);
    dt = fminf(dt, .1f); MG.t += dt;
    if (IN.b) { mjTerminer(); return 1; }
    const char *id = MJ[MG.jeu].id;
    if (MJ[MG.jeu].arcade >= 0) arcadeMaj(MJ[MG.jeu].arcade, dt); else if (!strcmp(id, "baies")) mjBaies(dt); else if (!strcmp(id, "bulles")) mjBulles(dt); else if (!strcmp(id, "memoire")) mjMemoire(dt);
    else if (!strcmp(id, "rythme")) mjRythme(dt); else if (!strcmp(id, "peche")) mjPeche(dt); else if (!strcmp(id, "cache")) mjCache(dt); else if (!strcmp(id, "puzzle")) mjPuzzle(dt);
    else mjCourse(dt);
    if (MG.etat == MJE_JEU && MG.t >= MG.fin) mjTerminer();
    return 1;
}

/* ---------------------------------------------------------------- le dessin */
static void mjFond(void) {
    rect(0, 0, ECR_L, ECR_H, C4(0x2b2236, .55f));            /* le monde, assombri, tout autour de la toile */
    for (int i = 0; i < 24; i++) { float t = i / 24.f;           /* un dégradé rose → bleu ciel */
        Coul a = C4(0xffe6f0, 1), b = C4(0xd6ecff, 1), c = {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1};
        vRect(0, VH * t, VW, VH / 24 + 1, c); }
    for (int k = 0; k < 12; k++) { float x = fmodf(k * 173 + TEMPS * 20, VW + 100) - 50, y = 120 + (k * 97) % (int)(VH - 200); vDisque(x, y, 6, C4(0xffffff, .5f)); }
}
static void mjDessinJeu(const char *id) {
    char b[80];
    if (MJ[MG.jeu].arcade >= 0) arcadeDessiner(MJ[MG.jeu].arcade);
    else if (!strcmp(id, "baies")) {
        if (MG.deux) vRect(VW / 2 - 2, 100, 4, VH - 100, C4(0x785a8c, .4f));
        for (int k = 0; k < 40; k++) if (MG.chute[k].on) { float x = MG.chute[k].x, y = MG.chute[k].y;
            switch (MG.chute[k].sorte) {
            case 0: vDisque(x, y, 20, C4(0x2b2236, 1)); vDisque(x, y, 17, C4(0xe8508a, 1)); vDisque(x - 5, y - 6, 5, C4(0xffffff, .7f)); vRect(x - 2, y - 28, 4, 10, C4(0x4f8a3c, 1)); break;
            case 1: vDisque(x, y, 25, C4(0x2b2236, 1)); vDisque(x, y, 22, C4(0x6a5ae0, 1)); vDisque(x - 6, y - 7, 6, C4(0xffffff, .7f)); vRect(x - 2, y - 33, 4, 12, C4(0x4f8a3c, 1)); break;
            case 2: vEtoile(x, y, 27, C4(0x2b2236, 1)); vEtoile(x, y, 22, C4(0xffd84a, 1)); break;
            default: vDisque(x, y + 2, 20, C4(0x6a5a5a, 1)); vDisque(x, y, 18, C4(0x9a8a88, 1)); } }
        for (int p = 0; p <= MG.deux; p++) { float x = MG.panier[p], y = VH - 120;
            vAnimone(MG.esp[p], x, y - 4, 90, 1);
            vRectR(x - 64, y - 10, 128, 44, 18, C4(0x2b2236, 1)); vRectR(x - 60, y - 6, 120, 36, 16, C4(p ? 0x7fc8ff : 0xffb3cf, 1)); }
    } else if (!strcmp(id, "bulles")) {
        for (int k = 0; k < 24; k++) if (MG.bl[k].on) { float x = MG.bl[k].x, y = MG.bl[k].y, r = MG.bl[k].r;
            vDisque(x, y, r, MG.bl[k].or_ ? C4(0xffd860, .45f) : C4(0xa8d8ff, .4f));
            vAnimone(MG.bl[k].e, x, y + r * 0.6f, r * 1.4f, .95f);
            vAnneau(x, y, r, 3, C4(0xffffff, .9f)); vDisque(x - r * 0.35f, y - r * 0.4f, r * 0.15f, C4(0xffffff, .9f)); }
        for (int p = 0; p <= MG.deux; p++) { Coul c = C4(p ? 0x3f7fe0 : 0xe8508a, 1); float x = MG.cx[p], y = MG.cy[p];
            vAnneau(x, y, 26, 4, c); vRect(x - 36, y - 2, 18, 4, c); vRect(x + 18, y - 2, 18, 4, c); vRect(x - 2, y - 36, 4, 18, c); vRect(x - 2, y + 18, 4, 18, c); }
    } else if (!strcmp(id, "memoire")) {
        for (int k = 0; k < 16; k++) { float x = mjCarteX(k), y = mjCarteY(k); int face = MG.vue[k] || MG.prise[k];
            int cur = !TACTILE && (MG.deux ? MG.curseur[MG.tour] : MG.curseur[0]) == k;
            if (cur) vRectR(x - 60, y - 66, 120, 132, 18, C4(MG.deux && MG.tour ? 0x3f7fe0 : 0xe8508a, 1));
            vRectR(x - 54, y - 60, 108, 120, 14, C4(0x2b2236, 1));
            vRectR(x - 50, y - 56, 100, 112, 12, C4(face ? (MG.prise[k] == 2 ? 0xd6ecff : MG.prise[k] ? 0xffe6f0 : 0xfff6e6) : 0xb98448, 1));
            if (face) vAnimone(MG.carte[k], x, y + 44, 92, 1); else vEtoile(x, y, 22, C4(0xf3d49a, 1)); }
        if (MG.deux) { snprintf(b, sizeof b, "Au tour du joueur %d", MG.tour + 1); vPastille(b, VW / 2, 140, 22, MG.tour ? 0xd6ecff : 0xffe6f0); }
        else { snprintf(b, sizeof b, "Coups : %d", MG.coups); vPastille(b, VW / 2, 140, 22, 0xfff6e6); }
    } else if (!strcmp(id, "course")) {
        for (int p = 0; p < 2; p++) { float y = 300 + p * 170, x0 = 140, x1 = VW - 160, f = clampf((p == 0 ? MG.pos[0] : MG.deux ? MG.pos[1] : MG.cpu) / 100.f, 0, 1);
            vRectR(x0 - 20, y - 20, x1 - x0 + 60, 70, 20, C4(0xd9b571, 1));
            for (int k = 0; k < 10; k++) vRect(x1 + 12, y - 20 + k * 7, 8, 7, C4(k & 1 ? 0x2b2236 : 0xffffff, 1));
            vAnimone(p == 0 ? MG.esp[0] : MG.deux ? MG.esp[1] : (MG.esp[1] == MG.esp[0] ? mjEspAuHasard(9) : MG.esp[1]), x0 + f * (x1 - x0), y + 40 - fabsf(sinf(MG.t * 14 + p)) * 12, 100, 1);
            vTexte(p == 0 ? "J1" : MG.deux ? "J2" : "Rival", 70, y + 14, 24, 0x2b2236); }
        vTexte(TACTILE ? "Touche l'écran très vite !" : MG.deux ? "J1 : A ou Entrée  -  J2 : A ou F, le plus vite possible !" : "Appuie sur A très vite !", VW / 2, VH - 60, 24, 0x2b2236);
    } else if (!strcmp(id, "rythme")) {
        for (int p = 0; p <= MG.deux; p++) { float cx = MG.deux ? (p ? VW * 0.75f : VW * 0.25f) : VW / 2.f, cy = VH * 0.62f;
            vAnneau(cx, cy, 52, 6, C4(0x2b2236, 1)); vAnneau(cx, cy, 44, 3, C4(p ? 0x7fc8ff : 0xffb3cf, 1));
            for (int k = 0; k < 16; k++) if (MG.note[p][k].on) { float y = cy - (2.0f - MG.note[p][k].t) * 220;
                vDisque(cx, y, 26, C4(0x2b2236, 1)); vDisque(cx, y, 22, C4(p ? 0x7fc8ff : 0xffb3cf, 1)); vEtoile(cx, y, 10, C4(0xfff6e6, 1)); }
            vAnimone(MG.esp[p], cx + 120, cy + 150 - fabsf(sinf(MG.t * 6)) * 10, 110, 1);
            if (MG.combo[p] > 1) { snprintf(b, sizeof b, "Combo x%d", MG.combo[p]); vPastille(b, cx, cy + 120, 20, 0xffe28a); } }
    } else if (!strcmp(id, "peche")) {
        vRect(0, VH * 0.45f, VW, VH * 0.55f, C4(0x5aa8e8, 1));
        for (int p = 0; p <= MG.deux; p++) { float cx = MG.deux ? (p ? VW * 0.75f : VW * 0.25f) : VW / 2.f, cy = VH * 0.62f, plonge = MG.pqMord[p] > 0 ? 14 : 0;
            vRect(cx - 1, 120, 2, cy - 120 + plonge, C4(0xffffff, .7f));
            vDisque(cx, cy + plonge, 16, C4(0x2b2236, 1)); vDisque(cx, cy - 4 + plonge, 13, C4(0xff5a5a, 1)); vDisque(cx, cy + 6 + plonge, 11, C4(0xfff6e6, 1));
            if (MG.pqMord[p] > 0) { vDisque(cx, cy - 80, 30, C4(0x2b2236, 1)); vDisque(cx, cy - 80, 26, C4(0xffd84a, 1)); vTexte("!", cx, cy - 80, 40, 0x2b2236); }
            if (MG.pqPeur[p] > 0) vTexte("Trop tôt !", cx, cy - 80, 26, 0xd9534f);
            vAnimone(MG.esp[p], cx - 120, VH * 0.45f + 10, 100, 1); }
        vTexte(TACTILE ? "Touche quand le bouchon plonge !" : "A (J2 : F) quand le bouchon plonge, pas avant !", VW / 2, VH - 50, 22, 0xfff6e6);
    } else if (!strcmp(id, "cache")) {
        for (int k = 0; k < 9; k++) { float x = mjBuissonX(k), y = mjBuissonY(k), sh = (k == MG.cacheOu && MG.cacheBouge < 0) ? sinf(MG.t * 40) * 6 : 0;
            for (int p = 0; p <= MG.deux; p++) if (!TACTILE && MG.cacheCur[p] == k) vAnneau(x, y, 82 - p * 8, 5, C4(p ? 0x3f7fe0 : 0xe8508a, 1));
            if (MG.cacheVu > 0 && k == MG.cacheOu) vAnimone(MG.cacheEsp, x, y + 40, 110, 1);
            else { vDisque(x - 30 + sh, y + 6, 40, C4(0x3f9a4a, 1)); vDisque(x + 30 + sh, y + 6, 40, C4(0x3f9a4a, 1)); vDisque(x + sh, y - 18, 46, C4(0x5fbf5f, 1)); vDisque(x - 14 + sh, y - 30, 12, C4(0x8fe08f, 1)); } }
        vTexte("Un buisson qui frémit cache un Animone. Trouve-le !", VW / 2, VH - 50, 22, 0x2b2236);
    } else if (!strcmp(id, "puzzle")) {
        for (int p = 0; p <= MG.deux; p++) {
            for (int k = 0; k < 9; k++) { int v = MG.tq[p][k]; float x = mjTqX(p, k), y = mjTqY(k);
                if (v == 8 && !MG.tqFini[p]) { vRectR(x - 60, y - 60, 120, 120, 16, C4(0x785a8c, .2f)); continue; }
                vRectR(x - 60, y - 60, 120, 120, 16, C4(0x2b2236, 1)); vRectR(x - 56, y - 56, 112, 112, 14, C4(v == k ? 0xd8f6e0 : 0xfff6e6, 1));
                vAnimone(MG.esp[p], x + 8, y + 46, 76, 1);
                snprintf(b, sizeof b, "%d", v + 1); vTexte(b, x - 38, y - 36, 26, 0x2b2236); }
            snprintf(b, sizeof b, "Coups : %d", MG.tqCoups[p]); vPastille(b, MG.deux ? (p ? VW * 0.75f : VW * 0.25f) : VW / 2.f, 150, 20, 0xfff6e6); }
        vTexte("Range les cases de 1 à 8 (le trou en bas à droite).", VW / 2, VH - 50, 22, 0x2b2236);
    }
}
static void minijeuDessiner2D(void) {
    if (!MG.etat) return;
    minijeuxCharger(); mjToile(); fin2D(); mjFond();
    MiniJeu *m = &MJ[MG.jeu]; char b[200];
    if (MG.etat == MJE_MENU) { arcadeMenuDessiner(); return; }
    mjDessinJeu(m->id);
    /* le haut : le score, le temps qui reste */
    if (MG.deux) { snprintf(b, sizeof b, "J1 : %d", MG.score[0]); vPastille(b, 140, 50, 26, 0xffb3cf); snprintf(b, sizeof b, "J2 : %d", MG.score[1]); vPastille(b, VW - 140, 50, 26, 0x7fc8ff); }
    else { snprintf(b, sizeof b, "Score : %d", MG.score[0]); vPastille(b, 160, 50, 26, 0xffb3cf); }
    if (MG.fin < 900 && MG.etat == MJE_JEU) { snprintf(b, sizeof b, "%d s", (int)ceilf(fmaxf(0, MG.fin - MG.t))); vPastille(b, VW / 2, 50, 26, 0xfff6e6); }
    if (TACTILE && MG.etat == MJE_JEU) vBouton("Quitter", MJ_QX, 78, 170, 52, 0, 0xd9d3c5);
    if (MG.etat == MJE_FIN) arcadeFinDessiner();
}

/* ---------------------------------------------------------------- les concours : le pupitre */
static void concoursPupitre(Habitant *h) {
    minijeuxCharger(); int co = -1; char b[220];
    if (!strncmp(h->role, "jeu:", 4)) co = concoursDe(h->role + 4);       /* « jeu:course » : le concours en cours de ce jeu */
    else for (int i = 0; i < nco; i++) if (!strcmp(CO[i].id, h->role)) co = i;
    if (co < 0 && nco) co = 0;
    if (co < 0) { dire("Le pupitre des concours. Il n'y a pas de concours en ce moment."); return; }
    Concours *c = &CO[co]; int jeu = mjIdx(c->jeu);
    snprintf(b, sizeof b, "%s : le meilleur score de la semaine à %s gagne !", c->nom, jeu >= 0 ? MJ[jeu].nom : c->jeu); dire(b);
    if (c->du[0]) { char p[24]; snprintf(p, sizeof p, "%s..%s", c->du, c->au[0] ? c->au : c->du);
        if (!dateDans(p)) { snprintf(b, sizeof b, "(Ce concours a lieu du %s au %s.)", c->du, c->au); dire(b); } }
    cJSON *cj = cJSON_CreateObject(); cJSON_AddStringToObject(cj, "concours", c->id);
    cJSON *r = quartierAppel("concours_classement", cj);
    if (r && !cJSON_GetObjectItem(r, "erreur")) {
        cJSON *it; int k = 0, l = snprintf(b, sizeof b, "Le classement de la semaine :");
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "classement")) if (k < 5 && l < (int)sizeof b - 40) { k++;
            l += snprintf(b + l, sizeof b - l, "%s %d. %s : %d", k == 1 ? "" : " /", k, jstr(it, "nom", "?"), (int)jnum(it, "score", 0)); }
        if (!k) snprintf(b + l, sizeof b - l, " personne n'a encore joué !");
        dire(b);
        const char *gagne = jstr(r, "prix", "");                    /* j'étais dans les trois premiers la semaine passée */
        if (gagne[0]) { char id[40]; int n = lireDon(gagne, id, sizeof id);
            if (objetDe(id) && n > 0) { sacAjouter(id, n); snprintf(b, sizeof b, "Bravo ! Tu étais sur le podium la semaine dernière : voici ton prix, %d x %s !", n, objetNom(id)); dire(b); sauvegarder(); } }
    } else dire("(Le classement se voit quand le NAS répond.)");
    cJSON_Delete(r);
    if (c->prix[0][0]) { char id[40]; int n = lireDon(c->prix[0], id, sizeof id); if (objetDe(id)) { snprintf(b, sizeof b, "Premier prix : %d x %s.", n, objetNom(id)); dire(b); } }
}

/* ---------------------------------------------------------------- dans le monde : la borne et le pupitre */
static Mesh PUPITRE_M, COUPE_M;
static const Mesh *recMesh(const char *nom);      /* recolte.h : le modèle d'un décor */
/* « bornes » d'arcade3d.json : le modèle de la borne d'un jeu, sinon une couleur après l'autre */
static const char *borneModele(const Habitant *h) {
    cJSON *b = cJSON_GetObjectItem(arJ(), "bornes"), *l = cJSON_GetObjectItem(b, "defaut"); const char *m = h->role[0] ? jstr(arFiche(h->role), "borne", "") : ""; int n = cJSON_GetArraySize(l);
    if (!m[0] && n) { const char *d = cJSON_GetStringValue(cJSON_GetArrayItem(l, abs(h->id) % n)); if (d) m = d; }
    return m[0] ? m : "borne-rose";
}
/* l'écran d'une borne : l'affiche de son jeu (« ecran » : x, y, z, demi-taille, angle) */
static const Mesh *borneEcran(const char *jeu) {
    static struct { char id[16]; Mesh m; } L[MJ_MAX + 1]; static int n, vu = -1;
    if (vu != contenuGen) { for (int i = 0; i < n; i++) liberer(&L[i].m); n = 0; vu = contenuGen; }
    for (int i = 0; i < n; i++) if (!strcmp(L[i].id, jeu)) return &L[i].m;
    cJSON *e = cJSON_GetObjectItem(cJSON_GetObjectItem(arJ(), "bornes"), "ecran"); if (n > MJ_MAX || cJSON_GetArraySize(e) < 5) return NULL;
    float q[5]; for (int i = 0; i < 5; i++) q[i] = (float)cJSON_GetArrayItem(e, i)->valuedouble;
    char ch[48]; snprintf(ch, sizeof ch, "arcade-%s", jeu); float t = (float)texTuile(ch); M4 m = transfo(v3(q[0], q[1], q[2]), v3(q[4], 0, 0), v3(q[3], q[3], 1)); Constr c = {0};
    const float P[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < 6; i++) cPointT(&c, m4point(m, v3(P[i][0], P[i][1], 0)), v3(0, 0, 1), v3(1, 1, 1), .8f, .5f + P[i][0] * .498f, .5f - P[i][1] * .498f, t);
    snprintf(L[n].id, sizeof L[n].id, "%s", jeu); L[n].m = envoyer(&c); return &L[n++].m;
}
static void minijeuxMeshes(void) {
    if (PUPITRE_M.n) return;
    Constr c = {0};
    /* le pupitre : un lutrin de bois, une coupe dorée dessus */
    cTronc(&c, transfo(v3(0, .45f, 0), v3(0, 0, 0), v3(1, .9f, 1)), .07f, .05f, couleurHex("#8a5a2b"), 0, 8);
    cBoite(&c, transfo(v3(0, .05f, 0), v3(0, 0, 0), v3(.22f, .05f, .22f)), couleurHex("#6b4220"), 0);
    cBoite(&c, transfo(v3(0, .93f, .03f), v3(-28, 0, 0), v3(.26f, .03f, .19f)), couleurHex("#a8794a"), 0);
    cBoite(&c, transfo(v3(0, .955f, .03f), v3(-28, 0, 0), v3(.2f, .01f, .14f)), couleurHex("#fff6e6"), .3f);
    PUPITRE_M = envoyer(&c);
    cTronc(&c, transfo(v3(0, .05f, 0), v3(0, 0, 0), v3(1, .1f, 1)), .07f, .05f, couleurHex("#c99a2e"), .3f, 10);
    cTronc(&c, transfo(v3(0, .14f, 0), v3(0, 0, 0), v3(1, .1f, 1)), .02f, .02f, couleurHex("#e8b83a"), .3f, 8);
    cTronc(&c, transfo(v3(0, .27f, 0), v3(0, 0, 0), v3(1, .18f, 1)), .04f, .1f, couleurHex("#ffd84a"), .5f, 12);
    COUPE_M = envoyer(&c);
}
static void minijeuDessinerObjet(Habitant *h, V3 p) {
    minijeuxMeshes();
    M4 m = m4mul(m4trans(p), m4rotY(h->tourne ? 0 : h->angle));      /* (tourné sur la carte : DESSIN_AUTOUR l'a déjà fait) */
    if (h->sorte == HB_MINIJEU) {
        const char *mod = borneModele(h); const Mesh *b = recMesh(mod), *e = strstr(mod, "pince") ? NULL : borneEcran(h->role[0] ? h->role : "briques");
        if (b) dessinerM(b, m);
        if (e) { float k = .94f + .06f * sinf(TEMPS * 2 + h->id); dessiner(e, m, k, k, k, 1); }      /* l'écran respire doucement */
    } else {
        dessinerM(&PUPITRE_M, m);
        dessinerM(&COUPE_M, m4mul(m4trans(vadd(p, v3(0, 1.0f, 0))), m4rotY(TEMPS * .8f)));
    }
}
/* la borne et le pupitre bloquent leur case (histoire.h, histoireCarte) ; elles regardent vers le bas de la salle, sauf si la carte les tourne (« angle ») */
static void minijeuxCarte(void) {
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_MINIJEU && h->sorte != HB_CONCOURS) continue;
        int x = (int)h->x, z = (int)h->z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; C.haut[z][x] = 16; }
        if (!h->tourne) h->angle = 0; }
}
