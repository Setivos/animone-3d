/* ecrans.h — l'écran titre (le village qui tourne derrière) et le choix du premier Animone */
#pragma once

static struct { int sel, aSauvegarde; float t; int choix, choixAvant; Lecteur lect[3]; } T;

static void titreEntrer(void) {
    if (!C.L) carteCharger("bourg-trefle");
    T.aSauvegarde = sauvegardeExiste(); T.sel = 0; T.t = 0;
    ETAT = E_TITRE;
}
static void nouvellePartie(void) { ETAT = E_CHOIX; T.choix = 1; T.choixAvant = -1; T.t = 0; for (int i = 0; i < 3; i++) T.lect[i] = lecteurNeuf(); }

static void commencer(int esp) {
    cJSON *d = cJSON_GetObjectItem(JEU, "depart");
    memset(&P, 0, sizeof P);
    P.bulles = (int)jnum(d, "bulles", 10);
    P.equipe[0] = nouveauMon(esp, (int)jnum(d, "niveau", 5)); P.n = 1;
    P.vus[esp] = P.attrapes[esp] = 1;
    memset(&M, 0, sizeof M); M.camAngle = 0.5f;
    const char *carte = jstr(d, "carte", "bourg-trefle");
    carteCharger(carte);
    mondeEntrer(carte, C.aDepart ? C.departX : C.L / 2.f, C.aDepart ? C.departZ : C.H / 2.f);
    cJSON *t; cJSON_ArrayForEach(t, cJSON_GetObjectItem(d, "texte")) if (cJSON_IsString(t)) dire(t->valuestring);
    P.x = M.x; P.z = M.z; sauvegarder();
}
static void continuer(void) {
    if (!charger()) { nouvellePartie(); return; }
    memset(&M, 0, sizeof M); M.camAngle = 0.5f;
    C.id[0] = 0;
    mondeEntrer(P.carte, P.x, P.z); M.angle = P.angle;
}

static const char *departs(int i) {
    cJSON *a = cJSON_GetArrayItem(cJSON_GetObjectItem(cJSON_GetObjectItem(JEU, "depart"), "animones"), i);
    return cJSON_IsString(a) ? a->valuestring : "";
}
static void titreMaj(float dt) {
    T.t += dt;
    if (ETAT == E_TITRE) {
        int n = T.aSauvegarde ? 2 : 1;
        if (IN.haut || IN.gauche) T.sel = (T.sel + n - 1) % n;
        if (IN.bas || IN.droite) T.sel = (T.sel + 1) % n;
        float w = 360 * ECH, x = ECR_L / 2 - w / 2, y0 = ECR_H * 0.58f;
        for (int i = 0; i < n; i++) if (touche(x, y0 + i * 74 * ECH, w, 62 * ECH)) { T.sel = i; IN.a = 1; }
        if (IN.a) { if (T.aSauvegarde && T.sel == 0) continuer(); else nouvellePartie(); }
        return;
    }
    /* le choix du premier Animone */
    if (IN.gauche) T.choix = (T.choix + 2) % 3;
    if (IN.droite) T.choix = (T.choix + 1) % 3;
    for (int i = 0; i < 3; i++) if (touche(ECR_L * (0.2f + i * 0.3f) - 150 * ECH, ECR_H * 0.18f, 300 * ECH, ECR_H * 0.5f)) {
        if (T.choix == i) IN.a = 1; else T.choix = i;
    }
    /* les animations : celui qu'on regarde saute de joie, puis attend */
    for (int i = 0; i < 3; i++) {
        int e = espIdx(departs(i)); if (e < 0) continue;
        if (i == T.choix && T.choix != T.choixAvant) lecteurRelancer(&T.lect[i], &ESP[e].modele, "saut-de-joie");
        if (lecteurFini(&T.lect[i], &ESP[e].modele)) lecteurJouer(&T.lect[i], &ESP[e].modele, "attente");
        lecteurAvancer(&T.lect[i], dt);
    }
    T.choixAvant = T.choix;
    if (IN.b) { titreEntrer(); return; }
    if (IN.a) { int e = espIdx(departs(T.choix)); if (e >= 0) commencer(e); }
}
static void titreDessiner3D(void) {
    Ambiance a = C.amb;
    ciel(a.cielHaut, a.ciel);
    if (ETAT == E_TITRE) {
        float ang = T.t * 0.08f, r = 13;
        V3 cible = v3(C.L / 2.f, 0, C.H / 2.f), oeil = v3(cible.x + sinf(ang) * r, 8.5f, cible.z + cosf(ang) * r);
        scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(50 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
        dessinerCarte(); dessinerEau();
        return;
    }
    V3 oeil = v3(0, 1.6f, 5.2f), cible = v3(0, 0.6f, 0);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(45 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
    if (!B.arene.n) construireArene();
    dessinerM(&B.arene, m4trans(v3(0, 0, -1)));
    float esp = ECR_L / (float)ECR_H > 1.5f ? 2.3f : 1.6f;
    for (int i = 0; i < 3; i++) {
        int e = espIdx(departs(i)); if (e < 0) continue;
        float k = (i == T.choix ? 1.25f : 0.95f) * ESP[e].echelle, rot = i == T.choix ? T.t * 1.2f : 0.25f * (1 - i);
        float saut = i == T.choix && !ESP[e].modele.peau ? fabsf(sinf(T.t * 3)) * 0.12f : 0;
        V3 p = v3((i - 1) * esp, saut, 0);
        dessinerModele(&ESP[e].modele, m4mul(m4trans(p), m4mul(m4rotY(rot), m4echelle(v3(k, k, k)))), &T.lect[i], 1, 1, 1, 1);
        dessinerOmbre(v3(p.x, 0, 0), 0.5f * k);
    }
}
static void titreDessiner2D(void) {
    if (ETAT == E_TITRE) {
        float w = 520 * ECH, h = 150 * ECH, x = ECR_L / 2 - w / 2, y = ECR_H * 0.16f;
        rectR(x, y + 6 * ECH, w, h, 30 * ECH, C4(0x000000, .25f));
        rectR(x, y, w, h, 30 * ECH, C4(0x8a5a2b, 1)); rectR(x + 5 * ECH, y + 5 * ECH, w - 10 * ECH, h - 10 * ECH, 26 * ECH, C4(0xf6e1b5, 1));
        texteC("Animone", ECR_L / 2, y + 16 * ECH, 74 * ECH, C4(0xe8642c, 1));
        texteC("en 3D  ·  prototype", ECR_L / 2, y + 100 * ECH, 26 * ECH, C4(0x5a3a1c, 1));
        int n = T.aSauvegarde ? 2 : 1; float bw = 360 * ECH, bx = ECR_L / 2 - bw / 2, y0 = ECR_H * 0.58f;
        for (int i = 0; i < n; i++) {
            const char *lab = T.aSauvegarde && i == 0 ? "Continuer" : "Nouvelle partie";
            float yy = y0 + i * 74 * ECH;
            if (i == T.sel) rectR(bx - 4 * ECH, yy - 4 * ECH, bw + 8 * ECH, 70 * ECH, 22 * ECH, C4(0xe8642c, 1));
            rectR(bx, yy, bw, 62 * ECH, 18 * ECH, C4(0xfffaf0, 1));
            texteC(lab, ECR_L / 2, yy + 15 * ECH, 30 * ECH, C4(0x2b2236, 1));
        }
        texteC("A ou Entrée : choisir", ECR_L / 2, ECR_H - 44 * ECH, 20 * ECH, C4(0xffffff, .9f));
        return;
    }
    texteC("Choisis ton premier Animone", ECR_L / 2, 26 * ECH, 38 * ECH, C4(0xffffff, 1));
    int e = espIdx(departs(T.choix)); if (e < 0) return;
    Espece *s = &ESP[e];
    float w = 640 * ECH, h = 150 * ECH, x = ECR_L / 2 - w / 2, y = ECR_H - h - 24 * ECH;
    panneau(x, y, w, h);
    texte(s->nom, x + 26 * ECH, y + 16 * ECH, 34 * ECH, C4(0x2b2236, 1));
    for (int i = 0; i < s->ntypes; i++) { int t = typeIdx(s->types[i]); if (t < 0) continue; V3 c = TYPES[t].couleur;
        float tw = largeurTexte(TYPES[t].nom, 18 * ECH) + 20 * ECH, tx = x + 40 * ECH + largeurTexte(s->nom, 34 * ECH);
        rectR(tx, y + 24 * ECH, tw, 28 * ECH, 14 * ECH, (Coul){c.x, c.y, c.z, 1}); texte(TYPES[t].nom, tx + 10 * ECH, y + 27 * ECH, 18 * ECH, C4(0x2b2236, 1)); }
    texteBloc(s->desc, x + 26 * ECH, y + 64 * ECH, w - 52 * ECH, 21 * ECH, C4(0x4a4055, 1));
    texteC("Gauche / droite pour changer, A pour choisir", ECR_L / 2, y - 34 * ECH, 19 * ECH, C4(0xffffff, .9f));
}
