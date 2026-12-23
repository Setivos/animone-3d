/* peche.h — la pêche, comme Animone 2D : face à l'eau (A), on lance la ligne, on attend que ça morde (vite, A !), puis on ferre :
   une aiguille va et vient, il faut appuyer quand elle est dans la zone verte, 3 fois, avant que le poisson ne file 3 fois.
   Plus l'Animone est rare, plus la zone est petite et l'aiguille rapide. Parfois, au bout de la ligne : un objet.
   Le héros pêche pour de vrai (demande de steve, 2026-12-22) : il lance (GE_LANCE_LIGNE), attend, sursaute, mouline penché en arrière, puis
   sort l'Animone de l'eau (PE_SORT) ou baisse la tête ; la canne (peCanne) est dans sa main droite et plie quand ça tire.
   Les Animones pêchés sont les rencontres « eau » de la carte (moment RM_PECHE). */
#pragma once

enum { PE_RIEN, PE_ATTENTE, PE_TOUCHE, PE_FERRER, PE_SORT };      /* PE_SORT : l'Animone bondit hors de l'eau, juste avant le combat */
static struct { int etat, reussis, rates, rare, objet, esp, niv, fa; float t, attente, aiguille, sens, vitesse, zone, zoneL, flash; Lecteur lect; V3 bouchon; char msg[120]; } PE;
static const char *PECHE_OBJETS[] = {"baie-douce", "bulle", "super-bulle", "biscuit-calin", "grande-baie"};
static Mesh BOUCHON_M, FIL_M, CANNE_M[3], ROND_M;
static V3 CANNE_BOUT;            /* le bout de la dernière canne dessinée */
/* les poissons de saison (faune.h) : PE.fa = celui qui va mordre, -1 : un Animone ou un objet */
static int faunePecheIci(int x, int z); static int faunePecher(int x, int z, int animones); static int fauneRare(int e); static void faunePrendre(int e, const char *verbe);
static float fauneSaut(int e, V3 p, float angle, float k); static void fauneOmbre(int e, V3 bouchon, float t, float pres);
static float frand01(void) { return (float)rand() / (float)RAND_MAX; }
static int pecheActive(void) { return PE.etat != PE_RIEN; }
/* la canne : la poignée et le moulinet, puis des morceaux de plus en plus fins ; faite à la première image */
static void canneFaire(void) {
    if (FIL_M.n) return;
    Constr c = {0}; V3 bois = couleurHex("#a8703c"), noir = couleurHex("#3a3340");
    cTronc(&c, transfo(v3(0, -.02f, 0), v3(0, 0, 0), v3(1, .3f, 1)), .02f, .017f, couleurHex("#e2b987"), 0, 8);
    cSphere(&c, transfo(v3(0, -.17f, 0), v3(0, 0, 0), v3(.024f, .02f, .024f)), noir, .3f, 8, 5);
    cTronc(&c, transfo(v3(0, .15f, 0), v3(0, 0, 0), v3(1, .04f, 1)), .021f, .021f, couleurHex("#d8dde6"), .5f, 8);
    cTronc(&c, transfo(v3(0, .08f, .055f), v3(0, 0, 90), v3(1, .06f, 1)), .042f, .042f, couleurHex("#e8642c"), .3f, 12);
    cTronc(&c, transfo(v3(.04f, .08f, .055f), v3(0, 0, 90), v3(1, .02f, 1)), .05f, .05f, noir, .4f, 12);
    CANNE_M[0] = envoyer(&c);
    cTronc(&c, transfo(v3(0, .5f, 0), v3(0, 0, 0), v3(1, 1, 1)), 1, .8f, bois, .2f, 7); CANNE_M[1] = envoyer(&c);
    cTronc(&c, transfo(v3(0, .5f, 0), v3(0, 0, 0), v3(1, 1, 1)), 1, .8f, couleurHex("#e8642c"), .2f, 7); CANNE_M[2] = envoyer(&c);
    cTronc(&c, transfo(v3(0, .5f, 0), v3(0, 0, 0), v3(1, 1, 1)), 1, 1, couleurHex("#f6efe2"), .3f, 4); FIL_M = envoyer(&c);
    for (int i = 0; i < 24; i++) { float a = 2 * PI * i / 24, b = 2 * PI * (i + 1) / 24; V3 p[4] = {v3(cosf(a) * .86f, 0, sinf(a) * .86f), v3(cosf(b) * .86f, 0, sinf(b) * .86f), v3(cosf(b), 0, sinf(b)), v3(cosf(a), 0, sinf(a))}; cQuad(&c, p[3], p[2], p[1], p[0], v3(1, 1, 1), 1); }
    ROND_M = envoyer(&c);
}
/* un morceau (le long de y, haut de 1) de a à b, épais de r */
static void segment(const Mesh *m, V3 a, V3 b, float r) {
    V3 d = vsub(b, a); float l = vlen(d); if (l < 1e-4f) return;
    dessinerM(m, m4mul(m4trans(a), m4mul(m4rotY(atan2f(d.x, d.z)), m4mul(m4rotX(acosf(clampf(d.y / l, -1, 1))), m4echelle(v3(r, l, r))))));
}
static float cLisse(float t, float a, float b) { t = clampf((t - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
/* la canne d'un personnage qui pêche (d'après son geste) ; aussi pour les joueurs en ligne. Sans effet s'il ne pêche pas */
static void peCanne(const PersoM *m, float angle) {
    if (m->geste < GE_LANCE_LIGNE || m->geste > GE_RATE) return;
    canneFaire(); float t = m->gesteT, pente = .75f, plie = .1f;        /* pente : au-dessus de l'horizontale ; plie : par morceau, vers le bas */
    switch (m->geste) {
    case GE_LANCE_LIGNE: pente = .75f + 1.75f * cLisse(t, 0, .4f) - 2.1f * cLisse(t, .44f, .62f) + .35f * cLisse(t, .7f, .95f); plie = -.12f * cLisse(t, .1f, .4f) + .3f * bosse(clampf((t - .44f) / .3f, 0, 1)) + .08f; break;
    case GE_PECHER: pente = .72f + .02f * sinf(t * 1.9f); plie = .07f; break;
    case GE_TOUCHE: pente = .82f + .03f * sinf(t * 34); plie = .2f + .05f * sinf(t * 34); break;
    case GE_FERRER: pente = 1.12f + .1f * sinf(t * 5); plie = .27f + .06f * sinf(t * 5 + 1); break;
    case GE_PRISE: pente = 1.35f; plie = .06f + .1f * expf(-t * 4) * cosf(t * 22); break;
    case GE_RATE: pente = -.35f; plie = .04f; break;
    }
    float e = m->e > 0 ? m->e : 1; V3 av = v3(sinf(angle), 0, cosf(angle)), p = m->main[1];
    V3 d = vadd(vmul(av, cosf(pente)), v3(0, sinf(pente), 0));
    dessinerM(&CANNE_M[0], m4mul(m4trans(p), m4mul(m4rotY(angle), m4mul(m4rotX(PI / 2 - pente), m4echelle(v3(e, e, e))))));
    p = vadd(p, vmul(d, .12f * e));
    for (int i = 0; i < 6; i++) { float a = pente - plie * i; d = vadd(vmul(av, cosf(a)), v3(0, sinf(a), 0)); V3 q = vadd(p, vmul(d, .235f * e)); segment(&CANNE_M[i == 5 ? 2 : 1], p, q, (.018f - .0024f * i) * e); p = q; }
    CANNE_BOUT = p;
}
/* un rond qui s'élargit sur l'eau */
static void rondEau(V3 p, float t, float r) { if (t < 0 || t > 1) return; glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    float k = r * (.2f + .8f * t); dessiner(&ROND_M, m4mul(m4trans(p), m4echelle(v3(k, 1, k))), 1, 1, 1, .75f * (1 - t)); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
/* de l'eau juste devant, et des Animones « eau » sur cette carte ? ou des poissons de saison dans cette eau (faune.h) */
static int pecheAnimones(void) { for (int i = 0; i < C.nrenc; i++) if (C.renc[i].moment == RM_PECHE) return 1; return 0; }
static int pecheOk(int *x, int *z) {
    if (!P.n || premierDebout() < 0 || (M.surf && !barqueDans())) return 0;
    int ok = pecheAnimones();
    for (float d = .8f; d <= 1.8f; d += .5f) {
        int cx = (int)floorf(M.x + sinf(M.angle) * d), cz = (int)floorf(M.z + cosf(M.angle) * d);
        if (cx >= 0 && cz >= 0 && cx < C.L && cz < C.H && C.bloque[cz][cx] == 2) { *x = cx; *z = cz; return ok || faunePecheIci(cx, cz); }
    }
    return 0;
}
static int pecheEssayer(void) {
    int x, z; if (!pecheOk(&x, &z)) return 0;
    if (!BOUCHON_M.n) {
        Constr c = {0};
        cSphere(&c, transfo(v3(0, .06f, 0), v3(0, 0, 0), v3(.09f, .07f, .09f)), couleurHex("#ff6f7f"), .2f, 10, 6);
        cSphere(&c, transfo(v3(0, .0f, 0), v3(0, 0, 0), v3(.092f, .05f, .092f)), couleurHex("#fff6e6"), .2f, 10, 4);
        cTronc(&c, transfo(v3(0, .17f, 0), v3(0, 0, 0), v3(1, .1f, 1)), .015f, .015f, couleurHex("#3a2a20"), 0, 4);
        BOUCHON_M = envoyer(&c);
    }
    joueurMaillage(); persoGeste(&JOUEUR, GE_LANCE_LIGNE, 0);
    memset(&PE, 0, sizeof PE); PE.etat = PE_ATTENTE; PE.attente = (1.2f + frand01() * 2.8f) * outilVal("canne", "attente", 1); PE.sens = 1;
    PE.fa = faunePecher(x, z, pecheAnimones());
    PE.bouchon = v3(x + .5f, -.12f, z + .5f);
    snprintf(PE.msg, sizeof PE.msg, "Tu lances ta ligne... Attends que ça morde !");
    return 1;
}
static void pecheFerrer(void) {
    if (PE.fa >= 0) { PE.esp = -1; PE.rare = fauneRare(PE.fa); }        /* un poisson de saison (faune.h) */
    else {
        PE.objet = rand() % 100 < 15;                    /* un objet coincé dans les algues */
        int part = PE.objet ? 50 : tirerRencontre(2, &PE.esp, &PE.niv);
        if (!part) { PE.objet = 1; part = 50; }
        PE.rare = part < 12 ? 2 : part < 25 ? 1 : 0;
    }
    PE.zoneL = PE.rare == 2 ? .12f : PE.rare == 1 ? .18f : .26f;
    PE.zoneL = fminf(.5f, PE.zoneL * outilVal("canne", "zone", 1));      /* une meilleure canne : une zone verte plus large (outils.h) */
    PE.vitesse = PE.rare == 2 ? 1.6f : PE.rare == 1 ? 1.25f : .95f;
    PE.zone = .15f + frand01() * (.7f - PE.zoneL); PE.aiguille = 0; PE.sens = 1;
    PE.etat = PE_FERRER; PE.reussis = PE.rates = 0;
    snprintf(PE.msg, sizeof PE.msg, PE.rare == 2 ? "Ça tire très fort ! Un poisson rare ?" : "Ferre-le : appuie quand l'aiguille est dans le vert !");
}
static void compGagner(const char *id, int xp);   /* vie.h */
static void pecheFin(int gagne, int tard) {
    PE.etat = PE_RIEN; M.nlignes = 0; M.ligne = 0; persoGeste(&JOUEUR, gagne ? GE_PRISE : GE_RATE, 0);
    if (gagne) { compGagner("peche", -1); missionEvent(MI_PECHER, "", 1); }      /* la compétence Pêche (vie.h), les missions (succes.h) */
    if (!gagne) { dire(tard ? "Trop tard... le poisson a filé avec l'appât." : "Il s'est échappé ! Réessaie."); return; }
    if (PE.objet) {
        const char *id = PECHE_OBJETS[rand() % (int)(sizeof PECHE_OBJETS / sizeof *PECHE_OBJETS)];
        if (!objetDe(id) && !strstr(id, "bulle")) { dire("Ce n'était qu'une vieille algue..."); return; }
        sacAjouter(id, 1); char b[120]; snprintf(b, sizeof b, "Au bout de la ligne : %s !", objetNom(id)); dire(b); return;
    }
    PE.etat = PE_SORT; PE.attente = 1.25f; PE.lect = lecteurNeuf(); PE.msg[0] = 0; sfx_ok();      /* il bondit hors de l'eau, puis le combat */
}
static void pecheCombat(void) {
    PE.etat = PE_RIEN; if (PE.fa >= 0) { faunePrendre(PE.fa, "Pêché"); return; }      /* le héros le montre, et son carnet se remplit */
    JOUEUR.geste = 0;
    M.versCombat = 1; M.fondu = 0; M.flash = .6f; RENC_MODE = PE.rare == 2 ? 1 : 0;      /* un rare bien ferré : plus souvent brillant */
    combatDemarrer(PE.esp, diffNiveau(PE.niv + ngBonus(1)));
    RENC_MODE = 0;
}
/* chaque image : renvoie 1 tant qu'on pêche */
static int pecheMaj(float dt) {
    if (!PE.etat) return 0;
    PE.t += dt; if (PE.flash > 0) PE.flash -= dt;
    M.vitesse = 0; M.marche = 0;
    if (PE.etat == PE_SORT) { if (PE.esp >= 0) { lecteurJouer(&PE.lect, &espece(PE.esp)->modele, "saut-de-joie"); lecteurAvancer(&PE.lect, dt); } if ((PE.attente -= dt) <= 0) pecheCombat(); return 1; }
    if (IN.b) { PE.etat = PE_RIEN; JOUEUR.geste = 0; return 1; }
    { int g = PE.etat == PE_FERRER ? GE_FERRER : PE.etat == PE_TOUCHE ? GE_TOUCHE : PE.t < 1.f ? GE_LANCE_LIGNE : GE_PECHER; if (JOUEUR.geste != g) persoGeste(&JOUEUR, g, 0); }
    int appui = IN.a || IN.tap;
    switch (PE.etat) {
    case PE_ATTENTE:
        if (appui) { snprintf(PE.msg, sizeof PE.msg, "Trop tôt ! Le poisson a eu peur..."); PE.attente = 1.5f + frand01() * 2.5f; return 1; }
        if ((PE.attente -= dt) <= 0) { PE.etat = PE_TOUCHE; PE.attente = .9f; snprintf(PE.msg, sizeof PE.msg, "Ça mord ! Vite, appuie !"); }
        break;
    case PE_TOUCHE:
        if (appui) { pecheFerrer(); return 1; }
        if ((PE.attente -= dt) <= 0) pecheFin(0, 1);
        break;
    case PE_FERRER:
        PE.aiguille += PE.sens * PE.vitesse * dt;
        if (PE.aiguille > 1) { PE.aiguille = 1; PE.sens = -1; } if (PE.aiguille < 0) { PE.aiguille = 0; PE.sens = 1; }
        if (appui) {
            if (PE.aiguille >= PE.zone && PE.aiguille <= PE.zone + PE.zoneL) {
                PE.reussis++; PE.flash = .25f;
                if (PE.reussis >= 3) { pecheFin(1, 0); return 1; }
                PE.zone = .05f + frand01() * (.9f - PE.zoneL); PE.vitesse *= 1.1f;     /* le poisson se débat : la zone bouge */
                snprintf(PE.msg, sizeof PE.msg, PE.reussis == 1 ? "Bien ! Encore deux fois !" : "Encore une fois !");
            } else {
                if (++PE.rates >= 3) { pecheFin(0, 0); return 1; }
                snprintf(PE.msg, sizeof PE.msg, "Raté ! Il tire sur la ligne... (%d / 3)", PE.rates);
            }
        }
        break;
    }
    return 1;
}
/* le bouchon sur l'eau (il plonge quand ça mord) et la ligne, un peu courbée */
static float pechePlonge(void) { return PE.etat == PE_TOUCHE ? .07f + sinf(PE.t * 30) * .03f : PE.etat == PE_FERRER ? .05f + sinf(PE.t * 18) * .04f : sinf(PE.t * 3) * .015f; }
static void pecheDessiner3D(void) {
    peCanne(&JOUEUR, M.angle);
    if (!PE.etat) return;
    V3 bout = CANNE_BOUT, eau = vadd(PE.bouchon, v3(0, -pechePlonge(), 0)), b = eau, av = v3(sinf(M.angle), 0, cosf(M.angle));
    if (PE.etat == PE_SORT) {              /* l'Animone au bout de la ligne : un bel arc, de l'eau jusqu'à la rive */
        float t = clampf(1 - PE.attente / 1.25f, 0, 1), k = clampf(t / .8f, 0, 1); V3 rive = v3(M.x + av.x * .95f, M.y, M.z + av.z * .95f);
        V3 p = vlerp(eau, rive, k); p.y += sinf(k * PI) * 1.35f; Espece *e = PE.esp >= 0 ? espece(PE.esp) : NULL;
        for (int i = 0; i < 3; i++) rondEau(vadd(PE.bouchon, v3(0, .03f, 0)), t * 2 - i * .3f, .7f);
        for (int i = 0; i < 9; i++) { float a = i * 2.4f, q = t * 1.6f, v = .5f + (i % 3) * .25f; if (q > 1) break;       /* les gouttes */
            segment(&FIL_M, vadd(eau, v3(cosf(a) * q * v * .7f, 1.6f * v * q * (1.15f - q), sinf(a) * q * v * .7f)), vadd(eau, v3(cosf(a) * q * v * .7f, 1.6f * v * q * (1.15f - q) + .05f, sinf(a) * q * v * .7f)), .022f); }
        if (PE.fa >= 0) { float s = fauneSaut(PE.fa, vadd(p, v3(0, .3f, 0)), M.angle + PI, k); b = vadd(p, v3(0, .3f + .12f * s, 0)); }
        if (e) { float s = .55f * e->echelle * (.6f + .4f * k); dessinerEspece(e, m4mul(m4trans(p), m4mul(m4rotY(M.angle + PI + (1 - k) * 5), m4echelle(v3(s, s, s)))), &PE.lect, 0, 1, 1, 1, 1); b = vadd(p, v3(0, .5f * s, 0)); }
        if (k < 1) segment(&FIL_M, bout, b, .004f);
        return;
    }
    float u = 1;
    if (PE.etat == PE_ATTENTE && PE.t < 1.f) {      /* on lance : le bouchon au bout de la canne, puis il vole */
        u = clampf((PE.t - .5f) / .42f, 0, 1); V3 pend = vadd(bout, v3(0, -.16f, 0)); b = vlerp(pend, eau, u); b.y += sinf(u * PI) * .45f;
    }
    if (PE.fa >= 0 && u >= 1) { static float pres; float v = PE.etat == PE_ATTENTE ? clampf(1 - (PE.attente - .1f) / 2.2f, 0, .92f) : 1; pres = PE.t < 1.1f ? 0 : pres + (v - pres) * .06f; fauneOmbre(PE.fa, PE.bouchon, PE.t, pres); }      /* son ombre approche */
    if (PE.etat == PE_FERRER) { float d = sinf(PE.t * 2.7f) * .32f; b.x += cosf(M.angle) * d; b.z -= sinf(M.angle) * d; }       /* il tire d'un côté et de l'autre */
    V3 surf = v3(b.x, PE.bouchon.y + .03f, b.z);
    if (u >= 1) { if (PE.t < 2) rondEau(surf, (PE.t - .92f) / .8f, .5f); if (PE.etat == PE_TOUCHE || PE.etat == PE_FERRER) for (int i = 0; i < 2; i++) rondEau(surf, fmodf(PE.t * 1.6f + i * .5f, 1), .42f); else rondEau(surf, fmodf(PE.t * .45f, 1), .3f); }
    dessinerM(&BOUCHON_M, m4trans(b));
    float creux = PE.etat == PE_FERRER ? 0 : PE.etat == PE_TOUCHE ? .05f : u < 1 ? .1f : .3f; V3 a = bout, fin = vadd(b, v3(0, .2f, 0));
    for (int i = 1; i <= 10; i++) { float k = i / 10.f; V3 q = vlerp(bout, fin, k); q.y -= sinf(k * PI) * creux; segment(&FIL_M, a, q, .004f); a = q; }
}
static void pecheDessiner2D(void) {
    if (!PE.etat || PE.etat == PE_SORT) return;
    float x, y;
    if (PE.etat == PE_TOUCHE && versEcran(vadd(PE.bouchon, v3(0, .5f, 0)), &x, &y)) bulleTexte(x, y - fabsf(sinf(PE.t * 20)) * 6 * ECH, "!", 0xffffff, 0xe0533d);
    float w = 640 * ECH, px = (ECR_L - w) / 2, py = ECR_H - 180 * ECH;
    panneau(px, py, w, 150 * ECH);
    texteC(PE.msg, ECR_L / 2, py + 18 * ECH, 24 * ECH, C4(0x2b2236, 1));
    if (PE.etat == PE_FERRER) {
        float bx = px + 40 * ECH, bw = w - 80 * ECH, by = py + 62 * ECH;
        rectR(bx - 3 * ECH, by - 3 * ECH, bw + 6 * ECH, 40 * ECH, 14 * ECH, C4(0x2b2236, 1)); rectR(bx, by, bw, 34 * ECH, 12 * ECH, C4(0xdfe9f2, 1));
        rectR(bx + PE.zone * bw, by, PE.zoneL * bw, 34 * ECH, 8 * ECH, PE.flash > 0 ? C4(0xfff3a0, 1) : C4(0x7ed6a0, 1));
        float ax = bx + PE.aiguille * bw; rectR(ax - 4 * ECH, by - 10 * ECH, 8 * ECH, 54 * ECH, 4 * ECH, C4(0x2b2236, 1)); rectR(ax - 2 * ECH, by - 8 * ECH, 4 * ECH, 50 * ECH, 3 * ECH, C4(0xe8642c, 1));
        for (int i = 0; i < 3; i++) disque(ECR_L / 2 - 60 * ECH + i * 30 * ECH, py + 122 * ECH, 9 * ECH, i < PE.reussis ? C4(0x7ed6a0, 1) : C4(0xc8c0b4, 1));
        for (int i = 0; i < 3; i++) disque(ECR_L / 2 + 60 * ECH + i * 24 * ECH, py + 122 * ECH, 6 * ECH, i < PE.rates ? C4(0xff7b7b, 1) : C4(0xc8c0b4, 1));
    } else texteC(TACTILE ? "Touche l'écran   -   B : arrêter" : "Bouton A   -   B : arrêter", ECR_L / 2, py + 86 * ECH, 20 * ECH, C4(0x8a5a2b, 1));
}
