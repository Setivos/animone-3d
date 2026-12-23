/* duel3d.h — le Duel d'Animones en 3D (idées 7 et 8 choisies par steve, 2026-12-23), inclus après duel_ligue.h :
   - les réglages de contenu/duel3d.json (D3), lus par tout ce qui est propre à la 3D (duel_plus.h, duel_club.h) ;
   - les Animones posés se tiennent debout sur leur carte (d3Plateau, appelé par dJeuDraw) ;
   - la carte jouée : l'Animone en sort et montre son attaque (d3Entree) ; une attaque : les deux Animones face à face (d3Attaque).
     Une scène ne change rien au duel : les règles ont déjà joué, on montre le tapis d'avant (DS.avant) le temps de la scène.
   - les variantes rares des cartes : le cadre, le ruban, la teinte (dVarianteCadre) et le vrai modèle avec son accessoire.
   L'option du joueur : CARTES3D_OPT (menus.h : 2 tout, 1 seulement quand une carte est posée, 0 rien : le duel tout en images).
   Dort pendant les tests, sauf D3F. */
#pragma once

/* ---------------------------------------------------------------- les réglages : contenu/duel3d.json */
#define D3_DECKS 24
#define D3_PALIERS 12
#define D3_DEFIS 40
#define D3_CLUB 16
typedef struct { char id[24], nom[40], titre[40], texte[200], deck[700], tenue[400]; int niveau, type, pieces, champion; } MembreC;
static struct {
    int gen;
    int actif, debout; float taille, entree, attaque, sombre;
    int vaActif, vaChance, vaPremium; struct { Col c; int motif; } cadre[MAX_VARIANTES + 1];
    int boVictoire, boScene;
    int offerts, ndep; struct { char id[24], nom[40], texte[140], cartes[700]; int type, prix; } dep[D3_DECKS];
    int nal; struct { int n, pieces, boosters; } al[D3_PALIERS];
    int dfActif, dfNombre, ndf; struct { char id[24], texte[90], quoi[16]; int n, pieces, boosters; } df[D3_DEFIS];
    int clubActif, clubX, clubY, clubBattre, clubBoosters, nclub; char clubNom[40], clubCarte[48], clubBat[40], hote[40], hoteTexte[200], hoteTenue[400]; MembreC club[D3_CLUB];
    int classeActif, coupeActif, bourseActif;
} D3 = {.gen = -1};
static const char *D3_MOTIFS[] = {"fleur", "etoile", "flocon", "flamme", "feuille", "losange", "rond"};
static int d3Oui(cJSON *o, const char *cle) { return !cJSON_IsFalse(cJSON_GetObjectItem(o, cle)); }
static void d3Liste(cJSON *l, char *b, size_t n) { size_t k = 0; b[0] = 0; cJSON *c; cJSON_ArrayForEach(c, l) if (cJSON_IsString(c) && k + 40 < n) k += (size_t)snprintf(b + k, n - k, "%s%s", k ? "," : "", c->valuestring); }
static void d3Membre(cJSON *o, int champion) {
    if (D3.nclub >= D3_CLUB) return;
    MembreC *m = &D3.club[D3.nclub]; memset(m, 0, sizeof *m); snprintf(m->id, sizeof m->id, "%s", jstr(o, "id", "")); if (!m->id[0]) return;
    snprintf(m->nom, sizeof m->nom, "%s", jstr(o, "nom", "Membre du club")); snprintf(m->titre, sizeof m->titre, "%s", jstr(o, "titre", "")); snprintf(m->texte, sizeof m->texte, "%s", jstr(o, "texte", "Une petite partie ?"));
    snprintf(m->tenue, sizeof m->tenue, "%s", jstr(o, "tenue", "")); d3Liste(cJSON_GetObjectItem(o, "deck"), m->deck, sizeof m->deck);
    m->niveau = (int)clampf((float)jnum(o, "niveau", 2), 1, 5); m->type = typeIdx(jstr(o, "type", "")); m->pieces = (int)jnum(o, "pieces", 60); m->champion = champion; D3.nclub++;
}
static void duel3dCharger(void) {
    if (D3.gen == contenuGen) return;
    memset(&D3, 0, sizeof D3); D3.gen = contenuGen; variantesCharger();
    cJSON *j = lireJSON("duel3d.json"), *o, *s;
    s = cJSON_GetObjectItem(j, "cartes3d"); D3.actif = d3Oui(s, "actif"); D3.debout = d3Oui(s, "debout"); D3.taille = clampf((float)jnum(s, "taille", 100), 40, 200) / 100;
    D3.entree = clampf((float)jnum(s, "entree", 1.9), .6f, 6); D3.attaque = clampf((float)jnum(s, "attaque", 1.7), .6f, 6); D3.sombre = clampf((float)jnum(s, "sombre", 60), 0, 95) / 100;
    s = cJSON_GetObjectItem(j, "variantes"); D3.vaActif = d3Oui(s, "actif"); D3.vaChance = (int)jnum(s, "chance", 40); D3.vaPremium = (int)jnum(s, "premium", 12);
    for (int i = 0; i <= MAX_VARIANTES; i++) { D3.cadre[i].c = HEX(0xf2c14e); D3.cadre[i].motif = 1; }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(s, "cadres")) { int k = varianteIdx(jstr(o, "id", "")); if (!k) continue;
        D3.cadre[k].c = dCouleurHex(jstr(o, "couleur", ""), k); const char *m = jstr(o, "motif", ""); for (int q = 0; q < 7; q++) if (!strcmp(m, D3_MOTIFS[q])) D3.cadre[k].motif = q; }
    s = cJSON_GetObjectItem(j, "boosters"); D3.boVictoire = (int)jnum(s, "victoire", 10); D3.boScene = d3Oui(s, "scene");
    s = cJSON_GetObjectItem(j, "departs"); D3.offerts = (int)jnum(s, "offerts", 1);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(s, "decks")) if (D3.ndep < D3_DECKS && jstr(o, "id", "")[0]) { int k = D3.ndep++;
        snprintf(D3.dep[k].id, sizeof D3.dep[k].id, "%s", jstr(o, "id", "")); snprintf(D3.dep[k].nom, sizeof D3.dep[k].nom, "%s", jstr(o, "nom", D3.dep[k].id)); snprintf(D3.dep[k].texte, sizeof D3.dep[k].texte, "%s", jstr(o, "texte", ""));
        D3.dep[k].type = typeIdx(jstr(o, "type", "")); D3.dep[k].prix = (int)jnum(o, "prix", 900); d3Liste(cJSON_GetObjectItem(o, "cartes"), D3.dep[k].cartes, sizeof D3.dep[k].cartes); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(cJSON_GetObjectItem(j, "album"), "paliers")) if (D3.nal < D3_PALIERS && jnum(o, "cartes", 0) > 0) { int k = D3.nal++;
        D3.al[k].n = (int)jnum(o, "cartes", 0); D3.al[k].pieces = (int)jnum(o, "pieces", 0); D3.al[k].boosters = (int)jnum(o, "boosters", 0); }
    s = cJSON_GetObjectItem(j, "defis"); D3.dfActif = j && d3Oui(s, "actif"); D3.dfNombre = (int)clampf((float)jnum(s, "nombre", 3), 0, 6);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(s, "liste")) if (D3.ndf < D3_DEFIS && jstr(o, "quoi", "")[0]) { int k = D3.ndf++;
        snprintf(D3.df[k].id, sizeof D3.df[k].id, "%s", jstr(o, "id", "")); snprintf(D3.df[k].texte, sizeof D3.df[k].texte, "%s", jstr(o, "texte", "")); snprintf(D3.df[k].quoi, sizeof D3.df[k].quoi, "%s", jstr(o, "quoi", ""));
        D3.df[k].n = (int)jnum(o, "n", 1); if (D3.df[k].n < 1) D3.df[k].n = 1; D3.df[k].pieces = (int)jnum(o, "pieces", 0); D3.df[k].boosters = (int)jnum(o, "boosters", 0); }
    s = cJSON_GetObjectItem(j, "club"); D3.clubActif = cJSON_IsObject(s) && d3Oui(s, "actif"); snprintf(D3.clubNom, sizeof D3.clubNom, "%s", jstr(s, "nom", "Le Club des Cartes")); snprintf(D3.clubCarte, sizeof D3.clubCarte, "%s", jstr(s, "carte", "bourg-trefle"));
    snprintf(D3.clubBat, sizeof D3.clubBat, "%s", jstr(s, "batiment", "club-cartes")); D3.clubX = (int)jnum(s, "x", 15); D3.clubY = (int)jnum(s, "y", 17); D3.clubBattre = (int)jnum(s, "battre", 3); D3.clubBoosters = (int)jnum(s, "boosters", 2);
    o = cJSON_GetObjectItem(s, "hote"); snprintf(D3.hote, sizeof D3.hote, "%s", jstr(o, "nom", "Mirabelle")); snprintf(D3.hoteTexte, sizeof D3.hoteTexte, "%s", jstr(o, "texte", "Bienvenue au club !")); snprintf(D3.hoteTenue, sizeof D3.hoteTenue, "%s", jstr(o, "tenue", ""));
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(s, "membres")) d3Membre(o, 0);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(s, "champions")) d3Membre(o, 1);
    D3.classeActif = cJSON_IsObject(cJSON_GetObjectItem(j, "classe")) && d3Oui(cJSON_GetObjectItem(j, "classe"), "actif"); D3.coupeActif = cJSON_IsObject(cJSON_GetObjectItem(j, "coupe")) && d3Oui(cJSON_GetObjectItem(j, "coupe"), "actif");
    D3.bourseActif = cJSON_IsObject(cJSON_GetObjectItem(j, "bourse")) && d3Oui(cJSON_GetObjectItem(j, "bourse"), "actif");
    cJSON_Delete(j);
}

/* ---------------------------------------------------------------- les variantes rares d'une carte */
static int cdRang(const char *id) { for (int i = 0; i < P.ncartes; i++) if (!strcmp(P.cartes[i].id, id)) return i; return -1; }
static int cdVariantes(const char *id) { int i = cdRang(id); return i < 0 ? 0 : P.cartes[i].var; }           /* un bit par variante */
static int cdStyle(const char *id) { int i = cdRang(id); return i < 0 ? 0 : P.cartes[i].vc; }                /* celle que je montre (0 : la carte normale) */
static int cdAUneVariante(int v) { int n = 0; for (int i = 0; i < P.ncartes; i++) if (P.cartes[i].var >> (v - 1) & 1) n++; return n; }
static void cdVarianteDonner(const char *id, int v) { int i = cdRang(id); if (i < 0 || v <= 0 || v > VARI.n) return; P.cartes[i].var |= 1 << (v - 1); if (!P.cartes[i].vc) P.cartes[i].vc = v; }
static void cdVarianteOter(const char *id, int v) { int i = cdRang(id); if (i < 0 || v <= 0) return; P.cartes[i].var &= ~(1 << (v - 1)); if (P.cartes[i].vc == v) P.cartes[i].vc = 0; }
/* le tirage d'une carte de booster (à part de rand : varAlea) ; 0 presque toujours */
static int dVarianteTirer(int c, int premium) {
    duel3dCharger(); int ch = premium ? D3.vaPremium : D3.vaChance;
    if (!D3.vaActif || ch <= 0 || c < 0 || CD[c].sorte != CS_ANIMONE || varAlea(ch)) return 0;
    int t = 0; for (int i = 0; i < VARI.n; i++) t += VARI.v[i].poids; if (t <= 0) return 0;
    int r = varAlea(t); for (int i = 0; i < VARI.n; i++) if ((r -= VARI.v[i].poids) < 0) return i + 1;
    return 0;
}
static signed char dStyleAdv[MAXCD];       /* les variantes que montre l'autre joueur (reçues avec son deck) */
static int dStyleDe(int s, int c) { return c < 0 ? 0 : s ? dStyleAdv[c] : cdStyle(CD[c].id); }
static Col dVarTeinte(int v) { return v > 0 && v <= VARI.n ? SHADE(D3.cadre[v].c, .55f) : HEX(0xffffff); }
/* un petit motif du cadre */
static void dMotif(int m, float x, float y, float r, Col c) {
    switch (m) {
    case 0: for (int q = 0; q < 5; q++) fillCircle(x + cosf(q * TAU / 5) * r * .6f, y + sinf(q * TAU / 5) * r * .6f, r * .45f, c); fillCircle(x, y, r * .36f, HEX(0xfff3b0)); break;
    case 2: for (int q = 0; q < 6; q++) { float a = q * TAU / 6; for (int k = 1; k < 4; k++) fillCircle(x + cosf(a) * r * k / 3.2f, y + sinf(a) * r * k / 3.2f, r * .16f, c); } fillCircle(x, y, r * .2f, HEX(0xffffff)); break;
    case 3: fillCircle(x, y + r * .25f, r * .62f, c); fillCircle(x, y - r * .3f, r * .36f, c); fillCircle(x, y + r * .35f, r * .32f, HEX(0xfff3b0)); break;
    case 4: fillCircle(x - r * .25f, y + r * .2f, r * .5f, c); fillCircle(x + r * .25f, y - r * .2f, r * .5f, c); break;
    case 5: fillRRect(x - r * .5f, y - r * .5f, r, r, r * .15f, c); fillCircle(x, y, r * .25f, HEX(0xffffff)); break;
    case 6: fillCircle(x, y, r * .7f, c); fillCircle(x - r * .15f, y - r * .15f, r * .35f, HEX(0xffffff)); break;
    default: starShape(x, y, r, c);
    }
}
/* le cadre d'une variante : un liseré de sa couleur qui brille, ses motifs aux quatre coins, et son ruban */
static void dVarianteCadre(int v, float x, float y, float w, float h, float alpha) {
    const Variante *q = varianteDeNum(v); if (!q) return; duel3dCharger();
    Col c = D3.cadre[v].c; int m = D3.cadre[v].motif; float k = w / 150.f, ga = GA, p = .5f + .5f * sinf(gTime * 2.4f + x * .01f);
    GA = alpha * ga;
    strokeRRect(x - 2 * k, y - 2 * k, w + 4 * k, h + 4 * k, 12 * k, 5 * k, c); strokeRRect(x - 4.5f * k, y - 4.5f * k, w + 9 * k, h + 9 * k, 14 * k, 2 * k, WITHA(HEX(0xffffff), .35f + .5f * p));
    for (int i = 0; i < 4; i++) { float cx = i & 1 ? x + w : x, cy = i & 2 ? y + h : y; fillCircle(cx, cy, 12 * k, INK); fillCircle(cx, cy, 10.5f * k, HEX(0xfff6e4)); dMotif(m, cx, cy, 8.5f * k, SHADE(c, -.08f)); }
    if (w > 84) { float ts = 11.5f * k, tw = textW(q->nom, ts) + 18 * k; fillRRect(x + w / 2 - tw / 2 - 1.5f * k, y - 9.5f * k, tw + 3 * k, 19 * k, 9 * k, INK); fillRRect(x + w / 2 - tw / 2, y - 8 * k, tw, 16 * k, 8 * k, SHADE(c, .35f)); text(q->nom, x + w / 2, y, ts, INK, 1, 0, INK); }
    gflush(); GA = ga;
}
/* une carte de ma collection, comme je l'ai : brillante, avec sa variante */
static void dessinCarteMoi(int c, float x, float y, float w, float h, const PoseD *p, float alpha) {
    if (c < 0 || c >= ncd) return;
    dVarCarte = cdStyle(CD[c].id); dessinCarteEx(c, x, y, w, h, p, 0, alpha, cdBrillantes(CD[c].id) > 0); dVarCarte = 0;
}

/* ---------------------------------------------------------------- l'Animone d'une carte en 3D */
static int D3F = 0;                     /* les tests qui veulent la 3D */
static int d3Actif(void) { duel3dCharger(); return D3.actif && CARTES3D_OPT > 0 && (!AUTOTEST || D3F); }
/* le nombre de pixels d'un mètre à la distance d (l'angle de vue d'apercuDebut) */
#define D3_TAN .3057f
/* le grand tapis vu de face : 1 m = 100 points de la toile, le plan z = 0 est le tapis */
static int d3ScenePlate(void) { float d = DH / 200.f / D3_TAN; return apercuDebut(0, 0, W, DH, v3(0, 0, d), v3(0, 0, 0)); }
static V3 d3Point(float px, float py) { return v3((px - W / 2.f) / 100, (DH / 2.f - py) / 100, 0); }
static struct { int c; float t; Lecteur l; int etat; } D3P[2][D_PL];      /* les Animones debout : leur animation */
/* cet Animone est-il debout sur sa carte ? (alors l'image de la carte reste vide) */
static int d3Debout(int s, int i) {
    int c = DU.J[s].pl[i].c; if (c < 0 || !d3Actif() || !D3.debout || CD[c].esp < 0) return 0;
    return espece(CD[c].esp)->modele.mesh.n > 0;
}
static int d3SceneEntree(int s, int i);
static void d3Avancer(float dt) {
    for (int s = 0; s < 2; s++) for (int i = 0; i < D_PL; i++) { const PoseD *p = &DU.J[s].pl[i];
        if (p->c < 0 || CD[p->c].esp < 0) { D3P[s][i].c = -1; continue; }
        if (!d3Debout(s, i)) continue;
        const Modele *m = &espece(CD[p->c].esp)->modele;
        if (D3P[s][i].c != p->c || !D3P[s][i].l.t) { D3P[s][i].c = p->c; D3P[s][i].t = 0; D3P[s][i].l = lecteurNeuf(); lecteurJouer(&D3P[s][i].l, m, "attente"); D3P[s][i].l.t = .01f + i * .4f + s * .7f; }
        int etat = p->coup > .05f ? 1 : p->choc > .05f ? 2 : 0;
        if (etat && etat != D3P[s][i].etat) lecteurRelancer(&D3P[s][i].l, m, etat == 1 ? "attaque-physique" : "coup-recu");
        else if (!etat && strcmp(lecteurNom(&D3P[s][i].l, m), "attente") && lecteurFini(&D3P[s][i].l, m)) lecteurJouer(&D3P[s][i].l, m, "attente");
        D3P[s][i].etat = etat; D3P[s][i].t += dt; lecteurAvancer(&D3P[s][i].l, p->dort || p->bloque ? dt * .3f : dt); }
}
static void d3Plateau(void) {
    int n = 0; for (int s = 0; s < 2; s++) for (int i = 0; i < D_PL; i++) if (d3Debout(s, i) && !d3SceneEntree(s, i)) n++;
    if (!n || !d3ScenePlate()) return;
    for (int s = 0; s < 2; s++) for (int i = 0; i < D_PL; i++) { const PoseD *p = &DU.J[s].pl[i]; if (!d3Debout(s, i) || d3SceneEntree(s, i)) continue;
        Espece *e = espece(CD[p->c].esp); float k = 0.92f * D3.taille * clampf(e->echelle, .8f, 1.25f), a = clampf(D3P[s][i].t * 3, 0, 1); k *= .3f + .7f * a + .12f * sinf(a * PI);
        V3 o = d3Point(dLaneX(i) + p->choc * 6 * sinf(gTime * 70), dLaneY(s) + 116 + (s ? 1 : -1) * p->coup * 60);
        M4 base = m4mul(m4trans(vadd(o, v3(0, 0, .35f))), m4mul(m4rotX(.32f), m4rotY((s ? -.25f : .25f) + .12f * sinf(gTime * .9f + i))));
        float r = 1, g = 1, b = 1, al = 1; if (p->plonge) { r = .55f; g = .8f; b = 1.25f; al = .6f; } else if (p->dort || p->bloque) r = g = b = .7f; else if (p->brule > 0) { g = .82f; b = .72f; } else if (p->poison) { r = .9f; g = .75f; b = 1.05f; }
        dessinerOmbre(vadd(o, v3(0, .02f, .3f)), .42f * k);
        dessinerVariante(e, dStyleDe(s, p->c), m4mul(base, m4echelle(v3(k, k, k))), &D3P[s][i].l, 1, r, g, b, al); }
    apercuFin();
}

/* ---------------------------------------------------------------- les scènes : une carte jouée, une attaque */
enum { DS_RIEN, DS_ENTREE, DS_ATTAQUE };
static struct {
    int genre, s, i, c, c2, va, va2, att, geste, degats, pare, piege, seul; float t, dur, mult; char nom[40];
    Camp avant[2]; Lecteur l, l2; int recu, sonne;
} DS;
static int d3SceneEntree(int s, int i) { return DS.genre == DS_ENTREE && !DS.seul && DS.s == s && DS.i == i; }
/* l'attaque du jeu qui va avec celle de la carte : le même nom, sinon la plus belle de l'espèce du type de la carte, sinon une attaque de ce type */
static int d3Attaque3D(int c, int k) {
    const CarteD *d = &CD[c]; const char *nom = k >= 0 && k < d->natt ? d->att[k].nom : "";
    for (int a = 0; a < NATT; a++) if (nom[0] && !strcmp(ATT[a].nom, nom) && recettePour(a)) return a;
    const Espece *e = &ESP[d->esp]; int best = -1, bp = -1; const char *ty = d->type >= 0 ? TYPES[d->type].id : "";
    for (int q = 0; q < e->natt; q++) { int a = e->att[q].att; if (a < 0 || a >= NATT || strcmp(ATT[a].type, ty) || !recettePour(a) || ATT[a].puissance <= 0) continue;
        int v = k > 0 ? ATT[a].puissance : 200 - abs(ATT[a].puissance - 50); if (v > bp) { bp = v; best = a; } }
    if (best < 0) for (int a = 0; a < NATT && best < 0; a++) if (!strcmp(ATT[a].type, ty) && ATT[a].puissance > 0 && recettePour(a)) best = a;
    return best;
}
static int d3Commencer(int genre, int s, int i, int c, int k) {
    if (!d3Actif() || c < 0 || CD[c].esp < 0) return 0;
    Espece *e = espece(CD[c].esp); if (!e->modele.mesh.n) return 0;
    int att = d3Attaque3D(c, k); if (att < 0) return 0;
    memset(&DS, 0, sizeof DS); DS.genre = genre; DS.s = s; DS.i = i; DS.c = c; DS.c2 = -1; DS.att = att; DS.geste = gesteAttaque(att, e->squelette); DS.dur = genre == DS_ENTREE ? D3.entree : D3.attaque;
    DS.l = lecteurNeuf(); lecteurJouer(&DS.l, &e->modele, "attente"); snprintf(DS.nom, sizeof DS.nom, "%s", k >= 0 && k < CD[c].natt ? CD[c].att[k].nom : ""); DS.mult = 1;
    return 1;
}
/* duel.h : la carte c vient d'être posée */
static void d3Entree(int s, int i, int c) { if (d3Commencer(DS_ENTREE, s, i, c, 0)) { DS.va = dStyleDe(s, c); memcpy(DS.avant, DU.J, sizeof DS.avant); } }
/* une belle carte sort d'un booster (duel_plus.h) */
static void d3Vitrine(int c, int va) { if (d3Commencer(DS_ENTREE, 0, 0, c, CD[c].natt > 1 ? 1 : 0)) { DS.va = va; DS.seul = 1; DS.dur *= 1.15f; } }
/* duel.h : l'Animone (s, i) attaque (les dégâts ne sont pas encore faits) */
static void d3Attaque(int s, int i, int k, int n, float mult, int bloque, int piege) {
    int c = DU.J[s].pl[i].c; if (CARTES3D_OPT < 2 || !d3Commencer(DS_ATTAQUE, s, i, c, k)) return;
    memcpy(DS.avant, DU.J, sizeof DS.avant); DS.va = dStyleDe(s, c); DS.degats = n; DS.mult = mult; DS.pare = bloque; DS.piege = piege;
    if (dVisible(1 - s, i)) { DS.c2 = DU.J[1 - s].pl[i].c; DS.va2 = dStyleDe(1 - s, DS.c2); Espece *f = espece(CD[DS.c2].esp); DS.l2 = lecteurNeuf(); if (f->modele.mesh.n) lecteurJouer(&DS.l2, &f->modele, "attente"); }
}
/* où en est l'attaque de la scène (0 à 1) ; le coup porte à .5 */
static float d3U(void) { float u = DS.t / DS.dur; return DS.genre == DS_ENTREE ? (u - .3f) / .6f : (u - .06f) / .86f; }
/* avance la scène ; renvoie 1 tant qu'elle joue (le duel attend) */
static int d3Maj(float dt) {
    if (!DS.genre) return 0;
    Espece *e = espece(CD[DS.c].esp); DS.t += dt; float u = d3U();
    if (u > 0 && !DS.recu && !DS.sonne) { DS.sonne = 1; lecteurRelancer(&DS.l, &e->modele, GESTES3D[DS.geste].anim); if (DS.genre == DS_ENTREE) sfx_cri(e->id, CD[DS.c].type >= 0 ? TYPES[CD[DS.c].type].id : ""); }
    if (u >= .5f && !DS.recu) { DS.recu = 1; if (DS.c2 >= 0) { Espece *f = espece(CD[DS.c2].esp); if (f->modele.mesh.n && !DS.pare && DS.piege < 0) lecteurRelancer(&DS.l2, &f->modele, DS.mult > 1 ? "coup-fort" : "coup-recu"); } }
    /* le geste dure le temps de l'attaque ; ensuite il se remet au repos */
    if (u > 0 && u < 1) lecteurAvancer(&DS.l, dt * GESTES3D[DS.geste].duree / (DS.dur * (DS.genre == DS_ENTREE ? .6f : .86f)));
    else { if (u >= 1) lecteurJouer(&DS.l, &e->modele, "attente"); lecteurAvancer(&DS.l, dt); }
    lecteurAvancer(&DS.l2, dt);
    if (DS.t > .25f && (DIN.ok || DIN.tap || DIN.back)) DS.t = DS.dur;           /* passer la scène */
    if (DS.t >= DS.dur) DS.genre = DS_RIEN;
    return 1;
}
static void d3Fin(void) { DS.genre = DS_RIEN; for (int s = 0; s < 2; s++) for (int i = 0; i < D_PL; i++) D3P[s][i].c = -1; }
/* la scène, par-dessus le tapis assombri : l'attaquant de son côté (moi à gauche), sa cible en face */
static void d3SceneDessiner(void) {
    if (!DS.genre) return;
    float u = DS.t / DS.dur, voile = clampf(u * 9, 0, 1) * clampf((1 - u) * 9, 0, 1), cote = DS.s ? 1 : -1, ua = d3U(); const RecetteFx *re = recettePour(DS.att); char b[60];
    int t = CD[DS.c].type; Col tc = t >= 0 ? typeCol(t) : SUN; float bx = W / 2.f + cote * 268, large = 1.3f;
    fillRect(0, 0, W, DH, RGBA(24, 16, 44, D3.sombre * voile));
    /* un rond de lumière de la couleur de la carte, une bande douce derrière */
    GA = voile; gradRectV(0, 178, W, 180, WITHA(SHADE(tc, .25f), 0), WITHA(SHADE(tc, .25f), .38f)); gradRectV(0, 358, W, 200, WITHA(SHADE(tc, .25f), .38f), WITHA(SHADE(tc, .25f), 0));
    if (DS.genre == DS_ENTREE) {                         /* la carte arrive, puis s'ouvre : l'Animone en saute */
        float a = clampf(u / .16f, 0, 1), k = .5f + .5f * a + .12f * sinf(a * PI), pousse = clampf((u - .16f) / .1f, 0, 1), cw = 216 * k, ch = 270 * k;
        dVarCarte = DS.va; dSansImage = pousse > .3f; dessinCarteEx(DS.c, bx - cw / 2, 330 - ch / 2 + (1 - a) * 260, cw, ch, NULL, 0, voile, 0); dVarCarte = dSansImage = 0;
        if (pousse > 0 && u < .42f) { float e = clampf((u - .16f) / .24f, 0, 1); GA = voile * (1 - e); fillCircle(bx, 320, 60 + 230 * e, RGBA(255, 250, 220, .55f)); for (int q = 0; q < 10; q++) { float an = q * TAU / 10 + .3f; starShape(bx + cosf(an) * 250 * e, 320 + sinf(an) * 210 * e, 14, HEX(0xfff3b0)); } }
    } else if (DS.c2 < 0) { float h = ua > .5f ? 1 + .25f * sinf(clampf((ua - .5f) * 5, 0, 1) * PI) : 1; GA = voile; drawUI(UI_COEUR, W / 2.f - cote * 268, 392, 150 * h); }      /* rien en face : le coup va droit au joueur */
    GA = voile; gflush(); GA = 1;
    /* la 3D : 1 m = 206 points à la distance des Animones */
    V3 moi = v3(cote * large, 0, 0), lui = v3(-cote * large, 0, 0), oeil = v3(0, 1.35f, 5.7f), cible = v3(0, .62f, 0);
    if (ua > .48f && ua < .7f && DS.genre == DS_ATTAQUE && !DS.pare && DS.piege < 0) { float k = (.7f - ua) * (DS.mult > 1 ? .22f : .1f); oeil.x += sinf(DS.t * 90) * k; oeil.y += cosf(DS.t * 70) * k; }
    Espece *e = espece(CD[DS.c].esp); float al = voile;
    if (apercuDebut(0, 0, W, DH, oeil, cible)) {
        float saut = 0, gr = 1.12f * clampf(e->echelle, .8f, 1.25f) * D3.taille;
        if (DS.genre == DS_ENTREE) { float q = clampf((u - .17f) / .14f, 0, 1); gr *= q < 1 ? q * (1 + .35f * sinf(q * PI)) : 1; saut = sinf(q * PI) * .55f + .02f; }
        V3 p = ua > 0 && ua < 1 ? gesteChemin(DS.geste, ua, moi, lui) : moi; p.y += saut;
        float an = -cote * 1.05f; if (DS.genre == DS_ENTREE && (ua <= 0 || ua >= 1)) an *= .35f;
        if (gr > .02f) { dessinerOmbre(v3(p.x, 0, p.z), .5f * gr); dessinerVariante(e, DS.va, m4mul(m4trans(p), m4mul(m4rotY(an), m4echelle(v3(gr, gr, gr)))), &DS.l, 0, 1, 1, 1, al); }
        if (DS.c2 >= 0) { Espece *f = espece(CD[DS.c2].esp); float g2 = 1.12f * clampf(f->echelle, .8f, 1.25f) * D3.taille; V3 q = lui; int touche = ua > .5f && ua < .9f && !DS.pare && DS.piege < 0;
            if (touche) q.x += -cote * .14f * sinf((ua - .5f) / .4f * PI); float fl = touche && ((int)(ua * 30) & 1) ? 2.2f : 1;
            if (f->modele.mesh.n) { dessinerOmbre(v3(q.x, 0, q.z), .5f * g2); dessinerVariante(f, DS.va2, m4mul(m4trans(q), m4mul(m4rotY(cote * 1.05f), m4echelle(v3(g2, g2, g2)))), &DS.l2, 0, fl, fl, fl, al); } }
        if (re && ua > 0 && ua < 1) { V3 de = vadd(moi, v3(0, .6f, 0)), vers = vadd(lui, v3(0, .6f, 0)); attaqueDessiner(re, DS.geste, ua, de, re->sursoi ? de : vers); }
        apercuFin();
    }
    GA = voile;
    if (DS.genre == DS_ENTREE) { snprintf(b, sizeof b, "%s", CD[DS.c].nom); float ts = 44; text(b, W / 2.f, 128, ts, HEX(0xffffff), 1, 3, INK);
        const Variante *v = varianteDeNum(DS.va); if (v) { snprintf(b, sizeof b, "Variante %s", v->nom); pastille(b, W / 2.f, 172, 20, SHADE(D3.cadre[DS.va].c, .3f)); } else if (CD[DS.c].rarete == CR_LEGENDAIRE) pastille("Légendaire", W / 2.f, 172, 20, SUN); }
    else { text(DS.nom, W / 2.f, 140, 38, HEX(0xffffff), 1, 3, INK);
        if (ua > .5f) { float q = clampf((ua - .5f) * 6, 0, 1), y = 210 - 30 * q; float x = W / 2.f - cote * 268;
            if (DS.piege >= 0) text("Un piège !", x, y, 36, HEX(0xe0c0ff), 1, 3, INK); else if (DS.pare) text("Esquivé !", x, y, 36, HEX(0xbfe0ff), 1, 3, INK);
            else { snprintf(b, sizeof b, "-%d", DS.degats); text(b, x, y, 58 * (1 + .3f * (1 - q)), HEX(0xff8a7a), 1, 4, INK); if (DS.mult != 1) text(DS.mult > 1 ? "Super efficace !" : "Peu efficace...", x, y + 46, 22, DS.mult > 1 ? HEX(0xffc080) : HEX(0xd8d0e6), 1, 2, INK); } } }
    text(touchMode ? "Touche pour passer" : "A : passer", W - 30, DH - 26, 16, RGBA(255, 255, 255, .8f), 2, 1.2f, INK);
    gflush(); GA = 1;
}
/* pendant une attaque, le tapis reste comme avant le coup : dJeuDraw est dessiné entre ces deux appels */
static void d3TapisAvant(void) { if (DS.genre && !DS.seul) { static Camp q[2]; memcpy(q, DU.J, sizeof q); memcpy(DU.J, DS.avant, sizeof q); memcpy(DS.avant, q, sizeof q); } }
