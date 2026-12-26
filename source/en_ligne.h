/* en_ligne.h — jouer en ligne (zone 1, étape 3) : la partie vit sur le NAS (serveur/serveur3d.py, /api/jeu/…), à part de
   celle d'Animone 2D. Comme Animone 2D : une partie = un nom + un code à 4 chiffres ; on voit les autres joueurs qui sont
   sur la même carte (et l'Animone qui les suit), et « Qui joue ? » dit où est chacun.
   Le réseau tourne dans un fil à part (SDL_CreateThread) : la présence part deux fois par seconde et les sauvegardes
   partent dès qu'elles sont faites, sans jamais bloquer l'image. Copie locale : enligne.json (id, jeton, nom) pour reprendre
   sans retaper le code, et « envoyees » : la date de la dernière sauvegarde que le NAS a bien reçue, pour chaque partie ;
   enligne-<id>.json : la dernière sauvegarde. Si le NAS ne répond pas, l'écran titre (titre.h) propose de continuer sur cette copie ;
   quand il revient, elle est plus récente que ce qu'il a reçu : on demande laquelle garder (eluOuvert, CONF). */
#pragma once

#define EL_MAX 8          /* autres joueurs vus sur la carte */
#define EL_TOUS 24        /* lignes de « Qui joue ? » */
typedef struct { char id[12], nom[20], suit[32], titre[40], look[600]; float x, z, angle; int marche, brillant, monture, tc, geste; char va[24], selle[24]; } ElRecu;   /* look : son apparence (apparence.h) ; monture : 1 à dos d'Animone, 2 sur l'eau, 3 dans la barque */
static int transportsAutre(int i, PersoM *pm);      /* un autre joueur que quelque chose porte (transports.h) */
static int transportsPaysage(void);
typedef struct {
    ElRecu r; float x, z, angle, marcheT, vu; int ok, gesteVu;
    V3 suiv; float suivAngle; Lecteur lect;
} ElAutre;
static struct {
    char id[12], jeton[48], nom[20];
    SDL_Thread *fil; SDL_mutex *mx; SDL_atomic_t arret;
    double envoyee;                                              /* la date de la dernière sauvegarde reçue par le NAS */
    char *aSauver; char presence[1400]; int presenceNeuve;       /* à envoyer (sous mx) */
    ElRecu recu[EL_MAX]; int nrecu, recuNeuf;                    /* reçu (sous mx) */
    char tous[EL_TOUS][2][44]; int ntous;                        /* « Qui joue ? » : nom, lieu (sous mx) */
    char tousId[EL_TOUS][12]; int tousIci[EL_TOUS], tousRj[EL_TOUS];   /* son id, sur ma carte, on peut le rejoindre (multi.h) */
    char multi[400]; int multiN;                                 /* les réglages « Jouer ensemble » reçus avec la présence (multi.h) */
    char temps[160]; int tempsN;                                 /* l'heure du jeu et la météo partout (carte.h : tempsLire) */
    int horsLigne, envois, reponses;                             /* (sous mx) */
    ElAutre autres[EL_MAX]; int nautres;                         /* ce qu'on dessine (fil du jeu) */
    char vTous[EL_TOUS][2][44]; int vNtous, vHors;
    char vTousId[EL_TOUS][12]; int vTousIci[EL_TOUS], vTousRj[EL_TOUS];
    float tPresence;
    Mesh corps[6]; int corpsFaits;
    /* entre joueurs (sous mx) : une invitation reçue, un refus, une rencontre (combat, échange) qui commence */
    struct { char id[12], nom[20], contre[40]; int genre; } defi; char refus[20]; struct { char id[12], nom[20]; int genre, role; } renc;
    /* une demande qui part dans le fil (combat, échange : on demande souvent, sans bloquer l'image) */
    char reqQuoi[20], repQuoi[20]; char *reqCorps; char *rep; int repPret, reqEnCours;
    /* le monde vivant (vivant.h) : ce que le NAS en dit avec la présence, et le courrier (le texte JSON, sous mx) */
    char *vivTxt, *courTxt; int vivN, courN;
    char *feteTxt; int feteN;                                    /* l'événement en ligne du jour (evenements3d.h), sous mx */
} EL;
enum { G_COMBAT, G_ECHANGE, G_COOP, G_DUEL, G_TROC_CARTES };   /* G_COOP : à deux contre un dresseur ; G_DUEL, G_TROC_CARTES : le Duel d'Animones (cartes.h) */
static const char *G_NOMS[5] = {"combat", "echange", "coop", "cartes", "echange-cartes"};
static int genreLire(const char *g) { for (int i = 0; i < 5; i++) if (!strcmp(g, G_NOMS[i])) return i; return G_COMBAT; }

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
/* une demande sans attendre : 0 si une autre est déjà en route ; la réponse arrive par elRecu() */
static int elEnvoyer(const char *quoi, cJSON *corps) {
    if (!EL.mx || EL.reqEnCours) { cJSON_Delete(corps); return 0; }
    cJSON_AddStringToObject(corps, "id", EL.id); cJSON_AddStringToObject(corps, "jeton", EL.jeton);
    char *t = cJSON_PrintUnformatted(corps); cJSON_Delete(corps);
    SDL_LockMutex(EL.mx); snprintf(EL.reqQuoi, sizeof EL.reqQuoi, "%s", quoi); free(EL.reqCorps); EL.reqCorps = t; EL.reqEnCours = 1; EL.repPret = 0; SDL_UnlockMutex(EL.mx);
    return 1;
}
/* la réponse de la demande quoi (à libérer), NULL si elle n'est pas encore là ; un NAS muet donne {"erreur": …}.
   (La réponse d'une autre demande, restée en route, est jetée.) */
static cJSON *elRecu(const char *quoi) {
    cJSON *r = NULL;
    if (!EL.mx) return NULL;
    SDL_LockMutex(EL.mx);
    if (EL.repPret && strcmp(EL.repQuoi, quoi)) { free(EL.rep); EL.rep = NULL; EL.repPret = 0; EL.reqEnCours = 0; }
    else if (EL.repPret) {
        r = EL.rep ? cJSON_Parse(EL.rep) : NULL; free(EL.rep); EL.rep = NULL; EL.repPret = 0; EL.reqEnCours = 0;
        if (!r) { r = cJSON_CreateObject(); cJSON_AddStringToObject(r, "erreur", "Le NAS ne répond pas."); }
    }
    SDL_UnlockMutex(EL.mx);
    return r;
}
static const char *elErreur(cJSON *r) { return r ? cJSON_GetStringValue(cJSON_GetObjectItem(r, "erreur")) : "Le NAS ne répond pas."; }

static void elLocalEcrire(void) {
    char *av = lireDonnee("enligne.json"); cJSON *a = av ? cJSON_Parse(av) : NULL, *j = cJSON_CreateObject(), *e = a ? cJSON_DetachItemFromObject(a, "envoyees") : NULL; free(av); cJSON_Delete(a);
    cJSON_AddStringToObject(j, "id", EL.id); cJSON_AddStringToObject(j, "jeton", EL.jeton); cJSON_AddStringToObject(j, "nom", EL.nom);
    if (!cJSON_IsObject(e)) { cJSON_Delete(e); e = cJSON_CreateObject(); }
    cJSON_DeleteItemFromObject(e, EL.id); cJSON_AddNumberToObject(e, EL.id, EL.envoyee); cJSON_AddItemToObject(j, "envoyees", e);
    char *t = cJSON_Print(j); ecrireDonnee("enligne.json", t); free(t); cJSON_Delete(j);
}
/* la copie d'une partie en ligne sur cette console (à libérer), NULL s'il n'y en a pas */
static void elCopieNom(char *b, size_t n, const char *id) { snprintf(b, n, "enligne-%.12s.json", id); }
static char *elCopieLire(const char *id) {
    char f[64]; elCopieNom(f, sizeof f, id); char *t = lireDonnee(f); if (t) return t;
    char *l = lireDonnee("enligne.json"); cJSON *j = l ? cJSON_Parse(l) : NULL; free(l);      /* (avant : une seule copie, pour la dernière partie ouverte) */
    if (!strcmp(jstr(j, "id", ""), id)) t = lireDonnee("enligne-sauvegarde.json");
    cJSON_Delete(j); return t;
}

/* ---- le fil réseau ---- */
static int elFil(void *u) {
    (void)u;
    while (!SDL_AtomicGet(&EL.arret)) {
        char *sv = NULL, pr[sizeof EL.presence]; pr[0] = 0;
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
            if (ok) { EL.envoyee = partieDate(sv); elLocalEcrire(); }
            SDL_LockMutex(EL.mx);
            if (!ok && !EL.aSauver) EL.aSauver = sv; else free(sv);      /* ratée : on la renverra (si rien de plus neuf) */
            EL.horsLigne = !ok;
            SDL_UnlockMutex(EL.mx);
            if (!ok) SDL_Delay(1500);
        }
        char quoi[20], *rq = NULL;
        SDL_LockMutex(EL.mx); if (EL.reqCorps) { rq = EL.reqCorps; EL.reqCorps = NULL; memcpy(quoi, EL.reqQuoi, sizeof quoi); } SDL_UnlockMutex(EL.mx);
        if (rq) {
            if (!NAS.adresse[0]) nasAdresse();
            char url[400]; snprintf(url, sizeof url, "%s/api/jeu/%s", NAS.adresse, quoi);
            unsigned char *r = httpRequete(url, rq, NULL, 8); free(rq);
            SDL_LockMutex(EL.mx); free(EL.rep); EL.rep = (char *)r; EL.repPret = 1; memcpy(EL.repQuoi, quoi, sizeof quoi); SDL_UnlockMutex(EL.mx);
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
                    e->marche = (int)jnum(o, "marche", 0); e->geste = (int)jnum(o, "geste", 0); e->brillant = (int)jnum(o, "brillant", 0); e->tc = (int)jnum(o, "tc", 0) & 0xffffff; snprintf(e->va, sizeof e->va, "%s", jstr(o, "va", "")); snprintf(e->titre, sizeof e->titre, "%s", jstr(o, "titre", "")); snprintf(e->look, sizeof e->look, "%s", jstr(o, "look", "")); e->monture = (int)jnum(o, "monture", 0); snprintf(e->selle, sizeof e->selle, "%s", jstr(o, "selle", ""));
                }
                cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "tous")) if (EL.ntous < EL_TOUS) {
                    snprintf(EL.tous[EL.ntous][0], 44, "%s", jstr(o, "nom", "?")); snprintf(EL.tous[EL.ntous][1], 44, "%s", jstr(o, "lieu", ""));
                    snprintf(EL.tousId[EL.ntous], 12, "%s", jstr(o, "id", "")); EL.tousIci[EL.ntous] = (int)jnum(o, "ici", 0); EL.tousRj[EL.ntous] = (int)jnum(o, "rj", 0); EL.ntous++;
                }
                { cJSON *tp = cJSON_GetObjectItem(r, "temps"); char *t = tp ? cJSON_PrintUnformatted(tp) : NULL;     /* le temps du jeu (admin → Temps et météo) */
                  if (t && strlen(t) < sizeof EL.temps) { snprintf(EL.temps, sizeof EL.temps, "%s", t); EL.tempsN++; } free(t); }
                { cJSON *mu = cJSON_GetObjectItem(r, "multi"); char *t = mu ? cJSON_PrintUnformatted(mu) : NULL;     /* jouer ensemble (multi.h) */
                  if (t && strcmp(t, EL.multi)) { snprintf(EL.multi, sizeof EL.multi, "%s", t); EL.multiN++; } free(t); }
                cJSON *df = cJSON_GetObjectItem(r, "defi"), *rc = cJSON_GetObjectItem(r, "rencontre");
                if (df) { snprintf(EL.defi.id, sizeof EL.defi.id, "%s", jstr(df, "id", "")); snprintf(EL.defi.nom, sizeof EL.defi.nom, "%s", jstr(df, "nom", "?"));
                          EL.defi.genre = genreLire(jstr(df, "genre", ""));
                          snprintf(EL.defi.contre, sizeof EL.defi.contre, "%s", jstr(df, "contre", "")); }
                else EL.defi.id[0] = 0;
                if (cJSON_GetObjectItem(r, "refus")) snprintf(EL.refus, sizeof EL.refus, "%s", jstr(r, "refus", "?"));
                { cJSON *v = cJSON_GetObjectItem(r, "vivant"), *co = cJSON_GetObjectItem(r, "courrier");     /* le monde vivant (vivant.h) */
                  char *t = v ? cJSON_PrintUnformatted(v) : NULL; if (t && (!EL.vivTxt || strcmp(t, EL.vivTxt))) { free(EL.vivTxt); EL.vivTxt = t; EL.vivN++; } else free(t);
                  t = co ? cJSON_PrintUnformatted(co) : strdup("[]"); if (t && (!EL.courTxt || strcmp(t, EL.courTxt))) { free(EL.courTxt); EL.courTxt = t; EL.courN++; } else free(t); }
                { cJSON *fe = cJSON_GetObjectItem(r, "fete"); char *t = fe ? cJSON_PrintUnformatted(fe) : NULL;     /* l'événement en ligne (evenements3d.h) */
                  if (t && (!EL.feteTxt || strcmp(t, EL.feteTxt))) { free(EL.feteTxt); EL.feteTxt = t; EL.feteN++; } else free(t); }
                if (rc) { snprintf(EL.renc.id, sizeof EL.renc.id, "%s", jstr(rc, "id", "")); snprintf(EL.renc.nom, sizeof EL.renc.nom, "%s", jstr(rc, "nom", "?"));
                          EL.renc.genre = genreLire(jstr(rc, "genre", "")); EL.renc.role = (int)jnum(rc, "role", 1); }
                else EL.renc.id[0] = 0;
            } else EL.horsLigne = 1;
            SDL_UnlockMutex(EL.mx);
            cJSON_Delete(r);
        }
        SDL_Delay(60);
    }
    return 0;
}

/* la partie est ouverte (id, jeton, nom remplis) : on lance le fil */
static void enligneDemarrer(void) {
    EN_LIGNE = 1; elLocalEcrire(); elCopieNom(PARTIE_FICHIER, sizeof PARTIE_FICHIER, EL.id);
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
        cJSON *r = elDemandeTexte("sauver", c, 6); free(c);
        if (r && cJSON_GetObjectItem(r, "ok")) { EL.envoyee = partieDate(EL.aSauver); elLocalEcrire(); }      /* sinon la copie reste « pas encore envoyée » */
        cJSON_Delete(r); free(EL.aSauver); EL.aSauver = NULL;
    }
    cJSON_Delete(elDemande("quitter", NULL, 1));
    EN_LIGNE = 0; EL.nautres = 0; EL.reqEnCours = 0; EL.repPret = 0; free(EL.reqCorps); EL.reqCorps = NULL; free(EL.rep); EL.rep = NULL;
    EL.defi.id[0] = EL.renc.id[0] = EL.refus[0] = 0;
}
static void enligneSauver(const char *texte) {
    if (!EN_LIGNE || !EL.mx) return;
    SDL_LockMutex(EL.mx); free(EL.aSauver); EL.aSauver = strdup(texte); SDL_UnlockMutex(EL.mx);
}

/* ---- dans le monde : la présence, et les autres joueurs ---- */
static void rencontreVue(void);   /* plus bas */
static void domaineOu(char *b, size_t n);      /* domaine.h : où je suis, pour les autres */
static void enligneMaj(float dt) {
    if (!EN_LIGNE || !EL.mx) return;
    EL.tPresence += dt;
    if (EL.tPresence >= 0.5f) {
        EL.tPresence = 0;
        int t = premierDebout(); if (t < 0) t = 0;
        cJSON *j = cJSON_CreateObject();
        cJSON_AddStringToObject(j, "id", EL.id); cJSON_AddStringToObject(j, "jeton", EL.jeton);
        { char ou[60]; domaineOu(ou, sizeof ou); cJSON_AddStringToObject(j, "carte", ou); }
        cJSON_AddStringToObject(j, "lieu", C.nom);
        cJSON_AddNumberToObject(j, "x", roundf(M.x * 100) / 100); cJSON_AddNumberToObject(j, "z", roundf(M.z * 100) / 100);
        cJSON_AddNumberToObject(j, "angle", roundf(M.angle * 100) / 100); cJSON_AddNumberToObject(j, "marche", M.vitesse > 0.1f);
        if (JOUEUR.geste > 0 && M.vitesse < .1f) cJSON_AddNumberToObject(j, "geste", JOUEUR.geste);      /* le geste en cours (gestes.h) : les autres le voient */
        if (P.titre[0]) cJSON_AddStringToObject(j, "titre", P.titre);         /* le titre porté (progression.h) */
        { Look r; char lk[600]; lookResolu(&P.look, &r); lookTexte(&r, lk, sizeof lk); cJSON_AddStringToObject(j, "look", lk); }   /* mon apparence (apparence.h) */
        if (M.surf || M.monture) cJSON_AddNumberToObject(j, "monture", P.barque.dedans ? 3 : M.surf ? 2 : 1);
        if (M.monture && P.selle[0]) cJSON_AddStringToObject(j, "selle", P.selle);
        if ((M.monture || (M.surf && !P.barque.dedans)) && M.montureQui >= 0 && M.montureQui < P.n) t = M.montureQui;      /* celui qui le porte */
        if (P.n) { cJSON_AddStringToObject(j, "suit", ESP[P.equipe[t].esp].id); if (P.equipe[t].brillant) cJSON_AddNumberToObject(j, "brillant", 1);
            if (P.equipe[t].teinte) cJSON_AddNumberToObject(j, "tc", P.equipe[t].teinte);
            if (varianteDeNum(P.equipe[t].variante)) cJSON_AddStringToObject(j, "va", varianteDeNum(P.equipe[t].variante)->id); }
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
        memcpy(EL.vTousId, EL.tousId, sizeof EL.tousId); memcpy(EL.vTousIci, EL.tousIci, sizeof EL.tousIci); memcpy(EL.vTousRj, EL.tousRj, sizeof EL.tousRj);
    }
    SDL_UnlockMutex(EL.mx);
    rencontreVue();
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
            const char *an = a->r.monture == 3 ? "attente" : (a->r.monture ? a->r.marche : l > 1.15f) ? "marche" : "attente";
            lecteurJouer(&a->lect, &espece(e)->modele, an);
            lecteurAvancer(&a->lect, dt);
        }
    }
}
static unsigned elHash(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
/* le personnage d'un joueur en ligne : à lui seul (deux joueurs habillés pareil ne font pas les mêmes gestes) */
static PersoM *joueurEnLigne(const ElRecu *r) { char k[620]; if (!r->look[0]) return NULL; snprintf(k, sizeof k, "%s|%s", r->id, r->look); return apMaillageDe(k); }
static void enligneDessiner3D(void) {
    if (!EN_LIGNE || transportsPaysage()) return;
    if (!EL.corpsFaits) {          /* six tenues : chaque joueur a la sienne (selon son nom) */
        static const char *ch[6] = {"#2b1d14", "#d8a24a", "#8a3b1c", "#1d1d2b", "#c96a3c", "#5a3a2a"}, *ha[6] = {"#3c6fb0", "#b04a6a", "#6a4ab0", "#c08a2c", "#2c9a8a", "#8a2c2c"};
        for (int i = 0; i < 6; i++) EL.corps[i] = construirePerso(couleurHex(ch[i]), couleurHex(ha[i]));
        EL.corpsFaits = 1;
    }
    for (int i = 0; i < EL.nautres; i++) {
        ElAutre *a = &EL.autres[i];
        if (a->r.monture && transportsAutre(i, joueurEnLigne(&a->r))) continue;
        { PersoM *pm; V3 ap = v3(a->x, hauteurSol(a->x, a->z), a->z); float am = a->r.marche ? a->marcheT : 0;
          if ((pm = joueurEnLigne(&a->r))) {      /* avec son apparence (apparence.h), et son geste */
              int g = a->r.marche || a->r.geste < 0 || a->r.geste >= GE_NB ? 0 : a->r.geste; if (g != a->gesteVu) { persoGeste(pm, g, 0); a->gesteVu = g; }
              dessinerPersoM(pm, ap, a->angle, am, TEMPS); peCanne(pm, a->angle); jardinOutil(pm, a->angle); }
          else dessinerPerso(&EL.corps[elHash(a->r.nom) % 6], ap, a->angle, am, TEMPS); }
        int e = espIdx(a->r.suit); if (e < 0) continue;
        Espece *s = espece(e); float k = 0.62f * s->echelle; V3 p = v3(a->suiv.x, hauteurSol(a->suiv.x, a->suiv.z), a->suiv.z);
        Mon sm; memset(&sm, 0, sizeof sm); sm.brillant = a->r.brillant; sm.teinte = a->r.tc; sm.variante = varianteIdx(a->r.va);
        dessinerMon(&sm, s, m4mul(m4trans(p), m4mul(m4rotY(a->suivAngle), m4echelle(v3(k, k, k)))), &a->lect, lodPourDistance(vlen(vsub(p, CAM))), 1, 1, 1, 1);
        dessinerOmbre(p, 0.3f);
    }
}
static void enligneDessiner2D(void) {
    if (!EN_LIGNE || transportsPaysage()) return;
    for (int i = 0; i < EL.nautres; i++) {          /* le nom au-dessus de la tête */
        ElAutre *a = &EL.autres[i]; float x, y;
        if (!versEcran(v3(a->x, hauteurSol(a->x, a->z) + (a->r.monture == 1 || a->r.monture == 2 ? 2.2f : 1.55f), a->z), &x, &y)) continue;
        float w = largeurTexte(a->r.nom, 19 * ECH) + 22 * ECH;
        rectR(x - w / 2, y - 30 * ECH, w, 28 * ECH, 14 * ECH, C4(0x2a2438, .8f));
        texteC(a->r.nom, x, y - 27 * ECH, 19 * ECH, C4(0xffffff, 1));
        if (a->r.titre[0]) { float tw = largeurTexte(a->r.titre, 15 * ECH) + 18 * ECH;          /* son titre, au-dessus du nom */
            rectR(x - tw / 2, y - 56 * ECH, tw, 24 * ECH, 12 * ECH, C4(0xffe9a8, .95f)); texteC(a->r.titre, x, y - 53 * ECH, 15 * ECH, C4(0x7a4a10, 1)); }
    }
    if (MN.page || M.nlignes) return;
    char b[80];                                     /* à gauche : en ligne, et combien de joueurs */
    if (EL.vHors) snprintf(b, sizeof b, "NAS injoignable");
    else snprintf(b, sizeof b, "En ligne : %d joueur%s", EL.vNtous + 1, EL.vNtous ? "s" : "");
    float w = largeurTexte(b, 18 * ECH) + 40 * ECH, y = (heureMeteoVisible() ? 64 : 12) * ECH;      /* sous l'heure et la météo (monde.h) */
    rectR(12 * ECH, y, w, 30 * ECH, 15 * ECH, C4(0x2a2438, .7f));
    disque(28 * ECH, y + 15 * ECH, 6 * ECH, C4(EL.vHors ? 0xe0533d : 0x4cbf7a, 1));
    texte(b, 40 * ECH, y + 4 * ECH, 18 * ECH, C4(0xffffff, 1));
}

/* ---- ouvrir une partie en ligne depuis l'écran titre (titre.h) : le nom (nouvelle partie), le code ---- */
enum { ELU_CODE, ELU_NOM };
enum { ELB_ENLIGNE, ELB_ICI, ELB_NOM, ELB_ENVOI };      /* le nom sert à : une partie en ligne, une nouvelle partie de cet appareil, la renommer, l'envoyer sur le serveur */
static struct {
    int mode, creer;                        /* creer : le code est celui d'une nouvelle partie */
    int but, fichier;                       /* ELB_* ; la partie de cet appareil (son numéro) */
    char id[12], titre[24];                 /* la partie à ouvrir avec son code */
    char code[5], nom[17]; char msg[160]; float msgT;
    int kr, kc;                             /* la touche choisie (clavier, pavé) */
} ELU;
static void eluMsg(const char *m) { snprintf(ELU.msg, sizeof ELU.msg, "%s", m ? m : "Le serveur ne répond pas."); ELU.msgT = 3; }
static void continuerMonde(void);    /* ecrans.h */
static void nouvellePartie(void);
static void titreConflit(void); static void titreRetour(void); static void titreNomFini(void);
static void localFichier(char *b, size_t n, int k);      /* titre.h */
/* deux versions de la même partie : celle du NAS et celle de cette console, jouée sans lui */
static struct { char *nas, *ici; } CONF;
static void confVider(void) { free(CONF.nas); free(CONF.ici); CONF.nas = CONF.ici = NULL; }
/* on joue : t = la sauvegarde à reprendre ; envoyer : elle n'est pas encore sur le NAS */
static void eluJouer(const char *t, int envoyer) {
    enligneDemarrer();
    if (chargerTexte(t)) { ecrireDonnee(PARTIE_FICHIER, t); continuerMonde(); if (envoyer) sauvegarder(); }
    else nouvellePartie();
}
/* le choix : 1 = la version de cette console, 0 = celle du NAS ; l'autre reste dans enligne-<id>-ecartee.json */
static void eluChoisir(int ici) {
    char f[64]; snprintf(f, sizeof f, "enligne-%.12s-ecartee.json", EL.id); ecrireDonnee(f, ici ? CONF.nas : CONF.ici);
    if (!ici) EL.envoyee = partieDate(CONF.nas);
    char *t = strdup(ici ? CONF.ici : CONF.nas); confVider(); eluJouer(t, ici); free(t);
}
/* la partie s'ouvre : celle du NAS si elle a déjà commencé, sinon le choix du premier Animone */
static void eluOuvert(cJSON *r) {
    snprintf(EL.id, sizeof EL.id, "%s", jstr(r, "id", EL.id));
    if (jstr(r, "jeton", "")[0]) snprintf(EL.jeton, sizeof EL.jeton, "%s", jstr(r, "jeton", ""));
    snprintf(EL.nom, sizeof EL.nom, "%s", jstr(r, "nom", "?"));
    cJSON *p = cJSON_GetObjectItem(r, "partie"), *j;
    char *t = cJSON_IsObject(p) ? cJSON_PrintUnformatted(p) : NULL, *ici = elCopieLire(EL.id), *l = lireDonnee("enligne.json");
    j = l ? cJSON_Parse(l) : NULL; free(l); EL.envoyee = jnum(cJSON_GetObjectItem(j, "envoyees"), EL.id, 0); cJSON_Delete(j);
    double di = partieDate(ici), dn = partieDate(t);
    int neuf = di > 0 && di != EL.envoyee && di != dn && (j = cJSON_Parse(ici)) != NULL; if (neuf) { neuf = cJSON_GetArraySize(cJSON_GetObjectItem(j, "equipe")) > 0; cJSON_Delete(j); }      /* jouée ici sans le NAS */
    if (neuf && t) { confVider(); CONF.nas = t; CONF.ici = ici; titreConflit(); return; }
    if (t) EL.envoyee = dn;
    if (neuf) eluJouer(ici, 1); else eluJouer(t, 0);
    free(t); free(ici);
}
/* la partie de cette console (enligne.json), sans retaper le code ; 0 si le NAS ne répond pas ou ne veut pas */
static int eluReprendre(void) {
    char *t = lireDonnee("enligne.json"); cJSON *j = t ? cJSON_Parse(t) : NULL; free(t);
    snprintf(EL.id, sizeof EL.id, "%s", jstr(j, "id", "")); snprintf(EL.jeton, sizeof EL.jeton, "%s", jstr(j, "jeton", "")); snprintf(EL.nom, sizeof EL.nom, "%s", jstr(j, "nom", "")); cJSON_Delete(j);
    cJSON *r = elDemande("reprendre", NULL, 1); int ok = r && cJSON_GetObjectItem(r, "nom");
    if (ok) eluOuvert(r); else eluMsg(elErreur(r));
    cJSON_Delete(r); return ok;
}
/* la même sans le NAS : on joue sur la copie, comme une partie de cette console */
static int eluSansNas(void) {
    char *t = lireDonnee("enligne.json"); cJSON *j = t ? cJSON_Parse(t) : NULL; free(t);
    char id[12]; snprintf(id, sizeof id, "%s", jstr(j, "id", "")); cJSON_Delete(j);
    t = id[0] ? elCopieLire(id) : NULL; if (!chargerTexte(t)) { free(t); return 0; }
    elCopieNom(PARTIE_FICHIER, sizeof PARTIE_FICHIER, id); ecrireDonnee(PARTIE_FICHIER, t); free(t);
    continuerMonde(); infoBreve("Sans serveur : ta partie est gardée sur cet appareil"); return 1;
}
static void eluCodeOuvrir(const char *id, const char *nom) { memset(&ELU, 0, sizeof ELU); ELU.mode = ELU_CODE; snprintf(ELU.id, sizeof ELU.id, "%s", id); snprintf(ELU.titre, sizeof ELU.titre, "%s", nom); ETAT = E_ENLIGNE; }
static void eluNomOuvrir(void) { memset(&ELU, 0, sizeof ELU); ELU.mode = ELU_NOM; ELU.creer = 1; ETAT = E_ENLIGNE; }
/* une partie de cet appareil, copiée dans la partie en ligne qu'on vient de créer (r = la réponse de « creer ») : on la continue en ligne ; celle d'ici reste.
   Si l'envoi se perd, la copie en ligne de cette console attend le serveur, comme une partie jouée sans lui */
static void eluEnvoyer(cJSON *r) {
    char f[40]; localFichier(f, sizeof f, ELU.fichier); char *t = lireDonnee(f); cJSON *j = t ? cJSON_Parse(t) : NULL;
    if (j) { free(t); cJSON_DeleteItemFromObject(j, "nomPartie"); t = cJSON_PrintUnformatted(j); cJSON_Delete(j); }      /* (son nom en ligne est celui du serveur) */
    snprintf(EL.id, sizeof EL.id, "%s", jstr(r, "id", "")); snprintf(EL.jeton, sizeof EL.jeton, "%s", jstr(r, "jeton", "")); snprintf(EL.nom, sizeof EL.nom, "%s", jstr(r, "nom", ""));
    EL.envoyee = 0; eluJouer(t, 1); free(t);
}
static void eluValiderCode(void) {
    cJSON *c = cJSON_CreateObject(), *r;
    cJSON_AddStringToObject(c, "code", ELU.code);
    if (ELU.creer) { cJSON_AddStringToObject(c, "nom", ELU.nom); r = elDemande("creer", c, 0); }
    else { cJSON_AddStringToObject(c, "id", ELU.id); r = elDemande("ouvrir", c, 0); }
    if (r && jstr(r, "jeton", "")[0]) { if (ELU.but == ELB_ENVOI) eluEnvoyer(r); else eluOuvert(r); }
    else { eluMsg(elErreur(r)); ELU.code[0] = 0; }
    cJSON_Delete(r);
}
/* le clavier du nom : 3 lignes de 10 lettres, puis Espace / Effacer / OK */
static const char *ELU_TOUCHES = "ABCDEFGHIJKLMNOPQRSTUVWXYZ-'.!";
static int eluToucheBas(int c) { return c < 3 ? 0 : c < 6 ? 1 : 2; }       /* la ligne du bas : 3 grosses touches */
static void eluClavierZone(int r, int c, float *x, float *y, float *w, float *h) {
    float kw = 78 * ECH, kh = 62 * ECH, x0 = ECR_L / 2 - 5 * kw, y0 = ECR_H * 0.40f;
    *y = y0 + r * (kh + 8 * ECH); *h = kh;
    if (r < 3) { *x = x0 + c * kw; *w = kw - 8 * ECH; return; }
    int b = eluToucheBas(c); float bw[3] = {3, 3, 4}, bx[3] = {0, 3, 6};
    *x = x0 + bx[b] * kw; *w = bw[b] * kw - 8 * ECH;
}
static void eluPaveZone(int r, int c, float *x, float *y, float *w, float *h) {
    float kw = 110 * ECH, kh = 66 * ECH;
    *x = ECR_L / 2 - 1.5f * kw + c * kw; *y = ECR_H * 0.42f + r * (kh + 8 * ECH); *w = kw - 10 * ECH; *h = kh;
}
/* au doigt : le bouton Retour des écrans du nom et du code */
static void eluRetourZone(float *x, float *y, float *w, float *h) { *x = 24 * ECH; *y = 20 * ECH; *w = 150 * ECH; *h = 56 * ECH; }
static void enligneEcranMaj(float dt) {
    if (TACTILE) { float x, y, w, h; eluRetourZone(&x, &y, &w, &h); if (touche(x, y, w, h)) IN.b = 1; }
    if (ELU.msgT > 0) ELU.msgT -= dt;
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
        if (IN.b) { titreRetour(); return; }
        if (!IN.a) return;
        int l = (int)strlen(ELU.nom);
        if (ELU.kr < 3) {
            if (l < 12) { char ch = ELU_TOUCHES[ELU.kr * 10 + ELU.kc]; if (l && ch >= 'A' && ch <= 'Z' && ELU.nom[l - 1] != ' ' && ELU.nom[l - 1] != '-') ch += 32; ELU.nom[l] = ch; ELU.nom[l + 1] = 0; }
        } else switch (eluToucheBas(ELU.kc)) {
            case 0: if (l && l < 12 && ELU.nom[l - 1] != ' ') { ELU.nom[l] = ' '; ELU.nom[l + 1] = 0; } break;
            case 1: if (l) ELU.nom[l - 1] = 0; break;
            default:
                while (l && ELU.nom[l - 1] == ' ') ELU.nom[--l] = 0;
                if (ELU.but == ELB_ICI || ELU.but == ELB_NOM) { titreNomFini(); return; }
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
    if (IN.b) { if (ELU.creer) ELU.mode = ELU_NOM; else titreRetour(); return; }
    if (!IN.a) return;
    int l = (int)strlen(ELU.code), k = ELU.kr * 3 + ELU.kc;
    if (k < 9 || k == 10) { if (l < 4) { ELU.code[l] = k == 10 ? '0' : (char)('1' + k); ELU.code[l + 1] = 0; } if (l + 1 == 4) { ELU.kr = 3; ELU.kc = 2; } }
    else if (k == 9) { if (l) ELU.code[l - 1] = 0; }
    else if (l == 4) eluValiderCode();
    else eluMsg("Le code a 4 chiffres.");
}
static void eluCadre(const char *titre, const char *sous);      /* titre.h : le panneau, le titre, l'icône du serveur */
static void eluTouche(const char *t, float x, float y, float w, float h, int sel, int ok);
static void enligneEcranDessiner2D(void) {
    char b[160];
    if (ELU.mode == ELU_NOM) {
        int ici = ELU.but == ELB_ICI || ELU.but == ELB_NOM;
        eluCadre("Le nom de ta partie", ici ? "Pour la retrouver dans la liste de cet appareil" : "Une partie en ligne : les autres joueurs te verront avec ce nom");
        float w = 460 * ECH, x = ECR_L / 2 - w / 2, y = ECR_H * 0.265f;
        rectR(x - 2 * ECH, y - 2 * ECH, w + 4 * ECH, 64 * ECH, 20 * ECH, C4(0xb98448, 1)); rectR(x, y, w, 60 * ECH, 18 * ECH, C4(0xffffff, 1));
        snprintf(b, sizeof b, "%s%s", ELU.nom, fmodf(TEMPS, 1) < .6f ? "_" : "");
        if (ici && !ELU.nom[0]) { snprintf(b, sizeof b, "Partie %d", ELU.fichier + 1); texteC(b, ECR_L / 2, y + 13 * ECH, 30 * ECH, C4(0x2b2236, .35f)); }      /* sans nom : OK garde celui-là */
        else texteC(b, ECR_L / 2, y + 13 * ECH, 30 * ECH, C4(0x2b2236, 1));
        for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
            if (r == 3 && c != 0 && c != 3 && c != 6) continue;
            float kx, ky, kw, kh; eluClavierZone(r, c, &kx, &ky, &kw, &kh); char t[2] = {r < 3 ? ELU_TOUCHES[r * 10 + c] : 0, 0};
            eluTouche(r < 3 ? t : c == 0 ? "Espace" : c == 3 ? "Effacer" : "OK", kx, ky, kw, kh, ELU.kr == r && (r < 3 ? ELU.kc == c : eluToucheBas(ELU.kc) == eluToucheBas(c)), r == 3 && c == 6);
        }
    } else {
        if (ELU.creer) snprintf(b, sizeof b, "Choisis un code pour « %s »", ELU.nom); else snprintf(b, sizeof b, "Le code de « %s »", ELU.titre);
        eluCadre(b, ELU.creer ? "4 chiffres, à retenir : ils ouvrent ta partie sur une autre console" : "Les 4 chiffres choisis en créant la partie");
        int l = (int)strlen(ELU.code);
        for (int i = 0; i < 4; i++) {
            float cx = ECR_L / 2 + (i - 1.5f) * 70 * ECH, cy = ECR_H * 0.325f;
            rectR(cx - 30 * ECH, cy - 32 * ECH, 60 * ECH, 64 * ECH, 16 * ECH, C4(i == l ? 0xe8642c : 0xb98448, 1)); rectR(cx - 28 * ECH, cy - 30 * ECH, 56 * ECH, 60 * ECH, 14 * ECH, C4(0xffffff, 1));
            if (i < l) disque(cx, cy, 11 * ECH, C4(0x2b2236, 1));
        }
        for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) {
            float kx, ky, kw, kh; eluPaveZone(r, c, &kx, &ky, &kw, &kh); int k = r * 3 + c; char t[12];
            if (k < 9) snprintf(t, sizeof t, "%d", k + 1); else snprintf(t, sizeof t, "%s", k == 9 ? "Effacer" : k == 10 ? "0" : "OK");
            eluTouche(t, kx, ky, kw, kh, ELU.kr == r && ELU.kc == c, k == 11);
        }
    }
    if (!TACTILE) texteC(ELU.mode == ELU_NOM ? "A : écrire    B : retour" : "A : taper    B : retour", ECR_L / 2, ECR_H - 34 * ECH, 19 * ECH, C4(0x6d6077, 1));
    if (ELU.msgT > 0) {
        float a = clampf(ELU.msgT, 0, 1), w = largeurTexte(ELU.msg, 22 * ECH) + 50 * ECH;
        rectR(ECR_L / 2 - w / 2, ECR_H - 58 * ECH, w, 42 * ECH, 21 * ECH, C4(0x8a2c2c, .95f * a));
        texteC(ELU.msg, ECR_L / 2, ECR_H - 50 * ECH, 22 * ECH, C4(0xffffff, a));
    }
}

/* =============================================================== entre joueurs : inviter, combattre, échanger (comme Animone 2D)
   A devant un autre joueur : « Combattre / Échanger / Rien ». L'autre reçoit l'invitation (par la présence) et répond.
   Le combat : celui qui invite calcule les tours (combat.h, B.pvp = 1) avec le coup que l'autre lui envoie, l'autre rejoue
   le résultat (B.pvp = 2). Après un combat entre joueurs, les deux équipes reviennent comme avant (combat amical). */
enum { RC_RIEN, RC_CHOIX, RC_INVITE, RC_RECU, RC_ECHANGE, RC_COOP };
#define RC_NCHOIX 5      /* devant un joueur : Combattre, Échanger, Duel de cartes, Échanger des cartes, Rien */
static const int RC_GENRES[RC_NCHOIX - 1] = {G_COMBAT, G_ECHANGE, G_DUEL, G_TROC_CARTES};   /* RC_COOP : « Avec X / Tout seul » devant un dresseur */
static struct {
    int etat, sel; float t;
    char cible[12], cibleNom[20];                 /* le joueur devant nous (RC_CHOIX, RC_INVITE) */
    char defiId[12], defiNom[20], defiContre[40]; int defiGenre;  /* l'invitation reçue (RC_RECU) */
    int inviteGenre;                              /* ce qu'on a proposé (RC_INVITE) */
    int coopH, coopArgent, coopNadv; char coopNom[40], coopEq[240]; Mon coopAdv[6];   /* à deux contre un : le dresseur, son équipe */
    char id[12], nom[20]; int genre, role;        /* la rencontre en cours */
    int mien; cJSON *sien; int valMien, valSien; float poll; char vu[12];   /* l'échange */
} RC = {.mien = -1, .coopH = -1};
static void pastillesTypes(Espece *e, float x, float y);   /* menus.h */
static cJSON *equipeJSON(void) { cJSON *a = cJSON_CreateArray(); for (int i = 0; i < P.n; i++) cJSON_AddItemToArray(a, monVersJSON(&P.equipe[i], 0)); return a; }
static void combatEnLigne(const char *id, int role, const char *nom);
static void coopDebut(const char *id, int role, const char *nom);
/* à deux contre un, sans l'autre (il refuse, ne répond pas, ou on a choisi « Tout seul ») : le combat de l'histoire, seul */
static void coopSeul(void) {
    RC.etat = RC_RIEN;
    if (RC.coopH >= 0 && RC.coopH < C.npnj) combatHistoireSeul(&C.pnj[RC.coopH], RC.coopEq, RC.coopArgent);
    RC.coopH = -1;
}
static void echangeOuvrir(const char *id, const char *nom);
static void duelLancerNet(const char *cid, const char *nom, int troc); static const char *duelDeckTexte(void); static int duelDeckPret(void);   /* duel.h */
/* une rencontre commence : un combat, à deux contre un, un échange, un duel ou un échange de cartes */
static void rencontreLancer(int genre, const char *id, int role, const char *nom) {
    if (genre == G_COMBAT) combatEnLigne(id, role, nom); else if (genre == G_COOP) coopDebut(id, role, nom);
    else if (genre == G_DUEL || genre == G_TROC_CARTES) duelLancerNet(id, nom, genre == G_TROC_CARTES); else echangeOuvrir(id, nom);
}

/* chaque image (enligneMaj) : une invitation reçue, une réponse, une rencontre qui commence */
static void rencontreVue(void) {
    char refus[20] = ""; int commence = 0; char rid[12] = "", rnom[20] = ""; int rgenre = 0, rrole = 0;
    SDL_LockMutex(EL.mx);
    if (EL.refus[0]) { memcpy(refus, EL.refus, sizeof refus); EL.refus[0] = 0; }
    if (EL.defi.id[0] && RC.etat == RC_RIEN && !M.nlignes && !MN.page && strcmp(RC.vu, EL.defi.id)) {
        RC.etat = RC_RECU; RC.sel = 0; memcpy(RC.defiId, EL.defi.id, sizeof RC.defiId); memcpy(RC.defiNom, EL.defi.nom, sizeof RC.defiNom); RC.defiGenre = EL.defi.genre;
        memcpy(RC.vu, EL.defi.id, sizeof RC.vu); memcpy(RC.defiContre, EL.defi.contre, sizeof RC.defiContre);
    }
    if (EL.renc.id[0] && strcmp(EL.renc.id, RC.id)) { commence = 1; memcpy(rid, EL.renc.id, sizeof rid); memcpy(rnom, EL.renc.nom, sizeof rnom); rgenre = EL.renc.genre; rrole = EL.renc.role; }
    SDL_UnlockMutex(EL.mx);
    if (refus[0] && RC.etat == RC_INVITE) { char b[80]; snprintf(b, sizeof b, "%s ne veut pas pour l'instant.", refus); infoBreve(b); RC.etat = RC_RIEN; if (RC.inviteGenre == G_COOP) coopSeul(); }
    if (commence && ETAT == E_MONDE) {
        snprintf(RC.id, sizeof RC.id, "%s", rid); snprintf(RC.nom, sizeof RC.nom, "%s", rnom); RC.genre = rgenre; RC.role = rrole;
        RC.etat = RC_RIEN; MN.page = PG_AUCUNE; M.nlignes = 0;
        rencontreLancer(rgenre, rid, rrole, rnom);
    }
}
/* A dans le monde : un autre joueur juste devant ? (1 si on s'occupe de lui) */
static int enligneParler(void) {
    if (!EN_LIGNE || RC.etat != RC_RIEN) return 0;
    float fx = sinf(M.angle), fz = cosf(M.angle);
    for (int i = 0; i < EL.nautres; i++) {
        ElAutre *a = &EL.autres[i]; float dx = a->x - M.x, dz = a->z - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d > 1.8f || (dx * fx + dz * fz) / (d + 1e-4f) < 0.3f) continue;
        snprintf(RC.cible, sizeof RC.cible, "%s", a->r.id); snprintf(RC.cibleNom, sizeof RC.cibleNom, "%s", a->r.nom);
        RC.etat = RC_CHOIX; RC.sel = 0; M.angle = atan2f(dx, dz);
        return 1;
    }
    return 0;
}
static void inviter(int genre) {
    cJSON *c = cJSON_CreateObject();
    if (genre == G_DUEL && !duelDeckPret()) { cJSON_Delete(c); infoBreve("Il te faut un deck complet pour un duel de cartes."); RC.etat = RC_RIEN; return; }
    cJSON_AddStringToObject(c, "vers", RC.cible); cJSON_AddStringToObject(c, "genre", G_NOMS[genre]);
    if (genre == G_DUEL) cJSON_AddStringToObject(c, "equipe", duelDeckTexte());      /* le deck (texte, comme Animone 2D) */
    else if (genre != G_ECHANGE && genre != G_TROC_CARTES) cJSON_AddItemToObject(c, "equipe", equipeJSON());
    RC.inviteGenre = genre;
    if (genre == G_COOP) {          /* l'équipe du dresseur, calculée ici (notre difficulté) : l'autre aura la même */
        cJSON *co = cJSON_AddObjectToObject(c, "coop"), *eq = cJSON_AddArrayToObject(co, "equipe");
        cJSON_AddStringToObject(co, "nom", RC.coopNom); cJSON_AddNumberToObject(co, "argent", RC.coopArgent);
        RC.coopNadv = equipeLire(RC.coopEq, RC.coopAdv);
        for (int i = 0; i < RC.coopNadv; i++) cJSON_AddItemToArray(eq, monVersJSON(&RC.coopAdv[i], 1));
        if (RC.coopH >= 0) { Habitant *h = &C.pnj[RC.coopH]; char d[200]; cleDresseur(h, d, 80);
            if (h->drapeau[0]) snprintf(d + strlen(d), sizeof d - strlen(d), ",%s", h->drapeau);
            cJSON_AddStringToObject(co, "drapeaux", d); }
    }
    cJSON *r = elDemande("defi", c, 1);
    if (r && jstr(r, "id", "")[0]) { RC.etat = RC_INVITE; RC.t = 0; }
    else { infoBreve(elErreur(r)); RC.etat = RC_RIEN; if (genre == G_COOP) coopSeul(); }
    cJSON_Delete(r);
}
static void repondre(int ok) {
    cJSON *c = cJSON_CreateObject();
    cJSON_AddStringToObject(c, "defi", RC.defiId); cJSON_AddBoolToObject(c, "ok", ok);
    if (ok && RC.defiGenre == G_DUEL) {
        if (!duelDeckPret()) { infoBreve("Il te faut un deck complet pour un duel de cartes."); cJSON_ReplaceItemInObject(c, "ok", cJSON_CreateFalse()); ok = 0; }
        else cJSON_AddStringToObject(c, "equipe", duelDeckTexte()); }
    else if (ok && RC.defiGenre != G_TROC_CARTES) cJSON_AddItemToObject(c, "equipe", equipeJSON());
    cJSON *r = elDemande("defi_repondre", c, 1);
    RC.etat = RC_RIEN;
    if (ok && r && jstr(r, "id", "")[0]) {            /* ça commence tout de suite, sans attendre la présence */
        char id[12]; snprintf(id, sizeof id, "%s", jstr(r, "id", ""));
        snprintf(RC.id, sizeof RC.id, "%s", id); snprintf(RC.nom, sizeof RC.nom, "%s", RC.defiNom); RC.genre = RC.defiGenre; RC.role = 2;
        rencontreLancer(RC.genre, id, 2, RC.defiNom);
    } else if (ok) infoBreve(elErreur(r));
    cJSON_Delete(r);
}

/* ---- l'échange : chacun choisit un Animone de son équipe, puis les deux valident ---- */
static void echangeOuvrir(const char *id, const char *nom) {
    snprintf(RC.id, sizeof RC.id, "%s", id); snprintf(RC.nom, sizeof RC.nom, "%s", nom);
    RC.etat = RC_ECHANGE; RC.sel = 0; RC.mien = -1; cJSON_Delete(RC.sien); RC.sien = NULL; RC.valMien = RC.valSien = 0; RC.poll = 0;
}
static void echangeFermer(const char *msg) { RC.etat = RC_RIEN; cJSON_Delete(RC.sien); RC.sien = NULL; if (msg) infoBreve(msg); }
static void echangeEnvoyer(int quoi) {           /* 0 : juste demander ; 1 : mon choix ; 2 : valider ; 3 : annuler */
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", RC.id);
    if (quoi == 1) cJSON_AddItemToObject(c, "mon", monVersJSON(&P.equipe[RC.mien], 0));
    if (quoi == 2) cJSON_AddNumberToObject(c, "valide", 1);
    if (quoi == 3) cJSON_AddNumberToObject(c, "annule", 1);
    if (quoi) { cJSON *r = elDemande("troc", c, 1); cJSON_Delete(r); }     /* (un choix : on attend que ce soit arrivé) */
    else elEnvoyer("troc", c);
}
static void echangeMaj(float dt) {
    cJSON *r = elRecu("troc");
    if (r) {
        const char *e = jstr(r, "etat", "");
        if (cJSON_GetObjectItem(r, "erreur")) { echangeFermer(elErreur(r)); cJSON_Delete(r); return; }
        if (!strcmp(e, "annule")) { echangeFermer(jstr(r, "raison", "L'échange est annulé.")); cJSON_Delete(r); return; }
        cJSON *si = cJSON_GetObjectItem(r, "sien");
        cJSON_Delete(RC.sien); RC.sien = cJSON_IsObject(si) ? cJSON_Duplicate(si, 1) : NULL;
        RC.valSien = (int)jnum(r, "valideSien", 0); RC.valMien = (int)jnum(r, "valideMien", 0);
        if (!strcmp(e, "fini") && RC.mien >= 0 && RC.sien) {
            Mon m; char b[120];
            if (monDeJSON(RC.sien, &m, 0)) {
                snprintf(b, sizeof b, "Échange réussi : %s part avec %s, %s arrive !", P.equipe[RC.mien].surnom, RC.nom, m.surnom);
                P.equipe[RC.mien] = m; P.vus[m.esp] = P.attrapes[m.esp] = 1; P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder();
            } else snprintf(b, sizeof b, "Cet Animone est inconnu de ton jeu : échange impossible.");
            echangeFermer(b); cJSON_Delete(r); return;
        }
        cJSON_Delete(r);
    }
    if ((RC.poll -= dt) <= 0 && !EL.reqEnCours) { RC.poll = .4f; echangeEnvoyer(0); }
    int n = P.n + 2;                          /* l'équipe, Valider, Annuler */
    if (IN.haut) RC.sel = (RC.sel + n - 1) % n;
    if (IN.bas) RC.sel = (RC.sel + 1) % n;
    float lw = 440 * ECH, lx = ECR_L / 2 - lw - 20 * ECH, ly = 150 * ECH;
    if (IN.tap) for (int i = 0; i < n; i++) if (touche(lx, ly + i * 62 * ECH, lw, 56 * ECH)) { RC.sel = i; IN.a = 1; }
    if (IN.b || (IN.a && RC.sel == n - 1)) { echangeEnvoyer(3); echangeFermer("Échange annulé."); return; }
    if (!IN.a) return;
    if (RC.sel < P.n) { RC.mien = RC.sel; RC.valMien = 0; echangeEnvoyer(1); RC.sel = P.n; }
    else if (RC.mien >= 0 && RC.sien) { RC.valMien = 1; echangeEnvoyer(2); }
}
static void echangeDessiner(void) {
    rect(0, 0, ECR_L, ECR_H, C4(0x000000, .4f));
    panneau(60 * ECH, 40 * ECH, ECR_L - 120 * ECH, ECR_H - 80 * ECH);
    char b[120]; snprintf(b, sizeof b, "Échange avec %s", RC.nom);
    texteC(b, ECR_L / 2, 60 * ECH, 32 * ECH, C4(0x5a3a1c, 1));
    float lw = 440 * ECH, lx = ECR_L / 2 - lw - 20 * ECH, ly = 150 * ECH, rx = ECR_L / 2 + 20 * ECH;
    texte("Ton Animone", lx, ly - 40 * ECH, 22 * ECH, C4(0x8a5a2b, 1));
    for (int i = 0; i < P.n + 2; i++) {
        float y = ly + i * 62 * ECH; int sel = i == RC.sel;
        const char *g = i < P.n ? P.equipe[i].surnom : i == P.n ? "Valider l'échange" : "Annuler";
        int actif = i != P.n || (RC.mien >= 0 && RC.sien);
        rectR(lx, y, lw, 56 * ECH, 14 * ECH, i == RC.mien ? C4(0xd6f0c8, 1) : sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, actif ? 1 : .5f));
        if (sel) rectR(lx, y, 8 * ECH, 56 * ECH, 4 * ECH, C4(0xe8642c, 1));
        texte(g, lx + 22 * ECH, y + 14 * ECH, 23 * ECH, C4(0x2b2236, actif ? 1 : .45f));
        if (i < P.n) { snprintf(b, sizeof b, "Nv %d", P.equipe[i].niv); texte(b, lx + lw - 90 * ECH, y + 17 * ECH, 19 * ECH, C4(0x6d6077, 1)); }
    }
    snprintf(b, sizeof b, "L'Animone de %s", RC.nom); texte(b, rx, ly - 40 * ECH, 22 * ECH, C4(0x8a5a2b, 1));
    rectR(rx, ly, lw, 120 * ECH, 14 * ECH, C4(0xf3ead9, 1));
    if (RC.sien) {
        int e = espIdx(jstr(RC.sien, "animone", ""));
        texte(jstr(RC.sien, "surnom", "?"), rx + 22 * ECH, ly + 16 * ECH, 26 * ECH, C4(0x2b2236, 1));
        snprintf(b, sizeof b, "%s, niveau %d", e >= 0 ? ESP[e].nom : "?", (int)jnum(RC.sien, "niveau", 1)); texte(b, rx + 22 * ECH, ly + 54 * ECH, 20 * ECH, C4(0x6d6077, 1));
        if (e >= 0) pastillesTypes(&ESP[e], rx + 22 * ECH, ly + 84 * ECH);
    } else texte("Il choisit…", rx + 22 * ECH, ly + 40 * ECH, 22 * ECH, C4(0x6d6077, 1));
    const char *etat = RC.valMien && RC.valSien ? "C'est fait !" : RC.valMien ? "Tu as validé : on attend l'autre." : RC.valSien ? "L'autre a validé : à toi !" :
                       RC.mien < 0 ? "Choisis l'Animone à échanger." : "Quand les deux ont choisi : Valider.";
    texteBloc(etat, rx, ly + 150 * ECH, lw, 21 * ECH, C4(0x5a3a1c, 1));
    if (!TACTILE) texteC("A : choisir    B : annuler", ECR_L / 2, ECR_H - 76 * ECH, 19 * ECH, C4(0x6d6077, 1));
}

/* ---- les petites fenêtres : inviter (devant un joueur), une invitation reçue, l'attente de sa réponse ---- */
static int enligneInteraction(float dt) {
    if (!EN_LIGNE || RC.etat == RC_RIEN) return 0;
    RC.t += dt;
    if (RC.etat == RC_ECHANGE) { float e = ECH; ECH = saccEch(); echangeMaj(dt); ECH = e; return 1; }      /* (toute l'équipe, Valider et Annuler à l'écran, même interface agrandie) */
    if (RC.etat == RC_INVITE) {                       /* on attend sa réponse (la rencontre arrive par la présence) */
        if (TACTILE && IN.tap && IN.ty > ECR_H - 130 * ECH) IN.b = 1;           /* au doigt : toucher le message annule */
        if (IN.b || RC.t > 30) { RC.etat = RC_RIEN; infoBreve(RC.t > 30 ? "Pas de réponse." : "Invitation annulée."); if (RC.inviteGenre == G_COOP) coopSeul(); }
        return 1;
    }
    int n = RC.etat == RC_CHOIX ? RC_NCHOIX : 2;
    if (RC.etat == RC_COOP) {
        if (IN.haut || IN.bas) RC.sel = !RC.sel;
        float w = 420 * ECH, x = ECR_L / 2 - w / 2, y0 = ECR_H * 0.42f;
        if (IN.tap) for (int i = 0; i < 2; i++) if (touche(x, y0 + i * 62 * ECH, w, 56 * ECH)) { RC.sel = i; IN.a = 1; }
        if (IN.b || (IN.a && RC.sel == 1)) { coopSeul(); return 1; }
        if (IN.a) inviter(G_COOP);
        return 1;
    }
    if (IN.haut) RC.sel = (RC.sel + n - 1) % n;
    if (IN.bas) RC.sel = (RC.sel + 1) % n;
    float w = 420 * ECH, x = ECR_L / 2 - w / 2, y0 = ECR_H * (n > 3 ? 0.3f : 0.42f);
    if (IN.tap) for (int i = 0; i < n; i++) if (touche(x, y0 + i * 62 * ECH, w, 56 * ECH)) { RC.sel = i; IN.a = 1; }
    if (RC.etat == RC_CHOIX) {
        if (IN.b || (IN.a && RC.sel == RC_NCHOIX - 1)) { RC.etat = RC_RIEN; return 1; }
        if (IN.a) inviter(RC_GENRES[RC.sel]);
        return 1;
    }
    if (IN.b) { repondre(0); return 1; }               /* RC_RECU */
    if (IN.a) repondre(RC.sel == 0);
    return 1;
}
static void enligneInteractionDessiner(void) {
    if (!EN_LIGNE || RC.etat == RC_RIEN) return;
    if (RC.etat == RC_ECHANGE) { float e = ECH; ECH = saccEch(); echangeDessiner(); ECH = e; return; }
    char b[120];
    if (RC.etat == RC_INVITE) {
        snprintf(b, sizeof b, TACTILE ? "On attend la réponse de %s…   (touche ici : annuler)" : "On attend la réponse de %s…   (B : annuler)", RC.cibleNom);
        float w = largeurTexte(b, 22 * ECH) + 50 * ECH;
        rectR(ECR_L / 2 - w / 2, ECR_H - 110 * ECH, w, 46 * ECH, 23 * ECH, C4(0x2a2438, .85f));
        texteC(b, ECR_L / 2, ECR_H - 101 * ECH, 22 * ECH, C4(0xffffff, 1));
        return;
    }
    int n = RC.etat == RC_CHOIX ? RC_NCHOIX : 2; float w = 420 * ECH, x = ECR_L / 2 - w / 2, y0 = ECR_H * (n > 3 ? 0.3f : 0.42f);
    panneau(x - 20 * ECH, y0 - 90 * ECH, w + 40 * ECH, n * 62 * ECH + 110 * ECH);
    if (RC.etat == RC_CHOIX) snprintf(b, sizeof b, "Avec %s :", RC.cibleNom);
    else if (RC.etat == RC_COOP) snprintf(b, sizeof b, "%s est tout près. Ensemble ?", RC.cibleNom);
    else if (RC.defiGenre == G_COOP) snprintf(b, sizeof b, "%s demande ton aide contre %s !", RC.defiNom, RC.defiContre);
    else snprintf(b, sizeof b, RC.defiGenre == G_COMBAT ? "%s veut combattre !" : RC.defiGenre == G_DUEL ? "%s veut faire un duel de cartes !"
                               : RC.defiGenre == G_TROC_CARTES ? "%s veut échanger une carte !" : "%s veut échanger un Animone !", RC.defiNom);
    { float tz = 26 * ECH, lw = largeurTexte(b, tz); if (lw > w + 20 * ECH) tz *= (w + 20 * ECH) / lw;     /* un long texte rapetisse */
      texteC(b, ECR_L / 2, y0 - 72 * ECH + (26 * ECH - tz) / 2, tz, C4(0x5a3a1c, 1)); }
    static const char *CH[RC_NCHOIX] = {"Combattre", "Échanger", "Duel de cartes", "Échanger des cartes", "Rien"}, *RE[2] = {"Accepter", "Refuser"};
    for (int i = 0; i < n; i++) {
        float y = y0 + i * 62 * ECH; int sel = i == RC.sel;
        rectR(x, y, w, 56 * ECH, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
        if (sel) rectR(x, y, 8 * ECH, 56 * ECH, 4 * ECH, C4(0xe8642c, 1));
        char avec[40]; snprintf(avec, sizeof avec, "Avec %s", RC.cibleNom);
        texte(RC.etat == RC_CHOIX ? CH[i] : RC.etat == RC_COOP ? (i ? "Tout seul" : avec) : RE[i], x + 24 * ECH, y + 13 * ECH, 25 * ECH, C4(0x2b2236, 1));
    }
}

/* ---- le combat entre joueurs (les crochets de combat.h : pvp…) ---- */
static struct { char id[12]; int tour; char mien[40]; float poll; Mon avant[6]; int navant; cJSON *fin; } PV;
static const char *pvpNomJoueur(void) { return EL.nom; }
static int advDebout(void) { for (int i = 0; i < B.nadv; i++) if (B.adv[i].pv > 0) return i; return -1; }
static void combatEnLigne(const char *id, int role, const char *nom) {
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", id); cJSON_AddNumberToObject(c, "tour", 0); cJSON_AddNumberToObject(c, "equipe", 1);
    cJSON *r = elDemande("combat", c, 1), *o; Mon adv[6]; int n = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "equipe")) if (n < 6 && monDeJSON(o, &adv[n], 1)) n++;
    cJSON_Delete(r);
    if (!n || premierDebout() < 0) { infoBreve("Le combat n'a pas pu commencer."); return; }
    memcpy(PV.avant, P.equipe, sizeof PV.avant); PV.navant = P.n;
    snprintf(PV.id, sizeof PV.id, "%s", id); PV.tour = 1; PV.mien[0] = 0; PV.poll = 0; cJSON_Delete(PV.fin); PV.fin = NULL;
    P.x = M.x; P.z = M.z; P.angle = M.angle;
    int i0 = 0; while (i0 < n - 1 && adv[i0].pv <= 0) i0++;
    combatDemarrer(adv[i0].esp, adv[i0].niv);
    memcpy(B.adv, adv, sizeof adv); B.nadv = n; B.iadv = i0; B.sauvage = adv[i0]; B.dresseur = 1; B.argent = 0; B.pvp = role; B.met = NULL;
    memset(B.mods, 0, sizeof B.mods);
    snprintf(B.nomDr, sizeof B.nomDr, "%s", nom);
    B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv;
    B.nev = B.iev = 0;
    evMsg("%s veut se battre !", nom); evMsg("%s envoie %s !", nom, B.sauvage.surnom); evMsg("Vas-y, %s !", P.equipe[B.moi].surnom);
    entree(0); entree(1);
    SDL_Log("en ligne : combat contre %s (%s)", nom, role == 1 ? "on calcule" : "l'autre calcule");
}
static void pvpChoisir(int att, int chg) {
    if (att == -2) snprintf(PV.mien, sizeof PV.mien, "p");          /* (à deux contre un, sans Animone : on passe) */
    else if (att >= 0) snprintf(PV.mien, sizeof PV.mien, "a:%s", ATT[att].id); else snprintf(PV.mien, sizeof PV.mien, "c:%d", chg);
    B.etat = B_ATTENTE; PV.poll = 0; B.nev = B.iev = 0;
}
static void pvpTerminer(const char *msg) { SDL_Log("en ligne : combat arrêté (%s)", msg ? msg : ""); B.nev = B.iev = 0; B.tev = 0; if (msg) evMsg("%s", msg); evAjout(EV_FIN, 0, 5, NULL); B.etat = B_SUITE; }
static void pvpAbandon(void) {
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", PV.id); cJSON_AddNumberToObject(c, "annule", 1);
    cJSON_Delete(elDemande("combat", c, 1));
    pvpTerminer("Tu abandonnes le combat.");
}
static int pvpDecode(const char *s, int cote) {   /* une attaque (son index), un changement -(1 + i), sinon -100 */
    if (s[0] == 'c' && s[1] == ':') { int i = atoi(s + 2), n = cote ? B.nadv : P.n; Mon *e = cote ? B.adv : P.equipe; return i >= 0 && i < n && e[i].pv > 0 ? -(1 + i) : -100; }
    if (s[0] == 'a' && s[1] == ':') { int a = attIdx(s + 2); Mon *m = bMon(cote); for (int k = 0; k < m->natt; k++) if (m->att[k] == a) return a; }
    return -100;
}
/* un Animone entre en jeu (on calcule : B.pvp == 1) */
static void pvpEnvoyer(int cote, int i, int retour) {
    char b[64];
    if (retour) evMsg("%s revient !", bNom(cote, b, sizeof b));
    if (!cote) { B.moi = i; memset(B.mods[0], 0, sizeof B.mods[0]); evAjout(EV_CHANGE, 0, i, NULL); evMsg("%s envoie %s !", EL.nom, P.equipe[i].surnom); }
    else { B.adv[B.iadv] = B.sauvage; B.iadv = i; B.sauvage = B.adv[i]; memset(B.mods[1], 0, sizeof B.mods[1]); evAjout(EV_ENVOI, 1, i, NULL); evMsg("%s envoie %s !", B.nomDr, B.sauvage.surnom); }
    entree(cote);
}
static void coopApresKO(void);
static void pvpApresKO(void) {
    if (B.coop) { coopApresKO(); return; }
    B.adv[B.iadv] = B.sauvage;
    int ko0 = P.equipe[B.moi].pv <= 0, ko1 = B.sauvage.pv <= 0;
    if (!ko0 && !ko1) return;
    int s0 = premierDebout(), s1 = advDebout();
    if (s0 < 0 && s1 < 0) { evMsg("Plus personne n'est en forme : égalité !"); evAjout(EV_FIN, 0, 7, NULL); return; }
    if (s1 < 0) { evMsg("%s n'a plus d'Animone en forme !", B.nomDr); evMsg("%s gagne le combat !", EL.nom); evAjout(EV_FIN, 0, 1, NULL); return; }
    if (s0 < 0) { evMsg("%s n'a plus d'Animone en forme !", EL.nom); evMsg("%s gagne le combat !", B.nomDr); evAjout(EV_FIN, 0, 2, NULL); return; }
    if (ko0) pvpEnvoyer(0, s0, 0);
    if (ko1) pvpEnvoyer(1, s1, 0);
}
/* un tour, calculé ici : mon coup et le sien (comme tour() de combat.h) */
static void coopTour(const char *mien, const char *sien);
static void pvpTour(const char *mien, const char *sien) {
    if (B.coop) { coopTour(mien, sien); return; }
    B.nev = B.iev = 0; B.tev = 0;
    int a0 = pvpDecode(mien, 0), a1 = pvpDecode(sien, 1);
    if (a0 == -100) a0 = P.equipe[B.moi].att[0];
    if (a1 == -100) a1 = attaqueSauvage();
    if (a0 < 0) pvpEnvoyer(0, -a0 - 1, 1);           /* les changements d'abord */
    if (a1 < 0) pvpEnvoyer(1, -a1 - 1, 1);
    if (a0 >= 0 && a1 >= 0) {
        float v0 = vitesse(0), v1 = vitesse(1); int p0 = ATT[a0].prio, p1 = ATT[a1].prio;
        int premier = p0 != p1 ? (p0 > p1 ? 0 : 1) : v0 > v1 || (v0 == v1 && rand() % 2) ? 0 : 1;
        if (!attaquer(premier, premier ? a1 : a0)) attaquer(!premier, premier ? a0 : a1);
    } else if (a0 >= 0) attaquer(0, a0);
    else if (a1 >= 0) attaquer(1, a1);
    if (B.sauvage.pv > 0 && bMon(0)->pv > 0) { finDeTour(0); finDeTour(1); }
    apresKO();
    B.adv[B.iadv] = B.sauvage;
}
static cJSON *pvpResultat(void) {
    cJSON *r = cJSON_CreateObject(), *ev = cJSON_AddArrayToObject(r, "ev"), *et = cJSON_AddObjectToObject(r, "etat");
    int fin = 0;
    for (int i = 0; i < B.nev; i++) {
        Ev *e = &B.ev[i]; cJSON *o = cJSON_CreateArray();
        cJSON_AddItemToArray(o, cJSON_CreateNumber(e->type)); cJSON_AddItemToArray(o, cJSON_CreateNumber(e->cote));
        cJSON_AddItemToArray(o, cJSON_CreateNumber(e->val)); cJSON_AddItemToArray(o, cJSON_CreateString(e->txt));
        cJSON_AddItemToArray(ev, o);
        if (e->type == EV_FIN) fin = e->val;
    }
    cJSON *a = cJSON_AddArrayToObject(et, "a"), *b = cJSON_AddArrayToObject(et, "b"), *m = cJSON_AddArrayToObject(et, "m");
    for (int i = 0; i < P.n; i++) cJSON_AddItemToArray(a, monVersJSON(&P.equipe[i], 1));
    for (int i = 0; i < B.nadv; i++) cJSON_AddItemToArray(b, monVersJSON(&B.adv[i], 1));
    for (int k = 0; k < 6; k++) cJSON_AddItemToArray(m, cJSON_CreateNumber(B.mods[k / 3][k % 3]));
    cJSON_AddNumberToObject(et, "ia", B.moi); cJSON_AddNumberToObject(et, "ib", B.iadv);
    if (B.coop) {                     /* à deux contre un : a = notre équipe, b = celle de l'allié, f = le dresseur */
        cJSON_DeleteItemFromObject(et, "b"); cJSON_DeleteItemFromObject(et, "m");
        cJSON *bb = cJSON_AddArrayToObject(et, "b"), *f = cJSON_AddArrayToObject(et, "f"), *mm = cJSON_AddArrayToObject(et, "m");
        for (int i = 0; i < B.nallie; i++) cJSON_AddItemToArray(bb, monVersJSON(&B.allies[i], 1));
        for (int i = 0; i < B.nadv; i++) cJSON_AddItemToArray(f, monVersJSON(&B.adv[i], 1));
        for (int k = 0; k < 9; k++) cJSON_AddItemToArray(mm, cJSON_CreateNumber(B.mods[k / 3][k % 3]));
        cJSON_ReplaceItemInObject(et, "ib", cJSON_CreateNumber(B.iallie)); cJSON_AddNumberToObject(et, "if", B.iadv);
        cJSON_AddNumberToObject(et, "h0", B.horsJeu[0]); cJSON_AddNumberToObject(et, "h2", B.horsJeu[2]);
    }
    if (fin) cJSON_AddNumberToObject(r, "fin", fin);
    return r;
}
/* l'autre a calculé le tour : on le rejoue de notre côté (les côtés s'inversent) */
static void pvpRejouer(cJSON *res) {
    B.nev = B.iev = 0; B.tev = 0; cJSON *o;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(res, "ev")) {
        int t = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(o, 0)), c = !(int)cJSON_GetNumberValue(cJSON_GetArrayItem(o, 1)), v = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(o, 2));
        if (B.coop) {                 /* à deux contre un : notre côté (0) et celui de l'allié (2) s'échangent, le dresseur reste */
            c = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(o, 1)); c = c == 0 ? 2 : c == 2 ? 0 : c;
            if (t == EV_CHANGE) t = EV_ALLIE; else if (t == EV_ALLIE) t = EV_CHANGE;
            if (t == EV_FIN) c = 0;
        } else {
            if (t == EV_CHANGE) t = EV_ENVOI; else if (t == EV_ENVOI) t = EV_CHANGE;
            if (t == EV_FIN) { c = 0; v = v == 1 ? 2 : v == 2 ? 1 : v; }
        }
        Ev *e = evAjout(t, c, v, NULL);
        if (e) { const char *tx = cJSON_GetStringValue(cJSON_GetArrayItem(o, 3)); snprintf(e->txt, sizeof e->txt, "%s", tx ? tx : ""); }
    }
    cJSON_Delete(PV.fin); PV.fin = cJSON_Duplicate(cJSON_GetObjectItem(res, "etat"), 1);
}
/* la fin des événements du tour : l'état calculé chez l'autre (PV, états, qui est en jeu, crans) */
static void coopFinEvenements(void);
static void pvpFinEvenements(void) {
    if (B.pvp != 2 || !PV.fin) return;
    if (B.coop) { coopFinEvenements(); return; }
    cJSON *a = cJSON_GetObjectItem(PV.fin, "a"), *b = cJSON_GetObjectItem(PV.fin, "b"), *o; int n = 0;
    cJSON_ArrayForEach(o, a) if (n < 6 && monDeJSON(o, &B.adv[n], 1)) n++;
    if (n) B.nadv = n;
    n = 0;
    cJSON_ArrayForEach(o, b) { if (n < P.n) { Mon m; if (monDeJSON(o, &m, 1)) { P.equipe[n].pv = m.pv; P.equipe[n].etat = m.etat; P.equipe[n].etatT = m.etatT; } } n++; }
    B.iadv = (int)clampf((float)jnum(PV.fin, "ia", 0), 0, (float)(B.nadv - 1)); B.moi = (int)clampf((float)jnum(PV.fin, "ib", 0), 0, (float)(P.n - 1));
    B.sauvage = B.adv[B.iadv];
    cJSON *m = cJSON_GetObjectItem(PV.fin, "m");
    for (int k = 0; k < 6; k++) B.mods[k < 3 ? 1 : 0][k % 3] = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(m, k));
    B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv;
    cJSON_Delete(PV.fin); PV.fin = NULL;
}
/* B_ATTENTE : on demande au NAS, toutes les 0,4 s, le coup de l'autre (on calcule) ou le résultat (l'autre calcule) */
static void pvpAttente(float dt) {
    cJSON *r = elRecu("combat");
    if (r) {
        if (cJSON_GetObjectItem(r, "erreur")) { pvpTerminer(elErreur(r)); cJSON_Delete(r); return; }
        if (!strcmp(jstr(r, "etat", ""), "annule")) { pvpTerminer(jstr(r, "raison", "Le combat est annulé.")); cJSON_Delete(r); return; }
        const char *act = cJSON_GetStringValue(cJSON_GetObjectItem(r, "action"));
        cJSON *res = cJSON_GetObjectItem(r, "resultat");
        if (B.pvp == 1 && act) {
            char sien[40]; snprintf(sien, sizeof sien, "%s", act);
            SDL_Log("en ligne : tour %d (%s contre %s)", PV.tour, PV.mien, sien);
            pvpTour(PV.mien, sien);
            cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", PV.id); cJSON_AddNumberToObject(c, "tour", PV.tour);
            cJSON_AddItemToObject(c, "resultat", pvpResultat());
            cJSON *ok = elDemande("combat", c, 1);
            if (!ok || cJSON_GetObjectItem(ok, "erreur")) { pvpTerminer(elErreur(ok)); cJSON_Delete(ok); cJSON_Delete(r); return; }
            cJSON_Delete(ok);
            PV.tour++; B.etat = B_SUITE; cJSON_Delete(r); return;
        }
        if (B.pvp == 2 && cJSON_IsObject(res)) { SDL_Log("en ligne : tour %d reçu", PV.tour); pvpRejouer(res); PV.tour++; B.etat = B_SUITE; cJSON_Delete(r); return; }
        cJSON_Delete(r);
    }
    if ((PV.poll -= dt) <= 0 && !EL.reqEnCours) {
        PV.poll = .4f;
        cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", PV.id); cJSON_AddNumberToObject(c, "tour", PV.tour);
        if (B.pvp == 2) cJSON_AddStringToObject(c, "action", PV.mien);
        elEnvoyer("combat", c);
    }
}
static void pvpFinir(void) {
    int issue = B.issue; char b[120];
    SDL_Log("en ligne : fin du combat contre %s (issue %d, %d tours)", B.nomDr, issue, PV.tour - 1);
    memcpy(P.equipe, PV.avant, sizeof PV.avant); P.n = PV.navant;       /* combat amical : les équipes reviennent comme avant */
    if (issue == 1) { P.victoires++; snprintf(b, sizeof b, "Tu as gagné contre %s !", B.nomDr); }
    else if (issue == 2) snprintf(b, sizeof b, "%s a gagné. Bien joué quand même !", B.nomDr);
    else if (issue == 7) snprintf(b, sizeof b, "Égalité avec %s !", B.nomDr);
    else snprintf(b, sizeof b, "Le combat contre %s est fini.", B.nomDr);
    B.pvp = 0; B.dresseur = 0; RC.etat = RC_RIEN;
    { cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", PV.id); cJSON_AddNumberToObject(c, "annule", 1); cJSON_Delete(elDemande("combat", c, 1)); }
    ETAT = E_MONDE; M.fondu = 1; infoBreve(b);
    P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder();
}

/* =============================================================== à deux contre un (comme Animone 2D)
   Devant un dresseur, avec un autre joueur tout près (4 m) : « Avec X / Tout seul ». Celui qui propose calcule les tours (B.pvp = 1),
   l'allié rejoue (B.pvp = 2). Le dresseur vise l'un ou l'autre au hasard ; un Animone K.O. est remplacé par le suivant ; sans
   Animone, on encourage l'autre. Gagné : chacun reçoit les pièces et l'expérience, et le dresseur compte comme battu pour les deux. */
static char COOP_DRAP[200];
static int enligneProposerCoop(Habitant *h, const char *nom, const char *equipe, int argent) {
    if (!EN_LIGNE || RC.etat != RC_RIEN) return 0;
    int k = -1; float best = 4;
    for (int i = 0; i < EL.nautres; i++) { float d = hypotf(EL.autres[i].x - M.x, EL.autres[i].z - M.z); if (d < best) { best = d; k = i; } }
    if (k < 0) return 0;
    snprintf(RC.cible, sizeof RC.cible, "%s", EL.autres[k].r.id); snprintf(RC.cibleNom, sizeof RC.cibleNom, "%s", EL.autres[k].r.nom);
    RC.coopH = h ? (int)(h - C.pnj) : -1; snprintf(RC.coopNom, sizeof RC.coopNom, "%s", nom); snprintf(RC.coopEq, sizeof RC.coopEq, "%s", equipe); RC.coopArgent = argent;
    RC.etat = RC_COOP; RC.sel = 0; M.nlignes = 0;
    return 1;
}
static int allieDebout(void) { for (int i = 0; i < B.nallie; i++) if (B.allies[i].pv > 0) return i; return -1; }
static int coopDispo(int c) { return !B.horsJeu[c] && bMon(c)->pv > 0; }
static void coopDebut(const char *id, int role, const char *nom) {
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", id); cJSON_AddNumberToObject(c, "tour", 0); cJSON_AddNumberToObject(c, "equipe", 1);
    cJSON *r = elDemande("combat", c, 1), *o, *co = cJSON_GetObjectItem(r, "coop");
    Mon al[6], adv[6]; int nal = 0, nadv = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "equipe")) if (nal < 6 && monDeJSON(o, &al[nal], 1)) nal++;
    if (role == 1) { nadv = RC.coopNadv; memcpy(adv, RC.coopAdv, sizeof adv); }
    else cJSON_ArrayForEach(o, cJSON_GetObjectItem(co, "equipe")) if (nadv < 6 && monDeJSON(o, &adv[nadv], 1)) nadv++;
    char dr[40]; snprintf(dr, sizeof dr, "%s", jstr(co, "nom", RC.coopNom)); int argent = (int)jnum(co, "argent", RC.coopArgent);
    snprintf(COOP_DRAP, sizeof COOP_DRAP, "%s", role == 2 ? jstr(co, "drapeaux", "") : "");
    cJSON_Delete(r);
    if (!nal || !nadv || premierDebout() < 0) { infoBreve("Le combat à deux n'a pas pu commencer."); if (role == 1) coopSeul(); return; }
    snprintf(PV.id, sizeof PV.id, "%s", id); PV.tour = 1; PV.mien[0] = 0; PV.poll = 0; cJSON_Delete(PV.fin); PV.fin = NULL;
    P.x = M.x; P.z = M.z; P.angle = M.angle;
    combatDemarrer(adv[0].esp, adv[0].niv);
    memcpy(B.adv, adv, sizeof adv); B.nadv = nadv; B.iadv = 0; B.sauvage = adv[0]; B.dresseur = 1; B.argent = argent; B.met = NULL;
    snprintf(B.nomDr, sizeof B.nomDr, "%s", dr);
    B.pvp = role; B.coop = 1; memset(B.mods, 0, sizeof B.mods); B.cible = 0;
    memcpy(B.allies, al, sizeof al); B.nallie = nal; B.iallie = allieDebout(); if (B.iallie < 0) B.iallie = 0; B.allie = B.allies[B.iallie];
    snprintf(B.allieNom, sizeof B.allieNom, "%s", nom);
    B.horsJeu[2] = B.allie.pv <= 0;
    B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv; B.pvAff[2] = B.pvCible[2] = (float)B.allie.pv;
    lecteurRelancer(&B.lect[2], bModele(2), "sortie-bulle");
    if (role == 1 && RC.coopH >= 0) B.apres = finCombatHistoire;      /* le dresseur de l'histoire : battu, drapeaux, répliques */
    RC.coopH = -1; RC.etat = RC_RIEN;
    B.nev = B.iev = 0;
    evMsg("%s veut se battre contre vous deux !", dr); evMsg("%s envoie %s !", dr, ESP[B.sauvage.esp].nom);
    evMsg("Vas-y, %s !", P.equipe[B.moi].surnom); evMsg("%s envoie %s !", nom, B.allie.surnom);
    entree(0); entree(2); entree(1);
    SDL_Log("en ligne : à deux contre %s, avec %s (%s)", dr, nom, role == 1 ? "on calcule" : "l'autre calcule");
}
/* un tour à trois : nous (0), l'allié (2), le dresseur (1) ; par priorité puis vitesse */
static void coopTour(const char *mien, const char *sien) {
    B.nev = B.iev = 0; B.tev = 0;
    B.tours++;
    int passe = B.sacObj[0] != 0; if (passe) sacSoigner();        /* le joueur 1 se sert de son sac au lieu d'attaquer (combat.h) */
    int att[3] = {-1, attaqueSauvage(), -1};
    if (coopDispo(0)) { att[0] = pvpDecode(mien, 0); if (att[0] < 0) att[0] = P.equipe[B.moi].att[0]; }
    if (coopDispo(2)) { att[2] = pvpDecode(sien, 2); if (att[2] < 0) att[2] = B.allie.att[0]; }
    int ord[3], n = 0; float v[3];
    for (int c = 0; c < 3; c++) if (c == 1 || (coopDispo(c) && !(passe && !c))) { ord[n++] = c; v[c] = vitesse(c); }
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) {           /* priorité, puis vitesse (égalité : au hasard) */
        int a = ord[i], b = ord[j], pa = ATT[att[a]].prio, pb = ATT[att[b]].prio;
        if (pb > pa || (pb == pa && (v[b] > v[a] || (v[b] == v[a] && rand() % 2)))) { ord[i] = b; ord[j] = a; }
    }
    B.cible = coopDispo(0) && coopDispo(2) ? (rand() % 2 ? 2 : 0) : coopDispo(0) ? 0 : 2;
    for (int i = 0; i < n; i++) {
        int c = ord[i];
        if (B.sauvage.pv <= 0) break;
        if (c == 1) {
            if (!coopDispo(B.cible)) B.cible = B.cible ? 0 : 2;
            if (!coopDispo(B.cible)) break;
            evAjout(EV_CIBLE, B.cible, 0, NULL); attaquer(1, att[1]);
        } else if (coopDispo(c)) attaquer(c, att[c]);
    }
    if (B.foeDouble && B.sauvage.pv > 0) {          /* combat en duo : les deux dresseurs, donc deux attaques par tour (multi.h) */
        B.cible = coopDispo(0) && coopDispo(2) ? (rand() % 2 ? 2 : 0) : coopDispo(0) ? 0 : 2;
        if (coopDispo(B.cible)) { evAjout(EV_CIBLE, B.cible, 0, NULL); attaquer(1, attaqueSauvage()); }
    }
    if (B.sauvage.pv > 0) for (int c = 0; c < 3; c++) if (c == 1 || coopDispo(c)) finDeTour(c);
    apresKO();
    B.adv[B.iadv] = B.sauvage; B.allies[B.iallie] = B.allie;
}
static void coopApresKO(void) {
    B.adv[B.iadv] = B.sauvage; B.allies[B.iallie] = B.allie;
    if (B.sauvage.pv <= 0) {
        int s1 = advDebout();
        if (s1 < 0) { evMsg("Vous avez battu %s !", B.nomDr); evAjout(EV_FIN, 0, 1, NULL); return; }
        B.iadv = s1; B.sauvage = B.adv[s1]; memset(B.mods[1], 0, sizeof B.mods[1]);
        evMsg("%s envoie %s !", B.nomDr, ESP[B.sauvage.esp].nom); evAjout(EV_ENVOI, 1, s1, NULL); entree(1);
    }
    if (!B.horsJeu[0] && P.equipe[B.moi].pv <= 0) {
        int s0 = premierDebout();
        if (s0 >= 0) { B.moi = s0; memset(B.mods[0], 0, sizeof B.mods[0]); evAjout(EV_CHANGE, 0, s0, NULL); evMsg("%s envoie %s !", EL.nom, P.equipe[s0].surnom); entree(0); }
        else { B.horsJeu[0] = 1; evMsg("%s n'a plus d'Animone en forme : il encourage %s !", EL.nom, B.allieNom); }
    }
    if (!B.horsJeu[2] && B.allie.pv <= 0) {
        int s2 = allieDebout();
        if (s2 >= 0) { B.iallie = s2; B.allie = B.allies[s2]; memset(B.mods[2], 0, sizeof B.mods[2]); evAjout(EV_ALLIE, 2, s2, NULL); evMsg("%s envoie %s !", B.allieNom, B.allie.surnom); entree(2); }
        else { B.horsJeu[2] = 1; evMsg("%s n'a plus d'Animone en forme : il encourage %s !", B.allieNom, EL.nom); }
    }
    if (B.horsJeu[0] && B.horsJeu[2]) { evMsg("Vous n'avez plus d'Animone en forme…"); evAjout(EV_FIN, 0, 2, NULL); }
}
/* l'allié a calculé : son côté devient le nôtre, et le nôtre le sien */
static void coopFinEvenements(void) {
    cJSON *a = cJSON_GetObjectItem(PV.fin, "a"), *b = cJSON_GetObjectItem(PV.fin, "b"), *f = cJSON_GetObjectItem(PV.fin, "f"), *o; int n = 0;
    cJSON_ArrayForEach(o, a) if (n < 6 && monDeJSON(o, &B.allies[n], 1)) n++;
    if (n) B.nallie = n;
    n = 0; cJSON_ArrayForEach(o, f) if (n < 6 && monDeJSON(o, &B.adv[n], 1)) n++;
    if (n) B.nadv = n;
    n = 0;
    cJSON_ArrayForEach(o, b) { if (n < P.n) { Mon m; if (monDeJSON(o, &m, 1)) { P.equipe[n].pv = m.pv; P.equipe[n].etat = m.etat; P.equipe[n].etatT = m.etatT; } } n++; }
    B.iallie = (int)clampf((float)jnum(PV.fin, "ia", 0), 0, (float)(B.nallie - 1)); B.allie = B.allies[B.iallie];
    B.moi = (int)clampf((float)jnum(PV.fin, "ib", 0), 0, (float)(P.n - 1));
    B.iadv = (int)clampf((float)jnum(PV.fin, "if", 0), 0, (float)(B.nadv - 1)); B.sauvage = B.adv[B.iadv];
    B.horsJeu[0] = (int)jnum(PV.fin, "h2", 0); B.horsJeu[2] = (int)jnum(PV.fin, "h0", 0);
    cJSON *m = cJSON_GetObjectItem(PV.fin, "m");
    for (int k = 0; k < 9; k++) { int c = k / 3; c = c == 0 ? 2 : c == 2 ? 0 : 1; B.mods[c][k % 3] = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(m, k)); }
    B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv; B.pvAff[2] = B.pvCible[2] = (float)B.allie.pv;
    cJSON_Delete(PV.fin); PV.fin = NULL;
}
/* la fin (avant la suite habituelle de combatFinir) : gagné, chacun reçoit les pièces et l'expérience du dresseur */
static void coopFinir(void) {
    SDL_Log("en ligne : fin du combat à deux contre %s (issue %d, %d tours)", B.nomDr, B.issue, PV.tour - 1);
    { cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "rencontre", PV.id); cJSON_AddNumberToObject(c, "annule", 1); cJSON_Delete(elDemande("combat", c, 1)); }
    if (B.issue == 1) {
        combatCharger();
        int qui = P.equipe[B.moi].pv > 0 ? B.moi : premierDebout(), xp = 0, g = (int)(B.argent * DIFF[diffIdx()].argent);
        if (qui >= 0) { Mon *m = &P.equipe[qui];
            for (int i = 0; i < B.nadv; i++) xp += regleXpGagnee(ESP[B.adv[i].esp].xp, B.adv[i].niv, m->niv, DIFF[diffIdx()].xp * tenuBonus(m, "xp"), 1);
            m->xp += xp; while (m->niv < 100 && m->niv < diffPlafond() && m->xp >= xpPourNiveau(m->niv + 1)) monterNiveau(qui, 0); }
        P.argent += g; P.victoires++;
        char b[120]; snprintf(b, sizeof b, "Gagné à deux avec %s ! +%d pièces, +%d points d'expérience", B.allieNom, g, xp); infoBreve(b);
        if (COOP_DRAP[0]) { char d[200]; snprintf(d, sizeof d, "%s", COOP_DRAP); for (char *t = strtok(d, ","); t; t = strtok(NULL, ",")) poserDrap(t); histoireCarte(); }
    }
    COOP_DRAP[0] = 0; B.coop = 0; B.pvp = 0; RC.etat = RC_RIEN;
}
