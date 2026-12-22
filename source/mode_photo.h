/* mode_photo.h — le mode photo (demande de steve, 2026-12-22) : la caméra tourne librement autour du héros ; on choisit sa pose, son visage,
   où il regarde, ses Animones et leur mouvement, un filtre et un cadre. Ouvert par la roue des gestes (Y ou « Photo ») et par l'album
   (« Prendre une photo »). La photo va dans l'album (album.h), d'où elle se partage aux photos du village.
   Commandes : flèches ou croix = les réglages, sticks (I J K L, Q et E) = la caméra, A = la photo, Y = cacher les réglages, menu = la voir, B = sortir.
   Au doigt : glisser = tourner la caméra, pincer = zoomer, et un bouton pour chaque chose.
   Les filtres sont un shader passé sur l'image du monde (photoApres3D) ; les cadres, du dessin 2D dans la zone 16:9 gardée par photoPrendre.
   Un filtre s'ajoute dans PF_NOM et FSPHOTO, un cadre dans PC_NOM et photoCadre. Inclus après reactions.h. */
#pragma once

enum { PL_POSE, PL_VISAGE, PL_SENS, PL_REGARD, PL_ANIMONE, PL_MOUV, PL_FILTRE, PL_CADRE, PL_N };
static const char *PL_NOM[PL_N] = {"Pose", "Visage", "Tourné", "Regarde", "Animones", "Leur geste", "Filtre", "Cadre"};
enum { PF_AUCUN, PF_CHAUD, PF_FROID, PF_REVE, PF_SEPIA, PF_NB, PF_VIEUX, PF_BD, PF_N };
static const char *PF_NOM[PF_N] = {"Aucun", "Soleil couchant", "Matin d'hiver", "Rêve", "Sépia", "Noir et blanc", "Vieux film", "Bande dessinée"};
enum { PC_AUCUN, PC_POLAROID, PC_CARTE, PC_PELLICULE, PC_FLEURS, PC_ETOILES, PC_COEURS, PC_NOEL, PC_N };
static const char *PC_NOM[PC_N] = {"Aucun", "Instantané", "Carte postale", "Pellicule", "Fleurs", "Étoiles", "Cœurs", "Noël"};
static const char *PS_NOM[8] = {"De face", "Trois quarts", "De profil", "Trois quarts dos", "De dos", "Trois quarts dos", "De profil", "Trois quarts"};
static const char *PA_NOM[3] = {"Aucun", "Celui qui te suit", "Toute l'équipe"};
#define PM_NMOUV 7
static const char *PM_MOUV[PM_NMOUV][2] = {{"attente", "Tranquille"}, {"saut-de-joie", "Saut de joie"}, {"calin", "Câlin"}, {"attaque-physique", "Attaque"}, {"attaque-distance", "Attaque de loin"}, {"course", "Course"}, {"entree-combat", "Prêt à combattre"}};
static struct { int on, sel, v[PL_N], cache, clic, fait; float az, pente, dist, haut, t, camAngle, camVoulu, angle; Lecteur lect[6]; } PHO = {.v = {0, 0, 1, 1, 1, 0, 0, 0}};
static int photoActif(void) { return PHO.on; }
static int photoNb(int l) { return l == PL_POSE ? GE_PHOTOS : l == PL_VISAGE ? EX_N + 1 : l == PL_SENS ? 8 : l == PL_REGARD ? 2 : l == PL_ANIMONE ? 3 : l == PL_MOUV ? PM_NMOUV : l == PL_FILTRE ? PF_N : PC_N; }
static const char *photoValeur(int l) {
    int v = PHO.v[l];
    switch (l) {
    case PL_POSE: return GESTES[v].nom;
    case PL_VISAGE: return v ? EX_NOM[v - 1] : "Celui de la pose";
    case PL_SENS: return PS_NOM[v];
    case PL_REGARD: return v ? "La caméra" : "Devant";
    case PL_ANIMONE: return PA_NOM[v];
    case PL_MOUV: return PM_MOUV[v][1];
    case PL_FILTRE: return PF_NOM[v];
    default: return PC_NOM[v];
    }
}
static void photoPose(void) { int g = PHO.v[PL_POSE]; joueurMaillage(); if (JOUEUR.geste != g) persoGeste(&JOUEUR, g, 0); JOUEUR.expr = PHO.v[PL_VISAGE] ? PHO.v[PL_VISAGE] - 1 : 0; if (PHO.v[PL_VISAGE] == 1) JOUEUR.expr = 0; }
static void photoModeOuvrir(void) {
    if (!gestePossible()) { infoBreve(M.monture ? "Descends d'abord de ta monture (Y)." : "Pas ici !"); return; }
    PHO.on = 1; PHO.t = 0; PHO.cache = PHO.clic = PHO.fait = 0; PHO.camAngle = M.camAngle; PHO.camVoulu = CAMERA.voulu; PHO.angle = M.angle;
    PHO.az = M.angle + .45f; PHO.pente = .2f; PHO.dist = 3.4f; PHO.haut = .85f; M.vitesse = 0; M.marche = 0;
    for (int i = 0; i < 6; i++) PHO.lect[i] = lecteurNeuf();
    /* un mur devant : on ouvre du côté le plus dégagé */
    float mieux = 0, az = PHO.az; for (int i = 0; i < 8; i++) { float a = PHO.az + i * PI / 4 * (i % 2 ? 1 : -1), d = camLibre(v3(M.x, M.y + .85f, M.z), v3(sinf(a) * .98f, .2f, cosf(a) * .98f), 3.4f); if (d > mieux + .3f) { mieux = d; az = a; } }
    PHO.az = az;
}
static void photoFermer(void) { PHO.on = 0; JOUEUR.geste = 0; JOUEUR.expr = 0; JOUEUR.regard = 0; M.camAngle = PHO.camAngle; CAMERA.voulu = PHO.camVoulu; M.ntrace = 0; M.suiv = v3(M.x - sinf(M.angle) * .9f, M.y, M.z - cosf(M.angle) * .9f); }
static void photoCamera(V3 *oeil, V3 *cible) {
    V3 c = v3(M.x, M.y + PHO.haut, M.z), d = v3(sinf(PHO.az) * cosf(PHO.pente), sinf(PHO.pente), cosf(PHO.az) * cosf(PHO.pente));
    float l = fminf(PHO.dist, camLibre(c, d, PHO.dist)); *cible = c; *oeil = vadd(c, vmul(d, l));
}
static void photoVoir(void) { photoFermer(); albumOuvrir(); AL.vue = AL.n - 1; }

/* ---- les réglages (toile 1280 x 720) : une ligne = « < valeur > » */
#define PH_X 28.f
#define PH_L 372.f
#define PH_H 56.f
static float phY(int l) { return 96 + l * (PH_H + 5); }
static void photoChanger(int l, int d) {
    PHO.v[l] = (PHO.v[l] + d + photoNb(l)) % photoNb(l); PHO.sel = l;
    if (l == PL_POSE) { JOUEUR.geste = 0; }                /* repartir du début du geste */
    if (l == PL_MOUV) for (int i = 0; i < 6; i++) PHO.lect[i] = lecteurNeuf();
}
static int photoModeMaj(float dt) {
    if (!PHO.on) return 0;
    mjToile(); PHO.t += dt; M.vitesse = 0; M.marche = 0; M.ntrace = 0;
    /* les réglages */
    if (!PHO.cache) {
        if (IN.haut) PHO.sel = (PHO.sel + PL_N - 1) % PL_N; if (IN.bas) PHO.sel = (PHO.sel + 1) % PL_N;
        if (IN.gauche) photoChanger(PHO.sel, -1); if (IN.droite) photoChanger(PHO.sel, 1);
        for (int l = 0; l < PL_N; l++) if (vTouche(PH_X, phY(l), PH_L, PH_H)) { photoChanger(l, vTapX() < PH_X + 110 ? -1 : 1); return 1; }
    }
    int cote = vTouche(VW - 200, 20, 180, 56), voir = PHO.fait && vTouche(VW - 270, 232, 250, 150), cacher = vTouche(VW - 200, 90, 180, 56), clic = vTouche(VW - 176, VH / 2 + 60, 156, 156);
    if (IN.b || cote) { photoFermer(); return 1; }
    if (PHO.fait && (IN.menu || voir)) { photoVoir(); return 1; }
    if ((IN.y && !SDL_GetKeyboardState(NULL)[SDL_SCANCODE_E]) || cacher) PHO.cache = !PHO.cache;
    if ((IN.a || clic) && PHO.t > .15f && !PHO.clic) PHO.clic = 1;
    /* la caméra */
    float ax = 0, ay = 0, z = IN.zoomPlus + IN.zoomTenu * dt * 1.2f; int doigt = 0, pince = 0;
    for (int i = 0; i < 4; i++) if (DOIGTS[i].actif) { doigt = 1; pince |= DOIGTS[i].pince; }
    if (doigt || IN.glisseX || IN.glisse) { if (!pince) { ax = -IN.glisseX / (float)ECR_H * 4.2f; ay = IN.glisse / (float)ECR_H * 2.6f; } }
    else { const Uint8 *k = SDL_GetKeyboardState(NULL); ax = IN.cam * dt * 1.9f; if (!IN.fleches) { ax += IN.mx * dt * 1.9f; ay = IN.my * dt * -1.1f; }
        ax += ((k[SDL_SCANCODE_L] ? 1 : 0) - (k[SDL_SCANCODE_J] ? 1 : 0)) * dt * 1.9f; ay += ((k[SDL_SCANCODE_I] ? 1 : 0) - (k[SDL_SCANCODE_K] ? 1 : 0)) * dt * 1.1f; }
    PHO.az = fmodf(PHO.az + ax, 2 * PI); PHO.pente = clampf(PHO.pente + ay, -.22f, 1.2f); if (z) PHO.dist = clampf(PHO.dist * expf(z), 1.1f, 9);
    PHO.haut = lerpf(1.02f, .72f, clampf((PHO.dist - 1.2f) / 2.4f, 0, 1));          /* de près, on cadre le visage */
    /* le héros : sa pose tient tant qu'on est là */
    M.angle = PHO.az + PHO.v[PL_SENS] * PI / 4; photoPose();
    JOUEUR.gFin = 1e9f; float du = GESTES[PHO.v[PL_POSE]].duree; if (du > 0 && JOUEUR.gesteT > du - .12f) JOUEUR.gesteT = PHO.v[PL_POSE] == GE_VICTOIRE ? .6f : 0;
    { float r = angleVers(0, PHO.az - M.angle, 1); JOUEUR.regard = PHO.v[PL_REGARD] && fabsf(r) < 1.7f ? clampf(r, -1.05f, 1.05f) : 0; }
    int n = PHO.v[PL_ANIMONE] == 2 ? P.n : PHO.v[PL_ANIMONE] ? 1 : 0;
    for (int i = 0; i < n && i < 6; i++) { int q = PHO.v[PL_ANIMONE] == 2 ? i : vieSuiveur(); if (q < P.n) { lecteurJouer(&PHO.lect[i], &espece(P.equipe[q].esp)->modele, PM_MOUV[PHO.v[PL_MOUV]][0]); lecteurAvancer(&PHO.lect[i], dt); } }
    return 1;
}
/* ses Animones autour de lui, tournés vers la caméra */
static void photoDessiner3D(void) {
    if (!PHO.on) return;
    static const float PL[6][2] = {{.95f, .15f}, {-.95f, .15f}, {1.7f, -.5f}, {-1.7f, -.5f}, {.7f, -1.15f}, {-.7f, -1.15f}};
    int n = PHO.v[PL_ANIMONE] == 2 ? P.n : PHO.v[PL_ANIMONE] ? 1 : 0;
    for (int i = 0; i < n && i < 6; i++) { int q = PHO.v[PL_ANIMONE] == 2 ? i : vieSuiveur(); if (q >= P.n) continue;
        Espece *e = espece(P.equipe[q].esp); float k = .62f * e->echelle, c = cosf(PHO.az), s = sinf(PHO.az), x = M.x, z = M.z;
        for (float f = 1; f > .4f; f -= .2f) { float X = PL[i][0] * f, Z = PL[i][1] * f; x = M.x + c * X + s * Z; z = M.z - s * X + c * Z; int cx = (int)floorf(x), cz = (int)floorf(z); if (cx >= 0 && cz >= 0 && cx < C.L && cz < C.H && !C.bloque[cz][cx]) break; }
        float cr = 1, cg = 1, cb = 1; monTeinteRGB(&P.equipe[q], &cr, &cg, &cb); V3 p = v3(x, hauteurSol(x, z), z);
        dessinerEspece(e, m4mul(m4trans(p), m4mul(m4rotY(PHO.az - PL[i][0] * .22f), m4echelle(v3(k, k, k)))), &PHO.lect[i], 0, cr, cg, cb, 1); dessinerOmbre(p, .3f); }
}

/* ---------------------------------------------------------------- les filtres */
static const char *FSPHOTO =
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
    "varying vec2 vT; varying vec4 vC; uniform sampler2D uTex; uniform vec4 uF; uniform vec2 uPx;\n"         /* uF.x : le filtre, uF.y : le temps */
    "float gris(vec3 c){ return dot(c, vec3(.3,.59,.11)); }\n"
    "float ha(vec2 p){ return fract(sin(dot(p, vec2(12.9898,78.233))) * 43758.5453); }\n"
    "void main(){ vec3 c = texture2D(uTex, vT).rgb; float f = uF.x; vec2 d = vT - .5; float v = dot(d, d);\n"
    "  if (f < 1.5) { c = pow(c, vec3(.94)) * vec3(1.12,1.0,.8) + vec3(.05,.015,0.); c *= 1. - v * .5; }\n"
    "  else if (f < 2.5) { c = mix(vec3(gris(c)), c, .82) * vec3(.88,1.0,1.16) + vec3(0.,.015,.05); c = mix(c, vec3(.92,.96,1.), v * .55); }\n"
    "  else if (f < 3.5) { vec3 b = vec3(0.); for (int i = 0; i < 12; i++) { float a = float(i) * .5236; float r = i / 2 * 2 == i ? 5. : 11.; b += texture2D(uTex, vT + vec2(cos(a), sin(a)) * r * uPx).rgb; }\n"
    "    b /= 12.; c = 1. - (1. - c * .86) * (1. - b * b * .75); c = mix(c, vec3(1.,.86,.95), .1 + v * .7); }\n"
    "  else if (f < 4.5) { float g = gris(c); c = mix(vec3(.2,.11,.05), vec3(1.,.9,.7), g * 1.05); c *= 1. - v * .9; }\n"
    "  else if (f < 5.5) { float g = gris(c); g = smoothstep(.04, .96, g); c = vec3(g) * (1. - v * .7); }\n"
    "  else if (f < 6.5) { float g = gris(c); c = vec3(g * 1.02, g * .97, g * .84) + .03; float t = floor(uF.y * 12.); c += (ha(floor(vT / uPx / 2.) + t) - .5) * .16;\n"
    "    float r = ha(vec2(t, 3.)); if (abs(vT.x - r) < .0012) c += .25; if (abs(vT.x - ha(vec2(t, 8.))) < .0009) c -= .2; c *= 1. - v * 1.5; }\n"
    "  else { vec2 q = uPx * 1.4; float a = gris(texture2D(uTex, vT + vec2(q.x, 0.)).rgb) - gris(texture2D(uTex, vT - vec2(q.x, 0.)).rgb), b = gris(texture2D(uTex, vT + vec2(0., q.y)).rgb) - gris(texture2D(uTex, vT - vec2(0., q.y)).rgb);\n"
    "    float g = max(gris(c), .02), n = (floor(g * 5.) + .5) / 5.; c = mix(vec3(g), c, 1.35) * mix(1., n / g, .75); vec2 m = mod(vT / uPx, 6. * uF.z) - 3. * uF.z; if (g < .42 && dot(m, m) < 2.6 * uF.z * uF.z) c *= .78;\n"
    "    c = mix(c, vec3(.1,.07,.12), smoothstep(.16, .34, sqrt(a * a + b * b))); }\n"
    "  gl_FragColor = vec4(clamp(c, 0., 1.), 1.); }\n";
static void photoFiltre(int f) {
    static GLuint pf, tex; static GLint uP, uF, uPx; static int tw, th;
    if (f <= PF_AUCUN || f >= PF_N) return;
    fin2D();
    if (!pf) { pf = programme(VS2D, FSPHOTO, 1); uP = glGetUniformLocation(pf, "uP"); uF = glGetUniformLocation(pf, "uF"); uPx = glGetUniformLocation(pf, "uPx"); glGenTextures(1, &tex); }
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    if (tw != ECR_L || th != ECR_H) { tw = ECR_L; th = ECR_H; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, tw, th, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, tw, th);
    glUseProgram(pf); glUniform4f(uF, (float)f, fmodf(TEMPS, 100), fmaxf(1, ECR_H / 720.f), 0); glUniform2f(uPx, 1.f / tw, 1.f / th);
    Coul c = {1, 1, 1, 1}; float l = (float)ECR_L, h = (float)ECR_H;
    lotPoint(0, 0, 0, 1, c); lotPoint(l, 0, 1, 1, c); lotPoint(l, h, 1, 0, c); lotPoint(0, 0, 0, 1, c); lotPoint(l, h, 1, 0, c); lotPoint(0, h, 0, 0, c);
    GLuint gp = P2, gt = TEX_ATLAS; GLint gu = U2proj; P2 = pf; U2proj = uP; TEX_ATLAS = tex; fin2D(); P2 = gp; U2proj = gu; TEX_ATLAS = gt;
}

/* ---------------------------------------------------------------- les cadres (dans la zone 16:9 de la photo ; u = 1/720 de sa hauteur) */
static void phEtoile(float x, float y, float r, float a0, Coul c) { for (int i = 0; i < 5; i++) { float a = a0 + i * 2 * PI / 5, b = 2 * PI / 10; lotTri(x, y, x + sinf(a) * r, y - cosf(a) * r, x + sinf(a + b) * r * .45f, y - cosf(a + b) * r * .45f, c); lotTri(x, y, x + sinf(a) * r, y - cosf(a) * r, x + sinf(a - b) * r * .45f, y - cosf(a - b) * r * .45f, c); } }
static void phCoeur(float x, float y, float r, Coul c) { V3 p = {0}; for (int i = 0; i <= 24; i++) { float a = 2 * PI * i / 24, s = sinf(a); V3 q = v3(x + r * s * s * s, y - r * (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 16, 0); if (i) lotTri(x, y, p.x, p.y, q.x, q.y, c); p = q; } }
static void phFleur(float x, float y, float r, unsigned k, float a0) { for (int i = 0; i < 6; i++) { float a = a0 + i * PI / 3; disque(x + cosf(a) * r * .58f, y + sinf(a) * r * .58f, r * .44f, C4(0xffffff, 1)); disque(x + cosf(a) * r * .58f, y + sinf(a) * r * .58f, r * .39f, C4(k, 1)); } disque(x, y, r * .34f, C4(0xffd257, 1)); }
static void phFeuille(float x, float y, float r, float a, unsigned k) { float c = cosf(a), s = sinf(a); lotTri(x, y, x + c * r - s * r * .3f, y + s * r + c * r * .3f, x + c * 2 * r, y + s * 2 * r, C4(k, 1)); lotTri(x, y, x + c * r + s * r * .3f, y + s * r - c * r * .3f, x + c * 2 * r, y + s * 2 * r, C4(k, 1)); }
static void photoCadre(int k) {
    float X, Y, W, H; photoZone(&X, &Y, &W, &H); float u = H / 720; char b[120], jour[12]; jourAujourdhui(jour, sizeof jour);
    Coul bl = C4(0xfffdf6, 1);
#define BORD(e, c) do { float e_ = (e); rect(X, Y, W, e_, c); rect(X, Y + H - e_, W, e_, c); rect(X, Y, e_, H, c); rect(X + W - e_, Y, e_, H, c); } while (0)
    switch (k) {
    case PC_POLAROID: rect(X, Y, W, 34 * u, bl); rect(X, Y, 34 * u, H, bl); rect(X + W - 34 * u, Y, 34 * u, H, bl); rect(X, Y + H - 118 * u, W, 118 * u, bl);
        rect(X + 34 * u, Y + 34 * u, W - 68 * u, 3 * u, C4(0x000000, .22f)); rect(X + 34 * u, Y + 34 * u, 3 * u, H - 152 * u, C4(0x000000, .22f));
        snprintf(b, sizeof b, "%s, le %s", C.nom, jour); texteC(b, X + W / 2, Y + H - 88 * u, 44 * u, C4(0x3b3550, 1)); break;
    case PC_CARTE: BORD(22 * u, bl); BORD(8 * u, C4(0xe8642c, 1));
        snprintf(b, sizeof b, "Souvenir de %s", C.nom); { float w = largeurTexte(b, 60 * u); texteC(b, X + W / 2 + 3 * u, Y + H - 116 * u, 60 * u, C4(0x2b2236, .75f)); texteC(b, X + W / 2, Y + H - 120 * u, 60 * u, C4(0xffffff, 1)); rectR(X + W / 2 - w / 2, Y + H - 46 * u, w, 5 * u, 2 * u, C4(0xffd257, 1)); }
        { float tx = X + W - 158 * u, ty = Y + 44 * u; rect(tx, ty, 112 * u, 132 * u, bl); rect(tx + 9 * u, ty + 9 * u, 94 * u, 114 * u, C4(0xa8d8ff, 1)); if (P.n) image2D(icone(P.equipe[vieSuiveur()].esp), tx + 9 * u, ty + 14 * u, 94 * u, 94 * u, 1);
          for (int i = 0; i < 4; i++) for (int j = 0; j < 9; j++) disque(tx - 34 * u + j * 9 * u, ty + (74 + i * 13 + 4 * sinf(j * .8f)) * u, 2 * u, C4(0x3b3550, .55f)); } break;
    case PC_PELLICULE: rect(X, Y, W, 74 * u, C4(0x17141c, 1)); rect(X, Y + H - 74 * u, W, 74 * u, C4(0x17141c, 1)); rect(X, Y, 14 * u, H, C4(0x17141c, 1)); rect(X + W - 14 * u, Y, 14 * u, H, C4(0x17141c, 1));
        for (int i = 0; i < 20; i++) for (int j = 0; j < 2; j++) rectR(X + (18 + i * 64) * u, Y + (j ? H - 54 * u : 20 * u), 34 * u, 34 * u, 7 * u, C4(0xe9e4da, 1)); break;
    case PC_FLEURS: BORD(14 * u, C4(0xbfe6a0, 1)); { static const unsigned K[4] = {0xff9fb8, 0xc9a4f0, 0xffb86b, 0x8fc8ff};
        for (int c = 0; c < 4; c++) { float sx = c & 1 ? -1 : 1, sy = c & 2 ? -1 : 1, cx = X + (c & 1 ? W : 0), cy = Y + (c & 2 ? H : 0);
            static const float F[7][3] = {{44, 44, 48}, {122, 34, 36}, {34, 122, 36}, {186, 24, 26}, {24, 186, 26}, {98, 94, 26}, {240, 18, 18}};
            for (int i = 0; i < 7; i++) phFeuille(cx + sx * F[i][0] * u, cy + sy * F[i][1] * u, F[i][2] * .8f * u, atan2f(sy, sx) + (i - 3) * .35f, i % 2 ? 0x6fb35a : 0x8ccb6f);
            for (int i = 0; i < 7; i++) phFleur(cx + sx * F[i][0] * u, cy + sy * F[i][1] * u, F[i][2] * u, K[(i + c) % 4], i * .7f); } } break;
    case PC_ETOILES: BORD(16 * u, C4(0x2f2a5a, 1)); BORD(5 * u, C4(0xffd257, 1));
        for (int i = 0; i < 46; i++) { unsigned h = elHash(PC_NOM[i % PC_N]) * (unsigned)(i * 7919 + 13); float t = (h % 1000) / 1000.f, p = ((h >> 10) % 100) / 100.f, r = (9 + ((h >> 17) % 18)) * u; int c = i % 4; float d = (12 + p * p * 90) * u;
            float x = c < 2 ? X + t * W : c == 2 ? X + d : X + W - d, y = c == 0 ? Y + d : c == 1 ? Y + H - d : Y + t * H; phEtoile(x, y, r * 1.25f, p * 2, C4(0x2f2a5a, .5f)); phEtoile(x, y, r, p * 2, C4(i % 3 ? 0xffe27a : 0xffffff, 1)); } break;
    case PC_COEURS: BORD(18 * u, C4(0xffc6d8, 1));
        for (int i = 0; i < 34; i++) { unsigned h = elHash(PC_NOM[i % PC_N]) * (unsigned)(i * 6151 + 5); float t = (i % 17 + .5f) / 17, r = (14 + (h >> 5) % 22) * u, d = (14 + (h >> 11) % 40) * u; static const unsigned K[4] = {0xff5a78, 0xff9fb8, 0xffffff, 0xe8405c};
            float x = i < 17 ? X + t * W : i % 2 ? X + d : X + W - d, y = i < 17 ? (i % 2 ? Y + d : Y + H - d) : Y + t * H; phCoeur(x, y, r * 1.18f, C4(0xffffff, .9f)); phCoeur(x, y, r, C4(K[i % 4], 1)); } break;
    case PC_NOEL: BORD(16 * u, C4(0xb8303a, 1)); BORD(5 * u, C4(0xffffff, 1));
        for (int i = 0; i < 60; i++) { float t = i / 59.f, y = Y + (22 + 46 * fabsf(sinf(t * PI * 4))) * u; for (int j = 0; j < 3; j++) phFeuille(X + t * W, y, 15 * u, (float)j * 2.1f + i, i % 2 ? 0x2f7d46 : 0x3f9a58); }
        for (int i = 0; i < 21; i++) { float t = (i + .5f) / 21; static const unsigned K[4] = {0xff4a4a, 0xffd257, 0x58b8ff, 0x7ee08a}; float y = Y + (34 + 46 * fabsf(sinf(t * PI * 4))) * u; disque(X + t * W, y, 15 * u, C4(K[i % 4], .35f)); disque(X + t * W, y, 9 * u, C4(K[i % 4], 1)); disque(X + t * W - 3 * u, y - 3 * u, 2.5f * u, C4(0xffffff, .9f)); }
        for (int i = 0; i < 40; i++) { float t = (i + .5f) / 40; disque(X + t * W, Y + H - 4 * u, (24 + 12 * sinf(i * 2.3f)) * u, C4(0xffffff, 1)); }
        for (int i = 0; i < 44; i++) { unsigned h = elHash("neige") * (unsigned)(i * 3571 + 11); disque(X + (h % 1000) / 1000.f * W, Y + (h >> 10) % 1000 / 1000.f * H, (2 + (h >> 21) % 4) * u, C4(0xffffff, .85f)); } break;
    }
#undef BORD
    fin2D();
}
/* la 3D finie : le filtre, le cadre, et la photo si on a appuyé (l'interface n'est pas encore dessinée) */
static void photoApres3D(void) {
    if (!PHO.on) return;
    photoFiltre(PHO.v[PL_FILTRE]); if (PHO.v[PL_CADRE]) photoCadre(PHO.v[PL_CADRE]);
    if (PHO.clic) { PHO.clic = 0; PHO.fait = 1; photoPrendre(); sfx_ok(); }
}
static void photoDessiner2D(void) {
    if (!PHO.on) return;
    mjToile(); float X, Y, W, H; photoZone(&X, &Y, &W, &H);
    if (X > 1) { rect(0, 0, X, ECR_H, C4(0x17141c, .6f)); rect(X + W, 0, X, ECR_H, C4(0x17141c, .6f)); } if (Y > 1) { rect(0, 0, ECR_L, Y, C4(0x17141c, .6f)); rect(0, Y + H, ECR_L, Y, C4(0x17141c, .6f)); }
    if (!PHO.cache) {
        vPastille("Mode photo", PH_X + PH_L / 2, 54, 28, 0xf3d49a);
        for (int l = 0; l < PL_N; l++) { float y = phY(l); int s = l == PHO.sel && !TACTILE;
            vRectR(PH_X - 3, y - 3, PH_L + 6, PH_H + 6, 17, C4(s ? 0xe8642c : 0xb98448, .95f)); vRectR(PH_X, y, PH_L, PH_H, 14, C4(0xfffaf0, .95f));
            vRectR(PH_X + 6, y + 6, 44, PH_H - 12, 10, C4(s ? 0xffd6b8 : 0xf3e2c4, 1)); vRectR(PH_X + PH_L - 50, y + 6, 44, PH_H - 12, 10, C4(s ? 0xffd6b8 : 0xf3e2c4, 1));
            vTexte("<", PH_X + 28, y + PH_H / 2, 26, 0x5a3a1c); vTexte(">", PH_X + PH_L - 28, y + PH_H / 2, 26, 0x5a3a1c);
            vTexte(PL_NOM[l], PH_X + PH_L / 2, y + 14, 15, 0x9a6a35); float t = 23, lw = largeurTexte(photoValeur(l), t * MJK) / MJK; if (lw > PH_L - 116) t *= (PH_L - 116) / lw; vTexte(photoValeur(l), PH_X + PH_L / 2, y + 36, t, 0x2b2236); }
        if (!TACTILE) vTexte("Croix : régler   Sticks : caméra   A : photo   Y : cacher   B : sortir", VW / 2 + 180, 700, 19, 0xffffff);
    }
    if (TACTILE || !PHO.cache) {
        vBouton(TACTILE ? "Sortir" : "B : sortir", VW - 200, 20, 180, 56, 0, 0xd9d3c5); vBouton(PHO.cache ? "Réglages" : "Cacher", VW - 200, 90, 180, 56, 0, 0xa8d8ff);
        float x = VW - 98, y = VH / 2 + 138; vDisque(x, y, 70, C4(0x5a3a1c, .45f)); vDisque(x, y, 64, C4(0xffffff, 1)); vDisque(x, y, 52, C4(0xe8642c, 1));      /* le déclencheur : un appareil photo */
        vRectR(x - 28, y - 16, 56, 38, 8, C4(0xffffff, 1)); vRectR(x - 11, y - 24, 22, 12, 4, C4(0xffffff, 1)); vDisque(x, y + 3, 13, C4(0xe8642c, 1)); vDisque(x, y + 3, 8, C4(0xffffff, 1)); }
    if (PHO.fait && AL.n) { GLuint t = albumTex(AL.n - 1); vRectR(VW - 266, 236, 242, 140, 10, C4(0xfffaf0, 1)); if (t) image2D(t, vx(VW - 259), vy(243), 228 * MJK, 126 * MJK, 1);
        vPastille(TACTILE ? "Voir, partager" : "Menu : voir, partager", VW - 145, 380, 18, 0xf4b6c8); }
}
