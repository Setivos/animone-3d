/* rendu.h — le dessin 3D en OpenGL ES 2 : shaders, modèles faits de formes simples (style « low poly »), ombres rondes */
#pragma once

/* ---- shaders ---- */
/* aC.a : « lumineux » (0 à 1) + 2 x la souplesse (0 à 50 : ce que le vent plie et ce qui s'écarte au passage ; natureSouple, nature.h).
   uVent : direction (x, z) x force, temps, 1 = ça bouge ; uPousse : ceux qui passent dans l'herbe (x, y, z, rayon) ;
   uNuages : le décalage de l'ombre des nuages (x, z) et sa force ; uBrins : la distance où les touffes d'herbe disparaissent (0 : pas des touffes) */
#define NPOUSSE 6
static const char *VS3D =
    "attribute vec3 aP; attribute vec3 aN; attribute vec4 aC; attribute vec3 aU;\n"
    "uniform mat4 uVP; uniform mat4 uM; uniform vec4 uVent; uniform vec4 uPousse[6]; uniform vec3 uNuages; uniform vec4 uBrins;\n"
    "varying vec3 vN; varying vec4 vC; varying vec3 vW; varying vec3 vU; varying vec3 vO; uniform mat4 uOmbreM;\n"
    "void main(){ vec4 w = uM * vec4(aP,1.0); float pal = max(floor(aC.a*0.5), 0.0); float s = pal*0.02; vec3 col = aC.rgb;\n"
    "  if (uVent.w > 0.5 && s > 0.0) { float t = uVent.y; vec2 o = w.xz;\n"
    "    float rafale = sin(o.x*0.35 + o.y*0.24 - t*1.1)*0.5 + 0.5, frisson = sin(o.x*1.9 + o.y*1.3 + t*2.7);\n"
    "    w.xz += uVent.xz * s * (rafale*0.13 + frisson*0.05); w.y -= s*rafale*0.02;\n"
    "    for (int i = 0; i < 6; i++) { vec2 d = o - uPousse[i].xz; float l = length(d);\n"
    "      float k = clamp(1.0 - l/max(uPousse[i].w, 0.001), 0.0, 1.0) * step(abs(w.y - uPousse[i].y - 0.4), 1.1) * s;\n"
    "      w.xz += d/(l + 0.06) * k*0.42; w.y -= k*0.24; } }\n"
    "  if (uBrins.w > 0.0) w.y -= s * 0.5 * smoothstep(uBrins.w*0.7, uBrins.w, distance(w.xz, uBrins.xz));\n"
    "  if (uNuages.z > 0.0) { float o = sin(w.x*0.13 + uNuages.x) + sin(w.z*0.16 + uNuages.y) + sin((w.x - w.z)*0.09 + uNuages.x*0.7);\n"
    "    col *= 1.0 - uNuages.z * smoothstep(0.7, 1.5, o); }\n"
    "  vW = w.xyz; vN = normalize(mat3(uM) * aN); vC = vec4(col, aC.a - pal*2.0); vU = aU; vO = (uOmbreM * vec4(w.xyz + vN*0.05, 1.0)).xyz; gl_Position = uVP * w; }\n";
/* vU : coordonnées de texture (en répétitions) et case de l'atlas des textures (TEX_MODELES, textures.h), −1 : sans texture ;
   256 et plus : une grande case de 256 x 256 (les modèles peints, les grandes images des .glb), 8 x 8 grandes cases ;
   512 et plus : une image de sol extérieur (l'atlas des sols, sols.h) */
/* un pays sans couleurs (quetes3d.h) : la part de rouge, de jaune et de bleu qui reste. Comme en peinture : le vert revient avec le jaune et
   le bleu, le violet avec le rouge et le bleu. Le même calcul ici (le ciel, la brume), dans FS3D (le décor) et dans FS_EAU (l'eau). */
static struct { float r, j, b; int on; } PEINT = {1, 1, 1, 0};
static V3 peindre(V3 c) {
    if (!PEINT.on) return c;
    float m = fminf(c.x, fminf(c.y, c.z)), r = c.x - m, g = c.y - m, b = c.z - m, y = fminf(r, g), q = fminf(g, b), p = fminf(r, b), kv = fminf(PEINT.j, PEINT.b), kp = fminf(PEINT.r, PEINT.b);
    r -= y + p; g -= y + q; b -= q + p;
    float gris = .3f * r * (1 - PEINT.r) + .89f * y * (1 - PEINT.j) + .59f * g * (1 - kv) + .7f * q * (1 - PEINT.b) + .11f * b * (1 - PEINT.b) + .41f * p * (1 - kp);
    return v3(m + gris + r * PEINT.r + y * PEINT.j + p * kp, m + gris + y * PEINT.j + g * kv + q * PEINT.b, m + gris + b * PEINT.b + q * PEINT.b + p * kp);
}
#define PEINT_GLSL "uniform vec4 uPeint;\nvec3 peindre(vec3 c){ if (uPeint.w < 0.5) return c; float m = min(c.r, min(c.g, c.b)); vec3 d = c - m; float y = min(d.r, d.g), q = min(d.g, d.b), p = min(d.r, d.b);\n" \
    "  d -= vec3(y + p, y + q, q + p); float kv = min(uPeint.y, uPeint.z), kp = min(uPeint.x, uPeint.z);\n" \
    "  float g = 0.3*d.r*(1.0-uPeint.x) + 0.89*y*(1.0-uPeint.y) + 0.59*d.g*(1.0-kv) + 0.7*q*(1.0-uPeint.z) + 0.11*d.b*(1.0-uPeint.z) + 0.41*p*(1.0-kp);\n" \
    "  return vec3(m + g) + vec3(d.r*uPeint.x + y*uPeint.y + p*kp, y*uPeint.y + d.g*kv + q*uPeint.z, d.b*uPeint.z + q*uPeint.z + p*kp); }\n"
static const char *FS3D =
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n"
    "varying vec3 vN; varying vec4 vC; varying vec3 vW; varying vec3 vU; varying vec3 vO; uniform sampler2D uAtlas; uniform sampler2D uSols;\n"
    "uniform vec3 uSoleil; uniform vec3 uSoleilC; uniform vec3 uCiel; uniform vec3 uSol; uniform vec3 uBrume; uniform vec2 uBrumeD;\n"
    "uniform vec3 uCam; uniform vec4 uTeinte; uniform float uBrut; uniform float uNuit; uniform vec4 uLampe; uniform vec4 uLampeC;\n"
    "uniform float uCoupe; uniform vec3 uVoile;\n"     /* uCoupe : rien sous cette hauteur (le reflet dans l'eau) ; uVoile : la nappe de brume au sol (hauteur, épaisseur, force) */
    /* les ombres et les lumières de la nuit (eclairage.h) : uOmbreT = les deux cartes d'ombre côte à côte (à gauche le décor, 1024 ;
       à droite les personnages, 512) ; uLumT = la lumière des lampes et des fenêtres, vue de dessus */
    "uniform sampler2D uOmbreT; uniform sampler2D uLumT; uniform vec4 uOmbreF; uniform vec3 uOmbreD; uniform vec4 uLumM; uniform float uLumY; uniform float uAllume;\n"
    "float ombreLit(vec2 t, float z){ vec4 p = texture2D(uOmbreT, (t + 0.5) / vec2(1536.0, 1024.0)); return step(z, dot(p, vec4(1.0, 1.0/255.0, 1.0/65025.0, 1.0/16581375.0))); }\n"
    "float ombreDouce(vec2 t, float z){ vec2 b = floor(t), f = t - b; float s = 0.0;\n"     /* 3 x 3 lectures pesées : un bord doux, sans marches d'escalier */
    "  s += ombreLit(b + vec2(-1.0,-1.0), z)*(1.0-f.x)*(1.0-f.y) + ombreLit(b + vec2(0.0,-1.0), z)*(1.0-f.y) + ombreLit(b + vec2(1.0,-1.0), z)*f.x*(1.0-f.y);\n"
    "  s += ombreLit(b + vec2(-1.0, 0.0), z)*(1.0-f.x) + ombreLit(b, z) + ombreLit(b + vec2(1.0, 0.0), z)*f.x;\n"
    "  s += ombreLit(b + vec2(-1.0, 1.0), z)*(1.0-f.x)*f.y + ombreLit(b + vec2(0.0, 1.0), z)*f.y + ombreLit(b + vec2(1.0, 1.0), z)*f.x*f.y;\n"
    "  return s * 0.25; }\n"
    "float ombre(){ float s = 1.0; vec2 a = abs(vO.xy);\n"
    "  if (uOmbreF.x > 0.0 && max(a.x, a.y) < 0.99) s = mix(ombreDouce((vO.xy*0.5+0.5)*1024.0, vO.z), 1.0, smoothstep(0.85, 0.99, max(a.x, a.y)));\n"
    "  if (uOmbreF.y > 0.0) { vec2 q = vO.xy * uOmbreD.z + uOmbreD.xy; a = abs(q);\n"
    "    if (max(a.x, a.y) < 0.98) s = min(s, ombreDouce(vec2(1024.0, 0.0) + (q*0.5+0.5)*512.0, vO.z)); }\n"
    "  return s; }\n"
    PEINT_GLSL
    "vec3 lumLit(vec2 q){ return texture2D(uLumT, q).rgb * 2.0; }\n"
    "void main(){ if (vW.y < uCoupe) discard; vec3 n = normalize(vN); vec3 c = vC.rgb * uTeinte.rgb; float lum = vC.a;\n"
    "  if (vU.z > 511.5) { float t = floor(vU.z - 511.5), r = floor((t + 0.5) / 7.0);\n"     /* un sol extérieur (sols.h) : son atlas à lui, avec des mipmaps */
    "    c *= texture2D(uSols, (vec2(t - r*7.0, r)*272.0 + 8.0 + clamp(vU.xy, -0.03, 1.03)*256.0) / 2048.0).rgb; }\n"
    "  else if (vU.z > -0.5) { float t = floor(vU.z + 0.5); vec2 o; float g;\n"
    "    if (t > 255.5) { t -= 256.0; o = vec2(mod(t, 8.0), floor(t / 8.0)) * 256.0; g = 255.0; }\n"
    "    else { o = vec2(mod(t, 16.0), floor(t / 16.0)) * 128.0; g = 127.0; }\n"
    "    vec4 x = texture2D(uAtlas, (o + 0.5 + fract(vU.xy) * g) / 2048.0); if (x.a < 0.5) discard; c *= x.rgb; }\n"
    "  if (uBrut > 0.5) { gl_FragColor = vec4(c, uTeinte.a); return; }\n"
    /* lumineux < 0 : s'allume le soir (vitre, lampadaire), chacun à son heure ; le jour, une vitre bleutée */
    "  if (lum < -0.001) { float on = smoothstep(-lum - 0.04, -lum + 0.04, uAllume); c = mix(c*0.38 + vec3(0.22, 0.31, 0.38), c, on); lum = on; }\n"
    "  float l0 = dot(n, uSoleil); float l = 0.42 + 0.26*smoothstep(0.14, 0.26, l0) + 0.32*smoothstep(0.5, 0.7, l0);\n"     /* trois tons, au passage adouci */
    "  vec3 hemi = mix(uSol, uCiel, n.y*0.5+0.5);\n"
    "  if (uOmbreF.x + uOmbreF.y > 0.0) { float o = 1.0; if (l0 > 0.02) o = 1.0 - ombre(); o *= uOmbreF.z; l = mix(l, 0.16, o); hemi *= mix(vec3(1.0), vec3(0.86, 0.88, 0.96), o); }\n"
    "  vec3 v = normalize(uCam - vW); float rim = pow(1.0 - max(dot(n, v), 0.0), 3.0) * 0.22;\n"
    "  vec3 col = c * (hemi*0.55 + uSoleilC*l*0.62) + rim * uCiel;\n"
    "  col = mix(col, c * (1.15 + uNuit*0.4), lum);\n"
    /* la lumière des lampes : lue vue de dessus ; deux lectures de plus disent d'où elle vient (les murs tournés vers elle s'éclairent plus) */
    "  if (uLumM.w > 0.0) { vec2 q = (vW.xz - uLumM.xy) * uLumM.z; vec2 m = min(q, 1.0 - q); float bord = clamp(min(m.x, m.y) * 12.0, 0.0, 1.0);\n"
    "    if (bord > 0.0) { vec3 L = lumLit(q); float e = 0.3 * uLumM.z, t = dot(L, vec3(0.333)) + 0.04;\n"
    "      vec2 g = vec2(dot(lumLit(q + vec2(e, 0.0)), vec3(0.333)), dot(lumLit(q + vec2(0.0, e)), vec3(0.333))) + 0.04 - t;\n"
    "      float k = clamp(0.72 + 0.28*n.y + dot(n.xz, g / t) * 1.6, 0.3, 1.35) * bord * (1.0 - smoothstep(1.5, 3.4, vW.y - uLumY));\n"
    "      col += mix(c, vec3(dot(c, vec3(0.333))), 0.4) * L * k * uLumM.w * (1.0 - lum) * clamp(1.08 - col, 0.0, 1.0); } }\n"
    "  float d = length(uCam - vW); float b = clamp((d - uBrumeD.x)/(uBrumeD.y - uBrumeD.x), 0.0, 1.0); b = b*(0.6 + 0.4*b);\n"
    "  if (uVoile.z > 0.0) b = max(b, uVoile.z * exp(-max(vW.y - uVoile.x, 0.0)/uVoile.y) * smoothstep(4.0, 16.0, d));\n"
    "  if (uLampe.w > 0.0) { vec3 e = uLampe.xyz - vW; float r = length(e) / uLampe.w; float k = clamp(1.0 - r, 0.0, 1.0);\n"     /* l'Animone qui éclaire : une lumière ronde autour de lui */
    "    col += c * uLampeC.rgb * k * (0.6 + 0.4*max(dot(n, e / (r * uLampe.w + 0.001)), 0.0)) * (1.0 - lum) * clamp(1.0 - col, 0.0, 1.0);\n"
    "    b = mix(b, smoothstep(0.6, 1.0, r), uLampeC.a); }\n"     /* dans une grotte noire, l'ombre se compte depuis lui, plus depuis la caméra */
    "  gl_FragColor = vec4(mix(peindre(col), uBrume, b*(1.0 - lum*0.6)), uTeinte.a); }\n";
/* le même, pour un modèle avec squelette : chaque sommet suit jusqu'à 4 os (32 os au plus, 3 lignes de matrice par os) */
#define OS_MAX 32
static const char *VS3D_OS =
    "attribute vec3 aP; attribute vec3 aN; attribute vec4 aC; attribute vec4 aJ; attribute vec4 aW; attribute vec3 aU;\n"
    "uniform mat4 uVP; uniform mat4 uM; uniform vec4 uOs[96]; uniform mat3 uCouleur;\n"
    "varying vec3 vN; varying vec4 vC; varying vec3 vW; varying vec3 vU; varying vec3 vO; uniform mat4 uOmbreM;\n"
    "mat4 os(float j){ int i = int(j + 0.5) * 3; vec4 a = uOs[i]; vec4 b = uOs[i+1]; vec4 c = uOs[i+2];\n"
    "  return mat4(a.x,b.x,c.x,0.0, a.y,b.y,c.y,0.0, a.z,b.z,c.z,0.0, a.w,b.w,c.w,1.0); }\n"
    "void main(){ float t = aW.x + aW.y + aW.z + aW.w;\n"
    "  mat4 k = t < 0.01 ? mat4(1.0) : (aW.x*os(aJ.x) + aW.y*os(aJ.y) + aW.z*os(aJ.z) + aW.w*os(aJ.w)) / t;\n"
    "  vec4 w = uM * k * vec4(aP,1.0);\n"
    "  vW = w.xyz; vN = normalize(mat3(uM) * mat3(k) * aN); vC = vec4(max(uCouleur * aC.rgb, 0.0), aC.a); vU = aU; vO = (uOmbreM * vec4(w.xyz + vN*0.05, 1.0)).xyz; gl_Position = uVP * w; }\n";
static const char *VS2D =
    "attribute vec2 aP; attribute vec2 aT; attribute vec4 aC; uniform mat4 uP;\n"
    "varying vec2 vT; varying vec4 vC;\n"
    "void main(){ vT = aT; vC = aC; gl_Position = uP * vec4(aP,0.0,1.0); }\n";
static const char *FS2D =
    "precision mediump float; varying vec2 vT; varying vec4 vC; uniform sampler2D uTex;\n"
    "void main(){ gl_FragColor = vC * texture2D(uTex, vT); }\n";

static GLuint P3, P3OS, P2;
static GLuint SOLA_TEX;      /* l'atlas des sols extérieurs (sols.h) */
static GLuint TEX_MODELES;   /* l'atlas des textures des modèles (textures.h) : 16 x 16 cases de 128 px (à part de TEX_ATLAS, la police de texte.h) */
/* ce que coûte une image (cahier des charges : 300 appels de dessin et 150 000 triangles au plus sur Switch) */
typedef struct { int appels, triangles, blocs, blocsVus, panneaux, ombreA, ombreT, detail; } Stats;      /* detail : les triangles en plus des personnages et des Animones au détail maximum (PERSO_DETAIL), comptés à part : ni l'herbe ni les reflets ne baissent à cause d'eux ; ombreA, ombreT : les dessins des cartes d'ombre, comptés à part */
static Stats STATS, STATS_IMAGE;    /* STATS : l'image en cours ; STATS_IMAGE : la dernière image finie */
typedef struct { GLint vp, m, vent, pousse, nuages, brins, coupe, voile, soleil, soleilC, ciel, sol, brume, brumeD, cam, teinte, brut, nuit, os, lampe, lampeC, couleur, ombreM, ombreF, ombreD, lumM, lumY, allume, peint; } Uniformes3D;
static Uniformes3D U3, U3OS;      /* les deux programmes 3D : sans et avec squelette */
static GLint U2proj;

static GLuint compiler(GLenum type, const char *src) {
    GLuint s = glCreateShader(type); glShaderSource(s, 1, &src, NULL); glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, sizeof log, NULL, log); SDL_Log("shader : %s", log); }
    return s;
}
static GLuint programme(const char *vs, const char *fs, int deuxD) {
    GLuint p = glCreateProgram();
    glAttachShader(p, compiler(GL_VERTEX_SHADER, vs)); glAttachShader(p, compiler(GL_FRAGMENT_SHADER, fs));
    glBindAttribLocation(p, 0, "aP"); glBindAttribLocation(p, 1, deuxD ? "aT" : "aN"); glBindAttribLocation(p, 2, "aC");
    if (!deuxD) { glBindAttribLocation(p, 3, "aJ"); glBindAttribLocation(p, 4, "aW"); glBindAttribLocation(p, 5, "aU"); }
    glLinkProgram(p);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[1024]; glGetProgramInfoLog(p, sizeof log, NULL, log); SDL_Log("programme : %s", log); }
    return p;
}

/* ---- construire un modèle : des triangles (position, normale de la face, couleur + « lumineux ») ---- */
/* VF flottants par sommet : position, normale, couleur, lumineux, puis la texture : u, v (en répétitions) et la case de l'atlas
   (−1 : sans texture). Avec squelette (modele.h) : VF + 4 os + 4 poids = VFOS. */
#define VF 13
#define VFOS 21
typedef struct { float *v; int n, cap; } Constr;
typedef struct { GLuint vbo; int n; GLuint ibo; } Mesh;      /* n : les coins des triangles ; ibo : ses numéros de sommets quand ils sont partagés (envoyerOs), sinon 0 */
/* la texture des formes qu'on construit : CTEX = la case de l'atlas (textures.h, −1 : aucune), CREP = répétitions par mètre ;
   CU, CV : les coordonnées du prochain sommet (posées par les formes de base) */
static float CTEX = -1, CREP = 1, CU, CV;
/* la peinture d'un modèle (admin → Modèles 3D → « Peindre sur le modèle », demande de steve 2026-12-15) : chaque face d'une forme
   (son « îlot » : CIL, de 0 à 7) a sa place dans l'image peinte du modèle (« peinture », 256 x 256) : CPR[îlot] = x, y, l, h en
   points de l'image (posé par texForme depuis « ilots »). CIB[îlot] = les coordonnées u, v de la face (min, max), posées par
   chaque forme de base : la face est étirée sur sa place. CPEINT = la case de l'image dans l'atlas (−1 : pas de peinture) ;
   CPBLANC : la couleur de la forme ne compte plus (elle est dans l'image) ; sinon elle teinte l'image (personnages : « teinte »). */
#define PEINT_N 256
static float CPEINT = -1, CPR[8][4], CIB[8][4]; static int CIL, CPBLANC;
static void cIlot(int k, float u0, float v0, float u1, float v1) { CIL = k; CIB[k][0] = u0; CIB[k][1] = v0; CIB[k][2] = u1; CIB[k][3] = v1; }
static int texTuile(const char *nom);
static int texTuilePNG(const char *cle, const unsigned char *png, size_t n);

static void cPoint(Constr *c, V3 p, V3 nrm, V3 col, float lum) {
    if (c->n == c->cap) { c->cap = c->cap ? c->cap * 2 : 1024; c->v = (float *)realloc(c->v, sizeof(float) * VF * c->cap); }
    float *d = c->v + (size_t)c->n * VF; c->n++;
    d[0] = p.x; d[1] = p.y; d[2] = p.z; d[3] = nrm.x; d[4] = nrm.y; d[5] = nrm.z; d[6] = col.x; d[7] = col.y; d[8] = col.z; d[9] = lum;
    d[10] = CU; d[11] = CV; d[12] = CTEX;
}
/* un sommet avec sa texture (u, v, case) */
static void cPointT(Constr *c, V3 p, V3 nrm, V3 col, float lum, float u, float v, float tex) {
    float t = CTEX; CU = u; CV = v; CTEX = tex; cPoint(c, p, nrm, col, lum); CTEX = t; CU = CV = 0;
}
/* l'export des décors en formes simples (decors.h, ANIMONE3D_DECORS_EXPORT) : cBoite, cTronc, cSphere sont notées au lieu
   d'être dessinées ; un triangle posé à la main (cTri, cQuad) ne peut pas l'être : CREC_AUTRE le compte */
static void (*CREC)(const char *forme, M4 m, float rb, float rt, V3 col, float lum, int seg, int lat); static int CREC_AUTRE;
/* ---------------------------------------------------------------- collisions à la forme des modèles (demande de steve, 2026-12-14)
   Pendant qu'on construit un décor (carteCharger : COL_NOTE), chaque forme simple (boîte, cylindre, sphère, prisme) qui touche la
   hauteur du corps (COL_BAS à COL_HAUT au-dessus du sol de la case) laisse son empreinte au sol : une boîte tournée, ou un cercle.
   physique.h fait buter le joueur contre ces empreintes au lieu de toute la case (lampadaire : on tourne autour du poteau). */
typedef struct { float cx, cz, ux, uz, ex, ez; int rond; } ColForme;   /* centre, axe 1 (ux, uz) ; demi-tailles ; rond : cercle de rayon ex */
#define COL_MAX 8000
#define COL_BAS .12f
#define COL_HAUT .8f
static ColForme COLF[COL_MAX]; static int NCOLF, COL_NOTE, COL_K0; static float COL_SOL;
static void colNoterPoints(const V3 *q, int n, V3 c, V3 u, int rond) {
    if (!COL_NOTE || NCOLF >= COL_MAX || n <= 0) return;
    float y0 = q[0].y, y1 = q[0].y; for (int i = 1; i < n; i++) { y0 = fminf(y0, q[i].y); y1 = fmaxf(y1, q[i].y); }
    if (y1 < COL_SOL + COL_BAS || y0 > COL_SOL + COL_HAUT) return;      /* un tapis, un feuillage au-dessus de la tête : on passe */
    float ul = sqrtf(u.x * u.x + u.z * u.z); if (ul < 1e-4f) { u = v3(1, 0, 0); ul = 1; }
    float ux = u.x / ul, uz = u.z / ul, vx = -uz, vz = ux, a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f;
    for (int i = 0; i < n; i++) { float dx = q[i].x - c.x, dz = q[i].z - c.z, a = dx * ux + dz * uz, b = dx * vx + dz * vz;
        a0 = fminf(a0, a); a1 = fmaxf(a1, a); b0 = fminf(b0, b); b1 = fmaxf(b1, b); }
    ColForme *f = &COLF[NCOLF++];
    float am = (a0 + a1) / 2, bm = (b0 + b1) / 2;
    f->cx = c.x + ux * am + vx * bm; f->cz = c.z + uz * am + vz * bm; f->ux = ux; f->uz = uz;
    f->ex = fmaxf((a1 - a0) / 2, .03f); f->ez = fmaxf((b1 - b0) / 2, .03f);
    f->rond = rond && fabsf(f->ex - f->ez) < .2f * fmaxf(f->ex, f->ez); if (f->rond) f->ex = f->ez = fmaxf(f->ex, f->ez);
}
static void colNoter(M4 m, float rx, float ry, int rond) {      /* une forme d'unité (±rx, ±ry, ±rx) posée par m ; rond = 2 : une sphère */
    if (!COL_NOTE) return;
    if (rond == 2) {        /* une sphère : sa coupe à la hauteur du corps (un feuillage haut ne déborde pas sur les cases voisines) */
        V3 c = m4point(m, v3(0, 0, 0)); float r = vlen(vsub(m4point(m, v3(0, 1, 0)), c)), bas = COL_SOL + COL_BAS, haut = COL_SOL + COL_HAUT;
        if (r < 1e-4f || c.y - r > haut || c.y + r < bas) return;
        float k = c.y > haut ? (c.y - haut) / r : c.y < bas ? (bas - c.y) / r : 0; rx *= sqrtf(fmaxf(0, 1 - k * k));
        if (rx < .05f) return;
    }
    V3 q[8]; for (int i = 0; i < 8; i++) q[i] = m4point(m, v3(i & 1 ? rx : -rx, i & 2 ? ry : -ry, i & 4 ? rx : -rx));
    V3 c = m4point(m, v3(0, 0, 0)); colNoterPoints(q, 8, c, vsub(m4point(m, v3(1, 0, 0)), c), rond);
}
/* pour un modèle fait de sommets (un .glb…) : une boîte qui les contient (xyz : 3 flottants par sommet, en coordonnées du monde) */
static void colNoterSommets(const float *xyz, int n, V3 p) {
    if (!COL_NOTE || n <= 0) return;
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    for (int i = 0; i < n; i++) { const float *d = xyz + i * 3; float y = d[1];
        if (y < COL_SOL + COL_BAS - .05f || y > COL_SOL + COL_HAUT + .05f) continue;    /* seulement ce qui est à hauteur du corps */
        x0 = fminf(x0, d[0]); x1 = fmaxf(x1, d[0]); y0 = fminf(y0, y); y1 = fmaxf(y1, y); z0 = fminf(z0, d[2]); z1 = fmaxf(z1, d[2]); }
    if (x0 > x1) return;
    V3 q[2] = {v3(x0, y0, z0), v3(x1, y1, z1)}; colNoterPoints(q, 2, p, v3(1, 0, 0), 0);
}
/* tourner autour de l'axe vertical passant par p les sommets ajoutés depuis n0 (positions et normales), et les empreintes notées */
static void cTourner(Constr *c, int n0, V3 p, float a) {
    float s = sinf(a), k = cosf(a);
    for (int i = n0; i < c->n; i++) { float *d = c->v + (size_t)i * VF, x = d[0] - p.x, z = d[2] - p.z, nx = d[3], nz = d[5];
        d[0] = p.x + x * k + z * s; d[2] = p.z - x * s + z * k; d[3] = nx * k + nz * s; d[5] = -nx * s + nz * k; }
    if (COL_NOTE) for (int i = COL_K0; i < NCOLF; i++) { ColForme *f = &COLF[i]; float x = f->cx - p.x, z = f->cz - p.z, ux = f->ux, uz = f->uz;
        f->cx = p.x + x * k + z * s; f->cz = p.z - x * s + z * k; f->ux = ux * k + uz * s; f->uz = -ux * s + uz * k; }
}
/* les formes qui brillent (« lum »), pendant qu'on construit un décor de la carte : eclairage.h note la lumière qu'elles donnent et
   renvoie le « lumineux » de leurs sommets (négatif : s'allume le soir) ; NULL : rien à noter */
static float (*LUMN)(M4 m, V3 col, float lum);
/* un triangle posé à la main : sans texture */
static void cTri(Constr *c, V3 a, V3 b, V3 d, V3 col, float lum) {
    if (CREC) { CREC_AUTRE++; return; }
    V3 n = vnorm(vcross(vsub(b, a), vsub(d, a)));
    cPointT(c, a, n, col, lum, 0, 0, -1); cPointT(c, b, n, col, lum, 0, 0, -1); cPointT(c, d, n, col, lum, 0, 0, -1);
}
static void cQuad(Constr *c, V3 a, V3 b, V3 d, V3 e, V3 col, float lum) { cTri(c, a, b, d, col, lum); cTri(c, a, d, e, col, lum); }
/* un triangle des formes de base, avec les coordonnées de texture de ses coins (uv[6] : u, v de a, b, d), CTEX, CREP */
static void cTriUV(Constr *c, V3 a, V3 b, V3 d, V3 col, float lum, const float *uv) {
    V3 n = vnorm(vcross(vsub(b, a), vsub(d, a)));
    if (CPEINT > -.5f && CIL >= 0 && CIL < 8 && CPR[CIL][2] > 0) {        /* peinte : la place de la face dans l'image */
        const float *R = CPR[CIL], *B = CIB[CIL]; float q[6];
        for (int k = 0; k < 3; k++) for (int e = 0; e < 2; e++) {
            float lo = B[e], hi = B[e + 2], t = hi - lo > 1e-6f ? (uv[k * 2 + e] - lo) / (hi - lo) : .5f;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            q[k * 2 + e] = (R[e] + .5f + t * (R[e + 2] - 1)) / PEINT_N;
        }
        if (CPBLANC) col = v3(1, 1, 1);
        cPointT(c, a, n, col, lum, q[0], q[1], CPEINT); cPointT(c, b, n, col, lum, q[2], q[3], CPEINT); cPointT(c, d, n, col, lum, q[4], q[5], CPEINT);
        return;
    }
    float r = CREP;
    cPointT(c, a, n, col, lum, uv[0] * r, uv[1] * r, CTEX); cPointT(c, b, n, col, lum, uv[2] * r, uv[3] * r, CTEX);
    cPointT(c, d, n, col, lum, uv[4] * r, uv[5] * r, CTEX);
}
static void cQuadUV(Constr *c, V3 a, V3 b, V3 d, V3 e, V3 col, float lum, const float *uv) {   /* uv[8] : a, b, d, e */
    float t1[6] = {uv[0], uv[1], uv[2], uv[3], uv[4], uv[5]}, t2[6] = {uv[0], uv[1], uv[4], uv[5], uv[6], uv[7]};
    cTriUV(c, a, b, d, col, lum, t1); cTriUV(c, a, d, e, col, lum, t2);
}
/* les longueurs des axes d'une matrice (la texture garde sa taille en mètres) */
static V3 m4axes(M4 m) { return v3(vlen(v3(m.m[0], m.m[1], m.m[2])), vlen(v3(m.m[4], m.m[5], m.m[6])), vlen(v3(m.m[8], m.m[9], m.m[10]))); }

/* formes de base, déformées par une matrice (position, rotation, taille) */
static void cSphere(Constr *c, M4 m, V3 col, float lum, int lon, int lat) {
    colNoter(m, 1, 1, 2);
    if (LUMN && lum > 0) lum = LUMN(m, col, lum);
    if (CREC) { CREC("sphere", m, 1, 1, col, lum, lon, lat); return; }
    V3 L = m4axes(m); float tour = PI * (L.x + L.z), haut = PI * L.y;     /* u : autour, v : du haut vers le bas */
    cIlot(0, 0, 0, tour, haut);
    for (int j = 0; j < lat; j++) for (int i = 0; i < lon; i++) {
        float t0 = PI * j / lat, t1 = PI * (j + 1) / lat, p0 = 2 * PI * i / lon, p1 = 2 * PI * (i + 1) / lon;
#define SP(t, p) m4point(m, v3(sinf(t) * sinf(p), cosf(t), sinf(t) * cosf(p)))
        V3 a = SP(t0, p0), b = SP(t1, p0), d = SP(t1, p1), e = SP(t0, p1);
#undef SP
        float u0 = (float)i / lon * tour, u1 = (float)(i + 1) / lon * tour, v0 = (float)j / lat * haut, v1 = (float)(j + 1) / lat * haut;
        if (j > 0) { float uv[6] = {u0, v0, u0, v1, u1, v0}; cTriUV(c, a, b, e, col, lum, uv); }
        if (j < lat - 1) { float uv[6] = {u0, v1, u1, v1, u1, v0}; cTriUV(c, b, d, e, col, lum, uv); }
    }
}
/* tronc de cône : rayon rb en bas (y = -0.5), rt en haut (y = 0.5) */
static void cTronc(Constr *c, M4 m, float rb, float rt, V3 col, float lum, int seg) {
    colNoter(m, fmaxf(rb, rt), .5f, 1);
    if (LUMN && lum > 0) lum = LUMN(m, col, lum);
    if (CREC) { CREC("cylindre", m, rb, rt, col, lum, seg, 0); return; }
    V3 L = m4axes(m); float tour = PI * (L.x + L.z) * fmaxf(rb, rt), haut = L.y;      /* côté : u autour, v de haut en bas ; fonds : à plat */
    cIlot(1, -rb * L.x, -rb * L.z, rb * L.x, rb * L.z); cIlot(2, -rt * L.x, -rt * L.z, rt * L.x, rt * L.z); cIlot(0, 0, 0, tour, haut);
    for (int i = 0; i < seg; i++) {
        float a0 = 2 * PI * i / seg, a1 = 2 * PI * (i + 1) / seg, u0 = (float)i / seg * tour, u1 = (float)(i + 1) / seg * tour;
        float s0 = sinf(a0), c0 = cosf(a0), s1 = sinf(a1), c1 = cosf(a1);
        V3 b0 = m4point(m, v3(s0 * rb, -0.5f, c0 * rb)), b1 = m4point(m, v3(s1 * rb, -0.5f, c1 * rb));
        V3 h0 = m4point(m, v3(s0 * rt, 0.5f, c0 * rt)), h1 = m4point(m, v3(s1 * rt, 0.5f, c1 * rt));
        V3 cb = m4point(m, v3(0, -0.5f, 0)), ch = m4point(m, v3(0, 0.5f, 0));
        CIL = 0;
        if (rt > 0) { float uv[8] = {u0, haut, u1, haut, u1, 0, u0, 0}; cQuadUV(c, b0, b1, h1, h0, col, lum, uv); }
        else { float uv[6] = {u0, haut, u1, haut, (u0 + u1) / 2, 0}; cTriUV(c, b0, b1, ch, col, lum, uv); }
        CIL = 1; { float uv[6] = {0, 0, s1 * rb * L.x, c1 * rb * L.z, s0 * rb * L.x, c0 * rb * L.z}; cTriUV(c, cb, b1, b0, col, lum, uv); }
        CIL = 2; if (rt > 0) { float uv[6] = {0, 0, s0 * rt * L.x, c0 * rt * L.z, s1 * rt * L.x, c1 * rt * L.z}; cTriUV(c, ch, h0, h1, col, lum, uv); }
    }
}
static void cBoite(Constr *c, M4 m, V3 col, float lum) {
    colNoter(m, 1, 1, 0);
    if (LUMN && lum > 0) lum = LUMN(m, col, lum);
    if (CREC) { CREC("boite", m, 1, 1, col, lum, 0, 0); return; }
    V3 p[8]; for (int i = 0; i < 8; i++) p[i] = m4point(m, v3(i & 1 ? 1 : -1, i & 2 ? 1 : -1, i & 4 ? 1 : -1));
    V3 L = vmul(m4axes(m), 2); float X = L.x, Y = L.y, Z = L.z;     /* chaque face : u le long, v du haut vers le bas */
    /* les îlots de la peinture : une face chacune (0 devant, 1 derrière, 2 et 3 les côtés, 4 dessus, 5 dessous) */
    cIlot(0, 0, 0, X, Y); { float uv[8] = {0, Y, X, Y, X, 0, 0, 0}; cQuadUV(c, p[4], p[5], p[7], p[6], col, lum, uv); }
    cIlot(1, 0, 0, X, Y); { float uv[8] = {0, Y, X, Y, X, 0, 0, 0}; cQuadUV(c, p[1], p[0], p[2], p[3], col, lum, uv); }
    cIlot(2, 0, 0, Z, Y); { float uv[8] = {0, Y, Z, Y, Z, 0, 0, 0}; cQuadUV(c, p[5], p[1], p[3], p[7], col, lum, uv); }
    cIlot(3, 0, 0, Z, Y); { float uv[8] = {0, Y, Z, Y, Z, 0, 0, 0}; cQuadUV(c, p[0], p[4], p[6], p[2], col, lum, uv); }
    cIlot(4, 0, 0, X, Z); { float uv[8] = {0, Z, X, Z, X, 0, 0, 0}; cQuadUV(c, p[6], p[7], p[3], p[2], col, lum, uv); }
    cIlot(5, 0, 0, X, Z); { float uv[8] = {0, 0, X, 0, X, Z, 0, Z}; cQuadUV(c, p[0], p[1], p[5], p[4], col, lum, uv); }
}
/* prisme (toit, tente) : arête en haut (y = 1) le long de z, base de x = −1 à 1 en y = −1, de z = −1 à 1 */
static void cPrisme(Constr *c, M4 m, V3 col, float lum) {
    colNoter(m, 1, 1, 0);
    if (LUMN && lum > 0) lum = LUMN(m, col, lum);
    if (CREC) { CREC("prisme", m, 1, 1, col, lum, 0, 0); return; }
    V3 a = m4point(m, v3(-1, -1, 1)), b = m4point(m, v3(1, -1, 1)), h = m4point(m, v3(0, 1, 1));
    V3 a2 = m4point(m, v3(-1, -1, -1)), b2 = m4point(m, v3(1, -1, -1)), h2 = m4point(m, v3(0, 1, -1));
    V3 L = vmul(m4axes(m), 2); float X = L.x, Y = L.y, Z = L.z, P = vlen(vsub(h, a));     /* P : la longueur d'une pente */
    { float uv[6] = {0, Y, X, Y, X / 2, 0}; cIlot(0, 0, 0, X, Y); cTriUV(c, a, b, h, col, lum, uv); cIlot(1, 0, 0, X, Y); cTriUV(c, b2, a2, h2, col, lum, uv); }  /* les deux bouts */
    { float uv[8] = {0, P, Z, P, Z, 0, 0, 0}; cIlot(2, 0, 0, Z, P); cQuadUV(c, a2, a, h, h2, col, lum, uv); cIlot(3, 0, 0, Z, P); cQuadUV(c, b, b2, h2, h, col, lum, uv); }   /* les pentes */
    { float uv[8] = {0, 0, Z, 0, Z, X, 0, X}; cIlot(4, 0, 0, Z, X); cQuadUV(c, a, a2, b2, b, col, lum, uv); }                                    /* le dessous */
}
static M4 transfo(V3 pos, V3 rotDeg, V3 taille) {
    M4 r = m4mul(m4rotZ(rotDeg.z * PI / 180), m4mul(m4rotY(rotDeg.y * PI / 180), m4rotX(rotDeg.x * PI / 180)));
    return m4mul(m4trans(pos), m4mul(r, m4echelle(taille)));
}
static Mesh envoyer(Constr *c) {
    Mesh m = {0, c->n};
    glGenBuffers(1, &m.vbo); glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * VF * c->n, c->v, GL_STATIC_DRAW);
    free(c->v); c->v = NULL; c->n = c->cap = 0;
    return m;
}
static void ombreOublier(GLuint vbo);     /* (plus bas : les dessins retenus pour les ombres) */
static void liberer(Mesh *m) { if (m->vbo) { ombreOublier(m->vbo); glDeleteBuffers(1, &m->vbo); } if (m->ibo) glDeleteBuffers(1, &m->ibo); m->vbo = m->ibo = 0; m->n = 0; }
/* un maillage avec squelette (VFOS flottants par coin) vers la carte graphique : deux coins pareils ne font qu'un sommet. La console ne plie
   alors que 10 000 sommets pour un personnage de 14 000 triangles, au lieu de 43 000 ; au-delà de 65 535 sommets, il reste tel quel. */
static Mesh envoyerOs(const float *v, int n) {
    Mesh m = {0, n, 0}; int cap = 1024, nu = 0; while (cap < n * 2) cap *= 2;
    int *table = (int *)malloc(sizeof(int) * (size_t)cap); GLushort *idx = (GLushort *)malloc(sizeof(GLushort) * (size_t)(n + 1)); float *u = (float *)malloc(sizeof(float) * VFOS * (size_t)(n + 1));
    int ok = table && idx && u; if (ok) memset(table, 0xff, sizeof(int) * (size_t)cap);
    for (int i = 0; i < n && ok; i++) {
        const float *s = v + (size_t)i * VFOS; unsigned h = 2166136261u; for (int k = 0; k < VFOS; k++) { unsigned b; memcpy(&b, s + k, 4); h = (h ^ b) * 16777619u; h ^= h >> 15; }
        int q = (int)(h & (unsigned)(cap - 1)); while (table[q] >= 0 && memcmp(u + (size_t)table[q] * VFOS, s, sizeof(float) * VFOS)) q = (q + 1) & (cap - 1);
        if (table[q] < 0) { if (nu >= 65535) { ok = 0; break; } memcpy(u + (size_t)nu * VFOS, s, sizeof(float) * VFOS); table[q] = nu++; }
        idx[i] = (GLushort)table[q];
    }
    glGenBuffers(1, &m.vbo); glBindBuffer(GL_ARRAY_BUFFER, m.vbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(float) * VFOS * (size_t)(ok ? nu : n)), ok ? u : v, GL_STATIC_DRAW);
    if (ok && n) { glGenBuffers(1, &m.ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(sizeof(GLushort) * (size_t)n), idx, GL_STATIC_DRAW); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); }
    free(table); free(idx); free(u); return m;
}
static void dessinerTriangles(GLuint ibo, int n) {
    if (!ibo) { glDrawArrays(GL_TRIANGLES, 0, n); return; }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, (void *)0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}
/* « Personnages et Animones » de la page Qualité des options (menus.h) : au maximum, tous leurs détails, à toute distance */
enum { PD_LEGER, PD_EQUILIBRE, PD_MAX };
static int PERSO_DETAIL = PD_MAX;

/* ---- la scène : lumière, brume, caméra ---- */
typedef struct { V3 ciel, cielHaut, sol, soleil, soleilC, brume; float brumeProche, brumeLoin, nuit; } Ambiance;
static M4 VP; static V3 CAM;
static float TEMPS;

/* les 6 plans du champ de vision (gauche, droite, bas, haut, près, loin), tirés de VP : ax + by + cz + d >= 0 dedans */
static float PLANS[6][4];
static void plansCalculer(void) {
    for (int i = 0; i < 6; i++) {
        int ligne = i / 2; float sg = (i & 1) ? -1.f : 1.f;
        for (int k = 0; k < 4; k++) PLANS[i][k] = VP.m[k * 4 + 3] + sg * VP.m[k * 4 + ligne];
    }
}
/* une boîte (min, max) est-elle au moins en partie dans le champ ? */
/* une boîte à l'image : dans le champ de la caméra, et pas entièrement noyée dans le brouillard (tout y a déjà sa couleur ; la nuit, les fenêtres
   éclairées se voient encore un peu plus loin) */
static float BRUME_FIN;
static int boiteVisible(V3 mn, V3 mx) {
    { float x = fmaxf(fmaxf(mn.x - CAM.x, CAM.x - mx.x), 0), z = fmaxf(fmaxf(mn.z - CAM.z, CAM.z - mx.z), 0), l = BRUME_FIN; if (l > 0 && x * x + z * z > l * l) return 0; }
    for (int i = 0; i < 6; i++) {
        const float *p = PLANS[i];
        V3 v = v3(p[0] >= 0 ? mx.x : mn.x, p[1] >= 0 ? mx.y : mn.y, p[2] >= 0 ? mx.z : mn.z);   /* le coin le plus « dedans » */
        if (p[0] * v.x + p[1] * v.y + p[2] * v.z + p[3] < 0) return 0;
    }
    return 1;
}

/* ---- les blocs : une grande scène découpée en morceaux, pour ne dessiner que ce qui se voit ---- */
typedef struct { Mesh m; V3 mn, mx; } Bloc;
/* répartit les triangles de c dans des blocs carrés de « taille » mètres (selon leur centre) ; c est vidé */
static int decouperEnBlocs(Constr *c, float taille, Bloc *blocs, int max, int nx, int nz) {
    int n = nx * nz; if (n > max) n = max;
    Constr *parts = (Constr *)calloc((size_t)n, sizeof(Constr));
    for (int t = 0; t + 2 < c->n; t += 3) {
        float *v = c->v + (size_t)t * VF;
        float cx = (v[0] + v[VF] + v[2 * VF]) / 3, cz = (v[2] + v[VF + 2] + v[2 * VF + 2]) / 3;
        int bx = (int)clampf(floorf(cx / taille), 0, nx - 1), bz = (int)clampf(floorf(cz / taille), 0, nz - 1), b = bz * nx + bx;
        if (b >= n) b = n - 1;
        for (int k = 0; k < 3; k++) { float *d = v + k * VF; cPointT(&parts[b], v3(d[0], d[1], d[2]), v3(d[3], d[4], d[5]), v3(d[6], d[7], d[8]), d[9], d[10], d[11], d[12]); }
    }
    int nb = 0;
    for (int b = 0; b < n; b++) {
        if (!parts[b].n) continue;
        Bloc *bl = &blocs[nb++]; bl->mn = v3(1e9f, 1e9f, 1e9f); bl->mx = v3(-1e9f, -1e9f, -1e9f);
        for (int i = 0; i < parts[b].n; i++) {
            float *d = parts[b].v + (size_t)i * VF;
            bl->mn = v3(fminf(bl->mn.x, d[0]), fminf(bl->mn.y, d[1]), fminf(bl->mn.z, d[2]));
            bl->mx = v3(fmaxf(bl->mx.x, d[0]), fmaxf(bl->mx.y, d[1]), fmaxf(bl->mx.z, d[2]));
        }
        bl->mx.y += 0.3f;   /* les vagues de l'eau et les feuilles qui bougent */
        bl->m = envoyer(&parts[b]);
    }
    free(parts); free(c->v); c->v = NULL; c->n = c->cap = 0;
    return nb;
}

/* la lumière de l'Animone qui éclaire (grottes) : posée avant scene3D, oubliée après ; LAMPE_NOIR : 1 = la grotte est toute noire autour */
static V3 LAMPE, LAMPE_C; static float LAMPE_R, LAMPE_NOIR;
/* la nature (nature.h) : pareil, posée par natureScene avant scene3D ; à 0 (combat, aperçus…) rien ne bouge */
static struct { float vent[4], pousse[NPOUSSE][4], nuages[3], voile[3]; } NATV;
static float SCENE_COUPE = -1000; static Ambiance SCENE_A;      /* SCENE_A : la lumière de la scène en cours (l'eau, les nuages) */
/* les ombres et les lumières de la scène (eclairage.h les prépare juste avant scene3D ; à zéro ensuite : un portrait, un aperçu n'en ont pas) */
static struct {
    M4 m; float decor, persos, force, dx, dy, dk;      /* la carte d'ombre : sa matrice (−1 à 1, z de 0 à 1) ; présentes ou non ; leur force ; celle des personnages dans la même */
    float lx, lz, lk, lum, ly, allume;                 /* la carte des lumières : son coin, 1 / sa taille, sa force, la hauteur du sol ; l'heure des vitres (0 le jour, 1 le soir) */
    GLuint texO, texL; int note;                       /* note : les dessins de cette scène sont retenus pour l'ombre de l'image suivante */
} ECL = {.allume = 1};
/* ce qui porte une ombre et bouge (personnages, Animones, coffres…) : retenu en le dessinant, redessiné vu du soleil à l'image
   suivante (une image de retard ne se voit pas ; aucun écran n'a rien à faire pour avoir ses ombres) */
#define OMB_NOTE 160
typedef struct { GLuint vbo, ibo; int n, nos, os; M4 m; } OmbNote;
static OmbNote OMBN[OMB_NOTE]; static int NOMBN; static float OMBOS[OMB_NOTE * 16 * 12]; static int NOMBOS;
static V3 OMB_C; static float OMB_R = 9; static int OMB_FIXE;       /* autour de qui, jusqu'où ; OMB_FIXE : retenir aussi ce qui n'est pas déplacé (l'arène) */
static void ombreNoter(const Mesh *m, const M4 *t, const float *os, int nos, float r, float alpha) {
    if (alpha < .95f || r > 1.25f || m->n < 60 || NOMBN >= OMB_NOTE) return;           /* une lueur, un effet, un œil : pas d'ombre */
    if (!OMB_FIXE && !t->m[12] && !t->m[14]) return;                                   /* un morceau de la carte : il a déjà la sienne */
    if (!(fabsf(t->m[12] - OMB_C.x) < OMB_R && fabsf(t->m[14] - OMB_C.z) < OMB_R)) return;
    if (os && NOMBOS + nos * 12 > (int)(sizeof OMBOS / sizeof *OMBOS)) return;
    OmbNote *o = &OMBN[NOMBN++]; o->vbo = m->vbo; o->ibo = m->ibo; o->n = m->n; o->m = *t; o->nos = os ? nos : 0; o->os = NOMBOS;
    if (os) { memcpy(OMBOS + NOMBOS, os, sizeof(float) * 12 * nos); NOMBOS += nos * 12; }
}
static void ombreOublier(GLuint vbo) { for (int i = 0; i < NOMBN; i++) if (OMBN[i].vbo == vbo) OMBN[i].n = 0; }
static void scene3D(M4 vue, M4 proj, V3 cam, const Ambiance *a) {
    VP = m4mul(proj, vue); CAM = cam; SCENE_A = *a; BRUME_FIN = a->brumeLoin * (a->nuit > .2f ? 1.4f : 1); plansCalculer();
    for (int k = 1; k >= 0; k--) {   /* les deux programmes 3D reçoivent la même scène ; on finit sur P3 */
        Uniformes3D *u = k ? &U3OS : &U3;
        glUseProgram(k ? P3OS : P3);
        glUniformMatrix4fv(u->vp, 1, GL_FALSE, VP.m);
        glUniform3f(u->soleil, a->soleil.x, a->soleil.y, a->soleil.z); glUniform3f(u->soleilC, a->soleilC.x, a->soleilC.y, a->soleilC.z);
        glUniform3f(u->ciel, a->ciel.x, a->ciel.y, a->ciel.z); glUniform3f(u->sol, a->sol.x, a->sol.y, a->sol.z);
        glUniform3f(u->brume, a->brume.x, a->brume.y, a->brume.z); glUniform2f(u->brumeD, a->brumeProche, a->brumeLoin);
        glUniform3f(u->cam, cam.x, cam.y, cam.z); glUniform1f(u->nuit, a->nuit); glUniform1f(u->brut, 0);
        glUniform1f(u->coupe, SCENE_COUPE); glUniform3f(u->voile, NATV.voile[0], NATV.voile[1], NATV.voile[2]);
        glUniformMatrix4fv(u->ombreM, 1, GL_FALSE, ECL.m.m); glUniform4f(u->ombreF, ECL.decor, ECL.persos, ECL.force, 0); glUniform3f(u->ombreD, ECL.dx, ECL.dy, ECL.dk);
        glUniform4f(u->lumM, ECL.lx, ECL.lz, ECL.lk, ECL.lum); glUniform1f(u->lumY, ECL.ly); glUniform1f(u->allume, ECL.allume);
        glUniform4f(u->peint, PEINT.r, PEINT.j, PEINT.b, PEINT.on && !k);      /* les personnages et les Animones gardent leurs couleurs */
        glUniform4f(u->lampe, LAMPE.x, LAMPE.y, LAMPE.z, LAMPE_R); glUniform4f(u->lampeC, LAMPE_C.x, LAMPE_C.y, LAMPE_C.z, LAMPE_NOIR);
    }
    glUniform4fv(U3.vent, 1, NATV.vent); glUniform4fv(U3.pousse, NPOUSSE, NATV.pousse[0]); glUniform3fv(U3.nuages, 1, NATV.nuages); glUniform4f(U3.brins, 0, 0, 0, 0);   /* (P3) */
    memset(&NATV, 0, sizeof NATV);
    if (SOLA_TEX) { glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, SOLA_TEX); glActiveTexture(GL_TEXTURE0); }      /* les sols extérieurs (sols.h) */
    if (ECL.texO || ECL.texL) { glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, ECL.texO); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, ECL.texL); glActiveTexture(GL_TEXTURE0); }
    ECL.note = ECL.persos > 0; ECL.decor = ECL.persos = ECL.lum = 0; ECL.allume = 1;      /* posés avant chaque scène du monde ou du combat (eclairage.h) */
    LAMPE_R = 0;
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glEnable(GL_CULL_FACE); glCullFace(GL_BACK); glFrontFace(GL_CCW);
}
static M4 DESSIN_AUTOUR; static int DESSIN_AUTOUR_ON;     /* un objet tourné dans l'atelier (histoireDessiner3D) */
static void dessiner(const Mesh *m, M4 modele, float r, float g, float b, float alpha) {
    if (!m->vbo || !m->n) return;
    if (DESSIN_AUTOUR_ON) modele = m4mul(DESSIN_AUTOUR, modele);
    if (ECL.note) ombreNoter(m, &modele, NULL, 0, r, alpha);
    glUseProgram(P3);
    glUniformMatrix4fv(U3.m, 1, GL_FALSE, modele.m); glUniform4f(U3.teinte, r, g, b, alpha);
    glBindBuffer(GL_ARRAY_BUFFER, m->vbo);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, TEX_MODELES);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2); glEnableVertexAttribArray(5);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, VF * 4, (void *)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, VF * 4, (void *)12);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, VF * 4, (void *)24);
    glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, VF * 4, (void *)40);
    glDrawArrays(GL_TRIANGLES, 0, m->n);
    glDisableVertexAttribArray(5);
    STATS.appels++; STATS.triangles += m->n / 3;
}
static void dessinerM(const Mesh *m, M4 modele) { dessiner(m, modele, 1, 1, 1, 1); }
/* un maillage avec squelette (VFOS flottants par sommet : ceux de dessiner + 4 os + 4 poids) ; os : 12 flottants par os */
static void dessinerOs(const Mesh *m, M4 modele, const float *os, int nos, float r, float g, float b, float alpha) {
    if (!m->vbo || !m->n) return;
    if (ECL.note) ombreNoter(m, &modele, os, nos, r, alpha);
    glUseProgram(P3OS);
    glUniformMatrix4fv(U3OS.m, 1, GL_FALSE, modele.m); glUniform4f(U3OS.teinte, r, g, b, alpha);
    glUniform4fv(U3OS.os, nos * 3, os);
    glBindBuffer(GL_ARRAY_BUFFER, m->vbo);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, TEX_MODELES);
    for (int i = 0; i < 6; i++) glEnableVertexAttribArray(i);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)12);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)24);
    glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)40);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)52);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, VFOS * 4, (void *)68);
    dessinerTriangles(m->ibo, m->n);
    STATS.appels++; STATS.triangles += m->n / 3;
    glDisableVertexAttribArray(3); glDisableVertexAttribArray(4); glDisableVertexAttribArray(5);
    glUseProgram(P3);
}

/* les couleurs des prochains modèles à squelette (variantes.h) : une matrice 3 x 3 ; NULL = inchangées */
static void couleurMatrice(const float *m) {
    static const float ID[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    glUseProgram(P3OS); glUniformMatrix3fv(U3OS.couleur, 1, GL_FALSE, m ? m : ID); glUseProgram(P3);
}

/* l'ombre ronde sous les personnages et les Animones */
static Mesh OMBRE;
static void dessinerOmbre(V3 p, float r) {
    glUseProgram(P3); glUniform1f(U3.brut, 1);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    dessiner(&OMBRE, m4mul(m4trans(v3(p.x, p.y + 0.02f, p.z)), m4echelle(v3(r, 1, r))), 0.1f, 0.12f, 0.08f, ECL.note ? .14f : 0.32f);      /* avec une vraie ombre : juste un peu de sombre sous les pieds */
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glUniform1f(U3.brut, 0);
}

static void renduInit(void) {
    P3 = programme(VS3D, FS3D, 0); P3OS = programme(VS3D_OS, FS3D, 0); P2 = programme(VS2D, FS2D, 1);
    for (int k = 0; k < 2; k++) {
        GLuint p = k ? P3OS : P3; Uniformes3D *u = k ? &U3OS : &U3;
#define U(n) glGetUniformLocation(p, n)
        u->vp = U("uVP"); u->m = U("uM"); u->vent = U("uVent"); u->pousse = U("uPousse"); u->nuages = U("uNuages"); u->brins = U("uBrins"); u->coupe = U("uCoupe"); u->voile = U("uVoile"); u->soleil = U("uSoleil"); u->soleilC = U("uSoleilC");
        u->ciel = U("uCiel"); u->sol = U("uSol"); u->brume = U("uBrume"); u->brumeD = U("uBrumeD"); u->cam = U("uCam"); u->teinte = U("uTeinte");
        u->brut = U("uBrut"); u->nuit = U("uNuit"); u->os = U("uOs"); u->lampe = U("uLampe"); u->lampeC = U("uLampeC");
        u->ombreM = U("uOmbreM"); u->ombreF = U("uOmbreF"); u->ombreD = U("uOmbreD"); u->lumM = U("uLumM"); u->lumY = U("uLumY"); u->allume = U("uAllume"); u->peint = U("uPeint");
        glUseProgram(p); glUniform1i(U("uAtlas"), 0); glUniform1i(U("uOmbreT"), 1); glUniform1i(U("uLumT"), 2); glUniform1i(U("uSols"), 3);
#undef U
    }
    U3OS.couleur = glGetUniformLocation(P3OS, "uCouleur"); couleurMatrice(NULL);
    U2proj = glGetUniformLocation(P2, "uP");
    Constr c = {0};
    for (int i = 0; i < 20; i++) {
        float a0 = 2 * PI * i / 20, a1 = 2 * PI * (i + 1) / 20;
        cTri(&c, v3(0, 0, 0), v3(sinf(a0), 0, cosf(a0)), v3(sinf(a1), 0, cosf(a1)), v3(1, 1, 1), 0);
    }
    OMBRE = envoyer(&c);
}
