/* jeux_course.h — la course d'Animone (jeux3d.h) : un circuit en boucle (jeux3d.json → course → circuit : des points, le premier est la ligne de départ),
   des obstacles placés en % du tour, trois rivaux. L'Animone court tout seul : gauche / droite pour se placer, A pour sauter, Y pour foncer avec les
   baies ramassées. « allures » : ce que vaut chaque squelette (en %) ; l'oiseau passe au-dessus des haies, le serpent dessous, le poisson file dans les flaques… */
#pragma once
#define CR_PAS 16                 /* points de la courbe entre deux points du circuit (pareil dans tools/jeux3d.py et atelier3d/jeux3d.js) */
#define CR_PMAX 40
#define CR_OMAX 60
#define CR_GRAV 11.f
enum { OB_HAIE, OB_SOUCHE, OB_FLAQUE, OB_TAPIS, OB_BAIE, OB_N };
static const char *OB_ID[OB_N] = {"haie", "souche", "flaque", "tapis", "baie"};
static const float OB_R[OB_N] = {.72f, .55f, .78f, .72f, .62f};              /* jusqu'où il touche, à gauche et à droite */
typedef struct { float vitesse, depart, virage, saut, freine[OB_N]; } CrAllure;    /* freine : ce qui reste de la vitesse (%) sur la haie, la souche, la flaque ; le tapis pousse */
typedef struct { JxAni a; char nom[32]; CrAllure al; float s, d, v, vd, y, vy, lent, lentK, turbo, turboK, force, temps, humeur; int elan, baies, rang, touches, sautes; V3 p; float angle; } Coureur;
static struct {
    V3 pt[CR_PMAX * CR_PAS + 1]; float cum[CR_PMAX * CR_PAS + 1]; int n; float L, R; char carte[48];     /* la boucle, sa longueur, la demi-largeur */
    struct { int sorte; float s, d; } ob[CR_OMAX]; int nob; float prise[CR_OMAX][2];                      /* une baie prise repousse */
    Coureur c[4]; int nc, tours, arrives; float t, zoom; V3 heros; float herosA;
} CR;

static void courseCourbe(void) {
    cJSON *j = jxDe(JC_COURSE), *ci = cJSON_GetObjectItem(j, "circuit"), *pp = cJSON_GetObjectItem(ci, "points"), *o; int n = cJSON_GetArraySize(pp); if (n > CR_PMAX) n = CR_PMAX;
    memset(&CR, 0, sizeof CR); snprintf(CR.carte, sizeof CR.carte, "%s", jstr(j, "carte", "")); CR.R = clampf(jxN(ci, "largeur", 4) / 2, 1, 5); if (n < 4) return;
    float P2[CR_PMAX][2]; for (int i = 0; i < n; i++) for (int k = 0; k < 2; k++) { cJSON *v = cJSON_GetArrayItem(cJSON_GetArrayItem(pp, i), k); P2[i][k] = v ? (float)v->valuedouble : 0; }
    for (int i = 0; i < n; i++) for (int q = 0; q < CR_PAS; q++) { float t = q / (float)CR_PAS, r[2];      /* Catmull-Rom : la courbe passe par chaque point */
        for (int k = 0; k < 2; k++) { float a = P2[(i + n - 1) % n][k], b = P2[i][k], c = P2[(i + 1) % n][k], d = P2[(i + 2) % n][k]; r[k] = .5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t); }
        CR.pt[CR.n++] = v3(r[0], 0, r[1]); }
    CR.pt[CR.n] = CR.pt[0]; for (int i = 0; i < CR.n; i++) CR.cum[i + 1] = CR.cum[i] + vlen(vsub(CR.pt[i + 1], CR.pt[i])); CR.L = CR.cum[CR.n];
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(ci, "obstacles")) if (CR.nob < CR_OMAX && cJSON_GetArraySize(o) >= 3) { const char *id = cJSON_GetStringValue(cJSON_GetArrayItem(o, 0));
        for (int k = 0; k < OB_N; k++) if (id && !strcmp(id, OB_ID[k])) { CR.ob[CR.nob].sorte = k; CR.ob[CR.nob].s = clampf((float)cJSON_GetArrayItem(o, 1)->valuedouble, 0, 99.9f) * CR.L / 100; CR.ob[CR.nob++].d = clampf((float)cJSON_GetArrayItem(o, 2)->valuedouble, -1, 1) * (CR.R - .5f); } }
}
/* la place à s mètres du départ, à d mètres du milieu (à droite de la course si d > 0) ; *angle : le sens de la course */
static V3 courseEn(float s, float d, float *angle) {
    if (CR.n < 4) { if (angle) *angle = 0; return v3(0, 0, 0); }
    s = fmodf(s, CR.L); if (s < 0) s += CR.L;
    int a = 0, b = CR.n; while (b - a > 1) { int m = (a + b) / 2; if (CR.cum[m] <= s) a = m; else b = m; }
    float t = (s - CR.cum[a]) / fmaxf(CR.cum[a + 1] - CR.cum[a], 1e-4f); V3 p = vlerp(CR.pt[a], CR.pt[a + 1], t);
    V3 u = vsub(CR.pt[a + 1], CR.pt[a]), w = vsub(CR.pt[(a + 2) % CR.n], CR.pt[(a + 1) % CR.n]); u = vnorm(vlerp(u, w, t));
    if (angle) *angle = atan2f(u.x, u.z);
    p.x -= u.z * d; p.z += u.x * d; p.y = hauteurSol(p.x, p.z); return p;
}
static float ecartAngle(float a, float b) { float d = fmodf(b - a, 2 * PI); if (d > PI) d -= 2 * PI; if (d < -PI) d += 2 * PI; return d; }
static CrAllure courseAllure(int esp) {
    cJSON *a = cJSON_GetObjectItem(cJSON_GetObjectItem(jxDe(JC_COURSE), "allures"), ESP[esp].squelette); CrAllure r;
    r.vitesse = jxN(a, "vitesse", 100); r.depart = jxN(a, "depart", 100); r.virage = jxN(a, "virage", 100); r.saut = jxN(a, "saut", 100);
    static const float DEF[4] = {50, 35, 70, 150}; for (int k = 0; k < 4; k++) r.freine[k] = jxN(a, OB_ID[k], DEF[k]); r.freine[OB_BAIE] = 100; return r;
}
static void courseDebut(void) {
    cJSON *j = jxDe(JC_COURSE); courseCourbe(); CR.tours = (int)clampf(jxN(j, "tours", 2), 1, 9); JX.reste = 0;
    CR.nc = 1 + (int)clampf(jxN(j, "rivaux", 3), 0, 3); cJSON *l = cJSON_GetObjectItem(j, "coureurs"); int nl = cJSON_GetArraySize(l), pris[4] = {-1, -1, -1, -1};
    float force = jxL(j, "force", JX.niv, 90);
    for (int i = 0; i < CR.nc; i++) { Coureur *c = &CR.c[i];
        if (!i) { jxAniPoser(&c->a, JX.mon, 0); snprintf(c->nom, sizeof c->nom, "%s", P.equipe[JX.mon].surnom); }
        else { int e = -1; for (int k = 0; k < 40 && nl; k++) { const char *id = cJSON_GetStringValue(cJSON_GetArrayItem(l, (int)(jxAlea() * nl))); e = espIdx(id ? id : ""); int deja = e == CR.c[0].a.esp; for (int q = 1; q < i; q++) deja |= pris[q] == e; if (e >= 0 && !deja) break; }
            if (e < 0) e = (i * 37) % NESP; pris[i] = e; jxAniPoser(&c->a, -1, e); snprintf(c->nom, sizeof c->nom, "%s", ESP[e].nom); }
        c->al = courseAllure(c->a.esp); c->force = i ? force * (1.015f - .02f * i) : 100; c->humeur = jxAlea() * 6;
        c->d = (CR.nc > 1 ? (i - (CR.nc - 1) * .5f) / (CR.nc - 1) * 2 : 0) * (CR.R - .75f); if (i == 0) c->d = (CR.nc > 1 ? -.33f : 0) * (CR.R - .75f); else if (i == 1) c->d = -(CR.R - .75f); c->s = 0; c->rang = i + 1; }
    CR.heros = courseEn(3.5f, -(CR.R + .9f), &CR.herosA); CR.herosA += PI / 2 * -1;      /* le héros encourage, au bord de la piste */
    musiqueMoment("course", SONG_ROUTE);
}
/* ce qui touche un obstacle : a-t-on sauté, vole-t-on ? */
static void courseToucher(Coureur *c, int k, int moi) {
    int so = CR.ob[k].sorte; float f = c->al.freine[so]; V3 p = c->p;
    switch (so) {
    case OB_HAIE: case OB_SOUCHE:
        if (c->y > (so == OB_HAIE ? .38f : .42f)) { c->sautes++; if (moi) { c->elan += 0; naturePoussiere(p, v3(1, 1, 1), .3f); } return; }
        if (f >= 99) return;
        c->v *= f / 100; c->lent = .45f; c->lentK = .8f; c->touches++; jxAniFaire(&c->a, "coup-recu", .45f);
        for (int i = 0; i < 6; i++) particule(1, vadd(p, v3(jxAlea() - .5f, .3f + jxAlea() * .3f, jxAlea() - .5f)), v3((jxAlea() - .5f) * 2, 1.2f, (jxAlea() - .5f) * 2), .5f, .06f, .1f, so == OB_HAIE ? v3(.5f, .75f, .4f) : v3(.75f, .55f, .35f), .9f);
        if (moi) { sfx_miss(); vibrer(.6f, .18f); jxMot("Aïe !", 0xffa08a, .6f); } break;
    case OB_FLAQUE:
        if (c->y > .12f) return;
        natureEclabousser(vadd(p, v3(0, .05f, 0)), 1, 0); if (moi) sfx_eau();
        if (f > 101) { c->turbo = .9f; c->turboK = f / 100; if (moi) jxMot("Plouf ! Ça file !", 0x9fe0ff, .7f); } else if (f < 99) { c->lent = .8f; c->lentK = f / 100; } break;
    case OB_TAPIS: if (c->y > .3f) return; c->turbo = 1.1f; c->turboK = f / 100; if (moi) { sfx_run(); jxMot("Zoum !", 0xffc05e, .6f); } break;
    case OB_BAIE: if (c->y > 1.2f || TEMPS < CR.prise[k][moi]) return; CR.prise[k][moi] = TEMPS + 4; c->baies++; if (c->elan < 3) c->elan++; if (moi) sfx_item(); break;
    }
}
static void courseSauter(Coureur *c, int moi) { if (c->y > .01f || c->vy > 0) return; c->vy = 4.1f * sqrtf(clampf(c->al.saut, 40, 250) / 100); if (moi) sfx_pop(); }
static void courseElan(Coureur *c, int moi) { if (c->elan < 1 || c->turbo > .4f) return; c->elan--; c->turbo = 1.f; c->turboK = 1.42f; if (moi) { sfx_run(); vibrer(.3f, .12f); } }
static void courseMaj(float dt) {
    if (CR.n < 4) { jxQuitter(); infoBreve("Le circuit a besoin d'au moins 4 points."); return; }
    int jeu = JX.etat == JX_JEU; float base = jxN(jxDe(JC_COURSE), "vitesse", 7), but = CR.L * CR.tours; if (dt > .05f) dt = .05f; if (jeu) CR.t += dt;
    for (int i = 0; i < CR.nc; i++) { Coureur *c = &CR.c[i]; int moi = i == 0, fini = c->temps > 0; float dir = 0, voulu = 0, s0 = c->s;
        if (dt > 0 && (jeu || JX.etat == JX_FIN)) {
            if (moi && jeu && !fini) { dir = JE.mx; if (JE.a) courseSauter(c, 1); if (JE.y || (JE.dir == 3 && c->elan)) courseElan(c, 1); voulu = 1; }
            else if (fini) voulu = c->s < but + 5 + i * 1.6f ? .45f : 0;
            else if (jeu || !fini) {               /* un rival : il regarde l'obstacle d'après */
                voulu = 1; int pr = -1; float dp = 8.5f, vise = c->d + sinf(CR.t * .7f + c->humeur) * .25f; float adroit = clampf((c->force - 70) / 32, .2f, 1);
                for (int k = 0; k < CR.nob; k++) { float e = fmodf(CR.ob[k].s - fmodf(c->s, CR.L) + CR.L, CR.L); if (e < dp && e > .2f && (CR.ob[k].sorte < OB_TAPIS ? fabsf(CR.ob[k].d - c->d) < OB_R[CR.ob[k].sorte] + .35f : fabsf(CR.ob[k].d - c->d) < 1.8f * adroit && TEMPS > CR.prise[k][0])) { dp = e; pr = k; } }
                if (pr >= 0) { int so = CR.ob[pr].sorte; float f = c->al.freine[so], cote = CR.ob[pr].d;
                    if (so >= OB_TAPIS || f > 101) vise = cote;
                    else if (f < 99) { vise = cote + (c->d > cote || cote < -.6f ? 1 : -1) * (OB_R[so] + .4f); if (fabsf(vise) > CR.R - .35f) vise = c->d;
                        if (so != OB_FLAQUE && dp < c->v * .3f + .1f && dp > c->v * .12f && fabsf(cote - c->d) < OB_R[so] + .1f && fmodf(CR.ob[pr].s * 7.3f + c->humeur * 3 + floorf(c->s / CR.L) * 1.7f, 1) < .35f + .62f * adroit) courseSauter(c, 0); } }
                for (int k = 0; k < CR.nc; k++) if (k != i && fabsf(CR.c[k].d - c->d) < .75f && CR.c[k].s - c->s > .2f && CR.c[k].s - c->s < 2.2f) vise = c->d + (c->d < CR.c[k].d ? -1 : 1);
                dir = clampf((clampf(vise, -CR.R + .4f, CR.R - .4f) - c->d) * 1.6f, -1, 1);
                if (c->elan && fmodf(CR.t + c->humeur, 3) < dt * 2) courseElan(c, 0);
            }
            float a0, a1; courseEn(c->s, 0, &a0); courseEn(c->s + 2.2f, 0, &a1); float courbe = ecartAngle(a0, a1) / 2.2f;       /* > 0 : la piste tourne à gauche (vers les z -) */
            float vmax = base * c->al.vitesse / 100 * c->force / 100 * voulu;
            if (!moi && jeu) vmax *= 1 + clampf((CR.c[0].s - c->s) * .006f, -.05f, .07f);                    /* on reste groupés : la course est plus drôle */
            if (moi) vmax *= 1 + clampf((ESP[c->a.esp].vit - 60) / 60.f * .02f, -.02f, .03f);
            if (c->lent > 0) { c->lent -= dt; vmax *= c->lentK; } if (c->turbo > 0) { c->turbo -= dt; vmax *= c->turboK; }
            if (fabsf(c->d) > CR.R - .2f) vmax *= .72f;                                                       /* dans l'herbe */
            vmax *= 1 - clampf(fabsf(courbe) * (130 - c->al.virage) * .006f, 0, .22f);
            c->v += clampf(vmax - c->v, -dt * 9, dt * (c->turbo > 0 ? 16 : 6.5f * c->al.depart / 100));
            c->vd += (dir * (2.6f + c->al.virage * .012f) - c->vd) * clampf(dt * (4 + c->al.virage * .05f), 0, 1);
            c->d += (c->vd * clampf(c->v / 3, 0, 1) + courbe * c->v * c->v * .016f * (150 - c->al.virage) / 60) * dt; c->d = clampf(c->d, -CR.R - .35f, CR.R + .35f);
            c->s += c->v * dt;
            if (c->y > 0 || c->vy > 0) { float g = c->vy < 0 && c->al.saut >= 150 ? CR_GRAV * .5f : CR_GRAV; c->vy -= g * dt; c->y += c->vy * dt; if (c->y <= 0) { c->y = c->vy = 0; naturePoussiere(c->p, v3(.85f, .7f, .5f), .5f); } }
            for (int k = 0; k < i; k++) { Coureur *q = &CR.c[k]; float ds = c->s - q->s, dd = c->d - q->d; if (fabsf(ds) < .7f && fabsf(dd) < .62f) { float pousse = (.62f - fabsf(dd)) * .5f * (dd < 0 ? -1 : 1); c->d += pousse; q->d -= pousse; } }
        }
        float ang; c->p = courseEn(c->s, c->d, &ang); c->angle = angleVers(c->angle, ang - c->vd * .13f, dt > 0 ? clampf(dt * 10, 0, 1) : 1);
        if (!fini && dt > 0) for (int k = 0; k < CR.nob; k++) { float a = fmodf(s0, CR.L), e = CR.ob[k].s - a; if (e < 0) e += CR.L; if (e < c->s - s0 && fabsf(CR.ob[k].d - c->d) < OB_R[CR.ob[k].sorte]) courseToucher(c, k, moi); }
        if (!fini && c->s >= but) { c->temps = CR.t; c->rang = ++CR.arrives; if (c->a.animT <= 0) jxAniFaire(&c->a, "saut-de-joie", 1.4f); }
        if (moi && !fini && floorf(c->s / CR.L) > floorf(s0 / CR.L) && c->s < but) { char b[40]; int r = CR.tours - (int)(c->s / CR.L); if (r == 1) snprintf(b, sizeof b, "Dernier tour !"); else snprintf(b, sizeof b, "Encore %d tours !", r); jxMot(b, 0xffe07a, 1.1f); sfx_level(); }
        if (c->turbo > 0 && dt > 0 && c->y < .1f && jxAlea() < .5f) naturePoussiere(vadd(c->p, v3(-sinf(ang) * .3f, 0, -cosf(ang) * .3f)), v3(1, .85f, .5f), .6f);
        jxAniMaj(&c->a, dt > 0 ? c->v : 0, c->angle, dt > 0 ? dt : 1 / 60.f);
    }
    for (int i = 0; i < CR.nc; i++) if (!CR.c[i].temps) { int r = CR.arrives + 1; for (int k = 0; k < CR.nc; k++) if (k != i && !CR.c[k].temps && CR.c[k].s > CR.c[i].s) r++; CR.c[i].rang = r; }
    Coureur *c = &CR.c[0]; float a; V3 av, p = courseEn(c->s, c->d * .7f, &a); courseEn(c->s + 1.2f, 0, &a); av = v3(sinf(a), 0, cosf(a));
    CR.zoom += ((c->turbo > 0 ? 1.f : 0) - CR.zoom) * clampf(dt * 4, 0, 1);
    if (JX.etat == JX_FIN || c->temps) { float t = TEMPS * .25f; jxCamera(vadd(c->p, v3(sinf(a + 2.6f + sinf(t) * .3f) * 3.6f, 1.7f, cosf(a + 2.6f + sinf(t) * .3f) * 3.6f)), vadd(c->p, v3(0, .55f, 0)), 2, dt); }
    else jxCamera(vadd(p, vadd(vmul(av, -(4.4f + CR.zoom * .8f)), v3(0, 2.5f, 0))), vadd(p, vadd(vmul(av, 2.6f), v3(0, .5f, 0))), dt > 0 ? 7 : 0, dt);
    M.x = c->p.x; M.z = c->p.z; M.y = c->p.y; M.caseX = (int)floorf(M.x); M.caseZ = (int)floorf(M.z);          /* les ombres, le vent et le brouillard suivent l'Animone */
    persoTenir(&JOUEUR, c->temps ? (c->rang == 1 ? GE_VICTOIRE : GE_APPLAUDIR) : JX.etat == JX_DEPART ? GE_SALUER : GE_JOIE);
    if (!jeu) return;
    if (c->temps || CR.t > 240) {
        static const int PL[4] = {650, 450, 300, 100}; int rang = c->temps ? c->rang : CR.nc; float moy = but / (base * .95f);
        int score = PL[clampf(rang - 1, 0, 3) > 0 ? rang - 1 : 0] + (int)(clampf((moy * 1.25f - CR.t) * 12, 0, 250)) + (c->baies * 5 > 100 ? 100 : c->baies * 5);
        snprintf(JX.detail, sizeof JX.detail, "%s en %d:%04.1f, %d baies, %d obstacles touchés", rang == 1 ? "Premier" : rang == 2 ? "Deuxième" : rang == 3 ? "Troisième" : "Quatrième", (int)CR.t / 60, fmodf(CR.t, 60), c->baies, c->touches);
        jxFinir(score, rang == 1 ? 3 : rang == 2 ? 2 : rang == 3 ? 1 : 0); if (rang == 1) setSong(SONG_VICTOIRE);
    }
}
/* l'arche de départ : toujours là, sur la carte du circuit */
static void courseArche(void) {
    static char carte[48]; static V3 p; static float a; cJSON *j = jxDe(JC_COURSE); if (strcmp(jstr(j, "carte", ""), C.id)) { carte[0] = 0; return; }
    if (JX.jeu == JC_COURSE && jeux3dEnJeu()) { p = courseEn(0, 0, &a); snprintf(carte, sizeof carte, "%s", C.id); }
    else if (strcmp(carte, C.id)) { courseCourbe(); if (CR.n < 4) return; p = courseEn(0, 0, &a); snprintf(carte, sizeof carte, "%s", C.id); }
    if (JX.jeu == JC_COURSE && jeux3dEnJeu()) { V3 d = vsub(p, CAM); d.y = 0; if (vlen(d) < 3.4f) return; }      /* la caméra passe dessous : la banderole cacherait tout */
    jxPoser("arche-depart", p, a, 1);
}
static void courseDessiner3D(void) {
    char nom[24]; for (int k = 0; k < CR.nob; k++) { float a; V3 p = courseEn(CR.ob[k].s, CR.ob[k].d, &a); int so = CR.ob[k].sorte; if (vlen(vsub(p, CAM)) > 28) continue;
        snprintf(nom, sizeof nom, "course-%s", OB_ID[so]);
        if (so == OB_BAIE) { float r = TEMPS - CR.prise[k][1], e = CR.prise[k][1] > 0 ? clampf(r * 3, 0, 1) : 1; if (e > 0) { jxPoser(nom, vadd(p, v3(0, .22f + sinf(TEMPS * 3 + k) * .06f, 0)), TEMPS * 1.6f + k, 1.25f * e); dessinerOmbre(p, .16f); } }
        else jxPoser(nom, vadd(p, v3(0, .015f, 0)), so == OB_FLAQUE ? k : a, so == OB_HAIE ? 1.05f : 1); }
    for (int i = 0; i < CR.nc; i++) { Coureur *c = &CR.c[i]; jxAniDessiner(&c->a, vadd(c->p, v3(0, c->y, 0)), c->angle, .8f, c->p.y); }
    CR.heros.y = hauteurSol(CR.heros.x, CR.heros.z); joueurDessiner(CR.heros, atan2f(CR.c[0].p.x - CR.heros.x, CR.c[0].p.z - CR.heros.z), 0); dessinerOmbre(CR.heros, .26f);
}
static void courseDessiner2D(void) {
    char b[60]; Coureur *c = &CR.c[0]; if (JX.etat == JX_FIN) return;
    /* la carte du circuit, en petit */
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f; for (int i = 0; i < CR.n; i++) { x0 = fminf(x0, CR.pt[i].x); x1 = fmaxf(x1, CR.pt[i].x); z0 = fminf(z0, CR.pt[i].z); z1 = fmaxf(z1, CR.pt[i].z); }
    float e = fminf(190 / fmaxf(x1 - x0, 1), 140 / fmaxf(z1 - z0, 1)), ox = 1140 - (x0 + x1) / 2 * e, oy = 110 - (z0 + z1) / 2 * e;
    vRectR(1025, 18, 230, 184, 26, C4(0x6b4229, .75f)); vRectR(1030, 23, 220, 174, 22, C4(0xc9e8b0, .92f));
    for (int k = 0; k < 2; k++) for (int i = 0; i < CR.n; i += 3) vDisque(ox + CR.pt[i].x * e, oy + CR.pt[i].z * e, k ? 5.5f : 7.5f, C4(k ? 0xf3dcae : 0x9a7a4a, 1));
    { float a; V3 p = courseEn(0, 0, &a); vRect(ox + p.x * e - 2, oy + p.z * e - 9, 4, 18, C4(0xffffff, 1)); }
    for (int i = CR.nc - 1; i >= 0; i--) { float x = ox + CR.c[i].p.x * e, y = oy + CR.c[i].p.z * e; vDisque(x, y, i ? 12 : 15, C4(i ? 0x6b4229 : 0xe8642c, 1)); vDisque(x, y, i ? 10 : 12, C4(0xfffaf0, 1)); vAnimone(CR.c[i].a.esp, x, y + (i ? 11 : 14), i ? 22 : 28, 1); }
    int tour = (int)(clampf(c->s, 0, CR.L * CR.tours - .1f) / CR.L) + 1; snprintf(b, sizeof b, "Tour %d / %d", tour, CR.tours); vPastille(b, 640, 44, 30, 0xfff6e6);
    static const char *RG[4] = {"1er", "2e", "3e", "4e"}; static const unsigned RC_[4] = {0xffd45e, 0xdfe6f0, 0xf0b98a, 0xffffff}; vTitre(RG[c->rang > 4 ? 3 : c->rang - 1], TACTILE ? 250 : 96, 66, 68, RC_[c->rang > 4 ? 3 : c->rang - 1]);
    float bx = 640 - 62; vRectR(bx - 40, 640, 204, 62, 31, C4(0x6b4229, .75f)); for (int k = 0; k < 3; k++) { vDisque(bx + k * 62, 671, 24, C4(0xfff0d8, k < c->elan ? 1 : .4f)); if (k < c->elan) jxIcone("course-baie", bx + k * 62, 680, 34, TEMPS + k); }
    if (c->elan && !TACTILE && JX.etat == JX_JEU) vTexte("Y : foncer !", 640, 622, 22 + 1.5f * sinf(TEMPS * 6), 0xfffaf0);
    snprintf(b, sizeof b, "%d:%04.1f", (int)CR.t / 60, fmodf(CR.t, 60)); vTexte(b, 640, 84, 22, 0xfffaf0);
    jxBoutonsDessiner("Saut", "Élan");
}
