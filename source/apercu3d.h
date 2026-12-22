/* apercu3d.h — l'aperçu 3D de l'Animopédia (demande de steve, 2026-12-22).
   - Dans l'Animopédia, l'Animone choisi tourne en 3D dans le panneau de droite (dexApercu) ; son image 2D le remplace le temps
     de lire le modèle : on ne le lit que si l'on reste un peu dessus (tourner les pages reste fluide sur Switch).
   - A (ou « Voir en 3D ») ouvre PG_APERCU : l'Animone en grand sur un socle, la liste de ses animations à gauche.
     Haut / bas : l'animation ; A : la rejouer ; gauche / droite (ou L / R) : l'Animone d'avant ou d'après parmi ceux qu'on a vus ;
     stick droit : tourner et zoomer ; Y : son cri. Au doigt : glisser sur l'Animone le tourne, pincer zoome.
   Un Animone seulement aperçu reste une silhouette, comme son image dans l'Animopédia.
   apercuDebut / apercuFin : une petite scène 3D dans un rectangle de la toile (sert aussi à fluidite.h). Inclus après garde_robe.h. */
#pragma once

/* une scène 3D dans le rectangle x, y, w, h de la toile ; 0 : trop petit, rien à dessiner (et pas d'apercuFin) */
static int apercuDebut(float x, float y, float w, float h, V3 oeil, V3 cible) {
    fin2D();                                           /* ce qui est déjà dessiné en 2D passe d'abord */
    int vx = (int)SXv(x), vy = (int)SYv(y), vw = (int)(w * K2), vh = (int)(h * K2);
    if (vw < 8 || vh < 8) return 0;
    glViewport(vx, ECR_H - vy - vh, vw, vh);
    glEnable(GL_SCISSOR_TEST); glScissor(vx, ECR_H - vy - vh, vw, vh); glDepthMask(GL_TRUE); glClear(GL_DEPTH_BUFFER_BIT);
    Ambiance a = C.amb; a.nuit = 0; a.brumeProche = 50; a.brumeLoin = 100;
    a.soleil = v3(.4f, .8f, .6f); a.soleilC = v3(1, .97f, .9f); a.ciel = v3(.75f, .82f, .9f); a.sol = v3(.55f, .5f, .45f);
    scene3D(m4regard(oeil, cible, v3(0, 1, 0)), m4persp(34 * PI / 180, (float)vw / vh, 0.1f, 60), oeil, &a);
    return 1;
}
static void apercuFin(void) { glDisable(GL_SCISSOR_TEST); glViewport(0, 0, ECR_L, ECR_H); }

/* l'Animone en 3D ; silhouette : d'une seule couleur sombre */
static void apercuEspece(Espece *e, float angle, const Lecteur *l, int silhouette) {
    if (silhouette) { glUseProgram(P3OS); glUniform1f(U3OS.brut, 1); glUseProgram(P3); glUniform1f(U3.brut, 1); }
    dessinerModele(&e->modele, m4rotY(angle), l, 0, silhouette ? .02f : 1, silhouette ? .02f : 1, silhouette ? .03f : 1, 1);
    if (silhouette) { glUseProgram(P3OS); glUniform1f(U3OS.brut, 0); glUseProgram(P3); glUniform1f(U3.brut, 0); }
}

/* ---------------------------------------------------------------- dans l'Animopédia : le panneau de droite */
static struct { int esp; float t; } DEX3 = {-1, 0};       /* l'Animone choisi, et depuis quand */
static int dexVu(int i) { return i >= 0 && i < NESP && (P.vus[i] || P.attrapes[i]); }
/* renvoie 0 tant que le modèle n'est pas lu (ou s'il n'y en a pas) : l'image 2D reste */
static int dexApercu(int i, float x, float y, float w, float h, int silhouette) {
    if (DEX3.esp != i) { DEX3.esp = i; DEX3.t = TEMPS; }
    if (!ESP[i].charge && TEMPS - DEX3.t < .25f) return 0;
    Espece *e = espece(i); if (!e->modele.mesh.n) return 0;
    if (!apercuDebut(x, y, w, h, v3(0, 1.25f, 3.1f), v3(0, .55f, 0))) return 0;
    Lecteur l = lecteurNeuf(); lecteurJouer(&l, &e->modele, "attente"); l.t = TEMPS - DEX3.t;
    dessinerOmbre(v3(0, -.02f, 0), .5f);
    apercuEspece(e, .4f + (TEMPS - DEX3.t) * .7f, &l, silhouette);
    apercuFin(); return 1;
}

/* ---------------------------------------------------------------- PG_APERCU : en grand, avec ses animations */
#define APERCU_ZMIN 1.9f
#define APERCU_ZMAX 6.f
static struct {
    int esp; Lecteur lect; char anim[32];     /* anim : le nom de l'animation, gardé quand on change d'Animone */
    float angle, zoom, libre, fin;            /* libre : le temps avant qu'il se remette à tourner tout seul ; fin : l'attente avant de rejouer */
    float cam, camZoom, camPlus, glisse;      /* les commandes de cette image (apercuEntrees) */
    Mesh socle;
} APE;
static int apercuNbAnims(void) { int n = espece(APE.esp)->modele.nanims; return n > 0 ? n : 1; }
static const char *apercuAnimNom(const char *id) {
    static const char *N[][2] = {{"attente", "Au repos"}, {"marche", "Marche"}, {"course", "Course"}, {"saut-de-joie", "Saut de joie"},
        {"attaque-physique", "Attaque de près"}, {"attaque-distance", "Attaque à distance"}, {"attaque-statut", "Attaque de soutien"}, {"coup-recu", "Coup reçu"},
        {"attaque-morsure", "Morsure"}, {"attaque-griffe", "Coup de griffe"}, {"attaque-rafale", "Rafale de coups"}, {"attaque-poing", "Coup de poing"},
        {"attaque-charge", "Charge"}, {"attaque-bond", "Bond"}, {"attaque-roulade", "Roulade"}, {"attaque-queue", "Coup de queue"},
        {"attaque-pique", "Piqué"}, {"attaque-souffle", "Souffle"}, {"attaque-lancer", "Lancer"}, {"attaque-sol", "Frapper le sol"},
        {"attaque-toupie", "Toupie"}, {"attaque-canalise", "Grande attaque"}, {"statut-gonfle", "Se gonfler"}, {"statut-charme", "Charme"},
        {"statut-danse", "Danse"}, {"statut-calme", "Se calmer"}, {"statut-menace", "Menace"}, {"coup-fort", "Gros coup reçu"},
        {"ko", "K.O."}, {"entree-combat", "Entrée en combat"}, {"sortie-bulle", "Sortie de Bulle"}, {"calin", "Câlin"}};
    for (size_t i = 0; i < sizeof N / sizeof N[0]; i++) if (!strcmp(N[i][0], id)) return N[i][1];
    return id;                                /* une animation ajoutée dans Blender : son nom */
}
static void apercuPrendre(int i) {            /* cet Animone, avec la même animation si elle existe */
    APE.esp = i; APE.fin = 0; Modele *m = &espece(i)->modele; int a = modeleAnimIdx(m, APE.anim);
    if (a < 0) a = modeleAnimIdx(m, "attente");
    MN.sel = a < 0 ? 0 : a; APE.lect = lecteurNeuf(); if (a >= 0) lecteurJouer(&APE.lect, m, m->anims[a].nom);
}
static void apercuOuvrir(int i) {
    if (!dexVu(i)) return;
    pageOuvrir(PG_APERCU); snprintf(APE.anim, sizeof APE.anim, "attente"); APE.angle = .4f; APE.zoom = 3.5f; APE.libre = 0; MN.msgT = 0;
    apercuPrendre(i);
}
/* appelé par mondeMaj avant la caméra du monde : ici, le stick droit et le doigt tournent l'Animone, pas la caméra */
static void apercuEntrees(void) {
    APE.cam = IN.cam; APE.camZoom = IN.zoomTenu; APE.camPlus = IN.zoomPlus; APE.glisse = 0;
    IN.cam = IN.zoomTenu = IN.zoomPlus = 0; e2Toile();
    int doigt = 0; for (int i = 0; i < 4; i++) if (DOIGTS[i].actif) {
        doigt = 1; if (TXv(DOIGTS[i].x0) > PAN_X && !DOIGTS[i].pince) APE.glisse = IN.glisseX; }
    if (doigt) APE.cam = 0;                                    /* (au doigt, l'Animone suit le doigt : pas de bâton virtuel) */
    if (APE.glisse != 0) IN.glisse = 0;                        /* et la liste des animations ne défile pas */
}
static void apercuPageMaj(float dt, int retour) {
    if (retour) { int i = APE.esp; pageOuvrir(PG_DEX); MN.sel = i; MN.premier = i / DEX_PAGE * DEX_PAGE; return; }
    int d = IN.droite || IN.rb ? 1 : IN.gauche || IN.lb ? -1 : 0;
    if (d) { int i = APE.esp; do i = (i + d + NESP) % NESP; while (!dexVu(i) && i != APE.esp); if (i != APE.esp) apercuPrendre(i); }
    Espece *e = espece(APE.esp); Modele *m = &e->modele;
    if (IN.y) sfx_cri(e->id, e->ntypes ? e->types[0] : "");
    if (m->nanims) {
        const Anim *a = &m->anims[MN.sel < m->nanims ? MN.sel : 0];
        if (strcmp(a->nom, APE.anim)) { snprintf(APE.anim, sizeof APE.anim, "%s", a->nom); APE.fin = 0; lecteurJouer(&APE.lect, m, a->nom); }
        else if (IN.a) { APE.fin = 0; lecteurRelancer(&APE.lect, m, a->nom); }
        lecteurAvancer(&APE.lect, dt);
        if (lecteurFini(&APE.lect, m) && (APE.fin += dt) > .9f) { APE.fin = 0; lecteurRelancer(&APE.lect, m, a->nom); }    /* une animation qui ne boucle pas : on la rejoue */
    }
    if (fabsf(APE.cam) > .05f || APE.glisse != 0) { APE.angle += APE.cam * dt * 2.6f + APE.glisse / ECR_H * 2 * PI; APE.libre = 2.5f; }
    else if (APE.libre > 0) APE.libre -= dt;
    else APE.angle += dt * .6f;
    APE.angle = fmodf(APE.angle, 2 * PI);
    APE.zoom = clampf(APE.zoom * expf(APE.camPlus + APE.camZoom * dt * 1.4f), APERCU_ZMIN, APERCU_ZMAX);
}
static void apercuPageDessiner(void) {
    Espece *e = espece(APE.esp); int pris = P.attrapes[APE.esp] != 0, n = apercuNbAnims(); char b[96];
    snprintf(b, sizeof b, "%03d   %s", APE.esp + 1, e->nom); cadre(b);
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) {
        int i = MN.premier + k; const Anim *a = i < e->modele.nanims ? &e->modele.anims[i] : NULL;
        ligneListe(k, i == MN.sel, a ? apercuAnimNom(a->nom) : "Au repos", a && a->boucle ? "en boucle" : "");
    }
    defilement(n); e2Toile();
    float px = PAN_X + 16, py = PAN_Y + 16, pw = W - PAN_X - 40 - 32, ph = DH - PAN_Y - 44 - 32 - 52 - panBas();
    if (!e->modele.mesh.n) drawEsp(APE.esp, px + pw / 2, py + ph - 30, 360, 0, 1, pris ? HEX(0xffffff) : HEX(0x5a4a66));
    else if (apercuDebut(px, py, pw, ph, v3(0, .55f + APE.zoom * .24f, APE.zoom), v3(0, .52f, 0))) {
        if (!APE.socle.vbo) { Constr c = {0}; cTronc(&c, m4mul(m4trans(v3(0, -.06f, 0)), m4echelle(v3(.95f, .12f, .95f))), 1, .93f, v3(1, 1, 1), 0, 40); APE.socle = envoyer(&c); }
        int t = e->ntypes ? typeIdx(e->types[0]) : -1; V3 col = t >= 0 ? vlerp(TYPES[t].couleur, v3(1, 1, 1), .45f) : v3(.85f, .82f, .78f);
        dessiner(&APE.socle, m4rotY(APE.angle), col.x, col.y, col.z, 1);
        dessinerOmbre(v3(0, -.01f, 0), .5f);
        apercuEspece(e, APE.angle, &APE.lect, !pris);
        apercuFin();
    }
    float bx = px + pw / 2 - (e->ntypes * 130 - 10) / 2.f;
    for (int t = 0; t < e->ntypes; t++) typeBadge(typeIdx(e->types[t]), bx + t * 130, py + ph + 10, 120);
    aide("Haut / bas : animation    Gauche / droite : autre Animone    Stick droit : tourner, zoomer    A : rejouer    Y : son cri    B : retour");
}
