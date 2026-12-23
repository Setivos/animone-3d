/* nature.h — la nature qui vit autour du joueur (demande de steve, 2026-12-22 : idées 1, 2, 9, 10 et 11 ; style « cosy, chibi ») :
     - le vent dans l'herbe et les feuillages, qui s'écartent quand quelqu'un passe (VS3D de rendu.h : la souplesse d'un sommet est
       rangée avec « lumineux » ; natureSouple la donne d'après le nom du décor), et des touffes d'herbe sur les pelouses ;
     - l'eau : son programme à elle (vagues, reflets du ciel ou vrai reflet du décor, filet de lumière, écume au bord, ronds), et les
       flaques des chemins sous la pluie ;
     - les traces de pas dans la neige, le sable et la boue ; les gouttes et petites poussières ;
     - les nuages, leur ombre au sol, des collines à l'horizon, le brouillard.
   Les réglages : contenu/nature3d.json (atelier → Nature) ; les images : contenu/textures (admin → Textures).
   Les oiseaux, papillons et poissons, et ce qui dépend du joueur : vie_nature.h.
   Dans les Options du jeu : NAT_VENT (herbe et feuillages qui bougent), NAT_QUAL (détails), NAT_BRUME (brouillard au loin). */
#pragma once
enum { NQ_AUTO, NQ_HAUTE, NQ_MOYENNE, NQ_LEGERE };
enum { NB_NORMAL, NB_LEGER, NB_PROCHE, NB_AUCUN };
static int NAT_VENT = 1, NAT_QUAL = NQ_AUTO, NAT_BRUME = NB_NORMAL;
static int NAT_AUTO = NQ_HAUTE;          /* « Automatique » : le niveau du moment (natureQualiteMaj le baisse si la console peine) */
static int natureQualite(void) { return NAT_QUAL == NQ_AUTO ? NAT_AUTO : NAT_QUAL; }
#define EAU_Y -.12f                       /* la surface de l'eau */
#define NRONDS 8

/* un hasard à part : ne pas toucher à rand(), dont dépendent les combats et les scénarios de test */
static unsigned NAT_R = 1234567u;
static float natAlea(void) { NAT_R = NAT_R * 1664525u + 1013904223u; return (float)(NAT_R >> 8) / 16777216.f; }

/* ---------------------------------------------------------------- les réglages (nature3d.json) */
static cJSON *NATJ; static int NATJ_GEN = -1;
static cJSON *natJ(const char *partie) {
    if (NATJ_GEN != contenuGen) { NATJ_GEN = contenuGen; cJSON_Delete(NATJ); NATJ = lireJSON("nature3d.json"); }     /* relu quand le NAS a changé quelque chose */
    return cJSON_GetObjectItem(NATJ, partie);
}
static float natN(const char *partie, const char *cle, float def) { return (float)jnum(natJ(partie), cle, def); }
static int natOui(const char *partie, const char *cle) { return !cJSON_IsFalse(cJSON_GetObjectItem(natJ(partie), cle)); }
static int natTuile(const char *partie, const char *cle, const char *def) { return texTuile(jstr(natJ(partie), cle, def)); }
static int natureDehors(void) { return !C.interieur && !C.sombre && strcmp(C.ambNom, "grotte") && strcmp(C.ambNom, "abysses"); }

/* ---------------------------------------------------------------- le vent */
/* la souplesse d'un décor (0 à 1) : « souple » de sa fiche (admin → Décors), sinon celle de son nom dans nature3d.json (le plus long début qui va) */
static float natureSouple(const char *nom, int x, int y) {
    if (C.interieur) return 0;
    cJSON *v = cJSON_GetObjectItem(decorJSONIci(nom, x, y), "souple");
    if (cJSON_IsNumber(v)) return clampf((float)v->valuedouble, 0, 1);
    cJSON *o; float s = 0; size_t mieux = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(natJ("vent"), "souples")) { size_t l = strlen(o->string);
        if (l > mieux && cJSON_IsNumber(o) && !strncmp(nom, o->string, l)) { mieux = l; s = (float)o->valuedouble; } }
    return clampf(s, 0, 1);
}
/* range la souplesse s (0 à 1) d'un sommet avec son « lumineux » */
static void natureSommet(float *d, float s) { if (d[9] < 0) return;     /* (négatif : une vitre qui s'allume le soir, eclairage.h) */
    float lum = d[9] - 2 * floorf(d[9] / 2); d[9] = (lum > 1 ? 1 : lum) + 2 * floorf(clampf(s, 0, 1) * 50 + .5f); }
/* un décor qu'on vient de construire (les sommets depuis v0) : son pied ne bouge pas, son sommet ondule */
static void natureAssouplir(Constr *c, int v0, float sol, float souple, float x, float z) {
    if (souple <= 0) return;
    float feu = (float)texTuile("feuilles"), h = .05f; for (int i = v0; i < c->n; i++) h = fmaxf(h, c->v[(size_t)i * VF + 1] - sol);
    for (int i = v0; i < c->n; i++) { float *d = c->v + (size_t)i * VF; 
        float u = clampf((d[1] - sol) / h, 0, 1); natureSommet(d, souple * powf(u, 1.5f));
        if (feu >= 0 && d[12] == feu) {      /* un feuillage : éclairé comme une grosse boule douce, pas facette par facette */
            V3 r = vnorm(v3(d[0] - x, (d[1] - sol - h * .55f) * 1.1f, d[2] - z)), n = vnorm(vlerp(v3(d[3], d[4], d[5]), r, .8f)); d[3] = n.x; d[4] = n.y; d[5] = n.z; }
        else if (souple > .85f && d[12] < 0) for (int k = 6; k < 9; k++) d[k] = fminf(1, d[k] * (.86f + .42f * u)); }      /* les hautes herbes : plus claires en haut */
}
static float natureVentForce(void) {
    const char *m = C.meteo; float k = !strcmp(m, "orage") ? 1.8f : !strcmp(m, "vent") ? 1.6f : !strcmp(m, "pluie") ? 1.2f : !strcmp(m, "neige") ? .6f : !strcmp(m, "brume") ? .4f : 1;
    return natureDehors() ? k * natN("vent", "force", 1) * C.vent : .15f;
}

/* ---------------------------------------------------------------- les sols : une texture douce, teintée par la couleur du sol */
static float natureSolTexture(char s, float *rep) {
    cJSON *o; *rep = .5f;
    if (!C.interieur) cJSON_ArrayForEach(o, natJ("sols")) if (strchr(jstr(o, "sols", ""), s)) { *rep = (float)jnum(o, "rep", .5); return (float)texTuile(o->string); }
    return -1;
}
/* un carré du sol (a, b, d, e : les coins, u et v en mètres) */
static void natureSolCarre(Constr *c, float x, float y, float h, V3 col, char s) {
    float r, t = natureSolTexture(s, &r); V3 n = v3(0, 1, 0);
    float X[6] = {x, x + 1, x + 1, x, x + 1, x}, Z[6] = {y + 1, y + 1, y, y + 1, y, y};
    /* la texture couvre 1 / rep mètres : u, v restent petits (précision des mobiles) */
    float pas = 1 / fmaxf(r, .05f), u0 = fmodf(x, pas) * r, w0 = fmodf(y, pas) * r;
    for (int i = 0; i < 6; i++) cPointT(c, v3(X[i], h, Z[i]), n, col, 0, u0 + (X[i] - x) * r, w0 + (Z[i] - y) * r, t);
}

/* ---------------------------------------------------------------- les touffes d'herbe des pelouses (dessinées à part : on peut les enlever) */
static void natureTouffes(Constr *c, int x, int y, const char *type, V3 col) {
    cJSON *h = natJ("herbe"); if (C.interieur || cJSON_IsFalse(cJSON_GetObjectItem(h, "actif")) || !h) return;
    if (saisonNeigeAu(x, y)) return;      /* sous la neige de l'hiver */
    if (!strchr(jstr(h, "sols", ".,hfok"), C.sol[y][x]) || C.bloque[y][x] || C.herbe[y][x] || (type[0] && strncmp(type, "fleurs", 6))) return;
    float dens = (float)jnum(h, "densite", .55), H = (float)jnum(h, "hauteur", .26), L = (float)jnum(h, "largeur", .6), t = (float)texTuile(jstr(h, "texture", "touffe"));
    if (t < 0) return;
    /* des plaques d'herbe plus fournies que d'autres, plutôt qu'un semis régulier */
    float plaque = .5f + .5f * sinf(x * .8f + 1.7f * sinf(y * .45f)) * cosf(y * .7f + sinf(x * .3f));
    for (int k = 0; k < 3; k++) {
        if (hachef(x, y, 200 + k) > dens * (.35f + plaque)) continue;
        float px = x + .5f + (hachef(x, y, 210 + k) - .5f) * .8f, pz = y + .5f + (hachef(x, y, 220 + k) - .5f) * .8f, a = hachef(x, y, 230 + k) * PI, e = .7f + hachef(x, y, 240 + k) * .5f, sol = hauteurNiv(C.niv[y][x]) - .01f;
        for (int q = 0; q < 2; q++) {
            float ca = cosf(a + q * PI / 2) * L * e / 2, sa = sinf(a + q * PI / 2) * L * e / 2, hh = H * e; V3 n = v3(0, 1, 0), bas = vmul(col, 1.02f), haut = vmul(col, 1.16f);
            int n0 = c->n;
            cPointT(c, v3(px - ca, sol, pz - sa), n, bas, 0, .004f, .996f, t); cPointT(c, v3(px + ca, sol, pz + sa), n, bas, 0, .996f, .996f, t); cPointT(c, v3(px + ca, sol + hh, pz + sa), n, haut, 0, .996f, .004f, t);
            cPointT(c, v3(px - ca, sol, pz - sa), n, bas, 0, .004f, .996f, t); cPointT(c, v3(px + ca, sol + hh, pz + sa), n, haut, 0, .996f, .004f, t); cPointT(c, v3(px - ca, sol + hh, pz - sa), n, haut, 0, .004f, .004f, t);
            natureSommet(c->v + (size_t)(n0 + 2) * VF, .8f); natureSommet(c->v + (size_t)(n0 + 4) * VF, .8f); natureSommet(c->v + (size_t)(n0 + 5) * VF, .8f);
        }
    }
}
static float natureTouffesLoin(void) { int q = natureQualite(); return q == NQ_HAUTE ? 24 : q == NQ_MOYENNE ? 15 : 0; }
static struct { GLuint fbo, tex, prof; int l, h, pret, tri; } MIROIR;     /* pret : le reflet de cette image est dessiné ; tri : ses triangles à l'image d'avant */
static int TOUF_BUDGET = 142000;       /* triangles : au-dessus, les touffes les plus loin ne sont pas dessinées (150 000 au plus par image) */
static int MIR_BUDGET = 132000;          /* triangles : l'image et son reflet (vie_nature.h) ne dépassent pas ça (jeux3d.h baisse les deux pendant ses jeux) */
static void natureTouffesDessiner(void) {
    static int avant; int place = TOUF_BUDGET - (STATS_IMAGE.triangles - avant - MIROIR.tri), debut = STATS.triangles; avant = 0;
    float loin = natureTouffesLoin(); if (loin <= 0 || !C.nbrins) return;
    glUseProgram(P3); glUniform4f(U3.brins, CAM.x, 0, CAM.z, loin); glDisable(GL_CULL_FACE);
    for (int i = 0; i < C.nbrins; i++) { Bloc *b = &C.brins[i];
        float dx = fmaxf(fmaxf(b->mn.x - CAM.x, CAM.x - b->mx.x), 0), dz = fmaxf(fmaxf(b->mn.z - CAM.z, CAM.z - b->mx.z), 0);
        if (dx * dx + dz * dz < loin * loin && b->m.n / 3 <= place && boiteVisible(b->mn, b->mx)) { place -= b->m.n / 3; dessinerM(&b->m, m4id()); } }
    avant = STATS.triangles - debut; glEnable(GL_CULL_FACE); glUniform4f(U3.brins, 0, 0, 0, 0);
}

/* ---------------------------------------------------------------- l'eau */
static const char *VS_EAU =
    "attribute vec3 aP; attribute vec4 aC; attribute vec3 aU; uniform mat4 uVP; uniform vec2 uT;\n"
    "varying vec3 vC; varying vec3 vW; varying float vD;\n"
    "float onde(vec2 p){ return sin(p.x*0.9 + uT.x*1.3)*0.016 + sin(p.y*1.1 + uT.x*1.05)*0.016 + sin((p.x + p.y)*0.6 - uT.x*0.8)*0.014; }\n"
    /* un bord coupé en deux reste sur la ligne de la grande case voisine (pas de fente) */
    "void main(){ vec3 w = aP; vec2 a = floor(w.xz + 0.01), b = ceil(w.xz - 0.01);\n"
    "  w.y += uT.y * 0.25 * (onde(a) + onde(b) + onde(vec2(a.x, b.y)) + onde(vec2(b.x, a.y)));\n"
    "  vC = aC.rgb; vD = aU.x; vW = w; gl_Position = uVP * vec4(w, 1.0); }\n";
static const char *FS_EAU =
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
    "varying vec3 vC; varying vec3 vW; varying float vD; uniform sampler2D uAtlas; uniform sampler2D uMiroir;\n"
    "uniform vec2 uT; uniform vec4 uEcran; uniform vec4 uReg; uniform vec3 uCam; uniform vec3 uSoleil; uniform vec3 uSoleilC; uniform vec3 uCiel; uniform vec3 uCielH;\n"
    "uniform vec3 uBrume; uniform vec2 uBrumeD; uniform vec4 uRonds[8]; uniform float uOpac; uniform float uFond;\n"     /* uEcran : 1 / taille, vrai reflet, case de la texture ; uReg : écume, reflets, brillance, nuit */
    "float motif(vec2 p){ vec2 o = vec2(mod(uEcran.w, 16.0), floor(uEcran.w/16.0))*128.0; return texture2D(uAtlas, (o + 0.5 + fract(p)*127.0)/2048.0).r; }\n"
    "void main(){ vec2 p = vW.xz; float t = uT.x;\n"
    "  vec2 g = vec2(sin(p.y*1.3 + t*0.9), sin(p.x*1.1 - t*0.7))*0.12;\n"
    "  float a = motif(p*0.30 + g + vec2(t*0.018, t*0.012)), b = motif(vec2(p.y, -p.x)*0.23 - g + vec2(-t*0.014, t*0.017));\n"
    "  vec3 n = vec3(sin(p.x*2.1 + t*1.4 + g.y*9.0)*0.05 + (a - 0.5)*0.05, 1.0, sin(p.y*2.4 - t*1.2 + g.x*9.0)*0.05 + (b - 0.5)*0.05); float rond = 0.0;\n"
    "  for (int i = 0; i < 8; i++) { if (uRonds[i].w > 0.0) { vec2 d = p - uRonds[i].xy; float l = length(d), u = uRonds[i].z, r = 0.08 + u*0.75*uRonds[i].w;\n"     /* les ronds : x, z, âge, force */
    "    float k = (1.0 - smoothstep(0.02, 0.07, abs(l - r)) + 0.6*(1.0 - smoothstep(0.015, 0.05, abs(l - r*0.55))))*(1.0 - u); rond += k; n.xz += d/(l + 0.01)*k*0.25; } }\n"
    "  n = normalize(n); vec3 v = normalize(uCam - vW); vec3 jour = uSoleilC*0.72 + uCiel*0.38;\n"
    "  vec3 base = mix(vC*1.12 + 0.07, vC, smoothstep(0.0, 0.9, vD))*jour;\n"
    "  float f = 1.0 - max(v.y, 0.0); f = 0.10 + 0.72*f*f*f;\n"
    "  vec3 r = mix(uBrume, uCielH, clamp(v.y*1.15, 0.0, 1.0));\n"
    "  if (uEcran.z > 0.5) r = texture2D(uMiroir, gl_FragCoord.xy*uEcran.xy + n.xz*0.10).rgb;\n"
    "  vec3 col = mix(base, r, clamp((f + (uEcran.z > 0.5 ? 0.16 : 0.0))*uReg.y, 0.0, 0.9));\n"
    "  float filet = smoothstep(0.60, 0.86, a*b*1.45); col += filet*0.26*uReg.z*jour*(0.55 + 0.45*vD);\n"
    "  float eclat = pow(max(dot(reflect(-v, n), uSoleil), 0.0), 60.0); col += smoothstep(0.35, 0.6, eclat)*0.5*uReg.z*uSoleilC*(1.0 - uReg.w*0.6);\n"
    "  float e = vD + (a - 0.4)*0.10 + sin(t*1.25 + p.x*0.8 + p.y*0.6)*0.05;\n"
    "  float mousse = (1.0 - smoothstep(0.10, 0.15, e)) + 0.5*(smoothstep(0.24, 0.27, e) - smoothstep(0.29, 0.33, e));\n"
    "  mousse = clamp(mousse*uReg.x + rond*0.75, 0.0, 1.0); col = mix(col, jour*1.02, mousse*0.8);\n"
    "  float d = length(uCam - vW); float br = clamp((d - uBrumeD.x)/(uBrumeD.y - uBrumeD.x), 0.0, 1.0); br = br*(0.6 + 0.4*br);\n"
    "  gl_FragColor = vec4(mix(col, uBrume, br), max(mix(0.66, 0.86, vD), mousse*0.9)*uOpac*(uFond > 0.5 ? smoothstep(0.17, 0.42, vD)*0.95 : 1.0)); }\n";
static GLuint PEAU; static struct { GLint vp, t, ecran, reg, cam, soleil, soleilC, ciel, cielH, brume, brumeD, ronds, opac, fond; } UE;
static float RONDS[NRONDS][4]; static int ROND_I;       /* x, z, âge (0 à 1), force */
static void natureRond(float x, float z, float force) { float *r = RONDS[ROND_I = (ROND_I + 1) % NRONDS]; r[0] = x; r[1] = z; r[2] = 0; r[3] = force; }
/* la distance au bord le plus proche (0 à 1 m) d'un point de la case d'eau (x, y) */
static float eauBord(int x, int y, float px, float pz) {
    float m = 1;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int a = x + i, b = y + j; if (a < 0 || b < 0 || a >= C.L || b >= C.H || solEau(C.sol[b][a])) continue;
        float dx = fmaxf(fmaxf(a - px, px - a - 1), 0), dz = fmaxf(fmaxf(b - pz, pz - b - 1), 0); m = fminf(m, sqrtf(dx * dx + dz * dz)); }
    return m;
}
static void natureEauCase(Constr *c, int x, int y, V3 col) {
    int bord = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int a = x + i, b = y + j; if (a >= 0 && b >= 0 && a < C.L && b < C.H && !solEau(C.sol[b][a])) bord = 1; }
    int n = bord ? 2 : 1; float e = 1.f / n;       /* près du bord, la case est coupée en 4 pour que l'écume suive la rive */
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
        float X[4] = {x + i * e, x + (i + 1) * e, x + (i + 1) * e, x + i * e}, Z[4] = {y + (j + 1) * e, y + (j + 1) * e, y + j * e, y + j * e}; int K[6] = {0, 1, 2, 0, 2, 3};
        for (int k = 0; k < 6; k++) cPointT(c, v3(X[K[k]], EAU_Y, Z[K[k]]), v3(0, 1, 0), col, 0, bord ? eauBord(x, y, X[K[k]], Z[K[k]]) : 1, 0, -1);
    }
}
/* dessine un maillage avec le programme de l'eau */
static void eauDessiner(const Mesh *m, float vagues, int miroir, float ecume, float opac) {
    int tu = natTuile("eau", "texture", "eau"); const Ambiance *a = &SCENE_A;
    glUseProgram(PEAU);
    glUniformMatrix4fv(UE.vp, 1, GL_FALSE, VP.m); glUniform2f(UE.t, fmodf(TEMPS, 1000), vagues * natN("eau", "vagues", 1));
    GLint vp[4]; glGetIntegerv(GL_VIEWPORT, vp);
    glUniform4f(UE.ecran, 1.f / vp[2], 1.f / vp[3], miroir ? 1.f : 0.f, tu < 0 || tu > 255 ? 255 : (float)tu);
    glUniform4f(UE.reg, ecume * natN("eau", "ecume", 1), natN("eau", "reflets", 1), natN("eau", "brillance", 1), a->nuit);
    glUniform3f(UE.cam, CAM.x, CAM.y, CAM.z); glUniform3f(UE.soleil, a->soleil.x, a->soleil.y, a->soleil.z); glUniform3f(UE.soleilC, a->soleilC.x, a->soleilC.y, a->soleilC.z);
    glUniform3f(UE.ciel, a->ciel.x, a->ciel.y, a->ciel.z); glUniform3f(UE.cielH, a->cielHaut.x, a->cielHaut.y, a->cielHaut.z);
    glUniform3f(UE.brume, a->brume.x, a->brume.y, a->brume.z); glUniform2f(UE.brumeD, a->brumeProche, a->brumeLoin); glUniform4fv(UE.ronds, NRONDS, RONDS[0]); glUniform1f(UE.opac, opac); glUniform1f(UE.fond, vagues > 0 ? 0.f : 1.f);      /* fond : une flaque, au bord fondu */
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, miroir ? MIROIR.tex : TEX_MODELES); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, TEX_MODELES);
    glBindBuffer(GL_ARRAY_BUFFER, m->vbo);
    glEnableVertexAttribArray(0); glDisableVertexAttribArray(1); glEnableVertexAttribArray(2); glEnableVertexAttribArray(5);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, VF * 4, (void *)0); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, VF * 4, (void *)24); glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, VF * 4, (void *)40);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    glDrawArrays(GL_TRIANGLES, 0, m->n); STATS.appels++; STATS.triangles += m->n / 3;
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisableVertexAttribArray(5); glUseProgram(P3);
}
/* y a-t-il de l'eau devant la caméra, à moins de « loin » mètres ? (après scene3D : le champ de vision) */
static int natureEauVue(float loin) {
    for (int by = 0; by < C.H; by += BLOC) for (int bx = 0; bx < C.L; bx += BLOC) { if (!C.eauLa[by / BLOC][bx / BLOC]) continue;
        float dx = fmaxf(fmaxf(bx - CAM.x, CAM.x - bx - BLOC), 0), dz = fmaxf(fmaxf(by - CAM.z, CAM.z - by - BLOC), 0);
        if (dx * dx + dz * dz < loin * loin && boiteVisible(v3(bx, EAU_Y - .1f, by), v3(bx + BLOC, EAU_Y + .1f, by + BLOC))) return 1; }
    return 0;
}

/* ---------------------------------------------------------------- les flaques des chemins, quand il pleut */
#define MAX_FLAQ 70
static struct { float x, z, r; } FLAQ[MAX_FLAQ]; static int NFLAQ; static float MOUILLE;     /* MOUILLE : 0 sec, 1 trempé (monte sous la pluie, sèche après) */
static void natureFlaques(Constr *c) {
    NFLAQ = 0; if (!natureDehors()) return;
    for (int y = 1; y < C.H - 1; y++) for (int x = 1; x < C.L - 1; x++) {
        if (NFLAQ >= MAX_FLAQ || !strchr("=:tGT#PS", C.sol[y][x]) || C.bloque[y][x] || hachef(x, y, 260) > .13f) continue;
        int plat = 1; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (C.niv[y + j][x + i] != C.niv[y][x]) plat = 0;
        if (!plat) continue;
        float r = .28f + hachef(x, y, 261) * .3f, px = x + .5f, pz = y + .5f, h = hauteurNiv(C.niv[y][x]) + .016f; FLAQ[NFLAQ].x = px; FLAQ[NFLAQ].z = pz; FLAQ[NFLAQ++].r = r;
        V3 col = vlerp(couleurSol(C.sol[y][x]), couleurHex("#5f9fd0"), .75f), p[15];
        for (int i = 0; i < 14; i++) { float a = i * 2 * PI / 14, k = r * (1 + .16f * sinf(a * 2 + x) + .1f * sinf(a * 3 + y)); p[i] = v3(px + sinf(a) * k * 1.25f, h, pz + cosf(a) * k); } p[14] = p[0];
        for (int i = 0; i < 14; i++) { V3 n = v3(0, 1, 0); cPointT(c, v3(px, h, pz), n, col, 0, 1, 0, -1); cPointT(c, p[i], n, col, 0, .17f, 0, -1); cPointT(c, p[i + 1], n, col, 0, .17f, 0, -1); }
    }
}
static int natureFlaqueAu(float x, float z) { if (MOUILLE < .35f) return 0; for (int i = 0; i < NFLAQ; i++) { float dx = (x - FLAQ[i].x) / 1.25f, dz = z - FLAQ[i].z; if (dx * dx + dz * dz < FLAQ[i].r * FLAQ[i].r) return 1; } return 0; }
static void natureFlaquesDessiner(void) { if (C.flaques.n && MOUILLE > .02f && natureQualite() != NQ_LEGERE) eauDessiner(&C.flaques, 0, 0, 0, clampf(MOUILLE * 1.2f, 0, 1)); }

/* ---------------------------------------------------------------- les images posées dans la 3D : traces, gouttes, poussières, nuages (un seul dessin par lot) */
static const char *FS_IMAGE3D =
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
    "varying vec4 vC; varying vec3 vW; varying vec3 vU; uniform sampler2D uAtlas; uniform vec3 uCam; uniform vec3 uBrume; uniform vec2 uBrumeD; uniform vec3 uJour;\n"
    "void main(){ vec2 o = vec2(mod(vU.z, 16.0), floor(vU.z/16.0))*128.0; vec4 x = texture2D(uAtlas, (o + 0.5 + clamp(vU.xy, 0.0, 1.0)*127.0)/2048.0);\n"
    "  float a = x.a*vC.a; if (a < 0.01) discard; float b = clamp((length(uCam - vW) - uBrumeD.x)/(uBrumeD.y - uBrumeD.x), 0.0, 1.0);\n"
    "  gl_FragColor = vec4(mix(vC.rgb*x.rgb*uJour, uBrume, b*(0.6 + 0.4*b)), a); }\n";
static const char *VS_IMAGE3D =
    "attribute vec3 aP; attribute vec4 aC; attribute vec3 aU; uniform mat4 uVP; varying vec4 vC; varying vec3 vW; varying vec3 vU;\n"
    "void main(){ vC = aC; vU = vec3(aU.xy, floor(aU.z + 0.5)); vW = aP; gl_Position = uVP*vec4(aP, 1.0); }\n";
static GLuint PIMG; static struct { GLint vp, cam, brume, brumeD, jour; } UI3;
static Constr LOT3; static GLuint LOT3_VBO;
/* une image au centre p, de demi-axes r (vers la droite) et h (vers le haut), couleur et opacité */
static void image3D(V3 p, V3 r, V3 h, float tuile, V3 col, float a) {
    if (tuile < 0 || tuile > 255 || a <= .01f) return;
    V3 q[4] = {vsub(vsub(p, r), h), vsub(vadd(p, r), h), vadd(vadd(p, r), h), vadd(vsub(p, r), h)}, n = v3(0, 1, 0); static const float U[4] = {0, 1, 1, 0}, W[4] = {1, 1, 0, 0}; static const int K[6] = {0, 1, 2, 0, 2, 3};
    for (int k = 0; k < 6; k++) cPointT(&LOT3, q[K[k]], n, col, a, U[K[k]], W[K[k]], tuile);
}
static void images3DDessiner(V3 jour, float brumeK) {        /* brumeK : 0 = sans brume (le ciel) */
    if (!LOT3.n) return;
    glUseProgram(PIMG); glUniformMatrix4fv(UI3.vp, 1, GL_FALSE, VP.m); glUniform3f(UI3.cam, CAM.x, CAM.y, CAM.z); glUniform3f(UI3.jour, jour.x, jour.y, jour.z);
    glUniform3f(UI3.brume, SCENE_A.brume.x, SCENE_A.brume.y, SCENE_A.brume.z); glUniform2f(UI3.brumeD, brumeK > 0 ? SCENE_A.brumeProche : 9e3f, brumeK > 0 ? SCENE_A.brumeLoin : 1e4f);
    if (!LOT3_VBO) glGenBuffers(1, &LOT3_VBO);
    glBindBuffer(GL_ARRAY_BUFFER, LOT3_VBO); glBufferData(GL_ARRAY_BUFFER, sizeof(float) * VF * LOT3.n, LOT3.v, GL_STREAM_DRAW);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, TEX_MODELES);
    glEnableVertexAttribArray(0); glDisableVertexAttribArray(1); glEnableVertexAttribArray(2); glEnableVertexAttribArray(5);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, VF * 4, (void *)0); glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, VF * 4, (void *)24); glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, VF * 4, (void *)40);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE);
    glDrawArrays(GL_TRIANGLES, 0, LOT3.n); STATS.appels++; STATS.triangles += LOT3.n / 3;
    glEnable(GL_CULL_FACE); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisableVertexAttribArray(5); glUseProgram(P3);
    LOT3.n = 0;                 /* la mémoire est gardée pour l'image suivante */
}
static V3 natureJour(void) { const Ambiance *a = &SCENE_A; return vadd(vmul(a->soleilC, .62f), vmul(vadd(a->ciel, a->sol), .275f)); }

/* ---------------------------------------------------------------- les traces de pas */
#define MAX_TRACE 260
typedef struct { float x, y, z, angle, taille, t; V3 col; int patte; } Trace;
static Trace TRACES[MAX_TRACE]; static int TRACE_I, NTRACES;
/* le sol garde-t-il les traces ici ? (sa couleur de trace ; la boue : un chemin de terre mouillé) */
static int natureSolMou(float x, float z, V3 *col) {
    int cx = (int)floorf(x), cz = (int)floorf(z); if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.interieur) return 0;
    char s[2] = {saisonNeigeAu(cx, cz) ? 'n' : C.sol[cz][cx], 0};      /* l'herbe sous la neige de l'hiver (saisons3d.h) : comme de la neige */
    const char *h = MOUILLE > .3f && strchr("=trG", s[0]) ? jstr(natJ("traces"), "boue", "#6b4a2c") : jstr(cJSON_GetObjectItemCaseSensitive(natJ("traces"), "sols"), s, "");
    { cJSON *v = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItem(natJ("traces"), "sols"), s); if (h[0] == 0 && cJSON_IsString(v)) h = v->valuestring; }
    if (!h[0]) return 0;
    if (col) *col = couleurHex(h);
    return 1;
}
static void natureTrace(float x, float z, float angle, float taille, int patte) {
    V3 col; if (!natOui("traces", "actif") || natureQualite() == NQ_LEGERE || natureFlaqueAu(x, z) || !natureSolMou(x, z, &col)) return;
    Trace *t = &TRACES[TRACE_I]; TRACE_I = (TRACE_I + 1) % MAX_TRACE; if (NTRACES < MAX_TRACE) NTRACES++;
    t->x = x; t->z = z; t->y = hauteurSol(x, z) + .024f; t->angle = angle; t->taille = taille; t->t = 0; t->col = col; t->patte = patte;
}
static void naturesTracesDessiner(void) {
    float duree = fmaxf(natN("traces", "duree", 45), 1), tp = (float)natTuile("traces", "pas", "pas"), ta = (float)natTuile("traces", "patte", "patte");
    for (int i = 0; i < NTRACES; i++) { Trace *t = &TRACES[i]; if (t->t >= duree || fabsf(t->x - CAM.x) + fabsf(t->z - CAM.z) > 34) continue;
        float s = sinf(t->angle), c = cosf(t->angle), k = t->taille; V3 av = v3(s * k, 0, c * k), dr = v3(c * k, 0, -s * k);
        image3D(v3(t->x, t->y, t->z), vmul(dr, -1), av, t->patte ? ta : tp, t->col, .62f * clampf((duree - t->t) / (duree * .35f), 0, 1)); }
}

/* ---------------------------------------------------------------- les gouttes et les petites poussières */
#define MAX_PART 170
typedef struct { V3 p, v; float t, duree, r0, r1, grav, a; V3 col; int sorte; } Particule;      /* sorte : 0 une goutte, 1 une bouffée */
static Particule PARTS[MAX_PART]; static int PART_I;
static Particule *particule(int sorte, V3 p, V3 v, float duree, float r0, float r1, V3 col, float a) {
    Particule *q = &PARTS[PART_I]; PART_I = (PART_I + 1) % MAX_PART; memset(q, 0, sizeof *q);
    q->sorte = sorte; q->p = p; q->v = v; q->duree = duree; q->r0 = r0; q->r1 = r1; q->grav = sorte ? 0 : 5.5f; q->col = col; q->a = a; return q;
}
/* des gouttes qui sautent et un rond sur l'eau */
static void natureEclabousser(V3 p, float force, int rond) {
    int n = (int)(3 + force * 7);
    for (int i = 0; i < n; i++) { float a = natAlea() * 2 * PI, v = (.35f + natAlea() * .7f) * (.5f + force * .7f);
        particule(0, vadd(p, v3(sinf(a) * .07f, .02f, cosf(a) * .07f)), v3(sinf(a) * v, (1.1f + natAlea() * 1.1f) * (.55f + force * .6f), cosf(a) * v), .38f + .2f * natAlea(), .022f + .02f * natAlea(), .012f, couleurHex("#e6f6ff"), .9f); }
    if (rond) natureRond(p.x, p.z, .55f + force * .6f);
}
static void naturePoussiere(V3 p, V3 col, float force) {
    for (int i = 0; i < 2; i++) { float a = natAlea() * 2 * PI;
        particule(1, vadd(p, v3(sinf(a) * .08f, .05f, cosf(a) * .08f)), v3(sinf(a) * .22f, .22f + natAlea() * .15f, cosf(a) * .22f), .55f + natAlea() * .3f, .05f, .13f + .05f * force, vlerp(col, v3(1, 1, 1), .35f), .55f); }
}
static void naturesParticulesDessiner(void) {
    float tg = (float)texTuile("goutte"), tp = (float)texTuile("poussiere"); V3 av = vnorm(vsub(CAM, v3(CAM.x - VP.m[3], CAM.y - VP.m[7], CAM.z - VP.m[11])));      /* la 4e ligne de VP = la direction du regard */
    V3 dr = vnorm(vcross(v3(0, 1, 0), av)), ht = vcross(av, dr);
    for (int i = 0; i < MAX_PART; i++) { Particule *q = &PARTS[i]; if (q->duree <= 0 || q->t >= q->duree) continue;
        float u = q->t / q->duree, r = lerpf(q->r0, q->r1, u); image3D(q->p, vmul(dr, r), vmul(ht, r), q->sorte ? tp : tg, q->col, q->a * (1 - u * u)); }
}

/* ---------------------------------------------------------------- le ciel : des collines à l'horizon, des nuages */
enum { COL_N = 120 };
static float COLL_H[2][COL_N + 1];        /* le haut des collines, tout autour (0 : les lointaines, 1 : les proches) */
static void natureCollines(void) {
    for (int k = 0; k < 2; k++) { enum { B = 17 }; float ba[B], bl[B], bh[B], *h = COLL_H[k]; NAT_R = 77 + k * 13;
        for (int b = 0; b < B; b++) { ba[b] = (b + natAlea() * .7f) * 2 * PI / B; bl[b] = .22f + natAlea() * .16f; bh[b] = k ? 3 + natAlea() * 5 : 8 + natAlea() * 9; }
        for (int i = 0; i < COL_N; i++) { h[i] = k ? 1.5f : 5; float a = i * 2 * PI / COL_N;
            for (int b = 0; b < B; b++) { float d = fabsf(a - ba[b]); if (d > PI) d = 2 * PI - d; d /= bl[b]; if (d < 1) h[i] = fmaxf(h[i], (k ? 0 : 2) + bh[b] * sqrtf(1 - d * d)); } }      /* des dômes ronds */
        h[COL_N] = h[0]; }
    NAT_R = 1234567u;
}
/* un rang de collines : leur couleur en haut, la brume à leur pied (et tout en bas, sous le bord de la carte) */
static void natureCollinesAjouter(int k, float haut, V3 sommet, V3 brume) {
    float t = (float)texTuile("pas"), R = k ? 78 : 96, tour = k ? 1.f : 0, bas = -7; V3 n = v3(0, 1, 0); if (t < 0) return;       /* (le milieu de l'empreinte : un point tout blanc) */
    for (int i = 0; i < COL_N; i++) { float a0 = i * 2 * PI / COL_N + tour, a1 = (i + 1) * 2 * PI / COL_N + tour; float y0 = COLL_H[k][i] * haut - 4, y1 = COLL_H[k][i + 1] * haut - 4;
        V3 p[6] = {v3(sinf(a0) * R, -60, cosf(a0) * R), v3(sinf(a1) * R, -60, cosf(a1) * R), v3(sinf(a0) * R, bas, cosf(a0) * R), v3(sinf(a1) * R, bas, cosf(a1) * R), v3(sinf(a0) * R, y0, cosf(a0) * R), v3(sinf(a1) * R, y1, cosf(a1) * R)};
        static const int K[12] = {0, 1, 3, 0, 3, 2, 2, 3, 5, 2, 5, 4};
        for (int j = 0; j < 12; j++) cPointT(&LOT3, vadd(p[K[j]], v3(CAM.x, 0, CAM.z)), n, K[j] >= 4 ? sommet : brume, 1, .5f, .36f, t); }
}
static float natureCiel01(void) { return !strcmp(C.meteo, "orage") || !strcmp(C.meteo, "pluie") ? 1.f : !strcmp(C.meteo, "brume") || !strcmp(C.meteo, "neige") ? .8f : 0; }      /* ciel couvert */
static void natureCiel(void) {
    if (!natureDehors()) return;
    const Ambiance *a = &SCENE_A; float k = natN("brouillard", "collines", 1);
    glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
    if (k > 0 && strcmp(C.ambNom, "nuages")) {      /* (dans les nuages, pas de collines) */
        V3 loin = vlerp(a->brume, a->cielHaut, .28f), pres = vlerp(a->brume, vmul(vadd(a->sol, a->ciel), .5f), .4f); float y = !strcmp(C.ambNom, "mer") ? .35f : 1;
        natureCollinesAjouter(0, k * y, loin, a->brume); natureCollinesAjouter(1, k * y, pres, a->brume); images3DDessiner(v3(1, 1, 1), 0);
    }
    int n = (int)clampf(natN("nuages", "nombre", 9), 0, 24); if (natureQualite() == NQ_LEGERE) n /= 2; float tu = (float)natTuile("nuages", "texture", "nuage"), couv = natureCiel01();
    for (int i = 0; i < n; i++) {
        float x = fmodf(hachef(i, 61, 1) * 180 + TEMPS * (.5f + .4f * hachef(i, 62, 2)) * natureVentForce(), 180) - 90, z = hachef(i, 63, 3) * 180 - 90, d = sqrtf(x * x + z * z);
        if (d < 30) { z += z < 0 ? -30 : 30; d = sqrtf(x * x + z * z); }
        float bord = clampf((90 - fabsf(x)) / 14, 0, 1), l = 9 + hachef(i, 64, 4) * 9, y = 11 + hachef(i, 65, 5) * 15; V3 dr = v3(-z / d * l * (i & 1 ? -1 : 1), 0, x / d * l * (i & 1 ? -1 : 1));
        image3D(v3(CAM.x + x, y, CAM.z + z), dr, v3(0, l * .62f, 0), tu, vlerp(v3(1, 1, 1), v3(.72f, .75f, .82f), couv), .93f * bord); }
    V3 j = vadd(vmul(a->soleilC, .7f), vmul(a->ciel, .4f)); j = v3(fminf(j.x, 1.02f), fminf(j.y, 1.02f), fminf(j.z, 1.02f)); images3DDessiner(j, 0);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
}

/* ---------------------------------------------------------------- le brouillard et la scène */
static void natureBrume(Ambiance *a) {
    if (!natureDehors()) return;
    float bk = C.brumeK > 0 ? C.brumeK : 1, p = natN("brouillard", "proche", 1) * bk, l = natN("brouillard", "loin", 1) * bk;
    if (NAT_BRUME == NB_LEGER) { p *= 1.3f; l *= 1.6f; } else if (NAT_BRUME == NB_PROCHE) { p *= .7f; l *= .68f; } else if (NAT_BRUME == NB_AUCUN) { p = 90 / fmaxf(a->brumeProche, 1); l = 260 / fmaxf(a->brumeLoin, 1); }
    a->brumeProche *= p; a->brumeLoin *= l; if (a->brumeLoin < a->brumeProche + 2) a->brumeLoin = a->brumeProche + 2;
}
/* un bloc noyé dans le brouillard n'est pas dessiné (brouillard « proche », ou détails « légers ») */
static int natureBlocCache(const Bloc *b) {
    if (NAT_BRUME == NB_AUCUN || (NAT_BRUME != NB_PROCHE && natureQualite() != NQ_LEGERE) || !natureDehors()) return 0;
    float dx = fmaxf(fmaxf(b->mn.x - CAM.x, CAM.x - b->mx.x), 0), dz = fmaxf(fmaxf(b->mn.z - CAM.z, CAM.z - b->mx.z), 0), l = SCENE_A.brumeLoin + 1;
    return dx * dx + dz * dz > l * l;
}
static float NPOUSSES[NPOUSSE][4];      /* ceux qui marchent dans l'herbe (vie_nature.h) */
/* juste avant scene3D : le vent, l'ombre des nuages, la nappe de brume */
static void natureScene(void) {
    float v = natN("vent", "vitesse", 1), f = natureVentForce(); static float t; static unsigned im; if (im != IMAGE_NO) { im = IMAGE_NO; t = fmodf(TEMPS * v, 6283.185f); }
    NATV.vent[0] = f * .8f; NATV.vent[1] = t; NATV.vent[2] = f * .45f; NATV.vent[3] = NAT_VENT ? 1 : 0;
    float e = natN("vent", "ecarter", 1); if (e > 0) memcpy(NATV.pousse, NPOUSSES, sizeof NATV.pousse);
    if (natureDehors() && natureQualite() != NQ_LEGERE) { float o = natN("nuages", "ombres", 1) * .17f * (1 - nuitFacteur()) * (1 - natureCiel01());
        NATV.nuages[0] = fmodf(TEMPS * .07f, 6283.f); NATV.nuages[1] = fmodf(TEMPS * .045f, 6283.f); NATV.nuages[2] = o; }
    if (natureDehors() && NAT_BRUME != NB_AUCUN) { float h = heureJeu(), m = h > 4.5f && h < 9.5f ? 1 - fabsf(h - 6.8f) / 2.7f : 0;
        float k = fmaxf(clampf(m, 0, 1) * .4f * natN("brouillard", "matin", 1), !strcmp(C.meteo, "brume") ? .6f : !strcmp(C.ambNom, "marais") ? .35f : 0);
        NATV.voile[0] = .05f; NATV.voile[1] = .55f; NATV.voile[2] = k * (NAT_BRUME == NB_LEGER ? .5f : 1); }
}
static void natureInit(void) {
    PEAU = programme(VS_EAU, FS_EAU, 0); PIMG = programme(VS_IMAGE3D, FS_IMAGE3D, 0);
#define U(n) glGetUniformLocation(PEAU, n)
    UE.vp = U("uVP"); UE.t = U("uT"); UE.ecran = U("uEcran"); UE.reg = U("uReg"); UE.cam = U("uCam"); UE.soleil = U("uSoleil"); UE.soleilC = U("uSoleilC"); UE.ciel = U("uCiel"); UE.cielH = U("uCielH");
    UE.brume = U("uBrume"); UE.brumeD = U("uBrumeD"); UE.ronds = U("uRonds"); UE.opac = U("uOpac"); UE.fond = U("uFond"); glUseProgram(PEAU); glUniform1i(U("uAtlas"), 0); glUniform1i(U("uMiroir"), 1);
#undef U
#define U(n) glGetUniformLocation(PIMG, n)
    UI3.vp = U("uVP"); UI3.cam = U("uCam"); UI3.brume = U("uBrume"); UI3.brumeD = U("uBrumeD"); UI3.jour = U("uJour"); glUseProgram(PIMG); glUniform1i(U("uAtlas"), 0);
#undef U
    natureCollines();
}
/* une nouvelle carte : ni traces ni gouttes de l'ancienne */
static void natureCarte(void) { NTRACES = TRACE_I = 0; memset(PARTS, 0, sizeof PARTS); memset(RONDS, 0, sizeof RONDS); memset(NPOUSSES, 0, sizeof NPOUSSES);
    MOUILLE = !strcmp(C.meteo, "pluie") || !strcmp(C.meteo, "orage") ? 1 : 0; }
