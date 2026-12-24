/* ecrans.h — l'écran titre (le village qui tourne derrière) et le choix du premier Animone */
#pragma once

static struct { int sel, aSauvegarde; float t; int choix, choixAvant; Lecteur lect[3]; } T;

static void titreEntrer(void) {
    enligneQuitter();                    /* (une partie en ligne se ferme en revenant au titre) */
    if (!C.L) carteCharger("bourg-trefle");
    T.aSauvegarde = sauvegardeExiste(); T.sel = 0; T.t = 0;
    ETAT = E_TITRE;
}
static void nouvellePartie(void) { ETAT = E_CHOIX; T.choix = 1; T.choixAvant = -1; T.t = 0; for (int i = 0; i < 3; i++) T.lect[i] = lecteurNeuf(); }

static void commencer(int esp) {
    cJSON *d = cJSON_GetObjectItem(JEU, "depart");
    memset(&P, 0, sizeof P);
    P.bulles = (int)jnum(d, "bulles", 10); P.argent = (int)jnum(d, "argent", 500);
    P.equipe[0] = nouveauMon(esp, (int)jnum(d, "niveau", 5)); P.n = 1;
    P.vus[esp] = P.attrapes[esp] = 1;
    memset(&M, 0, sizeof M); M.camAngle = 0.5f;
    const char *carte = jstr(d, "carte", "bourg-trefle");
    carteCharger(carte);
    mondeEntrer(carte, C.aDepart ? C.departX : C.L / 2.f, C.aDepart ? C.departZ : C.H / 2.f);
    cJSON *t; cJSON_ArrayForEach(t, cJSON_GetObjectItem(d, "texte")) if (cJSON_IsString(t)) dire(t->valuestring);
    P.x = M.x; P.z = M.z;
    ngReprendre();         /* une Nouvelle partie+ : on reprend tout le reste de l'ancienne partie (progression.h) */
    sauvegarder();
}
/* la partie P vient d'être chargée (sauvegarde locale ou du NAS) : on y retourne */
static void continuerMonde(void) {
    memset(&M, 0, sizeof M); M.camAngle = 0.5f;
    C.id[0] = 0;
    mondeEntrer(P.carte, P.x, P.z); M.angle = P.angle;
    int x, z;                               /* la carte a changé depuis (le grand Bourg-Trèfle) : on ne reprend pas dans un mur */
    if (!C.interieur && !M.surf && !P.barque.dedans && (C.bloque[M.caseZ][M.caseX] == 1 || (solEau(C.sol[M.caseZ][M.caseX]) && C.bloque[M.caseZ][M.caseX])) && duelCaseLibre(M.caseX, M.caseZ, &x, &z)) trPoser(x + .5f, z + .5f, P.angle);
}
static void continuer(void) {
    if (!charger()) { nouvellePartie(); return; }
    continuerMonde();
}
/* les choix de l'écran titre : Continuer (s'il y a une sauvegarde), Nouvelle partie, Jouer en ligne */
static int titreChoix(int i) { return T.aSauvegarde ? i : i + 1; }
static const char *TITRE_CHOIX[3] = {"Continuer", "Nouvelle partie", "Jouer en ligne"};

static const char *departs(int i) {
    cJSON *a = cJSON_GetArrayItem(cJSON_GetObjectItem(cJSON_GetObjectItem(JEU, "depart"), "animones"), i);
    return cJSON_IsString(a) ? a->valuestring : "";
}
static void titreMaj(float dt) {
    T.t += dt;
    if (ETAT == E_TITRE && majTitreMaj(dt)) return;     /* une nouvelle version du jeu (maj.h) */
    if (ETAT == E_TITRE) {
        int n = T.aSauvegarde ? 3 : 2;
        if (IN.haut || IN.gauche) T.sel = (T.sel + n - 1) % n;
        if (IN.bas || IN.droite) T.sel = (T.sel + 1) % n;
        float w = 360 * ECH, x = ECR_L / 2 - w / 2, y0 = ECR_H * 0.52f;
        for (int i = 0; i < n; i++) if (touche(x, y0 + i * 74 * ECH, w, 62 * ECH)) { T.sel = i; IN.a = 1; }
        if (IN.a) { int c = titreChoix(T.sel); if (c == 0) continuer(); else if (c == 1) nouvellePartie(); else enligneEcran(); }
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
        if (i == T.choix && T.choix != T.choixAvant) lecteurRelancer(&T.lect[i], &espece(e)->modele, "saut-de-joie");
        if (lecteurFini(&T.lect[i], &espece(e)->modele)) lecteurJouer(&T.lect[i], &espece(e)->modele, "attente");
        lecteurAvancer(&T.lect[i], dt);
    }
    T.choixAvant = T.choix;
    if (IN.b || (TACTILE && touche(24 * ECH, 20 * ECH, 150 * ECH, 56 * ECH))) { titreEntrer(); return; }
    if (IN.a) { int e = espIdx(departs(T.choix)); if (e >= 0) commencer(e); }
}
static void titreDessiner3D(void) {
    Ambiance a = C.amb;
    if (ETAT != E_CHOIX) natureBrume(&a);
    ciel(a.cielHaut, a.ciel);
    if (ETAT != E_CHOIX) {
        float ang = T.t * 0.08f, r = 13;
        V3 cible = v3(C.L / 2.f, 0, C.H / 2.f), oeil = v3(cible.x + sinf(ang) * r, 8.5f, cible.z + cosf(ang) * r);
        natureScene(); scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(50 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), oeil, &a);
        natureCiel(); dessinerCarte(); dessinerEau(); animesSoufflesDessiner();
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
        float saut = i == T.choix && !espece(e)->modele.peau ? fabsf(sinf(T.t * 3)) * 0.12f : 0;
        V3 p = v3((i - 1) * esp, saut, 0);
        dessinerEspece(espece(e), m4mul(m4trans(p), m4mul(m4rotY(rot), m4echelle(v3(k, k, k)))), &T.lect[i], 0, 1, 1, 1, 1);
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
        int n = T.aSauvegarde ? 3 : 2; float bw = 360 * ECH, bx = ECR_L / 2 - bw / 2, y0 = ECR_H * 0.52f;
        for (int i = 0; i < n; i++) {
            const char *lab = TITRE_CHOIX[titreChoix(i)];
            float yy = y0 + i * 74 * ECH;
            if (i == T.sel) rectR(bx - 4 * ECH, yy - 4 * ECH, bw + 8 * ECH, 70 * ECH, 22 * ECH, C4(0xe8642c, 1));
            rectR(bx, yy, bw, 62 * ECH, 18 * ECH, C4(0xfffaf0, 1));
            texteC(lab, ECR_L / 2, yy + 15 * ECH, 30 * ECH, C4(0x2b2236, 1));
        }
        if (!TACTILE) texteC("A ou Entrée : choisir", ECR_L / 2, ECR_H - 44 * ECH, 20 * ECH, C4(0xffffff, .9f));
        majTitreDessiner();          /* la fenêtre de mise à jour (maj.h) */
        return;
    }
    if (TACTILE) { rectR(24 * ECH, 20 * ECH, 150 * ECH, 56 * ECH, 16 * ECH, C4(0xe6d8c0, 1)); texteC("Retour", 99 * ECH, 34 * ECH, 25 * ECH, C4(0x2b2236, 1)); }
    texteC("Choisis ton premier Animone", ECR_L / 2, 26 * ECH, 38 * ECH, C4(0xffffff, 1));
    int e = espIdx(departs(T.choix)); if (e < 0) return;
    Espece *s = espece(e);
    float w = 640 * ECH, h = 150 * ECH, x = ECR_L / 2 - w / 2, y = ECR_H - h - 24 * ECH;
    panneau(x, y, w, h);
    texte(s->nom, x + 26 * ECH, y + 16 * ECH, 34 * ECH, C4(0x2b2236, 1));
    for (int i = 0; i < s->ntypes; i++) { int t = typeIdx(s->types[i]); if (t < 0) continue; V3 c = TYPES[t].couleur;
        float tw = largeurTexte(TYPES[t].nom, 18 * ECH) + 20 * ECH, tx = x + 40 * ECH + largeurTexte(s->nom, 34 * ECH);
        rectR(tx, y + 24 * ECH, tw, 28 * ECH, 14 * ECH, (Coul){c.x, c.y, c.z, 1}); texte(TYPES[t].nom, tx + 10 * ECH, y + 27 * ECH, 18 * ECH, C4(0x2b2236, 1)); }
    texteBloc(s->desc, x + 26 * ECH, y + 64 * ECH, w - 52 * ECH, 21 * ECH, C4(0x4a4055, 1));
    texteC(TACTILE ? "Touche un Animone pour le voir, encore une fois pour le choisir" : "Gauche / droite pour changer, A pour choisir", ECR_L / 2, y - 34 * ECH, 19 * ECH, C4(0xffffff, .9f));
}

#if !defined(__SWITCH__) && !defined(__ANDROID__)
/* ---- les icônes : chaque Animone rendu depuis son modèle 3D en PNG 256 × 256 (fond transparent) ----
   Pour le repli 2D (contenu/animones2d/) et, plus tard, la réserve en boîtes. Lancé par tools/icones.sh. */
static int iconesEcrire(const char *dossier) {
    const int T_ICONE = 256;
    GLuint tex, prof, fbo;
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, T_ICONE, T_ICONE, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenRenderbuffers(1, &prof); glBindRenderbuffer(GL_RENDERBUFFER, prof);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, T_ICONE, T_ICONE);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, prof);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { SDL_Log("icônes : framebuffer incomplet"); return 0; }
    platMkdirP(dossier); char d[600]; snprintf(d, sizeof d, "%s/", dossier); platMkdirP(d);
    Ambiance a = ambianceDe("bourg-trefle", "jour");
    unsigned char *px = (unsigned char *)malloc((size_t)T_ICONE * T_ICONE * 4), *ligne = (unsigned char *)malloc((size_t)T_ICONE * 4);
    int n = 0;
    for (int i = 0; i < NESP; i++) {
        Espece *e = espece(i); if (!e->modele.mesh.n) { especeOublier(e); continue; }
        glViewport(0, 0, T_ICONE, T_ICONE); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        V3 oeil = v3(1.25f, 1.05f, 2.7f), cible = v3(0, 0.6f, 0);
        scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(34 * PI / 180, 1, 0.1f, 20), oeil, &a);
        Lecteur l = lecteurNeuf(); lecteurJouer(&l, &e->modele, "attente");
        dessinerModele(&e->modele, m4rotY(0.25f), &l, 0, 1, 1, 1, 1);
        glFinish(); glReadPixels(0, 0, T_ICONE, T_ICONE, GL_RGBA, GL_UNSIGNED_BYTE, px);
        for (int y = 0; y < T_ICONE / 2; y++) {   /* OpenGL lit de bas en haut */
            memcpy(ligne, px + (size_t)y * T_ICONE * 4, (size_t)T_ICONE * 4);
            memcpy(px + (size_t)y * T_ICONE * 4, px + (size_t)(T_ICONE - 1 - y) * T_ICONE * 4, (size_t)T_ICONE * 4);
            memcpy(px + (size_t)(T_ICONE - 1 - y) * T_ICONE * 4, ligne, (size_t)T_ICONE * 4);
        }
        char p[700]; snprintf(p, sizeof p, "%.600s/%.31s.png", dossier, e->id);
        if (stbi_write_png(p, T_ICONE, T_ICONE, 4, px, T_ICONE * 4)) n++; else SDL_Log("icône %s : écriture impossible", p);
        especeOublier(e);
    }
    free(px); free(ligne);
    glBindFramebuffer(GL_FRAMEBUFFER, 0); glDeleteFramebuffers(1, &fbo); glDeleteRenderbuffers(1, &prof); glDeleteTextures(1, &tex);
    return n;
}
/* ---- les personnages : chaque modèle (« modeles » d'apparence3d.json) dans plusieurs poses, en PNG (ANIMONE3D_PERSOS=<dossier>, pour regarder) ---- */
static int persosEcrire(const char *dossier) {
    const int T_P = getenv("T_PERSOS") ? atoi(getenv("T_PERSOS")) : 512;
    static const struct { const char *nom; float angle, phase, pas, course, assis; } PO[] = {{"face", .3f, 0, 0, 0, 0}, {"dos", 2.75f, 0, 0, 0, 0}, {"marche", .85f, 1.9f, 1, 0, 0}, {"course", 1.1f, 2.1f, 1, 1, 0}, {"assis", .7f, 0, 0, 0, 1}};
    GLuint tex, prof, fbo;
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, T_P, T_P, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenRenderbuffers(1, &prof); glBindRenderbuffer(GL_RENDERBUFFER, prof); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, T_P, T_P);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, prof);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    char d[600]; snprintf(d, sizeof d, "%.590s/", dossier); platMkdirP(d);
    Ambiance a = ambianceDe("bourg-trefle", "jour"); a.brumeProche = 50; a.brumeLoin = 100;
    unsigned char *px = (unsigned char *)malloc((size_t)T_P * T_P * 4); int n = 0, nm = apModeles();
    static char autres[60000]; char *ou[400]; int na = 0;                        /* d'autres apparences à regarder, séparées par « ; » */
    snprintf(autres, sizeof autres, "%s", getenv("ANIMONE3D_PERSO") ? getenv("ANIMONE3D_PERSO") : "");
    for (char *t = strtok(autres, ";"); t && na < 400; t = strtok(NULL, ";")) ou[na++] = t;
    if (na && getenv("ANIMONE3D_PERSO_SEUL")) nm = 0;
    for (int i = 0; i < nm + na; i++) {
        char id[32]; if (i < nm) snprintf(id, sizeof id, "%s", apModele(i, "id")); else snprintf(id, sizeof id, "essai%d", i - nm);
        Look l; lookLire(&l, i < nm ? apModele(i, "look") : ou[i - nm]); PersoM m; memset(&m, 0, sizeof m); persoConstruire(&l, &m);
        SDL_Log("%s : %d triangles (de loin : %d, au fond : %d)", id, m.c.n / 3, m.loin.n / 3, m.fond.n / 3);
        if (getenv("T_LOIN")) { Mesh t = m.c, *q = atoi(getenv("T_LOIN")) > 1 ? &m.fond : &m.loin; m.c = *q; *q = t; }
        for (int k = 0; k < (getenv("T_POSES") ? atoi(getenv("T_POSES")) : 5) && k < 5; k++) {
            glViewport(0, 0, T_P, T_P); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            V3 oeil = v3(0, 1.18f, 3.4f), cible = v3(0, .76f, 0);
            scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(29 * PI / 180, 1, 1, 8), oeil, &a);
            m.pas = PO[k].pas; m.course = PO[k].course; m.assis = PO[k].assis; m.phase = PO[k].phase;
            float os[OSP_N * 12]; persoPose(&m, 1, os); dessinerOs(&m.c, m4rotY(PO[k].angle), os, OSP_N, 1, 1, 1, 1);
            glFinish(); glReadPixels(0, 0, T_P, T_P, GL_RGBA, GL_UNSIGNED_BYTE, px);
            char p[700]; snprintf(p, sizeof p, "%.600s/%.31s-%s.png", dossier, id, PO[k].nom);
            stbi_flip_vertically_on_write(1); if (stbi_write_png(p, T_P, T_P, 4, px, T_P * 4)) n++; stbi_flip_vertically_on_write(0);
        }
        /* ANIMONE3D_GESTES=1 : en plus, tous les gestes (deux moments, et la canne à pêche) et tous les visages, de près */
        for (int k = 0; getenv("ANIMONE3D_GESTES") && k < 2 * GE_NB + EX_N; k++) {
            int ex = k - 2 * GE_NB, g = ex < 0 ? k / 2 : 0; m.pas = m.course = m.assis = 0; m.geste = g; m.gw = g > 0; m.gesteT = k % 2 ? .95f : .32f; m.expr = ex > 0 ? ex : 0; m.exprT = 1; m.e = 1; m.pres = 1;
            gestePose(g, m.gesteT, &m.gp); { Visage v; visageDe(exprDe(&m), &v); for (int s = 0; s < 2; s++) { m.sMonte[s] = v.monte[s]; m.sIncl[s] = v.incline[s]; } }
            glViewport(0, 0, T_P, T_P); glClearColor(.75f, .85f, .92f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            V3 oeil = ex < 0 ? v3(0, 1.35f, 4.4f) : v3(0, 1.12f, 2.1f), cible = v3(0, ex < 0 ? .85f : 1.07f, 0); float a0 = ex < 0 ? .55f : .25f;
            scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(29 * PI / 180, 1, .5f, 12), oeil, &a);
            float os[OSP_N * 12]; persoPose(&m, 1, os); M4 base = m4rotY(a0); dessinerOs(&m.c, base, os, OSP_N, 1, 1, 1, 1); visageDessiner(&m, base, os);
            for (int s = 0; s < 2; s++) m.main[s] = m4point(base, m4point(persoOsM4(os, OSP_AVBRAS + s), v3(s ? -.215f : .215f, .4f, .01f))); peCanne(&m, a0); jardinOutil(&m, a0);
            glFinish(); glReadPixels(0, 0, T_P, T_P, GL_RGBA, GL_UNSIGNED_BYTE, px);
            char p[700]; if (ex < 0) snprintf(p, sizeof p, "%.600s/%.31s-g%02d-%c.png", dossier, id, g, k % 2 ? 'b' : 'a'); else snprintf(p, sizeof p, "%.600s/%.31s-v%02d.png", dossier, id, ex);
            stbi_flip_vertically_on_write(1); if (stbi_write_png(p, T_P, T_P, 4, px, T_P * 4)) n++; stbi_flip_vertically_on_write(0);
        }
        persoLiberer(&m);
    }
    free(px); glBindFramebuffer(GL_FRAMEBUFFER, 0); glDeleteFramebuffers(1, &fbo); glDeleteRenderbuffers(1, &prof); glDeleteTextures(1, &tex);
    return n;
}
/* ---- les bâtiments, décors et meubles, en PNG, pour regarder : ANIMONE3D_MODELES=<dossier> et ANIMONE3D_VOIR=<liste séparée par « ; »> :
   « batiments » ou « meubles » (tous, en planches), un nom de bâtiment, de décor ou de meuble (« lit@cottage » : sa variante), « carte:<id>:x:z:distance:angle:hauteur » (une vue d'une carte).
   ANIMONE3D_OUVERT=1 : portes ouvertes ; ANIMONE3D_ANGLE=<degrés>. ---- */
static int modelesEcrire(const char *dossier) {
    enum { PLL = 1280, PLH = 960, COLS = 4, RANGS = 3 }; GLuint tex, prof, fbo; char d[600]; snprintf(d, sizeof d, "%.590s/", dossier); platMkdirP(d);
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, PLL, PLH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenRenderbuffers(1, &prof); glBindRenderbuffer(GL_RENDERBUFFER, prof); glRenderbufferStorage(GL_RENDERBUFFER, 0x81A6 /* 24 bits (OES_depth24) : comme la fenêtre du jeu */, PLL, PLH);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, prof);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    static struct { char nom[80]; int meuble; } L[300]; static int MO[64]; int n = 0, ecrits = 0, nmo = 0; static char voir[8000]; snprintf(voir, sizeof voir, "%s", getenv("ANIMONE3D_VOIR") ? getenv("ANIMONE3D_VOIR") : "batiments;meubles");
    unsigned char *px = (unsigned char *)malloc(PLL * PLH * 4); float ouvert = getenv("ANIMONE3D_OUVERT") ? (float)atof(getenv("ANIMONE3D_OUVERT")) : 0, ang = getenv("ANIMONE3D_ANGLE") ? (float)atof(getenv("ANIMONE3D_ANGLE")) * PI / 180 : .5f;
    decorJSON(""); meubleJSON("");
    #define ECRIRE(...) do { glFinish(); glReadPixels(0, 0, PLL, PLH, GL_RGBA, GL_UNSIGNED_BYTE, px); for (int q = 3; q < PLL * PLH * 4; q += 4) px[q] = 255; \
        char ch[700]; int l = snprintf(ch, sizeof ch, "%.600s/", dossier); snprintf(ch + l, sizeof ch - (size_t)l, __VA_ARGS__); stbi_flip_vertically_on_write(1); if (stbi_write_png(ch, PLL, PLH, 4, px, PLL * 4)) ecrits++; stbi_flip_vertically_on_write(0); } while (0)
    for (char *suite, *t = strtok_r(voir, ";", &suite); t && n < 300; t = strtok_r(NULL, ";", &suite)) {
        cJSON *it;
        if (!strcmp(t, "batiments")) { cJSON_ArrayForEach(it, cJSON_GetObjectItem(DECORS_J, "decors")) if (estBatiment(jstr(it, "nom", "")) && n < 300) snprintf(L[n++].nom, 80, "%s", jstr(it, "nom", "")); }
        else if (!strcmp(t, "meubles")) { cJSON_ArrayForEach(it, cJSON_GetObjectItem(MEUBLES_J, "meubles")) if (n < 300) { L[n].meuble = 1; snprintf(L[n++].nom, 80, "%s", jstr(it, "sorte", "")); } }
        else if (!strncmp(t, "monture:", 8)) { int e = espIdx(t + 8); if (!strcmp(t + 8, "toutes")) { for (int i = 0; i < NESP && nmo < 64; i++) if (monturePeut(i)) MO[nmo++] = i; } else if (e >= 0 && nmo < 64) MO[nmo++] = e; }      /* le héros sur le dos d'un Animone (transports.h) */
        else if (!strncmp(t, "carte:", 6)) {
            char id[48] = ""; float x = 5, z = 5, dist = 8, an = 0, inc = 35; sscanf(t + 6, "%47[^:]:%f:%f:%f:%f:%f", id, &x, &z, &dist, &an, &inc);
            if (!carteCharger(id)) { SDL_Log("carte introuvable : %s", id); continue; }
            C.amb = ambianceMoment(C.ambBase); an *= PI / 180; inc *= PI / 180; V3 cible = v3(x, hauteurSol(x, z) + .7f, z), oeil = vadd(cible, vmul(v3(sinf(an) * cosf(inc), sinf(inc), cosf(an) * cosf(inc)), dist));
            ANH.x = x; ANH.z = z; ANH.angle = PI; if (!ouvert) ANH.x = -99;
            for (int im = 0; im < 40; im++) { TEMPS += .05f; glViewport(0, 0, PLL, PLH); glClearColor(.5f, .7f, .9f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); memset(&STATS, 0, sizeof STATS); ECR_L = PLL; ECR_H = PLH;
                ciel(C.amb.cielHaut, C.amb.ciel); scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(50 * PI / 180, (float)PLL / PLH, .1f, 120), oeil, &C.amb); dessinerCarte(); dessinerEau(); animesSoufflesDessiner(); }
            SDL_Log("%s : %d appels, %d triangles", id, STATS.appels, STATS.triangles);
            ECRIRE("carte-%s-%d-%d.png", id, (int)x, (int)z);
        } else { char so[80]; snprintf(so, sizeof so, "%s", t); char *ar = strchr(so, '@'); if (ar) *ar = 0; L[n].meuble = meubleJSON(so) != NULL; snprintf(L[n++].nom, 80, "%s", t); }
    }
    memset(&C, 0, sizeof C); C.L = C.H = 9; for (int y = 0; y < 9; y++) for (int x = 0; x < 9; x++) { C.niv[y][x] = 1; C.sol[y][x] = '.'; }
    Ambiance a = ambianceDe("bourg-trefle", "jour"); a.brumeProche = 50; a.brumeLoin = 100; TEMPS = 3;
    int cols = n == 1 ? 1 : n <= 4 ? 2 : COLS, rangs = n == 1 ? 1 : n <= 4 ? 2 : RANGS, parP = cols * rangs;
    for (int i = 0; i < n; i++) {
        int k = i % parP; if (!k) { glViewport(0, 0, PLL, PLH); glClearColor(.72f, .84f, .7f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); }
        Constr c = {0}; animesVider(-1); ANIM_MODE = 1; float hy = hauteurSol(4.5f, 4.5f);
        if (L[i].meuble) { MB = m4trans(v3(4.5f, hy, 4.5f)); char so[80]; snprintf(so, sizeof so, "%s", L[i].nom); char *ar = strchr(so, '@'); if (ar) *ar++ = 0; cJSON *mj = meubleJSON(so), *va = varianteDe(mj, ar); meubleFormes(&c, va ? va : mj); } else decorEssai(&c, L[i].nom, 4, 4);
        ANIM_MODE = 0; float r = .5f, yh = .5f; for (int s = 0; s < c.n; s++) { const float *q = c.v + (size_t)s * VF; r = fmaxf(r, fmaxf(fabsf(q[0] - 4.5f), fabsf(q[2] - 4.5f))); yh = fmaxf(yh, q[1] - hy); }
        int tri = c.n / 3; for (int s = 0; s < NANI; s++) for (int g = 0; g < ANI[s].a->n; g++) tri += ANI[s].a->g[g].m.n / 3;
        SDL_Log("%s : %d triangles, rayon %.2f, haut %.2f", L[i].nom, tri, r, yh);
        glViewport(k % cols * PLL / cols, PLH - (k / cols + 1) * PLH / rangs, PLL / cols, PLH / rangs); glClear(GL_DEPTH_BUFFER_BIT);
        float t = fmaxf(yh * .62f, r * 1.05f); V3 cible = v3(4.5f, hy + yh * .48f, 4.5f), oeil = vadd(cible, vmul(v3(sinf(ang) * .92f, .38f, cosf(ang) * .92f), t * 3.6f));
        scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(33 * PI / 180, (float)PLL / cols / (PLH / rangs), .2f, 60), oeil, &a);
        Mesh m = envoyer(&c); dessinerM(&m, m4id()); liberer(&m); for (int s = 0; s < NANI; s++) animeDessiner(ANI[s].a, ANI[s].b, v3(1, 1, 1), 1, ouvert); animesSoufflesDessiner();
        if (k == parP - 1 || i == n - 1) ECRIRE("planche-%02d.png", i / parP);
    }
    joueurMaillage();
    for (int i = 0; i < nmo; i++) { int k = i % 12, c = 4, li = 3; if (!k) { glViewport(0, 0, PLL, PLH); glClearColor(.72f, .84f, .7f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); }
        glViewport(k % c * PLL / c, PLH - (k / c + 1) * PLH / li, PLL / c, PLH / li); glClear(GL_DEPTH_BUFFER_BIT); Espece *e = espece(MO[i]); float t = montureTaille(e), h = e->modele.assise.y * t + 1.1f; Mon mo; memset(&mo, 0, sizeof mo); mo.esp = MO[i]; Lecteur l = lecteurNeuf(); lecteurJouer(&l, &e->modele, getenv("ANIMONE3D_ANIM") ? getenv("ANIMONE3D_ANIM") : "attente"); lecteurAvancer(&l, .3f);
        V3 cible = v3(4.5f, h * .5f, 4.5f), oeil = vadd(cible, v3(sinf(ang + .6f) * h * 2.1f, h * .5f, cosf(ang + .6f) * h * 2.1f)); scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(33 * PI / 180, (float)PLL / c / (PLH / li), .2f, 60), oeil, &a);
        TEMPS += 1; montureDessiner(&mo, e, v3(4.5f, 0, 4.5f), 0, &l, TRD.selle[i % (TRD.nselle ? TRD.nselle : 1)].id, 1, 0, &JOUEUR);
        SDL_Log("%s (%s) : taille %.2f, dos %.2f m de haut, %.2f de large", e->id, e->squelette, t, e->modele.assise.y * t, e->modele.assiseR * t);
        if (k == 11 || i == nmo - 1) ECRIRE("montures-%02d.png", i / 12); }
    #undef ECRIRE
    free(px); glBindFramebuffer(GL_FRAMEBUFFER, 0); return ecrits;
}
/* ---- les menus : chaque page avec un sac bien rempli, en PNG (ANIMONE3D_MENUS=<dossier>, pour regarder ; ANIMONE3D_VOIR=<nom>;<nom>… : seulement celles-là,
   ANIMONE3D_TACTILE=1 : comme au doigt) ---- */
static int menusEcrire(const char *dossier) {
    platMkdirP(dossier); char d[600]; snprintf(d, sizeof d, "%.590s/", dossier); platMkdirP(d); int n = 0;
    SDL_GL_GetDrawableSize(WIN, &ECR_L, &ECR_H); unsigned char *px = (unsigned char *)malloc((size_t)ECR_L * ECR_H * 4);
    char voir[600]; snprintf(voir, sizeof voir, ";%s;", getenv("ANIMONE3D_VOIR") ? getenv("ANIMONE3D_VOIR") : "");
    const char *carte = "bourg-trefle"; ETAT = E_MONDE; histoireCharger(); heureForcee = 11; OPT.rencontres = 0; mondeEntrer(carte, 24.5f, 8.5f); M.banniere = 0; M.nlignes = 0; M.infoT = 0; P.argent = 12850; P.bulles = 14; P.n = 0; P.nsac = 0;
    static const char *EQ[] = {"trefflin", "bulloutre", "mimouton"}; for (int k = 0; k < 6; k++) { int e = k * 7; for (int i = 0; k < 3 && i < NESP; i++) if (!strcmp(ESP[i].id, EQ[k])) e = i; P.equipe[P.n++] = nouveauMon(e, 8 + k * 5); }
    P.equipe[1].pv /= 3; snprintf(P.equipe[0].tenu, sizeof P.equipe[0].tenu, "amulette-feuille"); for (int i = 0; i < 80; i++) P.vus[i] = P.attrapes[i] = i % 5 != 3;
    { cJSON *o; int k = 0; cJSON_ArrayForEach(o, cJSON_GetObjectItem(OBJETS, "objets")) { const char *t = jstr(o, "type", ""); if (k++ % (!strcmp(t, "meuble") ? 9 : 2) == 0) sacAjouter(jstr(o, "id", ""), 1 + k * 7 % 23); } }
    plantesCharger(); if (getenv("ANIMONE3D_DOIGT")) { TACTILE = 1; UI_GRAND = 1; }
    for (int i = 0; i < NCITEM; i++) if (i % 3) { if (!collConnu(CITEM[i].id)) snprintf(P.collec[P.ncollec++], sizeof P.collec[0], "%s", CITEM[i].id); }
    static const char *PAGES[] = {"menu", "menu-village", "menu-collection", "menu-systeme", "equipe", "fiche", "sac", "sac-soins", "sac-maison", "sac-tresors", "sac-qui", "boutique", "boutique-meubles", "cuisine", "etabli", "marmite", "collections", "nature", "nature-insectes", "commandes", "evenement", "evenement-echoppe", "ferme-tableau", "ferme-animaux", "ferme-arbres", "ferme-concours", "ferme-vente", "animopedia", "options", "badges", "carnet", "reserve", "graines", "competences", "aventures", "saison", "maison-travaux", "maison-ensembles", "maison-note", "missions", "apparence", "recu", "combat-menu", "combat-sac", "combat-equipe"};
    for (size_t p = 0; p < sizeof PAGES / sizeof PAGES[0]; p++) {
        char c[60]; snprintf(c, sizeof c, ";%s;", PAGES[p]); if (strlen(voir) > 2 && !strstr(voir, c)) continue;
        const char *q = PAGES[p]; pageOuvrir(PG_AUCUNE); MIS.ouvert = 0; H.carnet = 0; MX.on = 0; ETAT = E_MONDE; static Habitant marchand; memset(&marchand, 0, sizeof marchand); snprintf(marchand.nom, sizeof marchand.nom, "Capucine");
#define P_EST(x) !strcmp(q, x)
        if (!strncmp(q, "menu", 4)) { menuOuvrir(); if (q[4]) MN.sel = menuIdx(P_EST("menu-village") ? MN_COMPET : P_EST("menu-collection") ? MN_COLLEC : MN_OPTIONS); }
        else if (P_EST("equipe")) pageOuvrir(PG_EQUIPE);
        else if (P_EST("fiche")) { pageOuvrir(PG_FICHE); MN.fiche = 0; }
        else if (!strncmp(q, "sac", 3)) { pageOuvrir(PG_SAC); sacOnglet(P_EST("sac-soins") ? 1 : P_EST("sac-maison") ? 5 : P_EST("sac-tresors") ? 6 : 0); { int l[MAX_SAC + 1], nl = sacListe(l); if (nl > 9) MN.sel = l[9]; } if (P_EST("sac-qui")) { MN.cible = 1; MN.sel = 0; } }
        else if (!strncmp(q, "boutique", 8)) { static const char *V[2][9] = {{"bulle", "super-bulle", "baie-douce", "nectar", "etoile-reveil", "repulsif", "graine-tomate", "booster-duel", "lunettes-savant"}, {"meuble-lit-noel", "meuble-canape-standard", "meuble-lampe-asie", "meuble-frigo-moderne", "meuble-bibliotheque", "meuble-plante-standard", "meuble-tapis-noel", "meuble-theiere", "meuble-horloge-rustique"}};
            for (int k = 0; k < 9; k++) snprintf(marchand.vend[marchand.nvend++], sizeof marchand.vend[0], "%s", V[q[8] != 0][k]); MN.marchand = &marchand; pageOuvrir(PG_BOUTIQUE); MN.sel = 1; }
        else if (P_EST("cuisine") || P_EST("etabli") || P_EST("marmite")) { V.lieu = q[0] == 'e'; carnetRecettesOuvrir(V.lieu); V.carnet = 0; MN.sel = 2; if (q[0] == 'm') { MX.on = 1; MX.nl = 0; for (int k = 0; k < P.nsac && MX.nl < 12; k++) if (!strcmp(jstr(objetDe(P.sac[k].id), "type", ""), "ingredient")) snprintf(MX.l[MX.nl++], sizeof MX.l[0], "%s", P.sac[k].id); MX.n = 0; for (int k = 0; k < 2; k++) snprintf(MX.ing[MX.n++], sizeof MX.ing[0], "%s", MX.l[k]); } }
        else if (P_EST("collections")) { pageOuvrir(PG_COLLEC); MN.sel = 1; }
        else if (!strncmp(q, "nature", 6)) { fauneCharger(); for (int i = 0; i < NFAU; i++) if (i % 3) { int k = faunePart(FAU[i].id, 1); P.faune[k].n = 1 + i % 4; P.faune[k].best = FAU[i].tmax; P.faune[k].don = i % 2; } museeOuvrir(q[6] != 0); MN.sel = 1; }
        else if (P_EST("commandes")) commandesOuvrir();
        else if (P_EST("evenement") || P_EST("evenement-echoppe")) { EV.force = 1; evtChoisir(); if (evtOn()) { P.evt.n = 40; sacAjouter(evtMonnaie(), 60); evtPageOuvrir(); if (P_EST("evenement-echoppe")) EV.onglet = 2; } }
        else if (!strncmp(q, "ferme-", 6)) { fermeCharger(); for (int k = 0; k < FE.narbre; k++) sacAjouter(FE.arbre[k].plant, 1); sacAjouter("radis", 4); sacAjouter("aubergine", 3); sacAjouter("legume-dore", 1);
            fermeOuvrir(P_EST("ferme-tableau") ? FP_TABLEAU : P_EST("ferme-animaux") ? FP_ANIMAUX : P_EST("ferme-arbres") ? FP_ARBRES : P_EST("ferme-concours") ? FP_CONCOURS : FP_VENTE); MN.sel = 1; }
        else if (P_EST("animopedia")) { pageOuvrir(PG_DEX); MN.sel = 2; }
        else if (P_EST("qualite")) { pageOuvrir(PG_QUALITE); MN.sel = 1; }
        else if (P_EST("options")) { pageOuvrir(PG_OPTIONS); MN.sel = 1; }
        else if (P_EST("badges")) { histoireCharger(); poserDrap("badge-feuille"); pageOuvrir(PG_BADGES); }
        else if (P_EST("carnet")) { for (int i = 0; i < 9 && i < NQU; i++) { char dr[64]; snprintf(dr, sizeof dr, "quete:%s", QU[i].id); poserDrap(dr); } carnetOuvrir(); }
        else if (P_EST("reserve")) { P.nres = 0; for (int k = 0; k < 9; k++) P.reserve[P.nres++] = nouveauMon(20 + k * 3, 6 + k); reserveOuvrir(0); }
        else if (P_EST("graines")) { VQ.nliste = 0; for (int p2 = 0; p2 < NPLANTES && VQ.nliste < 9; p2++) snprintf(VQ.liste[VQ.nliste++], 32, "%s", PLANTES[p2].id); pageOuvrir(PG_GRAINES); }
        else if (P_EST("competences")) pageOuvrir(PG_COMPET);
        else if (P_EST("aventures")) pageOuvrir(PG_AVENTURES);
        else if (P_EST("saison")) { progressionCharger(); pageOuvrir(PG_SAISON); MN.sel = 1; }
        else if (P_EST("missions")) missionsOuvrir();
        else if (P_EST("apparence")) grOuvrir();
        else if (!strncmp(q, "maison-", 7)) { MP.onglet = P_EST("maison-travaux") ? MO_TRAVAUX : P_EST("maison-ensembles") ? MO_ENSEMBLES : MO_NOTE; pageOuvrir(PG_MAISON); MN.sel = 1; }
        else if (P_EST("recu")) { sacAjouter("baie-douce", 3); sacAjouter("meuble-lit-noel", 1); sacAjouter("tarte-baies", 1); dire("Tu reçois 3 x Baie Douce !"); }
        else { combatDemarrer(3, 9); B.intro = 9; B.etat = P_EST("combat-menu") ? B_MENU : B_EQUIPE; B.nev = B.iev = 0; if (P_EST("combat-sac")) sacOuvrirCombat(); }
#undef P_EST
        for (int im = 0; im < 14; im++) {      /* quelques images : les textures et les modèles se lisent au fur et à mesure */
            TEMPS += .05f; gTime += .05f; IMAGE_NO++; memset(&STATS, 0, sizeof STATS); glViewport(0, 0, ECR_L, ECR_H); glClearColor(.5f, .7f, .9f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            if (im == 13) { if (ETAT == E_COMBAT) combatDessiner3D(); else mondeDessiner3D(); }
            debut2D(); if (ETAT == E_COMBAT) combatDessiner2D(); else mondeDessiner2D(); fin2D();
        }
        SDL_Log("%s : %d appels de dessin", q, STATS.appels);
        glFinish(); glReadPixels(0, 0, ECR_L, ECR_H, GL_RGBA, GL_UNSIGNED_BYTE, px); for (int k = 3; k < ECR_L * ECR_H * 4; k += 4) px[k] = 255;
        char ch[700]; snprintf(ch, sizeof ch, "%.590s/%s.png", dossier, q); stbi_flip_vertically_on_write(1); if (stbi_write_png(ch, ECR_L, ECR_H, 4, px, ECR_L * 4)) n++; stbi_flip_vertically_on_write(0);
        M.nlignes = 0;
    }
    free(px); return n;
}
#endif
