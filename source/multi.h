/* multi.h — jouer ensemble (comme multi.h d'Animone 2D) : quatre petites choses entre joueurs, réglées dans l'admin du NAS
   (« Jouer ensemble », reçues avec la présence : EL.multi) :
   - « Rejoindre un ami » : dans « Qui joue ? », on va directement à côté d'un joueur en ligne ;
   - les arrivées : un petit message quand un joueur se connecte ou s'en va ;
   - « Jouer à deux » sur la même console : une deuxième manette (un Joy-Con suffit) mène un deuxième héros,
     qui se promène à côté et combat avec son Animone (à deux contre un, comme en ligne, mais sur le même écran : B.duo) ;
   - le renfort : pendant un combat difficile, une fois par jour, on appelle l'Animone d'un ami (même pas connecté),
     qui aide quelques tours sans se faire toucher (B.rf) ; l'ami reçoit un petit cadeau par courrier.
   Inclus après minijeux.h (la 2e manette : MANETTE2) et en_ligne.h ; duoMon / duoMonOn sont déclarés dans monde.h. */

/* ---------------------------------------------------------------- les réglages (admin → Jouer ensemble) */
static struct {
    int maj;
    int rj, rjv, rjp;           /* rejoindre : permis, seulement vers une carte déjà visitée, son prix en pièces */
    int arr, arrs, arrd;        /* arrivées : les messages, un petit son, le délai avant « est parti » (secondes) */
    int duo, duod;              /* à deux : permis, la distance au-delà de laquelle le joueur 2 revient à côté */
    int rf, rft, rfe, rfd, rfr; /* renfort : permis, tours d'aide, niveau max (mon niveau + rfe), adversaire difficile (+rfd), restants aujourd'hui */
} MU = {-1, 1, 1, 0, 1, 1, 30, 1, 8, 1, 3, 2, 3, 0};
static void multiLire(void) {
    if (!EL.mx || EL.multiN == MU.maj) return;
    char t[400]; SDL_LockMutex(EL.mx); snprintf(t, sizeof t, "%s", EL.multi); MU.maj = EL.multiN; SDL_UnlockMutex(EL.mx);
    cJSON *j = cJSON_Parse(t); if (!j) return;
    MU.rj = (int)jnum(j, "rj", 1); MU.rjv = (int)jnum(j, "rjv", 1); MU.rjp = (int)jnum(j, "rjp", 0);
    MU.arr = (int)jnum(j, "arr", 1); MU.arrs = (int)jnum(j, "arrs", 1); MU.arrd = (int)jnum(j, "arrd", 30);
    MU.duo = (int)jnum(j, "duo", 1); MU.duod = (int)jnum(j, "duod", 8); if (MU.duod < 3) MU.duod = 3;
    MU.rf = (int)jnum(j, "rf", 1); MU.rft = (int)jnum(j, "rft", 3); MU.rfe = (int)jnum(j, "rfe", 2); MU.rfd = (int)jnum(j, "rfd", 3); MU.rfr = (int)jnum(j, "rfr", 0);
    if (MU.rft < 1) MU.rft = 1;
    cJSON_Delete(j);
}

/* ---------------------------------------------------------------- les arrivées
   On compare la liste des joueurs en ligne d'une fois sur l'autre. Un joueur qui disparaît moins de « arrd » secondes
   (un combat, un petit souci de réseau) ne fait aucun message. La première liste reçue ne fait pas de message non plus. */
#define ARR_MAX 32
static struct { char id[12], nom[44]; float vu; int la; } ARR[ARR_MAX];
static int narr = 0, arrPret = 0; static float arrT = 0;
static void arrAjouterNom(char *l, size_t cap, int *n, const char *nom) {
    size_t k = strlen(l);
    if (*n) snprintf(l + k, cap - k, ", %s", nom); else snprintf(l, cap, "%s", nom);
    (*n)++;
}
/* « Noé, Lila » → « Noé et Lila » */
static void arrEt(char *l, size_t cap) {
    char *v = strrchr(l, ','); if (!v) return;
    char fin[120]; snprintf(fin, sizeof fin, "%s", v + 2); *v = 0;
    size_t k = strlen(l); snprintf(l + k, cap - k, " et %s", fin);
}
static void multiArrivees(float dt) {
    arrT += dt;
    if (!EN_LIGNE) { narr = 0; arrPret = 0; return; }
    if (EL.vHors || !EL.reponses) return;                 /* pas de nouvelles du NAS : on ne dit rien */
    char arrive[200] = "", parti[200] = ""; int na = 0, np = 0;
    for (int i = 0; i < EL.vNtous; i++) {
        const char *id = EL.vTousId[i]; if (!id[0]) continue;
        int k = -1; for (int a = 0; a < narr; a++) if (!strcmp(ARR[a].id, id)) { k = a; break; }
        if (k < 0) {
            if (narr < ARR_MAX) k = narr++;
            else { k = 0; for (int a = 1; a < narr; a++) if (!ARR[a].la && (ARR[k].la || ARR[a].vu < ARR[k].vu)) k = a; }
            snprintf(ARR[k].id, sizeof ARR[k].id, "%s", id); ARR[k].la = 0;
        }
        snprintf(ARR[k].nom, sizeof ARR[k].nom, "%s", EL.vTous[i][0]);
        if (!ARR[k].la && arrPret) arrAjouterNom(arrive, sizeof arrive, &na, EL.vTous[i][0]);
        ARR[k].la = 1; ARR[k].vu = arrT;
    }
    float delai = MU.arrd > 0 ? (float)MU.arrd : 0.5f;
    for (int a = 0; a < narr; a++) if (ARR[a].la && arrT - ARR[a].vu > delai) { ARR[a].la = 0; arrAjouterNom(parti, sizeof parti, &np, ARR[a].nom); }
    arrPret = 1;
    if (!MU.arr || (!na && !np)) return;
    char b[260];
    if (na) { arrEt(arrive, sizeof arrive); snprintf(b, sizeof b, na > 1 ? "%s arrivent dans le jeu !" : "%s arrive dans le jeu !", arrive); infoBreve(b); if (MU.arrs) sfx_pop(); }
    else { arrEt(parti, sizeof parti); snprintf(b, sizeof b, np > 1 ? "%s ont quitté le jeu." : "%s a quitté le jeu.", parti); infoBreve(b); if (MU.arrs) sfx_back(); }
}

/* ---------------------------------------------------------------- rejoindre un ami (« Qui joue ? ») */
static int multiRejoignable(int i) { return i >= 0 && i < EL.vNtous && MU.rj && EL.vTousRj[i] && !EL.vTousIci[i]; }
/* une case libre près de (x, z) (pas un mur, pas un passage) */
static void caseLibrePres(float *x, float *z) {
    int cx = (int)floorf(*x), cz = (int)floorf(*z);
    for (int r = 0; r < 8; r++) for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
        int a = cx + dx, b = cz + dz;
        if ((abs(dx) != r && abs(dz) != r) || a < 0 || b < 0 || a >= C.L || b >= C.H || C.bloque[b][a]) continue;
        int pass = 0; for (int i = 0; i < C.npass; i++) if (C.pass[i].x == a && C.pass[i].y == b) pass = 1;
        if (pass) continue;
        *x = a + .5f; *z = b + .5f; return;
    }
}
static void multiMsg(const char *s) { snprintf(MN.msg, sizeof MN.msg, "%s", s); MN.msgT = 3; sfx_back(); }
static void multiRejoindre(int i) {
    if (i < 0 || i >= EL.vNtous) return;
    if (EL.vTousIci[i]) { multiMsg("Vous êtes déjà sur la même carte !"); return; }
    if (!multiRejoignable(i)) { multiMsg("On ne peut pas rejoindre ce joueur là où il est."); return; }
    if (MU.rjp > 0 && P.argent < MU.rjp) { char b[120]; snprintf(b, sizeof b, "Il faut %d pièces pour y aller directement.", MU.rjp); multiMsg(b); return; }
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "vers", EL.vTousId[i]);
    cJSON *r = elDemande("rejoindre", c, 1);
    if (!r || cJSON_GetObjectItem(r, "erreur")) { multiMsg(elErreur(r)); cJSON_Delete(r); return; }
    char carte[48], vd[80], nom[44]; snprintf(carte, sizeof carte, "%s", jstr(r, "carte", "")); snprintf(nom, sizeof nom, "%s", jstr(r, "nom", EL.vTous[i][0]));
    float x = (float)jnum(r, "x", -1), z = (float)jnum(r, "z", -1);
    cJSON_Delete(r);
    snprintf(vd, sizeof vd, "visite:%s", carte);
    if (!carte[0]) { multiMsg("Ce joueur n'est plus en ligne."); return; }
    if (MU.rjv && !aDrap(vd)) { char b[160]; snprintf(b, sizeof b, "Tu n'es jamais allé là où est %s : tu ne peux pas encore y aller directement.", nom); multiMsg(b); return; }
    if (MU.rjp > 0) P.argent -= MU.rjp;
    float a = M.camAngle;
    MN.page = PG_AUCUNE;
    mondeEntrer(carte, x >= 0 ? x + 1 : -1, z);
    if (x >= 0) { float nx = x + 1, nz = z; caseLibrePres(&nx, &nz); M.x = nx; M.z = nz; M.y = hauteurSol(nx, nz); M.caseX = (int)nx; M.caseZ = (int)nz; M.suiv = v3(nx, M.y, nz + .8f); M.ntrace = 0; }
    M.camAngle = a; M.fondu = 1;
    P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder();
    char b[120]; snprintf(b, sizeof b, "Tu rejoins %s !", nom); infoBreve(b);
}

/* ---------------------------------------------------------------- le renfort (en combat) */
typedef struct { char id[12], nom[44]; int enligne; Mon mon; } RfAmi;
static RfAmi RFA[8]; static int nrfa = 0, rfSel = 0;
static int renfortPossible(void) {
    multiLire();
    if (B.pvp || B.coop || B.rf || B.issue || B.geant || B.leg || !MU.rf || MU.rfr <= 0 || !EN_LIGNE || EL.vHors) return 0;
    Mon *m = &P.equipe[B.moi]; if (m->pv <= 0) return 0;
    if (B.gardien || (B.dresseur && B.style == SY_CHAMPION)) return 1;
    return B.sauvage.niv >= m->niv + MU.rfd;
}
static void renfortOuvrir(void) {
    cJSON *r = elDemande("renfort_liste", NULL, 1);
    if (!r || cJSON_GetObjectItem(r, "erreur")) { B.nev = B.iev = 0; evMsg("%s", elErreur(r)); B.etat = B_SUITE; cJSON_Delete(r); return; }
    nrfa = 0; MU.rfr = (int)jnum(r, "reste", MU.rfr);
    int cap = P.equipe[B.moi].niv + MU.rfe; if (cap < 1) cap = 1; if (cap > 100) cap = 100;
    cJSON *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "amis")) if (nrfa < 8) {
        RfAmi *a = &RFA[nrfa]; memset(a, 0, sizeof *a);
        snprintf(a->id, sizeof a->id, "%s", jstr(it, "id", "")); snprintf(a->nom, sizeof a->nom, "%s", jstr(it, "nom", "Ami"));
        a->enligne = (int)jnum(it, "enligne", 0);
        if (!monDeJSON(cJSON_GetObjectItem(it, "mon"), &a->mon, 0)) continue;
        if (a->mon.niv > cap) {                      /* un ami bien plus fort : il vient à peine plus fort que toi (réglage de l'admin) */
            Mon v = a->mon; a->mon = nouveauMon(v.esp, cap);
            snprintf(a->mon.surnom, sizeof a->mon.surnom, "%s", v.surnom); a->mon.brillant = v.brillant;
            a->mon.teinte = v.teinte; snprintf(a->mon.lignee, sizeof a->mon.lignee, "%s", v.lignee); a->mon.car = v.car; calculerStats(&a->mon);
        }
        a->mon.pv = a->mon.pvmax; a->mon.etat = a->mon.etatT = 0;
        nrfa++;
    }
    cJSON_Delete(r);
    if (MU.rfr <= 0) { B.nev = B.iev = 0; evMsg("Tu as déjà appelé un renfort aujourd'hui. Reviens demain !"); B.etat = B_SUITE; return; }
    if (!nrfa) { B.nev = B.iev = 0; evMsg("Aucun ami n'a d'Animone à prêter pour l'instant."); B.etat = B_SUITE; return; }
    B.etat = B_RENFORT; rfSel = 0;
}
static void renfortArrive(int i) {
    RfAmi *a = &RFA[i];
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "ami", a->id);
    cJSON *r = elDemande("renfort_appel", c, 1);
    B.nev = B.iev = 0; B.tev = 0;
    if (!r || cJSON_GetObjectItem(r, "erreur")) { evMsg("%s", elErreur(r)); cJSON_Delete(r); B.etat = B_SUITE; return; }
    MU.rfr = (int)jnum(r, "reste", 0);
    cJSON_Delete(r);
    B.rf = 1; B.rfT = MU.rft; B.allie = a->mon; B.allies[0] = a->mon; B.nallie = 1; B.iallie = 0; B.horsJeu[2] = 0;
    snprintf(B.allieNom, sizeof B.allieNom, "%s", a->nom);
    memset(B.mods[2], 0, sizeof B.mods[2]); B.koT[2] = 0; P.vus[a->mon.esp] = 1;
    B.pvAff[2] = B.pvCible[2] = (float)B.allie.pv;
    evMsg("Tu appelles %s à l'aide...", a->nom);
    evAjout(EV_ALLIE, 2, 0, NULL);
    evMsg("%s vient en renfort : %s entre dans le combat !", a->nom, B.allie.surnom);
    evMsg(B.rfT > 1 ? "Il va t'aider pendant %d tours." : "Il va t'aider pendant %d tour.", B.rfT);
    entree(2);
    B.etat = B_SUITE;
}
/* son attaque : la plus forte contre l'adversaire (types compris) */
static int allieChoix(void) {
    Mon *m = &B.allie; int best = -1; float bs = -1;
    for (int i = 0; i < m->natt; i++) {
        int a = m->att[i]; if (a < 0) continue;
        float sc = (float)ATT[a].puissance * ATT[a].precision / 100.f + 1;
        sc *= efficacite(ATT[a].type, &ESP[B.sauvage.esp]);
        for (int k = 0; k < ESP[m->esp].ntypes; k++) if (!strcmp(ESP[m->esp].types[k], ATT[a].type)) sc *= 1.5f;
        if (sc > bs) { bs = sc; best = a; }
    }
    return best < 0 ? m->att[0] : best;
}
/* après mon attaque et celle d'en face : l'Animone venu en renfort attaque à son tour */
static void renfortTour(void) {
    if (!B.rf || B.rfT <= 0 || B.allie.pv <= 0) return;
    if (B.sauvage.pv > 0 && P.equipe[B.moi].pv > 0) attaquer(2, allieChoix());
    if (--B.rfT <= 0) { evMsg("%s retourne auprès de %s. Merci pour le coup de main !", B.allie.surnom, B.allieNom); evAjout(EV_RFFIN, 2, 0, NULL); }
}
static void renfortMaj(void) {
    int n = nrfa;
    float lw = 620 * ECH, lx = ECR_L / 2 - lw / 2, ly = 130 * ECH;
    if (IN.haut && n) rfSel = (rfSel + n - 1) % n;
    if (IN.bas && n) rfSel = (rfSel + 1) % n;
    if (IN.tap) for (int i = 0; i < n; i++) if (touche(lx, ly + i * 70 * ECH, lw, 64 * ECH)) { rfSel = i; IN.a = 1; }
    if (IN.a && n) { renfortArrive(rfSel); return; }
    if (IN.b || (IN.tap && !touche(lx, ly, lw, n * 70 * ECH))) { B.etat = B_MENU; B.sel = 0; }
}
static void renfortDessiner(void) {
    rect(0, 0, ECR_L, ECR_H, C4(0x000000, .4f));
    float lw = 620 * ECH, lx = ECR_L / 2 - lw / 2, ly = 130 * ECH; char b[120];
    panneau(lx - 20 * ECH, ly - 80 * ECH, lw + 40 * ECH, nrfa * 70 * ECH + 140 * ECH);
    snprintf(b, sizeof b, MU.rfr > 1 ? "Qui appeler en renfort ? (encore %d aujourd'hui)" : "Qui appeler en renfort ? (une fois aujourd'hui)", MU.rfr);
    texteC(b, ECR_L / 2, ly - 64 * ECH, 25 * ECH, C4(0x5a3a1c, 1));
    for (int i = 0; i < nrfa; i++) {
        RfAmi *a = &RFA[i]; float yy = ly + i * 70 * ECH;
        rectR(lx, yy, lw, 64 * ECH, 14 * ECH, i == rfSel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
        if (i == rfSel) rectR(lx, yy, 8 * ECH, 64 * ECH, 4 * ECH, C4(0xe8642c, 1));
        texte(a->nom, lx + 22 * ECH, yy + 6 * ECH, 24 * ECH, C4(0x2f4030, 1));
        if (a->enligne) { float tw = largeurTexte(a->nom, 24 * ECH); rectR(lx + 34 * ECH + tw, yy + 10 * ECH, 86 * ECH, 24 * ECH, 12 * ECH, C4(0x5ad06a, 1)); texte("en ligne", lx + 44 * ECH + tw, yy + 12 * ECH, 16 * ECH, C4(0xffffff, 1)); }
        snprintf(b, sizeof b, "%s   Nv %d", a->mon.surnom, a->mon.niv); texte(b, lx + 22 * ECH, yy + 36 * ECH, 19 * ECH, C4(0x6c7f5f, 1));
        image2D(icone(a->mon.esp), lx + lw - 70 * ECH, yy + 2 * ECH, 60 * ECH, 60 * ECH, 1);
    }
    texteC("Son Animone t'aide quelques tours sans se faire toucher. Ton ami reçoit un petit cadeau pour le coup de main.",
           ECR_L / 2, ly + nrfa * 70 * ECH + 14 * ECH, 18 * ECH, C4(0x6c7f5f, 1));
}

/* ---------------------------------------------------------------- à deux sur la même console : la manette du joueur 2 */
static struct { float mx, my; int ok, back, up, down, left, right; } D2;
static int d2Prec = 0, d2Dir = 0; static float d2Rep = 0;
static void duoEntrees(float dt) {
    float mx = 0, my = 0; int ok = 0, back = 0;
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    if (ks) {           /* au clavier (PC) : I J K L pour marcher, O pour valider, P pour revenir (W A S D mène déjà le joueur 1) */
        mx += (float)(ks[SDL_SCANCODE_L] - ks[SDL_SCANCODE_J]); my += (float)(ks[SDL_SCANCODE_K] - ks[SDL_SCANCODE_I]);
        ok |= ks[SDL_SCANCODE_O]; back |= ks[SDL_SCANCODE_P];
    }
    if (!MANETTE2) for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) {
        SDL_GameController *g = SDL_GameControllerOpen(i); if (g && g != MANETTE) { MANETTE2 = g; break; } }
    if (MANETTE2 && !SDL_GameControllerGetAttached(MANETTE2)) { SDL_GameControllerClose(MANETTE2); MANETTE2 = NULL; }
    if (MANETTE2) { JIn j = {0}; int a = 0; mjManette(MANETTE2, &j, &a);
        if (j.mx * j.mx + j.my * j.my > 0.16f) { mx = j.mx; my = j.my; }
        ok |= a; back |= SDL_GameControllerGetButton(MANETTE2, SDL_CONTROLLER_BUTTON_B); }
    D2.mx = clampf(mx, -1, 1); D2.my = clampf(my, -1, 1);
    D2.ok = ok && !(d2Prec & 1); D2.back = back && !(d2Prec & 2); d2Prec = (ok ? 1 : 0) | (back ? 2 : 0);
    D2.up = D2.down = D2.left = D2.right = 0;
    int dir = fabsf(D2.mx) > fabsf(D2.my) ? (D2.mx < -0.5f ? 3 : D2.mx > 0.5f ? 4 : 0) : (D2.my < -0.5f ? 1 : D2.my > 0.5f ? 2 : 0);
    int pousse = 0;
    if (dir != d2Dir) { d2Dir = dir; d2Rep = 0.38f; pousse = dir; }
    else if (dir) { d2Rep -= dt; if (d2Rep <= 0) { d2Rep = 0.13f; pousse = dir; } }
    if (pousse == 1) D2.up = 1; if (pousse == 2) D2.down = 1; if (pousse == 3) D2.left = 1; if (pousse == 4) D2.right = 1;
}

/* ---------------------------------------------------------------- à deux : le joueur 2 sur la carte */
static const char *DUO_CHEVEUX[6] = {"#2b1d14", "#d8a24a", "#8a3b1c", "#1d1d2b", "#c96a3c", "#5a3a2a"}, *DUO_HABIT[6] = {"#b04a6a", "#3c6fb0", "#6a4ab0", "#c08a2c", "#2c9a8a", "#8a2c2c"};
static const char *DUO_MOTS[5] = {"", "Coucou !", "Par ici !", "Bravo !", "On y va ?"};
static struct { int on, tenue, emo, corpsFait, corpsTenue; float x, y, z, angle, marche, vitesse, emoT; V3 suiv; float suivAngle; Lecteur lect; PersoM pm; char nom[20], carte[40]; } DUO;
static int duoActif(void) { if (!duoMonOn) DUO.on = 0; return DUO.on; }
static void duoPlacer(void) {
    float x = M.x - sinf(M.angle) * 1.2f, z = M.z - cosf(M.angle) * 1.2f;   /* derrière le joueur 1, ou à côté */
    int cx = (int)floorf(x), cz = (int)floorf(z);
    if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.bloque[cz][cx]) { x = M.x; z = M.z; caseLibrePres(&x, &z); }
    DUO.x = x; DUO.z = z; DUO.y = hauteurSol(x, z); DUO.angle = M.angle; DUO.suiv = v3(x, DUO.y, z - .8f);
    snprintf(DUO.carte, sizeof DUO.carte, "%s", C.id);
}
static void duoMaj(float dt) {
    if (!duoActif()) return;
    if (strcmp(DUO.carte, C.id)) duoPlacer();          /* une autre carte : il arrive avec nous */
    duoEntrees(dt);
    if (DUO.emoT > 0) DUO.emoT -= dt;
    float l = sqrtf(D2.mx * D2.mx + D2.my * D2.my);
    if (l > 0.35f) {        /* il marche dans le sens de la caméra, comme le joueur 1 */
        float rx = cosf(M.camAngle), rz = -sinf(M.camAngle), fx = -sinf(M.camAngle), fz = -cosf(M.camAngle);
        float vx = rx * D2.mx - fx * -D2.my, vz = rz * D2.mx - fz * -D2.my, n = sqrtf(vx * vx + vz * vz); if (n < 1e-4f) n = 1;
        int course = l > 0.82f;
        float v = vitesseDe(course ? "course" : "marche", course ? 5.6f : 3.4f) * platBonus(EP_VITESSE);
        DUO.angle = angleVers(DUO.angle, atan2f(vx, vz), clampf(dt * 12, 0, 1));
        physDeplacer(&DUO.x, &DUO.z, vx / n * v * dt, vz / n * v * dt, 0.24f);
        DUO.marche += dt * (course ? 15 : 11); DUO.vitesse = v;
    } else { DUO.marche = 0; DUO.vitesse = 0; }
    DUO.y = hauteurSol(DUO.x, DUO.z);
    { V3 d = v3(DUO.x - DUO.suiv.x, 0, DUO.z - DUO.suiv.z); float k = vlen(d);       /* son Animone le suit à 0,9 m */
      if (k > .9f) { DUO.suiv.x += d.x / k * (k - .9f); DUO.suiv.z += d.z / k * (k - .9f); DUO.suivAngle = atan2f(d.x, d.z); } }
    { Modele *mo = &espece(duoMon.esp)->modele; lecteurJouer(&DUO.lect, mo, DUO.vitesse <= 0 ? "attente" : DUO.vitesse > 4 ? "course" : "marche"); lecteurAvancer(&DUO.lect, dt); }
    if (D2.ok) { DUO.emo = DUO.emo % 4 + 1; DUO.emoT = 2.5f; sfx_ok(); }      /* le joueur 2 dit un petit mot */
    /* trop loin (ou coincé derrière un mur) : il revient à côté du joueur 1 */
    if (fabsf(DUO.x - M.x) > MU.duod || fabsf(DUO.z - M.z) > MU.duod) { duoPlacer(); sfx_pop(); }
}
static void duoDessiner3D(void) {
    if (!duoActif()) return;
    if (!DUO.corpsFait || DUO.corpsTenue != DUO.tenue) {
        Look l; memset(&l, 0, sizeof l); int nm = apModeles();      /* un des modèles tout prêts, puis les mêmes avec d'autres couleurs */
        if (nm) lookLire(&l, apModele(DUO.tenue % nm, "look"));
        if (!nm || DUO.tenue >= nm) { l.coul[AP_CHEVEUX] = apHex(DUO_CHEVEUX[DUO.tenue % 6]); l.coul[AP_HAUT] = apHex(DUO_HABIT[(DUO.tenue / 6 + DUO.tenue) % 6]); }
        persoLiberer(&DUO.pm); persoConstruire(&l, &DUO.pm);
        DUO.corpsFait = 1; DUO.corpsTenue = DUO.tenue;
    }
    dessinerPersoM(&DUO.pm, v3(DUO.x, DUO.y, DUO.z), DUO.angle, DUO.marche, TEMPS);
    Espece *s = espece(duoMon.esp); float k = 0.62f * s->echelle; V3 p = v3(DUO.suiv.x, hauteurSol(DUO.suiv.x, DUO.suiv.z), DUO.suiv.z);
    float cr = 1, cg = 1, cb = 1; monTeinteRGB(&duoMon, &cr, &cg, &cb);
    dessinerEspece(s, m4mul(m4trans(p), m4mul(m4rotY(DUO.suivAngle), m4echelle(v3(k, k, k)))), &DUO.lect, lodPourDistance(vlen(vsub(p, CAM))), cr, cg, cb, 1);
    dessinerOmbre(p, 0.3f);
}
static void duoDessiner2D(void) {
    if (!duoActif()) return;
    float x, y; if (!versEcran(v3(DUO.x, DUO.y + 1.55f, DUO.z), &x, &y)) return;
    float w = largeurTexte(DUO.nom, 19 * ECH) + 22 * ECH;
    rectR(x - w / 2, y - 30 * ECH, w, 28 * ECH, 14 * ECH, C4(0x3f9d5c, .9f));
    texteC(DUO.nom, x, y - 27 * ECH, 19 * ECH, C4(0xffffff, 1));
    if (DUO.emoT > 0 && DUO.emo > 0 && DUO.emo <= 4) {
        const char *m = DUO_MOTS[DUO.emo]; float ew = largeurTexte(m, 21 * ECH) + 30 * ECH, b = sinf(TEMPS * 6) * 3 * ECH;
        rectR(x - ew / 2, y - 72 * ECH + b, ew, 36 * ECH, 16 * ECH, C4(0xfff0a8, 1)); texteC(m, x, y - 66 * ECH + b, 21 * ECH, C4(0x2f4030, 1));
    }
}

/* ---------------------------------------------------------------- à deux : le combat (le côté 2 est le joueur 2)
   Le combat à deux contre un d'en_ligne.h (coopTour), calculé ici (B.pvp = 0, B.duo = 1) : chacun choisit son attaque. */
static void duoCombat(void) {
    if (!duoActif() || B.pvp || B.coop || B.rf || B.geant || duoMon.pv <= 0) return;
    B.coop = 1; B.duo = 1; B.duoXp = 0;
    if (!B.dresseur) { B.adv[0] = B.sauvage; B.nadv = 1; B.iadv = 0; }
    B.allie = duoMon; B.allies[0] = duoMon; B.nallie = 1; B.iallie = 0; B.horsJeu[2] = 0; B.cible = 0;
    snprintf(B.allieNom, sizeof B.allieNom, "%s", DUO.nom);
    memset(B.mods[2], 0, sizeof B.mods[2]); B.koT[2] = 0;
    B.pvAff[2] = B.pvCible[2] = (float)B.allie.pv;
    evAjout(EV_ALLIE, 2, 0, NULL);
    evMsg("%s envoie %s !", B.allieNom, B.allie.surnom);
    entree(2);
}
/* ---------------------------------------------------------------- les combats en duo (comme combatEnDuo d'Animone 2D)
   Un dresseur qui a un partenaire (« duo » sur la carte) : mes deux premiers Animones en forme se battent ensemble (je choisis
   les deux attaques, comme à deux sur la même console), contre l'équipe des deux dresseurs, qui joue deux fois par tour. */
static void combatEnDuo(const char *partenaire) {
    if (B.pvp || B.coop || B.rf || B.geant || !B.dresseur) return;
    int j = -1; for (int i = 0; i < P.n; i++) if (i != B.moi && P.equipe[i].pv > 0) { j = i; break; }
    char nom[96]; snprintf(nom, sizeof nom, "%s et %s", B.nomDr, partenaire); snprintf(B.nomDr, sizeof B.nomDr, "%.*s", (int)sizeof B.nomDr - 1, nom);
    B.foeDouble = 1;
    if (j < 0) { evMsg("%s : « Un seul Animone en forme ? On joue quand même deux fois par tour ! »", B.nomDr); return; }
    B.coop = 1; B.duo = 1; B.duoXp = 0; B.duoEquipe = 1; B.duoEquipeIdx = j;
    B.allie = P.equipe[j]; B.allies[0] = P.equipe[j]; B.nallie = 1; B.iallie = 0; B.horsJeu[2] = 0; B.cible = 0;
    snprintf(B.allieNom, sizeof B.allieNom, "%s", EL.nom[0] ? EL.nom : "Toi");
    memset(B.mods[2], 0, sizeof B.mods[2]); B.koT[2] = 0;
    B.pvAff[2] = B.pvCible[2] = (float)B.allie.pv;
    evAjout(EV_ALLIE, 2, 0, NULL);
    evMsg("Un combat en duo ! %s vient aussi !", B.allie.surnom);
    entree(2);
}
/* le joueur 1 a choisi (mien : « a:<id> », « p » sans Animone) : au joueur 2 */
static void duoChoisir(int att) {
    if (att >= 0) B.sacObj[0] = 0;       /* il a changé d'avis : il attaque, l'objet reste dans le sac */
    if (att >= 0) snprintf(B.duoMien, sizeof B.duoMien, "a:%s", ATT[att].id); else snprintf(B.duoMien, sizeof B.duoMien, "p");
    if (B.horsJeu[2] || B.allie.pv <= 0 || B.allie.natt <= 0) { coopTour(B.duoMien, "p"); B.etat = B_SUITE; return; }
    B.etat = B_DUO; B.sel = 0;
}
/* le joueur 2 choisit avec sa manette (ou celle du joueur 1) : on mêle ses touches à celles du joueur 1 */
static void duoEntreesCombat(void) {
    duoEntrees(1 / 60.f);
    IN.haut |= D2.up; IN.bas |= D2.down; IN.gauche |= D2.left; IN.droite |= D2.right; IN.a |= D2.ok; IN.b |= D2.back;
}
static void duoAttaqueChoisie(int att) {
    char sien[40]; snprintf(sien, sizeof sien, "a:%s", ATT[att].id);
    coopTour(B.duoMien, sien); B.etat = B_SUITE;
}
/* après un K.O. (à la place d'apresKO) : comme à deux contre un en ligne, avec l'expérience et les pièces d'un combat seul */
static void duoApresKO(void) {
    B.adv[B.iadv] = B.sauvage; B.allies[B.iallie] = B.allie;
    if (B.sauvage.pv <= 0) {
        if (P.equipe[B.moi].pv > 0) gagnerXP();
        combatCharger();
        if (B.allie.pv > 0) B.duoXp += regleXpGagnee(ESP[B.sauvage.esp].xp, B.sauvage.niv, B.allie.niv, DIFF[diffIdx()].xp * feteMult("xp"), 1);
        int s1 = B.dresseur ? advDebout() : -1;
        if (s1 >= 0) { B.iadv = s1; B.sauvage = B.adv[s1]; memset(B.mods[1], 0, sizeof B.mods[1]);
            evMsg("%s envoie %s !", B.nomDr, ESP[B.sauvage.esp].nom); evAjout(EV_ENVOI, 1, s1, NULL); entree(1); }
        else {
            P.victoires++; missionEvent(MI_VAINCRE, "", 1);
            if (B.dresseur) { evMsg("Vous avez battu %s !", B.nomDr); int g = (int)(B.argent * DIFF[diffIdx()].argent * platBonus(EP_ARGENT) * feteMult("argent")); if (g > 0) { P.argent += g; evMsg("Tu gagnes %d pièces.", g); } }
            evAjout(EV_FIN, 0, 1, NULL); return;
        }
    }
    if (!B.horsJeu[0] && P.equipe[B.moi].pv <= 0) {
        int s0 = premierDebout();
        if (B.duoEquipe) { s0 = -1; for (int i = 0; i < P.n; i++) if (i != B.duoEquipeIdx && P.equipe[i].pv > 0) { s0 = i; break; } }   /* pas celui qui est déjà l'allié */
        if (s0 >= 0) { B.moi = s0; memset(B.mods[0], 0, sizeof B.mods[0]); evAjout(EV_CHANGE, 0, s0, NULL); evMsg("Vas-y, %s !", P.equipe[s0].surnom); entree(0); }
        else { B.horsJeu[0] = 1; evMsg("Tu n'as plus d'Animone en forme : tu encourages %s !", B.allieNom); }
    }
    if (!B.horsJeu[2] && B.allie.pv <= 0) { B.horsJeu[2] = 1; if (B.duoEquipe) evMsg("%s ne peut plus se battre.", B.allie.surnom); else evMsg("%s n'a plus d'Animone en forme : il t'encourage !", B.allieNom); }
    if (B.horsJeu[0] && B.horsJeu[2]) { evMsg("Vous n'avez plus d'Animone en forme…"); evMsg("Vous courez vous reposer à Bourg-Trèfle."); evAjout(EV_FIN, 0, 2, NULL); }
}
/* après le combat : le joueur 2 reprend son Animone (ses PV, et l'expérience s'il a gagné) */
static void duoApresCombat(void) {
    if (!B.duo) return;
    B.coop = 0; B.duo = 0;
    if (B.duoEquipe) {          /* combat en duo : mon 2e Animone reprend ses PV, et l'expérience s'il a gagné */
        int j = B.duoEquipeIdx; B.duoEquipe = 0;
        if (j < 0 || j >= P.n || P.equipe[j].esp != B.allie.esp) return;
        Mon *m = &P.equipe[j]; m->pv = B.allie.pv; m->etat = B.allie.etat; m->etatT = B.allie.etatT;
        if ((B.issue == 1 || B.issue == 4) && m->pv > 0 && B.duoXp > 0 && m->niv < 100) {
            m->xp += B.duoXp; while (m->niv < 100 && m->xp >= xpPourNiveau(m->niv + 1)) { int om = m->pvmax; m->niv++; calculerStats(m); m->pv += m->pvmax - om; }
            amiGain(m, 2); }
        return;
    }
    if (!duoMonOn) return;
    duoMon.pv = B.allie.pv; duoMon.etat = B.allie.etat; duoMon.etatT = B.allie.etatT;
    if (B.issue == 2) { duoMon.pv = duoMon.pvmax; duoMon.etat = 0; }
    if ((B.issue == 1 || B.issue == 4) && duoMon.pv > 0 && B.duoXp > 0 && duoMon.niv < 100) {
        duoMon.xp += B.duoXp; int avant = duoMon.niv;
        while (duoMon.niv < 100 && duoMon.xp >= xpPourNiveau(duoMon.niv + 1)) { int om = duoMon.pvmax; duoMon.niv++; calculerStats(&duoMon); duoMon.pv += duoMon.pvmax - om; }
        amiGain(&duoMon, 2);
        if (duoMon.niv > avant) { char b[120]; snprintf(b, sizeof b, "%s : %s monte au niveau %d !", DUO.nom, duoMon.surnom, duoMon.niv); infoBreve(b); }
    }
}

/* ---------------------------------------------------------------- à deux : la page « Jouer à deux » (menu) */
typedef struct { int equipe, idx; } DuoCand;
static DuoCand DCA[64]; static int ndca = 0, dcaSel = 0;
static int resForce(const Mon *m) { return m->niv * 1000 + m->pvmax; }
static void duoCandidats(void) {
    ndca = 0;
    for (int i = 1; i < P.n && ndca < 64; i++) { DCA[ndca].equipe = 1; DCA[ndca].idx = i; ndca++; }
    int pris[64]; int np = 0;          /* puis les plus forts de la réserve (pas ceux du ranch) */
    while (ndca < 64 && np < 40) {
        int best = -1;
        for (int i = 0; i < P.nres; i++) { if (P.reserve[i].ranch) continue; int deja = 0; for (int k = 0; k < np; k++) if (pris[k] == i) deja = 1;
            if (!deja && (best < 0 || resForce(&P.reserve[i]) > resForce(&P.reserve[best]))) best = i; }
        if (best < 0) break;
        pris[np++] = best; DCA[ndca].equipe = 0; DCA[ndca].idx = best; ndca++;
    }
    if (dcaSel >= ndca) dcaSel = 0;
}
static Mon *duoCandMon(int k) { if (k < 0 || k >= ndca) return NULL; return DCA[k].equipe ? &P.equipe[DCA[k].idx] : &P.reserve[DCA[k].idx]; }
static int duoMenuVisible(void) { multiLire(); return MU.duo || duoMonOn; }
static void duoOuvrir(void) {
    if (!MU.duo && !duoMonOn) { snprintf(MN.msg, sizeof MN.msg, "« Jouer à deux » est éteint dans l'admin."); MN.msgT = 2; return; }
    if (!DUO.nom[0]) { snprintf(DUO.nom, sizeof DUO.nom, "Joueur 2"); DUO.tenue = rand() % 36; }
    duoCandidats(); pageOuvrir(PG_DUO);
}
static void duoCommencer(void) {
    Mon *m = duoCandMon(dcaSel); if (!m) return;
    duoMon = *m; duoMonOn = 1;
    if (DCA[dcaSel].equipe) { int i = DCA[dcaSel].idx; for (int k = i; k < P.n - 1; k++) P.equipe[k] = P.equipe[k + 1]; P.n--; }
    else { int i = DCA[dcaSel].idx; for (int k = i; k < P.nres - 1; k++) P.reserve[k] = P.reserve[k + 1]; P.nres--; }
    DUO.on = 1; DUO.emoT = 0; DUO.lect = lecteurNeuf(); duoPlacer();
    char b[120]; snprintf(b, sizeof b, "%s arrive avec %s !", DUO.nom, duoMon.surnom); infoBreve(b);
    sfx_ok(); P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder(); MN.page = PG_AUCUNE;
}
static void duoArreter(void) {
    char b[120];
    if (duoMonOn) {
        if (P.n < 6) { P.equipe[P.n++] = duoMon; snprintf(b, sizeof b, "%s rentre chez lui. %s revient dans ton équipe.", DUO.nom, duoMon.surnom); }
        else { if (P.nres < MAX_RESERVE) P.reserve[P.nres++] = duoMon; snprintf(b, sizeof b, "%s rentre chez lui. %s t'attend à la réserve.", DUO.nom, duoMon.surnom); }
    } else snprintf(b, sizeof b, "%s rentre chez lui.", DUO.nom);
    duoMonOn = 0; DUO.on = 0;
    infoBreve(b); sfx_back(); P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder(); MN.page = PG_AUCUNE;
}
/* les lignes : l'Animone du joueur 2, sa tenue, c'est parti (ou arrêter) */
static int duoLignes(void) { return duoActif() ? 2 : 3; }
static void duoPageMaj(int retour) {
    duoEntrees(1 / 60.f);
    if (retour || D2.back) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_DUO); return; }
    int on = duoActif(), ligne = on ? MN.sel + 1 : MN.sel;          /* 0 Animone, 1 tenue, 2 c'est parti / arrêter */
    if (ligne == 0 && ndca && (IN.gauche || IN.droite || D2.left || D2.right || IN.a)) { dcaSel = (dcaSel + ((IN.gauche || D2.left) ? ndca - 1 : 1)) % ndca; return; }
    if (ligne == 1 && (IN.a || IN.gauche || IN.droite || D2.left || D2.right)) { DUO.tenue = (DUO.tenue + ((IN.gauche || D2.left) ? 35 : 1)) % 36; return; }
    if (ligne == 2 && (IN.a || D2.ok)) {
        if (on) duoArreter();
        else if (!ndca) { snprintf(MN.msg, sizeof MN.msg, "Il faut un deuxième Animone (dans l'équipe ou la réserve) pour le joueur 2."); MN.msgT = 3; }
        else duoCommencer();
    }
}
static void duoPageDessiner(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); char b[160];
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx;
    cadre("Jouer à deux");
    int on = duoActif(); Mon *m = on ? &duoMon : duoCandMon(dcaSel); int k = 0;
    if (!on) { if (m) snprintf(b, sizeof b, "%s  Nv %d  (%d / %d, %s)", m->surnom, m->niv, dcaSel + 1, ndca, DCA[dcaSel].equipe ? "équipe" : "réserve");
               else snprintf(b, sizeof b, "aucun");
               ligneListe(k, MN.sel == k, "Son Animone", b); k++; }
    snprintf(b, sizeof b, "%d / 36", DUO.tenue + 1); ligneListe(k, MN.sel == k, "Sa tenue", b); k++;
    ligneListe(k, MN.sel == k, on ? "Arrêter de jouer à deux" : "C'est parti !", "");
    if (m) { image2D(icone(m->esp), dx + dw / 2 - 80 * ECH, ly, 160 * ECH, 160 * ECH, 1);
             if (on) snprintf(b, sizeof b, "%s joue avec %s (Nv %d)", DUO.nom, m->surnom, m->niv);
             else snprintf(b, sizeof b, "Le joueur 2 jouera avec %s (Nv %d)", m->surnom, m->niv);
             texteC(b, dx + dw / 2, ly + 170 * ECH, 20 * ECH, C4(0x5a3a1c, 1)); }
    texteBloc("Un deuxième joueur prend une autre manette (sur la Switch, un Joy-Con suffit). Il se promène à côté de toi et combat à tes côtés avec son Animone : "
              "à chaque tour, chacun choisit son attaque. Les captures et les pièces vont dans ta partie. Joueur 2 : stick pour marcher, A pour dire un petit mot "
              "(au clavier : I J K L et O).", dx, ly + 210 * ECH, dw, 19 * ECH, C4(0x6c7f5f, 1));
    aide("A, gauche ou droite : changer    B : retour");
}

/* ---------------------------------------------------------------- à chaque image (main.c) */
static void multiMaj(float dt) {
    multiLire();
    if (ETAT == E_MONDE || ETAT == E_COMBAT) multiArrivees(dt);
}
