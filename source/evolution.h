/* evolution.h — les évolutions, comme Animone 2D : au niveau voulu, par amitié (220 et plus), ou avec un objet (Pierre Soleil).
   Après un combat (ou un objet du sac), une petite scène : l'Animone brille, clignote entre ses deux formes de plus en plus vite,
   puis apparaît sous sa nouvelle forme. B pendant qu'il brille : il arrête d'évoluer (il réessaiera plus tard). */
#pragma once

#define AMI_EVOLUTION 220
static struct {
    int qui[6], vers[6], n;          /* la file : l'index dans l'équipe et la nouvelle espèce */
    float t; int fini, arrete, retour;   /* retour : l'écran où revenir (E_MONDE) */
    Lecteur lect;
} EVO;

/* les évolutions à embranchements (vivant.json, comme Animone 2D) : la nuit, la pluie, une carte, un objet, son caractère,
   l'amitié, une compétence. Un embranchement qui marche passe avant l'évolution habituelle. */
static int compNiveau(const char *id);   /* vie.h */
static int evoCondOk(const Mon *m, int k, const char *obj) {
    const char *v = VIV.evo[k].val; int sans = !obj;
    switch (VIV.evo[k].cond) {
    case EC_AUCUNE: return sans;
    case EC_JOUR: return sans && !estNuit();
    case EC_NUIT: return sans && estNuit();
    case EC_PLUIE: return sans && !strcmp(C.meteo, "pluie");
    case EC_NEIGE: return sans && !strcmp(C.meteo, "neige");
    case EC_CARTE: return sans && !strcmp(C.id, v);
    case EC_OBJET: return obj && !strcmp(obj, v);
    case EC_CARACTERE: { const Caractere *c = carDe(m->car); return sans && c && !strcmp(c->id, v); }
    case EC_AMITIE: return sans && m->ami >= (atoi(v) > 0 ? atoi(v) : 220);
    case EC_COMPETENCE: { char id[24] = ""; int n = 1; sscanf(v, "%23[^:]:%d", id, &n); return sans && compNiveau(id) >= n; }
    }
    return 0;
}
static int evoBranche(const Mon *m, const char *obj) {
    vivantCharger();
    for (int k = 0; k < VIV.nevo; k++) {
        if (strcmp(VIV.evo[k].esp, ESP[m->esp].id)) continue;
        if (VIV.evo[k].niveau > 0 && m->niv < VIV.evo[k].niveau) continue;
        if (!evoCondOk(m, k, obj)) continue;
        int ne = espIdx(VIV.evo[k].vers); if (ne >= 0 && ne != m->esp) return ne;
    }
    return -1;
}
/* l'espèce vers laquelle cet Animone évolue maintenant (objet : celui qu'on lui donne, ou NULL), sinon -1 */
static int evoCible(const Mon *m, const char *objet) {
    { int br = evoBranche(m, objet); if (br >= 0) return br; }
    const Espece *e = &ESP[m->esp];
    if (!e->evoVers[0]) return -1;
    int v = espIdx(e->evoVers); if (v < 0 || v == m->esp) return -1;
    if (e->evoObjet[0]) return objet && !strcmp(objet, e->evoObjet) ? v : -1;
    if (objet) return -1;
    if (e->evoNiv > 0 && m->niv >= e->evoNiv) return v;
    if (e->evoAmi && m->ami >= AMI_EVOLUTION) return v;
    return -1;
}
static void evoAjouter(int qui, int vers) {
    for (int i = 0; i < EVO.n; i++) if (EVO.qui[i] == qui) return;
    if (EVO.n < 6) { EVO.qui[EVO.n] = qui; EVO.vers[EVO.n] = vers; EVO.n++; }
}
/* tous les Animones de l'équipe qui peuvent évoluer (après un combat gagné) */
static void evoChercher(void) { for (int i = 0; i < P.n; i++) if (P.equipe[i].pv > 0) { int v = evoCible(&P.equipe[i], NULL); if (v >= 0) evoAjouter(i, v); } }
static void evoSuivante(void) {
    EVO.t = 0; EVO.fini = 0; EVO.arrete = 0; EVO.lect = lecteurNeuf();
    lecteurRelancer(&EVO.lect, &espece(P.equipe[EVO.qui[0]].esp)->modele, "saut-de-joie");
}
/* s'il y en a, lance la scène (renvoie 1) */
static int evoLancer(void) {
    if (!EVO.n) return 0;
    EVO.retour = ETAT == E_COMBAT ? E_MONDE : ETAT; ETAT = E_EVOLUTION; evoSuivante();
    return 1;
}
#define EVO_BRILLE 4.2f
static void evoFaire(void) {
    Mon *m = &P.equipe[EVO.qui[0]]; int ancien = m->pvmax;
    m->esp = EVO.vers[0]; calculerStats(m); m->pv += m->pvmax - ancien; if (m->pv < 1) m->pv = 1; if (m->pv > m->pvmax) m->pv = m->pvmax;
    P.vus[m->esp] = 1; P.attrapes[m->esp] = 1;
    Espece *e = &ESP[m->esp];          /* les attaques de la nouvelle forme à ce niveau, s'il a de la place */
    for (int i = 0; i < e->natt; i++) if (e->att[i].niveau == m->niv && m->natt < 4) {
        int a = e->att[i].att, connu = 0; for (int k = 0; k < m->natt; k++) if (m->att[k] == a) connu = 1;
        if (!connu) m->att[m->natt++] = a;
    }
    lecteurRelancer(&EVO.lect, &espece(m->esp)->modele, "saut-de-joie");
}
static void evolutionMaj(float dt) {
    if (!EVO.n) { ETAT = EVO.retour ? EVO.retour : E_MONDE; return; }
    EVO.t += dt; lecteurAvancer(&EVO.lect, dt);
    Mon *m = &P.equipe[EVO.qui[0]];
    if (lecteurFini(&EVO.lect, &espece(m->esp)->modele)) lecteurJouer(&EVO.lect, &espece(m->esp)->modele, "attente");
    if (!EVO.fini && !EVO.arrete) {
        if (IN.b && EVO.t > 0.8f) { EVO.arrete = 1; EVO.t = 0; return; }
        if (EVO.t >= EVO_BRILLE) { char avant[32]; snprintf(avant, sizeof avant, "%s", ESP[m->esp].nom);
            int surnomEspece = !strcmp(m->surnom, avant);
            evoFaire(); if (surnomEspece) snprintf(m->surnom, sizeof m->surnom, "%s", ESP[m->esp].nom);
            EVO.fini = 1; EVO.t = 0; M.flash = 1; }
        return;
    }
    if (EVO.t > 0.6f && (IN.a || IN.tap || (AUTOTEST && EVO.t > 1.5f))) {
        memmove(EVO.qui, EVO.qui + 1, sizeof(int) * 5); memmove(EVO.vers, EVO.vers + 1, sizeof(int) * 5); EVO.n--;
        if (EVO.n) evoSuivante(); else { ETAT = EVO.retour ? EVO.retour : E_MONDE; M.fondu = 1; sauvegarder(); }
    }
}
static void evolutionDessiner3D(void) {
    if (!EVO.n) return;
    Ambiance a = C.amb;
    ciel(v3(.16f, .12f, .32f), v3(.42f, .34f, .62f));
    V3 oeil = v3(sinf(TEMPS * .3f) * .6f, 1.3f, 4.2f), cible = v3(0, .7f, 0);
    M4 proj = m4persp(40 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 60), vue = m4regard(oeil, cible, v3(0, 1, 0));
    scene3D(vue, proj, oeil, &a);
    Mon *m = &P.equipe[EVO.qui[0]];
    /* pendant qu'il brille : on voit l'ancienne et la nouvelle forme, de plus en plus vite, toutes blanches */
    int forme = m->esp; float blanc = 1;
    if (!EVO.fini && !EVO.arrete) {
        float u = EVO.t / EVO_BRILLE, f = 1.2f + u * u * 14; blanc = 1 + clampf(EVO.t * 1.5f, 0, 1) * 5;
        if (u > .25f && sinf(EVO.t * f * PI) > 0) forme = EVO.vers[0];
    } else if (EVO.fini) blanc = 1 + clampf(1 - EVO.t * 1.5f, 0, 1) * 5;
    Espece *e = espece(forme);
    float s = 1.3f * e->echelle;
    M4 mat = m4mul(m4trans(v3(0, 0, 0)), m4mul(m4rotY(TEMPS * .5f), m4echelle(v3(s, s, s))));
    float r = blanc, g = blanc, b = blanc; if (blanc <= 1.01f) monTeinteRGB(m, &r, &g, &b);
    dessinerVariante(e, blanc <= 1.01f ? m->variante : 0, mat, forme == m->esp ? &EVO.lect : NULL, 0, r, g, b, 1);
    dessinerOmbre(v3(0, 0, 0), .6f * s);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);    /* des éclats qui montent */
    for (int i = 0; i < 14; i++) {
        float t = fmodf(TEMPS * .5f + i / 14.f, 1), ang = i * 2.4f + TEMPS * .4f;
        fx(FXM_ETOILE, v3(cosf(ang) * (1.1f - t * .4f), t * 2.2f, sinf(ang) * (1.1f - t * .4f)), vk(.07f * (1 - t)), t * 5, t * 3, v3(1.6f, 1.5f, 1.1f), 1 - t);
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
static void evolutionDessiner2D(void) {
    if (!EVO.n) return;
    Mon *m = &P.equipe[EVO.qui[0]]; char b[160];
    float bh = 130 * ECH, by = ECR_H - bh - 20 * ECH;
    panneau(20 * ECH, by, ECR_L - 40 * ECH, bh);
    if (EVO.arrete) snprintf(b, sizeof b, "%s arrête d'évoluer.", m->surnom);
    else if (EVO.fini) snprintf(b, sizeof b, "Bravo ! Ton Animone évolue en %s !", ESP[m->esp].nom);
    else snprintf(b, sizeof b, "Quoi ? %s évolue !", m->surnom);
    texteBloc(b, 50 * ECH, by + 30 * ECH, ECR_L - 120 * ECH, 28 * ECH, C4(0x2b2236, 1));
    if (!EVO.fini && !EVO.arrete && EVO.t > .8f) texte("B : l'arrêter", ECR_L - 220 * ECH, by + bh - 40 * ECH, 18 * ECH, C4(0x6d6077, 1));
    if ((EVO.fini || EVO.arrete) && EVO.t > .6f) texte("A : continuer", ECR_L - 220 * ECH, by + bh - 40 * ECH, 18 * ECH, C4(0x6d6077, 1));
}
