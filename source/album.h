/* album.h — l'album photo (zone 1, étape 4), comme Animone 2D (album.h) : on prend une photo du monde (sans les menus) ;
   elle est gardée sur l'appareil (<données>/photos/, 24 au plus : la plus ancienne laisse sa place), avec l'endroit et le jour.
   Menu → Vie au village → Album photo. « Prendre une photo » ferme le menu : deux images plus tard, mondeDessiner3D appelle
   photoPrendre() juste après la 3D (avant l'interface), qui lit l'écran et l'enregistre en BMP de 640 x 360. */
#pragma once

#define MAXPHOTOS 24
typedef struct { char f[24], lieu[48], jour[12]; GLuint tex; } Photo;
static void photoModeOuvrir(void); static void photoZone(float *x, float *y, float *w, float *h);
static struct { Photo ph[MAXPHOTOS]; int n, charge, ouvert, sel, vue, demande, village; float flash; } AL = {.vue = -1};
/* les photos du village (proposition 9 de steve, 2026-12-21) : une photo de l'album se partage au NAS (« A : partager au village ») ;
   le panneau des photos du Village des Joueurs (HB_PHOTOS, posé par albumPanneauPlacer) et l'onglet « Photos du village » de
   l'album (L / R) les montrent toutes, avec des cœurs (« J'aime »). NAS : /api/jeu/photo_partager|photo_liste|photo_aimer et
   GET /api/jeu/photo/<n> (serveur3d.py « les photos du village », donnees/photos-village/). */
static int duelCaseLibre(int x, int y, int *ox, int *oy);   /* cartes.h */
#define MAXVPH 30
typedef struct { int n, aime, moi, essai; char nom[24], lieu[48], jour[12]; GLuint tex; } PhotoV;
static struct { PhotoV p[MAXVPH]; int n, sel, vue, lu; char msg[120]; } ALV = {.vue = -1};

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
/* une image BMP (SDL_Surface, libérée ici) → texture */
static GLuint albumSurfaceTex(SDL_Surface *s) {
    if (!s) return 0;
    SDL_Surface *c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(s); if (!c) return 0;
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    SDL_LockSurface(c);
    unsigned char *px = (unsigned char *)malloc((size_t)c->w * c->h * 4);
    for (int y = 0; y < c->h; y++) memcpy(px + (size_t)y * c->w * 4, (unsigned char *)c->pixels + (size_t)y * c->pitch, (size_t)c->w * 4);
    SDL_UnlockSurface(c);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); free(px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    SDL_FreeSurface(c);
    return t;
}
/* la texture d'une photo (lue à la demande) */
static GLuint albumTex(int i) {
    if (i < 0 || i >= AL.n) return 0;
    if (!AL.ph[i].tex) { char p[700]; albumChemin(p, sizeof p, AL.ph[i].f); AL.ph[i].tex = albumSurfaceTex(SDL_LoadBMP(p)); }
    return AL.ph[i].tex;
}
static void jourAujourdhui(char *b, size_t n) { time_t t = time(NULL); struct tm *tm = localtime(&t); strftime(b, n, "%d/%m/%Y", tm); }
/* ce que garde la photo : le milieu de l'écran, en 16:9 (un téléphone est plus large) */
static void photoZone(float *x, float *y, float *w, float *h) { *w = (float)ECR_L; *h = (float)ECR_H; if (*w > *h * 16 / 9) *w = roundf(*h * 16 / 9); else *h = roundf(*w * 9 / 16); *x = roundf((ECR_L - *w) / 2); *y = roundf((ECR_H - *h) / 2); }
/* appelé par mondeDessiner3D, la 3D finie et l'interface pas encore dessinée : la photo ne montre que le monde */
static void photoPrendre(void) {
    q3Fait("photo", NULL);
    if (!AL.charge) albumLire();
    int w = ECR_L, h = ECR_H; unsigned char *px = (unsigned char *)malloc((size_t)w * h * 4); if (!px) return;
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 360, 32, SDL_PIXELFORMAT_ABGR8888);
    float zx, zy, zl, zh; photoZone(&zx, &zy, &zl, &zh);
    if (s) {
        for (int y = 0; y < 360; y++) for (int x = 0; x < 640; x++) {      /* réduite, et retournée (OpenGL lit de bas en haut) */
            int x0 = (int)(zx + x * zl / 640), x1 = (int)(zx + (x + 1) * zl / 640), y0 = (int)(zy + y * zh / 360), y1 = (int)(zy + (y + 1) * zh / 360), t[3] = {0}, n = 0;
            if (x1 <= x0) x1 = x0 + 1; if (y1 <= y0) y1 = y0 + 1;           /* la moyenne des pixels : le texte et les traits restent nets */
            for (int sy = y0; sy < y1 && sy < h; sy++) for (int sx = x0; sx < x1 && sx < w; sx++) { unsigned char *o = px + ((size_t)(h - 1 - sy) * w + sx) * 4; t[0] += o[0]; t[1] += o[1]; t[2] += o[2]; n++; }
            unsigned char *d = (unsigned char *)s->pixels + (size_t)y * s->pitch + x * 4; for (int k = 0; k < 3; k++) d[k] = (unsigned char)(n ? t[k] / n : 0); d[3] = 255; }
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

/* ---- les photos du village (le NAS) */
static void b64(const unsigned char *d, size_t n, char *o) {
    static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t k = 0;
    for (size_t i = 0; i < n; i += 3) { unsigned v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
        o[k++] = T[v >> 18 & 63]; o[k++] = T[v >> 12 & 63]; o[k++] = i + 1 < n ? T[v >> 6 & 63] : '='; o[k++] = i + 2 < n ? T[v & 63] : '='; }
    o[k] = 0;
}
static void albumVillageVider(void) { for (int k = 0; k < ALV.n; k++) if (ALV.p[k].tex) glDeleteTextures(1, &ALV.p[k].tex); ALV.n = 0; }
/* la liste des photos partagées (une demande au NAS, quand on ouvre l'onglet) */
static void albumVillageLire(void) {
    albumVillageVider(); ALV.lu = 1; ALV.msg[0] = 0;
    if (!EN_LIGNE) { snprintf(ALV.msg, sizeof ALV.msg, "Joue en ligne (avec le NAS) pour voir les photos du village."); return; }
    cJSON *r = elDemande("photo_liste", NULL, 1), *o;
    if (!r || cJSON_GetObjectItem(r, "erreur")) { snprintf(ALV.msg, sizeof ALV.msg, "%s", r ? jstr(r, "erreur", "") : "Le NAS ne répond pas."); cJSON_Delete(r); return; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "photos")) if (ALV.n < MAXVPH) { PhotoV *v = &ALV.p[ALV.n++]; memset(v, 0, sizeof *v);
        v->n = (int)jnum(o, "n", 0); v->aime = (int)jnum(o, "aime", 0); v->moi = (int)jnum(o, "moi", 0);
        snprintf(v->nom, sizeof v->nom, "%s", jstr(o, "nom", "?")); snprintf(v->lieu, sizeof v->lieu, "%s", jstr(o, "lieu", ""));
        snprintf(v->jour, sizeof v->jour, "%s", jstr(o, "jour", "")); }
    cJSON_Delete(r);
    if (!ALV.n) snprintf(ALV.msg, sizeof ALV.msg, "Pas encore de photo au village. Partage la tienne depuis ton album !");
    if (ALV.sel >= ALV.n) ALV.sel = ALV.n ? ALV.n - 1 : 0;
}
/* l'image d'une photo du village : téléchargée une fois, à la demande (une par image au plus) */
static GLuint albumVillageTex(int k) {
    static int pris;                     /* une seule image téléchargée par image affichée */
    if (k < 0 || k >= ALV.n) return 0;
    PhotoV *v = &ALV.p[k];
    if (!v->tex && !v->essai && pris != (int)SDL_GetTicks() / 16) {
        pris = (int)SDL_GetTicks() / 16; v->essai = 1;
        char url[400]; snprintf(url, sizeof url, "%s/api/jeu/photo/%d", NAS.adresse, v->n);
        size_t t = 0; unsigned char *d = httpGet(url, &t, 6);
        if (d && t > 54) { SDL_RWops *rw = SDL_RWFromConstMem(d, (int)t); v->tex = albumSurfaceTex(rw ? SDL_LoadBMP_RW(rw, 1) : NULL); }
        free(d);
    }
    return v->tex;
}
/* partager la photo i de mon album : réduite à 320 x 180, en BMP, envoyée au NAS */
static int albumPartager(int i) {
    if (i < 0 || i >= AL.n) return 0;
    if (!EN_LIGNE) { infoBreve("Joue en ligne (avec le NAS) pour partager une photo."); return 0; }
    char p[700]; albumChemin(p, sizeof p, AL.ph[i].f);
    SDL_Surface *s = SDL_LoadBMP(p); if (!s) return 0;
    SDL_Surface *c = SDL_CreateRGBSurfaceWithFormat(0, 320, 180, 24, SDL_PIXELFORMAT_BGR24);
    int ok = 0;
    if (c) {
        SDL_BlitScaled(s, NULL, c, NULL);
        size_t cap = 54 + (size_t)c->pitch * 180 + 1024; unsigned char *m = (unsigned char *)malloc(cap);
        SDL_RWops *rw = m ? SDL_RWFromMem(m, (int)cap) : NULL;
        if (rw && SDL_SaveBMP_RW(c, rw, 0) == 0) {
            size_t n = (size_t)SDL_RWtell(rw); char *t = (char *)malloc(n * 4 / 3 + 8);
            if (t) { b64(m, n, t);
                cJSON *q = cJSON_CreateObject(); cJSON_AddStringToObject(q, "image", t); free(t);
                cJSON_AddStringToObject(q, "lieu", AL.ph[i].lieu); cJSON_AddStringToObject(q, "jour", AL.ph[i].jour);
                cJSON *r = elDemande("photo_partager", q, 1);
                ok = r && jnum(r, "ok", 0);
                infoBreve(ok ? "La photo est au panneau du village !" : r && cJSON_GetObjectItem(r, "erreur") ? jstr(r, "erreur", "") : "Le NAS ne répond pas.");
                cJSON_Delete(r); }
        }
        if (rw) SDL_RWclose(rw);
        free(m); SDL_FreeSurface(c);
    }
    SDL_FreeSurface(s);
    if (ok) { compter("photo-partagee", 1); ALV.lu = 0; }
    return ok;
}
/* un cœur (ou l'enlever) sur une photo du village */
static void albumAimer(int k) {
    if (k < 0 || k >= ALV.n) return;
    cJSON *q = cJSON_CreateObject(); cJSON_AddNumberToObject(q, "photo", ALV.p[k].n);
    cJSON *r = elDemande("photo_aimer", q, 1);
    if (r && cJSON_GetObjectItem(r, "aime")) { ALV.p[k].aime = (int)jnum(r, "aime", 0); ALV.p[k].moi = (int)jnum(r, "moi", 0); }
    else infoBreve(r ? jstr(r, "erreur", "Le NAS ne répond pas.") : "Le NAS ne répond pas.");
    cJSON_Delete(r);
}
/* le panneau des photos du Village des Joueurs : posé par carteCharger (boutiquesPlacer), près de l'arrivée */
static void albumPanneauPlacer(void) {
    if (strcmp(C.id, "village-joueurs") || C.npnj >= MAX_PNJ) return;
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_PHOTOS) return;
    int x, z; if (!duelCaseLibre(28, 5, &x, &z)) return;
    Habitant *h = &C.pnj[C.npnj++]; memset(h, 0, sizeof *h);
    h->sorte = HB_PHOTOS; h->id = 96010; snprintf(h->nom, sizeof h->nom, "Panneau des photos");
    h->x = h->x0 = x + .5f; h->z = h->z0 = z + .5f; h->rx0 = x; h->rz0 = z; h->bloqueAvant = C.bloque[z][x]; C.bloque[z][x] = 1;
}
static Mesh PANPHOTO_M;
static void albumPanneauDessiner(Habitant *h, V3 p) {
    if (!PANPHOTO_M.n) { Constr c = {0};
        cBoite(&c, transfo(v3(-.5f, .6f, 0), v3(0, 0, 0), v3(.05f, .6f, .05f)), couleurHex("#6e4526"), 0);
        cBoite(&c, transfo(v3(.5f, .6f, 0), v3(0, 0, 0), v3(.05f, .6f, .05f)), couleurHex("#6e4526"), 0);
        cBoite(&c, transfo(v3(0, 1.25f, 0), v3(0, 0, 0), v3(.62f, .42f, .04f)), couleurHex("#c99a5e"), 0);
        cPrisme(&c, transfo(v3(0, 1.75f, 0), v3(0, 0, 0), v3(.7f, .1f, .12f)), couleurHex("#a8553a"), 0);
        static const float F[4][3] = {{-.36f, 1.4f, -5}, {.02f, 1.43f, 3}, {.36f, 1.38f, -2}, {-.15f, 1.07f, 6}};
        static const char *K[4] = {"#a8d8ff", "#bfe6a0", "#ffd0a0", "#f4b6c8"};
        for (int i = 0; i < 4; i++) { cBoite(&c, transfo(v3(F[i][0], F[i][1], .05f), v3(0, 0, F[i][2]), v3(.15f, .1f, .01f)), couleurHex("#fffaf0"), .2f);
            cBoite(&c, transfo(v3(F[i][0], F[i][1], .062f), v3(0, 0, F[i][2]), v3(.12f, .075f, .005f)), couleurHex(K[i]), .2f); }
        cSphere(&c, transfo(v3(.3f, 1.08f, .07f), v3(0, 0, 0), v3(.05f, .05f, .02f)), couleurHex("#e8506a"), .3f, 8, 4);   /* un cœur */
        PANPHOTO_M = envoyer(&c); }
    dessinerM(&PANPHOTO_M, m4mul(m4trans(p), m4rotY(h->angle)));
}
static void albumOuvrir(void) { albumLire(); AL.sel = AL.n ? AL.n - 1 : 0; AL.vue = -1; AL.ouvert = 1; AL.village = 0; ALV.vue = -1; MN.page = PG_AUCUNE; }
/* le panneau des photos : l'album, sur l'onglet du village */
static void albumVillageOuvrir(void) { albumOuvrir(); AL.village = 1; albumVillageLire(); }
static int albumActif(void) { return AL.ouvert; }

/* ---- l'écran de l'album (la toile 1280 x 720 de minijeux.h) */
static float albumCaseX(int k) { return 70 + (k % 3) * 390; }
static float albumCaseY(int k) { return 110 + (k / 3) * 250; }
static void albumJeter(int i) {
    char q[700]; albumChemin(q, sizeof q, AL.ph[i].f); remove(q); if (AL.ph[i].tex) glDeleteTextures(1, &AL.ph[i].tex);
    memmove(AL.ph + i, AL.ph + i + 1, sizeof(Photo) * (size_t)(AL.n - i - 1)); AL.n--; albumEcrire();
}
/* au doigt : « < » et « > » (ou balayer) ; seulement s'il y a une photo ou une page de ce côté */
static int albumPeut(int d) {
    int sel = AL.village ? ALV.sel : AL.sel, vue = AL.village ? ALV.vue : AL.vue, n = AL.village ? ALV.n : AL.n;
    if (vue >= 0) return d > 0 ? vue < n - 1 : vue > 0;
    return d > 0 ? (sel / 6 + 1) * 6 < n : sel >= 6;
}
static int albumTourne(void) {
    if (!TACTILE) return 0;
    if (IN.balaye) return IN.balaye;
    return albumPeut(-1) && vTouche(300, VH - 90, 120, 64) ? -1 : albumPeut(1) && vTouche(860, VH - 90, 120, 64) ? 1 : 0;
}
static int albumMaj(void) {
    if (AL.demande > 0) { M.vitesse = 0; return 0; }
    if (!AL.ouvert) return 0;
    mjToile(); M.vitesse = 0; M.marche = 0;
    if (IN.lb || IN.rb || ((AL.village ? ALV.vue < 0 : AL.vue < 0) && vTouche(VW - 330, 26, 290, 56))) {      /* L / R : mon album ou les photos du village */
        AL.village = !AL.village; AL.vue = -1; ALV.vue = -1; if (AL.village && !ALV.lu) albumVillageLire(); return 1; }
    int tourne = albumTourne();        /* au doigt : la photo, ou la page de 6 photos, d'avant ou d'après */
    if (tourne) {
        int *sel = AL.village ? &ALV.sel : &AL.sel, vue = AL.village ? ALV.vue : AL.vue, n = AL.village ? ALV.n : AL.n;
        if (vue >= 0) { if (tourne > 0) IN.droite = 1; else IN.gauche = 1; }
        else { int p = *sel / 6 + tourne; if (p >= 0 && p * 6 < n) *sel = p * 6; return 1; }
    }
    if (AL.village) {
        if (ALV.vue >= 0) {             /* une photo du village en grand : A = j'aime */
            if (IN.gauche && ALV.vue > 0) ALV.vue--; if (IN.droite && ALV.vue < ALV.n - 1) ALV.vue++;
            if (IN.a || vTouche(VW - 290, VH - 90, 240, 64)) { albumAimer(ALV.vue); return 1; }
            if (IN.b || vTouche(50, VH - 90, 200, 64)) { ALV.sel = ALV.vue; ALV.vue = -1; }
            return 1;
        }
        int page = ALV.sel / 6;
        if (ALV.n) { if (IN.gauche) ALV.sel = (ALV.sel + ALV.n - 1) % ALV.n; if (IN.droite) ALV.sel = (ALV.sel + 1) % ALV.n;
            if (IN.haut && ALV.sel >= 3) ALV.sel -= 3; if (IN.bas && ALV.sel + 3 < ALV.n) ALV.sel += 3; }
        for (int k = 0; k < 6 && page * 6 + k < ALV.n; k++) if (vTouche(albumCaseX(k), albumCaseY(k), 360, 222)) { int i = page * 6 + k; if (ALV.sel == i || TACTILE) ALV.vue = i; else ALV.sel = i; return 1; }
        if (IN.a && ALV.n) { ALV.vue = ALV.sel; return 1; }
        if (IN.y || vTouche(VW / 2 - 180, VH - 90, 360, 64)) { albumVillageLire(); return 1; }     /* relire */
        if (IN.b || vTouche(50, VH - 90, 200, 64)) { AL.ouvert = 0; menuRevenir(MN_ALBUM); return 1; }
        return 1;
    }
    if (AL.vue >= 0) {                 /* une photo en grand */
        if (IN.gauche && AL.vue > 0) AL.vue--; if (IN.droite && AL.vue < AL.n - 1) AL.vue++;
        if (vTouche(VW - 270, VH - 90, 220, 64) || IN.y) { albumJeter(AL.vue); AL.sel = AL.vue < AL.n ? AL.vue : AL.n - 1; AL.vue = -1; return 1; }   /* jeter cette photo */
        if (IN.a || vTouche(VW / 2 - 170, VH - 90, 340, 64)) { albumPartager(AL.vue); return 1; }     /* partager au village */
        if (IN.b || vTouche(50, VH - 90, 200, 64)) { AL.sel = AL.vue; AL.vue = -1; }
        return 1;
    }
    int page = AL.sel / 6;
    if (AL.n) { if (IN.gauche) AL.sel = (AL.sel + AL.n - 1) % AL.n; if (IN.droite) AL.sel = (AL.sel + 1) % AL.n;
        if (IN.haut && AL.sel >= 3) AL.sel -= 3; if (IN.bas && AL.sel + 3 < AL.n) AL.sel += 3; }
    for (int k = 0; k < 6 && page * 6 + k < AL.n; k++) if (vTouche(albumCaseX(k), albumCaseY(k), 360, 222)) { int i = page * 6 + k; if (AL.sel == i || TACTILE) AL.vue = i; else AL.sel = i; return 1; }
    if (IN.a && AL.n) { AL.vue = AL.sel; return 1; }
    if (vTouche(VW / 2 - 180, VH - 90, 360, 64) || IN.y) { AL.ouvert = 0; photoModeOuvrir(); return 1; }   /* prendre une photo : le mode photo (mode_photo.h) */
    if (IN.b || vTouche(50, VH - 90, 200, 64)) { AL.ouvert = 0; menuRevenir(MN_ALBUM); return 1; }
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
    if (TACTILE) { if (albumPeut(-1)) vBouton("<", 300, VH - 90, 120, 64, 0, 0xfff6e6); if (albumPeut(1)) vBouton(">", 860, VH - 90, 120, 64, 0, 0xfff6e6); }
    if (AL.village ? ALV.vue < 0 : AL.vue < 0) vBouton(AL.village ? (TACTILE ? "Mon album" : "L/R : mon album") : (TACTILE ? "Photos du village" : "L/R : le village"), VW - 330, 26, 290, 56, 0, 0xf4b6c8);
    if (AL.village) {
        if (ALV.vue >= 0 && ALV.vue < ALV.n) {
            PhotoV *v = &ALV.p[ALV.vue]; GLuint t = albumVillageTex(ALV.vue);
            vRectR(VW / 2 - 506, 90, 1012, 520, 20, C4(0x2b2236, 1));
            if (t) image2D(t, vx(VW / 2 - 450), vy(96), 900 * MJK, 506 * MJK, 1);
            snprintf(b, sizeof b, "%s  ·  %s  ·  %s   (%d / %d)", v->nom, v->lieu, v->jour, ALV.vue + 1, ALV.n);
            vTexte(b, VW / 2, 628, 22, 0x2b2236);
            snprintf(b, sizeof b, "%s (%d)", v->moi ? "Tu aimes !" : (TACTILE ? "J'aime" : "A : j'aime"), v->aime);
            vBouton("Retour", 50, VH - 90, 200, 64, 0, 0xd9d3c5); vBouton(b, VW - 290, VH - 90, 240, 64, v->moi, v->moi ? 0xffb3c6 : 0xffe0ea);
            return;
        }
        vPastille("Photos du village", VW / 2, 56, 32, 0xf4b6c8);
        if (ALV.msg[0]) vTexte(ALV.msg, VW / 2, 300, 24, 0x8a5a2b);
        int page = ALV.sel / 6;
        for (int k = 0; k < 6 && page * 6 + k < ALV.n; k++) {
            int i = page * 6 + k; float x = albumCaseX(k), y = albumCaseY(k); PhotoV *v = &ALV.p[i];
            vRectR(x - 4, y - 4, 368, 230, 16, C4(i == ALV.sel && !TACTILE ? 0xe8642c : 0xd0728a, 1)); vRectR(x, y, 360, 222, 14, C4(0xfffaf0, 1));
            GLuint t = albumVillageTex(i); if (t) image2D(t, vx(x + 8), vy(y + 8), 344 * MJK, 194 * MJK, 1);
            snprintf(b, sizeof b, v->aime ? "%s · %d j'aime" : "%s", v->nom, v->aime); vTexte(b, x + 180, y + 212, 15, v->moi ? 0xc0304a : 0x8a5a2b);
        }
        if (ALV.n > 6) { snprintf(b, sizeof b, "page %d / %d", page + 1, (ALV.n + 5) / 6); vTexte(b, 140, 56, 18, 0x8a5a2b); }
        vBouton("Retour", 50, VH - 90, 200, 64, 0, 0xd9d3c5);
        vBouton(TACTILE ? "Mettre à jour" : "Y : mettre à jour", VW / 2 - 180, VH - 90, 360, 64, 0, 0xa8d8ff);
        return;
    }
    if (AL.vue >= 0 && AL.vue < AL.n) {
        GLuint t = albumTex(AL.vue);
        vRectR(VW / 2 - 506, 30, 1012, 576, 20, C4(0x2b2236, 1));
        if (t) image2D(t, vx(VW / 2 - 500), vy(36), 1000 * MJK, 562 * MJK, 1);
        snprintf(b, sizeof b, "%s  ·  %s   (%d / %d)", AL.ph[AL.vue].lieu, AL.ph[AL.vue].jour, AL.vue + 1, AL.n);
        vTexte(b, VW / 2, 622, 22, 0x2b2236);
        vBouton("Retour", 50, VH - 90, 200, 64, 0, 0xd9d3c5); vBouton(TACTILE ? "Jeter" : "Y : jeter", VW - 270, VH - 90, 220, 64, 0, 0xffc6c6);
        vBouton(TACTILE ? "Partager au village" : "A : partager au village", VW / 2 - 170, VH - 90, 340, 64, 0, 0xf4b6c8);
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
    if (AL.n > 6) { snprintf(b, sizeof b, "page %d / %d", page + 1, (AL.n + 5) / 6); vTexte(b, 140, 56, 18, 0x8a5a2b); }
    vBouton("Retour", 50, VH - 90, 200, 64, 0, 0xd9d3c5);
    vBouton(TACTILE ? "Prendre une photo" : "Y : prendre une photo", VW / 2 - 180, VH - 90, 360, 64, 0, 0xa8d8ff);
}
/* mondeDessiner3D : la photo demandée, deux images après la fermeture du menu */
static void albumApres3D(void) { if (AL.demande > 0 && --AL.demande == 0) photoPrendre(); }
