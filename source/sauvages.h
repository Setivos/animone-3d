/* sauvages.h — les Animones sauvages qu'on voit vivre sur les cartes (demande de steve, 2026-12-22 : « je veux que l'on puisse attaquer
   les Animones qui marchent sur les cartes en marchant sur eux, ils peuvent tenter de s'enfuir »).
   Quelques-uns à la fois, tirés dans les rencontres de la carte (tirerRencontre, monde.h : mêmes chances, mêmes moments, même météo ;
   les hautes herbes gardent leurs rencontres surprises). Chacun vit selon son squelette (« habitat » de la fiche pour décider autrement) :
     - sol   : il se promène, s'arrête, repart ;
     - eau   : poissons et tentacules (et tout ce qui se pêche) nagent dans l'eau de la carte : du bord, ou en surfant ;
     - arbre : les oiseaux se posent dans les arbres, descendent picorer, s'envolent d'arbre en arbre ;
     - nuit  : les fantômes ne sortent que la nuit (et dans le noir des grottes).
   Le toucher lance le combat ; il est comme on le voyait : niveau, brillant, couleur, variante rare. Quand on approche, il nous voit
   (« ! ») : le timide détale (en courant on le rattrape), le curieux nous regarde. De dos, on s'approche bien plus près.
   Dort pendant les scénarios de test, sauf SVG.force (étape 93). */
#pragma once
#define MAX_SAUV 7
enum { HAB_SOL, HAB_EAU, HAB_ARBRE, HAB_NUIT };
enum { SV_CALME, SV_ALERTE, SV_REGARDE, SV_FUIT, SV_PERCHE, SV_VOL, SV_PART };
typedef struct {
    int on, esp, mode, niv, hab, etat, timide; Mon m;      /* m : seulement ce qui se voit (espèce, brillant, couleur, variante) */
    float x, z, y, angle, t, pause, taille, paix; V3 de, but; int ax, az, posera;   /* ax, az : son arbre ; posera : ce qu'il fera au bout du vol (SV_…), -1 : il fonce sur le joueur */
    Lecteur l; Allure al;
} Sauvage;
static struct { Sauvage s[MAX_SAUV]; float t, paix; int force, combat; } SVG = {.combat = -1};

static float svH(void) { return varAlea(10000) / 10000.f; }
static int sauvagesActifs(void) { return (!AUTOTEST || SVG.force) && C.nrenc > 0; }
static int habitatDe(const Espece *e, int mode) {
    static const char *N[4] = {"sol", "eau", "arbre", "nuit"};
    if (mode == 2) return HAB_EAU;
    for (int i = 0; i < 4; i++) if (!strcmp(e->habitat, N[i])) return i;
    if (!strcmp(e->squelette, "poisson") || !strcmp(e->squelette, "tentacules")) return HAB_EAU;
    return !strcmp(e->squelette, "oiseau") ? HAB_ARBRE : !strcmp(e->squelette, "fantome") ? HAB_NUIT : HAB_SOL;
}
static int svNoir(void) { return estNuit() || C.sombre || C.interieur || !strcmp(C.ambNom, "grotte") || !strcmp(C.ambNom, "abysses"); }
static int svDans(int x, int z) { return x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1; }
static int svEau(int x, int z) { return svDans(x, z) && C.bloque[z][x] == 2; }
static int svSol(int x, int z) { return svDans(x, z) && !C.bloque[z][x]; }
static int svLibre(const Sauvage *s, int x, int z) { return s->hab == HAB_EAU ? svEau(x, z) : svSol(x, z) && fabsf(hauteurNiv(C.niv[z][x]) - hauteurSol(s->x, s->z)) <= PAS_MAX; }
static int svOccupee(int x, int z) {      /* pas devant une porte, ni sur un habitant */
    for (int i = 0; i < C.npass; i++) if (abs(C.pass[i].x - x) + abs(C.pass[i].y - z) < 3) return 1;
    for (int i = 0; i < C.npnj; i++) if (abs((int)C.pnj[i].x - x) + abs((int)C.pnj[i].z - z) < 2) return 1;
    return 0;
}
static float svDist(const Sauvage *s) { return sqrtf((s->x - M.x) * (s->x - M.x) + (s->z - M.z) * (s->z - M.z)); }
static float svCime(int x, int z) { return hauteurSol(x + .5f, z + .5f) + C.cime[z][x] * .05f - .06f; }
/* un arbre où se poser, à portée de (x, z), pas trop près du joueur ; et une case libre à côté pour descendre */
static int svArbre(float x, float z, float dmax, int *ax, int *az) {
    for (int k = 0; k < 60; k++) {
        int cx = (int)floorf(x + (svH() * 2 - 1) * dmax), cz = (int)floorf(z + (svH() * 2 - 1) * dmax);
        if (!svDans(cx, cz) || C.cime[cz][cx] < 16) continue;
        if (fabsf(cx + .5f - M.x) + fabsf(cz + .5f - M.z) < 3.5f) continue;
        if (svSol(cx, cz + 1) || svSol(cx, cz - 1) || svSol(cx + 1, cz) || svSol(cx - 1, cz)) { *ax = cx; *az = cz; return 1; }
    }
    return 0;
}
static void svVoler(Sauvage *s, V3 but, int posera) { s->de = v3(s->x, s->y, s->z); s->but = but; s->posera = posera; s->etat = SV_VOL; s->t = 0; }
static V3 svBut(const Sauvage *s) {
    for (int k = 0; k < 16; k++) { float a = svH() * 2 * PI, d = 1.2f + svH() * 3.2f; int cx = (int)floorf(s->x + sinf(a) * d), cz = (int)floorf(s->z + cosf(a) * d);
        if (svLibre(s, cx, cz)) return v3(cx + .5f, 0, cz + .5f); }
    return v3(s->x, 0, s->z);
}
/* un nouvel Animone quelque part autour du joueur : 1 si on lui a trouvé une place */
static int sauvageNaitre(Sauvage *s, int esp, int niv, int mode) {
    memset(s, 0, sizeof *s); s->esp = esp; s->niv = niv; s->mode = mode; s->hab = habitatDe(&ESP[esp], mode);
    if (s->hab == HAB_EAU && mode != 2 && !strcmp(C.ambNom, "abysses")) s->hab = HAB_SOL;      /* au fond de la mer, on nage partout */
    if (s->hab == HAB_NUIT && !svNoir()) return 0;
    int ok = 0;
    if (s->hab == HAB_ARBRE) { if (svArbre(M.x, M.z, 11, &s->ax, &s->az)) { ok = 1; s->x = s->ax + .5f; s->z = s->az + .5f; s->y = svCime(s->ax, s->az); s->etat = SV_PERCHE; s->pause = 4 + svH() * 8; } }
    for (int k = 0; k < 80 && !ok; k++) {
        float a = svH() * 2 * PI, d = 4.5f + svH() * 9; int cx = (int)floorf(M.x + sinf(a) * d), cz = (int)floorf(M.z + cosf(a) * d);
        if (!(s->hab == HAB_EAU ? svEau(cx, cz) : svSol(cx, cz)) || svOccupee(cx, cz)) continue;
        if (s->hab != HAB_EAU && k < 40 && !C.herbe[cz][cx]) continue;          /* d'abord dans les hautes herbes */
        ok = 1; s->x = cx + .5f; s->z = cz + .5f;
    }
    if (!ok) return 0;
    s->on = 1; s->angle = svH() * 2 * PI; s->al.angle = s->angle; s->but = v3(s->x, 0, s->z); s->l = lecteurNeuf(); s->timide = svH() < .65f;
    if (s->etat != SV_PERCHE) { s->pause = svH() * 2; s->y = hauteurSol(s->x, s->z); }
    s->m.esp = esp; s->m.brillant = brillantTirage(mode); s->m.teinte = couleurTirage(); s->m.variante = varianteTirage();
    return 1;
}
static void svPartir(Sauvage *s) { s->etat = SV_PART; s->t = 0; }
/* un bout de fuite : à l'opposé du joueur, en contournant ce qui bloque */
static int svFuir(Sauvage *s, float v, float dt) {
    static const float ECART[9] = {0, .5f, -.5f, 1, -1, 1.6f, -1.6f, 2.2f, -2.2f};
    float a0 = atan2f(s->x - M.x, s->z - M.z);
    for (int k = 0; k < 9; k++) {
        float a = a0 + ECART[k], x = s->x + sinf(a) * .8f, z = s->z + cosf(a) * .8f;
        if (!svLibre(s, (int)floorf(x), (int)floorf(z))) continue;
        s->angle = angleVers(s->angle, a, clampf(dt * 9, 0, 1));
        float nx = s->x + sinf(a) * v * dt, nz = s->z + cosf(a) * v * dt; if (svLibre(s, (int)floorf(nx), (int)floorf(nz))) { s->x = nx; s->z = nz; }
        return 1;
    }
    return 0;                      /* coincé ! */
}
static void sauvageApres(int issue) { (void)issue; SVG.paix = 2.5f; SVG.combat = -1; }
static int sauvageRarete(void) {
    if (SVG.combat < 0) return 0;
    const Mon *m = &SVG.s[SVG.combat].m; B.sauvage.brillant = m->brillant; B.sauvage.teinte = m->teinte; B.sauvage.variante = m->variante; return 1;
}
static void sauvageAttaquer(Sauvage *s) {
    if (!P.n || premierDebout() < 0) return;
    M.versCombat = 1; M.fondu = 0; M.flash = .6f; RENC_MODE = s->mode == 1; SVG.combat = (int)(s - SVG.s);
    combatDemarrer(s->esp, diffNiveau(s->niv + ngBonus(1))); RENC_MODE = 0;
    B.apres = sauvageApres; SVG.combat = -1; s->on = 0;         /* vaincu, attrapé ou laissé : il n'est plus là au retour */
}
/* A devant lui (aussi quand les rencontres sont coupées dans les options) */
static int sauvageParler(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle);
    for (int i = 0; i < MAX_SAUV; i++) { Sauvage *s = &SVG.s[i]; if (!s->on || s->etat == SV_PART || s->etat == SV_VOL || s->etat == SV_PERCHE) continue;
        float dx = s->x - M.x, dz = s->z - M.z, d = svDist(s); if (d < 1.5f && (dx * fx + dz * fz) / (d + 1e-4f) > .3f) { sauvageAttaquer(s); return 1; } }
    return 0;
}
static void sauvagesCarte(void) { int f = SVG.force; memset(&SVG, 0, sizeof SVG); SVG.force = f; SVG.combat = -1; SVG.paix = 1.5f; }
static void sauvagesNaissances(float dt) {
    if ((SVG.t -= dt) > 0) return;
    SVG.t = 1.1f + svH();                 /* un à la fois : son modèle se lit à ce moment-là */
    int n = 0, libre = -1, veut = 4 + C.L * C.H / 400; if (veut > MAX_SAUV - 1) veut = MAX_SAUV - 1;
    for (int i = 0; i < MAX_SAUV; i++) if (SVG.s[i].on) n++; else libre = i;
    if (n >= veut || libre < 0) return;
    int mode = svH() < .35f ? 2 : svH() < .12f ? 1 : 0, esp, niv;
    if (!tirerRencontre(mode, &esp, &niv) && (mode == 0 || !tirerRencontre(mode = 0, &esp, &niv)) && !tirerRencontre(mode = 2, &esp, &niv)) return;
    sauvageNaitre(&SVG.s[libre], esp, niv, mode);
}
static void sauvagesMaj(float dt) {
    if (!sauvagesActifs()) return;
    if (SVG.paix > 0) SVG.paix -= dt;
    if (SVG.force != 2) sauvagesNaissances(dt);
    for (int i = 0; i < MAX_SAUV; i++) {
        Sauvage *s = &SVG.s[i]; if (!s->on) continue;
        Espece *e = &ESP[s->esp]; float d = svDist(s), v = 0;
        if (d > 24 || (s->hab == HAB_NUIT && !svNoir() && s->etat != SV_PART)) { if (d > 24) { s->on = 0; continue; } svPartir(s); }      /* le jour se lève : le fantôme s'efface */
        s->t += dt; if (s->paix > 0) s->paix -= dt;
        s->taille += clampf((s->etat == SV_PART ? 0 : 1) - s->taille, -dt * 2.5f, dt * 2);
        /* nous voit-il ? de face de plus loin, de dos à peine ; courir fait du bruit ; avec un Répulsif, tous nous évitent */
        float voit = (s->timide || P.repousse > 0 ? 3.6f : 2.6f) * (M.vitesse > 4.2f ? 1.4f : 1) * (P.repousse > 0 ? 1.5f : 1);
        if ((M.x - s->x) * sinf(s->angle) + (M.z - s->z) * cosf(s->angle) < 0) voit *= .5f;
        int fuit = s->timide || P.repousse > 0;
        switch (s->etat) {
        case SV_CALME: {
            if (d < voit && s->paix <= 0) { s->etat = SV_ALERTE; s->t = 0; sfx_pop(); break; }
            if (s->hab == HAB_ARBRE && s->t > 9) { int ax, az; if (svArbre(s->x, s->z, 6, &ax, &az)) { s->ax = ax; s->az = az; svVoler(s, v3(ax + .5f, svCime(ax, az), az + .5f), SV_PERCHE); break; } s->t = 0; }
            if (s->pause > 0) { s->pause -= dt; break; }
            float dx = s->but.x - s->x, dz = s->but.z - s->z, l = sqrtf(dx * dx + dz * dz);
            if (l < .1f) { s->pause = 1 + svH() * 3; s->but = svBut(s); break; }
            v = s->hab == HAB_EAU ? 1.3f : 1.f; float p = fminf(v * dt, l), nx = s->x + dx / l * p, nz = s->z + dz / l * p;
            s->angle = angleVers(s->angle, atan2f(dx, dz), clampf(dt * 6, 0, 1));
            if (svLibre(s, (int)floorf(nx), (int)floorf(nz))) { s->x = nx; s->z = nz; } else { s->but = svBut(s); v = 0; }
            break; }
        case SV_ALERTE:        /* « ! » : il se tourne vers nous */
            s->angle = angleVers(s->angle, atan2f(M.x - s->x, M.z - s->z), clampf(dt * 10, 0, 1));
            if (s->t > .45f) { s->t = 0; s->etat = fuit ? SV_FUIT : SV_REGARDE;
                if (fuit && s->hab == HAB_ARBRE) { int ax, az;      /* l'oiseau s'envole */
                    if (svArbre(s->x + (s->x - M.x) * 2, s->z + (s->z - M.z) * 2, 7, &ax, &az)) { s->ax = ax; s->az = az; svVoler(s, v3(ax + .5f, svCime(ax, az), az + .5f), SV_PERCHE); }
                    else svVoler(s, v3(s->x + (s->x - M.x) * 3, s->y + 6, s->z + (s->z - M.z) * 3), SV_PART); } }
            break;
        case SV_REGARDE:       /* un curieux : il nous attend */
            s->angle = angleVers(s->angle, atan2f(M.x - s->x, M.z - s->z), clampf(dt * 6, 0, 1));
            if (s->t > 3 || d > 5) { s->etat = SV_CALME; s->t = 0; s->paix = 4; }
            break;
        case SV_FUIT:
            v = 4.5f; if (!svFuir(s, v, dt)) v = 0;
            if (d > 7.5f) { s->etat = SV_CALME; s->t = 0; s->paix = 1; s->pause = 1; s->but = v3(s->x, 0, s->z); }
            else if (s->t > (s->hab == HAB_EAU ? 2.f : 4.5f)) svPartir(s);          /* il plonge, ou il disparaît dans les herbes */
            break;
        case SV_PERCHE:        /* dans son arbre ; on arrive au pied : il s'envole, ou il nous fonce dessus */
            if (d < 1.5f && s->paix <= 0 && SVG.paix <= 0) { int ax, az; s->paix = 2;
                if (!fuit) { sfx_pop(); svVoler(s, v3(M.x, M.y, M.z), -1); }
                else if (svArbre(s->x, s->z, 9, &ax, &az)) { s->ax = ax; s->az = az; svVoler(s, v3(ax + .5f, svCime(ax, az), az + .5f), SV_PERCHE); }
                break; }
            if ((s->pause -= dt) < 0 && d > 3.5f) { static const int V[4][2] = {{0, 1}, {1, 0}, {-1, 0}, {0, -1}}; int k0 = (int)(svH() * 4);      /* il descend picorer */
                for (int k = 0; k < 4; k++) { int cx = s->ax + V[(k0 + k) % 4][0], cz = s->az + V[(k0 + k) % 4][1];
                    if (svSol(cx, cz)) { svVoler(s, v3(cx + .5f, hauteurSol(cx + .5f, cz + .5f), cz + .5f), SV_CALME); break; } }
                s->pause = 5 + svH() * 8; }
            break;
        case SV_VOL: {
            if (s->posera < 0) s->but = v3(M.x, M.y + .2f, M.z);
            float l = vlen(vsub(s->but, s->de)), u = clampf(s->t * 4.2f / (l > .5f ? l : .5f), 0, 1); V3 p = vlerp(s->de, s->but, u);
            s->x = p.x; s->z = p.z; s->y = p.y + sinf(u * PI) * fminf(1.2f, l * .2f); v = 4;
            s->angle = angleVers(s->angle, atan2f(s->but.x - s->de.x, s->but.z - s->de.z), clampf(dt * 8, 0, 1));
            if (u >= 1) { s->t = 0; if (s->posera < 0) { s->etat = SV_REGARDE; sauvageAttaquer(s); return; }
                s->etat = s->posera; s->but = v3(s->x, 0, s->z); if (s->etat == SV_PERCHE) s->pause = 6 + svH() * 8; }
            break; }
        case SV_PART: if (s->taille <= .02f) { s->on = 0; continue; } break;
        }
        if (s->etat != SV_VOL && s->etat != SV_PERCHE) s->y = hauteurSol(s->x, s->z);
        const char *an = allureMaj(&s->al, e, v, s->angle, dt);
        if (d < 18) { lecteurJouer(&s->l, &espece(s->esp)->modele, an); lecteurAvancer(&s->l, dt); }
        /* on marche sur lui : le combat */
        if (OPT.rencontres && SVG.paix <= 0 && s->taille > .8f && s->etat != SV_PART && s->etat != SV_VOL && s->etat != SV_PERCHE && M.vitesse > .05f
            && !barqueTranquille() && d < (s->hab == HAB_EAU && !M.surf ? .95f : .5f + .18f * e->echelle) && fabsf(s->y - M.y) < 1) { sauvageAttaquer(s); return; }
    }
}
static void sauvagesDessiner(void) {
    if (!sauvagesActifs()) return;
    for (int i = 0; i < MAX_SAUV; i++) {
        Sauvage *s = &SVG.s[i]; if (!s->on || s->taille <= .02f) continue;
        V3 p = v3(s->x, s->y, s->z); float dc = vlen(vsub(p, CAM)); if (dc > 26) continue;
        if (!boiteVisible(v3(p.x - .8f, p.y - .4f, p.z - .8f), v3(p.x + .8f, p.y + 2.2f, p.z + .8f))) continue;
        Espece *e = espece(s->esp); float k = .62f * e->echelle * s->taille, haut = 0;
        M4 a = s->hab == HAB_EAU ? m4trans(v3(0, -.24f + .05f * sinf(TEMPS * 2 + i), 0)) : s->etat == SV_VOL || s->etat == SV_PERCHE ? m4id() : allureMatrice(&s->al, e, &haut);   /* dans l'eau, à moitié caché */
        dessinerMon(&s->m, e, m4mul(m4trans(p), m4mul(m4rotY(s->angle), m4mul(a, m4echelle(v3(k, k, k))))), &s->l, lodPourDistance(dc), 1, 1, 1, 1);
        if (s->hab != HAB_EAU && s->etat != SV_PERCHE) dessinerOmbre(v3(s->x, s->etat == SV_VOL ? hauteurSol(s->x, s->z) : s->y, s->z), .28f * s->taille * (1 - clampf(haut, 0, 1) * .3f));
        if (s->etat == SV_ALERTE) exclamation(vadd(p, v3(0, haut + 1.25f * k + .35f, 0)));
        if (s->m.brillant || s->m.variante) {      /* un rare : des éclats, on le repère de loin */
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
            for (int q = 0; q < 3; q++) { float ph = TEMPS * 1.4f + q * 2.1f; V3 c = s->m.brillant ? v3(1.7f, 1.5f, .7f) : v3(1.2f, 1.1f, 1.8f);
                fx(FXM_ETOILE, vadd(p, v3(sinf(ph) * .45f, haut + .2f + .5f * fmodf(ph * .3f, 1), cosf(ph) * .45f)), vk(.05f), ph, ph * .7f, c, .5f + .5f * sinf(ph * 2.3f)); }
            glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        }
        if (s->etat == SV_PART || s->taille < .95f) for (int q = 0; q < 5; q++) { float an = q * 1.257f, r = (1 - s->taille) * .7f;   /* un petit nuage quand il arrive ou s'en va */
            fx(FXM_BOULE, vadd(p, v3(sinf(an) * r, .15f + r * .4f, cosf(an) * r)), vk(.13f * s->taille), 0, 0, s->hab == HAB_EAU ? v3(.75f, .9f, 1) : v3(.95f, .93f, .86f), 1); }
    }
}

/* ---- les Animones des villages et des clairières (promeneurs.h) : A devant l'un d'eux, on peut le défier (pas en marchant dessus : on serait sans cesse en combat au village) */
static int DEFI_PROM = -1;
static void promeneurChoix(int c) {
    int i = DEFI_PROM; DEFI_PROM = -1; if (i < 0 || i >= NPROM || c == 2) return;
    Promeneur *p = &PROM[i];
    if (c == 1) { char b[120]; snprintf(b, sizeof b, "%s ferme les yeux de bonheur.", ESP[p->esp].nom); dire(b); p->pause = 3; lecteurRelancer(&p->l, &espece(p->esp)->modele, "saut-de-joie"); return; }
    int f = premierDebout(); if (f < 0) return;
    int esp = p->esp, niv = P.equipe[f].niv - 1 - varAlea(3); PROM[i] = PROM[--NPROM];
    M.versCombat = 1; M.fondu = 0; M.flash = .6f; combatDemarrer(esp, niv < 2 ? 2 : niv > 40 ? 40 : niv); B.apres = sauvageApres;
}
static int promeneurParler(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle);
    for (int i = 0; i < NPROM; i++) if (!PROM[i].res) {
        float dx = PROM[i].x - M.x, dz = PROM[i].z - M.z, d = sqrtf(dx * dx + dz * dz); if (d >= 1.5f || (dx * fx + dz * fz) / (d + 1e-4f) <= .3f) continue;
        static const char *CH[3] = {"Le défier", "Le caresser", "Le laisser"}; char b[120]; snprintf(b, sizeof b, "Un %s en liberté te regarde.", ESP[PROM[i].esp].nom);
        DEFI_PROM = i; PROM[i].pause = 6; PROM[i].but = v3(PROM[i].x, 0, PROM[i].z); PROM[i].angle = atan2f(-dx, -dz); vieQuestion(b, CH, 3, promeneurChoix);
        return 1;
    }
    return 0;
}
