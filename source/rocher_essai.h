/* rocher_essai.h — l'étape 117 du scénario (autotest.h) : tenir un rocher coincé dans un angle, le tirer, le pousser, le lâcher (steve, 2026-12-26),
   et la preuve qu'aucune énigme ne se bloque : tout ce qu'on pousse peut se tirer en arrière.
   ANIMONE3D_ETAPE=117 tools/test_pc.sh base : elle seule. */
#pragma once

static struct { int phase, i, x, z, dx, dz, niv; } RTE;      /* (x, z) : l'angle ; (dx, dz) : le sens où tirer */
static void rocherOublier(const char *carte) { char p[64]; snprintf(p, sizeof p, "rocher:%s:", carte); for (int d = P.ndrap - 1; d >= 0; d--) if (!strncmp(P.drap[d], p, strlen(p))) oterDrap(P.drap[d]); }
static int rtLibre(int x, int z) { return x >= 0 && z >= 0 && x < C.L && z < C.H && !C.bloque[z][x] && C.niv[z][x] == RTE.niv; }      /* au sol de la grotte : ses murs sont plus hauts */
static void rtMarcher(int s) { float x = s * RTE.dx, z = s * RTE.dz, c = cosf(M.camAngle), n = sinf(M.camAngle); IN.mx = c * x - n * z; IN.my = n * x + c * z; }     /* 1 : vers où l'on tire, quel que soit l'angle de la caméra */
/* chaque place d'un rocher, chaque sens : si on peut l'y pousser, on peut le ramener ; renvoie le nombre de cas, *mal = les cas bloqués */
static int rtRetours(Habitant *h, int *mal) {
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; int n = 0, x0 = (int)h->tx, z0 = (int)h->tz, b = C.bloque[z0][x0]; float tx = h->tx, tz = h->tz;
    C.bloque[z0][x0] = (unsigned char)h->bloqueAvant;
    for (int z = 0; z < C.H; z++) for (int x = 0; x < C.L; x++) for (int k = 0; k < 4; k++) {
        int sx = D[k][0], sz = D[k][1]; h->tx = x + .5f; h->tz = z + .5f;
        if (!rocherLibre(h, x, z) || !rocherAppui(x - sx, z - sz, sx, sz) || !rocherLibre(h, x + sx, z + sz)) continue;
        n++; h->tx += sx; h->tz += sz;       /* poussé : le joueur est maintenant dans la case (x, z) ; il le tient et recule */
        if (!rocherAppui(x, z, sx, sz) || !rocherLibre(h, x, z)) { (*mal)++; SDL_Log("[test] %s : le rocher %d ne revient pas de %d,%d", C.id, h->id, x + sx, z + sz); }
    }
    h->tx = tx; h->tz = tz; C.bloque[z0][x0] = (unsigned char)b; return n;
}
/* poser le rocher dans un angle de la Grotte des Pigments (deux murs), avec la place de le tirer, et le héros devant */
static int rtAngle(void) {
    rocherOublier("grotte-des-pigments"); ETAT = E_MONDE; OPT.rencontres = 0; M.monture = M.surf = 0; PHYS_EAU = 0; MN.page = PG_AUCUNE; rocherLacher();
    C.id[0] = 0; mondeEntrer("grotte-des-pigments", 12.5f, 19.5f); M.nlignes = 0; M.banniere = 0;
    RTE.i = -1; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_ROCHER && C.pnj[i].id == 5) RTE.i = i;
    if (RTE.i < 0) return 0; RTE.niv = C.niv[(int)C.pnj[RTE.i].tz][(int)C.pnj[RTE.i].tx];
    for (int z = 10; z < C.H; z++) for (int x = 14; x < C.L; x++) for (int s = -1; s < 2; s += 2)
        if (rtLibre(x, z) && !rtLibre(x - s, z) && !rtLibre(x, z - 1) && rtLibre(x + s, z) && rtLibre(x + 2 * s, z) && rtLibre(x + 3 * s, z)) {
            char k[96]; snprintf(k, sizeof k, "rocher:grotte-des-pigments:5:%d:%d", x, z); poserDrap(k);
            RTE.x = x; RTE.z = z; RTE.dx = s; RTE.dz = 0; C.id[0] = 0; mondeEntrer("grotte-des-pigments", x + s * 1.4f + .5f, z + .5f);
            M.angle = atan2f(-s, 0); M.camAngle = .3f; M.nlignes = 0; M.banniere = M.infoT = 0; return (int)C.pnj[RTE.i].tx == x && (int)C.pnj[RTE.i].tz == z; }
    return 0;
}
static void rocherEssai(void) {
    Habitant *h = &C.pnj[RTE.i]; char k[96];
    if (RTE.phase) M.nlignes = 0;
    switch (RTE.phase) {
    case 0: {
        static const char *CA[] = {"grotte-des-pigments", "grotte-marine", "plage-coquillages"}; memset(&RTE, 0, sizeof RTE);
        for (int c = 0; c < 3; c++) { rocherOublier(CA[c]); C.id[0] = 0; mondeEntrer(CA[c], 1.5f, 1.5f); int n = 0, mal = 0; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_ROCHER) n += rtRetours(&C.pnj[i], &mal);
            snprintf(k, sizeof k, "%s : tout rocher poussé se tire en arrière (%d cas)", CA[c], n); verifier(n > 20 && !mal, k); }
        verifier(rtAngle(), "un rocher coincé dans un angle de la Grotte des Pigments"); RTE.phase = 1; AT.t = 0; break; }
    case 1: rtMarcher(-1);                            /* on pousse contre le mur : il ne bouge pas, et le jeu dit comment faire */
        if (AT.t > 1.4f) { verifier((int)h->tx == RTE.x && !h->va && M.infoT > 0 && strstr(M.info, "recule"), "coincé : pousser ne fait rien, le jeu dit de le tenir"); capture("117a-rocher-coince"); IN.mx = IN.my = 0; RTE.phase = 2; AT.t = 0; } break;
    case 2: if (AT.t > .2f) { IN.a = 1; RTE.phase = 3; AT.t = 0; } break;
    case 3: if (AT.t > .4f) { verifier(rocherTenu() && JOUEUR.geste == GST_POUSSE && (int)h->tx == RTE.x, "A : on tient le rocher"); capture("117b-rocher-tenu"); RTE.phase = 4; AT.t = 0; } break;
    case 4: if ((int)h->tx == RTE.x) rtMarcher(1);     /* on recule : il vient d'une case */
        if (AT.t > .25f && AT.t < .3f) capture("117c-rocher-tire");
        if (AT.t > 1.2f) { snprintf(k, sizeof k, "rocher:grotte-des-pigments:5:%d:%d", RTE.x + RTE.dx, RTE.z);
            verifier((int)h->tx == RTE.x + RTE.dx && !h->va && !C.bloque[RTE.z][RTE.x] && C.bloque[RTE.z][RTE.x + RTE.dx] == 1 && aDrap(k), "reculer le tire d'une case hors de l'angle, et sa place est gardée");
            verifier((int)floorf(M.x) == RTE.x + 2 * RTE.dx && (int)floorf(M.z) == RTE.z && rocherTenu(), "le héros a reculé avec lui"); RTE.phase = 5; AT.t = 0; } break;
    case 5: if ((int)h->tx != RTE.x) rtMarcher(-1);    /* on avance : il repart */
        if (AT.t > 1.2f) { verifier((int)h->tx == RTE.x && rocherTenu(), "avancer le repousse"); RTE.phase = 6; AT.t = 0; } break;
    case 6: if (AT.t < .8f) { float x = IN.mx, z = IN.my; rtMarcher(1); x = IN.mx; z = IN.my; IN.mx = -z; IN.my = x; }      /* de côté : il ne bouge pas */
        else { verifier((int)h->tx == RTE.x && (int)h->tz == RTE.z && rocherTenu(), "de côté, rien ne bouge"); IN.a = 1; RTE.phase = 7; AT.t = 0; } break;
    case 7: if (AT.t > .1f && AT.t < .7f) rtMarcher(1);
        if (AT.t > .9f) { verifier(!rocherTenu() && (int)h->tx == RTE.x && hypotf(M.x - h->x, M.z - h->z) > 1.5f, "A le lâche : on repart sans lui");
            M.x = RTE.x + RTE.dx * .9f + .5f; M.z = RTE.z + .5f; M.angle = atan2f(-RTE.dx, 0); M.monture = 1; verifier(!rocherPrendre(RTE.i), "pas depuis sa monture"); M.monture = 0;
            rocherOublier("grotte-des-pigments"); C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 8.5f); RTE.phase = 0; suivante(); } break;
    }
}
/* au doigt (autotestTactile) : le bouton A le tient, puis le lâche ; 1 : fini */
static int rocherTactile(void) {
    static int p; float ax = GAUCHER ? 115 * ECH : ECR_L - 115 * ECH, ay = ECR_H - 115 * ECH;
    if (p == 0) { verifier(rtAngle(), "au doigt : un rocher dans un angle"); M.x = RTE.x + RTE.dx * .9f + .5f; attTap(ax, ay); p = 1; AT.t = 0; }
    else if (p == 1 && AT.t > .4f) { verifier(rocherTenu(), "au doigt : A tient le rocher"); capture("98zr-tactile-rocher"); p = 3; AT.t = 0; }
    else if (p == 3 && AT.t > .1f) { attTap(ax, ay); p = 2; AT.t = 0; }      /* (après l'image de la capture) */
    else if (p == 2 && AT.t > .3f) { verifier(!rocherTenu(), "au doigt : A le lâche"); rocherOublier("grotte-des-pigments"); C.id[0] = 0; mondeEntrer("bourg-trefle", 24.5f, 8.5f); p = 0; return 1; }
    return 0;
}
