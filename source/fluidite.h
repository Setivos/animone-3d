/* fluidite.h — Options → Test de fluidité (demande de steve, 2026-12-22) : quels modèles 3D sont trop lourds pour cette console ?
   Le test lit et dessine l'un après l'autre tous les Animones (animones3d/), les meubles (meubles3d.json) et les décors
   (decors3d.json), variantes comprises, et mesure sur la console même :
   - les triangles : de près (combat), sur la carte, de loin (les niveaux de détail ; un seul pour un meuble ou un décor) ;
   - la mémoire de la carte graphique ;
   - le temps de lecture (le jeu s'arrête pendant ce temps-là quand le modèle apparaît) et le temps d'un dessin de près.
   Un modèle au-dessus d'une des limites FLU_LIM est « trop lourd » ; la liste met le pire en premier. A : (re)lancer ; Y : seulement
   les trop lourds, ou tous. Le bilan est écrit dans <données>/fluidite.txt.
   Les mesures se font dans la mise à jour (fluiditeMaj) : main.c efface l'écran juste après. Inclus après apercu3d.h. */
#pragma once

enum { FLU_ANIMONE, FLU_MEUBLE, FLU_DECOR, FLU_GENRES };
enum { FM_PRES, FM_CARTE, FM_LOIN, FM_MEMOIRE, FM_LIRE, FM_DESSIN, FM_N };
static const char *FLU_GENRE[FLU_GENRES] = {"Animone", "Meuble", "Décor"};
static const char *FM_NOM[FM_N] = {"Triangles de près", "Triangles sur la carte", "Triangles de loin", "Mémoire", "Lecture", "Dessin"};
static const char *FM_UNITE[FM_N] = {"", "", "", " Mo", " ms", " ms"};
/* les limites (0 : pas mesuré pour ce genre). Animones : les budgets de gen_animone3d.py sur la carte et de loin ; de près, 12 000
   triangles (quatre en combat = un tiers des 150 000 d'une image). Lecture : 100 ms, un à-coup qui se voit. Dessin : 2 ms, soit
   un huitième d'une image à 60 par seconde. Un meuble ou un décor se répète sur une carte : il doit être plus léger. */
static const float FLU_LIM[FLU_GENRES][FM_N] = {
    {12000, 1500, 500, 3.5f, 100, 2}, {0, 3000, 0, .5f, 50, 1}, {0, 3000, 0, .5f, 50, 1}};

#define FLU_MAX 1400
typedef struct { short genre, i, var; char nom[48]; float m[FM_N], note; } FluMod;      /* note : le pire rapport mesure / limite (plus de 1 : trop lourd) */
static struct {
    int etat, n, fait, lourds, tous;          /* etat : 0 pas lancé, 1 en cours, 2 fini ; tous : la liste montre tout */
    FluMod *m; int vu; Mesh maille;           /* vu : le modèle de maille (l'aperçu d'un meuble ou d'un décor), -1 aucun */
    float duree;
} FLU = {.vu = -1};

static cJSON *fluListe(int genre) {
    if (genre == FLU_MEUBLE) { meubleJSON("lit"); return cJSON_GetObjectItem(MEUBLES_J, "meubles"); }      /* (lit le fichier la première fois) */
    decorJSON("arbre"); return cJSON_GetObjectItem(DECORS_J, "decors");
}
static void fluAjouter(int genre, int i, int var, const char *nom) {
    if (FLU.n >= FLU_MAX) return;
    FluMod *f = &FLU.m[FLU.n++]; memset(f, 0, sizeof *f); f->genre = (short)genre; f->i = (short)i; f->var = (short)var; snprintf(f->nom, sizeof f->nom, "%s", nom);
}
static void fluiditeLancer(void) {
    if (!FLU.m) FLU.m = (FluMod *)malloc(sizeof(FluMod) * FLU_MAX);
    if (!FLU.m) return;
    liberer(&FLU.maille); FLU.vu = -1; FLU.n = FLU.fait = FLU.lourds = 0; FLU.duree = 0; FLU.etat = 1; MN.sel = MN.premier = 0;
    for (int i = 0; i < NESP; i++) fluAjouter(FLU_ANIMONE, i, -1, ESP[i].nom);
    for (int g = FLU_MEUBLE; g <= FLU_DECOR; g++) {
        int i = 0; cJSON *o; cJSON_ArrayForEach(o, fluListe(g)) {
            const char *id = jstr(o, g == FLU_MEUBLE ? "sorte" : "nom", "?"), *nom = jstr(o, g == FLU_MEUBLE ? "nom" : "titre", id); char b[96];
            fluAjouter(g, i, -1, nom);
            int v = 0; cJSON *va; cJSON_ArrayForEach(va, cJSON_GetObjectItem(o, "variantes")) { snprintf(b, sizeof b, "%s (%s)", nom, jstr(va, "id", "variante")); fluAjouter(g, i, v++, b); }
            i++;
        }
    }
}
/* le maillage d'un meuble ou d'un décor (ses formes et son .glb, sans sa place sur une carte) */
static Mesh fluMaille(const FluMod *f) {
    cJSON *o = cJSON_GetArrayItem(fluListe(f->genre), f->i); if (f->var >= 0) o = cJSON_GetArrayItem(cJSON_GetObjectItem(o, "variantes"), f->var);
    Constr c = {0}; M4 garde = MB; MB = m4id(); if (o) meubleFormes(&c, o); MB = garde;
    if (!c.n) { free(c.v); return (Mesh){0, 0}; }
    return envoyer(&c);
}
static float fluMs(Uint64 t) { return (float)((SDL_GetPerformanceCounter() - t) * 1000.0 / SDL_GetPerformanceFrequency()); }
static void fluNoter(FluMod *f) {
    f->note = 0; for (int k = 0; k < FM_N; k++) if (FLU_LIM[f->genre][k] > 0) f->note = fmaxf(f->note, f->m[k] / FLU_LIM[f->genre][k]);
}
#define FLU_COPIES 4
static void fluMesurer(FluMod *f) {
    glFinish(); Uint64 t = SDL_GetPerformanceCounter(); M4 id = m4id();
    if (f->genre == FLU_ANIMONE) {
        int deja = ESP[f->i].charge; if (deja) especeOublier(&ESP[f->i]);          /* déjà en mémoire : relu, pour mesurer comme les autres */
        Espece *e = espece(f->i); Modele *m = &e->modele; Lecteur l = lecteurNeuf(); lecteurJouer(&l, m, "attente");
        dessinerModele(m, id, &l, 0, 1, 1, 1, 1); glFinish(); f->m[FM_LIRE] = fluMs(t);      /* le premier dessin envoie le modèle à la carte graphique */
        t = SDL_GetPerformanceCounter(); for (int k = 0; k < FLU_COPIES; k++) dessinerModele(m, id, &l, 0, 1, 1, 1, 1);
        glFinish(); f->m[FM_DESSIN] = fluMs(t) / FLU_COPIES;
        size_t pt = m->peau ? VFOS : VF, s = (size_t)m->mesh.n; for (int k = 0; k < m->nlod; k++) s += (size_t)m->lod[k].n;
        f->m[FM_MEMOIRE] = s * pt * 4 / 1048576.f;
        f->m[FM_PRES] = e->triangles; f->m[FM_CARTE] = m->nlod > 0 ? m->trianglesLod[1] : e->triangles; f->m[FM_LOIN] = m->nlod > 1 ? m->trianglesLod[2] : f->m[FM_CARTE];
        if (!deja) especeOublier(e);
    } else {
        Mesh me = fluMaille(f); dessinerM(&me, id); glFinish(); f->m[FM_LIRE] = fluMs(t);
        t = SDL_GetPerformanceCounter(); for (int k = 0; k < FLU_COPIES; k++) dessinerM(&me, id);
        glFinish(); f->m[FM_DESSIN] = fluMs(t) / FLU_COPIES;
        f->m[FM_CARTE] = me.n / 3; f->m[FM_MEMOIRE] = me.n * (float)VF * 4 / 1048576.f; liberer(&me);
    }
    fluNoter(f);
}
static int fluComparer(const void *a, const void *b) { float x = ((const FluMod *)a)->note, y = ((const FluMod *)b)->note; return x < y ? 1 : x > y ? -1 : 0; }
/* ce qui dépasse, le pire d'abord : « 16 800 triangles de près (limite 12 000) » */
static int fluPire(const FluMod *f) {
    int p = FM_CARTE; float r = -1; for (int k = 0; k < FM_N; k++) if (FLU_LIM[f->genre][k] > 0 && f->m[k] / FLU_LIM[f->genre][k] > r) { r = f->m[k] / FLU_LIM[f->genre][k]; p = k; }
    return p;
}
static void fluValeur(char *b, size_t n, int k, float v) {
    if (k <= FM_LOIN) { if (v >= 1000) snprintf(b, n, "%d %03d", (int)v / 1000, (int)v % 1000); else snprintf(b, n, "%d", (int)v); }
    else { snprintf(b, n, v < 10 ? "%.1f%s" : "%.0f%s", v, FM_UNITE[k]); char *p = strchr(b, '.'); if (p) *p = ','; }
}
static void fluEcrire(void) {                 /* <données>/fluidite.txt : à lire sur un PC */
    size_t cap = 400 + (size_t)FLU.n * 220, o = 0; char *t = (char *)malloc(cap); if (!t) return;
    o += (size_t)snprintf(t + o, cap - o, "Animone 3D, test de fluidité : %d modèles, %d trop lourds\nLe pire d'abord ; * = trop lourd\n\n", FLU.n, FLU.lourds);
    for (int i = 0; i < FLU.n && o < cap; i++) { FluMod *f = &FLU.m[i]; o += (size_t)snprintf(t + o, cap - o, "%s %s : %s", f->note > 1 ? "*" : " ", FLU_GENRE[f->genre], f->nom);
        for (int k = 0; k < FM_N && o < cap; k++) if (FLU_LIM[f->genre][k] > 0) { char v[24]; fluValeur(v, sizeof v, k, f->m[k]); o += (size_t)snprintf(t + o, cap - o, " ; %s %s", FM_NOM[k], v); }
        if (o < cap) o += (size_t)snprintf(t + o, cap - o, "\n"); }
    ecrireDonnee("fluidite.txt", t); free(t);
}
static int fluiditeLignes(void) { return FLU.etat != 2 ? 0 : FLU.tous ? FLU.n : FLU.lourds; }
static void fluiditeFermer(void) {
    if (FLU.etat == 1) FLU.etat = 0;
    liberer(&FLU.maille); FLU.vu = -1; pageOuvrir(PG_OPTIONS); MN.sel = OPT_FLUIDITE;
}
static void fluiditeMaj(float dt, int retour) {
    if (retour) { fluiditeFermer(); return; }
    if (FLU.etat != 1) {
        if (IN.a && !IN.tap) fluiditeLancer();             /* (toucher une ligne la choisit, sans relancer le test) */
        else if (IN.y && FLU.etat == 2) { FLU.tous ^= 1; MN.sel = MN.premier = 0; }
        return;
    }
    /* en cours : autant de modèles qu'il en tient dans un peu moins d'une image, un au moins ; la page montre où l'on en est */
    FLU.duree += dt; Stats garde = STATS; Uint64 t = SDL_GetPerformanceCounter();
    V3 oeil = v3(1.25f, 1.05f, 2.7f); int c = 160;      /* une petite image : c'est le poids du modèle qu'on mesure, pas la surface à remplir */
    glViewport(0, 0, c, c); glDepthMask(GL_TRUE); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    scene3D(m4regard(oeil, v3(0, .6f, 0), v3(0, 1, 0)), m4persp(34 * PI / 180, 1, .1f, 60), oeil, &C.amb); glDepthFunc(GL_LEQUAL);
    do { glClear(GL_DEPTH_BUFFER_BIT); fluMesurer(&FLU.m[FLU.fait++]); } while (FLU.fait < FLU.n && fluMs(t) < (AUTOTEST ? 400 : 12));     /* (test : le rendu sans carte graphique est lent, on affiche moins souvent) */
    glDepthFunc(GL_LESS); glViewport(0, 0, ECR_L, ECR_H); STATS = garde;
    if (FLU.fait < FLU.n) return;
    qsort(FLU.m, (size_t)FLU.n, sizeof(FluMod), fluComparer);
    for (int i = 0; i < FLU.n; i++) FLU.lourds += FLU.m[i].note > 1;
    FLU.etat = 2; FLU.tous = FLU.lourds == 0; fluEcrire();
    SDL_Log("fluidité : %d modèles, %d trop lourds (le pire : %s)", FLU.n, FLU.lourds, FLU.n ? FLU.m[0].nom : "-");
}
static void fluiditeDessiner(void) {
    char b[200], v[32], lim[32]; cadre("Test de fluidité"); e2Toile();
    float px = PAN_X + 28, pw = W - PAN_X - 40 - 56;
    if (FLU.etat == 0) {
        wrapText("Le jeu lit et dessine un par un tous les Animones, les meubles et les décors, et cherche ceux qui sont trop lourds pour cet appareil.\nÀ lancer sur la Switch : les temps mesurés sont ceux de la console. Le test peut durer une minute ou deux.", LST_X + 10, LST_Y + 20, LST_W - 20, 23, DOUX2, 32, -1, 1);
        text("L'image de maintenant", px, PAN_Y + 44, 26, INK, 0, 0, INK);
        snprintf(b, sizeof b, "%.0f images par seconde", IPS); text(b, px, PAN_Y + 90, 22, DOUX, 0, 0, INK);
        const int val[2] = {STATS_IMAGE.appels, STATS_IMAGE.triangles + STATS_IMAGE.detail}, max[2] = {300, PERSO_DETAIL == PD_MAX ? 400000 : 150000};
        for (int k = 0; k < 2; k++) { float y = PAN_Y + 136 + k * 74;
            fluValeur(v, sizeof v, FM_PRES, val[k]); fluValeur(lim, sizeof lim, FM_PRES, max[k]);
            snprintf(b, sizeof b, "%s : %s sur %s", k ? "Triangles" : "Dessins", v, lim); text(b, px, y, 21, INK, 0, 0, INK);
            barreUI(px + 6, y + 20, pw - 12, 16, val[k] / (float)max[k], val[k] > max[k] ? HEX(0xe0533d) : MINT); }
        aide("A : lancer le test    B : retour"); return;
    }
    if (FLU.etat == 1) {
        snprintf(b, sizeof b, "%d / %d", FLU.fait, FLU.n); text(b, LST_X + LST_W / 2, LST_Y + 150, 40, INK, 1, 0, INK);
        barreUI(LST_X + 30, LST_Y + 200, LST_W - 60, 24, FLU.fait / (float)(FLU.n ? FLU.n : 1), MINT);
        if (FLU.fait > 0) text(FLU.m[FLU.fait - 1].nom, LST_X + LST_W / 2, LST_Y + 260, 24, DOUX, 1, 0, INK);
        int l = 0; for (int i = 0; i < FLU.fait; i++) l += FLU.m[i].note > 1;
        snprintf(b, sizeof b, "Trop lourds jusqu'ici : %d", l); text(b, px, PAN_Y + 44, 26, INK, 0, 0, INK);
        for (int i = FLU.fait - 1, y = 0; i >= 0 && y < 9; i--) if (FLU.m[i].note > 1) text(FLU.m[i].nom, px, PAN_Y + 94 + y++ * 36, 21, DOUX2, 0, 0, INK);
        aide("B : arrêter"); return;
    }
    int n = fluiditeLignes();
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
        FluMod *f = &FLU.m[MN.premier + k]; int p = fluPire(f); fluValeur(v, sizeof v, p, f->m[p]);
        snprintf(b, sizeof b, "%s%s", v, p <= FM_LOIN ? " tri." : ""); ligneListe(k, MN.premier + k == MN.sel, f->nom, b);
    }
    defilement(n); e2Toile();
    if (!n) wrapText("Aucun modèle trop lourd.", LST_X + 10, LST_Y + 30, LST_W - 20, 24, DOUX2, 32, -1, 1);
    snprintf(b, sizeof b, "%d trop lourds sur %d", FLU.lourds, FLU.n); text(b, px, PAN_Y + 34, 24, FLU.lourds ? HEX(0xc0504a) : INK, 0, 0, INK);
    if (n && MN.sel < n) {
        FluMod *f = &FLU.m[MN.sel]; float y = PAN_Y + 60, h = DH - PAN_Y - 44 - 60 - 6 * 42 - 62 - panBas();      /* l'aperçu, puis les mesures */
        snprintf(b, sizeof b, "%s : %s", FLU_GENRE[f->genre], f->nom);
        if (f->genre == FLU_ANIMONE) dexApercu(f->i, px, y, pw, h, 0);
        else {
            if (FLU.vu != MN.sel) { liberer(&FLU.maille); FLU.maille = fluMaille(f); FLU.vu = MN.sel; }
            float r = f->genre == FLU_DECOR ? 5.6f : 3.4f;
            if (apercuDebut(px, y, pw, h, v3(0, r * .5f, r), v3(0, f->genre == FLU_DECOR ? .8f : .5f, 0))) { dessinerM(&FLU.maille, m4rotY(TEMPS * .7f)); apercuFin(); }
        }
        y += h + 22; text(b, px, y, 23, INK, 0, 0, INK); y += 36;
        for (int k = 0; k < FM_N; k++) { float l = FLU_LIM[f->genre][k]; if (l <= 0) continue;
            int trop = f->m[k] > l; fluValeur(v, sizeof v, k, f->m[k]); fluValeur(lim, sizeof lim, k, l);
            text(FM_NOM[k], px, y, 18, trop ? HEX(0xc0504a) : DOUX2, 0, 0, INK);
            barreUI(px + 220, y - 6, pw - 220 - 180, 12, f->m[k] / l, trop ? HEX(0xe0533d) : MINT);
            snprintf(b, sizeof b, "%s / %s", v, lim); text(b, px + pw, y, 18, trop ? HEX(0xc0504a) : DOUX2, 2, 0, INK); y += 42; }
    }
    aide(FLU.tous ? "Y : seulement les trop lourds    A : refaire le test    B : retour" : "Y : tous les modèles    A : refaire le test    B : retour");
}
