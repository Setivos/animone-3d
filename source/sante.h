#pragma once
/* La boîte noire et la santé du jeu, comme Animone 2D (sante.h) ; sur le NAS : /api/jeu/sante_plantage et sante_rapport
   (serveur3d.py, donnees/sante/), vus dans la page d'admin.
   1. La boîte noire : si le jeu plante (Switch, téléphone ou PC), il écrit tout de suite <données>/plantage.txt : la version,
      l'appareil, l'écran, la carte, ce qui venait de se passer (les « traces ») et l'endroit du programme. Au lancement suivant,
      dès que le NAS répond, le rapport part vers le NAS puis le fichier est effacé. Pendant le plantage, rien que des fonctions sûres.
   2. La santé : toutes les SANTE_PERIODE secondes (et au démarrage), un bilan part vers le NAS : images par seconde (moyenne et
      les 1 % les plus lentes), à-coups (images de plus de 50 ms), temps de démarrage et de synchro.
   Rien n'est envoyé si le NAS est injoignable. Inclus par main.c après boutiques.h. */
#if !defined(__SWITCH__)
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#define SANTE_PERIODE 300               /* secondes entre deux bilans */
#define SANTE_ACOUP 0.05f               /* une image de plus de 50 ms : un à-coup qu'on voit */

static char santeAppareil[24] = "";      /* un numéro tiré au premier lancement (données/appareil.txt) */
static char santeChemin[700] = "";       /* données/plantage.txt, préparé d'avance (le plantage ne doit rien calculer) */
static char santeBoite[1600] = "";       /* ce qu'écrira la boîte noire : tenu à jour pendant le jeu */
static char santeTraces[6][64]; static int santeNTraces = 0;
static char santeEtapeTxt[120] = "";
static Uint32 santeDebut = 0, santeDemarrage = 0, santeSynchro = 0;
static struct { double somme; int n, acoups, hist[40]; float pire; } SAN;   /* hist : nombre d'images par tranche de 5 ms */
static float santeT = 0; static int santeEnvoyeDebut = 0, santePlantageEnvoye = 0;

static const char *santePlateforme(void) {
#ifdef __SWITCH__
    return "Switch";
#elif defined(__ANDROID__)
    return "Android";
#else
    return "PC";
#endif
}
static const char *santeEcran(int s) {
    static const char *N[] = {"titre", "choix", "monde", "combat", "évolution", "en ligne"};
    return s >= 0 && s < (int)(sizeof N / sizeof N[0]) ? N[s] : "?";
}
static void santeBoiteMaj(void) {
    size_t l = (size_t)snprintf(santeBoite, sizeof santeBoite, "version=%d\nappareil=%s\nplateforme=%s\njoueur=%s\necran=%s\ncarte=%s\nduree=%u\n",
                                ANIMONE3D_BUILD, santeAppareil, santePlateforme(), EL.nom, santeEcran(ETAT), C.id, (unsigned)((SDL_GetTicks() - santeDebut) / 1000));
    if (santeEtapeTxt[0] && l < sizeof santeBoite) l += (size_t)snprintf(santeBoite + l, sizeof santeBoite - l, "etape=%s\n", santeEtapeTxt);
    for (int i = 0; i < santeNTraces && l < sizeof santeBoite; i++) l += (size_t)snprintf(santeBoite + l, sizeof santeBoite - l, "trace=%s\n", santeTraces[i]);
}
/* une trace : ce qui vient de se passer (les 6 dernières vont dans le rapport de plantage) */
static void santeTrace(const char *fmt, ...) {
    char b[64]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    if (santeNTraces == 6) { memmove(santeTraces[0], santeTraces[1], sizeof santeTraces[0] * 5); santeNTraces = 5; }
    snprintf(santeTraces[santeNTraces++], sizeof santeTraces[0], "%s", b);
    santeBoiteMaj();
}
static void santeEtape(const char *fmt, ...) {
    va_list a; va_start(a, fmt); vsnprintf(santeEtapeTxt, sizeof santeEtapeTxt, fmt, a); va_end(a);
    santeBoiteMaj();
}
/* écrit la boîte noire, avec la cause et l'adresse (sans malloc ni printf : seulement des copies) */
static size_t santeAjout(char *b, size_t l, size_t cap, const char *s) { while (*s && l + 1 < cap) b[l++] = *s++; b[l] = 0; return l; }
static size_t santeHex(char *b, size_t l, size_t cap, unsigned long long v) {
    char t[19]; t[0] = '0'; t[1] = 'x'; for (int i = 0; i < 16; i++) t[2 + i] = "0123456789abcdef"[(v >> (60 - 4 * i)) & 15]; t[18] = 0;
    return santeAjout(b, l, cap, t);
}
static char santeCrash[2000];
#ifdef __SWITCH__
/* La Switch : libnx appelle __libnx_exception_handler quand le jeu fait une faute, sur sa propre pile. Le rapport donne la place
   dans le programme (« jeu+0x… »), à lire avec addr2line sur animone3d.elf de la même Release. */
u32 __nx_exception_ignoredebug = 1;
__attribute__((aligned(16))) u8 __nx_exception_stack[0x8000];
u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);
static u64 santeBase = 0, santeTaille = 0; static Handle santeFilMain = INVALID_HANDLE;
static size_t santeAdresse(char *b, size_t l, size_t cap, const char *cle, u64 a) {
    l = santeAjout(b, l, cap, cle);
    if (santeBase && a >= santeBase && a - santeBase < santeTaille) { l = santeAjout(b, l, cap, "jeu+"); l = santeHex(b, l, cap, a - santeBase); }
    else { l = santeAjout(b, l, cap, "hors du jeu "); l = santeHex(b, l, cap, a); }
    return santeAjout(b, l, cap, "\n");
}
void __libnx_exception_handler(ThreadExceptionDump *ctx) {
    unsigned d = ctx->error_desc;
    const char *c = d == 0x100 ? "saut vers une mauvaise adresse (faute d'instruction)"
                  : d == 0x101 ? "accès mémoire interdit (faute de données)"
                  : d == 0x102 ? "adresse de code mal alignée" : d == 0x103 ? "pile mal alignée"
                  : d == 0x104 ? "instruction inconnue ou piège" : d == 0x106 ? "erreur système (SError)"
                  : d == 0x301 ? "appel système refusé" : "faute inconnue";
    size_t l = 0, cap = sizeof santeCrash; santeCrash[0] = 0;
    l = santeAjout(santeCrash, l, cap, "cause="); l = santeAjout(santeCrash, l, cap, c); l = santeAjout(santeCrash, l, cap, "\n");
    l = santeAdresse(santeCrash, l, cap, "adresse=", ctx->pc.x);
    l = santeAdresse(santeCrash, l, cap, "retour=", ctx->lr.x);
    l = santeAjout(santeCrash, l, cap, "acces="); l = santeHex(santeCrash, l, cap, ctx->far.x); l = santeAjout(santeCrash, l, cap, "\n");
    l = santeAjout(santeCrash, l, cap, threadGetCurHandle() == santeFilMain ? "fil=principal\n" : "fil=un autre fil (réseau, images)\n");
    l = santeAjout(santeCrash, l, cap, santeBoite);
    if (santeChemin[0]) { FILE *f = fopen(santeChemin, "wb"); if (f) { fwrite(santeCrash, 1, l, f); fclose(f); } }
    svcExitProcess();
}
static void santeGardien(void) {
    MemoryInfo mi; u32 pi;
    if (R_SUCCEEDED(svcQueryMemory(&mi, &pi, (u64)(uintptr_t)&santeGardien))) { santeBase = mi.addr; santeTaille = mi.size; }
    santeFilMain = threadGetCurHandle();
}
#else
static void santeSignal(int sig, siginfo_t *si, void *uc) {
    (void)uc;
    const char *c = sig == SIGSEGV ? "faute de mémoire (SIGSEGV)" : sig == SIGABRT ? "arrêt forcé (SIGABRT)" : sig == SIGFPE ? "calcul impossible (SIGFPE)"
                  : sig == SIGILL ? "instruction inconnue (SIGILL)" : "faute de bus (SIGBUS)";
    size_t l = 0, cap = sizeof santeCrash; santeCrash[0] = 0;
    l = santeAjout(santeCrash, l, cap, "cause="); l = santeAjout(santeCrash, l, cap, c); l = santeAjout(santeCrash, l, cap, "\n");
    if (si) { l = santeAjout(santeCrash, l, cap, "acces="); l = santeHex(santeCrash, l, cap, (unsigned long long)(uintptr_t)si->si_addr); l = santeAjout(santeCrash, l, cap, "\n"); }
    l = santeAjout(santeCrash, l, cap, santeBoite);
    if (santeChemin[0]) { int fd = open(santeChemin, O_WRONLY | O_CREAT | O_TRUNC, 0644); if (fd >= 0) { ssize_t r = write(fd, santeCrash, l); (void)r; close(fd); } }
    signal(sig, SIG_DFL); raise(sig);          /* puis le plantage habituel */
}
static void santeGardien(void) {
    if (getenv("ANIMONE_SANS_BOITE") || AUTOTEST) return;
    int S[] = {SIGSEGV, SIGABRT, SIGFPE, SIGILL, SIGBUS};
    struct sigaction sa; memset(&sa, 0, sizeof sa); sa.sa_sigaction = santeSignal; sa.sa_flags = SA_SIGINFO; sigemptyset(&sa.sa_mask);
    for (size_t i = 0; i < sizeof S / sizeof S[0]; i++) sigaction(S[i], &sa, NULL);
}
#endif

/* envoyer au NAS sans attendre (un fil par envoi, la réponse est jetée) */
typedef struct { char url[700]; char *corps; } SanteEnvoi;
static int santeFil(void *u) { SanteEnvoi *e = (SanteEnvoi *)u; size_t n; unsigned char *r = httpRequete(e->url, e->corps, &n, 8); free(r); free(e->corps); free(e); return 0; }
static void santePoster(const char *quoi, char *corps) {    /* corps : alloué, libéré ici */
    if (!NAS.adresse[0] || NAS.etat == NAS_HORS_LIGNE || NAS.etat == NAS_AUCUN || getenv("ANIMONE_HORS_LIGNE")) { free(corps); return; }
    SanteEnvoi *e = (SanteEnvoi *)malloc(sizeof *e); if (!e) { free(corps); return; }
    snprintf(e->url, sizeof e->url, "%s/api/jeu/%s", NAS.adresse, quoi); e->corps = corps;
    SDL_Thread *t = SDL_CreateThread(santeFil, "sante", e); if (t) SDL_DetachThread(t); else { free(corps); free(e); }
}

static void santeInit(void) {
    santeDebut = SDL_GetTicks();
    snprintf(santeChemin, sizeof santeChemin, "%splantage.txt", DATA_DIR);
    char *d = lireDonnee("appareil.txt");
    if (d) { snprintf(santeAppareil, sizeof santeAppareil, "%.20s", d); free(d); }
    for (char *c = santeAppareil; *c; c++) if (!isalnum((unsigned char)*c)) { *c = 0; break; }
    if (!santeAppareil[0]) {
        unsigned long long g = (unsigned long long)time(NULL) * 6364136223846793005ULL ^ SDL_GetPerformanceCounter();   /* sans toucher au hasard du jeu */
        for (int i = 0; i < 12; i++) { g = g * 6364136223846793005ULL + 1442695040888963407ULL; santeAppareil[i] = "abcdefghjkmnpqrstuvwxyz23456789"[(g >> 33) % 31]; }
        santeAppareil[12] = 0; ecrireDonnee("appareil.txt", santeAppareil);
    }
    santeTrace("lancement");
    santeGardien();
}
/* le bilan des dernières minutes, puis on repart de zéro */
static void santeEnvoyer(const char *quand) {
    if (AUTOTEST) { memset(&SAN, 0, sizeof SAN); return; }
    double ips = SAN.somme > 0 ? SAN.n / SAN.somme : 0;
    int cible = SAN.n / 100, vus = 0; float lent = 0;      /* les 1 % les plus lentes : la tranche où l'on passe 1 % des images */
    for (int k = 39; k >= 0; k--) { vus += SAN.hist[k]; if (vus > cible) { lent = (k + 1) * 0.005f; break; } }
    cJSON *c = cJSON_CreateObject();
    cJSON_AddStringToObject(c, "appareil", santeAppareil); cJSON_AddStringToObject(c, "plateforme", santePlateforme());
    cJSON_AddNumberToObject(c, "version", ANIMONE3D_BUILD); cJSON_AddStringToObject(c, "joueur", EL.nom); cJSON_AddStringToObject(c, "quand", quand);
    cJSON_AddNumberToObject(c, "fps", (int)(ips * 10) / 10.0); cJSON_AddNumberToObject(c, "fpsLent", lent > 0 ? (int)(10 / lent) / 10.0 : 0);
    cJSON_AddNumberToObject(c, "acoups", SAN.acoups); cJSON_AddNumberToObject(c, "pire", (int)(SAN.pire * 1000)); cJSON_AddNumberToObject(c, "images", SAN.n);
    cJSON_AddNumberToObject(c, "duree", (int)SAN.somme); cJSON_AddNumberToObject(c, "demarrage", santeDemarrage); cJSON_AddNumberToObject(c, "synchro", santeSynchro);
    cJSON_AddStringToObject(c, "carte", C.id);
    santePoster("sante_rapport", cJSON_PrintUnformatted(c)); cJSON_Delete(c);
    memset(&SAN, 0, sizeof SAN);
}
/* après la synchro du lancement : le temps de démarrage, et le rapport d'un plantage d'avant s'il y en a un */
static void santeApresSynchro(Uint32 dureeSynchro) {
    santeSynchro = dureeSynchro; santeDemarrage = SDL_GetTicks() - santeDebut;
    santeTrace("synchro %u ms", (unsigned)dureeSynchro);
    if (santePlantageEnvoye || AUTOTEST) return;
    santePlantageEnvoye = 1;
    char *d = lireFichier(santeChemin, NULL);
    if (d && d[0]) {
        cJSON *c = cJSON_CreateObject();
        cJSON_AddStringToObject(c, "appareil", santeAppareil); cJSON_AddStringToObject(c, "plateforme", santePlateforme());
        cJSON_AddNumberToObject(c, "version", ANIMONE3D_BUILD); cJSON_AddStringToObject(c, "rapport", d);
        santePoster("sante_plantage", cJSON_PrintUnformatted(c)); cJSON_Delete(c);
        if (NAS.etat != NAS_HORS_LIGNE && NAS.etat != NAS_AUCUN) remove(santeChemin);
    }
    free(d);
}
/* chaque image : la durée de l'image, la boîte noire de temps en temps, et le bilan toutes les SANTE_PERIODE secondes */
static void santeImage(float dt) {
    static int vu = -1, n = 0;
    if (ETAT != vu) { santeTrace("écran %s", santeEcran(ETAT)); vu = ETAT; }
    if (++n % 30 == 0) santeBoiteMaj();
    { static int planter = -1; if (planter < 0) planter = getenv("ANIMONE_PLANTER") ? atoi(getenv("ANIMONE_PLANTER")) : 0;   /* essais : un vrai plantage */
      if (planter && n == planter) { santeTrace("essai de plantage"); santeBoiteMaj(); volatile int *rien = NULL; *rien = 1; } }
    if (dt <= 0) return;
    SAN.somme += dt; SAN.n++; if (dt > SAN.pire) SAN.pire = dt;
    if (dt > SANTE_ACOUP) SAN.acoups++;
    int k = (int)(dt * 200); SAN.hist[k < 0 ? 0 : k > 39 ? 39 : k]++;
    if (!santeEnvoyeDebut && SAN.n >= 300) { santeEnvoyeDebut = 1; santeEnvoyer("démarrage"); }
    santeT += dt;
    static float periode = 0; if (!periode) { const char *e = getenv("ANIMONE_SANTE_PERIODE"); periode = e && atof(e) > 0 ? (float)atof(e) : SANTE_PERIODE; }
    if (santeT >= periode) { santeT = 0; santeEnvoyer("en jeu"); }
}
