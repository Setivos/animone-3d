/* nas.h — le contenu depuis le NAS : au lancement, le jeu demande au serveur d'Animone 3D (serveur/serveur3d.py)
   la liste des fichiers (/manifest.json) et ne télécharge que ce qui a changé, dans <données>/nas/.
   lireContenu (plat.h) prend d'abord cette copie, sinon le contenu rangé dans le jeu : sans NAS, on joue quand même.
   Adresse : <données>/serveur.txt, sinon ANIMONE3D_NAS (PC), sinon NAS_DEFAUT. */
#define NAS_DEFAUT "http://192.168.1.169:8886"
#ifndef ANIMONE3D_BUILD
#define ANIMONE3D_BUILD 0          /* le n de la Release (v0.1.<n>), donné par la CI ; 0 sur PC */
#endif

enum { NAS_AUCUN, NAS_A_JOUR, NAS_HORS_LIGNE, NAS_INCOMPLET, NAS_ANCIEN };
#define NAS_CHANGES_MAX 64
static struct {
    char adresse[256];
    int etat, telecharges, fichiers, rates;
    char changes[NAS_CHANGES_MAX][160]; int nchanges, tropDeChanges;   /* les fichiers téléchargés ou retirés par la dernière synchro */
} NAS;
static void nasNoterChange(const char *nom) {
    if (NAS.nchanges < NAS_CHANGES_MAX) snprintf(NAS.changes[NAS.nchanges++], sizeof NAS.changes[0], "%s", nom);
    else NAS.tropDeChanges = 1;
}
/* la dernière synchro a-t-elle changé un fichier qui commence par ce début de nom (ex. « cartes/ ») ? */
static int nasAChange(const char *debut) {
    if (NAS.tropDeChanges) return 1;
    for (int i = 0; i < NAS.nchanges; i++) if (!strncmp(NAS.changes[i], debut, strlen(debut))) return 1;
    return 0;
}

static void nasAdresse(void) {
    char *t = lireDonnee("serveur.txt");
    const char *e = getenv("ANIMONE3D_NAS");
    if (t && *t) snprintf(NAS.adresse, sizeof NAS.adresse, "%s", t);
    else if (e) snprintf(NAS.adresse, sizeof NAS.adresse, "%s", e);
    else snprintf(NAS.adresse, sizeof NAS.adresse, "%s", AUTOTEST ? "" : NAS_DEFAUT);   /* les tests ne vont pas sur le réseau sans qu'on le demande */
    free(t);
    char *f = NAS.adresse + strlen(NAS.adresse);                    /* sans retour à la ligne ni « / » à la fin */
    while (f > NAS.adresse && (f[-1] == '\n' || f[-1] == '\r' || f[-1] == ' ' || f[-1] == '/')) *--f = 0;
}
/* un nom de fichier venu du serveur : pas de « .. », pas de chemin absolu */
static int nasNomSur(const char *n) {
    if (!*n || *n == '/' || strstr(n, "..") || strchr(n, '\\') || strchr(n, ':')) return 0;
    return strlen(n) < 200;
}
/* le contenu du NAS est-il au moins aussi récent que le jeu ? Le paquet du NAS (animone3d-nas.zip) porte son numéro dans
   contenu/version.json ; un NAS resté sur une ancienne Release remplacerait les cartes et les données du jeu par de plus
   vieilles : dans ce cas le jeu n'utilise pas sa copie (le serveur se met à jour depuis GitHub : docs/NAS.md). */
static void nasVerifierVersion(void) {
    if (ANIMONE3D_BUILD <= 0) return;
    char *t = lireDonnee("nas/version.json"); cJSON *j = t ? cJSON_Parse(t) : NULL; free(t);
    int n = j ? (int)cJSON_GetNumberValue(cJSON_GetObjectItem(j, "build")) : 0; cJSON_Delete(j);
    if (n >= ANIMONE3D_BUILD) return;
    SDL_Log("NAS : son contenu (Release %d) est plus ancien que le jeu (%d) : on prend le contenu du jeu", n, ANIMONE3D_BUILD);
    CONTENU_NAS = 0; NAS.etat = NAS_ANCIEN;
}
/* progres(i, n) est appelé avant chaque téléchargement (pour l'écran de mise à jour) ; renvoie NAS.etat */
static int nasSynchro(void (*progres)(int, int)) {
    /* (pas de memset : au retour dans le jeu, la synchro tourne dans un fil et les autres lisent NAS.adresse pendant ce temps) */
    NAS.etat = NAS.telecharges = NAS.fichiers = NAS.rates = NAS.nchanges = NAS.tropDeChanges = 0; nasAdresse();
    if (!NAS.adresse[0]) return NAS.etat = NAS_AUCUN;
    char *t = lireDonnee("nas/manifest.json");
    cJSON *local = t ? cJSON_Parse(t) : NULL; free(t);
    if (!local) local = cJSON_CreateObject();
    cJSON *lf = cJSON_GetObjectItem(local, "fichiers");
    const char *connu = cJSON_GetStringValue(cJSON_GetObjectItem(local, "tout"));
#if defined(__SWITCH__)
    const char *console = "switch";
#elif defined(__ANDROID__)
    const char *console = "android";
#else
    const char *console = "pc";
#endif
    char url[640];                                             /* console et version : pour la page d'admin du NAS */
    snprintf(url, sizeof url, "%s/manifest.json?connu=%s&console=%s&version=%d", NAS.adresse, connu && lf ? connu : "", console, ANIMONE3D_BUILD);
    unsigned char *d = httpGet(url, NULL, 6);
    cJSON *m = d ? cJSON_Parse((char *)d) : NULL; free(d);
    if (!m) { SDL_Log("NAS %s injoignable : on joue avec la copie gardée", NAS.adresse); cJSON_Delete(local); return NAS.etat = NAS_HORS_LIGNE; }
    if (cJSON_GetObjectItem(m, "inchange")) { SDL_Log("NAS : contenu déjà à jour"); cJSON_Delete(m); cJSON_Delete(local); return NAS.etat = NAS_A_JOUR; }
    cJSON *rf = cJSON_GetObjectItem(m, "fichiers");
    if (!cJSON_IsObject(rf)) { cJSON_Delete(m); cJSON_Delete(local); return NAS.etat = NAS_HORS_LIGNE; }
    cJSON *garde = cJSON_CreateObject();                       /* ce qu'on a vraiment : pour reprendre la prochaine fois */
    NAS.fichiers = cJSON_GetArraySize(rf);
    int i = 0;
    for (cJSON *f = rf->child; f; f = f->next, i++) {
        const char *nom = f->string, *emp = cJSON_GetStringValue(f);
        if (!emp || !nasNomSur(nom)) continue;
        const char *avant = cJSON_GetStringValue(cJSON_GetObjectItem(lf, nom));
        char p[600]; snprintf(p, sizeof p, "nas/%s", nom);
        char ici[700]; snprintf(ici, sizeof ici, "%s%s", DATA_DIR, p); struct stat st;
        if (avant && !strcmp(avant, emp) && stat(ici, &st) == 0) { cJSON_AddStringToObject(garde, nom, emp); continue; }
        if (progres) progres(i, NAS.fichiers);
        size_t n = 0; char u[800]; snprintf(u, sizeof u, "%s/%s", NAS.adresse, nom);
        unsigned char *c = httpGet(u, &n, 30);
        if (c && ecrireOctets(p, c, n)) { cJSON_AddStringToObject(garde, nom, emp); NAS.telecharges++; nasNoterChange(nom); }
        else { NAS.rates++; SDL_Log("NAS : %s n'a pas pu être téléchargé", nom); }
        free(c);
    }
    /* les fichiers retirés du NAS : la copie s'en va (le jeu reprend ceux qu'il a en lui) */
    for (cJSON *f = lf ? lf->child : NULL; f; f = f->next)
        if (!cJSON_GetObjectItem(rf, f->string) && nasNomSur(f->string)) { char q[700]; snprintf(q, sizeof q, "%snas/%s", DATA_DIR, f->string); remove(q); nasNoterChange(f->string); }
    cJSON *nouveau = cJSON_CreateObject();
    cJSON_AddItemToObject(nouveau, "fichiers", garde);
    if (!NAS.rates) cJSON_AddStringToObject(nouveau, "tout", cJSON_GetStringValue(cJSON_GetObjectItem(m, "tout")) ? cJSON_GetStringValue(cJSON_GetObjectItem(m, "tout")) : "");
    char *s = cJSON_PrintUnformatted(nouveau);
    platMkdirP(DATA_DIR); { char q[700]; snprintf(q, sizeof q, "%snas/", DATA_DIR); platMkdirP(q); }
    ecrireDonnee("nas/manifest.json", s);
    free(s); cJSON_Delete(nouveau); cJSON_Delete(m); cJSON_Delete(local);
    SDL_Log("NAS : %d fichier(s) téléchargé(s) sur %d%s", NAS.telecharges, NAS.fichiers, NAS.rates ? " (il en manque : on réessaiera)" : "");
    return NAS.etat = NAS.rates ? NAS_INCOMPLET : NAS_A_JOUR;
}

/* ---- au retour dans le jeu (steve, 2026-12-21 : « quand je publie des changements d'une carte, le jeu sur Android
   après réouverture ne change rien ») : sur Android, rouvrir le jeu le reprend là où il était, sans repasser par le
   lancement, donc sans redemander au NAS ce qui a été publié. Quand le jeu revient au premier plan après être resté
   derrière, on refait la synchro, dans un fil à part (un NAS injoignable ne fige pas le jeu) ; main.c (nasRetourMaj)
   relit ensuite la carte où l'on est si elle a changé. Le reste du contenu publié est pris au prochain lancement. */
#define NAS_RETOUR_MS 3000            /* resté derrière moins longtemps (un coup d'œil ailleurs) : on ne redemande rien */
static struct { SDL_Thread *fil; SDL_atomic_t fini; } NASR;
static int nasRetourFil(void *ud) { (void)ud; nasSynchro(NULL); SDL_AtomicSet(&NASR.fini, 1); return 0; }
static int nasRetourLancer(void) {
    if (NASR.fil) return 0;
    char ad[256]; snprintf(ad, sizeof ad, "%s", NAS.adresse);
    if (!ad[0]) { nasAdresse(); snprintf(ad, sizeof ad, "%s", NAS.adresse); }
    if (!ad[0]) return 0;
    SDL_AtomicSet(&NASR.fini, 0);
    NASR.fil = SDL_CreateThread(nasRetourFil, "nas-retour", NULL);
    return NASR.fil != NULL;
}
/* la synchro du retour est-elle finie ? 1 : oui (NAS.telecharges, nasAChange disent ce qui a changé) ; une seule fois */
static int nasRetourFini(void) {
    if (!NASR.fil || !SDL_AtomicGet(&NASR.fini)) return 0;
    SDL_WaitThread(NASR.fil, NULL); NASR.fil = NULL;
    if (NAS.etat != NAS_HORS_LIGNE && NAS.etat != NAS_AUCUN) { CONTENU_NAS = 1; nasVerifierVersion(); }
    return 1;
}
