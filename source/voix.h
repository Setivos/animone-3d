/* voix.h — celui qui parle (demande de steve, 2026-12-22 : « ajoute sur les dialogues les visages avec expression des personnes qui parlent ») :
   - dialogueDessiner (appelé par boiteDialogue, monde.h) : son portrait en 3D au-dessus de la boîte, son nom, la bouche qui bouge le temps
     de lire ; dans le monde, il prend la même expression et fait le geste qui va avec, et le héros réagit ;
   - combatVisages / combatVisagesDessiner : en combat, les têtes du héros et du dresseur en face, qui réagissent aux événements.
   L'expression d'une ligne : son étiquette (« [triste] … »), sinon ses mots (visage.h). Inclus après gestes.h. */
#pragma once

static struct { char ligne[240], nom[44]; const char *reste; PersoM *qui; int expr, hab; float t; } DV = {.hab = -1};

/* le personnage qui porte ce nom : un habitant de la carte (le plus près), le héros, le joueur 2, un joueur en ligne */
static PersoM *persoDeNom(const char *nom, int *hab) {
    if (hab) *hab = -1;
    if (!nom || !nom[0]) return NULL;
    int qui = -1; float d = 1e9f;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if ((h->sorte != HB_PNJ && h->sorte != HB_DRESSEUR) || h->cache || !h->pm.c.vbo || strcmp(h->nom, nom)) continue;
        float q = hypotf(h->x - M.x, h->z - M.z); if (q < d) { d = q; qui = i; } }
    if (qui >= 0) { if (hab) *hab = qui; return &C.pnj[qui].pm; }
    if (!strcmp(nom, "Toi") || !strcmp(nom, "Moi") || (EN_LIGNE && !strcmp(nom, EL.nom))) { joueurMaillage(); return &JOUEUR; }
    if (duoActif() && !strcmp(nom, DUO.nom) && DUO.pm.c.vbo) return &DUO.pm;
    for (int i = 0; i < EL.nautres; i++) if (EN_LIGNE && !strcmp(EL.autres[i].r.nom, nom)) return joueurEnLigne(&EL.autres[i].r);
    return NULL;
}
/* couper « Nom : texte » : 1 si la ligne commence par le nom de quelqu'un */
static int ligneNom(const char *s, char *nom, size_t n, const char **reste) {
    const char *p = strstr(s, " : "); *reste = s; nom[0] = 0;
    if (!p || p == s || p - s > 40 || (size_t)(p - s) >= n) return 0;
    for (const char *c = s; c < p; c++) if (strchr("!?.\",;", *c)) return 0;      /* une phrase, pas un nom */
    snprintf(nom, n, "%.*s", (int)(p - s), s); *reste = p + 3; return 1;
}
static int gesteDeParole(int ex, const char *t) {
    if (ex == EX_JOIE && (strstr(t, "onjour") || strstr(t, "onsoir") || strstr(t, "alut") || strstr(t, "oucou") || strstr(t, "ienvenue"))) return GE_SALUER;
    if (ex == EX_JOIE && (strstr(t, "ravo") || strstr(t, "élicitation"))) return GE_APPLAUDIR;
    return ex == EX_RIRE ? GE_RIRE : ex == EX_COLERE ? GE_COLERE : ex == EX_PLEURE ? GE_PLEURER : ex == EX_PENSIF ? GE_PENSER : ex == EX_AMOUR ? GE_COEUR : ex == EX_SURPRISE ? GE_SURPRIS : ex == EX_GENE ? GE_TIMIDE : GE_AUCUN;
}
static void dialogueFin(void) {
    if (DV.qui) { DV.qui->expr = 0; DV.qui->parle = 0; }
    if (DV.ligne[0]) JOUEUR.expr = 0;
    memset(&DV, 0, sizeof DV); DV.hab = -1;
}
/* une nouvelle ligne : qui parle, avec quelle tête (expr : son étiquette, -1 sinon) ; question : il attend une réponse */
static void dialogueLigne(const char *s, int expr, const char *nomForce) {
    if (!strcmp(DV.ligne, s) && DV.ligne[0]) return;
    PersoM *avant = DV.qui; char nom[44]; const char *reste;
    if (nomForce) { snprintf(nom, sizeof nom, "%s", nomForce); reste = s; } else ligneNom(s, nom, sizeof nom, &reste);
    int hab; PersoM *q = persoDeNom(nom, &hab);
    if (avant && avant != q) { avant->expr = 0; avant->parle = 0; }
    snprintf(DV.ligne, sizeof DV.ligne, "%s", s); DV.reste = q ? DV.ligne + (reste - s) : DV.ligne; DV.qui = q; DV.hab = hab; DV.t = 0; snprintf(DV.nom, sizeof DV.nom, "%s", q ? nom : "");
    if (DV.reste > DV.ligne + strlen(DV.ligne)) DV.reste = DV.ligne;
    if (!q) return;
    DV.expr = expr > EX_NEUTRE ? expr : exprDuTexte(reste);
    /* un dresseur pas encore battu est décidé */
    if (expr < 0 && DV.expr == EX_NEUTRE && hab >= 0 && C.pnj[hab].sorte == HB_DRESSEUR) { char k[80]; cleDresseur(&C.pnj[hab], k, sizeof k); if (!aDrap(k)) DV.expr = EX_DECIDE; }
    q->expr = DV.expr; q->parle = clampf(strlen(reste) * .045f, .7f, 4.5f);
    int g = gesteDeParole(DV.expr, reste); if (g && !(hab >= 0 && gesteBattu(&C.pnj[hab]))) persoGeste(q, g, GESTES[g].duree > 0 ? 0 : 2.4f);       /* sinon il parle avec les mains (gestes.h) */
    if (q != &JOUEUR) { static const int REA[EX_N] = {EX_NEUTRE, EX_JOIE, EX_JOIE, EX_TRISTE, EX_TRISTE, EX_SURPRISE, EX_SURPRISE, EX_NEUTRE, EX_JOIE, EX_JOIE, EX_GENE, EX_DECIDE, EX_NEUTRE}; JOUEUR.expr = REA[DV.expr]; }
}
/* chaque image : plus rien à lire, chacun reprend son visage */
static void dialogueMaj(void) { if (!M.nlignes && !(H.noeud && H.nrep) && DV.ligne[0]) dialogueFin(); }

/* la boîte et celui qui parle ; renvoie le texte à écrire (sans son nom, écrit à part) */
static const char *dialogueDessiner(const char *s, int expr, const char *nomForce, float x, float y) {
    dialogueLigne(s, expr, nomForce);
    if (!DV.qui) return DV.ligne;
    float c = 168 * ECH, px = x + 14 * ECH, py = y - c - 12 * ECH; static const unsigned FOND[EX_N] = {0xcfe6f5, 0xffe9a8, 0xffdf8a, 0xc3cfe6, 0xb4c6e8, 0xffc0ae, 0xffd9b0, 0xd9d3ee, 0xffe9a8, 0xffd3dc, 0xffc6d8, 0xd6e8c4, 0xc4c8e0};
    portraitDessiner(DV.qui, px, py, c, c, DV.expr, DV.qui->parle, .32f, FOND[DV.expr]);
    float w = largeurTexte(DV.nom, 25 * ECH) + 40 * ECH, nx = px + c + 16 * ECH, ny = y - 32 * ECH;
    rectR(nx - 3 * ECH, ny - 3 * ECH, w + 6 * ECH, 46 * ECH, 16 * ECH, C4(0xb98448, 1)); rectR(nx, ny, w, 40 * ECH, 14 * ECH, C4(0xf3d49a, 1));
    texteC(DV.nom, nx + w / 2, ny + 6 * ECH, 25 * ECH, C4(0x5a3a1c, 1));
    return DV.reste;
}

/* ---------------------------------------------------------------- en combat */
static struct { int ex[2]; float t[2], parle; } VISC;     /* 0 : le héros, 1 : le dresseur en face ; l'expression du moment, encore combien de temps */
static void cvMettre(int k, int ex, float t) { VISC.ex[k] = ex; VISC.t[k] = t; }
static void combatVisages(const Ev *e) {
    int moi = e->cote == 1 ? 1 : 0, autre = 1 - moi;      /* (l'allié est de mon côté) */
    switch (e->type) {
    case EV_ATT: cvMettre(moi, EX_DECIDE, 1.4f); break;
    case EV_COUP: if (e->val) { cvMettre(moi, EX_SURPRISE, 1.6f); cvMettre(autre, EX_JOIE, 1.6f); } break;                 /* un coup fort */
    case EV_PV: if (e->val > (int)(B.pvCible[e->cote] + .5f)) cvMettre(moi, EX_JOIE, 1.4f); else if (e->val * 4 < bMon(e->cote)->pvmax && e->val > 0) cvMettre(moi, EX_GENE, 2.f); break;
    case EV_KO: cvMettre(moi, EX_TRISTE, 3); cvMettre(autre, EX_RIRE, 2.5f); break;
    case EV_BULLE: cvMettre(0, EX_DECIDE, 1.2f); break;
    case EV_SECOUE: cvMettre(0, EX_PENSIF, 1.2f); break;
    case EV_PRIS: cvMettre(0, EX_RIRE, 9); break;
    case EV_RATE: cvMettre(0, EX_SURPRISE, 1.8f); break;
    case EV_ENVOI: cvMettre(1, EX_DECIDE, 2); break;
    case EV_CHANGE: cvMettre(0, EX_DECIDE, 1.5f); break;
    case EV_APPREND: cvMettre(0, EX_JOIE, 3); break;
    case EV_MSG:
        if (strstr(e->txt, "monte au niveau") || strstr(e->txt, "Tu as battu")) cvMettre(0, EX_RIRE, 3);
        else if (strstr(e->txt, "très efficace") || strstr(e->txt, "super efficace")) VISC.t[0] = fmaxf(VISC.t[0], 1);
        if (strstr(e->txt, "Tu as battu")) cvMettre(1, EX_TRISTE, 6);
        break;
    }
}
static int combatVisageDe(int k) { return VISC.t[k] > 0 ? VISC.ex[k] : B.issue == 1 || B.issue == 4 ? (k ? EX_TRISTE : EX_JOIE) : B.issue == 2 ? (k ? EX_JOIE : EX_TRISTE) : k && B.dresseur ? EX_DECIDE : EX_NEUTRE; }
static void combatVisagesDessiner(void) {
    static float avant; float dt = clampf(TEMPS - avant, 0, .1f); avant = TEMPS;
    for (int k = 0; k < 2; k++) if (VISC.t[k] > 0) VISC.t[k] -= dt;
    if (B.intro < .05f) memset(&VISC, 0, sizeof VISC);
    if (B.etat == B_SAC || B.etat == B_SACQUI || B.etat == B_EQUIPE || B.etat == B_OUBLIER || B.etat == B_RENFORT) return;      /* une liste par-dessus */
    float c = 92 * ECH;
    joueurMaillage(); portraitDessiner(&JOUEUR, ECR_L - 360 * ECH - c - 14 * ECH, ECR_H * .42f + 4 * ECH, c, c, combatVisageDe(0), 0, -.3f, 0xcfe6f5);
    PersoM *q = B.dresseur ? persoDeNom(B.nomDr, NULL) : NULL;
    if (q) portraitDessiner(q, 374 * ECH, 30 * ECH, c, c, combatVisageDe(1), 0, .3f, 0xffd9c4);
}
