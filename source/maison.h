/* maison.h — décorer sa maison (zone 1, étape 4), comme Animone 2D (maison.h, village.h) :
   - les meubles : les objets « meuble » du sac (boutiques, coffres, cadeaux) se posent sur une case de la maison
     (Menu → Décorer, seulement chez soi). On les range dans le sac d'un autre appui. Chaque étage a les siens.
     L'image d'un meuble vient de son nom : « meuble-<sorte>[-<style>] » (lit, chaise, baignoire… ; standard, noel, asie,
     rustique, moderne), dessiné par mobilier() de decors.h et teinté selon le style ;
   - le sol et les murs : un choix de contenu/maison.json (sols : une tuile de l'intérieur ; murs : deux couleurs et un motif),
     gratuit, sur toute la maison (étage et sous-sol compris) ;
   - les vitrines (objets « vitrine » des cartes, au sous-sol) : les trouvailles d'une collection, exposées ;
   - en visite chez un voisin (village.h) : ses meubles, son sol et ses murs, que le NAS donne avec le village. */
#pragma once

#define MAX_STYLES 40
typedef struct { char id[32], nom[40]; char sol; V3 c1, c2; int motif; } StyleMaison;
static StyleMaison SOLS[MAX_STYLES], MURS[MAX_STYLES]; static int NSOLS = -1, NMURS;
/* les sols des intérieurs : leur caractère dans les cartes (le même tableau que SOL_CAR de tools/convertir_cartes.py) */
static const struct { const char *nom; char c; } SOLS_INT[] = {
    {"parquet", 'a'}, {"parquet-clair", 'b'}, {"carrelage", 'j'}, {"carrelage-bleu", 'q'}, {"tapis-rose", 's'}, {"tapis-bleu", 'y'},
    {"tapis-vert", 'A'}, {"paillasson", 'B'}, {"tatami", 'C'}, {"pierre", 'D'}, {"parquet-sombre", 'E'}, {"marbre", 'F'},
    {"terre-battue", 'G'}, {"parquet-blanc", 'H'}, {"parquet-acajou", 'I'}, {"damier", 'J'}, {"carrelage-vert", 'K'},
    {"moquette-grise", 'L'}, {"moquette-violette", 'Q'}, {"tomettes", 'U'}, {"tapis-noel", 'V'}};
/* le motif des murs d'Animone 2D, en 3D : 0 uni, 1 des rayures, 2 un lambris en bas, 3 une frise (carte.h, construireMurs) */
static int motifMur(const char *m) {
    if (!strcmp(m, "uni")) return 0;
    if (!strcmp(m, "rayures") || !strcmp(m, "shoji") || !strcmp(m, "bande")) return 1;
    if (!strcmp(m, "lambris") || !strcmp(m, "planches") || !strcmp(m, "briques") || !strcmp(m, "pierre")) return 2;
    return 3;
}
static void stylesCharger(void) {
    if (NSOLS >= 0) return;
    NSOLS = NMURS = 0;
    cJSON *j = lireJSON("maison.json"), *it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "sols")) if (NSOLS < MAX_STYLES) {
        StyleMaison *s = &SOLS[NSOLS]; memset(s, 0, sizeof *s);
        snprintf(s->id, sizeof s->id, "%s", jstr(it, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        const char *t = jstr(it, "tuile", s->id);
        for (size_t k = 0; k < sizeof SOLS_INT / sizeof *SOLS_INT; k++) if (!strcmp(SOLS_INT[k].nom, t)) s->sol = SOLS_INT[k].c;
        if (s->id[0] && s->sol) NSOLS++;
    }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "murs")) if (NMURS < MAX_STYLES) {
        StyleMaison *s = &MURS[NMURS]; memset(s, 0, sizeof *s);
        snprintf(s->id, sizeof s->id, "%s", jstr(it, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        s->c1 = couleurHex(jstr(it, "couleur", "#f3e6d0")); s->c2 = couleurHex(jstr(it, "couleur2", "#e6d4b8")); s->motif = motifMur(jstr(it, "motif", "rayures"));
        if (s->id[0]) NMURS++;
    }
    cJSON_Delete(j);
}
static int styleIdx(StyleMaison *L, int n, const char *id) { for (int i = 0; i < n; i++) if (!strcmp(L[i].id, id)) return i; return -1; }

/* ---------------------------------------------------------------- les meubles de la maison où l'on est (la mienne, ou celle du voisin) */
static int maisonVisite(void) { return VQ.visite && VQ.visiteT >= 1 && VQ.visiteT <= NB_TERRAINS; }
static const char *maisonSol(void) { return maisonVisite() ? VQ.t[VQ.visiteT].sol : P.maisonSol; }
static const char *maisonMur(void) { return maisonVisite() ? VQ.t[VQ.visiteT].mur : P.maisonMur; }
static int meublesN(void) { return maisonVisite() ? VQ.t[VQ.visiteT].nmeub : P.nmeubles; }
static Meuble *meubleK(int i) { return maisonVisite() ? &VQ.t[VQ.visiteT].meub[i] : &P.meubles[i]; }
/* la carte d'un meuble : « » pour le rez-de-chaussée (comme Animone 2D), sinon l'étage ou le sous-sol */
static const char *carteMeuble(void) { return strstr(C.id, "-etage") || strstr(C.id, "-sous-sol") ? C.id : ""; }
static int meubleIci(const Meuble *m) { return C.maison && !strcmp(m->carte, carteMeuble()); }

/* la sorte d'un meuble (pour mobilier()) et son style (une teinte), d'après l'identifiant de l'objet */
static const char *STYLES_MEUBLE[] = {"standard", "noel", "asie", "rustique", "moderne"};
static void meubleSorte(const char *id, char *sorte, size_t n, int *style) {
    *style = 0;
    const char *s = strncmp(id, "meuble-", 7) ? id : id + 7; snprintf(sorte, n, "%s", s);
    for (int k = 0; k < 5; k++) { size_t l = strlen(sorte), ls = strlen(STYLES_MEUBLE[k]);
        if (l > ls + 1 && sorte[l - ls - 1] == '-' && !strcmp(sorte + l - ls, STYLES_MEUBLE[k])) { sorte[l - ls - 1] = 0; *style = k; } }
    if (!strcmp(sorte, "etagere") && *style == 0 && !strcmp(s, "etagere")) snprintf(sorte, n, "etagere-pots");   /* l'étagère d'origine */
    if (!strcmp(sorte, "lampe") && *style == 2) snprintf(sorte, n, "lanterne-papier");
    if (!strcmp(sorte, "etabli")) snprintf(sorte, n, "comptoir");
}
static const float TEINTES[5][3] = {{1, 1, 1}, {1.12f, .86f, .86f}, {1.08f, .9f, .8f}, {.86f, .76f, .66f}, {.9f, .97f, 1.08f}};
/* un meuble qui ne bloque pas le passage : on marche dessus */
static int meublePlat(const char *sorte) { return !strcmp(sorte, "tapis") || !strcmp(sorte, "coussin"); }
/* l'orientation : dos au mur le plus proche (comme mobilier() pour les meubles des cartes) */
static float meubleAngle(int x, int z) {
    int dh = z, db = C.H - 1 - z, dg = x, dd = C.L - 1 - x, m = dh; float a = 0;
    if (db < m) { m = db; a = PI; }
    if (dg < m) { m = dg; a = PI / 2; }
    if (dd < m) { a = -PI / 2; }
    return a;
}

/* les maillages des meubles : un par sorte, faits à la demande */
static struct { char sorte[28]; Mesh m; } MEUB[48]; static int NMEUB;
static Mesh *meubleMesh(const char *sorte) {
    for (int i = 0; i < NMEUB; i++) if (!strcmp(MEUB[i].sorte, sorte)) return &MEUB[i].m;
    if (NMEUB >= 48) return &MEUB[0].m;
    Constr c = {0};
    if (!mobilier(&c, sorte, v3(0, 0, 0), 1, 0, 3, 3))       /* une sorte inconnue : une caisse en bois */
        { cBoite(&c, transfo(v3(0, .25f, 0), v3(0, 0, 0), v3(.3f, .25f, .3f)), couleurHex("#a8743e"), 0);
          cBoite(&c, transfo(v3(0, .25f, .301f), v3(0, 0, 0), v3(.22f, .17f, .001f)), couleurHex("#6b4426"), 0); }
    snprintf(MEUB[NMEUB].sorte, sizeof MEUB[NMEUB].sorte, "%s", sorte); MEUB[NMEUB].m = envoyer(&c);
    return &MEUB[NMEUB++].m;
}
static void meubleDessiner(const char *id, int x, int z, float alpha, float pulse) {
    char sorte[28]; int st; meubleSorte(id, sorte, sizeof sorte, &st);
    V3 p = v3(x + .5f, hauteurSol(x + .5f, z + .5f), z + .5f);
    if (!boiteVisible(vadd(p, v3(-.6f, 0, -.6f)), vadd(p, v3(.6f, 2.2f, .6f)))) return;
    const float *t = TEINTES[st];
    if (alpha < 1) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
    dessiner(meubleMesh(sorte), m4mul(m4trans(p), m4rotY(meubleAngle(x, z))), t[0] * pulse, t[1] * pulse, t[2] * pulse, alpha);
    if (alpha < 1) glDisable(GL_BLEND);
}

/* ---------------------------------------------------------------- à la lecture de la carte (carte.h) : le sol et les murs */
static void maisonStyleCarte(void) {
    stylesCharger();
    int s = styleIdx(SOLS, NSOLS, maisonSol());
    if (s >= 0) for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) if (C.sol[y][x] != 'B') C.sol[y][x] = SOLS[s].sol;   /* (pas le paillasson) */
    int m = styleIdx(MURS, NMURS, maisonMur());
    if (m >= 0) { C.mur = MURS[m].c1; C.mur2 = MURS[m].c2; C.murMotif = MURS[m].motif; }
}
/* à l'arrivée (vie.h, vieCarte) : les meubles bloquent leur case */
static void maisonCarte(void) {
    if (!C.maison) return;
    for (int i = 0; i < meublesN(); i++) { Meuble *m = meubleK(i); if (!meubleIci(m) || m->x < 0 || m->z < 0 || m->x >= C.L || m->z >= C.H) continue;
        char sorte[28]; int st; meubleSorte(m->id, sorte, sizeof sorte, &st);
        if (!meublePlat(sorte)) { C.bloque[m->z][m->x] = 1; C.haut[m->z][m->x] = 10; } }
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_VITRINE) {     /* une vitrine : on ne passe pas au travers */
        int x = (int)C.pnj[i].x, z = (int)C.pnj[i].z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; C.haut[z][x] = 14; } }
}
/* recharger la carte (le sol ou les murs ont changé) sans bouger le joueur */
static void maisonRecharger(void) {
    float x = M.x, z = M.z, a = M.angle, ca = M.camAngle; char id[40]; snprintf(id, sizeof id, "%s", C.id);
    C.id[0] = 0; mondeEntrer(id, x, z);       /* (C.id vidé : mondeEntrer relit la carte) */
    M.angle = a; M.camAngle = ca; M.banniere = 0;
}

/* ---------------------------------------------------------------- décorer (Menu → Décorer, chez soi) */
static struct {
    int on, mode;                 /* mode : 0 les meubles, 1 le sol, 2 les murs */
    int x, z, sel;                /* le curseur ; le meuble choisi dans la liste */
    char liste[64][32]; int nliste;
    char msg[120];
} DEC;
static void decorListe(void) {
    DEC.nliste = 0;
    for (int i = 0; i < P.nsac && DEC.nliste < 64; i++) if (P.sac[i].n > 0 && !strcmp(jstr(objetDe(P.sac[i].id), "type", ""), "meuble")) snprintf(DEC.liste[DEC.nliste++], 32, "%s", P.sac[i].id);
    if (DEC.sel >= DEC.nliste) DEC.sel = DEC.nliste ? DEC.nliste - 1 : 0;
}
static int decorPossible(void) { return C.maison && !maisonVisite(); }
static void decorOuvrir(void) {
    memset(&DEC, 0, sizeof DEC); DEC.on = 1;
    DEC.x = (int)floorf(M.x + sinf(M.angle)); DEC.z = (int)floorf(M.z + cosf(M.angle));     /* la case devant le joueur */
    if (DEC.x < 0 || DEC.z < 0 || DEC.x >= C.L || DEC.z >= C.H) { DEC.x = (int)M.x; DEC.z = (int)M.z; }
    decorListe();
    snprintf(DEC.msg, sizeof DEC.msg, "%s", DEC.nliste ? "Choisis un meuble et une place." : "Tu n'as pas de meuble dans ton sac : on en vend à la boutique !");
}
static int meubleSur(int x, int z) { for (int i = 0; i < P.nmeubles; i++) if (meubleIci(&P.meubles[i]) && P.meubles[i].x == x && P.meubles[i].z == z) return i; return -1; }
/* une place libre : pas un mur, pas un meuble de la carte, pas devant une porte, pas sous les pieds du joueur */
static int decorLibre(int x, int z) {
    if (x < 0 || z < 0 || x >= C.L || z >= C.H || C.bloque[z][x]) return 0;
    if (x == (int)floorf(M.x) && z == (int)floorf(M.z)) return 0;
    for (int i = 0; i < C.npass; i++) if (abs(C.pass[i].x - x) + abs(C.pass[i].y - z) <= 1) return 0;
    for (int i = 0; i < C.npnj; i++) if ((int)C.pnj[i].x == x && (int)C.pnj[i].z == z && C.pnj[i].sorte != HB_LUMIERE) return 0;
    return 1;
}
static void decorPoser(void) {
    int m = meubleSur(DEC.x, DEC.z);
    if (m >= 0) {                                   /* un meuble déjà là : on le range dans le sac */
        sacAjouter(P.meubles[m].id, 1); snprintf(DEC.msg, sizeof DEC.msg, "%s rangé dans le sac.", nomObjet(P.meubles[m].id));
        C.bloque[DEC.z][DEC.x] = 0; C.haut[DEC.z][DEC.x] = 0;
        memmove(&P.meubles[m], &P.meubles[m + 1], sizeof(Meuble) * (size_t)(P.nmeubles - m - 1)); P.nmeubles--;
        decorListe(); sauvegarder(); return;
    }
    if (!DEC.nliste) { snprintf(DEC.msg, sizeof DEC.msg, "Tu n'as plus de meuble dans ton sac."); return; }
    if (!decorLibre(DEC.x, DEC.z) || P.nmeubles >= MAX_MEUBLES) { snprintf(DEC.msg, sizeof DEC.msg, P.nmeubles >= MAX_MEUBLES ? "Ta maison est pleine (%d meubles au plus) !" : "Pas de place ici.", MAX_MEUBLES); return; }
    const char *id = DEC.liste[DEC.sel]; Meuble *k = &P.meubles[P.nmeubles++];
    snprintf(k->id, sizeof k->id, "%s", id); k->x = DEC.x; k->z = DEC.z; snprintf(k->carte, sizeof k->carte, "%s", carteMeuble());
    char sorte[28]; int st; meubleSorte(id, sorte, sizeof sorte, &st);
    if (!meublePlat(sorte)) { C.bloque[DEC.z][DEC.x] = 1; C.haut[DEC.z][DEC.x] = 10; }
    sacAjouter(id, -1); snprintf(DEC.msg, sizeof DEC.msg, "%s posé !", nomObjet(id));
    decorListe(); sauvegarder();
}
static void decorStyle(int d) {
    stylesCharger();
    StyleMaison *L = DEC.mode == 1 ? SOLS : MURS; int n = DEC.mode == 1 ? NSOLS : NMURS; if (!n) return;
    char *cur = DEC.mode == 1 ? P.maisonSol : P.maisonMur; int i = styleIdx(L, n, cur);
    i = i < 0 ? (d > 0 ? 0 : n - 1) : (i + d + n) % n;
    snprintf(cur, 32, "%s", L[i].id);
    snprintf(DEC.msg, sizeof DEC.msg, "%s : %s (%d/%d)", DEC.mode == 1 ? "Sol" : "Murs", L[i].nom, i + 1, n);
    maisonRecharger(); DEC.on = 1;
}
/* les boutons du bas (au doigt aussi) : « < », le choix, « > », « Poser », « Fini » ; les onglets en haut */
static void decorBoutons(float *y, float *h, float *xg, float *xc, float *wc, float *xd, float *xp, float *wp, float *xf, float *wf) {
    *h = 76 * ECH; *y = ECR_H - *h - 24 * ECH;
    *xg = 40 * ECH; *xc = *xg + 80 * ECH; *wc = 380 * ECH; *xd = *xc + *wc + 10 * ECH;
    *xp = *xd + 90 * ECH; *wp = 250 * ECH; *wf = 190 * ECH; *xf = ECR_L - 40 * ECH - *wf;
}
static void decorOnglet(int k, float *x, float *y, float *w, float *h) { *w = 170 * ECH; *h = 58 * ECH; *x = ECR_L - 40 * ECH - (3 - k) * (*w + 10 * ECH); *y = 30 * ECH; }
static void decorFermer(void) { DEC.on = 0; sauvegarder(); }
/* la case visée au doigt : celle dont le centre, à l'écran, est le plus près du toucher */
static int decorCaseTouchee(float tx, float ty, int *rx, int *rz) {
    float best = 1e9f; int ok = 0;
    for (int z = 0; z < C.H; z++) for (int x = 0; x < C.L; x++) { float sx, sy;
        if (!versEcran(v3(x + .5f, hauteurSol(x + .5f, z + .5f), z + .5f), &sx, &sy)) continue;
        float d = (sx - tx) * (sx - tx) + (sy - ty) * (sy - ty); if (d < best) { best = d; *rx = x; *rz = z; ok = 1; } }
    return ok && best < (90 * ECH) * (90 * ECH);
}
static int decorMaj(void) {
    if (!DEC.on) return 0;
    float by, bh, xg, xc, wc, xd, xp, wp, xf, wf; decorBoutons(&by, &bh, &xg, &xc, &wc, &xd, &xp, &wp, &xf, &wf);
    if (IN.y) { DEC.mode = (DEC.mode + 1) % 3; return 1; }
    for (int k = 0; k < 3; k++) { float x, y, w, h; decorOnglet(k, &x, &y, &w, &h); if (touche(x, y, w, h)) { DEC.mode = k; return 1; } }
    if (IN.b || touche(xf, by, wf, bh)) { decorFermer(); return 1; }
    if (DEC.mode) {                                  /* le sol ou les murs */
        if (IN.gauche || IN.haut || touche(xg, by, 70 * ECH, bh)) decorStyle(-1);
        else if (IN.droite || IN.bas || IN.a || touche(xd, by, 70 * ECH, bh)) decorStyle(1);
        return 1;
    }
    /* les flèches suivent la caméra : « haut » = s'éloigner de la caméra */
    int dx = 0, dz = 0;
    if (IN.haut || IN.bas || IN.gauche || IN.droite) {
        float fx = -sinf(M.camAngle), fz = -cosf(M.camAngle), rx = cosf(M.camAngle), rz = -sinf(M.camAngle), vx = 0, vz = 0;
        if (IN.haut) { vx += fx; vz += fz; } if (IN.bas) { vx -= fx; vz -= fz; }
        if (IN.droite) { vx += rx; vz += rz; } if (IN.gauche) { vx -= rx; vz -= rz; }
        if (fabsf(vx) > fabsf(vz)) dx = vx > 0 ? 1 : -1; else dz = vz > 0 ? 1 : -1;
    }
    if ((dx || dz) && DEC.x + dx >= 0 && DEC.z + dz >= 0 && DEC.x + dx < C.L && DEC.z + dz < C.H) { DEC.x += dx; DEC.z += dz; }
    if (IN.menu && DEC.nliste) DEC.sel = (DEC.sel + 1) % DEC.nliste;          /* (manette : + ou X change de meuble) */
    if (touche(xg, by, 70 * ECH, bh) && DEC.nliste) { DEC.sel = (DEC.sel + DEC.nliste - 1) % DEC.nliste; return 1; }
    if (touche(xd, by, 70 * ECH, bh) && DEC.nliste) { DEC.sel = (DEC.sel + 1) % DEC.nliste; return 1; }
    if (IN.a || touche(xp, by, wp, bh)) { decorPoser(); return 1; }
    if (IN.tap && IN.ty < by - 10 * ECH && IN.ty > 100 * ECH) {            /* toucher une case : le curseur y va ; une 2e fois : poser */
        int x = 0, z = 0; if (decorCaseTouchee(IN.tx, IN.ty, &x, &z)) { if (x == DEC.x && z == DEC.z) decorPoser(); else { DEC.x = x; DEC.z = z; } }
    }
    return 1;
}
static void decorDessiner3D(void) {
    if (!DEC.on || DEC.mode) return;
    int m = meubleSur(DEC.x, DEC.z), ok = m < 0 && DEC.nliste && decorLibre(DEC.x, DEC.z);
    V3 c = m >= 0 ? couleurHex("#78aaff") : ok ? couleurHex("#78e6a0") : couleurHex("#ff6e6e");
    float pu = .85f + .15f * sinf(TEMPS * 6);
    V3 p = v3(DEC.x + .5f, hauteurSol(DEC.x + .5f, DEC.z + .5f) + .02f, DEC.z + .5f);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    dessiner(&HALO_M, m4mul(m4trans(p), m4echelle(v3(.5f * pu, .01f, .5f * pu))), c.x, c.y, c.z, .55f);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    if (ok) meubleDessiner(DEC.liste[DEC.sel], DEC.x, DEC.z, .55f + .2f * sinf(TEMPS * 4), 1.1f);
}
static void bouton2D(const char *t, float x, float y, float w, float h, unsigned fond, int actif) {
    rectR(x, y, w, h, 18 * ECH, C4(actif ? 0xe8642c : fond, 1)); texteC(t, x + w / 2, y + h / 2 - 15 * ECH, 28 * ECH, C4(actif ? 0xffffff : 0x2b2236, 1));
}
static void decorDessiner2D(void) {
    if (!DEC.on) return;
    float by, bh, xg, xc, wc, xd, xp, wp, xf, wf; decorBoutons(&by, &bh, &xg, &xc, &wc, &xd, &xp, &wp, &xf, &wf);
    static const char *N[3] = {"Meubles", "Sol", "Murs"};
    texte("Décorer ta maison", 40 * ECH, 40 * ECH, 32 * ECH, C4(0xffffff, 1));
    for (int k = 0; k < 3; k++) { float x, y, w, h; decorOnglet(k, &x, &y, &w, &h); bouton2D(N[k], x, y, w, h, 0xfff6ea, k == DEC.mode); }
    float mw = largeurTexte(DEC.msg, 22 * ECH) + 50 * ECH;
    rectR(ECR_L / 2 - mw / 2, by - 66 * ECH, mw, 48 * ECH, 22 * ECH, C4(0xfff8ec, .95f)); texteC(DEC.msg, ECR_L / 2, by - 56 * ECH, 22 * ECH, C4(0x2b2236, 1));
    bouton2D("<", xg, by, 70 * ECH, bh, 0xfff6ea, 0); bouton2D(">", xd, by, 70 * ECH, bh, 0xfff6ea, 0);
    rectR(xc, by, wc, bh, 18 * ECH, C4(0xfff8ec, .97f));
    char b[96];
    if (DEC.mode) {
        stylesCharger(); StyleMaison *L = DEC.mode == 1 ? SOLS : MURS; int n = DEC.mode == 1 ? NSOLS : NMURS, i = styleIdx(L, n, DEC.mode == 1 ? P.maisonSol : P.maisonMur);
        if (i >= 0) { V3 c1 = DEC.mode == 1 ? couleurSolNom(L[i].sol) : L[i].c1, c2 = L[i].c2;
            rectR(xc + 14 * ECH, by + 14 * ECH, 48 * ECH, 48 * ECH, 10 * ECH, (Coul){c1.x, c1.y, c1.z, 1});
            if (DEC.mode == 2 && L[i].motif) rectR(xc + 14 * ECH, by + 46 * ECH, 48 * ECH, 16 * ECH, 6 * ECH, (Coul){c2.x, c2.y, c2.z, 1}); }
        texte(i >= 0 ? L[i].nom : "D'origine", xc + 76 * ECH, by + 22 * ECH, 25 * ECH, C4(0x2b2236, 1));
        texte("gratuit", xc + 76 * ECH, by + 50 * ECH, 17 * ECH, C4(0x6d6077, 1));
    } else if (DEC.nliste) {
        snprintf(b, sizeof b, "%s", nomObjet(DEC.liste[DEC.sel])); texte(b, xc + 20 * ECH, by + 12 * ECH, 25 * ECH, C4(0x2b2236, 1));
        snprintf(b, sizeof b, "x%d  (%d/%d)", sacCompte(DEC.liste[DEC.sel]), DEC.sel + 1, DEC.nliste); texte(b, xc + 20 * ECH, by + 46 * ECH, 18 * ECH, C4(0x6d6077, 1));
    } else texteC("Aucun meuble", xc + wc / 2, by + 24 * ECH, 25 * ECH, C4(0x6d6077, 1));
    if (!DEC.mode) bouton2D(meubleSur(DEC.x, DEC.z) >= 0 ? "Ranger" : "Poser", xp, by, wp, bh, meubleSur(DEC.x, DEC.z) >= 0 ? 0xc9dcff : 0xbff0d0, 0);
    bouton2D("Fini", xf, by, wf, bh, 0xe2dcd2, 0);
    if (!TACTILE) { const char *a = DEC.mode ? "Gauche / droite : changer    Y : meubles, sol, murs    B : fini" : "Flèches : la case    A : poser / ranger    X : meuble suivant    Y : sol, murs    B : fini";
        texteC(a, ECR_L / 2, by - 96 * ECH, 18 * ECH, C4(0xffffff, 1)); }
}

/* ---------------------------------------------------------------- les vitrines de collection */
static int vitrineCat(const Habitant *h) { collectionsCharger(); for (int c = 0; c < NCCAT; c++) if (!strcmp(CCAT[c].id, h->role)) return c; return -1; }
static void vitrineVoir(Habitant *h) {
    int c = vitrineCat(h); M.nlignes = 0; M.ligne = 0;
    if (c < 0) { dire("Une vitrine vide, qui attend une collection."); return; }
    int t = 0, n = collCatCompte(c, &t); char b[200];
    snprintf(b, sizeof b, "La vitrine des %s : %d trouvaille%s sur %d.", CCAT[c].nom, n, n > 1 ? "s" : "", t); dire(b);
    dire(n >= t && t ? "Elle est complète : bravo !" : "Explore pour la remplir : les points brillants des cartes cachent des trouvailles.");
}
static Mesh VIT_SOCLE, VIT_VITRE, VIT_OBJ; static int VIT_INIT;
static void vitrineDessiner(Habitant *h) {
    if (!VIT_INIT) { VIT_INIT = 1; Constr c = {0};
        cBoite(&c, transfo(v3(0, .2f, 0), v3(0, 0, 0), v3(.4f, .2f, .3f)), couleurHex("#a0704a"), 0);
        cBoite(&c, transfo(v3(0, 1.32f, 0), v3(0, 0, 0), v3(.42f, .04f, .32f)), couleurHex("#6b4426"), 0);
        for (int i = 0; i < 4; i++) cBoite(&c, transfo(v3(i & 1 ? .39f : -.39f, .86f, i & 2 ? .29f : -.29f), v3(0, 0, 0), v3(.025f, .46f, .025f)), couleurHex("#6b4426"), 0);
        VIT_SOCLE = envoyer(&c);
        cBoite(&c, transfo(v3(0, .86f, 0), v3(0, 0, 0), v3(.38f, .44f, .28f)), couleurHex("#d2f0ff"), .3f); VIT_VITRE = envoyer(&c);
        cSphere(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(.08f, .08f, .08f)), couleurHex("#ffffff"), .2f, 8, 5); VIT_OBJ = envoyer(&c); }
    V3 p = v3(h->x, hauteurSol(h->x, h->z), h->z);
    if (!boiteVisible(vadd(p, v3(-.5f, 0, -.5f)), vadd(p, v3(.5f, 1.4f, .5f)))) return;
    M4 m = m4mul(m4trans(p), m4rotY(meubleAngle((int)h->x, (int)h->z)));
    dessinerM(&VIT_SOCLE, m);
    int c = vitrineCat(h), k = 0;
    if (c >= 0) { V3 col = CCAT[c].coul;
        for (int i = 0; i < NCITEM && k < 6; i++) if (CITEM[i].cat == c && collConnu(CITEM[i].id)) {      /* les trouvailles : sur deux étagères */
            V3 q = v3(-.24f + (k % 3) * .24f, .55f + (k / 3) * .42f, 0);
            float v = .8f + .2f * (float)(i % 3) / 2;
            dessiner(&VIT_OBJ, m4mul(m, m4mul(m4trans(q), m4rotY(TEMPS + i))), col.x * v, col.y * v, col.z * v, 1); k++; } }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    dessiner(&VIT_VITRE, m, 1, 1, 1, .3f);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}

/* ---------------------------------------------------------------- chaque image, dessin, sauvegarde (vie.h les appelle) */
static int maisonMaj(float dt) { (void)dt; if (DEC.on && (!C.maison || M.nlignes || MN.page)) DEC.on = 0; return decorMaj(); }
static void maisonDessiner3D(void) {
    if (!C.maison) return;
    for (int i = 0; i < meublesN(); i++) { Meuble *m = meubleK(i); if (meubleIci(m)) meubleDessiner(m->id, m->x, m->z, 1, 1); }
    decorDessiner3D();
}
static void maisonDessiner2D(void) { decorDessiner2D(); }
static void maisonSauver(cJSON *j) {
    if (P.nmeubles) { cJSON *a = cJSON_AddArrayToObject(j, "meubles");
        for (int i = 0; i < P.nmeubles; i++) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", P.meubles[i].id);
            cJSON_AddNumberToObject(o, "x", P.meubles[i].x); cJSON_AddNumberToObject(o, "y", P.meubles[i].z);
            if (P.meubles[i].carte[0]) cJSON_AddStringToObject(o, "c", P.meubles[i].carte); cJSON_AddItemToArray(a, o); } }
    if (P.maisonSol[0]) cJSON_AddStringToObject(j, "maisonSol", P.maisonSol);
    if (P.maisonMur[0]) cJSON_AddStringToObject(j, "maisonMur", P.maisonMur);
}
/* les meubles d'une sauvegarde (la mienne, ou celle d'un voisin que le NAS donne) */
static int meublesLire(cJSON *a, Meuble *L, int max) {
    int n = 0; cJSON *o;
    cJSON_ArrayForEach(o, a) if (n < max) { Meuble *m = &L[n];
        snprintf(m->id, sizeof m->id, "%s", jstr(o, "id", "")); m->x = (int)jnum(o, "x", 0); m->z = (int)jnum(o, "y", 0);
        snprintf(m->carte, sizeof m->carte, "%s", jstr(o, "c", ""));
        if (m->id[0] && objetDe(m->id)) n++; }
    return n;
}
static void maisonCharger(cJSON *j) {
    P.nmeubles = meublesLire(cJSON_GetObjectItem(j, "meubles"), P.meubles, MAX_MEUBLES);
    snprintf(P.maisonSol, sizeof P.maisonSol, "%s", jstr(j, "maisonSol", "")); snprintf(P.maisonMur, sizeof P.maisonMur, "%s", jstr(j, "maisonMur", ""));
}
