#pragma once
/* Le jeu se met à jour tout seul, comme Animone 2D (maj.h).
   Le serveur 3D du NAS garde le .nro et l'APK de la dernière Release GitHub (serveur3d.py, maj_jeux : donnees/mises-a-jour/) et dit,
   sur /api/maj, quelle version il peut donner. Après la synchro, si elle est plus récente que ce jeu, l'écran titre propose de se
   mettre à jour :
     - Switch : le nouveau .nro remplace l'ancien sur la carte SD, puis le jeu se relance tout seul (envSetNextLoad) ;
     - Android : l'APK est téléchargée, puis Android ouvre son installeur (il faut toucher « Installer ») : Animone3DActivity.majApk.
   ANIMONE3D_BUILD = le n de la Release (v0.1.<n>) ; 0 = version d'essai, jamais mise à jour. Sur PC (essais) :
   ANIMONE_VERSION_JEU=<n> et ANIMONE_MAJ=1 font tout le chemin avec un faux .nro (<données>/maj-essai.nro). */

enum { MAJ_RIEN, MAJ_PROPOSE, MAJ_TELE, MAJ_ERREUR, MAJ_FINI, MAJ_INSTALLEUR, MAJ_AUTORISER };
static int majEtat = MAJ_RIEN, majDispo = 0, majSel = 0, majDejaVu = 0;
static long majTaille = 0;
static volatile long majFait = 0;
static volatile int majFin = 0;              /* pendant le téléchargement : 0 en cours, 1 fini, -1 raté */
static float majAttente = 0;
static char majMsg[200], majChemin[600] = "";

static int majVersionJeu(void) { const char *e = getenv("ANIMONE_VERSION_JEU"); return e ? atoi(e) : ANIMONE3D_BUILD; }
static const char *majSorte(void) {           /* la clé de /api/maj : ce que le NAS doit envoyer à cet appareil */
#ifdef __SWITCH__
    return "nro";
#elif defined(__ANDROID__)
    return "apk";
#else
    return getenv("ANIMONE_MAJ") ? "nro" : NULL;
#endif
}
static void majNoterChemin(const char *argv0) {   /* où est le .nro sur la carte SD (le Homebrew Menu le donne dans argv[0]) */
#ifdef __SWITCH__
    if (argv0 && !strncmp(argv0, "sdmc:/", 6) && strstr(argv0, ".nro")) snprintf(majChemin, sizeof majChemin, "%s", argv0);
    else snprintf(majChemin, sizeof majChemin, "sdmc:/switch/animone3d.nro");
#else
    (void)argv0;
    snprintf(majChemin, sizeof majChemin, "%smaj-essai.nro", DATA_DIR);
#endif
}

/* Après la synchro : le NAS a-t-il une version plus récente ? (une seule fois par lancement) */
static void majVerifier(void) {
    const char *k = majSorte(); int moi = majVersionJeu();
    if (majDejaVu || !k || moi <= 0 || !NAS.adresse[0] || NAS.etat == NAS_HORS_LIGNE || NAS.etat == NAS_AUCUN) return;
    if (AUTOTEST && !getenv("ANIMONE_MAJ")) return;
    majDejaVu = 1;
    char url[700]; snprintf(url, sizeof url, "%s/api/maj", NAS.adresse);
    size_t n = 0; unsigned char *d = httpGet(url, &n, 3); if (!d) return;
    cJSON *j = cJSON_Parse((const char *)d); free(d); if (!j) return;
    char kt[24]; snprintf(kt, sizeof kt, "%s_taille", k);
    int dispo = (int)jnum(j, k, 0);
    if (dispo > moi) { majDispo = dispo; majTaille = (long)jnum(j, kt, 0); majEtat = MAJ_PROPOSE; majSel = 0;
        SDL_Log("MAJ : version %d disponible (ce jeu : %d)", dispo, moi); }
    cJSON_Delete(j);
}

#ifdef __ANDROID__
/* Animone3DActivity.majApk / majApkFait / majApkFin (android/java) */
static jlong majJava(const char *nom, const char *sig, const char *url) {
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    jobject act = (jobject)SDL_AndroidGetActivity();
    if (!env || !act) return -1;
    jlong r = -1;
    jclass cls = (*env)->GetObjectClass(env, act);
    jmethodID mid = (*env)->GetStaticMethodID(env, cls, nom, sig);
    if (mid) {
        if (url) {
            jstring ju = (*env)->NewStringUTF(env, url);
            (*env)->CallStaticVoidMethod(env, cls, mid, act, ju, (jlong)majTaille);
            (*env)->DeleteLocalRef(env, ju); r = 0;
        } else if (sig[2] == 'J') r = (*env)->CallStaticLongMethod(env, cls, mid);
        else r = (*env)->CallStaticIntMethod(env, cls, mid);
        if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); r = -1; }
    } else if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
    return r;
}
#else
static size_t majEcrire(char *p, size_t s, size_t n, void *ud) { size_t w = fwrite(p, s, n, (FILE *)ud) * s; majFait += (long)w; return w; }
/* si le renommage est refusé : on recopie le nouveau .nro par-dessus l'ancien (vérifié ensuite octet par octet) */
static int majCopier(const char *src, const char *dst) {
    FILE *a = fopen(src, "rb"), *b = a ? fopen(dst, "wb") : NULL;
    int ok = a && b; char buf[65536]; size_t n;
    while (ok && (n = fread(buf, 1, sizeof buf, a)) > 0) ok = fwrite(buf, 1, n, b) == n;
    if (b && fclose(b) != 0) ok = 0;
    if (a) fclose(a);
    if (!ok) return 0;
    a = fopen(src, "rb"); b = fopen(dst, "rb");
    char buf2[65536]; size_t m; ok = a && b;
    while (ok) { n = fread(buf, 1, sizeof buf, a); m = fread(buf2, 1, sizeof buf2, b); if (n != m || memcmp(buf, buf2, n)) ok = 0; if (!n) break; }
    if (a) fclose(a);
    if (b) fclose(b);
    return ok;
}
/* le téléchargement du .nro, à côté de l'ancien ; il ne le remplace que s'il est complet et que c'est bien un .nro */
static int majFil(void *ud) {
    (void)ud;
    char url[700], tmp[620], ancien[620];
    snprintf(url, sizeof url, "%s/jeu/animone3d.nro", NAS.adresse);
    snprintf(tmp, sizeof tmp, "%s.nouveau", majChemin); snprintf(ancien, sizeof ancien, "%s.ancien", majChemin);
    FILE *f = fopen(tmp, "wb");
    if (!f) { snprintf(majMsg, sizeof majMsg, "Impossible d'écrire sur la carte SD."); majFin = -1; return 0; }
    CURL *c = curl_easy_init(); long http = 0; CURLcode r = CURLE_FAILED_INIT;
    if (c) {
        curl_easy_setopt(c, CURLOPT_URL, url);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, majEcrire);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
        curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 6L);
        curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1L);         /* plus rien pendant 30 s : c'est raté */
        curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
        curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(c, CURLOPT_USERAGENT, "Animone3D/0.1");
#ifdef __SWITCH__
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 0L);
#endif
        r = curl_easy_perform(c);
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &http);
        curl_easy_cleanup(c);
    }
    fclose(f);
    char tete[20] = {0}; long taille = 0;
    f = fopen(tmp, "rb");
    if (f) { if (fread(tete, 1, sizeof tete, f) != sizeof tete) memset(tete, 0, sizeof tete); fseek(f, 0, SEEK_END); taille = ftell(f); fclose(f); }
    if (r != CURLE_OK || http != 200 || (majTaille && taille != majTaille) || memcmp(tete + 16, "NRO0", 4)) {
        remove(tmp);
        snprintf(majMsg, sizeof majMsg, r != CURLE_OK ? "Le téléchargement s'est arrêté (Wi-Fi ?)." : "Le NAS n'a pas envoyé le bon fichier.");
        majFin = -1; return 0;
    }
#ifdef __SWITCH__
    romfsExit();          /* le contenu du jeu est lu dans le .nro (romfs) : tant qu'il est monté, la carte SD refuse de le remplacer */
#endif
    remove(ancien);
    int deplace = rename(majChemin, ancien) == 0;
    if (rename(tmp, majChemin) != 0 && !majCopier(tmp, majChemin)) {
        if (deplace) rename(ancien, majChemin);
        remove(tmp);
        snprintf(majMsg, sizeof majMsg, "Impossible de remplacer le jeu sur la carte SD (%s).", majChemin);
        majFin = -1; return 0;
    }
    remove(tmp); remove(ancien);
    majFin = 1;
    return 0;
}
#endif

static void majLancer(void) {
    majFait = 0; majFin = 0; majMsg[0] = 0; majAttente = 0;
#ifdef __ANDROID__
    char url[700]; snprintf(url, sizeof url, "%s/jeu/animone3d.apk", NAS.adresse);
    if (majJava("majApk", "(Landroid/app/Activity;Ljava/lang/String;J)V", url) < 0) {
        snprintf(majMsg, sizeof majMsg, "Le téléchargement n'a pas pu commencer."); majEtat = MAJ_ERREUR; return; }
#else
    SDL_Thread *th = SDL_CreateThread(majFil, "animone-maj", NULL);
    if (!th) { snprintf(majMsg, sizeof majMsg, "Le téléchargement n'a pas pu commencer."); majEtat = MAJ_ERREUR; return; }
    SDL_DetachThread(th);
#endif
    majEtat = MAJ_TELE;
}

/* L'écran titre : 1 si la fenêtre de mise à jour est ouverte (elle prend les touches) */
static int majTitreMaj(float dt) {
    if (majEtat == MAJ_RIEN) return 0;
    e2Toile(); e2Entrees(); gTime += dt;
    float bx = W / 2.f - 330, by = 520;
    if (majEtat == MAJ_TELE) {
#ifdef __ANDROID__
        majFait = (long)majJava("majApkFait", "()J", NULL);
        int fin = (int)majJava("majApkFin", "()I", NULL);
        if (fin == 1) majEtat = MAJ_INSTALLEUR;
        else if (fin == 2) majEtat = MAJ_AUTORISER;
        else if (fin < 0) { snprintf(majMsg, sizeof majMsg, "Le téléchargement s'est arrêté (Wi-Fi ?)."); majEtat = MAJ_ERREUR; }
#else
        if (majFin < 0) majEtat = MAJ_ERREUR;
        else if (majFin > 0) { majEtat = MAJ_FINI; majAttente = 0; SDL_Log("MAJ installée : %s", majChemin); }
#endif
        return 1;
    }
    if (majEtat == MAJ_FINI) {
#ifdef __SWITCH__
        if (envHasNextLoad()) {                 /* le Homebrew Menu relance le nouveau .nro dès qu'on quitte */
            majAttente += dt;
            if (majAttente > 1.5f) { envSetNextLoad(majChemin, majChemin); IN.quitter = 1; }
            return 1;
        }
#endif
        if (AUTOTEST) { IN.quitter = 1; return 1; }
        if (DIN.ok || DIN.back || tapIn(W / 2.f - 160, by, 320, 66)) IN.quitter = 1;
        return 1;
    }
    if (majEtat == MAJ_INSTALLEUR) { if (DIN.ok || DIN.back || tapIn(W / 2.f - 160, by, 320, 66)) majEtat = MAJ_RIEN; return 1; }
    /* proposer, raté, autoriser : deux boutons */
    if (DIN.left || DIN.up) majSel = 0;
    if (DIN.right || DIN.down) majSel = 1;
    int pick = DIN.ok ? majSel : -1;
    if (tapIn(bx, by, 310, 66)) pick = 0;
    if (tapIn(bx + 350, by, 310, 66)) pick = 1;
    if (DIN.back) pick = 1;
    if (AUTOTEST && getenv("ANIMONE_MAJ") && majEtat == MAJ_PROPOSE) pick = 0;     /* l'essai automatique accepte */
    if (pick == 0) majLancer(); else if (pick == 1) majEtat = MAJ_RIEN;
    return 1;
}
static void majTitreDessiner(void) {
    if (majEtat == MAJ_RIEN) return;
    e2Toile();
    fillRect(-2000, -2000, W + 4000, DH + 4000, RGBA(40, 20, 50, 0.45f));
    float w = 860, x = (W - w) / 2, y = 230, bx = W / 2.f - 330, by = 520;
    panel(x, y, w, 380, 24);
    char b[300]; double mo = majTaille / 1048576.0;
    switch (majEtat) {
    case MAJ_PROPOSE:
        text("Une nouvelle version d'Animone 3D est prête !", W / 2.f, y + 44, 28, INK, 1, 0, INK);
        snprintf(b, sizeof b, "Version 0.1.%d (tu as la 0.1.%d)", majDispo, majVersionJeu());
        text(b, W / 2.f, y + 90, 22, DOUX, 1, 0, DOUX);
#ifdef __ANDROID__
        snprintf(b, sizeof b, "Le jeu la télécharge depuis le NAS (%.1f Mo), puis Android te demande de toucher « Installer ». Ta partie est gardée.", mo);
#else
        snprintf(b, sizeof b, "Le jeu la télécharge depuis le NAS (%.1f Mo), la met à la place de l'ancienne sur la carte SD, puis redémarre tout seul. Ta partie est gardée.", mo);
#endif
        wrapText(b, x + 50, y + 140, w - 100, 21, INK, 28, -1, 1);
        button("Mettre à jour", bx, by, 310, 66, majSel == 0 && !touchMode, MINT);
        button("Plus tard", bx + 350, by, 310, 66, majSel == 1 && !touchMode, HEX(0xf1e8ee));
        break;
    case MAJ_TELE: {
        text("Téléchargement de la nouvelle version…", W / 2.f, y + 60, 26, INK, 1, 0, INK);
        float f = majTaille > 0 ? (float)majFait / majTaille : 0.08f + 0.05f * sinf(gTime * 4);
        f = fmaxf(0.02f, fminf(1, f));
        fillRRect(x + 60, y + 150, w - 120, 16, 8, HEX(0xeadfd0)); fillRRect(x + 60, y + 150, (w - 120) * f, 16, 8, PINK);
        snprintf(b, sizeof b, "%.1f Mo sur %.1f Mo", majFait / 1048576.0, mo);
        text(b, W / 2.f, y + 200, 22, DOUX, 1, 0, DOUX);
        text("Ne quitte pas le jeu.", W / 2.f, y + 260, 20, DOUX, 1, 0, DOUX);
    } break;
    case MAJ_FINI:
        text("C'est installé !", W / 2.f, y + 60, 30, INK, 1, 0, INK);
#ifdef __SWITCH__
        if (envHasNextLoad()) { text("Le jeu redémarre avec sa nouvelle version…", W / 2.f, y + 140, 22, DOUX, 1, 0, DOUX); break; }
#endif
        wrapText("Quitte le jeu puis relance-le depuis le Homebrew Menu : tu auras la nouvelle version.", x + 50, y + 120, w - 100, 21, INK, 28, -1, 1);
        button("Quitter", W / 2.f - 160, by, 320, 66, !touchMode, MINT);
        break;
    case MAJ_INSTALLEUR:
        text("Presque fini !", W / 2.f, y + 60, 30, INK, 1, 0, INK);
        wrapText("Android ouvre son installeur : touche « Installer » (ou « Mettre à jour »). Le jeu se ferme puis tu peux le relancer. Si tu as touché « Annuler », relance le jeu pour réessayer.",
                 x + 50, y + 120, w - 100, 21, INK, 28, -1, 1);
        button("D'accord", W / 2.f - 160, by, 320, 66, !touchMode, MINT);
        break;
    case MAJ_AUTORISER:
        text("Une autorisation à donner (une seule fois)", W / 2.f, y + 50, 26, INK, 1, 0, INK);
        wrapText("Dans la page qui s'est ouverte, active « Autoriser cette source » pour Animone 3D, reviens dans le jeu, puis touche « Réessayer ».",
                 x + 50, y + 110, w - 100, 21, INK, 28, -1, 1);
        button("Réessayer", bx, by, 310, 66, majSel == 0 && !touchMode, MINT);
        button("Plus tard", bx + 350, by, 310, 66, majSel == 1 && !touchMode, HEX(0xf1e8ee));
        break;
    case MAJ_ERREUR:
        text("La mise à jour n'a pas marché", W / 2.f, y + 50, 28, INK, 1, 0, INK);
        wrapText(majMsg[0] ? majMsg : "Un souci est arrivé.", x + 50, y + 110, w - 100, 21, INK, 28, -1, 1);
        wrapText("Le jeu actuel n'a pas changé : tu peux jouer comme avant.", x + 50, y + 180, w - 100, 21, DOUX, 28, -1, 1);
        button("Réessayer", bx, by, 310, 66, majSel == 0 && !touchMode, MINT);
        button("Plus tard", bx + 350, by, 310, 66, majSel == 1 && !touchMode, HEX(0xf1e8ee));
        break;
    }
}
