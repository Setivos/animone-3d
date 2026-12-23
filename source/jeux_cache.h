/* jeux_cache.h — le cache-cache (jeux3d.h) : on part dans un vrai village (« cartes » de jeux3d.json → cache) et des Animones s'y cachent, derrière un
   buisson, une maison, en haut d'un arbre pour ceux qui volent, dans l'eau pour ceux qui nagent. On marche comme d'habitude ; le thermomètre dit si l'on
   chauffe, Y les appelle (ils ne peuvent pas s'empêcher de répondre), A les touche. Ceux qu'on a trouvés nous suivent en file. */
#pragma once
#define KC_MAX 12
static float svCime(int x, int z);          /* sauvages.h */
static struct { int n, trouves, npass; struct { JxAni a; V3 p, dehors; int trouve, haut; float t, coucou, angle; } c[KC_MAX]; float chaud, recharge, onde; } KC;
static int kcLibre(int x, int z) { return x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1 && !C.bloque[z][x] && !solEau(C.sol[z][x]); }
static void cacheDebut(void) {
    cJSON *j = jxDe(JC_CACHE), *l = cJSON_GetObjectItem(j, "cartes"), *la = cJSON_GetObjectItem(j, "animones"); int nl = cJSON_GetArraySize(l), na = cJSON_GetArraySize(la);
    const char *ca = NULL;
    for (int k = 0; k < 40 && nl; k++) { const char *q = cJSON_GetStringValue(cJSON_GetArrayItem(l, k < 30 ? (int)(jxAlea() * nl) : k - 30)); char d[72], f[72]; if (!q) continue; snprintf(d, sizeof d, "visite:%s", q); snprintf(f, sizeof f, "cartes/%s.json", q); if (!aDrap(d) && k < 39) continue; char *t = lireContenu(f, NULL); free(t); if (t) { ca = q; break; } }      /* un village où l'on est déjà allé */
    memset(&KC, 0, sizeof KC); if (!ca) ca = "bourg-trefle";
    { char ici[48]; snprintf(ici, sizeof ici, "%s", ca ? ca : C.id); mondeEntrer(ici, -1, -1); }
    if (M.x < 0 || M.z < 0 || !kcLibre((int)M.x, (int)M.z)) { for (int r = 0; r < 40; r++) { int x = (int)(jxAlea() * C.L), z = (int)(jxAlea() * C.H); if (kcLibre(x, z)) { jxAller(x + .5f, z + .5f, 0); break; } } } else jxAller(M.x, M.z, M.angle);
    M.banniere = M.infoT = 0; M.nlignes = 0; KC.npass = C.npass; C.npass = 0;                 /* on ne sort pas du village pendant la partie */
    /* les cases où l'on peut aller à pied depuis le départ */
    static unsigned char vu[CARTE_MAX][CARTE_MAX]; static short file[CARTE_MAX * CARTE_MAX][2]; memset(vu, 0, sizeof vu); int d = 0, f = 0; file[f][0] = (short)M.x; file[f++][1] = (short)M.z; vu[(int)M.z][(int)M.x] = 1;
    while (d < f) { int x = file[d][0], z = file[d++][1]; static const int V[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; for (int k = 0; k < 4; k++) { int a = x + V[k][0], b = z + V[k][1]; if (kcLibre(a, b) && !vu[b][a]) { vu[b][a] = 1; file[f][0] = (short)a; file[f++][1] = (short)b; } } }
    int n = (int)clampf(jxL(j, "nombre", JX.niv, 4), 1, KC_MAX), der = -1;
    for (int i = 0; i < n; i++) {
        int e = -1; for (int k = 0; k < 20 && na; k++) { int q = (int)(jxAlea() * na); const char *id = cJSON_GetStringValue(cJSON_GetArrayItem(la, q)); e = espIdx(id ? id : ""); int deja = q == der; for (int g = 0; g < i; g++) deja |= KC.c[g].a.esp == e; if (e >= 0 && !deja) { der = q; break; } }
        if (e < 0) continue;
        int al = allureDe(&ESP[e]), vole = al == AL_VOLE, nage = al == AL_NAGE || ESP[e].nage; float mieux = -1; int bx = 0, bz = 0, dx = 0, dz = 0, ha = 0;
        for (int essai = 0; essai < 500; essai++) { int q = (int)(jxAlea() * f), x = file[q][0], z = file[q][1]; static const int V[4][2] = {{0, -1}, {1, 0}, {-1, 0}, {0, 1}}; int v = (int)(jxAlea() * 4), a = x + V[v][0], b = z + V[v][1];
            if (a < 0 || b < 0 || a >= C.L || b >= C.H || !C.bloque[b][a]) continue; int eau = C.bloque[b][a] == 2; if (eau != (nage && jxAlea() < .7f)) continue;
            float pres = hypotf(x + .5f - M.x, z + .5f - M.z); if (pres < 5) continue; float note = 3 + jxAlea() * 2; for (int g = 0; g < KC.n; g++) note = fminf(note, hypotf(KC.c[g].p.x - x, KC.c[g].p.z - z)); note += (vole && C.cime[b][a] > 16 ? 6 : 0) + (C.haut[b][a] >= 8 ? .7f : 0) + (v == 0 ? 0 : .6f);
            if (note > mieux) { mieux = note; bx = a; bz = b; dx = x; dz = z; ha = vole && C.cime[b][a] > 16; } }
        if (mieux < 0) continue;
        int q = KC.n++; jxAniPoser(&KC.c[q].a, -1, e); V3 A = v3(bx + .5f, 0, bz + .5f), B = v3(dx + .5f, 0, dz + .5f); KC.c[q].haut = ha; KC.c[q].dehors = B; KC.c[q].dehors.y = hauteurSol(B.x, B.z);
        KC.c[q].p = ha ? v3(A.x, svCime(bx, bz) - .12f, A.z) : vlerp(A, B, C.bloque[bz][bx] == 2 ? .1f : C.bloque[bz][bx] == 1 && C.haut[bz][bx] >= 35 ? .72f : .5f); if (!ha) KC.c[q].p.y = C.bloque[bz][bx] == 2 ? -.3f : hauteurSol(B.x, B.z);
        KC.c[q].angle = atan2f(B.x - A.x, B.z - A.z); KC.c[q].coucou = 2 + jxAlea() * 5; }
    CAMERA.cran = 1; musiqueMoment("cache", SONG_BOIS);
}
static void cacheFin(void) { if (KC.npass > 0) { C.npass = KC.npass; KC.npass = 0; } KC.n = 0; }
/* sa place dans la file derrière nous (la trace des pas, monde.h) */
static V3 kcFile(int rang) { int k = M.ntrace - 1 - (12 + rang * 9); if (k < 0) { float r = .7f + rang * .45f; return v3(M.x - sinf(M.angle + (rang % 2 ? .5f : -.5f)) * r, 0, M.z - cosf(M.angle + (rang % 2 ? .5f : -.5f)) * r); } return M.trace[k]; }
static int cacheMaj(float dt) {
    if (dt > .05f) dt = .05f; JX.reste -= dt; if (KC.recharge > 0) KC.recharge -= dt; if (KC.onde > 0) KC.onde -= dt;
    int pres = -1; float mieux = 1e9f, loin = jxN(jxDe(JC_CACHE), "loin", 14);
    for (int i = 0; i < KC.n; i++) { if (KC.c[i].trouve) { V3 b = kcFile(KC.c[i].trouve - 1), d = vsub(b, KC.c[i].p); d.y = 0; float l = vlen(d); if (KC.c[i].t > 1.3f) { KC.c[i].p = vadd(KC.c[i].p, vmul(d, clampf(dt * 6, 0, 1))); if (l > .05f) KC.c[i].angle = angleVers(KC.c[i].angle, atan2f(d.x, d.z), clampf(dt * 9, 0, 1)); } KC.c[i].p.y = hauteurSol(KC.c[i].p.x, KC.c[i].p.z); KC.c[i].t += dt; jxAniMaj(&KC.c[i].a, KC.c[i].t > 1.3f ? clampf(l * 6, 0, 5) : 0, KC.c[i].angle, dt); continue; }
        float d = hypotf(KC.c[i].dehors.x - M.x, KC.c[i].dehors.z - M.z); if (d < mieux) { mieux = d; pres = i; }
        KC.c[i].coucou -= dt; if (KC.c[i].coucou < -1.4f) KC.c[i].coucou = 3.5f + JX.niv * 2 + jxAlea() * 4;                 /* de temps en temps, il jette un œil */
        jxAniMaj(&KC.c[i].a, 0, KC.c[i].angle, dt); }
    float ch = pres >= 0 ? clampf(1 - (mieux - 1.2f) / loin, 0, 1) : 0; KC.chaud += (ch - KC.chaud) * clampf(dt * 5, 0, 1);
    if (JE.y && KC.recharge <= 0 && pres >= 0) { KC.recharge = jxN(jxDe(JC_CACHE), "appel", 8); KC.onde = 1.2f; persoGeste(&JOUEUR, GE_SALUER, 1.2f); sfx_text(); int e = KC.c[pres].a.esp; sfx_cri(ESP[e].id, ESP[e].ntypes ? ESP[e].types[0] : ""); for (int i = 0; i < KC.n; i++) if (!KC.c[i].trouve) KC.c[i].coucou = -.05f * i; }
    if (JE.a && pres >= 0 && mieux < 1.75f) {
        KC.c[pres].trouve = ++KC.trouves; KC.c[pres].t = 0; KC.c[pres].p = KC.c[pres].dehors; jxAniFaire(&KC.c[pres].a, "saut-de-joie", 1.3f); KC.c[pres].angle = atan2f(M.x - KC.c[pres].dehors.x, M.z - KC.c[pres].dehors.z); int e = KC.c[pres].a.esp; char b[80]; snprintf(b, sizeof b, "Trouvé ! C'est %s !", ESP[e].nom); jxMot(b, 0xffe07a, 1.4f);
        sfx_capture(); sfx_cri(ESP[e].id, ESP[e].ntypes ? ESP[e].types[0] : ""); vibrer(.5f, .15f); persoGeste(&JOUEUR, GE_JOIE, 1.2f); JX.score += (int)jxN(jxDe(JC_CACHE), "points", 100); JE.a = 0; IN.a = IN.tap = 0;
        for (int i = 0; i < 10; i++) particule(1, vadd(KC.c[pres].p, v3(jxAlea() - .5f, .3f + jxAlea() * .6f, jxAlea() - .5f)), v3((jxAlea() - .5f) * 1.5f, 1, (jxAlea() - .5f) * 1.5f), .7f, .06f, .02f, i % 2 ? v3(1, .85f, .4f) : v3(1, .6f, .7f), .95f);
    }
    IN.y = IN.menu = 0;                                               /* pas de monture ni de menu pendant la partie */
    if (KC.trouves >= KC.n || JX.reste <= 0) { int b = KC.trouves >= KC.n && KC.n ? (int)(fmaxf(JX.reste, 0) * jxN(jxDe(JC_CACHE), "bonus", 3)) : 0; if (b) snprintf(JX.detail, sizeof JX.detail, "Tous trouvés, avec %d secondes d'avance", (int)JX.reste); else snprintf(JX.detail, sizeof JX.detail, KC.trouves > 1 ? "%d Animones trouvés sur %d" : "%d Animone trouvé sur %d", KC.trouves, KC.n); M.vitesse = M.marche = 0; jxFinir(JX.score + b, -1); return 1; }
    if (IN.a || IN.tap) { int parle = 0; for (int i = 0; i < C.npnj; i++) if (!C.pnj[i].cache && hypotf(C.pnj[i].x - M.x, C.pnj[i].z - M.z) < 1.5f) parle = 1; if (parle && IN.a) { IN.a = 0; jxMot("Chut, il ne dira rien !", 0xffffff, .8f); } }
    return 0;
}
static void cacheDessiner3D(void) {
    for (int i = 0; i < KC.n; i++) { V3 p = KC.c[i].p; float k = .62f;
        if (!KC.c[i].trouve) { float c = KC.c[i].coucou < 0 ? sinf(clampf(-KC.c[i].coucou / 1.4f, 0, 1) * PI) : 0; V3 d = KC.c[i].dehors; if (!KC.c[i].haut) { p = vlerp(p, v3(d.x, p.y, d.z), c * .3f); p.y += c * .1f; } k = .4f + .16f * c; }
        jxAniDessiner(&KC.c[i].a, p, KC.c[i].angle, k, KC.c[i].haut && !KC.c[i].trouve ? -99 : hauteurSol(p.x, p.z)); }
    if (KC.onde > 0) for (int k = 0; k < 2; k++) rondEau(v3(M.x, M.y + .05f, M.z), clampf((1.2f - KC.onde) / 1.2f - k * .2f, 0, 1), 5);
}
static void cacheDessiner2D(void) {
    char b[60]; if (JX.etat == JX_FIN) return; vChrono(JX.reste, 640, 44);
    float w = KC.n * 50 + 26.f; vRectR(640 - w / 2, 78, w, 58, 29, C4(0x6b4229, .75f)); for (int i = 0; i < KC.n; i++) { float x = 640 - (KC.n - 1) * 25 + i * 50; int e = -1; for (int k = 0; k < KC.n; k++) if (KC.c[k].trouve == i + 1) e = KC.c[k].a.esp; vDisque(x, 107, 22, C4(e >= 0 ? 0xfff3dc : 0xc9b090, 1)); if (e >= 0) vAnimone(e, x, 128, 42, 1); else vTexte("?", x, 107, 26, 0x6b4229); }
    /* le thermomètre */
    static const char *T[5] = {"Glacé", "Froid", "Tiède", "Chaud !", "Brûlant !"}; static const unsigned TC[5] = {0x9fd4ff, 0xb8e0f0, 0xffe08a, 0xffb05e, 0xff7a5e}; int t = (int)clampf(KC.chaud * 5, 0, 4); float c = KC.chaud;
    if (JX.etat == JX_JEU) { float s = t == 4 ? sinf(TEMPS * 20) * 2 : 0; vDisque(66 + s, 560, 36, C4(0x6b4229, 1)); vRectR(46 + s, 300, 40, 250, 20, C4(0x6b4229, 1)); vRectR(51 + s, 305, 30, 240, 15, C4(0xfffaf0, 1)); vRectR(57 + s, 540 - 226 * fmaxf(c, .06f), 18, 226 * fmaxf(c, .06f) + 12, 9, C4(TC[t], 1)); vDisque(66 + s, 560, 30, C4(TC[t], 1)); vTitre(T[t], 92, 624, 26, TC[t]);
        if (KC.recharge > 0) { snprintf(b, sizeof b, "Appeler : %d", (int)ceilf(KC.recharge)); if (!TACTILE) vPastille(b, 1150, 670, 22, 0xd8ccba); } else if (!TACTILE) vPastille("Y : appeler", 1150, 670, 22, 0xffe28a); }
    for (int i = 0; i < KC.n; i++) if (!KC.c[i].trouve && KC.c[i].coucou < 0) { float x, y; if (m4ecran(VP, vadd(KC.c[i].p, v3(0, .95f, 0)), &x, &y)) { float X = (x - MJX) / MJK, Y = (y - MJY) / MJK; if (X > 0 && X < VW && Y > 140 && Y < VH) { vDisque(X, Y, 17, C4(0x6b4229, .8f)); vDisque(X, Y, 14, C4(0xffffff, .95f)); vTexte("?", X, Y, 22, 0xe8642c); } } }
    if (TACTILE && JX.etat == JX_JEU) { vBouton("Pause", 20, 16, 150, 56, 0, 0xfff0d8); vRond("A", JX_AX, JX_AY, 82, 0xf6e1b5, .95f); if (KC.recharge > 0) { snprintf(b, sizeof b, "%d", (int)ceilf(KC.recharge)); vRond(b, JX_YX, JX_YY, 58, 0xd8ccba, .95f); } else vRond("Appeler", JX_YX, JX_YY, 58, 0xffd9a0, .95f); }
}
