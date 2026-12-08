/* monde.h — l'exploration : le joueur, la caméra qui tourne, l'Animone qui suit, parler, les passages, les rencontres, le menu */
#pragma once

enum { E_TITRE, E_CHOIX, E_MONDE, E_COMBAT };
static int ETAT = E_TITRE;

static struct {
    float x, y, z, angle, marche, vitesse;   /* y : la hauteur des pieds (suit le sol en douceur) */
    float camAngle;                      /* la caméra tourne autour du joueur (voir camera.h) */
    int course;                          /* le joueur court */
    Lecteur suivLect;                    /* les animations de l'Animone qui suit */
    V3 trace[64]; int ntrace;           /* le chemin récent du joueur : l'Animone de tête le suit */
    V3 suiv; float suivAngle, suivMarche;
    int caseX, caseZ, pasSansRencontre;
    float banniere;                     /* le nom de la carte s'affiche à l'arrivée */
    char lignes[16][220]; int nlignes, ligne; int soigneApres; void (*apresLignes)(void);   /* apresLignes : la suite (histoire.h) */
    int menu, menuSel, menuEquipe;
    float fondu; int versCombat; float flash;
    char info[120]; float infoT;
} M;
static Mesh JOUEUR;
static void combatDemarrer(int esp, int niv);
/* histoire.h (inclus après combat.h) : parler aux habitants et aux dresseurs, les quêtes, le carnet */
static void histoireParler(Habitant *h); static int histoireMaj(float dt); static void histoireCarte(void); static void histoireCase(int x, int z);
static void histoireDessiner3D(void); static void histoireDessiner2D(void); static void carnetOuvrir(void);

static void dire(const char *s) {
    if (M.nlignes < 16) snprintf(M.lignes[M.nlignes++], 220, "%s", s);
}
/* dire un texte d'Animone 2D : « ligne 1|ligne 2 », avec le nom de celui qui parle (sauf s'il est vide) */
static void direTexte(const char *nom, const char *t) {
    char b[1200]; snprintf(b, sizeof b, "%s", t);
    for (char *l = b; l; ) {
        char *f = strchr(l, '|'); if (f) *f++ = 0;
        if (*l) { char x[220]; if (nom && nom[0]) snprintf(x, sizeof x, "%s : %s", nom, l); else snprintf(x, sizeof x, "%s", l); dire(x); }
        l = f;
    }
}
static void infoBreve(const char *s) { snprintf(M.info, sizeof M.info, "%s", s); M.infoT = 2.5f; }

static void promeneursPlacer(float jx, float jz); static void promeneursMaj(float dt); static void promeneursDessiner(void);
static void mondeEntrer(const char *carte, float x, float z) {
    static char promCarte[40];          /* la carte où les promeneurs sont placés (au retour d'un combat, ils restent) */
    if (strcmp(C.id, carte) && !carteCharger(carte)) { infoBreve("Carte introuvable"); return; }
    if (strcmp(promCarte, C.id)) { promeneursPlacer(x, z); snprintf(promCarte, sizeof promCarte, "%s", C.id); }
    snprintf(P.carte, sizeof P.carte, "%s", carte);
    M.x = x; M.z = z; M.y = hauteurSol(x, z); M.caseX = (int)floorf(x); M.caseZ = (int)floorf(z);
    M.ntrace = 0; M.suiv = v3(x, hauteurSol(x, z), z + 0.8f); M.banniere = 3.0f; M.pasSansRencontre = 2;
    { char v[48]; snprintf(v, sizeof v, "visite:%s", C.id); poserDrap(v); }   /* « visite:<carte> » ouvre certaines barrières */
    histoireCarte();
    ETAT = E_MONDE;
}
static V3 cameraCible(void) { return v3(M.x, M.y + 0.8f, M.z); }
static V3 cameraOeil(V3 *cible) {
    V3 t = cameraCible();
    if (cible) *cible = t;
    return cameraPosition(t, M.camAngle);
}
/* les vitesses (m/s) : jeu.json « deplacement » */
static float vitesseDe(const char *k, float def) { return (float)jnum(cJSON_GetObjectItem(JEU, "deplacement"), k, def); }
static void parler(void) {
    float fx = sinf(M.angle), fz = cosf(M.angle);
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        if (h->cache || h->sorte == HB_PLAQUE) continue;
        float dx = h->x - M.x, dz = h->z - M.z, d = sqrtf(dx * dx + dz * dz);
        if (d > (h->sorte == HB_BARRIERE ? 1.6f : 1.4f) || (dx * fx + dz * fz) / (d + 1e-4f) < 0.2f) continue;
        if (h->sorte == HB_PNJ || h->sorte == HB_DRESSEUR) h->angle = atan2f(-dx, -dz);
        M.angle = atan2f(dx, dz);
        M.nlignes = 0; M.ligne = 0;
        histoireParler(h);
        return;
    }
}
static void essayerRencontre(void) {
    if (!C.herbe[M.caseZ][M.caseX] || !C.nrenc) return;
    if (M.pasSansRencontre > 0) { M.pasSansRencontre--; return; }
    if (rand() % 100 >= C.taux) return;
    int total = 0; for (int i = 0; i < C.nrenc; i++) total += C.renc[i].poids;
    int r = rand() % (total > 0 ? total : 1);
    for (int i = 0; i < C.nrenc; i++) {
        if ((r -= C.renc[i].poids) >= 0) continue;
        int niv = C.renc[i].min + (C.renc[i].max > C.renc[i].min ? rand() % (C.renc[i].max - C.renc[i].min + 1) : 0);
        M.versCombat = 1; M.fondu = 0; M.flash = 0.6f;
        combatDemarrer(C.renc[i].esp, niv);
        return;
    }
}
static void menuOuvrir(void) { M.menu = 1; M.menuSel = 0; M.menuEquipe = 0; }

static void mondeMaj(float dt) {
    if (M.banniere > 0) M.banniere -= dt;
    if (M.infoT > 0) M.infoT -= dt;
    cameraMaj(dt, &M.camAngle, cameraCible(), M.angle);
    /* une conversation en cours */
    if (M.nlignes) {
        if (IN.a || IN.tap) {
            if (++M.ligne >= M.nlignes) {
                M.nlignes = 0;
                if (M.soigneApres) { soignerEquipe(); M.soigneApres = 0; infoBreve("Ton équipe est en pleine forme !"); }
                if (M.apresLignes) { void (*f)(void) = M.apresLignes; M.apresLignes = NULL; f(); }
            }
        }
        return;
    }
    if (histoireMaj(dt)) return;     /* une question, le carnet, un dresseur qui arrive */
    /* le menu */
    if (M.menu) {
        int n = M.menuEquipe ? P.n + 1 : 4;
        if (IN.haut) M.menuSel = (M.menuSel + n - 1) % n;
        if (IN.bas) M.menuSel = (M.menuSel + 1) % n;
        if (IN.b || IN.menu) { if (M.menuEquipe) { M.menuEquipe = 0; M.menuSel = 0; } else M.menu = 0; return; }
        if (IN.tap) {   /* les lignes du menu, à l'écran (voir mondeDessiner2D) */
            float w = 420 * ECH, x = ECR_L / 2 - w / 2, y = ECR_H / 2 - (n * 64 * ECH) / 2;
            for (int i = 0; i < n; i++) if (touche(x, y + i * 64 * ECH, w, 58 * ECH)) { M.menuSel = i; IN.a = 1; }
        }
        if (IN.a) {
            if (!M.menuEquipe) {
                if (M.menuSel == 0) { M.menuEquipe = 1; M.menuSel = 0; }
                else if (M.menuSel == 1) { M.menu = 0; carnetOuvrir(); }
                else if (M.menuSel == 2) { P.x = M.x; P.z = M.z; P.angle = M.angle; infoBreve(sauvegarder() ? "Partie sauvegardée !" : "La sauvegarde a échoué"); M.menu = 0; }
                else M.menu = 0;
            } else if (M.menuSel == P.n) { M.menuEquipe = 0; M.menuSel = 0; }
            else if (M.menuSel > 0) {   /* mettre cet Animone en tête */
                Mon t = P.equipe[0]; P.equipe[0] = P.equipe[M.menuSel]; P.equipe[M.menuSel] = t;
                infoBreve("Nouvel Animone en tête !");
            }
        }
        return;
    }
    if (IN.menu || (TACTILE && touche(ECR_L - 110 * ECH, 16 * ECH, 94 * ECH, 60 * ECH))) { menuOuvrir(); return; }
    if (IN.a || (TACTILE && touche(ECR_L - 150 * ECH, ECR_H - 150 * ECH, 130 * ECH, 130 * ECH))) { parler(); if (M.nlignes) return; }
    /* marcher, dans le sens de la caméra */
    float rx = cosf(M.camAngle), rz = -sinf(M.camAngle), fx = -sinf(M.camAngle), fz = -cosf(M.camAngle);
    float vx = rx * IN.mx - fx * IN.my, vz = rz * IN.mx - fz * IN.my, l = sqrtf(vx * vx + vz * vz);
    if (l > 0.05f) {
        M.course = IN.courir;
        float v = vitesseDe(M.course ? "course" : "marche", M.course ? 5.6f : 3.4f) * (l > 1 ? 1 : l);
        M.angle = angleVers(M.angle, atan2f(vx, vz), clampf(dt * 12, 0, 1));
        physDeplacer(&M.x, &M.z, vx / (l > 1 ? l : 1) * v * dt, vz / (l > 1 ? l : 1) * v * dt, 0.24f);
        M.marche += dt * (M.course ? 15 : 11); M.vitesse = v;
    } else { M.marche = 0; M.vitesse = 0; M.course = 0; }
    M.y = physHauteur(M.y, M.x, M.z, dt);
    promeneursMaj(dt);
    if (P.n) {   /* l'Animone qui suit : attente, marche ou course */
        int t = premierDebout(); Modele *mo = &espece(P.equipe[t < 0 ? 0 : t].esp)->modele;
        lecteurJouer(&M.suivLect, mo, M.vitesse <= 0 ? "attente" : M.course ? "course" : "marche");
        lecteurAvancer(&M.suivLect, dt);
    }
    /* la trace pour l'Animone qui suit */
    V3 p = v3(M.x, M.y, M.z);
    if (!M.ntrace || vlen(vsub(p, M.trace[M.ntrace - 1])) > 0.08f) {
        if (M.ntrace == 64) { memmove(M.trace, M.trace + 1, sizeof(V3) * 63); M.ntrace = 63; }
        M.trace[M.ntrace++] = p;
    }
    if (M.ntrace > 12) {
        V3 but = M.trace[M.ntrace - 12], d = vsub(but, M.suiv);
        if (vlen(d) > 0.02f) { M.suivAngle = angleVers(M.suivAngle, atan2f(d.x, d.z), clampf(dt * 10, 0, 1)); M.suivMarche += dt * 12; }
        M.suiv = vlerp(M.suiv, but, clampf(dt * 8, 0, 1));
    }
    /* une nouvelle case : passage vers une autre carte, ou rencontre dans les hautes herbes */
    int cx = (int)floorf(M.x), cz = (int)floorf(M.z);
    if (cx != M.caseX || cz != M.caseZ) {
        M.caseX = cx; M.caseZ = cz;
        histoireCase(cx, cz);
        for (int i = 0; i < C.npass; i++) if (C.pass[i].x == cx && C.pass[i].y == cz) {
            Passage ps = C.pass[i];
            float a = M.camAngle;
            mondeEntrer(ps.carte, ps.vx + .5f, ps.vy + .5f);
            M.camAngle = a;
            P.x = M.x; P.z = M.z; sauvegarder();
            return;
        }
        essayerRencontre();
    }
}

static void mondeDessiner3D(void) {
    V3 cible, oeil = cameraOeil(&cible);
    Ambiance *a = &C.amb;
    ciel(a->cielHaut, a->ciel);
    M4 proj = m4persp(50 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), vue = m4regard(oeil, cible, v3(0, 1, 0));
    scene3D(vue, proj, oeil, a);
    dessinerCarte();
    dessinerPerso(&JOUEUR, v3(M.x, M.y, M.z), M.angle, M.marche, TEMPS);
    promeneursDessiner();
    histoireDessiner3D();
    int t = premierDebout(); if (t < 0) t = 0;
    if (P.n) {
        Espece *e = espece(P.equipe[t].esp); float k = 0.62f * e->echelle, bob = e->modele.peau ? 0 : M.vitesse > 0 ? fabsf(sinf(M.suivMarche)) * 0.06f : sinf(TEMPS * 2.5f) * 0.015f;
        V3 s = v3(M.suiv.x, hauteurSol(M.suiv.x, M.suiv.z) + bob, M.suiv.z);
        dessinerEspece(e, m4mul(m4trans(s), m4mul(m4rotY(M.suivAngle), m4echelle(v3(k, k, k)))), &M.suivLect, lodPourDistance(vlen(vsub(s, CAM))), 1, 1, 1, 1);
        dessinerOmbre(v3(s.x, s.y - bob, s.z), 0.3f);
    }
    dessinerEau();
}
static void boiteDialogue(const char *s) {
    float w = ECR_L - 120 * ECH, h = 130 * ECH, x = 60 * ECH, y = ECR_H - h - 24 * ECH;
    panneau(x, y, w, h);
    texteBloc(s, x + 28 * ECH, y + 22 * ECH, w - 56 * ECH, 27 * ECH, C4(0x2b2236, 1));
    if (fmodf(TEMPS, 1) < 0.6f) disque(x + w - 30 * ECH, y + h - 26 * ECH, 7 * ECH, C4(0xe8642c, 1));
}
static void barrePV(float x, float y, float w, float h, float f) {
    rectR(x, y, w, h, h / 2, C4(0xd9d3c5, 1));
    unsigned c = f > .5f ? 0x4cbf7a : f > .2f ? 0xf2c53d : 0xe0533d;
    if (f > 0) rectR(x, y, w * clampf(f, 0, 1), h, h / 2, C4(c, 1));
}
static void mondeDessiner2D(void) {
    if (M.banniere > 0) {
        float a = clampf(M.banniere, 0, 1), w = largeurTexte(C.nom, 30 * ECH) + 70 * ECH;
        rectR(ECR_L / 2 - w / 2, 18 * ECH, w, 52 * ECH, 26 * ECH, C4(0x8a5a2b, a));
        rectR(ECR_L / 2 - w / 2 + 3 * ECH, 18 * ECH, w - 6 * ECH, 48 * ECH, 24 * ECH, C4(0xf3d49a, a));
        texteC(C.nom, ECR_L / 2, 26 * ECH, 30 * ECH, C4(0x5a3a1c, a));
    }
    if (M.infoT > 0) {
        float a = clampf(M.infoT, 0, 1), w = largeurTexte(M.info, 24 * ECH) + 50 * ECH;
        rectR(ECR_L / 2 - w / 2, 86 * ECH, w, 44 * ECH, 22 * ECH, C4(0x2a2438, .85f * a));
        texteC(M.info, ECR_L / 2, 94 * ECH, 24 * ECH, C4(0xffffff, a));
    }
    if (TACTILE && !M.nlignes && !M.menu) {
        disque(ECR_L - 85 * ECH, ECR_H - 85 * ECH, 52 * ECH, C4(0xf6e1b5, .85f)); texteC("A", ECR_L - 85 * ECH, ECR_H - 106 * ECH, 36 * ECH, C4(0x5a3a1c, 1));
        rectR(ECR_L - 110 * ECH, 16 * ECH, 94 * ECH, 60 * ECH, 18 * ECH, C4(0xf6e1b5, .85f)); texteC("Menu", ECR_L - 63 * ECH, 32 * ECH, 24 * ECH, C4(0x5a3a1c, 1));
        for (int i = 0; i < 4; i++) if (DOIGTS[i].actif && DOIGTS[i].cote == 0) {
            disque(DOIGTS[i].x0, DOIGTS[i].y0, 70 * ECH, C4(0xffffff, .18f)); disque(DOIGTS[i].x, DOIGTS[i].y, 30 * ECH, C4(0xffffff, .45f));
        }
    }
    histoireDessiner2D();
    if (M.nlignes) boiteDialogue(M.lignes[M.ligne]);
    if (M.menu) {
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .35f));
        int n = M.menuEquipe ? P.n + 1 : 4;
        float w = 420 * ECH, x = ECR_L / 2 - w / 2, y = ECR_H / 2 - (n * 64 * ECH) / 2;
        panneau(x - 20 * ECH, y - 70 * ECH, w + 40 * ECH, n * 64 * ECH + 90 * ECH);
        texteC(M.menuEquipe ? "Ton équipe" : "Menu", ECR_L / 2, y - 56 * ECH, 30 * ECH, C4(0x5a3a1c, 1));
        for (int i = 0; i < n; i++) {
            float yy = y + i * 64 * ECH; int sel = i == M.menuSel;
            rectR(x, yy, w, 58 * ECH, 14 * ECH, sel ? C4(0xffd6b8, 1) : C4(0xf3ead9, 1));
            if (sel) rectR(x, yy, 8 * ECH, 58 * ECH, 4 * ECH, C4(0xe8642c, 1));
            if (!M.menuEquipe) {
                const char *it[4] = {"Équipe", "Carnet", "Sauvegarder", "Fermer"};
                texte(it[i], x + 24 * ECH, yy + 14 * ECH, 26 * ECH, C4(0x2b2236, 1));
            } else if (i == P.n) texte("Retour", x + 24 * ECH, yy + 14 * ECH, 26 * ECH, C4(0x2b2236, 1));
            else {
                Mon *m = &P.equipe[i]; char b[64];
                texte(m->surnom, x + 24 * ECH, yy + 6 * ECH, 24 * ECH, C4(0x2b2236, 1));
                snprintf(b, sizeof b, "Nv %d", m->niv); texte(b, x + w - 90 * ECH, yy + 6 * ECH, 22 * ECH, C4(0x6d6077, 1));
                barrePV(x + 24 * ECH, yy + 38 * ECH, w - 160 * ECH, 10 * ECH, (float)m->pv / m->pvmax);
                snprintf(b, sizeof b, "%d/%d", m->pv, m->pvmax); texte(b, x + w - 125 * ECH, yy + 30 * ECH, 18 * ECH, C4(0x6d6077, 1));
            }
        }
        if (M.menuEquipe) texteC("A : mettre en tête    B : retour", ECR_L / 2, y + n * 64 * ECH + 2 * ECH, 18 * ECH, C4(0x6d6077, 1));
    }
}
#include "promeneurs.h"
