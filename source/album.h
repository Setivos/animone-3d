/* album.h — l'album photo (zone 1, étape 4), comme Animone 2D (album.h) : on prend une photo du monde (sans les menus) ;
   elle est gardée sur l'appareil (<données>/photos/, 24 au plus : la plus ancienne laisse sa place), avec l'endroit et le jour.
   Menu → Vie au village → Album photo. « Prendre une photo » ferme le menu : deux images plus tard, mondeDessiner3D appelle
   photoPrendre() juste après la 3D (avant l'interface), qui lit l'écran et l'enregistre en BMP de 640 x 360. */
#pragma once

#define MAXPHOTOS 24
typedef struct { char f[24], lieu[48], jour[12]; GLuint tex; } Photo;
static struct { Photo ph[MAXPHOTOS]; int n, charge, ouvert, sel, vue, demande; float flash; } AL = {.vue = -1};

static void albumChemin(char *out, size_t n, const char *f) { snprintf(out, n, "%sphotos/%s", DATA_DIR, f); }
static void albumEcrire(void) {
    cJSON *r = cJSON_CreateArray();
    for (int i = 0; i < AL.n; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "f", AL.ph[i].f); cJSON_AddStringToObject(o, "lieu", AL.ph[i].lieu);
        cJSON_AddStringToObject(o, "jour", AL.ph[i].jour); cJSON_AddItemToArray(r, o); }
    char *t = cJSON_PrintUnformatted(r); cJSON_Delete(r);
    char p[700]; albumChemin(p, sizeof p, ""); platMkdirP(p); ecrireDonnee("photos/photos.json", t); free(t);
}
static void albumVider(void) { for (int i = 0; i < AL.n; i++) if (AL.ph[i].tex) { glDeleteTextures(1, &AL.ph[i].tex); AL.ph[i].tex = 0; } }
static void albumLire(void) {
    albumVider(); AL.n = 0; AL.charge = 1;
    char *d = lireDonnee("photos/photos.json"); if (!d) return;
    cJSON *r = cJSON_Parse(d); free(d); if (!r) return;
    cJSON *it; cJSON_ArrayForEach(it, r) if (AL.n < MAXPHOTOS) { Photo *ph = &AL.ph[AL.n]; memset(ph, 0, sizeof *ph);
        snprintf(ph->f, sizeof ph->f, "%s", jstr(it, "f", "")); snprintf(ph->lieu, sizeof ph->lieu, "%s", jstr(it, "lieu", ""));
        snprintf(ph->jour, sizeof ph->jour, "%s", jstr(it, "jour", "")); if (ph->f[0]) AL.n++; }
    cJSON_Delete(r);
}
/* la texture d'une photo (lue à la demande) */
static GLuint albumTex(int i) {
    if (i < 0 || i >= AL.n) return 0;
    if (!AL.ph[i].tex) {
        char p[700]; albumChemin(p, sizeof p, AL.ph[i].f);
        SDL_Surface *s = SDL_LoadBMP(p); if (!s) return 0;
        SDL_Surface *c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(s); if (!c) return 0;
        glGenTextures(1, &AL.ph[i].tex); glBindTexture(GL_TEXTURE_2D, AL.ph[i].tex);
        SDL_LockSurface(c);
        unsigned char *px = (unsigned char *)malloc((size_t)c->w * c->h * 4);
        for (int y = 0; y < c->h; y++) memcpy(px + (size_t)y * c->w * 4, (unsigned char *)c->pixels + (size_t)y * c->pitch, (size_t)c->w * 4);
        SDL_UnlockSurface(c);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); free(px);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        SDL_FreeSurface(c);
    }
    return AL.ph[i].tex;
}
static void jourAujourdhui(char *b, size_t n) { time_t t = time(NULL); struct tm *tm = localtime(&t); strftime(b, n, "%d/%m/%Y", tm); }
/* appelé par mondeDessiner3D, la 3D finie et l'interface pas encore dessinée : la photo ne montre que le monde */
static void photoPrendre(void) {
    if (!AL.charge) albumLire();
    int w = ECR_L, h = ECR_H; unsigned char *px = (unsigned char *)malloc((size_t)w * h * 4); if (!px) return;
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 360, 32, SDL_PIXELFORMAT_ABGR8888);
    if (s) {
        for (int y = 0; y < 360; y++) for (int x = 0; x < 640; x++) {      /* réduite, et retournée (OpenGL lit de bas en haut) */
            int sx = x * w / 640, sy = h - 1 - y * h / 360;
            unsigned char *d = (unsigned char *)s->pixels + (size_t)y * s->pitch + x * 4, *o = px + ((size_t)sy * w + sx) * 4;
            d[0] = o[0]; d[1] = o[1]; d[2] = o[2]; d[3] = 255; }
        if (AL.n >= MAXPHOTOS) { char q[700]; albumChemin(q, sizeof q, AL.ph[0].f); remove(q); if (AL.ph[0].tex) glDeleteTextures(1, &AL.ph[0].tex);
            memmove(AL.ph, AL.ph + 1, sizeof(Photo) * (MAXPHOTOS - 1)); AL.n--; }
        Photo *ph = &AL.ph[AL.n]; memset(ph, 0, sizeof *ph);
        char f[24]; for (int k = 0;; k++) { snprintf(f, sizeof f, "photo-%03d.bmp", k); int pris = 0; for (int i = 0; i < AL.n; i++) if (!strcmp(AL.ph[i].f, f)) pris = 1; if (!pris) break; }
        snprintf(ph->f, sizeof ph->f, "%s", f); snprintf(ph->lieu, sizeof ph->lieu, "%s", C.nom); jourAujourdhui(ph->jour, sizeof ph->jour);
        char q[700]; albumChemin(q, sizeof q, f); platMkdirP(q);
        if (SDL_SaveBMP(s, q) == 0) { AL.n++; albumEcrire(); infoBreve("Clic ! La photo est dans l'album."); } else infoBreve("La photo n'a pas pu être enregistrée.");
        SDL_FreeSurface(s);
    }
    free(px); AL.flash = .35f;
}
static void albumOuvrir(void) { albumLire(); AL.sel = AL.n ? AL.n - 1 : 0; AL.vue = -1; AL.ouvert = 1; MN.page = PG_AUCUNE; }
static int albumActif(void) { return AL.ouvert; }

/* ---- l'écran de l'album (la toile 1280 x 720 de minijeux.h) */
static float albumCaseX(int k) { return 70 + (k % 3) * 390; }
static float albumCaseY(int k) { return 110 + (k / 3) * 250; }
static void albumJeter(int i) {
    char q[700]; albumChemin(q, sizeof q, AL.ph[i].f); remove(q); if (AL.ph[i].tex) glDeleteTextures(1, &AL.ph[i].tex);
    memmove(AL.ph + i, AL.ph + i + 1, sizeof(Photo) * (size_t)(AL.n - i - 1)); AL.n--; albumEcrire();
}
static int albumMaj(void) {
    if (AL.demande > 0) { M.vitesse = 0; return 0; }
    if (!AL.ouvert) return 0;
    mjToile(); M.vitesse = 0; M.marche = 0;
    if (AL.vue >= 0) {                 /* une photo en grand */
        if (IN.gauche && AL.vue > 0) AL.vue--; if (IN.droite && AL.vue < AL.n - 1) AL.vue++;
        if (vTouche(VW - 270, VH - 90, 220, 64) || IN.y) { albumJeter(AL.vue); AL.sel = AL.vue < AL.n ? AL.vue : AL.n - 1; AL.vue = -1; return 1; }   /* jeter cette photo */
        if (IN.b || IN.a || vTouche(50, VH - 90, 200, 64)) { AL.sel = AL.vue; AL.vue = -1; }
        return 1;
    }
    int page = AL.sel / 6;
    if (AL.n) { if (IN.gauche) AL.sel = (AL.sel + AL.n - 1) % AL.n; if (IN.droite) AL.sel = (AL.sel + 1) % AL.n;
        if (IN.haut && AL.sel >= 3) AL.sel -= 3; if (IN.bas && AL.sel + 3 < AL.n) AL.sel += 3; }
    for (int k = 0; k < 6 && page * 6 + k < AL.n; k++) if (vTouche(albumCaseX(k), albumCaseY(k), 360, 222)) { int i = page * 6 + k; if (AL.sel == i) AL.vue = i; else AL.sel = i; return 1; }
    if (IN.a && AL.n) { AL.vue = AL.sel; return 1; }
    if (vTouche(VW / 2 - 180, VH - 90, 360, 64) || IN.y) { AL.ouvert = 0; AL.demande = 3; return 1; }   /* prendre une photo : on ferme, et clic */
    if (IN.b || vTouche(50, VH - 90, 200, 64)) AL.ouvert = 0;
    return 1;
}
static void albumDessiner2D(void) {
    if (AL.flash > 0) { rect(0, 0, ECR_L, ECR_H, C4(0xffffff, AL.flash * 2.5f)); AL.flash -= 1 / 60.f; }
    if (!AL.ouvert) return;
    mjToile(); fin2D();
    rect(0, 0, ECR_L, ECR_H, C4(0x2b2236, .6f));
    for (int i = 0; i < 24; i++) { float t = i / 24.f; Coul a = C4(0xfff4e6, 1), b = C4(0xffe8f0, 1), c = {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1};
        vRect(0, VH * t, VW, VH / 24 + 1, c); }
    char b[120];
    if (AL.vue >= 0 && AL.vue < AL.n) {
        GLuint t = albumTex(AL.vue);
        vRectR(VW / 2 - 506, 30, 1012, 576, 20, C4(0x2b2236, 1));
        if (t) image2D(t, vx(VW / 2 - 500), vy(36), 1000 * MJK, 562 * MJK, 1);
        snprintf(b, sizeof b, "%s  ·  %s   (%d / %d)", AL.ph[AL.vue].lieu, AL.ph[AL.vue].jour, AL.vue + 1, AL.n);
        vTexte(b, VW / 2, VH - 58, 22, 0x2b2236);
        vBouton("Retour", 50, VH - 90, 200, 64, 0, 0xd9d3c5); vBouton(TACTILE ? "Jeter" : "Y : jeter", VW - 270, VH - 90, 220, 64, 0, 0xffc6c6);
        return;
    }
    vPastille("Album photo", VW / 2, 56, 32, 0xf3d49a);
    if (!AL.n) vTexte("Pas encore de photo. Prends-en une du monde autour de toi !", VW / 2, 300, 24, 0x8a5a2b);
    int page = AL.sel / 6;
    for (int k = 0; k < 6 && page * 6 + k < AL.n; k++) {
        int i = page * 6 + k; float x = albumCaseX(k), y = albumCaseY(k);
        vRectR(x - 4, y - 4, 368, 230, 16, C4(i == AL.sel && !TACTILE ? 0xe8642c : 0xb98448, 1)); vRectR(x, y, 360, 222, 14, C4(0xfffaf0, 1));
        GLuint t = albumTex(i); if (t) image2D(t, vx(x + 8), vy(y + 8), 344 * MJK, 194 * MJK, 1);
        vTexte(AL.ph[i].lieu, x + 180, y + 212, 15, 0x8a5a2b);
    }
    if (AL.n > 6) { snprintf(b, sizeof b, "page %d / %d", page + 1, (AL.n + 5) / 6); vTexte(b, VW - 140, 56, 18, 0x8a5a2b); }
    vBouton("Retour", 50, VH - 90, 200, 64, 0, 0xd9d3c5);
    vBouton(TACTILE ? "Prendre une photo" : "Y : prendre une photo", VW / 2 - 180, VH - 90, 360, 64, 0, 0xa8d8ff);
}
/* mondeDessiner3D : la photo demandée, deux images après la fermeture du menu */
static void albumApres3D(void) { if (AL.demande > 0 && --AL.demande == 0) photoPrendre(); }
