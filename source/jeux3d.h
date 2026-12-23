/* jeux3d.h — la Place des Jeux (idées 1 à 6 choisies par steve, 2026-12-23 ; style cosy et chibi) : des mini-jeux dans le monde en 3D.
   Réglages : contenu/jeux3d.json (atelier → Place des Jeux). Modèles et carte : tools/jeux3d.py (decors3d.json, cartes/place-des-jeux.json).
     jeux_course.h  la course d'Animone : un circuit, des obstacles, chaque squelette court à sa façon ;
     jeux_peche.h   le concours de pêche : le plus de kilos avant la fin du temps, contre trois pêcheurs ;
     jeux_cuisine.h la cuisine rapide : les commandes des habitants ;
     jeux_cache.h   le cache-cache : des Animones cachés dans un vrai village ;
     jeux_danse.h   le grand bal : les flèches en rythme, le héros et son Animone dansent ;
     jeux_echoppe.h les tickets gagnés, échangés contre des meubles, des tenues et des graines.
   Un habitant au rôle « fete-course », « fete-peche », « fete-cuisine », « fete-cache », « fete-danse » lance le jeu, « fete-echoppe » ouvre
   l'échoppe, « fete-accueil » explique. Ici : le panneau d'accueil (niveau, Animone, classement), 3-2-1, la pause, le résultat, les tickets.
   Le classement de la semaine du village est celui des concours (/api/jeu/concours_*, « prix » de chaque jeu).
   L'arche d'entrée (« entree ») est posée par le jeu sur sa carte : une carte déjà changée sur le NAS la reçoit quand même. */
#pragma once

enum { JC_COURSE, JC_PECHE, JC_CUISINE, JC_CACHE, JC_DANSE, JC_N };
static const char *JC_ID[JC_N] = {"course", "peche", "cuisine", "cache", "danse"};
enum { JX_RIEN, JX_ACCUEIL, JX_CLASSEMENT, JX_DEPART, JX_JEU, JX_PAUSE, JX_FIN, JX_ECHOPPE };
static const char *JX_NIVEAUX[3] = {"Facile", "Normal", "Expert"};
typedef struct { float mx, my; int a, tenu, y, b, dir; } JxIn;          /* dir : la flèche appuyée à cette image (1 gauche, 2 droite, 3 haut, 4 bas) */
static struct {
    int etat, jeu, niv, mon, sel, premier;
    float t, compte, reste;                    /* t : depuis le début de cet écran ; compte : 3-2-1 ; reste : le temps qui reste (0 : pas de chrono) */
    int score, medaille, tickets, record, envoye; char detail[160];
    char retCarte[48]; float retX, retZ, retA, retCam, retVoulu; int retour;
    V3 oeil, cible; int camOn;                 /* la caméra du jeu (douce) */
    char msg[80]; float msgT; unsigned msgC;   /* un grand mot au milieu : « Parfait ! » */
    char lignes[10][96]; int nlignes;          /* le classement */
} JX;
static struct { int force; JxIn in; } JXT;     /* les essais jouent à la place du joueur */
static JxIn JE;
static cJSON *JX_J;
static cJSON *jxJ(void) { static int lu = 0; if (!lu || !JX_J) { lu = 1; if (JX_J) cJSON_Delete(JX_J); JX_J = lireJSON("jeux3d.json"); if (!JX_J) JX_J = cJSON_CreateObject(); } return JX_J; }
static cJSON *jxDe(int k) { return cJSON_GetObjectItem(jxJ(), JC_ID[k]); }
static cJSON *jxJeu(void) { return jxDe(JX.jeu); }
static float jxN(cJSON *o, const char *cle, float def) { return (float)jnum(o, cle, def); }
/* la valeur k d'une liste de nombres (« paliers », « force »…) */
static float jxL(cJSON *o, const char *cle, int k, float def) { cJSON *l = cJSON_GetObjectItem(o, cle), *v = cJSON_GetArrayItem(l, k); return cJSON_IsNumber(v) ? (float)v->valuedouble : def; }
static const char *jxTicket(void) { return jstr(cJSON_GetObjectItem(jxJ(), "tickets"), "objet", "ticket-fete"); }
static int jeux3dActif(void) { return JX.etat != JX_RIEN && !(JX.jeu == JC_CACHE && JX.etat == JX_JEU); }      /* (au cache-cache, on se promène vraiment) */
static int jeux3dEnJeu(void) { return JX.etat == JX_JEU || JX.etat == JX_DEPART || JX.etat == JX_PAUSE || JX.etat == JX_FIN; }
static float jxAlea(void) { static unsigned g = 2463534242u; g ^= g << 13; g ^= g >> 17; g ^= g << 5; return (float)(g & 0xffffff) / 16777216.f; }
static void jxMot(const char *s, unsigned c, float duree) { snprintf(JX.msg, sizeof JX.msg, "%s", s); JX.msgC = c; JX.msgT = duree; }

/* ---------------------------------------------------------------- les modèles (decors3d.json), faits à la première image */
#define JX_MODELES 60
static struct { char nom[24]; Mesh m; } JXM[JX_MODELES]; static int NJXM;
static Mesh *jxModele(const char *nom) {
    for (int i = 0; i < NJXM; i++) if (!strcmp(JXM[i].nom, nom)) return &JXM[i].m;
    if (NJXM >= JX_MODELES) return &JXM[0].m;
    int i = NJXM++; snprintf(JXM[i].nom, sizeof JXM[i].nom, "%s", nom);
    cJSON *d = decorJSON(nom); Constr c = {0};
    if (d) { M4 g = MB; MB = m4id(); meubleFormes(&c, d); MB = g; }
    if (c.n) JXM[i].m = envoyer(&c);
    return &JXM[i].m;
}
static void jxPoser(const char *nom, V3 p, float angle, float k) {
    Mesh *m = jxModele(nom); if (!m->n || !boiteVisible(vadd(p, v3(-3, -.5f, -3)), vadd(p, v3(3, 3.5f, 3)))) return;
    dessinerM(m, m4mul(m4trans(p), m4mul(m4rotY(angle), m4echelle(v3(k, k, k)))));
}
/* les petites images en 3D dans l'interface (un ingrédient, une baie) : notées pendant le dessin 2D, dessinées toutes ensemble par-dessus (jxIconesDessiner) */
#define JX_ICONES 60
static struct { const char *nom; float x, y, s, a; } JXI[JX_ICONES]; static int NJXI;
static void jxIcone(const char *nom, float x, float y, float s, float a) { if (NJXI < JX_ICONES) { JXI[NJXI].nom = nom; JXI[NJXI].x = x; JXI[NJXI].y = y; JXI[NJXI].s = s; JXI[NJXI++].a = a; } }
static void jxIconesDessiner(void) {
    if (!NJXI) return;
    fin2D(); glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST); glClear(GL_DEPTH_BUFFER_BIT);
    Ambiance a = C.amb; a.nuit = 0; a.brumeProche = 5000; a.brumeLoin = 9000; a.soleil = v3(.4f, .8f, .6f); a.soleilC = v3(1, .97f, .9f); a.ciel = v3(.78f, .84f, .9f); a.sol = v3(.6f, .55f, .5f);
    scene3D(m4regard(v3(0, 0, 500), v3(0, 0, 0), v3(0, 1, 0)), m4ortho(-MJX / MJK, (ECR_L - MJX) / MJK, -(ECR_H - MJY) / MJK, MJY / MJK, 1, 1000), v3(0, 0, 500), &a);
    for (int i = 0; i < NJXI; i++) { Mesh *m = jxModele(JXI[i].nom); if (!m->n) continue; float s = JXI[i].s * 2.6f;
        dessinerM(m, m4mul(m4trans(v3(JXI[i].x, -JXI[i].y - s * .1f, 0)), m4mul(m4rotX(.5f), m4mul(m4rotY(JXI[i].a), m4echelle(v3(s, s, s)))))); }
    NJXI = 0;
}
/* un personnage de passage (un client, un pêcheur, le public) : son apparence vient de jeux3d.json */
static PersoM *jxPerso(const char *qui, const char *look) { char cle[620]; snprintf(cle, sizeof cle, "%s|%s", qui, look); return apMaillageDe(cle); }
static void jxPersoDessiner(PersoM *m, V3 p, float angle, float marche, float t) { if (m && boiteVisible(vadd(p, v3(-1.6f, -.3f, -1.6f)), vadd(p, v3(1.6f, 2.6f, 1.6f)))) { dessinerPersoM(m, p, angle, marche, TEMPS + t); dessinerOmbre(p, .26f); } }
/* un Animone de l'équipe (mon >= 0) ou une espèce, posé là, avec son allure (allures.h) */
typedef struct { int mon, esp; Lecteur l; Allure al; char anim[24]; float animT; } JxAni;
static void jxAniPoser(JxAni *a, int mon, int esp) { memset(a, 0, sizeof *a); a->mon = mon; a->esp = mon >= 0 && mon < P.n ? P.equipe[mon].esp : esp; a->l = lecteurNeuf(); }
static void jxAniFaire(JxAni *a, const char *anim, float duree) { snprintf(a->anim, sizeof a->anim, "%s", anim); a->animT = duree; if (a->esp >= 0) lecteurRelancer(&a->l, &espece(a->esp)->modele, anim); }
static void jxAniMaj(JxAni *a, float v, float angle, float dt) {
    if (a->esp < 0) return;
    const char *n = allureMaj(&a->al, &ESP[a->esp], v, angle, dt); if (a->animT > 0) { a->animT -= dt; n = a->anim; }
    lecteurJouer(&a->l, &espece(a->esp)->modele, n); lecteurAvancer(&a->l, dt);
}
static void jxAniDessiner(JxAni *a, V3 p, float angle, float k, float sol) {
    if (a->esp < 0 || !boiteVisible(vadd(p, v3(-1.5f, -1, -1.5f)), vadd(p, v3(1.5f, 2.5f, 1.5f)))) return;      /* hors de l'image (avec la place de son ombre) */
    Espece *e = espece(a->esp); float h = 0; M4 al = allureMatrice(&a->al, e, &h); k *= e->echelle;
    M4 m = m4mul(m4trans(p), m4mul(m4rotY(angle), m4mul(al, m4echelle(v3(k, k, k)))));
    int lod = lodPourDistance(vlen(vsub(p, CAM))); if (!lod && ((JX.jeu == JC_COURSE && vlen(vsub(p, CAM)) > (a->mon < 0 ? 3 : 5)) || (JX.jeu == JC_CACHE && vlen(vsub(p, CAM)) > 4))) lod = 1;
    if (a->mon >= 0 && a->mon < P.n) dessinerMon(&P.equipe[a->mon], e, m, &a->l, lod, 1, 1, 1, 1); else dessinerEspece(e, m, &a->l, lod, 1, 1, 1, 1);
    if (sol > -9) dessinerOmbre(v3(p.x, sol, p.z), .42f * k / fmaxf(1 + p.y - sol + h, 1));
}
/* la caméra du jeu glisse vers cette place (vite = 0 : tout de suite) */
static void jxCamera(V3 oeil, V3 cible, float vite, float dt) {
    float k = vite <= 0 || !JX.camOn ? 1 : clampf(dt * vite, 0, 1); JX.oeil = vlerp(JX.oeil, oeil, k); JX.cible = vlerp(JX.cible, cible, k); JX.camOn = 1;
}
static int jeux3dCamera(V3 *oeil, V3 *cible) { if (!JX.camOn || !jeux3dEnJeu() || JX.jeu == JC_CACHE) return 0; *oeil = JX.oeil; *cible = JX.cible; return 1; }

/* ---------------------------------------------------------------- dessiner sur la toile (minijeux.h) */
static void vPanneau(float x, float y, float w, float h, unsigned fond) { vRectR(x, y + 6, w, h, 28, C4(0x000000, .22f)); vRectR(x, y, w, h, 28, C4(0x6b4229, 1)); vRectR(x + 5, y + 5, w - 10, h - 10, 24, C4(fond, 1)); }
static void vBarre(float x, float y, float w, float h, float f, unsigned c) { vRectR(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, C4(0x6b4229, .85f)); vRectR(x, y, w, h, h / 2, C4(0xfff0d8, 1)); f = clampf(f, 0, 1); if (f > .02f) vRectR(x, y, fmaxf(w * f, h), h, h / 2, C4(c, 1)); }
static void vPara(const char *s, float x, float y, float w, float t, unsigned c) { texteBloc(s, vx(x), vy(y), w * MJK, t * MJK, C4(c, 1)); }
static void vGauche(const char *s, float x, float y, float t, unsigned c) { texte(s, vx(x), vy(y - t * .62f), t * MJK, C4(c, 1)); }
/* un mot avec un bord foncé, lisible sur le monde */
static void vTitre(const char *s, float x, float y, float t, unsigned c) { for (int i = 0; i < 8; i++) vTexte(s, x + cosf(i * PI / 4) * t * .07f, y + sinf(i * PI / 4) * t * .07f + t * .02f, t, 0x4a2f3a); vTexte(s, x, y, t, c); }
/* un ticket ; un petit cœur ; une médaille (1 bronze, 2 argent, 3 or) */
static void vTicket(float x, float y, float s) { iconeObjet(jxTicket(), vx(x), vy(y), s * 2.3f * MJK, 1); }      /* la même icône que dans le sac (icones.h) */
static void vMedaille(float x, float y, float r, int m) {
    static const unsigned C1[4] = {0xd8ccba, 0xd08a52, 0xc4cedb, 0xffcf45}, C2[4] = {0xe8dfd0, 0xe8a873, 0xe4ebf4, 0xffe48a};
    if (m) for (int k = -1; k <= 1; k += 2) lotTri(vx(x + k * r * .1f), vy(y), vx(x + k * r * .95f), vy(y + r * 1.75f), vx(x + k * r * .2f), vy(y + r * 1.6f), C4(k < 0 ? 0xf47a62 : 0xe0604e, 1));
    vDisque(x, y, r, C4(0x6b4229, 1)); vDisque(x, y, r * .92f, C4(C1[m], 1)); vDisque(x, y, r * .74f, C4(C2[m], 1)); vEtoile(x, y, r * .5f, C4(m ? 0xffffff : 0xcfc2ae, 1));
}
static void vChrono(float reste, float x, float y) {
    int s = (int)ceilf(reste); char b[16]; snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60); int vite = reste < 10; float k = vite ? 1 + .08f * sinf(JX.t * 12) : 1;
    vPastille(b, x, y, 34 * k, vite ? 0xffb0a0 : 0xfff6e6);
}
/* un bouton rond à l'écran, au doigt : 1 s'il est touché à cette image ; *tenu : un doigt dessus */
static int vRondTouche(float x, float y, float r, int *tenu) {
    int t = 0; for (int i = 0; i < 4; i++) if (DOIGTS[i].actif) { float dx = (DOIGTS[i].x - MJX) / MJK - x, dy = (DOIGTS[i].y - MJY) / MJK - y; if (dx * dx + dy * dy < r * r * 1.5f) t = 1; }
    if (tenu) *tenu |= t;
    static struct { float x, y; int t; } AV[8]; static int nav = 0; int k = -1;             /* appuyé = le doigt vient de se poser dessus */
    for (int i = 0; i < nav; i++) if (AV[i].x == x && AV[i].y == y) k = i;
    if (k < 0) { k = nav < 8 ? nav++ : 7; AV[k].x = x; AV[k].y = y; AV[k].t = 0; }
    int neuf = t && !AV[k].t; AV[k].t = t; return neuf;
}
static void vRond(const char *s, float x, float y, float r, unsigned c, float a) { vDisque(x, y + 4, r, C4(0x000000, .2f)); vDisque(x, y, r, C4(0x6b4229, a)); vDisque(x, y, r - 5, C4(c, a)); vTexte(s, x, y, r * (strlen(s) > 2 ? .5f : .95f), 0x5a3a1c); }
#define JX_AX 1150.f
#define JX_AY 590.f
#define JX_YX 1010.f
#define JX_YY 650.f
/* les commandes d'une partie : bâton, A (tenu ou non), Y, B ou Menu = pause ; au doigt : le côté gauche dirige, les boutons ronds à droite, « Pause » en haut à gauche */
static void jxEntrees(void) {
    memset(&JE, 0, sizeof JE); mjToile();
    if (JXT.force) { JE = JXT.in; JXT.in.a = JXT.in.y = JXT.in.b = JXT.in.dir = 0; return; }
    int tenu = 0, tA = 0, tY = 0;
    if (TACTILE && JX.jeu != JC_CUISINE && JX.jeu != JC_DANSE) { tA = vRondTouche(JX_AX, JX_AY, 82, &tenu); tY = vRondTouche(JX_YX, JX_YY, 58, NULL); }
    const Uint8 *k = SDL_GetKeyboardState(NULL); static int pris = 0;
    int bt = k[SDL_SCANCODE_RETURN] | k[SDL_SCANCODE_SPACE] | k[SDL_SCANCODE_Z] | (MANETTE ? SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_A) | SDL_GameControllerGetButton(MANETTE, SDL_CONTROLLER_BUTTON_B) : 0);
    if (IN.a) pris = 1; if (!bt) pris = 0;                                   /* (le bouton A dépend de l'agencement : tenu tant que celui qui a donné IN.a est enfoncé) */
    JE.mx = clampf(IN.mx, -1, 1); JE.my = clampf(IN.my, -1, 1); JE.a = IN.a || tA; JE.tenu = (bt && pris) || tenu; JE.y = IN.y || tY;
    JE.b = IN.b || IN.menu || (TACTILE && vTouche(20, 16, 150, 62));
    JE.dir = IN.gauche ? 1 : IN.droite ? 2 : IN.haut ? 3 : IN.bas ? 4 : 0;
    { static int av = 0; int d = fabsf(IN.mx) > .6f && fabsf(IN.mx) > fabsf(IN.my) ? (IN.mx < 0 ? 1 : 2) : fabsf(IN.my) > .6f ? (IN.my < 0 ? 3 : 4) : 0; if (!JE.dir && d && d != av) JE.dir = d; av = d; }   /* le stick, poussé d'un coup */
}
static void jxBoutonsDessiner(const char *a, const char *y) {
    if (!TACTILE || JX.etat != JX_JEU) return;
    vBouton("Pause", 20, 16, 150, 56, 0, 0xfff0d8); if (a) vRond(a, JX_AX, JX_AY, 82, 0xf6e1b5, .95f); if (y) vRond(y, JX_YX, JX_YY, 58, 0xffd9a0, .95f);
}

/* ---------------------------------------------------------------- les tickets et les records */
/* « jeux-jour:<date>:<tickets gagnés aujourd'hui>:<jeux déjà joués> » : un seul drapeau, refait chaque jour */
static void jxJourLire(int *n, int *faits) {
    char j[12], p[40]; jourCourant(j, sizeof j); snprintf(p, sizeof p, "jeux-jour:%s:", j); *n = *faits = 0;
    for (int i = 0; i < P.ndrap; i++) if (!strncmp(P.drap[i], p, strlen(p))) { sscanf(P.drap[i] + strlen(p), "%d:%d", n, faits); return; }
}
static void jxJourPoser(int n, int faits) {
    char j[12], d[60]; jourCourant(j, sizeof j);
    for (int i = P.ndrap - 1; i >= 0; i--) if (!strncmp(P.drap[i], "jeux-jour:", 10)) { char v[DRAP_LONG]; snprintf(v, sizeof v, "%s", P.drap[i]); oterDrap(v); }
    snprintf(d, sizeof d, "jeux-jour:%s:%d:%d", j, n, faits); poserDrap(d);
}
static void jxRecordId(int k, char *b, size_t n) { snprintf(b, n, "fete-%s", JC_ID[k]); }
static int jxPalier(int score) { cJSON *j = jxJeu(); int m = 0; for (int k = 0; k < 3; k++) if (score >= jxL(j, "paliers", k, 1e9f)) m = k + 1; return m; }
static int jxConcours(int k) { return cJSON_GetArraySize(cJSON_GetObjectItem(jxDe(k), "prix")) > 0; }
/* les tickets d'une médaille (1 à 3) au niveau niv (0 à 2), selon les réglages « tickets » : ajoutés au sac, sans dépasser ceux du jour ; bit : le numéro du
   jeu, pour la première médaille du jour (0 à 4 : ceux de la place ; 8 et plus : les autres jeux, ex. la salle d'arcade). Renvoie combien. */
static int jeux3dTickets(int medaille, int niv, int bit) {
    cJSON *tk = cJSON_GetObjectItem(jxJ(), "tickets"); static const char *MED[3] = {"bronze", "argent", "or"}, *NIV[3] = {"facile", "normal", "expert"};
    int n, faits; jxJourLire(&n, &faits); if (medaille < 1 || medaille > 3) return 0; niv = niv < 0 ? 0 : niv > 2 ? 2 : niv;
    int g = (int)ceilf(jxN(tk, MED[medaille - 1], medaille) * jxN(tk, NIV[niv], 100) / 100 - .01f);
    if (!(faits >> bit & 1)) { g += (int)jxN(tk, "premier", 2); faits |= 1 << bit; }
    int max = (int)jxN(tk, "parJour", 40); if (max > 0 && n + g > max) g = max - n > 0 ? max - n : 0;
    jxJourPoser(n + g, faits); if (g > 0) { sacAjouter(jxTicket(), g); compter("tickets-fete", g); bruitRetard = .9f; bruit("arcade-tickets"); }
    return g;
}
/* la partie est finie : la médaille (medaille < 0 : d'après les paliers), les tickets, le record, le score de la semaine */
static void jxFinir(int score, int medaille) {
    char id[24]; JX.score = score < 0 ? 0 : score; JX.medaille = medaille < 0 ? jxPalier(score) : medaille; JX.etat = JX_FIN; JX.t = 0; JX.sel = 0; JX.msgT = 0;
    JX.tickets = jeux3dTickets(JX.medaille, JX.niv, JX.jeu);
    jxRecordId(JX.jeu, id, sizeof id); JX.record = JX.score > mjRecord(id); if (JX.record && JX.score > 0) mjRecordPoser(id, JX.score);
    if (JX.medaille == 3) { char d[40]; snprintf(d, sizeof d, "jeux:or:%s", JC_ID[JX.jeu]); poserDrap(d); int tous = 1; for (int k = 0; k < JC_N; k++) { snprintf(d, sizeof d, "jeux:or:%s", JC_ID[k]); tous &= aDrap(d); } if (tous) poserDrap("jeux:tout-or"); }
    missionEvent(MI_JOUER, id, 1); JX.envoye = 0;
    if (jxConcours(JX.jeu) && JX.score > 0) { cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "concours", id); cJSON_AddNumberToObject(c, "score", JX.score); cJSON *r = quartierAppel("concours_score", c); JX.envoye = r && cJSON_GetObjectItem(r, "ok"); cJSON_Delete(r); }
    if (JX.medaille) sfx_succes(); else sfx_item(); vibrer(.4f, .2f);
    persoGeste(&JOUEUR, JX.medaille ? GE_VICTOIRE : GE_APPLAUDIR, 3);
}
/* le classement de la semaine (et le prix de la semaine passée, une fois) */
static void jxClassement(void) {
    char id[24]; jxRecordId(JX.jeu, id, sizeof id); JX.etat = JX_CLASSEMENT; JX.nlignes = 0; JX.t = 0;
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "concours", id); cJSON *r = quartierAppel("concours_classement", c), *it;
    if (!r || cJSON_GetObjectItem(r, "erreur")) { snprintf(JX.lignes[JX.nlignes++], 96, "Le classement se voit quand on joue en ligne."); snprintf(JX.lignes[JX.nlignes++], 96, "Ton record : %d", mjRecord(id)); cJSON_Delete(r); return; }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "classement")) if (JX.nlignes < 8) { int k = JX.nlignes + 1; snprintf(JX.lignes[JX.nlignes++], 96, "%d.  %s  :  %d", k, jstr(it, "nom", "?"), (int)jnum(it, "score", 0)); }
    if (!JX.nlignes) snprintf(JX.lignes[JX.nlignes++], 96, "Personne n'a encore joué cette semaine !");
    const char *gagne = jstr(r, "prix", "");
    if (gagne[0]) { char o[40]; int n = lireDon(gagne, o, sizeof o); if (objetDe(o) && n > 0) { sacAjouter(o, n); snprintf(JX.lignes[JX.nlignes++], 96, "Podium de la semaine passée : %d x %s !", n, objetNom(o)); sfx_succes(); sauvegarder(); } }
    cJSON_Delete(r);
}

/* ---------------------------------------------------------------- les jeux */
static void courseDebut(void); static void courseMaj(float dt); static void courseDessiner3D(void); static void courseDessiner2D(void); static void courseArche(void);
static void peche3Debut(void); static void peche3Maj(float dt); static void peche3Dessiner3D(void); static void peche3Dessiner2D(void);
static void cuisineDebut(void); static void cuisineMaj(float dt); static void cuisineDessiner3D(void); static void cuisineDessiner2D(void);
static void cacheDebut(void); static int cacheMaj(float dt); static void cacheDessiner3D(void); static void cacheDessiner2D(void); static void cacheFin(void);
static void danseDebut(void); static void danseDepart(void); static void danseMaj(float dt); static void danseDessiner3D(void); static void danseDessiner2D(void); static int danseMusique(int d); static const char *danseMusiqueNom(void);
static void echoppeOuvrir(void); static int echoppeMaj(float dt); static void echoppeDessiner(void);
static int jxAvecMon(int k) { return k == JC_COURSE || k == JC_DANSE; }

static int JX_NIV[JC_N];                       /* le dernier niveau choisi à chaque jeu */
static void jxOuvrir(int k) {
    if (!cJSON_IsObject(jxDe(k))) return;
    memset(&JX, 0, sizeof JX); JX.etat = JX_ACCUEIL; JX.jeu = k; M.nlignes = 0; M.apresLignes = NULL;
    if (jxAvecMon(k) && P.n) JX.mon = vieSuiveur();
    JX.niv = JX_NIV[k]; sfx_menu();
}
static void jxAller(float x, float z, float angle) { M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)floorf(x); M.caseZ = (int)floorf(z); M.angle = angle; M.marche = M.vitesse = 0; M.ntrace = 0; M.suiv = v3(x, M.y, z); }
static void jxLancer(void) {
    if (!JX.retour) { snprintf(JX.retCarte, sizeof JX.retCarte, "%s", C.id); JX.retX = M.x; JX.retZ = M.z; JX.retA = M.angle; JX.retCam = M.camAngle; JX.retVoulu = CAMERA.voulu; JX.retour = 1; }
    const char *ca = jstr(jxJeu(), "carte", ""); if (JX.jeu != JC_CACHE && ca[0] && strcmp(ca, C.id)) mondeEntrer(ca, -1, -1);
    M.monture = 0; M.surf = 0; PHYS_EAU = 0; JOUEUR.geste = 0; M.banniere = M.infoT = 0; M.nlignes = 0; M.vitesse = M.marche = 0;
    JX.etat = JX_DEPART; JX.t = 0; JX.compte = 3.2f; JX.score = 0; JX.reste = jxN(jxJeu(), "secondes", 0); JX.camOn = 0; JX.msgT = 0; JX.detail[0] = 0;
    switch (JX.jeu) { case JC_COURSE: courseDebut(); break; case JC_PECHE: peche3Debut(); break; case JC_CUISINE: cuisineDebut(); break; case JC_CACHE: cacheDebut(); break; case JC_DANSE: danseDebut(); break; }
}
/* on s'en va : là où l'on était, la musique de la carte, et la partie est gardée */
static void jxQuitter(void) {
    if (JX.jeu == JC_CACHE && JX.retour) cacheFin();
    int r = JX.retour; JX.etat = JX_RIEN; JX.retour = 0; JX.camOn = 0; JOUEUR.geste = 0; JOUEUR.expr = 0;
    if (r) { if (strcmp(C.id, JX.retCarte)) mondeEntrer(JX.retCarte, JX.retX, JX.retZ); jxAller(JX.retX, JX.retZ, JX.retA); M.camAngle = JX.retCam; CAMERA.voulu = JX.retVoulu; M.banniere = 0; toWorldSong(); P.x = M.x; P.z = M.z; sauvegarder(); }
}
/* A devant un habitant de la fête (boutiquesParler) */
static int jeux3dParler(Habitant *h) {
    if (strncmp(h->role, "fete-", 5) || !cJSON_GetObjectItem(jxJ(), "entree")) return 0;
    const char *r = h->role + 5; char b[220];
    for (int k = 0; k < JC_N; k++) if (!strcmp(r, JC_ID[k])) { gesteQui(GST_SALUE, 1.2f); jxOuvrir(k); return 1; }
    if (!strcmp(r, "echoppe")) { echoppeOuvrir(); return 1; }
    if (strcmp(r, "accueil")) return 0;
    for (int k = 0; k < h->ntexte; k++) direTexte(h->nom, h->texte[k]);
    int n, faits; jxJourLire(&n, &faits); int reste = 0; for (int k = 0; k < JC_N; k++) reste += !(faits >> k & 1);
    snprintf(b, sizeof b, "%s : Cinq jeux t'attendent : la course, la pêche, la cuisine, le cache-cache et le grand bal. Parle à celui qui le tient pour jouer !", h->nom); dire(b);
    snprintf(b, sizeof b, "%s : Une médaille donne des tickets, à échanger à l'échoppe de la place. Tu en as %d.", h->nom, sacCompte(jxTicket())); dire(b);
    if (reste) { snprintf(b, sizeof b, "%s : La première médaille du jour à chaque jeu rapporte %d tickets de plus. Il t'en reste %d à gagner !", h->nom, (int)jxN(cJSON_GetObjectItem(jxJ(), "tickets"), "premier", 2), reste); dire(b); }
    return 1;
}

/* ---------------------------------------------------------------- l'arche d'entrée, sur la carte de « entree » */
static int jxEntree(int *x, int *y) { cJSON *e = cJSON_GetObjectItem(jxJ(), "entree"); if (cJSON_IsFalse(cJSON_GetObjectItem(jxJ(), "actif")) || !e || strcmp(jstr(e, "carte", ""), C.id)) return 0; *x = (int)jnum(e, "x", 0); *y = (int)jnum(e, "y", 0); return *x > 0 && *y > 0 && *x < C.L - 1 && *y < C.H - 1; }
static void jeux3dPlacer(void) {           /* appelé par carteCharger (boutiquesPlacer) : le passage sous l'arche, et ses deux poteaux */
    int x, y; if (!jxEntree(&x, &y) || C.npass >= MAX_PASS) return;
    Passage *p = &C.pass[C.npass++]; memset(p, 0, sizeof *p); p->x = x; p->y = y; p->vx = -1; p->vy = -1;
    snprintf(p->carte, sizeof p->carte, "%s", jstr(cJSON_GetObjectItem(jxJ(), "entree"), "vers", "place-des-jeux"));
    C.bloque[y][x] = 0; for (int k = -1; k <= 1; k += 2) if (!C.bloque[y][x + k]) C.bloque[y][x + k] = 1;
}

/* ---------------------------------------------------------------- chaque image */
static int evtFoule(void);            /* evenements3d.h */
static int jeux3dMaj(float dt) {
    PERSO_PRES = jeux3dEnJeu() ? (JX.jeu == JC_COURSE ? 2 : JX.etat == JX_FIN || JX.jeu == JC_CACHE ? 3.4f : 5.5f) : !strcmp(C.id, "place-des-jeux") ? 5.5f : evtFoule() ? 3.f : PERSO_LOIN;
    { static float lourd; int n = STATS_IMAGE.triangles; if (n > 130000) lourd = 4; else if (lourd > 0 && n < 85000) lourd -= dt; if (lourd > 0) PERSO_PRES = fminf(PERSO_PRES, 4.2f); PERSO_FOND = lourd > 0 ? 6 : 12; }      /* une image chargée, n'importe où (un village en fête) : les personnages passent plus tôt au dessin simple (jusqu'à ce qu'elle soit vraiment légère depuis 4 s : sans clignoter) */
    { int du = jeux3dEnJeu() || transportsPaysage() || !strcmp(C.id, "place-des-jeux") || evtFoule(); TOUF_BUDGET = evtFoule() ? 122000 : du ? 132000 : 136000; MIR_BUDGET = evtFoule() ? 98000 : du ? 112000 : 132000; }       /* il y a du monde qui bouge : moins de touffes d'herbe et de reflets */
    if (!JX.etat) return 0;
    mjToile(); JX.t += dt; if (JX.msgT > 0) JX.msgT -= dt;
    if (JX.etat == JX_ACCUEIL) {
        int avec = jxAvecMon(JX.jeu) && P.n > 0, mus = JX.jeu == JC_DANSE, d = IN.droite ? 1 : IN.gauche ? -1 : 0, a = IN.a; float y0 = 330;
        /* les lignes : 0 niveau, 1 Animone, 2 musique, 3 Jouer, 4 classement, 5 retour */
        int ok[6] = {1, avec, mus, 1, jxConcours(JX.jeu), 1}, dv = IN.bas ? 1 : IN.haut ? -1 : 0;
        if (JX.t < .02f + dt) JX.sel = 3;
        if (dv) { do JX.sel = (JX.sel + dv + 6) % 6; while (!ok[JX.sel]); sfx_move(); }
        for (int k = 0, l = 0; k < 3; k++) if (ok[k]) { float y = y0 + 62 * l++; if (vTouche(330, y - 26, 200, 56)) { JX.sel = k; d = -1; } else if (vTouche(530, y - 26, 420, 56)) { JX.sel = k; d = 1; } }
        if (vTouche(300, 560, 300, 74)) { JX.sel = 3; a = 1; } else if (ok[4] && vTouche(620, 560, 200, 74)) { JX.sel = 4; a = 1; } else if (vTouche(840, 560, 140, 74)) { JX.sel = 5; a = 1; }
        if (a && JX.sel < 3) d = 1;
        if (d && JX.sel >= 3) { do JX.sel = 3 + (JX.sel - 3 + d + 3) % 3; while (!ok[JX.sel]); sfx_move(); }
        else if (d) { sfx_move(); if (JX.sel == 0) JX.niv = (JX.niv + d + 3) % 3; else if (JX.sel == 1) JX.mon = (JX.mon + d + P.n) % P.n; else danseMusique(d); }
        if (IN.b || (a && JX.sel == 5)) { sfx_back(); jxQuitter(); }
        else if (a && JX.sel == 3) { if (jxAvecMon(JX.jeu) && !P.n) { infoBreve("Il te faut un Animone !"); return 1; } sfx_ok(); JX_NIV[JX.jeu] = JX.niv; jxLancer(); }
        else if (a && JX.sel == 4) { sfx_ok(); jxClassement(); }
        return 1;
    }
    if (JX.etat == JX_CLASSEMENT) { if (IN.a || IN.b || IN.tap) { sfx_back(); JX.etat = JX_ACCUEIL; JX.t = 1; JX.sel = 4; } return 1; }
    if (JX.etat == JX_ECHOPPE) return echoppeMaj(dt);
    if (JX.etat == JX_PAUSE) {
        if (IN.haut || IN.bas || IN.gauche || IN.droite) { JX.sel ^= 1; sfx_move(); }
        int a = IN.a; if (vTouche(430, 330, 420, 76)) { JX.sel = 0; a = 1; } else if (vTouche(430, 420, 420, 76)) { JX.sel = 1; a = 1; }
        if (IN.b || IN.menu || (a && !JX.sel)) { sfx_ok(); if (JX.jeu == JC_DANSE) { JX.etat = JX_DEPART; JX.compte = 2.2f; danseDepart(); } else JX.etat = JX_JEU; } else if (a) { sfx_back(); jxQuitter(); }
        return 1;
    }
    if (JX.etat == JX_FIN) {
        switch (JX.jeu) { case JC_COURSE: courseMaj(dt); break; case JC_PECHE: peche3Maj(dt); break; case JC_CUISINE: cuisineMaj(dt); break; case JC_DANSE: danseMaj(dt); break; }
        if (JX.t < 1.1f) return 1;
        if (IN.gauche || IN.droite || IN.haut || IN.bas) { JX.sel ^= 1; sfx_move(); }
        int a = IN.a; if (vTouche(330, 560, 300, 74)) { JX.sel = 0; a = 1; } else if (vTouche(650, 560, 300, 74)) { JX.sel = 1; a = 1; }
        if (IN.b || (a && JX.sel == 1)) { sfx_back(); jxQuitter(); } else if (a) { sfx_ok(); if (JX.jeu == JC_CACHE) cacheFin(); jxLancer(); }
        return 1;
    }
    jxEntrees();
    if (JX.etat == JX_DEPART) {
        int av = (int)ceilf(JX.compte - .2f); JX.compte -= dt; int n = (int)ceilf(JX.compte - .2f);
        if (n != av && n >= 0) { if (n) sfx_pop(); else sfx_ok(); }
        switch (JX.jeu) { case JC_COURSE: courseMaj(0); break; case JC_PECHE: peche3Maj(0); break; case JC_CUISINE: cuisineMaj(0); break; case JC_DANSE: danseMaj(0); break; }
        if (JX.compte <= 0) { JX.etat = JX_JEU; JX.t = 0; jxMot(JX.jeu == JC_CACHE ? "Cherche !" : JX.jeu == JC_DANSE ? "On danse !" : "Partez !", 0xffe07a, .8f); if (JX.jeu == JC_DANSE) danseDepart(); }
        else if (JE.b) { sfx_back(); jxQuitter(); }
        return 1;
    }
    if (JE.b) { sfx_menu(); JX.etat = JX_PAUSE; JX.sel = 0; if (JX.jeu == JC_DANSE) songReq = SONG_NONE; return 1; }
    switch (JX.jeu) {
    case JC_COURSE: courseMaj(dt); break;
    case JC_PECHE: peche3Maj(dt); break;
    case JC_CUISINE: cuisineMaj(dt); break;
    case JC_CACHE: return cacheMaj(dt);              /* 0 : on marche dans le village comme d'habitude (mondeMaj) */
    case JC_DANSE: danseMaj(dt); break;
    }
    return 1;
}
static int jeux3dSansHeros(void) { return JX.jeu == JC_COURSE && jeux3dEnJeu(); }            /* la course : le héros est au bord de la piste (courseDessiner3D) */
static int jeux3dSansSuiveur(void) { return jeux3dEnJeu(); }
static void jeux3dDessiner3D(void) {
    int x, y; if (jxEntree(&x, &y)) jxPoser("arche-fete", v3(x + .5f, hauteurSol(x + .5f, y + .5f), y + .5f), 0, 1);
    courseArche();
    if (!jeux3dEnJeu()) return;
    switch (JX.jeu) { case JC_COURSE: courseDessiner3D(); break; case JC_CUISINE: cuisineDessiner3D(); break; case JC_CACHE: cacheDessiner3D(); break; case JC_DANSE: danseDessiner3D(); break; }
}
static void jeux3dApresEau(void) { if (jeux3dEnJeu() && JX.jeu == JC_PECHE) peche3Dessiner3D(); }

/* le panneau d'accueil, la pause, le résultat */
static void jxLigneChoix(const char *nom, const char *v, float y, int choisi) {
    vGauche(nom, 330, y, 26, 0x6b4229); vRectR(530, y - 24, 420, 50, 25, C4(choisi ? 0xe8642c : 0xe2c9a0, 1)); vRectR(533, y - 21, 414, 44, 22, C4(0xfffaf0, 1)); vTexte(v, 740, y, 25, 0x3a2c3a);
    for (int s = -1; s <= 1; s += 2) { float x = 740 + s * 184; lotTri(vx(x + s * 11), vy(y), vx(x - s * 7), vy(y - 12), vx(x - s * 7), vy(y + 12), C4(0xe8642c, 1)); }
}
static void jeux3dDessiner2D(void) {
    if (!JX.etat) return;
    mjToile(); char b[200]; cJSON *j = jxJeu(); NJXI = 0;
    if (JX.etat == JX_ECHOPPE) { echoppeDessiner(); return; }
    if (JX.etat == JX_ACCUEIL || JX.etat == JX_CLASSEMENT) {
        rect(0, 0, ECR_L, ECR_H, C4(0x2b2236, .35f)); vPanneau(270, 90, 740, 570, 0xfff3dc); vRectR(330, 62, 620, 70, 35, C4(0x6b4229, 1)); vRectR(335, 67, 610, 60, 30, C4(0xf47a62, 1)); vTexte(jstr(j, "nom", JC_ID[JX.jeu]), 640, 97, 38, 0xffffff);
        if (JX.etat == JX_CLASSEMENT) {
            vTexte("Classement de la semaine", 640, 165, 28, 0x6b4229);
            for (int i = 0; i < JX.nlignes; i++) { if (i < 3 && JX.lignes[i][1] == '.') vMedaille(350, 212 + i * 38, 13, 3 - i); vGauche(JX.lignes[i], 380, 214 + i * 38, 25, 0x3a2c3a); }
            cJSON *p; int k = 0; float x = 330; vGauche("À gagner chaque semaine :", 330, 535, 22, 0x6b4229);
            cJSON_ArrayForEach(p, cJSON_GetObjectItem(j, "prix")) if (k < 3 && cJSON_IsString(p)) { char id[40]; int n = lireDon(p->valuestring, id, sizeof id); vMedaille(x + 14, 580, 14, 3 - k); snprintf(b, sizeof b, "%d x %s", n, objetDe(id) ? objetNom(id) : id); iconeObjet(id, vx(x + 48), vy(580), 34 * MJK, 1); vGauche(b, x + 68, 580, 17, 0x3a2c3a); x += 215; k++; }
            vTexte("A : revenir", 640, 630, 20, 0x9a7a5a); return; }
        vPara(jstr(j, "aide", ""), 320, 150, 640, 25, 0x3a2c3a);
        char id[24]; jxRecordId(JX.jeu, id, sizeof id); int rec = mjRecord(id); snprintf(b, sizeof b, rec ? "Ton record : %d" : "Pas encore de record", rec); vGauche(b, 330, 268, 22, 0x9a7a5a);
        vTicket(850, 266, 22); snprintf(b, sizeof b, "%d", sacCompte(jxTicket())); vGauche(b, 884, 268, 26, 0x3a2c3a);
        float y = 330; jxLigneChoix("Niveau", JX_NIVEAUX[JX.niv], y, JX.sel == 0); y += 62;
        if (jxAvecMon(JX.jeu) && P.n) { Espece *e = &ESP[P.equipe[JX.mon].esp]; jxLigneChoix("Animone", P.equipe[JX.mon].surnom, y, JX.sel == 1); vAnimone(P.equipe[JX.mon].esp, 490, y + 32, 66, 1); y += 62;
            if (JX.jeu == JC_COURSE) { cJSON *al = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "allures"), e->squelette); snprintf(b, sizeof b, "Son atout : %s.", jstr(al, "atout", "court à son rythme")); vTexte(b, 640, y - 6, 22, 0x9a5a3a); } }
        if (JX.jeu == JC_DANSE) jxLigneChoix("Musique", danseMusiqueNom(), y, JX.sel == 2);
        vBouton("Jouer", 300, 560, 300, 70, JX.sel == 3, 0xffd45e); if (jxConcours(JX.jeu)) vBouton("Village", 620, 560, 200, 70, JX.sel == 4, 0xbfe3d0); vBouton("Retour", 840, 560, 140, 70, JX.sel == 5, 0xe8dcc8);
        return;
    }
    switch (JX.jeu) { case JC_COURSE: courseDessiner2D(); break; case JC_PECHE: peche3Dessiner2D(); break; case JC_CUISINE: cuisineDessiner2D(); break; case JC_CACHE: cacheDessiner2D(); break; case JC_DANSE: danseDessiner2D(); break; }
    if (JX.etat != JX_PAUSE && JX.etat != JX_FIN) jxIconesDessiner(); else NJXI = 0;
    if (JX.etat == JX_DEPART) { int n = (int)ceilf(JX.compte - .2f); float k = 1 - (JX.compte - .2f - floorf(JX.compte - .2f)); if (n > 0) { snprintf(b, sizeof b, "%d", n); vTitre(b, 640, 330, 130 + 40 * (1 - k), n == 1 ? 0xffb35e : 0xffe07a); } vPastille(jstr(j, "nom", ""), 640, 180, 34, 0xfff6e6); }
    if (JX.msgT > 0 && JX.etat == JX_JEU) vTitre(JX.msg, 640, 210 - 30 * clampf(.3f - JX.msgT, 0, .3f), 56, JX.msgC);
    if (JX.etat == JX_PAUSE) { rect(0, 0, ECR_L, ECR_H, C4(0x2b2236, .45f)); vPanneau(380, 220, 520, 310, 0xfff3dc); vTexte("Pause", 640, 275, 42, 0x6b4229); vBouton("Continuer", 430, 330, 420, 72, !JX.sel, 0xffd45e); vBouton("Arrêter le jeu", 430, 420, 420, 72, JX.sel, 0xe8dcc8); }
    if (JX.etat == JX_FIN && JX.t > .7f) {
        float k = clampf((JX.t - .7f) * 3, 0, 1), dy = (1 - k) * (1 - k) * -500; char id[24]; jxRecordId(JX.jeu, id, sizeof id);
        rect(0, 0, ECR_L, ECR_H, C4(0x2b2236, .28f * k)); vPanneau(290, 96 + dy, 700, 560, 0xfff3dc);
        static const char *TITRE[4] = {"Bien joué !", "Médaille de bronze !", "Médaille d'argent !", "Médaille d'or !"}; vTexte(TITRE[JX.medaille], 640, 150 + dy, 42, 0xd9603e);
        float s = clampf((JX.t - 1.1f) * 4, 0, 1); s = s < 1 ? s * (1.3f - .3f * s) : 1; if (JX.t > 1.1f) vMedaille(640, 250 + dy, 58 * s, JX.medaille);
        snprintf(b, sizeof b, "Score : %d", JX.score); vTexte(b, 640, 378 + dy, 36, 0x3a2c3a); vTexte(JX.record && JX.score ? "Nouveau record !" : JX.detail, 640, 422 + dy, 24, JX.record && JX.score ? 0xe8642c : 0x9a7a5a); if (JX.record && JX.score && JX.detail[0]) vTexte(JX.detail, 640, 454 + dy, 21, 0x9a7a5a);
        if (JX.tickets) { vTicket(590, 500 + dy, 30); snprintf(b, sizeof b, "+ %d", JX.tickets); vTexte(b, 676, 502 + dy, 38, 0x3a2c3a); }
        else { vTexte(JX.medaille ? "Tu as déjà gagné tous les tickets du jour !" : "Encore un petit effort pour la médaille !", 640, 500 + dy, 22, 0x9a7a5a); }
        if (JX.envoye) vTexte("Score envoyé au classement du village", 640, 540 + dy, 18, 0x5f9e6a);
        vBouton("Rejouer", 330, 560 + dy, 300, 70, !JX.sel, 0xffd45e); vBouton("Terminer", 650, 560 + dy, 300, 70, JX.sel, 0xe8dcc8);
    }
}
#include "jeux_course.h"
#include "jeux_peche.h"
#include "jeux_cuisine.h"
#include "jeux_cache.h"
#include "jeux_danse.h"
#include "jeux_echoppe.h"
