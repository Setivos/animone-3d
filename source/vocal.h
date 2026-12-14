/* vocal.h — le talkie-walkie (recopié d'Animone 2D) : des messages vocaux entre les joueurs en ligne, transmis par le NAS
   (serveur3d.py : vocal_envoyer, vocal_ecouter ; le fil réseau d'en_ligne.h envoie et va chercher : EL.voc*).

   On maintient un bouton pour parler (ZL sur la Switch et à la manette, V au clavier, le bouton micro à l'écran
   au doigt ; L et R tournent déjà la caméra) ; en le lâchant, le message part au NAS, qui le donne aux joueurs de la même carte (ou à tous, selon l'atelier).
   Le son voyage en 8 kHz « mu-law » (un octet par échantillon) : 10 secondes font 80 Ko.

   Le micro :
     - Android et PC : le micro de SDL (Android demande l'autorisation la première fois) ;
     - Switch : le service « audin:u », qui donne le casque-micro de la prise jack (« BuiltInHeadset ») ou un micro USB
       (« Uac », y compris le dongle USB-C de certains casques sans fil). Un casque Bluetooth sert à écouter (la Switch y
       envoie tout le son du jeu, les voix comprises) mais son micro n'est jamais donné aux jeux : on le dit au joueur.
       Le homebrew n'a pas d'accès officiel au micro : Options → Talkie-walkie → « Tester le micro » dit s'il capte un son,
       et on ne peut parler qu'après un test réussi sur cet appareil (avant, le bouton grisé l'explique).
   ANIMONE_MICRO_FAUX=1 : un micro imaginaire qui chante un la (essais automatiques). */
#pragma once

#define VOC_SR 8000
#define VOC_MAXS (VOC_SR * 32)

static struct {
    short *buf; volatile int n; int max;
    volatile float niveau;            /* ce que le micro capte en ce moment (0..1), pour la jauge */
    volatile int on;                  /* 1 = on enregistre */
    double acc; float somme; int cpt; int freq, ch;
    SDL_AudioDeviceID dev;
    int faux; double fauxPh, fauxT;
#ifdef __SWITCH__
    SDL_Thread *th; volatile int stop;
#endif
    char erreur[256];
} MIC;
static int micOK;                 /* 1 = le test du micro a capté un son sur cet appareil (gardé dans micro.txt) */

/* ---------------------------------------------------------------- mu-law (G.711) */
static unsigned char ulawEnc(int s) {
    int signe = 0; if (s < 0) { signe = 0x80; s = -s; }
    if (s > 32635) s = 32635;
    s += 0x84;
    int e = 7; for (int m = 0x4000; (s & m) == 0 && e > 0; m >>= 1) e--;
    int mant = (s >> (e + 3)) & 0x0F;
    return (unsigned char)~(signe | (e << 4) | mant);
}
static int ulawDec(unsigned char b) {
    b = (unsigned char)~b;
    int e = (b >> 4) & 7, m = b & 0x0F, s = (((m << 3) + 0x84) << e) - 0x84;
    return b & 0x80 ? -s : s;
}

/* ---------------------------------------------------------------- le micro */
static void micEchantillon(float s) {           /* un échantillon à MIC.freq, ramené à 8 kHz (moyenne) */
    MIC.somme += s; MIC.cpt++; MIC.acc += VOC_SR;
    if (MIC.acc < MIC.freq) return;
    MIC.acc -= MIC.freq;
    float v = MIC.somme / (MIC.cpt ? MIC.cpt : 1); MIC.somme = 0; MIC.cpt = 0;
    float a = fabsf(v); if (a > MIC.niveau) MIC.niveau = a; else MIC.niveau *= 0.9993f;
    if (MIC.n < MIC.max) { int x = (int)(v * 32767); if (x > 32767) x = 32767; if (x < -32768) x = -32768; MIC.buf[MIC.n] = (short)x; MIC.n = MIC.n + 1; }
}
#ifdef __SWITCH__
#include <malloc.h>
/* la Switch : le service « audin:u » (48 kHz, stéréo, 16 bits). On l'appelle nous-mêmes (et pas avec audinInitialize de
   libnx, qui n'ouvre que « BuiltInHeadset », la prise jack) pour pouvoir choisir le micro : la Switch connaît la prise jack
   (« BuiltInHeadset ») et les micros USB (« Uac » : un casque USB, ou le petit dongle USB-C de certains casques sans fil).
   Un micro Bluetooth, lui, n'est jamais donné aux jeux : la Switch n'envoie au Bluetooth que le son qui sort.
   Le test du micro essaie les micros l'un après l'autre et retient celui qui a capté un son (micro.txt). */
#define MIC_NOM_LG 0x100
static char micNoms[8][MIC_NOM_LG]; static int nmicNoms = 0;
static char micChoix[64] = "";        /* le micro qui a marché au dernier test (gardé dans micro.txt) */
static char micUtilise[64] = "";      /* le micro ouvert en dernier */
static int micTour = 0;               /* à chaque test raté, on essaie le micro suivant */
static Service micSrv, micIn; static Event micEv;
static const char *micNomLisible(const char *n) {
    if (!n || !n[0]) return "micro par défaut";
    if (strstr(n, "Uac") || strstr(n, "uac") || strstr(n, "Usb") || strstr(n, "USB")) return "micro USB";
    if (strstr(n, "Headset")) return "prise jack";
    return n;
}
static int micRang(const char *n) {   /* l'ordre d'essai : USB d'abord (s'il est là, c'est qu'on l'a branché), puis le reste, puis la prise jack */
    if (strstr(micNomLisible(n), "USB")) return 0;
    if (strstr(n, "Headset")) return 2;
    return 1;
}
static Result micLister(void) {
    bool nv = hosversionAtLeast(3, 0, 0); u32 n = 0;
    memset(micNoms, 0, sizeof micNoms);
    Result rc = serviceDispatchOut(&micSrv, nv ? 2 : 0, n,
        .buffer_attrs = { (nv ? SfBufferAttr_HipcAutoSelect : SfBufferAttr_HipcMapAlias) | SfBufferAttr_Out },
        .buffers = { { micNoms, sizeof micNoms } });
    nmicNoms = R_SUCCEEDED(rc) ? (int)(n > 8 ? 8 : n) : 0;
    for (int i = 0; i < nmicNoms; i++) micNoms[i][MIC_NOM_LG - 1] = 0;
    for (int i = 1; i < nmicNoms; i++)          /* trier : USB, autres, prise jack */
        for (int j = i; j > 0 && micRang(micNoms[j]) < micRang(micNoms[j - 1]); j--) {
            char t[MIC_NOM_LG]; memcpy(t, micNoms[j], MIC_NOM_LG); memcpy(micNoms[j], micNoms[j - 1], MIC_NOM_LG); memcpy(micNoms[j - 1], t, MIC_NOM_LG);
        }
    return rc;
}
static Result micOuvrirNom(const char *nom) {
    bool nv = hosversionAtLeast(3, 0, 0);
    char in[MIC_NOM_LG] = {0}, out[MIC_NOM_LG] = {0}; snprintf(in, sizeof in, "%s", nom);
    const struct { u32 sr; u32 ch; u64 pid; } e = { 48000, 0x00020000, 0 };
    struct { u32 sr; u32 ch; u32 fmt; u32 etat; } r = {0};
    u32 attr = nv ? SfBufferAttr_HipcAutoSelect : SfBufferAttr_HipcMapAlias;
    Result rc = serviceDispatchInOut(&micSrv, nv ? 3 : 1, e, r,
        .buffer_attrs = { attr | SfBufferAttr_In, attr | SfBufferAttr_Out },
        .buffers = { { in, MIC_NOM_LG }, { out, MIC_NOM_LG } },
        .in_send_pid = true, .in_num_handles = 1, .in_handles = { CUR_PROCESS_HANDLE },
        .out_num_objects = 1, .out_objects = &micIn);
    if (R_FAILED(rc)) return rc;
    if (r.fmt != PcmFormat_Int16) { serviceClose(&micIn); return MAKERESULT(Module_Libnx, LibnxError_BadInput); }
    MIC.freq = r.sr > 0 ? (int)r.sr : 48000; MIC.ch = r.ch > 0 && r.ch <= 8 ? (int)r.ch : 2;
    Handle h = INVALID_HANDLE;
    rc = serviceDispatch(&micIn, 4, .out_handle_attrs = { SfOutHandleAttr_HipcCopy }, .out_handles = &h);
    if (R_FAILED(rc)) { serviceClose(&micIn); return rc; }
    eventLoadRemote(&micEv, h, true);
    snprintf(micUtilise, sizeof micUtilise, "%s", nom);
    return 0;
}
static Result micAjouter(AudioInBuffer *b) {
    bool nv = hosversionAtLeast(3, 0, 0); u64 tag = (u64)b;
    return serviceDispatchIn(&micIn, nv ? 8 : 3, tag,
        .buffer_attrs = { (nv ? SfBufferAttr_HipcAutoSelect : SfBufferAttr_HipcMapAlias) | SfBufferAttr_In },
        .buffers = { { b, sizeof(*b) } });
}
static Result micRendus(AudioInBuffer **b, u32 *n) {
    bool nv = hosversionAtLeast(3, 0, 0);
    return serviceDispatchOut(&micIn, nv ? 9 : 5, *n,
        .buffer_attrs = { (nv ? SfBufferAttr_HipcAutoSelect : SfBufferAttr_HipcMapAlias) | SfBufferAttr_Out },
        .buffers = { { b, sizeof(*b) } });
}
/* le son sort-il dans un casque Bluetooth ? (1 oui, 0 non, -1 on ne sait pas) ; demandé au plus toutes les 2 secondes */
static int micSortieBT(void) {
    static int etat = -1; static Uint32 quand = 0; static int ouvert = 0;
    if (quand && SDL_GetTicks() - quand < 2000) return etat;
    quand = SDL_GetTicks() | 1;
    if (!ouvert) ouvert = R_SUCCEEDED(audctlInitialize()) ? 1 : -1;
    if (ouvert < 0) return etat = -1;
    AudioTarget t = AudioTarget_Invalid;
    if (R_FAILED(audctlGetActiveOutputTarget(&t)) && R_FAILED(audctlGetDefaultTarget(&t))) return etat = -1;
    return etat = t == AudioTarget_Bluetooth;
}
static const char *micSansMicro(void) {
    return micSortieBT() == 1
        ? "Le micro d'un casque Bluetooth ne marche pas sur Switch : branche un micro en jack ou en USB."
        : "Pas de micro : branche un casque-micro sur la prise jack ou en USB (pas en Bluetooth).";
}
static int micFilSwitch(void *ud) {
    (void)ud;
    Result rc = smGetService(&micSrv, "audin:u");
    if (R_FAILED(rc)) { snprintf(MIC.erreur, sizeof MIC.erreur, "Le service du micro ne répond pas (code %x).", rc); MIC.on = 0; return 0; }
    micLister();
    /* l'ordre d'essai : le micro du dernier test réussi, puis (en commençant au « tour » du test) les autres, puis le défaut */
    char essais[10][MIC_NOM_LG]; int ne = 0;
    if (micChoix[0]) for (int i = 0; i < nmicNoms; i++) if (!strcmp(micNoms[i], micChoix)) snprintf(essais[ne++], MIC_NOM_LG, "%s", micChoix);
    for (int k = 0; k < nmicNoms; k++) { const char *n = micNoms[(k + micTour) % nmicNoms]; int deja = 0; for (int j = 0; j < ne; j++) deja |= !strcmp(essais[j], n); if (!deja && ne < 9) snprintf(essais[ne++], MIC_NOM_LG, "%s", n); }
    essais[ne++][0] = 0;            /* "" = le micro par défaut de la Switch */
    rc = 1; for (int i = 0; i < ne && R_FAILED(rc); i++) rc = micOuvrirNom(essais[i]);
    if (R_FAILED(rc)) { snprintf(MIC.erreur, sizeof MIC.erreur, "%s", micSansMicro()); serviceClose(&micSrv); MIC.on = 0; return 0; }
    size_t t = ((size_t)MIC.freq * MIC.ch * 2 / 20 + 0xfff) & ~(size_t)0xfff;     /* 1/20 de seconde par tampon */
    AudioInBuffer b[3]; void *mem[3] = {0};
    int ok = 1;
    for (int i = 0; i < 3; i++) {
        mem[i] = memalign(0x1000, t);
        if (!mem[i]) { ok = 0; break; }
        memset(mem[i], 0, t);
        b[i].next = NULL; b[i].buffer = mem[i]; b[i].buffer_size = t; b[i].data_size = t; b[i].data_offset = 0;
        if (R_FAILED(micAjouter(&b[i]))) ok = 0;
    }
    if (ok && R_FAILED(rc = serviceDispatch(&micIn, 1))) { ok = 0; snprintf(MIC.erreur, sizeof MIC.erreur, "Le micro (%s) ne démarre pas (code %x).", micNomLisible(micUtilise), rc); }
    else if (!ok) snprintf(MIC.erreur, sizeof MIC.erreur, "Pas assez de mémoire pour le micro.");
    while (ok && !MIC.stop) {
        if (R_FAILED(eventWait(&micEv, 100000000ULL))) continue;      /* 100 ms au plus */
        for (int k = 0; k < 8; k++) {
            AudioInBuffer *rel = NULL; u32 n = 0;
            if (R_FAILED(micRendus(&rel, &n)) || !n || !rel) break;
            const s16 *d = (const s16 *)rel->buffer;
            size_t taille = rel->data_size < rel->buffer_size ? rel->data_size : rel->buffer_size;
            size_t m = taille / 2 / (size_t)MIC.ch;
            for (size_t i = 0; i < m; i++) { float v = 0; for (int c = 0; c < MIC.ch; c++) v += d[i * MIC.ch + c]; micEchantillon(v / MIC.ch / 32768.f); }
            micAjouter(rel);
        }
    }
    if (ok) serviceDispatch(&micIn, 2);
    eventClose(&micEv); serviceClose(&micIn); serviceClose(&micSrv);
    for (int i = 0; i < 3; i++) free(mem[i]);
    MIC.on = 0;
    return 0;
}
#else
static char micChoix[64] = "", micUtilise[64] = ""; static int micTour = 0;
static const char *micNomLisible(const char *n) { return n && n[0] ? n : "micro"; }
static int micSortieBT(void) { return -1; }
static void micCB(void *ud, Uint8 *st, int len) {
    (void)ud; const Sint16 *s = (const Sint16 *)st; int ch = MIC.ch > 0 ? MIC.ch : 1, n = len / 2 / ch;
    for (int i = 0; i < n; i++) { float v = 0; for (int c = 0; c < ch; c++) v += s[i * ch + c]; micEchantillon(v / ch / 32768.f); }
}
#endif
static void micFermer(void) {
#ifdef __SWITCH__
    if (MIC.th) { MIC.stop = 1; SDL_WaitThread(MIC.th, NULL); MIC.th = NULL; }
#else
    if (MIC.dev) { SDL_CloseAudioDevice(MIC.dev); MIC.dev = 0; }
#endif
    MIC.on = 0;
}
/* commence à enregistrer (au plus « sec » secondes) ; 0 = pas de micro (la raison dans MIC.erreur) */
static int micOuvrir(int sec) {
    micFermer();
    if (!MIC.buf) MIC.buf = (short *)malloc(sizeof(short) * VOC_MAXS);
    if (!MIC.buf) { snprintf(MIC.erreur, sizeof MIC.erreur, "Pas assez de mémoire pour le micro."); return 0; }
    MIC.max = sec * VOC_SR; if (MIC.max > VOC_MAXS) MIC.max = VOC_MAXS; if (MIC.max < VOC_SR) MIC.max = VOC_SR;
    MIC.n = 0; MIC.niveau = 0; MIC.acc = 0; MIC.somme = 0; MIC.cpt = 0; MIC.erreur[0] = 0;
    MIC.faux = getenv("ANIMONE_MICRO_FAUX") != NULL;
    if (MIC.faux) { MIC.freq = VOC_SR; MIC.ch = 1; MIC.fauxT = 0; MIC.on = 1; return 1; }
#ifdef __SWITCH__
    MIC.stop = 0; MIC.freq = 48000; MIC.ch = 2; MIC.on = 1;
    MIC.th = SDL_CreateThread(micFilSwitch, "animone-micro", NULL);
    if (!MIC.th) { MIC.on = 0; snprintf(MIC.erreur, sizeof MIC.erreur, "Le micro ne démarre pas."); return 0; }
    return 1;
#else
    SDL_AudioSpec want, have; SDL_zero(want); SDL_zero(have);
    want.freq = 16000; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 512; want.callback = micCB;
    MIC.dev = SDL_OpenAudioDevice(NULL, 1, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE | SDL_AUDIO_ALLOW_CHANNELS_CHANGE);
    if (!MIC.dev) {
        const char *e = SDL_GetError();
        if (e && strstr(e, "RECORD_AUDIO")) snprintf(MIC.erreur, sizeof MIC.erreur, "Autorise le micro pour Animone (réglages du téléphone → Applications → Animone → Autorisations).");
        else snprintf(MIC.erreur, sizeof MIC.erreur, "Pas de micro trouvé (%s).", e && e[0] ? e : "inconnu");
        return 0;
    }
    MIC.freq = have.freq > 0 ? have.freq : 16000; MIC.ch = have.channels > 0 ? have.channels : 1; MIC.on = 1;
    SDL_PauseAudioDevice(MIC.dev, 0);
    return 1;
#endif
}
/* le micro imaginaire des essais : un la (440 Hz) qui ondule, comme une voix qui chante */
static void micFauxMaj(float dt) {
    if (!MIC.faux || !MIC.on) return;
    int n = (int)(dt * VOC_SR + 0.5f);
    for (int i = 0; i < n; i++) {
        MIC.fauxPh += 440.0 / VOC_SR; if (MIC.fauxPh >= 1) MIC.fauxPh -= 1;
        MIC.fauxT += 1.0 / VOC_SR;
        micEchantillon((float)(sin(MIC.fauxPh * 2 * PI) * (0.25 + 0.15 * sin(MIC.fauxT * 6))));
    }
}
/* micro.txt : « 1 » si le test a capté un son, puis (Switch) le nom du micro qui a marché */
static void micSauverOK(void) { char v[80]; snprintf(v, sizeof v, "%d\n%s", micOK, micOK ? micChoix : ""); ecrireDonnee("micro.txt", v); }
static void micLireOK(void) {
    static int lu = 0; if (lu) return; lu = 1;
    char *d = lireDonnee("micro.txt"); micOK = d && d[0] == '1';
    if (d) { const char *nl = strchr((const char *)d, '\n'); if (nl) { snprintf(micChoix, sizeof micChoix, "%s", nl + 1); micChoix[strcspn(micChoix, "\r\n")] = 0; } }
    free(d);
}
/* le plus fort échantillon enregistré (0..32767) */
static int micPic(void) { int p = 0; for (int i = 0; i < MIC.n; i++) { int a = abs(MIC.buf[i]); if (a > p) p = a; } return p; }

/* ---------------------------------------------------------------- écouter */
static float *voixBuf = NULL;
static char voixNom[28]; static float voixT = 0, voixDuree = 0;
static int vocRecus = 0, vocEnvoyes = 0; static float vocDernierHz = 0, vocDerniereDuree = 0;   /* pour les essais */
/* joue n échantillons 8 kHz (de -32768 à 32767) : ramenés à 48 kHz, plus forts si besoin */
static void voixJouer(const short *s, int n, const char *nom) {
    if (n <= 0) return;
    int m = n * 6; float *o = (float *)malloc(sizeof(float) * (size_t)m); if (!o) return;
    int pic = 1; for (int i = 0; i < n; i++) { int a = abs(s[i]); if (a > pic) pic = a; }
    float g = 0.8f * 32767.f / pic; if (g > 6) g = 6; if (g < 1) g = 1;
    for (int i = 0; i < m; i++) { int k = i / 6; float t = (i % 6) / 6.f; float a = s[k], b = k + 1 < n ? s[k + 1] : 0; o[i] = (a + (b - a) * t) * g / 32768.f; }
    if (AUD) SDL_LockAudioDevice(AUD);
    float *ancien = voixBuf; VOIX.d = o; VOIX.pos = 0; VOIX.n = m; VOIX.vol = 0.9f + voixVol * 0.9f; voixBuf = o;
    if (AUD) SDL_UnlockAudioDevice(AUD);
    free(ancien);
    snprintf(voixNom, sizeof voixNom, "%s", nom ? nom : ""); voixDuree = n / (float)VOC_SR; voixT = 0;
    if (!AUD) { VOIX.n = 0; }       /* pas de son : on fait comme si c'était fini */
}
static int voixEnCours(void) { return voixBuf && VOIX.n; }
static void voixMenage(void) {
    if (voixBuf && !VOIX.n) { if (AUD) SDL_LockAudioDevice(AUD); VOIX.d = NULL; if (AUD) SDL_UnlockAudioDevice(AUD); free(voixBuf); voixBuf = NULL; }
}

/* ---------------------------------------------------------------- le test du micro (Options → Tester le micro) */
enum { MT_RIEN, MT_ECOUTE, MT_REJOUE, MT_FINI };
static int micTest = MT_RIEN; static float micTestT = 0; static char micTestMsg[256];
#define MIC_TEST_DUREE 3.f
#define MIC_SEUIL 700                 /* en dessous (environ 2 % du plus fort), c'est du silence */
static void micTestLancer(void) {
    voixMenage();
    if (!micOuvrir(4)) { micTest = MT_FINI; micOK = 0; micSauverOK(); snprintf(micTestMsg, sizeof micTestMsg, "%s", MIC.erreur); sfx_back(); return; }
    micTest = MT_ECOUTE; micTestT = 0; micTestMsg[0] = 0;
}
static void micTestMaj(float dt) {
    if (micTest == MT_ECOUTE) {
        micTestT += dt;
        if (MIC.erreur[0] || (!MIC.on && !MIC.faux)) { micFermer(); micTest = MT_FINI; micOK = 0; micSauverOK(); snprintf(micTestMsg, sizeof micTestMsg, "%s", MIC.erreur[0] ? MIC.erreur : "Le micro s'est arrêté."); return; }
        if (micTestT < MIC_TEST_DUREE) return;
        micFermer();
        int pic = micPic();
        micOK = pic >= MIC_SEUIL;
        if (micOK) snprintf(micChoix, sizeof micChoix, "%s", micUtilise); else { micChoix[0] = 0; micTour++; }
        micSauverOK();
        if (micOK) {
#ifdef __SWITCH__
            snprintf(micTestMsg, sizeof micTestMsg, "Le micro marche (%s) ! Écoute ce qu'il a entendu.", micNomLisible(micUtilise));
#else
            snprintf(micTestMsg, sizeof micTestMsg, "Le micro marche ! Écoute ce qu'il a entendu.");
#endif
            voixJouer(MIC.buf, MIC.n, ""); micTest = MT_REJOUE; sfx_ok();
        } else {
#ifdef __SWITCH__
            if (micSortieBT() == 1)
                snprintf(micTestMsg, sizeof micTestMsg, "Aucun son. Le micro Bluetooth ne marche pas sur Switch : branche-en un en jack ou en USB.");
            else
                snprintf(micTestMsg, sizeof micTestMsg, "Aucun son capté (%s). Branche un casque-micro (jack ou USB) et réessaie : je testerai l'autre.", micNomLisible(micUtilise));
#else
            snprintf(micTestMsg, sizeof micTestMsg, "Aucun son capté. Vérifie que le micro n'est pas coupé, puis réessaie en parlant fort.");
#endif
            micTest = MT_FINI; sfx_back();
        }
    } else if (micTest == MT_REJOUE && !voixEnCours()) micTest = MT_FINI;
}
/* ce que dit la ligne « Tester le micro » des options */
static const char *micEtat(void) {
    if (micTest == MT_ECOUTE) return "Parle maintenant...";
    if (micTest == MT_REJOUE) return "Écoute...";
    return micOK ? "Il marche" : "Pas encore testé";
}

/* ---------------------------------------------------------------- parler et recevoir pendant le jeu */
static int vocParle = 0, vocBloque = 0, vocAutoParle = 0, vocalBoutonOn = 0; static float vocParleT = 0;
/* à qui on parle : "" = à tous ceux qui entendent (la carte, ou tout le monde selon l'admin), sinon un seul joueur */
static char vocVers[20] = "", vocVersNom[44] = "";
/* le dernier message reçu, pour le réécouter (Options) */
static short *vocDernier = NULL; static int vocDernierN = 0, vocDernierPrive = 0; static char vocDernierNom[28] = "";
static void vocReecouter(void) { if (vocDernier && vocDernierN) voixJouer(vocDernier, vocDernierN, vocDernierNom); }
/* change le destinataire : tous, puis chaque joueur en ligne, puis tous */
static void vocVersSuivant(void) {
    int k = -1; for (int i = 0; i < EL.vNtous; i++) if (!strcmp(EL.vTousId[i], vocVers)) k = i;
    int s = k + 1;
    if (s < EL.vNtous) { snprintf(vocVers, sizeof vocVers, "%s", EL.vTousId[s]); snprintf(vocVersNom, sizeof vocVersNom, "%s", EL.vTous[s][0]); }
    else { vocVers[0] = 0; vocVersNom[0] = 0; }
}
static char vocJoues[16][12]; static int nvocJoues = 0;
static int vocDejaJoue(const char *id) { for (int i = 0; i < 16; i++) if (!strcmp(vocJoues[i], id)) return 1; return 0; }
static void vocalEnvoyer(void) {
    int n = MIC.n;
    if (n < VOC_SR / 2) { infoBreve("Trop court : garde le bouton appuyé pendant que tu parles."); return; }
    int pic = micPic();
    if (pic < MIC_SEUIL / 2) { infoBreve("Le micro n'a rien capté."); return; }
    float g = 0.85f * 32767.f / pic; if (g > 8) g = 8; if (g < 1) g = 1;       /* un micro faible est remonté */
    unsigned char *u = (unsigned char *)malloc((size_t)n);
    char *corps = (char *)malloc((size_t)n / 3 * 4 + 300);
    if (!u || !corps) { free(u); free(corps); return; }
    for (int i = 0; i < n; i++) u[i] = ulawEnc((int)(MIC.buf[i] * g));
    int prive = EL.vocPrive;
    int k = snprintf(corps, 200, "{\"id\":\"%s\",\"jeton\":\"%s\",\"vers\":\"%s\",\"audio\":\"", EL.id, EL.jeton, prive ? vocVers : "");
    k += (int)b64Encoder(u, (size_t)n, corps + k);
    snprintf(corps + k, 8, "\"}");
    SDL_LockMutex(EL.mx); free(EL.vocEnvoi); EL.vocEnvoi = corps; SDL_UnlockMutex(EL.mx);     /* le fil réseau l'envoie */
    free(u);
    vocEnvoyes++; compter("talkie", 1);
    char b[120]; if (prive && vocVers[0]) snprintf(b, sizeof b, "Message vocal envoyé à %s (%.0f s).", vocVersNom, n / (float)VOC_SR);
    else snprintf(b, sizeof b, "Message vocal envoyé (%.0f s).", n / (float)VOC_SR); infoBreve(b);
}
/* le bouton micro au doigt : sous le bouton du menu */
static void vocBouton(float *x, float *y, float *r) { *x = ECR_L - 90 * ECH; *y = 170 * ECH; *r = 44 * ECH; }
static int vocAppui(void) {
    if (SAISIE_ON) return 0;
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    if (k && k[SDL_SCANCODE_V]) return 1;
    if (btTenu(touches[ACT_PARLER])) return 1;     /* ZL (Options → Touches de la manette) */
    if (TACTILE) { float bx, by, br; vocBouton(&bx, &by, &br);
        for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && (DOIGTS[i].x - bx) * (DOIGTS[i].x - bx) + (DOIGTS[i].y - by) * (DOIGTS[i].y - by) < br * br) return 1; }
    return 0;
}
/* chaque image : le bouton pour parler, et les messages qui arrivent */
static void vocalMaj(float dt) {
    micLireOK();
    micFauxMaj(dt);
    voixMenage();
    if (voixEnCours()) voixT += dt;
    if (micTest == MT_ECOUTE || micTest == MT_REJOUE) { micTestMaj(dt); vocalBoutonOn = 0; return; }
    if (!EN_LIGNE || !EL.mx) { vocalBoutonOn = 0; return; }
    int ok, ntous; char rep[160] = ""; static int repN = 0;
    SDL_LockMutex(EL.mx); ok = !EL.vHors && EL.vocOk; ntous = EL.vNtous; if (EL.vocRepN != repN) { repN = EL.vocRepN; snprintf(rep, sizeof rep, "%s", EL.vocRep); } SDL_UnlockMutex(EL.mx);
    if (rep[0]) infoBreve(rep);                     /* la réponse du NAS à notre message (refusé, à valider…) */
    /* le bouton se montre dès que le NAS permet de parler ; s'il manque quelque chose (le test du micro, quelqu'un pour
       entendre), un appui explique quoi faire au lieu de laisser chercher un bouton invisible */
    vocalBoutonOn = ok && ETAT == E_MONDE && !MN.page && !M.nlignes && !cartesActif();
    int quelquun = ntous > 0 || EL.nautres > 0;
    int appui = vocAppui() || vocAutoParle;
    if (!appui) vocBloque = 0;
    if (vocParle) {
        vocParleT += dt;
        if (!appui || !vocalBoutonOn || MIC.n >= MIC.max || MIC.erreur[0] || (!MIC.on && !MIC.faux)) {
            micFermer(); vocParle = 0; vocBloque = appui;
            if (MIC.erreur[0]) infoBreve(MIC.erreur); else vocalEnvoyer();
        }
    } else if (appui && vocalBoutonOn && !vocBloque && !micOK) {
        sfx_back(); vocBloque = 1;
#ifdef __SWITCH__
        if (micSortieBT() == 1) infoBreve("Casque Bluetooth : pour parler, branche un micro (jack ou USB) puis teste-le dans les Options.");
        else
#endif
        infoBreve("Teste d'abord ton micro : Menu, Options, Tester le micro.");
    } else if (appui && vocalBoutonOn && !vocBloque && !quelquun) {
        sfx_back(); vocBloque = 1;
        infoBreve("Personne d'autre n'est en ligne pour t'entendre.");
    } else if (appui && vocalBoutonOn && !vocBloque) {
        int max = EL.vocMax;
        if (micOuvrir(max > 0 ? max : 10)) { vocParle = 1; vocParleT = 0; sfx_ok(); }
        else { infoBreve(MIC.erreur); vocBloque = 1; }
    }
    /* recevoir : un message à la fois, quand on ne parle pas soi-même */
    if (vocParle || voixEnCours()) return;
    SDL_LockMutex(EL.mx);
    if (EL.vocSon) {
        int n = EL.vocLen; short *s = (short *)malloc(sizeof(short) * (size_t)(n > 0 ? n : 1));
        if (s) {
            int passages = 0;
            for (int i = 0; i < n; i++) { s[i] = (short)ulawDec(EL.vocSon[i]); if (i && (s[i - 1] < 0) != (s[i] < 0)) passages++; }
            vocRecus++; vocDerniereDuree = n / (float)VOC_SR; vocDernierHz = n ? passages / 2.f / vocDerniereDuree : 0;
            if (voixEcoute) voixJouer(s, n, EL.vocNom);
            free(vocDernier); vocDernier = s; vocDernierN = n; vocDernierPrive = EL.vocPriveRecu; snprintf(vocDernierNom, sizeof vocDernierNom, "%s", EL.vocNom);
        }
        free(EL.vocSon); EL.vocSon = NULL; EL.vocLen = 0;
    } else if (voixEcoute && !EL.vHors && !EL.vocDemande[0]) {
        for (int i = 0; i < EL.nvocQ; i++) if (!vocDejaJoue(EL.vocQ[i])) {
            snprintf(EL.vocDemande, sizeof EL.vocDemande, "%s", EL.vocQ[i]);
            snprintf(vocJoues[nvocJoues], sizeof vocJoues[0], "%s", EL.vocQ[i]); nvocJoues = (nvocJoues + 1) % 16;
            break;
        }
    }
    SDL_UnlockMutex(EL.mx);
}
/* un petit micro dessiné (le texte de la police n'a pas d'emoji) */
static void dessinMicro(float x, float y, float t, Coul c) {
    rectR(x - t * 0.22f, y - t * 0.5f, t * 0.44f, t * 0.62f, t * 0.22f, c);
    rectR(x - t * 0.36f, y + t * 0.02f, t * 0.72f, t * 0.12f, t * 0.06f, c);
    rect(x - t * 0.045f, y + t * 0.14f, t * 0.09f, t * 0.28f, c);
    rect(x - t * 0.2f, y + t * 0.42f, t * 0.4f, t * 0.08f, c);
}
static void vocalDessiner2D(void) {
    if (vocParle) {                 /* on parle : le temps, et ce que le micro entend */
        int max = MIC.max / VOC_SR; float w = 420 * ECH, x = ECR_L / 2.f - w / 2, y = 18 * ECH;
        rectR(x, y, w, 70 * ECH, 35 * ECH, C4(0xd9534f, .92f));
        disque(x + 38 * ECH, y + 35 * ECH, (8 + 4 * sinf(TEMPS * 10)) * ECH, C4(0xffffff, 1));
        char b[80]; snprintf(b, sizeof b, "Tu parles... %d / %d s", (int)vocParleT, max); texte(b, x + 64 * ECH, y + 10 * ECH, 24 * ECH, C4(0xffffff, 1));
        float niv = clampf(MIC.niveau * 3.f, 0, 1);
        rectR(x + 64 * ECH, y + 44 * ECH, w - 100 * ECH, 12 * ECH, 6 * ECH, C4(0xffffff, .35f)); rectR(x + 64 * ECH, y + 44 * ECH, (w - 100 * ECH) * niv, 12 * ECH, 6 * ECH, C4(0xffffff, 1));
    } else if (voixEnCours() && voixNom[0]) {      /* quelqu'un nous parle */
        float w = 380 * ECH, x = ECR_L / 2.f - w / 2, y = 18 * ECH;
        rectR(x, y, w, 62 * ECH, 31 * ECH, C4(0x4a3550, .9f));
        dessinMicro(x + 36 * ECH, y + 28 * ECH, 34 * ECH, C4(0xffe08a, 1));
        char b[80]; snprintf(b, sizeof b, vocDernierPrive && !strcmp(voixNom, vocDernierNom) ? "%s te parle..." : "%s parle...", voixNom); texte(b, x + 66 * ECH, y + 16 * ECH, 25 * ECH, C4(0xffffff, 1));
        for (int k = 0; k < 5; k++) { float h = (8 + 14 * fabsf(sinf(TEMPS * 9 + k * 1.3f))) * ECH; rectR(x + w - 110 * ECH + k * 16 * ECH, y + 31 * ECH - h / 2, 9 * ECH, h, 4 * ECH, C4(0xffe08a, 1)); }
    }
    if (!vocalBoutonOn) return;
    if (TACTILE) {          /* le bouton au doigt, sous le menu */
        int pret = micOK && (EL.vNtous > 0 || EL.nautres > 0); float bx, by, br; vocBouton(&bx, &by, &br);
        disque(bx, by, br + 3 * ECH, C4(0x4a3550, .6f));
        disque(bx, by, br, vocParle ? C4(0xd9534f, .92f) : pret ? C4(0xfffaf2, .8f) : C4(0xdcd6de, .6f));
        dessinMicro(bx, by, 46 * ECH, vocParle ? C4(0xffffff, 1) : C4(0x2b2236, 1));
    } else if (!vocParle && micOK && EL.nautres > 0) {     /* un rappel discret quand quelqu'un est là */
        const char *t = MANETTE ? (touches[ACT_PARLER] == BT_ZL ? "ZL : parler" : "Ton bouton : parler") : "V : parler";
        rectR(ECR_L - 190 * ECH, ECR_H - 58 * ECH, 170 * ECH, 40 * ECH, 20 * ECH, C4(0xfffaf2, .75f));
        dessinMicro(ECR_L - 166 * ECH, ECR_H - 40 * ECH, 24 * ECH, C4(0x2b2236, 1));
        texte(t, ECR_L - 146 * ECH, ECR_H - 50 * ECH, 20 * ECH, C4(0x2b2236, 1));
    }
}
