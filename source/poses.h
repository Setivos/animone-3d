/* poses.h — ce qu'un personnage fait de son corps et de son visage, en plus de marcher (demande de steve, 2026-12-22 : expressions,
   gestes et émotes, poses de photo, pêche animée) :
   - GE_* (la roue, les photos, la pêche) et GST_* (parler, donner, défier… : gestes.h dit qui les fait et quand) : les gestes. gestePose(g, t) donne les angles des articulations au temps t du geste ; persoPose (apparence.h) les mélange à la
     marche (PersoM.gw) ; un nouveau geste s'ajoute dans GESTES et dans gestePose ;
   - EX_* : les expressions du visage. visageDe dit où vont les sourcils, comment sont les yeux et la bouche ; visage.h dessine
     ce qui remplace la bouche ou les yeux de la pièce (sourire ouvert, yeux plissés, larmes…).
   Inclus avant apparence.h. */
#pragma once

enum { EX_NEUTRE, EX_JOIE, EX_RIRE, EX_TRISTE, EX_PLEURE, EX_COLERE, EX_SURPRISE, EX_PENSIF, EX_CLIN, EX_GENE, EX_AMOUR, EX_DECIDE, EX_DORT, EX_N };
static const char *EX_CLE[EX_N] = {"neutre", "joie", "rire", "triste", "pleure", "colere", "surprise", "pensif", "clin", "gene", "amour", "decide", "dort"};
static const char *EX_NOM[EX_N] = {"Naturel", "Joie", "Fou rire", "Triste", "En larmes", "Colère", "Surprise", "Pensif", "Clin d'œil", "Gêné", "Amoureux", "Décidé", "Endormi"};

enum { GE_AUCUN, GE_SALUER, GE_DANSER, GE_ASSIS, GE_APPLAUDIR, GE_JOIE, GE_RIRE, GE_PLEURER, GE_COLERE, GE_COEUR, GE_DORMIR, GE_VICTOIRE, GE_PENSER,
       GE_EMOTES,                       /* jusqu'ici : la roue des gestes (emotes.h), dans cet ordre */
       GE_HEROS = GE_EMOTES, GE_BRAS_CROISES, GE_ACCROUPI, GE_ETOILE, GE_SURPRIS, GE_TIMIDE,
       GE_PHOTOS,                       /* jusqu'ici : les poses du mode photo (mode_photo.h) */
       GE_LANCE_LIGNE = GE_PHOTOS, GE_PECHER, GE_TOUCHE, GE_FERRER, GE_PRISE, GE_RATE,        /* la pêche (peche.h) */
       GST_PARLE, GST_PARLE2, GST_QUESTION, GST_OUI, GST_DONNE, GST_SOIGNE, GST_DEFI, GST_DECU, GST_ETIRE, GST_RAMASSE, GST_CALIN, GST_POUSSE, GST_TIRE, GST_FRAPPE, GST_LABOURE,
       GST_PARAPLUIE, GST_BALAYE, GST_ARROSE, GST_LIT, GST_PANIER,       /* la vie au village (vie_village.h) ; GST_PARAPLUIE et après : les jambes marchent toujours */       /* les actions (gestes.h) */
       GE_NB,
       GST_RIEN = GE_AUCUN, GST_SALUE = GE_SALUER, GST_JOIE = GE_JOIE, GST_SURPRIS = GE_SURPRIS, GST_PENSE = GE_PENSER, GST_CROISE = GE_BRAS_CROISES, GST_HANCHES = GE_HEROS };      /* les mêmes, sous leur nom de gestes.h */
/* labourer : deux coups de houe de HOUE_T secondes (levée, frappée à HOUE_COUP, ramenée vers soi) ; houeLeve : 1 en l'air, 0 dans la terre */
#define HOUE_T .7f
#define HOUE_COUP .42f
static float houeLeve(float t) { t = clampf(t, 0, 2 * HOUE_T - .001f); t = fmodf(t, HOUE_T); float a = clampf(t / .26f, 0, 1), b = clampf((t - .3f) / (HOUE_COUP - .3f), 0, 1); return a * a * (3 - 2 * a) * (1 - b * b); }
/* duree : 0 = jusqu'à ce qu'on bouge ; expr : son visage */
static const struct { const char *nom; float duree; int expr; } GESTES[GE_NB] = {
    {"Debout", 0, EX_NEUTRE}, {"Saluer", 2.4f, EX_JOIE}, {"Danser", 0, EX_JOIE}, {"S'asseoir", 0, EX_NEUTRE}, {"Applaudir", 2.8f, EX_JOIE}, {"Sauter de joie", 2.2f, EX_RIRE},
    {"Rire", 2.6f, EX_RIRE}, {"Pleurer", 3.4f, EX_PLEURE}, {"Bouder", 2.8f, EX_COLERE}, {"Cœur", 2.8f, EX_AMOUR}, {"Dormir", 0, EX_DORT}, {"Victoire", 2.6f, EX_CLIN}, {"Réfléchir", 3.4f, EX_PENSIF},
    {"Mains sur les hanches", 0, EX_DECIDE}, {"Bras croisés", 0, EX_DECIDE}, {"Accroupi", 0, EX_JOIE}, {"Saut en étoile", 0, EX_RIRE}, {"Surpris", 0, EX_SURPRISE}, {"Timide", 0, EX_GENE},
    {"", 0, EX_DECIDE}, {"", 0, EX_NEUTRE}, {"", 0, EX_SURPRISE}, {"", 0, EX_DECIDE}, {"", 1.8f, EX_RIRE}, {"", 1.8f, EX_TRISTE},
    {"", 0, 0}, {"", 0, 0}, {"", 0, 0}, {"", .9f, 0}, {"", 1.4f, 0}, {"", 1.8f, EX_JOIE}, {"", 0, EX_DECIDE}, {"", 0, EX_TRISTE}, {"", 0, 0}, {"", 1.1f, 0}, {"", 0, EX_JOIE}, {"", 0, EX_DECIDE}, {"", 0, EX_DECIDE}, {"", 0, EX_DECIDE}, {"", 2 * HOUE_T, EX_DECIDE},
    {"", 0, 0}, {"", 0, 0}, {"", 0, EX_JOIE}, {"", 0, 0}, {"", 0, 0}};

/* les angles (radians), côté 0 = gauche, 1 = droite. bras.x : < 0 vers l'avant ; bras.z : l'écart du corps ; bras.y : < 0 vers l'intérieur */
static void gesteBras(PoseP *p, int s, float avant, float ecart, float coude, float dedans, float dehors) { p->bras[s] = v3(-avant, 0, ecart); p->coude[s] = -coude; p->avY[s] = dedans; p->avbras[s] = dehors; }
static void gestePlie(PoseP *p, float k) { for (int s = 0; s < 2; s++) { p->cuisse[s].x = -1.1f * k; p->genou[s] = .03f + 2.f * k; p->pied[s] = -.9f * k; } }
static void gestePose(int g, float t, PoseP *p) {
    memset(p, 0, sizeof *p);
    float r = sinf(t * 1.9f) * .02f;                      /* la respiration, dans les poses qui durent */
    for (int s = 0; s < 2; s++) { p->bras[s].z = .09f; p->coude[s] = -.12f; p->genou[s] = .03f; }
    float a = sinf(t * 4.6f), b = sinf(t * 3.1f + 1);
    switch (g) {
    case GE_SALUER:                                          /* la main droite levée, l'avant-bras qui balance */
        p->bras[1] = v3(-.25f, 0, 2.2f); p->avbras[1] = .15f + sinf(t * 9) * .5f; p->coude[1] = 0; p->tete.z = -.1f; p->buste.z = -.04f; p->bras[0].z = .2f; break;
    case GE_DANSER: { float b = t * 6.6f, u = fmodf(t, 5.7f), k = floorf(t / 5.7f); u = clampf((u - 4.6f) / .9f, 0, 1); u = u * u * (3 - 2 * u);
        p->dx = sinf(b * .5f) * .05f; p->bassin = v3(0, (k + u) * 2 * PI, sinf(b * .5f) * .13f); p->buste = v3(.05f, sinf(b * .5f) * .35f, -sinf(b * .5f) * .16f); p->tete.z = sinf(b * .5f) * .16f; p->tete.x = .08f * sinf(b);
        for (int s = 0; s < 2; s++) { float c = s ? -1 : 1, q = fabsf(sinf(b * .5f)); p->bras[s] = v3(-.35f, 0, 1.35f + .85f * sinf(b * .5f) * c); p->coude[s] = -.7f; p->avbras[s] = .35f;
            p->cuisse[s] = v3(-.3f * (1 - q), 0, .12f); p->genou[s] = .55f * (1 - q) + (sinf(b * .5f) * c > 0 ? .35f * q : 0); } } break;
    case GE_ASSIS: case GE_DORMIR:                           /* par terre, les jambes devant, appuyé sur les mains */
        for (int s = 0; s < 2; s++) { p->cuisse[s] = v3(-1.42f, 0, .2f); p->genou[s] = .12f; p->pied[s] = -.1f + r * 3; p->bras[s] = v3(.5f, 0, .3f); p->coude[s] = -.05f; }
        p->buste.x = -.1f + r;
        if (g == GE_DORMIR) { p->buste.x = .1f + r * 2; p->tete = v3(.2f + sinf(t * 1.4f) * .06f, 0, .16f); for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.75f, -.35f, .05f); p->coude[s] = -.5f; } }
        break;
    case GE_APPLAUDIR: { float q = fabsf(sinf(t * 9)); for (int s = 0; s < 2; s++) { p->bras[s] = v3(-1.1f, -.42f + .42f * q, .1f); p->coude[s] = -.55f; }
        p->tete.x = -.08f + .05f * q; p->saut = .015f * q; } break;
    case GE_JOIE: { float q = fabsf(sinf(t * 5.4f)); p->saut = .26f * q; for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.15f, 0, 2.05f + .25f * q); p->coude[s] = -.15f; p->cuisse[s] = v3(-.45f * (1 - q), 0, .08f + .12f * q); p->genou[s] = .8f * (1 - q) + .5f * q * s; }
        p->tete.x = -.12f; } break;
    case GE_RIRE: { float q = sinf(t * 13); p->buste.x = .2f + .05f * q; p->tete.x = -.3f + .05f * q; p->saut = .012f * fabsf(q);
        for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.55f, -.75f, .3f); p->coude[s] = -1.1f; p->genou[s] = .25f; p->cuisse[s].x = -.14f; } } break;
    case GE_PLEURER: { float q = sinf(t * 11); p->buste.x = .22f + .02f * q; p->tete = v3(.12f + .03f * q, sinf(t * 2.2f) * .12f, 0);
        for (int s = 0; s < 2; s++) { p->bras[s] = v3(-1.5f + .03f * q, -.3f, .25f); p->coude[s] = -.75f; } } break;
    case GE_COLERE: { float q = fmaxf(0, sinf(t * 8)); p->buste.x = .16f; p->tete = v3(.06f, sinf(t * 16) * .06f, 0);        /* il tape du pied */
        for (int s = 0; s < 2; s++) { p->bras[s] = v3(.3f, 0, .5f); p->coude[s] = -.75f; }
        p->cuisse[1].x = -.75f * q; p->genou[1] = 1.0f * q; } break;
    case GE_COEUR: for (int s = 0; s < 2; s++) { p->bras[s] = v3(-1.05f, -.55f, .1f); p->coude[s] = -.75f; } p->tete.z = .14f * sinf(t * 3); p->buste.z = .05f * sinf(t * 3); break;
    case GE_VICTOIRE: { float h = t < .55f ? sinf(t / .55f * PI) : 0; p->saut = .16f * h; p->bras[1] = v3(-.45f, 0, 2.15f); p->coude[1] = -.1f; p->bras[0] = v3(.1f, 0, .75f); p->avbras[0] = -1.5f; p->coude[0] = -.2f;
        p->tete.z = .12f; p->cuisse[0].z = p->cuisse[1].z = .14f; p->buste.z = .04f; } break;
    case GE_PENSER: p->bras[1] = v3(-1.0f, -.55f, .1f); p->coude[1] = -1.25f; p->bras[0] = v3(-.6f, -.95f, .1f); p->coude[0] = -1.0f; p->tete = v3(-.08f, sinf(t * 1.1f) * .16f, -.13f); p->buste.x = r; break;
    case GE_HEROS: for (int s = 0; s < 2; s++) { p->bras[s] = v3(.12f, 0, .85f); p->avbras[s] = -1.6f; p->coude[s] = -.2f; p->cuisse[s].z = .2f; } p->buste.x = -.07f + r; p->tete.x = -.06f; break;
    case GE_BRAS_CROISES: for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.75f, -.6f - .1f * s, .12f); p->coude[s] = -1.05f; p->avbras[s] = -.35f; } p->buste.x = -.04f + r; p->cuisse[0].z = p->cuisse[1].z = .1f; break;
    case GE_ACCROUPI: for (int s = 0; s < 2; s++) { p->cuisse[s] = v3(-1.75f, 0, .3f); p->genou[s] = 2.05f; p->pied[s] = -.3f; p->bras[s] = v3(-.9f, -.35f, .1f); p->coude[s] = -.3f; } p->buste.x = .22f + r; p->tete.x = -.24f; break;
    case GE_ETOILE: p->saut = .24f + .015f * sinf(t * 3); for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.1f, 0, 2.0f); p->coude[s] = 0; p->cuisse[s].z = .6f; } p->tete.x = -.1f; break;
    case GE_SURPRIS: for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.35f, 0, 1.15f); p->coude[s] = -.35f; p->avbras[s] = .85f; } p->buste.x = -.16f; p->tete.x = -.05f; p->cuisse[1] = v3(-.3f, 0, .05f); p->genou[1] = .5f; break;
    case GE_TIMIDE: for (int s = 0; s < 2; s++) { p->bras[s] = v3(.45f, .3f, .12f); p->coude[s] = -.15f; } p->tete = v3(.06f, .2f, .12f); p->buste.y = .12f * sinf(t * 1.5f); p->cuisse[1] = v3(-.2f, 0, -.05f); p->genou[1] = .5f; break;
    /* la pêche : la canne est dans la main droite (peche.h la dessine d'après PersoM.main) */
    case GE_LANCE_LIGNE: { float a = clampf(t / .4f, 0, 1), b = clampf((t - .45f) / .2f, 0, 1); a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b);
        p->bras[1] = v3(-.9f - 1.1f * a + 1.0f * b, -.15f, .15f + .7f * a * (1 - b)); p->coude[1] = -.4f - .8f * a + .8f * b; p->bras[0] = v3(-.7f, -.3f * b, .25f); p->coude[0] = -.6f;
        p->buste = v3(-.16f * a + .3f * b, -.3f * a + .35f * b, 0); p->cuisse[0].x = -.3f * a; p->genou[0] = .3f * a; p->cuisse[1].x = .2f * b; } break;
    case GE_PECHER: p->bras[1] = v3(-.92f + r, -.2f, .1f); p->coude[1] = -.4f; p->bras[0] = v3(-.75f, -.55f, .1f); p->coude[0] = -.6f; p->buste.x = .04f + r; p->tete = v3(.12f, sinf(t * .8f) * .08f, 0); break;
    case GE_TOUCHE: { float q = sinf(t * 34) * .03f; p->bras[1] = v3(-.8f + q, -.2f, .1f); p->coude[1] = -.65f; p->bras[0] = v3(-.8f + q, -.6f, .1f); p->coude[0] = -.7f; p->buste.x = -.14f; p->tete.x = .1f; p->saut = .05f * fmaxf(0, sinf(fminf(t, .3f) / .3f * PI));
        for (int s = 0; s < 2; s++) { p->cuisse[s] = v3(-.3f, 0, .14f); p->genou[s] = .5f; } } break;
    case GE_FERRER: { float q = sinf(t * 5) * .08f, m = t * 13;                                /* penché en arrière, la main gauche tourne le moulinet */
        p->bras[1] = v3(-1.0f - q, -.2f, .1f); p->coude[1] = -.85f; p->bras[0] = v3(-.95f + .16f * sinf(m), -.62f + .16f * cosf(m), .1f); p->coude[0] = -.85f + .2f * cosf(m);
        p->buste = v3(-.24f - q, .05f * sinf(t * 3), 0); p->tete.x = .2f; for (int s = 0; s < 2; s++) { p->cuisse[s] = v3(-.38f + (s ? .3f : -.15f), 0, .16f); p->genou[s] = .5f; } } break;
    case GE_PRISE: { float h = t < .6f ? sinf(t / .6f * PI) : 0; p->saut = .2f * h; for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.4f, 0, 2.05f); p->coude[s] = -.15f; } p->buste.x = -.1f; p->tete.x = -.16f; } break;
    case GE_RATE: p->buste.x = .26f; p->tete = v3(.2f, sinf(t * 2.5f) * .15f, 0); for (int s = 0; s < 2; s++) { p->bras[s] = v3(-.3f, 0, .06f); p->coude[s] = -.05f; } break;
    /* les actions (gestes.h) */
    case GST_PARLE: gesteBras(p, 1, .45f + .2f * a, .15f, 1.35f + .3f * b, -.15f + .3f * a, 0); p->tete = v3(.05f * a, 0, .05f * b); p->buste.y = .05f * b; break;
    case GST_PARLE2: for (int s = 0; s < 2; s++) gesteBras(p, s, .4f + .16f * (s ? a : -a), .2f, 1.3f + .25f * b, .1f - .35f * a, 0); p->tete.x = .06f * b; p->buste.y = .07f * a; break;
    case GST_QUESTION: for (int s = 0; s < 2; s++) gesteBras(p, s, .25f, .4f + .05f * a, 1.5f, -.75f, 0); p->tete = v3(-.06f, 0, .16f); break;
    case GST_OUI: p->tete.x = .13f + .2f * sinf(t * 9); break;
    case GST_DONNE: for (int s = 0; s < 2; s++) gesteBras(p, s, 1.05f, 0, .45f, .35f, 0); p->buste.x = .14f; p->tete.x = .1f; break;
    case GST_SOIGNE: for (int s = 0; s < 2; s++) gesteBras(p, s, 1.75f + .14f * a, .2f + .12f * b, .3f, .15f, 0); p->tete.x = -.12f; break;
    case GST_DEFI: gesteBras(p, 1, 1.5f + .05f * a, -.08f, .06f, 0, 0); gesteBras(p, 0, -.2f, .75f, 0, 0, -1.6f); p->buste = v3(.08f, .22f, 0); p->tete.y = -.2f; break;
    case GST_DECU: for (int s = 0; s < 2; s++) gesteBras(p, s, .22f, .02f, .15f, 0, 0); p->buste.x = .2f; p->tete = v3(.3f, .12f * sinf(t * 2.2f), 0); break;
    case GST_ETIRE: { float m = clampf(t / .8f, 0, 1); m = m * m * (3 - 2 * m); for (int s = 0; s < 2; s++) gesteBras(p, s, 0, .09f + 2.75f * m, 0, 0, .3f * m); p->buste.x = -.16f * m; p->tete.x = -.25f * m; } break;
    case GST_RAMASSE: { float m = sinf(clampf(t / 1.1f, 0, 1) * PI); gesteBras(p, 1, .1f + .8f * m, .06f, .25f, 0, 0); gesteBras(p, 0, .1f + .6f * m, .1f, 1.2f * m, .4f, 0); gestePlie(p, 1.05f * m); p->buste.x = .5f * m; p->tete.x = .12f * m; } break;
    case GST_CALIN: gesteBras(p, 1, 1.05f + .22f * sinf(t * 5), .05f, .35f, .1f, 0); gesteBras(p, 0, .5f, .12f, .7f, .1f, 0); gestePlie(p, .95f); p->buste.x = .22f; p->tete = v3(.1f, 0, .1f * sinf(t * 2)); break;
    case GST_POUSSE: for (int s = 0; s < 2; s++) gesteBras(p, s, 1.3f, .02f, .25f, .05f, 0); p->buste.x = .34f; p->tete.x = -.12f; break;
    case GST_TIRE: for (int s = 0; s < 2; s++) gesteBras(p, s, 1.42f, .02f, .06f, .05f, 0); p->buste.x = -.2f; p->tete.x = .1f; break;       /* penché en arrière, les bras tendus */
    case GST_FRAPPE: { float m = .5f + .5f * cosf(t * 15.7f); for (int s = 0; s < 2; s++) gesteBras(p, s, .6f + 1.9f * m, -.05f, .5f, .35f, 0); p->buste.x = .3f - .35f * m; gestePlie(p, .25f); } break;
    case GST_LABOURE: { float m = houeLeve(t), u = fmodf(fminf(t, 2 * HOUE_T - .001f), HOUE_T), tire = clampf((u - HOUE_COUP) / (HOUE_T - HOUE_COUP), 0, 1) * (1 - m);      /* la main droite en haut du manche, la gauche plus bas */
        gesteBras(p, 1, .75f + 1.45f * m - .3f * tire, -.05f, .5f + .25f * tire, .35f, 0); gesteBras(p, 0, .95f + 1.3f * m - .3f * tire, -.08f, .3f + .25f * tire, .4f, 0);
        p->buste.x = .38f - .46f * m - .1f * tire; p->tete.x = .1f * (1 - m); gestePlie(p, .28f * (1 - m) + .06f); } break;
    case GST_PARAPLUIE: gesteBras(p, 1, .55f, .04f, 1.55f, .12f, 0); p->bras[0].x = .06f * a; p->buste.x = r; break;
    case GST_BALAYE: { float q = sinf(t * 3.4f); gesteBras(p, 1, .62f + .12f * q, .05f, .7f, .3f, 0); gesteBras(p, 0, .95f + .12f * q, -.05f, .85f, .4f, 0); p->buste = v3(.2f, .32f * q, 0); p->tete.x = .1f; } break;
    case GST_ARROSE: gesteBras(p, 1, .95f + .05f * a, .02f, .3f, .1f, 0); gesteBras(p, 0, -.1f, .3f, .3f, 0, 0); p->buste = v3(.24f, .1f * sinf(t * .9f), 0); p->tete.x = .1f; break;
    case GST_LIT: for (int s = 0; s < 2; s++) gesteBras(p, s, .72f + r, .02f, 1.2f, .42f, 0); p->tete = v3(.24f, .07f * sinf(t * .6f), 0); break;
    case GST_PANIER: gesteBras(p, 1, .3f, .12f, 1.2f, 0, 0); break;
    default: break;
    }
}

/* ---------------------------------------------------------------- le visage */
enum { BO_PIECE, BO_SOURIRE, BO_RIRE, BO_O, BO_TRISTE, BO_DENTS, BO_TRAIT, BO_VAGUE, BOU_N };       /* BO_PIECE : la bouche de la pièce choisie */
enum { YE_PIECE, YE_PLISSES, YE_FERMES, YE_COEUR, YE_N };                                            /* un œil : celui de la pièce, « ^ », fermé, un cœur */
typedef struct { float monte[2], incline[2], ouvre; int bouche, yeux[2], larmes, rouge; } Visage;     /* incline : > 0 le sourcil monte vers le nez (triste), < 0 il descend (colère) */
static void visageDe(int ex, Visage *v) {
    memset(v, 0, sizeof *v); v->ouvre = 1;
#define SOURCILS(m, i) v->monte[0] = v->monte[1] = (m); v->incline[0] = v->incline[1] = (i)
    switch (ex) {
    case EX_JOIE: SOURCILS(.012f, .06f); v->bouche = BO_SOURIRE; break;
    case EX_RIRE: SOURCILS(.022f, .1f); v->bouche = BO_RIRE; v->yeux[0] = v->yeux[1] = YE_PLISSES; break;
    case EX_TRISTE: SOURCILS(.004f, .42f); v->ouvre = .84f; v->bouche = BO_TRISTE; break;
    case EX_PLEURE: SOURCILS(.002f, .5f); v->yeux[0] = v->yeux[1] = YE_FERMES; v->bouche = BO_TRISTE; v->larmes = 1; break;
    case EX_COLERE: SOURCILS(-.026f, -.42f); v->ouvre = .8f; v->bouche = BO_DENTS; break;
    case EX_SURPRISE: SOURCILS(.034f, .1f); v->ouvre = 1.13f; v->bouche = BO_O; break;
    case EX_PENSIF: v->monte[0] = .026f; v->incline[0] = .1f; v->monte[1] = -.012f; v->incline[1] = -.16f; v->ouvre = .9f; v->bouche = BO_TRAIT; break;
    case EX_CLIN: SOURCILS(.01f, .05f); v->yeux[1] = YE_PLISSES; v->bouche = BO_SOURIRE; break;
    case EX_GENE: SOURCILS(.012f, .34f); v->ouvre = .92f; v->bouche = BO_VAGUE; v->rouge = 1; break;
    case EX_AMOUR: SOURCILS(.02f, .14f); v->yeux[0] = v->yeux[1] = YE_COEUR; v->bouche = BO_SOURIRE; v->rouge = 1; break;
    case EX_DECIDE: SOURCILS(-.014f, -.26f); break;
    case EX_DORT: SOURCILS(.004f, .12f); v->yeux[0] = v->yeux[1] = YE_FERMES; v->bouche = BO_O; break;
    }
#undef SOURCILS
}
/* la bouche ouverte quand il parle, selon l'expression ; ouvre : 0 (fermée) à 1 */
static int boucheParle(int ex) { return ex == EX_COLERE ? BO_DENTS : ex == EX_RIRE ? BO_RIRE : ex == EX_TRISTE || ex == EX_PLEURE || ex == EX_SURPRISE || ex == EX_PENSIF ? BO_O : BO_SOURIRE; }
static float boucheOuvre(const PersoM *m) { return m->parle > 0 ? .5f + .5f * sinf(TEMPS * 17) * cosf(TEMPS * 6.1f + 1) : 0; }
static int exprDe(const PersoM *m) { return m->expr ? m->expr : m->geste > 0 && m->geste < GE_NB ? GESTES[m->geste].expr : EX_NEUTRE; }
/* une expression écrite dans un texte (« [joie] Bonjour ! », scènes et répliques de l'atelier) : -1 si ce n'en est pas une */
static int exprLire(const char *s, size_t n) { for (int i = 0; i < EX_N; i++) if (strlen(EX_CLE[i]) == n && !strncmp(EX_CLE[i], s, n)) return i; return -1; }
/* faire un geste pendant « duree » secondes (0 : sa durée à lui, dans GESTES) ; il recommence même si c'est le même ; GE_AUCUN : arrêter */
/* Une action (GST_PARLE et après) finit toujours : sans durée à elle, ACTION_T secondes (steve, 2026-12-23 : « le personnage continue de faire le mouvement ») ;
   pour la garder plus longtemps : persoTenir. Seules les poses de la roue, des photos et de la pêche durent jusqu'à ce qu'on bouge. */
#define ACTION_T 1.5f
static void persoGeste(PersoM *m, int g, float duree) { m->geste = g; m->gesteT = 0; if (duree <= 0) duree = GESTES[g].duree; if (duree <= 0 && g >= GST_PARLE) duree = ACTION_T; m->gFin = duree > 0 ? TEMPS + duree : 1e9f; }
/* le tenir tant qu'on le redemande à chaque image (il attend la fin d'un geste bref) */
static void persoTenir(PersoM *m, int g) {
    if (m->geste != g) { if (m->geste && TEMPS < m->gFin) return; persoGeste(m, g, .1f); }
    m->gFin = fmaxf(m->gFin, TEMPS + .1f);
}
