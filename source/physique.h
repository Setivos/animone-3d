/* physique.h — les collisions du joueur avec le décor.
   Le joueur est une capsule debout : vue de dessus, un cercle de rayon r. Il bute contre les cases bloquées (arbres,
   maisons, eau…) et contre les marches trop hautes, et glisse le long des murs au lieu de s'y coller.
   Il monte les marches basses (PAS_MAX) ; sa hauteur suit le sol en douceur (escaliers, pentes). */
#pragma once

#define PAS_MAX 0.35f       /* la marche la plus haute qu'on monte en marchant */

/* on ne peut pas se tenir sur cette case en venant d'une case à la hauteur h */
static int PHYS_EAU = 0;      /* 1 : on surfe, l'eau (bloque = 2) se traverse */
static int caseMur(int x, int z, float h) {
    if (x < 0 || z < 0 || x >= C.L || z >= C.H) return 1;
    if (C.bloque[z][x] == 3) return hauteurNiv(C.niv[z][x]) - h > PAS_MAX;    /* un décor : seules ses formes bloquent (physRepousser) */
    if (C.bloque[z][x]) return !(PHYS_EAU && C.bloque[z][x] == 2);
    return hauteurNiv(C.niv[z][x]) - h > PAS_MAX;
}
/* pousse le cercle (x, z, r) hors d'une empreinte (boîte tournée ou cercle) ; renvoie 1 s'il l'a touchée */
static int physForme(const ColForme *f, float *x, float *z, float r) {
    float dx = *x - f->cx, dz = *z - f->cz;
    if (f->rond) {
        float d2 = dx * dx + dz * dz, rr = r + f->ex; if (d2 >= rr * rr) return 0;
        if (d2 < 1e-8f) { *x += rr; return 1; }
        float d = sqrtf(d2), k = (rr - d) / d; *x += dx * k; *z += dz * k; return 1;
    }
    float vx = -f->uz, vz = f->ux, a = dx * f->ux + dz * f->uz, b = dx * vx + dz * vz;     /* dans le repère de la boîte */
    float pa = clampf(a, -f->ex, f->ex), pb = clampf(b, -f->ez, f->ez), ea = a - pa, eb = b - pb, d2 = ea * ea + eb * eb;
    if (d2 >= r * r) return 0;
    if (d2 > 1e-8f) { float d = sqrtf(d2), k = (r - d) / d; a += ea * k; b += eb * k; }
    else {      /* le centre est dans la boîte : on sort par le côté le plus proche */
        float ga = f->ex - fabsf(a), gb = f->ez - fabsf(b);
        if (ga < gb) a = (a < 0 ? -1 : 1) * (f->ex + r); else b = (b < 0 ? -1 : 1) * (f->ez + r);
    }
    *x = f->cx + a * f->ux + b * vx; *z = f->cz + a * f->uz + b * vz; return 1;
}
/* on est dans l'ouverture d'une porte : la rangée de cases de la façade ne repousse plus (portePoser, carte.h) */
static int portePasse(float x, float z, int cx, int cz) {
    for (int i = 0; i < C.npass; i++) { const Passage *p = &C.pass[i];
        if (p->porteL > 0 && cz == p->y - 1 && abs(cx - p->x) <= 1 && fabsf(x - p->porteX) < p->porteL && z > p->y - .7f && z < p->y + .5f) return 1; }
    return 0;
}
/* pousse le cercle (x, z, r) hors des cases-murs autour et des habitants ; renvoie 1 s'il a touché quelque chose */
static int physRepousser(float *x, float *z, float r, float h) {
    int touche = 0;
    for (int passe = 0; passe < 3; passe++) {
        int bouge = 0;
        for (int cz = (int)floorf(*z - r) - 1; cz <= (int)floorf(*z + r) + 1; cz++)
            for (int cx = (int)floorf(*x - r) - 1; cx <= (int)floorf(*x + r) + 1; cx++) {
                if (!caseMur(cx, cz, h) || portePasse(*x, *z, cx, cz)) continue;
                /* le point de la case le plus proche du centre */
                float px = clampf(*x, (float)cx, cx + 1.f), pz = clampf(*z, (float)cz, cz + 1.f);
                float dx = *x - px, dz = *z - pz, d2 = dx * dx + dz * dz;
                if (d2 >= r * r) continue;
                if (d2 > 1e-8f) { float d = sqrtf(d2), k = (r - d) / d; *x += dx * k; *z += dz * k; }
                else {  /* le centre est dans la case : on sort par le côté le plus proche */
                    float g = *x - cx, dr = cx + 1 - *x, b = *z - cz, hh = cz + 1 - *z, m = fminf(fminf(g, dr), fminf(b, hh));
                    if (m == g) *x = cx - r; else if (m == dr) *x = cx + 1 + r; else if (m == b) *z = cz - r; else *z = cz + 1 + r;
                }
                bouge = touche = 1;
            }
        for (int cz = (int)floorf(*z - r) - 1; cz <= (int)floorf(*z + r) + 1; cz++)       /* les formes des décors (rendu.h : COLF) */
            for (int cx = (int)floorf(*x - r) - 1; cx <= (int)floorf(*x + r) + 1; cx++) {
                if (cx < 0 || cz < 0 || cx >= C.L || cz >= C.H || C.bloque[cz][cx] != 3) continue;
                for (int k = COLDEB[cz][cx]; k < COLDEB[cz][cx] + COLNB[cz][cx]; k++) if (physForme(&COLF[k], x, z, r)) bouge = touche = 1;
            }
        for (int i = 0; i < C.npnj; i++) {
            int so = C.pnj[i].sorte;      /* une barrière fermée, un obstacle, un rocher bloquent leur case (histoire.h) ; messages, scènes et lumières ne se voient pas */
            if (C.pnj[i].cache || so == HB_PLAQUE || so == HB_BARRIERE || so == HB_OBJET || so == HB_OBSTACLE || so == HB_ROCHER || so == HB_MESSAGE || so == HB_SCENE || so == HB_LUMIERE) continue;
            float dx = *x - C.pnj[i].x, dz = *z - C.pnj[i].z, d2 = dx * dx + dz * dz, rr = r + 0.28f;
            if (d2 >= rr * rr || d2 < 1e-8f) continue;
            float d = sqrtf(d2), k = (rr - d) / d; *x += dx * k; *z += dz * k; bouge = touche = 1;
        }
        if (!bouge) break;
    }
    return touche;
}
/* déplace le cercle de (dx, dz) par petits pas (pas de traversée des murs à grande vitesse) */
static int physDeplacer(float *x, float *z, float dx, float dz, float r) {
    float l = sqrtf(dx * dx + dz * dz); int n = (int)ceilf(l / (r * 0.5f)); if (n < 1) n = 1; if (n > 1000) n = 1000;
    int touche = 0;
    for (int i = 0; i < n; i++) {
        float h = hauteurSol(*x, *z);
        float ax = *x, az = *z;
        *x += dx / n; *z += dz / n;
        touche |= physRepousser(x, z, r, h);
        if (!isfinite(*x) || !isfinite(*z)) { *x = ax; *z = az; }
    }
    return touche;
}
/* la hauteur des pieds suit le sol : on monte vite, on descend un peu moins vite */
static float physHauteur(float y, float x, float z, float dt) {
    float sol = hauteurSol(x, z);
    return y < sol ? lerpf(y, sol, clampf(dt * 18, 0, 1)) : lerpf(y, sol, clampf(dt * 12, 0, 1));
}
