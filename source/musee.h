/* musee.h — le musée du village et le carnet nature (steve, 2026-12-23, idée 4) ; les espèces et la façon de les attraper : faune.h.
   - le bâtiment est ajouté à son village (« musee » de contenu/musee3d.json : carte, x, y ; museeAcces, appelé par carteCharger) ; les salles
     sont des cartes : musee (le hall), musee-aquarium, musee-serre ;
   - le conservateur (habitant de rôle « conservateur ») prête le filet, reçoit les espèces nouvelles et reprend les doubles ; « paliers » : ce
     qu'il offre quand la collection grandit (P.museePalier = le nombre de paliers déjà reçus) ;
   - les bassins et les jardins (habitants « musee » : HB_MUSEE, 3 cases sur 2) montrent vivantes les espèces offertes ;
   - PG_MUSEE : le carnet nature, poissons et insectes (L / R), « En ce moment » (Y). Inclus après boutiques.h. */
#pragma once

static cJSON *musJ(void) { fauneCharger(); return cJSON_GetObjectItem(FAU_J, "musee"); }
static int museeTotal(int *offertes) { int n = 0; fauneCharger(); for (int i = 0; i < NFAU; i++) n += fauneOfferte(i); if (offertes) *offertes = n; return NFAU; }

/* ---------------------------------------------------------------- le bâtiment dans son village */
static void museeAcces(const char *id, cJSON *j) {
    if (strcmp(id, "musee") && strcmp(id, jstr(musJ(), "carte", ""))) return;
    if (cJSON_IsFalse(cJSON_GetObjectItem(FAU_J, "actif"))) return;
    const char *ville = jstr(musJ(), "carte", "bourg-trefle"); int vx = (int)jnum(musJ(), "x", 8), vy = (int)jnum(musJ(), "y", 3), x, y; cJSON *p;
    if (!strcmp(id, "musee")) {            /* la porte du hall ramène là où est le bâtiment */
        char nom[96]; snprintf(nom, sizeof nom, "cartes/%s.json", ville); cJSON *v = lireJSON(nom); if (!v) return; clubCarte(ville, v);
        if (clubPlace(v, vx, vy, &x, &y)) cJSON_ArrayForEach(p, cJSON_GetObjectItem(j, "passages")) if (strncmp(jstr(p, "carte", ""), "musee", 5)) {
            cJSON_ReplaceItemInObject(p, "carte", cJSON_CreateString(ville)); cJSON_ReplaceItemInObject(p, "vx", cJSON_CreateNumber(x)); cJSON_ReplaceItemInObject(p, "vy", cJSON_CreateNumber(y + 3)); }
        cJSON_Delete(v); if (cJSON_GetObjectItem(musJ(), "nom")) cJSON_ReplaceItemInObject(j, "nom", cJSON_CreateString(jstr(musJ(), "nom", "Musée"))); return; }
    cJSON_ArrayForEach(p, cJSON_GetObjectItem(j, "passages")) if (!strcmp(jstr(p, "carte", ""), "musee")) return;       /* déjà posé dans l'atelier */
    if (!clubPlace(j, vx, vy, &x, &y)) return;
    cJSON *dec = clListe(j, "decor"); for (int k = cJSON_GetArraySize(dec) - 1; k >= 0; k--) { cJSON *o = cJSON_GetArrayItem(dec, k); int dx = (int)jnum(o, "x", -9) - x, dy = (int)jnum(o, "y", -9) - y; if ((abs(dx) < 2 && abs(dy) < 2) || (!dx && dy >= 2 && dy <= 3)) cJSON_DeleteItemFromArray(dec, k); }
    cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y + 2); if (cJSON_IsString(l) && (int)strlen(l->valuestring) > x) l->valuestring[x] = '=';
    cJSON *m = cJSON_CreateObject(); const char *bat = jstr(musJ(), "batiment", "musee"); cJSON_AddStringToObject(m, "type", decorJSON(bat) ? bat : "boutique"); cJSON_AddNumberToObject(m, "x", x); cJSON_AddNumberToObject(m, "y", y); cJSON_AddItemToArray(clListe(j, "maisons"), m);
    p = cJSON_CreateObject(); cJSON_AddNumberToObject(p, "x", x); cJSON_AddNumberToObject(p, "y", y + 2); cJSON_AddStringToObject(p, "carte", "musee"); cJSON_AddNumberToObject(p, "vx", 6); cJSON_AddNumberToObject(p, "vy", 7); cJSON_AddItemToArray(clListe(j, "passages"), p);
}

/* ---------------------------------------------------------------- les bassins et les jardins */
/* cette espèce vit-elle dans ce bassin (une rivière qui va aussi au lac : la rivière) ? */
static int museeVit(const char *role, const Faune *f) {
    if (f->poisson) { for (int k = 0; k < 3; k++) if (f->eaux >> k & 1) return !strcmp(role, EAU_ID[k]); return 0; }
    return !strcmp(role, "fleur") ? f->lieu == LI_FLEUR || f->lieu == LI_EAU : !strcmp(role, "arbre") ? f->lieu == LI_ARBRE || f->lieu == LI_VOLE : !strcmp(role, "sol") && f->lieu == LI_SOL;
}
static int museeDeau(const char *role) { for (int k = 0; k < 3; k++) if (!strcmp(role, EAU_ID[k])) return 1; return 0; }
static void museeCarte(void) {
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i];
        if (h->sorte == HB_VITRINE && !C.maison) { int x = (int)h->x, z = (int)h->z; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; C.haut[z][x] = 14; } }
        if (h->sorte == HB_MUSEE) for (int dz = -1; dz <= 0; dz++) for (int dx = -1; dx <= 1; dx++) { int x = (int)h->x + dx, z = (int)h->z + dz; if (x >= 0 && z >= 0 && x < C.L && z < C.H) { C.bloque[z][x] = 1; C.haut[z][x] = 16; } } }
}
static void museeOuvrir(int insectes);
static struct { int onglet, moment, n, l[MAX_FAUNE]; float t; int vu; } MUS = {.vu = -1};
static void museeBac(Habitant *h) {
    int n = 0, t = 0, k = -1; fauneCharger(); for (int i = 0; i < NFAU; i++) if (museeVit(h->role, &FAU[i])) { t++; if (fauneOfferte(i)) n++; if (k < 0) k = i; }
    char b[200]; M.nlignes = 0; M.ligne = 0; snprintf(b, sizeof b, "%s : %d espèce%s sur %d.", h->nom, n, n > 1 ? "s" : "", t); dire(b);
    if (!n) dire(museeDeau(h->role) ? "L'eau est claire, les algues dansent... Il ne manque que des poissons !" : "Tout est prêt pour accueillir de petits habitants !");
    else if (n >= t) dire("Tout le monde est là ! Quel spectacle !"); else dire("Le carnet nature (Menu, onglet Collection) dit quand trouver les autres.");
}
/* A devant un bassin, même sur ses côtés (il fait trois cases) */
static int museeInteragir(void) {
    if (!C.interieur) return 0;
    float x = M.x + sinf(M.angle) * .9f, z = M.z + cosf(M.angle) * .9f;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte == HB_MUSEE && fabsf(x - h->x) < 1.7f && z > h->z - 1.7f && z < h->z + .7f) { museeBac(h); return 1; } }
    return 0;
}
static void museeDessiner3D(void) {
    int un = 0; if (!C.interieur) return;
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_MUSEE) { Habitant *h = &C.pnj[i]; V3 c = v3(h->x, hauteurSol(h->x, h->z), h->z - .5f); char nom[40]; fauneCharger(); un = 1;
        if (!boiteVisible(vadd(c, v3(-1.6f, 0, -1.1f)), vadd(c, v3(1.6f, 2.3f, 1.1f)))) continue;
        snprintf(nom, sizeof nom, "musee-bac-%s", h->role); const Mesh *m = recMesh(nom); if (m) dessinerM(m, m4trans(c));
        int k = 0, sol = 0, br = 0; for (int e = 0; e < NFAU; e++) { Faune *f = &FAU[e]; if (!museeVit(h->role, f) || !fauneOfferte(e)) continue;
            const char *fa = FAM[f->fam].nom; float g = e * 1.7f, t = TEMPS + e * 13, s = fauneEchelle(e, (f->tmin + f->tmax) / 2) * (f->poisson ? .62f : .8f); V3 p, q; float cap; int vol = 1;
            #define ICI(v, a, b, tt) v3(sinf((tt) * (v) + g) * (a), 0, sinf((tt) * (v) * .71f + g * 1.9f) * (b))
            if (f->poisson ? !strcmp(fa, "crustace") || !strcmp(fa, "etoile") || !strcmp(fa, "plat") : f->lieu == LI_SOL) {      /* au fond, par terre : il se promène doucement */
                float v = !strcmp(fa, "etoile") ? .02f : f->poisson ? .12f : .1f; p = ICI(v, 1.05f, .6f, t); q = ICI(v, 1.05f, .6f, t + .1f); p.y = .37f + (sol++ % 2) * .004f; vol = 0; s = fminf(s, .62f); }
            else if (f->lieu == LI_ARBRE && !f->poisson) {      /* sur les deux troncs, par devant */
                float a = (br % 3 - 1) * .75f; p = v3((br & 1 ? .75f : -.75f) + sinf(a) * .2f, .62f + (br / 2 % 4) * .26f, -.25f + cosf(a) * .2f); br++;
                faAjouter(e, m4mul(m4trans(vadd(c, p)), m4mul(m4rotY(a + PI), m4mul(m4rotX(-PI / 2), m4echelle(v3(s * .8f, s * .8f, s * .8f))))), t, 0, 0); continue; }
            else { float v = f->poisson ? .32f + .05f * (e % 4) : .4f + .06f * (e % 3), a = f->poisson ? 1.12f - .22f * s : 1.1f, b = f->poisson ? .55f : .6f; p = ICI(v, a, b, t); q = ICI(v, a, b, t + .06f);
                p.y = f->poisson ? .56f + (k % 5) * .19f + sinf(t * .6f) * .05f : .95f + (k % 5) * .2f + sinf(t * 1.6f) * .09f; k++; }
            #undef ICI
            cap = atan2f(q.x - p.x, q.z - p.z);
            faAjouter(e, m4mul(m4trans(vadd(c, p)), m4mul(m4rotY(cap), m4echelle(v3(s, s, s)))), t * (f->poisson ? .8f : 1), vol, 0); } }
    if (!un) return;
    faVider(1);
    static Mesh eau; if (!eau.n) { Constr k = {0}; cBoite(&k, transfo(v3(0, .95f, 0), v3(0, 0, 0), v3(1.42f, .59f, .92f)), couleurHex("#ffffff"), .3f); eau = envoyer(&k); }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_MUSEE && museeDeau(C.pnj[i].role)) { Habitant *h = &C.pnj[i]; int me = !strcmp(h->role, "mer"), la = !strcmp(h->role, "lac");
        dessiner(&eau, m4trans(v3(h->x, hauteurSol(h->x, h->z), h->z - .5f)), me ? .45f : .6f, la ? .92f : .85f, la ? .86f : 1, .26f); }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}

/* ---------------------------------------------------------------- le conservateur */
static Habitant *musH;
static int museeDoubles(int *nb) {       /* ce que valent les espèces déjà offertes qu'on a encore dans le sac */
    int g = 0, n = 0; float k = (float)jnum(FAU_J, "vente", 100) / 100;
    for (int i = 0; i < NFAU; i++) if (fauneOfferte(i)) { int q = sacCompte(FAU[i].id); n += q; g += (int)(q * jnum(objetDe(FAU[i].id), "prix", 0) * k); }
    if (nb) *nb = n; return g;
}
static void musDire(const char *t) { char b[400]; snprintf(b, sizeof b, "%s : %s", musH ? musH->nom : jstr(musJ(), "conservateur", "Célestin"), t); dire(b); }
/* offrir tout ce qui est nouveau : un exemplaire de chaque ; renvoie combien */
static int museeOffrir(void) {
    int n = 0, der = -1, par = (int)jnum(FAU_J, "pieces", 20), gagne = 0, off; char b[340]; static const char *MOT[5] = {"Merveilleux", "Superbe", "Quelle élégance", "Extraordinaire", "Incroyable"};
    for (int i = 0; i < NFAU; i++) if (!fauneOfferte(i) && sacCompte(FAU[i].id) > 0) { int k = faunePart(FAU[i].id, 1); if (k < 0) break; sacAjouter(FAU[i].id, -1); P.faune[k].don = 1; if (P.faune[k].n < 1) P.faune[k].n = 1; n++; gagne += par * FAU[i].rarete; der = der < 0 || FAU[i].rarete > FAU[der].rarete ? i : der; }
    if (!n) return 0;
    P.argent += gagne; compter("offrir-musee", n); sfx_succes();
    if (n == 1) snprintf(b, sizeof b, "%s ! %s... Le musée ne l'avait pas encore.", MOT[FAU[der].rarete - 1], FAU[der].nom); else snprintf(b, sizeof b, "%s ! %d nouvelles espèces d'un coup, dont : %s !", MOT[FAU[der].rarete - 1], n, FAU[der].nom); musDire(b);
    museeTotal(&off); snprintf(b, sizeof b, "Le musée abrite maintenant %d espèce%s sur %d. Voici %d pièces pour ta peine.", off, off > 1 ? "s" : "", NFAU, gagne); musDire(b);
    cJSON *pa = cJSON_GetObjectItem(FAU_J, "paliers"), *o; int i = 0;                       /* la collection a grandi : un cadeau */
    cJSON_ArrayForEach(o, pa) { if (i++ < P.museePalier) continue; if (off < (int)jnum(o, "nombre", 999)) break; P.museePalier = i; int ar = (int)jnum(o, "argent", 0), q = (int)jnum(o, "quantite", 1); const char *ob = jstr(o, "objet", ""); P.argent += ar;
        size_t l = (size_t)snprintf(b, sizeof b, "%s Tu reçois ", jstr(o, "texte", "Bravo !")); if (ar) l += (size_t)snprintf(b + l, sizeof b - l, "%d pièces", ar); if (objetDe(ob) && q > 0) { sacAjouter(ob, q); l += (size_t)snprintf(b + l, sizeof b - l, "%s%d x %s", ar ? " et " : "", q, objetNom(ob)); } snprintf(b + l, sizeof b - l, " !"); musDire(b); }
    if (off >= NFAU) poserDrap("musee-complet");
    sauvegarder(); return n;
}
static void museeChoix(int r) {
    char b[300]; int n;
    if (r == 0) { if (!museeOffrir()) musDire("Hmm, je ne vois rien de nouveau dans ton sac. Pêche au bord de l'eau, cherche dans les fleurs, sur les arbres... et reviens me voir !"); else if (musH && musH->pm.c.n) persoGeste(&musH->pm, GE_APPLAUDIR, 0); }
    else if (r == 1) { int g = museeDoubles(&n); if (!n) { musDire("Tu n'as aucun double à me céder pour l'instant."); return; }
        for (int i = 0; i < NFAU; i++) if (fauneOfferte(i)) { int q = sacCompte(FAU[i].id); if (q) sacAjouter(FAU[i].id, -q); } P.argent += g; sfx_achat(); compter("vendre-faune", n); snprintf(b, sizeof b, "Je les confie à d'autres musées. Voici %d pièces !", g); musDire(b); sauvegarder(); }
    else if (r == 2) museeOuvrir(0);
}
static int museeParler(Habitant *h) {
    musH = h; fauneCharger(); char b[300], v[48]; int nv = 0, off, n;
    if (sacCompte(FA.objet) < 1 && objetDe(FA.objet)) {
        musDire("Bienvenue au musée du village ! Je rêve de le remplir de poissons et d'insectes de toutes les régions."); sacAjouter(FA.objet, 1); sfx_succes();
        musDire("Prends ce filet à insectes ! Approche-toi doucement, sans courir, puis donne un coup de filet (A)."); musDire("Pour les poissons, ta canne suffit : A au bord de l'eau. Chacun a ses mois, ses heures et sa météo : ton carnet nature les note. Reviens vite !"); compter("filet", 1); sauvegarder(); return 1; }
    for (int i = 0; i < NFAU; i++) nv += !fauneOfferte(i) && sacCompte(FAU[i].id) > 0;
    museeTotal(&off); int g = museeDoubles(&n); if (n) snprintf(v, sizeof v, "Vendre mes doubles (%d pièces)", g); else snprintf(v, sizeof v, "Vendre mes doubles");
    const char *L[4] = {"Offrir mes trouvailles", v, "Voir le carnet nature", "Au revoir"};
    if (nv) snprintf(b, sizeof b, "Oh ! Je vois %d espèce%s que le musée n'a pas encore ! Tu veux bien ?", nv, nv > 1 ? "s" : ""); else snprintf(b, sizeof b, "Le musée abrite %d espèce%s sur %d. Que puis-je faire pour toi ?", off, off > 1 ? "s" : "", NFAU);
    V.hab = h; vieQuestion(b, L, 4, museeChoix); return 1;
}

/* ---------------------------------------------------------------- le carnet nature (PG_MUSEE) */
static void museeListe(void) { fauneCharger(); MUS.n = 0; for (int i = 0; i < NFAU; i++) if (FAU[i].poisson == !MUS.onglet && (!MUS.moment || fauneMaintenant(&FAU[i]))) MUS.l[MUS.n++] = i; if (MN.sel >= MUS.n) MN.sel = MUS.n ? MUS.n - 1 : 0; }
static void museeOuvrir(int insectes) { MUS.onglet = insectes; MUS.moment = 0; MUS.vu = -1; pageOuvrir(PG_MUSEE); museeListe(); compter("ouvrir-carnet-nature", 1); }
static int museeLignes(void) { return MUS.n; }
static void museePageMaj(int retour) {
    if (retour) { pageOuvrir(PG_MENU); MN.sel = menuIdx(MN_NATURE); return; }
    if (IN.lb || IN.rb) { MUS.onglet = !MUS.onglet; MN.sel = MN.premier = 0; museeListe(); }
    if (IN.y) { MUS.moment = !MUS.moment; MN.sel = MN.premier = 0; museeListe(); }
}
/* où vit cette espèce : « rivière, lac », « sur les fleurs : village, forêt » */
static void fauneOu(const Faune *f, char *b, size_t n) {
    static const char *MN_F[NMILIEUX] = {"village", "forêt", "route", "grotte", "lac", "montagne", "plage", "ligue"}; size_t l = 0; b[0] = 0; int k0 = 1;
    if (f->poisson) { l = (size_t)snprintf(b, n, "Pêche : "); for (int k = 0; k < 3; k++) if (f->eaux >> k & 1 && l < n) { l += (size_t)snprintf(b + l, n - l, "%s%s", k0 ? "" : ", ", EAU_NOM[k]); k0 = 0; } return; }
    char m[40]; snprintf(m, sizeof m, "%s", LIEU_FNOM[f->lieu]); if (m[0] == 'a' || m[0] == 'p' || m[0] == 's' || m[0] == 'e') m[0] = (char)(m[0] - 32);
    l = (size_t)snprintf(b, n, "%s : ", m); for (int k = 0; k < NMILIEUX; k++) if (f->milieux >> k & 1 && l < n) { l += (size_t)snprintf(b + l, n - l, "%s%s", k0 ? "" : ", ", MN_F[k]); k0 = 0; }
}
static void museePageDessiner(void) {
    char b[300], t[60]; int m; dateJeu(&m, NULL, NULL); museeListe(); int off = 0, vus = 0, tot = 0; for (int i = 0; i < NFAU; i++) if (FAU[i].poisson == !MUS.onglet) { tot++; vus += fauneVue(i) > 0; off += fauneOfferte(i); }
    snprintf(b, sizeof b, "Carnet nature : %s", MUS.onglet ? "les insectes" : "les poissons"); cadre(b);
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < MUS.n; k++) { int i = MN.premier + k, e = MUS.l[i], v = fauneVue(e); ligneIco(v ? FAU[e].id : "ui:inconnu");
        ligneListe(k, i == MN.sel, v ? FAU[e].nom : "???", fauneOfferte(e) ? "au musée" : v ? (sacCompte(FAU[e].id) ? "à offrir" : "attrapé") : fauneMaintenant(&FAU[e]) ? "en ce moment" : ""); }
    defilement(MUS.n); e2Toile(); float px = PAN_X + 28, pw = W - PAN_X - 40 - 56, x = PAN_X + 16, y = PAN_Y + 14, w = W - PAN_X - 72;
    snprintf(b, sizeof b, "Attrapés : %d / %d     Au musée : %d / %d", vus, tot, off, tot);
    if (MN.sel >= MUS.n) { text(b, px, y + 20, 20, INK, 0, 0, INK); wrapText("Aucun en ce moment : le mois, l'heure et la météo changent tout. Reviens plus tard !", px, y + 60, pw, 21, DOUX, 28, -1, 1); aide("L / R : poissons, insectes    Y : tout voir    B : retour"); return; }
    int e = MUS.l[MN.sel], v = fauneVue(e), voir = v || !cJSON_IsFalse(cJSON_GetObjectItem(FAU_J, "indices")), k = faunePart(FAU[e].id, 0); Faune *f = &FAU[e];
    text(b, px + pw / 2, y + 12, 18, DOUX, 1, 0, INK); if (MUS.vu != e) { MUS.vu = e; MUS.t = TEMPS; }
    if (apercuDebut(x, y + 28, w, 214, v3(0, f->poisson ? .3f : .75f, f->poisson ? 1.15f : .95f), v3(0, f->poisson ? 0 : .05f, 0))) { float a = .9f + (TEMPS - MUS.t) * .6f, s = (f->poisson ? 1.15f : 1.45f) * (!strcmp(FAM[f->fam].nom, "voile") || !strcmp(FAM[f->fam].nom, "ballon") ? .85f : 1);
        faAjouter(e, m4mul(m4rotY(a), m4echelle(v3(s, s, s))), TEMPS * .8f, 1, 0); if (!v) { glUseProgram(P3); glUniform1f(U3.brut, 1); if (FA.lot.n) for (int i = 0; i < FA.lot.n; i++) { float *q = FA.lot.v + (size_t)i * VF; q[6] = .3f; q[7] = .22f; q[8] = .2f; } } faVider(1); if (!v) { glUseProgram(P3); glUniform1f(U3.brut, 0); } apercuFin(); }
    e2Toile(); y += 254; text(v ? f->nom : "Espèce inconnue", px, y + 6, 26, INK, 0, 0, INK);
    for (int q = 0; q < 5; q++) starShape(W - 84 - q * 26, y + 6, 11, 5 - q <= f->rarete ? SUN : RGBA(120, 90, 70, .18f)); y += 30;
    if (v) { char tb[24]; tailleTexte(k >= 0 ? P.faune[k].best : 0, tb, sizeof tb); snprintf(b, sizeof b, "%d attrapé%s     Record : %s", v, v > 1 ? "s" : "", tb); } else snprintf(b, sizeof b, "Pas encore attrapé");
    text(b, px, y + 8, 21, DOUX, 0, 0, INK); y += 32;
    if (voir) {       /* les mois, l'heure, la météo, l'endroit */
        static const char *IM[12] = {"J", "F", "M", "A", "M", "J", "J", "A", "S", "O", "N", "D"}; float c = pw / 12;
        for (int q = 0; q < 12; q++) { int ok = fauneMoisOk(f, q + 1); carteListe(px + q * c + 1, y, c - 3, 32, 9, 0, ok ? (q + 1 == m ? MINT : SHADE(MINT, .45f)) : CREAM); text(IM[q], px + q * c + c / 2 - 1, y + 16, 17, q + 1 == m ? INK : ok ? DOUX : DOUX2, 1, 0, INK); } y += 46;
        if (!f->nh) snprintf(t, sizeof t, "Toute la journée"); else { size_t l = 0; for (int q = 0; q < f->nh && l < sizeof t; q++) l += (size_t)snprintf(t + l, sizeof t - l, "%s%d h à %d h", q ? ", " : "De ", (int)f->h[q][0], (int)f->h[q][1]); }
        snprintf(b, sizeof b, "%s%s", t, !strcmp(f->meteo, "pluie") ? ", sous la pluie" : !strcmp(f->meteo, "neige") ? ", sous la neige" : !strcmp(f->meteo, "beau") ? ", par beau temps" : ""); text(b, px, y + 4, 21, fauneHeureOk(f, heureJeu()) && fauneMeteoOk(f) ? HEX(0x2f7d41) : INK, 0, 0, INK); y += 30;
        fauneOu(f, b, sizeof b); y += wrapText(b, px, y + 4, pw, 20, INK, 26, -1, 1) * 26 + 6; }
    if (v) wrapText(f->texte, px, y + 4, pw, 20, DOUX, 26, -1, 1); else wrapText("Il ne manque que toi pour le découvrir !", px, y + 4, pw, 20, DOUX, 26, -1, 1);
    aide(MUS.moment ? "L / R : poissons, insectes    Y : tout voir    B : retour" : "L / R : poissons, insectes    Y : en ce moment    B : retour");
}
