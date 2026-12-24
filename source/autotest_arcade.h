/* autotest_arcade.h — l'étape 105 du scénario : la salle d'arcade (arcade.h, minijeux.h). Un robot joue chaque jeu en entier, plus vite que le temps.
   ANIMONE3D_BANC=<parties> avec ANIMONE3D_ETAPE=105 : en plus, chaque jeu joué autant de fois par un robot maladroit, moyen et habile (pour régler
   les paliers des médailles et la difficulté). Inclus par autotest.h. */
#pragma once

/* adresse : 0 = débutant, 1 = très habile ; le robot réfléchit de temps en temps, et se trompe un peu */
static struct { float reflexe, cible, tx, ty; int gx, rot, vu; } ARB;
static void robotBriques(float f) {
    int m = -1; float y = 0; for (int i = 0; i < 8; i++) if (AR.ba[i].on && !AR.ba[i].colle && AR.ba[i].vy > 0 && AR.ba[i].y > y) { y = AR.ba[i].y; m = i; }
    if (ARB.reflexe <= 0) { ARB.reflexe = .25f - f * .18f; ARB.cible = (mjAlea() - .5f) * (250 - 180 * f); if (m >= 0) { float t = (BR_RY - y) / AR.ba[m].vy, x = AR.ba[m].x + AR.ba[m].vx * t; if (f < .4f) x = AR.ba[m].x; if (x < 65) x = 130 - x; if (x > VW - 65) x = 2 * (VW - 65) - x; ARB.tx = x + ARB.cible; } else ARB.tx = VW / 2; }
    float d = ARB.tx - AR.rx[0]; MJT.mx[0] = fabsf(d) < 14 ? 0 : clampf(d / 60, -1, 1); MJT.a[0] = 1;
}
static void robotLaby(float f) {       /* le chemin le plus court vers une baie qui ne passe pas près d'un gourmand */
    if (AR.en[0].k > .15f && AR.en[0].k < .85f && ARB.reflexe > 0) return; ARB.reflexe = .22f - f * .14f;
    static signed char d0[LB_H][LB_L]; static short file[LB_H * LB_L][2]; int danger[LB_H][LB_L] = {{0}}, n = 0, t = 0, n2 = lbChasseurs();
    if (AR.dodo < 1) for (int i = 2; i < 2 + n2; i++) if (AR.en[i].t <= .5f) for (int y = 0; y < LB_H; y++) for (int x = 0; x < LB_L; x++) if (abs(x - AR.en[i].cx) + abs(y - AR.en[i].cy) <= (int)(1 + f * 3)) danger[y][x] = 1;
    memset(d0, -1, sizeof d0); int cx = AR.en[0].cx + (AR.en[0].k > .5f ? AR.en[0].dx : 0), cy = AR.en[0].cy + (AR.en[0].k > .5f ? AR.en[0].dy : 0); d0[cy][cx] = 9; file[n][0] = (short)cx; file[n++][1] = (short)cy;
    while (t < n) { int x = file[t][0], y = file[t++][1]; if (AR.lb[y][x] && d0[y][x] != 9) { MJT.mx[0] = (float)GL_RX[(int)d0[y][x]]; MJT.my[0] = (float)GL_RY[(int)d0[y][x]]; return; }
        for (int k0 = 0; k0 < 4; k0++) { int k = (k0 + (cx * 3 + cy + AR.reste / 9)) & 3, u = x + GL_RX[k], v = y + GL_RY[k]; if (lbMur(u, v) || d0[v][u] >= 0 || danger[v][u]) continue; d0[v][u] = d0[y][x] == 9 ? (signed char)k : d0[y][x]; file[n][0] = (short)u; file[n++][1] = (short)v; } }
    int best = 0; float bd = -1; for (int k = 0; k < 4; k++) { int u = cx + GL_RX[k], v = cy + GL_RY[k]; if (lbMur(u, v)) continue; float e = 99; for (int i = 2; i < 2 + n2; i++) e = fminf(e, hypotf((float)(u - AR.en[i].cx), (float)(v - AR.en[i].cy))); if (e > bd) { bd = e; best = k; } }
    MJT.mx[0] = (float)GL_RX[best]; MJT.my[0] = (float)GL_RY[best];      /* coincé : il s'enfuit */
}
static void robotEtoiles(float f) {
    if (ARB.reflexe <= 0) { ARB.reflexe = .3f - f * .2f; float best = 1e9f, y = 400, x = AR.va[0].x, y0 = AR.va[0].y; for (int i = 0; i < 26; i++) if (AR.me[i].on && AR.me[i].x > x + 40 && AR.me[i].x < VW + 40) { float s = AR.me[i].x + fabsf(AR.me[i].y - y0) * .8f; if (s < best) { best = s; y = AR.me[i].y; } }
        for (int k = 0; k < 16; k++) if (AR.pr[k].on && f > .4f && best > 700) y = AR.pr[k].y;
        for (int k = 0; k < 90; k++) if (AR.ti[k].on && AR.ti[k].qui == 2 && AR.ti[k].x > x - 20 && AR.ti[k].x < x + 90 + 160 * f && mjAlea() < .3f + f * .7f) { float t = (AR.ti[k].x - x) / fmaxf(60, -AR.ti[k].vx), q = AR.ti[k].y + AR.ti[k].vy * t; if (fabsf(q - y0) < 62) y = q > y0 ? y0 - 120 : y0 + 120; }
        for (int i = 0; i < 26; i++) if (AR.me[i].on && AR.me[i].x > x - 30 && AR.me[i].x < x + 80 + 170 * f && fabsf(AR.me[i].y - y0) < etRayon(AR.me[i].sorte) + 34) y = AR.me[i].y > y0 ? y0 - 150 : y0 + 150;
        if (y < 160 && y0 < 175) y = y0 + 200; if (y > VH - 60 && y0 > VH - 75) y = y0 - 200; ARB.ty = y + (mjAlea() - .5f) * (90 - 70 * f); }
    float d = ARB.ty - AR.va[0].y; MJT.my[0] = fabsf(d) < 10 ? 0 : clampf(d / 50, -1, 1); MJT.mx[0] = 0; MJT.a[0] = f > .2f && AR.vies[0] < 3;
}
static void robotGelees(float f) {
    if (AR.phase[0]) { ARB.vu = 0; MJT.my[0] = MJT.mx[0] = 0; return; }
    if (!ARB.vu) { ARB.vu = 1; ARB.gx = 2; ARB.rot = 0; ARB.reflexe = .55f - f * .5f; float best = -1e9f;           /* essayer les 22 façons de poser */
        for (int r = 0; r < 4; r++) for (int x = 0; x < GL_L; x++) { int u = x + GL_RX[r]; if (u < 0 || u >= GL_L) continue; signed char g[GL_H][GL_L]; memcpy(g, AR.gl[0], sizeof g); float s = (mjAlea() - .5f) * (9 - 8 * f); int px[2], py[2];
            for (int q = 0; q < 2; q++) { int k = r == 2 ? 1 - q : q, X = k ? u : x, y = GL_H - 1; while (y >= 0 && g[y][X]) y--; if (y < 1) { s -= 500; if (y < 0) y = 0; } g[y][X] = (signed char)AR.pa[0][k]; px[q] = X; py[q] = y; s += y * 1.1f - (X == 2 && y < 5 ? 25 : 0); }
            for (int q = 0; q < 2; q++) { int c = g[py[q]][px[q]], fi[80][2], n = 1, t = 0; unsigned char vu[GL_H][GL_L] = {{0}}; fi[0][0] = px[q]; fi[0][1] = py[q]; vu[py[q]][px[q]] = 1;
                while (t < n) { int a = fi[t][0], b = fi[t++][1]; for (int k = 0; k < 4; k++) { int v = a + GL_RX[k], w = b + GL_RY[k]; if (v < 0 || w < 1 || v >= GL_L || w >= GL_H || vu[w][v] || g[w][v] != c) continue; vu[w][v] = 1; fi[n][0] = v; fi[n++][1] = w; } }
                s += n >= 4 ? 12 : n * 2.5f; }
            if (s > best) { best = s; ARB.gx = x; ARB.rot = r; } } }
    if (ARB.reflexe > 0) return;
    ARB.reflexe = .1f; if (AR.rot[0] != ARB.rot) { MJT.a[0] = 1; MJT.mx[0] = 0; return; }
    int d = ARB.gx - AR.gx[0]; MJT.mx[0] = d ? (d > 0 ? 1 : -1) : 0; MJT.my[0] = !d && f > .3f ? 1 : 0;
}
static void robotPince(float f) {
    MJT.mx[0] = 0; if (AR.pc[0].etat != PC_BOUGE) { ARB.vu = 0; return; }
    if (!ARB.vu) { ARB.vu = 1; int m = -1; float best = -1; for (int i = 0; i < PI_N; i++) { Peluche *a = &AR.pe[0][i]; if (a->on != 1) continue; int libre = 1; for (int k = 0; k < PI_N; k++) if (AR.pe[0][k].on == 1 && k != i && fabsf(AR.pe[0][k].x - a->x) < AR.pe[0][k].r * .9f && AR.pe[0][k].y < a->y) libre = 0; float s = libre ? 1 + a->sorte * f + mjAlea() : 0; if (s > best) { best = s; m = i; } }
        ARB.tx = (m >= 0 ? AR.pe[0][m].x : 640) + (mjAlea() - .5f) * (66 - 50 * f); ARB.reflexe = .9f - f * .5f; }
    float d = ARB.tx - AR.pc[0].x; MJT.mx[0] = fabsf(d) < 5 ? 0 : clampf(d / 55, -1, 1); if (fabsf(d) < 8 && fabsf(AR.pc[0].vx) < 30 && ARB.reflexe <= 0) MJT.a[0] = 1;
}
/* jouer n images d'affilée (sans les dessiner) */
static void robotJouer(int k, float f, float duree) {
    for (float t = 0; t < duree && MG.etat == MJE_JEU; t += 1 / 60.f) { ARB.reflexe -= 1 / 60.f; MJT.force = 1; if (k != AR_LABY) MJT.mx[0] = MJT.my[0] = 0; MJT.a[0] = 0;
        switch (k) { case AR_BRIQUES: robotBriques(f); break; case AR_LABY: robotLaby(f); break; case AR_ETOILES: robotEtoiles(f); break; case AR_GELEES: robotGelees(f); break; default: robotPince(f); }
        minijeuMaj(1 / 60.f); }
}
static void robotDebut(int k, int deux) { memset(&ARB, 0, sizeof ARB); memset(&MJT, 0, sizeof MJT); MG.jeu = mjIdx(AR_ID[k]); mjDemarrer(deux); MJT.force = 1; }
static void autotestBanc(int n) {
    static Partie avant; avant = P;
    static const char *N[3] = {"maladroit", "moyen", "habile"};
    for (int k = 0; k < AR_N; k++) for (int h = 0; h < 3; h++) { int s = 0, mi = 9999, ma = 0, or_[4] = {0}; float t = 0;
        for (int i = 0; i < n; i++) { srand((unsigned)(i * 77 + 5)); robotDebut(k, 0); robotJouer(k, h * .45f + .05f, 400); s += MG.score[0]; t += MG.t; if (MG.score[0] < mi) mi = MG.score[0]; if (MG.score[0] > ma) ma = MG.score[0]; or_[MG.medaille]++; }
        SDL_Log("[banc] %-10s %-9s : %3d en moyenne (%d à %d), %3.0f s, médailles 0/%d 1/%d 2/%d 3/%d", AR_ID[k], N[h], s / n, mi, ma, t / n, or_[0], or_[1], or_[2], or_[3]); }
    P = avant;
}

static void autotestArcade(void) {
    static Partie garde; char n[48];
    if (ATH.phase == 0) { garde = P; heureForcee = 14; M.infoT = 0; srand(105); MN.page = PG_AUCUNE; M.nlignes = 0; P.argent = 0;
        minijeuxCharger(); verifier(nmj == 13, "la salle d'arcade : treize jeux"); int sans = 0, img = 0; size_t t;
        for (int i = 0; i < nmj; i++) { char ch[64]; snprintf(ch, sizeof ch, "textures/arcade-%s.png", MJ[i].id); void *o = lireContenu(ch, &t); img += o != NULL; free(o); sans += !MJ[i].genre[0] || MJ[i].paliers[0] <= 0 || MJ[i].paliers[1] <= MJ[i].paliers[0] || MJ[i].paliers[2] <= MJ[i].paliers[1]; }
        verifier(img == 13 && !sans, "chaque jeu a son affiche, son genre et ses trois paliers");
        cJSON *it; int faux = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(arJ(), "jeux")) { const char *L[2] = {"prix", "lots"}; for (int q = 0; q < 2; q++) { cJSON *p; cJSON_ArrayForEach(p, cJSON_GetObjectItem(it, L[q])) { char id[40]; int nb = lireDon(cJSON_GetStringValue(p), id, sizeof id); if (nb <= 0 || !objetDe(id)) { faux++; SDL_Log("[test] prix inconnu : %s", id); } } } }
        verifier(!faux, "les prix et les lots de la pince existent");
        for (AR.plan = 0; AR.plan < 2; AR.plan++) { int vu[LB_H][LB_L] = {{0}}, f[LB_H * LB_L][2], m = 1, q = 0, baies = 0, ok = 0; f[0][0] = 9; f[0][1] = 9; vu[9][9] = 1;
            while (q < m) { int x = f[q][0], y = f[q++][1]; ok += LB_PLAN[AR.plan][y][x] == '.' || LB_PLAN[AR.plan][y][x] == 'o'; for (int k = 0; k < 4; k++) { int u = x + GL_RX[k], v = y + GL_RY[k]; if (!lbMur(u, v) && !vu[v][u]) { vu[v][u] = 1; f[m][0] = u; f[m++][1] = v; } } }
            for (int y = 0; y < LB_H; y++) for (int x = 0; x < LB_L; x++) baies += LB_PLAN[AR.plan][y][x] == '.' || LB_PLAN[AR.plan][y][x] == 'o'; verifier(ok == baies && baies > 60, "labyrinthe : toutes les baies peuvent être mangées"); }
        const char *b = getenv("ANIMONE3D_BANC"); if (b && atoi(b) > 0) autotestBanc(atoi(b));
        memset(&MG, 0, sizeof MG); memset(&MJT, 0, sizeof MJT); ATH.i = 0; ATH.phase = 1; }
    if (ATH.phase == 1) {               /* chaque borne ouvre le menu de tous les jeux */
        static const char *V[6] = {"salle-dunebourg", "salle-moussebourg", "salle-bourg-corail", "salle-bourg-lanterne", "salle-solaria", "salle-voltaville"};
        if (ATH.i == 6) { ATH.phase = 4; ATH.i = 0; AT.t = 0; return; }
        mondeEntrer(V[ATH.i], 6.5f, 8.5f); M.angle = PI; M.camAngle = 0; M.banniere = 0; CAMERA.cran = CAMERA.cranVu = 2; CAMERA.voulu = 9;
        int nb = 0, np = 0, acces = 0; for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; nb += h->sorte == HB_MINIJEU; np += h->sorte == HB_CONCOURS;
            if (h->sorte == HB_MINIJEU || h->sorte == HB_CONCOURS) { int x = (int)h->x + (int)lroundf(sinf(h->angle)), z = (int)h->z + (int)lroundf(cosf(h->angle)); acces += x > 0 && z > 0 && x < C.L && z < C.H && !C.bloque[z][x]; } }
        verifier(nb == 13 && np == 4 && acces == 17, V[ATH.i]); verifier(C.npass == 1 && !C.bloque[8][6] && !C.bloque[6][4], "la porte de la salle est dégagée");
        ATH.phase = 2; AT.t = 0; return; }
    if (ATH.phase == 2 && AT.t > .7f) { SDL_Log("[test] %s : %d appels, %d triangles", C.id, STATS_IMAGE.appels, STATS_IMAGE.triangles); verifier(STATS_IMAGE.appels <= 300 && STATS_IMAGE.triangles <= 150000, "la salle d'arcade tient le budget");
        M.banniere = M.infoT = 0; if (ATH.i % 4 == 0) { snprintf(n, sizeof n, "105%c-%s", 'a' + ATH.i / 4, C.id); capture(n); } ATH.i++; ATH.phase = 1; return; }
    if (ATH.phase == 4) { Habitant *b = NULL; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_MINIJEU && !strcmp(C.pnj[i].role, "pince")) b = &C.pnj[i];
        if (b) { atDevant(b); histoireParler(b); } verifier(b && MG.etat == MJE_MENU && !strcmp(MJ[MG.jeu].id, "pince"), "la machine à pince : le menu s'ouvre sur la pince");
        int j = MG.jeu; memset(&IN, 0, sizeof IN); IN.gauche = 1; minijeuMaj(1 / 60.f); verifier(MG.etat == MJE_MENU && MG.jeu == j - 1, "gauche : le jeu d'avant"); IN.gauche = 0; IN.bas = 1; minijeuMaj(1 / 60.f); verifier(MG.jeu == j + 4, "bas : la rangée d'après");
        IN.bas = 0; IN.haut = 1; minijeuMaj(1 / 60.f); IN.haut = 0; IN.a = 1; minijeuMaj(1 / 60.f); verifier(MG.foc == 1 && MG.etat == MJE_MENU, "A sur un jeu : les boutons"); IN.a = 0; memset(&IN, 0, sizeof IN); mjRecordPoser("gelees", 140); ATH.phase = 5; AT.t = 0; return; }
    if (ATH.phase == 5 && AT.t > .5f) { capture("105c-menu"); ATH.phase = 6; AT.t = 0; return; }
    if (ATH.phase == 6) { IN.a = 1; minijeuMaj(1 / 60.f); IN.a = 0; verifier(MG.etat == MJE_JEU && MJ[MG.jeu].arcade >= 0, "A sur « 1 joueur » : la partie commence"); ATH.i = 0; ATH.phase = 7; return; }
    if (ATH.phase == 7) {               /* chaque nouveau jeu : une image au milieu, puis jusqu'à la fin */
        static const float T[AR_N] = {22, 24, 33, 45, 14}; if (ATH.i >= AR_N) { ATH.phase = 10; ATH.i = 0; return; }
        srand((unsigned)(1050 + ATH.i)); robotDebut(ATH.i, 0); robotJouer(ATH.i, ATH.i == AR_ETOILES ? .05f : .75f, T[ATH.i]); verifier(MG.etat == MJE_JEU && MG.score[0] > 0, MJ[MG.jeu].nom); ATH.phase = 8; AT.t = 0; return; }
    if (ATH.phase == 8) { snprintf(n, sizeof n, "105%c-%s", 'd' + ATH.i, AR_ID[ATH.i]); capture(n); ATH.phase = 9; return; }
    if (ATH.phase == 9) { for (int i = P.ndrap - 1; i >= 0; i--) if (!strncmp(P.drap[i], "jeux-jour:", 10)) { char v[DRAP_LONG]; snprintf(v, sizeof v, "%s", P.drap[i]); oterDrap(v); }   /* les tickets du jour, repartis de zéro */
        int avant = P.argent; robotJouer(ATH.i, ATH.i == AR_ETOILES ? .05f : .75f, 400); SDL_Log("[test] %s : %d points en %.0f s, médaille %d, %d tickets", AR_ID[ATH.i], MG.score[0], MG.t, MG.medaille, MG.tickets);
        verifier(MG.etat == MJE_FIN && P.argent == avant + MG.pieces && MG.pieces > 0 && MG.record == (MG.score[0] > (ATH.i == AR_GELEES ? 140 : 0)), "la partie finit : des pièces, un record"); verifier(!MG.medaille || MG.tickets > 0 || cJSON_IsFalse(cJSON_GetObjectItem(arJ(), "tickets")), "une médaille donne des tickets");
        if (ATH.i == AR_PINCE) verifier(arPeluches() > 0, "les peluches attrapées restent dans la collection");
        ATH.i++; ATH.phase = ATH.i == 1 ? 12 : 7; AT.t = 0; return; }
    if (ATH.phase == 12) { MJT.force = 0; if (AT.t > 1.2f) { capture("105i-fin"); ATH.phase = 7; } return; }
    if (ATH.phase == 10) {              /* à deux : une image de chaque jeu */
        if (ATH.i >= AR_N) { ATH.phase = 13; return; } srand((unsigned)(2050 + ATH.i)); robotDebut(ATH.i, 1);
        for (int k = 0; k < 60 * 5 && MG.etat == MJE_JEU; k++) { MJT.force = 1; float s = k / 60.f; for (int p = 0; p < 2; p++) { MJT.mx[p] = sinf(s * 2.1f + p * 2); MJT.my[p] = cosf(s * 1.3f + p); MJT.a[p] = k % 40 == p * 11; } minijeuMaj(1 / 60.f); }
        verifier(MG.etat == MJE_JEU, "à deux : la partie tourne"); ATH.phase = 11; AT.t = 0; return; }
    if (ATH.phase == 11) { snprintf(n, sizeof n, "105%c-deux-%s", 'j' + ATH.i, AR_ID[ATH.i]); capture(n); ATH.phase = 14; return; }
    if (ATH.phase == 14) { if (MG.etat == MJE_JEU) mjTerminer(); verifier(MG.etat == MJE_FIN && !MG.tickets, "à deux : une fin, pas de tickets"); ATH.i++; ATH.phase = 10; return; }
    if (ATH.phase == 13) { memset(&MG, 0, sizeof MG); memset(&MJT, 0, sizeof MJT); P = garde; heureForcee = -1; CAMERA.cran = 1; mondeEntrer("bourg-trefle", 32.5f, 11.5f); ATH.phase = 0; suivante(); }
}
