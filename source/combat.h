/* combat.h — les combats contre un Animone sauvage, en 3D : attaques, Bulle (capture), changer d'Animone, fuir */
#pragma once

enum { B_INTRO, B_MENU, B_ATTAQUES, B_EQUIPE, B_SUITE, B_FIN };
enum { EV_MSG, EV_ATT, EV_PV, EV_KO, EV_BULLE, EV_SECOUE, EV_PRIS, EV_RATE, EV_CHANGE, EV_FIN, EV_CHOISIR };
typedef struct { int type, cote, val; char txt[160]; } Ev;
static struct {
    Mon sauvage; int moi;                  /* moi = l'index dans l'équipe */
    int etat, sel, selEq;
    Ev ev[48]; int nev, iev; float tev;    /* la file des choses à montrer */
    float pvAff[2], pvCible[2];            /* les barres de PV, qui descendent doucement */
    int mods[2][3];                        /* attaque, défense, vitesse : crans (0 à -4, comme dans Animone 2D) */
    float t, intro, koT[2], bulleT, secoue; int bulleVisible, pris, issue;  /* issue : 0 en cours, 1 gagné, 2 perdu, 3 fui, 4 attrapé */
    int attCote, attType; float attT; int coupJoue;
    Lecteur lect[2];                       /* les animations des deux Animones */
    Mesh arene; Mesh bulle;
} B;
/* l'animation d'une attaque : de statut (sans puissance), à distance (les types qui lancent quelque chose), physique */
static const char *animAttaque(const Attaque *a) {
    if (a->puissance <= 0) return "attaque-statut";
    static const char *loin[] = {"flamme", "onde", "etincelle", "lumiere", "givre", "ombre"};
    for (int i = 0; i < 6; i++) if (!strcmp(a->type, loin[i])) return "attaque-distance";
    return "attaque-physique";
}
static Modele *bModele(int cote);

static Mon *bMon(int cote) { return cote ? &B.sauvage : &P.equipe[B.moi]; }
static const char *bNom(int cote, char *b, int n) {
    if (cote) snprintf(b, n, "%s sauvage", ESP[B.sauvage.esp].nom); else snprintf(b, n, "%s", P.equipe[B.moi].surnom);
    return b;
}
static Ev *evAjout(int type, int cote, int val, const char *txt) {
    if (B.nev >= 48) return &B.ev[47];
    Ev *e = &B.ev[B.nev++]; e->type = type; e->cote = cote; e->val = val; snprintf(e->txt, sizeof e->txt, "%s", txt ? txt : "");
    return e;
}
static void evMsg(const char *fmt, ...) {
    char b[160]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); evAjout(EV_MSG, 0, 0, b);
}
static float facteur(int cran) { return regleCran(cran); }

static void construireArene(void) {
    liberer(&B.arene);
    Constr c = {0};
    int bois = C.lucioles;
    V3 herbe = couleurSol(bois ? 'f' : '.'), terre = couleurHex(bois ? "#7d6040" : "#d6b06e");
    for (int i = 0; i < 40; i++) {     /* le sol : un grand disque d'herbe */
        float a0 = 2 * PI * i / 40, a1 = 2 * PI * (i + 1) / 40;
        cTri(&c, v3(0, 0, 0), v3(sinf(a0) * 16, 0, cosf(a0) * 16), v3(sinf(a1) * 16, 0, cosf(a1) * 16), varier(herbe, i, 0, .06f), 0);
    }
    V3 pos[2] = {v3(-1.4f, 0, 1.3f), v3(1.5f, 0, -1.4f)};
    for (int k = 0; k < 2; k++) for (int i = 0; i < 24; i++) {   /* deux ronds de terre sous les Animones */
        float a0 = 2 * PI * i / 24, a1 = 2 * PI * (i + 1) / 24, r = 1.25f;
        cTri(&c, vadd(pos[k], v3(0, .01f, 0)), vadd(pos[k], v3(sinf(a0) * r, .01f, cosf(a0) * r * .8f)), vadd(pos[k], v3(sinf(a1) * r, .01f, cosf(a1) * r * .8f)), terre, 0);
    }
    for (int i = 0; i < 26; i++) {     /* des arbres tout autour */
        float a = 2 * PI * i / 26 + hachef(i, 2, 3) * .2f, r = 7 + hachef(i, 4, 5) * 4;
        V3 p = v3(sinf(a) * r, 0, cosf(a) * r);
        if (p.z > 3 && fabsf(p.x) < 6) continue;   /* rien entre la caméra et les Animones */
        if (bois || i % 3 == 0) decorSapin(&c, p, i, 9); else decorArbre(&c, p, i, 9, i % 5 == 1);
    }
    for (int i = 0; i < 14; i++) {
        float a = hachef(i, 8, 1) * 2 * PI, r = 3.5f + hachef(i, 9, 1) * 3;
        V3 p = v3(sinf(a) * r, 0, cosf(a) * r); if (p.z > 2) continue;
        decorHerbes(&c, p, i, 77, bois);
    }
    B.arene = envoyer(&c);
    if (!B.bulle.n) {
        cSphere(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(1, 1, 1)), couleurHex("#e8473d"), 0, 12, 8);
        cSphere(&c, transfo(v3(0, -.02f, 0), v3(0, 0, 0), v3(1.01f, .55f, 1.01f)), couleurHex("#f5f2ea"), 0, 12, 4);
        cTronc(&c, transfo(v3(0, 0, 0), v3(0, 0, 0), v3(1, .12f, 1)), 1.02f, 1.02f, couleurHex("#2a2438"), 0, 14);
        cSphere(&c, transfo(v3(0, 0, 1.0f), v3(0, 0, 0), v3(.22f, .22f, .1f)), couleurHex("#ffffff"), 1, 8, 4);
        B.bulle = envoyer(&c);
    }
}

static void combatDemarrer(int esp, int niv) {
    memset(B.ev, 0, sizeof B.ev); B.nev = B.iev = 0; B.tev = 0;
    B.sauvage = nouveauMon(esp, niv);
    B.moi = premierDebout(); if (B.moi < 0) B.moi = 0;
    B.etat = B_INTRO; B.sel = 0; B.t = 0; B.intro = 0; B.koT[0] = B.koT[1] = 0; B.bulleVisible = 0; B.pris = 0; B.issue = 0; B.attT = 0;
    memset(B.mods, 0, sizeof B.mods);
    B.lect[0] = lecteurNeuf(); B.lect[1] = lecteurNeuf(); B.coupJoue = 0;
    lecteurRelancer(&B.lect[0], bModele(0), "sortie-bulle"); lecteurRelancer(&B.lect[1], bModele(1), "entree-combat");
    B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv;
    P.vus[esp] = 1; P.combats++;
    construireArene();
    char n[64]; evMsg("Un %s sauvage apparaît !", ESP[esp].nom); evMsg("Vas-y, %s !", bNom(0, n, sizeof n));
    ETAT = E_COMBAT;
}

/* une attaque de « cote » : calcule tout de suite et met dans la file ce qu'il faut montrer */
static int attaquer(int cote, int a) {
    Mon *m = bMon(cote), *cible = bMon(!cote); Attaque *at = &ATT[a]; char n1[64], n2[64];
    if (m->pv <= 0) return 0;
    evMsg("%s utilise %s !", bNom(cote, n1, sizeof n1), at->nom);
    evAjout(EV_ATT, cote, typeIdx(at->type), at->id);
    if (rand() % 100 >= at->precision) { evMsg("Mais ça rate !"); return 0; }
    if (at->puissance > 0) {
        float atq = m->atq * facteur(B.mods[cote][0]), def = cible->def * facteur(B.mods[!cote][1]);
        Espece *ec = &ESP[cible->esp], *ea = &ESP[m->esp];
        float eff = efficacite(at->type, ec), stab = 1;
        for (int i = 0; i < ea->ntypes; i++) if (!strcmp(ea->types[i], at->type)) stab = 1.5f;
        int crit = rand() % 16 == 0;
        int d = (int)regleDegats(m->niv, at->puissance, atq, def, stab, eff, hasard(), crit);     /* regles.h */
        if (eff == 0) d = 0; else if (d < 1) d = 1;
        cible->pv -= d; if (cible->pv < 0) cible->pv = 0;
        evAjout(EV_PV, !cote, cible->pv, NULL);
        if (crit && d > 0) evMsg("Coup critique !");
        if (eff > 1.5f) evMsg("C'est super efficace !"); else if (eff > 0 && eff < 0.75f) evMsg("Ce n'est pas très efficace…");
        if (!strcmp(at->effet, "draine") && d > 0) {
            m->pv += d / 2; if (m->pv > m->pvmax) m->pv = m->pvmax;
            evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s reprend des forces.", bNom(cote, n1, sizeof n1));
        }
        if (cible->pv == 0) { evAjout(EV_KO, !cote, 0, NULL); evMsg("%s est K.O. !", bNom(!cote, n2, sizeof n2)); return 1; }
    } else if (at->effet[0]) {
        int s = !strncmp(at->effet, "atq", 3) ? 0 : !strncmp(at->effet, "def", 3) ? 1 : 2;
        const char *nm[3] = {"attaque", "défense", "vitesse"};
        if (B.mods[!cote][s] > -4) { B.mods[!cote][s]--; evMsg("La %s de %s baisse !", nm[s], bNom(!cote, n2, sizeof n2)); }
        else evMsg("Ça ne fait plus rien…");
    }
    return 0;
}
static int attaqueSauvage(void) {
    Mon *s = &B.sauvage; int choix[4], n = 0;
    for (int i = 0; i < s->natt; i++) if (ATT[s->att[i]].puissance > 0 || hasard() < 0.3f) choix[n++] = s->att[i];
    return n ? choix[rand() % n] : s->att[0];
}
static void gagnerXP(void) {
    Mon *m = &P.equipe[B.moi]; char b[64];
    int gain = regleXpGagnee(ESP[B.sauvage.esp].xp, B.sauvage.niv, m->niv, 1, 1);   /* regles.h ; écart de niveau 1 comme Animone 2D */
    m->xp += gain; evMsg("%s gagne %d points d'expérience.", bNom(0, b, sizeof b), gain);
    while (m->niv < 100 && m->xp >= xpPourNiveau(m->niv + 1)) {
        int avant[4], na = m->natt; memcpy(avant, m->att, sizeof avant);
        m->niv++; calculerStats(m); apprendre(m);
        evAjout(EV_PV, 0, m->pv, NULL);
        evMsg("%s monte au niveau %d !", m->surnom, m->niv);
        for (int i = 0; i < m->natt; i++) { int nouveau = 1; for (int k = 0; k < na; k++) if (avant[k] == m->att[i]) nouveau = 0;
            if (nouveau) evMsg("%s apprend %s !", m->surnom, ATT[m->att[i]].nom); }
    }
}
static void apresKO(void) {
    if (B.sauvage.pv <= 0) { P.victoires++; gagnerXP(); evAjout(EV_FIN, 0, 1, NULL); return; }
    if (P.equipe[B.moi].pv <= 0) {
        if (premierDebout() >= 0) { evAjout(EV_CHOISIR, 0, 0, NULL); return; }
        evMsg("Tu n'as plus d'Animone en forme…"); evMsg("Tu cours te reposer à Bourg-Trèfle."); evAjout(EV_FIN, 0, 2, NULL);
    }
}
/* un tour : l'action du joueur (attaque a, ou -1 si son action est déjà dans la file), puis l'Animone sauvage */
static void tour(int a) {
    B.nev = B.iev = 0; B.tev = 0;
    int as = attaqueSauvage();
    if (a >= 0) {
        float v0 = bMon(0)->vit * facteur(B.mods[0][2]), v1 = B.sauvage.vit * facteur(B.mods[1][2]);
        int premier = v0 > v1 || (v0 == v1 && rand() % 2) ? 0 : 1;
        if (!attaquer(premier, premier ? as : a)) attaquer(!premier, premier ? a : as);
    } else attaquer(1, as);
    apresKO();
    B.etat = B_SUITE;
}
static void lancerBulle(void) {
    B.nev = B.iev = 0; B.tev = 0;
    if (P.n >= 6) { evMsg("Ton équipe est pleine : pas de place pour un autre Animone."); B.etat = B_SUITE; return; }
    P.bulles--;
    evMsg("Tu lances une Bulle !"); evAjout(EV_BULLE, 1, 0, NULL);
    Mon *s = &B.sauvage;
    float p = clampf(regleCapture(s->pv, s->pvmax, ESP[s->esp].capture, 1), 0.03f, 1);   /* regles.h ; Bulle simple : bonus 1 */
    int ok = hasard() < p, sec = ok ? 3 : rand() % 3;
    for (int i = 0; i < sec; i++) evAjout(EV_SECOUE, 1, i, NULL);
    if (ok) {
        evAjout(EV_PRIS, 1, 0, NULL); evMsg("Bravo ! %s est attrapé !", ESP[s->esp].nom);
        evMsg("%s rejoint ton équipe.", ESP[s->esp].nom); evAjout(EV_FIN, 0, 4, NULL);
    } else {
        evAjout(EV_RATE, 1, 0, NULL); evMsg("Oh non ! Il s'est échappé de la Bulle !");
        int n0 = B.nev; Ev copie[48]; memcpy(copie, B.ev, sizeof copie);
        tour(-1);                                     /* l'Animone sauvage attaque */
        memmove(B.ev + n0, B.ev, sizeof(Ev) * B.nev); memcpy(B.ev, copie, sizeof(Ev) * n0); B.nev += n0;
        if (B.nev > 48) B.nev = 48;
    }
    B.etat = B_SUITE;
}
static void changerPour(int i, int force) {
    char a[64], b[64];
    B.nev = B.iev = 0; B.tev = 0;
    if (!force) evMsg("Reviens, %s !", bNom(0, a, sizeof a));
    evAjout(EV_CHANGE, 0, i, NULL); evMsg("Vas-y, %s !", P.equipe[i].surnom);
    (void)b;
    if (!force) {
        int n0 = B.nev; Ev copie[48]; memcpy(copie, B.ev, sizeof copie);
        int moiAvant = B.moi; B.moi = i;            /* l'attaque sauvage vise le nouveau */
        tour(-1);
        B.moi = moiAvant;
        memmove(B.ev + n0, B.ev, sizeof(Ev) * B.nev); memcpy(B.ev, copie, sizeof(Ev) * n0); B.nev += n0;
        if (B.nev > 48) B.nev = 48;
    }
    B.etat = B_SUITE;
}
static void combatFinir(void) {
    if (B.issue == 4 && P.n < 6) { Mon m = B.sauvage; snprintf(m.surnom, sizeof m.surnom, "%s", ESP[m.esp].nom); P.equipe[P.n++] = m; P.attrapes[m.esp] = 1; }
    if (B.issue == 2) {
        soignerEquipe();
        cJSON *d = cJSON_GetObjectItem(JEU, "depart");
        mondeEntrer(jstr(d, "carte", "bourg-trefle"), 0, 0);
        if (C.aDepart) { M.x = C.departX; M.z = C.departZ; M.caseX = (int)M.x; M.caseZ = (int)M.z; M.suiv = v3(M.x, 0, M.z + .8f); }
    }
    ETAT = E_MONDE; M.pasSansRencontre = 3; M.fondu = 1;
    P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder();
}

/* ---- chaque image ---- */
static float MSG_DUREE = 1.6f;
static void combatMaj(float dt) {
    B.t += dt; B.intro += dt;
    for (int k = 0; k < 2; k++) B.pvAff[k] += (B.pvCible[k] - B.pvAff[k]) * clampf(dt * 4, 0, 1);
    if (B.attT > 0) B.attT -= dt;
    /* les animations : celle du coup reçu au milieu de l'attaque ; « attente » quand une animation est finie */
    if (B.attT > 0 && 1 - B.attT / 0.9f >= 0.5f && !B.coupJoue) { B.coupJoue = 1; lecteurRelancer(&B.lect[!B.attCote], bModele(!B.attCote), "coup-recu"); }
    for (int k = 0; k < 2; k++) {
        lecteurAvancer(&B.lect[k], dt);
        if (lecteurFini(&B.lect[k], bModele(k)) && strcmp(lecteurNom(&B.lect[k], bModele(k)), "ko")) lecteurJouer(&B.lect[k], bModele(k), "attente");
    }
    if (B.etat == B_INTRO || B.etat == B_SUITE) {
        if (B.iev >= B.nev) {
            if (B.etat == B_INTRO || !B.issue) { B.etat = B_MENU; B.sel = 0; B.nev = B.iev = 0; }
            return;
        }
        Ev *e = &B.ev[B.iev]; B.tev += dt;
        float duree = e->type == EV_MSG ? MSG_DUREE : e->type == EV_ATT ? 0.9f : e->type == EV_PV ? 0.5f : e->type == EV_KO ? 0.7f :
                      e->type == EV_BULLE ? 0.9f : e->type == EV_SECOUE ? 0.7f : e->type == EV_PRIS || e->type == EV_RATE ? 0.5f : 0;
        if (B.tev < dt * 1.5f) {   /* le début de l'événement */
            if (e->type == EV_ATT) {
                B.attCote = e->cote; B.attType = e->val; B.attT = 0.9f; B.coupJoue = 0;
                int a = attIdx(e->txt); lecteurRelancer(&B.lect[e->cote], bModele(e->cote), a >= 0 ? animAttaque(&ATT[a]) : "attaque-physique");
            }
            if (e->type == EV_PV) B.pvCible[e->cote] = (float)e->val;
            if (e->type == EV_KO) { B.koT[e->cote] = 0.001f; lecteurRelancer(&B.lect[e->cote], bModele(e->cote), "ko"); }
            if (e->type == EV_BULLE) { B.bulleVisible = 1; B.bulleT = 0; }
            if (e->type == EV_RATE) { B.bulleVisible = 0; B.pris = 0; }
            if (e->type == EV_PRIS) B.pris = 2;
            if (e->type == EV_CHANGE) { B.moi = e->val; B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; memset(B.mods[0], 0, sizeof B.mods[0]); B.koT[0] = 0; lecteurRelancer(&B.lect[0], bModele(0), "sortie-bulle"); }
            if (e->type == EV_CHOISIR) { B.etat = B_EQUIPE; B.selEq = premierDebout(); B.iev++; B.tev = 0; return; }
            if (e->type == EV_FIN) { B.issue = e->val; }
        }
        if (e->type == EV_BULLE) B.bulleT += dt;
        if (e->type == EV_SECOUE) B.secoue = B.tev;
        if (e->type == EV_FIN) { B.etat = B_FIN; B.tev = 0; return; }
        if (B.tev >= duree || (e->type == EV_MSG && (IN.a || IN.tap) && B.tev > 0.15f)) { B.iev++; B.tev = 0; B.secoue = 0; }
        return;
    }
    if (B.etat == B_FIN) { B.tev += dt; if (B.tev > 0.5f) combatFinir(); return; }
    /* les menus : 4 cases en 2 x 2 */
    float w = 250 * ECH, h = 62 * ECH, x0 = ECR_L - 2 * w - 50 * ECH, y0 = ECR_H - 2 * h - 44 * ECH;
    int tapIdx = -1;
    if (IN.tap) for (int i = 0; i < 4; i++) if (touche(x0 + (i % 2) * (w + 12 * ECH), y0 + (i / 2) * (h + 10 * ECH), w, h)) tapIdx = i;
    if (B.etat == B_MENU || B.etat == B_ATTAQUES) {
        int n = B.etat == B_MENU ? 4 : bMon(0)->natt;
        if (IN.gauche && B.sel % 2) B.sel--;
        if (IN.droite && !(B.sel % 2) && B.sel + 1 < n) B.sel++;
        if (IN.haut && B.sel >= 2) B.sel -= 2;
        if (IN.bas && B.sel + 2 < n) B.sel += 2;
        if (tapIdx >= 0 && tapIdx < n) { B.sel = tapIdx; IN.a = 1; }
        if (B.etat == B_ATTAQUES && (IN.b || (IN.tap && tapIdx < 0 && IN.ty < ECR_H * 0.6f))) { B.etat = B_MENU; B.sel = 0; return; }
        if (!IN.a) return;
        if (B.etat == B_ATTAQUES) { tour(bMon(0)->att[B.sel]); return; }
        switch (B.sel) {
        case 0: B.etat = B_ATTAQUES; B.sel = 0; break;
        case 1:
            if (P.bulles <= 0) { B.nev = B.iev = 0; evMsg("Tu n'as plus de Bulles !"); B.etat = B_SUITE; }
            else lancerBulle();
            break;
        case 2: B.etat = B_EQUIPE; B.selEq = B.moi; break;
        case 3: B.nev = B.iev = 0; evMsg("Tu prends la fuite !"); evAjout(EV_FIN, 0, 3, NULL); B.etat = B_SUITE; break;
        }
        return;
    }
    if (B.etat == B_EQUIPE) {
        int force = P.equipe[B.moi].pv <= 0;
        if (IN.haut) B.selEq = (B.selEq + P.n - 1) % P.n;
        if (IN.bas) B.selEq = (B.selEq + 1) % P.n;
        float lw = 460 * ECH, lx = ECR_L / 2 - lw / 2, ly = 120 * ECH;
        if (IN.tap) for (int i = 0; i < P.n; i++) if (touche(lx, ly + i * 66 * ECH, lw, 60 * ECH)) { B.selEq = i; IN.a = 1; }
        if (IN.b && !force) { B.etat = B_MENU; B.sel = 2; return; }
        if (IN.a) {
            Mon *m = &P.equipe[B.selEq];
            if (B.selEq == B.moi || m->pv <= 0) return;
            changerPour(B.selEq, force);
        }
    }
}

static Modele *bModele(int cote) { return &ESP[bMon(cote)->esp].modele; }
static void dessinerAnimone(int cote, V3 pos, float angle, float k) {
    Mon *m = bMon(cote); Espece *e = &ESP[m->esp]; int anime = e->modele.peau;
    float s = k * e->echelle, saut = 0, flash = 0;
    if (B.etat == B_INTRO && cote == 1) s *= clampf(B.intro * 2.5f, 0, 1);
    if (B.koT[cote] > 0) { B.koT[cote] += 1.f / 60; s *= clampf(1 - (B.koT[cote] - (anime ? 1.1f : 0)) * 1.6f, 0, 1); }   /* avec squelette : il tombe d'abord */
    if (cote == 1 && (B.pris || (B.bulleVisible && B.bulleT > 0.55f))) s = 0;
    if (s <= 0.001f) return;
    V3 p = pos;
    if (B.attT > 0) {
        float u = 1 - B.attT / 0.9f;
        if (B.attCote == cote && u > 0.15f && u < 0.55f && !anime) { float l = sinf((u - .15f) / .4f * PI); p = vlerp(pos, cote ? v3(-1.4f, 0, 1.3f) : v3(1.5f, 0, -1.4f), l * 0.35f); saut = l * 0.25f; }
        if (B.attCote != cote && u > 0.5f && u < 0.95f) { flash = ((int)(u * 30)) & 1; p.x += sinf(u * 70) * 0.06f; }
    }
    if (!anime) p.y += saut + sinf(TEMPS * 2.4f + cote) * 0.02f;
    float r = flash ? 3 : 1, respire = anime ? 1 : 1 + sinf(TEMPS * 2.4f + cote) * 0.02f;
    dessinerEspece(e, m4mul(m4trans(p), m4mul(m4rotY(angle), m4echelle(v3(s, s * respire, s)))), &B.lect[cote], 0, r, r, r, 1);
    dessinerOmbre(v3(pos.x, 0, pos.z), 0.55f * s);
}
static void combatDessiner3D(void) {
    Ambiance a = C.amb;
    ciel(a.cielHaut, a.ciel);
    V3 moi = v3(-1.4f, 0, 1.3f), lui = v3(1.5f, 0, -1.4f);
    float sw = sinf(B.t * 0.35f) * 0.6f, intro = clampf(1 - B.intro / 1.2f, 0, 1);
    V3 oeil = v3(-3.9f + sw, 2.3f + intro * 3, 5.6f + intro * 2), cible = v3(0.2f, 0.55f, -0.3f);
    if (B.attT > 0) { float u = sinf((1 - B.attT / 0.9f) * PI); V3 vise = B.attCote ? moi : lui; cible = vlerp(cible, vadd(vise, v3(0, .5f, 0)), u * 0.25f); }
    M4 proj = m4persp(45 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), vue = m4regard(oeil, cible, v3(0, 1, 0));
    scene3D(vue, proj, oeil, &a);
    dessinerM(&B.arene, m4id());
    dessinerAnimone(0, moi, atan2f(lui.x - moi.x, lui.z - moi.z), 1.35f);
    dessinerAnimone(1, lui, atan2f(moi.x - lui.x, moi.z - lui.z), 1.2f);
    /* l'attaque : des petites boules de la couleur du type, de l'un vers l'autre */
    if (B.attT > 0) {
        float u = 1 - B.attT / 0.9f; V3 de = B.attCote ? lui : moi, vers = B.attCote ? moi : lui;
        V3 col = B.attType >= 0 ? TYPES[B.attType].couleur : v3(1, 1, 1);
        for (int i = 0; i < 8; i++) {
            float t = clampf((u - 0.25f - i * 0.025f) / 0.4f, 0, 1.4f); if (t <= 0) continue;
            V3 q = vlerp(vadd(de, v3(0, .6f, 0)), vadd(vers, v3(0, .6f, 0)), clampf(t, 0, 1));
            if (t > 1) { float r = (t - 1) * 3; q = vadd(q, v3(sinf(i * 2.4f) * r, cosf(i * 1.7f) * r * .5f + r * .3f, cosf(i * 2.4f) * r)); }
            q.y += sinf(t * PI) * 0.5f;
            float sz = (t > 1 ? (1.4f - t) * 2.5f : 1) * 0.11f;
            if (sz > 0) dessiner(&LUCIOLE, m4mul(m4trans(q), m4echelle(v3(sz, sz, sz))), col.x * 1.2f, col.y * 1.2f, col.z * 1.2f, 1);
        }
    }
    /* la Bulle */
    if (B.bulleVisible) {
        float u = clampf(B.bulleT / 0.55f, 0, 1);
        V3 q = vlerp(v3(-2.5f, 1.2f, 3.5f), vadd(lui, v3(0, .25f, 0)), u); q.y += sinf(u * PI) * 1.6f;
        float rz = B.secoue > 0 ? sinf(B.secoue / 0.7f * PI * 2) * 0.5f * (B.secoue < 0.5f) : 0;
        dessinerM(&B.bulle, m4mul(m4trans(q), m4mul(m4rotY(-0.6f), m4mul(m4rotZ(rz), m4echelle(v3(.25f, .25f, .25f))))));
        if (B.pris) for (int i = 0; i < 5; i++) {
            float t = fmodf(B.t * 1.5f + i * .2f, 1);
            V3 s = vadd(q, v3(sinf(i * 1.3f) * t * .8f, .3f + t * .6f, cosf(i * 1.3f) * t * .8f));
            dessiner(&LUCIOLE, m4mul(m4trans(s), m4echelle(v3(.06f, .06f, .06f))), 1.2f, 1.1f, .5f, 1);
        }
    }
}
static void boiteInfo(int cote, float x, float y) {
    Mon *m = bMon(cote); char b[64];
    float w = 330 * ECH, h = cote ? 78 * ECH : 100 * ECH;
    panneau(x, y, w, h);
    texte(cote ? ESP[m->esp].nom : m->surnom, x + 20 * ECH, y + 12 * ECH, 25 * ECH, C4(0x2b2236, 1));
    snprintf(b, sizeof b, "Nv %d", m->niv); texte(b, x + w - 80 * ECH, y + 14 * ECH, 21 * ECH, C4(0x6d6077, 1));
    Espece *e = &ESP[m->esp];
    for (int i = 0; i < e->ntypes; i++) { int t = typeIdx(e->types[i]); if (t < 0) continue;
        V3 c = TYPES[t].couleur; float tw = largeurTexte(TYPES[t].nom, 15 * ECH) + 16 * ECH, tx = x + w - 92 * ECH - tw - i * (tw + 6 * ECH);
        rectR(tx, y + 15 * ECH, tw, 22 * ECH, 11 * ECH, (Coul){c.x, c.y, c.z, 1}); texte(TYPES[t].nom, tx + 8 * ECH, y + 17 * ECH, 15 * ECH, C4(0x2b2236, 1)); }
    barrePV(x + 20 * ECH, y + 48 * ECH, w - 40 * ECH, 12 * ECH, B.pvAff[cote] / m->pvmax);
    if (!cote) {
        snprintf(b, sizeof b, "%d / %d", (int)(B.pvAff[0] + .5f), m->pvmax); texte(b, x + w - 110 * ECH, y + 64 * ECH, 18 * ECH, C4(0x6d6077, 1));
        float f = (float)(m->xp - xpPourNiveau(m->niv)) / (xpPourNiveau(m->niv + 1) - xpPourNiveau(m->niv));
        rectR(x + 20 * ECH, y + 72 * ECH, 170 * ECH, 7 * ECH, 3 * ECH, C4(0xd9d3c5, 1)); rectR(x + 20 * ECH, y + 72 * ECH, 170 * ECH * clampf(f, 0, 1), 7 * ECH, 3 * ECH, C4(0x4fa8f0, 1));
    }
}
static void combatDessiner2D(void) {
    boiteInfo(1, 30 * ECH, 30 * ECH);
    boiteInfo(0, ECR_L - 360 * ECH, ECR_H * 0.42f);
    float bh = 170 * ECH, by = ECR_H - bh - 20 * ECH;
    panneau(20 * ECH, by, ECR_L - 40 * ECH, bh);
    float w = 250 * ECH, h = 62 * ECH, x0 = ECR_L - 2 * w - 50 * ECH, y0 = ECR_H - 2 * h - 44 * ECH;
    if ((B.etat == B_INTRO || B.etat == B_SUITE || B.etat == B_FIN) && B.iev < B.nev && B.ev[B.iev].type == EV_MSG)
        texteBloc(B.ev[B.iev].txt, 50 * ECH, by + 30 * ECH, ECR_L - 120 * ECH, 28 * ECH, C4(0x2b2236, 1));
    if (B.etat == B_MENU || B.etat == B_ATTAQUES) {
        char q[96]; snprintf(q, sizeof q, B.etat == B_MENU ? "Que doit faire %s ?" : "Quelle attaque ?", P.equipe[B.moi].surnom);
        texteBloc(q, 50 * ECH, by + 30 * ECH, x0 - 80 * ECH, 28 * ECH, C4(0x2b2236, 1));
        int n = B.etat == B_MENU ? 4 : bMon(0)->natt;
        for (int i = 0; i < n; i++) {
            float x = x0 + (i % 2) * (w + 12 * ECH), y = y0 + (i / 2) * (h + 10 * ECH); char lab[64]; unsigned fond;
            if (B.etat == B_MENU) {
                const char *it[4] = {"Attaque", "Bulle", "Équipe", "Fuite"}; unsigned f[4] = {0xffc2b0, 0xffe3a3, 0xc5ecd0, 0xc6e0ff};
                if (i == 1) snprintf(lab, sizeof lab, "Bulle  x%d", P.bulles); else snprintf(lab, sizeof lab, "%s", it[i]);
                fond = f[i];
            } else {
                Attaque *at = &ATT[bMon(0)->att[i]]; int t = typeIdx(at->type); V3 c = t >= 0 ? TYPES[t].couleur : v3(.8f, .8f, .8f);
                snprintf(lab, sizeof lab, "%s", at->nom);
                fond = ((unsigned)(lerpf(c.x, 1, .45f) * 255) << 16) | ((unsigned)(lerpf(c.y, 1, .45f) * 255) << 8) | (unsigned)(lerpf(c.z, 1, .45f) * 255);
            }
            rectR(x, y + 4 * ECH, w, h, 14 * ECH, C4(0x000000, .18f));
            rectR(x, y, w, h, 14 * ECH, C4(fond, 1));
            if (i == B.sel) { rectR(x - 3 * ECH, y - 3 * ECH, w + 6 * ECH, h + 6 * ECH, 16 * ECH, C4(0xe8642c, 1)); rectR(x, y, w, h, 14 * ECH, C4(fond, 1)); }
            texteC(lab, x + w / 2, y + 16 * ECH, 25 * ECH, C4(0x2b2236, 1));
        }
        if (B.etat == B_ATTAQUES) {
            Attaque *at = &ATT[bMon(0)->att[B.sel]]; char d[96];
            snprintf(d, sizeof d, at->puissance ? "Puissance %d" : "Change les forces", at->puissance);
            texte(d, 50 * ECH, by + bh - 50 * ECH, 20 * ECH, C4(0x6d6077, 1));
        }
    }
    if (B.etat == B_EQUIPE) {
        rect(0, 0, ECR_L, ECR_H, C4(0x000000, .4f));
        float lw = 460 * ECH, lx = ECR_L / 2 - lw / 2, ly = 120 * ECH;
        panneau(lx - 20 * ECH, ly - 70 * ECH, lw + 40 * ECH, P.n * 66 * ECH + 90 * ECH);
        texteC(P.equipe[B.moi].pv <= 0 ? "Qui envoyer maintenant ?" : "Changer d'Animone", ECR_L / 2, ly - 56 * ECH, 28 * ECH, C4(0x5a3a1c, 1));
        for (int i = 0; i < P.n; i++) {
            Mon *m = &P.equipe[i]; float yy = ly + i * 66 * ECH; char b[48];
            rectR(lx, yy, lw, 60 * ECH, 14 * ECH, i == B.selEq ? C4(0xffd6b8, 1) : C4(0xf3ead9, m->pv > 0 ? 1 : .5f));
            texte(m->surnom, lx + 20 * ECH, yy + 6 * ECH, 24 * ECH, C4(0x2b2236, m->pv > 0 ? 1 : .5f));
            snprintf(b, sizeof b, i == B.moi ? "Nv %d  (au combat)" : "Nv %d", m->niv); texte(b, lx + lw - 200 * ECH, yy + 8 * ECH, 19 * ECH, C4(0x6d6077, 1));
            barrePV(lx + 20 * ECH, yy + 40 * ECH, lw - 40 * ECH, 10 * ECH, (float)m->pv / m->pvmax);
        }
    }
    if (B.etat == B_FIN) rect(0, 0, ECR_L, ECR_H, C4(0xffffff, clampf(B.tev * 2, 0, 1)));
}
