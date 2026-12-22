/* allures.h — comment chaque squelette se déplace sur les cartes (demande de steve, 2026-12-22 : « avec ses animations selon son
   squelette : le slime rebondit, l'oiseau vole »). Les os bougent avec les animations de la famille (squelettes3d/) ; ici on
   déplace tout le corps : l'oiseau s'envole, le slime fait des bonds, le serpent ondule, le fantôme plane, le poisson nage dans l'air.
   Sert à l'Animone qui suit (monde.h), à ceux des villages (promeneurs.h) et aux sauvages (sauvages.h). */
#pragma once
typedef struct { float vol, t, vit, vire, angle; } Allure;      /* vol : 0 posé, 1 en l'air ; vit : sa vitesse lissée ; vire : il tourne (penché) */

enum { AL_MARCHE, AL_VOLE, AL_REBOND, AL_ONDULE, AL_PLANE, AL_NAGE, AL_ROULE, AL_AILES };
static int allureDe(const Espece *e) {
    static const struct { const char *s; int a; } T[] = {{"oiseau", AL_VOLE}, {"slime", AL_REBOND}, {"serpent", AL_ONDULE}, {"fantome", AL_PLANE},
        {"poisson", AL_NAGE}, {"tentacules", AL_NAGE}, {"roulant", AL_ROULE}, {"dragon", AL_AILES}, {"griffon", AL_AILES}};
    if (!strcmp(e->habitat, "sol")) return AL_MARCHE;           /* un oiseau qui ne vole pas (un pingouin) */
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) if (!strcmp(e->squelette, T[i].s)) return T[i].a;
    return AL_MARCHE;
}
/* chaque image : v = sa vitesse (m/s), angle = où il regarde ; renvoie l'animation à jouer */
static const char *allureMaj(Allure *a, const Espece *e, float v, float angle, float dt) {
    int k = allureDe(e);
    float d = angle - a->angle; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; a->angle = angle;
    a->vire += (clampf(dt > 0 ? d / dt * .12f : 0, -.5f, .5f) - a->vire) * clampf(dt * 5, 0, 1);
    a->vit += (v - a->vit) * clampf(dt * 8, 0, 1); a->t += dt * (1 + clampf(a->vit, 0, 6) * .25f);
    int vole = k == AL_VOLE ? v > .3f : k == AL_AILES ? v > 4.2f : 0;      /* un dragon ne décolle que s'il court */
    a->vol += clampf((float)vole - a->vol, -dt * 1.8f, dt * 2.6f);
    if (a->vol > .15f && (k == AL_VOLE || k == AL_AILES)) return "course";     /* les ailes battent aussi en se posant */
    return v <= .05f ? "attente" : v > 4.2f ? "course" : "marche";
}
/* la place et l'inclinaison du corps : à mettre juste après la translation et la rotation vers sa direction ; *haut : sa hauteur au-dessus du sol */
static M4 allureMatrice(const Allure *a, const Espece *e, float *haut) {
    float y = 0, x = 0, tangage = 0, roulis = 0, lacet = 0, u = clampf(a->vit / 2, 0, 1), s = a->vol * a->vol * (3 - 2 * a->vol);
    switch (allureDe(e)) {
    case AL_VOLE:   y = s * (.85f + .07f * sinf(a->t * 3.1f)); tangage = s * .22f * u; roulis = -a->vire * s; break;
    case AL_AILES:  y = s * (.45f + .06f * sinf(a->t * 2.6f)); tangage = s * .15f * u; roulis = -a->vire * .7f * s; break;
    case AL_REBOND: y = fabsf(sinf(a->t * 4.2f)) * .22f * u; break;
    case AL_ONDULE: x = sinf(a->t * 4.5f) * .09f * u; lacet = cosf(a->t * 4.5f) * .28f * u; break;
    case AL_PLANE:  y = .16f + .07f * sinf(a->t * 1.7f); roulis = sinf(a->t * 1.1f) * .08f; tangage = .16f * u; break;
    case AL_NAGE:   y = .2f + .08f * sinf(a->t * 1.9f); tangage = -.12f * cosf(a->t * 1.9f) * u; roulis = -a->vire * .8f; break;
    case AL_ROULE:  roulis = -a->vire * .5f; break;
    }
    if (haut) *haut = y;
    return m4mul(m4trans(v3(x, y, 0)), m4mul(m4rotY(lacet), m4mul(m4rotX(tangage), m4rotZ(roulis))));
}
