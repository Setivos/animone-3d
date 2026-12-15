/* plat.h — ce qui dépend de la plateforme : dossiers, lecture des fichiers, réseau (HTTP), fenêtre OpenGL ES */
#pragma once
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>

#ifdef __SWITCH__
#include <switch.h>
#include <curl/curl.h>
#define CONTENU_DIR "romfs:/"              /* le contenu est rangé dans le .nro (romfs) */
#elif defined(__ANDROID__)
#include <jni.h>
#define CONTENU_DIR "contenu/"             /* dans les « assets » de l'APK */
#else
#include <curl/curl.h>
#define CONTENU_DIR "contenu/"
#endif

#include <SDL_opengles2.h>

static char DATA_DIR[512];                 /* là où l'on écrit la sauvegarde, finit par '/' */
static char CONTENU[512] = CONTENU_DIR;    /* sur PC : ANIMONE3D_CONTENU=<dossier> pour en essayer un autre */
static SDL_Window *WIN;
static SDL_GLContext GLCTX;
static int ECR_L = 1280, ECR_H = 720;      /* taille de l'écran en pixels */
static int LISSAGE = 4, LISSAGE_OBTENU;    /* le lissage des bords (MSAA) : demandé (options), obtenu de la console */

static void platMkdirP(const char *path) {
    char tmp[600]; snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++)
        if (*p == '/' && p[-1] != ':' && p[-1] != '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
}
static void platInit(void) {
#ifdef __SWITCH__
    romfsInit(); socketInitializeDefault();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    snprintf(DATA_DIR, sizeof DATA_DIR, "sdmc:/switch/animone3d/");
#elif defined(__ANDROID__)
    const char *p = SDL_AndroidGetInternalStoragePath();
    snprintf(DATA_DIR, sizeof DATA_DIR, "%s/", p ? p : ".");
#else
    const char *e = getenv("ANIMONE3D_DATA");
    snprintf(DATA_DIR, sizeof DATA_DIR, "%s/", e ? e : "animone3d_data");
    const char *c = getenv("ANIMONE3D_CONTENU");
    if (c) snprintf(CONTENU, sizeof CONTENU, "%s/", c);
    curl_global_init(CURL_GLOBAL_DEFAULT);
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
/* un fichier du contenu : d'abord la copie venue du NAS (nas.h), sinon celui qui est dans le jeu */
static int CONTENU_NAS = 1;                /* 0 : ignorer la copie du NAS (tests) */
static char *lireContenu(const char *nom, size_t *taille) {
    char p[700];
    if (CONTENU_NAS) { snprintf(p, sizeof p, "%snas/%s", DATA_DIR, nom); char *t = lireFichier(p, taille); if (t) return t; }
    snprintf(p, sizeof p, "%s%s", CONTENU, nom); return lireFichier(p, taille);
}
/* écrit un fichier binaire dans le dossier des données (en passant par un .tmp : jamais de fichier à moitié écrit) */
static int ecrireOctets(const char *nom, const void *d, size_t n) {
    char p[700], t[710]; snprintf(p, sizeof p, "%s%s", DATA_DIR, nom); snprintf(t, sizeof t, "%s.tmp", p);
    platMkdirP(p);
    FILE *f = fopen(t, "wb"); if (!f) return 0;
    int ok = fwrite(d, 1, n, f) == n; ok &= fclose(f) == 0;
    if (!ok) { remove(t); return 0; }
    remove(p); return rename(t, p) == 0;
}

/* ---- réseau : une requête GET ou POST (curl sur PC et Switch, Java sur Android : Animone3DActivity.httpGet / httpPost) ---- */
typedef struct { unsigned char *d; size_t n, cap; } NetBuf;
#ifndef __ANDROID__
static size_t netEcrire(char *ptr, size_t sz, size_t nm, void *ud) {
    NetBuf *b = (NetBuf *)ud; size_t n = sz * nm;
    if (b->n + n + 1 > b->cap) {
        size_t cap = (b->n + n + 1) * 2; unsigned char *nd = (unsigned char *)realloc(b->d, cap);
        if (!nd) return 0;
        b->d = nd; b->cap = cap;
    }
    memcpy(b->d + b->n, ptr, n); b->n += n; b->d[b->n] = 0; return n;
}
#endif
/* corps == NULL : GET ; sinon POST de ce texte (JSON). Renvoie les données (à libérer avec free, finies par un 0) si le
   serveur répond 2xx, sinon NULL. Peut être appelée depuis un autre fil que celui du jeu (en_ligne.h). */
static unsigned char *httpRequete(const char *url, const char *corps, size_t *taille, int delai) {
#ifdef __ANDROID__
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();      /* (SDL attache le fil à Java s'il ne l'est pas encore) */
    jobject act = (jobject)SDL_AndroidGetActivity();
    if (!env || !act) return NULL;
    unsigned char *out = NULL;
    jclass cls = (*env)->GetObjectClass(env, act);
    jmethodID mid = corps ? (*env)->GetStaticMethodID(env, cls, "httpPost", "(Ljava/lang/String;[BI)[B")
                          : (*env)->GetStaticMethodID(env, cls, "httpGet", "(Ljava/lang/String;I)[B");
    if (mid) {
        jstring ju = (*env)->NewStringUTF(env, url);
        jbyteArray arr, envoi = NULL;
        if (corps) {
            jsize n = (jsize)strlen(corps); envoi = (*env)->NewByteArray(env, n);
            if (envoi) (*env)->SetByteArrayRegion(env, envoi, 0, n, (const jbyte *)corps);
            arr = (jbyteArray)(*env)->CallStaticObjectMethod(env, cls, mid, ju, envoi, (jint)delai);
        } else arr = (jbyteArray)(*env)->CallStaticObjectMethod(env, cls, mid, ju, (jint)delai);
        if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); arr = NULL; }
        if (envoi) (*env)->DeleteLocalRef(env, envoi);
        if (arr) {
            jsize n = (*env)->GetArrayLength(env, arr);
            out = (unsigned char *)malloc((size_t)n + 1);
            if (out) { (*env)->GetByteArrayRegion(env, arr, 0, n, (jbyte *)out); out[n] = 0; if (taille) *taille = (size_t)n; }
            (*env)->DeleteLocalRef(env, arr);
        }
        (*env)->DeleteLocalRef(env, ju);
    } else if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
    return out;
#else
    CURL *c = curl_easy_init(); if (!c) return NULL;
    NetBuf b = {NULL, 0, 0};
    curl_easy_setopt(c, CURLOPT_URL, url);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, netEcrire);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &b);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, (long)(delai < 4 ? delai : 4));
    curl_easy_setopt(c, CURLOPT_TIMEOUT, (long)delai);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "Animone3D/0.1");
    struct curl_slist *ent = NULL;
    if (corps) {
        ent = curl_slist_append(ent, "Content-Type: application/json");
        curl_easy_setopt(c, CURLOPT_HTTPHEADER, ent);
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, corps);
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, (long)strlen(corps));
    }
#ifdef __SWITCH__
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L);       /* pas de magasin de certificats sur la console */
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 0L);
#endif
    CURLcode r = curl_easy_perform(c);
    long code = 0; curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(c); curl_slist_free_all(ent);
    if (r != CURLE_OK || code < 200 || code >= 300) { free(b.d); return NULL; }
    if (!b.d) { b.d = (unsigned char *)calloc(1, 1); if (!b.d) return NULL; }
    if (taille) *taille = b.n;
    return b.d;
#endif
}
static unsigned char *httpGet(const char *url, size_t *taille, int delai) { return httpRequete(url, NULL, taille, delai); }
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
    int fl0 = 1280, fh0 = 720;       /* tests : ANIMONE3D_ECRAN=1600x720 (un écran de téléphone, plus allongé) */
#ifdef __SWITCH__
    /* sur la télé (Switch dans son dock) : 1920 x 1080 dès le lancement. Le SDL de la Switch ne change la taille qu'au
       moment où l'on pose ou retire la console du dock (fenêtre SDL_WINDOW_RESIZABLE) : lancé déjà sur la télé, le jeu
       restait en 1280 x 720, agrandi par la télé (flou et crénelé). */
    if (appletGetOperationMode() != AppletOperationMode_Handheld) { fl0 = 1920; fh0 = 1080; }
#endif
    { const char *e = getenv("ANIMONE3D_ECRAN"); if (e && sscanf(e, "%dx%d", &fl0, &fh0) != 2) { fl0 = 1280; fh0 = 720; } }
    /* le lissage des bords (anticrénelage MSAA) : 4 échantillons par pixel, réglable dans les options (« lissage » de
       options.json, lu ici car il faut le choisir avant la fenêtre ; ANIMONE3D_LISSAGE=0|2|4 pour les essais) */
    LISSAGE = 4;
    { char *o = lireDonnee("options.json"); const char *k = o ? strstr(o, "\"lissage\"") : NULL; int v;
      if (k && sscanf(k, "\"lissage\"%*[ :\t]%d", &v) == 1) LISSAGE = v; free(o); }
    { const char *e = getenv("ANIMONE3D_LISSAGE"); if (e) LISSAGE = atoi(e); }
    if (LISSAGE != 0 && LISSAGE != 2) LISSAGE = 4;
    for (int essai = 0; essai < 3 && !GLCTX; essai++) {
        int ech = essai == 0 ? LISSAGE : essai == 1 && LISSAGE > 2 ? 2 : 0;    /* si la console refuse : moins, puis sans */
        if (essai && ech == LISSAGE_OBTENU) continue;
        LISSAGE_OBTENU = ech;
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, ech ? 1 : 0); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, ech);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        if (WIN) { SDL_DestroyWindow(WIN); WIN = NULL; }
        WIN = SDL_CreateWindow("Animone 3D", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, fl0, fh0, fl);
        if (!WIN) { SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16); WIN = SDL_CreateWindow("Animone 3D", 0, 0, fl0, fh0, fl); }
        if (!WIN) { SDL_Log("fenêtre (lissage %dx) : %s", ech, SDL_GetError()); continue; }
        GLCTX = SDL_GL_CreateContext(WIN);
        if (!GLCTX) SDL_Log("OpenGL ES 2 (lissage %dx) : %s", ech, SDL_GetError());
    }
    if (!WIN || !GLCTX) { SDL_Log("fenêtre : %s", SDL_GetError()); return 0; }
    { int mb = 0, ms = 0; SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &mb); SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &ms);
      LISSAGE_OBTENU = mb ? ms : 0; SDL_Log("lissage des bords : %dx demandé, %dx obtenu ; écran %dx%d", LISSAGE, LISSAGE_OBTENU, fl0, fh0); }
    SDL_GL_SetSwapInterval(1);
    SDL_GL_GetDrawableSize(WIN, &ECR_L, &ECR_H);
    SDL_Log("OpenGL : %s / %s", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    return 1;
}
