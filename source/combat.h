/* combat.h — les combats contre un Animone sauvage ou un dresseur, en 3D : attaques, Bulle (capture), changer d'Animone, fuir */
#pragma once

enum { B_INTRO, B_MENU, B_ATTAQUES, B_EQUIPE, B_SUITE, B_FIN };
enum { EV_MSG, EV_ATT, EV_PV, EV_KO, EV_BULLE, EV_SECOUE, EV_PRIS, EV_RATE, EV_CHANGE, EV_FIN, EV_CHOISIR, EV_COUP, EV_ETAT, EV_ENVOI };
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
    char attFx[20]; int attPuis;                        /* l'effet visuel de l'attaque en cours (effets.h) */
    float tremble;                         /* l'écran qui tremble (un coup fort) */
    struct { int val, cote; float t; } nums[6];   /* les chiffres de dégâts qui montent */
    float rateT;                           /* l'éclat de la Bulle qui s'ouvre */
    int dresseur; Mon adv[6]; int nadv, iadv, argent; char nomDr[40];   /* contre un dresseur : son équipe, l'Animone en jeu, ses pièces */
    void (*apres)(int issue);              /* ce qui se passe une fois revenu sur la carte (histoire.h : drapeaux, récompenses) */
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
    if (cote && B.dresseur) snprintf(b, n, "%s de %s", ESP[B.sauvage.esp].nom, B.nomDr);   /* l'Animone d'un dresseur n'est pas sauvage */
    else if (cote) snprintf(b, n, "%s sauvage", ESP[B.sauvage.esp].nom); else snprintf(b, n, "%s", P.equipe[B.moi].surnom);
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

/* l'arène du combat, tirée du lieu (cahier des charges : herbe, eau, grotte, arène de ville…) : le sol, deux ronds sous les
   Animones et un décor tout autour, d'après l'ambiance de la carte (C.ambNom) */
static void construireArene(void) {
    liberer(&B.arene);
    Constr c = {0};
    const char *a = C.ambNom; int ville = !strncmp(C.id, "arene-", 6), interieur = C.interieur && !ville;
    char sol = !strcmp(a, "foret") ? 'f' : !strcmp(a, "grotte") ? 'g' : !strcmp(a, "neige") ? 'n' : !strcmp(a, "desert") ? 'd'
             : !strcmp(a, "volcan") ? 'v' : !strcmp(a, "marais") ? 'M' : !strcmp(a, "mer") ? ':' : !strcmp(a, "nuages") ? 'F' : ville ? '#' : '.';
    if (interieur) sol = C.sol[C.H / 2][C.L / 2];
    V3 fond = couleurSol(sol), terre = couleurHex(sol == 'f' ? "#7d6040" : sol == 'g' ? "#4a4450" : sol == 'n' ? "#d8e4ec" : sol == 'v' ? "#2e2624"
                                              : sol == 'M' ? "#4a5a3a" : sol == '#' ? "#c9b48a" : interieur ? "#8a5a34" : "#d6b06e");
    for (int i = 0; i < 40; i++) {     /* le sol : un grand disque */
        float a0 = 2 * PI * i / 40, a1 = 2 * PI * (i + 1) / 40;
        cTri(&c, v3(0, 0, 0), v3(sinf(a0) * 16, 0, cosf(a0) * 16), v3(sinf(a1) * 16, 0, cosf(a1) * 16), varier(fond, i, 0, .06f), 0);
    }
    V3 pos[2] = {v3(-1.4f, 0, 1.3f), v3(1.5f, 0, -1.4f)};
    for (int k = 0; k < 2; k++) for (int i = 0; i < 24; i++) {   /* deux ronds sous les Animones */
        float a0 = 2 * PI * i / 24, a1 = 2 * PI * (i + 1) / 24, r = 1.25f;
        cTri(&c, vadd(pos[k], v3(0, .01f, 0)), vadd(pos[k], v3(sinf(a0) * r, .01f, cosf(a0) * r * .8f)), vadd(pos[k], v3(sinf(a1) * r, .01f, cosf(a1) * r * .8f)), terre, 0);
    }
    if (ville) {    /* l'arène de ville : un cercle peint, des gradins et des colonnes */
        for (int i = 0; i < 48; i++) {
            float a0 = 2 * PI * i / 48, a1 = 2 * PI * (i + 1) / 48;
            for (int k = 0; k < 2; k++) { float r0 = k ? 1.0f : 3.6f, r1 = r0 + .12f;
                cQuad(&c, v3(sinf(a0) * r0, .015f, cosf(a0) * r0), v3(sinf(a0) * r1, .015f, cosf(a0) * r1), v3(sinf(a1) * r1, .015f, cosf(a1) * r1), v3(sinf(a1) * r0, .015f, cosf(a1) * r0), couleurHex("#f4f0e8"), 0); }
        }
        for (int i = 0; i < 30; i++) {
            float an = 2 * PI * i / 30; V3 p = v3(sinf(an) * 8, 0, cosf(an) * 8); if (p.z > 3 && fabsf(p.x) < 6) continue;
            for (int g = 0; g < 3; g++) cBoite(&c, transfo(vadd(p, v3(sinf(an) * g * .8f, .3f + g * .5f, cosf(an) * g * .8f)), v3(0, an * 180 / PI, 0), v3(.9f, .3f + g * .5f, .4f)), varier(couleurHex("#c8b8a0"), i, g, .08f), 0);
            if (i % 5 == 0) cTronc(&c, transfo(vadd(p, v3(sinf(an) * 3, 2, cosf(an) * 3)), v3(0, 0, 0), v3(1, 4, 1)), .3f, .28f, couleurHex("#efe8dc"), 0, 10);
        }
    } else if (interieur) {   /* dans une maison : les murs de la pièce, loin */
        for (int i = 0; i < 16; i++) {
            float an = 2 * PI * i / 16; V3 p = v3(sinf(an) * 7, 1.5f, cosf(an) * 7); if (p.z > 2) continue;
            cBoite(&c, transfo(p, v3(0, an * 180 / PI, 0), v3(1.5f, 1.6f, .15f)), C.mur, 0);
        }
    } else for (int i = 0; i < 26; i++) {     /* un décor tout autour, d'après le lieu */
        float an = 2 * PI * i / 26 + hachef(i, 2, 3) * .2f, r = 7 + hachef(i, 4, 5) * 4;
        V3 p = v3(sinf(an) * r, 0, cosf(an) * r);
        if (p.z > 3 && fabsf(p.x) < 6) continue;   /* rien entre la caméra et les Animones */
        const char *d = sol == 'f' ? (i % 3 ? "sapin" : "champignon-geant") : sol == 'g' ? (i & 1 ? "stalagmite" : "cristaux") : sol == 'n' ? "sapin-enneige"
                      : sol == 'd' ? (i % 3 ? "cactus" : "rocher") : sol == 'v' ? (i & 1 ? "rocher-fumant" : "rocher-noir") : sol == 'M' ? (i & 1 ? "arbre-mort" : "roseaux")
                      : sol == ':' ? "palmier" : sol == 'F' ? "colonne" : (i % 3 == 0 ? "sapin" : i % 5 == 1 ? "arbre-fleuri" : "arbre");
        if (!strcmp(d, "sapin")) decorSapin(&c, p, i, 9); else if (!strcmp(d, "arbre")) decorArbre(&c, p, i, 9, 0); else if (!strcmp(d, "arbre-fleuri")) decorArbre(&c, p, i, 9, 1);
        else if (!decorNom(&c, d, p, i, 9, 1)) decorRepli(&c, p, i, 9, 1);
    }
    if (sol == ':') for (int i = 0; i < 48; i++) {   /* la mer : de l'eau au loin */
        float a0 = 2 * PI * i / 48, a1 = 2 * PI * (i + 1) / 48;
        if (cosf(a0) > .2f) continue;
        cQuad(&c, v3(sinf(a0) * 12, .02f, cosf(a0) * 12), v3(sinf(a0) * 40, .02f, cosf(a0) * 40), v3(sinf(a1) * 40, .02f, cosf(a1) * 40), v3(sinf(a1) * 12, .02f, cosf(a1) * 12), couleurHex("#3d8fd6"), 0);
    }
    if (!ville && !interieur) for (int i = 0; i < 14; i++) {
        float an = hachef(i, 8, 1) * 2 * PI, r = 3.5f + hachef(i, 9, 1) * 3;
        V3 p = v3(sinf(an) * r, 0, cosf(an) * r); if (p.z > 2) continue;
        if (sol == '.' || sol == 'f') decorHerbes(&c, p, i, 77, sol == 'f');
        else if (sol == 'n') dTouffe(&c, p, i, 77, couleurHex("#c8d8e0"), couleurHex("#e8f0f4"), 5, .2f, .15f);
        else if (sol == 'd') dTouffe(&c, p, i, 77, couleurHex("#b8a060"), couleurHex("#d8c080"), 5, .25f, .2f);
        else if (sol == 'g') dRocher(&c, p, i, 77, couleurHex("#5a5460"), .6f);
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
    memset(B.mods, 0, sizeof B.mods); B.dresseur = 0; B.nadv = B.iadv = 0; B.apres = NULL;
    B.lect[0] = lecteurNeuf(); B.lect[1] = lecteurNeuf(); B.coupJoue = 0; B.tremble = 0; B.rateT = 0; memset(B.nums, 0, sizeof B.nums);
    lecteurRelancer(&B.lect[0], bModele(0), "sortie-bulle"); lecteurRelancer(&B.lect[1], bModele(1), "entree-combat");
    B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv;
    P.vus[esp] = 1; P.combats++;
    construireArene();
    char n[64]; evMsg("Un %s sauvage apparaît !", ESP[esp].nom); evMsg("Vas-y, %s !", bNom(0, n, sizeof n));
    ETAT = E_COMBAT;
}
/* un combat contre un dresseur : son équipe s'écrit comme dans Animone 2D, « pioupette:5, champichou:6 » */
static int equipeLire(const char *equipe, Mon *adv) {
    int n = 0; char b[240]; snprintf(b, sizeof b, "%s", equipe);
    for (char *t = strtok(b, ","); t && n < 6; t = strtok(NULL, ",")) {
        while (*t == ' ') t++;
        char *dp = strchr(t, ':'); int niv = dp ? atoi(dp + 1) : 5; if (dp) *dp = 0;
        char *e = t + strlen(t); while (e > t && e[-1] == ' ') *--e = 0;
        int esp = espIdx(t); if (esp < 0) continue;
        adv[n++] = nouveauMon(esp, niv < 1 ? 1 : niv > 100 ? 100 : niv);
    }
    return n;
}
static int combatDresseur(const char *nom, const char *equipe, int argent) {
    Mon adv[6]; int n = equipeLire(equipe, adv); if (!n) return 0;
    combatDemarrer(adv[0].esp, adv[0].niv);
    memcpy(B.adv, adv, sizeof adv); B.nadv = n; B.iadv = 0; B.sauvage = adv[0]; B.dresseur = 1; B.argent = argent;
    snprintf(B.nomDr, sizeof B.nomDr, "%s", nom);
    B.nev = B.iev = 0; char b[64];
    evMsg("%s veut se battre !", nom); evMsg("%s envoie %s !", nom, ESP[adv[0].esp].nom); evMsg("Vas-y, %s !", bNom(0, b, sizeof b));
    return 1;
}

/* un état posé sur un Animone (0 s'il en a déjà un) */
static int poserEtat(int cote, int etat) {
    Mon *m = bMon(cote); if (m->pv <= 0 || m->etat) return 0;
    m->etat = etat; m->etatT = etat == ET_SOMMEIL ? 1 + rand() % 3 : etat == ET_CONFUS ? 2 + rand() % 3 : 0;
    return 1;
}
/* comme peutAgir d'Animone 2D : 0 si l'Animone ne peut pas agir ce tour-ci */
static int peutAgir(int cote) {
    Mon *m = bMon(cote); char n[64]; bNom(cote, n, sizeof n);
    if (m->etat == ET_SOMMEIL) {
        if (m->etatT > 0) m->etatT--;
        if (m->etatT <= 0 && rand() % 2) { m->etat = 0; evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s se réveille !", n); return 1; }
        evMsg("%s dort à poings fermés…", n); return 0;
    }
    if (m->etat == ET_PARA && rand() % 4 == 0) { evMsg("%s est paralysé : il ne peut pas bouger !", n); return 0; }
    if (m->etat == ET_GEL) {
        if (rand() % 5 == 0) { m->etat = 0; evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s dégèle !", n); return 1; }
        evMsg("%s est gelé : il ne peut pas bouger !", n); return 0;
    }
    if (m->etat == ET_CONFUS) {
        if (m->etatT > 0) m->etatT--;
        if (m->etatT <= 0) { m->etat = 0; evAjout(EV_ETAT, cote, 0, NULL); evMsg("%s n'est plus confus.", n); return 1; }
        evMsg("%s est confus…", n);
        if (rand() % 3 == 0) {
            int d = (int)(((2.f * m->niv / 5 + 2) * 40 * m->atq / (float)(m->def > 0 ? m->def : 1)) / 50 + 2); if (d < 1) d = 1; if (d > m->pv) d = m->pv;
            m->pv -= d; evAjout(EV_COUP, cote, 0, NULL); evAjout(EV_PV, cote, m->pv, NULL); evMsg("Il se fait mal dans sa confusion !");
            if (m->pv == 0) { evAjout(EV_KO, cote, 0, NULL); evMsg("%s est K.O. !", n); }
            return 0;
        }
    }
    return 1;
}
/* la fin du tour : le poison et la brûlure font mal */
static void finDeTour(int cote) {
    Mon *m = bMon(cote); char n[64]; bNom(cote, n, sizeof n);
    if (m->pv <= 0 || (m->etat != ET_POISON && m->etat != ET_BRULURE)) return;
    int d = m->pvmax / 16; if (d < 1) d = 1; if (d > m->pv) d = m->pv;
    m->pv -= d; evAjout(EV_COUP, cote, 0, NULL); evAjout(EV_PV, cote, m->pv, NULL);
    evMsg(m->etat == ET_POISON ? "%s souffre du poison." : "%s souffre de sa brûlure.", n);
    if (m->pv == 0) { evAjout(EV_KO, cote, 0, NULL); evMsg("%s est K.O. !", n); }
}
/* une attaque de « cote » : calcule tout de suite et met dans la file ce qu'il faut montrer (comme doAttack d'Animone 2D,
   sans les talents, objets tenus ni météo) ; renvoie 1 si l'adversaire est K.O. */
static int attaquer(int cote, int a) {
    Mon *m = bMon(cote), *cible = bMon(!cote); Attaque *at = &ATT[a]; char n1[64], n2[64];
    if (m->pv <= 0) return 0;
    if (!peutAgir(cote)) return m->pv <= 0;     /* K.O. dans sa confusion : l'autre n'attaque plus */
    evMsg("%s utilise %s !", bNom(cote, n1, sizeof n1), at->nom);
    if (rand() % 100 >= at->precision) { evMsg("Mais ça rate !"); return 0; }
    evAjout(EV_ATT, cote, typeIdx(at->type), at->id);
    if (at->puissance > 0) {
        float atq = m->atq * facteur(B.mods[cote][0]) * (m->etat == ET_BRULURE ? 0.65f : 1.f), def = cible->def * facteur(B.mods[!cote][1]);
        Espece *ec = &ESP[cible->esp], *ea = &ESP[m->esp];
        float eff = efficacite(at->type, ec), stab = 1;
        for (int i = 0; i < ea->ntypes; i++) if (!strcmp(ea->types[i], at->type)) stab = 1.5f;
        int crit = rand() % 16 == 0;
        int d = (int)regleDegats(m->niv, at->puissance, atq, def, stab, eff, hasard(), crit);     /* regles.h */
        if (eff == 0) d = 0; else if (d < 1) d = 1;
        if (d > cible->pv) d = cible->pv;
        cible->pv -= d;
        evAjout(EV_COUP, !cote, eff > 1.5f || crit, NULL); evAjout(EV_PV, !cote, cible->pv, NULL);
        if (crit && d > 0) evMsg("Coup critique !");
        if (eff > 1.5f) evMsg("C'est super efficace !"); else if (eff == 0) evMsg("Ça n'a aucun effet…"); else if (eff < 0.75f) evMsg("Ce n'est pas très efficace…");
        if (cible->etat == ET_GEL && !strcmp(at->type, "flamme") && cible->pv > 0) { cible->etat = 0; evAjout(EV_ETAT, !cote, 0, NULL); evMsg("La chaleur fait dégeler %s !", bNom(!cote, n2, sizeof n2)); }
        if (!strcmp(at->effet, "draine") && d > 0 && m->pv < m->pvmax) {
            m->pv += (d + 1) / 2; if (m->pv > m->pvmax) m->pv = m->pvmax;
            evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s récupère un peu d'énergie.", bNom(cote, n1, sizeof n1));
        }
        if (cible->pv == 0) { evAjout(EV_KO, !cote, 0, NULL); evMsg("%s est K.O. !", bNom(!cote, n2, sizeof n2)); return 1; }
    }
    const char *ef = at->effet;
    /* les forces : atq- def- vit- sur l'adversaire, atq+ def+ vit+ sur soi */
    if (ef[0] && (ef[3] == '-' || ef[3] == '+') && (!strncmp(ef, "atq", 3) || !strncmp(ef, "def", 3) || !strncmp(ef, "vit", 3))
        && (at->puissance <= 0 || rand() % 100 < at->chance)) {
        int st = ef[0] == 'a' ? 0 : ef[0] == 'd' ? 1 : 2, haut = ef[3] == '+', qui = haut ? cote : !cote;
        static const char *nm[3] = {"L'attaque", "La défense", "La vitesse"};
        int *v = &B.mods[qui][st]; char wn[64]; bNom(qui, wn, sizeof wn);
        if ((haut && *v >= 4) || (!haut && *v <= -4)) evMsg("%s de %s ne peut plus %s.", nm[st], wn, haut ? "monter" : "baisser");
        else { *v += haut ? 1 : -1; evMsg("%s de %s %s !", nm[st], wn, haut ? "augmente" : "baisse"); }
    }
    /* les états */
    static const char *etats[6] = {"poison", "sommeil", "para", "brulure", "gel", "confusion"};
    static const char *verbe[6] = {"est empoisonné", "s'endort", "est paralysé", "est brûlé", "est gelé", "est tout confus"};
    for (int k = 0; k < 6; k++) if (!strcmp(ef, etats[k]) && rand() % 100 < at->chance) {
        if (poserEtat(!cote, ET_POISON + k)) { evAjout(EV_ETAT, !cote, ET_POISON + k, NULL); evMsg("%s %s !", bNom(!cote, n2, sizeof n2), verbe[k]); }
        else if (at->puissance <= 0) evMsg("Ça n'a aucun effet de plus.");
    }
    if (!strcmp(ef, "soin")) {
        if (m->pv >= m->pvmax) evMsg("%s est déjà en pleine forme.", bNom(cote, n1, sizeof n1));
        else { m->pv += m->pvmax / 2; if (m->pv > m->pvmax) m->pv = m->pvmax; evAjout(EV_PV, cote, m->pv, NULL); evMsg("%s récupère des forces !", bNom(cote, n1, sizeof n1)); }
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
    if (B.sauvage.pv <= 0) {
        gagnerXP();
        if (B.dresseur && B.iadv + 1 < B.nadv) {      /* le dresseur envoie l'Animone suivant */
            B.iadv++; evMsg("%s envoie %s !", B.nomDr, ESP[B.adv[B.iadv].esp].nom); evAjout(EV_ENVOI, 1, B.iadv, NULL);
            if (P.equipe[B.moi].pv <= 0) { if (premierDebout() >= 0) evAjout(EV_CHOISIR, 0, 0, NULL); else { evMsg("Tu n'as plus d'Animone en forme…"); evMsg("Tu cours te reposer à Bourg-Trèfle."); evAjout(EV_FIN, 0, 2, NULL); } }
            return;
        }
        P.victoires++;
        if (B.dresseur) { evMsg("Tu as battu %s !", B.nomDr); if (B.argent > 0) { P.argent += B.argent; evMsg("Tu gagnes %d pièces.", B.argent); } }
        evAjout(EV_FIN, 0, 1, NULL); return;
    }
    if (P.equipe[B.moi].pv <= 0) {
        if (premierDebout() >= 0) { evAjout(EV_CHOISIR, 0, 0, NULL); return; }
        evMsg("Tu n'as plus d'Animone en forme…"); evMsg("Tu cours te reposer à Bourg-Trèfle."); evAjout(EV_FIN, 0, 2, NULL);
    }
}
/* un tour : l'action du joueur (attaque a, ou -1 si son action est déjà dans la file), puis l'Animone sauvage */
static void tour(int a) {
    B.nev = B.iev = 0; B.tev = 0;
    int as = attaqueSauvage();
    if (a >= 0) {     /* qui joue en premier : la priorité de l'attaque d'abord, puis la vitesse (la paralysie la divise par deux) */
        float v0 = bMon(0)->vit * facteur(B.mods[0][2]) * (bMon(0)->etat == ET_PARA ? .5f : 1), v1 = B.sauvage.vit * facteur(B.mods[1][2]) * (B.sauvage.etat == ET_PARA ? .5f : 1);
        int p0 = ATT[a].prio, p1 = ATT[as].prio;
        int premier = p0 != p1 ? (p0 > p1 ? 0 : 1) : v0 > v1 || (v0 == v1 && rand() % 2) ? 0 : 1;
        if (!attaquer(premier, premier ? as : a)) attaquer(!premier, premier ? a : as);
    } else attaquer(1, as);
    if (B.sauvage.pv > 0 && bMon(0)->pv > 0) { finDeTour(0); finDeTour(1); }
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
    if (B.apres) { void (*f)(int) = B.apres; B.apres = NULL; f(B.issue); }
    P.x = M.x; P.z = M.z; P.angle = M.angle; sauvegarder();
}

/* ---- chaque image ---- */
static float MSG_DUREE = 1.6f;
static void combatMaj(float dt) {
    B.t += dt; B.intro += dt;
    if (B.tremble > 0) B.tremble -= dt;
    if (B.rateT > 0) { B.rateT += dt; if (B.rateT > 0.6f) B.rateT = 0; }
    for (int k = 0; k < 6; k++) if (B.nums[k].t > 0) { B.nums[k].t += dt; if (B.nums[k].t > 1.3f) B.nums[k].t = 0; }
    for (int k = 0; k < 2; k++) B.pvAff[k] += (B.pvCible[k] - B.pvAff[k]) * clampf(dt * 4, 0, 1);
    if (B.attT > 0) B.attT -= dt;
    /* les animations : celle du coup reçu au milieu de l'attaque ; « attente » quand une animation est finie */
    if (B.attT > 0 && 1 - B.attT / 0.9f >= 0.5f && !B.coupJoue && B.attPuis > 0) { B.coupJoue = 1; lecteurRelancer(&B.lect[!B.attCote], bModele(!B.attCote), "coup-recu"); }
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
        float duree = e->type == EV_MSG ? MSG_DUREE : e->type == EV_ATT ? 0.9f : e->type == EV_COUP || e->type == EV_ETAT ? 0 : e->type == EV_PV ? 0.5f : e->type == EV_KO ? 0.7f :
                      e->type == EV_BULLE ? 0.9f : e->type == EV_SECOUE ? 0.7f : e->type == EV_PRIS || e->type == EV_RATE ? 0.5f : e->type == EV_ENVOI ? 0.6f : 0;
        if (B.tev < dt * 1.5f) {   /* le début de l'événement */
            if (e->type == EV_ATT) {
                B.attCote = e->cote; B.attType = e->val; B.attT = 0.9f; B.coupJoue = 0;
                int a = attIdx(e->txt); lecteurRelancer(&B.lect[e->cote], bModele(e->cote), a >= 0 ? animAttaque(&ATT[a]) : "attaque-physique");
                snprintf(B.attFx, sizeof B.attFx, "%s", a >= 0 ? effetPour(&ATT[a]) : "coup"); B.attPuis = a >= 0 ? ATT[a].puissance : 0;
            }
            if (e->type == EV_PV) {      /* un chiffre qui monte : les dégâts (rouge) ou les PV rendus (vert) */
                int dv = e->val - (int)(B.pvCible[e->cote] + .5f);
                if (dv) { for (int k = 5; k > 0; k--) B.nums[k] = B.nums[k - 1]; B.nums[0].val = dv; B.nums[0].cote = e->cote; B.nums[0].t = 0.001f; }
                B.pvCible[e->cote] = (float)e->val;
            }
            if (e->type == EV_COUP && e->val) B.tremble = 0.35f;
            if (e->type == EV_COUP && !e->val && B.attT <= 0) lecteurRelancer(&B.lect[e->cote], bModele(e->cote), "coup-recu");
            if (e->type == EV_KO) { B.koT[e->cote] = 0.001f; lecteurRelancer(&B.lect[e->cote], bModele(e->cote), "ko"); }
            if (e->type == EV_BULLE) { B.bulleVisible = 1; B.bulleT = 0; }
            if (e->type == EV_RATE) { B.bulleVisible = 0; B.pris = 0; B.rateT = 0.001f; lecteurRelancer(&B.lect[1], bModele(1), "entree-combat"); }
            if (e->type == EV_PRIS) B.pris = 2;
            if (e->type == EV_CHANGE) { memset(B.nums, 0, sizeof B.nums); B.moi = e->val; B.pvAff[0] = B.pvCible[0] = (float)bMon(0)->pv; memset(B.mods[0], 0, sizeof B.mods[0]); B.koT[0] = 0; lecteurRelancer(&B.lect[0], bModele(0), "sortie-bulle"); }
            if (e->type == EV_ENVOI) { memset(B.nums, 0, sizeof B.nums); B.sauvage = B.adv[e->val]; P.vus[B.sauvage.esp] = 1; B.pvAff[1] = B.pvCible[1] = (float)B.sauvage.pv;
                                       memset(B.mods[1], 0, sizeof B.mods[1]); B.koT[1] = 0; lecteurRelancer(&B.lect[1], bModele(1), "entree-combat"); }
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
            if (B.dresseur) { B.nev = B.iev = 0; evMsg("On n'attrape pas l'Animone d'un dresseur !"); B.etat = B_SUITE; }
            else if (P.bulles <= 0) { B.nev = B.iev = 0; evMsg("Tu n'as plus de Bulles !"); B.etat = B_SUITE; }
            else lancerBulle();
            break;
        case 2: B.etat = B_EQUIPE; B.selEq = B.moi; break;
        case 3: if (B.dresseur) { B.nev = B.iev = 0; evMsg("Impossible de fuir un combat de dresseur !"); B.etat = B_SUITE; break; }
            B.nev = B.iev = 0; evMsg("Tu prends la fuite !"); evAjout(EV_FIN, 0, 3, NULL); B.etat = B_SUITE; break;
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

static Modele *bModele(int cote) { return &espece(bMon(cote)->esp)->modele; }
static void dessinerAnimone(int cote, V3 pos, float angle, float k) {
    Mon *m = bMon(cote); Espece *e = espece(m->esp); int anime = e->modele.peau;
    float s = k * e->echelle, saut = 0, flash = 0;
    if (B.etat == B_INTRO && cote == 1) s *= clampf(B.intro * 2.5f, 0, 1);
    if (B.koT[cote] > 0) { B.koT[cote] += 1.f / 60; s *= clampf(1 - (B.koT[cote] - (anime ? 1.1f : 0)) * 1.6f, 0, 1); }   /* avec squelette : il tombe d'abord */
    float aspire = cote == 1 && B.bulleVisible ? fenetre(B.bulleT, .55f, .85f) : 0;     /* aspiré dans la Bulle, en lumière */
    if (cote == 1 && (B.pris || aspire >= 1)) s = 0;
    s *= 1 - aspire;
    if (cote == 1 && B.rateT > 0) s *= clampf(B.rateT / .35f, 0, 1);                      /* il ressort de la Bulle */
    if (s <= 0.001f) return;
    V3 p = pos;
    if (B.attT > 0) {
        float u = 1 - B.attT / 0.9f;
        if (B.attCote == cote && u > 0.15f && u < 0.55f && !anime) { float l = sinf((u - .15f) / .4f * PI); p = vlerp(pos, cote ? v3(-1.4f, 0, 1.3f) : v3(1.5f, 0, -1.4f), l * 0.35f); saut = l * 0.25f; }
        if (B.attCote != cote && B.attPuis > 0 && u > 0.5f && u < 0.95f) { flash = ((int)(u * 30)) & 1; p.x += sinf(u * 70) * 0.06f; }
    }
    if (!anime) p.y += saut + sinf(TEMPS * 2.4f + cote) * 0.02f;
    float r = flash ? 3 : 1 + aspire * 4, respire = anime ? 1 : 1 + sinf(TEMPS * 2.4f + cote) * 0.02f;
    dessinerEspece(e, m4mul(m4trans(p), m4mul(m4rotY(angle), m4echelle(v3(s, s * respire, s)))), &B.lect[cote], 0, r, r, r, 1);
    dessinerOmbre(v3(pos.x, 0, pos.z), 0.55f * s);
    if (m->pv > 0) etatDessiner(m->etat, vadd(p, v3(0, 1.1f * s, 0)), TEMPS + cote);
}
static void combatDessiner3D(void) {
    Ambiance a = C.amb;
    ciel(a.cielHaut, a.ciel);
    V3 moi = v3(-1.4f, 0, 1.3f), lui = v3(1.5f, 0, -1.4f);
    float sw = sinf(B.t * 0.35f) * 0.6f, intro = clampf(1 - B.intro / 1.2f, 0, 1);
    V3 oeil = v3(-3.9f + sw, 2.3f + intro * 3, 5.6f + intro * 2), cible = v3(0.2f, 0.55f, -0.3f);
    if (B.tremble > 0) { float k = B.tremble * .35f; V3 d = v3(sinf(B.t * 90) * k, cosf(B.t * 70) * k * .6f, 0); oeil = vadd(oeil, d); cible = vadd(cible, d); }   /* l'écran tremble */
    if (B.attT > 0) { float u = sinf((1 - B.attT / 0.9f) * PI); V3 vise = B.attCote ? moi : lui; cible = vlerp(cible, vadd(vise, v3(0, .5f, 0)), u * 0.25f); }
    M4 proj = m4persp(45 * PI / 180, (float)ECR_L / ECR_H, 0.1f, 120), vue = m4regard(oeil, cible, v3(0, 1, 0));
    scene3D(vue, proj, oeil, &a);
    dessinerM(&B.arene, m4id());
    dessinerAnimone(0, moi, atan2f(lui.x - moi.x, lui.z - moi.z), 1.35f);
    dessinerAnimone(1, lui, atan2f(moi.x - lui.x, moi.z - lui.z), 1.2f);
    /* l'attaque : son effet (effets.h), de l'un vers l'autre ou sur soi */
    if (B.attT > 0) {
        float u = 1 - B.attT / 0.9f; V3 de = vadd(B.attCote ? lui : moi, v3(0, .6f, 0)), vers = vadd(B.attCote ? moi : lui, v3(0, .6f, 0));
        V3 col = B.attType >= 0 ? TYPES[B.attType].couleur : v3(1, 1, 1);
        effetDessiner(B.attFx, u, de, effetSurSoi(B.attFx) ? de : vers, col);
    }
    /* la capture : un fil de lumière de l'Animone vers la Bulle ; l'éclat quand il en ressort */
    if (B.bulleVisible && B.bulleT > .5f && B.bulleT < .9f) {
        V3 q = vadd(lui, v3(0, .25f, 0));
        for (int i = 0; i < 10; i++) { float t = fmodf(B.t * 3 + i * .1f, 1); fx(FXM_BOULE, vlerp(vadd(lui, v3(sinf(i * 2.1f) * .5f, .7f + cosf(i * 1.3f) * .3f, 0)), q, t), vk(.06f), 0, 0, v3(1.6f, 1.6f, 1.4f), 1); }
    }
    if (B.rateT > 0) {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        float t = B.rateT / .6f;
        fx(FXM_BOULE, vadd(lui, v3(0, .3f, 0)), vk(.3f + t * 1.2f), 0, 0, v3(1.7f, 1.7f, 1.5f), (1 - t) * .8f);
        for (int i = 0; i < 8; i++) fx(FXM_TRAIT, vadd(lui, v3(0, .3f, 0)), v3(.03f, .2f + t, .03f), 0, i * PI / 4, v3(1.7f, 1.6f, 1.2f), 1 - t);
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    }
    /* la Bulle */
    if (B.bulleVisible) {
        float u = clampf(B.bulleT / 0.55f, 0, 1);
        V3 q = vlerp(v3(-2.5f, 1.2f, 3.5f), vadd(lui, v3(0, .25f, 0)), u); q.y += sinf(u * PI) * 1.6f;
        float rz = B.secoue > 0 ? sinf(B.secoue / 0.7f * PI * 2) * 0.5f * (B.secoue < 0.5f) : 0;
        dessinerM(&B.bulle, m4mul(m4trans(q), m4mul(m4rotY(-0.6f), m4mul(m4rotZ(rz), m4echelle(v3(.25f, .25f, .25f))))));
        if (B.pris) for (int i = 0; i < 6; i++) {    /* attrapé : des étoiles qui jaillissent */
            float t = fmodf(B.t * 1.2f + i / 6.f, 1);
            V3 s = vadd(q, v3(sinf(i * 1.05f) * t * .9f, .3f + t * .7f - t * t * .4f, cosf(i * 1.05f) * t * .9f));
            fx(FXM_ETOILE, s, vk(.09f * (1 - t * .5f)), t * 6, t * 4, v3(1.6f, 1.45f, .4f), 1);
        }
    }
}
static void boiteInfo(int cote, float x, float y) {
    Mon *m = bMon(cote); char b[64];
    float w = 330 * ECH, h = cote ? 78 * ECH : 100 * ECH;
    panneau(x, y, w, h);
    snprintf(b, sizeof b, "Nv %d", m->niv); texte(b, x + w - 80 * ECH, y + 14 * ECH, 21 * ECH, C4(0x6d6077, 1));
    Espece *e = espece(m->esp); float gauche = x + w - 92 * ECH;     /* les types, de droite à gauche */
    for (int i = 0; i < e->ntypes; i++) { int t = typeIdx(e->types[i]); if (t < 0) continue;
        V3 c = TYPES[t].couleur; float tw = largeurTexte(TYPES[t].nom, 15 * ECH) + 16 * ECH; gauche -= tw + (i ? 6 * ECH : 0);
        rectR(gauche, y + 15 * ECH, tw, 22 * ECH, 11 * ECH, (Coul){c.x, c.y, c.z, 1}); texte(TYPES[t].nom, gauche + 8 * ECH, y + 17 * ECH, 15 * ECH, C4(0x2b2236, 1)); }
    { const char *nm = cote ? ESP[m->esp].nom : m->surnom; float tn = 25 * ECH, lw = largeurTexte(nm, tn), place = gauche - x - 28 * ECH;   /* un long nom rapetisse */
      if (lw > place) tn *= place / lw;
      texte(nm, x + 20 * ECH, y + 12 * ECH + (25 * ECH - tn) * .5f, tn, C4(0x2b2236, 1)); }
    barrePV(x + 20 * ECH, y + 48 * ECH, w - 40 * ECH, 12 * ECH, B.pvAff[cote] / m->pvmax);
    if (m->etat && m->pv > 0) {     /* l'état (poison, sommeil…) */
        float tw = largeurTexte(ETATS_NOM[m->etat], 15 * ECH) + 16 * ECH;
        rectR(x + 20 * ECH, y - 12 * ECH, tw, 22 * ECH, 11 * ECH, C4(ETATS_COUL[m->etat], 1)); texte(ETATS_NOM[m->etat], x + 28 * ECH, y - 10 * ECH, 15 * ECH, C4(0x2b2236, 1));
    }
    if (!cote) {
        snprintf(b, sizeof b, "%d / %d", (int)(B.pvAff[0] + .5f), m->pvmax); texte(b, x + w - 110 * ECH, y + 64 * ECH, 18 * ECH, C4(0x6d6077, 1));
        float f = (float)(m->xp - xpPourNiveau(m->niv)) / (xpPourNiveau(m->niv + 1) - xpPourNiveau(m->niv));
        rectR(x + 20 * ECH, y + 72 * ECH, 170 * ECH, 7 * ECH, 3 * ECH, C4(0xd9d3c5, 1)); rectR(x + 20 * ECH, y + 72 * ECH, 170 * ECH * clampf(f, 0, 1), 7 * ECH, 3 * ECH, C4(0x4fa8f0, 1));
    }
}
static void combatDessiner2D(void) {
    for (int k = 0; k < 6; k++) if (B.nums[k].t > 0) {     /* les chiffres de dégâts au-dessus des Animones */
        float x, y, t = B.nums[k].t; V3 p = B.nums[k].cote ? v3(1.5f, 1.4f, -1.4f) : v3(-1.4f, 1.5f, 1.3f);
        if (!versEcran(vadd(p, v3(0, t * .5f, 0)), &x, &y)) continue;
        char b[16]; snprintf(b, sizeof b, "%+d", B.nums[k].val); float a = 1 - fenetre(t, .9f, 1.3f), tz = 38 * ECH * (1 + .4f * bosse(fenetre(t, 0, .25f)));
        texteC(b, x + 2 * ECH, y + 2 * ECH, tz, C4(0x2b2236, a * .6f));
        texteC(b, x, y, tz, C4(B.nums[k].val < 0 ? 0xff5a4a : 0x5ad06a, a));
    }
    boiteInfo(1, 30 * ECH, 30 * ECH);
    if (B.dresseur) for (int i = 0; i < B.nadv; i++) {      /* l'équipe du dresseur : un rond par Animone, gris quand il est K.O. */
        int ko = i < B.iadv || (i == B.iadv && B.sauvage.pv <= 0); float cx = 46 * ECH + i * 26 * ECH, cy = 124 * ECH;
        disque(cx, cy, 10 * ECH, C4(0x2b2236, .8f)); disque(cx, cy, 7.5f * ECH, ko ? C4(0x8a8494, 1) : C4(0xe8642c, 1));
        if (!ko) rect(cx - 7.5f * ECH, cy - 1 * ECH, 15 * ECH, 2 * ECH, C4(0xffffff, .9f));
    }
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
