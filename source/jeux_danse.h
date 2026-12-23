/* jeux_danse.h — le grand bal (jeux3d.h) : les flèches glissent vers le cercle, en rythme avec la musique du synthétiseur (audio.h : seqStep). Le héros et
   son Animone dansent ensemble : un geste par flèche (« gestes », « animations » de jeux3d.json → danse). La partition se déduit de la mélodie :
   une note qui monte = haut, qui descend = bas, sinon gauche ou droite ; plus le niveau est haut, plus il y a de notes. */
#pragma once
#define DA_NMAX 400
enum { DN_VIENT, DN_PARFAIT, DN_BIEN, DN_RATE };
static struct { struct { float t; int dir, etat; } n[DA_NMAX]; int nb, song, mus, serie, max, parfaits, biens; float t, pas, fin, eclat, flash[5], x, z; int eclatDir; JxAni a; float saut; } DA;
static int DA_MUS;               /* la musique choisie (gardée d'une partie à l'autre) */
static cJSON *daMusique(void) { cJSON *l = cJSON_GetObjectItem(jxDe(JC_DANSE), "musiques"); int n = cJSON_GetArraySize(l); if (n) DA_MUS = (DA_MUS % n + n) % n; return cJSON_GetArrayItem(l, DA_MUS); }
static int danseMusique(int d) { DA_MUS += d; daMusique(); return DA_MUS; }
static const char *danseMusiqueNom(void) { return jstr(daMusique(), "nom", "La valse du village"); }
static int daMorceau(const char *s) { static const char *N[SONG_N] = {"titre", "village", "route", "bois", "combat", "victoire", "nuit", "brume", "archipel"}; for (int i = 0; i < SONG_N; i++) if (!strcmp(N[i], s)) return i; return SONG_VILLAGE; }
static int daGeste(int dir) {
    static const char *D[5] = {"", "gauche", "droite", "haut", "bas"}; static const struct { const char *n; int g; } G[] = {{"saluer", GE_SALUER}, {"coeur", GE_COEUR}, {"joie", GE_JOIE}, {"applaudir", GE_APPLAUDIR}, {"danser", GE_DANSER}, {"etoile", GE_ETOILE}, {"victoire", GE_VICTOIRE}, {"heros", GE_HEROS}, {"rire", GE_RIRE}};
    const char *s = jstr(cJSON_GetObjectItem(jxDe(JC_DANSE), "gestes"), D[dir], "danser"); for (size_t i = 0; i < sizeof G / sizeof *G; i++) if (!strcmp(G[i].n, s)) return G[i].g; return GE_DANSER;
}
static const char *daAnim(int dir) { static const char *D[5] = {"", "gauche", "droite", "haut", "bas"}; return jstr(cJSON_GetObjectItem(jxDe(JC_DANSE), "animations"), D[dir], "saut-de-joie"); }
static void danseDebut(void) {
    cJSON *j = jxDe(JC_DANSE), *m = daMusique(); memset(&DA, 0, sizeof DA); DA.song = daMorceau(jstr(m, "morceau", "village")); const Song *s = &SONGS[DA.song]; DA.pas = 60.f / s->bpm / 4;
    int mes = (int)clampf(jxN(m, "mesures", 10), 3, 40), saut = JX.niv == 0 ? 8 : JX.niv == 1 ? 4 : 2, der = 0, avant = 0;
    for (int i = 16; i < mes * 16 && DA.nb < DA_NMAX; i += saut) { int note = s->mel ? s->mel[i % 64] : 0, temps = i % 8 == 0; if (JX.niv == 2 && !note && i % 4) continue; if (JX.niv == 2 && i % 4 && i / 16 % 2 == 0) continue; if (JX.niv == 1 && !note && !temps) continue;
        int dir = note > avant && note && avant ? 3 : note < avant && note ? 4 : (i / saut) % 2 ? 1 : 2; if (note) avant = note; if (dir == der && (i / saut) % 3 == 2) dir = 1 + (dir + i / saut) % 4; der = dir;
        DA.n[DA.nb].t = i * DA.pas; DA.n[DA.nb].dir = dir; DA.n[DA.nb++].etat = DN_VIENT; }
    DA.fin = mes * 16 * DA.pas + .6f; JX.reste = DA.fin; DA.t = -1; DA.x = jxL(j, "place", 0, C.L / 2.f); DA.z = jxL(j, "place", 1, C.H / 2.f); jxAller(DA.x - .55f, DA.z, 0); jxAniPoser(&DA.a, JX.mon, 0); musiqueFichier(""); songReq = SONG_NONE;
}
/* la musique part (ou repart après une pause, au même endroit) */
static void danseDepart(void) {
    if (JX.etat != JX_JEU) return;
    int pas = DA.t > 0 ? (int)(DA.t / DA.pas) : 0; DA.t = pas * DA.pas; musiqueFichier("");
    if (AUD) SDL_LockAudioDevice(AUD); songReq = songCur = DA.song; seqStep = pas; seqAcc = 0; if (AUD) SDL_UnlockAudioDevice(AUD);
}
static void danseMaj(float dt) {
    int jeu = JX.etat == JX_JEU; if (dt > .06f) dt = .06f;
    if (jeu) { DA.t += dt; JX.reste = DA.fin - DA.t;
        if (AUD && songCur == DA.song) { float ta = (float)((seqStep - 1) + (1 - seqAcc / (SR * 60.0 / SONGS[DA.song].bpm / 4))) * DA.pas - .04f, e = ta - DA.t; if (fabsf(e) < .4f) DA.t += e * clampf(dt * 4, 0, 1); }      /* on reste calé sur la musique */
        static const float PARF[3] = {.1f, .08f, .065f}, BIEN[3] = {.24f, .19f, .15f}; int d = JE.dir;
        if (TACTILE) { static const float PX[5] = {0, 90, 250, 1030, 1190}; for (int k = 1; k < 5; k++) if (vRondTouche(PX[k], 620, 72, NULL)) d = k; }
        for (int i = 0; i < DA.nb; i++) if (DA.n[i].etat == DN_VIENT && DA.t - DA.n[i].t > BIEN[JX.niv]) { DA.n[i].etat = DN_RATE; if (DA.serie > 4) jxMot("Oups !", 0xd8e8ff, .5f); DA.serie = 0; }
        if (d) { DA.flash[d] = .22f; int m = -1; for (int i = 0; i < DA.nb; i++) if (DA.n[i].etat == DN_VIENT && fabsf(DA.t - DA.n[i].t) < BIEN[JX.niv]) { m = i; break; }
            persoGeste(&JOUEUR, daGeste(d), .55f); jxAniFaire(&DA.a, daAnim(d), .6f);
            if (m >= 0 && DA.n[m].dir == d) { int par = fabsf(DA.t - DA.n[m].t) < PARF[JX.niv]; DA.n[m].etat = par ? DN_PARFAIT : DN_BIEN; if (par) DA.parfaits++; else DA.biens++; if (++DA.serie > DA.max) DA.max = DA.serie; DA.eclat = .4f; DA.eclatDir = d; DA.saut = .3f;
                if (DA.serie % 10 == 0) { char b[40]; snprintf(b, sizeof b, "Série de %d !", DA.serie); jxMot(b, 0xffb0d8, .9f); vibrer(.3f, .1f); } else jxMot(par ? "Parfait !" : "Bien !", par ? 0xffe07a : 0xbfe8ff, .35f);
                for (int i = 0; i < (par ? 7 : 3); i++) particule(1, v3(DA.x + (jxAlea() - .5f) * 2.4f, M.y + .3f + jxAlea(), DA.z + .4f), v3((jxAlea() - .5f) * 1.4f, 1.3f, 0), .8f, .05f, .02f, jxAlea() < .5f ? v3(1, .75f, .85f) : v3(1, .9f, .5f), .95f); }
            else { if (m >= 0) DA.n[m].etat = DN_RATE; DA.serie = 0; if (m >= 0) sfx_miss(); } }
        JX.score = DA.nb ? (int)(((DA.parfaits + DA.biens * .6f) * 800 + DA.max * 200.f) / DA.nb) : 0;
        if (DA.t >= DA.fin) { snprintf(JX.detail, sizeof JX.detail, "%d parfaits, %d bien, %d ratés, série de %d", DA.parfaits, DA.biens, DA.nb - DA.parfaits - DA.biens, DA.max); jxFinir(JX.score, -1); setSong(SONG_VICTOIRE); }
    }
    for (int k = 1; k < 5; k++) if (DA.flash[k] > 0) DA.flash[k] -= dt; if (DA.eclat > 0) DA.eclat -= dt; if (DA.saut > 0) DA.saut -= dt;
    if (jeu && JOUEUR.gFin < TEMPS + .02f) persoTenir(&JOUEUR, GE_DANSER); else if (JX.etat == JX_DEPART) persoTenir(&JOUEUR, GE_HEROS);
    if (jeu && DA.a.animT <= 0) jxAniFaire(&DA.a, "statut-danse", 1.2f);
    jxAniMaj(&DA.a, 0, 0, dt > 0 ? dt : 1 / 60.f); M.x = DA.x - .6f; M.z = DA.z; M.y = hauteurSol(M.x, M.z); M.angle = 0;
    float b = jeu ? sinf(DA.t / DA.pas / 4 * PI) * .03f : 0, o = jeu ? sinf(DA.t * .25f) * .7f : 0; jxCamera(v3(DA.x + o, M.y + 1.75f + b, DA.z + (JX.etat == JX_FIN ? 3.6f : 4.7f)), v3(DA.x + o * .2f, M.y + .72f, DA.z), dt > 0 ? 3 : 0, dt);
}
static void danseDessiner3D(void) {
    float s = DA.saut > 0 ? sinf(DA.saut / .3f * PI) * .12f : 0; jxAniDessiner(&DA.a, v3(DA.x + .75f, M.y + s, DA.z + .05f), sinf(DA.t * 1.3f) * .25f, .85f, M.y);
    cJSON *l = cJSON_GetObjectItem(jxDe(JC_CUISINE), "gourmands"); int nl = cJSON_GetArraySize(l);        /* le public, devant la scène */
    for (int i = 0; i < 4 && nl; i++) { char n[16]; snprintf(n, sizeof n, "public%d", i); const char *lk = cJSON_GetStringValue(cJSON_GetArrayItem(l, i % nl)); PersoM *m = jxPerso(n, lk ? lk : ""); if (!m) continue; float x = DA.x + (i < 2 ? -2.7f - i * .75f : 1.2f + (i - 1) * .75f + .7f), z = DA.z + 2.1f + (i % 2) * .35f; persoTenir(m, JX.etat == JX_FIN ? GE_VICTOIRE : DA.serie > 9 ? GE_JOIE : DA.serie > 3 ? GE_APPLAUDIR : GE_AUCUN); float pr = PERSO_PRES; PERSO_PRES = 0; jxPersoDessiner(m, v3(x, hauteurSol(x, z), z), PI + (DA.x - x) * -.12f, 0, i * .8f); PERSO_PRES = pr; }      /* (de dos, tout près : le maillage simple suffit) */
}
static void vFleche(int dir, float x, float y, float r, unsigned c, unsigned bord, float a) {
    static const float A[5] = {0, PI, 0, -PI / 2, PI / 2}; float ca = cosf(A[dir]), sa = sinf(A[dir]);
    vDisque(x, y, r, C4(bord, a)); vDisque(x, y, r * .87f, C4(c, a));
    #define FL(px, py) vx(x + ((px) * ca - (py) * sa) * r), vy(y + ((px) * sa + (py) * ca) * r)
    lotTri(FL(.58f, 0), FL(.02f, -.5f), FL(.02f, .5f), C4(0xffffff, a)); lotTri(FL(.1f, -.19f), FL(-.52f, -.19f), FL(-.52f, .19f), C4(0xffffff, a)); lotTri(FL(.1f, -.19f), FL(-.52f, .19f), FL(.1f, .19f), C4(0xffffff, a));
    #undef FL
}
static const unsigned DA_COUL[5] = {0, 0xf47a9a, 0x5fb0ea, 0xf2b63a, 0x6fc08a};
static void danseDessiner2D(void) {
    char b[40]; if (JX.etat == JX_FIN) return; float Y = 560, X0 = 330, V = JX.niv == 0 ? 250 : JX.niv == 1 ? 300 : 360;
    if (TACTILE) Y = 470;
    vRectR(230, Y - 50, 830, 100, 50, C4(0x4a2f5a, .55f)); vRectR(236, Y - 44, 818, 88, 44, C4(0x6b4a7a, .5f)); for (float t = floorf(DA.t / (DA.pas * 4)) * DA.pas * 4; t < DA.t + 3; t += DA.pas * 4) { float x = X0 + (t - DA.t) * V; if (x > 250 && x < 1040) vRect(x - 1, Y - 36, 2, 72, C4(0xffffff, .16f)); }
    float puls = 1 + .06f * (1 - fmodf(fmaxf(DA.t, 0) / (DA.pas * 4), 1)); vAnneau(X0, Y, 44 * puls, 7, C4(0xfff3dc, 1)); if (DA.eclat > 0) vAnneau(X0, Y, 44 + (.4f - DA.eclat) * 130, 8, C4(DA_COUL[DA.eclatDir], DA.eclat * 2.2f));
    for (int i = DA.nb - 1; i >= 0; i--) { float x = X0 + (DA.n[i].t - DA.t) * V; if (x < 200 || x > 1030 || DA.n[i].etat == DN_PARFAIT || DA.n[i].etat == DN_BIEN) continue; float a = clampf((1030 - x) / 60, 0, 1) * (DA.n[i].etat == DN_RATE ? .3f : 1); vFleche(DA.n[i].dir, x, Y, 35, DA_COUL[DA.n[i].dir], 0xfffaf0, a); }
    vBarre(480, 36, 320, 16, DA.t / fmaxf(DA.fin, 1), 0xffa0c0); vTexte(danseMusiqueNom(), 640, 78, 22, 0xfffaf0); snprintf(b, sizeof b, "%d", JX.score); vPastille(b, 1150, 48, 32, 0xffe28a); if (DA.serie > 2) { snprintf(b, sizeof b, "Série %d", DA.serie); vTitre(b, 1150, 104, 30, 0xffb0d8); }
    if (TACTILE && JX.etat == JX_JEU) { static const float PX[5] = {0, 90, 250, 1030, 1190}; for (int k = 1; k < 5; k++) vFleche(k, PX[k], 620, 72 - (DA.flash[k] > 0 ? 6 : 0), DA_COUL[k], 0x6b4229, .95f); vBouton("Pause", 20, 16, 150, 56, 0, 0xfff0d8); }
    else if (JX.etat == JX_JEU && DA.t < 4) vTexte("Flèches, croix ou bâton : la bonne direction au bon moment", 640, 646, 22, 0xfffaf0);
}
