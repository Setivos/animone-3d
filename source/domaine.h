/* domaine.h — le domaine du joueur (steve, 2026-12-23 : « je ne veux pas avoir le village des joueurs et la ferme, c'est doublon » ; « dans le
   domaine on doit pouvoir tout réaménager, le sol aussi »). La carte « ferme » (contenu/cartes/ferme.json, tools/domaine3d.py) est le domaine de
   chacun : sa maison, son potager, son verger, ses ruches et ses deux enclos. Derrière les portails du Village des Joueurs, celui de chaque voisin.
   - une pièce = ce qui se déplace d'un bloc : celles de « pieces » dans la carte (la maison, les enclos, les carrés du potager, la mare…), et tout
     objet ou décor seul (une case) ; « deco » : on peut aussi la ranger. domaineCarte (carteCharger) met chacune à la place choisie par le joueur :
     le reste du jeu lit la carte comme si elle avait été dessinée ainsi. Les numéros des parcelles, arbres et ruches ne changent jamais ;
   - P.dom (jeu.h, sauvegarde « domaine ») = les pièces déplacées et les sols repeints ; celui d'un voisin vient du NAS (VQ.t[].dom) ;
   - Décorer (maison.h) : les onglets « Sols » (DEC.mode 1) et « Déplacer » (DEC.mode 2) quand DEC.dehors.
   Inclus après maison.h. */
#pragma once

#define DOM_PIECES 140
typedef struct { char id[20], nom[40]; int bx, by, l, h, x, y, sol, deco, range; } PieceD;      /* bx, by : sa place dans la carte ; x, y : la place choisie */
static struct { PieceD p[DOM_PIECES]; int n, L, H; } DM;
static struct { int pris, dx, dz, sol, taille, sel; float sale; int vue; V3 but; } DO = {.pris = -1, .taille = 1};
static const struct { char c; const char *nom; } DOM_SOLS[] = {{'=', "Chemin"}, {'.', "Herbe"}, {',', "Herbe fleurie"}, {'h', "Herbe à pétales"}, {'f', "Herbe de forêt"}, {'o', "Mousse"},
    {'P', "Pavés"}, {'S', "Pavés sombres"}, {'#', "Dalles"}, {'%', "Carreaux de couleur"}, {'G', "Terre battue"}, {'t', "Terre de forêt"}, {'r', "Terre rouge"}, {':', "Sable"}, {'z', "Sable ratissé"}, {'n', "Neige"}};
#define DOM_NSOLS ((int)(sizeof DOM_SOLS / sizeof DOM_SOLS[0]))
static int domSolIdx(char c) { for (int i = 0; i < DOM_NSOLS; i++) if (DOM_SOLS[i].c == c) return i; return -1; }

static void domPoserNb(cJSON *o, const char *k, double v) { if (cJSON_GetObjectItem(o, k)) cJSON_ReplaceItemInObject(o, k, cJSON_CreateNumber(v)); else cJSON_AddNumberToObject(o, k, v); }
static int domPieceBase(int x, int y) { for (int i = 0; i < DM.n; i++) { PieceD *p = &DM.p[i]; if (x >= p->bx && x < p->bx + p->l && y >= p->by && y < p->by + p->h) return i; } return -1; }
static int domPieceIci(int x, int y) { for (int i = 0; i < DM.n; i++) { PieceD *p = &DM.p[i]; if (!p->range && x >= p->x && x < p->x + p->l && y >= p->y && y < p->y + p->h) return i; } return -1; }
static PieceD *domAjouter(const char *id, const char *nom, int x, int y, int l, int h) {
    if (DM.n >= DOM_PIECES) return NULL;
    PieceD *p = &DM.p[DM.n++]; memset(p, 0, sizeof *p); snprintf(p->id, sizeof p->id, "%s", id); snprintf(p->nom, sizeof p->nom, "%s", nom);
    p->bx = p->x = x; p->by = p->y = y; p->l = l; p->h = h; return p;
}
static struct DomP *domVu(int visite) { return visite ? &VQ.t[VQ.visiteT].dom : &P.dom; }
/* la carte telle que son habitant l'a arrangée (carteCharger, avant de la construire) */
static void domaineCarte(const char *id, cJSON *j) {
    if (strcmp(id, FERME)) return;
    int visite = VQ.visite && VQ.visiteF, L = DM.L = (int)jnum(j, "largeur", 0), H = DM.H = (int)jnum(j, "hauteur", 0); struct DomP *D = domVu(visite);
    cJSON *o, *dec = cJSON_GetObjectItem(j, "decor"), *hab = cJSON_GetObjectItem(j, "habitants"), *sol = cJSON_GetObjectItem(j, "sol"), *niv = cJSON_GetObjectItem(j, "hauteurs"); char k[24];
    DM.n = 0; DO.pris = -1; DO.sale = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "pieces")) { PieceD *p = domAjouter(jstr(o, "id", ""), jstr(o, "nom", "?"), (int)jnum(o, "x", 0), (int)jnum(o, "y", 0), (int)clampf((float)jnum(o, "l", 1), 1, 40), (int)clampf((float)jnum(o, "h", 1), 1, 40));
        if (p) { p->sol = cJSON_IsTrue(cJSON_GetObjectItem(o, "sol")); p->deco = cJSON_IsTrue(cJSON_GetObjectItem(o, "deco")); } }
    cJSON_ArrayForEach(o, hab) { int x = (int)jnum(o, "x", 0), y = (int)jnum(o, "y", 0); if (domPieceBase(x, y) >= 0) continue; snprintf(k, sizeof k, "h%d", (int)jnum(o, "id", 0)); domAjouter(k, jstr(o, "nom", "?"), x, y, 1, 1); }
    cJSON_ArrayForEach(o, dec) { int x = (int)jnum(o, "x", 0), y = (int)jnum(o, "y", 0); if (x <= 0 || y <= 0 || x >= L - 1 || y >= H - 1 || domPieceBase(x, y) >= 0) continue;      /* (la bordure reste) */
        snprintf(k, sizeof k, "d%d.%d", x, y); PieceD *p = domAjouter(k, jstr(decorJSON(jstr(o, "type", "")), "titre", jstr(o, "type", "?")), x, y, 1, 1); if (p) p->deco = 1; }
    for (int i = 0; i < D->n; i++) for (int q = 0; q < DM.n; q++) { PieceD *p = &DM.p[q]; if (strcmp(p->id, D->p[i].id)) continue;
        if (D->p[i].x < 0) { p->range = p->deco; continue; }
        if (D->p[i].x >= 1 && D->p[i].y >= 1 && D->p[i].x + p->l <= L - 1 && D->p[i].y + p->h <= H - 1) { p->x = D->p[i].x; p->y = D->p[i].y; } }
    /* les sols repeints, puis ce qui a le sien (la mare) par-dessus */
    static char base[DOM_H][DOM_L + 1]; int hh = H < DOM_H ? H : DOM_H; char *S[DOM_H] = {0}, *N[DOM_H] = {0};
    for (int y = 0; y < hh; y++) { cJSON *s = cJSON_GetArrayItem(sol, y), *n = cJSON_GetArrayItem(niv, y); if (cJSON_IsString(s) && (int)strlen(s->valuestring) >= L) S[y] = s->valuestring; if (cJSON_IsString(n) && (int)strlen(n->valuestring) >= L) N[y] = n->valuestring;
        snprintf(base[y], sizeof base[y], "%s", S[y] ? S[y] : ""); }
    for (int q = 0; q < DM.n; q++) if (DM.p[q].sol) for (int y = DM.p[q].by; y < DM.p[q].by + DM.p[q].h && y < hh; y++) for (int x = DM.p[q].bx; x < DM.p[q].bx + DM.p[q].l && x < L; x++) if (S[y]) { S[y][x] = '.'; if (N[y]) N[y][x] = '1'; }
    for (int y = 1; y < hh - 1; y++) for (int x = 1; x < L - 1 && x < DOM_L; x++) if (S[y] && D->sol[y][x] && domSolIdx(D->sol[y][x]) >= 0) S[y][x] = D->sol[y][x];
    for (int q = 0; q < DM.n; q++) if (DM.p[q].sol && !DM.p[q].range) for (int v = 0; v < DM.p[q].h; v++) for (int u = 0; u < DM.p[q].l; u++) { int by = DM.p[q].by + v, bx = DM.p[q].bx + u, y = DM.p[q].y + v, x = DM.p[q].x + u;
        if (by >= hh || y >= hh || !S[y] || base[by][bx] == '.' || !base[by][bx]) continue; S[y][x] = base[by][bx]; if (N[y]) N[y][x] = base[by][bx] == '~' ? '0' : '1'; }
    /* tout ce qui est sur une pièce la suit */
    static const char *LISTES[] = {"decor", "maisons", "habitants", "passages", "parcelles", "enclos"};
    for (int l = 0; l < 6; l++) { cJSON *a = cJSON_GetObjectItem(j, LISTES[l]);
        for (int i = cJSON_GetArraySize(a) - 1; i >= 0; i--) { o = cJSON_GetArrayItem(a, i); int q = domPieceBase((int)jnum(o, "x", 0), (int)jnum(o, "y", 0)); if (q < 0) continue;
            PieceD *p = &DM.p[q]; if (p->range) { cJSON_DeleteItemFromArray(a, i); continue; }
            int dx = p->x - p->bx, dy = p->y - p->by; if (!dx && !dy) continue;
            domPoserNb(o, "x", jnum(o, "x", 0) + dx); domPoserNb(o, "y", jnum(o, "y", 0) + dy);
            if (l == 5) { domPoserNb(o, "x0", jnum(o, "x0", 0) + dx); domPoserNb(o, "x1", jnum(o, "x1", 0) + dx); domPoserNb(o, "y0", jnum(o, "y0", 0) + dy); domPoserNb(o, "y1", jnum(o, "y1", 0) + dy); } } }
    /* à qui c'est : le numéro du terrain (DOM_MOI : chez moi, sans terrain au village) */
    int t = visite ? VQ.visiteT : P.terrain > 0 ? P.terrain : DOM_MOI;
    cJSON_ArrayForEach(o, hab) if (cJSON_IsTrue(cJSON_GetObjectItem(o, "domaine"))) domPoserNb(o, "terrain", t);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(j, "passages")) if (!strcmp(jstr(o, "carte", ""), "ma-maison")) domPoserNb(o, "terrain", t);
}

/* ---------------------------------------------------------------- réaménager */
/* la pièce i tiendrait-elle là ? Ni sur une autre, ni sur une décoration, ni devant l'entrée */
static int domaineLibre(int i, int x, int y) {
    PieceD *p = &DM.p[i]; if (x < 1 || y < 1 || x + p->l > DM.L - 1 || y + p->h > DM.H - 1) return 0;
    for (int v = y; v < y + p->h; v++) for (int u = x; u < x + p->l; u++) {
        for (int k = 0; k < C.npass; k++) if (C.pass[k].y == 0 && abs(C.pass[k].x - u) + abs(C.pass[k].y - v) <= 1) return 0;
        int q = domPieceIci(u, v); if (q >= 0 && q != i) return 0;
        for (int k = 0; k < P.ndehors; k++) if (P.dehors[k].x == u && P.dehors[k].z == v) return 0; }
    return 1;
}
/* relire la carte avec son nouvel arrangement, sans rien redemander au NAS ; le héros sort de ce qu'on lui a posé dessus */
static void domaineRelire(void) {
    int mode = DEC.mode; VQ.relire = 1; maisonRecharger(); VQ.relire = 0; DEC.on = 1; DEC.mode = mode;
    int x = (int)floorf(M.x), z = (int)floorf(M.z), best = 1 << 20, bx = x, bz = z; if (!C.bloque[z][x]) return;
    for (int v = 1; v < C.H - 1; v++) for (int u = 1; u < C.L - 1; u++) if (!C.bloque[v][u] && (u - x) * (u - x) + (v - z) * (v - z) < best) { best = (u - x) * (u - x) + (v - z) * (v - z); bx = u; bz = v; }
    M.x = bx + .5f; M.z = bz + .5f; M.y = hauteurSol(M.x, M.z); M.caseX = bx; M.caseZ = bz; M.suiv = v3(M.x, M.y, M.z + .5f);
}
static void domaineNoter(int i, int x, int y) {      /* x < 0 : rangée */
    int k = 0; while (k < P.dom.n && strcmp(P.dom.p[k].id, DM.p[i].id)) k++;
    if (k == P.dom.n) { if (P.dom.n >= DOM_NOTES) return; P.dom.n++; }
    snprintf(P.dom.p[k].id, sizeof P.dom.p[k].id, "%s", DM.p[i].id); P.dom.p[k].x = (signed char)x; P.dom.p[k].y = (signed char)y;
    if (x == DM.p[i].bx && y == DM.p[i].by) { P.dom.p[k] = P.dom.p[--P.dom.n]; }      /* à sa place d'origine : rien à retenir */
}
static void domainePrendre(int i) { DO.pris = i; if (DM.p[i].range) { DO.dx = DM.p[i].l / 2; DO.dz = DM.p[i].h / 2; } else { DO.dx = DEC.x - DM.p[i].x; DO.dz = DEC.z - DM.p[i].y; } snprintf(DEC.msg, sizeof DEC.msg, "%s : choisis sa nouvelle place.", DM.p[i].nom); }
static void domaineAgir(void) {
    char nom[40];
    if (DEC.mode == 1) {                                /* peindre */
        int r0 = -(DO.taille - 1) / 2, n = 0;
        for (int v = 0; v < DO.taille; v++) for (int u = 0; u < DO.taille; u++) { int x = DEC.x + r0 + u, z = DEC.z + r0 + v; if (x < 1 || z < 1 || x >= C.L - 1 || z >= C.H - 1 || x >= DOM_L || z >= DOM_H || solEau(C.sol[z][x])) continue; P.dom.sol[z][x] = DOM_SOLS[DO.sol].c; n++; }
        if (n) { DO.sale = .8f; BRUIT("ferme-labourer", sfx_grass()); compter("repeindre-sol", n); } else snprintf(DEC.msg, sizeof DEC.msg, "Ici, le sol reste comme il est.");
        return; }
    if (DO.pris < 0) { int i = domPieceIci(DEC.x, DEC.z); if (i < 0) { snprintf(DEC.msg, sizeof DEC.msg, "Rien à déplacer ici. (Tes décorations : onglet « Décorations ».)"); return; } domainePrendre(i); BRUIT("ferme-cueillir", sfx_pop()); return; }
    int x = DEC.x - DO.dx, y = DEC.z - DO.dz; snprintf(nom, sizeof nom, "%s", DM.p[DO.pris].nom);
    if (!domaineLibre(DO.pris, x, y)) { snprintf(DEC.msg, sizeof DEC.msg, "Pas la place ici pour : %s.", nom); return; }
    domaineNoter(DO.pris, x, y); compter("reamenager", 1); domaineRelire(); snprintf(DEC.msg, sizeof DEC.msg, "%s : c'est posé !", nom); BRUIT("ferme-planter", sfx_item()); sauvegarder();
}
/* ranger un décor (il attend dans la liste : « < » et « > ») */
static void domaineRanger(void) {
    int i = DO.pris >= 0 ? DO.pris : domPieceIci(DEC.x, DEC.z); char nom[40]; if (i < 0) return;
    snprintf(nom, sizeof nom, "%s", DM.p[i].nom); if (!DM.p[i].deco) { snprintf(DEC.msg, sizeof DEC.msg, "%s : ça se déplace, mais ça ne se range pas.", nom); return; }
    domaineNoter(i, -1, -1); domaineRelire(); snprintf(DEC.msg, sizeof DEC.msg, "%s : rangé. « < » et « > » pour le retrouver.", nom); sauvegarder();
}
static void domaineSuivant(int d) {
    if (DEC.mode == 1) { DO.sol = (DO.sol + d + DOM_NSOLS) % DOM_NSOLS; return; }
    if (!DM.n) return;
    DO.pris = -1; DO.sel = (DO.sel + d + DM.n) % DM.n; PieceD *p = &DM.p[DO.sel];
    if (p->range) { domainePrendre(DO.sel); return; }
    DEC.x = p->x + p->l / 2; DEC.z = p->y + p->h / 2; snprintf(DEC.msg, sizeof DEC.msg, "%s : A pour déplacer.", p->nom);
}
/* le bouton du milieu : la taille du pinceau, ou ranger */
static void domaineBouton(void) { if (DEC.mode == 1) DO.taille = DO.taille % 3 + 1; else domaineRanger(); }
static void domaineTic(float dt) {
    V3 b = v3(DEC.x + .5f, hauteurSol(DEC.x + .5f, DEC.z + .5f), DEC.z + .5f); DO.but = DO.vue ? vlerp(DO.but, b, clampf(dt * 7, 0, 1)) : b; DO.vue = 1;
    if (DO.sale > 0 && (DO.sale -= dt) <= 0) { DO.sale = 0; domaineRelire(); sauvegarder(); } }
static void domaineFermer(void) { if (DO.sale > 0) { DO.sale = 0; domaineRelire(); } DO.pris = -1; }
/* la caméra pendant qu'on arrange : de haut, au-dessus du curseur (elle tourne et zoome comme d'habitude) */
static int domaineCamera(V3 *o, V3 *t) {
    if (!DEC.on || !DEC.dehors || !DO.vue) { if (!DEC.on) DO.vue = 0; return 0; }
    float d = clampf(CAMERA.voulu * 1.5f + 3, 8, 22), p = 56 * PI / 180; *t = DO.but;
    *o = vadd(DO.but, vmul(v3(sinf(M.camAngle) * cosf(p), sinf(p), cosf(M.camAngle) * cosf(p)), d)); return 1;
}
static const char *domaineActionNom(void) { return DEC.mode == 1 ? "Peindre" : DO.pris >= 0 ? "Poser ici" : "Prendre"; }
static const char *domaineBoutonNom(void) {
    static char b[24]; if (DEC.mode == 1) { snprintf(b, sizeof b, "Pinceau %d", DO.taille); return b; }
    int i = DO.pris >= 0 ? DO.pris : domPieceIci(DEC.x, DEC.z); return i >= 0 && DM.p[i].deco ? "Ranger" : NULL;
}
static void domaineChoixNom(char *b, size_t n, char *b2, size_t n2) {
    if (DEC.mode == 1) { snprintf(b, n, "%s", DOM_SOLS[DO.sol].nom); snprintf(b2, n2, "%d/%d", DO.sol + 1, DOM_NSOLS); return; }
    int i = DO.pris >= 0 ? DO.pris : domPieceIci(DEC.x, DEC.z); snprintf(b, n, "%s", i >= 0 ? DM.p[i].nom : "Choisis un élément"); snprintf(b2, n2, "%s", DO.pris >= 0 ? "dans tes mains" : i >= 0 ? "à déplacer" : "ou « < » et « > »");
}
static void domaineDalle(int x, int z, V3 c, float a) { dessiner(&HALO_M, m4mul(m4trans(v3(x + .5f, hauteurSol(x + .5f, z + .5f) + .03f, z + .5f)), m4echelle(v3(.52f, .01f, .52f))), c.x, c.y, c.z, a); }
static void domaineDecorDessiner3D(void) {
    float pu = .5f + .15f * sinf(TEMPS * 5);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    if (DEC.mode == 1) {
        if (DO.sale > 0) for (int z = 1; z < C.H - 1 && z < DOM_H; z++) for (int x = 1; x < C.L - 1 && x < DOM_L; x++) if (P.dom.sol[z][x] && P.dom.sol[z][x] != C.sol[z][x] && !solEau(C.sol[z][x])) domaineDalle(x, z, couleurSolNom(P.dom.sol[z][x]), .9f);
        int r0 = -(DO.taille - 1) / 2; for (int v = 0; v < DO.taille; v++) for (int u = 0; u < DO.taille; u++) domaineDalle(DEC.x + r0 + u, DEC.z + r0 + v, couleurSolNom(DOM_SOLS[DO.sol].c), pu + .2f);
    } else {
        int i = DO.pris >= 0 ? DO.pris : domPieceIci(DEC.x, DEC.z);
        if (i < 0) domaineDalle(DEC.x, DEC.z, couleurHex("#fff2b0"), pu);
        else { PieceD *p = &DM.p[i]; int x = DO.pris >= 0 ? DEC.x - DO.dx : p->x, z = DO.pris >= 0 ? DEC.z - DO.dz : p->y; V3 c = DO.pris < 0 ? couleurHex("#78aaff") : domaineLibre(i, x, z) ? couleurHex("#78e6a0") : couleurHex("#ff6e6e");
            for (int v = 0; v < p->h; v++) for (int u = 0; u < p->l; u++) if (x + u >= 0 && z + v >= 0 && x + u < C.L && z + v < C.H) domaineDalle(x + u, z + v, c, pu); }
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}

/* où je suis, pour la présence (en_ligne.h) : chacun son domaine et sa maison, la même carte mais pas le même endroit (« ferme#<terrain> ») */
static void domaineOu(char *b, size_t n) {
    snprintf(b, n, "%s", C.id); if (!C.maison && !fermeIci()) return;
    int t = voisinIci() ? VQ.visiteT : P.terrain; if (t > 0) snprintf(b, n, "%.38s#%d", C.id, t); else snprintf(b, n, "%.38s#%s", C.id, EL.id);
}

/* ---------------------------------------------------------------- la sauvegarde (et ce que le NAS montre d'un voisin) */
static void domaineSauver(cJSON *j) {
    cJSON *d = cJSON_AddObjectToObject(j, "domaine"), *a; cJSON_AddNumberToObject(d, "v", 1);
    if (P.dom.n) { a = cJSON_AddArrayToObject(d, "pieces"); for (int i = 0; i < P.dom.n; i++) { cJSON *o = cJSON_CreateArray(); cJSON_AddItemToArray(o, cJSON_CreateString(P.dom.p[i].id)); cJSON_AddItemToArray(o, cJSON_CreateNumber(P.dom.p[i].x)); cJSON_AddItemToArray(o, cJSON_CreateNumber(P.dom.p[i].y)); cJSON_AddItemToArray(a, o); } }
    int peint = 0; for (int y = 0; y < DOM_H; y++) for (int x = 0; x < DOM_L; x++) peint |= P.dom.sol[y][x];
    if (peint) { a = cJSON_AddArrayToObject(d, "sol"); for (int y = 0; y < DOM_H; y++) { char l[DOM_L + 1]; for (int x = 0; x < DOM_L; x++) l[x] = P.dom.sol[y][x] ? P.dom.sol[y][x] : ' '; l[DOM_L] = 0; cJSON_AddItemToArray(a, cJSON_CreateString(l)); } }
}
static void domaineLire(cJSON *d, struct DomP *D) {
    memset(D, 0, sizeof *D); cJSON *o; int y = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(d, "pieces")) if (D->n < DOM_NOTES && cJSON_GetArraySize(o) >= 3 && cJSON_IsString(cJSON_GetArrayItem(o, 0))) { snprintf(D->p[D->n].id, sizeof D->p[0].id, "%s", cJSON_GetArrayItem(o, 0)->valuestring);
        D->p[D->n].x = (signed char)clampf((float)cJSON_GetArrayItem(o, 1)->valuedouble, -1, 100); D->p[D->n++].y = (signed char)clampf((float)cJSON_GetArrayItem(o, 2)->valuedouble, -1, 100); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(d, "sol")) { if (y >= DOM_H) break; if (cJSON_IsString(o)) for (int x = 0; x < DOM_L && o->valuestring[x]; x++) if (domSolIdx(o->valuestring[x]) >= 0) D->sol[y][x] = o->valuestring[x]; y++; }
}
/* une partie d'avant le domaine : le jardin du village rejoint celui de la ferme. Les parcelles achetées des deux côtés s'additionnent, les plantes et
   la terre labourée gardent leur état ; les anciens numéros du village : 8 + 25 x (terrain - 1) + rang - 1 (ceux d'Animone 2D) */
static int domRang(const char *ou) { return strncmp(ou, QUARTIER ":", sizeof QUARTIER) ? 0 : (atoi(ou + sizeof QUARTIER) - 8) % 25 + 1; }
static void domaineMigrer(void) {
    int f = P.ferme.champs < 6 ? 6 : P.ferme.champs, v = P.champs > 4 ? P.champs : P.terrain ? 4 : 0;      /* (des parcelles achetées comptent même sans terrain : une partie d'Animone 2D) */
    for (int i = 0; i < P.njardin; i++) { int r = domRang(P.jardin[i].ou); if (r > v) v = r; }
    if (v > 20) v = 20;
    if (v || P.ferme.champs) P.ferme.champs = f + v > DOM_PARC ? DOM_PARC : f + v;
    for (int i = 0; i < P.njardin; i++) { int r = domRang(P.jardin[i].ou); if (r > 0) snprintf(P.jardin[i].ou, sizeof P.jardin[i].ou, FERME ":%d", f + r); }
    for (int i = 0; i < P.nlaboure; i++) { int r = domRang(P.laboure[i]); if (r > 0) snprintf(P.laboure[i], sizeof P.laboure[i], FERME ":%d", f + r); }
    P.champs = 0; if (!strcmp(P.carte, QUARTIER)) { P.x = 24.5f; P.z = 5.5f; }      /* (le village a un nouveau plan : on repart de son entrée) */
}
