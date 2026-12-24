/* eclairage.h — les vraies ombres et les lumières de la nuit (idées 3 et 4 choisies par steve, 2026-12-22 ; style cosy et chibi) :
   - le soleil tourne avec l'heure (soleilDirection, appelée par ambianceMoment) ; la nuit, la lune prend sa place ;
   - deux cartes d'ombre dans une seule image (rendu.h : ombre() de FS3D) : le décor (52 m autour du joueur, redessiné seulement quand
     le soleil ou le joueur a assez bougé) et ce qui bouge (18 m, à chaque image, d'après les dessins retenus par ombreNoter) ;
   - les lumières : tout ce qui a « lum » (>= 0,5) dans un décor, un bâtiment ou un meuble éclaire autour de lui, sans rien à régler
     (lumNoter, appelée par les formes de base pendant la construction de la carte) : une vitre s'allume le soir et éclaire dehors,
     un lampadaire, un feu, un champignon éclairent autour. Aussi : les lumières posées sur la carte (HB_LUMIERE), les lucioles, l'Animone
     Flamme ou Étincelle qui suit. Elles sont dessinées en ronds doux dans une petite image vue de dessus (lumCarte), que le shader lit :
     le nombre de lampes ne coûte donc presque rien.
   Réglages : contenu/eclairage.json (admin ou atelier → Ombres et lumières) ; par carte : « eclairage » {"ombres", "lumieres"} en % ;
   par décor : « decors » du même fichier. Options du jeu : OPT_OMBRES (0 : rondes, 1 : décor, 2 : tout), OPT_LUMIERES.
   Inclus par carte.h, après decors.h. */
#pragma once

static int OPT_OMBRES = 2, OPT_LUMIERES = 1;        /* les options du joueur (menus.h) */
static struct {
    float ombre, ombreNuit, ombreInt, longueur; int tourne;
    float penombre; V3 teinte;
    float fenF, fenR, allumage, extinction, dorment; V3 fenC; int fenCol;
    float lampF, lampR, halo, intF, intPen, intJour;
    int luc, lucForet; V3 lucC; float lucF;
    int suiv; float suivR, suivF; cJSON *decors, *tout;
} EC; static int EC_LU;
static void eclairageCharger(void) {
    if (EC_LU) return;
    EC_LU = 1; if (EC.tout) cJSON_Delete(EC.tout);
    memset(&EC, 0, sizeof EC); cJSON *j = EC.tout = lireJSON("eclairage.json"), *o;
    #define ECN(k, d, a, b) clampf((float)jnum(o, k, d), a, b)
    o = cJSON_GetObjectItem(j, "ombres"); EC.ombre = ECN("force", .75, 0, 1); EC.ombreNuit = ECN("nuit", .4, 0, 1); EC.ombreInt = ECN("interieur", .45, 0, 1);
    EC.tourne = !cJSON_IsFalse(cJSON_GetObjectItem(o, "tourne")); EC.longueur = ECN("longueur", 1, .4f, 2);
    o = cJSON_GetObjectItem(j, "nuit"); EC.penombre = ECN("penombre", .2, 0, .7f); EC.teinte = couleurHex(jstr(o, "teinte", "#6a6ab8"));
    o = cJSON_GetObjectItem(j, "fenetres"); EC.fenF = ECN("force", 1, 0, 2); EC.fenR = ECN("rayon", 1.7, .5f, 5); EC.allumage = ECN("allumage", 18.5, 15, 22);
    EC.extinction = ECN("extinction", 23, 20, 24); EC.dorment = ECN("dorment", .35, 0, .8f); EC.fenCol = jstr(o, "couleur", "")[0] == '#'; EC.fenC = couleurHex(jstr(o, "couleur", "#ffd98a"));
    o = cJSON_GetObjectItem(j, "lampes"); EC.lampF = ECN("force", 1, 0, 2); EC.lampR = ECN("rayon", 4.2, 1, 10); EC.halo = ECN("halo", 1, 0, 2);
    o = cJSON_GetObjectItem(j, "interieurs"); EC.intF = ECN("force", .75, 0, 2); EC.intPen = ECN("penombre", .28, 0, .7f); EC.intJour = ECN("jour", .25, 0, 1);
    o = cJSON_GetObjectItem(j, "lucioles"); EC.luc = (int)ECN("nombre", 16, 0, 60); EC.lucForet = (int)ECN("foret", 34, 0, 60); EC.lucC = couleurHex(jstr(o, "couleur", "#e6ff8c")); EC.lucF = ECN("force", .55, 0, 2);
    o = cJSON_GetObjectItem(j, "suiveur"); EC.suiv = !cJSON_IsFalse(cJSON_GetObjectItem(o, "actif")); EC.suivR = ECN("rayon", 3.2, 1, 8); EC.suivF = ECN("force", .6, 0, 2);
    #undef ECN
    EC.decors = cJSON_GetObjectItem(j, "decors");
}

/* ---------------------------------------------------------------- le soleil, la lune, l'heure des lampes */
/* de l'est (x+) à l'ouest (x−), un peu au sud (z+) : les façades restent claires. Le jour va de 6 h à 21 h (estNuit) ; la nuit, la lune
   fait le même chemin. Par pas de 0,6° : la carte d'ombre du décor n'est refaite que quand il change. */
static V3 soleilDirection(V3 base) {
    eclairageCharger(); if (!EC.tourne) return base;
    float h = heureJeu(), t = h >= 6 && h < 21 ? (h - 6) / 15 : (h < 6 ? h + 3 : h - 21) / 9;
    float a = PI * (.1f + .8f * clampf(t, 0, 1)); a = roundf(a * 300 / PI) * PI / 300;
    float y = (.5f + .55f * sinf(a)) / EC.longueur;
    return vnorm(v3(cosf(a) * .85f, y, .42f));
}
/* au changement du soleil et de la lune (6 h, 21 h), les ombres s'effacent un instant */
static float ombreHeure(void) { float h = heureJeu(), d = fminf(fabsf(h - 6), fabsf(h - 21)); return EC.tourne ? clampf(d * 2.5f, 0, 1) : 1; }
/* 0 le jour, 1 le soir quand tout est allumé ; tard, les vitres au-dessus de 1 − dorment s'éteignent ; au matin, tout s'éteint */
static float allumeHeure(void) {
    float h = heureJeu(), tard = 1 - EC.dorment;
    if (h >= EC.allumage - .5f) return fminf(clampf((h - EC.allumage + .5f) / 1.5f, 0, 1), h > EC.extinction ? 1 - EC.dorment * clampf(h - EC.extinction, 0, 1) : 1);
    return h < 5 ? tard : clampf((7.5f - h) / 2.5f, 0, 1) * tard;
}
static float allumeIci(void) {
    if (C.interieur) return 1;
    float a = C.ambBase.nuit > .5f ? 1 : allumeHeure();                      /* un bois sombre, une grotte : toujours allumé */
    return !strcmp(C.meteo, "orage") ? fmaxf(a, .6f) : a;                     /* sous l'orage, on allume */
}
/* la nuit un peu plus sombre et mauve (les lampes ressortent) ; un intérieur, le soir : une pénombre chaude */
static void ambianceEclairage(Ambiance *a) {
    eclairageCharger(); float n = nuitFacteur(); if (!OPT_LUMIERES || n <= 0) return;
    if (C.interieur) { float k = 1 - EC.intPen * n; V3 t = v3(1, .95f, .88f);
        a->soleilC = v3(a->soleilC.x * k * t.x, a->soleilC.y * k * t.y, a->soleilC.z * k * t.z); a->ciel = v3(a->ciel.x * k * t.x, a->ciel.y * k * t.y, a->ciel.z * k * t.z); a->sol = vmul(a->sol, k); return; }
    float k = 1 - EC.penombre * n;
    a->soleilC = vmul(vlerp(a->soleilC, EC.teinte, .35f * n), k); a->sol = vmul(a->sol, k); a->ciel = vmul(a->ciel, k);
}

/* ---------------------------------------------------------------- les lumières de la carte */
/* seuil : quand elle s'allume (comparé à allumeIci ; < 0 : toujours) ; nx, nz : vers où éclaire une vitre (0, 0 : tout autour) */
typedef struct { V3 p, c; float r, f, seuil, nx, nz; int vacille, grp, n; } Lumiere;
#define MAX_LUM 1400
static Lumiere LUMI[MAX_LUM]; static int NLUM;
static struct { int grp, bat, soir, vacille, prem, eteint; V3 centre, col; float r, f; int aCol; } LN;     /* le décor en cours de construction */
static float lumNoter(M4 m, V3 col, float lum) {
    if (lum < .5f || LN.eteint) return LN.eteint ? 0 : lum;
    V3 p = v3(m.m[12], m.m[13], m.m[14]), ax = m4axes(m); float nx = 0, nz = 0;
    if (LN.bat) {                                    /* une vitre : la face la plus mince dit vers où elle éclaire */
        int fin = ax.x < ax.y * .45f && ax.x < ax.z * .6f ? 0 : ax.z < ax.y * .45f && ax.z < ax.x * .6f ? 2 : -1;
        V3 d = vsub(p, LN.centre);
        if (fin >= 0) { nx = m.m[fin * 4] / ax.x; nz = m.m[fin * 4 + 2] / ax.z; if (fin == 0) nz = m.m[2] / ax.x; else nx = m.m[8] / ax.z; if (nx * d.x + nz * d.z < 0) { nx = -nx; nz = -nz; } }
        else if (d.x * d.x + d.z * d.z > .5f) { float l = sqrtf(d.x * d.x + d.z * d.z); nx = d.x / l; nz = d.z / l; }     /* un œil-de-bœuf, une lanterne de porche */
    }
    int fen = LN.bat && (nx || nz);
    for (int i = LN.prem; i < NLUM; i++) {           /* les carreaux d'une même fenêtre, les champignons d'une case : une seule lumière */
        Lumiere *o = &LUMI[i]; V3 d = vsub(o->p, p); if (LN.bat ? vlen(d) > .62f || o->nx * nx + o->nz * nz < .7f * fen : 0) continue;
        o->p = vlerp(o->p, p, 1.f / (o->n + 1)); o->n++; return o->seuil < 0 ? lum : -o->seuil;
    }
    float seuil = -1;
    if (fen) seuil = .2f + .79f * hachef((int)floorf(p.x * 3), (int)floorf(p.z * 3), 91 + (int)(p.y * 2));
    else if (LN.soir || LN.bat) seuil = .03f + .15f * hachef((int)floorf(p.x), (int)floorf(p.z), 92);
    if (NLUM < MAX_LUM) {
        float cm = fmaxf(col.x, fmaxf(col.y, col.z)); V3 c = LN.aCol ? LN.col : fen && EC.fenCol ? EC.fenC : cm > .01f ? vmul(col, 1 / cm) : v3(1, .9f, .7f);
        LUMI[NLUM++] = (Lumiere){p, c, LN.r > 0 ? LN.r : fen ? EC.fenR : LN.bat ? 5.5f : EC.lampR, (LN.f >= 0 ? LN.f : fen ? .8f : .9f) * (fen ? EC.fenF : EC.lampF), seuil, nx, nz, LN.vacille, LN.grp, 1};
    }
    return seuil < 0 ? lum : -seuil;
}
/* autour de la construction d'un décor (nom), d'un bâtiment (bat = 1, son centre) : grp > 0 = refait plus tard (une façade, maison.h) */
static void lumDebut(const char *nom, V3 centre, int bat, int grp) {
    eclairageCharger(); memset(&LN, 0, sizeof LN); LN.bat = bat; LN.centre = centre; LN.grp = grp; LN.prem = NLUM; LN.f = -1;
    char v[48]; snprintf(v, sizeof v, "%s@lucioles", nom);
    cJSON *d = C.lucioles ? cJSON_GetObjectItem(EC.decors, v) : NULL; if (!d) d = cJSON_GetObjectItem(EC.decors, nom);
    const char *q = jstr(d, "quand", ""), *col = jstr(d, "couleur", "");
    LN.r = clampf((float)jnum(d, "rayon", 0), 0, 14); LN.f = d ? clampf((float)jnum(d, "force", .9), 0, 3) : -1; LN.vacille = cJSON_IsTrue(cJSON_GetObjectItem(d, "vacille"));
    LN.soir = !C.interieur && (!strcmp(q, "soir") || (!q[0] && (strstr(nom, "lamp") || strstr(nom, "lantern") || strstr(nom, "guirlande"))));
    LN.eteint = !strcmp(q, "jamais"); if (col[0] == '#') { LN.aCol = 1; LN.col = couleurHex(col); }
    LUMN = lumNoter;
}
/* les lumières posées à chaque image (les meubles du joueur, maison.h) : dessinées à l'image suivante, comme les ombres de ce qui bouge */
static Lumiere LUMP[80]; static int NLUMP;
static void lumPosee(Lumiere l) { if (NLUMP < 80) LUMP[NLUMP++] = l; }
static void lumFin(void) { LUMN = NULL; }
static void lumOublier(int grp) { int k = 0; for (int i = 0; i < NLUM; i++) if (LUMI[i].grp != grp) LUMI[k++] = LUMI[i]; NLUM = k; }

/* ---------------------------------------------------------------- les lucioles : autour du joueur, les soirs sans pluie */
#define LUC_T 20.f
static int lucNombre(void) {
    if (C.lucioles) return EC.lucForet;
    if (C.interieur || nuitFacteur() < .3f || !strcmp(C.ambNom, "grotte") || !strcmp(C.ambNom, "abysses") || !strcmp(C.ambNom, "neige") || (C.meteo[0] && strcmp(C.meteo, "petales"))) return 0;
    return EC.luc;
}
/* la luciole i : sa place, son éclat (0 à 1) ; 0 si elle est cachée (sur un toit, un chemin de pierre…) */
static int lucPlace(int i, V3 ou, V3 *p, float *a) {
    float bx = hachef(i, 1, 2) * LUC_T, bz = hachef(i, 3, 4) * LUC_T, t = TEMPS * (.3f + hachef(i, 5, 6) * .4f);
    bx += roundf((ou.x - bx) / LUC_T) * LUC_T; bz += roundf((ou.z - bz) / LUC_T) * LUC_T;     /* le même semis se répète sur la carte */
    float x = bx + sinf(t + i) * 1.2f, z = bz + cosf(t * .8f + i) * 1.2f; int cx = (int)floorf(bx), cz = (int)floorf(bz);
    if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.haut[cz][cx] > 30) return 0;
    if (!C.lucioles && !solEau(C.sol[cz][cx]) && !strchr(".,fhoMOk", C.sol[cz][cx])) return 0;
    float bord = LUC_T / 2 - fmaxf(fabsf(bx - ou.x), fabsf(bz - ou.z));                          /* elle s'éteint avant de changer de place */
    *p = v3(x, hauteurSol(bx, bz) + .6f + sinf(t * 1.7f + i) * .35f + hachef(i, 7, 8) * .9f, z);
    *a = (.35f + .65f * (.5f + .5f * sinf(TEMPS * 2.2f + i * 1.7f))) * clampf(bord / 2, 0, 1) * (C.lucioles ? 1 : nuitFacteur());
    return *a > .02f;
}

/* ---------------------------------------------------------------- le dessin des cartes d'ombre et de lumière */
static const char *VSO = "attribute vec3 aP; attribute vec4 aJ; attribute vec4 aW; uniform mat4 uVP; uniform mat4 uM; uniform vec4 uOs[96]; uniform float uPeau; varying float vZ;\n"
    "mat4 os(float j){ int i = int(j + 0.5) * 3; vec4 a = uOs[i]; vec4 b = uOs[i+1]; vec4 c = uOs[i+2]; return mat4(a.x,b.x,c.x,0.0, a.y,b.y,c.y,0.0, a.z,b.z,c.z,0.0, a.w,b.w,c.w,1.0); }\n"
    "void main(){ vec4 q = vec4(aP, 1.0); if (uPeau > 0.5) { float t = aW.x + aW.y + aW.z + aW.w; if (t > 0.01) q = (aW.x*os(aJ.x) + aW.y*os(aJ.y) + aW.z*os(aJ.z) + aW.w*os(aJ.w)) * q / t; }\n"
    "  gl_Position = uVP * uM * q; vZ = gl_Position.z * 0.5 + 0.5; }\n";
static const char *FSO = "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\nvarying float vZ;\n"
    "void main(){ vec4 e = fract(clamp(vZ, 0.0, 0.9999) * vec4(1.0, 255.0, 65025.0, 16581375.0)); gl_FragColor = e - e.yzww * vec4(1.0/255.0, 1.0/255.0, 1.0/255.0, 0.0); }\n";
static const char *VSL = "attribute vec2 aP; attribute vec2 aT; attribute vec4 aC; varying vec2 vT; varying vec4 vC; void main(){ vT = aT; vC = aC; gl_Position = vec4(aP, 0.0, 1.0); }\n";
static const char *FSL = "precision mediump float; varying vec2 vT; varying vec4 vC; void main(){ float k = max(1.0 - dot(vT, vT), 0.0); gl_FragColor = vec4(vC.rgb * k * k * 0.5, 1.0); }\n";
#define OMB_N 1024
#define OMB_P 512
#define OMB_DEMI 26.f                 /* la carte d'ombre du décor : 52 m */
#define LUM_N 512
#define LUM_T 44.f                    /* la carte des lumières : 44 m */
static struct { GLuint po, pl, fbO, fbL, texO, texL, prof, vbo; GLint vp, m, os, peau; int pret; char cle[120]; M4 vue; V3 dir; float vx, vy; int refaits; } EG;
static int fboTexture(GLuint *fb, GLuint *tex, int l, int h, GLint filtre) {
    glGenTextures(1, tex); glBindTexture(GL_TEXTURE_2D, *tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, l, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filtre); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filtre);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, fb); glBindFramebuffer(GL_FRAMEBUFFER, *fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *tex, 0);
    return 1;
}
static void eclairageInit(void) {
    GLint avant = 0; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &avant); EG.pret = 1;
    EG.po = programme(VSO, FSO, 0); EG.pl = programme(VSL, FSL, 1);
    EG.vp = glGetUniformLocation(EG.po, "uVP"); EG.m = glGetUniformLocation(EG.po, "uM"); EG.os = glGetUniformLocation(EG.po, "uOs"); EG.peau = glGetUniformLocation(EG.po, "uPeau");
    glGenBuffers(1, &EG.vbo);
    fboTexture(&EG.fbO, &EG.texO, OMB_N + OMB_P, OMB_N, GL_NEAREST);
    glGenRenderbuffers(1, &EG.prof); glBindRenderbuffer(GL_RENDERBUFFER, EG.prof); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, OMB_N + OMB_P, OMB_N);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, EG.prof);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { SDL_Log("ombres : cette console ne sait pas les dessiner, ombres rondes"); EG.pret = 2; }
    fboTexture(&EG.fbL, &EG.texL, LUM_N, LUM_N, GL_LINEAR);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { SDL_Log("lumières : cette console ne sait pas les dessiner"); EG.pret = 2; }
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)avant); glBindTexture(GL_TEXTURE_2D, 0);
}
static void ombreMesh(GLuint vbo, GLuint ibo, int n, const M4 *m, const float *os, int nos) {
    int pas = os ? VFOS : VF;
    glUniformMatrix4fv(EG.m, 1, GL_FALSE, m->m); glUniform1f(EG.peau, os ? 1 : 0);
    if (os) glUniform4fv(EG.os, nos * 3, os);
    glBindBuffer(GL_ARRAY_BUFFER, vbo); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, pas * 4, (void *)0);
    if (os) { glEnableVertexAttribArray(3); glEnableVertexAttribArray(4);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)52); glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)68); }
    dessinerTriangles(ibo, n); STATS.ombreA++; STATS.ombreT += n / 3;
    if (os) { glDisableVertexAttribArray(3); glDisableVertexAttribArray(4); }
}
/* la vue du soleil : un repère fixe (droite, haut, vers le soleil), centré en (cx, cy) de ce repère, de demi-largeur d */
static M4 ombreVue(V3 dir, float cx, float cy, float d) {
    V3 x = vnorm(vcross(v3(0, 1, 0), dir)), y = vcross(dir, x); M4 m = m4id();
    V3 l[3] = {vmul(x, 1 / d), vmul(y, 1 / d), vmul(dir, -1.f / 60)};
    for (int i = 0; i < 3; i++) { m.m[i] = l[i].x; m.m[4 + i] = l[i].y; m.m[8 + i] = l[i].z; }
    m.m[12] = -cx / d; m.m[13] = -cy / d; return m;
}
/* les ombres de la scène, autour de ou ; arene = 1 : le combat (pas de carte derrière) */
static void ombresPreparer(V3 ou, V3 dir, float force, int arene) {
    int persos = OPT_OMBRES >= 2 || arene, decor = !arene;
    V3 x = vnorm(vcross(v3(0, 1, 0), dir)), y = vcross(dir, x);
    glBindFramebuffer(GL_FRAMEBUFFER, EG.fbO); glUseProgram(EG.po);
    glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LESS); glDisable(GL_CULL_FACE);
    for (int i = 0; i < 8; i++) glDisableVertexAttribArray(i);
    glClearColor(1, 1, 1, 1);
    V3 g = v3(roundf(ou.x / 5) * 5, 0, roundf(ou.z / 5) * 5);          /* le décor est redessiné tous les 5 m, pas à chaque pas */
    char cle[120]; snprintf(cle, sizeof cle, "%s|%d|%d|%.3f|%.3f|%d|%d|%d", arene ? "combat" : C.id, (int)g.x, (int)g.z, dir.x, dir.y, C.nblocs, C.nblocs ? (int)C.blocs[0].m.vbo : 0, arene ? 0 : (int)EG.refaits);
    if (strcmp(cle, EG.cle)) {
        snprintf(EG.cle, sizeof EG.cle, "%s", cle); EG.dir = dir;
        EG.vx = vdot(g, x); EG.vy = vdot(g, y); EG.vue = ombreVue(dir, EG.vx, EG.vy, OMB_DEMI);
        glViewport(0, 0, OMB_N, OMB_N); glEnable(GL_SCISSOR_TEST); glScissor(0, 0, OMB_N, OMB_N); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUniformMatrix4fv(EG.vp, 1, GL_FALSE, EG.vue.m); M4 id = m4id();
        if (decor) {
            for (int i = 0; i < C.nblocs; i++) { Bloc *b = &C.blocs[i]; V3 c = vmul(vadd(b->mn, b->mx), .5f), q = m4point(EG.vue, c); float r = vlen(vsub(b->mx, b->mn)) / 2 / OMB_DEMI;
                if (fabsf(q.x) < 1 + r && fabsf(q.y) < 1 + r) ombreMesh(b->m.vbo, 0, b->m.n, &id, NULL, 0); }
            for (int k = 0; k < C.nfac; k++) if (C.fac[k].m.vbo) ombreMesh(C.fac[k].m.vbo, 0, C.fac[k].m.n, &id, NULL, 0);
        }
    }
    /* ce qui bouge : au pixel près, dans le même repère (rendu.h : uOmbreD) */
    float pas = 2 * OMB_R / OMB_P, px = roundf(vdot(ou, x) / pas) * pas, py = roundf(vdot(ou, y) / pas) * pas;
    glEnable(GL_SCISSOR_TEST); glScissor(OMB_N, 0, OMB_P, OMB_P); glViewport(OMB_N, 0, OMB_P, OMB_P);
    if (persos) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        M4 v = ombreVue(dir, px, py, OMB_R); glUniformMatrix4fv(EG.vp, 1, GL_FALSE, v.m);
        for (int i = 0; i < NOMBN; i++) if (OMBN[i].n) ombreMesh(OMBN[i].vbo, OMBN[i].ibo, OMBN[i].n, &OMBN[i].m, OMBN[i].nos ? OMBOS + OMBN[i].os : NULL, OMBN[i].nos);
    }
    glDisable(GL_SCISSOR_TEST); glEnable(GL_CULL_FACE);
    /* z de 0 à 1, un peu rapproché du soleil : une face éclairée ne se fait pas d'ombre à elle-même */
    M4 s = EG.vue; for (int c = 0; c < 4; c++) s.m[c * 4 + 2] *= .5f; s.m[14] += .5f - .0006f;
    ECL.m = s; ECL.decor = decor; ECL.persos = persos; ECL.force = force;
    ECL.dk = OMB_DEMI / OMB_R; ECL.dx = (EG.vx - px) / OMB_R; ECL.dy = (EG.vy - py) / OMB_R; ECL.texO = EG.texO;
    OMB_C = ou; OMB_FIXE = arene;
}
/* un rond de lumière dans la carte des lumières (vue de dessus) */
#define LUMV_MAX (260 * 6 * 8)
static float LUMV[LUMV_MAX]; static int NLUMV;
static void lumRond(V3 p, V3 c, float r, float f, float nx, float nz) {
    if (NLUMV + 48 > LUMV_MAX || f <= .004f) return;
    float px = p.x, pz = p.z, rl = r, rt = r;
    if (nx || nz) { rl = r * 1.05f; rt = r * .82f; px += nx * r * .5f; pz += nz * r * .5f; } else { nx = 1; nz = 0; }     /* une vitre : une flaque devant elle */
    float a = (px - ECL.lx) / LUM_T * 2 - 1, b = (pz - ECL.lz) / LUM_T * 2 - 1, k = 2 / LUM_T;
    static const float T[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (int i = 0; i < 6; i++) { float u = T[i][0], v = T[i][1], *d = LUMV + NLUMV; NLUMV += 8;
        d[0] = a + (nx * rl * u - nz * rt * v) * k; d[1] = b + (nz * rl * u + nx * rt * v) * k; d[2] = u; d[3] = v; d[4] = c.x * f; d[5] = c.y * f; d[6] = c.z * f; d[7] = 1; }
}
static float lumVacille(int i, int oui) { return oui ? .88f + .08f * sinf(TEMPS * 8.3f + i * 2.1f) + .06f * sinf(TEMPS * 13.7f + i) : 1; }
static float lumAllumee(const Lumiere *l, float al) { return l->seuil < 0 ? 1 : clampf((al - l->seuil + .04f) / .08f, 0, 1); }
static float lumHabitant(const Habitant *h) { return h->sorte == HB_LUMIERE && !h->cache ? 1 : 0; }
static V3 LUM_SUIV; static float LUM_SUIVF; static V3 LUM_SUIVC;      /* l'Animone qui suit et qui éclaire (monde.h) */
static void lumieresPreparer(V3 ou) {
    float n = C.interieur ? fmaxf(EC.intJour, nuitFacteur()) * EC.intF : fmaxf(C.amb.nuit, allumeIci() * .3f); if (n < .01f) return;
    float pas = LUM_T / LUM_N, al = allumeIci(); NLUMV = 0;
    ECL.lx = floorf((ou.x - LUM_T / 2) / pas) * pas; ECL.lz = floorf((ou.z - LUM_T / 2) / pas) * pas; ECL.lk = 1 / LUM_T; ECL.ly = ou.y;
    #define PRES(p, r) (fabsf((p).x - ou.x) < LUM_T / 2 + (r) && fabsf((p).z - ou.z) < LUM_T / 2 + (r))
    for (int i = 0; i < NLUM; i++) { Lumiere *l = &LUMI[i]; if (!PRES(l->p, l->r)) continue;
        lumRond(l->p, l->c, l->r, l->f * lumAllumee(l, al) * lumVacille(i, l->vacille), l->nx, l->nz); }
    for (int i = 0; i < NLUMP; i++) if (PRES(LUMP[i].p, LUMP[i].r)) lumRond(LUMP[i].p, LUMP[i].c, LUMP[i].r, LUMP[i].f * lumVacille(i, LUMP[i].vacille), 0, 0);
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; float r = h->rayon / 45; if (!lumHabitant(h) || !PRES(v3(h->x, 0, h->z), r)) continue;
        lumRond(v3(h->x, 0, h->z), h->lum, r, .95f * EC.lampF * lumVacille(i, h->vacille), 0, 0); }
    if (LUM_SUIVF > 0) lumRond(LUM_SUIV, LUM_SUIVC, EC.suivR, LUM_SUIVF, 0, 0);
    V3 p; float a; for (int i = 0, m = lucNombre(); i < m; i++) if (lucPlace(i, ou, &p, &a)) lumRond(p, EC.lucC, 1.3f, a * EC.lucF, 0, 0);
    #undef PRES
    if (!NLUMV) return;
    glBindFramebuffer(GL_FRAMEBUFFER, EG.fbL); glViewport(0, 0, LUM_N, LUM_N); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); glUseProgram(EG.pl);
    for (int i = 0; i < 8; i++) glDisableVertexAttribArray(i);
    glBindBuffer(GL_ARRAY_BUFFER, EG.vbo); glBufferData(GL_ARRAY_BUFFER, sizeof(float) * NLUMV, LUMV, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 32, (void *)0); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 32, (void *)8); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 32, (void *)16);
    glDrawArrays(GL_TRIANGLES, 0, NLUMV / 8); STATS.ombreA++; STATS.ombreT += NLUMV / 24;
    glDisable(GL_BLEND); glEnable(GL_CULL_FACE); glEnable(GL_DEPTH_TEST);
    ECL.lum = n * C.lumieres; ECL.texL = EG.texL;
}
/* à appeler juste avant ciel() puis scene3D : ou = le joueur ; arene = 1 pour un combat (les ombres des combattants seulement) */
static void eclairagePreparer(V3 ou, V3 dir, int arene) {
    eclairageCharger(); if (!EG.pret) eclairageInit();
    ECL.allume = arene ? 1 : allumeIci();
    if (EG.pret == 2) return;
    int grotte = !strcmp(C.ambNom, "grotte") || !strcmp(C.ambNom, "abysses") || C.sombre;
    float f = (C.interieur ? EC.ombreInt : lerpf(EC.ombre, EC.ombreNuit, nuitFacteur()) * ombreHeure()) * C.ombres;
    if (!strcmp(C.meteo, "pluie") || !strcmp(C.meteo, "orage") || !strcmp(C.meteo, "brume")) f *= .45f;      /* un ciel couvert : des ombres légères */
    GLint avant = 0; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &avant);
    if (C.interieur) dir = vnorm(v3(-.3f, 1, .25f));                      /* dedans : la lumière du plafond */
    if (OPT_OMBRES && !grotte && f > .02f) ombresPreparer(ou, dir, f, arene);
    if (OPT_LUMIERES && !arene) lumieresPreparer(ou);
    NOMBN = NOMBOS = NLUMP = 0;                                                    /* on retient les dessins de cette image-ci */
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)avant); glViewport(0, 0, ECR_L, ECR_H);
    glClearColor(.5f, .7f, .9f, 1); glUseProgram(P3);
}
/* les halos (un voile doux autour de chaque lampe) et les lucioles : tout dans un seul dessin, après la scène */
static void haloPoser(Constr *c, V3 p, float r, V3 col, float f) {
    V3 v = vsub(CAM, p); float d = vlen(v); if (d < .3f || d > 34 || f < .01f) return;
    f *= clampf((34 - d) / 12, 0, 1); v = vmul(v, 1 / d); p = vadd(p, vmul(v, fminf(.22f, d * .3f)));
    V3 x = vnorm(vcross(v3(0, 1, 0), v)), y = vcross(v, x); enum { S = 10 };
    for (int i = 0; i < S; i++) { float a = 2 * PI * i / S, b = 2 * PI * (i + 1) / S;
        cPoint(c, p, v, vmul(col, f), 0); cPoint(c, vadd(p, vadd(vmul(x, cosf(a) * r), vmul(y, sinf(a) * r))), v, v3(0, 0, 0), 0); cPoint(c, vadd(p, vadd(vmul(x, cosf(b) * r), vmul(y, sinf(b) * r))), v, v3(0, 0, 0), 0); }
}
static void halosDessiner(V3 ou) {
    static Constr c; static Mesh m; c.n = 0; float t0 = CTEX; CTEX = -1; CU = CV = 0;
    float al = allumeIci(), n = C.interieur ? fmaxf(EC.intJour, nuitFacteur()) : fmaxf(C.amb.nuit, al * .3f);
    if (OPT_LUMIERES && EC.halo > 0) for (int i = 0; i < NLUM; i++) { Lumiere *l = &LUMI[i]; if (l->nx || l->nz || fabsf(l->p.x - ou.x) > 24 || fabsf(l->p.z - ou.z) > 24) continue;
        haloPoser(&c, l->p, .22f + l->r * .13f, l->c, .34f * fminf(l->f, 1.3f) * n * EC.halo * lumAllumee(l, al) * lumVacille(i, l->vacille)); }
    if (OPT_LUMIERES) for (int i = 0; i < NLUMP; i++) haloPoser(&c, LUMP[i].p, .22f + LUMP[i].r * .13f, LUMP[i].c, .34f * fminf(LUMP[i].f, 1.3f) * n * EC.halo * lumVacille(i, LUMP[i].vacille));
    if (OPT_LUMIERES) for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (lumHabitant(h)) haloPoser(&c, v3(h->x, hauteurSol(h->x, h->z) + 1.4f, h->z), .3f + h->rayon / 330, h->lum, .4f * n * EC.halo * lumVacille(i, h->vacille)); }
    V3 p; float a; for (int i = 0, k = lucNombre(); i < k; i++) if (lucPlace(i, ou, &p, &a)) { haloPoser(&c, p, .26f, EC.lucC, .5f * a); haloPoser(&c, p, .06f, v3(1, 1, .8f), a * 1.6f); }
    CTEX = t0; if (!c.n) return;
    if (!m.vbo) glGenBuffers(1, &m.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo); glBufferData(GL_ARRAY_BUFFER, sizeof(float) * VF * c.n, c.v, GL_STREAM_DRAW); m.n = c.n;
    glUseProgram(P3); glUniform1f(U3.brut, 1); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE);
    dessiner(&m, m4id(), 1, 1, 1, 1);
    glEnable(GL_CULL_FACE); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glUniform1f(U3.brut, 0);
}
