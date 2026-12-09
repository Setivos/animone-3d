/* en_ligne.h — jouer en ligne (zone 1, étape 3) : la partie vit sur le NAS (serveur/serveur3d.py, /api/jeu/…), à part de
   celle d'Animone 2D. Comme Animone 2D : une partie = un nom + un code à 4 chiffres ; on voit les autres joueurs qui sont
   sur la même carte (et l'Animone qui les suit), et « Qui joue ? » dit où est chacun.
   Le réseau tourne dans un fil à part (SDL_CreateThread) : la présence part deux fois par seconde et les sauvegardes
   partent dès qu'elles sont faites, sans jamais bloquer l'image. Copie locale : enligne.json (id, jeton, nom) pour reprendre
   sans retaper le code, enligne-sauvegarde.json (la dernière sauvegarde). */
#pragma once

#define EL_MAX 8          /* autres joueurs vus sur la carte */
#define EL_TOUS 24        /* lignes de « Qui joue ? » */
typedef struct { char id[12], nom[20], suit[32]; float x, z, angle; int marche, brillant, monture; } ElRecu;
typedef struct {
    ElRecu r; float x, z, angle, marcheT, vu; int ok;
    V3 suiv; float suivAngle; Lecteur lect;
} ElAutre;
static struct {
    char id[12], jeton[48], nom[20];
    SDL_Thread *fil; SDL_mutex *mx; SDL_atomic_t arret;
    char *aSauver; char presence[700]; int presenceNeuve;       /* à envoyer (sous mx) */
    ElRecu recu[EL_MAX]; int nrecu, recuNeuf;                    /* reçu (sous mx) */
    char tous[EL_TOUS][2][44]; int ntous;                        /* « Qui joue ? » : nom, lieu (sous mx) */
    int horsLigne, envois, reponses;                             /* (sous mx) */
    ElAutre autres[EL_MAX]; int nautres;                         /* ce qu'on dessine (fil du jeu) */
    char vTous[EL_TOUS][2][44]; int vNtous, vHors;
    float tPresence;
    Mesh corps[6]; int corpsFaits;
} EL;

/* ---- une demande au NAS (bloquante : écrans du titre, ou depuis le fil réseau) ---- */
static cJSON *elDemandeTexte(const char *quoi, const char *corps, int delai) {
    if (!NAS.adresse[0]) nasAdresse();
    if (!NAS.adresse[0]) return NULL;
    char url[400]; snprintf(url, sizeof url, "%s/api/jeu/%s", NAS.adresse, quoi);
    unsigned char *r = httpRequete(url, corps, NULL, delai);
    cJSON *j = r ? cJSON_Parse((char *)r) : NULL; free(r);
    return j;
}
/* corps : un objet cJSON (libéré ici) ; avec la partie ouverte, on y ajoute id et jeton */
static cJSON *elDemande(const char *quoi, cJSON *corps, int avecJeton) {
    if (!corps) corps = cJSON_CreateObject();
    if (avecJeton) { cJSON_AddStringToObject(corps, "id", EL.id); cJSON_AddStringToObject(corps, "jeton", EL.jeton); }
    char *t = cJSON_PrintUnformatted(corps); cJSON_Delete(corps);
    cJSON *r = elDemandeTexte(quoi, t, 8); free(t);
    return r;
}
static const char *elErreur(cJSON *r) { return r ? cJSON_GetStringValue(cJSON_GetObjectItem(r, "erreur")) : "Le NAS ne répond pas."; }

/* ---- le fil réseau ---- */
static int elFil(void *u) {
    (void)u;
    while (!SDL_AtomicGet(&EL.arret)) {
        char *sv = NULL, pr[700]; pr[0] = 0;
        SDL_LockMutex(EL.mx);
        sv = EL.aSauver; EL.aSauver = NULL;
        if (EL.presenceNeuve) { memcpy(pr, EL.presence, sizeof pr); EL.presenceNeuve = 0; }
        SDL_UnlockMutex(EL.mx);
        if (sv) {
            size_t n = strlen(sv) + 200; char *c = (char *)malloc(n);
            snprintf(c, n, "{\"id\":\"%s\",\"jeton\":\"%s\",\"partie\":%s}", EL.id, EL.jeton, sv);
            cJSON *r = elDemandeTexte("sauver", c, 10); free(c);
            int ok = r && cJSON_GetObjectItem(r, "ok");
            if (!ok) SDL_Log("en ligne : sauvegarde non envoyée (%s)", elErreur(r) ? elErreur(r) : "?");
            cJSON_Delete(r);
            SDL_LockMutex(EL.mx);
            if (!ok && !EL.aSauver) EL.aSauver = sv; else free(sv);      /* ratée : on la renverra (si rien de plus neuf) */
            EL.horsLigne = !ok;
            SDL_UnlockMutex(EL.mx);
            if (!ok) SDL_Delay(1500);
        }
        if (pr[0]) {
            cJSON *r = elDemandeTexte("presence", pr, 5);
            SDL_LockMutex(EL.mx);
            EL.envois++;
            if (r && cJSON_GetObjectItem(r, "ici")) {
                EL.reponses++; EL.horsLigne = 0; EL.nrecu = 0; EL.ntous = 0; EL.recuNeuf = 1;
                cJSON *o;
                cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "ici")) if (EL.nrecu < EL_MAX) {
                    ElRecu *e = &EL.recu[EL.nrecu++];
                    snprintf(e->id, sizeof e->id, "%s", jstr(o, "id", "")); snprintf(e->nom, sizeof e->nom, "%s", jstr(o, "nom", "?"));
                    snprintf(e->suit, sizeof e->suit, "%s", jstr(o, "suit", ""));
                    e->x = (float)jnum(o, "x", 0); e->z = (float)jnum(o, "z", 0); e->angle = (float)jnum(o, "angle", 0);
                    e->marche = (int)jnum(o, "marche", 0); e->brillant = (int)jnum(o, "brillant", 0); e->monture = (int)jnum(o, "monture", 0);
                }
                cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "tous")) if (EL.ntous < EL_TOUS) {
                    snprintf(EL.tous[EL.ntous][0], 44, "%s", jstr(o, "nom", "?")); snprintf(EL.tous[EL.ntous][1], 44, "%s", jstr(o, "lieu", "")); EL.ntous++;
                }
            } else EL.horsLigne = 1;
            SDL_UnlockMutex(EL.mx);
            cJSON_Delete(r);
        }
        SDL_Delay(60);
    }
    return 0;
}

static void elLocalEcrire(void) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddStringToObject(j, "id", EL.id); cJSON_AddStringToObject(j, "jeton", EL.jeton); cJSON_AddStringToObject(j, "nom", EL.nom);
    char *t = cJSON_Print(j); ecrireDonnee("enligne.json", t); free(t); cJSON_Delete(j);
}
/* la partie est ouverte (id, jeton, nom remplis) : on lance le fil */
static void enligneDemarrer(void) {
    EN_LIGNE = 1; elLocalEcrire();
    EL.nautres = 0; EL.vNtous = 0; EL.tPresence = 1;
    if (!EL.mx) EL.mx = SDL_CreateMutex();
    SDL_AtomicSet(&EL.arret, 0);
    if (!EL.fil) EL.fil = SDL_CreateThread(elFil, "en-ligne", NULL);
    SDL_Log("en ligne : partie « %s » (%s)", EL.nom, NAS.adresse);
}
/* fin de la partie en ligne (retour au titre, fermeture du jeu) : la dernière sauvegarde part avant */
static void enligneQuitter(void) {
    if (!EN_LIGNE) return;
    if (EL.fil) { SDL_AtomicSet(&EL.arret, 1); SDL_WaitThread(EL.fil, NULL); EL.fil = NULL; }
    if (EL.aSauver) {
        size_t n = strlen(EL.aSauver) + 200; char *c = (char *)malloc(n);
        snprintf(c, n, "{\"id\":\"%s\",\"jeton\":\"%s\",\"partie\":%s}", EL.id, EL.jeton, EL.aSauver);
        cJSON_Delete(elDemandeTexte("sauver", c, 6)); free(c); free(EL.aSauver); EL.aSauver = NULL;
    }
    cJSON_Delete(elDemande("quitter", NULL, 1));
    EN_LIGNE = 0; EL.nautres = 0;
}
static void enligneSauver(const char *texte) {
    if (!EN_LIGNE || !EL.mx) return;
    SDL_LockMutex(EL.mx); free(EL.aSauver); EL.aSauver = strdup(texte); SDL_UnlockMutex(EL.mx);
}

/* ---- dans le monde : la présence, et les autres joueurs ---- */
static void enligneMaj(float dt) {
    if (!EN_LIGNE || !EL.mx) return;
    EL.tPresence += dt;
    if (EL.tPresence >= 0.5f) {
        EL.tPresence = 0;
        int t = premierDebout(); if (t < 0) t = 0;
        cJSON *j = cJSON_CreateObject();
        cJSON_AddStringToObject(j, "id", EL.id); cJSON_AddStringToObject(j, "jeton", EL.jeton);
        cJSON_AddStringToObject(j, "carte", C.id); cJSON_AddStringToObject(j, "lieu", C.nom);
        cJSON_AddNumberToObject(j, "x", roundf(M.x * 100) / 100); cJSON_AddNumberToObject(j, "z", roundf(M.z * 100) / 100);
        cJSON_AddNumberToObject(j, "angle", roundf(M.angle * 100) / 100); cJSON_AddNumberToObject(j, "marche", M.vitesse > 0.1f);
        if (P.n && !M.monture && !M.surf) { cJSON_AddStringToObject(j, "suit", ESP[P.equipe[t].esp].id); if (P.equipe[t].brillant) cJSON_AddNumberToObject(j, "brillant", 1); }
        char *s = cJSON_PrintUnformatted(j); cJSON_Delete(j);
        SDL_LockMutex(EL.mx); snprintf(EL.presence, sizeof EL.presence, "%s", s); EL.presenceNeuve = 1; SDL_UnlockMutex(EL.mx);
        free(s);
    }
    SDL_LockMutex(EL.mx);
    EL.vHors = EL.horsLigne;
    if (EL.recuNeuf) {
        EL.recuNeuf = 0;
        ElAutre nv[EL_MAX]; int n = 0;
        for (int i = 0; i < EL.nrecu; i++) {
            ElAutre a; memset(&a, 0, sizeof a); int trouve = 0;
            for (int k = 0; k < EL.nautres; k++) if (!strcmp(EL.autres[k].r.id, EL.recu[i].id)) { a = EL.autres[k]; trouve = 1; break; }
            a.r = EL.recu[i];
            if (!trouve) { a.x = a.r.x; a.z = a.r.z; a.angle = a.r.angle; a.suiv = v3(a.x - sinf(a.angle) * 1.1f, 0, a.z - cosf(a.angle) * 1.1f); a.lect = lecteurNeuf(); }
            nv[n++] = a;
        }
        memcpy(EL.autres, nv, sizeof(ElAutre) * n); EL.nautres = n;
        memcpy(EL.vTous, EL.tous, sizeof EL.tous); EL.vNtous = EL.ntous;
    }
    SDL_UnlockMutex(EL.mx);
    for (int i = 0; i < EL.nautres; i++) {          /* on glisse vers la dernière position reçue */
        ElAutre *a = &EL.autres[i]; float k = clampf(dt * 8, 0, 1);
        float dx = a->r.x - a->x, dz = a->r.z - a->z;
        if (dx * dx + dz * dz > 25) { a->x = a->r.x; a->z = a->r.z; }      /* (un saut : une porte, un voyage) */
        else { a->x += dx * k; a->z += dz * k; }
        float da = atan2f(sinf(a->r.angle - a->angle), cosf(a->r.angle - a->angle)); a->angle += da * k;
        if (a->r.marche || dx * dx + dz * dz > 0.01f) a->marcheT += dt * 9;
        V3 v = v3(a->x - a->suiv.x, 0, a->z - a->suiv.z); float l = vlen(v);       /* son Animone le suit à 1,1 m */
        if (l > 1.1f) { a->suiv.x += v.x / l * (l - 1.1f); a->suiv.z += v.z / l * (l - 1.1f); a->suivAngle = atan2f(v.x, v.z); }
        int e = espIdx(a->r.suit);
        if (e >= 0) {
            const char *an = l > 1.15f ? "marche" : "attente";
            lecteurJouer(&a->lect, &espece(e)->modele, an);
            lecteurAvancer(&a->lect, dt);
        }
    }
}
static unsigned elHash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static void enligneDessiner3D(void) {
    if (!EN_LIGNE) return;
    if (!EL.corpsFaits) {          /* six tenues : chaque joueur a la sienne (selon son nom) */
        static const char *ch[6] = {"#2b1d14", "#d8a24a", "#8a3b1c", "#1d1d2b", "#c96a3c", "#5a3a2a"}, *ha[6] = {"#3c6fb0", "#b04a6a", "#6a4ab0", "#c08a2c", "#2c9a8a", "#8a2c2c"};
        for (int i = 0; i < 6; i++) EL.corps[i] = construirePerso(couleurHex(ch[i]), couleurHex(ha[i]));
        EL.corpsFaits = 1;
    }
    for (int i = 0; i < EL.nautres; i++) {
        ElAutre *a = &EL.autres[i];
        dessinerPerso(&EL.corps[elHash(a->r.nom) % 6], v3(a->x, hauteurSol(a->x, a->z), a->z), a->angle, a->r.marche ? a->marcheT : 0, TEMPS);
        int e = espIdx(a->r.suit); if (e < 0) continue;
        Espece *s = espece(e); float k = 0.62f * s->echelle; V3 p = v3(a->suiv.x, hauteurSol(a->suiv.x, a->suiv.z), a->suiv.z);
        dessinerEspece(s, m4mul(m4trans(p), m4mul(m4rotY(a->suivAngle), m4echelle(v3(k, k, k)))), &a->lect, lodPourDistance(vlen(vsub(p, CAM))), 1, 1, 1, 1);
        dessinerOmbre(p, 0.3f);
    }
}
static void enligneDessiner2D(void) {
    if (!EN_LIGNE) return;
    for (int i = 0; i < EL.nautres; i++) {          /* le nom au-dessus de la tête */
        ElAutre *a = &EL.autres[i]; float x, y;
        if (!versEcran(v3(a->x, hauteurSol(a->x, a->z) + 1.55f, a->z), &x, &y)) continue;
        float w = largeurTexte(a->r.nom, 19 * ECH) + 22 * ECH;
        rectR(x - w / 2, y - 30 * ECH, w, 28 * ECH, 14 * ECH, C4(0x2a2438, .8f));
        texteC(a->r.nom, x, y - 27 * ECH, 19 * ECH, C4(0xffffff, 1));
    }
    if (MN.page || M.nlignes) return;
    char b[80];                                     /* en haut à gauche : en ligne, et combien de joueurs */
    if (EL.vHors) snprintf(b, sizeof b, "NAS injoignable");
    else snprintf(b, sizeof b, "En ligne : %d joueur%s", EL.vNtous + 1, EL.vNtous ? "s" : "");
    float w = largeurTexte(b, 18 * ECH) + 40 * ECH;
    rectR(12 * ECH, 12 * ECH, w, 30 * ECH, 15 * ECH, C4(0x2a2438, .7f));
    disque(28 * ECH, 27 * ECH, 6 * ECH, C4(EL.vHors ? 0xe0533d : 0x4cbf7a, 1));
    texte(b, 40 * ECH, 16 * ECH, 18 * ECH, C4(0xffffff, 1));
}

/* ---- l'écran « Jouer en ligne » (depuis le titre) : la liste des parties du NAS, le code, le nom ---- */
enum { ELU_LISTE, ELU_CODE, ELU_NOM };
static struct {
    int mode, sel, premier, creer;          /* creer : le code est celui d'une nouvelle partie */
    cJSON *parties; char repNom[20];        /* repNom : la partie de cette console (enligne.json), à reprendre sans code */
    char code[5], nom[17]; char msg[120]; float msgT;
    int kr, kc;                             /* la touche choisie (clavier, pavé) */
} ELU;
static int eluLignes(void) { return (ELU.repNom[0] ? 1 : 0) + cJSON_GetArraySize(ELU.parties) + 2; }   /* + Créer, Retour */
static void eluMsg(const char *m) { snprintf(ELU.msg, sizeof ELU.msg, "%s", m ? m : "Le NAS ne répond pas."); ELU.msgT = 3; }
static void enligneEcran(void) {
    memset(&ELU, 0, sizeof ELU);
    char *t = lireDonnee("enligne.json"); cJSON *j = t ? cJSON_Parse(t) : NULL; free(t);
    if (j && jstr(j, "jeton", "")[0]) {
        snprintf(EL.id, sizeof EL.id, "%s", jstr(j, "id", "")); snprintf(EL.jeton, sizeof EL.jeton, "%s", jstr(j, "jeton", ""));
        snprintf(ELU.repNom, sizeof ELU.repNom, "%s", jstr(j, "nom", ""));
    }
    cJSON_Delete(j);
    cJSON *r = elDemande("parties", NULL, 0);
    ELU.parties = cJSON_DetachItemFromObject(r, "parties");
    if (!ELU.parties) { ELU.parties = cJSON_CreateArray(); eluMsg(NAS.adresse[0] ? "Le NAS ne répond pas : jouer en ligne demande le NAS." : "Pas d'adresse de NAS."); }
    cJSON_Delete(r);
    ETAT = E_ENLIGNE;
}
static void continuerMonde(void);    /* ecrans.h */
static void nouvellePartie(void);
static void titreEntrer(void);
/* la partie s'ouvre : celle du NAS si elle a déjà commencé, sinon le choix du premier Animone */
static void eluOuvert(cJSON *r) {
    snprintf(EL.id, sizeof EL.id, "%s", jstr(r, "id", EL.id));
    if (jstr(r, "jeton", "")[0]) snprintf(EL.jeton, sizeof EL.jeton, "%s", jstr(r, "jeton", ""));
    snprintf(EL.nom, sizeof EL.nom, "%s", jstr(r, "nom", "?"));
    cJSON *p = cJSON_GetObjectItem(r, "partie");
    char *t = cJSON_IsObject(p) ? cJSON_PrintUnformatted(p) : NULL;
    enligneDemarrer();
    if (t && chargerTexte(t)) { ecrireDonnee("enligne-sauvegarde.json", t); continuerMonde(); }
    else nouvellePartie();
    free(t);
}
static void eluValiderCode(void) {
    cJSON *c = cJSON_CreateObject(), *r;
    cJSON_AddStringToObject(c, "code", ELU.code);
    if (ELU.creer) { cJSON_AddStringToObject(c, "nom", ELU.nom); r = elDemande("creer", c, 0); }
    else { cJSON_AddStringToObject(c, "id", jstr(cJSON_GetArrayItem(ELU.parties, ELU.sel - (ELU.repNom[0] ? 1 : 0)), "id", "")); r = elDemande("ouvrir", c, 0); }
    if (r && jstr(r, "jeton", "")[0]) eluOuvert(r);
    else { eluMsg(elErreur(r)); ELU.code[0] = 0; }
    cJSON_Delete(r);
}
/* le clavier du nom : 3 lignes de 10 lettres, puis Espace / Effacer / OK */
static const char *ELU_TOUCHES = "ABCDEFGHIJKLMNOPQRSTUVWXYZ-'.!";
static int eluToucheBas(int c) { return c < 3 ? 0 : c < 6 ? 1 : 2; }       /* la ligne du bas : 3 grosses touches */
static void eluClavierZone(int r, int c, float *x, float *y, float *w, float *h) {
    float kw = 78 * ECH, kh = 62 * ECH, x0 = ECR_L / 2 - 5 * kw, y0 = ECR_H * 0.36f;
    *y = y0 + r * (kh + 8 * ECH); *h = kh;
    if (r < 3) { *x = x0 + c * kw; *w = kw - 8 * ECH; return; }
    int b = eluToucheBas(c); float bw[3] = {3, 3, 4}, bx[3] = {0, 3, 6};
    *x = x0 + bx[b] * kw; *w = bw[b] * kw - 8 * ECH;
}
static void eluPaveZone(int r, int c, float *x, float *y, float *w, float *h) {
    float kw = 110 * ECH, kh = 66 * ECH;
    *x = ECR_L / 2 - 1.5f * kw + c * kw; *y = ECR_H * 0.38f + r * (kh + 8 * ECH); *w = kw - 10 * ECH; *h = kh;
}
static void enligneEcranMaj(float dt) {
    if (ELU.msgT > 0) ELU.msgT -= dt;
    if (ELU.mode == ELU_LISTE) {
        int n = eluLignes();
        if (IN.haut) ELU.sel = (ELU.sel + n - 1) % n;
        if (IN.bas) ELU.sel = (ELU.sel + 1) % n;
        float w = 560 * ECH, x = ECR_L / 2 - w / 2, y0 = ECR_H * 0.24f;
        if (ELU.sel < ELU.premier) ELU.premier = ELU.sel;
        if (ELU.sel >= ELU.premier + 7) ELU.premier = ELU.sel - 6;
        for (int k = 0; k < 7 && ELU.premier + k < n; k++) if (touche(x, y0 + k * 62 * ECH, w, 54 * ECH)) { ELU.sel = ELU.premier + k; IN.a = 1; }
        if (IN.b || (IN.a && ELU.sel == n - 1)) { cJSON_Delete(ELU.parties); ELU.parties = NULL; titreEntrer(); return; }
        if (!IN.a) return;
        if (ELU.repNom[0] && ELU.sel == 0) {           /* reprendre la partie de cette console */
            cJSON *r = elDemande("reprendre", NULL, 1);
            if (r && cJSON_GetObjectItem(r, "nom")) eluOuvert(r); else eluMsg(elErreur(r));
            cJSON_Delete(r); return;
        }
        if (ELU.sel == n - 2) { ELU.mode = ELU_NOM; ELU.nom[0] = 0; ELU.kr = ELU.kc = 0; ELU.creer = 1; return; }
        ELU.mode = ELU_CODE; ELU.code[0] = 0; ELU.kr = ELU.kc = 0; ELU.creer = 0;
        return;
    }
    if (ELU.mode == ELU_NOM) {
        if (IN.gauche) ELU.kc = ELU.kr < 3 ? (ELU.kc + 9) % 10 : (int[]){6, 6, 6, 0, 0, 0, 3, 3, 3, 3}[ELU.kc];
        if (IN.droite) ELU.kc = ELU.kr < 3 ? (ELU.kc + 1) % 10 : (int[]){3, 3, 3, 6, 6, 6, 0, 0, 0, 0}[ELU.kc];
        if (IN.haut) ELU.kr = (ELU.kr + 3) % 4;
        if (IN.bas) ELU.kr = (ELU.kr + 1) % 4;
        for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
            if (r == 3 && c != 0 && c != 3 && c != 6) continue;
            float x, y, w, h; eluClavierZone(r, c, &x, &y, &w, &h);
            if (touche(x, y, w, h)) { ELU.kr = r; ELU.kc = c; IN.a = 1; }
        }
        if (IN.b) { ELU.mode = ELU_LISTE; return; }
        if (!IN.a) return;
        int l = (int)strlen(ELU.nom);
        if (ELU.kr < 3) {
            if (l < 12) { char ch = ELU_TOUCHES[ELU.kr * 10 + ELU.kc]; if (l && ch >= 'A' && ch <= 'Z' && ELU.nom[l - 1] != ' ' && ELU.nom[l - 1] != '-') ch += 32; ELU.nom[l] = ch; ELU.nom[l + 1] = 0; }
        } else switch (eluToucheBas(ELU.kc)) {
            case 0: if (l && l < 12 && ELU.nom[l - 1] != ' ') { ELU.nom[l] = ' '; ELU.nom[l + 1] = 0; } break;
            case 1: if (l) ELU.nom[l - 1] = 0; break;
            default:
                while (l && ELU.nom[l - 1] == ' ') ELU.nom[--l] = 0;
                if (!l) { eluMsg("Choisis un nom."); break; }
                ELU.mode = ELU_CODE; ELU.code[0] = 0; ELU.kr = ELU.kc = 0;
        }
        return;
    }
    /* le code : 1 à 9, Effacer, 0, OK */
    if (IN.gauche) ELU.kc = (ELU.kc + 2) % 3;
    if (IN.droite) ELU.kc = (ELU.kc + 1) % 3;
    if (IN.haut) ELU.kr = (ELU.kr + 3) % 4;
    if (IN.bas) ELU.kr = (ELU.kr + 1) % 4;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) { float x, y, w, h; eluPaveZone(r, c, &x, &y, &w, &h); if (touche(x, y, w, h)) { ELU.kr = r; ELU.kc = c; IN.a = 1; } }
    if (IN.b) { ELU.mode = ELU.creer ? ELU_NOM : ELU_LISTE; return; }
    if (!IN.a) return;
    int l = (int)strlen(ELU.code), k = ELU.kr * 3 + ELU.kc;
    if (k < 9 || k == 10) { if (l < 4) { ELU.code[l] = k == 10 ? '0' : (char)('1' + k); ELU.code[l + 1] = 0; } if (l + 1 == 4) { ELU.kr = 3; ELU.kc = 2; } }
    else if (k == 9) { if (l) ELU.code[l - 1] = 0; }
    else if (l == 4) eluValiderCode();
    else eluMsg("Le code a 4 chiffres.");
}
static void enligneEcranDessiner2D(void) {
    rect(0, 0, ECR_L, ECR_H, C4(0x000000, .3f));
    char b[160];
    if (ELU.mode == ELU_LISTE) {
        texteC("Jouer en ligne", ECR_L / 2, ECR_H * 0.08f, 40 * ECH, C4(0xffffff, 1));
        texteC("Les parties du NAS : choisis la tienne, ou crées-en une", ECR_L / 2, ECR_H * 0.08f + 52 * ECH, 21 * ECH, C4(0xffffff, .9f));
        int n = eluLignes(); float w = 560 * ECH, x = ECR_L / 2 - w / 2, y0 = ECR_H * 0.24f;
        for (int k = 0; k < 7 && ELU.premier + k < n; k++) {
            int i = ELU.premier + k; float y = y0 + k * 62 * ECH; const char *g = "", *d = "";
            if (ELU.repNom[0] && i == 0) { snprintf(b, sizeof b, "Reprendre : %s", ELU.repNom); g = b; d = "sans code"; }
            else if (i == n - 2) g = "Créer une partie";
            else if (i == n - 1) g = "Retour";
            else {
                cJSON *p = cJSON_GetArrayItem(ELU.parties, i - (ELU.repNom[0] ? 1 : 0)); int e = espIdx(jstr(p, "animone", ""));
                g = jstr(p, "nom", "?");
                if (e >= 0) snprintf(b, sizeof b, "%s  niv. %d", ESP[e].nom, (int)jnum(p, "niveau", 0)); else snprintf(b, sizeof b, "pas encore commencée");
                d = b;
            }
            if (i == ELU.sel) rectR(x - 4 * ECH, y - 4 * ECH, w + 8 * ECH, 62 * ECH, 20 * ECH, C4(0xe8642c, 1));
            rectR(x, y, w, 54 * ECH, 16 * ECH, C4(0xfffaf0, 1));
            texte(g, x + 24 * ECH, y + 13 * ECH, 26 * ECH, C4(0x2b2236, 1));
            if (*d) texte(d, x + w - 24 * ECH - largeurTexte(d, 19 * ECH), y + 18 * ECH, 19 * ECH, C4(0x6d6077, 1));
        }
        texteC("A : choisir    B : retour", ECR_L / 2, ECR_H - 44 * ECH, 20 * ECH, C4(0xffffff, .9f));
    } else if (ELU.mode == ELU_NOM) {
        texteC("Le nom de ta partie", ECR_L / 2, ECR_H * 0.08f, 38 * ECH, C4(0xffffff, 1));
        float w = 460 * ECH, x = ECR_L / 2 - w / 2, y = ECR_H * 0.2f;
        rectR(x, y, w, 64 * ECH, 18 * ECH, C4(0xfffaf0, 1));
        snprintf(b, sizeof b, "%s%s", ELU.nom, fmodf(TEMPS, 1) < .6f ? "_" : "");
        texteC(b, ECR_L / 2, y + 14 * ECH, 30 * ECH, C4(0x2b2236, 1));
        for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
            if (r == 3 && c != 0 && c != 3 && c != 6) continue;
            float kx, ky, kw, kh; eluClavierZone(r, c, &kx, &ky, &kw, &kh);
            int sel = ELU.kr == r && (r < 3 ? ELU.kc == c : eluToucheBas(ELU.kc) == eluToucheBas(c));
            if (sel) rectR(kx - 3 * ECH, ky - 3 * ECH, kw + 6 * ECH, kh + 6 * ECH, 14 * ECH, C4(0xe8642c, 1));
            rectR(kx, ky, kw, kh, 12 * ECH, C4(r == 3 && c == 6 ? 0xd6f0c8 : 0xfffaf0, 1));
            if (r < 3) { char t[2] = {ELU_TOUCHES[r * 10 + c], 0}; texteC(t, kx + kw / 2, ky + 14 * ECH, 28 * ECH, C4(0x2b2236, 1)); }
            else texteC(c == 0 ? "Espace" : c == 3 ? "Effacer" : "OK", kx + kw / 2, ky + 16 * ECH, 24 * ECH, C4(0x2b2236, 1));
        }
        texteC("A : écrire    B : retour", ECR_L / 2, ECR_H - 44 * ECH, 20 * ECH, C4(0xffffff, .9f));
    } else {
        if (ELU.creer) snprintf(b, sizeof b, "Choisis un code pour « %s »", ELU.nom);
        else snprintf(b, sizeof b, "Le code de « %s »", jstr(cJSON_GetArrayItem(ELU.parties, ELU.sel - (ELU.repNom[0] ? 1 : 0)), "nom", "?"));
        texteC(b, ECR_L / 2, ECR_H * 0.08f, 36 * ECH, C4(0xffffff, 1));
        if (ELU.creer) texteC("4 chiffres, à retenir : ils ouvrent ta partie sur une autre console", ECR_L / 2, ECR_H * 0.08f + 48 * ECH, 20 * ECH, C4(0xffffff, .9f));
        int l = (int)strlen(ELU.code);
        for (int i = 0; i < 4; i++) {
            float cx = ECR_L / 2 + (i - 1.5f) * 70 * ECH, cy = ECR_H * 0.27f;
            rectR(cx - 28 * ECH, cy - 30 * ECH, 56 * ECH, 60 * ECH, 14 * ECH, C4(0xfffaf0, 1));
            if (i < l) disque(cx, cy, 11 * ECH, C4(0x2b2236, 1));
        }
        for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) {
            float kx, ky, kw, kh; eluPaveZone(r, c, &kx, &ky, &kw, &kh); int k = r * 3 + c;
            if (ELU.kr == r && ELU.kc == c) rectR(kx - 3 * ECH, ky - 3 * ECH, kw + 6 * ECH, kh + 6 * ECH, 14 * ECH, C4(0xe8642c, 1));
            rectR(kx, ky, kw, kh, 12 * ECH, C4(k == 11 ? 0xd6f0c8 : 0xfffaf0, 1));
            char t[12]; if (k < 9) snprintf(t, sizeof t, "%d", k + 1); else snprintf(t, sizeof t, "%s", k == 9 ? "Effacer" : k == 10 ? "0" : "OK");
            texteC(t, kx + kw / 2, ky + (k == 9 || k == 11 ? 18 : 12) * ECH, (k == 9 || k == 11 ? 24 : 32) * ECH, C4(0x2b2236, 1));
        }
        texteC("A : taper    B : retour", ECR_L / 2, ECR_H - 44 * ECH, 20 * ECH, C4(0xffffff, .9f));
    }
    if (ELU.msgT > 0) {
        float a = clampf(ELU.msgT, 0, 1), w = largeurTexte(ELU.msg, 22 * ECH) + 50 * ECH;
        rectR(ECR_L / 2 - w / 2, ECR_H - 110 * ECH, w, 42 * ECH, 21 * ECH, C4(0x8a2c2c, .9f * a));
        texteC(ELU.msg, ECR_L / 2, ECR_H - 102 * ECH, 22 * ECH, C4(0xffffff, a));
    }
}
