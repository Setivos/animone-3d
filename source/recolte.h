/* recolte.h — la récolte sur les cartes (steve, 2026-12-23, idée 9) : des arbres à couper, des rochers à casser, des fleurs à cueillir, qui
   repoussent avec le temps. Les sortes sont dans contenu/craft3d.json (« recolte » : outil et niveau, milieux, combien par carte, heures pour
   repousser, ce que ça donne) ; leurs modèles dans decors3d.json (recolte-…, page d'admin → Modèles 3D → Décors).
   Les points d'une carte sont toujours aux mêmes endroits (tirés de son nom), au milieu de 3 x 3 cases libres : ils ne ferment jamais un
   passage. L'éditeur de cartes peut en poser d'autres (habitant « recolte » : "<sorte>", HB_RECOLTE).
   P.recolte : ce qui est coupé, et quand ça aura repoussé. Dort pendant les tests sauf RC.force. Inclus après vie.h. */
#pragma once

typedef struct { char id[16], nom[32], modele[40], reste[40], donne[100], chance[160], comp[20]; int outil, niveau, milieux, parCarte, saisons, xp, bloque; float heures; } RecSorte;
#define MAX_RSORTE 24
#define MAX_RPOINT 32
#define COUP_T .4f                 /* un coup d'outil (GST_FRAPPE) */
static RecSorte RSO[MAX_RSORTE]; static int NRSO = -1; static float RVITESSE = 1; static char RSAUF[400];
static struct {
    struct { int x, z, s; float choc, pousse; } p[MAX_RPOINT]; int n;
    int force, qui, coups, frappe; float t, tombe;          /* celui qu'on récolte, les coups qui restent, le temps du coup, la chute */
    struct { V3 p, v, c; float t; } eclat[32];
    char gain[120]; float gainT; V3 gainP;
} RCO = {.qui = -1};

static void recolteCharger(void) {
    if (NRSO >= 0) return;
    NRSO = 0; cJSON *r = craftJ("recolte"), *it; if (!r || cJSON_IsFalse(cJSON_GetObjectItem(r, "actif"))) return;
    RVITESSE = (float)jnum(r, "vitesse", 1); if (RVITESSE < .01f) RVITESSE = .01f;
    size_t l = 0; RSAUF[0] = 0; cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "sauf")) if (cJSON_IsString(it) && l + 50 < sizeof RSAUF) l += (size_t)snprintf(RSAUF + l, sizeof RSAUF - l, " %s ", it->valuestring);
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(r, "sortes")) if (NRSO < MAX_RSORTE) {
        RecSorte *s = &RSO[NRSO]; memset(s, 0, sizeof *s);
        snprintf(s->id, sizeof s->id, "%s", jstr(it, "id", "")); snprintf(s->nom, sizeof s->nom, "%s", jstr(it, "nom", s->id));
        snprintf(s->modele, sizeof s->modele, "%s", jstr(it, "modele", "")); snprintf(s->reste, sizeof s->reste, "%s", jstr(it, "reste", ""));
        snprintf(s->donne, sizeof s->donne, "%s", jstr(it, "donne", "")); snprintf(s->chance, sizeof s->chance, "%s", jstr(it, "chance", ""));
        snprintf(s->comp, sizeof s->comp, "%s", jstr(it, "competence", "exploration"));
        s->outil = outilIdx(jstr(it, "outil", "")); s->niveau = (int)jnum(it, "niveau", 1); s->milieux = milieuMasque(cJSON_GetObjectItem(it, "milieux"));
        s->parCarte = (int)clampf((float)jnum(it, "parCarte", 1), 0, 8); s->heures = (float)jnum(it, "heures", 4); s->saisons = saisonsMasque(cJSON_GetObjectItem(it, "saisons"));
        s->xp = (int)jnum(it, "xp", 3); s->bloque = cJSON_IsTrue(cJSON_GetObjectItem(it, "bloque"));
        if (s->id[0] && s->modele[0]) NRSO++; }
}
static int recSorte(const char *id) { for (int i = 0; i < NRSO; i++) if (!strcmp(RSO[i].id, id)) return i; return -1; }
/* le modèle d'un décor, fait une fois (refait si decors3d.json a été relu) */
static const Mesh *recMesh(const char *nom) {
    static struct { char nom[40]; Mesh m; } L[120]; static int n; static cJSON *vu;
    if (!nom[0] || !decorJSON(nom)) return NULL;
    if (vu != DECORS_J) { for (int i = 0; i < n; i++) liberer(&L[i].m); n = 0; vu = DECORS_J; }
    for (int i = 0; i < n; i++) if (!strcmp(L[i].nom, nom)) return &L[i].m;
    if (n >= 120) return NULL;
    Constr c = {0}; float da = DECOR_ANGLE; DECOR_ANGLE = 0; decorJSONDessiner(&c, nom, v3(0, 0, 0), -1, -1, 1); DECOR_ANGLE = da;
    snprintf(L[n].nom, sizeof L[n].nom, "%s", nom); L[n].m = envoyer(&c); return &L[n++].m;
}

/* ---------------------------------------------------------------- ce qui a été récolté (P.recolte) */
static void recCle(int i, char *k, size_t n) { snprintf(k, n, "%.30s:%d:%d", C.id, RCO.p[i].x, RCO.p[i].z); }
/* les secondes avant que ça repousse (0 : prêt) */
static double recAttend(int i) {
    char k[44]; recCle(i, k, sizeof k); double t = (double)time(NULL), max = RSO[RCO.p[i].s].heures * 3600.0 / RVITESSE;
    for (int j = 0; j < P.nrecolte; j++) if (!strcmp(P.recolte[j].ou, k)) { double r = P.recolte[j].t - t; return r <= 0 ? 0 : r > max ? max : r; }      /* (une horloge reculée n'allonge pas l'attente) */
    return 0;
}
static void recCouper(int i) {
    char k[44]; recCle(i, k, sizeof k); double t = (double)time(NULL); int n = 0;
    for (int j = 0; j < P.nrecolte; j++) if (P.recolte[j].t > t && strcmp(P.recolte[j].ou, k)) P.recolte[n++] = P.recolte[j];       /* ce qui a repoussé s'oublie */
    if (n >= MAX_RECOLTE) { memmove(&P.recolte[0], &P.recolte[1], sizeof P.recolte[0] * (MAX_RECOLTE - 1)); n--; }
    snprintf(P.recolte[n].ou, sizeof P.recolte[n].ou, "%s", k); P.recolte[n].t = t + RSO[RCO.p[i].s].heures * 3600.0 / RVITESSE; P.nrecolte = n + 1;
}

/* ---------------------------------------------------------------- les points de la carte (vieCarte) */
/* un point brillant du jour, le héros qui arrive : ce point-là attendra (les autres ne bougent pas : leur place est leur nom dans P.recolte) */
static int recGene(int x, int z) {
    for (int k = 0; k < NBRI; k++) if (abs(BRI[k].x - x) + abs(BRI[k].z - z) < 2) return 1;
    return fabsf(M.x - x - .5f) + fabsf(M.z - z - .5f) < 1.6f;
}
static int recCaseLibre(int x, int z) {
    if (x < 2 || z < 2 || x >= C.L - 2 || z >= C.H - 2) return 0;
    if (strchr("=~mwWliPpR#", C.sol[z][x])) return 0;                     /* pas au milieu d'un chemin, d'un pont, de la lave… */
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (C.bloque[z + dz][x + dx] || C.niv[z + dz][x + dx] != C.niv[z][x]) return 0;
    if (C.herbe[z][x]) return 0;
    for (int k = 0; k < C.npass; k++) if (abs(C.pass[k].x - x) + abs(C.pass[k].y - z) < 4) return 0;
    for (int k = 0; k < C.npnj; k++) if (abs((int)C.pnj[k].x0 - x) <= 2 && abs((int)C.pnj[k].z0 - z) <= 2) return 0;
    for (int k = 0; k < C.nencl; k++) if (x >= C.encl[k].x0 - 1 && x <= C.encl[k].x1 + 1 && z >= C.encl[k].y0 - 1 && z <= C.encl[k].y1 + 1) return 0;
    for (int k = 0; k < C.nparc; k++) if (abs(C.parc[k].x - x) + abs(C.parc[k].y - z) < 3) return 0;
    if (fabsf(C.departX - x - .5f) + fabsf(C.departZ - z - .5f) < 2) return 0;
    for (int k = 0; k < RCO.n; k++) if (abs(RCO.p[k].x - x) < 3 && abs(RCO.p[k].z - z) < 3) return 0;
    return 1;
}
static void recPoser(int x, int z, int s) {
    if (RCO.n >= MAX_RPOINT) return;
    RCO.p[RCO.n].x = x; RCO.p[RCO.n].z = z; RCO.p[RCO.n].s = s; RCO.p[RCO.n].choc = 0; RCO.p[RCO.n].pousse = 1; RCO.n++;
    if (RSO[s].bloque) C.bloque[z][x] = 1;
}
static void recolteCarte(void) {
    RCO.n = 0; RCO.qui = -1; RCO.gainT = 0; memset(RCO.eclat, 0, sizeof RCO.eclat); recolteCharger();
    for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_RECOLTE) { int s = recSorte(C.pnj[i].role); if (s >= 0) recPoser((int)C.pnj[i].x, (int)C.pnj[i].z, s); }
    if (AUTOTEST && !RCO.force) return;
    char c[48]; snprintf(c, sizeof c, " %.40s ", C.id); int mi = milieuIci(); if (mi < 0 || strstr(RSAUF, c)) return;
    int sa = saisonIdx(), pousse = 0; for (int i = 0; i < C.npnj; i++) pousse |= C.pnj[i].sorte == HB_ROCHER;      /* des rochers à pousser : rien qui bloque leur chemin */
    struct { int x, z, s; } gene[8]; int ng = 0;
    for (int s = 0; s < NRSO; s++) { if (pousse && RSO[s].bloque) continue;
        if (!(RSO[s].milieux >> mi & 1) || (RSO[s].saisons && !(RSO[s].saisons >> sa & 1))) continue;
        unsigned h = briHash(RSO[s].id, briHash(C.id, 7919u)); int mis = 0, voulu = RSO[s].parCarte + (C.L * C.H > 1600 && RSO[s].parCarte ? 1 : 0);
        for (int e = 0; e < 300 && mis < voulu; e++) {
            h = h * 1103515245u + 12345u; int x = 2 + (int)((h >> 8) % (unsigned)(C.L > 4 ? C.L - 4 : 1));
            h = h * 1103515245u + 12345u; int z = 2 + (int)((h >> 8) % (unsigned)(C.H > 4 ? C.H - 4 : 1));
            if (!recCaseLibre(x, z)) continue;
            mis++; recPoser(x, z, s); if (recGene(x, z) && ng < 8 && RCO.n) { gene[ng].x = x; gene[ng].z = z; gene[ng++].s = s; } } }
    for (int g = 0; g < ng; g++) for (int k = 0; k < RCO.n; k++) if (RCO.p[k].x == gene[g].x && RCO.p[k].z == gene[g].z) {
        if (RSO[gene[g].s].bloque) C.bloque[gene[g].z][gene[g].x] = 0;
        RCO.p[k] = RCO.p[--RCO.n]; break; }
}

/* ---------------------------------------------------------------- A devant : récolter */
static V3 recPos(int i) { float x = RCO.p[i].x + .5f, z = RCO.p[i].z + .5f; return v3(x, hauteurSol(x, z), z); }
static int recDevant(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle), best = 1.65f; int b = -1;
    if (M.monture || M.surf) return -1;
    for (int i = 0; i < RCO.n; i++) { float dx = RCO.p[i].x + .5f - M.x, dz = RCO.p[i].z + .5f - M.z, d = hypotf(dx, dz);
        if (d < best && (d < .5f || (dx * fx + dz * fz) / d > .3f) && recAttend(i) <= 0) { best = d; b = i; } }
    return b;
}
static void recEclats(V3 p, V3 c, int n) {
    for (int i = 0; i < 32 && n; i++) if (RCO.eclat[i].t <= 0) { float a = hasard() * 2 * PI, v = .6f + hasard(); n--;
        RCO.eclat[i].p = vadd(p, v3(0, .35f + hasard() * .4f, 0)); RCO.eclat[i].v = v3(cosf(a) * v, 1.2f + hasard() * 1.4f, sinf(a) * v); RCO.eclat[i].c = c; RCO.eclat[i].t = .8f; }
}
static V3 recCouleur(int s) { return couleurHex(RSO[s].outil == OU_HACHE ? "#c98f55" : RSO[s].outil == OU_PIOCHE ? "#b5aea2" : "#8fd05a"); }
static int recolteInteragir(void) {
    int i = recDevant(); if (i < 0) return 0;
    RecSorte *s = &RSO[RCO.p[i].s]; char b[200]; M.nlignes = 0; M.ligne = 0;
    if (s->outil >= 0) { int n = outilNiveau(OUTIL_ID[s->outil]);
        if (n < 1) { dire("Il faudrait une pioche pour casser ça. On en fabrique à l'établi avec du bois et des pierres, et les boutiques en vendent."); return 1; }
        if (n < s->niveau) { snprintf(b, sizeof b, "C'est trop dur pour ton outil. Il faudrait : %s. Améliore-le à l'établi !", outilNom(s->outil, s->niveau)); dire(b); return 1; } }
    M.angle = atan2f(RCO.p[i].x + .5f - M.x, RCO.p[i].z + .5f - M.z);
    RCO.qui = i; RCO.t = 0; RCO.tombe = 0; RCO.frappe = 0; RCO.coups = s->outil >= 0 ? (int)outilVal(OUTIL_ID[s->outil], "coups", 3) : 1; if (RCO.coups < 1) RCO.coups = 1;
    if (s->outil < 0) persoGeste(&JOUEUR, GST_RAMASSE, .8f);
    return 1;
}
static void recDonner(int i) {
    RecSorte *s = &RSO[RCO.p[i].s]; int bonus = s->outil >= 0 ? (int)outilVal(OUTIL_ID[s->outil], "bonus", 0) : 0; char l[160]; Lot lot[8]; int n = 0; memset(lot, 0, sizeof lot);
    snprintf(l, sizeof l, "%s", s->donne);
    for (char *t = strtok(l, ","); t; t = strtok(NULL, ",")) { while (*t == ' ') t++; char id[40]; int q = lireDon(t, id, sizeof id); if (objetDe(id)) { n = lotAjout(lot, n, 8, id, q + bonus); bonus = 0; } }
    snprintf(l, sizeof l, "%s", s->chance);
    for (char *t = strtok(l, ","); t; t = strtok(NULL, ",")) { while (*t == ' ') t++; char id[40]; int pc = lireDon(t, id, sizeof id); if (objetDe(id) && irand(1, 100) <= pc) n = lotAjout(lot, n, 8, id, 1); }
    int total = 0; for (int k = 0; k < n; k++) { sacAjouter(lot[k].id, lot[k].q); total += lot[k].q; }
    lotTexte(lot, n, RCO.gain, sizeof RCO.gain); RCO.gainT = 2.6f; RCO.gainP = vadd(recPos(i), v3(0, 1.1f, 0));
    recCouper(i); compGagner(s->comp, s->xp); compter("recolte-nature", 1); if (total) sfx_item();
}
/* chaque image ; 1 pendant qu'on frappe */
static int recolteMaj(float dt) {
    for (int i = 0; i < 32; i++) if (RCO.eclat[i].t > 0) { RCO.eclat[i].t -= dt; RCO.eclat[i].p = vadd(RCO.eclat[i].p, vmul(RCO.eclat[i].v, dt)); RCO.eclat[i].v.y -= 5 * dt; }
    if (RCO.gainT > 0) RCO.gainT -= dt;
    for (int i = 0; i < RCO.n; i++) { if (RCO.p[i].choc > 0) RCO.p[i].choc -= dt; RCO.p[i].pousse = fminf(1, RCO.p[i].pousse + dt * 1.5f); if (recAttend(i) > 0) RCO.p[i].pousse = 0; }
    int i = RCO.qui; if (i < 0 || i >= RCO.n) return 0;
    RecSorte *s = &RSO[RCO.p[i].s]; M.vitesse = 0; M.marche = 0; RCO.t += dt; V3 p = recPos(i);
    if (RCO.tombe > 0) { RCO.tombe += dt; if (RCO.tombe > .75f) { recEclats(p, couleurHex("#8fd05a"), 8); recDonner(i); RCO.qui = -1; } return 1; }
    if (s->outil < 0) { if (RCO.t > .45f) { recEclats(p, recCouleur(RCO.p[i].s), 5); recDonner(i); RCO.qui = -1; } return 1; }
    persoTenir(&JOUEUR, GST_FRAPPE);
    if (!RCO.frappe && RCO.t >= COUP_T * .5f) { RCO.frappe = 1; RCO.coups--; RCO.p[i].choc = .3f; recEclats(p, recCouleur(RCO.p[i].s), 5); sfx_hit(RCO.coups <= 0); }
    if (RCO.t < COUP_T) return 1;
    RCO.t -= COUP_T; RCO.frappe = 0;
    if (RCO.coups <= 0) { if (s->outil == OU_HACHE) RCO.tombe = .001f; else { recEclats(p, recCouleur(RCO.p[i].s), 12); recDonner(i); RCO.qui = -1; } }
    return 1;
}

/* ---------------------------------------------------------------- le dessin */
static void recolteDessiner3D(void) {
    static Mesh cube; if (!cube.n) { Constr c = {0}; cBoite(&c, transfo(v3(0, 0, 0), v3(20, 30, 0), v3(.035f, .035f, .035f)), couleurHex("#ffffff"), 0); cube = envoyer(&c); }
    for (int i = 0; i < RCO.n; i++) {
        RecSorte *s = &RSO[RCO.p[i].s]; V3 p = recPos(i); float d = hypotf(p.x - M.x, p.z - M.z);
        if (d > 34 || !boiteVisible(vadd(p, v3(-1.2f, 0, -1.2f)), vadd(p, v3(1.2f, 2.8f, 1.2f)))) continue;
        double at = recAttend(i); int coupe = at > 0; const Mesh *m = recMesh(coupe ? s->reste : s->modele);
        float a = hachef(RCO.p[i].x, RCO.p[i].z, 77) * 2 * PI, k = .92f + .16f * hachef(RCO.p[i].x, RCO.p[i].z, 78);
        if (coupe && at < s->heures * 3600 / RVITESSE * .35) { m = recMesh(s->modele); k *= .45f; }      /* bientôt repoussé : tout petit */
        else if (!coupe && RCO.p[i].pousse < 1) { float t = RCO.p[i].pousse; k *= .45f + .55f * t + .12f * sinf(t * PI); }
        if (!m) continue;
        M4 r = m4mul(m4rotY(a), m4echelle(v3(k, k, k)));
        if (RCO.p[i].choc > 0) r = m4mul(m4rotZ(sinf(RCO.p[i].choc * 45) * .06f * RCO.p[i].choc / .3f), r);
        if (RCO.qui == i && RCO.tombe > 0) { const Mesh *so = recMesh(s->reste); float t = clampf(RCO.tombe / .7f, 0, 1);          /* l'arbre tombe derrière, la souche reste */
            if (so) dessinerM(so, m4mul(m4trans(p), m4rotY(a)));
            r = m4mul(m4rotY(M.angle), m4mul(m4rotX(t * t * 1.5f), m4mul(m4rotY(-M.angle), r))); }
        dessinerM(m, m4mul(m4trans(p), r));
    }
    for (int i = 0; i < 32; i++) if (RCO.eclat[i].t > 0) { V3 c = RCO.eclat[i].c; dessiner(&cube, m4mul(m4trans(RCO.eclat[i].p), m4rotY(RCO.eclat[i].t * 9 + i)), c.x, c.y, c.z, 1); }
    if (RCO.qui >= 0 && RCO.qui < RCO.n && RCO.tombe <= 0) { int o = RSO[RCO.p[RCO.qui].s].outil;                          /* l'outil dans les mains du héros */
        const Mesh *m = o == OU_HACHE ? recMesh("outil-hache") : o == OU_PIOCHE ? recMesh("outil-pioche") : NULL;
        if (m) { float leve = .5f + .5f * cosf(RCO.t / COUP_T * 2 * PI), e = JOUEUR.e > 0 ? JOUEUR.e : 1; V3 q = JOUEUR.main[1]; int n = outilNiveau(OUTIL_ID[o]);
            static const float T[5][3] = {{1, 1, 1}, {1, 1, 1}, {1.12f, .86f, .7f}, {1.05f, 1.05f, 1.1f}, {1.25f, 1.12f, .6f}}; const float *c = T[n > 4 ? 4 : n];
            dessiner(m, m4mul(m4trans(q), m4mul(m4rotY(M.angle), m4mul(m4rotX(1.7f - 1.9f * leve), m4echelle(v3(e, e, e))))), c[0], c[1], c[2], 1); } }
}
static void recolteDessiner2D(void) {
    float x, y; int i = MN.page || RCO.qui >= 0 || M.nlignes || V.calin ? -1 : recDevant();
    if (i >= 0) { RecSorte *s = &RSO[RCO.p[i].s]; if (versEcran(vadd(recPos(i), v3(0, s->bloque ? 1.25f : .7f, 0)), &x, &y))
        bulleTexte(x, y + sinf(TEMPS * 4) * 3 * ECH, s->outil == OU_HACHE ? "Couper" : s->outil == OU_PIOCHE ? "Casser" : !strncmp(s->id, "caill", 5) || !strncmp(s->id, "branch", 6) || !strcmp(s->id, "argile") ? "Ramasser" : "Cueillir", 0xd8f0b0, 0x2f4a20); }
    if (RCO.gainT > 0 && !MN.page && versEcran(vadd(RCO.gainP, v3(0, (2.6f - RCO.gainT) * .25f, 0)), &x, &y)) {
        float a = clampf(RCO.gainT * 2, 0, 1), w = largeurTexte(RCO.gain, 24 * ECH) + 36 * ECH; if (x < w / 2 + 10) x = w / 2 + 10; if (x > ECR_L - w / 2 - 10) x = ECR_L - w / 2 - 10;
        rectR(x - w / 2, y - 22 * ECH, w, 44 * ECH, 20 * ECH, C4(0xfff6e6, .94f * a)); texteC(RCO.gain, x, y - 14 * ECH, 24 * ECH, C4(0x5a3a1c, a)); }
}
