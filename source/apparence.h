/* apparence.h — l'apparence du héros (demande de steve, 2026-12-14 ; comme « Mon apparence » et la garde-robe d'Animone 2D) :
   coiffure, haut, bas, chaussures, chapeau et accessoire, et une couleur pour chacun (et la peau).
   - contenu/apparence3d.json (page d'admin du NAS → Personnages 3D) : les couleurs proposées, les pièces en formes simples
     (comme meubles3d.json : boite, sphere, cylindre, cone ; « jambe » = sur chaque jambe ; couleur « teinte » = la couleur choisie) ;
   - le héros : un corps de base (tête, yeux, mains, torse et bras de la couleur du haut, jambes couleur peau) + les pièces choisies ;
     deux maillages (le corps, une jambe) refaits quand l'apparence change (joueurMaillage) ;
   - en ligne : l'apparence part avec la présence (« look », lookTexte) ; les autres joueurs sont dessinés avec la leur (apMaillageDe) ;
   - les pièces fermées (« verrou ») s'ouvrent par le drapeau « tenue:<id> » : une médaille (succes.json → « tenue », par son nom),
     la machine à coudre (recettes.json → « tenue ») ou l'achat dans la garde-robe (« prix »). La page : garde_robe.h.
   Inclus après carte.h. */
#pragma once

static const char *AP_CLE[AP_N] = {"peau", "visage", "yeux", "nez", "joues", "cheveux", "haut", "bas", "chaussures", "chapeau", "accessoire"};
static const char *AP_NOM[AP_N] = {"Peau", "Visage", "Yeux", "Nez", "Joues", "Coiffure", "Haut", "Bas", "Chaussures", "Chapeau", "Accessoire"};
#define AP_MAXP 160
#define AP_MAXC 24
typedef struct { char id[24], nom[40], aussi[40], succes[28]; int partie, prix, verrou; cJSON *formes; } Piece;
static Piece APP[AP_MAXP]; static int APN = -1;
static unsigned APC[AP_N][AP_MAXC]; static int APNC[AP_N];
static char AP_DEPART[AP_N][24];
static cJSON *AP_J;
static cJSON *AP_CORPS;            /* le corps de base (la pièce de partie « corps ») : torse, bras, mains, cou, jambe nue */
static int AP_AVEC_VISAGE;         /* des pièces « visage » existent (sinon la tête, les yeux et les joues d'avant) */

static int apAucunPossible(int k) { return k == AP_CHAPEAU || k == AP_ACCESSOIRE || k == AP_BAS || k == AP_NEZ || k == AP_JOUES; }
static int apPartie(const char *cle) { for (int k = 0; k < AP_N; k++) if (!strcmp(cle, AP_CLE[k])) return k; return -1; }
static unsigned apHex(const char *h) { V3 c = couleurHex(h); return 0x1000000u | ((unsigned)(c.x * 255 + .5f) << 16) | ((unsigned)(c.y * 255 + .5f) << 8) | (unsigned)(c.z * 255 + .5f); }
static V3 apV3(unsigned c) { return v3(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f); }
static void apCharger(void) {
    if (APN >= 0) return;
    APN = 0; AP_J = lireJSON("apparence3d.json"); AP_CORPS = NULL; AP_AVEC_VISAGE = 0;
    cJSON *it, *cl = cJSON_GetObjectItem(AP_J, "couleurs");
    for (int k = 0; k < AP_N; k++) { APNC[k] = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(cl, AP_CLE[k])) if (cJSON_IsString(it) && APNC[k] < AP_MAXC) APC[k][APNC[k]++] = apHex(it->valuestring);
        if (!APNC[k]) APC[k][APNC[k]++] = apHex(k == AP_PEAU ? "#f2c9a0" : "#888888"); }
    cJSON *dep = cJSON_GetObjectItem(AP_J, "depart");
    for (int k = 0; k < AP_N; k++) snprintf(AP_DEPART[k], sizeof AP_DEPART[k], "%s", jstr(dep, AP_CLE[k], ""));
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(AP_J, "pieces")) if (APN < AP_MAXP) {
        if (!strcmp(jstr(it, "partie", ""), "corps")) { if (!AP_CORPS) AP_CORPS = cJSON_GetObjectItem(it, "formes"); continue; }
        int k = apPartie(jstr(it, "partie", "")); if (k <= AP_PEAU) continue;
        if (k == AP_VISAGE) AP_AVEC_VISAGE = 1;
        Piece *p = &APP[APN++]; memset(p, 0, sizeof *p); p->partie = k;
        snprintf(p->id, sizeof p->id, "%s", jstr(it, "id", "")); snprintf(p->nom, sizeof p->nom, "%s", jstr(it, "nom", p->id));
        snprintf(p->aussi, sizeof p->aussi, "%s", jstr(it, "aussi", "")); snprintf(p->succes, sizeof p->succes, "%s", jstr(it, "succes", ""));
        p->prix = (int)jnum(it, "prix", 0); p->verrou = cJSON_IsTrue(cJSON_GetObjectItem(it, "verrou")); p->formes = cJSON_GetObjectItem(it, "formes");
    }
    /* la pièce de départ doit exister et être ouverte : sinon la première ouverte de sa partie */
    for (int k = AP_PEAU + 1; k < AP_N; k++) {
        int ok = !AP_DEPART[k][0] && apAucunPossible(k) && k != AP_BAS;
        for (int i = 0; i < APN && !ok; i++) if (APP[i].partie == k && !APP[i].verrou && !strcmp(APP[i].id, AP_DEPART[k])) ok = 1;
        for (int i = 0; i < APN && !ok; i++) if (APP[i].partie == k && !APP[i].verrou) { snprintf(AP_DEPART[k], sizeof AP_DEPART[k], "%s", APP[i].id); ok = 1; }
    }
}
static int apIdx(const char *id) { apCharger(); if (!id || !id[0]) return -1; for (int i = 0; i < APN; i++) if (!strcmp(APP[i].id, id)) return i; return -1; }
/* les choix d'une partie, dans l'ordre : -1 = aucun (chapeau, accessoire, bas), puis ses pièces */
static int apChoix(int k, int *l) { apCharger(); int n = 0; if (apAucunPossible(k)) l[n++] = -1; for (int i = 0; i < APN; i++) if (APP[i].partie == k) l[n++] = i; return n; }
/* ouverte : sans verrou, ou gagnée / achetée (« tenue:<id> »), ou sa médaille obtenue (« succes:<id> », comme les verrous d'Animone 2D) */
static int apLibre(int i) {
    if (i < 0 || !APP[i].verrou) return 1;
    char d[48]; snprintf(d, sizeof d, "tenue:%s", APP[i].id); if (aDrap(d)) return 1;
    if (APP[i].succes[0]) { snprintf(d, sizeof d, "succes:%s", APP[i].succes); if (aDrap(d)) return 1; }
    return 0;
}

/* « chapeau:Couronne », « bas:Bottes », « haut:Kimono » (les tenues des médailles et de la couture, noms d'Animone 2D) -> la pièce */
static int apTenueTrouver(const char *spec) {
    apCharger(); if (!spec || !spec[0]) return -1;
    char t[64]; snprintf(t, sizeof t, "%s", spec); char *nom = strchr(t, ':'); int k = -1;
    if (nom) { *nom++ = 0; k = apPartie(t); } else nom = t;
    for (int passe = 0; passe < 2; passe++)                    /* d'abord dans sa partie, puis partout (les bottes sont des chaussures en 3D) */
        for (int i = 0; i < APN; i++) if ((passe || APP[i].partie == k) && (!strcmp(APP[i].nom, nom) || !strcmp(APP[i].id, nom) || (APP[i].aussi[0] && !strcmp(APP[i].aussi, nom)))) return i;
    return -1;
}
static int apTenueDonner(const char *spec) {
    int i = apTenueTrouver(spec); if (i < 0) return -1;
    char d[48]; snprintf(d, sizeof d, "tenue:%s", APP[i].id); if (!aDrap(d)) poserDrap(d);
    return i;
}

/* ---------------------------------------------------------------- l'apparence (P.look) : pièce vide = celle de départ, « - » = aucune */
static int lookPiece(const Look *l, int k) {
    apCharger(); if (k == AP_PEAU) return -1;
    if (!strcmp(l->piece[k], "-")) return apAucunPossible(k) ? -1 : apIdx(AP_DEPART[k]);
    int i = apIdx(l->piece[k][0] ? l->piece[k] : AP_DEPART[k]);
    if (i >= 0 && APP[i].partie != k) i = -1;
    if (i < 0 && !apAucunPossible(k)) i = apIdx(AP_DEPART[k]);
    return i;
}
static unsigned lookCoul(const Look *l, int k) {
    apCharger();
    if (l->coul[k] & 0x1000000u) return l->coul[k];
    if (k == AP_CHEVEUX || k == AP_HAUT) {                      /* les couleurs de départ de jeu.json (« joueur ») */
        cJSON *jo = cJSON_GetObjectItem(JEU, "joueur"); const char *h = jstr(jo, k == AP_CHEVEUX ? "cheveux" : "habit", "");
        if (h[0]) return apHex(h);
    }
    return APC[k][0];
}
static void lookTexte(const Look *l, char *b, size_t n) {
    size_t o = 0; b[0] = 0;
    for (int k = 0; k < AP_N && o + 1 < n; k++) {
        if (!l->piece[k][0] && !(l->coul[k] & 0x1000000u)) continue;
        if (l->coul[k] & 0x1000000u) o += (size_t)snprintf(b + o, n - o, "%s%s:%s:%06x", o ? "," : "", AP_CLE[k], l->piece[k], l->coul[k] & 0xffffff);
        else o += (size_t)snprintf(b + o, n - o, "%s%s:%s:", o ? "," : "", AP_CLE[k], l->piece[k]);
    }
}
/* l'apparence telle qu'on la voit (pièces et couleurs de départ comprises) : envoyée aux autres joueurs */
static void lookResolu(const Look *l, Look *r) {
    memset(r, 0, sizeof *r);
    for (int k = 0; k < AP_N; k++) {
        r->coul[k] = lookCoul(l, k);
        if (k != AP_PEAU) { int i = lookPiece(l, k); snprintf(r->piece[k], sizeof r->piece[k], "%s", i >= 0 ? APP[i].id : "-"); }
    }
}
static void lookLire(Look *l, const char *t) {
    memset(l, 0, sizeof *l);
    char b[400]; snprintf(b, sizeof b, "%s", t ? t : "");
    for (char *s = strtok(b, ","); s; s = strtok(NULL, ",")) {
        char *p = strchr(s, ':'); if (!p) continue; *p++ = 0;
        char *c = strchr(p, ':'); if (c) *c++ = 0;
        int k = apPartie(s); if (k < 0) continue;
        snprintf(l->piece[k], sizeof l->piece[k], "%s", p);
        if (c && strlen(c) == 6) l->coul[k] = 0x1000000u | ((unsigned)strtoul(c, NULL, 16) & 0xffffff);
    }
}

/* ---------------------------------------------------------------- les maillages du héros */
static V3 apCouleur(const char *c, int k, const Look *l) {
    if (c[0] == '#') return couleurHex(c);
    if (!strncmp(c, "teinte", 6)) { V3 v = apV3(lookCoul(l, k));
        if (!strcmp(c, "teinte-sombre")) return vmul(v, .68f);
        if (!strcmp(c, "teinte-claire")) return v3(v.x + (1 - v.x) * .45f, v.y + (1 - v.y) * .45f, v.z + (1 - v.z) * .45f);
        return v; }
    int q = apPartie(c); if (q >= 0) return apV3(lookCoul(l, q));
    return couleurHex(c);
}
/* les formes d'une pièce : celles du corps (jambe = 0) ou de la jambe (jambe = 1) */
static int apFormes(Constr *c, cJSON *formes, int k, const Look *l, int jambe) {
    cJSON *f; int n = 0;
    cJSON_ArrayForEach(f, formes) {
        if (cJSON_IsTrue(cJSON_GetObjectItem(f, "jambe")) != jambe) continue;
        texForme(f);
        const char *forme = jstr(f, "forme", "boite");
        V3 pos = jv3(f, "pos", v3(0, 0, 0)), rot = jv3(f, "rot", v3(0, 0, 0)), t = jv3(f, "taille", v3(.1f, .1f, .1f));
        V3 col = apCouleur(jstr(f, "couleur", "#888888"), k, l); float lum = (float)jnum(f, "lum", 0);
        int seg = (int)jnum(f, "seg", 8); if (seg < 3) seg = 3; if (seg > 32) seg = 32;
        for (int m = 0; m < (cJSON_IsTrue(cJSON_GetObjectItem(f, "miroir")) ? 2 : 1); m++) {
            V3 p = pos, r = rot; if (m) { p.x = -p.x; r.y = -r.y; r.z = -r.z; }
            M4 mt = transfo(p, r, t);
            if (!strcmp(forme, "sphere")) { int so = (int)jnum(f, "seg", 10), la = (int)jnum(f, "lat", 6); cSphere(c, mt, col, lum, so < 3 ? 3 : so > 32 ? 32 : so, la < 2 ? 2 : la > 24 ? 24 : la); }
            else if (!strcmp(forme, "cylindre") || !strcmp(forme, "cone"))
                cTronc(c, mt, (float)jnum(f, "bas", 1), (float)jnum(f, "haut", !strcmp(forme, "cone") ? 0 : 1), col, lum, seg);
            else if (!strcmp(forme, "prisme")) cPrisme(c, mt, col, lum);
            else cBoite(c, mt, col, lum);
            n++;
        }
    }
    texFin();
    return n;
}
static void persoConstruire(const Look *l, Mesh *corps, Mesh *jambe) {
    apCharger();
    Constr c = {0}, j = {0}; V3 peau = apV3(lookCoul(l, AP_PEAU)), habit = apV3(lookCoul(l, AP_HAUT));
    if (AP_CORPS) { apFormes(&c, AP_CORPS, AP_PEAU, l, 0); apFormes(&j, AP_CORPS, AP_PEAU, l, 1); }   /* le corps de base (admin → Personnages → Corps) */
    else {                                     /* le corps d'avant : torse et bras (la couleur du haut), mains, cou, jambe nue */
        cTronc(&c, transfo(v3(0, .5f, 0), v3(0, 0, 0), v3(1, .42f, 1)), .21f, .15f, habit, 0, 10);
        cSphere(&c, transfo(v3(.22f, .55f, 0), v3(0, 0, 0), v3(.07f, .14f, .07f)), habit, 0, 8, 5);
        cSphere(&c, transfo(v3(-.22f, .55f, 0), v3(0, 0, 0), v3(.07f, .14f, .07f)), habit, 0, 8, 5);
        cSphere(&c, transfo(v3(.23f, .41f, 0), v3(0, 0, 0), v3(.06f, .06f, .06f)), peau, 0, 6, 4);
        cSphere(&c, transfo(v3(-.23f, .41f, 0), v3(0, 0, 0), v3(.06f, .06f, .06f)), peau, 0, 6, 4);
        cTronc(&c, transfo(v3(0, .74f, 0), v3(0, 0, 0), v3(1, .08f, 1)), .08f, .08f, peau, 0, 8);
        cTronc(&j, transfo(v3(0, -.15f, 0), v3(0, 0, 0), v3(1, .3f, 1)), .06f, .06f, peau, 0, 8);
    }
    if (!AP_AVEC_VISAGE) {                     /* sans pièces « visage » : la tête, les yeux et les joues d'avant */
        cSphere(&c, transfo(v3(0, .98f, 0), v3(0, 0, 0), v3(.3f, .29f, .29f)), peau, 0, 14, 10);
        for (int s = -1; s <= 1; s += 2) {
            cSphere(&c, transfo(v3(s * .1f, .96f, .265f), v3(0, 0, 0), v3(.042f, .055f, .03f)), couleurHex("#2a1d16"), 0, 8, 5);
            cSphere(&c, transfo(v3(s * .17f, .89f, .24f), v3(0, 0, 0), v3(.045f, .03f, .02f)), couleurHex("#f2a0a0"), 0, 6, 4);
        }
    }
    for (int k = AP_PEAU + 1; k < AP_N; k++) {
        int i = lookPiece(l, k); if (i < 0) continue;
        apFormes(&c, APP[i].formes, k, l, 0); apFormes(&j, APP[i].formes, k, l, 1);
    }
    *corps = envoyer(&c); *jambe = envoyer(&j);
}
static void dessinerPersoJ(const Mesh *corps, const Mesh *jambe, V3 p, float angle, float marche, float tTemps) {
    float bob = fabsf(sinf(marche)) * 0.05f * (marche != 0);
    M4 base = m4mul(m4trans(v3(p.x, p.y + bob + sinf(tTemps * 2) * 0.008f, p.z)), m4rotY(angle));
    dessinerM(corps, base);
    for (int s = -1; s <= 1; s += 2) {
        float a = marche != 0 ? sinf(marche) * 0.7f * s : 0;
        dessinerM(jambe, m4mul(base, m4mul(m4trans(v3(s * .09f, .32f, 0)), m4rotX(a))));
    }
    dessinerOmbre(v3(p.x, p.y, p.z), 0.33f);
}

/* le héros : ses maillages, refaits quand P.look change */
static Mesh JOUEUR_C, JOUEUR_J; static char JOUEUR_CLE[400]; static int JOUEUR_FAIT;
static void joueurMaillage(void) {
    char k[400]; lookTexte(&P.look, k, sizeof k);
    if (JOUEUR_FAIT && !strcmp(k, JOUEUR_CLE)) return;
    liberer(&JOUEUR_C); liberer(&JOUEUR_J);
    persoConstruire(&P.look, &JOUEUR_C, &JOUEUR_J);
    snprintf(JOUEUR_CLE, sizeof JOUEUR_CLE, "%s", k); JOUEUR_FAIT = 1;
}
static void joueurDessiner(V3 p, float angle, float marche) { joueurMaillage(); dessinerPersoJ(&JOUEUR_C, &JOUEUR_J, p, angle, marche, TEMPS); }

/* les autres joueurs (en ligne) : leurs maillages d'après leur « look », les 12 derniers gardés */
static struct { char cle[400]; Mesh c, j; unsigned vu; } APM[12];
static int apMaillageDe(const char *cle, const Mesh **c, const Mesh **j) {
    if (!cle || !cle[0]) return 0;
    int vieux = 0;
    for (int i = 0; i < 12; i++) { if (APM[i].c.vbo && !strcmp(APM[i].cle, cle)) { APM[i].vu = IMAGE_NO; *c = &APM[i].c; *j = &APM[i].j; return 1; }
        if (APM[i].vu < APM[vieux].vu) vieux = i; }
    liberer(&APM[vieux].c); liberer(&APM[vieux].j);
    Look l; lookLire(&l, cle); persoConstruire(&l, &APM[vieux].c, &APM[vieux].j);
    snprintf(APM[vieux].cle, sizeof APM[vieux].cle, "%s", cle); APM[vieux].vu = IMAGE_NO;
    *c = &APM[vieux].c; *j = &APM[vieux].j; return 1;
}

/* ---------------------------------------------------------------- l'apparence des habitants (atelier → Habitants, demande de steve 2026-12-14)
   contenu/pnj3d.json : « habitants » : "<carte>:<id>" -> une apparence (le texte de lookTexte : « cheveux:courts:6b3b1f,haut:robe:e5544b,… ») ;
   « noms » : "<nom>" -> une apparence pour tous les habitants de ce nom (les infirmières, le marchand ambulant…).
   Sans rien : les pièces de départ, avec les couleurs « cheveux » et « habit » de la carte (comme avant). */
static cJSON *PNJ_J; static int PNJ_LU;
static const char *pnjLookTexte(const char *carte, int id, const char *nom) {
    if (!PNJ_LU) { PNJ_LU = 1; PNJ_J = lireJSON("pnj3d.json"); }
    char k[80]; snprintf(k, sizeof k, "%s:%d", carte ? carte : "", id);
    const char *t = jstr(cJSON_GetObjectItem(PNJ_J, "habitants"), k, "");
    if (!t[0] && nom && nom[0]) t = jstr(cJSON_GetObjectItem(PNJ_J, "noms"), nom, "");
    return t;
}
static void pnjLook(const Habitant *h, const char *cheveux, const char *habit, Look *l) {
    const char *t = pnjLookTexte(C.id, h->id, h->nom);
    if (t[0]) { lookLire(l, t); return; }
    memset(l, 0, sizeof *l); l->coul[AP_CHEVEUX] = apHex(cheveux); l->coul[AP_HAUT] = apHex(habit);
}
static void pnjApparence(Habitant *h, const char *cheveux, const char *habit) {
    Look l; pnjLook(h, cheveux, habit, &l);
    persoConstruire(&l, &h->corps, &h->jambe);
}
/* les habitants que le jeu ajoute lui-même (joueurs de cartes, marchands) : seulement si l'atelier leur a donné une apparence par leur nom */
static void pnjSiNomme(Habitant *h) {
    const char *t = pnjLookTexte("", -1, h->nom); if (!t[0]) return;
    Look l; lookLire(&l, t); liberer(&h->corps); persoConstruire(&l, &h->corps, &h->jambe);
}
