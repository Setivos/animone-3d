/* nas.h — le contenu depuis le NAS : au lancement, le jeu demande au serveur d'Animone 3D (serveur/serveur3d.py)
   la liste des fichiers (/manifest.json) et ne télécharge que ce qui a changé, dans <données>/nas/.
   lireContenu (plat.h) prend d'abord cette copie, sinon le contenu rangé dans le jeu : sans NAS, on joue quand même.
   Adresse : <données>/serveur.txt, sinon ANIMONE3D_NAS (PC), sinon NAS_DEFAUT. */
#define NAS_DEFAUT "http://192.168.1.169:8096"

enum { NAS_AUCUN, NAS_A_JOUR, NAS_HORS_LIGNE, NAS_INCOMPLET };
static struct {
    char adresse[256];
    int etat, telecharges, fichiers, rates;
} NAS;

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
/* progres(i, n) est appelé avant chaque téléchargement (pour l'écran de mise à jour) ; renvoie NAS.etat */
static int nasSynchro(void (*progres)(int, int)) {
    memset(&NAS, 0, sizeof NAS); nasAdresse();
    if (!NAS.adresse[0]) return NAS.etat = NAS_AUCUN;
    char *t = lireDonnee("nas/manifest.json");
    cJSON *local = t ? cJSON_Parse(t) : NULL; free(t);
    if (!local) local = cJSON_CreateObject();
    cJSON *lf = cJSON_GetObjectItem(local, "fichiers");
    const char *connu = cJSON_GetStringValue(cJSON_GetObjectItem(local, "tout"));
    char url[600]; snprintf(url, sizeof url, "%s/manifest.json?connu=%s", NAS.adresse, connu && lf ? connu : "");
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
        if (c && ecrireOctets(p, c, n)) { cJSON_AddStringToObject(garde, nom, emp); NAS.telecharges++; }
        else { NAS.rates++; SDL_Log("NAS : %s n'a pas pu être téléchargé", nom); }
        free(c);
    }
    /* les fichiers retirés du NAS : la copie s'en va (le jeu reprend ceux qu'il a en lui) */
    for (cJSON *f = lf ? lf->child : NULL; f; f = f->next)
        if (!cJSON_GetObjectItem(rf, f->string) && nasNomSur(f->string)) { char q[700]; snprintf(q, sizeof q, "%snas/%s", DATA_DIR, f->string); remove(q); }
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
