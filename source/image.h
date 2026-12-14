/* image.h — les images 2D dans la scène 3D (cahier des charges, « repli 2D ») :
   si le modèle 3D d'un Animone manque ou ne se charge pas, son image (contenu/animones2d/<id>.png) est posée sur un
   panneau debout, tourné vers la caméra, pour qu'un modèle absent ne bloque jamais une partie.
   Les images des Animones qui ont un modèle sont rendues depuis le modèle (ANIMONE3D_ICONES, voir iconesEcrire). */
#pragma once
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "stb_image.h"
#if !defined(__SWITCH__) && !defined(__ANDROID__)
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#endif

typedef struct { GLuint tex; int l, h; } Image;

/* lit contenu/<nom> (PNG) dans une texture ; tex = 0 si le fichier manque ou n'est pas lisible */
static Image imageCharger(const char *nom) {
    Image im = {0, 0, 0};
    size_t n = 0; unsigned char *f = (unsigned char *)lireContenu(nom, &n);
    if (!f) return im;
    int c; unsigned char *px = stbi_load_from_memory(f, (int)n, &im.l, &im.h, &c, 4);
    free(f);
    if (!px) { SDL_Log("image %s : %s", nom, stbi_failure_reason()); im.l = im.h = 0; return im; }
    glGenTextures(1, &im.tex); glBindTexture(GL_TEXTURE_2D, im.tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, im.l, im.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    stbi_image_free(px);
    return im;
}

/* ---- le panneau : un carré texturé, debout, tourné vers la caméra ---- */
static const char *VS_PAN =
    "attribute vec3 aP; attribute vec2 aT; uniform mat4 uVP; uniform mat4 uM; varying vec2 vT;\n"
    "void main(){ vT = aT; gl_Position = uVP * uM * vec4(aP,1.0); }\n";
static const char *FS_PAN =
    "precision mediump float; varying vec2 vT; uniform sampler2D uTex; uniform vec4 uTeinte;\n"
    "void main(){ vec4 c = texture2D(uTex, vT); if (c.a < 0.5) discard; gl_FragColor = vec4(c.rgb * uTeinte.rgb, uTeinte.a); }\n";
static GLuint PPAN, PAN_VBO; static GLint PAN_VP, PAN_M, PAN_TEINTE;

static void imageInit(void) {
    GLuint p = glCreateProgram();
    glAttachShader(p, compiler(GL_VERTEX_SHADER, VS_PAN)); glAttachShader(p, compiler(GL_FRAGMENT_SHADER, FS_PAN));
    glBindAttribLocation(p, 0, "aP"); glBindAttribLocation(p, 1, "aT"); glLinkProgram(p);
    PPAN = p; PAN_VP = glGetUniformLocation(p, "uVP"); PAN_M = glGetUniformLocation(p, "uM"); PAN_TEINTE = glGetUniformLocation(p, "uTeinte");
    /* le carré : de -0.5 à 0.5 en x, de 0 à 1 en y (les pieds au sol) */
    float v[] = {-.5f, 0, 0, 0, 1,  .5f, 0, 0, 1, 1,  .5f, 1, 0, 1, 0,  -.5f, 0, 0, 0, 1,  .5f, 1, 0, 1, 0,  -.5f, 1, 0, 0, 0};
    glGenBuffers(1, &PAN_VBO); glBindBuffer(GL_ARRAY_BUFFER, PAN_VBO); glBufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_STATIC_DRAW);
}
/* l'image debout en p (ses pieds), haute de h mètres, tournée vers la caméra (autour de l'axe vertical) */
static void dessinerPanneau(const Image *im, V3 p, float h, float r, float g, float b, float alpha) {
    if (!im->tex) return;
    V3 vers = vsub(CAM, p); vers.y = 0; vers = vlen(vers) > 1e-4f ? vnorm(vers) : v3(0, 0, 1);
    V3 droite = v3(vers.z, 0, -vers.x);
    float l = h * im->l / (float)(im->h ? im->h : 1);
    M4 m = m4id();
    m.m[0] = droite.x * l; m.m[1] = 0; m.m[2] = droite.z * l;
    m.m[4] = 0; m.m[5] = h; m.m[6] = 0;
    m.m[8] = vers.x; m.m[9] = 0; m.m[10] = vers.z;
    m.m[12] = p.x; m.m[13] = p.y; m.m[14] = p.z;
    glUseProgram(PPAN);
    glUniformMatrix4fv(PAN_VP, 1, GL_FALSE, VP.m); glUniformMatrix4fv(PAN_M, 1, GL_FALSE, m.m); glUniform4f(PAN_TEINTE, r, g, b, alpha);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, im->tex);
    glDisable(GL_CULL_FACE);
    glBindBuffer(GL_ARRAY_BUFFER, PAN_VBO);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glDisableVertexAttribArray(2);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void *)12);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    STATS.appels++; STATS.triangles += 2; STATS.panneaux++;
    glEnable(GL_CULL_FACE); glUseProgram(P3);
}
