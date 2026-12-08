/* camera.h — la caméra d'exploration (cahier des charges, section 3) :
   derrière le joueur à 6 m, 35° de hauteur ; tourne au stick droit (ou en glissant à droite) ; zoom en 3 crans ;
   recentrage derrière le joueur ; se rapproche quand un arbre, une maison ou le sol est entre elle et le joueur. */
#pragma once

static const float CAM_CRANS[3] = {4.0f, 6.0f, 9.0f};   /* proche, normal, loin (en mètres) */
#define CAM_PENTE (35 * PI / 180)                       /* hauteur de la caméra : 35° */
#define CAM_MIN 1.4f                                    /* jamais plus près */
static struct {
    int cran;            /* 0, 1 ou 2 : CAM_CRANS */
    float dist;          /* la distance utilisée (raccourcie par les obstacles) */
    float libre;         /* la distance sans obstacle, pour les tests */
    float recentre;      /* > 0 : la caméra revient derrière le joueur */
    float vers;          /* l'angle visé pendant le recentrage */
} CAMERA = {1, 6.0f, 6.0f, 0, 0};

/* ce point est-il dans le sol ou dans un décor haut (arbre, maison…) ? */
static int camDansDecor(V3 p) {
    int x = (int)floorf(p.x), z = (int)floorf(p.z);
    if (x < 0 || z < 0 || x >= C.L || z >= C.H) return 0;     /* hors de la carte : rien ne gêne */
    float sol = hauteurSol(p.x, p.z);
    if (p.y < sol + 0.15f) return 1;
    return p.y < sol + C.haut[z][x] * 0.1f;
}
/* la plus grande distance possible depuis la cible dans la direction dir (normée), jusqu'à dmax */
static float camLibre(V3 cible, V3 dir, float dmax) {
    for (float d = 0.5f; d <= dmax; d += 0.1f)
        if (camDansDecor(vadd(cible, vmul(dir, d)))) return fmaxf(d - 0.35f, CAM_MIN);
    return dmax;
}
static V3 camDirection(float angle) {
    return v3(sinf(angle) * cosf(CAM_PENTE), sinf(CAM_PENTE), cosf(angle) * cosf(CAM_PENTE));
}
/* chaque image : tourner, zoomer, recentrer, éviter les obstacles */
static void cameraMaj(float dt, float *angle, V3 cible, float angleJoueur) {
    if (IN.zoom) CAMERA.cran = (CAMERA.cran + 1) % 3;
    if (IN.recentrer) { CAMERA.recentre = 0.35f; CAMERA.vers = angleJoueur + PI; }
    if (fabsf(IN.cam) > 0.05f) CAMERA.recentre = 0;            /* le joueur reprend la main */
    *angle += IN.cam * dt * 2.2f;
    if (CAMERA.recentre > 0) { *angle = angleVers(*angle, CAMERA.vers, clampf(dt / CAMERA.recentre, 0, 1)); CAMERA.recentre -= dt; }
    *angle = fmodf(*angle, 2 * PI);
    float voulu = CAM_CRANS[CAMERA.cran];
    CAMERA.libre = camLibre(cible, camDirection(*angle), voulu);
    /* vers l'obstacle : tout de suite ; en s'éloignant : en douceur */
    CAMERA.dist = CAMERA.libre < CAMERA.dist ? lerpf(CAMERA.dist, CAMERA.libre, clampf(dt * 20, 0, 1)) : lerpf(CAMERA.dist, CAMERA.libre, clampf(dt * 3, 0, 1));
}
static V3 cameraPosition(V3 cible, float angle) { return vadd(cible, vmul(camDirection(angle), CAMERA.dist)); }
