/* couleurs.h — l'élevage de couleurs (zone 1, étape 4), comme Animone 2D (couleurs.h) :
   contenu/couleurs.json (copié par tools/copier_histoire.py de vivant.json → couleurs, avec les mêmes valeurs par défaut) :
   { "actif", "sauvage" (1 Animone sauvage sur N a une couleur inhabituelle ; 0 : jamais), "heritage" (% de chances qu'un bébé
     reprenne la couleur d'un parent coloré), "mutation" (% de chances d'une couleur toute neuve), "palette": ["#rrggbb", ...] }

   Chaque Animone peut porter une couleur (Mon.teinte, 0xRRGGBB, 0 : la sienne) et le nom de sa lignée (Mon.lignee),
   dessinée par monTeinteRGB (jeu.h). À la pension, l'œuf hérite de la couleur des parents ; deux parents colorés donnent
   parfois un mélange, et parfois une couleur toute neuve apparaît (mutation). Une couleur neuve se baptise à l'éclosion
   (4 noms proposés selon sa teinte : pas besoin de clavier) ; le nom part au NAS (/api/jeu/couleur_baptiser), dans le
   catalogue de tous les joueurs (Menu → Vie au village → Couleurs des joueurs). Les autres joueurs voient la couleur de
   l'Animone qui nous suit (« tc » dans la présence) et de notre équipe en combat (« tc » / « lg » des Animones). */
#pragma once

static struct { int charge, actif, sauvage, heritage, mutation, npal; unsigned pal[16]; } COUL;
static void couleursCharger(void) {
    if (COUL.charge) return;
    static const unsigned PAL[12] = {0xff9a9a, 0xffc36b, 0xfff27a, 0x9cf08a, 0x7fe8d8, 0x8ccfff, 0xa59cff, 0xe39cff, 0xff9cd2, 0xc8c8c8, 0x9a7cff, 0x7cffb0};
    COUL.charge = 1; COUL.actif = 1; COUL.sauvage = 80; COUL.heritage = 60; COUL.mutation = 10; COUL.npal = 12; memcpy(COUL.pal, PAL, sizeof PAL);
    cJSON *j = lireJSON("couleurs.json"); if (!j) return;
    COUL.actif = !cJSON_IsFalse(cJSON_GetObjectItem(j, "actif")) && jnum(j, "actif", 1) != 0;
    COUL.sauvage = (int)clampf((float)jnum(j, "sauvage", 80), 0, 100000);
    COUL.heritage = (int)clampf((float)jnum(j, "heritage", 60), 0, 100); COUL.mutation = (int)clampf((float)jnum(j, "mutation", 10), 0, 100);
    cJSON *it; int n = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "palette")) if (cJSON_IsString(it) && n < 16) {
        const char *h = it->valuestring; if (*h == '#') h++; unsigned v = (unsigned)strtoul(h, NULL, 16); if (v) COUL.pal[n++] = v; }
    if (n) COUL.npal = n;
    cJSON_Delete(j);
}
/* un tirage à part (pas rand) : les couleurs ne changent pas la suite des tirages du jeu (les scénarios de test restent les mêmes) */
static int coulAlea(int a, int b) { static unsigned x = 0; if (!x) x = AUTOTEST ? 42 : (unsigned)time(NULL) * 2654435761u | 1u;   /* les tests : toujours les mêmes couleurs */
    x ^= x << 13; x ^= x >> 17; x ^= x << 5; return b <= a ? a : a + (int)(x % (unsigned)(b - a + 1)); }
static unsigned coulPalette(void) { couleursCharger(); return COUL.npal > 0 ? COUL.pal[coulAlea(0, COUL.npal - 1)] : 0x8ccfff; }
static int coulBorne(int v) { return v < 60 ? 60 : v > 255 ? 255 : v; }
/* le mélange de deux couleurs, avec un petit écart (pour que deux bébés ne soient jamais tout à fait pareils) */
static int coulMelange(int a, int b) {
    int r = (((a >> 16) & 255) + ((b >> 16) & 255)) / 2 + coulAlea(-14, 14), g = (((a >> 8) & 255) + ((b >> 8) & 255)) / 2 + coulAlea(-14, 14),
        bl = ((a & 255) + (b & 255)) / 2 + coulAlea(-14, 14);
    int c = (coulBorne(r) << 16) | (coulBorne(g) << 8) | coulBorne(bl);
    return c == 0xffffff ? 0xfffff0 : c;
}
/* combat.h, combatDemarrer : un Animone sauvage a parfois une couleur inhabituelle */
static int couleurTirage(void) { couleursCharger(); return !COUL.actif || COUL.sauvage <= 0 || coulAlea(1, COUL.sauvage) != 1 ? 0 : (int)coulPalette(); }
static void couleurSauvage(void) {
    int t = couleurTirage(); if (!t) return;
    B.sauvage.teinte = t; evMsg("Tiens ? Sa couleur est inhabituelle...");
}
/* vie.h : la couleur de l'œuf k, selon ses parents */
static void couleurOeuf(int k, const Mon *a, const Mon *b) {
    couleursCharger(); if (!COUL.actif || k < 0 || k >= P.noeufs) return;
    int ta = a ? a->teinte : 0, tb = b ? b->teinte : 0;
    P.oeufs[k].teinte = 0; P.oeufs[k].lignee[0] = 0; P.oeufs[k].nouveau = 0;
    if (coulAlea(1, 100) <= COUL.mutation) {                 /* une mutation : une couleur que personne n'a jamais vue */
        int base = ta ? ta : tb; P.oeufs[k].teinte = base ? coulMelange(base, (int)coulPalette()) : (int)coulPalette(); P.oeufs[k].nouveau = 1; return; }
    if (ta && tb) {
        if (ta == tb || (a->lignee[0] && !strcmp(a->lignee, b->lignee))) { P.oeufs[k].teinte = ta; snprintf(P.oeufs[k].lignee, 20, "%s", a->lignee); return; }
        if (coulAlea(1, 2) == 1) { P.oeufs[k].teinte = coulMelange(ta, tb); P.oeufs[k].nouveau = 1; return; }   /* un croisement */
        const Mon *m = coulAlea(1, 2) == 1 ? a : b; P.oeufs[k].teinte = m->teinte; snprintf(P.oeufs[k].lignee, 20, "%s", m->lignee); return;
    }
    const Mon *m = ta ? a : tb ? b : NULL;
    if (m && coulAlea(1, 100) <= COUL.heritage) { P.oeufs[k].teinte = m->teinte; snprintf(P.oeufs[k].lignee, 20, "%s", m->lignee); }
}

/* ---- le baptême d'une couleur neuve : 4 noms selon sa teinte */
static const char *COUL_NOMS[9][6] = {
    {"Corail", "Rubis", "Cerise", "Grenat", "Coquelicot", "Fraise"},       {"Abricot", "Ambre", "Cuivre", "Mandarine", "Caramel", "Rouille"},
    {"Citron", "Soleil", "Miel", "Bouton-d'or", "Vanille", "Mimosa"},      {"Menthe", "Jade", "Tilleul", "Pistache", "Mousse", "Sauge"},
    {"Lagon", "Turquoise", "Écume", "Glacier", "Opaline", "Embrun"},       {"Azur", "Saphir", "Ciel", "Myrtille", "Horizon", "Nuit"},
    {"Lilas", "Améthyste", "Prune", "Glycine", "Lavande", "Mauve"},        {"Pivoine", "Dragée", "Rosée", "Bonbon", "Flamant", "Fuchsia"},
    {"Perle", "Brume", "Argent", "Nuage", "Cendre", "Galet"}};
static int coulFamille(int c) {
    float r = ((c >> 16) & 255) / 255.f, g = ((c >> 8) & 255) / 255.f, b = (c & 255) / 255.f, mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b)), d = mx - mn;
    if (d < .12f) return 8;
    float h = mx == r ? fmodf((g - b) / d, 6) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4; h *= 60; if (h < 0) h += 360;
    return h < 18 ? 0 : h < 45 ? 1 : h < 70 ? 2 : h < 160 ? 3 : h < 195 ? 4 : h < 250 ? 5 : h < 290 ? 6 : h < 340 ? 7 : 0;
}
static struct { int esp, teinte; const char *noms[4]; } BAP = {-1, 0, {0}};
static cJSON *quartierAppel(const char *quoi, cJSON *corps);   /* village.h */
static void couleurBaptiserNom(const char *nom) {
    char n[20]; snprintf(n, sizeof n, "%s", nom);
    for (int i = 0; i < P.n; i++) if (P.equipe[i].teinte == BAP.teinte && !P.equipe[i].lignee[0]) snprintf(P.equipe[i].lignee, 20, "%s", n);
    for (int i = 0; i < P.nres; i++) if (P.reserve[i].teinte == BAP.teinte && !P.reserve[i].lignee[0]) snprintf(P.reserve[i].lignee, 20, "%s", n);
    if (EN_LIGNE && BAP.esp >= 0) { cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "nom", n); cJSON_AddStringToObject(c, "esp", ESP[BAP.esp].id);
        cJSON_AddNumberToObject(c, "teinte", BAP.teinte); cJSON_Delete(quartierAppel("couleur_baptiser", c)); }
    char t[140]; snprintf(t, sizeof t, "La lignée « %s » est née !%s", n, EN_LIGNE ? " Tous les joueurs pourront la voir." : ""); dire(t);
    BAP.esp = -1; BAP.teinte = 0; sauvegarder();
}
static void couleurBaptemeChoix(int c) { if (c < 0 || c > 3) c = 0; couleurBaptiserNom(BAP.noms[c]); }
static void couleurBaptemeQuestion(void) {
    int f = coulFamille(BAP.teinte), d = coulAlea(0, 5);
    for (int k = 0; k < 4; k++) BAP.noms[k] = COUL_NOMS[f][(d + k) % 6];
    vieQuestion("Comment s'appellera cette nouvelle couleur ?", BAP.noms, 4, couleurBaptemeChoix);
}
/* vie.h : à l'éclosion de l'œuf k ; 1 s'il faut baptiser la couleur (après les répliques) */
static int couleurEclosion(Mon *m, int k) {
    m->teinte = P.oeufs[k].teinte; snprintf(m->lignee, sizeof m->lignee, "%s", P.oeufs[k].lignee);
    if (!m->teinte) return 0;
    if (P.oeufs[k].nouveau) { BAP.esp = m->esp; BAP.teinte = m->teinte; return 1; }
    return 0;
}
static void couleurEclosionDire(const Mon *m, int bapt) {
    if (!m->teinte) return;
    char b[160];
    if (bapt) { dire("Mais... sa couleur n'existe nulle part ailleurs ! Une toute nouvelle lignée. Donne-lui un nom !"); M.apresLignes = couleurBaptemeQuestion; return; }
    if (m->lignee[0]) { snprintf(b, sizeof b, "Il a la couleur de ses parents : la lignée « %s ».", m->lignee); dire(b); }
    else dire("Il a la couleur inhabituelle de son parent !");
}

/* ---- le catalogue des couleurs de tous les joueurs (Menu → Vie au village) */
static void couleursCatalogue(void) {
    MN.page = PG_AUCUNE; M.nlignes = 0; M.ligne = 0;
    if (!EN_LIGNE) { dire("Le catalogue des couleurs est sur le NAS : il faut jouer en ligne."); return; }
    cJSON *r = quartierAppel("couleur_liste", cJSON_CreateObject()), *it;
    if (!r || cJSON_GetObjectItem(r, "erreur")) { dire("Le NAS ne répond pas : réessaie dans un moment."); cJSON_Delete(r); return; }
    dire("Les lignées de couleur nées à la pension, baptisées par les joueurs. Confie deux Animones colorés à la pension pour en créer d'autres !");
    char b[220]; int l = 0, n = 0, k = 0;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "couleurs")) { int e = espIdx(jstr(it, "esp", "")); if (e < 0) continue;
        l += snprintf(b + l, sizeof b - l, "%s%s (%s, par %s)", k ? " / " : "", jstr(it, "nom", "?"), ESP[e].nom, jstr(it, "par", "?")); n++;
        if (++k == 3 || l > 150) { dire(b); l = 0; k = 0; if (M.nlignes >= 15) break; } }
    if (k) dire(b);
    if (!n) dire("Aucune couleur pour l'instant. Sois le premier à en faire naître une !");
    cJSON_Delete(r);
}
