/* plat.h — ce qui dépend de la plateforme : dossiers, lecture des fichiers, fenêtre OpenGL ES */
#pragma once
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>

#ifdef __SWITCH__
#include <switch.h>
#define CONTENU_DIR "romfs:/"              /* le contenu est rangé dans le .nro (romfs) */
#elif defined(__ANDROID__)
#define CONTENU_DIR "contenu/"             /* dans les « assets » de l'APK */
#else
#define CONTENU_DIR "contenu/"
#endif

#include <SDL_opengles2.h>

static char DATA_DIR[512];                 /* là où l'on écrit la sauvegarde, finit par '/' */
static char CONTENU[512] = CONTENU_DIR;    /* sur PC : ANIMONE3D_CONTENU=<dossier> pour en essayer un autre */
static SDL_Window *WIN;
static SDL_GLContext GLCTX;
static int ECR_L = 1280, ECR_H = 720;      /* taille de l'écran en pixels */

static void platMkdirP(const char *path) {
    char tmp[600]; snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++)
        if (*p == '/' && p[-1] != ':' && p[-1] != '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
}
static void platInit(void) {
#ifdef __SWITCH__
    romfsInit();
    snprintf(DATA_DIR, sizeof DATA_DIR, "sdmc:/switch/animone3d/");
#elif defined(__ANDROID__)
    const char *p = SDL_AndroidGetInternalStoragePath();
    snprintf(DATA_DIR, sizeof DATA_DIR, "%s/", p ? p : ".");
#else
    const char *e = getenv("ANIMONE3D_DATA");
    snprintf(DATA_DIR, sizeof DATA_DIR, "%s/", e ? e : "animone3d_data");
    const char *c = getenv("ANIMONE3D_CONTENU");
    if (c) snprintf(CONTENU, sizeof CONTENU, "%s/", c);
#endif
    platMkdirP(DATA_DIR);
}

/* lit un fichier entier (SDL_RWops : marche avec romfs, la carte SD et les assets Android) ; finit par un 0 */
static char *lireFichier(const char *chemin, size_t *taille) {
    SDL_RWops *rw = SDL_RWFromFile(chemin, "rb"); if (!rw) return NULL;
    Sint64 n = SDL_RWsize(rw);
    size_t cap = n > 0 ? (size_t)n : 65536, lu = 0;
    char *b = (char *)malloc(cap + 1);
    for (;;) {
        if (lu == cap) { cap *= 2; b = (char *)realloc(b, cap + 1); }
        size_t r = SDL_RWread(rw, b + lu, 1, cap - lu);
        if (r == 0) break;
        lu += r;
    }
    SDL_RWclose(rw); b[lu] = 0; if (taille) *taille = lu;
    return b;
}
static char *lireContenu(const char *nom, size_t *taille) {
    char p[700]; snprintf(p, sizeof p, "%s%s", CONTENU, nom); return lireFichier(p, taille);
}
static int ecrireDonnee(const char *nom, const char *texte) {
    char p[700], t[710]; snprintf(p, sizeof p, "%s%s", DATA_DIR, nom); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb"); if (!f) return 0;
    size_t n = strlen(texte), ok = fwrite(texte, 1, n, f) == n;
    fclose(f);
    if (!ok) { remove(t); return 0; }
    remove(p); return rename(t, p) == 0;
}
static char *lireDonnee(const char *nom) {
    char p[700]; snprintf(p, sizeof p, "%s%s", DATA_DIR, nom); return lireFichier(p, NULL);
}

/* la fenêtre et OpenGL ES 2 (le même code de dessin sur PC, Switch et Android) */
static int platFenetre(int cache) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    Uint32 fl = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (cache ? SDL_WINDOW_HIDDEN : 0);
#if defined(__ANDROID__)
    fl |= SDL_WINDOW_FULLSCREEN;
#endif
    WIN = SDL_CreateWindow("Animone 3D", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, fl);
    if (!WIN) { SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16); WIN = SDL_CreateWindow("Animone 3D", 0, 0, 1280, 720, fl); }
    if (!WIN) { SDL_Log("fenêtre : %s", SDL_GetError()); return 0; }
    GLCTX = SDL_GL_CreateContext(WIN);
    if (!GLCTX) { SDL_Log("OpenGL ES 2 : %s", SDL_GetError()); return 0; }
    SDL_GL_SetSwapInterval(1);
    SDL_GL_GetDrawableSize(WIN, &ECR_L, &ECR_H);
    SDL_Log("OpenGL : %s / %s", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    return 1;
}
