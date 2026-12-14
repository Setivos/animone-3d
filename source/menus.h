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
static void menuOuvrir(void) { histoireCharger(); MN.page = PG_MENU; MN.sel = 0; MN.premier = 0; MN.cible = -1; }
static void pageOuvrir(int p) { MN.page = p; MN.sel = 0; MN.premier = 0; MN.cible = -1; }
static void boutiqueOuvrir(Habitant *h) { histoireCharger(); btqFermer(); boutiqueEnPlus(h); MN.marchand = h; pageOuvrir(PG_BOUTIQUE); }
static void carteMondeOuvrir(void); static void carteMondeMaj(float dt); static void carteMondeDessiner(void);   /* carte_monde.h */
static void voyager(const char *id);
/* le menu : ses lignes changent (« Monter » quand un Animone de l'équipe peut nous porter, comme Animone 2D) */
/* le carnet de vie (vivant.h) : dans la fiche, haut / bas ou le bouton en bas à droite */
static int ficheCarnet;
static void carnetDessiner(const Mon *m, float x, float y, float w);   /* vivant.h */
static void ficheCarnetBouton(float *x, float *y, float *w, float *h) { *w = 230 * ECH; *h = 50 * ECH; *x = ECR_L - 70 * ECH - *w; *y = ECR_H - 140 * ECH; }
enum { MN_EQUIPE, MN_SAC, MN_DEX, MN_CARNET, MN_CARTE, MN_VIE, MN_DECORER, MN_MONTURE, MN_QUIJOUE, MN_OPTIONS, MN_SAUVER, MN_FERMER, MN_CARTES, MN_DUO };
static int duoMenuVisible(void); static void duoOuvrir(void); static int duoLignes(void); static void duoPageMaj(int retour); static void duoPageDessiner(void);   /* multi.h */
static void multiRejoindre(int i); static int multiRejoignable(int i);
static int decorPossible(void); static void decorOuvrir(void);   /* maison.h */
static int menuListe(int *l) {
    int n = 0; l[n++] = MN_EQUIPE; l[n++] = MN_SAC; l[n++] = MN_DEX; l[n++] = MN_CARNET; l[n++] = MN_CARTE; l[n++] = MN_VIE; l[n++] = MN_CARTES;
    if (decorPossible()) l[n++] = MN_DECORER;
    if (M.monture || (montureDispo() >= 0 && !C.interieur && !M.surf)) l[n++] = MN_MONTURE;
    if (EN_LIGNE) l[n++] = MN_QUIJOUE;
    if (duoMenuVisible()) l[n++] = MN_DUO;
    l[n++] = MN_OPTIONS; l[n++] = MN_SAUVER; l[n++] = MN_FERMER; return n;
}
static int menuIdx(int quoi) { int l[16], n = menuListe(l); for (int i = 0; i < n; i++) if (l[i] == quoi) return i; return 0; }
static const char *menuNom(int quoi) {
    static const char *N[] = {"Équipe", "Sac", "Animodex", "Carnet", "Carte du monde", "Vie au village", "Décorer", "Monter", "Qui joue ?", "Options", "Sauvegarder", "Fermer", "Cartes", "Jouer à deux"};
    return quoi == MN_MONTURE && M.monture ? "Descendre" : N[quoi];
}
#define NMENU menuListe((int[16]){0})
static const char *OPT_NOMS[] = {"Images par seconde à l'écran", "Vitesse du texte", "Rencontres dans les herbes", "Caméra inversée", "Difficulté", "Tutoriels", "Musique", "Bruitages", "Bruits de pas", "Vibrations", "Force des vibrations", "Tester le micro", "Messages vocaux", "Volume des voix", "Parler à", "Réécouter le dernier message", "Combats", "Taille de l'interface", "Main", "Guide du joueur", "Touches de la manette", "Adresse du NAS", "Revenir à l'écran titre", "Voyage rapide (pour tester)", "Retour"};
static void micTestLancer(void); static const char *micEtat(void); static void vocVersSuivant(void); static void vocReecouter(void);
#define NOPT 25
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
    case PG_TOUCHES: return ACT_N + 1;
    case PG_NAS: return 1;
    case PG_BOUTIQUE: return MN.marchand ? MN.marchand->nvend : 0;
    default: return vieLignes();
    }
}
/* la géométrie des listes (la même pour la mise à jour et le dessin) */
/* les lignes visibles d'une liste : 8 (moins quand l'interface est plus grande, au doigt) */
static int lignesVues(void) { int n = (int)((ECR_H / ECH - (TACTILE ? 190 : 250)) / 62);   /* au doigt, pas de ligne d'aide en bas : une ligne de plus */
    return n < 4 ? 4 : n > 8 ? 8 : n; }
#define LIGNES_VUES lignesVues()
/* au doigt : le bouton « Retour » en haut à droite des pages */
static void retourZone(float *x, float *y, float *w, float *h) { *w = 170 * ECH; *h = 62 * ECH; *x = ECR_L - 70 * ECH - *w; *y = 48 * ECH; }
static void listeZone(float *x, float *y, float *w, float *h) { *x = 110 * ECH; *y = 130 * ECH; *w = ECR_L * .46f; *h = 56 * ECH; }
/* le menu principal : une colonne, ou deux quand il ne tient pas (au doigt, sur un téléphone) ; i = -1 : le panneau.
   Le même calcul sert au dessin et aux touchers. */
static void menuCase(int i, float *x, float *y, float *w, float *h) {
    int n = NMENU; float haut = ECR_H / ECH - 150;              /* la place pour les lignes (en unités de l'interface) */
    int cols = (TACTILE || n * 52 > haut) ? 2 : 1, rangs = (n + cols - 1) / cols;
    float pas = haut / rangs; if (pas > (cols == 2 ? 86 : 60)) pas = cols == 2 ? 86 : 60;
    float bw = cols == 2 ? 330 : 420, tw = cols * bw + (cols - 1) * 16, x0 = ECR_L / 2 - tw * ECH / 2, y0 = ECR_H / 2 - (rangs * pas) * ECH / 2 + 40 * ECH;
    if (i < 0) { *x = x0 - 20 * ECH; *y = y0 - 96 * ECH; *w = (tw + 40) * ECH; *h = (rangs * pas + 116) * ECH; return; }
    int c = cols == 2 ? i % 2 : 0, r = cols == 2 ? i / 2 : i;
    *x = x0 + c * (bw + 16) * ECH; *y = y0 + r * pas * ECH; *w = bw * ECH; *h = (pas - 8) * ECH;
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

/* ---------------------------------------------------------------- chaque image */
static int aventuresTouches(void);   /* vivant.h : le code trésor */
static void menusMaj(float dt) {
    if (MN.msgT > 0) MN.msgT -= dt;
    if (!(IN.b || IN.menu) && aventuresTouches()) return;
    int n = pageLignes(), retour = IN.b || IN.menu;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    if (TACTILE && MN.page != PG_CARTE) { float rx, ry, rw, rh; retourZone(&rx, &ry, &rw, &rh); if (touche(rx, ry, rw, rh)) { retour = 1; IN.tap = 0; } }
    int grille = MN.page == PG_DEX, col = 8;
    if (n) {
        if (grille) {
            if (IN.gauche && MN.sel > 0) MN.sel--;
            if (IN.droite && MN.sel + 1 < n) MN.sel++;
            if (IN.haut && MN.sel >= col) MN.sel -= col;
            if (IN.bas && MN.sel + col < n) MN.sel += col;
        } else {
            if (MN.page == PG_MENU && (IN.gauche || IN.droite)) MN.sel = (MN.sel + (IN.droite ? 1 : n - 1)) % n;   /* (au doigt, le menu a deux colonnes) */
            if (IN.haut) MN.sel = (MN.sel + n - 1) % n;
            if (IN.bas) MN.sel = (MN.sel + 1) % n;
        }
        if (MN.sel >= n) MN.sel = n - 1;
        int vues = grille ? col * 5 : LIGNES_VUES, ligne = grille ? MN.sel / col * col : MN.sel;
        if (TACTILE && !grille && MN.page != PG_MENU && n > vues) {     /* au doigt : glisser fait défiler la liste (la ligne choisie suit) */
            static float acc; float pas = 62 * ECH; acc = IN.glisse ? acc + IN.glisse : 0;
            while (acc > pas && MN.premier > 0) { MN.premier--; acc -= pas; }
            while (acc < -pas && MN.premier + vues < n) { MN.premier++; acc += pas; }
            if (MN.sel < MN.premier) MN.sel = MN.premier;
            if (MN.sel >= MN.premier + vues) MN.sel = MN.premier + vues - 1;
            ligne = MN.sel;
        }
        if (ligne < MN.premier) MN.premier = ligne;
        if (ligne >= MN.premier + vues) MN.premier = grille ? ligne - col * 4 : ligne - vues + 1;
    }
    if (IN.tap && MN.page != PG_FICHE && MN.page != PG_RANCH && MN.page != PG_TRESOR) {      /* (le ranch a deux colonnes : vie.h) */      /* au doigt : une ligne (ou une case de l'Animodex) */
        int touchee = -1;
        if (MN.page == PG_MENU) { for (int k = 0; k < n; k++) { float bx, by, bw, bh; menuCase(k, &bx, &by, &bw, &bh); if (touche(bx, by, bw, bh)) touchee = k; } }
        else if (grille) { float cs = 78 * ECH; for (int k = 0; k < col * 5; k++) if (touche(lx + (k % col) * cs, ly + (k / col) * cs, cs - 6 * ECH, cs - 6 * ECH)) touchee = MN.premier + k; }
        else for (int k = 0; k < LIGNES_VUES; k++) if (touche(lx, ly + k * (lh + 6 * ECH), lw, lh)) touchee = MN.premier + k;
        /* une ligne : on la choisit et on l'ouvre ; dans les options (et l'Animodex), un premier toucher la choisit, un deuxième la change */
        if (touchee >= 0 && touchee < n) { if (touchee == MN.sel || (!grille && MN.page != PG_OPTIONS)) IN.a = 1; MN.sel = touchee; }
        else if (MN.page == PG_MENU) { float bx, by, bw, bh; menuCase(-1, &bx, &by, &bw, &bh); if (!touche(bx, by, bw, bh)) retour = 1; }
        else if (IN.tx < 60 * ECH || IN.tx > ECR_L - 60 * ECH || IN.ty < 40 * ECH || IN.ty > ECR_H - 40 * ECH) retour = 1;   /* en dehors du panneau */
    }
    if (MN.page == PG_CARTE) { carteMondeMaj(dt); return; }
    switch (MN.page) {
    case PG_MENU:
        if (retour) { MN.page = PG_AUCUNE; return; }
        if (!IN.a) return;
        { int l[16]; menuListe(l);
        switch (l[MN.sel]) {
        case MN_EQUIPE: compter("ouvrir-equipe", 1); pageOuvrir(PG_EQUIPE); break;     /* les compteurs : pour les tutoriels (tutos.h) */
        case MN_SAC: compter("ouvrir-sac", 1); pageOuvrir(PG_SAC); break;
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
        case MN_SAUVER: P.x = M.x; P.z = M.z; P.angle = M.angle; infoBreve(sauvegarder() ? "Partie sauvegardée !" : "La sauvegarde a échoué"); MN.page = PG_AUCUNE; break;
        default: MN.page = PG_AUCUNE;
        } }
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

/* ---------------------------------------------------------------- dessin */
static void ligneListe(int k, int sel, const char *g, const char *d) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); float y = ly + k * (lh + 6 * ECH);
    rectR(lx, y, lw, lh, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
    if (sel) rectR(lx, y, 8 * ECH, lh, 4 * ECH, C4(0xe8642c, 1));
    texte(g, lx + 24 * ECH, y + 13 * ECH, 25 * ECH, C4(0x2b2236, 1));
    if (d && d[0]) texte(d, lx + lw - largeurTexte(d, 22 * ECH) - 20 * ECH, y + 15 * ECH, 22 * ECH, C4(0x6d6077, 1));
}
/* une liste plus longue que l'écran : une barre à droite montre où on en est (au doigt, on la fait glisser) */
static void defilement(int n) {
    int vues = LIGNES_VUES; if (n <= vues) return;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); float H = vues * (lh + 6 * ECH) - 6 * ECH, x = lx + lw + 10 * ECH;
    rectR(x, ly, 8 * ECH, H, 4 * ECH, C4(0xe2d8c8, 1));
    rectR(x, ly + H * MN.premier / n, 8 * ECH, H * vues / n, 4 * ECH, C4(0xc98a52, 1));
}
static void barre(float x, float y, float w, float h, float f, unsigned c) {
    rectR(x, y, w, h, h / 2, C4(0xd9d3c5, 1)); if (f > 0) rectR(x, y, w * clampf(f, 0, 1), h, h / 2, C4(c, 1));
}
static void pastillesTypes(Espece *e, float x, float y) {
    for (int i = 0; i < e->ntypes; i++) { int t = typeIdx(e->types[i]); if (t < 0) continue;
        V3 c = TYPES[t].couleur; float tw = largeurTexte(TYPES[t].nom, 17 * ECH) + 18 * ECH;
        rectR(x, y, tw, 26 * ECH, 13 * ECH, (Coul){c.x, c.y, c.z, 1}); texte(TYPES[t].nom, x + 9 * ECH, y + 3 * ECH, 17 * ECH, C4(0x2b2236, 1)); x += tw + 8 * ECH; }
}
static void cadre(const char *titre) {
    rect(0, 0, ECR_L, ECR_H, C4(0x000000, .38f));
    panneau(60 * ECH, 40 * ECH, ECR_L - 120 * ECH, ECR_H - 80 * ECH);
    texte(titre, 110 * ECH, 62 * ECH, 34 * ECH, C4(0x5a3a1c, 1));
    char b[80]; snprintf(b, sizeof b, "%d pièces", P.argent); float px = ECR_L - 110 * ECH;
    if (TACTILE) { float rx, ry, rw, rh; retourZone(&rx, &ry, &rw, &rh); px = rx - 24 * ECH;
        rectR(rx, ry, rw, rh, rh / 2, C4(0xe8642c, 1)); texteC("Retour", rx + rw / 2, ry + 14 * ECH, 28 * ECH, C4(0xffffff, 1)); }
    texte(b, px - largeurTexte(b, 24 * ECH), 70 * ECH, 24 * ECH, C4(0x8a5a2b, 1));
}
static void aide(const char *t) { if (TACTILE) return; texteC(t, ECR_L / 2, ECR_H - 76 * ECH, 19 * ECH, C4(0x6d6077, 1)); }

static void guidePageDessiner(void) {
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh);
    float dx = lx + lw + 40 * ECH, dw = ECR_L - 110 * ECH - dx;
    cadre("Guide du joueur");
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < nguide; k++) ligneListe(k, MN.premier + k == MN.sel, GUIDE[MN.premier + k].titre, "");
    GuideSec *g = &GUIDE[MN.sel % nguide]; char b[2400]; int np = guideNbPara(g->texte);
    snprintf(b, sizeof b, "%s", guideDepuis(g->texte, guideHaut));
    texteBloc(b, dx, ly, dw, 21 * ECH, C4(0x3a2a1c, 1));
    if (np > 1) { char c[48]; snprintf(c, sizeof c, "paragraphe %d / %d", guideHaut + 1, np); texte(c, dx, ly + lh - 24 * ECH, 18 * ECH, C4(0x8a5a2b, 1)); }
    aide("Haut / bas : rubrique    A ou droite : la suite    gauche : revenir    B : retour");
}
/* la fiche d'un Animone (à droite de la liste, ou en grand) */
static void ficheDessiner(Mon *m, float x, float y, float w) {
    Espece *e = &ESP[m->esp]; char b[120];
    rectR(x, y, 150 * ECH, 150 * ECH, 20 * ECH, C4(0xf3ead9, 1));
    image2D(icone(m->esp), x + 5 * ECH, y + 5 * ECH, 140 * ECH, 140 * ECH, 1);
    texte(m->surnom, x + 170 * ECH, y + 4 * ECH, 30 * ECH, C4(0x2b2236, 1));
    if (strcmp(m->surnom, e->nom)) texte(e->nom, x + 170 * ECH, y + 40 * ECH, 20 * ECH, C4(0x6d6077, 1));
    pastillesTypes(e, x + 170 * ECH, y + 66 * ECH);
    snprintf(b, sizeof b, "Niveau %d", m->niv); texte(b, x + 170 * ECH, y + 102 * ECH, 22 * ECH, C4(0x2b2236, 1));
    { int c = coeurs(m); float cx = x + w - 5 * 26 * ECH;          /* l'amitié : 5 cœurs */
      texte("Amitié", cx - 80 * ECH, y + 60 * ECH, 17 * ECH, C4(0x6d6077, 1));
      for (int k = 0; k < 5; k++) { float hx = cx + k * 26 * ECH + 10 * ECH, hy = y + 70 * ECH; Coul cc = k < c ? C4(0xe8507a, 1) : C4(0xe2d8c8, 1);
          disque(hx - 4.5f * ECH, hy - 2 * ECH, 6 * ECH, cc); disque(hx + 4.5f * ECH, hy - 2 * ECH, 6 * ECH, cc);
          for (int r = 0; r < 7; r++) rect(hx - (9 - r * 1.3f) * ECH, hy + r * 1.3f * ECH, (18 - r * 2.6f) * ECH, 1.4f * ECH, cc); } }
    if (m->brillant) { rectR(x + 6 * ECH, y + 6 * ECH, 80 * ECH, 24 * ECH, 12 * ECH, C4(0xf2c53d, 1)); texte("Brillant", x + 13 * ECH, y + 8 * ECH, 16 * ECH, C4(0x2b2236, 1)); }
    if (m->teinte) { char lg[48]; snprintf(lg, sizeof lg, "%s", m->lignee[0] ? m->lignee : "Couleur rare"); float lw = largeurTexte(lg, 16 * ECH) + 34 * ECH, ly = y + (m->brillant ? 34 : 6) * ECH;   /* l'élevage de couleurs */
        rectR(x + 6 * ECH, ly, lw, 24 * ECH, 12 * ECH, C4(0xfff6e6, 1)); disque(x + 18 * ECH, ly + 12 * ECH, 7 * ECH, C4((unsigned)m->teinte, 1)); texte(lg, x + 30 * ECH, ly + 2 * ECH, 16 * ECH, C4(0x2b2236, 1)); }
    int x0 = xpPourNiveau(m->niv), x1 = xpPourNiveau(m->niv + 1);
    barre(x + 300 * ECH, y + 110 * ECH, w - 310 * ECH, 9 * ECH, x1 > x0 ? (float)(m->xp - x0) / (x1 - x0) : 1, 0x4fa8f0);
    float yy = y + 170 * ECH;
    snprintf(b, sizeof b, "PV %d / %d", m->pv, m->pvmax); texte(b, x, yy, 22 * ECH, C4(0x2b2236, 1));
    barre(x + 170 * ECH, yy + 8 * ECH, w - 180 * ECH, 11 * ECH, (float)m->pv / (m->pvmax > 0 ? m->pvmax : 1), m->pv * 2 > m->pvmax ? 0x4cbf7a : 0xf2c53d);
    const char *st[3] = {"Attaque", "Défense", "Vitesse"}; int v[3] = {m->atq, m->def, m->vit};
    for (int k = 0; k < 3; k++) { snprintf(b, sizeof b, "%s %d", st[k], v[k]); texte(b, x + k * (w / 3), yy + 34 * ECH, 21 * ECH, C4(0x6d6077, 1)); }
    if (m->etat) { rectR(x + w - 120 * ECH, yy - 4 * ECH, 120 * ECH, 26 * ECH, 13 * ECH, C4(ETATS_COUL[m->etat], 1)); texteC(ETATS_NOM[m->etat], x + w - 60 * ECH, yy - 1 * ECH, 18 * ECH, C4(0x2b2236, 1)); }
    yy += 76 * ECH;
    for (int k = 0; k < m->natt; k++) {
        Attaque *a = &ATT[m->att[k]]; int t = typeIdx(a->type); V3 c = t >= 0 ? TYPES[t].couleur : v3(.8f, .8f, .8f);
        float ax = x + (k % 2) * (w / 2), ay = yy + (k / 2) * 48 * ECH;
        rectR(ax, ay, w / 2 - 10 * ECH, 42 * ECH, 12 * ECH, (Coul){c.x * .5f + .5f, c.y * .5f + .5f, c.z * .5f + .5f, 1});
        texte(a->nom, ax + 14 * ECH, ay + 9 * ECH, 20 * ECH, C4(0x2b2236, 1));
        if (a->puissance > 0) { snprintf(b, sizeof b, "%d", a->puissance); texte(b, ax + w / 2 - 54 * ECH, ay + 10 * ECH, 18 * ECH, C4(0x6d6077, 1)); }
    }
    yy += 104 * ECH;
    if (e->talent) { snprintf(b, sizeof b, "Talent %s : %s", TALENTS[e->talent].nom, TALENTS[e->talent].desc); texteBloc(b, x, yy, w, 19 * ECH, C4(0x5a3a1c, 1)); yy += 30 * ECH; }
    if (m->tenu[0]) { snprintf(b, sizeof b, "Tient : %s", objetNom(m->tenu)); texte(b, x, yy, 19 * ECH, C4(0x6a5acd, 1)); yy += 30 * ECH; }
    texteBloc(e->desc, x, yy, w, 19 * ECH, C4(0x6d6077, 1));
}
static void menusDessiner(void) {
    if (!MN.page) return;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); char b[160];
    float dx = lx + lw + 40 * ECH, dw = ECR_L - 110 * ECH - dx;     /* la colonne de droite (détails) */
    if (MN.page == PG_CARTE) { carteMondeDessiner(); return; }
    switch (MN.page) {
    case PG_MENU: {
        float x0, y0, w0, h0; menuCase(-1, &x0, &y0, &w0, &h0);        /* le panneau */
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .35f));
        panneau(x0, y0, w0, h0);
        texteC("Menu", ECR_L / 2, y0 + 12 * ECH, 30 * ECH, C4(0x5a3a1c, 1));
        snprintf(b, sizeof b, "%s  -  %d pièces  -  %d badge%s", C.nom, P.argent, nbBadges(), nbBadges() > 1 ? "s" : "");
        texteC(b, ECR_L / 2, y0 + 50 * ECH, 19 * ECH, C4(0x8a5a2b, 1));
        int ml[16]; menuListe(ml);
        for (int i = 0; i < NMENU; i++) {
            float x, yy, w, h; menuCase(i, &x, &yy, &w, &h); int sel = i == MN.sel;
            rectR(x, yy, w, h, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (sel) rectR(x, yy, 8 * ECH, h, 4 * ECH, C4(0xe8642c, 1));
            texte(menuNom(ml[i]), x + 24 * ECH, yy + (h - 30 * ECH) / 2, 26 * ECH, C4(0x2b2236, 1));
        }
        break; }
    case PG_EQUIPE:
        cadre("Ton équipe");
        for (int i = 0; i < P.n && i < LIGNES_VUES; i++) {
            Mon *m = &P.equipe[i]; float y = ly + i * (lh + 6 * ECH); int sel = i == MN.sel;
            rectR(lx, y, lw, lh, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (sel) rectR(lx, y, 8 * ECH, lh, 4 * ECH, C4(0xe8642c, 1));
            image2D(icone(m->esp), lx + 14 * ECH, y + 2 * ECH, lh - 4 * ECH, lh - 4 * ECH, m->pv > 0 ? 1 : .45f);
            texte(m->surnom, lx + 76 * ECH, y + 4 * ECH, 22 * ECH, C4(0x2b2236, 1));
            snprintf(b, sizeof b, "Nv %d", m->niv); texte(b, lx + lw - 80 * ECH, y + 6 * ECH, 20 * ECH, C4(0x6d6077, 1));
            barre(lx + 76 * ECH, y + 36 * ECH, lw - 200 * ECH, 9 * ECH, (float)m->pv / (m->pvmax > 0 ? m->pvmax : 1), m->pv * 2 > m->pvmax ? 0x4cbf7a : m->pv * 5 > m->pvmax ? 0xf2c53d : 0xe0533d);
            snprintf(b, sizeof b, "%d/%d", m->pv, m->pvmax); texte(b, lx + lw - 112 * ECH, y + 30 * ECH, 17 * ECH, C4(0x6d6077, 1));
        }
        if (P.n) ficheDessiner(&P.equipe[MN.sel], dx, ly, dw);
        aide("A : la fiche    Y : la réserve    B : retour");
        break;
    case PG_FICHE:
        cadre(ficheCarnet ? "Carnet de vie" : "Fiche");
        if (P.n) { if (ficheCarnet) carnetDessiner(&P.equipe[MN.fiche], 130 * ECH, ly, ECR_L - 260 * ECH); else ficheDessiner(&P.equipe[MN.fiche], 130 * ECH, ly, ECR_L - 260 * ECH); }
        { float bx, by, bw, bh; ficheCarnetBouton(&bx, &by, &bw, &bh); rectR(bx, by, bw, bh, 14 * ECH, C4(0xffe3a3, 1));
          texteC(ficheCarnet ? "La fiche" : "Carnet de vie", bx + bw / 2, by + 12 * ECH, 20 * ECH, C4(0x2b2236, 1)); }
        snprintf(b, sizeof b, "%d / %d", MN.fiche + 1, P.n); texte(b, ECR_L - 200 * ECH, 112 * ECH, 20 * ECH, C4(0x6d6077, 1));
        { char ai[200]; snprintf(ai, sizeof ai, "%s%sHaut, bas : le carnet de vie    Gauche, droite : un autre Animone    B : retour", MN.fiche ? "A : mettre en tête    " : "",
                                   P.n && P.equipe[MN.fiche].tenu[0] ? "Y : reprendre l'objet    " : ""); aide(ai); }
        break;
    case PG_SAC: {
        cadre(MN.cible >= 0 ? "Sur quel Animone ?" : "Sac");
        int n = pageLignes();
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
            int i = MN.premier + k;
            if (MN.cible >= 0) { Mon *m = &P.equipe[i]; snprintf(b, sizeof b, "%d/%d PV", m->pv, m->pvmax); ligneListe(k, i == MN.sel, m->surnom, b); }
            else { const char *id = sacId(i); snprintf(b, sizeof b, "x %d", sacCompte(id)); ligneListe(k, i == MN.sel, i == 0 ? "Bulles" : objetNom(id), b); }
        }
        if (n <= 1 && MN.cible < 0) texte("Ton sac est presque vide : ouvre les coffres, cueille des baies, va en boutique !", lx, ly + 80 * ECH, 19 * ECH, C4(0x6d6077, 1));
        { const char *id = sacId(MN.cible >= 0 ? MN.cible : MN.sel); cJSON *o = objetDe(id);
          texte(objetNom(id), dx, ly, 28 * ECH, C4(0x2b2236, 1));
          texteBloc(jstr(o, "description", ""), dx, ly + 46 * ECH, dw, 21 * ECH, C4(0x6d6077, 1)); }
        aide(MN.cible >= 0 ? "A : utiliser    B : retour" : "A : utiliser    B : retour");
        break; }
    case PG_DEX: {
        int vus = 0, pris = 0; for (int i = 0; i < NESP; i++) { vus += P.vus[i] || P.attrapes[i]; pris += P.attrapes[i] != 0; }
        cadre("Animodex");
        snprintf(b, sizeof b, "Vus : %d    Attrapés : %d    sur %d", vus, pris, NESP); texte(b, lx, 102 * ECH, 20 * ECH, C4(0x8a5a2b, 1));
        float cs = 78 * ECH;
        for (int k = 0; k < 40 && MN.premier + k < NESP; k++) {
            int i = MN.premier + k; float x = lx + (k % 8) * cs, y = ly + (k / 8) * cs;
            int vu = P.vus[i] || P.attrapes[i];
            rectR(x, y, cs - 6 * ECH, cs - 6 * ECH, 12 * ECH, i == MN.sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (vu) image2D(icone(i), x + 3 * ECH, y + 3 * ECH, cs - 12 * ECH, cs - 12 * ECH, 1);
            else texteC("?", x + cs / 2 - 3 * ECH, y + 18 * ECH, 30 * ECH, C4(0xc9bfae, 1));
            if (P.attrapes[i]) { disque(x + cs - 18 * ECH, y + 12 * ECH, 7 * ECH, C4(0xe8642c, 1)); rect(x + cs - 25 * ECH, y + 11 * ECH, 14 * ECH, 2 * ECH, C4(0xffffff, 1)); }
        }
        { int i = MN.sel; int vu = P.vus[i] || P.attrapes[i]; Espece *e = &ESP[i];
          snprintf(b, sizeof b, "n° %d", i + 1); texte(b, dx + 40 * ECH, ly, 22 * ECH, C4(0x8a5a2b, 1));
          texte(vu ? e->nom : "???", dx + 40 * ECH, ly + 30 * ECH, 30 * ECH, C4(0x2b2236, 1));
          if (vu) { rectR(dx + 40 * ECH, ly + 80 * ECH, 180 * ECH, 180 * ECH, 20 * ECH, C4(0xf3ead9, 1)); image2D(icone(i), dx + 45 * ECH, ly + 85 * ECH, 170 * ECH, 170 * ECH, 1);
                    pastillesTypes(e, dx + 40 * ECH, ly + 276 * ECH); texteBloc(e->desc, dx + 40 * ECH, ly + 316 * ECH, dw - 40 * ECH, 19 * ECH, C4(0x6d6077, 1)); }
          else texteBloc("Pas encore rencontré. Cherche-le dans les hautes herbes !", dx + 40 * ECH, ly + 80 * ECH, dw - 40 * ECH, 20 * ECH, C4(0x6d6077, 1)); }
        aide("Flèches : choisir    B : retour");
        break; }
    case PG_OPTIONS: {
        cadre("Options");
        const char *TXT[3] = {"Lente", "Normale", "Rapide"};
        char vMus[8], vFx[8], vVib[8], vVoix[8]; snprintf(vVoix, sizeof vVoix, "%d / 10", (int)(voixVol * 10 + .5f)); snprintf(vMus, sizeof vMus, "%d / 10", OPT.mus); snprintf(vFx, sizeof vFx, "%d / 10", OPT.fx); snprintf(vVib, sizeof vVib, "%d / 10", (int)(vibreForce * 10 + .5f));
        const char *val[NOPT] = {OPT.ips ? "Oui" : "Non", TXT[OPT.texte], OPT.rencontres ? "Oui" : "Non", OPT.inverser ? "Oui" : "Non", DIFF_NOMS[diffIdx()], aDrap("tuto:non") ? "Non" : "Oui", vMus, vFx, sonsPas ? "Oui" : "Non", vibreOn ? "Oui" : "Non", vVib, micEtat(), voixEcoute ? "Écouter" : "Couper", vVoix, vocVersNom[0] ? vocVersNom : "Tous", vocDernier ? vocDernierNom : "aucun", OPT.rapide ? "Rapides x2" : "Normaux", UI_GRAND ? "Grande" : "Normale", GAUCHER_OPT ? "Gaucher" : "Droitier", "", "", NAS.adresse[0] ? NAS.adresse : "(aucune)", "", "", ""};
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
            "Comment jouer : tout ce qu'il faut savoir, chapitre par chapitre.", "Choisir le bouton de chaque action (valider, retour, menu, courir, talkie-walkie…).", "L'adresse du serveur d'Animone 3D sur le NAS (par défaut http://192.168.1.169:8886). Vide : l'adresse par défaut.", "Sauvegarde la partie, puis revient à l'écran titre.", "Aller tout de suite sur n'importe quelle carte de la Vallée, pour tester.", ""};
        texteBloc(AIDE[MN.sel], dx, ly, dw, 21 * ECH, C4(0x6d6077, 1));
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
                  dx, ly + 40 * ECH, dw, 20 * ECH, C4(0x6d6077, 1));
        aide(MN.sel > 0 ? "A : le rejoindre    B : retour" : "B : retour");
        break; }
    case PG_DUO: duoPageDessiner(); break;
    case PG_GUIDE: guidePageDessiner(); break;
    case PG_TOUCHES: touchesPageDessiner(); break;
    case PG_NAS: nasPageDessiner(); break;
    case PG_VOYAGE: {
        cadre("Voyage rapide");
        int n = nbVoyages();
        for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
            cJSON *c = cJSON_GetArrayItem(MN.cartes, MN.premier + k);
            ligneListe(k, MN.premier + k == MN.sel, jstr(c, "nom", "?"), cJSON_IsTrue(cJSON_GetObjectItem(c, "interieur")) ? "intérieur" : "");
        }
        snprintf(b, sizeof b, "%d / %d", MN.sel + 1, n); texte(b, dx, ly, 22 * ECH, C4(0x8a5a2b, 1));
        texteBloc("Pour tester : le joueur arrive au départ de la carte (ou en son milieu). L'histoire et les drapeaux ne changent pas.", dx, ly + 40 * ECH, dw, 20 * ECH, C4(0x6d6077, 1));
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
            texte("Boosters de cartes", dx, ly, 28 * ECH, C4(0x2b2236, 1));
            texteBloc("Des sachets de cartes du Duel d'Animones : Standard, Élémentaire (un seul type) ou Premium. A : ouvrir le magasin de boosters.", dx, ly + 50 * ECH, dw, 21 * ECH, C4(0x6d6077, 1)); }
        else if (n) { const char *id = MN.marchand->vend[MN.sel];
            texte(objetNom(id), dx, ly, 28 * ECH, C4(0x2b2236, 1));
            if (btqJeton(MN.marchand)) snprintf(b, sizeof b, "Dans ton sac : %d     Tes jetons : %d", sacCompte(id), sacCompte(btqJeton(MN.marchand)));
            else snprintf(b, sizeof b, "Dans ton sac : %d", sacCompte(id));
            texte(b, dx, ly + 40 * ECH, 21 * ECH, C4(0x8a5a2b, 1));
            texteBloc(jstr(objetDe(id), "description", ""), dx, ly + 80 * ECH, dw, 21 * ECH, C4(0x6d6077, 1)); }
        aide("A : acheter    B : partir");
        break; }
    default: vieDessinerPage(); break;
    }
    if (MN.msgT > 0) {
        float a = clampf(MN.msgT, 0, 1), w = largeurTexte(MN.msg, 22 * ECH) + 50 * ECH;
        rectR(ECR_L / 2 - w / 2, ECR_H - 140 * ECH, w, 42 * ECH, 21 * ECH, C4(0x2a2438, .9f * a));
        texteC(MN.msg, ECR_L / 2, ECR_H - 132 * ECH, 22 * ECH, C4(0xffffff, a));
    }
}
