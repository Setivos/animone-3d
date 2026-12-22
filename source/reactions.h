/* reactions.h — les habitants réagissent au héros (demande de steve, 2026-12-22) : quand on passe tout près, ils se tournent, saluent,
   et disent un mot dans une bulle : bonjour (selon l'heure), le temps qu'il fait, une pièce de la tenue, l'Animone de tête ; et ils répondent
   aux gestes de la roue (emotes.h). Les phrases : contenu/reactions.json (atelier → Tous les fichiers JSON ; « {piece} », « {nom} », « {type} »).
   Ils ne réagissent pas pendant une conversation, une scène, un menu, ni pendant les tests (sauf RE.force) ; un dresseur pas encore battu
   garde les yeux sur son chemin. Inclus après emotes.h. */
#pragma once

enum { RE_RIEN, RE_VU, RE_ATTEND };
static struct { char carte[40]; int force, derniere; float pause; struct { int etat; float t, repos, angle; char bulle[120]; float bulleT; } h[MAX_PNJ]; } RE = {.derniere = -1};
static cJSON *REJ; static int REJ_LU;
static cJSON *reactionsJSON(void) { if (!REJ_LU) { REJ_LU = 1; REJ = lireJSON("reactions.json"); } return REJ; }
/* une phrase au hasard d'une liste (NULL s'il n'y en a pas) */
static const char *reactPhrase(cJSON *l) { int n = cJSON_GetArraySize(l); return n > 0 ? cJSON_GetStringValue(cJSON_GetArrayItem(l, rand() % n)) : NULL; }
static void reactRemplir(char *b, size_t n, const char *t, const char *quoi, const char *par) {
    const char *p = strstr(t, quoi); if (!p) { snprintf(b, n, "%s", t); return; }
    snprintf(b, n, "%.*s%s%s", (int)(p - t), t, par, p + strlen(quoi));
}
/* ce qu'il dit en nous voyant : tire un sujet ; toujours au moins bonjour */
static void reactionTexte(char *b, size_t n) {
    cJSON *j = reactionsJSON(); const char *t = NULL; char tmp[160]; b[0] = 0; int sujet = rand() % 100;
    if (sujet < 38) {                 /* une pièce de la tenue, celles qui se voient le plus d'abord */
        static const int K[] = {AP_CHAPEAU, AP_ACCESSOIRE, AP_HAUT, AP_CHEVEUX, AP_CHAUSSURES, AP_BARBE}; int k = K[rand() % 6], i = lookPiece(&P.look, k);
        for (int e = 0; e < 6 && i < 0; e++) { k = K[e]; i = lookPiece(&P.look, k); }
        if (i >= 0) { t = reactPhrase(cJSON_GetObjectItem(cJSON_GetObjectItem(j, "pieces"), APP[i].id)); if (!t) t = reactPhrase(cJSON_GetObjectItem(cJSON_GetObjectItem(j, "tenue"), AP_CLE[k]));
            if (t) { reactRemplir(b, n, t, "{piece}", APP[i].nom); return; } }
    } else if (sujet < 72 && P.n && !M.monture) {         /* l'Animone de tête */
        Mon *m = &P.equipe[vieSuiveur()]; Espece *e = &ESP[m->esp]; cJSON *a = cJSON_GetObjectItem(j, "animone"); const char *ty = e->ntypes ? e->types[rand() % e->ntypes] : "";
        if (m->pv * 3 < m->pvmax) t = reactPhrase(cJSON_GetObjectItem(a, "blesse"));
        else if (m->brillant) t = reactPhrase(cJSON_GetObjectItem(a, "brillant"));
        else if (rand() % 2) t = reactPhrase(cJSON_GetObjectItem(cJSON_GetObjectItem(a, "types"), ty));
        if (!t) t = reactPhrase(cJSON_GetObjectItem(a, "tous"));
        if (t) { int q = typeIdx(ty); reactRemplir(tmp, sizeof tmp, t, "{nom}", e->nom); reactRemplir(b, n, tmp, "{type}", q >= 0 ? TYPES[q].nom : ""); return; }
    } else if (sujet < 86 && !C.interieur && C.meteo[0]) { t = reactPhrase(cJSON_GetObjectItem(cJSON_GetObjectItem(j, "meteo"), C.meteo)); if (t) { snprintf(b, n, "%s", t); return; } }
    float h = heureJeu(); t = reactPhrase(cJSON_GetObjectItem(cJSON_GetObjectItem(j, "bonjour"), estNuit() ? "nuit" : h >= 18 ? "soir" : "jour"));
    snprintf(b, n, "%s", t ? t : "Bonjour !");
}
static void reactionBulle(int i, const char *t) { snprintf(RE.h[i].bulle, sizeof RE.h[i].bulle, "%s", t); RE.h[i].bulleT = 2.2f + strlen(t) * .035f; Habitant *h = &C.pnj[i]; h->pm.parle = clampf(strlen(t) * .04f, .5f, 2.5f); h->pm.expr = exprDuTexte(t); if (!h->pm.expr) h->pm.expr = EX_JOIE; }
/* cet habitant peut-il réagir ? */
static int reactionPossible(const Habitant *h) {
    if (h->cache || h->va || !h->pm.c.vbo || !strcmp(h->role, "fantome")) return 0;
    if (h->sorte == HB_PNJ) return 1;
    if (h->sorte != HB_DRESSEUR) return 0;
    char k[80]; cleDresseur(h, k, sizeof k); return aDrap(k);
}
static int reactionOccupe(const Habitant *h) { int i = (int)(h - C.pnj); return i >= 0 && i < C.npnj && RE.h[i].etat == RE_VU && !strcmp(RE.carte, C.id); }
static float reactAngle(const Habitant *h) { return atan2f(M.x - h->x, M.z - h->z); }
static void reactionsMaj(float dt) {
    if (strcmp(RE.carte, C.id)) { int f = RE.force; memset(&RE, 0, sizeof RE); RE.force = f; RE.derniere = -1; snprintf(RE.carte, sizeof RE.carte, "%s", C.id); }
    cJSON *j = reactionsJSON(); if ((AUTOTEST && !RE.force) || !j || cJSON_IsFalse(cJSON_GetObjectItem(j, "actif"))) return;
    if (RE.pause > 0) RE.pause -= dt;
    float loin = clampf((float)jnum(j, "distance", 2.6f), 1, 6), repos = (float)jnum(j, "repos", 45); int libre = enPromenade() && !SC.on && !H.noeud && H.approche < 0;
    for (int i = 0; i < C.npnj; i++) { Habitant *h = &C.pnj[i]; if (h->sorte != HB_PNJ && h->sorte != HB_DRESSEUR) continue;
        if (RE.h[i].repos > 0) RE.h[i].repos -= dt;
        if (RE.h[i].bulleT > 0 && (RE.h[i].bulleT -= dt) <= 0 && DV.hab != i) h->pm.expr = 0;
        float d = hypotf(M.x - h->x, M.z - h->z), dy = fabsf(hauteurSol(h->x, h->z) - M.y);
        int pres = d < loin && dy < 1.f && reactionPossible(h);
        float r = angleVers(0, reactAngle(h) - h->angle, 1);           /* (gestes.h : la tête nous suit des yeux) */
        if (!libre) continue;
        if (RE.h[i].etat == RE_RIEN && pres && RE.h[i].repos <= 0) {
            RE.h[i].etat = RE_VU; RE.h[i].t = 0; RE.h[i].angle = h->angle; h->marche = 0;
            if (RE.pause <= 0) { char b[120]; reactionTexte(b, sizeof b); reactionBulle(i, b); if (!h->salue) persoGeste(&h->pm, GE_SALUER, 0); h->salue = 1; RE.pause = 3.5f; RE.derniere = i; RE.h[i].repos = repos; }
        }
        if (RE.h[i].etat == RE_VU) {
            RE.h[i].t += dt;
            if (h->sorte == HB_PNJ && fabsf(r) > .5f) h->angle = angleVers(h->angle, reactAngle(h), clampf(dt * 5, 0, 1));
            if (d > loin * 1.25f || (h->action != PA_IMMOBILE && RE.h[i].t > 5 && RE.h[i].bulleT <= 0)) { RE.h[i].etat = h->action == PA_IMMOBILE ? RE_ATTEND : RE_RIEN; RE.h[i].t = 0; if (RE.h[i].repos <= 0) RE.h[i].repos = 8; }
        } else if (RE.h[i].etat == RE_ATTEND) {          /* on est parti : il reprend sa place */
            RE.h[i].t += dt; if (pres && RE.h[i].repos <= 0) { RE.h[i].etat = RE_RIEN; continue; }
            if (RE.h[i].t > 1) h->angle = angleVers(h->angle, RE.h[i].angle, clampf(dt * 4, 0, 1));
            if (RE.h[i].t > 3) { h->angle = RE.h[i].angle; RE.h[i].etat = RE_RIEN; }
        }
    }
}
/* le héros fait un geste : ceux qui sont tout près répondent */
static void reactionsGeste(int g) {
    static const int REP[GE_EMOTES] = {0, GE_SALUER, GE_DANSER, 0, GE_APPLAUDIR, GE_JOIE, GE_RIRE, GE_PENSER, GE_SURPRIS, GE_COEUR, 0, GE_APPLAUDIR, GE_PENSER};
    cJSON *j = reactionsJSON(); if ((AUTOTEST && !RE.force) || !j || g <= 0 || g >= GE_EMOTES) return;
    int dit = 0;
    for (int i = 0; i < C.npnj && i < MAX_PNJ; i++) { Habitant *h = &C.pnj[i]; if (!reactionPossible(h) || hypotf(M.x - h->x, M.z - h->z) > 5) continue;
        if (RE.h[i].etat == RE_RIEN) RE.h[i].angle = h->angle;
        RE.h[i].etat = RE_VU; RE.h[i].t = 0; h->marche = 0; h->salue = 1; if (h->sorte == HB_PNJ) h->angle = reactAngle(h);
        persoGeste(&h->pm, REP[g], 0); if (REP[g]) h->pm.gesteT = -.15f * (float)(i % 4);
        const char *t = dit ? NULL : reactPhrase(cJSON_GetObjectItem(cJSON_GetObjectItem(j, "gestes"), GESTES[g].nom));
        if (t) { reactionBulle(i, t); h->pm.expr = 0; dit = 1; } }
}
/* on s'en va : ceux qui dansaient avec nous s'arrêtent */
static void reactionsGesteFin(void) { for (int i = 0; i < C.npnj && i < MAX_PNJ; i++) if (C.pnj[i].pm.geste && RE.h[i].etat && GESTES[C.pnj[i].pm.geste].duree <= 0) C.pnj[i].pm.geste = 0; }
/* une bulle de parole au-dessus d'une tête (y : la pointe) */
static void bulleParole(float x, float y, const char *t, float a) {
    float tl = 21 * ECH, max = 400 * ECH, w = largeurTexte(t, tl); int n = 1; if (w > max) { fin2D(); n = texteBloc(t, -9999, -9999, max, tl, C4(0, 0)); w = max; LOT_N = 0; }
    float h = n * tl * 1.3f + 18 * ECH, bx = clampf(x - w / 2 - 16 * ECH, 8 * ECH, ECR_L - w - 40 * ECH), by; if (y < h + 96 * ECH) y = h + 96 * ECH; by = y - h - 14 * ECH; w += 32 * ECH;
    rectR(bx - 3 * ECH, by - 3 * ECH, w + 6 * ECH, h + 6 * ECH, 18 * ECH, C4(0x5a3a1c, a)); lotTri(x - 11 * ECH, by + h, x + 11 * ECH, by + h, x, y, C4(0x5a3a1c, a));
    rectR(bx, by, w, h, 16 * ECH, C4(0xfffaf0, a)); lotTri(x - 7 * ECH, by + h - 1, x + 7 * ECH, by + h - 1, x, y - 5 * ECH, C4(0xfffaf0, a));
    texteBloc(t, bx + 16 * ECH, by + 8 * ECH, max + 2, tl, C4(0x2b2236, a));
}
static void reactionsDessiner2D(void) {
    if (strcmp(RE.carte, C.id) || M.nlignes || MN.page || RG.on || photoActif()) return;
    for (int i = 0; i < C.npnj; i++) { if (RE.h[i].bulleT <= 0) continue; Habitant *h = &C.pnj[i]; float x, y; if (h->cache || !versEcran(v3(h->x, hauteurSol(h->x, h->z) + 1.5f * h->pm.e, h->z), &x, &y)) continue;
        bulleParole(x, y - (H.marque[i] ? 48 * ECH : 0), RE.h[i].bulle, clampf(RE.h[i].bulleT * 4, 0, 1)); }
}
