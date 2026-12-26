/* menus.h — les menus du jeu (bouton + / Menu) : équipe et fiche d'un Animone, sac (utiliser un objet), Animodex,
   carnet (histoire.h), options (gardées dans options.json), voyage rapide (pour tester), sauvegarder ; et les boutiques.
   Au doigt : toucher une ligne la choisit, la toucher encore l'ouvre ; les boutons de chaque page sont dans tactile.h. */
#pragma once
/* vie.h : les pages de la vie au village */
static int vieLignes(void); static int vieMajPage(int retour); static int vieDessinerPage(void); static void reserveOuvrir(int depuisEquipe);
static void platManger(const char *id); static void boutiqueEnPlus(Habitant *h);
static int btqPrix(Habitant *h, int k); static const char *btqJeton(Habitant *h); static void btqFermer(void);   /* boutiques.h */
static int duelNbBoosters(void); static void duelBoosterInfo(int e, char *nom, size_t n, int *prix); static void duelMagasin(int retour); static void duelOuvrir(int retour);   /* duel.h */
enum { SUB_NONE_, SUB_MENU_, SUB_BOUTIQUE_ };     /* = SUB_NONE, SUB_MENU, SUB_BOUTIQUE (ecran2d.h) : où revenir en quittant le Duel */

/* ---------------------------------------------------------------- les options (options.json, dans les données) */
static int CARTES3D_OPT = 2;  /* les scènes 3D du Duel d'Animones (duel3d.h) : 2 toutes, 1 quand on pose une carte, 0 aucune */
static int AMB_OPT = 7;       /* les sons d'ambiance (ambiance3d.h), de 0 à 10 */
static void optionsAppliquer(void) { MESURES = OPT.ips; GAUCHER = GAUCHER_OPT; if (OPT.grand >= 0) UI_GRAND = OPT.grand; GRAND_OPT = OPT.grand; musVol = OPT.mus / 10.f; fxVol = OPT.fx / 10.f; ambVol = AMB_OPT / 10.f; MSG_DUREE = OPT.texte == 0 ? 2.4f : OPT.texte == 2 ? 0.9f : 1.6f; }
static void optionsCharger(void) {
    char *t = lireDonnee("options.json"); cJSON *j = t ? cJSON_Parse(t) : NULL; free(t);
    if (j) { OPT.ips = (int)jnum(j, "ips", 0); OPT.texte = (int)clampf((float)jnum(j, "texte", 1), 0, 2);
             OPT.rencontres = (int)jnum(j, "rencontres", 1); OPT.inverser = (int)jnum(j, "inverser", 0);
             OPT.mus = (int)clampf((float)jnum(j, "musique", 5), 0, 10); OPT.fx = (int)clampf((float)jnum(j, "bruitages", 8), 0, 10);   /* comme Animone 2D : 0,5 et 0,8 */
             sonsPas = jnum(j, "pas", 1) != 0; vibreOn = jnum(j, "vibre", 1) != 0; vibreForce = clampf((float)jnum(j, "vibreForce", 0.7), 0.1f, 1);
             NAT_VENT = jnum(j, "vent", 1) != 0; NAT_QUAL = (int)clampf((float)jnum(j, "nature", 0), 0, 3); NAT_BRUME = (int)clampf((float)jnum(j, "brouillard", 0), 0, 3);
             CARTES3D_OPT = (int)clampf((float)jnum(j, "cartes3d", 2), 0, 2);
             OPT.rapide = jnum(j, "rapide", 0) != 0; OPT_OMBRES = (int)clampf((float)jnum(j, "ombres", OPT_OMBRES), 0, 2); OPT_LUMIERES = jnum(j, "lumieres", 1) != 0; OPT.grand = (int)jnum(j, "grand", -1); GAUCHER_OPT = jnum(j, "gaucher", 0) != 0;
             const cJSON *tc = cJSON_GetObjectItem(j, "touches");
             for (int k = 0; k < ACT_N; k++) { const cJSON *v = cJSON_GetArrayItem(tc, k); touches[k] = cJSON_IsNumber(v) && v->valueint >= 0 && v->valueint < BT_N ? v->valueint : ACT_DEFAUT[k]; }
#ifdef __SWITCH__
             if (tc && jnum(j, "touchesNoms", 0) < 1) touchesRenommer(touches);
#endif
             PERSO_DETAIL = (int)clampf((float)jnum(j, "personnages", PD_MAX), 0, PD_MAX);
#ifndef __ANDROID__
             if (!cJSON_GetObjectItem(j, "personnages") && NAT_QUAL == NQ_AUTO) NAT_QUAL = NQ_HAUTE;      /* des options d'avant la page Qualité : tout au maximum (steve, 2026-12-24) */
#endif
             SAISON_OPT = jnum(j, "saison", 1) != 0; AMB_OPT = (int)clampf((float)jnum(j, "ambiance", 7), 0, 10);
             cJSON_Delete(j); }
    optionsAppliquer();
}
static void optionsSauver(void) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "ips", OPT.ips); cJSON_AddNumberToObject(j, "texte", OPT.texte);
    cJSON_AddNumberToObject(j, "rencontres", OPT.rencontres); cJSON_AddNumberToObject(j, "inverser", OPT.inverser);
    cJSON_AddNumberToObject(j, "musique", OPT.mus); cJSON_AddNumberToObject(j, "bruitages", OPT.fx); cJSON_AddNumberToObject(j, "pas", sonsPas);
    cJSON_AddNumberToObject(j, "vent", NAT_VENT); cJSON_AddNumberToObject(j, "nature", NAT_QUAL); cJSON_AddNumberToObject(j, "brouillard", NAT_BRUME); cJSON_AddNumberToObject(j, "cartes3d", CARTES3D_OPT);
    cJSON_AddNumberToObject(j, "rapide", OPT.rapide); cJSON_AddNumberToObject(j, "grand", OPT.grand); cJSON_AddNumberToObject(j, "gaucher", GAUCHER_OPT);
    cJSON_AddNumberToObject(j, "saison", SAISON_OPT); cJSON_AddNumberToObject(j, "ambiance", AMB_OPT); cJSON_AddNumberToObject(j, "lissage", LISSAGE); cJSON_AddNumberToObject(j, "personnages", PERSO_DETAIL); cJSON_AddNumberToObject(j, "ombres", OPT_OMBRES); cJSON_AddNumberToObject(j, "lumieres", OPT_LUMIERES); cJSON_AddNumberToObject(j, "vibre", vibreOn); cJSON_AddNumberToObject(j, "vibreForce", vibreForce);
    { int perso = 0; for (int k = 0; k < ACT_N; k++) perso |= touches[k] != ACT_DEFAUT[k];
      if (perso) { cJSON *t = cJSON_AddArrayToObject(j, "touches"); for (int k = 0; k < ACT_N; k++) cJSON_AddItemToArray(t, cJSON_CreateNumber(touches[k])); cJSON_AddNumberToObject(j, "touchesNoms", 1); } }      /* (touchesNoms : avec les vrais noms des boutons, manette.h) */
    char *s = cJSON_Print(j); ecrireDonnee("options.json", s); free(s); cJSON_Delete(j);
}

/* ---------------------------------------------------------------- les petites images des Animones (animones2d/<id>.png), 64 au plus */
static struct { int esp; Image im; unsigned vu; } ICO[64];
static GLuint icone(int e) {
    static int init; if (!init) { init = 1; for (int i = 0; i < 64; i++) ICO[i].esp = -1; }
    int vieux = 0;
    for (int i = 0; i < 64; i++) { if (ICO[i].esp == e) { ICO[i].vu = IMAGE_NO; return ICO[i].im.tex; } if (ICO[i].vu < ICO[vieux].vu) vieux = i; }
    if (ICO[vieux].im.tex) glDeleteTextures(1, &ICO[vieux].im.tex);
    char n[80]; snprintf(n, sizeof n, "animones2d/%s.png", ESP[e].id);
    ICO[vieux].im = imageCharger(n); ICO[vieux].esp = e; ICO[vieux].vu = IMAGE_NO;
    return ICO[vieux].im.tex;
}

/* ---------------------------------------------------------------- les objets du sac */
/* la ligne i du sac : 0 = les Bulles, puis les objets */
static int sacLignes(void) { return 1 + P.nsac; }
static const char *sacId(int i) { return i == 0 ? "bulle" : P.sac[i - 1].id; }
static int sacUtilisable(const char *id) { const char *t = jstr(objetDe(id), "type", "");
    return !strcmp(t, "soin") || !strcmp(t, "rappel") || !strcmp(t, "bonbon") || !strcmp(t, "friandise") || !strcmp(t, "evolution") || !strcmp(t, "tenu"); }
static void evoAjouter(int qui, int vers); static int evoCible(const Mon *m, const char *objet); static int evoLancer(void);
/* utiliser un objet de soin sur un Animone ; 0 (et un message) si ça ne sert à rien */
static int sacUtiliser(const char *id, Mon *m) {
    cJSON *o = objetDe(id); const char *t = jstr(o, "type", ""); char b[160]; int qui = (int)(m - P.equipe);
    if (!strcmp(t, "tenu")) {             /* le donner à tenir (il rend celui qu'il avait) */
        if (!strcmp(m->tenu, id)) { snprintf(MN.msg, sizeof MN.msg, "%s tient déjà %s.", m->surnom, objetNom(id)); MN.msgT = 2; return 0; }
        if (m->tenu[0]) { sacAjouter(m->tenu, 1); snprintf(b, sizeof b, "%s rend %s et prend %s.", m->surnom, objetNom(m->tenu), objetNom(id)); }
        else snprintf(b, sizeof b, "%s tient maintenant %s.", m->surnom, objetNom(id));
        snprintf(m->tenu, sizeof m->tenu, "%s", id);
        sacAjouter(id, -1); snprintf(MN.msg, sizeof MN.msg, "%s", b); MN.msgT = 2.5f; return 1;
    }
    if (!strcmp(t, "friandise")) {        /* Biscuit Câlin, Brosse Douce : l'amitié */
        if (m->ami >= 255) { snprintf(MN.msg, sizeof MN.msg, "%s t'adore déjà !", m->surnom); MN.msgT = 2; return 0; }
        amiGain(m, (int)jnum(o, "amitie", 10));
        sacAjouter(id, -1); snprintf(MN.msg, sizeof MN.msg, "%s est tout content !", m->surnom); MN.msgT = 2.5f;
        int v = evoCible(m, NULL); if (v >= 0) { evoAjouter(qui, v); MN.page = PG_AUCUNE; evoLancer(); }
        return 1;
    }
    if (!strcmp(t, "evolution")) {        /* Pierre Soleil : seulement pour ceux qui évoluent avec elle */
        int v = evoCible(m, id);
        if (v < 0) { snprintf(MN.msg, sizeof MN.msg, "Ça n'a aucun effet sur %s.", m->surnom); MN.msgT = 2; return 0; }
        sacAjouter(id, -1); evoAjouter(qui, v); MN.page = PG_AUCUNE; evoLancer(); return 1;
    }
    if (!strcmp(t, "bonbon")) {           /* Bonbon d'Or : un niveau de plus */
        if (m->niv >= 100) { snprintf(MN.msg, sizeof MN.msg, "%s est déjà au niveau 100.", m->surnom); MN.msgT = 2; return 0; }
        int n = (int)jnum(o, "niveaux", 1); if (n < 1) n = 1;
        for (int k = 0; k < n && m->niv < 100; k++) {
            int ancien = m->pvmax; m->niv++; calculerStats(m); m->pv += m->pvmax - ancien; if (m->pv > m->pvmax) m->pv = m->pvmax; amiGain(m, 2);
            Espece *e = &ESP[m->esp];
            for (int i = 0; i < e->natt; i++) if (e->att[i].niveau == m->niv) { int a = e->att[i].att, connu = 0;
                for (int j = 0; j < m->natt; j++) if (m->att[j] == a) connu = 1;
                if (!connu) { if (m->natt < 4) m->att[m->natt++] = a; else m->att[3] = a; } }   /* (sans place : il remplace la dernière) */
        }
        m->xp = xpPourNiveau(m->niv);
        sacAjouter(id, -1); snprintf(MN.msg, sizeof MN.msg, "%s monte au niveau %d !", m->surnom, m->niv); MN.msgT = 2.5f;
        int v = evoCible(m, NULL); if (v >= 0) { evoAjouter(qui, v); MN.page = PG_AUCUNE; evoLancer(); }
        return 1;
    }
    { int r = soinAppliquer(id, m, b, sizeof b); snprintf(MN.msg, sizeof MN.msg, "%s", b); MN.msgT = r ? 2.5f : 2; if (r) sacAjouter(id, -1); return r; }      /* combat.h : les mêmes règles qu'en combat */
}

/* ---------------------------------------------------------------- ouvrir, fermer */
static void menuRemettre(void);
/* un écran ouvert depuis « Plus » qui n'est pas une page du menu (l'événement, l'album, le Duel…) : MENU_VERS = la tuile qui l'a ouvert ; menuRevenir y
   retourne (B), et rend 0 s'il a été ouvert autrement (en parlant à quelqu'un, devant un panneau) */
static int MENU_VERS = -1; static int menuRevenir(int quoi);
static void menuOuvrir(void) { histoireCharger(); MN.page = PG_MENU; MN.sel = 0; MN.premier = 0; MN.cible = -1; menuRemettre(); }
static void pageOuvrir(int p) { MN.page = p; MN.sel = 0; MN.premier = 0; MN.cible = -1; }
#define TENUES_LIGNE "tenues-saison"      /* la ligne « Tenues de… » d'une boutique (tenues.h) */
static int transportsLignes(void); static void transportsPageMaj(int retour); static void transportsPageDessiner(void); static void montureOuvrir(void);      /* transports.h */
static int fermeLignes(void); static void fermePageMaj(int retour); static void fermePageDessiner(void);      /* ferme.h */
static void tenuesBoutique(Habitant *h); static const char *tenuesTitre(void); static void tenuesOuvrir(void); static int tenuesLignes(void); static void tenuesPageMaj(int retour); static void tenuesPageDessiner(void);
static void boutiqueOuvrir(Habitant *h) { histoireCharger(); btqFermer(); boutiqueEnPlus(h); MN.marchand = h; pageOuvrir(PG_BOUTIQUE); }
static void carteMondeOuvrir(void); static void carteMondeMaj(float dt); static void carteMondeDessiner(void);   /* carte_monde.h */
static void voyager(const char *id);
/* le menu : ses lignes changent (« Monter » quand un Animone de l'équipe peut nous porter, comme Animone 2D) */
/* le carnet de vie (vivant.h) : dans la fiche, haut / bas ou le bouton en bas à droite */
static int ficheCarnet;
static void carnetDessiner(const Mon *m, float x, float y, float w);   /* vivant.h */
static void ficheCarnetBouton(float *x, float *y, float *w, float *h);   /* menus2d.h : sous la fiche, à droite */
enum { MN_EQUIPE, MN_SAC, MN_DEX, MN_CARNET, MN_CARTE, MN_VIE, MN_DECORER, MN_MONTURE, MN_QUIJOUE, MN_OPTIONS, MN_SAUVER, MN_FERMER, MN_CARTES, MN_DUO,
       MN_VIVANT, MN_COMPET, MN_BADGES, MN_COLLEC, MN_SUCCES, MN_ALBUM, MN_APPARENCE, MN_RECETTES, MN_EVENEMENT, MN_NATURE };
static void museeOuvrir(int insectes); static int museeLignes(void); static void museePageMaj(int retour); static void museePageDessiner(void);   /* musee.h : le carnet nature */
static void carnetRecettesOuvrir(int lieu);   /* vie.h : le carnet de recettes */
static void grOuvrir(void); static int grLignes(void); static void grPageMaj(int retour); static void grPageDessiner(void);   /* garde_robe.h : Mon apparence */
static int duoMenuVisible(void); static void duoOuvrir(void); static int duoLignes(void); static void duoPageMaj(int retour); static void duoPageDessiner(void);   /* multi.h */
static void multiRejoindre(int i); static int multiRejoignable(int i);
static int decorPossible(void); static void decorOuvrir(void);   /* maison.h */
/* le menu (comme Animone 2D, pensé pour le pouce) : une barre de 5 gros boutons en bas (Équipe, Sac, Carte, Carnet, Plus)
   et un tiroir à onglets (Village, Collection, Système) qu'ouvre « Plus » ; le dessin et les touchers : menus2d.h */
#define MN_PLUS 99
static const int MENU_BARRE[5] = {MN_EQUIPE, MN_SAC, MN_CARTE, MN_CARNET, MN_PLUS};
static int evtOn(void); static int evtAPrendre(void); static void evtPageOuvrir(void); static int evtLignes(void); static void evtPageMaj(int retour); static void evtPageDessiner(void);   /* evenements3d.h */
static int menuOngletListe(int t, int *l) {
    int n = 0;
    if (t == 0) {
        if (evtOn()) l[n++] = MN_EVENEMENT;
        l[n++] = MN_VIVANT; l[n++] = MN_COMPET;
        if (decorPossible()) l[n++] = MN_DECORER;
        if (M.monture || (montureDispo() >= 0 && !C.interieur && !M.surf)) l[n++] = MN_MONTURE;
        if (EN_LIGNE) l[n++] = MN_QUIJOUE;
    } else if (t == 1) { l[n++] = MN_DEX; l[n++] = MN_BADGES; l[n++] = MN_COLLEC; l[n++] = MN_NATURE; l[n++] = MN_RECETTES; l[n++] = MN_CARTES; l[n++] = MN_SUCCES; l[n++] = MN_ALBUM; }
    else { l[n++] = MN_SAUVER; l[n++] = MN_APPARENCE; l[n++] = MN_OPTIONS; if (duoMenuVisible()) l[n++] = MN_DUO; }
    return n;
}
/* tout ce que propose le menu (la barre puis les onglets) : MN.sel est une ligne de cette liste (pour revenir au menu, et les essais) */
static int menuListe(int *l) {
    int n = 0; for (int i = 0; i < 4; i++) l[n++] = MENU_BARRE[i];
    for (int t = 0; t < 3; t++) n += menuOngletListe(t, l + n);
    return n;
}
static int menuIdx(int quoi) { int l[24], n = menuListe(l); for (int i = 0; i < n; i++) if (l[i] == quoi) return i; return 0; }
static const char *menuNom(int quoi) {
    static const char *N[] = {"Équipe", "Sac", "Animodex", "Carnet", "Carte du monde", "Vie au village", "Décorer", "Monture", "Qui joue ?", "Options", "Sauvegarder", "Fermer", "Cartes", "Jouer à deux", "Aventures", "Compétences", "Badges", "Collections", "Succès", "Album photo", "Mon apparence", "Recettes", "Événement", "Carnet nature"};
    return N[quoi];
}
#define NMENU menuListe((int[24]){0})
static const char *OPT_NOMS[] = {"Images par seconde à l'écran", "Vitesse du texte", "Rencontres dans les herbes", "Caméra inversée", "Difficulté", "Tutoriels", "Musique", "Bruitages", "Bruits de pas", "Vibrations", "Force des vibrations", "Combats", "Lissage des bords", "Ombres", "Lumières de nuit", "Taille de l'interface", "Main", "Guide du joueur", "Touches de la manette", "Adresse du NAS", "Revenir à l'écran titre", "Voyage rapide (pour tester)", "Nouvelle partie+", "Test de fluidité", "Décor de saison", "Herbe et feuillages", "Détails de la nature", "Brouillard au loin", "Cartes du Duel en 3D", "Sons d'ambiance", "Qualité des graphismes", "Tous les graphismes", "Personnages et Animones", "Retour"};
#define NOPT 34
#define OPT_QUALITE 30       /* ouvre la page Qualité */
#define OPT_PREREGLAGE 31    /* tout d'un coup : maximum, équilibré, fluide */
#define OPT_PERSOS 32        /* PERSO_DETAIL (rendu.h) */
#define OPT_AMBIANCE 29      /* les oiseaux, le vent, la pluie (ambiance3d.h) : AMB_OPT */
#define OPT_CARTES3D 28
#define OPT_SAISON 24
#define OPT_NGPLUS 22
#define OPT_FLUIDITE 23
#define OPT_VENT 25          /* la nature (nature.h) : NAT_VENT, NAT_QUAL, NAT_BRUME */
#define OPT_NATURE 26
#define OPT_BRUME 27
/* la page Qualité des graphismes (steve, 2026-12-24 : « de base tous au max », et de quoi baisser si besoin) : les mêmes réglages que les options, réunis */
static const int QUALITE[] = {OPT_PREREGLAGE, OPT_PERSOS, 13, 14, OPT_NATURE, OPT_VENT, OPT_BRUME, OPT_SAISON, 12, 0, NOPT - 1};
#define NQUALITE ((int)(sizeof QUALITE / sizeof *QUALITE))
/* dans les options, sans les deux lignes propres à la page Qualité */
#define NOPT_LISTE (NOPT - 2)
/* « Réglages » de l'écran titre (titre.h) : aucune partie n'est ouverte, donc sans ce qui appartient à une partie (difficulté, tutoriels, voyage rapide…) */
static const int REGLAGES[] = {6, 7, OPT_AMBIANCE, 8, 9, 10, OPT_QUALITE, 1, 11, OPT_CARTES3D, 15, 16, 3, 18, 17, 19, NOPT - 1};
#define NREGLAGES ((int)(sizeof REGLAGES / sizeof *REGLAGES))
static void titreEntrer(void);      /* ecrans.h */
static int optLignes(void) { return ETAT == E_TITRE ? NREGLAGES : NOPT_LISTE; }
static int optDe(int ligne) {
    if (MN.page == PG_QUALITE) return QUALITE[ligne < 0 ? 0 : ligne >= NQUALITE ? NQUALITE - 1 : ligne];
    if (ETAT == E_TITRE) return REGLAGES[ligne < 0 ? 0 : ligne >= NREGLAGES ? NREGLAGES - 1 : ligne];
    return ligne >= NOPT_LISTE - 1 ? NOPT - 1 : ligne;
}
/* revenir aux options, sur la ligne de cette option */
static void optRevenir(int o) { pageOuvrir(PG_OPTIONS); MN.sel = o; if (ETAT == E_TITRE) for (int i = 0; i < NREGLAGES; i++) if (REGLAGES[i] == o) MN.sel = i; }
/* les préréglages : personnages, ombres, lumières, nature, vent, brouillard, saison ; -1 : personnalisé */
static const int PREREGLAGES[3][7] = {{PD_MAX, 2, 1, NQ_HAUTE, 1, NB_NORMAL, 1}, {PD_EQUILIBRE, 2, 1, NQ_MOYENNE, 1, NB_NORMAL, 1}, {PD_LEGER, 0, 0, NQ_LEGERE, 0, NB_PROCHE, 0}};
static int prereglage(void) {
    const int v[7] = {PERSO_DETAIL, OPT_OMBRES, OPT_LUMIERES, NAT_QUAL, NAT_VENT, NAT_BRUME, SAISON_OPT};
    for (int k = 0; k < 3; k++) if (!memcmp(v, PREREGLAGES[k], sizeof v)) return k; return -1;
}
static void prereglageMettre(int k) {
    const int *v = PREREGLAGES[k]; PERSO_DETAIL = v[0]; OPT_OMBRES = v[1]; OPT_LUMIERES = v[2]; NAT_QUAL = v[3]; NAT_AUTO = NQ_HAUTE; NAT_VENT = v[4]; NAT_BRUME = v[5];
    if (SAISON_OPT != v[6]) { SAISON_OPT = v[6]; SAISON_RELIRE = 1; }
}
static int fluiditeLignes(void); static void fluiditeMaj(float dt, int retour); static void fluiditeDessiner(void);   /* fluidite.h */
static void apercuOuvrir(int i); static int apercuNbAnims(void); static void apercuPageMaj(float dt, int retour); static void apercuPageDessiner(void);   /* apercu3d.h */
static int dexApercu(int i, float x, float y, float w, float h, int silhouette); static int dexVu(int i);
static int ngPossible(void); static void ngProposer(void);   /* progression.h */
#define OPT_VOYAGE 21
#define OPT_GUIDE 17
#define OPT_TOUCHES 18
#define OPT_NAS 19
#define OPT_LISSAGE 12
static void nasSaisieOuvrir(void); static void touchesPageMaj(int retour); static void nasPageMaj(int retour);   /* options3d.h */
static void touchesPageDessiner(void); static void nasPageDessiner(void);
static int nbVoyages(void) {
    if (!MN.cartes) { char *t = lireContenu("cartes/liste.json", NULL); MN.cartes = t ? cJSON_Parse(t) : cJSON_CreateArray(); free(t); }
    return cJSON_GetArraySize(MN.cartes);
}
/* ---------------------------------------------------------------- le guide du joueur (Options → Guide du joueur), comme Animone 2D
   contenu/guide.json (copié d'Animone 2D par copier_histoire.py, et du NAS) : { "sections": [ { "titre": "...", "texte": "un paragraphe\nun autre" } ] }
   Lu à chaque ouverture ; « texte » peut aussi être une liste de paragraphes. Gauche / droite : faire défiler le texte. */
#define MAXGUIDE 24
typedef struct { char titre[64]; char texte[2400]; } GuideSec;
static GuideSec GUIDE[MAXGUIDE];
static int nguide = 0, guideHaut = 0, guideVu = -1;     /* guideHaut : le premier paragraphe affiché */
static void guideCharger(void) {
    nguide = 0; guideHaut = 0; guideVu = -1;
    cJSON *j = lireJSON("guide.json"); const cJSON *it;
    if (j) cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "sections")) if (nguide < MAXGUIDE) {
        GuideSec *g = &GUIDE[nguide]; g->texte[0] = 0;
        snprintf(g->titre, sizeof g->titre, "%s", jstr((cJSON *)it, "titre", ""));
        const cJSON *t = cJSON_GetObjectItem(it, "texte");
        if (cJSON_IsString(t)) snprintf(g->texte, sizeof g->texte, "%s", t->valuestring);
        else if (cJSON_IsArray(t)) { const cJSON *q; cJSON_ArrayForEach(q, t) if (cJSON_IsString(q)) {
            size_t l = strlen(g->texte); snprintf(g->texte + l, sizeof g->texte - l, "%s%s", l ? "\n" : "", q->valuestring); } }
        if (g->titre[0] || g->texte[0]) nguide++;
    }
    if (j) cJSON_Delete(j);
    if (!nguide) {
        snprintf(GUIDE[0].titre, sizeof GUIDE[0].titre, "Guide du joueur");
        snprintf(GUIDE[0].texte, sizeof GUIDE[0].texte, "Le guide arrive avec le contenu du NAS.");
        nguide = 1;
    }
}
static int guideNbPara(const char *s) { int n = 1; for (; *s; s++) n += *s == '\n'; return n; }
static const char *guideDepuis(const char *s, int n) { while (n > 0 && *s) { if (*s++ == '\n') n--; } return s; }
static void guidePageMaj(int retour) {
    if (retour) { optRevenir(OPT_GUIDE); return; }
    if (MN.sel != guideVu) { guideVu = MN.sel; guideHaut = 0; }
    int np = guideNbPara(GUIDE[MN.sel % nguide].texte);
    if ((IN.droite || IN.a) && guideHaut < np - 1) guideHaut++;
    if (IN.gauche && guideHaut > 0) guideHaut--;
}

/* le nombre de lignes de la page (pour se déplacer) */
static int pageLignes(void) {
    switch (MN.page) {
    case PG_MENU: return NMENU;
    case PG_EQUIPE: return P.n;
    case PG_SAC: return MN.cible >= 0 ? P.n : sacLignes();
    case PG_DEX: return NESP;
    case PG_OPTIONS: return optLignes();
    case PG_QUALITE: return NQUALITE;
    case PG_VOYAGE: return nbVoyages();
    case PG_QUIJOUE: return EL.vNtous + 1;
    case PG_DUO: return duoLignes();
    case PG_GUIDE: return nguide;
    case PG_BADGES: histoireCharger(); return NBADGES;
    case PG_TOUCHES: return ACT_N + 1;
    case PG_NAS: return 1;
    case PG_APPARENCE: return grLignes();
    case PG_TENUES: return tenuesLignes();
    case PG_FERME: return fermeLignes();
    case PG_TRANSPORT: return transportsLignes();
    case PG_EVENEMENT: return evtLignes();
    case PG_MUSEE: return museeLignes();
    case PG_APERCU: return apercuNbAnims();
    case PG_FLUIDITE: return fluiditeLignes();
    case PG_BOUTIQUE: return MN.marchand ? MN.marchand->nvend : 0;
    default: return vieLignes();
    }
}
/* la géométrie des listes et du menu (la même pour la mise à jour et le dessin) : menus2d.h, d'après la toile d'Animone 2D */
static void listeZone(float *x, float *y, float *w, float *h); static void retourZone(float *x, float *y, float *w, float *h);
static int lignesVues(void); static float dxEcart(void); static void dexCase(int k, float *x, float *y, float *w, float *h);
#define LIGNES_VUES lignesVues()
static void menuPrincipalMaj(void); static void menuPrincipalDessiner(void); static void menuRemettre(void);
static void tactileMaj(void); static void tactileDessiner(void); static int tacBoutonSeul(void);   /* tactile.h : les boutons des pages au doigt */
static int badgeTouche(void);
static void sacOngletsMaj(void); static void sacDessiner(void); static void sacOnglet(int c);
static void equipeDessiner(void); static void ficheGrandDessiner(void); static void dexDessiner(void); static void badgesDessiner(void); static void menuMessage(void);
#define DEX_COLONNES 5
#define DEX_PAGE (DEX_COLONNES * 4)
/* l'Animopédia : la page d'après (1) ou d'avant (-1) ; la case choisie garde sa place */
static void dexTourner(int d) {
    int place = MN.sel - MN.premier, p = MN.premier / DEX_PAGE + (d < 0 && MN.premier % DEX_PAGE ? 0 : d), der = (NESP - 1) / DEX_PAGE;
    p = p < 0 ? 0 : p > der ? der : p; MN.premier = p * DEX_PAGE; MN.sel = MN.premier + place;
    if (MN.sel >= NESP) MN.sel = NESP - 1;
}
/* mettre un Animone en tête : c'est lui qui suit le joueur et qui commence les combats */
static void equipeEnTete(int i) {
    if (i <= 0 || i >= P.n) return;
    Mon t = P.equipe[0]; P.equipe[0] = P.equipe[i]; P.equipe[i] = t;
    if (M.montureQui == i) M.montureQui = 0; else if (M.montureQui == 0) M.montureQui = i;      /* notre monture reste la même */
    snprintf(MN.msg, sizeof MN.msg, "%s est en tête de l'équipe !", P.equipe[0].surnom); MN.msgT = 2;
}
static void voyager(const char *id) {
    mondeEntrer(id, 1.5f, 1.5f); if (strcmp(C.id, id)) return;
    int cx = C.aDepart ? (int)C.departX : C.L / 2, cz = C.aDepart ? (int)C.departZ : C.H / 2;   /* une case libre près du départ */
    for (int r = 0; r < CARTE_MAX; r++) for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
        int x = cx + dx, z = cz + dz;
        if ((abs(dx) != r && abs(dz) != r) || x < 0 || z < 0 || x >= C.L || z >= C.H || C.bloque[z][x]) continue;
        int pass = 0; for (int i = 0; i < C.npass; i++) if (C.pass[i].x == x && C.pass[i].y == z) pass = 1;
        if (pass) continue;
        M.x = x + .5f; M.z = z + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = x; M.caseZ = z; M.suiv = v3(M.x, M.y, M.z + .8f); M.ntrace = 0;
        P.x = M.x; P.z = M.z; return;
    }
}

static void albumOuvrir(void);   /* album.h */
static int menuRevenir(int quoi) { if (MENU_VERS != quoi) return 0; MENU_VERS = -1; pageOuvrir(PG_MENU); MN.sel = menuIdx(quoi); return 1; }
/* une ligne du menu choisie (la barre ou le tiroir, menus2d.h) */
static void menuChoisir(int quoi) {
    MENU_VERS = quoi;
    switch (quoi) {
    case MN_EQUIPE: compter("ouvrir-equipe", 1); pageOuvrir(PG_EQUIPE); break;     /* les compteurs : pour les tutoriels (tutos.h) */
    case MN_SAC: compter("ouvrir-sac", 1); pageOuvrir(PG_SAC); sacOnglet(0); break;
    case MN_DEX: compter("ouvrir-pedia", 1); pageOuvrir(PG_DEX); break;
    case MN_CARNET: compter("ouvrir-carnet", 1); MN.page = PG_AUCUNE; carnetOuvrir(); break;
    case MN_CARTE: compter("ouvrir-carte", 1); carteMondeOuvrir(); break;
    case MN_VIE: pageOuvrir(PG_VIE); break;
    case MN_CARTES: MN.page = PG_AUCUNE; duelOuvrir(SUB_MENU_); break;      /* le Duel d'Animones (duel.h) */
    case MN_DECORER: MN.page = PG_AUCUNE; decorOuvrir(); break;
    case MN_MONTURE: montureOuvrir(); break;      /* qui nous porte, les selles (transports.h) */
    case MN_QUIJOUE: pageOuvrir(PG_QUIJOUE); break;
    case MN_DUO: duoOuvrir(); break;
    case MN_OPTIONS: pageOuvrir(PG_OPTIONS); break;
    case MN_APPARENCE: grOuvrir(); break;               /* coiffure, vêtements, chaussures, chapeau, accessoire, couleurs (garde_robe.h) */
    case MN_SAUVER: P.x = M.x; P.z = M.z; P.angle = M.angle; infoBreve(sauvegarder() ? "Partie sauvegardée !" : "La sauvegarde a échoué"); MN.page = PG_AUCUNE; break;
    case MN_VIVANT: pageOuvrir(PG_AVENTURES); break;                        /* le monde vivant (vivant.h) */
    case MN_COMPET: compter("ouvrir-competences", 1); pageOuvrir(PG_COMPET); break;
    case MN_COLLEC: compter("ouvrir-collections", 1); pageOuvrir(PG_COLLEC); break;
    case MN_SUCCES: compter("ouvrir-succes", 1); pageOuvrir(PG_SUCCES); break;
    case MN_ALBUM: albumOuvrir(); break;
    case MN_RECETTES: carnetRecettesOuvrir(0); break;
    case MN_EVENEMENT: evtPageOuvrir(); break;
    case MN_NATURE: museeOuvrir(0); break;
    case MN_BADGES: histoireCharger(); pageOuvrir(PG_BADGES); break;
    default: MN.page = PG_AUCUNE;
    }
}
/* les pages de la vie au village reviennent à « PG_VIE » (la ligne MN.sel) : c'est maintenant le menu, sur la bonne case */
static void menuDepuisVie(void) {
    if (MN.page != PG_VIE) return;
    static const int V2M[10] = {MN_EQUIPE, MN_COMPET, MN_COLLEC, MN_ALBUM, MN_VIVANT, MN_SUCCES, MN_SUCCES, MN_SUCCES, MN_OPTIONS, MN_VIVANT};
    int s = MN.sel; pageOuvrir(PG_MENU); MN.sel = menuIdx(V2M[(s < 0 ? 0 : s) % 10]);
}
/* ---------------------------------------------------------------- chaque image */
static int aventuresTouches(void);   /* vivant.h : le code trésor */
static void menusMaj(float dt) {
    if (MN.msgT > 0) MN.msgT -= dt;
    menuDepuisVie();
    if (MN.page == PG_MENU) { menuPrincipalMaj(); return; }          /* la barre et le tiroir (menus2d.h) */
    tactileMaj();                                    /* les boutons de la page, balayer (tactile.h) */
    if (!(IN.b || IN.menu) && aventuresTouches()) return;
    if ((IN.lb || IN.rb) && (MN.page == PG_SUCCES || MN.page == PG_SAISON || MN.page == PG_TITRES)) {   /* comme les onglets des Succès d'Animone 2D */
        static const int PS[3] = {PG_SUCCES, PG_TITRES, PG_SAISON}; int k = MN.page == PG_SUCCES ? 0 : MN.page == PG_TITRES ? 1 : 2;
        pageOuvrir(PS[(k + (IN.rb ? 1 : 2)) % 3]); return; }
    sacOngletsMaj();                                 /* le sac : ses poches (menus2d.h) */
    int n = pageLignes(), retour = IN.b || IN.menu;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    if (TACTILE && MN.page != PG_CARTE) { float rx, ry, rw, rh; retourZone(&rx, &ry, &rw, &rh); if (touche(rx, ry, rw, rh)) { retour = 1; IN.tap = 0; } }
    int grille = MN.page == PG_DEX, col = DEX_COLONNES;
    if (n) {
        if (grille) {
            if (IN.lb || IN.rb) dexTourner(IN.rb ? 1 : -1);
            if (IN.gauche && MN.sel > 0) MN.sel--;
            if (IN.droite && MN.sel + 1 < n) MN.sel++;
            if (IN.haut && MN.sel >= col) MN.sel -= col;
            if (IN.bas && MN.sel + col < n) MN.sel += col;
        } else {
            if (IN.haut) MN.sel = (MN.sel + n - 1) % n;
            if (IN.bas) MN.sel = (MN.sel + 1) % n;
        }
        if (MN.sel >= n) MN.sel = n - 1;
        int vues = grille ? col * 4 : LIGNES_VUES, ligne = grille ? MN.sel / col * col : MN.sel;
        int d = TACTILE && n > vues && MN.page != PG_BADGES && MN.page != PG_TRESOR && MN.page != PG_CARTE ? glisseLignes((grille ? 90 : 62) * ECH) : 0;
        if (d) {     /* au doigt : glisser fait défiler la liste ou l'Animopédia (la ligne choisie suit) */
            int un = grille ? col : 1, max = grille ? ((n + col - 1) / col - 4) * col : n - vues, p = MN.premier - d * un;
            if (max < MN.premier) max = MN.premier;           /* (la dernière page de l'Animopédia n'est pas pleine) */
            MN.premier = p < 0 ? 0 : p > max ? max : p;
            if (MN.sel < MN.premier) MN.sel = grille ? MN.premier + MN.sel % col : MN.premier;
            if (MN.sel >= MN.premier + vues) MN.sel = grille ? MN.premier + vues - col + MN.sel % col : MN.premier + vues - 1;
            if (MN.sel >= n) MN.sel = n - 1;
            ligne = grille ? MN.sel / col * col : MN.sel;
        }
        if (ligne < MN.premier) MN.premier = ligne;
        if (ligne >= MN.premier + vues) MN.premier = grille ? ligne - col * 3 : ligne - vues + 1;
    }
    if (IN.tap && MN.page != PG_FICHE && MN.page != PG_RANCH && MN.page != PG_TRESOR && MN.page != PG_NAS && MN.page != PG_CARTE) {      /* (le ranch a deux colonnes : vie.h) */      /* au doigt : une ligne (ou une case de l'Animodex) */
        int touchee = -1;
        if (grille) { for (int k = 0; k < col * 4; k++) { float bx, by, bw, bh; dexCase(k, &bx, &by, &bw, &bh); if (touche(bx, by, bw, bh)) touchee = MN.premier + k; } }
        else if (MN.page == PG_BADGES) touchee = badgeTouche();
        else for (int k = 0; k < LIGNES_VUES; k++) if (touche(lx, ly + k * (lh + 6 * ECH), lw, lh)) touchee = MN.premier + k;
        /* une ligne : un premier toucher la choisit, un deuxième agit (sauf là où seul le bouton agit : tactile.h) */
        if (touchee >= 0 && touchee < n) { if (touchee == MN.sel && !(TACTILE && tacBoutonSeul())) IN.a = 1; MN.sel = touchee; }
        else if (TACTILE) {}                  /* au doigt : le bouton Retour (un toucher au bord de l'écran ne ferme plus la page) */
        else if (IN.tx < 60 * ECH || IN.tx > ECR_L - 60 * ECH || IN.ty < 40 * ECH || IN.ty > ECR_H - 40 * ECH) retour = 1;   /* en dehors du panneau */
    }
    if (MN.page == PG_CARTE) { carteMondeMaj(dt); return; }
    switch (MN.page) {
    case PG_BADGES:
        if ((IN.lb || IN.rb) && NBADGES) {      /* la région suivante (les badges sont rangés par région) */
            int d = IN.rb ? 1 : -1, i = MN.sel, r = BADGES[MN.sel].region; do i = (i + d + NBADGES) % NBADGES; while (BADGES[i].region == r && i != MN.sel);
            r = BADGES[i].region; while (i > 0 && BADGES[i - 1].region == r) i--; MN.sel = i; }
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_BADGES); }
        return;
    case PG_EQUIPE:
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_EQUIPE); return; }
        if (IN.a && P.n) { MN.fiche = MN.sel; MN.page = PG_FICHE; }
        if (IN.y) reserveOuvrir(1);          /* la réserve (vie.h) */
        return;
    case PG_FICHE:
        if (IN.tap && !TACTILE) { float bx, by, bw, bh; ficheCarnetBouton(&bx, &by, &bw, &bh); if (touche(bx, by, bw, bh)) { ficheCarnet ^= 1; return; } }
        if (retour || (IN.tap && !TACTILE)) { MN.page = PG_EQUIPE; MN.sel = MN.fiche; ficheCarnet = 0; return; }
        if (IN.haut || IN.bas) { ficheCarnet ^= 1; return; }      /* le carnet de vie (vivant.h) */
        if (IN.gauche) MN.fiche = (MN.fiche + P.n - 1) % P.n;
        if (IN.droite) MN.fiche = (MN.fiche + 1) % P.n;
        if (IN.y && P.equipe[MN.fiche].tenu[0]) {     /* reprendre l'objet tenu */
            Mon *m = &P.equipe[MN.fiche]; sacAjouter(m->tenu, 1); snprintf(MN.msg, sizeof MN.msg, "Tu reprends %s à %s.", objetNom(m->tenu), m->surnom); MN.msgT = 2; m->tenu[0] = 0; return;
        }
        if (IN.a && MN.fiche > 0) { equipeEnTete(MN.fiche); MN.fiche = 0; }
        return;
    case PG_SAC:
        if (MN.cible >= 0) {             /* choisir l'Animone à soigner */
            if (retour) { MN.sel = MN.cible; MN.cible = -1; return; }
            if (IN.a) { const char *id = sacId(MN.cible); char garde[32]; snprintf(garde, sizeof garde, "%s", id);
                        sacUtiliser(garde, &P.equipe[MN.sel]); if (sacCompte(garde) <= 0) { MN.cible = -1; MN.sel = 0; } }
            return;
        }
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_SAC); return; }
        if (IN.a) {
            const char *id = sacId(MN.sel);
            if (MN.sel == 0 || !strcmp(jstr(objetDe(id), "type", ""), "capture")) { snprintf(MN.msg, sizeof MN.msg, "Les Bulles se lancent pendant un combat."); MN.msgT = 2; }
            else if (!strcmp(jstr(objetDe(id), "type", ""), "repousse")) {     /* le Répulsif : plus de rencontres pendant N pas */
                int n = (int)jnum(objetDe(id), "pas", 100); P.repousse = n > 0 ? n : 100; sacAjouter(id, -1);
                snprintf(MN.msg, sizeof MN.msg, "Plus d'Animones sauvages pendant %d pas.", P.repousse); MN.msgT = 2.5f; }
            else if (!strcmp(jstr(objetDe(id), "type", ""), "plat")) platManger(id);     /* un plat (vie.h) */
            else if (sacUtilisable(id) && P.n) { MN.cible = MN.sel; MN.sel = 0; }
            else { snprintf(MN.msg, sizeof MN.msg, "%s ne s'utilise pas ici.", objetNom(id)); MN.msgT = 2; }
        }
        return;
    case PG_DEX:
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_DEX); return; }
        if (IN.a) { if (dexVu(MN.sel)) apercuOuvrir(MN.sel); else { snprintf(MN.msg, sizeof MN.msg, "Tu ne l'as pas encore rencontré."); MN.msgT = 2; } }      /* en grand, en 3D */
        return;
    case PG_APERCU: apercuPageMaj(dt, retour); return;
    case PG_FLUIDITE: fluiditeMaj(dt, retour); return;
    case PG_QUALITE:
        if (retour || (IN.a && MN.sel == NQUALITE - 1)) { optionsSauver(); optRevenir(OPT_QUALITE); return; }      /* fall through */
    case PG_OPTIONS: {
        if (retour) { optionsSauver(); if (ETAT == E_TITRE) { MN.page = PG_AUCUNE; return; } pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_OPTIONS); return; }
        int change = IN.a || IN.gauche || IN.droite, sens = IN.gauche ? -1 : 1;
        if (!change) return;
        switch (optDe(MN.sel)) {
        case OPT_QUALITE: if (IN.a) pageOuvrir(PG_QUALITE); return;
        case OPT_PREREGLAGE: { int k = prereglage(); prereglageMettre(k < 0 ? 0 : (k + 3 + sens) % 3); break; }
        case OPT_PERSOS: PERSO_DETAIL = (PERSO_DETAIL + 3 + (IN.a ? -1 : sens)) % 3; break;
        case 0: OPT.ips = !OPT.ips; break;
        case 1: OPT.texte = (OPT.texte + 3 + sens) % 3; break;
        case 2: OPT.rencontres = !OPT.rencontres; break;
        case 3: OPT.inverser = !OPT.inverser; break;
        case 4: diffRegler((diffIdx() + DIFF_N + sens) % DIFF_N); break;      /* la difficulté (un drapeau de la partie) */
        case 5: if (aDrap("tuto:non")) oterDrap("tuto:non"); else poserDrap("tuto:non"); break;   /* les tutoriels (tutos.h) : un drapeau de la partie */
        case 6: OPT.mus = (int)clampf((float)(OPT.mus + (IN.a ? (OPT.mus >= 10 ? -10 : 1) : sens)), 0, 10); optionsAppliquer(); break;
        case 7: OPT.fx = (int)clampf((float)(OPT.fx + (IN.a ? (OPT.fx >= 10 ? -10 : 1) : sens)), 0, 10); optionsAppliquer(); sfx_ok(); break;
        case 8: sonsPas = !sonsPas; if (sonsPas) sfx_pas(0); break;
        case 9: vibreOn = !vibreOn; if (vibreOn) vibrer(0.6f, 0.2f); break;
        case 10: vibreForce = clampf(vibreForce + (IN.a ? (vibreForce >= .99f ? -0.9f : 0.1f) : sens * 0.1f), 0.1f, 1); vibrer(0.6f, 0.2f); break;
        case 11: OPT.rapide = !OPT.rapide; break;
        case OPT_LISSAGE: { static const int L[3] = {4, 2, 0}; int i = LISSAGE == 4 ? 0 : LISSAGE == 2 ? 1 : 2; LISSAGE = L[(i + (IN.a ? 1 : sens) + 3) % 3]; }   /* 4x, 2x, sans (au prochain lancement) */
            snprintf(MN.msg, sizeof MN.msg, "Le lissage changera au prochain lancement du jeu."); MN.msgT = 2.5f; break;
        case 13: OPT_OMBRES = (OPT_OMBRES + 3 + (IN.a ? -1 : sens)) % 3; break;       /* vraies ombres (eclairage.h) : partout, décor, rondes */
        case 14: OPT_LUMIERES = !OPT_LUMIERES; break;
        case 15: OPT.grand = !UI_GRAND; break;
        case 16: GAUCHER_OPT = !GAUCHER_OPT; break;
        case OPT_GUIDE: if (IN.a) { guideCharger(); pageOuvrir(PG_GUIDE); } return;
        case OPT_TOUCHES: if (IN.a) { toucheAttend = -1; pageOuvrir(PG_TOUCHES); } return;
        case OPT_NAS: if (IN.a) { nasSaisieOuvrir(); } return;
        case 20: if (IN.a) { P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder(); optionsSauver(); MN.page = PG_AUCUNE; titreEntrer(); } return;
        case OPT_VOYAGE: if (IN.a) pageOuvrir(PG_VOYAGE); return;
        case OPT_NGPLUS: if (IN.a) { optionsSauver(); MN.page = PG_AUCUNE; ngProposer(); } return;   /* comme les options d'Animone 2D */
        case OPT_VENT: NAT_VENT = !NAT_VENT; break;
        case OPT_NATURE: NAT_QUAL = (NAT_QUAL + 4 + sens) % 4; NAT_AUTO = NQ_HAUTE; break;
        case OPT_BRUME: NAT_BRUME = (NAT_BRUME + 4 + sens) % 4; break;
        case OPT_CARTES3D: CARTES3D_OPT = (CARTES3D_OPT + 3 + (IN.a ? -1 : sens)) % 3; break;
        case OPT_AMBIANCE: AMB_OPT = (int)clampf((float)(AMB_OPT + (IN.a ? (AMB_OPT >= 10 ? -10 : 1) : sens)), 0, 10); break;
        case OPT_FLUIDITE: if (IN.a) pageOuvrir(PG_FLUIDITE); return;
        case OPT_SAISON: SAISON_OPT = !SAISON_OPT; SAISON_RELIRE = 1; break;
        default: if (IN.a) { optionsSauver(); if (ETAT == E_TITRE) { MN.page = PG_AUCUNE; return; } pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_OPTIONS); } return;
        }
        optionsAppliquer(); optionsSauver();
        return; }
    case PG_QUIJOUE:
        if (IN.a && MN.sel > 0) { multiRejoindre(MN.sel - 1); return; }     /* rejoindre un ami (multi.h) */
        if (retour || IN.a) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_QUIJOUE); }
        return;
    case PG_DUO: duoPageMaj(retour); return;
    case PG_GUIDE: guidePageMaj(retour); return;
    case PG_TOUCHES: touchesPageMaj(retour); return;
    case PG_NAS: nasPageMaj(retour); return;
    case PG_APPARENCE: grPageMaj(retour); return;
    case PG_TENUES: tenuesPageMaj(retour); return;
    case PG_FERME: fermePageMaj(retour); return;
    case PG_TRANSPORT: transportsPageMaj(retour); return;
    case PG_EVENEMENT: evtPageMaj(retour); return;
    case PG_MUSEE: museePageMaj(retour); return;
    case PG_VOYAGE:
        if (retour) { pageOuvrir(PG_OPTIONS); MN.sel = OPT_VOYAGE; return; }
        if (IN.a) { cJSON *c = cJSON_GetArrayItem(MN.cartes, MN.sel); MN.page = PG_AUCUNE; voyager(jstr(c, "id", "bourg-trefle")); sauvegarder(); }
        return;
    case PG_BOUTIQUE: {
        if (retour) { MN.page = PG_AUCUNE; M.nlignes = 0; dire(MN.marchand ? "Merci, à bientôt !" : "À bientôt !"); return; }
        if (!IN.a || !MN.marchand) return;
        const char *id = MN.marchand->vend[MN.sel]; int prix = btqPrix(MN.marchand, MN.sel); const char *jt = btqJeton(MN.marchand);
        if (prix < 0) prix = prixBoutique(id);   /* une remise du calendrier (fetes.h) ; sinon le prix de la Boutique des Exploits, du marchand ambulant */
        if (!strcmp(id, TENUES_LIGNE)) { tenuesOuvrir(); return; }
        if (!strcmp(id, "booster-duel")) { MN.page = PG_AUCUNE; duelMagasin(SUB_BOUTIQUE_); return; }   /* le magasin de boosters du Duel (duel.h) */
        if (!objetDe(id) || prix <= 0) { snprintf(MN.msg, sizeof MN.msg, "Ce n'est pas à vendre."); }
        else if (jt && sacCompte(jt) < prix) snprintf(MN.msg, sizeof MN.msg, "Il te manque %d %s.", prix - sacCompte(jt), objetNom(jt));
        else if (jt) { sfx_achat(); sacAjouter(jt, -prix); sacAjouter(id, 1); compter("acheter", 1); snprintf(MN.msg, sizeof MN.msg, "Tu échanges 1 x %s.", objetNom(id)); }
        else if (P.argent < prix) snprintf(MN.msg, sizeof MN.msg, "Il te manque %d pièces.", prix - P.argent);
        else { sfx_achat(); P.argent -= prix; sacAjouter(id, 1); compter("acheter", 1); snprintf(MN.msg, sizeof MN.msg, "Tu achètes 1 x %s.", objetNom(id)); }
        MN.msgT = 2;
        return; }
    default: vieMajPage(retour); return;
    }
}

/* ---------------------------------------------------------------- dessin : les pièces communes des pages sont dans menus2d.h (comme Animone 2D) */
static void ligneListe(int k, int sel, const char *g, const char *d); static void defilement(int n);
static void barre(float x, float y, float w, float h, float f, unsigned c); static void pastillesTypes(Espece *e, float x, float y);
static void cadre(const char *titre); static void aide(const char *t); static void ficheDessiner(Mon *m, float x, float y, float w);
static void ligneFond(float x, float y, float w, float h, int sel);

static float guideBas(void);     /* le bas du panneau de droite (menus2d.h) */
static void guidePageDessiner(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx;
    cadre("Guide du joueur");
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < nguide; k++) ligneListe(k, MN.premier + k == MN.sel, GUIDE[MN.premier + k].titre, "");
    GuideSec *g = &GUIDE[MN.sel % nguide]; char b[2400]; int np = guideNbPara(g->texte);
    snprintf(b, sizeof b, "%s", guideDepuis(g->texte, guideHaut));
    /* un paragraphe après l'autre, tant qu'il y a la place au-dessus du compteur (et des boutons, au doigt) */
    float t = 21 * ECH, bas = guideBas() - 26 * ECH, y = ly;
    for (char *p = b; p; ) {
        char *fin = strchr(p, '\n'); if (fin) *fin = 0;
        int nl = texteBloc(p, dx, y, dw, t, C4(0x3a2a1c, 0));              /* sans couleur : juste pour compter les lignes */
        if (p != b && y + nl * t * 1.3f > bas) break;
        texteBloc(p, dx, y, dw, t, C4(0x3a2a1c, 1)); y += nl * t * 1.3f + 8 * ECH; p = fin ? fin + 1 : NULL;
    }
    if (np > 1) { char c[48]; snprintf(c, sizeof c, "paragraphe %d / %d", guideHaut + 1, np); texte(c, dx, bas + 4 * ECH, 18 * ECH, C4(0x8a5a2b, 1)); }
    aide("Haut / bas : rubrique    A ou droite : la suite    gauche : revenir    B : retour");
}
static void menusDessiner(void) {
    if (!MN.page) return;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); char b[160];
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx;     /* la colonne de droite (détails) */
    menuDepuisVie();
    if (MN.page == PG_CARTE) { carteMondeDessiner(); return; }
    switch (MN.page) {
    case PG_MENU: menuPrincipalDessiner(); break;          /* la barre, le tiroir, la carte du joueur (menus2d.h) */
    case PG_EQUIPE: equipeDessiner(); aide("A : la fiche    Y : la réserve    B : retour"); break;
    case PG_FICHE: ficheGrandDessiner(); break;
    case PG_BADGES: badgesDessiner(); break;
    case PG_SAC: {
        if (MN.cible < 0) { sacDessiner(); break; }      /* le sac et ses poches, comme Animone 2D (menus2d.h) */
        cadre(MN.cible >= 0 ? "Sur quel Animone ?" : "Sac");
        int n = pageLignes();
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
            int i = MN.premier + k;
            if (MN.cible >= 0) { Mon *m = &P.equipe[i]; snprintf(b, sizeof b, "%d/%d PV", m->pv, m->pvmax); ligneEsp(m->esp); ligneListe(k, i == MN.sel, m->surnom, b); }
            else { const char *id = sacId(i); snprintf(b, sizeof b, "x %d", sacCompte(id)); ligneListe(k, i == MN.sel, i == 0 ? "Bulle" : objetNom(id), b); }
        }
        if (n <= 1 && MN.cible < 0) texte("Ton sac est presque vide : ouvre les coffres, cueille des baies, va en boutique !", lx, ly + 80 * ECH, 19 * ECH, C4(0x6c7f5f, 1));
        { const char *id = sacId(MN.cible >= 0 ? MN.cible : MN.sel); snprintf(b, sizeof b, "tu en as %d", sacCompte(id)); pageObjet(id, NULL, b, NULL); }
        aide(MN.cible >= 0 ? "A : utiliser    B : retour" : "A : utiliser    B : retour");
        break; }
    case PG_DEX: dexDessiner(); break;
    case PG_QUALITE: case PG_OPTIONS: {
        int qual = MN.page == PG_QUALITE, no = pageLignes(); cadre(qual ? "Qualité des graphismes" : ETAT == E_TITRE ? "Réglages" : "Options");
        const char *TXT[3] = {"Lente", "Normale", "Rapide"};
        char vMus[8], vFx[8], vAmb[8]; snprintf(vAmb, sizeof vAmb, "%d / 10", AMB_OPT); char vVib[8], vLis[24]; if (LISSAGE == LISSAGE_OBTENU) snprintf(vLis, sizeof vLis, LISSAGE ? "%dx" : "Non", LISSAGE); else snprintf(vLis, sizeof vLis, LISSAGE ? "%dx (relancer)" : "Non (relancer)", LISSAGE); snprintf(vMus, sizeof vMus, "%d / 10", OPT.mus); snprintf(vFx, sizeof vFx, "%d / 10", OPT.fx); snprintf(vVib, sizeof vVib, "%d / 10", (int)(vibreForce * 10 + .5f));
        static const char *PRN[3] = {"Au maximum", "Équilibrés", "Fluides"}, *PDN[3] = {"Légers", "Équilibrés", "Maximum"};
        static const char *QN[4] = {"Automatique", "Tous", "Moyens", "Légers"}, *BN[4] = {"Normal", "Léger", "Proche (plus fluide)", "Aucun"};
        const char *val[NOPT] = {OPT.ips ? "Oui" : "Non", TXT[OPT.texte], OPT.rencontres ? "Oui" : "Non", OPT.inverser ? "Oui" : "Non", DIFF_NOMS[diffIdx()], aDrap("tuto:non") ? "Non" : "Oui", vMus, vFx, sonsPas ? "Oui" : "Non", vibreOn ? "Oui" : "Non", vVib, OPT.rapide ? "Rapides x2" : "Normaux", vLis, OPT_OMBRES == 2 ? "Partout" : OPT_OMBRES ? "Décor seulement" : "Simples", OPT_LUMIERES ? "Oui" : "Non", UI_GRAND ? "Grande" : "Normale", GAUCHER_OPT ? "Gaucher" : "Droitier", "", "", NAS.adresse[0] ? NAS.adresse : "(aucune)", "", "", ngPossible() ? "possible !" : "", "", SAISON_OPT ? "Oui" : "Non", NAT_VENT ? "Au vent" : "Immobiles", QN[NAT_QUAL], BN[NAT_BRUME], CARTES3D_OPT == 2 ? "Toutes" : CARTES3D_OPT ? "Cartes posées" : "Aucune", vAmb, "", prereglage() < 0 ? "Personnalisés" : PRN[prereglage()], PDN[PERSO_DETAIL], ""};
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < no; k++) { int i = MN.premier + k, o = optDe(i); ligneListe(k, i == MN.sel, OPT_NOMS[o], val[o]); }
        defilement(no);
        static const char *AIDE[NOPT] = {"Montre en haut à gauche les images par seconde et ce que dessine la console (comme le bouton « - »).",
            "La vitesse des messages pendant les combats.", "Non : plus aucun Animone sauvage ne surgit des hautes herbes (pratique pour visiter).",
            "Le stick droit tourne la caméra dans l'autre sens.",
            "Facile : on reçoit moins de dégâts et on gagne plus. Défi : des adversaires plus forts et un niveau maximum selon les badges.",
            "Le Professeur Tilleul et les habitants t'expliquent le jeu pas à pas (notés dans ton carnet). Non : plus aucun nouveau tutoriel.", 
            "Le volume de la musique (0 : coupée).", "Le volume des bruitages et des cris des Animones (0 : coupés).", "Le bruit des pas quand on marche.",
            "La manette (ou le téléphone) vibre aux coups forts, aux captures, aux niveaux gagnés.", "La force des vibrations.",
            "Rapides : tout le combat va deux fois plus vite.", "Adoucit les bords des formes en 3D (surtout sur la télé). 4x : le plus lisse ; 2x ou Non : plus rapide. Change au prochain lancement du jeu.", "Partout : les maisons, les arbres, les personnages et les Animones ont une vraie ombre qui tourne avec le soleil. Décor seulement, puis Simples (des ronds) : plus rapide si le jeu ralentit.", "Le soir, les fenêtres, les lanternes, les feux et les lucioles éclairent autour d'eux. Non : plus rapide si le jeu ralentit.", "Grande : les menus et les textes sont plus gros (comme sur téléphone).", "Au doigt : gaucher met le bâton à droite et le bouton A à gauche.",
            "Comment jouer : tout ce qu'il faut savoir, chapitre par chapitre.", "Choisir le bouton de chaque action (valider, retour, menu, courir…).", "L'adresse du serveur d'Animone 3D sur le NAS (par défaut http://192.168.1.169:8886). Vide : l'adresse par défaut.", "Sauvegarde la partie, puis revient à l'écran titre.", "Aller tout de suite sur n'importe quelle carte de la Vallée, pour tester.",
            "Une fois la Ligue gagnée : recommencer l'histoire avec ses Animones (dans la réserve), son sac et ses médailles, contre des Animones plus forts.",
            "Mesure tous les modèles 3D sur cet appareil et liste ceux qui sont trop lourds.", "La neige en hiver, les feuilles mortes, les fleurs, les guirlandes de Noël… Non : le même décor toute l'année (un peu plus rapide).",
            "L'herbe, les fleurs et les arbres ondulent au vent et s'écartent quand on passe. Immobiles : un peu plus léger pour la console.",
            "Touffes d'herbe, reflets du décor dans l'eau, traces, animaux. Automatique : tout, puis moins si le jeu ralentit. Légers : le plus rapide.",
            "Normal : le lointain s'estompe doucement. Léger : on voit plus loin. Proche : le plus fluide, le lointain n'est pas dessiné. Aucun : pas de brouillard.",
            "Dans le Duel d'Animones, l'Animone sort de sa carte et montre son attaque. Cartes posées : seulement quand on joue une carte. Aucune : le duel tout en images, plus rapide.", "Le volume des oiseaux, du vent, de la pluie et des vagues (0 : coupés).",
            "Tous les réglages de l'image : personnages, ombres, lumières, herbe, brouillard… Tout est au maximum au départ ; à baisser seulement si le jeu ralentit.",
            "Règle toutes les lignes de cette page d'un coup, sauf le lissage. Au maximum : tout est dessiné. Fluides : le plus rapide. Tu peux ensuite changer chaque ligne.",
            "Maximum : les habitants, les joueurs et les Animones gardent tous leurs détails, de près comme de loin. Équilibrés : plus simples au loin. Légers : plus simples dès quelques mètres, et dans la foule.", ""};
        int o = optDe(MN.sel);
        pageObjet("ui:options", OPT_NOMS[o], val[o] && val[o][0] ? val[o] : "Réglage", o == NOPT - 1 && qual ? "Revenir aux options." : AIDE[o]);
        if (!qual && NAS.adresse[0]) { snprintf(b, sizeof b, "Serveur du NAS : %s (%s)", NAS.adresse, NAS.etat == NAS_A_JOUR ? "à jour" : NAS.etat == NAS_HORS_LIGNE ? "injoignable" : NAS.etat == NAS_INCOMPLET ? "incomplet" : NAS.etat == NAS_ANCIEN ? "plus ancien que le jeu : à mettre à jour" : "pas utilisé");
                              texteBloc(b, dx, guideBas() - 52 * ECH, dw - 20 * ECH, 17 * ECH, C4(0x8a5a2b, 1)); }
        aide("A, gauche ou droite : changer    B : retour");
        break; }
    case PG_QUIJOUE: {
        cadre("Qui joue ?");
        int n = EL.vNtous + 1;
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
            int i = MN.premier + k;
            if (i == 0) { snprintf(b, sizeof b, "%s (toi)", EL.nom); ligneListe(k, i == MN.sel, b, C.nom); }
            else { char d[64]; snprintf(d, sizeof d, "%s%s", EL.vTous[i - 1][1], EL.vTousIci[i - 1] ? " (ici)" : multiRejoignable(i - 1) ? "  ›" : ""); ligneListe(k, i == MN.sel, EL.vTous[i - 1][0], d); }
        }
        snprintf(b, sizeof b, n > 1 ? "%d joueurs en ligne" : "Tu es seul en ligne pour l'instant", n); texte(b, dx, ly, 22 * ECH, C4(0x8a5a2b, 1));
        texteBloc(EL.vHors ? "Le NAS ne répond pas : la liste reviendra avec lui." : "Les joueurs sur la même carte que toi se voient, avec l'Animone qui les suit.",
                  dx, ly + 40 * ECH, dw, 20 * ECH, C4(0x6c7f5f, 1));
        aide(MN.sel > 0 ? "A : le rejoindre    B : retour" : "B : retour");
        break; }
    case PG_DUO: duoPageDessiner(); break;
    case PG_GUIDE: guidePageDessiner(); break;
    case PG_TOUCHES: touchesPageDessiner(); break;
    case PG_NAS: nasPageDessiner(); break;
    case PG_APPARENCE: grPageDessiner(); break;
    case PG_TENUES: tenuesPageDessiner(); break;
    case PG_FERME: fermePageDessiner(); break;
    case PG_TRANSPORT: transportsPageDessiner(); break;
    case PG_EVENEMENT: evtPageDessiner(); break;
    case PG_MUSEE: museePageDessiner(); break;
    case PG_APERCU: apercuPageDessiner(); break;
    case PG_FLUIDITE: fluiditeDessiner(); break;
    case PG_VOYAGE: {
        cadre("Voyage rapide");
        int n = nbVoyages();
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
            cJSON *c = cJSON_GetArrayItem(MN.cartes, MN.premier + k);
            ligneListe(k, MN.premier + k == MN.sel, jstr(c, "nom", "?"), cJSON_IsTrue(cJSON_GetObjectItem(c, "interieur")) ? "intérieur" : "");
        }
        snprintf(b, sizeof b, "%d / %d", MN.sel + 1, n); texte(b, dx, ly, 22 * ECH, C4(0x8a5a2b, 1));
        texteBloc("Pour tester : le joueur arrive au départ de la carte (ou en son milieu). L'histoire et les drapeaux ne changent pas.", dx, ly + 40 * ECH, dw, 20 * ECH, C4(0x6c7f5f, 1));
        aide("A : y aller    B : retour");
        break; }
    case PG_BOUTIQUE: {
        cadre(MN.marchand ? MN.marchand->nom : "Boutique");
        int n = pageLignes();
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
            const char *id = MN.marchand->vend[MN.premier + k]; int pk = btqPrix(MN.marchand, MN.premier + k); const char *jt = btqJeton(MN.marchand);
            if (jt) snprintf(b, sizeof b, "%d jeton%s", pk, pk > 1 ? "s" : ""); else snprintf(b, sizeof b, "%d pièces", pk >= 0 ? pk : prixBoutique(id));
            if (!strcmp(id, TENUES_LIGNE)) { ligneIco("ui:apparence"); ligneListe(k, MN.premier + k == MN.sel, tenuesTitre(), "essayer"); continue; }
            if (!strcmp(id, "booster-duel")) { char nm[64]; int pr; duelBoosterInfo(0, nm, sizeof nm, &pr); snprintf(b, sizeof b, "dès %d pièces", pr); ligneIco(id); ligneListe(k, MN.premier + k == MN.sel, nm, b); continue; }
            ligneIco(id); ligneListe(k, MN.premier + k == MN.sel, objetNom(id), b);
        }
        if (n && !strcmp(MN.marchand->vend[MN.sel], TENUES_LIGNE)) {
            pageObjet("ui:apparence", tenuesTitre(), "Garde-robe", "Des vêtements, chapeaux et accessoires vendus seulement en ce moment. Essaie-les avant d'acheter : ils restent ensuite dans ta garde-robe."); }
        else if (n && !strcmp(MN.marchand->vend[MN.sel], "booster-duel"))
            pageObjet("ui:cartes", "Boosters de cartes", "Duel d'Animones", "Des sachets de cartes du Duel d'Animones : Standard, Élémentaire (un seul type) ou Premium.");
        else if (n) { const char *id = MN.marchand->vend[MN.sel], *jt = btqJeton(MN.marchand); int pk = btqPrix(MN.marchand, MN.sel), prix = pk >= 0 ? pk : prixBoutique(id), a = jt ? sacCompte(jt) : P.argent;
            snprintf(b, sizeof b, "Dans ton sac : %d", sacCompte(id)); float y = pageObjet(id, NULL, b, NULL);
            if (jt) snprintf(b, sizeof b, "%d jeton%s (tu en as %d)", prix, prix > 1 ? "s" : "", a); else snprintf(b, sizeof b, "%d pièces", prix);
            pageLigneIco(jt ? jt : "ui:piece", b, y + 14 * ECH, a >= prix ? 0x3d9a5a : 0xd9534f); }
        aide("A : acheter    B : partir");
        break; }
    default: vieDessinerPage(); break;
    }
    tactileDessiner();
    menuMessage();
}
