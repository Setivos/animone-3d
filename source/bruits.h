#pragma once
/* bruits.h — les sons propres à la 3D (steve, 2026-12-23 : « une ambiance par saison et par lieu, et des sons pour la ferme, l'arcade et les
   cartes »). contenu/sons3d.json les nomme et règle leur volume (atelier → Ambiances et musiques) ; les fichiers sont contenu/sons/<nom>.ogg
   (faits par tools/sons3d/), remplacés par sons/perso/<nom>.wav|.ogg quand on en envoie un dans l'atelier.
     bruit("ferme-planter")               joue un son : 1 s'il existe (sinon l'appelant fait le sien)
     BRUIT("arcade-rebond", sfx_move())   le son, ou l'ancien bruitage s'il manque
     bruitPlace(nom, vol, place, haut)    plus loin, à gauche ou à droite (-1 à 1), plus grave ou plus aigu
   Un nouveau son : son dessin dans tools/sons3d/bruits.cx.js, son nom dans « bruits » de sons3d.json. Inclus après audio.h. */

static float ambVol = 0.7f;          /* Options : « Sons d'ambiance » */
#define NBRUITS 72                   /* sons gardés en mémoire (le plus ancien s'en va) */
#define NCAN 18                      /* canaux : 0 à 5 = les boucles d'ambiance, le reste = les petits bruits */
#define NBOUCLES 6
typedef struct { char nom[40]; short *d; int n, gen; unsigned age; } Son3;
typedef struct { const short *d; int n, boucle; double pos, pas; float vol, but, g, r; char nom[40]; } CanalB;
static Son3 BRU[NBRUITS]; static CanalB CAN[NCAN]; static unsigned bruitAge = 0;
static cJSON *S3J = NULL; static int S3GEN = -1, bruitsJoues = 0; static float bruitRetard = 0;     /* secondes d'attente avant le prochain bruit (une seule fois) */ static char bruitDernier[40];

static cJSON *sons3dJ(const char *cle) {
    if (S3GEN != contenuGen || !S3J) { S3GEN = contenuGen; cJSON_Delete(S3J); S3J = lireJSON("sons3d.json"); if (!S3J) S3J = cJSON_CreateObject();
        cJSON *m = cJSON_GetObjectItem(cJSON_GetObjectItem(S3J, "volumes"), "musique"); musMul = cJSON_IsNumber(m) && m->valuedouble >= 0 && m->valuedouble <= 3 ? (float)m->valuedouble : 1; }
    return cJSON_GetObjectItem(S3J, cle);
}
static float sons3dVol(const char *cle, float def) { cJSON *v = cJSON_GetObjectItem(sons3dJ("volumes"), cle); float f = cJSON_IsNumber(v) ? (float)v->valuedouble : def; return f < 0 ? 0 : f > 3 ? 3 : f; }

/* dans le fil du son : une image sonore de plus (gauche, droite) */
static void bruitsMelanger(float *g, float *d) {
    for (int k = 0; k < NCAN; k++) {
        CanalB *c = &CAN[k]; if (!c->d) continue;
        if (c->pos < 0) { c->pos += 1; continue; }               /* pas encore (bruitRetard) */
        int i = (int)c->pos, j = i + 1; if (j >= c->n) j = c->boucle ? 0 : i;
        float t = (float)(c->pos - i), s = (c->d[i] + (c->d[j] - c->d[i]) * t) / 32768.f;
        if (c->boucle) { float pas = 1.f / (SR * 2.f);            /* une ambiance arrive et repart en deux secondes */
            c->vol += c->vol < c->but ? fminf(pas, c->but - c->vol) : -fminf(pas, c->vol - c->but); s *= c->vol * ambVol; }
        else s *= c->vol * fxVol;
        *g += s * c->g; *d += s * c->r;
        c->pos += c->pas;
        if (c->pos >= c->n) { if (c->boucle) c->pos -= c->n; else c->d = NULL; }
        if (c->boucle && c->but <= 0 && c->vol <= 0) c->d = NULL;
    }
}
static int bruitOccupe(const Son3 *b) { if (b->d) for (int k = 0; k < NCAN; k++) if (CAN[k].d == b->d) return 1; return 0; }
/* le son décodé, gardé en mémoire (NULL : il n'existe pas) */
static Son3 *bruitTrouver(const char *nom) {
    int k = -1, vieux = -1;
    for (int i = 0; i < NBRUITS; i++) if (BRU[i].nom[0] && BRU[i].gen == contenuGen && !strcmp(BRU[i].nom, nom)) { k = i; break; }
    if (k < 0) {
        if (AUD) SDL_LockAudioDevice(AUD);
        for (int i = 0; i < NBRUITS; i++) if (!bruitOccupe(&BRU[i]) && (vieux < 0 || BRU[i].age < BRU[vieux].age)) vieux = i;
        if (AUD) SDL_UnlockAudioDevice(AUD);
        if (vieux < 0) return NULL;
        Son3 *b = &BRU[k = vieux]; free(b->d); memset(b, 0, sizeof *b);
        char base[64]; int n = 0; sonMax = 30; snprintf(base, sizeof base, "perso/%s", nom); float *f = sonDecoder(base, &n); if (!f) f = sonDecoder(nom, &n); sonMax = 6;
        if (f && n > 1 && (b->d = (short *)malloc(sizeof(short) * (size_t)n))) { b->n = n; for (int i = 0; i < n; i++) { float v = f[i] * 32767; b->d[i] = (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); } }
        free(f); snprintf(b->nom, sizeof b->nom, "%s", nom); b->gen = contenuGen;
    }
    BRU[k].age = ++bruitAge;
    return BRU[k].d ? &BRU[k] : NULL;
}
static void canalPlace(CanalB *c, float place) { place = place < -1 ? -1 : place > 1 ? 1 : place; c->g = place > 0 ? 1 - place * .75f : 1; c->r = place < 0 ? 1 + place * .75f : 1; }
static float bruitVolume(const char *nom) { cJSON *v = cJSON_GetObjectItem(cJSON_GetObjectItem(sons3dJ("bruits"), nom), "vol"); return cJSON_IsNumber(v) ? (float)(v->valuedouble < 0 ? 0 : v->valuedouble > 3 ? 3 : v->valuedouble) : 1; }
static int bruitPlace(const char *nom, float vol, float place, float haut) {
    if (!AUD || !cJSON_GetObjectItem(sons3dJ("bruits"), nom)) return 0;
    const char *gr = jstr(cJSON_GetObjectItem(sons3dJ("bruits"), nom), "groupe", ""); vol *= bruitVolume(nom) * sons3dVol(gr, 1);
    if (vol <= .001f) return 1;                                    /* coupé dans l'atelier : le silence, pas l'ancien bruitage */
    Son3 *b = bruitTrouver(nom); if (!b) return 0;
    bruitsJoues++; snprintf(bruitDernier, sizeof bruitDernier, "%s", nom);
    SDL_LockAudioDevice(AUD);
    int k = -1; double av = -1; for (int i = NBOUCLES; i < NCAN; i++) { if (!CAN[i].d) { k = i; break; } double a = CAN[i].pos / CAN[i].n; if (a > av) { av = a; k = i; } }
    CanalB *c = &CAN[k]; memset(c, 0, sizeof *c); c->n = b->n; c->pas = haut < .25f ? .25 : haut > 4 ? 4 : haut; c->vol = vol; canalPlace(c, place); snprintf(c->nom, sizeof c->nom, "%s", nom); if (bruitRetard > 0) c->pos = -bruitRetard * SR; bruitRetard = 0; c->d = b->d;
    SDL_UnlockAudioDevice(AUD);
    return 1;
}
/* le même son, jamais tout à fait pareil : sa hauteur change un peu (« varie » de sa fiche) */
static int bruit(const char *nom) {
    static unsigned g = 77; g = g * 1664525u + 1013904223u;       /* (jamais rand() : il sert au jeu) */
    float va = (float)jnum(cJSON_GetObjectItem(sons3dJ("bruits"), nom), "varie", 0);
    return bruitPlace(nom, 1, 0, 1 + va * ((float)(g >> 8) / 8388608.f - 1));
}
#define BRUIT(nom, sinon) do { if (!bruit(nom)) { sinon; } } while (0)

/* une boucle d'ambiance voulue à ce volume (0 : elle s'efface) */
static void boucleRegler(const char *nom, float vol) {
    int libre = -1, k = -1;
    for (int i = 0; i < NBOUCLES; i++) { if (CAN[i].d && !strcmp(CAN[i].nom, nom)) k = i; if (!CAN[i].d) libre = i; }
    if (k >= 0) { CAN[k].but = vol; return; }
    if (vol <= 0 || libre < 0 || !AUD) return;
    Son3 *b = bruitTrouver(nom); if (!b) return;
    SDL_LockAudioDevice(AUD);
    CanalB *c = &CAN[libre]; memset(c, 0, sizeof *c); c->n = b->n; c->pas = 1; c->boucle = 1; c->but = vol; c->g = c->r = 1; snprintf(c->nom, sizeof c->nom, "%s", nom); c->d = b->d;
    SDL_UnlockAudioDevice(AUD);
}
