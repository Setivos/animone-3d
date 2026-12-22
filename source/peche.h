/* peche.h — la pêche, comme Animone 2D : face à l'eau (A), on lance la ligne, on attend que ça morde (vite, A !), puis on ferre :
   une aiguille va et vient, il faut appuyer quand elle est dans la zone verte, 3 fois, avant que le poisson ne file 3 fois.
   Plus l'Animone est rare, plus la zone est petite et l'aiguille rapide. Parfois, au bout de la ligne : un objet.
   Les Animones pêchés sont les rencontres « eau » de la carte (moment RM_PECHE). */
#pragma once

enum { PE_RIEN, PE_ATTENTE, PE_TOUCHE, PE_FERRER };
static struct { int etat, reussis, rates, rare, objet, esp, niv; float t, attente, aiguille, sens, vitesse, zone, zoneL, flash; V3 bouchon; char msg[120]; } PE;
static const char *PECHE_OBJETS[] = {"baie-douce", "bulle", "super-bulle", "biscuit-calin", "grande-baie"};
static Mesh BOUCHON_M, PERLE_M, CANNE_M;
static float frand01(void) { return (float)rand() / (float)RAND_MAX; }
static int pecheActive(void) { return PE.etat != PE_RIEN; }
/* de l'eau juste devant, et des Animones « eau » sur cette carte ? */
static int pecheOk(int *x, int *z) {
    if (!P.n || premierDebout() < 0 || M.surf) return 0;
    int ok = 0; for (int i = 0; i < C.nrenc; i++) if (C.renc[i].moment == RM_PECHE) ok = 1;
    if (!ok) return 0;
    for (float d = .8f; d <= 1.8f; d += .5f) {
        int cx = (int)floorf(M.x + sinf(M.angle) * d), cz = (int)floorf(M.z + cosf(M.angle) * d);
        if (cx >= 0 && cz >= 0 && cx < C.L && cz < C.H && C.bloque[cz][cx] == 2) { *x = cx; *z = cz; return 1; }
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
        cSphere(&c, m4id(), couleurHex("#f6efe2"), .3f, 5, 3); PERLE_M = envoyer(&c);
        cTronc(&c, transfo(v3(0, .5f, 0), v3(0, 0, 0), v3(1, 1.1f, 1)), .024f, .009f, couleurHex("#a5713d"), 0, 6); CANNE_M = envoyer(&c);
    }
    memset(&PE, 0, sizeof PE); PE.etat = PE_ATTENTE; PE.attente = 1.2f + frand01() * 2.8f; PE.sens = 1;
    PE.bouchon = v3(x + .5f, -.12f, z + .5f);
    snprintf(PE.msg, sizeof PE.msg, "Tu lances ta ligne... Attends que ça morde !");
    return 1;
}
static void pecheFerrer(void) {
    PE.objet = rand() % 100 < 15;                    /* un objet coincé dans les algues */
    int part = PE.objet ? 50 : tirerRencontre(2, &PE.esp, &PE.niv);
    if (!part) { PE.objet = 1; part = 50; }
    PE.rare = part < 12 ? 2 : part < 25 ? 1 : 0;
    PE.zoneL = PE.rare == 2 ? .12f : PE.rare == 1 ? .18f : .26f;
    PE.vitesse = PE.rare == 2 ? 1.6f : PE.rare == 1 ? 1.25f : .95f;
    PE.zone = .15f + frand01() * (.7f - PE.zoneL); PE.aiguille = 0; PE.sens = 1;
    PE.etat = PE_FERRER; PE.reussis = PE.rates = 0;
    snprintf(PE.msg, sizeof PE.msg, PE.rare == 2 ? "Ça tire très fort ! Un poisson rare ?" : "Ferre-le : appuie quand l'aiguille est dans le vert !");
}
static void compGagner(const char *id, int xp);   /* vie.h */
static void pecheFin(int gagne, int tard) {
    PE.etat = PE_RIEN; M.nlignes = 0; M.ligne = 0;
    if (gagne) { compGagner("peche", -1); missionEvent(MI_PECHER, "", 1); }      /* la compétence Pêche (vie.h), les missions (succes.h) */
    if (!gagne) { dire(tard ? "Trop tard... le poisson a filé avec l'appât." : "Il s'est échappé ! Réessaie."); return; }
    if (PE.objet) {
        const char *id = PECHE_OBJETS[rand() % (int)(sizeof PECHE_OBJETS / sizeof *PECHE_OBJETS)];
        if (!objetDe(id) && !strstr(id, "bulle")) { dire("Ce n'était qu'une vieille algue..."); return; }
        sacAjouter(id, 1); char b[120]; snprintf(b, sizeof b, "Au bout de la ligne : %s !", objetNom(id)); dire(b); return;
    }
    M.versCombat = 1; M.fondu = 0; M.flash = .6f; RENC_MODE = PE.rare == 2 ? 1 : 0;      /* un rare bien ferré : plus souvent brillant */
    combatDemarrer(PE.esp, diffNiveau(PE.niv + ngBonus(1)));
    RENC_MODE = 0;
}
/* chaque image : renvoie 1 tant qu'on pêche */
static int pecheMaj(float dt) {
    if (!PE.etat) return 0;
    PE.t += dt; if (PE.flash > 0) PE.flash -= dt;
    M.vitesse = 0; M.marche = 0;
    if (IN.b) { PE.etat = PE_RIEN; return 1; }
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
    if (!PE.etat) return;
    V3 b = vadd(PE.bouchon, v3(0, -pechePlonge(), 0));
    dessinerM(&BOUCHON_M, m4trans(b));
    V3 main = v3(M.x + sinf(M.angle) * .35f + cosf(M.angle) * .2f, M.y + 1.5f, M.z + cosf(M.angle) * .35f - sinf(M.angle) * .2f);
    { V3 poing = v3(M.x + sinf(M.angle) * .24f + cosf(M.angle) * .12f, M.y + .6f, M.z + cosf(M.angle) * .24f - sinf(M.angle) * .12f), d = vsub(main, poing);      /* la canne : des mains du héros (geste « pêche ») au bout de la ligne */
      dessinerM(&CANNE_M, m4mul(m4trans(poing), m4mul(m4rotY(atan2f(d.x, d.z)), m4mul(m4rotX(atan2f(hypotf(d.x, d.z), d.y)), m4echelle(v3(1, sqrtf(d.x * d.x + d.y * d.y + d.z * d.z), 1)))))); }
    for (int i = 1; i < 12; i++) { float a = i / 12.f; V3 q = vlerp(main, vadd(b, v3(0, .2f, 0)), a); q.y -= sinf(a * PI) * .35f;
        dessinerM(&PERLE_M, m4mul(m4trans(q), m4echelle(v3(.022f, .022f, .022f)))); }
}
static void pecheDessiner2D(void) {
    if (!PE.etat) return;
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
