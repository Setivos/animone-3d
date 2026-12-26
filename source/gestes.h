#pragma once
/* Les gestes des personnages (demande de steve, 2026-12-22 : « donne aux PNJ les mêmes mouvements pour leurs actions »).
   Les poses sont dans poses.h (gestePose) ; ici, qui fait quel geste, d'après ce qui se passe : une seule fonction par image (gestesMaj, appelée avant
   de dessiner le monde) regarde la réplique affichée, le dresseur qui arrive, la bulle d'une scène, le câlin… (la pêche : peche.h ; les gestes choisis par le joueur : emotes.h) */
#define GESTE_VOIR 3.6f            /* à cette distance, un habitant tourne la tête vers le héros et le salue */
static struct { int qui; char ligne[220]; int num; } GES = {-1, "", 0};

static int vvOccupe(int i);      /* vie_village.h : il a déjà quelque chose à faire */
static int gesteHabitant(const Habitant *h) { return !h->cache && (h->sorte == HB_PNJ || h->sorte == HB_DRESSEUR) && h->pm.c.vbo; }
static int gesteBattu(const Habitant *h) { char k[80]; if (h->sorte != HB_DRESSEUR) return 0; cleDresseur(h, k, sizeof k); return aDrap(k); }
static void gesteQui(int geste, float duree) { if (GES.qui >= 0 && GES.qui < C.npnj && gesteHabitant(&C.pnj[GES.qui])) persoGeste(&C.pnj[GES.qui].pm, geste, duree); }
/* le héros s'adresse à quelqu'un, ou touche à quelque chose (histoireParler) */
static void gestesDebut(Habitant *h) {
    GES.qui = (int)(h - C.pnj); GES.ligne[0] = 0;
    switch (h->sorte) {
    case HB_OBJET: case HB_ARBUSTE: case HB_COFFRE: persoGeste(&JOUEUR, GST_RAMASSE, 1.1f); break;
    case HB_INTERRUPTEUR: case HB_ATELIER: persoGeste(&JOUEUR, GST_DONNE, .8f); break;
    case HB_DRESSEUR: gesteQui(gesteBattu(h) ? GST_DECU : GST_DEFI, 1.6f); break;
    case HB_PNJ: h->salue = 1; gesteQui(GST_SALUE, 1.2f); break;
    default: break;
    }
}
/* celui qui dit cette ligne (« Nom : … ») : l'habitant de ce nom le plus près, d'abord celui à qui on parle ; -1 si personne */
static int gesteParleur(const char *l) {
    const char *f = strstr(l, " : "); if (!f || f - l >= 40) return -1;
    size_t n = (size_t)(f - l); int m = -1; float md = 14;
    for (int i = 0; i < C.npnj; i++) { const Habitant *h = &C.pnj[i];
        if (!gesteHabitant(h) || strlen(h->nom) != n || strncmp(h->nom, l, n)) continue;
        if (i == GES.qui) return i;
        float d = hypotf(h->x - M.x, h->z - M.z); if (d < md) { md = d; m = i; } }
    return m;
}
/* une nouvelle réplique à l'écran : les gestes de celui qui parle et du héros */
static void gestesLigne(const char *l) {
    int p = gesteParleur(l); size_t n = strlen(l);
    if (p >= 0) {
        PersoM *m = &C.pnj[p].pm; GES.qui = p;
        int question = 0; for (const char *q = l + (n > 4 ? n - 4 : 0); *q; q++) if (*q == '?') question = 1;
        int geste = gesteBattu(&C.pnj[p]) ? GST_DECU : strstr(l, "revoir") || strstr(l, "bientôt") ? GST_SALUE : question ? GST_QUESTION : (n + (size_t)GES.num) % 2 ? GST_PARLE : GST_PARLE2;
        float duree = clampf(.8f + n * .03f, 1, 4);
        if (m->geste && TEMPS < m->gFin - .3f && (m->geste == GST_SALUE || m->geste == GST_DEFI)) m->gFin = fminf(m->gFin, TEMPS + 1.2f);     /* il finit son bonjour, puis il parle (gestesMaj) */
        else persoGeste(m, geste, duree);
        if (GES.num % 2) persoGeste(&JOUEUR, GST_OUI, .9f);          /* le héros l'écoute */
    } else if (!strncmp(l, "Tu reçois", 9)) { gesteQui(GST_DONNE, 1.4f); persoGeste(&JOUEUR, GST_DONNE, 1.4f); }
    else if (!strncmp(l, "Tu donnes", 9)) { persoGeste(&JOUEUR, GST_DONNE, 1.4f); gesteQui(GST_DONNE, 1.4f); }
    else if (strstr(l, "réussi")) { persoGeste(&JOUEUR, GST_JOIE, 1.6f); gesteQui(GST_JOIE, 1.4f); }
    else if (strstr(l, "bientôt") || strstr(l, "revoir")) gesteQui(GST_SALUE, 1.4f);
    GES.num++;
}
/* ce que fait un habitant quand personne ne s'occupe de lui : de temps en temps, un petit geste (pas les mêmes, ni en même temps) */
static void gesteAttente(int i, Habitant *h) {
    float cycle = 9 + hachef(i, 7, 3) * 6, t = TEMPS + hachef(i, 1, 9) * cycle; int tour = (int)(t / cycle);
    if (h->marche != 0 || t - tour * cycle > 3.2f) return;
    static const int PNJ[] = {GST_PENSE, GST_HANCHES, GST_CROISE, GST_ETIRE, GST_HANCHES}, VEND[] = {GST_HANCHES, GST_DONNE, GST_CROISE}, DRES[] = {GST_CROISE, GST_HANCHES, GST_ETIRE};
    int k = (int)(hachef(i, tour, 5) * 60);
    persoTenir(&h->pm, h->sorte == HB_DRESSEUR ? DRES[k % 3] : h->nvend || h->soigne ? VEND[k % 3] : PNJ[k % 5]);
}
static void gestesMaj(void) {
    static char carte[40]; if (strcmp(carte, C.id)) { snprintf(carte, sizeof carte, "%s", C.id); GES.qui = -1; GES.ligne[0] = 0; }
    joueurMaillage();
    { static float pas; if (M.marche == pas) M.marche = 0; pas = M.marche; }      /* il n'avance plus (une question, une page, une action) : il se repose, au lieu de garder un pied en l'air */
    const char *l = M.nlignes && M.ligne < M.nlignes ? M.lignes[M.ligne] : "";
    if (strcmp(l, GES.ligne)) { snprintf(GES.ligne, sizeof GES.ligne, "%s", l); if (l[0]) gestesLigne(l); }
    if (l[0]) M.marche = 0;                                          /* on s'arrête pour parler (sans rester un pied en l'air) */
    int parleur = l[0] ? gesteParleur(l) : -1;
    if (V.calin) persoTenir(&JOUEUR, GST_CALIN);
    else if (V.mineT > 0) persoTenir(&JOUEUR, GST_FRAPPE);
    if (DUO.on && DUO.emoT > 0) persoTenir(&DUO.pm, GST_SALUE);
    if (ROC.on && !l[0]) persoTenir(&JOUEUR, ROC.tire ? GST_TIRE : GST_POUSSE);      /* les mains sur un rocher */
    for (int i = 0; i < C.npnj; i++) {
        Habitant *h = &C.pnj[i];
        if (h->sorte == HB_ROCHER && !h->cache && h->poussee > 0 && M.marche != 0) persoTenir(&JOUEUR, GST_POUSSE);
        if (!gesteHabitant(h)) continue;
        float dx = M.x - h->x, dz = M.z - h->z, d = hypotf(dx, dz), a = atan2f(dx, dz) - h->angle;
        while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI;
        if (l[0]) h->marche = 0;
        int occupe = i == parleur || H.approche == i || (l[0] && i == GES.qui);
        if (d < GESTE_VOIR && fabsf(a) < 1.5f) h->pm.regard = a;     /* il suit le héros des yeux */
        if (h->emoteT > 0) persoTenir(&h->pm, h->emote[0] == '!' ? GST_SURPRIS : h->emote[0] == '?' ? GST_PENSE : GST_JOIE);
        else if (H.approche == i && h->marche == 0) persoTenir(&h->pm, GST_DEFI);
        if (occupe || SC.on || h->va || vvOccupe(i) || !strcmp(h->role, "fantome")) continue;
        if (d < GESTE_VOIR && d > 1 && fabsf(a) < 1.2f && !h->salue && h->sorte == HB_PNJ && h->marche == 0 && !M.nlignes) { h->salue = 1; persoGeste(&h->pm, GST_SALUE, 1.6f); }
        else if (d < 16) gesteAttente(i, h);
    }
}
