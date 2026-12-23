/* audio.h — recopié d'Animone 2D (les mêmes musiques et bruitages) : petit synthétiseur, musique séquencée + bruitages, tous générés par le jeu.
   L'atelier peut les remplacer : musiques/<nom>.ogg (choisies dans jeu.json → musiques, ou par carte)
   et sons/<bruitage>.ogg|.wav. La musique en fichier est décodée au fil de l'eau (stb_vorbis).
   Propre à la 3D (2026-12-23) : la sortie est en stéréo, une musique s'efface pendant que la suivante arrive (MF puis MFA), et
   bruitsMelanger (bruits.h) ajoute les ambiances et les petits bruits de contenu/sons3d.json. */
#pragma once
#include <SDL.h>
#include <math.h>
#include <stdint.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#pragma GCC diagnostic ignored "-Wtype-limits"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define error stbv_error
#include "stb_vorbis.c"
#undef error
#undef L
#undef C
#undef R
#pragma GCC diagnostic pop

#define SR 48000
#define TAU 6.28318530717958f
static int sonsPas = 1;              /* Options : les bruits de pas */
static int vibreOn = 1; static float vibreForce = 0.7f;   /* Options : les vibrations (sons3d.h) */
static float frand(void) { return (float)rand() / (float)RAND_MAX; }
static int contenuGen = 0;           /* le contenu a changé (relu) : les sons et les images du duel se rechargent */
enum { W_SINE, W_TRI, W_SAW, W_SQR, W_NOISE };
enum { F_NONE, F_LP, F_HP, F_BP };
enum { BUS_FX, BUS_MUS };

typedef struct {
    int on, wave, bus, filt, delay, pos, att, len;
    double ph; float f, fmul, vol, g, gmul, vibR, vibD, vibPh, F, damp, low, band; uint32_t rng;
} Voice;
#define NV 64
static Voice AV[NV];          /* (V dans Animone 2D : V est ici la vie au village) */
static SDL_AudioDeviceID AUD = 0;
static float musVol = 0.5f, fxVol = 0.8f;
static float dline[SR / 2]; static int dpos = 0;
static int dlen = (int)(SR * 0.30f);

/* séquenceur : accords (3 notes MIDI) par mesure, basse, batterie, mélodie */
typedef struct { int bpm; int ch[4][3]; int bass[4]; int drums; int arp; int oct; const signed char *mel; } Song;
enum { SONG_NONE = -1, SONG_TITRE = 0, SONG_VILLAGE, SONG_ROUTE, SONG_BOIS, SONG_COMBAT, SONG_VICTOIRE, SONG_NUIT, SONG_BRUME, SONG_ARCHIPEL, SONG_N };
/* mélodies : 16 pas par mesure x 4 mesures, 0 = silence, sinon note MIDI */
static const signed char MEL_TITRE[64] = {72,0,0,0,76,0,79,0,84,0,0,0,79,0,0,0, 77,0,0,0,81,0,84,0,81,0,0,0,77,0,0,0, 76,0,0,0,79,0,84,0,88,0,0,0,84,0,0,0, 86,0,84,0,83,0,79,0,84,0,0,0,0,0,0,0};
static const signed char MEL_VILLAGE[64] = {76,0,0,79,0,0,76,0,72,0,0,0,74,0,76,0, 77,0,0,81,0,0,77,0,74,0,0,0,72,0,74,0, 76,0,0,79,0,0,84,0,83,0,0,0,79,0,0,0, 81,0,79,0,77,0,74,0,72,0,0,0,0,0,0,0};
static const signed char MEL_ROUTE[64] = {79,0,79,0,83,0,86,0,0,0,83,0,79,0,0,0, 81,0,81,0,84,0,88,0,0,0,84,0,81,0,0,0, 78,0,78,0,81,0,86,0,0,0,81,0,78,0,0,0, 79,0,83,0,86,0,91,0,86,0,0,0,0,0,0,0};
static const signed char MEL_BOIS[64] = {69,0,0,0,0,0,72,0,76,0,0,0,0,0,0,0, 65,0,0,0,0,0,69,0,72,0,0,0,0,0,0,0, 67,0,0,0,0,0,71,0,74,0,0,0,0,0,76,0, 76,0,0,0,74,0,0,0,71,0,0,0,0,0,0,0};
static const signed char MEL_COMBAT[64] = {76,0,76,76,0,79,0,76,81,0,79,0,76,0,74,0, 77,0,77,77,0,81,0,77,84,0,81,0,77,0,76,0, 79,0,79,79,0,83,0,79,86,0,83,0,79,0,77,0, 76,0,79,0,83,0,88,0,86,0,83,0,79,0,0,0};
static const signed char MEL_VICTOIRE[64] = {72,0,72,72,76,0,79,0,84,0,0,0,0,0,0,0, 77,0,77,77,81,0,84,0,89,0,0,0,0,0,0,0, 79,0,79,79,83,0,86,0,91,0,0,0,0,0,0,0, 84,0,0,0,84,0,84,0,84,0,0,0,0,0,0,0};
/* la nuit (dehors), les routes de la Brume (région 2) et celles de l'Archipel (région 3) */
static const signed char MEL_NUIT[64] = {76,0,0,0,0,0,0,0,79,0,0,0,74,0,0,0, 72,0,0,0,0,0,0,0,71,0,0,0,0,0,0,0, 69,0,0,0,0,0,72,0,76,0,0,0,0,0,0,0, 74,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const signed char MEL_BRUME[64] = {69,0,0,72,0,0,74,0,76,0,0,0,74,0,72,0, 70,0,0,74,0,0,77,0,76,0,0,0,74,0,0,0, 67,0,0,71,0,0,74,0,72,0,0,0,71,0,69,0, 68,0,0,71,0,0,76,0,0,0,0,0,0,0,0,0};
static const signed char MEL_ARCHIPEL[64] = {79,0,81,0,83,0,0,86,0,0,83,0,81,0,79,0, 76,0,79,0,81,0,0,84,0,0,81,0,79,0,76,0, 74,0,76,0,79,0,0,83,0,0,79,0,76,0,74,0, 79,0,0,0,76,0,74,0,72,0,0,0,0,0,0,0};
static const Song SONGS[SONG_N] = {
    {92, {{60, 64, 67}, {65, 69, 72}, {60, 64, 67}, {67, 71, 74}}, {48, 41, 48, 43}, 0, W_TRI, 12, MEL_TITRE},
    {104, {{60, 64, 67}, {65, 69, 72}, {57, 60, 64}, {67, 71, 74}}, {48, 41, 45, 43}, 1, W_TRI, 12, MEL_VILLAGE},
    {120, {{67, 71, 74}, {60, 64, 67}, {62, 66, 69}, {67, 71, 74}}, {43, 48, 38, 43}, 1, W_TRI, 12, MEL_ROUTE},
    {84, {{57, 60, 64}, {53, 57, 60}, {55, 59, 62}, {52, 55, 59}}, {45, 41, 43, 40}, 0, W_SINE, 24, MEL_BOIS},
    {150, {{57, 60, 64}, {53, 57, 60}, {55, 59, 62}, {52, 56, 59}}, {45, 41, 43, 40}, 2, W_SQR, 12, MEL_COMBAT},
    {132, {{60, 64, 67}, {65, 69, 72}, {67, 71, 74}, {60, 64, 67}}, {48, 41, 43, 48}, 1, W_TRI, 12, MEL_VICTOIRE},
    {66, {{57, 60, 64}, {53, 57, 60}, {48, 52, 55}, {55, 59, 62}}, {45, 41, 36, 43}, 0, W_SINE, 24, MEL_NUIT},
    {96, {{57, 60, 64}, {58, 62, 65}, {55, 59, 62}, {52, 56, 59}}, {45, 46, 43, 40}, 0, W_TRI, 12, MEL_BRUME},
    {112, {{67, 71, 74}, {64, 67, 71}, {62, 66, 69}, {60, 64, 67}}, {43, 40, 38, 48}, 1, W_SINE, 12, MEL_ARCHIPEL}};
static volatile int songReq = SONG_NONE; static int songCur = -2, seqStep = 0; static double seqAcc = 0;

/* la musique en fichier (.ogg) : le fichier reste en mémoire, il est décodé petit à petit */
typedef struct { stb_vorbis *v; unsigned char *data; int rate, ch; short buf[4096 * 2]; int n, i; double frac; float l0, r0, l1, r1; float fondu; } MusFichier;
static MusFichier MF, MFA;           /* celle qui joue, et l'ancienne qui s'efface */
static float musMul = 1;             /* le volume des musiques réglé dans l'atelier (sons3d.json) */
static void bruitsMelanger(float *g, float *d);      /* bruits.h */
static char mfNom[48] = "";
/* les bruitages remplacés : décodés en entier (mono, 48 kHz) */
#define NSONS 40
static const char *SONS_NOMS[NSONS] = {"ok", "retour", "deplacer", "texte", "coup", "rate", "stat", "soin", "ko", "lancer", "bulle", "pop",
                                       "capture", "niveau", "evolution", "herbe", "rencontre", "porte", "objet", "fuite",
                                       /* le Duel d'Animones (contenu/sons/duel-*.wav, faits avec tools/art/sons-duel.cx.js) */
                                       "duel-poser", "duel-pioche", "duel-attaque", "duel-super", "duel-sort", "duel-victoire", "duel-defaite",
                                       "duel-booster", "duel-rare", "duel-brillante", "duel-ouvrir", "duel-classeur",
                                       /* le pack de la grande mise à jour : pas, eau, coffre, menu, achat, quête, médaille */
                                       "pas", "eau", "coffre", "menu", "achat", "quete", "succes", "feu"};
enum { SN_OK, SN_RETOUR, SN_DEPLACER, SN_TEXTE, SN_COUP, SN_RATE, SN_STAT, SN_SOIN, SN_KO, SN_LANCER, SN_BULLE, SN_POP,
       SN_CAPTURE, SN_NIVEAU, SN_EVOLUTION, SN_HERBE, SN_RENCONTRE, SN_PORTE, SN_OBJET, SN_FUITE,
       SN_DUEL_POSER, SN_DUEL_PIOCHE, SN_DUEL_ATTAQUE, SN_DUEL_SUPER, SN_DUEL_SORT, SN_DUEL_VICTOIRE, SN_DUEL_DEFAITE,
       SN_DUEL_BOOSTER, SN_DUEL_RARE, SN_DUEL_BRILLANTE, SN_DUEL_OUVRIR, SN_DUEL_CLASSEUR,
       SN_PAS, SN_EAU, SN_COFFRE, SN_MENU, SN_ACHAT, SN_QUETE, SN_SUCCES, SN_FEU };
static struct { float *d; int n; } SONS[NSONS]; static int sonsGen = -1;
static struct { const float *d; int n, pos; } LECT[8];
/* la musique choisie dans l'atelier pour chaque moment (titre, village, route, bois, combat, victoire) */
static char musPerso[SONG_N][48];

static inline float mtof(int m) { return 440.f * powf(2.f, (m - 69) / 12.f); }
static inline uint32_t xs32(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }

/* ajout de voix (à appeler verrouillé ou depuis le callback) */
static void voiceAdd(float t, float f, float dur, int wave, float vol, int bus, float slide, int filt, float fc, float q, float vib, float vd, float att) {
    int idx = -1;
    for (int i = 0; i < NV; i++) if (!AV[i].on) { idx = i; break; }
    if (idx < 0) return;
    Voice *v = &AV[idx]; memset(v, 0, sizeof(*v));
    v->on = 1; v->wave = wave; v->bus = bus; v->delay = (int)(t * SR); v->len = (int)(dur * SR); if (v->len < 8) v->len = 8;
    v->att = (int)((att > 0 ? att : 0.01f) * SR); if (v->att >= v->len) v->att = v->len / 2;
    v->f = f; v->fmul = slide > 0 ? powf(slide / f, 1.f / v->len) : 1.f; v->vol = vol;
    v->gmul = powf(0.0001f / vol, 1.f / (float)(v->len - v->att));
    v->vibR = vib; v->vibD = vd > 0 ? vd : 0.015f; v->rng = 0x9E3779B9u ^ (uint32_t)(idx * 7919 + v->len);
    v->filt = filt;
    if (filt) { if (fc > SR / 6.5f) fc = SR / 6.5f; v->F = 2.f * sinf(PI * fc / SR); v->damp = q > 0 ? 1.f / q : 1.414f; if (v->damp > 1.9f) v->damp = 1.9f; }
}
static void playStep(void) {
    const Song *s = &SONGS[songCur];
    int st = seqStep % 16, bar = (seqStep / 16) % 4; const int *ch = s->ch[bar];
    float spb = 60.f / s->bpm / 4;
    if (st == 0) for (int i = 0; i < 3; i++) voiceAdd(0, mtof(ch[i]), spb * 16, W_SAW, 0.014f, BUS_MUS, 0, F_LP, 900, 0.7f, 0, 0, 0.4f);
    int bh = s->drums == 2 ? (st % 2 == 0) : s->drums == 1 ? (st == 0 || st == 6 || st == 8 || st == 14) : (st == 0 || st == 8);
    if (bh) voiceAdd(0, mtof(s->bass[bar]), spb * (s->drums == 2 ? 1.8f : 3), W_TRI, 0.18f, BUS_MUS, 0, F_LP, 700, 0.7f, 0, 0, 0.01f);
    if (st % 2 == 0) {
        static const int pat[8] = {0, 1, 2, 3, 2, 1, 0, 1}; int i = pat[(st / 2) % 8];
        int m = (i == 3 ? ch[0] + 12 : ch[i]) + s->oct - 12;
        voiceAdd(0, mtof(m), spb * 1.8f, s->arp, s->arp == W_SQR ? 0.022f : 0.045f, BUS_MUS, 0, F_LP, s->arp == W_SQR ? 2200 : 5000, 0.7f, 0, 0, 0.01f);
    }
    if (s->mel) {
        int m = s->mel[(seqStep % 64)];
        if (m > 0) {
            int k = 1; while (k < 6 && s->mel[(seqStep + k) % 64] == 0) k++;
            voiceAdd(0, mtof(m), spb * (k + 0.6f), W_SQR, 0.045f, BUS_MUS, 0, F_LP, 3200, 0.7f, 5, 0.006f, 0.012f);
            voiceAdd(0, mtof(m), spb * (k + 0.6f), W_SINE, 0.07f, BUS_MUS, 0, F_NONE, 0, 0, 5, 0.006f, 0.012f);
        }
    }
    if (s->drums) {
        int kick = s->drums == 2 ? (st % 4 == 0) : (st == 0 || st == 8);
        if (kick) voiceAdd(0, 140, 0.22f, W_SINE, 0.3f, BUS_MUS, 40, F_NONE, 0, 0, 0, 0, 0.005f);
        if (s->drums == 2 && (st == 4 || st == 12)) voiceAdd(0, 1, 0.13f, W_NOISE, 0.14f, BUS_MUS, 0, F_BP, 1800, 1, 0, 0, 0.002f);
        if (s->drums == 2 ? (st % 2 == 0) : (st == 4 || st == 12)) voiceAdd(0, 1, 0.05f, W_NOISE, 0.04f, BUS_MUS, 0, F_HP, 7000, 0.7f, 0, 0, 0.002f);
    }
}
/* la musique en fichier : interpolée de sa fréquence vers 48 kHz, en boucle */
static void musFichierUn(MusFichier *m, float *g, float *d) {
    m->frac += (double)m->rate / SR;
    while (m->frac >= 1) {
        m->frac -= 1; m->l0 = m->l1; m->r0 = m->r1;
        if (m->i >= m->n) {
            m->n = stb_vorbis_get_samples_short_interleaved(m->v, 2, m->buf, 4096 * 2); m->i = 0;
            if (m->n <= 0) { stb_vorbis_seek_start(m->v); m->n = stb_vorbis_get_samples_short_interleaved(m->v, 2, m->buf, 4096 * 2); if (m->n <= 0) { m->n = 0; break; } }
        }
        m->l1 = m->buf[m->i * 2] / 32768.f; m->r1 = m->buf[m->i * 2 + 1] / 32768.f; m->i++;
    }
    float t = (float)m->frac, k = musVol * 1.1f * m->fondu * musMul;
    *g += (m->l0 + (m->l1 - m->l0) * t) * k; *d += (m->r0 + (m->r1 - m->r0) * t) * k;
}
static void audioCB(void *ud, Uint8 *stream, int len) {
    (void)ud;
    Sint16 *out = (Sint16 *)stream; int frames = len / 4;
    for (int n = 0; n < frames; n++) {
        if (songReq != songCur) { songCur = songReq; seqStep = 0; seqAcc = 0; }
        if (songCur >= 0) {
            seqAcc -= 1;
            if (seqAcc <= 0) { playStep(); seqStep++; seqAcc += SR * 60.0 / SONGS[songCur].bpm / 4; }
        }
        float mus = 0, fx = 0;
        for (int i = 0; i < NV; i++) {
            Voice *v = &AV[i]; if (!v->on) continue;
            if (v->delay > 0) { v->delay--; continue; }
            float s;
            if (v->wave == W_NOISE) s = (float)((int32_t)xs32(&v->rng)) / 2147483648.f;
            else {
                float fr = v->f; if (v->vibR > 0) { v->vibPh += TAU * v->vibR / SR; fr *= 1 + v->vibD * sinf(v->vibPh); }
                v->ph += fr / SR; if (v->ph >= 1) v->ph -= floor(v->ph);
                float p = (float)v->ph;
                switch (v->wave) {
                case W_SINE: s = sinf(p * TAU); break;
                case W_TRI: s = p < 0.5f ? p * 4 - 1 : 3 - p * 4; break;
                case W_SAW: s = p * 2 - 1; break;
                default: s = p < 0.5f ? 0.6f : -0.6f; break;
                }
                v->f *= v->fmul;
            }
            if (v->filt) {
                v->low += v->F * v->band; float hi = s - v->low - v->damp * v->band; v->band += v->F * hi;
                s = v->filt == F_LP ? v->low : v->filt == F_HP ? hi : v->band;
            }
            if (v->pos < v->att) v->g = v->vol * v->pos / (float)v->att; else { if (v->pos == v->att) v->g = v->vol; v->g *= v->gmul; }
            s *= v->g;
            if (v->bus == BUS_MUS) mus += s; else fx += s;
            if (++v->pos >= v->len) v->on = 0;
        }
        float d = dline[dpos]; dline[dpos] = mus * musVol + d * 0.25f; if (++dpos >= dlen) dpos = 0;
        float o = (mus * musVol + d * 0.22f) + fx * fxVol;
        float og = 0, od = 0;
        if (MF.v) { if (MF.fondu < 1) MF.fondu += 1.f / (SR * 0.9f); musFichierUn(&MF, &og, &od); }
        if (MFA.v && MFA.fondu > 0) { MFA.fondu -= 1.f / (SR * 1.1f); if (MFA.fondu > 0) musFichierUn(&MFA, &og, &od); }
        for (int k = 0; k < 8; k++) if (LECT[k].d) {      /* les bruitages en fichier */
            o += LECT[k].d[LECT[k].pos++] * fxVol * 0.9f;
            if (LECT[k].pos >= LECT[k].n) LECT[k].d = NULL;
        }
        bruitsMelanger(&og, &od);
        float c[2] = {o + og, o + od};
        for (int k = 0; k < 2; k++) {
            int vi = (int)(c[k] / (1.f + fabsf(c[k]) * 0.7f) * 30000); if (vi > 32767) vi = 32767; if (vi < -32768) vi = -32768;
            out[n * 2 + k] = (Sint16)vi;
        }
    }
}
static void audioInit(void) {
    SDL_AudioSpec want, have; SDL_zero(want);
    want.freq = SR; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024; want.callback = audioCB;
    AUD = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (AUD) SDL_PauseAudioDevice(AUD, 0);
}
/* où on en était dans les dernières musiques des cartes : elles reprennent là (après un combat, une maison…) */
static struct { char nom[48]; int pos; } REPRISE[6]; static int repriseI = 0, musReprendre = 0;
/* change la musique en fichier (nom = « » pour l'arrêter). Appelé depuis le fil principal. */
static void musiqueFichier(const char *nom) {
    if (!strcmp(nom, mfNom)) return;
    stb_vorbis *nv = NULL; unsigned char *nd = NULL; int rate = 0, ch = 0, i;
    if (nom[0]) {
        char rel[96]; snprintf(rel, sizeof rel, "musiques/%s.ogg", nom);
        size_t len; nd = (unsigned char *)lireContenu(rel, &len);
        if (nd) { int err = 0; nv = stb_vorbis_open_memory(nd, (int)len, &err, NULL);
            if (nv) { stb_vorbis_info in = stb_vorbis_get_info(nv); rate = (int)in.sample_rate; ch = in.channels; }
            else { free(nd); nd = NULL; } }
    }
    if (AUD) SDL_LockAudioDevice(AUD);
    if (MF.v && mfNom[0]) {
        for (i = 0; i < 6; i++) if (!strcmp(REPRISE[i].nom, mfNom)) break;
        if (i == 6) { i = repriseI; repriseI = (repriseI + 1) % 6; snprintf(REPRISE[i].nom, sizeof REPRISE[i].nom, "%s", mfNom); }
        REPRISE[i].pos = stb_vorbis_get_sample_offset(MF.v);
    }
    MusFichier vieux = MFA; MFA = MF; memset(&MF, 0, sizeof MF);
    if (AUD) SDL_UnlockAudioDevice(AUD);
    if (vieux.v) stb_vorbis_close(vieux.v);
    free(vieux.data);
    snprintf(mfNom, sizeof mfNom, "%s", nom);
    if (nv && musReprendre) for (i = 0; i < 6; i++) if (!strcmp(REPRISE[i].nom, nom) && REPRISE[i].pos > 0) { if (!stb_vorbis_seek(nv, (unsigned)REPRISE[i].pos)) stb_vorbis_seek_start(nv); break; }
    if (AUD) SDL_LockAudioDevice(AUD);
    MF.data = nd; MF.rate = rate > 0 ? rate : SR; MF.ch = ch; MF.v = nv;
    if (AUD) SDL_UnlockAudioDevice(AUD);
}
static void sonsCharger(void);
/* la musique d'un moment du jeu : celle de l'atelier si elle existe, sinon celle du synthétiseur */
static void setSong(int s) {
    sonsCharger();
    if (s >= 0 && s < SONG_N && musPerso[s][0]) {
        musiqueFichier(musPerso[s]);
        if (MF.v) { songReq = SONG_NONE; return; }
    }
    musiqueFichier("");
    songReq = s;
}
/* une musique précise (celle d'une carte), sinon le moment par défaut */
static void setSongNom(const char *nom, int defaut) {
    if (nom && nom[0]) { musiqueFichier(nom); if (MF.v) { songReq = SONG_NONE; return; } }
    setSong(defaut);
}
/* les bruitages de l'atelier (rechargés quand le contenu change) */
static int sonMax = 6;               /* secondes gardées d'un son (plus pour une boucle d'ambiance) */
static float *sonDecoder(const char *base, int *n) {
    char rel[96]; size_t len; unsigned char *d;
    snprintf(rel, sizeof rel, "sons/%s.ogg", base);
    if ((d = (unsigned char *)lireContenu(rel, &len))) {
        int ch = 0, rate = 0; short *pcm = NULL;
        int fr = stb_vorbis_decode_memory(d, (int)len, &ch, &rate, &pcm); free(d);
        if (fr <= 0 || !pcm || ch < 1 || rate < 1000) { free(pcm); return NULL; }
        int m = (int)((double)fr * SR / rate); if (m > SR * sonMax) m = SR * sonMax;
        float *o = (float *)malloc(sizeof(float) * (size_t)(m > 0 ? m : 1));
        if (o) for (int i = 0; i < m; i++) { double p = (double)i * rate / SR; int k = (int)p; if (k >= fr) k = fr - 1;
            float a = 0; for (int c = 0; c < ch; c++) a += pcm[k * ch + c]; o[i] = a / ch / 32768.f; }
        free(pcm); *n = o ? m : 0; return o;
    }
    snprintf(rel, sizeof rel, "sons/%s.wav", base);
    if ((d = (unsigned char *)lireContenu(rel, &len))) {
        SDL_AudioSpec sp; Uint8 *buf; Uint32 bl; float *o = NULL;
        SDL_RWops *rw = SDL_RWFromConstMem(d, (int)len);
        if (rw && SDL_LoadWAV_RW(rw, 1, &sp, &buf, &bl)) {
            SDL_AudioCVT cvt;
            if (SDL_BuildAudioCVT(&cvt, sp.format, sp.channels, sp.freq, AUDIO_F32SYS, 1, SR) >= 0) {
                cvt.len = (int)bl; cvt.buf = (Uint8 *)malloc((size_t)bl * (cvt.len_mult > 0 ? cvt.len_mult : 1) + 16);
                if (cvt.buf) { memcpy(cvt.buf, buf, bl); if (!cvt.needed || SDL_ConvertAudio(&cvt) == 0) {
                    int m = (cvt.needed ? cvt.len_cvt : (int)bl) / 4; if (m > SR * sonMax) m = SR * sonMax;
                    o = (float *)cvt.buf; *n = m; } else free(cvt.buf); }
            }
            SDL_FreeWAV(buf);
        }
        free(d); return o;
    }
    return NULL;
}
static void sonsCharger(void) {
    if (sonsGen == contenuGen) return;
    sonsGen = contenuGen;
    if (AUD) SDL_LockAudioDevice(AUD);
    for (int k = 0; k < 8; k++) LECT[k].d = NULL;
    if (AUD) SDL_UnlockAudioDevice(AUD);
    for (int i = 0; i < NSONS; i++) { free(SONS[i].d); SONS[i].d = NULL; SONS[i].n = 0; SONS[i].d = sonDecoder(SONS_NOMS[i], &SONS[i].n); }
    /* les musiques choisies pour chaque moment */
    static const char *MOM[SONG_N] = {"titre", "village", "route", "bois", "combat", "victoire", "nuit", "brume", "archipel"};
    memset(musPerso, 0, sizeof musPerso);
    cJSON *j = lireJSON("jeu.json");
    const cJSON *m = cJSON_GetObjectItem(j, "musiques");
    for (int i = 0; i < SONG_N; i++) snprintf(musPerso[i], sizeof musPerso[i], "%s", jstr((cJSON *)m, MOM[i], ""));
    cJSON_Delete(j);
}
/* joue le bruitage de l'atelier s'il existe (renvoie 1), sinon le jeu fait le sien */
static int sonPerso(int k) {
    sonsCharger();
    if (!AUD || k < 0 || k >= NSONS || !SONS[k].d || SONS[k].n <= 0) return 0;
    SDL_LockAudioDevice(AUD);
    int libre = 0; for (int i = 0; i < 8; i++) if (!LECT[i].d) { libre = i; break; }
    LECT[libre].d = SONS[k].d; LECT[libre].n = SONS[k].n; LECT[libre].pos = 0;
    SDL_UnlockAudioDevice(AUD);
    return 1;
}

/* ---- bruitages (appelés depuis le fil principal) ---- */
#define LK() if (!AUD) return; SDL_LockAudioDevice(AUD)
#define UL() SDL_UnlockAudioDevice(AUD)
static void tn(float t, float f, float dur, int w, float vol, float slide, float lp, float vib) { voiceAdd(t, f, dur, w, vol, BUS_FX, slide, lp > 0 ? F_LP : F_NONE, lp, 0.7f, vib, 0.015f, 0.01f); }
static void nz(float t, float dur, float vol, int ft, float fc, float q) { voiceAdd(t, 1, dur, W_NOISE, vol, BUS_FX, 0, ft, fc, q > 0 ? q : 0.7f, 0, 0, 0.003f); }
static void sfx_move(void) { if (sonPerso(SN_DEPLACER)) return; LK(); tn(0, 660, 0.04f, W_TRI, 0.06f, 0, 0, 0); UL(); }
static void sfx_ok(void) { if (sonPerso(SN_OK)) return; LK(); tn(0, 880, 0.06f, W_SQR, 0.05f, 0, 3000, 0); tn(0.05f, 1320, 0.1f, W_SQR, 0.05f, 0, 3000, 0); UL(); }
static void sfx_back(void) { if (sonPerso(SN_RETOUR)) return; LK(); tn(0, 520, 0.08f, W_TRI, 0.07f, 330, 0, 0); UL(); }
static void sfx_text(void) { if (sonPerso(SN_TEXTE)) return; LK(); tn(0, 1250, 0.025f, W_SINE, 0.035f, 0, 0, 0); UL(); }
static void sfx_hit(int fort) { if (sonPerso(SN_COUP)) return; LK(); nz(0, 0.14f, 0.28f, F_LP, fort ? 2400 : 1200, 0); tn(0, fort ? 320 : 240, 0.16f, W_SAW, 0.14f, 90, 1400, 0); UL(); }
static void sfx_miss(void) { if (sonPerso(SN_RATE)) return; LK(); nz(0, 0.18f, 0.1f, F_HP, 4000, 0); UL(); }
static void sfx_stat(int up) { if (sonPerso(SN_STAT)) return; LK(); for (int i = 0; i < 4; i++) tn(i * 0.06f, up ? 500 + i * 140 : 900 - i * 140, 0.09f, W_TRI, 0.09f, 0, 0, 0); UL(); }
static void sfx_heal(void) { if (sonPerso(SN_SOIN)) return; LK(); const float f[5] = {523, 659, 784, 1047, 1319}; for (int i = 0; i < 5; i++) tn(i * 0.07f, f[i], 0.22f, W_SINE, 0.12f, 0, 0, 0); UL(); }
static void sfx_faint(void) { if (sonPerso(SN_KO)) return; LK(); tn(0, 520, 0.55f, W_TRI, 0.14f, 110, 0, 0); UL(); }
static void sfx_throw(void) { if (sonPerso(SN_LANCER)) return; LK(); tn(0, 400, 0.3f, W_SINE, 0.1f, 1300, 0, 0); UL(); }
static void sfx_wobble(void) { if (sonPerso(SN_BULLE)) return; LK(); tn(0, 700, 0.07f, W_SINE, 0.1f, 500, 0, 0); tn(0.09f, 600, 0.07f, W_SINE, 0.1f, 450, 0, 0); UL(); }
static void sfx_pop(void) { if (sonPerso(SN_POP)) return; LK(); tn(0, 700, 0.08f, W_SINE, 0.14f, 1500, 0, 0); nz(0, 0.08f, 0.12f, F_HP, 3000, 0); UL(); }
static void sfx_capture(void) { if (sonPerso(SN_CAPTURE)) return; LK(); const float f[6] = {523, 659, 784, 1047, 784, 1047}; for (int i = 0; i < 6; i++) tn(i * 0.09f, f[i], 0.25f, W_SQR, 0.07f, 0, 3000, 0); tn(0.54f, 1319, 0.6f, W_TRI, 0.12f, 0, 0, 5); UL(); }
static void sfx_level(void) { if (sonPerso(SN_NIVEAU)) return; LK(); const float f[4] = {659, 784, 988, 1319}; for (int i = 0; i < 4; i++) tn(i * 0.08f, f[i], 0.2f, W_SQR, 0.07f, 0, 3000, 0); UL(); }
static void sfx_evo(void) { if (sonPerso(SN_EVOLUTION)) return; LK(); for (int i = 0; i < 10; i++) tn(i * 0.08f, 440 * powf(1.122f, (float)i), 0.2f, W_SINE, 0.1f, 0, 0, 6); UL(); }
static void sfx_grass(void) { if (sonPerso(SN_HERBE)) return; LK(); nz(0, 0.07f, 0.06f, F_BP, 2600, 2); UL(); }
static void sfx_encounter(void) { if (sonPerso(SN_RENCONTRE)) return; LK(); for (int i = 0; i < 6; i++) tn(i * 0.06f, i % 2 ? 880 : 660, 0.07f, W_SQR, 0.07f, 0, 2600, 0); UL(); }
static void sfx_door(void) { if (sonPerso(SN_PORTE)) return; LK(); tn(0, 300, 0.3f, W_SINE, 0.1f, 900, 0, 0); UL(); }
static void sfx_item(void) { if (sonPerso(SN_OBJET)) return; LK(); tn(0, 784, 0.08f, W_SQR, 0.06f, 0, 3000, 0); tn(0.07f, 1047, 0.08f, W_SQR, 0.06f, 0, 3000, 0); tn(0.14f, 1568, 0.2f, W_SQR, 0.06f, 0, 3000, 0); UL(); }
static void sfx_run(void) { if (sonPerso(SN_FUITE)) return; LK(); for (int i = 0; i < 4; i++) nz(i * 0.07f, 0.05f, 0.1f, F_BP, 1200, 2); UL(); }
/* le pack de la grande mise à jour (remplaçables dans l'atelier → Sons) */

static void sfx_pas(int sol) {   /* sol : 0 herbe/terre, 1 pierre/pavés, 2 sable, 3 bois (intérieur) */
    if (!sonsPas) return; if (sonPerso(SN_PAS)) return; LK();
    static const float FC[4] = {900, 2600, 1500, 600}; nz(0, sol == 2 ? 0.07f : 0.04f, sol == 1 ? 0.05f : 0.035f, F_BP, FC[sol & 3] * (0.9f + frand() * 0.2f), sol == 1 ? 3 : 1.5f);
    if (sol == 3) tn(0, 160, 0.05f, W_SINE, 0.05f, 90, 0, 0); UL(); }
static void sfx_eau(void) { if (sonPerso(SN_EAU)) return; LK(); nz(0, 0.22f, 0.09f, F_BP, 1100, 1.2f); tn(0.02f, 500, 0.12f, W_SINE, 0.05f, 900, 0, 0); UL(); }
static void sfx_coffre(void) { if (sonPerso(SN_COFFRE)) return; LK(); tn(0, 180, 0.12f, W_SAW, 0.06f, 140, 900, 0); const float f[3] = {784, 988, 1319}; for (int i = 0; i < 3; i++) tn(0.14f + i * 0.07f, f[i], 0.2f, W_SINE, 0.09f, 0, 0, 4); UL(); }
/* un feu de cheminée tout près (Animone 3D) : deux ou trois petits craquements ; pres : 0 loin, 1 devant */
static void sfx_feu(float pres) { if (sonPerso(SN_FEU)) return; LK(); int n = 1 + rand() % 3; for (int i = 0; i < n; i++) nz(i * .05f + (rand() % 60) / 1000.f, .012f + (rand() % 20) / 1000.f, pres * (.03f + (rand() % 40) / 1000.f), F_BP, 1400 + rand() % 2600, 3);
    nz(0, .35f, pres * .012f, F_LP, 500, 0); UL(); }
static void sfx_menu(void) { if (sonPerso(SN_MENU)) return; LK(); tn(0, 600, 0.05f, W_TRI, 0.06f, 900, 0, 0); tn(0.04f, 900, 0.06f, W_SINE, 0.05f, 0, 0, 0); UL(); }
static void sfx_achat(void) { if (sonPerso(SN_ACHAT)) return; LK(); tn(0, 1568, 0.06f, W_SQR, 0.04f, 0, 4000, 0); tn(0.06f, 2093, 0.18f, W_SINE, 0.07f, 0, 0, 0); nz(0, 0.05f, 0.04f, F_HP, 6000, 0); UL(); }
static void sfx_quete(void) { if (sonPerso(SN_QUETE)) return; LK(); const float f[5] = {523, 659, 784, 659, 1047}; for (int i = 0; i < 5; i++) tn(i * 0.1f, f[i], i == 4 ? 0.5f : 0.15f, W_TRI, 0.1f, 0, 0, i == 4 ? 5 : 0); UL(); }
static void sfx_succes(void) { if (sonPerso(SN_SUCCES)) return; LK(); const float f[4] = {880, 1109, 1319, 1760}; for (int i = 0; i < 4; i++) tn(i * 0.06f, f[i], 0.3f, W_SINE, 0.08f, 0, 0, 6); nz(0.24f, 0.3f, 0.03f, F_HP, 8000, 0); UL(); }

/* le cri d'un Animone : trois petites notes, toujours les mêmes pour une espèce (tirées de son nom), dans le timbre de son type */
/* le cri dans un fichier de l'atelier (sons/cris/<id>.ogg|.wav), gardé en mémoire pour les 12 derniers Animones entendus */
static struct { char id[32]; float *d; int n, gen; unsigned age; } CRIS[12]; static unsigned criAge = 0;
static int criFichier(const char *id) {
    if (!AUD || !id || !id[0]) return 0;
    int k = -1, vieux = 0;
    for (int i = 0; i < 12; i++) { if (CRIS[i].id[0] && CRIS[i].gen == contenuGen && !strcmp(CRIS[i].id, id)) { k = i; break; } if (CRIS[i].age < CRIS[vieux].age) vieux = i; }
    if (k < 0) {
        k = vieux; float *ancien = CRIS[k].d;
        SDL_LockAudioDevice(AUD); for (int i = 0; i < 8; i++) if (LECT[i].d && LECT[i].d == ancien) LECT[i].d = NULL; SDL_UnlockAudioDevice(AUD);
        free(ancien); CRIS[k].d = NULL; CRIS[k].n = 0;
        char base[48]; snprintf(base, sizeof base, "cris/%s", id); CRIS[k].d = sonDecoder(base, &CRIS[k].n);
        snprintf(CRIS[k].id, sizeof CRIS[k].id, "%s", id); CRIS[k].gen = contenuGen;
    }
    CRIS[k].age = ++criAge;
    if (!CRIS[k].d || CRIS[k].n <= 0) return 0;
    SDL_LockAudioDevice(AUD);
    int libre = 0; for (int i = 0; i < 8; i++) if (!LECT[i].d) { libre = i; break; }
    LECT[libre].d = CRIS[k].d; LECT[libre].n = CRIS[k].n; LECT[libre].pos = 0;
    SDL_UnlockAudioDevice(AUD);
    return 1;
}
static void sfx_cri(const char *id, const char *type) {
    if (criFichier(id)) return;
    LK(); unsigned h = 2166136261u; for (const char *q = id; *q; q++) { h ^= (unsigned char)*q; h *= 16777619u; }
    int w = !strcmp(type, "flamme") || !strcmp(type, "caillou") ? W_SAW : !strcmp(type, "etincelle") ? W_SQR : !strcmp(type, "onde") || !strcmp(type, "douceur") ? W_SINE : W_TRI;
    float base = 300 + (h % 600), t = 0;
    for (int i = 0; i < 3; i++) { float f = base * (1 + ((h >> (i * 5)) % 9) / 12.f); float d = 0.07f + ((h >> (i * 3 + 13)) % 4) * 0.03f;
        tn(t, f, d, w, 0.09f, f * (((h >> (i + 20)) & 1) ? 1.25f : 0.8f), w == W_SAW ? 2200 : 0, i == 2 ? 6 : 0); t += d * 0.85f; }
    /* une petite couleur selon le type : le givre tinte, la lumière scintille, la brise souffle, le caillou gronde, la feuille bruisse */
    if (!strcmp(type, "givre")) { tn(t, base * 2.5f, 0.18f, W_SINE, 0.05f, 0, 0, 9); tn(t + 0.05f, base * 3.3f, 0.14f, W_SINE, 0.035f, 0, 0, 9); }
    else if (!strcmp(type, "lumiere")) { for (int i = 0; i < 3; i++) tn(t + i * 0.04f, base * (2 + i * 0.5f), 0.1f, W_TRI, 0.04f, 0, 0, 0); }
    else if (!strcmp(type, "brise")) nz(0, t + 0.1f, 0.04f, F_BP, base * 3, 2);
    else if (!strcmp(type, "caillou")) tn(0, base * 0.35f, t + 0.05f, W_SAW, 0.06f, base * 0.25f, 700, 0);
    else if (!strcmp(type, "feuille")) nz(t * 0.5f, 0.12f, 0.03f, F_HP, 5000, 0);
    UL();
}
