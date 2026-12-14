/* menus.h — les menus du jeu (bouton + / Menu) : équipe et fiche d'un Animone, sac (utiliser un objet), Animodex,
   carnet (histoire.h), options (gardées dans options.json), voyage rapide (pour tester), sauvegarder ; et les boutiques.
   Au doigt : toucher une ligne la choisit, toucher en dehors du panneau revient en arrière. */
#pragma once
/* vie.h : les pages de la vie au village */
static int vieLignes(void); static int vieMajPage(int retour); static int vieDessinerPage(void); static void reserveOuvrir(int depuisEquipe);
static void platManger(const char *id); static void boutiqueEnPlus(Habitant *h);
static int btqPrix(Habitant *h, int k); static const char *btqJeton(Habitant *h); static void btqFermer(void);   /* boutiques.h */
static int duelNbBoosters(void); static void duelBoosterInfo(int e, char *nom, size_t n, int *prix); static void duelMagasin(int retour); static void duelOuvrir(int retour);   /* duel.h */
enum { SUB_NONE_, SUB_MENU_, SUB_BOUTIQUE_ };     /* = SUB_NONE, SUB_MENU, SUB_BOUTIQUE (ecran2d.h) : où revenir en quittant le Duel */

/* ---------------------------------------------------------------- les options (options.json, dans les données) */
static void optionsAppliquer(void) { MESURES = OPT.ips; GAUCHER = GAUCHER_OPT; if (OPT.grand >= 0) UI_GRAND = OPT.grand; musVol = OPT.mus / 10.f; fxVol = OPT.fx / 10.f; MSG_DUREE = OPT.texte == 0 ? 2.4f : OPT.texte == 2 ? 0.9f : 1.6f; }
static void optionsCharger(void) {
    char *t = lireDonnee("options.json"); cJSON *j = t ? cJSON_Parse(t) : NULL; free(t);
    if (j) { OPT.ips = (int)jnum(j, "ips", 0); OPT.texte = (int)clampf((float)jnum(j, "texte", 1), 0, 2);
             OPT.rencontres = (int)jnum(j, "rencontres", 1); OPT.inverser = (int)jnum(j, "inverser", 0);
             OPT.mus = (int)clampf((float)jnum(j, "musique", 5), 0, 10); OPT.fx = (int)clampf((float)jnum(j, "bruitages", 8), 0, 10);   /* comme Animone 2D : 0,5 et 0,8 */
             sonsPas = jnum(j, "pas", 1) != 0; voixEcoute = jnum(j, "voixEcoute", 1) != 0; voixVol = clampf((float)jnum(j, "voixVol", 0.9), 0, 1); vibreOn = jnum(j, "vibre", 1) != 0; vibreForce = clampf((float)jnum(j, "vibreForce", 0.7), 0.1f, 1);
             OPT.rapide = jnum(j, "rapide", 0) != 0; OPT.grand = (int)jnum(j, "grand", -1); GAUCHER_OPT = jnum(j, "gaucher", 0) != 0;
             const cJSON *tc = cJSON_GetObjectItem(j, "touches");
             for (int k = 0; k < ACT_N; k++) { const cJSON *v = cJSON_GetArrayItem(tc, k); touches[k] = cJSON_IsNumber(v) && v->valueint >= 0 && v->valueint < BT_N ? v->valueint : ACT_DEFAUT[k]; }
             cJSON_Delete(j); }
    optionsAppliquer();
}
static void optionsSauver(void) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "ips", OPT.ips); cJSON_AddNumberToObject(j, "texte", OPT.texte);
    cJSON_AddNumberToObject(j, "rencontres", OPT.rencontres); cJSON_AddNumberToObject(j, "inverser", OPT.inverser);
    cJSON_AddNumberToObject(j, "musique", OPT.mus); cJSON_AddNumberToObject(j, "bruitages", OPT.fx); cJSON_AddNumberToObject(j, "pas", sonsPas); cJSON_AddNumberToObject(j, "voixEcoute", voixEcoute); cJSON_AddNumberToObject(j, "voixVol", voixVol);
    cJSON_AddNumberToObject(j, "rapide", OPT.rapide); cJSON_AddNumberToObject(j, "grand", OPT.grand); cJSON_AddNumberToObject(j, "gaucher", GAUCHER_OPT);
    cJSON_AddNumberToObject(j, "vibre", vibreOn); cJSON_AddNumberToObject(j, "vibreForce", vibreForce);
    { int perso = 0; for (int k = 0; k < ACT_N; k++) perso |= touches[k] != ACT_DEFAUT[k];
      if (perso) { cJSON *t = cJSON_AddArrayToObject(j, "touches"); for (int k = 0; k < ACT_N; k++) cJSON_AddItemToArray(t, cJSON_CreateNumber(touches[k])); } }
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
    cJSON *o = objetDe(id); const char *t = jstr(o, "type", ""); int pv = (int)jnum(o, "pv", 0), tout = cJSON_IsTrue(cJSON_GetObjectItem(o, "soigne")) || pv <= 0;
    char b[160]; int qui = (int)(m - P.equipe);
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
    if (!strcmp(t, "rappel")) {
        if (m->pv > 0) { snprintf(MN.msg, sizeof MN.msg, "%s n'est pas K.O.", m->surnom); MN.msgT = 2; return 0; }
        m->pv = m->pvmax * (pv > 0 ? pv : 50) / 100; if (m->pv < 1) m->pv = 1; m->etat = 0;
        snprintf(b, sizeof b, "%s se relève !", m->surnom);
    } else {
        if (m->pv <= 0) { snprintf(MN.msg, sizeof MN.msg, "%s est K.O. : il faut un objet qui relève.", m->surnom); MN.msgT = 2; return 0; }
        if (m->pv >= m->pvmax && !(tout && m->etat)) { snprintf(MN.msg, sizeof MN.msg, "%s est déjà en pleine forme.", m->surnom); MN.msgT = 2; return 0; }
        int avant = m->pv; m->pv = tout ? m->pvmax : m->pv + pv; if (m->pv > m->pvmax) m->pv = m->pvmax; if (tout) m->etat = 0;
        snprintf(b, sizeof b, "%s récupère %d PV.", m->surnom, m->pv - avant);
    }
    sacAjouter(id, -1); snprintf(MN.msg, sizeof MN.msg, "%s", b); MN.msgT = 2.5f;
    return 1;
}

/* ---------------------------------------------------------------- ouvrir, fermer */
static void menuRemettre(void);
static void menuOuvrir(void) { histoireCharger(); MN.page = PG_MENU; MN.sel = 0; MN.premier = 0; MN.cible = -1; menuRemettre(); }
static void pageOuvrir(int p) { MN.page = p; MN.sel = 0; MN.premier = 0; MN.cible = -1; }
static void boutiqueOuvrir(Habitant *h) { histoireCharger(); btqFermer(); boutiqueEnPlus(h); MN.marchand = h; pageOuvrir(PG_BOUTIQUE); }
static void carteMondeOuvrir(void); static void carteMondeMaj(float dt); static void carteMondeDessiner(void);   /* carte_monde.h */
static void voyager(const char *id);
/* le menu : ses lignes changent (« Monter » quand un Animone de l'équipe peut nous porter, comme Animone 2D) */
/* le carnet de vie (vivant.h) : dans la fiche, haut / bas ou le bouton en bas à droite */
static int ficheCarnet;
static void carnetDessiner(const Mon *m, float x, float y, float w);   /* vivant.h */
static void ficheCarnetBouton(float *x, float *y, float *w, float *h);   /* menus2d.h : sous la fiche, à droite */
enum { MN_EQUIPE, MN_SAC, MN_DEX, MN_CARNET, MN_CARTE, MN_VIE, MN_DECORER, MN_MONTURE, MN_QUIJOUE, MN_OPTIONS, MN_SAUVER, MN_FERMER, MN_CARTES, MN_DUO,
       MN_VIVANT, MN_COMPET, MN_BADGES, MN_COLLEC, MN_SUCCES, MN_ALBUM, MN_APPARENCE };
static void grOuvrir(void); static int grLignes(void); static void grPageMaj(int retour); static void grPageDessiner(void);   /* garde_robe.h : Mon apparence */
static int duoMenuVisible(void); static void duoOuvrir(void); static int duoLignes(void); static void duoPageMaj(int retour); static void duoPageDessiner(void);   /* multi.h */
static void multiRejoindre(int i); static int multiRejoignable(int i);
static int decorPossible(void); static void decorOuvrir(void);   /* maison.h */
/* le menu (comme Animone 2D, pensé pour le pouce) : une barre de 5 gros boutons en bas (Équipe, Sac, Carte, Carnet, Plus)
   et un tiroir à onglets (Village, Collection, Système) qu'ouvre « Plus » ; le dessin et les touchers : menus2d.h */
#define MN_PLUS 99
static const int MENU_BARRE[5] = {MN_EQUIPE, MN_SAC, MN_CARTE, MN_CARNET, MN_PLUS};
static int menuOngletListe(int t, int *l) {
    int n = 0;
    if (t == 0) {
        l[n++] = MN_VIVANT; l[n++] = MN_COMPET;
        if (decorPossible()) l[n++] = MN_DECORER;
        if (M.monture || (montureDispo() >= 0 && !C.interieur && !M.surf)) l[n++] = MN_MONTURE;
        if (EN_LIGNE) l[n++] = MN_QUIJOUE;
    } else if (t == 1) { l[n++] = MN_DEX; l[n++] = MN_BADGES; l[n++] = MN_COLLEC; l[n++] = MN_CARTES; l[n++] = MN_SUCCES; l[n++] = MN_ALBUM; }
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
    static const char *N[] = {"Équipe", "Sac", "Animodex", "Carnet", "Carte du monde", "Vie au village", "Décorer", "Monter", "Qui joue ?", "Options", "Sauvegarder", "Fermer", "Cartes", "Jouer à deux", "Aventures", "Compétences", "Badges", "Collections", "Succès", "Album photo", "Mon apparence"};
    return quoi == MN_MONTURE && M.monture ? "Descendre" : N[quoi];
}
#define NMENU menuListe((int[24]){0})
static const char *OPT_NOMS[] = {"Images par seconde à l'écran", "Vitesse du texte", "Rencontres dans les herbes", "Caméra inversée", "Difficulté", "Tutoriels", "Musique", "Bruitages", "Bruits de pas", "Vibrations", "Force des vibrations", "Tester le micro", "Messages vocaux", "Volume des voix", "Parler à", "Réécouter le dernier message", "Combats", "Taille de l'interface", "Main", "Guide du joueur", "Touches de la manette", "Adresse du NAS", "Revenir à l'écran titre", "Voyage rapide (pour tester)", "Nouvelle partie+", "Retour"};
static void micTestLancer(void); static const char *micEtat(void); static void vocVersSuivant(void); static void vocReecouter(void);
#define NOPT 26
#define OPT_NGPLUS 24
static int ngPossible(void); static void ngProposer(void);   /* progression.h */
#define OPT_VOYAGE 23
#define OPT_GUIDE 19
#define OPT_TOUCHES 20
#define OPT_NAS 21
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
    if (retour) { pageOuvrir(PG_OPTIONS); MN.sel = OPT_GUIDE; return; }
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
    case PG_OPTIONS: return NOPT;
    case PG_VOYAGE: return nbVoyages();
    case PG_QUIJOUE: return EL.vNtous + 1;
    case PG_DUO: return duoLignes();
    case PG_GUIDE: return nguide;
    case PG_BADGES: histoireCharger(); return NBADGES;
    case PG_TOUCHES: return ACT_N + 1;
    case PG_NAS: return 1;
    case PG_APPARENCE: return grLignes();
    case PG_BOUTIQUE: return MN.marchand ? MN.marchand->nvend : 0;
    default: return vieLignes();
    }
}
/* la géométrie des listes et du menu (la même pour la mise à jour et le dessin) : menus2d.h, d'après la toile d'Animone 2D */
static void listeZone(float *x, float *y, float *w, float *h); static void retourZone(float *x, float *y, float *w, float *h);
static int lignesVues(void); static float dxEcart(void); static void dexCase(int k, float *x, float *y, float *w, float *h);
#define LIGNES_VUES lignesVues()
static void menuPrincipalMaj(void); static void menuPrincipalDessiner(void); static void menuRemettre(void); static void equipeToucher(void);
static void sacOngletsMaj(void); static void sacDessiner(void); static void sacOnglet(int c);
static void equipeDessiner(void); static void ficheGrandDessiner(void); static void dexDessiner(void); static void badgesDessiner(void); static void menuMessage(void);
#define DEX_COLONNES 5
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
/* une ligne du menu choisie (la barre ou le tiroir, menus2d.h) */
static void menuChoisir(int quoi) {
    switch (quoi) {
    case MN_EQUIPE: compter("ouvrir-equipe", 1); pageOuvrir(PG_EQUIPE); break;     /* les compteurs : pour les tutoriels (tutos.h) */
    case MN_SAC: compter("ouvrir-sac", 1); pageOuvrir(PG_SAC); sacOnglet(0); break;
    case MN_DEX: compter("ouvrir-pedia", 1); pageOuvrir(PG_DEX); break;
    case MN_CARNET: compter("ouvrir-carnet", 1); MN.page = PG_AUCUNE; carnetOuvrir(); break;
    case MN_CARTE: compter("ouvrir-carte", 1); carteMondeOuvrir(); break;
    case MN_VIE: pageOuvrir(PG_VIE); break;
    case MN_CARTES: MN.page = PG_AUCUNE; duelOuvrir(SUB_MENU_); break;      /* le Duel d'Animones (duel.h) */
    case MN_DECORER: MN.page = PG_AUCUNE; decorOuvrir(); break;
    case MN_MONTURE: MN.page = PG_AUCUNE; montureBascule(); break;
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
    if (!(IN.b || IN.menu) && aventuresTouches()) return;
    if ((IN.lb || IN.rb) && (MN.page == PG_SUCCES || MN.page == PG_SAISON || MN.page == PG_TITRES)) {   /* comme les onglets des Succès d'Animone 2D */
        static const int PS[3] = {PG_SUCCES, PG_TITRES, PG_SAISON}; int k = MN.page == PG_SUCCES ? 0 : MN.page == PG_TITRES ? 1 : 2;
        pageOuvrir(PS[(k + (IN.rb ? 1 : 2)) % 3]); return; }
    if (MN.page == PG_EQUIPE) equipeToucher();
    sacOngletsMaj();                                 /* le sac : ses poches (menus2d.h) */
    int n = pageLignes(), retour = IN.b || IN.menu;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    if (TACTILE && MN.page != PG_CARTE) { float rx, ry, rw, rh; retourZone(&rx, &ry, &rw, &rh); if (touche(rx, ry, rw, rh)) { retour = 1; IN.tap = 0; } }
    int grille = MN.page == PG_DEX, col = DEX_COLONNES;
    if (n) {
        if (grille) {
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
        if (TACTILE && !grille && MN.page != PG_MENU && n > vues) {     /* au doigt : glisser fait défiler la liste (la ligne choisie suit) */
            static float acc; float pas = 62 * ECH; acc = IN.glisse ? acc + IN.glisse : 0;
            while (acc > pas && MN.premier > 0) { MN.premier--; acc -= pas; }
            while (acc < -pas && MN.premier + vues < n) { MN.premier++; acc += pas; }
            if (MN.sel < MN.premier) MN.sel = MN.premier;
            if (MN.sel >= MN.premier + vues) MN.sel = MN.premier + vues - 1;
            ligne = MN.sel;
        }
        if (ligne < MN.premier) MN.premier = ligne;
        if (ligne >= MN.premier + vues) MN.premier = grille ? ligne - col * 3 : ligne - vues + 1;
    }
    if (IN.tap && MN.page != PG_FICHE && MN.page != PG_RANCH && MN.page != PG_TRESOR) {      /* (le ranch a deux colonnes : vie.h) */      /* au doigt : une ligne (ou une case de l'Animodex) */
        int touchee = -1;
        if (grille) { for (int k = 0; k < col * 4; k++) { float bx, by, bw, bh; dexCase(k, &bx, &by, &bw, &bh); if (touche(bx, by, bw, bh)) touchee = MN.premier + k; } }
        else for (int k = 0; k < LIGNES_VUES; k++) if (touche(lx, ly + k * (lh + 6 * ECH), lw, lh)) touchee = MN.premier + k;
        /* une ligne : on la choisit et on l'ouvre ; dans les options (et l'Animodex), un premier toucher la choisit, un deuxième la change */
        if (touchee >= 0 && touchee < n) { if (touchee == MN.sel || (!grille && MN.page != PG_OPTIONS && MN.page != PG_APPARENCE)) IN.a = 1; MN.sel = touchee; }
        else if (IN.tx < 60 * ECH || IN.tx > ECR_L - 60 * ECH || IN.ty < 40 * ECH || IN.ty > ECR_H - 40 * ECH) retour = 1;   /* en dehors du panneau */
    }
    if (MN.page == PG_CARTE) { carteMondeMaj(dt); return; }
    switch (MN.page) {
    case PG_BADGES:
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_BADGES); }
        return;
    case PG_EQUIPE:
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_EQUIPE); return; }
        if (IN.a && P.n) { MN.fiche = MN.sel; MN.page = PG_FICHE; }
        if (IN.y) reserveOuvrir(1);          /* la réserve (vie.h) */
        return;
    case PG_FICHE:
        if (IN.tap) { float bx, by, bw, bh; ficheCarnetBouton(&bx, &by, &bw, &bh); if (touche(bx, by, bw, bh)) { ficheCarnet ^= 1; return; } }
        if (retour || IN.tap) { MN.page = PG_EQUIPE; MN.sel = MN.fiche; ficheCarnet = 0; return; }
        if (IN.haut || IN.bas) { ficheCarnet ^= 1; return; }      /* le carnet de vie (vivant.h) */
        if (IN.gauche) MN.fiche = (MN.fiche + P.n - 1) % P.n;
        if (IN.droite) MN.fiche = (MN.fiche + 1) % P.n;
        if (IN.y && P.equipe[MN.fiche].tenu[0]) {     /* reprendre l'objet tenu */
            Mon *m = &P.equipe[MN.fiche]; sacAjouter(m->tenu, 1); snprintf(MN.msg, sizeof MN.msg, "Tu reprends %s à %s.", objetNom(m->tenu), m->surnom); MN.msgT = 2; m->tenu[0] = 0; return;
        }
        if (IN.a && MN.fiche > 0) {     /* mettre en tête : c'est lui qui suit le joueur et qui commence les combats */
            Mon t = P.equipe[0]; P.equipe[0] = P.equipe[MN.fiche]; P.equipe[MN.fiche] = t; MN.fiche = 0;
            snprintf(MN.msg, sizeof MN.msg, "%s est en tête de l'équipe !", P.equipe[0].surnom); MN.msgT = 2;
        }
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
            if (MN.sel == 0) { snprintf(MN.msg, sizeof MN.msg, "Les Bulles se lancent pendant un combat."); MN.msgT = 2; }
            else if (!strcmp(jstr(objetDe(id), "type", ""), "repousse")) {     /* le Répulsif : plus de rencontres pendant N pas */
                int n = (int)jnum(objetDe(id), "pas", 100); P.repousse = n > 0 ? n : 100; sacAjouter(id, -1);
                snprintf(MN.msg, sizeof MN.msg, "Plus d'Animones sauvages pendant %d pas.", P.repousse); MN.msgT = 2.5f; }
            else if (!strcmp(jstr(objetDe(id), "type", ""), "plat")) platManger(id);     /* un plat (vie.h) */
            else if (sacUtilisable(id) && P.n) { MN.cible = MN.sel; MN.sel = 0; }
            else { snprintf(MN.msg, sizeof MN.msg, "%s ne s'utilise pas ici.", objetNom(id)); MN.msgT = 2; }
        }
        return;
    case PG_DEX:
        if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_DEX); }
        return;
    case PG_OPTIONS: {
        if (retour) { optionsSauver(); pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_OPTIONS); return; }
        int change = IN.a || IN.gauche || IN.droite, sens = IN.gauche ? -1 : 1;
        if (!change) return;
        switch (MN.sel) {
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
        case 11: if (IN.a && micTest != 1 && micTest != 2) micTestLancer(); return;      /* le talkie-walkie (vocal.h) */
        case 12: voixEcoute = !voixEcoute; break;
        case 13: voixVol = clampf(voixVol + (IN.a ? (voixVol >= .99f ? -1.f : 0.1f) : sens * 0.1f), 0, 1); break;
        case 14: vocVersSuivant(); break;
        case 15: if (IN.a) vocReecouter(); return;
        case 16: OPT.rapide = !OPT.rapide; break;
        case 17: OPT.grand = !UI_GRAND; break;
        case 18: GAUCHER_OPT = !GAUCHER_OPT; break;
        case 19: if (IN.a) { guideCharger(); pageOuvrir(PG_GUIDE); } return;
        case OPT_TOUCHES: if (IN.a) { toucheAttend = -1; pageOuvrir(PG_TOUCHES); } return;
        case OPT_NAS: if (IN.a) { nasSaisieOuvrir(); } return;
        case 22: if (IN.a) { P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder(); optionsSauver(); MN.page = PG_AUCUNE; titreEntrer(); } return;
        case OPT_VOYAGE: if (IN.a) pageOuvrir(PG_VOYAGE); return;
        case OPT_NGPLUS: if (IN.a) { optionsSauver(); MN.page = PG_AUCUNE; ngProposer(); } return;   /* comme les options d'Animone 2D */
        default: if (IN.a) { optionsSauver(); pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_OPTIONS); } return;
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
    case PG_VOYAGE:
        if (retour) { pageOuvrir(PG_OPTIONS); MN.sel = OPT_VOYAGE; return; }
        if (IN.a) { cJSON *c = cJSON_GetArrayItem(MN.cartes, MN.sel); MN.page = PG_AUCUNE; voyager(jstr(c, "id", "bourg-trefle")); sauvegarder(); }
        return;
    case PG_BOUTIQUE: {
        if (retour) { MN.page = PG_AUCUNE; M.nlignes = 0; dire(MN.marchand ? "Merci, à bientôt !" : "À bientôt !"); return; }
        if (!IN.a || !MN.marchand) return;
        const char *id = MN.marchand->vend[MN.sel]; int prix = btqPrix(MN.marchand, MN.sel); const char *jt = btqJeton(MN.marchand);
        if (prix < 0) prix = prixBoutique(id);   /* une remise du calendrier (fetes.h) ; sinon le prix de la Boutique des Exploits, du marchand ambulant */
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

static void guidePageDessiner(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx;
    cadre("Guide du joueur");
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < nguide; k++) ligneListe(k, MN.premier + k == MN.sel, GUIDE[MN.premier + k].titre, "");
    GuideSec *g = &GUIDE[MN.sel % nguide]; char b[2400]; int np = guideNbPara(g->texte);
    snprintf(b, sizeof b, "%s", guideDepuis(g->texte, guideHaut));
    texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x3a2a1c, 1));
    if (np > 1) { char c[48]; snprintf(c, sizeof c, "paragraphe %d / %d", guideHaut + 1, np); texte(c, dx, ly + lh - 24 * ECH, 18 * ECH, C4(0x8a5a2b, 1)); }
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
            if (MN.cible >= 0) { Mon *m = &P.equipe[i]; snprintf(b, sizeof b, "%d/%d PV", m->pv, m->pvmax); ligneListe(k, i == MN.sel, m->surnom, b); }
            else { const char *id = sacId(i); snprintf(b, sizeof b, "x %d", sacCompte(id)); ligneListe(k, i == MN.sel, i == 0 ? "Bulles" : objetNom(id), b); }
        }
        if (n <= 1 && MN.cible < 0) texte("Ton sac est presque vide : ouvre les coffres, cueille des baies, va en boutique !", lx, ly + 80 * ECH, 19 * ECH, C4(0x6c7f5f, 1));
        { const char *id = sacId(MN.cible >= 0 ? MN.cible : MN.sel); cJSON *o = objetDe(id);
          texte(objetNom(id), dx, ly, 28 * ECH, C4(0x2f4030, 1));
          texteBloc(jstr(o, "description", ""), dx, ly + 46 * ECH, dw, 21 * ECH, C4(0x6c7f5f, 1)); }
        aide(MN.cible >= 0 ? "A : utiliser    B : retour" : "A : utiliser    B : retour");
        break; }
    case PG_DEX: dexDessiner(); break;
    case PG_OPTIONS: {
        cadre("Options");
        const char *TXT[3] = {"Lente", "Normale", "Rapide"};
        char vMus[8], vFx[8], vVib[8], vVoix[8]; snprintf(vVoix, sizeof vVoix, "%d / 10", (int)(voixVol * 10 + .5f)); snprintf(vMus, sizeof vMus, "%d / 10", OPT.mus); snprintf(vFx, sizeof vFx, "%d / 10", OPT.fx); snprintf(vVib, sizeof vVib, "%d / 10", (int)(vibreForce * 10 + .5f));
        const char *val[NOPT] = {OPT.ips ? "Oui" : "Non", TXT[OPT.texte], OPT.rencontres ? "Oui" : "Non", OPT.inverser ? "Oui" : "Non", DIFF_NOMS[diffIdx()], aDrap("tuto:non") ? "Non" : "Oui", vMus, vFx, sonsPas ? "Oui" : "Non", vibreOn ? "Oui" : "Non", vVib, micEtat(), voixEcoute ? "Écouter" : "Couper", vVoix, vocVersNom[0] ? vocVersNom : "Tous", vocDernier ? vocDernierNom : "aucun", OPT.rapide ? "Rapides x2" : "Normaux", UI_GRAND ? "Grande" : "Normale", GAUCHER_OPT ? "Gaucher" : "Droitier", "", "", NAS.adresse[0] ? NAS.adresse : "(aucune)", "", "", ngPossible() ? "possible !" : "", ""};
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < NOPT; k++) { int i = MN.premier + k; ligneListe(k, i == MN.sel, OPT_NOMS[i], val[i]); }
        defilement(NOPT);
        static const char *AIDE[NOPT] = {"Montre en haut à gauche les images par seconde et ce que dessine la console (comme le bouton « - »).",
            "La vitesse des messages pendant les combats.", "Non : plus aucun Animone sauvage ne surgit des hautes herbes (pratique pour visiter).",
            "Le stick droit tourne la caméra dans l'autre sens.",
            "Facile : on reçoit moins de dégâts et on gagne plus. Défi : des adversaires plus forts et un niveau maximum selon les badges.",
            "Le Professeur Tilleul et les habitants t'expliquent le jeu pas à pas (notés dans ton carnet). Non : plus aucun nouveau tutoriel.", 
            "Le volume de la musique (0 : coupée).", "Le volume des bruitages et des cris des Animones (0 : coupés).", "Le bruit des pas quand on marche.",
            "La manette (ou le téléphone) vibre aux coups forts, aux captures, aux niveaux gagnés.", "La force des vibrations.",
            "Le talkie-walkie : parle 3 secondes, le jeu te fait réécouter. Ensuite, garde V (ZL à la manette, le bouton micro au doigt) pour parler aux autres joueurs.",
            "Couper : les messages vocaux des autres ne sont plus joués.", "Le volume des messages vocaux.", "À qui part ton message : tous ceux qui entendent, ou un seul joueur (si l'admin le permet).", "Rejoue le dernier message reçu.",
            "Rapides : tout le combat va deux fois plus vite.", "Grande : les menus et les textes sont plus gros (comme sur téléphone).", "Au doigt : gaucher met le bâton à droite et le bouton A à gauche.",
            "Comment jouer : tout ce qu'il faut savoir, chapitre par chapitre.", "Choisir le bouton de chaque action (valider, retour, menu, courir, talkie-walkie…).", "L'adresse du serveur d'Animone 3D sur le NAS (par défaut http://192.168.1.169:8886). Vide : l'adresse par défaut.", "Sauvegarde la partie, puis revient à l'écran titre.", "Aller tout de suite sur n'importe quelle carte de la Vallée, pour tester.",
            "Une fois la Ligue gagnée : recommencer l'histoire avec ses Animones (dans la réserve), son sac et ses médailles, contre des Animones plus forts.", ""};
        texteBloc(AIDE[MN.sel], dx, ly, dw, 21 * ECH, C4(0x6c7f5f, 1));
        if (NAS.adresse[0]) { snprintf(b, sizeof b, "Serveur du NAS : %s (%s)", NAS.adresse, NAS.etat == NAS_A_JOUR ? "à jour" : NAS.etat == NAS_HORS_LIGNE ? "injoignable" : NAS.etat == NAS_INCOMPLET ? "incomplet" : NAS.etat == NAS_ANCIEN ? "plus ancien que le jeu : à mettre à jour" : "pas utilisé");
                              texteBloc(b, dx, ly + 160 * ECH, dw, 18 * ECH, C4(0x8a5a2b, 1)); }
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
            if (!strcmp(id, "booster-duel")) { char nm[64]; int pr; duelBoosterInfo(0, nm, sizeof nm, &pr); snprintf(b, sizeof b, "dès %d pièces", pr); ligneListe(k, MN.premier + k == MN.sel, nm, b); continue; }
            ligneListe(k, MN.premier + k == MN.sel, objetNom(id), b);
        }
        if (n && !strcmp(MN.marchand->vend[MN.sel], "booster-duel")) {
            texte("Boosters de cartes", dx, ly, 28 * ECH, C4(0x2f4030, 1));
            texteBloc("Des sachets de cartes du Duel d'Animones : Standard, Élémentaire (un seul type) ou Premium. A : ouvrir le magasin de boosters.", dx, ly + 50 * ECH, dw, 21 * ECH, C4(0x6c7f5f, 1)); }
        else if (n) { const char *id = MN.marchand->vend[MN.sel];
            texte(objetNom(id), dx, ly, 28 * ECH, C4(0x2f4030, 1));
            if (btqJeton(MN.marchand)) snprintf(b, sizeof b, "Dans ton sac : %d     Tes jetons : %d", sacCompte(id), sacCompte(btqJeton(MN.marchand)));
            else snprintf(b, sizeof b, "Dans ton sac : %d", sacCompte(id));
            texte(b, dx, ly + 40 * ECH, 21 * ECH, C4(0x8a5a2b, 1));
            texteBloc(jstr(objetDe(id), "description", ""), dx, ly + 80 * ECH, dw, 21 * ECH, C4(0x6c7f5f, 1)); }
        aide("A : acheter    B : partir");
        break; }
    default: vieDessinerPage(); break;
    }
    menuMessage();
}
