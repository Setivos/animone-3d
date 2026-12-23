/* maison_plus.h — agrandir sa maison, la décorer à fond et recevoir des visites (idées 11 à 15, steve 2026-12-23 ; style cosy et chibi).
   Tout se règle dans contenu/maison3d.json (atelier → Maison) :
   - « agrandissements » : l'Architecte Bâtisse construit une pièce contre des pièces (et des matériaux de l'établi), en quelques
     minutes ; finie, son « drapeau » est posé : maison3dCarte ajoute sa porte (« portes ») ou agrandit la carte (« agrandir ») à la
     lecture de la carte. Chez un voisin : ses travaux à lui (« travaux » de sa maison, donnés par le NAS) ;
   - « ensembles » : toutes les « pieces » d'un style dans la même pièce de la maison donnent un petit bonus (MAISON_BONUS, jeu.h) ;
   - « note » : la décoratrice compte les points de la maison ; des récompenses par palier ;
   - « jardin » : combien de décorations on pose autour de sa maison (maison.h) ;
   - « visites » : le livre d'or (HB_LIVRE), et arroser les plantes d'un voisin (/api/jeu/quartier_livre, _mot, _arroser).
   La page PG_MAISON a quatre onglets (L / R) : travaux, ensembles, note, livre d'or ; en visite, seulement les mots à laisser. */
#pragma once

enum { MO_TRAVAUX, MO_ENSEMBLES, MO_NOTE, MO_LIVRE, MO_N };
static const char *MO_NOMS[MO_N] = {"Travaux", "Ensembles", "Note de déco", "Livre d'or"};
#define MAX_AGR 16
#define MAX_ENS 16
#define MAX_PAL 16
#define MAX_LIVRE 40
static struct {
    cJSON *j;                                  /* maison3d.json */
    int onglet, connu;                         /* connu : les ensembles ont été comptés une fois (pas d'annonce en arrivant) */
    unsigned faits;                            /* les ensembles complets, un bit chacun */
    char piece[MAX_ENS][32];                   /* dans quelle pièce chaque ensemble est complet */
    struct { char de[24], texte[100]; } livre[MAX_LIVRE]; int nlivre, livreLu;
    int nouveaux;                              /* des mots pas encore lus dans mon livre d'or */
    float tic;
} MP;
static cJSON *mpJSON(void) { if (!MP.j) MP.j = lireJSON("maison3d.json"); return MP.j; }
static cJSON *mpListe(const char *quoi) { return cJSON_GetObjectItem(mpJSON(), quoi); }
static cJSON *mpSous(const char *a, const char *b) { return cJSON_GetObjectItem(cJSON_GetObjectItem(mpJSON(), a), b); }
static int mpNb(const char *quoi, int max) { int n = cJSON_GetArraySize(mpListe(quoi)); return n > max ? max : n; }
static int maisonIci(void) { return C.maison && !strncmp(C.id, "ma-maison", 9); }
static int jardinMax(void) { int n = (int)jnum(cJSON_GetObjectItem(mpJSON(), "jardin"), "max", 60); return n < 1 ? 1 : n > MAX_DEHORS ? MAX_DEHORS : n; }

/* ---------------------------------------------------------------- les agrandissements */
/* cette pièce est-elle construite ? chez soi : un drapeau ; chez un voisin : ses travaux */
static int maisonFait(const char *drapeau) {
    if (!drapeau[0]) return 1;
    if (!maisonVisite()) return aDrap(drapeau);
    char k[64]; snprintf(k, sizeof k, ",%s,", drapeau); return strstr(VQ.t[VQ.visiteT].travaux, k) != NULL;
}
static int maisonCondition(const char *si) { return C.maison && !strncmp(si, "maison-", 7) && !strchr(si, ' ') ? maisonFait(si) : condition(si); }
static cJSON *agrDe(const char *id) { cJSON *a; cJSON_ArrayForEach(a, mpListe("agrandissements")) if (!strcmp(jstr(a, "id", ""), id)) return a; return NULL; }
static const char *agrDrapeau(cJSON *a) { return jstr(a, "drapeau", ""); }
/* la largeur du rez-de-chaussée, agrandi ou pas (les portes « x » négatives comptent depuis la droite) */
static int maisonLargeur(void) {
    int l = 8; cJSON *a; cJSON_ArrayForEach(a, mpListe("agrandissements")) { cJSON *g = cJSON_GetObjectItem(a, "agrandir");
        if (g && !strcmp(jstr(g, "carte", ""), "ma-maison") && maisonFait(agrDrapeau(a)) && (int)jnum(g, "largeur", 0) > l) l = (int)jnum(g, "largeur", 0); }
    return l > CARTE_MAX ? CARTE_MAX : l;
}
static void mpAllonger(cJSON *j, const char *cle, int L, int H, char def) {
    cJSON *t = cJSON_GetObjectItem(j, cle); if (!cJSON_IsArray(t)) return;
    while (cJSON_GetArraySize(t) < H) { cJSON *d = cJSON_GetArrayItem(t, cJSON_GetArraySize(t) - 1); cJSON_AddItemToArray(t, cJSON_CreateString(cJSON_IsString(d) ? d->valuestring : "")); }
    for (int y = 0; y < H; y++) { cJSON *l = cJSON_GetArrayItem(t, y); char b[CARTE_MAX + 1]; int n = cJSON_IsString(l) ? (int)strlen(l->valuestring) : 0; if (n > L) n = L;
        char c = n ? l->valuestring[0] : def;       /* le même sol que le long du mur de gauche */
        for (int x = 0; x < L; x++) b[x] = x < n ? l->valuestring[x] : c;
        b[L] = 0; cJSON_ReplaceItemInArray(t, y, cJSON_CreateString(b)); }
}
/* une case de la carte (encore en JSON) où rien n'est posé, la plus près de (px, pz) ; loin des portes */
static int mpCaseLibre(cJSON *j, const char *carte, int px, int pz, int contreMur, int *rx, int *rz) {
    int L = (int)jnum(j, "largeur", 8), H = (int)jnum(j, "hauteur", 6), best = 1 << 20;
    for (int z = 0; z < H; z++) for (int x = 0; x < L; x++) {
        if (contreMur && z) continue;
        int pris = 0, d = abs(x - px) + abs(z - pz); cJSON *o; if (d >= best) continue;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "passages")) if (abs((int)jnum(o, "x", 0) - x) + abs((int)jnum(o, "y", 0) - z) <= 1) pris = 1;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "decor")) if ((int)jnum(o, "x", 0) == x && (int)jnum(o, "y", 0) == z) pris = 1;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "habitants")) if ((int)jnum(o, "x", 0) == x && (int)jnum(o, "y", 0) == z) pris = 1;
        for (int i = 0; i < meublesN(); i++) { Meuble *m = meubleK(i); if (!strcmp(m->carte, carte) && m->x == x && m->z == z) pris = 1; }
        if (!pris) { best = d; *rx = x; *rz = z; }
    }
    return best < 1 << 20;
}
/* à la lecture d'une pièce de la maison (carteCharger, carte.h) : seulement les portes de ce qui est construit, les murs repoussés */
static void maison3dCarte(const char *id, cJSON *j) {
    if (strncmp(id, "ma-maison", 9)) return;
    cJSON_Delete(MP.j); MP.j = NULL; if (!mpJSON()) return;                  /* (relu : l'atelier a pu le changer) */
    cJSON *ps = cJSON_GetObjectItem(j, "passages"), *a, *p; if (!ps) cJSON_AddItemToObject(j, "passages", ps = cJSON_CreateArray());
    int L = (int)jnum(j, "largeur", 8), H = (int)jnum(j, "hauteur", 6);
    for (int k = cJSON_GetArraySize(ps) - 1; k >= 0; k--) { const char *si = jstr(cJSON_GetArrayItem(ps, k), "si", ""); if (!strncmp(si, "maison-", 7) && !maisonFait(si)) cJSON_DeleteItemFromArray(ps, k); }
    cJSON_ArrayForEach(a, mpListe("agrandissements")) { cJSON *g = cJSON_GetObjectItem(a, "agrandir"); if (!g || strcmp(jstr(g, "carte", ""), id) || !maisonFait(agrDrapeau(a))) continue;
        int l = (int)clampf((float)jnum(g, "largeur", L), (float)L, 30), h = (int)clampf((float)jnum(g, "hauteur", H), (float)H, 30);
        mpAllonger(j, "sol", l, h, 'a'); mpAllonger(j, "hauteurs", l, h, '1');
        if (l > L || h > H) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "nom", "lumiere"); cJSON_AddNumberToObject(o, "x", l > L ? (L + l) / 2 : L / 2); cJSON_AddNumberToObject(o, "y", h > H ? (H + h) / 2 : 1);
            cJSON_AddStringToObject(o, "lumiere", "#ffcf8a"); cJSON_AddNumberToObject(o, "rayon", 260); cJSON_AddNumberToObject(o, "id", 80); cJSON_AddItemToArray(cJSON_GetObjectItem(j, "habitants"), o); }
        L = l; H = h; cJSON_ReplaceItemInObject(j, "largeur", cJSON_CreateNumber(L)); cJSON_ReplaceItemInObject(j, "hauteur", cJSON_CreateNumber(H)); }
    cJSON_ArrayForEach(a, mpListe("agrandissements")) if (maisonFait(agrDrapeau(a))) cJSON_ArrayForEach(p, cJSON_GetObjectItem(a, "portes")) if (!strcmp(jstr(p, "carte", ""), id)) {
        cJSON *o = cJSON_CreateObject(); int x = (int)jnum(p, "x", 0); if (x < 0) x += L;
        cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", jnum(p, "y", 0)); cJSON_AddStringToObject(o, "carte", jstr(p, "vers", ""));
        cJSON_AddNumberToObject(o, "vx", jnum(p, "vx", 1)); cJSON_AddNumberToObject(o, "vy", jnum(p, "vy", 1)); if (jstr(p, "porte", "")[0]) cJSON_AddStringToObject(o, "porte", jstr(p, "porte", ""));
        cJSON_AddItemToArray(ps, o); }
    cJSON_ArrayForEach(p, ps) if (jnum(p, "vx", 0) < 0 && !strcmp(jstr(p, "carte", ""), "ma-maison")) cJSON_ReplaceItemInObject(p, "vx", cJSON_CreateNumber(maisonLargeur() + jnum(p, "vx", 0)));
    if (strcmp(id, "ma-maison")) return;
    cJSON *hab = cJSON_GetObjectItem(j, "habitants"), *no = cJSON_GetObjectItem(mpJSON(), "note"), *vi = cJSON_GetObjectItem(mpJSON(), "visites"); int x, z;
    if (hab && vi && mpCaseLibre(j, "", (int)jnum(vi, "x", 5), (int)jnum(vi, "y", 0), 1, &x, &z)) { cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "nom", "Livre d'or"); cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", z); cJSON_AddBoolToObject(o, "livreOr", 1); cJSON_AddNumberToObject(o, "id", 81); cJSON_AddItemToArray(hab, o); }
    if (hab && no && !maisonVisite() && mpCaseLibre(j, "", (int)jnum(no, "x", 2), (int)jnum(no, "y", 4), 0, &x, &z)) { cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "nom", jstr(no, "nom", "Pomponette")); cJSON_AddNumberToObject(o, "x", x); cJSON_AddNumberToObject(o, "y", z); cJSON_AddStringToObject(o, "role", "decoratrice");
        cJSON_AddStringToObject(o, "cheveux", jstr(no, "cheveux", "#e88ab0")); cJSON_AddStringToObject(o, "habit", jstr(no, "habit", "#b58ae0")); cJSON_AddNumberToObject(o, "id", 82); cJSON_AddItemToArray(hab, o); }
}
static int maisonPlusRanger(void) {                /* un meuble posé là où il y a maintenant une porte : il revient dans le sac */
    int n = 0; if (!maisonIci() || maisonVisite()) return 0;
    for (int i = P.nmeubles - 1; i >= 0; i--) { if (!meubleIci(&P.meubles[i])) continue;
        int gene = P.meubles[i].x < 0 || P.meubles[i].z < 0 || P.meubles[i].x >= C.L || P.meubles[i].z >= C.H;
        for (int k = 0; k < C.npass; k++) if (abs(C.pass[k].x - P.meubles[i].x) + abs(C.pass[k].y - P.meubles[i].z) <= 1) gene = 1;
        if (gene) { sacAjouter(P.meubles[i].id, 1); memmove(&P.meubles[i], &P.meubles[i + 1], sizeof(Meuble) * (size_t)(P.nmeubles - i - 1)); P.nmeubles--; n++; } }
    return n;
}
/* à l'arrivée sur une carte (vieCarte, vie.h), avant maisonCarte */
static void maisonPlusCarte(void) {
    if (maisonPlusRanger()) { infoBreve("Un meuble gênait une porte : il est revenu dans ton sac."); M.infoT = 4; }
    if (maisonIci()) for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_LIVRE) { int x = (int)C.pnj[i].x, z = (int)C.pnj[i].z; C.bloque[z][x] = 1; C.haut[z][x] = 9; }
    maisonPlusMaj();
}
/* « planche:10, brique:4 » : une matière inconnue (pas encore dans le jeu) ne compte pas */
static int mpObjets(const char *s, int prendre, char *b, size_t n) {
    char t[200]; int ok = 1; size_t l = 0; snprintf(t, sizeof t, "%s", s); if (n) b[0] = 0;
    for (char *q = strtok(t, ","); q; q = strtok(NULL, ",")) { while (*q == ' ') q++;
        char id[40]; int nb = lireDon(q, id, sizeof id); if (!id[0] || !objetDe(id) || nb <= 0) continue;
        int j = sacCompte(id); if (j < nb) ok = 0;
        if (prendre) sacAjouter(id, -nb); else if (l < n) l += (size_t)snprintf(b + l, n - l, "%s%d x %s (tu en as %d)", l ? ", " : "", nb, objetNom(id), j); }
    return ok;
}
static const char *artisanNom(void) { return jstr(mpListe("artisan"), "nom", "Architecte Bâtisse"); }
/* demander un agrandissement : tout est vérifié, payé, et le chantier commence */
static int travauxLancer(cJSON *a) {
    char o[200]; cJSON *av = agrDe(jstr(a, "apres", "")); int prix = (int)jnum(a, "prix", 0), mn = (int)jnum(a, "minutes", 10);
    MN.msgT = 4;
    if (maisonFait(agrDrapeau(a))) { snprintf(MN.msg, sizeof MN.msg, "C'est déjà construit !"); return 0; }
    if (P.travaux[0]) { snprintf(MN.msg, sizeof MN.msg, "Un chantier à la fois : je finis d'abord celui-ci."); return 0; }
    if (av && !maisonFait(agrDrapeau(av))) { snprintf(MN.msg, sizeof MN.msg, "Il faut d'abord construire : %s.", jstr(av, "nom", "")); return 0; }
    if (P.argent < prix) { snprintf(MN.msg, sizeof MN.msg, "Il te manque %d pièces.", prix - P.argent); return 0; }
    if (!mpObjets(jstr(a, "objets", ""), 0, o, sizeof o)) { snprintf(MN.msg, sizeof MN.msg, "Il manque des matériaux."); return 0; }
    P.argent -= prix; mpObjets(jstr(a, "objets", ""), 1, o, 0);
    snprintf(P.travaux, sizeof P.travaux, "%s", jstr(a, "id", "")); P.travauxFin = (double)time(NULL) + mn * 60;
    snprintf(MN.msg, sizeof MN.msg, "C'est parti ! Fini dans %d minute%s, même si tu joues ailleurs.", mn, mn > 1 ? "s" : ""); compter("maison-travaux", 1); sauvegarder();
    return 1;
}
static void travauxFinir(void) {
    cJSON *a = agrDe(P.travaux); char b[160]; P.travaux[0] = 0; P.travauxFin = 0; if (!a) return;
    poserDrap(agrDrapeau(a)); snprintf(b, sizeof b, "%s a fini : %s ! Va voir dans ta maison.", artisanNom(), jstr(a, "nom", "")); infoBreve(b); M.infoT = 5; sauvegarder();
    if (maisonIci() && !maisonVisite() && !DEC.on && !MN.page && !M.nlignes) { maisonRecharger(); infoBreve(b); M.infoT = 5; }
}
static void maisonPlusTic(float dt) {
    if ((MP.tic += dt) < 1) return;
    MP.tic = 0; if (P.travaux[0] && (double)time(NULL) >= P.travauxFin && !M.nlignes && !MN.page && !DEC.on) travauxFinir();
}
/* les escaliers et les trappes des passages sans porte ; l'escabeau de l'architecte pendant les travaux */
static int pieceNiveau(const char *id) { return strstr(id, "cave") ? -2 : strstr(id, "sous-sol") ? -1 : strstr(id, "grenier") ? 3 : strstr(id, "etage-2") ? 2 : strstr(id, "etage") ? 1 : 0; }
static void maisonPlusDessiner(void) {
    if (!maisonIci()) return;
    for (int i = 0; i < C.npass; i++) { Passage *p = &C.pass[i]; if (p->porte[0] || strncmp(p->carte, "ma-maison", 9)) continue;
        int d = pieceNiveau(p->carte) - pieceNiveau(C.id); if (!d) continue;
        meublePoser(d > 0 ? strstr(p->carte, "grenier") ? "echelle-grenier" : "escalier-monte" : "escalier-descend", m4mul(m4trans(v3(p->x + .5f, hauteurSol(p->x + .5f, p->y + .5f), p->y + .5f)), m4rotY(meubleAngle(p->x, p->y))), 1, -1); }
    if (P.travaux[0] && !maisonVisite()) for (int i = 0; i < C.npnj; i++) if (!strcmp(C.pnj[i].nom, artisanNom())) { int x = (int)C.pnj[i].x - 1, z = (int)C.pnj[i].z; if (x < 0 || C.bloque[z][x]) x += 2;
        meublePoser("escabeau-chantier", m4mul(m4trans(v3(x + .5f, hauteurSol(x + .5f, z + .5f), z + .5f)), m4rotY(.5f)), 1, -1); }
}

/* ---------------------------------------------------------------- les ensembles de meubles */
static const char *EP_CLES[EP_N] = {"soin", "xp", "argent", "chance", "vitesse", "force", "garde"};
static const char *EP_TEXTES[EP_N] = {"", "d'expérience", "de pièces gagnées", "de chance d'attraper", "de vitesse en marchant", "de force en combat", "de défense en combat"};
static int ensEffet(cJSON *e) { const char *b = jstr(e, "bonus", ""); for (int i = 1; i < EP_N; i++) if (!strcmp(b, EP_CLES[i])) return i; return 0; }
static const char *pieceNom(const char *carte) {
    if (!carte[0]) return "le rez-de-chaussée";
    cJSON *a, *p; cJSON_ArrayForEach(a, mpListe("agrandissements")) cJSON_ArrayForEach(p, cJSON_GetObjectItem(a, "portes")) if (!strcmp(jstr(p, "vers", ""), carte)) return jstr(a, "nom", carte);
    return strstr(carte, "sous-sol") ? "le sous-sol" : strstr(carte, "etage") ? "l'étage" : carte;
}
/* ce meuble de l'ensemble est-il posé dans cette pièce ? */
static int ensPose(const char *sorte, const char *style, const char *carte) {
    for (int i = 0; i < P.nmeubles; i++) { if (carte && strcmp(P.meubles[i].carte, carte)) continue;
        char so[28]; int st; meubleSorte(P.meubles[i].id, so, sizeof so, &st); if (!strcmp(so, sorte) && !strcmp(STYLES_MEUBLE[st], style)) return i + 1; }
    return 0;
}
static int ensCompte(cJSON *e, const char *carte) { int n = 0; cJSON *p; cJSON_ArrayForEach(p, cJSON_GetObjectItem(e, "pieces")) if (cJSON_IsString(p) && ensPose(p->valuestring, jstr(e, "style", ""), carte)) n++; return n; }
/* la pièce de la maison où l'ensemble est le plus avancé */
static int ensMeilleur(cJSON *e, char *ou, size_t cap) {
    int best = 0; ou[0] = 0; for (int i = 0; i < P.nmeubles; i++) { int n = ensCompte(e, P.meubles[i].carte); if (n > best) { best = n; snprintf(ou, cap, "%s", P.meubles[i].carte); } }
    return best;
}
static void ensBonusTexte(cJSON *e, char *b, size_t n) { int ef = ensEffet(e); if (ef) snprintf(b, n, "+%d %% %s", (int)jnum(e, "pourcent", 5), EP_TEXTES[ef]); else snprintf(b, n, "aucun bonus"); }
/* recompter les ensembles complets et leurs bonus (en arrivant quelque part, un meuble posé ou rangé) */
static void maisonPlusMaj(void) {
    unsigned avant = MP.faits; MP.faits = 0; memset(MAISON_BONUS, 0, sizeof MAISON_BONUS); int i = 0; cJSON *e;
    cJSON_ArrayForEach(e, mpListe("ensembles")) { if (i >= MAX_ENS) break;
        int tot = cJSON_GetArraySize(cJSON_GetObjectItem(e, "pieces")), n = tot ? ensMeilleur(e, MP.piece[i], sizeof MP.piece[i]) : 0;
        if (tot && n >= tot) { MP.faits |= 1u << i; int ef = ensEffet(e); if (ef) MAISON_BONUS[ef] += clampf((float)jnum(e, "pourcent", 5), 0, 50) / 100;
            if (MP.connu && !(avant >> i & 1)) { char t[80], b[200]; ensBonusTexte(e, t, sizeof t); snprintf(b, sizeof b, "%s complet ! %s", jstr(e, "nom", ""), t); infoBreve(b); M.infoT = 4; snprintf(DEC.msg, sizeof DEC.msg, "%.110s", b); compter("ensembles", 1); } }
        i++; }
    MP.connu = 1;
}

/* ---------------------------------------------------------------- la note de déco */
static int maisonNote(void) {
    cJSON *p = mpSous("note", "points"); int n = 0, sortes = 0, nj = 0; static char vu[MAX_MEUBLES][40];
    for (int i = 0; i < P.nmeubles; i++) { int k = 0; while (k < sortes && strcmp(vu[k], P.meubles[i].id)) k++; if (k == sortes) snprintf(vu[sortes++], 40, "%s", P.meubles[i].id); }
    int mm = (int)jnum(p, "meublesMax", 60), jm = (int)jnum(p, "jardinMax", 40);
    n += (P.nmeubles < mm ? P.nmeubles : mm) * (int)jnum(p, "meuble", 1) + (sortes < mm ? sortes : mm) * (int)jnum(p, "different", 2);
    nj = P.ndehors < jm ? P.ndehors : jm; n += nj * (int)jnum(p, "jardin", 2);
    for (int i = 0; i < MAX_ENS; i++) if (MP.faits >> i & 1) n += (int)jnum(p, "ensemble", 40);
    cJSON *a; cJSON_ArrayForEach(a, mpListe("agrandissements")) if (aDrap(agrDrapeau(a))) n += (int)jnum(p, "piece", 25);
    if (P.maisonSol[0]) n += (int)jnum(p, "solMur", 10);
    if (P.maisonMur[0]) n += (int)jnum(p, "solMur", 10);
    return n;
}
static int palNb(void) { int n = cJSON_GetArraySize(mpSous("note", "paliers")); return n > MAX_PAL ? MAX_PAL : n; }
static cJSON *palDe(int i) { return cJSON_GetArrayItem(mpSous("note", "paliers"), i); }
static void palCle(int i, char *k, size_t n) { snprintf(k, n, "deco:%s", jstr(palDe(i), "id", "?")); }
static int palRecu(int i) { char k[64]; palCle(i, k, sizeof k); return aDrap(k); }
static void palTexte(int i, char *b, size_t n) {
    cJSON *p = palDe(i); size_t l = 0; int ar = (int)jnum(p, "argent", 0); const char *ob = jstr(p, "objet", ""), *ti = jstr(p, "titre", ""); if (n) b[0] = 0;
    if (ar > 0) l += (size_t)snprintf(b + l, n - l, "%d pièces", ar);
    if (ob[0]) { char id[40]; int q = lireDon(ob, id, sizeof id); if (objetDe(id) && l < n) l += (size_t)snprintf(b + l, n - l, "%s%d x %s", l ? ", " : "", q, objetNom(id)); }
    if (ti[0] && l < n) snprintf(b + l, n - l, "%stitre « %s »", l ? ", " : "", ti);
}
static int palPrendre(int i) {
    char k[64], t[160]; cJSON *p = palDe(i); MN.msgT = 4; if (!p) return 0;
    if (palRecu(i)) { snprintf(MN.msg, sizeof MN.msg, "Tu as déjà reçu cette récompense."); return 0; }
    int no = maisonNote(), pts = (int)jnum(p, "points", 0); if (no < pts) { snprintf(MN.msg, sizeof MN.msg, "Encore %d points de déco pour ce palier.", pts - no); return 0; }
    palCle(i, k, sizeof k); poserDrap(k); P.argent += (int)jnum(p, "argent", 0);
    if (jstr(p, "objet", "")[0]) { char id[40]; int q = lireDon(jstr(p, "objet", ""), id, sizeof id); if (objetDe(id)) sacAjouter(id, q); }
    if (jstr(p, "titre", "")[0]) { snprintf(k, sizeof k, "titre:%s", jstr(p, "titre", "")); poserDrap(k); }
    if (jstr(p, "drapeau", "")[0]) poserDrap(jstr(p, "drapeau", ""));
    palTexte(i, t, sizeof t); snprintf(MN.msg, sizeof MN.msg, "Bravo ! Tu reçois : %s", t); sauvegarder(); return 1;
}

/* ---------------------------------------------------------------- les visites : le livre d'or, arroser pour un voisin */
static void livreLire(cJSON *a) {
    MP.nlivre = 0; cJSON *o; cJSON_ArrayForEach(o, a) if (MP.nlivre < MAX_LIVRE) { snprintf(MP.livre[MP.nlivre].de, sizeof MP.livre[0].de, "%s", jstr(o, "de", "?")); snprintf(MP.livre[MP.nlivre].texte, sizeof MP.livre[0].texte, "%s", jstr(o, "texte", "")); MP.nlivre++; }
}
static void livreOuvrir(void) {
    MP.onglet = MO_LIVRE; MP.livreLu = 0;
    if (!maisonVisite() && EN_LIGNE) { cJSON *r = quartierAppel("quartier_livre", cJSON_CreateObject()); if (r && !jstr(r, "erreur", "")[0]) { livreLire(cJSON_GetObjectItem(r, "livre")); MP.livreLu = 1; MP.nouveaux = 0; } cJSON_Delete(r); }
}
static void livreParler(Habitant *h) { (void)h; livreOuvrir(); pageOuvrir(PG_MAISON); }
static void livreDessiner(Habitant *h, V3 p) { meublePoser("livre-or", m4mul(m4trans(p), m4rotY(h->angle)), 1, -1);
    if (MP.nouveaux && !maisonVisite()) dessinerM(&VQ.drapeau, m4mul(m4trans(vadd(p, v3(0, .35f, 0))), m4rotY(sinf(TEMPS * 5) * .15f))); }
static cJSON *motDe(int i) { return cJSON_GetArrayItem(mpSous("visites", "mots"), i); }
static int motNb(void) { return cJSON_GetArraySize(mpSous("visites", "mots")); }
static int motLaisser(int i) {
    cJSON *m = motDe(i), *c, *r; MN.msgT = 4; if (!cJSON_IsString(m)) return 0;
    if (VQ.essai) { livreLire(NULL); snprintf(MP.livre[0].de, sizeof MP.livre[0].de, "%s", "Moi"); snprintf(MP.livre[0].texte, sizeof MP.livre[0].texte, "%s", m->valuestring); MP.nlivre = 1; }
    else {
        c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "terrain", VQ.visiteT); cJSON_AddNumberToObject(c, "mot", i);
        r = quartierAppel("quartier_mot", c); const char *e = r ? jstr(r, "erreur", "") : "Le NAS ne répond pas : reviens plus tard.";
        if (e[0]) { snprintf(MN.msg, sizeof MN.msg, "%s", e); cJSON_Delete(r); return 0; }
        cJSON_Delete(r);
    }
    snprintf(MN.msg, sizeof MN.msg, "Ton mot est dans le livre d'or de %s !", VQ.visiteNom); compter("mots-livre", 1); return 1;
}
/* arroser la plante d'un voisin : une fois par étape ; il la trouvera qui pousse, et toi quelques pièces */
static int voisinArroser(int terrain, const char *ou) {
    Terrain *t = &VQ.t[terrain]; char b[160]; int k = -1; for (int i = 0; i < t->nj; i++) if (!strcmp(t->jar[i].ou, ou)) k = i;
    if (k < 0) return 0;
    if (!VQ.essai) {
        cJSON *c = cJSON_CreateObject(); cJSON_AddNumberToObject(c, "terrain", terrain); cJSON_AddStringToObject(c, "ou", ou);
        cJSON *r = quartierAppel("quartier_arroser", c); const char *e = r ? jstr(r, "erreur", "") : "Le NAS ne répond pas : reviens plus tard.";
        if (e[0]) { dire(e); cJSON_Delete(r); return 0; }
        cJSON_Delete(r);
    }
    t->jar[k].arrose = 1; int g = (int)jnum(mpListe("visites"), "arroser", 20); P.argent += g; compter("arroser-voisin", 1); compter("arroser", 1);
    snprintf(b, sizeof b, "Tu arroses la plante de %s : quelle gentille attention !", t->nom); dire(b);
    if (g > 0) { snprintf(b, sizeof b, "Tu reçois %d pièces.", g); dire(b); }
    sauvegarder(); return 1;
}
/* mon terrain, vu du NAS (quartierLire) : { "arroses": [{ou, plante, etape, t, de}], "mots": n } */
static void visitesRecues(cJSON *v) {
    if (!v) return;
    int n = 0; char de[24] = ""; cJSON *o;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(v, "arroses")) for (int i = 0; i < P.njardin; i++)
        if (!strcmp(P.jardin[i].ou, jstr(o, "ou", "")) && !strcmp(P.jardin[i].plante, jstr(o, "plante", "")) && P.jardin[i].etape == (int)jnum(o, "etape", -1) && !P.jardin[i].arrose) {
            P.jardin[i].arrose = 1; P.jardin[i].t = jnum(o, "t", (double)time(NULL)); snprintf(de, sizeof de, "%s", jstr(o, "de", "?")); n++; }
    MP.nouveaux = (int)jnum(v, "mots", 0); char b[160];
    if (n) { snprintf(b, sizeof b, "%s a arrosé %d plante%s chez toi !", de, n, n > 1 ? "s" : ""); infoBreve(b); M.infoT = 5; sauvegarder(); }
    else if (MP.nouveaux) { snprintf(b, sizeof b, "%d nouveau%s mot%s dans ton livre d'or, à la maison !", MP.nouveaux, MP.nouveaux > 1 ? "x" : "", MP.nouveaux > 1 ? "s" : ""); infoBreve(b); M.infoT = 5; }
}

/* ---------------------------------------------------------------- parler à l'architecte, à la décoratrice */
static int maisonParler(Habitant *h) {
    if (!maisonIci() || !mpJSON()) return 0;
    int archi = !strcmp(h->nom, artisanNom()), deco = !strcmp(h->role, "decoratrice"); if (!archi && !deco) return 0;
    if (maisonVisite()) { dire(jstr(mpListe("artisan"), "visite", "Quelle jolie maison ! C'est moi qui l'ai construite.")); return 1; }
    MP.onglet = archi ? MO_TRAVAUX : MO_NOTE; pageOuvrir(PG_MAISON); return 1;
}

/* ---------------------------------------------------------------- la page « Ma maison » */
static int maisonPlusLignes(void) {
    if (MN.page != PG_MAISON) return -1;
    if (maisonVisite()) return motNb();
    return MP.onglet == MO_TRAVAUX ? mpNb("agrandissements", MAX_AGR) : MP.onglet == MO_ENSEMBLES ? mpNb("ensembles", MAX_ENS) : MP.onglet == MO_NOTE ? palNb() : MP.nlivre;
}
static int maisonPlusMajPage(int retour) {
    if (MN.page != PG_MAISON) return -1;
    if (retour) { MN.page = PG_AUCUNE; return 1; }
    if (maisonVisite()) { if (IN.a) motLaisser(MN.sel); return 1; }
    if (IN.lb || IN.rb || IN.gauche || IN.droite) { MP.onglet = (MP.onglet + (IN.lb || IN.gauche ? MO_N - 1 : 1)) % MO_N; MN.sel = MN.premier = 0; if (MP.onglet == MO_LIVRE) livreOuvrir(); return 1; }
    if (IN.a && MP.onglet == MO_TRAVAUX) travauxLancer(cJSON_GetArrayItem(mpListe("agrandissements"), MN.sel));
    if (IN.a && MP.onglet == MO_NOTE) palPrendre(MN.sel);
    return 1;
}
static float mpPara(const char *t, float x, float y, float w, float taille, unsigned c) { return y + texteBloc(t, x, y, w, taille * ECH, C4(c, 1)) * taille * ECH * 1.3f + 14 * ECH; }
/* l'icône d'une ligne : le premier meuble d'un ensemble, la récompense d'un palier (icones.h) */
static void ensPieceId(cJSON *e, int i, char *id, size_t n) { cJSON *q = cJSON_GetArrayItem(cJSON_GetObjectItem(e, "pieces"), i); snprintf(id, n, "meuble-%s-%s", cJSON_IsString(q) ? q->valuestring : "", jstr(e, "style", "")); }
static void maisonIco(int i) {
    char id[60] = ""; cJSON *a = cJSON_GetArrayItem(mpListe("agrandissements"), i);
    if (maisonVisite() || MP.onglet == MO_LIVRE) snprintf(id, sizeof id, "ui:coeur");
    else if (MP.onglet == MO_TRAVAUX) snprintf(id, sizeof id, "ui:%s", strstr(jstr(a, "id", ""), "cuisine") ? "cuisine" : "maison");
    else if (MP.onglet == MO_ENSEMBLES) ensPieceId(cJSON_GetArrayItem(mpListe("ensembles"), i), 0, id, sizeof id);
    else { char o[40]; lireDon(jstr(palDe(i), "objet", ""), o, sizeof o); snprintf(id, sizeof id, "%s", o[0] && objetDe(o) ? o : "ui:piece"); }
    ligneIco(id);
}
static int maisonPlusDessinerPage(void) {
    if (MN.page != PG_MAISON) return -1;
    float lx, ly, lw, lh; listeZone(&lx, &ly, &lw, &lh); char b[260], d[80]; const unsigned N = 0x2f4030, G = 0x6c7f5f;
    float dx = lx + lw + dxEcart(), dw = ECR_L - 110 * ECH - dx, y = ly; int nl = maisonPlusLignes();
    if (maisonVisite()) { snprintf(b, sizeof b, "Le livre d'or de %s", VQ.visiteNom); cadre(b); }
    else { snprintf(b, sizeof b, "Ma maison : %s (%d/%d)", MO_NOMS[MP.onglet], MP.onglet + 1, MO_N); cadre(b); }
    for (int k = 0; k < lignesVues() && MN.premier + k < nl; k++) { int i = MN.premier + k; d[0] = 0; const char *g = "";
        if (maisonVisite()) { cJSON *m = motDe(i); g = cJSON_IsString(m) ? m->valuestring : ""; }
        else if (MP.onglet == MO_TRAVAUX) { cJSON *a = cJSON_GetArrayItem(mpListe("agrandissements"), i); g = jstr(a, "nom", "");
            if (!strcmp(P.travaux, jstr(a, "id", ""))) snprintf(d, sizeof d, "en travaux"); else if (aDrap(agrDrapeau(a))) snprintf(d, sizeof d, "construit"); else snprintf(d, sizeof d, "%d pièces", (int)jnum(a, "prix", 0)); }
        else if (MP.onglet == MO_ENSEMBLES) { cJSON *e = cJSON_GetArrayItem(mpListe("ensembles"), i); char ou[32]; g = jstr(e, "nom", "");
            if (MP.faits >> i & 1) snprintf(d, sizeof d, "complet !"); else snprintf(d, sizeof d, "%d sur %d", ensMeilleur(e, ou, sizeof ou), cJSON_GetArraySize(cJSON_GetObjectItem(e, "pieces"))); }
        else if (MP.onglet == MO_NOTE) { g = jstr(palDe(i), "nom", ""); if (palRecu(i)) snprintf(d, sizeof d, "reçu"); else if (maisonNote() >= (int)jnum(palDe(i), "points", 0)) snprintf(d, sizeof d, "à prendre !"); else snprintf(d, sizeof d, "%d points", (int)jnum(palDe(i), "points", 0)); }
        else { g = MP.livre[i].texte; snprintf(d, sizeof d, "%s", MP.livre[i].de); }
        maisonIco(i); ligneListe(k, i == MN.sel, g, d); }
    defilement(nl);
    if (maisonVisite()) {
        y = mpPara("Choisis un petit mot : il restera dans son livre d'or, et tout le monde pourra voir que tu es passé.", dx, y, dw, 24, N);
        mpPara("Tu peux aussi arroser ses plantes qui ont soif : dans son jardin, et dans sa véranda.", dx, y, dw, 21, G);
        aide("A : laisser ce mot    B : retour"); return 1; }
    if (MP.onglet == MO_TRAVAUX && MN.sel < nl) { cJSON *a = cJSON_GetArrayItem(mpListe("agrandissements"), MN.sel), *av = agrDe(jstr(a, "apres", "")); char o[200];
        texte(jstr(a, "nom", ""), dx, y, 30 * ECH, C4(N, 1)); y += 52 * ECH; y = mpPara(jstr(a, "texte", ""), dx, y, dw, 22, N);
        if (!strcmp(P.travaux, jstr(a, "id", ""))) { double r = P.travauxFin - (double)time(NULL); int mn = r > 0 ? (int)ceil(r / 60) : 0; float t = (float)jnum(a, "minutes", 10) * 60;
            snprintf(b, sizeof b, mn ? "%s y travaille : encore %d minute%s." : "%s range ses outils : c'est fini !", artisanNom(), mn, mn > 1 ? "s" : ""); y = mpPara(b, dx, y, dw, 22, G);
            barre(dx, y, dw, 14 * ECH, clampf(1 - (float)r / (t > 1 ? t : 1), .02f, 1), 0xffc93f); }
        else if (aDrap(agrDrapeau(a))) mpPara("Cette pièce est construite : décore-la (menu, puis « Décorer »).", dx, y, dw, 22, G);
        else { snprintf(b, sizeof b, "Prix : %d pièces. Durée : %d minutes.", (int)jnum(a, "prix", 0), (int)jnum(a, "minutes", 10)); y = mpPara(b, dx, y, dw, 22, P.argent < (int)jnum(a, "prix", 0) ? 0xb0503a : G);
            int ok = mpObjets(jstr(a, "objets", ""), 0, o, sizeof o); if (o[0]) { char t[200], id[40]; (void)ok; snprintf(t, sizeof t, "%s", jstr(a, "objets", ""));
                for (char *q = strtok(t, ","); q; q = strtok(NULL, ",")) { while (*q == ' ') q++; int nb = lireDon(q, id, sizeof id), j = sacCompte(id); if (!objetDe(id) || nb <= 0) continue;
                    snprintf(b, sizeof b, "%d x %s (tu en as %d)", nb, objetNom(id), j); y = pageLigneIco(id, b, y, j < nb ? 0xb0503a : G); } }
            if (av && !aDrap(agrDrapeau(av))) { snprintf(b, sizeof b, "D'abord : %s.", jstr(av, "nom", "")); mpPara(b, dx, y, dw, 22, 0xb0503a); } }
        aide("A : construire    L / R : ensembles, note, livre d'or    B : retour"); }
    else if (MP.onglet == MO_ENSEMBLES && MN.sel < nl) { cJSON *e = cJSON_GetArrayItem(mpListe("ensembles"), MN.sel), *p; char ou[32], t[80]; int n = ensMeilleur(e, ou, sizeof ou), fait = MP.faits >> MN.sel & 1;
        texte(jstr(e, "nom", ""), dx, y, 30 * ECH, C4(N, 1)); y += 52 * ECH; y = mpPara(jstr(e, "texte", ""), dx, y, dw, 21, N);
        ensBonusTexte(e, t, sizeof t); snprintf(b, sizeof b, "Dans une même pièce : %s.", t); y = mpPara(b, dx, y, dw, 22, fait ? 0x3a8a4a : G);
        cJSON_ArrayForEach(p, cJSON_GetObjectItem(e, "pieces")) if (cJSON_IsString(p)) { char id[48]; snprintf(id, sizeof id, "meuble-%s-%s", p->valuestring, jstr(e, "style", ""));
            int ici = n && ensPose(p->valuestring, jstr(e, "style", ""), ou), sac = sacCompte(id) > 0, aill = ensPose(p->valuestring, jstr(e, "style", ""), NULL);
            disque(dx + 18 * ECH, y + 14 * ECH, 18 * ECH, C4(ici ? 0x6cc070 : sac || aill ? 0xffc93f : 0xd9d0c4, .55f)); if (objetDe(id)) iconeObjet(id, dx + 18 * ECH, y + 14 * ECH, 36 * ECH, ici || sac || aill ? 1 : .55f); texte(objetDe(id) ? objetNom(id) : p->valuestring, dx + 46 * ECH, y, 21 * ECH, C4(N, 1));
            const char *q = ici ? "posé" : sac ? "dans le sac" : aill ? "dans une autre pièce" : "à trouver"; texte(q, dx + dw - largeurTexte(q, 18 * ECH), y + 2 * ECH, 18 * ECH, C4(G, 1)); y += 40 * ECH; }
        if (n) { snprintf(b, sizeof b, "Le mieux avancé : %s.", pieceNom(ou)); mpPara(b, dx, y + 8 * ECH, dw, 19, G); }
        aide("L / R : note, livre d'or, travaux    B : retour"); }
    else if (MP.onglet == MO_NOTE) { int no = maisonNote(), suiv = 0; for (int i = palNb() - 1; i >= 0; i--) if (no < (int)jnum(palDe(i), "points", 0)) suiv = (int)jnum(palDe(i), "points", 0);
        snprintf(b, sizeof b, "Ta note : %d points", no); texte(b, dx, y, 30 * ECH, C4(N, 1)); y += 48 * ECH; barre(dx, y, dw, 14 * ECH, suiv ? clampf((float)no / suiv, .02f, 1) : 1, 0xff8fb8); y += 34 * ECH;
        y = mpPara(jstr(mpListe("note"), "bonjour", ""), dx, y, dw, 21, N);
        if (MN.sel < nl) { palTexte(MN.sel, b, sizeof b); char r[300]; snprintf(r, sizeof r, "%s : %s", jstr(palDe(MN.sel), "nom", ""), b); char id[40]; lireDon(jstr(palDe(MN.sel), "objet", ""), id, sizeof id); y = pageLigneIco(id[0] && objetDe(id) ? id : "ui:piece", r, y, 0xa0522a); }
        mpPara("Des points pour chaque meuble, chaque meuble différent, le jardin, les ensembles complets, les pièces construites, le sol et les murs choisis.", dx, y, dw, 18, G);
        aide("A : prendre la récompense    L / R : livre d'or, travaux, ensembles    B : retour"); }
    else if (MP.onglet == MO_LIVRE) {
        if (!nl) y = mpPara(!EN_LIGNE ? "Le livre d'or s'ouvre en ligne : ce sont les autres joueurs qui y écrivent quand ils visitent ta maison." : MP.livreLu ? "Personne n'a encore écrit ici. Invite un ami à visiter ta maison du Village des Joueurs !" : "Le NAS ne répond pas : reviens plus tard.", dx, y, dw, 23, N);
        else if (MN.sel < nl) { snprintf(b, sizeof b, "« %s »", MP.livre[MN.sel].texte); y = mpPara(b, dx, y, dw, 26, N); snprintf(b, sizeof b, "de %s", MP.livre[MN.sel].de); mpPara(b, dx, y, dw, 22, G); }
        aide("L / R : travaux, ensembles, note    B : retour"); }
    return 1;
}
