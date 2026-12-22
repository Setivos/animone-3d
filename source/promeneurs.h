/* promeneurs.h — les Animones en liberté : ils se promènent dans la carte (« promeneurs » dans contenu/cartes/<id>.json),
   s'arrêtent, regardent autour d'eux et repartent. On les voit de loin (niveaux de détail), ils butent contre le décor
   comme le joueur (physique.h). A devant l'un d'eux : le défier ou le caresser (promeneurParler, sauvages.h). Sur une carte à
   rencontres, ce sont les sauvages (sauvages.h) qui s'y promènent à leur place : on les attaque en marchant dessus. */
#define MAX_PROM 16
static void vieRanchPromeneurs(float jx, float jz);
typedef struct { int esp, res; float x, z, angle, pause, marche; V3 but; Lecteur l; Allure al; } Promeneur;   /* res : un Animone du ranch (sa place dans la réserve + 1, vie.h) */
static Promeneur PROM[MAX_PROM]; static int NPROM;

static int promCaseLibre(int x, int z) { return x > 0 && z > 0 && x < C.L - 1 && z < C.H - 1 && !caseMur(x, z, 0) && !C.herbe[z][x]; }
/* un but au hasard à quelques mètres, sur une case libre */
static V3 promBut(float x, float z) {
    for (int essai = 0; essai < 20; essai++) {
        float a = hasard() * 2 * PI, d = 1.5f + hasard() * 3;
        int cx = (int)floorf(x + sinf(a) * d), cz = (int)floorf(z + cosf(a) * d);
        if (promCaseLibre(cx, cz)) return v3(cx + .5f, 0, cz + .5f);
    }
    return v3(x, 0, z);
}
/* à l'arrivée sur une carte : chaque promeneur sur une case libre au hasard, loin du joueur */
static void promeneursPlacer(float jx, float jz) {
    NPROM = 0; int sauvages = 0; for (int i = 0; i < C.nrenc; i++) if (C.renc[i].moment != RM_PECHE) sauvages = 1;      /* (un village où l'on ne fait que pêcher garde ses promeneurs) */
    for (int i = 0; i < C.nprom && !(sauvages && sauvagesActifs()) && NPROM < MAX_PROM; i++) {
        for (int essai = 0; essai < 200; essai++) {
            int x = 1 + rand() % (C.L - 2), z = 1 + rand() % (C.H - 2);
            if (!promCaseLibre(x, z) || fabsf(x + .5f - jx) + fabsf(z + .5f - jz) < 3) continue;
            Promeneur *p = &PROM[NPROM++]; memset(p, 0, sizeof *p);
            p->esp = C.prom[i]; p->res = 0; p->x = x + .5f; p->z = z + .5f; p->angle = hasard() * 2 * PI;
            p->pause = hasard() * 2; p->but = v3(p->x, 0, p->z); p->marche = 0; p->l = lecteurNeuf();
            break;
        }
    }
    vieRanchPromeneurs(jx, jz);           /* au ranch : les Animones qui y vivent (vie.h) */
}
static void promeneursMaj(float dt) {
    for (int i = 0; i < NPROM; i++) {
        Promeneur *p = &PROM[i]; Modele *mo = &espece(p->esp)->modele;
        float dx = p->but.x - p->x, dz = p->but.z - p->z, d = sqrtf(dx * dx + dz * dz);
        int marche = 0;
        if (p->pause > 0) p->pause -= dt;
        else if (d < 0.1f) { p->pause = 1.5f + hasard() * 3; p->but = promBut(p->x, p->z); }
        else {
            float v = 1.1f * dt; if (v > d) v = d;
            p->angle = angleVers(p->angle, atan2f(dx, dz), clampf(dt * 6, 0, 1));
            float ax = p->x, az = p->z;
            physDeplacer(&p->x, &p->z, dx / d * v, dz / d * v, 0.25f);
            int cx = (int)floorf(p->x), cz = (int)floorf(p->z);
            if (C.herbe[cz][cx] || (fabsf(p->x - ax) + fabsf(p->z - az) < v * 0.3f)) { p->x = ax; p->z = az; p->but = promBut(p->x, p->z); }   /* bloqué, ou au bord des herbes : ailleurs */
            /* il ne marche pas sur le joueur */
            float jx = p->x - M.x, jz = p->z - M.z, jd = sqrtf(jx * jx + jz * jz);
            if (jd < 0.6f && jd > 1e-3f) { p->x = M.x + jx / jd * 0.6f; p->z = M.z + jz / jd * 0.6f; }
            marche = 1; p->marche += dt * 10;
        }
        lecteurJouer(&p->l, mo, allureMaj(&p->al, &ESP[p->esp], marche ? 1.1f : 0, p->angle, dt));
        lecteurAvancer(&p->l, dt);
    }
}
static void promeneursDessiner(void) {
    for (int i = 0; i < NPROM; i++) {
        Promeneur *p = &PROM[i]; Espece *e = espece(p->esp);
        float k = 0.62f * e->echelle, y = hauteurSol(p->x, p->z);
        if (!boiteVisible(v3(p->x - .5f, y, p->z - .5f), v3(p->x + .5f, y + 1.2f * k + .2f, p->z + .5f))) continue;
        V3 s = v3(p->x, y, p->z);
        dessinerEspece(e, m4mul(m4trans(s), m4mul(m4rotY(p->angle), m4mul(allureMatrice(&p->al, e, NULL), m4echelle(v3(k, k, k))))), &p->l, lodPourDistance(vlen(vsub(s, CAM))), 1, 1, 1, 1);
        dessinerOmbre(s, 0.28f);
    }
}
