/* saisons3d.h — le décor selon la saison (idée choisie par steve, 2026-12-22, « style cosy chibi ») : neige épaisse sur les toits et les
   arbres, sol enneigé, feuilles mortes, fleurs de printemps, guirlandes et lampions, sapins décorés.
   - contenu/saisons3d.json : « saisons », dans l'ordre (la première prime) : nom, dates « MM-JJ », etat (auto / ouverte / fermee), regions,
     ambiances, et ses morceaux : sol, neige, feuillage, parterre, guirlandes, facades (devant et sur les bâtiments), particules, feux
     (d'artifice, la nuit), decors. « paques » : [-10, 1] = ses jours autour du dimanche de Pâques, à la place de du / au. Chaque morceau vient de la première saison
     ouverte qui le donne : pendant l'hiver, Noël n'ajoute que ses guirlandes. Réglé dans l'atelier → Décor de saison (saisons.js).
   - rien n'est redessiné : quand une carte est lue, on reprend les triangles déjà faits (la neige va sur ce qui regarde vers le haut, le vert
     change de couleur). Un décor ou un bâtiment changé dans l'admin est donc habillé aussi. Le même calcul est dans carte3d.js (atelier).
   - une carte peut choisir : « saison » : "non" (jamais), ou l'id d'une saison (toute l'année) ; un décor posé avec « saison » : seulement alors.
   - dort pendant les tests automatiques, sauf SD.force (« hiver,noel ») ; ANIMONE3D_SAISON=<ids> pour regarder ; OPT « Décor de saison ».
   Inclus par carte.h juste après decors.h. */
#pragma once

#define SOL_HERBE ".,fhoMOk"          /* les sols qui s'enneigent, et où tombent les feuilles */
#define SOL_CHEMIN "=:tdzrTeGaS#P"
static int SAISON_RELIRE;            /* l'option a changé : la carte est relue une fois le menu fermé (main.c, nasRetourMaj) */
static int SAISON_OPT = 1;            /* Options : « Décor de saison » */
typedef struct { V3 c; float force, chemins; char tex[40]; } SolSaison;
static struct {
    cJSON *j; int lu, gen; char force[64];
    cJSON *sol, *neige, *feuillage, *parterre, *guir, *part, *fac, *feux;      /* les morceaux de cette carte (dans j), NULL : pas de changement */
    SolSaison s; V3 nc; float ntoit, narbre, nep; float ntex;     /* le sol ; la neige : couleur, sur les toits, sur le reste, épaisseur, texture */
    Mesh lum[2], vole; Constr cl[2];                              /* les ampoules (deux groupes qui clignotent), ce qui tombe du ciel */
    Mesh gerbe;                                                   /* un feu d'artifice ouvert (saisonFeux) */
    V3 lamp[64]; int nlamp; int grp;            /* grp : la façade en cours (ses lumières partent avec elle) */
} SD;

static int dansListe(const char *l, const char *id) {      /* « hiver,noel » contient-il « noel » ? */
    size_t n = strlen(id); for (const char *p = l; (p = strstr(p, id)); p += n) if ((p == l || p[-1] == ',') && (!p[n] || p[n] == ',')) return 1;
    return 0;
}
static const char *saisonForcee(void) { const char *e = getenv("ANIMONE3D_SAISON"); return SD.force[0] ? SD.force : e ? e : ""; }
static int saisonDateOuverte(cJSON *s) {
    const char *f = saisonForcee(), *et = jstr(s, "etat", "auto"); if (f[0]) return dansListe(f, jstr(s, "id", "?"));
    if (!strcmp(et, "fermee")) return 0;
    if (!strcmp(et, "ouverte")) return 1;
    cJSON *pq = cJSON_GetObjectItem(s, "paques");
    if (cJSON_GetArraySize(pq) == 2) { int m, j, a = anneeJeu(); dateJeu(&m, &j, NULL); int d = jourAnnee(a, m, j) - paquesJour(a); return d >= cJSON_GetArrayItem(pq, 0)->valueint && d <= cJSON_GetArrayItem(pq, 1)->valueint; }
    char p[24]; snprintf(p, sizeof p, "%.5s..%.5s", jstr(s, "du", ""), jstr(s, "au", "")); return dateDans(p);
}
static void saisonsLire(void) {
    if (SD.lu && SD.gen == contenuGen) return;
    SD.sol = SD.neige = SD.feuillage = SD.parterre = SD.guir = SD.part = SD.fac = SD.feux = NULL;
    cJSON_Delete(SD.j); SD.j = lireJSON("saisons3d.json"); SD.lu = 1; SD.gen = contenuGen;
}
static int saisonIdOuverte(const char *id) {
    saisonsLire(); cJSON *s; cJSON_ArrayForEach(s, cJSON_GetObjectItem(SD.j, "saisons")) if (!strcmp(jstr(s, "id", ""), id)) return saisonDateOuverte(s);
    return 0;
}
static int saisonIci(cJSON *s, const char *choix) {        /* cette saison habille-t-elle cette carte ? */
    if (choix[0]) return !strcmp(jstr(s, "id", ""), choix);
    if (!saisonDateOuverte(s)) return 0;
    cJSON *r = cJSON_GetObjectItem(s, "regions"), *a = cJSON_GetObjectItem(s, "ambiances"), *e; int ok = !cJSON_GetArraySize(r);
    cJSON_ArrayForEach(e, r) ok |= e->valueint == C.region;
    if (!ok) return 0;
    ok = !cJSON_GetArraySize(a); cJSON_ArrayForEach(e, a) ok |= cJSON_IsString(e) && !strcmp(e->valuestring, C.ambNom);
    return ok;
}
static V3 saisonTeinte(cJSON *o, const char *cle, float hasard, V3 defaut) {     /* une des couleurs d'une liste */
    cJSON *l = cJSON_GetObjectItem(o, cle); int n = cJSON_GetArraySize(l); if (n < 1) return defaut;
    int i = (int)(hasard * n); if (i >= n) i = n - 1;
    const char *t = cJSON_GetStringValue(cJSON_GetArrayItem(l, i)); return t ? couleurHex(t) : defaut;
}
/* un décor de plus sur la carte (« decors » d'une saison), si sa case est libre */
static void saisonPoser(cJSON *carte, cJSON *d) {
    int x = (int)jnum(d, "x", -1), y = (int)jnum(d, "y", -1); if (x < 0 || y < 0 || x >= C.L || y >= C.H) return;
    static const char *L[] = {"decor", "habitants", "passages"}; cJSON *o;
    for (int k = 0; k < 3; k++) cJSON_ArrayForEach(o, cJSON_GetObjectItem(carte, L[k])) if ((int)jnum(o, "x", -1) == x && (int)jnum(o, "y", -1) == y) return;
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(carte, "maisons")) if (abs((int)jnum(o, "x", -9) - x) <= 1 && abs((int)jnum(o, "y", -9) - y) <= 1) return;
    cJSON *l = cJSON_GetObjectItem(carte, "decor"); if (!l) l = cJSON_AddArrayToObject(carte, "decor");
    cJSON_AddItemToArray(l, cJSON_Duplicate(d, 1));
}
/* au début de la lecture d'une carte (ses réglages sont lus, pas encore son sol) : ce que la saison y change */
static void saisonCarte(cJSON *carte) {
    saisonsLire();
    SD.sol = SD.neige = SD.feuillage = SD.parterre = SD.guir = SD.part = SD.fac = SD.feux = NULL; memset(&SD.s, 0, sizeof SD.s); SD.nlamp = 0; SD.ntoit = SD.narbre = 0;
    for (int k = 0; k < 2; k++) { liberer(&SD.lum[k]); free(SD.cl[k].v); memset(&SD.cl[k], 0, sizeof SD.cl[k]); }
    liberer(&SD.vole);
    int dort = !SAISON_OPT || (AUTOTEST && !SD.force[0]);
    { cJSON *l = cJSON_GetObjectItem(carte, "decor");      /* les décors posés pour une saison (atelier → Cartes) */
      for (int i = cJSON_GetArraySize(l) - 1; i >= 0; i--) { const char *s = jstr(cJSON_GetArrayItem(l, i), "saison", ""); if (s[0] && (dort || !saisonIdOuverte(s))) cJSON_DeleteItemFromArray(l, i); } }
    const char *choix = jstr(carte, "saison", "");
    if (dort || C.interieur || !strcmp(choix, "non")) return;
    cJSON *s; cJSON_ArrayForEach(s, cJSON_GetObjectItem(SD.j, "saisons")) {
        if (!saisonIci(s, choix)) continue;
        cJSON **M[8] = {&SD.sol, &SD.neige, &SD.feuillage, &SD.parterre, &SD.guir, &SD.part, &SD.fac, &SD.feux}; static const char *N[8] = {"sol", "neige", "feuillage", "parterre", "guirlandes", "particules", "facades", "feux"};
        for (int k = 0; k < 8; k++) if (!*M[k]) { cJSON *m = cJSON_GetObjectItem(s, N[k]); if (cJSON_IsObject(m)) *M[k] = m; }
        cJSON *d; cJSON_ArrayForEach(d, cJSON_GetObjectItem(s, "decors")) if (!strcmp(jstr(d, "carte", ""), C.id)) saisonPoser(carte, d);
    }
    if (SD.sol) { SD.s.c = couleurHex(jstr(SD.sol, "couleur", "#ffffff")); SD.s.force = clampf((float)jnum(SD.sol, "force", 0), 0, 1); SD.s.chemins = clampf((float)jnum(SD.sol, "chemins", 0), 0, 1);
        snprintf(SD.s.tex, sizeof SD.s.tex, "%s", jstr(SD.sol, "texture", "")); }
    if (SD.neige) { SD.nc = couleurHex(jstr(SD.neige, "couleur", "#ffffff")); SD.ntoit = clampf((float)jnum(SD.neige, "toits", 1), 0, 1); SD.narbre = clampf((float)jnum(SD.neige, "arbres", .8), 0, 1);
        SD.nep = clampf((float)jnum(SD.neige, "epaisseur", .07), 0, .3f); SD.ntex = (float)texTuile(jstr(SD.neige, "texture", "")); }
    if (SD.part) {                                          /* ce qui tombe : feuilles, pétales, flocons (dessinerMeteo quand il fait beau) */
        Constr c = {0}; int n = (int)clampf((float)jnum(SD.part, "nombre", 45), 1, 200), flocon = !strcmp(jstr(SD.part, "sorte", ""), "flocons");
        for (int i = 0; i < n; i++) {
            V3 o = v3(hachef(i, 131, 32) * 14, hachef(i, 135, 36) * 9, hachef(i, 133, 34) * 14); float r = hachef(i, 137, 38) * 6.28f, e = flocon ? .04f : .085f;
            V3 a = v3(cosf(r) * e, 0, sinf(r) * e), b = v3(-sinf(r) * e * .7f, e * .6f, cosf(r) * e * .7f), col = saisonTeinte(SD.part, "couleurs", hachef(i, 139, 40), v3(1, 1, 1));
            cQuad(&c, vsub(o, a), vsub(o, b), vadd(o, a), vadd(o, b), col, .45f);
        }
        SD.vole = envoyer(&c);
    }
}
/* la neige couvre-t-elle l'herbe de cette case ? (traces de pas, touffes d'herbe) */
static int saisonNeigeAu(int x, int y) {
    return SD.neige && SD.s.force > .5f && x >= 0 && y >= 0 && x < C.L && y < C.H && C.sol[y][x] && strchr(SOL_HERBE, C.sol[y][x]);
}
/* la couleur d'un sol cette saison */
static V3 saisonSol(char c, V3 col) {
    float k = !SD.sol || !c ? 0 : strchr(SOL_HERBE, c) ? SD.s.force : strchr(SOL_CHEMIN, c) ? SD.s.chemins : 0;
    return k > 0 ? vlerp(col, SD.s.c, k) : col;
}
/* la texture du sol de saison (la neige) sur ce qui est à plat, jointures comprises ; ct : seulement le terrain */
static void saisonSolTexture(Constr *ct) {
    if (!SD.sol || !SD.s.tex[0] || SD.s.force < .5f) return;
    float t = (float)texTuile(SD.s.tex), rep = (float)jnum(SD.sol, "rep", .5); if (t < 0) return;
    for (int i = 0; i + 2 < ct->n; i += 3) {
        float *v = ct->v + (size_t)i * VF; if (v[4] < .99f) continue;
        int x = (int)floorf((v[0] + v[VF] + v[2 * VF]) / 3), y = (int)floorf((v[2] + v[VF + 2] + v[2 * VF + 2]) / 3);
        if (x < 0 || y < 0 || x >= C.L || y >= C.H || !strchr(SOL_HERBE, C.sol[y][x])) continue;
        for (int k = 0; k < 3; k++) { float *d = v + k * VF; d[10] = d[0] * rep; d[11] = d[2] * rep; d[12] = t; }
    }
}

/* ---- la neige et les feuillages : les triangles ajoutés depuis n0 ---- */
static float *sdV(Constr *c, int i) { return c->v + (size_t)i * VF; }
static V3 sdP(Constr *c, int i) { float *d = sdV(c, i); return v3(d[0], d[1], d[2]); }
static void sdNeige(Constr *c, int t, float k) {            /* un triangle prend la neige (k : 0 à 1) */
    for (int q = 0; q < 3; q++) { float *d = sdV(c, t + q); V3 col = vlerp(v3(d[6], d[7], d[8]), SD.nc, k); d[6] = col.x; d[7] = col.y; d[8] = col.z;
        if (k > .5f) { d[10] = d[0] * .7f; d[11] = d[2] * .7f + d[1] * .5f; d[12] = SD.ntex; } }
}
static int sdDessus(V3 p, V3 a, V3 b, V3 d) {               /* p (vu d'en haut) est-il dans le triangle, au moins 12 cm sous lui ? */
    float s1 = (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x), s2 = (d.x - b.x) * (p.z - b.z) - (d.z - b.z) * (p.x - b.x), s3 = (a.x - d.x) * (p.z - d.z) - (a.z - d.z) * (p.x - d.x);
    if (!((s1 >= 0 && s2 >= 0 && s3 >= 0) || (s1 <= 0 && s2 <= 0 && s3 <= 0))) return 0;
    float s = s1 + s2 + s3; if (fabsf(s) < 1e-7f) return 0;
    return (s2 * a.y + s3 * b.y + s1 * d.y) / s > p.y + .12f;
}
/* un toit : les triangles à l'air libre montent de « epaisseur » et leurs bords descendent jusqu'au toit (une couche ronde et épaisse) */
#define SD_TMAX 1500
static void sdToit(Constr *c, int n0, V3 p) {
    static int T[SD_TMAX]; static unsigned char pris[SD_TMAX]; int n = 0, n1 = c->n;
    for (int i = n0; i + 2 < n1 && n < SD_TMAX; i += 3) if (sdV(c, i)[4] > .35f && fabsf(sdV(c, i)[9]) < .5f && (sdP(c, i).y + sdP(c, i + 1).y + sdP(c, i + 2).y) / 3 > p.y + .2f) T[n++] = i;
    for (int a = 0; a < n; a++) {
        V3 m = vmul(vadd(vadd(sdP(c, T[a]), sdP(c, T[a] + 1)), sdP(c, T[a] + 2)), 1 / 3.f); pris[a] = 0;
        for (int q = 0; q < 4 && !pris[a]; q++) {            /* son milieu, puis vers ses coins : un grand pan sous une lucarne est enneigé quand même */
            V3 s = q ? vlerp(m, sdP(c, T[a] + q - 1), .6f) : m; pris[a] = 1;
            for (int b = 0; b < n && pris[a]; b++) if (b != a && sdDessus(s, sdP(c, T[b]), sdP(c, T[b] + 1), sdP(c, T[b] + 2))) pris[a] = 0; }
    }
    int k = 0; for (int a = 0; a < n; a++) if (pris[a]) T[k++] = T[a];
    n = k; float e = SD.nep * SD.ntoit;
    if (n <= 260 && e > .005f) {                           /* l'épaisseur (au-delà : un toit très détaillé, la couleur suffit) */
        static V3 A[260 * 3], B[260 * 3]; int m = 0;
        for (int a = 0; a < n; a++) for (int q = 0; q < 3; q++) { A[m] = sdP(c, T[a] + q); B[m++] = sdP(c, T[a] + (q + 1) % 3); }
        V3 bord = vlerp(SD.nc, couleurHex("#a9c4e6"), .3f);
        for (int i = 0; i < m; i++) {
            int seul = 1; for (int j = 0; j < m && seul; j++) if (vlen(vsub(A[i], B[j])) < .01f && vlen(vsub(B[i], A[j])) < .01f) seul = 0;
            if (seul && vlen(vsub(A[i], B[i])) > .01f) { V3 h = v3(0, e, 0); cQuad(c, A[i], B[i], vadd(B[i], h), vadd(A[i], h), bord, 0); }
        }
        for (int a = 0; a < n; a++) for (int q = 0; q < 3; q++) sdV(c, T[a] + q)[1] += e;
    }
    for (int a = 0; a < n; a++) sdNeige(c, T[a], SD.ntoit);
}
static int sdSauf(const char *t) {                          /* les plantes qui gardent leur couleur (« sauf » : le début de leur nom) */
    cJSON *e; cJSON_ArrayForEach(e, cJSON_GetObjectItem(SD.feuillage, "sauf")) if (cJSON_IsString(e) && !strncmp(t, e->valuestring, strlen(e->valuestring))) return 1;
    return 0;
}
static void sdFeuillage(Constr *c, int n0, const char *t, int x, int y) {
    if (sdSauf(t)) return;
    int herbe = strstr(t, "herbes") != NULL || !strcmp(t, "ronces") || !strcmp(t, "fougere");
    int rose = cJSON_IsTrue(cJSON_GetObjectItem(SD.feuillage, "fleuris")) && (!strcmp(t, "arbre-fleuri") || !strcmp(t, "cerisier"));
    float part = (float)jnum(SD.feuillage, "part", 1), k = clampf((float)jnum(SD.feuillage, "force", 1), 0, 1);
    if (!herbe && hachef(x, y, 141) >= part) return;        /* seulement une part des arbres (au printemps, quelques-uns fleurissent) */
    if (!strncmp(t, "fleurs-", 7) || strstr(t, "tournesol") || strstr(t, "touffe")) return;
    V3 n = saisonTeinte(SD.feuillage, herbe ? "herbes" : "couleurs", hachef(x, y, 142), v3(-1, 0, 0)); if (n.x < 0) return;
    for (int i = n0; i < c->n; i++) { float *d = sdV(c, i), r = d[6], g = d[7], b = d[8], cl = fmaxf(r, fmaxf(g, b));
        if (fabsf(d[9]) > .5f || !((g > r * 1.08f && g > b * 1.08f) || (rose && r > g * 1.1f && b > g))) continue;
        V3 q = vmul(n, clampf(cl / .66f, .72f, 1.18f)); q = vlerp(v3(r, g, b), q, k); d[6] = fminf(q.x, 1); d[7] = fminf(q.y, 1); d[8] = fminf(q.z, 1); }
}

/* ---- les guirlandes ---- */
/* un objet accroché : ampoule, lampion ou fanion ; g : le groupe qui clignote (NULL : tout dans c) */
static void sdAccrocher(Constr *c, Constr *g, V3 p, V3 dir, int i, const char *forme) {
    V3 col = saisonTeinte(SD.guir, "couleurs", fmodf(i * .618f + .1f, 1), couleurHex("#ffd27a"));
    if (!strcmp(forme, "fanions")) {
        V3 u = vmul(dir, .1f), b = vadd(p, v3(0, -.21f, 0)); cTri(c, vsub(p, u), b, vadd(p, u), col, .1f); cTri(c, vadd(p, u), b, vsub(p, u), col, .1f);
    } else if (!strcmp(forme, "citrouilles") && i % 3 == 1) {      /* une chauve-souris toute ronde */
        V3 n = couleurHex("#6a5390"), u = vmul(dir, .17f), m = vadd(p, v3(0, -.1f, 0)), h = v3(0, .07f, 0), av = vmul(v3(-dir.z, 0, dir.x), .02f);
        for (int s = -1; s <= 1; s += 2) { V3 b = vadd(vadd(m, vmul(u, (float)s)), h), q = vadd(vadd(m, vmul(u, s * .6f)), v3(0, -.05f, 0)); cTri(c, m, b, q, n, .1f); cTri(c, m, q, b, n, .1f);
            cTri(c, vadd(m, vmul(u, s * .32f)), vadd(vadd(m, vmul(u, s * .22f)), v3(0, .1f, 0)), vadd(m, vmul(u, s * .05f)), n, .1f); cSphere(c, transfo(vadd(vadd(m, vmul(u, s * .13f)), vmul(av, 2.6f)), v3(0, 0, 0), v3(.012f, .016f, .012f)), couleurHex("#ffe27a"), .4f, 4, 2); }
        cSphere(c, transfo(m, v3(0, 0, 0), v3(.055f, .055f, .05f)), n, .1f, 7, 4);
    } else if (!strcmp(forme, "citrouilles")) {
        V3 o = vadd(p, v3(0, -.13f, 0)); cSphere(g ? g : c, transfo(o, v3(0, 0, 0), v3(.095f, .075f, .095f)), col, .75f, 7, 4);
        cTronc(c, transfo(vadd(o, v3(0, .09f, 0)), v3(0, 0, 0), v3(1, .05f, 1)), .02f, .012f, couleurHex("#5f8a3a"), 0, 4);
    } else if (!strcmp(forme, "oeufs")) {                     /* un œuf peint et sa bande blanche */
        V3 o = vadd(p, v3(0, -.13f, 0)); cSphere(c, transfo(o, v3(0, 0, 0), v3(.075f, .1f, .075f)), col, .12f, 7, 5);
        cTronc(c, transfo(o, v3(0, 0, 0), v3(1, .022f, 1)), .0775f, .0775f, couleurHex(i & 1 ? "#ffffff" : "#fff6d0"), .12f, 7);
    } else if (!strcmp(forme, "etoiles")) {                   /* une étoile ronde, des deux côtés */
        V3 o = vadd(p, v3(0, -.12f, 0)), z = vmul(v3(-dir.z, 0, dir.x), .03f); Constr *q = g ? g : c;
        for (int k = 0; k < 10; k++) { float a = k * PI / 5, b = (k + 1) * PI / 5, ra = k & 1 ? .055f : .105f, rb = k & 1 ? .105f : .055f;
            V3 A = vadd(o, vadd(vmul(dir, sinf(a) * ra), v3(0, cosf(a) * ra, 0))), B = vadd(o, vadd(vmul(dir, sinf(b) * rb), v3(0, cosf(b) * rb, 0)));
            cTri(q, vadd(o, z), A, B, col, .8f); cTri(q, vadd(o, z), B, A, col, .8f); }
    } else if (!strcmp(forme, "lampions")) {
        cSphere(g ? g : c, transfo(vadd(p, v3(0, -.15f, 0)), v3(0, 0, 0), v3(.11f, .12f, .11f)), col, 1, 7, 4);
        for (int s = 0; s < 2; s++) cTronc(c, transfo(vadd(p, v3(0, s ? -.265f : -.035f, 0)), v3(0, 0, 0), v3(1, .03f, 1)), .055f, .055f, couleurHex("#5a3a2a"), 0, 5);
    } else cSphere(g ? g : c, transfo(vadd(p, v3(0, -.05f, 0)), v3(0, i * 40.f, 0), v3(.05f, .062f, .05f)), col, 1, 5, 3);
}
/* ce qu'une guirlande éclaire le soir (eclairage.h) : une lumière douce par fil ou par sapin ; les ampoules, elles, brillent aussi le jour */
static void sdLumiere(V3 p, float r, float f, int grp) {
    const char *fo = jstr(SD.guir, "forme", ""); if (NLUM >= MAX_LUM || !strcmp(fo, "fanions") || !strcmp(fo, "oeufs")) return;
    LUMI[NLUM++] = (Lumiere){p, vlerp(saisonTeinte(SD.guir, "couleurs", hachef((int)(p.x * 3), (int)(p.z * 3), 145), couleurHex("#ffd27a")), couleurHex("#ffd9a0"), .6f), r, f, .1f, 0, 0, 0, grp, 1};
}
/* un fil de a à b qui pend en festons */
static void sdFil(Constr *c, V3 a, V3 b, int clign, float creux) {
    const char *forme = jstr(SD.guir, "forme", "ampoules"); V3 dir = vsub(b, a); float L = vlen(dir); if (L < .3f) return;
    dir = vmul(dir, 1 / L); float pas = !strcmp(forme, "lampions") ? .55f : !strcmp(forme, "fanions") ? .23f : !strcmp(forme, "citrouilles") ? .36f : !strcmp(forme, "oeufs") || !strcmp(forme, "etoiles") ? .3f : .21f;
    int nf = (int)(L / 1.1f + .5f); if (nf < 1 || creux > .15f) nf = 1;
    int n = (int)(L / pas + .5f); if (n < 1) n = 1; V3 av = a, fil = couleurHex("#4a3a36");
    for (int i = 0; i <= n; i++) {
        float u = (float)i / n, f = fmodf(u * nf, 1), y = -creux * 4 * f * (1 - f); V3 q = vadd(vadd(a, vmul(dir, L * u)), v3(0, y, 0)), e = v3(0, .018f, 0);
        if (i) { cQuad(c, av, q, vadd(q, e), vadd(av, e), fil, 0); cQuad(c, q, av, vadd(av, e), vadd(q, e), fil, 0); }
        if (i < n || n == 1) sdAccrocher(c, clign ? &SD.cl[i & 1] : NULL, vadd(q, vmul(v3(-dir.z, 0, dir.x), .001f)), v3(dir.x, 0, dir.z), i, forme);
        av = q;
    }
    sdLumiere(vlerp(a, b, .5f), 1.2f + L * .45f, .4f, SD.grp);
}
/* le bord du toit d'un bâtiment : « guirlande » de sa fiche ([x1, y, z1, x2, z2] ou [x1, y1, z1, x2, y2, z2], ou plusieurs), sinon cherché dans ses triangles */
static void sdGuirlandeToit(Constr *c, int n0, int n1, const char *type, V3 p, int clign) {
    cJSON *g = cJSON_GetObjectItem(decorJSON(type), "guirlande"), *e; int n = cJSON_GetArraySize(g);
    if (n) {
        int seul = cJSON_IsNumber(cJSON_GetArrayItem(g, 0));
        for (int i = 0; i < (seul ? 1 : n); i++) { e = seul ? g : cJSON_GetArrayItem(g, i); if (cJSON_GetArraySize(e) < 5) continue;
            int pente = cJSON_GetArraySize(e) > 5; float q[6]; for (int k = 0; k < 5 + pente; k++) q[k] = (float)cJSON_GetArrayItem(e, k)->valuedouble;     /* 6 nombres : un bord en pente (x1, y1, z1, x2, y2, z2) */
            sdFil(c, m4point(MB, v3(q[0], q[1], q[2])), m4point(MB, pente ? v3(q[3], q[4], q[5]) : v3(q[3], q[1], q[4])), clign, .09f); }
        return;
    }
    for (float y = .9f; y < 3.2f; y += .06f) {             /* le premier niveau assez large où le toit commence */
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        #define BORD for (int i = n0; i < n1; i++) { float *d = sdV(c, i - (i - n0) % 3); V3 q = sdP(c, i); if (d[4] < .35f || q.y < p.y + y || q.y > p.y + y + .15f) continue;
        BORD x0 = fminf(x0, q.x); x1 = fmaxf(x1, q.x); z0 = fminf(z0, q.z); z1 = fmaxf(z1, q.z); }
        if (x1 - x0 < 1.7f || z1 - z0 < 1.7f) continue;
        int coin = 0; BORD coin += (q.x < x0 + .12f || q.x > x1 - .12f) && (q.z < z0 + .12f || q.z > z1 - .12f); }
        #undef BORD
        float h = p.y + y + .02f, o = .035f; x0 -= o; z0 -= o; x1 += o; z1 += o;
        if (coin >= 4) { V3 k[4] = {v3(x0, h, z1), v3(x1, h, z1), v3(x1, h, z0), v3(x0, h, z0)}; for (int i = 0; i < 4; i++) if (i != 2) sdFil(c, k[i], k[(i + 1) & 3], clign, .09f); }
        else for (int i = 0; i < 8; i++) { float a = i * PI / 4, b = (i + 1) * PI / 4, cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, rx = (x1 - x0) / 2 + .03f, rz = (z1 - z0) / 2 + .03f;
            sdFil(c, v3(cx + sinf(a) * rx, h, cz + cosf(a) * rz), v3(cx + sinf(b) * rx, h, cz + cosf(b) * rz), clign, .07f); }
        return;
    }
}
/* un sapin décoré : une guirlande en spirale et une étoile, d'après sa vraie forme */
static void sdSapin(Constr *c, int n0, int n1, V3 p, int x, int y) {
    float H = 0, R = .1f; for (int i = n0; i < n1; i++) { V3 q = sdP(c, i); H = fmaxf(H, q.y - p.y); if (q.y > p.y + .15f) R = fmaxf(R, hypotf(q.x - p.x, q.z - p.z)); }
    int n = (int)clampf(H * R * 26, 10, 44);
    for (int i = 0; i < n; i++) {
        float u = (float)i / n, h = H * (.24f + .64f * u), a = i * 2.4f + hachef(x, y, 144) * 6, r = 0;     /* le rayon du feuillage à cette hauteur : le plus loin des triangles qui la croisent */
        for (int t = n0; t + 2 < n1; t += 3) { V3 q[3] = {sdP(c, t), sdP(c, t + 1), sdP(c, t + 2)}; for (int k = 0; k < 3; k++) { V3 s = q[k], e = q[(k + 1) % 3]; float d = e.y - s.y, f = p.y + h - s.y;
            if (fabsf(d) < 1e-4f || f / d < 0 || f / d > 1) continue; V3 m = vlerp(s, e, f / d); r = fmaxf(r, hypotf(m.x - p.x, m.z - p.z)); } }
        cSphere(&SD.cl[i & 1], transfo(vadd(p, v3(sinf(a) * r * .97f, h, cosf(a) * r * .97f)), v3(0, 0, 0), v3(.055f, .055f, .055f)), saisonTeinte(SD.guir, "couleurs", fmodf(i * .618f + .1f, 1), v3(1, .8f, .4f)), 1, 5, 3);
    }
    sdLumiere(vadd(p, v3(0, H * .45f, 0)), 1.6f + R, .6f, 0);
    V3 s = vadd(p, v3(0, H + .06f, 0)), or = couleurHex("#ffd84a"); float t = .1f + .06f * R;      /* l'étoile : deux branches croisées, bien rondes */
    for (int k = 0; k < 5; k++) { float a = k * 2 * PI / 5; cSphere(&SD.cl[0], transfo(vadd(s, v3(sinf(a) * t * .6f, cosf(a) * t * .6f, 0)), v3(0, 0, -k * 72.f), v3(t * .32f, t * .62f, t * .3f)), or, 1, 5, 3); }
}
/* un lampadaire : une couronne de sapin et son nœud rouge (devant, côté caméra) */
static void sdCouronne(Constr *c, V3 p, float h) {
    V3 o = vadd(p, v3(0, h, .1f));
    for (int i = 0; i < 8; i++) { float a = i * PI / 4; cSphere(c, transfo(vadd(o, v3(sinf(a) * .15f, cosf(a) * .15f, 0)), v3(0, 0, 0), v3(.075f, .075f, .06f)), couleurHex(i & 1 ? "#3f8a4a" : "#2f7440"), 0, 5, 3); }
    for (int s = -1; s <= 1; s += 2) cSphere(c, transfo(vadd(o, v3(s * .065f, -.15f, .06f)), v3(0, 0, s * 25.f), v3(.075f, .05f, .035f)), couleurHex("#d9443f"), 0, 6, 4);
    cSphere(c, transfo(vadd(o, v3(0, -.15f, .08f)), v3(0, 0, 0), v3(.035f, .035f, .03f)), couleurHex("#ffd84a"), .3f, 5, 3);
}

/* ---- ce qu'appelle la lecture d'une carte (carte.h), l'arène du combat, les façades du Village des Joueurs ---- */
/* un décor vient d'être fait (ses sommets : depuis n0) ; arene : dans le décor d'un combat (pas d'ampoules à part) */
static void saisonDecor(Constr *c, int n0, const char *t, V3 p, int x, int y, int arene) {
    int n1 = c->n; if (n1 <= n0) return;
    if (SD.feuillage) sdFeuillage(c, n0, t, x, y);
    if (SD.narbre > 0 && !strstr(t, "feu-de-camp") && !strstr(t, "nenuphar") && !strstr(t, "lotus") && !strstr(t, "fumant"))
        for (int i = n0; i + 2 < n1; i += 3) { float *d = sdV(c, i), k = clampf((d[4] - .42f) / .33f, 0, 1) * SD.narbre;       /* ce qui regarde vers le haut */
            if (k > .02f && fabsf(d[9]) < .5f && (sdP(c, i).y + sdP(c, i + 1).y + sdP(c, i + 2).y) / 3 > p.y + .1f) sdNeige(c, i, k); }
    if (!SD.guir || arene) return;
    int noel = !strcmp(t, "sapin-de-noel");
    if (noel || (!strncmp(t, "sapin", 5) && hachef(x, y, 143) < (float)jnum(SD.guir, "sapins", 0))) sdSapin(c, n0, n1, p, x, y);
    if (!strncmp(t, "lampadaire", 10)) {
        if (cJSON_IsTrue(cJSON_GetObjectItem(SD.guir, "couronnes"))) sdCouronne(c, p, 1.08f);
        if (SD.nlamp < 64) SD.lamp[SD.nlamp++] = vadd(p, v3(0, 1.36f, 0));
    }
}
/* la hauteur du dessus de ce qui a été construit de n0 à n1, au point (x, z), sous « max » ; « rien » s'il n'y a rien */
static float sdHaut(Constr *c, int n0, int n1, float x, float z, float max, float rien) {
    float r = rien;
    for (int i = n0; i + 2 < n1; i += 3) { if (sdV(c, i)[4] < .3f) continue;
        V3 a = sdP(c, i), b = sdP(c, i + 1), d = sdP(c, i + 2); float s1 = (b.x - a.x) * (z - a.z) - (b.z - a.z) * (x - a.x), s2 = (d.x - b.x) * (z - b.z) - (d.z - b.z) * (x - b.x), s3 = (a.x - d.x) * (z - d.z) - (a.z - d.z) * (x - d.x), s = s1 + s2 + s3;
        if (fabsf(s) < 1e-7f || !((s1 >= 0 && s2 >= 0 && s3 >= 0) || (s1 <= 0 && s2 <= 0 && s3 <= 0))) continue;
        float y = (s2 * a.y + s3 * b.y + s1 * d.y) / s; if (y < max && y > r) r = y; }
    return r;
}
/* « facades » : de petits décors de chaque côté de la porte, et un sur le faîte du toit (les modèles de decors3d.json, en petit) */
#define FAC_X .92f
#define FAC_Z 1.6f
static void sdFacade(Constr *c, int n0, int n1, V3 p, int x, int y) {
    cJSON *l = cJSON_GetObjectItem(SD.fac, "devant"); int n = cJSON_GetArraySize(l); float t = clampf((float)jnum(SD.fac, "taille", .7), .2f, 1.5f), part = (float)jnum(SD.fac, "part", 1); M4 b = MB;
    for (int k = 0; k < 3; k++) {
        const char *nom; V3 q, o;
        if (k < 2) { if (!n || hachef(x + k, y, 211) >= part) continue; nom = cJSON_GetStringValue(cJSON_GetArrayItem(l, (hache(x, y, 212) + k) % n));
            q = v3(k ? FAC_X : -FAC_X, 0, FAC_Z); o = m4point(b, q); o.y = sdHaut(c, n0, n1, o.x, o.z, p.y + .35f, p.y); }
        else { nom = jstr(SD.fac, "toit", ""); if (!nom[0] || hachef(x, y, 213) >= (float)jnum(SD.fac, "partToit", 0)) continue;
            float sx = hache(x, y, 214) & 1 ? .62f : -.62f, h = -99; o = p; q = v3(sx, 0, 0);
            for (float z = -1.1f; z < 1.15f; z += .1f) { V3 e = m4point(b, v3(sx, 0, z)); float g = sdHaut(c, n0, n1, e.x, e.z, 99, -99); if (g > h + .01f) { h = g; o = v3(e.x, g - .05f, e.z); q.z = z; } }
            if (h < p.y + 1) continue; }
        cJSON *d = nom ? decorJSON(nom) : NULL; if (!d) continue;
        V3 r = m4point(b, v3(q.x, 0, q.z)); MB = m4mul(m4trans(v3(o.x - r.x, o.y - r.y, o.z - r.z)), m4mul(b, m4mul(m4trans(v3(q.x, 0, q.z)), m4echelle(v3(t, t, t)))));
        lumDebut(nom, o, 0, SD.grp); meubleFormes(c, d); lumFin();
    }
    MB = b;
}
static void saisonBatiment(Constr *c, int n0, const char *type, int x, int y, int apart) {      /* apart : une façade du village (un maillage à elle) ; son numéro + 1 */
    int n1 = c->n; if (n1 <= n0) return;
    SD.grp = apart;
    V3 p = v3(x + .5f, hauteurSol(x + .5f, y + .5f), y + .5f);
    if (SD.guir && cJSON_IsTrue(cJSON_GetObjectItem(SD.guir, "toits")) && strcmp(type, "bateau")) sdGuirlandeToit(c, n0, n1, type, p, !apart);
    if (SD.fac && strcmp(type, "bateau")) sdFacade(c, n0, n1, p, x, y);
    if (SD.ntoit > 0) { Constr t = {0};                    /* le bâtiment sans ses guirlandes : elles restent sans neige */
        if (c->n > n1) { t.n = c->n - n1; t.v = (float *)malloc(sizeof(float) * VF * t.n); memcpy(t.v, sdV(c, n1), sizeof(float) * VF * t.n); c->n = n1; }
        sdToit(c, n0, p);
        for (int i = 0; i < t.n; i++) { float *d = t.v + (size_t)i * VF; cPointT(c, v3(d[0], d[1], d[2]), v3(d[3], d[4], d[5]), v3(d[6], d[7], d[8]), d[9], d[10], d[11], d[12]); }
        free(t.v); }
}
/* le terrain est fini : ce qui est tombé par terre (feuilles, pétales, pâquerettes), les tas, les fleurs, les fils entre les lampadaires */
static void saisonTerrain(Constr *c) {
    SD.grp = 0;
    cJSON *q = SD.parterre;
    if (q) {
        float dens = (float)jnum(q, "densite", .3), tas = (float)jnum(q, "tas", 0), fl = (float)jnum(q, "fleurs", 0), t = (float)texTuile(jstr(q, "texture", "")), tt = (float)texTuile(jstr(q, "tasTexture", ""));
        V3 col = couleurHex(jstr(q, "couleur", "#ffffff")), ct = couleurHex(jstr(q, "tasCouleur", "#ffffff")); int arbres = cJSON_IsTrue(cJSON_GetObjectItem(q, "arbres"));
        for (int y = 0; y < C.H; y++) for (int x = 0; x < C.L; x++) {
            char s = C.sol[y][x]; int herbe = strchr(SOL_HERBE, s) != NULL, ch = strchr(SOL_CHEMIN, s) != NULL;
            if ((!herbe && !ch) || C.bloque[y][x] == 1 || C.bloque[y][x] == 2) continue;
            int pres = 0; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (x + dx >= 0 && y + dy >= 0 && x + dx < C.L && y + dy < C.H) pres |= C.cime[y + dy][x + dx] > 0;
            float h = hauteurNiv(C.niv[y][x]), d = dens * (pres ? 2.2f : arbres ? .35f : 1) * (ch ? .5f : 1); V3 m = v3(x + .5f, h, y + .5f);
            if (t >= 0 && hachef(x, y, 151) < d) {
                int r = hache(x, y, 152) & 3; float U[4] = {0, 1, 1, 0}, W[4] = {1, 1, 0, 0}; V3 k[4] = {v3(x, h + .018f, y + 1), v3(x + 1, h + .018f, y + 1), v3(x + 1, h + .018f, y), v3(x, h + .018f, y)};
                static const int O[6] = {0, 1, 2, 0, 2, 3}; for (int i = 0; i < 6; i++) { int e = O[i], u = (e + r) & 3; cPointT(c, k[e], v3(0, 1, 0), col, 0, U[u] * .998f, W[u] * .998f, t); }
            }
            if (C.bloque[y][x] || C.herbe[y][x] || !herbe) continue;
            if (tas > 0 && pres && hachef(x, y, 153) < tas) { float g = .75f + hachef(x, y, 154) * .5f, ox = (hachef(x, y, 155) - .5f) * .3f, oz = (hachef(x, y, 156) - .5f) * .3f; int n0 = c->n;
                cSphere(c, transfo(vadd(m, v3(ox, 0, oz)), v3(0, 0, 0), v3(.36f * g, .19f * g, .33f * g)), ct, 0, 9, 6); cSphere(c, transfo(vadd(m, v3(ox + .25f * g, 0, oz + .12f)), v3(0, 0, 0), v3(.2f * g, .11f * g, .19f * g)), ct, 0, 8, 6);
                if (tt >= 0) for (int i = n0; i < c->n; i++) { float *v = sdV(c, i); v[10] = v[0]; v[11] = v[2]; v[12] = tt; } }
            else if (fl > 0 && hachef(x, y, 157) < fl) for (int i = 0; i < 3; i++) {       /* des fleurs rondes, bien visibles */
                V3 o = vadd(m, v3((hachef(x, y, 160 + i) - .5f) * .8f, 0, (hachef(x, y, 170 + i) - .5f) * .8f)), fc = saisonTeinte(q, "fleursCouleurs", hachef(x + i, y, 158), couleurHex("#ffd0e0")); float l = .1f + .06f * hachef(x, y, 180 + i);
                cTronc(c, transfo(vadd(o, v3(0, l / 2, 0)), v3(0, 0, 0), v3(1, l, 1)), .014f, .012f, couleurHex("#4f9a3a"), 0, 3);
                cSphere(c, transfo(vadd(o, v3(0, l + .02f, 0)), v3(0, 0, 0), v3(.075f, .035f, .075f)), fc, 0, 6, 3); cSphere(c, transfo(vadd(o, v3(0, l + .045f, 0)), v3(0, 0, 0), v3(.028f, .022f, .028f)), couleurHex("#ffd84a"), 0, 5, 3); }
        }
    }
    if (SD.guir && cJSON_IsTrue(cJSON_GetObjectItem(SD.guir, "fils")))       /* d'un lampadaire au suivant (à 8 m au plus) */
        for (int a = 0; a < SD.nlamp; a++) { int k = -1; float dm = 8; for (int b = a + 1; b < SD.nlamp; b++) { float d = vlen(vsub(SD.lamp[a], SD.lamp[b])); if (d > 1.5f && d < dm) { dm = d; k = b; } }
            if (k >= 0) sdFil(c, SD.lamp[a], SD.lamp[k], 1, .3f); }
    for (int k = 0; k < 2; k++) if (SD.cl[k].n) SD.lum[k] = envoyer(&SD.cl[k]);
}
/* « feux » : des feux d'artifice, la nuit (« jour » : aussi le jour), derrière le héros, au-dessus des toits ; chacun monte, s'ouvre en
   boule, retombe et colore un peu le sol */
static void saisonFeux(void) {
    if (!SD.feux || C.interieur || (C.meteo[0] && strcmp(C.meteo, "neige"))) return;
    if (nuitFacteur() < .4f && !cJSON_IsTrue(cJSON_GetObjectItem(SD.feux, "jour"))) return;
    if (!SD.gerbe.n) { Constr c = {0};                       /* deux boules de petites perles, chacune avec sa traîne */
        for (int i = 0; i < 66; i++) { float u = 1 - 2 * (i % 44 + .5f) / 44, r = sqrtf(1 - u * u), a = i * 2.39996f, R = i < 44 ? 1 : .55f; V3 d = v3(cosf(a) * r, u, sinf(a) * r), e = vmul(d, R), w = vmul(vnorm(vcross(d, v3(.3f, 1, .2f))), .022f), f = vmul(d, R * .72f);
            cSphere(&c, transfo(e, v3(0, 0, 0), v3(.045f, .045f, .045f)), i < 44 ? v3(1, 1, 1) : v3(1, .96f, .8f), 1, 5, 3); cTri(&c, vsub(e, w), vadd(e, w), f, v3(.8f, .8f, .8f), 1); cTri(&c, vadd(e, w), vsub(e, w), f, v3(.8f, .8f, .8f), 1); }
        SD.gerbe = envoyer(&c); }
    int n = (int)clampf((float)jnum(SD.feux, "nombre", 3), 1, 8); float t = clampf((float)jnum(SD.feux, "taille", 1), .3f, 2.5f);
    V3 f = vsub(v3(ANH.x, hauteurSol(ANH.x, ANH.z) + 1, ANH.z), CAM); float loin = clampf(vlen(f), 2, 16); f = vnorm(f);      /* ANH : le héros (anime3d.h) */
    V3 co = vnorm(vcross(f, v3(0, 1, 0))), ha = vcross(co, f); float larg = .4663f * ECR_L / ECR_H;      /* .4663 = tan(25°), la moitié du champ de la caméra */
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glUseProgram(P3); glUniform1f(U3.brut, 1);      /* brut : ni brume ni nuit sur les étincelles */
    for (int i = 0; i < n; i++) {
        float T = TEMPS / 3.1f + i * (1.f / n + .13f), u = T - floorf(T); int k = (int)floorf(T); if (hachef(i, k, 221) < .15f) continue;
        float D = loin + 3 + 2 * hachef(i, k, 222);                        /* un point du haut de l'image, derrière le héros : toujours visible */
        V3 o = vadd(CAM, vmul(vadd(f, vadd(vmul(co, larg * 1.6f * (hachef(i, k, 223) - .5f)), vmul(ha, .4663f * (.58f + .24f * hachef(i, k, 224))))), D));
        V3 q = saisonTeinte(SD.feux, "couleurs", hachef(i, k, 225), v3(1, .85f, .4f)); float s, a = 1;
        if (u < .22f) { float m = u / .22f; o.y -= .25f * D * (1 - m) * (1 - m); s = .01f * D; a = .4f + .6f * m; }                 /* elle monte */
        else { float m = (u - .22f) / .78f; s = (1 - (1 - m) * (1 - m) * (1 - m)) * .14f * D * t; o.y -= m * m * .05f * D; a = clampf((1 - m) * 1.9f, 0, 1);
            if (OPT_LUMIERES) lumPosee((Lumiere){vadd(v3(ANH.x, hauteurSol(ANH.x, ANH.z) + 1, ANH.z), vmul(co, (hachef(i, k, 223) - .5f) * 8)), q, 7, .2f * a * clampf(m * 8, 0, 1), -1, 0, 0, 0, 0, 1}); }
        dessiner(&SD.gerbe, m4mul(m4trans(o), m4mul(m4rotY(k * 1.3f), m4echelle(v3(s, s, s)))), q.x, q.y, q.z, a);
    }
    glUniform1f(U3.brut, 0); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
/* les ampoules, à chaque image : deux groupes qui respirent à tour de rôle */
static void saisonDessiner(void) {
    if (C.interieur) return;
    int note = ECL.note; ECL.note = 0;                     /* pas d'ombre pour les ampoules */
    saisonFeux(); if (!SD.guir) { ECL.note = note; return; }
    int fixe = cJSON_IsFalse(cJSON_GetObjectItem(SD.guir, "clignote"));
    for (int k = 0; k < 2; k++) { float f = fixe ? 1 : .8f + .2f * sinf(TEMPS * 2.2f + k * PI); dessiner(&SD.lum[k], m4id(), f, f, f, 1); }
    ECL.note = note;
}
