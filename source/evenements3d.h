/* evenements3d.h — les événements en ligne (steve, 2026-12-23, idée 5 : « chasse aux œufs à Pâques, citrouilles à Halloween, et des récompenses
   à partager entre amis » ; style cosy et chibi). Réglages : contenu/evenements3d.json (atelier → Événements en ligne), modèles : tools/evenements3d.py.
   L'événement ouvert (le premier de la liste) suit les dates d'un décor de saison (saisons3d.json) ou les siennes ; sa clé est « id:année ».
   Chaque jour, chaque carte dehors cache quelques trouvailles (P.evt.pris = celles du jour déjà prises). Elles donnent la monnaie de l'événement :
   - ma chasse : des récompenses selon ce que j'ai trouvé (P.evt.pal, un bit par palier) ;
   - tout le village : le total de tous les joueurs du NAS, payé par une lettre à chacun (serveur3d.py : evt_…) ;
   - l'échoppe : des meubles, une tenue, des objets contre la monnaie ;
   - mes amis : offrir un panier surprise, cacher une surprise sur la carte ; et ce qu'on trouve à côté d'un ami se partage.
   Une personne accueille les joueurs à côté de son étal (rôle « evenement ») ; les habitants donnent aussi une trouvaille par jour.
   Dort pendant les tests sauf EV.force. Sans NAS : tout marche sauf le village et les amis. Inclus après jeux3d.h. */
#pragma once

enum { EO_CHASSE, EO_VILLAGE, EO_ECHOPPE, EO_AMIS, EO_N };
static const char *EO_NOMS[EO_N] = {"Ma chasse", "Tout le village", "Échoppe", "Mes amis"};
#define EVT_ID 96040            /* l'hôte de l'événement */
#define EVT_POINTS 12
#define EVT_CACHES 12
static struct {
    cJSON *j, *e; int gen, force; char cle[40]; float t;                /* le fichier, l'événement ouvert (NULL : aucun) */
    struct { int x, z, or, prise; const char *modele; unsigned h; float saut; } p[EVT_POINTS]; int np;      /* ce qui est caché sur la carte */
    struct { int k, x, z; char nom[20]; } c[EVT_CACHES]; int nc;        /* les surprises des autres joueurs, ici (le NAS) */
    int commun, nb, ntop, recu, txtVu; struct { char nom[20]; int n; } top[5];   /* recu : le NAS a répondu pour cet événement */
    char mots[4][120]; int nmots; float pousse;                         /* les petits mots des amis, à montrer ; le temps avant de renvoyer mon total */
    char gain[60]; float gainT; V3 gainP; struct { V3 p, v, c; float t; } eclat[24];
    int hx, hz, etal; float bandeau;                                    /* l'étal de l'hôte ; « 5 œufs se cachent ici » */
    int onglet; struct { char id[12], nom[20]; int enligne, fait, n; } ami[40]; int nami, paniers, caches, amisLu; float tourne;
    PersoM pm; int essai;                                               /* le héros essaie la tenue de l'échoppe */
} EV = {.gen = -1, .essai = -1};

/* ---------------------------------------------------------------- quel événement, aujourd'hui ? */
/* le texte n° i d'une liste */
static const char *evtTexte(cJSON *l, int i) { cJSON *t = cJSON_GetArrayItem(l, i); return cJSON_IsString(t) ? t->valuestring : ""; }
static unsigned evtJour(void) { char j[12]; int a = 0, m = 0, d = 0; jourCourant(j, sizeof j); sscanf(j, "%d-%d-%d", &a, &m, &d); return (unsigned)(a * 10000 + m * 100 + d); }
/* ouvert aujourd'hui ? et sa clé, avec l'année où il a commencé (le même calcul qu'evt_periode de serveur3d.py) */
static int evtOuvert(cJSON *e, char *cle, size_t n) {
    cJSON *d = e, *s; const char *sa = jstr(e, "saison", "");
    if (sa[0]) { d = NULL; saisonsLire(); cJSON_ArrayForEach(s, cJSON_GetObjectItem(SD.j, "saisons")) if (!strcmp(jstr(s, "id", ""), sa)) d = s; if (!d) return 0; }
    int a = anneeJeu(), m, j, m1 = 0, j1 = 0, m2 = 0, j2 = 0, ouvert = 0; dateJeu(&m, &j, NULL);
    const char *du = jstr(d, "du", ""), *au = jstr(d, "au", ""); size_t l1 = strlen(du), l2 = strlen(au);
    sscanf(l1 > 5 ? du + l1 - 5 : du, "%d-%d", &m1, &j1); sscanf(l2 > 5 ? au + l2 - 5 : au, "%d-%d", &m2, &j2);
    if (!cJSON_GetObjectItem(d, "paques") && m1 * 100 + j1 > m2 * 100 + j2 && m * 100 + j <= m2 * 100 + j2) a--;
    if (sa[0]) ouvert = saisonDateOuverte(d);                               /* les dates du décor de saison ; sinon les siennes */
    else if (l1 && l2) { char p[24]; snprintf(p, sizeof p, "%02d-%02d..%02d-%02d", m1, j1, m2, j2); ouvert = dateDans(p); }
    const char *et = jstr(e, "etat", "auto"); if (!strcmp(et, "fermee")) ouvert = 0; if (!strcmp(et, "ouverte")) ouvert = 1;
    snprintf(cle, n, "%.28s:%d", jstr(e, "id", "?"), a); return ouvert;
}
static const char *evtS(const char *cle, const char *defaut) { return jstr(EV.e, cle, defaut); }
static cJSON *evtAmisJ(void) { return cJSON_GetObjectItem(EV.j, "amis"); }
static int evtAmisN(const char *cle, int defaut) { return (int)jnum(evtAmisJ(), cle, defaut); }
static const char *evtMonnaie(void) { return evtS("monnaie", ""); }
/* choisir l'événement ; un nouvel événement repart de zéro (la monnaie reste dans le sac) */
static void evtChoisir(void) {
    if (EV.gen != contenuGen || !EV.j) { cJSON_Delete(EV.j); EV.j = lireJSON("evenements3d.json"); EV.gen = contenuGen; EV.essai = -1; }
    cJSON *x, *e = NULL; char cle[40] = "";
    if ((!AUTOTEST || EV.force) && EV.j && !cJSON_IsFalse(cJSON_GetObjectItem(EV.j, "actif")))
        cJSON_ArrayForEach(x, cJSON_GetObjectItem(EV.j, "evenements")) if (!cJSON_IsFalse(cJSON_GetObjectItem(x, "actif")) && jstr(x, "id", "")[0] && evtOuvert(x, cle, sizeof cle)) { e = x; break; }
    EV.e = e; if (!e) { EV.cle[0] = 0; EV.np = EV.nc = 0; EV.etal = 0; return; }
    if (strcmp(EV.cle, cle)) { snprintf(EV.cle, sizeof EV.cle, "%s", cle); EV.recu = EV.commun = EV.nb = EV.ntop = EV.nc = EV.nmots = 0; EV.txtVu = -1; }
    if (strcmp(P.evt.cle, cle)) { memset(&P.evt, 0, sizeof P.evt); snprintf(P.evt.cle, sizeof P.evt.cle, "%s", cle); }
    unsigned j = evtJour(); if (P.evt.jour != j) { P.evt.jour = j; P.evt.npris = 0; P.evt.donnes = 0; }
}
static int evtOn(void) { return EV.e != NULL; }
static int evtTotal(void) { return P.evt.n + P.evt.part; }                /* ce que j'ai trouvé, et ce que mes amis ont partagé */
static int evtPris(unsigned h) { for (int i = 0; i < P.evt.npris; i++) if (P.evt.pris[i] == h) return 1; return 0; }
static void evtPrendre(unsigned h) { if (P.evt.npris < MAX_EVT_PRIS) P.evt.pris[P.evt.npris++] = h; }

/* ---------------------------------------------------------------- cacher les trouvailles du jour sur la carte */
static int evtMarche(int x, int z, int x2, int z2) { return x2 > 0 && z2 > 0 && x2 < C.L - 1 && z2 < C.H - 1 && !C.bloque[z2][x2] && fabsf(hauteurNiv(C.niv[z2][x2]) - hauteurNiv(C.niv[z][x])) <= .35f; }
static void evtPlacerCarte(void) {
    EV.np = 0; EV.gainT = 0; memset(EV.eclat, 0, sizeof EV.eclat); evtChoisir(); if (!evtOn() || C.interieur || !strncmp(C.id, "ma-maison", 9)) return;
    cJSON *l = cJSON_GetObjectItem(EV.e, "cartes"), *q, *mo = cJSON_GetObjectItem(EV.e, "modeles"); int nm = cJSON_GetArraySize(mo), ici = !cJSON_GetArraySize(l); if (!nm) return;
    cJSON_ArrayForEach(q, l) ici |= cJSON_IsString(q) && !strcmp(q->valuestring, C.id); if (!ici) return;
    /* les cases où l'on peut aller à pied depuis l'arrivée */
    static unsigned char vu[CARTE_MAX][CARTE_MAX]; static short pile[CARTE_MAX * CARTE_MAX][2]; memset(vu, 0, sizeof vu); int n = 0, i = 0, x0 = (int)M.x, z0 = (int)M.z;
    if (x0 < 0 || z0 < 0 || x0 >= C.L || z0 >= C.H) return;
    vu[z0][x0] = 1; pile[n][0] = (short)x0; pile[n++][1] = (short)z0;
    for (; i < n; i++) { static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; int x = pile[i][0], z = pile[i][1];
        for (int k = 0; k < 4; k++) { int a = x + D[k][0], b = z + D[k][1]; if (evtMarche(x, z, a, b) && !vu[b][a]) { vu[b][a] = 1; pile[n][0] = (short)a; pile[n++][1] = (short)b; } } }
    unsigned h = briHash(C.id, briHash(EV.cle, evtJour())); int voulu = (int)clampf((float)jnum(EV.e, "parCarte", 5), 0, EVT_POINTS - 1); if (C.L * C.H > 1600 && voulu) voulu++;
    for (int e = 0; e < 900 && EV.np < voulu; e++) {
        h = h * 1103515245u + 12345u; int x = 1 + (int)((h >> 8) % (unsigned)(C.L > 2 ? C.L - 2 : 1)); h = h * 1103515245u + 12345u; int z = 1 + (int)((h >> 8) % (unsigned)(C.H > 2 ? C.H - 2 : 1));
        if (!vu[z][x] || C.bloque[z][x] || strchr("=~wWliPR#", C.sol[z][x])) continue;
        int cache = 0, ok = 1; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) cache |= C.bloque[z + b][x + a] == 1 || C.bloque[z + b][x + a] == 3;
        if (!cache && e < 600) continue;                                  /* plutôt contre un arbre, une maison, une barrière */
        for (int k = 0; k < C.npass && ok; k++) ok = abs(C.pass[k].x - x) + abs(C.pass[k].y - z) > 2;
        for (int k = 0; k < C.npnj && ok; k++) ok = abs((int)C.pnj[k].x0 - x) + abs((int)C.pnj[k].z0 - z) > 1;
        for (int k = 0; k < C.nparc && ok; k++) ok = abs(C.parc[k].x - x) + abs(C.parc[k].y - z) > 1;
        for (int k = 0; k < C.nencl && ok; k++) ok = !(x >= C.encl[k].x0 && x <= C.encl[k].x1 && z >= C.encl[k].y0 && z <= C.encl[k].y1);
        for (int k = 0; k < RCO.n && ok; k++) ok = RCO.p[k].x != x || RCO.p[k].z != z;
        for (int k = 0; k < NBRI && ok; k++) ok = BRI[k].x != x || BRI[k].z != z;
        for (int k = 0; k < EV.np && ok; k++) ok = abs(EV.p[k].x - x) + abs(EV.p[k].z - z) > 4;
        if (!ok) continue;
        unsigned r = (h >> 7) ^ (h >> 19); int o = (int)(r % 100) < (int)jnum(EV.e, "doreChance", 8) && evtS("dore", "")[0];
        EV.p[EV.np].x = x; EV.p[EV.np].z = z; EV.p[EV.np].or = o; EV.p[EV.np].modele = o ? evtS("dore", "") : evtTexte(mo, (int)(r / 100 % (unsigned)nm));
        EV.p[EV.np].h = briHash(C.id, evtJour()) + (unsigned)(z * 1000 + x) * 2654435761u; EV.p[EV.np].prise = evtPris(EV.p[EV.np].h); EV.p[EV.np++].saut = hasard() * 3; }
    if (EV.np) EV.bandeau = 4;
}
static int evtReste(void) { int n = 0; for (int i = 0; i < EV.np; i++) n += !EV.p[i].prise; return n; }

/* ---------------------------------------------------------------- l'hôte et son étal */
static int evtLibre(int x, int z) {
    if (x < 1 || z < 1 || x >= C.L - 1 || z >= C.H - 1 || C.bloque[z][x]) return 0;
    for (int i = 0; i < C.npnj; i++) if ((int)C.pnj[i].x == x && (int)C.pnj[i].z == z) return 0;
    return 1;
}
static void evtPlacer(void) {
    EV.etal = 0; evtChoisir(); cJSON *h = cJSON_GetObjectItem(EV.e, "hote"); if (!evtOn() || !h || strcmp(jstr(h, "carte", ""), C.id) || btqRole("evenement") || C.npnj >= MAX_PNJ) return;
    int x = (int)jnum(h, "x", C.L / 2), z = (int)jnum(h, "y", C.H / 2); if (!evtLibre(x, z) && !duelCaseLibre(x, z, &x, &z)) return;
    Habitant *q = &C.pnj[C.npnj++]; memset(q, 0, sizeof *q); q->sorte = HB_PNJ; q->id = EVT_ID; snprintf(q->nom, sizeof q->nom, "%s", jstr(h, "nom", "La fête")); snprintf(q->role, sizeof q->role, "evenement");
    q->x = q->x0 = x + .5f; q->z = q->z0 = z + .5f; q->rx0 = x; q->rz0 = z; q->lect = lecteurNeuf(); q->bloqueAvant = C.bloque[z][x];
    q->corps = construirePerso(couleurHex("#8a5a3c"), couleurHex(evtS("couleur", "#ff9fb8"))); pnjSiNomme(q, jstr(h, "tenue", ""));
    if (evtLibre(x + 1, z) && evtLibre(x + 2, z)) { EV.etal = 1; EV.hx = x + 1; EV.hz = z; for (int k = 1; k < 3; k++) { C.bloque[z][x + k] = 1; C.haut[z][x + k] = 14; } }
}
static void evtPageOuvrir(void) { EV.onglet = EO_CHASSE; EV.amisLu = 0; EV.tourne = 0; pageOuvrir(PG_EVENEMENT); }
static int evtParler(Habitant *h) {
    if (strcmp(h->role, "evenement")) return 0;
    if (!evtOn()) { direTexte(h->nom, "La fête est finie. À l'année prochaine !"); return 1; }
    char d[60], b[600] = ""; size_t l = 0; snprintf(d, sizeof d, "evt:%s:vu", EV.cle); cJSON *t = cJSON_GetObjectItem(cJSON_GetObjectItem(EV.e, "hote"), "texte"), *q;
    if (!aDrap(d)) { poserDrap(d); cJSON_ArrayForEach(q, t) if (cJSON_IsString(q) && l < sizeof b) l += (size_t)snprintf(b + l, sizeof b - l, "%s%s", l ? "|" : "", q->valuestring); direTexte(h->nom, b[0] ? b : "Bienvenue à la fête !"); }
    else { snprintf(b, sizeof b, "Tu en as déjà trouvé %d. Regarde ce que j'ai pour toi !", evtTotal()); direTexte(h->nom, b); }
    M.apresLignes = evtPageOuvrir; return 1;
}

/* ---------------------------------------------------------------- ramasser */
static void evtEclats(V3 p, unsigned coul, int n) {
    static const unsigned F[4] = {0xffd45e, 0xffffff, 0xff9fb8, 0x8fc8ee};
    for (int i = 0; i < 24 && n; i++) if (EV.eclat[i].t <= 0) { float a = hasard() * 2 * PI, v = .5f + hasard(); unsigned c = i % 2 ? coul : F[i / 2 % 4]; n--;
        EV.eclat[i].p = vadd(p, v3(0, .25f, 0)); EV.eclat[i].v = v3(cosf(a) * v, 1.6f + hasard() * 1.4f, sinf(a) * v); EV.eclat[i].c = v3((c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f); EV.eclat[i].t = .9f; }
}
static unsigned evtCouleur(void) { const char *c = evtS("couleur", "#ffd45e"); return c[0] == '#' ? (unsigned)strtoul(c + 1, NULL, 16) : 0xffd45eu; }
static int evtPalierN(int i) { return (int)jnum(cJSON_GetArrayItem(cJSON_GetObjectItem(EV.e, "paliers"), i), "n", 0); }
static int evtNbPaliers(void) { int n = cJSON_GetArraySize(cJSON_GetObjectItem(EV.e, "paliers")); return n > 30 ? 30 : n; }
static int evtAPrendre(void) { int n = 0; if (evtOn()) for (int i = 0; i < evtNbPaliers(); i++) n += !(P.evt.pal >> i & 1) && evtTotal() >= evtPalierN(i); return n; }
/* envoyer mon total au NAS ; direct : ce que je viens de trouver (les amis à côté en ont leur part) */
static void evtEnvoyer(int direct) {
    if (!EN_LIGNE || !evtOn()) return;
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "cle", EV.cle); cJSON_AddNumberToObject(c, "n", P.evt.n); cJSON_AddNumberToObject(c, "direct", direct); vivPousser("evt_trouve", c); EV.pousse = 8;
}
static void evtGagner(int n, V3 p, const char *mot) {
    int avant = evtAPrendre(); P.evt.n += n; sacAjouter(evtMonnaie(), n); compter("evenement-trouver", n); evtEnvoyer(n);
    snprintf(EV.gain, sizeof EV.gain, "%s+%d", mot, n); EV.gainT = 2.2f; EV.gainP = vadd(p, v3(0, .9f, 0)); evtEclats(p, evtCouleur(), n > 1 ? 16 : 9); sfx_item();
    if (evtAPrendre() > avant) { infoBreve("Une récompense t'attend ! Menu, Événement."); M.infoT = 4; sfx_quete(); }
    sauvegarder();
}
static V3 evtPos(int x, int z) { return v3(x + .5f, hauteurSol(x + .5f, z + .5f), z + .5f); }
/* ce qui est tout près : i (une trouvaille), 100 + i (la surprise d'un ami), -1 */
static int evtDevant(void) {
    float best = 1.45f, fx = sinf(M.angle), fz = cosf(M.angle); int b = -1; if (!evtOn() || M.monture || M.surf || C.interieur) return -1;
    for (int i = 0; i < EV.np + EV.nc; i++) { int s = i >= EV.np; if (!s && EV.p[i].prise) continue;
        float dx = (s ? EV.c[i - EV.np].x : EV.p[i].x) + .5f - M.x, dz = (s ? EV.c[i - EV.np].z : EV.p[i].z) + .5f - M.z, d = hypotf(dx, dz);
        if (d < best && (d < .8f || (dx * fx + dz * fz) / d > .2f)) { best = d; b = s ? 100 + i - EV.np : i; } }
    return b;
}
static void evtSurprise(int i) {
    V3 p = evtPos(EV.c[i].x, EV.c[i].z); cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "cle", EV.cle); cJSON_AddNumberToObject(c, "cache", EV.c[i].k);
    cJSON *r = quartierAppel("evt_prendre", c); char b[160]; int k = EV.c[i].k;
    if (!r) { infoBreve("Le NAS ne répond pas. Réessaie dans un instant."); return; }
    for (int q = i; q < EV.nc - 1; q++) EV.c[q] = EV.c[q + 1]; EV.nc--; P.evt.surprise = k;
    if (!cJSON_GetObjectItem(r, "ok")) { infoBreve(jstr(r, "erreur", "Trop tard !")); cJSON_Delete(r); return; }
    evtGagner((int)jnum(r, "gain", 3), p, ""); snprintf(b, sizeof b, "Tu as trouvé la surprise de %s !", jstr(r, "nom", "ton ami")); infoBreve(b); M.infoT = 4; compter("evenement-surprise", 1); cJSON_Delete(r);
}
static int evtInteragir(void) {
    int i = evtDevant(); if (i < 0) return 0; persoGeste(&JOUEUR, GST_RAMASSE, .8f);
    if (i >= 100) { M.angle = atan2f(EV.c[i - 100].x + .5f - M.x, EV.c[i - 100].z + .5f - M.z); evtSurprise(i - 100); return 1; }
    M.angle = atan2f(EV.p[i].x + .5f - M.x, EV.p[i].z + .5f - M.z); EV.p[i].prise = 1; evtPrendre(EV.p[i].h);
    evtGagner(EV.p[i].or ? (int)jnum(EV.e, "doreVaut", 5) : 1, evtPos(EV.p[i].x, EV.p[i].z), EV.p[i].or ? "Doré ! " : ""); return 1;
}
/* « Des bonbons ou un sort ! » : un habitant ordinaire donne une trouvaille, une fois par jour (histoireParler) */
static int evtHabitant(Habitant *h) {
    if (!evtOn() || h->sorte != HB_PNJ || h->role[0] || !h->nom[0]) return 0;
    cJSON *a = cJSON_GetObjectItem(EV.e, "habitants"), *r = cJSON_GetObjectItem(a, "reponses"); int n = cJSON_GetArraySize(r); if (!n || cJSON_IsFalse(cJSON_GetObjectItem(a, "actif")) || P.evt.donnes >= (int)jnum(a, "parJour", 6)) return 0;
    unsigned k = briHash(h->nom, briHash(C.id, evtJour() + 77u)); if (evtPris(k)) return 0;
    evtPrendre(k); P.evt.donnes++; const char *ph = jstr(a, "phrase", ""); if (ph[0]) { char b[200]; snprintf(b, sizeof b, "« %s »", ph); dire(b); }
    direTexte(h->nom, evtTexte(r, (int)((k >> 5) % (unsigned)n))); evtGagner((int)clampf((float)jnum(a, "donne", 1), 1, 20), v3(M.x, M.y, M.z), ""); return 1;
}

/* ---------------------------------------------------------------- ce que dit le NAS avec la présence (EL.feteTxt) */
static void evtServeurLire(void) {
    if (!EN_LIGNE || !EL.mx) return;
    char *t = NULL; SDL_LockMutex(EL.mx); if (EL.feteN != EV.txtVu) { EV.txtVu = EL.feteN; if (EL.feteTxt) t = strdup(EL.feteTxt); } SDL_UnlockMutex(EL.mx); if (!t) return;
    cJSON *r = cJSON_Parse(t), *o; free(t); if (!r || strcmp(jstr(r, "cle", ""), EV.cle)) { cJSON_Delete(r); return; }
    int part = (int)jnum(r, "part", 0), moi = (int)jnum(r, "moi", 0); EV.recu = 1; EV.commun = (int)jnum(r, "commun", 0); EV.nb = (int)jnum(r, "nb", 0); EV.ntop = EV.nc = 0;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "top")) if (EV.ntop < 5) { snprintf(EV.top[EV.ntop].nom, 20, "%s", evtTexte(o, 0)); EV.top[EV.ntop++].n = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(o, 1)); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "caches")) if (EV.nc < EVT_CACHES && (int)jnum(o, "k", 0) != P.evt.surprise) { EV.c[EV.nc].k = (int)jnum(o, "k", 0); EV.c[EV.nc].x = (int)jnum(o, "x", 0); EV.c[EV.nc].z = (int)jnum(o, "z", 0); snprintf(EV.c[EV.nc++].nom, 20, "%s", jstr(o, "nom", "?")); }
    if (moi > P.evt.n) P.evt.n = moi;                                     /* une vieille sauvegarde : le NAS se souvient */
    if (part > P.evt.part) { int d = part - P.evt.part; P.evt.part = part; sacAjouter(evtMonnaie(), d); sauvegarder(); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "mots")) { int k = (int)cJSON_GetNumberValue(cJSON_GetArrayItem(o, 0)); if (k > P.evt.mot) { P.evt.mot = k; if (EV.nmots < 4) snprintf(EV.mots[EV.nmots++], sizeof EV.mots[0], "%s", evtTexte(o, 1)); } }
    if (moi < P.evt.n && EV.pousse <= 0) evtEnvoyer(0);                    /* trouvé sans le NAS : on lui raconte */
    cJSON_Delete(r);
}
static const char *evtCarteNom(const char *id) {
    static char b[60]; cJSON *l = lireJSON("cartes/liste.json"), *o; snprintf(b, sizeof b, "%s", id);
    cJSON_ArrayForEach(o, l) if (!strcmp(jstr(o, "id", ""), id)) snprintf(b, sizeof b, "%s", jstr(o, "nom", id));
    cJSON_Delete(l); return b;
}
/* chaque image dans le monde (vieMaj) */
static void evtMaj(float dt) {
    for (int i = 0; i < 24; i++) if (EV.eclat[i].t > 0) { EV.eclat[i].t -= dt; EV.eclat[i].p = vadd(EV.eclat[i].p, vmul(EV.eclat[i].v, dt)); EV.eclat[i].v.y -= 5 * dt; }
    if (EV.gainT > 0) EV.gainT -= dt; if (EV.bandeau > 0) EV.bandeau -= dt; if (EV.pousse > 0) EV.pousse -= dt;
    if ((EV.t += dt) < 1) return; EV.t = 0;
    int avant = evtOn(); unsigned j = P.evt.jour; char cle[40]; snprintf(cle, sizeof cle, "%s", EV.cle); evtChoisir();
    if (evtOn() && (!avant || strcmp(cle, EV.cle) || j != P.evt.jour)) evtPlacerCarte();      /* l'événement commence, minuit passe : de nouvelles cachettes */
    if (!evtOn()) return;
    evtServeurLire(); if (!ecranLibre() || M.infoT > 0) return;
    if (EV.nmots) { infoBreve(EV.mots[0]); M.infoT = 4; memmove(EV.mots, EV.mots + 1, sizeof EV.mots[0] * (size_t)--EV.nmots); return; }
    char d[60]; snprintf(d, sizeof d, "evt:%s", EV.cle); if (aDrap(d)) return;
    char b[260]; poserDrap(d); M.nlignes = 0; M.ligne = 0; snprintf(b, sizeof b, "%s commence !", evtS("nom", "La fête")); dire(b); if (evtS("texte", "")[0]) dire(evtS("texte", ""));
    cJSON *h = cJSON_GetObjectItem(EV.e, "hote"); if (jstr(h, "nom", "")[0]) { snprintf(b, sizeof b, "%s t'attend à %s.", jstr(h, "nom", ""), evtCarteNom(jstr(h, "carte", ""))); dire(b); } sfx_succes(); sauvegarder();
}

/* ---------------------------------------------------------------- le dessin dans le monde */
/* devant l'échoppe il y a du monde : les personnages passent plus tôt au dessin simple (PERSO_PRES, jeux3d.h), pour tenir le budget d'une image */
static int evtFoule(void) { return evtOn() && EV.etal; }
static void evtDessiner3D(void) {
    if (!evtOn()) return;
    static Mesh cube; if (!cube.n) { Constr c = {0}; cBoite(&c, transfo(v3(0, 0, 0), v3(20, 30, 0), v3(.035f, .035f, .035f)), couleurHex("#ffffff"), 0); cube = envoyer(&c); }
    if (EV.etal && btqRole("evenement")) { const Mesh *m = recMesh("etal-fete"); V3 p = evtPos(EV.hx, EV.hz); p.x += .5f; if (m && boiteVisible(vadd(p, v3(-1.2f, 0, -1)), vadd(p, v3(1.2f, 2.4f, 1)))) dessinerM(m, m4trans(p)); }
    for (int i = 0; i < EV.np + EV.nc; i++) { int s = i >= EV.np; if (!s && EV.p[i].prise) continue;
        int x = s ? EV.c[i - EV.np].x : EV.p[i].x, z = s ? EV.c[i - EV.np].z : EV.p[i].z; V3 p = evtPos(x, z); float d = hypotf(p.x - M.x, p.z - M.z); if (d > 26 || !boiteVisible(vadd(p, v3(-.4f, 0, -.4f)), vadd(p, v3(.4f, .9f, .4f)))) continue;
        const Mesh *m = recMesh(s ? "chasse-surprise" : EV.p[i].modele); if (!m) continue;
        float t = fmodf(TEMPS + (s ? x * .7f : EV.p[i].saut), 3), saut = t < .8f ? fabsf(sinf(t / .8f * 2 * PI)) * (d < 6 ? .16f : .09f) : 0, ec = t < .8f ? 1 + .1f * sinf(t / .8f * 4 * PI) : 1;     /* deux petits bonds, pour se faire remarquer */
        float a = (hachef(x, z, 91) - .5f) * 1.2f + sinf(TEMPS * 1.3f + x) * .12f; dessinerOmbre(vadd(p, v3(0, .01f, 0)), .17f);
        dessinerM(m, m4mul(m4trans(vadd(p, v3(0, saut, 0))), m4mul(m4rotY(a), m4echelle(v3(1.2f / ec, 1.2f * ec, 1.2f / ec)))));
        if ((s || EV.p[i].or) && d < 14) for (int k = 0; k < 3; k++) { float w = TEMPS * 2 + k * 2.1f; dessiner(&cube, m4mul(m4trans(vadd(p, v3(cosf(w) * .34f, .3f + .22f * sinf(w * 1.7f), sinf(w) * .34f))), m4rotY(w * 2)), 1, .92f, .55f, 1); } }
    for (int i = 0; i < 24; i++) if (EV.eclat[i].t > 0) { V3 c = EV.eclat[i].c; float k = fminf(1, EV.eclat[i].t * 3); dessiner(&cube, m4mul(m4trans(EV.eclat[i].p), m4mul(m4rotY(EV.eclat[i].t * 9 + i), m4echelle(v3(k, k, k)))), c.x, c.y, c.z, 1); }
}
static void evtDessiner2D(void) {
    if (!evtOn()) return;
    float x, y; int i = MN.page || M.nlignes || V.calin || V.choix ? -1 : evtDevant(); char b[90];
    if (i >= 100) { if (versEcran(vadd(evtPos(EV.c[i - 100].x, EV.c[i - 100].z), v3(0, .85f, 0)), &x, &y)) { snprintf(b, sizeof b, "La surprise de %s", EV.c[i - 100].nom); bulleTexte(x, y + sinf(TEMPS * 4) * 3 * ECH, b, 0xffe0ea, 0x6b2f45); } }
    else if (i >= 0 && versEcran(vadd(evtPos(EV.p[i].x, EV.p[i].z), v3(0, .8f, 0)), &x, &y)) bulleTexte(x, y + sinf(TEMPS * 4) * 3 * ECH, "Ramasser", 0xfff0c8, 0x5a3a1c);
    if (EV.gainT > 0 && !MN.page && versEcran(vadd(EV.gainP, v3(0, (2.2f - EV.gainT) * .3f, 0)), &x, &y)) { float a = clampf(EV.gainT * 2, 0, 1), t = 34 * ECH, w = largeurTexte(EV.gain, t) + 60 * ECH;
        rectR(x - w / 2, y - 28 * ECH, w, 54 * ECH, 26 * ECH, C4(0xfff6e6, .95f * a)); iconeObjet(evtMonnaie(), x - w / 2 + 30 * ECH, y - ECH, 44 * ECH, a); texte(EV.gain, x - w / 2 + 52 * ECH, y - 18 * ECH, t, C4(0x5a3a1c, a)); }
    if (EV.bandeau > 0 && !MN.page && !M.nlignes && !photoActif() && feteBandeauT <= 0) { int n = evtReste(); float a = clampf(EV.bandeau, 0, 1); if (n) snprintf(b, sizeof b, "À trouver ici : %d %s", n, n > 1 ? evtS("des", "trouvailles") : evtS("une", "") + (!strncmp(evtS("une", ""), "une ", 4) ? 4 : !strncmp(evtS("une", ""), "un ", 3) ? 3 : 0)); else snprintf(b, sizeof b, "Tout est trouvé ici, bravo !");
        float t = 22 * ECH, w = largeurTexte(b, t) + 78 * ECH, X = ECR_L / 2 - w / 2, Y = (feteIci >= 0 ? 186 : 142) * ECH; rectR(X, Y, w, 44 * ECH, 22 * ECH, C4(0xfff6e6, .94f * a)); iconeObjet(evtMonnaie(), X + 28 * ECH, Y + 22 * ECH, 40 * ECH, a); texte(b, X + 54 * ECH, Y + 9 * ECH, t, C4(0x5a3a1c, a)); }
}

/* ---------------------------------------------------------------- la page du menu (PG_EVENEMENT) : quatre onglets */
static cJSON *evtListe(const char *cle) { return cJSON_GetObjectItem(EV.e, cle); }
static int evtTenue(cJSON *l) { const char *t = jstr(l, "tenue", ""); return t[0] ? apTenueTrouver(t) : -1; }
static const char *evtLotNom(cJSON *l) { int t = evtTenue(l); return jstr(l, "tenue", "")[0] ? t >= 0 ? APP[t].nom : "Une tenue" : objetNom(jstr(l, "objet", "")); }
static void evtLotTexte(cJSON *l, char *b, size_t n) { int q = (int)jnum(l, "nombre", 1); if (q > 1 && !jstr(l, "tenue", "")[0]) snprintf(b, n, "%d x %s", q, evtLotNom(l)); else snprintf(b, n, "%s", evtLotNom(l)); }
/* donner un lot ; 0 : on l'a déjà (une tenue) */
static int evtLotDonner(cJSON *l) {
    const char *t = jstr(l, "tenue", ""), *o = jstr(l, "objet", "");
    if (t[0]) { int i = apTenueTrouver(t); if (i < 0 || apLibre(i)) return 0; apTenueDonner(t); return 1; }
    if (!objetDe(o)) return 0; int q = (int)jnum(l, "nombre", 1); sacAjouter(o, q < 1 ? 1 : q); return 1;
}
static void evtAmisLire(void) {
    EV.amisLu = 1; EV.nami = 0; EV.paniers = EV.caches = 0; if (!EN_LIGNE) return;
    cJSON *c = cJSON_CreateObject(), *r, *o; cJSON_AddStringToObject(c, "cle", EV.cle); r = quartierAppel("evt_amis", c); if (!r) { EV.amisLu = -1; return; }
    EV.paniers = (int)jnum(r, "paniers", 0); EV.caches = (int)jnum(r, "caches", 0);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(r, "amis")) if (EV.nami < 40) { int k = EV.nami++; snprintf(EV.ami[k].id, 12, "%s", jstr(o, "id", "")); snprintf(EV.ami[k].nom, 20, "%s", jstr(o, "nom", "?")); EV.ami[k].enligne = (int)jnum(o, "enligne", 0); EV.ami[k].fait = (int)jnum(o, "fait", 0); EV.ami[k].n = (int)jnum(o, "n", 0); }
    cJSON_Delete(r);
}
static int evtLignes(void) {
    if (!evtOn()) return 0;
    switch (EV.onglet) { case EO_CHASSE: return evtNbPaliers(); case EO_VILLAGE: return cJSON_GetArraySize(evtListe("village")); case EO_ECHOPPE: return cJSON_GetArraySize(evtListe("echoppe")); default: return EN_LIGNE ? 1 + EV.nami : 0; }
}
/* le nom du bouton A sur la ligne choisie (tactile.h) ; NULL : rien à faire */
static const char *evtBouton(void) {
    int s = MN.sel; if (s >= evtLignes()) return NULL;
    if (EV.onglet == EO_CHASSE) return P.evt.pal >> s & 1 || evtTotal() < evtPalierN(s) ? NULL : "Prendre";
    if (EV.onglet == EO_ECHOPPE) { int t = evtTenue(cJSON_GetArrayItem(evtListe("echoppe"), s)); return t >= 0 && apLibre(t) ? NULL : "Échanger"; }
    if (EV.onglet == EO_AMIS) return !s ? EV.caches && !C.interieur ? "Cacher ici" : NULL : EV.ami[s - 1].fait || !EV.paniers ? NULL : "Offrir";
    return NULL;
}
#define EVT_MSG(...) (snprintf(MN.msg, sizeof MN.msg, __VA_ARGS__), MN.msgT = 3)
static void evtPalierPrendre(int s) {
    cJSON *l = cJSON_GetArrayItem(evtListe("paliers"), s); char b[80]; if (!l || P.evt.pal >> s & 1) return;
    if (evtTotal() < evtPalierN(s)) { EVT_MSG("Encore %d à trouver.", evtPalierN(s) - evtTotal()); return; }
    P.evt.pal |= 1 << s; evtLotTexte(l, b, sizeof b);
    if (!evtLotDonner(l)) { sacAjouter(evtMonnaie(), 10); EVT_MSG("Tu l'as déjà : voici 10 x %s à la place !", objetNom(evtMonnaie())); } else EVT_MSG("Bravo ! Tu reçois : %s.", b);
    sfx_succes(); sauvegarder();
}
static void evtEchanger(int s) {
    cJSON *l = cJSON_GetArrayItem(evtListe("echoppe"), s); int prix = (int)jnum(l, "prix", 10), a = sacCompte(evtMonnaie()); char b[80]; if (!l) return;
    if (a < prix) { EVT_MSG("Il t'en manque %d.", prix - a); sfx_miss(); return; }
    if (!evtLotDonner(l)) { EVT_MSG("Tu l'as déjà !"); sfx_miss(); return; }
    sacAjouter(evtMonnaie(), -prix); evtLotTexte(l, b, sizeof b); EVT_MSG("%s, c'est à toi !", b); sfx_achat(); sauvegarder();
}
static void evtCacher(void) {
    int prix = evtAmisN("cachettePrix", 1), a = sacCompte(evtMonnaie()), x = (int)floorf(M.x), z = (int)floorf(M.z);
    if (C.interieur) { EVT_MSG("Va dehors pour cacher une surprise."); return; }
    if (a < prix) { EVT_MSG("Il te faut %d x %s.", prix, objetNom(evtMonnaie())); sfx_miss(); return; }
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "cle", EV.cle); cJSON_AddStringToObject(c, "carte", C.id); cJSON_AddNumberToObject(c, "x", x); cJSON_AddNumberToObject(c, "z", z);
    cJSON *r = quartierAppel("evt_cacher", c); if (!r) { EVT_MSG("Le NAS ne répond pas."); return; }
    if (!cJSON_GetObjectItem(r, "ok")) { EVT_MSG("%s", jstr(r, "erreur", "Impossible ici.")); sfx_miss(); cJSON_Delete(r); return; }
    sacAjouter(evtMonnaie(), -prix); EV.caches = (int)jnum(r, "reste", 0); cJSON_Delete(r); compter("evenement-cacher", 1); EVT_MSG("Chut ! Ta surprise est cachée juste là, à tes pieds."); sfx_grass(); sauvegarder();
}
static void evtOffrir(int i) {
    int prix = evtAmisN("panierPrix", 5), a = sacCompte(evtMonnaie()); if (i < 0 || i >= EV.nami) return;
    if (EV.ami[i].fait) { EVT_MSG("%s a déjà reçu ton panier aujourd'hui.", EV.ami[i].nom); return; }
    if (a < prix) { EVT_MSG("Un panier demande %d x %s.", prix, objetNom(evtMonnaie())); sfx_miss(); return; }
    cJSON *c = cJSON_CreateObject(); cJSON_AddStringToObject(c, "cle", EV.cle); cJSON_AddStringToObject(c, "pour", EV.ami[i].id); cJSON *r = quartierAppel("evt_panier", c); if (!r) { EVT_MSG("Le NAS ne répond pas."); return; }
    if (!cJSON_GetObjectItem(r, "ok")) { EVT_MSG("%s", jstr(r, "erreur", "Impossible.")); sfx_miss(); cJSON_Delete(r); return; }
    int merci = (int)jnum(r, "merci", 0); sacAjouter(evtMonnaie(), merci - prix); EV.ami[i].fait = 1; EV.paniers = (int)jnum(r, "reste", 0); cJSON_Delete(r); compter("evenement-panier", 1); compter("cadeau-ami", 1);
    EVT_MSG("Panier envoyé à %s !", EV.ami[i].nom); sfx_achat(); sauvegarder();
}
static void evtPageMaj(int retour) {
    EV.tourne += 1 / 30.f; if (retour || !evtOn()) { MN.page = PG_AUCUNE; persoLiberer(&EV.pm); EV.essai = -1; menuRevenir(MN_EVENEMENT); return; }
    if (IN.lb || IN.rb || IN.gauche || IN.droite) { EV.onglet = (EV.onglet + (IN.lb || IN.gauche ? EO_N - 1 : 1)) % EO_N; MN.sel = MN.premier = 0; sfx_move(); }
    if (EV.onglet == EO_AMIS && !EV.amisLu) evtAmisLire();
    if (!IN.a || MN.sel >= evtLignes()) return;
    if (EV.onglet == EO_CHASSE) evtPalierPrendre(MN.sel); else if (EV.onglet == EO_ECHOPPE) evtEchanger(MN.sel); else if (EV.onglet == EO_AMIS) { if (MN.sel) evtOffrir(MN.sel - 1); else evtCacher(); }
}
/* le lot en 3D dans le haut du panneau : un meuble qui tourne, le héros qui essaie la tenue, sinon l'icône de l'objet ; le bas de l'image */
static float evtLotApercu(cJSON *l) {
    e2Toile(); float x = PAN_X + 16, y = PAN_Y + 14, w = W - PAN_X - 72, h = 250; int t = evtTenue(l); const char *o = jstr(l, "objet", "");
    if (t >= 0) { if (EV.essai != t) { Look lk = P.look; int p = APP[t].partie; snprintf(lk.piece[p], sizeof lk.piece[p], "%s", APP[t].id); lk.coul[p] = 0; persoLiberer(&EV.pm); persoConstruire(&lk, &EV.pm); EV.essai = t; }
        int tete = APP[t].partie == AP_CHAPEAU; if (apercuDebut(x, y, w, h, v3(0, tete ? 1.4f : 1, tete ? 1.75f : 2.6f), v3(0, tete ? 1.2f : .72f, 0))) { dessinerOmbre(v3(0, 0, 0), .35f); dessinerPersoM(&EV.pm, v3(0, 0, 0), sinf(EV.tourne * .8f) * .8f, 0, TEMPS); apercuFin(); } }
    else if (!strncmp(o, "meuble-", 7)) { char so[28]; int st; meubleSorte(o, so, sizeof so, &st); if (apercuDebut(x, y, w, h, v3(0, 1.35f, 2.4f), v3(0, .56f, 0))) { dessinerOmbre(v3(0, 0, 0), .5f); meublePoser(so, m4rotY(EV.tourne * .7f), 1, -1); apercuFin(); } }
    else { fillCircle(x + w / 2, y + h / 2, 104, WITHA(SUN, .35f)); objIco(o, x + w / 2, y + h / 2 + 4 * sinf(gTime * 2), 170, 1); }
    e2Toile(); return y + h + 8;
}
static void evtJauge(float x, float y, float w, int n, int sur, Col c) { char b[40]; barreUI(x, y, w, 24, sur ? clampf((float)n / sur, 0, 1) : 1, c); snprintf(b, sizeof b, "%d / %d", n, sur); text(b, x + w, y + 42, 19, DOUX2, 2, 0, INK); }
static void evtPageDessiner(void) {
    char b[260], d[60]; int n = evtLignes(), s = MN.sel; snprintf(b, sizeof b, "%s : %s (%d/%d)", evtS("nom", "Événement"), EO_NOMS[EV.onglet], EV.onglet + 1, EO_N); cadre(b); if (!evtOn()) return;
    float px = PAN_X + 28, pw = W - PAN_X - 40 - 56, ty; const char *mo = evtMonnaie(); Col coul = HEX(evtCouleur());
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k; d[0] = 0;
        if (EV.onglet == EO_CHASSE) { cJSON *l = cJSON_GetArrayItem(evtListe("paliers"), i); evtLotTexte(l, b, sizeof b); ligneIco(jstr(l, "tenue", "")[0] ? "ui:apparence" : jstr(l, "objet", "")); snprintf(d, sizeof d, P.evt.pal >> i & 1 ? "reçu" : evtTotal() >= evtPalierN(i) ? "à prendre !" : "%d trouvés", evtPalierN(i)); }
        else if (EV.onglet == EO_VILLAGE) { cJSON *l = cJSON_GetArrayItem(evtListe("village"), i); int q = (int)jnum(l, "n", 0); snprintf(b, sizeof b, "%d %s", q, evtS("des", "trouvailles")); ligneIco(EV.commun >= q ? "ui:coupe" : mo); snprintf(d, sizeof d, "%s", EV.commun >= q ? "réussi !" : ""); }
        else if (EV.onglet == EO_ECHOPPE) { cJSON *l = cJSON_GetArrayItem(evtListe("echoppe"), i); int t = evtTenue(l); evtLotTexte(l, b, sizeof b); ligneIco(jstr(l, "tenue", "")[0] ? "ui:apparence" : jstr(l, "objet", "")); if (t >= 0 && apLibre(t)) snprintf(d, sizeof d, "à toi"); else snprintf(d, sizeof d, "%d", (int)jnum(l, "prix", 10)); }
        else if (!i) { snprintf(b, sizeof b, "Cacher une surprise ici"); snprintf(d, sizeof d, "%d aujourd'hui", EV.caches); ligneIco(mo); }
        else { snprintf(b, sizeof b, "Un panier pour %s", EV.ami[i - 1].nom); snprintf(d, sizeof d, "%s", EV.ami[i - 1].fait ? "offert" : EV.ami[i - 1].enligne ? "en ligne" : ""); ligneIco("ui:cadeau"); }
        ligneListe(k, i == s, b, d); }
    defilement(n); e2Toile(); const char *ai = "L / R : onglets    B : retour";
    if (EV.onglet == EO_CHASSE || EV.onglet == EO_ECHOPPE) { cJSON *l = cJSON_GetArrayItem(evtListe(EV.onglet == EO_CHASSE ? "paliers" : "echoppe"), s); if (!l) { aide(ai); return; }
        ty = evtLotApercu(l); evtLotTexte(l, b, sizeof b); text(b, px, ty + 14, 26, INK, 0, 0, INK); int t = evtTenue(l), pris = t >= 0 && apLibre(t); int nl = wrapText(t >= 0 ? "Une tenue de fête pour Mon apparence. On ne la trouve qu'ici !" : jstr(objetDe(jstr(l, "objet", "")), "description", ""), px, ty + 46, pw, 18, DOUX, 25, -1, 1);
        float y = ty + 58 + nl * 25;
        if (EV.onglet == EO_CHASSE) { int tot = evtTotal(), q = evtPalierN(s); evtJauge(px, y, pw, tot < q ? tot : q, q, coul); snprintf(b, sizeof b, P.evt.part ? "Trouvés : %d, dont %d par tes amis" : "Trouvés : %d", tot, P.evt.part); text(b, px, y + 42, 19, DOUX2, 0, 0, INK); if (evtBouton()) ai = "A : prendre    L / R : onglets    B : retour"; }
        else { int a = sacCompte(mo), q = (int)jnum(l, "prix", 10); objIco(mo, px + 22, y + 16, 46, 1); snprintf(b, sizeof b, pris ? "Déjà à toi" : "Prix : %d    Tu en as %d", q, a); text(b, px + 54, y + 16, 22, pris || a >= q ? HEX(0x2f7d41) : HEX(0xc0392b), 0, 0, INK); if (evtBouton()) ai = "A : échanger    L / R : onglets    B : retour"; } }
    else if (EV.onglet == EO_VILLAGE) { cJSON *l = cJSON_GetArrayItem(evtListe("village"), s), *o; int q = (int)jnum(l, "n", 0);
        if (!EN_LIGNE) { uiNom("joueurs", px + pw / 2, PAN_Y + 120, 130); wrapText("Joue en ligne (écran titre) pour chercher avec toute la famille : ce que chacun trouve s'ajoute, et tout le monde gagne la récompense.", px, PAN_Y + 220, pw, 21, DOUX, 29, -1, 1); aide(ai); return; }
        text("Tous ensemble", px, PAN_Y + 34, 26, INK, 0, 0, INK); snprintf(b, sizeof b, "%d", EV.commun); objIco(mo, px + pw / 2 - 60, PAN_Y + 96, 84, 1); text(b, px + pw / 2, PAN_Y + 96, 52, INK, 0, 0, INK);
        evtJauge(px, PAN_Y + 146, pw, EV.commun < q ? EV.commun : q, q, coul); float y = PAN_Y + 216; text("La récompense de chacun :", px, y, 19, DOUX2, 0, 0, INK); y += 34;
        cJSON_ArrayForEach(o, cJSON_GetObjectItem(l, "objets")) if (o->string) { objIco(o->string, px + 20, y, 40, 1); snprintf(b, sizeof b, "%d x %s", o->valueint, objetNom(o->string)); text(b, px + 48, y, 20, INK, 0, 0, INK); y += 40; }
        if (jnum(l, "argent", 0) > 0) { uiNom("piece", px + 20, y, 34); snprintf(b, sizeof b, "%d pièces", (int)jnum(l, "argent", 0)); text(b, px + 48, y, 20, INK, 0, 0, INK); y += 40; }
        y += 10; if (EV.ntop) { text("Les meilleurs paniers :", px, y, 19, DOUX2, 0, 0, INK); y += 32; for (int k = 0; k < EV.ntop && y < DH - 80; k++, y += 30) { snprintf(b, sizeof b, "%d. %s", k + 1, EV.top[k].nom); text(b, px + 8, y, 20, INK, 0, 0, INK); snprintf(b, sizeof b, "%d", EV.top[k].n); text(b, px + pw - 8, y, 20, INK, 2, 0, INK); } } }
    else {
        if (!EN_LIGNE) { uiNom("cadeau", px + pw / 2, PAN_Y + 120, 130); wrapText("Joue en ligne (écran titre) pour offrir des paniers à tes amis et leur cacher des surprises sur les cartes.", px, PAN_Y + 220, pw, 21, DOUX, 29, -1, 1); aide(ai); return; }
        if (EV.amisLu < 0) { wrapText("Le NAS ne répond pas. Reviens dans un instant.", px, PAN_Y + 60, pw, 21, DOUX, 29, -1, 1); aide(ai); return; }
        ty = fermeApercu(s ? "panier-de-paques" : "chasse-surprise", NULL, s ? .5f : .42f);
        if (!s) { text("Cacher une surprise", px, ty + 14, 26, INK, 0, 0, INK); snprintf(b, sizeof b, "Elle reste cachée là où tu es. Le premier ami qui la trouve gagne %d, et toi %d ! Il t'en reste %d à cacher aujourd'hui.", evtAmisN("cachetteGain", 3), evtAmisN("cachetteMerci", 2), EV.caches); }
        else { snprintf(b, sizeof b, "Un panier pour %s", EV.ami[s - 1].nom); text(b, px, ty + 14, 26, INK, 0, 0, INK); snprintf(b, sizeof b, "Une surprise l'attendra dans son courrier, même sans jouer maintenant. Il te reste %d panier%s à offrir aujourd'hui.", EV.paniers, EV.paniers > 1 ? "s" : ""); }
        int nl = wrapText(b, px, ty + 48, pw, 19, DOUX, 26, -1, 1), prix = s ? evtAmisN("panierPrix", 5) : evtAmisN("cachettePrix", 1), a = sacCompte(mo); float y = ty + 74 + nl * 26;
        objIco(mo, px + 22, y, 46, 1); snprintf(b, sizeof b, "Prix : %d    Tu en as %d", prix, a); text(b, px + 54, y, 22, a >= prix ? HEX(0x2f7d41) : HEX(0xc0392b), 0, 0, INK); if (evtBouton()) ai = s ? "A : offrir    L / R : onglets    B : retour" : "A : cacher ici    L / R : onglets    B : retour"; }
    aide(ai);
}

/* ---------------------------------------------------------------- la sauvegarde (villageSauver, villageChargerPartie) */
static void evtSauver(cJSON *j) {
    if (!P.evt.cle[0]) return;
    cJSON *e = cJSON_AddObjectToObject(j, "evenement"), *a; cJSON_AddStringToObject(e, "cle", P.evt.cle); cJSON_AddNumberToObject(e, "n", P.evt.n); cJSON_AddNumberToObject(e, "part", P.evt.part); cJSON_AddNumberToObject(e, "pal", P.evt.pal);
    cJSON_AddNumberToObject(e, "mot", P.evt.mot); cJSON_AddNumberToObject(e, "jour", P.evt.jour); cJSON_AddNumberToObject(e, "donnes", P.evt.donnes); a = cJSON_AddArrayToObject(e, "pris"); for (int i = 0; i < P.evt.npris; i++) cJSON_AddItemToArray(a, cJSON_CreateNumber(P.evt.pris[i]));
}
static void evtChargerPartie(cJSON *j) {
    memset(&P.evt, 0, sizeof P.evt); cJSON *e = cJSON_GetObjectItem(j, "evenement"), *o; if (!e) return;
    snprintf(P.evt.cle, sizeof P.evt.cle, "%s", jstr(e, "cle", "")); P.evt.n = (int)jnum(e, "n", 0); P.evt.part = (int)jnum(e, "part", 0); P.evt.pal = (int)jnum(e, "pal", 0); P.evt.mot = (int)jnum(e, "mot", 0); P.evt.jour = (unsigned)jnum(e, "jour", 0); P.evt.donnes = (int)jnum(e, "donnes", 0);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(e, "pris")) if (P.evt.npris < MAX_EVT_PRIS && cJSON_IsNumber(o)) P.evt.pris[P.evt.npris++] = (unsigned)o->valuedouble;
}
