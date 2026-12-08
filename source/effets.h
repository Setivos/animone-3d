/* effets.h — les 21 effets d'attaque en 3D (les mêmes noms que contenu/effets/<nom>.png d'Animone 2D : « anim » des attaques),
   les états (poison, sommeil…) montrés sur l'Animone, les chiffres de dégâts. Des petites formes lumineuses, sans texture. */
#pragma once

static const char *EFFETS[21] = {"bulles", "charme", "coup", "eclaboussure", "eclair", "etoiles", "explosion", "feuilles", "flammes", "givre",
                                 "griffes", "lumiere", "poison", "rayon", "roches", "soin", "sommeil", "stat-moins", "stat-plus", "vague", "vent"};
enum { FXM_BOULE, FXM_ETOILE, FXM_COEUR, FXM_FEUILLE, FXM_ECLAT, FXM_FLECHE, FXM_ANNEAU, FXM_Z, FXM_ROCHER, FXM_TRAIT, FXM_RAYON, FXM_N };
static Mesh FXM[FXM_N];

static int effetIdx(const char *id) { for (int i = 0; i < 21; i++) if (!strcmp(EFFETS[i], id)) return i; return -1; }
/* l'effet d'une attaque : celui donné par Animone 2D (« anim »), sinon d'après son type ou ce qu'elle fait (comme effetPour en 2D) */
static const char *effetPour(const Attaque *a) {
    if (a->anim[0] && effetIdx(a->anim) >= 0) return a->anim;
    if (a->puissance <= 0) {
        const char *e = a->effet;
        return !strcmp(e, "soin") ? "soin" : strchr(e, '+') ? "stat-plus" : strchr(e, '-') ? "stat-moins" : !strcmp(e, "poison") ? "poison"
             : !strcmp(e, "sommeil") ? "sommeil" : !strcmp(e, "para") ? "eclair" : !strcmp(e, "brulure") ? "flammes" : "etoiles";
    }
    const char *t = a->type;
    return !strcmp(t, "flamme") ? (a->puissance >= 90 ? "explosion" : "flammes") : !strcmp(t, "onde") ? (a->puissance >= 75 ? "vague" : "eclaboussure")
         : !strcmp(t, "feuille") ? "feuilles" : !strcmp(t, "brise") ? "vent" : !strcmp(t, "caillou") ? "roches" : !strcmp(t, "etincelle") ? "eclair" : "coup";
}
/* l'effet se joue sur soi (soin, stat-plus) ou sur l'adversaire */
static int effetSurSoi(const char *id) { return !strcmp(id, "soin") || !strcmp(id, "stat-plus"); }

static void effetsInit(void) {
    Constr c = {0}; V3 b = v3(1, 1, 1);
    cSphere(&c, m4id(), b, 1, 8, 5); FXM[FXM_BOULE] = envoyer(&c);
    for (int i = 0; i < 5; i++) {      /* une étoile à 5 branches, plate, épaisse */
        float a0 = i * 2 * PI / 5, a1 = a0 + PI / 5, a2 = a0 - PI / 5;
        V3 p = v3(sinf(a0), cosf(a0), 0), q1 = v3(sinf(a1) * .45f, cosf(a1) * .45f, 0), q2 = v3(sinf(a2) * .45f, cosf(a2) * .45f, 0);
        V3 av = v3(0, 0, .25f), ar = v3(0, 0, -.25f);
        cTri(&c, av, q2, p, b, 1); cTri(&c, av, p, q1, b, 1); cTri(&c, ar, p, q2, b, 1); cTri(&c, ar, q1, p, b, 1);
    }
    FXM[FXM_ETOILE] = envoyer(&c);
    cSphere(&c, transfo(v3(-.32f, .2f, 0), v3(0, 0, 0), v3(.42f, .42f, .3f)), b, 1, 8, 5);
    cSphere(&c, transfo(v3(.32f, .2f, 0), v3(0, 0, 0), v3(.42f, .42f, .3f)), b, 1, 8, 5);
    cTronc(&c, transfo(v3(0, -.3f, 0), v3(180, 0, 0), v3(1, .7f, .45f)), .62f, 0, b, 1, 8); FXM[FXM_COEUR] = envoyer(&c);
    cSphere(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(.35f, .06f, 1)), b, .3f, 6, 3); FXM[FXM_FEUILLE] = envoyer(&c);
    cTronc(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(1, 2, 1)), .3f, 0, b, 1, 5); FXM[FXM_ECLAT] = envoyer(&c);
    cTronc(&c, transfo(v3(0, .35f, 0), v3(0, 0, 0), v3(1, .5f, 1)), .5f, 0, b, 1, 6);
    cBoite(&c, transfo(v3(0, -.15f, 0), v3(0, 0, 0), v3(.18f, .3f, .18f)), b, 1); FXM[FXM_FLECHE] = envoyer(&c);
    for (int i = 0; i < 20; i++) {     /* un anneau plat */
        float a0 = i * 2 * PI / 20, a1 = (i + 1) * 2 * PI / 20;
        V3 i0 = v3(sinf(a0) * .85f, 0, cosf(a0) * .85f), i1 = v3(sinf(a1) * .85f, 0, cosf(a1) * .85f), o0 = v3(sinf(a0), 0, cosf(a0)), o1 = v3(sinf(a1), 0, cosf(a1));
        cQuad(&c, i0, o0, o1, i1, b, 1); cQuad(&c, i1, o1, o0, i0, b, 1);
    }
    FXM[FXM_ANNEAU] = envoyer(&c);
    cBoite(&c, transfo(v3(0, .4f, 0), v3(0, 0, 0), v3(.4f, .08f, .06f)), b, 1); cBoite(&c, transfo(v3(0, -.4f, 0), v3(0, 0, 0), v3(.4f, .08f, .06f)), b, 1);
    cBoite(&c, transfo(v3(0, 0, 0), v3(0, 0, 48), v3(.08f, .55f, .06f)), b, 1); FXM[FXM_Z] = envoyer(&c);
    cSphere(&c, transfo(v3(0, 0, 0), v3(20, 30, 0), v3(1, .8f, .9f)), b, 0, 6, 4); FXM[FXM_ROCHER] = envoyer(&c);
    cBoite(&c, m4id(), b, 1); FXM[FXM_TRAIT] = envoyer(&c);
    cTronc(&c, m4id(), 1, 1, b, 1, 10); FXM[FXM_RAYON] = envoyer(&c);
}

/* ---- dessiner une pièce : position, taille, rotation (Y puis Z), couleur ---- */
static void fx(int m, V3 p, V3 taille, float ry, float rz, V3 col, float a) {
    if (a <= 0.01f || taille.x <= 0) return;
    dessiner(&FXM[m], m4mul(m4trans(p), m4mul(m4rotY(ry), m4mul(m4rotZ(rz), m4echelle(taille)))), col.x, col.y, col.z, a);
}
static V3 vk(float k) { return v3(k, k, k); }
static float fenetre(float u, float a, float b) { return clampf((u - a) / (b - a), 0, 1); }   /* 0 avant a, 1 après b */
static float bosse(float t) { return t <= 0 || t >= 1 ? 0 : sinf(t * PI); }
static float hs(int i, int k) { return hachef(i, k, 31); }    /* un hasard fixe par particule */

/* u va de 0 à 1 pendant toute l'attaque ; de / vers : les centres des deux Animones ; col : la couleur du type */
static void effetDessiner(const char *id, float u, V3 de, V3 vers, V3 col) {
    int e = effetIdx(id); if (e < 0) e = 2;
    V3 dir = vsub(vers, de); float angle = atan2f(dir.x, dir.z);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    switch (e) {
    case 0: /* bulles : des bulles qui flottent en ondulant vers la cible, puis éclatent */
        for (int i = 0; i < 12; i++) {
            float t = fenetre(u, .15f + i * .025f, .65f + i * .025f); if (t <= 0) continue;
            V3 p = vlerp(de, vers, t); p.y += sinf(t * 9 + i) * .15f + (hs(i, 1) - .5f) * .4f; p.x += (hs(i, 2) - .5f) * .5f;
            float k = (.08f + hs(i, 3) * .08f) * (t >= 1 ? 1 + (u - .7f) * 6 : 1);
            fx(FXM_BOULE, p, vk(k), 0, 0, v3(.75f, .92f, 1.1f), t >= 1 ? clampf(1 - (u - .75f) * 5, 0, .7f) : .55f);
        }
        break;
    case 1: /* charme : des cœurs roses qui volent vers la cible et tournent autour */
        for (int i = 0; i < 7; i++) {
            float t = fenetre(u, .15f + i * .04f, .55f + i * .04f); if (t <= 0) continue;
            V3 p = vlerp(de, vers, t); p.y += bosse(t) * .6f + .2f;
            if (t >= 1) { float a = TEMPS * 3 + i * .9f; p = vadd(vers, v3(cosf(a) * .6f, .4f + sinf(a * 2) * .1f, sinf(a) * .6f)); }
            fx(FXM_COEUR, p, vk(.13f + .02f * sinf(TEMPS * 8 + i)), angle, 0, v3(1.3f, .55f, .8f), 1 - fenetre(u, .85f, 1));
        }
        break;
    case 2: /* coup : un éclair blanc à l'impact et des étincelles */
    case 10: { /* griffes : trois entailles en biais sur la cible */
        float t = fenetre(u, .45f, .8f); if (t <= 0 || t >= 1) break;
        if (e == 2) {
            fx(FXM_ETOILE, vadd(vers, v3(0, .2f, 0)), vk(.2f + t * .5f), angle, t * 2, v3(1.5f, 1.4f, 1.1f), 1 - t);
            for (int i = 0; i < 8; i++) { float a = i * PI / 4; fx(FXM_BOULE, vadd(vers, v3(cosf(a) * t * .9f, .2f + sinf(a) * t * .9f, 0)), vk(.06f * (1 - t)), 0, 0, v3(1.4f, 1.2f, .7f), 1); }
        } else for (int k = 0; k < 3; k++) {
            float l = clampf(t * 2.5f - k * .3f, 0, 1);
            V3 p = vadd(vers, v3(cosf(angle) * (k - 1) * .22f, .25f, -sinf(angle) * (k - 1) * .22f));
            fx(FXM_TRAIT, p, v3(.025f, .45f * l, .02f), angle + PI / 2, .6f, v3(1.5f, .6f, .5f), 1 - fenetre(t, .6f, 1));
        }
        break; }
    case 3: /* éclaboussure : des gouttes en cloche, puis une couronne d'eau */
        for (int i = 0; i < 10; i++) {
            float t = fenetre(u, .2f + i * .02f, .55f + i * .02f); if (t <= 0 || t >= 1) continue;
            V3 p = vlerp(de, vers, t); p.y += bosse(t) * .9f; p.x += (hs(i, 1) - .5f) * .3f;
            fx(FXM_BOULE, p, vk(.07f), 0, 0, v3(.5f, .8f, 1.3f), .8f);
        }
        { float t = fenetre(u, .6f, .95f); if (t > 0 && t < 1) fx(FXM_ANNEAU, vadd(vers, v3(0, -.4f, 0)), v3(.3f + t, 1, .3f + t), 0, 0, v3(.6f, .9f, 1.3f), 1 - t); }
        break;
    case 4: /* éclair : un zigzag qui tombe du ciel sur la cible, qui clignote */
        { float t = fenetre(u, .4f, .8f); if (t <= 0 || t >= 1 || ((int)(u * 40) & 1)) break;
          V3 p = vadd(vers, v3(0, 3, 0));
          for (int k = 0; k < 6; k++) {
              V3 q = vadd(vers, v3((hs(k + (int)(u * 8), 1) - .5f) * .6f, 3 - (k + 1) * .5f, (hs(k, 2) - .5f) * .3f)); if (k == 5) q = vers;
              V3 m = vlerp(p, q, .5f), d = vsub(q, p);
              fx(FXM_TRAIT, m, v3(.05f, vlen(d) / 2, .05f), 0, -atan2f(d.x, -d.y) + PI, v3(1.6f, 1.5f, .5f), 1);
              p = q;
          }
          fx(FXM_BOULE, vers, vk(.5f * (1 - t)), 0, 0, v3(1.6f, 1.5f, .6f), .6f); }
        break;
    case 5: /* étoiles : des étoiles qui tournent au-dessus de la tête de la cible */
        for (int i = 0; i < 5; i++) {
            float t = fenetre(u, .3f, .5f), a = TEMPS * 4 + i * 2 * PI / 5;
            if (t <= 0) continue;
            V3 p = vadd(vers, v3(cosf(a) * .5f, .55f + sinf(a * 2) * .05f, sinf(a) * .5f));
            fx(FXM_ETOILE, p, vk(.12f * t), a, a, v3(1.5f, 1.4f, .4f), 1 - fenetre(u, .88f, 1));
        }
        break;
    case 6: /* explosion : une boule de feu qui gonfle et des débris */
        { float t = fenetre(u, .45f, .95f); if (t <= 0 || t >= 1) break;
          fx(FXM_BOULE, vers, vk(.3f + t * 1.1f), 0, 0, v3(1.6f, .8f + (1 - t) * .6f, .3f), (1 - t) * .85f);
          fx(FXM_BOULE, vers, vk(.2f + t * .6f), 0, 0, v3(1.7f, 1.6f, 1.2f), (1 - t) * .9f);
          for (int i = 0; i < 12; i++) {
              V3 d = vnorm(v3(hs(i, 1) - .5f, hs(i, 2) * .8f, hs(i, 3) - .5f));
              V3 p = vadd(vers, vmul(d, t * 1.6f)); p.y -= t * t * .8f;
              fx(FXM_ROCHER, p, vk(.06f * (1 - t * .5f)), i, i, v3(.4f, .3f, .25f), 1);
          } }
        break;
    case 7: /* feuilles : des feuilles qui tournoient vers la cible */
        for (int i = 0; i < 12; i++) {
            float t = fenetre(u, .15f + i * .03f, .6f + i * .03f); if (t <= 0 || t >= 1) continue;
            float a = t * 10 + i;
            V3 p = vlerp(de, vers, t); p = vadd(p, v3(cosf(a) * .35f, sinf(a) * .25f + .1f, sinf(a) * .35f));
            fx(FXM_FEUILLE, p, vk(.16f), a * 2, a, i & 1 ? v3(.5f, 1.1f, .4f) : v3(.7f, 1.2f, .3f), 1);
        }
        break;
    case 8: /* flammes : un jet de flammes qui monte et s'élargit */
        for (int i = 0; i < 18; i++) {
            float t = fenetre(u, .18f + i * .018f, .5f + i * .018f); if (t <= 0 || t >= 1.f) continue;
            V3 p = vlerp(de, vers, t); p.y += t * .2f + (hs(i, 1) - .5f) * .2f; p.x += (hs(i, 2) - .5f) * .25f * t;
            V3 c = t < .5f ? v3(1.7f, 1.5f, .5f) : v3(1.7f, .7f + (1 - t) * .5f, .2f);
            fx(FXM_BOULE, p, vk(.06f + t * .16f), 0, 0, c, .9f - t * .3f);
        }
        { float t = fenetre(u, .55f, .95f); if (t > 0 && t < 1) for (int i = 0; i < 6; i++) {
            V3 p = vadd(vers, v3((hs(i, 4) - .5f) * .7f, -.3f + t * (.6f + hs(i, 5) * .5f), (hs(i, 6) - .5f) * .7f));
            fx(FXM_ECLAT, p, vk(.25f * (1 - t)), 0, 0, v3(1.7f, .7f, .2f), 1 - t); } }
        break;
    case 9: /* givre : des éclats de glace qui filent, puis des cristaux autour de la cible */
        for (int i = 0; i < 8; i++) {
            float t = fenetre(u, .2f + i * .03f, .5f + i * .03f); if (t <= 0 || t >= 1) continue;
            V3 p = vlerp(de, vers, t); p.y += (hs(i, 1) - .5f) * .4f; p.x += (hs(i, 2) - .5f) * .3f;
            fx(FXM_ECLAT, p, v3(.1f, .2f, .1f), angle, PI / 2, v3(.8f, 1.2f, 1.5f), .9f);
        }
        { float t = fenetre(u, .55f, .75f); if (t > 0) for (int i = 0; i < 7; i++) {
            float a = i * 2 * PI / 7;
            fx(FXM_ECLAT, vadd(vers, v3(cosf(a) * .45f, -.3f, sinf(a) * .45f)), v3(.12f * t, .28f * t, .12f * t), a, (hs(i, 3) - .5f) * .6f, v3(.8f, 1.2f, 1.5f), .8f * (1 - fenetre(u, .88f, 1))); } }
        break;
    case 11: /* lumière : l'attaquant brille, puis un éclat doré sur la cible avec des rayons */
        { float t0 = bosse(fenetre(u, .1f, .45f)); if (t0 > 0) fx(FXM_BOULE, de, vk(.4f + t0 * .3f), 0, 0, v3(1.6f, 1.5f, 1.1f), t0 * .6f);
          float t = fenetre(u, .45f, .9f); if (t > 0 && t < 1) {
              fx(FXM_BOULE, vers, vk(.3f + t * .6f), 0, 0, v3(1.7f, 1.6f, 1.1f), (1 - t) * .8f);
              for (int i = 0; i < 8; i++) fx(FXM_TRAIT, vers, v3(.03f, .3f + t * .7f, .03f), 0, i * PI / 4, v3(1.7f, 1.5f, .8f), (1 - t) * .9f);
          } }
        break;
    case 12: /* poison : des bulles violettes qui montent autour de la cible */
    case 16: /* sommeil : des Z qui montent en se balançant */
        for (int i = 0; i < (e == 12 ? 12 : 4); i++) {
            float t = fenetre(u, .3f + i * .04f, .75f + i * .04f); if (t <= 0 || t >= 1) continue;
            V3 p = vadd(vers, v3(e == 12 ? (hs(i, 1) - .5f) * .8f : .3f + sinf(t * 6) * .15f, -.2f + t * 1.1f, e == 12 ? (hs(i, 2) - .5f) * .6f : 0));
            if (e == 12) fx(FXM_BOULE, p, vk(.06f + hs(i, 3) * .07f), 0, 0, v3(.9f, .4f, 1.2f), .8f * (1 - t));
            else fx(FXM_Z, p, vk(.18f + t * .1f), angle + PI / 2, sinf(t * 6) * .3f, v3(.7f, .8f, 1.4f), 1 - t);
        }
        break;
    case 13: /* rayon : un faisceau de la couleur du type, de l'attaquant à la cible */
        { float t = fenetre(u, .3f, .45f), f = 1 - fenetre(u, .75f, .9f); if (t <= 0 || f <= 0) break;
          V3 b = vlerp(de, vers, t), m = vlerp(de, b, .5f); float l = vlen(vsub(b, de)) / 2;
          float r = .08f + sinf(TEMPS * 40) * .015f;
          dessiner(&FXM[FXM_RAYON], m4mul(m4trans(m), m4mul(m4rotY(angle), m4mul(m4rotX(PI / 2), m4echelle(v3(r, l * 2, r))))), col.x * 1.4f + .3f, col.y * 1.4f + .3f, col.z * 1.4f + .3f, .85f * f);
          fx(FXM_BOULE, b, vk(.25f), 0, 0, v3(1.6f, 1.6f, 1.6f), .6f * f); }
        break;
    case 14: /* roches : des rochers qui tombent sur la cible */
        for (int i = 0; i < 6; i++) {
            float t = fenetre(u, .3f + i * .05f, .55f + i * .05f); if (t <= 0) continue;
            V3 p = vadd(vers, v3((hs(i, 1) - .5f) * .8f, 3 * (1 - t * t), (hs(i, 2) - .5f) * .6f));
            if (t >= 1) p.y = -.35f;
            fx(FXM_ROCHER, p, vk(.14f + hs(i, 3) * .1f), i + t * 3, t * 2, v3(.62f, .56f, .5f), 1 - fenetre(u, .85f, 1));
        }
        break;
    case 15: /* soin : des étincelles vertes qui montent autour de l'Animone, et un anneau */
    case 17: /* stat-moins : des flèches bleues qui descendent autour de la cible */
    case 18: { /* stat-plus : des flèches rouges qui montent autour de l'Animone */
        V3 o = e == 17 ? vers : de;
        float ta = fenetre(u, .2f, .9f);
        if (ta > 0 && ta < 1) fx(FXM_ANNEAU, vadd(o, v3(0, e == 17 ? .6f - ta : -.4f + ta, 0)), v3(.6f, 1, .6f), 0, 0, e == 15 ? v3(.6f, 1.5f, .7f) : e == 17 ? v3(.5f, .7f, 1.4f) : v3(1.5f, .6f, .4f), .6f * (1 - ta));
        for (int i = 0; i < 8; i++) {
            float t = fenetre(u, .2f + i * .05f, .6f + i * .05f); if (t <= 0 || t >= 1) continue;
            float a = i * 2 * PI / 8 + .3f;
            V3 p = vadd(o, v3(cosf(a) * .5f, e == 17 ? .8f - t * 1.2f : -.4f + t * 1.2f, sinf(a) * .5f));
            if (e == 15) fx(FXM_ETOILE, p, vk(.07f), TEMPS * 3, 0, v3(.8f, 1.6f, .8f), 1 - t);
            else fx(FXM_FLECHE, p, vk(.14f), 0, e == 17 ? PI : 0, e == 17 ? v3(.5f, .7f, 1.5f) : v3(1.6f, .6f, .4f), 1 - t);
        }
        break; }
    case 19: /* vague : un mur d'eau qui roule vers la cible */
        { float t = fenetre(u, .2f, .7f); if (t <= 0 || t >= 1.05f) break;
          V3 c = vlerp(de, vers, t); V3 lat = v3(cosf(angle), 0, -sinf(angle));
          for (int i = 0; i < 9; i++) for (int k = 0; k < 3; k++) {
              V3 p = vadd(c, vadd(vmul(lat, (i - 4) * .2f), v3(0, -.5f + k * .3f + bosse(t) * .4f, 0)));
              p = vadd(p, vmul(vnorm(dir), -k * .12f + sinf(TEMPS * 10 + i) * .04f));
              fx(FXM_BOULE, p, vk(.16f - k * .03f), 0, 0, k == 2 ? v3(1.2f, 1.3f, 1.4f) : v3(.35f, .65f, 1.3f), .75f * (1 - fenetre(u, .7f, .9f)));
          } }
        break;
    case 20: /* vent : des tourbillons de traits blancs qui traversent la cible */
        for (int i = 0; i < 14; i++) {
            float t = fenetre(u, .2f + i * .02f, .7f + i * .02f); if (t <= 0 || t >= 1) continue;
            float a = t * 14 + i * .45f, r = .35f + (i % 3) * .1f;
            V3 p = vlerp(de, vers, t); p = vadd(p, v3(cosf(a) * r, sinf(a) * r * .6f + .1f, sinf(a) * r * .4f));
            fx(FXM_TRAIT, p, v3(.015f, .12f, .015f), angle + PI / 2, a, v3(1.3f, 1.4f, 1.4f), .7f * bosse(t));
        }
        break;
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}

/* un état qui reste (poison, sommeil…) : un petit effet en boucle sur l'Animone (p : le haut de sa tête) */
static void etatDessiner(int etat, V3 p, float t) {
    if (!etat) return;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    for (int i = 0; i < 3; i++) {
        float c = fmodf(t * .6f + i / 3.f, 1), a = t * 3 + i * 2.1f;
        switch (etat) {
        case ET_POISON: fx(FXM_BOULE, vadd(p, v3(cosf(a) * .3f, -.3f + c * .6f, sinf(a) * .3f)), vk(.06f), 0, 0, v3(.9f, .4f, 1.2f), 1 - c); break;
        case ET_SOMMEIL: fx(FXM_Z, vadd(p, v3(.25f + c * .2f, c * .6f, 0)), vk(.1f + c * .08f), 0, sinf(c * 6) * .3f, v3(.7f, .8f, 1.4f), 1 - c); break;
        case ET_PARA: if (((int)(t * 12) + i) % 4 == 0) fx(FXM_TRAIT, vadd(p, v3(cosf(a) * .35f, -.2f + i * .15f, sinf(a) * .35f)), v3(.02f, .12f, .02f), 0, a, v3(1.6f, 1.5f, .4f), 1); break;
        case ET_BRULURE: fx(FXM_ECLAT, vadd(p, v3(cosf(a) * .3f, -.4f + c * .3f, sinf(a) * .3f)), vk(.1f * (1 - c)), 0, 0, v3(1.7f, .7f, .2f), 1 - c); break;
        case ET_GEL: fx(FXM_ECLAT, vadd(p, v3(cosf(i * 2.1f) * .35f, -.5f, sinf(i * 2.1f) * .35f)), v3(.08f, .2f, .08f), 0, (i - 1) * .3f, v3(.8f, 1.2f, 1.5f), .8f); break;
        case ET_CONFUS: fx(FXM_ETOILE, vadd(p, v3(cosf(a) * .3f, .15f, sinf(a) * .3f)), vk(.07f), a, a, v3(1.5f, 1.4f, .4f), 1); break;
        }
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
static const char *ETATS_NOM[7] = {"", "Poison", "Sommeil", "Paralysé", "Brûlé", "Gelé", "Confus"};
static const unsigned ETATS_COUL[7] = {0, 0xb86ad8, 0x8a9ad8, 0xe8c83a, 0xe8642c, 0x7fd0f0, 0xe8a0c8};

/* un point de la scène à l'écran (pour les chiffres de dégâts) ; 0 s'il est derrière la caméra */
static int versEcran(V3 p, float *x, float *y) {
    const float *m = VP.m;
    float cx = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], cy = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (w <= 0.01f) return 0;
    *x = (cx / w * .5f + .5f) * ECR_L; *y = (1 - (cy / w * .5f + .5f)) * ECR_H;
    return 1;
}
