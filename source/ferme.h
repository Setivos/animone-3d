/* ferme.h — la ferme du Trèfle (idées 1 à 5 de steve, 2026-12-23 : agriculture ; style cosy et chibi). Réglages : ferme_donnees.h.
   - la carte « ferme » (contenu/cartes/ferme.json), au bout du chemin du Ranch des Prés (fermeAcces l'ajoute à la lecture de la carte) :
     la maison (la mienne : ma-maison), le potager (des parcelles comme celles du village : village.h), la grange, le verger, les ruches, l'enclos ;
   - ses objets sont des habitants « ferme » (HB_FERME) : tableau, aides, panier, concours, epouvantail, mangeoire, arbre, ruche ;
   - les aidants (Mon.ranch = 4) : chacun a un rôle d'après son type ; ils travaillent sous nos yeux, et aussi pendant qu'on n'est pas là
     (fermeAbsence, à l'arrivée) ; leurs récoltes attendent dans le panier ;
   - les animaux (poule, mouton…) : achetés à la mangeoire, ils mangent du foin et donnent œufs, laine, lait ; A : ramasser, ou un câlin ;
   - le verger : un jeune arbre pousse, puis donne ses fruits à la bonne saison ; les ruches donnent du miel, plus vite près des fleurs ;
   - graines rares : après un combat contre un sauvage, dans un point brillant ; plantes dorées et géantes : village.h (etapeAvance) ;
   - le concours : une fois par période, le plus beau légume et le plus beau jardin, notés par trois habitants.
   Une seule page de menu, PG_FERME, avec ses modes FP_*. Inclus après apercu3d.h. */
#pragma once

enum { FP_TABLEAU, FP_ANIMAUX, FP_ARBRES, FP_CONCOURS, FP_LEGUME, FP_RESULTAT, FP_VENTE };
#define FE_LIGNES 96
typedef struct { float x, z, angle, pause, saut, content; V3 but; } BeteM;                  /* un animal dans l'enclos */
typedef struct { int res, role, etat, cible; float x, z, angle, t; V3 but; Lecteur l; } AideM;    /* un aidant : etat 0 se promène, 1 va travailler, 2 travaille */
static struct {
    int mode, n; char id[FE_LIGNES][32];             /* la page ouverte et ses lignes */
    int spot, concours, rang, note[4][3]; char nom[4][32]; int tot[4], ngains;      /* le trou d'arbre visé ; le dernier résultat du concours */
    BeteM bete[12]; AideM aide[8]; int naide; float tic;
    struct { V3 p, v; float t; unsigned coul; } ecl[40]; int iecl; Mesh grain;
} FM;

/* ---------------------------------------------------------------- les modèles (admin → Modèles 3D → Décors), lus à la demande et relus à chaque carte */
#define FE_MODELES 96
static struct { char nom[40]; Mesh m; } FMOD[FE_MODELES]; static int NFMOD;
static Mesh *fermeModele(const char *nom) {
    static Mesh vide; for (int i = 0; i < NFMOD; i++) if (!strcmp(FMOD[i].nom, nom)) return &FMOD[i].m;
    if (NFMOD >= FE_MODELES) return &vide;
    snprintf(FMOD[NFMOD].nom, sizeof FMOD[0].nom, "%s", nom); FMOD[NFMOD].m = vide; cJSON *d = decorJSON(nom);
    if (d) { Constr c = {0}; MB = m4id(); meubleFormes(&c, d); if (c.n) FMOD[NFMOD].m = envoyer(&c); }
    return &FMOD[NFMOD++].m;
}
static void fermeModelesOublier(void) { for (int i = 0; i < NFMOD; i++) liberer(&FMOD[i].m); NFMOD = 0; }
static void fermeDessinerM(const char *nom, V3 p, float angle, float e) { Mesh *m = fermeModele(nom); if (m->n) dessinerM(m, m4mul(m4trans(p), m4mul(m4rotY(angle), m4echelle(v3(e, e, e))))); }

/* de petits éclats ronds : terre, gouttes, feuilles, étoiles */
static void fermeEclats(V3 p, unsigned coul, int n) {
    for (int i = 0; i < n; i++) { int k = FM.iecl++ % 40; float a = natAlea() * 2 * PI, v = .5f + natAlea() * .8f;
        FM.ecl[k].p = vadd(p, v3(0, .1f, 0)); FM.ecl[k].v = v3(cosf(a) * v, 1.4f + natAlea() * 1.2f, sinf(a) * v); FM.ecl[k].t = .8f; FM.ecl[k].coul = coul; }
}
static double fermeNow(void) { return (double)time(NULL); }
static int fermeRand(int n) { return n > 0 ? rand() % n : 0; }

/* ---------------------------------------------------------------- le temps qui passe : ruches, animaux, aidants */
/* des fleurs dans le potager : les abeilles travaillent plus vite */
static int fermeFleurs(void) { int n = 0; for (int i = 0; i < P.njardin; i++) if (fermeNum(P.jardin[i].ou) && P.jardin[i].etape >= 2 && (strstr(P.jardin[i].plante, "fleur") || !strcmp(P.jardin[i].plante, "tournesol"))) n++; return n; }
static int beteSorte(const char *id) { fermeCharger(); for (int i = 0; i < FE.nbete; i++) if (!strcmp(FE.bete[i].id, id)) return i; return -1; }
static void fermeTemps(void) {
    fermeCharger(); double now = fermeNow(); if (P.ferme.vu <= 0 || P.ferme.vu > now) { P.ferme.vu = now; return; }
    float h = (float)((now - P.ferme.vu) / 3600); if (h < .002f) return; if (h > 24 * 14) h = 24 * 14;
    P.ferme.vu = now;
    float vr = 1 + (fermeFleurs() ? FE.ruFleurs / 100.f : 0);
    for (int i = 0; i < P.ferme.nruche; i++) P.ferme.ruche[i].acc = fminf(P.ferme.ruche[i].acc + h / FE.ruHeures * vr, (float)FE.ruPlafond);
    if (!P.ferme.nbete) return;
    /* le foin : chacun en mange un par repas ; sans foin, ils broutent l'herbe et donnent moins (personne n'est malheureux) */
    float faim = h / FE.repas * (float)P.ferme.nbete, mange = fminf(faim, P.ferme.foin), part = faim > 0 ? mange / faim : 1; P.ferme.foin -= mange;
    for (int i = 0; i < P.ferme.nbete; i++) { int s = beteSorte(P.ferme.bete[i].sorte); if (s < 0) continue;
        P.ferme.bete[i].acc = fminf(P.ferme.bete[i].acc + h / FE.bete[s].heures * (part + (1 - part) * .35f), 3); }
}
/* pendant l'absence : les aidants arrosent, récoltent (dans le panier) et replantent ; renvoie le nombre de récoltes */
static int fermeAbsence(double depuis) {
    plantesCharger(); fermeCharger(); double now = fermeNow(); int rec = 0; if (depuis <= 0 || depuis > now) return 0;
    if (aideCases(RA_LABOURE)) for (int i = 0; i < C.nparc; i++) if (fermeIci() && parcelleActive(&C.parc[i])) { char ou[48]; parcelleCle(&C.parc[i], ou, sizeof ou); if (aideSuit(RA_LABOURE, ou) && laboureDe(ou) < 0) labourer(ou); }
    for (int k = 0; k < P.njardin; k++) {
        char ou[48]; snprintf(ou, sizeof ou, "%s", P.jardin[k].ou); if (!fermeNum(ou)) continue;
        for (int tour = 0; tour < 300; tour++) {
            int pl = planteDe(P.jardin[k].plante); if (pl < 0) break;
            if (P.jardin[k].etape >= 3) { if (!aideSuit(RA_RECOLTE, ou)) break;
                rec++; int s = !aideSuit(RA_CHAUFFE, ou); if (!jardinReplanter(k, s)) { k--; break; }
                P.jardin[k].arrose = aideSuit(RA_ARROSE, ou); continue; }
            if (P.jardin[k].nuis) { if (!aideCases(RA_CHASSE)) break; P.jardin[k].nuis = 0; }
            if (!P.jardin[k].arrose) { if (!aideSuit(RA_ARROSE, ou)) break; P.jardin[k].arrose = 1; if (P.jardin[k].t < depuis) P.jardin[k].t = depuis; }
            double d = etapeSecondes(&PLANTES[pl], ou); if (now - P.jardin[k].t < d) break;
            double t = P.jardin[k].t + d; etapeAvance(k); P.jardin[k].t = t;
        }
    }
    return rec;
}

/* ---------------------------------------------------------------- les aidants se promènent et travaillent */
static int fermePlaces(void) { fermeCharger(); return FE.places; }
static const char *fermeRoleNom(const Mon *m) { return RA_NOM[aideRole(m)]; }
static int fermeLibre(float x, float z);
static void fermeAidesPlacer(void) {
    FM.naide = 0; if (!fermeIci()) return;
    float cx = 9.5f, cz = 7.5f; for (int i = 0; i < C.npnj; i++) if (C.pnj[i].sorte == HB_FERME && !strcmp(C.pnj[i].role, "aides")) { cx = C.pnj[i].x; cz = C.pnj[i].z; }      /* autour de leur cabane */
    for (int i = 0; i < P.nres && FM.naide < 8 && FM.naide < fermePlaces(); i++) if (P.reserve[i].ranch == 4) {
        AideM *a = &FM.aide[FM.naide]; memset(a, 0, sizeof *a); a->res = i; a->role = aideRole(&P.reserve[i]); a->l = lecteurNeuf();
        a->x = cx + (FM.naide % 4 - 1.5f) * 1.2f; a->z = cz + 1 + (FM.naide / 4); if (!fermeLibre(a->x, a->z)) { a->x = cx; a->z = cz + 1; } a->but = v3(a->x, 0, a->z); a->t = 1 + FM.naide * .7f; FM.naide++; }
}
/* un travail pour ce rôle : la parcelle (son rang dans C.parc), -1 : rien à faire */
static int aideTravail(const AideM *a) {
    int L[MAX_PARC], n = 0;
    for (int i = 0; i < C.nparc; i++) { if (!parcelleActive(&C.parc[i])) continue; char ou[48]; parcelleCle(&C.parc[i], ou, sizeof ou); int k = jardinDe(&C.parc[i]), ok = 0;
        switch (a->role) {
        case RA_ARROSE: ok = k >= 0 && !P.jardin[k].arrose && !P.jardin[k].nuis && P.jardin[k].etape < 3; break;
        case RA_RECOLTE: ok = k >= 0 && P.jardin[k].etape >= 3 && P.jardin[k].q < 2; break;          /* une belle récolte, on la laisse au joueur */
        case RA_LABOURE: ok = k < 0 && laboureDe(ou) < 0; break;
        case RA_CHASSE: ok = k >= 0 && P.jardin[k].nuis; break;
        default: ok = k >= 0 && P.jardin[k].etape < 3; }
        if (ok && (a->role == RA_CHASSE || aideSuit(a->role, ou))) L[n++] = i; }
    if (!n) return -1;
    if (a->role == RA_CHAUFFE || a->role == RA_POUSSE) return fermeRand(3) ? -1 : L[fermeRand(n)];       /* leur présence suffit : ils passent de temps en temps */
    return L[fermeRand(n)];
}
static void aideFaire(AideM *a) {
    Parcelle *q = &C.parc[a->cible]; char ou[48]; parcelleCle(q, ou, sizeof ou); int k = jardinDe(q); V3 p = vadd(parcelleP(q), v3(0, .4f, 0));
    switch (a->role) {
    case RA_ARROSE: if (k >= 0 && P.jardin[k].etape < 3 && !P.jardin[k].nuis) { P.jardin[k].arrose = 1; P.jardin[k].t = fermeNow(); fermeEclats(p, 0x8fc8ff, 8); } break;
    case RA_RECOLTE: if (k >= 0 && P.jardin[k].etape >= 3) { fermeEclats(p, 0xffb8dc, 8); jardinReplanter(k, !aideSuit(RA_CHAUFFE, ou)); k = jardinDe(q); if (k >= 0) { P.jardin[k].arrose = 0; P.jardin[k].t = fermeNow(); } } break;
    case RA_LABOURE: if (k < 0) { labourer(ou); fermeEclats(p, 0x8a5a34, 8); } break;
    case RA_CHASSE: if (k >= 0) { P.jardin[k].nuis = 0; fermeEclats(p, 0xb8d84a, 7); } break;
    case RA_CHAUFFE: fermeEclats(p, 0xffa050, 7); break;
    default: fermeEclats(p, 0x8fe07a, 7);
    }
}
static int fermeLibre(float x, float z) { int cx = (int)floorf(x), cz = (int)floorf(z); return cx > 0 && cz > 0 && cx < C.L - 1 && cz < C.H - 1 && !C.bloque[cz][cx]; }
static void aidesMaj(float dt) {
    for (int i = 0; i < FM.naide; i++) { AideM *a = &FM.aide[i]; if (a->res >= P.nres) continue;
        Modele *mo = &espece(P.reserve[a->res].esp)->modele; float dx = a->but.x - a->x, dz = a->but.z - a->z, d = sqrtf(dx * dx + dz * dz);
        if (a->etat == 2) { lecteurJouer(&a->l, mo, "saut-de-joie"); if ((a->t -= dt) <= 0) { aideFaire(a); a->etat = 0; a->t = 2.5f + hasard() * 3; } }
        else if (d > .06f) { float v = fminf(d, (a->etat ? 1.9f : 1.f) * dt); a->x += dx / d * v; a->z += dz / d * v; a->angle = angleVers(a->angle, atan2f(dx, dz), clampf(dt * 8, 0, 1)); lecteurJouer(&a->l, mo, "marche"); }
        else if (a->etat == 1) { a->etat = 2; a->t = .8f; }
        else { lecteurJouer(&a->l, mo, "attente");
            if ((a->t -= dt) <= 0) { a->cible = aideTravail(a); a->t = 2 + hasard() * 3;
                if (a->cible >= 0) { a->etat = 1; a->but = v3(C.parc[a->cible].x + .5f, 0, C.parc[a->cible].y + .95f); }
                else for (int e = 0; e < 20; e++) { float x = a->x + (hasard() - .5f) * 5, z = a->z + (hasard() - .5f) * 4; if (!fermeLibre(x, z)) continue; a->but = v3(x, 0, z); break; } } }
        lecteurAvancer(&a->l, dt); }
}

/* ---------------------------------------------------------------- les animaux de l'enclos */
static void beteZone(float *x0, float *z0, float *x1, float *z1) {
    *x0 = 15.4f; *z0 = 15.4f; *x1 = 23.6f; *z1 = 17.6f; Enclos *e = fermeIci() ? enclosDe(0) : NULL; if (e) { *x0 = e->x0 + .4f; *z0 = e->y0 + .4f; *x1 = e->x1 + .6f; *z1 = e->y1 + .6f; }
}
static V3 beteBut(void) { float x0, z0, x1, z1; beteZone(&x0, &z0, &x1, &z1); for (int e = 0; e < 20; e++) { float x = x0 + hasard() * (x1 - x0), z = z0 + hasard() * (z1 - z0); if (fermeLibre(x, z)) return v3(x, 0, z); } return v3(x1, 0, z1); }
/* le cri d'un animal (« ferme-<sorte> » de sons3d.json), plus doux et plus d'un côté s'il est loin */
static void beteCri(int i) {
    int v = beteSorte(fermeVue()->bete[i].sorte); if (v < 0) return;
    float dx = FM.bete[i].x - M.x, dz = FM.bete[i].z - M.z, d = sqrtf(dx * dx + dz * dz), c = cosf(M.camAngle), si = sinf(M.camAngle); char n[40]; snprintf(n, sizeof n, "ferme-%s", FE.bete[v].id);
    if (d < 16) bruitPlace(n, 1 - d / 18, d < 1 ? 0 : (dx * c - dz * si) / d * .8f, .92f + natAlea() * .16f);
}
static void beteNaitre(int i) { BeteM *b = &FM.bete[i]; memset(b, 0, sizeof *b); V3 p = beteBut(); b->x = p.x; b->z = p.z; b->but = p; b->angle = hasard() * 2 * PI; b->pause = hasard() * 3; }
static void betesMaj(float dt) {
    { static float t = 5; int n = fermeVue()->nbete; if (n > 0 && !AUTOTEST && (t -= dt) <= 0) { t = 5 + natAlea() * 11; beteCri((int)(natAlea() * n) % n); } }      /* de temps en temps, l'un d'eux donne de la voix */
    for (int i = 0; i < fermeVue()->nbete; i++) { BeteM *b = &FM.bete[i]; if (b->content > 0) b->content -= dt;
        float dx = b->but.x - b->x, dz = b->but.z - b->z, d = sqrtf(dx * dx + dz * dz);
        if (d < .05f) { b->saut = 0; if ((b->pause -= dt) <= 0) { b->pause = 1.5f + hasard() * 5; b->but = beteBut(); } }
        else { float v = fminf(d, .55f * dt); b->x += dx / d * v; b->z += dz / d * v; b->saut += dt * 9; b->angle = angleVers(b->angle, atan2f(dx, dz), clampf(dt * 5, 0, 1)); } }
}
static void beteParler(int i) {
    if (fermeVisite()) {                                /* l'animal d'un voisin : une caresse, rien à ramasser */
        struct FermeP *F = fermeVue(); int v = beteSorte(F->bete[i].sorte); char t[160]; if (v < 0) return;
        FM.bete[i].angle = atan2f(M.x - FM.bete[i].x, M.z - FM.bete[i].z); FM.bete[i].but = v3(FM.bete[i].x, 0, FM.bete[i].z); FM.bete[i].pause = 3; FM.bete[i].content = 1.2f;
        jardinGeste(GST_CALIN); beteCri(i); fermeEclats(v3(FM.bete[i].x, .6f, FM.bete[i].z), 0xff8fb8, 8); snprintf(t, sizeof t, "%s %s est content de ta visite !", FE.bete[v].cri, F->bete[i].nom); infoBreve(t); return; }
    char b[220]; int s = beteSorte(P.ferme.bete[i].sorte); if (s < 0) return; BeteF *f = &FE.bete[s]; int n = (int)P.ferme.bete[i].acc, j = jourDuJeu();
    fermeTemps(); n = (int)P.ferme.bete[i].acc; FM.bete[i].angle = atan2f(M.x - FM.bete[i].x, M.z - FM.bete[i].z); FM.bete[i].but = v3(FM.bete[i].x, 0, FM.bete[i].z); FM.bete[i].pause = 3; FM.bete[i].content = 1.2f; M.nlignes = 0; M.ligne = 0;
    V3 p = v3(FM.bete[i].x, .6f, FM.bete[i].z);
    if (n > 0) {
        n = n * f->quantite; P.ferme.bete[i].acc -= (float)(int)P.ferme.bete[i].acc; sacAjouter(f->donne, n); compter("elevage-recolte", n); missionEvent(MI_RECOLTER, f->donne, n); jardinGeste(GST_RAMASSE); BRUIT("ferme-cueillir", sfx_item()); beteCri(i);
        int e = compIdx("elevage"); compGagner("elevage", e >= 0 ? COMP[e].gain * n : 0); fermeEclats(p, 0xfff3dc, 7); snprintf(b, sizeof b, "%s te donne %d x %s !", P.ferme.bete[i].nom, n, objetNom(f->donne)); infoBreve(b); sauvegarder(); return; }
    if (P.ferme.bete[i].calin != j) { P.ferme.bete[i].calin = j; P.ferme.bete[i].acc = fminf(P.ferme.bete[i].acc + .5f, 3); compter("caliner-animal", 1); jardinGeste(GST_CALIN); BRUIT("ferme-caresser", sfx_heal()); beteCri(i); fermeEclats(p, 0xff8fb8, 8);
        snprintf(b, sizeof b, "%s %s adore les câlins !", f->cri, P.ferme.bete[i].nom); infoBreve(b); sauvegarder(); return; }
    int min = (int)((1 - P.ferme.bete[i].acc) * f->heures * 60) + 1; if (min >= 90) snprintf(b, sizeof b, "%s Encore %d heures pour : %s.", f->cri, (min + 30) / 60, objetNom(f->donne)); else snprintf(b, sizeof b, "%s Encore %d min pour : %s.", f->cri, min, objetNom(f->donne)); infoBreve(b);
}

/* ---------------------------------------------------------------- le verger et les ruches */
static int arbreDe(int id) { for (int i = 0; i < fermeVue()->narbre; i++) if (fermeVue()->arbre[i].id == id) return i; return -1; }
static int arbreSorte(const char *id) { fermeCharger(); for (int i = 0; i < FE.narbre; i++) if (!strcmp(FE.arbre[i].id, id)) return i; return -1; }
static int rucheDe(int id) { for (int i = 0; i < fermeVue()->nruche; i++) if (fermeVue()->ruche[i].id == id) return i; return -1; }
static float vitesseH(float h) { return h * 100 / FE.vitesse; }
/* 0 : il grandit ; 1 : grand, sans fruits ; 2 : des fruits mûrs ; *h : les heures qui restent (-1 : pas la saison) */
static int arbreEtat(int i, float *h) {
    int s = arbreSorte(fermeVue()->arbre[i].arbre); double now = fermeNow(); if (s < 0) { if (h) *h = 0; return 1; }
    double g = fermeVue()->arbre[i].plante + vitesseH(FE.arbre[s].hPousse) * 3600.0; if (now < g) { if (h) *h = (float)((g - now) / 3600); return 0; }
    if (FE.arbre[s].saisons && !(FE.arbre[s].saisons >> saisonIdx() & 1)) { if (h) *h = -1; return 1; }
    double m = (fermeVue()->arbre[i].cueilli > g ? fermeVue()->arbre[i].cueilli : g) + vitesseH(FE.arbre[s].hFruits) * 3600.0; if (fermeVue()->arbre[i].cueilli <= 0) m = g;
    if (now < m) { if (h) *h = (float)((m - now) / 3600); return 1; }
    return 2;
}
static void arbreParler(Habitant *h) {
    char b[220], st[60]; int i = arbreDe(h->id); fermeCharger();
    if (i < 0) { FM.spot = h->id; FM.n = 0; for (int k = 0; k < FE.narbre; k++) if (sacCompte(FE.arbre[k].plant) > 0) snprintf(FM.id[FM.n++], 32, "%s", FE.arbre[k].id);
        if (!FM.n) { dire("Un bel emplacement pour un arbre fruitier."); dire("Léonie, la maraîchère, vend de jeunes arbres à planter ici."); return; }
        FM.mode = FP_ARBRES; pageOuvrir(PG_FERME); return; }
    float hr; int e = arbreEtat(i, &hr), s = arbreSorte(P.ferme.arbre[i].arbre); if (s < 0) { dire("Un joli arbre."); return; } ArbreF *a = &FE.arbre[s];
    if (e == 2) { int n = a->quantite + (fermeRand(3) == 0); sacAjouter(a->fruit, n); P.ferme.arbre[i].cueilli = fermeNow(); compter("cueillir-fruit", n); missionEvent(MI_RECOLTER, a->fruit, n); compGagner("jardinage", -1);
        jardinGeste(GST_RAMASSE); BRUIT("ferme-cueillir", sfx_item()); fermeEclats(v3(h->x, 1.2f, h->z), 0x8fd46a, 9); snprintf(b, sizeof b, "Tu cueilles %d x %s !", n, objetNom(a->fruit)); infoBreve(b); sauvegarder(); return; }
    if (e == 0) snprintf(b, sizeof b, "%s : il grandit. Encore %d heure%s environ.", a->nom, (int)ceilf(hr), hr > 1 ? "s" : "");
    else if (hr < 0) { saisonsTexte(a->saisons, st, sizeof st); snprintf(b, sizeof b, "%s : ses fruits viennent à la saison (%s).", a->nom, st); }
    else snprintf(b, sizeof b, "%s : de nouveaux fruits dans %d heure%s environ.", a->nom, (int)ceilf(hr), hr > 1 ? "s" : "");
    infoBreve(b);
}
static int rucheId;
static int fermePayer(int prix) { char b[120]; if (P.argent < prix) { M.nlignes = 0; M.ligne = 0; snprintf(b, sizeof b, "Il te manque %d pièces.", prix - P.argent); dire(b); return 0; } P.argent -= prix; sfx_achat(); compter("acheter", 1); return 1; }
static void fermeBloquer(void);
static void rucheChoix(int r) { if (r || P.ferme.nruche >= 6 || rucheDe(rucheId) >= 0 || !fermePayer(FE.ruPrix)) return; P.ferme.ruche[P.ferme.nruche].id = rucheId; P.ferme.ruche[P.ferme.nruche++].acc = 0; fermeBloquer(); infoBreve("Une ruche toute neuve ! Les abeilles s'installent déjà."); sauvegarder(); }
static void rucheParler(Habitant *h) {
    char b[220]; int i = rucheDe(h->id); fermeTemps();
    if (i < 0) { rucheId = h->id; char l[2][48]; snprintf(l[0], 48, "Oui (%d pièces)", FE.ruPrix); snprintf(l[1], 48, "Pas maintenant"); const char *c[2] = {l[0], l[1]};
        snprintf(b, sizeof b, "Un coin tranquille et fleuri. Installer une ruche ici ? Elle donne : %s.", objetNom(FE.ruObjet)); vieQuestion(b, c, 2, rucheChoix); return; }
    int n = (int)P.ferme.ruche[i].acc;
    if (n < 1) { float hr = (1 - P.ferme.ruche[i].acc) * FE.ruHeures; snprintf(b, sizeof b, "Bzzz... Encore %d heure%s environ.%s", (int)ceilf(hr), hr > 1 ? "s" : "", fermeFleurs() ? "" : " Des tournesols au potager les aideraient !"); infoBreve(b); return; }
    P.ferme.ruche[i].acc -= (float)n; sacAjouter(FE.ruObjet, n); compter("recolter-miel", n); missionEvent(MI_RECOLTER, FE.ruObjet, n); int e = compIdx("elevage"); compGagner("elevage", e >= 0 ? COMP[e].gain * n : 0);
    jardinGeste(GST_RAMASSE); BRUIT("ferme-ruche", sfx_item()); fermeEclats(v3(h->x, .8f, h->z), 0xffc83a, 8); snprintf(b, sizeof b, "Merci les abeilles ! Tu récoltes %d x %s.", n, objetNom(FE.ruObjet)); infoBreve(b); sauvegarder();
}

/* ---------------------------------------------------------------- les graines rares : après un combat, dans un point brillant */
static const char *graineRare(int explo) { fermeCharger(); if (!FE.actif || (AUTOTEST && !FE.force)) return NULL;
    for (int i = 0; i < FE.nrare; i++) if (rand() % 1000 < (int)((explo ? FE.rare[i].explo : FE.rare[i].combat) * 10)) return FE.rare[i].id;
    return NULL; }
static void fermeGraineCombat(void) { const char *g = graineRare(0); if (!g) return; sacAjouter(g, 1); compter("graine-rare", 1); evMsg("Oh ! Il a laissé une graine rare : %s !", objetNom(g)); }
static void fermeGraineTrouver(void) { const char *g = graineRare(1); char b[160]; if (!g) return; sacAjouter(g, 1); compter("graine-rare", 1); snprintf(b, sizeof b, "Et juste à côté... une graine rare : %s ! À planter au potager.", objetNom(g)); dire(b); }

/* ---------------------------------------------------------------- le concours : trois juges notent sur 10 ; les autres candidats sont tirés de la période */
static int concoursPeriode(void) { fermeCharger(); return (int)(fermeNow() / 86400 / FE.coJours); }
static int concoursReste(void) { return FE.coJours - (int)(fermeNow() / 86400) % FE.coJours; }
static unsigned concoursHasard(unsigned *g) { *g = *g * 1103515245u + 12345u; return *g >> 16 & 0x7fff; }
static int note10(int n) { return n < 1 ? 1 : n > 10 ? 10 : n; }
/* le plus beau jardin : la variété, le soin (tout est arrosé, rien ne grignote), le charme (arbres, ruches, animaux, raretés) */
static void jardinNotes(int *n) {
    int sortes = 0, soin = 0, tot = 0, beau = P.ferme.narbre + P.ferme.nruche + (P.ferme.nbete + 1) / 2 + (P.ferme.epouvantail ? 1 : 0);
    for (int i = 0; i < P.njardin; i++) if (fermeNum(P.jardin[i].ou)) { int neuf = 1; for (int k = 0; k < i; k++) if (fermeNum(P.jardin[k].ou) && !strcmp(P.jardin[k].plante, P.jardin[i].plante)) neuf = 0;
        sortes += neuf; tot++; soin += (P.jardin[i].arrose || P.jardin[i].etape >= 3) && !P.jardin[i].nuis; int pl = planteDe(P.jardin[i].plante); if (P.jardin[i].q > 1 || (pl >= 0 && PLANTES[pl].rare)) beau += 2; }
    n[0] = note10(1 + sortes * 3 / 2); n[1] = tot ? note10(2 + soin * 6 / tot + tot / 6) : 1; n[2] = note10(1 + beau);
}
static int legumeValeur(const char *id) {
    if (!strcmp(id, "legume-dore")) return 9; if (!strcmp(id, "legume-geant")) return 8;
    for (int i = 0; i < NPLANTES; i++) if (!strcmp(PLANTES[i].recolte, id) && PLANTES[i].rare) return 9;
    cJSON *o = objetDe(id); int p = (int)jnum(o, "prix", 20); return note10(3 + p / 25);
}
static void concoursJuger(int jardin, const char *legume) {
    int per = concoursPeriode(), n0[3]; unsigned g = (unsigned)per * 2654435761u + (jardin ? 77u : 11u); plantesCharger();
    if (jardin) jardinNotes(n0); else { int v = legumeValeur(legume); for (int k = 0; k < 3; k++) n0[k] = note10(v + (int)(concoursHasard(&g) % 3) - 1); }
    snprintf(FM.nom[0], 32, "Toi"); for (int k = 0; k < 3; k++) FM.note[0][k] = n0[k];
    for (int i = 1, d = (int)(concoursHasard(&g) % (unsigned)FE.ncand); i < 4; i++) { snprintf(FM.nom[i], 32, "%s", FE.cand[(d + i - 1) % FE.ncand]); int f = 4 + (int)(concoursHasard(&g) % 4); for (int k = 0; k < 3; k++) FM.note[i][k] = note10(f + (int)(concoursHasard(&g) % 3) - 1); }
    for (int i = 0; i < 4; i++) FM.tot[i] = FM.note[i][0] + FM.note[i][1] + FM.note[i][2];
    int rang = 0; for (int i = 1; i < 4; i++) if (FM.tot[i] > FM.tot[0]) rang++;                    /* à égalité, le joueur passe devant */
    for (int i = 0; i < 4; i++) for (int k = i + 1; k < 4; k++) if (FM.tot[k] > FM.tot[i] || (FM.tot[k] == FM.tot[i] && !strcmp(FM.nom[k], "Toi"))) {
        char t[32]; memcpy(t, FM.nom[i], 32); memcpy(FM.nom[i], FM.nom[k], 32); memcpy(FM.nom[k], t, 32); int x = FM.tot[i]; FM.tot[i] = FM.tot[k]; FM.tot[k] = x; for (int q = 0; q < 3; q++) { x = FM.note[i][q]; FM.note[i][q] = FM.note[k][q]; FM.note[k][q] = x; } }
    FM.rang = rang; FM.concours = jardin; if (jardin) P.ferme.concJar = per; else { P.ferme.concLeg = per; sacAjouter(legume, -1); }
    compter(jardin ? "concours-jardin" : "concours-legume", 1); if (!rang) { compter("concours-ferme-gagne", 1); BRUIT("ferme-concours", sfx_succes()); } else sfx_quete();
    if (rang < FE.ngain) { P.argent += FE.gain[rang].argent; if (objetDe(FE.gain[rang].objet) && FE.gain[rang].n > 0) sacAjouter(FE.gain[rang].objet, FE.gain[rang].n); } else P.argent += FE.coParti;
    joueurMaillage(); persoGeste(&JOUEUR, rang == 0 ? GE_VICTOIRE : GE_APPLAUDIR, 0);
    FM.mode = FP_RESULTAT; pageOuvrir(PG_FERME); sauvegarder();
}

/* ---------------------------------------------------------------- A sur un objet de la ferme */
static void fermeAgrandir(void) {
    int prix = fermeChampsPrix(); char b[160]; if (!prix) { snprintf(MN.msg, sizeof MN.msg, "Ton potager est déjà au plus grand !"); MN.msgT = 2; return; }
    if (P.argent < prix) { snprintf(MN.msg, sizeof MN.msg, "Il te manque %d pièces.", prix - P.argent); MN.msgT = 2; return; }
    int avant = fermeChamps(); P.argent -= prix; sfx_achat(); P.ferme.champs = avant + FE.lot > FE.max ? FE.max : avant + FE.lot; compter("agrandir-potager", 1); sauvegarder();
    snprintf(b, sizeof b, "%d parcelles de plus : %d en tout !", fermeChamps() - avant, fermeChamps()); snprintf(MN.msg, sizeof MN.msg, "%s", b); MN.msgT = 2.5f;
}
static void epouChoix(int r) { if (r || P.ferme.epouvantail || !fermePayer(FE.epouPrix)) return; P.ferme.epouvantail = 1; fermeBloquer(); infoBreve("L'épouvantail est installé. Il a une bonne tête, non ?"); sauvegarder(); }
static int vendable(const char *id) {      /* ce que Léonie achète : ce qui vient de la ferme */
    cJSON *o = objetDe(id); if (!o || jnum(o, "prix", 0) <= 0) return 0; if (!strcmp(id, "legume-dore") || !strcmp(id, "legume-geant") || !strcmp(id, FE.ruObjet)) return 1;
    for (int i = 0; i < NPLANTES; i++) if (!strcmp(PLANTES[i].recolte, id)) return 1;
    for (int i = 0; i < FE.narbre; i++) if (!strcmp(FE.arbre[i].fruit, id)) return 1;
    for (int i = 0; i < FE.nbete; i++) if (!strcmp(FE.bete[i].donne, id)) return 1;
    return 0;
}
static int ventePrix(const char *id) { int p = (int)(jnum(objetDe(id), "prix", 0) * FE.vente / 100); return p < 1 ? 1 : p; }
static void fermePreparer(int mode) {
    fermeCharger(); plantesCharger(); FM.mode = mode; FM.n = 0;
    if (mode == FP_TABLEAU) { FM.id[FM.n++][0] = 0; for (int tour = 0; tour < 2; tour++) for (int i = 0; i < NPLANTES && FM.n < FE_LIGNES; i++) if (planteDeSaison(&PLANTES[i]) == !tour) snprintf(FM.id[FM.n++], 32, "%s", PLANTES[i].id); }     /* d'abord celles de la saison */
    else if (mode == FP_ARBRES) { for (int i = 0; i < FE.narbre && FM.n < FE_LIGNES; i++) if (sacCompte(FE.arbre[i].plant)) snprintf(FM.id[FM.n++], 32, "%s", FE.arbre[i].id); }
    else if (mode == FP_LEGUME || mode == FP_VENTE) { for (int i = 0; i < P.nsac && FM.n < FE_LIGNES; i++) if (P.sac[i].n > 0 && vendable(P.sac[i].id)) snprintf(FM.id[FM.n++], 32, "%s", P.sac[i].id); }
}
static void fermeOuvrir(int mode) { fermePreparer(mode); pageOuvrir(PG_FERME); }
static Habitant *fermeH;
static void marchandeChoix(int r) {
    if (r == 0 && fermeH) boutiqueOuvrir(fermeH);
    else if (r == 1) { fermePreparer(FP_VENTE); if (!FM.n) { M.nlignes = 0; M.ligne = 0; dire("Léonie : Tu n'as rien à me vendre pour l'instant. Reviens après ta récolte !"); return; } pageOuvrir(PG_FERME); }
    else if (r == 2) fermeOuvrir(FP_ANIMAUX);
}
static void fermeMarchande(Habitant *h) {
    static const char *L[4] = {"Acheter graines et arbres", "Vendre ma récolte", "Adopter un animal", "Au revoir"}; char b[300];
    fermeH = h; snprintf(b, sizeof b, "%s : %s Que veux-tu faire ?", h->nom, h->ntexte ? h->texte[jourDuJeu() % h->ntexte] : "Bonjour !"); vieQuestion(b, L, 4, marchandeChoix);
}
static void fermeAidesOuvrir(void) {
    RVAL = 4; ranchOuvrir(); int n[RA_N] = {0}; for (int i = 0; i < P.nres; i++) if (P.reserve[i].ranch == 4) n[aideRole(&P.reserve[i])]++;
    int tot = 0; for (int r = 0; r < RA_N; r++) tot += n[r];
    snprintf(MN.msg, sizeof MN.msg, tot ? "Chaque aidant s'occupe de %d parcelles." : "Choisis des Animones de la réserve : leur type dit ce qu'ils savent faire. (%d parcelles chacun)", FE.cases); MN.msgT = 4;
}
/* en visite : on regarde sans rien prendre */
static void fermeVisiteParler(Habitant *h) {
    char b[200]; const char *nom = VQ.visiteNom; int arb = !strcmp(h->role, "arbre"), i = arb ? arbreDe(h->id) : -1, s = i >= 0 ? arbreSorte(fermeVue()->arbre[i].arbre) : -1;
    if (s >= 0) snprintf(b, sizeof b, arbreEtat(i, NULL) == 2 ? "%s de %s : ses fruits sont mûrs, quelle belle récolte en vue !" : "%s de %s pousse tranquillement.", FE.arbre[s].nom, nom);
    else if (arb) snprintf(b, sizeof b, "Un emplacement pour un arbre : %s y plantera peut-être quelque chose.", nom);
    else if (!strcmp(h->role, "ruche")) snprintf(b, sizeof b, rucheDe(h->id) >= 0 ? "Bzzz... Les abeilles de %s sont bien occupées." : "Un coin fleuri. %s pourrait y installer une ruche !", nom);
    else snprintf(b, sizeof b, "%s : c'est la ferme de %s, on regarde sans toucher. Mais tu peux arroser ses plantes qui ont soif !", h->nom, nom);
    dire(b);
}
static void fermeParler(Habitant *h) {
    char b[300]; fermeCharger(); plantesCharger(); if (fermeVisite()) { fermeVisiteParler(h); return; }
    fermeTemps();
    if (!strcmp(h->role, "arbre")) { arbreParler(h); return; }
    if (!strcmp(h->role, "ruche")) { rucheParler(h); return; }
    if (!strcmp(h->role, "tableau")) { fermeOuvrir(FP_TABLEAU); return; }
    if (!strcmp(h->role, "mangeoire")) { fermeOuvrir(FP_ANIMAUX); return; }
    if (!strcmp(h->role, "concours")) { fermeOuvrir(FP_CONCOURS); return; }
    if (!strcmp(h->role, "aides")) { fermeAidesOuvrir(); return; }
    if (!strcmp(h->role, "panier")) {
        if (!P.npanier) { dire("Le panier de récolte est vide."); dire("Un Animone Douceur, dans la cabane des aidants, y rangera ce qui est mûr."); return; }
        char l[240]; panierRamasser(l, sizeof l); jardinGeste(GST_RAMASSE); BRUIT("ferme-recolter", sfx_item()); snprintf(b, sizeof b, "Tes aidants ont récolté : %s !", l); dire(b); sauvegarder(); return; }
    if (!strcmp(h->role, "epouvantail")) {
        if (P.ferme.epouvantail) { dire("L'épouvantail sourit au vent. Les chenilles n'osent presque plus venir."); return; }
        char l[48]; snprintf(l, sizeof l, "Oui (%d pièces)", FE.epouPrix); const char *c[2] = {l, "Pas maintenant"}; vieQuestion("Il manque un épouvantail ici : les chenilles viendraient bien moins souvent au potager. En installer un ?", c, 2, epouChoix); return; }
    dire("Un bel objet de la ferme.");
}
static int fermeInteragir(void) {
    if (!fermeIci()) return 0;
    float fx = sinf(M.angle), fz = cosf(M.angle); int best = -1; float bd = 2;
    for (int i = 0; i < fermeVue()->nbete; i++) { float dx = FM.bete[i].x - M.x, dz = FM.bete[i].z - M.z, d = sqrtf(dx * dx + dz * dz); if (d < 1.6f && d < bd && (dx * fx + dz * fz) / (d + 1e-4f) > .2f) { bd = d; best = i; } }
    if (best >= 0) { beteParler(best); return 1; }
    for (int i = 0; i < FM.naide; i++) { AideM *a = &FM.aide[i]; float dx = a->x - M.x, dz = a->z - M.z, d = sqrtf(dx * dx + dz * dz); if (d > 1.3f || (dx * fx + dz * fz) / (d + 1e-4f) < .3f || a->res >= P.nres) continue;
        Mon *m = &P.reserve[a->res]; char b[200]; snprintf(b, sizeof b, "%s %s. Il a l'air fier de lui !", m->surnom, RA_NOM[a->role]); infoBreve(b); fermeEclats(v3(a->x, .9f, a->z), 0xff8fb8, 6); BRUIT("ferme-caresser", sfx_heal()); return 1; }
    return 0;
}

/* ---------------------------------------------------------------- la carte : le chemin depuis le ranch, les objets qui bloquent, l'arrivée */
static void fermeCaseSol(cJSON *j, int x, int y, char c) {
    cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y), *h = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "hauteurs"), y), *dec = cJSON_GetObjectItem(j, "decor");
    if (c && cJSON_IsString(l) && (int)strlen(l->valuestring) > x) l->valuestring[x] = c;
    if (c && cJSON_IsString(h) && (int)strlen(h->valuestring) > x) h->valuestring[x] = '1';
    for (int k = cJSON_GetArraySize(dec) - 1; k >= 0; k--) { cJSON *o = cJSON_GetArrayItem(dec, k); if ((int)jnum(o, "x", -1) == x && (int)jnum(o, "y", -1) == y) cJSON_DeleteItemFromArray(dec, k); }
}
static void fermeAcces(const char *id, cJSON *j) {
    if (!strcmp(id, FERME) && AUTOTEST == 0) FE.lu = 0;                 /* les réglages changés sur le NAS se voient en revenant à la ferme */
    fermeCharger(); if (!FE.actif) return;
    cJSON *J = lireJSON("ferme3d.json"), *a = cJSON_GetObjectItem(J, "acces"), *o; int ax = (int)jnum(a, "x", -1), ay = (int)jnum(a, "y", -1);
    if (!a || strcmp(jstr(a, "carte", ""), id) || ax < 0 || ay < 0) { cJSON_Delete(J); return; }
    cJSON *pass = cJSON_GetObjectItem(j, "passages"), *hab = cJSON_GetObjectItem(j, "habitants"); int L = (int)jnum(j, "largeur", 0), HH = (int)jnum(j, "hauteur", 0);
    cJSON_ArrayForEach(o, pass) if (!strcmp(jstr(o, "carte", ""), FERME)) { cJSON_Delete(J); return; }        /* déjà un passage mis dans l'atelier */
    if (!pass) pass = cJSON_AddArrayToObject(j, "passages"); if (!hab) hab = cJSON_AddArrayToObject(j, "habitants");
    int dx = ax <= 0 ? 1 : ax >= L - 1 ? -1 : 0, dy = dx ? 0 : ay <= 0 ? 1 : -1;
    for (int k = 0, x = ax, y = ay; k < 8 && x >= 0 && y >= 0 && x < L && y < HH; k++, x += dx, y += dy) {      /* un chemin, du bord jusqu'au chemin de la carte */
        cJSON *l = cJSON_GetArrayItem(cJSON_GetObjectItem(j, "sol"), y); if (!cJSON_IsString(l) || (int)strlen(l->valuestring) <= x || (k && l->valuestring[x] == '=')) break; fermeCaseSol(j, x, y, '='); }
    o = cJSON_CreateObject(); cJSON_AddNumberToObject(o, "x", ax); cJSON_AddNumberToObject(o, "y", ay); cJSON_AddStringToObject(o, "carte", FERME); cJSON_AddNumberToObject(o, "vx", jnum(a, "arriveeX", 13)); cJSON_AddNumberToObject(o, "vy", jnum(a, "arriveeY", 1)); cJSON_AddItemToArray(pass, o);
    int px = ax + dx * 2 + (dx ? 0 : -1), py = ay + dy * 2 + (dx ? -1 : 0); fermeCaseSol(j, px, py, 0);
    o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "nom", "Panneau"); cJSON_AddNumberToObject(o, "x", px); cJSON_AddNumberToObject(o, "y", py); cJSON_AddTrueToObject(o, "panneau"); cJSON_AddNumberToObject(o, "id", 97001);
    cJSON *t = cJSON_AddArrayToObject(o, "texte"); cJSON_AddItemToArray(t, cJSON_CreateString("Ton domaine, par ici !")); cJSON_AddItemToArray(t, cJSON_CreateString("Ta maison, ton potager, ton verger et tes deux enclos.")); cJSON_AddItemToArray(hab, o);
    cJSON_Delete(J);
}
static void fermeBloquer(void) {
    if (!fermeIci()) return;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_FERME) continue; int x = (int)h->x, z = (int)h->z; if (x < 0 || z < 0 || x >= C.L || z >= C.H) continue;
        int plein = !strcmp(h->role, "arbre") ? arbreDe(h->id) >= 0 : !strcmp(h->role, "ruche") ? rucheDe(h->id) >= 0 : !strcmp(h->role, "epouvantail") ? fermeVue()->epouvantail : 1;
        if (plein) { C.bloque[z][x] = 1; C.haut[z][x] = 10; } }
}
static void fermeCarte(void) {
    fermeModelesOublier(); FM.naide = 0; memset(FM.ecl, 0, sizeof FM.ecl); if (!fermeIci()) return;
    P.ferme.maison = 0;
    if (fermeVisite()) { fermeBloquer(); for (int i = 0; i < fermeVue()->nbete; i++) beteNaitre(i); return; }      /* chez un voisin : rien de ma ferme ne bouge */
    fermeBloquer(); double depuis = P.ferme.vu; int r = fermeAbsence(depuis); fermeTemps(); fermeAidesPlacer(); for (int i = 0; i < P.ferme.nbete; i++) beteNaitre(i);
    if (r) { infoBreve("Tes aidants ont travaillé : le panier de récolte t'attend !"); M.infoT = 4; }
}
static void fermeMaj(float dt) {
    for (int i = 0; i < 40; i++) if (FM.ecl[i].t > 0) { FM.ecl[i].t -= dt; FM.ecl[i].v.y -= 5 * dt; FM.ecl[i].p = vadd(FM.ecl[i].p, vmul(FM.ecl[i].v, dt)); }
    if (!fermeIci()) return;
    if (!fermeVisite() && (FM.tic += dt) > 10) { FM.tic = 0; fermeTemps(); }
    if (M.nlignes || MN.page || V.choix) return;
    betesMaj(dt); aidesMaj(dt);
}

/* ---------------------------------------------------------------- le dessin */
static void fermeDessinerObjet(Habitant *h, V3 p) {
    if (vlen(vsub(p, CAM)) > 45 || !boiteVisible(vadd(p, v3(-.9f, 0, -.9f)), vadd(p, v3(.9f, 2.2f, .9f)))) return;
    float a = h->tourne ? h->angle : 0, k = sinf(TEMPS * 1.4f + h->id) * .012f; if (h->tourne) a = 0;         /* (tourné : histoireDessiner3D s'en charge) */
    if (!strcmp(h->role, "arbre")) {
        int i = arbreDe(h->id); if (i < 0) { fermeDessinerM("verger-trou", p, 0, 1); return; }
        int e = arbreEtat(i, NULL), s = arbreSorte(fermeVue()->arbre[i].arbre); if (e == 0 || s < 0) { fermeDessinerM("verger-jeune", p, h->id * .7f, 1); return; }
        M4 m = m4mul(m4trans(p), m4mul(m4rotY(h->id * 1.1f), m4rotZ(k))); dessinerM(fermeModele(FE.arbre[s].modele), m); if (e == 2) dessinerM(fermeModele(FE.arbre[s].fruits), m); return; }
    if (!strcmp(h->role, "ruche")) {
        int i = rucheDe(h->id); if (i < 0) { dessinerM(&VQ.friche, m4trans(p)); return; }
        fermeDessinerM("ferme-ruche", p, 0, 1); if (nuitFacteur() < .5f && saisonIdx()) for (int b = 0; b < 3; b++) { float t = TEMPS * (1.1f + b * .23f) + b * 2.1f + h->id, r = .42f + .1f * sinf(t * .7f); fermeDessinerM("ferme-abeille", vadd(p, v3(sinf(t) * r, .62f + .14f * sinf(t * 2.3f), cosf(t) * r)), t + PI / 2, 1); }
        if (fermeVue()->ruche[i].acc >= 1) dessiner(&FM.grain, m4mul(m4trans(vadd(p, v3(0, .95f + .05f * sinf(TEMPS * 3), 0))), m4echelle(v3(.09f, .11f, .09f))), 1.5f, 1.05f, .3f, 1);
        return; }
    if (!strcmp(h->role, "epouvantail")) { if (fermeVue()->epouvantail) { M4 m = m4mul(m4trans(p), m4mul(m4rotY(sinf(TEMPS * .6f) * .1f), m4rotZ(k * 3))); dessinerM(fermeModele("ferme-epouvantail"), m); } else fermeDessinerM("verger-trou", p, 0, .5f); return; }
    if (!strcmp(h->role, "panier")) { fermeDessinerM("ferme-panier", p, a, 1); if (P.npanier && !fermeVisite()) fermeDessinerM("ferme-panier-plein", p, a, 1 + .04f * sinf(TEMPS * 4)); return; }
    if (!strcmp(h->role, "mangeoire")) { fermeDessinerM("ferme-mangeoire", p, a, 1); if (fermeVue()->foin >= .5f) fermeDessinerM("ferme-foin", p, a, 1); return; }
    fermeDessinerM(!strcmp(h->role, "aides") ? "ferme-niche" : !strcmp(h->role, "concours") ? "ferme-concours" : "ferme-tableau", p, a, 1);
}
static void fermeDessiner3D(void) {
    if (!FM.grain.n) { Constr c = {0}; cSphere(&c, m4id(), couleurHex("#ffffff"), .3f, 6, 4); FM.grain = envoyer(&c); }
    for (int i = 0; i < 40; i++) if (FM.ecl[i].t > 0) { unsigned u = FM.ecl[i].coul; float t = .05f * clampf(FM.ecl[i].t * 2, 0, 1);
        dessiner(&FM.grain, m4mul(m4trans(FM.ecl[i].p), m4echelle(v3(t, t, t))), (u >> 16 & 255) / 255.f, (u >> 8 & 255) / 255.f, (u & 255) / 255.f, 1); }
    if (!fermeIci()) return;
    for (int i = 0; i < fermeVue()->nbete; i++) { BeteM *b = &FM.bete[i]; int s = beteSorte(fermeVue()->bete[i].sorte); if (s < 0) continue; char nm[40]; snprintf(nm, sizeof nm, "animal-%s", FE.bete[s].id);
        V3 p = v3(b->x, hauteurSol(b->x, b->z), b->z); if (!boiteVisible(vadd(p, v3(-.5f, 0, -.5f)), vadd(p, v3(.5f, 1.2f, .5f)))) continue;
        float saut = b->content > 0 ? fabsf(sinf(b->content * 8)) * .16f : fabsf(sinf(b->saut)) * .045f, r = 1 + .02f * sinf(TEMPS * 2.2f + i), e = FE.bete[s].taille;
        dessinerM(fermeModele(nm), m4mul(m4trans(vadd(p, v3(0, saut, 0))), m4mul(m4rotY(b->angle), m4mul(m4rotZ(sinf(b->saut) * .05f), m4echelle(v3(e, e * r, e)))))); dessinerOmbre(p, .26f * e);
        if (fermeVue()->bete[i].acc >= 1) dessiner(&FM.grain, m4mul(m4trans(vadd(p, v3(0, (s ? 1.f : .72f) * e + .05f * sinf(TEMPS * 3 + i), 0))), m4echelle(v3(.08f, .1f, .08f))), 1.4f, 1.2f, .8f, 1); }
    for (int i = 0; i < FM.naide; i++) { AideM *a = &FM.aide[i]; if (a->res >= P.nres) continue; Mon *m = &P.reserve[a->res]; Espece *e = espece(m->esp); V3 p = v3(a->x, hauteurSol(a->x, a->z), a->z); float k = .62f * e->echelle;
        if (!boiteVisible(vadd(p, v3(-.6f, 0, -.6f)), vadd(p, v3(.6f, 1.2f, .6f)))) continue;
        dessinerMon(m, e, m4mul(m4trans(p), m4mul(m4rotY(a->angle), m4echelle(v3(k, k, k)))), &a->l, lodPourDistance(vlen(vsub(p, CAM))), 1, 1, 1, 1); dessinerOmbre(p, .3f); }
}
static void fermeDessiner2D(void) {
    if (!fermeIci() || M.nlignes || MN.page || V.choix || V.calin || parcelleCible() >= 0) return;
    float fx = sinf(M.angle), fz = cosf(M.angle), x, y; char b[96];
    for (int i = 0; i < fermeVue()->nbete; i++) { float dx = FM.bete[i].x - M.x, dz = FM.bete[i].z - M.z, d = sqrtf(dx * dx + dz * dz); if (d > 1.6f || (dx * fx + dz * fz) / (d + 1e-4f) < .2f) continue; int s = beteSorte(fermeVue()->bete[i].sorte); if (s < 0) continue;
        if (fermeVue()->bete[i].acc >= 1) snprintf(b, sizeof b, "%s : %s !", fermeVue()->bete[i].nom, objetNom(FE.bete[s].donne)); else snprintf(b, sizeof b, "%s", fermeVue()->bete[i].nom);
        if (versEcran(v3(FM.bete[i].x, 1.15f, FM.bete[i].z), &x, &y)) bulleTexte(x, y, b, 0xfff3dc, 0x5a3a1c); return; }
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_FERME) continue; float dx = h->x - M.x, dz = h->z - M.z, d = sqrtf(dx * dx + dz * dz); if (d > 1.5f || (dx * fx + dz * fz) / (d + 1e-4f) < .5f) continue;
        int arb = !strcmp(h->role, "arbre"), ru = !strcmp(h->role, "ruche"), k = arb ? arbreDe(h->id) : ru ? rucheDe(h->id) : -1;
        if (fermeVisite()) snprintf(b, sizeof b, "%s", h->nom); else if (arb && k < 0) snprintf(b, sizeof b, "Planter un arbre"); else if (arb) { int s = arbreSorte(fermeVue()->arbre[k].arbre); snprintf(b, sizeof b, "%s%s", arbreEtat(k, NULL) == 2 ? "Cueillir : " : "", s >= 0 ? FE.arbre[s].nom : "Arbre"); }
        else if (ru) snprintf(b, sizeof b, k < 0 ? "Installer une ruche" : fermeVue()->ruche[k].acc >= 1 ? "Récolter le miel" : "Ruche"); else snprintf(b, sizeof b, "%s", h->nom);
        if (versEcran(v3(h->x, arb && k >= 0 ? 1.9f : 1.25f, h->z), &x, &y)) bulleTexte(x, y, b, 0xeaf6d8, 0x2b4a1c); return; }
}

/* ---------------------------------------------------------------- la page PG_FERME */
static int fermeLignes(void) { return FM.mode == FP_ANIMAUX ? FE.nbete + 1 : FM.mode == FP_CONCOURS ? 2 : FM.mode == FP_RESULTAT ? 1 : FM.n; }
/* le nom du bouton A sur la ligne choisie (tactile.h) ; NULL : rien à faire */
static const char *fermeBouton(void) {
    int s = MN.sel; switch (FM.mode) {
    case FP_TABLEAU: return s == 0 && fermeChampsPrix() ? "Agrandir le potager" : NULL;
    case FP_ANIMAUX: return s == 0 ? "Remplir de foin" : "Adopter";
    case FP_ARBRES: return "Planter"; case FP_LEGUME: return "Présenter"; case FP_VENTE: return "Vendre"; case FP_RESULTAT: return "Bravo !";
    default: return (s ? P.ferme.concJar : P.ferme.concLeg) == concoursPeriode() ? NULL : "Participer"; }
}
static void fermePageMaj(int retour) {
    int s = MN.sel;
    if (retour) { if (FM.mode == FP_LEGUME) { fermeOuvrir(FP_CONCOURS); return; } MN.page = PG_AUCUNE; return; }
    if (FM.mode == FP_VENTE && IN.y && s < FM.n) { int n = sacCompte(FM.id[s]), g = n * ventePrix(FM.id[s]); P.argent += g; sacAjouter(FM.id[s], -n); BRUIT("ferme-vendre", sfx_achat()); compter("vendre-recolte", n); snprintf(MN.msg, sizeof MN.msg, "Vendu : %d x %s, %d pièces.", n, objetNom(FM.id[s]), g); MN.msgT = 2; fermePreparer(FP_VENTE); if (MN.sel >= FM.n) MN.sel = FM.n ? FM.n - 1 : 0; sauvegarder(); return; }
    if (!IN.a) return;
    MN.msgT = 2;
    switch (FM.mode) {
    case FP_TABLEAU: if (s == 0) fermeAgrandir(); else MN.msgT = 0; return;
    case FP_ANIMAUX:
        if (s == 0) { int n = sacCompte(FE.foin); if (n > 10) n = 10; if (!n) { snprintf(MN.msg, sizeof MN.msg, "Il te faut du foin : Léonie en vend, et le blé en donne."); return; }
            if (P.ferme.foin > 49) { snprintf(MN.msg, sizeof MN.msg, "La mangeoire déborde déjà !"); return; }
            sacAjouter(FE.foin, -n); P.ferme.foin += (float)n; compter("nourrir-animaux", n); BRUIT("ferme-nourrir", sfx_grass()); snprintf(MN.msg, sizeof MN.msg, "Miam ! %d foin%s dans la mangeoire.", n, n > 1 ? "s" : ""); sauvegarder(); return; }
        { BeteF *f = &FE.bete[s - 1]; if (P.ferme.nbete >= FE.elPlaces) { snprintf(MN.msg, sizeof MN.msg, "L'enclos est plein : %d animaux au maximum.", FE.elPlaces); return; }
          if (P.argent < f->prix) { snprintf(MN.msg, sizeof MN.msg, "Il te manque %d pièces.", f->prix - P.argent); return; }
          P.argent -= f->prix; sfx_achat(); fermeTemps(); int k = P.ferme.nbete++, deja = 0; memset(&P.ferme.bete[k], 0, sizeof P.ferme.bete[k]); for (int i = 0; i < k; i++) if (!strcmp(P.ferme.bete[i].sorte, f->id)) deja++;
          snprintf(P.ferme.bete[k].sorte, sizeof P.ferme.bete[k].sorte, "%s", f->id); snprintf(P.ferme.bete[k].nom, sizeof P.ferme.bete[k].nom, "%s", f->nnoms ? f->noms[deja % f->nnoms] : f->nom);
          if (fermeIci()) beteNaitre(k); compter("adopter-animal", 1); snprintf(MN.msg, sizeof MN.msg, "%s rejoint ton enclos ! %s", P.ferme.bete[k].nom, f->cri); sauvegarder(); return; }
    case FP_ARBRES: {
        int a = s < FM.n ? arbreSorte(FM.id[s]) : -1; char b[160]; MN.msgT = 0; if (a < 0 || P.ferme.narbre >= 16 || arbreDe(FM.spot) >= 0 || sacCompte(FE.arbre[a].plant) <= 0) return;
        int k = P.ferme.narbre++; memset(&P.ferme.arbre[k], 0, sizeof P.ferme.arbre[k]); P.ferme.arbre[k].id = FM.spot; snprintf(P.ferme.arbre[k].arbre, 24, "%s", FE.arbre[a].id); P.ferme.arbre[k].plante = fermeNow(); sacAjouter(FE.arbre[a].plant, -1);
        compter("planter-arbre", 1); MN.page = PG_AUCUNE; fermeBloquer(); jardinGeste(GST_RAMASSE); BRUIT("ferme-planter", sfx_grass()); fermeEclats(v3(M.x + sinf(M.angle), hauteurSol(M.x, M.z), M.z + cosf(M.angle)), 0x8a5a34, 8);
        snprintf(b, sizeof b, "%s planté ! Il sera grand dans %d heures.", FE.arbre[a].nom, (int)ceilf(vitesseH(FE.arbre[a].hPousse))); infoBreve(b); sauvegarder(); return; }
    case FP_CONCOURS:
        if ((s ? P.ferme.concJar : P.ferme.concLeg) == concoursPeriode()) { snprintf(MN.msg, sizeof MN.msg, "Tu as déjà participé. Le prochain concours : dans %d jour%s.", concoursReste(), concoursReste() > 1 ? "s" : ""); return; }
        if (s) { int n = 0; for (int i = 0; i < P.njardin; i++) n += fermeNum(P.jardin[i].ou) > 0; if (n < 3) { snprintf(MN.msg, sizeof MN.msg, "Plante au moins 3 parcelles avant de faire venir le jury."); return; } MN.msgT = 0; concoursJuger(1, NULL); return; }
        fermePreparer(FP_LEGUME); if (!FM.n) { snprintf(MN.msg, sizeof MN.msg, "Il te faut une récolte à présenter au jury."); fermePreparer(FP_CONCOURS); return; } MN.msgT = 0; pageOuvrir(PG_FERME); return;
    case FP_LEGUME: MN.msgT = 0; if (s < FM.n && sacCompte(FM.id[s]) > 0) { char id[32]; snprintf(id, sizeof id, "%s", FM.id[s]); concoursJuger(0, id); } return;
    case FP_VENTE: if (s < FM.n && sacCompte(FM.id[s]) > 0) { int g = ventePrix(FM.id[s]); P.argent += g; BRUIT("ferme-vendre", sfx_achat()); snprintf(MN.msg, sizeof MN.msg, "Vendu : 1 x %s, %d pièces.", objetNom(FM.id[s]), g); sacAjouter(FM.id[s], -1); compter("vendre-recolte", 1);
        if (sacCompte(FM.id[s]) <= 0) { fermePreparer(FP_VENTE); if (MN.sel >= FM.n) MN.sel = FM.n ? FM.n - 1 : 0; } sauvegarder(); } else MN.msgT = 0; return;
    default: MN.msgT = 0; MN.page = PG_AUCUNE;
    }
}
/* un modèle qui tourne dans le haut du panneau de droite ; renvoie le bas de l'image (toile) */
static float fermeApercu(const char *m1, const char *m2, float haut) {
    e2Toile(); float x = PAN_X + 16, y = PAN_Y + 14, w = W - PAN_X - 72, h = 250; float r = 1.7f * haut + .75f;
    if (apercuDebut(x, y, w, h, v3(0, haut * .5f + r * .32f, r), v3(0, haut * .46f, 0))) { float a = .4f + TEMPS * .5f; if (m1) fermeDessinerM(m1, v3(0, 0, 0), a, 1); if (m2) fermeDessinerM(m2, v3(0, 0, 0), a, 1); apercuFin(); }
    e2Toile(); return y + h + 8;
}
/* le modèle d'une récolte : sa plante, son arbre, son animal */
static const char *recolteModele(const char *id, char *b, size_t n) {
    for (int i = 0; i < NPLANTES; i++) if (!strcmp(PLANTES[i].recolte, id)) { snprintf(b, n, "culture-%s", PLANTES[i].id); return b; }
    for (int i = 0; i < FE.narbre; i++) if (!strcmp(FE.arbre[i].fruit, id)) { snprintf(b, n, "%s", FE.arbre[i].fruits); return b; }
    for (int i = 0; i < FE.nbete; i++) if (!strcmp(FE.bete[i].donne, id)) { snprintf(b, n, "animal-%s", FE.bete[i].id); return b; }
    if (!strcmp(id, FE.ruObjet)) return "ferme-ruche"; if (!strcmp(id, "legume-geant")) return "culture-citrouille"; if (!strcmp(id, "legume-dore")) return "culture-ble-dore"; return "ferme-panier";
}
static void fermePageDessiner(void) {
    static const char *TITRE[] = {"Tableau de la ferme", "Les animaux de la ferme", "Quel arbre planter ?", "Le concours de la ferme", "Quel légume présenter ?", "Le jury a parlé !", "Vendre ma récolte"};
    char b[400], m[48], st[60]; int s = MN.sel, n = fermeLignes(); fermeCharger(); plantesCharger(); if (FM.mode == FP_RESULTAT) cadrePlein = 1; cadre(TITRE[FM.mode]);
    float px = PAN_X + 28, pw = W - PAN_X - 40 - 56, ty;
    if (FM.mode == FP_RESULTAT) {
        e2Toile(); snprintf(b, sizeof b, FM.concours ? "Le plus beau jardin" : "Le plus beau légume"); text(b, W / 2.f, 108, 28, INK, 1, 0, INK);
        float x0 = 190, w = W - 380; static const char *CR[2][3] = {{"Goût", "Beauté", "Parfum"}, {"Variété", "Soin", "Charme"}};
        for (int k = 0; k < 3; k++) { text(FE.jury[k], x0 + w - 440 + k * 130, 152, 17, DOUX, 1, 0, INK); text(CR[FM.concours][k], x0 + w - 440 + k * 130, 174, 15, DOUX2, 1, 0, INK); }
        for (int i = 0; i < 4; i++) { float y = 196 + i * 78; int moi = !strcmp(FM.nom[i], "Toi"); carteListe(x0, y, w, 70, 18, moi, moi ? CLAIR : CREAM); snprintf(b, sizeof b, "%d. %s", i + 1, FM.nom[i]); text(b, x0 + 28, y + 35, 25, INK, 0, 0, INK);
            for (int k = 0; k < 3; k++) { snprintf(b, sizeof b, "%d", FM.note[i][k]); text(b, x0 + w - 440 + k * 130, y + 35, 23, INK, 1, 0, INK); } snprintf(b, sizeof b, "%d", FM.tot[i]); pastille(b, x0 + w - 48, y + 35, 22, moi ? MINT : SUN); }
        if (FM.rang < FE.ngain) { int k = FM.rang; if (objetDe(FE.gain[k].objet) && FE.gain[k].n > 0) snprintf(b, sizeof b, "%s Tu gagnes %d pièces et %d x %s !", k == 0 ? "Premier prix !" : k == 1 ? "Deuxième prix !" : "Troisième prix !", FE.gain[k].argent, FE.gain[k].n, objetNom(FE.gain[k].objet)); else snprintf(b, sizeof b, "Tu gagnes %d pièces !", FE.gain[k].argent); }
        else snprintf(b, sizeof b, "Bien essayé ! Tu reçois %d pièces pour ta participation. Un légume doré ou géant plaira encore plus.", FE.coParti);
        wrapText(b, x0 + 10, 540, w - 20, 22, INK, 30, -1, 1); aide("A : merci !"); return; }
    for (int k = 0; k < LIGNES_VUES && MN.premier + k < n; k++) { int i = MN.premier + k; const char *g = "", *id = i < FE_LIGNES ? FM.id[i] : ""; b[0] = 0;
        switch (FM.mode) {
        case FP_TABLEAU: if (!i) { g = "Agrandir le potager"; int p = fermeChampsPrix(); if (p) snprintf(b, sizeof b, "%d pièces", p); else snprintf(b, sizeof b, "au plus grand"); } else { int p = planteDe(id); if (p < 0) continue; g = PLANTES[p].nom; snprintf(b, sizeof b, "%s", planteDeSaison(&PLANTES[p]) ? "de saison" : "plus tard"); } break;
        case FP_ANIMAUX: if (!i) { g = "La mangeoire"; snprintf(b, sizeof b, "%d foin%s", (int)ceilf(P.ferme.foin), P.ferme.foin > 1 ? "s" : ""); } else { g = FE.bete[i - 1].nom; snprintf(b, sizeof b, "%d pièces", FE.bete[i - 1].prix); } break;
        case FP_ARBRES: { int a = arbreSorte(id); if (a < 0) continue; g = FE.arbre[a].nom; snprintf(b, sizeof b, "x%d", sacCompte(FE.arbre[a].plant)); } break;
        case FP_CONCOURS: g = i ? "Le plus beau jardin" : "Le plus beau légume"; snprintf(b, sizeof b, "%s", (i ? P.ferme.concJar : P.ferme.concLeg) == concoursPeriode() ? "déjà fait" : "ouvert !"); break;
        default: g = objetNom(id); if (FM.mode == FP_VENTE) snprintf(b, sizeof b, "x%d  -  %d pièces", sacCompte(id), ventePrix(id)); else snprintf(b, sizeof b, "x%d", sacCompte(id)); }
        switch (FM.mode) {                     /* l'image de la ligne (icones.h) */
        case FP_TABLEAU: { int p = i ? planteDe(id) : -1; ligneIco(p >= 0 ? PLANTES[p].recolte : "ui:jardin"); } break;
        case FP_ANIMAUX: ligneIco(i ? FE.bete[i - 1].donne : FE.foin); break;
        case FP_ARBRES: ligneIco(FE.arbre[arbreSorte(id)].plant); break;
        case FP_CONCOURS: ligneIco(i ? "ui:printemps" : "ui:coupe"); break;
        default: ligneIco(id); }
        ligneListe(k, i == s, g, b); }
    defilement(n); e2Toile(); if (s >= n) return; const char *id = s < FE_LIGNES ? FM.id[s] : "", *ai = "B : retour";
    switch (FM.mode) {
    case FP_TABLEAU:
        if (!s) { ty = fermeApercu("ferme-tableau", NULL, 1.1f); text("Le potager", px, ty + 14, 26, INK, 0, 0, INK); int p = fermeChampsPrix(); snprintf(b, sizeof b, "Tu as %d parcelles sur %d. %s", fermeChamps(), FE.max, p ? "Agrandis-le pour en cultiver plus." : "C'est le plus grand potager de la vallée !"); wrapText(b, px, ty + 48, pw, 19, DOUX, 26, -1, 1);
            snprintf(b, sizeof b, "Nous sommes en %s. Laboure (A), sème, arrose à chaque étape, puis récolte. Certaines plantes deviennent dorées ou géantes !", SAISON_NOM[saisonIdx()]); wrapText(b, px, ty + 112, pw, 18, DOUX, 25, -1, 1); if (p) ai = "A : agrandir    B : retour"; break; }
        { int p = planteDe(id); if (p < 0) break; Plante *q = &PLANTES[p]; snprintf(m, sizeof m, "culture-%s", q->id); ty = fermeApercu(m, NULL, .75f); saisonsTexte(q->saisons, st, sizeof st); text(q->nom, px, ty + 14, 26, INK, 0, 0, INK);
          snprintf(b, sizeof b, "Se plante : %s.", st); wrapText(b, px, ty + 48, pw, 19, planteDeSaison(q) ? HEX(0x2f7d41) : HEX(0xc0392b), 26, -1, 1); int mn = (int)ceil(q->minutes * 100 / FE.vitesse);
          snprintf(b, sizeof b, "Donne %d x %s en %d minutes environ (trois étapes à arroser). Graines dans le sac : %d. %s", q->quantite, objetNom(q->recolte), mn, sacCompte(q->graine), q->rare ? "Une graine rare : cherche dans les points brillants et après les combats." : ""); wrapText(b, px, ty + 84, pw, 18, DOUX, 25, -1, 1); }
        break;
    case FP_ANIMAUX:
        if (!s) { ty = fermeApercu("ferme-mangeoire", P.ferme.foin >= .5f ? "ferme-foin" : NULL, .5f); text("La mangeoire", px, ty + 14, 26, INK, 0, 0, INK); snprintf(b, sizeof b, "%d animaux sur %d dans l'enclos. Avec du foin, ils donnent bien plus. Foin dans le sac : %d. (Léonie en vend, et le blé en donne.)", P.ferme.nbete, FE.elPlaces, sacCompte(FE.foin)); wrapText(b, px, ty + 48, pw, 19, DOUX, 26, -1, 1); ai = "A : remplir de foin    B : retour"; break; }
        { BeteF *f = &FE.bete[s - 1]; snprintf(m, sizeof m, "animal-%s", f->id); ty = fermeApercu(m, NULL, .62f); int k = 0; for (int i = 0; i < P.ferme.nbete; i++) k += !strcmp(P.ferme.bete[i].sorte, f->id); text(f->nom, px, ty + 14, 26, INK, 0, 0, INK);
          snprintf(b, sizeof b, "Donne %d x %s toutes les %g heures. Un câlin par jour l'encourage ! Tu en as %d.", f->quantite, objetNom(f->donne), (double)f->heures, k); wrapText(b, px, ty + 48, pw, 19, DOUX, 26, -1, 1); ai = "A : adopter    B : retour"; }
        break;
    case FP_ARBRES: { int a = arbreSorte(id); if (a < 0) break; ArbreF *f = &FE.arbre[a]; ty = fermeApercu(f->modele, f->fruits, 1.5f); saisonsTexte(f->saisons, st, sizeof st); text(f->nom, px, ty + 14, 26, INK, 0, 0, INK);
        snprintf(b, sizeof b, "Grand en %d heures, puis %d x %s toutes les %g heures. Ses fruits : %s.", (int)ceilf(vitesseH(f->hPousse)), f->quantite, objetNom(f->fruit), (double)vitesseH(f->hFruits), st); wrapText(b, px, ty + 48, pw, 19, DOUX, 26, -1, 1); ai = "A : planter    B : retour"; } break;
    case FP_CONCOURS: { ty = fermeApercu("ferme-concours", NULL, 1.3f); text(s ? "Le plus beau jardin" : "Le plus beau légume", px, ty + 14, 26, INK, 0, 0, INK);
        snprintf(b, sizeof b, s ? "Le jury vient voir ta ferme : %s note la variété, %s le soin, %s le charme (arbres, ruches, animaux, plantes rares)." : "Présente une récolte : %s, %s et %s la goûtent. Les légumes dorés, géants et rares les impressionnent.", FE.jury[0], FE.jury[1], FE.jury[2]); wrapText(b, px, ty + 48, pw, 19, DOUX, 26, -1, 1);
        snprintf(b, sizeof b, "Prochain concours dans %d jour%s.", concoursReste(), concoursReste() > 1 ? "s" : ""); text(b, px, ty + 186, 18, DOUX2, 0, 0, INK); ai = "A : participer    B : retour"; } break;
    default: ty = fermeApercu(recolteModele(id, m, sizeof m), NULL, strstr(id, "pomme") && !strcmp(id, "pomme") ? 1.5f : .8f); text(objetNom(id), px, ty + 14, 26, INK, 0, 0, INK); wrapText(jstr(objetDe(id), "description", ""), px, ty + 48, pw, 19, DOUX, 26, -1, 1);
        ai = FM.mode == FP_VENTE ? "A : en vendre un    Y : tout vendre    B : retour" : "A : le présenter au jury    B : retour"; }
    aide(ai);
}

/* ---------------------------------------------------------------- la sauvegarde */
static void fermeSauver(cJSON *j) {
    cJSON *f = cJSON_AddObjectToObject(j, "ferme"), *a, *o;
    if (P.ferme.champs) cJSON_AddNumberToObject(f, "champs", P.ferme.champs); if (P.ferme.epouvantail) cJSON_AddNumberToObject(f, "epouvantail", 1); if (P.ferme.maison) cJSON_AddNumberToObject(f, "maison", P.ferme.maison);
    if (P.ferme.vu > 0) cJSON_AddNumberToObject(f, "vu", P.ferme.vu); if (P.ferme.foin > 0) cJSON_AddNumberToObject(f, "foin", P.ferme.foin); if (P.ferme.concLeg) cJSON_AddNumberToObject(f, "concoursLegume", P.ferme.concLeg); if (P.ferme.concJar) cJSON_AddNumberToObject(f, "concoursJardin", P.ferme.concJar);
    a = P.ferme.nruche ? cJSON_AddArrayToObject(f, "ruches") : NULL; for (int i = 0; i < P.ferme.nruche; i++) { o = cJSON_CreateObject(); cJSON_AddNumberToObject(o, "id", P.ferme.ruche[i].id); cJSON_AddNumberToObject(o, "acc", P.ferme.ruche[i].acc); cJSON_AddItemToArray(a, o); }
    a = P.ferme.narbre ? cJSON_AddArrayToObject(f, "arbres") : NULL; for (int i = 0; i < P.ferme.narbre; i++) { o = cJSON_CreateObject(); cJSON_AddNumberToObject(o, "id", P.ferme.arbre[i].id); cJSON_AddStringToObject(o, "arbre", P.ferme.arbre[i].arbre); cJSON_AddNumberToObject(o, "plante", P.ferme.arbre[i].plante); cJSON_AddNumberToObject(o, "cueilli", P.ferme.arbre[i].cueilli); cJSON_AddItemToArray(a, o); }
    a = P.ferme.nbete ? cJSON_AddArrayToObject(f, "animaux") : NULL; for (int i = 0; i < P.ferme.nbete; i++) { o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "sorte", P.ferme.bete[i].sorte); cJSON_AddStringToObject(o, "nom", P.ferme.bete[i].nom); cJSON_AddNumberToObject(o, "acc", P.ferme.bete[i].acc); cJSON_AddNumberToObject(o, "calin", P.ferme.bete[i].calin); cJSON_AddItemToArray(a, o); }
}
/* une ferme écrite en JSON : la mienne (sauvegarde), ou celle d'un voisin (vue du NAS, village.h) */
static void fermeLire(cJSON *f, struct FermeP *F) {
    cJSON *o; memset(F, 0, sizeof *F); if (!cJSON_IsObject(f)) return;
    F->champs = (int)jnum(f, "champs", 0); F->epouvantail = (int)jnum(f, "epouvantail", 0); F->maison = (int)jnum(f, "maison", 0); F->vu = jnum(f, "vu", 0); F->foin = clampf((float)jnum(f, "foin", 0), 0, 100);
    F->concLeg = (int)jnum(f, "concoursLegume", 0); F->concJar = (int)jnum(f, "concoursJardin", 0);
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(f, "ruches")) if (F->nruche < 6) { F->ruche[F->nruche].id = (int)jnum(o, "id", 0); F->ruche[F->nruche++].acc = (float)jnum(o, "acc", 0); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(f, "arbres")) if (F->narbre < 16) { int i = F->narbre++; F->arbre[i].id = (int)jnum(o, "id", 0); snprintf(F->arbre[i].arbre, 24, "%s", jstr(o, "arbre", "")); F->arbre[i].plante = jnum(o, "plante", 0); F->arbre[i].cueilli = jnum(o, "cueilli", 0); }
    cJSON_ArrayForEach(o, cJSON_GetObjectItem(f, "animaux")) if (F->nbete < 12) { int i = F->nbete++; snprintf(F->bete[i].sorte, 24, "%s", jstr(o, "sorte", "")); snprintf(F->bete[i].nom, 24, "%s", jstr(o, "nom", "")); F->bete[i].acc = (float)jnum(o, "acc", 0); F->bete[i].calin = (int)jnum(o, "calin", 0); }
}
static void fermeChargerPartie(cJSON *j) { VQ.visite = VQ.visiteF = 0; fermeLire(cJSON_GetObjectItem(j, "ferme"), &P.ferme); }
